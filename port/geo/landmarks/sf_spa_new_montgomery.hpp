// landmarks/sf/showpieces/new-montgomery-140.ts — oneFortyNewMontgomery (pacificTelephone) (lmSPa). Line by line; `// new-montgomery-140.ts:N` tags.
#pragma once
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "sf_spa_common.hpp"
#include "parts.hpp"

namespace geo {
namespace spa {
namespace nm140_ts {
using common_ts::Fr;
using common_ts::frameOf;
using common_ts::P;
using common_ts::pt;
using common_ts::UV;

constexpr double FIXED_ = 0;
inline double Tterra() { return surfaceTag("terracotta"); }
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tmetal() { return surfaceTag("metal"); }

// new-montgomery-140.ts:33
inline const Rgb PIER{0.87, 0.87, 0.85};
inline const Rgb TRIM{0.92, 0.92, 0.9};
inline const Rgb SPANDREL{0.62, 0.63, 0.64};
inline const Rgb GLASS{0.15, 0.17, 0.2};
inline const Rgb BASE{0.66, 0.65, 0.62};
inline const Rgb RELIEF{0.76, 0.76, 0.73};
inline const Rgb DOOR{0.2, 0.18, 0.16};
inline const Rgb GILT{0.78, 0.66, 0.36};
inline const Rgb ROOF{0.5, 0.5, 0.5};
inline const Rgb EAGLE{0.9, 0.9, 0.87};

// new-montgomery-140.ts:45
struct Ys { double plinth, ground, fh, body, a, b, roof, fin; };
inline const Ys Y{0.9, 8.6, 4.55, 104, 113.2, 122.3, 132.6, 2.3};

// new-montgomery-140.ts:68
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED_, bool bottom = false, bool back = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
  if (back) out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, V3{-f.nx, 0, -f.nz}, UV, c, tag);
}
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 8) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) (panel)(out, f, u - r, u + r, o, y0, spring, c);
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({P(f, u, o, spring), P(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), P(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), P(f, u, o, spring)},
      V3{f.nx, 0, f.nz}, UV, c, FIXED_);
  }
}

// new-montgomery-140.ts:93
inline void box8(MeshBuilder& out, const std::vector<V3>& p, const Rgb& c, double tag = FIXED_, bool bottom = false) {
  V3 mid{0, 0, 0};
  for (const V3& q : p) { mid[0] += q[0] / 8; mid[1] += q[1] / 8; mid[2] += q[2] / 8; }
  std::vector<std::array<int, 4>> faces{{0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}, {4, 5, 6, 7}};
  if (bottom) faces.push_back({3, 2, 1, 0});
  for (const auto& fc : faces) {
    std::array<V3, 4> q{p[fc[0]], p[fc[1]], p[fc[2]], p[fc[3]]};
    const double e1[3] = {q[1][0] - q[0][0], q[1][1] - q[0][1], q[1][2] - q[0][2]};
    const double e2[3] = {q[2][0] - q[0][0], q[2][1] - q[0][1], q[2][2] - q[0][2]};
    V3 n{-(e1[1] * e2[2] - e1[2] * e2[1]), -(e1[2] * e2[0] - e1[0] * e2[2]), -(e1[0] * e2[1] - e1[1] * e2[0])};
    const double cx = (q[0][0] + q[2][0]) / 2 - mid[0];
    const double cy = (q[0][1] + q[2][1]) / 2 - mid[1];
    const double cz = (q[0][2] + q[2][2]) / 2 - mid[2];
    if (n[0] * cx + n[1] * cy + n[2] * cz < 0) { q = {q[3], q[2], q[1], q[0]}; n = {-n[0], -n[1], -n[2]}; }
    const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
    out.quad(q, V3{n[0] / l, n[1] / l, n[2] / l}, UV, c, tag);
  }
}

// new-montgomery-140.ts:118
struct WallOpts { std::vector<double> piers; bool ground; double proud; std::optional<std::array<double, 2>> door; double foot; };

inline std::vector<double> pierGrid(double L, double bay) {
  const double n = jsMax(1, jsRound((L - 1.2) / bay));
  const double s = (L - 1.2) / n;
  std::vector<double> r;
  for (int k = 0; k < n + 1; k++) r.push_back(0.6 + k * s);
  return r;
}

