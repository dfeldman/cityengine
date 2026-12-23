// landmarks/sf/wharf-landside.ts — Fisherman's Wharf land side and interior courts. Line-by-line; `// wharf-landside.ts:N` tags.
// sign()/signAt() are no-ops (signage.hpp): lettering is dropped throughout. Local helpers shadow the kit's where the TS has its
// own copy (edgeToward returns an index here, offFront, graded needs fit.ring, bulbRow's default size).
#pragma once
#include "../furniture_marks.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "sf_wharf_kit.hpp"
#include "sf_wharf_shops.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_wharf_landside_ts {
using namespace sf_wharf_kit;
using sf_wharf_shops_ts::patioTable;

inline const double BT = surfaceTag("brick"), CT = surfaceTag("concrete"), MT = surfaceTag("metal"), GT = surfaceTag("glass");  // :26
inline const double WT = surfaceTag("clapboard"), FT = surfaceTag("foliage"), ST = surfaceTag("stucco"), AT = surfaceTag("ashlar");  // :27
inline const Rgb WARM{1.0, 0.86, 0.55}, WHITE{0.96, 0.96, 0.94};  // :28

// sugar for faceBand(out, ring, y0, y1, { kind: 'blank', wall, material })
inline void blankBand(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& wall, const char* material) {
  TowerFace f; f.kind = FaceKind::blank; f.wall = wall; f.material = material; faceBand(out, ring, y0, y1, f);
}

// wharf-landside.ts:51 the ring's edge (at least `min` long) whose outward normal is nearest (nx, nz)
inline int edgeToward(const Ring& ring, double nx, double nz, double min = 4) {
  int best = 0;
  double score = -INFINITY;
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (e.L < min) continue;
    const double s = e.nx * nx + e.nz * nz + e.L * 1e-4;
    if (s > score) { score = s; best = i; }
  }
  return best;
}

// wharf-landside.ts:66 the street front as ONE straight edge
inline Edge frontEdge(const Ring& ring, int index) {
  const Edge e0 = edgeAt(ring, index);
  double u0 = 0, u1 = e0.L, o = 0;
  for (const P2& p : ring) {
    const double d = (p.x - e0.a.x) * e0.nx + (p.z - e0.a.z) * e0.nz;
    if (d < -2.5) continue;
    const double u = (p.x - e0.a.x) * e0.tx + (p.z - e0.a.z) * e0.tz;
    u0 = jsMin(u0, u); u1 = jsMax(u1, u); o = jsMax(o, d);
  }
  const P2 a{e0.a.x + e0.tx * u0 + e0.nx * o, e0.a.z + e0.tz * u0 + e0.nz * o};
  const P2 b{e0.a.x + e0.tx * u1 + e0.nx * o, e0.a.z + e0.tz * u1 + e0.nz * o};
  Edge r = e0;
  r.a = a; r.b = b; r.L = u1 - u0; r.mid = {(a.x + b.x) / 2, (a.z + b.z) / 2};
  return r;
}

// wharf-landside.ts:81 the ground under a point of edge `e` over the model's base
inline double groundOn(const Fit& fit, const Edge& e, double u, double o = 0.6) {
  const V3 p = on(e, u, 0, o);
  return fit.groundAt ? fit.groundAt(p[0], p[2]) : 0;
}

// wharf-landside.ts:87 a round-topped canvas awning over a window
inline void domeAwning(MeshBuilder& out, const Edge& e, double u, double w, double y, double d, const Rgb& c, const Rgb& dark) {
  const int N = 6;  // :88
  auto P = [&](double s, int k) -> V3 { const double t = ((double)k / N) * M_PI / 2; return on(e, u + s * w / 2, y - d * (1 - jsCos(t)) * 1.1, 0.05 + d * jsSin(t)); };  // :89
  for (int k = 0; k < N; k++) {  // :90
    const double t = ((k + 0.5) / N) * M_PI / 2;  // :91
    out.quad({{P(-1, k), P(1, k), P(1, k + 1), P(-1, k + 1)}}, {e.nx * jsSin(t), jsCos(t), e.nz * jsSin(t)}, UVQ, c, WT);  // :92
    for (double s : {-1.0, 1.0}) {  // :93
      const V3 base = on(e, u + s * w / 2, y - d * 1.1, 0.05);  // :94
      out.quad({{base, P(s, k), P(s, k + 1), P(s, k + 1)}}, {e.tx * s, 0, e.tz * s}, UVQ, dark, WT);  // :95
    }
  }
  slab(out, e, u, 0.05 + d - 0.02, y - d * 1.1 - 0.25, w, 0.25, 0.04, c, WT);  // :98
}

// wharf-landside.ts:105 A SEGMENTAL-ARCHED WAREHOUSE WINDOW
inline void warehouseWindow(MeshBuilder& out, const Edge& e, double u, double y0, double w, double h, const Rgb& arch, const Rgb& glass, const Rgb& sash) {
  panel(out, e, u, 0.03, y0, w, h, sash, WT);  // :107
  panel(out, e, u, 0.05, y0 + 0.08, w - 0.16, h - 0.16, glass, GT);  // :108
  panel(out, e, u, 0.06, y0 + h * 0.55, w - 0.16, 0.06, sash, WT);  // :109
  panel(out, e, u, 0.06, y0 + 0.08, 0.05, h - 0.16, sash, WT);  // :110
  const double aw = (w + 0.4) / 3;  // :112
  for (int k = 0; k < 3; k++) panel(out, e, u + (k - 1) * aw, 0.05, y0 + h - 0.02 + (k == 1 ? 0.18 : 0.06), aw + 0.02, 0.3, arch, BT);  // :113
  slab(out, e, u, 0.08, y0 - 0.12, w + 0.3, 0.12, 0.16, {0.72, 0.68, 0.62}, CT);  // :114
}

// wharf-landside.ts:131 THE ARGONAUT HOTEL
inline void argonautHotel(MeshBuilder& out, const Fit& fit) {
  const Rgb BRICK{0.7, 0.34, 0.21}, BRICKD{0.56, 0.24, 0.15}, ARCH{0.52, 0.2, 0.13};  // :132
  const Rgb GLASS{0.17, 0.2, 0.23}, NAVY{0.1, 0.14, 0.27}, IRON{0.1, 0.1, 0.11}, STONE{0.74, 0.7, 0.64};  // :133
  const Ring ring = towerRing(fit);  // :134
  const double G = 4.8, F = 3.6, TOP = G + 3 * F, H = TOP + 1.3;  // :135
  blankBand(out, ring, 0, H, BRICK, "brick");  // :137
  blankBand(out, offsetRing(ring, 0.1), G - 0.35, G, BRICKD, "brick");  // :138
  for (int k = 1; k < 3; k++) blankBand(out, offsetRing(ring, 0.05), G + k * F - 0.14, G + k * F, BRICKD, "brick");  // :139
  blankBand(out, offsetRing(ring, 0.08), TOP - 0.2, TOP, BRICKD, "brick");  // :140
  blankBand(out, offsetRing(ring, 0.18), TOP, TOP + 0.2, BRICKD, "brick");  // :141
  blankBand(out, offsetRing(ring, 0.3), TOP + 0.2, TOP + 0.45, BRICKD, "brick");  // :142
  blankBand(out, offsetRing(ring, 0.06), H - 0.15, H, STONE, "concrete");  // :143
  capPolygon(out, ring, H - 0.3, {0.4, 0.38, 0.36}, CT);  // :144
  const int iHyde = edgeToward(ring, 0, -1, 10), iJeff = edgeToward(ring, -1, 0, 8);  // :146
  for (int i = 0; i < (int)ring.size(); i++) {  // :147
    const Edge e = edgeAt(ring, i);  // :148
    if (e.L < 6) continue;  // :149
    const bool street = i == iHyde || i == iJeff;  // :150
    const double nb = jsMax(1, jsRound(e.L / 10.4)), bw = e.L / nb;  // :151
    for (int b = 0; b <= (int)nb; b++) {  // :152
      const double pu = jsMin(e.L - 0.35, jsMax(0.35, b * bw));  // :153
      slab(out, e, pu, 0.08, 0, 0.7, TOP, 0.16, BRICK, BT);  // :154
      if (b == 0 || b == (int)nb) slab(out, e, pu, 0.08, TOP + 0.45, 0.9, 1.45, 0.2, BRICK, BT);  // :155
      if (street) {  // :156
        const double g = groundOn(fit, e, pu);  // :158
        slab(out, e, pu, 0.3, g, 0.3, 0.18, 0.25, WARM, EMIT);  // :159
      }
    }
    for (int b = 0; b < (int)nb; b++) {  // :162
      const double cu = (b + 0.5) * bw;  // :163
      if (b == 0 || b == (int)nb - 1) slab(out, e, cu, 0.03, H, bw - 0.7, 0.6, 0.3, BRICK, BT);  // :164
      for (double s : {-1.0, 1.0}) {  // :165
        const double u = cu + s * bw * 0.24;  // :166
        for (int f = 0; f < 3; f++) warehouseWindow(out, e, u, G + f * F + 0.8, 1.15, 2.15, ARCH, GLASS, WHITE);  // :168
        const double g = groundOn(fit, e, u);  // :170
        if (g < 1.2) warehouseWindow(out, e, u, jsMax(0.9, g + 0.6), 1.3, 2.6 - jsMax(0, g - 0.3), ARCH, GLASS, street ? Rgb{0.12, 0.12, 0.13} : WHITE);  // :171
        for (int f = 1; f <= 3; f++) {  // :173
          const V3 p = on(e, cu + s * bw * 0.46, G + (f - 1) * F + 0.35, 0.1);  // :174
          panel(out, e, cu + s * bw * 0.46, 0.1, p[1] - 0.15, 0.3, 0.3, IRON, MT);  // :175
        }
      }
    }
  }
  const Edge hy = edgeAt(ring, iHyde), je = edgeAt(ring, iJeff);  // :180
  const double dA = jsHypot({hy.a.x - je.mid.x, hy.a.z - je.mid.z}), dB = jsHypot({hy.b.x - je.mid.x, hy.b.z - je.mid.z});  // :182
  const double cornerU = dA < dB ? 0 : hy.L, dir = dA < dB ? 1 : -1;  // :183
  const V3 C = on(hy, cornerU, 0, 0);  // :184
  {  // :187 THE ARGONAUT BLADE
    const double bu = cornerU + dir * 0.9;  // :188
    const V3 P = on(hy, bu, 0, 1.55);  // :189
    const double bx = P[0], bz = P[2], dx = hy.nx, dz = hy.nz;  // :190
    const double faceHd = hy.heading + M_PI / 2;  // :191
    const double Y0 = 7.6, Y1 = 14.6, ym = (Y0 + 0.6 + Y1) / 2, hh = (Y1 - Y0 - 0.6) / 2;  // :192
    boxAlong(out, bx, ym, bz, 0.7, hh + 0.05, 0.19, faceHd, WHITE, MT);  // :193
    boxAlong(out, bx, ym, bz, 0.62, hh - 0.08, 0.24, faceHd, NAVY, MT);  // :194
    boxAlong(out, bx, Y0 + 0.3, bz, 0.95, 0.3, 0.3, faceHd, WHITE, MT);  // :195
    boxAlong(out, bx, Y1 + 0.35, bz, 1.0, 0.35, 0.4, faceHd, {0.85, 0.86, 0.88}, MT);  // :196
    boxAlong(out, bx, Y1 + 0.78, bz, 1.1, 0.08, 0.5, faceHd, WHITE, MT);  // :197
    boxAlong(out, bx, Y1 + 0.95, bz, 0.18, 0.1, 0.18, faceHd, {0.3, 0.3, 0.32}, MT);  // :198
    const V3 W0 = on(hy, bu, 0, 0);  // :199
    for (double y : {Y0 + 1.2, Y1 - 0.8}) tube(out, {W0[0], y, W0[2]}, {bx - dx * 0.7, y, bz - dz * 0.7}, 0.05, 5, IRON, MT);  // :200
    for (const double sd : {1.0, -1.0}) {  // :202
      const double h2 = faceHd + (sd > 0 ? 0 : M_PI);  // :203
      const double ox = jsSin(h2) * 0.25, oz = jsCos(h2) * 0.25;  // :204
      const std::string AR = "ARGONAUT";
      for (int k = 0; k < 8; k++) sign(out, sgF(std::string(1, AR[k]), 0.52, 0.9, "didone", "", Rgb{0.97, 0.97, 0.95}, "self"), signPoint(bx + ox, Y1 - 0.75 - k * 0.74, bz + oz, h2));  // :205
      SignSpec hs = sgF("HOTEL", 0.3, 1.6, "didone", "", NAVY, "front"); hs.tracking = 0.12;  // :207
      sign(out, hs, signPoint(bx + ox * 1.25, Y0 + 0.3, bz + oz * 1.25, h2));
    }
  }
  {  // :210 THE VISITOR CENTER BOARD
    const double vu = cornerU + dir * 11;  // :211
    for (double d : {-3.0, 3.0}) slab(out, hy, vu + d, -0.5, H - 0.3, 0.12, 1.0, 0.12, {0.35, 0.35, 0.37}, MT);  // :212
    slab(out, hy, vu, -0.25, H + 0.6, 7.2, 1.15, 0.12, {0.9, 0.9, 0.88}, MT);  // :213
    slab(out, hy, vu, -0.45, H + 0.55, 7.3, 1.25, 0.2, {0.35, 0.35, 0.37}, MT);  // :214
    signAt(out, hy, vu, H + 1.18, -0.17, sgF("National Park Visitor Center", 0.36, 6.6, "grotesque", "bold", Rgb{0.18, 0.2, 0.22}, "front"));  // :217
    for (double d : {-2.7, -0.9, 0.9, 2.7}) {  // :216
      const V3 p0 = on(hy, vu + d, H + 1.8, -0.45), p1 = on(hy, vu + d, H + 3.0, -0.45), p2 = on(hy, vu + d, H + 2.9, 0.2);  // :217
      tube(out, p0, p1, 0.04, 5, {0.55, 0.57, 0.6}, MT);  // :218
      tube(out, p1, p2, 0.04, 5, {0.55, 0.57, 0.6}, MT);  // :219
      box(out, p2[0], p2[1] - 0.12, p2[2], 0.17, 0.09, 0.17, {0.55, 0.57, 0.6}, MT);  // :220
      box(out, p2[0], p2[1] - 0.23, p2[2], 0.1, 0.02, 0.1, WARM, EMIT);  // :221
    }
  }
  {  // :226 THE BLUE MERMAID
    const double mu = cornerU + dir * 4.0, g = groundOn(fit, hy, mu);  // :227
    const V3 p = on(hy, mu, g + 3.6, 1.35);  // :228
    const double sideHd = hy.heading + M_PI / 2;  // :229
    boxAlong(out, p[0], p[1], p[2], 1.3, 0.56, 0.15, sideHd, NAVY, MT);  // :230
    boxAlong(out, p[0], p[1], p[2], 1.2, 0.46, 0.2, sideHd, WHITE, MT);  // :231
    for (const double sd : {1.0, -1.0}) {  // :232
      const double h2 = sideHd + (sd > 0 ? 0 : M_PI);  // :233
      const double ox = jsSin(h2) * 0.21, oz = jsCos(h2) * 0.21;  // :234
      sign(out, sgF("BLUE MERMAID", 0.26, 2.2, "roman", "bold", Rgb{0.1, 0.25, 0.55}, "front"), signPoint(p[0] + ox, p[1] + 0.13, p[2] + oz, h2));  // :237
      sign(out, sgF("CHOWDER HOUSE & BAR", 0.11, 2.0, "grotesque", "bold", Rgb{0.12, 0.12, 0.14}, "front"), signPoint(p[0] + ox, p[1] - 0.25, p[2] + oz, h2));  // :238
    }
    tube(out, on(hy, mu, g + 4.3, 0.05), on(hy, mu, g + 4.15, 2.5), 0.04, 5, IRON, MT);  // :237
    slab(out, hy, mu + dir * 1.8, 0.05, g + 2.3, 1.6, 0.7, 0.05, {0.36, 0.25, 0.16}, MT);  // :239
    signAt(out, hy, mu + dir * 1.8, g + 2.65, 0.09, sgF("VISITOR CENTER", 0.13, 1.4, "grotesque", "bold", WHITE, "front"));  // :243
  }
  {  // :244 JEFFERSON
    const double nb = jsMax(1, jsRound(je.L / 10.4)), bw = je.L / nb;  // :245
    for (int b = 0; b < (int)nb; b++) for (double s : {-1.0, 1.0}) {  // :246
      const double u = (b + 0.5) * bw + s * bw * 0.24, g = groundOn(fit, je, u);  // :247
      if (g > 1.0) continue;  // :248
      domeAwning(out, je, u, 1.9, jsMax(0.9, g + 0.6) + 2.85, 0.75, NAVY, {0.07, 0.1, 0.2});  // :249
      if (s > 0 && b < (int)nb - 1) {  // :250
        const V3 lp = on(je, u + bw * 0.26, g + 2.9, 0.25);  // :251
        box(out, lp[0], lp[1], lp[2], 0.14, 0.22, 0.14, IRON, MT);  // :252
        box(out, lp[0], lp[1], lp[2], 0.1, 0.16, 0.1, WARM, EMIT);  // :253
        const V3 tp = on(je, u + bw * 0.26, g, 0.7);  // :255
        boxAlong(out, tp[0], g + 0.35, tp[2], 0.38, 0.35, 0.38, je.heading, {0.08, 0.08, 0.09}, WT);  // :256
        for (int k = 0; k < 4; k++) box(out, tp[0], g + 0.9 + k * 0.42, tp[2], 0.3 - k * 0.05, 0.16, 0.3 - k * 0.05, {0.17, 0.33, 0.14}, FT);  // :257
      }
    }
    const bool nearA = jsHypot({je.a.x - C[0], je.a.z - C[2]}) < jsHypot({je.b.x - C[0], je.b.z - C[2]});  // :261
    const double lu = nearA ? bw : je.L - bw, g = groundOn(fit, je, lu);  // :262
    const V3 p = on(je, lu, g + 4.1, 1.0);  // :263
    const double sideHd = je.heading + M_PI / 2;
    boxAlong(out, p[0], p[1], p[2], 0.75, 0.4, 0.1, sideHd, WHITE, MT);  // :264
    for (const double sd : {1.0, -1.0}) {  // :265
      const double h2 = sideHd + (sd > 0 ? 0 : M_PI);
      sign(out, sgF("ARGONAUT", 0.2, 1.35, "didone", "", NAVY, "front"), signPoint(p[0] + jsSin(h2) * 0.12, p[1] + 0.1, p[2] + jsCos(h2) * 0.12, h2));  // :270
      SignSpec hs = sgF("HOTEL", 0.12, 1.0, "didone", "", NAVY, "front"); hs.tracking = 0.2;  // :271
      sign(out, hs, signPoint(p[0] + jsSin(h2) * 0.12, p[1] - 0.2, p[2] + jsCos(h2) * 0.12, h2));
    }
    tube(out, on(je, lu, g + 4.55, 0.05), on(je, lu, g + 4.55, 1.8), 0.035, 5, IRON, MT);  // :270
  }
}

// wharf-landside.ts:285 THE LOUD SHOPFRONT
struct Shop {
  std::string name, sub;
  std::string face;  // :289 Face; empty = unset
  std::string sign;  // board box neon bulbs awning script eyebrow
  Rgb c{0, 0, 0};
  std::optional<Rgb> ink, frame, stripe;
  std::string blade;
  bool goods = false, open = false;
  double w = 1;  // shopRow's weight
};

// wharf-landside.ts:311 the hole an open loud shop needs in its wall: [u, w, h]
inline std::array<double, 3> loudOpening(double u, double w, double H) { return {u, w - 0.3, H - 1.0}; }

inline const std::array<Rgb, 8>& TEE() {  // :313
  static const std::array<Rgb, 8> t{{{0.9, 0.15, 0.15}, {0.98, 0.8, 0.2}, {0.15, 0.4, 0.8}, {0.95, 0.95, 0.95}, {0.1, 0.1, 0.12}, {0.2, 0.65, 0.35}, {0.95, 0.45, 0.65}, {0.55, 0.3, 0.7}}};
  return t;
}

// wharf-landside.ts:434 a row of lit bulbs from p0 to p1 about `step` apart
inline void bulbRow(MeshBuilder& out, const V3& p0, const V3& p1, double step, double s = 0.05, const Rgb& c = WARM) {
  const double L = jsHypot({p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]});  // :435
  const double n = jsMax(1, jsRound(L / step));  // :436
  for (int k = 0; k <= (int)n; k++) {  // :437
    const double t = k / n;
    box(out, p0[0] + (p1[0] - p0[0]) * t, p0[1] + (p1[1] - p0[1]) * t, p0[2] + (p1[2] - p0[2]) * t, s, s, s, c, EMIT);  // :439
  }
}

