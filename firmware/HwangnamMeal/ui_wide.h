// 화면 렌더링 (LovyanGFX 스프라이트에 직접 그림) — 보드/PC 미리보기 공용
#pragma once
#include <LovyanGFX.hpp>
#include <string>
#include <vector>
#include <cmath>
#include <cstring>
#include <cstdio>
#include "model.h"
#include "fonts_gen.h"

namespace ui {

static constexpr int W = 800, H = 480;
using Spr = LGFX_Sprite;
using TD = lgfx::textdatum_t;

// ============================================================ 색상/픽셀
struct RGB { int r, g, b; };
static inline RGB rgb(uint32_t c) { return {(int)((c >> 16) & 255), (int)((c >> 8) & 255), (int)(c & 255)}; }
static inline uint32_t hex(int r, int g, int b) {
  r = r < 0 ? 0 : (r > 255 ? 255 : r); g = g < 0 ? 0 : (g > 255 ? 255 : g); b = b < 0 ? 0 : (b > 255 ? 255 : b);
  return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}
static inline uint32_t mix(uint32_t a, uint32_t b, float t) {
  RGB x = rgb(a), y = rgb(b);
  return hex((int)(x.r + (y.r - x.r) * t), (int)(x.g + (y.g - x.g) * t), (int)(x.b + (y.b - x.b) * t));
}
static constexpr uint32_t WHITE = 0xFFFFFFu;

static bool g_swap = true;  // 16bit 스프라이트 버퍼 바이트 순서
static inline uint16_t pack(int r, int g, int b) {
  uint16_t c = (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
  return g_swap ? (uint16_t)((c >> 8) | (c << 8)) : c;
}
static inline void unpack(uint16_t v, int& r, int& g, int& b) {
  if (g_swap) v = (uint16_t)((v >> 8) | (v << 8));
  r = (v >> 8) & 0xF8; r |= r >> 5;
  g = (v >> 3) & 0xFC; g |= g >> 6;
  b = (v << 3) & 0xF8; b |= b >> 5;
}
static inline void blendPx(uint16_t& p, int R, int G, int B, int a) {
  if (a <= 0) return;
  if (a >= 255) { p = pack(R, G, B); return; }
  int r, g, b; unpack(p, r, g, b);
  r += ((R - r) * a) >> 8; g += ((G - g) * a) >> 8; b += ((B - b) * a) >> 8;
  p = pack(r, g, b);
}
static inline uint16_t* px(Spr& s) { return (uint16_t*)s.getBuffer(); }
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

inline void detectByteOrder(Spr& s) {
  uint16_t save = px(s)[0];
  s.drawPixel(0, 0, (uint32_t)0xFF0000u);
  g_swap = (px(s)[0] == 0x00F8);
  px(s)[0] = save;
}

// ============================================================ 테마
struct Theme { uint32_t top, bottom, glowA, glowB, accent, accent2; };
inline int& themeSel() { static int v = -1; return v; }  // -1: 요일마다 자동, 0~11: 고정 테마
inline int& decoSel() { static int v = 1; return v; }     // 0 없음, 1 하트·거품, 2 별빛
static constexpr int THEME_N = 12;
inline const Theme& themeFor(int wday) {
  static const Theme T[THEME_N] = {
    {0x9A86F5, 0x5A47B0, 0xFFB8F2, 0x86E4FF, 0xFFE0F7, 0xFFF3B0},  // 0 일 라벤더
    {0xFF86B5, 0xC24A8C, 0xFFE3A8, 0xFFA3DB, 0xFFF1C8, 0xFFF8DC},  // 1 월 딸기우유
    {0xFFA573, 0xD0594A, 0xFFE8A6, 0xFF8FB5, 0xFFF2BE, 0xFFFBD6},  // 2 화 복숭아
    {0x4AD6BA, 0x2A8C9B, 0xD2FFE6, 0xA3EAFF, 0xEBFFD3, 0xFFFFDA},  // 3 수 민트
    {0x6DBBFF, 0x5069D2, 0xC4F2FF, 0xDEC0FF, 0xFFF5BE, 0xE6FAFF},  // 4 목 하늘
    {0xBC84FF, 0x8445BE, 0xFFA3E6, 0xA3DEFF, 0xFFE3F8, 0xFFF2B0},  // 5 금 포도
    {0xFFB04A, 0xD06475, 0xFFF2A8, 0xFFA3D0, 0xFFFBD6, 0xFFFFE6},  // 6 토 레모네이드
    {0x1B2A6B, 0x070B24, 0x5B6CFF, 0xB06BFF, 0x8EA2FF, 0xD6C2FF},  // 7 밤하늘
    {0x3FA56B, 0x14503C, 0xA8F0B8, 0xE0F77A, 0xEAFFD0, 0xF7FFDC},  // 8 숲속
    {0xD1966F, 0x7A4334, 0xFFDDB0, 0xF7B3C2, 0xFFF3DE, 0xFFF9EC},  // 9 초코우유
    {0x7B8396, 0x2F3342, 0xD0D8E8, 0xA2ADC6, 0xFFFFFF, 0xEAF0FA},  // 10 회색
    {0x25A0D8, 0x0F4F96, 0xA3F2FF, 0x86CDFF, 0xFFF4B8, 0xDBF8FF},  // 11 바다
  };
  int i = themeSel();
  if (i < 0 || i >= THEME_N) i = ((wday % 7) + 7) % 7;
  return T[i];
}

// ============================================================ 폰트
inline void useFont(Spr& s, const uint8_t* f) {
  struct Slot { Spr* s; const uint8_t* f; };
  static Slot slots[24];
  static int n = 0;
  for (int i = 0; i < n; i++) {
    if (slots[i].s == &s) {
      if (slots[i].f != f) { s.loadFont(f); slots[i].f = f; }
      return;
    }
  }
  s.loadFont(f);
  if (n < 24) slots[n++] = {&s, f};
}
inline int textW(Spr& s, const uint8_t* f, const std::string& t, float scale = 1.f) {
  useFont(s, f);
  s.setTextSize(scale);
  int w = s.textWidth(t.c_str());
  s.setTextSize(1);
  return w;
}
inline void text(Spr& s, const uint8_t* f, const std::string& t, int x, int y, uint32_t color, TD datum, float scale = 1.f) {
  useFont(s, f);
  s.setTextSize(scale);
  s.setTextDatum(datum);
  s.setTextColor(color);
  s.drawString(t.c_str(), x, y);
  s.setTextSize(1);
}
inline void popUtf8(std::string& s) {
  while (!s.empty() && (((unsigned char)s.back()) & 0xC0) == 0x80) s.pop_back();
  if (!s.empty()) s.pop_back();
}
// 폭에 맞게 축소 → 그래도 넘치면 말줄임
inline float fitText(Spr& s, const uint8_t* f, std::string& t, int maxW, float minScale) {
  int w = textW(s, f, t);
  if (w <= maxW) return 1.f;
  float sc = (float)maxW / (float)w;
  if (sc >= minScale) return sc;
  sc = minScale;
  while (t.size() > 3 && textW(s, f, t + "…", sc) > maxW) popUtf8(t);
  t += "…";
  return sc;
}

// ============================================================ 도형 (안티앨리어싱 + 반투명)
static inline float sdRoundRect(float px_, float py_, float cx, float cy, float hw, float hh, float r) {
  float qx = fabsf(px_ - cx) - (hw - r), qy = fabsf(py_ - cy) - (hh - r);
  if (qx <= 0 && qy <= 0) return (qx > qy ? qx : qy) - r;
  float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
  return sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0.f) - r;
}

// 반투명 둥근 사각형 (세로 그라데이션 알파)
inline void blendRoundRect(Spr& s, int x, int y, int w, int h, int r, uint32_t color, int aTop, int aBot) {
  RGB c = rgb(color);
  uint16_t* b = px(s);
  float cx = x + w * 0.5f, cy = y + h * 0.5f;
  for (int yy = (y < 0 ? 0 : y); yy < y + h && yy < H; yy++) {
    int a = aTop + (aBot - aTop) * (yy - y) / (h > 1 ? h - 1 : 1);
    bool band = (yy < y + r) || (yy >= y + h - r);
    for (int xx = (x < 0 ? 0 : x); xx < x + w && xx < W; xx++) {
      int aa = a;
      if (band || xx < x + r || xx >= x + w - r) {
        float cov = clampf(0.5f - sdRoundRect(xx + 0.5f, yy + 0.5f, cx, cy, w * 0.5f, h * 0.5f, (float)r), 0, 1);
        if (cov <= 0) continue;
        aa = (int)(a * cov);
      }
      blendPx(b[yy * W + xx], c.r, c.g, c.b, aa);
    }
  }
}
// 1px 안티앨리어싱 테두리
inline void strokeRoundRect(Spr& s, int x, int y, int w, int h, int r, uint32_t color, int aTop, int aBot, float t = 1.2f) {
  RGB c = rgb(color);
  uint16_t* b = px(s);
  float cx = x + w * 0.5f, cy = y + h * 0.5f;
  for (int yy = (y < 0 ? 0 : y); yy < y + h && yy < H; yy++) {
    int a = aTop + (aBot - aTop) * (yy - y) / (h > 1 ? h - 1 : 1);
    bool edgeRow = (yy < y + r + 2) || (yy >= y + h - r - 2);
    for (int xx = (x < 0 ? 0 : x); xx < x + w && xx < W; xx++) {
      if (!edgeRow && xx > x + 2 && xx < x + w - 3) { xx = x + w - 4; continue; }
      float d = sdRoundRect(xx + 0.5f, yy + 0.5f, cx, cy, w * 0.5f, h * 0.5f, (float)r);
      float cov = clampf(0.5f - d, 0, 1) - clampf(0.5f - (d + t), 0, 1);
      if (cov <= 0) continue;
      blendPx(b[yy * W + xx], c.r, c.g, c.b, (int)(a * cov));
    }
  }
}
// 부드러운 그림자
inline void softShadow(Spr& s, int x, int y, int w, int h, int r, int blur, int alpha) {
  uint16_t* b = px(s);
  float cx = x + w * 0.5f, cy = y + h * 0.5f;
  for (int yy = y - blur; yy < y + h + blur; yy++) {
    if (yy < 0 || yy >= H) continue;
    for (int xx = x - blur; xx < x + w + blur; xx++) {
      if (xx < 0 || xx >= W) continue;
      float d = sdRoundRect(xx + 0.5f, yy + 0.5f, cx, cy, w * 0.5f, h * 0.5f, (float)r);
      float t = clampf(0.5f - d / blur, 0, 1);
      if (t <= 0) continue;
      blendPx(b[yy * W + xx], 0, 0, 0, (int)(alpha * t * t));
    }
  }
}
// 유리 카드
inline void glassCard(Spr& s, int x, int y, int w, int h, int r) {
  softShadow(s, x, y + 10, w, h, r, 26, 90);
  blendRoundRect(s, x, y, w, h, r, WHITE, 40, 18);
  strokeRoundRect(s, x, y, w, h, r, WHITE, 110, 30);
}

// 원호(시계방향, 12시 = 0) — 둥근 끝, 색/알파 그라데이션
inline void arcAA(Spr& s, int cx, int cy, float radius, float thick, float start, float sweep,
                  uint32_t c0, uint32_t c1, int a0, int a1, bool caps = true) {
  if (sweep <= 0.0005f) return;
  if (sweep > 1) sweep = 1;
  RGB A = rgb(c0), B = rgb(c1);
  uint16_t* b = px(s);
  const float TAU = 6.2831853f;
  float hw = thick * 0.5f;
  int R = (int)(radius + hw + 2);
  float sa = start * TAU, ea = (start + sweep) * TAU;
  float sx = cx + 0.5f + sinf(sa) * radius, sy = cy + 0.5f - cosf(sa) * radius;
  float ex = cx + 0.5f + sinf(ea) * radius, ey = cy + 0.5f - cosf(ea) * radius;
  for (int yy = cy - R; yy <= cy + R; yy++) {
    if (yy < 0 || yy >= H) continue;
    for (int xx = cx - R; xx <= cx + R; xx++) {
      if (xx < 0 || xx >= W) continue;
      float dx = xx + 0.5f - (cx + 0.5f), dy = yy + 0.5f - (cy + 0.5f);
      float d = sqrtf(dx * dx + dy * dy);
      if (fabsf(d - radius) > hw + 1.5f) continue;  // 고리 밖은 건너뜀
      float rc = clampf(hw + 0.5f - fabsf(d - radius), 0, 1);
      float ang = atan2f(dx, -dy);
      if (ang < 0) ang += TAU;
      float rel = ang / TAU - start;
      rel -= floorf(rel);
      float cov = 0, u = 0;
      if (rel <= sweep && rc > 0) { cov = rc; u = rel / sweep; }
      if (caps && sweep < 1) {
        float ds = sqrtf((xx + 0.5f - sx) * (xx + 0.5f - sx) + (yy + 0.5f - sy) * (yy + 0.5f - sy));
        float de = sqrtf((xx + 0.5f - ex) * (xx + 0.5f - ex) + (yy + 0.5f - ey) * (yy + 0.5f - ey));
        float cs = clampf(hw + 0.5f - ds, 0, 1), ce = clampf(hw + 0.5f - de, 0, 1);
        if (cs > cov) { cov = cs; u = 0; }
        if (ce > cov) { cov = ce; u = 1; }
      }
      if (cov <= 0) continue;
      int a = (int)((a0 + (a1 - a0) * u) * cov);
      blendPx(b[yy * W + xx], (int)(A.r + (B.r - A.r) * u), (int)(A.g + (B.g - A.g) * u), (int)(A.b + (B.b - A.b) * u), a);
    }
  }
}
// 방사형 빛 번짐
inline void glow(Spr& s, int cx, int cy, float radius, uint32_t color, int alpha) {
  RGB c = rgb(color);
  uint16_t* b = px(s);
  int R = (int)radius + 1;
  for (int yy = cy - R; yy <= cy + R; yy++) {
    if (yy < 0 || yy >= H) continue;
    for (int xx = cx - R; xx <= cx + R; xx++) {
      if (xx < 0 || xx >= W) continue;
      float dx = (float)(xx - cx), dy = (float)(yy - cy);
      float t = 1.f - (dx * dx + dy * dy) / (radius * radius);
      if (t <= 0) continue;
      blendPx(b[yy * W + xx], c.r, c.g, c.b, (int)(alpha * t * t));
    }
  }
}

// ============================================================ 배경 (그라데이션 + 빛 + 별 + 디더링)
inline void drawBackground(Spr& s, const Theme& th, uint32_t seed) {
  static const int8_t bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
  RGB T = rgb(th.top), B = rgb(th.bottom), GA = rgb(th.glowA), GB = rgb(th.glowB);
  uint16_t* b = px(s);
  // 배경(그라데이션+빛무리)은 계산이 무거워 화면을 다시 그릴 때마다 지연이 생김 → 같은 색이면 저장해 둔 것을 복사
  static uint16_t* bgSlot[2] = {nullptr, nullptr};
  static uint32_t bgKey[2][5] = {{0}};
  static int bgNext = 0;
  const uint32_t key[5] = {th.top, th.bottom, th.glowA, th.glowB, (uint32_t)g_swap};
  const size_t bgBytes = (size_t)W * H * 2;
  bool bgHit = false;
  for (int i = 0; i < 2 && !bgHit; i++)
    if (bgSlot[i] && memcmp(bgKey[i], key, sizeof key) == 0) { memcpy(b, bgSlot[i], bgBytes); bgHit = true; }
  if (!bgHit) {
  const float ax = W - 90, ay = 10, ar2 = 420.f * 420.f;
  const float bx = 40, by = H + 30, br2 = 460.f * 460.f;
  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      float t = y * 0.82f / H + x * 0.18f / W;
      t = t * t * (3 - 2 * t);
      float r = T.r + (B.r - T.r) * t, g = T.g + (B.g - T.g) * t, bl = T.b + (B.b - T.b) * t;
      float dx = x - ax, dy = y - ay;
      float ia = 1.f - (dx * dx + dy * dy) / ar2;
      if (ia > 0) { ia = ia * ia * 0.34f; r += (GA.r - r) * ia; g += (GA.g - g) * ia; bl += (GA.b - bl) * ia; }
      dx = x - bx; dy = y - by;
      float ib = 1.f - (dx * dx + dy * dy) / br2;
      if (ib > 0) { ib = ib * ib * 0.30f; r += (GB.r - r) * ib; g += (GB.g - g) * ib; bl += (GB.b - bl) * ib; }
      int d = bayer[((y & 3) << 2) | (x & 3)];
      int R = (int)r + ((d * 8) >> 4) - 4, G = (int)g + ((d * 4) >> 4) - 2, Bb = (int)bl + ((d * 8) >> 4) - 4;
      R = R < 0 ? 0 : (R > 255 ? 255 : R); G = G < 0 ? 0 : (G > 255 ? 255 : G); Bb = Bb < 0 ? 0 : (Bb > 255 ? 255 : Bb);
      b[y * W + x] = pack(R, G, Bb);
    }
  }
  int slot = bgNext;
  bgNext ^= 1;
#ifdef ARDUINO
  if (!bgSlot[slot]) bgSlot[slot] = (uint16_t*)ps_malloc(bgBytes);
#else
  if (!bgSlot[slot]) bgSlot[slot] = (uint16_t*)malloc(bgBytes);
#endif
  if (bgSlot[slot]) { memcpy(bgSlot[slot], b, bgBytes); memcpy(bgKey[slot], key, sizeof key); }
  }
  const int deco = decoSel();
  if (deco == 2) {  // 반짝이는 별
    uint32_t st2 = seed * 2654435761u + 12345u;
    auto rnd2 = [&]() { st2 = st2 * 1664525u + 1013904223u; return st2 >> 8; };
    for (int i = 0; i < 46; i++) {
      int x = (int)(rnd2() % W), y = (int)(rnd2() % H);
      int a = 60 + (int)(rnd2() % 150);
      if (rnd2() % 7 == 0) glow(s, x, y, 5.5f, WHITE, a / 2);
      blendPx(b[y * W + x], 255, 255, 255, a);
    }
  }
  if (deco != 1) return;
  // 귀여운 장식: 몽글몽글 거품, 하트, 반짝이
  uint32_t st = seed * 2654435761u + 12345u;
  auto rnd = [&]() { st = st * 1664525u + 1013904223u; return st >> 8; };
  for (int i = 0; i < 9; i++) {  // 거품
    int x = (int)(rnd() % W), y = (int)(rnd() % H), r = 8 + (int)(rnd() % 26);
    glow(s, x, y, (float)r * 1.5f, WHITE, 26);
    for (int a = 0; a < 40; a++) {
      float an = a * 0.15708f;
      int px0 = x + (int)(cosf(an) * r), py0 = y + (int)(sinf(an) * r);
      if (px0 >= 0 && py0 >= 0 && px0 < W && py0 < H) blendPx(b[py0 * W + px0], 255, 255, 255, 70);
    }
    int hx = x - r / 3, hy = y - r / 3;
    if (hx >= 0 && hy >= 0 && hx < W && hy < H) glow(s, hx, hy, (float)r * 0.35f, WHITE, 60);
  }
  for (int i = 0; i < 9; i++) {  // 하트와 반짝이(별)
    int cx = 10 + (int)(rnd() % (W - 20)), cy = 10 + (int)(rnd() % (H - 20));
    int sz = 7 + (int)(rnd() % 9), alpha = 55 + (int)(rnd() % 80);
    bool heart = (i % 2) == 0;
    for (int yy = -sz; yy <= sz; yy++) for (int xx = -sz; xx <= sz; xx++) {
      float fx = (float)xx / sz, fy = (float)yy / sz;
      bool in;
      if (heart) { float hx = fx * 1.25f, hy = -fy * 1.25f + 0.2f; float q = hx * hx + hy * hy - 1; in = q * q * q - hx * hx * hy * hy * hy <= 0; }
      else in = sqrtf(fabsf(fx)) + sqrtf(fabsf(fy)) <= 1.f;
      int X = cx + xx, Y = cy + yy;
      if (in && X >= 0 && Y >= 0 && X < W && Y < H) blendPx(b[Y * W + X], 255, 255, 255, alpha);
    }
  }
}

