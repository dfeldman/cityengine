// landmarks/paris/bois-gates/{common,auteuil,bagatelle,pavillon,edicule,grille-coq}.ts — grilleAuteuil, grilleBagatelle, pavillonBagatelle, ediculeDauphine, grilleCoq.
// `// common.ts:N` etc. File-local names in geo::bois_gates_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "../models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace bois_gates_ts {
inline const double ASHLAR = surfaceTag("ashlar");   // common.ts:9
inline const double GLASS_TAG = surfaceTag("glass");
inline const Rgb IRON_C = {0.11, 0.17, 0.14};   // :11
inline const Rgb VERDIGRIS = {0.17, 0.39, 0.37};
inline const Rgb GILT = {0.83, 0.66, 0.26};
inline const Rgb STONE_C = {0.85, 0.81, 0.72};

// common.ts:19 a flat four-cornered sheet, drawn on both faces
inline void sheet(MeshBuilder& out, const std::vector<V3>& p, const Rgb& colour, double tag = FIXED) {
  const V3 u = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]};
  const V3 v = {p[3][0] - p[0][0], p[3][1] - p[0][1], p[3][2] - p[0][2]};
  const V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  const V3 N = {n[0] / l, n[1] / l, n[2] / l};
  const std::array<V2, 4> uv = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  out.quad({p[0], p[1], p[2], p[3]}, N, uv, colour, tag);
  out.quad({p[3], p[2], p[1], p[0]}, V3{-N[0], -N[1], -N[2]}, uv, colour, tag);
}
// common.ts:37 a railing from a to b at ground y0
inline void railing(MeshBuilder& out, const std::array<double, 2>& a, const std::array<double, 2>& b, double y0, double y1, double gap, bool gilt = false, const Rgb& IRON = IRON_C) {
  auto P = [&](double t, double y) -> V3 { return V3{a[0] + (b[0] - a[0]) * t, y, a[1] + (b[1] - a[1]) * t}; };
  const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
  strut(out, P(0, y0 + 0.12), P(1, y0 + 0.12), 0.05, 0.05, IRON);
  strut(out, P(0, y1 - 0.25), P(1, y1 - 0.25), 0.045, 0.045, IRON);
  strut(out, P(0, y1 - 0.45), P(1, y1 - 0.45), 0.035, 0.035, IRON);
  const double n = std::max(1.0, jsRound(L / gap));
  for (int i = 0; i <= n; i++) {
    const V3 q = P(i / n, 0); const double x = q[0], z = q[2];
    geo::prism(out, x, z, y0, y1, 0.018, 4, IRON, FIXED);
    geo::prism(out, x, z, y1, y1 + 0.13, 0.04, 4, gilt ? GILT : IRON, FIXED, 0.002);
  }
}
// common.ts:55 a square pier of dressed stone
inline void pier(MeshBuilder& out, double x, double z, double h, double top, const Rgb& colour = STONE_C) {
  box(out, x, 0.2, z, h + 0.08, 0.5, h + 0.08, colour, ASHLAR);
  box(out, x, (0.7 + top - 0.35) / 2, z, h, (top - 0.35 - 0.7) / 2, h, colour, ASHLAR);
  box(out, x, top - 0.28, z, h + 0.1, 0.07, h + 0.1, colour, ASHLAR);
  box(out, x, top - 0.1, z, h + 0.05, 0.11, h + 0.05, colour, ASHLAR);
}
// common.ts:63 a vase
inline void urn(MeshBuilder& out, double x, double y, double z, double h, const Rgb& colour = STONE_C) {
  lathe(out, x, z, {{0, y}, {0.16 * h, y}, {0.1 * h, y + 0.15 * h}, {0.28 * h, y + 0.45 * h}, {0.32 * h, y + 0.7 * h}, {0.22 * h, y + 0.82 * h}, {0.08 * h, y + 0.9 * h}, {0.06 * h, y + h}, {0, y + h}}, 12, colour, FIXED);
}
// common.ts:73 a standing draped figure
inline void figure(MeshBuilder& out, double x, double y, double z, double h, double turn = 0, const Rgb& colour = STONE_C) {
  const double s = h / 2.2;
  lathe(out, x, z, {{0, y}, {0.36 * s, y}, {0.34 * s, y + 0.15 * s}, {0.26 * s, y + 0.7 * s}, {0.2 * s, y + 1.05 * s}, {0.21 * s, y + 1.3 * s}, {0.25 * s, y + 1.55 * s}, {0.2 * s, y + 1.68 * s}, {0.08 * s, y + 1.74 * s}, {0, y + 1.74 * s}}, 10, colour, FIXED);
  lathe(out, x, z, {{0, y + 1.74 * s}, {0.07 * s, y + 1.76 * s}, {0.12 * s, y + 1.86 * s}, {0.12 * s, y + 1.98 * s}, {0.08 * s, y + 2.08 * s}, {0, y + 2.1 * s}}, 8, colour, FIXED);
  const double c = jsCos(turn), sn = jsSin(turn);
  auto R = [&](double dx, double dy, double dz) -> V3 { return V3{x + dx * c + dz * sn, y + dy * s, z - dx * sn + dz * c}; };
  strut(out, R(0.22 * s, 1.62, 0), R(0.3 * s, 1.95, -0.1 * s), 0.07 * s, 0.07 * s, colour);
  strut(out, R(0.3 * s, 1.95, -0.1 * s), R(0.32 * s, 2.25, -0.12 * s), 0.06 * s, 0.06 * s, colour);
  const int n = 8;
  for (int i = 0; i < n; i++) {
    const double a0 = (double(i) / n) * M_PI * 2, a1 = (double(i + 1) / n) * M_PI * 2;
    strut(out, R(0.32 * s + jsCos(a0) * 0.13 * s, 2.36 + jsSin(a0) * 0.13, -0.12 * s), R(0.32 * s + jsCos(a1) * 0.13 * s, 2.36 + jsSin(a1) * 0.13, -0.12 * s), 0.04 * s, 0.04 * s, colour);
  }
  strut(out, R(-0.22 * s, 1.62, 0), R(-0.27 * s, 1.05, -0.05 * s), 0.07 * s, 0.07 * s, colour);
}
// common.ts:96 a gate leaf hinged at (hx, hz)
inline void leaf(MeshBuilder& out, double hx, double hz, double w, double y0, double y1, double arch, double swing, int dir, const Rgb& IRON = IRON_C) {
  const double ax = jsCos(swing) * dir, az = jsSin(swing);
  auto P = [&](double t, double y) -> V3 { return V3{hx + ax * w * t, y, hz + az * w * t}; };
  auto topAt = [&](double t) { return y1 + arch * jsSin(((dir > 0 ? t : 1 - t) * M_PI) / 2); };
  geo::prism(out, hx, hz, y0, topAt(0) + 0.1, 0.05, 4, IRON, FIXED);
  { const V3 e = P(1, 0); geo::prism(out, e[0], e[2], y0, topAt(1) + 0.1, 0.04, 4, IRON, FIXED); }
  for (const double y : {y0 + 0.15, y0 + 0.9, y1 - 0.35}) strut(out, P(0, y), P(1, y), 0.05, 0.05, IRON);
  const int nTop = 6;
  for (int i = 0; i < nTop; i++) strut(out, P(double(i) / nTop, topAt(double(i) / nTop)), P(double(i + 1) / nTop, topAt(double(i + 1) / nTop)), 0.05, 0.05, IRON);
  const double n = std::max(3.0, jsRound(w / 0.13));
  for (int i = 1; i < n; i++) {
    const double t = i / n; const V3 q = P(t, 0);
    geo::prism(out, q[0], q[2], y0, topAt(t), 0.016, 4, IRON, FIXED);
    geo::prism(out, q[0], q[2], topAt(t), topAt(t) + 0.14, 0.035, 4, GILT, FIXED, 0.002);
  }
  for (const double t0 : {0.25, 0.75}) {
    const int m = 8;
    for (int i = 0; i < m; i++) {
      const double a0 = (double(i) / m) * M_PI * 2, a1 = (double(i + 1) / m) * M_PI * 2;
      const double r = std::min(0.3, w * 0.2);
      strut(out, P(t0 + (jsCos(a0) * r) / w, y0 + 0.52 + jsSin(a0) * 0.3), P(t0 + (jsCos(a1) * r) / w, y0 + 0.52 + jsSin(a1) * 0.3), 0.03, 0.03, IRON);
    }
  }
}
}  // namespace bois_gates_ts

