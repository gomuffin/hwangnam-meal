// 급식 데이터 모델과 NEIS 문자열 파서 (플랫폼 독립: PC 미리보기에서도 사용)
#pragma once
#include <string>
#include <vector>
#include <cstdlib>
#include <cstdint>
#include <algorithm>

enum FoodCat : uint8_t {
  CAT_DEFAULT, CAT_RICE, CAT_SOUP, CAT_NOODLE, CAT_KIMCHI, CAT_MEAT,
  CAT_FISH, CAT_VEG, CAT_FRUIT, CAT_MILK, CAT_DESSERT
};

struct MenuItem {
  std::string name;
  std::string allergens;  // "5·6·16"
  FoodCat cat = CAT_DEFAULT;
};

struct Meal {
  int y = 0, m = 0, d = 0;
  int days = 0;   // 1970-01-01 기준 일수
  int wday = 0;   // 0=일 ... 6=토
  std::string mealName;  // 중식
  std::vector<MenuItem> items;
  float kcal = 0, carb = 0, protein = 0, fat = 0;
};

// ---------- 날짜 ----------
inline int daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int)doe - 719468;
}
inline void civilFromDays(int z, int& y, int& m, int& d) {
  z += 719468;
  const int era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = (unsigned)(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  y = (int)yoe + era * 400;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  d = (int)(doy - (153 * mp + 2) / 5 + 1);
  m = (int)(mp < 10 ? mp + 3 : mp - 9);
  y += (m <= 2);
}
inline int weekdayFromDays(int days) { return ((days % 7) + 11) % 7; }  // 1970-01-01 = 목(4)

inline const char* weekdayName(int w) {
  static const char* N[] = {"일", "월", "화", "수", "목", "금", "토"};
  return N[(w % 7 + 7) % 7];
}

// ---------- 문자열 유틸 ----------
inline void replaceAll(std::string& s, const std::string& a, const std::string& b) {
  if (a.empty()) return;
  size_t p = 0;
  while ((p = s.find(a, p)) != std::string::npos) { s.replace(p, a.size(), b); p += b.size(); }
}
inline std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && (unsigned char)s[a] <= ' ') a++;
  while (b > a && (unsigned char)s[b - 1] <= ' ') b--;
  return s.substr(a, b - a);
}
inline bool has(const std::string& s, const char* k) { return s.find(k) != std::string::npos; }
inline bool hasAny(const std::string& s, std::initializer_list<const char*> ks) {
  for (auto k : ks) if (has(s, k)) return true;
  return false;
}
inline bool startsWithWord(const std::string& s, const char* k) {
  std::string kk(k);
  if (s.compare(0, kk.size(), kk) != 0) return false;
  if (s.size() == kk.size()) return true;
  char n = s[kk.size()];
  return n == '(' || n == ' ' || n == '/' || n == '*';
}

inline FoodCat classify(const std::string& n) {
  if (hasAny(n, {"우유", "요구르트", "요거트", "요플레", "주스", "쥬스", "음료", "두유", "식혜", "수정과", "에이드", "스무디", "라떼", "쿨피스"})) return CAT_MILK;
  if (hasAny(n, {"탕수", "닭강정"})) return CAT_MEAT;
  if (hasAny(n, {"맛탕"})) return CAT_DESSERT;
  if (hasAny(n, {"국수", "우동", "라면", "짜장", "짬뽕", "스파게티", "파스타", "쫄면", "냉면", "라볶이", "소바", "면"})) return CAT_NOODLE;
  if (hasAny(n, {"김치", "깍두기", "겉절이", "석박지", "섞박지", "총각", "동치미", "단무지", "피클", "장아찌"})) return CAT_KIMCHI;
  if (hasAny(n, {"국", "탕", "찌개", "스프", "수프", "전골", "개장"})) return CAT_SOUP;
  if (hasAny(n, {"밥", "라이스", "죽", "리조또"})) return CAT_RICE;
  static const char* fruits[] = {"귤", "사과", "배", "포도", "청포도", "바나나", "딸기", "수박", "참외", "멜론", "메론", "키위", "오렌지",
                                 "한라봉", "천혜향", "황금향", "레드향", "파인애플", "복숭아", "방울토마토", "토마토", "망고", "감",
                                 "단감", "홍시", "자두", "블루베리", "체리", "석류", "샤인머스캣", "용과", "금귤", "골드키위"};
  for (auto f : fruits) if (startsWithWord(n, f)) return CAT_FRUIT;
  if (hasAny(n, {"과일", "후르츠"})) return CAT_FRUIT;
  if (hasAny(n, {"고기", "불고기", "돈육", "돼지", "제육", "닭", "치킨", "오리", "갈비", "까스", "커틀릿", "너겟", "소시지", "햄",
                 "스테이크", "미트", "함박", "보쌈", "수육", "동그랑땡", "베이컨", "폭찹", "바비큐", "바베큐", "육"})) return CAT_MEAT;
  if (hasAny(n, {"생선", "고등어", "삼치", "연어", "꽁치", "갈치", "가자미", "동태", "명태", "코다리", "새우", "오징어", "어묵",
                 "멸치", "참치", "주꾸미", "쭈꾸미", "낙지", "조개", "홍합", "바지락", "게살", "맛살", "해물", "임연수", "황태", "굴"})) return CAT_FISH;
  if (hasAny(n, {"빵", "케이크", "쿠키", "머핀", "와플", "떡", "푸딩", "아이스", "젤리", "도넛", "타르트", "마카롱", "츄러스", "샌드", "파이", "브라우니"})) return CAT_DESSERT;
  if (hasAny(n, {"나물", "무침", "샐러드", "채소", "야채", "시금치", "브로콜리", "숙주", "미역", "쌈", "상추", "버섯", "김구이", "생채", "오이"})) return CAT_VEG;
  return CAT_DEFAULT;
}

