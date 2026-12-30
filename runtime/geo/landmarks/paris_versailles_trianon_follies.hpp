// landmarks/paris/versailles/trianon-follies.ts — three follies of the Petit Trianon's Jardin anglais: Temple de l'Amour, Belvedere, Grotte.
// Complete line-by-line port; `// trianon-follies.ts:N` tags. Names live in geo::trianon_follies_ts. `out.water.push` (stream and falls) is a
// goes to MeshBuilder.water.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_batch3_parks.hpp"
#include "paris_lmt3_common.hpp"

namespace geo {
namespace trianon_follies_ts {

using lmt3::tblock;

// trianon-follies.ts:23
inline double hash(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }
inline const double STONE = surfaceTag("ashlar"), SMOOTH = surfaceTag("stucco"), ROCKTAG = surfaceTag("rock");   // :24

// trianon-follies.ts:28 A triangular pediment
inline void tri(MeshBuilder& out, const std::array<double, 2>& a, const std::array<double, 2>& b, double y0, double h, const std::array<double, 2>& n, double depth, const Rgb& c) {
  const std::array<double, 2> m{(a[0] + b[0]) / 2, (a[1] + b[1]) / 2};
  auto P = [&](const std::array<double, 2>& p, double y, double d) -> V3 { return {p[0] + n[0] * d, y, p[1] + n[1] * d}; };
  out.quad({{P(a, y0, depth), P(b, y0, depth), P(m, y0 + h, depth), P(m, y0 + h, depth)}}, {n[0], 0, n[1]}, UVQ, c, SMOOTH);
  const double tx = b[0] - a[0], tz = b[1] - a[1], L = jsOr1(jsHypot({tx, tz})), up = h / (L / 2);
  const double k = 1 / jsHypot({1, up});
  out.quad({{P(a, y0, 0), P(a, y0, depth), P(m, y0 + h, depth), P(m, y0 + h, 0)}}, {n[0] * up * k - (tx / L) * k, k * (up > 0 ? 1 : 0.8), n[1] * up * k - (tz / L) * k}, UVQ, c, SMOOTH);
  out.quad({{P(m, y0 + h, 0), P(m, y0 + h, depth), P(b, y0, depth), P(b, y0, 0)}}, {n[0] * up * k + (tx / L) * k, k * (up > 0 ? 1 : 0.8), n[1] * up * k + (tz / L) * k}, UVQ, c, SMOOTH);
}

// trianon-follies.ts:45-64 TEMPLE
struct Step { double r, h; };
struct TempleT {
  const char *marble, *domeCol, *ceiling, *coffer, *island, *bank;
  double island_r, island_top; int boulders; Step steps[3];
  int columns; double ring, colR, colH;
  double entR, entH, entCornice, entReach;
  double domeR, domeH; double cofRings[3]; int cofPer[3]; double cofSize;
  double pedR, pedH;
};
inline const TempleT TEMPLE = {"#efece4", "#d9d4c8", "#e6e0d2", "#bdb5a3", "#6e7358", "#7d7466", 7.6, 0.15, 14, {{6.0, 0.28}, {5.65, 0.28}, {5.3, 0.28}},
                               12, 4.1, 0.29, 5.3, 4.75, 0.95, 0.4, 0.35, 4.3, 2.1, {1.1, 2.1, 3.1}, {6, 12, 18}, 0.42, 0.8, 1.5};

// trianon-follies.ts:66
inline void versaillesTempleAmour(MeshBuilder& out, const Fit& fit) {
  const TempleT& T = TEMPLE;
  const double y = fit.grade.value_or(0);
  const Rgb MARBLE = hex(T.marble);
  prism(out, 0, 0, y - 0.5, y + T.island_top, T.island_r, 20, hex(T.island), ROCKTAG, T.island_r - 0.5);
  for (int i = 0; i < T.boulders; i++) {
    const double a = ((double)i / T.boulders) * M_PI * 2 + hash(i, 1) * 0.3, r = T.island_r - 0.4 + hash(i, 2) * 0.6;
    batch3_parks::crag(out, jsCos(a) * r, y - 0.5, jsSin(a) * r, 1.0 + hash(i, 3) * 0.6, 0.55 + hash(i, 4) * 0.35, 1.0 + hash(i, 5) * 0.6, i * 1.7, shade(hex(T.bank), 0.85 + hash(i, 6) * 0.3));
  }
  double top = y + T.island_top;
  for (const Step& s : T.steps) { prism(out, 0, 0, top - 0.02, top + s.h, s.r, 28, MARBLE, STONE); top += s.h; }
  const double floor = top;
  prism(out, 0, 0, floor - 0.02, floor + 0.03, T.steps[2].r - 0.05, 28, shade(MARBLE, 0.9), STONE);
  const double colTop = floor + T.colH;
  for (int i = 0; i < T.columns; i++) {
    const double a = ((double)i / T.columns) * M_PI * 2;
    ColumnOpts co; co.order = ColumnOrder::corinthian; co.tag = SMOOTH;
    column(out, jsCos(a) * T.ring, jsSin(a) * T.ring, floor, colTop, T.colR, MARBLE, co);
  }
  prism(out, 0, 0, colTop - 0.05, colTop + T.entH, T.entR, 24, MARBLE, SMOOTH);
  prism(out, 0, 0, colTop + T.entH - 0.05, colTop + T.entH + T.entCornice, T.entR + T.entReach, 24, shade(MARBLE, 1.02), SMOOTH, T.entR + T.entReach * 0.6);
  const double cy = colTop - 0.02;
  prism(out, 0, 0, cy - 0.12, cy, T.entR - 0.15, 24, hex(T.ceiling), SMOOTH);
  for (int k = 0; k < 3; k++) {
    const double r = T.cofRings[k];
    for (int i = 0; i < T.cofPer[k]; i++) {
      const double a = ((i + (k % 2) * 0.5) / T.cofPer[k]) * M_PI * 2;
      boxAlong(out, jsCos(a) * r, cy - 0.14, jsSin(a) * r, T.cofSize / 2, 0.02, T.cofSize / 2, -a, hex(T.coffer));
    }
  }
  prism(out, 0, 0, cy - 0.2, cy - 0.1, 0.35, 10, shade(MARBLE, 0.95), SMOOTH);
  dome(out, 0, 0, colTop + T.entH + T.entCornice - 0.05, T.domeR, T.domeH, hex(T.domeCol), 24);
  prism(out, 0, 0, colTop + T.entH + T.entCornice + T.domeH - 0.1, colTop + T.entH + T.entCornice + T.domeH + 0.45, 0.35, 8, MARBLE, SMOOTH, 0.2);
  prism(out, 0, 0, floor - 0.02, floor + 0.2, T.pedR + 0.25, 12, MARBLE, STONE);
  prism(out, 0, 0, floor + 0.15, floor + T.pedH, T.pedR, 12, MARBLE, STONE, T.pedR - 0.1);
  prism(out, 0, 0, floor + T.pedH - 0.05, floor + T.pedH + 0.12, T.pedR + 0.15, 12, MARBLE, STONE);
}

// trianon-follies.ts:110-125 BELVEDERE
struct BelvedereT {
  const char *stone, *plinth, *doorCol, *glass, *lead, *trim;
  double flats; Step steps[2]; double body, ent, balustrade;
  double doorW, doorH, winW, winH, winSill;
  double pediment, overdoor, domeShare, domeH;
  double sphinxR, sphinxSize[3]; int balN; double balW;
};
inline const BelvedereT BELVEDERE = {"#e6dfcd", "#d8d0bb", "#4a3d2e", "#2d3338", "#6a7074", "#f0ead8", 8.0, {{6.2, 0.32}, {5.45, 0.32}}, 5.0, 0.65, 0.95,
                                     1.5, 3.1, 1.1, 2.3, 1.15, 0.75, 0.7, 0.78, 1.5, 5.35, {1.5, 0.7, 0.85}, 5, 0.1};

// trianon-follies.ts:127
inline void versaillesBelvedere(MeshBuilder& out, const Fit& fit) {
  const BelvedereT& B = BELVEDERE;
  const double y = fit.grade.value_or(0);
  const Rgb STON = hex(B.stone), TRIM = hex(B.trim);
  const double R = B.flats / 2 / jsCos(M_PI / 8), PH = M_PI / 8;
  double top = y;
  prism(out, 0, 0, y - 0.5, y, B.steps[0].r, 8, hex(B.plinth), STONE, B.steps[0].r, false, PH);
  for (const Step& s : B.steps) { prism(out, 0, 0, top - 0.02, top + s.h, s.r, 8, hex(B.plinth), STONE, s.r, true, PH); top += s.h; }
  const double floor = top, wallTop = floor + B.body;
  prism(out, 0, 0, floor - 0.02, wallTop, R, 8, STON, STONE, R, true, PH);
  for (int k = 0; k < 8; k++) {
    const double a = ((double)k / 8) * M_PI * 2, nx = jsSin(a), nz = jsCos(a), tx = nz, tz = -nx;
    const double ap = B.flats / 2, cx = nx * ap, cz = nz * ap, hd = jsAtan2(-tz, tx);
    const bool door = k % 2 == 0;
    const double ow = door ? B.doorW : B.winW, oh = door ? B.doorH : B.winH;
    const double base = door ? floor : floor + B.winSill;
    boxAlong(out, cx + nx * 0.03, base + oh / 2, cz + nz * 0.03, ow / 2 + 0.17, oh / 2 + 0.12, 0.04, hd, TRIM, SMOOTH);
    boxAlong(out, cx + nx * 0.09, base + oh / 2, cz + nz * 0.09, ow / 2, oh / 2, 0.03, hd, hex(door ? B.doorCol : B.glass));
    if (door) {
      boxAlong(out, cx + nx * 0.35, floor + 0.08, cz + nz * 0.35, ow / 2 + 0.5, 0.08, 0.35, hd, hex(B.plinth), STONE);
      boxAlong(out, cx + nx * 0.12, base + oh + 0.2, cz + nz * 0.12, ow / 2 + 0.45, 0.1, 0.12, hd, TRIM, SMOOTH);
      const double w = ow / 2 + 0.45;
      tri(out, {cx - tx * w, cz - tz * w}, {cx + tx * w, cz + tz * w}, base + oh + 0.3, B.pediment, {nx, nz}, 0.22, TRIM);
      boxAlong(out, cx + nx * 0.28, base + oh + 0.55, cz + nz * 0.28, 0.2, 0.15, 0.04, hd, shade(TRIM, 0.9), SMOOTH);
    } else {
      boxAlong(out, cx + nx * 0.12, base - 0.06, cz + nz * 0.12, ow / 2 + 0.25, 0.06, 0.12, hd, TRIM, SMOOTH);
      boxAlong(out, cx + nx * 0.1, base + oh + 0.12, cz + nz * 0.1, ow / 2 + 0.3, 0.1, 0.1, hd, TRIM, SMOOTH);
      boxAlong(out, cx + nx * 0.07, base + oh + 0.2 + B.overdoor / 2, cz + nz * 0.07, ow / 2 + 0.05, B.overdoor / 2, 0.04, hd, shade(TRIM, 0.96), SMOOTH);
      boxAlong(out, cx + nx * 0.12, base + oh + 0.2 + B.overdoor / 2, cz + nz * 0.12, ow * 0.28, B.overdoor * 0.28, 0.03, hd, shade(TRIM, 0.82), SMOOTH);
    }
  }
  prism(out, 0, 0, wallTop - 0.04, wallTop + B.ent, R + 0.1, 8, TRIM, SMOOTH, R + 0.1, true, PH);
  prism(out, 0, 0, wallTop + B.ent - 0.05, wallTop + B.ent + 0.14, R + 0.45, 8, TRIM, SMOOTH, R + 0.3, true, PH);
  const double pTop = wallTop + B.ent + 0.14;
  const double pr = R + 0.15;
  for (int k = 0; k < 8; k++) {
    const double a0 = ((k - 0.5) / 8) * M_PI * 2, a1 = ((k + 0.5) / 8) * M_PI * 2;
    const double p0x = jsSin(a0) * pr, p0z = jsCos(a0) * pr, p1x = jsSin(a1) * pr, p1z = jsCos(a1) * pr;
    const double L = jsHypot({p1x - p0x, p1z - p0z}), hd = jsAtan2(-(p1z - p0z), p1x - p0x);
    const double mx = (p0x + p1x) / 2, mz = (p0z + p1z) / 2;
    boxAlong(out, mx, pTop + 0.07, mz, L / 2, 0.07, 0.15, hd, TRIM, SMOOTH);
    boxAlong(out, mx, pTop + B.balustrade - 0.05, mz, L / 2, 0.06, 0.14, hd, TRIM, SMOOTH);
    for (int i = 1; i <= B.balN; i++) {
      const double t = (double)i / (B.balN + 1);
      boxAlong(out, p0x + (p1x - p0x) * t, pTop + B.balustrade / 2, p0z + (p1z - p0z) * t, B.balW / 2, B.balustrade / 2 - 0.1, B.balW / 2, hd, TRIM, SMOOTH);
    }
    boxAlong(out, p0x, pTop + B.balustrade / 2, p0z, 0.17, B.balustrade / 2, 0.17, hd, TRIM, SMOOTH);
  }
  dome(out, 0, 0, pTop + 0.1, R * B.domeShare, B.domeH, hex(B.lead), 16);
  prism(out, 0, 0, pTop + B.domeH, pTop + B.domeH + 0.5, 0.22, 8, TRIM, SMOOTH, 0.08);
  for (int k = 1; k < 8; k += 2) {
    const double a = ((double)k / 8) * M_PI * 2, nx = jsSin(a), nz = jsCos(a);
    boxAlong(out, nx * B.sphinxR, floor - B.steps[1].h + B.sphinxSize[2] / 2 + 0.02, nz * B.sphinxR, B.sphinxSize[0] / 2, B.sphinxSize[2] / 2, B.sphinxSize[1] / 2, jsAtan2(nx, nz) + M_PI / 2, hex(B.plinth), STONE);
  }
}

// trianon-follies.ts:200-212 ROCHER
struct RocherT {
  double half, front, back, peak, wing, course, step, lean; double crag[3]; double vary;
  const char *rock, *moss, *dark;
  double mouthZ, mouthW, mouthH, mouthDepth, recess;
};
inline const RocherT ROCHER = {9.8, 3.6, -6.5, 7.5, 2.4, 1.6, 2.2, 2.4, {1.7, 1.5, 1.5}, 0.8, "#7d7466", "#68704f", "#17140f", 0, 3.4, 2.9, 3.8, 1.2};

// trianon-follies.ts:214
inline void versaillesGrotteTrianon(MeshBuilder& out, const Fit& fit) {
  const RocherT& G = ROCHER;
  const double y = fit.grade.value_or(0);
  const Rgb ROCK = hex(G.rock), MOSS = hex(G.moss), DARK = hex(G.dark);
  auto H = [&](double z) -> double { return G.wing + (G.peak - G.wing) * jsMax(0, 1 - std::pow(std::fabs(z) / G.half, 1.5)); };
  const double Mz = G.mouthZ, Mw = G.mouthW, Mh = G.mouthH, Md = G.mouthDepth;
  auto inMouth = [&](double z) -> bool { return std::fabs(z - Mz) < Mw / 2; };
  auto faceX = [&](double yy) -> double { return G.front - G.recess * 0.4 - (yy / G.peak) * G.lean; };
  const int n = (int)jsRound((2 * G.half) / G.step);
  for (int i = 0; i < n; i++) {
    const double z0 = -G.half + i * G.step, z1 = z0 + G.step, zm = (z0 + z1) / 2, top = H(zm) - 0.5;
    const bool hole = inMouth(zm);
    const double from = hole ? Mh : -0.5;
    if (top > from) tblock(out, faceX(from) - 0.6 - 0, G.back, z0, z1, y + from, y + top, shade(ROCK, 0.62), ROCKTAG);
    if (hole) {
      tblock(out, G.front - G.recess - Md, G.back, z0, z1, y - 0.5, y + Mh, shade(ROCK, 0.5), ROCKTAG);
      tblock(out, G.front - G.recess - Md, G.front - G.recess, z0, z1, y - 0.2, y + 0.45, shade(ROCK, 1.05), ROCKTAG);
    }
  }
  tblock(out, G.front - G.recess - Md - 0.3, G.front - G.recess - Md, Mz - Mw / 2, Mz + Mw / 2, y, y + Mh, DARK);
  for (const double s : {-1.0, 1.0}) tblock(out, G.front - G.recess - Md, G.front - G.recess + 0.4, Mz + s * Mw / 2 - 0.3, Mz + s * Mw / 2 + 0.3, y, y + Mh, shade(DARK, 1.7), ROCKTAG);
  tblock(out, G.front - G.recess - Md, G.front - G.recess + 0.4, Mz - Mw / 2, Mz + Mw / 2, y + Mh - 0.4, y + Mh, shade(DARK, 1.3));
  int seed = 0;
  for (int c = 0; c * G.course <= G.peak; c++) {
    const double yy = c * G.course;
    for (double z = -G.half - 0.5; z <= G.half + 0.5; z += G.step * 0.8) {
      const double zz = z + (c % 2) * G.step * 0.4 + (hash(c, z) - 0.5) * 0.7;
      if (yy > H(zz) + 0.4) continue;
      if (inMouth(zz) && yy < Mh - 0.8 && std::fabs(zz - Mz) < Mw / 2 - 0.5) continue;
      const Rgb col = yy / G.peak > 0.45 && hash(c + 3, z) > 0.45 ? MOSS : ROCK;
      const double ry = G.crag[1] + hash(c, zz) * G.vary * 0.7;
      const double cx = faceX(yy) - 0.2 + hash(z, c) * 0.5, cy = y + (c == 0 ? -0.3 : yy - ry * 0.45);
      const double rx = G.crag[0] + hash(zz, c) * G.vary, rz = G.crag[2] + hash(zz + 1, c) * G.vary * 0.6;
      const double sd = seed++ * 1.37;
      batch3_parks::crag(out, cx, cy, zz, rx, ry, rz, sd, shade(col, 0.86 + hash(seed, 2) * 0.26));
    }
  }
  for (int i = 0; i < 7; i++) {
    const double zz = (hash(i, 5) - 0.5) * G.half * 1.2, d = G.back + 2 + hash(i, 6) * 4;
    const double cy = y + H(zz) * 0.55, rx = 2.6 + hash(i, 7) * 1.4, ry = 2.4 + hash(i, 8), rz = 2.6 + hash(i, 9) * 1.2;
    const double sd = seed++ * 1.37;
    batch3_parks::crag(out, d, cy, zz, rx, ry, rz, sd, shade(hash(i, 3) > 0.6 ? MOSS : ROCK, 0.9 + hash(i, 4) * 0.2));
  }
  for (int i = 0; i < 8; i++) {
    const double z = -G.half + 1 + (i / 7.0) * (2 * G.half - 2) + (hash(i, 9) - 0.5) * 1.5;
    if (inMouth(z) || std::fabs(z) < Mw / 2 + 1.4) continue;
    const double sd = seed++ * 1.37;
    batch3_parks::crag(out, G.front + (hash(9, i) - 0.3) * 1.2, y - 0.45, z, 1.1 + hash(i, 3), 0.9, 1.1, sd, shade(ROCK, 0.85));
  }
  // the stream: block under each step; out.water.push sheets and splashes are a water side channel, a documented no-op
  const double lipX = G.front - G.recess + 0.4;
  const double stepsDx[2] = {0.2, 1.9}, stepsY[2] = {0.85, 0.3}, stepsW[2] = {1.2, 1.6};
  for (int i = 0; i < 2; i++) {
    const double x = lipX + stepsDx[i];
    tblock(out, x - 0.5, x + 0.1, Mz - stepsW[i] / 2 - 0.3, Mz + stepsW[i] / 2 + 0.3, y - 0.3, y + stepsY[i] - 0.05, shade(ROCK, 0.9), ROCKTAG);
    out.water.push_back(water::sheetF({x + 0.12, y + stepsY[i], Mz - stepsW[i] / 2}, {x + 0.12, y + stepsY[i], Mz + stepsW[i] / 2}, 0.3, stepsY[i] + 0.1));  // :248
    out.water.push_back(water::splashF({x + 0.5, y, Mz}, 0.4 + stepsW[i] * 0.3));
  }
  const double trickle[2][3] = {{4.8, 4.4, 0.5}, {-4.4, 3.6, 0.4}};  // :192 z, y, w: a trickle or two down the face
  for (const auto& f : trickle) {  // :251
    out.water.push_back(water::sheetF({faceX(f[1]) + 0.4, y + f[1], f[0] - f[2] / 2}, {faceX(f[1]) + 0.4, y + f[1], f[0] + f[2] / 2}, 0.25, f[1] - 0.1));
    out.water.push_back(water::splashF({faceX(0) + 0.6, y - 0.1, f[0]}, 0.4));
  }
}

}  // namespace trianon_follies_ts

inline void versaillesTempleAmour(MeshBuilder& out, const Fit& fit) { trianon_follies_ts::versaillesTempleAmour(out, fit); }
inline void versaillesBelvedere(MeshBuilder& out, const Fit& fit) { trianon_follies_ts::versaillesBelvedere(out, fit); }
inline void versaillesGrotteTrianon(MeshBuilder& out, const Fit& fit) { trianon_follies_ts::versaillesGrotteTrianon(out, fit); }

}  // namespace geo
