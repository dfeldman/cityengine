// landmarks/sf/wharf-landside.ts — Fisherman's Wharf land side and interior courts. Line-by-line; `// wharf-landside.ts:N` tags.
// sign()/signAt() are no-ops (signage.hpp): lettering is dropped throughout. Local helpers shadow the kit's where the TS has its
// own copy (edgeToward returns an index here, offFront, graded needs fit.ring, bulbRow's default size).
#pragma once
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
  }
  {  // :210 THE VISITOR CENTER BOARD
    const double vu = cornerU + dir * 11;  // :211
    for (double d : {-3.0, 3.0}) slab(out, hy, vu + d, -0.5, H - 0.3, 0.12, 1.0, 0.12, {0.35, 0.35, 0.37}, MT);  // :212
    slab(out, hy, vu, -0.25, H + 0.6, 7.2, 1.15, 0.12, {0.9, 0.9, 0.88}, MT);  // :213
    slab(out, hy, vu, -0.45, H + 0.55, 7.3, 1.25, 0.2, {0.35, 0.35, 0.37}, MT);  // :214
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
    tube(out, on(hy, mu, g + 4.3, 0.05), on(hy, mu, g + 4.15, 2.5), 0.04, 5, IRON, MT);  // :237
    slab(out, hy, mu + dir * 1.8, 0.05, g + 2.3, 1.6, 0.7, 0.05, {0.36, 0.25, 0.16}, MT);  // :239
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
    tube(out, on(je, lu, g + 4.55, 0.05), on(je, lu, g + 4.55, 1.8), 0.035, 5, IRON, MT);  // :270
  }
}

// wharf-landside.ts:285 THE LOUD SHOPFRONT
struct Shop {
  std::string name, sub;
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
  (void)ink;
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
  const double bw = w - 0.3;  // :345
  if (s.sign == "board") {  // :348
    slab(out, e, u, 0.1, sy, bw, 0.95, 0.14, s.c, WT);  // :349
  } else if (s.sign == "box") {  // :353
    slab(out, e, u, 0.25, sy - 0.05, bw, 1.05, 0.45, s.c, MT);  // :354
    slab(out, e, u, 0.48, sy + 0.02, bw - 0.12, 0.91, 0.02, s.c, EMIT);  // :355
  } else if (s.sign == "neon") {  // :360
    slab(out, e, u, 0.1, sy - 0.05, bw, 1.05, 0.12, {0.06, 0.06, 0.08}, MT);  // :361
    const Rgb n2 = s.stripe ? *s.stripe : s.c;  // :365
    slab(out, e, u, 0.17, sy - 0.0, bw - 0.12, 0.035, 0.03, n2, EMIT);  // :366
    slab(out, e, u, 0.17, sy + 0.92, bw - 0.12, 0.035, 0.03, n2, EMIT);  // :367
    for (double k : {-0.5, 0.5}) slab(out, e, u + k * (bw - 0.12), 0.17, sy, 0.035, 0.95, 0.03, n2, EMIT);  // :368
  } else if (s.sign == "bulbs") {  // :371
    slab(out, e, u, 0.12, sy - 0.1, bw, 1.15, 0.18, s.c, MT);  // :372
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
    slab(out, e, u, 0.08, ay + 0.85, bw, 0.75, 0.1, s.c, WT);  // :393
  } else if (s.sign == "eyebrow") {  // :401
    slab(out, e, u, 0.6, sy + 0.05, bw, 0.3, 1.2, s.c, MT);  // :403
    slab(out, e, u, 0.6, sy + 0.03, bw - 0.2, 0.02, 1.1, WARM, EMIT);  // :404
  }
  // 'script': lettering only (:397-399)
  if (!s.blade.empty()) {  // :410
    const double bu = u + ((seed % 2) ? -1 : 1) * (w / 2 - 0.4);  // :412
    const V3 p = on(e, bu, y + H + 0.2, 0.95);
    const double hd = e.heading + M_PI / 2;  // :413
    tube(out, on(e, bu, y + H + 0.85, 0.02), on(e, bu, y + H + 0.85, 1.75), 0.03, 4, {0.1, 0.1, 0.1}, MT);  // :414
    boxAlong(out, p[0], p[1], p[2], 0.75, 0.55, 0.06, hd, s.c, MT);  // :415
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
  const size_t v0 = out.positions.size() / 3;  // :490
  Fit f2 = fit;  // :492
  f2.grade = 0;
  if (fit.groundAt) { const auto ga = fit.groundAt; f2.groundAt = [ga, g](double x, double z) { return ga(x, z) - g; }; }
  build(out, f2);
  for (size_t i = v0; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += g;  // :493
  if (g > 0 && fit.ring) { TowerFace f; f.kind = FaceKind::blank; f.wall = skirt; f.material = "concrete"; faceBand(out, towerRing(fit), 0, g + 0.05, f); }  // :496
}

