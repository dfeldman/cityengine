// landmarks/sf/wharf-shops.ts — Fisherman's Wharf shops (34 placed builders) + openFront/openWall/patioTable/flowerBasket shared with wharf-landside.
// Line-by-line; `// wharf-shops.ts:N` tags. sign()/signAt() are documented no-ops (signage.hpp): every sign call is dropped.
#pragma once
#include "../furniture_marks.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "sf_wharf_kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_wharf_shops_ts {
using namespace sf_wharf_kit;  // names only; our own helpers below hide any clash

inline const double BT = surfaceTag("brick"), CT = surfaceTag("concrete"), MT = surfaceTag("metal"), GT = surfaceTag("glass");  // :20
inline const double WT = surfaceTag("clapboard"), ST = surfaceTag("stucco"), AT = surfaceTag("ashlar"), FT = surfaceTag("foliage");
inline const Rgb WARM{1.0, 0.86, 0.55}, WHITE{0.96, 0.96, 0.94}, DARKGL{0.16, 0.19, 0.22};

// wharf-shops.ts:55 the part of a ring at least `d` behind edge `e`'s line (Sutherland-Hodgman against one half-plane)
inline Ring clipBehind(const Ring& ring, const Edge& e, double d) {
  auto f = [&](const P2& p) -> double { return (p.x - e.a.x) * e.nx + (p.z - e.a.z) * e.nz + d; };
  Ring outR;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 p = ring[i], q = ring[(i + 1) % ring.size()];
    const double fp = f(p), fq = f(q);
    if (fp <= 0) outR.push_back(p);
    if ((fp <= 0) != (fq <= 0)) {
      const double t = fp / (fp - fq);
      outR.push_back({p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t});
    }
  }
  return outR;
}

// wharf-shops.ts:71 the edge of the ring facing most squarely local -z, >= `min` long
inline int facingFront(const Ring& ring, double min = 8) {
  int best = 0;
  double score = -INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const Edge e = edgeAt(ring, (int)i);
    if (e.L < min) continue;
    if (-e.nz > score) { score = -e.nz; best = (int)i; }
  }
  return best;
}

// wharf-shops.ts:85 the street front as ONE straight edge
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
inline Edge frontEdge(const Ring& ring) { return frontEdge(ring, edgeFacing(ring, 180)); }

// wharf-shops.ts:100 a window of glass with a steel grid over it
inline void gridWindow(MeshBuilder& out, const Edge& e, double u, double y0, double w, double h, double cols, double rows, const Rgb& frame, double o = 0.04) {
  slab(out, e, u, o, y0, w, h, 0.04, DARKGL, GT);
  for (int c = 0; c <= (int)cols; c++) slab(out, e, u - w / 2 + (w * c) / cols, o + 0.04, y0, 0.07, h, 0.05, frame, MT);
  for (int r = 0; r <= (int)rows; r++) slab(out, e, u, o + 0.04, y0 + (h * r) / rows - 0.035, w, 0.07, 0.05, frame, MT);
}

// wharf-shops.ts:119 what an open bay holds
struct OpenSpec {
  std::string kind;  // crab bar tables goods dining gallery candy
  std::optional<double> depth, seed;
  std::optional<Rgb> back, seat, cloth;
};

inline const std::array<Rgb, 8>& GOODS() {  // :133
  static const std::array<Rgb, 8> G = {{{0.9, 0.2, 0.2}, {0.2, 0.45, 0.85}, {0.98, 0.8, 0.2}, {0.2, 0.65, 0.4}, {0.95, 0.5, 0.15}, {0.85, 0.3, 0.6}, {0.95, 0.95, 0.95}, {0.12, 0.12, 0.14}}};
  return G;
}
inline const Rgb CRAB{0.92, 0.24, 0.1}, ICE{0.74, 0.84, 0.92}, STEELC{0.46, 0.48, 0.51};
inline const Rgb& goods(double i, size_t n = 8) { return GOODS()[(size_t)std::fmod(i, (double)n)]; }  // GOODS[i % n]

// wharf-shops.ts:137 a flat quad on edge `e`'s line system
inline void q4(MeshBuilder& out, const Edge& e, const std::array<std::array<double, 3>, 4>& pts, const V3& n, const Rgb& c, double tag) {
  out.quad({{on(e, pts[0][0], pts[0][1], pts[0][2]), on(e, pts[1][0], pts[1][1], pts[1][2]), on(e, pts[2][0], pts[2][1], pts[2][2]), on(e, pts[3][0], pts[3][1], pts[3][2])}}, n, UVQ, c, tag);
}

// wharf-shops.ts:147 the wall of edge `e` from y0 to y1 with OPENINGS cut in it — each [u, w, h, sill]
inline void openWall(MeshBuilder& out, const Edge& e, double y0, double y1, std::vector<std::array<double, 4>> holes, const Rgb& c, double tag, double o = 0, double ua = 0, std::optional<double> ubo = std::nullopt) {
  const double ub = ubo ? *ubo : e.L;
  std::stable_sort(holes.begin(), holes.end(), [](const std::array<double, 4>& a, const std::array<double, 4>& b) { return a[0] < b[0]; });  // :148
  const V3 n{e.nx, 0, e.nz};  // :149
  double u = ua;  // :150
  for (const auto& hl : holes) {  // :151
    const double hu = hl[0], hw = hl[1], hh = hl[2], sill = hl[3];
    const double a = jsMax(u, hu - hw / 2), b = jsMin(ub, hu + hw / 2);  // :152
    if (a > u + 0.01) q4(out, e, {{{u, y0, o}, {a, y0, o}, {a, y1, o}, {u, y1, o}}}, n, c, tag);  // :153
    if (sill > 0.01) q4(out, e, {{{a, y0, o}, {b, y0, o}, {b, y0 + sill, o}, {a, y0 + sill, o}}}, n, c, tag);  // :154
    if (y0 + sill + hh < y1 - 0.01) q4(out, e, {{{a, y0 + sill + hh, o}, {b, y0 + sill + hh, o}, {b, y1, o}, {a, y1, o}}}, n, c, tag);  // :155
    u = jsMax(u, b);  // :156
  }
  if (u < ub - 0.01) q4(out, e, {{{u, y0, o}, {ub, y0, o}, {ub, y1, o}, {u, y1, o}}}, n, c, tag);  // :158
}