// new-montgomery-140.ts:139
inline void wall(MeshBuilder& out, const Fr& f, double y0, double y1, const WallOpts& w, bool fins = true) {
  const double L = f.L;
  if (L < 1.5) { (panel)(out, f, 0, L, 0, w.ground ? w.foot : y0, y1 + 1, PIER, Tterra()); return; }
  const double yb = w.ground ? w.foot : y0;
  (panel)(out, f, 0, L, 0, yb, y1, SPANDREL);
  (slab)(out, f, 0, L, -0.3, 0.25, y1 - 0.9, y1 + 1.1, PIER, Tterra(), false, true);
  const auto& piers = w.piers;
  std::vector<std::array<double, 2>> bays;
  if (piers.size() >= 2) for (size_t k = 0; k + 1 < piers.size(); k++) bays.push_back({piers[k], piers[k + 1]});
  else bays.push_back({0.4, L - 0.4});
  const double pw = 1.0;
  for (const auto& ab : bays) {
    const double a = ab[0], b = ab[1];
    const double u0 = a + (!piers.empty() ? pw / 2 + 0.12 : 0.6);
    const double u1 = b - (!piers.empty() ? pw / 2 + 0.12 : 0.6);
    if (u1 - u0 < 0.5) continue;
    const bool inDoor = w.door && b > (*w.door)[0] && a < (*w.door)[1];
    if (w.ground && !inDoor) (panel)(out, f, u0, u1, 0.03, Y.plinth + 0.3, Y.ground - 1.4, GLASS);
    for (double fl = Y.ground; fl + Y.fh <= y1 - 0.8; fl += Y.fh) {
      if (fl < y0 - 0.1) continue;
      (panel)(out, f, u0, u1, 0.03, fl + 0.95, fl + Y.fh - 0.35, GLASS);
    }
  }
  if (w.ground) (slab)(out, f, 0, L, -0.2, 0.12, w.foot, Y.plinth, BASE, Tgranite());
  const double top = fins ? y1 + Y.fin : y1 + 1.1;
  for (size_t k = 0; k < piers.size(); k++) {
    const double u = piers[k];
    const double foot = w.door && u > (*w.door)[0] - 0.6 && u < (*w.door)[1] + 0.6 ? 14.5 : yb;
    const bool end = k == 0 || k == piers.size() - 1;
    const double h = (end ? 1.5 : pw) / 2;
    const double pr = end ? w.proud + 0.1 : w.proud;
    (slab)(out, f, u - h, u + h, 0, pr, foot, top, PIER, Tterra());
    if (fins) (box8)(out, {P(f, u - h, 0, top), P(f, u + h, 0, top), P(f, u + h, pr, top), P(f, u - h, pr, top),
      P(f, u - 0.08, 0, top + 0.9), P(f, u + 0.08, 0, top + 0.9), P(f, u + 0.08, pr * 0.5, top + 0.9), P(f, u - 0.08, pr * 0.5, top + 0.9)}, TRIM, Tterra());
  }
}

// new-montgomery-140.ts:189
inline void entrance(MeshBuilder& out, const Fr& f, double m, double foot) {
  const double w = 6.2;
  const double h = 12.2;
  (panel)(out, f, m - w / 2 - 1.6, m + w / 2 + 1.6, 0.62, Y.plinth, h + 1.6, TRIM, Tterra());
  (slab)(out, f, m - w / 2 - 1.9, m + w / 2 + 1.9, 0, 0.75, h + 1.6, h + 2.3, TRIM, Tterra());
  (arch)(out, f, m, 0.66, Y.plinth, w + 1.2, h + 0.6, RELIEF, 10);
  (arch)(out, f, m, 0.7, Y.plinth, w, h, DOOR, 10);
  const double r = w / 2 + 0.6;
  const double spring = Y.plinth + h - w / 2;
  for (int i = 0; i <= 8; i++) {
    const double a = M_PI - ((double)i / 8) * M_PI;
    const P2 c = pt(f, m + jsCos(a) * (r + 0.35), 0.75);
    const double y = spring + jsSin(a) * (r + 0.35);
    geo::prism(out, c.x, c.z, y - 0.35, y + 0.3, 0.32, 5, GILT, FIXED_, 0.1);
  }
  (panel)(out, f, m - w / 2 + 0.3, m + w / 2 - 0.3, 0.74, Y.plinth + 4.6, spring, GILT);
  for (double k : {-1.0, 0.0, 1.0}) (panel)(out, f, m + k * 1.3 - 0.06, m + k * 1.3 + 0.06, 0.75, Y.plinth + 4.6, spring, DOOR);
  (panel)(out, f, m - w / 2 + 0.3, m + w / 2 - 0.3, 0.76, Y.plinth + 4.35, Y.plinth + 4.6, TRIM);
  if (foot < Y.plinth - 0.2) {
    StairOpts so;
    so.anchor = "top"; so.riser = 0.15; so.run = 1.6; so.colour = BASE; so.material = "granite";
    geo::stair(out, pt(f, m - w / 2, 0.8), pt(f, m + w / 2, 0.8), foot, Y.plinth, so);
  } else (slab)(out, f, m - w / 2, m + w / 2, 0.6, 1.4, foot, Y.plinth, BASE, Tgranite());
}

