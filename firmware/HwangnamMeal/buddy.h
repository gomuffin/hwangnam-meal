// 데스크 버디 — 가만히 두면 나타나는 귀여운 대기 화면 (눈 깜빡임, 두리번, 웃음, 졸음)
#pragma once
#include "apps.h"
#include <math.h>

namespace ui {

enum BuddyMood { BM_NORMAL, BM_HAPPY, BM_SURPRISE, BM_WINK, BM_SLEEPY };
struct BuddyView {
  int mood = BM_NORMAL;
  float lx = 0, ly = 0;  // 시선 이동(-1~1)
  float lid = 1;         // 눈 뜬 정도(0~1)
  float t = 0;           // 시간(초)
  std::string msg;       // 말풍선(비어 있으면 없음)
  int hh = -1, mm = 0;   // 시각(-1이면 표시 안 함)
};

inline void renderBuddy(Spr& s, const BuddyView& v) {
  const uint32_t BG = 0x03060Cu, EYE = 0x39D5FFu, EYE_HI = 0xE6FBFFu, PINK = 0xFF7BAFu, DIM = 0x3D6A80u;
  s.fillScreen(BG);
  const int ew = WIDE ? 150 : 124, eh = WIDE ? 190 : 150, gap = WIDE ? 170 : 112, cy = WIDE ? 204 : 208;
  const float breathe = 1.0f + 0.02f * sinf(v.t * 2.2f);
  const int px = (int)(v.lx * (WIDE ? 34 : 26)), py = (int)(v.ly * (WIDE ? 22 : 18));

  for (int i = 0; i < 2; i++) {
    const int cx = W / 2 + (i ? gap : -gap) + px, ey = cy + py;
    const bool arc = v.mood == BM_HAPPY || (v.mood == BM_WINK && i == 1);
    glow(s, cx, ey, ew * 0.95f, EYE, 34);
    if (arc) {  // ^ 모양 웃는 눈
      const float hw = ew * 0.40f, hh = eh * 0.17f;
      s.drawWideLine(cx - hw, ey + hh, cx, ey - hh, 9.0f, EYE);
      s.drawWideLine(cx, ey - hh, cx + hw, ey + hh, 9.0f, EYE);
      s.fillSmoothCircle((int)(cx - hw), (int)(ey + hh), 9, EYE);
      s.fillSmoothCircle((int)(cx + hw), (int)(ey + hh), 9, EYE);
      s.fillSmoothCircle(cx, (int)(ey - hh), 9, EYE);
    } else {
      float w = ew * breathe, h = eh * breathe * v.lid;
      if (v.mood == BM_SURPRISE) { w *= 0.9f; h *= 1.12f; }
      if (v.mood == BM_SLEEPY) h = eh * 0.26f * v.lid + 6;
      if (h < 8) h = 8;
      const int r = (int)fminf(ew * 0.34f, h / 2);
      const int top = ey - (int)(h / 2) + (v.mood == BM_SLEEPY ? (int)(eh * 0.2f) : 0);
      s.fillSmoothRoundRect(cx - (int)(w / 2), top, (int)w, (int)h, r, EYE);
      if (h > ew * 0.5f) {  // 눈동자 반짝임
        s.fillSmoothCircle(cx - (int)(w * 0.17f), top + (int)(h * 0.26f), (int)(ew * 0.1f), EYE_HI);
        s.fillSmoothCircle(cx + (int)(w * 0.14f), top + (int)(h * 0.62f), (int)(ew * 0.045f), EYE_HI);
      }
    }
    if (v.mood != BM_SLEEPY) glow(s, cx + (i ? 12 : -12), ey + (int)(eh * 0.62f), ew * 0.32f, PINK, 70);  // 볼터치
  }

  // 입
  const int mx = W / 2 + px / 2, my = cy + py + (int)(eh * 0.5f) + (WIDE ? 64 : 54), mr = WIDE ? 26 : 22;
  switch (v.mood) {
    case BM_HAPPY:
      s.fillSmoothCircle(mx, my, (int)(mr * 1.15f), EYE);
      s.fillRect(mx - mr * 2, my - mr * 2, mr * 4, mr * 2, BG);
      s.fillSmoothCircle(mx, my + (int)(mr * 0.62f), (int)(mr * 0.5f), PINK);
      s.fillRect(mx - mr * 2, my - mr * 2, mr * 4, mr * 2, BG);
      break;
    case BM_SURPRISE:
      s.fillSmoothCircle(mx, my + 4, (int)(mr * 0.8f), EYE);
      s.fillSmoothCircle(mx, my + 4, (int)(mr * 0.42f), BG);
      break;
    case BM_SLEEPY:
      s.fillSmoothRoundRect(mx - (int)(mr * 0.6f), my, (int)(mr * 1.2f), 6, 3, EYE);
      break;
    default:  // 방긋
      s.fillSmoothCircle(mx, my, mr, EYE);
      s.fillSmoothCircle(mx, my - (int)(mr * 0.55f), mr, BG);
      break;
  }

  // 졸릴 때 zZ
  if (v.mood == BM_SLEEPY) {
    for (int k = 0; k < 3; k++) {
      float ph = fmodf(v.t * 0.5f + k / 3.0f, 1.0f);
      const int zx = W / 2 + gap + (int)(ew * 0.5f) + (int)(ph * 30), zy = cy - (int)(eh * 0.45f) - (int)(ph * 70);
      text(s, FONT_HEAD, k == 1 ? "Z" : "z", zx, zy, mix(EYE_HI, BG, ph), TD::middle_center, 0.8f + 0.5f * ph);
    }
  }

  // 말풍선
  if (!v.msg.empty()) {
    const int tw = textW(s, FONT_BODY, v.msg), bw = tw + 44, bh = 48, bx = W / 2 - bw / 2, by = 26;
    blendRoundRect(s, bx, by, bw, bh, 24, WHITE, 40, 40);
    strokeRoundRect(s, bx, by, bw, bh, 24, WHITE, 120, 40);
    text(s, FONT_BODY, v.msg, W / 2, by + bh / 2 + 1, WHITE, TD::middle_center);
  }
  if (v.hh >= 0) {
    char b[8];
    snprintf(b, sizeof b, "%02d:%02d", v.hh, v.mm);
    text(s, FONT_LABEL, b, W / 2, H - 32, DIM, TD::middle_center);
  }
}

}  // namespace ui
