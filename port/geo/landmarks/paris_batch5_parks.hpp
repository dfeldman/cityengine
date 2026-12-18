// landmarks/paris/batch5/parks.ts — batch 5's squares' small structures, line-by-line. `// parks.ts:N` tags on every block.
// File-local names live in geo::batch5_parks_ts. out.water jets go to MeshBuilder.water.
// Ported so far: cainLapidaire, anneFrankPergola, vivianiFontaine, robinierCrutch, vivianiStones, fontaineVierge, boucicautMonument, boucicautKiosk, ajaccioBust, ajaccioGroup, ajaccioStele, arsenalBoatsSouth, arsenalBoatsNorth, tinoBay, tinoStar, tinoSculptures.
#pragma once
#include <algorithm>
#include <array>
#include <functional>
#include <cmath>
#include <string>
#include <vector>
#include <cmath>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "gothic.hpp"
#include "paris_batch3_parks.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {

namespace batch5_parks_ts {  // parks.ts file-local names
// parks.ts:12 — hash(a, b): the fract of a sine, V8-faithful
inline double hash(double a, double b) {
  const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return v - std::floor(v);
}
// parks.ts:13 — groundOf(fit): ground at a point, the model's groundAt or its grade
inline std::function<double(double, double)> groundOf(const Fit& fit) {
  return [&fit](double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); };
}
// parks.ts:4 — Math.PI, the same double as V8's
inline constexpr double kPi = 3.141592653589793;
// parks.ts:9-10
inline constexpr double M = 111320, K = 73270;
// parks.ts:11
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// parks.ts:14
inline const Rgb STONE = hex("#8f8775"), PALE = hex("#958c7a"), WORN = hex("#7a7364"), BRONZE = hex("#39423a"), STEEL = hex("#1f2224"), LEAF = hex("#3f5a31");
// parks.ts:15
inline const double ashlar = surfaceTag("ashlar"), metal = surfaceTag("metal"), foliage = surfaceTag("foliage"), concrete = surfaceTag("concrete");

// parks.ts:19 — disc(out, x, z, y, r, n, c, tag): a flat disc at y, `r` across, n sides, its fan in wedges
inline void disc(MeshBuilder& out, double x, double z, double y, double r, int n, const Rgb& c, double tag = 0) {
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * kPi * 2, a1 = ((double)(i + 1) / n) * kPi * 2;
    out.quad({{{x, y, z}, {x + jsSin(a0) * r, y, z + jsCos(a0) * r}, {x + jsSin(a1) * r, y, z + jsCos(a1) * r}, {x, y, z}}}, {0, 1, 0}, UV, c, tag);
  }
}

// parks.ts:27 — fan(out, x, z, a0, a1, n, r0, r1, y0, y1, c, tag): an upright ring of n quads from a0 to a1
inline void fan(MeshBuilder& out, double x, double z, double a0, double a1, int n, double r0, double r1, double y0, double y1, const Rgb& c, double tag = 0) {
  for (int i = 0; i < n; i++) {
    const double p = a0 + ((a1 - a0) * i) / n, q = a0 + ((a1 - a0) * (i + 1)) / n, m = (p + q) / 2;
    const double ny = r0 == r1 ? 0 : y0 == y1 ? 1 : 0.7;
    const double nh = y0 == y1 ? 0 : 1;
    const V3 nn = {jsSin(m) * nh, ny, jsCos(m) * nh};
    out.quad({{{x + jsSin(p) * r0, y0, z + jsCos(p) * r0}, {x + jsSin(q) * r0, y0, z + jsCos(q) * r0}, {x + jsSin(q) * r1, y1, z + jsCos(q) * r1}, {x + jsSin(p) * r1, y1, z + jsCos(p) * r1}}}, nn, UV, c, tag);
  }
}

// parks.ts:36 — PERGOLA: points along the pergola's curve, in metres from the entry's own place at (455, 430)
inline const std::array<V2, 9> PERGOLA = {{
    {(412 - 455) * 0.16, (430 - 490) * 0.16}, {(397 - 455) * 0.16, (430 - 462) * 0.16}, {(395 - 455) * 0.16, (430 - 432) * 0.16},
    {(404 - 455) * 0.16, (430 - 406) * 0.16}, {(424 - 455) * 0.16, (430 - 384) * 0.16}, {(450 - 455) * 0.16, (430 - 372) * 0.16},
    {(478 - 455) * 0.16, (430 - 372) * 0.16}, {(500 - 455) * 0.16, (430 - 380) * 0.16}, {(520 - 455) * 0.16, (430 - 392) * 0.16}}};
