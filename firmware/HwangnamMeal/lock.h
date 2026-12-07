// 화면 잠금 — 대기 화면(버디)에서 다시 들어올 때 숫자 비밀번호 입력
#pragma once
#include "apps.h"

namespace ui {

// 0~8: 숫자 1~9, 9: 지우기, 10: 숫자 0, 11: 취소
inline Btn lockKeyRect(int i) {
  const int kw = 112, kh = 58, gx = 12, gy = 10;
  const int x0 = W / 2 - (3 * kw + 2 * gx) / 2, y0 = 196;
  return {x0 + (i % 3) * (kw + gx), y0 + (i / 3) * (kh + gy), kw, kh};
}
inline void renderLock(Spr& s, int wday, int entered, int total, const std::string& msg) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 2741u + (uint32_t)wday);
  text(s, FONT_MENU, "번호를 입력하세요", W / 2, 60, WHITE, TD::middle_center);
  const int gap = 40, r = 11;
  const int x0 = W / 2 - (total - 1) * gap / 2;
  for (int i = 0; i < total; i++) {
    int cx = x0 + i * gap;
    if (i < entered) s.fillSmoothCircle(cx, 122, r, (uint32_t)0xFFFFFFu);
    else s.drawCircle(cx, 122, r, (uint32_t)0xCCCCDDu);
  }
  if (!msg.empty()) text(s, FONT_BODY, msg, W / 2, 166, th.accent, TD::middle_center);
  for (int i = 0; i < 12; i++) {
    std::string lb;
    if (i < 9) lb = std::to_string(i + 1);
    else if (i == 9) lb = "←";
    else if (i == 10) lb = "0";
    else lb = "취소";
    button(s, lockKeyRect(i), lb, (i == 11) ? FONT_LABEL : FONT_MENU, WHITE, 40, WHITE);
  }
}

}  // namespace ui