// auteuil.ts:24
inline void grilleAuteuil(MeshBuilder& out, const Fit&) {
  using namespace bois_gates_ts;
  const double gate = 2.7, pierH = 0.55, pierTop = 4.3, statue = 2.3, walkX = 6.7, walk = 0.95, walkPierH = 0.4, walkPierTop = 3.6, wallEnd = 22.6, wall = 0.65, rail = 2.7, post = 5, leafTop = 3.4, swing = 1.35;
  const double g = gate, wp = walkX - walk - walkPierH, wq = walkX + walk + walkPierH;
  for (const int s : {-1, 1}) {
    pier(out, s * (g + pierH), 0, pierH, pierTop);
    box(out, s * (g + pierH), pierTop + 0.12, 0, pierH * 0.7, 0.12, pierH * 0.7, STONE_C, FIXED);
    figure(out, s * (g + pierH), pierTop + 0.24, 0, statue, s * 0.35);
    pier(out, s * wp, 0, walkPierH, walkPierTop);
    urn(out, s * wp, walkPierTop, 0, 0.9);
    pier(out, s * wq, 0, walkPierH, walkPierTop);
    box(out, s * wq, walkPierTop + 0.1, 0, walkPierH * 0.7, 0.1, walkPierH * 0.7, STONE_C, FIXED);
    figure(out, s * wq, walkPierTop + 0.2, 0, statue * 0.85, s * 0.2);
    box(out, s * (g + 2 * pierH + wp - walkPierH) / 2, wall / 2 - 0.15, 0, (wp - walkPierH - g - 2 * pierH) / 2, wall / 2 + 0.15, 0.25, STONE_C, FIXED);
    railing(out, {s * (g + 2 * pierH), 0}, {s * (wp - walkPierH), 0}, wall, rail + 0.3, 0.13, true);
    leaf(out, s * (wp + walkPierH), 0.1, walk * 2 - 0.05, 0.05, 2.5, 0.2, swing, s > 0 ? 1 : -1);
    const double x0 = wq + walkPierH, x1 = wallEnd;
    box(out, s * (x0 + x1) / 2, wall / 2 - 0.15, 0, (x1 - x0) / 2, wall / 2 + 0.15, 0.25, STONE_C, FIXED);
    const double n = std::max(1.0, jsRound((x1 - x0) / post));
    for (int i = 0; i < n; i++) {
      const double a = x0 + ((x1 - x0) * i) / n, b = x0 + ((x1 - x0) * (i + 1)) / n;
      railing(out, {s * a, 0}, {s * b, 0}, wall, rail, 0.14, true);
      if (i + 1 < n) { pier(out, s * b, 0, 0.25, rail + 0.3); urn(out, s * b, rail + 0.3, 0, 0.55); }
    }
  }
  const double half = g - 0.05;
  leaf(out, -g, 0.1, half, 0.05, leafTop, 0.5, swing, 1);
  leaf(out, g, 0.1, half, 0.05, leafTop, 0.5, swing, -1);
  const double y0 = pierTop - 0.3;
  auto arc = [&](double t, double lift) -> V3 { return V3{(t * 2 - 1) * g, y0 + lift * jsSin(t * M_PI), 0}; };
  const int n = 12;
  for (int i = 0; i < n; i++) {
    strut(out, arc(double(i) / n, 0), arc(double(i + 1) / n, 0), 0.06, 0.06, IRON_C);
    strut(out, arc(double(i) / n, 1.3), arc(double(i + 1) / n, 1.3), 0.06, 0.06, IRON_C);
    const V3 xy = arc(double(i) / n, 1.3); const double x = xy[0], y = xy[1];
    if (i > 0) strut(out, V3{x, y0, 0}, V3{x, y, 0}, 0.025, 0.025, IRON_C);
    const int m = 6; const double cx = arc((i + 0.5) / n, 0)[0], cy = y0 + 0.45;
    for (int j = 0; j < m; j++) {
      const double a0 = (double(j) / m) * M_PI * 2, a1 = (double(j + 1) / m) * M_PI * 2;
      strut(out, V3{cx + jsCos(a0) * 0.17, cy + jsSin(a0) * 0.17, 0}, V3{cx + jsCos(a1) * 0.17, cy + jsSin(a1) * 0.17, 0}, 0.022, 0.022, IRON_C);
    }
  }
  box(out, 0, y0 + 0.95, 0, 1.7, 0.22, 0.03, Rgb{0.13, 0.2, 0.16}, FIXED);
  box(out, 0, y0 + 0.95, 0, 1.4, 0.06, 0.04, GILT, FIXED);
  geo::prism(out, 0, 0, y0 + 1.35, y0 + 2.0, 0.28, 8, GILT, FIXED, 0.05);
  for (const int s : {-1, 1}) strut(out, V3{0, y0 + 1.4, 0}, V3{s * 0.7, y0 + 1.75, 0}, 0.03, 0.03, GILT);
}

