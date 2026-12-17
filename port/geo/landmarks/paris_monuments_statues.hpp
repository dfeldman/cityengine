// landmarks/paris/monuments/statues.ts — triompheRepublique, troneColumnSaintLouis, troneColumnPhilippeAuguste, lionDeBelfort. `// statues.ts:N`.
// File-local helpers live in geo::mstatues_ts. signText is a documented no-op (signs side channel).
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace mstatues_ts {
constexpr double PI = 3.141592653589793;
inline const Rgb BRONZE = {0.28, 0.34, 0.29};   // statues.ts:14
struct StandIn { bool chariot, globe, marianne, lions, figures; };
constexpr StandIn REPUBLIQUE_STANDIN = {true, false, false, false, false};   // statues.ts:22
constexpr double REPUBLIQUE_ROCK_Y = 1.6;   // statues.ts:29
struct Basin { double r, kerbTop, kerbW, water, stepR, stepTop, plinthR; };
constexpr Basin REPUBLIQUE_BASIN = {7.5, 1.0, 0.5, 0.75, 4.8, 0.95, 4.3};   // statues.ts:31
struct Rock { double x, z0, z1, h; };
constexpr Rock REPUBLIQUE_ROCK = {2.8, -3.35, 3.1, 0.8};   // statues.ts:33
struct Chariot { double x, z0, z1, h, wheelZ, wheelR; };
constexpr Chariot REPUBLIQUE_CHARIOT = {1.0, -0.25, 2.2, 2.3, 1.0, 0.8};   // statues.ts:38
struct Globe { double z, r, h; };
constexpr Globe REPUBLIQUE_GLOBE = {1.0, 0.75, 1.3};   // statues.ts:40
inline const Rgb REPUBLIQUE_BRONZE = {0.24, 0.19, 0.14};   // statues.ts:42

// statues.ts:134 rotate a sub-builder about y into `out`
inline void rotate(MeshBuilder& out, const MeshBuilder& part, double angle) {
  const double c = jsCos(angle), s = jsSin(angle);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < part.positions.size(); i += 3) {
    const double px = part.positions[i], pz = part.positions[i + 2];
    out.positions.push_back(px * c + pz * s); out.positions.push_back(part.positions[i + 1]); out.positions.push_back(-px * s + pz * c);
    const double nx = part.normals[i], nz = part.normals[i + 2];
    out.normals.push_back(nx * c + nz * s); out.normals.push_back(part.normals[i + 1]); out.normals.push_back(-nx * s + nz * c);
  }
  for (double u : part.uvs) out.uvs.push_back(u);
  for (double col : part.colors) out.colors.push_back(col);
  for (uint32_t i : part.indices) out.indices.push_back(base + i);
}

// statues.ts:154 a reclining LION at (x, y, z), its head toward `heading`, `s` its scale
inline void lion(MeshBuilder& out, double x, double y, double z, double heading, double s, const Rgb& c) {
  MeshBuilder q;
  auto L = [&](const V3& a, const V3& b, double r) { beam(q, a, b, r, c); };   // statues.ts:156
  L({0, 2.2, -4.5}, {0, 2.9, 2.0}, 2.0);   // statues.ts:157
  L({0, 3.6, 1.6}, {0, 5.6, 3.6}, 2.0);   // statues.ts:158
  prism(q, 0, 4.2, 5.0, 8.4, 2.5, 10, c, FIXED, 1.6);   // statues.ts:159
  L({0, 7.0, 4.6}, {0, 6.6, 6.6}, 1.25);   // statues.ts:160
  for (const double sx : {-1.2, 1.2}) {   // statues.ts:161
    L({sx, 1.0, 3.6}, {sx, 0.7, 7.6}, 0.7);   // statues.ts:162
    L({sx * 1.1, 1.3, -3.6}, {sx * 1.3, 0.7, -0.6}, 1.0);   // statues.ts:163
  }
  L({1.7, 0.8, -5.6}, {2.2, 0.6, -1.0}, 0.35);   // statues.ts:165
  const double co = jsCos(heading), si = jsSin(heading);   // statues.ts:166
  const uint32_t base = (uint32_t)(out.positions.size() / 3);   // statues.ts:168
  for (size_t i = 0; i < q.positions.size(); i += 3) {   // statues.ts:169
    const double px = q.positions[i] * s, pz = q.positions[i + 2] * s;
    out.positions.push_back(x + px * co + pz * si); out.positions.push_back(y + q.positions[i + 1] * s); out.positions.push_back(z - px * si + pz * co);
    const double nx = q.normals[i], nz = q.normals[i + 2];
    out.normals.push_back(nx * co + nz * si); out.normals.push_back(q.normals[i + 1]); out.normals.push_back(-nx * si + nz * co);
  }
  for (double u : q.uvs) out.uvs.push_back(u);
  for (double col : q.colors) out.colors.push_back(col);
  for (uint32_t i : q.indices) out.indices.push_back(base + i);
}

