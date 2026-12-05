// 풍선 팡팡 — 올라오는 풍선을 터치해 터트리는 게임 (보드/PC 미리보기 공용)
// 매 프레임: 바탕(base)을 frame에 복사한 뒤 render()로 그 위에 그립니다.
#pragma once
#include "apps.h"

namespace game {

using ui::Spr;
using ui::W;
using ui::H;

enum State { READY, PLAY, OVER };
enum Kind : uint8_t { NORMAL, GOLD, BOMB };

struct Balloon { bool on = false; float x = 0, y = 0, vy = 0, r = 0, ph = 0; Kind kind = NORMAL; uint32_t color = 0; };
struct Particle { bool on = false; float x = 0, y = 0, vx = 0, vy = 0, life = 0, maxLife = 1, size = 3; uint32_t color = 0; };
struct Floater { bool on = false; float x = 0, y = 0, life = 0; int val = 0; };

static constexpr int MAX_B = 18, MAX_P = 220, MAX_F = 10;
static constexpr float GAME_TIME = 45.f;

struct Game {
  State state = READY;
  int score = 0, best = 0, combo = 0, maxCombo = 0;
  float timeLeft = 0, comboT = 0, spawnT = 0, elapsed = 0, flash = 0;
  bool newBest = false;
  Balloon b[MAX_B];
  Particle p[MAX_P];
  Floater f[MAX_F];
  uint32_t rng = 20261205u;

