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

}  // namespace ui
