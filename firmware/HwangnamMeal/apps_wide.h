// 메뉴와 앱 화면 그리기 (타이머 · 일정 · 발표 뽑기 · 바로가기 · 설정) — 보드/PC 미리보기 공용
#pragma once
#include "ui.h"

namespace ui {

struct Btn { int x, y, w, h; };
inline bool hit(const Btn& b, int x, int y) { return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h; }

struct Link { std::string name, url; };
struct Event { std::string start, end, title, pri, id, tag, notes, day; bool allDay = false, hasCheck = false, done = false; };

// ============================================================ 공통 부품
inline void button(Spr& s, const Btn& b, const std::string& label, const uint8_t* font, uint32_t fill, int alpha,
                   uint32_t tc, float scale = 1.f) {
  int r = b.h / 2 < 18 ? b.h / 2 : 18;
  if (alpha >= 255) s.fillSmoothRoundRect(b.x, b.y, b.w, b.h, r, fill);
  else { blendRoundRect(s, b.x, b.y, b.w, b.h, r, fill, alpha, alpha * 2 / 3); strokeRoundRect(s, b.x, b.y, b.w, b.h, r, WHITE, 90, 30); }
  text(s, font, label, b.x + b.w / 2, b.y + b.h / 2 + 1, tc, TD::middle_center, scale);
}

static constexpr Btn HOME_BTN = {0, 0, 84, 84};
inline void homeButton(Spr& s) {
  const int cx = 38, cy = 38;
  blendRoundRect(s, cx - 22, cy - 22, 44, 44, 22, WHITE, 46, 30);
  strokeRoundRect(s, cx - 22, cy - 22, 44, 44, 22, WHITE, 100, 40);
  s.fillTriangle(cx, cy - 12, cx - 12, cy - 1, cx + 12, cy - 1, WHITE);
  s.fillRect(cx - 8, cy - 1, 17, 11, WHITE);
}
inline void appHeader(Spr& s, const Theme& th, const std::string& title, const std::string& right) {
  homeButton(s);
  text(s, FONT_HEAD, title, 74, 40, WHITE, TD::middle_left);
  if (!right.empty()) text(s, FONT_SMALL, right, W - 22, 40, th.accent2, TD::middle_right);
}

// 사용자가 넣은 글자(이름 등)를 크게 — 작은 글자를 부드럽게 확대
inline void bigText(Spr& dst, const uint8_t* f, const std::string& t, int cx, int cy, float scale, uint32_t color, int maxW) {
  int w = textW(dst, f, t);
  if (w <= 0) return;
  int fh = dst.fontHeight();
  Spr tmp;
  tmp.setColorDepth(16);
  tmp.setPsram(true);
  int tw = w + 24, hh = fh + 8;
  if (!tmp.createSprite(tw, hh)) return;
  tmp.fillScreen((uint32_t)0x000000u);
  tmp.loadFont(f);
  tmp.setTextDatum(TD::middle_center);
  tmp.setTextColor((uint32_t)0xFFFFFFu);
  tmp.drawString(t.c_str(), tw / 2, hh / 2);
  if (w * scale > maxW) scale = (float)maxW / (float)w;
  int dw = (int)(tw * scale), dh = (int)(hh * scale);
  int x0 = cx - dw / 2, y0 = cy - dh / 2;
  uint16_t* sp = (uint16_t*)tmp.getBuffer();
  uint16_t* dp = px(dst);
  RGB c = rgb(color);
  auto lum = [&](int x, int y) -> int {
    if (x < 0 || y < 0 || x >= tw || y >= hh) return 0;
    int r, g, b;
    unpack(sp[y * tw + x], r, g, b);
    return g;
  };
  for (int dy = 0; dy < dh; dy++) {
    int yy = y0 + dy;
    if (yy < 0 || yy >= H) continue;
    float fy = (dy + 0.5f) / scale - 0.5f;
    int iy = (int)floorf(fy);
    float ty = fy - iy;
    for (int dx = 0; dx < dw; dx++) {
      int xx = x0 + dx;
      if (xx < 0 || xx >= W) continue;
      float fx = (dx + 0.5f) / scale - 0.5f;
      int ix = (int)floorf(fx);
      float tx = fx - ix;
      float a = lum(ix, iy) * (1 - tx) * (1 - ty) + lum(ix + 1, iy) * tx * (1 - ty) + lum(ix, iy + 1) * (1 - tx) * ty +
                lum(ix + 1, iy + 1) * tx * ty;
      if (a < 2) continue;
      blendPx(dp[yy * W + xx], c.r, c.g, c.b, (int)a);
    }
  }
  tmp.deleteSprite();
}

// ============================================================ 메뉴 아이콘
enum TileKind { TILE_MEAL, TILE_SCHED, TILE_TIMER, TILE_PICK, TILE_LINKS, TILE_SETTINGS };
inline uint32_t tileColor(TileKind k) {
  switch (k) {
    case TILE_MEAL: return 0xFF8A5B;
    case TILE_SCHED: return 0x4FA3F7;
    case TILE_TIMER: return 0xF2B84B;
    case TILE_PICK: return 0xA55EEA;
    case TILE_LINKS: return 0x1DD1A1;
    default: return 0x8C8FF7;
  }
}
inline void tileIcon(Spr& s, TileKind kind, int cx, int cy, int r) {
  if (kind == TILE_MEAL) { foodIcon(s, CAT_SOUP, cx, cy, r); return; }
  uint32_t bg = tileColor(kind);
  glow(s, cx, cy, r * 1.9f, bg, 70);
  s.fillSmoothCircle(cx, cy, r, bg);
  s.fillSmoothCircle(cx - r / 4, cy - r / 4, r * 5 / 8, mix(bg, WHITE, 0.18f));
  s.fillSmoothCircle(cx, cy, r - 2, bg);
  const uint32_t w = WHITE;
  float k = r / 15.f;
  auto X = [&](float v) { return (int)(cx + v * k); };
  auto Y = [&](float v) { return (int)(cy + v * k); };
  auto Z = [&](float v) { int z = (int)(v * k); return z < 1 ? 1 : z; };
  auto L = [&](float x0, float y0, float x1, float y1, float th, uint32_t c) {
    s.drawWideLine(X(x0), Y(y0), X(x1), Y(y1), th * k, c);
  };
  switch (kind) {
    case TILE_SCHED:
      s.fillSmoothRoundRect(X(-9), Y(-7), Z(18), Z(16), Z(3), w);
      s.fillRect(X(-9), Y(-3), Z(18), Z(1.4f), bg);
      L(-5, -10, -5, -6, 1.1f, w);
      L(5, -10, 5, -6, 1.1f, w);
      for (int row = 0; row < 2; row++)
        for (int col = 0; col < 3; col++) s.fillRect(X(-6.5f + col * 5), Y(0.5f + row * 4), Z(3), Z(2.4f), bg);
      break;
    case TILE_TIMER:
      s.fillSmoothCircle(X(0), Y(2), Z(9), w);
      s.fillSmoothCircle(X(0), Y(2), Z(6.6f), bg);
      L(0, 2, 0, -2.5f, 0.9f, w);
      L(0, 2, 3.5f, 4, 0.9f, w);
      L(0, -8, 0, -11, 1.0f, w);
      L(-3, -11.5f, 3, -11.5f, 1.0f, w);
      L(6.5f, -6.5f, 8.5f, -8.5f, 1.0f, w);
      break;
    case TILE_PICK:
      s.fillSmoothRoundRect(X(-9), Y(-9), Z(18), Z(18), Z(4), w);
      for (int i = 0; i < 5; i++) {
        static const float PX[5] = {-4.5f, 4.5f, 0, -4.5f, 4.5f}, PY[5] = {-4.5f, -4.5f, 0, 4.5f, 4.5f};
        s.fillSmoothCircle(X(PX[i]), Y(PY[i]), Z(1.7f), bg);
      }
      break;
    case TILE_LINKS: {
      static const float QX[3] = {-9, 2, -9}, QY[3] = {-9, -9, 2};
      for (int i = 0; i < 3; i++) {
        s.fillRect(X(QX[i]), Y(QY[i]), Z(7), Z(7), w);
        s.fillRect(X(QX[i] + 1.6f), Y(QY[i] + 1.6f), Z(3.8f), Z(3.8f), bg);
        s.fillRect(X(QX[i] + 2.7f), Y(QY[i] + 2.7f), Z(1.6f), Z(1.6f), w);
      }
      s.fillRect(X(2), Y(2), Z(3), Z(3), w);
      s.fillRect(X(6), Y(6), Z(3), Z(3), w);
      s.fillRect(X(6), Y(2), Z(1.5f), Z(1.5f), w);
      s.fillRect(X(2), Y(6.5f), Z(1.5f), Z(1.5f), w);
      break;
    }
    default:
      for (int i = 0; i < 8; i++) {
        float a = i * 0.7853982f;
        L(cosf(a) * 5, sinf(a) * 5, cosf(a) * 10.5f, sinf(a) * 10.5f, 1.5f, w);
      }
      s.fillSmoothCircle(X(0), Y(0), Z(7.5f), w);
      s.fillSmoothCircle(X(0), Y(0), Z(3.2f), bg);
      break;
  }
}

// ============================================================ 메뉴(홈)
static constexpr int TILE_W = 244, TILE_H = 168, TILE_GAP = 14, TILE_X = 20, TILE_Y = 112;
inline Btn tileRect(int i) {
  return {TILE_X + (i % 3) * (TILE_W + TILE_GAP), TILE_Y + (i / 3) * (TILE_H + TILE_GAP), TILE_W, TILE_H};
}
inline void renderHome(Spr& s, int wday, const std::string& date, int hh, int mm) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 4242u + (uint32_t)wday);
  text(s, FONT_SMALL, "황남초등학교", 24, 30, th.accent2, TD::middle_left);
  text(s, FONT_TITLE, date.empty() ? std::string("메뉴") : date, 22, 76, WHITE, TD::middle_left, 0.9f);
  if (hh >= 0) {
    char b[16];
    snprintf(b, sizeof b, "%02d:%02d", hh % 100, mm % 100);
    text(s, FONT_TITLE, b, W - 22, 76, th.accent2, TD::middle_right, 0.9f);
  }
  static const char* NAMES[6] = {"급식", "오늘 일정", "타이머", "발표 뽑기", "바로가기", "설정"};
  static const TileKind KINDS[6] = {TILE_MEAL, TILE_SCHED, TILE_TIMER, TILE_PICK, TILE_LINKS, TILE_SETTINGS};
  for (int i = 0; i < 6; i++) {
    Btn b = tileRect(i);
    softShadow(s, b.x, b.y + 8, b.w, b.h, 22, 18, 70);
    blendRoundRect(s, b.x, b.y, b.w, b.h, 22, WHITE, 42, 18);
    strokeRoundRect(s, b.x, b.y, b.w, b.h, 22, WHITE, 110, 30);
    tileIcon(s, KINDS[i], b.x + b.w / 2, b.y + 66, 34);
    text(s, FONT_LABEL, NAMES[i], b.x + b.w / 2, b.y + 134, WHITE, TD::middle_center);
  }
}