// ============================================================ 음식 아이콘
inline uint32_t catColor(FoodCat c) {
  switch (c) {
    case CAT_RICE: return 0xF2B84B;
    case CAT_SOUP: return 0xFF8A5B;
    case CAT_NOODLE: return 0xF5A25D;
    case CAT_KIMCHI: return 0xF0525B;
    case CAT_MEAT: return 0xC9784A;
    case CAT_FISH: return 0x4FA3F7;
    case CAT_VEG: return 0x3CC47C;
    case CAT_FRUIT: return 0xFF9F1C;
    case CAT_MILK: return 0x5BB8F5;
    case CAT_DESSERT: return 0xF77FBE;
    default: return 0x8C8FF7;
  }
}
inline void foodIcon(Spr& s, FoodCat cat, int cx, int cy, int r) {
  uint32_t bg = catColor(cat);
  glow(s, cx, cy, r * 1.9f, bg, 70);
  s.fillSmoothCircle(cx, cy, r, bg);
  s.fillSmoothCircle(cx - r / 4, cy - r / 4, r * 5 / 8, mix(bg, WHITE, 0.18f));
  s.fillSmoothCircle(cx, cy, r - 2, bg);
  const uint32_t w = WHITE;
  float k = r / 15.f;  // 기준 반지름 15
  auto X = [&](float v) { return (int)(cx + v * k); };
  auto Y = [&](float v) { return (int)(cy + v * k); };
  auto L = [&](float x0, float y0, float x1, float y1, float th, uint32_t c) {
    s.drawWideLine(X(x0), Y(y0), X(x1), Y(y1), th * k, c);
  };
  switch (cat) {
    case CAT_RICE:
      s.fillSmoothCircle(X(0), Y(1), (int)(7 * k), (uint32_t)0xFFF7E6);
      s.fillArc(X(0), Y(1), 0, (int)(10 * k), 0, 180, w);
      L(-10, 1, 10, 1, 1.0f, w);
      L(4, -9, 10, -3, 0.9f, w);
      break;
    case CAT_SOUP:
      s.fillArc(X(0), Y(2), 0, (int)(10 * k), 0, 180, w);
      L(-11, 2, 11, 2, 1.0f, w);
      L(-4, -1, -2, -5, 0.9f, w); L(-2, -5, -4, -9, 0.9f, w);
      L(3, -1, 5, -5, 0.9f, w); L(5, -5, 3, -9, 0.9f, w);
      break;
    case CAT_NOODLE:
      s.fillArc(X(0), Y(3), 0, (int)(10 * k), 0, 180, w);
      L(-11, 3, 11, 3, 1.0f, w);
      L(-3, 1, 3, -10, 0.9f, w); L(1, 1, 8, -9, 0.9f, w);
      L(-6, -1, -3, -4, 0.8f, w);
      break;
    case CAT_KIMCHI:
      s.drawWedgeLine(X(-7), Y(7), X(5), Y(-4), 1.2f * k, 3.6f * k, w);
      L(5, -4, 8, -8, 1.0f, (uint32_t)0xD9FFE0);
      L(5, -4, 9, -3, 0.9f, (uint32_t)0xD9FFE0);
      break;
    case CAT_MEAT:
      s.fillSmoothCircle(X(-2), Y(-2), (int)(7 * k), w);
      L(2, 2, 7, 7, 1.6f, w);
      s.fillSmoothCircle(X(9), Y(6), (int)(2.2f * k), w);
      s.fillSmoothCircle(X(6), Y(9), (int)(2.2f * k), w);
      break;
    case CAT_FISH:
      s.fillEllipse(X(-2), Y(0), (int)(8 * k), (int)(5 * k), w);
      s.fillTriangle(X(4), Y(0), X(10), Y(-6), X(10), Y(6), w);
      s.fillSmoothCircle(X(-6), Y(-1), (int)(1.3f * k), bg);
      break;
    case CAT_VEG:
      s.drawWedgeLine(X(-7), Y(7), X(0), Y(0), 1.0f * k, 5.0f * k, w);
      s.drawWedgeLine(X(7), Y(-7), X(0), Y(0), 1.0f * k, 5.0f * k, w);
      L(-6, 6, 5, -5, 0.6f, bg);
      break;
    case CAT_FRUIT:
      s.fillSmoothCircle(X(0), Y(2), (int)(8 * k), w);
      L(0, -5, 1, -9, 0.8f, (uint32_t)0x7A4A2A);
      s.drawWedgeLine(X(1), Y(-7), X(7), Y(-9), 2.2f * k, 0.6f * k, (uint32_t)0xC9FFCF);
      break;
    case CAT_MILK:
      s.fillRect(X(-6), Y(-3), (int)(12 * k), (int)(12 * k), w);
      s.fillTriangle(X(-6), Y(-3), X(6), Y(-3), X(0), Y(-9), w);
      s.fillRect(X(-2), Y(-11), (int)(4 * k) + 1, (int)(3 * k), w);
      s.fillRect(X(-4), Y(1), (int)(8 * k), (int)(3 * k), bg);
      break;
    case CAT_DESSERT:
      s.fillTriangle(X(-7), Y(1), X(7), Y(1), X(4), Y(9), w);
      s.fillTriangle(X(-7), Y(1), X(4), Y(9), X(-4), Y(9), w);
      s.fillSmoothCircle(X(0), Y(0), (int)(7 * k), (uint32_t)0xFFE3F1);
      s.fillSmoothCircle(X(0), Y(-8), (int)(2.4f * k), (uint32_t)0xFF4D6D);
      break;
    default:
      L(-5, -9, -5, 9, 0.9f, w);
      L(-8, -9, -8, -3, 0.7f, w); L(-2, -9, -2, -3, 0.7f, w);
      L(-8, -3, -2, -3, 0.8f, w);
      s.fillEllipse(X(5), Y(-5), (int)(3.5f * k), (int)(5 * k), w);
      L(5, -1, 5, 9, 0.9f, w);
      break;
  }
}

