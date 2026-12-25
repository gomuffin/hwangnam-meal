// 스피커 테스트 화면 — 소리 4종 + 음량 조절 (두 화면 크기 공용)
#pragma once

namespace ui {

static constexpr int SND_VOL_MAX = 10;
inline Btn sndBtn(int i) {  // 0 삐, 1 도레미, 2 딩동댕, 3 멜로디
  const int cols = 2, gap = 14, ax = 16, ay = 100, bh = WIDE ? 96 : 92;
  const int aw = WIDE ? 560 : W - 32;
  const int w = (aw - gap) / cols;
  return {ax + (i % cols) * (w + gap), ay + (i / cols) * (bh + gap), w, bh};
}
inline Btn sndFind() { return {W - 150, 22, 134, 44}; }
inline Btn sndMinus() { return {16, H - 112, 100, 84}; }
inline Btn sndPlus() { return {(WIDE ? 576 : W - 116), H - 112, 100, 84}; }
inline void renderSound(Spr& s, int wday, int vol, bool hasSpk, const char* msg) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 7411u);
  appHeader(s, th, "소리 테스트", "");
  if (hasSpk) button(s, sndFind(), "핀 찾기", FONT_SMALL, WHITE, 40, WHITE);
  static const char* N[4] = {"삐 소리", "도레미파솔", "딩동댕", "멜로디"};
  static const char* D[4] = {"기본 확인", "음계", "알림음", "짧은 노래"};
  for (int i = 0; i < 4; i++) {
    Btn b = sndBtn(i);
    glassCard(s, b.x, b.y, b.w, b.h, 22);
    uint32_t c = mix(th.accent, th.accent2, i / 3.f);
    s.fillSmoothCircle(b.x + 40, b.y + b.h / 2, 22, c);
    s.fillTriangle(b.x + 33, b.y + b.h / 2 - 10, b.x + 33, b.y + b.h / 2 + 10, b.x + 50, b.y + b.h / 2, th.bottom);
    text(s, FONT_LABEL, N[i], b.x + 76, b.y + b.h / 2 - 14, WHITE, TD::middle_left);
    text(s, FONT_SMALL, D[i], b.x + 76, b.y + b.h / 2 + 20, mix(WHITE, th.bottom, 0.35f), TD::middle_left);
  }
  // 음량
  Btn m = sndMinus(), p = sndPlus();
  button(s, m, "-", FONT_HEAD, WHITE, 40, WHITE);
  button(s, p, "+", FONT_HEAD, WHITE, 40, WHITE);
  const int bx = m.x + m.w + 16, bw = p.x - 16 - bx, by = H - 70, bh = 18;
  s.fillSmoothRoundRect(bx, by, bw, bh, 9, mix(th.bottom, WHITE, 0.2f));
  int fw = bw * vol / SND_VOL_MAX;
  if (fw > 0) s.fillSmoothRoundRect(bx, by, fw < 18 ? 18 : fw, bh, 9, th.accent2);
  char b[24];
  snprintf(b, sizeof b, "음량 %d", vol);
  text(s, FONT_SMALL, b, bx + bw / 2, by - 22, WHITE, TD::middle_center);
  text(s, FONT_SMALL, hasSpk ? msg : "이 기기에는 스피커가 없어요", W / 2, H - 14, th.accent2, TD::middle_center);
}


// ---------------- 인터넷 라디오 ----------------
static constexpr int RAD_MAX = 12;  // 2열 x 6줄
inline Btn radRow(int i) { return {16 + (i % 2) * 232, 84 + (i / 2) * 42, 216, 38}; }
inline Btn radStop() { return {16, H - 76, 140, 60}; }
inline Btn radMinus() { return {164, H - 76, 70, 60}; }
inline Btn radPlus() { return {W - 86, H - 76, 70, 60}; }
inline std::string radCut(Spr& s, const uint8_t* f, std::string t, int maxW) {
  if (textW(s, f, t) <= maxW) return t;
  while (t.size() > 3 && textW(s, f, t + "…") > maxW) {
    size_t cut = t.size() - 1;
    while (cut > 0 && (t[cut] & 0xC0) == 0x80) cut--;
    t.erase(cut);
  }
  return t + "…";
}
// state: 0 대기, 1 연결 중, 2 재생 중, 3 실패
inline void renderRadio(Spr& s, int wday, const std::vector<std::string>& names, int sel, int state, int vol, const std::string& title, const std::string& extra = "") {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 7412u);
  appHeader(s, th, "인터넷 라디오", "");
  if (names.empty()) text(s, FONT_BODY, "설정 페이지에서 방송을 추가하세요", W / 2, 200, WHITE, TD::middle_center);
  for (int i = 0; i < (int)names.size() && i < RAD_MAX; i++) {
    Btn b = radRow(i);
    const bool on = i == sel && state != 0;
    if (on) s.fillSmoothRoundRect(b.x, b.y, b.w, b.h, 14, th.accent2);
    else { blendRoundRect(s, b.x, b.y, b.w, b.h, 14, WHITE, 40, 28); strokeRoundRect(s, b.x, b.y, b.w, b.h, 14, WHITE, 90, 30); }
    const uint32_t tc = on ? th.bottom : WHITE;
    s.fillTriangle(b.x + 12, b.y + b.h / 2 - 7, b.x + 12, b.y + b.h / 2 + 7, b.x + 24, b.y + b.h / 2, tc);
    text(s, FONT_MENU, radCut(s, FONT_MENU, names[i], b.w - 44), b.x + 32, b.y + b.h / 2 + 1, tc, TD::middle_left);
  }
  const char* st[] = {"방송을 눌러 들어 보세요", "연결 중이에요…", "재생 중", "연결하지 못했어요. 주소를 확인해 보세요"};
  const std::string stTxt = (state == 2 && !extra.empty()) ? std::string(st[2]) + " · " + extra : std::string(st[state < 0 || state > 3 ? 0 : state]);
  text(s, FONT_SMALL, stTxt, W / 2, 360, state == 3 ? 0xFF8A8Au : th.accent2, TD::middle_center);
  if (!title.empty()) text(s, FONT_MENU, radCut(s, FONT_MENU, title, W - 40), W / 2, 392, WHITE, TD::middle_center);
  button(s, radStop(), "정지", FONT_LABEL, WHITE, 40, WHITE);
  button(s, radMinus(), "-", FONT_HEAD, WHITE, 40, WHITE);
  button(s, radPlus(), "+", FONT_HEAD, WHITE, 40, WHITE);
  const int bx = radMinus().x + radMinus().w + 14, bw = radPlus().x - 14 - bx, by = H - 54;
  s.fillSmoothRoundRect(bx, by, bw, 16, 8, mix(th.bottom, WHITE, 0.2f));
  int fw = bw * vol / SND_VOL_MAX;
  if (fw > 0) s.fillSmoothRoundRect(bx, by, fw < 16 ? 16 : fw, 16, 8, th.accent2);
}

}  // namespace ui
