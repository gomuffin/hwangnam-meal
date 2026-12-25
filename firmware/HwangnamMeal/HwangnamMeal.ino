/*
  황남초등학교 오늘의 급식 디스플레이
  보드 : (기본) Waveshare ESP32-S3-Touch-LCD-7 — 7인치 800x480, "UART" USB-C 단자로 PC와 연결
         (-DBOARD_SQUARE4) ESP32-4848S040 — 4인치 480x480
  데이터: NEIS 교육정보 개방 포털 급식식단정보 API

  - 웹 설치 사이트에서 USB로 설치하고 Wi-Fi를 넣으면 바로 동작합니다 (Improv Serial).
  - 좌우로 밀면 다음/이전 급식, 2초 길게 누르면 새로 고침.
  - 화면을 톡 누르면 메뉴: 급식 · 오늘 일정(구글 달력) · 타이머 · 발표 뽑기 · 바로가기 · 설정
*/
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <nvs.h>
#include <nvs_flash.h>
#include <ArduinoJson.h>
#include <time.h>
#include "board.h"
#include <WebServer.h>
#include <LittleFS.h>
#include <algorithm>
#include <esp_heap_caps.h>
#include <esp_now.h>
#include "ui.h"
#include "apps.h"
#include "game.h"
#include "article.h"
#include "clocks.h"
#include "photoframe.h"
#include "moods.h"
#include "weather.h"
#include "buddy.h"
#include "quote.h"
#include "pcview.h"
#include "lock.h"
#include "detail.h"
#include <WiFiUdp.h>
#include "quotes.h"
#include "wifi_ui.h"
#include "webpage.h"
#include "improv.h"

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
Board board;
LGFX_Sprite* frame = nullptr;   // 화면에 내보내는 합성 버퍼
LGFX_Sprite* base = nullptr;    // 애니메이션용 바탕
std::vector<LGFX_Sprite*> pool; // 페이지 캐시
Preferences prefs;
ImprovSerial improvUart;

enum PageType { PG_MEAL, PG_NOMEAL };
struct Page { PageType type; int meal; };
std::vector<Meal> meals;
std::vector<Page> pages;
int curPage = 0, homePage = 0, builtDay = -1;

// 메뉴에서 여는 앱
enum App { APP_MEAL, APP_HOME, APP_TIMER, APP_SCHED, APP_PICK, APP_LINKS, APP_QR, APP_SETTINGS, APP_NEWS, APP_GAME, APP_ARTICLE, APP_CLOCK, APP_FRAME, APP_WEATHER, APP_BUDDY, APP_WIFI, APP_QUOTE, APP_PCVIEW, APP_LOCK, APP_CLASS, APP_SOUND };
App app = APP_MEAL;
int homeMinute = -1, lastBright = -1, clockSec = -1, clockStyle = 0;
App qrBack = APP_LINKS;              // QR 화면에서 돌아갈 곳

// 뉴스
std::vector<ui::NewsItem> newsItems;
uint32_t newsAt = 0;
bool newsOk = false;
int newsPage = 0;

// 기사 읽기
Article art;
std::vector<ui::ArtRow> artRows;
std::vector<int> artPages;
std::string artJpg;
int artPage = 0, artIdx = 0, artImgW = 0;
float artScale = 1;

// 게임
game::Game gm;
uint32_t gmLast = 0;
bool gmPrevDown = false;

// 설정값 (기기에만 저장)
struct NSchema { String id, src, title, date, check, status, prio; std::vector<String> dates, texts, tags; };
NSchema nsSched, nsTodo;
String cfgNtok, cfgNdb, cfgNtd;      // 노션 토큰, 일정 DB, 할 일 DB
String cfgCal;                       // 구글 달력 Apps Script 주소
String cfgWxName = "경주";             // 날씨 지역 이름
float cfgWxLat = 35.8562f, cfgWxLon = 129.2247f;
ui::WxData wx;
bool wxOk = false;
uint32_t wxAt = 0;
int wxPage = 0;
String cfgNews;                      // 뉴스 RSS 주소
static const char* DEFAULT_NEWS = "https://www.yna.co.kr/rss/news.xml";                        // 본문을 읽을 수 있는 언론사 RSS
static const char* GOOGLE_NEWS = "https://news.google.com/rss?hl=ko&gl=KR&ceid=KR:ko";          // 예비 (제목만)
int cfgPclkMHz = 8;                    // 4인치 화면 클럭(MHz). 높으면 덜 깜빡이지만 줄이 깨질 수 있음
bool cfgPclkInv = false;             // 화면 신호 반전 (자글거리는 점이 보일 때)
int cfgCount = 25;                   // 학생 수
std::string cfgMemo, cfgTtab;          // 알림장, 요일별 시간표
int cfgTtStart = 540, cfgTtCl = 40, cfgTtBk = 10, cfgTtLu = 50;  // 교시 설정(분)
struct MaItem {
  int kind = 0;  // 0 label, 1 counter, 2 button, 3 timer, 4 pick
  std::string text, var;
  int step = 1, sec = 60;
  std::vector<std::string> act, list;
  uint32_t endAt = 0;
  bool run = false;
  bool done = false;
};
static int cfgRestoredShow = 0;
static void clLoadCfg();
static void clSaveForm();
std::vector<std::string> cfgNames;   // 학생 이름 (선택)
std::vector<ui::Link> cfgLinks;      // 바로가기

// 타이머
uint32_t tmTotal = 5UL * 60000UL, tmRemain = 5UL * 60000UL, tmEndAt = 0, tmLastDraw = 0;
bool tmRunning = false, tmDone = false, tmBlink = false;
int tmPreset = 5;

// 일정
std::vector<ui::Event> schedEv[2];
std::vector<ui::Event> weekEv[7];
std::vector<ui::TodoItem> todoItems;
std::vector<ui::Event> nwTmp[7];        // 백그라운드에서 받은 결과(화면은 완료 뒤에 바꿔 끼움)
std::vector<ui::TodoItem> ntTmp;
volatile int njState = 0;               // 0 쉼, 1 받는 중, 2 성공, 3 실패
int njKind = 0;                         // 2 주간 일정, 3 할 일
String njErr;
uint32_t weekErrAt = 0, todoErrAt = 0;
String weekErr, todoErr;
uint32_t weekAt = 0, todoAt = 0;
bool weekOk = false, todoOk = false;
int schedMode = 0;  // 0 오늘 1 내일 2 주간 3 할 일
uint32_t schedAt[2] = {0, 0};
bool schedOk[2] = {false, false}, schedTomorrow = false;

// 발표 뽑기
std::vector<int> pickPool;
int pickLast = 0;
bool pickNoRepeat = true;

// 바로가기 / 설정 웹페이지
int linkSel = 0;
WebServer server(80);
String setPin;
bool serverOn = false;

static void openApp(App a);
static void openArticle(int idx);
static void drawNews(const std::string& msg);
static void sendOpenUrl(const std::string& url);
static void goMeal();
static void goStart();
static volatile uint32_t resyncReqAt = 0;  // 네트워크 작업 직후 화면 신호를 한 번 바로잡도록 요청한 시각
static bool hasResume = false;
static int resumeApp = 0;
static void resumeNow();
static void leaveApps();

enum AppState { ST_BOOT, ST_NEED_WIFI, ST_CONNECTING, ST_LOADING, ST_SHOW, ST_ERROR };
AppState state = ST_BOOT;
String wifiSsid, wifiPass;
uint32_t stateSince = 0, lastFetch = 0, lastInteract = 0, lastClock = 0, lastSpin = 0;
bool fetchedOnce = false, timeReady = false;
int statusWday = 1;

// ---------------- 유틸 ----------------
static void pumpImprov() {
  improvUart.loop();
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
static void presentAll() { board.pushFull((const uint16_t*)frame->getBuffer()); }
static void presentRect(int x, int y, int w, int h) { board.pushRect((const uint16_t*)frame->getBuffer(), x, y, w, h); }
static void copyAll(LGFX_Sprite* dst, LGFX_Sprite* src) {
  memcpy(dst->getBuffer(), src->getBuffer(), ui::W * ui::H * 2);
}
static void copyRect(LGFX_Sprite* dst, LGFX_Sprite* src, int x, int y, int w, int h) {
  uint16_t* d = (uint16_t*)dst->getBuffer();
  uint16_t* s = (uint16_t*)src->getBuffer();
  for (int yy = y; yy < y + h; yy++) memcpy(d + yy * ui::W + x, s + yy * ui::W + x, w * 2);
}
static LGFX_Sprite* newSprite() {
  auto* s = new LGFX_Sprite();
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
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < timeoutMs) {
    animateSpinner();
    delay(10);
  }
  return WiFi.status() == WL_CONNECTED;
}
static bool onImprovWifi(const String& ssid, const String& pass) {
  leaveApps();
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
  for (int i = 0; i < (int)meals.size() && pages.size() < (size_t)(ui::WIDE ? 4 : 7); i++) pages.push_back({PG_MEAL, i});  // 7인치는 화면 1장이 768KB라 4장까지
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
  if (!board.getTouch(&x, &y)) return;
  lastInteract = millis();
  int sx = x, dx = 0, lastX = x, misses = 0;
  uint32_t t0 = millis(), lastMove = millis();
  float vel = 0;
  bool dragging = false;
  while (true) {
    pumpImprov();
    if (board.getTouch(&x, &y)) {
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
        while (board.getTouch(&x, &y)) delay(20);
        return;
      }
    } else if (++misses > 3) {
      break;
    }
    delay(8);
  }
  if (!dragging) {
    if (millis() - t0 < 700) { if (hasResume) resumeNow(); else openApp(APP_HOME); }  // 톡 누르면 (화면보호기 전 메뉴가 있으면 그곳으로) 메뉴
    return;
  }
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
// 밤에는 화면을 어둡게 (밝기 조절이 되는 보드만)
static void nightDim(const struct tm& t) {
  if (!Board::CAN_DIM) return;
  int b = (t.tm_hour >= 22 || t.tm_hour < 6) ? 40 : 255;
  if (b != lastBright) { board.setBrightness((uint8_t)b); lastBright = b; }
}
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
  nightDim(t);
}

// ================================================================ 메뉴와 앱
static int nowWday() {
  int d = todayDays();
  return d ? weekdayFromDays(d) : 1;
}
static std::string dayTitle(int offset) {
  int d = todayDays();
  if (!d) return std::string();
  d += offset;
  int y, m, dd;
  civilFromDays(d, y, m, dd);
  char b[48];
  snprintf(b, sizeof b, "%d월 %d일 %s요일", m, dd, weekdayName(weekdayFromDays(d)));
  return std::string(b);
}

// 손을 뗄 때까지 기다렸다가 '톡' 누른 위치를 돌려줌 (끌었으면 false)
static int remTapX = -1, remTapY = -1;  // 무선 리모컨이 만든 가상 터치
static bool tapFromRemote = false;
static bool waitTap(int& tx, int& ty) {
  if (remTapX >= 0) {
    tx = remTapX;
    ty = remTapY;
    remTapX = remTapY = -1;
    lastInteract = millis();
    tapFromRemote = true;
    return true;
  }
  tapFromRemote = false;
  uint16_t x, y;
  if (!board.getTouch(&x, &y)) return false;
  int sx = x, sy = y, lx = x, ly = y, misses = 0;
  while (misses <= 2) {  // 손을 뗀 것을 빨리 알아채도록 짧게 확인(반응 속도)
    if (board.getTouch(&x, &y)) { misses = 0; lx = x; ly = y; }
    else misses++;
    pumpImprov();
    delay(5);
  }
  lastInteract = millis();
  if (abs(lx - sx) > 24 || abs(ly - sy) > 24) return false;
  tx = sx;
  ty = sy;
  return true;
}


// ---------------- 액자 / 무드등 ----------------
static bool fsReady = false, frMood = false, frEmpty = false;
static std::vector<String> frFiles;
static int frIdx = -1;
static uint32_t frNextAt = 0, frMoodAt = 0;
static String cfgLock;  // 화면 잠금 번호(4자리, 비우면 사용 안 함)
static String lkIn;
static std::string lkMsg;
static int cfgRemCode = 1234;  // 무선 리모컨 코드(0=끔)
static volatile uint32_t remRxAll = 0, remRxOk = 0, remRxAt = 0;
static volatile uint16_t remLastCode = 0;
static volatile uint8_t wfLastReason = 0;
static volatile uint16_t wfDrops = 0;
static volatile bool remReinit = false;
static int cfgStart = 0;  // 첫 화면: 0 급식, 1 메뉴, 2 시계, 3 날씨, 4 사진 액자, 5 버디, 6 한마디
static int cfgBuddy = 5;  // 대기 화면(데스크 버디)이 나타나기까지 분(0=사용 안 함)
static int cfgFrInt = 10, cfgFrAuto = 0, cfgNightS = 21, cfgNightE = 6, cfgMood = 0, cfgMoodLv = 3;
static bool cfgFrRand = false, cfgNightAuto = true;
static const int FR_MAX = 100, FR_STEPS = 9;

static void loadFrameCfg() {
  cfgBuddy = constrain(prefs.getInt("bdmin", 5), 0, 120);
  cfgStart = constrain(prefs.getInt("start", 0), 0, 6);
  cfgRemCode = constrain(prefs.getInt("rcode", 1234), 0, 9999);
  cfgLock = prefs.getString("lock", "");
  if (cfgLock.length() != 4) cfgLock = "";
  cfgFrInt = constrain(prefs.getInt("fint", 10), 3, 3600);
  cfgFrRand = prefs.getBool("frand", false);
  cfgFrAuto = constrain(prefs.getInt("fauto", 0), 0, 120);
  cfgNightAuto = prefs.getBool("nauto", true);
  cfgNightS = constrain(prefs.getInt("nS", 21), 0, 23);
  cfgNightE = constrain(prefs.getInt("nE", 6), 0, 23);
  cfgMood = constrain(prefs.getInt("mood4", 4), 0, 10);  // 기본: 별빛
  cfgMoodLv = constrain(prefs.getInt("mlv", 3), 1, 5);
}
static bool frMount() {
  if (!fsReady) {
    fsReady = LittleFS.begin(true, "/littlefs", 10, "spiffs");
    if (fsReady && !LittleFS.exists("/p")) LittleFS.mkdir("/p");
  }
  return fsReady;
}
static void frScan() {
  frFiles.clear();
  if (frMount()) {
    File d = LittleFS.open("/p");
    if (d) {
      for (File f = d.openNextFile(); f; f = d.openNextFile()) {
        String n = f.name();
        int sl = n.lastIndexOf('/');
        if (sl >= 0) n = n.substring(sl + 1);
        if (!f.isDirectory() && n.endsWith(".jpg")) frFiles.push_back(n);
      }
      d.close();
    }
    std::sort(frFiles.begin(), frFiles.end(), [](const String& a, const String& b) { return a < b; });
  }
  prefs.putInt("pcnt", (int)frFiles.size());
}
static bool isNightNow() {
  struct tm t;
  if (!localNow(t) || cfgNightS == cfgNightE) return false;
  int h = t.tm_hour;
  return cfgNightS < cfgNightE ? (h >= cfgNightS && h < cfgNightE) : (h >= cfgNightS || h < cfgNightE);
}
static bool frLoadImage(const String& name) {
  File f = LittleFS.open(String("/p/") + name, "r");
  if (!f) return false;
  size_t n = f.size();
  if (n < 100 || n > 600000) { f.close(); return false; }
  uint8_t* buf = (uint8_t*)heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  if (!buf) { f.close(); return false; }
  size_t got = f.read(buf, n);
  f.close();
  base->fillScreen(0);
  bool ok = (got == n) && base->drawJpg(buf, n, 0, 0, ui::W, ui::H);
  heap_caps_free(buf);
  return ok;
}
// base 그림을 밝기 t/32로 화면에 내보냄
static void frShow(int t) {
  pf::scaleCopy((uint16_t*)frame->getBuffer(), (const uint16_t*)base->getBuffer(), (size_t)ui::W * ui::H, t, ui::g_swap);
  presentAll();
}
static void frFade(bool fadeIn) {
  for (int i = 1; i <= FR_STEPS; i++) {
    int t = (int)(32.0f * easeOut((float)i / FR_STEPS));
    frShow(fadeIn ? t : 32 - t);
  }
}
static void frMoodBrightness() {
  static const uint8_t BL[5] = {12, 30, 70, 140, 235};
  if (Board::CAN_DIM) { board.setBrightness(BL[cfgMoodLv - 1]); lastBright = -1; }
}
static void frNextPhoto(bool first) {
  int n = (int)frFiles.size();
  if (n == 0) return;
  if (!first) frFade(false);
  int idx;
  if (cfgFrRand && n > 1) {
    idx = (int)random((long)n);
    if (idx == frIdx) idx = (idx + 1) % n;
  } else {
    idx = (frIdx + 1) % n;
  }
  bool ok = false;
  for (int tries = 0; tries < 4 && !ok; tries++) {
    ok = frLoadImage(frFiles[idx]);
    if (!ok) idx = (idx + 1) % n;
  }
  frIdx = idx;
  if (!ok) base->fillScreen(0);
  frFade(true);
}
static void frShowEmpty() {
  ui::renderStatus(*base, nowWday(), ui::ICON_ERROR, "사진이 없어요", "[설정]에서 사진을 올려 주세요");
  copyAll(frame, base);
  presentAll();
}
static void frEnterPhotos(bool fromMood) {
  frMood = false;
  if (Board::CAN_DIM) { board.setBrightness(255); lastBright = -1; }
  if (frFiles.empty()) { frEmpty = true; frShowEmpty(); return; }
  frEmpty = false;
  if (fromMood) { copyAll(base, frame); frFade(false); }
  frNextPhoto(true);
  frNextAt = millis() + (uint32_t)cfgFrInt * 1000UL;
}
static void frEnterMood() {
  if (!frMood && !frEmpty && frIdx >= 0 && frNextAt != 0) frFade(false);
  frMood = true;
  frMoodBrightness();
  frMoodAt = 0;
}
static void frStart() {
  frScan();
  frIdx = -1;
  frNextAt = 0;
  frMood = false;
  if (cfgNightAuto && isNightNow()) { frEnterMood(); return; }
  frEnterPhotos(false);
}
static void frLeave() {
  frMood = false;
  if (Board::CAN_DIM) { board.setBrightness(255); lastBright = -1; }
}
static void frMoodTick() {
  if (millis() - frMoodAt < (cfgMood == 4 ? 70UL : (cfgMood >= 5 ? 90UL : 110UL))) return;
  frMoodAt = millis();
  float k = 1.0f;
  if (!Board::CAN_DIM) { static const float SC[5] = {0.10f, 0.18f, 0.32f, 0.55f, 0.85f}; k = SC[cfgMoodLv - 1]; }
  if (cfgMood >= 5) ui::drawMoodNew(*frame, cfgMood, k, millis());
  else pf::drawMood(*frame, cfgMood, k, millis(), ui::W, ui::H);
  struct tm t;
  if (localNow(t)) {
    char b[8];
    snprintf(b, sizeof b, "%02d:%02d", t.tm_hour, t.tm_min);
    if (cfgMood >= 4) {
      // 큰 시각을 은은하게 빛나게(천천히 숨 쉬듯): 큰 시각을 은은하게 빛나게(천천히 숨 쉬듯)
      float pulse = 0.88f + 0.12f * sinf(millis() / 1000.0f * 6.2832f / 7.0f);
      const int cx = ui::W / 2, cy = ui::H / 2 - 18;
      uint32_t glow = pf::toU32({120, 150, 230}, k * 0.22f * pulse);
      for (int d = 0; d < 4; d++) {
        static const int DX[4] = {-3, 3, 0, 0}, DY[4] = {0, 0, -3, 3};
        ui::text(*frame, FONT_CLOCK, b, cx + DX[d], cy + DY[d], glow, ui::TD::middle_center);
      }
      ui::text(*frame, FONT_CLOCK, b, cx, cy, pf::toU32({215, 228, 255}, k * 0.8f * pulse), ui::TD::middle_center);
      char dt[40];
      snprintf(dt, sizeof dt, "%d월 %d일 %s요일", t.tm_mon + 1, t.tm_mday, weekdayName(t.tm_wday));
      ui::text(*frame, FONT_LABEL, dt, cx, cy + 86, pf::toU32({150, 170, 215}, k * 0.7f), ui::TD::middle_center);
    } else {
      uint32_t c = pf::toU32({255, 235, 210}, k * 0.8f);
      ui::text(*frame, FONT_LABEL, b, ui::W / 2, ui::H - 34, c, ui::TD::middle_center);
    }
  }
  presentAll();
}
static void frTick() {
  bool wantMood = cfgNightAuto && isNightNow();
  if (wantMood != frMood) {
    if (wantMood) frEnterMood();
    else frEnterPhotos(true);
    return;
  }
  if (frMood) { frMoodTick(); return; }
  if (frEmpty) return;
  if (millis() >= frNextAt) {
    frNextPhoto(false);
    frNextAt = millis() + (uint32_t)cfgFrInt * 1000UL;
  }
  struct tm t;
  if (!cfgNightAuto && localNow(t)) nightDim(t);
}
static bool frameAutoDue() {
  uint32_t idle = millis() - lastInteract;
  if (cfgNightAuto && idle > 60000UL && isNightNow()) return true;
  return cfgFrAuto > 0 && prefs.getInt("pcnt", 0) > 0 && idle > (uint32_t)cfgFrAuto * 60000UL;
}

