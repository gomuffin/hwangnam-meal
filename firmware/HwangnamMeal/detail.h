// 일정·할 일 자세히 보기
#pragma once
#include "apps.h"

namespace ui {

struct Detail {
  std::string title, when, pri, tag, notes, id;
  bool hasCheck = false, done = false, todo = false;
};
// 아래 두 버튼: 확인(체크) / 닫기. 체크가 없으면 닫기만 넓게
inline Btn dtBtn(int i, bool two) {
  const int bw = two ? (W - 32 - 12) / 2 : W - 32;
  return {16 + (two ? i * (bw + 12) : 0), SC_TOGGLE.y, bw, SC_TOGGLE.h};
}
inline std::vector<std::string> wrapLines(Spr& s, const uint8_t* f, const std::string& t, int maxW, int maxLines) {
  std::vector<std::string> out;
  std::string cur;
  size_t i = 0;
  bool cut = false;
  while (i < t.size()) {
    if (t[i] == '\n') { out.push_back(cur); cur.clear(); i++; if ((int)out.size() >= maxLines) { cut = i < t.size(); break; } continue; }
    size_t j = i + 1;
    while (j < t.size() && ((unsigned char)t[j] & 0xC0) == 0x80) j++;
    std::string ch = t.substr(i, j - i);
    if (!cur.empty() && textW(s, f, cur + ch) > maxW) {
      out.push_back(cur);
      cur.clear();
      if ((int)out.size() >= maxLines) { cut = true; break; }
    }
    cur += ch;
    i = j;
  }
  if (!cut && !cur.empty()) { if ((int)out.size() < maxLines) out.push_back(cur); else cut = true; }
  if (cut && !out.empty()) { std::string& l = out.back(); while (l.size() > 3 && textW(s, f, l + "…") > maxW) popUtf8(l); l += "…"; }
  return out;
}
inline void renderDetail(Spr& s, int wday, const Detail& d, const std::string& message) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 4421u);
  appHeader(s, th, d.todo ? "할 일 자세히" : "일정 자세히", "");
  const int cx = 16, cy = 78, cw = W - 32, ch = 334, px = cx + 24, pw = cw - 48;
  glassCard(s, cx, cy, cw, ch, 24);
  int y = cy + 22;
  if (!message.empty()) {
    text(s, FONT_BODY, message, W / 2, cy + ch / 2, WHITE, TD::middle_center);
  } else {
    auto tl = wrapLines(s, FONT_MENU, d.title, pw, 2);
    for (auto& l : tl) { text(s, FONT_MENU, l, px, y + 16, WHITE, TD::middle_left); y += 34; }
    y += 6;
    blendRoundRect(s, px, y, pw, 1, 0, WHITE, 40, 40);
    y += 14;
    auto meta = [&](const std::string& k, const std::string& v) {
      if (v.empty()) return;
      text(s, FONT_LABEL, k, px, y + 12, th.accent2, TD::middle_left);
      text(s, FONT_BODY, v, px + 100, y + 12, WHITE, TD::middle_left);
      y += 34;
    };
    meta("날짜", d.when);
    meta("우선순위", d.pri);
    meta("분류", d.tag);
    if (d.hasCheck) meta("상태", d.done ? "완료" : "진행 중");
    if (!d.notes.empty()) {
      y += 2;
      int room = (cy + ch - 14 - y) / 28;
      if (room < 1) room = 1;
      auto nl = wrapLines(s, FONT_BODY, d.notes, pw, room > 8 ? 8 : room);
      for (auto& l : nl) { text(s, FONT_BODY, l, px, y + 12, 0xE6E6F2u, TD::middle_left); y += 28; }
    }
  }
  bool two = d.hasCheck && !d.id.empty();
  if (two) button(s, dtBtn(0, true), d.todo ? "완료하기" : (d.done ? "체크 해제" : "완료 체크"), FONT_LABEL, WHITE, 70, WHITE);
  button(s, dtBtn(1, two), "닫기", FONT_LABEL, WHITE, 40, WHITE);
}

}  // namespace ui