// ============================================================ 공통 요소
inline std::string dateTitle(const Meal& m) {
  char t[48];
  snprintf(t, sizeof t, "%d월 %d일 %s요일", m.m, m.d, weekdayName(m.wday));
  return t;
}
inline std::string relLabel(int diff) {
  if (diff == 0) return "오늘";
  if (diff == 1) return "내일";
  if (diff == 2) return "모레";
  if (diff < 0) return "지난 급식";
  return std::to_string(diff) + "일 뒤";
}
inline int pill(Spr& s, int x, int cy, const std::string& t, uint32_t fill, int fillA, uint32_t tc) {
  int w = textW(s, FONT_SMALL, t) + 22, h = 26;
  if (fillA >= 255) s.fillSmoothRoundRect(x, cy - h / 2, w, h, h / 2, fill);
  else blendRoundRect(s, x, cy - h / 2, w, h, h / 2, fill, fillA, fillA);
  text(s, FONT_SMALL, t, x + w / 2, cy + 1, tc, TD::middle_center);
  return w;
}
inline void pageDots(Spr& s, int cx, int cy, int idx, int n, const Theme& th) {
  if (n <= 1) return;
  const int gap = 8, dot = 8, act = 24;
  int total = (n - 1) * (dot + gap) + act;
  int x = cx - total / 2;
  for (int i = 0; i < n; i++) {
    if (i == idx) { s.fillSmoothRoundRect(x, cy - 4, act, 8, 4, th.accent); x += act + gap; }
    else { blendRoundRect(s, x, cy - 4, dot, 8, 4, WHITE, 90, 90); x += dot + gap; }
  }
}

