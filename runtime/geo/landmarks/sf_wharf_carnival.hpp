// landmarks/sf/wharf-carnival.ts — Fisherman's Wharf carnival builders. Line-by-line; `// wharf-carnival.ts:N` tags.
// sign() is a documented no-op (signage.hpp), dropped. Not ported (blockers): pier39Footbridge (PIER39_BRIDGE_PATH, pier39BridgeY),
// wharfMarinaPier39/West/Lagoon -> wharfLagoon (marina boat, WHARF_DOCKS). sfCarousel39's turning part goes to
// MeshBuilder::rotors (its own mesh, spun by the renderer), as sf_batch_1006's windArrows.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "sf_wharf_kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_wharf_carnival_ts {
using namespace sf_wharf_kit;

inline const double SKYSTAR_HUB = 25.8;  // ferris.ts:44 SKYSTAR.hub
inline const double DECK_Y = 1.2;        // ferris.ts:59 DECK.y

// wharf-carnival.ts:103 THE FISHERMAN'S WHARF SIGN
inline void wharfSign(MeshBuilder& out, const Fit&) {
  const Rgb WOOD{0.36, 0.22, 0.13}, STEEL{0.66, 0.67, 0.68}, PILE{0.25, 0.2, 0.16};  // :104
  const Rgb ROPE{0.55, 0.47, 0.36}, CREAM{0.93, 0.9, 0.78}, INK{0.46, 0.17, 0.09}, IRON{0.2, 0.2, 0.21};  // :105
  const Rgb SHELL{0.93, 0.36, 0.14}, SHELLD{0.86, 0.27, 0.11}, CONC{0.6, 0.59, 0.56};  // :106
  const double WT = surfaceTag("clapboard"), MT = surfaceTag("metal"), CT = surfaceTag("concrete");  // :107
  (void)INK;
  const double H = (-135 * M_PI) / 180;  // :109
  const V3 n{jsSin(H), 0, jsCos(H)}, u{jsCos(H), 0, -jsSin(H)}, up{0, 1, 0};  // :110
  const V3 C{0, 5.9, 0};
  const double R = 2.25;  // :111
  auto P = [&](double a, double b, double d = 0) -> V3 { return add(add(add(C, u, a), up, b), n, d); };  // :112
  prism(out, 0, 0, 0, 0.55, 1.7, 20, CONC, CT);  // :113
  for (const auto& t : std::array<std::array<double, 3>, 3>{{{-0.25, 0.1, 10.6}, {0.28, 0.05, 11.4}, {0.02, -0.3, 10.1}}}) {  // :114
    const V3 off = add(mix(u, n, t[0], t[1]), {0, 0, 0});  // :115
    prism(out, off[0], off[2], 0.5, C[1] - R + 0.3, 0.27, 10, PILE, WT);  // :117
    prism(out, off[0], off[2], C[1] + R - 0.3, t[2], 0.27, 10, PILE, WT, 0.25);  // :118
  }
  for (const auto& yr : std::array<std::array<double, 3>, 2>{{{0.55, 3.55, 0.82}, {8.05, 9.4, 0.72}}}) {  // :122
    const double y0 = yr[0], y1 = yr[1], r = yr[2];
    for (double y = y0; y < y1 - 0.01; y += 0.17) {  // :123
      const double k = 0.9 + 0.1 * jsSin(y * 13);  // :124
      prism(out, 0, 0, y, jsMin(y1, y + 0.16), r + 0.04 * jsSin(y * 9), 14, {ROPE[0] * k, ROPE[1] * k, ROPE[2] * k}, WT);  // :125
    }
  }
  auto A = [&](double a, double b) -> V3 { return add(add({0, b, 0}, u, a), n, 0.88); };  // :129
  tube(out, A(0, 3.0), A(0, 1.75), 0.05, 6, IRON, MT);  // :130
  tube(out, A(-0.3, 2.7), A(0.3, 2.7), 0.04, 6, IRON, MT);  // :131
  for (double s : {-1.0, 1.0}) tube(out, A(0, 1.75), A(s * 0.42, 2.05), 0.05, 6, IRON, MT, 0.02);  // :132
  const V3 pl = A(0, 1.25);  // :133
  box(out, pl[0], pl[1], pl[2], 0.2, 0.25, 0.2, {0.45, 0.36, 0.2}, MT);  // :134
  const int SEG = 40;  // :136
  for (int i = 0; i < SEG; i++) {  // :137
    const double a0 = (i / (double)SEG) * M_PI * 2, a1 = ((i + 1) / (double)SEG) * M_PI * 2, am = (a0 + a1) / 2;  // :138
    auto q = [&](double a, double r, double d) -> V3 { return P(jsCos(a) * r, jsSin(a) * r, d); };  // :139
    struct Ring3 { double r0, r1; Rgb c; double tg; };
    for (const Ring3& rg : {Ring3{R - 0.32, R - 0.12, WOOD, WT}, Ring3{R - 0.12, R, STEEL, MT}}) {  // :140
      for (double d : {0.2, -0.2}) out.quad({{q(a0, rg.r0, d), q(a1, rg.r0, d), q(a1, rg.r1, d), q(a0, rg.r1, d)}}, d > 0 ? n : neg(n), UVQ, rg.c, rg.tg);  // :141
    }
    out.quad({{q(a0, R, -0.2), q(a1, R, -0.2), q(a1, R, 0.2), q(a0, R, 0.2)}}, mix(u, up, jsCos(am), jsSin(am)), UVQ, STEEL, MT);  // :144
  }
  for (int k = 0; k < 8; k++) {  // :146
    const double a = (k / 8.0) * M_PI * 2 + M_PI / 8;  // :147
    auto dir = [&](double r) -> V3 { return P(jsCos(a) * r, jsSin(a) * r, 0); };  // :148
    tube(out, dir(R - 0.05), dir(R + 0.35), 0.07, 8, WOOD, WT);  // :149
    tube(out, dir(R + 0.35), dir(R + 0.5), 0.07, 8, WOOD, WT, 0.11);  // :150
    tube(out, dir(R + 0.5), dir(R + 0.82), 0.11, 8, WOOD, WT, 0.06);  // :151
    tube(out, dir(R + 0.82), dir(R + 0.92), 0.08, 8, WOOD, WT, 0.03);  // :152
  }
  for (double side : {1.0, -1.0}) {  // :155
    const V3 nn{n[0] * side, 0, n[2] * side}, uu{u[0] * side, 0, u[2] * side};  // :156
    ellipse(out, add(C, nn, 0.1), uu, up, nn, R - 0.28, R - 0.28, 48, CREAM, CT);  // :158
    const V3 f = add(C, nn, 0.12);  // :158
    {
      SignSpec ss; ss.type = "flat"; ss.text = "FISHERMANS WHARF"; ss.hasRing = true; ss.ringBelow = "OF SAN FRANCISCO"; ss.h = 0.3; ss.w = (R - 0.3) * 2; ss.face = "didone"; ss.weight = "bold"; ss.colour = INK; ss.panel = CREAM; ss.lit = "front"; ss.tracking = 0.05;  // :158
      sign(out, ss, signPoint(f[0], f[1], f[2], side > 0 ? H : H + SIGN_PI));
    }
    crab(out, add(C, nn, 0.14), uu, up, nn, 1.5, SHELL, SHELLD, CT);  // :164
  }
}

