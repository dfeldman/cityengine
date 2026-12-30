// lmT10: sf/ms-west.ts (childrensCreativityMuseum, leRoyKingCarousel, southOfMarketChildCare). Line-by-line; `// ms-west.ts:N` tags.
// out.decks pushes go to MeshBuilder::decks.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "sf_lmt10_ms_edges.hpp"

namespace geo {
namespace lmt10 {
namespace ms_west_ts {
using moscone::LEVELS;

inline double CONC() { return surfaceTag("concrete"); }
inline double METAL() { return surfaceTag("metal"); }
inline double STONE() { return surfaceTag("ashlar"); }

inline const Rgb CONE_DARK{0.35, 0.30, 0.24};
inline const Rgb CONE_RIM{0.27, 0.23, 0.19};
inline const Rgb DARK_GLASS{0.16, 0.18, 0.20};
inline const Rgb MULLION{0.24, 0.25, 0.26};
inline const Rgb ORANGE{0.72, 0.40, 0.20};
inline const Rgb PALE_STONE{0.82, 0.80, 0.76};
inline const Rgb PALE_DK{0.70, 0.68, 0.64};
inline const Rgb PLAZA_PINK{0.78, 0.52, 0.44};
inline const Rgb ROOF_DARK{0.30, 0.31, 0.33};
inline const Rgb RAIL_DARK{0.26, 0.27, 0.28};
inline const Rgb DOME_GLASS{0.63, 0.75, 0.74};
inline const Rgb DOME_RIB{0.45, 0.53, 0.53};
inline const Rgb BAND_RED{0.62, 0.26, 0.22};
inline const Rgb CREAM{0.87, 0.84, 0.76};
inline const Rgb SILVER{0.79, 0.80, 0.80};
inline const Rgb SILVER_DK{0.62, 0.64, 0.64};
inline const Rgb BOARD_CONC{0.55, 0.57, 0.58};
inline const Rgb PLINTH{0.48, 0.49, 0.50};
inline const Rgb MURAL[5] = {{0.72, 0.28, 0.24}, {0.24, 0.35, 0.60}, {0.83, 0.62, 0.22}, {0.30, 0.50, 0.38}, {0.58, 0.30, 0.52}};

inline double headAlong(double dx, double dz) { return jsAtan2(-dz, dx); }  // ms-west.ts:108

// ms-west.ts:115
inline Ring planRing(const Fit& fit) {
  const Ring raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring : towerRing(fit);
  double twice = 0;
  for (size_t i = 0; i < raw.size(); i++) {
    const size_t j = (i + 1) % raw.size();
    twice += raw[i].x * raw[j].z - raw[j].x * raw[i].z;
  }
  return twice >= 0 ? raw : Ring(raw.rbegin(), raw.rend());
}

// ms-west.ts:132
struct Frame {
  EdgeAt e; double D;
  double d(const P2& p) const { return -((p.x - e.a.x) * e.nx + (p.z - e.a.z) * e.nz); }
  double s(const P2& p) const { return (p.x - e.a.x) * e.tx + (p.z - e.a.z) * e.tz; }
  P2 at(double su, double dv) const { return {e.a.x + e.tx * su - e.nx * dv, e.a.z + e.tz * su - e.nz * dv}; }
};
inline Frame frameOf(const Ring& ring) {
  Frame f{edgeAt(ring, longestEdge(ring)), 0};
  double D = -INFINITY;
  for (const P2& p : ring) D = jsMax(D, f.d(p));
  f.D = D;
  return f;
}

// ms-west.ts:146
inline void ribbon(MeshBuilder& out, const std::vector<P2>& line, double half, double y0, double y1, const Rgb& c, double tag) {
  const int n = (int)line.size();
  std::vector<P2> N;
  for (int i = 0; i < n; i++) {
    const P2 a = line[std::max(0, i - 1)];
    const P2 b = line[std::min(n - 1, i + 1)];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    N.push_back({(b.z - a.z) / L, -(b.x - a.x) / L});
  }
  auto off = [&](int i, double k) -> P2 { return {line[i].x + N[i].x * half * k, line[i].z + N[i].z * half * k}; };
  for (int i = 0; i < n - 1; i++) {
    for (double k : {1.0, -1.0}) {
      const P2 a = off(i, k);
      const P2 b = off(i + 1, k);
      out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {N[i].x * k, 0, N[i].z * k}, UVQ, c, tag);
    }
    const P2 p = off(i, 1);
    const P2 q = off(i, -1);
    const P2 r = off(i + 1, -1);
    const P2 s = off(i + 1, 1);
    out.quad({{{p.x, y1, p.z}, {s.x, y1, s.z}, {r.x, y1, r.z}, {q.x, y1, q.z}}}, {0, 1, 0}, UVQ, c, tag);
  }
  const int ends[2] = {0, n - 1};
  const double sgs[2] = {-1, 1};
  for (int e = 0; e < 2; e++) {
    const int i = ends[e];
    const double sg = sgs[e];
    const P2 p = off(i, 1);
    const P2 q = off(i, -1);
    const P2 t{N[i].z * sg, -N[i].x * sg};
    out.quad({{{p.x, y0, p.z}, {q.x, y0, q.z}, {q.x, y1, q.z}, {p.x, y1, p.z}}}, {t.x, 0, t.z}, UVQ, c, tag);
  }
}

// ms-west.ts:179
inline Ring circle(const P2& at, double r, int n, double phase = 0) {
  Ring res;
  for (int k = 0; k < n; k++) {
    const double a = phase + ((double)k / n) * M_PI * 2;
    res.push_back({at.x + jsCos(a) * r, at.z + jsSin(a) * r});
  }
  return res;
}

// ms-west.ts:187
inline void frustum(MeshBuilder& out, const P2& at, double y0, double y1, double r0, double r1, const Rgb& c, double tag, int n = 32) {
  const Ring a = circle(at, r0, n);
  const Ring b = circle(at, r1, n);
  const double dy = y1 - y0;
  const double dr = r1 - r0;
  const double nl = jsOr1(jsHypot({dy, dr}));
  for (int i = 0; i < n; i++) {
    const int j = (i + 1) % n;
    const double th = ((i + 0.5) / n) * M_PI * 2;
    out.quad({{{a[i].x, y0, a[i].z}, {a[j].x, y0, a[j].z}, {b[j].x, y1, b[j].z}, {b[i].x, y1, b[i].z}}},
             {(jsCos(th) * dy) / nl, -dr / nl, (jsSin(th) * dy) / nl}, UVQ, c, tag);
  }
}

// ms-west.ts:206
inline void mullions(MeshBuilder& out, const P2& at, double r0, double r1, double y0, double y1, int n, const Rgb& c) {
  const double dy = y1 - y0;
  const double dr = r1 - r0;
  const double nl = jsOr1(jsHypot({dy, dr}));
  const double ox = (dy / nl) * 0.05;
  const double oy = (-dr / nl) * 0.05;
  const double w = 0.11;
  for (int k = 0; k < n; k++) {
    const double a = ((double)k / n) * M_PI * 2;
    auto P = [&](double r, double y, double sg) -> V3 {
      return {at.x + jsCos(a) * (r + ox) - jsSin(a) * w * sg, y + oy, at.z + jsSin(a) * (r + ox) + jsCos(a) * w * sg};
    };
    out.quad({{P(r0, y0, -1), P(r0, y0, 1), P(r1, y1, 1), P(r1, y1, -1)}}, {jsCos(a) * (dy / nl), -dr / nl, jsSin(a) * (dy / nl)}, UVQ, c, CONC());
  }
}

// ms-west.ts:233
inline void childrensCreativityMuseum(MeshBuilder& out, const Fit& fit) {
  const Ring ring = planRing(fit);
  const Frame f = frameOf(ring);
  const double G = LEVELS.garden;
  const double TERRACE = LEVELS.upper;
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 0.6) continue;
    boxAlong(out, e.mid.x + e.nx * 0.12, G / 2, e.mid.z + e.nz * 0.12, e.L / 2 + 0.2, G / 2, 0.3, e.heading, PALE_DK, CONC());
  }
  capPolygon(out, ring, G, PALE_STONE, STONE(), 4);