// parks.ts:304 — BOATS_S: the moored boats, read off the photograph (x0, y0, x1, y1 in its pixels)
inline const std::vector<std::array<double, 4>> BOATS_S = {{290, 32, 318, 40}, {262, 60, 305, 68}, {262, 90, 298, 98}, {245, 115, 288, 125}, {238, 158, 278, 170}, {222, 182, 256, 192}, {205, 248, 240, 258}, {195, 280, 235, 285}, {190, 310, 228, 318}, {182, 338, 218, 348}, {172, 365, 222, 378}, {165, 395, 210, 402}, {160, 415, 195, 425}, {150, 435, 195, 450}, {140, 475, 180, 485}, {138, 495, 180, 502}, {130, 515, 162, 525}, {118, 545, 160, 560}, {112, 572, 158, 586}, {105, 600, 142, 612}, {95, 625, 132, 640}, {92, 640, 135, 652}, {85, 665, 110, 672}, {78, 685, 120, 695}, {72, 700, 112, 705}, {65, 722, 105, 732}, {55, 745, 95, 755}, {48, 770, 88, 780}, {45, 790, 85, 798}, {25, 850, 72, 862}, {22, 870, 68, 882}, {18, 885, 62, 895}, {10, 900, 60, 915}, {5, 920, 55, 932}, {2, 945, 52, 955}, {405, 8, 395, 40}, {385, 75, 395, 50}, {395, 55, 380, 92}, {382, 115, 375, 160}, {360, 170, 340, 182}, {345, 215, 370, 220}, {340, 228, 365, 240}, {318, 275, 345, 285}, {322, 285, 345, 296}, {320, 325, 300, 340}, {310, 350, 295, 365}, {300, 390, 275, 400}, {298, 405, 275, 415}, {295, 440, 275, 450}, {290, 470, 262, 490}, {282, 515, 262, 522}, {280, 530, 260, 540}, {290, 558, 252, 565}, {262, 675, 248, 740}, {235, 755, 222, 795}, {250, 755, 238, 810}, {240, 825, 225, 900}, {250, 822, 240, 882}, {240, 905, 225, 980}};
// parks.ts:309 — BOATS_N: the moored boats, read off the photograph (x0, y0, x1, y1 in its pixels)
inline const std::vector<std::array<double, 4>> BOATS_N = {{632, 55, 706, 72}, {628, 75, 700, 100}, {615, 115, 684, 138}, {612, 132, 670, 155}, {605, 148, 652, 165}, {600, 170, 658, 188}, {592, 185, 640, 202}, {588, 205, 625, 222}, {582, 225, 640, 245}, {578, 245, 630, 260}, {575, 258, 620, 275}, {568, 272, 620, 292}, {562, 292, 605, 310}, {556, 310, 605, 328}, {535, 410, 510, 472}, {512, 552, 482, 638}, {498, 555, 480, 630}, {465, 645, 445, 695}, {442, 705, 425, 755}, {428, 765, 402, 845}, {392, 852, 438, 868}, {385, 882, 430, 895}, {382, 898, 422, 920}, {375, 915, 410, 925}, {370, 925, 410, 945}, {360, 968, 395, 982}, {612, 562, 582, 648}, {582, 662, 555, 738}, {535, 802, 505, 858}, {548, 808, 520, 868}, {515, 868, 490, 915}, {528, 878, 505, 930}, {495, 925, 468, 985}, {510, 932, 485, 990}};
// parks.ts:409 — SculptureRow: one stand-in, its OSM node, kind and height
struct SculptureRow {
  double la;
  double lo;
  std::string kind;
  double h;
};
// parks.ts:409 — SCULPTURES: the open-air museum's stand-ins, the OSM node (la, lo), kind, height (the title and maker are in the comments)
inline const std::vector<SculptureRow> SCULPTURES = {
    {48.847174, 2.358874, "plates", 3.5},  // Calder, Les cinq ailes
    {48.847153, 2.36171, "cage", 7},  // Schöffer, Chronos 10
    {48.847097, 2.361491, "block", 2.2},  // Laury, Mind Accumulation
    {48.848216, 2.359673, "totem", 3},  // Kirova, Stèle
    {48.848593, 2.359586, "ring", 2.2},  // Kiyomizu, Belt II
    {48.849049, 2.358784, "blob", 2.4},  // Vitullo, Cœur de Gaucho
    {48.848326, 2.359592, "figure", 2.6},  // Reinhoud, Melmoth
    {48.848219, 2.359485, "steps", 3.2},  // Rougemont, Interpénétration des deux espaces
    {48.848169, 2.359941, "figure", 2.4},  // Ipoustéguy, Hydrorrhage
    {48.847986, 2.360169, "totem", 4.6},  // Colvin, Le Grand Signe
    {48.848011, 2.360322, "blob", 3.4},  // Stahly, Neptune II
    {48.848041, 2.360456, "ring", 3.4},  // Càrdenas, La Grande Fenêtre
    {48.847198, 2.36122, "block", 2.6},  // Pazzi, Granit
    {48.846891, 2.36166, "blob", 2},  // Pan, Sculpture
    {48.847629, 2.361088, "blob", 3.2},  // Etienne-Martin, Demeure I
    {48.847515, 2.36094, "steps", 4.2},  // Di Teana, Structure architecturale
    {48.846747, 2.362175, "figure", 2.3},  // Ipoustéguy, L'homme aux semelles devant
};
}  // namespace batch5_parks_ts

