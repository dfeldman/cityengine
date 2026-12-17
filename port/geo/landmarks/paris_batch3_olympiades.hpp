// landmarks/paris/batch3/olympiades.ts — olympiadesDalle, olympiadesTower, olympiadesPale, olympiadesRust. Line-by-line; `// olympiades.ts:N`.
// File-local names in geo::olympiades_ts. Plan data: paris_olympiades_plan.hpp (olympiades-plan.ts).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "paris_olympiades_plan.hpp"

namespace geo {
namespace olympiades_ts {
using namespace olympiades_plan_ts;
using R = std::vector<std::array<double, 2>>;
// olympiades.ts:18
// Math.sin for |x| >= 2^20*pi/2 (hash() of an OSM id): V8's fdlibm reduces with __kernel_rem_pio2, and std::sin differs by an ulp, which the
// hash's 43758 gain and the tree positions' second hash amplify to 1e-4. Here the reduction is Cody-Waite with 16-bit pieces of pi/2 (exact
// products, n < 2^40), then fdlibm's own kernels, so the result matches V8 bit for bit bar a tie in n. Positive x only (hash args are).
inline double jsSinHuge(double x) {
  static const double P[8] = {1.570770263671875, 2.6063062250614166e-05, 6.076561476220377e-11, 5.390219520728934e-15, 8.333679235349243e-20, 6.368190097923349e-25, 1.2706515401089227e-29, 4.3358109130080075e-35};
  const double fn = std::floor(x * 6.36619772367581382433e-01 + 0.5);
  double t = x;
  for (int k = 0; k < 3; k++) t = t - fn * P[k];
  double lo = 0;
  for (int k = 7; k >= 3; k--) lo = lo - fn * P[k];
  const double y0 = t + lo;
  const double y1 = (t - y0) + lo;
  const int n = (int)std::fmod(fn, 4.0);
  switch (n & 3) {
    case 0: return fdlibm::kSin(y0, y1, 1);
    case 1: return fdlibm::kCos(y0, y1);
    case 2: return -fdlibm::kSin(y0, y1, 1);
    default: return -fdlibm::kCos(y0, y1);
  }
}
inline double sinJs(double x) { return x >= 1.6e6 ? jsSinHuge(x) : jsSin(x); }
inline double hash(double a, double b) { const double v = sinJs(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }
// olympiades.ts:19
inline Ring ringOf(const R& r) { Ring o; for (const auto& p : r) o.push_back({p[0], p[1]}); return o; }
// olympiades.ts:20
inline Ring ccw(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  if (a >= 0) return r;
  return Ring(r.rbegin(), r.rend());
}
// olympiades.ts:21
inline bool inside(const Ring& r, double x, double z) {
  bool o = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
  return o;
}
// olympiades.ts:26
inline double area(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  return std::fabs(a / 2);
}
// olympiades.ts:42
inline P2 norm(double x, double z) { const double l = jsOr1(jsHypot({x, z})); return {x / l, z / l}; }
// olympiades.ts:28 — a mitred offset of an anticlockwise ring, outward by d
inline Ring offset(const Ring& r, double d) {
  const size_t n = r.size();
  Ring out;
  for (size_t i = 0; i < n; i++) {
    const P2 p = r[i];
    const P2 a = r[(i + n - 1) % n], b = r[(i + 1) % n];
    const P2 e1 = norm(p.x - a.x, p.z - a.z), e2 = norm(b.x - p.x, b.z - p.z);
    const P2 n1 = {e1.z, -e1.x}, n2 = {e2.z, -e2.x};
    const P2 m = norm(n1.x + n2.x, n1.z + n2.z);
    const double k = jsMin(3, 1 / jsMax(0.3, m.x * n1.x + m.z * n1.z));
    out.push_back({p.x + m.x * d * k, p.z + m.z * d * k});
  }
  return out;
}

// olympiades.ts:43 — tunables
inline const R DALLE = {{-112, 107}, {-64, 141}, {0, 149}, {88, 155}, {88, 5}, {157, 5}, {157, -80}, {101, -155}, {59, -160}, {-64, -85}, {-112, -32}, {-117, 64}};
inline constexpr double DECK_H = 5.5;
inline const Rgb DECK_WALL = hex("#8e897e");
inline constexpr double AXIS = 160;
inline const Rgb PALE = hex("#8e8576");
struct BandDef { double w; Rgb c; bool pale; };
inline const std::vector<BandDef> BANDS = {{2.6, PALE, true}, {1.8, hex("#4e4843"), false}, {1.1, PALE, true}, {1.2, hex("#9a8064"), false}, {2.2, hex("#575049"), false}, {0.9, PALE, true}, {1.4, hex("#857c70"), false}};
inline constexpr double SHOP_H = 3.4, EAVE = 4.3, RISE = 0.9, OVERHANG = 2.6, WAVE = 7, AMP = 0.75, RIM = 0.45;
inline const Rgb CANOPY = hex("#a29c90"), SOFFIT = hex("#857f74"), SHOPGLASS = hex("#4a5560"), SIGN = hex("#6e2420");
inline constexpr double BED_H = 0.75, TREE_AREA = 90;
inline const Rgb PARAPET = hex("#a3342c"), LAWN = hex("#6f8f4a"), LEAF = hex("#4f6e3a"), TRUNK = hex("#5a4a3a");
inline const Rgb PLANTER = hex("#e8e6df"), SHRUB = hex("#5d7a44"), LAMP = hex("#2b2d2f");
inline constexpr double SPACING = 9, ROW = 21;
inline const Rgb RUBBER = hex("#4f7d8a");

// olympiades.ts:205 — a rounded mass: rows of prisms
inline void blob(MeshBuilder& out, double x, double y, double z, double r, double h, const Rgb& c) {
  const int rows = 4;
  for (int i = 0; i < rows; i++) {
    const double a0 = -M_PI / 2 + ((double)i / rows) * M_PI, a1 = -M_PI / 2 + ((double)(i + 1) / rows) * M_PI;
    prism(out, x, z, y + jsSin(a0) * h, y + jsSin(a1) * h, jsCos(a0) * r, 7, c, surfaceTag("foliage"), jsCos(a1) * r + 0.01);
  }
}

// olympiades.ts:93 — the bands across the walk
inline void stripes(MeshBuilder& out, const Ring& D, double y) {
  const double a = (AXIS * M_PI) / 180;
  const P2 ax = {jsSin(a), jsCos(a)};
  const P2 nx = {ax.z, -ax.x};
  auto u = [&](const P2& p) { return p.x * ax.x + p.z * ax.z; };
  auto v = [&](const P2& p) { return p.x * nx.x + p.z * nx.z; };
  double u0 = u(D[0]), u1 = u(D[0]);
  for (const P2& p : D) { u0 = jsMin(u0, u(p)); u1 = jsMax(u1, u(p)); }
  auto at = [&](double uu, double vv) -> V3 { return {ax.x * uu + nx.x * vv, y, ax.z * uu + nx.z * vv}; };
  int k = 0;
  for (double s = u0; s < u1; k++) {
    const BandDef& bd = BANDS[k % BANDS.size()];
    const double w = bd.w;
    const double s1 = s + w, mid = s + w / 2;
    if (!bd.pale) {
      std::vector<double> xs;
      for (size_t i = 0; i < D.size(); i++) {
        const P2 p = D[i], q = D[(i + 1) % D.size()];
        const double up = u(p), uq = u(q);
        if ((up > mid) != (uq > mid)) xs.push_back(v(p) + ((v(q) - v(p)) * (mid - up)) / (uq - up));
      }
      std::sort(xs.begin(), xs.end());
      for (size_t j = 0; j + 1 < xs.size(); j += 2) out.quad({{at(s, xs[j]), at(s1, xs[j]), at(s1, xs[j + 1]), at(s, xs[j + 1])}}, V3{0, 1, 0}, UVQ, bd.c, surfaceTag("granite"));
    }
    s = s1;
  }
}

// olympiades.ts:119 — one of the Galerie du Mercure's shops
inline void shop(MeshBuilder& out, const Ring& r, double y) {
  TowerFace cur;
  cur.kind = FaceKind::curtain; cur.wall = SIGN; cur.glass = SHOPGLASS; cur.pitch = 3; cur.floor = SHOP_H;
  faceBand(out, r, y, y + SHOP_H, cur);
  TowerFace bl;
  bl.kind = FaceKind::blank; bl.wall = SIGN;
  faceBand(out, r, y + SHOP_H, y + EAVE, bl);
  const double top = y + EAVE + RISE;
  capPolygon(out, r, top, CANOPY, surfaceTag("concrete"));
  capPolygon(out, r, y + EAVE - 0.05, SOFFIT, surfaceTag("concrete"));
  const Ring o = offset(r, OVERHANG);
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()], A = o[i], B = o[(i + 1) % r.size()];
    const double L = jsHypot({B.x - A.x, B.z - A.z}), n = jsMax(1, jsRound(L / WAVE)), m = n * 4;
    for (int j = 0; j < m; j++) {
      const double t0 = j / m, t1 = (j + 1) / m;
      auto h = [&](double t) -> double { return y + EAVE + AMP * jsCos(2 * M_PI * n * t); };
      auto lerp = [&](const P2& p, const P2& q, double t) -> P2 { return {p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t}; };
      const P2 i0 = lerp(a, b, t0), i1 = lerp(a, b, t1), e0 = lerp(A, B, t0), e1 = lerp(A, B, t1);
      const std::array<V3, 4> P4 = {{V3{i0.x, top, i0.z}, V3{i1.x, top, i1.z}, V3{e1.x, h(t1), e1.z}, V3{e0.x, h(t0), e0.z}}};
      const double ux = P4[1][0] - P4[0][0], uy = P4[1][1] - P4[0][1], uz = P4[1][2] - P4[0][2], vx = P4[3][0] - P4[0][0], vy = P4[3][1] - P4[0][1], vz = P4[3][2] - P4[0][2];
      V3 nn = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
      const double l = jsOr1(jsHypot({nn[0], nn[1], nn[2]}));
      nn = {nn[0] / l, nn[1] / l, nn[2] / l};
      if (nn[1] < 0) nn = {-nn[0], -nn[1], -nn[2]};
      out.quad(P4, nn, UVQ, CANOPY, surfaceTag("concrete"));
      // olympiades.ts:140 — its underside, a rim's thickness down
      std::array<V3, 4> D4;
      for (int q = 0; q < 4; q++) D4[q] = {P4[q][0], P4[q][1] - RIM, P4[q][2]};
      out.quad(D4, V3{-nn[0], -nn[1], -nn[2]}, UVQ, SOFFIT, surfaceTag("concrete"));
      const P2 en = norm(B.z - A.z, -(B.x - A.x));
      out.quad({{P4[3], P4[2], D4[2], D4[3]}}, V3{en.x, 0, en.z}, UVQ, shade(CANOPY, 0.93), surfaceTag("concrete"));
    }
  }
}

// olympiades.ts:149 — a bed behind its red parapet
inline void bed(MeshBuilder& out, const Ring& r, double y, double id, double trees = 1) {
  TowerFace bl;
  bl.kind = FaceKind::blank; bl.wall = PARAPET; bl.material = "concrete";
  faceBand(out, r, y, y + BED_H, bl);
  capPolygon(out, r, y + BED_H, LAWN, surfaceTag("clipped"));
  const double A = area(r), n = std::floor((A / TREE_AREA) * trees);
  double x0 = r[0].x, x1 = r[0].x, z0 = r[0].z, z1 = r[0].z;
  for (const P2& p : r) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  for (int k = 0, tries = 0; k < n && tries < n * 8; tries++) {
    const double x = x0 + hash(id, tries) * (x1 - x0), z = z0 + hash(tries, id) * (z1 - z0);
    if (!inside(r, x, z)) continue;
    k++;
    const double h = 5 + hash(x, z) * 4;
    prism(out, x, z, y + BED_H, y + BED_H + h * 0.45, 0.22, 5, TRUNK);
    blob(out, x, y + BED_H + h * 0.68, z, 1.8 + hash(z, x) * 1.2, h * 0.32, LEAF);
  }
  // olympiades.ts:165 — shrubs in every bed
  const double m = jsMax(1, std::floor(A / 25));
  for (int k = 0, tries = 0; k < m && tries < m * 8; tries++) {
    const double x = x0 + hash(id + 7, tries) * (x1 - x0), z = z0 + hash(tries, id + 7) * (z1 - z0);
    if (!inside(r, x, z)) continue;
    k++;
    blob(out, x, y + BED_H + 0.4, z, 0.9, 0.55, SHRUB);
  }
}

// olympiades.ts:174
inline void playground(MeshBuilder& out, const Ring& r, double y, double id) {
  capPolygon(out, r, y + 0.05, RUBBER, surfaceTag("concrete"));
  double cx = 0, cz = 0;
  for (const P2& p : r) { cx += p.x / r.size(); cz += p.z / r.size(); }
  block(out, cx - 1.5, cx + 1.5, cz - 1, cz + 1, y, y + 2.4, hex("#c9473a"));
  prism(out, cx + 3, cz + hash(id, 1) * 2, y, y + 3, 0.7, 6, hex("#e0b53a"));
}

// olympiades.ts:196 — a dark pole with its saucer and the wire ring hung round it
inline void lamp(MeshBuilder& out, double x, double z, double y) {
  prism(out, x, z, y, y + 0.5, 0.35, 6, shade(PLANTER, 0.8));
  prism(out, x, z, y, y + 5.2, 0.09, 6, LAMP);
  prism(out, x, z, y + 5.2, y + 5.5, 0.75, 10, LAMP, 0, 0.3);
  for (double h : {4.0, 4.9}) prism(out, x, z, h + y, h + y + 0.06, 1.25, 14, hex("#9a9c9e"), 0, 1.25, false);
}

// olympiades.ts:185 — the white planters and the ring-headed lamps
inline void furniture(MeshBuilder& out, const Ring& D, double y) {
  const double a = (AXIS * M_PI) / 180;
  const P2 ax = {jsSin(a), jsCos(a)};
  const P2 nx = {ax.z, -ax.x};
  std::vector<Ring> shops;
  for (const auto& p : PAGODES) shops.push_back(ringOf(p.r));
  double cx = 0, cz = 0;
  for (const Ring& s : shops) for (const P2& p : s) { cx += p.x; cz += p.z; }
  double nPts = 0;
  for (const Ring& s : shops) nPts += s.size();
  cx /= nPts;
  cz /= nPts;
  auto clear = [&](double x, double z, double d) -> bool {
    if (!inside(D, x, z)) return false;
    for (const Ring& s : shops) {
      bool every = true;
      for (const P2& p : s) if (!(jsHypot({p.x - x, p.z - z}) > d)) { every = false; break; }
      if (!(every && !inside(s, x, z))) return false;
    }
    return true;
  };
  for (int side : {-1, 1}) for (int k = -6; k <= 6; k++) {
    const double x = cx + ax.x * k * SPACING + nx.x * side * ROW, z = cz + ax.z * k * SPACING + nx.z * side * ROW;
    if (!clear(x, z, OVERHANG + 0.5)) continue;
    if ((k & 1) == 0) {
      prism(out, x, z, y, y + 0.85, 1.5, 14, PLANTER, surfaceTag("concrete"));
      blob(out, x, y + 1.3, z, 1.3, 0.7, SHRUB);
    } else lamp(out, x, z, y);
    // olympiades.ts:220 — a long rectangular planter between
    const double px = x + nx.x * side * 3.5, pz = z + nx.z * side * 3.5;
    if (clear(px, pz, OVERHANG + 0.5) && hash(k, side) > 0.4) {
      MeshBuilder q;
      block(q, -2.4, 2.4, -0.9, 0.9, y, y + 0.8, PLANTER);
      blob(q, -1, y + 1.15, 0, 1.2, 0.6, SHRUB);
      blob(q, 1.1, y + 1.2, 0, 1.1, 0.7, SHRUB);
      placed(out, q, a + M_PI / 2, px, pz);
    }
  }
}

// olympiades.ts:211 — the Olympiades towers
inline const std::string OLY_WIN = "#3a3e42";
inline constexpr double OLY_PITCH = 1.9, OLY_SOLID = 0.5, OLY_FLOOR = 2.9, OLY_DEPTH = 0.25;
inline TowerFace olyFace(const std::string& wall) {
  TowerFace f;
  f.kind = FaceKind::punched; f.wall = hex(wall); f.glass = hex(OLY_WIN); f.pitch = OLY_PITCH; f.solid = OLY_SOLID; f.floor = OLY_FLOOR; f.depth = OLY_DEPTH; f.material = "concrete";
  return f;
}
inline TowerSpec OLY(const std::string& wall) {
  TowerSpec s;
  s.height = 104; s.roof = hex("#8a857a");
  Tier t; t.to = 1; t.face = olyFace(wall);
  s.tiers = {t};
  Crown c; c.kind = "parapet"; c.height = 1.2; c.colour = hex("#b2ab9d");
  s.crown = c;
  s.penthouse = 2;
  return s;
}
}  // namespace olympiades_ts