// wharf-landside.ts:316 one shop on edge `e`, centred `u`, `w` wide, its floor at `y`, its front `H` tall to the top of its sign
inline void loudShop(MeshBuilder& out, const Edge& e, double u, double w, double y, double H, const Shop& s, int seed = 0) {
  const Rgb frame = s.frame ? *s.frame : Rgb{0.1, 0.1, 0.11}, ink = s.ink ? *s.ink : WHITE;  // :317 (ink: signs only, kept for blade/awning colours below)
  const Rgb gl{0.22, 0.25, 0.27};  // :318
  const double sy = y + H - 0.95;  // :319
  if (s.open) {  // :320
    { sf_wharf_shops_ts::OpenSpec sp; sp.kind = "goods"; sp.seed = seed; sp.depth = 2.8; sp.back = Rgb{0.86, 0.84, 0.8}; sf_wharf_shops_ts::openFront(out, e, u, w - 0.3, y, sy - y - 0.05, sp); }  // :323
    for (double k : {-0.5, 0.5}) slab(out, e, u + k * (w - 0.3), 0.08, y, 0.12, sy - y - 0.05, 0.08, frame, MT);  // :324
    slab(out, e, u, 0.08, sy - 0.12, w - 0.3, 0.1, 0.08, frame, MT);  // :325
    slab(out, e, u, 0.12, sy - 0.3, w - 0.4, 0.16, 0.16, {0.36, 0.36, 0.38}, MT);  // :326
  } else {
    slab(out, e, u, 0.04, y, w - 0.2, 0.45, 0.1, frame, MT);  // :329
    panel(out, e, u, 0.05, y + 0.45, w - 0.3, sy - y - 0.55, gl, GT);  // :330
    for (double k : {-0.5, 0.5}) slab(out, e, u + k * (w - 0.3), 0.08, y, 0.12, sy - y - 0.05, 0.08, frame, MT);  // :331
    const double mid = jsMax(1, jsRound(w / 2.4));  // :332
    for (int k = 1; k < (int)mid; k++) panel(out, e, u - (w - 0.3) / 2 + (k * (w - 0.3)) / mid, 0.08, y + 0.45, 0.07, sy - y - 0.5, frame, MT);  // :333
    slab(out, e, u, 0.08, sy - 0.12, w - 0.3, 0.1, 0.08, frame, MT);  // :334
    const double du = u + ((seed % 2) ? 1 : -1) * jsMax(0, w / 2 - 1.0);  // :335
    slab(out, e, du, 0.06, y, 1.0, 2.25, 0.05, {0.14, 0.15, 0.16}, MT);  // :336
    panel(out, e, u, 0.07, sy - 0.32, w - 0.5, 0.06, WARM, EMIT);  // :337
    for (int r = 0; r < 2; r++) for (int k = 0; k < (int)std::floor((w - 1.6) / 0.6); k++) {  // :339
      const double uu = u - (w - 1.6) / 2 + 0.3 + k * 0.6;  // :340
      if (std::fabs(uu - du) < 0.7) continue;  // :341
      panel(out, e, uu, 0.075, y + 0.6 + r * 0.75, 0.42, 0.5, TEE()[(k + r * 3 + seed) % 8], MT);  // :342
    }
  }
  const double bw = w - 0.3, tw = w - 0.9;  // :345
  const std::string face = s.face.empty() ? std::string("grotesque") : s.face;  // :346
  const bool hasSub = !s.sub.empty();
  if (s.sign == "board") {  // :348
    slab(out, e, u, 0.1, sy, bw, 0.95, 0.14, s.c, WT);  // :349
    signAt(out, e, u, sy + (hasSub ? 0.58 : 0.47), 0.18, sgF(s.name, hasSub ? 0.36 : 0.46, tw, face.c_str(), "bold", ink, "front"));  // :350
    if (hasSub) signAt(out, e, u, sy + 0.2, 0.18, sgF(s.sub, 0.15, tw, "grotesque", "bold", ink, "front"));  // :351
  } else if (s.sign == "box") {  // :353
    slab(out, e, u, 0.25, sy - 0.05, bw, 1.05, 0.45, s.c, MT);  // :354
    slab(out, e, u, 0.48, sy + 0.02, bw - 0.12, 0.91, 0.02, s.c, EMIT);  // :355
    signAt(out, e, u, sy + (hasSub ? 0.6 : 0.47), 0.5, sgF(s.name, hasSub ? 0.38 : 0.5, tw, face.c_str(), "bold", ink, "back"));  // :356
    if (hasSub) signAt(out, e, u, sy + 0.2, 0.5, sgF(s.sub, 0.15, tw, "grotesque", "bold", ink, "back"));  // :357
  } else if (s.sign == "neon") {  // :360
    slab(out, e, u, 0.1, sy - 0.05, bw, 1.05, 0.12, {0.06, 0.06, 0.08}, MT);  // :361
    signAt(out, e, u, sy + (hasSub ? 0.6 : 0.47), 0.17, sgF(s.name, hasSub ? 0.4 : 0.5, tw, (s.face.empty() ? "script" : s.face.c_str()), "", s.c, "self"));  // :362
    if (hasSub) signAt(out, e, u, sy + 0.2, 0.17, sgF(s.sub, 0.15, tw, "grotesque", "bold", s.c, "self"));  // :363
    const Rgb n2 = s.stripe ? *s.stripe : s.c;  // :365
    slab(out, e, u, 0.17, sy - 0.0, bw - 0.12, 0.035, 0.03, n2, EMIT);  // :366
    slab(out, e, u, 0.17, sy + 0.92, bw - 0.12, 0.035, 0.03, n2, EMIT);  // :367
    for (double k : {-0.5, 0.5}) slab(out, e, u + k * (bw - 0.12), 0.17, sy, 0.035, 0.95, 0.03, n2, EMIT);  // :368
  } else if (s.sign == "bulbs") {  // :371
    slab(out, e, u, 0.12, sy - 0.1, bw, 1.15, 0.18, s.c, MT);  // :372
    signAt(out, e, u, sy + (hasSub ? 0.6 : 0.47), 0.23, sgF(s.name, hasSub ? 0.36 : 0.44, tw - 0.3, face.c_str(), "bold", ink, "front"));  // :373
    if (hasSub) signAt(out, e, u, sy + 0.2, 0.23, sgF(s.sub, 0.14, tw - 0.3, "grotesque", "bold", ink, "front"));  // :374
    const double L0 = u - bw / 2 + 0.1, L1 = u + bw / 2 - 0.1;  // :375
    bulbRow(out, on(e, L0, sy - 0.02, 0.23), on(e, L1, sy - 0.02, 0.23), 0.22);  // :376
    bulbRow(out, on(e, L0, sy + 0.98, 0.23), on(e, L1, sy + 0.98, 0.23), 0.22);  // :377
    bulbRow(out, on(e, L0, sy - 0.02, 0.23), on(e, L0, sy + 0.98, 0.23), 0.22);  // :378
    bulbRow(out, on(e, L1, sy - 0.02, 0.23), on(e, L1, sy + 0.98, 0.23), 0.22);  // :379
  } else if (s.sign == "awning") {  // :382
    const Rgb st = s.stripe ? *s.stripe : WHITE;
    const double ay = sy + 0.25, d = 1.3;  // :383
    const double n = jsMax(3, jsRound(bw / 0.5));  // :384
    for (int k = 0; k < (int)n; k++) {  // :385
      const double u0 = u - bw / 2 + (bw * k) / n, u1 = u - bw / 2 + (bw * (k + 1)) / n;  // :386
      out.quad({{on(e, u0, ay + 0.75, 0.05), on(e, u1, ay + 0.75, 0.05), on(e, u1, ay, d), on(e, u0, ay, d)}}, {e.nx * 0.6, 0.8, e.nz * 0.6}, UVQ, k % 2 ? st : s.c, WT);  // :387
      slab(out, e, (u0 + u1) / 2, d, ay - 0.35, u1 - u0, 0.35, 0.03, k % 2 ? st : s.c, WT);  // :388
    }
    slab(out, e, u, d + 0.03, ay - 0.33, bw * 0.8, 0.3, 0.02, s.c, WT);  // :390
    signAt(out, e, u, ay - 0.18, d + 0.06, sgF(s.name, 0.18, bw * 0.75, "grotesque", "bold", ink, "front"));  // :391
    slab(out, e, u, 0.08, ay + 0.85, bw, 0.75, 0.1, s.c, WT);  // :393
    signAt(out, e, u, ay + 1.22, 0.14, sgF(s.name, 0.38, tw, face.c_str(), "bold", ink, "front"));  // :394
  } else if (s.sign == "script") {  // :396
    {
      SignSpec ss = sgF(s.name, 0.6, tw, (s.face.empty() ? "script" : s.face.c_str()), "", s.c, "self"); ss.halo = Rgb{0.05, 0.05, 0.06};  // :398
      signAt(out, e, u, sy + 0.5, 0.06, ss);
    }
    if (hasSub) signAt(out, e, u, sy + 0.05, 0.06, sgF(s.sub, 0.15, tw, "grotesque", "bold", s.c, "self"));  // :399
  } else if (s.sign == "eyebrow") {  // :401
    slab(out, e, u, 0.6, sy + 0.05, bw, 0.3, 1.2, s.c, MT);  // :403
    slab(out, e, u, 0.6, sy + 0.03, bw - 0.2, 0.02, 1.1, WARM, EMIT);  // :404
    std::string up = s.name; for (auto& ch : up) ch = (char)std::toupper((unsigned char)ch);  // :405 toUpperCase
    signAt(out, e, u, sy + 0.2, 1.22, sgF(up, 0.17, tw, "grotesque", "bold", ink, "back"));  // :405
    signAt(out, e, u, sy + 0.62, 0.06, sgF(s.name, 0.4, tw, face.c_str(), "bold", s.c, "self"));  // :406
  }
  if (!s.blade.empty()) {  // :410
    const double bu = u + ((seed % 2) ? -1 : 1) * (w / 2 - 0.4);  // :412
    const V3 p = on(e, bu, y + H + 0.2, 0.95);
    const double hd = e.heading + M_PI / 2;  // :413
    tube(out, on(e, bu, y + H + 0.85, 0.02), on(e, bu, y + H + 0.85, 1.75), 0.03, 4, {0.1, 0.1, 0.1}, MT);  // :414
    boxAlong(out, p[0], p[1], p[2], 0.75, 0.55, 0.06, hd, s.c, MT);  // :415
    for (const double sd : {1.0, -1.0}) {  // :416
      const double h2 = hd + (sd > 0 ? 0 : M_PI);  // :417
      sign(out, sgF(s.blade, 0.24, 1.3, face.c_str(), "bold", ink, "front"), signPoint(p[0] + jsSin(h2) * 0.07, p[1], p[2] + jsCos(h2) * 0.07, h2));  // :418
    }
  }
  if (s.goods) {  // :421
    const double ru = u + ((seed % 2) ? -1 : 1) * jsMin(w / 2 - 0.9, 1.3);  // :423
    for (double k : {-0.6, 0.6}) slab(out, e, ru + k, 0.75, y, 0.05, 1.6, 0.05, {0.6, 0.6, 0.62}, MT);  // :424
    slab(out, e, ru, 0.75, y + 1.55, 1.25, 0.05, 0.05, {0.6, 0.6, 0.62}, MT);  // :425
    for (int k = 0; k < 6; k++) slab(out, e, ru - 0.5 + k * 0.2, 0.75, y + 0.75, 0.05, 0.75, 0.6, TEE()[(k + seed) % 8], WT);  // :426
    const V3 ap = on(e, u - ((seed % 2) ? -1 : 1) * jsMin(w / 2 - 0.6, 1.4), y, 1.1);  // :427
    boxAlong(out, ap[0], y + 0.5, ap[2], 0.3, 0.5, 0.18, e.heading, {0.12, 0.12, 0.13}, WT);  // :428
    boxAlong(out, ap[0] + e.nx * 0.19, y + 0.55, ap[2] + e.nz * 0.19, 0.25, 0.38, 0.01, e.heading, TEE()[(seed + 3) % 8], WT);  // :429
  }
}

// wharf-landside.ts:444 lay `shops` along edge `e` from `u0` to `u1`, widths in proportion to their `w` weights
inline void shopRow(MeshBuilder& out, const Edge& e, double u0, double u1, double y, double H, const std::vector<Shop>& shops, int seed = 0) {
  double tot = 0;
  for (const Shop& s : shops) tot += s.w;  // :445
  double u = u0;  // :446
  for (size_t k = 0; k < shops.size(); k++) {  // :447
    const double w = ((u1 - u0) * shops[k].w) / tot;  // :448
    if (w > 2.2) loudShop(out, e, u + w / 2, w - 0.15, y, H, shops[k], seed + (int)k);  // :449
    slab(out, e, u, 0.06, y, 0.3, H + 0.05, 0.14, {0.85, 0.84, 0.8}, CT);  // :451
    u += w;  // :452
  }
  slab(out, e, u1, 0.06, y, 0.3, H + 0.05, 0.14, {0.85, 0.84, 0.8}, CT);  // :454
}

// wharf-landside.ts:458 the holes `shopRow` with the same arguments needs cut in its wall
inline std::vector<std::array<double, 3>> shopRowHoles(double u0, double u1, double H, const std::vector<Shop>& shops) {
  double tot = 0;
  for (const Shop& s : shops) tot += s.w;  // :459
  std::vector<std::array<double, 3>> holes;  // :460
  double u = u0;  // :461
  for (const Shop& s : shops) {  // :462
    const double w = ((u1 - u0) * s.w) / tot;  // :463
    if (w > 2.2 && s.open) holes.push_back(loudOpening(u + w / 2, w - 0.15, H));  // :464
    u += w;  // :465
  }
  return holes;
}

// wharf-landside.ts:471 the indices of `ring`'s edges that are NOT pieces of the straight front `e`
inline std::vector<int> offFront(const Ring& ring, const Edge& e) {
  std::vector<int> r;
  for (int i = 0; i < (int)ring.size(); i++) {  // :472
    const EdgeAt q = edgeAt(ring, i);
    const bool onLine = std::fabs((q.mid.x - e.a.x) * e.nx + (q.mid.z - e.a.z) * e.nz) < 1.5;  // :474
    if (!(onLine && q.nx * e.nx + q.nz * e.nz > 0.9)) r.push_back(i);  // :475
  }
  return r;
}

// wharf-landside.ts:480 the world bearing (degrees) an edge faces, for a claimed building whose manifest `front` is `front`
inline double bearingOf(const Edge& e, double front) {
  return std::fmod(std::fmod(front - (jsAtan2(e.nx, -e.nz) * 180) / M_PI, 360) + 360, 360);
}
inline bool nearB(double a, double b, double tol = 25) { return std::fabs(std::fmod(a - b + 540, 360) - 180) < tol; }  // :483 (JS `near`)