// wharf-shops.ts:166 AN OPEN BAY on edge `e`
inline void openFront(MeshBuilder& out, const Edge& e, double u, double w, double y0, double h, const OpenSpec& sp) {
  const double d = sp.depth ? *sp.depth : 2.6, seed = sp.seed ? *sp.seed : 0;  // :167
  const Rgb back = sp.back ? *sp.back : Rgb{0.52, 0.42, 0.32};  // :168
  const Rgb side{back[0] * 0.8, back[1] * 0.8, back[2] * 0.8};
  const double u0 = u - w / 2, u1 = u + w / 2, y1 = y0 + h;  // :169
  const double tx = e.tx, tz = e.tz;  // :170
  q4(out, e, {{{u0, y0, -d}, {u1, y0, -d}, {u1, y1, -d}, {u0, y1, -d}}}, {e.nx, 0, e.nz}, back, WT);  // :171
  q4(out, e, {{{u0, y0, 0}, {u0, y0, -d}, {u0, y1, -d}, {u0, y1, 0}}}, {tx, 0, tz}, side, WT);  // :172
  q4(out, e, {{{u1, y0, 0}, {u1, y0, -d}, {u1, y1, -d}, {u1, y1, 0}}}, {-tx, 0, -tz}, side, WT);  // :173
  q4(out, e, {{{u0, y1, 0}, {u1, y1, 0}, {u1, y1, -d}, {u0, y1, -d}}}, {0, -1, 0}, {0.3, 0.27, 0.24}, WT);  // :174
  q4(out, e, {{{u0, y0 + 0.02, 0}, {u1, y0 + 0.02, 0}, {u1, y0 + 0.02, -d}, {u0, y0 + 0.02, -d}}}, {0, 1, 0}, {0.45, 0.42, 0.38}, CT);  // :175
  for (double f : {0.3, 0.75}) slab(out, e, u, -d * f, y1 - 0.06, w - 0.6, 0.05, 0.12, WARM, EMIT);  // :176
  q4(out, e, {{{u0, y0, -d + 0.01}, {u1, y0, -d + 0.01}, {u1, y0 + 1.0, -d + 0.01}, {u0, y0 + 1.0, -d + 0.01}}}, {e.nx, 0, e.nz}, side, WT);  // :179
  const double np = jsMax(1, jsMin(4, jsRound(w / 1.6)));  // :180
  for (int k = 0; k < (int)np; k++) {  // :181
    const V3 p = on(e, u0 + (w * (k + 0.5)) / np, 0, -d * 0.5);  // :182
    tube(out, {p[0], y1, p[2]}, {p[0], y1 - 0.55, p[2]}, 0.012, 3, {0.1, 0.1, 0.1}, MT);  // :183
    prism(out, p[0], p[2], y1 - 0.72, y1 - 0.55, 0.16, 6, WARM, EMIT, 0.05);  // :184
  }
  const Rgb seat = sp.seat ? *sp.seat : Rgb{0.75, 0.12, 0.12};  // :186
  auto nUnits = [&](double step) -> double { return jsMax(1, jsMin(6, std::floor((w - 0.6) / step))); };  // :187
  const std::string& kind = sp.kind;
  if (kind == "crab") {  // :189
    slab(out, e, u, -0.45, y0, w - 0.5, 0.95, 0.7, STEELC, CT);  // :191
    slab(out, e, u, -0.45, y0 + 0.95, w - 0.6, 0.06, 0.62, ICE, MT);  // :192
    const double n = nUnits(0.55);  // :193
    for (int k = 0; k < (int)n; k++) {  // :194
      const V3 p = on(e, u - (w - 0.9) / 2 + ((k + 0.5) * (w - 0.9)) / n, y0 + 1.06, -0.45 + (k % 2 ? 0.12 : -0.12));  // :195
      lozenge(out, p, {tx, 0, tz}, {e.nx, 0, e.nz}, {0, 1, 0}, 0.2, 0.15, 0.1, k % 3 ? CRAB : Rgb{0.72, 0.2, 0.1}, MT, 8);  // :196
    }
    for (double f : {-0.28, 0.28}) {  // :198
      if (w < 2.4 && f > 0) continue;
      const V3 p = on(e, u + f * w, 0, -d + 0.55);  // :200
      prism(out, p[0], p[2], y0, y0 + 0.75, 0.32, 10, {0.18, 0.18, 0.19}, MT);  // :201
      prism(out, p[0], p[2], y0 + 0.75, y0 + 1.35, 0.4, 12, STEELC, MT);  // :202
      for (int k = 0; k < 2; k++) lozenge(out, {p[0], y0 + 1.55 + k * 0.3, p[2]}, {tx, 0, tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.16 - k * 0.04, 0.11, 0.1, {0.9, 0.92, 0.94}, 0, 8);  // :203
    }
    slab(out, e, u, -d + 0.04, y1 - 1.0, jsMin(w - 0.8, 3.2), 0.7, 0.04, {0.1, 0.1, 0.12}, MT);  // :205
    for (int k = 0; k < 4; k++) slab(out, e, u - jsMin(w - 0.8, 3.2) / 2 + 0.4 + k * (jsMin(w - 0.8, 3.2) - 0.8) / 3, -d + 0.07, y1 - 0.85, 0.5, 0.35, 0.02, goods(seed + k, 4), EMIT);  // :206
  } else if (kind == "bar") {  // :209
    slab(out, e, u, -d * 0.45, y0, w - 0.8, 1.05, 0.55, {0.32, 0.2, 0.12}, WT);  // :211
    slab(out, e, u, -d * 0.45, y0 + 1.05, w - 0.7, 0.05, 0.65, {0.6, 0.6, 0.62}, MT);  // :212
    const double n = nUnits(0.7);  // :213
    for (int k = 0; k < (int)n; k++) {  // :214
      const V3 p = on(e, u - (w - 1.2) / 2 + ((k + 0.5) * (w - 1.2)) / n, 0, -d * 0.45 + 0.65);  // :215
      prism(out, p[0], p[2], y0, y0 + 0.7, 0.04, 4, {0.2, 0.2, 0.2}, MT);  // :216
      prism(out, p[0], p[2], y0 + 0.7, y0 + 0.78, 0.2, 8, seat, WT);  // :217
    }
    for (int r : {0, 1}) {  // :219
      slab(out, e, u, -d + 0.2, y0 + 1.4 + r * 0.55, w - 0.8, 0.04, 0.3, {0.4, 0.28, 0.18}, WT);  // :220
      for (int k = 0; k < nUnits(0.35) * 2 && k < 10; k++) slab(out, e, u - (w - 1.2) / 2 + k * 0.32, -d + 0.2, y0 + 1.44 + r * 0.55, 0.08, 0.28, 0.08, goods(seed + k + r), MT);  // :221
    }
  } else if (kind == "tables" || kind == "dining") {  // :225
    slab(out, e, u, -d + 0.35, y0, w - 0.6, 1.0, 0.5, {0.34, 0.24, 0.16}, WT);  // :227
    for (double f : {-0.25, 0.25}) {  // :228
      slab(out, e, u + f * w, -d + 0.03, y0 + 1.45, 0.7, 0.55, 0.04, {0.82, 0.7, 0.4}, WT);  // :229
      slab(out, e, u + f * w, -d + 0.06, y0 + 1.52, 0.56, 0.41, 0.02, goods(seed + (f > 0 ? 1 : 2)), MT);  // :230
    }
    const double n = jsMin(3, nUnits(1.6));  // :232
    const Rgb cloth = sp.cloth ? *sp.cloth : WHITE;  // :233
    for (int k = 0; k < (int)n; k++) {  // :234
      const double tu = u - (w - 0.6) / 2 + ((k + 0.5) * (w - 0.6)) / n;  // :235
      slab(out, e, tu, -d * 0.45, y0 + 0.72, 0.8, 0.05, 0.8, cloth, WT);  // :236
      slab(out, e, tu, -d * 0.45, y0, 0.08, 0.72, 0.08, {0.2, 0.2, 0.2}, MT);  // :237
      for (double s2 : {-1.0, 1.0}) slab(out, e, tu + s2 * 0.55, -d * 0.45, y0, 0.36, 0.45, 0.36, seat, WT);  // :238
    }
  } else if (kind == "goods") {  // :241
    for (int r = 0; r < 3; r++) {  // :243
      const double n = jsMax(2, jsMin(8, jsRound((w - 0.6) / 0.45)));  // :244
      for (int k = 0; k < (int)n; k++) slab(out, e, u - (w - 0.6) / 2 + ((k + 0.5) * (w - 0.6)) / n, -d + 0.15, y0 + 0.3 + r * 0.7, (w - 0.6) / n - 0.08, 0.5, 0.2, goods(seed + k + r * 3), MT);  // :245
    }
    for (double s2 : {-1.0, 1.0}) for (int r = 0; r < 3; r++) slab(out, e, u + s2 * (w / 2 - 0.15), -d * 0.5, y0 + 0.3 + r * 0.7, 0.2, 0.5, d * 0.7, goods(seed + r + (s2 > 0 ? 4 : 1)), MT);  // :247
    if (w > 2.2) {  // :248
      slab(out, e, u, -d * 0.45, y0, jsMin(1.6, w - 1.4), 0.8, 0.7, {0.3, 0.22, 0.16}, WT);  // :249
      for (int k = 0; k < 3; k++) slab(out, e, u - 0.45 + k * 0.45, -d * 0.45, y0 + 0.8, 0.35, 0.12, 0.5, goods(seed + k + 5), MT);  // :250
    }
  } else if (kind == "gallery") {  // :254
    const double n = jsMax(1, jsMin(4, std::floor((w - 0.6) / 1.3)));  // :257
    for (int k = 0; k < (int)n; k++) {  // :258
      const double pu = u - (w - 0.6) / 2 + ((k + 0.5) * (w - 0.6)) / n, ph = 0.9 + 0.3 * std::fmod(seed + k, 2.0);  // :259
      slab(out, e, pu, -d + 0.05, y0 + 1.1, 0.95, ph, 0.05, {0.62, 0.5, 0.26}, WT);  // :260
      slab(out, e, pu, -d + 0.08, y0 + 1.16, 0.83, ph - 0.12, 0.02, goods(seed + k * 3), MT);  // :261
      slab(out, e, pu, -d + 0.35, y0 + 1.25 + ph, 0.4, 0.05, 0.05, WARM, EMIT);  // :262
    }
    for (double s2 : {-1.0, 1.0}) slab(out, e, u + s2 * (w / 2 - 0.05), -d * 0.5, y0 + 1.1, 0.04, 0.8, d * 0.45, goods(seed + (s2 > 0 ? 2 : 5)), MT);  // :264
    slab(out, e, u, -d * 0.5, y0, 0.5, 0.95, 0.5, {0.95, 0.95, 0.93}, CT);  // :265
    prism(out, on(e, u, 0, -d * 0.5)[0], on(e, u, 0, -d * 0.5)[2], y0 + 0.95, y0 + 1.55, 0.14, 6, {0.45, 0.32, 0.15}, MT, 0.06);  // :266
  } else if (kind == "candy") {  // :269
    for (int r = 0; r < 4; r++) {  // :271
      const double n = jsMax(2, jsMin(9, jsRound((w - 0.6) / 0.4)));  // :272
      for (int k = 0; k < (int)n; k++) slab(out, e, u - (w - 0.6) / 2 + ((k + 0.5) * (w - 0.6)) / n, -d + 0.15, y0 + 0.25 + r * 0.55, (w - 0.6) / n - 0.06, 0.4, 0.25, goods(seed + k + r * 2, 6), MT);  // :273
    }
    for (int k = 0; k < 3; k++) {  // :275
      const V3 p = on(e, u - w * 0.3 + k * w * 0.3, 0, -d * 0.45);  // :276
      tube(out, {p[0], y0, p[2]}, {p[0], y0 + 1.5, p[2]}, 0.03, 4, WHITE, MT);  // :277
      lozenge(out, {p[0], y0 + 1.75, p[2]}, {tx, 0, tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.3, 0.3, 0.06, goods(seed + k * 2, 6), MT, 10);  // :278
    }
  }
}

// wharf-shops.ts:288 a cafe table on the pavement
inline void patioTable(MeshBuilder& out, const Edge& e, double u, double o, double y, const Rgb& cloth, const Rgb& chair, const Rgb* umb, const Rgb* check = nullptr) {
  { const V3 p = on(e, u, 0, o), q = on(e, u + 1, 0, o); if (fine::cafe(out, p[0], y, p[2], std::atan2(-(q[2] - p[2]), q[0] - p[0]), 0.75, cloth, chair, umb)) return; }   // (port) furniture_marks.hpp
  slab(out, e, u, o, y + 0.72, 0.9, 0.05, 0.9, cloth, WT);  // :289
  if (check) for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) if ((i + j) % 2 == 0) slab(out, e, u - 0.3 + i * 0.3, o - 0.3 + j * 0.3, y + 0.765, 0.3, 0.012, 0.3, *check, WT);  // :290
  slab(out, e, u, o, y, 0.08, 0.72, 0.08, {0.2, 0.2, 0.2}, MT);  // :291
  for (double s2 : {-1.0, 1.0}) {  // :292
    slab(out, e, u + s2 * 0.75, o, y + 0.42, 0.42, 0.05, 0.42, chair, MT);  // :293
    slab(out, e, u + s2 * 0.95, o, y, 0.05, 0.95, 0.42, chair, MT);  // :294
    for (double f : {-0.17, 0.17}) slab(out, e, u + s2 * 0.6, o + f, y, 0.04, 0.42, 0.04, chair, MT);  // :295
  }
  if (umb) {  // :297
    const V3 p = on(e, u, 0, o);
    tube(out, {p[0], y + 0.72, p[2]}, {p[0], y + 2.45, p[2]}, 0.03, 4, {0.85, 0.85, 0.85}, MT);  // :299
    prism(out, p[0], p[2], y + 2.05, y + 2.55, 1.25, 8, *umb, WT, 0.06);  // :300
  }
}

// wharf-shops.ts:305 a hanging flower basket on a bracket off the wall
inline void flowerBasket(MeshBuilder& out, const Edge& e, double u, double y) {
  tube(out, on(e, u, y + 0.5, 0.02), on(e, u, y + 0.5, 0.55), 0.02, 4, {0.12, 0.12, 0.12}, MT);  // :306
  const V3 p = on(e, u, y, 0.55);  // :307
  prism(out, p[0], p[2], y - 0.15, y + 0.2, 0.28, 8, {0.3, 0.55, 0.25}, FT, 0.34);  // :308
  prism(out, p[0], p[2], y + 0.2, y + 0.32, 0.3, 8, {0.92, 0.35, 0.55}, FT, 0.18);  // :309
}

// wharf-shops.ts:329 THE JEFFERSON STREET ATTRACTIONS BLOCK
inline void jeffersonAttractions(MeshBuilder& out, const Fit& fit) {
  const Rgb BUFF{0.84, 0.72, 0.5}, CREAM{0.93, 0.88, 0.76}, SILL{0.8, 0.74, 0.62};  // :330
  const Rgb PINK{0.95, 0.18, 0.58}, PINKD{0.62, 0.06, 0.36}, RED{0.72, 0.08, 0.1}, YEL{0.98, 0.82, 0.25};  // :331
  const Rgb CHOC{0.3, 0.17, 0.1}, GOLD{0.9, 0.72, 0.32}, IRON{0.16, 0.16, 0.17}, BLACK{0.06, 0.06, 0.07};  // :332
  (void)GOLD;
  const double H = fit.height > 9 && fit.height < 16 ? fit.height : 12, G = 4.4;  // :333
  const Ring ring = towerRing(fit);  // :334
  const Edge e = frontEdge(ring);  // :335
  const double L = e.L;  // :336
  auto dFront = [&](const P2& p) -> double { return (p.x - e.a.x) * e.nx + (p.z - e.a.z) * e.nz; };  // :340
  std::vector<int> ground;  // :341
  for (int i = 0; i < (int)ring.size(); i++) if (!(dFront(ring[i]) > -3 && dFront(ring[(i + 1) % ring.size()]) > -3)) ground.push_back(i);
  { TowerFace f; f.kind = FaceKind::punched; f.wall = SILL; f.glass = DARKGL; f.pitch = 4.6; f.floor = G; f.solid = 0.3; f.material = "ashlar"; faceBand(out, ring, 0, G, f, &ground); }  // :342
  { TowerFace f; f.kind = FaceKind::punched; f.wall = BUFF; f.glass = Rgb{0.24, 0.28, 0.33}; f.pitch = 4.2; f.floor = (H - G) / 2; f.solid = 0.45; f.arched = true; f.material = "brick"; faceBand(out, ring, G, H, f); }  // :343
  { TowerFace f; f.kind = FaceKind::blank; f.wall = CREAM; f.material = "ashlar"; faceBand(out, offsetRing(ring, 0.3), G - 0.1, G + 0.25, f); }  // :344
  { TowerFace f; f.kind = FaceKind::blank; f.wall = CREAM; f.material = "ashlar"; faceBand(out, offsetRing(ring, 0.45), H - 0.6, H, f); }  // :345
  { TowerFace f; f.kind = FaceKind::blank; f.wall = CREAM; f.material = "ashlar"; faceBand(out, ring, H, H + 1.0, f); }  // :346
  capPolygon(out, ring, H + 0.05, {0.42, 0.42, 0.44}, CT);  // :347
  const double ui = jsMax(27, jsMin(L * 0.5, L - 30)), AW = 4.0;  // :349
  const double piers[2] = {ui - AW - 1.2, ui + AW + 1.2};  // :350
  const double d0 = 0.5, d1 = jsMin(11.5, piers[0] - 10);  // :351
  const double c0 = d1 + 0.8, c1 = piers[0] - 1.2;  // :352
  const double g0 = piers[1] + 1.2, g1 = jsMin(L - 0.5, g0 + 12);  // :353
  const double w0 = g1 + 0.8, w1 = L - 0.5;  // :354
  std::vector<std::array<double, 2>> westShops;  // :355
  if (w1 - w0 > 5) westShops = {{w0, (w0 + w1) / 2 - 0.2}, {(w0 + w1) / 2 + 0.2, w1}};
  auto bay = [&](double a, double b) -> std::array<double, 4> { return {(a + b) / 2, b - a - 0.6, G - 1.2, 0}; };  // :356
  std::vector<std::array<double, 4>> holes = {bay(d0, d1), bay(c0, c1), {ui, AW * 2 - 0.6, G - 0.3, 0}, bay(g0, g1)};  // :357
  for (const auto& ab : westShops) holes.push_back(bay(ab[0], ab[1]));
  openWall(out, e, 0, G, holes, SILL, AT);  // :358
  for (double u = 2; u < L - 2; u += 4.2) {  // :360
    if (std::fabs(u - ui) < AW + 3.6) continue;
    slab(out, e, u, 0.35, H - 3.6, 2.4, 0.08, 0.7, IRON, MT);  // :362
    for (int k = 0; k <= 6; k++) slab(out, e, u - 1.2 + k * 0.4, 0.68, H - 3.52, 0.04, 0.9, 0.04, IRON, MT);  // :363
    slab(out, e, u, 0.68, H - 2.66, 2.4, 0.06, 0.06, IRON, MT);  // :364
  }
  {  // :368 BURGERS
    const double u = (d0 + d1) / 2, w = d1 - d0;
    { OpenSpec s; s.kind = "dining"; s.seed = 4; s.depth = 3.4; s.back = Rgb{0.95, 0.88, 0.7}; s.seat = Rgb{0.75, 0.1, 0.12}; s.cloth = Rgb{0.95, 0.95, 0.92}; openFront(out, e, u, w - 0.6, 0, G - 1.2, s); }  // :370
    const double MO = 2.2;  // :371
    slab(out, e, u, MO / 2, G - 1.1, w - 0.4, 1.7, MO, RED, MT);  // :372
    slab(out, e, u, MO + 0.02, G - 0.95, w - 1.0, 1.4, 0.04, {0.97, 0.95, 0.88}, MT);  // :373
  { SignSpec ss; ss.type = "flat"; ss.text = "BURGERS"; ss.h = 0.42; ss.w = w - 1.5; ss.face = "condensed"; ss.weight = "bold"; ss.colour = RED; ss.lit = "back"; ss.tracking = 0.1; signAt(out, e, u, G - 0.05, MO + 0.07, ss); }  // sign :374
  { SignSpec ss; ss.type = "flat"; ss.text = "Breakfast \xC2\xB7"" BEST PIES"; ss.h = 0.26; ss.w = w - 1.5; ss.face = "condensed"; ss.weight = "bold"; ss.colour = Rgb{0.12, 0.12, 0.14}; ss.lit = "back"; signAt(out, e, u, G - 0.5, MO + 0.07, ss); }  // sign :375
    for (double y : {G - 1.08, G + 0.58}) bulbLine(out, on(e, d0 + 0.3, y, MO + 0.05), on(e, d1 - 0.3, y, MO + 0.05), 0.25, 0.05);  // :376
    blade(out, e, d0 + 1.6, G + 1.0, 4.4, RED, "PIES", WHITE, true, 1.1);  // :377
    blade(out, e, d1 - 1.2, G + 1.6, 5.4, {0.2, 0.15, 0.55}, "GAME SHOW", YEL, true, 1.0);  // :378
    const Rgb tc{0.95, 0.95, 0.92}, tch{0.12, 0.12, 0.13};
    for (double k : {0.25, 0.75}) patioTable(out, e, d0 + w * k, 3.0, 0, tc, tch, &RED, &RED);  // :379
    aFrame(out, e, u, 3.9, 0, BLACK, "PIE OF THE DAY", WHITE);  // :380
  }
  {  // :384 CHOCOLATE STORE
    const double u = (c0 + c1) / 2, w = c1 - c0;
    { OpenSpec s; s.kind = "goods"; s.seed = 6; s.depth = 3.0; s.back = Rgb{0.55, 0.38, 0.25}; openFront(out, e, u, w - 0.6, 0, G - 1.2, s); }  // :386
    slab(out, e, u, 0.2, G - 1.2, w - 0.3, 0.9, 0.3, CHOC, WT);  // :387
    const double R = w / 2 - 0.2, S = 10, y0 = G - 0.3;  // :388
    for (int k = 0; k < S; k++) {  // :389
      const double a0 = (k / S) * M_PI, a1 = ((k + 1) / S) * M_PI;  // :390
      auto P = [&](double a, double r) -> V3 { return on(e, u + jsCos(a) * r, y0 + jsSin(a) * r * 0.42, 0.36); };  // :391
      out.quad({{P(a0, R - 0.9), P(a0, R), P(a1, R), P(a1, R - 0.9)}}, {e.nx, 0, e.nz}, UVQ, CHOC, WT);  // :392
      bulbLine(out, P(a0, R + 0.03), P(a1, R + 0.03), 0.3, 0.05);  // :393
    }
  { SignSpec ss; ss.type = "flat"; ss.text = "SAN FRANCISCO"; ss.h = 0.34; ss.w = R * 1.3; ss.face = "roman"; ss.weight = "bold"; ss.colour = GOLD; ss.lit = "front"; signAt(out, e, u, y0 + R * 0.42 - 0.45, 0.4, ss); }  // sign :395
  { SignSpec ss; ss.type = "flat"; ss.text = "CHOCOLATE STORE"; ss.h = 0.42; ss.w = w - 1.0; ss.face = "roman"; ss.weight = "bold"; ss.colour = GOLD; ss.lit = "front"; ss.tracking = 0.08; signAt(out, e, u, G - 0.75, 0.37, ss); }  // sign :396
    bulbLine(out, on(e, c0 + 0.2, G - 1.22, 0.37), on(e, c1 - 0.2, G - 1.22, 0.37), 0.3, 0.05);  // :397
    placard(out, e, c0 + 0.6, 0.6, 0.08, 0.9, 1.3, CHOC, "FREE", GOLD, "SAMPLES");  // :398
  }
  for (double pu : piers) {  // :402 IT'SUGAR piers
    slab(out, e, pu, 0.3, 0, 2.0, H - 0.4, 0.6, CREAM, AT);  // :403
    slab(out, e, pu, 0.66, H - 2.4, 1.3, 1.0, 0.12, IRON, MT);  // :405
    for (int r = 0; r < 3; r++) bulbLine(out, on(e, pu - 0.45, H - 2.15 + r * 0.28, 0.76), on(e, pu + 0.45, H - 2.15 + r * 0.28, 0.76), 0.3, 0.06, YEL);  // :406
    slab(out, e, pu, 0.62, 0.8, 1.3, 2.4, 0.06, PINK, MT);  // :408
    ellipse(out, on(e, pu, 2.3, 0.66), {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.45, 0.45, 12, pu < ui ? Rgb{0.2, 0.75, 0.9} : YEL, MT);  // :409
  { SignSpec ss; ss.type = "flat"; ss.text = "CANDY"; ss.h = 0.24; ss.w = 1.1; ss.face = "block"; ss.colour = WHITE; ss.lit = "none"; signAt(out, e, pu, 1.25, 0.67, ss); }  // sign :410
    const V3 p = on(e, pu, G + 2.6, 1.6);  // :412
    const double hd = e.heading + M_PI / 2;
    boxAlong(out, p[0], p[1], p[2], 1.2, 0.9, 0.18, hd, PINK, MT);  // :413
    for (double k : {0.4, 2.8}) tube(out, on(e, pu, G + 2.6 + (k > 1 ? 0.6 : -0.6), 0.6), on(e, pu, G + 2.6 + (k > 1 ? 0.6 : -0.6), 0.4 + k), 0.04, 4, IRON, MT);  // :414
    for (const double sd : {1.0, -1.0}) {  // :419
      const double h2 = hd + (sd > 0 ? 0 : M_PI), x = p[0] + jsSin(h2) * 0.19, z = p[2] + jsCos(h2) * 0.19;  // :420
      { SignSpec ss; ss.type = "flat"; ss.text = "WORLD'S LARGEST"; ss.h = 0.18; ss.w = 2.1; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "back"; sign(out, ss, signPoint(x, p[1] + 0.5, z, h2)); }  // :421
      { SignSpec ss; ss.type = "flat"; ss.text = "CANDY"; ss.h = 0.42; ss.w = 2.1; ss.face = "block"; ss.colour = YEL; ss.lit = "back"; sign(out, ss, signPoint(x, p[1] + 0.02, z, h2)); }  // :422
      { SignSpec ss; ss.type = "flat"; ss.text = "DEPARTMENT STORE"; ss.h = 0.16; ss.w = 2.1; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "back"; sign(out, ss, signPoint(x, p[1] - 0.5, z, h2)); }  // :423
    }
    bulbLine(out, on(e, pu, G + 1.72, 0.45), on(e, pu, G + 1.72, 2.75), 0.25, 0.05);  // :421
    bulbLine(out, on(e, pu, G + 3.48, 0.45), on(e, pu, G + 3.48, 2.75), 0.25, 0.05);  // :422
  }
  { OpenSpec s; s.kind = "candy"; s.seed = 1; s.depth = 4.0; s.back = Rgb{0.98, 0.72, 0.85}; openFront(out, e, ui, AW * 2 - 0.6, 0, G - 0.3, s); }  // :425
  const double AR = AW, AY = 5.2;  // :426
  slab(out, e, ui, 0.08, G, AW * 2, AY - G, 0.1, DARKGL, GT);  // :427
  const int SEG = 14;  // :428
  for (int k = 0; k < SEG; k++) {  // :429
    const double a0 = ((double)k / SEG) * M_PI, a1 = ((double)(k + 1) / SEG) * M_PI;  // :430
    auto P = [&](double a, double r, double o) -> V3 { return on(e, ui + jsCos(a) * r, AY + jsSin(a) * r, o); };  // :431
    out.quad({{P(a0, 0, 0.14), P(a0, AR, 0.14), P(a1, AR, 0.14), P(a1, 0, 0.14)}}, {e.nx, 0, e.nz}, UVQ, {0.2, 0.27, 0.36}, GT);  // :432
    out.quad({{P(a0, AR, 0.15), P(a0, AR + 0.7, 0.15), P(a1, AR + 0.7, 0.15), P(a1, AR, 0.15)}}, {e.nx, 0, e.nz}, UVQ, CREAM, AT);  // :433
    if (k % 2 == 0) tube(out, P(a0, 0.1, 0.17), P(a0, AR, 0.17), 0.04, 4, IRON, MT);  // :434
  }
  const double MY = 4.5, MD = 1.9, MW = AW + 2.6, MH = 1.8;  // :437
  const int MS = 12;  // :438
  for (int k = 0; k < MS; k++) {  // :439
    const double t0 = (double)k / MS, t1 = (double)(k + 1) / MS;  // :440
    auto bow = [&](double t) -> double { return 0.35 + MD * jsSin(t * M_PI); };  // :441
    auto lift = [&](double t) -> double { return 1.1 * jsSin(t * M_PI); };  // :442
    auto uu = [&](double t) -> double { return ui - MW + 2 * MW * t; };  // :443
    auto Q = [&](double t, double dy) -> V3 { return on(e, uu(t), MY + lift(t) + dy, bow(t)); };  // :444
    out.quad({{Q(t0, 0), Q(t1, 0), Q(t1, MH), Q(t0, MH)}}, {e.nx, 0, e.nz}, UVQ, PINK, MT);  // :445
    out.quad({{Q(t0, MH), Q(t1, MH), on(e, uu(t1), MY + lift(t1) + MH, 0.2), on(e, uu(t0), MY + lift(t0) + MH, 0.2)}}, {0, 1, 0}, UVQ, PINKD, MT);  // :446
    out.quad({{Q(t0, 0), on(e, uu(t0), MY + lift(t0), 0.2), on(e, uu(t1), MY + lift(t1), 0.2), Q(t1, 0)}}, {0, -1, 0}, UVQ, PINKD, MT);  // :447
    bulbLine(out, Q(t0, 0.08), Q(t1, 0.08), 0.35, 0.06);  // :448
    bulbLine(out, Q(t0, MH - 0.08), Q(t1, MH - 0.08), 0.35, 0.06);  // :449
  }
  { SignSpec ss; ss.type = "flat"; ss.w = 2 * MW - 1.0; ss.text = "IT'SUGAR"; ss.h = 1.15; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.halo = PINKD; ss.lit = "self"; ss.tracking = 0.06; signAt(out, e, ui, MY + 1.1 + MH / 2, 0.35 + MD + 0.05, ss); }  // sign :451
  for (double sd : {-1.0, 1.0}) {  // :453
    const V3 p = on(e, ui + sd * (AW - 0.4), 0, 0.9);  // :454
    tube(out, {p[0], 0, p[2]}, {p[0], 2.6, p[2]}, 0.06, 5, WHITE, MT);  // :455
    lozenge(out, {p[0], 3.1, p[2]}, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.6, 0.6, 0.15, sd > 0 ? Rgb{0.3, 0.8, 0.95} : YEL, MT, 14);  // :456
    for (int k = 0; k < 3; k++) ellipse(out, {p[0] + e.nx * 0.08, 3.1, p[2] + e.nz * 0.08}, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.45 - k * 0.15, 0.45 - k * 0.15, 10, k % 2 ? WHITE : PINK, MT);  // :457
  }
  flagPole(out, e, on(e, ui, H + 1.0, -1.2), 6.5);  // :461
  {  // :464 ESCAPE GAME
    const double u = (g0 + g1) / 2, w = g1 - g0;
    { OpenSpec s; s.kind = "bar"; s.seed = 2; s.depth = 3.4; s.back = Rgb{0.22, 0.12, 0.35}; s.seat = Rgb{0.98, 0.75, 0.1}; openFront(out, e, u, w - 0.6, 0, G - 1.2, s); }  // :466
    slab(out, e, u, 0.2, G - 1.2, w - 0.3, 1.0, 0.3, BLACK, MT);  // :467
  { SignSpec ss; ss.type = "flat"; ss.text = "THE ESCAPE GAME"; ss.h = 0.5; ss.w = w - 1.2; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "back"; ss.tracking = 0.1; signAt(out, e, u, G - 0.7, 0.37, ss); }  // sign :467
    const Rgb PURP{0.38, 0.12, 0.62}, BLUE{0.15, 0.45, 0.92};  // :469
    const Rgb pc[3] = {PURP, BLUE, PURP};
    for (int k = 0; k < 3; k++) {  // :470
      const double pu = g0 + w * (k + 0.5) / 3;
      panel(out, e, pu, 0.12, G + 0.8, w / 3 - 0.6, 2.6, pc[k], MT);  // :472
      bulbLine(out, on(e, pu - (w / 3 - 0.7) / 2, G + 3.35, 0.14), on(e, pu + (w / 3 - 0.7) / 2, G + 3.35, 0.14), 0.3, 0.05, YEL);  // :473
    }
  { SignSpec ss; ss.type = "flat"; ss.text = "GREAT BIG"; ss.h = 0.6; ss.w = w - 1.5; ss.face = "block"; ss.colour = YEL; ss.halo = Rgb{0.1, 0.05, 0.2}; ss.lit = "self"; signAt(out, e, u, G + 2.55, 0.16, ss); }  // sign :474
  { SignSpec ss; ss.type = "flat"; ss.text = "GAME SHOW"; ss.h = 0.75; ss.w = w - 1.2; ss.face = "block"; ss.colour = WHITE; ss.halo = Rgb{0.85, 0.1, 0.4}; ss.lit = "self"; signAt(out, e, u, G + 1.45, 0.16, ss); }  // sign :475
    placard(out, e, g0 + 0.7, 0.6, 0.08, 1.0, 1.6, BLACK, "ESCAPE", {0.98, 0.55, 0.1}, "BOOK NOW · 60 MIN");  // :478
  }
  struct WestShop { Rgb c, ink; const char* name; const char* sub; };  // :482 west-end souvenir fronts
  const WestShop WEST[2] = {{{0.1, 0.35, 0.75}, WHITE, "SF GIFTS", "HOODIES $12.99 \xC2\xB7"" MAGNETS"}, {{0.98, 0.5, 0.08}, BLACK, "ALCATRAZ", "T-SHIRTS \xC2\xB7"" HOODIES \xC2\xB7"" HATS"}};
  for (size_t k = 0; k < westShops.size(); k++) {  // :483
    const double a = westShops[k][0], b = westShops[k][1];
    const double u = (a + b) / 2, w = b - a;
    { OpenSpec s; s.kind = "goods"; s.seed = 11 + (double)k; s.depth = 3.0; s.back = Rgb{0.92, 0.9, 0.85}; openFront(out, e, u, w - 0.6, 0, G - 1.2, s); }  // :485
    slab(out, e, u, 0.2, G - 1.2, w - 0.3, 1.0, 0.3, WEST[k].c, MT);  // :486
  { SignSpec ss; ss.type = "flat"; ss.text = WEST[k].name; ss.h = 0.42; ss.w = w - 0.9; ss.face = "block"; ss.colour = WEST[k].ink; ss.lit = "front"; signAt(out, e, u, G - 0.6, 0.37, ss); }  // sign :485
  { SignSpec ss; ss.type = "flat"; ss.text = WEST[k].sub; ss.h = 0.14; ss.w = w - 1.0; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WEST[k].ink; ss.lit = "front"; signAt(out, e, u, G - 1.0, 0.37, ss); }  // sign :486
    hoodieRack(out, e, u - w * 0.22, 1.4, 0, 6 + (double)k, k ? "$15" : "$12.99");  // :489
    postcardSpinner(out, e, u + w * 0.25, 1.1, 0, 5 + (double)k);  // :490
  }
  const Rgb FLAGS[5] = {{0.85, 0.1, 0.15}, {0.98, 0.8, 0.15}, {0.15, 0.45, 0.85}, {0.95, 0.45, 0.65}, {0.2, 0.65, 0.35}};  // :493
  int f = 0;  // :494
  for (double u = g0 + 1; u < L - 1; u += 4.2, f++) {  // :495
    tube(out, on(e, u, G + 1.0, 0.05), on(e, u, G + 2.4, 1.6), 0.03, 4, IRON, MT);  // :496
    const Rgb c = FLAGS[f % 5];  // :497
    out.quad({{on(e, u, G + 2.35, 1.55), on(e, u, G + 1.55, 0.95), on(e, u, G + 0.75, 1.4), on(e, u, G + 1.55, 2.0)}}, {e.tx, 0, e.tz}, UVQ, c, WT);  // :498
    out.quad({{on(e, u, G + 1.55, 2.0), on(e, u, G + 0.75, 1.4), on(e, u, G + 1.55, 0.95), on(e, u, G + 2.35, 1.55)}}, {-e.tx, 0, -e.tz}, UVQ, c, WT);  // :499
  }
  int mi = -1;  // :503 the Mason return
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge q = edgeAt(ring, i);
    if (q.L > 8 && q.nx < -0.9 && (mi < 0 || q.mid.x < edgeAt(ring, mi).mid.x)) mi = i;  // :505
  }
  if (mi >= 0) {  // :507
    const Edge m = edgeAt(ring, mi);
    const double n = jsMax(1, std::floor(m.L / 4.6));  // :509
    for (int k = 0; k < (int)n; k++) {  // :510
      const double u = (k + 0.5) * (m.L / n);
      panel(out, m, u, 0.1, G + 0.5, m.L / n - 0.9, H - G - 1.3, k % 2 ? Rgb{0.06, 0.06, 0.07} : Rgb{0.95, 0.5, 0.08}, WT);  // :512
  { SignSpec ss; ss.type = "flat"; ss.text = k % 2 ? "THE ESCAPE GAME" : "ESCAPE"; ss.h = 0.5; ss.w = m.L / n - 1.4; ss.face = "block"; ss.colour = k % 2 ? Rgb{0.95, 0.5, 0.08} : BLACK; ss.lit = "front"; ss.vertical = k % 2 == 0; signAt(out, m, u, G + (H - G) / 2, 0.13, ss); }  // sign :513
      slab(out, m, u, 0.14, H - 0.85, m.L / n - 0.7, 0.07, 0.07, IRON, MT);  // :513
    }
  }
  (void)PINKD; (void)YEL;
}

inline Edge edgeToward(const Ring& ring, double dx, double dz, double min = 3);  // wharf-shops.ts:1639 (defined below)

// wharf-shops.ts:528 THE PIER 45 SHEDS
inline void pier45Shed(MeshBuilder& out, const Fit& fit, const std::string& name, bool musee) {
  (void)name;
  const Rgb WALL{0.7, 0.69, 0.64}, PIL{0.77, 0.76, 0.71}, ROOF{0.46, 0.46, 0.45}, STEEL{0.2, 0.22, 0.22};  // :530
  const Rgb DOOR{0.36, 0.46, 0.33}, DOORD{0.32, 0.33, 0.33};  // :531
  const double H = 9.5;  // :532
  const Ring ring = towerRing(fit);  // :533
  { TowerFace f; f.kind = FaceKind::blank; f.wall = WALL; f.material = "concrete"; faceBand(out, ring, 0, H + 0.9, f); }  // :534
  capPolygon(out, ring, H, ROOF, MT);  // :535
  const int fi = facingFront(ring, 12);  // :536
  const Edge ef = edgeAt(ring, fi);  // :537
  for (int i = 0; i < (int)ring.size(); i++) {  // :538
    const Edge e = edgeAt(ring, i);
    if (e.L < 4) continue;  // :540
    if (e.nx * ef.nx + e.nz * ef.nz > 0.97 && std::fabs((e.a.x - ef.a.x) * ef.nx + (e.a.z - ef.a.z) * ef.nz) < 3) continue;  // :541
    const double n = jsMax(1, jsRound(e.L / 7)), bw = e.L / n;  // :543
    for (int b = 0; b <= (int)n; b++) slab(out, e, b * bw, 0.15, 0, 0.7, H + 1.1, 0.3, PIL, CT);  // :544
    for (int b = 0; b < (int)n; b++) {  // :545
      const double u = (b + 0.5) * bw;  // :546
      if (e.L > 25) {  // :547
        for (double s : {-1.0, 1.0}) gridWindow(out, e, u + s * bw * 0.22, 6.6, bw * 0.3, 1.5, 3, 2, STEEL);  // :549
        if (b % 3 == 1) { slab(out, e, u, 0.05, 0, bw * 0.6, 4.6, 0.08, DOORD, MT); slab(out, e, u, 0.12, 4.6, bw * 0.66, 0.25, 0.2, PIL, CT); }  // :550
      }
    }
    slab(out, e, e.L / 2, 0.2, H + 0.75, e.L, 0.3, 0.4, PIL, CT);  // :553
  }
  const Edge e = frontEdge(ring, fi);  // :556
  const double L = e.L, m = L / 2;
  const double gw = jsMin(L * 0.36, 16);  // :557
  const std::array<std::array<double, 2>, 4> steps = {{{L / 2, H + 1.2}, {gw / 2 + 4.5, H + 2.4}, {gw / 2 + 1.2, H + 3.6}, {gw / 2 - 1.2, H + 4.6}}};  // :559
  for (int s = 1; s < 4; s++) {  // :560
    const double half = steps[s][0], top = steps[s][1], base = steps[s - 1][1] - 0.2;  // :561
    slab(out, e, m, 0.05, base, half * 2, top - base, 0.5, WALL, CT);  // :562
    for (double sd : {-1.0, 1.0}) {  // :563
      slab(out, e, m + sd * half, 0.3, 0, 1.0, top + 0.5, 0.55, PIL, CT);  // :564
      slab(out, e, m + sd * half, 0.34, top + 0.4, 1.25, 0.35, 0.65, PIL, CT);  // :565
    }
  }
  for (double sd : {-1.0, 1.0}) slab(out, e, m + sd * (L / 2 - 0.5), 0.3, 0, 1.0, H + 1.6, 0.55, PIL, CT);  // :568
  const double cwid = gw - 3.4;  // :570
  gridWindow(out, e, m, 5.4, cwid, 4.2, 8, 4, STEEL, 0.06);  // :571
  for (int s = 0; s < 6; s++) {  // :572
    const double t = s / 6.0;  // :573
    gridWindow(out, e, m, 9.6 + s * 0.42, cwid * (1 - t * 0.9), 0.42, jsMax(1, jsRound(8 * (1 - t))), 1, STEEL, 0.06);  // :574
  }
  slab(out, e, m, 0.08, 0, cwid * 0.8, 4.9, 0.1, DOOR, MT);  // :576
  for (int k = 1; k < 10; k++) slab(out, e, m, 0.14, k * 0.49, cwid * 0.8, 0.04, 0.03, {0.3, 0.38, 0.27}, MT);  // :577
  for (double sd : {-1.0, 1.0}) {  // :579
    const double span = L / 2 - gw / 2 - 1.5;  // :580
    const double nw = jsMax(1, jsRound(span / 4.2));  // :581
    for (int k = 0; k < (int)nw; k++) {  // :582
      const double u = m + sd * (gw / 2 + 0.8 + (span * (k + 0.5)) / nw);  // :583
      gridWindow(out, e, u, 5.4, (span / nw) * 0.72, 3.0, 5, 4, STEEL);  // :584
      gridWindow(out, e, u, 1.0, (span / nw) * 0.72, 3.0, 5, 4, STEEL);  // :585
    }
  }
  tube(out, on(e, m, H + 4.6, -0.8), on(e, m, H + 13, -0.8), 0.07, 6, {0.88, 0.88, 0.86}, MT, 0.04);  // :589
  if (musee) {  // :591
    slab(out, e, m, 0.2, 4.95, cwid * 0.95, 1.1, 0.06, {0.96, 0.92, 0.8}, MT);  // :593
  { SignSpec ss; ss.type = "flat"; ss.w = cwid * 0.9; ss.text = "MUS\xC3\x89""E M\xC3\x89""CANIQUE"; ss.h = 0.6; ss.face = "didone"; ss.weight = "bold"; ss.colour = Rgb{0.7, 0.12, 0.12}; ss.lit = "front"; ss.tracking = 0.08; signAt(out, e, m, 5.5, 0.26, ss); }  // sign :594
    for (double sd : {-1.0, 1.0}) {  // :595
      const V3 p = on(e, m + sd * (cwid * 0.4 + 0.6), 0.55, 1.3);  // :596
      boxAlong(out, p[0], p[1], p[2], 0.35, 0.55, 0.06, e.heading, {0.75, 0.1, 0.1}, MT);  // :597
  { SignSpec ss; ss.type = "flat"; ss.w = 0.6; ss.text = "FREE"; ss.h = 0.18; ss.face = "block"; ss.colour = Rgb{1, 0.85, 0.3}; ss.lit = "none"; signAt(out, e, m + sd * (cwid * 0.4 + 0.6), 0.65, 1.37, ss); }  // sign :598
    }
  }
  { SignSpec ss; ss.type = "flat"; ss.w = jsMin(L - 4, gw + 6); ss.text = name; ss.h = 0.75; ss.face = "engraved"; ss.colour = Rgb{0.42, 0.4, 0.36}; ss.lit = "front"; ss.tracking = 0.25; signAt(out, e, m, H + 2.6, 0.32, ss); }  // :601
}

// wharf-shops.ts:615 The RED AND WHITE FLEET at Pier 43 1/2
inline void redWhiteBooth(MeshBuilder& out, const Fit& fit) {
  const Rgb RED{0.8, 0.1, 0.12}, BLUE{0.15, 0.35, 0.75}, GLASSD{0.15, 0.18, 0.2};  // :616
  const Ring ring = towerRing(fit);  // :617
  const Edge e = edgeAt(ring, edgeFacing(ring, 180));  // :618
  const double L = e.L;
  { TowerFace f; f.kind = FaceKind::blank; f.wall = RED; f.material = "metal"; faceBand(out, ring, 0, 0.35, f); }  // :620
  { TowerFace f; f.kind = FaceKind::blank; f.wall = WHITE; f.material = "clapboard"; faceBand(out, ring, 0.35, 2.7, f); }  // :621
  { TowerFace f; f.kind = FaceKind::blank; f.wall = WHITE; f.material = "metal"; faceBand(out, offsetRing(ring, 0.25), 2.7, 3.6, f); }  // :622
  capPolygon(out, offsetRing(ring, 0.25), 3.6, {0.82, 0.82, 0.82}, MT);  // :623
  capPolygon(out, offsetRing(ring, 0.25), 2.7, WHITE, MT);  // :624
  for (double s : {-1.0, 1.0}) {  // :625
    slab(out, e, L / 2 + s * L * 0.24, 0.03, 1.0, L * 0.34, 1.4, 0.05, GLASSD, GT);  // :626
    slab(out, e, L / 2 + s * L * 0.24, 0.25, 0.95, L * 0.38, 0.06, 0.5, {0.75, 0.75, 0.75}, MT);  // :627
  }
  { SignSpec ss; ss.type = "flat"; ss.text = "FAMILY OWNED \xC2\xB7"" SINCE 1892"; ss.h = 0.24; ss.w = L * 0.7; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.lit = "front"; signAt(out, e, L / 2, 3.15, 0.3, ss); }  // sign :629
  const V3 lc = on(e, L - 0.1, 3.15, 0.45);  // :630
  lozenge(out, lc, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.55, 0.55, 0.08, RED, MT, 18);  // :631
  lozenge(out, {lc[0] + e.nx * 0.05, lc[1], lc[2] + e.nz * 0.05}, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.38, 0.38, 0.04, WHITE, MT, 18);  // :632
  const Edge side = edgeToward(ring, -e.tx, -e.tz, 1);  // :633
  slab(out, side, side.L / 2, 0.03, 0, 1.0, 2.2, 0.05, {0.2, 0.2, 0.22}, MT);  // :634
  for (double s : {-1.0, 1.0}) slab(out, side, side.L / 2 + s * 0.55, 0.06, 0, 0.1, 2.3, 0.08, RED, MT);  // :635
  const V3 d = on(e, -2.8, 0, 1.2);  // :637
  const double R = 2.5;  // :638
  prism(out, d[0], d[2], 0, 4.2, 0.45, 12, WHITE, MT);  // :639
  for (int k = 0; k < 3; k++) { const double a = (k / 3.0) * M_PI * 2 + 0.4; tube(out, {d[0] + jsSin(a) * 1.6, 0, d[2] + jsCos(a) * 1.6}, {d[0] + jsSin(a) * 1.0, 4.2, d[2] + jsCos(a) * 1.0}, 0.12, 6, WHITE, MT); }  // :640
  prism(out, d[0], d[2], 4.2, 4.6, R + 0.3, 24, RED, MT);  // :641
  prism(out, d[0], d[2], 4.6, 6.0, R, 24, WHITE, MT);  // :642
  prism(out, d[0], d[2], 6.0, 6.15, R + 0.1, 24, RED, MT);  // :643
  for (double hd : {e.heading, e.heading + M_PI}) {  // :644
    const double nx = jsSin(hd), nz = jsCos(hd);  // :645
  { SignSpec ss; ss.type = "flat"; ss.text = "RED & WHITE FLEET"; ss.h = 0.3; ss.w = 3.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.lit = "front"; sign(out, ss, signPoint(d[0] + nx * (R + 0.05), 5.3, d[2] + nz * (R + 0.05), hd)); }  // sign :646
    for (double s : {-1.0, 1.0}) {  // :647
      const V3 c{d[0] + nx * (R - 0.4) + jsCos(hd) * s * 2.0, 5.3, d[2] + nz * (R - 0.4) - jsSin(hd) * s * 2.0};  // :648
      for (int k = 0; k < 3; k++) box(out, c[0] + nx * 0.4, c[1] - 0.3 + k * 0.25, c[2] + nz * 0.4, 0.2, 0.05, 0.2, RED, MT);  // :649
    }
  }
  const double TOP = 17;  // :654
  auto ft = [&](double s, double y) -> V3 { const double k = (TOP - y) / (TOP - 6.1); return {d[0] + e.tx * s * 1.9 * k, y, d[2] + e.tz * s * 1.9 * k}; };  // :655
  for (double s : {-1.0, 1.0}) tube(out, ft(s, 6.1), ft(s, TOP), 0.13, 6, WHITE, MT, 0.08);  // :656
  for (double y : {8.4, 11.6, 14.4}) tube(out, ft(-1, y), ft(1, y), 0.06, 5, WHITE, MT);  // :657
  for (const auto& yy : std::array<std::array<double, 2>, 2>{{{8.4, 11.6}, {11.6, 14.4}}}) { tube(out, ft(-1, yy[0]), ft(1, yy[1]), 0.04, 4, WHITE, MT); tube(out, ft(1, yy[0]), ft(-1, yy[1]), 0.04, 4, WHITE, MT); }  // :658
  Edge mast = e; mast.a = {d[0], d[2]};  // :659
  struct Board { double y; double hh, w; };
  for (const Board& bd : {Board{13.0, 0.42, 2.6}, Board{10.0, 0.4, 4.6}}) {  // :660
    const double y = bd.y, hh = bd.hh, w = bd.w;
    slab(out, mast, 0, 0.2, y - hh * 1.3 - (w > 3 ? 0.35 : 0), w, hh * 2.6 + (w > 3 ? 0.7 : 0), 0.12, WHITE, MT);  // :661
    if (w > 3) {  // :662
    { SignSpec ss; ss.type = "flat"; ss.text = "BAY CRUISE &"; ss.h = hh; ss.w = w - 0.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.lit = "front"; signAt(out, mast, 0, y + 0.3, 0.3, ss); }
    { SignSpec ss; ss.type = "flat"; ss.text = "FERRY TERMINAL"; ss.h = hh; ss.w = w - 0.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.lit = "front"; signAt(out, mast, 0, y - 0.45, 0.3, ss); }
    } else { SignSpec ss; ss.type = "flat"; ss.text = bd.y > 12 ? "PIER 43\xC2\xBD" : "BAY CRUISE & FERRY TERMINAL"; ss.h = hh; ss.w = w - 0.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.lit = "front"; signAt(out, mast, 0, y, 0.3, ss); }
  }
  const double tilt = 0.12;  // :669
  auto F = [&](double x, double y, double o = 0.25) -> V3 {  // :670
    const double xr = x * jsCos(tilt) - y * jsSin(tilt), yr = x * jsSin(tilt) + y * jsCos(tilt);
    return {d[0] + e.tx * xr + e.nx * o, TOP + 0.8 + yr, d[2] + e.tz * xr + e.nz * o};
  };
  auto QD = [&](double x0, double y0, double x1, double y1, const Rgb& c, double o = 0.25) {  // :674
    out.quad({{F(x0, y0, o), F(x1, y0, o), F(x1, y1, o), F(x0, y1, o)}}, {e.nx, 0, e.nz}, UVQ, c, MT);  // :675
    out.quad({{F(x1, y0, o - 0.05), F(x0, y0, o - 0.05), F(x0, y1, o - 0.05), F(x1, y1, o - 0.05)}}, {-e.nx, 0, -e.nz}, UVQ, c, MT);  // :676
  };
  QD(-2.6, -0.9, 2.6, -0.3, BLUE);  // :678
  for (int k = 0; k < 6; k++) QD(-2.5 + k * 0.85, -0.45, -2.1 + k * 0.85, -0.3, WHITE, 0.28);  // :679
  QD(-2.2, -0.3, 2.3, 0.5, WHITE);  // :680
  QD(-2.0, 0.05, 2.1, 0.25, RED, 0.28);  // :681
  QD(-1.4, 0.5, 1.4, 1.1, WHITE);  // :682
  QD(-0.6, 1.1, 0.7, 1.6, WHITE);  // :683
  QD(-1.3, 0.75, 1.3, 0.85, RED, 0.28);  // :684
  tube(out, ft(0, TOP - 0.2), F(0, -0.9, 0.2), 0.07, 4, WHITE, MT);  // :685
}

// wharf-shops.ts:692 AUNT FANNY'S HOT PRETZELS kiosk
inline void pretzelKiosk(MeshBuilder& out, const Fit&) {
  const Rgb RED{0.8, 0.12, 0.12}, REDD{0.6, 0.08, 0.08}, CREAM{0.96, 0.92, 0.8}, GLASS{0.72, 0.86, 0.84};  // :693
  const Rgb BROWN{0.62, 0.36, 0.14}, SALT{0.97, 0.97, 0.95}, GOLDC{0.9, 0.72, 0.3};  // :694
  const double R = 1.35;  // :695
  prism(out, 0, 0, 0, 0.12, R + 0.1, 20, {0.4, 0.38, 0.36}, CT);  // :696
  prism(out, 0, 0, 0.12, 1.05, R, 20, RED, MT);  // :697
  for (double y : {0.3, 0.75}) prism(out, 0, 0, y, y + 0.06, R + 0.02, 20, GOLDC, MT);  // :698
  prism(out, 0, 0, 1.05, 1.13, R + 0.18, 20, CREAM, WT);  // :699
  prism(out, 0, 0, 1.13, 2.2, R - 0.05, 20, {0.55, 0.68, 0.7}, GT, R - 0.05, false);  // :701
  for (int k = 0; k < 10; k++) { const double a = (k / 10.0) * M_PI * 2; tube(out, {jsSin(a) * (R - 0.02), 1.13, jsCos(a) * (R - 0.02)}, {jsSin(a) * (R - 0.02), 2.2, jsCos(a) * (R - 0.02)}, 0.025, 4, RED, MT); }  // :702
  prism(out, 0, 0, 2.2, 2.55, R + 0.05, 20, RED, MT);  // :704
  for (const double hd : {0.0, M_PI}) {  // :705
    { SignSpec ss; ss.type = "flat"; ss.w = 1.9; ss.text = "AUNT FANNY'S"; ss.h = 0.17; ss.face = "slab"; ss.weight = "bold"; ss.colour = CREAM; ss.lit = "self"; sign(out, ss, signPoint(jsSin(hd) * (R + 0.08), 2.42, jsCos(hd) * (R + 0.08), hd)); }  // :706
    { SignSpec ss; ss.type = "flat"; ss.w = 1.6; ss.text = "HOT PRETZELS"; ss.h = 0.09; ss.face = "slab"; ss.weight = "bold"; ss.colour = Rgb{1, 0.85, 0.4}; ss.lit = "self"; sign(out, ss, signPoint(jsSin(hd) * (R + 0.08), 2.27, jsCos(hd) * (R + 0.08), hd)); }  // :707
  }
  for (const double hd : {M_PI / 2, -M_PI / 2}) { SignSpec ss; ss.type = "flat"; ss.w = 1.9; ss.text = "PRETZELS"; ss.h = 0.18; ss.face = "slab"; ss.weight = "bold"; ss.colour = CREAM; ss.lit = "self"; sign(out, ss, signPoint(jsSin(hd) * (R + 0.08), 2.38, jsCos(hd) * (R + 0.08), hd)); }  // :709
  const double CR = 2.05, Y0 = 2.6, Y1 = 3.25;  // :711
  const int N = 24;
  for (int k = 0; k < N; k++) {  // :712
    const double a0 = ((double)k / N) * M_PI * 2, a1 = ((double)(k + 1) / N) * M_PI * 2, am = (a0 + a1) / 2;  // :713
    auto rim = [&](double a, double r, double y) -> V3 { return {jsSin(a) * r, y, jsCos(a) * r}; };  // :714
    out.quad({{rim(a0, CR, Y0), rim(a1, CR, Y0), rim(a1, 0.35, Y1), rim(a0, 0.35, Y1)}}, {jsSin(am) * 0.4, 1, jsCos(am) * 0.4}, UVQ, GLASS, GT);  // :715
    const V3 lo{jsSin(am) * (CR + 0.01), Y0 - 0.28, jsCos(am) * (CR + 0.01)};  // :717
    const V3 q1{jsSin(a0 + (a1 - a0) * 0.2) * (CR + 0.01), Y0 - 0.17, jsCos(a0 + (a1 - a0) * 0.2) * (CR + 0.01)};  // :718
    const V3 q2{jsSin(a1 - (a1 - a0) * 0.2) * (CR + 0.01), Y0 - 0.17, jsCos(a1 - (a1 - a0) * 0.2) * (CR + 0.01)};  // :719
    out.quad({{rim(a0, CR + 0.01, Y0), q1, lo, lo}}, {jsSin(am), 0, jsCos(am)}, UVQ, k % 2 ? REDD : RED, GT);  // :720
    out.quad({{rim(a0, CR + 0.01, Y0), lo, q2, rim(a1, CR + 0.01, Y0)}}, {jsSin(am), 0, jsCos(am)}, UVQ, k % 2 ? REDD : RED, GT);  // :721
    box(out, jsSin(a0) * CR, Y0 + 0.02, jsCos(a0) * CR, 0.05, 0.05, 0.05, WARM, EMIT);  // :722
  }
  for (int k = 0; k < 6; k++) { const double a = (k / 6.0) * M_PI * 2; tube(out, {jsSin(a) * R * 0.9, 2.55, jsCos(a) * R * 0.9}, {jsSin(a) * CR, Y0, jsCos(a) * CR}, 0.03, 4, RED, MT); }  // :724
  prism(out, 0, 0, Y1 - 0.05, Y1 + 0.12, 0.4, 12, RED, MT);  // :725
  auto P = [&](double x, double y) -> V3 { return {x, Y1 + 0.95 + y, 0}; };  // :727
  std::vector<V3> pts;  // :728
  for (int k = 0; k <= 40; k++) {  // :729
    const double t = (k / 40.0) * M_PI * 2;  // :731
    const double x = 0.62 * jsSin(t) * (1 + 0.15 * jsCos(t));  // :732
    const double y = 0.36 * jsSin(2 * t) * 0.9 + 0.25 * jsCos(t) - 0.05;  // :733
    pts.push_back(P(x, y));  // :734
  }
  for (size_t k = 0; k + 1 < pts.size(); k++) tube(out, pts[k], pts[k + 1], 0.11, 6, BROWN, WT);  // :736
  tube(out, P(-0.25, -0.55), P(-0.08, 0.05), 0.1, 6, BROWN, WT);  // :737
  tube(out, P(0.25, -0.55), P(0.08, 0.05), 0.1, 6, BROWN, WT);  // :738
  for (int k = 0; k < 14; k++) { const V3 p = pts[(size_t)((k * 3) % (int)pts.size())]; box(out, p[0], p[1] + 0.1, p[2] + (k % 2 ? 0.09 : -0.09), 0.025, 0.025, 0.025, SALT, WT); }  // :739
  tube(out, {0, Y1 + 0.1, 0}, P(0, -0.55), 0.04, 5, GOLDC, MT);  // :740
}

// wharf-shops.ts:749 THE KLAMATH'S PROPELLERS
inline void klamathPropellers(MeshBuilder& out, const Fit&) {
  const Rgb STEELC2{0.3, 0.29, 0.28}, FRAME{0.2, 0.22, 0.23}, BROWN{0.34, 0.24, 0.16}, CONC{0.62, 0.6, 0.57};  // :750
  box(out, 0, 0.15, 0, 3.6, 0.15, 1.2, CONC, CT);  // :751
  const double HY = 2.0, R = 1.5;  // :752
  for (double px : {-1.85, 1.85}) {  // :753
    for (double pz : {-0.55, 0.55}) {  // :755
      tube(out, {px - 0.9, 0.3, pz}, {px, HY, pz * 0.3}, 0.07, 6, FRAME, MT);  // :756
      tube(out, {px + 0.9, 0.3, pz}, {px, HY, pz * 0.3}, 0.07, 6, FRAME, MT);  // :757
    }
    tube(out, {px, HY, -0.75}, {px, HY, 0.75}, 0.12, 10, FRAME, MT);  // :759
    tube(out, {px, HY, -0.32}, {px, HY, 0.32}, 0.3, 12, STEELC2, MT, 0.22);  // :761
    for (int k = 0; k < 4; k++) {  // :762
      const double a = (k / 4.0) * M_PI * 2 + (px > 0 ? 0.4 : 0.1);  // :763
      const int S = 8;  // :764
      for (int s = 0; s < S; s++) {  // :765
        const double r0 = 0.25 + ((R - 0.25) * s) / S, r1 = 0.25 + ((R - 0.25) * (s + 1)) / S;  // :766
        auto wd = [&](double r) -> double { return 0.3 * jsSin(jsMin(1, (r - 0.1) / (R - 0.1)) * M_PI * 0.92) + 0.08; };  // :768
        auto tw = [&](double r) -> double { return 0.9 - 0.45 * (r / R); };  // :769
        auto pt = [&](double r, double side) -> V3 {  // :770
          const double da = (side * wd(r)) / r;
          const double ang = a + da;
          return {px + jsCos(ang) * r, HY + jsSin(ang) * r, side * wd(r) * jsSin(tw(r))};
        };
        out.quad({{pt(r0, -1), pt(r1, -1), pt(r1, 1), pt(r0, 1)}}, {0, 0, 1}, UVQ, STEELC2, MT);  // :776
      }
    }
  }
  box(out, 0, 0.7, 1.0, 0.06, 0.4, 0.06, BROWN, WT);  // :781
  { SignSpec ss; ss.type = "flat"; ss.w = 0.75; ss.text = "KLAMATH"; ss.h = 0.1; ss.face = "slab"; ss.weight = "bold"; ss.colour = Rgb{0.95, 0.92, 0.85}; ss.lit = "none"; sign(out, ss, signPoint(0, 1.18, 1.0, 0)); }  // sign :782
  out.quad({{{-0.4, 0.95, 1.12}, {0.4, 0.95, 1.12}, {0.4, 1.25, 0.92}, {-0.4, 1.25, 0.92}}}, {0, 0.6, 0.8}, UVQ, BROWN, MT);  // :782
}

// wharf-shops.ts:792 IN-N-OUT BURGER at 333 Jefferson
inline void jeffersonInNOut(MeshBuilder& out, const Fit& fit) {
  const Rgb YELW{0.93, 0.82, 0.52}, RED{0.84, 0.1, 0.1}, YEL{0.99, 0.8, 0.1}, CREAMW{0.95, 0.94, 0.9};  // :793
  const double H = fit.height > 9 && fit.height < 18 ? fit.height : 12;  // :794
  {  // :795
    TowerSpec spec;
    spec.height = H;
    BaseSpec b; b.height = 4.3; b.face.kind = FaceKind::curtain; b.face.wall = Rgb{0.85, 0.84, 0.8}; b.face.glass = Rgb{0.22, 0.26, 0.3}; b.face.pitch = 3.2; b.face.floor = 4.3; b.face.material = "glass";
    spec.base = b;  // :798
    Tier t; t.to = 1; t.face.kind = FaceKind::punched; t.face.wall = YELW; t.face.glass = Rgb{0.3, 0.36, 0.42}; t.face.pitch = 3.0; t.face.floor = (H - 4.3) / 2.5; t.face.solid = 0.4; t.face.material = "stucco";
    TierCornice tc; tc.depth = 0.6; tc.height = 0.4; tc.colour = CREAMW; t.cornice = tc;  // :799
    spec.tiers = {t};
    CornicePlace cp; cp.at = 4.3; cp.depth = 0.5; cp.height = 0.35; cp.colour = CREAMW;  // :800
    spec.cornices = {cp};
    Crown cr; cr.kind = "flat"; spec.crown = cr;  // :801
    Fit f2 = fit; f2.height = H;
    tower(out, f2, spec);
  }
  const Ring ring = towerRing(fit);  // :803
  const int fi = facingFront(ring, 10);  // :804
  const Edge e = frontEdge(ring, fi);  // :805
  const double L = e.L;  // :806
  const double IW = jsMin(11, L * 0.3), im = IW / 2;  // :808
  slab(out, e, im, 0.35, 0, IW, 6.4, 0.4, RED, ST);  // :809
  slab(out, e, im, 0.57, 0.3, IW - 2, 2.6, 0.05, {0.2, 0.22, 0.25}, GT);  // :810
  const Edge side = edgeAt(ring, (int)((fi - 1 + (int)ring.size()) % (int)ring.size()));  // :811
  if (side.L > 3) slab(out, side, side.L - jsMin(side.L, 9) / 2, 0.12, 0, jsMin(side.L, 9), 6.4, 0.25, RED, ST);  // :812
  const int segs = 6;  // :814
  for (int k = 0; k < segs; k++) {  // :815
    const double t0 = (double)k / segs, t1 = (double)(k + 1) / segs;  // :816
    auto y = [&](double t) -> double { return 3.0 + 1.2 * t; };  // :817
    out.quad({{on(e, IW * t0, y(t0), 1.6), on(e, IW * t1, y(t1), 1.6), on(e, IW * t1, y(t1), 0.55), on(e, IW * t0, y(t0), 0.55)}}, {0, 1, 0}, UVQ, YEL, MT);  // :818
    out.quad({{on(e, IW * t0, y(t0) - 0.45, 1.6), on(e, IW * t1, y(t1) - 0.45, 1.6), on(e, IW * t1, y(t1), 1.6), on(e, IW * t0, y(t0), 1.6)}}, {e.nx, 0, e.nz}, UVQ, YEL, MT);  // :819
    out.quad({{on(e, IW * t0, y(t0) - 0.45, 0.55), on(e, IW * t1, y(t1) - 0.45, 0.55), on(e, IW * t1, y(t1) - 0.45, 1.6), on(e, IW * t0, y(t0) - 0.45, 1.6)}}, {0, -1, 0}, UVQ, {0.9, 0.7, 0.08}, MT);  // :820
  }
  { SignSpec ss; ss.type = "flat"; ss.w = IW - 1; ss.text = "IN-N-OUT"; ss.h = 0.7; ss.face = "block"; ss.colour = Rgb{1, 1, 1}; ss.halo = Rgb{0.1, 0.1, 0.1}; ss.lit = "self"; ss.tracking = 0.04; signAt(out, e, im, 5.75, 0.6, ss); }  // sign :822
  { SignSpec ss; ss.type = "flat"; ss.w = IW * 0.4; ss.text = "BURGER"; ss.h = 0.32; ss.face = "block"; ss.colour = Rgb{1, 1, 1}; ss.lit = "self"; signAt(out, e, im + 2.2, 5.05, 0.6, ss); }  // sign :823
  for (const auto& q : std::array<std::array<double, 4>, 3>{{{im + 3.0, 4.75, im - 3.6, 4.75}, {im - 3.6, 4.75, im - 3.1, 4.5}, {im - 3.6, 4.75, im - 3.1, 5.0}}}) {  // :825
    const V3 a = on(e, q[0], q[1], 0.64), b = on(e, q[2], q[3], 0.64);  // :826
    tube(out, a, b, 0.09, 4, YEL, EMIT);  // :827
  }
  static const char* const names[4] = {"The Cr\xC3\xAApe Cafe", "Lola", "Pepper Palace", "Sunglass Hut"};  // :829
  const int nNames = 4;  // :830
  const double n = jsMax(1, jsMin(nNames, std::floor((L - IW - 2) / 8)));  // :831
  const double sw = (L - IW - 1) / n;  // :832
  for (int k = 0; k < (int)n; k++) {  // :833
    const double u = IW + 0.5 + sw * (k + 0.5);  // :834
  { SignSpec ss; ss.type = "flat"; ss.w = sw - 1.4; ss.text = names[k]; ss.h = 0.36; ss.face = k == 2 ? "slab" : "roman"; ss.weight = "bold"; ss.colour = k == 1 ? Rgb{1, 1, 1} : Rgb{0.2, 0.2, 0.25}; ss.lit = "front"; signAt(out, e, u, 3.7, 0.27, ss); }  // sign :835
    slab(out, e, u, 0.15, 3.3, sw - 1.0, 0.8, 0.2, k == 1 ? Rgb{0.92, 0.35, 0.55} : CREAMW, WT);  // :835
  }
}

// wharf-shops.ts:846 SCOMA'S
inline void scomas(MeshBuilder& out, const Fit& fit) {
  const Rgb TRIM{0.36, 0.45, 0.56}, RED{0.75, 0.1, 0.1}, ROOF{0.5, 0.52, 0.54};  // :847
  const Ring ring = towerRing(fit);  // :848
  const double H = 4.6;  // :849
  { TowerFace f; f.kind = FaceKind::blank; f.wall = WHITE; f.material = "clapboard"; faceBand(out, ring, 0, 0.9, f); }  // :850
  { TowerFace f; f.kind = FaceKind::bands; f.wall = WHITE; f.glass = DARKGL; f.floor = 1.8; f.solid = 0.12; f.material = "clapboard"; faceBand(out, ring, 0.9, 2.7, f); }  // :851
  { TowerFace f; f.kind = FaceKind::blank; f.wall = TRIM; f.material = "clapboard"; faceBand(out, ring, 2.7, 3.1, f); }  // :852
  { TowerFace f; f.kind = FaceKind::blank; f.wall = WHITE; f.material = "clapboard"; faceBand(out, ring, 3.1, H, f); }  // :853
  { TowerFace f; f.kind = FaceKind::blank; f.wall = ROOF; f.material = "metal"; faceBand(out, ring, H, H + 0.35, f); }  // :854
  capPolygon(out, ring, H + 0.35, ROOF, MT);  // :855
  const Edge e = edgeAt(ring, facingFront(ring, 4));  // :857
  const double u = e.L / 2;  // :858
  slab(out, e, u, 0.06, 0, jsMin(3.2, e.L * 0.5), 2.5, 0.06, {0.25, 0.2, 0.16}, WT);  // :859
  slab(out, e, u, 0.9, 2.6, jsMin(4.2, e.L * 0.7), 0.16, 1.8, TRIM, MT);  // :860
  slab(out, e, u, 0.08, 3.2, jsMin(5.0, e.L * 0.8), 1.1, 0.12, WHITE, WT);  // :861
  { SignSpec ss; ss.type = "flat"; ss.text = "SCOMA'S"; ss.h = 0.7; ss.face = "roman"; ss.weight = "bold"; ss.colour = RED; ss.lit = "front"; ss.w = jsMin(4.6, e.L * 0.75); signAt(out, e, u, 3.75, 0.16, ss); }  // sign :862
  int bi = 0;  // :864
  for (int i = 0; i < (int)ring.size(); i++) { const Edge q = edgeAt(ring, i); if (q.L > 6 && q.nx > edgeAt(ring, bi).nx) bi = i; }  // :865
  const Edge back = edgeAt(ring, bi);  // :866
  const V3 c = on(back, back.L / 2, 0, -3);  // :867
  const P2 pc{c[0], c[2]};  // :868
  Edge bk = back; bk.a = {pc.x - back.tx * 4, pc.z - back.tz * 4};  // :869
  slab(out, bk, 4, 0, H + 0.35, 7.5, 1.5, 0.15, WHITE, WT);  // :869
  { SignSpec ss; ss.type = "flat"; ss.w = 7.0; ss.text = "SCOMA'S"; ss.h = 1.0; ss.face = "roman"; ss.weight = "bold"; ss.colour = RED; ss.lit = "front"; signAt(out, bk, 4, H + 1.1, 0.09, ss); }  // sign :870
  for (double d : {-2.5, 2.5}) slab(out, bk, 4 + d, -0.6, H + 0.35, 0.1, 1.2, 1.2, {0.4, 0.4, 0.42}, MT);  // :871
}

// wharf-shops.ts:884 THE FISHERMEN'S AND SEAMEN'S MEMORIAL CHAPEL on Pier 45
inline void memorialChapel(MeshBuilder& out, const Fit& fit) {
  const Rgb CLAP{0.9, 0.91, 0.9}, TRIMW{0.98, 0.98, 0.97}, SHINGLE{0.27, 0.28, 0.3};  // :885
  const Rgb DECK{0.55, 0.47, 0.38}, RAIL{0.55, 0.56, 0.57}, WOOD{0.6, 0.4, 0.22}, BRASS{0.78, 0.62, 0.3};  // :886
  const Rgb SG[4] = {{0.15, 0.35, 0.7}, {0.2, 0.55, 0.5}, {0.3, 0.6, 0.85}, {0.12, 0.42, 0.35}};  // :887
  const double RT = surfaceTag("tile");  // :888
  const double hx = jsMin(fit.hx, 5.2), hz = jsMin(fit.hz, 6);  // :889
  const double E = 3.4, R = E + hx * 1.05, OV = 0.55;  // :890
  box(out, 0, E / 2, 0, hx, E / 2, hz, CLAP, WT);  // :891
  for (double sz : {-1.0, 1.0}) {  // :892
    const double z = sz * hz;  // :893
    out.quad({{{-hx, E, z}, {hx, E, z}, {0, R, z}, {0, R, z}}}, {0, 0, sz}, UVQ, CLAP, WT);  // :894
    const double gz = z + sz * 0.04;  // :895
    const double w = 1.1, y0 = 2.7, y1 = E + 1.3, yt = E + 2.6;  // :897
    const int rows = 6;  // :898
    for (int r = 0; r < rows; r++) {  // :899
      const double ya = y0 + ((y1 - y0) * r) / rows, yb = y0 + ((y1 - y0) * (r + 1)) / rows;  // :900
      for (int c = 0; c < 3; c++) {  // :901
        const double xa = -w + (2 * w * c) / 3, xb = -w + (2 * w * (c + 1)) / 3;  // :902
        out.quad({{{xa, ya, gz}, {xb, ya, gz}, {xb, yb, gz}, {xa, yb, gz}}}, {0, 0, sz}, UVQ, SG[(r + c) % 4], GT);  // :903
      }
    }
    out.quad({{{-w, y1, gz}, {w, y1, gz}, {0, yt, gz}, {0, yt, gz}}}, {0, 0, sz}, UVQ, SG[2], GT);  // :906
    for (double x : {-w / 3, w / 3}) box(out, x, (y0 + y1) / 2, gz + sz * 0.02, 0.03, (y1 - y0) / 2, 0.02, {0.2, 0.2, 0.22}, MT);  // :907
    for (double sx : {-1.0, 1.0}) tube(out, {sx * (w + 0.08), y0 - 0.1, gz + sz * 0.03}, {sx * (w + 0.08), y1, gz + sz * 0.03}, 0.07, 4, TRIMW, WT);  // :908
    for (double sx : {-1.0, 1.0}) tube(out, {sx * (w + 0.08), y1, gz + sz * 0.03}, {0, yt + 0.1, gz + sz * 0.03}, 0.07, 4, TRIMW, WT);  // :909
    box(out, 0, y0 - 0.12, gz + sz * 0.03, w + 0.2, 0.06, 0.05, TRIMW, WT);  // :910
    for (double sx : {-1.0, 1.0}) {  // :912
      const V3 a{sx * (hx + OV), E - OV * 1.05, z + sz * 0.35}, b{0, R + 0.1, z + sz * 0.35};  // :913
      tube(out, a, b, 0.13, 4, TRIMW, WT);  // :914
      tube(out, {sx * (hx - 0.05), E - 0.9, z + sz * 0.3}, {sx * (hx + 0.35), E - 0.3, z + sz * 0.3}, 0.07, 4, TRIMW, WT);  // :915
      tube(out, {sx * (hx - 0.05), E - 0.9, z + sz * 0.3}, {sx * (hx - 0.05), E - 0.3, z + sz * 0.3}, 0.06, 4, TRIMW, WT);  // :916
    }
    for (double sx : {-1.0, 1.0}) box(out, sx * (hx - 0.06), E / 2, z + sz * 0.04, 0.08, E / 2, 0.05, TRIMW, WT);  // :918
  }
  for (double sx : {-1.0, 1.0}) {  // :920
    out.quad({{{sx * (hx + OV), E - OV * 1.05, -hz - 0.45}, {sx * (hx + OV), E - OV * 1.05, hz + 0.45}, {0, R + 0.08, hz + 0.45}, {0, R + 0.08, -hz - 0.45}}},
             {sx * 0.7, 0.7, 0}, UVQ, SHINGLE, RT);  // :921
    for (double z = -hz + 1.5; z < hz; z += 2.6) box(out, sx * (hx + 0.04), 1.7, z, 0.04, 0.7, 0.45, {0.3, 0.33, 0.36}, GT);  // :923
  }
  const double fz = -hz - 0.04;  // :926
  box(out, 0, 1.3, fz, 1.0, 1.3, 0.04, WOOD, WT);  // :927
  for (double sx : {-1.0, 1.0}) box(out, sx * 0.47, 1.25, fz - 0.03, 0.36, 1.05, 0.02, {0.45, 0.6, 0.7}, GT);  // :928
  for (double sx : {-1.0, 1.0}) for (double y : {0.7, 1.25, 1.8}) box(out, sx * 0.47, y, fz - 0.05, 0.36, 0.015, 0.01, WOOD, WT);  // :929
  box(out, 0, 2.7, fz - 0.03, 1.4, 0.13, 0.03, TRIMW, WT);  // :930
  { SignSpec ss; ss.type = "flat"; ss.text = "FISHERMEN'S AND SEAMEN'S MEMORIAL CHAPEL"; ss.h = 0.09; ss.w = 2.6; ss.face = "roman"; ss.weight = "bold"; ss.colour = Rgb{0.25, 0.25, 0.3}; ss.lit = "front"; sign(out, ss, signPoint(0, 2.7, fz - 0.07, M_PI)); }  // sign :931
  for (double sx : {-1.0, 1.0}) { box(out, sx * 1.35, 2.0, fz - 0.1, 0.1, 0.16, 0.08, BRASS, MT); box(out, sx * 1.35, 1.96, fz - 0.12, 0.06, 0.1, 0.05, WARM, EMIT); }  // :933
  const double x0 = -(hx + 3.4), x1 = hx + 0.8, z0 = -hz - 4.6, z1 = hz + 0.8;  // :935
  box(out, (x0 + x1) / 2, 0.05, (z0 + z1) / 2, (x1 - x0) / 2, 0.12, (z1 - z0) / 2, {0.5, 0.43, 0.35}, WT);  // :936
  for (double x = x0 + 0.3; x <= x1; x += 2.4) for (double z : {z0 + 0.3, z1 - 0.3}) box(out, x, -1.6, z, 0.16, 1.6, 0.16, {0.28, 0.24, 0.2}, WT);  // :937
  for (double z = z0 + 2.7; z < z1 - 1; z += 2.4) for (double x : {x0 + 0.3, x1 - 0.3}) box(out, x, -1.6, z, 0.16, 1.6, 0.16, {0.28, 0.24, 0.2}, WT);  // :938
  box(out, 0, 0.32, -hz - 1.3, 1.6, 0.06, 1.3, DECK, WT);  // :940
  for (double sx : {-1.0, 1.0}) {  // :941
    for (double z : {-hz - 0.3, -hz - 1.4, -hz - 2.5}) box(out, sx * 1.6, 0.85, z, 0.06, 0.5, 0.06, DECK, WT);  // :942
    box(out, sx * 1.6, 1.38, -hz - 1.4, 0.09, 0.04, 1.2, RAIL, WT);  // :943
  }
  out.quad({{{-0.7, 0.12, -hz - 5.0}, {0.7, 0.12, -hz - 5.0}, {0.7, 0.38, -hz - 2.6}, {-0.7, 0.38, -hz - 2.6}}}, {0, 0.99, -0.1}, UVQ, DECK, WT);  // :945
  for (double sx : {-0.75, 0.75}) {  // :946
    tube(out, {sx, 1.0, -hz - 5.0}, {sx, 1.26, -hz - 2.6}, 0.03, 4, {0.7, 0.72, 0.75}, MT);  // :947
    for (double z : {-hz - 5.0, -hz - 3.8, -hz - 2.6}) tube(out, {sx, 0.12 + (z + hz + 5.0) * 0.11, z}, {sx, 1.0 + (z + hz + 5.0) * 0.11, z}, 0.025, 4, {0.7, 0.72, 0.75}, MT);  // :948
  }
  const double tx = -(hx + 2.0), tz = -hz + 0.6, TH = 6.2;  // :952
  box(out, tx, TH / 2, tz, 0.95, TH / 2, 0.95, CLAP, WT);  // :953
  for (const auto& nn : std::array<std::array<double, 2>, 4>{{{0, -1}, {0, 1}, {-1, 0}, {1, 0}}}) {  // :954
    const double nx = nn[0], nz = nn[1];
    for (int k = 0; k < 5; k++) box(out, tx + nx * 0.98, 4.5 + k * 0.18, tz + nz * 0.98, nz != 0 ? 0.45 : 0.03, 0.03, nx != 0 ? 0.45 : 0.03, {0.75, 0.76, 0.76}, WT);  // :955
  }
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) box(out, tx + sx * 0.82, TH + 0.75, tz + sz * 0.82, 0.1, 0.75, 0.1, TRIMW, WT);  // :957
  box(out, tx, TH + 0.05, tz, 1.0, 0.06, 1.0, TRIMW, WT);  // :958
  prism(out, tx, tz, TH + 0.5, TH + 1.15, 0.12, 10, BRASS, MT, 0.38);  // :959
  box(out, tx, TH + 1.55, tz, 1.4, 0.07, 1.4, TRIMW, WT);  // :960
  const double ab[4][4] = {{-1, -1, 1, -1}, {1, -1, 1, 1}, {1, 1, -1, 1}, {-1, 1, -1, -1}};  // :961
  for (const auto& q : ab) {
    const double a0 = q[0], a1 = q[1], b0 = q[2], b1 = q[3];
    out.quad({{{tx + a0 * 1.3, TH + 1.6, tz + a1 * 1.3}, {tx + b0 * 1.3, TH + 1.6, tz + b1 * 1.3}, {tx, TH + 2.4, tz}, {tx, TH + 2.4, tz}}},
             {(a0 + b0) / 2, 0.8, (a1 + b1) / 2}, UVQ, SHINGLE, RT);  // :962
  }
}