// new-montgomery-140.ts:225
inline void eagle(MeshBuilder& out, double x, double z, double y, double fx, double fz) {
  const double rx = fz;
  const double rz = -fx;
  const double k = 1.25;
  auto E = [&](double a, double b, double h) -> V3 { return {x + (rx * a + fx * b) * k, y + h * k, z + (rz * a + fz * b) * k}; };
  auto blk = [&](double a0, double a1, double b0, double b1, double h0, double h1, double s = 1, double db = 0) -> std::vector<V3> {
    const double am = (a0 + a1) / 2;
    const double bm = (b0 + b1) / 2;
    auto A = [&](double a) { return am + (a - am) * s; };
    auto B = [&](double b) { return bm + db + (b - bm) * s; };
    return {E(a0, b0, h0), E(a1, b0, h0), E(a1, b1, h0), E(a0, b1, h0), E(A(a0), B(b0), h1), E(A(a1), B(b0), h1), E(A(a1), B(b1), h1), E(A(a0), B(b1), h1)};
  };
  (box8)(out, blk(-0.8, 0.8, -0.8, 0.8, 0, 0.55), PIER, Tterra());
  (box8)(out, blk(-0.6, 0.6, -0.55, 0.55, 0.55, 2.9, 0.75, 0.15), EAGLE, Tterra());
  (box8)(out, blk(-0.3, 0.3, 0.0, 0.7, 2.85, 3.45, 0.85), EAGLE, Tterra());
  (box8)(out, blk(-0.12, 0.12, 0.65, 1.05, 2.95, 3.25, 0.6), GILT);
  for (double s : {-1.0, 1.0}) {
    (box8)(out, {E(s * 0.45, -0.45, 1.1), E(s * 0.45, 0.25, 1.1), E(s * 1.55, 0.05, 2.2), E(s * 1.55, -0.45, 2.2),
      E(s * 0.45, -0.4, 3.1), E(s * 0.45, 0.15, 3.1), E(s * 1.25, -0.1, 4.05), E(s * 1.25, -0.4, 4.05)}, EAGLE, Tterra(), true);
  }
}

// new-montgomery-140.ts:258
inline double depthBehind(const Ring& ring, const Fr& F) {
  double D = INFINITY;
  for (double u = 3; u <= F.L - 3; u += 1) {
    const P2 p = pt(F, u, -0.05);
    double best = INFINITY;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2& a = ring[i];
      const P2& b = ring[(i + 1) % ring.size()];
      const double dx = -F.nx;
      const double dz = -F.nz;
      const double ex = b.x - a.x;
      const double ez = b.z - a.z;
      const double den = dx * ez - dz * ex;
      if (std::fabs(den) < 1e-9) continue;
      const double t = ((a.x - p.x) * ez - (a.z - p.z) * ex) / den;
      const double s = ((a.x - p.x) * dz - (a.z - p.z) * dx) / den;
      if (t > 0.2 && s >= 0 && s <= 1) best = jsMin(best, t);
    }
    if (best < D) D = best;
  }
  return std::isfinite(D) ? D : 14;
}