// bagatelle.ts:24
inline void grilleBagatelle(MeshBuilder& out, const Fit&) {
  using namespace bois_gates_ts;
  const Rgb& IRON = VERDIGRIS;
  const double gate = 2.0, pierH = 0.65, pierTop = 4.6, wing = 0, endPierH = 0.35, endPierTop = 2.9, wall = 0.55, rail = 2.5, leafTop = 3.5, swing = 1.4;
  const double g = gate;
  for (const int s : {-1, 1}) {
    const double px = s * (g + pierH);
    pier(out, px, 0, pierH, pierTop);
    for (double y = 1.0; y < pierTop - 0.6; y += 0.45) box(out, px, y, 0, pierH + 0.015, 0.025, pierH + 0.015, Rgb{0.7, 0.66, 0.58}, ASHLAR);
    urn(out, px, pierTop, 0, 1.1);
    if (wing <= 0) continue;
    const double x0 = g + 2 * pierH, x1 = x0 + wing;
    box(out, s * (x0 + x1) / 2, wall / 2 - 0.15, 0, (x1 - x0) / 2, wall / 2 + 0.15, 0.22, STONE_C, FIXED);
    railing(out, {s * x0, 0}, {s * (x1 - endPierH), 0}, wall, rail, 0.13, true, IRON);
    pier(out, s * x1, 0, endPierH, endPierTop);
    urn(out, s * x1, endPierTop, 0, 0.6);
  }
  leaf(out, -g, -0.1, g - 0.05, 0.05, leafTop, 0.45, -swing, 1, IRON);
  leaf(out, g, -0.1, g - 0.05, 0.05, leafTop, 0.45, -swing, -1, IRON);
  const double y0 = pierTop - 0.35;
  strut(out, V3{-g, y0, 0}, V3{g, y0, 0}, 0.07, 0.07, IRON);
  const int n = 10;
  auto arc = [&](double t) -> V3 { return V3{(t * 2 - 1) * g, y0 + 1.1 * jsSin(t * M_PI), 0}; };
  for (int i = 0; i < n; i++) {
    strut(out, arc(double(i) / n), arc(double(i + 1) / n), 0.06, 0.06, IRON);
    const V3 xy = arc(double(i) / n); const double x = xy[0], y = xy[1];
    if (i > 0) strut(out, V3{x, y0, 0}, V3{x, y, 0}, 0.025, 0.025, IRON);
  }
  for (const int s : {-1, 1}) for (int j = 0; j < 7; j++) {
    const double a0 = (double(j) / 7) * M_PI * 1.6, a1 = (double(j + 1) / 7) * M_PI * 1.6, r = 0.32;
    strut(out, V3{s * (1.0 + jsCos(a0) * r), y0 + 0.45 + jsSin(a0) * r, 0}, V3{s * (1.0 + jsCos(a1) * r), y0 + 0.45 + jsSin(a1) * r, 0}, 0.025, 0.025, GILT);
  }
  box(out, 0, y0 + 0.6, 0, 0.45, 0.4, 0.04, GILT, FIXED);
  box(out, 0, y0 + 1.25, 0, 0.32, 0.08, 0.06, GILT, FIXED);
  for (int i = -2; i <= 2; i++) geo::prism(out, i * 0.14, 0, y0 + 1.3, y0 + 1.6 - std::fabs((double)i) * 0.04, 0.045, 4, GILT, FIXED, 0.01);
}

