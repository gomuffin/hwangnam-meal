// 교실 메뉴: 시간표(쉬는시간 카운트다운) · 알림장 · 모둠 뽑기 · 칭찬 스티커 — 두 화면 크기 공용
#pragma once

namespace ui {

// ---------------- 교실 허브 ----------------
inline Btn clHubRect(int i, int n) {
  const int cols = WIDE ? 3 : 2, rows = (n + cols - 1) / cols, gap = 14, ay = 92, ah = H - ay - 16;
  const int w = (W - 32 - (cols - 1) * gap) / cols;
  int h = (ah - (rows - 1) * gap) / rows;
  const int hmax = WIDE ? 170 : 120;
  if (h > hmax) h = hmax;
  return {16 + (i % cols) * (w + gap), ay + (i / cols) * (h + gap), w, h};
}
inline void renderClassHub(Spr& s, int wday, const char* const* names, const char* const* subs, int n, const char* title = "교실") {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 7311u);
  appHeader(s, th, title, "");
  for (int i = 0; i < n; i++) {
    Btn b = clHubRect(i, n);
    glassCard(s, b.x, b.y, b.w, b.h, 22);
    uint32_t c = mix(th.accent, th.accent2, (float)i / (n > 1 ? n - 1 : 1));
    s.fillSmoothCircle(b.x + 40, b.y + b.h / 2, 22, (uint32_t)c);
    char num[4];
    snprintf(num, sizeof num, "%d", i + 1);
    text(s, FONT_HEAD, num, b.x + 40, b.y + b.h / 2 + 1, th.bottom, TD::middle_center);
    text(s, FONT_LABEL, names[i], b.x + 76, b.y + b.h / 2 - 14, WHITE, TD::middle_left);
    text(s, FONT_SMALL, subs[i], b.x + 76, b.y + b.h / 2 + 20, mix(WHITE, th.bottom, 0.35f), TD::middle_left);
  }
}

// ---------------- 시간표 · 쉬는 시간 카운트다운 ----------------
static constexpr int TT_N = 6;
struct TtView {
  int state = 4;     // 0 수업 전, 1 수업 중, 2 쉬는 시간, 3 점심, 4 끝
  int cur = -1;      // 지금(또는 다음) 교시 0~5
  int remain = 0;    // 남은 초
  std::string subj[TT_N];
  int sm[TT_N] = {0}, em[TT_N] = {0};  // 하루 중 분
};
inline void renderTtBase(Spr& s, int wday) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 7312u);
  appHeader(s, th, "시간표", "");
}
inline void drawTt(Spr& s, int wday, const TtView& v) {
  const Theme& th = themeFor(wday);
  // 카운트다운 카드
  const int cx = 16, cy = 88;
  const int cw = WIDE ? 360 : W - 32, ch = WIDE ? H - cy - 16 : 150;
  glassCard(s, cx, cy, cw, ch, 24);
  char head[48];
  static const char* st[] = {"수업 시작 전", "수업 중", "쉬는 시간", "점심시간", "오늘 수업 끝"};
  if (v.state == 4) snprintf(head, sizeof head, "%s", st[4]);
  else if (v.state == 1) snprintf(head, sizeof head, "%d교시 수업 중", v.cur + 1);
  else if (v.state == 2) snprintf(head, sizeof head, "쉬는 시간 · 다음 %d교시", v.cur + 1);
  else if (v.state == 3) snprintf(head, sizeof head, "점심시간 · 다음 %d교시", v.cur + 1);
  else snprintf(head, sizeof head, "%d교시까지", v.cur + 1);
  text(s, FONT_LABEL, head, cx + cw / 2, cy + 30, v.state == 1 ? th.accent2 : WHITE, TD::middle_center);
  if (v.state != 4) {
    char t[12];
    snprintf(t, sizeof t, "%02d:%02d", (v.remain / 60) % 100, v.remain % 60);
    text(s, FONT_CLOCK, t, cx + cw / 2, cy + ch / 2 + 8, WHITE, TD::middle_center, WIDE ? 0.9f : 0.62f);
    text(s, FONT_SMALL, v.state == 1 ? "수업 끝날 때까지" : "다음 수업까지", cx + cw / 2, cy + ch - 16, mix(WHITE, th.bottom, 0.35f), TD::middle_center);
  } else {
    text(s, FONT_HEAD, "수고했어요!", cx + cw / 2, cy + ch / 2 + 14, WHITE, TD::middle_center);
  }
  // 교시 목록
  const int lx = WIDE ? cx + cw + 14 : 16, ly = WIDE ? cy : cy + ch + 10;
  const int lw = WIDE ? W - lx - 16 : W - 32;
  const int lh = H - ly - 12;
  glassCard(s, lx, ly, lw, lh, 20);
  const int rh = (lh - 12) / TT_N;
  for (int i = 0; i < TT_N; i++) {
    int y = ly + 6 + i * rh;
    bool on = (v.state == 1 && i == v.cur);
    bool nx = (v.state != 1 && v.state != 4 && i == v.cur);
    if (on) blendRoundRect(s, lx + 6, y + 2, lw - 12, rh - 4, 12, th.accent, 150, 90);
    else if (nx) strokeRoundRect(s, lx + 6, y + 2, lw - 12, rh - 4, 12, WHITE, 120, 40);
    char b[24];
    snprintf(b, sizeof b, "%d교시", i + 1);
    text(s, FONT_LABEL, b, lx + 22, y + rh / 2 + 1, WHITE, TD::middle_left);
    text(s, FONT_MENU, v.subj[i].empty() ? "-" : v.subj[i], lx + lw / 2 - 20, y + rh / 2 + 1, WHITE, TD::middle_center);
    snprintf(b, sizeof b, "%02d:%02d", v.sm[i] / 60 % 100, v.sm[i] % 60);
    text(s, FONT_SMALL, b, lx + lw - 20, y + rh / 2 + 1, mix(WHITE, th.bottom, 0.3f), TD::middle_right);
  }
}