// ============================================================ 타이머
static constexpr int TM_CX = 250, TM_CY = 258, TM_R = 160, TM_T = 16;
static constexpr Btn TM_AREA = {70, 78, 360, 360};
static constexpr Btn TM_PRESET[4] = {{470, 84, 148, 62}, {632, 84, 148, 62}, {470, 158, 148, 62}, {632, 158, 148, 62}};
static constexpr int TM_PRESET_MIN[4] = {1, 3, 5, 10};
static constexpr Btn TM_START = {470, 240, 310, 92}, TM_MINUS = {470, 352, 96, 64}, TM_PLUS = {577, 352, 96, 64}, TM_RESET = {684, 352, 96, 64};

inline void renderTimer(Spr& s, int wday, bool running, bool done, int presetMin) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 777u);
  appHeader(s, th, "타이머", "");
  glow(s, TM_CX, TM_CY, 210, th.accent, 40);
  static const char* PL[4] = {"1분", "3분", "5분", "10분"};
  for (int i = 0; i < 4; i++) {
    bool sel = (TM_PRESET_MIN[i] == presetMin);
    if (sel) button(s, TM_PRESET[i], PL[i], FONT_LABEL, th.accent2, 255, th.bottom);
    else button(s, TM_PRESET[i], PL[i], FONT_LABEL, WHITE, 40, WHITE);
  }
  button(s, TM_MINUS, "-1분", FONT_LABEL, WHITE, 40, WHITE);
  button(s, TM_PLUS, "+1분", FONT_LABEL, WHITE, 40, WHITE);
  button(s, TM_RESET, "초기화", FONT_LABEL, WHITE, 40, WHITE);
  button(s, TM_START, done ? "확인" : (running ? "일시정지" : "시작"), FONT_HEAD, th.accent, 255, th.bottom);
}
// 남은 시간 고리와 숫자 (TM_AREA 안에만 그림)
inline void drawTimerDynamic(Spr& s, int wday, uint32_t remainMs, uint32_t totalMs, bool running, bool done, bool blink) {
  const Theme& th = themeFor(wday);
  arcAA(s, TM_CX, TM_CY, TM_R, TM_T, 0, 1, WHITE, WHITE, 38, 38, false);
  if (done) {
    uint32_t c = blink ? 0xFF6B6Bu : WHITE;
    arcAA(s, TM_CX, TM_CY, TM_R, TM_T, 0, 1, c, c, 255, 255, false);
  } else if (totalMs > 0 && remainMs > 0) {
    float sw = (float)remainMs / (float)totalMs;
    arcAA(s, TM_CX, TM_CY, TM_R, TM_T, 0, sw > 1 ? 1 : sw, th.accent2, th.accent, 255, 255, true);
  }
  uint32_t sec = (remainMs + 999) / 1000;
  char b[12];
  snprintf(b, sizeof b, "%02u:%02u", (unsigned)(sec / 60), (unsigned)(sec % 60));
  int w = textW(s, FONT_CLOCK, b);
  float sc = w > 280 ? 280.f / w : 1.f;
  text(s, FONT_CLOCK, b, TM_CX, TM_CY - 2, (done && blink) ? 0xFF8A8Au : WHITE, TD::middle_center, sc);
  const char* st = done ? "시간 끝!" : (running ? "진행 중" : (remainMs < totalMs ? "일시정지" : "준비"));
  text(s, FONT_LABEL, st, TM_CX, TM_CY + 72, done ? WHITE : mix(WHITE, th.bottom, 0.3f), TD::middle_center);
}

