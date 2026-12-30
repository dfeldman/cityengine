// landmarks/sf/showpieces/california-465.ts — californiaBankAndTrust, the Merchants Exchange (lmSPb). Line by line; `// california-465.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "column.hpp"
#include "sf_lmt9_common.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace spb {
namespace california_465_ts {

// california-465.ts:38
constexpr double FIXED_ = 0;
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tashlar() { return surfaceTag("ashlar"); }
inline double Tglass() { return surfaceTag("glass"); }
// california-465.ts:42
inline const Rgb GRANITE{0.75, 0.74, 0.7};
inline const Rgb GTRIM{0.8, 0.79, 0.75};
inline const Rgb BUFF{0.79, 0.74, 0.64};
inline const Rgb BTRIM{0.84, 0.8, 0.71};
inline const Rgb SHADE{0.46, 0.45, 0.43};
inline const Rgb SOFFIT{0.56, 0.55, 0.52};
inline const Rgb LETTER{0.42, 0.41, 0.39};
inline const Rgb GLASS{0.17, 0.19, 0.22};
inline const Rgb DOOR{0.12, 0.12, 0.13};
inline const Rgb SASH{0.3, 0.3, 0.3};
inline const Rgb ROOF{0.5, 0.5, 0.49};
inline const Rgb SKY{0.34, 0.37, 0.4};

// california-465.ts:56
struct Hs { double plinth, shop, band, win2, order, arch, frieze, cor1, att, base, floor, belt, belt1, frz, top; };
inline const Hs H0{0.9, 7.0, 8.2, 10.8, 11.0, 11.6, 12.9, 13.6, 17.3, 18.6, 3.4, 52.6, 53.1, 59.2, 61};

// california-465.ts:76
struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frameOf(const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a.x, a.z, tx, tz, tz, -tx, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }
inline P2 pt(const Fr& f, double u, double o) { return {f.ox + f.tx * u + f.nx * o, f.oz + f.tz * u + f.nz * o}; }
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// california-465.ts:89
inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
// california-465.ts:93
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c,
                 double tag = FIXED_, bool lid = true, bool back = false, bool under = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  if (lid) out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (back) out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, V3{-f.nx, 0, -f.nz}, UV, c, tag);
  if (under) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
// california-465.ts:104
inline void flat(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y, const Rgb& c, double tag = FIXED_, bool down = false) {
  const std::array<V3, 4> q{P(f, u0, o0, y), P(f, u0, o1, y), P(f, u1, o1, y), P(f, u1, o0, y)};
  out.quad(down ? std::array<V3, 4>{q[0], q[3], q[2], q[1]} : q, V3{0, down ? -1.0 : 1.0, 0}, UV, c, tag);
}

inline void shaftBays(MeshBuilder& out, const Fr& f, double L, double n, double y0, double y1, double fl, double R, const Rgb& c, double tag, double pw, double mw);
inline void crownCornice(MeshBuilder& out, const Fr& f, double L, const Hs& Y);

