// 두 화면 크기에서 함께 쓰는 화면: 메뉴(8칸), 오늘의 뉴스 — ui::W, ui::H에 맞춰 배치
#pragma once
#include "news.h"

namespace ui {

static constexpr bool WIDE = (W >= 700);

// ============================================================ 메뉴
enum MenuId { MI_MEAL, MI_SCHED, MI_NEWS, MI_TIMER, MI_PICK, MI_GAME, MI_LINKS, MI_SETTINGS, MI_COUNT };

inline Btn menuRect(int i) {
  if (WIDE) {
    const int w = (W - 40 - 3 * 14) / 4, h = 168;
    return {20 + (i % 4) * (w + 14), 112 + (i / 4) * (h + 14), w, h};
  }
  const int w = 140, h = 112;
  return {16 + (i % 3) * (w + 14), 100 + (i / 3) * (h + 10), w, h};
}
inline void iconBase(Spr& s, int cx, int cy, int r, uint32_t bg) {
  glow(s, cx, cy, r * 1.9f, bg, 70);
  s.fillSmoothCircle(cx, cy, r, bg);
  s.fillSmoothCircle(cx - r / 4, cy - r / 4, r * 5 / 8, mix(bg, WHITE, 0.18f));
  s.fillSmoothCircle(cx, cy, r - 2, bg);
}
inline void menuIcon(Spr& s, MenuId id, int cx, int cy, int r) {
  float k = r / 15.f;
  auto X = [&](float v) { return (int)(cx + v * k); };
  auto Y = [&](float v) { return (int)(cy + v * k); };
  auto Z = [&](float v) { int z = (int)(v * k); return z < 1 ? 1 : z; };
  switch (id) {
    case MI_MEAL: tileIcon(s, TILE_MEAL, cx, cy, r); break;
    case MI_SCHED: tileIcon(s, TILE_SCHED, cx, cy, r); break;
    case MI_TIMER: tileIcon(s, TILE_TIMER, cx, cy, r); break;
    case MI_PICK: tileIcon(s, TILE_PICK, cx, cy, r); break;
    case MI_LINKS: tileIcon(s, TILE_LINKS, cx, cy, r); break;
    case MI_SETTINGS: tileIcon(s, TILE_SETTINGS, cx, cy, r); break;
    case MI_NEWS: {  // 신문
      const uint32_t bg = 0xE64980;
      iconBase(s, cx, cy, r, bg);
      s.fillSmoothRoundRect(X(-9), Y(-8), Z(18), Z(17), Z(2.5f), WHITE);
      s.fillRect(X(-6.5f), Y(-5.5f), Z(6), Z(5), bg);
      s.fillRect(X(1.5f), Y(-5.5f), Z(5), Z(1.6f), bg);
      s.fillRect(X(1.5f), Y(-2), Z(5), Z(1.6f), bg);
      s.fillRect(X(-6.5f), Y(2), Z(13), Z(1.6f), bg);
      s.fillRect(X(-6.5f), Y(5.2f), Z(9), Z(1.6f), bg);
      break;
    }
    case MI_GAME: {  // 풍선
      const uint32_t bg = 0x15AABF;
      iconBase(s, cx, cy, r, bg);
      s.drawWideLine(X(0), Y(4), X(2), Y(11), 0.6f * k, WHITE);
      s.fillSmoothCircle(X(0), Y(-3), Z(7.5f), WHITE);
      s.fillTriangle(X(-2), Y(6), X(2), Y(6), X(0), Y(3), WHITE);
      s.fillSmoothCircle(X(-2.5f), Y(-5.5f), Z(1.8f), bg);
      break;
    }
    default: break;
  }
}
inline void renderMenu(Spr& s, int wday, const std::string& date, int hh, int mm) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 4242u + (uint32_t)wday);
  const int ty = WIDE ? 76 : 66;
  text(s, FONT_SMALL, "황남초등학교", 24, WIDE ? 30 : 28, th.accent2, TD::middle_left);
  text(s, FONT_HEAD, date.empty() ? std::string("메뉴") : date, 22, ty, WHITE, TD::middle_left);
  if (hh >= 0) {
    char b[16];
    snprintf(b, sizeof b, "%02d:%02d", hh % 100, mm % 100);
    text(s, FONT_HEAD, b, W - 22, ty, th.accent2, TD::middle_right);
  }
  static const char* NAMES[MI_COUNT] = {"급식", "오늘 일정", "뉴스", "타이머", "발표 뽑기", "게임", "바로가기", "설정"};
  for (int i = 0; i < MI_COUNT; i++) {
    Btn b = menuRect(i);
    softShadow(s, b.x, b.y + 8, b.w, b.h, 22, 18, 70);
    blendRoundRect(s, b.x, b.y, b.w, b.h, 22, WHITE, 42, 18);
    strokeRoundRect(s, b.x, b.y, b.w, b.h, 22, WHITE, 110, 30);
    if (WIDE) {
      menuIcon(s, (MenuId)i, b.x + b.w / 2, b.y + 66, 34);
      text(s, FONT_LABEL, NAMES[i], b.x + b.w / 2, b.y + 134, WHITE, TD::middle_center);
    } else {
      menuIcon(s, (MenuId)i, b.x + b.w / 2, b.y + 44, 25);
      text(s, FONT_LABEL, NAMES[i], b.x + b.w / 2, b.y + 90, WHITE, TD::middle_center);
    }
  }
}

