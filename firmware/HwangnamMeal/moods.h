// 밤 무드등 새 모양 6종 (부드러운 번짐을 위해 반투명 합성 사용)
//   5 은하수 · 6 라바 램프 · 7 벚꽃 눈 · 8 반딧불 숲 · 9 심해 물결 · 10 모닥불
#pragma once
#include "apps.h"

namespace ui {

struct MRgb { float r, g, b; };
inline uint32_t mcol(MRgb c, float k) { return hex((int)(c.r * k), (int)(c.g * k), (int)(c.b * k)); }
inline MRgb mlerp(MRgb a, MRgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
inline MRgb mhsv(float h, float s, float v) {
  h = h - floorf(h);
  float c = v * s, hp = h * 6.f, x = c * (1.f - fabsf(fmodf(hp, 2.f) - 1.f)), m = v - c;
  float r = 0, g = 0, b = 0;
  int q = (int)hp;
  if (q == 0) { r = c; g = x; } else if (q == 1) { r = x; g = c; } else if (q == 2) { g = c; b = x; }
  else if (q == 3) { g = x; b = c; } else if (q == 4) { r = x; b = c; } else { r = c; b = x; }
  return {(r + m) * 255.f, (g + m) * 255.f, (b + m) * 255.f};
}
inline uint32_t mhash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
inline float m01(uint32_t h) { return (float)(h & 0xFFFF) / 65535.f; }
inline void mglow(Spr& s, int x, int y, float r, MRgb c, float a, float k) {
  glow(s, x, y, r, hex((int)c.r, (int)c.g, (int)c.b), (int)(a * k * 255.f));
}
inline void mgrad(Spr& s, MRgb top, MRgb bot, float k) {
  for (int y = 0; y < H; y += 3) s.fillRect(0, y, W, 3, mcol(mlerp(top, bot, (float)y / (H - 1)), k));
}
inline void mtwinkle(Spr& s, float k, float sec, int n, int yMax) {
  for (int i = 0; i < n; i++) {
    uint32_t h1 = mhash((uint32_t)i * 2u + 501u), h2 = mhash((uint32_t)i * 2u + 502u);
    int x = (int)(h1 % (uint32_t)W), y = (int)(h2 % (uint32_t)yMax);
    float v = 0.5f + 0.5f * sinf(6.2832f * (sec / (3.f + m01(h1 >> 8) * 6.f) + m01(h2 >> 8)));
    if (v < 0.15f) continue;
    s.drawPixel(x, y, mcol({235, 240, 255}, v * v * k));
  }
}

inline void moodMilkyWay(Spr& s, float k, float sec) {
  s.fillRect(0, 0, W, H, mcol({3, 5, 16}, k));
  const float x0 = -0.08f * W, y0 = 1.04f * H, x1 = 1.08f * W, y1 = -0.04f * H;
  const float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
  const float drift = sinf(sec / 37.f) * 10.f, M = (float)(W < H ? W : H);
  const float half = 0.20f * M, hs = len / fabsf(dy);
  // 부드러운 띠: 넓은 곳에서 좁은 곳으로 16단계로 겹쳐 칠함
  for (int y = 0; y < H; y += 2) {
    float xc = x0 + (y - y0) * dx / dy + drift;
    for (int i = 0; i < 16; i++) {
      float f = (float)(i + 1) / 16.f;      // 0→1 (바깥→안쪽)
      float hw = half * hs * (1.f - f) + 2.f;
      float inten = f * f * f;
      MRgb c = mlerp({10, 14, 50}, {190, 165, 205}, inten);
      int xa = (int)(xc - hw), xb = (int)(xc + hw);
      if (xa < 0) xa = 0;
      if (xb > W) xb = W;
      if (xb > xa) s.fillRect(xa, y, xb - xa, 2, mcol(c, k * (0.18f + 0.55f * f)));
    }
  }
  const float nx = dx / len, ny = dy / len;
  struct Neb { float u, off, r; MRgb c; };
  static const Neb NB[4] = {{0.25f, -0.9f, 0.34f, {200, 60, 150}}, {0.55f, 0.8f, 0.30f, {60, 110, 230}}, {0.78f, -0.6f, 0.26f, {170, 70, 200}}, {0.40f, 1.3f, 0.22f, {70, 170, 210}}};
  for (int i = 0; i < 4; i++) {
    float px_ = x0 + dx * NB[i].u - ny * half * NB[i].off + drift, py_ = y0 + dy * NB[i].u + nx * half * NB[i].off;
    mglow(s, (int)px_, (int)py_, NB[i].r * M, NB[i].c, 0.30f * (0.85f + 0.15f * sinf(sec / 9.f + i)), k);
  }
  const int N = (W * H) / 55;
  for (int i = 0; i < N; i++) {
    uint32_t h1 = mhash((uint32_t)i * 3u + 7u), h2 = mhash((uint32_t)i * 3u + 8u), h3 = mhash((uint32_t)i * 3u + 9u);
    float u = m01(h1), g = (m01(h2) + m01(h2 >> 16) + m01(h3) - 1.5f);
    float ppx = x0 + dx * u - ny * half * g * 1.5f + drift, ppy = y0 + dy * u + nx * half * g * 1.5f;
    if (ppx < 0 || ppy < 0 || ppx >= W || ppy >= H) continue;
    float tw = 0.65f + 0.35f * sinf(6.2832f * (sec / (5.f + m01(h3) * 6.f) + m01(h1 >> 8)));
    float b = (0.25f + 0.6f * m01(h3 >> 8)) * tw;
    uint32_t tn = h2 & 3;
    MRgb c = tn == 0 ? MRgb{255, 232, 210} : (tn == 1 ? MRgb{200, 215, 255} : MRgb{240, 235, 255});
    s.drawPixel((int)ppx, (int)ppy, mcol(c, b * k));
  }
  mtwinkle(s, k, sec, (W * H) / 1400, H);
  float cyc = sec / 22.f;
  uint32_t ci = (uint32_t)cyc;
  float ph = (cyc - (float)ci) * 22.f - 6.f;
  if (ph >= 0.f && ph < 1.0f) {
    uint32_t hh = mhash(ci * 13u + 5u);
    float sx = (float)(hh % (uint32_t)(W / 2)) + W / 8.f, sy = (float)((hh >> 12) % (uint32_t)(H / 3)) + 10.f;
    float hx = sx + ph * 170.f, hy = sy + ph * 80.f, fade = sinf(ph * 3.1416f);
    for (int j = 0; j < 16; j++) s.fillCircle((int)(hx - j * 5.5f), (int)(hy - j * 2.6f), j < 3 ? 1 : 0, mcol({225, 235, 255}, (1.f - j / 16.f) * fade * 0.9f * k));
  }
}
inline void moodLava(Spr& s, float k, float sec) {
  float hue = sec / 120.f;
  mgrad(s, mhsv(hue + 0.75f, 0.7f, 0.26f), mhsv(hue + 0.92f, 0.75f, 0.40f), k);
  const float M = (float)(W < H ? W : H);
  for (int i = 0; i < 5; i++) {
    float ph = i * 1.7f;
    float cx = W * (0.5f + 0.36f * sinf(sec / (17.f + i * 3.f) + ph)), cy = H * (0.5f + 0.40f * sinf(sec / (13.f + i * 2.f) + ph * 1.3f));
    float R = M * (0.34f + 0.06f * sinf(sec / 8.f + i));
    mglow(s, (int)cx, (int)cy, R, mhsv(hue + 0.9f + i * 0.05f, 0.6f, 1.0f), 0.78f, k);
  }
}
inline void moodPetals(Spr& s, float k, float sec) {
  mgrad(s, {22, 14, 50}, {96, 46, 100}, k);
  const float M = (float)(W < H ? W : H);
  mglow(s, W * 78 / 100, H * 22 / 100, M * 0.30f, {255, 215, 225}, 0.35f, k);
  s.fillCircle(W * 78 / 100, H * 22 / 100, (int)(M * 0.075f), mcol({255, 242, 244}, 0.85f * k));
  for (int i = 0; i < 46; i++) {
    uint32_t h1 = mhash((uint32_t)i * 5u + 31u), h2 = mhash((uint32_t)i * 5u + 32u);
    float speed = 14.f + m01(h1) * 26.f, rr = 2.f + m01(h2) * 3.f;
    float y = fmodf(m01(h1 >> 4) * H + sec * speed, (float)H + 20.f) - 10.f;
    float x = fmodf(m01(h2 >> 4) * W + sinf(sec * 0.7f + i) * 22.f + sec * 6.f, (float)W);
    float sh = 0.7f + 0.3f * sinf(sec * 2.f + i * 1.3f);
    s.fillEllipse((int)x, (int)y, (int)rr + 1, (int)(rr * sh), mcol({255, 192, 212}, (0.6f + 0.4f * m01(h1 >> 8)) * k));
  }
}
inline void moodFireflies(Spr& s, float k, float sec) {
  mgrad(s, {4, 12, 20}, {14, 46, 34}, k);
  mtwinkle(s, k * 0.8f, sec, 40, H / 3);
  for (int x = 0; x < W; x += 3) {
    float h = H * 0.80f - 26.f * sinf(x * 0.011f + 0.6f) - 14.f * sinf(x * 0.027f + 2.f);
    s.fillRect(x, (int)h, 3, H - (int)h, mcol({3, 14, 12}, k));
  }
  for (int i = 0; i < 40; i++) {
    uint32_t h1 = mhash((uint32_t)i * 7u + 71u), h2 = mhash((uint32_t)i * 7u + 72u);
    float bx = m01(h1) * W, by = H * (0.25f + 0.6f * m01(h2));
    float x = bx + 38.f * sinf(sec / (6.f + m01(h1 >> 8) * 7.f) + i), y = by + 26.f * sinf(sec / (5.f + m01(h2 >> 8) * 6.f) + i * 2.1f);
    float b = 0.5f + 0.5f * sinf(6.2832f * (sec / (3.f + m01(h1 >> 4) * 3.f) + m01(h2 >> 4)));
    b *= b;
    if (b < 0.05f) continue;
    mglow(s, (int)x, (int)y, 16.f, {150, 255, 90}, 0.5f * b, k);
    s.fillCircle((int)x, (int)y, 2, mcol({235, 255, 170}, 0.95f * b * k));
  }
}
inline void moodDeepSea(Spr& s, float k, float sec) {
  mgrad(s, {6, 40, 86}, {4, 14, 40}, k);
  for (int i = 0; i < 5; i++) {
    float x = W * (0.12f + 0.2f * i) + 30.f * sinf(sec / 9.f + i);
    mglow(s, (int)x, 0, H * 0.7f, {50, 140, 190}, 0.16f, k);
  }
  for (int L = 0; L < 4; L++) {
    MRgb c = L == 0 ? MRgb{16, 78, 130} : (L == 1 ? MRgb{12, 62, 112} : (L == 2 ? MRgb{9, 46, 92} : MRgb{6, 32, 70}));
    float base = H * (0.50f + 0.13f * L), amp = 14.f + 6.f * L, sp = 0.5f + 0.22f * L;
    for (int x = 0; x < W; x += 3) {
      float y = base + amp * sinf(x * (0.012f + 0.004f * L) + sec * sp + L) + 6.f * sinf(x * 0.03f - sec * 0.8f);
      s.fillRect(x, (int)y, 3, H - (int)y, mcol(c, k));
    }
  }
  for (int i = 0; i < 26; i++) {
    uint32_t h1 = mhash((uint32_t)i * 3u + 91u), h2 = mhash((uint32_t)i * 3u + 92u);
    float sp = 10.f + m01(h1) * 22.f, r = 2.f + m01(h2) * 5.f;
    float y = H - fmodf(m01(h1 >> 4) * H + sec * sp, (float)H + 20.f) + 10.f;
    float x = m01(h2 >> 4) * W + sinf(sec * 0.9f + i) * 8.f;
    s.drawCircle((int)x, (int)y, (int)r, mcol({150, 215, 255}, 0.6f * k));
  }
}
inline void moodCampfire(Spr& s, float k, float sec) {
  mgrad(s, {10, 4, 6}, {40, 12, 6}, k);
  const int cx = W / 2, by = H * 78 / 100;
  const float M = (float)(W < H ? W : H);
  mglow(s, cx, by - (int)(M * 0.12f), M * 0.75f, {255, 110, 30}, 0.32f * (0.9f + 0.1f * sinf(sec * 7.f)), k);
  s.fillRoundRect(cx - (int)(M / 6), by + 4, (int)(M / 3), 14, 6, mcol({60, 30, 16}, k));
  s.fillRoundRect(cx - (int)(M / 8), by - 4, (int)(M / 4), 14, 6, mcol({84, 42, 20}, k));
  for (int i = 0; i < 9; i++) {
    uint32_t h = mhash((uint32_t)i * 11u + 3u);
    float f = 0.75f + 0.25f * sinf(sec * (5.f + m01(h) * 6.f) + i * 1.7f);
    float ox = (i - 4) * M * 0.032f + 5.f * sinf(sec * 3.f + i);
    float hgt = M * (0.30f - fabsf(i - 4.f) * 0.035f) * f, wid = M * 0.06f * (1.f - fabsf(i - 4.f) * 0.08f);
    s.fillEllipse(cx + (int)ox, by - (int)(hgt * 0.40f), (int)wid + 4, (int)(hgt * 0.60f), mcol({210, 55, 8}, 0.8f * k));
    s.fillEllipse(cx + (int)ox, by - (int)(hgt * 0.32f), (int)wid, (int)(hgt * 0.48f), mcol({255, 135, 20}, 0.9f * k));
    s.fillEllipse(cx + (int)ox, by - (int)(hgt * 0.20f), (int)(wid * 0.55f), (int)(hgt * 0.28f), mcol({255, 225, 120}, k));
  }
  for (int i = 0; i < 22; i++) {
    uint32_t h1 = mhash((uint32_t)i * 5u + 301u), h2 = mhash((uint32_t)i * 5u + 302u);
    float u = fmodf(m01(h1 >> 4) * 4.f + sec * (0.3f + m01(h1) * 0.5f), 1.f);
    float x = cx + (m01(h2) - 0.5f) * M * 0.4f + sinf(sec * 2.f + i) * 14.f * u, y = by - u * H * 0.62f;
    s.drawPixel((int)x, (int)y, mcol({255, 190, 80}, (1.f - u) * k));
    s.drawPixel((int)x + 1, (int)y, mcol({255, 150, 40}, (1.f - u) * 0.7f * k));
  }
}
inline void drawMoodNew(Spr& s, int style, float k, uint32_t ms) {
  float sec = ms / 1000.0f;
  switch (style) {
    case 5: moodMilkyWay(s, k, sec); break;
    case 6: moodLava(s, k, sec); break;
    case 7: moodPetals(s, k, sec); break;
    case 8: moodFireflies(s, k, sec); break;
    case 9: moodDeepSea(s, k, sec); break;
    default: moodCampfire(s, k, sec); break;
  }
}

}  // namespace ui
