// lmT2: sf/civic/nema.ts (nemaTower = nemaNorth | nemaSouth by height, nemaPodium, properHotel). Line-by-line; `// nema.ts:N` tags.
// The sign() calls (signs side channel) are documented no-ops.
#pragma once
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include "sf_lmt2_common.hpp"
#include "js_atrig.hpp"
#include "js_tan.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt2 {
namespace nema_ts {

using V3 = geo::V3;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};  // nema.ts:29
inline double TG(const char* n) { return surfaceTag(n); }
inline double T_glass() { return surfaceTag("glass"); }
inline double T_metal() { return surfaceTag("metal"); }
inline double T_brick() { return surfaceTag("brick"); }
inline double T_terracotta() { return surfaceTag("terracotta"); }
inline double T_copper() { return surfaceTag("copper"); }
inline double T_concrete() { return surfaceTag("concrete"); }
constexpr double EMIT_ = 0.5;  // nema.ts:37

// nema.ts:42
struct Edge { int i; P2 a, b; double tx, tz, nx, nz, L; };
inline Edge edgeOf(const Ring& ring, int i) {
  const P2 a = ring[i];
  const P2 b = ring[(i + 1) % ring.size()];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return Edge{i, a, b, tx, tz, tz, -tx, L};
}
inline std::vector<Edge> edges(const Ring& ring) {
  std::vector<Edge> r;
  for (size_t i = 0; i < ring.size(); i++) r.push_back(edgeOf(ring, (int)i));
  return r;
}
// nema.ts:58
inline Edge edgeNear(const Ring& ring, double len) {
  Edge best = edgeOf(ring, 0);
  for (const Edge& e : edges(ring)) if (std::fabs(e.L - len) < std::fabs(best.L - len)) best = e;
  return best;
}
inline Edge longest(const Ring& ring) {
  const auto es = edges(ring);
  Edge m = es[0];
  for (size_t k = 1; k < es.size(); k++) if (es[k].L > m.L) m = es[k];
  return m;
}
inline P2 at(const Edge& e, double u, double o) { return {e.a.x + e.tx * u + e.nx * o, e.a.z + e.tz * u + e.nz * o}; }  // nema.ts:65