// wharf-carnival.ts:172 The SKYSTAR WHEEL's standing parts
inline void skystarWheel(MeshBuilder& out, const Fit&) {
  const Rgb WHITE{0.93, 0.93, 0.92}, GREY{0.62, 0.62, 0.6}, DECKC{0.5, 0.5, 0.5}, RAIL{0.85, 0.85, 0.86};  // :173
  const Rgb PANEL{0.86, 0.84, 0.9}, RED{0.78, 0.12, 0.16}, VIOLET{0.55, 0.35, 0.95};  // :174
  const double MT = surfaceTag("metal"), CT = surfaceTag("concrete"), GL = surfaceTag("glass");  // :176
  const double HUB = SKYSTAR_HUB;  // :177
  for (double z : {-3.4, 3.4}) {  // :180
    const V3 top{0, HUB, z};  // :181
    for (double sx : {-1.0, 1.0}) {  // :182
      const V3 foot{sx * 12.5, 0.4, z * 1.7};  // :183
      tube(out, foot, top, 0.62, 10, WHITE, MT, 0.42);  // :184
      box(out, foot[0], 0.2, foot[2], 1.3, 0.4, 1.3, GREY, CT);  // :185
      const double t = 0.35;  // :187
      const V3 b{foot[0] + (top[0] - foot[0]) * t, foot[1] + (top[1] - foot[1]) * t, foot[2] + (top[2] - foot[2]) * t};  // :188
      tube(out, b, {0, b[1], b[2]}, 0.22, 8, WHITE, MT);  // :189
    }
    tube(out, {-12.5, 0.6, z * 1.7}, {12.5, 0.6, z * 1.7}, 0.3, 8, WHITE, MT);  // :191
    box(out, 0, HUB, z, 0.9, 0.9, 0.5, WHITE, MT);  // :192
  }
  tube(out, {0, HUB, -4.0}, {0, HUB, 4.0}, 0.5, 12, GREY, MT);  // :196
  const double DY = DECK_Y, X0 = -6, X1 = 6, Z0 = -5.5, Z1 = 3.5;  // :198
  box(out, 0, DY / 2, (Z0 + Z1) / 2, (X1 - X0) / 2, DY / 2, (Z1 - Z0) / 2, DECKC, CT);  // :199
  for (int k = 0; k < 6; k++) box(out, 0, (k + 0.5) * DY / 6, Z0 - 0.3 * (6 - k) + 0.15, 2.4, (k + 0.5) * DY / 12 + 0.01, 0.15, GREY, CT);  // :200
  for (const auto& s : std::array<std::array<double, 4>, 6>{{{X0, Z0, -2.4, Z0}, {2.4, Z0, X1, Z0}, {X1, Z0, X1, Z1}, {X0, Z0, X0, Z1}, {X0, Z1, -1.6, Z1}, {1.6, Z1, X1, Z1}}}) {  // :201
    const double ax = s[0], az = s[1], bx = s[2], bz = s[3];
    tube(out, {ax, DY + 1.05, az}, {bx, DY + 1.05, bz}, 0.04, 6, RAIL, MT);  // :202
    tube(out, {ax, DY + 0.55, az}, {bx, DY + 0.55, bz}, 0.025, 6, RAIL, MT);  // :203
    const double L = jsHypot({bx - ax, bz - az});  // :204
    for (double u = 0; u <= L + 0.01; u += 1.5) { const double t = L != 0 ? u / L : 0; tube(out, {ax + (bx - ax) * t, DY, az + (bz - az) * t}, {ax + (bx - ax) * t, DY + 1.05, az + (bz - az) * t}, 0.035, 6, RAIL, MT); }  // :205
  }
  const double CW = 11, CZ0 = -6, CZ1 = -14;  // :212
  auto crest = [&](double x, double zf) -> double { return 2.9 + 3.5 * jsCos((x / CW) * M_PI / 2) * (0.55 + 0.45 * zf); };  // :213
  const int NX = 14, NZ = 4;  // :214
  for (int i = 0; i < NX; i++) for (int j = 0; j < NZ; j++) {  // :215
    const double x0 = -CW + (2 * CW * i) / NX, x1 = -CW + (2 * CW * (i + 1)) / NX;  // :216
    const double f0 = (double)j / NZ, f1 = (double)(j + 1) / NZ;  // :217
    const double z0 = CZ0 + (CZ1 - CZ0) * f0, z1 = CZ0 + (CZ1 - CZ0) * f1;  // :218
    const std::array<V3, 4> q{{{x0, crest(x0, 1 - f0), z0}, {x1, crest(x1, 1 - f0), z0}, {x1, crest(x1, 1 - f1), z1}, {x0, crest(x0, 1 - f1), z1}}};  // :219
    out.quad(q, {0, 1, 0}, UVQ, PANEL, GL);  // :220
    out.quad({{q[1], q[0], q[3], q[2]}}, {0, -1, 0}, UVQ, (i + j) % 2 ? VIOLET : RED, EMIT);  // :221
  }
  for (int i = 0; i <= NX; i++) {  // :223
    const double x = -CW + (2 * CW * i) / NX;  // :224
    tube(out, {x, crest(x, 1), CZ0}, {x, crest(x, 0), CZ1}, 0.09, 6, WHITE, MT);  // :225
  }
  for (int i = 0; i < NX * 2; i++) {  // :227
    const double x0 = -CW + (CW * i) / NX, x1 = -CW + (CW * (i + 1)) / NX;  // :228
    tube(out, {x0, crest(x0, 0), CZ1}, {x1, crest(x1, 0), CZ1}, 0.16, 8, WHITE, MT);  // :229
    tube(out, {x0, crest(x0, 1), CZ0}, {x1, crest(x1, 1), CZ0}, 0.12, 8, WHITE, MT);  // :230
  }
  for (double x : {-CW, CW}) for (double z : {CZ0, CZ1}) tube(out, {x, 0, z}, {x, crest(x, z == CZ0 ? 1 : 0), z}, 0.14, 8, WHITE, MT);  // :234
  for (double x : {-4.5, 4.5}) tube(out, {x, 0, CZ1}, {x, crest(x, 0), CZ1}, 0.12, 8, WHITE, MT);  // :235
  for (const double side : {1.0, -1.0}) {  // :233
    SignSpec ss; ss.type = "flat"; ss.text = "SKYSTAR"; ss.h = 1.1; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{1.0, 0.84, 0.45}; ss.lit = "self"; ss.tracking = 0.35;
    sign(out, ss, signPoint(0, crest(0, 0) + 0.85, CZ1 + 0.2 * side, side > 0 ? SIGN_PI : 0.0));
  }
  tube(out, {-4.2, crest(0, 0) + 0.2, CZ1}, {4.2, crest(0, 0) + 0.2, CZ1}, 0.05, 6, WHITE, MT);  // :239
  box(out, -CW - 2.2, 1.3, CZ1 + 2, 1.4, 1.3, 1.2, WHITE, MT);  // :241
  box(out, -CW - 2.2, 2.75, CZ1 + 2, 1.6, 0.15, 1.4, RED, MT);  // :242
  box(out, -CW - 2.2, 1.6, CZ1 + 0.79, 1.0, 0.5, 0.02, {0.25, 0.3, 0.35}, GL);  // :243
  {  // :240
    SignSpec ss; ss.type = "flat"; ss.text = "TICKETS"; ss.h = 0.3; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{1, 1, 1}; ss.panel = RED; ss.lit = "back";
    sign(out, ss, signPoint(-CW - 2.2, 2.75, CZ1 + 0.58, SIGN_PI));
  }
}

