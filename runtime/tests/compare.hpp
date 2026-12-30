// Deep JSON compare for golden tests: objects by key set (order ignored), arrays in order, numbers within eps
// (absolute or relative), JSON null matches a non-finite C++ number (JSON.stringify writes NaN/±Inf as null).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "json.hpp"

namespace geo {

/** REMAKE=1: what is compared is written into the golden instead (golden.hpp) */
inline bool remaking() { static const bool on = std::getenv("REMAKE") != nullptr; return on; }

inline bool numEq(const double& a, double b, double eps) {   // a: the golden's side
  if (a == b) return true;
  if (remaking() && std::isfinite(b)) { const_cast<double&>(a) = b; return true; }
  const double d = std::fabs(a - b);
  return d <= eps || d <= eps * std::max(std::fabs(a), std::fabs(b));
}

constexpr size_t DIGEST_FROM = 48;   // numbers in a list from which a golden holds only its digest

struct Digest {
  size_t n = 0, nan = 0; double lo = INFINITY, hi = -INFINITY, sum = 0; uint64_t h = 1469598103934665603ULL;
  void word(uint64_t v) { h = (h ^ v) * 0x9E3779B97F4A7C15ULL; h ^= h >> 29; }
  void add(const Json& j) {
    // (+ 0.3183: map numbers end in round decimals, and a value halfway between two steps would round one way on one machine and the other way on the next)
    if (j.type == Json::Num) { n++; lo = std::min(lo, j.n); hi = std::max(hi, j.n); if (std::isfinite(j.n)) sum += j.n; else if (std::isnan(j.n)) nan++; word(std::isnan(j.n) ? ~0ull : (uint64_t)std::llround(!std::isfinite(j.n) ? 9e15 : std::fabs(j.n) < 1e12 ? j.n * 1e5 + 0.3183 : j.n)); }
    else if (j.type == Json::Str) for (char c : j.s) word((unsigned char)c);
    else if (j.type == Json::Bool) word(j.b);
    word(j.a.size() * 8 + j.type);
    for (const Json& x : j.a) add(x);
    for (const auto& kv : j.o) add(kv.second);
  }
};
inline std::string digest(const Json& j) {
  Digest d; d.add(j); char b[192];
  std::snprintf(b, sizeof b, "~%zu %.6g %.6g %.6g %016llx", d.n, d.n ? d.lo : 0, d.n ? d.hi : 0, std::fabs(d.sum) < 1e-6 ? 0 : d.sum,   // (of the finite ones: "nothing ahead" is an infinity on both sides)
       (unsigned long long)d.h);
  return b + (d.nan ? " NaN:" + std::to_string(d.nan) : "");
}
/** what the golden keeps of a value: long lists as their digest */
inline Json shrink(const Json& j) {
  if (j.type == Json::Arr) { Digest d; d.add(j); if (d.n >= DIGEST_FROM) return Json(digest(j)); }
  Json r = j; for (Json& x : r.a) x = shrink(x); for (auto& kv : r.o) kv.second = shrink(kv.second); return r;
}

// returns "" when equal, else the JSON path of the first difference and both values
inline std::string jsonDiff(const Json& want, const Json& got, double eps = 1e-9, const std::string& path = "$") {
  auto show = [](const Json& j) { std::string s = j.dump(); return s.size() > 80 ? s.substr(0, 80) + "…" : s; };
  if (want.type == Json::Null && got.type == Json::Num && !std::isfinite(got.n)) return "";
  if (remaking()) {
    static const Json empty = Json::object();
    if (&want == &empty["none"]) return path + ": not in the golden, so not remade";   // (what [] gives for a missing key: one for all)
    const_cast<Json&>(want) = shrink(got);
    return "";
  }
  if (want.type == Json::Str && got.type == Json::Arr && want.s[0] == '~') { const std::string d = digest(got); return d == want.s ? "" : path + ": digest (count min max sum hash) want " + want.s + " got " + d; }
  if (want.type != got.type) return path + ": want " + show(want) + " got " + show(got);
  switch (want.type) {
    case Json::Null: return "";
    case Json::Bool: return want.b == got.b ? "" : path + ": want " + show(want) + " got " + show(got);
    case Json::Num: return numEq(want.n, got.n, eps) ? "" : path + ": want " + show(want) + " got " + show(got);
    case Json::Str: return want.s == got.s ? "" : path + ": want " + show(want) + " got " + show(got);
    case Json::Arr:
      if (want.a.size() != got.a.size()) return path + ": length want " + std::to_string(want.a.size()) + " got " + std::to_string(got.a.size());
      for (size_t i = 0; i < want.a.size(); i++) {
        std::string d = jsonDiff(want.a[i], got.a[i], eps, path + "[" + std::to_string(i) + "]");
        if (!d.empty()) return d;
      }
      return "";
    case Json::Obj:
      for (auto& kv : want.o) {
        const Json* g = got.find(kv.first);
        if (!g) return path + "." + kv.first + ": missing (want " + show(kv.second) + ")";
        std::string d = jsonDiff(kv.second, *g, eps, path + "." + kv.first);
        if (!d.empty()) return d;
      }
      for (auto& kv : got.o) if (!want.find(kv.first)) return path + "." + kv.first + ": extra (got " + show(kv.second) + ")";
      return "";
  }
  return "";
}

inline std::string readFile(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  std::stringstream ss; ss << f.rdbuf();
  return ss.str();
}

}  // namespace geo
