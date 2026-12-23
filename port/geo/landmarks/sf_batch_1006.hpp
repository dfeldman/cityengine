// landmarks/sf/batch-1006.ts — THE OWNER'S 2026-10-06 LIST: small buildings in the Presidio, at Fort Mason and by the beach.
// One header for the 49 builders of that file. Line-by-line; `// batch-1006.ts:N` tags. Helpers that the TS keeps file-local
// live in geo::sf_batch_1006_ts. Side channels the C++ MeshBuilder lacks are documented no-ops: sign() (signage.hpp).
// windArrows' vanes go to MeshBuilder::rotors (each turns in its own mesh).
#pragma once
#include "../furniture_marks.hpp"
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "fit.hpp"
#include "tower.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_batch_1006_ts {  // file-local TS names (batch-1006.ts), apart from the shared models.ts helpers
constexpr Rgb GLASS{0.2, 0.24, 0.27}, WHITE{0.93, 0.93, 0.9}, CREAM{0.9, 0.87, 0.78}, RED_SHINGLE{0.55, 0.2, 0.15}, TILE_RED{0.72, 0.33, 0.2};

// :11 ridgeX — a pitched roof over x0..x1 x z0..z1 with its ridge along X, eaves at y, `rise` up; `hip` closes the ends
inline void ridgeX(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double rise, const Rgb& c, double tag,
                   bool hip = false, double over = 0.35) {
  x0 -= over; x1 += over; z0 -= over; z1 += over;  // :18
  const double zm = (z0 + z1) / 2;  // :19
  const double hx = hip ? jsMin((x1 - x0) / 3, (z1 - z0) / 2) : 0;  // :20
  const V3 a{x0 + hx, y + rise, zm}, b{x1 - hx, y + rise, zm};  // :21
  const double half = (z1 - z0) / 2;  // :22
  out.quad({V3{x0, y, z1}, V3{x1, y, z1}, b, a}, V3{0, half, rise}, UVQ, c, tag);  // :23
  out.quad({V3{x1, y, z0}, V3{x0, y, z0}, a, b}, V3{0, half, -rise}, UVQ, c, tag);  // :24
  if (hip) {  // :25
    out.quad({V3{x0, y, z0}, V3{x0, y, z1}, a, a}, V3{-rise, half, 0}, UVQ, c, tag);  // :26
    out.quad({V3{x1, y, z1}, V3{x1, y, z0}, b, b}, V3{rise, half, 0}, UVQ, c, tag);  // :27
  }
}

// :31 gableX — the triangle closing a ridgeX roof at x, facing +-x
inline void gableX(MeshBuilder& out, double x, double z0, double z1, double y, double rise, const Rgb& c, double tag, int s) {
  const double zm = (z0 + z1) / 2;  // :32
  if (s > 0) out.quad({V3{x, y, z1}, V3{x, y, z0}, V3{x, y + rise, zm}, V3{x, y + rise, zm}}, V3{(double)s, 0, 0}, UVQ, c, tag);  // :33
  else out.quad({V3{x, y, z0}, V3{x, y, z1}, V3{x, y + rise, zm}, V3{x, y + rise, zm}}, V3{(double)s, 0, 0}, UVQ, c, tag);  // :33
}

// :49 windowsZ — windows along a wall at z (facing +-z), from x0 to x1, `n` of them, sill y0 to head y1
inline void windowsZ(MeshBuilder& out, double z, double s, double x0, double x1, int n, double y0, double y1, double w,
                     const Rgb& glass, const Rgb& frame) {
  for (int k = 0; k < n; k++) {  // :41
    const double x = x0 + ((k + 0.5) / n) * (x1 - x0);  // :42
    box(out, x, (y0 + y1) / 2, z + s * 0.03, w / 2 + 0.08, (y1 - y0) / 2 + 0.08, 0.03, frame, 0);  // :43
    box(out, x, (y0 + y1) / 2, z + s * 0.06, w / 2, (y1 - y0) / 2, 0.02, glass, surfaceTag("glass"));  // :44
  }
}

// :50 windowsX — windows along a wall at x (facing +-x)
inline void windowsX(MeshBuilder& out, double x, double s, double z0, double z1, int n, double y0, double y1, double w,
                     const Rgb& glass, const Rgb& frame) {
  for (int k = 0; k < n; k++) {  // :51
    const double z = z0 + ((k + 0.5) / n) * (z1 - z0);  // :52
    box(out, x + s * 0.03, (y0 + y1) / 2, z, 0.03, (y1 - y0) / 2 + 0.08, w / 2 + 0.08, frame, 0);  // :53
    box(out, x + s * 0.06, (y0 + y1) / 2, z, 0.02, (y1 - y0) / 2, w / 2, glass, surfaceTag("glass"));  // :54
  }
}

// :76 standHigh — stand what was drawn from vertex v0 on the HIGHEST ground under its footprint, on a plinth down to the base
inline void standHigh(MeshBuilder& out, const Fit& fit, size_t v0, double hx, double hz, const Rgb& c) {
  if (!fit.groundAt) return;  // :77
  double lift = 0;  // :78
  static const int PTS[9][2] = {{-1, -1}, {-1, 1}, {1, -1}, {1, 1}, {0, 0}, {0, 1}, {0, -1}, {1, 0}, {-1, 0}};
  for (const auto& p : PTS) lift = jsMax(lift, fit.groundAt(p[0] * hx * 0.9, p[1] * hz * 0.9));  // :79
  if (lift < 0.05) return;  // :80
  for (size_t i = v0; i < out.positions.size(); i += 3) out.positions[i + 1] += lift;  // :81
  box(out, 0, lift / 2 - 0.2, 0, hx, lift / 2 + 0.2, hz, c, surfaceTag("concrete"));  // :82
}
}  // namespace sf_batch_1006_ts