// wharf-landside.ts:486 lift everything a builder draws to the street's level at its front
inline void graded(MeshBuilder& out, const Fit& fit, const std::function<void(MeshBuilder&, const Fit&)>& build, const Rgb& skirt = {0.42, 0.4, 0.38}) {
  const double g = fit.grade ? *fit.grade : 0;  // :488
  if (std::fabs(g) < 0.1) { build(out, fit); return; }  // :489
  const size_t v0 = out.positions.size() / 3, s0 = out.signs.size();  // :490
  Fit f2 = fit;  // :492
  f2.grade = 0;
  if (fit.groundAt) { const auto ga = fit.groundAt; f2.groundAt = [ga, g](double x, double z) { return ga(x, z) - g; }; }
  build(out, f2);
  for (size_t i = v0; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += g;  // :493
  for (size_t i = s0; i < out.signs.size(); i++) out.signs[i].y += g;  // :494
  if (g > 0 && fit.ring) { TowerFace f; f.kind = FaceKind::blank; f.wall = skirt; f.material = "concrete"; faceBand(out, towerRing(fit), 0, g + 0.05, f); }  // :496
}

// helper for the Shop literals below (TS object literals): S(name, sub, sign, c, ink, stripe, blade, goods, w, open)
inline Shop S(const char* name, const char* sub, const char* sign, const Rgb& c, std::optional<Rgb> ink = std::nullopt, std::optional<Rgb> stripe = std::nullopt,
              const char* blade = "", bool goods = false, double w = 1, bool open = false, const char* face = "") {
  Shop s; s.name = name; s.sub = sub; s.sign = sign; s.c = c; s.ink = ink; s.stripe = stripe; s.blade = blade; s.goods = goods; s.w = w; s.open = open; s.face = face;
  return s;
}

// wharf-landside.ts:500 a string of festoon bulbs sagging from p0 to p1
inline void festoon(MeshBuilder& out, const V3& p0, const V3& p1, double sag, double step = 0.6, const Rgb& c = WARM) {
  const double L = jsHypot({p1[0] - p0[0], p1[2] - p0[2]});  // :501
  const double n = jsMax(2, jsRound(L / step));  // :502
  const double tx = (p1[0] - p0[0]) / jsOr1(L), tz = (p1[2] - p0[2]) / jsOr1(L);  // :503
  auto P = [&](double t) -> V3 { return {p0[0] + (p1[0] - p0[0]) * t, p0[1] + (p1[1] - p0[1]) * t - sag * 4 * t * (1 - t), p0[2] + (p1[2] - p0[2]) * t}; };  // :504
  for (int k = 0; k < (int)n; k++) {  // :505
    const V3 a = P(k / n), b = P((k + 1) / n);  // :506
    out.quad({{a, b, {b[0], b[1] - 0.025, b[2]}, {a[0], a[1] - 0.025, a[2]}}}, {-tz, 0, tx}, UVQ, {0.08, 0.08, 0.08}, MT);  // :507
    const V3 m = b;
    const double r = 0.06;  // :508
    out.quad({{{m[0] - tx * r, m[1] - 0.16, m[2] - tz * r}, {m[0] + tx * r, m[1] - 0.16, m[2] + tz * r}, {m[0] + tx * r, m[1] - 0.04, m[2] + tz * r}, {m[0] - tx * r, m[1] - 0.04, m[2] - tz * r}}}, {-tz, 0, tx}, UVQ, c, EMIT);  // :509
    out.quad({{{m[0] + tz * r, m[1] - 0.16, m[2] - tx * r}, {m[0] - tz * r, m[1] - 0.16, m[2] + tx * r}, {m[0] - tz * r, m[1] - 0.04, m[2] + tx * r}, {m[0] + tz * r, m[1] - 0.04, m[2] - tx * r}}}, {tx, 0, tz}, UVQ, c, EMIT);  // :510
  }
}

// wharf-landside.ts:515 a line of triangular pennants sagging from p0 to p1
inline void pennants(MeshBuilder& out, const V3& p0, const V3& p1, double sag, const std::vector<Rgb>& cols) {
  const double L = jsHypot({p1[0] - p0[0], p1[2] - p0[2]});  // :516
  const double n = jsMax(2, jsRound(L / 0.45));  // :517
  const double tx = (p1[0] - p0[0]) / L, tz = (p1[2] - p0[2]) / L;  // :518
  auto P = [&](double t) -> V3 { return {p0[0] + (p1[0] - p0[0]) * t, p0[1] + (p1[1] - p0[1]) * t - sag * 4 * t * (1 - t), p0[2] + (p1[2] - p0[2]) * t}; };
  for (int k = 0; k < (int)n; k++) {  // :519
    const double t0 = k / n, t1 = (k + 0.8) / n, tm = (t0 + t1) / 2;  // :520
    const V3 a = P(t0), b = P(t1), m = P(tm);  // :522
    const V3 tip{m[0], m[1] - 0.4, m[2]};  // :523
    out.quad({{a, b, tip, tip}}, {-tz, 0, tx}, UVQ, cols[k % cols.size()], WT);  // :524
    out.quad({{b, a, tip, tip}}, {tz, 0, -tx}, UVQ, cols[k % cols.size()], WT);  // :525
  }
  for (int k = 0; k < (int)n; k++) tube(out, P(k / n), P((k + 1) / n), 0.01, 3, {0.2, 0.2, 0.2}, MT);  // :527
}

// wharf-landside.ts:534 a café table, two chairs and (sometimes) a market umbrella
inline void cafeSet(MeshBuilder& out, double x, double z, double y, const Rgb* umb, const Rgb& chair = {0.12, 0.12, 0.13}) {
  if (fine::cafe(out, x, y, z, 0, 0.65, {0.85, 0.85, 0.83}, chair, umb)) return;   // (port) furniture_marks.hpp
  prism(out, x, z, y, y + 0.72, 0.035, 6, {0.15, 0.15, 0.15}, MT);  // :535
  prism(out, x, z, y + 0.72, y + 0.75, 0.4, 10, {0.85, 0.85, 0.83}, MT);  // :536
  for (double s : {-1.0, 1.0}) {  // :537
    box(out, x + s * 0.65, y + 0.23, z, 0.2, 0.22, 0.2, chair, MT);  // :538
    box(out, x + s * 0.83, y + 0.65, z, 0.03, 0.22, 0.2, chair, MT);  // :539
  }
  if (umb) {  // :541
    prism(out, x, z, y + 0.75, y + 2.45, 0.025, 5, {0.75, 0.75, 0.75}, MT);  // :542
    prism(out, x, z, y + 2.05, y + 2.45, 1.25, 8, *umb, WT, 0.05);  // :543
  }
}

// wharf-landside.ts:548 a big square planter of shrubs and flowers
inline void planter(MeshBuilder& out, double x, double z, double y, double r, const Rgb& box0 = {0.3, 0.22, 0.16}) {
  if (r < 1.3 && fine::mark(out, fine::FLOWER_BOX + fine::pick(x + z, 4), x, y, z, 0, {1, 1, 1}, {1, 1, 1}, 1, r / .6)) return;   // (port)
  box(out, x, y + 0.3, z, r, 0.3, r, box0, WT);  // :549
  box(out, x, y + 0.75, z, r * 0.85, 0.25, r * 0.85, {0.2, 0.38, 0.16}, FT);  // :550
  for (int k = 0; k < 5; k++) {  // :551
    const double a = k * 1.3;  // :552
    box(out, x + jsCos(a) * r * 0.5, y + 1.0, z + jsSin(a) * r * 0.5, 0.12, 0.08, 0.12, TEE()[(k * 3) % 8], FT);  // :553
  }
}

// wharf-landside.ts:566 ANCHOR'S LANDING's GARAGE
inline void anchorsLandingGarage(MeshBuilder& out, const Fit& fit) {
  const double FRONT = 351;  // :567
  const Ring ring = towerRing(fit);  // :568
  const double G = 4.4, DECK = 2.75;
  const int ND = 4;
  const double H = G + ND * DECK + 0.9;  // :569
  const Rgb SLAT{0.9, 0.91, 0.9}, DECKC{0.72, 0.72, 0.7}, DARK{0.22, 0.23, 0.24};  // :570
  const std::array<Rgb, 4> ACC{{{0.93, 0.5, 0.18}, {0.96, 0.78, 0.22}, {0.2, 0.42, 0.75}, {0.5, 0.7, 0.88}}};  // :571
  blankBand(out, offsetRing(ring, -0.6), G, H, DARK, "concrete");  // :573
  blankBand(out, ring, 0, G, {0.86, 0.85, 0.82}, "stucco");  // :574
  for (int k = 0; k <= ND; k++) blankBand(out, offsetRing(ring, -0.1), G + k * DECK - 0.35, G + k * DECK, DECKC, "concrete");  // :575
  capPolygon(out, offsetRing(ring, -0.6), H - 0.9, {0.45, 0.45, 0.45}, CT);  // :576
  blankBand(out, ring, H - 0.9, H, SLAT, "metal");  // :577
  for (int i = 0; i < (int)ring.size(); i++) {  // :579
    const Edge e = edgeAt(ring, i);  // :580
    if (e.L < 3) continue;  // :581
    const int n = (int)std::floor(e.L / 0.42);  // :582
    for (int k = 0; k < n; k++) {  // :583
      const double u = (k + 0.5) * (e.L / n);  // :584
      const long long run = (long long)std::floor(k / 5.0) * 7 + (long long)i * 13;  // :585
      const uint32_t hsh = (uint32_t)((uint64_t)run * 2654435761ULL);  // :586 (run * 2654435761 >>> 0)
      const bool acc = hsh % 7 < 2;
      const Rgb c = acc ? ACC[(size_t)((uint32_t)run >> 3) % ACC.size()] : SLAT;
      for (int d = 0; d < ND; d++) {  // :587
        const Rgb c2 = ((d + run) % 3 == 0 && acc) ? SLAT : c;  // :588
        panel(out, e, u, 0.1, G + d * DECK, 0.16, DECK - 0.35, c2, MT);  // :589
      }
      if (k % 6 == 0) for (int d = 1; d <= ND; d++) panel(out, e, u, -0.45, G + d * DECK - 0.42, 1.6, 0.05, {0.95, 0.97, 1.0}, EMIT);  // :592
    }
  }
  int iJeff = -1, iJones = -1, iBeach = -1, iLane = -1;  // :596
  for (int i = 0; i < (int)ring.size(); i++) {  // :597
    const Edge e = edgeAt(ring, i);
    const double b = bearingOf(e, FRONT);  // :598
    if (e.L < 8) continue;  // :599
    if (nearB(b, 351) && (iJeff < 0 || e.L > edgeAt(ring, iJeff).L)) iJeff = i;  // :600
    if (nearB(b, 81) && (iJones < 0 || e.L > edgeAt(ring, iJones).L)) iJones = i;  // :601
    if (nearB(b, 171) && (iBeach < 0 || e.L > edgeAt(ring, iBeach).L)) iBeach = i;  // :602
    if (nearB(b, 261) && (iLane < 0 || e.L > edgeAt(ring, iLane).L)) iLane = i;  // :603
  }
  const Rgb ORANGE{0.86, 0.42, 0.14}, WOOD{0.62, 0.38, 0.2};  // :605
  if (iJeff >= 0) {  // :606
    const Edge e = edgeAt(ring, iJeff);  // :607
    slab(out, e, e.L / 2, 0.12, G - 0.6, e.L, 0.6, 0.2, ORANGE, WT);  // :609
    shopRow(out, e, 0.6, e.L - 0.6, 0, G - 0.6, {  // :610
      S("IT'SUGAR", "", "box", Rgb(Rgb{0.85, 0.12, 0.45}), Rgb(WHITE), std::nullopt, "IT'SUGAR", false, 1.5, false, "grotesque"),
      S("California City Wear", "SWEATSHIRTS \xC2\xB7"" HATS \xC2\xB7"" GIFTS", "board", Rgb(Rgb{0.12, 0.3, 0.62}), Rgb(WHITE), std::nullopt, "", true, 1.3, false, ""),
      S("Little Sweet", "BOBA \xC2\xB7"" TEA \xC2\xB7"" DESSERTS", "neon", Rgb(Rgb{1.0, 0.45, 0.75}), std::nullopt, Rgb(Rgb{0.4, 0.9, 1.0}), "", false, 1.0, false, ""),
      S("SAN FRANCISCO", "3 T-SHIRTS FOR $20", "bulbs", Rgb(Rgb{0.95, 0.8, 0.15}), Rgb(Rgb{0.75, 0.08, 0.08}), std::nullopt, "", true, 1.2, false, "block"),
    }, 3);  // :616
    slab(out, e, e.L - 1.2, 0.3, G + 0.2, 2.2, 1.0, 0.2, WOOD, WT);  // :618
    signAt(out, e, e.L - 1.2, G + 0.7, 0.42, sgF("ANCHOR'S LANDING", 0.2, 2.0, "slab", "bold", WHITE, "back"));  // :619
  }
  if (iLane >= 0) {  // :621
    const Edge e = edgeAt(ring, iLane);  // :622
    slab(out, e, e.L / 2, 0.12, G - 0.6, e.L, 0.6, 0.2, ORANGE, WT);  // :623
    shopRow(out, e, 0.6, jsMin(e.L - 0.6, 46), 0, G - 0.6, {  // :624
      S("MAGNETS & GIFTS", "", "board", Rgb(Rgb{0.95, 0.85, 0.2}), Rgb(Rgb{0.1, 0.2, 0.5}), std::nullopt, "", true, 1, false, "block"),
      S("Crab Shack", "CRAB \xC2\xB7"" CHOWDER \xC2\xB7"" SHRIMP", "awning", Rgb(Rgb{0.8, 0.12, 0.1}), std::nullopt, Rgb(WHITE), "", false, 1, false, "slab"),
      S("Fog City Sweats", "", "neon", Rgb(Rgb{0.3, 0.85, 1.0}), std::nullopt, std::nullopt, "", false, 1, false, "brush"),
      S("CANDY", "TAFFY \xC2\xB7"" FUDGE", "bulbs", Rgb(Rgb{0.92, 0.3, 0.6}), Rgb(WHITE), std::nullopt, "", false, 1, false, "block"),
      S("PHONE CASES", "", "box", Rgb(Rgb{0.1, 0.1, 0.12}), Rgb(Rgb{0.3, 1.0, 0.5}), std::nullopt, "", false, 1, false, ""),
      S("Ice Cream", "", "script", Rgb(Rgb{1.0, 0.55, 0.8}), std::nullopt, std::nullopt, "", false, 1, false, ""),
    }, 7);  // :631
    for (double u = 4; u < jsMin(e.L, 46); u += 5) festoon(out, on(e, u, G + 0.9, 0.05), on(e, u + 2.5, G + 0.9, 5.2), 0.5);  // :633
  }
  if (iJones >= 0) {  // :635
    const Edge e = edgeAt(ring, iJones);  // :636
    {
      SignSpec ss = sgF("ANCHOR'S LANDING", 1.1, e.L * 0.75, "slab", "bold", Rgb{0.24, 0.26, 0.3}, "front"); ss.tracking = 0.1;  // :638
      signAt(out, e, e.L / 2, H - 0.45, 0.1, ss);
    }
    shopRow(out, e, 1, e.L * 0.55, 0, G - 0.2, {  // :639
      S("The Wharf Store", "", "awning", Rgb(Rgb{0.1, 0.3, 0.6}), std::nullopt, Rgb(WHITE), "", false, 1, false, ""),
      S("SOUVENIRS", "SAN FRANCISCO", "board", Rgb(Rgb{0.92, 0.2, 0.15}), Rgb(WHITE), std::nullopt, "", true, 1, false, "block"),
    }, 11);  // :642
  }
  if (iBeach >= 0) {  // :644
    const Edge e = edgeAt(ring, iBeach);  // :645
    double jonesEnd = 1.8;  // :647
    if (iJones >= 0) {
      const Edge ej = edgeAt(ring, iJones);
      jonesEnd = jsHypot({e.a.x - ej.mid.x, e.a.z - ej.mid.z}) < jsHypot({e.b.x - ej.mid.x, e.b.z - ej.mid.z}) ? 1.8 : e.L - 1.8;
    }
    slab(out, e, jonesEnd, -2.0, 0, 3.6, H + 1.2, 4.4, {0.93, 0.78, 0.22}, ST);  // :648
    const double pu = e.L * 0.62;  // :649
    slab(out, e, pu, 0.02, 0, 6.5, 3.2, 0.06, {0.08, 0.08, 0.09}, MT);  // :650
    slab(out, e, pu, 0.15, 3.2, 6.8, 0.9, 0.2, {0.55, 0.85, 0.4}, MT);  // :651
    signAt(out, e, pu, 3.65, 0.27, sgF("PARKING \xC2\xB7 EXIT", 0.42, 6.2, "block", "", Rgb{0.85, 0.1, 0.1}, "back"));  // :652
    shopRow(out, e, pu + 4, jsMin(e.L - 4, pu + 18), 0, G - 0.2, {  // :653
      S("Avis", "", "box", Rgb(Rgb{0.85, 0.08, 0.12}), Rgb(WHITE), std::nullopt, "", false, 1, false, ""),
      S("Hertz", "", "box", Rgb(Rgb{0.98, 0.82, 0.1}), Rgb(Rgb{0.08, 0.08, 0.08}), std::nullopt, "", false, 1, false, ""),
    }, 13);  // :656
  }
}

// wharf-landside.ts:664 The loud court shops
inline const std::vector<Shop>& COURT_SHOPS() {
  static const std::vector<Shop> v = {
    S("Quickly", "BOBA \xC2\xB7"" SNACKS", "neon", Rgb(Rgb{0.4, 1.0, 0.55}), std::nullopt, Rgb(Rgb{1.0, 0.5, 0.8}), "", false, 1, false, "brush"),  // :665
    S("SF SWEATSHIRTS", "2 FOR $25", "bulbs", Rgb(Rgb{0.12, 0.35, 0.75}), Rgb(Rgb{1.0, 0.9, 0.3}), std::nullopt, "", true, 1, false, "block"),  // :666
    S("Surisan", "KOREAN \xC2\xB7"" SEAFOOD", "awning", Rgb(Rgb{0.95, 0.75, 0.15}), Rgb(Rgb{0.4, 0.15, 0.05}), Rgb(Rgb{0.55, 0.25, 0.1}), "", false, 1, false, "slab"),  // :667
    S("GOLDEN GATE GIFTS", "", "box", Rgb(Rgb{0.85, 0.2, 0.1}), Rgb(Rgb{1.0, 0.92, 0.6}), std::nullopt, "GIFTS", false, 1, false, "condensed"),  // :668
    S("Spy Shop", "CAMERAS \xC2\xB7"" GADGETS", "neon", Rgb(Rgb{1.0, 0.3, 0.3}), std::nullopt, Rgb(Rgb{0.3, 0.7, 1.0}), "", false, 1, false, "grotesque"),  // :669
    S("CHOWDER", "IN A SOURDOUGH BOWL", "board", Rgb(Rgb{0.96, 0.94, 0.85}), Rgb(Rgb{0.15, 0.3, 0.55}), std::nullopt, "CHOWDER", false, 1, false, "slab"),  // :670
    S("FUDGE", "", "awning", Rgb(Rgb{0.45, 0.22, 0.12}), Rgb(Rgb{0.98, 0.9, 0.7}), Rgb(Rgb{0.95, 0.88, 0.7}), "", false, 1, false, "roman"),  // :671
    S("HATS \xC2\xB7"" SUNGLASSES", "", "box", Rgb(Rgb{0.08, 0.08, 0.1}), Rgb(Rgb{1.0, 0.85, 0.15}), std::nullopt, "", true, 1, false, ""),  // :672
    S("Alcatraz Tours", "TICKETS HERE", "board", Rgb(Rgb{0.92, 0.45, 0.12}), Rgb(WHITE), std::nullopt, "TOURS", false, 1, false, "block"),  // :673
    S("Ice Cream", "SHAKES \xC2\xB7"" CONES", "script", Rgb(Rgb{1.0, 0.6, 0.85}), std::nullopt, std::nullopt, "", false, 1, false, ""),  // :674
    S("ART GALLERY", "", "board", Rgb(Rgb{0.1, 0.1, 0.11}), Rgb(Rgb{0.95, 0.95, 0.92}), std::nullopt, "", false, 1, false, "didone"),  // :675
    S("Magnets 5 for $10", "", "bulbs", Rgb(Rgb{0.95, 0.85, 0.2}), Rgb(Rgb{0.75, 0.1, 0.1}), std::nullopt, "", true, 1, false, "block"),  // :676
  };
  return v;
}

// wharf-landside.ts:689 THE COURTYARD BY MARRIOTT, 580 Beach Street
inline void anchorCourtHotel(MeshBuilder& out, const Fit& fit) {
  const double FRONT = 171;  // :690
  const Ring ring = towerRing(fit);  // :691
  const double G = 4.2, H = 12.6;  // :692
  const Rgb CREAM{0.92, 0.88, 0.77}, TRIM{0.97, 0.96, 0.92};  // :693
  blankBand(out, ring, 0, G, {0.88, 0.84, 0.74}, "stucco");  // :694
  { TowerFace f; f.kind = FaceKind::bays; f.wall = CREAM; f.glass = Rgb{0.2, 0.32, 0.36}; f.floor = (H - 0.6 - G) / 3; f.pitch = 4.2; TowerFace::Bay by; by.depth = 0.6; f.bay = by; f.material = "stucco"; faceBand(out, ring, G, H - 0.6, f); }  // :695
  blankBand(out, offsetRing(ring, 0.15), H - 0.6, H, TRIM, "stucco");  // :696
  blankBand(out, offsetRing(ring, 0.12), G - 0.25, G, TRIM, "stucco");  // :697
  capPolygon(out, ring, H, {0.5, 0.48, 0.45}, CT);  // :698
  int west = -1;
  double westD = -INFINITY;  // :700
  for (int i = 0; i < (int)ring.size(); i++) {  // :701
    const Edge e = edgeAt(ring, i);  // :702
    if (e.L < 6 || !nearB(bearingOf(e, FRONT), 261)) continue;  // :703
    const double d = e.mid.x * e.nx + e.mid.z * e.nz;  // :704
    if (d > westD) { westD = d; west = i; }  // :705
  }
  int k = 0;  // :707
  const std::vector<Shop>& CS = COURT_SHOPS();
  for (int i = 0; i < (int)ring.size(); i++) {  // :708
    const Edge e = edgeAt(ring, i);
    const double b = bearingOf(e, FRONT);  // :709
    if (e.L < 5) continue;  // :710
    if (nearB(b, 171)) {  // :711
      if (e.L > 26) {  // :713
        slab(out, e, e.L / 2, 1.3, 3.4, 5.5, 0.35, 2.6, {0.2, 0.36, 0.4}, MT);  // :714
        slab(out, e, e.L / 2, 0.03, 0, 3.0, 2.8, 0.05, {0.2, 0.24, 0.26}, GT);  // :715
        {
          SignSpec ss = sgF("COURTYARD", 0.42, 5.0, "grotesque", "bold", Rgb{0.2, 0.36, 0.4}, "back"); ss.tracking = 0.12;  // :716
          signAt(out, e, e.L / 2, 5.0, 0.08, ss);
        }
        signAt(out, e, e.L / 2, 4.5, 0.08, sgF("Marriott", 0.26, 2.2, "script", "", Rgb{0.25, 0.25, 0.28}, "back"));  // :717
        shopRow(out, e, 0.5, e.L / 2 - 3.4, 0, G - 0.3, {S("Anchorage Liquor", "BEER \xC2\xB7"" WINE \xC2\xB7"" SNACKS", "neon", Rgb(Rgb{1.0, 0.2, 0.2}), std::nullopt, Rgb(Rgb{0.3, 0.6, 1.0}), "", false, 1, false, "brush")}, 1);  // :718
        shopRow(out, e, e.L / 2 + 3.4, e.L - 0.5, 0, G - 0.3, {S("TALK Schools", "ENGLISH LANGUAGE", "board", Rgb(Rgb{0.1, 0.35, 0.55}), Rgb(WHITE), std::nullopt, "", false, 1, false, "")}, 2);  // :719
      } else {
        shopRow(out, e, 0.4, e.L - 0.4, 0, G - 0.3, {S("Fisherman's Pizza", "MOST FAMOUS PIZZA \xC2\xB7"" PASTA \xC2\xB7"" HAMBURGERS", "awning", Rgb(Rgb{0.82, 0.1, 0.08}), Rgb(WHITE), Rgb(Rgb{0.98, 0.8, 0.15}), "", false, 1, false, "slab")}, 4);  // :722
        for (double u = 3; u < e.L - 2; u += 4.5) {  // :724
          const V3 p = on(e, u, 0, 3.0);  // :725
          const Rgb um{0.96, 0.62, 0.72};
          cafeSet(out, p[0], p[2], 0, &um);  // :726
        }
      }
    } else if (i == west) {  // :729
      const double extra = jsMax(0, jsRound(e.L / 5.5) - 2);  // :730
      std::vector<Shop> sh = {
        S("Fisherman's Pizza", "PASTA \xC2\xB7"" HAMBURGERS", "awning", Rgb(Rgb{0.82, 0.1, 0.08}), Rgb(WHITE), Rgb(Rgb{0.98, 0.8, 0.15}), "", false, 1, false, "slab"),  // :732
        S("Quickly", "BOBA TEA", "box", Rgb(Rgb{0.2, 0.7, 0.35}), Rgb(WHITE), std::nullopt, "", false, 1, false, ""),  // :733
      };
      for (int j = 0; j < (int)extra; j++) sh.push_back(CS[(j * 7 + 3) % CS.size()]);  // :734
      shopRow(out, e, 0.4, e.L - 0.4, 0, G - 0.3, sh, 5);  // :731
    } else {
      const double n = jsMax(1, jsRound(e.L / 5.5));  // :739
      std::vector<Shop> shops;  // :740
      for (int j = 0; j < (int)n; j++) { shops.push_back(CS[(size_t)(k * 5 + i) % CS.size()]); k++; }
      shopRow(out, e, 0.3, e.L - 0.3, 0, G - 0.2, shops, k);  // :741
      for (double u = 2; u < e.L - 1; u += 4) festoon(out, on(e, u, G + 0.6, 0.05), on(e, u + 2, G + 1.2, 4.5), 0.35);  // :742
    }
  }
}

// wharf-landside.ts:747 a run of court shops laid against a wall another builder owns
inline void courtWall(MeshBuilder& out, const Fit& fit, const std::vector<Shop>& shops, int seed, bool flags = false) {
  const double hx = fit.hx;  // :749
  const Edge e = edgeAt(Ring{{hx, 0}, {-hx, 0}}, 0);  // :750
  shopRow(out, e, 0.2, e.L - 0.2, 0, 4.0, shops, seed);  // :751
  for (double u = 2; u < e.L - 1; u += 4) festoon(out, on(e, u, 4.6, 0.05), on(e, u + 1.5, 5.2, 4.0), 0.35);  // :752
  if (flags) for (double u = 3; u < e.L - 2; u += 5) pennants(out, on(e, u, 6.2, 0.05), on(e, u - 1.5, 6.6, 5.5), 0.4, {{0.85, 0.12, 0.12}, WHITE, {0.15, 0.35, 0.75}, {0.98, 0.8, 0.2}});  // :754
}

// wharf-landside.ts:765 ANCHOR'S LANDING's COURT ITSELF
inline void anchorCourtLife(MeshBuilder& out, const Fit&) {
  const Rgb IRON{0.1, 0.1, 0.11}, GRANITE{0.6, 0.6, 0.58};  // :766
  box(out, 0, 0.4, 0, 1.3, 0.4, 1.3, GRANITE, AT);  // :768
  box(out, 0, 0.9, 0, 1.0, 0.1, 1.0, {0.5, 0.5, 0.48}, AT);  // :769
  tube(out, {0, 1.0, 0}, {0, 5.2, 0}, 0.16, 8, IRON, MT);  // :770
  tube(out, {-1.6, 4.7, 0}, {1.6, 4.7, 0}, 0.11, 8, IRON, MT);  // :771
  for (double s : {-1.0, 1.0}) box(out, s * 1.65, 4.7, 0, 0.12, 0.12, 0.12, IRON, MT);  // :772
  for (int k = 0; k < 12; k++) {  // :773
    const double a0 = (k / 12.0) * M_PI * 2, a1 = ((k + 1) / 12.0) * M_PI * 2;  // :774
    tube(out, {0, 5.6 + jsSin(a0) * 0.4, jsCos(a0) * 0.4}, {0, 5.6 + jsSin(a1) * 0.4, jsCos(a1) * 0.4}, 0.07, 5, IRON, MT);  // :775
  }
  for (double s : {-1.0, 1.0}) {  // :777
    V3 prev{0, 1.15, 0};  // :778
    for (int k = 1; k <= 6; k++) {  // :779
      const double a = (k / 6.0) * (M_PI / 2);  // :780
      const V3 p{s * jsSin(a) * 1.7, 1.15 + (1 - jsCos(a)) * 1.7, 0};  // :781
      tube(out, prev, p, 0.13, 6, IRON, MT);  // :782
      prev = p;  // :783
    }
    out.quad({{{s * 1.45, 2.4, 0.06}, {s * 2.0, 2.6, 0.06}, {s * 1.9, 3.6, 0.06}, {s * 1.6, 3.1, 0.06}}}, {0, 0, 1}, UVQ, IRON, MT);  // :787
    out.quad({{{s * 1.6, 3.1, -0.06}, {s * 1.9, 3.6, -0.06}, {s * 2.0, 2.6, -0.06}, {s * 1.45, 2.4, -0.06}}}, {0, 0, -1}, UVQ, IRON, MT);  // :788
  }
  signAt(out, edgeAt(Ring{{1.3, 1.31}, {-1.3, 1.31}}, 0), 1.3, 0.45, 0.02, sgF("ANCHOR'S LANDING", 0.15, 2.2, "roman", "bold", Rgb{0.85, 0.75, 0.45}, "front"));  // :789
  tube(out, {0.9, 0, 0.9}, {0.9, 7.2, 0.9}, 0.07, 6, {0.25, 0.25, 0.27}, MT);  // :793
  const double ends[8][2] = {{-10, -12}, {0, -12.5}, {10, -12}, {10.5, 0}, {10, 12}, {0, 12.5}, {-10, 12}, {-10.5, 0}};  // :794
  for (const auto& xz : ends) festoon(out, {0.9, 7.1, 0.9}, {xz[0], 5.0, xz[1]}, 0.7, 0.55);  // :795
  const Rgb UMB[6] = {{0.82, 0.12, 0.12}, {0.1, 0.55, 0.55}, {0.96, 0.78, 0.15}, {0.82, 0.12, 0.12}, {0.2, 0.35, 0.7}, {0.96, 0.78, 0.15}};  // :797
  const double tables[6][2] = {{-6, -7}, {-6, -2}, {-6, 4}, {6, -7}, {6.5, -1.5}, {6, 5}};  // :798
  for (int k = 0; k < 6; k++) cafeSet(out, tables[k][0], tables[k][1], 0, &UMB[k]);  // :799
  for (const auto& xz : std::array<std::array<double, 2>, 4>{{{-3.5, -9.5}, {3.5, -9.5}, {-3.5, 9.5}, {3.5, 9.5}}}) planter(out, xz[0], xz[1], 0, 0.8);  // :800
  for (const auto& xz : std::array<std::array<double, 2>, 2>{{{-2.8, 0}, {2.8, 0}}}) {  // :801
    const double x = xz[0], z = xz[1];
    if (fine::mark(out, fine::PLANK_BENCH, x, 0, z, M_PI / 2)) continue;   // (port)
    box(out, x, 0.42, z, 0.25, 0.04, 1.0, {0.55, 0.38, 0.22}, WT);  // :802
    for (double dz : {-0.8, 0.8}) box(out, x, 0.2, z + dz, 0.22, 0.2, 0.05, IRON, MT);  // :803
  }
  box(out, -2, 0.7, 8.6, 1.1, 0.45, 0.55, {0.8, 0.1, 0.1}, MT);  // :807
  for (double s : {-1.0, 1.0}) prism(out, -2 + s * 0.8, 8.6, 0, 0.35, 0.3, 8, IRON, MT);  // :808
  for (double s : {-1.0, 1.0}) tube(out, {-2 + s * 1.0, 1.15, 8.6}, {-2 + s * 1.0, 2.2, 8.6}, 0.03, 4, {0.7, 0.7, 0.7}, MT);  // :809
  for (int k = 0; k < 6; k++) box(out, -3.1 + k * 0.44 + 0.22, 2.25, 8.6, 0.22, 0.05, 0.75, k % 2 ? WHITE : Rgb{0.95, 0.75, 0.15}, WT);  // :810
  sign(out, sgF("CHURROS", 0.18, 2.0, "block", "", Rgb{1.0, 0.85, 0.2}, "front"), signPoint(-2, 0.85, 9.17, 0.0));  // :808
  prism(out, 2.5, 8.5, 0, 0.02, 1.0, 12, {0.55, 0.15, 0.2}, WT);  // :813
  box(out, 2.9, 0.25, 8.2, 0.22, 0.25, 0.18, {0.12, 0.12, 0.12}, MT);  // :814
  box(out, 2.1, 0.06, 8.9, 0.5, 0.05, 0.2, {0.15, 0.1, 0.08}, WT);  // :815
}

// wharf-landside.ts:816 a round-arched opening on edge `e`
inline void roundArch(MeshBuilder& out, const Edge& e, double u, double y0, double w, double h, const Rgb& glass, const Rgb& ring, const Rgb* frame = nullptr) {
  const double r = w / 2, ys = y0 + h - r;  // :817
  panel(out, e, u, 0.04, y0, w, h - r, glass, GT);  // :818
  const int N = 6;  // :819
  for (int k = 0; k < N; k++) {  // :820
    const double a0 = ((double)k / N) * M_PI, a1 = ((double)(k + 1) / N) * M_PI;  // :821
    auto P = [&](double a, double rr, double o) -> V3 { return on(e, u + jsCos(a) * rr, ys + jsSin(a) * rr, o); };  // :822
    out.quad({{P(a0, 0, 0.04), P(a0, r, 0.04), P(a1, r, 0.04), P(a1, 0, 0.04)}}, {e.nx, 0, e.nz}, UVQ, glass, GT);  // :823
    out.quad({{P(a0, r, 0.06), P(a0, r + 0.3, 0.06), P(a1, r + 0.3, 0.06), P(a1, r, 0.06)}}, {e.nx, 0, e.nz}, UVQ, ring, BT);  // :824
  }
  for (double s : {-1.0, 1.0}) panel(out, e, u + s * (r + 0.15), 0.06, y0, 0.3, h - r, ring, BT);  // :826
  if (frame) {  // :827
    for (double s : {-1.0, 1.0}) panel(out, e, u + s * (r - 0.04), 0.07, y0, 0.08, h - r, *frame, MT);  // :828
    panel(out, e, u, 0.07, ys - 0.04, w, 0.08, *frame, MT);  // :829
    panel(out, e, u, 0.07, y0, 0.07, h - 0.1, *frame, MT);  // :830
  }
}

// wharf-landside.ts:958 a tall box of glass in a black steel grid
inline void gridBox(MeshBuilder& out, const Edge& e, double u, double o, double w, double h, double d, const Rgb& steel) {
  slab(out, e, u, o - d / 2 + 0.3, 0, w, h, d, {0.24, 0.3, 0.33}, GT);  // :959
  for (int k = 0; k <= (int)jsRound(w / 1.1); k++) slab(out, e, u - w / 2 + (k * w) / jsRound(w / 1.1), o + 0.32, 0, 0.1, h, 0.08, steel, MT);  // :960
  for (double y = 0; y <= h; y += 1.2) slab(out, e, u, o + 0.32, y, w, 0.1, 0.08, steel, MT);  // :961
  slab(out, e, u, o - d / 2 + 0.3, h, w + 0.3, 0.25, d + 0.3, steel, MT);  // :962
}

// wharf-landside.ts:846 the cannery: north wing (front 351) or south wing (front 171)
inline void cannery(MeshBuilder& out, const Fit& fit, bool north) {
  const double FRONT = north ? 351 : 171;  // :848
  const Ring ring = towerRing(fit);  // :849
  const Rgb BRICK{0.5, 0.22, 0.15}, BRICKD{0.4, 0.17, 0.12}, GL{0.15, 0.17, 0.2}, IRON{0.12, 0.12, 0.13};  // :850
  const double G = 4.6, F = 3.8, TOP = G + 2 * F, H = TOP + 0.9;  // :851
  blankBand(out, ring, 0, H, BRICK, "brick");  // :852
  blankBand(out, offsetRing(ring, 0.08), G - 0.25, G, BRICKD, "brick");  // :853
  blankBand(out, offsetRing(ring, 0.15), TOP, TOP + 0.3, BRICKD, "brick");  // :854
  blankBand(out, offsetRing(ring, 0.05), H - 0.12, H, {0.5, 0.48, 0.45}, "concrete");  // :855
  capPolygon(out, ring, H - 0.3, {0.4, 0.38, 0.36}, CT);  // :856
  auto isFront = [&](double b) -> bool { return nearB(b, FRONT); };  // :858
  int iLeav = -1;  // :859
  for (int i = 0; i < (int)ring.size(); i++) { const Edge e = edgeAt(ring, i); if (e.L > 8 && nearB(bearingOf(e, FRONT), 81) && (iLeav < 0 || e.L > edgeAt(ring, iLeav).L)) iLeav = i; }  // :860
  int iFront = -1;  // :861
  for (int i = 0; i < (int)ring.size(); i++) { const Edge e = edgeAt(ring, i); if (e.L > 8 && isFront(bearingOf(e, FRONT)) && (iFront < 0 || e.L > edgeAt(ring, iFront).L)) iFront = i; }  // :862
  int seed = north ? 0 : 50;  // :863
  const std::vector<Shop>& CS = COURT_SHOPS();
  for (int i = 0; i < (int)ring.size(); i++) {  // :864
    const Edge e = edgeAt(ring, i);  // :865
    if (e.L < 4) continue;  // :866
    const double b = bearingOf(e, FRONT);  // :867
    const bool street = i == iLeav || (isFront(b) && e.L > 8);  // :868
    const double n = jsMax(1, jsRound(e.L / 3.6)), pw = e.L / n;  // :869
    for (int k = 0; k < (int)n; k++) {  // :870
      const double u = (k + 0.5) * pw;  // :871
      for (int f = 0; f < 2; f++) { const Rgb fr{0.85, 0.85, 0.82}; roundArch(out, e, u, G + f * F + 0.6, jsMin(1.25, pw * 0.4), 2.7, GL, BRICKD, &fr); }  // :872
    }
    const double ng = jsMax(1, jsRound(e.L / 4.8)), gw = e.L / ng;  // :875
    for (int k = 0; k < (int)ng; k++) {  // :876
      const double u = (k + 0.5) * gw;  // :877
      roundArch(out, e, u, 0, jsMin(2.9, gw * 0.62), 3.9, {0.2, 0.2, 0.2}, BRICKD, &IRON);  // :878
      if (street && k % 3 == 1) {  // :879
        const V3 lp = on(e, u + gw / 2, 3.9, 0.05), arm = on(e, u + gw / 2, 3.8, 0.8);  // :880
        tube(out, lp, arm, 0.03, 4, IRON, MT);  // :881
        box(out, arm[0], arm[1] - 0.15, arm[2], 0.22, 0.1, 0.22, {0.2, 0.3, 0.25}, MT);  // :882
        box(out, arm[0], arm[1] - 0.26, arm[2], 0.15, 0.02, 0.15, WARM, EMIT);  // :883
      }
    }
    if (!street && e.L > 6) {  // :886
      const double yW = G - 0.15;  // :888
      slab(out, e, e.L / 2, 0.9, yW, e.L - 0.6, 0.18, 1.8, {0.5, 0.48, 0.45}, CT);  // :889
      for (double u = 1; u < e.L - 0.5; u += 3) slab(out, e, u, 1.75, yW - 0.9, 0.1, 0.9, 0.1, IRON, MT);  // :890
      slab(out, e, e.L / 2, 1.78, yW + 1.0, e.L - 0.6, 0.06, 0.06, IRON, MT);  // :891
      for (double u = 0.6; u < e.L - 0.4; u += 1.5) slab(out, e, u, 1.78, yW + 0.15, 0.04, 0.85, 0.04, IRON, MT);  // :892
      const double st = 1.5;  // :893
      for (int k = 0; k < 10; k++) slab(out, e, st + k * 0.32, 2.4, yW - (k + 1) * (yW / 10), 0.34, 0.08, 1.1, {0.55, 0.52, 0.48}, CT);  // :894
      for (double o : {1.85, 2.95}) {  // :896
        tube(out, on(e, st - 0.15, yW, o), on(e, st + 3.2, 0, o), 0.06, 4, IRON, MT);  // :897
        tube(out, on(e, st - 0.15, yW + 0.95, o), on(e, st + 3.2, 0.95, o), 0.025, 4, IRON, MT);  // :898
      }
      if (e.L > 9) {  // :901
        std::vector<Shop> sh;
        const int cnt = (int)jsMax(1, jsRound((e.L - 5) / 6));
        for (int j = 0; j < cnt; j++) sh.push_back(CS[(size_t)(seed + j * 5) % CS.size()]);
        shopRow(out, e, 4.5, e.L - 0.5, 0, 3.9, sh, seed);
      }
      seed += 3;  // :902
    }
  }
  if (iFront >= 0) {  // :905
    const Edge e = frontEdge(ring, iFront);  // :906
    const double L = e.L;  // :907
    const bool hasLv = iLeav >= 0;  // :909
    const Edge lv = hasLv ? edgeAt(ring, iLeav) : e;
    const bool atA = hasLv ? jsHypot({e.a.x - lv.mid.x, e.a.z - lv.mid.z}) < jsHypot({e.b.x - lv.mid.x, e.b.z - lv.mid.z}) : true;  // :910
    const double cu = atA ? 8 : L - 8;  // :911
    slab(out, e, cu, 0.12, H - 0.85, 14, 0.06, 0.18, {0.6, 0.6, 0.62}, MT);  // :913
    {
      SignSpec ss = sgF("THE CANNERY", 0.95, 14, "didone", "", north ? Rgb{0.94, 0.94, 0.92} : Rgb{0.45, 0.55, 0.42}, "front"); ss.tracking = 0.35;  // :914
      signAt(out, e, cu, H - 0.4, 0.2, ss);
    }
    slab(out, e, cu, -4, H - 0.3, 14, 2.2, 6, {0.25, 0.3, 0.32}, GT);  // :915
    slab(out, e, cu, -4, H + 1.9, 15, 0.12, 6.6, {0.5, 0.52, 0.55}, MT);  // :916
    if (north) {  // :917
      shopRow(out, e, atA ? 1 : L - 17, atA ? 17 : L - 1, 0, 3.9, {  // :919
        S("Tickets & Activities", "", "board", Rgb(Rgb{0.72, 0.1, 0.12}), Rgb(WHITE), std::nullopt, "", true, 1, false, "slab"),
        S("Nick's Lighthouse", "SEAFOOD \xC2\xB7"" CRAB", "box", Rgb(Rgb{0.96, 0.95, 0.92}), Rgb(Rgb{0.75, 0.1, 0.1}), std::nullopt, "NICK'S", false, 1, false, "slab"),
        S("Jack's Cannery Bar", "", "neon", Rgb(Rgb{1.0, 0.75, 0.25}), std::nullopt, Rgb(Rgb{1.0, 0.3, 0.2}), "", false, 1, false, "brush"),
      }, 31);  // :923
      shopRow(out, e, atA ? 19 : 8, atA ? L - 8 : L - 19, 0, 3.9, {  // :924
        S("V Boutique", "", "script", Rgb(Rgb{1.0, 0.85, 0.9}), std::nullopt, std::nullopt, "", false, 1, false, ""),
        S("SF Bicycle Rentals", "BIKE THE BRIDGE", "board", Rgb(Rgb{0.98, 0.78, 0.12}), Rgb(Rgb{0.1, 0.1, 0.1}), std::nullopt, "BIKES", false, 1, false, "block"),
        S("Flying Ninja", "SUSHI \xC2\xB7"" RAMEN", "neon", Rgb(Rgb{1.0, 0.3, 0.3}), std::nullopt, std::nullopt, "", false, 1, false, "brush"),
      }, 35);  // :928
      const double au = atA ? L - 3.5 : 3.5;  // :930
      gridBox(out, e, au, 0.6, 6.5, H + 1.5, 7, IRON);  // :931
    } else {
      shopRow(out, e, atA ? 1 : L - 13, atA ? 13 : L - 1, 0, 3.9, {  // :934
        S("Pomegranate", "CAFE", "awning", Rgb(Rgb{0.65, 0.1, 0.2}), std::nullopt, Rgb(Rgb{0.95, 0.9, 0.8}), "", false, 1, false, "roman"),
        S("Norman's Ice Cream", "", "script", Rgb(Rgb{0.4, 0.85, 1.0}), std::nullopt, std::nullopt, "", false, 1, false, ""),
      }, 41);  // :937
      slab(out, e, atA ? 6 : L - 6, 0.6, H, 11, 1.1, 1.2, {0.7, 0.85, 0.9}, GT);  // :938
      slab(out, e, atA ? 6 : L - 6, 0.6, H + 1.1, 11, 0.06, 1.2, {0.4, 0.4, 0.42}, MT);  // :939
    }
  }
  if (iLeav >= 0) {  // :942
    const Edge e = edgeAt(ring, iLeav);  // :943
    for (double u = 4; u < e.L - 3; u += 7) {  // :945
      for (int f = 0; f < 2; f++) {  // :946
        slab(out, e, u, 0.45, G + f * F + 0.5, 2.6, 2.6, 0.9, {0.72, 0.12, 0.1}, MT);  // :947
        slab(out, e, u, 0.92, G + f * F + 0.7, 2.2, 2.1, 0.05, {0.2, 0.25, 0.28}, GT);  // :948
      }
      domeAwning(out, e, u + 2.4, 2.0, 3.6, 0.7, {0.1, 0.1, 0.11}, {0.05, 0.05, 0.06});  // :950
    }
    {
      SignSpec ss = sgF("THE CANNERY", 0.8, jsMin(12, e.L * 0.5), "didone", "", north ? Rgb{0.94, 0.94, 0.92} : Rgb{0.45, 0.55, 0.42}, "front"); ss.tracking = 0.3;  // :952
      signAt(out, e, e.L / 2, H - 0.4, 0.15, ss);
    }
  }
}

// wharf-landside.ts:973 THE CANNERY's COURT
inline void canneryCourt(MeshBuilder& out, const Fit& fit) {
  const double hz = fit.hz, hx = fit.hx;  // :974
  const Rgb IRON{0.1, 0.1, 0.11}, OLIVE{0.42, 0.5, 0.36}, BARK{0.35, 0.3, 0.25};  // :975
  for (double z = -hz + 8; z < hz - 10; z += 11) {  // :977
    const double x = std::fmod(z * 7, 3) - 1;  // :978
    tube(out, {x, 0, z}, {x + 0.4, 1.6, z + 0.2}, 0.28, 6, BARK, WT, 0.22);  // :979
    tube(out, {x + 0.4, 1.6, z + 0.2}, {x - 0.6, 3.0, z - 0.3}, 0.18, 5, BARK, WT, 0.12);  // :980
    tube(out, {x + 0.4, 1.6, z + 0.2}, {x + 1.3, 2.9, z + 0.6}, 0.16, 5, BARK, WT, 0.11);  // :981
    for (const auto& c : std::array<std::array<double, 4>, 6>{{{-0.9, 3.3, -0.4, 1.1}, {1.4, 3.2, 0.7, 1.0}, {0.3, 4.1, 0.1, 1.3}, {-0.2, 3.6, 1.1, 0.9}, {0.9, 3.9, -0.9, 0.95}, {-1.3, 3.9, 0.6, 0.8}}}) {  // :983
      const double dx = c[0], dy = c[1], dz = c[2], r = c[3];
      prism(out, x + dx, z + dz, dy - 0.45, dy, r * 0.7, 8, {OLIVE[0] * 0.85, OLIVE[1] * 0.85, OLIVE[2] * 0.85}, FT, r);  // :984
      prism(out, x + dx, z + dz, dy, dy + 0.55, r, 8, OLIVE, FT, r * 0.45);  // :985
    }
    box(out, x, 0.05, z, 1.4, 0.05, 1.4, {0.35, 0.3, 0.26}, CT);  // :987
  }
  const Rgb IRON2{0.08, 0.08, 0.09}, TEAK{0.78, 0.48, 0.22}, BRICK{0.56, 0.24, 0.17};  // :999
  const double bx = -hx + 3.4, bz0 = -hz * 0.25, bz1 = hz * 0.45;  // :1001
  for (double z = bz0; z <= bz1; z += 1.6) box(out, bx + 2.2, 0.55, z, 0.03, 0.55, 0.03, IRON2, MT);  // :1002
  box(out, bx + 2.2, 1.08, (bz0 + bz1) / 2, 0.04, 0.04, (bz1 - bz0) / 2, IRON2, MT);  // :1003
  for (double z = bz0 + 2; z < bz1 - 1; z += 3.6) {  // :1004
    box(out, bx, 0.75, z, 0.7, 0.04, 1.0, TEAK, WT);  // :1005
    for (double sx : {-0.9, 0.9}) box(out, bx + sx, 0.45, z, 0.18, 0.03, 0.9, TEAK, WT);  // :1006
    if (std::fmod(jsRound(z), 2) == 0) {  // :1007
      tube(out, {bx - 1.6, 0, z}, {bx - 1.6, 2.9, z}, 0.05, 6, {0.75, 0.75, 0.75}, MT);  // :1008
      tube(out, {bx - 1.6, 2.9, z}, {bx, 2.6, z}, 0.04, 5, {0.75, 0.75, 0.75}, MT);  // :1009
      prism(out, bx, z, 2.4, 2.75, 2.0, 4, {0.62, 0.6, 0.55}, WT, 0.1);  // :1010
    }
  }
  for (double z : {bz0 + 0.5, bz1 - 0.5}) {  // :1013
    box(out, bx + 1.7, 0.3, z, 0.5, 0.3, 0.5, {0.5, 0.48, 0.45}, CT);  // :1014
    tube(out, {bx + 1.7, 0.6, z}, {bx + 1.7, 1.2, z}, 0.06, 5, BARK, WT);  // :1015
    prism(out, bx + 1.7, z, 1.1, 1.75, 0.6, 10, {0.25, 0.48, 0.2}, FT, 0.35);  // :1016
  }
  {
    SignSpec ss = sgF("BLUE MERMAID", 0.3, 2.6, "grotesque", "bold", Rgb{0.12, 0.2, 0.4}, "front"); ss.panel = Rgb{0.96, 0.96, 0.94};  // :1019
    sign(out, ss, signPoint(-hx + 0.1, 3.6, (bz0 + bz1) / 2, M_PI / 2));
  }
  const double jx = hx - 3.2, jz0 = -hz * 0.15, jz1 = hz * 0.4;  // :1021
  for (double z = jz0; z <= jz1; z += 2.4) {  // :1022
    box(out, jx - 2.0, 0.45, z, 0.25, 0.45, 1.15, {0.48, 0.3, 0.18}, WT);  // :1023
    prism(out, jx - 2.0, z, 0.9, 1.25, 0.45, 8, {0.22, 0.45, 0.18}, FT, 0.2);  // :1024
  }
  for (double z = jz0 + 1.5; z < jz1 - 1; z += 3.4) cafeSet(out, jx + 0.4, z, 0, nullptr, {0.5, 0.32, 0.2});  // :1026
  for (double z : {jz0 + 3, jz0 + 9, jz1 - 3}) {  // :1027
    prism(out, jx - 2.0, z, 2.0, 2.5, 0.22, 10, {1.0, 0.85, 0.2}, EMIT, 0.18);  // :1028
    tube(out, {jx - 2.0, 2.5, z}, {jx - 2.0, 3.0, z}, 0.01, 3, IRON2, MT);  // :1029
  }
  box(out, jx - 2.3, 1.4, jz0 + 0.3, 0.04, 0.55, 0.75, {0.12, 0.12, 0.13}, MT);  // :1032
  {
    SignSpec ss = sgF("Flying Ninja", 0.28, 2.4, "brush", "", Rgb{0.95, 0.85, 0.3}, "front"); ss.panel = Rgb{0.12, 0.1, 0.1};  // :1033
    sign(out, ss, signPoint(hx - 0.1, 3.6, (jz0 + jz1) / 2, -M_PI / 2));
  }
  const Rgb UMB[3] = {{0.12, 0.3, 0.55}, {0.9, 0.9, 0.86}, {0.7, 0.12, 0.12}};  // :1037
  int k2 = 0;  // :1038
  for (double z = -hz + 5; z < hz - 6; z += 6.5) for (double sx : {-1.0, 1.0}) {  // :1039
    if (sx < 0 ? (z > bz0 - 1.5 && z < bz1 + 1.5) : (z > jz0 - 1.5 && z < jz1 + 1.5)) continue;  // :1040
    const bool odd = (k2++ % 2) != 0;  // :1041
    cafeSet(out, sx * (hx - 2.6), z, 0, odd ? &UMB[k2 % 3] : nullptr);
  }
  for (double z : {-hz + 2, hz - 8}) for (double sx : {-1.0, 1.0}) planter(out, sx * (hx - 1.5), z, 0, 0.7);  // :1043
  for (double z = -hz + 7; z < hz - 6; z += 12) festoon(out, {-hx + 0.3, 5.0, z}, {hx - 0.3, 5.0, z + 3.5}, 0.5);  // :1044
  for (double z = -hz + 6; z < hz - 8; z += 6) {  // :1046
    const V3 a{-hx + 0.2, 6.0, z}, b{hx - 0.2, 6.0, z + 2};  // :1047
    tube(out, a, b, 0.012, 3, IRON2, MT);  // :1048
    for (double t : {0.3, 0.7}) {  // :1049
      const V3 p{a[0] + (b[0] - a[0]) * t, 5.6, a[2] + (b[2] - a[2]) * t};  // :1050
      prism(out, p[0], p[2], p[1] - 0.18, p[1], 0.34, 10, {0.55, 0.42, 0.32}, MT, 0.06);  // :1051
      box(out, p[0], p[1] - 0.2, p[2], 0.1, 0.02, 0.1, WARM, EMIT);  // :1052
    }
  }
  const double sz0 = -hz + 1, RISE = 3.0, RUN = 6;  // :1056
  for (int k = 0; k < 15; k++) { const double top = (k + 1) * (RISE / 15); box(out, 0, top / 2, sz0 - (k + 0.5) * (RUN / 15), 1.6, top / 2, RUN / 30, {0.7, 0.68, 0.64}, CT); }  // :1057
  for (double sx : {-1.0, 1.0}) box(out, sx * 1.85, RISE / 2 + 0.3, sz0 - RUN / 2, 0.25, RISE / 2 + 0.3, RUN / 2, BRICK, BT);  // :1058
  const double az = sz0 - RUN - 0.5;  // :1059
  for (double sx : {-1.0, 1.0}) tube(out, {sx * 1.7, RISE, az}, {sx * 1.7, RISE + 4.6, az}, 0.06, 6, IRON2, MT);  // :1060
  for (int i = 0; i < 3; i++) {  // :1062
    const double y = RISE + 4.0 - i * 0.55;  // :1063
    box(out, 0, y, az, 1.4, 0.22, 0.04, IRON2, MT);  // :1064
    static const char* const WORDS[3] = {"SHOPS", "FOOD", "MUSIC"};  // :1061
    for (const double sd : {1.0, -1.0}) sign(out, sgF(WORDS[i], 0.24, 2.4, "grotesque", "bold", Rgb{0.95, 0.95, 0.92}, "front"), signPoint(0, y, az + sd * 0.05, sd > 0 ? 0.0 : M_PI));  // :1065
  }
  for (int a = 0; a < 8; a++) {  // :1067
    const double t0 = (a / 8.0) * M_PI, t1 = ((a + 1) / 8.0) * M_PI;  // :1068
    tube(out, {-jsCos(t0) * 1.7, RISE + 4.6 + jsSin(t0) * 0.5, az}, {-jsCos(t1) * 1.7, RISE + 4.6 + jsSin(t1) * 0.5, az}, 0.05, 4, {0.85, 0.82, 0.74}, MT);  // :1069
  }
  box(out, 0, RISE + 5.2, az, 0.55, 0.28, 0.05, {0.85, 0.82, 0.74}, MT);  // :1071
  const double zb = hz - 3;  // :1073
  box(out, 0, 6.4, zb, hx + 0.6, 1.5, 1.5, {0.26, 0.32, 0.36}, GT);  // :1074
  for (double x = -hx; x <= hx + 0.01; x += 1.2) box(out, x, 6.4, zb + 1.53, 0.05, 1.5, 0.05, IRON, MT);  // :1075
  for (double x = -hx; x <= hx + 0.01; x += 1.2) box(out, x, 6.4, zb - 1.53, 0.05, 1.5, 0.05, IRON, MT);  // :1076
  for (double y : {4.9, 6.4, 7.9}) for (double s : {-1.0, 1.0}) box(out, 0, y, zb + s * 1.53, hx + 0.6, 0.06, 0.05, IRON, MT);  // :1077
  box(out, 0, 8.1, zb, hx + 0.8, 0.12, 1.7, IRON, MT);  // :1078
  {
    SignSpec ss = sgF("THE CANNERY", 0.42, hx * 1.4, "didone", "", WHITE, "front"); ss.tracking = 0.3; ss.panel = Rgb{0.1, 0.1, 0.11};  // :1080
    sign(out, ss, signPoint(0, 7.3, zb + 1.6, 0.0));
  }
}

// wharf-landside.ts:1082 the frontage edge of a claimed building: the longest run facing `bearing`
inline std::optional<Edge> frontFacing(const Ring& ring, double front, double bearing, double min = 5) {
  int best = -1;  // :1083
  for (int i = 0; i < (int)ring.size(); i++) { const Edge e = edgeAt(ring, i); if (e.L >= min && nearB(bearingOf(e, front), bearing) && (best < 0 || e.L > edgeAt(ring, best).L)) best = i; }  // :1084
  if (best < 0) return std::nullopt;
  return frontEdge(ring, best);
}

// wharf-landside.ts:1089 a barn gooseneck lamp over a sign
inline void gooseneck(MeshBuilder& out, const Edge& e, double u, double y, const Rgb& c = {0.1, 0.1, 0.11}) {
  const V3 a = on(e, u, y, 0.05), m = on(e, u, y + 0.35, 0.35), b = on(e, u, y + 0.3, 0.7);  // :1090
  tube(out, a, m, 0.025, 4, c, MT);  // :1091
  tube(out, m, b, 0.025, 4, c, MT);  // :1092
  prism(out, b[0], b[2], b[1] - 0.18, b[1] - 0.02, 0.2, 8, c, MT, 0.06);  // :1093
  box(out, b[0], b[1] - 0.19, b[2], 0.12, 0.01, 0.12, WARM, EMIT);  // :1094
}

inline std::array<double, 4> hole4(const std::array<double, 3>& h) { return {h[0], h[1], h[2], 0}; }  // an openWall hole [u, w, h] with y = 0

// wharf-landside.ts:1105 THE JONES STREET STRIP
inline void jonesStrip(MeshBuilder& out, const Fit& fit) {
  const double FRONT = 351;  // :1106
  const Ring ring = towerRing(fit);  // :1107
  const double H = 5.2;  // :1108
  const std::optional<Edge> eo = frontFacing(ring, FRONT, 351, 8);  // :1109
  {
    TowerFace f; f.kind = FaceKind::blank; f.wall = Rgb{0.9, 0.89, 0.86}; f.material = "stucco";
    std::vector<int> off; if (eo) off = offFront(ring, *eo);
    faceBand(out, ring, 0, H, f, eo ? &off : nullptr);  // :1110
  }
  capPolygon(out, ring, H, {0.4, 0.4, 0.4}, CT);  // :1111
  blankBand(out, offsetRing(ring, 0.12), H - 0.35, H + 0.15, {0.08, 0.08, 0.09}, "metal");  // :1113
  if (!eo) return;  // :1114
  const Edge e = *eo;
  struct FS { Shop s; Rgb fascia; };
  auto fs = [](Shop s, const Rgb& f) { return FS{s, f}; };
  const std::vector<FS> W2E = {  // :1117
    fs(S("SOCK HARBOR", "", "board", Rgb(Rgb{0.96, 0.96, 0.94}), Rgb(Rgb{0.1, 0.3, 0.6}), std::nullopt, "", true, 0.9, false, ""), {0.96, 0.96, 0.94}),
    fs(S("CLEOPATRA INK", "TATTOO & PIERCING", "board", Rgb(Rgb{0.06, 0.06, 0.07}), Rgb(Rgb{0.95, 0.95, 0.92}), std::nullopt, "", false, 1.1, false, "didone"), {0.06, 0.06, 0.07}),
    fs(S("SUNGLASS SHACK", "", "board", Rgb(Rgb{0.55, 0.56, 0.58}), Rgb(Rgb{0.85, 0.1, 0.1}), std::nullopt, "", true, 1.1, false, "block"), {0.55, 0.56, 0.58}),
    fs(S("BIG BUS", "SAN FRANCISCO", "board", Rgb(Rgb{0.15, 0.25, 0.85}), Rgb(Rgb{0.98, 0.78, 0.15}), std::nullopt, "", false, 0.8, false, "block"), {0.15, 0.25, 0.85}),
    fs(S("PAL ELECTRONICS", "", "board", Rgb(Rgb{0.15, 0.25, 0.85}), Rgb(Rgb{0.98, 0.78, 0.15}), std::nullopt, "", true, 1.1, false, ""), {0.15, 0.25, 0.85}),
    fs(S("Cable Car Souvenirs", "", "board", Rgb(Rgb{0.96, 0.96, 0.94}), Rgb(Rgb{0.15, 0.3, 0.7}), std::nullopt, "", true, 1.1, false, "script"), {0.96, 0.96, 0.94}),
    fs(S("SF PHONE SHOP", "PREPAID SIMS \xC2\xB7"" PHONE REPAIR", "board", Rgb(Rgb{0.96, 0.96, 0.94}), Rgb(Rgb{0.85, 0.1, 0.1}), std::nullopt, "", false, 1.1, false, "condensed"), {0.96, 0.96, 0.94}),
    fs(S("TEXTURES", "SAN FRANCISCO VINTAGE", "board", Rgb(Rgb{0.96, 0.96, 0.94}), Rgb(Rgb{0.08, 0.08, 0.1}), std::nullopt, "", false, 1.0, false, "block"), {0.96, 0.96, 0.94}),
  };
  std::vector<FS> shops(W2E.rbegin(), W2E.rend());  // :1129
  for (FS& x : shops) x.s.open = true;
  double tot = 0;
  for (const FS& x : shops) tot += x.s.w;  // :1130
  {
    double u2 = 0.3;  // :1132
    std::vector<std::array<double, 4>> holes;
    for (const FS& sh : shops) { const double w = ((e.L - 0.6) * sh.s.w) / tot; holes.push_back(hole4(loudOpening(u2 + w / 2, w - 0.1, 4.15))); u2 += w; }  // :1133
    sf_wharf_shops_ts::openWall(out, e, 0, H, holes, {0.9, 0.89, 0.86}, ST);  // :1134
  }
  double u = 0.3;  // :1136
  for (size_t k = 0; k < shops.size(); k++) {  // :1137
    const FS& sh = shops[k];
    const double w = ((e.L - 0.6) * sh.s.w) / tot;  // :1138
    slab(out, e, u + w / 2, 0.06, 3.2, w, H - 3.55, 0.08, sh.fascia, ST);  // :1140
    loudShop(out, e, u + w / 2, w - 0.1, 0, 4.15, sh.s, (int)k);  // :1141
    gooseneck(out, e, u + w * 0.3, H - 0.6);  // :1142
    if (w > 6) gooseneck(out, e, u + w * 0.7, H - 0.6);  // :1143
    u += w;  // :1144
  }
}

// wharf-landside.ts:1157 SUPREME CRAB and the CAMERA HOUSE, 235-245 Jefferson
inline void supremeCrab(MeshBuilder& out, const Fit& fit) {
  const double FRONT = 351;  // :1158
  const Ring ring = towerRing(fit);  // :1159
  const double H = 8.6, G = 4.0;  // :1160
  const Rgb GREYB{0.78, 0.79, 0.8}, RED{0.85, 0.1, 0.1}, GREY{0.62, 0.64, 0.66}, FRAME{0.2, 0.21, 0.22};  // :1161
  const std::optional<Edge> eo = frontFacing(ring, FRONT, 351, 8);  // :1162
  {
    TowerFace f; f.kind = FaceKind::blank; f.wall = GREYB; f.material = "clapboard";
    std::vector<int> off; if (eo) off = offFront(ring, *eo);
    faceBand(out, ring, 0, G, f, eo ? &off : nullptr);  // :1163
  }
  { TowerFace f; f.kind = FaceKind::curtain; f.wall = FRAME; f.glass = Rgb{0.12, 0.14, 0.17}; f.pitch = 2.4; f.material = "clapboard"; faceBand(out, ring, G, H - 1.1, f); }  // :1165
  blankBand(out, offsetRing(ring, 0.06), G - 0.1, G + 0.15, GREYB, "clapboard");  // :1166
  blankBand(out, offsetRing(ring, 0.1), H - 1.1, H, GREYB, "clapboard");  // :1167
  capPolygon(out, ring, H, {0.42, 0.42, 0.42}, CT);  // :1168
  if (!eo) return;  // :1169
  const Edge e = *eo;
  const double tu = e.L - 2.0;  // :1171
  slab(out, e, tu, -1.0, 0, 4.0, H + 3.2, 2.2, GREY, WT);  // :1172
  for (double y = 0.3; y < H + 3.1; y += 0.3) slab(out, e, tu, 0.12, y, 4.0, 0.03, 0.04, {0.5, 0.52, 0.54}, WT);  // :1173
  {
    const std::string EC = "EAT CRAB";  // :1174
    for (int k = 0; k < 8; k++) if (EC[k] != ' ') signAt(out, e, tu + 0.6, H + 2.2 - k * 1.05, 0.16, sgF(std::string(1, EC[k]), 0.85, 1.2, "condensed", "bold", RED, "self"));
  }
  const double pu = e.L - 5.6;  // :1176
  for (double sd : {-1.0, 1.0}) slab(out, e, pu + sd * 1.4, 1.6, 0, 0.14, 2.8, 0.14, WHITE, WT);  // :1177
  const int n = 8;  // :1178
  for (int k = 0; k < n; k++) {  // :1179
    const double u0 = pu - 1.6 + (3.2 * k) / n, u1 = pu - 1.6 + (3.2 * (k + 1)) / n;  // :1180
    out.quad({{on(e, u0, 3.5, 0.05), on(e, u1, 3.5, 0.05), on(e, u1, 2.8, 1.9), on(e, u0, 2.8, 1.9)}}, {e.nx * 0.6, 0.8, e.nz * 0.6}, UVQ, k % 2 ? WHITE : Rgb{0.1, 0.45, 0.25}, WT);  // :1181
  }
  const double hd = e.heading + M_PI / 2, so = 1.4;  // :1186
  const V3 sc = on(e, pu, 5.6, so);  // :1187
  tube(out, on(e, pu, 7.1, 0.02), on(e, pu, 7.1, so + 0.4), 0.05, 4, FRAME, MT);  // :1188
  tube(out, on(e, pu, 4.3, 0.02), on(e, pu, 4.3, so - 0.4), 0.05, 4, FRAME, MT);  // :1189
  boxAlong(out, sc[0], 5.6, sc[2], 1.1, 1.3, 0.12, hd, RED, MT);  // :1190
  lozenge(out, {sc[0], 6.9, sc[2]}, {jsCos(hd), 0, -jsSin(hd)}, {0, 1, 0}, {jsSin(hd), 0, jsCos(hd)}, 1.1, 0.45, 0.24, RED, MT, 14);  // :1191
  boxAlong(out, sc[0], 4.85, sc[2], 1.0, 0.24, 0.16, hd, {0.97, 0.96, 0.92}, MT);  // :1192
  for (const double sd : {1.0, -1.0}) {  // :1193
    const double h2 = hd + (sd > 0 ? 0 : M_PI), dx = jsSin(h2) * 0.19, dz = jsCos(h2) * 0.19;  // :1194
    SignSpec s1 = sgF("SUPREME", 0.32, 1.9, "condensed", "bold", WHITE, "self"); s1.tracking = 0.08;  // :1194
    sign(out, s1, signPoint(sc[0] + dx, 6.55, sc[2] + dz, h2));
    sign(out, sgF("CRAB", 0.5, 1.9, "condensed", "bold", WHITE, "self"), signPoint(sc[0] + dx, 5.75, sc[2] + dz, h2));  // :1195
    sign(out, sgF("SEAFOOD BUFFET", 0.2, 1.85, "condensed", "bold", RED, "back"), signPoint(sc[0] + dx * 1.15, 4.85, sc[2] + dz * 1.15, h2));  // :1196
    sign(out, sgF("OPEN", 0.22, 1.0, "block", "", Rgb{1.0, 0.35, 0.3}, "self"), signPoint(sc[0] + dx, 4.45, sc[2] + dz, h2));  // :1197
  }
  for (const auto& yy : std::array<std::array<double, 2>, 2>{{{4.35, 4.35}, {6.85, 6.85}}}) bulbRow(out, on(e, pu, yy[0], so - 1.05), on(e, pu, yy[1], so + 1.05), 0.22);  // :1200
  bulbRow(out, on(e, pu, 4.35, so - 1.08), on(e, pu, 6.85, so - 1.08), 0.22);  // :1201
  bulbRow(out, on(e, pu, 4.35, so + 1.08), on(e, pu, 6.85, so + 1.08), 0.22);  // :1202
  const double nu = e.L * 0.4;  // :1204
  signAt(out, e, nu, H - 0.55, 0.18, sgF("Supreme Crab", 0.85, e.L * 0.5, "script", "bold", RED, "self"));  // :1204
  const double cu = nu - jsMin(e.L * 0.27, 3.6);  // :1208
  const V3 cc = on(e, cu, H - 0.55, 0.2);  // :1209
  lozenge(out, cc, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.42, 0.32, 0.06, RED, MT, 12);  // :1210
  for (double sd : {-1.0, 1.0}) tube(out, on(e, cu + sd * 0.3, H - 0.45, 0.22), on(e, cu + sd * 0.55, H - 0.1, 0.22), 0.05, 4, RED, MT);  // :1211
  const std::vector<Shop> shops = {  // :1213
    S("CAMERA HOUSE", "CANON \xC2\xB7"" SONY \xC2\xB7"" NIKON \xC2\xB7"" OLYMPUS", "bulbs", Rgb(Rgb{0.98, 0.85, 0.15}), Rgb(Rgb{0.75, 0.08, 0.08}), std::nullopt, "", true, 1.3, true, "block"),
    S("PHONE ACCESSORIES", "CASES \xC2\xB7"" CHARGERS \xC2\xB7"" SELFIE STICKS", "board", Rgb(Rgb{0.98, 0.9, 0.3}), Rgb(Rgb{0.1, 0.1, 0.5}), std::nullopt, "", true, 1.2, true, "condensed"),
    S("SALE", "30% \xE2\x80\x93"" 70% OFF", "box", Rgb(Rgb{0.9, 0.1, 0.1}), Rgb(WHITE), std::nullopt, "", false, 0.8, true, "block"),
    S("SMOKE SHOP", "CBD \xC2\xB7"" VAPE \xC2\xB7"" GLASS", "board", Rgb(Rgb{0.08, 0.3, 0.16}), Rgb(Rgb{0.6, 0.95, 0.45}), std::nullopt, "", true, 1.0, true, "block"),
  };
  const double r0 = 0.3, r1 = pu - 2.0;  // :1219
  {
    std::vector<std::array<double, 4>> holes;
    for (const auto& h : shopRowHoles(r0, r1, G - 0.05, shops)) holes.push_back(hole4(h));
    holes.push_back({pu, 2.2, 2.6, 0});  // :1220
    sf_wharf_shops_ts::openWall(out, e, 0, G, holes, GREYB, WT);
  }
  { sf_wharf_shops_ts::OpenSpec sp; sp.kind = "dining"; sp.seed = 2; sp.depth = 3.0; sp.cloth = WHITE; sp.seat = Rgb{0.6, 0.12, 0.1}; sp.back = Rgb{0.82, 0.7, 0.55}; sf_wharf_shops_ts::openFront(out, e, pu, 2.2, 0, 2.6, sp); }  // :1221
  shopRow(out, e, r0, r1, 0, G - 0.05, shops, 61);  // :1222
  double tot2 = 0;
  for (const Shop& x : shops) tot2 += x.w;
  const double lw = ((r1 - r0) * shops[3].w) / tot2;  // :1224
  const double lu = r1 - lw + 0.55;  // :1225
  for (double a2 : {-0.7, 0.0, 0.7}) {  // :1226
    const V3 lp = on(e, lu, G - 0.55, 0.26);  // :1227
    lozenge(out, {lp[0], lp[1] + 0.12 * jsCos(a2), lp[2]}, {e.tx * jsCos(a2), jsSin(a2), e.tz * jsCos(a2)}, {-e.tx * jsSin(a2), jsCos(a2), -e.tz * jsSin(a2)}, {e.nx, 0, e.nz}, 0.08, 0.3, 0.02, {0.3, 0.85, 0.3}, MT, 8);  // :1228
  }
}

// wharf-landside.ts:1237 THE GALLERIES at Jefferson & Taylor
inline void taylorGalleries(MeshBuilder& out, const Fit& fit) {
  const double FRONT = 351;  // :1238
  const Ring ring = towerRing(fit);  // :1239
  const double H = 10.5, G = 4.2;  // :1240
  const Rgb BUFF{0.8, 0.62, 0.24}, TILE{0.7, 0.72, 0.74}, STEEL{0.55, 0.57, 0.6};  // :1242
  { TowerFace f; f.kind = FaceKind::curtain; f.wall = Rgb{0.18, 0.18, 0.2}; f.glass = Rgb{0.24, 0.28, 0.3}; f.pitch = 2.4; f.floor = G; f.material = "glass"; faceBand(out, ring, 0, G, f); }  // :1243
  { TowerFace f; f.kind = FaceKind::fins; f.wall = TILE; f.glass = Rgb{0.22, 0.28, 0.33}; f.floor = (H - 1.2 - G) / 2; f.pitch = 5.0; f.solid = 0.35; f.depth = 0.25; f.material = "concrete"; faceBand(out, ring, G, H - 1.2, f); }  // :1244
  blankBand(out, offsetRing(ring, 0.1), H - 1.2, H, BUFF, "stucco");  // :1245
  capPolygon(out, ring, H, {0.42, 0.42, 0.42}, CT);  // :1246
  for (int i = 0; i < (int)ring.size(); i++) {  // :1247
    const Edge e = edgeAt(ring, i);  // :1248
    if (e.L < 4) continue;  // :1249
    for (double u = 0.4; u < e.L; u += 5.0) slab(out, e, u, 0.15, 0, 1.0, H, 0.3, BUFF, ST);  // :1250
    slab(out, e, e.L / 2, -0.3, H + 0.1, e.L, 0.05, 0.05, STEEL, MT);  // :1251
    for (double u = 0.5; u < e.L; u += 1.6) slab(out, e, u, -0.3, H, 0.05, 1.05, 0.05, STEEL, MT);  // :1252
  }
  const std::optional<Edge> eo = frontFacing(ring, FRONT, 351, 6);  // :1254
  if (!eo) return;  // :1255
  const Edge e = *eo;
  slab(out, e, e.L * 0.5, 0.2, G + 0.02, e.L * 0.62, 0.7, 0.12, {0.15, 0.15, 0.17}, MT);  // :1260
  {
    SignSpec s1 = sgF("ZEA GALLERY", 0.4, jsMin(6, e.L * 0.3), "didone", "bold", WHITE, "front"); s1.tracking = 0.15;  // :1260
    signAt(out, e, e.L * 0.62, G + 0.37, 0.3, s1);
    SignSpec s2 = sgF("FINE ART & DECOR", 0.3, jsMin(5, e.L * 0.28), "didone", "bold", WHITE, "front"); s2.tracking = 0.1;  // :1261
    signAt(out, e, e.L * 0.33, G + 0.37, 0.3, s2);
    signAt(out, e, e.L * 0.85, G - 0.6, 0.3, sgF("FINE ART", 0.4, 3.2, "grotesque", "bold", Rgb{1.0, 0.18, 0.12}, "self"));  // :1262
    SignSpec s3 = sgF("ZK GALLERY", 0.42, 4.5, "grotesque", "", WHITE, "front"); s3.tracking = 0.2; s3.panel = Rgb{0.1, 0.1, 0.12};  // :1263
    signAt(out, e, jsMin(4, e.L * 0.15), G + 0.35, 0.3, s3);
  }
  for (int i = 0; i < (int)ring.size(); i++) {  // :1268
    const Edge q = edgeAt(ring, i);  // :1269
    if (q.L < 3 || !nearB(bearingOf(q, FRONT), 351)) continue;  // :1270
    for (double u = 1.4; u < q.L - 1; u += 2.5) if (std::fmod(u, 5.0) > 1.2 && std::fmod(u, 5.0) < 3.8) slab(out, q, u, 0.05, 1.0, 1.0, 1.3, 0.02, TEE()[(size_t)std::floor(u * 3) % 8], MT);  // :1271
  }
}

// wharf-landside.ts:1281 THE TAYLOR STREET ROW
inline void taylorRow(MeshBuilder& out, const Fit& fit) {
  const double FRONT = 81;  // :1282
  const Ring ring = towerRing(fit);  // :1283
  const double G = 3.6, H = 6.2;  // :1284
  const Rgb WH{0.95, 0.95, 0.93}, BLUE{0.18, 0.45, 0.7}, REDT{0.75, 0.15, 0.15};  // :1285
  blankBand(out, ring, 0, G, WH, "clapboard");  // :1286
  { TowerFace f; f.kind = FaceKind::bands; f.wall = WH; f.glass = BLUE; f.floor = H - 0.5 - G; f.solid = 0.35; f.material = "clapboard"; faceBand(out, ring, G, H - 0.5, f); }  // :1287
  blankBand(out, offsetRing(ring, 0.2), H - 0.5, H, WH, "clapboard");  // :1288
  blankBand(out, offsetRing(ring, 0.22), H - 0.12, H, REDT, "clapboard");  // :1289
  capPolygon(out, ring, H, {0.45, 0.45, 0.45}, CT);  // :1290
  for (int i = 0; i < (int)ring.size(); i++) {  // :1291
    const Edge e = edgeAt(ring, i);  // :1292
    if (e.L < 5) continue;  // :1293
    const double b = bearingOf(e, FRONT);  // :1294
    if (nearB(b, 81) || nearB(b, 171) || nearB(b, 351)) {  // :1296
      slab(out, e, e.L / 2, 0.9, G - 0.2, e.L, 0.25, 1.9, WH, WT);  // :1297
      for (double u = 0.3; u < e.L; u += 3.2) slab(out, e, u, 1.65, 0, 0.22, G - 0.2, 0.22, WH, WT);  // :1298
    }
  }
  const std::optional<Edge> eo = frontFacing(ring, FRONT, 81, 10);  // :1301
  if (!eo) return;  // :1302
  const Edge e = *eo;
  const V3 lp = on(e, e.L - 3, H, -3);  // :1304
  box(out, lp[0], H + 0.9, lp[2], 1.5, 0.9, 1.5, WH, WT);  // :1305
  prism(out, lp[0], lp[2], H + 1.8, H + 3.0, 2.1, 4, {0.3, 0.45, 0.6}, WT, 0.05);  // :1306
  std::vector<Shop> row = {  // :1307
    S("BIKES", "BIKE THE GOLDEN GATE", "board", Rgb(Rgb{0.98, 0.65, 0.1}), Rgb(Rgb{0.1, 0.1, 0.1}), std::nullopt, "BIKE RENTAL", false, 1, false, "block"),
    S("Darren's Caf\xC3\xA9""", "BREAKFAST & LUNCH", "board", Rgb(WH), Rgb(Rgb{0.15, 0.3, 0.6}), std::nullopt, "", false, 1, false, "script"),
    S("Royal Gallery", "SUNGLASSES", "box", Rgb(Rgb{0.1, 0.1, 0.12}), Rgb(Rgb{0.95, 0.8, 0.3}), std::nullopt, "", true, 1, false, ""),
    S("CABLE CAR STATION", "GIFTS \xC2\xB7"" T-SHIRTS", "bulbs", Rgb(Rgb{0.85, 0.12, 0.12}), Rgb(WHITE), std::nullopt, "", true, 1, false, "block"),
    S("R & K Jewelry", "", "neon", Rgb(Rgb{0.4, 0.8, 1.0}), std::nullopt, std::nullopt, "", false, 1, false, "script"),
    S("Sushi GoGo", "", "board", Rgb(Rgb{0.12, 0.12, 0.14}), Rgb(Rgb{1.0, 0.4, 0.3}), std::nullopt, "", false, 1, false, "brush"),
  };
  std::reverse(row.begin(), row.end());  // :1314
  shopRow(out, e, 0.4, e.L - 0.4, 0, G - 0.25, row, 71);
  const std::optional<Edge> bch = frontFacing(ring, FRONT, 171, 8);  // :1316
  if (bch) shopRow(out, *bch, 0.4, bch->L - 0.4, 0, G - 0.25, {  // :1317
    S("Chennai Kings", "SOUTH INDIAN", "board", Rgb(Rgb{0.85, 0.45, 0.1}), Rgb(WHITE), std::nullopt, "", false, 1, false, "slab"),
    S("ALCATRAZ COMBO TOURS", "", "box", Rgb(Rgb{0.1, 0.2, 0.45}), Rgb(Rgb{1.0, 0.85, 0.2}), std::nullopt, "", false, 1, false, ""),
    S("Go Car Tours", "", "board", Rgb(Rgb{0.98, 0.8, 0.1}), Rgb(Rgb{0.1, 0.1, 0.1}), std::nullopt, "", false, 1, false, "block"),
  }, 73);
}

// wharf-landside.ts:1333 THE $10 HOODIE STORE, 2699 Mason at Jefferson
inline void hoodieStore(MeshBuilder& out, const Fit& fit) {
  const double FRONT = 81;  // :1334
  const Ring ring = towerRing(fit);  // :1335
  const double H = 6.0, G = 3.0;  // :1336
  const Rgb TQ{0.18, 0.72, 0.72}, RED{0.82, 0.08, 0.1}, GOLD{0.98, 0.74, 0.12};  // :1336
  const std::optional<Edge> eM = frontFacing(ring, FRONT, 81, 6), eJ = frontFacing(ring, FRONT, 351, 6);  // :1337
  std::vector<bool> skip(ring.size(), false);  // :1338
  for (const std::optional<Edge>* ep : {&eM, &eJ}) if (*ep) {  // :1339
    const std::vector<int> keepv = offFront(ring, **ep);
    for (int i = 0; i < (int)ring.size(); i++) if (std::find(keepv.begin(), keepv.end(), i) == keepv.end()) skip[i] = true;
  }
  {
    std::vector<int> ed;
    for (int i = 0; i < (int)ring.size(); i++) if (!skip[i]) ed.push_back(i);
    TowerFace f; f.kind = FaceKind::blank; f.wall = TQ; f.material = "stucco"; faceBand(out, ring, 0, H, f, &ed);  // :1340
  }
  blankBand(out, offsetRing(ring, 0.1), H - 0.25, H, {0.95, 0.95, 0.93}, "stucco");  // :1341
  capPolygon(out, ring, H, {0.45, 0.45, 0.45}, CT);  // :1342
  struct Card { Rgb a; const char* t; Rgb b; const char* s; };
  const Card CARDS[6] = {{{0.98, 0.85, 0.1}, "SALE", RED, "EVERYTHING MUST GO"}, {RED, "3 FOR $25", WHITE, "HOODIES"}, {WHITE, "$5", RED, "TEES"},
                         {{0.1, 0.1, 0.12}, "SF", {0.98, 0.85, 0.1}, "SWEATSHIRTS"}, {{0.98, 0.5, 0.1}, "50% OFF", WHITE, ""}, {{0.15, 0.35, 0.8}, "$5 HATS", WHITE, ""}};  // :1343
  int card = 0, seed = 0;  // :1346
  for (int qi = 0; qi < 2; qi++) {  // :1347
    const std::optional<Edge>& eo = qi == 0 ? eM : eJ;
    if (!eo) continue;  // :1348
    const Edge& e = *eo;
    const bool isM = qi == 0;  // :1349
    const int n = isM ? 3 : 1;  // :1351
    const double bw = isM ? jsMin(5.6, (e.L - 2.4) / 3 - 0.9) : jsMin(7, e.L - 3);
    std::vector<double> bays;  // :1352
    for (int k = 0; k < n; k++) bays.push_back(n == 1 ? e.L / 2 : 1.4 + bw / 2 + (k * (e.L - 2.8 - bw)) / (n - 1));
    { std::vector<std::array<double, 4>> holes; for (double u : bays) holes.push_back({u, bw, G - 0.1, 0}); sf_wharf_shops_ts::openWall(out, e, 0, H, holes, TQ, ST); }  // :1353
    for (double u : bays) {  // :1354
      { sf_wharf_shops_ts::OpenSpec sp; sp.kind = "goods"; sp.seed = seed++; sp.depth = 3.2; sp.back = Rgb{0.9, 0.9, 0.86}; sf_wharf_shops_ts::openFront(out, e, u, bw, 0, G - 0.1, sp); }  // :1355
      for (int k = 0; k < (int)std::floor(bw / 0.55); k++) {  // :1357
        const Rgb c = HOODIE()[(k + seed * 2) % HOODIE().size()];
        const double hu = u - bw / 2 + 0.35 + k * 0.55;  // :1358
        panel(out, e, hu, -0.25, G - 1.15, 0.46, 0.8, c, WT);  // :1359
        panel(out, e, hu, -0.24, G - 0.42, 0.22, 0.2, c, WT);  // :1360
      }
      chevron(out, e, u, G + 0.35, 0.12, 0.22, RED, -1);  // :1364
    }
    std::vector<double> piers = {0.7};  // :1367
    for (size_t k = 0; k + 1 < bays.size(); k++) piers.push_back((bays[k + 1] + bays[k]) / 2);
    piers.push_back(e.L - 0.7);
    for (double pu : piers) {  // :1368
      const Card& cd = CARDS[card++ % 6];  // :1369
      placard(out, e, pu, 0.5, 0.06, 1.0, 1.4, cd.a, cd.t, cd.b, cd.s);  // :1370
    }
    slab(out, e, e.L / 2, 0.06, G, e.L, 0.75, 0.06, WHITE, ST);  // :1374
    signAt(out, e, e.L / 2, G + 0.38, 0.11, sgF(isM ? "ENTER  $5 TEES  \xC2\xB7  $5 HATS  \xC2\xB7  HOODIES" : "ENTER  $5 TEES  \xC2\xB7  $5 HATS", 0.4, e.L - 2.4, "block", "", RED, "front"));  // :1375
    for (const auto& cdd : std::array<std::array<double, 2>, 2>{{{0.6, 1}, {e.L - 0.6, -2}}}) chevron(out, e, cdd[0], G + 0.38, 0.11, 0.25, RED, cdd[1]);  // :1376
    {
      SignSpec s1 = sgF("$10", 1.5, jsMin(3.6, e.L * 0.32), "didone", "bold", GOLD, "front"); s1.halo = Rgb{0.45, 0.25, 0.02};  // :1376
      signAt(out, e, jsMin(2.4, e.L * 0.2), 4.7, 0.11, s1);
      signAt(out, e, e.L * 0.6, 5.45, 0.11, sgF("Don't be Chilly\xE2\x80\xA6", 0.3, e.L * 0.5, "brush", "", Rgb{0.1, 0.1, 0.12}, "front"));  // :1377
      SignSpec s3 = sgF("HOODIES!", 1.05, e.L * 0.66, "block", "", RED, "front"); s3.halo = WHITE;  // :1378
      signAt(out, e, e.L * 0.6, 4.4, 0.11, s3);
    }
    for (int k = 0; k < (isM ? 3 : 2); k++) hoodieRack(out, e, (isM ? 3.5 : 2.4) + k * (isM ? 8 : 6.4), 1.2, groundOn(fit, e, 3 + k * 7, 1.2), seed + k, k % 2 ? "$15" : "$10");  // :1381
    aFrame(out, e, isM ? 7.2 : 5.6, 2.1, groundOn(fit, e, 6, 2.1), {0.98, 0.85, 0.1}, "HOODIES $10", RED);  // :1382
    if (isM) { aFrame(out, e, 15.6, 2.1, groundOn(fit, e, 15, 2.1), RED, "ENTER \xE2\x86\x92", WHITE); postcardSpinner(out, e, 20.5, 1.0, groundOn(fit, e, 20, 1.0), 3); }  // :1383
  }
  if (eJ) { Billboard b; b.bg = {0.08, 0.08, 0.1}; b.text = "YKYK"; b.ink = WHITE; b.sub = "(AND LOCALS KNOW)"; b.subInk = Rgb{0.98, 0.8, 0.15}; billboard(out, *eJ, eJ->L * 0.5, -3.2, H, jsMin(8, eJ->L - 1.5), 3.2, 1.8, b); }  // :1387
  if (eM && eJ) {  // :1388
    const double d0 = jsHypot({eM->a.x - eJ->mid.x, eM->a.z - eJ->mid.z}), d1 = jsHypot({eM->b.x - eJ->mid.x, eM->b.z - eJ->mid.z});  // :1390
    const double u = d0 < d1 ? eJ->L * 0.5 + 5.2 : eM->L - eJ->L * 0.5 - 5.2;  // :1391
    Billboard b; b.bg = {0.98, 0.5, 0.08}; b.text = "THE PHILHARMONIK"; b.ink = Rgb{0.1, 0.16, 0.45}; b.face = "didone"; b.sub = "NOW PLAYING \xC2\xB7"" TICKETS"; b.subInk = WHITE; b.block = Rgb{0.2, 0.45, 0.85}; b.portrait = true;
    billboard(out, *eM, u, -2.0, H, 8.4, 3.6, 3.4, b);  // :1392
  }
}

// wharf-landside.ts:1400 THE WHARF INN, 2601 Mason
inline void wharfInn(MeshBuilder& out, const Fit& fit) {
  const double FRONT = 81;  // :1401
  const Ring ring = towerRing(fit);  // :1402
  const double G = 3.2, F = 2.9, H = G + 2 * F + 0.7;  // :1403
  const Rgb CREAM{0.94, 0.92, 0.84}, GOLD{0.82, 0.68, 0.25}, BLUE{0.12, 0.25, 0.65}, RED{0.8, 0.15, 0.15};  // :1404
  blankBand(out, ring, 0, G, {0.9, 0.88, 0.82}, "stucco");  // :1405
  { TowerFace f; f.kind = FaceKind::punched; f.wall = CREAM; f.glass = Rgb{0.3, 0.4, 0.55}; f.floor = F; f.pitch = 3.4; f.solid = 0.45; f.material = "stucco"; faceBand(out, ring, G, H - 0.6, f); }  // :1406
  blankBand(out, offsetRing(ring, 0.5), H - 0.6, H, BLUE, "stucco");  // :1407
  capPolygon(out, offsetRing(ring, 0.5), H, {0.45, 0.45, 0.45}, CT);  // :1408
  for (int i = 0; i < (int)ring.size(); i++) {  // :1409
    const Edge e = edgeAt(ring, i);  // :1410
    if (e.L < 8) continue;  // :1411
    for (int f = 0; f < 2; f++) {  // :1413
      const double y = G + f * F;  // :1414
      slab(out, e, e.L / 2, 0.8, y - 0.2, e.L, 0.2, 1.6, {0.85, 0.84, 0.8}, CT);  // :1415
      slab(out, e, e.L / 2, 1.58, y + 0.95, e.L, 0.07, 0.07, GOLD, MT);  // :1416
      for (double u = 0.2; u < e.L; u += 0.25) slab(out, e, u, 1.58, y, 0.04, 0.95, 0.04, GOLD, MT);  // :1417
    }
    for (double u = 0.3; u < e.L; u += 4.5) slab(out, e, u, 1.5, 0, 0.25, G - 0.2, 0.25, {0.2, 0.2, 0.22}, MT);  // :1421
  }
  const std::optional<Edge> eo = frontFacing(ring, FRONT, 81, 10);  // :1423
  if (!eo) return;  // :1424
  const Edge e = *eo;
  const double cu = e.L * 0.35;  // :1426
  slab(out, e, cu, 0.03, 0, 6, G - 0.5, 0.05, {0.08, 0.08, 0.09}, MT);  // :1427
  slab(out, e, cu, 0.3, G - 0.6, 6.4, 0.45, 0.3, {0.2, 0.2, 0.22}, MT);  // :1428
  signAt(out, e, cu, G - 0.38, 0.47, sgF("WELCOME TO THE WHARF", 0.2, 5.8, "grotesque", "bold", WHITE, "back"));  // :1429
  const double bu = cu - 4.5;  // :1431
  slab(out, e, bu, 1.2, G - 0.3, 1.4, H - G + 2.3, 0.5, BLUE, MT);  // :1432
  for (double d : {-0.85, 0.85}) slab(out, e, bu + d, 1.2, G - 0.3, 0.25, H - G + 1.8, 0.45, RED, MT);  // :1433
  {
    const std::string WI = "WHARF INN";  // :1434
    for (int k = 0; k < 9; k++) if (WI[k] != ' ') signAt(out, e, bu, H + 1.4 - k * 0.68, 1.47, sgF(std::string(1, WI[k]), 0.5, 1.1, "grotesque", "bold", WHITE, "self"));
    signAt(out, e, bu, G + 0.2, 1.47, sgF("VACANCY", 0.16, 1.2, "grotesque", "bold", Rgb{1.0, 0.25, 0.2}, "self"));  // :1435
  }
}

// wharf-landside.ts:1511 the side walls and ceiling of a recess `w` wide at `u`, `d` deep, `h` tall
inline void q4wall(MeshBuilder& out, const Edge& e, double u, double w, double h, double d, const Rgb& c) {
  for (double s : {-1.0, 1.0}) {  // :1512
    const double uu = u + (s * w) / 2;  // :1513
    out.quad({{on(e, uu, 0, 0), on(e, uu, 0, -d), on(e, uu, h, -d), on(e, uu, h, 0)}}, {-e.tx * s, 0, -e.tz * s}, UVQ, c, ST);  // :1514
    out.quad({{on(e, uu, h, 0), on(e, uu, h, -d), on(e, uu, 0, -d), on(e, uu, 0, 0)}}, {e.tx * s, 0, e.tz * s}, UVQ, c, ST);  // :1515
  }
  out.quad({{on(e, u - w / 2, h, 0), on(e, u + w / 2, h, 0), on(e, u + w / 2, h, -d), on(e, u - w / 2, h, -d)}}, {0, -1, 0}, UVQ, c, ST);  // :1518
  out.quad({{on(e, u - w / 2, 0, -d), on(e, u + w / 2, 0, -d), on(e, u + w / 2, h, -d), on(e, u - w / 2, h, -d)}}, {e.nx, 0, e.nz}, UVQ, {c[0] * 0.7, c[1] * 0.7, c[2] * 0.7}, ST);  // :1519
}

// wharf-landside.ts:1523 the part of a ring at z >= z0 (Sutherland-Hodgman against one line)
inline Ring clipZ(const Ring& ring, double z0) {
  Ring out;
  for (size_t i = 0; i < ring.size(); i++) {  // :1525
    const P2 p = ring[i], q = ring[(i + 1) % ring.size()];  // :1526
    const double fp = p.z - z0, fq = q.z - z0;  // :1527
    if (fp >= 0) out.push_back(p);  // :1528
    if ((fp >= 0) != (fq >= 0)) { const double t = fp / (fp - fq); out.push_back({p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t}); }  // :1529
  }
  return out;
}

// wharf-landside.ts:1534
inline Ring clipX(const Ring& ring, double x0, bool less) {
  auto f = [&](const P2& p) -> double { return less ? x0 - p.x : p.x - x0; };  // :1535
  Ring out;
  for (size_t i = 0; i < ring.size(); i++) {  // :1537
    const P2 p = ring[i], q = ring[(i + 1) % ring.size()];  // :1538
    const double fp = f(p), fq = f(q);  // :1539
    if (fp >= 0) out.push_back(p);  // :1540
    if ((fp >= 0) != (fq >= 0)) { const double t = fp / (fp - fq); out.push_back({p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t}); }  // :1541
  }
  return out;
}

// wharf-landside.ts:1447 155 JEFFERSON: GALLERIA VITTORIO and POLLO CAMPERO
inline void polloCampero(MeshBuilder& out, const Fit& fit) {
  const double FRONT = 351;  // :1448
  const Ring ring = towerRing(fit);  // :1449
  const double G = 3.5, H = 6.8;  // :1450
  const Rgb WHITEW{0.86, 0.85, 0.82}, SHINGLE{0.36, 0.37, 0.4}, BLACK{0.06, 0.06, 0.07}, GOLDL{0.86, 0.68, 0.3};  // :1451
  const std::optional<Edge> eo = frontFacing(ring, FRONT, 351, 5);  // :1452
  {
    TowerFace f; f.kind = FaceKind::blank; f.wall = WHITEW; f.material = "stucco";
    std::vector<int> off; if (eo) off = offFront(ring, *eo);
    faceBand(out, ring, 0, G, f, eo ? &off : nullptr);  // :1453
  }
  { TowerFace f; f.kind = FaceKind::punched; f.wall = WHITEW; f.glass = Rgb{0.18, 0.2, 0.24}; f.floor = H - G; f.pitch = 2.3; f.solid = 0.4; f.material = "stucco"; faceBand(out, ring, G, H, f); }  // :1454
  capPolygon(out, ring, H + 0.9, {0.3, 0.3, 0.32}, CT);  // :1455
  const Ring outer = offsetRing(ring, 0.9);  // :1457
  for (int i = 0; i < (int)ring.size(); i++) {  // :1458
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], A = outer[i], B = outer[(i + 1) % ring.size()];  // :1459
    const double nx = B.x - b.x + A.x - a.x, nz = B.z - b.z + A.z - a.z, nl = jsOr1(jsHypot({nx, nz}));  // :1460
    out.quad({{{A.x, H - 0.4, A.z}, {B.x, H - 0.4, B.z}, {b.x, H + 0.9, b.z}, {a.x, H + 0.9, a.z}}}, {nx / nl * 0.7, 0.7, nz / nl * 0.7}, UVQ, SHINGLE, surfaceTag("tile"));  // :1461
  }
  if (!eo) return;  // :1463
  const Edge e = *eo;
  const double L = e.L;  // :1464
  const double gw = L * 0.42, sw = 1.5, cw = L - gw - sw - 0.8;  // :1466
  const double cu = 0.3 + cw / 2, su = 0.3 + cw + 0.1 + sw / 2, gu = L - 0.3 - gw / 2;  // :1467
  sf_wharf_shops_ts::openWall(out, e, 0, G, {{gu, gw - 0.4, G - 0.9, 0}, {su, sw, G - 0.2, 0}, {cu, cw - 0.4, G - 0.9, 0}}, WHITEW, ST);  // :1468
  { sf_wharf_shops_ts::OpenSpec sp; sp.kind = "gallery"; sp.seed = 2; sp.depth = 3.4; sp.back = Rgb{0.95, 0.94, 0.9}; sf_wharf_shops_ts::openFront(out, e, gu, gw - 0.4, 0, G - 0.9, sp); }  // :1470
  for (double k : {-0.5, 0.5}) slab(out, e, gu + k * (gw - 0.4), 0.06, 0, 0.12, G - 0.85, 0.1, BLACK, MT);  // :1471
  slab(out, e, gu, 0.1, G - 0.85, gw - 0.2, 0.75, 0.16, BLACK, MT);  // :1472
  {
    SignSpec s1 = sgF("GALLERIA VITTORIO", 0.34, gw - 0.7, "didone", "", GOLDL, "front"); s1.tracking = 0.12;  // :1473
    signAt(out, e, gu, G - 0.47, 0.2, s1);
    SignSpec s2 = sgF("FINE ART \xC2\xB7 SINCE 1979", 0.07, gw - 1.4, "roman", "", GOLDL, "front"); s2.tracking = 0.2;  // :1474
    signAt(out, e, gu, G - 0.75, 0.2, s2);
  }
  for (double k : {-0.28, 0.28}) gooseneck(out, e, gu + k * gw, G - 0.1, {0.62, 0.5, 0.26});  // :1475
  for (double k : {-0.42, 0.42}) {  // :1477
    const V3 p = on(e, gu + k * gw, 0, 0.5);  // :1478
    prism(out, p[0], p[2], 0, 0.6, 0.25, 8, BLACK, MT);  // :1479
    prism(out, p[0], p[2], 0.6, 1.6, 0.06, 4, {0.3, 0.22, 0.14}, WT);  // :1480
    prism(out, p[0], p[2], 1.4, 2.1, 0.35, 8, {0.2, 0.36, 0.16}, FT, 0.12);  // :1481
  }
  for (int k = 0; k < 14; k++) slab(out, e, su, -0.2 - k * 0.3, k * (G / 14), sw - 0.1, G / 14, 0.32, {0.62, 0.6, 0.57}, CT);  // :1485
  q4wall(out, e, su, sw, G - 0.2, 4.4, {0.7, 0.68, 0.64});  // :1486
  tube(out, on(e, su - sw / 2 + 0.12, 0.95, 0.1), on(e, su - sw / 2 + 0.12, G + 0.9, -4.2), 0.025, 4, BLACK, MT);  // :1487
  slab(out, e, su, -0.4, G - 0.35, 0.4, 0.06, 0.2, WARM, EMIT);  // :1488
  { sf_wharf_shops_ts::OpenSpec sp; sp.kind = "dining"; sp.seed = 5; sp.depth = 3.4; sp.back = Rgb{0.95, 0.85, 0.55}; sp.seat = Rgb{0.85, 0.65, 0.1}; sp.cloth = Rgb{0.95, 0.95, 0.9}; sf_wharf_shops_ts::openFront(out, e, cu, cw - 0.4, 0, G - 0.9, sp); }  // :1490
  for (double k : {-0.5, 0.5}) slab(out, e, cu + k * (cw - 0.4), 0.06, 0, 0.12, G - 0.85, 0.1, {0.1, 0.4, 0.25}, MT);  // :1491
  const double n = jsMax(3, jsRound(cw / 0.5));  // :1492
  for (int k = 0; k < (int)n; k++) {  // :1493
    const double u0 = cu - cw / 2 + (cw * k) / n, u1 = cu - cw / 2 + (cw * (k + 1)) / n;  // :1494
    out.quad({{on(e, u0, G - 0.25, 0.05), on(e, u1, G - 0.25, 0.05), on(e, u1, G - 0.95, 1.2), on(e, u0, G - 0.95, 1.2)}}, {e.nx * 0.6, 0.8, e.nz * 0.6}, UVQ, {0.1, 0.45, 0.3}, WT);  // :1495
  }
  slab(out, e, cu, 1.2, G - 1.25, cw, 0.3, 0.03, {0.1, 0.45, 0.3}, WT);  // :1497
  signAt(out, e, cu, G - 1.1, 1.23, sgF("POLLO CAMPERO \xC2\xB7 CHICKEN \xC2\xB7 SINCE 1971", 0.13, cw - 0.5, "grotesque", "bold", WHITE, "front"));  // :1498
  slab(out, e, cu, 0.25, G + 0.1, jsMin(4.8, cw), 0.85, 0.2, {0.98, 0.8, 0.08}, MT);  // :1499
  signAt(out, e, cu, G + 0.53, 0.37, sgF("Pollo Campero", 0.42, jsMin(4.4, cw - 0.4), "brush", "bold", Rgb{0.45, 0.2, 0.08}, "back"));  // :1500
  slab(out, e, L / 2, 0.6, G, L, 0.15, 1.2, {0.8, 0.79, 0.76}, CT);  // :1503
  slab(out, e, L / 2, 1.18, G + 1.0, L, 0.06, 0.06, {0.15, 0.15, 0.15}, MT);  // :1504
  for (double u = 0.2; u < L; u += 0.3) slab(out, e, u, 1.18, G + 0.15, 0.04, 0.85, 0.04, {0.15, 0.15, 0.15}, MT);  // :1505
  wallBanner(out, e, gu, G + 1.15, 1.25, 0.9, 1.9, {0.55, 0.08, 0.12}, "ART", GOLDL, "didone");  // :1507
  patioTable(out, e, cu, 2.3, groundOn(fit, e, cu, 2.3), {0.98, 0.82, 0.12}, {0.12, 0.12, 0.13}, nullptr);  // :1509
}

