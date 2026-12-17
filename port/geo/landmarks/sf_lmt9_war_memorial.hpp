// lmT9: sf/civic/war-memorial.ts (warMemorialOperaHouse, warMemorialVeterans). Line-by-line; `// war-memorial.ts:N` tags.
#pragma once
#include "sf_lmt9_common.hpp"

namespace geo {
namespace lmt9 {
namespace war_ts {

using V3 = geo::V3;
inline double Tg() { return surfaceTag("granite"); }
inline double Tm() { return surfaceTag("metal"); }

inline const Rgb GRANITE{0.79, 0.78, 0.74}, RUSTIC{0.73, 0.72, 0.68}, JOINT{0.55, 0.54, 0.52}, VOUSSOIR{0.68, 0.67, 0.63}, LOGGIA{0.5, 0.5, 0.48};
inline const Rgb SOFFIT{0.56, 0.55, 0.53}, DARK{0.17, 0.18, 0.2}, GLASS{0.22, 0.24, 0.27}, ROOF{0.53, 0.54, 0.55}, BRONZE{0.2, 0.19, 0.16}, LAMP{1, 0.86, 0.56};
inline const Rgb SKY{0.66, 0.69, 0.7}, STAGE{0.74, 0.73, 0.7};
inline const Rgb BANNERS[7] = {{0.62, 0.16, 0.14}, {0.17, 0.22, 0.5}, {0.7, 0.3, 0.12}, {0.55, 0.12, 0.16}, {0.2, 0.28, 0.55}, {0.6, 0.2, 0.3}, {0.18, 0.2, 0.42}};
struct YS { double floor = 1.2, base = 9.6, string = 10.2, ped = 11.2, ent = 20.6, attic = 22.8, cornice = 25.2, eaves = 26.0; };  // :60
inline const YS Y{};

// :74
struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frameOf(const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return Fr{a.x, a.z, tx, tz, tz, -tx, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }  // :82
inline P2 pt(const Fr& f, double u, double o) { return {f.ox + f.tx * u + f.nx * o, f.oz + f.tz * u + f.nz * o}; }  // :84

// :88
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = FIXED, bool bottom = true) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({{Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}}, {f.nx, 0, f.nz}, UVQ, c, tag);
  out.quad({{Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}}, {-f.nx, 0, -f.nz}, UVQ, c, tag);
  out.quad({{Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}}, {-f.tx, 0, -f.tz}, UVQ, c, tag);
  out.quad({{Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}}, {f.tx, 0, f.tz}, UVQ, c, tag);
  out.quad({{Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}}, {0, 1, 0}, UVQ, c, tag);
  if (bottom) out.quad({{Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}}, {0, -1, 0}, UVQ, c, tag);
}
// :99
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED) {
  out.quad({{P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}}, {f.nx, 0, f.nz}, UVQ, c, tag);
}
// :104
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 6, double tag = FIXED) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) panel(out, f, u - r, u + r, o, y0, spring, c, tag);
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({{P(f, u, o, spring), P(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), P(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), P(f, u, o, spring)}},
             {f.nx, 0, f.nz}, UVQ, c, tag);
  }
}

// :120
inline bool spanAt(const Ring& ring, const Fr& f, double o, double& slo, double& shi) {
  double lo = INFINITY, hi = -INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double oa = (a.x - f.ox) * f.nx + (a.z - f.oz) * f.nz - o;
    const double ob = (b.x - f.ox) * f.nx + (b.z - f.oz) * f.nz - o;
    if ((oa < 0) == (ob < 0)) continue;
    const double t = oa / (oa - ob);
    const double x = a.x + (b.x - a.x) * t;
    const double z = a.z + (b.z - a.z) * t;
    const double u = (x - f.ox) * f.tx + (z - f.oz) * f.tz;
    lo = jsMin(lo, u);
    hi = jsMax(hi, u);
  }
  if (lo < hi) { slo = lo; shi = hi; return true; }
  return false;
}
// :140
inline double depthOf(const Ring& ring, const Fr& f) {
  double d = 0;
  for (const P2& p : ring) d = jsMax(d, -((p.x - f.ox) * f.nx + (p.z - f.oz) * f.nz));
  return d;
}
// :151
inline Fr findFront(const Ring& ring) {
  bool have = false;
  Fr best{};
  double score = -INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const Fr f = frameOf(ring[i], ring[(i + 1) % ring.size()]);
    if (f.L < 20) continue;
    double n0, n1, d0, d1;
    const bool near = spanAt(ring, f, -8, n0, n1);
    const bool deep = spanAt(ring, f, -jsMin(40, depthOf(ring, f) * 0.6), d0, d1);
    if (!near) continue;
    const double s = (n1 - n0) - (deep ? d1 - d0 : 0) + f.L * 0.05;
    if (s > score) { score = s; best = f; have = true; }
  }
  return have ? best : frameOf(ring[0], ring[1]);
}

