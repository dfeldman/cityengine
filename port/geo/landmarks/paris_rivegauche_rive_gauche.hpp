// landmarks/paris/rivegauche/rive-gauche.ts — mk2Bibliotheque, lesFrigos, halleAuxFarines, ugcBercy, bercyVillageNorth, bercyVillageSouth.
// Line-by-line; `// rive-gauche.ts:N`. File-local names in geo::rive_gauche_ts. The `sign(...)` calls (MeshBuilder.signs) are real.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "paris_palaces_common.hpp"
#include "paris_rivegauche_common.hpp"

namespace geo {
namespace rive_gauche_ts {
using namespace geo::palaces;
using namespace geo::rivegauche_ts;
inline constexpr double FIXED_ = 0;
// rive-gauche.ts:7
inline constexpr double MK2_HX = 17.05;
inline constexpr double MK2_HZ = 49.7;
inline const Ring& MK2() { static const Ring r = pts({-17.0, 47.1, -16.3, 23.1, -14.4, 23.0, -14.3, 16.8, -16.1, 16.8, -13.8, -49.7, 6.8, -49.2, 13.9, 18.0, 11.8, 18.2, 11.4, 23.9, 14.5, 23.6, 17.0, 47.9, 13.0, 49.7, -15.2, 49.0}); return r; }

// rive-gauche.ts:21
inline void drawMk2(MeshBuilder& out) {
  const Rgb panelStone = hex("#cfc6b4");
  const Rgb white = hex("#eeeeea");
  const Rgb glass = hex("#2c3a42");
  const Ring r = wound({MK2()})[0];
  const double H = 15;
  hull(out, {r}, 0, H, panelStone, hex("#7d7f7c"));
  ribbons(out, {r}, {{0, 3.1}}, glass, 0.05, 0.25, 3);
  ribbons(out, {r}, {{3.1, 3.5}, {H - 0.5, H}}, white, 0.12, 0, 1);
  // rive-gauche.ts:30 — the stone's panel joints, on the long walls
  for (size_t i = 0; i < r.size(); i++) {
    const Wall w = wallOn(out, r[i], r[(i + 1) % r.size()]);
    if (w.L < 20) continue;
    const double n = jsRound(w.L / 2.8);
    for (int j = 1; j < n; j++) w.rect((w.L * j) / n - 0.025, (w.L * j) / n + 0.025, 3.5, H - 0.5, shade(panelStone, 0.84), 0.07);
    for (double y : {5.4, 7.4, 9.4, 11.4}) w.rect(0, w.L, y - 0.025, y + 0.025, shade(panelStone, 0.84), 0.07);
  }
  // rive-gauche.ts:38 — the portico
  const double zF = -49.7;
  rectOn(out, F::mz, zF, -13.8, -6.5, 3.5, H - 0.5, hex("#7b9a96"), 0.09);
  for (double x = -13.8; x <= -6.5; x += 1.46) rectOn(out, F::mz, zF, x - 0.04, x + 0.04, 3.5, H - 0.5, white, 0.12);
  for (double y = 5; y < H - 0.5; y += 1.6) rectOn(out, F::mz, zF, -13.8, -6.5, y - 0.03, y + 0.03, white, 0.12);
  const double CZ0 = zF - 8.5;
  const double CZ1 = zF + 3;
  const double CX0 = -18;
  const double CX1 = 11;
  const double CY = 15.7;
  // rive-gauche.ts:48 — the canopy
  block(out, CX0, CX1, CZ0, CZ1, CY, CY + 0.7, white);
  for (double z = CZ0 + 0.1; z < CZ1; z += 1.9) block(out, CX0 + 0.1, CX1 - 0.1, z, z + 0.05, CY - 0.05, CY, shade(white, 0.82));
  for (double x : {CX0 + 0.5, (CX0 * 2 + CX1) / 3, (CX0 + CX1 * 2) / 3, CX1 - 0.5}) {
    prism(out, x, CZ0 + 0.6, 0, CY, 0.17, 6, white, FIXED_, 0.27);
  }
  for (double z : {CZ0 + 0.6 + (CZ1 - CZ0) * 0.5, CZ1 - 0.5}) {
    prism(out, CX0 + 0.5, z, 0, CY, 0.17, 6, white, FIXED_, 0.27);
    prism(out, CX1 - 0.5, z, 0, CY, 0.17, 6, white, FIXED_, 0.27);
  }
  // rive-gauche.ts:61 — the logo, the name, the poster screen
  {
    SignSpec s1; s1.type = "flat"; s1.text = "mk2"; s1.h = 2.3; s1.face = "grotesque"; s1.weight = "bold"; s1.colour = hex("#1a1a1c"); s1.lit = "none";
    sign(out, s1, signPoint(-2.5, 9.6, zF - 0.14, SIGN_PI));
    SignSpec s2; s2.type = "flat"; s2.text = "Biblioth\u00e8que"; s2.h = 0.75; s2.face = "roman"; s2.colour = hex("#a4262c"); s2.lit = "none";
    sign(out, s2, signPoint(-2.5, 7.4, zF - 0.14, SIGN_PI));
  }
  rectOn(out, F::mz, zF, 1.6, 6.3, 6.1, 9.1, hex("#8c2d33"), 0.11);
  rectOn(out, F::mz, zF, 2, 5.9, 6.4, 8.8, hex("#d4a23a"), 0.13);
  for (double x = -5; x < 6; x += 1.1) rectOn(out, F::mz, zF, x, x + 0.8, 3.7, 4.8, noise(x, 2) > 0.5 ? hex("#ece6d6") : hex("#2b2b2e"), 0.11);
}

// rive-gauche.ts:70
inline constexpr double FRIGOS_HX = 29.1;
inline constexpr double FRIGOS_HZ = 42.9;
inline const Ring& FRIGOS() { static const Ring r = pts({29.1, 27.9, 16.3, 42.9, -6.4, 24.1, -8.0, 25.9, -22.0, 14.2, -24.9, 11.9, -24.4, 8.8, -27.3, 8.0, -26.4, 4.2, -29.0, 1.1, -28.2, -2.2, -26.8, -3.5, -23.4, -3.8, 0.5, -42.9, 26.1, -26.9, 15.5, -9.6, 18.1, -7.9, 15.9, -4.3, 13.3, -5.8, 4.4, 8.6, 9.3, 12.8, 10.1, 11.9}); return r; }

// rive-gauche.ts:84
inline void drawFrigos(MeshBuilder& q) {
  Pal p = palette("#8c8570", "#4a4f55");
  const Rgb stained = hex("#74705e");
  const double EAVES = 22;
  p.trim = shade(p.stone, 0.9); p.deep = stained; p.glass = hex("#2c3338");
  ExtrudeOpts eo;
  eo.eaves = EAVES; eo.bay = 5.2; eo.win = 1.5; eo.rise = 5; eo.inset = 2.4; eo.frames = false; eo.dormers = true;
  eo.storeys = {Storey{0, 2.2}, Storey{4.4, 2}, Storey{8.8, 2}, Storey{13.2, 2}, Storey{17.6, 2}};
  extrude(q, {FRIGOS()}, p, eo);
  // rive-gauche.ts:95 — stains, tags and paint, on the walls of 6 m or more
  const Ring r = wound({FRIGOS()})[0];
  const std::array<Rgb, 6> PAINT = {{hex("#cfc7ad"), hex("#9b3c2e"), hex("#2f4a63"), hex("#c98a2f"), hex("#3f6b4e"), hex("#e6e2d8")}};
  for (size_t i = 0; i < r.size(); i++) {
    const Wall w = wallOn(q, r[i], r[(i + 1) % r.size()]);
    if (w.L < 6) continue;
    for (int k = 0; k < jsRound(w.L / 6); k++) {
      const double u = noise((double)i, k) * (w.L - 3) + 1.5;
      const double y = 0.2 + noise(k, (double)i + 3) * 16;
      w.rect(u - 0.5, u + 0.5 + noise((double)i + k, 1) * 3, y, y + 1 + noise(k, 9) * 5, shade(stained, 0.86 + noise(k, (double)i) * 0.3), 0.06);
    }
    for (int k = 0; k < jsRound(w.L / 9); k++) {
      const double u = 1 + noise((double)i + 7, k) * (w.L - 4);
      const double y = 0.3 + noise(k + 4, (double)i) * 3;
      w.rect(u, u + 1.4 + noise(k, 3) * 2.2, y, y + 0.9 + noise((double)i, k + 2) * 1.5, PAINT[(i + k) % PAINT.size()], 0.1);
    }
  }
  // rive-gauche.ts:113 — the water tower, on OSM's rounded corner
  const double TX = -27.2, TZ = -0.8, R = 4.3;
  const Rgb wall = hex("#7f7966");
  prism(q, TX, TZ, 0, 25, R, 16, wall, FIXED_);
  for (double y : {8.0, 13.0, 18.0, 22.6}) q.quad({{V3{TX - 0.5, y, TZ - R - 0.05}, V3{TX + 0.5, y, TZ - R - 0.05}, V3{TX + 0.5, y + 1.3, TZ - R - 0.05}, V3{TX - 0.5, y + 1.3, TZ - R - 0.05}}}, V3{0, 0, -1}, UVQ, hex("#2c3338"), FIXED_);
  prism(q, TX, TZ, 25, 26.8, R, 16, shade(wall, 0.9), FIXED_, R + 1.2);
  for (int k = 0; k < 16; k++) {
    const double a0 = ((double)k / 16) * M_PI * 2, a1 = ((double)(k + 1) / 16) * M_PI * 2;
    const Rgb c = k % 2 ? hex("#d6d2c0") : hex("#a79a78");
    const double rr = R + 1.2;
    q.quad({{V3{TX + jsCos(a0) * rr, 26.8, TZ + jsSin(a0) * rr}, V3{TX + jsCos(a1) * rr, 26.8, TZ + jsSin(a1) * rr}, V3{TX + jsCos(a1) * rr, 31.6, TZ + jsSin(a1) * rr}, V3{TX + jsCos(a0) * rr, 31.6, TZ + jsSin(a0) * rr}}},
           V3{jsCos((a0 + a1) / 2), 0, jsSin((a0 + a1) / 2)}, UVQ, c, FIXED_);
  }
  prism(q, TX, TZ, 31.6, 32, R + 1.25, 16, hex("#a79a78"), FIXED_, R + 1);
}

// rive-gauche.ts:131
inline constexpr double FARINES_HX = 78.3;
inline constexpr double FARINES_HZ = 16.2;

// rive-gauche.ts:150
inline void drawFarines(MeshBuilder& out) {
  const Rgb concrete = hex("#a8a598");
  const Rgb deep = shade(concrete, 0.78);
  const Rgb glass = hex("#2b343a");
  const Rgb louvre = shade(concrete, 0.66);
  const Rgb red = hex("#5b2230");
  const Rgb yellow = hex("#d9b95e");
  const double EAVES = 21;
  const double X0 = -64.7, X1 = 78.2;
  // rive-gauche.ts:160 — the wings and the nave under the vault
  block(out, X0, 58.4, -16.2, -7, 0, EAVES, concrete);
  block(out, 58.4, X1, -8.8, -7, 0, EAVES, concrete);
  block(out, X0, X1, 9, 16.2, 0, EAVES, concrete);
  block(out, X0, X1, -7, 9, 0, EAVES + 0.5, deep);
  // rive-gauche.ts:166 — the vault: ribbed, its ends the half-round
  const double CZ = 1, HW = 8.2, SPRING = EAVES + 0.5, RISE = 6.5;
  const int segs = 10;
  for (int k = 0; k < segs; k++) {
    const double a0 = ((double)k / segs) * M_PI, a1 = ((double)(k + 1) / segs) * M_PI;
    auto Z = [&](double a) -> double { return CZ - jsCos(a) * HW; };
    auto Y = [&](double a) -> double { return SPRING + jsSin(a) * RISE; };
    panel(out, {{V3{X0, Y(a0), Z(a0)}, V3{X1, Y(a0), Z(a0)}, V3{X1, Y(a1), Z(a1)}, V3{X0, Y(a1), Z(a1)}}}, V3{0, SPRING - 2, CZ}, k % 2 ? hex("#8f8d82") : hex("#9b998d"));
    for (int i = 0; i <= 24; i++) {
      const double x = X0 + ((X1 - X0) * i) / 24;
      panel(out, {{V3{x - 0.18, Y(a0) + 0.1, Z(a0)}, V3{x + 0.18, Y(a0) + 0.1, Z(a0)}, V3{x + 0.18, Y(a1) + 0.1, Z(a1)}, V3{x - 0.18, Y(a1) + 0.1, Z(a1)}}}, V3{0, SPRING - 2, CZ}, shade(concrete, 0.72));
    }
    // rive-gauche.ts:176 — the gables: a fan of pale yellow panes, ribs between
    for (double x : {X0, X1}) {
      const double d = x == X0 ? -0.1 : 0.1;
      panel(out, {{V3{x + d, SPRING, CZ}, V3{x + d, Y(a0), Z(a0)}, V3{x + d, Y(a1), Z(a1)}, V3{x + d, SPRING, CZ}}}, V3{0, SPRING, CZ}, k % 2 ? yellow : shade(yellow, 0.88));
      out.quad({{V3{x + d * 1.3, SPRING, CZ - 0.09}, V3{x + d * 1.3, SPRING, CZ + 0.09}, V3{x + d * 1.3, Y(a1), Z(a1) + 0.09}, V3{x + d * 1.3, Y(a1), Z(a1) - 0.09}}}, V3{jsSign(d), 0, 0}, UVQ, concrete, FIXED_);
    }
  }
  // rive-gauche.ts:182 — the gables' arches themselves
  for (double x : {X0, X1}) {
    const double d = x == X0 ? -0.15 : 0.15;
    for (int k = 0; k < segs; k++) {
      const double a0 = ((double)k / segs) * M_PI, a1 = ((double)(k + 1) / segs) * M_PI;
      auto P = [&](double a, double r) -> V3 { return {x + d, SPRING + jsSin(a) * RISE * r, CZ - jsCos(a) * HW * r}; };
      out.quad({{P(a0, 1), P(a1, 1), P(a1, 1.1), P(a0, 1.1)}}, V3{jsSign(d), 0, 0}, UVQ, concrete, FIXED_);
    }
  }
  // rive-gauche.ts:190 — the long walls
  const int STOREYS = 5;
  const double fh = EAVES / STOREYS;
  auto bays = [&](F f, double plane, double x0, double x1, const std::function<bool(double)>& keep) {
    const double n = jsRound((x1 - x0) / 5.2);
    const double b = (x1 - x0) / n;
    for (int i = 0; i < n; i++) {
      const double xm = x0 + b * (i + 0.5);
      const bool special = !keep(xm);
      if (special) continue;
      for (int s = 1; s < STOREYS; s++) {
        const double y = s * fh;
        const bool lv = noise(i, s) > 0.62;
        rectOn(out, f, plane, xm - 2.05, xm + 2.05, y + 0.65, y + fh - 0.75, lv ? louvre : glass, 0.04);
        if (lv) { for (int k = 1; k < 4; k++) rectOn(out, f, plane, xm - 2.05, xm + 2.05, y + 0.65 + k * 0.6, y + 0.65 + k * 0.6 + 0.08, shade(louvre, 1.2), 0.06); }
        else rectOn(out, f, plane, xm - 0.04, xm + 0.04, y + 0.65, y + fh - 0.75, deep, 0.06);
      }
      rectOn(out, f, plane, xm - 2, xm + 2, 0.5, fh - 0.6, glass, 0.04);
      slabOn(out, f, plane, xm + b / 2 - 0.3, xm + b / 2 + 0.3, 0, EAVES, 0.26, shade(concrete, 1.04));
    }
    for (int s = 1; s <= STOREYS; s++) slabOn(out, f, plane, x0, x1, s * fh - 0.28, s * fh, 0.14, shade(concrete, 1.03));
  };
  // rive-gauche.ts:215 — the tall glazed slots, with the dark red porch under each
  const double SLOTS[2] = {-30, 22};
  auto slotted = [&](double x) -> bool { for (double s : SLOTS) if (std::fabs(x - s) < 5.3) return false; return true; };
  bays(F::mz, -16.2, X0, 58.4, slotted);
  bays(F::pz, 16.2, X0, X1, slotted);
  const std::array<std::pair<F, double>, 2> walls = {{{F::mz, -16.2}, {F::pz, 16.2}}};
  for (const auto& fp : walls) {
    const F f = fp.first;
    const double plane = fp.second;
    for (double s : SLOTS) {
      rectOn(out, f, plane, s - 5, s + 5, 0, 5, red, 0.06);
      rectOn(out, f, plane, s - 4.2, s + 4.2, 0, 4.2, hex("#1b1a1c"), 0.08);
      rectOn(out, f, plane, s - 4.4, s + 4.4, 6.2, EAVES - 1.2, glass, 0.06);
      for (double x = -3; x <= 3; x += 1.5) rectOn(out, f, plane, s + x - 0.05, s + x + 0.05, 6.2, EAVES - 1.2, hex("#7a7f7f"), 0.08);
    }
  }
  // rive-gauche.ts:229 — the balconies
  for (double x : {-49.0, -8.0, 41.0}) {
    for (F f : {F::mz, F::pz}) slabOn(out, f, f == F::mz ? -16.2 : 16.2, x, x + 4, 9.2, 10.2, 1.1, hex("#55595a"));
  }
  // rive-gauche.ts:233 — the gable walls under the fan
  const std::array<std::pair<F, double>, 2> gables = {{{F::mx, X0}, {F::px, X1}}};
  for (const auto& fp : gables) {
    const F f = fp.first;
    const double plane = fp.second;
    for (int s = 1; s < STOREYS; s++) {
      for (double z = -12; z <= 12; z += 4) rectOn(out, f, plane, z - 1.2, z + 1.2, s * fh + 0.8, s * fh + fh - 0.8, s == 3 && std::fabs(z) < 5 ? yellow : glass, 0.05);
    }
    rectOn(out, f, plane, -8, 8, 0, 4, hex("#2d2a2b"), 0.05);
  }
  // rive-gauche.ts:240 — the low glass hall at the south-west end
  block(out, -74.8, X0, -15.7, 15.7, 0, 6.6, hex("#50646c"));
  for (double z = -15; z <= 15; z += 2.5) rectOn(out, F::mx, -74.8, z - 0.05, z + 0.05, 0, 6.6, hex("#d0d4d2"), 0.05);
  rectOn(out, F::mx, -74.8, -15.7, 15.7, 3.2, 3.3, hex("#d0d4d2"), 0.05);
}

// rive-gauche.ts:248
inline constexpr double UGC_HX = 35.4;
inline constexpr double UGC_HZ = 24.4;
inline const Ring& UGC() { static const Ring r = pts({-35.4, -24.3, -15.5, -23.0, -15.5, -19.3, -9.9, -20.4, -9.8, -23.5, 1.4, -23.8, 2.6, -19.6, 7.0, -19.6, 7.1, -23.4, 35.4, -24.4, 35.4, 21.3, 7.1, 20.8, 7.0, 18.5, -5.4, 16.2, -7.8, 20.4, -15.7, 18.7, -15.6, 23.3, -35.4, 24.4}); return r; }

// rive-gauche.ts:264
inline void drawUgc(MeshBuilder& out) {
  const Rgb metal = hex("#3a3a3d");
  const Rgb white = hex("#e6e7e4");
  const Rgb blue = hex("#1f49a8");
  const Rgb glass = hex("#2f3f49");
  const double H = 24;
  const Ring r = wound({UGC()})[0];
  hull(out, {r}, 0, H, metal, hex("#55585a"));
  // rive-gauche.ts:274 — the ribs of the metal cladding on the long walls
  for (size_t i = 0; i < r.size(); i++) {
    const Wall w = wallOn(out, r[i], r[(i + 1) % r.size()]);
    if (w.L < 9) continue;
    const double n = jsRound(w.L / 1.2);
    for (int j = 1; j < n; j++) w.rect((w.L * j) / n - 0.13, (w.L * j) / n + 0.13, 2.4, H - 0.3, j % 2 ? shade(metal, 1.35) : shade(metal, 0.85), 0.06);
    for (double y = 6; y < H; y += 4.5) w.rect(0, w.L, y - 0.05, y + 0.05, shade(metal, 0.7), 0.09);
    w.rect(0, w.L, 0, 2.4, hex("#7c7f80"), 0.05);
    w.rect(0, w.L, H - 0.5, H + 0.3, hex("#6a6d6f"), 0.1);
  }
  // rive-gauche.ts:284 — the recess on the Cour's axis
  const double X0 = -9.6, X1 = 1.2, Z = -19.6;
  block(out, X0, X1, -23.5, Z + 1, H - 6.5, H - 0.2, hex("#2d2f31"));
  rectOn(out, F::mz, Z, X0, X1, 6.4, H - 7, glass, 0.04);
  for (double y : {9.5, 12.5, 15.5}) rectOn(out, F::mz, Z, X0, X1, y - 0.1, y + 0.1, white, 0.08);
  for (double x = X0 + 2.7; x < X1; x += 2.7) rectOn(out, F::mz, Z, x - 0.09, x + 0.09, 6.4, H - 7, white, 0.08);
  block(out, X0, X1, -23.4, Z, 6.1, 6.5, white);
  // rive-gauche.ts:291 — the steps
  const int STEPS = 14;
  for (int k = 0; k < STEPS; k++) block(out, X0 + 0.3, X1 - 0.3, -23.4 + (k * 3.8) / STEPS - 3.5, Z + 0.1, (k * 6.0) / STEPS, ((k + 1) * 6.0) / STEPS, k % 2 ? hex("#a9abab") : hex("#c6c8c7"));
  // rive-gauche.ts:294 — the frame's posts and the white truss across
  for (double x : {X0 - 0.2, X0 + (X1 - X0) / 3, X0 + (2 * (X1 - X0)) / 3, X1 + 0.2}) block(out, x - 0.25, x + 0.25, -24, -23.4, 0, H - 2.5, white);
  block(out, X0 - 0.5, X1 + 0.5, -24.2, -23.2, H - 2.8, H - 2, white);
  // rive-gauche.ts:297 — the blue mesh towers either side, each with its poster
  struct Tw { double x0, x1; Rgb c; };
  for (const Tw& t : {Tw{-15.5, -9.9, hex("#d68a3c")}, Tw{1.4, 7, hex("#8a3f72")}}) {
    const double x0 = t.x0, x1 = t.x1;
    const Rgb c = t.c;
    block(out, x0, x1, -24.6, -19, 0, H - 1.5, blue);
    for (double x = x0; x <= x1; x += 0.9) rectOn(out, F::mz, -24.6, x - 0.03, x + 0.03, 0, H - 1.5, shade(blue, 1.5), 0.04);
    for (double y = 1; y < H - 1.5; y += 1.4) rectOn(out, F::mz, -24.6, x0, x1, y - 0.03, y + 0.03, shade(blue, 1.5), 0.04);
    rectOn(out, F::mz, -24.6, x0 + 0.5, x1 - 0.5, 5, H - 3, c, 0.07);
    for (double y = 7; y < H - 4; y += 3) rectOn(out, F::mz, -24.6, x0 + 0.8, x1 - 0.8, y, y + 1, shade(c, 1.35), 0.09);
  }
  // rive-gauche.ts:297 — the oval logo on the blue mesh, by the flank
  const double ox = -22, oz = -24.5, oy = 15;
  for (int k = 0; k < 14; k++) {
    const double a0 = ((double)k / 14) * M_PI * 2, a1 = ((double)(k + 1) / 14) * M_PI * 2;
    out.quad({{V3{ox, oy, oz - 0.1}, V3{ox + jsCos(a0) * 5, oy + jsSin(a0) * 2.8, oz - 0.1}, V3{ox + jsCos(a1) * 5, oy + jsSin(a1) * 2.8, oz - 0.1}, V3{ox, oy, oz - 0.1}}}, V3{0, 0, -1}, UVQ, hex("#1b3f9e"), FIXED_);
  }
  {  // rive-gauche.ts:303
    SignSpec sp; sp.type = "flat"; sp.text = "UGC CIN\u00c9 CIT\u00c9"; sp.h = 0.8; sp.face = "grotesque"; sp.weight = "bold"; sp.colour = hex("#f3c23a"); sp.lit = "self"; sp.w = 8;
    sign(out, sp, signPoint(ox, oy - 0.4, oz - 0.14, SIGN_PI));
  }
}

// rive-gauche.ts:322 — the wine warehouses of the Cour Saint-Emilion
inline void chais(MeshBuilder& out, double hx, double z0, const std::function<double(double)>& rear, double seed) {
  const Rgb stone = hex("#d8cba6");
  const Rgb dressed = hex("#e6dcc0");
  const Rgb tile = hex("#7c5a48");
  const Rgb dark = hex("#2a2a2a");
  const double WALL = 5.4;
  const double RISE = 3.6;
  const double n = jsRound((2 * hx) / 12);
  const double w = (2 * hx) / n;
  const std::array<Rgb, 5> AWNING = {{hex("#7a2230"), hex("#e6e0d0"), hex("#2d3e50"), hex("#7a2230"), hex("#cfc7b4")}};
  for (int i = 0; i < n; i++) {
    const double x0 = -hx + w * i, x1 = x0 + w, xm = (x0 + x1) / 2;
    const double z1 = rear(xm);
    const double eave = 0.25;
    auto gableEnd = [&](double z, double sign_) {
      const double d = sign_ < 0 ? -0.01 : 0.01;
      out.quad({{V3{x0, 0, z + d}, V3{x1, 0, z + d}, V3{x1, WALL, z + d}, V3{x0, WALL, z + d}}}, V3{0, 0, sign_}, UVQ, shade(stone, 0.96 + noise(i, seed) * 0.08), FIXED_);
      out.quad({{V3{x0, WALL, z + d}, V3{x1, WALL, z + d}, V3{xm, WALL + RISE, z + d}, V3{xm, WALL + RISE, z + d}}}, V3{0, 0, sign_}, UVQ, shade(stone, 0.96 + noise(i, seed + 1) * 0.08), FIXED_);
    };
    gableEnd(z0, -1);
    gableEnd(z1, 1);
    // rive-gauche.ts:342 — the roof: two slopes running back from the gable
    const double nl = jsHypot({RISE, w / 2});
    out.quad({{V3{x0 - eave, WALL - 0.2, z0 - 0.3}, V3{xm, WALL + RISE + 0.1, z0 - 0.3}, V3{xm, WALL + RISE + 0.1, z1 + 0.3}, V3{x0 - eave, WALL - 0.2, z1 + 0.3}}}, V3{-RISE / nl, (w / 2) / nl, 0}, UVQ, shade(tile, 0.94 + noise(seed, i) * 0.12), FIXED_);
    out.quad({{V3{xm, WALL + RISE + 0.1, z0 - 0.3}, V3{x1 + eave, WALL - 0.2, z0 - 0.3}, V3{x1 + eave, WALL - 0.2, z1 + 0.3}, V3{xm, WALL + RISE + 0.1, z1 + 0.3}}}, V3{RISE / nl, (w / 2) / nl, 0}, UVQ, shade(tile, 0.94 + noise(i, seed + 2) * 0.12), FIXED_);
    // rive-gauche.ts:346 — the gable's coping
    for (double s : {-1.0, 1.0}) {
      const double xe = s < 0 ? x0 : x1;
      out.quad({{V3{xe, WALL, z0 - 0.32}, V3{xm, WALL + RISE, z0 - 0.32}, V3{xm, WALL + RISE + 0.25, z0 - 0.32}, V3{xe, WALL + 0.25, z0 - 0.32}}}, V3{0, 0, -1}, UVQ, dressed, FIXED_);
    }
    // rive-gauche.ts:351 — the door and its neighbours, the round light over
    const Wall wall = wallOn(out, P2{x0, z0}, P2{x1, z0});
    wall.arch(w / 2, 0, 3.6, 4.5, dressed, 0.03);
    wall.arch(w / 2, 0, 2.8, 4.0, noise(i, 5) > 0.6 ? hex("#3f5a4e") : dark, 0.05);
    for (double s : {-1.0, 1.0}) {
      wall.arch(w / 2 + s * 3.7, 0.9, 1.9, 3.1, dressed, 0.03);
      wall.arch(w / 2 + s * 3.7, 1, 1.3, 2.7, dark, 0.05);
    }
    wall.disc(w / 2, WALL + 1.3, 0.62, dressed, 0.03);
    wall.disc(w / 2, WALL + 1.3, 0.42, dark, 0.05);
    // rive-gauche.ts:361 — an awning here and there
    if (noise(i, seed + 7) > 0.45) {
      const Rgb c = AWNING[(size_t)std::floor(noise(seed, i + 3) * AWNING.size()) % AWNING.size()];
      const double zo = z0 - 3.4;
      panel(out, {{V3{x0 + 1.2, 3.4, z0 - 0.1}, V3{x1 - 1.2, 3.4, z0 - 0.1}, V3{x1 - 1.2, 2.7, zo}, V3{x0 + 1.2, 2.7, zo}}}, V3{xm, 0, z0 + 2}, c);
      out.quad({{V3{x0 + 1.2, 2.3, zo}, V3{x1 - 1.2, 2.3, zo}, V3{x1 - 1.2, 2.7, zo}, V3{x0 + 1.2, 2.7, zo}}}, V3{0, 0, -1}, UVQ, shade(c, 0.86), FIXED_);
      for (double x : {x0 + 1.3, x1 - 1.3}) block(out, x - 0.04, x + 0.04, zo - 0.04, zo + 0.04, 0, 2.7, hex("#3a3a3a"));
    }
  }
}
}  // namespace rive_gauche_ts

// rive-gauche.ts:19
inline void mk2Bibliotheque(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, rive_gauche_ts::MK2_HX, rive_gauche_ts::MK2_HZ, [](MeshBuilder& q) { rive_gauche_ts::drawMk2(q); }); }
// rive-gauche.ts:84
inline void lesFrigos(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, rive_gauche_ts::FRIGOS_HX, rive_gauche_ts::FRIGOS_HZ, [](MeshBuilder& q) { rive_gauche_ts::drawFrigos(q); }); }
// rive-gauche.ts:142
inline void halleAuxFarines(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, rive_gauche_ts::FARINES_HX, rive_gauche_ts::FARINES_HZ, [](MeshBuilder& q) { rive_gauche_ts::drawFarines(q); }); }
// rive-gauche.ts:253
inline void ugcBercy(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, rive_gauche_ts::UGC_HX, rive_gauche_ts::UGC_HZ, [](MeshBuilder& q) { rive_gauche_ts::drawUgc(q); }); }
// rive-gauche.ts:367 — OSM way 78271210: the row on the Cour's north-west side
inline void bercyVillageNorth(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, 108.3, 17.1, [](MeshBuilder& q) { rive_gauche_ts::chais(q, 108.3, -17, [](double x) { return x > 13.7 && x < 21.6 ? -0.7 : x > -41.5 && x < -34.9 ? 0.1 : 15.5; }, 3); });
}
// rive-gauche.ts:372 — OSM way 78271293: the row on the Cour's south-east side
inline void bercyVillageSouth(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, 98, 22.4, [](MeshBuilder& q) { rive_gauche_ts::chais(q, 98, -22.4, [](double x) { return x > 51.1 ? 4.6 : x > -11 ? -2.6 : 9.6 + ((-11 - x) * 12.8) / 78; }, 11); });
}

}  // namespace geo