// wharf-carnival.ts:251 PIER 39's GATE over the walkway in from the Embarcadero
inline void pier39Gate(MeshBuilder& out, const Fit&) {
  const Rgb TIMBER{0.38, 0.3, 0.22}, DARKT{0.27, 0.21, 0.16}, BLUE{0.18, 0.36, 0.72}, WHITE{0.95, 0.95, 0.93};  // :252
  const double WT = surfaceTag("clapboard"), MT = surfaceTag("metal");  // :253
  const double HALF = 6.2, TOP = 6.4;  // :254
  for (double sx : {-1.0, 1.0}) {  // :255
    box(out, sx * HALF, TOP / 2, 0, 0.32, TOP / 2, 0.32, TIMBER, WT);  // :256
    box(out, sx * HALF, 0.15, 0, 0.5, 0.15, 0.5, DARKT, WT);  // :257
    tube(out, {sx * HALF, TOP - 2.0, 0}, {sx * (HALF - 1.6), TOP - 0.4, 0}, 0.13, 4, DARKT, WT);  // :259
    for (double sz : {-1.0, 1.0}) {  // :261
      tube(out, {sx * 3.2, TOP + 2.25, sz * 0.25}, {sx * 3.2, TOP + 2.6, sz * 0.25}, 0.04, 6, {0.15, 0.15, 0.16}, MT);  // :262
      tube(out, {sx * 3.2, TOP + 2.6, sz * 0.25}, {sx * 3.2, TOP + 2.6, sz * 0.9}, 0.04, 6, {0.15, 0.15, 0.16}, MT);  // :263
      box(out, sx * 3.2, TOP + 2.52, sz * 0.95, 0.18, 0.08, 0.14, {0.15, 0.15, 0.16}, MT);  // :264
    }
  }
  box(out, 0, TOP - 0.15, -0.2, HALF + 0.7, 0.2, 0.14, TIMBER, WT);  // :269
  box(out, 0, TOP - 0.15, 0.2, HALF + 0.7, 0.2, 0.14, TIMBER, WT);  // :270
  box(out, 0, TOP + 1.05, 0, 4.9, 0.95, 0.12, WHITE, MT);  // :272
  box(out, 0, TOP + 1.05, 0, 4.75, 0.82, 0.16, BLUE, MT);  // :273
  for (const double side : {1.0, -1.0}) {  // :273
    SignSpec ss; ss.type = "flat"; ss.text = "PIER 39"; ss.h = 1.0; ss.face = "didone"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "front"; ss.tracking = 0.08;  // :274
    sign(out, ss, signPoint(0, TOP + 1.0, side * 0.2, side > 0 ? 0.0 : SIGN_PI));
  }
}