// wharf-shops.ts:967 the same wall seen from behind
inline Edge flip(const Edge& q) {
  const V3 b = on(q, q.L, 0, 0);
  Edge r = q;
  r.a = {b[0], b[2]}; r.b = q.a; r.tx = -q.tx; r.tz = -q.tz; r.nx = -q.nx; r.nz = -q.nz; r.heading = q.heading + M_PI;
  return r;
}

// wharf-shops.ts:973 a striped canvas awning on edge `e`
inline void awning(MeshBuilder& out, const Edge& e, double u, double w, double y, const Rgb& c, const std::string& name, const Rgb& ink, double d = 1.6) {
  const V3 a = on(e, u - w / 2, y + 0.7, 0.05), b = on(e, u + w / 2, y + 0.7, 0.05);  // :974
  const V3 a2 = on(e, u - w / 2, y, d), b2 = on(e, u + w / 2, y, d);  // :975
  out.quad({{a, b, b2, a2}}, {e.nx * 0.6, 0.8, e.nz * 0.6}, UVQ, c, WT);  // :976
  slab(out, e, u, d, y - 0.38, w, 0.38, 0.04, c, WT);  // :977
  { SignSpec ss; ss.type = "flat"; ss.text = name; ss.h = 0.22; ss.w = w * 0.9; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = ink; ss.lit = "front"; signAt(out, e, u, y - 0.19, d + 0.03, ss); }  // sign :978
}

