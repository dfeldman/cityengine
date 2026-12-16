// landmarks/paris/batch6/arenes-wall.ts — the west side of the Arènes de Lutèce, line-by-line. `// batch6/arenes-wall.ts:N` tags on every block.
// The one ready row: arenesWestWall. No side channels. File-local names live in geo::batch6_arenes_wall_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {

namespace batch6_arenes_wall_ts {  // arenes-wall.ts file-local names
inline constexpr double LAT = 48.845047, LON = 2.352361, MX = 73290, MZ = 111320;
// arenes-wall.ts:13
inline P2 L(double la, double lo) { return {(lo - LON) * MX, (la - LAT) * MZ}; }
// arenes-wall.ts:14
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// arenes-wall.ts:15
inline double hash(double a, double b) {
  const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return v - std::floor(v);
}
// arenes-wall.ts:18 — the faces turned to the arena, north to south
inline const std::vector<P2> EAST = {
    L(48.845599, 2.352419), L(48.845486, 2.352461), L(48.845469, 2.352357), L(48.845311, 2.352413), L(48.84518, 2.352461), L(48.845014, 2.352521), L(48.844916, 2.352556),
    L(48.844887, 2.352569), L(48.844755, 2.352567), L(48.844678, 2.352565), L(48.844495, 2.352558),
};
// arenes-wall.ts:23 — and the row's far side, south to north
inline const std::vector<P2> WEST = {
    L(48.844513, 2.352532), L(48.844622, 2.352493), L(48.844738, 2.35245), L(48.844861, 2.352406), L(48.844987, 2.35236), L(48.845153, 2.352299), L(48.845284, 2.352251), L(48.845442, 2.352194), L(48.845555, 2.352153),
};
// arenes-wall.ts:26
inline const Rgb RUBBLE = hex("#8d846f"), MORTAR = hex("#75705f"), RENDER = hex("#b3ab98"), SLATE = hex("#4b5257"), GLASS = {0.17, 0.19, 0.21}, CAP = hex("#a39a82");
// arenes-wall.ts:27
inline constexpr double WALL = 10, EAVES = 21;
}  // namespace batch6_arenes_wall_ts