// wharf-carnival.ts:305 The SAN FRANCISCO CAROUSEL at the end of Pier 39 (the turning decks and horses go to MeshBuilder::rotors)
inline void sfCarousel39(MeshBuilder& out, const Fit& fit) {
  const double R = jsMax(4.5, jsMin(fit.hx, fit.hz)) - 0.2;  // :306
  const Rgb BLUE{0.2, 0.42, 0.78}, WHITE{0.96, 0.95, 0.92}, GOLD{0.88, 0.7, 0.28}, RED{0.82, 0.14, 0.16};  // :307
  const Rgb CREAM{0.94, 0.88, 0.72}, DECK{0.55, 0.4, 0.28};  // :308
  const double MT = surfaceTag("metal"), WT = surfaceTag("clapboard");  // :309
  const double UP = 4.2, TOP = 8.2;  // :310
  prism(out, 0, 0, 0, 0.35, R + 0.6, 32, {0.62, 0.6, 0.56}, surfaceTag("concrete"));  // :312
  for (int k = 0; k < 16; k++) {  // :313
    const double a = (k / 16.0) * M_PI * 2;  // :314
    tube(out, {jsSin(a) * (R + 0.35), 0.35, jsCos(a) * (R + 0.35)}, {jsSin(a) * (R + 0.35), TOP, jsCos(a) * (R + 0.35)}, 0.09, 8, k % 2 ? GOLD : WHITE, MT);  // :315
  }
  for (const auto& yy : std::array<std::array<double, 2>, 2>{{{UP - 0.9, UP}, {TOP - 1.1, TOP}}}) {  // :319
    const double y0 = yy[0], y1 = yy[1];
    const int N = 32;  // :320
    for (int k = 0; k < N; k++) {  // :321
      const double a0 = ((double)k / N) * M_PI * 2, a1 = ((double)(k + 1) / N) * M_PI * 2, am = (a0 + a1) / 2;  // :322
      auto q = [&](double a, double y) -> V3 { return {jsSin(a) * (R + 0.5), y, jsCos(a) * (R + 0.5)}; };  // :323
      const Rgb panel = k % 4 == 0 ? RED : k % 4 == 2 ? BLUE : CREAM;  // :324
      out.quad({{q(a0, y0), q(a1, y0), q(a1, y1), q(a0, y1)}}, {jsSin(am), 0, jsCos(am)}, UVQ, panel, WT);  // :325
      out.quad({{q(a0, y1 - 0.08), q(a1, y1 - 0.08), q(a1, y1 + 0.06), q(a0, y1 + 0.06)}}, {jsSin(am), 0, jsCos(am)}, UVQ, GOLD, MT);  // :326
      out.quad({{q(a0, y0 - 0.06), q(a1, y0 - 0.06), q(a1, y0 + 0.08), q(a0, y0 + 0.08)}}, {jsSin(am), 0, jsCos(am)}, UVQ, GOLD, MT);  // :327
      const V3 b = q(am, (y0 + y1) / 2);  // :328
      box(out, b[0] * 1.012, b[1], b[2] * 1.012, 0.06, 0.06, 0.06, {1, 0.92, 0.6}, EMIT);  // :329
    }
  }
  prism(out, 0, 0, UP - 0.95, UP - 0.75, R + 0.5, 32, DECK, WT);  // :334
  const int SEG = 24;  // :336
  for (int k = 0; k < SEG; k++) {  // :337
    const double a0 = ((double)k / SEG) * M_PI * 2, a1 = ((double)(k + 1) / SEG) * M_PI * 2, am = (a0 + a1) / 2;  // :338
    auto rim = [&](double a) -> V3 { return {jsSin(a) * (R + 0.9), TOP, jsCos(a) * (R + 0.9)}; };  // :339
    auto mid = [&](double a) -> V3 { return {jsSin(a) * (R * 0.5), TOP + 1.7, jsCos(a) * (R * 0.5)}; };  // :340
    const V3 apex{0, TOP + 3.6, 0};  // :341
    const Rgb col = k % 2 ? BLUE : WHITE;  // :342
    out.quad({{rim(a0), rim(a1), mid(a1), mid(a0)}}, {jsSin(am) * 0.6, 1, jsCos(am) * 0.6}, UVQ, col, WT);  // :343
    out.quad({{mid(a0), mid(a1), apex, apex}}, {jsSin(am) * 0.9, 1, jsCos(am) * 0.9}, UVQ, col, WT);  // :344
    const V3 v{jsSin(am) * (R + 0.92), TOP - 0.45, jsCos(am) * (R + 0.92)};  // :346
    out.quad({{rim(a0), rim(a1), v, v}}, {jsSin(am), 0, jsCos(am)}, UVQ, GOLD, MT);  // :347
  }
  tube(out, {0, TOP + 3.5, 0}, {0, TOP + 5.2, 0}, 0.06, 6, GOLD, MT);  // :350
  lozenge(out, {0, TOP + 3.75, 0}, {1, 0, 0}, {0, 0, 1}, {0, 1, 0}, 0.32, 0.32, 0.3, RED, MT, 12);  // :351
  out.quad({{{0, TOP + 5.15, 0}, {1.1, TOP + 4.95, 0.1}, {1.1, TOP + 4.95, 0.1}, {0, TOP + 4.7, 0}}}, {0, 0, 1}, UVQ, RED, WT);  // :352
  out.quad({{{0, TOP + 5.15, 0}, {0, TOP + 4.7, 0}, {1.1, TOP + 4.95, 0.1}, {1.1, TOP + 4.95, 0.1}}}, {0, 0, -1}, UVQ, WHITE, WT);  // :353
  // :358 what turns: both decks, the horses on their brass poles (two rings below, one above), the mirrored centre column
  Rotor rot; MeshBuilder& turn = *rot.mb;
  const Rgb BRASS{0.86, 0.72, 0.36};  // :308
  prism(turn, 0, 0, 0.35, 0.55, R, 32, DECK, WT);  // :359
  prism(turn, 0, 0, UP - 0.75, UP - 0.6, R - 0.2, 32, DECK, WT);  // :360
  prism(turn, 0, 0, 0.55, TOP - 0.3, 1.2, 12, CREAM, WT);  // :361
  for (const double y : {1.6, UP + 1.6}) prism(turn, 0, 0, y, y + 1.0, 1.24, 12, Rgb{0.75, 0.82, 0.88}, surfaceTag("glass"));  // :362
  const Rgb coats[5] = {{0.95, 0.94, 0.9}, {0.55, 0.36, 0.22}, {0.25, 0.2, 0.18}, {0.92, 0.82, 0.62}, {0.7, 0.7, 0.72}};  // :363
  const Rgb saddles[5] = {RED, BLUE, {0.2, 0.55, 0.35}, GOLD, {0.6, 0.2, 0.55}};  // :364
  int n = 0;
  const double rings[3][3] = {{R - 0.8, 14, 0.55}, {R - 2.1, 10, 0.55}, {R - 1.0, 12, UP - 0.6}};  // :366
  for (const auto& rg : rings) {
    const double rr = rg[0], cnt = rg[1], floor = rg[2];
    for (int k = 0; k < cnt; k++) {  // :367
      const double a = ((k + (floor > 1 ? 0.5 : rr < R - 1.5 ? 0.25 : 0)) / cnt) * M_PI * 2;  // :368
      const double x = jsSin(a) * rr, z = jsCos(a) * rr;  // :369
      const double bob = 0.25 * jsSin(k * 1.9 + rr);  // :371
      tube(turn, {x, floor, z}, {x, floor + 3.1, z}, 0.035, 6, BRASS, MT);  // :372
      horse(turn, x, floor + 0.35 + bob, z, jsAtan2(-jsSin(a), jsCos(a)), coats[n % 5], saddles[n % 5], WT);  // :374
      n++;
    }
  }
  rot.x = 0; rot.y = 0; rot.z = 0; rot.nx = 0; rot.ny = 1; rot.nz = 0; rot.rpm = 3;  // :379
  out.rotors.push_back(rot);
}