// ============================================================ 급식 화면 레이아웃
struct RowLayout { int top, rowH, n; float scale; int iconR; };
static constexpr int CARD_X = 312, CARD_Y = 24, CARD_W = 464, CARD_H = 432;      // 메뉴 카드(오른쪽)
static constexpr int RING_CX = 164, RING_CY = 250, RING_R = 78, RING_T = 14;      // 칼로리 고리(왼쪽)
static constexpr int CLOCK_X = 20, CLOCK_Y = 404, CLOCK_W = 150, CLOCK_H = 56;    // 작은 시계 영역
static constexpr int BIGCLOCK_X = 20, BIGCLOCK_Y = 110, BIGCLOCK_W = 384, BIGCLOCK_H = 130, BIGCLOCK_CX = 212;
static constexpr int SPIN_CX = 400, SPIN_CY = 190, SPIN_R = 44;

inline RowLayout rowLayout(int n) {
  RowLayout L;
  L.n = n < 1 ? 1 : n;
  int avail = CARD_H - 24;
  L.rowH = avail / L.n;
  if (L.rowH > 50) L.rowH = 50;
  L.top = CARD_Y + (CARD_H - L.rowH * L.n) / 2;
  L.scale = L.rowH >= 34 ? 1.f : (L.rowH >= 30 ? 0.9f : (L.rowH >= 26 ? 0.8f : 0.7f));
  L.iconR = L.rowH >= 44 ? 17 : (L.rowH >= 36 ? 15 : (L.rowH >= 30 ? 13 : 11));
  return L;
}
inline void rowRect(const RowLayout& L, int i, int& x, int& y, int& w, int& h) {
  x = CARD_X + 8; w = CARD_W - 16; y = L.top + i * L.rowH; h = L.rowH;
}