// wharf-shops.ts:989 FISHERMEN'S GROTTO No. 9
inline void grotto9(MeshBuilder& out, const Fit& fit) {
  const Rgb TILE{0.5, 0.25, 0.19}, BLUE{0.12, 0.2, 0.55}, YEL{0.98, 0.82, 0.2};  // :990
  const Rgb WALL{0.95, 0.94, 0.9};
  const Rgb STEEL{0.42, 0.44, 0.47};  // :991
  const double H = jsMax(7, jsMin(10, fit.height));  // :992
  {  // :993
    TowerSpec spec; spec.height = H;
    Tier t; t.to = H; t.face.kind = FaceKind::punched; t.face.wall = WALL; t.face.glass = DARKGL; t.face.floor = H / 2; t.face.pitch = 3.4; t.face.solid = 0.6; t.face.arched = true; t.face.material = "stucco";
    spec.tiers = {t};  // :995
    Crown cr; cr.kind = "hip"; cr.height = 2.6; cr.inset = 0.4; cr.colour = TILE; cr.material = "tile"; spec.crown = cr;  // :996
    tower(out, fit, spec);
  }
  const Ring ring = towerRing(fit);  // :998
  const Edge e = frontEdge(ring, facingFront(ring, 10));  // :999
  const double n = jsMax(1, jsMin(3, std::floor(e.L / 11)));  // :1006
  for (int k = 0; k < (int)n; k++) {  // :1007
    const double u = (e.L * (k + 0.5)) / n, w = jsMin(8, e.L / n - 2);  // :1008
    for (int s2 = 0; s2 < 10; s2++) {  // :1009
      const double a0 = (s2 / 10.0) * M_PI, a1 = ((s2 + 1) / 10.0) * M_PI;  // :1010
      auto P = [&](double a, double uu) -> V3 { return on(e, uu, 2.8 + jsSin(a) * 1.1, 0.05 + (1 - jsCos(a)) * 0.85); };  // :1011
      out.quad({{P(a0, u - w / 2), P(a0, u + w / 2), P(a1, u + w / 2), P(a1, u - w / 2)}}, {e.nx * jsCos(a0 + 0.15), jsSin(a0 + 0.15), e.nz * jsCos(a0 + 0.15)}, UVQ, BLUE, WT);  // :1012
    }
    for (double s2 : {-1.0, 1.0}) for (int a = 0; a < 8; a++) {  // :1014
      const double a0 = (a / 8.0) * M_PI, a1 = ((a + 1) / 8.0) * M_PI;  // :1015
      out.quad({{on(e, u + s2 * w / 2, 2.8, 0.05), on(e, u + s2 * w / 2, 2.8 + jsSin(a0) * 1.1, 0.05 + (1 - jsCos(a0)) * 0.85), on(e, u + s2 * w / 2, 2.8 + jsSin(a1) * 1.1, 0.05 + (1 - jsCos(a1)) * 0.85), on(e, u + s2 * w / 2, 2.8, 0.05)}}, {e.tx * s2, 0, e.tz * s2}, UVQ, BLUE, WT);  // :1016
    }
  { SignSpec ss; ss.type = "flat"; ss.text = "No9 Fishermen's Grotto"; ss.h = 0.34; ss.w = w * 0.85; ss.face = "roman"; ss.weight = "bold"; ss.colour = YEL; ss.lit = "front"; signAt(out, e, u, 3.25, 1.62, ss); }  // sign :1017
  }
  for (double u = 1.5; u < e.L - 1; u += 4.5) {  // :1020
    const V3 b = on(e, u, 0, 3.2);  // :1021
    for (int k = 0; k < 10; k++) tube(out, {b[0], k * 0.32, b[2]}, {b[0], (k + 1) * 0.32, b[2]}, 0.09, 6, k % 2 ? Rgb{0.96, 0.96, 0.95} : Rgb{0.1, 0.1, 0.12}, WT);  // :1022
    prism(out, b[0], b[2], 3.2, 3.6, 0.2, 6, {0.15, 0.15, 0.15}, MT, 0.26);  // :1023
    box(out, b[0], 3.45, b[2], 0.12, 0.1, 0.12, WARM, EMIT);  // :1024
  }
  for (double u = 0.5; u < e.L - 0.5; u += 2.2) {  // :1026
    slab(out, e, u + 1.1, 3.2, 0, 2.0, 0.45, 0.5, {0.18, 0.22, 0.38}, WT);  // :1027
    for (double d = -0.9; d <= 0.9; d += 0.3) { slab(out, e, u + 1.1 + d, 3.2, 0.45, 0.04, 0.8, 0.04, WHITE, WT); }  // :1028
    slab(out, e, u + 1.1, 3.2, 1.2, 2.0, 0.06, 0.06, WHITE, WT);  // :1029
    for (double d = 0.45; d < 1.25; d += 0.27) slab(out, e, u + 1.1, 3.2, d, 2.0, 0.03, 0.04, WHITE, WT);  // :1030
  }
  const double ob = e.L * 0.35;  // :1032
  slab(out, e, ob, 0.45, H * 0.5 + 0.4, 2.6, 2.4, 0.9, BLUE, WT);  // :1033
  for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {  // :1034
    const V3 p = on(e, ob - 0.9 + c * 0.6, H * 0.5 + 0.8 + r * 0.5, 0.92);  // :1035
    lozenge(out, p, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.26, 0.22, 0.02, {0.45, 0.5, 0.6}, GT, 4);  // :1036
  }
  const double L = jsMin(18, e.L * 0.8), Y = H + 4.2, o = -6;  // :1039
  for (double t : {-L / 2 + 0.5, -L / 4, 0.0, L / 4, L / 2 - 0.5}) {  // :1040
    const V3 p = on(e, e.L / 2 + t, 0, o);  // :1041
    tube(out, {p[0], H + 1.5, p[2]}, {p[0], Y - 1.2, p[2]}, 0.08, 5, STEEL, MT);  // :1042
    tube(out, {p[0] - e.nx * 2, H + 1.5, p[2] - e.nz * 2}, {p[0], Y - 1.2, p[2]}, 0.05, 5, STEEL, MT);  // :1043
  }
  tube(out, on(e, e.L / 2 - L / 2, Y - 1.2, o), on(e, e.L / 2 + L / 2, Y - 1.2, o), 0.07, 5, STEEL, MT);  // :1046
  slab(out, e, e.L / 2, o, Y - 1.1, L, 2.2, 0.2, YEL, MT);  // :1047
  for (double sd : {1.0, -1.0}) {  // :1048
    const Edge f2 = sd > 0 ? e : flip(e);  // :1050
    const double fo = sd > 0 ? o + 0.12 : -o + 0.12;  // :1051
    const double mid = e.L / 2;  // :1052
  { SignSpec ss; ss.type = "flat"; ss.text = "Fishermen's Grotto"; ss.h = 1.1; ss.w = L * 0.62; ss.face = "roman"; ss.weight = "bold"; ss.colour = BLUE; ss.lit = "front"; signAt(out, f2, mid, Y, fo, ss); }  // sign :1051
    const double lx = mid - L / 2 + 1.3, rx = mid + L / 2 - 1.4;  // :1055
  { SignSpec ss; ss.type = "flat"; ss.w = 2.0; ss.text = "No9"; ss.h = 1.0; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = YEL; ss.lit = "self"; signAt(out, f2, lx, Y + 0.1, fo + 0.02, ss); }  // sign :1055
    slab(out, f2, lx, fo - 0.05, Y - 1.3, 2.2, 2.6, 0.08, BLUE, MT);  // :1056
    slab(out, f2, rx, fo - 0.05, Y - 1.4, 2.6, 4.2, 0.08, BLUE, MT);  // :1058
    slab(out, f2, rx, fo + 0.03, Y - 1.0, 0.9, 2.0, 0.04, YEL, EMIT);  // :1060
    slab(out, f2, rx, fo + 0.03, Y + 1.0, 0.5, 0.45, 0.04, {0.95, 0.8, 0.65}, MT);  // :1061
    slab(out, f2, rx, fo + 0.04, Y + 1.45, 1.0, 0.25, 0.04, YEL, EMIT);  // :1062
    const V3 r0 = on(f2, rx + 0.4, Y + 0.3, fo + 0.06), r1 = on(f2, rx + 1.2, Y + 2.2, fo + 0.06);  // :1063
    tube(out, r0, r1, 0.03, 4, {0.95, 0.95, 0.9}, EMIT);  // :1064
  }
}

inline void hipOver(MeshBuilder& out, const Ring& ring, double y, double rise, const Rgb& c, double tag, double ov = 0.5, double k = 0.3);  // wharf-shops.ts:1718 (defined below)

// wharf-shops.ts:1079 THE CHOWDER HUT
inline void chowderHut(MeshBuilder& out, const Fit& fit) {
  const Rgb BLACK{0.08, 0.08, 0.09}, GREENR{0.33, 0.5, 0.4}, SEAM{0.26, 0.4, 0.32}, NAVY{0.08, 0.13, 0.32};  // :1080
  const Rgb RED{0.82, 0.12, 0.1}, IRON{0.12, 0.3, 0.2}, BLUEB{0.12, 0.35, 0.75};  // :1081
  const Ring ring = towerRing(fit);  // :1082
  const double G = 3.6, B = 4.5;  // :1083
  double cx = 0, cz = 0;  // :1084
  for (const P2& q : ring) { cx += q.x; cz += q.z; }
  cx /= ring.size(); cz /= ring.size();  // :1086
  double R = 0;  // :1087
  for (const P2& q : ring) R += jsHypot({q.x - cx, q.z - cz}) / ring.size();  // :1088
  capPolygon(out, offsetRing(ring, -0.05), 0.04, {0.42, 0.36, 0.3}, WT);  // :1090
  for (size_t i = 0; i < ring.size(); i++) {  // :1091
    const size_t j = (i + 1) % ring.size();
    out.quad({{{cx, G, cz}, {cx, G, cz}, {ring[j].x, G, ring[j].z}, {ring[i].x, G, ring[i].z}}}, {0, -1, 0}, UVQ, {0.36, 0.3, 0.24}, WT);  // :1093
  }
  Ring inner;  // :1095
  for (const P2& q : ring) inner.push_back({cx + (q.x - cx) * 0.62, cz + (q.z - cz) * 0.62});
  for (size_t i = 0; i < inner.size(); i++) {  // :1096
    const P2 a = inner[i], b = inner[(i + 1) % inner.size()];
    tube(out, {a.x, G - 0.05, a.z}, {b.x, G - 0.05, b.z}, 0.06, 4, WARM, EMIT);  // :1098
  }
  const double core = jsMin(R * 0.3, 3.2);  // :1101
  prism(out, cx, cz, 0, G, core * 0.75, 8, {0.3, 0.24, 0.2}, WT);  // :1102
  prism(out, cx, cz, 0, 1.05, core, 8, {0.38, 0.22, 0.12}, WT);  // :1103
  prism(out, cx, cz, 1.05, 1.12, core + 0.12, 8, {0.62, 0.6, 0.58}, MT);  // :1104
  prism(out, cx, cz, 1.5, 2.3, core * 0.76, 8, {0.95, 0.78, 0.45}, EMIT);  // :1105
  const int nt = 7;  // :1107
  for (int k = 0; k < nt; k++) {  // :1108
    const double a = ((double)k / nt) * M_PI * 2 + 0.3, r = jsMin(R * 0.66, R - 1.6);  // :1109
    const double x = cx + jsCos(a) * r, z = cz + jsSin(a) * r;  // :1110
    prism(out, x, z, 0, 0.72, 0.05, 4, {0.15, 0.15, 0.15}, MT);  // :1111
    prism(out, x, z, 0.72, 0.77, 0.45, 8, {0.85, 0.82, 0.76}, WT);  // :1112
    for (double s2 : {-1.0, 1.0}) box(out, x + jsCos(a + 1.57) * 0.6 * s2, 0.45, z + jsSin(a + 1.57) * 0.6 * s2, 0.2, 0.03, 0.2, {0.2, 0.2, 0.22}, MT);  // :1113
    tube(out, {x, 0.77, z}, {x, 2.6, z}, 0.025, 4, {0.85, 0.85, 0.85}, MT);  // :1114
    prism(out, x, z, 2.2, 2.65, 1.05, 8, RED, WT, 0.06);  // :1115
  }
  const Rgb FOOD[5] = {{0.88, 0.32, 0.14}, {0.86, 0.66, 0.3}, {0.95, 0.75, 0.25}, {0.55, 0.3, 0.15}, {0.92, 0.88, 0.7}};  // :1119
  static const char* const menu[6] = {"Dungeness Crab", "Crab Sandwich", "Draught Beer", "Smash Burgers", "Full Bar", "Clam Chowder"};  // :1118
  const int front = facingFront(ring, 3);  // :1120
  int mk = 0;  // :1121
  for (int i = 0; i < (int)ring.size(); i++) {  // :1122
    const Edge e = edgeAt(ring, i);
    if (e.L < 1) continue;  // :1124
    slab(out, e, e.L / 2, 0, 0, e.L, 0.25, 0.14, BLACK, MT);  // :1125
    slab(out, e, e.L / 2, 0, 2.45, e.L, 0.1, 0.12, BLACK, MT);  // :1126
    slab(out, e, e.L / 2, 0, 2.55, e.L - 0.1, G - 2.55, 0.03, {0.2, 0.24, 0.27}, GT);  // :1127
    const double nm = jsMax(2, jsMin(12, jsRound(e.L / 1.3)));  // :1128
    for (int k = 0; k <= (int)nm; k++) slab(out, e, (e.L * k) / nm, 0, 0, k == 0 || k == (int)nm ? 0.16 : 0.07, G, 0.1, BLACK, MT);  // :1129
    if (i % 2 == 0 && e.L > 3) {  // :1131
      for (double s2 : {-1.0, 1.0}) slab(out, e, e.L / 2 + s2 * 0.9, 0.02, 0, 0.12, 2.45, 0.12, BLACK, MT);  // :1132
      for (double s2 : {-1.0, 1.0}) slab(out, e, e.L / 2 + s2 * 0.45, 0.06, 1.0, 0.6, 0.04, 0.04, {0.7, 0.7, 0.72}, MT);  // :1133
    }
    const double np = jsMax(3, jsMin(6, jsRound(e.L / 2.2))), pw = e.L / np;  // :1136
    slab(out, e, e.L / 2, 0.02, G, e.L + 0.1, B - G, 0.16, BLACK, MT);  // :1137
    for (int k = 0; k < (int)np; k++) {  // :1138
      const double u = pw * (k + 0.5);  // :1139
      if (k % 2 == 1) {  // :1140
        slab(out, e, u, 0.1, G + 0.08, pw - 0.12, B - G - 0.16, 0.02, NAVY, MT);  // :1141
        const bool logo = i == front && k == (int)std::floor(np / 2);  // :1142
        if (logo) {  // :1143
          SignSpec ss; ss.type = "flat"; ss.text = "CHOWDER"; ss.h = 0.08; ss.w = 0.74; ss.face = "slab"; ss.weight = "bold"; ss.colour = Rgb{0.98, 0.96, 0.9}; ss.panel = RED; ss.lit = "back"; ss.hasRing = true; ss.ringBelow = "HUT";  // :1144
          const V3 pl = on(e, u, 0, 0.13);
          sign(out, ss, signPoint(pl[0], (G + B) / 2, pl[2], e.heading));
        } else {  // :1146
          SignSpec ss; ss.type = "flat"; ss.text = menu[mk++ % 6]; ss.h = 0.17; ss.w = pw - 0.35; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.98, 0.98, 0.95}; ss.lit = "back";
          signAt(out, e, u, (G + B) / 2, 0.13, ss);
        }
      } else {
        slab(out, e, u, 0.1, G + 0.08, pw - 0.12, B - G - 0.16, 0.02, {0.95, 0.9, 0.8}, EMIT);  // :1149
        const V3 p = on(e, u, (G + B) / 2, 0.13);  // :1150
        lozenge(out, p, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, jsMin(0.6, pw * 0.3), 0.22, 0.02, FOOD[(i + k) % 5], MT, 10);  // :1151
      }
    }
  }
  const Ring eave = offsetRing(ring, 0.45);  // :1156
  const double DR = jsMin(0.42, 3.6 / jsMax(R, 1)), D0 = B + jsMin(2.2, R * 0.26), D1 = D0 + 1.3;  // :1157
  Ring drum;  // :1158
  for (const P2& q : ring) drum.push_back({cx + (q.x - cx) * DR, cz + (q.z - cz) * DR});
  for (size_t i = 0; i < eave.size(); i++) {  // :1159
    const size_t j = (i + 1) % eave.size();
    const double mx = (eave[i].x + eave[j].x) / 2 - cx, mz = (eave[i].z + eave[j].z) / 2 - cz, ml = jsOr1(jsHypot({mx, mz}));  // :1161
    out.quad({{{eave[i].x, B, eave[i].z}, {eave[j].x, B, eave[j].z}, {drum[j].x, D0, drum[j].z}, {drum[i].x, D0, drum[i].z}}},
             {(mx / ml) * 0.6, 0.8, (mz / ml) * 0.6}, UVQ, GREENR, MT);  // :1162
    const double nr = jsMax(3, jsMin(8, jsRound(jsHypot({eave[j].x - eave[i].x, eave[j].z - eave[i].z}) / 1.1)));  // :1164
    for (int k = 1; k < (int)nr; k++) {  // :1165
      const double t = k / nr;  // :1166
      tube(out, {eave[i].x + (eave[j].x - eave[i].x) * t + (mx / ml) * 0.03, B + 0.04, eave[i].z + (eave[j].z - eave[i].z) * t + (mz / ml) * 0.03},
           {drum[i].x + (drum[j].x - drum[i].x) * t, D0 + 0.04, drum[i].z + (drum[j].z - drum[i].z) * t}, 0.03, 3, SEAM, MT);  // :1167
    }
    slab(out, edgeAt(eave, (int)i), edgeAt(eave, (int)i).L / 2, 0, B - 0.18, edgeAt(eave, (int)i).L, 0.2, 0.08, SEAM, MT);  // :1170
  }
  for (int i = 0; i < (int)drum.size(); i++) {  // :1173
    const Edge e = edgeAt(drum, i);
    if (e.L < 0.4) continue;  // :1175
    slab(out, e, e.L / 2, -0.02, D0, e.L, D1 - D0, 0.06, {0.16, 0.19, 0.22}, GT);  // :1176
    slab(out, e, 0, 0.02, D0, 0.12, D1 - D0, 0.12, BLACK, MT);  // :1177
  }
  const Edge dfront = edgeAt(drum, front);  // :1179
  slab(out, dfront, dfront.L / 2, 0.08, D0 + 0.25, jsMax(1.6, dfront.L - 0.2), 0.8, 0.03, BLUEB, WT);  // :1180
  { SignSpec ss; ss.type = "flat"; ss.text = "$5 Draft Beer & Wine"; ss.h = 0.15; ss.w = jsMax(1.4, dfront.L - 0.4); ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{1, 0.95, 0.4}; ss.lit = "front"; signAt(out, dfront, dfront.L / 2, D0 + 0.85, 0.11, ss); }  // sign :1180
  { SignSpec ss; ss.type = "flat"; ss.text = "$6 Margaritas & Cocktails"; ss.h = 0.13; ss.w = jsMax(1.4, dfront.L - 0.4); ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "front"; signAt(out, dfront, dfront.L / 2, D0 + 0.5, 0.11, ss); }  // sign :1181
  hipOver(out, drum, D1, 0.8, GREENR, MT, 0.25, 0.25);  // :1183
  const double capR = jsMax(0.3, R * DR * 0.25);  // :1184
  prism(out, cx, cz, D1 + 0.8, D1 + 1.2, capR, 8, BLACK, MT);  // :1185
  prism(out, cx, cz, D1 + 1.2, D1 + 1.5, capR * 1.3, 8, GREENR, MT, 0.05);  // :1186
  const Edge f = edgeAt(ring, front);  // :1188
  const double SW = jsMin(6.2, f.L * 0.95);  // :1189
  slab(out, f, f.L / 2, 0.15, B - 0.1, SW, 2.7, 0.2, NAVY, MT);  // :1190
  slab(out, f, f.L / 2, 0.3, B - 0.45, SW * 0.82, 0.5, 0.18, NAVY, MT);  // :1191
  for (double s2 : {-0.35, 0.35}) tube(out, on(f, f.L / 2 + s2 * SW, B + 2.3, 0.05), on(f, f.L / 2 + s2 * SW, B + 0.3, -1.8), 0.05, 4, BLACK, MT);  // :1192
  { SignSpec ss; ss.type = "flat"; ss.text = "Chowder"; ss.h = 0.6; ss.w = SW * 0.8; ss.face = "script"; ss.colour = RED; ss.halo = Rgb{0.98, 0.96, 0.92}; ss.lit = "front"; signAt(out, f, f.L / 2, B + 1.95, 0.27, ss); }  // sign :1192
  { SignSpec ss; ss.type = "flat"; ss.text = "HUT"; ss.h = 0.95; ss.w = SW * 0.75; ss.face = "block"; ss.weight = "bold"; ss.colour = Rgb{0.98, 0.98, 0.96}; ss.lit = "front"; ss.tracking = 0.12; signAt(out, f, f.L / 2, B + 0.75, 0.27, ss); }  // sign :1193
  { SignSpec ss; ss.type = "flat"; ss.text = "BAR & GRILL"; ss.h = 0.24; ss.w = SW * 0.7; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.98, 0.98, 0.96}; ss.lit = "front"; ss.tracking = 0.15; signAt(out, f, f.L / 2, B - 0.2, 0.41, ss); }  // sign :1194
  const int sides[3] = {front, (int)((front + 1) % (int)ring.size()), (int)((front + (int)ring.size() - 1) % (int)ring.size())};  // :1197
  for (int i : sides) {  // :1198
    const Edge e = edgeAt(ring, i);
    if (e.L < 2) continue;  // :1200
    if (i == front) {  // :1201
      const V3 ap = on(e, e.L * 0.2, 0, 1.2);  // :1202
      boxAlong(out, ap[0], 0.55, ap[2], 0.32, 0.55, 0.2, e.heading, BLACK, WT);  // :1203
      boxAlong(out, ap[0] + e.nx * 0.21, 0.6, ap[2] + e.nz * 0.21, 0.27, 0.42, 0.01, e.heading, {0.95, 0.93, 0.85}, WT);  // :1204
      continue;
    }
    patioTable(out, e, e.L / 2, 2.4, 0, IRON, IRON, &RED);  // :1208
  }
  const Edge f2 = edgeAt(ring, front);  // :1210
  patioTable(out, f2, f2.L * 0.78, 2.6, 0, IRON, IRON, &RED);  // :1211
}

inline const double TT = surfaceTag("tile");  // wharf-shops.ts:1636

// wharf-shops.ts:1639
inline Edge edgeToward(const Ring& ring, double dx, double dz, double min) {
  int best = 0;
  double score = -INFINITY;
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge q = edgeAt(ring, i);
    if (q.L < min) continue;
    const double s = q.nx * dx + q.nz * dz;
    if (s > score) { score = s; best = i; }
  }
  return edgeAt(ring, best);
}

// wharf-shops.ts:1651 the part of `ring` on the near side of the line across edge `e` at `u`
inline Ring clipAcross(const Ring& ring, const Edge& e, double u, bool keepLow) {
  const V3 p = on(e, u, 0, 0);
  const double s = keepLow ? 1 : -1;
  Edge cut = e;
  cut.a = {p[0], p[2]}; cut.nx = e.tx * s; cut.nz = e.tz * s;
  return clipBehind(ring, cut, 0);
}

// wharf-shops.ts:1658 the indices of `ring`'s edges that are NOT pieces of the front `e`
inline std::vector<int> offFront(const Ring& ring, const Edge& e) {
  std::vector<int> r;
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge q = edgeAt(ring, i);
    const bool onLine = std::fabs((q.mid.x - e.a.x) * e.nx + (q.mid.z - e.a.z) * e.nz) < 1.5;
    if (!(onLine && q.nx * e.nx + q.nz * e.nz > 0.9)) r.push_back(i);
  }
  return r;
}

// wharf-shops.ts:1667 a striped awning (two colours alternating across it)
inline void stripedAwning(MeshBuilder& out, const Edge& e, double u, double w, double y, const Rgb& c1, const Rgb& c2, const std::string& name, const Rgb& ink, double d = 1.5, const std::string& face = "grotesque") {
  const double n = jsMax(3, jsRound(w / 0.55));  // :1668
  for (int k = 0; k < (int)n; k++) {  // :1669
    const double u0 = u - w / 2 + (w * k) / n, u1 = u - w / 2 + (w * (k + 1)) / n;  // :1670
    out.quad({{on(e, u0, y + 0.75, 0.05), on(e, u1, y + 0.75, 0.05), on(e, u1, y, d), on(e, u0, y, d)}}, {e.nx * 0.6, 0.8, e.nz * 0.6}, UVQ, k % 2 ? c2 : c1, WT);  // :1671
  }
  slab(out, e, u, d, y - 0.4, w, 0.4, 0.04, c1, WT);  // :1673
  if (!name.empty()) { SignSpec ss; ss.type = "flat"; ss.text = name; ss.h = 0.2; ss.w = w * 0.88; ss.face = face; ss.weight = "bold"; ss.colour = ink; ss.lit = "front"; signAt(out, e, u, y - 0.2, d + 0.03, ss); }  // :1674
}

// wharf-shops.ts:1678 a white gooseneck "barn" lamp on the wall
inline void barnLamp(MeshBuilder& out, const Edge& e, double u, double y, const Rgb& c = WHITE) {
  tube(out, on(e, u, y - 0.3, 0.02), on(e, u, y, 0.05), 0.025, 4, c, MT);  // :1679
  tube(out, on(e, u, y, 0.05), on(e, u, y + 0.1, 0.45), 0.025, 4, c, MT);  // :1680
  const V3 h = on(e, u, y - 0.02, 0.55);  // :1681
  prism(out, h[0], h[2], h[1] - 0.14, h[1] + 0.06, 0.24, 8, c, MT, 0.06);  // :1682
  box(out, h[0], h[1] - 0.16, h[2], 0.07, 0.03, 0.07, WARM, EMIT);  // :1683
}

// wharf-shops.ts:1691 a shop window with goods in it, OPEN to the street
inline void goodsWindow(MeshBuilder& out, const Edge& e, double u, double y0, double w, double h, double seed) {
  slab(out, e, u, 0.03, y0, w, h, 0.04, {0.95, 0.88, 0.7}, EMIT);  // :1692
  const Rgb C[6] = {{0.9, 0.2, 0.2}, {0.2, 0.45, 0.85}, {0.98, 0.8, 0.2}, {0.2, 0.65, 0.4}, {0.95, 0.5, 0.15}, {0.85, 0.3, 0.6}};  // :1693
  const double n = jsMax(2, jsMin(10, jsRound(w / 0.5)));  // :1694
  for (int r = 0; r < 3; r++) {  // :1695
    slab(out, e, u, 0.14, y0 + 0.05 + r * (h / 3), w - 0.1, 0.04, 0.2, {0.35, 0.28, 0.2}, WT);  // :1696
    for (int k = 0; k < (int)n; k++) slab(out, e, u - w / 2 + ((k + 0.5) * w) / n, 0.12, y0 + 0.09 + r * (h / 3), w / n - 0.1, h / 3 - 0.28, 0.14, C[(size_t)std::fmod(seed + r * 3 + k, 6.0)], MT);  // :1697
  }
  for (double s2 : {-1.0, 1.0}) slab(out, e, u + s2 * (w / 2 + 0.04), 0.02, y0, 0.08, h, 0.36, {0.14, 0.14, 0.15}, MT);  // :1699
  slab(out, e, u, 0.02, y0 + h, w + 0.16, 0.08, 0.36, {0.14, 0.14, 0.15}, MT);  // :1700
  slab(out, e, u, 0.02, y0 - 0.08, w + 0.16, 0.08, 0.36, {0.14, 0.14, 0.15}, MT);  // :1701
}

// wharf-shops.ts:1705 a gabled shed on the fit's box
inline void gabledBox(MeshBuilder& out, double hx, double hz, double E, double rise, const Rgb& wall, const Rgb& roof, bool ridgeX, double wallTag = WT, double roofTag = MT, double ov = 0.4) {
  box(out, 0, E / 2, 0, hx, E / 2, hz, wall, wallTag);  // :1706
  const double R = E + rise;  // :1707
  if (ridgeX) {  // :1708
    for (double sx : {-1.0, 1.0}) out.quad({{{sx * hx, E, -hz}, {sx * hx, E, hz}, {sx * hx, R, 0}, {sx * hx, R, 0}}}, {sx, 0, 0}, UVQ, wall, wallTag);  // :1709
    for (double sz : {-1.0, 1.0}) out.quad({{{-hx - ov, E - ov * rise / hz, sz * (hz + ov)}, {hx + ov, E - ov * rise / hz, sz * (hz + ov)}, {hx + ov, R + 0.05, 0}, {-hx - ov, R + 0.05, 0}}}, {0, 0.8, sz * 0.6}, UVQ, roof, roofTag);  // :1710
  } else {
    for (double sz : {-1.0, 1.0}) out.quad({{{-hx, E, sz * hz}, {hx, E, sz * hz}, {0, R, sz * hz}, {0, R, sz * hz}}}, {0, 0, sz}, UVQ, wall, wallTag);  // :1712
    for (double sx : {-1.0, 1.0}) out.quad({{{sx * (hx + ov), E - ov * rise / hx, -hz - ov}, {sx * (hx + ov), E - ov * rise / hx, hz + ov}, {0, R + 0.05, hz + ov}, {0, R + 0.05, -hz - ov}}}, {sx * 0.6, 0.8, 0}, UVQ, roof, roofTag);  // :1713
  }
}

