// landmarks/paris/palaces/canopee.ts — canopee (La Canopee, the roof over the Forum des Halles). Line-by-line; `// canopee.ts:N`.
// `out.grounds.push` (the draped paving under the roof) goes to MeshBuilder::grounds.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <utility>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "gothic.hpp"

namespace geo {
namespace canopee_ts {

using Ground = std::function<double(double, double)>;  // canopee.ts:156

// canopee.ts:9
constexpr double HX = 64.9;
// canopee.ts:10
constexpr double HZ = 73.8;
// canopee.ts:11
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// canopee.ts:14-26 colours
inline const Rgb GLASS_A = hex("#8f8d72");
inline const Rgb GLASS_B = hex("#848268");
inline const Rgb SOFFIT_A = hex("#8c7c52");
inline const Rgb SOFFIT_B = hex("#7e6f48");
inline const Rgb RIB = hex("#dcdcd2");
inline const Rgb WING_GLASS = hex("#4c5a55");
inline const Rgb SHOP_GLASS = hex("#2c3431");
inline const Rgb WING_FIN = hex("#b5a988");
inline const Rgb FASCIA = hex("#d2cdbb");
inline const Rgb WHITE = hex("#e6e6e2");

// canopee.ts:29 Where the roof comes to: the wings' outer walls and the roof's own edge on the garden, as OSM draws them.
inline const Ring OUTLINE = palaces::pts({
  -64.7, -69.8, -63.3, -71.4, 27.1, -73.6, 56, -73.3, 61.7, -68.4, 64.5, -57.9, 63.9, -43.3, 59.4, -26.5, 56.9, -23.8, 52, -14.8, 50, -8.4, 50.8, -4.1,
  57.8, 8.9, 59.5, 10.3, 64.5, 30.2, 64.9, 54.3, 63.1, 65.8, 60, 71, 53.4, 73.5, -62.6, 73.7, -64.4, 68.5, -64.9, 52.9, -63.8, 39.6, -62.1, 26.7, -60.5, 6.3,
  -60.4, -1.7, -60.7, -19.1, -61.7, -34.4, -64, -54.4, -64.9, -64.7,
});
// canopee.ts:36 The two wings
inline const Ring NORTH = palaces::pts({-61.6, 45.8, -60.1, 43.3, -56.7, 42.2, -15.6, 42.1, 32, 9.1, 58.3, 9, 59.5, 10.3, 64.5, 30.2, 64.9, 54.3, 63.1, 65.8, 60, 71, 53.4, 73.5, -62.6, 73.7, -62.8, 51});
// canopee.ts:37
inline const Ring SOUTH = palaces::pts({-63.3, -71.4, 27.1, -73.6, 56, -73.3, 61.7, -68.4, 64.5, -57.9, 63.9, -43.3, 59.4, -26.5, 56.9, -23.8, 33.5, -23.9, -14.8, -58, -18.5, -58.8, -60, -58.6, -62.9, -63.4});
// canopee.ts:44 The void between them: the rim of the hole, in plan
inline const Ring PIT = palaces::pts({-59, -36, -42, -50, -20, -47, 20, -19, 30, -13, 33, -7, 30, -1.5, 20, 3, -18, 27, -58, 28});

// canopee.ts:47 The roof's centre: the low point its ribs fall to, over the patio.
constexpr double CX = -6;
// canopee.ts:48
constexpr double CZ = -7;
// canopee.ts:49
constexpr int SECTORS = 64;
// canopee.ts:51 Stations from the centre (0) to the edge (1).
inline const std::vector<double> STATIONS = {0.1, 0.2, 0.33, 0.47, 0.62, 0.74, 0.86, 0.95, 1};
// canopee.ts:53 the wings' flat heads
constexpr double WING_H = 10;

// canopee.ts:56 The distance from the centre to the outline along the ray at `a` (0 faces -z, positive toward +x).
inline double reach(double a) {
  const double dx = jsSin(a);
  const double dz = -jsCos(a);
  double best = 1e9;
  for (size_t i = 0; i < OUTLINE.size(); i++) {
    const P2& p = OUTLINE[i];
    const P2& q = OUTLINE[(i + 1) % OUTLINE.size()];
    const double ex = q.x - p.x;
    const double ez = q.z - p.z;
    const double det = dx * -ez - dz * -ex;
    if (std::fabs(det) < 1e-6) continue;
    const double fx = p.x - CX;
    const double fz = p.z - CZ;
    const double t = (fx * -ez - fz * -ex) / det;
    const double u = (dx * fz - dz * fx) / det;
    if (t > 0 && u >= 0 && u <= 1 && t < best) best = t;
  }
  return best;
}

// canopee.ts:74 How high the roof's edge is at `a`
inline double edgeHeight(double a) {
  const double garden = jsCos(a + M_PI / 2);
  const double lescot = jsCos(a - M_PI / 2);
  const double g = garden > 0 ? std::pow(garden, 3) : 0;
  const double l = lescot > 0 ? std::pow(lescot, 8) : 0;
  return 10.7 + 3.4 * g + 1.6 * l + 0.4 * jsSin(a * 7);
}

// canopee.ts:84 The roof's height at angle `a`, station `r`
inline double roofAt(double a, double r) {
  if (r < 0.62) {
    const double t = jsMax(0, r - 0.1) / 0.52;
    return 11.2 + (15.4 - 11.2) * (t * t * (3 - 2 * t));
  }
  const double t = (r - 0.62) / 0.38;
  return 15.4 + (edgeHeight(a) - 15.4) * std::pow(t, 2.4);
}

// canopee.ts:94 The roof's height over the point (x, z).
inline double roofOver(double x, double z) {
  const double dx = x - CX;
  const double dz = z - CZ;
  const double a = jsAtan2(dx, -dz);
  return roofAt(a, jsMin(1, jsHypot({dx, dz}) / reach(a)));
}

// canopee.ts:213 The roof from under it: wound to face down, but lit as if it faced up.
inline void soffit(MeshBuilder& out, const std::array<V3, 4>& c, const V3& down, const Rgb& colour) {
  out.quad(c, down, UV, colour, FIXED);
  const size_t at = out.normals.size() - 12;
  for (int i = 0; i < 4; i++) {
    out.normals[at + i * 3] = 0;
    out.normals[at + i * 3 + 1] = 1;
    out.normals[at + i * 3 + 2] = 0;
  }
}

// canopee.ts:158
inline void roofField(MeshBuilder& out) {
  auto a = [](int k) -> double { return ((double)(k % SECTORS) / SECTORS) * M_PI * 2 - M_PI; };  // canopee.ts:159
  std::vector<double> R;
  for (int k = 0; k < SECTORS; k++) R.push_back(reach(a(k)));
  auto P = [&](int k, int i, double dy = 0) -> V3 {
    const int K = (k + SECTORS) % SECTORS;
    const double r = STATIONS[i];
    const double an = a(K);
    return {CX + jsSin(an) * R[K] * r, roofAt(an, r) + dy, CZ - jsCos(an) * R[K] * r};
  };
  const int ns = (int)STATIONS.size();
  for (int k = 0; k < SECTORS; k++) {
    for (int i = 0; i + 1 < ns; i++) {
      const std::array<V3, 4> c = {{P(k, i), P(k + 1, i), P(k + 1, i + 1), P(k, i + 1)}};
      const V3 u = {c[1][0] - c[0][0], c[1][1] - c[0][1], c[1][2] - c[0][2]};
      const V3 v = {c[3][0] - c[0][0], c[3][1] - c[0][1], c[3][2] - c[0][2]};
      V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
      const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
      n = {n[0] / l, n[1] / l, n[2] / l};
      if (n[1] < 0) n = {-n[0], -n[1], -n[2]};
      // canopee.ts:177 the lamellae run with the ribs: a stripe to a sector, a little lighter in toward the ridge
      const int tone = k % 2;
      const double lit = 0.94 + 0.1 * jsSin(((double)i / (ns - 1)) * M_PI);
      out.quad(c, n, UV, shade(tone ? GLASS_A : GLASS_B, lit), FIXED);
      soffit(out, c, {-n[0], -n[1], -n[2]}, shade(tone ? SOFFIT_A : SOFFIT_B, lit));
    }
  }
  // canopee.ts:183 the low point: a flat lens of glass the ribs fall to, two wedges to the quad
  for (int k = 0; k < SECTORS; k += 2) {
    const std::array<V3, 4> c = {{V3{CX, 11.2, CZ}, P(k, 0), P(k + 1, 0), P(k + 2, 0)}};
    out.quad(c, V3{0, 1, 0}, UV, GLASS_A, FIXED);
    soffit(out, c, {0, -1, 0}, SOFFIT_A);
  }
  // canopee.ts:189 the ribs, falling along every third line
  for (int k = 0; k < SECTORS; k += 3) {
    for (int i = 0; i + 1 < ns; i++) strut(out, P(k, i, -0.1), P(k, i + 1, -0.1), 0.3, 0.62, RIB, FIXED, false);
  }
  // canopee.ts:193 the rings across them, and the heavy edge
  for (int i : {0, 2, 4}) {
    for (int k = 0; k < SECTORS; k += 3) strut(out, P(k, i, 0.02), P(k + 3, i, 0.02), 0.16, 0.2, shade(RIB, 0.96), FIXED, false);
  }
  const int last = ns - 1;
  for (int k = 0; k < SECTORS; k++) strut(out, P(k, last), P(k + 1, last), 0.3, 0.5, RIB, FIXED, false);
}

// canopee.ts:226 A wing's walls stand back under the roof's overhang wherever they meet the streets.
inline Ring setBack(const Ring& ring) {
  auto near = [](const P2& p) -> bool {
    for (size_t i = 0; i < OUTLINE.size(); i++) {
      const P2& a = OUTLINE[i];
      const P2& b = OUTLINE[(i + 1) % OUTLINE.size()];
      const double ex = b.x - a.x;
      const double ez = b.z - a.z;
      const double t = jsMax(0, jsMin(1, ((p.x - a.x) * ex + (p.z - a.z) * ez) / jsOr1(ex * ex + ez * ez)));
      if (jsHypot({a.x + ex * t - p.x, a.z + ez * t - p.z}) < 1.5) return true;
    }
    return false;
  };
  Ring out;
  for (const P2& p : ring) {
    if (!near(p)) { out.push_back(p); continue; }
    const double d = jsOr1(jsHypot({CX - p.x, CZ - p.z}));
    out.push_back({p.x + ((CX - p.x) / d) * 3.4, p.z + ((CZ - p.z) / d) * 3.4});
  }
  return out;
}

// canopee.ts:249 One of the two buildings
inline void wing(MeshBuilder& out, const Ring& ring) {
  const size_t n = ring.size();
  double area = 0;
  for (size_t i = 0; i < n; i++) area += ring[i].x * ring[(i + 1) % n].z - ring[(i + 1) % n].x * ring[i].z;
  const double s = area > 0 ? 1 : -1;
  const double shopTop = 4.3;
  const double FIN = 1.7;
  for (size_t i = 0; i < n; i++) {
    const P2& a = ring[i];
    const P2& b = ring[(i + 1) % n];
    const double L0 = jsHypot({b.x - a.x, b.z - a.z});
    if (L0 < 0.5) continue;
    // canopee.ts:261 (a point just inside this wall)
    const P2 inside = {(a.x + b.x) / 2 - ((b.z - a.z) / L0) * s, (a.z + b.z) / 2 + ((b.x - a.x) / L0) * s};
    const gothic::EdgeFrame fr = gothic::edgeFrame(out, a, b, inside);
    const double L = fr.L;
    gothic::rect(fr, 0, L, -2, shopTop, 0, SHOP_GLASS);
    gothic::rect(fr, 0, L, shopTop, WING_H, 0, WING_GLASS);
    // canopee.ts:266 the fascia over the shops, the floor band, the head
    gothic::boxOn(fr, 0, L, shopTop - 0.4, shopTop + 0.15, 0, 0.4, FASCIA, true);
    gothic::rect(fr, 0, L, 7.1, 7.35, 0.1, shade(WING_FIN, 0.82));
    gothic::boxOn(fr, 0, L, WING_H - 0.3, WING_H, 0, 0.3, shade(WING_FIN, 0.92));
    // canopee.ts:270 the fins, and the shops' mullions at every other one
    const int fins = (int)jsMax(1, jsRound(L / FIN));
    for (int f = 0; f <= fins; f++) {
      const double u = (L * f) / fins;
      gothic::rib(fr, {u, shopTop + 0.15}, {u, WING_H - 0.3}, 0.2, 0, 0.5, f % 2 ? WING_FIN : shade(WING_FIN, 0.9));
      if (f % 2 == 0) gothic::rect(fr, u - 0.05, u + 0.05, 0, shopTop - 0.4, 0.04, shade(FASCIA, 0.7));
    }
  }
  capPolygonWithHoles(out, {ring}, WING_H, shade(FASCIA, 0.8), FIXED);
}

// canopee.ts:398 One escalator from its head to its foot
inline void escalator(MeshBuilder& out, const V3& top, const V3& bot) {
  const double dx = bot[0] - top[0];
  const double dz = bot[2] - top[2];
  const double L = jsOr1(jsHypot({dx, dz}));
  const double sx = -(dz / L) * 0.55;
  const double sz = (dx / L) * 0.55;
  const Rgb steel = hex("#aeb1ae");
  auto up = [&](const V3& p, double a, double y) -> V3 { return {p[0] + sx * a, p[1] + y, p[2] + sz * a}; };
  // canopee.ts:406 the truss under it
  strut(out, up(top, 0, -0.25), up(bot, 0, -0.25), 1.2, 0.5, steel, FIXED, false);
  // canopee.ts:408 the treads
  out.quad({{up(top, -1, 0.02), up(top, 1, 0.02), up(bot, 1, 0.02), up(bot, -1, 0.02)}}, V3{0, 1, 0}, UV, hex("#3b3d3e"), FIXED);
  for (double s : {-1.0, 1.0}) {
    // canopee.ts:411 the glass side, both ways, and its handrail
    const V3 n = {(sx / 0.55) * s, 0, (sz / 0.55) * s};
    const std::array<V3, 4> q = {{up(top, s, 0), up(bot, s, 0), up(bot, s, 0.95), up(top, s, 0.95)}};
    out.quad(q, n, UV, hex("#a9bdb6"), FIXED);
    out.quad(q, V3{-n[0], 0, -n[2]}, UV, hex("#93a8a1"), FIXED);
    strut(out, up(top, s, 1), up(bot, s, 1), 0.09, 0.09, hex("#1c1d1e"), FIXED, false);
  }
}

// canopee.ts:296 THE VOID: the floor on the ground under it, the wall of the well, the rim's glass balustrade, escalators, poles, the mall's box
inline void well(MeshBuilder& out, const Ground& ground) {
  // canopee.ts:298 the rim's extent along x: strips across the hole, from its two walls in
  auto zRange = [](double x) -> std::optional<std::array<double, 2>> {
    double lo = INFINITY;
    double hi = -INFINITY;
    for (size_t i = 0; i < PIT.size(); i++) {
      const P2& a = PIT[i];
      const P2& b = PIT[(i + 1) % PIT.size()];
      if ((a.x <= x) == (b.x <= x)) continue;
      const double z = a.z + ((x - a.x) / (b.x - a.x)) * (b.z - a.z);
      lo = jsMin(lo, z);
      hi = jsMax(hi, z);
    }
    if (lo < hi) return std::array<double, 2>{lo, hi};
    return std::nullopt;
  };
  const double STRIP = 6;
  const int ROWS = 8;
  const Rgb DARK = hex("#29292a");
  const Rgb EDGE = hex("#6e6b64");
  for (double x = -59; x < 33; x += STRIP) {
    const double x1 = jsMin(33, x + STRIP);
    const auto r0 = zRange(x + 0.01);
    const auto r1 = zRange(x1 - 0.01);
    if (!r0 || !r1) continue;
    for (int j = 0; j < ROWS; j++) {
      const double t0 = (double)j / ROWS;
      const double t1 = (double)(j + 1) / ROWS;
      auto corner = [&](double xx, const std::array<double, 2>& r, double t) -> V3 {
        const double z = r[0] + (r[1] - r[0]) * t;
        return {xx, ground(xx, z) + 0.06, z};
      };
      // canopee.ts:322 the paint: from the rim's pale step down to the dark of the middle
      const double inZ = 1 - std::fabs((t0 + t1) / 2 - 0.5) * 2;
      const double inX = 1 - std::fabs((x + x1) / 2 + 9) / 50;
      const double k = jsMin(1, jsMin(inZ * 2.2, jsMax(0, inX) * 2.6));
      const double band = ((j + (int)std::floor((x + 59) / STRIP)) % 2) ? 1 : 0.96;
      const Rgb c = {(EDGE[0] + (DARK[0] - EDGE[0]) * k) * band, (EDGE[1] + (DARK[1] - EDGE[1]) * k) * band, (EDGE[2] + (DARK[2] - EDGE[2]) * k) * band};
      out.quad({{corner(x, *r0, t0), corner(x1, *r1, t0), corner(x1, *r1, t1), corner(x, *r0, t1)}}, V3{0, 1, 0}, UV, c, FIXED);
    }
  }
  // canopee.ts:331 the garden side's steps, going down into it: bands across the floor
  for (int k = 0; k < 6; k++) {
    const double x = -55 + k * 2;
    const double z0 = -32;
    const double z1 = 24;
    const int N = 4;
    for (int j = 0; j < N; j++) {
      const double za = z0 + ((z1 - z0) * j) / N;
      const double zb = z0 + ((z1 - z0) * (j + 1)) / N;
      const Rgb c = hex("#7b7870");
      out.quad({{V3{x, ground(x, za) + 0.1, za}, V3{x + 0.7, ground(x + 0.7, za) + 0.1, za}, V3{x + 0.7, ground(x + 0.7, zb) + 0.1, zb}, V3{x, ground(x, zb) + 0.1, zb}}}, V3{0, 1, 0}, UV, c, FIXED);
    }
  }
  // canopee.ts:342 the rim: the well's wall, a pale coping, posts and a rail, glass between. Gaps at the escalators' heads
  const Rgb glass = hex("#9fb4ad");
  const Rgb rail = WHITE;
  const P2 inside = {-9, -9};
  const std::array<std::array<double, 2>, 3> gaps = {{{-58.3, 8}, {-58.6, -14}, {33, -7}}};
  const double PANEL = 3.2;
  for (size_t i = 0; i < PIT.size(); i++) {
    const P2& a = PIT[i];
    const P2& b = PIT[(i + 1) % PIT.size()];
    // canopee.ts:349 the frame faces INTO the hole
    const gothic::EdgeFrame fr = gothic::edgeFrame(out, b, a, P2{2 * a.x - inside.x, 2 * a.z - inside.z});
    const double L = fr.L;
    const int n = (int)jsMax(1, jsRound(L / PANEL));
    for (int p = 0; p < n; p++) {
      const double u0 = (L * p) / n;
      const double u1 = (L * (p + 1)) / n;
      const V3 pa = fr.P(u0, 0, 0);
      const V3 pb = fr.P(u1, 0, 0);
      const double max_ = (pa[0] + pb[0]) / 2, maz = (pa[2] + pb[2]) / 2;
      const double yFloor = jsMin(ground(pa[0], pa[2]), ground(pb[0], pb[2])) - 0.1;
      // canopee.ts:359 (the wall into the well, only where the ground has fallen far enough to see one)
      if (yFloor < -0.25) gothic::rect(fr, u0, u1, yFloor, 0.1, 0, hex("#55534d"));
      bool gap = false;
      for (const auto& g : gaps) if (jsHypot({max_ - g[0], maz - g[1]}) < 2.2) { gap = true; break; }
      if (gap) continue;
      gothic::rect(fr, u0, u1, 0.12, 1.05, 0.02, glass);
      fr.out->quad({{fr.P(u0, 0.12, 0.03), fr.P(u1, 0.12, 0.03), fr.P(u1, 1.05, 0.03), fr.P(u0, 1.05, 0.03)}}, V3{-fr.n[0], 0, -fr.n[2]}, UV, shade(glass, 0.9), FIXED);
      gothic::bar(fr, {u0, 0}, {u0, 1.12}, 0.07, 0.05, rail);
    }
    gothic::boxOn(fr, 0, L, 1.05, 1.12, -0.04, 0.04, rail);
    gothic::boxOn(fr, 0, L, -0.1, 0.14, -0.3, 0.3, hex("#b5b2a6"));
  }
  // canopee.ts:370 the escalators: a pair at each of two heads on the garden side, and one in the narrow end
  auto down = [&](double x0, double z0, double x1, double z1) {
    for (double off : {-1.0, 1.0}) {
      const double L = jsOr1(jsHypot({x1 - x0, z1 - z0}));
      const double sx = -((z1 - z0) / L) * off * 0.85;
      const double sz = ((x1 - x0) / L) * off * 0.85;
      const V3 top = {x0 + sx, jsMax(0.5, ground(x0, z0) + 0.5), z0 + sz};
      const V3 bot = {x1 + sx, ground(x1, z1) + 0.08, z1 + sz};
      escalator(out, top, bot);
    }
    // canopee.ts:380 the landing at its head
    box(out, x0, 0.25, z0, 2.2, 0.25, 2.2, hex("#a7a59b"), FIXED);
  };
  down(-58.3, 8, -46, 8);
  down(-58.6, -14, -46, -14);
  down(31, -7, 19, -7);
  // canopee.ts:386 the wayfinding poles: slender, white, a dark board near the head
  for (const auto& xz : std::array<std::array<double, 2>, 8>{{{-60, 22}, {-60, -24}, {-36, 30}, {-30, -52}, {2, 14}, {10, -30}, {28, 4}, {30, -20}}}) {
    const double x = xz[0], z = xz[1];
    const double y = jsMax(ground(x, z), 0) - 0.1;
    strut(out, {x, y, z}, {x, y + 4.6, z}, 0.13, 0.13, WHITE, FIXED, false);
    box(out, x, y + 3.9, z, 0.42, 0.62, 0.05, hex("#23272b"), FIXED);
    box(out, x, y + 4.6, z, 0.46, 0.05, 0.08, WHITE, FIXED);
  }
  // canopee.ts:393 the pale box with the mall's name, at the narrow end
  const Rgb pale = hex("#d9d8cf");
  block(out, 44, 52, -4, 3.5, -1, 5.4, pale);
  palaces::rectOn(out, Face::mx, 44, -4, 3.5, 5.1, 5.25, shade(pale, 0.8), 0.03);
  palaces::lettersOn(out, Face::mx, 44, -0.25, 2.9, "FORUM", palaces::LetterOpts{0.85, hex("#26282a"), 0.66, 0.13});
  palaces::lettersOn(out, Face::mx, 44, -0.25, 1.7, "DES HALLES", palaces::LetterOpts{0.62, hex("#26282a"), 0.66, 0.1});
}

// canopee.ts:136
inline void draw(MeshBuilder& out, const Ground& ground) {
  well(out, ground);
  for (const Ring* w : {&NORTH, &SOUTH}) wing(out, setBack(*w));
  roofField(out);
  // canopee.ts:140 the slender steel legs
  const Rgb steel = shade(RIB, 0.92);
  const std::array<std::array<double, 3>, 10> legs = {{{-58, 41, -1}, {-58, -56, -1}, {33, 7, -1}, {33, -22, -1}, {-22, 40, -1}, {-22, -56, -1},
    {-30, 55, WING_H}, {20, 40, WING_H}, {-30, -66, WING_H}, {20, -48, WING_H}}};
  for (const auto& l : legs) {
    const double x = l[0], z = l[1], y = l[2];
    strut(out, {x, y, z}, {x, roofOver(x, z), z}, 0.5, 0.5, steel, FIXED, false);
  }
}

// canopee.ts:121 What the streets round it stand at, over the loader's seat: the median of the ground just outside the walls.
inline double streetGrade(const Ground& seat) {
  const std::array<std::array<double, 2>, 9> pp = {{{-68, 40}, {-68, -30}, {-30, -78}, {20, -78}, {58, -40}, {68, 0}, {60, 50}, {20, 78}, {-30, 78}}};
  std::vector<double> at;
  for (const auto& p : pp) at.push_back(seat(p[0], p[1]));
  std::sort(at.begin(), at.end());
  return at[at.size() >> 1];
}

}  // namespace canopee_ts

// canopee.ts:106 export function canopee(out, fit)
inline void canopee(MeshBuilder& out, const Fit& fit) {
  using namespace canopee_ts;
  const double sx = fit.hx > 0 ? fit.hx / HX : 1;
  const double sz = fit.hz > 0 ? fit.hz / HZ : 1;
  // canopee.ts:109 the ground under a point of the design, over the loader's seat; flat where the loader did not say
  const canopee_ts::Ground seat = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x * sx, z * sz) : 0; };
  const double grade = streetGrade(seat);
  palaces::fitted(out, fit, HX, HZ, [&](MeshBuilder& q) {
    draw(q, [&](double x, double z) -> double { return seat(x, z) - grade; });
    for (size_t i = 1; i < q.positions.size(); i += 3) q.positions[i] += grade;
  });
  { std::vector<P2> g; for (const P2& p : OUTLINE) g.push_back({p.x * sx, p.z * sz}); out.grounds.push_back(g); }  // canopee.ts:138 the paving under the rest of the roof (MeshBuilder::grounds, draped by the city's ground pass)
}

}  // namespace geo
