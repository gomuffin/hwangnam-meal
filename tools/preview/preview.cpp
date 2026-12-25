// PC에서 펌웨어 UI 코드를 그대로 실행해 화면 미리보기 PNG/GIF 프레임을 만드는 도구
// 빌드: tools/preview/build.sh
#include <LovyanGFX.hpp>
#include <cstdio>
#include <string>
#include "../../firmware/HwangnamMeal/game.h"
#include "../../firmware/HwangnamMeal/article.h"
#include "../../firmware/HwangnamMeal/clocks.h"
#include <cstring>
#include "../../firmware/HwangnamMeal/photoframe.h"
#include "../../firmware/HwangnamMeal/moods.h"
#include "../../firmware/HwangnamMeal/weather.h"
#include "../../firmware/HwangnamMeal/buddy.h"
#include "../../firmware/HwangnamMeal/detail.h"
#include "../../firmware/HwangnamMeal/wifi_ui.h"
#include "../../firmware/HwangnamMeal/quote.h"
#include "../../firmware/HwangnamMeal/quotes.h"
#include <fstream>
#include <sstream>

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

  // ---- 메뉴와 앱 화면
  ui::renderMenu(s, 1, "12월 7일 월요일", 11, 52); dump(s, out + "/home.rgb");
  { std::vector<std::string> nm = {"KBS 클래식FM","KBS 쿨FM","MBC FM4U","SBS 파워FM","CBS 표준FM","CBS 음악FM","EBS FM","YTN 뉴스FM","TBS FM","국악방송","안동MBC FM4U","SomaFM Groove Salad"}; ui::renderRadio(s, 2, nm, 0, 2, 6, "Artist - 노래 제목 Song Title", "버퍼 72% · 신호 -61"); dump(s, out + "/rad.rgb"); }
  { static const char* N[2] = {"소리 테스트", "인터넷 라디오"}; static const char* D[2] = {"스피커가 나오는지 확인", "방송 듣기"}; ui::renderClassHub(s, 2, N, D, 2, "소리"); dump(s, out + "/hub.rgb"); }
  ui::renderSound(s, 2, 6, true, "버튼을 눌러 소리를 들어 보세요"); dump(s, out + "/snd.rgb");
  ui::renderMenu(s, 2, "12월 16일 수요일", 20, 15); dump(s, out + "/menu.rgb");
  for (int st = 5; st <= 10; st++) {
    ui::drawMoodNew(s, st, 1.0f, 47000);
    dump(s, out + "/md" + std::to_string(st) + ".rgb");
  }
  for (int st = 4; st < ui::CKS_COUNT; st++) {
    ui::renderClockStyleBase(s, st, 2, 20795);
    ui::drawClockStyle(s, st, 2, true, 15, 27, 33, "12월 8일 화요일", 20795);
    dump(s, out + "/ck" + std::to_string(st) + ".rgb");
  }
  {
    const char* cn[] = {"시간표", "알림장", "모둠 뽑기", "칭찬 스티커"};
    const char* cs[] = {"카운트다운", "오늘 전달 사항", "모둠 섞기", "모둠 점수판"};
    ui::renderClassHub(s, 1, cn, cs, 4); dump(s, out + "/cl_hub.rgb");
    ui::TtView v; v.state = 1; v.cur = 2; v.remain = 1234;
    const char* sj[] = {"국어", "수학", "과학", "체육", "사회", "창체"};
    for (int i = 0; i < 6; i++) { v.subj[i] = sj[i]; v.sm[i] = 540 + i * 50 + (i >= 4 ? 50 : 0); v.em[i] = v.sm[i] + 40; }
    ui::renderTtBase(s, 1); ui::drawTt(s, 1, v); dump(s, out + "/cl_tt.rgb");
    ui::renderMemo(s, 1, "12월 7일 월요일", "내일 준비물: 색연필, 가위, 풀\n오늘 숙제: 수학익힘 30쪽\n\n금요일 현장체험학습 동의서 제출"); dump(s, out + "/cl_memo.rgb");
    std::vector<std::string> gm = {"김하늘, 이바다, 박구름, 최나무, 정별", "강산, 윤슬, 한결, 서진, 도윤", "하준, 지우, 서연, 민준, 예은", "시우, 아린, 건우, 소율, 이안", "유나, 지호, 채원, 태오, 나은"};
    ui::renderGroups(s, 1, 5, gm, true); dump(s, out + "/cl_gm.rgb");
    int sc[6] = {3, 5, 0, 12, 7, 1};
    ui::renderStickers(s, 1, sc); dump(s, out + "/cl_stk.rgb");
    {
      std::vector<ui::MaRow> rows(5);
      rows[0].kind = 0; rows[0].text = "오늘 급식 어땠어요?";
      rows[1].kind = 1; rows[1].text = "맛있어요"; rows[1].value = "12";
      rows[2].kind = 3; rows[2].text = "토의 시간"; rows[2].value = "02:59"; rows[2].b1 = "멈춤";
      rows[3].kind = 4; rows[3].text = "청소 구역"; rows[3].value = "칠판"; rows[3].b1 = "뽑기";
      rows[4].kind = 2; rows[4].text = "처음부터";
      ui::renderMyApp(s, 1, "급식 투표", rows); dump(s, out + "/cl_app.rgb");
    }
  }
  for (int md = 0; md < 5; md++) {
    pf::drawMood(s, md, 0.85f, 3000 + md * 20000, ui::W, ui::H);
    ui::text(s, FONT_LABEL, "23:41", ui::W / 2, ui::H - 34, pf::toU32({255, 240, 220}, 0.5f), ui::TD::middle_center);
    ui::text(s, FONT_LABEL, "23:41", ui::W / 2, 60, 0xFFF0DC, ui::TD::middle_center);
    ui::text(s, FONT_LABEL, "23:41", ui::W / 2, 120, 0x808080, ui::TD::middle_center);
    dump(s, out + "/mood" + std::to_string(md) + ".rgb");
  }
  {
    pf::drawMood(s, 4, 0.9f, 41000, ui::W, ui::H);
    for (int d = 0; d < 4; d++) { static const int DX[4] = {-3, 3, 0, 0}, DY[4] = {0, 0, -3, 3}; ui::text(s, FONT_CLOCK, "23:41", ui::W / 2 + DX[d], ui::H / 2 - 18 + DY[d], pf::toU32({120, 150, 230}, 0.2f), ui::TD::middle_center); }
    ui::text(s, FONT_CLOCK, "23:41", ui::W / 2, ui::H / 2 - 18, pf::toU32({215, 228, 255}, 0.72f), ui::TD::middle_center);
    ui::text(s, FONT_LABEL, "12월 7일 월요일", ui::W / 2, ui::H / 2 + 68, pf::toU32({150, 170, 215}, 0.63f), ui::TD::middle_center);
    dump(s, out + "/moodclock.rgb");
  }
  {
    ui::WxData d;
    d.place = "경주"; d.temp = 7.4f; d.feels = 4.6f; d.wind = 2.3f; d.hum = 58; d.code = 2; d.tmax = 11.2f; d.tmin = -1.3f; d.popMax = 40; d.hourNow = 14;
    int codes[8] = {2, 3, 61, 63, 71, 95, 0, 45};
    for (int i = 0; i < 24; i++) {
      ui::WxHour h; h.hour = (14 + i) % 24; h.day = (14 + i) >= 24; h.temp = 8 - i * 0.3f; h.hum = 50 + i; h.pop = (i * 9) % 80; h.code = codes[i % 8];
      d.hours.push_back(h);
    }
    ui::renderWeather(s, 1, d, 0, "", "방금 받음"); dump(s, out + "/weather.rgb");
    ui::renderWeather(s, 1, d, 1, "", "5분 전"); dump(s, out + "/weather2.rgb");
  }
  {
    ui::renderQuote(s, 1, QUOTES[2].t, QUOTES[2].a, 3, QUOTE_N, true); dump(s, out + "/quote1.rgb");
    ui::renderQuote(s, 3, QUOTES[0].t, QUOTES[0].a, 1, QUOTE_N, false); dump(s, out + "/quote2.rgb");
    ui::renderQuote(s, 4, "미래는 약한 사람에게는 불가능이고, 겁 많은 사람에게는 알 수 없는 것이며, 용감한 사람에게는 기회이다.", "빅토르 위고", 9, QUOTE_N, true); dump(s, out + "/quote3.rgb");
  }
  {
    ui::BuddyView v; v.hh = 12; v.mm = 41; v.t = 3; v.msg = "점심 맛있게 드세요!"; v.lx = 0.6f; v.ly = -0.3f;
    ui::renderBuddy(s, v); dump(s, out + "/buddy1.rgb");
    v.mood = ui::BM_HAPPY; v.msg = ""; ui::renderBuddy(s, v); dump(s, out + "/buddy2.rgb");
    v.mood = ui::BM_SLEEPY; v.lx = 0; v.ly = 0.3f; v.t = 5; ui::renderBuddy(s, v); dump(s, out + "/buddy3.rgb");
    v.mood = ui::BM_SURPRISE; v.ly = 0; ui::renderBuddy(s, v); dump(s, out + "/buddy4.rgb");
  }
  {
    std::vector<ui::WifiNet> nets = {{"hwangnam-teacher", -48, true}, {"KT_GiGA_2G_Wave2_4F21", -61, true}, {"황남초 방과후", -67, true}, {"iptime-guest", -72, false}, {"U+Net7A12", -80, true}, {"SK_WiFiGIGA1A2C", -84, true}};
    ui::renderWifiList(s, 1, nets, 0, "hwangnam-teacher", ""); dump(s, out + "/wifi1.rgb");
    ui::KbState st; st.shift = true;
    ui::renderWifiKeyboard(s, 1, false, "KT_GiGA_2G_Wave2_4F21", "Mypass2026!", st, ""); dump(s, out + "/wifi2.rgb");
  }
  ui::renderStatus(s, 1, ui::ICON_ERROR, "사진이 없어요", "[설정]에서 사진을 올려 주세요"); dump(s, out + "/frame_empty.rgb");
  {
    std::vector<ui::NewsItem> news;
    auto N = [&](const char* t, const char* src) { ui::NewsItem n; n.title = t; n.source = src; n.link = "https://news.example.com/a"; news.push_back(n); };
    N("예시 제목: 내년부터 초등학교 과학 수업에 인공지능 실험 도구 도입된다", "예시일보");
    N("예시 제목: 경주 지역 주말 날씨 맑고 포근… 나들이객 늘 듯", "예시뉴스");
    N("예시 제목: 겨울방학 앞두고 전국 과학관 체험 프로그램 접수 시작", "예시신문");
    N("예시 제목: 짧은 제목", "예시방송");
    N("예시 제목: 우주 망원경이 포착한 새로운 은하 사진 공개, 천문학계 '주목'", "예시과학");
    N("여섯 번째", "예시일보"); N("일곱 번째", "예시일보");
    ui::renderNews(s, 1, news, 0, "", "방금 받음"); dump(s, out + "/news.rgb");
  }
  {
    LGFX_Sprite gb; gb.setColorDepth(16); gb.createSprite(ui::W, ui::H);
    game::renderBase(gb);
    static game::Game g;
    auto shot = [&](const std::string& name) { memcpy(s.getBuffer(), gb.getBuffer(), ui::W * ui::H * 2); g.render(s); dump(s, out + name); };
    for (int i = 0; i < 90; i++) g.update(1 / 30.f, false, 0, 0);
    shot("/game_ready.rgb");
    ui::Btn mb = g.mainButton();
    g.update(1 / 30.f, true, mb.x + 10, mb.y + 10);
    int pops = 0;
    for (int i = 0; i < 30 * 14; i++) {
      bool pressed = false; int tx = 0, ty = 0;
      if (i % 9 == 0) for (auto& b : g.b) if (b.on && b.kind != game::BOMB && b.y < ui::H - 60 && b.y > 90) { pressed = true; tx = (int)b.x; ty = (int)b.y; pops++; break; }
      g.update(1 / 30.f, pressed, tx, ty);
      if (i == 30 * 9 + 2) shot("/game_play.rgb");
    }
    char nm[40];
    for (int k = 0; k < 24; k++) {
      bool pressed = false; int tx = 0, ty = 0;
      if (k % 6 == 0) for (auto& b : g.b) if (b.on && b.kind != game::BOMB && b.y < ui::H - 60 && b.y > 90) { pressed = true; tx = (int)b.x; ty = (int)b.y; break; }
      g.update(1 / 20.f, pressed, tx, ty);
      snprintf(nm, sizeof nm, "/gplay_%02d.rgb", k); shot(nm);
    }
    while (g.state == game::PLAY) g.update(1 / 20.f, false, 0, 0);
    for (int i = 0; i < 40; i++) g.update(1 / 30.f, false, 0, 0);
    shot("/game_over.rgb");
    printf("game score=%d pops=%d\n", g.score, pops);
  }
  ui::renderTimer(s, 1, true, false, 5);
  ui::drawTimerDynamic(s, 1, 187000, 300000, true, false, false); dump(s, out + "/timer.rgb");
  ui::renderTimer(s, 1, false, true, 5);
  ui::drawTimerDynamic(s, 1, 0, 300000, false, true, true); dump(s, out + "/timer_done.rgb");
  std::vector<ui::Event> ev;
  auto E = [&](const char* a, const char* b, const char* t, bool all) { ui::Event e; e.start = a; e.end = b; e.title = t; e.allDay = all; ev.push_back(e); };
  E("", "", "과학실 안전 점검 주간", true);
  E("08:40", "09:00", "교직원 회의", false);
  E("10:40", "12:10", "5학년 과학 - 태양계와 별", false);
  E("13:10", "14:40", "6학년 실과 - 로봇 만들기", false);
  E("15:00", "16:00", "STEAM 동아리", false);
  E("16:30", "17:00", "학부모 상담", false);
  ui::renderSchedule(s, 1, false, "12월 7일 월요일", ev, "", 11 * 60 + 52); dump(s, out + "/schedule.rgb");
  ui::renderSchedule(s, 1, false, "12월 7일 월요일", {}, "달력이 아직 연결되지 않았어요\n설정 메뉴에서 달력 주소를 넣어 주세요", -1); dump(s, out + "/schedule_none.rgb");
  {
    std::string lab[7] = {"오늘", "내일", "수 12/9", "목 12/10", "금 12/11", "토 12/12", "일 12/13"};
    std::vector<ui::Event> wk[7];
    wk[0] = ev; wk[1].push_back(ev[1]); wk[3].push_back(ev[3]); wk[3].push_back(ev[4]); wk[5].push_back(ev[0]);
    for (int i = 0; i < 7; i++) for (auto& x : wk[i]) { x.pri = "1순위"; x.hasCheck = true; x.done = (i % 2 == 1); }
    ui::renderWeek(s, 1, lab, wk, "", "할 일 보기"); dump(s, out + "/week.rgb");
    std::vector<ui::TodoItem> td;
    const char* T[] = {"학부모 상담 자료 준비하기", "과학실 현미경 점검", "생활기록부 입력", "STEAM 부품 주문", "교무회의 안건 제출"};
    for (int i = 0; i < 5; i++) { ui::TodoItem t; t.title = T[i]; t.due = i % 2 ? "12/9" : ""; t.pri = i % 2 ? "2순위" : "1순위"; td.push_back(t); }
    ui::renderTodo(s, 1, td, "", "오늘 보기"); dump(s, out + "/todo.rgb");
    ui::Detail dd; dd.title = "230만원 어떻게 쓰지? 과학실 현미경과 실험 도구 구매 계획"; dd.when = "12월 7일 월요일 · 13:10~14:00"; dd.pri = "1순위"; dd.tag = "학교업무, 회의"; dd.hasCheck = true; dd.id = "x";
    dd.notes = "상세내용: 12월 중순까지 정산서 제출\n비고: 담당자 확인 후 예산 사용 계획서를 함께 올려야 하며 영수증을 반드시 첨부할 것";
    ui::renderDetail(s, 1, dd, ""); dump(s, out + "/detail.rgb");
  }
  ui::renderPicker(s, 1, 17, 25, true);
  ui::drawPickResult(s, 1, 14, "", true, false); dump(s, out + "/picker.rgb");
  ui::renderPicker(s, 1, 17, 25, true);
  ui::drawPickResult(s, 1, 7, "김하늘", true, false); dump(s, out + "/picker_name.rgb");
  ui::renderPicker(s, 1, 25, 25, true);
  ui::drawPickResult(s, 1, 0, "", false, false); dump(s, out + "/picker_idle.rgb");
  std::vector<ui::Link> links = {{"급식 설치 사이트", "https://gomuffin.github.io/hwangnam-meal/"}, {"학급 누리집", "https://www.example.com/class"},
                                 {"과학 영상", "https://www.youtube.com/watch?v=example"}, {"과제 제출", "https://forms.example.com/abc"}};
  ui::renderLinks(s, 1, links); dump(s, out + "/links.rgb");
  ui::renderQR(s, 1, links[0]); dump(s, out + "/qr.rgb");
  ui::renderSettings(s, 1, true, "Hwangnam_2G", "http://192.168.0.37", "4821", "1.0.3"); dump(s, out + "/settings.rgb");

  for (int st = 0; st < ui::CKS_COUNT; st++) {
    int days = daysFromCivil(2026, 12, 6);
    ui::renderClockStyleBase(s, st, 0, days);
    ui::drawClockStyle(s, st, 0, true, 10, 8, 37, "12월 6일 일요일", days);
    char nm[32]; snprintf(nm, sizeof nm, "/clock%d.rgb", st); dump(s, out + nm);
  }
  {  // 기사 읽기: 예시 HTML을 해석해 그림과 함께 표시
    std::string html = "<html><head><meta charset=\"utf-8\"><meta property=\"og:image\" content=\"https://img.example.com/a.jpg\">"
      "<meta property=\"og:description\" content=\"요약 문장\"><style>p{color:red}</style><script>var x='<p>가짜 문단입니다 가짜 문단입니다 가짜 문단입니다</p>';</script></head><body>"
      "<p>짧은 줄</p>"
      "<p>(예시=가나뉴스) 홍길동 기자 = 이 글은 화면 배치를 확인하기 위한 <b>예시 기사</b>입니다. 실제 기사가 아니며, 본문을 문단 단위로 추려 내는 기능을 시험합니다.</p>"
      "<P class=\"x\">둘째 문단입니다. 긴 문장이 화면 폭에 맞게 여러 줄로 나뉘는지, 띄어쓰기에서 자연스럽게 줄이 바뀌는지 확인합니다. &quot;따옴표&quot;와 &amp; 기호도 제대로 나와야 합니다.</P>"
      "<p>셋째 문단입니다. 쪽이 넘어가는 것을 보기 위해 내용을 조금 더 길게 적습니다. 이전과 다음 버튼으로 쪽을 넘기고, 목록 버튼으로 뉴스 목록에 돌아갑니다.</p>"
      "<p>넷째 문단입니다. 대표 사진이 있으면 본문 위에 표시되고, 풀 수 없는 형식이면 글만 나옵니다. 이 문단까지 나오면 두 번째 쪽으로 넘어갑니다.</p>"
      "<p>hong@example.com 무단 전재 및 재배포 금지 무단 전재 및 재배포 금지</p></body></html>";
    Article a;
    bool ok = parseArticle(html, a);
    printf("article ok=%d paras=%d image=%s\n", ok, (int)a.paras.size(), a.image.c_str());
    std::ifstream jf("/tmp/sample.jpg", std::ios::binary);
    std::stringstream ss; ss << jf.rdbuf();
    std::string jpg = ss.str();
    int w = 0, h = 0; bool prog = false;
    bool jok = jpegInfo((const uint8_t*)jpg.data(), jpg.size(), w, h, prog);
    float sc = (float)(ui::W - 80) / w, sh = 190.f / h; if (sh < sc) sc = sh; if (sc > 1) sc = 1;
    printf("jpeg ok=%d %dx%d prog=%d scale=%.3f\n", jok, w, h, prog, sc);
    auto rows = ui::layoutArticle(s, "예시 제목: 긴 제목이 여러 줄로 나뉘어 표시되는지 확인하는 기사", a.paras, (int)(h * sc));
    auto pg = ui::paginate(rows, ui::ART_BOTTOM - ui::ART_TOP);
    printf("rows=%d pages=%d\n", (int)rows.size(), (int)pg.size());
    for (int k = 0; k < (int)pg.size() && k < 2; k++) {
      int to = k + 1 < (int)pg.size() ? pg[k + 1] : (int)rows.size();
      ui::renderArticle(s, 1, rows, pg[k], to, k, (int)pg.size(), "가나뉴스", (const uint8_t*)jpg.data(), jpg.size(), w, sc);
      dump(s, out + (k == 0 ? "/article1.rgb" : "/article2.rgb"));
    }
  }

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