// nema.ts:68
inline void quadOn(MeshBuilder& out, const Edge& e, double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag = 0, const std::array<V2, 4>& uv = UV) {
  const P2 A = at(e, u0, o);
  const P2 B = at(e, u1, o);
  out.quad({{{A.x, y0, A.z}, {B.x, y0, B.z}, {B.x, y1, B.z}, {A.x, y1, A.z}}}, {e.nx, 0, e.nz}, uv, c, tag);
}
// nema.ts:75
inline void slab(MeshBuilder& out, const Edge& e, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = 0, bool bottom = true) {
  auto P = [&](double u, double o, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
  out.quad({{P(u0, o1, y0), P(u1, o1, y0), P(u1, o1, y1), P(u0, o1, y1)}}, {e.nx, 0, e.nz}, UV, c, tag);
  out.quad({{P(u0, o0, y0), P(u0, o1, y0), P(u0, o1, y1), P(u0, o0, y1)}}, {-e.tx, 0, -e.tz}, UV, c, tag);
  out.quad({{P(u1, o1, y0), P(u1, o0, y0), P(u1, o0, y1), P(u1, o1, y1)}}, {e.tx, 0, e.tz}, UV, c, tag);
  out.quad({{P(u0, o0, y1), P(u0, o1, y1), P(u1, o1, y1), P(u1, o0, y1)}}, {0, 1, 0}, UV, c, tag);
  if (bottom) out.quad({{P(u0, o1, y0), P(u0, o0, y0), P(u1, o0, y0), P(u1, o1, y0)}}, {0, -1, 0}, UV, c, tag);
}
// nema.ts:87
inline void faceOn(MeshBuilder& out, const Edge& e, double u0, double u1, double y0, double y1, const TowerFace& f, double o = 0.03) {
  const std::vector<int> only = {0};
  faceBand(out, Ring{at(e, u0, o), at(e, u1, o), at(e, u1, o - 1), at(e, u0, o - 1)}, y0, y1, f, &only);
}
// nema.ts:91
inline void ledge(MeshBuilder& out, const Ring& ring, double y, double h, double depth, const Rgb& c, double tag) {
  for (const Edge& e : edges(ring)) {
    auto ext = [&](const Edge& k) -> double {
      const Edge n = edgeOf(ring, (k.i + 1) % ring.size());
      const double turn = jsAcos(jsMax(-1, jsMin(1, k.tx * n.tx + k.tz * n.tz)));
      return depth * jsTan(turn / 2);
    };
    const Edge p = edgeOf(ring, (e.i - 1 + (int)ring.size()) % ring.size());
    const double e0 = ext(p);
    const double e1 = ext(e);
    auto P = [&](double u, double o, double yy) -> V3 { const P2 q = at(e, u, o); return {q.x, yy, q.z}; };
    out.quad({{P(-e0, depth, y), P(e.L + e1, depth, y), P(e.L + e1, depth, y + h), P(-e0, depth, y + h)}}, {e.nx, 0, e.nz}, UV, c, tag);
    out.quad({{P(0, 0, y + h), P(e.L, 0, y + h), P(e.L + e1, depth, y + h), P(-e0, depth, y + h)}}, {0, 1, 0}, UV, c, tag);
    out.quad({{P(0, 0, y), P(-e0, depth, y), P(e.L + e1, depth, y), P(e.L, 0, y)}}, {0, -1, 0}, UV, c, tag);
  }
}
// nema.ts:112
inline double hash(double a, double b, double s = 0) {
  const double v = jsSin(a * 127.1 + b * 311.7 + s * 74.7) * 43758.5453;
  return v - std::floor(v);
}
inline P2 centroid(const Ring& ring) {  // nema.ts:116
  double x = 0, z = 0;
  for (const P2& p : ring) { x += p.x; z += p.z; }
  return {x / ring.size(), z / ring.size()};
}
// nema.ts:123
inline void slopedCap(MeshBuilder& out, const Ring& ring, const std::function<double(const P2&)>& y, const Rgb& c, double tag) {
  const P2 m = centroid(ring);
  const double ym = y(m);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    out.quad({{{m.x, ym, m.z}, {a.x, y(a), a.z}, {b.x, y(b), b.z}, {b.x, y(b), b.z}}}, {0, 1, 0}, UV, c, tag);
  }
}
struct ScatterOpts { double floor, pitch, fill; Rgb glass; double seed; };
// nema.ts:137
inline void scatterWindows(MeshBuilder& out, const Edge& e, double u0, double u1, double y0, double y1, const ScatterOpts& o) {
  const double floors = jsMax(1, jsRound((y1 - y0) / o.floor));
  const double fh = (y1 - y0) / floors;
  const double bays = jsMax(1, jsRound((u1 - u0) / o.pitch));
  const double bw = (u1 - u0) / bays;
  for (int f = 0; f < floors; f++) {
    for (int b = 0; b < bays; b++) {
      const double r = hash(b + e.i * 31, f, o.seed);
      if (r > o.fill) continue;
      const bool wide = r < o.fill * 0.3 && b < bays - 1;
      const double ua = u0 + b * bw + bw * 0.2;
      const double ub = u0 + (b + (wide ? 2 : 1)) * bw - bw * 0.2;
      const double ya = y0 + f * fh + fh * 0.25;
      const double yb = y0 + (f + 1) * fh - fh * 0.2;
      quadOn(out, e, ua, ub, ya, yb, 0.04, o.glass, T_glass());
      if (wide) b++;
    }
  }
}

inline TowerFace face(FaceKind k, const char* material, const Rgb& wall) { TowerFace f; f.kind = k; f.material = material; f.wall = wall; return f; }
inline TowerFace curtainFace(const char* material, const Rgb& wall, const Rgb& glass, double pitch, double floor) {
  TowerFace f = face(FaceKind::curtain, material, wall); f.glass = glass; f.pitch = pitch; f.floor = floor; return f;
}
inline TowerFace punchedFace(const char* material, const Rgb& wall, const Rgb& glass, double pitch, double solid, double floor, bool arched = false) {
  TowerFace f = face(FaceKind::punched, material, wall); f.glass = glass; f.pitch = pitch; f.solid = solid; f.floor = floor; f.arched = arched; return f;
}

