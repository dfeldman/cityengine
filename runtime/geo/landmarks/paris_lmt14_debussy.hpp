// lmT14: paris/debussy/blocks.ts (debussyBlob, montherlantGym). `// blocks.ts:N` tags. Names in geo::lmt14. signText fills MeshBuilder::signs.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "signage.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "../js_atrig.hpp"
#include "js_atrig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "../earcut.hpp"

namespace geo {
namespace lmt14 {
namespace debussy_ts {
// blocks.ts:25
inline const double STUCCO = surfaceTag("stucco"), GLASS = surfaceTag("glass"), METAL = surfaceTag("metal"), CONCRETE = surfaceTag("concrete");
struct Win { double w, h, sill, pitch, jitter, skip, closed, frame, rail; };
struct Colours { Rgb wall, soffit, frame, glass, shutter, seam, rail, lobby, lobbyGlass, column, roof, plant; };
// blocks.ts:29 the apartments
constexpr double pilotis = 3.4, slab = 0.45, floorH = 3.0, parapet = 0.9, lip = 0.14, lipH = 0.22, step = 1.0, colInset = 0.7, colPitch = 6.5, colR = 0.15;
constexpr int floors = 5, smooth = 2;
constexpr double lobbyInset = 4.5, lobbyGlass = 0.55, corePer = 38, coreW = 5.5, coreD = 3.2;
constexpr int plantN = 3;
constexpr Win WIN = {1.3, 2.2, 0.4, 3.3, 0.9, 0.1, 0.3, 0.07, 0.95};
constexpr double STACK_W = 0.14, STACK_D = 0.32;
inline Colours colours() {
  return Colours{hex("#eeeeea"), hex("#e2e2dd"), hex("#f4f4f1"), hex("#3c4348"), hex("#dcdfdf"), hex("#c9cbc8"), hex("#55595c"), hex("#8a8c8a"), hex("#2f3538"), hex("#f0efe9"), hex("#5e6446"), hex("#9a9c98")};
}
// blocks.ts:57 the gymnase
constexpr double G_height = 10.5, G_fascia = 2.8, G_fasciaOut = 0.55, G_rib = 0.42, G_ribW = 0.2, G_ribD = 0.06, G_panel = 6.2, G_corr = 0.3;

// blocks.ts:73
inline double signedArea(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i]; const P2 q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  return a / 2;
}
// blocks.ts:80
inline Ring ccw(const Ring& r) { return signedArea(r) >= 0 ? r : Ring(r.rbegin(), r.rend()); }
// blocks.ts:82
inline Ring chaikin(const Ring& r, int passes) {
  Ring out = r;
  for (int k = 0; k < passes; k++) {
    Ring n;
    for (size_t i = 0; i < out.size(); i++) {
      const P2 a = out[i];
      const P2 b = out[(i + 1) % out.size()];
      n.push_back(P2{a.x * 0.75 + b.x * 0.25, a.z * 0.75 + b.z * 0.25});
      n.push_back(P2{a.x * 0.25 + b.x * 0.75, a.z * 0.25 + b.z * 0.75});
    }
    out = n;
  }
  return out;
}
// blocks.ts:97
inline Ring resample(const Ring& r, double stp) {
  double per = 0;
  for (size_t i = 0; i < r.size(); i++) per += jsHypot({r[(i + 1) % r.size()].x - r[i].x, r[(i + 1) % r.size()].z - r[i].z});
  const double n = jsMax(8, jsRound(per / stp));
  const double ds = per / n;
  Ring out;
  size_t i = 0;
  double acc = 0;
  for (int k = 0; k < (int)n; k++) {
    const double want = k * ds;
    for (;;) {
      const P2 a = r[i % r.size()];
      const P2 b = r[(i + 1) % r.size()];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (acc + L >= want || (double)i > (double)r.size() * 2) {
        const double t = L > 0 ? (want - acc) / L : 0;
        out.push_back(P2{a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t});
        break;
      }
      acc += L;
      i++;
    }
  }
  return out;
}
struct WalkPt { P2 p; double tx, tz, nx, nz; };
// blocks.ts:124 a walk along the ring by arc length
struct Walker {
  const Ring* r; std::vector<double> cum; double per;
  explicit Walker(const Ring& ring) : r(&ring) {
    cum.push_back(0);
    for (size_t i = 0; i < ring.size(); i++) cum.push_back(cum[i] + jsHypot({ring[(i + 1) % ring.size()].x - ring[i].x, ring[(i + 1) % ring.size()].z - ring[i].z}));
    per = cum[ring.size()];
  }
  WalkPt at(double s) const {
    s = std::fmod(std::fmod(s, per) + per, per);
    int lo = 0;
    int hi = (int)r->size() - 1;
    while (lo < hi) { const int m = (lo + hi + 1) >> 1; if (cum[m] <= s) lo = m; else hi = m - 1; }
    const P2 a = (*r)[lo];
    const P2 b = (*r)[(lo + 1) % r->size()];
    const double L = jsOr1(cum[lo + 1] - cum[lo]);
    const double t = (s - cum[lo]) / L;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    return WalkPt{P2{a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}, tx, tz, tz, -tx};
  }
};
// blocks.ts:144
inline void quad(MeshBuilder& out, const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag, const std::array<V2, 4>& uv = UVQ) { out.quad(p, n, uv, c, tag); }
// blocks.ts:148 a vertical wall band on every edge of the ring
inline void wallBand(MeshBuilder& out, const Ring& r, double y0, double y1, const Rgb& c, double tag, bool inward = false, double o = 0) {
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i];
    const P2 b = r[(i + 1) % r.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const double nx = (b.z - a.z) / L;
    const double nz = -(b.x - a.x) / L;
    const double s = inward ? -1 : 1;
    quad(out, {{{a.x + nx * o, y0, a.z + nz * o}, {b.x + nx * o, y0, b.z + nz * o}, {b.x + nx * o, y1, b.z + nz * o}, {a.x + nx * o, y1, a.z + nz * o}}},
         {nx * s, 0, nz * s}, c, tag, {{{0, 0}, {L / 3, 0}, {L / 3, (y1 - y0) / 3}, {0, (y1 - y0) / 3}}});
  }
}
// blocks.ts:162 a flat polygon facing down (a soffit)
inline void capDown(MeshBuilder& out, const Ring& r, double y, const Rgb& c, double tag) {
  std::vector<double> flat;
  for (const P2& p : r) { flat.push_back(p.x); flat.push_back(p.z); }
  const auto tris = earcut(flat, {});
  const uint32_t base = (uint32_t)out.vertexCount();
  for (const P2& p : r) {
    out.positions.insert(out.positions.end(), {p.x, y, p.z});
    out.normals.insert(out.normals.end(), {0.0, -1.0, 0.0});
    out.uvs.insert(out.uvs.end(), {p.x / 3, p.z / 3});
    out.colors.insert(out.colors.end(), {c[0], c[1], c[2], tag});
  }
  for (size_t i = 0; i < tris.size(); i += 3) {
    const P2 a = r[tris[i]];
    const P2 b = r[tris[i + 1]];
    const P2 d = r[tris[i + 2]];
    const double ny = (b.z - a.z) * (d.x - a.x) - (b.x - a.x) * (d.z - a.z);
    if (ny > 0) out.indices.insert(out.indices.end(), {base + tris[i], base + tris[i + 1], base + tris[i + 2]});
    else out.indices.insert(out.indices.end(), {base + tris[i], base + tris[i + 2], base + tris[i + 1]});
  }
}
// blocks.ts:183 a flat ring-shaped strip between two rings, facing up (1) or down (-1)
inline void strip(MeshBuilder& out, const Ring& a, const Ring& b, double y, const Rgb& c, double up) {
  for (size_t i = 0; i < a.size(); i++) {
    const size_t j = (i + 1) % a.size();
    quad(out, {{{a[i].x, y, a[i].z}, {a[j].x, y, a[j].z}, {b[j].x, y, b[j].z}, {b[i].x, y, b[i].z}}}, {0, up, 0}, c, STUCCO);
  }
}
// blocks.ts:190 a deterministic 0..1 from integers
inline double hash(std::initializer_list<double> ks) {
  double h = 2166136261.0;
  for (double v : ks) {
    const int32_t hi = toInt32(h);
    const int32_t shl = (int32_t)((uint32_t)hi << 6);
    const uint32_t shr = toUint32(h) >> 2;
    const double sum = v + 2654435769.0 + (double)shl + (double)shr;
    const int32_t x = hi ^ toInt32(sum);
    h = (double)imul((double)x, 16777619.0);
  }
  return std::fmod((double)toUint32(h), 10007.0) / 10007;
}
// blocks.ts:241 a glazed core under the slab
inline void core(MeshBuilder& out, const P2& c, double tx, double tz, double hw, double hd, double y1, double seed) {
  const Colours C = colours();
  const double nx = tz;
  const double nz = -tx;
  auto pt = [&](double u, double v) -> P2 { return P2{c.x + tx * u + nx * v, c.z + tz * u + nz * v}; };
  const P2 corners[4] = {pt(-hw, -hd), pt(hw, -hd), pt(hw, hd), pt(-hw, hd)};
  for (int i = 0; i < 4; i++) {
    const P2 a = corners[i];
    const P2 b = corners[(i + 1) % 4];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double ex = (b.x - a.x) / L;
    const double ez = (b.z - a.z) / L;
    const double m = jsMax(1, jsRound(L / 1.6));
    for (int j = 0; j < (int)m; j++) {
      const P2 p0{a.x + ex * (L * j / m), a.z + ez * (L * j / m)};
      const P2 p1{a.x + ex * (L * (j + 1) / m), a.z + ez * (L * (j + 1) / m)};
      const bool glass = hash({seed, (double)i, (double)j}) < lobbyGlass;
      quad(out, {{{p0.x, -0.6, p0.z}, {p1.x, -0.6, p1.z}, {p1.x, y1, p1.z}, {p0.x, y1, p0.z}}}, {-ez, 0, ex}, glass ? C.lobbyGlass : C.lobby, glass ? GLASS : STUCCO);
    }
  }
}
// blocks.ts:285 a thin box
inline void stack(MeshBuilder& out, double cx, double cy, double cz, double tx, double tz, double hy) {
  const Rgb c = colours().shutter;
  const double hw = STACK_W / 2;
  const double hd = STACK_D / 2;
  const double nx = tz;
  const double nz = -tx;
  auto pt = [&](double u, double v, double y) -> V3 { return {cx + tx * u + nx * v, y, cz + tz * u + nz * v}; };
  const double y0 = cy - hy;
  const double y1 = cy + hy;
  quad(out, {{pt(-hw, hd, y0), pt(hw, hd, y0), pt(hw, hd, y1), pt(-hw, hd, y1)}}, {nx, 0, nz}, c, STUCCO);
  quad(out, {{pt(hw, -hd, y0), pt(hw, hd, y0), pt(hw, hd, y1), pt(hw, -hd, y1)}}, {tx, 0, tz}, c, STUCCO);
  quad(out, {{pt(-hw, hd, y0), pt(-hw, -hd, y0), pt(-hw, -hd, y1), pt(-hw, hd, y1)}}, {-tx, 0, -tz}, c, STUCCO);
  quad(out, {{pt(-hw, -hd, y1), pt(hw, -hd, y1), pt(hw, hd, y1), pt(-hw, hd, y1)}}, {0, 1, 0}, c, STUCCO);
}
// blocks.ts:208 one French window centred at arc length `sc`
inline void window1(MeshBuilder& out, const Walker& at, double sc, double y0, double y1, bool closed, double side) {
  const Colours C = colours();
  const Win& W = WIN;
  const WalkPt a = at.at(sc - W.w / 2);
  const WalkPt b = at.at(sc + W.w / 2);
  const WalkPt m = at.at(sc);
  const V3 n{m.nx, 0, m.nz};
  auto P = [&](const WalkPt& q, double y, double o) -> V3 { return {q.p.x + m.nx * o, y, q.p.z + m.nz * o}; };
  auto lerp = [&](double t, double y, double o) -> V3 {
    const V3 pa = P(a, y, o);
    const V3 pb = P(b, y, o);
    return {pa[0] + (pb[0] - pa[0]) * t, y, pa[2] + (pb[2] - pa[2]) * t};
  };
  auto rect = [&](double t0, double t1, double ya, double yb, double o, const Rgb& c, double tag) { quad(out, {{lerp(t0, ya, o), lerp(t1, ya, o), lerp(t1, yb, o), lerp(t0, yb, o)}}, n, c, tag); };
  if (closed) {
    rect(-0.05, 1.05, y0 - 0.05, y1 + 0.05, 0.14, C.shutter, STUCCO);
    for (double t : {0.25, 0.5, 0.75}) rect(t - 0.008, t + 0.008, y0 + 0.05, y1 - 0.05, 0.1, C.seam, STUCCO);
    return;
  }
  rect(0, 1, y0, y1, 0.03, C.glass, GLASS);
  const double F = W.frame / W.w;
  rect(0, F, y0, y1, 0.06, C.frame, STUCCO);
  rect(1 - F, 1, y0, y1, 0.06, C.frame, STUCCO);
  rect(0, 1, y1 - W.frame, y1, 0.06, C.frame, STUCCO);
  rect(0.5 - F / 2, 0.5 + F / 2, y0, y1, 0.05, C.frame, STUCCO);
  const double yr = y0 + W.rail;
  rect(0.02, 0.98, yr - 0.04, yr, 0.12, C.rail, METAL);
  rect(0.02, 0.98, y0 + 0.08, y0 + 0.11, 0.12, C.rail, METAL);
  for (int k = 1; k < 10; k++) { const double t = k / 10.0; rect(t - 0.006, t + 0.006, y0 + 0.08, yr, 0.12, C.rail, METAL); }
  const WalkPt& e = side < 0 ? a : b;
  const double ox = e.p.x + m.tx * side * (STACK_W / 2 + 0.02) + m.nx * (STACK_D / 2);
  const double oz = e.p.z + m.tz * side * (STACK_W / 2 + 0.02) + m.nz * (STACK_D / 2);
  stack(out, ox, (y0 + y1) / 2, oz, m.tx, m.tz, (y1 - y0) / 2);
}
}  // namespace debussy_ts