// ---------------- 데스크 버디(대기 화면) ----------------
static ui::BuddyView bdView;
static uint32_t bdLast = 0, bdStart = 0, bdMoodUntil = 0, bdNextMood = 0, bdNextBlink = 0, bdBlinkAt = 0, bdNextLook = 0, bdMsgUntil = 0, bdNextMsg = 0;
static float bdTx = 0, bdTy = 0;
static const char* bdPickMsg() {
  struct tm t;
  int h = localNow(t) ? t.tm_hour : -1;
  static const char* GEN[] = {"오늘도 힘내요!", "물 한 잔 마실까요?", "잠깐 스트레칭!", "활짝 웃어 봐요 :)", "여기 있어요~", "심심해요. 눌러 주세요!"};
  int r = (int)random(100);
  if (h >= 7 && h < 9 && r < 60) return "좋은 아침이에요!";
  if (h >= 12 && h < 14 && r < 60) return "점심 맛있게 드세요!";
  if (h >= 15 && h < 18 && r < 40) return "오늘도 수고했어요";
  if ((h >= 21 || (h >= 0 && h < 5)) && r < 60) return "이제 쉬어요. 안녕히!";
  return GEN[random(6)];
}
static void buddyStart() {
  uint32_t now = millis();
  bdStart = bdLast = now;
  bdView = ui::BuddyView();
  bdTx = bdTy = 0;
  bdNextBlink = now + 1800;
  bdBlinkAt = 0;
  bdNextLook = now + 1500;
  bdNextMood = now + 6000;
  bdMoodUntil = 0;
  bdView.msg = bdPickMsg();
  bdMsgUntil = now + 5000;
  bdNextMsg = now + 40000;
}
static void buddyTick() {
  uint32_t now = millis();
  if (now - bdLast < 40) return;
  float dt = (now - bdLast) / 1000.0f;
  bdLast = now;
  bdView.t = (now - bdStart) / 1000.0f;
  // 오래 두면 졸림
  bool sleepy = now - bdStart > 150000UL;
  if (sleepy) bdView.mood = ui::BM_SLEEPY;
  else {
    if (bdMoodUntil && now > bdMoodUntil) { bdView.mood = ui::BM_NORMAL; bdMoodUntil = 0; }
    if (!bdMoodUntil && now > bdNextMood) {
      static const int M[4] = {ui::BM_HAPPY, ui::BM_SURPRISE, ui::BM_WINK, ui::BM_HAPPY};
      bdView.mood = M[random(4)];
      bdMoodUntil = now + 1800 + random(1200);
      bdNextMood = bdMoodUntil + 5000 + random(9000);
    }
  }
  // 눈 깜빡임
  if (!bdBlinkAt && now > bdNextBlink) { bdBlinkAt = now; }
  if (bdBlinkAt) {
    float p = (now - bdBlinkAt) / 220.0f;
    if (p >= 1.0f) { bdBlinkAt = 0; bdView.lid = 1; bdNextBlink = now + 2200 + random(4500); if (random(5) == 0) bdNextBlink = now + 260; }
    else bdView.lid = fabsf(1.0f - 2.0f * p) * 0.9f + 0.1f;
  } else bdView.lid = 1;
  // 두리번
  if (now > bdNextLook) {
    static const float LX[6] = {0, -1, 1, -0.8f, 0.8f, 0}, LY[6] = {0, 0, 0, -0.8f, -0.8f, 0.8f};
    int k = (int)random(6);
    bdTx = sleepy ? 0 : LX[k];
    bdTy = sleepy ? 0.3f : LY[k];
    bdNextLook = now + 1500 + random(3500);
  }
  float k = 1.0f - expf(-dt * 9.0f);
  bdView.lx += (bdTx - bdView.lx) * k;
  bdView.ly += (bdTy - bdView.ly) * k;
  // 말풍선
  if (!bdView.msg.empty() && now > bdMsgUntil) bdView.msg.clear();
  if (bdView.msg.empty() && now > bdNextMsg && !sleepy) {
    bdView.msg = bdPickMsg();
    bdMsgUntil = now + 4500;
    bdNextMsg = now + 35000 + random(20000);
  }
  struct tm t;
  if (localNow(t)) { bdView.hh = t.tm_hour; bdView.mm = t.tm_min; }
  ui::renderBuddy(*frame, bdView);
  presentAll();
  // 사진 액자 시작 시각이 되었으면 넘어감
  if ((cfgNightAuto && isNightNow() && now - bdStart > 60000UL) ||
      (cfgFrAuto > cfgBuddy && prefs.getInt("pcnt", 0) > 0 && now - bdStart > (uint32_t)(cfgFrAuto - cfgBuddy) * 60000UL))
    openApp(APP_FRAME);
}
static bool buddyDue() { return cfgBuddy > 0 && millis() - lastInteract > (uint32_t)cfgBuddy * 60000UL; }

// ---------------- 기기에서 Wi-Fi 설정 ----------------
static std::vector<ui::WifiNet> wfNets;
static int wfPage = 0, wfStage = 0;  // 0 목록, 1 이름 입력, 2 비밀번호 입력
static std::string wfSsid, wfPw;
static ui::KbState wfKb;
static void drawWfList(const std::string& msg) {
  std::string cur = WiFi.status() == WL_CONNECTED ? std::string(WiFi.SSID().c_str()) : std::string();
  ui::renderWifiList(*frame, nowWday(), wfNets, wfPage, cur, msg);
  presentAll();
}
static void drawWfKb(const std::string& msg) {
  ui::renderWifiKeyboard(*frame, nowWday(), wfStage == 1, wfSsid, wfStage == 1 ? wfSsid : wfPw, wfKb, msg);
  presentAll();
}
static void wfScan() {
  statusWday = nowWday();
  showStatus(ui::ICON_SPINNER, "Wi-Fi 검색 중", "");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);  // 옛 Wi-Fi에 다시 붙으려는 중이면 검색이 실패하므로 잠시 멈춤
  WiFi.disconnect(false, false);
  delay(300);
  int n = WiFi.scanNetworks(false, true);
  for (int t = 0; t < 3 && n <= 0; t++) {  // 실패하거나 0개면 잠시 뒤 다시
    WiFi.scanDelete();
    delay(700);
    n = WiFi.scanNetworks(false, true);
  }
  wfNets.clear();
  for (int i = 0; i < n; i++) {
    String name = WiFi.SSID(i);
    if (name.length() == 0) continue;
    bool dup = false;
    for (auto& e : wfNets) {
      if (e.ssid == name.c_str()) { dup = true; if (WiFi.RSSI(i) > e.rssi) e.rssi = WiFi.RSSI(i); break; }
    }
    if (dup) continue;
    ui::WifiNet w;
    w.ssid = name.c_str();
    w.rssi = WiFi.RSSI(i);
    w.secure = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    wfNets.push_back(w);
  }
  WiFi.scanDelete();
  std::sort(wfNets.begin(), wfNets.end(), [](const ui::WifiNet& a, const ui::WifiNet& b) { return a.rssi > b.rssi; });
  wfPage = 0;
}
static void wfConnect() {
  statusWday = nowWday();
  showStatus(ui::ICON_SPINNER, "Wi-Fi 연결 중", wfSsid);
  String ss = wfSsid.c_str(), pw = wfPw.c_str();
  if (connectBlocking(ss, pw, 20000)) {
    prefs.putString("ssid", ss);
    prefs.putString("pass", pw);
    wifiSsid = ss;
    wifiPass = pw;
    fetchedOnce = false;
    showStatus(ui::ICON_WIFI, "연결됐어요", wfSsid + "\n" + std::string(WiFi.localIP().toString().c_str()));
    delay(1600);
    leaveApps();
    setState(ST_LOADING);
    return;
  }
  showStatus(ui::ICON_ERROR, "연결하지 못했어요", "비밀번호를 확인해 주세요");
  delay(1800);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());  // 원래 쓰던 Wi-Fi로 다시 연결 시도
  if (wfStage == 0) { drawWfList(""); return; }
  wfStage = 2;
  drawWfKb("연결하지 못했어요. 비밀번호를 다시 확인해 보세요");
}
static void wfOpen() {
  wfStage = 0;
  wfSsid.clear();
  wfPw.clear();
  wfKb = ui::KbState();
  wfScan();
  drawWfList("");
}
static void wifiLoop(bool tap, int tx, int ty, bool home) {
  if (home) { openApp(APP_HOME); return; }
  if (!tap) { if (millis() - lastInteract > 300000UL) goStart(); return; }
  lastInteract = millis();
  if (wfStage == 0) {
    int pagesN = ((int)wfNets.size() + ui::WF_PER_PAGE - 1) / ui::WF_PER_PAGE;
    if (pagesN > 1 && ui::hit(ui::wfBtn(1), tx, ty)) { wfPage = (wfPage + 1) % pagesN; drawWfList(""); return; }
    if (pagesN > 1 && ui::hit(ui::wfBtn(0), tx, ty)) { wfPage = (wfPage + pagesN - 1) % pagesN; drawWfList(""); return; }
    if (ui::hit(ui::wfBtn(2), tx, ty)) { wfScan(); drawWfList(""); return; }
    if (ui::hit(ui::wfBtn(3), tx, ty)) { wfStage = 1; wfSsid.clear(); wfPw.clear(); wfKb = ui::KbState(); drawWfKb(""); return; }
    for (int i = 0; i < ui::WF_PER_PAGE; i++) {
      int idx = wfPage * ui::WF_PER_PAGE + i;
      if (idx >= (int)wfNets.size() || !ui::hit(ui::wfRow(i), tx, ty)) continue;
      wfSsid = wfNets[idx].ssid;
      wfPw.clear();
      if (!wfNets[idx].secure) { wfConnect(); return; }
      wfStage = 2;
      wfKb = ui::KbState();
      drawWfKb("");
      return;
    }
    return;
  }
  if (ui::hit(ui::WF_BACK, tx, ty)) { wfStage = 0; drawWfList(""); return; }
  int k = ui::kbHit(wfKb, wfStage == 1, tx, ty);
  if (!k) return;
  std::string& tgt = wfStage == 1 ? wfSsid : wfPw;
  if (k == ui::KB_SHIFT) wfKb.shift = !wfKb.shift;
  else if (k == ui::KB_SYM) { wfKb.sym = !wfKb.sym; wfKb.shift = false; }
  else if (k == ui::KB_SHOW) wfKb.show = !wfKb.show;
  else if (k == ui::KB_BACK) { if (!tgt.empty()) { size_t c = tgt.size() - 1; while (c > 0 && (tgt[c] & 0xC0) == 0x80) c--; tgt.resize(c); } }
  else if (k == ui::KB_ENTER) {
    if (wfStage == 1) {
      if (wfSsid.empty()) { drawWfKb("네트워크 이름을 입력해 주세요"); return; }
      wfStage = 2;
      wfPw.clear();
      wfKb = ui::KbState();
    } else {
      wfConnect();
      return;
    }
  } else if (k >= 32) {
    if (tgt.size() < (wfStage == 1 ? 32u : 63u)) tgt += (char)k;
    wfKb.shift = false;
  }
  drawWfKb("");
}

// ---------------- 설정값 ----------------
static void pickReset() {
  int total = cfgNames.empty() ? cfgCount : (int)cfgNames.size();
  pickPool.clear();
  for (int i = 1; i <= total; i++) pickPool.push_back(i);
  pickLast = 0;
}
static void loadConfig() {
  loadFrameCfg();
  clLoadCfg();
  ui::themeSel() = prefs.getInt("thm", -1);
  ui::decoSel() = prefs.getInt("deco", 1);
  cfgWxName = prefs.getString("wname", "경주");
  if (cfgWxName.length() == 0) cfgWxName = "경주";
  cfgWxLat = prefs.getFloat("wlat", 35.8562f);
  cfgWxLon = prefs.getFloat("wlon", 129.2247f);
  cfgCal = prefs.getString("cal", "");
  cfgNtok = prefs.getString("ntok", "");
  cfgNdb = prefs.getString("ndb", "");
  cfgNtd = prefs.getString("ntd", "");
  cfgNews = prefs.getString("news", DEFAULT_NEWS);
  if (cfgNews.length() == 0 || cfgNews == GOOGLE_NEWS) cfgNews = DEFAULT_NEWS;
  cfgCount = prefs.getInt("count", 25);
  if (cfgCount < 1) cfgCount = 1;
  if (cfgCount > 60) cfgCount = 60;
  cfgNames.clear();
  cfgLinks.clear();
  std::string names = prefs.getString("names", "").c_str();
  size_t a = 0;
  while (a < names.size() && cfgNames.size() < 60) {
    size_t b = names.find('\n', a);
    if (b == std::string::npos) b = names.size();
    std::string line = trim(names.substr(a, b - a));
    if (!line.empty()) cfgNames.push_back(line);
    a = b + 1;
  }
  if (!prefs.isKey("links")) {
    ui::Link l;
    l.name = "급식 설치 사이트";
    l.url = "https://gomuffin.github.io/hwangnam-meal/";
    cfgLinks.push_back(l);
  } else {
    std::string links = prefs.getString("links", "").c_str();
    a = 0;
    while (a < links.size() && cfgLinks.size() < 6) {
      size_t b = links.find('\n', a);
      if (b == std::string::npos) b = links.size();
      std::string line = links.substr(a, b - a);
      size_t t = line.find('\t');
      if (t != std::string::npos) {
        ui::Link l;
        l.name = line.substr(0, t);
        l.url = line.substr(t + 1);
        if (!l.url.empty()) cfgLinks.push_back(l);
      }
      a = b + 1;
    }
  }
}

// ---------------- 메뉴 ----------------
static void drawHome() {
  struct tm t;
  bool ok = localNow(t);
  ui::renderMenu(*frame, nowWday(), dayTitle(0), ok ? t.tm_hour : -1, ok ? t.tm_min : 0);
  presentAll();
  homeMinute = ok ? t.tm_min : -1;
}

// ---------------- 타이머 ----------------
static uint32_t timerRemain() {
  if (!tmRunning) return tmRemain;
  int32_t r = (int32_t)(tmEndAt - millis());
  return r > 0 ? (uint32_t)r : 0;
}
static void drawTimerFull() {
  int wd = nowWday();
  ui::renderTimer(*base, wd, tmRunning, tmDone, tmPreset);
  copyAll(frame, base);
  ui::drawTimerDynamic(*frame, wd, timerRemain(), tmTotal, tmRunning, tmDone, false);
  presentAll();
  tmLastDraw = millis();
}
static void drawTimerTick(bool blink) {
  const ui::Btn a = ui::TM_AREA;
  copyRect(frame, base, a.x, a.y, a.w, a.h);
  ui::drawTimerDynamic(*frame, nowWday(), timerRemain(), tmTotal, tmRunning, tmDone, blink);
  presentRect(a.x, a.y, a.w, a.h);
  tmLastDraw = millis();
}
static void timerSetRemain(uint32_t r) {
  tmRemain = r;
  if (r > tmTotal) tmTotal = r;
  if (tmRunning) tmEndAt = millis() + r;
  tmPreset = 0;
}
static void timerLoop(bool tap, int tx, int ty, bool home) {
  if (tmRunning && timerRemain() == 0) {
    tmRunning = false;
    tmDone = true;
    tmRemain = 0;
    tmBlink = false;
    drawTimerFull();
  }
  if (tmDone) {  // 끝: 화면이 깜빡임. 아무 곳이나 누르면 멈춤
    if (tap) {
      tmDone = false;
      tmRemain = tmTotal;
      if (Board::CAN_DIM) { board.setBrightness(255); lastBright = -1; }
      if (home) openApp(APP_HOME);
      else drawTimerFull();
      return;
    }
    bool blink = ((millis() / 400) % 2) == 0;
    if (blink != tmBlink) {
      tmBlink = blink;
      if (Board::CAN_DIM) board.setBrightness(blink ? 255 : 100);
      drawTimerTick(blink);
    }
    return;
  }
  if (tap) {
    if (home) { openApp(APP_HOME); return; }
    for (int i = 0; i < 4; i++) {
      const ui::Btn b = ui::TM_PRESET[i];
      if (ui::hit(b, tx, ty)) {
        tmPreset = ui::TM_PRESET_MIN[i];
        tmTotal = tmRemain = (uint32_t)tmPreset * 60000UL;
        tmRunning = false;
      }
    }
    const ui::Btn bs = ui::TM_START, bm = ui::TM_MINUS, bp = ui::TM_PLUS, br = ui::TM_RESET;
    if (ui::hit(bs, tx, ty)) {
      if (tmRunning) { tmRemain = timerRemain(); tmRunning = false; }
      else if (tmRemain > 0) { tmEndAt = millis() + tmRemain; tmRunning = true; }
    } else if (ui::hit(bm, tx, ty)) {
      uint32_t r = timerRemain();
      if (r > 60000UL) timerSetRemain(r - 60000UL);
    } else if (ui::hit(bp, tx, ty)) {
      uint32_t r = timerRemain() + 60000UL;
      if (r > 99UL * 60000UL) r = 99UL * 60000UL;
      timerSetRemain(r);
    } else if (ui::hit(br, tx, ty)) {
      tmRunning = false;
      if (tmPreset > 0) tmTotal = (uint32_t)tmPreset * 60000UL;
      tmRemain = tmTotal;
    }
    drawTimerFull();
    return;
  }
  if (tmRunning && millis() - tmLastDraw >= 250) drawTimerTick(false);
}

