// 기기에서 바로 Wi-Fi 설정: 주변 네트워크 목록 + 화면 키보드
#pragma once
#include "apps.h"
#include <algorithm>

namespace ui {

struct WifiNet { std::string ssid; int rssi = -100; bool secure = true; };

static constexpr int WF_PER_PAGE = 5;
inline Btn wfRow(int i) { return WIDE ? Btn{20, 90 + i * 70, 580, 62} : Btn{16, 88 + i * 62, W - 32, 56}; }
inline Btn wfBtn(int i) {  // 0 이전, 1 다음, 2 다시 검색, 3 직접 입력
  return WIDE ? Btn{624, 90 + i * 84, 156, 70} : Btn{16 + i * 114, 410, 104, 50};
}
static constexpr Btn WF_BACK = {W - 112, 20, 96, 42};  // 키보드 화면의 [목록] 버튼

inline void wifiBars(Spr& s, int x, int y, int rssi, uint32_t on, uint32_t off) {
  int lv = rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1;
  for (int i = 0; i < 4; i++) {
    int h = 7 + i * 5;
    s.fillSmoothRoundRect(x + i * 9, y + 22 - h, 6, h, 2, i < lv ? on : off);
  }
}
inline void padlock(Spr& s, int cx, int cy, uint32_t c) {
  s.fillSmoothRoundRect(cx - 8, cy - 1, 16, 12, 3, c);
  s.drawArc(cx, cy - 1, 8, 6, 180, 360, c);
}

inline void renderWifiList(Spr& s, int wday, const std::vector<WifiNet>& nets, int page, const std::string& connected,
                           const std::string& message) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 4242u);
  appHeader(s, th, "Wi-Fi 설정", "");
  text(s, FONT_SMALL, "2.4GHz 망만 연결돼요", W - 22, 40, th.accent2, TD::middle_right);
  const int pages = ((int)nets.size() + WF_PER_PAGE - 1) / WF_PER_PAGE;
  if (!message.empty() || nets.empty()) {
    glassCard(s, WIDE ? 20 : 16, 88, WIDE ? 580 : W - 32, WIDE ? 350 : 310, 24);
    multiline(s, FONT_LABEL, message.empty() ? "주변 Wi-Fi를 찾지 못했어요\n[다시 검색]을 눌러 보세요" : message,
              WIDE ? 310 : W / 2, 210, 32, WHITE);
  } else {
    for (int i = 0; i < WF_PER_PAGE; i++) {
      int idx = page * WF_PER_PAGE + i;
      if (idx >= (int)nets.size()) break;
      const WifiNet& n = nets[idx];
      const Btn r = wfRow(i);
      const bool cur = n.ssid == connected;
      blendRoundRect(s, r.x, r.y, r.w, r.h, 18, WHITE, cur ? 70 : 38, cur ? 40 : 18);
      strokeRoundRect(s, r.x, r.y, r.w, r.h, 18, cur ? th.accent2 : WHITE, 100, 30);
      wifiBars(s, r.x + 18, r.y + r.h / 2 - 11, n.rssi, WHITE, mix(WHITE, th.bottom, 0.65f));
      std::string name = n.ssid;
      const int maxW = r.w - 70 - (cur ? 96 : 50);
      while (name.size() > 3 && textW(s, FONT_BODY, name) > maxW) {
        size_t cut = name.size() - 1;
        while (cut > 0 && (name[cut] & 0xC0) == 0x80) cut--;  // UTF-8 글자 경계에서 자르기
        name.resize(cut);
        if (textW(s, FONT_BODY, name + "…") <= maxW) { name += "…"; break; }
      }
      text(s, FONT_BODY, name, r.x + 66, r.y + r.h / 2 + 1, WHITE, TD::middle_left);
      if (cur) text(s, FONT_SMALL, "연결됨", r.x + r.w - 16, r.y + r.h / 2, th.accent2, TD::middle_right);
      else if (n.secure) padlock(s, r.x + r.w - 28, r.y + r.h / 2 - 5, mix(WHITE, th.bottom, 0.25f));
    }
  }
  if (pages > 1) {
    button(s, wfBtn(0), "이전", FONT_LABEL, WHITE, 40, WHITE);
    button(s, wfBtn(1), "다음", FONT_LABEL, WHITE, 40, WHITE);
    char b[16];
    snprintf(b, sizeof b, "%d / %d", page + 1, pages);
    if (WIDE) text(s, FONT_SMALL, b, 702, 430, mix(WHITE, th.bottom, 0.3f), TD::middle_center);
  }
  button(s, wfBtn(2), WIDE ? "다시 검색" : "새로 검색", FONT_LABEL, WHITE, 40, WHITE);
  button(s, wfBtn(3), "직접 입력", FONT_LABEL, th.accent, 70, WHITE);
}

// ---------------- 화면 키보드 ----------------
enum KbCode { KB_SHIFT = 1, KB_BACK, KB_SYM, KB_SPACE, KB_SHOW, KB_ENTER };
struct KbState { bool shift = false, sym = false, show = false; };
struct KbKey { Btn r; int code; std::string label; };