// blocks.ts:203
inline void debussyBlob(MeshBuilder& out, const Fit& fit) {
  using namespace debussy_ts;
  if (!fit.ring || fit.ring->size() < 3) return;
  const Colours C = colours();
  const Ring ring = ccw(resample(chaikin(ccw(*fit.ring), smooth), step));
  const double seed = jsRound(std::fabs(signedArea(ring)));
  const double top = pilotis + floorH * floors + parapet;
  const Walker wk(ring);
  const double per = wk.per;
  const Ring colRing = offsetRing(ring, -colInset);
  const Walker cw(colRing);
  const double nCol = jsMax(4, jsRound(cw.per / colPitch));
  for (int i = 0; i < (int)nCol; i++) {
    const P2 q = cw.at((i / nCol) * cw.per).p;
    prism(out, q.x, q.z, -0.6, pilotis, colR, 10, C.column, STUCCO);
  }
  const Ring lobby = offsetRing(ring, -lobbyInset);
  if (std::fabs(signedArea(lobby)) > 20) {
    const Walker lw(lobby);
    const double n = jsMax(1, jsRound(lw.per / corePer));
    for (int k = 0; k < (int)n; k++) {
      const WalkPt q = lw.at(((k + 0.3 + 0.4 * hash({seed, (double)k, 11})) / n) * lw.per);
      core(out, q.p, q.tx, q.tz, coreW / 2, coreD / 2, pilotis - slab, seed + k);
    }
  }
  capDown(out, ring, pilotis - slab, C.soffit, STUCCO);
  wallBand(out, ring, pilotis - slab, top, C.wall, STUCCO);
  const Ring lipR = offsetRing(ring, lip);
  const Ring inner = offsetRing(ring, -0.3);
  wallBand(out, lipR, top - lipH, top + 0.04, C.frame, STUCCO);
  strip(out, lipR, ring, top - lipH, C.frame, -1);
  strip(out, lipR, inner, top + 0.04, C.frame, 1);
  wallBand(out, inner, top - parapet, top + 0.04, C.wall, STUCCO, true);
  capPolygon(out, inner, top - parapet, C.roof, CONCRETE);
  const Ring plants = offsetRing(ring, -3.5);
  if (std::fabs(signedArea(plants)) > 10) {
    const Walker pw(plants);
    for (int k = 0; k < plantN; k++) {
      const P2 q = pw.at((k + hash({seed, (double)k})) / plantN * pw.per).p;
      box(out, q.x, top - parapet + 0.9, q.z, 0.9 + hash({seed, (double)k, 1}), 0.9, 0.9, C.plant, METAL);
    }
  }
  const Win& W = WIN;
  for (int f = 0; f < floors; f++) {
    const double y0 = pilotis + f * floorH + W.sill;
    const double y1 = y0 + W.h;
    const double n = jsMax(1, jsRound(per / W.pitch));
    const double pitch = per / n;
    const double s0 = hash({seed, (double)f}) * pitch;
    for (int i = 0; i < (int)n; i++) {
      const double r = hash({seed, (double)f, (double)i});
      if (r < W.skip) continue;
      const double sc = s0 + i * pitch + (hash({seed, (double)f, (double)i, 3}) - 0.5) * W.jitter;
      const bool closed = hash({seed, (double)f, (double)i, 5}) < W.closed;
      const double side = hash({seed, (double)f, (double)i, 9}) < 0.5 ? -1 : 1;
      window1(out, wk, sc, y0, y1, closed, side);
    }
  }
}