// ============================================================ 오늘 일정
static constexpr Btn SC_TOGGLE = {310, 424, 180, 46};
// 일정 목록(오늘·내일·하루) 행의 터치 영역: n=전체 개수, i=번째
inline Btn scEvRect(int n, int i) {
  const int rowH = 46, maxRows = 7, cy = 78, ch = 334;
  int rows = n > maxRows ? maxRows : n;
  return {16, cy + (ch - rowH * rows) / 2 + i * rowH, W - 32, rowH};
}
inline void checkBox(Spr& s, int x, int cy, bool on) {
  s.drawRoundRect(x, cy - 10, 20, 20, 5, (uint32_t)0xFFFFFFu);
  if (on) {
    s.drawLine(x + 4, cy, x + 8, cy + 5, (uint32_t)0x7CF2C8u);
    s.drawLine(x + 4, cy + 1, x + 8, cy + 6, (uint32_t)0x7CF2C8u);
    s.drawLine(x + 8, cy + 5, x + 16, cy - 5, (uint32_t)0x7CF2C8u);
    s.drawLine(x + 8, cy + 6, x + 16, cy - 4, (uint32_t)0x7CF2C8u);
  }
}
inline void renderSchedule(Spr& s, int wday, bool tomorrow, const std::string& date, const std::vector<Event>& ev,
                           const std::string& message, int nowMin, const char* btn = nullptr, const char* title = nullptr) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 1357u);
  appHeader(s, th, title ? title : (tomorrow ? "내일 일정" : "오늘 일정"), date);
  const int cx = 16, cy = 78, cw = W - 32, ch = 334;
  glassCard(s, cx, cy, cw, ch, 24);
  if (!message.empty()) {
    int lines = 1;
    for (char c : message) if (c == '\n') lines++;
    multiline(s, FONT_LABEL, message, W / 2, cy + ch / 2 - (lines - 1) * 15, 30, WHITE);
  } else if (ev.empty()) {
    text(s, FONT_MENU, "일정이 없어요", W / 2, cy + ch / 2, WHITE, TD::middle_center);
  } else {
    const int maxRows = 7, rowH = 46;
    int n = (int)ev.size();
    int show = n > maxRows ? maxRows - 1 : n;
    int top = cy + (ch - rowH * (n > maxRows ? maxRows : n)) / 2;
    for (int i = 0; i < show; i++) {
      const Event& e = ev[i];
      int y = top + i * rowH, my = y + rowH / 2;
      if (i > 0) blendRoundRect(s, cx + 20, y, cw - 40, 1, 0, WHITE, 26, 26);
      int sm = -1, em = -1;
      if (!e.allDay && e.start.size() >= 5) sm = atoi(e.start.c_str()) * 60 + atoi(e.start.c_str() + 3);
      if (!e.allDay && e.end.size() >= 5) em = atoi(e.end.c_str()) * 60 + atoi(e.end.c_str() + 3);
      bool active = !tomorrow && nowMin >= 0 && sm >= 0 && nowMin >= sm && (em < 0 || nowMin < em);
      bool past = !tomorrow && nowMin >= 0 && em >= 0 && nowMin >= em;
      if (active) {
        blendRoundRect(s, cx + 8, y + 3, cw - 16, rowH - 6, 12, th.accent, 60, 40);
        s.fillSmoothRoundRect(cx + 14, y + 10, 5, rowH - 20, 2, th.accent2);
      }
      uint32_t tcol = past ? mix(WHITE, th.bottom, 0.5f) : WHITE;
      uint32_t hcol = past ? mix(th.accent2, th.bottom, 0.5f) : th.accent2;
      text(s, FONT_LABEL, e.allDay ? std::string("종일") : e.start, cx + 28, my + 1, hcol, TD::middle_left);
      std::string t = e.title;
      int tx0 = cx + 104, tw = cw - 132;
      if (e.hasCheck) {
        checkBox(s, tx0, my, e.done);
        tx0 += 28; tw -= 28;
        if (e.done) tcol = mix(WHITE, th.bottom, 0.5f);
      }
      if (!e.pri.empty()) { tw -= 64; text(s, FONT_SMALL, e.pri, cx + cw - 20, my + 1, th.accent2, TD::middle_right); }
      float sc = fitText(s, FONT_MENU, t, tw, 0.8f);
      text(s, FONT_MENU, t, tx0, my + 1, tcol, TD::middle_left, sc);
    }
    if (n > show) {
      char b[48];
      snprintf(b, sizeof b, "외 %d개 일정이 더 있어요", n - show);
      text(s, FONT_SMALL, b, W / 2, top + show * rowH + rowH / 2, mix(WHITE, th.bottom, 0.3f), TD::middle_center);
    }
  }
  button(s, SC_TOGGLE, btn ? btn : (tomorrow ? "오늘 보기" : "내일 보기"), FONT_LABEL, WHITE, 40, WHITE);
}


