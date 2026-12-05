// 뉴스 RSS 해석기 (플랫폼 독립: PC 테스트에서도 사용)
// 받은 데이터를 조각조각 넣어 주면 <item>마다 제목·언론사·주소를 뽑아 냅니다.
#pragma once
#include <string>
#include <vector>
#include <cstdlib>
#include "model.h"

struct NewsRaw {
  std::string title, source, link;
};

inline void appendUtf8(std::string& o, unsigned long cp) {
  if (cp < 0x80) o += (char)cp;
  else if (cp < 0x800) { o += (char)(0xC0 | (cp >> 6)); o += (char)(0x80 | (cp & 0x3F)); }
  else if (cp < 0x10000) { o += (char)(0xE0 | (cp >> 12)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
  else { o += (char)(0xF0 | (cp >> 18)); o += (char)(0x80 | ((cp >> 12) & 0x3F)); o += (char)(0x80 | ((cp >> 6) & 0x3F)); o += (char)(0x80 | (cp & 0x3F)); }
}

inline std::string decodeEntities(const std::string& in) {
  std::string o;
  o.reserve(in.size());
  for (size_t i = 0; i < in.size(); i++) {
    if (in[i] != '&') { o += in[i]; continue; }
    size_t e = in.find(';', i);
    if (e == std::string::npos || e - i > 10) { o += in[i]; continue; }
    std::string name = in.substr(i + 1, e - i - 1);
    if (name == "amp") o += '&';
    else if (name == "lt") o += '<';
    else if (name == "gt") o += '>';
    else if (name == "quot") o += '"';
    else if (name == "apos") o += '\'';
    else if (name == "nbsp") o += ' ';
    else if (name.size() > 1 && name[0] == '#') {
      unsigned long cp = (name[1] == 'x' || name[1] == 'X') ? strtoul(name.c_str() + 2, nullptr, 16) : strtoul(name.c_str() + 1, nullptr, 10);
      if (cp == 0) { o += in[i]; continue; }
      appendUtf8(o, cp);
    } else { o += in[i]; continue; }
    i = e;
  }
  return o;
}

inline std::string rssTag(const std::string& item, const char* tag) {
  std::string open = std::string("<") + tag;
  size_t a = item.find(open);
  while (a != std::string::npos) {  // "<title" 뒤가 '>' 또는 공백인 것만
    char n = a + open.size() < item.size() ? item[a + open.size()] : 0;
    if (n == '>' || n == ' ') break;
    a = item.find(open, a + 1);
  }
  if (a == std::string::npos) return std::string();
  size_t b = item.find('>', a);
  if (b == std::string::npos) return std::string();
  size_t c = item.find(std::string("</") + tag + ">", b);
  if (c == std::string::npos) return std::string();
  std::string v = trim(item.substr(b + 1, c - b - 1));
  if (v.compare(0, 9, "<![CDATA[") == 0) {
    size_t e = v.rfind("]]>");
    v = v.substr(9, e == std::string::npos ? std::string::npos : e - 9);
  } else {
    v = decodeEntities(v);
  }
  v = decodeEntities(v);  // 이중으로 인코딩된 경우 대비
  replaceAll(v, "\n", " ");
  replaceAll(v, "\r", "");
  replaceAll(v, "\t", " ");
  return trim(v);
}

class RssParser {
 public:
  std::vector<NewsRaw> items;
  size_t maxItems = 20;

  void feed(const char* d, size_t n) {
    if (items.size() >= maxItems) return;
    acc_.append(d, n);
    for (;;) {
      size_t a = acc_.find("<item");
      if (a == std::string::npos) {
        if (acc_.size() > 8) acc_.erase(0, acc_.size() - 8);
        return;
      }
      size_t e = acc_.find("</item>", a);
      if (e == std::string::npos) {
        if (a > 0) acc_.erase(0, a);
        if (acc_.size() > 65536) acc_.clear();
        return;
      }
      std::string item = acc_.substr(a, e - a);
      acc_.erase(0, e + 7);
      NewsRaw r;
      r.title = rssTag(item, "title");
      r.link = rssTag(item, "link");
      r.source = rssTag(item, "source");
      // "제목 - 언론사" 꼴이면 언론사를 떼어 냄
      if (!r.source.empty()) {
        std::string tail = " - " + r.source;
        if (r.title.size() > tail.size() && r.title.compare(r.title.size() - tail.size(), tail.size(), tail) == 0)
          r.title.resize(r.title.size() - tail.size());
      } else {
        size_t p = r.title.rfind(" - ");
        if (p != std::string::npos && r.title.size() - p < 40) {
          r.source = r.title.substr(p + 3);
          r.title.resize(p);
        }
      }
      if (!r.title.empty() && !r.link.empty()) items.push_back(r);
      if (items.size() >= maxItems) { acc_.clear(); return; }
    }
  }

 private:
  std::string acc_;
};
