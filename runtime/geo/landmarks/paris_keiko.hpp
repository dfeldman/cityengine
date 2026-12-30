// paris/commercial1/keiko.ts — Keiko office tower (Issy-les-Moulineaux), whole file. Line-by-line; `// keiko.ts:N` tags.
#pragma once
#include <algorithm>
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

namespace keiko_ts {  // keiko.ts's file-local names
// keiko.ts:12
inline const std::vector<enframe::EN> RING = {{-33.3, -8.7}, {-29.1, 8.8}, {-6.8, 23.4}, {3.6, 20.4}, {9.1, 16.6}, {5.8, 11.6}, {12.7, 6.6}, {28.9, 14.8}, {43.9, 11}, {44.6, 6.4}, {7.6, -32.7}, {-2.7, -25.9}, {0, -15.8}, {-6, -10.4}, {-11.9, -5}, {-31.3, -10}};

// keiko.ts:14
struct KeikoConst {
  double H, WEST_H, E_SPLIT;  // east wing to the full height, west wing a few floors lower (lidar)
  double BASE, FLOOR, BAND, BAND_OUT;  // double-height lobby, then floors with proud white slab bands
  double CROWN, PLANT_S, PLANT_H;
};
inline const KeikoConst KEIKO = {69, 63, 8, 6, 4.0, 0.9, 0.35, 2.5, 0.5, 3};

// keiko.ts:22 — anticlockwise (positive shoelace area) copy of a ring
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

// keiko.ts:26 — keep the part of a ring with sign*(x - x0) >= 0
inline std::vector<enframe::EN> clip(const std::vector<enframe::EN>& r, double x0, double s) {
  std::vector<enframe::EN> o;
  for (size_t i = 0; i < r.size(); i++) {
    const enframe::EN a = r[i], b = r[(i + 1) % r.size()];
    const double da = s * (a[0] - x0), db = s * (b[0] - x0);
    if (da >= 0) o.push_back(a);
    if ((da >= 0) != (db >= 0)) {
      const double t = da / (da - db);
      o.push_back(enframe::EN{a[0] + t * (b[0] - a[0]), a[1] + t * (b[1] - a[1])});
    }
  }
  return o;
}
}  // namespace keiko_ts

// keiko.ts:36 — keiko: two masses (west lower, east full height), each a lobby, glazed shaft, white crown and plant box
inline void keiko(MeshBuilder& out, const Fit& fit) {
  const keiko_ts::KeikoConst& K = keiko_ts::KEIKO;  // keiko.ts:37
  enframe::Tools T = enframe::tools(out, enframe::registerRing(keiko_ts::RING, fit));  // keiko.ts:37
  const Rgb white = hex("#eceae4"), glass = hex("#4a5964"), lobby = hex("#2e3a42"), roofC = hex("#8e8c88");  // keiko.ts:38
  const std::vector<enframe::EN> ring = keiko_ts::ccw(keiko_ts::RING);  // keiko.ts:39
  // keiko.ts:40 the two parts, west (E_SPLIT, -1) first then east (+1)
  const std::vector<enframe::EN> parts[2] = {keiko_ts::ccw(keiko_ts::clip(ring, K.E_SPLIT, -1)), keiko_ts::ccw(keiko_ts::clip(ring, K.E_SPLIT, 1))};
  const double hs[2] = {K.WEST_H, K.H};
  for (int pi = 0; pi < 2; pi++) {
    const std::vector<enframe::EN>& part = parts[pi];
    const double h = hs[pi];
    T.prism(part, 0, K.BASE, lobby, std::nullopt);  // keiko.ts:41
    T.prism(part, K.BASE, h - K.CROWN, glass, std::nullopt);  // keiko.ts:42
    T.prism(part, h - K.CROWN, h, white, roofC);  // keiko.ts:43
    // keiko.ts:45 slab bands: the ring pushed out along each edge normal, one per floor
    for (size_t i = 0; i < part.size(); i++) {
      const enframe::EN a = part[i], b = part[(i + 1) % part.size()];
      const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
      if (l < 0.5) continue;
      const double nx = (b[1] - a[1]) / l * K.BAND_OUT, ny = -(b[0] - a[0]) / l * K.BAND_OUT;
      const enframe::EN A{a[0] + nx, a[1] + ny}, B{b[0] + nx, b[1] + ny};
      for (double y = K.BASE; y < h - K.CROWN - 1; y += K.FLOOR) T.wall(A, B, y, y + K.BAND, white);
    }
    // keiko.ts:52 the plant box: the part shrunk toward its centroid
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