// pavillon.ts:30
inline void pavillonBagatelle(MeshBuilder& out, const Fit&) {
  using namespace bois_gates_ts;
  const double r = 4.3, wallTop = 5.0, cornice = 0.35, domeTop = 8.9, lantern = 0.7, finial = 10.4, winW = 0.7, winY0 = 1.0, winY1 = 3.9;
  const int bays = 8;
  const double w = wallTop;
  const Rgb CREAM = {0.9, 0.85, 0.73}, SLATE = {0.3, 0.33, 0.37}, DARK = {0.12, 0.14, 0.16};
  lathe(out, 0, 0, {{0, -0.3}, {r + 0.2, -0.3}, {r + 0.2, 0.45}, {r, 0.5}, {r, w}, {r + cornice, w + 0.15}, {r + cornice, w + 0.35}, {0, w + 0.35}}, 24, CREAM, ASHLAR);
  LatheProfile dome;
  for (int i = 0; i <= 8; i++) {
    const double a = (double(i) / 8) * (M_PI / 2);
    dome.push_back({lantern + (r + 0.1 - lantern) * jsCos(a), w + 0.35 + (domeTop - w - 0.35) * jsSin(a)});
  }
  dome.push_back({0, domeTop});
  lathe(out, 0, 0, dome, 24, SLATE, FIXED);
  lathe(out, 0, 0, {{0, domeTop - 0.1}, {lantern, domeTop - 0.1}, {lantern, domeTop + 0.6}, {lantern + 0.12, domeTop + 0.7}, {0.25, domeTop + 1.0}, {0, domeTop + 1.05}}, 12, CREAM, ASHLAR);
  lathe(out, 0, 0, {{0, domeTop + 1.0}, {0.12, domeTop + 1.05}, {0.06, domeTop + 1.25}, {0.03, finial}, {0, finial}}, 8, GILT, FIXED);
  auto at = [&](double a, double rr, double y, double t) -> V3 { return V3{jsSin(a) * rr + jsCos(a) * t, y, -jsCos(a) * rr + jsSin(a) * t}; };
  for (int i = 0; i < bays; i++) {
    const double a = (double(i) / bays) * M_PI * 2, rr = r + 0.03;
    const double y0 = i == 0 ? 0.5 : winY0, y1 = winY1;
    sheet(out, {at(a, rr, y0, -winW), at(a, rr, y0, winW), at(a, rr, y1, winW), at(a, rr, y1, -winW)}, DARK, GLASS_TAG);
    const int n = 6;
    for (int j = 0; j < n; j++) {
      const double t0 = M_PI * (double(j) / n), t1 = M_PI * (double(j + 1) / n);
      sheet(out, {at(a, rr, y1, -jsCos(t0) * winW), at(a, rr, y1, -jsCos(t1) * winW), at(a, rr, y1 + jsSin(t1) * 0.55, -jsCos(t1) * winW), at(a, rr, y1 + jsSin(t0) * 0.55, -jsCos(t0) * winW)}, DARK, GLASS_TAG);
    }
    for (const double t : {-winW - 0.06, winW + 0.06}) sheet(out, {at(a, rr + 0.02, y0, t - 0.06), at(a, rr + 0.02, y0, t + 0.06), at(a, rr + 0.02, y1 + 0.3, t + 0.06), at(a, rr + 0.02, y1 + 0.3, t - 0.06)}, VERDIGRIS);
    const double p = a + M_PI / bays;
    sheet(out, {at(p, r + 0.12, 0.5, -0.28), at(p, r + 0.12, 0.5, 0.28), at(p, r + 0.12, w, 0.28), at(p, r + 0.12, w, -0.28)}, CREAM, ASHLAR);
    if (i % 2 == 0) {
      const double dr = (r + 0.1 - lantern) * jsCos(0.45) + lantern + 0.05, dy = w + 0.35 + (domeTop - w - 0.35) * jsSin(0.45);
      sheet(out, {at(a, dr, dy - 0.3, -0.3), at(a, dr, dy - 0.3, 0.3), at(a, dr - 0.25, dy + 0.3, 0.3), at(a, dr - 0.25, dy + 0.3, -0.3)}, DARK, GLASS_TAG);
    }
  }
}

