// 시계 모양 4가지 — 시계 화면을 누르면 차례로 바뀝니다.
//   꽉 찬 숫자 시계 / 마법 천문 시계 / 하이테크 시계 / 바늘 시계
// 모두 이 프로젝트를 위해 새로 그린 디자인입니다.
#pragma once
#include "apps.h"

namespace ui {

enum ClockStyle { CKS_DIGITAL, CKS_MAGIC, CKS_HUD, CKS_ANALOG, CKS_COUNT };

inline const uint8_t* bigFont() { return WIDE ? FONT_BIG7 : FONT_BIG4; }

static const Theme TH_MAGIC = {0x1D1446, 0x06040E, 0x6B4FBF, 0x8A6A2A, 0xE6C36A, 0xF6E3A1};
static const Theme TH_HUD = {0x051726, 0x010409, 0x0E6BA8, 0x0A3558, 0x39D5FF, 0xBFF3FF};
static constexpr uint32_t GOLD = 0xE6C36A, GOLD_DIM = 0x8F7436, CYAN = 0x39D5FF, AMBER = 0xFF9A3C;
static constexpr int HUD_CX = W / 2, HUD_CY = WIDE ? 240 : 236, HUD_R = WIDE ? 194 : 176;

// 달의 위상 (0=삭, 0.5=보름). days: 1970-01-01부터의 날 수
inline float moonPhase(int days) {
  double p = (days - 10962.76) / 29.530588853;
  p -= floor(p);
  return (float)p;
}
inline const char* moonName(float p) {
  if (p < 0.03f || p > 0.97f) return "그믐과 초하루 사이";
  if (p < 0.22f) return "초승달";
  if (p < 0.28f) return "상현달";
  if (p < 0.47f) return "차오르는 달";
  if (p < 0.53f) return "보름달";
  if (p < 0.72f) return "기우는 달";
  if (p < 0.78f) return "하현달";
  return "그믐달";
}
inline void drawMoon(Spr& s, int cx, int cy, int r, float p, uint32_t lit, uint32_t dark) {
  s.fillSmoothCircle(cx, cy, r, dark);
  float c = cosf(p * 6.2831853f);
  uint16_t* b = px(s);
  RGB L = rgb(lit);
  for (int y = -r; y <= r; y++) {
    int yy = cy + y;
    if (yy < 0 || yy >= H) continue;
    float hw = sqrtf((float)(r * r - y * y));
    float x0, x1;
    if (p < 0.5f) { x0 = hw * c; x1 = hw; }
    else { x0 = -hw; x1 = -hw * c; }
    for (int x = (int)floorf(x0); x <= (int)ceilf(x1); x++) {
      int xx = cx + x;
      if (xx < 0 || xx >= W) continue;
      float cov = clampf(x + 0.5f - x0, 0, 1) * clampf(x1 - (x - 0.5f), 0, 1);
      if (cov > 0) blendPx(b[yy * W + xx], L.r, L.g, L.b, (int)(255 * cov));
    }
  }
}
inline void sparkle(Spr& s, int x, int y, float r, uint32_t c) {
  s.drawWedgeLine(x, y, x, (int)(y - r), 1.2f, 0.2f, c);
  s.drawWedgeLine(x, y, x, (int)(y + r), 1.2f, 0.2f, c);
  s.drawWedgeLine(x, y, (int)(x - r), y, 1.2f, 0.2f, c);
  s.drawWedgeLine(x, y, (int)(x + r), y, 1.2f, 0.2f, c);
}
inline void cornerBrackets(Spr& s, uint32_t c, int m, int len) {
  const int x0 = m, y0 = m, x1 = W - m - 1, y1 = H - m - 1;
  s.drawWideLine(x1, y0, x1 - len, y0, 1.2f, c); s.drawWideLine(x1, y0, x1, y0 + len, 1.2f, c);
  s.drawWideLine(x0, y1, x0 + len, y1, 1.2f, c); s.drawWideLine(x0, y1, x0, y1 - len, 1.2f, c);
  s.drawWideLine(x1, y1, x1 - len, y1, 1.2f, c); s.drawWideLine(x1, y1, x1, y1 - len, 1.2f, c);
}

// ============================================================ 바탕 (모양이 바뀔 때 한 번)
inline void renderClockStyleBase(Spr& s, int style, int wday, int days) {
  if (style == CKS_ANALOG) { renderClockBase(s, wday); return; }
  if (style == CKS_DIGITAL) {
    drawBackground(s, themeFor(wday), 7474u);
    homeButton(s);
    return;
  }
  if (style == CKS_MAGIC) {
    drawBackground(s, TH_MAGIC, 9090u);
    homeButton(s);
    const int cx = CK_CX, cy = CK_CY, r = CK_R;
    glow(s, cx, cy, r * 1.3f, 0x7A5CD6, 50);
    blendRoundRect(s, cx - r, cy - r, r * 2, r * 2, r, 0x05030C, 120, 150);
    arcAA(s, cx, cy, (float)r, 3.2f, 0, 1, GOLD, GOLD, 255, 255, false);
    arcAA(s, cx, cy, r - 8.f, 1.2f, 0, 1, GOLD_DIM, GOLD_DIM, 255, 255, false);
    arcAA(s, cx, cy, r - 54.f, 1.0f, 0, 1, GOLD_DIM, GOLD_DIM, 200, 200, false);
    static const char* ROMAN[12] = {"XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI"};
    for (int i = 0; i < 12; i++) {
      float a = i * 0.5235988f;
      text(s, FONT_LABEL, ROMAN[i], (int)(cx + sinf(a) * (r - 31)), (int)(cy - cosf(a) * (r - 31)) + 1, GOLD, TD::middle_center, WIDE ? 1.f : 0.86f);
    }
    for (int i = 0; i < 60; i++) {
      float a = i * 0.10471976f;
      int x = (int)(cx + sinf(a) * (r - 61)), y = (int)(cy - cosf(a) * (r - 61));
      if (i % 5 == 0) s.fillSmoothCircle(x, y, 2, GOLD);
      else s.drawPixel(x, y, (uint32_t)GOLD_DIM);
    }
    // 오늘의 달과 별
    float p = moonPhase(days);
    int mr = r * 14 / 100;
    glow(s, cx, cy - r * 34 / 100, mr * 2.6f, 0xF6E3A1, 60);
    drawMoon(s, cx, cy - r * 34 / 100, mr, p, 0xF6E3A1, 0x2A2440);
    arcAA(s, cx, cy - r * 34 / 100, mr + 3.f, 1.0f, 0, 1, GOLD_DIM, GOLD_DIM, 255, 255, false);
    sparkle(s, cx - r * 40 / 100, cy + r * 22 / 100, 9, 0xF6E3A1);
    sparkle(s, cx + r * 36 / 100, cy + r * 30 / 100, 7, 0xF6E3A1);
    sparkle(s, cx + r * 44 / 100, cy - r * 8 / 100, 5, GOLD);
    sparkle(s, cx - r * 30 / 100, cy - r * 16 / 100, 5, GOLD);
    if (WIDE) {
      sparkle(s, 560, 86, 10, 0xF6E3A1);
      sparkle(s, 700, 120, 6, GOLD);
      sparkle(s, 736, 402, 8, 0xF6E3A1);
    }
    return;
  }
  // 하이테크
  drawBackground(s, TH_HUD, 1212u);
  for (int x = 40; x < W; x += 40) blendRoundRect(s, x, 0, 1, H, 0, CYAN, 12, 12);
  for (int y = 40; y < H; y += 40) blendRoundRect(s, 0, y, W, 1, 0, CYAN, 12, 12);
  homeButton(s);
  cornerBrackets(s, CYAN, 12, 26);
  glow(s, HUD_CX, HUD_CY, HUD_R * 1.15f, 0x0E6BA8, 70);
  blendRoundRect(s, HUD_CX - HUD_R, HUD_CY - HUD_R, HUD_R * 2, HUD_R * 2, HUD_R, 0x000409, 150, 150);
  arcAA(s, HUD_CX, HUD_CY, HUD_R - 30.f, 8, 0, 1, CYAN, CYAN, 34, 34, false);
  arcAA(s, HUD_CX, HUD_CY, HUD_R - 48.f, 6, 0, 1, AMBER, AMBER, 34, 34, false);
  arcAA(s, HUD_CX, HUD_CY, HUD_R - 62.f, 1, 0, 1, CYAN, CYAN, 90, 90, false);
  for (int i = 0; i < 60; i++) {
    float a = i * 0.10471976f;
    float r0 = HUD_R - (i % 5 == 0 ? 18 : 13), r1 = HUD_R - 3;
    s.drawWideLine((int)(HUD_CX + sinf(a) * r0), (int)(HUD_CY - cosf(a) * r0), (int)(HUD_CX + sinf(a) * r1), (int)(HUD_CY - cosf(a) * r1), 1.3f,
                   (uint32_t)0x12384D);
  }
  if (WIDE) {
    for (int i = 0; i < 9; i++) {
      int y = 110 + i * 32, w = (i % 3 == 0) ? 34 : 18;
      s.fillRect(40, y, w, 3, (uint32_t)0x1B5A78);
      s.fillRect(W - 40 - w, y, w, 3, (uint32_t)0x1B5A78);
    }
  }
}

// ============================================================ 매초 그리는 부분 (바탕을 복사한 뒤 호출)
inline void drawClockStyle(Spr& s, int style, int wday, bool valid, int hh, int mm, int ss, const std::string& date, int days) {
  if (style == CKS_ANALOG) { drawClock(s, wday, valid, hh, mm, ss, date); return; }
  char th_[4], tm_[4], ts_[4];
  if (valid) { snprintf(th_, sizeof th_, "%02d", hh % 100); snprintf(tm_, sizeof tm_, "%02d", mm % 100); snprintf(ts_, sizeof ts_, "%02d", ss % 100); }
  else { snprintf(th_, sizeof th_, "--"); snprintf(tm_, sizeof tm_, "--"); snprintf(ts_, sizeof ts_, "--"); }
  const std::string wait = "시간을 맞추는 중이에요";

  if (style == CKS_DIGITAL) {
    const Theme& th = themeFor(wday);
    const uint8_t* f = bigFont();
    const int cy = WIDE ? 206 : 190;
    int cw = textW(s, f, ":");
    text(s, f, th_, W / 2 - cw / 2 - 2, cy, WHITE, TD::middle_right);
    text(s, f, tm_, W / 2 + cw / 2 + 2, cy, WHITE, TD::middle_left);
    text(s, f, ":", W / 2, cy - (WIDE ? 14 : 9), (ss & 1) ? mix(th.accent, th.bottom, 0.55f) : th.accent, TD::middle_center);
    text(s, FONT_HEAD, valid ? date : wait, W / 2, WIDE ? 396 : 358, mix(WHITE, th.bottom, 0.08f), TD::middle_center);
    const int bx = WIDE ? 120 : 50, bw = W - bx * 2, by = WIDE ? 440 : 412;
    blendRoundRect(s, bx, by, bw, 10, 5, WHITE, 46, 46);
    int fw = valid ? (bw * (ss + 1)) / 60 : 0;
    if (fw >= 10) s.fillSmoothRoundRect(bx, by, fw, 10, 5, th.accent2);
    return;
  }

  if (style == CKS_MAGIC) {
    const int cx = CK_CX, cy = CK_CY, r = CK_R;
    if (valid) {
      float ah = ((hh % 12) + mm / 60.f) * 0.5235988f, am = (mm + ss / 60.f) * 0.10471976f, as = ss * 0.10471976f;
      auto P = [&](float a, float len, int& x, int& y) { x = (int)(cx + sinf(a) * len); y = (int)(cy - cosf(a) * len); };
      int x, y, ox, oy;
      P(ah, r * 0.46f, x, y);
      s.drawWedgeLine(cx, cy, x, y, 5.0f, 1.2f, GOLD);
      P(ah, r * 0.33f, ox, oy);
      s.fillSmoothCircle(ox, oy, 7, GOLD);
      s.fillSmoothCircle(ox, oy, 3, (uint32_t)0x0A0716);
      P(am, r * 0.70f, x, y);
      s.drawWedgeLine(cx, cy, x, y, 3.6f, 0.8f, GOLD);
      P(am, r * 0.52f, ox, oy);
      s.fillSmoothCircle(ox, oy, 5, GOLD);
      s.fillSmoothCircle(ox, oy, 2, (uint32_t)0x0A0716);
      P(as, r * 0.78f, x, y);
      int bx, by;
      P(as + 3.1415927f, 20, bx, by);
      s.drawWideLine(bx, by, x, y, 0.9f, (uint32_t)0xF6E3A1);
      sparkle(s, x, y, 6, 0xF6E3A1);
      s.fillSmoothCircle(cx, cy, 10, GOLD);
      s.fillSmoothCircle(cx, cy, 5, (uint32_t)0x0A0716);
      s.fillSmoothCircle(cx, cy, 2, GOLD);
    }
    std::string hm = std::string(th_) + ":" + tm_;
    std::string moon = std::string("오늘 밤 달 · ") + moonName(moonPhase(days));
    if (WIDE) {
      const int x = 618;
      text(s, FONT_CLOCK, hm, x, 200, 0xF6E3A1, TD::middle_center);
      text(s, FONT_HEAD, valid ? date : wait, x, 292, GOLD, TD::middle_center);
      blendRoundRect(s, x - 120, 322, 240, 1, 0, GOLD, 120, 120);
      text(s, FONT_LABEL, moon, x, 352, mix(0xF6E3A1, 0x06040E, 0.25f), TD::middle_center);
    } else {
      text(s, FONT_TITLE, hm, W / 2, 396, 0xF6E3A1, TD::middle_center);
      text(s, FONT_LABEL, valid ? date + "  ·  " + moonName(moonPhase(days)) : wait, W / 2, 440, GOLD, TD::middle_center, 0.92f);
    }
    return;
  }

  // 하이테크
  if (valid) {
    for (int i = 0; i <= ss; i++) {
      float a = i * 0.10471976f;
      bool cur = (i == ss);
      float r0 = HUD_R - (cur ? 22 : (i % 5 == 0 ? 18 : 13)), r1 = HUD_R - 3;
      s.drawWideLine((int)(HUD_CX + sinf(a) * r0), (int)(HUD_CY - cosf(a) * r0), (int)(HUD_CX + sinf(a) * r1), (int)(HUD_CY - cosf(a) * r1),
                     cur ? 2.2f : 1.3f, cur ? WHITE : (uint32_t)CYAN);
    }
    arcAA(s, HUD_CX, HUD_CY, HUD_R - 30.f, 8, 0, clampf((mm + ss / 60.f) / 60.f, 0.004f, 1), CYAN, 0xBFF3FF, 255, 255, true);
    arcAA(s, HUD_CX, HUD_CY, HUD_R - 48.f, 6, 0, clampf(((hh % 12) + mm / 60.f) / 12.f, 0.004f, 1), AMBER, 0xFFD08A, 255, 255, true);
    for (int k = 0; k < 3; k++) arcAA(s, HUD_CX, HUD_CY, HUD_R + 9.f, 2.5f, ss / 60.f * 2 + k / 3.f, 0.12f, CYAN, CYAN, 40, 230, true);
  }
  std::string hm = std::string(th_) + ":" + tm_;
  text(s, FONT_LABEL, valid ? date : wait, HUD_CX, HUD_CY - 64, CYAN, TD::middle_center, 0.92f);
  text(s, FONT_MID, hm, HUD_CX, HUD_CY - 6, 0xE8FBFF, TD::middle_center);
  text(s, FONT_HEAD, ts_, HUD_CX, HUD_CY + 52, AMBER, TD::middle_center);
  text(s, FONT_SMALL, "SEC", HUD_CX, HUD_CY + 80, (uint32_t)0x2F8FB0, TD::middle_center);
  if (WIDE) {
    text(s, FONT_SMALL, "CLOCK ONLINE", 40, 82, CYAN, TD::middle_left);
    text(s, FONT_SMALL, "SYNC NTP", W - 40, 82, CYAN, TD::middle_right);
  }
}

}  // namespace ui
