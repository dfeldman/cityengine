// lmT17: sf/portsmouth.ts (portsmouthSquareDeck, empressOfChina). Line-by-line; `// portsmouth.ts:N`. File-local names in geo::sf_lmt17_portsmouth_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "sf_lmt17_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_lmt17_portsmouth_ts {

using sf_lmt17_common::railing;
using sf_lmt17_common::RailOpts;

inline const Ring RING = {{-40.0, 37.8}, {-26.4, -47.7}, {-17.0, -46.4}, {37.9, -37.4}, {40.0, -36.0}, {36.0, -11.9}, {24.7, -10.7}, {20.1, 18.1}, {28.1, 19.3}, {23.6, 47.7}, {17.8, 46.8}, {-29.9, 39.4}};  // :17
constexpr int ACCESS_EDGE = 0;
constexpr P2 BRIDGE_FROM{-8.1, 19.1}, BRIDGE_TO{55.4, 28.9};
constexpr double BRIDGE_HALF_W = 3.8, BRIDGE_DROP = 0.6, DECK_Y = 4.4;
const Rgb WALL{0.58, 0.57, 0.54}, RED_LACQUER{0.62, 0.14, 0.1}, RED_DK{0.46, 0.09, 0.07}, TILE_DK{0.16, 0.19, 0.22}, GOLD{0.72, 0.58, 0.24}, CREAM{0.82, 0.78, 0.68}, SIGN_RED{0.68, 0.15, 0.11}, OPENING{0.22, 0.24, 0.27};