namespace batch5_parks {
using namespace batch5_parks_ts;

// parks.ts:43 — cainLapidaire: the lapidary garden of Square Georges-Cain: an arch, a pediment fragment, drums and a bronze figure
inline void cainLapidaire(MeshBuilder& out, const Fit& fit) {
  const auto G = groundOf(fit);
  // parks.ts:45 — the arch off the Tuileries, against the hedge: two piers with pilasters, its head and cornice
  const double ax = 13.5, az = -1, y = G(ax, az);
  block(out, ax - 3.3, ax - 2.2, az - 0.5, az + 0.5, y - 0.2, y + 5.2, STONE);
  block(out, ax + 2.2, ax + 3.3, az - 0.5, az + 0.5, y - 0.2, y + 5.2, STONE);
  for (int i = 0; i < 6; i++) {
    const double a0 = ((double)i / 6) * kPi, a1 = ((double)(i + 1) / 6) * kPi, r0 = 2.25, Ry = 5.2;
    const double ya0 = y + 3.1 + jsSin(a0) * r0, ya1 = y + 3.1 + jsSin(a1) * r0;
    out.quad({{{ax + jsCos(a0) * r0, ya0, az - 0.5}, {ax + jsCos(a1) * r0, ya1, az - 0.5}, {ax + jsCos(a1) * r0, y + Ry + 0.8, az - 0.5}, {ax + jsCos(a0) * r0, y + Ry + 0.8, az - 0.5}}}, {0, 0, -1}, UV, STONE, ashlar);
    out.quad({{{ax + jsCos(a1) * r0, ya1, az + 0.5}, {ax + jsCos(a0) * r0, ya0, az + 0.5}, {ax + jsCos(a0) * r0, y + Ry + 0.8, az + 0.5}, {ax + jsCos(a1) * r0, y + Ry + 0.8, az + 0.5}}}, {0, 0, 1}, UV, STONE, ashlar);
    out.quad({{{ax + jsCos(a1) * r0, ya1, az - 0.5}, {ax + jsCos(a0) * r0, ya0, az - 0.5}, {ax + jsCos(a0) * r0, ya0, az + 0.5}, {ax + jsCos(a1) * r0, ya1, az + 0.5}}}, {0, -1, 0}, UV, shade(STONE, 0.7), 0);
  }
  block(out, ax - 3.6, ax + 3.6, az - 0.75, az + 0.75, y + 6, y + 6.5, shade(STONE, 1.05));
  // parks.ts:58 — the pediment fragment on its low wall, at the head of the gravel
  const double px = -4, pz = 6, py = G(px, pz);
  block(out, px - 3.4, px + 3.4, pz - 0.4, pz + 0.4, py - 0.2, py + 2.4, WORN);
  out.quad({{{px - 3.4, py + 2.4, pz - 0.42}, {px + 3.4, py + 2.4, pz - 0.42}, {px, py + 3.9, pz - 0.42}, {px, py + 3.9, pz - 0.42}}}, {0, 0, -1}, UV, STONE, ashlar);
  // parks.ts:63 — the drums and capitals along the walk
  for (int i = 0; i < 7; i++) {
    const double x = -5 + i * 2.1 + hash(i, 1) * 0.6;
    const double z = 3 - i * 0.9 + (i % 2 ? 1.6 : -0.4);
    const double gy = G(x, z), r = 0.42 + hash(i, 2) * 0.16;
    if (i % 3 == 2) {
      prism(out, x, z, gy, gy + 0.5, r * 0.7, 8, shade(STONE, 0.95), ashlar, r * 1.25);
      box(out, x, gy + 0.6, z, r * 1.35, 0.1, r * 1.35, STONE, 0);
    } else {
      prism(out, x, z, gy, gy + 0.55 + hash(i, 3) * 0.9, r, 8, shade(WORN, 0.92 + hash(i, 4) * 0.18), ashlar);
    }
  }
  // parks.ts:73 — the figure, in the crescent
  const double fx = 4.8, fz = -2, fy = G(fx, fz);
  prism(out, fx, fz, fy, fy + 1.3, 0.72, 8, PALE, ashlar, 0.6);
  gothic::statue(out, fx, fy + 1.3, fz, 2.1, BRONZE);
}

// parks.ts:85 — anneFrankPergola: the steel hoops of the pergola in a long curve, the climbers over it, and Hommage à Paul Celan
inline void anneFrankPergola(MeshBuilder& out, const Fit& fit) {
  const auto G = groundOf(fit);
  const double w = 2.6, h = 3.1;
  for (size_t i = 0; i + 1 < PERGOLA.size(); i++) {
    const double ax = PERGOLA[i][0], az = PERGOLA[i][1], bx = PERGOLA[i + 1][0], bz = PERGOLA[i + 1][1];
    const double L = jsHypot({bx - ax, bz - az}), n = jsMax(1, jsRound(L / 1.6));
    const double tx = (bx - ax) / L, tz = (bz - az) / L, ox = -tz, oz = tx;  // ox,oz points outward of the court
    for (int k = 0; k <= n; k++) {
      const double x = ax + tx * (L * k) / n, z = az + tz * (L * k) / n, y = G(x, z);
      // parks.ts:93 — a hoop: post, shoulder, across, shoulder, post
      auto P = [&](double d, double up) -> V3 { return {x + ox * d, y + up, z + oz * d}; };
      strut(out, P(-w / 2, 0), P(-w / 2, h * 0.72), 0.07, 0.07, STEEL, metal, false);
      strut(out, P(w / 2, 0), P(w / 2, h * 0.72), 0.07, 0.07, STEEL, metal, false);
      strut(out, P(-w / 2, h * 0.72), P(-w * 0.2, h), 0.07, 0.07, STEEL, metal, false);
      strut(out, P(w * 0.2, h), P(w / 2, h * 0.72), 0.07, 0.07, STEEL, metal, false);
      strut(out, P(-w * 0.2, h), P(w * 0.2, h), 0.07, 0.07, STEEL, metal, false);
    }
    // parks.ts:101 — the climbers over it, in two falls, and the bank's planting behind
    const double yA = G(ax, az), yB = G(bx, bz);
    auto Q = [&](bool isA, double d, double up) -> V3 {
      return isA ? V3{ax + ox * d, yA + up, az + oz * d} : V3{bx + ox * d, yB + up, bz + oz * d};
    };
    const double v = 0.9 + hash(i, 7) * 0.2;
    out.quad({{Q(true, -w * 0.25, h + 0.08), Q(false, -w * 0.25, h + 0.08), Q(false, w * 0.25, h + 0.08), Q(true, w * 0.25, h + 0.08)}}, {0, 1, 0}, UV, shade(LEAF, v), foliage);
    out.quad({{Q(true, w * 0.25, h + 0.08), Q(false, w * 0.25, h + 0.08), Q(false, w * 0.56, h * 0.7), Q(true, w * 0.56, h * 0.7)}}, {ox * 0.7, 0.7, oz * 0.7}, UV, shade(LEAF, v * 0.95), foliage);
    out.quad({{Q(true, -w * 0.56, h * 0.7), Q(false, -w * 0.56, h * 0.7), Q(false, -w * 0.25, h + 0.08), Q(true, -w * 0.25, h + 0.08)}}, {-ox * 0.7, 0.7, -oz * 0.7}, UV, shade(LEAF, v * 1.05), foliage);
    out.quad({{Q(true, w * 0.56, h * 0.7), Q(false, w * 0.56, h * 0.7), Q(false, w * 0.56, 0), Q(true, w * 0.56, 0)}}, {ox, 0, oz}, UV, shade(LEAF, v * 0.85), foliage);
  }
  // parks.ts:110 — Hommage à Paul Celan, at the court's west side: two heaped lumps of bronze on a slab (OSM's node)
  const double cx = (2.354591 - 2.3547017) * K, cz = (48.861573 - 48.8617006) * M, cy = G(cx, cz);
  box(out, cx, cy + 0.08, cz, 1.3, 0.08, 1, PALE, 0);
  batch3_parks::crag(out, cx - 0.2, cy + 0.2, cz, 0.7, 1.15, 0.55, 3.3, BRONZE);
  batch3_parks::crag(out, cx + 0.45, cy + 1.2, cz + 0.05, 0.42, 0.75, 0.36, 5.1, BRONZE);
}

// parks.ts:123 — vivianiFontaine: the Fontaine Saint-Julien, a round basin with a bronze column of reliefs and cloaked figures
inline void vivianiFontaine(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  fan(out, 0, 0, 0, kPi * 2, 16, 5, 5, y, y + 0.5, PALE, ashlar);
  fan(out, 0, 0, 0, kPi * 2, 16, 5, 4.45, y + 0.5, y + 0.5, shade(PALE, 1.06), ashlar);
  batch5_parks_ts::disc(out, 0, 0, y + 0.3, 4.5, 16, hex("#3a4a4d"), surfaceTag("glass"));
  prism(out, 0, 0, y + 0.3, y + 0.75, 1.15, 10, STONE, ashlar, 1);
  prism(out, 0, 0, y + 0.75, y + 3.2, 0.68, 10, BRONZE, metal, 0.6);
  for (int i = 0; i < 3; i++) {
    const double yb = y + 1.1 + i * 0.8;
    for (int k = 0; k < 7; k++) {
      const double a = ((k + (i % 2) * 0.5) / 7) * kPi * 2;
      gothic::statue(out, jsSin(a) * 0.72, yb, jsCos(a) * 0.72, 0.72, shade(BRONZE, 1.05 + hash(i, k) * 0.3));
    }
  }
  prism(out, 0, 0, y + 3.2, y + 3.42, 0.78, 10, shade(BRONZE, 1.1), metal, 0.55);
  prism(out, 0, 0, y + 3.42, y + 3.9, 0.55, 10, BRONZE, metal, 0.04);
  for (int i = 0; i < 5; i++) {  // parks.ts:139 five water jets at the basin
    const double a = (i / 5.0) * kPi * 2;
    out.water.push_back(water::jetF({jsCos(a) * 1.1, y + 0.75, jsSin(a) * 1.1}, {jsCos(a) * 1.2, 1.8, jsSin(a) * 1.2}, 0.05, 0.1));
  }
}

// parks.ts:146 — robinierCrutch: the concrete prop holding the Robinia's leaning trunk, ivy to the fork, and its little fence
inline void robinierCrutch(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const Rgb C = hex("#7d7a71"), T = hex("#3f352a");
  // parks.ts:148 — the trunk's foot, split and hollow, and the ivy on it
  prism(out, 0, 0, y, y + 2.6, 0.62, 8, T, 0, 0.48, false);
  prism(out, 0.08, 0.02, y, y + 1.9, 0.68, 7, hex("#2e4427"), foliage, 0.5, false);
  // parks.ts:151 — the two arms of the crutch, carrying a saddle under the lean
  strut(out, {1.6, y, 0.9}, {0.65, y + 3, 0.35}, 0.2, 0.2, C, concrete);
  strut(out, {1.3, y, -1.1}, {0.65, y + 3, 0.2}, 0.2, 0.2, C, concrete);
  box(out, 0.6, y + 3.05, 0.27, 0.35, 0.1, 0.42, C, concrete);
  // parks.ts:155 — the fence: eight posts and a rail
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * kPi * 2, b = ((double)(i + 1) / 8) * kPi * 2, r = 2.5;
    prism(out, jsSin(a) * r, jsCos(a) * r, y, y + 0.7, 0.03, 4, STEEL, metal, 0.03, false);
    strut(out, {jsSin(a) * r, y + 0.68, jsCos(a) * r}, {jsSin(b) * r, y + 0.68, jsCos(b) * r}, 0.04, 0.04, STEEL, metal, false);
  }
}

