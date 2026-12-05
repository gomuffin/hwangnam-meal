// 기사 페이지(HTML)에서 본문 글과 대표 사진 주소를 추려 내는 간단한 읽기 모드 (플랫폼 독립)
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include "news.h"

struct Article {
  std::string image;                // 대표 사진 주소 (og:image)
  std::string summary;              // og:description
  std::vector<std::string> paras;   // 본문 문단
};

inline char lowerc(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }

// <meta property="og:image" content="..."> 의 content
inline std::string metaContent(const std::string& html, const char* prop) {
  std::string key = std::string(prop);
  size_t pos = 0;
  while ((pos = html.find(key, pos)) != std::string::npos) {
    char after = pos + key.size() < html.size() ? html[pos + key.size()] : 0;
    size_t ts = html.rfind('<', pos), te = html.find('>', pos);
    pos += key.size();
    if ((after != '"' && after != '\'') || ts == std::string::npos || te == std::string::npos) continue;
    std::string tag = html.substr(ts, te - ts);
    if (tag.size() < 5 || lowerc(tag[1]) != 'm') continue;
    size_t c = tag.find("content=");
    if (c == std::string::npos || c + 9 >= tag.size()) continue;
    char q = tag[c + 8];
    if (q != '"' && q != '\'') continue;
    size_t e = tag.find(q, c + 9);
    if (e == std::string::npos) continue;
    return trim(decodeEntities(tag.substr(c + 9, e - c - 9)));
  }
  return std::string();
}

inline std::string cleanText(const std::string& in) {
  std::string o;
  o.reserve(in.size());
  bool inTag = false, space = false;
  for (size_t i = 0; i < in.size(); i++) {
    char c = in[i];
    if (c == '<') { inTag = true; space = true; continue; }
    if (c == '>') { inTag = false; continue; }
    if (inTag) continue;
    if (c == '\n' || c == '\r' || c == '\t' || c == ' ') { space = true; continue; }
    if (space && !o.empty()) o += ' ';
    space = false;
    o += c;
  }
  o = decodeEntities(o);
  replaceAll(o, "\xC2\xA0", " ");
  return trim(o);
}

inline bool parseArticle(const std::string& html, Article& out) {
  out = Article();
  out.image = metaContent(html, "og:image");
  out.summary = metaContent(html, "og:description");
  if (out.image.compare(0, 2, "//") == 0) out.image = "https:" + out.image;
  size_t i = 0, total = 0;
  const size_t n = html.size();
  while (i < n && out.paras.size() < 60 && total < 9000) {
    size_t lt = html.find('<', i);
    if (lt == std::string::npos || lt + 2 >= n) break;
    // 태그 이름
    size_t j = lt + 1;
    std::string name;
    while (j < n && name.size() < 8 && ((html[j] >= 'a' && html[j] <= 'z') || (html[j] >= 'A' && html[j] <= 'Z'))) name += lowerc(html[j++]);
    if (name == "script" || name == "style") {  // 통째로 건너뜀
      std::string close = "</" + name;
      size_t e = j;
      for (;;) {
        e = html.find("</", e);
        if (e == std::string::npos) { e = n; break; }
        bool match = true;
        for (size_t k = 0; k < name.size(); k++)
          if (e + 2 + k >= n || lowerc(html[e + 2 + k]) != name[k]) { match = false; break; }
        if (match) break;
        e += 2;
      }
      i = e + 1;
      continue;
    }
    if (name == "p" && j < n && (html[j] == '>' || html[j] == ' ')) {
      size_t gt = html.find('>', j);
      if (gt == std::string::npos) break;
      size_t e = gt;
      for (;;) {  // </p> 또는 </P>
        e = html.find("</", e);
        if (e == std::string::npos || e + 3 >= n) { e = std::string::npos; break; }
        if (lowerc(html[e + 2]) == 'p' && html[e + 3] == '>') break;
        e += 2;
      }
      if (e == std::string::npos) break;
      if (e - gt < 6000) {
        std::string t = cleanText(html.substr(gt + 1, e - gt - 1));
        bool skip = t.size() < 45 || has(t, "무단전재") || has(t, "무단 전재") || has(t, "재배포 금지") || has(t, "재배포금지") ||
                    has(t, "Copyright") || has(t, "copyright") || has(t, "\xE2\x93\x92") || has(t, "\xC2\xA9") ||
                    (t.find('@') != std::string::npos && t.size() < 150);
        if (!skip) { total += t.size(); out.paras.push_back(t); }
      }
      i = e + 4;
      continue;
    }
    i = lt + 1;
  }
  if (total < 200) {  // 문단을 못 찾으면 요약이라도
    out.paras.clear();
    if (out.summary.size() >= 40) out.paras.push_back(out.summary);
  }
  return !out.paras.empty();
}

// JPEG 크기와 종류 확인. 기기에서 풀 수 있는 것은 기본(baseline) 형식뿐
inline bool jpegInfo(const uint8_t* d, size_t n, int& w, int& h, bool& progressive) {
  if (n < 4 || d[0] != 0xFF || d[1] != 0xD8) return false;
  size_t i = 2;
  while (i + 9 < n) {
    if (d[i] != 0xFF) { i++; continue; }
    uint8_t m = d[i + 1];
    if (m == 0xFF) { i++; continue; }
    if (m == 0xD8 || (m >= 0xD0 && m <= 0xD7) || m == 0x01) { i += 2; continue; }
    size_t len = ((size_t)d[i + 2] << 8) | d[i + 3];
    if (m == 0xC0 || m == 0xC1 || m == 0xC2) {
      h = (d[i + 5] << 8) | d[i + 6];
      w = (d[i + 7] << 8) | d[i + 8];
      progressive = (m == 0xC2);
      return w > 0 && h > 0;
    }
    if (m == 0xDA || len < 2) return false;
    i += 2 + len;
  }
  return false;
}