// ---- 주간 일정(7일) / 할 일 목록 ----
struct TodoItem { std::string title, due, id, pri, tag, notes, dueLong; bool canDone = false; };
static constexpr int SC_ROWS = 7, SC_ROW_H = 46, SC_TOP = 78 + (334 - 7 * 46) / 2;
inline Btn scRowRect(int i) { return {16, SC_TOP + i * SC_ROW_H, W - 32, SC_ROW_H}; }
// days: 7개 날짜(오늘부터). label[i] 예) "오늘", "내일", "수 12/9"
inline void renderWeek(Spr& s, int wday, const std::string* label, const std::vector<Event>* ev, const std::string& message,
                       const char* btn) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 1357u);
  appHeader(s, th, "주간 일정", "");
  const int cx = 16, cy = 78, cw = W - 32, ch = 334;
  glassCard(s, cx, cy, cw, ch, 24);
  if (!message.empty()) {
    int lines = 1;
    for (char c : message) if (c == '\n') lines++;
    multiline(s, FONT_LABEL, message, W / 2, cy + ch / 2 - (lines - 1) * 15, 30, WHITE);
  } else {
    for (int i = 0; i < SC_ROWS; i++) {
      Btn r = scRowRect(i);
      int my = r.y + r.h / 2;
      if (i > 0) blendRoundRect(s, cx + 20, r.y, cw - 40, 1, 0, WHITE, 26, 26);
      text(s, FONT_LABEL, label[i], cx + 24, my + 1, i == 0 ? th.accent2 : mix(WHITE, th.bottom, 0.15f), TD::middle_left);
      std::string t;
      const std::vector<Event>& e = ev[i];
      if (e.empty()) {
        text(s, FONT_SMALL, "일정 없음", cx + 128, my + 1, mix(WHITE, th.bottom, 0.55f), TD::middle_left);
        continue;
      }
      t = (e[0].allDay ? std::string() : e[0].start + " ") + e[0].title;
      if (e.size() > 1) t += "  +" + std::to_string(e.size() - 1);
      int tx0 = cx + 128, tw = cw - 128 - 24;
      uint32_t tc = WHITE;
      if (e[0].hasCheck) { checkBox(s, tx0, my, e[0].done); tx0 += 28; tw -= 28; if (e[0].done) tc = mix(WHITE, th.bottom, 0.5f); }
      if (!e[0].pri.empty()) { tw -= 64; text(s, FONT_SMALL, e[0].pri, cx + cw - 20, my + 1, th.accent2, TD::middle_right); }
      float sc = fitText(s, FONT_BODY, t, tw, 0.8f);
      text(s, FONT_BODY, t, tx0, my + 1, tc, TD::middle_left, sc);
    }
  }
  button(s, SC_TOGGLE, btn, FONT_LABEL, WHITE, 40, WHITE);
}
inline void renderTodo(Spr& s, int wday, const std::vector<TodoItem>& it, const std::string& message, const char* btn) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 1357u);
  appHeader(s, th, "할 일", it.empty() ? "" : std::to_string(it.size()) + "개 남음");
  const int cx = 16, cy = 78, cw = W - 32, ch = 334;
  glassCard(s, cx, cy, cw, ch, 24);
  if (!message.empty()) {
    int lines = 1;
    for (char c : message) if (c == '\n') lines++;
    multiline(s, FONT_LABEL, message, W / 2, cy + ch / 2 - (lines - 1) * 15, 30, WHITE);
  } else if (it.empty()) {
    text(s, FONT_MENU, "할 일을 모두 끝냈어요!", W / 2, cy + ch / 2, WHITE, TD::middle_center);
  } else {
    int n = (int)it.size() > SC_ROWS ? SC_ROWS : (int)it.size();
    for (int i = 0; i < n; i++) {
      Btn r = scRowRect(i);
      int my = r.y + r.h / 2;
      if (i > 0) blendRoundRect(s, cx + 20, r.y, cw - 40, 1, 0, WHITE, 26, 26);
      s.drawRoundRect(cx + 24, my - 11, 22, 22, 6, (uint32_t)0xFFFFFFu);
      std::string t = it[i].title;
      int avail = cw - 70 - 24 - ((it[i].due.empty() && it[i].pri.empty()) ? 0 : (it[i].pri.empty() ? 84 : 130));
      float sc = fitText(s, FONT_BODY, t, avail, 0.8f);
      text(s, FONT_BODY, t, cx + 62, my + 1, WHITE, TD::middle_left, sc);
      std::string rt = it[i].pri;
      if (!it[i].due.empty()) rt += (rt.empty() ? "" : " · ") + it[i].due;
      if (!rt.empty()) text(s, FONT_SMALL, rt, cx + cw - 20, my + 1, th.accent2, TD::middle_right);
    }
  }
  button(s, SC_TOGGLE, btn, FONT_LABEL, WHITE, 40, WHITE);
}