// parks.ts:169 — vivianiStones: what Viollet-le-Duc's restoration took off the cathedral: pinnacles, tracery, balustrade and capitals
inline void vivianiStones(MeshBuilder& out, const Fit& fit) {
  const auto G = groundOf(fit);
  for (int i = 0; i < 9; i++) {
    const double x = -5 + i * 1.3 + hash(i, 5) * 0.8, z = (i % 2 ? 1.2 : -1) + hash(i, 6), y = G(x, z);
    const Rgb c = shade(WORN, 0.86 + hash(i, 7) * 0.2);
    const int k = i % 4;
    if (k == 0) {
      block(out, x - 0.45, x + 0.45, z - 0.45, z + 0.45, y, y + 0.6, c);
      gothic::pinnacle(out, x, z, y + 0.6, 2.2, 0.34, c, 1);
    } else if (k == 1) {
      block(out, x - 0.8, x + 0.8, z - 0.2, z + 0.2, y, y + 1.1, c);
      for (double s : {-0.45, 0.0, 0.45}) block(out, x + s - 0.14, x + s + 0.14, z - 0.22, z - 0.2, y + 0.15, y + 0.85, shade(c, 0.45));
    } else if (k == 2) {
      prism(out, x, z, y, y + 0.45, 0.32, 8, c, ashlar, 0.55);
      box(out, x, y + 0.55, z, 0.62, 0.1, 0.62, c, 0);
    } else {
      batch3_parks::crag(out, x, y, z, 0.6, 0.5, 0.45, i * 1.7, c);
    }
  }
}

