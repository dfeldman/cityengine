// lmT19: paris/defense-famous/societeGeneraleTwins.ts (alicante, chassagne) and cbx.ts with its passerelle cut (cbx). Line-by-line; names in geo::lmt19::defense_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_monuments_common.hpp"
#include "paris_museums_enframe.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt19 {
namespace defense_ts {
using enframe::EN;

// societeGeneraleTwins.ts:19
inline const double GLASS = surfaceTag("glass"), METAL = surfaceTag("metal");
constexpr double SG_HEIGHT = 167, SG_ROOF = 30, SG_FLOOR = 4.2, SG_BAND_H = 0.7, SG_TOP_RIBS = 7, SG_BASE_H = 48, SG_BASE_REACH = 9, SG_LONG = 8;
// societeGeneraleTwins.ts:39
inline const std::vector<EN>& ALICANTE() { static const std::vector<EN> v = {{-35.7, -25.1}, {-32.0, -23.8}, {-10.2, -16.0}, {-4.2, -18.8}, {4.2, -22.7}, {7.9, -15.3}, {11.3, -8.3}, {30.2, -1.6}, {33.9, -0.3}, {32.2, 1.8}, {30.4, 3.7}, {28.5, 5.6}, {26.3, 7.2}, {24.1, 8.8}, {22.5, 9.7}, {21.2, 10.5}, {18.9, 11.7}, {16.9, 12.6}, {15.3, 13.2}, {11.6, 14.4}, {6.3, 15.2}, {1.0, 15.4}, {-4.1, 14.8}, {-9.1, 13.5}, {-14.1, 11.5}, {-18.7, 8.8}, {-22.9, 5.6}, {-26.3, 2.1}, {-29.4, -1.9}, {-31.8, -6.2}, {-33.7, -10.7}, {-35.0, -15.3}, {-35.6, -20.2}}; return v; }
inline const std::vector<EN>& CHASSAGNE() { static const std::vector<EN> v = {{-38.8, -0.2}, {-36.5, -2.9}, {-33.9, -5.4}, {-33.3, -5.9}, {-31.8, -7.1}, {-28.9, -8.8}, {-26.7, -10.2}, {-24.3, -11.5}, {-21.8, -12.6}, {-19.4, -13.5}, {-15.4, -14.5}, {-11.6, -15.1}, {-8.8, -15.3}, {-6.3, -15.2}, {-2.2, -14.9}, {1.6, -14.1}, {4.3, -13.4}, {6.7, -12.5}, {10.4, -10.8}, {13.7, -8.8}, {16.0, -7.1}, {17.9, -5.5}, {20.8, -2.6}, {23.2, 0.4}, {24.8, 2.7}, {26.0, 4.9}, {27.2, 7.3}, {28.0, 9.2}, {29.0, 12.3}, {29.7, 15.0}, {30.1, 17.5}, {30.5, 21.5}, {30.4, 25.5}, {26.2, 24.0}, {7.2, 17.1}, {0.1, 20.2}, {-7.0, 23.3}, {-9.8, 16.3}, {-12.5, 9.5}, {-35.2, 1.1}}; return v; }

// societeGeneraleTwins.ts:56
inline std::vector<EN> ccwEN(const std::vector<EN>& r) {
  double A = 0;
  for (size_t i = 0; i < r.size(); i++) { const EN& p = r[i]; const EN& q = r[(i + 1) % r.size()]; A += p[0] * q[1] - q[0] * p[1]; }
  return A < 0 ? std::vector<EN>(r.rbegin(), r.rend()) : r;
}

// societeGeneraleTwins.ts:62
inline void twin(MeshBuilder& out, const Fit& fit, const std::vector<EN>& ring0, double roofDir) {
  const enframe::Frame F = enframe::registerRing(ring0, fit);
  const std::vector<EN> r = ccwEN(ring0);
  const double H = fit.height > 150 && fit.height < 185 ? fit.height : SG_HEIGHT;
  const double de = jsSin(roofDir * M_PI / 180), dn = jsCos(roofDir * M_PI / 180);
  auto s = [&](const EN& p) -> double { return p[0] * de + p[1] * dn; };
  double s0 = INFINITY, s1 = -INFINITY;
  for (const EN& p : r) { s0 = jsMin(s0, s(p)); s1 = jsMax(s1, s(p)); }
  auto top = [&](const EN& p) -> double { return H - SG_ROOF * (s(p) - s0) / (s1 - s0); };
  auto quad = [&](const std::array<V3, 4>& q, const V3& nEN, const Rgb& col, double kind) {
    out.quad({{F.p(q[0][0], q[0][1], q[0][2]), F.p(q[1][0], q[1][1], q[1][2]), F.p(q[2][0], q[2][1], q[2][2]), F.p(q[3][0], q[3][1], q[3][2])}}, F.n(nEN), UVQ, col, kind);
  };
  const size_t n = r.size();
  auto len = [&](size_t i) -> double { const EN& a = r[i]; const EN& b = r[(i + 1) % n]; return jsHypot({b[0] - a[0], b[1] - a[1]}); };
  auto front = [&](size_t i) -> bool { return s(r[i]) > s0 + 0.6 * (s1 - s0) && s(r[(i + 1) % n]) > s0 + 0.6 * (s1 - s0); };

  for (size_t i = 0; i < n; i++) {
    const EN& a = r[i]; const EN& b = r[(i + 1) % n];
    const double L = len(i);
    if (L < 0.05) continue;
    const double nx = (b[1] - a[1]) / L, ny = -(b[0] - a[0]) / L;
    const bool isFront = front(i);
    const Rgb col = hex(isFront ? (L > SG_LONG ? "#3e5068" : "#26323f") : "#8ea2b6");
    const double ta = top(a), tb = top(b);
    const double t = 0.9 + 0.12 * (nx * -0.5 + ny * -0.7);
    quad({{{a[0], a[1], 0}, {b[0], b[1], 0}, {b[0], b[1], tb}, {a[0], a[1], ta}}}, {nx, ny, 0}, shade(col, t), GLASS);
    if (isFront && L <= SG_LONG) continue;
    const double o = 0.08;
    const Rgb band = hex("#c3ccd3");
    for (double y = SG_FLOOR; y < jsMin(ta, tb) - 1; y += SG_FLOOR) {
      quad({{{a[0] + nx * o, a[1] + ny * o, y}, {b[0] + nx * o, b[1] + ny * o, y}, {b[0] + nx * o, b[1] + ny * o, y + SG_BAND_H}, {a[0] + nx * o, a[1] + ny * o, y + SG_BAND_H}}}, {nx, ny, 0}, shade(band, t), METAL);
    }
  }

  double ce = 0, cn = 0;
  for (const EN& p : r) { ce += p[0] / n; cn += p[1] / n; }
  const EN c = {ce, cn};
  const double slope = SG_ROOF / (s1 - s0);
  const V3 up = {de * slope, dn * slope, 1};
  const double ul = jsHypot({up[0], up[1], up[2]});
  const V3 nUp = {up[0] / ul, up[1] / ul, up[2] / ul};
  const Rgb topCol = hex("#6f8496");
  for (size_t i = 0; i < n; i++) {
    const EN& a = r[i]; const EN& b = r[(i + 1) % n];
    quad({{{c[0], c[1], top(c)}, {a[0], a[1], top(a)}, {b[0], b[1], top(b)}, {b[0], b[1], top(b)}}}, nUp, topCol, GLASS);
  }
  const Rgb rib = hex("#b8c2c9");
  const double pe = -dn, pn = de;
  for (int k = 1; k < SG_TOP_RIBS; k++) {
    const double sk = s0 + (s1 - s0) * k / SG_TOP_RIBS;
    double lo = INFINITY, hi = -INFINITY;
    for (size_t i = 0; i < n; i++) {
      const EN& a = r[i]; const EN& b = r[(i + 1) % n];
      const double sa = s(a), sb = s(b);
      if ((sa - sk) * (sb - sk) > 0 || sa == sb) continue;
      const double u = (sk - sa) / (sb - sa), pe0 = a[0] + (b[0] - a[0]) * u, pn0 = a[1] + (b[1] - a[1]) * u;
      const double w = pe0 * pe + pn0 * pn; lo = jsMin(lo, w); hi = jsMax(hi, w);
    }
    if (!(hi > lo)) continue;
    const double y = H - SG_ROOF * k / SG_TOP_RIBS + 0.15;
    auto P = [&](double w, double ds) -> V3 { return {de * (sk + ds) + pe * w, dn * (sk + ds) + pn * w, y - ds * slope}; };
    quad({{P(lo, -0.4), P(hi, -0.4), P(hi, 0.4), P(lo, 0.4)}}, nUp, rib, METAL);
  }

  std::vector<EN> strip;
  for (const EN& p : r) if (s(p) > s1 - 12) strip.push_back(p);
  if (strip.size() >= 2) {
    double w0 = INFINITY, w1 = -INFINITY;
    for (const EN& p : strip) { const double w = p[0] * pe + p[1] * pn; w0 = jsMin(w0, w); w1 = jsMax(w1, w); }
    const double sa = s1 - 10, sb = s1 + SG_BASE_REACH;
    auto B = [&](double w, double ss, double h) -> V3 { return {de * ss + pe * w, dn * ss + pn * w, h}; };
    const Rgb bc = hex("#55636e");
    const EN box[4][2] = {{{w0, sa}, {w1, sa}}, {{w1, sa}, {w1, sb}}, {{w1, sb}, {w0, sb}}, {{w0, sb}, {w0, sa}}};
    for (const auto& pr : box) {
      const double wa = pr[0][0], ssa = pr[0][1], wb = pr[1][0], ssb = pr[1][1];
      const double ex = (de * (ssb - ssa) + pe * (wb - wa)), en = (dn * (ssb - ssa) + pn * (wb - wa));
      double l = jsHypot({ex, en});
      if (l == 0) l = 1;
      quad({{B(wa, ssa, 0), B(wb, ssb, 0), B(wb, ssb, SG_BASE_H), B(wa, ssa, SG_BASE_H)}}, {en / l, -ex / l, 0}, shade(bc, 0.95), GLASS);
    }
    quad({{B(w0, sa, SG_BASE_H), B(w1, sa, SG_BASE_H), B(w1, sb, SG_BASE_H), B(w0, sb, SG_BASE_H)}}, {0, 0, 1}, shade(bc, 0.8), METAL);
  }
}

// cbx.ts:20
constexpr double CBX_LOW = 130.8, CBX_HIGH = 142, CBX_LOBBY_H = 8, CBX_FLOOR = 3.8;
constexpr double PASS_W = 6.0, PASS_H = 4.6, PASS_DECK_ABOVE = 0, PASS_EXT = 4;
inline const EN PASS_A = {2.2, 21.2}, PASS_B = {-8.8, -2.2};
inline const std::vector<EN>& CBX_EN() { static const std::vector<EN> v = {{-27.7, 48.4}, {-29.1, 46.1}, {-30.9, 42.3}, {-32.4, 38.1}, {-33.3, 32.7}, {-33.4, 27.8}, {-32.2, 20.7}, {-29.0, 13.3}, {-25.3, 7.4}, {-18.1, 1.7}, {-10.7, -1.6}, {-4.6, -2.6}, {20.8, -3.3}, {29.8, -3.5}, {23.6, 2.3}, {4.9, 18.2}, {-3.1, 25.6}}; return v; }
// cbx.ts:38
struct Cut { P2 a, b; double half, yBot, yTop; };

// cbx.ts:40
inline Cut cutOf(const Fit& fit, double grade) {
  const enframe::Frame F = enframe::registerRing(CBX_EN(), fit);
  const P2 A = F.xz(PASS_A[0], PASS_A[1]), B = F.xz(PASS_B[0], PASS_B[1]);
  const double L = jsHypot({B.x - A.x, B.z - A.z}), ux = (B.x - A.x) / L, uz = (B.z - A.z) / L;
  const P2 mid = {(A.x + B.x) / 2, (A.z + B.z) / 2};
  const double yBot = (fit.groundAt ? fit.groundAt(mid.x, mid.z) : grade) + PASS_DECK_ABOVE;
  return {{A.x - ux * PASS_EXT, A.z - uz * PASS_EXT}, {B.x + ux * PASS_EXT, B.z + uz * PASS_EXT}, PASS_W / 2, yBot, yBot + PASS_H};
}

// cbx.ts:52
struct Crossing { double t; int i; double s, sinA; };
inline std::vector<Crossing> crossings(const Ring& r, const Cut& c) {
  const double dx = c.b.x - c.a.x, dz = c.b.z - c.a.z;
  std::vector<Crossing> out;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    const double ex = q.x - p.x, ez = q.z - p.z, L = jsHypot({ex, ez});
    const double den = dx * ez - dz * ex;
    if (std::fabs(den) < 1e-9 || L < 0.01) continue;
    const double t = ((p.x - c.a.x) * ez - (p.z - c.a.z) * ex) / den, u = ((p.x - c.a.x) * dz - (p.z - c.a.z) * dx) / den;
    if (t >= 0 && t <= 1 && u >= 0 && u <= 1) out.push_back({t, (int)i, u * L, std::fabs(den) / (L * jsHypot({dx, dz}))});
  }
  return out;
}