// ============================================================ 발표 뽑기
static constexpr Btn PK_CARD = {16, 78, 480, 386}, PK_INNER = {26, 88, 460, 366};
static constexpr Btn PK_GO = {512, 78, 272, 222}, PK_RESET = {512, 314, 272, 68}, PK_MODE = {512, 396, 272, 68};

inline void renderPicker(Spr& s, int wday, int remain, int total, bool noRepeat) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 2468u);
  char b[40];
  if (noRepeat) snprintf(b, sizeof b, "남은 인원 %d / %d", remain, total);
  else snprintf(b, sizeof b, "전체 %d명", total);
  appHeader(s, th, "발표 뽑기", b);
  glassCard(s, PK_CARD.x, PK_CARD.y, PK_CARD.w, PK_CARD.h, 24);
  button(s, PK_GO, "뽑기!", FONT_TITLE, th.accent, 255, th.bottom);
  button(s, PK_RESET, "다시 섞기", FONT_LABEL, WHITE, 40, WHITE);
  if (noRepeat) button(s, PK_MODE, "중복 없이", FONT_LABEL, th.accent2, 70, WHITE);
  else button(s, PK_MODE, "중복 허용", FONT_LABEL, WHITE, 40, WHITE);
}
// 결과 (PK_INNER 안에만 그림). number<=0 이면 안내 문구
inline void drawPickResult(Spr& s, int wday, int number, const std::string& name, bool final, bool allDone) {
  const Theme& th = themeFor(wday);
  const int cx = PK_INNER.x + PK_INNER.w / 2, cy = PK_INNER.y + PK_INNER.h / 2;
  if (number <= 0) {
    if (allDone) multiline(s, FONT_MENU, "모두 발표했어요!\n다시 섞기를 눌러 주세요", cx, cy - 18, 38, WHITE);
    else text(s, FONT_TITLE, "누가 발표할까요?", cx, cy, WHITE, TD::middle_center);
    return;
  }
  if (final) glow(s, cx, cy, 150, th.accent, 90);
  uint32_t col = final ? WHITE : mix(WHITE, th.bottom, 0.35f);
  char b[12];
  snprintf(b, sizeof b, "%d", number);
  if (!name.empty()) {
    std::string lab = std::string(b) + "번";
    text(s, FONT_TITLE, lab, cx, PK_INNER.y + 70, final ? th.accent2 : col, TD::middle_center);
    bigText(s, FONT_MENU, name, cx, cy + 24, 2.8f, col, PK_INNER.w - 30);
  } else {
    int nw = textW(s, FONT_CLOCK, b), bw = textW(s, FONT_TITLE, "번");
    int x = cx - (nw + 10 + bw) / 2;
    text(s, FONT_CLOCK, b, x, cy + 2, col, TD::middle_left);
    text(s, FONT_TITLE, "번", x + nw + 10, cy + 26, final ? th.accent2 : col, TD::middle_left);
  }
}

