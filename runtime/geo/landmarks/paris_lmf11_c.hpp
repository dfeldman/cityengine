// lmF11 (c): paris/monuments/chapelle-salpetriere.ts, paris/saint-merri.ts. Line-by-line; `// file.ts:N`. Names in geo::lmf11, file-local in <file>_ts.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "js_tan.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace lmf11 {

// ---- chapelle-salpetriere.ts
namespace salpet_ts {
using palaces::Pal;
constexpr double HX = 36.7;  // :11
constexpr double HZ = 35.8;
inline const Pal P = monuments::pal("#d7cdb6", "#3f4449");
inline const Rgb LEAD = hex("#54595d");
constexpr double CX = 0;
constexpr double CZ = -0.5;
constexpr double AP = 10.2;
constexpr double EAVES = 11.2;
inline const Ring PLAN = monuments::ring({36.7, 6.2, 24.1, 6.2, 24.2, 16.4, 17.1, 23.3, 7.3, 23.4, 7.3, 35.8, -6.6, 35.8, -6.9, 23.3, -16.8, 23.4, -23.9, 16.4, -24.0, 6.5, -36.5, 6.4,
  -36.4, -7.6, -24.1, -7.6, -24.0, -17.8, -17.0, -24.6, -7.1, -24.6, -7.1, -35.8, 10.4, -35.7, 11.5, -30.8, 16.8, -31.0, 17.0, -24.6, 23.9, -17.8, 24.1, -7.6, 36.6, -7.6});
inline const Ring CHAPELS = monuments::ring({24.2, -17.9, 24.4, 16.5, 17.2, 23.6, -17.0, 23.6, -24.2, 16.5, -24.2, -17.9, -17.1, -24.8, 17.1, -24.8});

// chapelle-salpetriere.ts:23
inline Ring oct(double a) {
  const double k = a * jsTan(M_PI / 8);
  return monuments::ring({CX + a, CZ - k, CX + a, CZ + k, CX + k, CZ + a, CX - k, CZ + a, CX - a, CZ + k, CX - a, CZ - k, CX - k, CZ - a, CX + k, CZ - a});
}

// chapelle-salpetriere.ts:28
inline void between(MeshBuilder& out, const Ring& a, const Ring& b, double y0, double y1, const Rgb& c) {
  for (size_t i = 0; i < a.size(); i++) {
    const size_t j = (i + 1) % a.size();
    const double mx = (a[i].x + a[j].x) / 2 - CX;
    const double mz = (a[i].z + a[j].z) / 2 - CZ;
    const double L = jsOr1(jsHypot({mx, mz}));
    out.quad({{{a[i].x, y0, a[i].z}, {a[j].x, y0, a[j].z}, {b[j].x, y1, b[j].z}, {b[i].x, y1, b[i].z}}}, {mx / L, 0.7, mz / L}, UVQ, c, FIXED);
  }
}

// chapelle-salpetriere.ts:130
inline void arm(MeshBuilder& out, double angle, double len, double off, bool main) {
  MeshBuilder q;
  const double w = 7.05;
  const double z = -len;
  roof(q, -w - 0.2, w + 0.2, z - 0.1, -10, EAVES, 3.3, w + 0.2, 0.01, P.slate);
  palaces::pedimentOn(q, Face::mz, z, -w - 0.28, w + 0.28, EAVES, 3.3, 0.5, P.trim);
  for (const double s : {-1.0, 1.0}) block(q, s * (w - 0.5) - 0.5, s * (w - 0.5) + 0.5, z - 0.12, z + 0.2, 0.8, EAVES - 0.4, shade(P.stone, 1.03));
  monuments::roseOn(q, Face::mz, z, 0, EAVES - 3.0, 1.15, P.glass, P.trim);
  if (main) {
    block(q, -5.5, 5.5, z - 1.15, z, 0, 5.6, P.stone);
    block(q, -5.65, 5.65, z - 1.3, z, 5.6, 6.05, P.trim);
    for (const double t : {-3.4, 0.0, 3.4}) {
      palaces::archOn(q, Face::mz, z - 1.15, t, 0, 2.6, 4.6, P.deep, 0.04);
      palaces::archOn(q, Face::mz, z - 1.15, t, 0, 2.1, 4.2, P.dark, 0.08);
    }
    palaces::rectOn(q, Face::mz, z, -1.6, 1.6, 6.2, 7.0, P.deep, 0.03);
  } else {
    palaces::archOn(q, Face::mz, z, 0, 0, 2.2, 3.8, P.dark, 0.06);
    palaces::rectOn(q, Face::mz, z, -1.5, 1.5, 3.9, 4.25, P.trim, 0.1);
  }
  placed(out, q, angle, jsCos(angle) * off, -jsSin(angle) * off);
}

// chapelle-salpetriere.ts:50
inline void chapelle(MeshBuilder& out) {
  monuments::walls(out, PLAN, 0, EAVES, P.stone);
  monuments::band(out, PLAN, EAVES - 0.45, 0.45, 0.28, P.trim);
  monuments::band(out, PLAN, 0, 0.8, 0.12, P.deep);
  monuments::archesOn(out, PLAN, 3.6, 2.0, 4.8, 6.0, P.glass, 5.5);

  block(out, 7.0, 16.7, -30.9, -24.0, 0, EAVES - 0.3, P.stone);
  block(out, 7.0, 10.3, -35.6, -30.8, 0, EAVES - 0.3, P.stone);
  roof(out, 6.9, 17.0, -31.2, -23.8, EAVES - 0.3, 1.8, 0.01, 0.01, P.slate);
  roof(out, 6.9, 10.5, -35.8, -30.8, EAVES - 0.3, 1.8, 0.01, 0.01, P.slate);

  between(out, CHAPELS, oct(AP + 0.1), EAVES, 18.0, P.slate);

  arm(out, 0, 35.7, 0, true);
  arm(out, M_PI / 2, 36.4, 0.6, false);
  arm(out, M_PI, 35.75, -0.35, false);
  arm(out, -M_PI / 2, 36.6, -0.7, false);

  const Ring r = oct(AP);
  monuments::walls(out, r, 17.5, 25.5, P.stone);
  monuments::band(out, r, 25.3, 0.65, 0.4, P.trim);
  monuments::band(out, r, 18.0, 0.35, 0.2, P.trim);
  for (int i = 0; i < 8; i++) {
    const P2 a = r[i];
    const P2 b = r[(i + 1) % 8];
    const double mx = (a.x + b.x) / 2;
    const double mz = (a.z + b.z) / 2;
    const double dx = b.x - a.x;
    const double dz = b.z - a.z;
    const double L = jsHypot({dx, dz});
    const double tx = dx / L;
    const double tz = dz / L;
    const double nx = tz;
    const double nz = -tx;
    monuments::archAlong(out, mx + nx * 0.05, mz + nz * 0.05, tx, tz, nx, nz, 19.0, 3.1, 5.7, P.deep);
    monuments::archAlong(out, mx + nx * 0.09, mz + nz * 0.09, tx, tz, nx, nz, 19.2, 2.5, 5.2, P.glass);
    prism(out, a.x, a.z, 18.2, 25.3, 0.32, 6, P.trim, FIXED, 0.32, false);
  }

  const double y0 = 25.95;
  const double H = 7.4;
  const int steps = 8;
  auto prof = [&](int k) -> std::array<double, 2> {
    const double t = ((double)k / steps) * (M_PI / 2);
    return {AP * 0.97 * std::pow(jsCos(t), 0.72) + 2.0 * std::pow((double)k / steps, 2.0), y0 + H * jsSin(t)};
  };
  for (int k = 0; k < steps; k++) {
    const auto pa = prof(k);
    const auto pb = prof(k + 1);
    const double ra = pa[0], ya = pa[1];
    const double rb = pb[0], yb = pb[1];
    const Ring ring0 = oct(ra);
    const Ring ring1 = oct(rb);
    between(out, ring0, ring1, ya, yb, k % 2 ? P.slate : shade(P.slate, 0.95));
    for (int i = 0; i < 8; i++) beam(out, {ring0[i].x, ya + 0.03, ring0[i].z}, {ring1[i].x, yb + 0.03, ring1[i].z}, 0.09, LEAD);
  }
  const Ring lr = oct(2.5);
  monuments::walls(out, lr, 33.0, 37.2, shade(P.slate, 1.25));
  monuments::band(out, lr, 33.0, 0.4, 0.3, LEAD);
  monuments::band(out, lr, 37.1, 0.3, 0.25, LEAD);
  for (int i = 0; i < 8; i++) {
    const P2 a = lr[i];
    const P2 b = lr[(i + 1) % 8];
    const double dx = b.x - a.x;
    const double dz = b.z - a.z;
    const double L = jsHypot({dx, dz});
    monuments::archAlong(out, (a.x + b.x) / 2 + (dz / L) * 0.03, (a.z + b.z) / 2 - (dx / L) * 0.03, dx / L, dz / L, dz / L, -dx / L, 34.0, 1.0, 2.5, P.dark);
  }
  palaces::clockOn(out, Face::mz, CZ - 2.5, CX, 35.6, 0.62, P);
  between(out, oct(2.65), oct(0.7), 37.4, 39.0, P.slate);
  prism(out, CX, CZ, 39.0, 39.8, 0.55, 8, LEAD, FIXED, 0.28, false);
  prism(out, CX, CZ, 39.8, 40.3, 0.3, 8, P.gold, FIXED, 0.24, false);
  beam(out, {CX, 40.3, CZ}, {CX, 42.4, CZ}, 0.035, P.dark);
  beam(out, {CX - 0.5, 41.8, CZ}, {CX + 0.5, 41.8, CZ}, 0.03, P.dark);
}
}  // namespace salpet_ts