// ---------------- 오늘 일정 (구글 달력) ----------------
static bool fetchSchedule(int offset, std::vector<ui::Event>& out, String& err) {
  std::string u = cfgCal.c_str();
  u += (u.find('?') == std::string::npos) ? "?" : "&";
  u += offset ? "d=1" : "d=0";
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(15000);
  http.setConnectTimeout(10000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);  // Apps Script는 다른 주소로 넘겨 줌
  if (!http.begin(client, String(u.c_str()))) { err = "달력 주소를 확인해 주세요"; return false; }
  int code = http.GET();
  if (code != 200) { err = "서버 응답 " + String(code); http.end(); return false; }
  String body = http.getString();
  http.end();
  JsonDocument doc;
  if (deserializeJson(doc, body)) { err = "달력 주소가 맞는지 확인해 주세요"; return false; }
  JsonArray arr = doc["events"];
  if (arr.isNull()) { err = "달력 주소가 맞는지 확인해 주세요"; return false; }
  out.clear();
  for (JsonObject o : arr) {
    ui::Event e;
    e.start = std::string(o["s"] | "");
    e.end = std::string(o["e"] | "");
    e.title = std::string(o["t"] | "");
    e.allDay = o["a"] | false;
    if (!e.title.empty()) out.push_back(e);
    if (out.size() >= 20) break;
  }
  return true;
}
// ---- 노션 ----
static String nid(const String& in) {  // 주소나 아이디에서 32자리 아이디만 뽑음
  String h;
  int q = in.indexOf('?');
  String t = q >= 0 ? in.substring(0, q) : in;
  for (int i = t.length() - 1; i >= 0 && h.length() < 32; i--) {
    char c = t[i];
    if (isxdigit((unsigned char)c)) h = String(c) + h;
    else if (c == '-') continue;
    else if (h.length() > 0) break;
  }
  return h.length() == 32 ? h : String("");
}
static bool notionCall(const char* method, const String& path, const String& body, JsonDocument& out, const JsonDocument* filter, String& err) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(20000);
  http.setConnectTimeout(10000);
  if (!http.begin(client, String("https://api.notion.com") + path)) { err = "연결 실패"; return false; }
  http.addHeader("Authorization", String("Bearer ") + cfgNtok);
  http.addHeader("Notion-Version", "2022-06-28");
  http.addHeader("Content-Type", "application/json");
  int code = body.length() || String(method) != "GET" ? http.sendRequest(method, body) : http.GET();
  if (code != 200) {
    err = code == 401 ? "토큰이 맞지 않아요" : code == 404 ? "찾을 수 없어요(노션에서 이 DB에 연결 추가했는지 확인)" : "노션 응답 " + String(code);
    http.end();
    return false;
  }
  String resp = http.getString();
  http.end();
  DeserializationError e = filter ? deserializeJson(out, resp, DeserializationOption::Filter(*filter)) : deserializeJson(out, resp);
  if (e) { err = "응답 해석 실패"; return false; }
  return true;
}
static bool notionSchema(const String& dbUrl, NSchema& ns, String& err) {
  String id = nid(dbUrl);
  if (id.length() == 0) { err = "DB 주소를 확인해 주세요"; return false; }
  if (ns.src == id && ns.title.length()) return true;
  JsonDocument filter, doc;
  filter["properties"]["*"]["type"] = true;
  String dbId = id;
  if (!notionCall("GET", "/v1/databases/" + dbId, "", doc, &filter, err)) {
    // 데이터베이스가 아니라 그 데이터베이스를 품은 '페이지' 주소일 수 있음 → 페이지 안의 데이터베이스를 찾아 봄
    JsonDocument f2, kids;
    f2["results"][0]["id"] = true;
    f2["results"][0]["type"] = true;
    String err2;
    if (!notionCall("GET", "/v1/blocks/" + id + "/children?page_size=100", "", kids, &f2, err2)) return false;
    dbId = "";
    for (JsonObject b : kids["results"].as<JsonArray>()) {
      if (String((const char*)(b["type"] | "")) == "child_database") { dbId = String((const char*)(b["id"] | "")); dbId.replace("-", ""); break; }
    }
    if (dbId.length() == 0) return false;
    doc.clear();
    err = "";
    if (!notionCall("GET", "/v1/databases/" + dbId, "", doc, &filter, err)) return false;
  }
  ns = NSchema();
  ns.src = id;
  ns.id = dbId;
  auto has = [](const String& n, const char* const* w) { for (; *w; w++) if (n.indexOf(*w) >= 0) return true; return false; };
  static const char* const DATE_W[] = {"날짜", "일정", "Date", "date", "시작", nullptr};
  static const char* const DONE_W[] = {"완료", "Done", "done", "체크", "끝", nullptr};
  static const char* const PRIO_W[] = {"우선", "Priority", "priority", "중요", nullptr};
  std::vector<String> dl;
  String firstCheck, doneCheck, firstSel, prioSel;
  for (JsonPair kv : doc["properties"].as<JsonObject>()) {
    String type = kv.value()["type"] | "";
    String name = kv.key().c_str();
    if (type == "title" && !ns.title.length()) ns.title = name;
    else if (type == "date") dl.push_back(name);
    else if (type == "checkbox") { if (!firstCheck.length()) firstCheck = name; if (!doneCheck.length() && has(name, DONE_W)) doneCheck = name; }
    else if (type == "rich_text") ns.texts.push_back(name);
    else if (type == "multi_select") ns.tags.push_back(name);
    else if (type == "select" || type == "status") {
      if (type == "select") ns.tags.push_back(name);
      if (!firstSel.length()) firstSel = name;
      if (!prioSel.length() && has(name, PRIO_W)) prioSel = name;
      if (type == "status" && !ns.status.length()) ns.status = name;
    }
  }
  for (const String& n : dl) if (has(n, DATE_W)) ns.dates.push_back(n);  // '날짜'처럼 일정을 뜻하는 이름을 먼저
  for (const String& n : dl) if (!has(n, DATE_W)) ns.dates.push_back(n);
  if (ns.dates.size()) ns.date = ns.dates[0];
  ns.check = doneCheck.length() ? doneCheck : firstCheck;
  ns.prio = prioSel;
  for (size_t k = 0; k < ns.tags.size(); k++) if (ns.tags[k] == prioSel) { ns.tags.erase(ns.tags.begin() + k); break; }  // 우선순위는 따로 보여 줌
  if (!ns.title.length()) { err = "제목 속성이 없어요"; ns.id = ""; return false; }
  return true;
}
static String ymdOf(int days) {
  int y, m, d;
  civilFromDays(days, y, m, d);
  char b[16];
  snprintf(b, sizeof b, "%04d-%02d-%02d", y, m, d);
  return String(b);
}
static String ntitle(JsonObject props, const String& name) {
  String t;
  for (JsonObject seg : props[name.c_str()]["title"].as<JsonArray>()) t += (const char*)(seg["plain_text"] | "");
  return t;
}
static void nDetailFilter(JsonDocument& filter, const NSchema& ns) {
  for (const String& n : ns.texts) filter["results"][0]["properties"][n]["rich_text"][0]["plain_text"] = true;
  for (const String& n : ns.tags) {
    filter["results"][0]["properties"][n]["select"]["name"] = true;
    filter["results"][0]["properties"][n]["multi_select"][0]["name"] = true;
  }
}
static void nDetailRead(JsonObject props, const NSchema& ns, std::string& tag, std::string& notes) {
  String tg;
  for (const String& n : ns.tags) {
    JsonObject o = props[n.c_str()];
    String v = (const char*)(o["select"]["name"] | "");
    if (!v.length()) for (JsonObject m : o["multi_select"].as<JsonArray>()) { if (v.length()) v += ", "; v += (const char*)(m["name"] | ""); }
    if (v.length()) { if (tg.length()) tg += ", "; tg += v; }
  }
  String nt;
  for (const String& n : ns.texts) {
    String v;
    for (JsonObject seg : props[n.c_str()]["rich_text"].as<JsonArray>()) v += (const char*)(seg["plain_text"] | "");
    v.trim();
    if (!v.length()) continue;
    if (nt.length()) nt += "\n";
    nt += n + ": " + v;
    if (nt.length() > 500) break;
  }
  tag = tg.c_str();
  notes = nt.c_str();
}
static std::string nDayLabel(int dayOffset) {
  int d0 = todayDays(), y, m, d;
  civilFromDays(d0 + dayOffset, y, m, d);
  char b[40];
  snprintf(b, sizeof b, "%d월 %d일 %s요일", m, d, weekdayName(weekdayFromDays(d0 + dayOffset)));
  return b;
}
static bool fetchNotionWeek(String& err) {
  if (!notionSchema(cfgNdb, nsSched, err)) return false;
  if (!nsSched.dates.size()) { err = "날짜 속성이 필요해요"; return false; }
  int d0 = todayDays();
  if (!d0) { err = "시간을 아직 몰라요"; return false; }
  String a = ymdOf(d0), z = ymdOf(d0 + 6);
  JsonDocument fb;
  JsonArray orArr = fb["filter"]["or"].to<JsonArray>();  // 날짜 속성이 여러 개면 어느 쪽이든 이번 주에 걸리면 가져옴
  for (const String& dn : nsSched.dates) {
    JsonArray andArr = orArr.add<JsonObject>()["and"].to<JsonArray>();
    JsonObject f1 = andArr.add<JsonObject>();
    f1["property"] = dn;
    f1["date"]["on_or_after"] = a;
    JsonObject f2 = andArr.add<JsonObject>();
    f2["property"] = dn;
    f2["date"]["on_or_before"] = z;
  }
  if (nsSched.dates.size() == 1) {  // 하나뿐이면 단순한 조건으로
    JsonDocument one;
    JsonArray andArr = one["filter"]["and"].to<JsonArray>();
    JsonObject f1 = andArr.add<JsonObject>();
    f1["property"] = nsSched.dates[0];
    f1["date"]["on_or_after"] = a;
    JsonObject f2 = andArr.add<JsonObject>();
    f2["property"] = nsSched.dates[0];
    f2["date"]["on_or_before"] = z;
    fb["filter"].set(one["filter"]);
  }
  JsonObject so = fb["sorts"].add<JsonObject>();
  so["property"] = nsSched.dates[0];
  so["direction"] = "ascending";
  fb["page_size"] = 60;
  String body;
  serializeJson(fb, body);
  JsonDocument filter, doc;
  filter["results"][0]["properties"][nsSched.title]["title"][0]["plain_text"] = true;
  for (const String& dn : nsSched.dates) filter["results"][0]["properties"][dn]["date"] = true;
  filter["results"][0]["id"] = true;
  nDetailFilter(filter, nsSched);
  if (nsSched.check.length()) filter["results"][0]["properties"][nsSched.check]["checkbox"] = true;
  if (nsSched.prio.length()) {
    filter["results"][0]["properties"][nsSched.prio]["select"]["name"] = true;
    filter["results"][0]["properties"][nsSched.prio]["status"]["name"] = true;
  }
  if (!notionCall("POST", "/v1/databases/" + nsSched.id + "/query", body, doc, &filter, err)) return false;
  for (int i = 0; i < 7; i++) nwTmp[i].clear();
  String day[7];
  for (int i = 0; i < 7; i++) day[i] = ymdOf(d0 + i);
  for (JsonObject pg : doc["results"].as<JsonArray>()) {
    JsonObject props = pg["properties"];
    String title = ntitle(props, nsSched.title);
    if (title.length() == 0) continue;
    String pri;
    if (nsSched.prio.length()) {
      JsonObject pp = props[nsSched.prio.c_str()];
      pri = (const char*)(pp["select"]["name"] | (const char*)(pp["status"]["name"] | ""));
    }
    std::string tagS, notesS;
    nDetailRead(props, nsSched, tagS, notesS);
    String pid = (const char*)(pg["id"] | "");
    bool doneFlag = nsSched.check.length() && (props[nsSched.check.c_str()]["checkbox"] | false);
    for (const String& dn : nsSched.dates) {
      JsonObject dt = props[dn.c_str()]["date"];
      if (dt.isNull()) continue;
      String st = dt["start"] | "", en = dt["end"] | "";
      if (st.length() < 10) continue;
      String sd = st.substring(0, 10), ed = en.length() >= 10 ? en.substring(0, 10) : sd;
      bool timed = st.length() > 10;
      for (int i = 0; i < 7; i++) {
        if (day[i] < sd || day[i] > ed) continue;
        bool dup = false;
        for (auto& x : nwTmp[i]) if (x.title == title.c_str()) dup = true;
        if (dup) continue;
        ui::Event e;
        e.title = title.c_str();
        e.pri = pri.c_str();
        e.id = pid.c_str();
        e.tag = tagS;
        e.notes = notesS;
        e.day = nDayLabel(i);
        e.hasCheck = nsSched.check.length() > 0;
        e.done = doneFlag;
        e.allDay = !timed || sd != ed;
        if (timed && sd == ed) {
          e.start = st.substring(11, 16).c_str();
          if (en.length() > 15) e.end = en.substring(11, 16).c_str();
        }
        nwTmp[i].push_back(e);
      }
    }
  }
  for (int i = 0; i < 7; i++)
    std::stable_sort(nwTmp[i].begin(), nwTmp[i].end(), [](const ui::Event& x, const ui::Event& y) {
      if (x.allDay != y.allDay) return x.allDay;
      return x.start < y.start;
    });
  return true;
}
static bool fetchNotionTodo(String& err) {
  if (!notionSchema(cfgNtd, nsTodo, err)) return false;
  JsonDocument fb;
  {
    JsonArray andArr = fb["filter"]["and"].to<JsonArray>();
    if (nsTodo.check.length()) {
      JsonObject c = andArr.add<JsonObject>();
      c["property"] = nsTodo.check;
      c["checkbox"]["equals"] = false;
    }
    if (nsTodo.date.length() && todayDays()) {  // 아주 오래된 할 일이 목록을 채우지 않도록 2주 전부터만
      JsonArray orArr = andArr.add<JsonObject>()["or"].to<JsonArray>();
      JsonObject e = orArr.add<JsonObject>();
      e["property"] = nsTodo.date;
      e["date"]["is_empty"] = true;
      JsonObject a = orArr.add<JsonObject>();
      a["property"] = nsTodo.date;
      a["date"]["on_or_after"] = ymdOf(todayDays() - 14);
    }
    if (andArr.size() == 0) fb.remove("filter");
  }
  if (nsTodo.date.length()) {
    JsonObject so = fb["sorts"].add<JsonObject>();
    so["property"] = nsTodo.date;
    so["direction"] = "ascending";
  }
  fb["page_size"] = 30;
  String body;
  serializeJson(fb, body);
  JsonDocument filter, doc;
  filter["results"][0]["id"] = true;
  filter["results"][0]["properties"][nsTodo.title]["title"][0]["plain_text"] = true;
  if (nsTodo.date.length()) filter["results"][0]["properties"][nsTodo.date]["date"] = true;
  if (nsTodo.status.length()) filter["results"][0]["properties"][nsTodo.status]["status"]["name"] = true;
  nDetailFilter(filter, nsTodo);
  if (nsTodo.prio.length()) {
    filter["results"][0]["properties"][nsTodo.prio]["select"]["name"] = true;
    filter["results"][0]["properties"][nsTodo.prio]["status"]["name"] = true;
  }
  if (!notionCall("POST", "/v1/databases/" + nsTodo.id + "/query", body, doc, &filter, err)) return false;
  ntTmp.clear();
  for (JsonObject pg : doc["results"].as<JsonArray>()) {
    JsonObject props = pg["properties"];
    ui::TodoItem it;
    String title = ntitle(props, nsTodo.title);
    if (title.length() == 0) continue;
    if (nsTodo.status.length()) {
      String sn = props[nsTodo.status.c_str()]["status"]["name"] | "";
      if (sn == "완료" || sn == "Done" || sn == "done" || sn == "완료됨" || sn == "끝") continue;
    }
    it.title = title.c_str();
    if (nsTodo.prio.length()) {
      JsonObject pp = props[nsTodo.prio.c_str()];
      it.pri = (const char*)(pp["select"]["name"] | (const char*)(pp["status"]["name"] | ""));
    }
    it.id = (const char*)(pg["id"] | "");
    nDetailRead(props, nsTodo, it.tag, it.notes);
    it.canDone = nsTodo.check.length() > 0;
    if (nsTodo.date.length()) {
      String st = props[nsTodo.date.c_str()]["date"]["start"] | "";
      if (st.length() >= 10) it.dueLong = (String(st.substring(5, 7).toInt()) + "월 " + String(st.substring(8, 10).toInt()) + "일").c_str();
      if (st.length() >= 10) it.due = (st.substring(5, 7).toInt() ? String(st.substring(5, 7).toInt()) + "/" + String(st.substring(8, 10).toInt()) : String("")).c_str();
    }
    ntTmp.push_back(it);
  }
  return true;
}
static std::vector<String> tmpUrls;
static String njPage, imgUrlReq;
static uint8_t* imgBuf = nullptr;
static size_t imgLen = 0;
static bool notionListImages(const String& pageId, String& err) {
  tmpUrls.clear();
  String id = nid(pageId);
  JsonDocument f1, c, f2, pg;
  f1["results"][0]["type"] = true;
  f1["results"][0]["image"]["type"] = true;
  f1["results"][0]["image"]["file"]["url"] = true;
  f1["results"][0]["image"]["external"]["url"] = true;
  if (!notionCall("GET", "/v1/blocks/" + id + "/children?page_size=100", "", c, &f1, err)) return false;
  f2["cover"]["type"] = true;
  f2["cover"]["file"]["url"] = true;
  f2["cover"]["external"]["url"] = true;
  String e2;
  if (notionCall("GET", "/v1/pages/" + id, "", pg, &f2, e2)) {
    String u = (const char*)(pg["cover"]["file"]["url"] | (const char*)(pg["cover"]["external"]["url"] | ""));
    if (u.length()) tmpUrls.push_back(u);
  }
  for (JsonObject b : c["results"].as<JsonArray>()) {
    if (String((const char*)(b["type"] | "")) != "image") continue;
    String u = (const char*)(b["image"]["file"]["url"] | (const char*)(b["image"]["external"]["url"] | ""));
    if (u.length() && tmpUrls.size() < 8) tmpUrls.push_back(u);
  }
  return true;
}
static bool downloadImage(const String& url, String& err) {
  if (imgBuf) { heap_caps_free(imgBuf); imgBuf = nullptr; }
  imgLen = 0;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(20000);
  http.setConnectTimeout(10000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(client, url)) { err = "연결 실패"; return false; }
  int code = http.GET();
  if (code != 200) { err = "사진 응답 " + String(code); http.end(); return false; }
  int len = http.getSize();
  const size_t CAP = 3000000;
  if (len <= 0 || (size_t)len > CAP) { err = len > 0 ? "사진이 너무 커요" : "사진 크기를 알 수 없어요"; http.end(); return false; }
  imgBuf = (uint8_t*)heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
  if (!imgBuf) { err = "메모리가 부족해요"; http.end(); return false; }
  WiFiClient* st = http.getStreamPtr();
  size_t got = 0;
  uint32_t last = millis();
  while (got < (size_t)len && (http.connected() || st->available())) {
    int av = st->available();
    if (av <= 0) { if (millis() - last > 15000) break; delay(5); continue; }
    int r = st->read(imgBuf + got, min((size_t)av, (size_t)len - got));
    if (r > 0) { got += r; last = millis(); }
  }
  http.end();
  if (got != (size_t)len) { heap_caps_free(imgBuf); imgBuf = nullptr; err = "사진을 끝까지 받지 못했어요"; return false; }
  imgLen = got;
  return true;
}
static bool notionSetDone(const String& chk, const std::string& id, bool val, String& err) {
  JsonDocument fb, none;
  fb["properties"][chk]["checkbox"] = val;
  String body;
  serializeJson(fb, body);
  String path = String("/v1/pages/") + id.c_str();
  return notionCall("PATCH", path, body, none, nullptr, err);
}

static bool notionOn() { return cfgNtok.length() > 0; }
static bool schedViaNotion() { return notionOn() && cfgNdb.length() > 0; }
static bool todoOn() { return notionOn() && cfgNtd.length() > 0; }
// 지금 쓸 수 있는 화면 목록(오늘·내일은 항상, 주간·할 일은 노션이 연결됐을 때)
static int schedModes(int* m) {
  int n = 0;
  m[n++] = 0;
  m[n++] = 1;
  if (schedViaNotion()) m[n++] = 2;
  return n;
}
static const char* schedNextLabel() {
  int m[4], n = schedModes(m), k = 0;
  for (int i = 0; i < n; i++) if (m[i] == schedMode) k = i;
  switch (m[(k + 1) % n]) {
    case 0: return "오늘 보기";
    case 1: return "내일 보기";
    case 2: return "주간 보기";
    default: return "할 일 보기";
  }
}
static void schedNextMode() {
  int m[4], n = schedModes(m), k = 0;
  for (int i = 0; i < n; i++) if (m[i] == schedMode) k = i;
  schedMode = m[(k + 1) % n];
  schedTomorrow = schedMode == 1;
}
static int schedDay = 0, schedBack = 0, dtDay = 0;
static bool dtGoogle = false;
static ui::Detail dtCur;
static std::string evWhen(const ui::Event& e) {
  std::string w = e.day;
  if (e.allDay) return w.empty() ? "종일" : w + " · 종일";
  std::string t = e.start;
  if (!e.end.empty()) t += "~" + e.end;
  return w.empty() ? t : w + " · " + t;
}
static ui::Detail detailOfEvent(const ui::Event& e) {
  ui::Detail d;
  d.title = e.title;
  d.when = evWhen(e);
  d.pri = e.pri;
  d.tag = e.tag;
  d.notes = e.notes;
  d.id = e.id;
  d.hasCheck = e.hasCheck;
  d.done = e.done;
  return d;
}
static ui::Detail detailOfTodo(const ui::TodoItem& t) {
  ui::Detail d;
  d.title = t.title;
  d.when = t.dueLong;
  d.pri = t.pri;
  d.tag = t.tag;
  d.notes = t.notes;
  d.id = t.id;
  d.hasCheck = t.canDone;
  d.todo = true;
  return d;
}
static void drawSched(const std::string& msg) {
  struct tm t;
  int nowMin = localNow(t) ? t.tm_hour * 60 + t.tm_min : -1;
  const char* nx = schedNextLabel();
  if (schedMode == 5) {
    ui::renderDetail(*frame, nowWday(), dtCur, msg);
    presentAll();
    return;
  }
  if (schedMode == 4) {
    ui::renderSchedule(*frame, nowWday(), false, nDayLabel(schedDay), weekEv[schedDay], msg, -1, "주간으로", "하루 일정");
    presentAll();
    return;
  }
  if (schedMode == 2) {
    std::string lab[7];
    int d0 = todayDays();
    for (int i = 0; i < 7; i++) {
      if (i == 0) { lab[i] = "오늘"; continue; }
      if (i == 1) { lab[i] = "내일"; continue; }
      int y, m, d;
      civilFromDays(d0 + i, y, m, d);
      char b[24];
      snprintf(b, sizeof b, "%s %d/%d", weekdayName(weekdayFromDays(d0 + i)), m, d);
      lab[i] = b;
    }
    ui::renderWeek(*frame, nowWday(), lab, weekEv, msg, nx);
  } else if (schedMode == 3) {
    ui::renderTodo(*frame, nowWday(), todoItems, msg, nx);
  } else {
    int i = schedTomorrow ? 1 : 0;
    ui::renderSchedule(*frame, nowWday(), schedTomorrow, dayTitle(i), schedViaNotion() ? weekEv[i] : schedEv[i], msg, nowMin, nx);
  }
  presentAll();
}
// 노션은 별도 작업(백그라운드)으로 받아서, 받는 동안에도 화면·터치·화면 보정이 멈추지 않게 함
static void notionTask(void*) {
  String err;
  bool ok = njKind == 2 ? fetchNotionWeek(err) : njKind == 3 ? fetchNotionTodo(err) : njKind == 4 ? notionListImages(njPage, err) : downloadImage(imgUrlReq, err);
  njErr = err;
  njState = ok ? 2 : 3;
  vTaskDelete(nullptr);
}
static bool njStart(int kind) {
  if (njState == 1) return false;
  njKind = kind;
  njState = 1;
  if (xTaskCreatePinnedToCore(notionTask, "notion", 24576, nullptr, 1, nullptr, 0) != pdPASS) { njState = 3; njErr = "메모리가 부족해요"; }
  return true;
}
static std::string weekEmptyMsg() {
  size_t tot = 0;
  for (int k = 0; k < 7; k++) tot += weekEv[k].size();
  if (tot) return "";
  return std::string("이번 주 일정이 없어요\n(노션 연결은 됐어요 · 날짜 속성: ") + nsSched.dates[0].c_str() + (nsSched.dates.size() > 1 ? " 외" : "") + ")";
}
static void loadSched();
// 받기가 끝났으면 결과를 반영 (appLoop에서 계속 불러 줌)
static std::vector<String> dtUrls;
static bool dtMsgShown = false;
static bool dtListPending = false;
static int dtPhotoIdx = 0;
static bool decodeNotionImage(String& err) {
  const uint8_t* b = imgBuf;
  size_t n = imgLen;
  int w = 0, h = 0;
  bool png = n > 24 && b[0] == 0x89 && b[1] == 'P';
  bool jpg = n > 4 && b[0] == 0xFF && b[1] == 0xD8;
  if (png) {
    w = (b[16] << 24) | (b[17] << 16) | (b[18] << 8) | b[19];
    h = (b[20] << 24) | (b[21] << 16) | (b[22] << 8) | b[23];
  } else if (jpg) {
    size_t i = 2;
    while (i + 9 < n) {
      if (b[i] != 0xFF) { i++; continue; }
      uint8_t m = b[i + 1];
      if (m == 0xC2) { err = "이 사진 형식은 표시할 수 없어요"; return false; }
      if (m == 0xC0 || m == 0xC1) { h = (b[i + 5] << 8) | b[i + 6]; w = (b[i + 7] << 8) | b[i + 8]; break; }
      if (m == 0xD8 || m == 0x01 || (m >= 0xD0 && m <= 0xD7) || m == 0xFF) { i += (m == 0xFF) ? 1 : 2; continue; }
      i += 2 + ((b[i + 2] << 8) | b[i + 3]);
    }
  } else { err = "JPG·PNG 사진만 볼 수 있어요"; return false; }
  if (w <= 0 || h <= 0 || w > 20000 || h > 20000) { err = "사진 정보를 읽지 못했어요"; return false; }
  float sc = min((float)ui::W / w, (float)ui::H / h);
  if (sc > 1.f) sc = 1.f;
  int x = (ui::W - (int)(w * sc)) / 2, y = (ui::H - (int)(h * sc)) / 2;
  base->fillScreen(0);
  bool ok = png ? base->drawPng(b, n, x, y, 0, 0, 0, 0, sc, sc) : base->drawJpg(b, n, x, y, 0, 0, 0, 0, sc, sc);
  if (!ok) err = "사진을 그리지 못했어요";
  return ok;
}
static void showPhoto() {
  String err;
  bool ok = imgBuf && decodeNotionImage(err);
  if (imgBuf) { heap_caps_free(imgBuf); imgBuf = nullptr; }
  if (!ok) { schedMode = 5; dtMsgShown = true; drawSched(std::string("사진을 표시하지 못했어요\n") + err.c_str()); return; }
  schedMode = 6;
  frShow(32);
}
static void njPoll() {
  if (njState == 0 && dtListPending && schedMode == 5) { dtListPending = false; njStart(4); }
  if (njState < 2) return;
  resyncReqAt = millis() | 1;
  int st = njState, kind = njKind;
  njState = 0;
  if (kind == 4) {  // 사진 목록
    if (st == 2 && schedMode == 5 && njPage == dtCur.id.c_str()) {
      dtCur.imgs = (int)tmpUrls.size();
      dtUrls = tmpUrls;
      if (dtCur.imgs) drawSched("");
    }
    return;
  }
  if (kind == 5) {  // 사진 내려받기 끝
    if (schedMode != 5 && schedMode != 6) { if (imgBuf) { heap_caps_free(imgBuf); imgBuf = nullptr; } return; }
    if (st == 2) showPhoto();
    else { schedMode = 5; dtMsgShown = true; drawSched(std::string("사진을 받지 못했어요\n") + njErr.c_str()); }
    return;
  }
  if (st == 2) {
    if (kind == 2) { for (int i = 0; i < 7; i++) weekEv[i].swap(nwTmp[i]); weekOk = true; weekAt = millis(); weekErr = ""; }
    else { todoItems.swap(ntTmp); todoOk = true; todoAt = millis(); todoErr = ""; }
  } else {
    if (kind == 2) { weekErr = njErr; weekErrAt = millis(); } else { todoErr = njErr; todoErrAt = millis(); }
  }
  if (app == APP_SCHED && schedMode != 5 && schedMode != 6) loadSched();
}
static void loadSched() {
  int i = schedTomorrow ? 1 : 0;
  if (WiFi.status() != WL_CONNECTED) { drawSched("Wi-Fi에 연결되어 있지 않아요"); return; }
  if (schedMode == 3 || schedViaNotion()) {
    bool todo = schedMode == 3;
    bool ok = todo ? todoOk : weekOk;
    uint32_t at = todo ? todoAt : weekAt, errAt = todo ? todoErrAt : weekErrAt;
    bool stale = !ok || millis() - at > (todo ? 30000UL : 60000UL);
    bool recentErr = errAt && millis() - errAt < 20000UL;
    if (stale && !recentErr && !(njState == 1 && njKind == (todo ? 3 : 2))) njStart(todo ? 3 : 2);
    if (ok) { drawSched(todo ? "" : weekEmptyMsg()); return; }  // 묵은 내용이라도 먼저 보여 주고 뒤에서 새로 받음
    if (recentErr) { drawSched(std::string(todo ? "불러오지 못했어요\n" : "일정을 불러오지 못했어요\n") + (todo ? todoErr : weekErr).c_str()); return; }
    drawSched(todo ? "할 일을 불러오는 중이에요" : "일정을 불러오는 중이에요");
    return;
  }
  String err;
  if (cfgCal.length() == 0) { drawSched("달력이 아직 연결되지 않았어요\n설정 메뉴에서 달력 주소를 넣어 주세요"); return; }
  if (schedOk[i] && millis() - schedAt[i] < 60000UL) { drawSched(""); return; }
  drawSched("일정을 불러오는 중이에요");
  std::vector<ui::Event> ev;
  if (fetchSchedule(i, ev, err)) {
    schedEv[i] = ev;
    schedOk[i] = true;
    schedAt[i] = millis();
    drawSched("");
  } else {
    schedOk[i] = false;
    drawSched(std::string("일정을 불러오지 못했어요\n") + err.c_str());
  }
  lastInteract = millis();
}