// :169
inline void wallLantern(MeshBuilder& out, const Fr& f, double u, double y) {
  slab(out, f, u - 0.06, u + 0.06, 0, 0.45, y - 0.05, y + 0.05, BRONZE);
  slab(out, f, u - 0.2, u + 0.2, 0.35, 0.75, y - 0.55, y + 0.15, BRONZE);
  slab(out, f, u - 0.16, u + 0.16, 0.39, 0.71, y - 0.45, y + 0.05, LAMP, EMIT);
  const P2 c = pt(f, u, 0.55);
  prism(out, c.x, c.z, y + 0.15, y + 0.42, 0.26, 4, BRONZE, FIXED, 0.04);
}
// :178
inline void lampStandard(MeshBuilder& out, double x, double z, double y0) {
  prism(out, x, z, y0, y0 + 0.5, 0.28, 6, BRONZE, Tm(), 0.2);
  prism(out, x, z, y0 + 0.5, y0 + 3.6, 0.09, 6, BRONZE, Tm(), 0.07);
  prism(out, x, z, y0 + 3.6, y0 + 4.3, 0.26, 6, LAMP, EMIT, 0.3);
  prism(out, x, z, y0 + 4.3, y0 + 4.65, 0.34, 6, BRONZE, Tm(), 0.05);
}
// :186
inline void courses(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double y1) {
  for (double y = y0 + 0.75; y < y1 - 0.2; y += 0.75) panel(out, f, u0, u1, 0.03, y - 0.05, y + 0.05, JOINT, FIXED);
}
// :191
inline void rusticArch(MeshBuilder& out, const Fr& f, double u, double y0, double w, double h, const Rgb& inner) {
  arch(out, f, u, 0.05, y0, w + 1.1, h + 0.55, VOUSSOIR, 6);
  arch(out, f, u, 0.07, y0, w, h, inner, 6);
  slab(out, f, u - 0.3, u + 0.3, 0, 0.18, y0 + h - 0.15, y0 + h + 0.75, GRANITE);
}
// :198
inline void hip(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y, double rise, double iu, double io, const Rgb& c) {
  const double tu0 = u0 + iu, tu1 = u1 - iu, to0 = o0 + io, to1 = o1 - io;
  const double y1 = y + rise;
  auto q = [&](const std::array<V3, 4>& a, const V3& n) { out.quad(a, n, UVQ, c, Tm()); };
  auto nn = [&](double dx, double dz, double run) -> V3 {
    const double k = jsOr1(jsHypot({rise, run}));
    return {dx * rise / k, run / k, dz * rise / k};
  };
  q({{P(f, u0, o1, y), P(f, u1, o1, y), P(f, tu1, to1, y1), P(f, tu0, to1, y1)}}, nn(f.nx, f.nz, io));
  q({{P(f, u1, o0, y), P(f, u0, o0, y), P(f, tu0, to0, y1), P(f, tu1, to0, y1)}}, nn(-f.nx, -f.nz, io));
  q({{P(f, u0, o0, y), P(f, u0, o1, y), P(f, tu0, to1, y1), P(f, tu0, to0, y1)}}, nn(-f.tx, -f.tz, iu));
  q({{P(f, u1, o1, y), P(f, u1, o0, y), P(f, tu1, to0, y1), P(f, tu1, to1, y1)}}, nn(f.tx, f.tz, iu));
  if (tu1 - tu0 > 0.05 && to1 - to0 > 0.05) q({{P(f, tu0, to0, y1), P(f, tu0, to1, y1), P(f, tu1, to1, y1), P(f, tu1, to0, y1)}}, V3{0, 1, 0});
}