inline void drawRow(Spr& s, const RowLayout& L, int i, const MenuItem& it, const Theme& th) {
  int x, y, w, h; rowRect(L, i, x, y, w, h);
  int cy = y + h / 2;
  if (i > 0) blendRoundRect(s, CARD_X + 64, y, CARD_W - 84, 1, 0, WHITE, 26, 26);
  foodIcon(s, it.cat, CARD_X + 34, cy, L.iconR);
  int nameX = CARD_X + 64;
  int right = CARD_X + CARD_W - 20;
  int allergyW = 0;
  float aScale = 1.f;
  if (!it.allergens.empty()) {
    allergyW = textW(s, FONT_SMALL, it.allergens);
    int nameNat = (int)(textW(s, FONT_MENU, it.name) * L.scale);
    int room = right - nameX - nameNat - 16;
    if (room > 170) room = 170;
    if (room < 92) room = 92;
    if (allergyW > room) { aScale = (float)room / allergyW; if (aScale < 0.72f) aScale = 0.72f; allergyW = (int)(allergyW * aScale); }
  }
  std::string name = it.name;
  int maxW = right - nameX - (allergyW ? allergyW + 12 : 0);
  float sc = fitText(s, FONT_MENU, name, (int)(maxW / L.scale), 0.74f) * L.scale;
  text(s, FONT_MENU, name, nameX, cy + 1, WHITE, TD::middle_left, sc);
  if (allergyW) {
    s.setClipRect(right - allergyW - 4, y, allergyW + 4, h);
    text(s, FONT_SMALL, it.allergens, right, cy + 1, mix(th.accent2, WHITE, 0.25f) & 0xFFFFFF, TD::middle_right, aScale);
    s.clearClipRect();
  }
}