static void schedCloseDetail() { schedMode = schedBack; dtMsgShown = false; loadSched(); }
static void schedOpenDetail(const ui::Detail& d) {
  schedBack = schedMode;
  dtCur = d;
  schedMode = 5;
  dtMsgShown = false;
  dtUrls.clear();
  drawSched("");
  if (notionOn() && !d.id.empty()) {
    njPage = d.id.c_str();
    if (!njStart(4)) dtListPending = true;
  }
}
static void schedToggle() {  // 노션 체크박스에 반영
  bool todo = dtCur.todo;
  const String& chk = todo ? nsTodo.check : nsSched.check;
  bool nv = todo ? true : !dtCur.done;
  drawSched("노션에 반영하는 중…");
  String err;
  if (!notionSetDone(chk, dtCur.id, nv, err)) { dtMsgShown = true; drawSched(std::string("반영하지 못했어요\n") + err.c_str()); return; }
  if (todo) {
    for (size_t r = 0; r < todoItems.size(); r++) if (todoItems[r].id == dtCur.id) { todoItems.erase(todoItems.begin() + r); break; }
    schedCloseDetail();
    return;
  }
  for (int k = 0; k < 7; k++) for (auto& e : weekEv[k]) if (e.id == dtCur.id) e.done = nv;
  dtCur.done = nv;
  drawSched("");
}
static void schedTap(int tx, int ty) {
  if (schedMode == 6) {  // 사진 보는 중: 누르면 다음 사진, 끝이면 자세히 화면으로
    if (njState == 1) return;
    dtPhotoIdx++;
    if (dtPhotoIdx >= (int)dtUrls.size()) { schedMode = 5; drawSched(""); return; }
    imgUrlReq = dtUrls[dtPhotoIdx];
    njStart(5);
    return;
  }
  if (schedMode == 5) {
    if (dtMsgShown) { dtMsgShown = false; drawSched(""); return; }
    int act[3], n = ui::dtActions(dtCur, act);
    for (int i = 0; i < n; i++) {
      if (!ui::hit(ui::dtBtn(i, n), tx, ty)) continue;
      if (act[i] == 3) schedCloseDetail();
      else if (act[i] == 1) schedToggle();
      else if (act[i] == 2 && dtUrls.size()) {
        if (njState == 1) { dtMsgShown = true; drawSched("잠시 뒤에 다시 눌러 주세요"); return; }
        dtPhotoIdx = 0;
        imgUrlReq = dtUrls[0];
        drawSched("사진을 불러오는 중이에요");
        njStart(5);
      }
      return;
    }
    return;
  }
  if (ui::hit(ui::SC_TOGGLE, tx, ty)) {
    if (schedMode == 4) schedMode = 2; else schedNextMode();
    loadSched();
    return;
  }
  if (schedMode == 3) {
    for (int r = 0; r < (int)todoItems.size() && r < ui::SC_ROWS; r++) {
      if (!ui::hit(ui::scRowRect(r), tx, ty)) continue;
      if (tx < 16 + 72 && todoItems[r].canDone) {  // 체크 칸: 바로 완료 처리
        dtCur = detailOfTodo(todoItems[r]);
        drawSched("노션에 반영하는 중…");
        String err;
        if (notionSetDone(nsTodo.check, todoItems[r].id, true, err)) { todoItems.erase(todoItems.begin() + r); drawSched(""); }
        else drawSched(std::string("반영하지 못했어요\n") + err.c_str());
      } else {
        schedOpenDetail(detailOfTodo(todoItems[r]));
      }
      return;
    }
    return;
  }
  if (schedMode == 2) {
    for (int i = 0; i < 7; i++)
      if (ui::hit(ui::scRowRect(i), tx, ty) && !weekEv[i].empty()) {
        const ui::Event& e0 = weekEv[i][0];
        if (e0.hasCheck && !e0.id.empty() && tx >= 16 + 118 && tx <= 16 + 156) { dtCur = detailOfEvent(e0); schedToggle(); return; }  // 체크 칸: 바로 체크
        schedDay = i; schedMode = 4; drawSched(""); return;
      }
    return;
  }
  // 오늘·내일·하루 목록: 눌린 일정 자세히
  bool viaN = schedViaNotion();
  int di = schedMode == 4 ? schedDay : (schedTomorrow ? 1 : 0);
  const std::vector<ui::Event>& lst = (schedMode == 4 || viaN) ? weekEv[di] : schedEv[di];
  int n = (int)lst.size(), rows = n > 7 ? 6 : n;
  for (int k = 0; k < rows; k++)
    if (ui::hit(ui::scEvRect(n, k), tx, ty)) {
      ui::Detail d = detailOfEvent(lst[k]);
      if (d.hasCheck && !d.id.empty() && tx >= 16 + 94 && tx <= 16 + 132) { dtCur = d; schedToggle(); return; }  // 체크 칸: 바로 체크
      if (!viaN && schedMode != 4 && d.when.empty()) d.when = lst[k].allDay ? "종일" : lst[k].start;
      schedOpenDetail(d);
      return;
    }
}

// ---------------- 발표 뽑기 ----------------
static int pickTotal() { return cfgNames.empty() ? cfgCount : (int)cfgNames.size(); }
static std::string pickName(int n) {
  if (n >= 1 && n <= (int)cfgNames.size()) return cfgNames[n - 1];
  return std::string();
}
static void drawPickFull(bool final) {
  int wd = nowWday();
  ui::renderPicker(*base, wd, (int)pickPool.size(), pickTotal(), pickNoRepeat);
  copyAll(frame, base);
  ui::drawPickResult(*frame, wd, pickLast, pickName(pickLast), final, pickNoRepeat && pickPool.empty());
  presentAll();
}
static void pickRun() {
  int total = pickTotal(), result = 0, wd = nowWday();
  if (pickNoRepeat) {
    if (pickPool.empty()) { pickLast = 0; drawPickFull(false); return; }
    int idx = (int)random((long)pickPool.size());
    result = pickPool[idx];
    pickPool.erase(pickPool.begin() + idx);
  } else {
    result = 1 + (int)random((long)total);
  }
  ui::renderPicker(*base, wd, (int)pickPool.size(), total, pickNoRepeat);
  copyAll(frame, base);
  presentAll();
  const ui::Btn a = ui::PK_INNER;
  for (int i = 0; i < 16; i++) {  // 점점 느려지는 룰렛
    int cand = 1 + (int)random((long)total);
    copyRect(frame, base, a.x, a.y, a.w, a.h);
    ui::drawPickResult(*frame, wd, cand, pickName(cand), false, false);
    presentRect(a.x, a.y, a.w, a.h);
    delay(30 + i * i);
    pumpImprov();
  }
  pickLast = result;
  copyRect(frame, base, a.x, a.y, a.w, a.h);
  ui::drawPickResult(*frame, wd, result, pickName(result), true, false);
  presentRect(a.x, a.y, a.w, a.h);
  lastInteract = millis();
}

// ---------------- 오늘의 뉴스 ----------------
// 받은 데이터를 곧바로 해석기에 넘기는 통로 (본문 전체를 메모리에 쌓지 않음)
class RssSink : public Stream {
 public:
  RssParser parser;
  size_t write(uint8_t c) override { char ch = (char)c; parser.feed(&ch, 1); return 1; }
  size_t write(const uint8_t* b, size_t n) override { parser.feed((const char*)b, n); return n; }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() {}
};
// 받은 데이터를 문자열에 모으는 통로 (cap 바이트까지만)
class BufSink : public Stream {
 public:
  std::string data;
  size_t cap;
  explicit BufSink(size_t c) : cap(c) {}
  size_t write(uint8_t c) override { if (data.size() < cap) data += (char)c; return 1; }
  size_t write(const uint8_t* b, size_t n) override {
    if (data.size() < cap) data.append((const char*)b, n < cap - data.size() ? n : cap - data.size());
    return n;
  }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
  void flush() {}
};
// 주소의 내용을 받아 sink로 흘려보냄
static bool httpGet(const String& url, Stream* sink, String& err) {
  WiFiClientSecure tls;
  tls.setInsecure();
  WiFiClient plain;
  HTTPClient http;
  http.setTimeout(15000);
  http.setConnectTimeout(10000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setUserAgent("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0 Safari/537.36");
  bool https = strncmp(url.c_str(), "https://", 8) == 0;
  bool ok = https ? http.begin(tls, url) : http.begin(plain, url);
  if (!ok) { err = "주소를 확인해 주세요"; return false; }
  int code = http.GET();
  if (code != 200) { err = "서버 응답 " + String(code); http.end(); return false; }
  http.writeToStream(sink);
  http.end();
  return true;
}
static bool fetchNews(String& err) {
  RssSink sink;
  bool got = httpGet(cfgNews, &sink, err) && !sink.parser.items.empty();
  if (!got && cfgNews == DEFAULT_NEWS) {  // 기본 주소가 안 되면 예비 주소로
    sink.parser.items.clear();
    httpGet(String(GOOGLE_NEWS), &sink, err);
  }
  if (sink.parser.items.empty()) { err = "뉴스를 찾지 못했어요"; return false; }
  newsItems.clear();
  for (size_t i = 0; i < sink.parser.items.size(); i++) {
    ui::NewsItem n;
    n.title = sink.parser.items[i].title;
    n.source = sink.parser.items[i].source;
    n.link = sink.parser.items[i].link;
    newsItems.push_back(n);
  }
  return true;
}
static bool fetchWeather(String& err) {
  char url[460];
  snprintf(url, sizeof url,
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,wind_speed_10m"
           "&hourly=temperature_2m,relative_humidity_2m,precipitation_probability,weather_code"
           "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max"
           "&timezone=auto&forecast_days=2&wind_speed_unit=ms",
           cfgWxLat, cfgWxLon);
  BufSink sink(40000);
  if (!httpGet(String(url), &sink, err)) return false;
  JsonDocument doc;
  if (deserializeJson(doc, sink.data) || !doc["current"].is<JsonObject>()) { err = "날씨 자료를 읽지 못했어요"; return false; }
  JsonObject cur = doc["current"];
  ui::WxData d;
  d.place = cfgWxName.c_str();
  d.temp = cur["temperature_2m"] | 0.0f;
  d.feels = cur["apparent_temperature"] | 0.0f;
  d.hum = cur["relative_humidity_2m"] | 0;
  d.code = cur["weather_code"] | 0;
  d.wind = cur["wind_speed_10m"] | 0.0f;
  const char* ct = cur["time"] | "";
  d.hourNow = strlen(ct) >= 13 ? atoi(ct + 11) : 12;
  JsonArray ht = doc["hourly"]["time"];
  JsonArray tt = doc["hourly"]["temperature_2m"], th = doc["hourly"]["relative_humidity_2m"];
  JsonArray tp = doc["hourly"]["precipitation_probability"], tc = doc["hourly"]["weather_code"];
  d.hourFetch = d.hourNow;
  for (size_t i = 0; i < ht.size() && d.all.size() < 48; i++) {
    const char* t = ht[i] | "";
    ui::WxHour h;
    h.key = strlen(t) >= 10 ? atoi(t) * 10000 + atoi(t + 5) * 100 + atoi(t + 8) : 0;
    h.hour = strlen(t) >= 13 ? atoi(t + 11) : 0;
    h.temp = tt[i] | 0.0f;
    h.hum = th[i] | 0;
    h.pop = tp[i] | 0;
    h.code = tc[i] | 0;
    d.all.push_back(h);
  }
  d.tmax = doc["daily"]["temperature_2m_max"][0] | 0.0f;
  d.tmin = doc["daily"]["temperature_2m_min"][0] | 0.0f;
  d.popMax = doc["daily"]["precipitation_probability_max"][0] | 0;
  if (d.all.empty()) { err = "날씨 자료가 비어 있어요"; return false; }
  wx = d;
  return true;
}
static std::string wxStamp() {
  if (!wxOk) return std::string();
  uint32_t ago = (millis() - wxAt) / 60000UL;
  char b[40];
  if (ago < 1) snprintf(b, sizeof b, "방금 받음");
  else snprintf(b, sizeof b, "%u분 전", (unsigned)ago);
  return std::string(b);
}
// 지금 시각(시)부터 24시간만 골라서 보여줌 — 시간이 지나면 자동으로 앞부분이 사라짐
static ui::WxData wxView() {
  ui::WxData v = wx;
  v.hours.clear();
  struct tm t;
  if (v.all.empty() || !localNow(t)) return v;
  int key = (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday;
  int start = -1;
  for (size_t i = 0; i < v.all.size(); i++)
    if (v.all[i].key == key && v.all[i].hour == t.tm_hour) { start = (int)i; break; }
  if (start < 0) start = (v.all[0].key > key) ? 0 : (int)v.all.size() - 1;
  for (size_t i = start; i < v.all.size() && v.hours.size() < 24; i++) {
    ui::WxHour h = v.all[i];
    h.day = h.key == key ? 0 : 1;
    v.hours.push_back(h);
  }
  v.hourNow = t.tm_hour;
  if (t.tm_hour != v.hourFetch && !v.hours.empty()) {  // 받은 지 시간이 지났으면 지금 시각의 예보 값을 보여줌
    v.temp = v.hours[0].temp;
    v.hum = v.hours[0].hum;
    v.code = v.hours[0].code;
  }
  return v;
}
static int wxShownHour = -1;
static void drawWeather(const std::string& msg) {
  ui::WxData v = wxView();
  wxShownHour = v.hourNow;
  ui::renderWeather(*frame, nowWday(), v, wxPage, msg, wxStamp());
  presentAll();
}
// ---------------- PC 화면 보기 ----------------
// PC 프로그램이 TCP 8765로 [ 'H','S', 길이(4바이트) ][ JPEG ] 를 계속 보내면 그대로 띄움. UDP 8766 "HMSC?" 에는 크기를 알려 줌.
static WiFiServer pcServer(8765);
static WiFiUDP pcUdp;
static WiFiClient pcCli;
static uint8_t* pcBuf = nullptr;
static const size_t PC_CAP = 400000;
static size_t pcGot = 0, pcNeed = 0;
static uint8_t pcHdr[6];
static int pcHdrGot = 0;
static uint32_t pcLastFrame = 0, pcOpenAt = 0;
static bool pcLive = false;
static String pcIp() { return WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String(""); }
static void pcDrawWait(const char* note) {
  ui::renderPcWait(*frame, nowWday(), std::string(pcIp().c_str()), note);
  presentAll();
}
static void pcResetParse() { pcHdrGot = 0; pcGot = 0; pcNeed = 0; }
static void pcOpen() {
  if (!pcBuf) pcBuf = (uint8_t*)heap_caps_malloc(PC_CAP, MALLOC_CAP_SPIRAM);
  pcServer.begin();
  pcUdp.begin(8766);
  pcResetParse();
  pcLive = false;
  pcOpenAt = millis();
  pcDrawWait(pcBuf ? "" : "메모리가 부족해요");
}
static void pcClose() {
  if (pcCli) pcCli.stop();
  pcServer.end();
  pcUdp.stop();
  if (pcBuf) { heap_caps_free(pcBuf); pcBuf = nullptr; }
  pcLive = false;
}
static void pcTick(bool tap) {
  if (tap && millis() - pcOpenAt > 1200) { openApp(APP_HOME); return; }
  if (!pcBuf) return;
  // 기기 찾기 응답
  int pk = pcUdp.parsePacket();
  if (pk > 0) {
    char b[16] = {0};
    pcUdp.read((uint8_t*)b, sizeof(b) - 1);
    if (strncmp(b, "HMSC?", 5) == 0) {
      pcUdp.beginPacket(pcUdp.remoteIP(), pcUdp.remotePort());
      pcUdp.printf("HMSC!%d,%d", ui::W, ui::H);
      pcUdp.endPacket();
    }
  }
  if (!pcCli || !pcCli.connected()) {
    if (pcLive) { pcLive = false; pcDrawWait("PC 연결이 끊겼어요"); }
    WiFiClient c = pcServer.accept();
    if (c) { pcCli = c; pcCli.setNoDelay(true); pcResetParse(); }
    return;
  }
  int guard = 0;
  while (pcCli.available() && guard++ < 64) {
    if (pcHdrGot < 6) {
      int r = pcCli.read(pcHdr + pcHdrGot, 6 - pcHdrGot);
      if (r > 0) pcHdrGot += r;
      if (pcHdrGot == 6) {
        uint32_t n = pcHdr[2] | (pcHdr[3] << 8) | (pcHdr[4] << 16) | ((uint32_t)pcHdr[5] << 24);
        if (pcHdr[0] != 'H' || pcHdr[1] != 'S' || n < 100 || n > PC_CAP) { pcCli.stop(); pcResetParse(); return; }
        pcNeed = n;
        pcGot = 0;
      }
      continue;
    }
    int avail = pcCli.available();
    size_t want = pcNeed - pcGot;
    int r = pcCli.read(pcBuf + pcGot, (size_t)avail < want ? avail : want);
    if (r > 0) pcGot += r;
    if (pcGot == pcNeed) {
      bool backlog = pcCli.available() > 4000;  // 다음 그림이 벌써 도착했으면 이 그림은 건너뛰어 지연을 줄임
      if (!backlog && frame->drawJpg(pcBuf, pcNeed, 0, 0, ui::W, ui::H)) {
        presentAll();
        pcLive = true;
        pcLastFrame = millis();
      }
      pcHdrGot = 0;
      pcGot = 0;
      pcNeed = 0;
    }
  }
  if (pcLive && millis() - pcLastFrame > 6000) { pcLive = false; pcDrawWait("PC에서 화면이 오지 않아요"); }
}

// ---------------- 오늘의 한마디 ----------------
static int qtIdx = 0;
static bool qtToday = true;
static int qtOfToday() { int d = todayDays(); return ((d % QUOTE_N) + QUOTE_N) % QUOTE_N; }
static void drawQuote() {
  const Quote& q = QUOTES[qtIdx];
  ui::renderQuote(*frame, nowWday(), q.t, q.a, qtIdx + 1, QUOTE_N, qtToday);
  presentAll();
}
static void quoteOpen() { qtIdx = qtOfToday(); qtToday = true; drawQuote(); }
static void quoteNext() {
  int n = (int)random((long)QUOTE_N - 1);
  qtIdx = (qtIdx + 1 + n) % QUOTE_N;  // 지금 것과 다른 글귀
  qtToday = false;
  drawQuote();
}
static void loadWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    if (wxOk) drawWeather("");
    else drawWeather("Wi-Fi에 연결되어 있지 않아요");
    return;
  }
  if (wxOk && millis() - wxAt < 15UL * 60000UL) { drawWeather(""); return; }  // 15분마다 새로 받음
  if (!wxOk) { wx.place = cfgWxName.c_str(); drawWeather("날씨를 불러오는 중이에요"); }
  String err;
  if (fetchWeather(err)) {
    wxOk = true;
    wxAt = millis();
    wxPage = 0;
    drawWeather("");
  } else if (!wxOk) {
    drawWeather(std::string("날씨를 불러오지 못했어요\n") + err.c_str());
  } else {
    drawWeather("");
  }
  lastInteract = millis();
}
static std::string newsStamp() {
  if (!newsOk) return std::string();
  struct tm t;
  if (!localNow(t)) return std::string();
  uint32_t ago = (millis() - newsAt) / 60000UL;
  char b[40];
  if (ago < 1) snprintf(b, sizeof b, "방금 받음");
  else snprintf(b, sizeof b, "%u분 전 받음", (unsigned)ago);
  return std::string(b);
}
static void drawNews(const std::string& msg) {
  ui::renderNews(*frame, nowWday(), newsItems, newsPage, msg, newsStamp());
  presentAll();
}
static void loadNews() {
  if (WiFi.status() != WL_CONNECTED) {
    if (newsOk) drawNews("");
    else drawNews("Wi-Fi에 연결되어 있지 않아요");
    return;
  }
  if (newsOk && millis() - newsAt < 30UL * 60000UL) { drawNews(""); return; }  // 30분마다 새로 받음
  drawNews(newsOk ? "" : "뉴스를 불러오는 중이에요");
  String err;
  if (fetchNews(err)) {
    newsOk = true;
    newsAt = millis();
    newsPage = 0;
    drawNews("");
  } else if (!newsOk) {
    drawNews(std::string("뉴스를 불러오지 못했어요\n") + err.c_str());
  }
  lastInteract = millis();
}