// parks.ts:189 — fontaineVierge: the Fontaine de la Vierge: an octagonal basin, three tiers of niches and pinnacles, the Virgin on top
inline void fontaineVierge(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const Rgb S = hex("#8c8473"), D = shade(S, 0.42);
  // parks.ts:192 — the basin, its rim and water
  fan(out, 0, 0, kPi / 8, kPi * 2 + kPi / 8, 8, 5.2, 5.2, y, y + 0.75, S, ashlar);
  fan(out, 0, 0, kPi / 8, kPi * 2 + kPi / 8, 8, 5.2, 4.6, y + 0.75, y + 0.75, shade(S, 1.08), ashlar);
  batch5_parks_ts::disc(out, 0, 0, y + 0.55, 4.7, 8, hex("#3a4a4d"), surfaceTag("glass"));
  // parks.ts:196 — the shaft's three tiers: the blind arcade, its figures and pinnacles; each narrower
  auto tier = [&](double y0, double y1, double r, double r1, double fig) {
    prism(out, 0, 0, y0, y1, r, 8, S, ashlar, r1, false);
    prism(out, 0, 0, y1, y1 + 0.25, r1 + 0.22, 8, shade(S, 1.08), 0, r1 + 0.22);
    for (int i = 0; i < 8; i++) {
      const double a = ((i + 0.5) / 8) * kPi * 2, b = ((double)i / 8) * kPi * 2;
      const double sx = jsSin(a), cz = jsCos(a);
      const double m = (r + r1) / 2 * jsCos(kPi / 8) + 0.04;
      const double w = m * 0.26, ty = y0 + (y1 - y0) * 0.14, tt = y1 - (y1 - y0) * 0.18;
      // parks.ts:203 — a dark pointed niche
      auto P = [&](double u, double v) -> V3 { return {sx * m + cz * u, v, cz * m - sx * u}; };
      out.quad({{P(-w, ty), P(w, ty), P(w, tt), P(-w, tt)}}, {sx, 0, cz}, UV, D, 0);
      out.quad({{P(-w, tt), P(w, tt), P(0, tt + w * 1.8), P(0, tt + w * 1.8)}}, {sx, 0, cz}, UV, D, 0);
      if (fig > 0) gothic::statue(out, sx * (m + 0.08), ty, cz * (m + 0.08), fig, shade(S, 1.12));
      gothic::pinnacle(out, jsSin(b) * (r1 + 0.1), jsCos(b) * (r1 + 0.1), y1 + 0.2, 1.7, 0.2, shade(S, 1.05), 1);
    }
  };
  tier(y + 0.55, y + 3.9, 1.95, 1.72, 1.8);
  tier(y + 4.1, y + 6.9, 1.32, 1.12, 1.4);
  tier(y + 7.1, y + 9.1, 0.86, 0.72, 0);
  // parks.ts:216 — the last canopy on its colonnettes, the Virgin under it, and the crown of it
  for (int i = 0; i < 6; i++) {
    const double a = ((double)i / 6) * kPi * 2;
    prism(out, jsSin(a) * 0.58, jsCos(a) * 0.58, y + 9.3, y + 11.1, 0.05, 5, S, 0, 0.05, false);
  }
  gothic::statue(out, 0, y + 9.3, 0, 1.65, shade(S, 1.2));
  prism(out, 0, 0, y + 11.1, y + 12.9, 0.76, 6, S, ashlar, 0.05);
  for (int i = 0; i < 4; i++) {  // parks.ts:222 four water jets at the basin
    const double a = (i / 4.0) * kPi * 2 + 0.4;
    out.water.push_back(water::jetF({jsSin(a) * 2, y + 1.1, jsCos(a) * 2}, {jsSin(a) * 1.5, 1.2, jsCos(a) * 1.5}, 0.05, 0.1));
  }
}

// parks.ts:238 — boucicautMonument: the wall, the exedra with a bench either side, and the group of two benefactresses and a basin
inline void boucicautMonument(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  const Rgb S = hex("#958c7a");
  const double w = 4.6;
  // parks.ts:241 — the wall: its plinth, its panel and rounded head
  block(out, -w, w, 0.8, 1.6, y, y + 0.35, shade(S, 0.92));
  block(out, -w + 0.2, w - 0.2, 1, 1.5, y + 0.35, y + 3, S);
  block(out, -1.9, 1.9, 1, 1.5, y + 3, y + 4.1, S);
  prism(out, 0, 1.25, y + 4.1, y + 4.7, 1.2, 8, S, ashlar, 0.05);
  block(out, -w + 0.1, w - 0.1, 0.92, 1.58, y + 2.95, y + 3.15, shade(S, 1.08));
  // parks.ts:247 — the benches, curved in a little
  for (double s : {-1.0, 1.0}) {
    strut(out, {s * 1.7, y + 0.42, 0.55}, {s * 4.3, y + 0.42, 0.75}, 0.42, 0.14, shade(S, 1.04), 0);
    block(out, s * 4.1 - 0.2, s * 4.1 + 0.2, 0.55, 0.95, y, y + 0.42, shade(S, 0.9));
    block(out, s * 2 - 0.2, s * 2 + 0.2, 0.35, 0.75, y, y + 0.42, shade(S, 0.9));
  }
  // parks.ts:253 — the group, its pedestal and the basin
  block(out, -1.25, 1.25, 0.2, 1.0, y, y + 0.75, shade(S, 0.96));
  for (auto [x, h] : std::array<std::array<double, 2>, 4>{{{-0.6, 1.5}, {0.6, 1.5}, {-1.05, 1}, {1.05, 0.85}}}) {
    gothic::statue(out, x, y + 0.75, 0.55, h, shade(S, 1.1));
  }
  batch5_parks_ts::fan(out, 0, -0.9, kPi / 2, kPi * 1.5, 8, 1.4, 1.4, y, y + 0.28, S, ashlar);
  batch5_parks_ts::disc(out, 0, -0.9, y + 0.16, 1.3, 8, hex("#3a4a4d"), surfaceTag("glass"));
}

// parks.ts:262 — boucicautKiosk: a green iron gazebo at the bend of the walk
inline void boucicautKiosk(MeshBuilder& out, const Fit& fit) {
  const auto G = groundOf(fit);
  const double y = G(0, 0), r = 2.3;
  const Rgb T = hex("#2f4c44");
  prism(out, 0, 0, y, y + 0.25, r + 0.2, 8, STONE, ashlar, r + 0.2);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * kPi * 2, b = ((double)(i + 1) / 8) * kPi * 2;
    prism(out, jsSin(a) * r, jsCos(a) * r, y + 0.25, y + 2.9, 0.05, 6, T, metal, 0.05, false);
    strut(out, {jsSin(a) * r, y + 2.9, jsCos(a) * r}, {jsSin(b) * r, y + 2.9, jsCos(b) * r}, 0.1, 0.14, T, metal, false);
    strut(out, {jsSin(a) * r, y + 0.95, jsCos(a) * r}, {jsSin(b) * r, y + 0.95, jsCos(b) * r}, 0.04, 0.04, T, metal, false);
  }
  prism(out, 0, 0, y + 3, y + 4.2, r + 0.4, 8, shade(T, 1.25), metal, 0.25);
  prism(out, 0, 0, y + 4.2, y + 4.8, 0.2, 6, T, metal, 0.03);
}

