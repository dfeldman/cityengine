// landmarks/paris/versailles/orangerie-parterre.ts — the Parterre de l'Orangerie at Versailles: box edging of the broderie and the caisses de Versailles.
// Complete line-by-line port; `// orangerie-parterre.ts:N` tags. Names live in geo::orangerie_parterre_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "parts.hpp"
#include "../garden_hedge.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "paris_versailles_orangerie_data.hpp"

namespace geo {
namespace orangerie_parterre_ts {

using orangerie_data_ts::EN;
using orangerie_data_ts::CENT_FLIGHTS;
using orangerie_data_ts::PARTERRE_BASIN;
using orangerie_data_ts::PARTERRE_BEDS;
using orangerie_data_ts::PARTERRE_RING;

// orangerie-parterre.ts:22-24
inline const double FOLIAGE = surfaceTag("foliage");
inline double hash(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }
inline double headingOf(double tx, double tz) { return jsAtan2(-tz, tx); }

// orangerie-parterre.ts:27 the box edging of the broderie
constexpr double BRODERIE_w = 0.34, BRODERIE_h = 0.36, BRODERIE_minEdge = 0.3, BRODERIE_minArea = 6;
// orangerie-parterre.ts:34 the tubs
constexpr double T_side = 1.3, T_h = 1.2, T_finial = 0.3, T_trunk = 1.0, T_trunkR = 0.1, T_crownR = 0.85, T_crownH = 1.5, T_spacing = 5.2,
  T_wall = 2.6, T_basin = 4.2, T_bedGap = 1.0, T_stairGap = 6, T_max = 420;
constexpr double T_front[2] = {2.4, 5.6};
inline const char* T_wood = "#3f6b3a";
inline const char* T_finialCol = "#e8e0cc";
inline const char* T_trunkCol = "#5a4630";
inline const char* T_crown[3] = {"#3f6f2e", "#4a7a30", "#366a38"};

// orangerie-parterre.ts:43
inline double areaOf(const std::vector<EN>& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) { const EN& a = r[i]; const EN& b = r[(i + 1) % r.size()]; s = s + a[0] * b[1] - b[0] * a[1]; }
  return s / 2;
}
inline bool inside(const EN& p, const std::vector<EN>& r) {
  bool c = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    if ((r[i][1] > p[1]) != (r[j][1] > p[1]) && p[0] < ((r[j][0] - r[i][0]) * (p[1] - r[i][1])) / (r[j][1] - r[i][1]) + r[i][0]) c = !c;
  }
  return c;
}
inline double distSeg(const EN& p, const EN& a, const EN& b) {
  const double dx = b[0] - a[0], dy = b[1] - a[1], l2 = dx * dx + dy * dy;
  const double t = l2 != 0 ? jsMax(0, jsMin(1, ((p[0] - a[0]) * dx + (p[1] - a[1]) * dy) / l2)) : 0;
  return jsHypot({p[0] - a[0] - t * dx, p[1] - a[1] - t * dy});
}
inline double distRing(const EN& p, const std::vector<EN>& r) {
  double m = 1e9;
  for (size_t i = 0; i < r.size(); i++) m = jsMin(m, distSeg(p, r[i], r[(i + 1) % r.size()]));
  return m;
}

struct Cand { EN p, t; };
// orangerie-parterre.ts:66 points every `step` metres along a polyline, offset `d` to its left, with the edge's bearing
inline std::vector<Cand> along(const std::vector<EN>& line, double step, double d, bool closed) {
  std::vector<Cand> res;
  const size_t n = line.size();
  double carry = step / 2;
  for (size_t i = 0; i < (closed ? n : n - 1); i++) {
    const EN a = line[i], b = line[(i + 1) % n];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 1e-6) continue;
    const EN t = {(b[0] - a[0]) / l, (b[1] - a[1]) / l};
    double s = carry;
    for (; s < l; s += step) res.push_back({{a[0] + t[0] * s - t[1] * d, a[1] + t[1] * s + t[0] * d}, t});
    carry = s - l;
  }
  return res;
}

// orangerie-parterre.ts:84 the box edging along a ring: garden.ts's clipped hedge, on the ground as it is
inline void edging(MeshBuilder& out, const std::vector<EN>& ring, const enframe::Frame& F, const Fit& fit) {
  std::vector<P2> pts;
  for (const EN& p : ring) pts.push_back(F.xz(p[0], p[1]));
  gh::clippedHedgeRow(out, pts, BRODERIE_h, BRODERIE_w, true, [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0; }, BRODERIE_minEdge);
}