// ---------------- 기사 읽기 ----------------
static void drawArticle() {
  int from = artPages[artPage];
  int to = artPage + 1 < (int)artPages.size() ? artPages[artPage + 1] : (int)artRows.size();
  ui::renderArticle(*frame, nowWday(), artRows, from, to, artPage, (int)artPages.size(), newsItems[artIdx].source,
                    (const uint8_t*)artJpg.data(), artJpg.size(), artImgW, artScale);
  presentAll();
}
// PC에서 기사 열기 + QR
static void openNewsQR(int idx, App back) {
  ui::Link l;
  l.name = newsItems[idx].title;
  l.url = newsItems[idx].link;
  sendOpenUrl(l.url);
  qrBack = back;
  app = APP_QR;
  lastInteract = millis();
  ui::renderQR(*frame, nowWday(), l);
  presentAll();
}
static void openArticle(int idx) {
  artIdx = idx;
  drawNews("기사를 불러오는 중이에요");
  String err;
  bool ok = false;
  {
    BufSink page(600000);
    page.data.reserve(65536);
    if (httpGet(String(newsItems[idx].link.c_str()), &page, err)) ok = parseArticle(page.data, art);
  }
  if (!ok) { openNewsQR(idx, APP_NEWS); return; }  // 본문을 못 뽑으면 PC 열기 + QR
  artJpg.clear();
  artImgW = 0;
  int imgH = 0;
  if (art.image.compare(0, 4, "http") == 0) {
    BufSink img(500000);
    if (httpGet(String(art.image.c_str()), &img, err) && img.data.size() < 500000) {
      int w = 0, h = 0;
      bool prog = false;
      if (jpegInfo((const uint8_t*)img.data.data(), img.data.size(), w, h, prog) && !prog) {
        float sc = (float)(ui::W - 80) / w, sh = 190.f / h;
        if (sh < sc) sc = sh;
        if (sc > 1) sc = 1;
        artJpg.swap(img.data);
        artImgW = w;
        artScale = sc;
        imgH = (int)(h * sc);
      }
    }
  }
  artRows = ui::layoutArticle(*frame, newsItems[idx].title, art.paras, imgH);
  artPages = ui::paginate(artRows, ui::ART_BOTTOM - ui::ART_TOP);
  artPage = 0;
  app = APP_ARTICLE;
  lastInteract = millis();
  drawArticle();
}

// ---------------- 게임 (풍선 팡팡) ----------------
static void openGame() {
  game::renderBase(*base);
  gm.best = prefs.getInt("best", 0);
  gm.clearAll();
  gm.state = game::READY;
  gm.rng ^= millis();
  gmLast = millis();
  gmPrevDown = true;  // 메뉴를 누른 손가락이 떨어질 때까지 무시
}
static void gameTick() {
  if (millis() - gmLast < 33) { delay(2); return; }  // 초당 30장으로 제한 (화면 전송에 여유를 줌)
  uint16_t x = 0, y = 0;
  bool down = board.getTouch(&x, &y);
  bool pressed = down && !gmPrevDown;
  gmPrevDown = down;
  if (down) lastInteract = millis();
  const ui::Btn hb = ui::HOME_BTN;
  if (pressed && ui::hit(hb, x, y)) { openApp(APP_HOME); return; }
  uint32_t now = millis();
  float dt = (now - gmLast) / 1000.f;
  gmLast = now;
  bool ended = gm.update(dt, pressed, x, y);
  if (ended && gm.newBest) prefs.putInt("best", gm.best);
  copyAll(frame, base);
  gm.render(*frame);
  presentAll();
  if (gm.state != game::PLAY && millis() - lastInteract > 120000UL) goStart();
}

// ---------------- 바로가기 ----------------
// USB로 연결된 PC의 "PC 연결" 페이지가 이 줄을 읽고 사이트를 엽니다.
static void sendOpenUrl(const std::string& url) {
  Serial.print("\n@OPEN ");
  Serial.println(url.c_str());
  if (WiFi.status() == WL_CONNECTED) {  // 같은 Wi-Fi의 PC 프로그램에도 알림(USB가 없어도 열림)
    WiFiUDP u;
    u.beginPacket(IPAddress(255, 255, 255, 255), 8767);
    u.print("HMOPEN ");
    u.print(url.c_str());
    u.endPacket();
  }
}

// ---------------- 설정 웹페이지 ----------------
static void drawSettings() {
  bool on = WiFi.status() == WL_CONNECTED;
  std::string addr;
  if (on) addr = std::string("http://") + WiFi.localIP().toString().c_str();
  ui::renderSettings(*frame, nowWday(), on, std::string(wifiSsid.c_str()), addr, std::string(setPin.c_str()), FW_VERSION);
  presentAll();
}
static void sendPage(int code, const char* body) {
  String page = PAGE_HEAD;
  page += body;
  page += PAGE_TAIL;
  server.send(code, "text/html; charset=utf-8", page);
}
static void handleRoot() {
  lastInteract = millis();
  if (!server.hasArg("pin")) { sendPage(200, PAGE_PIN); return; }
  if (server.arg("pin") != setPin) { sendPage(403, PAGE_BAD); return; }
  JsonDocument doc;
  doc["pin"] = setPin;
  doc["cal"] = cfgCal;
  doc["nt"] = cfgNtok.length() > 0;
  doc["nd"] = cfgNdb;
  doc["nk"] = cfgNtd;
  doc["news"] = cfgNews;
  doc["ver"] = FW_VERSION;
  doc["ssid"] = wifiSsid;
  doc["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : String("");
  doc["w"] = ui::W;
  doc["h"] = ui::H;
  doc["fi"] = cfgFrInt;
  doc["fr"] = cfgFrRand;
  doc["fa"] = cfgFrAuto;
  doc["bd"] = cfgBuddy;
  doc["st"] = cfgStart;
  doc["rk"] = cfgRemCode;
  doc["lk"] = cfgLock;
  doc["na"] = cfgNightAuto;
  doc["ns"] = cfgNightS;
  doc["ne"] = cfgNightE;
  doc["md"] = cfgMood;
  doc["ml"] = cfgMoodLv;
  doc["wname"] = cfgWxName;
  doc["wlat"] = String(cfgWxLat, 4);
  doc["wlon"] = String(cfgWxLon, 4);
  doc["inv"] = cfgPclkInv;
  doc["count"] = cfgCount;
  doc["thm"] = ui::themeSel();
  doc["deco"] = ui::decoSel();
  doc["clk"] = prefs.getInt("clk", 0);
  doc["pclk"] = cfgPclkMHz;
  doc["sq"] = (Board::W == 480);
  doc["rst"] = cfgRestoredShow;  // 시작할 때 백업에서 되살린 설정 개수(0이면 설정이 그대로 살아 있었음)
  doc["rr"] = (int)esp_reset_reason();
  { char tb[8]; snprintf(tb, sizeof tb, "%02d:%02d", cfgTtStart / 60 % 24, cfgTtStart % 60); doc["tst"] = tb; }
  doc["tcl"] = cfgTtCl; doc["tbk"] = cfgTtBk; doc["tlu"] = cfgTtLu;
  doc["ttab"] = cfgTtab; doc["memo"] = cfgMemo;
  doc["radio"] = std::string(prefs.getString("radio", "").c_str());
  std::string names;
  for (size_t i = 0; i < cfgNames.size(); i++) { names += cfgNames[i]; names += "\n"; }
  doc["names"] = names;
  JsonArray arr = doc["links"].to<JsonArray>();
  for (size_t i = 0; i < cfgLinks.size(); i++) {
    JsonObject o = arr.add<JsonObject>();
    o["n"] = cfgLinks[i].name;
    o["u"] = cfgLinks[i].url;
  }
  std::string json;
  serializeJson(doc, json);
  replaceAll(json, "<", "\\u003c");
  std::string form = PAGE_FORM;
  replaceAll(form, "/*CFG*/", json);
  sendPage(200, form.c_str());
}
static void applyFrameForm();
static void handleSave() {
  lastInteract = millis();
  if (server.arg("pin") != setPin) { sendPage(403, PAGE_BAD); return; }
  std::string cal = trim(std::string(server.arg("cal").c_str()));
  std::string news = trim(std::string(server.arg("news").c_str()));
  if (!news.empty() && news.compare(0, 4, "http") != 0) news = "https://" + news;
  int count = atoi(server.arg("count").c_str());
  if (count < 1) count = 25;
  if (count > 60) count = 60;
  std::string names = server.arg("names").c_str();
  replaceAll(names, "\r", "");
  if (names.size() > 3000) {
    names.resize(3000);
    size_t cut = names.rfind('\n');
    if (cut != std::string::npos) names.resize(cut);
  }
  std::string links;
  for (int i = 0; i < 6; i++) {
    char kn[8], ku[8];
    snprintf(kn, sizeof kn, "ln%d", i);
    snprintf(ku, sizeof ku, "lu%d", i);
    std::string n = trim(std::string(server.arg(kn).c_str()));
    std::string u = trim(std::string(server.arg(ku).c_str()));
    if (u.empty()) continue;
    if (u.compare(0, 7, "http://") != 0 && u.compare(0, 8, "https://") != 0) u = "https://" + u;
    if (n.empty()) n = ui::domainOf(u);
    replaceAll(n, "\t", " ");
    replaceAll(n, "\n", " ");
    replaceAll(u, "\t", "");
    replaceAll(u, "\n", "");
    links += n + "\t" + u + "\n";
  }
  prefs.putString("cal", cal.c_str());
  {
    std::string nt = trim(std::string(server.arg("ntok").c_str()));
    if (nt == "-") prefs.putString("ntok", "");
    else if (!nt.empty()) prefs.putString("ntok", nt.c_str());
    prefs.putString("ndb", trim(std::string(server.arg("ndb").c_str())).c_str());
    prefs.putString("ntd", trim(std::string(server.arg("ntd").c_str())).c_str());
    nsSched = NSchema();
    nsTodo = NSchema();
  }
  prefs.putString("news", news.c_str());
  {
    std::string wn = trim(std::string(server.arg("wname").c_str()));
    float la = atof(server.arg("wlat").c_str()), lo = atof(server.arg("wlon").c_str());
    if (!wn.empty() && wn.size() < 60 && la >= -90 && la <= 90 && lo >= -180 && lo <= 180 && (la != 0 || lo != 0)) {
      prefs.putString("wname", wn.c_str());
      prefs.putFloat("wlat", la);
      prefs.putFloat("wlon", lo);
      wxOk = false;
    }
  }
  newsOk = false;
  bool inv = server.hasArg("inv");
  bool invChanged = inv != cfgPclkInv;
  if (invChanged) { prefs.putBool("pclkinv", inv); cfgPclkInv = inv; }
  bool pclkChanged = false;
  if (server.hasArg("thm")) { int v = server.arg("thm").toInt(); if (v >= -1 && v < ui::THEME_N) prefs.putInt("thm", v); }
  if (server.hasArg("deco")) { int v = server.arg("deco").toInt(); if (v >= 0 && v <= 2) prefs.putInt("deco", v); }
  if (server.hasArg("clk")) { int v = server.arg("clk").toInt(); if (v >= 0 && v < ui::CKS_COUNT) prefs.putInt("clk", v); }
  if (server.hasArg("pclk")) {
    int v = server.arg("pclk").toInt();
    if (v >= 6 && v <= 20 && v != cfgPclkMHz) { prefs.putInt("pclk", v); cfgPclkMHz = v; pclkChanged = true; }
  }
  prefs.putInt("count", count);
  prefs.putString("names", names.c_str());
  prefs.putString("links", links.c_str());
  clSaveForm();
  applyFrameForm();
  loadConfig();
  pickReset();
  schedOk[0] = schedOk[1] = false;
  weekOk = todoOk = false;
  server.send(200, "text/plain", (invChanged || pclkChanged) ? "RESTART" : "OK");
  if (invChanged || pclkChanged) {  // 화면 신호 설정은 다시 켜야 적용됨
    delay(800);
    ESP.restart();
  }
}

// ---- 사진 액자 웹 페이지 ----
static bool pinOk() { return server.arg("pin") == setPin; }
static String safePhotoName(const String& raw) {
  String n;
  for (size_t i = 0; i < raw.length() && n.length() < 40; i++) {
    char c = raw[i];
    if (isalnum((unsigned char)c) || c == '_' || c == '-') n += c;
  }
  if (n.length() == 0) return "";
  return n + ".jpg";
}
static void handlePhotos() {  // 예전 주소는 설정 페이지의 [액자] 탭으로 보냄
  server.sendHeader("Location", String("/?pin=") + setPin + "#frame");
  server.send(302, "text/plain", "");
}
static void handleRemoteInfo() {  // 설정 페이지에서 리모컨 신호가 들어오는지 확인용
  if (!pinOk()) { server.send(403, "text/plain", "pin"); return; }
  char b[160];
  snprintf(b, sizeof b, "{\"all\":%u,\"ok\":%u,\"code\":%u,\"age\":%d,\"ch\":%d,\"my\":%d,\"wd\":%u,\"wr\":%u,\"rssi\":%d}", (unsigned)remRxAll, (unsigned)remRxOk, (unsigned)remLastCode,
           remRxAt ? (int)((millis() - remRxAt) / 1000UL) : -1, (int)WiFi.channel(), cfgRemCode, (unsigned)wfDrops, (unsigned)wfLastReason, (int)WiFi.RSSI());
  server.send(200, "application/json", b);
}
static void handlePhotoList() {
  lastInteract = millis();
  if (!pinOk()) { server.send(403, "text/plain", "pin"); return; }
  frScan();
  JsonDocument doc;
  JsonArray arr = doc["files"].to<JsonArray>();
  for (auto& f : frFiles) arr.add(f);
  doc["free"] = fsReady ? (int)(LittleFS.totalBytes() - LittleFS.usedBytes()) : 0;
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}
static void handlePhotoImg() {
  lastInteract = millis();
  if (!pinOk() || !frMount()) { server.send(403, "text/plain", "x"); return; }
  String n = safePhotoName(server.arg("n"));
  File f = n.length() ? LittleFS.open(String("/p/") + n, "r") : File();
  if (!f) { server.send(404, "text/plain", "none"); return; }
  server.streamFile(f, "image/jpeg");
  f.close();
}
static void handlePhotoDel() {
  lastInteract = millis();
  if (!pinOk() || !frMount()) { server.send(403, "text/plain", "x"); return; }
  String n = safePhotoName(server.arg("n"));
  if (n.length()) LittleFS.remove(String("/p/") + n);
  frScan();
  server.send(200, "text/plain", "ok");
}
static void handlePhotoDelAll() {
  lastInteract = millis();
  if (!pinOk() || !frMount()) { server.send(403, "text/plain", "x"); return; }
  frScan();
  for (auto& f : frFiles) LittleFS.remove(String("/p/") + f);
  frScan();
  server.send(200, "text/plain", "ok");
}
static File upFile;
static String upPath;
static bool upOk = false;
static size_t upBytes = 0;
static void handlePhotoUpload() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    lastInteract = millis();
    upOk = false;
    upBytes = 0;
    upPath = "";
    if (!pinOk() || !frMount()) return;
    String n = safePhotoName(u.filename);
    if (n.length() == 0) return;
    frScan();
    if ((int)frFiles.size() >= FR_MAX) return;
    if (LittleFS.totalBytes() - LittleFS.usedBytes() < 450000UL) return;
    upPath = String("/p/") + n;
    upFile = LittleFS.open(upPath, "w");
    upOk = (bool)upFile;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (upOk) {
      upBytes += u.currentSize;
      if (upBytes > 450000UL || upFile.write(u.buf, u.currentSize) != u.currentSize) upOk = false;
    }
  } else if (u.status == UPLOAD_FILE_END || u.status == UPLOAD_FILE_ABORTED) {
    if (upFile) upFile.close();
    if ((!upOk || u.status == UPLOAD_FILE_ABORTED) && upPath.length()) LittleFS.remove(upPath);
    if (u.status == UPLOAD_FILE_ABORTED) upOk = false;
  }
}
static void handlePhotoUploadDone() {
  lastInteract = millis();
  frScan();
  if (upOk) server.send(200, "text/plain", "ok");
  else server.send(507, "text/plain", "full");
}
static void applyFrameForm() {
  prefs.putInt("fint", constrain(server.arg("fi").toInt(), 3, 3600));
  prefs.putInt("bdmin", constrain(server.arg("bd").toInt(), 0, 120));
  if (server.hasArg("st")) prefs.putInt("start", constrain(server.arg("st").toInt(), 0, 6));
  if (server.hasArg("lk")) {
    String lk = server.arg("lk");
    lk.trim();
    bool ok = lk.length() == 4;
    for (int i = 0; ok && i < 4; i++) if (!isdigit((unsigned char)lk[i])) ok = false;
    prefs.putString("lock", ok ? lk : String(""));
  }
  if (server.hasArg("rk")) prefs.putInt("rcode", constrain(server.arg("rk").toInt(), 0, 9999));
  prefs.putBool("frand", server.hasArg("fr"));
  prefs.putInt("fauto", constrain(server.arg("fa").toInt(), 0, 120));
  prefs.putBool("nauto", server.hasArg("na"));
  prefs.putInt("nS", constrain(server.arg("ns").toInt(), 0, 23));
  prefs.putInt("nE", constrain(server.arg("ne").toInt(), 0, 23));
  prefs.putInt("mood4", constrain(server.arg("md").toInt(), 0, 10));
  prefs.putInt("mlv", constrain(server.arg("ml").toInt(), 1, 5));
}
static void handleFrameSave() {
  lastInteract = millis();
  if (!pinOk()) { sendPage(403, PAGE_BAD); return; }
  applyFrameForm();
  loadFrameCfg();
  sendPage(200, PAGE_SAVED);
}

