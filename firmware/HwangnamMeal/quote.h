// 오늘의 한마디 화면 — 글귀는 quotes.h(미리 만들어 둔 수백 개)에서 고름
#pragma once
#include "apps.h"

namespace ui {

static constexpr Btn QT_NEXT = WIDE ? Btn{44, 396, 340, 64} : Btn{16, 396, 224, 64};
static constexpr Btn QT_TODAY = WIDE ? Btn{404, 396, 352, 64} : Btn{256, 396, 208, 64};
static constexpr Btn QT_CARD = WIDE ? Btn{24, 84, 752, 292} : Btn{16, 78, 448, 302};

inline void renderQuote(Spr& s, int wday, const std::string& body, const std::string& author, int num, int total, bool today) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 7311u + (uint32_t)wday);
  char b[24];
  snprintf(b, sizeof b, "%d / %d", num, total);
  appHeader(s, th, today ? "오늘의 한마디" : "다른 한마디", b);
  glassCard(s, QT_CARD.x, QT_CARD.y, QT_CARD.w, QT_CARD.h, 26);
  const int padX = WIDE ? 64 : 34;
  const int maxW = QT_CARD.w - padX * 2;
  const int top = QT_CARD.y + (WIDE ? 40 : 44);
  const int authorH = author.empty() ? 20 : 54;
  const int availH = QT_CARD.h - (top - QT_CARD.y) - authorH - 14;
  // 큰 글씨부터 시도해 카드 안에 들어가는 가장 큰 크기를 고름
  static const float SC[4] = {1.5f, 1.3f, 1.15f, 1.0f};
  std::vector<std::string> lines;
  float sc = 1.0f;
  for (int k = 0; k < 4; k++) {
    lines = wrapText(s, FONT_MENU, body, (int)(maxW / SC[k]), 12);
    sc = SC[k];
    if ((int)(lines.size() * 40 * sc) <= availH) break;
  }
  const int lh = (int)(40 * sc);
  const int blockH = (int)lines.size() * lh;
  int y = top + (availH - blockH) / 2 + lh / 2;
  const int cx = QT_CARD.x + QT_CARD.w / 2;
  // 큰따옴표 장식
  bigText(s, FONT_MENU, "\xE2\x80\x9C", QT_CARD.x + 38, QT_CARD.y + 34, 2.6f, th.accent2, 80);
  for (auto& ln : lines) {
    if (sc > 1.0f) bigText(s, FONT_MENU, ln, cx, y, sc, WHITE, maxW);
    else text(s, FONT_MENU, ln, cx, y, WHITE, TD::middle_center);
    y += lh;
  }
  if (!author.empty()) text(s, FONT_BODY, "- " + author, QT_CARD.x + QT_CARD.w - padX + 10, QT_CARD.y + QT_CARD.h - 40, th.accent2, TD::middle_right);
  button(s, QT_NEXT, "다른 한마디", FONT_LABEL, th.accent, 255, th.bottom);
  button(s, QT_TODAY, "오늘의 한마디", FONT_LABEL, WHITE, 40, WHITE);
}

}  // namespace ui