// cbx.ts:67 walls of a ring from ya to yb, with the cut's mouths left open
inline void cutWalls(MeshBuilder& out, const Ring& plan, double ya, double yb, const Rgb& col, const Cut& c) {
  const Ring r = monuments::ccw(plan);
  const std::vector<Crossing> X = crossings(r, c);
  auto quad = [&](const P2& p, const P2& q, double lo, double hi, const P2& n) {
    if (hi - lo > 0.01) out.quad({{{p.x, lo, p.z}, {q.x, lo, q.z}, {q.x, hi, q.z}, {p.x, hi, p.z}}}, {n.x, 0, n.z}, UVQ, col, FIXED);
  };
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.01) continue;
    const double ex = (q.x - p.x) / L, ez = (q.z - p.z) / L;
    const P2 n = {ez, -ex};
    auto at = [&](double s) -> P2 { return {p.x + ex * s, p.z + ez * s}; };
    const Crossing* m = nullptr;
    for (const Crossing& k : X) if (k.i == (int)i) { m = &k; break; }
    if (!m) { quad(p, q, ya, yb, n); continue; }
    const double h = c.half / jsMax(0.15, m->sinA), s0 = jsMax(0, m->s - h), s1 = jsMin(L, m->s + h);
    quad(p, at(s0), ya, yb, n); quad(at(s1), q, ya, yb, n);
    quad(at(s0), at(s1), ya, jsMin(yb, c.yBot), n); quad(at(s0), at(s1), jsMax(ya, c.yTop), yb, n);
  }
}