// ---------------- 알림장 ----------------
inline void renderMemo(Spr& s, int wday, const std::string& date, const std::string& memo) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 7313u);
  appHeader(s, th, "알림장", date);
  const int cx = 16, cy = 88, cw = W - 32, ch = H - cy - 16;
  glassCard(s, cx, cy, cw, ch, 24);
  if (memo.empty()) {
    text(s, FONT_LABEL, "알림장이 비어 있어요", W / 2, cy + ch / 2 - 12, WHITE, TD::middle_center);
    text(s, FONT_SMALL, "설정 페이지의 [교실] 탭에서 적어 주세요", W / 2, cy + ch / 2 + 22, mix(WHITE, th.bottom, 0.35f), TD::middle_center);
    return;
  }
  const int lh = WIDE ? 40 : 38, maxLines = (ch - 28) / lh;
  int y = cy + 28 + lh / 2 - 8, n = 0;
  size_t a = 0;
  while (a <= memo.size() && n < maxLines) {
    size_t b = memo.find('\n', a);
    if (b == std::string::npos) b = memo.size();
    std::string line = memo.substr(a, b - a);
    a = b + 1;
    if (line.empty()) { y += lh / 2; n++; continue; }
    auto w = wrapText(s, FONT_MENU, line, cw - 48, 3);
    for (auto& l : w) {
      if (n >= maxLines) break;
      text(s, FONT_MENU, l, cx + 24, y, WHITE, TD::middle_left);
      y += lh;
      n++;
    }
    if (b >= memo.size()) break;
  }
}