namespace sf_batch_1006 {
using sf_batch_1006_ts::TILE_RED;  // shared TS colour constants (batch-1006.ts:12)
using sf_batch_1006_ts::GLASS;
using sf_batch_1006_ts::WHITE;
using sf_batch_1006_ts::CREAM;
using sf_batch_1006_ts::RED_SHINGLE;

// :348 windArrows — a tall white fluted pole, with a column of pivots up one side. The vanes are rotors (MeshBuilder::rotors).
inline void windArrows(MeshBuilder& out, const Fit& /*fit*/) {
  const Rgb POLE{0.93, 0.93, 0.92};  // :349
  const double H = 12;  // :350
  prism(out, 0, 0, 0, H, 0.16, 12, POLE, surfaceTag("metal"), 0.13);  // :351
  prism(out, 0, 0, H, H + 0.25, 0.13, 12, POLE, surfaceTag("metal"), 0.02);  // :352
  prism(out, 0, 0, -0.05, 0.25, 0.4, 12, Rgb{0.75, 0.75, 0.73}, surfaceTag("concrete"), 0.36);  // :353
  const int N = 22;  // :354
  for (int k = 0; k < N; k++) {  // :355
    const double y = 3.2 + ((double)k / (N - 1)) * (H - 2.8);  // :356
    Rotor rot; MeshBuilder& vane = *rot.mb;  // :358 the vane on its rod, drawn about the pivot, turning about the vertical
    const double L = 0.9;  // :359
    box(vane, L / 2, 0.25, 0, L / 2, 0.012, 0.012, Rgb{0.35, 0.36, 0.38}, 0);  // :360
    const Rgb red = k % 5 == 2 || k % 7 == 4 ? Rgb{0.3, 0.12, 0.14} : Rgb{0.88, 0.32, 0.2};  // :361
    vane.quad({V3{L - 0.02, 0.25, 0}, V3{L + 0.32, 0.25, 0}, V3{L + 0.32, 0.25, 0}, V3{L + 0.05, 0.38, 0}}, V3{0, 0, 1}, UVQ, red, 0);  // :362
    vane.quad({V3{L - 0.02, 0.25, 0}, V3{L + 0.05, 0.12, 0}, V3{L + 0.32, 0.25, 0}, V3{L + 0.32, 0.25, 0}}, V3{0, 0, 1}, UVQ, red, 0);  // :363
    vane.quad({V3{L + 0.32, 0.25, 0}, V3{L - 0.02, 0.25, 0}, V3{L + 0.05, 0.38, 0}, V3{L + 0.05, 0.38, 0}}, V3{0, 0, -1}, UVQ, red, 0);  // :364
    vane.quad({V3{L + 0.32, 0.25, 0}, V3{L + 0.05, 0.12, 0}, V3{L - 0.02, 0.25, 0}, V3{L - 0.02, 0.25, 0}}, V3{0, 0, -1}, UVQ, red, 0);  // :365
    box(out, 0.17, y, 0, 0.04, 0.05, 0.04, Rgb{0.6, 0.6, 0.6}, 0);  // :366
    rot.x = 0.2; rot.y = y; rot.z = 0; rot.nx = 0; rot.ny = 1; rot.nz = 0;  // :367
    rot.rpm = (k % 2 ? 1 : -1) * (0.8 + std::fmod(k * 0.37, 1.0) * 1.6);
    out.rotors.push_back(rot);
  }
}

// :286 fortMasonGate — the Fort Mason Center gate: two stucco piers with tile-capped pyramids, the plaques on the street face.
inline void fortMasonGate(MeshBuilder& out, const Fit& /*fit*/) {
  const double st = surfaceTag("stucco"), tile = surfaceTag("tile");  // :323
  const Rgb CRM{0.9, 0.85, 0.72};  // :324
  auto pier = [&](double x, double w, double h) {  // :325
    box(out, x, h / 2, 0, w, h / 2, w, CRM, st);  // :326
    box(out, x, h + 0.1, 0, w + 0.12, 0.1, w + 0.12, CRM, st);  // :327
    prism(out, x, 0, h + 0.2, h + 0.2 + w * 0.8, (w + 0.35) * 1.41, 4, TILE_RED, tile, 0.08);  // :328
  };
  for (double s : {-1.0, 1.0}) {  // :330
    pier(s * 6.5, 1.25, 5.4);  // :331
    // :332 the plaque, arched, and the arrowhead under it, on the face toward the street (+z)
    box(out, s * 6.5, 4.4, 1.27, 0.95, 0.28, 0.02, Rgb{0.22, 0.2, 0.18}, 0);  // :333
    box(out, s * 6.5, 3.5, 1.27, 0.22, 0.32, 0.02, Rgb{0.42, 0.33, 0.24}, 0);  // :334
    {  // :335
      SignSpec ss; ss.type = "flat"; ss.text = "FORT MASON CENTER"; ss.h = 0.12; ss.face = "roman"; ss.colour = Rgb{0.9, 0.88, 0.8}; ss.lit = "none"; ss.w = 1.7;
      sign(out, ss, signPoint(s * 6.5, 4.4, 1.3, 0.0));
    }
    // :337 the wall stepping out, with its tiled coping, and a small outer pier
    box(out, s * 10, 1.6, 0, 2.3, 1.6, 0.35, CRM, st);  // :338
    sf_batch_1006_ts::ridgeX(out, s * 10 - 2.3, s * 10 + 2.3, -0.35, 0.35, 3.2, 0.35, TILE_RED, tile, false, 0.12);  // :339
    pier(s * 12.9, 0.7, 3.2);  // :340
  }
}

// :711 alcatrazSmokestack — the Alcatraz power-house stack: ten tapering concrete drums and a dark cap.
inline void alcatrazSmokestack(MeshBuilder& out, const Fit& /*fit*/) {
  const Rgb C1{0.58, 0.52, 0.47}, C2{0.5, 0.42, 0.37};  // :712
  const double H = 30;  // :713
  for (int k = 0; k < 10; k++) {  // :714
    const double y0 = ((double)k / 10) * H, y1 = ((double)(k + 1) / 10) * H;  // :715
    prism(out, 0, 0, y0, y1, 1.45 - k * 0.04, 16, k % 3 == 1 ? C2 : C1, surfaceTag("concrete"), 1.45 - (k + 1) * 0.04);  // :716
  }
  prism(out, 0, 0, H - 1.2, H - 0.8, 1.15, 16, Rgb{0.4, 0.34, 0.3}, surfaceTag("concrete"));  // :718
  prism(out, 0, 0, H, H + 0.05, 0.95, 16, Rgb{0.08, 0.08, 0.08}, 0);  // :719
  for (double y = 2; y < H - 1; y += 0.5) box(out, 0, y, 1.45 - (y / H) * 0.4 + 0.12, 0.22, 0.015, 0.015, Rgb{0.3, 0.25, 0.22}, 0);  // :720
}

// :815 angelLight — the Angel Island light: a white clapboard keeper's house under a tiled roof, a tower with a lantern.
inline void angelLight(MeshBuilder& out, const Fit& fit) {
  const size_t v0 = out.positions.size();  // :816
  const double L = jsMax(3, jsMin(fit.hx, 6)), W = jsMax(3, jsMin(fit.hz, 5));  // :817
  box(out, 0, 1.6, 0, L, 1.6, W, WHITE, surfaceTag("clapboard"));  // :818
  sf_batch_1006_ts::ridgeX(out, -L, L, -W, W, 3.2, 1.4, TILE_RED, surfaceTag("tile"), true, 0.3);  // :819
  sf_batch_1006_ts::windowsZ(out, W, 1, -L + 0.8, L - 0.8, 2, 1.0, 2.4, 0.7, GLASS, WHITE);  // :820
  const double tx = L + 0.9;  // :821
  box(out, tx, 2.6, 0, 0.8, 2.6, 0.8, WHITE, surfaceTag("stucco"));  // :822
  box(out, tx, 5.3, 0, 1.0, 0.08, 1.0, Rgb{0.12, 0.12, 0.13}, 0);  // :823
  prism(out, tx, 0, 5.38, 6.4, 0.55, 8, Rgb{0.6, 0.7, 0.72}, surfaceTag("glass"));  // :824
  prism(out, tx, 0, 6.4, 7.0, 0.62, 8, Rgb{0.1, 0.1, 0.11}, 0, 0.1);  // :825
  sf_batch_1006_ts::standHigh(out, fit, v0, L, W, Rgb{0.8, 0.79, 0.76});  // :826
}

// :834 detentionBarracks — the Angel Island Detention Barracks: a long two-storey white clapboard barracks on a concrete base.
inline void detentionBarracks(MeshBuilder& out, const Fit& fit) {
  const size_t v0 = out.positions.size();  // :835
  const double L = jsMax(8, fit.hx), W = jsMax(5, fit.hz);  // :836
  box(out, 0, 0.6, 0, L + 0.1, 0.6, W + 0.1, Rgb{0.7, 0.69, 0.66}, surfaceTag("concrete"));  // :837
  box(out, 0, 1.2 + 3.3, 0, L, 3.3, W, Rgb{0.94, 0.93, 0.89}, surfaceTag("clapboard"));  // :838
  sf_batch_1006_ts::ridgeX(out, -L, L, -W, W, 7.8, 2.0, Rgb{0.42, 0.43, 0.42}, surfaceTag("tile"), true, 0.5);  // :839
  for (double s : {-1.0, 1.0}) {  // :840
    sf_batch_1006_ts::windowsZ(out, s * W, s, -L + 1, L - 1, (int)jsRound(L / 1.8), 2.0, 3.6, 0.8, GLASS, Rgb{0.36, 0.44, 0.38});  // :841
    sf_batch_1006_ts::windowsZ(out, s * W, s, -L + 1, L - 1, (int)jsRound(L / 1.8), 5.2, 6.8, 0.8, GLASS, Rgb{0.36, 0.44, 0.38});  // :842
  }
  for (int k = 0; k < 10; k++) box(out, L + 0.5 + k * 0.3, 0.2 + k * 0.33, W * 0.3, 0.15, 0.2 + k * 0.33, 0.6, Rgb{0.9, 0.9, 0.88}, 0);  // :844
  box(out, L + 0.9, 3.55, W * 0.3, 0.9, 0.06, 1.2, Rgb{0.9, 0.9, 0.88}, 0);  // :845
  sf_batch_1006_ts::standHigh(out, fit, v0, L, W, Rgb{0.72, 0.71, 0.68});  // :846
}

// :229 haskellHouse — HASKELL HOUSE, Fort Mason: a white clapboard house on the slope, bays on brackets, a lattice-skirted porch.
inline void haskellHouse(MeshBuilder& out, const Fit& fit) {
  const size_t v0 = out.positions.size();  // :230
  const double clap = surfaceTag("clapboard");  // :231
  const double L = jsMax(7, fit.hx * 0.85), W = jsMax(5, fit.hz * 0.8);  // :232
  const double H = 8.6;  // :233
  box(out, 0, H / 2, 0, L, H / 2, W, WHITE, clap);  // :234
  box(out, 0, H + 0.25, 0, L + 0.3, 0.25, W + 0.3, WHITE, 0);  // :235
  sf_batch_1006_ts::ridgeX(out, -L, L, -W, W, H + 0.5, 1.4, Rgb{0.42, 0.42, 0.4}, surfaceTag("tile"), true, 0.3);  // :236
  // :237 the bays: angled, on brackets, two storeys
  for (double bx : {-L * 0.45, L * 0.35}) {  // :238
    for (const auto& yy : {std::pair<double, double>{2.4, 5.2}, std::pair<double, double>{5.6, 8.2}}) {  // :239
      const double y0 = yy.first, y1 = yy.second;
      box(out, bx, (y0 + y1) / 2, W + 0.55, 1.1, (y1 - y0) / 2, 0.55, WHITE, clap);  // :240
      box(out, bx, (y0 + y1) / 2 + 0.1, W + 1.12, 0.65, (y1 - y0) / 2 - 0.45, 0.02, GLASS, surfaceTag("glass"));  // :241
      for (double s : {-1.0, 1.0}) box(out, bx + s * 1.12, (y0 + y1) / 2 + 0.1, W + 0.55, 0.02, (y1 - y0) / 2 - 0.45, 0.35, GLASS, surfaceTag("glass"));  // :242
    }
    box(out, bx, 2.2, W + 0.4, 0.8, 0.25, 0.4, WHITE, 0);  // :244
  }
  sf_batch_1006_ts::windowsZ(out, W, 1, -L * 0.1, L * 0.05, 1, 5.8, 7.9, 0.8, GLASS, WHITE);  // :246
  for (double s : {-1.0, 1.0}) sf_batch_1006_ts::windowsX(out, s * L, s, -W + 1, W - 1, 3, 3, 4.9, 0.8, GLASS, WHITE);  // :247
  for (double s : {-1.0, 1.0}) sf_batch_1006_ts::windowsX(out, s * L, s, -W + 1, W - 1, 3, 5.8, 7.8, 0.8, GLASS, WHITE);  // :248
  // :249 the porch at the side, lattice-skirted, and the stair up to it
  const double px = L + 1.6;  // :250
  box(out, px, 1.2, W * 0.4, 1.6, 1.2, W * 0.45, Rgb{0.88, 0.88, 0.85}, 0);  // :251
  box(out, px, 2.45, W * 0.4, 1.7, 0.08, W * 0.5, WHITE, 0);  // :252
  for (int k = 0; k < 12; k++) {  // :253
    const double t = (double)k / 12;  // :254
    box(out, px + 2.3 + t * 3.4, 2.4 * (1 - t) / 2 + 0.06, W * 0.4 - 1.2, 0.15, 2.4 * (1 - t) / 2 + 0.06, 0.6, WHITE, 0);  // :255
  }
  for (double s : {-1.0, 1.0}) box(out, px + 3.8, 1.9, W * 0.4 - 1.2 + s * 0.65, 1.9, 0.04, 0.03, WHITE, 0);  // :258
  sf_batch_1006_ts::standHigh(out, fit, v0, L, W, Rgb{0.85, 0.85, 0.82});  // :259
}

// :190 generalsResidence — the Presidio general's house: a cream clapboard house with a low wing, brackets under the eaves, and a porte-cochere.
inline void generalsResidence(MeshBuilder& out, const Fit& fit) {
  const size_t v0 = out.positions.size();  // :191
  const double clap = surfaceTag("clapboard");  // :192
  const double L = jsMax(8, fit.hx * 0.8), W = jsMax(5, fit.hz * 0.8);  // :193
  const double H = 7.2;  // :194
  const Rgb FRAME{0.38, 0.13, 0.1};  // :195
  box(out, 0, H / 2, 0, L, H / 2, W, CREAM, clap);  // :196
  sf_batch_1006_ts::ridgeX(out, -L, L, -W, W, H, 1.6, Rgb{0.4, 0.4, 0.38}, surfaceTag("tile"), true, 0.8);  // :197
  // :198 the brackets under the eaves, front and back
  for (double s : {-1.0, 1.0}) for (double x = -L + 0.6; x <= L - 0.5; x += 1.2) box(out, x, H - 0.2, s * (W + 0.35), 0.06, 0.2, 0.35, FRAME, 0);  // :199
  for (double s : {-1.0, 1.0}) {  // :200
    sf_batch_1006_ts::windowsZ(out, s * W, s, -L + 1, L - 1, 6, 1.0, 2.8, 0.9, GLASS, FRAME);  // :201
    sf_batch_1006_ts::windowsZ(out, s * W, s, -L + 1, L - 1, 6, 4.4, 6.2, 0.9, GLASS, FRAME);  // :202
  }
  for (double s : {-1.0, 1.0}) sf_batch_1006_ts::windowsX(out, s * L, s, -W + 1, W - 1, 3, 4.4, 6.2, 0.9, GLASS, FRAME);  // :204
  // :205 the low wing
  box(out, -L - 3.5, 1.8, -W * 0.3, 3.5, 1.8, W * 0.6, CREAM, clap);  // :206
  box(out, -L - 3.5, 3.65, -W * 0.3, 3.7, 0.1, W * 0.6 + 0.3, Rgb{0.4, 0.4, 0.38}, 0);  // :207
  // :208 the porte-cochere at the front door
  const double pz = W + 2.3;  // :209
  for (auto xz : {std::pair<double, double>{-1.6, pz + 1.3}, std::pair<double, double>{1.6, pz + 1.3}, std::pair<double, double>{-1.6, W + 0.4}, std::pair<double, double>{1.6, W + 0.4}})  // :210
    box(out, xz.first, 1.6, xz.second, 0.12, 1.6, 0.12, CREAM, 0);
  box(out, 0, 3.3, (W + pz + 1.6) / 2, 2.0, 0.1, (pz + 1.6 - W) / 2, CREAM, 0);  // :211
  box(out, 0, 3.15, pz + 1.3, 1.7, 0.08, 0.06, CREAM, 0);  // :212
  for (double s : {-1.0, 1.0}) box(out, s * 0.85, 2.7, pz + 1.3, 0.04, 0.4, 0.04, CREAM, 0);  // :214
  for (auto x01 : {std::pair<double, double>{-1.6, 0}, std::pair<double, double>{0, 1.6}}) {  // :216
    const int n = 6;  // :217
    for (int k = 0; k < n; k++) { const double t = (k + 0.5) / n; box(out, x01.first + (x01.second - x01.first) * t, 2.5 + 0.6 * std::fabs(t - 0.5) * 2, pz + 1.3, 0.04, 0.04, 0.04, CREAM, 0); }  // :218
  }
  box(out, 0, 1.25, W + 0.03, 0.55, 1.25, 0.03, Rgb{0.35, 0.15, 0.1}, 0);  // :220
  sf_batch_1006_ts::standHigh(out, fit, v0, L, W, Rgb{0.8, 0.78, 0.72});  // :221
}

// :266 brickParkRestaurant — a small brick restaurant with a hipped tile roof and a row of boarded windows on each side.
inline void brickParkRestaurant(MeshBuilder& out, const Fit& fit) {
  const size_t v0 = out.positions.size();  // :267
  const double L = jsMax(5, fit.hx), W = jsMax(4, fit.hz);  // :268
  const double H = 5.2;  // :269
  const Rgb BRICK{0.46, 0.2, 0.15};  // :270
  box(out, 0, H / 2, 0, L, H / 2, W, BRICK, surfaceTag("brick"));  // :271
  box(out, 0, H + 0.15, 0, L + 0.15, 0.15, W + 0.15, Rgb{0.82, 0.78, 0.7}, 0);  // :272
  sf_batch_1006_ts::ridgeX(out, -L, L, -W, W, H + 0.3, 1.4, Rgb{0.36, 0.34, 0.32}, surfaceTag("tile"), true, 0.4);  // :273
  const Rgb BOARD{0.42, 0.36, 0.3}, SURR{0.84, 0.8, 0.72};  // :274
  for (double s : {-1.0, 1.0}) sf_batch_1006_ts::windowsZ(out, s * W, s, -L + 0.8, L - 0.8, jsMax(2, (int)jsRound(L / 1.6)), 1.0, 3.6, 1.0, BOARD, SURR);  // :275
  for (double s : {-1.0, 1.0}) sf_batch_1006_ts::windowsX(out, s * L, s, -W + 0.8, W - 0.8, jsMax(1, (int)jsRound(W / 1.8)), 1.0, 3.6, 1.0, BOARD, SURR);  // :276
  sf_batch_1006_ts::standHigh(out, fit, v0, L, W, Rgb{0.5, 0.25, 0.2});  // :277
}

// :856 pierRestaurant — a restaurant on a timber pier over the water (the BARREL HOUSE): deck on piles, a shingled house, a bay window wall.
inline void pierRestaurant(MeshBuilder& out, const Fit& fit, const std::string& name, const Rgb& wall) {
  const double hx = jsMax(8, jsMin(fit.hx, 18)), hz = jsMax(6, jsMin(fit.hz, 14));  // :857
  const double D = 2.2;  // :858
  box(out, 0, D - 0.15, 0, hx, 0.15, hz, Rgb{0.5, 0.42, 0.34}, surfaceTag("clapboard"));  // :859
  for (double x = -hx + 1; x <= hx; x += 3) for (double z = -hz + 1; z <= hz; z += 3) prism(out, x, z, -1.5, D - 0.3, 0.18, 6, Rgb{0.3, 0.26, 0.22}, 0);  // :860
  const double bx = hx * 0.75, bz = hz * 0.6;  // :861
  box(out, 0, D + 1.9, -hz * 0.25, bx, 1.9, bz, wall, surfaceTag("clapboard"));  // :862
  sf_batch_1006_ts::ridgeX(out, -bx, bx, -hz * 0.25 - bz, -hz * 0.25 + bz, D + 3.8, 1.4, Rgb{0.38, 0.38, 0.4}, surfaceTag("tile"), false, 0.5);  // :863
  // :865 the wall of windows to the bay
  box(out, 0, D + 1.8, -hz * 0.25 + bz + 0.03, bx - 0.4, 1.3, 0.03, GLASS, surfaceTag("glass"));  // :866
  for (double x = -bx + 0.8; x < bx; x += 1.2) box(out, x, D + 1.8, -hz * 0.25 + bz + 0.06, 0.04, 1.3, 0.03, WHITE, 0);  // :867
  // :869 the railing round the deck's bay end
  for (double x = -hx; x <= hx; x += 0.6) box(out, x, D + 0.5, hz - 0.1, 0.03, 0.5, 0.03, WHITE, 0);  // :870
  box(out, 0, D + 1.0, hz - 0.1, hx, 0.04, 0.05, WHITE, 0);  // :871
  // :872 the name over the door on the land side
  box(out, 0, D + 3.2, -hz * 0.25 - bz - 0.06, jsMin(bx - 0.5, name.size() * 0.22), 0.35, 0.04, Rgb{0.12, 0.2, 0.3}, 0);  // :873
  {  // :874
    SignSpec ss; ss.type = "flat"; ss.text = name; ss.h = 0.32; ss.face = "roman"; ss.colour = Rgb{0.95, 0.93, 0.86}; ss.lit = "front"; ss.w = jsMin(2 * bx - 1.2, name.size() * 0.4);
    sign(out, ss, signPoint(0, D + 3.2, -hz * 0.25 - bz - 0.12, SIGN_PI));
  }
}

// :874 (pierBarrelHouse) the BARREL HOUSE on its pier
inline void pierBarrelHouse(MeshBuilder& out, const Fit& fit) { pierRestaurant(out, fit, "BARREL HOUSE", Rgb{0.58, 0.46, 0.36}); }

// :730 beachTownhouse — one seeded beach townhouse (BEACH_TOWNHOUSES, 26 keys, one per seed id).
inline double beachH(double seed, double k) {  // :731 h(k)
  const double v = jsSin(seed * 12.9898 + k * 78.233) * 43758.5453;
  return v - std::floor(v);
}
inline const int64_t BEACH_IDS[26] = {287283877, 287283863, 287283846, 287283848, 287283852, 287283853, 287283851, 287283857, 287283861,
                                      287283843, 287283856, 287283862, 287283834, 287283858, 287283844, 287283867, 287283868, 287283869,
                                      287283871, 287283842, 287283860, 287283866, 287283874, 287283865, 287283876, 287283875};
inline void beachTownhouse(MeshBuilder& out, const Fit& fit, double seed) {
  const Rgb BODIES[6] = {{0.66, 0.73, 0.8}, {0.74, 0.68, 0.8}, {0.7, 0.78, 0.68}, {0.9, 0.86, 0.74}, {0.82, 0.76, 0.7}, {0.62, 0.7, 0.72}};  // :732
  const auto h = [seed](double k) { return beachH(seed, k); };  // :735
  const Rgb& body = BODIES[(int)std::floor(h(1) * 6)];  // :736
  const double clap = surfaceTag("clapboard");  // :737
  const double hx = jsMax(3.5, jsMin(fit.hx, 5)), hz = fit.hz;  // :738
  const double H = 10.5;  // :739
  box(out, 0, H / 2, 0, hx, H / 2, hz, body, clap);  // :740
  // the roof: a gable to the street, or a flat roof with a parapet
  const bool gable = h(2) < 0.6;  // :742
  if (gable) {  // :743
    const double R = 3.2;  // :744
    for (double s : {-1.0, 1.0}) {  // :745
      if (s > 0) out.quad({V3{0, H + R, -hz}, V3{0, H + R, hz + 0.3}, V3{hx + 0.3, H, hz + 0.3}, V3{hx + 0.3, H, -hz}}, V3{s * R, hx, 0}, UVQ, Rgb{0.4, 0.4, 0.42}, 0);  // :746
      else out.quad({V3{-hx - 0.3, H, -hz}, V3{-hx - 0.3, H, hz + 0.3}, V3{0, H + R, hz + 0.3}, V3{0, H + R, -hz}}, V3{s * R, hx, 0}, UVQ, Rgb{0.4, 0.4, 0.42}, 0);  // :746
    }
    out.quad({V3{-hx, H, hz + 0.2}, V3{hx, H, hz + 0.2}, V3{0, H + R - 0.1, hz + 0.2}, V3{0, H + R - 0.1, hz + 0.2}}, V3{0, 0, 1}, UVQ, body, clap);  // :747
  } else {
    box(out, 0, H + 0.4, hz - 0.1, hx + 0.1, 0.4, 0.15, WHITE, 0);  // :749
  }
  // the bay over the garage: gabled or bowed, its windows many-paned
  const double bw = hx * 0.75;  // :752
  if (h(3) < 0.5) {  // :753
    prism(out, 0, hz, 3.0, H - 0.2, bw, 12, body, clap);  // :754
    for (double y : {4.6, 7.8}) prism(out, 0, hz, y - 1.0, y + 1.0, bw + 0.03, 12, GLASS, surfaceTag("glass"));  // :755
  } else {
    box(out, 0, (3.0 + H) / 2, hz + 0.7, bw, (H - 3.0) / 2, 0.7, body, clap);  // :757
    for (double y : {4.6, 7.8}) {  // :758
      box(out, 0, y, hz + 1.42, bw * 0.8, 1.0, 0.03, GLASS, surfaceTag("glass"));  // :759
      for (int k = -3; k <= 3; k++) box(out, k * bw * 0.8 / 3.5, y, hz + 1.45, 0.02, 1.0, 0.02, WHITE, 0);  // :760
      box(out, 0, y, hz + 1.45, bw * 0.8, 0.02, 0.02, WHITE, 0);  // :761
    }
    sf_batch_1006_ts::ridgeX(out, -bw, bw, hz, hz + 1.4, H - 0.2, 0.01, Rgb{0.4, 0.4, 0.42}, 0, false, 0.1);  // :762
  }
  // the garage, the door beside it up a few steps, white trim
  box(out, -hx * 0.15, 1.2, hz + 0.03, hx * 0.6, 1.2, 0.03, Rgb{0.92, 0.92, 0.9}, 0);  // :766
  for (int k = 0; k < 4; k++) box(out, -hx * 0.15, 0.3 + k * 0.6, hz + 0.06, hx * 0.6, 0.02, 0.02, Rgb{0.75, 0.75, 0.73}, 0);  // :767
  box(out, hx * 0.72, 1.6, hz + 0.03, 0.5, 1.1, 0.03, Rgb{0.3, 0.25, 0.22}, 0);  // :768
  for (double s : {-1.0, 1.0}) box(out, s * (hx - 0.06), H / 2, hz + 0.05, 0.1, H / 2, 0.06, WHITE, 0);  // :769
  // the chimney on the party wall
  box(out, hx - 0.5, H + (gable ? 2.6 : 1.3), -hz * 0.3, 0.35, 1.3, 0.45, Rgb{0.6, 0.35, 0.28}, surfaceTag("brick"));  // :772
}

// :805 BEACH_TOWNHOUSES: true for the 26 seeded keys beachTownhouse_<id>; the id is the seed.
inline bool beachKey(const std::string& key, int64_t& id) {
  for (int64_t b : BEACH_IDS) if (key == "beachTownhouse_" + std::to_string(b)) { id = b; return true; }
  return false;
}

// :594 harneyScience — HARNEY SCIENCE, USF: a stucco tower of fin-punched storeys, a scalloped parapet, two stair towers at the ends.
inline void harneyScience(MeshBuilder& out, const Fit& fit) {
  const Rgb CRM{0.89, 0.83, 0.68};  // :596
  const double H = jsMax(16, jsMin(22, fit.height != 0 && !std::isnan(fit.height) ? fit.height : 18));  // :597
  TowerFace fins;  // :598
  fins.kind = FaceKind::fins; fins.wall = CRM; fins.glass = GLASS; fins.floor = 3.8; fins.pitch = 1.6; fins.solid = 0.45; fins.depth = 0.35; fins.material = "stucco";
  Tier t1;  // :599
  t1.to = 1; t1.face = fins;
  Crown cr;  // :601
  cr.kind = "parapet"; cr.height = 0.9; cr.colour = CRM; cr.material = "stucco";
  TowerSpec spec;  // :599
  spec.height = H; spec.tiers = {t1}; spec.crown = cr;
  tower(out, fit, spec);  // :598
  // :603 the scallops along the parapet, front and back
  for (double s : {-1.0, 1.0}) for (double x = -fit.hx + 0.8; x < fit.hx - 0.7; x += 1.6) {  // :604
    for (int k = 0; k < 3; k++) { const double t = (k + 0.5) / 3; box(out, x + 0.8 * (1 - std::sqrt(1 - t * t)) * 0, H - 0.6 + t * 0.4, s * (fit.hz + 0.2), 0.75 * std::sqrt(1 - t * t), 0.07, 0.05, Rgb{0.8, 0.74, 0.6}, 0); }  // :605
  }
  // :607 the stair towers at the ends, a little taller, their grilles
  for (double s : {-1.0, 1.0}) {  // :608
    const double x = s * (fit.hx + 2.2);  // :609
    box(out, x, (H + 2) / 2, fit.hz * 0.4, 2.2, (H + 2) / 2, 2.4, CRM, surfaceTag("stucco"));  // :610
    for (double f = 1; f < H / 3.8; f++) box(out, x, f * 3.8 - 0.6, fit.hz * 0.4 + 2.42, 1.4, 1.0, 0.03, Rgb{0.78, 0.72, 0.58}, 0);  // :611
  }
}

// :620 kalmanovitzHall — KALMANOVITZ HALL, 2081 Fulton: a long white three-storey block on a retaining wall, blind end pavilions, a pedimented centre bay.
inline void kalmanovitzHall(MeshBuilder& out, const Fit& fit) {
  const Rgb WH{0.94, 0.92, 0.86};  // :622
  const double H = 15;  // :622
  TowerFace pun;  // :624
  pun.kind = FaceKind::punched; pun.wall = WH; pun.glass = GLASS; pun.floor = 4.6; pun.pitch = 1.5; pun.solid = 0.35; pun.head = "architrave"; pun.material = "stucco";
  Tier t1;  // :625
  t1.to = 1; t1.face = pun;
  CornicePlace cp;  // :626
  cp.at = H - 0.9; cp.depth = 0.6; cp.height = 0.5; cp.colour = WH;
  Crown cr;  // :627
  cr.kind = "parapet"; cr.height = 1.0; cr.colour = WH; cr.material = "stucco";
  TowerSpec spec;  // :623
  spec.height = H; spec.tiers = {t1}; spec.cornices = {cp}; spec.crown = cr;
  tower(out, fit, spec);  // :623
  const double f = fit.hz;  // :628
  // :629 the end pavilions, standing proud and a little higher, blind
  for (double s : {-1.0, 1.0}) box(out, s * (fit.hx - 4), (H + 1.5) / 2, f + 0.3, 4, (H + 1.5) / 2, 0.4, WH, surfaceTag("stucco"));  // :630
  // :631 the centre bay over the cornice, the cartouche, the pedimented door
  box(out, 0, (H + 2.6) / 2, f + 0.35, 3.2, (H + 2.6) / 2, 0.45, WH, surfaceTag("stucco"));  // :632
  box(out, 0, H + 2.2, f + 0.85, 0.7, 0.45, 0.08, Rgb{0.85, 0.8, 0.66}, 0);  // :633
  box(out, 0, 1.7, f + 0.82, 1.1, 1.7, 0.04, Rgb{0.35, 0.25, 0.18}, 0);  // :634
  for (int k = 0; k < 4; k++) box(out, 0, 3.6 + k * 0.2, f + 0.85, 1.6 - k * 0.38, 0.1, 0.1, WH, 0);  // :635
  // :636 the retaining wall along the street, in front
  box(out, 0, -0.2, f + 5, fit.hx + 2, 1.8, 0.4, Rgb{0.9, 0.88, 0.82}, surfaceTag("concrete"));  // :637
}

// :647 kendrickHall — KENDRICK HALL, USF School of Law: a white block with ribbon windows, a red-granite portico of square piers under a flat canopy, a curved glass lobby, brick steps.
inline void kendrickHall(MeshBuilder& out, const Fit& fit) {
  const Rgb WH{0.9, 0.89, 0.85}, GRAN{0.48, 0.3, 0.27}, BRICK{0.66, 0.36, 0.26};  // :650
  const double H = 13;  // :651
  TowerFace bnd;  // :652
  bnd.kind = FaceKind::bands; bnd.wall = WH; bnd.glass = GLASS; bnd.floor = 4.2; bnd.solid = 0.45; bnd.material = "concrete";
  Tier t1;  // :653
  t1.to = 1; t1.face = bnd;
  Crown cr;  // :655
  cr.kind = "parapet"; cr.height = 0.6; cr.colour = WH; cr.material = "concrete";
  TowerSpec spec;  // :652
  spec.height = H; spec.tiers = {t1}; spec.crown = cr;
  tower(out, fit, spec);  // :652
  const double f = fit.hz, W = jsMin(fit.hx * 0.6, 11);  // :658
  // :659 the curved glass lobby
  prism(out, 0, f, 0, 8, W * 0.55, 18, Rgb{0.3, 0.36, 0.4}, surfaceTag("glass"));  // :660
  // :661 the granite piers and the canopy
  for (int k = 0; k < 5; k++) box(out, -W + (k / 4.0) * 2 * W, 6.6, f + 5, 0.55, 6.6, 0.55, GRAN, surfaceTag("granite"));  // :662
  box(out, 0, 13.6, f + 3, W + 0.8, 0.8, 3.4, Rgb{0.88, 0.86, 0.82}, surfaceTag("concrete"));  // :663
  {  // :662
    SignSpec ss; ss.type = "flat"; ss.text = "KENDRICK  HALL"; ss.h = 0.55; ss.face = "roman"; ss.colour = Rgb{0.35, 0.33, 0.3}; ss.tracking = 0.3; ss.lit = "none";
    sign(out, ss, signPoint(0, 13.6, f + 6.42, 0.0));
  }
  // :666 the brick steps, the full width
  for (int k = 0; k < 6; k++) box(out, 0, 0.09 + k * 0.17, f + 8 - k * 0.4, W + 2, 0.09 + k * 0.17, 0.2 + k * 0.2, BRICK, surfaceTag("brick"));  // :667
}

// :777 steppedCondo — the STEPPED CONDOMINIUMS, 1224-1361 Great Highway: cream stucco storeys terraced back from the sea, balcony rails, sun-room bays.
inline void steppedCondo(MeshBuilder& out, const Fit& fit) {
  const double st = surfaceTag("stucco");  // :778
  const Rgb CRM{0.92, 0.88, 0.8};  // :779
  const double hx = fit.hx, hz = fit.hz;  // :780
  const double F = 2.9;  // :781
  const int N = 4;  // :781
  for (int k = 0; k < N; k++) {  // :782
    // each storey set back from the one below on the sea side (+z)
    const double front = hz - k * (hz * 0.35);  // :784
    const double d = (front + hz) / 2;  // :785
    box(out, 0, (k + 0.5) * F, front - d, hx, F / 2, d, CRM, st);  // :786
    // the balcony rail along the step
    box(out, 0, (k + 1) * F + 0.5, front - 0.1, hx, 0.05, 0.05, WHITE, 0);  // :788
    for (double x = -hx; x <= hx; x += 0.3) box(out, x, (k + 1) * F + 0.25, front - 0.1, 0.015, 0.25, 0.015, WHITE, 0);  // :789
    // windows along the storey's face
    box(out, 0, (k + 0.5) * F, front + 0.02, hx - 0.8, 0.8, 0.02, GLASS, surfaceTag("glass"));  // :791
    // a sun-room bay every so often: a glazed box with a curved glass roof
    for (double x = -hx + 3; x < hx - 2; x += 7) {  // :793
      box(out, x, (k + 0.5) * F, front + 0.7, 1.4, F / 2 - 0.1, 0.7, Rgb{0.55, 0.65, 0.7}, surfaceTag("glass"));  // :794
      prism(out, x, front + 0.7, (k + 1) * F - 0.1, (k + 1) * F + 0.35, 1.4, 8, Rgb{0.6, 0.72, 0.76}, surfaceTag("glass"), 0.4);  // :795
    }
  }
  // the chimneys with their red caps
  for (double x = -hx + 2; x < hx; x += 9) {  // :799
    box(out, x, N * F + 0.9, -hz * 0.6, 0.6, 1.2, 0.6, CRM, st);  // :800
    box(out, x, N * F + 2.2, -hz * 0.6, 0.75, 0.12, 0.75, Rgb{0.72, 0.25, 0.18}, 0);  // :801
  }
}

// :431 spreckelsGreenhouse — the glass conservatory of the Spreckels mansion: a stone sill wall, glass walls with bars, a barrel-glass roof and a half-drum end.
inline void spreckelsGreenhouse(MeshBuilder& out, const Fit& fit) {
  const double L = jsMax(5, fit.hx - 0.3), W = jsMax(2.5, jsMin(fit.hz - 0.3, 5));  // :432
  const Rgb GL{0.62, 0.74, 0.76}, BAR{0.95, 0.95, 0.93};  // :433
  const double gt = surfaceTag("glass");  // :434
  // the stone sill wall
  box(out, 0, 0.35, 0, L, 0.35, W, Rgb{0.86, 0.84, 0.8}, surfaceTag("ashlar"));  // :436
  // the glass walls, with bars every 0.9 m
  const double E = 2.6;  // :438
  for (double s : {-1.0, 1.0}) {  // :439
    box(out, 0, 0.7 + E / 2, s * W, L, E / 2, 0.02, GL, gt);  // :440
    for (double x = -L; x <= L + 0.01; x += 0.9) box(out, x, 0.7 + E / 2, s * (W + 0.02), 0.03, E / 2, 0.03, BAR, 0);  // :441
  }
  box(out, -L, 0.7 + E / 2, 0, 0.02, E / 2, W, GL, gt);  // :442
  // the barrel roof: glass panels round a half circle, bars along it
  const int N = 10;  // :444
  for (int k = 0; k < N; k++) {  // :445
    const double a0 = ((double)k / N) * M_PI, a1 = ((double)(k + 1) / N) * M_PI;  // :446
    const auto p = [&](double a, double x) { return V3{x, 0.7 + E + jsSin(a) * W * 0.65, jsCos(a) * W}; };  // :447
    const double am = (a0 + a1) / 2;  // :448
    out.quad({p(a0, -L), p(a1, -L), p(a1, L), p(a0, L)}, V3{0, jsSin(am), jsCos(am)}, UVQ, GL, gt);  // :449
    for (double x = -L; x <= L + 0.01; x += 1.8) box(out, x, 0.7 + E + jsSin(a0) * W * 0.65, jsCos(a0) * W, 0.03, 0.03, 0.03, BAR, 0);  // :450
  }
  // the rounded end: a half drum of glass and its dome
  prism(out, L, 0, 0.7, 0.7 + E, W, 16, GL, gt);  // :453
  prism(out, L, 0, 0.7 + E, 0.7 + E + W * 0.6, W, 16, GL, gt, 0.25);  // :454
  prism(out, L, 0, 0, 0.7, W + 0.05, 16, Rgb{0.86, 0.84, 0.8}, surfaceTag("ashlar"));  // :455
}

// :63 xToZ — turn the vertices from v0 a quarter turn about y (x to z), and the signs from s0 (default: none yet).
inline void xToZ(MeshBuilder& out, size_t v0) {
  const size_t s0 = out.signs.size();  // :63
  auto& P = out.positions;  // :64
  auto& N = out.normals;  // :64
  for (size_t i = v0; i < P.size(); i += 3) {  // :65
    const double x = P[i], z = P[i + 2]; P[i] = -z; P[i + 2] = x;  // :66
    const double nx = N[i], nz = N[i + 2]; N[i] = -nz; N[i + 2] = nx;  // :67
  }
  for (size_t i = s0; i < out.signs.size(); i++) { PlacedSign& sg = out.signs[i]; const double x = sg.x, z = sg.z; sg.x = -z; sg.z = x; sg.heading += -SIGN_PI / 2; }  // :69
}

// :98 presidioChapel — the Presidio chapel: a white clapboard nave under a red shingle gable roof, a square belfry with a spire, a porch with four posts.
inline void presidioChapel(MeshBuilder& out, const Fit& fit) {
  const double clap = surfaceTag("clapboard"), shingle = surfaceTag("tile");  // :100
  const size_t v0 = out.positions.size();  // :101
  // (drawn along x, the door at +x, then turned so the door faces the manifest's front: the nave runs back along z)
  const double L = jsMax(9, fit.hz), W = jsMin(jsMax(4.5, fit.hx), 6.5);  // :103
  const double E = 4.6, R = W * 0.75;  // :104
  // the nave, its front at +x
  box(out, 0, E / 2, 0, L, E / 2, W, WHITE, clap);  // :106
  sf_batch_1006_ts::ridgeX(out, -L, L, -W, W, E, R, RED_SHINGLE, shingle);  // :107
  for (double s : {-1.0, 1.0}) sf_batch_1006_ts::gableX(out, s * L, -W, W, E, R, WHITE, clap, (int)s);  // :108
  for (double s : {-1.0, 1.0}) sf_batch_1006_ts::windowsZ(out, s * W, s, -L + 1.5, L - 2.5, 5, 1.0, 3.7, 0.7, GLASS, WHITE);  // :109
  // the brick chimney at the back
  box(out, -L + 1.2, E + R * 0.6, W * 0.45, 0.35, R * 0.6 + 0.6, 0.35, Rgb{0.55, 0.28, 0.22}, surfaceTag("brick"));  // :111
  // the belfry over the front gable: a square tower, louvred openings, the flared eave and the spire
  const double bx = L - 1.6, B = 1.5, by = E + R * 0.5;  // :113
  box(out, bx, by + 1.6, 0, B, 1.6 + R * 0.5, B, WHITE, clap);  // :114
  for (const auto& nn : {std::pair<double, double>{1, 0}, {-1, 0}, {0, 1}, {0, -1}})  // :115
    box(out, bx + nn.first * (B + 0.02), by + 2.4, nn.second * (B + 0.02), nn.first ? 0.02 : 0.55, 0.8, nn.second ? 0.02 : 0.55, Rgb{0.25, 0.22, 0.2}, 0);
  prism(out, bx, 0, by + 3.2, by + 3.6, B * 1.75, 4, RED_SHINGLE, shingle, B * 1.25);  // :116
  prism(out, bx, 0, by + 3.6, by + 11, B * 1.25, 4, RED_SHINGLE, shingle, 0.05);  // :117
  box(out, bx, by + 11.4, 0, 0.04, 0.5, 0.04, Rgb{0.3, 0.3, 0.3}, 0);  // :118
  box(out, bx, by + 11.6, 0, 0.04, 0.04, 0.25, Rgb{0.3, 0.3, 0.3}, 0);  // :119
  // the door and its porch: a small gable on four posts
  box(out, L + 0.03, 1.2, 0, 0.03, 1.2, 0.8, Rgb{0.35, 0.18, 0.12}, 0);  // :121
  for (const auto& pp : {std::pair<double, double>{L + 2.4, -1.4}, {L + 2.4, 1.4}, {L + 0.3, -1.4}, {L + 0.3, 1.4}})  // :122
    box(out, pp.first, 1.35, pp.second, 0.09, 1.35, 0.09, WHITE, 0);
  sf_batch_1006_ts::ridgeX(out, L, L + 2.5, -1.6, 1.6, 2.7, 1.1, RED_SHINGLE, shingle, false, 0.15);  // :123
  sf_batch_1006_ts::gableX(out, L + 2.5, -1.6, 1.6, 2.7, 1.1, WHITE, clap, 1);  // :124
  box(out, L + 1.3, 0.12, 0, 1.4, 0.12, 1.7, Rgb{0.66, 0.65, 0.62}, surfaceTag("concrete"));  // :125
  xToZ(out, v0);  // :126
}

// :465 beachChalet — the 1925 Beach Chalet: a two-storey cream stucco block under a red tile hipped roof, a band of red-framed windows, a colonnade of paired round columns.
inline void beachChalet(MeshBuilder& out, const Fit& fit) {
  const double st = surfaceTag("stucco");  // :466
  const double L = jsMax(14, fit.hx), W = jsMax(7, fit.hz);  // :467
  const Rgb CRM{0.92, 0.88, 0.78}, FR{0.48, 0.14, 0.1};  // :468
  const double G = 4.6, U = 4.2;  // :469
  // the ground storey set back behind the colonnade on the front (+z) and the sea side, the upper storey over all
  box(out, 0, G / 2, -1.5, L, G / 2, W - 1.5, CRM, st);  // :471
  box(out, 0, G + U / 2, 0, L, U / 2, W, CRM, st);  // :472
  box(out, 0, G + 0.15, 0, L + 0.2, 0.15, W + 0.2, CRM, st);  // :473
  sf_batch_1006_ts::ridgeX(out, -L, L, -W, W, G + U, 3.2, TILE_RED, surfaceTag("tile"), true, 0.9);  // :474
  // the upstairs band of windows, all round: small panes in red frames
  for (double s : {-1.0, 1.0}) {  // :476
    box(out, 0, G + U / 2 + 0.1, s * (W + 0.03), L - 0.8, 1.3, 0.03, GLASS, surfaceTag("glass"));  // :477
    for (double x = -L + 0.8; x <= L - 0.79; x += 0.75) box(out, x, G + U / 2 + 0.1, s * (W + 0.06), 0.05, 1.3, 0.03, FR, 0);  // :478
    for (double y : {G + U / 2 - 1.2, G + U / 2 + 0.1, G + U / 2 + 1.4}) box(out, 0, y, s * (W + 0.06), L - 0.8, 0.05, 0.03, FR, 0);  // :479
  }
  for (double s : {-1.0, 1.0}) {  // :481
    box(out, s * (L + 0.03), G + U / 2 + 0.1, 0, 0.03, 1.3, W - 0.8, GLASS, surfaceTag("glass"));  // :482
    for (double z = -W + 0.8; z <= W - 0.79; z += 0.75) box(out, s * (L + 0.06), G + U / 2 + 0.1, z, 0.03, 1.3, 0.05, FR, 0);  // :483
  }
  // the colonnade along the front: paired round columns, and the arched doorways in the wall behind
  for (double x = -L + 1.5; x <= L - 1.4; x += 4) {  // :486
    for (double dx : {-0.35, 0.35}) prism(out, x + dx, W - 0.4, 0, G, 0.24, 10, CRM, st, 0.22);  // :487
  }
  for (double x = -L + 3.5; x <= L - 3.4; x += 4) {  // :489
    box(out, x, 1.5, W - 3 + 0.03, 0.85, 1.5, 0.03, Rgb{0.3, 0.2, 0.14}, 0);  // :490
    for (int k = 0; k < 4; k++) { const double t = (k + 0.5) / 4; box(out, x, 3 + t * 0.85, W - 3 + 0.03, 0.85 * std::sqrt(1 - t * t), 0.11, 0.03, Rgb{0.3, 0.2, 0.14}, 0); }  // :491
  }
  {  // :493
    SignSpec ss; ss.type = "flat"; ss.text = "BEACH CHALET"; ss.h = 0.4; ss.face = "roman"; ss.colour = Rgb{0.4, 0.15, 0.1}; ss.tracking = 0.15; ss.lit = "front";
    sign(out, ss, signPoint(0, G - 0.35, W + 0.02, 0.0));
  }
}

// :673 usfGym — the War Memorial Gym at the Sobrato Center, USF: a pale stucco hall with a folded-panel front, a thin oversailing roof, a zig-zag canopy over the doors, a cream end block.
inline void usfGym(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx, hz = fit.hz;  // :674
  const Rgb CRM{0.9, 0.86, 0.74}, PANEL{0.78, 0.8, 0.8}, FRAME{0.6, 0.66, 0.72};  // :675
  const double H = jsMax(12, jsMin(18, fit.height != 0 && !std::isnan(fit.height) ? fit.height : 15));  // :676
  box(out, 0, H / 2, 0, hx, H / 2, hz, CRM, surfaceTag("stucco"));  // :677
  // the folded panel wall on the front: panels angled alternately
  const int n = (int)jsMax(4, jsRound(hx / 3));  // :679
  for (int k = 0; k < n; k++) {  // :680
    const double x0 = -hx + 4 + ((double)k / n) * (2 * hx - 6), x1 = -hx + 4 + ((double)(k + 1) / n) * (2 * hx - 6);  // :681
    const double out1 = k % 2 ? 0.6 : 0.1, out2 = k % 2 ? 0.1 : 0.6;  // :682
    out.quad({V3{x0, 4.5, hz + out1}, V3{x1, 4.5, hz + out2}, V3{x1, H - 0.5, hz + out2}, V3{x0, H - 0.5, hz + out1}}, V3{0, 0, 1}, UVQ, PANEL, 0);  // :683
    box(out, x0, (H + 4) / 2, hz + out1 + 0.03, 0.05, (H - 4.5) / 2, 0.05, FRAME, 0);  // :684
    for (double y : {7.0, 9.5, 12.0}) if (y < H - 1) box(out, (x0 + x1) / 2, y, hz + 0.4, (x1 - x0) / 2, 0.04, 0.05, FRAME, 0);  // :685
  }
  // the thin roof on its beams
  box(out, 0, H + 0.1, 0.5, hx + 0.5, 0.12, hz + 1.2, Rgb{0.85, 0.85, 0.83}, 0);  // :688
  for (double x = -hx + 1; x < hx; x += 2.2) box(out, x, H - 0.2, hz + 0.9, 0.08, 0.18, 0.5, Rgb{0.8, 0.74, 0.6}, 0);  // :689
  // the zig-zag canopy over the doors
  for (int k = 0; k < n; k++) {  // :691
    const double x0 = -hx + 4 + ((double)k / n) * (2 * hx - 6), x1 = -hx + 4 + ((double)(k + 1) / n) * (2 * hx - 6), xm = (x0 + x1) / 2;  // :692
    out.quad({V3{x0, 4.6, hz}, V3{xm, 4.0, hz}, V3{xm, 4.0, hz + 2.2}, V3{x0, 4.6, hz + 2.2}}, V3{0, 1, 0}, UVQ, Rgb{0.88, 0.88, 0.86}, 0);  // :693
    out.quad({V3{xm, 4.0, hz}, V3{x1, 4.6, hz}, V3{x1, 4.6, hz + 2.2}, V3{xm, 4.0, hz + 2.2}}, V3{0, 1, 0}, UVQ, Rgb{0.88, 0.88, 0.86}, 0);  // :694
  }
  box(out, 0, 1.9, hz + 0.03, hx - 4, 1.9, 0.03, Rgb{0.15, 0.15, 0.16}, 0);  // :696
  // the end block and its lettering
  box(out, -hx + 2, (H - 2) / 2, hz + 0.4, 2.2, (H - 2) / 2, 0.4, CRM, surfaceTag("stucco"));  // :698
  {  // :699
    SignSpec ss; ss.type = "flat"; ss.text = "UNIVERSITY OF SAN FRANCISCO"; ss.h = 0.3; ss.face = "roman"; ss.colour = Rgb{0.25, 0.25, 0.25}; ss.lit = "none"; ss.w = 3.8;
    sign(out, ss, signPoint(-hx + 2, H - 4, hz + 0.85, 0.0));
  }
  {  // :700
    SignSpec ss; ss.type = "flat"; ss.text = "SOBRATO CENTER"; ss.h = 0.25; ss.face = "roman"; ss.colour = Rgb{0.25, 0.25, 0.25}; ss.lit = "none"; ss.w = 2.6;
    sign(out, ss, signPoint(-hx + 2, H - 4.6, hz + 0.85, 0.0));
  }
  // the planted terrace in front, its wall to the street
  box(out, 2, 0.75, hz + 4.5, hx - 2, 0.75, 2.2, CRM, surfaceTag("stucco"));  // :702
  for (int k = 0; k < 8; k++) box(out, -hx + 4 + k * 0.05, 0.1 + k * 0.1, hz + 6.4 - k * 0.3, 1.6, 0.1 + k * 0.1, 0.16, Rgb{0.7, 0.68, 0.65}, surfaceTag("concrete"));  // :703
}

// :286 fortMasonBlock — a Fort Mason block: a punched stucco box under a hipped red tile roof, roof vents along the ridge, a red fire stair down the +x end.
inline void fortMasonBlock(MeshBuilder& out, const Fit& fit) {
  const double H = jsMax(8, jsMin(14, fit.height > 0 ? fit.height - 3 : 11));  // :288
  const Rgb RED_FRAME{0.5, 0.14, 0.1};  // :289
  TowerFace pun;  // :291
  pun.kind = FaceKind::punched; pun.wall = Rgb{0.9, 0.87, 0.78}; pun.glass = RED_FRAME; pun.floor = 3.6; pun.pitch = 3.2; pun.solid = 0.62; pun.material = "stucco";
  Tier t1;  // :291
  t1.to = 1; t1.face = pun;
  Crown cr;  // :293
  cr.kind = "hip"; cr.height = jsMin(4.5, fit.hz * 0.45); cr.inset = -0.6; cr.colour = TILE_RED; cr.material = "tile";
  TowerSpec spec;  // :290
  spec.height = H; spec.tiers = {t1}; spec.crown = cr;
  tower(out, fit, spec);  // :290
  // the roof vents along the ridge: small gabled boxes
  const int n = (int)jsMax(1, std::floor(fit.hx / 14));  // :297
  for (int k = 0; k < n; k++) {  // :298
    const double x = -fit.hx + ((k + 0.5) / n) * 2 * fit.hx;  // :299
    box(out, x, H + jsMin(4.5, fit.hz * 0.45) * 0.75, 0, 1.0, 0.7, 1.0, Rgb{0.9, 0.87, 0.78}, surfaceTag("stucco"));  // :300
    sf_batch_1006_ts::ridgeX(out, x - 1, x + 1, -1, 1, H + jsMin(4.5, fit.hz * 0.45) * 0.75 + 0.7, 0.6, TILE_RED, surfaceTag("tile"), false, 0.15);  // :301
  }
  // a red fire stair down the +x end wall: landings at each floor and flights between
  const Rgb FIRE{0.65, 0.12, 0.1};  // :305
  for (int f = 1; f * 3.6 < H; f++) {  // :307
    const double y = f * 3.6;  // :308
    box(out, fit.hx + 0.7, y, fit.hz * 0.4, 0.7, 0.05, 1.4, FIRE, surfaceTag("metal"));  // :309
    box(out, fit.hx + 1.38, y + 0.5, fit.hz * 0.4, 0.02, 0.5, 1.4, FIRE, surfaceTag("metal"));  // :310
    // the flight up from the landing below
    const int steps = 8;  // :312
    for (int k = 0; k < steps; k++) {  // :313
      const double t = (double)k / steps;  // :314
      box(out, fit.hx + 0.7, y - 3.6 + 3.6 * t, fit.hz * 0.4 + (f % 2 ? -1 : 1) * (1.4 - 2.8 * t), 0.6, 0.03, 0.17, FIRE, surfaceTag("metal"));  // :315
    }
  }
}

// :503 bayModel — the Bay Model visitor centre, Sausalito: a long low warehouse of barrel vaults side by side, each ending on the water in a semicircular arch.
inline void bayModel(MeshBuilder& out, const Fit& fit) {
  const double L = jsMax(30, fit.hx), W = jsMax(15, fit.hz);  // :504
  const Rgb WALL{0.84, 0.72, 0.62}, ROOF{0.7, 0.68, 0.64}, SHADE{0.25, 0.22, 0.2};  // :505
  const double st = surfaceTag("stucco"), conc = surfaceTag("concrete");  // :506
  const double E = 6;  // :507 the walls' height, where each vault springs
  const int n = (int)jsMax(3, jsRound((2 * L) / 22));  // :508
  const double r = L / n;  // :509 each vault's radius (its span is 2r)
  box(out, 0, E / 2, 0, L, E / 2, W, WALL, st);  // :510
  for (int k = 0; k < n; k++) {  // :511
    const double cx = -L + r + k * 2 * r;  // :512
    // the vault, running back from the water (along z), as a half cylinder of panels
    const int N = 12;  // :514
    for (int i = 0; i < N; i++) {  // :515
      const double a0 = ((double)i / N) * M_PI, a1 = ((double)(i + 1) / N) * M_PI;  // :516
      const auto P = [&](double a, double z) { return V3{cx + jsCos(a) * r, E + jsSin(a) * r * 0.55, z}; };  // :517
      const double am = (a0 + a1) / 2;  // :518
      out.quad({P(a0, -W), P(a1, -W), P(a1, W), P(a0, W)}, V3{jsCos(am), jsSin(am), 0}, UVQ, ROOF, conc);  // :519
      // the arch's face on the water front and the back: the lunette, shadowed (a deep porch / tall window)
      for (double s : {-1.0, 1.0}) {  // :521
        if (s > 0) out.quad({V3{cx, E, W}, P(a0, W), P(a1, W), V3{cx, E, W}}, V3{0, 0, s}, UVQ, SHADE, 0);  // :522
        else out.quad({V3{cx, E, -W}, P(a1, -W), P(a0, -W), V3{cx, E, -W}}, V3{0, 0, s}, UVQ, WALL, 0);  // :522
      }
      // the arch's rim, a thick band
      box(out, cx + jsCos(am) * r, E + jsSin(am) * r * 0.55, W + 0.15, 0.25 + std::fabs(jsSin(am)) * 0.2, 0.25 + std::fabs(jsCos(am)) * 0.3, 0.2, WALL, st);  // :525
    }
    // the porch under each arch: a dark recess with a pale wall and a round window in it
    box(out, cx, E / 2, W - 1.2, r * 0.7, E / 2 - 0.2, 0.05, Rgb{0.78, 0.66, 0.56}, st);  // :528
    box(out, cx - r * 0.3, 3.2, W - 1.1, 0.5, 0.5, 0.03, SHADE, 0);  // :529
  }
  // the piers between the arches' feet, standing proud on the water front
  for (int k = 0; k <= n; k++) box(out, -L + k * 2 * r, E / 2, W + 0.2, 0.9, E / 2, 0.4, WALL, st);  // :533
}

// :547 tajArch — one arch on the houseboat front (the TS arch closure): a sill panel, courses closing to a point, a keystone.
inline void tajArch(MeshBuilder& out, double x, double w, double y0, double h, double hz, const Rgb& SH, const Rgb& W) {
  box(out, x, y0 + h * 0.35, hz + 0.02, w, h * 0.35, 0.03, SH, 0);  // :548
  // the pointed head: courses closing to a point
  for (int k = 0; k < 7; k++) {  // :550
    const double t = (k + 0.5) / 7;  // :551
    box(out, x, y0 + h * 0.7 + t * h * 0.3, hz + 0.02, w * std::pow(1 - t, 0.8), h * 0.3 / 14, 0.03, SH, 0);  // :552
  }
  box(out, x, y0 + h + 0.15, hz + 0.05, 0.12, 0.12, 0.04, W, 0);  // :554
}

// :542 tajMahalHouseboat — a white Mughal pavilion on a float at Sausalito: a cusped-arch front, corner pinnacles, two chhatris with onion domes, a jali rail.
inline void tajMahalHouseboat(MeshBuilder& out, const Fit& /*fit*/) {
  const Rgb W{0.95, 0.96, 0.95}, SH{0.78, 0.82, 0.8}, DARK{0.55, 0.6, 0.58};  // :543
  const double st = surfaceTag("stucco");  // :544
  const double hx = 6, hz = 5, H = 6.4;  // :545
  // the float
  box(out, 0, -0.1, 0, hx + 0.4, 0.45, hz + 0.4, Rgb{0.3, 0.3, 0.32}, 0);  // :547
  box(out, 0, H / 2 + 0.35, 0, hx, H / 2, hz, W, st);  // :548
  box(out, 0, H + 0.45, 0, hx + 0.15, 0.12, hz + 0.15, W, st);  // :549
  // the front: the big cusped arch, the relief panel over it, side arches
  tajArch(out, 0, 1.6, 0.6, 4.4, hz, SH, W);  // :562
  for (int k = 0; k < 8; k++) box(out, -1.6 + k * 0.46, 5.75, hz + 0.04, 0.12, 0.12, 0.02, DARK, 0);  // :563
  for (double s : {-1.0, 1.0}) { tajArch(out, s * 3.8, 0.9, 0.6, 2.8, hz, SH, W); tajArch(out, s * 3.8, 0.9, 3.7, 1.9, hz, SH, W); }  // :564
  for (double s : {-1.0, 1.0}) box(out, s * 2.3, H / 2 + 0.35, hz + 0.08, 0.12, H / 2, 0.08, W, st);  // :565
  // the corner pinnacles
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) {  // :567
    prism(out, sx * (hx + 0.1), sz * (hz + 0.1), 0.35, H + 1.4, 0.16, 8, W, st, 0.13);  // :568
    prism(out, sx * (hx + 0.1), sz * (hz + 0.1), H + 1.4, H + 1.8, 0.16, 8, W, st, 0.02);  // :569
  }
  // the two chhatris on the roof: four posts and a cusped arcade, a wide eave, a drum, the onion dome and finial
  for (double s : {-1.0, 1.0}) {  // :572
    const double cx = s * 3.6, y0 = H + 0.55, C = 1.6;  // :573
    for (double ax : {-1.0, 1.0}) for (double az : {-1.0, 1.0}) box(out, cx + ax * C, y0 + 1.1, az * C, 0.12, 1.1, 0.12, W, st);  // :574
    const std::pair<double, double> nxz[4] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};  // :575
    for (const auto& nn : nxz) box(out, cx + nn.first * C, y0 + 2.0, nn.second * C, nn.second ? C : 0.06, 0.18, nn.first ? C : 0.06, W, st);  // :575
    box(out, cx, y0 + 2.3, 0, C + 0.5, 0.08, C + 0.5, W, st);  // :576
    prism(out, cx, 0, y0 + 2.38, y0 + 2.8, 1.25, 16, W, st);  // :577
    // the onion: swelling out and drawing in to a point
    const std::pair<double, double> prof[7] = {{0, 1.25}, {0.35, 1.5}, {0.75, 1.45}, {1.1, 1.1}, {1.4, 0.6}, {1.65, 0.2}, {1.8, 0.02}};  // :579
    for (int k = 0; k + 1 < 7; k++) prism(out, cx, 0, y0 + 2.8 + prof[k].first, y0 + 2.8 + prof[k + 1].first, prof[k].second, 16, W, st, prof[k + 1].second);  // :580
    box(out, cx, y0 + 4.75, 0, 0.04, 0.2, 0.04, W, 0);  // :581
  }
  prism(out, 0, 0, H + 0.55, H + 6.5, 0.05, 6, W, surfaceTag("metal"), 0.03);  // :583
  // the jali rail along the deck at the front
  for (double x = -hx; x <= hx; x += 0.25) box(out, x, 0.75, hz + 0.35, 0.02, 0.4, 0.02, W, 0);  // :585
  box(out, 0, 1.15, hz + 0.35, hx, 0.04, 0.04, W, 0);  // :586
}