inline const Rgb NEMA_GLASS = {0.27, 0.4, 0.46}, NEMA_MULLION = {0.1, 0.12, 0.13}, NEMA_PANEL = {0.075, 0.08, 0.09}, NEMA_SPANDREL = {0.07, 0.08, 0.09};
inline const Rgb LOBBY_GLASS = {0.16, 0.2, 0.22}, NEMA_WINDOW = {0.34, 0.42, 0.48};  // nema.ts:155-160

// nema.ts:163
inline void nemaNorth(MeshBuilder& out, const Fit& fit) {
  const double H = (fit.height > 70 && fit.height < 140) ? fit.height : 106;
  const Ring base = towerRing(fit);
  const Edge front = edgeNear(base, 21.7).L > 12 ? edgeNear(base, 21.7) : longest(base);
  const Edge prev = edgeOf(base, (front.i - 1 + (int)base.size()) % base.size());
  const Edge nf = prev.L > 8 ? prev : front;
  const double nu0 = nf.L / 2 - 2.5;
  const double nu1 = nf.L / 2 + 2.5;
  const double depth = 1.6;
  Ring ring = base;
  {
    const Ring ins = {at(nf, nu0, 0), at(nf, nu0, -depth), at(nf, nu1, -depth), at(nf, nu1, 0)};
    ring.insert(ring.begin() + (nf.i + 1), ins.begin(), ins.end());
  }
  const double lobby = 6;
  const double fall = 12;
  const P2 hi = front.b;
  double far = 0;
  for (const P2& p : ring) far = jsMax(far, jsHypot({p.x - hi.x, p.z - hi.z}));
  auto yTop = [&](const P2& p) -> double { return H - fall * (jsHypot({p.x - hi.x, p.z - hi.z}) / far); };
  const double low = H - fall;
  faceBand(out, ring, 0, lobby, curtainFace("metal", NEMA_MULLION, LOBBY_GLASS, 3, lobby));
  const double floors = jsRound((H - lobby) / 2.9);
  const double fh = (H - lobby) / floors;
  const int notchBack = (nf.i + 2) % ring.size();
  auto curtain = [&](const Rgb& g) { return curtainFace("metal", NEMA_MULLION, g, 1.6, fh); };
  for (const Edge& e : edges(ring)) {
    const double ya = yTop(e.a);
    const double yb = yTop(e.b);
    const double top = lobby + std::floor((jsMin(ya, yb) - lobby) / fh) * fh;
    { const std::vector<int> only = {e.i};
      faceBand(out, ring, lobby, top, curtain(e.i == notchBack ? Rgb{0.13, 0.19, 0.22} : NEMA_GLASS), &only); }
    const double rooms = jsMax(1, jsRound(e.L / 1.6));
    out.quad({{{e.a.x, top, e.a.z}, {e.b.x, top, e.b.z}, {e.b.x, yb, e.b.z}, {e.a.x, ya, e.a.z}}}, {e.nx, 0, e.nz},
             {{{0, 0}, {rooms, 0}, {rooms, (yb - top) / fh}, {0, (ya - top) / fh}}}, NEMA_GLASS, T_glass());
    auto yAt = [&](double u) -> double { return ya + ((yb - ya) * u) / e.L; };
    for (double y = top + fh; y < jsMax(ya, yb) - 0.3; y += fh) {
      double u0 = 0;
      double u1 = e.L;
      if (ya < y) u0 = (e.L * (y - ya)) / (yb - ya);
      if (yb < y) u1 = (e.L * (y - ya)) / (yb - ya);
      if (u1 - u0 > 0.3) quadOn(out, e, u0, u1, y - 0.08, y + 0.08, 0.03, NEMA_MULLION, T_metal());
    }
    for (int k = 1; k < rooms; k++) {
      const double u = (k * e.L) / rooms;
      if (yAt(u) - top > 0.4) quadOn(out, e, u - 0.05, u + 0.05, top, yAt(u) - 0.3, 0.03, NEMA_MULLION, T_metal());
    }
    auto P = [&](double u, double o, double dy) -> V3 { const P2 q = at(e, u, o); return {q.x, (u == 0 ? ya : yb) + dy, q.z}; };
    out.quad({{P(0, 0.06, -0.5), P(e.L, 0.06, -0.5), P(e.L, 0.06, 0.15), P(0, 0.06, 0.15)}}, {e.nx, 0, e.nz}, UV, NEMA_SPANDREL, T_metal());
  }
  slopedCap(out, offsetRing(ring, -0.3), [&](const P2& p) { return yTop(p) - 0.2; }, Rgb{0.12, 0.13, 0.14}, T_metal());
  for (const Edge& e : edges(ring)) {
    if (e.L < 4) continue;
    const double n = jsMax(1, jsRound(e.L / 4.5));
    for (int k = 0; k < n; k++) {
      const double u = e.L * ((k + 0.25 + hash(e.i, k, 3) * 0.5) / n);
      const double w = 0.6 + hash(e.i, k, 5) * 0.7;
      for (int r = 0; r < 2; r++) {
        const double span = (low - lobby) / 2;
        const double y0 = lobby + 3 + r * span + hash(e.i, k * 7 + r, 11) * span * 0.5;
        const double y1 = jsMin(low - 2, y0 + 10 + hash(e.i, k + r, 13) * span * 0.7);
        if (y1 - y0 < 6 || u - w / 2 < 0.4 || u + w / 2 > e.L - 0.4) continue;
        quadOn(out, e, u - w / 2, u + w / 2, y0, y1, 0.05, NEMA_SPANDREL, T_metal());
      }
    }
  }
  const Edge back = edgeOf(ring, notchBack);
  for (int f = 1; f < floors - 2; f++) {
    const double y = lobby + f * fh;
    if (y > low - 1) break;
    slab(out, back, 0, back.L, 0, depth, y - 0.25, y, Rgb{0.52, 0.54, 0.55}, T_concrete(), true);
    quadOn(out, back, 0, back.L, y, y + 1.05, depth - 0.05, Rgb{0.28, 0.36, 0.4}, T_glass());
  }
  { const double cheeks[2][2] = {{nu0 - 0.5, nu0}, {nu1, nu1 + 0.5}};
    for (const auto& c : cheeks) quadOn(out, nf, c[0], c[1], lobby, low, 0.06, NEMA_SPANDREL, T_metal()); }
  slab(out, front, 1, front.L - 1, 0, 2.2, lobby - 0.6, lobby - 0.2, Rgb{0.16, 0.17, 0.18}, T_metal());
}