// edicule.ts:31
inline void ediculeDauphine(MeshBuilder& out, const Fit&) {
  using namespace bois_gates_ts;
  const double halfW = 2.8, halfL = 5.2, kerb = 0.3, panel = 1.45, frieze = 2.55, ridge = 3.25, awning = 1.7, wing = 4.0, flare = 0.4, postGap = 1.3;
  const Rgb LAVA = hex("#c98a3e"), LAVA_DARK = hex("#8e5a2a"), PANE = {0.62, 0.74, 0.71}, DARK = {0.05, 0.05, 0.06}, STONE = STONE_C, IRON = {0.24, 0.38, 0.32};   // (port: Guimard's green, and pale wired glass: the landmarks' clear glass was black under the trees)
  const double W = halfW, L = halfL, R = W, zApse = L - R;
  std::vector<std::array<double, 2>> ring = {{-W, -L}};
  for (double z = -L + postGap; z < zApse - 0.2; z += postGap) ring.push_back({-W, z});
  const int nA = 8;
  for (int i = 0; i <= nA; i++) { const double a = M_PI + (double(i) / nA) * M_PI; ring.push_back({jsCos(a) * R, zApse - jsSin(a) * R}); }
  for (double z = zApse - postGap; z > -L + 0.2; z -= postGap) ring.push_back({W, z});
  ring.push_back({W, -L});
  box(out, 0, 0.06, 0, W - 0.25, 0.01, L - 0.3, DARK, FIXED);
  for (size_t i = 1; i < ring.size(); i++) {
    const double ax = ring[i - 1][0], az = ring[i - 1][1], bx = ring[i][0], bz = ring[i][1];
    const V3 a = {ax, 0, az}, b = {bx, 0, bz};
    strut(out, V3{ax, -0.15, az}, V3{bx, -0.15, bz}, 0.18, 0.3 + 0.15, STONE);
    sheet(out, {V3{a[0], kerb, a[2]}, V3{b[0], kerb, b[2]}, V3{b[0], panel, b[2]}, V3{a[0], panel, a[2]}}, LAVA);
    strut(out, V3{ax, panel, az}, V3{bx, panel, bz}, 0.06, 0.08, LAVA_DARK);
    strut(out, V3{ax, kerb + 0.35, az}, V3{bx, kerb + 0.35, bz}, 0.03, 0.03, LAVA_DARK);
    sheet(out, {V3{a[0], panel, a[2]}, V3{b[0], panel, b[2]}, V3{b[0], frieze, b[2]}, V3{a[0], frieze, a[2]}}, PANE, FIXED);
    strut(out, V3{ax, frieze, az}, V3{bx, frieze, bz}, 0.1, 0.14, IRON);
    geo::prism(out, ax, az, 0, frieze + 0.1, 0.06, 6, IRON, FIXED);
  }
  geo::prism(out, W, -L, 0, frieze + 0.1, 0.06, 6, IRON, FIXED);
  const double ribs = jsRound((zApse + L) / postGap);
  for (int i = 0; i < ribs; i++) {
    const double z0 = -L + (i / ribs) * (zApse + L), z1 = -L + ((i + 1) / ribs) * (zApse + L);
    for (const int s : {-1, 1}) sheet(out, {V3{s * W, frieze, z0}, V3{0, ridge, z0}, V3{0, ridge, z1}, V3{s * W, frieze, z1}}, PANE, FIXED);
    for (const int s : {-1, 1}) strut(out, V3{s * W, frieze, z0}, V3{0, ridge, z0}, 0.05, 0.05, IRON);
  }
  strut(out, V3{0, ridge, -L}, V3{0, ridge, zApse}, 0.07, 0.07, IRON);
  for (int i = 0; i < nA; i++) {
    const double a0 = M_PI + (double(i) / nA) * M_PI, a1 = M_PI + (double(i + 1) / nA) * M_PI;
    const V3 p0 = {jsCos(a0) * R, frieze, zApse - jsSin(a0) * R}, p1 = {jsCos(a1) * R, frieze, zApse - jsSin(a1) * R};
    const V3 top = {0, ridge, zApse};
    sheet(out, {p0, p1, top, top}, PANE, FIXED);
    strut(out, p0, top, 0.04, 0.04, IRON);
  }
  const double F = -L - awning; const int nF = 5;
  auto edge = [&](double t) -> V3 { const double u = std::fabs(t); return V3{t * (W + flare), ridge + 0.1 + (wing - ridge - 0.1) * std::pow(u, 1.5), F + 0.4 * u * u}; };
  const V3 root = {0, frieze + 0.2, -L};
  for (int i = -nF; i < nF; i++) {
    const V3 a = edge(double(i) / nF), b = edge(double(i + 1) / nF);
    sheet(out, {root, a, b, root}, PANE, FIXED);
    strut(out, root, a, 0.045, 0.045, IRON);
    strut(out, a, b, 0.06, 0.06, IRON);
  }
  strut(out, root, edge(1), 0.045, 0.045, IRON);
  for (const int s : {-1, 1}) strut(out, V3{s * W, frieze, -L}, edge(s), 0.07, 0.07, IRON);
  for (const int s : {-1, 1}) {
    const std::vector<std::array<double, 2>> path = {{W - 0.2, 0}, {W - 0.2, 1.4}, {W - 0.25, 2.2}, {W - 0.4, 2.75}, {W - 0.62, 3.0}, {W - 0.85, 2.95}};
    for (size_t i = 0; i + 1 < path.size(); i++) {
      const double w = 0.08 - i * 0.008;
      strut(out, V3{s * path[i][0], path[i][1], -L - 0.1}, V3{s * path[i + 1][0], path[i + 1][1], -L - 0.1}, w, w, IRON);
    }
    geo::prism(out, s * (W - 0.85), -L - 0.1, 2.6, 2.88, 0.07, 6, IRON, FIXED, 0.11);
    geo::prism(out, s * (W - 0.85), -L - 0.1, 2.5, 2.78, 0.06, 8, Rgb{0.95, 0.12, 0.08}, EMIT, 0.1);
  }
  box(out, 0, 2.3, -L - 0.12, 1.32, 0.16, 0.015, Rgb{0.86, 0.79, 0.5}, FIXED);
  box(out, 0, 2.3, -L - 0.06, 1.42, 0.22, 0.03, IRON, FIXED);
}