// ---------------- 모둠 뽑기 ----------------
static constexpr Btn GM_MINUS = {16, 88, 64, 56}, GM_PLUS = {WIDE ? 176 : 176, 88, 64, 56};
static constexpr Btn GM_SHUF = {W - 16 - (WIDE ? 200 : 170), 88, WIDE ? 200 : 170, 56};
inline Btn gmCard(int i, int n) {
  const int cols = WIDE ? 4 : 2, rows = (n + cols - 1) / cols, gap = 10, ay = 156, ah = H - ay - 12;
  const int w = (W - 32 - (cols - 1) * gap) / cols;
  const int h = (ah - (rows - 1) * gap) / (rows < 1 ? 1 : rows);
  return {16 + (i % cols) * (w + gap), ay + (i / cols) * (h + gap), w, h};
}
inline void renderGroups(Spr& s, int wday, int n, const std::vector<std::string>& members, bool shuffled) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 7314u);
  char r[32];
  snprintf(r, sizeof r, "%d모둠", n);
  appHeader(s, th, "모둠 뽑기", r);
  button(s, GM_MINUS, "-", FONT_HEAD, WHITE, 40, WHITE);
  button(s, GM_PLUS, "+", FONT_HEAD, WHITE, 40, WHITE);
  snprintf(r, sizeof r, "%d모둠", n);
  text(s, FONT_HEAD, r, (GM_MINUS.x + GM_MINUS.w + GM_PLUS.x) / 2, 117, WHITE, TD::middle_center);
  button(s, GM_SHUF, shuffled ? "다시 섞기" : "섞기!", FONT_LABEL, th.accent, 255, th.bottom);
  if (!shuffled) {
    glassCard(s, 16, 156, W - 32, H - 156 - 12, 24);
    text(s, FONT_LABEL, "모둠 수를 고르고 [섞기!]를 눌러요", W / 2, 156 + (H - 156) / 2 - 14, WHITE, TD::middle_center);
    return;
  }
  for (int i = 0; i < n && i < (int)members.size(); i++) {
    Btn b = gmCard(i, n);
    glassCard(s, b.x, b.y, b.w, b.h, 16);
    char t[16];
    snprintf(t, sizeof t, "%d모둠", i + 1);
    text(s, FONT_SMALL, t, b.x + 12, b.y + 16, th.accent2, TD::middle_left);
    int ml = (b.h - 30) / 26;
    if (ml < 1) ml = 1;
    auto w = wrapText(s, FONT_MENU, members[i], b.w - 20, ml);
    for (size_t k = 0; k < w.size(); k++) text(s, FONT_MENU, w[k], b.x + 12, b.y + 40 + (int)k * 26, WHITE, TD::middle_left);
  }
}

// ---------------- 칭찬 스티커 ----------------
static constexpr int ST_TEAMS = 6;
inline Btn stCard(int i) {
  const int cols = WIDE ? 3 : 2, gap = 12, ay = 88, rows = (ST_TEAMS + cols - 1) / cols, ah = H - ay - 76;
  const int w = (W - 32 - (cols - 1) * gap) / cols;
  const int h = (ah - (rows - 1) * gap) / rows;
  return {16 + (i % cols) * (w + gap), ay + (i / cols) * (h + gap), w, h};
}
static constexpr Btn ST_RESET = {W / 2 - 90, H - 62, 180, 48};
inline void renderStickers(Spr& s, int wday, const int* score) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 7315u);
  appHeader(s, th, "칭찬 스티커", "");
  for (int i = 0; i < ST_TEAMS; i++) {
    Btn b = stCard(i);
    glassCard(s, b.x, b.y, b.w, b.h, 20);
    char t[16];
    snprintf(t, sizeof t, "%d모둠", i + 1);
    text(s, FONT_SMALL, t, b.x + b.w / 2, b.y + 20, th.accent2, TD::middle_center);
    snprintf(t, sizeof t, "%d", score[i]);
    text(s, FONT_HEAD, t, b.x + b.w / 2, b.y + b.h / 2 + 8, WHITE, TD::middle_center, 1.5f);
    const int r = 17, by = b.y + b.h - 26;
    s.fillSmoothCircle(b.x + 28, by, r, mix(WHITE, th.bottom, 0.65f));
    s.fillRect(b.x + 20, by - 1, 17, 3, th.bottom);
    s.fillSmoothCircle(b.x + b.w - 28, by, r, th.accent);
    s.fillRect(b.x + b.w - 36, by - 1, 17, 3, th.bottom);
    s.fillRect(b.x + b.w - 29, by - 8, 3, 17, th.bottom);
  }
  button(s, ST_RESET, "모두 0점", FONT_LABEL, WHITE, 40, WHITE);
}

