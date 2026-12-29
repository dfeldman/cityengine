// places/viewpoints.hpp — viewpoints.json: where one can go up to look (geo/game/viewpoints.hpp says how).
#pragma once
#include "places.hpp"

namespace geo::places {
struct Viewpoint {
  std::string name;
  LatLon at;
  double top = 0;        // of the eye, m over the ground
  double reach = 150;    // how near one must be to be asked, m
  bool exact = false;    // the camera stands at the very place
  bool aloft = false;    // one hangs over it
  bool obscura = false;  // one looks into it: a camera obscura
  bool skyspace = false; // one sits in it and sees the sky
};
struct Viewpoints {
  static constexpr const char* KIND = "viewpoints";
  std::vector<Viewpoint> points;
};
inline void parse(Viewpoints& v, const Json& j) {
  forEach(j, "viewpoints", [&](const Json& e) {
    Viewpoint p;
    p.at = at(e);
    take(e, "name", p.name); take(e, "top", p.top); take(e, "reach", p.reach);
    take(e, "exact", p.exact); take(e, "aloft", p.aloft); take(e, "obscura", p.obscura); take(e, "skyspace", p.skyspace);
    v.points.push_back(std::move(p));
  });
}
}  // namespace geo::places