// :50
struct PagodaOpts { std::optional<double> tiers, baseR, shrink, postH; std::optional<Rgb> roof, post, finial; };
inline double tieredPagodaRoof(MeshBuilder& out, double cx, double cz, double y0, const PagodaOpts& opts = {}) {
  const int tiers = opts.tiers ? (int)*opts.tiers : 3;
  const double shrink = opts.shrink ? *opts.shrink : 0.74;
  const double postH = opts.postH ? *opts.postH : 2.4;
  const Rgb roofColour = opts.roof ? *opts.roof : TILE_DK;
  const Rgb postColour = opts.post ? *opts.post : RED_LACQUER;
  const Rgb finialColour = opts.finial ? *opts.finial : GOLD;
  double r = opts.baseR ? *opts.baseR : 4.2;
  double y = y0;
  for (int t = 0; t < tiers; t++) {
    const double ss[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    for (const auto& s : ss) {
      box(out, cx + s[0] * r * 0.88, y + postH / 2, cz + s[1] * r * 0.88, 0.16, postH / 2, 0.16, postColour, surfaceTag("clapboard"));
    }
    box(out, cx, y + postH, cz, r * 0.9, 0.14, 0.2, postColour, surfaceTag("clapboard"));
    box(out, cx, y + postH, cz, 0.2, 0.14, r * 0.9, postColour, surfaceTag("clapboard"));
    const double eaveY = y + postH + 0.3;
    const double kick = 0.9 + t * 0.15;
    const double dip = 0.35;
    const double outR = r * 1.35;
    const double midR = outR * 0.86;
    struct PP { double x, z, y; };
    std::vector<PP> perim;
    const double corners[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
    for (int i = 0; i < 4; i++) {
      const double sx = corners[i][0], sz = corners[i][1];
      const double mx = corners[(i + 1) % 4][0], mz = corners[(i + 1) % 4][1];
      perim.push_back({cx + sx * outR, cz + sz * outR, eaveY + kick});
      const double midSx = (sx + mx) / 2;
      const double midSz = (sz + mz) / 2;
      const double len = jsOr1(jsHypot({midSx, midSz}));
      perim.push_back({cx + (midSx / len) * midR, cz + (midSz / len) * midR, eaveY - dip});
    }
    const double ridgeY = eaveY + kick + 0.6 + t * 0.1;
    for (size_t i = 0; i < perim.size(); i++) {
      const PP& a = perim[i];
      const PP& b = perim[(i + 1) % perim.size()];
      const V3 apex = {cx, ridgeY, cz};
      const V3 pa = {a.x, a.y, a.z};
      const V3 pb = {b.x, b.y, b.z};
      const double mxp = (pa[0] + pb[0]) / 2 - cx;
      const double mzp = (pa[2] + pb[2]) / 2 - cz;
      const double mlen = jsOr1(jsHypot({mxp, mzp}));
      const double nx = mxp / mlen;
      const double ny = 0.6;
      const double nz = mzp / mlen;
      const double nl = jsOr1(jsHypot({nx, ny, nz}));
      out.quad({{pa, pb, apex, apex}}, {nx / nl, ny / nl, nz / nl}, UVQ, roofColour, surfaceTag("tile"));
    }
    r *= shrink;
    y = ridgeY - 0.4;
  }
  prism(out, cx, cz, y, y + 1.6, 0.35, 8, finialColour, surfaceTag("metal"), 0.02);
  return y + 1.6;
}

// :107
inline void pagodaPavilion(MeshBuilder& out, double cx, double cz, double y) {
  box(out, cx, y + 0.15, cz, 4.6, 0.15, 4.6, RED_DK, surfaceTag("concrete"));
  { RailOpts o; o.kind = "posts"; o.height = 0.85; o.colour = RED_LACQUER; o.spacing = 1.2;
    railing(out, {{cx - 4.6, cz - 4.6}, {cx + 4.6, cz - 4.6}, {cx + 4.6, cz + 4.6}, {cx - 4.6, cz + 4.6}, {cx - 4.6, cz - 4.6}}, y + 0.3, o); }
  { PagodaOpts o; o.tiers = 3; o.baseR = 3.6; tieredPagodaRoof(out, cx, cz, y + 0.3, o); }
}

const Rgb BRICK_DECK{0.5, 0.3, 0.24}, PARAPET{0.76, 0.74, 0.68}, BENCH{0.68, 0.66, 0.62}, IRON_RED{0.55, 0.1, 0.08};  // :114

inline void lanternPier(MeshBuilder& out, double x, double z, double y) {  // :119
  box(out, x, y + 0.22, z, 0.32, 0.22, 0.32, CREAM, surfaceTag("concrete"));
  prism(out, x, z, y + 0.44, y + 1.05, 0.3, 4, GOLD, surfaceTag("metal"));
  prism(out, x, z, y + 1.05, y + 1.28, 0.14, 4, GOLD, surfaceTag("metal"));
}

inline void bench(MeshBuilder& out, double x, double z, double y, double heading) {  // :125
  boxAlong(out, x, y + 0.22, z, 0.45, 0.22, 0.9, heading, BENCH, surfaceTag("concrete"));
}

// :129
inline void skybridgeToHilton(MeshBuilder& out, double gateX, double gateZ, double y0, double headingOut, double run) {
  const double RUN = run;
  const double RISE = -BRIDGE_DROP;
  const double HALF_W = BRIDGE_HALF_W;
  const int SEGMENTS = 4;
  const double sHead = jsSin(headingOut);
  const double cHead = jsCos(headingOut);
  const P2 travel = {sHead, cHead};
  const P2 side = {cHead, -sHead};
  const double gx = gateX - travel.x * 1.6, gz = gateZ - travel.z * 1.6;
  box(out, gx, y0 + 1.6, gz, HALF_W * 0.5, 1.6, 1.4, RED_LACQUER, surfaceTag("clapboard"));
  { PagodaOpts o; o.tiers = 1; o.baseR = HALF_W * 0.85; o.postH = 1.2; tieredPagodaRoof(out, gx, gz, y0 + 3.2, o); }
  struct PY { double x, z, y; };
  std::vector<PY> pts;
  for (int i = 0; i <= SEGMENTS; i++) {
    const double t = (double)i / SEGMENTS;
    pts.push_back({gateX + travel.x * RUN * t, gateZ + travel.z * RUN * t, y0 + RISE * t});
  }
  for (int i = 0; i < SEGMENTS; i++) {
    const PY a = pts[i];
    const PY b = pts[i + 1];
    const double cx = (a.x + b.x) / 2;
    const double cz = (a.z + b.z) / 2;
    const double cy = (a.y + b.y) / 2;
    const double segLen = RUN / SEGMENTS;
    boxAlong(out, cx, cy - 0.35, cz, HALF_W, 0.35, segLen / 2, headingOut, BRICK_DECK, surfaceTag("brick"));
    for (double s : {1.0, -1.0}) {
      const P2 pa = {a.x + side.x * HALF_W * s, a.z + side.z * HALF_W * s};
      const P2 pb = {b.x + side.x * HALF_W * s, b.z + side.z * HALF_W * s};
      RailOpts o; o.kind = "solid"; o.height = 0.95; o.thickness = 0.28; o.colour = PARAPET; o.material = "concrete";
      railing(out, {pa, pb}, cy, o);
    }
    if (i == 1 || i == 2) {
      for (double s : {1.0, -1.0}) bench(out, cx + side.x * (HALF_W - 0.55) * s, cz + side.z * (HALF_W - 0.55) * s, cy, headingOut);
    }
    if (i > 0) {
      for (double s : {1.0, -1.0}) lanternPier(out, a.x + side.x * (HALF_W + 0.25) * s, a.z + side.z * (HALF_W + 0.25) * s, a.y);
    }
  }
  const PY end = pts[SEGMENTS];
  const PY head = {end.x - travel.x * 0.6, end.z - travel.z * 0.6, end.y};
  box(out, head.x, head.y + 2.0, head.z, HALF_W * 0.92, 2.0, 0.35, RED_LACQUER, surfaceTag("clapboard"));
  { PagodaOpts o; o.tiers = 2; o.baseR = HALF_W * 1.05; o.postH = 1.6; tieredPagodaRoof(out, head.x, head.z, head.y + 4.0, o); }
  { RailOpts o; o.kind = "posts"; o.height = 1.7; o.spacing = 0.4; o.colour = IRON_RED;
    railing(out, {{head.x - side.x * HALF_W, head.z - side.z * HALF_W}, {head.x + side.x * HALF_W, head.z + side.z * HALF_W}}, head.y, o); }
}

// :217
inline void retainingEdge(MeshBuilder& out, const Ring& ring, int i, double y, const double* gap = nullptr) {
  const EdgeAt e = edgeAt(ring, i);
  boxAlong(out, e.mid.x + e.nx * 0.15, y / 2, e.mid.z + e.nz * 0.15, e.L / 2, y / 2, 0.3, e.heading, WALL, surfaceTag("concrete"));
  auto at = [&](double d) -> P2 { return {e.a.x + e.tx * d, e.a.z + e.tz * d}; };
  std::vector<std::array<double, 2>> runs;
  if (gap) runs = {{0, gap[0]}, {gap[1], e.L}}; else runs = {{0, e.L}};
  for (const auto& r : runs) {
    const double d0 = r[0], d1 = r[1];
    if (d1 - d0 > 0.5) { RailOpts o; o.kind = "posts"; o.height = 1.0; o.colour = Rgb{0.2, 0.21, 0.24}; railing(out, {at(jsMax(0, d0)), at(jsMin(e.L, d1))}, y, o); }
  }
}

struct Mouth { int edge; double d; P2 at; double t; };
inline Mouth bridgeMouth(const Ring& ring) {  // :226
  const double dx = BRIDGE_TO.x - BRIDGE_FROM.x, dz = BRIDGE_TO.z - BRIDGE_FROM.z;
  Mouth best = {-1, 0, BRIDGE_FROM, -1};
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    const double den = dx * e.tz - dz * e.tx;
    if (std::fabs(den) < 1e-9) continue;
    const double wx = e.a.x - BRIDGE_FROM.x, wz = e.a.z - BRIDGE_FROM.z;
    const double t = (wx * e.tz - wz * e.tx) / den;
    const double u = (wx * dz - wz * dx) / den;
    if (t >= 0 && t <= 1 && u >= 0 && u <= e.L && t > best.t) best = {i, u, {BRIDGE_FROM.x + dx * t, BRIDGE_FROM.z + dz * t}, t};
  }
  return best;
}

// :243
inline void portsmouthSquareDeck(MeshBuilder& out, const Fit&) {
  const Ring& ring = RING;
  capPolygon(out, ring, DECK_Y, {0.64, 0.62, 0.56}, surfaceTag("concrete"));
  const Mouth mouth = bridgeMouth(ring);
  for (int i = 0; i < (int)ring.size(); i++) {
    if (i == ACCESS_EDGE) continue;
    if (i == mouth.edge) { const double gap[2] = {mouth.d - BRIDGE_HALF_W - 0.3, mouth.d + BRIDGE_HALF_W + 0.3}; retainingEdge(out, ring, i, DECK_Y, gap); }
    else retainingEdge(out, ring, i, DECK_Y);
  }
  { DeckReq d; d.ring = offsetRing(ring, -1.2); d.y = DECK_Y; out.decks.push_back(d); }
  pagodaPavilion(out, -4, 30, DECK_Y);
  pagodaPavilion(out, 12, -16, DECK_Y);
  const double ux = BRIDGE_TO.x - BRIDGE_FROM.x, uz = BRIDGE_TO.z - BRIDGE_FROM.z, uL = jsHypot({ux, uz});
  const P2 m = mouth.at;
  const EdgeAt across = edgeAt({{m.x + uz / uL, m.z - ux / uL}, {m.x - uz / uL, m.z + ux / uL}}, 0);
  skybridgeToHilton(out, m.x, m.z, DECK_Y, across.heading, jsHypot({BRIDGE_TO.x - m.x, BRIDGE_TO.z - m.z}));
}

// :264
inline void empressOfChina(MeshBuilder& out, const Fit& fit) {
  const Ring ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const double H = fit.height > 20 && fit.height < 45 ? fit.height : 32;
  const int floors = 9;
  const double fh = (H - 4) / floors;
  const double concrete = surfaceTag("concrete");
  const double glass = surfaceTag("glass");
  { TowerFace f; f.kind = FaceKind::blank; f.wall = CREAM; f.material = "concrete"; faceBand(out, ring, 0, H, f); }
  capPolygon(out, ring, H, {0.62, 0.6, 0.55}, concrete);
  double ax = 0, az = 0;
  for (int i = 0; i < (int)ring.size(); i++) { const EdgeAt e = edgeAt(ring, i); const double a = 2 * jsAtan2(e.tz, e.tx); ax += jsCos(a) * e.L; az += jsSin(a) * e.L; }
  const double axis = jsAtan2(az, ax) / 2;
  auto isEnd = [&](const EdgeAt& e) { return std::fabs(e.tx * jsCos(axis) + e.tz * jsSin(axis)) < 0.5; };
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (e.L < 6) continue;
    auto at = [&](double t, double y, double out_) -> V3 { return {e.a.x + e.tx * e.L * t + e.nx * out_, y, e.a.z + e.tz * e.L * t + e.nz * out_}; };
    if (isEnd(e)) {
      const double side = jsMin(2.6, e.L * 0.16);
      const double inner = e.L - 2 * side;
      for (int f = 0; f < floors; f++) {
        const double y = 3.5 + f * fh;
        for (double t : {side / 2 / e.L, 1 - side / 2 / e.L}) {
          const V3 c = at(t, y + fh * 0.5, 0.06);
          const double cx = c[0], cy = c[1], cz = c[2];
          const double R = jsMin(jsMin(1.05, fh * 0.36), side * 0.42);
          for (int k = 0; k < 16; k++) {
            auto P = [&](double a) -> V3 { return {cx + e.tx * jsCos(a) * R, cy + jsSin(a) * R, cz + e.tz * jsCos(a) * R}; };
            const double a0 = ((double)k / 16) * M_PI * 2, a1 = ((double)(k + 1) / 16) * M_PI * 2;
            out.quad({{{cx, cy, cz}, P(a0), P(a1), P(a1)}}, {e.nx, 0, e.nz}, UVQ, OPENING, glass);
          }
        }
        if (f < floors - 2) {
          const V3 g = at(0.5, 0, 0.05);
          boxAlong(out, g[0], y + fh * 0.55, g[2], inner / 2, fh * 0.32, 0.05, e.heading, OPENING, glass);
          const V3 s = at(0.5, 0, 0.7);
          boxAlong(out, s[0], y + 0.2, s[2], inner / 2 - 0.2, 0.22, 0.7, e.heading, CREAM, concrete);
        }
      }
      const V3 tp = at(0.5, 0, 0.05);
      boxAlong(out, tp[0], H - 5.5, tp[2], inner / 2, 2.4, 0.05, e.heading, OPENING, glass);
      const V3 op = at(0.5, 0, 1.2);
      boxAlong(out, op[0], H - 2.4, op[2], inner / 2 + 0.4, 0.7, 1.2, e.heading, CREAM, concrete);
      for (double t : {side / 2 / e.L, 1 - side / 2 / e.L}) {
        const V3 p = at(t, 0, -side / 2);
        boxAlong(out, p[0], H + 2, p[2], side / 2, 2, side / 2, e.heading, CREAM, concrete);
      }
      const V3 np = at(0.5, 0, 0.15);
      boxAlong(out, np[0], 3.0, np[2], jsMin(4, inner * 0.35), 0.35, 0.08, e.heading, SIGN_RED, surfaceTag("metal"));
    } else {
      for (int f = 0; f < floors; f++) {
        const V3 c = at(0.5, 0, 0.04);
        boxAlong(out, c[0], 3.5 + f * fh + fh * 0.5, c[2], e.L / 2 - 1.5, fh * 0.22, 0.04, e.heading, OPENING, glass);
      }
    }
  }
}

}  // namespace sf_lmt17_portsmouth_ts
}  // namespace geo