// nema.ts:289
inline void nemaSouth(MeshBuilder& out, const Fit& fit) {
  const double H = (fit.height > 45 && fit.height < 100) ? fit.height : 73;
  const Ring ring = towerRing(fit);
  const double lobby = 5;
  const Edge L = longest(ring);
  faceBand(out, ring, 0, lobby, curtainFace("metal", NEMA_MULLION, LOBBY_GLASS, 3, lobby));
  faceBand(out, ring, lobby, H, face(FaceKind::blank, "metal", NEMA_PANEL));
  for (const Edge& e : edges(ring)) {
    if (e.L < 3) continue;
    scatterWindows(out, e, 0.4, e.L - 0.4, lobby + 0.5, H - 1.5, ScatterOpts{2.95, 1.9, 0.45, NEMA_WINDOW, 7});
  }
  capPolygon(out, ring, H, Rgb{0.28, 0.29, 0.3}, T_concrete());
  faceBand(out, ring, H, H + 1.2, face(FaceKind::blank, "metal", NEMA_PANEL));
  const P2 c = centroid(ring);
  const Edge e = L;
  Ring sr;
  for (int k = 0; k < 4; k++)
    sr.push_back({c.x + e.tx * (k == 0 || k == 3 ? -8 : 8) + e.nx * (k < 2 ? -4 : 4), c.z + e.tz * (k == 0 || k == 3 ? -8 : 8) + e.nz * (k < 2 ? -4 : 4)});
  double a2 = 0;
  for (int i = 0; i < 4; i++) { const P2 p = sr[i]; const P2 q = sr[(i + 1) % 4]; a2 += p.x * q.z - q.x * p.z; }
  Ring ccw = sr;
  if (!(a2 >= 0)) std::reverse(ccw.begin(), ccw.end());
  faceBand(out, ccw, H, H + 3.5, face(FaceKind::blank, "metal", Rgb{0.18, 0.19, 0.2}));
  capPolygon(out, ccw, H + 3.5, Rgb{0.22, 0.23, 0.24}, T_metal());
}

