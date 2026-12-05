// PC에서 펌웨어 UI 코드를 그대로 실행해 화면 미리보기 PNG/GIF 프레임을 만드는 도구
// 빌드: tools/preview/build.sh
#include <LovyanGFX.hpp>
#include <cstdio>
#include <string>
#include "../../firmware/HwangnamMeal/ui.h"

static void dump(LGFX_Sprite& s, const std::string& path) {
  FILE* f = fopen(path.c_str(), "wb");
  uint16_t* p = (uint16_t*)s.getBuffer();
  for (int i = 0; i < ui::W * ui::H; i++) {
    int r, g, b;
    ui::unpack(p[i], r, g, b);
    uint8_t px3[3] = {(uint8_t)r, (uint8_t)g, (uint8_t)b};
    fwrite(px3, 1, 3, f);
  }
  fclose(f);
}

static Meal sample(const char* ymd, const char* dish, const char* cal, const char* ntr) {
  Meal m;
  parseMeal(ymd, "중식", dish, cal, ntr, m);
  return m;
}

static float easeOut(float t) { t = t < 0 ? 0 : (t > 1 ? 1 : t); float u = 1 - t; return 1 - u * u * u; }

int main(int argc, char** argv) {
  std::string out = argc > 1 ? argv[1] : "out";
  LGFX_Sprite s, base, frame;
  for (auto* sp : {&s, &base, &frame}) { sp->setColorDepth(16); sp->createSprite(ui::W, ui::H); }
  ui::detectByteOrder(s);
  printf("swap=%d\n", ui::g_swap);

  // 예시 데이터 (2026-11-30 황남초 실제 메뉴 일부 + 예시)
  Meal m1 = sample("20261207",
                   "흑미잡곡밥 <br/>쇠고기국 (5.6.16)<br/>양념꼬치어묵 (1.5.6.12.13)<br/>콩강정멸치조림 (5.6.13)<br/>베이컨나물전 (1.5.6.10)<br/>배추겉절이 (9.13)<br/>깍두기 (9.13)<br/>귤(황금향)<br/>우유 (2)",
                   "617.1 Kcal", "탄수화물(g) : 98.8<br/>단백질(g) : 24.2<br/>지방(g) : 13.5<br/>비타민A(R.E) : 111.3");
  Meal m2 = sample("20261208",
                   "카레라이스 (1.2.5.6.10.12.13)<br/>유부된장국 (5.6.9.13)<br/>치킨너겟&케첩 (1.5.6.12.13.15)<br/>시금치나물 (5.6.13)<br/>배추김치 (9.13)<br/>초코우유 (2)",
                   "702.4 Kcal", "탄수화물(g) : 105.2<br/>단백질(g) : 28.9<br/>지방(g) : 17.1");
  Meal m3 = sample("20261209",
                   "기장밥<br/>순두부찌개 (5.6.9.10.13)<br/>돈육불고기 (5.6.10.13)<br/>잔치국수 (1.5.6.13)<br/>청포도<br/>요구르트 (2)",
                   "655 Kcal", "탄수화물(g) : 91.0<br/>단백질(g) : 30.1<br/>지방(g) : 15.0");

  int today = daysFromCivil(2026, 12, 7);
  ui::PageCtx c; c.todayDays = today; c.count = 3;

  c.index = 0; ui::renderMeal(s, m1, c, true, 1, true);
  ui::drawSmallClock(s, 11, 52, ui::themeFor(m1.wday)); dump(s, out + "/meal_today.rgb");
  c.index = 1; ui::renderMeal(s, m2, c, true, 1, true);
  ui::drawSmallClock(s, 11, 52, ui::themeFor(m2.wday)); dump(s, out + "/meal_tomorrow.rgb");
  c.index = 2; ui::renderMeal(s, m3, c, true, 1, true);
  ui::drawSmallClock(s, 11, 52, ui::themeFor(m3.wday)); dump(s, out + "/meal_wed.rgb");

  int sat = daysFromCivil(2026, 12, 5);
  ui::PageCtx c2; c2.todayDays = sat; c2.index = 0; c2.count = 4;
  ui::renderNoMeal(s, sat, &m1, c2);
  ui::drawBigClock(s, 20, 47, 0, ui::themeFor(6)); dump(s, out + "/nomeal.rgb");

  ui::renderStatus(s, 1, ui::ICON_WIFI, "Wi-Fi 설정이 필요해요", "USB를 연결한 채로 설치 사이트에서\n[Wi-Fi 연결]을 눌러 주세요");
  dump(s, out + "/wifi.rgb");
  ui::renderStatus(s, 1, ui::ICON_BOWL, "황남초 급식", "오늘은 뭐 먹지?");
  dump(s, out + "/splash.rgb");
  ui::renderStatus(s, 4, ui::ICON_SPINNER, "급식 정보 불러오는 중", "NEIS 교육정보 개방 포털");
  ui::drawSpinner(s, ui::themeFor(4), 0.1f);
  dump(s, out + "/loading.rgb");

  // 등장 애니메이션 프레임 (펌웨어 playIntro와 동일 로직)
  c.index = 0;
  ui::renderMeal(base, m1, c, false, 0, false);
  ui::renderMeal(s, m1, c, true, 1, true);
  ui::RowLayout L = ui::rowLayout((int)m1.items.size());
  uint16_t* fb = (uint16_t*)frame.getBuffer();
  uint16_t* bb = (uint16_t*)base.getBuffer();
  uint16_t* sb = (uint16_t*)s.getBuffer();
  int fi = 0;
  for (float t = 0; t <= 1400; t += 50, fi++) {
    memcpy(fb, bb, ui::W * ui::H * 2);
    for (int i = 0; i < L.n; i++) {
      float e = easeOut((t - 120 - i * 70) / 420.f);
      if (e <= 0) continue;
      int x, y, w, h; ui::rowRect(L, i, x, y, w, h);
      int dx = (int)((1 - e) * 40), a = (int)(e * 255);
      for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++) {
          int sx = xx - dx;
          uint16_t src = (sx >= x) ? sb[yy * ui::W + sx] : bb[yy * ui::W + xx];
          if (a >= 255) { fb[yy * ui::W + xx] = src; continue; }
          int r, g, b; ui::unpack(src, r, g, b); ui::blendPx(fb[yy * ui::W + xx], r, g, b, a);
        }
    }
    ui::drawKcal(frame, m1, ui::themeFor(m1.wday), easeOut(t / 900.f), true);
    ui::drawSmallClock(frame, 11, 52, ui::themeFor(m1.wday));
    char nm[64]; snprintf(nm, sizeof nm, "/intro_%02d.rgb", fi);
    dump(frame, out + nm);
  }
  printf("frames=%d\n", fi);
  return 0;
}