namespace batch6_arenes_wall {
using namespace batch6_arenes_wall_ts;

// arenes-wall.ts:30 — a flat quad on a wall from a to b, s0..s1 along it, y0..y1, `d` out along (nx, nz)
inline void patch(MeshBuilder& out, const P2& a, double ux, double uz, double nx, double nz, double s0, double s1, double y0, double y1, double d, const Rgb& c) {
  auto P = [&](double s, double y) -> V3 { return {a.x + ux * s + nx * d, y, a.z + uz * s + nz * d}; };
  out.quad({{P(s0, y0), P(s1, y0), P(s1, y1), P(s0, y1)}}, {nx, 0, nz}, UV, c, 0);
}

// arenes-wall.ts:35 — arenesWestWall: the rubble wall of the arena's west side, 10 m over the sand, capped, its houses' blind windows beyond
inline void arenesWestWall(MeshBuilder& out, const Fit& fit) {
  auto G = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); };
  double low = G(EAST[0].x, EAST[0].z);
  for (const P2& p : EAST) low = std::min(low, G(p.x, p.z));
  const double topWall = low + WALL, eaves = low + EAVES;
  // the arena's faces. Each runs clockwise seen from above, so its outward side is to its left going south
  const int nE = (int)EAST.size(), nW = (int)WEST.size();
  for (int i = 0; i + 1 < nE; i++) {
    const P2 a = EAST[i], b = EAST[i + 1];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    if (len < 0.5) continue;
    const double ux = (b.x - a.x) / len, uz = (b.z - a.z) / len, nx = -uz, nz = ux;
    // (outward: away from the row's far side)
    const P2 m = {(a.x + b.x) / 2, (a.z + b.z) / 2};
    const P2 w = WEST[(int)std::round((double)((nW - 1) * (nE - 2 - i)) / (nE - 2))];
    const double s = (m.x - w.x) * nx + (m.z - w.z) * nz >= 0 ? 1 : -1;
    const double ox = nx * s, oz = nz * s;
    const double y0 = std::min(G(a.x, a.z), G(b.x, b.z)) - 0.6;
    patch(out, a, ux, uz, ox, oz, 0, len, y0, topWall, 0, MORTAR);
    patch(out, a, ux, uz, ox, oz, 0, len, topWall, eaves, 0, RENDER);
    // the rubble: courses of rough stones of no one size, proud of their mortar by a hand's breadth, here and there one gone
    int c = 0;
    for (double y = y0 + 0.1; y < topWall - 0.1;) {
      const double h = 0.34 + hash(c, i) * 0.26;
      double t = hash(c + 3, i) * 0.5;
      int k = 0;
      while (t < len) {
        const double l = 0.55 + hash(c + k * 0.37, i + 1) * 1.05, r = hash(k + i * 7, c);
        if (r > 0.07) {
          const double v = 0.86 + hash(k, c + i) * 0.28;
          // (a late rebuilt patch of paler stones low down, a darker damp run under the old coping)
          const double f = y > topWall - 2 ? v * 0.86 : (y < y0 + 3 && std::fmod(t + i * 5, 11) < 3) ? v * 1.1 : v;
          patch(out, a, ux, uz, ox, oz, t, std::min(len, t + l - 0.05), y, y + h - 0.05, 0.05 + hash(r, k) * 0.07, shade(RUBBLE, f));
        }
        t += l;
        k++;
      }
      y += h;
      c++;
    }
    // the coping, the old set-back
    strut(out, {a.x + ox * 0.15, topWall + 0.14, a.z + oz * 0.15}, {b.x + ox * 0.15, topWall + 0.14, b.z + oz * 0.15}, 0.5, 0.3, CAP, 0, false);
    // the eaves' gutter
    patch(out, a, ux, uz, ox, oz, 0, len, eaves - 0.3, eaves, 0.1, shade(RENDER, 1.08));
    // its low footing on the sand: the arena's ring of rough stone come round
    strut(out, {a.x + ox * 0.65, y0 + 0.9, a.z + oz * 0.65}, {b.x + ox * 0.65, y0 + 0.9, b.z + oz * 0.65}, 1.3, 1.8, shade(RUBBLE, 0.95), 0, false);
  }
  // the far faces, with the houses' windows, and the row's two ends
  std::vector<P2> far;
  far.push_back(EAST[nE - 1]);
  far.insert(far.end(), WEST.begin(), WEST.end());
  far.push_back(EAST[0]);
  for (size_t i = 0; i + 1 < far.size(); i++) {
    const P2 a = far[i], b = far[i + 1];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    if (len < 0.5) continue;
    const double ux = (b.x - a.x) / len, uz = (b.z - a.z) / len;
    // (south to north along the west side: outward is west)
    const double nx = -uz < 0 ? -uz : uz, nz = -uz < 0 ? ux : -ux;
    const double y0 = low - 0.6;
    patch(out, a, ux, uz, nx, nz, 0, len, y0, eaves, 0, RENDER);
    for (double y = low + 3; y < eaves - 2; y += 3)
      for (double s = 2; s < len - 1.4; s += 3.6) patch(out, a, ux, uz, nx, nz, s - 0.65, s + 0.65, y, y + 1.8, 0.05, GLASS);
  }
  // the roof: a lid at the eaves and the row's long slate back along its middle, chimneys on it
  std::vector<P2> poly;
  poly.insert(poly.end(), EAST.begin(), EAST.end());
  poly.insert(poly.end(), WEST.begin(), WEST.end());
  double area = 0;
  for (size_t i = 0; i < poly.size(); i++) {
    const P2 p = poly[i], q = poly[(i + 1) % poly.size()];
    area += p.x * q.z - q.x * p.z;
  }
  std::vector<P2> ringPoly = area > 0 ? poly : std::vector<P2>(poly.rbegin(), poly.rend());
  capPolygonWithHoles(out, {ringPoly}, eaves, shade(SLATE, 1.1), 0);
  for (int i = 0; i < nW - 1; i++) {
    const int j = nE - 1 - i - (i > 3 ? 1 : 0);
    const P2 a = WEST[i], e0 = EAST[std::max(2, j)], b = WEST[i + 1], e1 = EAST[std::max(2, j - 1)];
    const V3 ma = {(a.x + e0.x) / 2, eaves + 1.1, (a.z + e0.z) / 2}, mb = {(b.x + e1.x) / 2, eaves + 1.1, (b.z + e1.z) / 2};
    strut(out, ma, mb, 10, 2.2, SLATE, 0, true);
    prism(out, mb[0] + 2, mb[2] + 2, eaves + 1, eaves + 4, 0.6, 4, shade(RENDER, 0.82));
  }
}

}  // namespace batch6_arenes_wall
}  // namespace geo