// :221 kind: 0 side, 1 pavilion, 2 back, 3 plain
enum Kind { SIDE, PAVILION, BACK, PLAIN };
inline void wall(MeshBuilder& out, const Fr& f, Kind kind, double top) {
  const double L = f.L;
  panel(out, f, 0, L, 0, 0, top, GRANITE, Tg());
  panel(out, f, 0, L, 0.01, 0, Y.base, RUSTIC, Tg());
  courses(out, f, 0, L, 0, Y.base);
  slab(out, f, -0.25, L + 0.25, -0.3, 0.3, Y.base, Y.string, GRANITE, Tg());
  slab(out, f, -0.1, L + 0.1, -0.3, 0.15, Y.attic - 0.5, Y.attic, GRANITE, Tg(), false);
  slab(out, f, -0.9, L + 0.9, -0.5, 0.9, Y.cornice, Y.eaves, GRANITE, Tg());
  if (kind == PLAIN || L < 4) return;
  if (kind == PAVILION) {
    const double u = L / 2;
    if (L > 9) {
      rusticArch(out, f, u, Y.floor - 1.2, 2.4, 5.2, DARK);
      panel(out, f, u - 1.0, u + 1.0, 0.1, Y.string + 2.0, Y.ent - 2.2, GLASS);
      panel(out, f, u - 1.3, u + 1.3, 0.08, Y.string + 1.7, Y.ent - 1.9, VOUSSOIR);
      slab(out, f, u - 1.6, u + 1.6, 0, 0.6, Y.string + 1.4, Y.string + 1.7, GRANITE, Tg());
      slab(out, f, u - 1.5, u + 1.5, 0, 0.5, Y.ent - 1.9, Y.ent - 1.5, GRANITE, Tg());
      panel(out, f, u - 0.7, u + 0.7, 0.06, Y.attic + 0.6, Y.cornice - 0.5, GLASS);
    } else {
      panel(out, f, u - 0.8, u + 0.8, 0.06, 3.2, 6.0, GLASS);
      panel(out, f, u - 0.8, u + 0.8, 0.06, 13.2, 16.2, GLASS);
      panel(out, f, u - 0.6, u + 0.6, 0.06, Y.attic + 0.6, Y.cornice - 0.5, GLASS);
    }
    return;
  }
  const double pitch = kind == SIDE ? 6.6 : 5.2;
  const double n = jsMax(1, jsRound((L - 2) / pitch));
  const double step = (L - 2) / n;
  for (int i = 0; i < n; i++) {
    const double u = 1 + step * (i + 0.5);
    panel(out, f, u - 0.75, u + 0.75, 0.06, 3.0, 5.6, GLASS);
    panel(out, f, u - 0.95, u + 0.95, 0.04, 2.8, 5.8, VOUSSOIR);
    if (kind == SIDE) {
      arch(out, f, u, 0.04, Y.ped + 0.2, 3.0, 8.4, VOUSSOIR, 6);
      arch(out, f, u, 0.06, Y.ped + 0.5, 2.4, 7.8, GLASS, 6);
      slab(out, f, u - 1.7, u + 1.7, 0, 0.35, Y.ped, Y.ped + 0.3, GRANITE, Tg());
    } else {
      panel(out, f, u - 0.75, u + 0.75, 0.06, 12.0, 14.8, GLASS);
      panel(out, f, u - 0.75, u + 0.75, 0.06, 16.4, 19.2, GLASS);
    }
    panel(out, f, u - 0.6, u + 0.6, 0.06, Y.attic + 0.6, Y.cornice - 0.6, GLASS);
  }
}