// 칼로리 링 (t: 0~1 애니메이션 진행)
inline void drawKcal(Spr& s, const Meal& m, const Theme& th, float t, bool number) {
  float full = m.kcal > 0 ? clampf(m.kcal / 900.f, 0.05f, 1.f) : 0;
  arcAA(s, RING_CX, RING_CY, RING_R, RING_T, 0, 1, WHITE, WHITE, 38, 38, false);
  float sw = full * t;
  if (sw > 0.003f) {
    arcAA(s, RING_CX, RING_CY, RING_R, RING_T, 0, sw, th.accent2, th.accent, 255, 255, true);
    float ea = sw * 6.2831853f;
    glow(s, (int)(RING_CX + sinf(ea) * RING_R), (int)(RING_CY - cosf(ea) * RING_R), 18, th.accent2, 110);
  }
  if (number) {
    char b[16];
    snprintf(b, sizeof b, "%d", (int)(m.kcal * t + 0.5f));
    if (m.kcal <= 0) snprintf(b, sizeof b, "-");
    text(s, FONT_TITLE, b, RING_CX, RING_CY - 8, WHITE, TD::middle_center);
    text(s, FONT_SMALL, "kcal", RING_CX, RING_CY + 26, mix(WHITE, th.bottom, 0.35f), TD::middle_center);
  }
}

struct PageCtx { int todayDays = 0; int index = 0; int count = 1; };