  Ring far;
  for (const P2& p : ring) if (f.d(p) > f.D * 0.72) far.push_back(p);
  P2 cone;
  double coneR;
  if (far.size() >= 3) {
    double tx = 0, tz = 0;
    for (const P2& p : far) tx = tx + p.x;
    for (const P2& p : far) tz = tz + p.z;
    cone = {tx / far.size(), tz / far.size()};
    double t = 0;
    for (const P2& p : far) t = t + jsHypot({p.x - cone.x, p.z - cone.z});
    coneR = jsMax(6, t / far.size());
  } else {
    cone = f.at(f.e.L / 2, f.D * 0.85);
    coneR = 10;
  }

  Ring mid;
  for (const P2& p : ring) if (f.d(p) > f.D * 0.22 && f.d(p) < f.D * 0.72) mid.push_back(p);
  double sHi = -INFINITY, sLo = INFINITY;
  for (const P2& p : ring) sHi = jsMax(sHi, f.s(p));
  for (const P2& p : ring) sLo = jsMin(sLo, f.s(p));
  double inHi = 0, inLo = 0;
  if (!mid.empty()) {
    inHi = -INFINITY; inLo = -INFINITY;
    for (const P2& p : mid) inHi = jsMax(inHi, sHi - f.s(p));
    for (const P2& p : mid) inLo = jsMax(inLo, f.s(p) - sLo);
  }
  const double side = inHi > inLo ? 1 : -1;
  const double dMidA = f.D * 0.17;
  const double dMidB = f.D * 0.70;