// ============================================================ 글자 줄바꿈
inline size_t utf8Len(unsigned char c) { return c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1; }

// 폭에 맞춰 최대 maxLines 줄로 나눔 (띄어쓰기에서 우선 나누고, 넘치면 말줄임)
inline std::vector<std::string> wrapText(Spr& s, const uint8_t* f, const std::string& str, int maxW, int maxLines) {
  std::vector<std::string> lines;
  std::string cur;
  size_t i = 0, lastSpace = std::string::npos;
  while (i < str.size()) {
    size_t n = utf8Len((unsigned char)str[i]);
    if (i + n > str.size()) break;
    std::string ch = str.substr(i, n);
    if (textW(s, f, cur + ch) > maxW && !cur.empty()) {
      if ((int)lines.size() == maxLines - 1) {  // 마지막 줄: 말줄임
        while (!cur.empty() && textW(s, f, cur + "…") > maxW) popUtf8(cur);
        cur += "…";
        lines.push_back(cur);
        return lines;
      }
      if (ch != " " && lastSpace != std::string::npos && lastSpace > cur.size() / 2) {
        std::string rest = cur.substr(lastSpace + 1);
        cur.resize(lastSpace);
        lines.push_back(cur);
        cur = rest;
      } else {
        lines.push_back(cur);
        cur.clear();
      }
      lastSpace = std::string::npos;
      if (ch == " ") { i += n; continue; }
    }
    if (ch == " ") lastSpace = cur.size();
    cur += ch;
    i += n;
  }
  if (!cur.empty()) lines.push_back(cur);
  return lines;
}

// ============================================================ 오늘의 뉴스
struct NewsItem { std::string title, source, link; };
static constexpr int NEWS_PER_PAGE = 5, NEWS_ROW_H = 66;
static constexpr Btn NEWS_PREV = {16, 432, 120, 42}, NEWS_NEXT = {W - 136, 432, 120, 42};
inline Btn newsRowRect(int i) { return {22, 84 + i * NEWS_ROW_H, W - 44, NEWS_ROW_H}; }

inline void renderNews(Spr& s, int wday, const std::vector<NewsItem>& items, int page, const std::string& message,
                       const std::string& updated) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 5151u);
  appHeader(s, th, "오늘의 뉴스", updated);
  const int cx = 16, cy = 78, cw = W - 32, ch = NEWS_PER_PAGE * NEWS_ROW_H + 12;
  glassCard(s, cx, cy, cw, ch, 24);
  int pages = ((int)items.size() + NEWS_PER_PAGE - 1) / NEWS_PER_PAGE;
  if (!message.empty()) {
    int lines = 1;
    for (char c : message) if (c == '\n') lines++;
    multiline(s, FONT_LABEL, message, W / 2, cy + ch / 2 - (lines - 1) * 15, 30, WHITE);
  } else {
    for (int i = 0; i < NEWS_PER_PAGE; i++) {
      int idx = page * NEWS_PER_PAGE + i;
      if (idx >= (int)items.size()) break;
      const NewsItem& it = items[idx];
      Btn r = newsRowRect(i);
      if (i > 0) blendRoundRect(s, r.x + 12, r.y, r.w - 24, 1, 0, WHITE, 26, 26);
      const int tx = r.x + 14, tw = r.w - 28;
      int srcW = it.source.empty() ? 0 : textW(s, FONT_BODY, it.source);
      if (srcW > 150) srcW = 0;
      // 넓은 화면: 오른쪽에 언론사 칸. 좁은 화면: 제목 마지막 줄 끝에 자리가 있으면 표시
      int titleW = WIDE && srcW ? tw - 170 : tw;
      std::vector<std::string> ls = wrapText(s, FONT_BODY, it.title, titleW, 2);
      int n = (int)ls.size();
      int y0 = r.y + r.h / 2 - (n - 1) * 13;
      for (int k = 0; k < n; k++) text(s, FONT_BODY, ls[k], tx, y0 + k * 26 + 1, WHITE, TD::middle_left);
      if (srcW) {
        if (WIDE) {
          text(s, FONT_BODY, it.source, r.x + r.w - 14, r.y + r.h / 2 + 1, th.accent2, TD::middle_right);
        } else if (n == 1) {
          if (textW(s, FONT_BODY, ls[0]) + 16 + srcW <= tw) text(s, FONT_BODY, it.source, r.x + r.w - 14, y0 + 1, th.accent2, TD::middle_right);
        } else if (textW(s, FONT_BODY, ls[n - 1]) + 16 + srcW <= tw) {
          text(s, FONT_BODY, it.source, r.x + r.w - 14, y0 + (n - 1) * 26 + 1, th.accent2, TD::middle_right);
        }
      }
    }
  }
  if (pages > 1) {
    button(s, NEWS_PREV, "이전", FONT_LABEL, WHITE, 40, WHITE);
    button(s, NEWS_NEXT, "다음", FONT_LABEL, WHITE, 40, WHITE);
    char b[16];
    snprintf(b, sizeof b, "%d / %d", page + 1, pages);
    text(s, FONT_LABEL, b, W / 2, 453, mix(WHITE, th.bottom, 0.2f), TD::middle_center);
  } else if (message.empty()) {
    text(s, FONT_SMALL, "누르면 USB로 연결된 PC에서 기사가 열려요", W / 2, 453, mix(WHITE, th.bottom, 0.3f), TD::middle_center);
  }
}