// wharf-carnival.ts:385 The STAGE on the Pier 39 carousel plaza, and the booths round it
inline void pier39Stage(MeshBuilder& out, const Fit&) {
  const Rgb BLUE{0.18, 0.4, 0.78}, WHITE{0.97, 0.96, 0.93}, GOLD{0.92, 0.74, 0.25}, RED{0.84, 0.16, 0.18};  // :386
  const Rgb YEL{0.98, 0.82, 0.2}, DECK{0.4, 0.3, 0.22}, DARK{0.12, 0.13, 0.16};  // :387
  const double MT = surfaceTag("metal"), WT = surfaceTag("clapboard");  // :388
  box(out, 0, 0.5, 0, 3.6, 0.5, 2.4, DECK, WT);  // :390
  box(out, 0, 0.9, -2.45, 3.6, 0.1, 0.05, YEL, WT);  // :391
  box(out, 0, 2.6, 2.3, 3.4, 1.6, 0.1, DARK, WT);  // :392
  for (double x : {-3.5, 3.5}) for (double z : {-2.3, 2.3}) tube(out, {x, 1, z}, {x, 4.4, z}, 0.12, 8, z < 0 ? YEL : BLUE, MT);  // :393
  const int SEG = 16;  // :394
  auto corner = [&](int k) -> V3 {  // :395
    const double t = (double)k / SEG;
    const double side = jsMin(3, std::floor(t * 4)), f = t * 4 - side;  // :396
    static const double pts[4][2] = {{-3.7, -2.5}, {3.7, -2.5}, {3.7, 2.5}, {-3.7, 2.5}};  // :397
    const double* a = pts[(int)side];
    const double* b = pts[((int)side + 1) % 4];  // :398
    return {a[0] + (b[0] - a[0]) * f, 4.4, a[1] + (b[1] - a[1]) * f};  // :399
  };
  for (int k = 0; k < SEG; k++) {  // :401
    const V3 p0 = corner(k), p1 = corner(k + 1);  // :402
    out.quad({{p0, p1, {0, 6.6, 0}, {0, 6.6, 0}}}, {p0[0] + p1[0], 6, p0[2] + p1[2]}, UVQ, k % 2 ? BLUE : WHITE, WT);  // :403
    const V3 m{(p0[0] + p1[0]) / 2, 3.95, (p0[2] + p1[2]) / 2};  // :405
    out.quad({{p0, p1, {p1[0], 4.1, p1[2]}, {p0[0], 4.1, p0[2]}}}, {p0[0] + p1[0], 0, p0[2] + p1[2]}, UVQ, RED, WT);  // :406
    out.quad({{{p0[0], 4.1, p0[2]}, {p1[0], 4.1, p1[2]}, m, m}}, {p0[0] + p1[0], 0, p0[2] + p1[2]}, UVQ, GOLD, MT);  // :407
  }
  tube(out, {0, 6.5, 0}, {0, 7.6, 0}, 0.05, 6, GOLD, MT);  // :409
  lozenge(out, {0, 6.7, 0}, {1, 0, 0}, {0, 0, 1}, {0, 1, 0}, 0.2, 0.2, 0.2, GOLD, MT, 10);  // :410
  out.quad({{{0, 7.55, 0}, {0.8, 7.4, 0}, {0.8, 7.4, 0}, {0, 7.2, 0}}}, {0, 0, 1}, UVQ, RED, WT);  // :411
  out.quad({{{0, 7.55, 0}, {0, 7.2, 0}, {0.8, 7.4, 0}, {0.8, 7.4, 0}}}, {0, 0, -1}, UVQ, RED, WT);  // :412
  box(out, 0, 4.75, -2.55, 1.6, 0.35, 0.06, BLUE, WT);  // :414
  {  // :415
    SignSpec ss; ss.type = "flat"; ss.text = "PIER 39"; ss.h = 0.4; ss.face = "didone"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "front";
    sign(out, ss, signPoint(0, 4.72, -2.62, SIGN_PI));
  }
  for (double sx : {-1.0, 1.0}) {  // :417
    const double bx = sx * 6.2, bz = -0.5;  // :418
    for (int k = 0; k < 8; k++) {  // :419
      const double a0 = (k / 8.0) * M_PI * 2, a1 = ((k + 1) / 8.0) * M_PI * 2;  // :420
      auto q = [&](double a, double y) -> V3 { return {bx + jsSin(a) * 1.1, y, bz + jsCos(a) * 1.1}; };  // :421
      out.quad({{q(a0, 0), q(a1, 0), q(a1, 2.4), q(a0, 2.4)}}, {jsSin((a0 + a1) / 2), 0, jsCos((a0 + a1) / 2)}, UVQ, k % 2 ? RED : WHITE, WT);  // :422
      out.quad({{q(a0, 2.4), q(a1, 2.4), {bx, 3.9, bz}, {bx, 3.9, bz}}}, {jsSin((a0 + a1) / 2), 0.8, jsCos((a0 + a1) / 2)}, UVQ, k % 2 ? BLUE : YEL, WT);  // :423
    }
    box(out, bx, 1.4, bz - 1.08, 0.5, 0.35, 0.03, {0.25, 0.3, 0.35}, surfaceTag("glass"));  // :425
    tube(out, {bx, 3.85, bz}, {bx, 4.7, bz}, 0.03, 5, GOLD, MT);  // :426
    out.quad({{{bx, 4.65, bz}, {bx + 0.55, 4.5, bz}, {bx + 0.55, 4.5, bz}, {bx, 4.35, bz}}}, {0, 0, 1}, UVQ, sx > 0 ? RED : BLUE, WT);  // :427
    out.quad({{{bx, 4.65, bz}, {bx, 4.35, bz}, {bx + 0.55, 4.5, bz}, {bx + 0.55, 4.5, bz}}}, {0, 0, -1}, UVQ, sx > 0 ? RED : BLUE, WT);  // :428
  }
}

