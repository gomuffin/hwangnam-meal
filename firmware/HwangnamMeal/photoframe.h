// 사진 액자(페이드 전환)와 밤 무드등에 쓰는 그리기 도우미
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>

namespace pf {

// RGB565 사진을 밝기 t/32 (0~32)로 곱해서 복사 — 페이드 인/아웃에 사용
inline void scaleCopy(uint16_t* dst, const uint16_t* src, size_t n, int t, bool swap) {
  if (t < 0) t = 0;
  if (t > 32) t = 32;
  if (t == 32 && !swap) { memcpy(dst, src, n * 2); return; }
  for (size_t i = 0; i < n; i++) {
    uint32_t v = src[i];
    if (swap) v = ((v >> 8) | (v << 8)) & 0xFFFF;
    uint32_t x = (v | (v << 16)) & 0x07E0F81Fu;
    x = ((x * (uint32_t)t) >> 5) & 0x07E0F81Fu;
    v = (x | (x >> 16)) & 0xFFFF;
    if (swap) v = ((v >> 8) | (v << 8)) & 0xFFFF;
    dst[i] = (uint16_t)v;
  }
}

struct Rgb { float r, g, b; };
inline Rgb lerp(Rgb a, Rgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
inline Rgb hsv(float h, float s, float v) {
  h = h - floorf(h);
  float c = v * s, hp = h * 6.f, x = c * (1.f - fabsf(fmodf(hp, 2.f) - 1.f)), m = v - c;
  float r = 0, g = 0, b = 0;
  int k = (int)hp;
  if (k == 0) { r = c; g = x; }
  else if (k == 1) { r = x; g = c; }
  else if (k == 2) { g = c; b = x; }
  else if (k == 3) { g = x; b = c; }
  else if (k == 4) { r = x; b = c; }
  else { r = c; b = x; }
  return {(r + m) * 255.f, (g + m) * 255.f, (b + m) * 255.f};
}
inline uint32_t toU32(Rgb c, float k) {
  auto q = [&](float v) { v *= k; return (uint32_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); };
  return (q(c.r) << 16) | (q(c.g) << 8) | q(c.b);
}

// 밤하늘 별빛: 수많은 별이 제각각 은은하게 밝아졌다 사라짐 (가끔 별똥별)
inline uint32_t starHash(uint32_t x) {
  x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
  return x;
}
template <class Spr>
inline void drawStars(Spr& s, float k, uint32_t ms, int W, int H) {
  float sec = ms / 1000.0f;
  // 아주 깊은 남색 밤하늘 (어두운 색은 그라데이션이 줄무늬로 보여서 단색으로 칠함)
  s.fillRect(0, 0, W, H, toU32({5, 9, 28}, k));
  const int N = (W * H) / 900;  // 4인치 약 255개, 7인치 약 425개
  for (int i = 0; i < N; i++) {
    uint32_t h1 = starHash((uint32_t)i * 2u + 1u), h2 = starHash((uint32_t)i * 2u + 2u);
    int x = (int)(h1 % (uint32_t)W), y = (int)(h2 % (uint32_t)H);
    float period = 4.0f + (h1 >> 20 & 0xFF) / 255.0f * 7.0f;
    float phase = (h2 >> 20 & 0xFF) / 255.0f;
    float v = 0.5f + 0.5f * sinf(6.2832f * (sec / period + phase));
    float b = v * v;  // 대부분은 은은하고 가끔 환하게
    if (b < 0.04f) continue;
    uint32_t cls = (h1 >> 8) & 0xFF;
    int r = cls < 150 ? 0 : (cls < 225 ? 1 : 2);
    uint32_t tn = h2 & 3;
    Rgb tint = tn == 0 ? Rgb{255, 236, 205} : (tn == 1 ? Rgb{190, 210, 255} : Rgb{235, 240, 255});
    float lum = (r == 0 ? 0.9f : 1.0f) * b * k;
    uint32_t col = toU32(tint, lum);
    if (r >= 1 && b > 0.25f) s.fillCircle(x, y, r + 2, toU32(tint, 0.16f * b * k));
    if (r >= 1) s.fillCircle(x, y, r - (r == 2 ? 0 : 1) + (r == 1 ? 1 : 0), col);
    else s.drawPixel(x, y, col);
    if (r == 2 && b > 0.55f) {  // 가장 밝은 별은 작게 반짝임
      uint32_t sp = toU32(tint, 0.45f * b * k);
      s.drawFastHLine(x - 6, y, 13, sp);
      s.drawFastVLine(x, y - 6, 13, sp);
    }
  }
  // 별똥별: 약 30초에 한 번, 1초 동안
  float cyc = sec / 30.0f;
  uint32_t ci = (uint32_t)cyc;
  float ph = (cyc - (float)ci) * 30.0f - 8.0f;
  if (ph >= 0.f && ph < 1.1f) {
    uint32_t hh = starHash(ci * 7u + 99u);
    float sx = (float)(hh % (uint32_t)(W * 2 / 3)) + W / 6.0f, sy = (float)((hh >> 12) % (uint32_t)(H / 3)) + 20.0f;
    float u = ph / 1.1f;
    float hx = sx + u * 150.f, hy = sy + u * 70.f;
    float fade = sinf(u * 3.1416f);
    for (int j = 0; j < 14; j++) {
      float a = 1.f - j / 14.f;
      float px = hx - j * 5.5f, py = hy - j * 2.6f;
      s.fillCircle((int)px, (int)py, j < 3 ? 1 : 0, toU32({225, 235, 255}, a * fade * 0.9f * k));
    }
  }
}

// 무드등: style 0 전구색, 1 노을, 2 오로라(천천히 색이 변함), 3 달빛, 4 별빛(밤하늘)
// k = 밝기 배율(0~1), ms = 현재 시간
template <class Spr>
inline void drawMood(Spr& s, int style, float k, uint32_t ms, int W, int H) {
  if (style == 4) { drawStars(s, k, ms, W, H); return; }
  float sec = ms / 1000.0f;
  float br = 0.82f + 0.18f * sinf(sec * 6.2832f / 9.0f);  // 9초 주기로 천천히 숨 쉼
  Rgb top, mid, bot;
  switch (style) {
    case 1:
      top = {70, 40, 130}; mid = {255, 94, 98}; bot = {255, 170, 90};
      break;
    case 2: {
      float h = sec / 90.0f;
      top = hsv(h, 0.75f, 0.9f); mid = hsv(h + 0.12f, 0.8f, 0.95f); bot = hsv(h + 0.25f, 0.85f, 0.85f);
      break;
    }
    case 3:
      top = {110, 140, 235}; mid = {170, 195, 255}; bot = {235, 240, 255};
      break;
    default:
      top = {255, 120, 30}; mid = {255, 150, 55}; bot = {255, 190, 100};
      break;
  }
  for (int y = 0; y < H; y++) {
    float t = (float)y / (H - 1);
    Rgb c = t < 0.5f ? lerp(top, mid, t * 2.f) : lerp(mid, bot, (t - 0.5f) * 2.f);
    s.fillRect(0, y, W, 1, toU32(c, k * br));
  }
}

}  // namespace pf