// new-montgomery-140.ts:282
inline void pacificTelephone(MeshBuilder& out, const Fit& fit) {
  const Ring raw = common_ts::rawRing(fit);
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  const Ring ring = geo::lmt9::simplifyRing(area >= 0 ? raw : Ring(raw.rbegin(), raw.rend()), 0.9);
  const int n = (int)ring.size();
  int fi = 0;
  for (int i = 0; i < n; i++) if (frameOf(ring[i], ring[(i + 1) % n]).L > frameOf(ring[fi], ring[(fi + 1) % n]).L) fi = i;
  const Fr F = frameOf(ring[fi], ring[(fi + 1) % n]);
  const double m = F.L / 2;
  const P2 at = pt(F, m, 2);
  const double g0 = fit.grade ? *fit.grade : 0;
  const double drop = fit.groundAt ? jsMax(0, jsMin(6, fit.groundAt(at.x, at.z))) : g0 > 0 ? jsMin(6, g0) : 0;
  const size_t v0 = out.positions.size();

  const double bay = (F.L - 1.2) / jsMax(1, jsRound((F.L - 1.2) / 2.75));
  const std::array<double, 2> door{m - 5, m + 5};

  for (int i = 0; i < n; i++) {
    const Fr f = frameOf(ring[i], ring[(i + 1) % n]);
    const bool along = std::fabs(f.tx * F.tx + f.tz * F.tz) > 0.95;
    const bool street = i == fi || (std::fabs(f.tx * F.nx + f.tz * F.nz) > 0.95 && f.L > 20);
    const std::vector<double> piers = f.L < 4 ? std::vector<double>{} : along && i == fi ? (pierGrid)(f.L, bay) : (pierGrid)(f.L, street ? 2.75 : 3.2);
    WallOpts wo{piers, true, street ? 0.55 : 0.35, std::nullopt, -drop};
    if (i == fi) wo.door = door;
    (wall)(out, f, 0, Y.body, wo, true);
  }
  geo::capPolygon(out, ring, Y.body + 0.1, ROOF, Tmetal());
  (entrance)(out, F, m, 0);

  // new-montgomery-140.ts:313
  const double D = jsMax(8, jsMin(22, (depthBehind)(ring, F)));
  auto snap = [&](double u) { return 0.6 + jsRound((u - 0.6) / bay) * bay; };
  struct Stage { double u0, u1, d0, d1, y0, y1; };
  std::vector<Stage> stages;
  { const double a = snap(2.6); const double b = snap(F.L - 2.6); stages.push_back({a, b, 1.8, D - 0.4, Y.body, Y.a}); }
  { const double a = snap(8.3); const double b = snap(F.L - 8.3); stages.push_back({a, b, 3.4, D - 0.4, Y.a, Y.b}); }
  { const double a = snap(F.L / 2 - 9.5); const double b = snap(F.L / 2 + 9.5); stages.push_back({a, b, 4.8, D - 0.4, Y.b, Y.roof}); }
  for (const Stage& s : stages) {
    const Ring c{pt(F, s.u0, -s.d0), pt(F, s.u1, -s.d0), pt(F, s.u1, -s.d1), pt(F, s.u0, -s.d1)};
    for (int k = 0; k < 4; k++) {
      const Fr f = frameOf(c[k], c[(k + 1) % 4]);
      const std::vector<double> piers = k % 2 == 0 ? (pierGrid)(f.L, bay) : (pierGrid)(f.L, 2.9);
      (wall)(out, f, s.y0, s.y1, WallOpts{piers, false, k == 2 ? 0.3 : 0.5, std::nullopt, 0}, true);
    }
    geo::capPolygon(out, c, s.y1 + 0.1, ROOF, Tmetal());
  }
  const Stage top = stages[2];
  const P2 cm = pt(F, (top.u0 + top.u1) / 2, -(top.d0 + top.d1) / 2);
  const double dm = (top.d1 - top.d0) / 2;
  (slab)(out, F, F.L / 2 - 3, F.L / 2 + 3, -(top.d0 + top.d1) / 2 - jsMin(2.5, dm - 0.8), -(top.d0 + top.d1) / 2 + jsMin(2.5, dm - 0.8), Y.roof, Y.roof + 3.6, PIER, Tterra());
  geo::prism(out, cm.x, cm.z, Y.roof + 3.6, Y.roof + 15, 0.12, 6, Rgb{0.85, 0.85, 0.83}, Tmetal(), 0.06);
  geo::prism(out, cm.x, cm.z, Y.roof + 15, Y.roof + 15.3, 0.2, 6, GILT, FIXED_, 0.05);

  // new-montgomery-140.ts:338
  const int pairs[2][2] = {{0, 1}, {1, 2}};
  for (const auto& pr : pairs) {
    const Stage& a = stages[pr[0]];
    const Stage& b = stages[pr[1]];
    const double uL = (a.u0 + b.u0) / 2;
    const double uR = (a.u1 + b.u1) / 2;
    const double es[4][4] = {{uL, b.d0 + 0.9, -1, -1}, {uR, b.d0 + 0.9, 1, -1}, {uL, b.d1 - 1.2, -1, 1}, {uR, b.d1 - 1.2, 1, 1}};
    for (const auto& e : es) {
      const double u = e[0], d = e[1], su = e[2], sd = e[3];
      const P2 p = pt(F, u, -d);
      const double ox = F.tx * su + F.nx * -sd;
      const double oz = F.tz * su + F.nz * -sd;
      const double l = jsHypot({ox, oz});
      (eagle)(out, p.x, p.z, a.y1 + 0.1, ox / l, oz / l);
    }
  }

  if (drop > 0) for (size_t k = v0 + 1; k < out.positions.size(); k += 3) out.positions[k] += drop;
}

}  // namespace nm140_ts

inline bool hasNewMontgomery(const std::string& k) { return k == "oneFortyNewMontgomery"; }
inline bool buildNewMontgomery(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "oneFortyNewMontgomery") { nm140_ts::pacificTelephone(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