// :272
inline void front(MeshBuilder& out, const Fr& f, bool opera) {
  const double L = f.L;
  const double inset = 1.3;
  const int bays = 7;
  const double bay = (L - 2 * inset) / bays;
  auto pairAt = [&](int k) { return inset + k * bay; };
  auto mid = [&](int k) { return inset + (k + 0.5) * bay; };
  const double half = 0.82;
  const double r = 0.56;
  const double loggia = -3.4;
  const double colO = -0.75;

  panel(out, f, 0, L, 0, 0, Y.base, RUSTIC, Tg());
  courses(out, f, 0, L, Y.floor, Y.base);
  panel(out, f, 0, L, 0.02, 0, Y.floor, GRANITE, Tg());
  for (int k = 0; k < bays; k++) {
    const double u = mid(k);
    const bool end = k == 0 || k == bays - 1;
    if (opera && end) {
      panel(out, f, u - 1.25, u + 1.25, 0.05, Y.floor, Y.floor + 4.2, VOUSSOIR);
      panel(out, f, u - 1.0, u + 1.0, 0.07, Y.floor, Y.floor + 3.9, DARK);
      slab(out, f, u - 1.5, u + 1.5, 0, 0.3, Y.floor + 4.2, Y.floor + 4.6, GRANITE, Tg());
      arch(out, f, u, 0.05, Y.floor + 5.3, 1.9, 2.2, VOUSSOIR, 6);
      arch(out, f, u, 0.07, Y.floor + 5.5, 1.3, 1.8, GLASS, 6);
    } else {
      rusticArch(out, f, u, Y.floor, jsMin(3.8, bay * 0.55), 7.0, DARK);
      panel(out, f, u - 1.5, u + 1.5, 0.09, Y.floor + 4.1, Y.floor + 4.3, BRONZE);
    }
  }
  for (int k = 1; k < bays; k++) wallLantern(out, f, pairAt(k), Y.floor + 3.6);
  slab(out, f, -0.3, L + 0.3, -0.5, 0.35, Y.base, Y.string, GRANITE, Tg());
  panel(out, f, 0, L, 0.01, Y.base - 0.9, Y.base, GRANITE, Tg());

  slab(out, f, 0, L, loggia, 0, Y.string - 0.4, Y.string, GRANITE, Tg(), false);
  panel(out, f, 0, L, loggia, Y.string, Y.ent, LOGGIA, Tg());
  for (int k = 0; k < bays; k++) {
    const double u = mid(k);
    arch(out, f, u, loggia + 0.04, Y.ped + 0.4, jsMin(3.6, bay * 0.55), 8.2, DARK, 6);
    panel(out, f, u - 1.8, u + 1.8, loggia + 0.08, Y.ped + 4.3, Y.ped + 4.5, GRANITE);
  }
  out.quad({{P(f, 0, loggia, Y.string), P(f, 0, 0, Y.string), P(f, 0, 0, Y.ent), P(f, 0, loggia, Y.ent)}}, {f.tx, 0, f.tz}, UVQ, LOGGIA, Tg());
  out.quad({{P(f, L, 0, Y.string), P(f, L, loggia, Y.string), P(f, L, loggia, Y.ent), P(f, L, 0, Y.ent)}}, {-f.tx, 0, -f.tz}, UVQ, LOGGIA, Tg());
  out.quad({{P(f, 0, 0, Y.ent), P(f, L, 0, Y.ent), P(f, L, loggia, Y.ent), P(f, 0, loggia, Y.ent)}}, {0, -1, 0}, UVQ, SOFFIT, Tg());

  for (int k = 0; k <= bays; k++) {
    const double u = pairAt(k);
    slab(out, f, u - half - 0.85, u + half + 0.85, colO - 0.85, colO + 0.85, Y.string, Y.ped, GRANITE, Tg(), false);
    for (const double s : {-1.0, 1.0}) {
      const P2 c = pt(f, u + s * half, colO);
      ColumnOpts co; co.order = ColumnOrder::doric; co.tier = ColumnTier::mid; co.tag = Tg(); co.heading = jsAtan2(f.nx, f.nz);
      classicalColumn(out, c.x, c.z, Y.ped, Y.ent, r, GRANITE, co);
    }
    if (k < bays) {
      const double u0 = u + half + 0.85;
      const double u1 = pairAt(k + 1) - half - 0.85;
      slab(out, f, u0, u1, colO - 0.2, colO + 0.2, Y.string, Y.string + 0.25, GRANITE, Tg(), false);
      slab(out, f, u0, u1, colO - 0.25, colO + 0.25, Y.ped - 0.22, Y.ped, GRANITE, Tg(), false);
      panel(out, f, u0, u1, colO + 0.12, Y.string + 0.25, Y.ped - 0.22, SOFFIT, FIXED);
      for (double uu = u0 + 0.25; uu < u1 - 0.1; uu += 0.42) panel(out, f, uu - 0.09, uu + 0.09, colO + 0.15, Y.string + 0.25, Y.ped - 0.22, GRANITE, FIXED);
      if (opera) {
        const double bu = (u0 + u1) / 2;
        panel(out, f, bu - 1.75, bu + 1.75, colO - 0.1, Y.ped + 0.9, Y.ent - 0.8, BANNERS[k % 7]);
        slab(out, f, bu - 1.85, bu + 1.85, colO - 0.16, colO - 0.08, Y.ent - 0.8, Y.ent - 0.7, BRONZE);
      }
    }
  }

  slab(out, f, -0.2, L + 0.2, loggia, colO + r + 0.25, Y.ent, Y.attic, GRANITE, Tg(), false);
  const double fo = colO + r + 0.25;
  panel(out, f, -0.2, L + 0.2, fo + 0.01, Y.ent + 0.95, Y.ent + 1.02, JOINT);
  slab(out, f, -0.4, L + 0.4, fo - 0.2, fo + 0.35, Y.attic - 0.45, Y.attic, GRANITE, Tg());
  panel(out, f, 0, L, 0, Y.attic, Y.cornice, GRANITE, Tg());
  for (int k = 0; k < bays; k++) {
    const double u = mid(k);
    panel(out, f, u - 1.1, u + 1.1, 0.05, Y.attic + 0.55, Y.cornice - 0.55, GLASS);
    for (int j = -2; j <= 2; j++) panel(out, f, u + j * 0.42 - 0.06, u + j * 0.42 + 0.06, 0.08, Y.attic + 0.55, Y.cornice - 0.55, GRANITE);
  }
  for (int k = 0; k <= bays; k++) slab(out, f, pairAt(k) - 1.2, pairAt(k) + 1.2, 0, 0.18, Y.attic, Y.cornice, GRANITE, Tg(), false);
  slab(out, f, -1.0, L + 1.0, -1.5, 1.0, Y.cornice, Y.eaves, GRANITE, Tg());
  panel(out, f, -1.0, L + 1.0, 1.01, Y.cornice + 0.2, Y.cornice + 0.3, JOINT);

  const double run = 3.6;
  StairOpts so; so.anchor = "top"; so.riser = 0.15; so.run = run; so.colour = GRANITE; so.material = "granite";
  stair(out, pt(f, 0.6, 0), pt(f, L - 0.6, 0), 0, Y.floor, so);
  for (const auto& uu : {std::pair<double, double>{-0.6, 0.6}, std::pair<double, double>{L - 0.6, L + 0.6}}) {
    const double u0 = uu.first, u1 = uu.second;
    slab(out, f, u0, u1, 0, run + 0.2, 0, Y.floor + 0.45, RUSTIC, Tg());
    const P2 c = pt(f, (u0 + u1) / 2, run - 0.4);
    lampStandard(out, c.x, c.z, Y.floor + 0.45);
  }
}