// nema.ts:323 the Proper
inline const Rgb BRICK = {0.34, 0.3, 0.26}, CREAM = {0.86, 0.8, 0.66}, CORNICE = {0.17, 0.22, 0.2}, CRESTING = {0.38, 0.56, 0.44};
inline const Rgb SHOP_FRAME = {0.08, 0.1, 0.09}, SHOP_GLASS = {0.12, 0.14, 0.15}, SASH = {0.14, 0.15, 0.17};

inline void properHotel(MeshBuilder& out, const Fit& fit) {
  const double H = (fit.height >= 25 && fit.height <= 36) ? fit.height : 30;
  const Ring ring = towerRing(fit);
  const double base = 8.4;
  const double crn = H - 1.6;
  const double archFloor = 4.4;
  const double archY = crn - 0.6 - archFloor;
  const auto es = edges(ring);
  Edge prow = es[0];
  for (size_t k = 1; k < es.size(); k++) if (es[k].L < prow.L) prow = es[k];
  std::vector<Edge> bySize;
  for (const Edge& e : es) if (e.L > 8) bySize.push_back(e);
  std::stable_sort(bySize.begin(), bySize.end(), [](const Edge& a, const Edge& b) { return a.L - b.L > 0 || (b.L - a.L < 0 && false); });
  const Edge market = bySize.size() > 1 ? bySize[1] : bySize[0];
  faceBand(out, ring, 0, base, curtainFace("metal", SHOP_FRAME, SHOP_GLASS, 3.3, base / 2));
  const TowerFace shaft = punchedFace("brick", BRICK, SASH, 3.3, 0.52, (archY - base - 0.6) / 4);
  faceBand(out, ring, base + 0.6, archY, shaft);
  faceBand(out, ring, archY, crn - 0.6, punchedFace("brick", BRICK, SASH, 3.3, 0.5, archFloor, true));
  faceBand(out, ring, crn - 0.6, crn, face(FaceKind::blank, "terracotta", CREAM));
  faceBand(out, ring, base, base + 0.6, face(FaceKind::blank, "terracotta", CREAM));
  ledge(out, ring, base + 0.45, 0.3, 0.3, CREAM, T_terracotta());
  ledge(out, ring, base + 0.6 + (archY - base - 0.6) / 4 - 0.2, 0.22, 0.12, CREAM, T_terracotta());
  ledge(out, ring, archY - 0.25, 0.25, 0.15, CREAM, T_terracotta());
  ledge(out, ring, crn, 0.5, 0.35, CORNICE, T_copper());
  ledge(out, ring, crn + 0.5, 1.1, 1.3, CORNICE, T_copper());
  capPolygon(out, ring, H, Rgb{0.36, 0.35, 0.34}, T_concrete());
  for (const Edge& e : edges(ring)) {
    if (e.L < 3) continue;
    const double nb = jsMax(1, jsRound(e.L / 1.65));
    for (int k = 0; k <= nb; k++) {
      const double u = 0.4 + ((e.L - 0.8) * k) / nb;
      slab(out, e, u - 0.15, u + 0.15, 0, 1.1, crn + 0.5 - 0.7, crn + 0.5, CORNICE, T_copper(), true);
    }
    auto P = [&](double u, double y) -> V3 { const P2 q = at(e, u, 1.15); return {q.x, y, q.z}; };
    out.quad({{P(0, H), P(e.L, H), P(e.L, H + 0.18), P(0, H + 0.18)}}, {e.nx, 0, e.nz}, UV, CRESTING, T_copper());
    const double nl = jsMax(1, jsRound(e.L / 0.9));
    for (int k = 0; k < nl; k++) {
      const double u = ((k + 0.5) * e.L) / nl;
      out.quad({{P(u - 0.22, H + 0.15), P(u + 0.22, H + 0.15), P(u, H + 0.7), P(u, H + 0.7)}}, {e.nx, 0, e.nz}, UV, CRESTING, T_copper());
    }
    const double ends[2] = {0, e.L};
    for (const double end : ends) {
      int n = 0;
      for (double y = base + 0.6; y < crn - 0.7; y += 0.62, n++) {
        const double w = (n % 2) ? 0.55 : 0.95;
        const double u0 = end == 0 ? 0 : e.L - w;
        quadOn(out, e, u0, u0 + w, y + 0.04, jsMin(crn - 0.6, y + 0.58), 0.04, CREAM, T_terracotta());
      }
    }
  }
  const bool prowAtB = jsHypot({market.b.x - prow.a.x, market.b.z - prow.a.z}) < 0.5;
  const double bu = prowAtB ? market.L - 2.2 : 2.2;
  const double cu = prowAtB ? 4 : market.L - 11;
  slab(out, market, cu, cu + 7, 0, 2.2, 4.0, 4.35, Rgb{0.1, 0.11, 0.12}, T_metal());
  const double y0 = base + 3;
  const double y1 = base + 20;
  slab(out, market, bu - 0.18, bu + 0.18, 0.3, 1.5, y0, y1, Rgb{0.08, 0.08, 0.09}, T_metal());
  for (const double s : {-1.0, 1.0}) {  // nema.ts:357
    const P2 q = at(market, bu + s * 0.2, 0.9);
    SignSpec ss; ss.type = "flat"; ss.text = "PROPER"; ss.h = 0.85; ss.face = "grotesque"; ss.weight = "normal"; ss.colour = Rgb{0.93, 0.91, 0.86}; ss.vertical = true; ss.lit = "self"; ss.tracking = 0.3;
    sign(out, ss, signPoint(q.x, (y0 + y1) / 2, q.z, jsAtan2(market.tx * s, market.tz * s)));
  }
  const double lamps[2] = {prow.L * 0.2, prow.L * 0.8};
  for (const double u : lamps) quadOn(out, prow, u - 0.1, u + 0.1, 2.6, 3.0, 0.08, Rgb{1, 0.86, 0.6}, EMIT_);
}