// wharf-shops.ts:1718 a low hipped roof over `ring` from `y`
inline void hipOver(MeshBuilder& out, const Ring& ring, double y, double rise, const Rgb& c, double tag, double ov, double k) {
  double cx = 0, cz = 0;  // :1719
  for (const P2& q : ring) { cx += q.x; cz += q.z; }
  cx /= ring.size(); cz /= ring.size();  // :1721
  const Ring eave = offsetRing(ring, ov);  // :1722
  Ring top;  // :1723
  for (const P2& q : ring) top.push_back({cx + (q.x - cx) * k, cz + (q.z - cz) * k});
  for (size_t i = 0; i < eave.size(); i++) {  // :1724
    const size_t j = (i + 1) % eave.size();
    const double mx = (eave[i].x + eave[j].x) / 2 - cx, mz = (eave[i].z + eave[j].z) / 2 - cz, ml = jsOr1(jsHypot({mx, mz}));  // :1726
    out.quad({{{eave[i].x, y, eave[i].z}, {eave[j].x, y, eave[j].z}, {top[j].x, y + rise, top[j].z}, {top[i].x, y + rise, top[i].z}}}, {(mx / ml) * 0.6, 0.8, (mz / ml) * 0.6}, UVQ, c, tag);  // :1727
  }
  capPolygon(out, top, y + rise, c, tag);  // :1729
}

// wharf-shops.ts:1219 THE BUENA VISTA
inline void buenaVista(MeshBuilder& out, const Fit& fit) {
  const Rgb SAGE{0.86, 0.89, 0.8}, DSAGE{0.62, 0.67, 0.58}, TRIMC{0.9, 0.9, 0.84}, RED{1.0, 0.18, 0.12};  // :1220
  const Rgb NEONB{0.3, 0.75, 1.0};  // :1221
  const Ring ring = towerRing(fit);  // :1222
  const double H = jsMax(12, jsMin(15, fit.height));  // :1223
  { TowerFace f; f.kind = FaceKind::punched; f.wall = DSAGE; f.glass = Rgb{0.24, 0.2, 0.15}; f.floor = 4.2; f.pitch = 4.4; f.solid = 0.32; f.material = "clapboard"; faceBand(out, ring, 0, 4.2, f); }  // :1224
  { TowerFace f; f.kind = FaceKind::bays; f.wall = SAGE; f.glass = DARKGL; f.floor = (H - 5) / 3; f.pitch = 4.4; TowerFace::Bay by; by.depth = 0.75; f.bay = by; f.material = "stucco"; faceBand(out, ring, 4.2, H - 0.8, f); }  // :1225
  { TowerFace f; f.kind = FaceKind::blank; f.wall = TRIMC; f.material = "stucco"; faceBand(out, offsetRing(ring, 0.25), H - 0.8, H, f); }  // :1226
  { TowerFace f; f.kind = FaceKind::blank; f.wall = TRIMC; f.material = "stucco"; faceBand(out, offsetRing(ring, 0.12), 4.0, 4.35, f); }  // :1227
  capPolygon(out, ring, H, {0.36, 0.34, 0.33}, CT);  // :1228
  for (int i = 0; i < (int)ring.size(); i++) {  // :1230
    const Edge e = edgeAt(ring, i);
    if (e.L < 4) continue;  // :1232
    slab(out, e, e.L / 2, 0.14, 3.35, e.L - 0.6, 0.05, 0.04, RED, EMIT);  // :1233
    slab(out, e, e.L / 2, 0.14, 3.47, e.L - 0.6, 0.04, 0.04, NEONB, EMIT);  // :1234
  }
  const Edge e = frontEdge(ring, facingFront(ring, 6));  // :1237
  const double hyde = e.tx > 0 ? 0 : e.L, dir = e.tx > 0 ? 1 : -1;  // :1238
  { SignSpec ss; ss.type = "flat"; ss.w = 3.0; ss.text = "COCKTAILS"; ss.h = 0.28; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.lit = "self"; signAt(out, e, hyde + dir * 6.5, 2.6, 0.06, ss); }  // sign :1238
  const V3 c = on(e, hyde, 0, 0);  // :1241
  const double ox = c[0] + e.nx * 1.3 - e.tx * dir * 0.2, oz = c[2] + e.nz * 1.3 - e.tz * dir * 0.2;  // :1242
  const double hd = e.heading + (dir > 0 ? M_PI / 2 : -M_PI / 2);  // :1243
  tube(out, {c[0], 5.4, c[2]}, {ox + e.nx * 0.8, 5.4, oz + e.nz * 0.8}, 0.05, 5, {0.2, 0.2, 0.2}, MT);  // :1244
  boxAlong(out, ox, 5.0, oz, 1.15, 0.85, 0.08, hd, {0.92, 0.9, 0.82}, MT);  // :1245
  for (const double sd : {1.0, -1.0}) {  // :1246
    const double h2 = hd + (sd > 0 ? 0 : M_PI), dx = jsSin(h2) * 0.1, dz = jsCos(h2) * 0.1;  // :1247
    { SignSpec ss; ss.type = "flat"; ss.w = 2.0; ss.text = "the"; ss.h = 0.32; ss.face = "script"; ss.colour = RED; ss.lit = "self"; sign(out, ss, signPoint(ox + dx, 5.5, oz + dz, h2)); }  // :1248
    { SignSpec ss; ss.type = "flat"; ss.w = 2.0; ss.text = "buena"; ss.h = 0.38; ss.face = "script"; ss.colour = RED; ss.lit = "self"; sign(out, ss, signPoint(ox + dx, 5.0, oz + dz, h2)); }  // :1249
    { SignSpec ss; ss.type = "flat"; ss.w = 2.0; ss.text = "vista"; ss.h = 0.38; ss.face = "script"; ss.colour = RED; ss.lit = "self"; sign(out, ss, signPoint(ox + dx, 4.5, oz + dz, h2)); }  // :1250
  }
}

// wharf-shops.ts:1263 CASTAGNOLA'S
inline void castagnolas(MeshBuilder& out, const Fit& fit) {
  const Rgb BRICK{0.62, 0.27, 0.19}, TEAL{0.15, 0.38, 0.38}, TILE{0.74, 0.34, 0.22}, CREAM{0.92, 0.9, 0.84};  // :1264
  const Rgb GREEN{0.12, 0.5, 0.25}, RBLUE{0.2, 0.32, 0.72}, RED{0.82, 0.16, 0.12};  // :1265
  (void)GREEN;
  const Ring ring = towerRing(fit);  // :1266
  const Edge e = frontEdge(ring, facingFront(ring, 8));
  const double L = e.L;  // :1267
  const double F = 3.7;  // :1268
  { const std::vector<int> off = offFront(ring, e); TowerFace f; f.kind = FaceKind::punched; f.wall = WHITE; f.glass = DARKGL; f.floor = F; f.pitch = 2.4; f.solid = 0.35; f.material = "clapboard"; faceBand(out, ring, 0, F, f, &off); }  // :1270
  slab(out, e, L / 2, 0.15, 2.75, L + 0.3, F - 2.75, 0.3, BRICK, BT);  // :1271
  for (double s : {0.0, L}) {  // :1272
    const Edge side = edgeToward(ring, e.tx * (s != 0 ? 1 : -1), e.tz * (s != 0 ? 1 : -1), 2);  // :1273
    const bool near = jsHypot({side.a.x - (e.a.x + e.tx * s), side.a.z - (e.a.z + e.tz * s)}) < jsHypot({side.b.x - (e.a.x + e.tx * s), side.b.z - (e.a.z + e.tz * s)});  // :1274
    slab(out, side, near ? 1.5 : side.L - 1.5, 0.15, 0, 3.0, F, 0.3, BRICK, BT);  // :1275
  }
  const int n = 4;  // :1278
  const double bw = (L - 1) / n;
  struct CShop { const char* t; Rgb c; };
  static const CShop shops[4] = {{"SOUVENIRS", {0.98, 0.82, 0.2}}, {"SWEATSHIRTS \xC2\xB7"" T-SHIRTS", {0.95, 0.95, 0.95}}, {"CHOCOLATE \xC2\xB7"" CANDY", {0.95, 0.55, 0.75}}, {"SF GIFTS", {0.6, 0.85, 0.98}}};  // :1281
  std::vector<std::array<double, 4>> holes;  // :1282
  for (int k = 0; k < n; k++) holes.push_back({0.5 + bw * (k + 0.5), bw - 1.0, 2.75, 0});
  openWall(out, e, 0, F, holes, BRICK, BT);
  for (int k = 0; k < n; k++) {  // :1283
    const double u = 0.5 + bw * (k + 0.5);  // :1284
    { OpenSpec s; s.kind = "goods"; s.seed = k * 2 + 1; s.depth = 2.6; openFront(out, e, u, bw - 1.0, 0, 2.75, s); }  // :1285
    for (double sd : {-1.0, 1.0}) slab(out, e, u + sd * (bw / 2 - 0.25), 0.15, 0, 0.5, 2.8, 0.3, BRICK, BT);  // :1286
    slab(out, e, u, 0.32, 0, bw - 1.0, 0.15, 0.05, {0.3, 0.3, 0.3}, MT);  // :1287
    for (int a = 0; a <= 8; a++) {  // :1289
      const double t = (a / 8.0) * M_PI;  // :1290
      slab(out, e, u - jsCos(t) * (bw - 0.8) / 2, 0.32, 2.75 + jsSin(t) * 0.45, 0.4, 0.2, 0.06, {0.5, 0.2, 0.14}, BT);  // :1291
    }
    if (k != 1) {  // :1293
  { SignSpec ss; ss.type = "flat"; ss.text = shops[k].t; ss.h = 0.22; ss.w = bw - 1.9; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = shops[k].c; ss.lit = "self"; signAt(out, e, u, 2.81, 0.38, ss); }  // sign :1294
      slab(out, e, u, 0.34, 2.6, bw - 1.6, 0.42, 0.04, {0.15, 0.15, 0.17}, MT);  // :1294
    }
  }
  for (int k = 0; k <= n; k++) slab(out, e, 0.5 + bw * k, 0.4, 0, 0.55, 3.3, 0.25, RBLUE, MT);  // :1299
  const double du = 0.5 + bw * 1.5, bwid = jsMin(5.2, bw - 0.4);  // :1301
  slab(out, e, du, 0.45, 2.45, bwid, 0.9, 0.08, GREEN, MT);  // :1302
  for (int a = 0; a < 8; a++) {  // :1303
    const double t0 = (a / 8.0) * M_PI, t1 = ((a + 1) / 8.0) * M_PI;  // :1304
    out.quad({{on(e, du, 3.35, 0.49), on(e, du - jsCos(t0) * bwid / 2, 3.35 + jsSin(t0) * 0.35, 0.49), on(e, du - jsCos(t1) * bwid / 2, 3.35 + jsSin(t1) * 0.35, 0.49), on(e, du, 3.35, 0.49)}}, {e.nx, 0, e.nz}, UVQ, GREEN, MT);  // :1305
  }
  slab(out, e, du, 0.5, 2.45, bwid, 0.24, 0.05, RED, MT);  // :1307
  { SignSpec ss; ss.type = "flat"; ss.text = "Since 1916"; ss.h = 0.15; ss.w = 1.6; ss.face = "script"; ss.colour = Rgb{1, 0.95, 0.8}; ss.lit = "front"; signAt(out, e, du, 3.45, 0.55, ss); }  // sign :1306
  { SignSpec ss; ss.type = "flat"; ss.text = "CASTAGNOLA'S"; ss.h = 0.36; ss.w = bwid - 0.4; ss.face = "roman"; ss.weight = "bold"; ss.colour = Rgb{1, 0.95, 0.8}; ss.lit = "front"; signAt(out, e, du, 3.0, 0.55, ss); }  // sign :1307
  { SignSpec ss; ss.type = "flat"; ss.text = "STEAK \xC2\xB7"" SEAFOOD \xC2\xB7"" COCKTAILS"; ss.h = 0.13; ss.w = bwid - 0.5; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{1, 0.9, 0.5}; ss.lit = "front"; signAt(out, e, du, 2.57, 0.57, ss); }  // sign :1308
  const Ring deck = offsetRing(ring, 0.05);  // :1312
  capPolygon(out, deck, F + 0.02, {0.5, 0.44, 0.38}, WT);  // :1313
  { TowerFace f; f.kind = FaceKind::blank; f.wall = TEAL; f.material = "clapboard"; faceBand(out, offsetRing(ring, 0.32), F - 0.15, F + 0.3, f); }  // :1314
  for (int i = 0; i < (int)ring.size(); i++) {  // :1315
    const Edge q = edgeAt(ring, i);
    if (q.L < 1) continue;  // :1317
    slab(out, q, q.L / 2, 0.3, F + 1.15, q.L, 0.08, 0.1, TEAL, MT);  // :1318
    for (double u = 0.2; u < q.L; u += 0.3) slab(out, q, u, 0.3, F + 0.3, 0.04, 0.85, 0.04, TEAL, MT);  // :1319
  }
  const Ring room = offsetRing(ring, -2.0);  // :1322
  { TowerFace f; f.kind = FaceKind::curtain; f.wall = WHITE; f.glass = DARKGL; f.pitch = 2.0; f.material = "clapboard"; faceBand(out, room, F, 6.6, f); }  // :1323
  for (int i = 0; i < (int)room.size(); i++) {  // :1324
    const Edge q = edgeAt(room, i);
    if (q.L < 2) continue;  // :1326
    const double m = jsMax(4, jsRound(q.L / 0.45));  // :1327
    for (int k = 0; k < (int)m; k++) {  // :1328
      const double u0 = (q.L * k) / m, u1 = (q.L * (k + 1)) / m;  // :1329
      out.quad({{on(q, u0, 6.55, 0.02), on(q, u1, 6.55, 0.02), on(q, u1, 6.1, 0.75), on(q, u0, 6.1, 0.75)}}, {q.nx * 0.6, 0.8, q.nz * 0.6}, UVQ, k % 2 ? WHITE : Rgb{0.1, 0.42, 0.28}, WT);  // :1330
    }
  }
  const Ring eave = offsetRing(ring, -0.7);  // :1333
  for (int i = 0; i < (int)eave.size(); i++) {  // :1334
    const int j = (i + 1) % (int)eave.size();
    const P2 a = eave[i], b = eave[j], c = room[j], d = room[i];  // :1336
    const double mx = (a.x + b.x) / 2 - (c.x + d.x) / 2, mz = (a.z + b.z) / 2 - (c.z + d.z) / 2, ml = jsOr1(jsHypot({mx, mz}));  // :1337
    const Edge q = edgeAt(room, i);  // :1339
    if (q.L > 9) {  // :1340
      for (const auto& s01 : std::array<std::array<double, 2>, 2>{{{0, 0.18}, {0.82, 1}}}) {  // :1341
        const double s0 = s01[0], s1 = s01[1];
        const P2 A{a.x + (b.x - a.x) * s0, a.z + (b.z - a.z) * s0}, B{a.x + (b.x - a.x) * s1, a.z + (b.z - a.z) * s1};  // :1342
        const P2 C{d.x + (c.x - d.x) * s1, d.z + (c.z - d.z) * s1}, D{d.x + (c.x - d.x) * s0, d.z + (c.z - d.z) * s0};  // :1343
        out.quad({{{A.x, 6.3, A.z}, {B.x, 6.3, B.z}, {C.x, 7.1, C.z}, {D.x, 7.1, D.z}}}, {(mx / ml) * 0.6, 0.8, (mz / ml) * 0.6}, UVQ, TILE, TT);  // :1344
      }
    } else out.quad({{{a.x, 6.3, a.z}, {b.x, 6.3, b.z}, {c.x, 7.1, c.z}, {d.x, 7.1, d.z}}}, {(mx / ml) * 0.6, 0.8, (mz / ml) * 0.6}, UVQ, TILE, TT);  // :1346
  }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = CREAM; f.material = "clapboard"; faceBand(out, room, 6.6, 8.4, f); }  // :1349
  capPolygon(out, room, 8.4, {0.4, 0.4, 0.4}, CT);  // :1350
  for (int i = 0; i < (int)room.size(); i++) {  // :1352
    const Edge q = edgeAt(room, i);  // :1353
    if (q.L < 8) continue;  // :1354
    SignSpec ss; ss.type = "flat"; ss.text = "CASTAGNOLA'S"; ss.h = 0.8; ss.w = q.L * 0.8; ss.face = "didone"; ss.weight = "bold"; ss.colour = Rgb{0.2, 0.2, 0.22}; ss.lit = "front"; signAt(out, q, q.L / 2, 7.6, 0.06, ss);  // :1355
  }
}

// wharf-shops.ts:1362 LONGSHOREMEN'S HALL
inline void longshoremensHall(MeshBuilder& out, const Fit& fit) {
  const Rgb BUFF{0.7, 0.64, 0.5}, BRONZE{0.3, 0.27, 0.25}, BATTEN{0.21, 0.19, 0.18}, TEAL{0.24, 0.48, 0.48};  // :1363
  const Rgb CON{0.76, 0.73, 0.66};  // :1364
  const Ring ring = towerRing(fit);  // :1365
  const double B = 3.4, H = 14;  // :1366
  { TowerFace f; f.kind = FaceKind::blank; f.wall = BUFF; f.material = "concrete"; faceBand(out, ring, 0, B, f); }  // :1367
  double cx = 0, cz = 0;  // :1368
  for (const P2& q : ring) { cx += q.x; cz += q.z; }
  cx /= ring.size(); cz /= ring.size();  // :1370
  const Ring base = offsetRing(ring, 0.6);  // :1372
  Ring top;  // :1373
  for (const P2& q : ring) top.push_back({cx + (q.x - cx) * 0.55, cz + (q.z - cz) * 0.55});
  for (size_t i = 0; i < base.size(); i++) {  // :1374
    const size_t j = (i + 1) % base.size();
    const P2 a = base[i], b = base[j], c = top[j], d = top[i];  // :1376
    const double mx = (a.x + b.x) / 2 - cx, mz = (a.z + b.z) / 2 - cz, ml = jsOr1(jsHypot({mx, mz}));  // :1377
    const V3 n{(mx / ml) * 0.8, 0.6, (mz / ml) * 0.8};  // :1378
    out.quad({{{a.x, B, a.z}, {b.x, B, b.z}, {c.x, H, c.z}, {d.x, H, d.z}}}, n, UVQ, BRONZE, MT);  // :1379
    const double L = jsHypot({b.x - a.x, b.z - a.z});  // :1381
    const double k = jsMax(2, jsRound(L / 9));  // :1382
    auto lift = [&](const V3& p) -> V3 { return {p[0] + n[0] * 0.08, p[1] + n[1] * 0.08, p[2] + n[2] * 0.08}; };  // :1383
    auto at = [&](double t, double h) -> V3 {  // :1384
      const P2 lo{a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t}, hi{d.x + (c.x - d.x) * t, d.z + (c.z - d.z) * t};  // :1385
      const double f = (h - B) / (H - B);  // :1386
      return lift({lo.x + (hi.x - lo.x) * f, h, lo.z + (hi.z - lo.z) * f});  // :1387
    };
    const double mid = B + (H - B) * 0.55;  // :1389
    for (int m = 0; m < (int)k; m++) {  // :1390
      const double t0 = m / k, t1 = (m + 0.5) / k, t2 = (m + 1) / k;  // :1391
      tube(out, at(t0, B + 0.2), at(t1, mid), 0.1, 4, BATTEN, MT);  // :1392
      tube(out, at(t1, mid), at(t2, B + 0.2), 0.1, 4, BATTEN, MT);  // :1393
      tube(out, at(t0, mid), at(t1, H - 0.3), 0.08, 4, BATTEN, MT);  // :1394
      tube(out, at(t1, H - 0.3), at(t2, mid), 0.08, 4, BATTEN, MT);  // :1395
    }
    tube(out, at(0, mid), at(1, mid), 0.08, 4, BATTEN, MT);  // :1397
    tube(out, {a.x, B, a.z}, {d.x, H, d.z}, 0.18, 5, BATTEN, MT);  // :1399
    const double ox = (ring[i].x - cx), oz = (ring[i].z - cz), ol = jsOr1(jsHypot({ox, oz}));  // :1401
    tube(out, {ring[i].x + (ox / ol) * 0.4, B + 1.2, ring[i].z + (oz / ol) * 0.4}, {ring[i].x + (ox / ol) * 3.2, 0, ring[i].z + (oz / ol) * 3.2}, 0.45, 4, CON, CT);  // :1402
  }
  capPolygon(out, top, H, BRONZE, MT);  // :1404
  const Edge e = frontEdge(ring, facingFront(ring, 10));  // :1406
  const double u = e.L / 2;  // :1407
  slab(out, e, u, 1.6, 2.6, jsMin(18, e.L * 0.6), 0.22, 3.2, CON, CT);  // :1408
  for (double d : {-0.22, 0.22}) slab(out, e, u + d * e.L, 0.1, B - 0.6, 0.5, 0.6, 0.2, TEAL, MT);  // :1409
  slab(out, e, u, 0.05, 0, jsMin(14, e.L * 0.45), 2.5, 0.05, {0.92, 0.9, 0.85}, CT);  // :1410
  for (double d : {-0.12, 0.12}) slab(out, e, u + d * e.L, 0.1, 0, 0.3, 2.6, 0.2, TEAL, MT);  // :1411
  slab(out, e, u + e.L * 0.17, 0.08, 0.3, 2.4, 2.0, 0.04, DARKGL, GT);  // :1412
  slab(out, e, u - e.L * 0.2, 0.1, 0.2, 1.4, 2.0, 0.08, {0.12, 0.2, 0.55}, MT);  // :1413
  { SignSpec ss; ss.type = "flat"; ss.w = 1.2; ss.text = "ILWU"; ss.h = 0.2; ss.face = "grotesque"; ss.weight = "bold"; ss.italic = true; ss.colour = Rgb{0.12, 0.2, 0.55}; ss.panel = Rgb{1, 1, 1}; ss.lit = "front"; signAt(out, e, u - e.L * 0.2, 1.95, 0.16, ss); }  // sign :1414
}

// wharf-shops.ts:1424 CIOPPINO'S
inline void cioppinos(MeshBuilder& out, const Fit& fit) {
  const Rgb YEL{0.84, 0.64, 0.27}, GREEN{0.1, 0.42, 0.26}, RED{0.82, 0.12, 0.1}, CREAM{0.96, 0.92, 0.8};  // :1425
  const Ring ring = towerRing(fit);  // :1426
  const double H = 5.2;  // :1427
  auto openEdge = [&](int i) -> bool { const Edge q = edgeAt(ring, i); return q.L >= 6 && std::floor(q.L / 4.2) <= 8; };  // :1430
  { std::vector<int> ed; for (int i = 0; i < (int)ring.size(); i++) if (!openEdge(i)) ed.push_back(i);
    TowerFace f; f.kind = FaceKind::punched; f.wall = YEL; f.glass = Rgb{0.18, 0.15, 0.12}; f.floor = H - 0.5; f.pitch = 3.6; f.solid = 0.38; f.material = "stucco"; faceBand(out, ring, 0, H - 0.5, f, &ed); }  // :1431
  for (int i = 0; i < (int)ring.size(); i++) {  // :1432
    if (!openEdge(i)) continue;
    const Edge q = edgeAt(ring, i);
    const double n = jsMax(1, std::floor(q.L / 4.2)), w = q.L / n;  // :1434
    std::vector<std::array<double, 4>> holes;  // :1435
    for (int m = 0; m < (int)n; m++) holes.push_back({w * (m + 0.5), jsMin(2.6, w - 1.4), 1.9, 0.8});
    openWall(out, q, 0, H - 0.5, holes, YEL, ST);
    for (int m = 0; m < (int)n; m++) { OpenSpec s; s.kind = "dining"; s.seed = m; s.depth = 2.4; s.cloth = CREAM; s.seat = GREEN; s.back = Rgb{0.74, 0.58, 0.4}; openFront(out, q, w * (m + 0.5), jsMin(2.6, w - 1.4), 0, 2.7, s); }  // :1436
  }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = Rgb{0.42, 0.5, 0.36}; f.material = "stucco"; faceBand(out, offsetRing(ring, 0.15), H - 0.5, H, f); }  // :1438
  capPolygon(out, offsetRing(ring, 0.15), H, {0.42, 0.42, 0.42}, CT);  // :1439
  static const char* const words[4] = {"RESTAURANT \xC2\xB7"" BAR", "SEAFOOD", "PASTA", "PIZZA"};  // :1440
  auto flagAwning = [&](const Edge& e, double u, double w, const char* word) {  // :1442
    const double y = 3.0, d = 1.3;  // :1443
    const V3 a = on(e, u - w / 2, y + 0.9, 0.05), b = on(e, u + w / 2, y + 0.9, 0.05), a2 = on(e, u - w / 2, y, d), b2 = on(e, u + w / 2, y, d);  // :1444
    const Rgb cols[7] = {GREEN, CREAM, RED, CREAM, GREEN, CREAM, RED};  // :1445
    for (int k = 0; k < 7; k++) {  // :1446
      const double t0 = k / 7.0, t1 = (k + 1) / 7.0;  // :1447
      auto Lp = [&](const V3& p, const V3& q, double t) -> V3 { return {p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t, p[2] + (q[2] - p[2]) * t}; };  // :1448
      out.quad({{Lp(a, b, t0), Lp(a, b, t1), Lp(a2, b2, t1), Lp(a2, b2, t0)}}, {e.nx * 0.6, 0.8, e.nz * 0.6}, UVQ, cols[k], WT);  // :1449
    }
    slab(out, e, u, d, y - 0.4, w, 0.4, 0.04, GREEN, WT);  // :1451
  { SignSpec ss; ss.type = "flat"; ss.text = word; ss.h = 0.18; ss.w = w * 0.8; ss.face = "roman"; ss.weight = "bold"; ss.colour = CREAM; ss.lit = "front"; signAt(out, e, u, y - 0.2, d + 0.03, ss); }  // sign :1452
  { SignSpec ss; ss.type = "flat"; ss.w = w * 0.45; ss.text = "CIOPPINO'S"; ss.h = 0.2; ss.face = "roman"; ss.weight = "bold"; ss.colour = CREAM; ss.panel = GREEN; ss.lit = "front"; signAt(out, e, u, y + 0.45, (0.05 + d) / 2 + 0.25, ss); }  // sign :1453
    const V3 lamp = on(e, u, H - 0.6, 0.1), arm = on(e, u, H - 0.6, 0.7);  // :1454
    tube(out, lamp, arm, 0.03, 4, {0.15, 0.15, 0.15}, MT);  // :1455
    box(out, arm[0], arm[1] - 0.12, arm[2], 0.14, 0.08, 0.14, WARM, EMIT);  // :1456
  };
  int kw = 0;  // :1458
  for (int i = 0; i < (int)ring.size(); i++) {  // :1459
    const Edge e = edgeAt(ring, i);
    if (e.L < 6) continue;  // :1461
    const double n = jsMax(1, std::floor(e.L / 4.2)), w = e.L / n;  // :1462
    for (int m = 0; m < (int)n; m++) flagAwning(e, w * (m + 0.5), w - 0.5, words[kw++ % 4]);  // :1463
  }
  const Edge e = frontEdge(ring, facingFront(ring, 6));  // :1466
  const double cu = e.tx > 0 ? e.L - 1.4 : 1.4;  // :1467
  slab(out, e, cu, 0.25, 2.6, 2.8, 4.4, 0.5, CREAM, ST);  // :1468
  { SignSpec ss; ss.type = "flat"; ss.text = "CIOPPINO'S"; ss.h = 0.42; ss.w = 2.5; ss.face = "roman"; ss.weight = "bold"; ss.colour = RED; ss.lit = "self"; signAt(out, e, cu, 6.4, 0.53, ss); }  // sign :1469
  { SignSpec ss; ss.type = "flat"; ss.text = "RESTAURANT"; ss.h = 0.28; ss.w = 2.3; ss.face = "roman"; ss.weight = "bold"; ss.colour = Rgb{0.92, 0.38, 0.2}; ss.lit = "self"; signAt(out, e, cu, 5.75, 0.53, ss); }  // sign :1470
  { SignSpec ss; ss.type = "flat"; ss.w = 2.3; ss.text = "BAR"; ss.h = 0.34; ss.face = "roman"; ss.weight = "bold"; ss.colour = Rgb{0.92, 0.38, 0.2}; ss.lit = "self"; signAt(out, e, cu, 4.6, 0.53, ss); }  // sign :1471
}