// wharf-landside.ts:1562 HOTEL ZEPHYR, 250 Beach Street, and its JEFFERSON FRONT
inline void zephyrHotel(MeshBuilder& out, const Fit& fit) {
  const Ring ring0 = towerRing(fit);  // :1563
  const Rgb BLACK{0.08, 0.08, 0.09}, RUST{0.56, 0.29, 0.17}, CHAR{0.34, 0.35, 0.36}, GREEN{0.3, 0.45, 0.22};  // :1564
  double x0 = INFINITY, x1 = -INFINITY, zN = INFINITY, zS = -INFINITY;  // :1565
  for (const P2& p : ring0) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); zN = jsMin(zN, p.z); zS = jsMax(zS, p.z); }  // :1566
  const double W = x1 - x0, Dz = zS - zN;  // :1574
  const double cN = jsMax(zS - 0.72 * Dz, zN + 8 + 16 + 2);  // :1576
  const Ring court = {{x1 - 0.56 * W, cN}, {x1 - 0.3 * W, cN}, {x1 - 0.3 * W, zS - 0.24 * Dz}, {x1 - 0.56 * W, zS - 0.24 * Dz}};  // :1577
  const Ring& ring = ring0;  // :1581
  const double CW = 25;  // :1582
  const Ring corner = clipX(ring, x0 + CW, true);  // :1584
  if (corner.size() >= 3) {  // :1585
    const Rgb CR{0.9, 0.85, 0.72};  // :1586
    { TowerFace f; f.kind = FaceKind::curtain; f.wall = CR; f.glass = Rgb{0.7, 0.85, 0.86}; f.pitch = 2.2; f.floor = 4.3; f.material = "glass"; faceBand(out, corner, 0, 4.3, f); }  // :1587
    { TowerFace f; f.kind = FaceKind::bands; f.wall = CR; f.glass = Rgb{0.62, 0.72, 0.74}; f.floor = 3.65; f.solid = 0.55; f.material = "stucco"; faceBand(out, corner, 4.3, 11.6, f); }  // :1588
    blankBand(out, offsetRing(corner, 0.2), 11.6, 12.3, {0.75, 0.7, 0.6}, "stucco");  // :1589
    blankBand(out, offsetRing(corner, 0.9), 4.2, 4.45, {0.7, 0.71, 0.72}, "metal");  // :1590
    const std::optional<Edge> cj = frontFacing(corner, 352, 352, 6);  // :1591
    if (cj) {  // :1592
      slab(out, *cj, cj->L / 2, 0.05, 0.5, cj->L - 1, 0.7, 0.04, {0.85, 0.12, 0.2}, MT);  // :1593
      signAt(out, *cj, cj->L / 2, 0.85, 0.09, sgF("FOR LEASE \xC2\xB7 ONE JEFFERSON", 0.3, cj->L - 2, "grotesque", "bold", WHITE, "none"));  // :1594
    }
    capPolygon(out, corner, 12.3, {0.45, 0.45, 0.45}, CT);  // :1596
  }
  const double D0 = 8, YARD = 16;  // :1602
  const Ring hotel = clipZ(clipX(ring, x0 + CW, false), zN + D0 + YARD);  // :1603
  const double H = 13;  // :1604
  if (hotel.size() >= 3) {  // :1605
    { TowerFace f; f.kind = FaceKind::curtain; f.wall = Rgb{0.14, 0.14, 0.15}; f.glass = Rgb{0.24, 0.28, 0.3}; f.pitch = 3; f.floor = 4.0; f.material = "glass"; faceBand(out, hotel, 0, 4.0, f); }  // :1606
    { TowerFace f; f.kind = FaceKind::bands; f.wall = CHAR; f.glass = Rgb{0.42, 0.45, 0.47}; f.floor = (H - 4.5) / 3; f.solid = 0.5; f.material = "stucco"; faceBand(out, hotel, 4.0, H - 0.5, f); }  // :1607
    blankBand(out, offsetRing(hotel, 0.3), H - 0.5, H, {0.86, 0.86, 0.84}, "stucco");  // :1608
    if (court.size() >= 3) {  // :1609
      capPolygonWithHoles(out, {hotel, court}, H, {0.4, 0.4, 0.41}, CT);  // :1610
      Ring inward(court.rbegin(), court.rend());  // :1612
      { TowerFace f; f.kind = FaceKind::bands; f.wall = CHAR; f.glass = Rgb{0.42, 0.45, 0.47}; f.floor = (H - 0.5) / 4; f.solid = 0.5; f.material = "stucco"; faceBand(out, inward, 0, H - 0.5, f); }  // :1613
      blankBand(out, inward, H - 0.5, H, {0.86, 0.86, 0.84}, "stucco");  // :1614
      capPolygon(out, court, 0.05, {0.55, 0.5, 0.44}, CT);  // :1615
    } else capPolygon(out, hotel, H, {0.4, 0.4, 0.41}, CT);  // :1616
    const std::optional<Edge> bch = frontFacing(hotel, 352, 172, 20);  // :1617
    if (bch) {  // :1618
      SignSpec ss = sgF("HOTEL ZEPHYR", 0.9, 14, "grotesque", "bold", WHITE, "back"); ss.tracking = 0.2;
      signAt(out, *bch, bch->L * 0.6, H - 1.6, 0.08, ss);
    }
  }
  const double D = 8;  // :1621
  const Edge e = edgeAt(Ring{{x0 + CW + 0.5, zN}, {x1, zN}}, 0);  // :1622
  const double L = e.L;  // :1623
  struct ZS { const char* name; double w, h; bool has; Shop shop; };
  const std::vector<ZS> shops = {  // :1624
    {"MUSEUM OF 3D ILLUSIONS", 9, 5.2, true, S("MUSEUM", "OF 3D ILLUSIONS", "board", Rgb(BLACK), Rgb(WHITE), std::nullopt, "", false, 1, false, "didone")},
    {"Pearl Factory", 7, 4.8, true, S("Pearl Factory", "PICK A PEARL", "board", Rgb(Rgb{0.96, 0.96, 0.94}), Rgb(Rgb{0.1, 0.25, 0.5}), std::nullopt, "", false, 1, false, "roman")},
    {"Lids", 7, 5.2, true, S("Lids", "", "board", Rgb(BLACK), Rgb(WHITE), std::nullopt, "", false, 1, false, "grotesque")},
    {"KARANA", 8, 5.0, true, S("KARANA", "CULTURAL GIFT SHOP", "board", Rgb(Rgb{0.1, 0.12, 0.2}), Rgb(Rgb{0.9, 0.75, 0.4}), std::nullopt, "", false, 1, false, "didone")},
    {"", 6, 0, false, Shop()},
    {"MADE", 9, 5.0, true, S("MADE in San Francisco", "ART & GIFT", "board", Rgb(Rgb{0.96, 0.96, 0.94}), Rgb(Rgb{0.75, 0.1, 0.3}), std::nullopt, "", false, 1, false, "roman")},
    {"The Socialite", 7, 4.6, true, S("The Socialite", "", "neon", Rgb(Rgb{1.0, 0.4, 0.7}), std::nullopt, std::nullopt, "", false, 1, false, "script")},
    {"Aquamassage", 6, 4.4, true, S("Aquamassage", "", "board", Rgb(Rgb{0.1, 0.4, 0.6}), Rgb(WHITE), std::nullopt, "", false, 1, false, "")},
    {"PHONE", 7, 4.8, true, S("PHONE REPAIR", "APPLE \xC2\xB7"" SAMSUNG", "box", Rgb(Rgb{0.85, 0.1, 0.12}), Rgb(WHITE), std::nullopt, "", false, 1, false, "block")},
    {"A PIECE OF THE CITY", 9, 5.2, true, S("A Piece of the City", "SAN FRANCISCO GIFTS", "board", Rgb(Rgb{0.96, 0.96, 0.94}), Rgb(Rgb{0.1, 0.1, 0.12}), std::nullopt, "", false, 1, false, "slab")},
    {"HOODIES", 9, 5.6, false, Shop()},
    {"BIG BUS", 8, 5.4, true, S("BIG BUS", "SAN FRANCISCO \xC2\xB7"" TICKETS", "box", Rgb(Rgb{0.96, 0.96, 0.94}), Rgb(Rgb{0.75, 0.1, 0.25}), std::nullopt, "", false, 1, false, "block")},
  };
  double total = 0;
  for (const ZS& x : shops) total += x.w;  // :1640
  const double k = (L - 1) / total;  // :1641
  double u0 = 0.5;
  int num = 55;  // :1642
  for (const ZS& zs : shops) {  // :1643
    const std::string name = zs.name;
    const double w = zs.w * k, u = u0 + w / 2, h = zs.h;  // :1644
    u0 += w;  // :1645
    if (name.empty()) {  // :1646
      for (double sd : {-1.0, 1.0}) slab(out, e, u + sd * (w / 2 - 0.2), -0.4, 0, 0.3, 5.2, 0.3, BLACK, MT);  // :1648
      slab(out, e, u, -0.4, 4.6, w, 0.6, 0.35, BLACK, MT);  // :1649
      { SignSpec ss = sgF("HOTEL ZEPHYR", 0.32, w - 0.6, "grotesque", "bold", WHITE, "back"); ss.tracking = 0.15; signAt(out, e, u, 4.9, -0.2, ss); }  // :1650
      continue;  // :1651
    }
    const double yb = name == "HOODIES" ? 3.1 : 0;  // :1653
    slab(out, e, u, -D / 2 + 0.1, yb, w - 0.25, h - yb, D - 0.2, BLACK, WT);  // :1654
    for (double x = -w / 2 + 0.4; x < w / 2 - 0.2; x += 0.6) panel(out, e, u + x, 0.02, 3.6, 0.04, h - 3.7, {0.13, 0.13, 0.14}, WT);  // :1655
    slab(out, e, u + w / 2 - 0.1, 0.05, 0, 0.75, 3.2, 0.4, RUST, BT);  // :1656
    slab(out, e, u, -D / 2, h, w - 1.2, 0.35, D - 1.4, GREEN, FT);  // :1657
    for (int sIdx = 0; sIdx < 3; sIdx++) {  // :1658
      const V3 p = on(e, u - w * 0.3 + sIdx * w * 0.3, h + 0.35, -1.4 - sIdx * 1.7);  // :1659
      prism(out, p[0], p[2], p[1], p[1] + 0.7 + 0.4 * ((sIdx + num) % 3), 0.45 + 0.1 * sIdx, 6, {0.24 + 0.04 * sIdx, 0.4, 0.2}, FT, 0.15);  // :1660
    }
    signAt(out, e, u - w / 2 + 0.8, h - 0.9, 0.06, sgF(std::to_string(num), 0.32, 1.0, "grotesque", "bold", WHITE, "none"));  // :1662
    num += 4;  // :1663
    if (name == "HOODIES") {  // :1664
      const Rgb LIME{0.55, 0.85, 0.12}, PURP{0.42, 0.12, 0.6};  // :1667
      { sf_wharf_shops_ts::OpenSpec sp; sp.kind = "goods"; sp.seed = 9; sp.depth = D - 0.8; sp.back = Rgb{0.92, 0.9, 0.95}; sf_wharf_shops_ts::openFront(out, e, u, w - 1.2, 0, 3.1, sp); }  // :1668
      for (double sd : {-1.0, 1.0}) slab(out, e, u + sd * (w / 2 - 0.35), -0.1, 0, 0.45, 3.2, 0.3, PURP, MT);  // :1669
      slab(out, e, u, 0.15, 3.1, w - 0.3, 1.6, 0.35, LIME, MT);  // :1670
      { SignSpec s1 = sgF("HOODIES", 0.7, w - 1.0, "block", "", PURP, "front"); s1.halo = WHITE; signAt(out, e, u, 4.15, 0.34, s1); }  // :1671
      signAt(out, e, u, 3.42, 0.34, sgF("3 for $25  \xC2\xB7  SAN FRANCISCO", 0.22, w - 1.2, "grotesque", "bold", Rgb{0.1, 0.1, 0.12}, "front"));  // :1672
      blade(out, e, u - w / 2 + 0.4, 3.2, 3.6, PURP, "SALE", LIME, true, 0.9);  // :1673
      for (double kk : {-0.25, 0.25}) hoodieRack(out, e, u + kk * w, 1.3, groundOn(fit, e, u + kk * w, 1.3), num + (kk > 0 ? 1 : 0), kk > 0 ? "$15" : "3/$25");  // :1674
      aFrame(out, e, u, 2.3, groundOn(fit, e, u, 2.3), LIME, "3 FOR $25", PURP);  // :1675
      continue;  // :1676
    }
    if (zs.has) loudShop(out, e, u, w - 0.9, 0, 3.6, zs.shop, num);  // :1678
    slab(out, e, u, 0.06, h - 1.75, jsMin(w - 1.6, 5.2), 0.8, 0.06, {0.12, 0.13, 0.15}, MT);  // :1679
    if (zs.has) signAt(out, e, u, h - 1.35, 0.1, sgF(zs.shop.name, 0.34, jsMin(w - 1.8, 5.0), (zs.shop.face.empty() ? "grotesque" : zs.shop.face.c_str()), "bold", zs.shop.sign == "neon" ? zs.shop.c : (zs.shop.ink ? *zs.shop.ink : WHITE), "back"));  // :1680
  }
  int m = 0;  // :1682
  for (double u = 6; u < L - 3; u += 12, m++) {  // :1683
    const V3 b = on(e, u, 0, 1.3), t = on(e, u, 9.0, 1.3);  // :1684
    tube(out, b, t, 0.11, 8, WHITE, MT, 0.08);  // :1685
    for (double sd : {-1.0, 1.0}) {  // :1686
      const V3 arm = on(e, u + sd * 0.7, 8.6, 1.3);  // :1687
      tube(out, on(e, u, 8.6, 1.3), arm, 0.035, 5, WHITE, MT);  // :1688
      box(out, arm[0], arm[1] - 0.12, arm[2], 0.1, 0.1, 0.1, {0.85, 0.85, 0.85}, MT);  // :1689
    }
    tube(out, on(e, u, 4.6, 1.3), on(e, u + 0.9, 4.6, 1.3), 0.03, 4, WHITE, MT);  // :1691
    const V3 bp = on(e, u + 0.75, 4.05, 1.3);  // :1692
    boxAlong(out, bp[0], bp[1], bp[2], 0.06, 0.45, 0.32, e.heading + M_PI / 2, WHITE, MT);  // :1693
    const ZS& shz = shops[(size_t)((m * 5) % (int)shops.size())];  // :1694
    if (shz.has) for (const double sd : {1.0, -1.0}) {  // :1695
      const double h2 = e.heading + (sd > 0 ? 0 : M_PI);
      const std::string nm0 = shz.shop.name.substr(0, shz.shop.name.find(' '));  // split(' ')[0]
      sign(out, sgF(nm0, 0.14, 0.55, "grotesque", "bold", Rgb{0.1, 0.1, 0.12}, "front"), signPoint(bp[0] + jsSin(h2) * 0.07, bp[1], bp[2] + jsCos(h2) * 0.07, h2));
    }
  }
  const double pu = 1.5;  // :1703
  for (double sd : {-1.0, 1.0}) slab(out, e, pu + sd * 0.75, 1.2, 0, 0.18, 10.5, 0.18, BLACK, MT);  // :1704
  slab(out, e, pu, 1.2, 4.6, 0.35, 5.6, 1.5, WHITE, MT);  // :1705
  for (double sd : {1.0, -1.0}) {  // :1706
    const V3 c = on(e, pu, 0, 1.2);  // :1707
    const double hd = e.heading + (sd > 0 ? M_PI / 2 : -M_PI / 2);  // :1708
    const double nx = jsSin(hd), nz = jsCos(hd);  // :1709
    { SignSpec s1 = sgF("zephyr", 0.45, 1.4, "grotesque", "", Rgb{0.25, 0.27, 0.3}, "back"); s1.vertical = true; sign(out, s1, signPoint(c[0] + nx * 0.19, 6.8, c[2] + nz * 0.19, hd)); }  // :1710
    sign(out, sgF("HOTEL", 0.2, 1.3, "grotesque", "bold", Rgb{0.25, 0.27, 0.3}, "back"), signPoint(c[0] + nx * 0.19, 9.3, c[2] + nz * 0.19, hd));  // :1711
    ellipse(out, {c[0] + nx * 0.19, 9.9, c[2] + nz * 0.19}, {jsCos(hd), 0, -jsSin(hd)}, {0, 1, 0}, {nx, 0, nz}, 0.45, 0.45, 16, {0.25, 0.27, 0.3}, MT);  // :1712
  }
  std::vector<Edge> bottoms;  // :1717
  for (int i = 0; i < (int)hotel.size(); i++) {  // :1718
    const Edge q = edgeAt(hotel, i);  // :1719
    if (!(q.L > 9 && q.nz < -0.9 && q.mid.z > zN + D + 15)) continue;  // :1720
    const double xa = jsMin(q.a.x, q.b.x), xb = jsMax(q.a.x, q.b.x);  // :1722
    bool westWall = false, eastWall = false;  // :1723
    for (const P2& p : hotel) { if (p.z < q.mid.z - 5 && p.x < xa + 0.5) westWall = true; if (p.z < q.mid.z - 5 && p.x > xb - 0.5) eastWall = true; }
    if (westWall && eastWall) bottoms.push_back(q);  // :1724
  }
  std::stable_sort(bottoms.begin(), bottoms.end(), [](const Edge& a, const Edge& b) { return a.L > b.L; });  // :1726
  if (bottoms.empty()) {  // :1728
    const double mx = (x0 + CW + x1) / 2;  // :1729
    bottoms.push_back(edgeAt(Ring{{mx + 13, zN + D0 + YARD}, {mx - 13, zN + D0 + YARD}}, 0));  // :1730
  }
  const double zOpen = zN + D + 2;  // :1732
  double wingN = zS;  // :1734
  for (const P2& p : hotel) if (p.z > zN + D + 1) wingN = jsMin(wingN, p.z);  // :1735
  auto pave = [&](double xa, double xb, double za, double zb, const Rgb& c) { capPolygon(out, Ring{{xa, zb}, {xb, zb}, {xb, za}, {xa, za}}, 0.04, c, CT); };  // :1736
  pave(x0 + CW, x1, zN + D, wingN + 0.3, {0.62, 0.55, 0.48});  // :1738
  for (size_t qi = 0; qi < bottoms.size(); qi++) { const Edge& q = bottoms[qi]; pave(jsMin(q.a.x, q.b.x), jsMax(q.a.x, q.b.x), wingN, q.mid.z, qi == 0 ? Rgb{0.55, 0.42, 0.34} : Rgb{0.62, 0.55, 0.48}); }  // :1739
  for (size_t qi = 1; qi < bottoms.size(); qi++) {  // :1740
    const Edge& q = bottoms[qi];
    const double xa = jsMin(q.a.x, q.b.x) + 1.5, xb = jsMax(q.a.x, q.b.x) - 1.5;  // :1741
    for (double z = zOpen + 3; z < q.mid.z - 3; z += 7) {  // :1742
      festoon(out, {xa, 4.5, z}, {xb, 4.5, z + 3}, 0.4);  // :1743
      cafeSet(out, (xa + xb) / 2, z + 1.5, 0, nullptr, {0.55, 0.38, 0.22});  // :1744
    }
    planter(out, xa + 1, q.mid.z - 2, 0, 0.8);  // :1746
    planter(out, xb - 1, q.mid.z - 2, 0, 0.8);  // :1747
  }
  for (double x = x0 + CW + 4; x < x1 - 4; x += 9) festoon(out, {x, 4.2, zN + D + 0.5}, {x + 4.5, 4.2, zN + D + 7}, 0.4);  // :1751
  const Edge& yard = bottoms[0];  // :1752
  const double yx0 = jsMin(yard.a.x, yard.b.x) + 2, yx1 = jsMax(yard.a.x, yard.b.x) - 2;  // :1754
  const double yz0 = zOpen, yz1 = yard.mid.z - 1.5;  // :1755
  auto at = [&](double fx, double fz) -> std::array<double, 2> { return {yx0 + (yx1 - yx0) * fx, yz0 + (yz1 - yz0) * fz}; };  // :1756
  for (const auto& f : std::array<std::array<double, 2>, 3>{{{0.2, 0.5}, {0.45, 0.35}, {0.75, 0.55}}}) {  // :1758
    const auto xz = at(f[0], f[1]);
    const double x = xz[0], z = xz[1];  // :1759
    prism(out, x, z, 0, 0.5, 0.9, 12, {0.75, 0.15, 0.12}, MT);  // :1760
    prism(out, x, z, 0.5, 0.52, 0.7, 12, {0.15, 0.15, 0.15}, MT);  // :1761
    box(out, x, 0.65, z, 0.35, 0.12, 0.35, {1.0, 0.55, 0.15}, EMIT);  // :1762
    for (int a = 0; a < 6; a++) {  // :1763
      const double cx = x + jsCos(a) * 2.1, cz = z + jsSin(a) * 2.1;  // :1764
      box(out, cx, 0.4, cz, 0.38, 0.4, 0.38, TEE()[a % 8], WT);  // :1765
      box(out, cx + jsCos(a) * 0.35, 0.85, cz + jsSin(a) * 0.35, 0.38, 0.45, 0.06, TEE()[a % 8], WT);  // :1766
    }
  }
  {  // :1770 the life-size Connect Four
    const auto xz = at(0.32, 0.15);
    const double x = xz[0], z = xz[1];
    box(out, x, 1.1, z, 1.3, 1.1, 0.08, {0.1, 0.3, 0.75}, MT);  // :1772
    for (int r = 0; r < 6; r++) for (int c = 0; c < 7; c++) if ((r * 7 + c) % 3 != 2) {  // :1773
      const double dx = x - 1.08 + c * 0.36, dy = 0.25 + r * 0.36;
      for (double sz : {1.0, -1.0}) out.quad({{{dx - 0.13, dy - 0.13, z + sz * 0.09}, {dx + 0.13, dy - 0.13, z + sz * 0.09}, {dx + 0.13, dy + 0.13, z + sz * 0.09}, {dx - 0.13, dy + 0.13, z + sz * 0.09}}}, {0, 0, sz}, UVQ, (r + c) % 2 ? Rgb{0.9, 0.12, 0.12} : Rgb{1.0, 0.85, 0.1}, MT);
    }
    for (double sd : {-1.0, 1.0}) box(out, x + sd * 1.35, 0.5, z, 0.06, 0.5, 0.5, {0.1, 0.3, 0.75}, MT);  // :1774
  }
  {  // :1777 the giant Jenga
    const auto xz = at(0.6, 0.18);
    const double x = xz[0], z = xz[1];
    for (int r = 0; r < 10; r++) for (int c = -1; c <= 1; c++) if ((r + c) % 4 != 0) box(out, x + (r % 2 ? 0 : c * 0.34), 0.08 + r * 0.16, z + (r % 2 ? c * 0.34 : 0), r % 2 ? 0.5 : 0.15, 0.07, r % 2 ? 0.15 : 0.5, {0.85, 0.7, 0.45}, WT);
  }
  {  // :1779 the periscope
    const auto xz = at(0.88, 0.25);
    const double x = xz[0], z = xz[1];
    tube(out, {x, 0, z}, {x, 7.5, z}, 0.25, 10, {0.55, 0.58, 0.6}, MT);
    box(out, x, 7.6, z - 0.3, 0.35, 0.35, 0.6, {0.55, 0.58, 0.6}, MT);
    box(out, x, 7.6, z - 0.92, 0.25, 0.25, 0.02, {0.15, 0.2, 0.25}, GT);
    box(out, x, 1.5, z + 0.3, 0.3, 0.12, 0.25, {0.2, 0.2, 0.22}, MT);
  }
  for (const auto& f : std::array<std::array<double, 2>, 2>{{{0.12, 0.8}, {0.55, 0.8}}}) {  // :1781
    const auto xz = at(f[0], f[1]);
    const double x = xz[0], z = xz[1];  // :1782
    box(out, x, 0.74, z, 1.37, 0.03, 0.76, {0.1, 0.45, 0.3}, MT);  // :1783
    box(out, x, 0.84, z, 0.02, 0.08, 0.8, WHITE, MT);  // :1784
    for (double sx : {-1.0, 1.0}) box(out, x + sx * 1.1, 0.37, z, 0.05, 0.37, 0.5, {0.2, 0.2, 0.2}, MT);  // :1785
  }
  {  // :1787 the vintage camper
    const auto xz = at(0.88, 0.75);
    const double x = xz[0], z = xz[1];
    for (int s = 0; s < 8; s++) { const double a = (s / 8.0) * M_PI; box(out, x, 1.2 + jsSin(a) * 1.1, z + jsCos(a) * 2.6, 1.15, 0.06, 0.4, {0.82, 0.84, 0.86}, MT); }  // :1788
    box(out, x, 1.1, z, 1.15, 0.9, 2.6, {0.82, 0.84, 0.86}, MT);  // :1789
    box(out, x - 1.17, 1.4, z, 0.02, 0.4, 1.2, {0.2, 0.25, 0.3}, GT);  // :1790
    box(out, x - 1.6, 1.0, z, 0.45, 0.04, 1.2, {0.95, 0.75, 0.2}, WT);  // :1791
    for (double sz : {-1.4, 1.4}) prism(out, x, z + sz, 0, 0.35, 0.33, 8, {0.12, 0.12, 0.12}, MT);  // :1792
    sign(out, sgF("PIZZA", 0.22, 1.2, "brush", "", Rgb{0.85, 0.1, 0.1}, "front"), signPoint(x - 1.19, 1.95, z, -M_PI / 2));  // :1793
  }
  for (int a = 0; a < 10; a++) {  // :1795
    const auto xz = at(0.1 + (a % 5) * 0.18, a < 5 ? 0.62 : 0.38);  // :1796
    const double x = xz[0], z = xz[1];
    const Rgb c = TEE()[(a * 3) % 8];  // :1797
    box(out, x + 1.1, 0.35, z, 0.3, 0.05, 0.3, c, WT);  // :1798
    box(out, x + 1.1, 0.7, z + 0.3, 0.3, 0.35, 0.04, c, WT);  // :1799
  }
  for (double f = 0.1; f < 1; f += 0.2) { const auto a = at(f, 0.02), b = at(f + 0.1, 0.98); festoon(out, {a[0], 4.5, a[1]}, {b[0], 4.5, b[1]}, 0.5, 0.6); }  // :1802
}

