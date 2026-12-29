// places/foot_low.hpp — foot-low.json: footbridges brought down to their banks (geo/ride/foot_low.hpp); made by tools/foot-low.sh for one bake of the city.
#pragma once
#include "places.hpp"
#include <cstdlib>
#include <unordered_map>
#include "jsnum.hpp"
namespace geo::places {
struct FootLow {
  static constexpr const char* KIND = "foot-low";
  /** one way: what the baked one is like, so that another is not taken for it, and the heights it should have along its length */
  struct Row {
    bool flat = false;   // on the ground
    double len = 0, h0 = 0, h1 = 0, x0 = 0, z0 = 0, x1 = 0, z1 = 0, width = 0;
    std::string kind, rail;
    std::vector<double> s, y;
    double at(double d) const {
      size_t i = 1;
      while (i + 1 < s.size() && s[i] < d) i++;
      const double t = jsMax(0, jsMin(1, (d - s[i - 1]) / jsMax(1e-6, s[i] - s[i - 1])));
      return y[i - 1] + (y[i] - y[i - 1]) * t;
    }
  };
  std::string bakedFor;                       // the map whose edge ids these are
  std::unordered_map<long long, Row> ways;
};
inline void parse(FootLow& list, const Json& j) {
  take(j, "bakedFor", list.bakedFor);
  // edge id, on the ground (1), length, baked height at both ends, x z of both ends, kind, width, rail, distance:height ...
  forEach(j, "ways", [&](const Json& e) {
    const std::string& text = e["way"].s;
    char* p = const_cast<char*>(text.c_str());
    FootLow::Row r;
    const auto word = [&]() {
      while (*p == ' ') p++;
      std::string w;
      while (*p && *p != ' ') w += *p++;
      return w == "-" ? std::string() : w;
    };
    const long long id = std::strtoll(p, &p, 10);
    r.flat = std::strtol(p, &p, 10) != 0;
    for (double* v : {&r.len, &r.h0, &r.h1, &r.x0, &r.z0, &r.x1, &r.z1}) *v = std::strtod(p, &p);
    r.kind = word(); r.width = std::strtod(p, &p); r.rail = word();
    while (*p) {
      const double s = std::strtod(p, &p);
      if (*p != ':') break;
      p++;
      r.s.push_back(s); r.y.push_back(std::strtod(p, &p));
    }
    if (r.s.size() > 1) list.ways.emplace(id, std::move(r));
  });
}
}  // namespace geo::places