// grille-coq.ts:30
inline void grilleCoq(MeshBuilder& out, const Fit&) {
  using namespace bois_gates_ts;
  const double gate = 2.1, pylonH = 0.42, pylonTop = 6.0, wing = 1.85, lowH = 0.25, lowTop = 3.4, plinth = 0.45, rail = 2.9, leafTop = 3.6, leafArch = 0.45, ringBase = 4.5, ringRise = 1.15, ringBand = 0.28;
  const Rgb DARK = {0.07, 0.09, 0.09}, IRON = IRON_C, STONE = STONE_C;
  const double g = gate;
  for (const int s : {-1, 1}) {
    const double px = s * (g + pylonH);
    box(out, px, (pylonTop - 0.55) / 2, 0, pylonH, (pylonTop - 0.55) / 2, pylonH, IRON, FIXED);
    box(out, px, 0.25, 0, pylonH + 0.06, 0.25, pylonH + 0.06, DARK, FIXED);
    for (const double y : {1.6, 3.4}) box(out, px, y, 0, pylonH * 0.6, 0.32, pylonH + 0.02, DARK, FIXED);
    box(out, px, 4.25, 0, 0.18, 0.24, pylonH + 0.04, GILT, FIXED);
    box(out, px, pylonTop - 0.5, 0, pylonH + 0.05, 0.06, pylonH + 0.05, GILT, FIXED);
    box(out, px, pylonTop - 0.3, 0, pylonH + 0.1, 0.14, pylonH + 0.1, IRON, FIXED);
    box(out, px, pylonTop - 0.1, 0, pylonH - 0.05, 0.1, pylonH - 0.05, IRON, FIXED);
    lathe(out, px, 0, {{0, pylonTop}, {0.2, pylonTop + 0.05}, {0.26, pylonTop + 0.3}, {0.12, pylonTop + 0.55}, {0.05, pylonTop + 0.62}, {0.04, pylonTop + 1.0}, {0, pylonTop + 1.05}}, 10, GILT, FIXED);
    const double x0 = g + 2 * pylonH, x1 = x0 + wing, lx = s * (x1 + lowH);
    box(out, s * (x0 + x1) / 2, plinth / 2 - 0.15, 0, wing / 2, plinth / 2 + 0.15, 0.2, STONE, ASHLAR);
    railing(out, {s * x0, 0}, {s * x1, 0}, plinth, rail, 0.12, true);
    box(out, lx, lowTop / 2 - 0.15, 0, lowH, lowTop / 2 + 0.15, lowH, IRON, FIXED);
    box(out, lx, lowTop - 0.08, 0, lowH + 0.06, 0.08, lowH + 0.06, IRON, FIXED);
    lathe(out, lx, 0, {{0, lowTop}, {0.08, lowTop + 0.05}, {0.16, lowTop + 0.2}, {0.12, lowTop + 0.33}, {0, lowTop + 0.38}}, 8, GILT, FIXED);
  }
  leaf(out, -g, 0, g, 0.05, leafTop, leafArch, 0, 1);
  leaf(out, g, 0, g, 0.05, leafTop, leafArch, 0, -1);
  sheet(out, {V3{-g, 0.1, 0.02}, V3{g, 0.1, 0.02}, V3{g, 1.1, 0.02}, V3{-g, 1.1, 0.02}}, DARK);
  for (const int s : {-1, 1}) geo::prism(out, s * 0.55, 0, 2.05, 2.55, 0.22, 10, GILT, FIXED);
  const double y0 = ringBase;
  strut(out, V3{-g, y0, 0}, V3{g, y0, 0}, 0.07, 0.07, IRON);
  const int n = 12;
  auto arc = [&](double t, double r) -> V3 { return V3{-jsCos(t * M_PI) * g, y0 + jsSin(t * M_PI) * (ringRise - r), 0}; };
  for (int i = 0; i < n; i++) {
    strut(out, arc(double(i) / n, 0), arc(double(i + 1) / n, 0), 0.06, 0.06, IRON);
    strut(out, arc(double(i) / n, ringBand), arc(double(i + 1) / n, ringBand), 0.045, 0.045, IRON);
    if (i > 0) strut(out, arc(double(i) / n, 0), arc(double(i) / n, ringBand), 0.03, 0.03, GILT);
    const V3 xy = arc(double(i) / n, ringBand); const double x = xy[0], y = xy[1];
    if (i > 0) strut(out, V3{x, y0, 0}, V3{x, y, 0}, 0.02, 0.02, IRON);
  }
  const double top = y0 + ringRise;
  box(out, 0, top + 0.32, 0, 0.3, 0.38, 0.05, GILT, FIXED);
  box(out, 0, top + 0.32, 0, 0.22, 0.28, 0.07, Rgb{0.16, 0.22, 0.42}, FIXED);
  for (const int s : {-1, 1}) {
    strut(out, V3{s * 0.75, top - 0.15, 0}, V3{s * 0.42, top + 0.75, 0}, 0.07, 0.07, GILT);
    geo::prism(out, s * 0.42 + s * 0.02, 0, top + 0.75, top + 0.95, 0.05, 4, GILT, FIXED, 0.01);
  }
  const double c = top + 0.78;
  box(out, 0, c + 0.2, 0, 0.2, 0.12, 0.07, GILT, FIXED);
  strut(out, V3{0.14, c + 0.25, 0}, V3{0.24, c + 0.5, 0}, 0.05, 0.05, GILT);
  box(out, 0.26, c + 0.55, 0, 0.07, 0.06, 0.04, GILT, FIXED);
  box(out, 0.25, c + 0.64, 0, 0.05, 0.03, 0.015, Rgb{0.7, 0.2, 0.15}, FIXED);
  for (const std::array<double, 2>& d : {std::array<double, 2>{-0.35, 0.45}, std::array<double, 2>{-0.42, 0.32}, std::array<double, 2>{-0.3, 0.55}}) strut(out, V3{-0.15, c + 0.22, 0}, V3{d[0], c + d[1], 0}, 0.035, 0.035, GILT);
  for (const double dx : {-0.06, 0.06}) strut(out, V3{dx, c + 0.08, 0}, V3{dx, c - 0.05, 0}, 0.02, 0.02, GILT);
}
}  // namespace geo