  const double HALF = 6.5;
  const int STEPS = 22;
  std::vector<double> raw;
  for (int k = 0; k <= STEPS; k++) {
    const double d = dMidA + ((dMidB - dMidA) * k) / STEPS;
    bool any = false;
    double face = 0;
    double best = side > 0 ? -INFINITY : INFINITY;
    for (const P2& p : ring) {
      if (std::fabs(f.d(p) - d) < (dMidB - dMidA) / STEPS + 3.5) {
        any = true;
        best = side > 0 ? jsMax(best, f.s(p)) : jsMin(best, f.s(p));
      }
    }
    face = any ? best : (side > 0 ? sHi : sLo);
    const double want = face - side * HALF;
    raw.push_back(raw.empty() ? want : jsMax(raw.back() - 2.5, jsMin(raw.back() + 2.5, want)));
  }
  std::vector<P2> line;
  for (int k = 0; k < (int)raw.size(); k++) {
    double t = 0;
    double n = 0;
    for (int j = std::max(0, k - 2); j <= std::min((int)raw.size() - 1, k + 2); j++) { t += raw[j]; n++; }
    line.push_back(f.at(t / n, dMidA + ((dMidB - dMidA) * k) / STEPS));
  }
  const double sInner = raw[(size_t)std::floor(raw.size() / 2.0)] + side * HALF;
  ribbon(out, line, HALF - 0.45, G, G + 3.8, DARK_GLASS, METAL());
  ribbon(out, line, HALF, G + 3.8, G + 6.4, ORANGE, CONC());
  ribbon(out, line, HALF + 0.15, G + 6.4, TERRACE, PALE_STONE, CONC());
  ribbon(out, line, HALF - 0.3, TERRACE, TERRACE + 0.9, PALE_DK, CONC());
  {
    std::vector<P2> inner;
    bool hasPrev = false;
    P2 prev{0, 0};
    for (int i = 0; i < (int)line.size(); i++) {
      const P2 a0 = line[std::max(0, i - 1)];
      const P2 b0 = line[std::min((int)line.size() - 1, i + 1)];
      const double L = jsOr1(jsHypot({b0.x - a0.x, b0.z - a0.z}));
      double nx = (b0.z - a0.z) / L;
      double nz = -(b0.x - a0.x) / L;
      if (hasPrev) { if (nx * prev.x + nz * prev.z < 0) { nx = -nx; nz = -nz; } }
      else if ((f.s({line[i].x + nx, line[i].z + nz}) - f.s(line[i])) * side < 0) { nx = -nx; nz = -nz; }
      prev = {nx, nz}; hasPrev = true;
      inner.push_back({line[i].x + nx * (HALF - 0.6), line[i].z + nz * (HALF - 0.6)});
    }
    std::vector<P2> sl;
    if (inner.size() > 4) sl.assign(inner.begin() + 2, inner.end() - 2);  // inner.slice(2, -2)
    sf_pier39_ts::RailOpts ro; ro.kind = "posts"; ro.colour = RAIL_DARK; ro.height = 1.05;
    sf_pier39_ts::railing(out, sl, TERRACE + 0.9, ro);
  }
  for (int k = 0; k < (int)line.size() - 1; k++) {
    const P2 a = line[k];
    const P2 b = line[k + 1];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    const double nx = (b.z - a.z) / L;
    const double nz = -(b.x - a.x) / L;
    for (double sg : {1.0, -1.0}) {
      box(out, (a.x + b.x) / 2 + nx * sg * (HALF - 0.4), G + 1.7, (a.z + b.z) / 2 + nz * sg * (HALF - 0.4), 0.08, 1.6, 0.08, MULLION, CONC());
    }
  }