// ============================================================ 바로가기 (QR)
inline Btn linkRect(int i) { return {20 + (i % 3) * 258, 84 + (i / 3) * 164, 244, 150}; }
inline std::string domainOf(const std::string& url) {
  size_t a = url.find("://");
  a = (a == std::string::npos) ? 0 : a + 3;
  size_t b = url.find('/', a);
  std::string d = url.substr(a, b == std::string::npos ? std::string::npos : b - a);
  if (d.compare(0, 4, "www.") == 0) d = d.substr(4);
  return d;
}
inline void renderLinks(Spr& s, int wday, const std::vector<Link>& links) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 9753u);
  appHeader(s, th, "바로가기", "");
  if (links.empty()) {
    glassCard(s, 16, 78, W - 32, 334, 24);
    multiline(s, FONT_LABEL, "등록된 바로가기가 없어요\n설정 메뉴에서 추가해 주세요", W / 2, 230, 30, WHITE);
  }
  for (int i = 0; i < (int)links.size() && i < 6; i++) {
    Btn b = linkRect(i);
    blendRoundRect(s, b.x, b.y, b.w, b.h, 20, WHITE, 42, 18);
    strokeRoundRect(s, b.x, b.y, b.w, b.h, 20, WHITE, 110, 30);
    std::string nm = links[i].name;
    float sc = fitText(s, FONT_MENU, nm, b.w - 32, 0.72f);
    text(s, FONT_MENU, nm, b.x + b.w / 2, b.y + 60, WHITE, TD::middle_center, sc);
    std::string d = domainOf(links[i].url);
    float ds = fitText(s, FONT_SMALL, d, b.w - 28, 0.8f);
    text(s, FONT_SMALL, d, b.x + b.w / 2, b.y + 104, th.accent2, TD::middle_center, ds);
  }
  text(s, FONT_SMALL, "누르면 USB로 연결된 PC에서 열리고 QR 코드도 나와요", W / 2, 446, mix(WHITE, th.bottom, 0.3f), TD::middle_center);
}
inline void qrBox(Spr& s, const std::string& url, int x, int y, int size) {
  softShadow(s, x, y + 8, size, size, 18, 22, 90);
  s.fillSmoothRoundRect(x, y, size, size, 18, WHITE);
  s.qrcode(url.c_str(), x + 14, y + 14, size - 28, 3);
}
inline void renderQR(Spr& s, int wday, const Link& l) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 8642u);
  qrBox(s, l.url, 56, 70, 340);
  const int cx = 600;
  std::string nm = l.name;
  float sc = fitText(s, FONT_MENU, nm, 350, 0.72f);
  text(s, FONT_MENU, nm, cx, 170, WHITE, TD::middle_center, sc);
  std::string u = l.url;
  float us = fitText(s, FONT_SMALL, u, 350, 0.8f);
  text(s, FONT_SMALL, u, cx, 210, th.accent2, TD::middle_center, us);
  multiline(s, FONT_LABEL, "PC에 열기 신호를 보냈어요\n휴대폰은 QR을 찍어 주세요", cx, 276, 32, WHITE);
  text(s, FONT_SMALL, "화면을 누르면 돌아가요", cx, 380, mix(WHITE, th.bottom, 0.45f), TD::middle_center);
}