// :134 fortMasonChapel — Fort Mason's chapel: white stucco Mission style, a gabled front, a tiled hood over the arched door, a corner bell tower, the flagpole.
inline void fortMasonChapel(MeshBuilder& out, const Fit& fit) {
  using namespace sf_batch_1006_ts;
  const double st = surfaceTag("stucco"), tile = surfaceTag("tile");  // :135
  const size_t v0 = out.positions.size();  // :136
  const double L = jsMax(9, fit.hz), W = jsMin(jsMax(5, fit.hx), 8);  // :137
  const double E = 6.5, R = W * 0.55;  // :138
  const Rgb STUCCO{0.92, 0.9, 0.86};  // :139
  box(out, 0, E / 2, 0, L, E / 2, W, STUCCO, st);  // :140
  // the battered foot
  box(out, 0, 0.6, 0, L + 0.25, 0.6, W + 0.25, STUCCO, st);  // :142
  ridgeX(out, -L, L, -W, W, E, R, TILE_RED, tile, false, 0.3);  // :143
  for (double s : {-1.0, 1.0}) gableX(out, s * L, -W, W, E, R, STUCCO, st, (int)s);  // :144
  // the coping along the front gable's rakes
  for (double s : {-1.0, 1.0}) {  // :147
    const int steps = 8;  // :148
    for (int k = 0; k < steps; k++) {  // :149
      const double t0 = (double)k / steps, t1 = (double)(k + 1) / steps;  // :150
      const double z0 = s * W * (1 - t0), z1 = s * W * (1 - t1), y0 = E + R * t0, y1 = E + R * t1;  // :151
      box(out, L + 0.12, (y0 + y1) / 2 + 0.15, (z0 + z1) / 2, 0.15, std::fabs(y1 - y0) / 2 + 0.15, std::fabs(z1 - z0) / 2, STUCCO, st);  // :152
    }
  }
  // the quatrefoil, the arched door, its tiled hood, the steps
  box(out, L + 0.05, E + R * 0.55, 0, 0.05, 0.55, 0.55, Rgb{0.85, 0.83, 0.8}, st);  // :157
  box(out, L + 0.08, E + R * 0.55, 0, 0.03, 0.3, 0.3, Rgb{0.3, 0.3, 0.32}, 0);  // :158
  box(out, L + 0.04, 1.9, 0, 0.04, 1.4, 0.9, Rgb{0.45, 0.28, 0.16}, 0);  // :159
  for (int k = 0; k < 5; k++) { const double t = (k + 0.5) / 5; box(out, L + 0.05, 3.3 + t * 0.9, 0, 0.05, 0.1, 0.9 * std::sqrt(1 - t * t) + 0.01, Rgb{0.45, 0.28, 0.16}, 0); }  // :160
  box(out, L + 0.35, 2.4, 0, 0.35, 2.4, 1.6, STUCCO, st);  // :161
  ridgeX(out, L, L + 0.8, -1.8, 1.8, 4.8, 0.7, TILE_RED, tile, false, 0.1);  // :162
  for (int k = 0; k < 4; k++) box(out, L + 0.9 + k * 0.32, 0.45 - k * 0.12, 0, 0.16, 0.45 - k * 0.12, 1.5, Rgb{0.8, 0.79, 0.76}, surfaceTag("concrete"));  // :163
  windowsX(out, L, 1, -W + 1, -W + 2.2, 1, 2.2, 3.4, 0.6, GLASS, WHITE);  // :164
  windowsX(out, L, 1, W - 2.2, W - 1, 1, 2.2, 3.4, 0.6, GLASS, WHITE);  // :165
  windowsZ(out, W, 1, -L + 1.5, L - 3, 4, 2.4, 5.0, 0.9, GLASS, WHITE);  // :166
  windowsZ(out, -W, -1, -L + 1.5, L - 3, 4, 2.4, 5.0, 0.9, GLASS, WHITE);  // :167
  // the bell tower at the front corner, its two arched openings and red tile cap
  const double tx = L - 1.6, tz = -W + 1.3, T = 1.45, TH = E + R + 2.6;  // :169
  box(out, tx, TH / 2, tz, T, TH / 2, T, STUCCO, st);  // :170
  for (double k : {-0.6, 0.6}) {  // :171
    for (const auto& nn : {std::pair<double, double>{1, 0}, {0, -1}}) {
      const double nx = nn.first, nz = nn.second;
      box(out, tx + nx * (T + 0.02) + nz * k * 0, TH - 1.3, tz + nz * (T + 0.02) + (nx != 0 ? k : 0), nx != 0 ? 0.02 : 0.3, 0.75, nz != 0 ? 0.02 : 0.3, Rgb{0.12, 0.1, 0.1}, 0);  // :172
    }
  }
  box(out, tx, TH + 0.12, tz, T + 0.2, 0.12, T + 0.2, STUCCO, st);  // :174
  prism(out, tx, tz, TH + 0.24, TH + 1.1, (T + 0.3) * 1.41, 4, TILE_RED, tile, 0.1);  // :175
  // the flagpole in front, ~15 m, a ball at the top, a flag
  const double fx = L + 9;  // :177
  prism(out, fx, 0, 0, 15.3, 0.12, 8, Rgb{0.92, 0.92, 0.9}, surfaceTag("metal"), 0.06);  // :178
  prism(out, fx, 0, 15.3, 15.55, 0.13, 8, Rgb{0.85, 0.7, 0.3}, surfaceTag("metal"), 0.13);  // :179
  for (int b = 0; b < 7; b++) box(out, fx, 14.6 - b * 0.16, 1.15, 0.01, 0.08, 1.05, b % 2 ? WHITE : Rgb{0.7, 0.12, 0.16}, 0);  // :180
  box(out, fx, 14.4, 0.62, 0.012, 0.4, 0.52, Rgb{0.15, 0.2, 0.45}, 0);  // :181
  xToZ(out, v0);  // :182
}