// wharf-landside.ts:1936 APPLEBEE'S glass corner
inline void applebeesCorner(MeshBuilder& out, const Edge& e, double u, double w, double G) {
  const Rgb RED{0.78, 0.06, 0.1};  // :1937
  { sf_wharf_shops_ts::OpenSpec sp; sp.kind = "dining"; sp.seed = 3; sp.depth = 3.6; sp.back = Rgb{0.6, 0.35, 0.25}; sp.seat = Rgb{0.55, 0.1, 0.1}; sp.cloth = Rgb{0.3, 0.2, 0.14}; sf_wharf_shops_ts::openFront(out, e, u, w - 0.7, 0, G - 0.6, sp); }  // :1938
  for (int k = 0; k <= 4; k++) slab(out, e, u - (w - 0.7) / 2 + (k * (w - 0.7)) / 4, 0.1, 0, 0.12, G - 0.6, 0.12, RED, MT);  // :1939
  for (double y : {0.5, G - 0.75}) slab(out, e, u, 0.1, y, w - 0.6, 0.1, 0.12, RED, MT);  // :1940
  slab(out, e, u, 0.25, G - 0.6, w, 0.95, 0.4, RED, MT);  // :1941
  ellipse(out, on(e, u - w / 2 + 0.75, G - 0.12, 0.47), {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.36, 0.36, 12, {0.98, 0.2, 0.2}, MT);  // :1942
  tube(out, on(e, u - w / 2 + 0.75, G + 0.2, 0.48), on(e, u - w / 2 + 0.95, G + 0.42, 0.48), 0.04, 3, {0.2, 0.55, 0.2}, MT);  // :1943
  signAt(out, e, u + 0.4, G - 0.13, 0.48, sgF("Applebee's", 0.48, w - 1.9, "grotesque", "bold", WHITE, "self"));  // :1944
}

// wharf-landside.ts:1882 Ripley's JEFFERSON ground floor
inline void ripleysJefferson(MeshBuilder& out, const Fit& fit, const Edge& e, double G, double SP) {
  const Rgb RED{0.78, 0.1, 0.12}, REDD{0.6, 0.07, 0.09}, YEL{1.0, 0.8, 0.12}, TEAL{0.1, 0.55, 0.58};  // :1883
  const double L = e.L, SH = G - 0.4;  // :1884
  const double PF = jsMin(11, L * 0.34), MW = 5.0, AW = jsMin(7, L * 0.22), au = PF + 0.3 + AW / 2, mu = PF + AW + 0.9 + MW / 2;  // :1885
  const double wc0 = mu + MW / 2 + 0.5, wc1 = L - 0.6;  // :1886
  const std::vector<Shop> pacific = {  // :1887
    S("HOODY 2 for $20", "SWEATSHIRTS \xC2\xB7"" JACKETS \xC2\xB7"" T-SHIRTS", "board", Rgb(WHITE), Rgb(Rgb{0.82, 0.06, 0.08}), std::nullopt, "", true, 1, true, "block"),
    S("HOODY for $20", "SAN FRANCISCO \xC2\xB7"" ALCATRAZ", "board", Rgb(Rgb{0.08, 0.08, 0.09}), Rgb(Rgb{0.98, 0.84, 0.12}), std::nullopt, "", true, 1, true, "block"),
  };
  const std::vector<Shop> wharfC = {S("WHARF CENTRAL", "GIFTS \xC2\xB7"" APPAREL", "box", Rgb(Rgb{0.12, 0.3, 0.7}), Rgb(WHITE), std::nullopt, "", true, 1, true, "block")};  // :1891
  std::vector<std::array<double, 4>> holes;  // :1894
  for (const auto& h : shopRowHoles(0.4, PF, SH, pacific)) holes.push_back(hole4(h));
  holes.push_back({mu, MW - 1.2, G - 0.9, 0});
  if (wc1 - wc0 > 3) for (const auto& h : shopRowHoles(wc0, wc1, SH, wharfC)) holes.push_back(hole4(h));
  holes.push_back({au, AW - 0.7, G - 0.6, 0});
  sf_wharf_shops_ts::openWall(out, e, 0, G, holes, REDD, ST);  // :1900
  shopRow(out, e, 0.4, PF, 0, SH, pacific, 41);  // :1901
  if (wc1 - wc0 > 3) shopRow(out, e, wc0, wc1, 0, SH, wharfC, 93);  // :1902
  const double hy = G + 0.1, hd = 1.5;  // :1904
  out.quad({{on(e, 0.2, hy + 1.0, 0.05), on(e, PF + 0.2, hy + 1.0, 0.05), on(e, PF + 0.2, hy, hd), on(e, 0.2, hy, hd)}}, {e.nx * 0.55, 0.83, e.nz * 0.55}, UVQ, {0.38, 0.39, 0.42}, surfaceTag("tile"));  // :1905
  for (double uu : {0.2, PF + 0.2}) out.quad({{on(e, uu, hy, 0.05), on(e, uu, hy, hd), on(e, uu, hy + 1.0, 0.05), on(e, uu, hy + 1.0, 0.05)}}, {e.tx, 0, e.tz}, UVQ, {0.3, 0.31, 0.33}, surfaceTag("tile"));  // :1906
  slab(out, e, PF / 2 + 0.2, hd, hy - 0.5, PF, 0.5, 0.08, TEAL, WT);  // :1907
  { SignSpec ss = sgF("PACIFIC FAIR SHOPS", 0.27, PF - 1, "roman", "bold", WHITE, "front"); ss.tracking = 0.12; signAt(out, e, PF / 2 + 0.2, hy - 0.25, hd + 0.05, ss); }  // :1908
  for (int k = 0; k < (int)std::floor(PF / 0.6); k++) {  // :1909
    const Rgb c = HOODIE()[(k * 3) % HOODIE().size()];
    const double hu = 0.6 + k * 0.6;  // :1910
    panel(out, e, hu, hd - 0.05, hy - 1.35, 0.48, 0.8, c, WT);  // :1911
  }
  placard(out, e, PF * 0.25, G + 1.4, 0.2, 2.6, 1.2, {0.82, 0.06, 0.08}, "HOODY $20", WHITE, "2 FOR $20 \xC2\xB7"" ALL SIZES");  // :1913
  placard(out, e, PF * 0.75, G + 1.4, 0.2, 2.6, 1.2, {0.98, 0.84, 0.12}, "SALE", {0.82, 0.06, 0.08}, "HOODIES \xC2\xB7"" TEES \xC2\xB7"" HATS");  // :1914
  for (int k : {0, 1}) hoodieRack(out, e, 1.8 + k * (PF / 2), 1.5, groundOn(fit, e, 2 + k * 5, 1.5), 4 + k, k ? "2/$20" : "$20");  // :1915
  postcardSpinner(out, e, PF - 1.0, 1.1, groundOn(fit, e, PF - 1, 1.1), 2);  // :1916
  aFrame(out, e, PF * 0.5, 2.2, groundOn(fit, e, PF * 0.5, 2.2), {0.82, 0.06, 0.08}, "HOODY $20", WHITE);  // :1917
  { sf_wharf_shops_ts::OpenSpec sp; sp.kind = "goods"; sp.seed = 7; sp.depth = 3.0; sp.back = Rgb{0.3, 0.12, 0.35}; sf_wharf_shops_ts::openFront(out, e, mu, MW - 1.2, 0, G - 0.9, sp); }  // :1919
  const Rgb SIL{0.8, 0.81, 0.83};  // :1920
  for (int j = 0; j < 10; j++) {  // :1921
    const double a0 = (j / 10.0) * M_PI, a1 = ((j + 1) / 10.0) * M_PI;  // :1922
    auto P = [&](double a, double rr) -> V3 { return on(e, mu + jsCos(a) * rr, G - 0.2 + jsSin(a) * rr * 0.55, 1.2); };  // :1923
    out.quad({{P(a0, 0), P(a0, MW / 2), P(a1, MW / 2), P(a1, 0)}}, {e.nx, 0, e.nz}, UVQ, j % 2 ? SIL : Rgb{0.65, 0.66, 0.7}, MT);  // :1924
  }
  slab(out, e, mu, 0.6, G - 0.5, MW + 0.6, 0.35, 1.3, SIL, MT);  // :1926
  { SignSpec ss = sgF("Ripley's Believe It or Not!", 0.36, MW - 0.6, "brush", "", YEL, "self"); ss.halo = Rgb{0.7, 0.08, 0.08}; signAt(out, e, mu, G + 0.45, 1.25, ss); }  // :1927
  bulbLine(out, on(e, mu - MW / 2, G - 0.32, 1.27), on(e, mu + MW / 2, G - 0.32, 1.27), 0.25, 0.05);  // :1928
  blade(out, e, mu + MW / 2 + 0.2, G + 1.2, 4.8, RED, "RIPLEYS", YEL, true, 1.0, "block");  // :1929
  { SignSpec ss = sgF("Ripley's Believe It or Not!", 0.85, L * 0.85, "brush", "", YEL, "self"); ss.halo = Rgb{0.7, 0.08, 0.08}; signAt(out, e, L * 0.45, SP - 1.6, 0.16, ss); }  // :1931
  applebeesCorner(out, e, au, AW, G);  // :1932
}

// wharf-landside.ts:1948 Ripley's TAYLOR face
inline void ripleysTaylor(MeshBuilder& out, const Fit&, const Edge& e, const std::optional<Edge>&, double G, double SP) {
  const double L = e.L, SH = G - 0.4;  // :1949
  const std::vector<Shop> shops = {  // :1950
    S("WHARF CENTRAL", "T-SHIRTS \xC2\xB7"" HOODIES \xC2\xB7"" GIFTS", "board", Rgb(WHITE), Rgb(Rgb{0.8, 0.1, 0.12}), std::nullopt, "", true, 1, true, "block"),
    S("WHARF CENTRAL", "SAN FRANCISCO SOUVENIRS", "board", Rgb(WHITE), Rgb(Rgb{0.8, 0.1, 0.12}), std::nullopt, "", true, 1, true, "block"),
  };
  std::vector<std::array<double, 4>> holes;
  for (const auto& h : shopRowHoles(0.6, L - 0.6, SH, shops)) holes.push_back(hole4(h));
  sf_wharf_shops_ts::openWall(out, e, 0, G, holes, {0.6, 0.07, 0.09}, ST);  // :1954
  shopRow(out, e, 0.6, L - 0.6, 0, SH, shops, 91);  // :1955
  const double ap = L * 0.7;  // :1957
  ellipse(out, on(e, ap - 1.6, SP + 0.6, 0.12), {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.55, 0.55, 14, {0.85, 0.1, 0.12}, MT);  // :1958
  { SignSpec ss = sgF("Applebee's", 0.5, 3.6, "grotesque", "bold", WHITE, "self"); ss.halo = Rgb{0.6, 0.05, 0.08}; signAt(out, e, ap + 0.6, SP + 0.6, 0.12, ss); }  // :1959
}

// wharf-landside.ts:1807 RIPLEY'S BELIEVE IT OR NOT!, 175 Jefferson at Taylor
inline void ripleys(MeshBuilder& out, const Fit& fit) {
  const double FRONT = 351;  // :1808
  const Ring ring = towerRing(fit);  // :1809
  const Rgb RED{0.78, 0.1, 0.12}, REDD{0.6, 0.07, 0.09}, SKY{0.55, 0.72, 0.88};  // :1810
  const double G = 4.2, SP = 10.4, H = 13.2;  // :1811
  const std::optional<Edge> eJ = frontFacing(ring, FRONT, 351, 8), eT = frontFacing(ring, FRONT, 261, 8);  // :1812
  std::vector<bool> skip(ring.size(), false);  // :1813
  for (const std::optional<Edge>* ep : {&eJ, &eT}) if (*ep) {  // :1814
    const std::vector<int> keepv = offFront(ring, **ep);
    for (int i = 0; i < (int)ring.size(); i++) if (std::find(keepv.begin(), keepv.end(), i) == keepv.end()) skip[i] = true;
  }
  {
    std::vector<int> ed;
    for (int i = 0; i < (int)ring.size(); i++) if (!skip[i]) ed.push_back(i);
    TowerFace f; f.kind = FaceKind::blank; f.wall = REDD; f.material = "stucco"; faceBand(out, ring, 0, G, f, &ed);  // :1815
  }
  blankBand(out, ring, G, H - 0.4, REDD, "stucco");  // :1816
  capPolygon(out, ring, H - 0.4, {0.42, 0.42, 0.44}, CT);  // :1817
  int bay = 0;  // :1818
  for (double b : {351.0, 261.0}) {  // :1819
    const std::optional<Edge> eo = frontFacing(ring, FRONT, b, 8);  // :1820
    if (!eo) continue;  // :1821
    const Edge e = *eo;
    const double n = jsMax(2, jsRound(e.L / 5.4)), bw = e.L / n;  // :1822
    for (int k = 0; k < (int)n; k++, bay++) {  // :1823
      const double u = (k + 0.5) * bw, r = bw / 2 - 0.45;  // :1824
      panel(out, e, u, 0.08, G + 0.6, bw - 0.9, SP - G - 0.9, SKY, MT);  // :1826
      panel(out, e, u, 0.08, SP - 0.3, bw - 0.9, 0.3, {0.16, 0.19, 0.24}, GT);  // :1827
      const int N = 8;  // :1828
      for (int j = 0; j < N; j++) {  // :1829
        const double a0 = ((double)j / N) * M_PI, a1 = ((double)(j + 1) / N) * M_PI;  // :1830
        auto P = [&](double a, double rr, double o) -> V3 { return on(e, u + jsCos(a) * rr, SP + jsSin(a) * rr * 0.85, o); };  // :1831
        out.quad({{P(a0, 0, 0.08), P(a0, r, 0.08), P(a1, r, 0.08), P(a1, 0, 0.08)}}, {e.nx, 0, e.nz}, UVQ, {0.16, 0.19, 0.24}, GT);  // :1832
        out.quad({{P(a0, r, 0.45), P(a0, r + 0.75, 0.45), P(a1, r + 0.75, 0.45), P(a1, r, 0.45)}}, {e.nx, 0, e.nz}, UVQ, RED, ST);  // :1834
        out.quad({{P(a0, r + 0.75, 0.45), P(a0, r + 0.75, 0.0), P(a1, r + 0.75, 0.0), P(a1, r + 0.75, 0.45)}}, {e.nx * 0.3, 0.9, e.nz * 0.3}, UVQ, RED, ST);  // :1835
      }
      for (int m = 1; m < 3; m++) panel(out, e, u - (bw - 0.9) / 2 + (m * (bw - 0.9)) / 3, 0.1, SP - 0.3, 0.06, r * 0.85 + 0.3, {0.75, 0.75, 0.78}, MT);  // :1837
      for (double sd : {-1.0, 1.0}) {  // :1839
        const double pu = u + sd * bw / 2;  // :1840
        slab(out, e, pu, 0.2, 0, 0.7, SP, 0.45, RED, ST);  // :1841
        slab(out, e, pu, 0.25, G, 1.1, SP - G, 0.5, RED, ST);  // :1842
      }
      const int pic = bay % 4;  // :1845
      if (pic == 0) {  // :1846
        for (double d : {-0.8, 0.8}) panel(out, e, u + d * bw * 0.3, 0.1, G + 0.6, 0.35, SP - G - 1.3, {0.85, 0.25, 0.15}, MT);  // :1847
        panel(out, e, u, 0.1, G + 2.0, bw - 1.0, 0.25, {0.85, 0.25, 0.15}, MT);  // :1848
      } else if (pic == 1) {  // :1849
        const V3 c = on(e, u, G + 3.1, 0.11);  // :1850
        out.quad({{{c[0] - e.tx * 1.4, c[1], c[2] - e.tz * 1.4}, {c[0], c[1] - 1.4, c[2]}, {c[0] + e.tx * 1.4, c[1], c[2] + e.tz * 1.4}, {c[0], c[1] + 1.4, c[2]}}}, {e.nx, 0, e.nz}, UVQ, {1.0, 0.85, 0.15}, MT);  // :1851
        signAt(out, e, u, G + 2.9, 0.13, sgF("XING", 0.35, 1.4, "grotesque", "bold", Rgb{0.1, 0.1, 0.1}, "none"));  // :1852
      } else if (pic == 2) {  // :1853
        panel(out, e, u, 0.1, G + 0.8, bw - 1.6, 2.0, {0.85, 0.75, 0.6}, MT);  // :1854
        const V3 d = on(e, u, G + 2.8, 0.11);  // :1855
        ellipse(out, d, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 1.2, 1.0, 12, {0.75, 0.62, 0.48}, MT);  // :1856
      }
    }
    if (b == 261) ripleysTaylor(out, fit, e, eJ, G, SP);  // :1860
    else ripleysJefferson(out, fit, e, G, SP);  // :1861
  }
  const std::optional<Edge> eEo = frontFacing(ring, FRONT, 81, 12);  // :1864
  if (eEo) {  // :1865
    const Edge& eE = *eEo;
    const double u = eE.L * 0.55, w = jsMin(16, eE.L - 6);  // :1866
    panel(out, eE, u, 0.06, 7.4, w, 5.0, {0.98, 0.82, 0.12}, MT);  // :1867
    panel(out, eE, u, 0.07, 7.6, w - 0.4, 0.5, RED, MT);  // :1868
    panel(out, eE, u, 0.07, 11.7, w - 0.4, 0.5, RED, MT);  // :1869
    { SignSpec s1 = sgF("Believe It or Not!", 1.2, w - 1.2, "brush", "", RED, "front"); s1.halo = WHITE; signAt(out, eE, u, 10.2, 0.09, s1); }  // :1870
    signAt(out, eE, u, 8.55, 0.09, sgF("RIPLEY'S ODDITORIUM \xC2\xB7 OPEN 10 AM \xE2\x80\x93 10 PM", 0.38, w - 1.6, "block", "", Rgb{0.1, 0.1, 0.12}, "front"));  // :1871
  }
}

// wharf-landside.ts:1962 WHARF_LANDSIDE
inline bool has(const std::string& key) {
  static const char* K[] = {"argonautHotel", "anchorsLandingGarage", "anchorCourtHotel", "anchorCourtLife", "canneryNorth", "canneryBeach", "canneryCourt", "jonesStrip",
    "supremeCrab", "taylorGalleries", "taylorRow", "hoodieStore", "wharfInn", "polloCampero", "zephyrHotel", "ripleys", "anchorCourtWestA", "anchorCourtWestB", "anchorPassageA", "anchorPassageB"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (!has(key)) return false;
  const std::vector<Shop>& CS = COURT_SHOPS();
  auto run = [&](const std::function<void(MeshBuilder&, const Fit&)>& f) { graded(out, fit, f); };
  if (key == "argonautHotel") argonautHotel(out, fit);  // (not graded)
  else if (key == "anchorsLandingGarage") run(anchorsLandingGarage);
  else if (key == "anchorCourtHotel") run(anchorCourtHotel);
  else if (key == "anchorCourtLife") run(anchorCourtLife);
  else if (key == "canneryNorth") run([](MeshBuilder& o, const Fit& f) { cannery(o, f, true); });
  else if (key == "canneryBeach") run([](MeshBuilder& o, const Fit& f) { cannery(o, f, false); });
  else if (key == "canneryCourt") run(canneryCourt);
  else if (key == "jonesStrip") run(jonesStrip);
  else if (key == "supremeCrab") run(supremeCrab);
  else if (key == "taylorGalleries") run(taylorGalleries);
  else if (key == "taylorRow") run(taylorRow);
  else if (key == "hoodieStore") run(hoodieStore);
  else if (key == "wharfInn") run(wharfInn);
  else if (key == "polloCampero") run(polloCampero);
  else if (key == "zephyrHotel") run(zephyrHotel);
  else if (key == "ripleys") run(ripleys);
  else if (key == "anchorCourtWestA") { const std::vector<Shop> v = {CS[2], CS[7], CS[4]}; run([&](MeshBuilder& o, const Fit& f) { courtWall(o, f, v, 21); }); }
  else if (key == "anchorCourtWestB") { const std::vector<Shop> v = {CS[9], CS[3]}; run([&](MeshBuilder& o, const Fit& f) { courtWall(o, f, v, 23); }); }
  else if (key == "anchorPassageA") { const std::vector<Shop> v = {CS[11], CS[0], CS[5]}; run([&](MeshBuilder& o, const Fit& f) { courtWall(o, f, v, 25, true); }); }
  else if (key == "anchorPassageB") { const std::vector<Shop> v = {CS[8], CS[1]}; run([&](MeshBuilder& o, const Fit& f) { courtWall(o, f, v, 27, true); }); }
  return true;
}

}  // namespace sf_wharf_landside_ts
}  // namespace geo
