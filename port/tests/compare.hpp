// Deep JSON compare for golden tests: objects by key set (order ignored), arrays in order, numbers within eps
// (absolute or relative), JSON null matches a non-finite C++ number (JSON.stringify writes NaN/±Inf as null).
#pragma once
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include "json.hpp"

namespace geo {

inline bool numEq(double a, double b, double eps) {
  if (a == b) return true;
  const double d = std::fabs(a - b);
  return d <= eps || d <= eps * std::max(std::fabs(a), std::fabs(b));
}

// returns "" when equal, else the JSON path of the first difference and both values
inline std::string jsonDiff(const Json& want, const Json& got, double eps = 1e-9, const std::string& path = "$") {
  auto show = [](const Json& j) { std::string s = j.dump(); return s.size() > 80 ? s.substr(0, 80) + "…" : s; };
  if (want.type == Json::Null && got.type == Json::Num && !std::isfinite(got.n)) return "";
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