  const double CONE_H = 13;
  const double rBase = coneR * 0.86;
  const double rTop = coneR * 1.18;
  const double drum = G + 5.2;
  const double rDrum = rBase + ((rTop - rBase) * (drum - G)) / CONE_H;
  frustum(out, cone, G, drum, rBase, rDrum, DARK_GLASS, METAL());
  mullions(out, cone, rBase, rDrum, G + 0.2, drum, 40, MULLION);
  frustum(out, cone, drum, G + CONE_H, rDrum, rTop, CONE_DARK, CONC());
  frustum(out, cone, drum - 0.35, drum + 0.35, rDrum + 0.25, rDrum + 0.3, CONE_RIM, CONC());
  capPolygon(out, circle(cone, rTop, 32), G + CONE_H, CONE_DARK, CONC(), 6);
  frustum(out, cone, G + CONE_H, G + CONE_H + 1.1, rTop * 0.26, rTop * 0.22, PALE_STONE, CONC(), 20);
  capPolygon(out, circle(cone, rTop * 0.22, 20), G + CONE_H + 1.1, PALE_STONE, CONC(), 2);

  const double plazaR = jsMin(10, f.e.L * 0.30);
  const P2 pc = f.at(sInner + side * (plazaR - 1.5), (dMidA + dMidB) / 2);
  const double PLAZA = G - 1.5;
  capPolygon(out, circle(pc, plazaR, 40), PLAZA, PLAZA_PINK, STONE(), 3);
  {
    ArcStairOpts ao; ao.anchor = "bottom"; ao.climb = "out"; ao.riser = 0.15; ao.colour = PALE_STONE; ao.treadColour = PALE_STONE;
    arcStair(out, pc, plazaR, PLAZA, G, ao);
  }
  {
    const Ring island = circle({pc.x - f.e.tx * plazaR * 0.55 - f.e.nx * plazaR * 0.5, pc.z - f.e.tz * plazaR * 0.55 - f.e.nz * plazaR * 0.5}, 2.8, 14);
    boxAlong(out, island[0].x, PLAZA + 0.2, island[0].z, 0.01, 0.2, 0.01, 0, PALE_STONE, CONC());
    capPolygon(out, island, PLAZA + 0.45, {0.45, 0.48, 0.34}, 0, 2);
    { DeckReq d; d.ring = island; d.y = PLAZA + 0.45; out.decks.push_back(d); }  // ms-west.ts:383
  }
  {
    const double th = jsAtan2(cone.z - pc.z, cone.x - pc.x) / (M_PI * 2);
    ArcStairOpts ao; ao.from = th - 0.13; ao.to = th + 0.13; ao.anchor = "bottom"; ao.climb = "out"; ao.riser = 0.16; ao.run = 14;
    ao.rail = "both"; ao.railKind = "solid"; ao.colour = PALE_STONE; ao.treadColour = PALE_STONE;
    arcStair(out, pc, plazaR + 0.6, PLAZA, LEVELS.wall, ao);
  }
  {
    const double tw = (sHi - sLo) * 0.42;
    const P2 tc = f.at((sHi + sLo) / 2 + (side > 0 ? -1 : 1) * (sHi - sLo) * 0.14, f.D * 0.115);
    const double h = headAlong(f.e.tx, f.e.tz);
    boxAlong(out, tc.x, G + 4.1, tc.z, tw / 2, 4.1, f.D * 0.10, h, PALE_STONE, CONC());
    boxAlong(out, tc.x, G + 3.1, tc.z, tw / 2 + 0.25, 1.6, f.D * 0.10 + 0.25, h, ORANGE, CONC());
    const int COURSES = 7;
    const double rise = 2.6;
    for (int k = 0; k < COURSES; k++) {
      const double u0 = -1 + (2.0 * k) / COURSES;
      const double u1 = -1 + (2.0 * (k + 1)) / COURSES;
      auto y = [&](double u) -> double { return G + 8.2 + rise * std::sqrt(jsMax(0, 1 - u * u)); };
      auto P = [&](double u, double v) -> V3 {
        const P2 p{tc.x + f.e.tx * (u * tw * 0.5) - f.e.nx * (v * f.D * 0.10), tc.z + f.e.tz * (u * tw * 0.5) - f.e.nz * (v * f.D * 0.10)};
        return {p.x, y(u), p.z};
      };
      out.quad({{P(u0, -1), P(u1, -1), P(u1, 1), P(u0, 1)}}, {(u0 + u1) * 0.3, 1, 0}, UVQ, ROOF_DARK, METAL());
    }
  }
  {
    const EdgeAt e = f.e;
    StairOpts so; so.from = 0.30; so.to = 0.58; so.anchor = "top"; so.splay = 0.35; so.rail = "both"; so.railKind = "solid"; so.colour = PALE_STONE; so.treadColour = PALE_STONE;
    stair(out, e.a, e.b, G, G + 2.2, so);
  }
}