// ---------------- 내 앱 (선생님이 AI로 만든 작은 앱) ----------------
struct MaRow { int kind = 0; std::string text, value, b1, b2; };  // 0 글, 1 숫자(+/-), 2 버튼, 3 타이머, 4 뽑기
inline Btn maRowRect(int i, int n) {
  const int ay = 88, avail = H - ay - 12;
  int h = avail / (n < 1 ? 1 : n);
  const int hmax = WIDE ? 84 : 78;
  if (h > hmax) h = hmax;
  return {16, ay + i * h, W - 32, h - 8};
}
inline Btn maBtn(int i, int n, int k) {  // k 0: 왼쪽(-), 1: 오른쪽(+, 버튼)
  Btn r = maRowRect(i, n);
  return {r.x + r.w - (k == 0 ? 128 : 66), r.y + (r.h - 52) / 2, 52, 52};
}
inline Btn maMainBtn(int i, int n, int kind) {
  Btn r = maRowRect(i, n);
  if (kind == 2) return r;
  return {r.x + r.w - 124, r.y + (r.h - 50) / 2, 112, 50};
}
inline void renderMyApp(Spr& s, int wday, const std::string& title, const std::vector<MaRow>& rows) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 7316u);
  appHeader(s, th, "", "");
  std::string tt = title;
  float sc = fitText(s, FONT_MENU, tt, W - 100 - 20, 0.6f);
  text(s, FONT_MENU, tt, 74, 40, WHITE, TD::middle_left, sc);
  const int n = (int)rows.size();
  for (int i = 0; i < n; i++) {
    const MaRow& r = rows[i];
    Btn b = maRowRect(i, n);
    if (r.kind == 2) { button(s, b, r.text, FONT_MENU, th.accent, 255, th.bottom); continue; }
    glassCard(s, b.x, b.y, b.w, b.h, 18);
    int right = b.x + b.w - 14;
    if (r.kind == 1) right = maBtn(i, n, 0).x - 12;
    else if (r.kind == 3 || r.kind == 4) right = maMainBtn(i, n, r.kind).x - 12;
    if (r.kind == 0) {
      std::string t0 = r.text;
      float f = fitText(s, FONT_MENU, t0, b.w - 32, 0.6f);
      text(s, FONT_MENU, t0, b.x + 16, b.y + b.h / 2, WHITE, TD::middle_left, f);
      continue;
    }
    int vw = r.value.empty() ? 0 : textW(s, FONT_MENU, r.value) + 14;
    std::string t1 = r.text;
    float f = fitText(s, FONT_MENU, t1, right - b.x - 16 - vw, 0.55f);
    text(s, FONT_MENU, t1, b.x + 16, b.y + b.h / 2, WHITE, TD::middle_left, f);
    if (!r.value.empty()) text(s, FONT_MENU, r.value, right, b.y + b.h / 2, th.accent2, TD::middle_right);
    if (r.kind == 1) {
      Btn m = maBtn(i, n, 0), p = maBtn(i, n, 1);
      s.fillSmoothCircle(m.x + 26, m.y + 26, 24, mix(WHITE, th.bottom, 0.6f));
      s.fillRect(m.x + 14, m.y + 25, 24, 3, th.bottom);
      s.fillSmoothCircle(p.x + 26, p.y + 26, 24, th.accent);
      s.fillRect(p.x + 14, p.y + 25, 24, 3, th.bottom);
      s.fillRect(p.x + 25, p.y + 14, 3, 24, th.bottom);
    } else {
      button(s, maMainBtn(i, n, r.kind), r.b1, FONT_LABEL, th.accent, 255, th.bottom);
    }
  }
}
}  // namespace ui