// chapelle-salpetriere.ts:46
inline void chapelleSalpetriere(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, salpet_ts::HX, salpet_ts::HZ, [](MeshBuilder& q) { salpet_ts::chapelle(q); });
}

// ---- saint-merri.ts
namespace merri_ts {
// saint-merri.ts:24
inline std::optional<std::array<double, 2>> across(const Ring& ring, double z0) {
  std::vector<double> xs;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 p = ring[i], q = ring[(i + 1) % ring.size()];
    if ((p.z > z0) != (q.z > z0)) xs.push_back(p.x + ((z0 - p.z) / (q.z - p.z)) * (q.x - p.x));
  }
  if (xs.size() < 2) return std::nullopt;
  double mn = xs[0], mx = xs[0];
  for (const double v : xs) { mn = std::min(mn, v); mx = std::max(mx, v); }
  return std::array<double, 2>{mn, mx};
}

// saint-merri.ts:33
inline bool inRing(const Ring& ring, double x, double z) {
  bool c = false;
  const int n = (int)ring.size();
  for (int i = 0, j = n - 1; i < n; j = i++) {
    const P2 a = ring[i], b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) c = !c;
  }
  return c;
}

// saint-merri.ts:41
inline void church(MeshBuilder& out, double hx, double hz, const std::optional<Ring>& ring) {
  const Rgb stone = hex("#b9ad95");
  const Rgb trim = shade(stone, 1.05);
  const Rgb slate = hex("#4b525a");
  const Rgb lead = hex("#6a6e70");
  const Rgb dark = hex("#2d2c2a");
  const Ring plan = ring ? monuments::ccw(*ring)
                         : monuments::ccw(Ring{{-std::min(hx, 16.0), -hz}, {std::min(hx, 16.0), -hz}, {std::min(hx, 16.0), hz}, {-std::min(hx, 16.0), hz}});
  const auto ab = across(plan, 0);
  const double a = ab ? (*ab)[0] : -std::min(hx, 16.0);
  const double b = ab ? (*ab)[1] : std::min(hx, 16.0);
  const double c = (a + b) / 2;
  const double zf = -hz;
  const double zb = hz;
  monuments::walls(out, plan, 0, 13, stone);
  capPolygonWithHoles(out, {plan}, 13, lead, FIXED);
  monuments::walls(out, plan, 13, 13.8, trim);

  MeshBuilder nave;
  block(nave, -6.5, 6.5, zf, zb - 8, 0, 25, stone);
  roof(nave, -6.8, 6.8, zf, zb - 8, 25, 9, 6.8, 0, slate);
  prism(nave, 0, zb - 8, 0, 25, 6.5, 7, stone);
  prism(nave, 0, zb - 8, 25, 31, 6.8, 7, slate, 0, 0.3);
  for (const double sx : {-1.0, 1.0}) {
    MeshBuilder side;
    for (double z = zf + 7; z < zb - 12; z += 6) pointedPane(side, -6.56, sx < 0 ? -(z + 3) : z + 3, 15, 2.2, 7.5, dark);
    rotated(nave, side, sx < 0 ? M_PI / 2 : -M_PI / 2);
  }
  for (const auto& e : std::vector<std::array<double, 3>>{{-4.2, 2.4, 6.5}, {0, 3.4, 8}, {4.2, 2.4, 6.5}}) {
    const double x = e[0], w = e[1], h = e[2];
    pointedPane(nave, zf - 0.02, x, 0.5, w + 0.8, h + 0.8, trim);
    pointedPane(nave, zf - 0.04, x, 0.5, w, h, dark);
    pediment(nave, x - w / 2 - 0.5, x + w / 2 + 0.5, zf - 0.3, h + 1.1, 2.8, 0.4, trim);
  }
  pointedPane(nave, zf - 0.02, 0, 11, 5.4, 10, dark);
  for (int k = -2; k <= 2; k++) pane(nave, Face::mz, zf - 0.05, k * 0.9, 11, 0.12, 7, trim, 0.04);
  pediment(nave, -6.5, 6.5, zf - 0.1, 25, 8, 1, stone);
  for (const double x : {-6.5, 6.5}) geo::pinnacle(nave, x, zf + 0.3, 23, 7, 0.9, trim);
  placed(out, nave, 0, c, 0);

  for (double z = zf + 7; z < zb - 10; z += 6) {
    for (const double sx : {-1.0, 1.0}) {
      const double px = c + sx * 11.5;
      if (!inRing(plan, px, z)) continue;
      block(out, px - 0.5, px + 0.5, z - 0.5, z + 0.5, 13, 16, stone);
      geo::pinnacle(out, px, z, 16, 4, 0.7, trim);
      beam(out, {px, 15, z}, {c + sx * 6.6, 21.5, z}, 0.3, stone, 0.5);
    }
  }
  const double tx = a + 3.5;
  const double tz = zf + 3.5;
  if (inRing(plan, tx, tz) || !ring) {
    block(out, tx - 3.5, tx + 3.5, tz - 3.5, tz + 3.5, 0, 34, stone);
    block(out, tx - 3.8, tx + 3.8, tz - 3.8, tz + 3.8, 33, 34.6, trim);
    for (const double y : {18.0, 26.0}) pointedPane(out, tz - 3.52, tx, y, 1.6, 5.2, dark);
    prism(out, tx + 3, tz - 3, 20, 38, 1.1, 8, stone);
    prism(out, tx + 3, tz - 3, 38, 41, 1.3, 8, slate, 0, 0.1);
  }
}
}  // namespace merri_ts

// saint-merri.ts:8
inline void saintMerri(MeshBuilder& out, const Fit& fit) {
  std::optional<Ring> ring;
  if (fit.ring && fit.ring->size() >= 3) ring = *fit.ring;
  if (fit.hx > fit.hz) {
    MeshBuilder q;
    std::optional<Ring> r2;
    if (ring) {
      Ring m;
      for (const P2& p : *ring) m.push_back({-p.z, p.x});
      r2 = m;
    }
    merri_ts::church(q, fit.hz, fit.hx, r2);
    rotated(out, q, M_PI / 2);
    return;
  }
  merri_ts::church(out, fit.hx, fit.hz, ring);
}

}  // namespace lmf11
}  // namespace geo