// :379
inline void warMemorial(MeshBuilder& out, const Fit& fit, bool opera) {
  const Ring raw = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2 a = raw[i]; const P2 b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  Ring ring0 = raw;
  if (area < 0) std::reverse(ring0.begin(), ring0.end());
  const Ring ring = lmt9::simplifyRing(ring0, 0.6);
  const Fr F = findFront(ring);
  const double deepest = depthOf(ring, F);

  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const Fr f = frameOf(a, b);
    const double mo = ((a.x + b.x) / 2 - F.ox) * F.nx + ((a.z + b.z) / 2 - F.oz) * F.nz;
    const bool sameLine = std::fabs(mo) < 0.3 && f.nx * F.nx + f.nz * F.nz > 0.99;
    if (sameLine) continue;
    const double facing = f.nx * F.nx + f.nz * F.nz;
    const Kind kind = f.L < 4 ? PLAIN : facing > 0.7 && -mo < 10 ? PAVILION : facing < -0.7 ? BACK : std::fabs(facing) <= 0.7 ? SIDE : PLAIN;
    wall(out, f, kind, Y.cornice);
  }
  front(out, F, opera);
  capPolygon(out, ring, Y.eaves, ROOF, Tm());

  auto span = [&](double o) -> std::pair<double, double> { double lo, hi; if (spanAt(ring, F, o, lo, hi)) return {lo, hi}; return {0, F.L}; };
  double wDepth = 6;
  std::pair<double, double> widest = span(-6);
  for (double d = 2; d < deepest * 0.6; d += 1) {
    const auto s = span(-d);
    if (s.second - s.first > widest.second - widest.first) { widest = s; wDepth = d; }
  }
  double blockDepth = wDepth;
  for (double d = wDepth; d < deepest - 4; d += 1) {
    const auto s = span(-d);
    if (s.second - s.first < (widest.second - widest.first) * 0.88) break;
    blockDepth = d;
  }
  const auto fb = span(-(blockDepth - 1.5));
  const double fr0 = jsMax(fb.first, 0) + 1.5;
  const double fr1 = jsMin(fb.second, F.L) - 1.5;
  hip(out, F, fr0, fr1, -blockDepth + 2, -2.2, Y.eaves, 4.6, 6, 5.5, ROOF);
  const auto hallMid = span(-(blockDepth + deepest) / 2);
  const double hr0 = hallMid.first + 2.5;
  const double hr1 = hallMid.second - 2.5;
  if (deepest - blockDepth > 10 && hr1 - hr0 > 8) {
    const double hw = (hr1 - hr0) / 2;
    hip(out, F, hr0, hr1, -(deepest - 2.5), -(blockDepth - 1), Y.eaves, hw * 0.32, hw - 0.4, hw - 0.4, ROOF);
  }
  for (const auto& pp : {std::pair<double, double>{widest.first, 0}, std::pair<double, double>{F.L, widest.second}}) {
    const double p0 = pp.first, p1 = pp.second;
    const double w = jsMin(5.5, (p1 - p0) / 2 - 0.8);
    if (w < 2) continue;
    const double cu = (p0 + p1) / 2;
    const double co = -jsMax(w + 1.5, blockDepth / 2);
    slab(out, F, cu - w, cu + w, co - w, co + w, Y.eaves, Y.eaves + 1.4, GRANITE, Tg(), false);
    hip(out, F, cu - w, cu + w, co - w, co + w, Y.eaves + 1.4, 3.6, w, w, SKY);
  }

  if (opera && deepest > 50) {
    const double top = jsMax(38, jsMin(48, fit.height));
    const auto s = span(-(deepest - 20));
    const double c = (s.first + s.second) / 2;
    const double w = jsMin(22, (s.second - s.first) / 2 - 3);
    const double o0 = -(deepest - 6);
    const double o1 = -(deepest - 32);
    slab(out, F, c - w, c + w, o0, o1, Y.eaves - 1, top, STAGE, Tg(), false);
    slab(out, F, c - w - 0.4, c + w + 0.4, o0 - 0.4, o1 + 0.4, top - 1.0, top - 0.4, GRANITE, Tg());
    hip(out, F, c - w + 0.4, c + w - 0.4, o0 + 0.4, o1 - 0.4, top - 0.4, 1.6, 4, 4, ROOF);
    const Fr face = frameOf(pt(F, c - w, o1), pt(F, c + w, o1));
    for (int k = 1; k < 8; k++) panel(out, face, (face.L * k) / 8 - 0.5, (face.L * k) / 8 + 0.5, 0.05, top - 4.5, top - 2.8, GLASS);
  }

  const P2 fp = pt(F, F.L / 2, -9);
  prism(out, fp.x, fp.z, Y.eaves + 4.6, Y.eaves + 15, 0.12, 6, Rgb{0.85, 0.85, 0.83}, Tm(), 0.07);
  prism(out, fp.x, fp.z, Y.eaves + 15, Y.eaves + 15.35, 0.2, 6, Rgb{0.82, 0.66, 0.3}, FIXED, 0.05);
}

}  // namespace war_ts

inline bool hasWar(const std::string& k) { return k == "warMemorialOperaHouse" || k == "warMemorialVeterans"; }
inline bool buildWar(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "warMemorialOperaHouse") { war_ts::warMemorial(out, fit, true); return true; }
  if (k == "warMemorialVeterans") { war_ts::warMemorial(out, fit, false); return true; }
  return false;
}

}  // namespace lmt9
}  // namespace geo