// nema.ts:414 nemaTower
inline void nemaTower(MeshBuilder& out, const Fit& fit) {
  const bool north = fit.height > 0 ? fit.height >= 90 : jsMax(fit.hx, fit.hz) / jsMax(1, jsMin(fit.hx, fit.hz)) < 1.5;
  if (north) nemaNorth(out, fit);
  else nemaSouth(out, fit);
}

// nema.ts:424 nemaPodium
inline void nemaPodium(MeshBuilder& out, const Fit& fit) {
  const double H = (fit.height > 15 && fit.height < 60) ? fit.height : 36;
  const Ring ring = towerRing(fit);
  const double shop = 5.5;
  const Edge L = longest(ring);
  faceBand(out, ring, 0, shop, curtainFace("metal", NEMA_MULLION, LOBBY_GLASS, 3, shop));
  faceBand(out, ring, shop, H, face(FaceKind::blank, "metal", NEMA_PANEL));
  for (const Edge& e : edges(ring)) {
    if (e.L < 3) continue;
    const double g0 = e.i == L.i ? jsMin(7, e.L * 0.2) : 0;
    const double g1 = jsMin(e.i == L.i ? 7 : 5, e.L * 0.25);
    const TowerFace glass = curtainFace("metal", NEMA_MULLION, NEMA_GLASS, 1.6, 3.1);
    if (g0) faceOn(out, e, 0.2, g0, shop, H - 0.8, glass);
    faceOn(out, e, e.L - g1, e.L - 0.2, shop, H - 0.8, glass);
    scatterWindows(out, e, g0 + 0.5, e.L - g1 - 0.5, shop + 0.6, H - 1.2, ScatterOpts{3.3, 2.1, 0.5, NEMA_WINDOW, 19});
  }
  capPolygon(out, ring, H, Rgb{0.3, 0.31, 0.32}, T_concrete());
  faceBand(out, ring, H, H + 1.1, face(FaceKind::blank, "metal", NEMA_PANEL));
  slab(out, L, 1, L.L - 1, 0, 1.8, shop - 0.5, shop - 0.2, Rgb{0.15, 0.16, 0.17}, T_metal());
}

}  // namespace nema_ts

inline bool buildNema(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "nemaTower") { nema_ts::nemaTower(out, fit); return true; }
  if (key == "nemaPodium") { nema_ts::nemaPodium(out, fit); return true; }
  if (key == "properHotel") { nema_ts::properHotel(out, fit); return true; }
  return false;
}
inline bool hasNema(const std::string& key) { return key == "nemaTower" || key == "nemaPodium" || key == "properHotel"; }

}  // namespace lmt2
}  // namespace geo
