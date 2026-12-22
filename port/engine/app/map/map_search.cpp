// map_search.cpp — see map_search.hpp
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "map.hpp"
#include "map_search.hpp"
namespace app::map {
static uint32_t next(const std::string& s, size_t& i) { const unsigned char c = (unsigned char)s[i++]; if (c < 0x80) return c; int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : 1; uint32_t v = c & (0x3F >> n); while (n-- && i < s.size()) v = v << 6 | ((unsigned char)s[i++] & 0x3F); return v; }
// U+00C0..U+00FF without their accents (' ' = a separator)
static const char* const LATIN1[64] = {"a","a","a","a","a","a","ae","c","e","e","e","e","i","i","i","i","d","n","o","o","o","o","o"," ","o","u","u","u","u","y","th","ss",
  "a","a","a","a","a","a","ae","c","e","e","e","e","i","i","i","i","d","n","o","o","o","o","o"," ","o","u","u","u","u","y","th","y"};
std::string normalize(const std::string& s) {
  std::string o; bool lower = false;
  auto space = [&] { if (!o.empty() && o.back() != ' ') o += ' '; };
  for (size_t i = 0; i < s.size();) {
    const uint32_t c = next(s, i);
    if (c < 128) {
      if (c >= 'A' && c <= 'Z') { if (lower) space(); o += (char)(c + 32); lower = false; continue; }   // camelCase splits, as the builder names need
      lower = c >= 'a' && c <= 'z';
      if (lower || (c >= '0' && c <= '9')) o += (char)c;
      else if (c == '.' && i >= 2 && std::isdigit((unsigned char)s[i - 2]) && i < s.size() && std::isdigit((unsigned char)s[i])) o += '.';
      else if (c != '\'') space();
      continue;
    }
    lower = false;
    if (c >= 0xC0 && c <= 0xFF) { const char* r = LATIN1[c - 0xC0]; if (r[0] == ' ') space(); else o += r; }
    else if (c == 0x152 || c == 0x153) o += "oe";
    else if (c == 0x2019 || c == 0x2018 || (c >= 0x300 && c <= 0x36F)) {}   // curly apostrophes and combining marks vanish
    else space();
  }
  while (!o.empty() && o.back() == ' ') o.pop_back();
  return o;
}
void prepare(Place& p, const std::string& also) { p.key = normalize(p.name); p.also = normalize(also); }

/** `t` within one edit of the start of `w` */
static bool nearPrefix(const char* w, size_t wn, const std::string& t) {
  if (t.size() < 4 || wn + 1 < t.size()) return false;
  for (size_t len : {t.size(), t.size() - 1, t.size() + 1}) {
    const size_t n = std::min(len, wn); if (n + 1 < t.size() || n > t.size() + 1) continue;
    size_t i = 0; while (i < n && i < t.size() && w[i] == t[i]) i++;
    if (i == n && i == t.size()) return true;
    auto rest = [&](size_t a, size_t b) { return n - a == t.size() - b && std::memcmp(w + a, t.data() + b, n - a) == 0; };
    if (rest(i + 1, i + 1) || rest(i + 1, i) || rest(i, i + 1)) return true;
  }
  return false;
}
/** 0 none, 2 a whole word, 1 the start of one; `typo` also reports a one-edit start */
static int words(const std::string& hay, const std::string& t, bool* typo) {
  int best = 0;
  for (size_t a = 0; a < hay.size();) {
    size_t b = hay.find(' ', a); if (b == std::string::npos) b = hay.size();
    if (b - a >= t.size() && hay.compare(a, t.size(), t) == 0) best = std::max(best, b - a == t.size() ? 2 : 1);
    if (typo && !*typo) *typo = nearPrefix(hay.data() + a, b - a, t);
    a = b + 1;
  }
  return best;
}
static float score(const Place& p, const std::string& q, const std::vector<std::string>& tok, bool typos) {
  float total = 0;
  for (auto& t : tok) {
    float s = 0; bool typo = false; const int w = words(p.key, t, typos ? &typo : nullptr);
    if (w) s = w == 2 ? 6 : 5; else if (p.key.find(t) != std::string::npos) s = 3; else if (words(p.also, t, nullptr)) s = 2.5f; else if (p.also.find(t) != std::string::npos) s = 1.5f; else if (typo) s = 1;
    if (!s) return 0;
    total += s;
  }
  if (p.key == q) total += 20; else if (p.key.compare(0, q.size(), q) == 0) total += 10;
  return total + p.rank * 0.1f;   // a famous place before its gate, a street before a shop named after it
}
std::vector<int> search(const std::vector<Place>& all, const std::string& text, size_t limit) {
  const std::string q = normalize(text); std::vector<int> out; if (q.empty()) return out;
  std::vector<std::string> tok; for (size_t a = 0; a < q.size();) { size_t b = q.find(' ', a); if (b == std::string::npos) b = q.size(); tok.push_back(q.substr(a, b - a)); a = b + 1; }
  std::vector<std::pair<float, int>> hits;
  for (bool typos : {false, true}) {   // a typo is forgiven only when nothing is spelt that way
    for (size_t i = 0; i < all.size(); i++) { const float s = score(all[i], q, tok, typos); if (s > 0) hits.push_back({s, (int)i}); }
    if (!hits.empty()) break;
  }
  const size_t n = std::min(limit, hits.size());
  std::partial_sort(hits.begin(), hits.begin() + n, hits.end(), [&](const std::pair<float, int>& a, const std::pair<float, int>& b) {
    if (a.first != b.first) return a.first > b.first; const std::string &x = all[a.second].key, &y = all[b.second].key; return x.size() != y.size() ? x.size() < y.size() : x != y ? x < y : a.second < b.second; });
  for (size_t i = 0; i < n; i++) out.push_back(hits[i].second);
  return out;
}

bool parseCoords(const std::string& s, double& lat, double& lon) {
  const char* p = s.c_str(); const size_t at = s.find('@');   // a pasted Maps URL carries "@lat,lon"
  const bool url = at != std::string::npos; if (url) p += at + 1;
  auto ws = [&] { while (*p == ' ' || *p == '\t' || *p == '(' || *p == '\n' || *p == '\r') p++; };
  bool dot[2] = {false, false}; double v[2]; bool comma = false;
  for (int k = 0; k < 2; k++) {
    ws(); const char* a = p; if (*p == '-' || *p == '+') p++; int n = 0; while (std::isdigit((unsigned char)*p)) p++, n++; if (!n || n > 3) return false;
    if (*p == '.' && std::isdigit((unsigned char)p[1])) { dot[k] = true; p++; while (std::isdigit((unsigned char)*p)) p++; }
    v[k] = std::strtod(std::string(a, p).c_str(), nullptr);
    if (!std::strncmp(p, "\xC2\xB0", 2)) p += 2;
    ws(); if (*p == 'N' || *p == 'E') p++; else if (*p == 'S' || *p == 'W') v[k] = -v[k], p++;
    ws(); if (k == 0) { if (*p == ',' || *p == ';') comma = true, p++; }
  }
  while (*p == ' ' || *p == ')' || *p == '\n' || *p == '\r' || *p == '\t') p++;
  if (!url && *p) return false;
  if (!(dot[0] && dot[1]) && !comma) return false;   // "12 14" is not a place
  if (std::abs(v[0]) > 90 || std::abs(v[1]) > 180) return false;
  lat = v[0]; lon = v[1]; return true;
}
}