// :378 spreckelsMansion — the Spreckels Mansion: a Beaux-Arts palace, ionic columns along the real wall edges, cartouches, little iron balconies.
inline void spreckelsMansion(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);  // :379
  const Rgb STONE{0.97, 0.96, 0.92};  // :380
  const double st = surfaceTag("ashlar");  // :381
  const double H = 17;  // :382
  TowerFace bf;  // :384
  bf.kind = FaceKind::punched; bf.wall = Rgb{0.95, 0.94, 0.9}; bf.glass = GLASS; bf.floor = 4.6; bf.pitch = 3.4; bf.solid = 0.55; bf.arched = true; bf.material = "ashlar";
  TowerFace uf;  // :385
  uf.kind = FaceKind::punched; uf.wall = STONE; uf.glass = GLASS; uf.floor = 5.4; uf.pitch = 3.4; uf.solid = 0.5; uf.arched = true; uf.head = "architrave"; uf.material = "ashlar";
  BaseSpec base;  // :384
  base.height = 4.6; base.face = bf;
  Tier t1;  // :385
  t1.to = 1; t1.face = uf;
  CornicePlace c1, c2;  // :386
  c1.at = 4.7; c1.depth = 0.35; c1.colour = STONE;
  c2.at = H - 1.4; c2.depth = 0.9; c2.height = 0.7; c2.colour = STONE;
  Crown cr;  // :387
  cr.kind = "balustrade"; cr.height = 1.1; cr.colour = STONE; cr.material = "ashlar";
  TowerSpec spec;  // :383
  spec.height = H; spec.base = base; spec.tiers = {t1}; spec.cornices = {c1, c2}; spec.crown = cr;
  Fit rf = fit; rf.ring = ring;
  tower(out, rf, spec);  // :383
  // :393 the columns follow the real walls (the footprint's own edges)
  const double Hr = fit.height > 0.6 * H && fit.height < 1.6 * H ? fit.height : H;  // :394
  const double top = Hr - 1.6;  // :395
  for (size_t i = 0; i < ring.size(); i++) {  // :396
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];  // :397
    const double len = jsHypot({b.x - a.x, b.z - a.z});  // :398
    if (len < 8 || std::fabs(b.z - a.z) > 0.03 * len) continue;  // :399
    const double nz = b.x > a.x ? -1 : 1;  // :400
    auto zAt = [&](double x) { return a.z + ((x - a.x) / (b.x - a.x)) * (b.z - a.z); };  // :401
    const double x0 = jsMin(a.x, b.x);  // :402
    const double bays = jsMax(2, jsRound(len / 3.4));  // :403
    const double gap = len / bays;  // :404
    for (int k = 1; k < bays; k++) {  // :405
      const double x = x0 + k * gap;  // :406
      const double wz = zAt(x);  // :407
      for (double d : {-0.45, 0.45}) {  // :408
        box(out, x + d, (4.8 + top) / 2, wz + nz * 0.2, 0.22, (top - 4.8) / 2, 0.22, STONE, st);  // :409
        box(out, x + d, top - 0.1, wz + nz * 0.25, 0.32, 0.18, 0.3, STONE, st);  // :410
        box(out, x + d, 4.9, wz + nz * 0.25, 0.3, 0.12, 0.28, STONE, st);  // :411
      }
      box(out, x, 10.4, wz + nz * 0.08, 0.45, 0.35, 0.08, Rgb{0.95, 0.94, 0.9}, st);  // :413
    }
    for (int k = 0; k < bays; k++) {  // :415
      const double x = x0 + (k + 0.5) * gap;  // :416
      const double wz = zAt(x);  // :417
      box(out, x, 5.4, wz + nz * 0.3, 0.8, 0.06, 0.3, Rgb{0.2, 0.2, 0.2}, surfaceTag("metal"));  // :418
      for (int j = 0; j < 6; j++) box(out, x - 0.7 + j * 0.28, 5.85, wz + nz * 0.58, 0.015, 0.45, 0.015, Rgb{0.15, 0.15, 0.15}, 0);  // :419
      box(out, x, 6.3, wz + nz * 0.58, 0.8, 0.03, 0.03, Rgb{0.15, 0.15, 0.15}, 0);  // :420
    }
  }
}