  uint32_t rnd() { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
  float frand(float a, float c) { return a + (c - a) * (float)(rnd() % 10000) / 10000.f; }

  ui::Btn panel() const { int w = W - 40 < 460 ? W - 40 : 460; return {(W - w) / 2, 96, w, 300}; }
  ui::Btn mainButton() const { ui::Btn q = panel(); return {q.x + q.w / 2 - 120, q.y + q.h - 80, 240, 58}; }

  void clearAll() {
    for (auto& x : b) x.on = false;
    for (auto& x : p) x.on = false;
    for (auto& x : f) x.on = false;
  }
  void start() {
    clearAll();
    state = PLAY;
    score = 0; combo = 0; maxCombo = 0;
    timeLeft = GAME_TIME; comboT = 0; spawnT = 0.2f; elapsed = 0; flash = 0;
    newBest = false;
  }
  void spawn(bool decorative) {
    static const uint32_t COLORS[6] = {0xFF5E7E, 0xFFA94D, 0xFFD43B, 0x51CF66, 0x4DABF7, 0xB197FC};
    for (auto& x : b) {
      if (x.on) continue;
      x.on = true;
      x.r = frand(30, 44);
      x.x = frand(x.r + 12, W - x.r - 12);
      x.y = H + x.r + 4;
      float speedUp = decorative ? 0 : elapsed * 2.2f;
      x.vy = frand(95, 165) + speedUp;
      x.ph = frand(0, 6.28f);
      x.color = COLORS[rnd() % 6];
      x.kind = NORMAL;
      if (!decorative) {
        uint32_t roll = rnd() % 100;
        if (roll < 8) { x.kind = GOLD; x.color = 0xFFC400; x.r = 34; x.vy *= 1.25f; }
        else if (roll < 20 && elapsed > 5) { x.kind = BOMB; x.color = 0x2B2B3A; x.r = 36; }
      }
      return;
    }
  }
  void burst(float x, float y, uint32_t color, int n, float power) {
    for (auto& q : p) {
      if (n <= 0) break;
      if (q.on) continue;
      float a = frand(0, 6.2832f), sp = frand(0.25f, 1.f) * power;
      q.on = true;
      q.x = x; q.y = y;
      q.vx = cosf(a) * sp; q.vy = sinf(a) * sp - 60;
      q.maxLife = q.life = frand(0.45f, 0.95f);
      q.size = frand(2.5f, 6.5f);
      q.color = (rnd() % 4 == 0) ? 0xFFFFFF : color;
      n--;
    }
  }
  void floater(float x, float y, int val) {
    for (auto& q : f) {
      if (q.on) continue;
      q.on = true; q.x = x; q.y = y; q.life = 0.9f; q.val = val;
      return;
    }
  }
  void pop(Balloon& x) {
    x.on = false;
    if (x.kind == BOMB) {
      timeLeft -= 5; combo = 0; flash = 0.35f;
      burst(x.x, x.y, 0xFF6B6B, 30, 420);
      floater(x.x, x.y, -5);
      return;
    }
    combo++;
    comboT = 1.6f;
    if (combo > maxCombo) maxCombo = combo;
    int gain = 10 + 5 * ((combo < 10 ? combo : 10) - 1);
    if (x.kind == GOLD) { gain += 50; timeLeft += 3; if (timeLeft > GAME_TIME) timeLeft = GAME_TIME; burst(x.x, x.y, 0xFFE066, 34, 460); }
    else burst(x.x, x.y, x.color, 18 + (combo > 4 ? 8 : 0), 300 + combo * 12);
    score += gain;
    floater(x.x, x.y - x.r, gain);
  }

  // 한 프레임 진행. pressed: 이번 프레임에 새로 눌렸는지. 게임이 방금 끝났으면 true
  bool update(float dt, bool pressed, int tx, int ty) {
    if (dt > 0.05f) dt = 0.05f;
    bool ended = false;
    if (state != PLAY) {
      if (pressed && ui::hit(mainButton(), tx, ty)) { start(); return false; }
      spawnT -= dt;
      if (spawnT <= 0) { spawn(true); spawnT = 0.7f; }
    } else {
      elapsed += dt;
      timeLeft -= dt;
      spawnT -= dt;
      if (spawnT <= 0) {
        spawn(false);
        float k = elapsed / GAME_TIME;
        spawnT = 0.52f - 0.27f * (k > 1 ? 1 : k);
      }
      if (comboT > 0) { comboT -= dt; if (comboT <= 0) combo = 0; }
      if (pressed) {
        int hitIdx = -1;
        float bestD = 1e9f;
        for (int i = 0; i < MAX_B; i++) {
          if (!b[i].on) continue;
          float dx = tx - b[i].x, dy = ty - b[i].y, rr = b[i].r + 18;
          float d = dx * dx + dy * dy;
          if (d < rr * rr && d < bestD) { bestD = d; hitIdx = i; }
        }
        if (hitIdx >= 0) pop(b[hitIdx]);
        else combo = 0;
      }
      if (timeLeft <= 0) {
        timeLeft = 0;
        state = OVER;
        newBest = score > best;
        if (newBest) best = score;
        spawnT = 0.5f;
        ended = true;
      }
    }
    for (auto& x : b) {
      if (!x.on) continue;
      x.y -= x.vy * dt;
      x.ph += dt * 2.2f;
      x.x += sinf(x.ph) * 22 * dt;
      if (x.y < -x.r - 60) { x.on = false; if (state == PLAY && x.kind == NORMAL) combo = 0; }
    }
    for (auto& q : p) {
      if (!q.on) continue;
      q.life -= dt;
      if (q.life <= 0) { q.on = false; continue; }
      q.vy += 520 * dt;
      q.x += q.vx * dt; q.y += q.vy * dt;
    }
    for (auto& q : f) {
      if (!q.on) continue;
      q.life -= dt;
      q.y -= 55 * dt;
      if (q.life <= 0) q.on = false;
    }
    if (flash > 0) flash -= dt;
    return ended;
  }

  void drawBalloon(Spr& s, const Balloon& x, bool dim) {
    int cx = (int)x.x, cy = (int)x.y, r = (int)x.r;
    if (cy - r > H + 2 || cy + r * 2 < 0) return;
    uint32_t c = dim ? ui::mix(x.color, 0x1A1030, 0.45f) : x.color;
    if (x.kind == GOLD && !dim) ui::glow(s, cx, cy, r * 1.9f, 0xFFD43B, 95);
    s.drawWideLine(cx, cy + r, cx + (int)(sinf(x.ph) * 5), cy + r + (int)(r * 0.95f), 1.1f, (uint32_t)(dim ? 0x777788 : 0xDDDDEE));
    s.fillSmoothCircle(cx, cy, r, c);
    s.fillTriangle(cx - 5, cy + r + 4, cx + 5, cy + r + 4, cx, cy + r - 4, c);
    if (x.kind == BOMB) {
      uint32_t red = dim ? 0x883344 : 0xFF4D6D;
      s.drawWideLine(cx - r / 3, cy - r / 3, cx + r / 3, cy + r / 3, 3.2f, red);
      s.drawWideLine(cx + r / 3, cy - r / 3, cx - r / 3, cy + r / 3, 3.2f, red);
      s.fillSmoothCircle(cx - r * 2 / 5, cy - r * 3 / 5, r / 7, (uint32_t)0x55556A);
    } else {
      s.fillSmoothCircle(cx - (int)(r * 0.36f), cy - (int)(r * 0.38f), (int)(r * 0.22f), ui::mix(c, ui::WHITE, 0.6f));
      if (x.kind == GOLD) ui::text(s, FONT_HEAD, "★", cx, cy + 3, ui::WHITE, ui::TD::middle_center);
    }
  }

  // base를 frame에 복사한 뒤 호출
  void render(Spr& s) {
    const ui::Theme& th = ui::themeFor(6);
    bool dim = state != PLAY;
    for (auto& x : b) if (x.on) drawBalloon(s, x, dim);
    for (auto& q : p) {
      if (!q.on) continue;
      float k = q.life / q.maxLife;
      int rr = (int)(q.size * (0.35f + 0.65f * k));
      if (q.x < -8 || q.x > W + 8 || q.y < -8 || q.y > H + 8) continue;
      s.fillSmoothCircle((int)q.x, (int)q.y, rr < 1 ? 1 : rr, ui::mix(0x201040, q.color, 0.35f + 0.65f * k));
    }
    for (auto& q : f) {
      if (!q.on) continue;
      char t[12];
      snprintf(t, sizeof t, q.val >= 0 ? "+%d" : "%d초", q.val);
      uint32_t col = q.val >= 0 ? 0xFFF3BF : 0xFF8787;
      ui::text(s, FONT_HEAD, t, (int)q.x, (int)q.y, ui::mix(0x201040, col, q.life > 0.5f ? 1.f : q.life * 2), ui::TD::middle_center);
    }
    if (flash > 0) {
      uint16_t* px = ui::px(s);
      int a = (int)(flash / 0.35f * 110);
      for (int i = 0; i < W * H; i++) ui::blendPx(px[i], 255, 40, 60, a);
    }
    // 상단 정보
    char t[40];
    snprintf(t, sizeof t, "%d", score);
    ui::text(s, FONT_SMALL, "점수", 74, 24, th.accent2, ui::TD::middle_left);
    ui::text(s, FONT_HEAD, t, 74, 50, ui::WHITE, ui::TD::middle_left);
    snprintf(t, sizeof t, "최고 %d", best);
    ui::text(s, FONT_SMALL, t, W - 22, 24, th.accent2, ui::TD::middle_right);
    const int bw = ui::WIDE ? 260 : 190, bx = W - 22 - bw, by = 42;
    ui::blendRoundRect(s, bx, by, bw, 14, 7, ui::WHITE, 50, 50);
    float k = timeLeft / GAME_TIME;
    if (k > 1) k = 1;
    int fw = (int)(bw * k);
    if (fw >= 14) s.fillSmoothRoundRect(bx, by, fw, 14, 7, (uint32_t)(timeLeft < 10 ? 0xFF6B6B : 0x63E6BE));
    if (state == PLAY && combo >= 2) {
      snprintf(t, sizeof t, "%d 콤보!", combo);
      ui::text(s, FONT_TITLE, t, W / 2, ui::WIDE ? 44 : 92, (uint32_t)0xFFD43B, ui::TD::middle_center);
    }
    if (state == PLAY) return;
    // 시작 / 결과 패널
    ui::Btn q = panel();
    ui::blendRoundRect(s, q.x, q.y, q.w, q.h, 26, 0x140A28, 215, 215);
    ui::strokeRoundRect(s, q.x, q.y, q.w, q.h, 26, ui::WHITE, 120, 40);
    int cx = q.x + q.w / 2;
    if (state == READY) {
      ui::text(s, FONT_TITLE, "풍선 팡팡", cx, q.y + 46, ui::WHITE, ui::TD::middle_center);
      ui::multiline(s, FONT_LABEL, "올라오는 풍선을 눌러 터트리세요\n연속으로 터트리면 콤보 점수\n황금 풍선은 +3초, 폭탄은 -5초", cx, q.y + 100, 32, ui::mix(ui::WHITE, 0x140A28, 0.15f));
      ui::button(s, mainButton(), "시작", FONT_HEAD, 0x63E6BE, 255, 0x0B3B2E);
    } else {
      ui::text(s, FONT_LABEL, newBest ? "최고 기록 갱신!" : "시간 끝!", cx, q.y + 38, newBest ? (uint32_t)0xFFD43B : th.accent2, ui::TD::middle_center);
      snprintf(t, sizeof t, "%d", score);
      int nw = ui::textW(s, FONT_CLOCK, t);
      float sc = nw > q.w - 120 ? (float)(q.w - 120) / nw : 1.f;
      ui::text(s, FONT_CLOCK, t, cx, q.y + 114, ui::WHITE, ui::TD::middle_center, sc);
      snprintf(t, sizeof t, "최대 %d 콤보  ·  최고 %d점", maxCombo, best);
      ui::text(s, FONT_LABEL, t, cx, q.y + 190, ui::mix(ui::WHITE, 0x140A28, 0.2f), ui::TD::middle_center);
      ui::button(s, mainButton(), "다시 하기", FONT_HEAD, 0x63E6BE, 255, 0x0B3B2E);
    }
  }
};

// 게임 바탕 (한 번만 그림)
inline void renderBase(Spr& s) {
  ui::drawBackground(s, ui::themeFor(6), 31337u);
  ui::homeButton(s);
}

}  // namespace game
