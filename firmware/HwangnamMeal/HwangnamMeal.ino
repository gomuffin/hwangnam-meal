/*
  황남초등학교 오늘의 급식 디스플레이
  보드 : ESP32-S3 4인치 86박스 480x480 터치 (ESP32-4848S040 / ST7701S + GT911, N16R8)
  데이터: NEIS 교육정보 개방 포털 급식식단정보 API

  - 웹 설치 사이트에서 USB로 설치하고 Wi-Fi를 넣으면 바로 동작합니다 (Improv Serial).
  - 좌우로 밀면 다음/이전 급식, 2초 길게 누르면 새로 고침.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <time.h>
#include "board.h"
#include "ui.h"
#include "improv.h"
#if ARDUINO_USB_MODE && !ARDUINO_USB_CDC_ON_BOOT
#include "HWCDC.h"
#define HAS_USB_SERIAL 1
#endif

#if __has_include("version.h")
#include "version.h"   // GitHub Actions 빌드 때 자동 생성
#endif
#ifndef FW_VERSION
#define FW_VERSION "1.0.0"
#endif

// ---------------- 설정 ----------------
static const char* NEIS_KEY = "";          // (선택) open.neis.go.kr 인증키. 비워 두면 5일치까지 조회
static const char* OFFICE_CODE = "R10";    // 경상북도교육청
static const char* SCHOOL_CODE = "8771108";  // 황남초등학교
static const char* FALLBACK_SSID = "";      // Arduino IDE로 직접 올릴 때만 사용
static const char* FALLBACK_PASS = "";
static const uint32_t REFRESH_MS = 30UL * 60UL * 1000UL;
static const uint32_t IDLE_HOME_MS = 60UL * 1000UL;

// ---------------- 전역 ----------------
LGFX lcd;
LGFX_Sprite* frame = nullptr;   // 화면에 내보내는 합성 버퍼
LGFX_Sprite* base = nullptr;    // 애니메이션용 바탕
std::vector<LGFX_Sprite*> pool; // 페이지 캐시
Preferences prefs;
ImprovSerial improvUart;
#ifdef HAS_USB_SERIAL
ImprovSerial improvUsb;
#endif

enum PageType { PG_MEAL, PG_NOMEAL };
struct Page { PageType type; int meal; };
std::vector<Meal> meals;
std::vector<Page> pages;
int curPage = 0, homePage = 0, builtDay = -1;

enum AppState { ST_BOOT, ST_NEED_WIFI, ST_CONNECTING, ST_LOADING, ST_SHOW, ST_ERROR };
AppState state = ST_BOOT;
String wifiSsid, wifiPass;
uint32_t stateSince = 0, lastFetch = 0, lastInteract = 0, lastClock = 0, lastSpin = 0;
bool fetchedOnce = false, timeReady = false;
int statusWday = 1;

// ---------------- 유틸 ----------------
static void pumpImprov() {
  improvUart.loop();
#ifdef HAS_USB_SERIAL
  improvUsb.loop();
#endif
}
static bool localNow(struct tm& t) {
  time_t now = time(nullptr);
  if (now < 1700000000) return false;
  localtime_r(&now, &t);
  return true;
}
static int todayDays() {
  struct tm t;
  if (!localNow(t)) return 0;
  return daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
}
static void presentAll() { frame->pushSprite(&lcd, 0, 0); }
static void presentRect(int x, int y, int w, int h) {
  lcd.setClipRect(x, y, w, h);
  frame->pushSprite(&lcd, 0, 0);
  lcd.clearClipRect();
}
static void copyAll(LGFX_Sprite* dst, LGFX_Sprite* src) {
  memcpy(dst->getBuffer(), src->getBuffer(), ui::W * ui::H * 2);
}
static void copyRect(LGFX_Sprite* dst, LGFX_Sprite* src, int x, int y, int w, int h) {
  uint16_t* d = (uint16_t*)dst->getBuffer();
  uint16_t* s = (uint16_t*)src->getBuffer();
  for (int yy = y; yy < y + h; yy++) memcpy(d + yy * ui::W + x, s + yy * ui::W + x, w * 2);
}
static LGFX_Sprite* newSprite() {
  auto* s = new LGFX_Sprite(&lcd);
  s->setColorDepth(16);
  s->setPsram(true);
  if (!s->createSprite(ui::W, ui::H)) { delete s; return nullptr; }
  return s;
}
static float easeOut(float t) { t = t < 0 ? 0 : (t > 1 ? 1 : t); float u = 1 - t; return 1 - u * u * u; }

// ---------------- 상태 화면 ----------------
static void showStatus(ui::StatusIcon icon, const std::string& title, const std::string& sub) {
  ui::renderStatus(*base, statusWday, icon, title, sub);
  copyAll(frame, base);
  if (icon == ui::ICON_SPINNER) ui::drawSpinner(*frame, ui::themeFor(statusWday), 0);
  presentAll();
}
static void animateSpinner() {
  if (millis() - lastSpin < 33) return;
  lastSpin = millis();
  const int r = ui::SPIN_R + 4;
  copyRect(frame, base, ui::SPIN_CX - r, ui::SPIN_CY - r, r * 2, r * 2);
  ui::drawSpinner(*frame, ui::themeFor(statusWday), millis() / 900.0f);
  presentRect(ui::SPIN_CX - r, ui::SPIN_CY - r, r * 2, r * 2);
}
static void setState(AppState s) { state = s; stateSince = millis(); }

// ---------------- Wi-Fi ----------------
static bool connectBlocking(const String& ssid, const String& pass, uint32_t timeoutMs) {
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeoutMs) {
    animateSpinner();
    delay(10);
  }
  return WiFi.status() == WL_CONNECTED;
}
static bool onImprovWifi(const String& ssid, const String& pass) {
  statusWday = 1;
  showStatus(ui::ICON_SPINNER, "Wi-Fi 연결 중", std::string(ssid.c_str()));
  if (!connectBlocking(ssid, pass, 20000)) {
    showStatus(ui::ICON_ERROR, "Wi-Fi 연결 실패", "이름과 비밀번호를 확인한 뒤\n설치 사이트에서 다시 입력해 주세요");
    setState(ST_NEED_WIFI);
    return false;
  }
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  wifiSsid = ssid;
  wifiPass = pass;
  fetchedOnce = false;
  setState(ST_LOADING);
  return true;
}
static void startConnect() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  showStatus(ui::ICON_SPINNER, "Wi-Fi 연결 중", std::string(wifiSsid.c_str()));
  setState(ST_CONNECTING);
}

// ---------------- NEIS 급식 ----------------
static String ymd(int days) {
  int y, m, d;
  civilFromDays(days, y, m, d);
  char b[12];
  snprintf(b, sizeof b, "%04d%02d%02d", y, m, d);
  return String(b);
}
static bool fetchMeals(std::vector<Meal>& out, String& err) {
  int today = todayDays();
  bool hasKey = strlen(NEIS_KEY) > 0;
  String url = "https://open.neis.go.kr/hub/mealServiceDietInfo?Type=json&pIndex=1&pSize=";
  url += hasKey ? "60" : "5";
  url += "&ATPT_OFCDC_SC_CODE=";
  url += OFFICE_CODE;
  url += "&SD_SCHUL_CODE=";
  url += SCHOOL_CODE;
  url += "&MLSV_FROM_YMD=" + ymd(today) + "&MLSV_TO_YMD=" + ymd(today + 21);
  if (hasKey) { url += "&KEY="; url += NEIS_KEY; }

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(15000);
  http.setConnectTimeout(10000);
  if (!http.begin(client, url)) { err = "연결 준비 실패"; return false; }
  int code = http.GET();
  if (code != 200) { err = "서버 응답 " + String(code); http.end(); return false; }
  String body = http.getString();
  http.end();

  JsonDocument filter;
  filter["mealServiceDietInfo"][0]["row"][0]["MLSV_YMD"] = true;
  filter["mealServiceDietInfo"][0]["row"][0]["MMEAL_SC_NM"] = true;
  filter["mealServiceDietInfo"][0]["row"][0]["DDISH_NM"] = true;
  filter["mealServiceDietInfo"][0]["row"][0]["CAL_INFO"] = true;
  filter["mealServiceDietInfo"][0]["row"][0]["NTR_INFO"] = true;
  filter["RESULT"] = true;
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, body, DeserializationOption::Filter(filter));
  if (e) { err = String("데이터 해석 오류 ") + e.c_str(); return false; }

  out.clear();
  if (!doc["RESULT"].isNull()) {
    String rc = doc["RESULT"]["CODE"] | "";
    if (rc == "INFO-200") return true;  // 해당 기간 급식 없음
    err = rc;
    return false;
  }
  for (JsonObject part : doc["mealServiceDietInfo"].as<JsonArray>()) {
    JsonArray rows = part["row"];
    if (rows.isNull()) continue;
    for (JsonObject r : rows) {
      Meal m;
      if (parseMeal(std::string(r["MLSV_YMD"] | ""), std::string(r["MMEAL_SC_NM"] | ""), std::string(r["DDISH_NM"] | ""),
                    std::string(r["CAL_INFO"] | ""), std::string(r["NTR_INFO"] | ""), m) &&
          m.days >= today)
        out.push_back(m);
    }
  }
  sortMeals(out);
  return true;
}

// ---------------- 페이지 ----------------
static LGFX_Sprite* pageSprite(int i) {
  while ((int)pool.size() <= i) {
    LGFX_Sprite* s = newSprite();
    if (!s) return nullptr;
    pool.push_back(s);
  }
  return pool[i];
}
static void renderPage(int i, LGFX_Sprite* dst, bool full) {
  ui::PageCtx c;
  c.todayDays = todayDays();
  c.index = i;
  c.count = (int)pages.size();
  const Page& p = pages[i];
  if (p.type == PG_NOMEAL) {
    const Meal* next = meals.empty() ? nullptr : &meals[0];
    ui::renderNoMeal(*dst, c.todayDays, next, c);
  } else {
    ui::renderMeal(*dst, meals[p.meal], c, full, full ? 1.f : 0.f, full);
  }
}
static void buildPages() {
  pages.clear();
  int today = todayDays();
  bool hasToday = !meals.empty() && meals[0].days == today;
  if (!hasToday) pages.push_back({PG_NOMEAL, -1});
  for (int i = 0; i < (int)meals.size() && pages.size() < 7; i++) pages.push_back({PG_MEAL, i});
  homePage = 0;
  struct tm t;
  if (hasToday && localNow(t) && (t.tm_hour * 60 + t.tm_min) >= 13 * 60 + 30 && pages.size() > 1) homePage = 1;
  int okCount = 0;
  for (int i = 0; i < (int)pages.size(); i++) {
    LGFX_Sprite* s = pageSprite(i);
    if (!s) break;
    renderPage(i, s, true);
    okCount++;
    pumpImprov();
  }
  pages.resize(okCount);
  if (homePage >= (int)pages.size()) homePage = 0;
  curPage = homePage;
  builtDay = today;
}

// 등장 애니메이션: 메뉴가 한 줄씩 미끄러져 들어오고 칼로리 링이 채워짐
static void playIntro(int idx) {
  LGFX_Sprite* full = pool[idx];
  const Page& p = pages[idx];
  if (p.type != PG_MEAL) {
    // 페이드 인
    for (int a = 0; a <= 255; a += 32) {
      copyAll(frame, full);
      uint16_t* f = (uint16_t*)frame->getBuffer();
      for (int i = 0; i < ui::W * ui::H; i++) ui::blendPx(f[i], 0, 0, 0, 255 - a);
      presentAll();
      pumpImprov();
    }
    copyAll(frame, full);
    presentAll();
    return;
  }
  renderPage(idx, base, false);
  const Meal& m = meals[p.meal];
  ui::RowLayout L = ui::rowLayout((int)m.items.size());
  const ui::Theme& th = ui::themeFor(m.wday);
  uint32_t t0 = millis();
  const float dur = 420.f, stagger = 70.f, delay0 = 120.f;
  float total = delay0 + stagger * L.n + dur + 50;
  if (total < 1000) total = 1000;
  uint16_t* fb = (uint16_t*)frame->getBuffer();
  uint16_t* bb = (uint16_t*)base->getBuffer();
  uint16_t* sb = (uint16_t*)full->getBuffer();
  while (true) {
    float t = (float)(millis() - t0);
    copyAll(frame, base);
    for (int i = 0; i < L.n && i < (int)m.items.size(); i++) {
      float e = easeOut((t - delay0 - i * stagger) / dur);
      if (e <= 0) continue;
      int x, y, w, h;
      ui::rowRect(L, i, x, y, w, h);
      int dx = (int)((1 - e) * 40);
      int a = (int)(e * 255);
      for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) {
          int sx = xx - dx;
          uint16_t src = (sx >= x) ? sb[yy * ui::W + sx] : bb[yy * ui::W + xx];
          if (a >= 255) { fb[yy * ui::W + xx] = src; continue; }
          int r, g, b;
          ui::unpack(src, r, g, b);
          ui::blendPx(fb[yy * ui::W + xx], r, g, b, a);
        }
      }
    }
    ui::drawKcal(*frame, m, th, easeOut(t / 900.f), true);
    presentAll();
    pumpImprov();
    if (t >= total) break;
  }
  copyAll(frame, full);
  presentAll();
}

// 두 페이지를 나란히 놓고 offset만큼 밀기
static void composeSlide(LGFX_Sprite* a, LGFX_Sprite* b, int off) {
  uint16_t* f = (uint16_t*)frame->getBuffer();
  uint16_t* pa = (uint16_t*)a->getBuffer();
  uint16_t* pb = b ? (uint16_t*)b->getBuffer() : nullptr;
  const int W = ui::W;
  uint16_t fill = ui::pack(6, 8, 20);
  for (int y = 0; y < ui::H; y++) {
    uint16_t* fr = f + y * W;
    uint16_t* ra = pa + y * W;
    uint16_t* rb = pb ? pb + y * W : nullptr;
    if (off <= 0) {
      int n = W + off;
      memcpy(fr, ra - off, n * 2);
      if (rb) memcpy(fr + n, rb, (-off) * 2);
      else for (int x = n; x < W; x++) fr[x] = fill;
    } else {
      if (rb) memcpy(fr, rb + (W - off), off * 2);
      else for (int x = 0; x < off; x++) fr[x] = fill;
      memcpy(fr + off, ra, (W - off) * 2);
    }
  }
}
static void slideTo(int from, int to, int startOff) {
  // to가 오른쪽(다음)이면 왼쪽으로 밀림
  int dir = (to > from) ? -1 : 1;
  LGFX_Sprite* a = pool[from];
  LGFX_Sprite* b = pool[to];
  float s0 = (float)startOff, s1 = (float)(dir * ui::W);
  uint32_t t0 = millis();
  const float dur = 260.f;
  while (true) {
    float t = (millis() - t0) / dur;
    float e = easeOut(t);
    int off = (int)(s0 + (s1 - s0) * e);
    if (off <= -ui::W) off = -ui::W + 1;
    if (off >= ui::W) off = ui::W - 1;
    composeSlide(a, b, off);
    presentAll();
    pumpImprov();
    if (t >= 1) break;
  }
  curPage = to;
  copyAll(frame, pool[to]);
  lastClock = 0;
  presentAll();
}
static void snapBack(int from, int neighbor, int startOff) {
  LGFX_Sprite* a = pool[from];
  LGFX_Sprite* b = (neighbor >= 0) ? pool[neighbor] : nullptr;
  uint32_t t0 = millis();
  while (true) {
    float t = (millis() - t0) / 200.f;
    int off = (int)(startOff * (1 - easeOut(t)));
    composeSlide(a, b, off);
    presentAll();
    if (t >= 1) break;
  }
  copyAll(frame, a);
  lastClock = 0;
  presentAll();
}

static void refreshNow(bool showSpinner);

static void handleTouch() {
  uint16_t x, y;
  if (!lcd.getTouch(&x, &y)) return;
  lastInteract = millis();
  int sx = x, dx = 0, lastX = x, misses = 0;
  uint32_t t0 = millis(), lastMove = millis();
  float vel = 0;
  bool dragging = false;
  while (true) {
    pumpImprov();
    if (lcd.getTouch(&x, &y)) {
      misses = 0;
      uint32_t now = millis();
      if ((int)x != lastX) { vel = vel * 0.6f + 0.4f * ((int)x - lastX) / (float)(now - lastMove + 1); lastMove = now; lastX = x; }
      dx = (int)x - sx;
      if (!dragging && abs(dx) > 12) dragging = true;
      if (dragging) {
        int nb = dx < 0 ? curPage + 1 : curPage - 1;
        bool has = nb >= 0 && nb < (int)pages.size();
        int off = has ? dx : dx / 4;
        if (off <= -ui::W) off = -ui::W + 1;
        if (off >= ui::W) off = ui::W - 1;
        composeSlide(pool[curPage], has ? pool[nb] : nullptr, off);
        presentAll();
      } else if (millis() - t0 > 2000) {
        refreshNow(true);
        while (lcd.getTouch(&x, &y)) delay(20);
        return;
      }
    } else if (++misses > 3) {
      break;
    }
    delay(8);
  }
  if (!dragging) return;
  int nb = dx < 0 ? curPage + 1 : curPage - 1;
  bool has = nb >= 0 && nb < (int)pages.size();
  int off = has ? dx : dx / 4;
  bool go = has && (abs(dx) > ui::W / 5 || (fabsf(vel) > 0.5f && (vel < 0) == (dx < 0)));
  if (go) slideTo(curPage, nb, off);
  else snapBack(curPage, has ? nb : -1, off);
  lastInteract = millis();
}

static void showPages(bool intro) {
  if (pages.empty()) return;
  if (intro) playIntro(curPage);
  else { copyAll(frame, pool[curPage]); presentAll(); }
  lastClock = 0;
  lastInteract = millis();
  setState(ST_SHOW);
}

static void refreshNow(bool showSpinner) {
  if (WiFi.status() != WL_CONNECTED) return;
  if (showSpinner) {
    statusWday = weekdayFromDays(todayDays());
    showStatus(ui::ICON_SPINNER, "급식 정보 불러오는 중", "NEIS 교육정보 개방 포털");
  }
  std::vector<Meal> fresh;
  String err;
  bool ok = false;
  for (int attempt = 0; attempt < 3 && !ok; attempt++) {
    ok = fetchMeals(fresh, err);
    if (!ok) { uint32_t t = millis(); while (millis() - t < 1500) { if (showSpinner) animateSpinner(); pumpImprov(); delay(10); } }
  }
  lastFetch = millis();
  if (!ok) {
    if (fetchedOnce) {  // 이전 데이터 유지, 5분 뒤 재시도
      int today = todayDays();
      while (!meals.empty() && meals[0].days < today) meals.erase(meals.begin());
      lastFetch = millis() - REFRESH_MS + 5UL * 60UL * 1000UL;
      buildPages();
      showPages(false);
      return;
    }
    showStatus(ui::ICON_ERROR, "급식 정보를 못 불러왔어요", std::string("잠시 후 다시 시도합니다\n") + err.c_str());
    setState(ST_ERROR);
    return;
  }
  meals = fresh;
  fetchedOnce = true;
  buildPages();
  showPages(true);
}

// ---------------- 실시간 갱신 ----------------
static void updateClock() {
  if (millis() - lastClock < 1000 && lastClock != 0) return;
  lastClock = millis();
  struct tm t;
  if (!localNow(t) || pages.empty()) return;
  const Page& p = pages[curPage];
  if (p.type == PG_NOMEAL) {
    const ui::Theme& th = ui::themeFor(weekdayFromDays(todayDays()));
    copyRect(frame, pool[curPage], ui::BIGCLOCK_X, ui::BIGCLOCK_Y, ui::BIGCLOCK_W, ui::BIGCLOCK_H);
    ui::drawBigClock(*frame, t.tm_hour, t.tm_min, t.tm_sec, th);
    presentRect(ui::BIGCLOCK_X, ui::BIGCLOCK_Y, ui::BIGCLOCK_W, ui::BIGCLOCK_H);
  } else {
    const ui::Theme& th = ui::themeFor(meals[p.meal].wday);
    copyRect(frame, pool[curPage], ui::CLOCK_X, ui::CLOCK_Y, ui::CLOCK_W, ui::CLOCK_H);
    ui::drawSmallClock(*frame, t.tm_hour, t.tm_min, th);
    presentRect(ui::CLOCK_X, ui::CLOCK_Y, ui::CLOCK_W, ui::CLOCK_H);
  }
  // 밤에는 화면을 어둡게
  static int lastBright = -1;
  int b = (t.tm_hour >= 22 || t.tm_hour < 6) ? 40 : 255;
  if (b != lastBright) { lcd.setBrightness(b); lastBright = b; }
}

// ---------------- setup / loop ----------------
void setup() {
  Serial.begin(115200);
#ifdef HAS_USB_SERIAL
  USBSerial.begin(115200);
#endif
  lcd.init();
  lcd.setBrightness(0);
  lcd.fillScreen((uint32_t)0x000000u);

  frame = newSprite();
  base = newSprite();
  if (!frame || !base) {
    lcd.setBrightness(255);
    lcd.setTextColor((uint32_t)0xFFFFFFu);
    lcd.drawString("PSRAM error", 20, 20);
    while (true) delay(1000);
  }
  ui::detectByteOrder(*frame);

  for (ImprovSerial* imp : {&improvUart
#ifdef HAS_USB_SERIAL
                            , &improvUsb
#endif
       }) {
    imp->fwVersion = FW_VERSION;
    imp->onWifi = onImprovWifi;
    imp->isConnected = []() { return WiFi.status() == WL_CONNECTED; };
  }
  improvUart.begin(&Serial);
#ifdef HAS_USB_SERIAL
  improvUsb.begin(&USBSerial);
#endif

  statusWday = 1;
  showStatus(ui::ICON_BOWL, "황남초 급식", "오늘은 뭐 먹지?");
  for (int b = 0; b <= 255; b += 15) { lcd.setBrightness(b); delay(12); }
  lcd.setBrightness(255);

  configTzTime("KST-9", "pool.ntp.org", "time.google.com", "kr.pool.ntp.org");
  prefs.begin("meal", false);
  wifiSsid = prefs.getString("ssid", FALLBACK_SSID);
  wifiPass = prefs.getString("pass", FALLBACK_PASS);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  uint32_t t0 = millis();
  while (millis() - t0 < 1200) { pumpImprov(); delay(10); }

  if (wifiSsid.length() == 0) {
    showStatus(ui::ICON_WIFI, "Wi-Fi 설정이 필요해요", "USB를 연결한 채로 설치 사이트에서\n[Wi-Fi 연결]을 눌러 주세요");
    setState(ST_NEED_WIFI);
  } else {
    startConnect();
  }
}

void loop() {
  pumpImprov();
  switch (state) {
    case ST_BOOT:
    case ST_NEED_WIFI:
      break;
    case ST_CONNECTING:
      animateSpinner();
      if (WiFi.status() == WL_CONNECTED) {
        setState(ST_LOADING);
      } else if (millis() - stateSince > 25000) {
        showStatus(ui::ICON_ERROR, "Wi-Fi에 연결하지 못했어요",
                   std::string(wifiSsid.c_str()) + "\n자동으로 다시 시도합니다");
        setState(ST_ERROR);
      }
      break;
    case ST_LOADING: {
      animateSpinner();
      if (!timeReady) {
        struct tm t;
        if (localNow(t)) timeReady = true;
        else if (millis() - stateSince < 15000) break;
      }
      refreshNow(true);
      break;
    }
    case ST_ERROR:
      if (millis() - stateSince > 30000) {
        if (WiFi.status() == WL_CONNECTED) setState(ST_LOADING);
        else startConnect();
      }
      break;
    case ST_SHOW:
      handleTouch();
      updateClock();
      if (curPage != homePage && millis() - lastInteract > IDLE_HOME_MS) {
        int step = homePage > curPage ? 1 : -1;
        while (curPage != homePage) slideTo(curPage, curPage + step, 0);
        lastInteract = millis();
      }
      if (todayDays() != builtDay && todayDays() != 0) refreshNow(false);
      else if (millis() - lastFetch > REFRESH_MS) refreshNow(false);
      break;
  }
  delay(5);
}