// ms-west.ts:419
inline void leRoyKingCarousel(MeshBuilder& out, const Fit& fit) {
  const Ring ring = planRing(fit);
  double sx = 0, sz = 0;
  for (const P2& p : ring) sx = sx + p.x;
  for (const P2& p : ring) sz = sz + p.z;
  const P2 c{sx / ring.size(), sz / ring.size()};
  double rs = 0;
  for (const P2& p : ring) rs = rs + jsHypot({p.x - c.x, p.z - c.z});
  const double R = rs / ring.size();
  const double S = LEVELS.street;
  const double PLINTH_H = 1.2;
  const double DRUM_H = 3.6;
  {
    ArcStairOpts ao; ao.anchor = "top"; ao.climb = "out"; ao.riser = 0.15; ao.colour = PALE_STONE; ao.treadColour = PALE_STONE;
    arcStair(out, c, R + 0.4, S, S + PLINTH_H, ao);
  }
  capPolygon(out, circle(c, R + 0.4, 36), S + PLINTH_H, PALE_STONE, STONE(), 4);
  const double rD = R * 0.92;
  frustum(out, c, S + PLINTH_H, S + PLINTH_H + DRUM_H * 0.72, rD, rD, DARK_GLASS, METAL(), 36);
  mullions(out, c, rD, rD, S + PLINTH_H, S + PLINTH_H + DRUM_H * 0.72, 36, CREAM);
  frustum(out, c, S + PLINTH_H + DRUM_H * 0.72, S + PLINTH_H + DRUM_H, rD + 0.25, rD + 0.25, BAND_RED, CONC(), 36);
  frustum(out, c, S + PLINTH_H + DRUM_H, S + PLINTH_H + DRUM_H + 0.5, rD + 0.55, rD + 0.35, CREAM, CONC(), 36);
  capPolygon(out, circle(c, rD + 0.35, 36), S + PLINTH_H + DRUM_H + 0.5, CREAM, CONC(), 3);
  const double y0 = S + PLINTH_H + DRUM_H + 0.5;
  const double rDome = rD + 0.1;
  const double RISE = 3.4;
  const int N = 36;
  const int COURSES = 6;
  auto yAt = [&](double k) -> double { return y0 + RISE * jsSin((k / COURSES) * (M_PI / 2)); };
  auto rAt = [&](double k) -> double { return rDome * jsCos((k / COURSES) * (M_PI / 2)); };
  for (int k = 0; k < COURSES; k++) {
    const Ring a = circle(c, rAt(k), N);
    const Ring b = circle(c, rAt(k + 1), N);
    const double ya = yAt(k);
    const double yb = yAt(k + 1);
    for (int i = 0; i < N; i++) {
      const int j = (i + 1) % N;
      const double th = ((i + 0.5) / N) * M_PI * 2;
      out.quad({{{a[i].x, ya, a[i].z}, {a[j].x, ya, a[j].z}, {b[j].x, yb, b[j].z}, {b[i].x, yb, b[i].z}}},
               {jsCos(th) * 0.6, 0.6, jsSin(th) * 0.6}, UVQ, DOME_GLASS, METAL());
    }
  }
  for (int m = 0; m < 24; m++) {
    const double a = ((double)m / 24) * M_PI * 2;
    const double w = 0.13;
    for (int k = 0; k < COURSES; k++) {
      auto P = [&](double kk, double sg) -> V3 {
        const double r = rAt(kk);
        const double y = yAt(kk);
        const double th = (kk / COURSES) * (M_PI / 2);
        const double nr = jsCos(th) * (RISE / rDome);
        const double ny = jsSin(th);
        const double nl = jsOr1(jsHypot({nr, ny}));
        return {c.x + jsCos(a) * (r + (nr / nl) * 0.07) - jsSin(a) * w * sg, y + (ny / nl) * 0.07, c.z + jsSin(a) * (r + (nr / nl) * 0.07) + jsCos(a) * w * sg};
      };
      out.quad({{P(k, -1), P(k, 1), P(k + 1, 1), P(k + 1, -1)}}, {jsCos(a) * 0.5, 0.8, jsSin(a) * 0.5}, UVQ, DOME_RIB, METAL());
    }
  }
  capPolygon(out, circle(c, rAt(COURSES - 1), N), yAt(COURSES - 1) + 0.02, CREAM, CONC(), 2);
  box(out, c.x, y0 + RISE + 0.7, c.z, 0.16, 0.8, 0.16, CREAM, CONC());
}