// "양념꼬치어묵 (1.5.6.12.13)" -> name "양념꼬치어묵", allergens "1·5·6·12·13"
inline MenuItem parseItem(std::string raw) {
  replaceAll(raw, "&amp;", "&");
  replaceAll(raw, "&lt;", "<");
  replaceAll(raw, "&gt;", ">");
  replaceAll(raw, "&quot;", "\"");
  raw = trim(raw);
  MenuItem it;
  for (int pass = 0; pass < 2; pass++) {
    while (!raw.empty() && (raw.back() == '*' || raw.back() == '#' || raw.back() == '@' || raw.back() == '+' || raw.back() == ' '))
      raw.pop_back();
    if (!raw.empty() && raw.back() == ')') {
      size_t open = raw.rfind('(');
      if (open != std::string::npos) {
        std::string in = raw.substr(open + 1, raw.size() - open - 2);
        bool numeric = !in.empty();
        for (char c : in) if (!((c >= '0' && c <= '9') || c == '.' || c == ',' || c == ' ')) numeric = false;
        if (numeric) {
          std::string a;
          std::string num;
          auto flush = [&]() { if (!num.empty()) { if (!a.empty()) a += "·"; a += num; num.clear(); } };
          for (char c : in) { if (c >= '0' && c <= '9') num += c; else flush(); }
          flush();
          it.allergens = a;
          raw = trim(raw.substr(0, open));
          continue;
        }
      }
    }
    break;
  }
  it.name = raw;
  it.cat = classify(it.name);
  return it;
}

inline float numAfter(const std::string& s, const char* label) {
  size_t p = s.find(label);
  if (p == std::string::npos) return 0;
  p += std::string(label).size();
  while (p < s.size() && !((s[p] >= '0' && s[p] <= '9') || s[p] == '.')) {
    if (s[p] == '<') return 0;
    p++;
  }
  return (float)atof(s.c_str() + p);
}

inline bool parseMeal(const std::string& ymd, const std::string& mealName, const std::string& dish,
                      const std::string& cal, const std::string& ntr, Meal& out) {
  if (ymd.size() != 8) return false;
  out.y = atoi(ymd.substr(0, 4).c_str());
  out.m = atoi(ymd.substr(4, 2).c_str());
  out.d = atoi(ymd.substr(6, 2).c_str());
  out.days = daysFromCivil(out.y, out.m, out.d);
  out.wday = weekdayFromDays(out.days);
  out.mealName = mealName.empty() ? "중식" : mealName;
  out.items.clear();
  std::string s = dish;
  replaceAll(s, "<br />", "\n");
  replaceAll(s, "<br/>", "\n");
  replaceAll(s, "<br>", "\n");
  size_t a = 0;
  while (a <= s.size()) {
    size_t b = s.find('\n', a);
    if (b == std::string::npos) b = s.size();
    std::string line = trim(s.substr(a, b - a));
    if (!line.empty()) {
      MenuItem it = parseItem(line);
      if (!it.name.empty()) out.items.push_back(it);
    }
    a = b + 1;
  }
  out.kcal = (float)atof(cal.c_str());
  out.carb = numAfter(ntr, "탄수화물");
  out.protein = numAfter(ntr, "단백질");
  out.fat = numAfter(ntr, "지방");
  return !out.items.empty();
}

inline void sortMeals(std::vector<Meal>& v) {
  std::stable_sort(v.begin(), v.end(), [](const Meal& a, const Meal& b) { return a.days < b.days; });
}