// wharf-shops.ts:1481 THE HARD ROCK CAFE's frontage
inline void hardRockFront(MeshBuilder& out, const Fit&) {
  const Rgb MAROON{0.2, 0.08, 0.08}, RED{1.0, 0.14, 0.1}, BLUE{0.12, 0.32, 0.7};  // :1482
  const double W = 20;
  box(out, 0, 2.1, 0.06, W / 2, 2.1, 0.06, MAROON, WT);  // :1483
  box(out, 0, 2.05, 0.14, W / 2 - 0.6, 1.05, 0.02, {0.2, 0.16, 0.12}, GT);  // :1484
  for (double x = -W / 2 + 0.6; x <= W / 2 - 0.5; x += 2.4) box(out, x, 2.05, 0.17, 0.06, 1.05, 0.03, WHITE, WT);  // :1485
  box(out, 0, 3.35, 0.18, W / 2, 0.05, 0.04, WHITE, WT);  // :1486
  { SignSpec ss; ss.type = "flat"; ss.w = 8.5; ss.text = "Hard Rock Cafe"; ss.h = 0.6; ss.face = "script"; ss.colour = RED; ss.lit = "self"; sign(out, ss, signPoint(-3.5, 3.8, 0.16, 0)); }  // sign :1487
  for (int k = 0; k < 16; k++) {  // :1488
    const double a0 = (k / 16.0) * M_PI * 2, a1 = ((k + 1) / 16.0) * M_PI * 2;  // :1489
    out.quad({{{5, 3.8, 0.15}, {5 + jsCos(a0) * 0.75, 3.8 + jsSin(a0) * 0.75, 0.15}, {5 + jsCos(a1) * 0.75, 3.8 + jsSin(a1) * 0.75, 0.15}, {5, 3.8, 0.15}}},
             {0, 0, 1}, UVQ, {0.85, 0.72, 0.4}, MT);  // :1490
  }
  { SignSpec ss; ss.type = "flat"; ss.w = 1.4; ss.text = "Hard Rock"; ss.h = 0.22; ss.face = "script"; ss.colour = RED; ss.lit = "self"; sign(out, ss, signPoint(5, 3.8, 0.18, 0)); }  // sign :1493
  for (double x : {-6.0, 6.0}) {  // :1494
    box(out, x, 8.0, -0.3, 2.7, 0.8, 0.1, WHITE, MT);  // :1495
    box(out, x, 8.0, -0.18, 2.55, 0.7, 0.03, BLUE, MT);  // :1496
  { SignSpec ss; ss.type = "flat"; ss.w = 5.0; ss.text = "PIER 39"; ss.h = 0.95; ss.face = "didone"; ss.weight = "bold"; ss.colour = Rgb{0.98, 0.98, 0.96}; ss.lit = "front"; sign(out, ss, signPoint(x, 8.0, -0.13, 0)); }  // sign :1497
    box(out, x, 6.6, -0.4, 0.09, 0.65, 0.09, {0.3, 0.3, 0.3}, MT);  // :1498
  }
  for (double x : {-7.0, -2.5, 2.5, 7.0}) {  // :1500
    tube(out, {x, 0, 3.2}, {x, 2.5, 3.2}, 0.04, 4, {0.2, 0.2, 0.2}, MT);  // :1501
    for (int k = 0; k < 8; k++) {  // :1502
      const double a0 = (k / 8.0) * M_PI * 2, a1 = ((k + 1) / 8.0) * M_PI * 2;  // :1503
      out.quad({{{x, 2.75, 3.2}, {x + jsCos(a0) * 1.4, 2.25, 3.2 + jsSin(a0) * 1.4}, {x + jsCos(a1) * 1.4, 2.25, 3.2 + jsSin(a1) * 1.4}, {x, 2.75, 3.2}}}, {0, 1, 0}, UVQ, {0.7, 0.12, 0.12}, WT);  // :1504
    }
  }
}

// wharf-shops.ts:1516 SALT WATER PUMPING STATION No. 2
inline void pumpingStation2(MeshBuilder& out, const Fit& fit) {
  const Rgb WALL{0.92, 0.91, 0.87}, TILE{0.62, 0.28, 0.2}, CON{0.74, 0.73, 0.7}, FRAME{0.95, 0.95, 0.93};  // :1517
  const double hx = fit.hx, hz = fit.hz, H = 8.4;  // :1518
  box(out, 0, H / 2, 0, hx, H / 2, hz, WALL, ST);  // :1519
  capPolygon(out, {{-hx, -hz}, {hx, -hz}, {hx, hz}, {-hx, hz}}, H, {0.5, 0.5, 0.5}, CT);  // :1520
  struct Face { double c[2], t[2], n[2]; double L; bool door; };  // :1522
  const Face faces[4] = {
    {{0, -hz}, {1, 0}, {0, -1}, hx * 2, hx < hz},
    {{0, hz}, {-1, 0}, {0, 1}, hx * 2, false},
    {{hx, 0}, {0, 1}, {1, 0}, hz * 2, hz <= hx},
    {{-hx, 0}, {0, -1}, {-1, 0}, hz * 2, false},
  };
  for (const Face& f : faces) {  // :1528
    auto P = [&](double u, double y, double o) -> V3 { return {f.c[0] + f.t[0] * u + f.n[0] * o, y, f.c[1] + f.t[1] * u + f.n[1] * o}; };  // :1529
    const double hd = jsAtan2(f.n[0], f.n[1]);  // :1530
    const double n = jsMax(3, std::floor((f.L - 4) / 3.4)), sp = (f.L - 4) / n;  // :1531
    for (int k = 0; k < (int)n; k++) {  // :1532
      const double u = -f.L / 2 + 2 + sp * (k + 0.5);  // :1533
      if (f.door && k == (int)std::floor(n / 2)) {  // :1534
        const V3 d = P(u, 1.3, 0.04);  // :1535
        boxAlong(out, d[0], d[1], d[2], 0.9, 1.3, 0.04, hd, {0.82, 0.8, 0.74}, WT);  // :1536
        const V3 c = P(u, 2.9, 0.06);  // :1537
        boxAlong(out, c[0], c[1], c[2], 1.1, 0.12, 0.12, hd, FRAME, ST);  // :1538
        continue;  // :1539
      }
      const double w = jsMin(1.5, sp * 0.6);  // :1541
      const V3 g = P(u, 3.2, 0.04);  // :1543
      boxAlong(out, g[0], g[1], g[2], w / 2, 2.6, 0.03, hd, DARKGL, GT);  // :1544
      for (double yy : {1.4, 2.6, 3.8, 5.0}) { const V3 q = P(u, yy, 0.07); boxAlong(out, q[0], q[1], q[2], w / 2, 0.04, 0.02, hd, FRAME, WT); }  // :1545
      for (double uu : {-w / 4, w / 4}) { const V3 q = P(u + uu, 3.2, 0.07); boxAlong(out, q[0], q[1], q[2], 0.03, 2.6, 0.02, hd, FRAME, WT); }  // :1546
      for (int a = 0; a < 6; a++) {  // :1547
        const double t0 = (a / 6.0) * M_PI, t1 = ((a + 1) / 6.0) * M_PI;  // :1548
        out.quad({{P(u, 5.8, 0.05), P(u - jsCos(t0) * w / 2, 5.8 + jsSin(t0) * w / 2, 0.05), P(u - jsCos(t1) * w / 2, 5.8 + jsSin(t1) * w / 2, 0.05), P(u, 5.8, 0.05)}},
                 {f.n[0], 0, f.n[1]}, UVQ, DARKGL, GT);  // :1549
      }
    }
    const double r = f.L / 2 - 1.6;  // :1554
    out.quad({{P(-r, 7.1, 0.05), P(r, 7.1, 0.05), P(r, 6.6, 1.3), P(-r, 6.6, 1.3)}}, {f.n[0] * 0.5, 0.85, f.n[1] * 0.5}, UVQ, TILE, surfaceTag("tile"));  // :1555
    for (double u = -r + 0.4; u <= r; u += 1.6) { const V3 q = P(u, 6.55, 0.6); boxAlong(out, q[0], q[1], q[2], 0.08, 0.25, 0.6, hd, FRAME, ST); }  // :1556
    for (double u = -f.L / 2 + 0.8; u < f.L / 2 - 0.4; u += 2.6) { const V3 q = P(u, H + 0.4, 0.0); boxAlong(out, q[0], q[1], q[2], 0.45, 0.4, 0.2, hd, WALL, ST); }  // :1558
  }
  const double cx = hx - 2.2, cz = hz - 2.2;  // :1562
  box(out, cx, (H + 2.2) / 2, cz, 2.3, (H + 2.2) / 2, 2.3, WALL, ST);  // :1563
  for (const auto& o : std::array<std::array<double, 2>, 4>{{{-1.7, -2.35}, {1.7, -2.35}, {-2.35, -1.7}, {-2.35, 1.7}}}) box(out, cx + o[0], H + 2.6, cz + o[1], 0.4, 0.4, 0.4, WALL, ST);  // :1564
  prism(out, cx, cz, H, H + 21, 1.0, 16, CON, CT);  // :1565
  prism(out, cx, cz, H + 21, H + 21.4, 1.08, 16, {0.66, 0.65, 0.62}, CT);  // :1566
}

// wharf-shops.ts:1576 THE AQUATIC PARK BOATHOUSES
inline void boathouse(MeshBuilder& out, const Fit& fit, const std::string& name, const std::string& sub = "") {
  const Rgb BLUE{0.13, 0.3, 0.6}, ROOF{0.36, 0.37, 0.39};  // :1578
  const Ring ring = towerRing(fit);  // :1579
  const double H = 7.2;  // :1580
  { TowerFace f; f.kind = FaceKind::punched; f.wall = WHITE; f.glass = DARKGL; f.floor = 3.4; f.pitch = 3.2; f.solid = 0.55; f.material = "clapboard"; faceBand(out, ring, 0, 3.4, f); }  // :1581
  { TowerFace f; f.kind = FaceKind::blank; f.wall = BLUE; f.material = "clapboard"; faceBand(out, offsetRing(ring, 0.05), 3.3, 3.5, f); }  // :1582
  { TowerFace f; f.kind = FaceKind::bands; f.wall = WHITE; f.glass = DARKGL; f.floor = H - 3.5; f.solid = 0.45; f.material = "clapboard"; faceBand(out, ring, 3.5, H, f); }  // :1583
  { TowerFace f; f.kind = FaceKind::blank; f.wall = BLUE; f.material = "clapboard"; faceBand(out, offsetRing(ring, 0.05), H - 0.25, H, f); }  // :1584
  double cx = 0, cz = 0;  // :1586
  for (const P2& q : ring) { cx += q.x; cz += q.z; }
  cx /= ring.size(); cz /= ring.size();  // :1588
  const Ring eave = offsetRing(ring, 0.5);  // :1589
  Ring top;  // :1590
  for (const P2& q : ring) top.push_back({cx + (q.x - cx) * 0.25, cz + (q.z - cz) * 0.25});
  const double RISE = jsMin(3.2, jsMin(fit.hx, fit.hz) * 0.45);  // :1591
  for (size_t i = 0; i < eave.size(); i++) {  // :1592
    const size_t j = (i + 1) % eave.size();
    const double mx = (eave[i].x + eave[j].x) / 2 - cx, mz = (eave[i].z + eave[j].z) / 2 - cz, ml = jsOr1(jsHypot({mx, mz}));  // :1594
    out.quad({{{eave[i].x, H, eave[i].z}, {eave[j].x, H, eave[j].z}, {top[j].x, H + RISE, top[j].z}, {top[i].x, H + RISE, top[i].z}}},
             {(mx / ml) * 0.7, 0.7, (mz / ml) * 0.7}, UVQ, ROOF, TT);  // :1595
  }
  capPolygon(out, top, H + RISE, ROOF, TT);  // :1598
  const double Y = H + RISE;  // :1600
  prism(out, cx, cz, Y, Y + 1.6, 1.3, 8, WHITE, WT);  // :1601
  prism(out, cx, cz, Y + 0.5, Y + 1.4, 1.33, 8, DARKGL, GT);  // :1602
  prism(out, cx, cz, Y + 1.6, Y + 1.8, 1.55, 8, BLUE, WT);  // :1603
  for (int k = 0; k < 8; k++) {  // :1604
    const double a0 = (k / 8.0) * M_PI * 2, a1 = ((k + 1) / 8.0) * M_PI * 2;  // :1605
    out.quad({{{cx + jsCos(a0) * 1.6, Y + 1.8, cz + jsSin(a0) * 1.6}, {cx + jsCos(a1) * 1.6, Y + 1.8, cz + jsSin(a1) * 1.6},
               {cx, Y + 2.9, cz}, {cx, Y + 2.9, cz}}}, {jsCos((a0 + a1) / 2) * 0.7, 0.7, jsSin((a0 + a1) / 2) * 0.7}, UVQ, ROOF, TT);  // :1606
  }
  tube(out, {cx, Y + 2.9, cz}, {cx, Y + 3.8, cz}, 0.03, 4, {0.15, 0.15, 0.15}, MT);  // :1609
  box(out, cx + 0.25, Y + 3.6, cz, 0.3, 0.03, 0.02, {0.15, 0.15, 0.15}, MT);  // :1610
  const Edge e = frontEdge(ring, facingFront(ring, 6));  // :1612
  slab(out, e, e.L / 2, 1.0, 3.3, e.L - 1, 0.2, 2.0, {0.55, 0.47, 0.38}, WT);  // :1613
  for (double u = 0.6; u <= e.L - 0.5; u += 2.4) slab(out, e, u, 1.9, 0, 0.16, 3.3, 0.16, WHITE, WT);  // :1614
  slab(out, e, e.L / 2, 1.95, 4.4, e.L - 1, 0.08, 0.1, BLUE, WT);  // :1615
  for (double u = 0.6; u <= e.L - 0.5; u += 0.4) slab(out, e, u, 1.95, 3.5, 0.05, 0.9, 0.05, WHITE, WT);  // :1616
  slab(out, e, e.L / 2, 0.08, 2.35, jsMin(5, e.L * 0.6), 0.55, 0.06, WHITE, WT);  // :1617
  { SignSpec ss; ss.type = "flat"; ss.w = jsMin(5, e.L * 0.6) - 0.4; ss.text = name; ss.h = 0.3; ss.face = !sub.empty() ? "script" : "grotesque"; ss.weight = "bold"; ss.colour = BLUE; ss.lit = "front"; signAt(out, e, e.L / 2, 2.62, 0.13, ss); }  // sign :1618
  if (!sub.empty()) { SignSpec ss; ss.type = "flat"; ss.w = jsMin(5, e.L * 0.6) - 0.4; ss.text = sub; ss.h = 0.18; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = BLUE; ss.lit = "front"; signAt(out, e, e.L / 2, 2.25, 0.13, ss); }  // sign :1619
  for (double d : {-1.0, 1.0}) {  // :1621
    slab(out, e, e.L / 2 + d * 1.4, 0.04, 0, 2.4, 2.1, 0.06, WHITE, WT);  // :1622
    slab(out, e, e.L / 2 + d * 1.4, 0.09, 0.05, 2.4, 0.08, 0.04, BLUE, WT);  // :1623
    slab(out, e, e.L / 2 + d * 1.4, 0.09, 2.05, 2.4, 0.08, 0.04, BLUE, WT);  // :1624
  }
}

// wharf-shops.ts:1740 CAPURRO'S
inline void capurros(MeshBuilder& out, const Fit& fit) {
  const Rgb RED{0.66, 0.11, 0.1}, CREAM{0.95, 0.88, 0.62}, YEL{0.98, 0.82, 0.18}, BLUE{0.18, 0.45, 0.85};  // :1741
  const Rgb TEAL{0.15, 0.62, 0.62}, DRED{0.42, 0.05, 0.05};  // :1742
  const Ring ring = towerRing(fit);  // :1743
  const double B = 5.4, H = 6.8;  // :1744
  const Edge e = frontEdge(ring, facingFront(ring, 8));
  const double L = e.L;  // :1745
  const double west = e.tx > 0 ? 0 : L, wd = e.tx > 0 ? 1 : -1;  // :1746
  auto U = [&](double d) -> double { return west + wd * d; };  // :1747
  const double bays[4] = {0.12, 0.3, 0.6, 0.8}, door = 0.45, bwin = jsMin(3.0, L * 0.15);  // :1748
  { const std::vector<int> off = offFront(ring, e); TowerFace f; f.kind = FaceKind::blank; f.wall = RED; f.material = "clapboard"; faceBand(out, ring, 0, B, f, &off); }  // :1751
  { std::vector<std::array<double, 4>> holes; for (double f : bays) holes.push_back({U(f * L), bwin, 1.9, 0.9}); openWall(out, e, 0, B, holes, RED, WT); }  // :1752
  capPolygon(out, ring, B, {0.42, 0.4, 0.4}, MT);  // :1753
  slab(out, e, L / 2, -0.05, B, L, H - B - 0.3, 0.3, RED, WT);  // :1755
  for (int s : {0, 1}) {  // :1756
    const double cu = s ? L - 1.2 : 1.2;  // :1757
    slab(out, e, cu, -0.05, H - 0.3, 2.4, 0.45, 0.3, RED, WT);  // :1758
    slab(out, e, cu, 0.0, H + 0.15, 2.6, 0.16, 0.42, CREAM, WT);  // :1759
    slab(out, e, cu > L / 2 ? L - 0.2 : 0.2, 0.08, 0, 0.4, H + 0.15, 0.2, CREAM, WT);  // :1760
  }
  slab(out, e, L / 2, 0.0, H - 0.4, L - 4.8, 0.14, 0.4, CREAM, WT);  // :1762
  slab(out, e, L / 2, 0.06, 3.85, L, 0.12, 0.12, CREAM, WT);  // :1763
  const Rgb c0[4] = {YEL, TEAL, BLUE, YEL}, c1[4] = {TEAL, YEL, YEL, BLUE};
  { SignSpec ss; ss.type = "flat"; ss.text = "CAPURRO'S"; ss.h = 0.95; ss.w = L * 0.62; ss.face = "slab"; ss.weight = "bold"; ss.colour = CREAM; ss.halo = DRED; ss.lit = "front"; ss.tracking = 0.04; signAt(out, e, L / 2, H - 1.35, 0.12, ss); }  // sign :1764
  { SignSpec ss; ss.type = "flat"; ss.text = "Restaurant & Bar"; ss.h = 0.4; ss.w = L * 0.3; ss.face = "script"; ss.colour = Rgb{0.98, 0.85, 0.7}; ss.lit = "front"; signAt(out, e, L / 2 + 1.2, B - 0.9, 0.1, ss); }  // sign :1765
  { SignSpec ss; ss.type = "flat"; ss.text = "CUCINA SICILIANA \xC2\xB7"" SERVING FRESH FISH SINCE 1946"; ss.h = 0.24; ss.w = L * 0.82; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = CREAM; ss.lit = "front"; signAt(out, e, L / 2, 4.25, 0.1, ss); }  // sign :1766
  for (int k = 0; k < 4; k++) {  // :1768
    const double f = bays[k];
    const double u = U(f * L), w = bwin;  // :1769
    { OpenSpec s; s.kind = "dining"; s.seed = k; s.depth = 2.8; s.cloth = WHITE; s.seat = Rgb{0.3, 0.18, 0.1}; s.back = Rgb{0.5, 0.34, 0.24}; openFront(out, e, u, w, 0, 2.8, s); }  // :1770
    for (double dy : {0.8, 2.8}) slab(out, e, u, 0.06, dy, w + 0.3, 0.12, 0.08, c0[k], WT);  // :1771
    for (double s : {-1.0, 1.0}) slab(out, e, u + s * (w / 2 + 0.08), 0.06, 0.8, 0.16, 2.1, 0.08, c1[k], WT);  // :1772
    stripedAwning(out, e, u, w + 0.4, 3.1, YEL, {0.9, 0.3, 0.15}, "", DRED, 0.6);  // :1773
    const double fu = u + (k % 2 ? 1 : -1) * (w / 2 + 0.55);  // :1774
    const V3 fp = on(e, fu, 2.2, 0.08);  // :1775
    lozenge(out, fp, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.42, 0.16, 0.04, {0.7, 0.74, 0.78}, MT, 10);  // :1776
  }
  const double du = U(door * L);  // :1778
  slab(out, e, du, 0.04, 0, 2.2, 2.6, 0.05, {0.2, 0.14, 0.1}, WT);  // :1779
  slab(out, e, du, 0.07, 0.15, 1.7, 2.2, 0.03, {0.3, 0.36, 0.4}, GT);  // :1780
  slab(out, e, du, 0.06, 2.6, 2.6, 0.25, 0.08, YEL, WT);  // :1781
  for (double u = 1.6; u < L - 1; u += 2.6) barnLamp(out, e, u, 3.55);  // :1782
  const V3 lc = on(e, west, 4.7, 0.9);  // :1784
  tube(out, on(e, west, 5.4, 0), {lc[0], 5.4, lc[2]}, 0.04, 4, {0.2, 0.2, 0.2}, MT);  // :1785
  const double hd = e.heading + M_PI / 2;  // :1786
  lozenge(out, lc, {e.nx, 0, e.nz}, {0, 1, 0}, {jsSin(hd), 0, jsCos(hd)}, 0.72, 0.72, 0.12, {0.66, 0.1, 0.1}, MT, 20);  // :1787
  { SignSpec ss; ss.type = "flat"; ss.text = "CAPURRO'S"; ss.h = 0.12; ss.face = "slab"; ss.weight = "bold"; ss.colour = Rgb{0.3, 0.05, 0.05}; ss.panel = CREAM; ss.lit = "front"; ss.hasRing = true; ss.ringBelow = "RESTAURANT & BAR"; ss.twoSided = true; sign(out, ss, signPoint(lc[0], lc[1], lc[2], hd)); }  // sign :1788
  const Edge lane = edgeToward(ring, -e.tx * wd, -e.tz * wd, 4);  // :1791
  slab(out, lane, lane.L / 2, 0.02, B - 0.4, lane.L - 0.4, 1.6, 0.12, RED, WT);  // :1792
  { SignSpec ss; ss.type = "flat"; ss.text = "CAPURRO'S"; ss.h = 0.75; ss.w = lane.L * 0.7; ss.face = "slab"; ss.weight = "bold"; ss.colour = CREAM; ss.halo = DRED; ss.lit = "front"; signAt(out, lane, lane.L / 2, B + 0.35, 0.1, ss); }  // sign :1793
  for (double u = 1.5; u < lane.L - 1; u += 2.6) barnLamp(out, lane, u, 3.55);  // :1794
  const Rgb PC[4] = {{0.2, 0.4, 0.85}, {0.95, 0.75, 0.15}, {0.85, 0.2, 0.2}, {0.15, 0.6, 0.55}};  // :1796
  { double u = 0.8; int k = 0;
  for (; u < L - 0.8; u += 2.2, k++) {  // :1797
    if (std::fabs(u - du) < 1.6) continue;  // :1798
    if (k % 2 == 0) {  // :1799
      slab(out, e, u, 2.6, 0, 1.6, 0.6, 0.55, PC[k % 4], WT);  // :1800
      const V3 g = on(e, u, 0.6, 2.6);  // :1801
      prism(out, g[0], g[2], 0.6, 1.05, 0.55, 6, {0.25, 0.5, 0.22}, FT, 0.25);  // :1802
    } else {
      slab(out, e, u, 2.6, 0, 2.0, 0.1, 0.06, BLUE, WT);  // :1804
      for (double p = -0.9; p <= 0.9; p += 0.3) slab(out, e, u + p, 2.6, 0, 0.09, 1.0, 0.05, BLUE, WT);  // :1805
      slab(out, e, u, 2.6, 0.75, 2.0, 0.09, 0.06, BLUE, WT);  // :1806
      slab(out, e, u, 1.45, 0.7, 1.6, 0.06, 0.75, YEL, WT);  // :1807
      for (double s : {-1.0, 1.0}) slab(out, e, u, 1.45 + s * 0.6, 0.42, 1.6, 0.05, 0.25, YEL, WT);  // :1808
      for (double s : {-0.6, 0.6}) slab(out, e, u + s, 1.45, 0, 0.08, 0.7, 0.6, YEL, WT);  // :1809
    }
  } }
}

// wharf-shops.ts:1820 490 JEFFERSON
inline void jefferson490(MeshBuilder& out, const Fit& fit) {
  const Rgb W{0.74, 0.72, 0.66}, TR{0.84, 0.82, 0.77}, IN{0.8, 0.78, 0.73};  // :1821
  const Ring ring = towerRing(fit);  // :1822
  const double H = 7.4;  // :1823
  const Edge e = frontEdge(ring, facingFront(ring, 6));
  const double L = e.L;  // :1824
  { const std::vector<int> off = offFront(ring, e); TowerFace f; f.kind = FaceKind::blank; f.wall = W; f.material = "clapboard"; faceBand(out, ring, 0, 4.0, f, &off); }  // :1825
  { TowerFace f; f.kind = FaceKind::blank; f.wall = W; f.material = "clapboard"; faceBand(out, ring, 4.0, H, f); }  // :1826
  capPolygon(out, ring, H, {0.5, 0.5, 0.5}, MT);  // :1827
  const int n = 3;  // :1829
  const double bw = (L - 1.2) / n;
  for (int k = 0; k < n; k++) {  // :1830
    const double u = 0.6 + bw * (k + 0.5);  // :1831
    slab(out, e, u, -1.25, 0, bw - 0.5, 4.0, 2.4, {0.22, 0.21, 0.2}, CT);  // :1832
    slab(out, e, u, -2.45, 0.02, bw - 0.6, 3.9, 0.06, IN, WT);  // :1833
    slab(out, e, u, -2.38, 0, 1.6, 2.4, 0.05, {0.92, 0.9, 0.86}, WT);  // :1834
  }
  for (int k = 0; k <= n; k++) slab(out, e, 0.6 + bw * k, 0.05, 0, 0.45, 4.1, 0.3, TR, WT);  // :1836
  for (int k = 0; k < 4; k++) slab(out, e, 0.6 + ((L - 1.2) * (k + 0.5)) / 4, 0.1, 4.4, (L - 1.2) / 4 - 0.3, 0.9, 0.06, IN, WT);  // :1837
  slab(out, e, L / 2, 0.2, 5.45, L, 0.2, 0.5, TR, WT);  // :1838
  { SignSpec ss; ss.type = "flat"; ss.text = "490"; ss.h = 0.28; ss.w = 0.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.25, 0.25, 0.25}; ss.lit = "none"; ss.vertical = true; signAt(out, e, 0.6 + bw * 2 + 0.08, 2.3, 0.22, ss); }  // sign :1839
  { SignSpec ss; ss.type = "flat"; ss.text = "LEASE OPPORTUNITIES"; ss.h = 0.1; ss.w = 1.2; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.15, 0.3, 0.6}; ss.panel = Rgb{1, 1, 1}; ss.lit = "none"; signAt(out, e, L / 2, 4.0, 0.12, ss); }  // sign :1840
  for (int k = 0; k < 5; k++) slab(out, e, L * (0.2 + k * 0.15), 0.04, 6.3, 1.3, 0.35, 0.05, DARKGL, GT);  // :1842
  slab(out, e, L / 2, 0.0, H, L - 0.4, 0.8, 0.3, W, WT);  // :1843
  for (double s : {-1.0, 1.0}) slab(out, e, L / 2 + s * (L / 2 - 0.6), 0.0, H, 1.2, 1.3, 0.34, W, WT);  // :1844
  for (double s : {-1.0, 1.0}) slab(out, e, L / 2 + s * 2.8, 0.0, H, 1.6, 1.2, 0.32, W, WT);  // :1845
  const double R = jsMin(2.6, L * 0.17), cy = H + 0.8;  // :1846
  for (int k = 0; k < 12; k++) {  // :1847
    const double a0 = (k / 12.0) * M_PI, a1 = ((k + 1) / 12.0) * M_PI;  // :1848
    auto P = [&](double a, double r, double o) -> V3 { return on(e, L / 2 + jsCos(a) * r, cy + jsSin(a) * r * 0.75, o); };  // :1849
    out.quad({{P(a0, 0, 0.02), P(a0, R, 0.02), P(a1, R, 0.02), P(a1, 0, 0.02)}}, {e.nx, 0, e.nz}, UVQ, W, WT);  // :1850
    out.quad({{P(a0, 0, -0.3), P(a1, 0, -0.3), P(a1, R, -0.3), P(a0, R, -0.3)}}, {-e.nx, 0, -e.nz}, UVQ, W, WT);  // :1851
    tube(out, P(a0, R + 0.06, 0.05), P(a1, R + 0.06, 0.05), 0.09, 4, TR, WT);  // :1852
  }
  slab(out, e, L / 2, 0.06, cy - 0.2, L - 0.4, 0.14, 0.12, TR, WT);  // :1854
}

// wharf-shops.ts:1862 ALIOTO-LAZIO FISH CO.
inline void aliotoLazio(MeshBuilder& out, const Fit& fit) {
  const Rgb W{0.95, 0.95, 0.93}, BLUE{0.16, 0.32, 0.66}, RED{0.75, 0.12, 0.12}, YEL{0.98, 0.85, 0.15};  // :1863
  const Ring ring = towerRing(fit);  // :1864
  const double H = 8;  // :1865
  const Edge e = frontEdge(ring, facingFront(ring, 6));
  const double L = e.L;  // :1866
  const double bw = jsMin(4.2, (L - 3) / 2.4);  // :1867
  { const std::vector<int> off = offFront(ring, e); TowerFace f; f.kind = FaceKind::blank; f.wall = W; f.material = "stucco"; faceBand(out, ring, 0, H, f, &off); }  // :1870
  openWall(out, e, 0, H, {{L * 0.38, bw, 3.6, 0}, {L * 0.72, bw, 3.6, 0}}, W, ST);  // :1871
  { TowerFace f; f.kind = FaceKind::blank; f.wall = W; f.material = "stucco"; faceBand(out, offsetRing(ring, 0.08), H - 0.35, H + 0.4, f); }  // :1872
  capPolygon(out, ring, H, {0.5, 0.5, 0.5}, CT);  // :1873
  for (double f : {0.38, 0.72}) {  // :1874
    const double u = L * f;  // :1875
    { OpenSpec s; s.kind = "crab"; s.seed = jsRound(f * 10); s.depth = 3.2; s.back = Rgb{0.62, 0.64, 0.64}; openFront(out, e, u, bw, 0, 3.6, s); }  // :1876
    for (double s : {-1.0, 1.0}) slab(out, e, u + s * (bw / 2 + 0.12), 0.04, 0, 0.25, 3.8, 0.12, BLUE, MT);  // :1877
    slab(out, e, u, 0.04, 3.65, bw + 0.5, 0.22, 0.12, BLUE, MT);  // :1878
    slab(out, e, u, 0.12, 3.0, bw * 0.55, 0.5, 0.05, YEL, MT);  // :1879
  { SignSpec ss; ss.type = "flat"; ss.text = f < 0.5 ? "FRESH CRAB" : "LIVE CRAB"; ss.h = 0.2; ss.w = bw * 0.5; ss.face = "block"; ss.colour = RED; ss.lit = "front"; signAt(out, e, u, 3.25, 0.16, ss); }  // sign :1880
  }
  slab(out, e, L * 0.92, 0.03, 0, 1.0, 2.2, 0.04, {0.4, 0.42, 0.45}, MT);  // :1883
  { SignSpec ss; ss.type = "flat"; ss.text = "F. ALIOTO FISH CO."; ss.h = 0.22; ss.w = L * 0.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.25, 0.25, 0.28}; ss.lit = "front"; signAt(out, e, L * 0.55, 5.1, 0.06, ss); }  // sign :1883
  { SignSpec ss; ss.type = "flat"; ss.text = "ALIOTO - LAZIO"; ss.h = 0.5; ss.w = L * 0.6; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.lit = "front"; ss.tracking = 0.08; signAt(out, e, L * 0.55, 4.45, 0.06, ss); }  // sign :1884
  gridWindow(out, e, L * 0.75, 5.6, 2.0, 1.4, 4, 3, {0.25, 0.27, 0.28});  // :1886
}

