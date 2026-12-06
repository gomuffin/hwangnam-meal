/*
  황남초 디스플레이 무선 리모컨 (ESP32-C3, 버튼 6개, ESP-NOW)

  1) 아래 PAIR_CODE 를 디스플레이 설정 페이지 [화면·정보] > 무선 리모컨 의 숫자와 똑같이 맞추세요.
  2) BTN_PINS 를 실제로 버튼을 단 GPIO 번호로 고치세요. (버튼 한쪽은 GPIO, 다른 쪽은 GND)
  보드: ESP32C3 Dev Module (arduino-esp32 3.x)

  버튼 1 메뉴 | 2 급식 | 3 이전 | 4 다음 | 5 확인·실행 | 6 대기 화면(버디)
*/
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <Preferences.h>

static const uint16_t PAIR_CODE = 1234;
static const int BTN_PINS[6] = {0, 1, 3, 4, 5, 6};  // ← 실제 배선에 맞게 수정
static const int LED_PIN = -1;                      // 보내기 표시용 LED (없으면 -1)

struct RemPkt {
  uint8_t m0, m1, type, key, seq;
  uint16_t code;
} __attribute__((packed));

static const uint8_t BCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static Preferences prefs;
static volatile bool gotAck = false;
static volatile uint8_t ackSeq = 0;
static uint8_t seq = 0;
static int chan = 1;
static bool lastDown[6];
static uint32_t downAt[6];

static void onRecv(const esp_now_recv_info_t*, const uint8_t* d, int len) {
  if (len != (int)sizeof(RemPkt)) return;
  RemPkt p;
  memcpy(&p, d, sizeof(p));
  if (p.m0 == 'H' && p.m1 == 'M' && p.type == 'A' && p.code == PAIR_CODE) { ackSeq = p.seq; gotAck = true; }
}

static bool trySend(int ch, uint8_t key) {
  esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
  RemPkt p = {'H', 'M', 'K', key, seq, PAIR_CODE};
  gotAck = false;
  esp_now_send(BCAST, (const uint8_t*)&p, sizeof(p));
  uint32_t t = millis();
  while (millis() - t < 45) {
    if (gotAck && ackSeq == seq) return true;
    delay(1);
  }
  return false;
}

// 디스플레이가 연결된 공유기 채널을 모르므로, 응답이 올 때까지 채널을 바꿔 가며 보냄
static void sendKey(uint8_t key) {
  seq++;
  if (LED_PIN >= 0) digitalWrite(LED_PIN, HIGH);
  bool ok = trySend(chan, key) || trySend(chan, key);
  for (int i = 1; i <= 13 && !ok; i++) {
    int ch = (chan - 1 + i) % 13 + 1;
    if (trySend(ch, key)) { chan = ch; ok = true; prefs.putInt("ch", chan); }
  }
  if (LED_PIN >= 0) digitalWrite(LED_PIN, LOW);
}

void setup() {
  for (int i = 0; i < 6; i++) pinMode(BTN_PINS[i], INPUT_PULLUP);
  if (LED_PIN >= 0) pinMode(LED_PIN, OUTPUT);
  prefs.begin("remote", false);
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
  for (int i = 0; i < 6; i++) {
    bool down = digitalRead(BTN_PINS[i]) == LOW;
    if (down && !lastDown[i] && millis() - downAt[i] > 40) { downAt[i] = millis(); sendKey(i); }
    lastDown[i] = down;
  }
  delay(5);
}