struct Wing { double s0, s1, d0, d1, h; };

// ms-west.ts:500
inline void southOfMarketChildCare(MeshBuilder& out, const Fit& fit) {
  const Ring ring = planRing(fit);
  const Frame f = frameOf(ring);
  const double G = LEVELS.garden;
  double sLo = INFINITY, sHi = -INFINITY;
  for (const P2& p : ring) sLo = jsMin(sLo, f.s(p));
  for (const P2& p : ring) sHi = jsMax(sHi, f.s(p));
  const double W = sHi - sLo;
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 0.8) continue;
    boxAlong(out, e.mid.x + e.nx * 0.1, G / 2, e.mid.z + e.nz * 0.1, e.L / 2 + 0.2, G / 2, 0.25, e.heading, PLINTH, CONC());
  }
  capPolygon(out, ring, G, BOARD_CONC, CONC(), 4);
  const Wing WINGS[4] = {{0.02, 0.30, 0.30, 0.94, 4.6}, {0.26, 0.56, 0.12, 0.78, 6.8}, {0.52, 0.80, 0.26, 0.92, 4.6}, {0.76, 0.98, 0.10, 0.74, 6.8}};
  for (const Wing& w : WINGS) {
    auto su = [&](double t) -> double { return sLo + W * t; };
    const P2 c = f.at((su(w.s0) + su(w.s1)) / 2, f.D * (w.d0 + w.d1) / 2);
    const double hx = (su(w.s1) - su(w.s0)) / 2;
    const double hz = (f.D * (w.d1 - w.d0)) / 2;
    const double h = headAlong(f.e.tx, f.e.tz);
    boxAlong(out, c.x, G + w.h / 2, c.z, hx, w.h / 2, hz, h, BOARD_CONC, CONC());
    const Ring rc = {f.at(su(w.s0), f.D * w.d0), f.at(su(w.s1), f.D * w.d0), f.at(su(w.s1), f.D * w.d1), f.at(su(w.s0), f.D * w.d1)};
    capPolygon(out, rc, G + w.h + 0.5, SILVER, METAL(), 4);
    const double ribs = jsMax(6, jsRound((hx * 2) / 1.4));
    for (int k = 0; k < ribs; k++) {
      const double t = su(w.s0) + ((su(w.s1) - su(w.s0)) * (k + 0.5)) / ribs;
      const P2 p = f.at(t, (f.D * (w.d0 + w.d1)) / 2);
      boxAlong(out, p.x, G + w.h + 0.6, p.z, hz - 0.2, 0.09, 0.1, headAlong(-f.e.nx, -f.e.nz), SILVER_DK, METAL());
    }
    for (double dEdge : {w.d0, w.d1}) {
      const int segs = 8;
      for (int k = 0; k < segs; k++) {
        const double t0 = su(w.s0) + ((su(w.s1) - su(w.s0)) * k) / segs;
        const double t1 = su(w.s0) + ((su(w.s1) - su(w.s0)) * (k + 1)) / segs;
        const double bulge = 0.45 * jsSin(((k + 0.5) / segs) * M_PI * 2);
        const P2 p = f.at((t0 + t1) / 2, f.D * dEdge + (dEdge > 0.5 ? bulge : -bulge));
        boxAlong(out, p.x, G + w.h + 0.75, p.z, (t1 - t0) / 2, 0.35, 0.3, headAlong(f.e.tx, f.e.tz), SILVER, METAL());
      }
    }
    for (double t : {0.35, 0.68}) {
      const P2 p = f.at(su(w.s0) + (su(w.s1) - su(w.s0)) * t, f.D * (w.d0 + (w.d1 - w.d0) * 0.45));
      frustum(out, p, G + w.h + 0.5, G + w.h + 1.9, 2.1, 1.8, PALE_STONE, CONC(), 16);
      capPolygon(out, circle(p, 1.8, 16), G + w.h + 1.9, CREAM, CONC(), 2);
    }
  }
  {
    const EdgeAt e = f.e;
    const int n = 9;
    for (int k = 0; k < n; k++) {
      const double t = (e.L * (k + 0.5)) / n;
      const P2 p{e.a.x + e.tx * t + e.nx * 0.35, e.a.z + e.tz * t + e.nz * 0.35};
      boxAlong(out, p.x, G + 2.4, p.z, e.L / n / 2 - 0.15, 2.4, 0.35, e.heading, BOARD_CONC, CONC());
      if (k % 3 == 1) continue;
      boxAlong(out, p.x + e.nx * 0.78, G + 2.6, p.z + e.nz * 0.78, e.L / n / 2 - 0.9, 1.5, 0.1, e.heading, MURAL[k % 5], CONC());
    }
  }
  {
    const EdgeAt e = f.e;
    const P2 a{e.a.x + e.nx * 1.0, e.a.z + e.nz * 1.0};
    const P2 b{e.b.x + e.nx * 1.0, e.b.z + e.nz * 1.0};
    StairOpts s1; s1.anchor = "top"; s1.preset = "terrace"; s1.to = 0.42; s1.colour = PLINTH;
    stair(out, a, b, LEVELS.street, G, s1);
    StairOpts s2; s2.anchor = "top"; s2.preset = "terrace"; s2.from = 0.58; s2.colour = PLINTH;
    stair(out, a, b, LEVELS.street, G, s2);
    StairOpts s3; s3.anchor = "top"; s3.from = 0.43; s3.to = 0.57; s3.rail = "both"; s3.railKind = "solid"; s3.colour = PALE_STONE; s3.treadColour = PALE_STONE;
    stair(out, a, b, LEVELS.street, G, s3);
  }
}

}  // namespace ms_west_ts

inline bool hasMsWest(const std::string& k) { return k == "childrensCreativityMuseum" || k == "leRoyKingCarousel" || k == "southOfMarketChildCare"; }
inline bool buildMsWest(const std::string& k, MeshBuilder& out, const Fit& fit) {
  using namespace ms_west_ts;
  if (k == "childrensCreativityMuseum") childrensCreativityMuseum(out, fit);
  else if (k == "leRoyKingCarousel") leRoyKingCarousel(out, fit);
  else if (k == "southOfMarketChildCare") southOfMarketChildCare(out, fit);
  else return false;
  return true;
}

}  // namespace lmt10
}  // namespace geo