// wharf-carnival.ts:624 BOUDIN BAKERY & MUSEUM
inline void boudinBakery(MeshBuilder& out, const Fit& fit) {
  const double H = 8.5, G = 4.6;  // :625
  const Rgb WALL{0.56, 0.58, 0.57}, BATTEN{0.44, 0.46, 0.46}, STEEL{0.22, 0.24, 0.25}, RED{0.74, 0.12, 0.12};  // :626
  const Rgb ROOF{0.34, 0.36, 0.37}, GLASSC{0.26, 0.3, 0.32};  // :627
  const double WT = surfaceTag("clapboard"), MT = surfaceTag("metal"), GT = surfaceTag("glass");  // :628
  {
    Fit f2 = fit; f2.height = H;  // :629
    TowerSpec sp; sp.height = H;
    BaseSpec bs; bs.height = G;  // :631
    bs.face.kind = FaceKind::curtain; bs.face.wall = STEEL; bs.face.glass = Rgb{0.3, 0.32, 0.3}; bs.face.pitch = 2.6; bs.face.floor = G; bs.face.material = "glass";
    sp.base = bs;
    Tier t; t.to = 1;  // :632
    t.face.kind = FaceKind::punched; t.face.wall = WALL; t.face.glass = GLASSC; t.face.pitch = 3.2; t.face.floor = H - G; t.face.solid = 0.5; t.face.material = "clapboard";
    sp.tiers.push_back(t);
    Crown cr; cr.kind = "flat"; sp.crown = cr;  // :633
    tower(out, f2, sp);
  }
  const Ring ring = towerRing(fit);  // :636
  const Rgb PIER{0.78, 0.76, 0.71};  // :638
  for (int i = 0; i < (int)ring.size(); i++) {  // :639
    const EdgeAt e = edgeAt(ring, i);  // :640
    if (e.L < 2) continue;  // :641
    for (double u = 0.25; u < e.L; u += 0.45) {  // :642
      const double x = e.a.x + e.tx * u + e.nx * 0.03, z = e.a.z + e.tz * u + e.nz * 0.03;  // :643
      box(out, x, (G + H) / 2, z, 0.025, (H - G) / 2, 0.025, BATTEN, MT);  // :644
    }
    const double n = jsMax(1, jsRound(e.L / 8));  // :646
    for (int k = 0; k <= (int)n; k++) {  // :647
      const double u = (e.L * k) / n, x = e.a.x + e.tx * u + e.nx * 0.25, z = e.a.z + e.tz * u + e.nz * 0.25;  // :648
      box(out, x, H / 2, z, std::fabs(e.tx) * 0.45 + std::fabs(e.nx) * 0.25, H / 2, std::fabs(e.tz) * 0.45 + std::fabs(e.nz) * 0.25, PIER, surfaceTag("concrete"));  // :649
    }
  }
  const bool along = fit.hx >= fit.hz;  // :659
  const double HX = along ? fit.hx : fit.hz, HZ = along ? fit.hz : fit.hx;  // :660
  auto ax = [&](const P2& q) -> double { return along ? q.x : q.z; };  // :661
  auto cr = [&](const P2& q) -> double { return along ? q.z : q.x; };
  auto extent = [&](const std::vector<double>& lines, bool across, double mn) -> std::array<double, 2> {  // :665
    double lo = -INFINITY, hi = INFINITY;  // :666
    for (double c : lines) {  // :667
      std::vector<double> xs;  // :668
      for (int i = 0; i < (int)ring.size(); i++) {  // :669
        const P2 p = ring[i], q = ring[(i + 1) % ring.size()];  // :670
        double ap, aq, cp, cq;  // :671
        if (across) { ap = cr(p); aq = cr(q); cp = ax(p) - c; cq = ax(q) - c; } else { ap = ax(p); aq = ax(q); cp = cr(p) - c; cq = cr(q) - c; }
        if ((cp < 0) != (cq < 0)) xs.push_back(ap + ((aq - ap) * cp) / (cp - cq));  // :672
      }
      if (xs.size() < 2) continue;  // :674
      const double mxv = *std::max_element(xs.begin(), xs.end()), mnv = *std::min_element(xs.begin(), xs.end());
      if (mxv - mnv < mn) continue;
      lo = jsMax(lo, mnv); hi = jsMin(hi, mxv);  // :675
    }
    if (std::isfinite(lo) && std::isfinite(hi) && hi - lo > mn) return {lo, hi};  // :677
    return across ? std::array<double, 2>{-HZ, HZ} : std::array<double, 2>{-HX, HX};
  };
  std::vector<double> l1, l2;
  for (double t : {-0.7, -0.5, -0.3, -0.1, 0.1, 0.3, 0.5, 0.7}) l1.push_back(t * HZ);  // :679
  const auto xr = extent(l1, false, HX);
  const double x0 = xr[0], x1 = xr[1];
  for (double t : {0.1, 0.25, 0.4, 0.5, 0.6, 0.75, 0.9}) l2.push_back(x0 + (x1 - x0) * t);  // :680
  const auto zr = extent(l2, true, HZ);
  const double z0 = zr[0], z1 = zr[1];
  const double XC = (x0 + x1) / 2, LB = (x1 - x0) / 2, ZC = (z0 + z1) / 2;  // :681
  const double L = LB + 0.8, W = (z1 - z0) / 2 + 0.8, RISE = W * 0.75;  // :682
  auto P = [&](double a, double w, double y) -> V3 { return along ? V3{XC + a, y, ZC + w} : V3{ZC + w, y, XC + a}; };  // :683
  for (double sd : {-1.0, 1.0}) {  // :684
    out.quad({{P(-L, sd * W, H), P(L, sd * W, H), P(L, 0, H + RISE), P(-L, 0, H + RISE)}}, along ? V3{0, W, sd * RISE} : V3{sd * RISE, W, 0}, UVQ, ROOF, MT);  // :686
    out.quad({{P(-L, sd * W, H - 0.15), P(-L, 0, H + RISE - 0.15), P(L, 0, H + RISE - 0.15), P(L, sd * W, H - 0.15)}}, {0, -1, 0}, UVQ, STEEL, MT);  // :687
  }
  for (double end : {-1.0, 1.0}) {  // :689
    const double e = end * LB;  // :690
    const V3 nrm = along ? V3{end, 0, 0} : V3{0, 0, end};  // :691
    out.quad({{P(e, -W + 0.8, H), P(e, W - 0.8, H), P(e, 0, H + RISE - 0.6), P(e, 0, H + RISE - 0.6)}}, nrm, UVQ, WALL, WT);  // :693
    const double GH = RISE - 0.6;
    auto half = [&](double y) -> double { return (W - 0.8) * (1 - (y - H) / GH) - 0.6; };  // :697
    const double g0 = H + 0.3, g1 = H + GH * 0.7;  // :698
    const double gx = e + end * 0.05;  // :699
    out.quad({{P(gx, -half(g0), g0), P(gx, half(g0), g0), P(gx, half(g1), g1), P(gx, -half(g1), g1)}}, nrm, UVQ, {0.32, 0.36, 0.38}, GT);  // :700
    for (int c = -3; c <= 3; c++) {  // :701
      const double w = (half(g0) * c) / 3, top = jsMin(g1, H + GH * (1 - (std::fabs(w) + 0.6) / (W - 0.8)));  // :702
      if (top < g0 + 0.3) continue;  // :703
      const V3 a = P(gx + end * 0.03, w, (g0 + top) / 2);  // :704
      box(out, a[0], a[1], a[2], along ? 0.04 : 0.06, (top - g0) / 2, along ? 0.06 : 0.04, STEEL, MT);  // :705
    }
    for (int r = 0; r <= 4; r++) { const double y = g0 + ((g1 - g0) * r) / 4; const V3 a = P(gx + end * 0.03, 0, y); box(out, a[0], y, a[2], along ? 0.04 : half(y), 0.05, along ? half(y) : 0.04, STEEL, MT); }  // :707
  }
  for (double sd : {-1.0, 1.0}) {  // :710
    out.quad({{P(-L * 0.8, sd * 1.6, H + RISE - 1.2), P(L * 0.8, sd * 1.6, H + RISE - 1.2), P(L * 0.8, sd * 1.6, H + RISE + 0.6), P(-L * 0.8, sd * 1.6, H + RISE + 0.6)}}, along ? V3{0, 0, sd} : V3{sd, 0, 0}, UVQ, {0.3, 0.34, 0.37}, GT);  // :711
    out.quad({{P(-L * 0.8, sd * 2.0, H + RISE + 0.6), P(L * 0.8, sd * 2.0, H + RISE + 0.6), P(L * 0.8, 0, H + RISE + 1.2), P(-L * 0.8, 0, H + RISE + 1.2)}}, along ? V3{0, 1, sd * 0.4} : V3{sd * 0.4, 1, 0}, UVQ, ROOF, MT);  // :712
  }
  for (double k : {-1.0, 0.0, 1.0}) {  // :717
    const V3 q = P(k * 5, 0, 0);  // :718
    box(out, q[0], H + RISE + 1.4, q[2], 0.08, 0.9, 0.08, STEEL, MT);  // :719
  }
  const V3 rs = P(0, 0, H + RISE);  // :713
  for (const double side : {1.0, -1.0}) {  // :717
    SignSpec ss; ss.type = "flat"; ss.text = "BOUDIN"; ss.h = 2.4; ss.w = 13; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.lit = "self"; ss.tracking = 0.05;  // :718
    sign(out, ss, signPoint(rs[0] + (along ? 0 : side * 0.15), H + RISE + 2.6, rs[2] + (along ? side * 0.15 : 0), along ? (side > 0 ? 0.0 : SIGN_PI) : (side > 0 ? SIGN_PI / 2 : -SIGN_PI / 2)));  // :719
  }
  int front = 0;
  double bestL = 0;  // :726
  for (int i = 0; i < (int)ring.size(); i++) { const EdgeAt e = edgeAt(ring, i); if (e.nz < -0.3 && e.L > bestL) { bestL = e.L; front = i; } }  // :727
  for (int i = 0; i < (int)ring.size(); i++) {  // :728
    const EdgeAt e = edgeAt(ring, i);  // :729
    if (e.L < 6) continue;  // :730
    const double n = jsMax(1, jsRound(e.L / 4.5)), bw = e.L / n;  // :731
    auto at = [&](double u, double y, double o) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };  // :732
    for (int k = 0; k < (int)n; k++) {  // :733
      const double u0 = k * bw + 0.35, u1 = (k + 1) * bw - 0.35;  // :734
      out.quad({{at(u0, G - 0.4, 0.05), at(u1, G - 0.4, 0.05), at(u1, G - 1.2, 1.4), at(u0, G - 1.2, 1.4)}}, {e.nx * 0.6, 0.8, e.nz * 0.6}, UVQ, RED, WT);  // :735
      out.quad({{at(u0, G - 1.2, 1.4), at(u1, G - 1.2, 1.4), at(u1, G - 1.45, 1.4), at(u0, G - 1.45, 1.4)}}, {e.nx, 0, e.nz}, UVQ, RED, WT);  // :736
    }
    if (i == front) {  // :738
      out.quad({{at(e.L * 0.25, G + 0.15, 0), at(e.L * 0.75, G + 0.15, 0), at(e.L * 0.75, G + 0.15, 1.6), at(e.L * 0.25, G + 0.15, 1.6)}}, {0, 1, 0}, UVQ, {0.4, 0.38, 0.35}, WT);  // :739
      out.quad({{at(e.L * 0.25, G - 0.2, 1.6), at(e.L * 0.75, G - 0.2, 1.6), at(e.L * 0.75, G + 0.35, 1.6), at(e.L * 0.25, G + 0.35, 1.6)}}, {e.nx, 0, e.nz}, UVQ, RED, WT);  // :740
      const V3 mid = at(e.L * 0.5, G + 0.07, 1.64);  // :741
      SignSpec ss; ss.type = "flat"; ss.text = "Restaurant & Bar Upstairs"; ss.h = 0.22; ss.face = "roman"; ss.colour = Rgb{0.96, 0.94, 0.88}; ss.lit = "front";  // :742
      sign(out, ss, signPoint(mid[0], mid[1], mid[2], e.heading));
    }
  }
}