// blocks.ts:305
inline void montherlantGym(MeshBuilder& out, const Fit& fit) {
  using namespace debussy_ts;
  if (!fit.ring || fit.ring->size() < 3) return;
  const Rgb wall = hex("#b9ad93"), rib = hex("#c6bba2"), joint = hex("#6f675a"), fascia = hex("#6e5a46"), corr = hex("#54443a"), roofC = hex("#8d877c");
  const Ring ring = ccw(*fit.ring);
  const double H = G_height;
  const double yF = H - G_fascia;
  wallBand(out, ring, -0.6, yF, wall, CONCRETE);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 1) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double nx = tz;
    const double nz = -tx;
    auto P = [&](double u, double y, double o) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    const double nP = jsMax(1, jsRound(L / G_panel));
    const double pw = L / nP;
    for (int k = 0; k < (int)nP; k++) {
      const double u0 = k * pw;
      if (k > 0) quad(out, {{P(u0 - 0.06, -0.3, 0.01), P(u0 + 0.06, -0.3, 0.01), P(u0 + 0.06, yF, 0.01), P(u0 - 0.06, yF, 0.01)}}, {nx, 0, nz}, joint, CONCRETE);
      const double nr = jsMax(1, std::floor((pw - 0.3) / G_rib));
      for (int j = 0; j < (int)nr; j++) {
        const double uc = u0 + 0.15 + (j + 0.5) * ((pw - 0.3) / nr);
        const double h = G_ribW / 2;
        quad(out, {{P(uc - h, -0.3, G_ribD), P(uc + h, -0.3, G_ribD), P(uc + h, yF - 0.1, G_ribD), P(uc - h, yF - 0.1, G_ribD)}}, {nx, 0, nz}, rib, CONCRETE);
      }
    }
  }
  const Ring fr = offsetRing(ring, G_fasciaOut);
  wallBand(out, fr, yF, H, fascia, METAL);
  capDown(out, fr, yF, corr, METAL);
  for (size_t i = 0; i < fr.size(); i++) {
    const P2 a = fr[i];
    const P2 b = fr[(i + 1) % fr.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 1) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double nx = tz;
    const double nz = -tx;
    for (double u = G_corr; u < L - 0.05; u += G_corr) {
      auto P = [&](double uu, double y) -> V3 { return {a.x + tx * uu + nx * 0.02, y, a.z + tz * uu + nz * 0.02}; };
      quad(out, {{P(u - 0.035, yF), P(u + 0.035, yF), P(u + 0.035, H), P(u - 0.035, H)}}, {nx, 0, nz}, corr, METAL);
    }
  }
  capPolygon(out, fr, H, roofC, CONCRETE);
  // blocks.ts:407 the name, in raised letters at the left of the longest wall (signLine: signText with the concrete tag)
  double longest = 0; size_t li = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const double L = jsHypot({ring[(i + 1) % ring.size()].x - ring[i].x, ring[(i + 1) % ring.size()].z - ring[i].z});
    if (L > longest) { longest = L; li = i; }
  }
  {
    const P2 a = ring[li], b = ring[(li + 1) % ring.size()];
    const double tx = (b.x - a.x) / longest, tz = (b.z - a.z) / longest;
    const double u = longest * 0.18, cx = a.x + tx * u + tz * 0.1, cz = a.z + tz * u - tx * 0.1;
    SignTextOpts o; o.heading = jsAtan2(tz, -tx); o.tag = CONCRETE;
    signText(out, "PISCINE GYMNASE", cx, yF - 1.6, cz, 0.75, hex("#3b3631"), o);
    signText(out, "HENRY DE MONTHERLANT", cx, yF - 2.5, cz, 0.5, hex("#3b3631"), o);
  }
}

inline bool debussyHas(const std::string& k) { return k == "debussyBlob" || k == "montherlantGym"; }
inline bool debussyBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "debussyBlob") debussyBlob(out, fit);
  else if (k == "montherlantGym") montherlantGym(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