// parks.ts:274 — memorial(out, fit, kind): a monument in stone or bronze on its plinth: 0 a bust, 1 a group, 2 a stele with a medallion
inline void memorial(MeshBuilder& out, const Fit& fit, int kind) {
  const double y = fit.grade.value_or(0);
  const Rgb S = hex("#958c7a"), B = BRONZE;
  if (kind == 0) {
    block(out, -0.55, 0.55, -0.55, 0.55, y, y + 0.3, shade(S, 0.9));
    prism(out, 0, 0, y + 0.3, y + 2, 0.38, 4, S, ashlar, 0.32);
    prism(out, 0, 0, y + 2, y + 2.5, 0.28, 8, B, metal, 0.32);
    prism(out, 0, 0, y + 2.5, y + 2.85, 0.14, 8, B, metal, 0.13);
  } else if (kind == 1) {
    block(out, -1.1, 1.1, -0.8, 0.8, y, y + 0.35, shade(S, 0.9));
    block(out, -0.9, 0.9, -0.6, 0.6, y + 0.35, y + 2, S);
    block(out, -1, 1, -0.7, 0.7, y + 2, y + 2.15, shade(S, 1.06));
    gothic::statue(out, -0.25, y + 2.15, 0, 2.2, hex("#a39a87"));
    gothic::statue(out, 0.35, y + 2.15, -0.15, 1.4, hex("#a39a87"));
    gothic::statue(out, 0.05, y + 2.15, 0.35, 0.9, hex("#a39a87"));
  } else {
    block(out, -1, 1, -0.45, 0.45, y, y + 0.3, shade(S, 0.9));
    block(out, -0.72, 0.72, -0.22, 0.22, y + 0.3, y + 2.7, S);
    prism(out, 0, 0, y + 2.7, y + 3.1, 0.7, 4, S, ashlar, 0.2);
    prism(out, 0, -0.22, y + 1.5, y + 1.53, 0.34, 10, B, metal);
  }
}
// parks.ts:295 — ajaccioBust, ajaccioGroup, ajaccioStele: the three monuments of Square d'Ajaccio
inline void ajaccioBust(MeshBuilder& out, const Fit& fit) { memorial(out, fit, 0); }
inline void ajaccioGroup(MeshBuilder& out, const Fit& fit) { memorial(out, fit, 1); }
inline void ajaccioStele(MeshBuilder& out, const Fit& fit) { memorial(out, fit, 2); }

// parks.ts:314 — boat(out, ax, az, bx, bz, y, seed): one moored boat, its hull, deck and cabin, about 34 triangles
inline void boat(MeshBuilder& out, double ax, double az, double bx, double bz, double y, double seed) {
  const double L = jsHypot({bx - ax, bz - az});
  const double tx = (bx - ax) / L, tz = (bz - az) / L, nx = tz, nz = -tx;
  const double B = jsMin(2.2, L * 0.17 + 0.5);
  auto P = [&](double u, double v, double up) -> V3 { return {ax + tx * u + nx * v, y + up, az + tz * u + nz * v}; };
  const bool dark = hash(seed, 1) > 0.8;
  const Rgb hull = dark ? hex("#22303a") : hex("#8e908b");
  const Rgb deck = hash(seed, 2) > 0.5 ? hex("#7d6b4c") : hex("#7c7d78");
  const double bowAt = L - B * 1.2;
  // parks.ts:326 — the hull's sides, flaring to the deck, a sharp bow, a flat stern
  const double f = 0.92;
  auto side = [&](double s) {
    const V3 n = {nx * s, 0.1, nz * s};
    out.quad({{P(0, s * B * f, 0), P(bowAt, s * B * f, 0), P(bowAt, s * B, 0.9), P(0, s * B, 0.9)}}, n, UV, hull, 0);
    out.quad({{P(bowAt, s * B * f, 0), P(L, 0, 0.3), P(L, 0, 1.15), P(bowAt, s * B, 0.9)}}, {nx * s * 0.8 + tx * 0.6, 0.1, nz * s * 0.8 + tz * 0.6}, UV, hull, 0);
  };
  side(1);
  side(-1);
  out.quad({{P(0, -B, 0.9), P(0, -B * f, 0), P(0, B * f, 0), P(0, B, 0.9)}}, {-tx, 0, -tz}, UV, hull, 0);
  // parks.ts:334 — the deck, and at dark hulls a pale rail along it
  out.quad({{P(0, B, 0.9), P(bowAt, B, 0.9), P(bowAt, -B, 0.9), P(0, -B, 0.9)}}, {0, 1, 0}, UV, deck, 0);
  out.quad({{P(bowAt, B, 0.9), P(L, 0, 1.15), P(L, 0, 1.15), P(bowAt, -B, 0.9)}}, {0, 1, 0}, UV, deck, 0);
  // parks.ts:338 — the cabin: its roof whiter than its sides, a dark band of window, and a little wheelhouse on the longer ones
  const double u0 = L * 0.22, u1 = L * 0.66, w = B * 0.72;
  const Rgb CAB = hex("#8f8f8a"), WIN = hex("#242c33");
  const double up0 = 0.9, up1 = L > 12 ? 2.3 : 1.9;
  for (double s : {-1.0, 1.0}) {
    out.quad({{P(u0, s * w, up0), P(u1, s * w, up0), P(u1, s * w, up1), P(u0, s * w, up1)}}, {nx * s, 0, nz * s}, UV, CAB, 0);
    out.quad({{P(u0 + 0.3, s * (w + 0.01), up0 + 0.45), P(u1 - 0.2, s * (w + 0.01), up0 + 0.45), P(u1 - 0.2, s * (w + 0.01), up1 - 0.2), P(u0 + 0.3, s * (w + 0.01), up1 - 0.2)}}, {nx * s, 0, nz * s}, UV, WIN, 0);
  }
  out.quad({{P(u0, w, up1), P(u1, w, up1), P(u1, -w, up1), P(u0, -w, up1)}}, {0, 1, 0}, UV, shade(CAB, 1.05), 0);
  out.quad({{P(u1, -w, up0), P(u1, w, up0), P(u1, w, up1), P(u1, -w, up1)}}, {tx, 0, tz}, UV, WIN, 0);
  out.quad({{P(u0, w, up0), P(u0, -w, up0), P(u0, -w, up1), P(u0, w, up1)}}, {-tx, 0, -tz}, UV, CAB, 0);
}