// :889 oneFrontPavilion — the silver-clad coffee-shop pavilion at One Front Street: curved ends, a glass front, café tables, a round-columned canopy.
inline void oneFrontPavilion(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);  // :890
  const Rgb SILVER{0.82, 0.83, 0.84};  // :891
  const double H = 9;  // :892
  TowerFace bl;  // :894
  bl.kind = FaceKind::blank; bl.wall = SILVER; bl.material = "metal";
  Tier t1;  // :894
  t1.to = 1; t1.face = bl;
  Crown cr;  // :895
  cr.kind = "parapet"; cr.height = 0.4; cr.colour = SILVER; cr.material = "metal";
  TowerSpec spec;  // :893
  spec.height = H; spec.tiers = {t1}; spec.crown = cr;
  Fit rf = fit; rf.ring = ring;
  tower(out, rf, spec);  // :893
  // the front: the long side toward the plaza (+z)
  const double hx = fit.hx, f = fit.hz;  // :898
  box(out, 0, 1.7, f + 0.03, hx * 0.55, 1.6, 0.03, Rgb{0.3, 0.36, 0.38}, surfaceTag("glass"));  // :899
  for (double x = -hx * 0.55; x <= hx * 0.55 + 0.01; x += 1.5) box(out, x, 1.7, f + 0.06, 0.04, 1.6, 0.03, Rgb{0.6, 0.62, 0.64}, 0);  // :900
  box(out, 0, 3.6, f + 0.1, hx * 0.6, 0.25, 0.1, SILVER, surfaceTag("metal"));  // :901
  box(out, 0, 5.4, f + 0.03, hx * 0.75, 1.1, 0.03, Rgb{0.12, 0.14, 0.16}, surfaceTag("glass"));  // :902
  box(out, 0, 7.15, f + 0.12, hx * 0.5, 0.45, 0.06, Rgb{0.1, 0.32, 0.24}, 0);  // :903
  {  // :905
    SignSpec ss; ss.type = "flat"; ss.text = "FIRST REPUBLIC BANK"; ss.h = 0.38; ss.face = "roman"; ss.colour = Rgb{0.95, 0.94, 0.88}; ss.lit = "front"; ss.w = hx * 0.9;
    sign(out, ss, signPoint(0, 7.15, f + 0.2, 0.0));
  }
  box(out, 0, 3.95, f + 0.12, 1.4, 0.2, 0.05, Rgb{0.25, 0.15, 0.1}, 0);  // :906
  {  // :907
    SignSpec ss; ss.type = "flat"; ss.text = "Philz Coffee"; ss.h = 0.22; ss.face = "roman"; ss.italic = true; ss.colour = Rgb{0.95, 0.85, 0.6}; ss.lit = "front"; ss.w = 2.6;
    sign(out, ss, signPoint(0, 3.95, f + 0.18, 0.0));
  }
  // the café tables and umbrellas on the plaza
  for (double x : {-hx * 0.3, hx * 0.3}) {  // :909
    { const Rgb cloth{0.95, 0.93, 0.86}; if (fine::cafe(out, x, 0, f + 3, 0, 0.75, {0.85, 0.85, 0.83}, {0.85, 0.85, 0.83}, &cloth)) continue; }   // (port)
    prism(out, x, f + 3, 0, 2.3, 0.03, 6, Rgb{0.5, 0.5, 0.5}, 0);  // :910
    prism(out, x, f + 3, 2.1, 2.6, 1.3, 8, Rgb{0.95, 0.93, 0.86}, 0, 0.05);  // :911
    for (double dx : {-0.8, 0.8}) box(out, x + dx, 0.38, f + 3, 0.35, 0.02, 0.35, Rgb{0.85, 0.85, 0.83}, 0);  // :912
  }
  // the curved canopy over the tower's entrance at the +x end, on its column
  prism(out, hx + 3, f - 2, 4.6, 5.4, 4.2, 20, SILVER, surfaceTag("metal"));  // :915
  prism(out, hx + 3, f - 2, 0, 4.6, 0.35, 12, SILVER, surfaceTag("metal"));  // :916
}

