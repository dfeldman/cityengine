// paris/commercial1/weworkFrance.ts — WeWork avenue de France (Paris 13e), whole file. Line-by-line; `// weworkFrance.ts:N` tags.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

namespace wework_france_ts {  // weworkFrance.ts's file-local names
// weworkFrance.ts:12
inline const std::vector<enframe::EN> RING = {{-2.4, 39.9}, {-3.9, 38.8}, {-8.7, 35.3}, {-13.9, 31.5}, {-22.2, 25.4}, {-25.2, 23.2}, {-26.5, 21.4}, {-27.8, 18.9}, {-28.6, 16.5}, {-29.0, 13.5}, {-28.6, 10.9}, {-24.5, 4.4}, {-19.0, -4.4}, {-14.2, -12.0}, {-9.5, -19.5}, {-7.5, -22.8}, {-6.8, -23.9}, {2.8, -39.2}, {12.7, -31.2}, {14.2, -29.9}, {17.8, -27.0}, {16.4, -25.3}, {17.7, -24.2}, {19.2, -25.9}, {20.6, -24.7}, {28.6, -18.1}, {35.7, -12.1}, {38.6, -9.7}, {34.1, -4.2}, {26.9, 4.5}, {19.1, 13.9}, {11.0, 23.7}, {2.7, 33.8}};

// weworkFrance.ts:14
struct WeworkConst {
  double H_NW, H_SE;  // OSM 31 m; the south-east half a storey-ish higher (lidar +5 raw)
  double NORTH_CUT, STEP_SLOPE, STEP_C;  // lidar: roof stops at y 27; the higher half is x - 0.33 y >= -3
  double BASE, FLOOR, BAND, BAND_OUT;  // dark glazed ground floor, then floors with pale slab edges
  double CROWN, PLANT_S, PLANT_H;  // parapet, then a set-back plant box
};
inline const WeworkConst WEWORK_FRANCE = {31, 34, 27, 0.33, -3, 5.2, 3.2, 0.55, 0.25, 1.2, 0.45, 2.8};

// weworkFrance.ts:23 — anticlockwise copy of a ring
inline std::vector<enframe::EN> ccw(const std::vector<enframe::EN>& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const enframe::EN p = r[i], q = r[(i + 1) % r.size()];
    a += p[0] * q[1] - q[0] * p[1];
  }
  if (a > 0) return r;
  std::vector<enframe::EN> o(r.rbegin(), r.rend());
  return o;
}

// weworkFrance.ts:27 — keep the part of a ring with a*x + b*y >= c
inline std::vector<enframe::EN> clip(const std::vector<enframe::EN>& r, double a, double b, double c) {
  std::vector<enframe::EN> o;
  auto f = [&](const enframe::EN& p) -> double { return a * p[0] + b * p[1] - c; };
  for (size_t i = 0; i < r.size(); i++) {
    const enframe::EN p = r[i], q = r[(i + 1) % r.size()];
    const double dp = f(p), dq = f(q);
    if (dp >= 0) o.push_back(p);
    if ((dp >= 0) != (dq >= 0)) {
      const double t = dp / (dp - dq);
      o.push_back(enframe::EN{p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1])});
    }
  }
  return o;
}
}  // namespace wework_france_ts

// weworkFrance.ts:38 — weworkFrance: a glass curtain wall split on the lidar step, pale slab bands, a set-back plant box
inline void weworkFrance(MeshBuilder& out, const Fit& fit) {
  const wework_france_ts::WeworkConst& K = wework_france_ts::WEWORK_FRANCE;  // weworkFrance.ts:39
  enframe::Tools T = enframe::tools(out, enframe::registerRing(wework_france_ts::RING, fit));  // weworkFrance.ts:39
  const Rgb white = hex("#e6e6e2"), glass = hex("#5d7684"), lobby = hex("#2a343b"), roofC = hex("#8c8b88");  // weworkFrance.ts:40
  const std::vector<enframe::EN> ring = wework_france_ts::clip(wework_france_ts::ccw(wework_france_ts::RING), 0, -1, -K.NORTH_CUT);  // weworkFrance.ts:41
  // weworkFrance.ts:42 the two parts, north-west (H_NW) first then south-east (H_SE)
  const std::vector<enframe::EN> parts[2] = {
      wework_france_ts::ccw(wework_france_ts::clip(ring, -1, K.STEP_SLOPE, K.STEP_C)),
      wework_france_ts::ccw(wework_france_ts::clip(ring, 1, -K.STEP_SLOPE, -K.STEP_C))};
  const double hs[2] = {K.H_NW, K.H_SE};
  for (int pi = 0; pi < 2; pi++) {
    const std::vector<enframe::EN>& part = parts[pi];
    const double h = hs[pi];
    if (part.size() < 3) continue;  // weworkFrance.ts:43
    T.prism(part, 0, K.BASE, lobby, std::nullopt);  // weworkFrance.ts:44
    T.prism(part, K.BASE, h - K.CROWN, glass, std::nullopt);  // weworkFrance.ts:45
    T.prism(part, h - K.CROWN, h, white, roofC);  // weworkFrance.ts:46
    // weworkFrance.ts:48 slab bands: the plan pushed out along each edge normal, one per floor
    for (size_t i = 0; i < part.size(); i++) {
      const enframe::EN a = part[i], b = part[(i + 1) % part.size()];
      const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
      if (l < 0.5) continue;
      const double nx = (b[1] - a[1]) / l * K.BAND_OUT, ny = -(b[0] - a[0]) / l * K.BAND_OUT;
      const enframe::EN A{a[0] + nx, a[1] + ny}, B{b[0] + nx, b[1] + ny};
      for (double y = K.BASE; y < h - K.CROWN - 1; y += K.FLOOR) T.wall(A, B, y, y + K.BAND, white);
    }
    // weworkFrance.ts:57 the plant box: the part shrunk toward its centroid
    double sx = 0, sy = 0;
    for (const enframe::EN& p : part) sx += p[0];
    for (const enframe::EN& p : part) sy += p[1];
    const double cx = sx / part.size(), cy = sy / part.size();
    std::vector<enframe::EN> plant;
    for (const enframe::EN& p : part) plant.push_back(enframe::EN{cx + (p[0] - cx) * K.PLANT_S, cy + (p[1] - cy) * K.PLANT_S});
    T.prism(plant, h, h + K.PLANT_H, enframe::tone(white, 0.85), roofC);
  }
}

}  // namespace geo