// wharf-carnival.ts:748 BOUDIN's SILO at Jefferson and Taylor
inline void boudinSilo(MeshBuilder& out, const Fit&) {
  const double R = 3.0, TOP = 18;  // :749
  const Rgb WHITE{0.93, 0.92, 0.88}, RED{0.74, 0.12, 0.12}, CREAM{0.95, 0.9, 0.76}, GOLD{0.86, 0.68, 0.28};  // :750
  const double CT = surfaceTag("concrete"), MT = surfaceTag("metal");  // :751
  prism(out, 0, 0, 0, TOP, R, 28, WHITE, CT);  // :752
  prism(out, 0, 0, TOP, TOP + 0.6, R * 0.85, 28, WHITE, CT, R * 0.4);  // :753
  for (int k = 0; k < 16; k++) {  // :754
    const double a = (k / 16.0) * M_PI * 2;  // :755
    tube(out, {jsSin(a) * (R + 0.1), TOP, jsCos(a) * (R + 0.1)}, {jsSin(a) * (R + 0.1), TOP + 1.1, jsCos(a) * (R + 0.1)}, 0.03, 4, {0.85, 0.85, 0.85}, MT);  // :756
  }
  for (int k = 0; k < 24; k++) {  // :758
    const double a0 = (k / 24.0) * M_PI * 2, a1 = ((k + 1) / 24.0) * M_PI * 2;  // :759
    tube(out, {jsSin(a0) * (R + 0.1), TOP + 1.1, jsCos(a0) * (R + 0.1)}, {jsSin(a1) * (R + 0.1), TOP + 1.1, jsCos(a1) * (R + 0.1)}, 0.04, 4, {0.85, 0.85, 0.85}, MT);  // :760
  }
  for (double face : {M_PI * 1.25, M_PI * 0.75}) {  // :764
    const V3 n{jsSin(face), 0, jsCos(face)}, u{jsCos(face), 0, -jsSin(face)}, up{0, 1, 0};  // :765
    const V3 c{n[0] * (R + 0.05), 12.5, n[2] * (R + 0.05)};  // :766
    lozenge(out, c, u, up, n, 2.1, 1.5, 0.12, RED, CT, 28);  // :767
    ellipse(out, add(c, n, 0.08), u, up, n, 1.6, 1.05, 28, CREAM, CT);  // :768
    for (int k = -3; k <= 3; k++) tube(out, add(add(c, n, 0.1), add({0, -2.2, 0}, u, -2.35 + k * 0.06)), add(add(c, n, 0.1), add({0, 1.6, 0}, u, -2.35 + k * 0.12)), 0.05, 4, GOLD, CT);  // :769
    {
      SignSpec s1; s1.type = "flat"; s1.text = "BOUDIN"; s1.h = 0.5; s1.face = "didone"; s1.weight = "bold"; s1.colour = RED; s1.panel = CREAM; s1.lit = "front";  // :769
      sign(out, s1, signPoint(c[0] + n[0] * 0.12, 12.85, c[2] + n[2] * 0.12, face));
      SignSpec s2; s2.type = "flat"; s2.text = "SOURDOUGH"; s2.h = 0.32; s2.face = "didone"; s2.weight = "bold"; s2.colour = RED; s2.panel = CREAM; s2.lit = "front";  // :770
      sign(out, s2, signPoint(c[0] + n[0] * 0.12, 12.05, c[2] + n[2] * 0.12, face));
    }
  }
}