inline void nutrition(Spr& s, const Meal& m, const Theme& th) {
  struct N { const char* k; float v; uint32_t c; } ns[3] = {
    {"탄", m.carb, 0xFFC857}, {"단", m.protein, 0x6EE7B7}, {"지", m.fat, 0xFF8FA3}};
  int x = 28, cy = 372;
  for (auto& n : ns) {
    if (n.v <= 0) continue;
    char b[24];
    snprintf(b, sizeof b, "%dg", (int)(n.v + 0.5f));
    s.fillSmoothCircle(x + 5, cy, 5, n.c);
    text(s, FONT_SMALL, n.k, x + 16, cy + 1, mix(WHITE, th.bottom, 0.3f), TD::middle_left);
    int kw = textW(s, FONT_SMALL, n.k);
    text(s, FONT_LABEL, b, x + 20 + kw, cy + 1, WHITE, TD::middle_left, 0.86f);
    x += 20 + kw + textW(s, FONT_LABEL, b, 0.86f) + 18;
  }
}

// 급식 페이지 — rows=false, ringT=0 이면 "애니메이션용 바탕"
inline void renderMeal(Spr& s, const Meal& m, const PageCtx& c, bool rows, float ringT, bool ringNumber) {
  const Theme& th = themeFor(m.wday);
  drawBackground(s, th, (uint32_t)m.days);
  // 헤더 (왼쪽)
  std::string lab = "황남초등학교 · " + m.mealName;
  text(s, FONT_SMALL, lab, 28, 40, th.accent2, TD::middle_left);
  int lw = textW(s, FONT_SMALL, lab);
  int diff = m.days - c.todayDays;
  if (diff == 0) pill(s, 28 + lw + 10, 40, relLabel(diff), th.accent, 255, th.bottom);
  else pill(s, 28 + lw + 10, 40, relLabel(diff), WHITE, 46, WHITE);
  std::string title = dateTitle(m);
  float tsc = 1.f;
  int tw = textW(s, FONT_TITLE, title);
  if (tw > 272) tsc = 272.f / tw;
  text(s, FONT_TITLE, title, 26, 100, WHITE, TD::middle_left, tsc);
  drawKcal(s, m, th, ringT, ringNumber);
  // 카드
  glassCard(s, CARD_X, CARD_Y, CARD_W, CARD_H, 24);
  if (rows) {
    RowLayout L = rowLayout((int)m.items.size());
    for (size_t i = 0; i < m.items.size() && (int)i < L.n; i++) drawRow(s, L, (int)i, m.items[i], th);
  }
  pageDots(s, 232, 432, c.index, c.count, th);
  nutrition(s, m, th);
}

inline void multiline(Spr& s, const uint8_t* f, const std::string& str, int cx, int y, int lineH, uint32_t c);

// 급식 없는 날 (주말/방학)
inline void renderNoMeal(Spr& s, int todayDays, const Meal* next, const PageCtx& c) {
  int wd = weekdayFromDays(todayDays);
  const Theme& th = themeFor(wd);
  drawBackground(s, th, (uint32_t)todayDays * 7u);
  int y, mo, d;
  civilFromDays(todayDays, y, mo, d);
  char b[64];
  snprintf(b, sizeof b, "%d월 %d일 %s요일", mo, d, weekdayName(wd));
  const int lcx = BIGCLOCK_CX;
  text(s, FONT_SMALL, "황남초등학교", 28, 40, th.accent2, TD::middle_left);
  text(s, FONT_LABEL, b, lcx, 286, mix(WHITE, th.bottom, 0.15f), TD::middle_center);
  bool weekend = (wd == 0 || wd == 6);
  text(s, FONT_MENU, weekend ? "오늘은 급식이 없는 주말이에요" : "오늘은 급식이 없어요", lcx, 326, WHITE, TD::middle_center);

  const int cx = 424, cy = 24, cw = 360, ch = 432;
  glassCard(s, cx, cy, cw, ch, 24);
  if (!next) {
    multiline(s, FONT_LABEL, "예정된 급식 정보가\n아직 없어요", cx + cw / 2, cy + ch / 2 - 15, 30, WHITE);
  } else {
    std::string lab = "다음 급식";
    text(s, FONT_SMALL, lab, cx + 24, cy + 32, th.accent2, TD::middle_left);
    int lw = textW(s, FONT_SMALL, lab);
    pill(s, cx + 24 + lw + 10, cy + 32, relLabel(next->days - todayDays), th.accent, 255, th.bottom);
    text(s, FONT_LABEL, dateTitle(*next), cx + 24, cy + 68, WHITE, TD::middle_left);
    int shown = 0, maxShow = 7;
    for (auto& it : next->items) {
      if (shown >= maxShow) break;
      int iy = cy + 112 + shown * 40;
      foodIcon(s, it.cat, cx + 38, iy, 13);
      std::string nm = it.name;
      float sc = fitText(s, FONT_MENU, nm, cw - 84, 0.75f);
      text(s, FONT_MENU, nm, cx + 62, iy + 1, WHITE, TD::middle_left, sc);
      shown++;
    }
    if ((int)next->items.size() > maxShow) snprintf(b, sizeof b, "외 %d가지  ·  밀어서 전체 보기 →", (int)next->items.size() - maxShow);
    else snprintf(b, sizeof b, "밀어서 전체 보기 →");
    text(s, FONT_SMALL, b, cx + cw - 22, cy + ch - 20, mix(WHITE, th.bottom, 0.4f), TD::middle_right);
  }
  pageDots(s, lcx, 440, c.index, c.count, th);
}

