// 시계 모양 8가지 — 시계 화면을 누르면 차례로 바뀌고, 설정 페이지에서도 고를 수 있습니다.
//   꽉 찬 숫자 / 마법 천문 / 하이테크 / 바늘 / 플립 / 네온 7세그먼트 / 한글 말하는 시계 / 달력 카드
// 모두 이 프로젝트를 위해 새로 그린 디자인입니다.
#pragma once
#include "apps.h"

namespace ui {

enum ClockStyle { CKS_DIGITAL, CKS_MAGIC, CKS_HUD, CKS_ANALOG, CKS_FLIP, CKS_NEON, CKS_HANGUL, CKS_CAL, CKS_COUNT };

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


// ---------------- 새 시계용 도우미 ----------------
inline void civilFromDays(int z, int& y, int& m, int& d) {
  z += 719468;
  int era = (z >= 0 ? z : z - 146096) / 146097;
  unsigned doe = (unsigned)(z - era * 146097);
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  y = (int)yoe + era * 400;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  unsigned mp = (5 * doy + 2) / 153;
  d = (int)(doy - (153 * mp + 2) / 5 + 1);
  m = (int)(mp < 10 ? mp + 3 : mp - 9);
  y += (m <= 2);
}
inline std::string weekdayName(int days) {
  static const char* W7[7] = {"일요일", "월요일", "화요일", "수요일", "목요일", "금요일", "토요일"};
  return W7[((days + 4) % 7 + 7) % 7];
}
static const Theme TH_NEON = {0x1A0836, 0x030108, 0xFF2BD6, 0x2BD8FF, 0xFF5CE0, 0x6CEBFF};
// 7세그먼트: 비트 a b c d e f g
static const uint8_t SEG7[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
inline void seg7(Spr& s, int x, int y, int w, int h, int t, int digit, uint32_t on, uint32_t off, bool lit) {
  const int hh = h / 2;
  struct R { int x, y, w, h; };
  const R sg[7] = {
    {x + t, y, w - 2 * t, t},                 // a
    {x + w - t, y + t, t, hh - t - t / 2},    // b
    {x + w - t, y + hh + t / 2, t, hh - t - t / 2},  // c
    {x + t, y + h - t, w - 2 * t, t},         // d
    {x, y + hh + t / 2, t, hh - t - t / 2},   // e
    {x, y + t, t, hh - t - t / 2},            // f
    {x + t, y + hh - t / 2, w - 2 * t, t},    // g
  };
  uint8_t m = (digit >= 0 && digit <= 9 && lit) ? SEG7[digit] : 0;
  for (int i = 0; i < 7; i++) {
    bool isOn = (m >> i) & 1;
    if (isOn) {
      blendRoundRect(s, sg[i].x - 5, sg[i].y - 5, sg[i].w + 10, sg[i].h + 10, t / 2 + 4, on, 46, 46);
      s.fillSmoothRoundRect(sg[i].x, sg[i].y, sg[i].w, sg[i].h, t / 2, on);
    } else {
      blendRoundRect(s, sg[i].x, sg[i].y, sg[i].w, sg[i].h, t / 2, off, 30, 30);
    }
  }
}
inline float digitScale(Spr& s, const uint8_t* f, int maxW, int maxH) {
  int w = textW(s, f, "0");
  if (w < 1) return 1.f;
  float sc = (float)maxW / (float)w;
  return sc > 1.5f ? 1.5f : sc;
}
inline std::string hangulHour(int h12) {
  static const char* H[12] = {"열두", "한", "두", "세", "네", "다섯", "여섯", "일곱", "여덟", "아홉", "열", "열한"};
  return std::string(H[h12 % 12]) + " 시";
}
inline std::string hangulMinute(int m) {
  static const char* TENS[6] = {"", "십", "이십", "삼십", "사십", "오십"};
  static const char* ONES[10] = {"", "일", "이", "삼", "사", "오", "육", "칠", "팔", "구"};
  if (m == 0) return "정각";
  return std::string(TENS[(m / 10) % 6]) + ONES[m % 10] + " 분";
}

// ============================================================ 바탕 (모양이 바뀔 때 한 번)
inline void renderClockStyleBase(Spr& s, int style, int wday, int days) {
  if (style == CKS_FLIP || style == CKS_CAL || style == CKS_HANGUL) {
    drawBackground(s, themeFor(wday), 7500u + style);
    homeButton(s);
    return;
  }
  if (style == CKS_NEON) {
    drawBackground(s, TH_NEON, 7600u);
    homeButton(s);
    return;
  }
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

  if (style == CKS_FLIP) {
    const Theme& th = themeFor(wday);
    const uint8_t* f = bigFont();
    const int h12 = valid ? ((hh % 12) == 0 ? 12 : hh % 12) : 0;
    const char dg[4] = {(char)('0' + h12 / 10), (char)('0' + h12 % 10), (char)('0' + mm / 10 % 10), (char)('0' + mm % 10)};
    const int cw = WIDE ? 150 : 98, ch = WIDE ? 250 : 190, gap = WIDE ? 14 : 8, colon = WIDE ? 56 : 30;
    const int total = cw * 4 + gap * 2 + colon;
    int x0 = (W - total) / 2;
    const int cy = WIDE ? 206 : 190;
    const int top = cy - ch / 2;
    float sc = digitScale(s, f, cw * 78 / 100, ch);
    for (int k = 0; k < 4; k++) {
      int x = x0 + (k < 2 ? k * (cw + gap) : cw * 2 + gap + colon + (k - 2) * (cw + gap));
      s.fillSmoothRoundRect(x, top, cw, ch, 16, (uint32_t)0x1D1B26);
      blendRoundRect(s, x, top, cw, ch / 2, 16, WHITE, 26, 8);
      if (valid) {
        char t[2] = {dg[k], 0};
        text(s, f, t, x + cw / 2, cy, WHITE, TD::middle_center, sc);
      } else text(s, f, "-", x + cw / 2, cy, WHITE, TD::middle_center, sc);
      s.fillRect(x, cy - 2, cw, 4, (uint32_t)0x08070C);          // 가운데 접히는 선
      s.fillSmoothCircle(x + 6, cy, 4, (uint32_t)0x08070C);
      s.fillSmoothCircle(x + cw - 6, cy, 4, (uint32_t)0x08070C);
    }
    const int dx = x0 + cw * 2 + gap + colon / 2;
    const uint32_t dc = (ss & 1) ? WHITE : mix(WHITE, th.bottom, 0.5f);
    s.fillSmoothCircle(dx, cy - ch / 10, WIDE ? 8 : 6, dc);
    s.fillSmoothCircle(dx, cy + ch / 10, WIDE ? 8 : 6, dc);
    text(s, FONT_HEAD, valid ? (hh < 12 ? "오전" : "오후") : "", x0 + 4, top + ch + 30, th.accent2, TD::middle_left);
    text(s, FONT_HEAD, valid ? date : wait, W - x0 - 4, top + ch + 30, WHITE, TD::middle_right, 0.9f);
    return;
  }
  if (style == CKS_NEON) {
    const int dw = WIDE ? 118 : 82, dh = WIDE ? 230 : 160, t = WIDE ? 20 : 14, gap = WIDE ? 20 : 12, colon = WIDE ? 44 : 30;
    const int total = dw * 4 + gap * 2 + colon;
    const int x0 = (W - total) / 2, y0 = WIDE ? 90 : 96;
    const int dig[4] = {hh / 10 % 10, hh % 10, mm / 10 % 10, mm % 10};
    for (int k = 0; k < 4; k++) {
      int x = x0 + (k < 2 ? k * (dw + gap) : dw * 2 + gap + colon + (k - 2) * (dw + gap));
      seg7(s, x, y0, dw, dh, t, dig[k], k < 2 ? 0xFF5CE0 : 0x6CEBFF, k < 2 ? 0x7A1A66 : 0x1A5A70, valid);
    }
    const int dx = x0 + dw * 2 + gap + colon / 2;
    if (valid && (ss & 1)) {
      for (int dy : {y0 + dh * 32 / 100, y0 + dh * 68 / 100}) {
        blendRoundRect(s, dx - t, dy - t, t * 2, t * 2, t, 0xFFE76C, 60, 60);
        s.fillSmoothCircle(dx, dy, t / 2, (uint32_t)0xFFE76C);
      }
    }
    text(s, FONT_HEAD, valid ? date : wait, W / 2, y0 + dh + (WIDE ? 40 : 44), 0xFFD0F6, TD::middle_center, 0.9f);
    const int bx = WIDE ? 120 : 50, bw = W - bx * 2, by = H - 26;
    blendRoundRect(s, bx, by, bw, 8, 4, WHITE, 36, 36);
    int fw = valid ? (bw * (ss + 1)) / 60 : 0;
    if (fw >= 8) s.fillSmoothRoundRect(bx, by, fw, 8, 4, (uint32_t)0x6CEBFF);
    return;
  }
  if (style == CKS_HANGUL) {
    const Theme& th = themeFor(wday);
    if (!valid) { text(s, FONT_HEAD, wait, W / 2, H / 2, WHITE, TD::middle_center); return; }
    int h12 = hh % 12;
    std::string ap = hh < 12 ? "오전" : "오후", h = hangulHour(h12), m = hangulMinute(mm);
    const float sc = WIDE ? 1.9f : 1.45f;
    const int cx = W / 2;
    text(s, FONT_HEAD, ap, cx, WIDE ? 96 : 100, th.accent2, TD::middle_center, WIDE ? 1.2f : 1.0f);
    text(s, FONT_TITLE, h, cx, WIDE ? 214 : 190, WHITE, TD::middle_center, sc);
    text(s, FONT_TITLE, m, cx, WIDE ? 330 : 290, th.accent, TD::middle_center, sc);
    text(s, FONT_HEAD, date, cx, WIDE ? 432 : 410, mix(WHITE, th.bottom, 0.15f), TD::middle_center, 0.9f);
    int fw = (W - 100) * (ss + 1) / 60;
    s.fillSmoothRoundRect(50, H - 20, fw > 8 ? fw : 8, 6, 3, th.accent2);
    return;
  }
  if (style == CKS_CAL) {
    const Theme& th = themeFor(wday);
    int y, mo, d;
    civilFromDays(days, y, mo, d);
    const uint8_t* f = bigFont();
    const int cw = WIDE ? 330 : 330, ch = WIDE ? 380 : 296;
    const int cx0 = WIDE ? 70 : (W - cw) / 2, cy0 = WIDE ? 50 : 52;
    blendRoundRect(s, cx0 + 4, cy0 + 10, cw, ch, 26, 0x000000, 70, 70);
    s.fillSmoothRoundRect(cx0, cy0, cw, ch, 26, (uint32_t)0xFFFDF8);
    s.fillSmoothRoundRect(cx0, cy0, cw, 78, 26, th.bottom);
    s.fillRect(cx0, cy0 + 40, cw, 38, th.bottom);
    char mbuf[16];
    snprintf(mbuf, sizeof mbuf, "%d월", mo);
    text(s, FONT_HEAD, mbuf, cx0 + cw / 2, cy0 + 40, WHITE, TD::middle_center);
    s.fillSmoothCircle(cx0 + 50, cy0 + 12, 7, (uint32_t)0xFFFDF8);
    s.fillSmoothCircle(cx0 + cw - 50, cy0 + 12, 7, (uint32_t)0xFFFDF8);
    char dbuf[8];
    snprintf(dbuf, sizeof dbuf, "%d", d);
    float sc = digitScale(s, f, cw * 36 / 100, ch);
    text(s, f, dbuf, cx0 + cw / 2, cy0 + 78 + (ch - 78) * 38 / 100, th.bottom, TD::middle_center, sc);
    text(s, FONT_HEAD, weekdayName(days), cx0 + cw / 2, cy0 + ch - 66, th.accent == WHITE ? th.bottom : mix(th.bottom, th.accent, 0.1f), TD::middle_center);
    snprintf(mbuf, sizeof mbuf, "%s:%s", th_, tm_);
    if (WIDE) {
      text(s, FONT_CLOCK, mbuf, 590, 220, WHITE, TD::middle_center);
      text(s, FONT_HEAD, valid ? date : wait, 590, 320, th.accent2, TD::middle_center, 0.9f);
      int fw = 260 * (ss + 1) / 60;
      blendRoundRect(s, 460, 372, 260, 8, 4, WHITE, 40, 40);
      s.fillSmoothRoundRect(460, 372, fw > 8 ? fw : 8, 8, 4, th.accent2);
    } else {
      text(s, FONT_MID, valid ? mbuf : "--:--", cx0 + cw / 2, cy0 + ch + 44, WHITE, TD::middle_center);
      text(s, FONT_LABEL, valid ? date : wait, W / 2, cy0 + ch + 88, th.accent2, TD::middle_center, 0.9f);
    }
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