// california-465.ts:118
inline void streetFront(MeshBuilder& out, const Fr& f, double L, double n, const Hs& Y, double drop, const std::optional<std::array<double, 2>>& portico) {
  const double b = L / n;
  auto isPort = [&](double i) { return portico.has_value() && i >= (*portico)[0] && i < (*portico)[1]; };
  const double R = 0.32;
  slab(out, f, -0.05, L + 0.05, -R, 0.12, -drop, Y.plinth, GTRIM, Tgranite(), true);
  for (int i = 0; i < n; i++) {
    if (isPort(i)) continue;
    const double u0 = i * b;
    const double u1 = (i + 1) * b;
    panel(out, f, u0, u1, -R, Y.plinth, Y.win2, GLASS, Tglass());
    slab(out, f, u0, u1, -R, 0, Y.shop, Y.band, GRANITE, Tgranite(), false, false, true);
    slab(out, f, u0 + 0.6, u1 - 0.6, 0, 0.22, Y.band - 0.35, Y.band, GTRIM, Tgranite(), true, false, true);
    slab(out, f, u0, u1, -R, 0, Y.win2, Y.arch, GRANITE, Tgranite(), false, false, true);
    const double m = (u0 + u1) / 2;
    panel(out, f, u0 + 0.7, u1 - 0.7, -R + 0.04, Y.shop - 2.1, Y.shop - 1.9, SASH);
    panel(out, f, m - 0.07, m + 0.07, -R + 0.04, Y.band, Y.win2, SASH);
  }
  for (int i = 0; i <= n; i++) {
    if (portico && i > (*portico)[0] && i < (*portico)[1]) continue;
    const bool anta = portico.has_value() && (i == (*portico)[0] || i == (*portico)[1]);
    const bool end = i == 0 || i == n;
    const double half = anta ? 1.15 : end ? 1.1 : 0.95;
    const double u0 = std::max(0.0, i * b - half);
    const double u1 = std::min(L, i * b + half);
    slab(out, f, u0, u1, -R, 0, Y.plinth, Y.arch, GRANITE, Tgranite(), false);
    const double pw = anta ? 0.9 : 0.68;
    const double p0 = std::max(end ? 0.0 : -1.0, i * b - pw);
    const double p1 = std::min(end ? L : L + 1, i * b + pw);
    slab(out, f, p0, p1, 0, 0.42, Y.plinth, Y.order, GRANITE, Tgranite(), false);
    slab(out, f, p0 - 0.12, p1 + 0.12, 0, 0.56, Y.order, Y.arch, GTRIM, Tgranite(), true, false, true);
    slab(out, f, p0 - 0.05, p1 + 0.05, 0, 0.5, Y.plinth, Y.plinth + 0.5, GTRIM, Tgranite(), true);
  }
  // california-465.ts:157
  slab(out, f, 0, L, 0, 0.5, Y.arch, Y.frieze, GTRIM, Tgranite(), false, false, true);
  slab(out, f, 0, L, 0, 0.42, Y.frieze, Y.cor1 - 0.35, GRANITE, Tgranite(), false);
  slab(out, f, -0.1, L + 0.1, 0, 0.95, Y.cor1 - 0.35, Y.cor1, GTRIM, Tgranite(), true, false, true);
  if (portico) {
    const double u0 = (*portico)[0] * b + 0.8;
    const double u1 = (*portico)[1] * b - 0.8;
    const double yl = (Y.frieze + Y.cor1 - 0.35) / 2;
    const double words[3] = {0.08, 0.36, 0.42};
    double u = u0;
    double sum = 0;
    for (double w : words) sum = sum + w;
    const double tot = sum + 0.06 * (3 - 1);
    for (double w : words) {
      const double span = ((u1 - u0) * w) / tot;
      panel(out, f, u, u + span, 0.43, yl - 0.13, yl + 0.13, LETTER);
      u += span + ((u1 - u0) * 0.06) / tot;
    }
  }
  // california-465.ts:175
  panel(out, f, 0, L, -R, Y.cor1, Y.att, GLASS, Tglass());
  slab(out, f, 0, L, -R, 0, Y.cor1, Y.cor1 + 0.5, GRANITE, Tgranite(), false, false, false);
  slab(out, f, 0, L, -R, 0, Y.att - 0.55, Y.att, GRANITE, Tgranite(), false, false, true);
  for (int k = 0; k <= 2 * n; k++) {
    const double u = (k * b) / 2;
    const bool end = k == 0 || k == 2 * n;
    const double w = k % 2 == 0 ? 0.55 : 0.35;
    slab(out, f, std::max(0.0, u - w - (end ? 0.3 : 0)), std::min(L, u + w + (end ? 0.3 : 0)), -R, 0.15, Y.cor1, Y.att, GRANITE, Tgranite(), false);
  }
  slab(out, f, -0.2, L + 0.2, 0, 0.5, Y.att, Y.att + 0.45, GTRIM, Tgranite(), false, false, true);
  slab(out, f, -0.6, L + 0.6, 0, 1.05, Y.att + 0.45, Y.base, GTRIM, Tgranite(), true, false, true);

  // california-465.ts:189
  shaftBays(out, f, L, n, Y.base, Y.belt, Y.floor, R, BUFF, Tashlar(), 0.6, 0.3);
  slab(out, f, -0.25, L + 0.25, 0, 0.42, Y.belt, Y.belt1, BTRIM, Tashlar(), true, false, true);
  const double cf = (Y.frz - Y.belt1) / 2;
  panel(out, f, 0, L, -0.55, Y.belt1, Y.frz, GLASS, Tglass());
  for (int i = 0; i < n; i++) {
    const double m = (i + 0.5) * b;
    slab(out, f, m - 0.38, m + 0.38, -0.55, -0.15, Y.belt1, Y.frz, BUFF, Tashlar(), false);
    slab(out, f, i * b, (i + 1) * b, -0.55, -0.15, Y.belt1 + cf - 0.5, Y.belt1 + cf + 0.6, BUFF, Tashlar(), false, false, true);
    slab(out, f, i * b, (i + 1) * b, -0.55, -0.15, Y.belt1, Y.belt1 + 0.5, BUFF, Tashlar(), true);
    slab(out, f, i * b, (i + 1) * b, -0.55, -0.15, Y.frz - 0.5, Y.frz, BUFF, Tashlar(), false, false, true);
  }
  for (int i = 0; i <= n; i++) {
    const bool end = i == 0 || i == n;
    const double half = end ? 1.0 : 0.82;
    slab(out, f, std::max(0.0, i * b - half), std::min(L, i * b + half), -0.55, 0.12, Y.belt1, Y.frz, BTRIM, Tashlar(), false);
  }
  crownCornice(out, f, L, Y);
}