// wharf-carnival.ts:780 A SIDEWALK CRAB STAND on Jefferson
inline void crabStand(MeshBuilder& out, const Fit&) {
  const Rgb STEEL{0.5, 0.52, 0.54}, ICE{0.82, 0.88, 0.9}, RED{0.88, 0.3, 0.14}, DARKR{0.7, 0.18, 0.1};  // :781
  const double MT = surfaceTag("metal"), WT = surfaceTag("clapboard");  // :782
  const double W = 2.6, D = 1.1;  // :783
  box(out, 0, 0.5, 0, W, 0.5, D, STEEL, MT);  // :785
  box(out, 0, 1.03, -0.3, W - 0.1, 0.03, D - 0.45, ICE, MT);  // :786
  for (int k = 0; k < 9; k++) {  // :787
    const double x = -W + 0.35 + (k * (2 * W - 0.7)) / 8, z = -0.35 + (k % 2) * 0.25;  // :788
    lozenge(out, {x, 1.14, z}, {1, 0, 0}, {0, 0, 1}, {0, 1, 0}, 0.24, 0.17, 0.12, k % 3 ? RED : DARKR, MT, 10);  // :789
    for (double sd : {-1.0, 1.0}) tube(out, {x + sd * 0.12, 1.1, z + 0.05}, {x + sd * 0.24, 1.08, z + 0.12}, 0.025, 4, RED, MT);  // :790
  }
  for (int k = 0; k < 8; k++) prism(out, -W + 0.4 + k * 0.6, 0.55, 1.06, 1.22, 0.07, 8, {0.95, 0.75, 0.66}, MT, 0.09);  // :794
  for (double x : {-1.3, 1.1}) {  // :796
    prism(out, x, 1.6, 0, 0.75, 0.45, 12, {0.2, 0.2, 0.21}, MT);  // :797
    prism(out, x, 1.6, 0.75, 1.55, 0.55, 16, STEEL, MT);  // :798
    prism(out, x + 0.15, 1.6, 1.58, 1.62, 0.5, 16, {0.62, 0.63, 0.64}, MT);  // :799
    for (int k = 0; k < 3; k++) lozenge(out, {x + jsSin(k * 1.7) * 0.12, 1.8 + k * 0.28, 1.6 + jsCos(k) * 0.1}, {1, 0, 0}, {0, 1, 0}, {0, 0, -1}, 0.18 - k * 0.04, 0.12 - k * 0.025, 0.12, {0.88, 0.9, 0.92}, 0, 10);  // :800
  }
  for (double x : {-W - 0.1, W + 0.1}) for (double z : {-D - 0.2, 2.4}) tube(out, {x, 0, z}, {x, 2.7, z}, 0.04, 6, STEEL, MT);  // :804
  for (int k = 0; k < 10; k++) {  // :805
    const double x0 = -W - 0.2 + (k * (2 * W + 0.4)) / 10, x1 = x0 + (2 * W + 0.4) / 10;  // :806
    out.quad({{{x0, 2.6, -D - 0.5}, {x1, 2.6, -D - 0.5}, {x1, 2.95, 2.5}, {x0, 2.95, 2.5}}}, {0, 1, -0.1}, UVQ, k % 2 ? Rgb{0.96, 0.96, 0.94} : Rgb{0.78, 0.12, 0.12}, WT);  // :807
    out.quad({{{x0, 2.6, -D - 0.5}, {x1, 2.6, -D - 0.5}, {x1, 2.35, -D - 0.5}, {x0, 2.35, -D - 0.5}}}, {0, 0, -1}, UVQ, k % 2 ? Rgb{0.96, 0.96, 0.94} : Rgb{0.78, 0.12, 0.12}, WT);  // :808
  }
  box(out, 0, 3.35, -D - 0.45, W * 0.8, 0.35, 0.05, {0.12, 0.2, 0.42}, WT);  // :810
  {  // :809
    SignSpec ss; ss.type = "flat"; ss.text = "CRAB \xC2\xB7 SHRIMP \xC2\xB7 CHOWDER"; ss.h = 0.28; ss.w = W * 1.5; ss.face = "slab"; ss.weight = "bold"; ss.colour = Rgb{0.98, 0.95, 0.85}; ss.lit = "front";
    sign(out, ss, signPoint(0, 3.35, -D - 0.52, SIGN_PI));
  }
}

inline bool has(const std::string& key) {  // :813 WHARF_CARNIVAL (ported subset)
  return key == "boudinBakery" || key == "boudinSilo" || key == "crabStand" || key == "wharfSign" || key == "skystarWheel" || key == "pier39Gate" || key == "sfCarousel39" || key == "pier39Stage";
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "boudinBakery") boudinBakery(out, fit);
  else if (key == "boudinSilo") boudinSilo(out, fit);
  else if (key == "crabStand") crabStand(out, fit);
  else if (key == "wharfSign") wharfSign(out, fit);
  else if (key == "skystarWheel") skystarWheel(out, fit);
  else if (key == "pier39Gate") pier39Gate(out, fit);
  else if (key == "sfCarousel39") sfCarousel39(out, fit);
  else if (key == "pier39Stage") pier39Stage(out, fit);
  else return false;
  return true;
}

}  // namespace sf_wharf_carnival_ts
}  // namespace geo