// statues.ts:58
inline void republique(MeshBuilder& out) {
  const Rgb stone = hex("#d6cdbb");   // statues.ts:59
  const Rgb water = {0.3, 0.42, 0.46};   // statues.ts:60
  const Basin& B = REPUBLIQUE_BASIN;   // statues.ts:62
  const int n = 40;   // statues.ts:63
  column_ts::lathe(out, 0, 0, {{B.r, B.water - 0.1}, {B.r, B.kerbTop}, {B.r + B.kerbW, B.kerbTop}, {B.r + B.kerbW, 0}}, n, stone);   // statues.ts:64
  prism(out, 0, 0, 0.0, B.water, B.r, n, water, FIXED);   // statues.ts:65
  prism(out, 0, 0, 0, B.stepTop, B.stepR, n, shade(stone, 0.95), FIXED);   // statues.ts:66
  prism(out, 0, 0, B.stepTop, REPUBLIQUE_ROCK_Y, B.plinthR, n, stone, FIXED);   // statues.ts:67
  // the bronze mascarons spouting into the basin, one on each quarter of the plinth   // statues.ts:68
  for (const std::array<double, 2>& xz : {std::array<double, 2>{0, -1}, std::array<double, 2>{0, 1}, std::array<double, 2>{-1, 0}, std::array<double, 2>{1, 0}}) box(out, xz[0] * B.stepR, B.water + 0.25, xz[1] * B.stepR, 0.35, 0.3, 0.35, BRONZE, FIXED);   // statues.ts:69
  const double y = REPUBLIQUE_ROCK_Y;   // statues.ts:71
  const Rock& R = REPUBLIQUE_ROCK;   // statues.ts:72
  const Chariot& C0 = REPUBLIQUE_CHARIOT;   // statues.ts:73
  block(out, -R.x, R.x, R.z0, R.z1, y, y + R.h, REPUBLIQUE_BRONZE);   // statues.ts:74
  if (REPUBLIQUE_STANDIN.chariot) {   // statues.ts:75
    const Chariot& C = C0;   // statues.ts:76
    block(out, -C.x, C.x, C.z0, C.z1, y + R.h, y + R.h + C.h, REPUBLIQUE_BRONZE);   // statues.ts:77
    for (const double s : {-1.0, 1.0}) beam(out, {s * C.x, y + R.h + C.wheelR, C.wheelZ}, {s * (C.x + 0.25), y + R.h + C.wheelR, C.wheelZ}, C.wheelR, REPUBLIQUE_BRONZE);   // statues.ts:78
  }
  const Globe& G = REPUBLIQUE_GLOBE;   // statues.ts:81
  if (REPUBLIQUE_STANDIN.globe) column_ts::lathe(out, 0, G.z, {{0.05, y + R.h + C0.h}, {G.r * 0.8, y + R.h + C0.h + 0.18 * G.h}, {G.r, y + R.h + C0.h + 0.5 * G.h}, {G.r * 0.8, y + R.h + C0.h + 0.82 * G.h}, {0.05, y + R.h + C0.h + G.h}}, 12, REPUBLIQUE_BRONZE);   // statues.ts:82
  if (REPUBLIQUE_STANDIN.marianne) {   // statues.ts:83
    monuments::figure(out, 0, y + 4.3, 0.2, 4.2, REPUBLIQUE_BRONZE);   // statues.ts:84
    beam(out, {0.3, y + 7.4, 0.2}, {0.7, y + 8.2, -0.2}, 0.09, REPUBLIQUE_BRONZE);   // statues.ts:85
  }
  if (REPUBLIQUE_STANDIN.lions) for (const double s : {-1.0, 1.0}) lion(out, s * 0.85, y + 0.8, -2.0, PI, 0.2, REPUBLIQUE_BRONZE);   // statues.ts:88
  if (REPUBLIQUE_STANDIN.figures) {   // statues.ts:89
    monuments::figure(out, 0, y + 0.8, -3.2, 2.6, REPUBLIQUE_BRONZE);   // statues.ts:90
    beam(out, {0.2, y + 2.9, -3.2}, {0.3, y + 3.9, -3.5}, 0.07, REPUBLIQUE_BRONZE);   // statues.ts:91
    for (const double s : {-1.0, 1.0}) monuments::figure(out, s * 2.3, y + 0.8, 0.5, 2.5, REPUBLIQUE_BRONZE);   // statues.ts:93
    monuments::figure(out, 0, y + 0.8, 2.4, 2.4, REPUBLIQUE_BRONZE);   // statues.ts:94
  }
}