// parks.ts:357 — boatsOf(out, list, y, cx, cz, seed): each entry's pixels read back to metres from the entry's own pixel
inline void boatsOf(MeshBuilder& out, const std::vector<std::array<double, 4>>& list, double y, double cx, double cz, double seed) {
  for (size_t i = 0; i < list.size(); i++) {
    const auto& t = list[i];
    boat(out, (t[0] - cx) * 0.26, (cz - t[1]) * 0.26, (t[2] - cx) * 0.26, (cz - t[3]) * 0.26, y, seed + (double)i);
  }
}
// parks.ts:363 — arsenalBoatsSouth, arsenalBoatsNorth: the moored boats of the Port de l'Arsenal, two halves
inline void arsenalBoatsSouth(MeshBuilder& out, const Fit& fit) { boatsOf(out, BOATS_S, fit.grade.value_or(0), 300, 500, 11); }
inline void arsenalBoatsNorth(MeshBuilder& out, const Fit& fit) { boatsOf(out, BOATS_N, fit.grade.value_or(0), 500, 500, 137); }

// parks.ts:363 — tinoBay: the dance bay of the Quai Saint-Bernard, a half-round floor with its star and four rising steps
inline void tinoBay(MeshBuilder& out, const Fit& fit) {
  // parks.ts:365 — on the highest of the ground under it, not the front's: the quay falls toward the wall
  const auto G = groundOf(fit);
  const double y = jsMax(jsMax(jsMax(G(0, 0), G(0, 8)), G(-7, 4)), G(7, 4)) + 0.1;
  const Rgb S = hex("#8d8573"), T = shade(S, 1.08);
  const double R = 8.2;
  // parks.ts:368 — the floor, with its star: the half-disc and dark lines from the middle
  fan(out, 0, 0, kPi / 2, -kPi / 2, 14, R, 0.01, y + 0.03, y + 0.03, hex("#7d7666"), 0);
  for (int i = 0; i <= 8; i++) {
    const double a = -kPi / 2 + ((double)i / 8) * kPi;
    const double c = jsSin(a), s = jsCos(a);
    const double w = 0.09;
    out.quad({{{c * 0.4 + s * w, y + 0.05, s * 0.4 - c * w}, {c * R * 0.95 + s * w, y + 0.05, s * R * 0.95 - c * w}, {c * R * 0.95 - s * w, y + 0.05, s * R * 0.95 + c * w}, {c * 0.4 - s * w, y + 0.05, s * 0.4 + c * w}}}, {0, 1, 0}, UV, hex("#3f3b34"), 0);
  }
  for (double r : {3.0, 5.8}) {
    for (int i = 0; i < 12; i++) {
      const double a0 = -kPi / 2 + ((double)i / 12) * kPi, a1 = -kPi / 2 + ((double)(i + 1) / 12) * kPi;
      out.quad({{{jsSin(a0) * r, y + 0.05, jsCos(a0) * r}, {jsSin(a1) * r, y + 0.05, jsCos(a1) * r}, {jsSin(a1) * (r + 0.14), y + 0.05, jsCos(a1) * (r + 0.14)}, {jsSin(a0) * (r + 0.14), y + 0.05, jsCos(a0) * (r + 0.14)}}}, {0, 1, 0}, UV, hex("#3f3b34"), 0);
    }
  }
  // parks.ts:381 — the rising steps round the back, each a riser (facing the floor) and a tread
  for (int k = 0; k < 4; k++) {
    const double r0 = R + k * 0.95, r1 = r0 + 0.95, y0 = y + k * 0.22, y1 = y0 + 0.22;
    for (int i = 0; i < 12; i++) {
      const double a0 = -kPi / 2 + ((double)i / 12) * kPi, a1 = -kPi / 2 + ((double)(i + 1) / 12) * kPi, m = (a0 + a1) / 2;
      auto P = [&](double a, double r, double h) -> V3 { return {jsSin(a) * r, h, jsCos(a) * r}; };
      out.quad({{P(a0, r0, y1), P(a1, r0, y1), P(a1, r0, y0), P(a0, r0, y0)}}, {-jsSin(m), 0, -jsCos(m)}, UV, shade(S, 0.82), 0);
      out.quad({{P(a0, r0, y1), P(a1, r0, y1), P(a1, r1, y1), P(a0, r1, y1)}}, {0, 1, 0}, UV, (k % 2) ? T : S, 0);
    }
  }
}

// parks.ts:397 — tinoStar: the compass of pale and grey stone laid in the quay's paving
inline void tinoStar(MeshBuilder& out, const Fit& fit) {
  const auto G = groundOf(fit);
  const double y = jsMax(jsMax(jsMax(jsMax(G(0, 0), G(8, 0)), G(-8, 0)), G(0, 8)), G(0, -8)) + 0.12;
  const double R = 13;
  const Rgb A = hex("#938b78"), B = hex("#4f4c45");
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * kPi * 2 + kPi / 8, h = kPi / 8;
    const double r = i % 2 ? R : R * 0.62;
    auto P = [&](double ang, double rr) -> V3 { return {jsSin(ang) * rr, y, jsCos(ang) * rr}; };
    out.quad({{P(a, r), P(a + h, R * 0.2), P(a, 0.01), P(a, 0.01)}}, {0, 1, 0}, UV, A, 0);
    out.quad({{P(a, r), P(a, 0.01), P(a - h, R * 0.2), P(a - h, R * 0.2)}}, {0, 1, 0}, UV, B, 0);
  }
}