// olympiades.ts:60
inline void olympiadesDalle(MeshBuilder& out, const Fit& fit) {
  using namespace olympiades_ts;
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); };
  const double deck = g(0, 0) + DECK_H;
  const Ring D = ccw(ringOf(DALLE));
  TowerFace wallF;
  wallF.kind = FaceKind::blank; wallF.wall = DECK_WALL; wallF.material = "concrete";
  faceBand(out, D, -1, deck, wallF);
  capPolygon(out, D, deck, PALE, surfaceTag("concrete"));
  stripes(out, D, deck + 0.02);
  TowerFace par;
  par.kind = FaceKind::blank; par.wall = shade(DECK_WALL, 1.12); par.material = "concrete";
  faceBand(out, D, deck, deck + 1.05, par);
  const double y = deck + 0.03;
  for (const auto& p : PAGODES) shop(out, ccw(ringOf(p.r)), y);
  for (const auto& b : GRASS) bed(out, ccw(ringOf(b.r)), y, (double)b.id);
  for (const auto& w : WOOD) bed(out, ccw(ringOf(w.r)), y, (double)w.id, 0.5);
  for (const auto& p : PLAY) playground(out, ccw(ringOf(p.r)), y, (double)p.id);
  furniture(out, D, y);
}

// olympiades.ts:224
inline void olympiadesTower(MeshBuilder& out, const Fit& fit) { tower(out, fit, olympiades_ts::OLY("#a59e90")); }
inline void olympiadesPale(MeshBuilder& out, const Fit& fit) { tower(out, fit, olympiades_ts::OLY("#b8b2a5")); }
inline void olympiadesRust(MeshBuilder& out, const Fit& fit) { tower(out, fit, olympiades_ts::OLY("#9c9080")); }

}  // namespace geo