// ---------------- 교실 (시간표 · 알림장 · 모둠 · 스티커) ----------------
static int clPage = 0;  // 0 허브, 1 시간표, 2 알림장, 3 모둠, 4 스티커, 5 내 앱 목록, 6 내 앱 실행
static int clSec = -1, gmN = 5;
static bool gmShuffled = false;
static std::vector<std::string> gmMembers;
static int stkScore[ui::ST_TEAMS] = {0};
static void clLoadCfg() {
  cfgMemo = prefs.getString("memo", "").c_str();
  cfgTtab = prefs.getString("ttab", "").c_str();
  cfgTtStart = prefs.getInt("tst", 540);
  cfgTtCl = prefs.getInt("tcl", 40);
  cfgTtBk = prefs.getInt("tbk", 10);
  cfgTtLu = prefs.getInt("tlu", 50);
  gmN = prefs.getInt("gn", 5);
  if (gmN < 2) gmN = 2;
  if (gmN > 8) gmN = 8;
  String st = prefs.getString("stk", "");
  int k = 0;
  for (int i = 0; i < ui::ST_TEAMS; i++) stkScore[i] = 0;
  for (int i = 0; i < (int)st.length() && k < ui::ST_TEAMS;) {
    int j = st.indexOf(',', i);
    if (j < 0) j = st.length();
    stkScore[k++] = st.substring(i, j).toInt();
    i = j + 1;
  }
}
static void clSaveForm() {
  if (!server.hasArg("tst")) return;
  std::string tst = server.arg("tst").c_str();
  int hh = 9, mm = 0;
  if (sscanf(tst.c_str(), "%d:%d", &hh, &mm) == 2 && hh >= 0 && hh < 24 && mm >= 0 && mm < 60) prefs.putInt("tst", hh * 60 + mm);
  auto clampI = [](int v, int lo, int hi, int def) { return v < lo ? def : (v > hi ? hi : v); };
  prefs.putInt("tcl", clampI(atoi(server.arg("tcl").c_str()), 10, 90, 40));
  prefs.putInt("tbk", clampI(atoi(server.arg("tbk").c_str()), 0, 60, 10));
  prefs.putInt("tlu", clampI(atoi(server.arg("tlu").c_str()), 0, 120, 50));
  std::string tt = server.arg("ttab").c_str(), memo = server.arg("memo").c_str();
  replaceAll(tt, "\r", "");
  replaceAll(memo, "\r", "");
  if (tt.size() > 600) tt.resize(600);
  if (memo.size() > 900) memo.resize(900);
  prefs.putString("ttab", tt.c_str());
  prefs.putString("memo", memo.c_str());
  std::string rd = server.arg("radio").c_str();
  replaceAll(rd, "\r", "");
  if (rd.size() > 1600) rd.resize(1600);
  prefs.putString("radio", rd.c_str());
}
static void stkSave() {
  String o;
  for (int i = 0; i < ui::ST_TEAMS; i++) { if (i) o += ","; o += String(stkScore[i]); }
  prefs.putString("stk", o);
}
static void ttBuild(ui::TtView& v, const struct tm& t, bool valid) {
  std::vector<std::string> row;
  int wd = valid ? t.tm_wday : 0;
  if (wd >= 1 && wd <= 5) {
    size_t a = 0;
    int line = 0;
    while (a <= cfgTtab.size() && line < wd) {
      size_t b = cfgTtab.find('\n', a);
      if (b == std::string::npos) b = cfgTtab.size();
      if (line == wd - 1) {
        std::string l = cfgTtab.substr(a, b - a), cur;
        for (char c : l) {
          if (c == ',' || c == ' ' || c == '\t') { if (!cur.empty()) row.push_back(cur); cur.clear(); }
          else cur += c;
        }
        if (!cur.empty()) row.push_back(cur);
      }
      line++;
      a = b + 1;
    }
  }
  for (int i = 0; i < ui::TT_N; i++) {
    v.subj[i] = i < (int)row.size() ? row[i] : std::string();
    v.sm[i] = cfgTtStart + i * (cfgTtCl + cfgTtBk) + (i >= 4 ? cfgTtLu : 0);
    v.em[i] = v.sm[i] + cfgTtCl;
  }
  int now = valid ? t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec : 0;
  v.state = 4;
  if (!valid || wd < 1 || wd > 5) return;
  if (now < v.sm[0] * 60) { v.state = 0; v.cur = 0; v.remain = v.sm[0] * 60 - now; return; }
  for (int i = 0; i < ui::TT_N; i++) {
    if (now >= v.sm[i] * 60 && now < v.em[i] * 60) { v.state = 1; v.cur = i; v.remain = v.em[i] * 60 - now; return; }
    if (i < ui::TT_N - 1 && now >= v.em[i] * 60 && now < v.sm[i + 1] * 60) {
      v.state = (i == 3 && cfgTtLu > 0) ? 3 : 2;
      v.cur = i + 1;
      v.remain = v.sm[i + 1] * 60 - now;
      return;
    }
  }
}
static void clDrawTt() {
  struct tm t;
  bool ok = localNow(t);
  ui::TtView v;
  ttBuild(v, t, ok);
  int wd = nowWday();
  if (clSec < 0) ui::renderTtBase(*base, wd);
  copyAll(frame, base);
  ui::drawTt(*frame, wd, v);
  presentAll();
  clSec = ok ? t.tm_sec : 0;
}
static void gmShuffle() {
  int total = pickTotal();
  std::vector<int> ids;
  for (int i = 1; i <= total; i++) ids.push_back(i);
  for (int i = total - 1; i > 0; i--) { int j = (int)random((long)i + 1); int tmp = ids[i]; ids[i] = ids[j]; ids[j] = tmp; }
  gmMembers.assign(gmN, std::string());
  for (int i = 0; i < total; i++) {
    std::string nm = pickName(ids[i]);
    if (nm.empty()) nm = std::to_string(ids[i]) + "번";
    std::string& g = gmMembers[i % gmN];
    if (!g.empty()) g += ", ";
    g += nm;
  }
  gmShuffled = true;
}
static const char* const CL_NAMES[] = {"시간표", "알림장", "모둠 뽑기", "칭찬 스티커", "내 앱"};
static const char* const CL_SUBS[] = {"카운트다운", "오늘 전달 사항", "모둠 섞기", "모둠 점수판", "AI로 만든 앱"};
static int clHubN() { return 5; }
// ---- 내 앱: JSON으로 적은 작은 앱을 실행 (컴파일 없이 설정 페이지에서 넣음) ----
static constexpr int MA_SLOTS = 4;
static std::string maName;
static std::vector<MaItem> maItems;
static std::vector<std::pair<std::string, std::string>> maVars, maInit;
static int maSlot = 0, maSec = -1;
static std::string maGet(const std::string& k) {
  for (auto& v : maVars) if (v.first == k) return v.second;
  return std::string();
}
static void maSet(const std::string& k, const std::string& val) {
  for (auto& v : maVars) if (v.first == k) { v.second = val; return; }
  if (maVars.size() < 24) maVars.push_back({k, val});
}
static std::string maInterp(const std::string& t) {
  std::string out;
  for (size_t i = 0; i < t.size();) {
    if (t[i] == '{') {
      size_t e = t.find('}', i);
      if (e != std::string::npos) {
        std::string k = t.substr(i + 1, e - i - 1);
        if (k == "time") {
          struct tm tm_;
          char b[8] = "--:--";
          if (localNow(tm_)) snprintf(b, sizeof b, "%02d:%02d", tm_.tm_hour, tm_.tm_min);
          out += b;
        } else out += maGet(k);
        i = e + 1;
        continue;
      }
    }
    out += t[i++];
  }
  return out;
}
static std::string maStr(JsonVariantConst v) {
  if (v.is<const char*>()) return v.as<const char*>();
  if (v.is<long>()) return std::to_string(v.as<long>());
  if (v.is<float>()) { char b[16]; snprintf(b, sizeof b, "%g", v.as<float>()); return b; }
  return std::string();
}
// 앱 글을 읽어 구조로 바꿈. 잘못되면 이유를 err에 넣고 false
static bool maParse(const std::string& json, std::string& name, std::vector<MaItem>& items, std::vector<std::pair<std::string, std::string>>& vars, std::string& err) {
  JsonDocument doc;
  DeserializationError de = deserializeJson(doc, json);
  if (de) { err = std::string("JSON 형식 오류: ") + de.c_str(); return false; }
  name = maStr(doc["name"]);
  if (name.empty()) name = "내 앱";
  vars.clear();
  items.clear();
  if (doc["vars"].is<JsonObjectConst>()) for (JsonPairConst kv : doc["vars"].as<JsonObjectConst>()) vars.push_back({kv.key().c_str(), maStr(kv.value())});
  if (!doc["items"].is<JsonArrayConst>()) { err = "items(화면 부품 목록)가 없어요"; return false; }
  for (JsonVariantConst it : doc["items"].as<JsonArrayConst>()) {
    if (items.size() >= 7) break;
    MaItem m;
    std::string ty = maStr(it["type"]);
    if (ty == "label") m.kind = 0;
    else if (ty == "counter") m.kind = 1;
    else if (ty == "button") m.kind = 2;
    else if (ty == "timer") m.kind = 3;
    else if (ty == "pick") m.kind = 4;
    else { err = "알 수 없는 type: " + ty; return false; }
    m.text = maStr(it["text"]);
    m.var = maStr(it["var"]);
    if (it["step"].is<int>()) m.step = it["step"].as<int>();
    if (it["sec"].is<int>()) m.sec = it["sec"].as<int>();
    if (m.sec < 1) m.sec = 1;
    if (m.sec > 5999) m.sec = 5999;
    if (it["do"].is<JsonArrayConst>()) for (JsonVariantConst a : it["do"].as<JsonArrayConst>()) m.act.push_back(maStr(a));
    if (it["list"].is<JsonArrayConst>()) for (JsonVariantConst a : it["list"].as<JsonArrayConst>()) m.list.push_back(maStr(a));
    if ((m.kind == 1 || m.kind == 4) && m.var.empty()) { err = "counter/pick에는 var(변수 이름)가 필요해요"; return false; }
    if (m.kind == 4 && m.list.empty()) { err = "pick에는 list(후보 목록)가 필요해요"; return false; }
    items.push_back(m);
  }
  if (items.empty()) { err = "items가 비어 있어요"; return false; }
  return true;
}
static std::string maSlotKey(int slot) { return "app" + std::to_string(slot); }
static bool maLoadSlot(int slot, std::string* nameOut = nullptr) {
  std::string js = prefs.getString(maSlotKey(slot).c_str(), "").c_str();
  if (js.empty()) return false;
  std::string err, nm;
  std::vector<MaItem> its;
  std::vector<std::pair<std::string, std::string>> vs;
  if (!maParse(js, nm, its, vs, err)) { if (nameOut) *nameOut = "(오류) " + err; return false; }
  if (nameOut) { *nameOut = nm; return true; }
  maName = nm; maItems = its; maVars = vs; maInit = vs;
  return true;
}
static void maAct(const std::string& a) {
  char op[12] = "", k[40] = "", v[60] = "";
  int n = sscanf(a.c_str(), "%11s %39s %59[^\n]", op, k, v);
  std::string o = op;
  if (o == "reset") { maVars = maInit; return; }
  if (n < 2) return;
  if (o == "set" && n >= 3) maSet(k, v);
  else if (o == "add" || o == "sub") {
    long cur = atol(maGet(k).c_str()), d = n >= 3 ? atol(v) : 1;
    maSet(k, std::to_string(o == "add" ? cur + d : cur - d));
  }
}
static void maDraw() {
  std::vector<ui::MaRow> rows;
  for (auto& m : maItems) {
    ui::MaRow r;
    r.kind = m.kind;
    r.text = maInterp(m.text);
    if (m.kind == 1) r.value = maGet(m.var);
    else if (m.kind == 3) {
      int rem = m.run ? (int)((int32_t)(m.endAt - millis()) / 1000) + 1 : (m.done ? 0 : m.sec);
      if (rem < 0) rem = 0;
      char b[12];
      snprintf(b, sizeof b, "%02d:%02d", rem / 60, rem % 60);
      r.value = m.done && !m.run ? "끝!" : b;
      r.b1 = m.run ? "멈춤" : "시작";
    } else if (m.kind == 4) { r.value = maGet(m.var); r.b1 = "뽑기"; }
    rows.push_back(r);
  }
  ui::renderMyApp(*frame, nowWday(), maName, rows);
  presentAll();
  maSec = (int)(millis() / 1000);
}
static void maTap(int tx, int ty) {
  int n = (int)maItems.size();
  for (int i = 0; i < n; i++) {
    MaItem& m = maItems[i];
    bool changed = false;
    if (m.kind == 1) {
      long cur = atol(maGet(m.var).c_str());
      if (ui::hit(ui::maBtn(i, n, 0), tx, ty)) { maSet(m.var, std::to_string(cur - m.step)); changed = true; }
      else if (ui::hit(ui::maBtn(i, n, 1), tx, ty)) { maSet(m.var, std::to_string(cur + m.step)); changed = true; }
    } else if (m.kind == 2 && ui::hit(ui::maMainBtn(i, n, 2), tx, ty)) {
      for (auto& a : m.act) maAct(a);
      changed = true;
    } else if (m.kind == 3 && ui::hit(ui::maMainBtn(i, n, 3), tx, ty)) {
      if (m.run) { m.run = false; m.sec = max(1, (int)((int32_t)(m.endAt - millis()) / 1000)); }
      else { m.run = true; m.done = false; m.endAt = millis() + (uint32_t)m.sec * 1000UL; }
      changed = true;
    } else if (m.kind == 4 && ui::hit(ui::maMainBtn(i, n, 4), tx, ty)) {
      maSet(m.var, m.list[(size_t)random((long)m.list.size())]);
      changed = true;
    }
    if (changed) { maDraw(); return; }
  }
}
static void maTick() {
  bool any = false, redraw = false;
  for (auto& m : maItems) {
    if (m.kind != 3 || !m.run) continue;
    any = true;
    if ((int32_t)(millis() - m.endAt) >= 0) { m.run = false; m.done = true; redraw = true; }
  }
  if (redraw || (any && (int)(millis() / 1000) != maSec)) maDraw();
}
static void handleAppSave() {
  if (server.arg("pin") != setPin) { server.send(403, "application/json", "{\"ok\":false,\"msg\":\"PIN이 달라요\"}"); return; }
  int slot = server.arg("slot").toInt();
  if (slot < 0 || slot >= MA_SLOTS) { server.send(200, "application/json", "{\"ok\":false,\"msg\":\"칸 번호가 잘못됐어요\"}"); return; }
  std::string js = trim(std::string(server.arg("json").c_str()));
  if (js.empty()) {
    prefs.remove(maSlotKey(slot).c_str());
    server.send(200, "application/json", "{\"ok\":true,\"msg\":\"지웠어요\"}");
    return;
  }
  if (js.size() > 3500) { server.send(200, "application/json", "{\"ok\":false,\"msg\":\"앱 글이 너무 길어요(3500자 이하)\"}"); return; }
  std::string err, nm;
  std::vector<MaItem> its;
  std::vector<std::pair<std::string, std::string>> vs;
  if (!maParse(js, nm, its, vs, err)) {
    JsonDocument d;
    d["ok"] = false;
    d["msg"] = err;
    std::string o;
    serializeJson(d, o);
    server.send(200, "application/json", o.c_str());
    return;
  }
  prefs.putString(maSlotKey(slot).c_str(), js.c_str());
  JsonDocument d;
  d["ok"] = true;
  d["msg"] = "저장했어요: " + nm + " (디스플레이 [교실] → [내 앱])";
  std::string o;
  serializeJson(d, o);
  server.send(200, "application/json", o.c_str());
}
static void handleAppGet() {
  if (server.arg("pin") != setPin) { server.send(403, "text/plain", ""); return; }
  int slot = server.arg("slot").toInt();
  if (slot < 0 || slot >= MA_SLOTS) { server.send(200, "text/plain", ""); return; }
  server.send(200, "text/plain; charset=utf-8", prefs.getString(maSlotKey(slot).c_str(), ""));
}
static void clDrawMyAppList() {
  static std::string nm[MA_SLOTS];
  static char nb[MA_SLOTS][8];
  static const char* names[MA_SLOTS];
  static const char* subs[MA_SLOTS];
  for (int i = 0; i < MA_SLOTS; i++) {
    std::string n;
    bool ok = maLoadSlot(i, &n);
    nm[i] = n.empty() ? "(비어 있음)" : n;
    names[i] = nm[i].c_str();
    subs[i] = ok ? "눌러서 실행" : (n.empty() ? "설정 페이지에서 넣어요" : "앱 글을 고쳐 주세요");
    (void)nb;
  }
  ui::renderClassHub(*frame, nowWday(), names, subs, MA_SLOTS, "내 앱");
  presentAll();
}

static void clDraw() {
  int wd = nowWday();
  switch (clPage) {
    case 0: ui::renderClassHub(*frame, wd, CL_NAMES, CL_SUBS, clHubN()); presentAll(); break;
    case 1: clSec = -1; clDrawTt(); break;
    case 2: ui::renderMemo(*frame, wd, dayTitle(0), cfgMemo); presentAll(); break;
    case 3: ui::renderGroups(*frame, wd, gmN, gmMembers, gmShuffled); presentAll(); break;
    case 4: ui::renderStickers(*frame, wd, stkScore); presentAll(); break;
    case 5: clDrawMyAppList(); break;
    case 6: maDraw(); break;
  }
}
static void clOpen(int page) {
  clPage = page;
  lastInteract = millis();
  clDraw();
}
static void clLoop(bool tap, int tx, int ty, bool home) {
  if (home) { if (clPage == 0) openApp(APP_HOME); else if (clPage == 6) clOpen(5); else clOpen(0); return; }
  if (tap) lastInteract = millis();
  if (clPage == 0) {
    if (tap) for (int i = 0; i < clHubN(); i++) if (ui::hit(ui::clHubRect(i, clHubN()), tx, ty)) { clOpen(i + 1); return; }
  } else if (clPage == 5) {
    if (tap) for (int i = 0; i < MA_SLOTS; i++) if (ui::hit(ui::clHubRect(i, MA_SLOTS), tx, ty)) {
      if (maLoadSlot(i)) { maSlot = i; clOpen(6); }
      return;
    }
  } else if (clPage == 6) {
    if (tap) maTap(tx, ty);
    maTick();
  } else if (clPage == 1) {
    struct tm t;
    if (localNow(t) && t.tm_sec != clSec) clDrawTt();
  } else if (clPage == 3 && tap) {
    if (ui::hit(ui::GM_MINUS, tx, ty) && gmN > 2) { gmN--; prefs.putInt("gn", gmN); gmShuffled = false; clDraw(); }
    else if (ui::hit(ui::GM_PLUS, tx, ty) && gmN < 8) { gmN++; prefs.putInt("gn", gmN); gmShuffled = false; clDraw(); }
    else if (ui::hit(ui::GM_SHUF, tx, ty)) { gmShuffle(); clDraw(); }
  } else if (clPage == 4 && tap) {
    for (int i = 0; i < ui::ST_TEAMS; i++) {
      ui::Btn b = ui::stCard(i);
      if (!ui::hit(b, tx, ty)) continue;
      stkScore[i] += (tx < b.x + b.w / 2) ? -1 : 1;
      if (stkScore[i] < 0) stkScore[i] = 0;
      stkSave();
      clDraw();
      return;
    }
    if (ui::hit(ui::ST_RESET, tx, ty)) { for (int i = 0; i < ui::ST_TEAMS; i++) stkScore[i] = 0; stkSave(); clDraw(); }
  }
}

// ---------------- 스피커 테스트(4인치 보드의 I2S 앰프) ----------------
#ifdef BOARD_SQUARE4
#include <ESP_I2S.h>
static I2SClass spk;
#endif
static bool spkOn = false;
static int sndVol = 6;
static const char* sndMsg = "버튼을 눌러 소리를 들어 보세요";
static int spkPin[3] = {1, 2, 40};  // BCLK, LRCK, DOUT (Guition 4848S040 NS4168 앰프) — 핀 찾기로 맞춘 값은 저장해 둠
static bool spkStart(int b, int w, int d) {
#ifdef BOARD_SQUARE4
  if (spkOn) { spk.end(); spkOn = false; }
  spk.setPins(b, w, d);
  spkOn = spk.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
#endif
  return spkOn;
}
static bool spkBegin() {
  if (spkOn) return true;
  spkPin[0] = prefs.getInt("spb", 1); spkPin[1] = prefs.getInt("spw", 2); spkPin[2] = prefs.getInt("spd", 40);
  return spkStart(spkPin[0], spkPin[1], spkPin[2]);
}
// 핀 찾기: 쓸 수 있는 핀 6개로 만든 조합을 차례로 시험(삐 소리) — 소리가 나는 순간 화면을 누르면 저장
static const int SCAN_PINS[6] = {1, 2, 40, 41, 42, 47};
static uint16_t tx0, ty0;
static char sndBuf[72];
static int sndScan = -1;  // -1 꺼짐, 0.. 현재 조합 번호
static void scanCombo(int idx, int out[3]) {
  int n = 0;
  for (int a = 0; a < 6; a++) for (int b = 0; b < 6; b++) for (int c = 0; c < 6; c++) {
    if (a == b || b == c || a == c) continue;
    if (n++ == idx) { out[0] = SCAN_PINS[a]; out[1] = SCAN_PINS[b]; out[2] = SCAN_PINS[c]; return; }
  }
  out[0] = out[1] = out[2] = -1;
}
static void spkTone(int hz, int ms) {  // hz 0 = 쉼표
  if (!spkOn) return;
  const int rate = 16000, n = rate * ms / 1000;
  const float amp = 2600.f * sndVol;
  int16_t buf[256];
  float ph = 0.f;
  const float dph = hz > 0 ? 6.2832f * hz / rate : 0.f;
  for (int i = 0; i < n;) {
    int m = n - i < 256 ? n - i : 256;
    for (int j = 0; j < m; j++, i++) {
      float env = 1.f;
      int e = rate / 100;  // 10ms 페이드(딱 소리 방지)
      if (i < e) env = (float)i / e;
      else if (n - i < e) env = (float)(n - i) / e;
      buf[j] = hz > 0 ? (int16_t)(sinf(ph) * amp * env) : 0;
      ph += dph;
      if (ph > 6.2832f) ph -= 6.2832f;
    }
#ifdef BOARD_SQUARE4
    spk.write((uint8_t*)buf, m * 2);
#endif
  }
}
static bool spkScanBeep(int hz) {  // 짧은 소리 4번 사이에 화면 터치를 확인. 눌렸으면 true
  uint16_t tx, ty;
  for (int i = 0; i < 4; i++) {
    spkTone(hz, 100);
    if (board.getTouch(&tx, &ty)) return true;
  }
  return false;
}
// ---------------- 인터넷 라디오 (4인치 전용) ----------------
static int sndPage = 0;  // 0 허브, 1 소리 테스트, 2 인터넷 라디오
struct RadioSt { std::string name, url; };
static std::vector<RadioSt> radioList;
static int radioSel = -1;
static volatile int radioState = 0;  // 0 대기, 1 연결 중, 2 재생 중, 3 실패
static char radioTitle[120] = "";
static char radioInfo[100] = "";
static char radioStat[48] = "";  // "버퍼 N% · 신호 -NN"
static volatile int radioBufPct = -1;  // 입력 버퍼가 찬 비율(%), 끊김 원인 확인용  // 마지막 상태 메시지(연결이 안 될 때 이유 표시용)
static uint32_t radioConnAt = 0;
static void radioLoadList() {
  radioList.clear();
  std::string raw = prefs.getString("radio", "").c_str();
  if (raw.empty())
    raw = "KBS 1라디오|http://serpent0.duckdns.org:8088/kbs1radio.pls\nKBS 클래식FM|http://serpent0.duckdns.org:8088/kbsfm.pls\nKBS 쿨FM|http://serpent0.duckdns.org:8088/kbs2fm.pls\nMBC 표준FM|http://serpent0.duckdns.org:8088/mbcsfm.pls\nMBC FM4U|http://serpent0.duckdns.org:8088/mbcfm.pls\nSBS 파워FM|http://serpent0.duckdns.org:8088/sbsfm.pls\nSBS 러브FM|http://serpent0.duckdns.org:8088/sbs2fm.pls\nEBS FM|https://ebsonair.ebs.co.kr/fmradiofamilypc/familypc1m/playlist.m3u8\nYTN 뉴스FM|https://radiolive.ytn.co.kr/radio/_definst_/20211118_fmlive/playlist.m3u8\n국악방송|https://mgugaklive.nowcdn.co.kr/gugakradio/gugakradio.stream/playlist.m3u8\n안동MBC FM4U|https://live.andongmbc.co.kr/live/fmlive/playlist.m3u8\nSomaFM Groove Salad|https://ice1.somafm.com/groovesalad-128-mp3";
  size_t pos = 0;
  while (pos <= raw.size() && (int)radioList.size() < ui::RAD_MAX) {
    size_t e = raw.find('\n', pos);
    if (e == std::string::npos) e = raw.size();
    std::string line = raw.substr(pos, e - pos);
    pos = e + 1;
    size_t bar = line.find('|');
    if (bar == std::string::npos) continue;
    RadioSt r;
    r.name = line.substr(0, bar);
    r.url = line.substr(bar + 1);
    while (!r.url.empty() && (r.url.back() == ' ' || r.url.back() == '\r')) r.url.pop_back();
    if (r.name.empty() || r.url.size() < 8) continue;
    radioList.push_back(r);
  }
}
static std::vector<std::string> radioNames() {
  std::vector<std::string> n;
  for (auto& r : radioList) n.push_back(r.name);
  return n;
}
#ifdef BOARD_SQUARE4
#include <Audio.h>
static TaskHandle_t radioTask = nullptr;
static volatile bool radioRun = false;
static volatile int radioCmd = 0;  // 1 연결, 2 정지, 3 음량
static volatile int radioVolReq = 12;
static char radioUrl[220];
static void radioTaskFn(void*) {
  Audio* a = new Audio();
  a->setPinout(1, 2, 40);
  a->setVolume(radioVolReq);
  Audio::audio_info_callback = [](Audio::msg_t m) {
    if (m.e == Audio::evt_streamtitle && m.s) strlcpy(radioTitle, m.s, sizeof radioTitle);
    else if (m.e == Audio::evt_info && m.msg && m.msg[0]) strlcpy(radioInfo, m.msg, sizeof radioInfo);
  };
  uint32_t playAt = 0; bool diagDone = true;
  while (radioRun) {
    int c = radioCmd;
    if (c) {
      radioCmd = 0;
      if (c == 1) { a->stopSong(); radioTitle[0] = 0; radioState = a->connecttohost(radioUrl) ? 1 : 3; }
      else if (c == 2) { a->stopSong(); radioState = 0; }
      else if (c == 3) a->setVolume(radioVolReq);
    }
    a->loop();
    { static uint32_t bt = 0; if (millis() - bt > 500) { bt = millis(); uint32_t f = a->inBufferFilled(), fr = a->inBufferFree(); radioBufPct = (int)(f * 100ULL / (f + fr + 1)); } }
    if (radioState == 1 && a->isRunning()) { radioState = 2; playAt = millis(); diagDone = false; }
    if (radioState == 2 && !diagDone && millis() - playAt > 4000) {  // 재생 4초 뒤 상태를 한 번 표시(소리 문제 확인용)
      diagDone = true;
      if (!radioTitle[0]) {
        uint32_t fill = a->inBufferFilled(), fr = a->inBufferFree();
        snprintf(radioTitle, sizeof radioTitle, "%s %ukbps 버퍼%u%% 볼륨%u", a->getCodecname(), (unsigned)(a->getBitRate() / 1000),
                 (unsigned)(fill * 100ULL / (fill + fr + 1)), (unsigned)a->getVolume());
      }
    }
    vTaskDelay(1);
  }
  a->stopSong();
  Audio::audio_info_callback = nullptr;
  delete a;
  radioTask = nullptr;
  vTaskDelete(nullptr);
}
static void radioStart() {
  if (radioTask) return;
  if (spkOn) { spk.end(); spkOn = false; }  // 소리 테스트가 쓰던 I2S를 먼저 반납
  radioRun = true;
  radioState = 0;
  radioVolReq = sndVol * 2;
  xTaskCreatePinnedToCore(radioTaskFn, "radio", 16384, nullptr, 6, &radioTask, 1);  // Wi-Fi 처리와 겹치지 않게 코어1
}
static void radioStop() {
  if (!radioTask) return;
  radioRun = false;
  uint32_t t = millis();
  while (radioTask && millis() - t < 3000) delay(10);
  radioState = 0;
}
// KBS·MBC·SBS는 방송 주소가 수시로 바뀌므로, 안내 주소(API)에서 지금 쓸 수 있는 주소를 받아 옴
static String radioResolve(const std::string& u) {
  const bool kbs = u.find("cfpwwwapi.kbs.co.kr") != std::string::npos;
  const bool txt = u.find("sminiplay.imbc.com") != std::string::npos || u.find("apis.sbs.co.kr/play-api") != std::string::npos;
  if (!kbs && !txt) return String(u.c_str());
  if (WiFi.status() != WL_CONNECTED) return "";
  WiFiClientSecure cl;
  cl.setInsecure();
  HTTPClient http;
  http.setTimeout(8000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(cl, u.c_str())) { snprintf(radioInfo, sizeof radioInfo, "주소를 열지 못함"); return ""; }
  http.addHeader("User-Agent", "Mozilla/5.0");
  int code = http.GET();
  String body = code == 200 ? http.getString() : String();
  http.end();
  if (body.isEmpty()) { snprintf(radioInfo, sizeof radioInfo, "주소 받기 실패 (HTTP %d)", code); return ""; }
  if (kbs) {
    // 응답: channel.item[] 중 media_type이 "radio"인 항목의 service_url(보이는 라디오 영상은 제외)
    String best, first;
    JsonDocument doc;
    if (!deserializeJson(doc, body)) {
      JsonArray items = doc["channel"]["item"].as<JsonArray>();
      for (JsonObject it : items) {
        String su = it["service_url"] | "";
        if (su.isEmpty()) continue;
        if (first.isEmpty()) first = su;
        String mt = it["media_type"] | "";
        if (mt == "radio" && best.isEmpty()) best = su;
      }
    }
    if (best.isEmpty()) best = first;
    if (best.isEmpty()) {  // 구조가 달라졌을 때를 대비해 글자에서 직접 찾음
      int k = body.indexOf("\"service_url\"");
      int a = k < 0 ? -1 : body.indexOf('"', body.indexOf(':', k) + 1);
      int b = a < 0 ? -1 : body.indexOf('"', a + 1);
      if (a >= 0 && b >= 0) best = body.substring(a + 1, b);
    }
    if (best.isEmpty()) { snprintf(radioInfo, sizeof radioInfo, "KBS 응답에 주소가 없음"); return ""; }
    best.replace("\\/", "/");
    best.replace("\\u0026", "&");
    return best;
  }
  body.trim();
  if (body.startsWith("\"")) body = body.substring(1, body.length() - 1);
  body.replace("\\/", "/");
  if (!body.startsWith("http")) snprintf(radioInfo, sizeof radioInfo, "받은 주소 이상: %.60s", body.c_str());
  return body.startsWith("http") ? body : String();
}
static void radioPlay(int i) {
  if (i < 0 || i >= (int)radioList.size()) return;
  radioStart();
  radioSel = i;
  radioState = 1;
  radioConnAt = millis();
  radioTitle[0] = 0;
  radioInfo[0] = 0;
  { ui::renderRadio(*frame, nowWday(), radioNames(), radioSel, radioState, sndVol, ""); presentAll(); }
  String real = radioResolve(radioList[i].url);
  if (real.isEmpty()) { radioState = 3; return; }
  strlcpy(radioUrl, real.c_str(), sizeof radioUrl);
  radioCmd = 1;
}
static void radioVol() { radioVolReq = sndVol * 2; radioCmd = 3; }
#else
static void radioStop() {}
#endif
static void sndDraw() {
  if (sndPage == 0) {
    static const char* N[2] = {"소리 테스트", "인터넷 라디오"};
    static const char* D[2] = {"스피커가 나오는지 확인", "방송 듣기"};
    ui::renderClassHub(*frame, nowWday(), N, D, 2, "소리");
  } else if (sndPage == 1) ui::renderSound(*frame, nowWday(), sndVol, Board::HAS_SPK, sndMsg);
  else ui::renderRadio(*frame, nowWday(), radioNames(), radioSel, radioState, sndVol, std::string(radioState == 3 ? radioInfo : radioTitle), std::string(radioStat));
  presentAll();
}
static void sndPlay(int k) {
  if (!spkBegin()) { sndMsg = "스피커를 켜지 못했어요"; return; }
  static const int DO[] = {262, 294, 330, 349, 392};
  if (k == 0) { spkTone(1000, 400); }
  else if (k == 1) { for (int i = 0; i < 5; i++) { spkTone(DO[i], 280); spkTone(0, 30); } }
  else if (k == 2) { spkTone(784, 260); spkTone(659, 260); spkTone(523, 520); }
  else {  // 반짝반짝 작은 별 앞부분
    static const int M[] = {262, 262, 392, 392, 440, 440, 392};
    for (int i = 0; i < 7; i++) { spkTone(M[i], i == 6 ? 520 : 260); spkTone(0, 40); }
  }
  spkTone(0, 80);
#ifdef BOARD_SQUARE4
  spk.end();  // 재생이 끝나면 I2S를 꺼서 앰프에 클럭이 계속 가지 않게 함(고주파 잡음 방지)
  spkOn = false;
#endif
}