inline void kbLayout(const KbState& st, bool ssidStage, std::vector<KbKey>& out) {
  out.clear();
  const int kw = WIDE ? 70 : 43, kh = WIDE ? 56 : 54, gx = WIDE ? 6 : 4, gy = WIDE ? 6 : 6;
  const int x0 = (W - (10 * kw + 9 * gx)) / 2, y0 = WIDE ? 150 : 164;
  const char* r0 = "1234567890";
  const char* r1 = st.sym ? "!@#$%^&*()" : "qwertyuiop";
  const char* r2 = st.sym ? "-_=+:;|<>" : "asdfghjkl";
  const char* r3 = st.sym ? ".,?/\\'\"" : "zxcvbnm";
  auto add = [&](int row, float col, float wcols, int code, const std::string& label) {
    int x = x0 + (int)(col * (kw + gx));
    int w = (int)(wcols * kw + (wcols - 1) * gx + 0.5f);
    out.push_back({{x, y0 + row * (kh + gy), w, kh}, code, label});
  };
  auto chr = [&](char c) {
    if (!st.sym && st.shift && c >= 'a' && c <= 'z') c = (char)(c - 32);
    return c;
  };
  for (int i = 0; i < 10; i++) add(0, (float)i, 1, r0[i], std::string(1, r0[i]));
  for (int i = 0; i < 10; i++) { char c = chr(r1[i]); add(1, (float)i, 1, c, std::string(1, c)); }
  for (int i = 0; i < 9; i++) { char c = chr(r2[i]); add(2, i + 0.5f, 1, c, std::string(1, c)); }
  add(3, 0, 1.5f, KB_SHIFT, "↑");
  for (int i = 0; i < 7; i++) { char c = chr(r3[i]); add(3, 1.5f + i, 1, c, std::string(1, c)); }
  add(3, 8.5f, 1.5f, KB_BACK, "←");
  add(4, 0, 1.5f, KB_SYM, st.sym ? "ABC" : "#+=");
  add(4, 1.5f, 4.5f, KB_SPACE, "스페이스");
  add(4, 6, 1.5f, KB_SHOW, st.show ? "숨김" : "보기");
  add(4, 7.5f, 2.5f, KB_ENTER, ssidStage ? "다음" : "연결");
}
inline int kbHit(const KbState& st, bool ssidStage, int x, int y) {
  std::vector<KbKey> keys;
  kbLayout(st, ssidStage, keys);
  for (auto& k : keys)
    if (hit(k.r, x, y)) return k.code == KB_SPACE ? ' ' : k.code;
  return 0;
}

inline void renderWifiKeyboard(Spr& s, int wday, bool ssidStage, const std::string& ssid, const std::string& value,
                               const KbState& st, const std::string& message) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 4343u);
  homeButton(s);
  text(s, FONT_HEAD, ssidStage ? "네트워크 이름" : "비밀번호", 74, 40, WHITE, TD::middle_left);
  button(s, WF_BACK, "목록", FONT_LABEL, WHITE, 40, WHITE);
  // 입력칸
  const Btn box = WIDE ? Btn{20, 84, W - 40, 54} : Btn{16, 92, W - 32, 56};
  blendRoundRect(s, box.x, box.y, box.w, box.h, 16, WHITE, 60, 40);
  strokeRoundRect(s, box.x, box.y, box.w, box.h, 16, th.accent2, 160, 120);
  std::string shown;
  if (!ssidStage && !st.show) for (size_t i = 0; i < value.size(); i++) shown += "•";
  else shown = value;
  const int maxW = box.w - 40;
  while (shown.size() > 1 && textW(s, FONT_MENU, shown) > maxW) {  // 너무 길면 뒤쪽만 보임
    size_t cut = 0;
    do cut++; while (cut < shown.size() && (shown[cut] & 0xC0) == 0x80);
    shown.erase(0, cut);
  }
  if (shown.empty()) {
    std::string hint = ssidStage ? "연결할 Wi-Fi 이름을 입력하세요" : (ssid.empty() ? "비밀번호" : ssid + " 의 비밀번호");
    text(s, FONT_BODY, hint, box.x + 18, box.y + box.h / 2 + 1, mix(WHITE, th.bottom, 0.45f), TD::middle_left);
  } else {
    text(s, FONT_MENU, shown, box.x + 18, box.y + box.h / 2 + 1, WHITE, TD::middle_left);
    int tw = textW(s, FONT_MENU, shown);
    s.fillRect(box.x + 22 + tw, box.y + 12, 2, box.h - 24, WHITE);
  }
  if (!message.empty()) text(s, FONT_BODY, message, W / 2, WIDE ? 144 : 156, 0xFF8A8Au, TD::middle_center);
  std::vector<KbKey> keys;
  kbLayout(st, ssidStage, keys);
  for (auto& k : keys) {
    const bool special = k.code < 32;
    const bool on = (k.code == KB_SHIFT && st.shift) || (k.code == KB_SHOW && st.show);
    uint32_t fill = k.code == KB_ENTER ? th.accent : WHITE;
    blendRoundRect(s, k.r.x, k.r.y, k.r.w, k.r.h, 12, fill, k.code == KB_ENTER ? 150 : (on ? 90 : special ? 50 : 36),
                   k.code == KB_ENTER ? 110 : (on ? 60 : special ? 30 : 18));
    strokeRoundRect(s, k.r.x, k.r.y, k.r.w, k.r.h, 12, WHITE, 90, 30);
    text(s, special && k.code != KB_SHIFT && k.code != KB_BACK ? FONT_LABEL : FONT_MENU, k.label, k.r.x + k.r.w / 2, k.r.y + k.r.h / 2 + 1,
         WHITE, TD::middle_center);
  }
}

}  // namespace ui