// parks.ts:419 — sculpture(out, x, z, y, kind, h, seed): a stand-in: a plinth, and the form its title and maker say
inline void sculpture(MeshBuilder& out, double x, double z, double y, const std::string& kind, double h, double seed) {
  const Rgb base = hex("#8f8877");
  const Rgb bronze = shade(BRONZE, 1 + hash(seed, 3) * 0.3);
  if (kind != "plates" && kind != "cage") block(out, x - 0.75, x + 0.75, z - 0.75, z + 0.75, y, y + 0.35, base);
  const double y0 = y + 0.35;
  if (kind == "plates") {
    // parks.ts:425 — black steel plates on edge: five wings pinned round a stem
    for (int i = 0; i < 5; i++) {
      const double a = ((double)i / 5) * kPi * 2 + 0.3, s = jsSin(a), c = jsCos(a), R = 2.6;
      auto P = [&](double u, double v) -> V3 { return {x + s * u, y + v, z + c * u}; };
      out.quad({{P(0.3, 0), P(R, 0), P(R * 0.3, h * 1.1), P(0.3, h * 0.8)}}, {c, 0, -s}, UV, STEEL, metal);
      out.quad({{P(R, 0), P(0.3, 0), P(0.3, h * 0.8), P(R * 0.3, h * 1.1)}}, {-c, 0, s}, UV, STEEL, metal);
    }
  } else if (kind == "totem") {
    for (int k = 0; k < 4; k++) {
      const double a = (double)(k + 1) / 4, yb = y0 + ((h * k) / 4), yt = y0 + (h * (k + 1)) / 4, r = 0.62 - a * 0.25 + hash(seed, k) * 0.15;
      box(out, x + (k % 2 ? 0.1 : -0.08), (yb + yt) / 2, z, r, (yt - yb) / 2, r * 0.6, shade(hex("#a79f8d"), 0.82 + hash(seed, k + 1) * 0.25), ashlar);
    }
  } else if (kind == "ring") {
    const int n = 12;
    const double R = h * 0.45, t = h * 0.14;
    for (int i = 0; i < n; i++) {
      const double a0 = ((double)i / n) * kPi * 2, a1 = ((double)(i + 1) / n) * kPi * 2;
      strut(out, {x + jsCos(a0) * R, y0 + R + t + jsSin(a0) * R, z}, {x + jsCos(a1) * R, y0 + R + t + jsSin(a1) * R, z}, t * 1.5, t,
            (kind == "ring" && std::fmod(seed, 2.0) != 0) ? hex("#6f6a5f") : bronze, 0);
    }
  } else if (kind == "blob") {
    batch3_parks::crag(out, x, y0 + h * 0.35, z, h * 0.34, h * 0.45, h * 0.3, seed * 1.3, bronze);
    batch3_parks::crag(out, x + h * 0.12, y0 + h * 0.75, z, h * 0.18, h * 0.26, h * 0.16, seed * 2.1, shade(bronze, 1.1));
  } else if (kind == "cage") {
    // parks.ts:447 — Schöffer's spatiodynamic tower: a steel mast with square frames of polished plates turned about it
    block(out, x - 1.1, x + 1.1, z - 1.1, z + 1.1, y, y + 0.3, base);
    strut(out, {x, y, z}, {x, y + h, z}, 0.14, 0.14, STEEL, metal, false);
    for (int k = 1; k <= 6; k++) {
      const double yk = y + (h * k) / 7, s = 1.35 - k * 0.12, a = k * 0.5, c = jsCos(a) * s, d = jsSin(a) * s;
      strut(out, {x - c, yk, z - d}, {x + c, yk, z + d}, 0.06, 0.06, STEEL, metal, false);
      strut(out, {x + d, yk, z - c}, {x - d, yk, z + c}, 0.06, 0.06, STEEL, metal, false);
      const Rgb pl = hex("#a8adb0");
      out.quad({{{x - c, yk, z - d}, {x + d, yk, z - c}, {x + d, yk + 0.7, z - c}, {x - c, yk + 0.7, z - d}}}, {jsCos(a + 2.4), 0, jsSin(a + 2.4)}, UV, pl, metal);
      out.quad({{{x + c, yk, z + d}, {x - d, yk, z + c}, {x - d, yk + 0.7, z + c}, {x + c, yk + 0.7, z + d}}}, {jsCos(a - 0.7), 0, jsSin(a - 0.7)}, UV, pl, metal);
    }
  } else if (kind == "block") {
    box(out, x, y0 + h * 0.3, z, 0.8, h * 0.3, 0.55, hex("#77736a"), surfaceTag("granite"));
    box(out, x + 0.2, y0 + h * 0.8, z - 0.1, 0.5, h * 0.2, 0.45, hex("#88847a"), surfaceTag("granite"));
  } else if (kind == "figure") {
    gothic::statue(out, x, y0, z, h, bronze);
    strut(out, {x + 0.15, y0 + h * 0.7, z}, {x + 0.55, y0 + h * 0.5, z + 0.2}, 0.1, 0.1, bronze, 0);
  } else {
    for (int k = 0; k < 5; k++) {
      const double s = 0.9 - k * 0.14, yb = y0 + (h * k) / 5;
      box(out, x + (k % 2 ? 0.2 : -0.2), yb + h / 10, z + (k % 2 ? -0.15 : 0.15), s, h / 10, s * 0.7, k % 2 ? hex("#6e2a22") : hex("#b5a896"), 0);
    }
  }
}

// parks.ts:473 — tinoSculptures: the open-air museum's stand-ins, all on one entry at their middle
inline void tinoSculptures(MeshBuilder& out, const Fit& fit) {
  const auto G = groundOf(fit);
  for (size_t i = 0; i < SCULPTURES.size(); i++) {
    const SculptureRow& row = SCULPTURES[i];
    const double x = (row.lo - 2.3604) * K, z = (row.la - 48.8478) * M;
    sculpture(out, x, z, G(x, z), row.kind, row.h, (double)(i + 1));
  }
}

}  // namespace batch5_parks
}  // namespace geo
