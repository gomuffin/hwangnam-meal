// 일정·할 일 자세히 보기
#pragma once
#include "apps.h"

namespace ui {

struct Detail {
  std::string title, when, pri, tag, notes, id;
  bool hasCheck = false, done = false, todo = false;
  int imgs = 0;  // 노션 페이지에 들어 있는 사진 수
};
// 아래 버튼들: 1 완료 체크, 2 사진 보기, 3 닫기 (있는 것만, 같은 너비로)
inline int dtActions(const Detail& d, int* act) {
  int n = 0;
  if (d.hasCheck && !d.id.empty()) act[n++] = 1;
  if (d.imgs > 0) act[n++] = 2;
  act[n++] = 3;
  return n;
}
inline Btn dtBtn(int i, int n) {
  const int gap = 10, bw = (W - 32 - gap * (n - 1)) / n;
  return {16 + i * (bw + gap), SC_TOGGLE.y, bw, SC_TOGGLE.h};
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
  int act[3];
  int n = dtActions(d, act);
  for (int i = 0; i < n; i++) {
    std::string lb = act[i] == 1 ? (d.todo ? "완료하기" : (d.done ? "체크 해제" : "완료 체크")) : act[i] == 2 ? "사진 " + std::to_string(d.imgs) + "장" : "닫기";
    button(s, dtBtn(i, n), lb, FONT_LABEL, WHITE, act[i] == 3 ? 40 : 70, WHITE);
  }
}

}  // namespace ui
