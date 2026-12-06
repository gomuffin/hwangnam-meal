// PC 화면 보기 — PC에서 보내 주는 화면을 그대로 띄움 (기다리는 화면)
#pragma once
#include "apps.h"

namespace ui {

inline void renderPcWait(Spr& s, int wday, const std::string& ip, const std::string& note) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 4177u + (uint32_t)wday);
  appHeader(s, th, "PC 화면", "");
  const int cardH = WIDE ? 340 : 360;
  glassCard(s, 16, 84, W - 32, cardH, 26);
  const int cx = W / 2;
  text(s, FONT_BODY, "PC에서 '황남초 화면 보내기'를 실행하세요", cx, 84 + 52, WHITE, TD::middle_center);
  text(s, FONT_BODY, "기기가 자동으로 찾아지고, 시작을 누르면", cx, 84 + 96, 0xDDDDEEu, TD::middle_center);
  text(s, FONT_BODY, "이 화면에 PC 화면이 나타나요", cx, 84 + 128, 0xDDDDEEu, TD::middle_center);
  text(s, FONT_BODY, "기기 주소", cx, 84 + 198, th.accent2, TD::middle_center);
  text(s, FONT_MENU, ip.empty() ? "Wi-Fi 연결 안 됨" : ip, cx, 84 + 244, WHITE, TD::middle_center);
  if (!note.empty()) text(s, FONT_BODY, note, cx, 84 + cardH - 36, th.accent, TD::middle_center);
  text(s, FONT_BODY, "화면을 터치하면 메뉴로 돌아가요", cx, H - 34, 0xCCCCDDu, TD::middle_center);
}

}  // namespace ui