// 상태 화면 (부팅/와이파이/오류)
enum StatusIcon { ICON_SPINNER, ICON_WIFI, ICON_ERROR, ICON_BOWL };

inline void bowlIllustration(Spr& s, int cx, int cy, const Theme& th) {
  glow(s, cx, cy, 120, th.accent, 70);
  s.fillSmoothCircle(cx, cy + 4, 46, (uint32_t)0xFFF7E6);
  s.fillArc(cx, cy + 6, 0, 66, 0, 180, th.accent);
  s.fillArc(cx, cy + 6, 0, 66, 0, 180, mix(th.accent, WHITE, 0.08f));
  s.fillSmoothRoundRect(cx - 70, cy + 2, 140, 10, 5, mix(th.accent, WHITE, 0.3f));
  s.fillSmoothRoundRect(cx - 26, cy + 68, 52, 10, 4, mix(th.accent, th.bottom, 0.25f));
  s.drawWideLine(cx + 22, cy - 70, cx + 74, cy - 8, 4.f, (uint32_t)0xE9D3B0);
  s.drawWideLine(cx + 36, cy - 76, cx + 84, cy - 18, 4.f, (uint32_t)0xD9BF95);
  for (int i = -1; i <= 1; i++) {
    float bx = cx + i * 24 - 6;
    float px0 = bx, py0 = cy - 50;
    for (int k = 1; k <= 14; k++) {
      float py1 = cy - 50 - k * 3.4f;
      float px1 = bx + sinf(k * 0.55f + i) * 5.f;
      s.drawWideLine((int)px0, (int)py0, (int)px1, (int)py1, 2.2f - k * 0.08f, (uint32_t)0xFFFFFF);
      px0 = px1; py0 = py1;
    }
  }
}

inline void drawSpinner(Spr& s, const Theme& th, float phase) {
  arcAA(s, SPIN_CX, SPIN_CY, 34, 7, 0, 1, WHITE, WHITE, 30, 30, false);
  arcAA(s, SPIN_CX, SPIN_CY, 34, 7, phase - floorf(phase), 0.32f, th.accent, th.accent2, 0, 255, true);
}

inline void multiline(Spr& s, const uint8_t* f, const std::string& str, int cx, int y, int lineH, uint32_t c) {
  size_t a = 0;
  while (a <= str.size()) {
    size_t b = str.find('\n', a);
    if (b == std::string::npos) b = str.size();
    text(s, f, str.substr(a, b - a), cx, y, c, TD::middle_center);
    y += lineH;
    a = b + 1;
  }
}

inline void renderStatus(Spr& s, int wday, StatusIcon icon, const std::string& title, const std::string& sub) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 99u);
  switch (icon) {
    case ICON_WIFI:
      glow(s, W / 2, 200, 110, th.accent, 60);
      for (int i = 0; i < 3; i++) arcAA(s, W / 2, 222, 24.f + i * 22, 9, 0.875f, 0.25f, WHITE, WHITE, 255, 255, true);
      s.fillSmoothCircle(W / 2, 222, 8, WHITE);
      break;
    case ICON_ERROR:
      glow(s, W / 2, 190, 110, 0xFF6B6B, 70);
      arcAA(s, W / 2, 190, 46, 8, 0, 1, 0xFF8A8A, 0xFF8A8A, 255, 255, false);
      s.fillSmoothRoundRect(W / 2 - 5, 160, 10, 38, 5, WHITE);
      s.fillSmoothCircle(W / 2, 214, 6, WHITE);
      break;
    case ICON_BOWL:
      bowlIllustration(s, W / 2, 176, th);
      break;
    default:
      glow(s, SPIN_CX, SPIN_CY, 110, th.accent, 60);
      break;
  }
  text(s, FONT_SMALL, "황남초등학교 급식", W / 2, 36, th.accent2, TD::middle_center);
  multiline(s, FONT_TITLE, title, W / 2, 312, 46, WHITE);
  int lines = 1;
  for (char ch : title) if (ch == '\n') lines++;
  multiline(s, FONT_LABEL, sub, W / 2, 312 + lines * 46 + 6, 30, mix(WHITE, th.bottom, 0.25f));
}

// ============================================================ 실시간 오버레이 (시계)
inline void drawSmallClock(Spr& s, int hh, int mm, const Theme& th) {
  char b[8];
  snprintf(b, sizeof b, "%02d:%02d", hh, mm);
  text(s, FONT_HEAD, b, 28, CLOCK_Y + CLOCK_H / 2 + 1, mix(WHITE, th.bottom, 0.1f), TD::middle_left);
}
inline void drawBigClock(Spr& s, int hh, int mm, int sec, const Theme& th) {
  char h[4], m[4];
  snprintf(h, sizeof h, "%02d", hh);
  snprintf(m, sizeof m, "%02d", mm);
  int cy = BIGCLOCK_Y + BIGCLOCK_H / 2 + 4;
  int cw = textW(s, FONT_CLOCK, ":");
  text(s, FONT_CLOCK, h, BIGCLOCK_CX - cw / 2 - 4, cy, WHITE, TD::middle_right);
  text(s, FONT_CLOCK, m, BIGCLOCK_CX + cw / 2 + 4, cy, WHITE, TD::middle_left);
  text(s, FONT_CLOCK, ":", BIGCLOCK_CX, cy - 6, (sec & 1) ? mix(th.accent, th.bottom, 0.5f) : th.accent, TD::middle_center);
}

}  // namespace ui