// wharf-shops.ts:2022 a point `o` out from edge `e`'s first corner along its normal, `u` along it
inline P2 on2(const Edge& e, double u, double o) { return {e.a.x + e.tx * u + e.nx * o, e.a.z + e.tz * u + e.nz * o}; }

// wharf-shops.ts:1901 THE JEFFERSON & TAYLOR CORNER BLOCK
inline void taylorCorner(MeshBuilder& out, const Fit& fit) {
  const Rgb GREY{0.78, 0.77, 0.74}, TEALG{0.22, 0.42, 0.38}, GREEN{0.05, 0.36, 0.26}, TIMBER{0.55, 0.25, 0.18};  // :1902
  const Rgb SH{0.34, 0.34, 0.35}, NAVY{0.1, 0.16, 0.42}, MAROON{0.45, 0.1, 0.12}, CREAMB{0.93, 0.9, 0.78}, GBLUE{0.12, 0.45, 0.78};  // :1903
  const Rgb BLUEC{0.16, 0.3, 0.62};
  const Ring ring = towerRing(fit);  // :1904
  const Edge e = frontEdge(ring, facingFront(ring, 10));
  const double L = e.L;  // :1905
  const double tay = e.tx > 0 ? L : 0, dir = e.tx > 0 ? -1 : 1;  // :1906
  auto U = [&](double d) -> double { return tay + dir * d; };  // :1907
  const double GW = 9;  // :1908
  const Edge tf = edgeToward(ring, e.tx * -dir, e.tz * -dir, 6);  // :1909
  const double tc = (tf.a.x - (e.a.x + e.tx * tay)) * tf.tx + (tf.a.z - (e.a.z + e.tz * tay)) * tf.tz;  // :1910
  const double tdir = std::fabs(tc) < 2 ? 1 : -1, t0u = std::fabs(tc) < 2 ? 0 : tf.L;  // :1911
  auto T = [&](double d) -> double { return t0u + tdir * d; };  // :1912
  {  // :1916
    const std::vector<int> offT = offFront(ring, tf);
    std::vector<int> ed;
    for (int i : offFront(ring, e)) if (std::find(offT.begin(), offT.end(), i) != offT.end()) ed.push_back(i);
    TowerFace f; f.kind = FaceKind::bands; f.wall = WHITE; f.glass = Rgb{0.3, 0.33, 0.35}; f.floor = 4.4; f.solid = 0.45; f.material = "clapboard"; faceBand(out, ring, 0, 4.4, f, &ed);  // :1917
  }
  capPolygon(out, ring, 4.4, {0.45, 0.45, 0.45}, MT);  // :1918
  Edge clipE = e; clipE.a = on2(e, 0, -24); clipE.nx = -e.nx; clipE.nz = -e.nz;  // :1920
  const Ring tRing = clipBehind(clipAcross(ring, e, U(GW + 1), dir > 0 ? false : true), clipE, 0);
  if (tRing.size() >= 3) {  // :1921
    { TowerFace f; f.kind = FaceKind::punched; f.wall = TEALG; f.glass = DARKGL; f.floor = 3.6; f.pitch = 3.4; f.solid = 0.45; f.material = "clapboard"; faceBand(out, tRing, 0, 3.6, f); }  // :1922
    { TowerFace f; f.kind = FaceKind::bands; f.wall = GREY; f.glass = Rgb{0.35, 0.38, 0.4}; f.floor = 4; f.solid = 0.55; f.material = "stucco"; faceBand(out, tRing, 3.6, 7.6, f); }  // :1923
    hipOver(out, tRing, 7.6, 1.6, {0.52, 0.52, 0.5}, MT, 0.7, 0.45);  // :1924
  }
  const double t0 = GW + 1.5, t1 = L - 0.5;  // :1926
  for (double d = t0; d <= t1 + 0.01; d += (t1 - t0) / jsMax(1, jsRound((t1 - t0) / 4.5))) {  // :1928
    slab(out, e, U(d), 2.2, 0, 0.32, 6.6, 0.32, TIMBER, WT);  // :1929
    slab(out, e, U(d), 1.1, 6.3, 0.18, 0.28, 2.3, TIMBER, WT);  // :1930
  }
  for (double y : {5.4, 6.4}) slab(out, e, U((t0 + t1) / 2), 2.2, y, t1 - t0 + 0.4, 0.3, 0.26, TIMBER, WT);  // :1932
  for (double d = t0; d < t1; d += 1.1) slab(out, e, U(d), 1.2, 6.7, 0.1, 0.16, 2.4, TIMBER, WT);  // :1933
  static const char* const awT[3] = {"Tarantino's", "FINE WINE \xC2\xB7"" BEER \xC2\xB7"" COCKTAILS", "DUNGENESS CRAB est. 1946"};  // :1934
  static const double awF[3] = {0.25, 0.55, 0.82};
  for (int fi = 0; fi < 3; fi++) {  // :1936
    const double f = awF[fi];
    const double u = U(t0 + (t1 - t0) * f), w = jsMin(6.5, (t1 - t0) * 0.28);  // :1937
    awning(out, e, u, w, 3.0, GREEN, awT[fi], WHITE, 1.3);  // :1938
  }
  { SignSpec ss; ss.type = "flat"; ss.text = "Tarantino's"; ss.h = 0.38; ss.w = 4.5; ss.face = "script"; ss.colour = WHITE; ss.lit = "front"; signAt(out, e, U(t0 + (t1 - t0) * 0.25), 3.45, 0.75, ss); }  // sign :1939
  const V3 m = on(e, U(t0 + (t1 - t0) * 0.3), 0, -12);  // :1942
  for (const auto& dd : std::array<std::array<double, 2>, 4>{{{-0.6, -0.6}, {0.6, -0.6}, {0.6, 0.6}, {-0.6, 0.6}}}) tube(out, {m[0] + dd[0], 8.4, m[2] + dd[1]}, {m[0] + dd[0] * 0.4, 14.5, m[2] + dd[1] * 0.4}, 0.06, 4, {0.6, 0.6, 0.62}, MT);  // :1943
  for (double y = 9; y < 14.5; y += 1.4) tube(out, {m[0] - 0.55, y, m[2] - 0.55}, {m[0] + 0.55, y + 0.7, m[2] + 0.55}, 0.03, 4, {0.6, 0.6, 0.62}, MT);  // :1944
  Edge bl = e; bl.a = {m[0], m[2]};  // :1945
  slab(out, bl, 0, 0.7, 10.0, 1.1, 4.6, 0.25, {0.9, 0.9, 0.86}, MT);  // :1946
  { SignSpec ss; ss.type = "flat"; ss.text = "RESTAURANT"; ss.h = 0.34; ss.w = 4.2; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.1, 0.35, 0.3}; ss.lit = "front"; ss.vertical = true; sign(out, ss, signPoint(m[0] + e.nx * 0.84, 12.3, m[2] + e.nz * 0.84, e.heading)); }  // sign :1946
  slab(out, bl, 0, 0.7, 14.6, 5.2, 1.5, 0.3, {0.2, 0.55, 0.45}, MT);  // :1949
  slab(out, bl, 0, 0.86, 14.75, 4.9, 1.2, 0.03, {0.92, 0.94, 0.9}, MT);  // :1950
  { SignSpec ss; ss.type = "flat"; ss.text = "Tarantino's"; ss.h = 0.6; ss.w = 4.6; ss.face = "script"; ss.colour = Rgb{0.1, 0.4, 0.32}; ss.lit = "self"; ss.twoSided = true; sign(out, ss, signPoint(m[0] + e.nx * 0.9, 15.35, m[2] + e.nz * 0.9, e.heading)); }  // sign :1950
  const double gEnd = U(GW + 1);  // :1957
  openWall(out, e, 0, 4.4, {{U(GW / 2), GW - 1.4, 3.0, 0}}, WHITE, WT, 0, jsMin(U(0), gEnd), jsMax(U(0), gEnd));  // :1958
  for (int qi = 0; qi < 2; qi++) {  // :1959
    const Edge& q = qi == 0 ? e : tf;
    const double uu = qi == 0 ? U(GW / 2) : T(GW / 2);
    out.quad({{on(q, uu - GW / 2 - 0.1, 3.9, 0.05), on(q, uu + GW / 2 + 0.1, 3.9, 0.05), on(q, uu + GW / 2 + 0.1, 3.0, 2.3), on(q, uu - GW / 2 - 0.1, 3.0, 2.3)}}, {q.nx * 0.5, 0.85, q.nz * 0.5}, UVQ, SH, TT);  // :1960
    slab(out, q, uu, 2.3, 2.9, GW + 0.2, 0.14, 0.12, WHITE, WT);  // :1961
    for (int k = 0; k <= 3; k++) slab(out, q, uu - GW / 2 + (GW * k) / 3, 2.2, 0, 0.2, 3.0, 0.2, {0.4, 0.33, 0.25}, WT);  // :1962
  { SignSpec ss; ss.type = "flat"; ss.text = "GUARDINO'S"; ss.h = 0.75; ss.w = GW - 1; ss.face = "block"; ss.colour = GBLUE; ss.halo = Rgb{0.95, 0.95, 0.98}; ss.lit = "front"; signAt(out, q, uu, 5.1, -0.87, ss); }  // sign :1962
    slab(out, q, uu, -1.0, 4.4, GW, 1.4, 0.2, WHITE, WT);  // :1963
    { OpenSpec s; s.kind = "crab"; s.seed = 3; s.depth = 3.0; s.back = Rgb{0.62, 0.6, 0.56}; openFront(out, q, uu, GW - 1.4, 0, 3.0, s); }  // :1965
    for (double f : {-0.33, 0.33}) flowerBasket(out, q, uu + f * GW, 2.55);  // :1966
  }
  const double run = jsMax(6, tf.L - GW - 0.5), sw = run / 3;  // :1979
  std::vector<std::array<double, 4>> holes = {{T(GW / 2), GW - 1.4, 3.0, 0}};  // :1980
  struct Bay { double u, w; std::string kind; double seed; };  // :1981
  std::vector<Bay> bays;
  const char* const KINDS[6] = {"crab", "crab", "crab", "bar", "bar", "crab"};
  for (int k = 0; k < 3; k++) {  // :1982
    const double c = T(GW + 0.3 + sw * (k + 0.5)), nb = sw > 6 ? 2 : 1, bw = (sw - 0.6) / nb;  // :1983
    for (int b = 0; b < (int)nb; b++) {  // :1984
      const double bu = c - (sw - 0.6) / 2 + bw * (b + 0.5);  // :1985
      bays.push_back({bu, bw - 0.5, KINDS[k * 2 + b], (double)(k * 2 + b)});  // :1986
      holes.push_back({bu, bw - 0.5, 3.0, 0});  // :1987
    }
  }
  openWall(out, tf, 0, 4.4, holes, WHITE, WT);  // :1990
  for (const Bay& b : bays) { OpenSpec s; s.kind = b.kind; s.seed = b.seed; s.depth = 3.0; s.back = Rgb{0.6, 0.55, 0.46}; openFront(out, tf, b.u, b.w, 0, 3.0, s); }  // :1991
  auto stand = [&](int k) -> double { return T(GW + 0.3 + sw * (k + 0.5)); };  // :1992
  {  // :1994 THE CRAB STATION
    const double uu = stand(0);
    awning(out, tf, uu, sw - 0.4, 3.2, GREEN, "FRESH CRAB \xC2\xB7"" CHOWDER \xC2\xB7"" SHRIMP", WHITE, 1.8);  // :1996
    slab(out, tf, uu, 0.15, 4.4, sw - 0.6, 1.2, 0.12, GREEN, WT);  // :1997
  { SignSpec ss; ss.type = "flat"; ss.text = "The Crab Station"; ss.h = 0.42; ss.w = sw - 2.6; ss.face = "slab"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "front"; signAt(out, tf, uu + 0.6, 5.0, 0.23, ss); }  // sign :1994
    const V3 cp = on(tf, uu - (sw - 0.6) / 2 + 0.8, 5.0, 0.25);  // :1999
    lozenge(out, cp, {tf.tx, 0, tf.tz}, {0, 1, 0}, {tf.nx, 0, tf.nz}, 0.42, 0.3, 0.06, {0.85, 0.15, 0.1}, MT, 12);  // :2000
    for (double s2 : {-1.0, 1.0}) tube(out, on(tf, uu - (sw - 0.6) / 2 + 0.8 + s2 * 0.3, 5.1, 0.28), on(tf, uu - (sw - 0.6) / 2 + 0.8 + s2 * 0.62, 5.42, 0.28), 0.04, 4, {0.85, 0.15, 0.1}, MT);  // :2001
  }
  {  // :2004 SABELLA & LA TORRE
    const double uu = stand(1);
    awning(out, tf, uu, sw - 0.4, 3.2, NAVY, "ORIGINAL FISHERMAN'S WHARF RESTAURANT \xC2\xB7"" \xE2\x80\x9C""If It Swims We Have It\xE2\x80\x9D", WHITE, 1.8);  // :2002
    slab(out, tf, uu, 0.15, 4.4, sw - 0.6, 0.7, 0.12, NAVY, WT);  // :2007
  { SignSpec ss; ss.type = "flat"; ss.text = "Sabella & LaTorre \xC2\xB7"" Since 1927"; ss.h = 0.26; ss.w = sw - 1.2; ss.face = "roman"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "front"; signAt(out, tf, uu, 4.75, 0.23, ss); }  // sign :2004
    slab(out, tf, uu, 0.1, 5.1, sw - 1.4, 1.1, 0.12, CREAMB, WT);  // :2009
    signAt(out, tf, uu, 5.65, 0.18, sgF("SABELLA \xE2\x81\x84 LA TORRE", 0.5, sw - 2.0, "grotesque", "bold", Rgb{0.15, 0.15, 0.2}, "front"));  // :2010
  }
  {  // :2013 NICK'S LIGHTHOUSE
    const double uu = stand(2);
    awning(out, tf, uu, sw - 0.4, 3.2, MAROON, "NICK'S LIGHTHOUSE \xC2\xB7"" FRESH FISH \xC2\xB7"" PASTA", WHITE, 1.8);  // :2011
    slab(out, tf, uu, 0.15, 4.4, sw - 0.6, 1.1, 0.12, {0.55, 0.72, 0.85}, WT);  // :2016
    signAt(out, tf, uu, 4.95, 0.23, sgF("LIGHTHOUSE", 0.5, sw - 1.2, "didone", "bold", MAROON, "front"));  // :2013
  }
  for (int k = 0; k < 3; k++) for (double f : {-0.42, 0.0, 0.42}) flowerBasket(out, tf, stand(k) + f * sw, 3.05);  // :2021
  for (int k : {1, 2}) for (double f : {-0.27, 0.27}) patioTable(out, tf, stand(k) + f * sw, 3.3, 0, WHITE, {0.55, 0.56, 0.58}, &BLUEC, &BLUEC);  // :2022
}

// wharf-shops.ts:2036 THE FRANCISCAN CRAB RESTAURANT, Pier 43 1/2
inline void franciscanCrab(MeshBuilder& out, const Fit& fit) {
  const Rgb W{0.96, 0.96, 0.95}, NAVY{0.12, 0.18, 0.4}, TEAL{0.18, 0.62, 0.7}, RBLUE{0.15, 0.3, 0.75}, RED{0.8, 0.12, 0.1};  // :2037
  const Rgb DGR{0.24, 0.25, 0.27}, BLACK{0.08, 0.08, 0.09};  // :2038
  const Ring ring = towerRing(fit);  // :2039
  int ti = 0;  // :2041
  for (int i = 0; i < (int)ring.size(); i++) if (ring[i].z < ring[ti].z) ti = i;
  const P2 tq = ring[ti];  // :2043
  const Edge e = frontEdge(ring, facingFront(ring, 8));
  const double L = e.L;  // :2044
  const double tu = (tq.x - e.a.x) * e.tx + (tq.z - e.a.z) * e.tz;  // :2045
  const double wEnd = tu < L / 2 ? 0 : L, wd = tu < L / 2 ? 1 : -1;  // :2046
  const double split = std::fabs(tu - wEnd) + 3;  // :2047
  // :2053 the local signAt: a sign on the REAL wall nearest its place on the front line
  auto signAt = [&](MeshBuilder& out2, const Edge&, double u, double y, double o, const SignSpec& spec) {  // :2053
    const V3 p = on(e, u, y, 0);  // :2054
    double best = HUGE_VAL, qt = 0;
    Edge q = edgeAt(ring, 0);  // :2055
    for (int i = 0; i < (int)ring.size(); i++) {  // :2056
      const Edge ed = edgeAt(ring, i);  // :2057
      const double t = jsMax(0, jsMin(ed.L, (p[0] - ed.a.x) * ed.tx + (p[2] - ed.a.z) * ed.tz));  // :2058
      const double d = jsHypot({ed.a.x + ed.tx * t - p[0], ed.a.z + ed.tz * t - p[2]});  // :2059
      if (d < best && ed.nx * e.nx + ed.nz * e.nz > 0.5) { best = d; q = ed; qt = t; }  // :2060
    }
    sign(out2, spec, signPoint(q.a.x + q.tx * qt + q.nx * o, y, q.a.z + q.tz * qt + q.nz * o, q.heading));  // :2062
  };
  { TowerFace f; f.kind = FaceKind::blank; f.wall = RBLUE; f.material = "stucco"; faceBand(out, ring, 0, 0.7, f); }  // :2068
  { TowerFace f; f.kind = FaceKind::curtain; f.wall = W; f.glass = Rgb{0.2, 0.22, 0.25}; f.pitch = 2.4; f.material = "stucco"; faceBand(out, ring, 0.7, 4.2, f); }  // :2069
  const Ring west = clipAcross(ring, e, wEnd + wd * split, wd > 0);  // :2070
  const Ring east = clipAcross(ring, e, wEnd + wd * split, wd < 0);  // :2071
  if (west.size() >= 3) {  // :2072
    { TowerFace f; f.kind = FaceKind::fins; f.wall = W; f.glass = Rgb{0.12, 0.15, 0.2}; f.floor = 4; f.pitch = 2.2; f.solid = 0.2; f.depth = 0.7; f.material = "stucco"; faceBand(out, west, 4.2, 8.2, f); }  // :2073
    const Ring lip = offsetRing(west, 1.1);  // :2074
    { TowerFace f; f.kind = FaceKind::blank; f.wall = W; f.material = "stucco"; faceBand(out, lip, 8.2, 9.0, f); }  // :2075
    for (double y : {8.35, 8.6, 8.85}) { TowerFace f; f.kind = FaceKind::blank; f.wall = NAVY; f.material = "metal"; faceBand(out, offsetRing(west, 1.13), y - 0.05, y, f); }  // :2076
    capPolygon(out, lip, 9.0, {0.85, 0.85, 0.83}, CT);  // :2077
    capPolygon(out, lip, 8.2, W, CT);  // :2078
    for (int i = 0; i < (int)lip.size(); i++) {  // :2080
      const Edge q = edgeAt(lip, i);
      for (double u = 1; u < q.L - 0.5; u += 3) {  // :2082
        const V3 c = on(q, u, 9.6, -0.2);  // :2083
        for (double s : {-1.0, 1.0}) out.quad({{{c[0], c[1] - 0.15, c[2]}, {c[0] + q.tx * s * 0.6, c[1] + 0.35, c[2] + q.tz * s * 0.6}, {c[0] + q.tx * s * 0.65, c[1] + 0.2, c[2] + q.tz * s * 0.65}, {c[0], c[1] - 0.3, c[2]}}}, {q.nx, 0, q.nz}, UVQ, RBLUE, MT);  // :2084
        tube(out, {c[0], 9.0, c[2]}, {c[0], c[1] - 0.2, c[2]}, 0.02, 3, {0.3, 0.3, 0.3}, MT);  // :2085
      }
    }
  }
  if (east.size() >= 3) {  // :2089
    { TowerFace f; f.kind = FaceKind::blank; f.wall = W; f.material = "stucco"; faceBand(out, east, 4.2, 9.6, f); }  // :2090
    capPolygon(out, east, 9.6, {0.8, 0.8, 0.78}, CT);  // :2091
    for (const auto& oy : std::array<std::array<double, 2>, 2>{{{0.25, 9.6}, {0.45, 9.85}}}) { TowerFace f; f.kind = FaceKind::blank; f.wall = oy[1] > 9.7 ? W : NAVY; f.material = "stucco"; faceBand(out, offsetRing(east, oy[0]), oy[1], oy[1] + 0.22, f); }  // :2092
  }
  const double pm = wEnd + wd * (split + (L - split) * 0.38);  // :2095
  { SignSpec ss; ss.type = "flat"; ss.text = "FRANCISCAN"; ss.h = 1.15; ss.w = jsMin(13, (L - split) * 0.7); ss.face = "grotesque"; ss.weight = "bold"; ss.colour = DGR; ss.lit = "front"; ss.tracking = 0.12; signAt(out, e, pm, 8.1, 0.08, ss); }  // sign :2093
  { SignSpec ss; ss.type = "flat"; ss.text = "CRAB RESTAURANT"; ss.h = 0.55; ss.w = jsMin(11, (L - split) * 0.6); ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.halo = Rgb{0.3, 0.05, 0.05}; ss.lit = "self"; signAt(out, e, pm, 7.15, 0.08, ss); }  // sign :2094
  double back = 0;  // :2100
  {
    const V3 p = on(e, pm, 0, 0);
    double bst = 0, bd = INFINITY;
    for (int i = 0; i < (int)ring.size(); i++) {
      const Edge ed = edgeAt(ring, i);
      if (ed.nx * e.nx + ed.nz * e.nz < 0.9) continue;
      const double t = jsMax(0, jsMin(ed.L, (p[0] - ed.a.x) * ed.tx + (p[2] - ed.a.z) * ed.tz));
      const double qx = ed.a.x + ed.tx * t, qz = ed.a.z + ed.tz * t, d = jsHypot({qx - p[0], qz - p[2]});
      if (d < bd) { bd = d; bst = (p[0] - qx) * e.nx + (p[2] - qz) * e.nz; }
    }
    back = bst;
  }
  auto onW = [&](double u, double y, double o) -> V3 { return on(e, u, y, o - back); };  // :2111
  const V3 em = onW(pm, 6.0, 0.1);  // :2113
  lozenge(out, em, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 1.05, 0.62, 0.06, RED, MT, 18);  // :2114
  lozenge(out, {em[0] + e.nx * 0.04, em[1] + 0.12, em[2] + e.nz * 0.04}, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.7, 0.3, 0.03, {0.92, 0.35, 0.2}, MT, 14);  // :2115
  for (double s : {-1.0, 1.0}) {  // :2116
    for (int k = 0; k < 3; k++) tube(out, onW(pm + s * 0.9, 5.85 - k * 0.18, 0.08), onW(pm + s * (1.45 + k * 0.08), 5.55 - k * 0.25, 0.08), 0.05, 4, RED, MT);  // :2117
    tube(out, onW(pm + s * 0.8, 6.2, 0.08), onW(pm + s * 1.3, 6.5, 0.08), 0.07, 4, RED, MT);  // :2118
    lozenge(out, onW(pm + s * 1.35, 6.62, 0.08), {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.28, 0.18, 0.05, RED, MT, 10);  // :2119
  }
  for (int k = 0; k < 3; k++) {  // :2121
    const double y = 4.9 + k * 0.28;  // :2122
    for (int s = 0; s < 16; s++) {  // :2123
      const double a = (s / 16.0) * (L - split) * 0.7, b = ((s + 1) / 16.0) * (L - split) * 0.7;  // :2124
      const double u0 = pm - (L - split) * 0.35 + a, u1 = pm - (L - split) * 0.35 + b;  // :2125
      tube(out, onW(u0, y + jsSin(s * 0.9) * 0.08, 0.08), onW(u1, y + jsSin((s + 1) * 0.9) * 0.08, 0.08), 0.025, 3, DGR, MT);  // :2126
    }
  }
  const double c0 = split + 0.5, c1 = L - 0.5;  // :2130
  { SignSpec ss; ss.type = "flat"; ss.text = "COFFEE BAR"; ss.h = 0.3; ss.w = 4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "self"; signAt(out, e, wEnd + wd * (c0 + (c1 - c0) * 0.3), 3.9, 2.43, ss); }  // sign :2129
  { SignSpec ss; ss.type = "flat"; ss.text = "WORLD FAMOUS FISHWICH"; ss.h = 0.34; ss.w = (c1 - c0) * 0.42; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "self"; signAt(out, e, wEnd + wd * (c0 + (c1 - c0) * 0.72), 3.9, 2.43, ss); }  // sign :2130
  slab(out, e, wEnd + wd * (c0 + c1) / 2, 1.2, 3.6, c1 - c0, 0.6, 2.4, BLACK, MT);  // :2131
  for (double d = c0; d < c1; d += 2.2) slab(out, e, wEnd + wd * d, 3.0, 0, 0.25, 1.0, 0.25, {0.85, 0.42, 0.15}, MT);  // :2134
  const double pu = wEnd + wd * (split / 2);  // :2136
  for (int k = -2; k <= 2; k++) slab(out, e, pu + k * (split / 5.5), 0.1, 0.7, 0.14, 3.0, 0.1, RED, MT);  // :2137
  const double nsc = jsRound(split / 1.6);
  for (int s = 0; s < nsc; s++) {  // :2138
    const double u = wEnd + wd * (1 + s * 1.6);  // :2139
    const V3 c = on(e, u, 3.7, 1.3);  // :2140
    out.quad({{on(e, u - 0.8, 4.0, 0.1), on(e, u + 0.8, 4.0, 0.1), on(e, u + 0.8, 3.5, 1.4), on(e, u - 0.8, 3.5, 1.4)}}, {e.nx * 0.5, 0.85, e.nz * 0.5}, UVQ, W, MT);  // :2141
    for (int a = 0; a < 6; a++) {  // :2142
      const double a0 = (a / 6.0) * M_PI, a1 = ((a + 1) / 6.0) * M_PI;  // :2143
      out.quad({{{c[0], 3.5, c[2]}, on(e, u - jsCos(a0) * 0.8, 3.5 - jsSin(a0) * 0.3, 1.4), on(e, u - jsCos(a1) * 0.8, 3.5 - jsSin(a1) * 0.3, 1.4), {c[0], 3.5, c[2]}}}, {e.nx, 0, e.nz}, UVQ, RBLUE, MT);  // :2144
    }
  }
  { SignSpec ss; ss.type = "flat"; ss.text = "PIER 43\xC2\xBD"" \xC2\xB7"" GIFTS \xC2\xB7"" SNACKS"; ss.h = 0.24; ss.w = split * 0.8; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RBLUE; ss.lit = "front"; signAt(out, e, pu, 4.45, 0.8, ss); }  // sign :2144
  const double R = 3.3, tx = tq.x - e.nx * (R - 0.6), tz = tq.z - e.nz * (R - 0.6);  // :2149
  prism(out, tx, tz, 0, 3.0, R - 0.4, 24, {0.14, 0.5, 0.6}, GT);  // :2150
  prism(out, tx, tz, 3.0, 4.6, R, 24, W, ST);  // :2151
  for (int k = 0; k < 24; k += 2) {  // :2152
    const double a = (k / 24.0) * M_PI * 2;
    const V3 n{jsSin(a), 0, jsCos(a)};  // :2153
    if (n[0] * e.nx + n[2] * e.nz < -0.3) continue;  // :2154
    const V3 c{tx + n[0] * (R + 0.03), 3.8, tz + n[2] * (R + 0.03)};  // :2155
    lozenge(out, c, {jsCos(a), 0, -jsSin(a)}, {0, 1, 0}, n, 0.36, 0.36, 0.06, TEAL, GT, 12);  // :2156
    lozenge(out, {c[0] - n[0] * 0.02, c[1], c[2] - n[2] * 0.02}, {jsCos(a), 0, -jsSin(a)}, {0, 1, 0}, n, 0.44, 0.44, 0.04, W, ST, 12);  // :2157
  }
  { SignSpec ss; ss.type = "flat"; ss.text = "Franciscan Crab Restaurant"; ss.h = 0.3; ss.w = 3.6; ss.face = "script"; ss.colour = RBLUE; ss.lit = "front"; sign(out, ss, signPoint(tx + e.nx * (R + 0.08), 3.35, tz + e.nz * (R + 0.08), e.heading)); }  // sign :2156
  for (const auto& yr : std::array<std::array<double, 2>, 3>{{{4.6, R + 0.5}, {4.85, R + 0.5}, {5.1, R + 0.5}}}) prism(out, tx, tz, yr[0], yr[0] + 0.12, yr[1], 24, yr[0] == 4.85 ? NAVY : W, ST);  // :2161
  prism(out, tx, tz, 4.6, 8.6, R - 0.6, 24, TEAL, GT);  // :2162
  for (int k = 0; k < 6; k++) { const double a = (k / 6.0) * M_PI * 2; prism(out, tx + jsSin(a) * (R - 0.5), tz + jsCos(a) * (R - 0.5), 4.6, 8.6, 0.35, 8, W, ST); }  // :2163
  prism(out, tx, tz, 8.6, 9.0, R + 0.2, 24, W, ST);  // :2164
  for (int k = 0; k < 4; k++) prism(out, tx, tz, 9.4 + k * 0.45, 9.52 + k * 0.45, R - 0.1 - k * 0.25, 24, W, ST, R - 0.1 - k * 0.25, false);  // :2165
  for (int k = 0; k < 6; k++) { const double a = (k / 6.0) * M_PI * 2 + 0.3; tube(out, {tx + jsSin(a) * (R - 0.4), 9.0, tz + jsCos(a) * (R - 0.4)}, {tx + jsSin(a) * (R - 0.9), 10.9, tz + jsCos(a) * (R - 0.9)}, 0.05, 4, W, ST); }  // :2166
}

// wharf-shops.ts:2161 One plain Wharf shop building, as photographed
struct ShopBoard { std::string text, sub; Rgb bg{0, 0, 0}, ink{0, 0, 0}; std::optional<std::string> face, lit; double y = 0; std::optional<double> h; std::optional<Rgb> halo; };
struct ShopAwning { Rgb c1{0, 0, 0}; std::optional<Rgb> c2; std::string text; Rgb ink{0, 0, 0}; double y = 2.9; };
struct ShopSpec {
  Rgb wall{0, 0, 0};
  std::string material;  // clapboard | stucco
  double H = 0;
  std::string roof;  // flat | gable | side
  std::optional<double> rise;
  std::optional<Rgb> roofColour;
  std::optional<ShopBoard> board;
  std::optional<ShopAwning> awning;
  bool upper = false;
  bool shop = true;
  std::optional<Rgb> trim;
  std::function<void(MeshBuilder&, const Edge&, const Fit&)> extra;
};

// wharf-shops.ts:2188 wharfShop(sp)(out, fit)
inline void wharfShop(MeshBuilder& out, const Fit& fit, const ShopSpec& sp) {
  const Ring ring = towerRing(fit);  // :2190
  const Edge e = frontEdge(ring, facingFront(ring, 4));  // :2191
  const Rgb trim = sp.trim ? *sp.trim : WHITE;  // :2192
  const Rgb roofC = sp.roofColour ? *sp.roofColour : Rgb{0.42, 0.43, 0.44};  // :2193
  if (sp.roof == "flat") {  // :2194
    { TowerFace f; f.kind = FaceKind::blank; f.wall = sp.wall; f.material = sp.material; faceBand(out, ring, 0, sp.H, f); }  // :2195
    { TowerFace f; f.kind = FaceKind::blank; f.wall = trim; f.material = sp.material; faceBand(out, offsetRing(ring, 0.08), sp.H - 0.3, sp.H + 0.5, f); }  // :2196
    capPolygon(out, ring, sp.H, roofC, MT);  // :2197
  } else {
    gabledBox(out, fit.hx, fit.hz, sp.H, sp.rise ? *sp.rise : jsMin(3, (sp.roof == "gable" ? fit.hx : fit.hz) * 0.35), sp.wall, roofC, sp.roof == "side", sp.material == "stucco" ? ST : WT);  // :2200
  }
  const Edge fe = sp.roof == "flat" ? e : edgeAt(Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}}, 0);  // :2202
  const double FL = fe.L;  // :2203
  if (sp.shop) {  // :2205
    const double n = jsMax(1, jsRound(FL / 4.5)), bw = (FL - 0.6) / n;  // :2206
    for (int k = 0; k < (int)n; k++) {  // :2207
      const double u = 0.3 + bw * (k + 0.5);  // :2208
      if (k == (int)std::floor(n / 2)) { slab(out, fe, u, 0.03, 0, jsMin(1.8, bw * 0.4), 2.4, 0.05, {0.3, 0.36, 0.4}, GT); goodsWindow(out, fe, u + bw * 0.3, 0.6, bw * 0.3, 2.0, k); continue; }  // :2209
      goodsWindow(out, fe, u, 0.5, bw - 0.7, 2.3, k + jsRound(FL));  // :2210
    }
    for (int k = 0; k <= (int)n; k++) slab(out, fe, 0.3 + bw * k, 0.05, 0, 0.35, 3.0, 0.12, trim, sp.material == "stucco" ? ST : WT);  // :2212
  } else {
    for (double f : {0.2, 0.8}) gridWindow(out, fe, FL * f, 1.0, jsMin(2.2, FL * 0.2), 1.5, 2, 2, trim);  // :2214
    slab(out, fe, FL / 2, 0.04, 0, 1.1, 2.3, 0.05, {0.45, 0.5, 0.55}, WT);  // :2215
  }
  if (sp.upper) for (double u = 2; u < FL - 1.5; u += 3.2) gridWindow(out, fe, u + 0.6, jsMin(sp.H - 2.2, 4.6), 1.6, 1.4, 2, 2, trim);  // :2217
  if (sp.awning) {  // :2218
    const ShopAwning& a = *sp.awning;
    if (a.c2) stripedAwning(out, fe, FL / 2, FL - 0.8, a.y, a.c1, *a.c2, a.text, a.ink, 1.4);  // :2220
    else awning(out, fe, FL / 2, FL - 0.8, a.y, a.c1, a.text, a.ink, 1.4);  // :2221
  }
  if (sp.board) {  // :2223
    const ShopBoard& b = *sp.board;
    const double bh = b.h ? *b.h : (!b.sub.empty() ? 1.5 : 1.0);  // :2224
    slab(out, fe, FL / 2, 0.12, b.y - bh / 2, FL - 0.8, bh, 0.16, b.bg, MT);  // :2225
    const bool hasSub = !b.sub.empty();
    { SignSpec ss; ss.type = "flat"; ss.text = b.text; ss.h = bh * (hasSub ? 0.36 : 0.5); ss.w = FL - 1.6; ss.face = b.face ? *b.face : "grotesque"; ss.weight = "bold"; ss.colour = b.ink; ss.halo = b.halo; ss.lit = b.lit ? *b.lit : "front"; signAt(out, fe, FL / 2, b.y + (hasSub ? bh * 0.17 : 0), 0.22, ss); }  // :2226
    if (hasSub) { SignSpec ss; ss.type = "flat"; ss.text = b.sub; ss.h = bh * 0.14; ss.w = FL - 1.8; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = b.ink; ss.lit = b.lit ? *b.lit : "front"; signAt(out, fe, FL / 2, b.y - bh * 0.3, 0.22, ss); }  // :2227
  }
  if (sp.extra) sp.extra(out, fe, fit);  // :2230
}