// ---------------- 앱 전환 ----------------
static void leaveApps() {
  if (app == APP_SOUND) radioStop();
  if (app == APP_FRAME) frLeave();
  if (app == APP_PCVIEW) pcClose();
  if (serverOn) { server.stop(); serverOn = false; }
  app = APP_MEAL;
}
static bool isSaver(App x);
static void openApp(App a) {
  if (!isSaver(a) && a != APP_LOCK) hasResume = false;
  if (app == APP_FRAME && a != APP_FRAME) frLeave();
  if (app == APP_PCVIEW && a != APP_PCVIEW) pcClose();
  if (app == APP_SOUND && a != APP_SOUND) radioStop();
  if (a != APP_SETTINGS && serverOn) { server.stop(); serverOn = false; }
  app = a;
  lastInteract = millis();
  switch (a) {
    case APP_HOME: drawHome(); break;
    case APP_TIMER: drawTimerFull(); break;
    case APP_SCHED: schedMode = 0; schedTomorrow = false; schedOk[0] = schedOk[1] = false; weekErrAt = todoErrAt = 0; loadSched(); break;  // 열 때 묵은 내용을 먼저 보여 주고 뒤에서 새로 받음
    case APP_PICK: drawPickFull(pickLast > 0); break;
    case APP_LINKS: ui::renderLinks(*frame, nowWday(), cfgLinks); presentAll(); break;
    case APP_NEWS: loadNews(); break;
    case APP_WEATHER: wxPage = 0; loadWeather(); break;
    case APP_GAME: openGame(); break;
    case APP_CLOCK:
      clockStyle = prefs.getInt("clk", 0) % ui::CKS_COUNT;
      if (clockStyle < 0) clockStyle = 0;
      ui::renderClockStyleBase(*base, clockStyle, nowWday(), todayDays());
      clockSec = -1;
      break;
    case APP_FRAME: frStart(); break;
    case APP_BUDDY: buddyStart(); break;
    case APP_WIFI: wfOpen(); break;
    case APP_PCVIEW: pcOpen(); break;
    case APP_LOCK: lkIn = ""; lkMsg.clear(); ui::renderLock(*frame, nowWday(), 0, 4, ""); presentAll(); break;
    case APP_QUOTE: quoteOpen(); break;
    case APP_CLASS: clOpen(0); break;
    case APP_SOUND: sndVol = prefs.getInt("svol", 6); sndMsg = "버튼을 눌러 소리를 들어 보세요"; sndPage = 0; radioLoadList(); radioSel = -1; radioState = 0; radioTitle[0] = 0; sndDraw(); break;
    case APP_SETTINGS:
      setPin = String(1000 + (int)random(9000L));
      if (WiFi.status() == WL_CONNECTED) { server.begin(); serverOn = true; }
      drawSettings();
      break;
    default: break;
  }
}
static void goMeal() {
  leaveApps();
  if (state == ST_SHOW && !pages.empty()) {
    curPage = homePage;
    showPages(false);
  } else if (wifiSsid.length() == 0) {
    showStatus(ui::ICON_WIFI, "Wi-Fi 설정이 필요해요", "USB를 연결한 채로 설치 사이트에서\n[Wi-Fi 연결]을 눌러 주세요");
    setState(ST_NEED_WIFI);
  } else if (WiFi.status() == WL_CONNECTED) {
    statusWday = nowWday();
    showStatus(ui::ICON_SPINNER, "급식 정보 불러오는 중", "NEIS 교육정보 개방 포털");
    setState(ST_LOADING);
  } else {
    startConnect();
  }
}
// 첫 화면(설정에서 고름)으로 돌아감. 가만히 있다가 돌아갈 때는 "입력 없음" 시간을 이어 가서 버디가 제때 나오게 함
static App startTarget() {
  switch (cfgStart) {
    case 2: return APP_CLOCK;
    case 3: return APP_WEATHER;
    case 4: return APP_FRAME;
    case 5: return APP_BUDDY;
    case 6: return APP_QUOTE;
    default: return APP_MEAL;
  }
}
static bool isSaver(App x) { return x == startTarget() || x == APP_BUDDY || x == APP_LOCK || x == APP_FRAME; }
// 화면보호기 전에 쓰던 메뉴를 기억해 두었다가, 화면을 다시 누르면 그 메뉴로 돌아감
static bool resumable(App x) {
  return !isSaver(x) && x != APP_MEAL && x != APP_SETTINGS && x != APP_PCVIEW && x != APP_GAME && x != APP_QR && x != APP_ARTICLE;
}
static void resumeNow() {
  App r = (App)resumeApp;
  hasResume = false;
  lastInteract = millis();
  openApp(r);
}
static void goStart() {
  uint32_t li = lastInteract;
  App from = app;
  bool keep = resumable(from);
  App target = startTarget();
  if (target == APP_MEAL) { goMeal(); if (keep) { resumeApp = from; hasResume = true; } return; }
  if (app == target) return;
  openApp(target);
  lastInteract = li;
  if (keep) { resumeApp = from; hasResume = true; }
}
static bool buddyAllowedHere() {
  if (app == APP_BUDDY || app == APP_FRAME || app == APP_SETTINGS || app == APP_GAME || app == APP_PCVIEW || app == APP_LOCK) return false;
  if (app == APP_TIMER && (tmRunning || tmDone)) return false;
  if (app == APP_WIFI && wfStage > 0) return false;
  return true;
}
static void appLoop() {
  if (app == APP_GAME) { gameTick(); return; }
  if (buddyAllowedHere() && buddyDue()) {  // 어느 메뉴에서든 입력이 없으면 버디
    App from = app;
    openApp(APP_BUDDY);
    if (resumable(from)) { resumeApp = from; hasResume = true; }
    return;
  }
  int tx = 0, ty = 0;
  bool tap = waitTap(tx, ty);
  if (tap && hasResume && app != APP_BUDDY && app != APP_LOCK && isSaver(app)) { resumeNow(); return; }  // 화면보호기를 누르면 보호기 전 메뉴로
  const ui::Btn hb = ui::HOME_BTN;
  bool home = tap && ui::hit(hb, tx, ty);
  uint32_t idle = millis() - lastInteract;
  switch (app) {
    case APP_HOME: {
      if (tap) {
        for (int i = 0; i < ui::MI_COUNT; i++) {
          if (!ui::hit(ui::menuRect(i), tx, ty)) continue;
          switch (i) {
            case ui::MI_MEAL: goMeal(); break;
            case ui::MI_SCHED: openApp(APP_SCHED); break;
            case ui::MI_NEWS: openApp(APP_NEWS); break;
            case ui::MI_WEATHER: openApp(APP_WEATHER); break;
            case ui::MI_QUOTE: openApp(APP_QUOTE); break;
            case ui::MI_WIFI: openApp(APP_WIFI); break;
            case ui::MI_PC: openApp(APP_PCVIEW); break;
            case ui::MI_CLOCK: openApp(APP_CLOCK); break;
            case ui::MI_FRAME: openApp(APP_FRAME); break;
            case ui::MI_TIMER: openApp(APP_TIMER); break;
            case ui::MI_PICK: openApp(APP_PICK); break;
            case ui::MI_GAME: openApp(APP_GAME); break;
            case ui::MI_LINKS: openApp(APP_LINKS); break;
            case ui::MI_CLASS: openApp(APP_CLASS); break;
            case ui::MI_SOUND: openApp(APP_SOUND); break;
            case ui::MI_SETTINGS: openApp(APP_SETTINGS); break;
            default: openApp(APP_SETTINGS); break;
          }
          return;
        }
      }
      struct tm t;
      if (localNow(t) && t.tm_min != homeMinute) drawHome();
      if (idle > 90000UL) goStart();
      break;
    }
    case APP_TIMER:
      timerLoop(tap, tx, ty, home);
      if (app == APP_TIMER && !tmRunning && !tmDone && millis() - lastInteract > 120000UL) goStart();
      break;
    case APP_SCHED: {
      njPoll();
      if (home) openApp(APP_HOME);
      else if (tap) schedTap(tx, ty);
      else if (idle > 90000UL && schedMode != 5 && schedMode != 6) goStart();
      break;
    }
    case APP_SOUND:
      if (sndPage == 0) {  // 허브
        if (home) { openApp(APP_HOME); break; }
        if (tap) {
          for (int i = 0; i < 2; i++) if (ui::hit(ui::clHubRect(i, 2), tx, ty)) {
            sndPage = i + 1;
            if (sndPage == 2 && !Board::HAS_SPK) sndPage = 0;
            sndDraw();
            break;
          }
          lastInteract = millis();
        } else if (idle > 180000UL) goStart();
        break;
      }
      if (sndPage == 2) {  // 인터넷 라디오
        if (home) { radioStop(); sndPage = 0; sndDraw(); break; }
#ifdef BOARD_SQUARE4
        if (radioState == 1 && millis() - radioConnAt > 20000UL) { radioState = 3; radioCmd = 2; }
        static int lastRs = -1; static char lastTitle[120] = "", lastInfo[100] = "";
        if (radioState != lastRs || strcmp(lastTitle, radioTitle) != 0 || (radioState == 3 && strcmp(lastInfo, radioInfo) != 0)) {  // 상태·곡명이 바뀌면 화면 갱신
          lastRs = radioState; strlcpy(lastTitle, radioTitle, sizeof lastTitle); strlcpy(lastInfo, radioInfo, sizeof lastInfo);
          sndDraw();
        }
        if (radioState == 2) {  // 3초마다 버퍼·신호 세기를 아래 줄에만 갱신(전체 화면을 다시 보내지 않음)
          static uint32_t lastStat = 0;
          if (millis() - lastStat > 3000) {
            lastStat = millis();
            snprintf(radioStat, sizeof radioStat, "버퍼 %d%% · 신호 %d", (int)radioBufPct, (int)WiFi.RSSI());
            ui::renderRadio(*frame, nowWday(), radioNames(), radioSel, radioState, sndVol, std::string(radioTitle), std::string(radioStat));
            presentRect(0, 344, Board::W, 32);
          }
        } else radioStat[0] = 0;
        if (radioState == 1 || radioState == 2) lastInteract = millis();  // 듣는 동안 화면 보호기로 넘어가지 않음
        if (tap) {
          bool done = false;
          for (int i = 0; i < (int)radioList.size() && !done; i++) if (ui::hit(ui::radRow(i), tx, ty)) { radioPlay(i); sndDraw(); done = true; }
          if (!done && ui::hit(ui::radStop(), tx, ty)) { radioCmd = 2; radioState = 0; radioTitle[0] = 0; sndDraw(); }
          else if (!done && ui::hit(ui::radMinus(), tx, ty)) { if (sndVol > 1) sndVol--; prefs.putInt("svol", sndVol); radioVol(); sndDraw(); }
          else if (!done && ui::hit(ui::radPlus(), tx, ty)) { if (sndVol < ui::SND_VOL_MAX) sndVol++; prefs.putInt("svol", sndVol); radioVol(); sndDraw(); }
          lastInteract = millis();
        }
#endif
        break;
      }
      if (sndScan >= 0) {  // 핀 찾는 중
        int c[3];
        scanCombo(sndScan, c);
        if (c[0] < 0) { sndScan = -1; sndMsg = "찾지 못했어요. 앰프 켜기 핀이 따로 있을 수 있어요"; ui::renderSound(*frame, nowWday(), sndVol, Board::HAS_SPK, sndMsg); presentAll(); break; }
        snprintf(sndBuf, sizeof sndBuf, "핀 찾는 중 %d/120 · 소리 나면 화면을 누르세요", sndScan + 1);
        sndMsg = sndBuf;
        ui::renderSound(*frame, nowWday(), sndVol, Board::HAS_SPK, sndMsg); presentAll();
        if (sndScan == 0) delay(400);
        bool heard = false;
        if (spkStart(c[0], c[1], c[2])) heard = spkScanBeep(1000);
        spkTone(0, 150);
        lastInteract = millis();
        if (heard) {
          spkPin[0] = c[0]; spkPin[1] = c[1]; spkPin[2] = c[2];
          prefs.putInt("spb", c[0]); prefs.putInt("spw", c[1]); prefs.putInt("spd", c[2]);
          snprintf(sndBuf, sizeof sndBuf, "저장했어요: BCLK %d · LRCK %d · DOUT %d", c[0], c[1], c[2]);
          sndScan = -1;
          sndMsg = sndBuf;
          ui::renderSound(*frame, nowWday(), sndVol, Board::HAS_SPK, sndMsg); presentAll();
          while (board.getTouch(&tx0, &ty0)) delay(20);
        } else sndScan++;
        break;
      }
      if (home) { sndPage = 0; sndDraw(); break; }
      if (tap) {
        bool redraw = true;
        if (ui::hit(ui::sndFind(), tx, ty)) { sndScan = 0; sndMsg = "핀 찾기를 시작해요"; redraw = false; lastInteract = millis(); }
        else if (ui::hit(ui::sndMinus(), tx, ty)) { if (sndVol > 1) sndVol--; prefs.putInt("svol", sndVol); sndMsg = "음량을 낮췄어요"; }
        else if (ui::hit(ui::sndPlus(), tx, ty)) { if (sndVol < ui::SND_VOL_MAX) sndVol++; prefs.putInt("svol", sndVol); sndMsg = "음량을 높였어요"; }
        else {
          redraw = false;
          for (int i = 0; i < 4; i++) if (ui::hit(ui::sndBtn(i), tx, ty)) {
            sndMsg = "재생 중…";
            ui::renderSound(*frame, nowWday(), sndVol, Board::HAS_SPK, sndMsg); presentAll();
            if (Board::HAS_SPK) sndPlay(i);
            sndMsg = "한 번 더 눌러 보세요";
            redraw = true;
            break;
          }
        }
        if (redraw) { ui::renderSound(*frame, nowWday(), sndVol, Board::HAS_SPK, sndMsg); presentAll(); }
        lastInteract = millis();
      } else if (idle > 180000UL) goStart();
      break;
    case APP_CLASS:
      clLoop(tap, tx, ty, home);
      if (idle > 600000UL) goStart();
      break;
    case APP_PICK: {
      const ui::Btn bg = ui::PK_GO, br = ui::PK_RESET, bm = ui::PK_MODE;
      if (home) openApp(APP_HOME);
      else if (tap && ui::hit(bg, tx, ty)) pickRun();
      else if (tap && ui::hit(br, tx, ty)) { pickReset(); drawPickFull(false); }
      else if (tap && ui::hit(bm, tx, ty)) { pickNoRepeat = !pickNoRepeat; pickReset(); drawPickFull(false); }
      else if (idle > 180000UL) goStart();
      break;
    }
    case APP_LINKS:
      if (home) { openApp(APP_HOME); break; }
      if (tap) {
        for (int i = 0; i < (int)cfgLinks.size() && i < 6; i++) {
          if (!ui::hit(ui::linkRect(i), tx, ty)) continue;
          linkSel = i;
          sendOpenUrl(cfgLinks[i].url);
          qrBack = APP_LINKS;
          app = APP_QR;
          ui::renderQR(*frame, nowWday(), cfgLinks[i]);
          presentAll();
          return;
        }
      }
      if (idle > 90000UL) goStart();
      break;
    case APP_QR:
      if (tap) {
        if (qrBack == APP_NEWS) { app = APP_NEWS; lastInteract = millis(); drawNews(""); }
        else if (qrBack == APP_ARTICLE) { app = APP_ARTICLE; lastInteract = millis(); drawArticle(); }
        else openApp(APP_LINKS);
      } else if (idle > 120000UL) goStart();
      break;
    case APP_NEWS: {
      const ui::Btn bp = ui::NEWS_PREV, bn = ui::NEWS_NEXT;
      int pagesN = ((int)newsItems.size() + ui::NEWS_PER_PAGE - 1) / ui::NEWS_PER_PAGE;
      if (home) { openApp(APP_HOME); break; }
      if (tap && pagesN > 1 && ui::hit(bn, tx, ty)) { newsPage = (newsPage + 1) % pagesN; drawNews(""); break; }
      if (tap && pagesN > 1 && ui::hit(bp, tx, ty)) { newsPage = (newsPage + pagesN - 1) % pagesN; drawNews(""); break; }
      if (tap) {
        for (int i = 0; i < ui::NEWS_PER_PAGE; i++) {
          int idx = newsPage * ui::NEWS_PER_PAGE + i;
          if (idx >= (int)newsItems.size() || !ui::hit(ui::newsRowRect(i), tx, ty)) continue;
          openArticle(idx);
          return;
        }
      }
      if (idle > 180000UL) goStart();
      break;
    }
    case APP_WEATHER: {
      if (home) { openApp(APP_HOME); break; }
      int pagesN = ui::wxPages(wxView());
      if (tap && pagesN > 1 && ui::hit(ui::WX_NEXT, tx, ty)) { wxPage = (wxPage + 1) % pagesN; drawWeather(""); break; }
      if (tap && pagesN > 1 && ui::hit(ui::WX_PREV, tx, ty)) { wxPage = (wxPage + pagesN - 1) % pagesN; drawWeather(""); break; }
      if (tap) { wxAt = millis() - 16UL * 60000UL; loadWeather(); break; }  // 아무 곳이나 누르면 새로 받기
      {  // 시각(시)이 바뀌면 시간대별 표를 자동으로 새로 그림, 오래되면 새로 받음
        struct tm tn;
        if (wxOk && localNow(tn) && tn.tm_hour != wxShownHour) {
          if (millis() - wxAt > 30UL * 60000UL) loadWeather();
          else drawWeather("");
        }
      }
      if (idle > 300000UL) goStart();
      break;
    }
    case APP_ARTICLE: {
      if (home) { openApp(APP_HOME); break; }
      if (tap && ui::hit(ui::artBtn(0), tx, ty)) { app = APP_NEWS; drawNews(""); }
      else if (tap && ui::hit(ui::artBtn(1), tx, ty)) { if (artPage > 0) { artPage--; drawArticle(); } }
      else if (tap && ui::hit(ui::artBtn(2), tx, ty)) { if (artPage + 1 < (int)artPages.size()) { artPage++; drawArticle(); } }
      else if (tap && ui::hit(ui::artBtn(3), tx, ty)) openNewsQR(artIdx, APP_ARTICLE);
      else if (idle > 300000UL) goStart();
      break;
    }
    case APP_CLOCK: {  // 시계는 다른 화면으로 저절로 돌아가지 않음
      if (home) { openApp(APP_HOME); break; }
      if (tap) {  // 화면을 누르면 시계 모양이 바뀜
        clockStyle = (clockStyle + 1) % ui::CKS_COUNT;
        prefs.putInt("clk", clockStyle);
        ui::renderClockStyleBase(*base, clockStyle, nowWday(), todayDays());
        clockSec = -1;
      }
      struct tm t;
      bool valid = localNow(t);
      int sec = valid ? t.tm_sec : (int)((millis() / 1000) % 60);
      if (sec != clockSec) {
        clockSec = sec;
        copyAll(frame, base);
        ui::drawClockStyle(*frame, clockStyle, nowWday(), valid, t.tm_hour, t.tm_min, t.tm_sec, dayTitle(0), todayDays());
        presentAll();
        if (valid) nightDim(t);
      }
      break;
    }
    case APP_WIFI:
      wifiLoop(tap, tx, ty, home);
      break;
    case APP_PCVIEW:
      pcTick(tap);
      break;
    case APP_QUOTE:
      if (home) openApp(APP_HOME);
      else if (tap && ui::hit(ui::QT_TODAY, tx, ty)) { qtIdx = qtOfToday(); qtToday = true; drawQuote(); }
      else if (tap) quoteNext();  // 글귀 카드나 [다른 한마디]를 누르면 다음 글귀
      else if (idle > 300000UL) goStart();
      break;
    case APP_BUDDY:  // 대기 화면: 화면을 누르면 첫 화면으로
      if (tap) {
        lastInteract = millis();
        if (cfgLock.length() && !tapFromRemote) { openApp(APP_LOCK); break; }  // 리모컨은 잠금 없이 통과
        if (hasResume) resumeNow(); else if (cfgStart == 5) goMeal(); else goStart();
        break;
      }
      buddyTick();
      break;
    case APP_LOCK: {
      if (tap) {
        for (int i = 0; i < 12; i++) {
          if (!ui::hit(ui::lockKeyRect(i), tx, ty)) continue;
          if (i == 11) { openApp(APP_BUDDY); return; }
          if (i == 9) { if (lkIn.length()) lkIn.remove(lkIn.length() - 1); }
          else if (lkIn.length() < 4) lkIn += (char)('0' + (i == 10 ? 0 : i + 1));
          lkMsg.clear();
          if (lkIn.length() == 4) {
            if (lkIn == cfgLock) { lastInteract = millis(); if (hasResume) resumeNow(); else if (cfgStart == 5) goMeal(); else goStart(); return; }
            lkIn = "";
            lkMsg = "번호가 달라요";
          }
          ui::renderLock(*frame, nowWday(), lkIn.length(), 4, lkMsg);
          presentAll();
          break;
        }
      } else if (idle > 20000UL) openApp(APP_BUDDY);
      break;
    }
    case APP_FRAME:  // 화면을 누르면 메뉴로
      if (tap) { openApp(APP_HOME); break; }
      frTick();
      break;
    case APP_SETTINGS:
      if (serverOn) server.handleClient();
      if (home) openApp(APP_HOME);
      else if (idle > 600000UL) goStart();
      break;
    default: break;
  }
}