// california-465.ts:215
inline void shaftBays(MeshBuilder& out, const Fr& f, double L, double n, double y0, double y1, double fl, double R, const Rgb& c, double tag, double pw, double mw) {
  const double b = L / n;
  panel(out, f, 0, L, -R, y0, y1, GLASS, Tglass());
  const double floors = std::max(1.0, jsRound((y1 - y0) / fl));
  const double h = (y1 - y0) / floors;
  for (int k = 0; k < floors; k++) {
    const double y = y0 + k * h;
    slab(out, f, 0, L, -R, 0, y, y + 0.8, c, tag, true, false, k == 0);
    slab(out, f, 0, L, -R, 0, y + h - 0.3, y + h, c, tag, false, false, true);
  }
  for (int i = 0; i <= n; i++) {
    const bool end = i == 0 || i == n;
    const double half = end ? pw + 0.3 : pw;
    slab(out, f, std::max(0.0, i * b - half), std::min(L, i * b + half), -R, 0, y0, y1, c, tag, false);
    if (i < n) {
      const double m = (i + 0.5) * b;
      slab(out, f, m - mw, m + mw, -R, -0.04, y0, y1, c, tag, false);
    }
  }
}

// california-465.ts:239
inline void crownCornice(MeshBuilder& out, const Fr& f, double L, const Hs& Y) {
  slab(out, f, 0, L, -0.1, 0.12, Y.frz, Y.top - 1.35, BTRIM, Tashlar(), false);
  slab(out, f, -0.3, L + 0.3, 0, 0.45, Y.top - 1.35, Y.top - 1.0, BTRIM, Tashlar(), false, false, true);
  slab(out, f, -1.4, L + 1.4, 0, 1.55, Y.top - 0.75, Y.top - 0.25, BTRIM, Tashlar(), false, false, true);
  slab(out, f, -1.3, L + 1.3, 0, 1.45, Y.top - 0.25, Y.top, BTRIM, Tashlar(), true, false, false);
  const double nm = std::max(2.0, jsRound(L / 0.95));
  for (int k = 0; k < nm; k++) {
    const double u = ((k + 0.5) * L) / nm;
    slab(out, f, u - 0.14, u + 0.14, 0.4, 1.35, Y.top - 1.0, Y.top - 0.75, BTRIM, Tashlar(), false, false, true);
  }
}

// california-465.ts:253
inline void punched(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double y1, double fl, double pitch, const Rgb& c, double tag) {
  panel(out, f, u0, u1, 0, y0, y1, c, tag);
  const double L = u1 - u0;
  const double nw = std::max(1.0, std::floor(L / pitch));
  const double s = L / nw;
  for (double y = y0 + 0.9; y + 1.8 < y1; y += fl) {
    for (int i = 0; i < nw; i++) {
      const double m = u0 + (i + 0.5) * s;
      panel(out, f, m - 0.6, m + 0.6, 0.03, y, y + 1.9, GLASS, Tglass());
    }
  }
}