// statues.ts:116
inline void troneColumn(MeshBuilder& out) {
  const Rgb stone = hex("#ddd3bf");   // statues.ts:117
  const Rgb trim = shade(stone, 1.05);   // statues.ts:118
  const Rgb deep = shade(stone, 0.82);   // statues.ts:119
  // the cross-shaped base: the square core, a porch on each side with its little pediment   // statues.ts:120
  block(out, -2.6, 2.6, -2.6, 2.6, 0, 4.5, stone);   // statues.ts:121
  for (int k = 0; k < 4; k++) {   // statues.ts:122
    MeshBuilder q;   // statues.ts:123
    block(q, -1.9, 1.9, -5.3, -2.6, 0, 3.0, stone);   // statues.ts:124
    q.quad({{{-2.1, 3.0, -5.35}, {2.1, 3.0, -5.35}, {0, 4.0, -5.35}, {0, 4.0, -5.35}}}, {0, 0, -1}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, trim, FIXED);   // statues.ts:125
    for (const double s : {-1.0, 1.0}) q.quad({{{s * 2.1, 3.0, -5.35}, {s * 2.1, 3.0, -2.6}, {0, 4.0, -2.6}, {0, 4.0, -5.35}}}, {s * 0.6, 0.8, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, deep, FIXED);   // statues.ts:126
    block(q, -0.7, 0.7, -5.36, -5.3, 0, 2.2, {0.2, 0.2, 0.2});   // statues.ts:127
    rotate(out, q, (k * PI) / 2);   // statues.ts:128
  }
  block(out, -2.9, 2.9, -2.9, 2.9, 4.5, 5.0, trim);   // statues.ts:130
  // the die and the shaft, banded: Ledoux's square drums ringing the round column   // statues.ts:131
  block(out, -2.2, 2.2, -2.2, 2.2, 5.0, 8.0, stone);   // statues.ts:132
  block(out, -2.4, 2.4, -2.4, 2.4, 7.8, 8.3, trim);   // statues.ts:133
  classicalColumn(out, 0, 0, 8.3, 24.6, 1.55, stone, monuments::colOpts(ColumnOrder::doric, ColumnTier::mid));   // statues.ts:134
  for (double y = 9.6; y < 23; y += 2.4) block(out, -1.75, 1.75, -1.75, 1.75, y, y + 0.9, trim);   // statues.ts:135
  prism(out, 0, 0, 24.6, 26.2, 1.4, 16, stone, FIXED);   // statues.ts:138
  prism(out, 0, 0, 26.2, 26.6, 1.6, 16, trim, FIXED);   // statues.ts:139
}

// statues.ts:187
inline void belfort(MeshBuilder& out) {
  const Rgb stone = hex("#cfc6b3");   // statues.ts:188
  const Rgb copper = {0.3, 0.33, 0.28};   // statues.ts:189
  block(out, -5.6, 5.6, -3.2, 3.2, 0, 0.6, shade(stone, 0.95));   // statues.ts:190
  block(out, -5.2, 5.2, -2.8, 2.8, 0.6, 3.4, stone);   // statues.ts:191
  block(out, -5.5, 5.5, -3.1, 3.1, 3.2, 3.8, shade(stone, 1.05));   // statues.ts:192
  lion(out, -0.4, 3.8, 0, PI / 2, 0.52, copper);   // statues.ts:194
  beam(out, {2.0, 4.0, 0.9}, {4.6, 4.0, -0.4}, 0.06, copper);   // statues.ts:196
}
}  // namespace mstatues_ts

// statues.ts:52
inline void triompheRepublique(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 10, 10, [](MeshBuilder& q) { mstatues_ts::republique(q); }); }
// statues.ts:104
inline void troneColumnSaintLouis(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 5.35, 5.35, [](MeshBuilder& q) { mstatues_ts::troneColumn(q); }); }
// statues.ts:107
inline void troneColumnPhilippeAuguste(MeshBuilder& out, const Fit& fit) { palaces::fitted(out, fit, 5.8, 5.8, [](MeshBuilder& q) { mstatues_ts::troneColumn(q); }); }
// statues.ts:194
inline void lionDeBelfort(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, 5.6, 3.2, [](MeshBuilder& q) { mstatues_ts::belfort(q); });   // statues.ts:195
  const double sz = fit.hz > 0 ? fit.hz / 3.2 : 1;   // statues.ts:196
  for (const double f : {-1.0, 1.0}) signText(out, "\xC3\x80 LA D\xC3\x89" "FENSE NATIONALE 1870-1871", 0, 2.3, f * (2.8 + 0.04) * sz, 0.32, {0.25, 0.24, 0.22}, f < 0 ? mstatues_ts::PI : 0);   // statues.ts:197
}

}  // namespace geo