// cbx.ts:87 the tunnel itself between the two walls it opens in
inline void lining(MeshBuilder& out, const Ring& plan, const Cut& c) {
  std::vector<Crossing> X = crossings(monuments::ccw(plan), c);
  std::stable_sort(X.begin(), X.end(), [](const Crossing& a, const Crossing& b) { return a.t - b.t < 0; });
  if (X.size() < 2) return;
  const double t0 = X[0].t, t1 = X.back().t, dx = c.b.x - c.a.x, dz = c.b.z - c.a.z, L = jsHypot({dx, dz}), ux = dx / L, uz = dz / L;
  auto P = [&](double t, double o) -> P2 { return {c.a.x + dx * t - uz * o, c.a.z + dz * t + ux * o}; };
  const Rgb side = hex("#262c30"), roof = hex("#3c4448");
  for (double sgn : {1.0, -1.0}) {
    const P2 a = P(t0, sgn * c.half), b = P(t1, sgn * c.half);
    const V3 n = {uz * sgn * -1, 0, ux * sgn};
    out.quad({{{a.x, c.yBot, a.z}, {b.x, c.yBot, b.z}, {b.x, c.yTop, b.z}, {a.x, c.yTop, a.z}}}, n, UVQ, side, FIXED);
    out.quad({{{b.x, c.yBot, b.z}, {a.x, c.yBot, a.z}, {a.x, c.yTop, a.z}, {b.x, c.yTop, b.z}}}, {-n[0], 0, -n[2]}, UVQ, side, FIXED);
  }
  const P2 q[4] = {P(t0, c.half), P(t1, c.half), P(t1, -c.half), P(t0, -c.half)};
  out.quad({{{q[0].x, c.yTop, q[0].z}, {q[1].x, c.yTop, q[1].z}, {q[2].x, c.yTop, q[2].z}, {q[3].x, c.yTop, q[3].z}}}, {0, -1, 0}, UVQ, roof, FIXED);
  out.quad({{{q[3].x, c.yTop, q[3].z}, {q[2].x, c.yTop, q[2].z}, {q[1].x, c.yTop, q[1].z}, {q[0].x, c.yTop, q[0].z}}}, {0, -1, 0}, UVQ, roof, FIXED);
}

