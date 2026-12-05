// 오늘의 날씨 — 현재 날씨, 시간대별 기온·강수확률·습도, 오늘 최고/최저
// 자료: Open-Meteo (무료, 인증키 필요 없음)
#pragma once
#include "apps.h"
#include <math.h>

namespace ui {

struct WxHour { int key = 0, hour = 0, day = 0, hum = 0, pop = 0, code = 0; float temp = 0; };
struct WxData {
  std::string place;
  float temp = 0, feels = 0, wind = 0, tmax = 0, tmin = 0;
  int hum = 0, code = 0, popMax = 0, hourNow = 12;
  std::vector<WxHour> hours;  // 화면에 보이는 시간대(지금 시각부터 24시간)
  std::vector<WxHour> all;    // 받아 온 전체 시간대(오늘 0시부터 이틀치)
  int hourFetch = -1;         // 자료를 받은 시각(시)
};

enum WxKind { WX_SUN, WX_MOON, WX_PARTLY, WX_CLOUD, WX_FOG, WX_RAIN, WX_SNOW, WX_STORM };

static constexpr int WX_PER_PAGE = WIDE ? 8 : 6;
static constexpr Btn WX_PREV = WIDE ? Btn{640, 86, 62, 32} : Btn{320, 284, 62, 32};
static constexpr Btn WX_NEXT = WIDE ? Btn{710, 86, 62, 32} : Btn{390, 284, 62, 32};

inline int wxPages(const WxData& d) { return ((int)d.hours.size() + WX_PER_PAGE - 1) / WX_PER_PAGE; }

inline WxKind wxKind(int code, bool night) {
  if (code == 0) return night ? WX_MOON : WX_SUN;
  if (code <= 2) return WX_PARTLY;
  if (code == 3) return WX_CLOUD;
  if (code == 45 || code == 48) return WX_FOG;
  if ((code >= 71 && code <= 77) || code == 85 || code == 86) return WX_SNOW;
  if (code >= 95) return WX_STORM;
  return WX_RAIN;
}
inline const char* wxText(int code) {
  if (code == 0) return "맑음";
  if (code == 1) return "대체로 맑음";
  if (code == 2) return "구름 조금";
  if (code == 3) return "흐림";
  if (code == 45 || code == 48) return "안개";
  if (code >= 51 && code <= 57) return "이슬비";
  if (code == 66 || code == 67) return "진눈깨비";
  if (code >= 61 && code <= 65) return "비";
  if (code >= 71 && code <= 77) return "눈";
  if (code >= 80 && code <= 82) return "소나기";
  if (code == 85 || code == 86) return "눈 소나기";
  if (code >= 95) return "뇌우";
  return "흐림";
}

inline void wxCloud(Spr& s, int cx, int cy, int r, uint32_t c) {
  s.fillSmoothCircle(cx - (int)(r * 0.42f), cy + (int)(r * 0.10f), (int)(r * 0.40f), c);
  s.fillSmoothCircle(cx + (int)(r * 0.02f), cy - (int)(r * 0.18f), (int)(r * 0.52f), c);
  s.fillSmoothCircle(cx + (int)(r * 0.50f), cy + (int)(r * 0.12f), (int)(r * 0.38f), c);
  s.fillSmoothRoundRect(cx - (int)(r * 0.80f), cy + (int)(r * 0.08f), (int)(r * 1.58f), (int)(r * 0.44f), (int)(r * 0.22f), c);
}
inline void wxSun(Spr& s, int cx, int cy, int r) {
  glow(s, cx, cy, r * 1.25f, 0xFFC93Cu, 70);
  for (int i = 0; i < 8; i++) {
    float a = i * 0.7853982f;
    s.drawWideLine(cx + cosf(a) * r * 0.72f, cy + sinf(a) * r * 0.72f, cx + cosf(a) * r * 0.98f, cy + sinf(a) * r * 0.98f,
                   1.0f + r / 16.0f, 0xFFB020u);
  }
  s.fillSmoothCircle(cx, cy, (int)(r * 0.48f), 0xFFD04Au);
}
inline void wxMoon(Spr& s, int cx, int cy, int r, uint32_t bg) {
  s.fillSmoothCircle(cx, cy, (int)(r * 0.62f), 0xF4E7B0u);
  s.fillSmoothCircle(cx + (int)(r * 0.30f), cy - (int)(r * 0.20f), (int)(r * 0.52f), bg);
}
// r = 아이콘 반지름(크기), bg = 달 모양을 오려낼 배경색
inline void drawWxIcon(Spr& s, int cx, int cy, int r, int code, bool night, uint32_t bg) {
  switch (wxKind(code, night)) {
    case WX_SUN: wxSun(s, cx, cy, r); break;
    case WX_MOON: wxMoon(s, cx, cy, r, bg); break;
    case WX_PARTLY:
      if (night) wxMoon(s, cx - (int)(r * 0.28f), cy - (int)(r * 0.3f), (int)(r * 0.85f), bg);
      else wxSun(s, cx - (int)(r * 0.3f), cy - (int)(r * 0.3f), (int)(r * 0.72f));
      wxCloud(s, cx + (int)(r * 0.1f), cy + (int)(r * 0.22f), (int)(r * 0.92f), 0xEAF0FAu);
      break;
    case WX_CLOUD: wxCloud(s, cx, cy, (int)(r * 1.05f), 0xDCE5F4u); break;
    case WX_FOG:
      wxCloud(s, cx, cy - (int)(r * 0.25f), (int)(r * 0.95f), 0xD3DCEBu);
      for (int i = 0; i < 3; i++)
        s.drawWideLine(cx - r * 0.62f + (i % 2) * r * 0.15f, cy + r * (0.45f + i * 0.22f), cx + r * 0.62f - (i % 2) * r * 0.15f,
                       cy + r * (0.45f + i * 0.22f), 1.0f + r / 18.0f, 0xC3CEE2u);
      break;
    case WX_RAIN:
      wxCloud(s, cx, cy - (int)(r * 0.22f), (int)(r * 0.95f), 0xC7D4ECu);
      for (int i = 0; i < 3; i++)
        s.drawWideLine(cx - r * 0.42f + i * r * 0.42f, cy + r * 0.42f, cx - r * 0.55f + i * r * 0.42f, cy + r * 0.86f, 1.2f + r / 16.0f, 0x62B4FFu);
      break;
    case WX_SNOW:
      wxCloud(s, cx, cy - (int)(r * 0.22f), (int)(r * 0.95f), 0xD9E3F5u);
      for (int i = 0; i < 3; i++)
        s.fillSmoothCircle(cx - (int)(r * 0.45f) + (int)(i * r * 0.45f), cy + (int)(r * (i == 1 ? 0.82f : 0.62f)), 1 + (int)(r * 0.1f), WHITE);
      break;
    case WX_STORM:
      wxCloud(s, cx, cy - (int)(r * 0.25f), (int)(r * 0.95f), 0x9FACC8u);
      s.fillTriangle(cx + r * 0.14f, cy + r * 0.08f, cx - r * 0.24f, cy + r * 0.56f, cx + r * 0.04f, cy + r * 0.56f, 0xFFD43Bu);
      s.fillTriangle(cx - r * 0.02f, cy + r * 0.44f, cx + r * 0.24f, cy + r * 0.44f, cx - r * 0.14f, cy + r * 0.92f, 0xFFD43Bu);
      break;
  }
}

inline std::string wxNum(float v) {
  char b[16];
  int n = (int)lroundf(v);
  snprintf(b, sizeof b, "%d", n);
  return b;
}
inline std::string wxDeg(float v) { return wxNum(v) + "°"; }

inline void renderWeather(Spr& s, int wday, const WxData& d, int page, const std::string& message, const std::string& updated) {
  const Theme& th = themeFor(wday);
  drawBackground(s, th, 8080u);
  appHeader(s, th, "오늘의 날씨", "");
  {
    std::string r = d.place.empty() ? std::string() : d.place;
    if (!updated.empty()) r += (r.empty() ? "" : "  ") + updated;
    if (!r.empty()) text(s, FONT_BODY, r, W - 22, 40, th.accent2, TD::middle_right);
  }
  const uint32_t dim = mix(WHITE, th.bottom, 0.35f);
  const uint32_t rainC = 0x7CC4FFu;
  const bool nightNow = d.hourNow < 6 || d.hourNow >= 19;

  if (WIDE) glassCard(s, 16, 78, 340, 388, 24);
  else glassCard(s, 16, 78, W - 32, 190, 24);

  if (!message.empty()) {
    int lines = 1;
    for (char c : message) if (c == '\n') lines++;
    multiline(s, FONT_LABEL, message, WIDE ? 186 : W / 2, WIDE ? 272 : 173 - (lines - 1) * 15, 30, WHITE);
    return;
  }

  char b[96];
  const std::string num = wxNum(d.temp);
  if (WIDE) {
    drawWxIcon(s, 186, 150, 70, d.code, nightNow, th.bottom);
    int w1 = textW(s, FONT_CLOCK, num), w2 = textW(s, FONT_HEAD, "°C");
    int x0 = 186 - (w1 + 6 + w2) / 2;
    text(s, FONT_CLOCK, num, x0, 262, WHITE, TD::middle_left);
    text(s, FONT_HEAD, "°C", x0 + w1 + 6, 236, WHITE, TD::middle_left);
    text(s, FONT_MENU, wxText(d.code), 186, 322, th.accent2, TD::middle_center);
    snprintf(b, sizeof b, "습도 %d%%    체감 %s", d.hum, wxDeg(d.feels).c_str());
    text(s, FONT_BODY, b, 186, 366, WHITE, TD::middle_center);
    snprintf(b, sizeof b, "바람 %.1fm/s    강수확률 %d%%", d.wind, d.popMax);
    text(s, FONT_BODY, b, 186, 398, WHITE, TD::middle_center);
    snprintf(b, sizeof b, "오늘 최저 %s / 최고 %s", wxDeg(d.tmin).c_str(), wxDeg(d.tmax).c_str());
    text(s, FONT_BODY, b, 186, 432, th.accent2, TD::middle_center);
  } else {
    drawWxIcon(s, 98, 150, 52, d.code, nightNow, th.bottom);
    int w1 = textW(s, FONT_MID, num);
    text(s, FONT_MID, num, 172, 138, WHITE, TD::middle_left);
    text(s, FONT_HEAD, "°C", 172 + w1 + 6, 118, WHITE, TD::middle_left);
    text(s, FONT_MENU, wxText(d.code), 174, 192, th.accent2, TD::middle_left);
    snprintf(b, sizeof b, "습도 %d%%   체감 %s   바람 %.1fm/s", d.hum, wxDeg(d.feels).c_str(), d.wind);
    text(s, FONT_BODY, b, W / 2, 228, WHITE, TD::middle_center);
    snprintf(b, sizeof b, "오늘 최저 %s / 최고 %s   강수 %d%%", wxDeg(d.tmin).c_str(), wxDeg(d.tmax).c_str(), d.popMax);
    text(s, FONT_BODY, b, W / 2, 255, th.accent2, TD::middle_center);
  }

  // ---- 시간대별 ----
  const int pages = wxPages(d);
  if (WIDE) glassCard(s, 360, 78, 424, 388, 24);
  else glassCard(s, 16, 278, W - 32, 188, 24);
  const int tx = WIDE ? 380 : 32, ty = WIDE ? 102 : 302;
  text(s, FONT_LABEL, "시간대별", tx, ty, WHITE, TD::middle_left);
  if (pages > 1) {
    button(s, WX_PREV, "이전", FONT_LABEL, WHITE, 40, WHITE);
    button(s, WX_NEXT, "다음", FONT_LABEL, WHITE, 40, WHITE);
  }
  for (int i = 0; i < WX_PER_PAGE; i++) {
    int idx = page * WX_PER_PAGE + i;
    if (idx >= (int)d.hours.size()) break;
    const WxHour& h = d.hours[idx];
    const bool night = h.hour < 6 || h.hour >= 19;
    const uint32_t hc = h.day ? th.accent2 : WHITE;
    if (idx == 0) snprintf(b, sizeof b, "지금");
    else snprintf(b, sizeof b, "%d시", h.hour);
    if (WIDE) {
      const int y = 140 + i * 40;
      if (i > 0) blendRoundRect(s, 376, y - 20, 392, 1, 0, WHITE, 26, 26);
      std::string lab = b;
      if (h.day && h.hour < 5) lab = std::string("내일 ") + b;
      text(s, FONT_BODY, lab, 380, y, hc, TD::middle_left);
      drawWxIcon(s, 500, y, 15, h.code, night, th.bottom);
      text(s, FONT_LABEL, wxDeg(h.temp), 540, y, WHITE, TD::middle_left);
      snprintf(b, sizeof b, "비 %d%%", h.pop);
      text(s, FONT_BODY, b, 615, y, h.pop >= 30 ? rainC : dim, TD::middle_left);
      snprintf(b, sizeof b, "습도 %d%%", h.hum);
      text(s, FONT_BODY, b, 700, y, dim, TD::middle_left);
    } else {
      const int cw = (W - 32 - 16) / 6, cx = 24 + i * cw + cw / 2;
      text(s, FONT_LABEL, b, cx, 330, hc, TD::middle_center);
      if (h.day && (i == 0 || d.hours[idx - 1].day == 0)) text(s, FONT_SMALL, "내일", cx, 346, th.accent2, TD::middle_center);
      drawWxIcon(s, cx, 380, 20, h.code, night, th.bottom);
      text(s, FONT_LABEL, wxDeg(h.temp), cx, 418, WHITE, TD::middle_center);
      snprintf(b, sizeof b, "비%d%%", h.pop);
      text(s, FONT_SMALL, b, cx, 442, h.pop >= 30 ? rainC : dim, TD::middle_center);
      snprintf(b, sizeof b, "습%d%%", h.hum);
      text(s, FONT_SMALL, b, cx, 460 - 2, dim, TD::middle_center);
    }
  }
  if (pages > 1) {
    snprintf(b, sizeof b, "%d / %d", page + 1, pages);
    if (WIDE) text(s, FONT_SMALL, b, 630, 102, dim, TD::middle_right);
    else text(s, FONT_SMALL, b, 312, 302, dim, TD::middle_right);
  }
}

}  // namespace ui