// california-465.ts:268
inline void merchantsExchange(MeshBuilder& out, const Fit& fit) {
  const std::vector<P2> raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  std::vector<P2> rv = raw;
  if (!(area >= 0)) std::reverse(rv.begin(), rv.end());
  const std::vector<P2> ring = lmt9::simplifyRing(rv, 0.5);
  const int N = (int)ring.size();
  int fi = 0;
  double best = INFINITY;
  for (int i = 0; i < N; i++) {
    const Fr f = frameOf(ring[i], ring[(i + 1) % N]);
    if (f.L < 8) continue;
    if (f.nz < best) { best = f.nz; fi = i; }
  }
  auto len = [&](int i) { return frameOf(ring[(i + N) % N], ring[(i + 1 + N) % N]).L; };
  if (len(fi) > 1.2 * len(fi + 1)) fi = (fi + 1) % N;
  const Fr F0 = frameOf(ring[fi], ring[(fi + 1) % N]);
  double uMin = INFINITY;
  double uMax = -INFINITY;
  double dMax = 0;
  for (const P2& p : ring) {
    const double u = (p.x - F0.ox) * F0.tx + (p.z - F0.oz) * F0.tz;
    const double d = -((p.x - F0.ox) * F0.nx + (p.z - F0.oz) * F0.nz);
    uMin = jsMin(uMin, u);
    uMax = jsMax(uMax, u);
    dMax = jsMax(dMax, d);
  }
  const Fr F = frameOf(pt(F0, uMin, 0), pt(F0, uMax, 0));
  const double W = F.L;
  const double D = std::max(10.0, dMax);
  const double DT = D > 30 ? D - 10.2 : D;
  const double k = std::max(0.6, std::min(1.4, ((fit.height == 0 || std::isnan(fit.height)) ? 61 : fit.height) / 61));
  const Hs& o = H0;
  const Hs Y{o.plinth * k, o.shop * k, o.band * k, o.win2 * k, o.order * k, o.arch * k, o.frieze * k, o.cor1 * k, o.att * k, o.base * k,
             o.floor * k, o.belt * k, o.belt1 * k, o.frz * k, o.top * k};
  auto at = [&](double u, double d) { return pt(F, u, -d); };

  // california-465.ts:309
  const P2 door = at(W * 0.44, -2);
  const double drop = fit.groundAt ? std::max(0.0, std::min(5.0, fit.groundAt(door.x, door.z))) : 0;
  const size_t v0 = out.positions.size();

  const double n = std::max(3.0, jsRound(W / 4.57));
  const double b = W / n;
  const std::array<double, 2> port = n >= 8 ? std::array<double, 2>{2, 5} : std::array<double, 2>{std::floor(n / 2) - 1, std::floor(n / 2) + 2};
  streetFront(out, F, W, n, Y, drop, port);

  const Fr E = frameOf(at(0, DT), at(0, 0));
  const double nE = std::max(3.0, jsRound(DT / 4.57));
  streetFront(out, E, DT, nE, Y, drop, std::nullopt);

  const Fr Wp = frameOf(at(W, 0), at(W, DT));
  panel(out, Wp, 0, DT, 0, -drop, Y.frz, BUFF, Tashlar());
  crownCornice(out, Wp, DT, Y);
  const double low = 6.5 * k;
  const Fr Rr = frameOf(at(W, DT), at(0, DT));
  punched(out, Rr, 0, W, low, Y.frz, Y.floor, 2.3, BUFF, Tashlar());
  if (D - DT < 0.5) panel(out, Rr, 0, W, 0, -drop, low, BUFF, Tashlar());
  crownCornice(out, Rr, W, Y);

  // california-465.ts:336
  const double cu0 = W * 0.45;
  const double cu1 = W * 0.835;
  const double cd0 = DT * 0.36;
  const double cd1 = DT * 0.72;
  const bool court = cu1 - cu0 > 4 && cd1 - cd0 > 4;
  if (court) {
    const double yc = 7.5 * k;
    const std::array<P2, 2> walls[4] = {{at(cu0, cd0), at(cu1, cd0)}, {at(cu1, cd0), at(cu1, cd1)}, {at(cu1, cd1), at(cu0, cd1)}, {at(cu0, cd1), at(cu0, cd0)}};
    for (const auto& ac : walls) {
      const Fr f = frameOf(ac[1], ac[0]);
      punched(out, f, 0, f.L, yc, Y.frz + 1.0, Y.floor, 2.4, BUFF, Tashlar());
    }
    flat(out, F, cu0, cu1, -cd1, -cd0, yc, SKY, Tglass());
  }
  const double yr = Y.top - 0.05;
  if (court) {
    flat(out, F, 0, W, -cd0, 0, yr, ROOF);
    flat(out, F, 0, W, -DT, -cd1, yr, ROOF);
    flat(out, F, 0, cu0, -cd1, -cd0, yr, ROOF);
    flat(out, F, cu1, W, -cd1, -cd0, yr, ROOF);
  } else flat(out, F, 0, W, -DT, 0, yr, ROOF);
  slab(out, F, 1.5 * b, 3.2 * b, -cd0 + 0.2, -6, yr, yr + 3.2, BUFF, Tashlar(), true, true);

  // california-465.ts:366
  if (D - DT >= 0.5) {
    const Fr S = frameOf(at(W, D), at(0, D));
    panel(out, S, 0, W, 0, -drop, low, BUFF, Tashlar());
    const Fr Se = frameOf(at(0, D), at(0, DT));
    panel(out, Se, 0, D - DT, 0, -drop, low, GRANITE, Tgranite());
    for (int i = 0; i < 2; i++) panel(out, Se, 1.5 + i * 4.5, 4.5 + i * 4.5, 0.03, 0.4, 3.6, DOOR);
    slab(out, Se, -0.1, D - DT, 0, 0.3, low - 0.5, low, GTRIM, Tgranite(), true, false, true);
    flat(out, F, 0, W, -D, -DT, low, ROOF);
  }

  // california-465.ts:377
  const double pu0 = port[0] * b + 1.15;
  const double pu1 = port[1] * b - 1.15;
  const double LD = 3.2;
  panel(out, F, pu0, pu1, -LD, -drop, Y.arch, SHADE, Tgranite());
  for (double u : {pu0, pu1}) {
    const double s = u == pu0 ? 1 : -1;
    const V3 q0 = P(F, u, -LD, -drop);
    const V3 q1 = P(F, u, 0, -drop);
    const V3 q2 = P(F, u, 0, Y.arch);
    const V3 q3 = P(F, u, -LD, Y.arch);
    out.quad(s > 0 ? std::array<V3, 4>{q1, q0, q3, q2} : std::array<V3, 4>{q0, q1, q2, q3}, V3{s * F.tx, 0, s * F.tz}, UV, SOFFIT, Tgranite());
  }
  flat(out, F, pu0, pu1, -LD, 0, Y.arch, SOFFIT, Tgranite(), true);
  flat(out, F, pu0, pu1, -LD, 0, 0.3, GRANITE, Tgranite());
  slab(out, F, pu0, pu1, -0.2, 0.5, -drop, 0.15, GTRIM, Tgranite(), true);
  for (double i = port[0]; i < port[1]; i++) {
    const double m = (i + 0.5) * b;
    const double w = std::min(1.5, b * 0.33);
    panel(out, F, m - w, m + w, -LD + 0.03, 0.3, Y.shop - 1.6, DOOR);
    panel(out, F, m - w, m + w, -LD + 0.03, Y.shop - 1.3, Y.shop + 0.4, GLASS, Tglass());
    panel(out, F, m - w, m + w, -LD + 0.03, Y.band + 0.2, Y.win2 - 0.1, GLASS, Tglass());
    slab(out, F, m - w - 0.3, m + w + 0.3, -LD, -LD + 0.25, Y.shop + 0.6, Y.band - 0.1, GTRIM, Tgranite(), true, false, true);
  }
  const double heading = jsAtan2(F.nx, F.nz);
  for (double i = port[0] + 1; i < port[1]; i++) {
    const P2 c = pt(F, i * b, -0.45);
    ColumnOpts co;
    co.order = ColumnOrder::ionic;
    co.tier = ColumnTier::near;
    co.heading = heading;
    co.flutes = true;
    co.tag = Tgranite();
    co.trim = GTRIM;
    classicalColumn(out, c.x, c.z, 0.3, Y.order + 0.15, 0.85, GRANITE, co);
  }

  if (drop > 0) for (size_t q = v0 + 1; q < out.positions.size(); q += 3) out.positions[q] += drop;
}

}  // namespace california_465_ts
}  // namespace spb
}  // namespace geo