// cbx.ts:97
inline Ring footRing(const Fit& fit) {
  return monuments::ccw(fit.ring && fit.ring->size() >= 3 ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}});
}
// cbx.ts:102
inline Ring shrink(const Ring& r, double k) {
  double sx = 0, sz = 0;
  for (const P2& p : r) sx += p.x;
  for (const P2& p : r) sz += p.z;
  const double cx = sx / r.size(), cz = sz / r.size();
  Ring o; for (const P2& p : r) o.push_back({cx + (p.x - cx) * k, cz + (p.z - cz) * k});
  return o;
}
// cbx.ts:125 a curtain-wall shaft, the passerelle cut optional
inline void shaft(MeshBuilder& out, const Ring& r, double y0, double y1, const Rgb& glass, const Rgb& line, double floor_, const Rgb* lobby = nullptr, double lobbyH = 0, const Cut* cut = nullptr) {
  auto W = [&](const Ring& plan, double ya, double yb, const Rgb& c) { if (cut) cutWalls(out, plan, ya, yb, c, *cut); else monuments::walls(out, plan, ya, yb, c); };
  if (lobby && lobbyH > 0) W(shrink(r, 0.96), y0, y0 + lobbyH, *lobby);
  W(r, y0 + lobbyH, y1, glass);
  if (cut && lobby && lobbyH > 0) lining(out, shrink(r, 0.96), *cut);
  for (double y = y0 + lobbyH + floor_; y < y1 - 0.5; y += floor_) monuments::band(out, r, y, 0.25, 0.08, line);
}
// cbx.ts:134 a roof cap whose height runs linearly along local x from yLo (min x) to yHi (max x)
inline void slopedTop(MeshBuilder& out, const Ring& r, double y0, double yLo, double yHi, const Rgb& wall, const Rgb& roof) {
  double a = INFINITY, b = -INFINITY;
  for (const P2& p : r) { a = jsMin(a, p.x); b = jsMax(b, p.x); }
  double span = b - a; if (span == 0 || std::isnan(span)) span = 1;
  auto h = [&](double x) -> double { return yLo + ((x - a) / span) * (yHi - yLo); };
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    const P2 p = e.a, q = e.b;
    out.quad({{{p.x, y0, p.z}, {q.x, y0, q.z}, {q.x, h(q.x), q.z}, {p.x, h(p.x), p.z}}}, {e.nx, 0, e.nz}, UVQ, wall, FIXED);
  }
  MeshBuilder tmp;
  capPolygonWithHoles(tmp, {r}, 0, roof, FIXED);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < tmp.positions.size(); i += 3) tmp.positions[i + 1] = h(tmp.positions[i]);
  const double n = (yHi - yLo) / span;
  const double l = jsHypot({n, 1});
  for (size_t i = 0; i < tmp.normals.size(); i += 3) { tmp.normals[i] = -n / l; tmp.normals[i + 1] = 1 / l; tmp.normals[i + 2] = 0; }
  for (double v : tmp.positions) out.positions.push_back(v);
  for (double v : tmp.normals) out.normals.push_back(v);
  for (double v : tmp.colors) out.colors.push_back(v);
  for (double v : tmp.uvs) out.uvs.push_back(v);
  for (uint32_t ix : tmp.indices) out.indices.push_back(ix + base);
}
}  // namespace defense_ts

// societeGeneraleTwins.ts:52
inline void alicante(MeshBuilder& out, const Fit& fit) { defense_ts::twin(out, fit, defense_ts::ALICANTE(), 160); }
// societeGeneraleTwins.ts:53
inline void chassagne(MeshBuilder& out, const Fit& fit) { defense_ts::twin(out, fit, defense_ts::CHASSAGNE(), -20); }
// cbx.ts:159
inline void cbx(MeshBuilder& out, const Fit& fit) {
  using namespace defense_ts;
  const Ring r = footRing(fit);
  const double g = fit.grade ? *fit.grade : 0;
  Cut cut = cutOf(fit, g);
  cut.yTop = jsMin(cut.yTop, g + CBX_LOBBY_H - 0.3);
  const Rgb lobby = hex("#56656c");
  shaft(out, r, 0, g + CBX_LOW - 0.5, hex("#79a6b4"), hex("#b9d3da"), CBX_FLOOR, &lobby, g + CBX_LOBBY_H, &cut);
  slopedTop(out, r, g + CBX_LOW - 0.5, g + CBX_LOW, g + CBX_HIGH, hex("#79a6b4"), hex("#9fb7bd"));
}
}  // namespace lmt19
}  // namespace geo
