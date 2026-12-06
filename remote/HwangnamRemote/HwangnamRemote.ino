/*
  황남초 디스플레이 무선 리모컨 (ESP32-C3, 버튼 6개, ESP-NOW)

  설치·설정은 설치 사이트의 [리모컨 설치] 페이지에서 USB로 바로 할 수 있습니다.
  (코드 숫자와 버튼 핀 번호는 그 페이지에서 입력하면 기기에 저장됩니다.)
  Arduino IDE로 올릴 때는 보드 ESP32C3 Dev Module, 아래 기본값을 고쳐도 됩니다.

  버튼 1 메뉴 | 2 급식 | 3 이전 | 4 다음 | 5 확인·실행 | 6 대기 화면(버디)
  버튼은 GPIO와 GND 사이에 연결합니다.
*/
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Preferences.h>

#if !ARDUINO_USB_CDC_ON_BOOT && defined(ARDUINO_USB_MODE) && ARDUINO_USB_MODE == 1
#include "HWCDC.h"
static HWCDC usbSer;
#define HAS_USBSER 1  // 내장 USB 단자(HWCDC)도 함께 듣기
#endif

static uint16_t pairCode = 1234;
static int btnPins[6] = {0, 1, 3, 4, 5, 6};
static const int LED_PIN = -1;  // 보내기 표시용 LED (없으면 -1)

struct RemPkt {
  uint8_t m0, m1, type, key, seq;
  uint16_t code;
} __attribute__((packed));

static const uint8_t BCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static Preferences prefs;
static volatile bool gotAck = false;
static volatile uint8_t ackSeq = 0;
static uint8_t seq = 0;
static int lastErr = 0;
static int chan = 1;
static bool lastDown[6];
static uint32_t downAt[6];

static void onRecv(const esp_now_recv_info_t*, const uint8_t* d, int len) {
  if (len != (int)sizeof(RemPkt)) return;
  RemPkt p;
  memcpy(&p, d, sizeof(p));
  if (p.m0 == 'H' && p.m1 == 'M' && p.type == 'A' && p.code == pairCode) { ackSeq = p.seq; gotAck = true; }
}

static bool trySend(int ch, uint8_t key) {
  esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
  RemPkt p = {'H', 'M', 'K', key, seq, pairCode};
  gotAck = false;
  lastErr = esp_now_send(BCAST, (const uint8_t*)&p, sizeof(p));
  uint32_t t = millis();
  while (millis() - t < 80) {
    if (gotAck && ackSeq == seq) return true;
    delay(1);
  }
  return false;
}

// 디스플레이가 연결된 공유기 채널을 모르므로, 응답이 올 때까지 채널을 바꿔 가며 보냄
static void reply(const String& s);
static bool sendKey(uint8_t key) {
  seq++;
  if (LED_PIN >= 0) digitalWrite(LED_PIN, HIGH);
  bool ok = trySend(chan, key) || trySend(chan, key);
  for (int i = 1; i <= 13 && !ok; i++) {
    int ch = (chan - 1 + i) % 13 + 1;
    if (trySend(ch, key)) { chan = ch; ok = true; prefs.putInt("ch", chan); }
  }
  if (LED_PIN >= 0) digitalWrite(LED_PIN, LOW);
  return ok;
}

// ---- 설치 사이트에서 USB 시리얼로 설정 ----
//  HMGET                       → HMCFG,코드,핀1,...,핀6
//  HMCFG,코드,핀1,...,핀6       → 저장 후 HMOK (다시 시작)
static String lineUart, lineUsb;
static uint32_t lastBeat = 0;
static void reply(const String& s) {
  Serial.println(s);
#ifdef HAS_USBSER
  usbSer.println(s);
#endif
}
static String cfgString() {
  String s = "HMCFG," + String(pairCode);
  for (int i = 0; i < 6; i++) s += "," + String(btnPins[i]);
  return s;
}
static void handleLine(String l) {
  l.trim();
  if (l == "HMGET") { reply(cfgString()); return; }
  if (!l.startsWith("HMCFG,")) return;
  long v[7];
  int n = 0, from = 6;
  while (n < 7 && from <= (int)l.length()) {
    int c = l.indexOf(',', from);
    String t = c < 0 ? l.substring(from) : l.substring(from, c);
    t.trim();
    if (t.length() == 0) break;
    v[n++] = t.toInt();
    if (c < 0) break;
    from = c + 1;
  }
  bool ok = n == 7 && v[0] >= 0 && v[0] <= 9999;
  for (int i = 1; ok && i < 7; i++) {
    if (v[i] < 0 || v[i] > 10) ok = false;  // C3에서 쓸 수 있는 입력 핀: 0~10
    for (int j = 1; ok && j < i; j++) if (v[j] == v[i]) ok = false;
  }
  if (!ok) { reply("HMERR"); return; }
  prefs.putInt("code", (int)v[0]);
  for (int i = 0; i < 6; i++) prefs.putInt((String("p") + i).c_str(), (int)v[i + 1]);
  reply("HMOK");
  delay(300);
  ESP.restart();
}
static void pollSerial(Stream& s, String& buf) {
  while (s.available()) {
    char c = (char)s.read();
    if (c == '\n') { handleLine(buf); buf = ""; }
    else if (c != '\r' && buf.length() < 80) buf += c;
  }
}

void setup() {
  Serial.begin(115200);
#ifdef HAS_USBSER
  usbSer.begin();
#endif
  prefs.begin("remote", false);
  pairCode = (uint16_t)constrain(prefs.getInt("code", 1234), 0, 9999);
  for (int i = 0; i < 6; i++) btnPins[i] = prefs.getInt((String("p") + i).c_str(), btnPins[i]);
  for (int i = 0; i < 6; i++) pinMode(btnPins[i], INPUT_PULLUP);
  if (LED_PIN >= 0) pinMode(LED_PIN, OUTPUT);
  chan = constrain(prefs.getInt("ch", 1), 1, 13);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  if (esp_now_init() != ESP_OK) { delay(1000); ESP.restart(); }
  esp_now_register_recv_cb(onRecv);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, BCAST, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);
}

void loop() {
  pollSerial(Serial, lineUart);
#ifdef HAS_USBSER
  pollSerial(usbSer, lineUsb);
#endif
  for (int i = 0; i < 6; i++) {
    bool down = digitalRead(btnPins[i]) == LOW;
    if (down && !lastDown[i] && millis() - downAt[i] > 40) {
      downAt[i] = millis();
      reply("HMDBG,PRESS," + String(i + 1) + ",GPIO" + String(btnPins[i]));
      bool ok = sendKey(i);
      reply(String("HMDBG,") + (ok ? "ACK," : "NOACK,") + String(chan) + "," + String(lastErr));
    }
    lastDown[i] = down;
  }
  if (millis() - lastBeat > 3000) { lastBeat = millis(); reply("HMDBG,ALIVE," + cfgString()); }
  delay(5);
}