// ============================================================ 설정
inline void renderSettings(Spr& s, int wday, bool online, const std::string& ssid, const std::string& addr,
                           const std::string& pin, const std::string& version) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 1122u);
  appHeader(s, th, "설정", std::string("펌웨어 v") + version);
  if (!online) {
    glassCard(s, 16, 78, W - 32, 334, 24);
    multiline(s, FONT_LABEL, "Wi-Fi에 연결되어 있지 않아요\n설치 사이트에서 Wi-Fi를 먼저 연결해 주세요", W / 2, 230, 30, WHITE);
    return;
  }
  qrBox(s, addr, 32, 92, 224);
  const int x = 296;
  text(s, FONT_SMALL, "설정 페이지 주소", x, 100, th.accent2, TD::middle_left);
  std::string a = addr;
  float as = fitText(s, FONT_LABEL, a, 460, 0.7f);
  text(s, FONT_LABEL, a, x, 128, WHITE, TD::middle_left, as);
  text(s, FONT_SMALL, "비밀번호", x, 172, th.accent2, TD::middle_left);
  text(s, FONT_TITLE, pin, x, 208, WHITE, TD::middle_left);
  text(s, FONT_SMALL, "연결된 Wi-Fi", x, 250, th.accent2, TD::middle_left);
  std::string w = ssid;
  float ws = fitText(s, FONT_BODY, w, 460, 0.75f);
  text(s, FONT_BODY, w, x, 276, WHITE, TD::middle_left, ws);
  glassCard(s, 16, 336, W - 32, 128, 22);
  multiline(s, FONT_SMALL,
            "같은 Wi-Fi에 연결한 휴대폰이나 PC로 QR을 찍거나\n주소를 입력하고, 화면의 비밀번호를 넣어 주세요\n달력 주소 · 학생 명단 · 바로가기를 넣을 수 있어요\n이 화면이 켜져 있는 동안에만 접속할 수 있어요",
            W / 2, 362, 26, WHITE);
}

}  // namespace ui