// Builds one batch-1006 landmark by its key (batch-1006.ts SF_BUILDERS); false when the key is not ported here.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "spreckelsMansion") { spreckelsMansion(out, fit); return true; }
  if (key == "fortMasonChapel") { fortMasonChapel(out, fit); return true; }
  if (key == "oneFrontPavilion") { oneFrontPavilion(out, fit); return true; }
  if (key == "tajMahalHouseboat") { tajMahalHouseboat(out, fit); return true; }
  if (key == "bayModel") { bayModel(out, fit); return true; }
  if (key == "fortMasonBlock") { fortMasonBlock(out, fit); return true; }
  if (key == "usfGym") { usfGym(out, fit); return true; }
  if (key == "beachChalet1006") { beachChalet(out, fit); return true; }
  if (key == "presidioChapel") { presidioChapel(out, fit); return true; }
  if (key == "spreckelsGreenhouse") { spreckelsGreenhouse(out, fit); return true; }
  if (key == "steppedCondo") { steppedCondo(out, fit); return true; }
  if (key == "kalmanovitzHall") { kalmanovitzHall(out, fit); return true; }
  if (key == "kendrickHall") { kendrickHall(out, fit); return true; }
  int64_t bid = 0;
  if (beachKey(key, bid)) { beachTownhouse(out, fit, (double)bid); return true; }
  if (key == "harneyScience") { harneyScience(out, fit); return true; }
  if (key == "windArrows") { windArrows(out, fit); return true; }
  if (key == "fortMasonGate") { fortMasonGate(out, fit); return true; }
  if (key == "alcatrazSmokestack") { alcatrazSmokestack(out, fit); return true; }
  if (key == "angelLight") { angelLight(out, fit); return true; }
  if (key == "detentionBarracks") { detentionBarracks(out, fit); return true; }
  if (key == "brickParkRestaurant") { brickParkRestaurant(out, fit); return true; }
  if (key == "haskellHouse") { haskellHouse(out, fit); return true; }
  if (key == "generalsResidence") { generalsResidence(out, fit); return true; }
  if (key == "pierBarrelHouse") { pierBarrelHouse(out, fit); return true; }
  return false;
}

// True for the keys this header builds.
inline bool has(const std::string& key) {
  int64_t id = 0;
  if (beachKey(key, id)) return true;
  for (const char* k : {"spreckelsMansion", "fortMasonChapel", "oneFrontPavilion", "tajMahalHouseboat", "bayModel", "fortMasonBlock", "usfGym", "beachChalet1006", "presidioChapel", "spreckelsGreenhouse", "steppedCondo", "harneyScience", "kalmanovitzHall", "kendrickHall", "windArrows", "fortMasonGate", "alcatrazSmokestack", "angelLight", "detentionBarracks", "brickParkRestaurant", "pierBarrelHouse", "haskellHouse", "generalsResidence"}) if (key == k) return true;
  return false;
}

}  // namespace sf_batch_1006
}  // namespace geo
