// landmarks/sf/batch-1006.ts — THE OWNER'S 2026-10-06 LIST: small buildings in the Presidio, at Fort Mason and by the beach.
// One header for the 49 builders of that file. Line-by-line; `// batch-1006.ts:N` tags. Helpers that the TS keeps file-local
// live in geo::sf_batch_1006_ts. Side channels the C++ MeshBuilder lacks are documented no-ops: sign() (signage.hpp) and the
// rotors windArrows pushes (its vanes turn in their own animated mesh, so the static mesh keeps only the pivots).
#pragma once
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "fit.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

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

// :348 windArrows — a tall white fluted pole, with a column of pivots up one side. The vanes are animated rotors (see top).
inline void windArrows(MeshBuilder& out, const Fit& /*fit*/) {
  const Rgb POLE{0.93, 0.93, 0.92};  // :349
  const double H = 12;  // :350
  prism(out, 0, 0, 0, H, 0.16, 12, POLE, surfaceTag("metal"), 0.13);  // :351
  prism(out, 0, 0, H, H + 0.25, 0.13, 12, POLE, surfaceTag("metal"), 0.02);  // :352
  prism(out, 0, 0, -0.05, 0.25, 0.4, 12, Rgb{0.75, 0.75, 0.73}, surfaceTag("concrete"), 0.36);  // :353
  const int N = 22;  // :354
  for (int k = 0; k < N; k++) {  // :355
    const double y = 3.2 + ((double)k / (N - 1)) * (H - 2.8);  // :356
    // :359 the vane is an out.rotors entry in TS (turns on its own pivot): not in the static mesh.
    box(out, 0.17, y, 0, 0.04, 0.05, 0.04, Rgb{0.6, 0.6, 0.6}, 0);  // :364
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
    // :335 sign(FORT MASON CENTER) — side channel, documented no-op (signage.hpp)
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
  // :874 sign(name) — side channel, documented no-op (signage.hpp)
}

// :874 (pierBarrelHouse) the BARREL HOUSE on its pier
inline void pierBarrelHouse(MeshBuilder& out, const Fit& fit) { pierRestaurant(out, fit, "BARREL HOUSE", Rgb{0.58, 0.46, 0.36}); }

// Builds one batch-1006 landmark by its key (batch-1006.ts SF_BUILDERS); false when the key is not ported here.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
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
  for (const char* k : {"windArrows", "fortMasonGate", "alcatrazSmokestack", "angelLight", "detentionBarracks", "brickParkRestaurant", "pierBarrelHouse", "haskellHouse", "generalsResidence"}) if (key == k) return true;
  return false;
}

}  // namespace sf_batch_1006
}  // namespace geo
