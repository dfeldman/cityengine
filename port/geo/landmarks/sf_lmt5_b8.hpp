// lmT5b batch 8: sf/carmelite.ts (carmeliteMonastery) with ec4-podium.ts's inset(). `// file.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "sf_ec4_helpers.hpp"

namespace geo {
namespace sf_lmt5_b8_ts {

using sf_ec4_ts::norm;
using sf_ec4_ts::outward;
using sf_ec4_ts::walls;

// ec4-podium.ts:41 inset
inline Ring inset(const Ring& ring, double d) {
  const int n = (int)ring.size();
  Ring r;
  for (int i = 0; i < n; i++) {
    const P2 p = ring[i], a = ring[(i - 1 + n) % n], b = ring[(i + 1) % n];
    const P2 n1 = norm(-(p.z - a.z), p.x - a.x), n2 = norm(-(b.z - p.z), b.x - p.x);
    const double mx = n1.x + n2.x, mz = n1.z + n2.z;
    const double k = d / jsMax(0.35, (mx * n1.x + mz * n1.z));
    r.push_back({p.x + mx * k, p.z + mz * k});
  }
  return r;
}

// ---- carmelite.ts
namespace cm {
constexpr double Cx = -3636, Cz = -1968;
inline Ring rel(std::initializer_list<std::array<double, 2>> pts) { Ring r; for (const auto& p : pts) r.push_back({p[0] - Cx, p[1] - Cz}); return r; }
inline Ring ccw(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  if (a > 0) return r;
  Ring o(r.rbegin(), r.rend());
  return o;
}
constexpr Rgb CREAM{0.9, 0.82, 0.68};
constexpr Rgb TRIM{0.84, 0.74, 0.58};
constexpr Rgb TILE{0.66, 0.32, 0.22};
constexpr Rgb GLASS{0.16, 0.18, 0.2};
constexpr Rgb CYPRESS{0.18, 0.3, 0.16};

// carmelite.ts:25
inline void tileRoof(MeshBuilder& out, const Ring& ring, const Ring* hole, double y, double rise, double tag) {
  const Ring lip = inset(ring, -0.5), top = inset(ring, 3.2);
  for (size_t i = 0; i < lip.size(); i++) {
    const size_t j = (i + 1) % lip.size();
    const P2 o = outward(ring, (int)i);
    out.quad({{V3{lip[i].x, y, lip[i].z}, V3{lip[j].x, y, lip[j].z}, V3{top[j].x, y + rise, top[j].z}, V3{top[i].x, y + rise, top[i].z}}}, {o.x * 0.4, 1, o.z * 0.4}, UVQ, TILE, tag);
  }
  if (hole) {
    const Ring hl = inset(*hole, -0.5), ht = inset(*hole, 3.2);
    for (size_t i = 0; i < hl.size(); i++) {
      const size_t j = (i + 1) % hl.size();
      const P2 o = outward(*hole, (int)i);
      out.quad({{V3{hl[i].x, y, hl[i].z}, V3{hl[j].x, y, hl[j].z}, V3{ht[j].x, y + rise, ht[j].z}, V3{ht[i].x, y + rise, ht[i].z}}}, {o.x * 0.4, 1, o.z * 0.4}, UVQ, TILE, tag);
    }
    capPolygonWithHoles(out, {top, ht}, y + rise, TILE, tag);
  }
}
}  // namespace cm

// carmelite.ts:41
inline void carmeliteMonastery(MeshBuilder& out, const Fit&) {
  using namespace cm;
  const Ring OUTER = ccw(rel({{-3645, -1953}, {-3615, -1948}, {-3610, -1979}, {-3615, -1979}, {-3611, -1992}, {-3612, -1996}, {-3637, -2000}, {-3645, -2002}, {-3654, -2002}, {-3656, -1991}, {-3653, -1987}, {-3656, -1967}, {-3659, -1967}, {-3663, -1938}, {-3648, -1935}, {-3645, -1953}}));
  Ring COURT = ccw(rel({{-3640, -1965}, {-3624, -1962}, {-3621, -1981}, {-3637, -1984}}));
  COURT = Ring(COURT.rbegin(), COURT.rend());
  const double stucco = surfaceTag("stucco"), tile = surfaceTag("tile");
  const double H = 9.5;
  for (const Ring* rp : std::initializer_list<const Ring*>{&OUTER, &COURT}) {
    const Ring& ring = *rp;
    walls(out, ring, 0, H, CREAM, stucco);
    walls(out, inset(ring, -0.03), H - 0.45, H, TRIM, stucco);
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      const P2 o = outward(ring, (int)i);
      const double n = std::floor(L / 3.2);
      for (int k = 0; k < n; k++) {
        const double t = (k + 0.5) / n, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
        for (const double y : {4.6, 7.6}) box(out, x + o.x * 0.04, y, z + o.z * 0.04, std::fabs(o.z) * 0.45 + 0.02, 0.6, std::fabs(o.x) * 0.45 + 0.02, GLASS, 0);
      }
    }
  }
  tileRoof(out, OUTER, &COURT, H, 2.2, tile);
  for (double z = -22; z <= 14; z += 1.9) prism(out, 26.2, z, 0, 4.4, 1.25, 8, CYPRESS, 0, 1.05);
  const double zc = -28.5, nx0 = -18, nx1 = 22, hw = 5.6, NH = 13;
  box(out, (nx0 + nx1) / 2, NH / 2, zc, (nx1 - nx0) / 2, NH / 2, hw, CREAM, stucco);
  box(out, (nx0 + nx1) / 2, NH - 0.3, zc, (nx1 - nx0) / 2 + 0.25, 0.3, hw + 0.25, TRIM, stucco);
  for (const double s : {-1.0, 1.0}) {
    out.quad({{V3{nx0, NH, zc + s * (hw + 0.6)}, V3{nx1, NH, zc + s * (hw + 0.6)}, V3{nx1, NH + 3.4, zc}, V3{nx0, NH + 3.4, zc}}}, {0, 1, s * 0.6}, UVQ, TILE, tile);
    for (double x = nx0 + 5; x < nx1 - 6; x += 4.4) {
      const double cz = zc + s * (hw + 0.03);
      for (int k = 0; k < 10; k++) {
        const double a0 = ((double)k / 10) * M_PI * 2, a1 = ((double)(k + 1) / 10) * M_PI * 2, r = 0.75;
        out.quad({{V3{x, 9.2, cz}, V3{x + jsCos(a0) * r, 9.2 + jsSin(a0) * r, cz}, V3{x + jsCos(a1) * r, 9.2 + jsSin(a1) * r, cz}, V3{x, 9.2, cz}}}, {0, 0, s}, UVQ, GLASS, 0);
      }
      box(out, x, 9.2, zc + s * (hw + 0.02), 0.95, 0.95, 0.01, TRIM, stucco);
    }
  }
  const double dx = nx0 + 4;
  prism(out, dx, zc, NH, NH + 3.2, hw + 0.6, 8, CREAM, stucco);
  for (int k = 0; k < 8; k++) {
    const double a = ((k + 0.5) / 8) * M_PI * 2;
    box(out, dx + jsCos(a) * (hw + 0.62), NH + 1.6, zc + jsSin(a) * (hw + 0.62), 0.35, 0.8, 0.35, GLASS, 0);
  }
  dome(out, dx, zc, NH + 3.2, hw + 0.3, 4.8, TILE, 16);
  prism(out, dx, zc, NH + 7.9, NH + 9.4, 1.0, 8, CREAM, stucco);
  dome(out, dx, zc, NH + 9.4, 1.1, 0.9, TILE, 8);
  prism(out, dx, zc, NH + 10.2, NH + 11.4, 0.08, 4, Rgb{0.3, 0.3, 0.3}, 0);
  const double fx = nx1 + 0.05;
  box(out, fx + 0.3, 4, zc, 0.35, 4, 3.4, TRIM, stucco);
  for (int k = 0; k < 6; k++) box(out, fx + 0.5, 1 + k * 1.15, zc, 0.12, 0.35, 3.0 - k * 0.15, Rgb{0.78, 0.66, 0.5}, stucco);
  box(out, fx + 0.42, 2.2, zc, 0.06, 2.2, 1.3, Rgb{0.35, 0.22, 0.14}, 0);
  for (int k = 0; k < 6; k++) { const double a = (M_PI * (k + 0.5)) / 6; box(out, fx + 0.42, 4.4 + jsSin(a) * 1.3, zc + jsCos(a) * 1.3, 0.06, 0.22, 0.22, Rgb{0.35, 0.22, 0.14}, 0); }
  for (int k = 0; k < 5; k++) {
    const double z = zc - 3.2 + k * 1.6;
    box(out, fx + 0.1, 9.6, z, 0.12, 1.1, 0.55, Rgb{0.2, 0.18, 0.16}, 0);
    box(out, fx + 0.2, 10.75, z, 0.14, 0.12, 0.62, TRIM, stucco);
  }
  for (int k = 0; k < 4; k++) box(out, fx, NH + 0.6 + k * 0.7, zc, 0.3, 0.35, hw - 0.9 - k * 1.2, CREAM, stucco);
  const double tx = nx1 - 2.5, tz = zc + hw + 2.6;
  box(out, tx, 8.5, tz, 2.1, 8.5, 2.1, CREAM, stucco);
  box(out, tx, 17.2, tz, 2.3, 0.2, 2.3, TRIM, stucco);
  const double oo[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& q : oo) for (const double s : {-0.9, 0.9}) {
    const double ox = q[0], oz = q[1];
    box(out, tx + ox * 2.12 + (oz != 0 ? s : 0), 15.4, tz + oz * 2.12 + (ox != 0 ? s : 0), ox != 0 ? 0.02 : 0.5, 1.2, oz != 0 ? 0.02 : 0.5, GLASS, 0);
  }
  prism(out, tx, tz, 17.4, 19.4, 2.4, 4, TILE, tile, 0.9);
  dome(out, tx, tz, 19.4, 0.95, 1.1, TILE, 8);
  box(out, tx, 21.1, tz, 0.06, 0.6, 0.06, Rgb{0.3, 0.3, 0.3}, 0);
  box(out, tx, 21.3, tz, 0.3, 0.06, 0.06, Rgb{0.3, 0.3, 0.3}, 0);
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "carmeliteMonastery") carmeliteMonastery(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "carmeliteMonastery"; }

}  // namespace sf_lmt5_b8_ts
}  // namespace geo