// orangerie-parterre.ts:89 one caisse de Versailles with its tree
inline void tub(MeshBuilder& out, double x, double y, double z, double heading, double seed) {
  const double s = T_side / 2;
  const Rgb wood = hex(T_wood), fin = hex(T_finialCol);
  boxAlong(out, x, y + T_h / 2, z, s, T_h / 2, s, heading, wood);
  const double c = jsCos(heading), sn = jsSin(heading);
  const double DD[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (const auto& d : DD) {
    const double dx = d[0], dz = d[1];
    const double px = x + (dx * s * 0.86) * c + (dz * s * 0.86) * sn, pz = z - (dx * s * 0.86) * sn + (dz * s * 0.86) * c;
    prism(out, px, pz, y + T_h, y + T_h + T_finial, 0.09, 4, fin, 0, 0.02, false, M_PI / 4);
  }
  const double y0 = y + T_h, ty = y0 + T_trunk;
  prism(out, x, z, y0, ty, T_trunkR, 5, hex(T_trunkCol), 0, T_trunkR * 0.8, false);
  const double r = T_crownR * (0.85 + hash(seed, 3) * 0.3), ch = T_crownH * (0.85 + hash(seed, 5) * 0.3);
  const Rgb col = shade(hex(T_crown[(int)std::floor(hash(seed, 7) * 3)]), 0.9 + hash(seed, 9) * 0.2);
  const double cy = ty - 0.1;
  prism(out, x, z, cy, cy + ch * 0.4, r * 0.7, 6, col, FOLIAGE, r, false);
  prism(out, x, z, cy + ch * 0.4, cy + ch * 0.75, r, 6, col, FOLIAGE, r * 0.8, false);
  prism(out, x, z, cy + ch * 0.75, cy + ch, r * 0.8, 6, shade(col, 1.08), FOLIAGE, 0.05, true);
}

// orangerie-parterre.ts:107
inline void versaillesOrangerieParterre(MeshBuilder& out, const Fit& fit) {
  const enframe::Frame F = enframe::registerRing(PARTERRE_RING, fit);
  for (const auto& b : PARTERRE_BEDS) if (std::fabs(areaOf(b)) >= BRODERIE_minArea) edging(out, b, F, fit);

  // the tubs: candidates along the rows, kept where they stand on gravel
  std::vector<EN> ring = PARTERRE_RING;
  if (!(areaOf(PARTERRE_RING) > 0)) std::reverse(ring.begin(), ring.end());
  double sbx = 0, sby = 0, sbr = 0;
  for (const EN& p : PARTERRE_BASIN) sbx += p[0];
  for (const EN& p : PARTERRE_BASIN) sby += p[1];
  const EN bc = {sbx / PARTERRE_BASIN.size(), sby / PARTERRE_BASIN.size()};
  for (const EN& p : PARTERRE_BASIN) sbr += jsHypot({p[0] - bc[0], p[1] - bc[1]});
  const double br = sbr / PARTERRE_BASIN.size();
  std::vector<Cand> cand;
  auto push = [&](const std::vector<Cand>& v) { cand.insert(cand.end(), v.begin(), v.end()); };
  // the wall's row everywhere, and two more along the Orangerie's front
  push(along(ring, T_spacing, T_wall, true));
  for (size_t i = 0; i < ring.size(); i++) {
    const EN a = ring[i], b = ring[(i + 1) % ring.size()];
    const double l = jsOr1(jsHypot({b[0] - a[0], b[1] - a[1]}));
    if (!((b[0] - a[0]) / l < -0.6 && (a[1] + b[1]) / 2 > 15 && l > 3)) continue;
    for (double d : T_front) push(along({a, b}, T_spacing, d, false));
  }
  const double n = jsMax(8, jsRound((2 * M_PI * (br + T_basin)) / T_spacing));
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    cand.push_back({{bc[0] + jsCos(a) * (br + T_basin), bc[1] + jsSin(a) * (br + T_basin)}, {-jsSin(a), jsCos(a)}});
  }
  std::vector<std::vector<EN>> beds;
  for (const auto& b : PARTERRE_BEDS) if (std::fabs(areaOf(b)) >= BRODERIE_minArea) beds.push_back(b);
  std::vector<EN> placed;
  int count = 0;
  for (const Cand& cd : cand) {
    const EN p = cd.p, t = cd.t;
    if (count >= T_max) break;
    if (!inside(p, ring) || inside(p, PARTERRE_BASIN) || distRing(p, PARTERRE_BASIN) < T_basin * 0.5) continue;
    bool nearBed = false;
    for (const auto& b : beds) if (inside(p, b) || distRing(p, b) < T_bedGap) { nearBed = true; break; }
    if (nearBed) continue;
    bool rr = false;
    for (const auto& f : CENT_FLIGHTS) {
      const double r = (f.up * M_PI) / 180, u = (p[0] - f.c[0]) * jsSin(r) + (p[1] - f.c[1]) * jsCos(r), v = (p[0] - f.c[0]) * jsCos(r) - (p[1] - f.c[1]) * jsSin(r);
      if (std::fabs(u) < 33 + T_stairGap && std::fabs(v) < 10.8 + T_stairGap) { rr = true; break; }
    }
    if (rr) continue;
    bool tooNear = false;
    for (const EN& q : placed) if (jsHypot({q[0] - p[0], q[1] - p[1]}) < T_side * 1.4) { tooNear = true; break; }
    if (tooNear) continue;
    placed.push_back(p);
    const P2 q = F.xz(p[0], p[1]), t2 = F.xz(p[0] + t[0], p[1] + t[1]);
    tub(out, q.x, fit.groundAt ? fit.groundAt(q.x, q.z) : 0, q.z, headingOf(t2.x - q.x, t2.z - q.z), count++);
  }
}

}  // namespace orangerie_parterre_ts

inline void versaillesOrangerieParterre(MeshBuilder& out, const Fit& fit) { orangerie_parterre_ts::versaillesOrangerieParterre(out, fit); }

}  // namespace geo