// ---------------- 무선 리모컨 (ESP-NOW, ESP32-C3 버튼 6개) ----------------
struct RemPkt {
  uint8_t m0, m1, type, key, seq;
  uint16_t code;
} __attribute__((packed));
static const uint8_t REM_BCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static volatile uint8_t remKey = 255, remAckSeq = 0;
static volatile bool remAck = false;
static uint8_t remLastSeq = 255;
static uint32_t remLastAt = 0;
static void onRemoteRecv(const esp_now_recv_info_t*, const uint8_t* d, int len) {
  if (len != (int)sizeof(RemPkt)) return;
  RemPkt p;
  memcpy(&p, d, sizeof(p));
  if (p.m0 == 'H' && p.m1 == 'M' && p.type == 'K') { remRxAll++; remLastCode = p.code; remRxAt = millis(); }
  if (p.m0 != 'H' || p.m1 != 'M' || p.type != 'K' || cfgRemCode == 0 || p.code != (uint16_t)cfgRemCode || p.key > 5) return;
  remRxOk++;
  remAckSeq = p.seq;
  remAck = true;  // 리모컨이 채널을 찾도록 응답은 loop에서 보냄
  uint32_t now = millis();
  if (p.seq != remLastSeq || now - remLastAt > 700) { remLastSeq = p.seq; remLastAt = now; remKey = p.key; }
}
static void remoteInit() {
  esp_now_deinit();
  if (esp_now_init() != ESP_OK) return;
  esp_now_register_recv_cb(onRemoteRecv);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, REM_BCAST, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);
}
static void remTap(const ui::Btn& b) { remTapX = b.x + b.w / 2; remTapY = b.y + b.h / 2; }
// 버튼 1 메뉴 | 2 급식 | 3 이전 | 4 다음 | 5 확인·실행 | 6 대기 화면(버디)
static void handleRemoteKey(int k) {
  lastInteract = millis();
  if (app == APP_LOCK) return;
  if (app == APP_BUDDY || app == APP_QR || app == APP_PCVIEW || (app == APP_TIMER && tmDone)) { remTapX = 1; remTapY = 1; return; }
  if (app == APP_FRAME) {
    if ((k == 2 || k == 3) && !frMood && !frEmpty) frNextPhoto(false);
    else if (k == 1) goMeal();
    else openApp(APP_HOME);
    return;
  }
  if (k == 0) { openApp(APP_HOME); return; }
  if (k == 1) { goMeal(); return; }
  if (k == 5) { openApp(APP_BUDDY); return; }
  switch (app) {
    case APP_MEAL:
      if (state == ST_SHOW && !pages.empty()) {
        if (k == 2 && curPage > 0) slideTo(curPage, curPage - 1, 0);
        else if (k == 3 && curPage + 1 < (int)pages.size()) slideTo(curPage, curPage + 1, 0);
        else if (k == 4) refreshNow(true);
      } else { remTapX = 1; remTapY = 1; }
      break;
    case APP_WEATHER:
      if (k == 2) remTap(ui::WX_PREV);
      else if (k == 3) remTap(ui::WX_NEXT);
      else { remTapX = ui::W / 2; remTapY = ui::H / 2; }
      break;
    case APP_NEWS:
      if (k == 2) remTap(ui::NEWS_PREV);
      else if (k == 3) remTap(ui::NEWS_NEXT);
      else remTap(ui::newsRowRect(0));
      break;
    case APP_ARTICLE:
      if (k == 2) remTap(ui::artBtn(1));
      else if (k == 3) remTap(ui::artBtn(2));
      else remTap(ui::artBtn(0));
      break;
    case APP_TIMER:
      if (k == 2) remTap(ui::TM_MINUS);
      else if (k == 3) remTap(ui::TM_PLUS);
      else remTap(ui::TM_START);
      break;
    case APP_PICK:
      if (k == 2) remTap(ui::PK_RESET);
      else if (k == 3) remTap(ui::PK_MODE);
      else remTap(ui::PK_GO);
      break;
    case APP_SCHED: remTap(ui::SC_TOGGLE); break;
    case APP_QUOTE:
      if (k == 2) remTap(ui::QT_TODAY);
      else remTap(ui::QT_NEXT);
      break;
    case APP_CLOCK:
      if (k == 2) {
        clockStyle = (clockStyle + ui::CKS_COUNT - 1) % ui::CKS_COUNT;
        prefs.putInt("clk", clockStyle);
        ui::renderClockStyleBase(*base, clockStyle, nowWday(), todayDays());
        clockSec = -1;
      } else { remTapX = ui::W / 2; remTapY = ui::H / 2; }
      break;
    default: break;
  }
}
// 한 번 정한 Wi-Fi는 끊기면 화면 변화 없이 조용히 다시 연결함
static void onWifiEvent(arduino_event_id_t ev, arduino_event_info_t info) {
  resyncReqAt = millis() | 1;
  if (ev == ARDUINO_EVENT_WIFI_STA_START) remReinit = true;  // Wi-Fi를 껐다 켜면 무선 리모컨 수신도 다시 켜야 함
  if (ev == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) { wfLastReason = info.wifi_sta_disconnected.reason; wfDrops++; }
}
static void wifiKeeper() {
  static uint32_t downSince = 0, lastTry = 0;
  static int tries = 0;
  if (wifiSsid.length() == 0 || state == ST_CONNECTING || state == ST_BOOT || app == APP_WIFI) { downSince = 0; return; }
  if (WiFi.status() == WL_CONNECTED) {
    if (downSince) { downSince = 0; tries = 0; WiFi.setSleep(false); }
    return;
  }
  uint32_t now = millis();
  if (!downSince) { downSince = now; lastTry = now; tries = 0; return; }
  if (now - downSince < 6000 || now - lastTry < 10000) return;
  lastTry = now;
  if (tries++ % 3 == 2) {  // 가볍게 안 되면 연결을 완전히 새로 맺음
    WiFi.disconnect(false, false);
    delay(50);
    WiFi.mode(WIFI_STA);
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
  } else {
    WiFi.reconnect();
  }
}
static void remotePoll() {
  if (remReinit) { remReinit = false; remoteInit(); }
  if (remAck) {
    remAck = false;
    RemPkt a = {'H', 'M', 'A', 0, remAckSeq, (uint16_t)cfgRemCode};
    esp_now_send(REM_BCAST, (const uint8_t*)&a, sizeof(a));
  }
  uint8_t k = remKey;
  if (k != 255) { remKey = 255; handleRemoteKey(k); }
}

// ---------------- setup / loop ----------------
// ---------------- 설정 백업/복원 ----------------
// 설정(Wi-Fi, 노션 키, 시간표 등)은 NVS에 있음. 설치 중 NVS가 지워지는 일이 생겨도
// 데이터 영역(LittleFS)에 사본을 두었다가 되살리고, 설정 페이지에서 파일로도 내려받을 수 있음.
static std::string cfgDump() {
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  nvs_iterator_t it = nullptr;
  esp_err_t r = nvs_entry_find("nvs", "meal", NVS_TYPE_ANY, &it);
  while (r == ESP_OK && it) {
    nvs_entry_info_t in;
    nvs_entry_info(it, &in);
    std::string k = in.key;
    if (k != "hmok") {
      JsonObject o = arr.add<JsonObject>();
      o["k"] = k;
      bool ok = true;
      if (in.type == NVS_TYPE_STR) { o["t"] = "s"; o["v"] = std::string(prefs.getString(in.key, "").c_str()); }
      else if (in.type == NVS_TYPE_U8) { o["t"] = "b"; o["v"] = (int)prefs.getUChar(in.key, 0); }
      else if (in.type == NVS_TYPE_I32) { o["t"] = "i"; o["v"] = prefs.getInt(in.key, 0); }
      else if (in.type == NVS_TYPE_U32) { o["t"] = "u"; o["v"] = (uint32_t)prefs.getUInt(in.key, 0); }
      else if (in.type == NVS_TYPE_BLOB) {
        size_t n = prefs.getBytesLength(in.key);
        uint8_t b[64];
        if (n > 0 && n <= sizeof b && prefs.getBytes(in.key, b, n) == n) {
          std::string hx;
          char t[3];
          for (size_t i = 0; i < n; i++) { snprintf(t, sizeof t, "%02x", b[i]); hx += t; }
          o["t"] = "x";
          o["v"] = hx;
        } else ok = false;
      } else ok = false;
      if (!ok) arr.remove(arr.size() - 1);
    }
    r = nvs_entry_next(&it);
  }
  if (it) nvs_release_iterator(it);
  std::string out;
  serializeJson(doc, out);
  return out;
}
static int cfgApply(const std::string& js) {
  JsonDocument doc;
  if (deserializeJson(doc, js) || !doc.is<JsonArray>()) return -1;
  int n = 0;
  for (JsonObject o : doc.as<JsonArray>()) {
    std::string k = o["k"] | "", t = o["t"] | "";
    if (k.empty() || k.size() > 15 || t.empty()) continue;
    if (t == "s") prefs.putString(k.c_str(), (o["v"] | ""));
    else if (t == "b") prefs.putUChar(k.c_str(), (uint8_t)(o["v"] | 0));
    else if (t == "i") prefs.putInt(k.c_str(), o["v"] | 0);
    else if (t == "u") prefs.putUInt(k.c_str(), o["v"] | 0u);
    else if (t == "x") {
      std::string hx = o["v"] | "";
      uint8_t b[64];
      size_t m = 0;
      for (size_t i = 0; i + 1 < hx.size() && m < sizeof b; i += 2) b[m++] = (uint8_t)strtol(hx.substr(i, 2).c_str(), nullptr, 16);
      if (m) prefs.putBytes(k.c_str(), b, m);
    } else continue;
    n++;
  }
  return n;
}
static int cfgRestored = 0;
static void cfgRestoreIfWiped() {
  if (prefs.isKey("hmok")) return;  // 이미 한 번 시작한 적 있는 기기: 설정이 살아 있음
  if (frMount() && LittleFS.exists("/cfg.json")) {
    File f = LittleFS.open("/cfg.json", "r");
    std::string js;
    while (f.available()) js += (char)f.read();
    f.close();
    int n = cfgApply(js);
    if (n > 0) { cfgRestored = n; cfgRestoredShow = n; }
  }
  prefs.putBool("hmok", true);
}
static std::string cfgLastBackup;
static uint32_t cfgBakAt = 0;
static void cfgBackupTick() {
  if (millis() < 20000UL) return;
  if (cfgBakAt && millis() - cfgBakAt < 60000UL) return;
  cfgBakAt = millis() | 1;
  if (!frMount()) return;
  std::string d = cfgDump();
  if (d.size() < 10 || d == cfgLastBackup) return;
  File f = LittleFS.open("/cfg.json", "w");
  if (!f) return;
  f.write((const uint8_t*)d.data(), d.size());
  f.close();
  cfgLastBackup = d;
}
static void handleCfgExport() {
  if (server.arg("pin") != setPin) { server.send(403, "text/plain", ""); return; }
  server.sendHeader("Content-Disposition", "attachment; filename=hwangnam-settings.json");
  server.send(200, "application/json; charset=utf-8", cfgDump().c_str());
}
static void handleCfgImport() {
  if (server.arg("pin") != setPin) { server.send(403, "application/json", "{\"ok\":false,\"msg\":\"PIN이 달라요\"}"); return; }
  int n = cfgApply(std::string(server.arg("json").c_str()));
  if (n < 0) { server.send(200, "application/json", "{\"ok\":false,\"msg\":\"백업 파일 형식이 맞지 않아요\"}"); return; }
  server.send(200, "application/json", "{\"ok\":true,\"msg\":\"불러왔어요. 기기가 다시 시작됩니다\"}");
  delay(600);
  ESP.restart();
}

void setup() {
  Serial.begin(115200);
  prefs.begin("meal", false);
  cfgRestoreIfWiped();
  cfgPclkInv = prefs.getBool("pclkinv", false);
  cfgPclkMHz = prefs.getInt("pclk", 8);
  if (cfgPclkMHz < 6 || cfgPclkMHz > 20) cfgPclkMHz = 8;
  bool panelOk = board.begin(cfgPclkInv, (uint32_t)cfgPclkMHz * 1000000UL);

  frame = newSprite();
  base = newSprite();
  if (!panelOk || !frame || !base) {
    while (true) {
      Serial.println(panelOk ? "PSRAM error" : "LCD init error");
      delay(2000);
    }
  }
  ui::detectByteOrder(*frame);

  improvUart.fwVersion = FW_VERSION;
  improvUart.deviceName = board.name();
  improvUart.onWifi = onImprovWifi;
  improvUart.isConnected = []() { return WiFi.status() == WL_CONNECTED; };
  improvUart.begin(&Serial);

  statusWday = 1;
  showStatus(ui::ICON_BOWL, "황남초 급식", "오늘은 뭐 먹지?");
  board.setBrightness(255);

  configTzTime("KST-9", "pool.ntp.org", "time.google.com", "kr.pool.ntp.org");
  loadConfig();
  pickReset();
  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/photos", HTTP_GET, handlePhotos);
  server.on("/plist", HTTP_GET, handlePhotoList);
  server.on("/rinfo", HTTP_GET, handleRemoteInfo);
  server.on("/pimg", HTTP_GET, handlePhotoImg);
  server.on("/pdel", HTTP_POST, handlePhotoDel);
  server.on("/pdelall", HTTP_POST, handlePhotoDelAll);
  server.on("/pup", HTTP_POST, handlePhotoUploadDone, handlePhotoUpload);
  server.on("/fsave", HTTP_POST, handleFrameSave);
  server.on("/appsave", HTTP_POST, handleAppSave);
  server.on("/cfgexport", HTTP_GET, handleCfgExport);
  server.on("/cfgimport", HTTP_POST, handleCfgImport);
  server.on("/appget", HTTP_GET, handleAppGet);
  wifiSsid = prefs.getString("ssid", FALLBACK_SSID);
  wifiPass = prefs.getString("pass", FALLBACK_PASS);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.onEvent(onWifiEvent);
  esp_wifi_set_inactive_time(WIFI_IF_STA, 60);  // 신호 확인이 잠깐 늦어도 쉽게 끊지 않음
  WiFi.setSleep(false);  // 절전 모드를 꺼서 연결이 끊기는 일을 줄임
  remoteInit();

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
  remotePoll();
  wifiKeeper();
  cfgBackupTick();
  static uint32_t lastResync = 0;
  // 화면 신호 재시작은 순간적으로 화면이 깜빡이므로 자주 하지 않음:
  // 네트워크 작업(Wi-Fi 변화, 노션 받기)이 끝난 뒤 한 번, 그 밖에는 가끔만 바로잡음
#ifdef BOARD_SQUARE4
  // 라디오 재생 중에는 화면 신호를 다시 맞추는 작업이 소리를 끊을 수 있어 건너뜀
  const bool radioBusy = radioTask && radioState >= 1;
#else
  const bool radioBusy = false;
#endif
  if (!radioBusy && ((resyncReqAt && millis() - resyncReqAt > 1500) || millis() - lastResync > 30000UL)) {
    resyncReqAt = 0;
    lastResync = millis();
    board.resync();
  }
  // 타이머가 다른 화면에서 끝나면 타이머 화면으로 돌아와 알림
  if (tmRunning && timerRemain() == 0 && app != APP_TIMER) openApp(APP_TIMER);
  if (app != APP_MEAL) {
    appLoop();
    delay(1);
    return;
  }
  switch (state) {
    case ST_BOOT:
      break;
    case ST_NEED_WIFI: {  // Wi-Fi 없이도 메뉴(타이머·뽑기)는 쓸 수 있음
      int tx, ty;
      if (waitTap(tx, ty)) openApp(APP_HOME);
      break;
    }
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
    case ST_ERROR: {
      int tx, ty;
      if (waitTap(tx, ty)) { openApp(APP_HOME); break; }
      if (millis() - stateSince > 30000) {
        if (WiFi.status() == WL_CONNECTED) setState(ST_LOADING);
        else startConnect();
      }
      break;
    }
    case ST_SHOW:
      handleTouch();
      updateClock();
      if (curPage != homePage && millis() - lastInteract > IDLE_HOME_MS) {
        int step = homePage > curPage ? 1 : -1;
        while (curPage != homePage) slideTo(curPage, curPage + step, 0);
        lastInteract = millis();
      }
      {
        static bool bootStartDone = false;  // 켠 직후 한 번만 첫 화면으로
        if (!bootStartDone) { bootStartDone = true; if (cfgStart != 0) { goStart(); break; } }
      }
      if (frameAutoDue()) { openApp(APP_FRAME); break; }
      if (buddyDue()) { openApp(APP_BUDDY); break; }
      if (todayDays() != builtDay && todayDays() != 0) refreshNow(false);
      else if (millis() - lastFetch > REFRESH_MS) refreshNow(false);
      break;
  }
  delay(5);
}

// 큰 시계 글자(VLW)는 글자 하나를 그릴 때 스택을 수십 KB 쓰므로 기본 8KB로는 부족해 재부팅됨
#ifdef BOARD_SQUARE4
SET_LOOP_TASK_STACK_SIZE(32 * 1024);
#else
SET_LOOP_TASK_STACK_SIZE(56 * 1024);
#endif