// wharf-shops.ts:2234 a string of orange fishing floats hung along edge `e` at `y`
inline void floats(MeshBuilder& out, const Edge& e, double u0, double u1, double y) {
  for (double u = u0; u < u1; u += 0.9) { const V3 p = on(e, u, y - 0.25 * std::fabs(jsSin(u * 1.7)), 0.35); prism(out, p[0], p[2], p[1] - 0.18, p[1] + 0.18, 0.18, 8, {0.95, 0.45, 0.15}, MT, 0.12); }  // :2235
}

// wharf-shops.ts:2238 WHARF_ROW: wharfStore wharfStoreWing franksFisherman generalStore leaseShed lousFishShack shellfishShed
inline bool wharfRowSpec(const std::string& key, ShopSpec& sp) {
  if (key == "wharfStore") {  // :2240
    sp.wall = {0.86, 0.8, 0.68}; sp.material = "stucco"; sp.H = 7.6; sp.roof = "flat"; sp.trim = Rgb{0.92, 0.88, 0.8}; sp.upper = true;
    ShopBoard b; b.text = "THE WHARF STORE"; b.sub = "GIFTS \xC2\xB7"" SOUVENIRS \xC2\xB7"" SPORTSWEAR"; b.bg = {0.18, 0.24, 0.4}; b.ink = {0.97, 0.97, 0.95}; b.face = "slab"; b.y = 3.6; sp.board = b;
    return true;
  }
  if (key == "wharfStoreWing") {  // :2243
    sp.wall = {0.9, 0.88, 0.84}; sp.material = "stucco"; sp.H = 4.6; sp.roof = "flat"; sp.shop = false;
    sp.extra = [](MeshBuilder& out, const Edge& e, const Fit&) {  // :2245
      const double L = e.L;  // :2246
      slab(out, e, L / 2, 0.06, 0.4, L - 0.6, 3.4, 0.04, {0.45, 0.68, 0.85}, ST);  // :2247
      slab(out, e, L / 2, 0.08, 0.4, L - 0.6, 0.9, 0.04, {0.3, 0.52, 0.72}, ST);  // :2248
      slab(out, e, L * 0.3, 0.09, 1.0, L * 0.3, 1.0, 0.04, {0.75, 0.62, 0.42}, ST);  // :2249
      slab(out, e, L * 0.75, 0.09, 1.0, L * 0.2, 0.7, 0.04, {0.85, 0.82, 0.6}, ST);  // :2250
      for (double f : {0.18, 0.42}) slab(out, e, L * f, 0.1, 1.4, 0.18, 2.3, 0.04, {0.85, 0.35, 0.2}, ST);  // :2251
      tube(out, on(e, L * 0.18, 3.6, 0.12), on(e, L * 0.42, 3.6, 0.12), 0.05, 4, {0.85, 0.35, 0.2}, ST);  // :2252
  { SignSpec ss; ss.type = "flat"; ss.text = "THE WHARF STORE"; ss.h = 0.32; ss.w = L * 0.45; ss.face = "slab"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "front"; signAt(out, e, L * 0.7, 4.25, 0.14, ss); }  // sign :2253
  { SignSpec ss; ss.type = "flat"; ss.text = "ENTRANCE"; ss.h = 0.18; ss.w = 2.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.2, 0.2, 0.2}; ss.panel = WHITE; ss.lit = "front"; signAt(out, e, L * 0.25, 4.25, 0.14, ss); }  // sign :2254
      slab(out, e, L / 2, 0.06, 4.0, L - 0.4, 0.5, 0.1, {0.3, 0.32, 0.35}, MT);  // :2253
    };
    return true;
  }
  if (key == "franksFisherman") {  // :2258
    sp.wall = {0.88, 0.83, 0.7}; sp.material = "stucco"; sp.H = 7.4; sp.roof = "flat"; sp.trim = Rgb{0.93, 0.9, 0.82}; sp.upper = true;
    ShopBoard b; b.text = "FRANK'S FISHERMAN"; b.sub = "GIFTS \xC2\xB7"" CLOTHING \xC2\xB7"" SINCE 1946 \xC2\xB7"" MARINE SUPPLIES"; b.bg = {0.16, 0.3, 0.6}; b.ink = {0.98, 0.98, 0.95}; b.face = "roman"; b.y = 3.7; sp.board = b;
    sp.extra = [](MeshBuilder& out, const Edge& e, const Fit&) { floats(out, e, 0.8, e.L - 0.8, 2.75); };  // :2260
    return true;
  }
  if (key == "generalStore") {  // :2263
    sp.wall = {0.52, 0.56, 0.6}; sp.material = "clapboard"; sp.H = 4.4; sp.roof = "gable"; sp.rise = 2.6; sp.roofColour = Rgb{0.48, 0.5, 0.52}; sp.trim = Rgb{0.92, 0.92, 0.9};
    ShopAwning a; a.c1 = {0.92, 0.35, 0.22}; a.text = "GENERAL STORE \xC2\xB7"" ONLY IN CALIFORNIA \xC2\xB7"" GENERAL STORE"; a.ink = {1, 0.85, 0.2}; a.y = 3.3; sp.awning = a;  // :2264
    sp.extra = [](MeshBuilder& out, const Edge& e, const Fit&) {  // :2265
      for (double u = 0.3; u < e.L; u += 0.6) slab(out, e, u, 0.04, 0, 0.08, 4.4, 0.05, {0.48, 0.52, 0.56}, WT);  // :2266
      gridWindow(out, e, e.L / 2, 4.9, 1.4, 1.0, 2, 1, WHITE);  // :2267
    };
    return true;
  }
  if (key == "leaseShed") {  // :2272
    sp.wall = {0.56, 0.62, 0.68}; sp.material = "clapboard"; sp.H = 4.6; sp.roof = "flat"; sp.shop = false; sp.trim = WHITE;
    sp.extra = [](MeshBuilder& out, const Edge& e, const Fit&) {  // :2273
  { SignSpec ss; ss.type = "flat"; ss.text = "FOR LEASE"; ss.h = 0.18; ss.w = 1.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "none"; signAt(out, e, e.L * 0.22, 3.75, 0.1, ss); }  // sign :2274
      for (double f : {0.15, 0.32, 0.68, 0.85}) { gridWindow(out, e, e.L * f, 1.0, 1.4, 1.6, 2, 2, WHITE); slab(out, e, e.L * f, 0.3, 2.7, 1.7, 0.3, 0.6, {0.15, 0.2, 0.35}, WT); }  // :2274
      for (double f : {0.24, 0.6, 0.94}) barnLamp(out, e, e.L * f, 3.9, {0.15, 0.15, 0.15});  // :2275
      slab(out, e, e.L * 0.22, 0.06, 3.3, 1.6, 0.9, 0.04, {0.2, 0.18, 0.35}, MT);  // :2276
    };
    return true;
  }
  if (key == "lousFishShack") {  // :2281
    sp.wall = {0.45, 0.32, 0.24}; sp.material = "clapboard"; sp.H = 7.2; sp.roof = "flat"; sp.shop = false; sp.trim = Rgb{0.55, 0.4, 0.3};
    sp.extra = [](MeshBuilder& out, const Edge& e, const Fit&) {  // :2282
      const double L = e.L;  // :2283
      const Rgb MR{0.42, 0.14, 0.12};
      slab(out, e, L * 0.72, 0.1, 3.3, L * 0.5, 3.9, 0.12, MR, MT);  // :2284
      for (double s : {-1.0, 1.0}) out.quad({{on(e, L * 0.72 + s * L * 0.25, 7.2, 0.16), on(e, L * 0.72, 9.2, 0.16), on(e, L * 0.72, 9.2, 0.16), on(e, L * 0.72 + s * L * 0.25, 7.2, 0.16)}}, {e.nx, 0, e.nz}, UVQ, MR, MT);  // :2285
      out.quad({{on(e, L * 0.47, 7.2, 0.16), on(e, L * 0.97, 7.2, 0.16), on(e, L * 0.72, 9.2, 0.16), on(e, L * 0.72, 9.2, 0.16)}}, {e.nx, 0, e.nz}, UVQ, MR, MT);  // :2286
      for (int k = 0; k < 8; k++) gridWindow(out, e, L * (0.12 + k * 0.105), 4.0, L * 0.09, 1.9, 2, 3, {0.2, 0.15, 0.12}, 0.2);  // :2288
      for (double f : {0.45, 0.78}) { slab(out, e, L * f, 0.05, 0, L * 0.22, 3.0, 0.05, {0.15, 0.16, 0.17}, GT); for (double y = 0.6; y < 3; y += 0.6) slab(out, e, L * f, 0.09, y, L * 0.22, 0.05, 0.03, {0.1, 0.1, 0.1}, MT); }  // :2289
      for (double f : {0.32, 0.6, 0.92}) slab(out, e, L * f, 0.15, 0, 0.5, 3.3, 0.3, {0.55, 0.38, 0.26}, WT);  // :2290
      slab(out, e, L * 0.1, 0.06, 0, L * 0.16, 2.9, 0.06, {0.62, 0.5, 0.42}, WT);  // :2291
      tube(out, on(e, L * 0.02, 0.2, 0.1), on(e, L * 0.18, 2.7, 0.1), 0.07, 4, {0.62, 0.5, 0.42}, WT);  // :2292
      for (const auto& fy : std::array<std::array<double, 2>, 2>{{{0.72, 8.0}, {0.04, 5.6}}}) {  // :2293
        const double f = fy[0], y = fy[1];
        const V3 c = on(e, L * f, y, f < 0.5 ? 0.6 : 0.25);  // :2294
        { SignSpec ss; ss.type = "flat"; ss.text = "Lou's"; ss.h = 0.38; ss.w = 1.3; ss.face = "script"; ss.colour = WHITE; ss.lit = "self"; sign(out, ss, signPoint(c[0] + e.nx * 0.08, y + 0.1, c[2] + e.nz * 0.08, e.heading)); }  // :2296
        { SignSpec ss; ss.type = "flat"; ss.text = "FISH SHACK"; ss.h = 0.12; ss.w = 1.1; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "self"; sign(out, ss, signPoint(c[0] + e.nx * 0.08, y - 0.32, c[2] + e.nz * 0.08, e.heading)); }  // :2297
        lozenge(out, c, {e.tx, 0, e.tz}, {0, 1, 0}, {e.nx, 0, e.nz}, 0.85, 0.85, 0.12, {0.82, 0.12, 0.12}, MT, 18);  // :2295
      }
      for (double u = 1; u < L * 0.45; u += 1.2) box(out, on(e, u, 6.5, 0.4)[0], 6.5 - 0.2 * std::fabs(jsSin(u)), on(e, u, 6.5, 0.4)[2], 0.05, 0.05, 0.05, WARM, EMIT);  // :2300
    };
    return true;
  }
  if (key == "shellfishShed") {  // :2305
    sp.wall = {0.95, 0.95, 0.93}; sp.material = "stucco"; sp.H = 6.8; sp.roof = "gable"; sp.rise = 1.4; sp.roofColour = Rgb{0.6, 0.62, 0.62}; sp.shop = false;
    sp.extra = [](MeshBuilder& out, const Edge& e, const Fit&) {  // :2307
      const double L = e.L;  // :2308
      const Rgb G{0.1, 0.38, 0.25};
      slab(out, e, L / 2, 0.05, 3.25, L, 0.16, 0.05, G, WT);  // :2309
      { SignSpec ss; ss.type = "flat"; ss.text = "CALIFORNIA  SHELLFISH  CO."; ss.h = 0.42; ss.w = L * 0.8; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = G; ss.lit = "front"; signAt(out, e, L / 2, 5.95, 0.08, ss); }  // :2310
      for (double f : {0.15, 0.32, 0.5}) gridWindow(out, e, L * f, 4.0, L * 0.13, 1.1, 2, 1, {0.2, 0.2, 0.2});  // :2311
      for (double f : {0.12, 0.25, 0.48, 0.6}) gridWindow(out, e, L * f, 1.2, L * 0.09, 1.0, 2, 1, {0.2, 0.2, 0.2});  // :2312
      slab(out, e, L * 0.37, 0.04, 0, 1.0, 2.3, 0.05, G, WT);  // :2313
      slab(out, e, L * 0.84, 0.04, 0, L * 0.2, 3.2, 0.05, {0.3, 0.32, 0.33}, MT);  // :2314
      slab(out, e, L * 0.84, 0.04, 3.6, L * 0.2, 2.6, 0.05, {0.85, 0.85, 0.83}, MT);  // :2315
      const double R = 6.8 + 1.4;  // :2316
      prism(out, 0, 0, R, R + 0.6, 0.2, 8, {0.5, 0.52, 0.55}, MT);  // :2317
      prism(out, 0, 0, R + 0.6, R + 1.1, 0.4, 10, {0.5, 0.52, 0.55}, MT);  // :2318
    };
    return true;
  }
  return false;
}

// wharf-shops.ts:45 a row of lit bulbs from p0 to p1 about `step` apart (boxes)
inline void bulbs(MeshBuilder& out, const V3& p0, const V3& p1, double step, double s = 0.06, const Rgb& c = WARM) {
  const double L = jsHypot({p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]});  // :46
  const double n = jsMax(1, jsRound(L / step));  // :47
  for (int k = 0; k <= (int)n; k++) {  // :48
    const double t = k / n;
    box(out, p0[0] + (p1[0] - p0[0]) * t, p0[1] + (p1[1] - p0[1]) * t, p0[2] + (p1[2] - p0[2]) * t, s, s, s, c, EMIT);  // :50
  }
}

// wharf-shops.ts:2321 ALIOTO'S PLAZA
inline void aliotosPlaza(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);  // :2322
  const Rgb PAVE{0.66, 0.6, 0.52}, TIMBER{0.5, 0.38, 0.26}, GREEN{0.12, 0.38, 0.32};  // :2323
  capPolygon(out, ring, 0.08, PAVE, CT);  // :2324
  double cx = 0, cz = 0;  // :2325
  for (const P2& q : ring) { cx += q.x; cz += q.z; }
  cx /= ring.size(); cz /= ring.size();  // :2327
  const int front = edgeFacing(ring, 180);  // :2329
  for (int i = 0; i < (int)ring.size(); i++) {  // :2330
    if (i == front) continue;
    const Edge e = edgeAt(ring, i);  // :2332
    if (e.L < 2) continue;  // :2333
    slab(out, e, e.L / 2, -0.15, 1.0, e.L, 0.08, 0.12, TIMBER, WT);  // :2334
    for (double u = 0.2; u < e.L; u += 2) slab(out, e, u, -0.15, 0.08, 0.1, 1.0, 0.1, TIMBER, WT);  // :2335
  }
  const double hx = fit.hx * 0.7, hz = fit.hz * 0.7;  // :2338
  for (double x = -hx; x <= hx; x += 4.5) for (double z = -hz; z <= hz; z += 4) {  // :2339
    const double px = cx + x, pz = cz + z;  // :2340
    box(out, px, 0.78, pz, 0.9, 0.04, 0.4, TIMBER, WT);  // :2341
    for (double sz : {-0.65, 0.65}) box(out, px, 0.45, pz + sz, 0.9, 0.03, 0.15, TIMBER, WT);  // :2342
    for (double sx : {-0.7, 0.7}) box(out, px + sx, 0.4, pz, 0.05, 0.38, 0.6, {0.2, 0.2, 0.22}, MT);  // :2343
  }
  const V3 masts[4] = {{cx - fit.hx * 0.85, 0, cz - fit.hz * 0.85}, {cx + fit.hx * 0.85, 0, cz - fit.hz * 0.85}, {cx + fit.hx * 0.85, 0, cz + fit.hz * 0.85}, {cx - fit.hx * 0.85, 0, cz + fit.hz * 0.85}};  // :2347
  for (const V3& m : masts) tube(out, m, {m[0], 5.5, m[2]}, 0.07, 6, {0.2, 0.2, 0.22}, MT);  // :2348
  for (int k = 0; k < 4; k++) {  // :2349
    const V3 a = masts[k], b = masts[(k + 2) % 4];  // :2350
    bulbs(out, {a[0], 5.3, a[2]}, {(a[0] + b[0]) / 2, 4.6, (a[2] + b[2]) / 2}, 0.8);  // :2351
    bulbs(out, {(a[0] + b[0]) / 2, 4.6, (a[2] + b[2]) / 2}, {b[0], 5.3, b[2]}, 0.8);  // :2352
  }
  box(out, cx + fit.hx * 0.6, 1.3, cz + fit.hz * 0.6, 1.4, 1.3, 1.0, GREEN, WT);  // :2355
  box(out, cx + fit.hx * 0.6, 2.75, cz + fit.hz * 0.6, 1.7, 0.15, 1.3, {0.92, 0.9, 0.84}, WT);  // :2356
  const Edge e = edgeAt(ring, front);  // :2358
  slab(out, e, e.L / 2, 0.3, 2.0, 4.2, 0.9, 0.12, GREEN, MT);  // :2359
  { SignSpec ss; ss.type = "flat"; ss.text = "ALIOTO'S PLAZA"; ss.h = 0.4; ss.w = 3.9; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.97, 0.95, 0.88}; ss.lit = "front"; signAt(out, e, e.L / 2, 2.45, 0.38, ss); }  // sign :2360
  for (double d : {-1.9, 1.9}) slab(out, e, e.L / 2 + d, 0.3, 0, 0.12, 2.0, 0.12, {0.2, 0.2, 0.22}, MT);  // :2360
}

// wharf-shops.ts:2369 THE LAGOON OVERLOOK on Al Scoma Way
inline void lagoonOverlook(MeshBuilder& out, const Fit&) {
  const Rgb DECK{0.52, 0.42, 0.32}, STEEL{0.25, 0.27, 0.29};  // :2370
  box(out, 0, 0.12, 0, 8, 0.12, 4, DECK, WT);  // :2371
  box(out, 0, 1.05, 4, 8, 0.04, 0.05, STEEL, MT);  // :2372
  for (double x = -8; x <= 8.01; x += 2) box(out, x, 0.6, 4, 0.04, 0.48, 0.04, STEEL, MT);  // :2373
  for (double x : {-5.0, 0.0, 5.0}) { box(out, x, 0.45, 2.6, 1.0, 0.04, 0.22, DECK, WT); box(out, x, 0.23, 2.6, 0.06, 0.22, 0.15, STEEL, MT); }  // :2374
  for (double x : {-5.5, -1.8, 1.9, 5.6}) {  // :2376
    for (const auto& d : std::array<std::array<double, 2>, 4>{{{-1.4, -1.0}, {1.4, -1.0}, {-1.4, -3.4}, {1.4, -3.4}}}) box(out, x + d[0], 1.25, d[1], 0.03, 1.1, 0.03, {0.85, 0.85, 0.85}, MT);  // :2377
    box(out, x, 2.4, -2.2, 1.55, 0.05, 1.35, {0.97, 0.97, 0.95}, WT);  // :2378
    box(out, x, 0.85, -1.2, 1.3, 0.05, 0.4, {0.55, 0.75, 0.85}, MT);  // :2379
    for (int k = -1; k < 2; k++) box(out, x + k * 0.6, 0.95, -1.2, 0.18, 0.05, 0.1, k == 0 ? Rgb{0.85, 0.35, 0.2} : Rgb{0.7, 0.72, 0.75}, WT);  // :2380
    box(out, x, 0.42, -1.2, 1.3, 0.4, 0.4, {0.3, 0.45, 0.6}, WT);  // :2381
  }
  { SignSpec ss; ss.type = "flat"; ss.text = "FISH MARKET"; ss.h = 0.35; ss.w = 3.2; ss.face = "slab"; ss.weight = "bold"; ss.colour = Rgb{0.12, 0.3, 0.55}; ss.lit = "front"; sign(out, ss, signPoint(-1.8, 2.75, -0.8, 0.0)); }  // :2383
}

// wharf-shops.ts:2392 AT THE STREET'S LEVEL: lift the model to fit.grade and close the gap with a skirt
inline void graded(MeshBuilder& out, const Fit& fit, const std::function<void(MeshBuilder&, const Fit&)>& build, const Rgb& skirt = {0.42, 0.4, 0.38}) {
  const double g = fit.grade ? *fit.grade : 0;  // :2394
  if (std::fabs(g) < 0.1) { build(out, fit); return; }  // :2395
  const size_t v0 = out.positions.size() / 3, s0 = out.signs.size();  // :2396
  Fit f2 = fit;  // :2397
  f2.grade = 0;
  if (fit.groundAt) { const auto ga = fit.groundAt; f2.groundAt = [ga, g](double x, double z) { return ga(x, z) - g; }; }
  build(out, f2);
  for (size_t i = v0; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += g;  // :2398
  for (size_t i = s0; i < out.signs.size(); i++) out.signs[i].y += g;  // :2401 the signs go to their own list
  if (g > 0) { TowerFace f; f.kind = FaceKind::blank; f.wall = skirt; f.material = "concrete"; faceBand(out, towerRing(fit), 0, g + 0.05, f); }  // :2402
}

inline bool has(const std::string& key) {  // :2406 WHARF_SHOPS keys
  static const char* K[] = {"jeffersonAttractions", "aliotosPlaza", "lagoonOverlook", "jeffersonInNOut", "redWhiteBooth", "scomas", "memorialChapel", "grotto9",
    "capurros", "jefferson490", "aliotoLazio", "taylorCorner", "franciscanCrab", "chowderHut", "buenaVista", "castagnolas", "longshoremensHall", "cioppinos",
    "wharfStore", "wharfStoreWing", "franksFisherman", "generalStore", "leaseShed", "lousFishShack", "shellfishShed", "hardRockFront", "pumpingStation2",
    "dolphinClubBoathouse", "southEndRowingClub", "pretzelKiosk", "klamathPropellers", "pier45ShedA", "pier45ShedB", "pier45ShedD"};
  for (const char* k : K) if (key == k) return true;
  return false;
}

// wharf-shops.ts:2406 WHARF_SHOPS: every builder wrapped in graded()
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (!has(key)) return false;
  auto run = [&](const std::function<void(MeshBuilder&, const Fit&)>& f) { graded(out, fit, f); };
  if (key == "jeffersonAttractions") run(jeffersonAttractions);
  else if (key == "aliotosPlaza") run(aliotosPlaza);
  else if (key == "lagoonOverlook") run(lagoonOverlook);
  else if (key == "jeffersonInNOut") run(jeffersonInNOut);
  else if (key == "redWhiteBooth") run(redWhiteBooth);
  else if (key == "scomas") run(scomas);
  else if (key == "memorialChapel") run(memorialChapel);
  else if (key == "grotto9") run(grotto9);
  else if (key == "capurros") run(capurros);
  else if (key == "jefferson490") run(jefferson490);
  else if (key == "aliotoLazio") run(aliotoLazio);
  else if (key == "taylorCorner") run(taylorCorner);
  else if (key == "franciscanCrab") run(franciscanCrab);
  else if (key == "chowderHut") run(chowderHut);
  else if (key == "buenaVista") run(buenaVista);
  else if (key == "castagnolas") run(castagnolas);
  else if (key == "longshoremensHall") run(longshoremensHall);
  else if (key == "cioppinos") run(cioppinos);
  else if (key == "hardRockFront") run(hardRockFront);
  else if (key == "pumpingStation2") run(pumpingStation2);
  else if (key == "dolphinClubBoathouse") run([](MeshBuilder& o, const Fit& f) { boathouse(o, f, "DOLPHIN CLUB"); });
  else if (key == "southEndRowingClub") run([](MeshBuilder& o, const Fit& f) { boathouse(o, f, "Since 1877", "SOUTH END ROWING CLUB"); });
  else if (key == "pretzelKiosk") run(pretzelKiosk);
  else if (key == "klamathPropellers") run(klamathPropellers);
  else if (key == "pier45ShedA") run([](MeshBuilder& o, const Fit& f) { pier45Shed(o, f, "PIER 45", true); });
  else if (key == "pier45ShedB" || key == "pier45ShedD") run([](MeshBuilder& o, const Fit& f) { pier45Shed(o, f, "PIER 45", false); });
  else {
    ShopSpec sp;
    if (!wharfRowSpec(key, sp)) return false;
    run([&sp](MeshBuilder& o, const Fit& f) { wharfShop(o, f, sp); });
  }
  return true;
}

}  // namespace sf_wharf_shops_ts
}  // namespace geo