// ============================================================ 기사 읽기
enum ArtRowType : uint8_t { ART_TITLE, ART_TEXT, ART_GAP, ART_IMAGE };
struct ArtRow { ArtRowType type; std::string text; int h; };
static constexpr int ART_X = 32, ART_TOP = 78, ART_BOTTOM = 418;
// 아래 버튼 4개: 0 목록, 1 이전, 2 다음, 3 PC 열기
inline Btn artBtn(int i) {
  const int bw = (W - 32 - 24) / 4;
  return {16 + i * (bw + 8), 432, bw, 42};
}
inline std::vector<ArtRow> layoutArticle(Spr& s, const std::string& title, const std::vector<std::string>& paras, int imgH) {
  std::vector<ArtRow> rows;
  const int tw = W - 2 * ART_X - 10;
  if (imgH > 0) {
    rows.push_back({ART_IMAGE, std::string(), imgH});
    rows.push_back({ART_GAP, std::string(), 12});
  }
  for (auto& l : wrapText(s, FONT_MENU, title, tw, 4)) rows.push_back({ART_TITLE, l, 36});
  rows.push_back({ART_GAP, std::string(), 14});
  for (auto& p : paras) {
    for (auto& l : wrapText(s, FONT_BODY, p, tw, 400)) rows.push_back({ART_TEXT, l, 30});
    rows.push_back({ART_GAP, std::string(), 14});
  }
  return rows;
}
// 쪽마다 시작하는 줄 번호
inline std::vector<int> paginate(const std::vector<ArtRow>& rows, int avail) {
  std::vector<int> starts;
  int i = 0, n = (int)rows.size();
  while (i < n) {
    while (i < n && rows[i].type == ART_GAP) i++;
    if (i >= n) break;
    int start = i, sum = 0;
    while (i < n && sum + rows[i].h <= avail) sum += rows[i++].h;
    if (i == start) i++;
    starts.push_back(start);
  }
  if (starts.empty()) starts.push_back(0);
  return starts;
}
inline void renderArticle(Spr& s, int wday, const std::vector<ArtRow>& rows, int from, int to, int page, int pages,
                          const std::string& source, const uint8_t* jpg, size_t jpgLen, int imgW, float imgScale) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 6161u);
  homeButton(s);
  std::string src = source.empty() ? std::string("뉴스") : source;
  float ss = fitText(s, FONT_BODY, src, W - 200, 0.8f);
  text(s, FONT_BODY, src, 74, 40, th.accent2, TD::middle_left, ss);
  char b[16];
  snprintf(b, sizeof b, "%d / %d", (page + 1) % 1000, pages % 1000);
  text(s, FONT_LABEL, b, W - 22, 40, mix(WHITE, th.bottom, 0.2f), TD::middle_right);
  glassCard(s, 16, 64, W - 32, 360, 22);
  int y = ART_TOP;
  for (int i = from; i < to && i < (int)rows.size(); i++) {
    const ArtRow& r = rows[i];
    if (r.type == ART_TITLE) text(s, FONT_MENU, r.text, ART_X, y + r.h / 2 + 1, WHITE, TD::middle_left);
    else if (r.type == ART_TEXT) text(s, FONT_BODY, r.text, ART_X, y + r.h / 2 + 1, mix(WHITE, th.bottom, 0.1f), TD::middle_left);
    else if (r.type == ART_IMAGE && jpg && jpgLen) {
      int iw = (int)(imgW * imgScale);
      s.drawJpg(jpg, jpgLen, (W - iw) / 2, y, 0, 0, 0, 0, imgScale, imgScale);
    }
    y += r.h;
  }
  static const char* LB[4] = {"목록", "이전", "다음", "PC 열기"};
  for (int i = 0; i < 4; i++) {
    bool off = (i == 1 && page <= 0) || (i == 2 && page >= pages - 1);
    button(s, artBtn(i), LB[i], FONT_LABEL, WHITE, off ? 16 : 40, off ? mix(WHITE, th.bottom, 0.6f) : WHITE);
  }
}

}  // namespace ui
