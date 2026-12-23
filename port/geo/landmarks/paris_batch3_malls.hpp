// landmarks/paris/batch3/malls.ts — batch 3's shopping centres, line-by-line. `// batch3/malls.ts:N` tags on every block.
// The five ready rows: bercy2, grandEcran, beaugrenelleLinois, beaugrenelleMagnetic, beaugrenellePont.
// Side channels: none of these five calls sign()/clocks/water, so there are no no-ops. File-local names live in geo::batch3_malls_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {

namespace batch3_malls_ts {  // malls.ts file-local names
// Math.PI, the same double as V8's
inline constexpr double kPi = 3.141592653589793;
// malls.ts:15
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// malls.ts:16
inline double hash(double a, double b) {
  const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return v - std::floor(v);
}
// malls.ts:21 — the shell's plan off the aerial (x = (px − 500)·0.36 + 0.7, z = (500 − py)·0.36 + 9.1), read at run time
inline const Ring SHELL = [] {
  const std::array<std::array<double, 2>, 10> px = {{{405, 268}, {345, 285}, {290, 315}, {250, 350}, {235, 395}, {240, 440}, {265, 485}, {300, 530}, {345, 575}, {395, 612}}};
  Ring r;
  for (const auto& p : px) r.push_back({(p[0] - 500) * 0.36 + 0.7, (500 - p[1]) * 0.36 + 9.1});
  return r;
}();
// malls.ts:22
inline const P2 HIP = {(575 - 500) * 0.36 + 0.7, (500 - 445) * 0.36 + 9.1};
// malls.ts:107 — ECRAN, the Grand Écran's outline
inline const Ring ECRAN = palaces::pts({-48.1, -4.1, -36, -19.8, -30.1, -49.1, 15.1, -39.8, 12.9, -29.2, 48.1, -22, 35.7, 39, 6.9, 37.4, -12.8, 43.5, -15.5, 47.3, -19.4, 49.1});
}  // namespace batch3_malls_ts

namespace batch3_malls {
using namespace batch3_malls_ts;

// malls.ts:28 — bercy2: Renzo Piano's steel whale on the motorway, a fan of stainless panels from a hip down to a long eave
inline void bercy2(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, 94.1, 111.3, [&](MeshBuilder& q) {
    const Rgb C = hex("#667074"), RIB = hex("#42494d");
    const double H = 25.2, EAVE = 5.2;
    // the back of the building: service blocks to the rails
    const Ring back = palaces::pts({-17, 111.3, 94.1, -3.2, 48.1, -62.4, 26.9, -102.9, 18.2, -111.3, 7.3, -87.3, 44, -30, 20, 30, -14, 80});
    TowerFace wall;
    wall.kind = FaceKind::blank;
    wall.wall = hex("#65655f");
    wall.material = "concrete";
    faceBand(q, back, 0, 18, wall);
    capPolygon(q, back, 18, hex("#5c5e5b"), 0);
    // its plant on the roof
    for (int k = 0; k < 6; k++) block(q, 25 + k * 7 - 3, 25 + k * 7 + 3, 52 - k * 11 - 3, 52 - k * 11 + 3, 18, 21, hex("#6c6c67"));
    // ---- the shell: a fan from HIP to the eave, ring by ring
    const int NS = (int)SHELL.size() - 1, seg = 4, rings = 7;
    Ring B;
    for (int i = 0; i < NS; i++)
      for (int k = 0; k < seg; k++) {
        const double t = (double)k / seg;
        const P2 a = SHELL[i], b = SHELL[i + 1], p = SHELL[std::max(0, i - 1)], n = SHELL[std::min(NS, i + 2)];
        // (a Catmull-Rom through the plan's points, so the eave is a curve and not ten chords)
        const double t2 = t * t, t3 = t2 * t;
        auto f = [&](double v0, double v1, double v2, double v3) -> double {
          return 0.5 * ((2 * v1) + (-v0 + v2) * t + (2 * v0 - 5 * v1 + 4 * v2 - v3) * t2 + (-v0 + 3 * v1 - 3 * v2 + v3) * t3);
        };
        B.push_back({f(p.x, a.x, b.x, n.x), f(p.z, a.z, b.z, n.z)});
      }
    B.push_back(SHELL[NS]);
    auto at = [&](int i, double r) -> V3 {
      // the crown just back of the fan's centre: flat, then falling ever faster, a whale's back
      const P2 e = B[i];
      const double y = EAVE + (H - EAVE) * std::pow(jsCos(((std::pow(r, 1.25)) * kPi) / 2), 0.8);
      return {HIP.x + (e.x - HIP.x) * r, y, HIP.z + (e.z - HIP.z) * r};
    };
    const double met = surfaceTag("metal");
    for (int i = 0; i + 1 < (int)B.size(); i++) {
      for (int j = 0; j < rings; j++) {
        const double r0 = 0.04 + ((double)j / rings) * 0.96, r1 = 0.04 + ((double)(j + 1) / rings) * 0.96;
        const V3 a = at(i, r0), b = at(i + 1, r0), c = at(i + 1, r1), d = at(i, r1);
        const double ux = c[0] - a[0], uy = c[1] - a[1], uz = c[2] - a[2], vx = d[0] - b[0], vy = d[1] - b[1], vz = d[2] - b[2];
        V3 n = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
        if (n[1] < 0) n = {-n[0], -n[1], -n[2]};
        // (each panel a shade off the next: steel quilts)
        q.quad({{a, b, c, d}}, n, UV, shade(C, 0.88 + hash(i, j) * 0.22), met);
      }
    }
    // the ribs down it, and three hoops of seams along it
    for (int i = 0; i < (int)B.size(); i += 2) {
      for (int j = 0; j < rings; j++) {
        const double r0 = 0.04 + ((double)j / rings) * 0.96, r1 = 0.04 + ((double)(j + 1) / rings) * 0.96;
        const V3 a = at(i, r0), b = at(i, r1);
        strut(q, {a[0], a[1] + 0.05, a[2]}, {b[0], b[1] + 0.05, b[2]}, 0.18, 0.1, RIB, met, false);
      }
    }
    for (int j : {2, 4, 6}) {
      const double r = 0.04 + ((double)j / rings) * 0.96;
      for (int i = 0; i + 2 < (int)B.size(); i += 2) {
        const V3 a = at(i, r), b = at(i + 2, r);
        strut(q, {a[0], a[1] + 0.05, a[2]}, {b[0], b[1] + 0.05, b[2]}, 0.14, 0.1, RIB, met, false);
      }
    }
    // the long glazed wall under the eave, its columns, the eave's bright lip
    const Rgb G = hex("#465a64"), W = hex("#c5c9c8");
    for (int i = 0; i + 1 < (int)B.size(); i++) {
      const P2 a = B[i], b = B[i + 1];
      const double nx = (b.z - a.z), nz = -(b.x - a.x), l = jsOr1(jsHypot({nx, nz}));
      const V3 n = {nx / l, 0, nz / l};
      q.quad({{{a.x, 0, a.z}, {b.x, 0, b.z}, {b.x, EAVE, b.z}, {a.x, EAVE, a.z}}}, n, UV, i % 3 != 0 ? G : shade(G, 1.2), 0);
      q.quad({{{a.x + n[0] * 0.3, EAVE - 0.4, a.z + n[2] * 0.3}, {b.x + n[0] * 0.3, EAVE - 0.4, b.z + n[2] * 0.3}, {b.x + n[0] * 0.3, EAVE + 0.2, b.z + n[2] * 0.3}, {a.x + n[0] * 0.3, EAVE + 0.2, a.z + n[2] * 0.3}}}, n, UV, W, 0);
      if (i % 4 == 0) block(q, a.x - 0.3, a.x + 0.3, a.z - 0.3, a.z + 0.3, 0, EAVE, hex("#b5b8b6"));
    }
    // (port) the shell goes on along OSM's outline to the service blocks at both ends, and down to them: malls.ts leaves two wedges of open ground there (owner, 2026-12-23: "roof missing")
    const std::vector<Ring> on = {palaces::pts({-37.1, -31.22, -29.5, -50, -14, -65, 7.3, -87.3}), palaces::pts({-33.5, 92.62, -17, 111.3})}, block_ = {palaces::pts({20, 30, 44, -30, 7.3, -87.3}), palaces::pts({20, 30, -14, 80, -17, 111.3})};
    auto up = [&](const V3& a, const V3& b, const V3& c, const V3& d, const Rgb& k) { const double u[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]}, v[3] = {d[0] - b[0], d[1] - b[1], d[2] - b[2]}; V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]}; if (n[1] < 0) n = {-n[0], -n[1], -n[2]}; q.quad({{a, b, c, d}}, n, UV, k, met); };
    auto spoke = [&](const P2& e, double r) -> V3 { return {HIP.x + (e.x - HIP.x) * r, EAVE + (H - EAVE) * std::pow(jsCos(((std::pow(r, 1.25)) * kPi) / 2), 0.8), HIP.z + (e.z - HIP.z) * r}; };
    for (size_t w = 0; w < on.size(); w++) {
      const Ring &E = on[w], &K = block_[w]; double len = 0; for (size_t i = 1; i < K.size(); i++) len += jsHypot({K[i].x - K[i - 1].x, K[i].z - K[i - 1].z});
      auto edge = [&](double r) -> V3 { double d = r * len; size_t i = 1; for (; i + 1 < K.size(); i++) { const double l = jsHypot({K[i].x - K[i - 1].x, K[i].z - K[i - 1].z}); if (d <= l) break; d -= l; } const double t = d / jsHypot({K[i].x - K[i - 1].x, K[i].z - K[i - 1].z}); return {K[i - 1].x + (K[i].x - K[i - 1].x) * t, std::min(18.0, spoke(E.back(), r)[1]), K[i - 1].z + (K[i].z - K[i - 1].z) * t}; };
      for (int j = 0; j < rings; j++) {
        const double r0 = j ? 0.04 + ((double)j / rings) * 0.96 : 0, r1 = 0.04 + ((double)(j + 1) / rings) * 0.96;
        for (size_t i = 0; i + 1 < E.size(); i++) up(spoke(E[i], r0), spoke(E[i + 1], r0), spoke(E[i + 1], r1), spoke(E[i], r1), shade(C, 0.88 + hash((int)i + 50, j) * 0.22));
        up(spoke(E.back(), r0), edge(r0), edge(r1), spoke(E.back(), r1), shade(C, 0.88 + hash((int)w + 60, j) * 0.22));
      }
      for (size_t i = 0; i + 1 < E.size(); i++) { const P2 a = E[i], b = E[i + 1]; const double s = w ? -1 : 1, nx = s * (b.z - a.z), nz = -s * (b.x - a.x), l = jsOr1(jsHypot({nx, nz})); q.quad({{{a.x, 0, a.z}, {b.x, 0, b.z}, {b.x, EAVE, b.z}, {a.x, EAVE, a.z}}}, {nx / l, 0, nz / l}, UV, hex("#465a64"), 0); }
    }
    // the shell's two open ends, walled
    for (int side = 0; side < 2; side++) {
      const bool isE0 = side == 0;
      const int idx = isE0 ? 0 : (int)B.size() - 1;
      const int n = 6;
      for (int k = 0; k < n; k++) {
        const V3 a = at(idx, 0.04 + ((double)k / n) * 0.96), b = at(idx, 0.04 + ((double)(k + 1) / n) * 0.96);
        q.quad({{{a[0], 0, a[2]}, {b[0], 0, b[2]}, {b[0], b[1], b[2]}, {a[0], a[1], a[2]}}}, {isE0 ? -0.7 : 0.7, 0, isE0 ? 0.7 : -0.7}, UV, hex("#7c8084"), 0);
      }
    }
    // the great name over the eave, toward the Périphérique
    palaces::LetterOpts lo;
    lo.h = 2;
    lo.c = hex("#26313a");
    lo.wide = 0.7;
    lo.d = 0.4;
    lo.both = true;
    lettersAlong(q, B[8], B[20], std::hypot(B[20].x - B[8].x, B[20].z - B[8].z) / 2, EAVE + 0.4, "BERCY 2", lo);
  });
}

// malls.ts:113 — grandEcran: Kenzo Tange's Italie Deux: a white frame, a great glass slope up to the Place, a white mast with its crossbeam
inline void grandEcran(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, 48.1, 49.1, [&](MeshBuilder& q) {
    const Rgb W = hex("#a9a89f"), W2 = hex("#d2d1c8"), G = hex("#6d8e99"), R = hex("#b3b5ae"), DK = hex("#5d666a");
    const Ring& ring = ECRAN;
    const double eaves = 25;
    TowerFace face;
    face.kind = FaceKind::bands;
    face.wall = W;
    face.glass = hex("#46555b");
    face.solid = 0.46;
    face.floor = 3.6;
    face.material = "concrete";
    faceBand(q, ring, 0, eaves, face);
    capPolygon(q, ring, eaves, hex("#898a84"), 0);
    // the slope: glass, rising from the back (z ≈ −35) to the Place, in panes on a white grid
    const double X0 = -33, X1 = 11, Z0 = -28, Z1 = 28, Y0 = eaves - 3, Y1 = 44;
    const int COLS = 9, ROWS = 8;
    auto P = [&](double u, double v, double lift) -> V3 {
      return {X0 + (X1 - X0) * u + (v - 0.5) * -8 * (u - 0.5), Y0 + (Y1 - Y0) * v + lift, Z0 + (Z1 - Z0) * v};
    };
    for (int i = 0; i < COLS; i++)
      for (int j = 0; j < ROWS; j++) {
        const V3 n = {0, Z1 - Z0, -(Y1 - Y0)};
        q.quad({{P((double)i / COLS, (double)j / ROWS, 0), P((double)(i + 1) / COLS, (double)j / ROWS, 0), P((double)(i + 1) / COLS, (double)(j + 1) / ROWS, 0), P((double)i / COLS, (double)(j + 1) / ROWS, 0)}}, n, UV,
               shade(G, 0.92 + hash(i, j) * 0.16), surfaceTag("glass"));
      }
    for (int i = 0; i <= COLS; i++) strut(q, P((double)i / COLS, 0, 0.15), P((double)i / COLS, 1, 0.15), 0.3, 0.3, W2, 0, false);
    for (int j = 0; j <= ROWS; j++) strut(q, P(0, (double)j / ROWS, 0.15), P(1, (double)j / ROWS, 0.15), 0.26, 0.26, W2, 0, false);
    // the front to the Place: a wall of glass under the slope's head, its white frame
    const V3 f0 = P(0, 1, 0), f1 = P(1, 1, 0);
    q.quad({{{f0[0], 0, f0[2]}, {f1[0], 0, f1[2]}, {f1[0], f1[1], f1[2]}, {f0[0], f0[1], f0[2]}}}, {0, 0, 1}, UV, G, surfaceTag("glass"));
    for (int i = 0; i <= COLS; i += 3) {
      const V3 p = P((double)i / COLS, 1, 0);
      block(q, p[0] - 0.5, p[0] + 0.5, p[2] - 0.4, p[2] + 0.4, 0, p[1], W2);
    }
    for (double y : {6.0, 14.0, 22.0, 30.0, 38.0}) strut(q, {f0[0], y, f0[2] + 0.1}, {f1[0], y, f1[2] + 0.1}, 0.3, 0.3, W2, 0, false);
    // the low mall frontage: a dark frame and canopy over the entrances, fine mullions on the glass (tunable)
    const double CANOPY_y = 5.2, CANOPY_h = 0.6, CANOPY_out = 4, CANOPY_frame = 0.5, CANOPY_mullion = 2.4;
    block(q, f0[0], f1[0], f0[2], f0[2] + CANOPY_out, CANOPY_y, CANOPY_y + CANOPY_h, DK);
    block(q, f0[0] - CANOPY_frame, f0[0], f0[2] - 0.2, f0[2] + CANOPY_out, 0, CANOPY_y + CANOPY_h, DK);
    block(q, f1[0], f1[0] + CANOPY_frame, f1[2] - 0.2, f1[2] + CANOPY_out, 0, CANOPY_y + CANOPY_h, DK);
    for (double x = f0[0] + CANOPY_mullion; x < f1[0]; x += CANOPY_mullion) block(q, x - 0.08, x + 0.08, f0[2], f0[2] + 0.2, 0, CANOPY_y, DK);
    // its sides, closed
    for (int ui = 0; ui < 2; ui++) {
      const double u = ui;
      const V3 a = P(u, 0, 0), b = P(u, 1, 0);
      q.quad({{{a[0], Y0, a[2]}, {b[0], Y0, b[2]}, {b[0], b[1], b[2]}, {a[0], a[1], a[2]}}}, {u ? 1.0 : -1.0, 0, 0}, UV, shade(G, 0.86), surfaceTag("glass"));
    }
    // the terraces up the west side, each a floor's step in white with planting
    for (int k = 0; k < 4; k++) {
      const double x0 = -42 + k * 2, y = eaves + k * 3;
      block(q, x0, -33, -14, 30, y, y + 3, W);
      block(q, x0 - 0.4, -33, -14.4, 30.4, y + 2.8, y + 3.1, W2);
      block(q, x0, x0 + 1.4, -13, 29, y + 3.1, y + 3.5, hex("#4c6a3b"));
    }
    // ---- the mast: the white frame of two legs and its crossbeam, on the east side from the back to the Place (aerial: x 8–14, z −10–36)
    const double mx0 = 13.5, mx1 = 21, mz0 = -12, mz1 = 31, top = 55;
    for (const auto& xz : std::array<std::array<double, 2>, 4>{{{mx0, mz0}, {mx1, mz0}, {mx0, mz1}, {mx1, mz1}}})
      block(q, xz[0] - 1, xz[0] + 1, xz[1] - 1, xz[1] + 1, 0, top, W2);
    for (double y = eaves; y < top - 1; y += 4.5) {
      block(q, mx0 - 1, mx1 + 1, mz0 - 0.6, mz0 + 0.6, y, y + 0.5, W);
      block(q, mx0 - 1, mx1 + 1, mz1 - 0.6, mz1 + 0.6, y, y + 0.5, W);
      block(q, mx0 - 0.6, mx0 + 0.6, mz0, mz1, y, y + 0.5, W);
      block(q, mx1 - 0.6, mx1 + 0.6, mz0, mz1, y, y + 0.5, W);
    }
    block(q, mx0 + 0.8, mx1 - 0.8, mz0 + 2, mz1 - 2, eaves, top - 3, DK);
    block(q, mx0 - 1.2, mx1 + 1.2, mz0 - 2, mz1 + 2, top - 0.4, top + 1, R);
    // the crossbeam out over the Place, its stays
    block(q, mx0 - 15, mx1 + 15, mz1 + 2.5, mz1 + 4.8, top - 2, top + 0.6, W2);
    for (int si : {-1, 1}) {
      const double x = (mx0 + mx1) / 2 + si * 18;
      strut(q, {(mx0 + mx1) / 2, top + 3, mz1 + 1}, {x, top - 1, mz1 + 3.6}, 0.28, 0.28, R, 0, false);
    }
    prism(q, (mx0 + mx1) / 2, mz1 + 3.6, top + 0.6, top + 8, 0.25, 5, R, 0, 0.08);
  });
}

// malls.ts:179 — beaug: one of Beaugrenelle's two rounded glass drums, its white ribbons, its meadow roof and oculus
inline void beaug(MeshBuilder& out, const Fit& fit, double H, double ox, double oz) {
  const Ring ring = roundRing(towerRing(fit), 12, 4);
  const Rgb G = hex("#6d8f9f"), W = hex("#cfd0c7"), M = hex("#9fa4a2");
  TowerFace face;
  face.kind = FaceKind::curtain;
  face.wall = M;
  face.glass = G;
  face.pitch = 2.4;
  face.floor = 4.6;
  faceBand(out, ring, 0, H, face);
  // the white ribbons, floor by floor, and how they dip across the middle of each wall
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    const int n = std::max(1, (int)std::round(e.L / 5));
    for (int k = 0; k < n; k++) {
      const double u0 = ((double)k / n) * e.L, u1 = ((double)(k + 1) / n) * e.L;
      for (const auto& ya : std::array<std::array<double, 2>, 4>{{{4.8, 0.5}, {9.6, 0.9}, {14.4, 0.6}, {H - 0.5, 0.15}}}) {
        const double y = ya[0], a = ya[1];
        const double w0 = jsSin((u0 / e.L) * kPi) * a, w1 = jsSin((u1 / e.L) * kPi) * a;
        auto P = [&](double u, double yy) -> V3 { return {e.a.x + e.tx * u + e.nx * 0.65, yy, e.a.z + e.tz * u + e.nz * 0.65}; };
        out.quad({{P(u0, y - w0 - 0.5), P(u1, y - w1 - 0.5), P(u1, y - w1 + 0.5), P(u0, y - w0 + 0.5)}}, {e.nx, 0, e.nz}, UV, W, 0);
      }
    }
  }
  // the meadow on its roof, the walks, the oculus in its spiral
  capPolygon(out, ring, H, hex("#5a7a43"), 0);
  const double y = H + 0.1;
  prism(out, ox, oz, H, y, 12, 24, hex("#a9a595"), 0);
  for (int k = 0; k < 3; k++) {
    const double r0 = 12 + k * 4, a0 = k * 2;
    for (int j = 0; j < 10; j++) {
      const double a = a0 + ((double)j / 10) * kPi * 1.5, b = a0 + ((double)(j + 1) / 10) * kPi * 1.5;
      const double rr = r0 + ((double)j / 10) * 3;
      strut(out, {ox + jsCos(a) * rr, y + 0.1, oz + jsSin(a) * rr}, {ox + jsCos(b) * rr, y + 0.1, oz + jsSin(b) * rr}, 0.9, 0.08, hex("#ababa0"), 0, false);
    }
  }
  prism(out, ox, oz, H, H + 3.6, 7.4, 20, hex("#73929a"), surfaceTag("glass"), 5.8);
  bandRound(out, ox, oz, 7.6, 7.6, -kPi, kPi, H, H + 0.8, W, palaces::BandOpts{20, std::nullopt, std::nullopt});
  for (int i = 0; i < 10; i++) {
    const double a = ((double)i / 10) * kPi * 2;
    strut(out, {ox + jsCos(a) * 7.4, H + 0.2, oz + jsSin(a) * 7.4}, {ox + jsCos(a) * 5.8, H + 3.65, oz + jsSin(a) * 5.8}, 0.14, 0.1, W, 0, false);
  }
}
// malls.ts:216
inline void beaugrenelleLinois(MeshBuilder& out, const Fit& fit) { beaug(out, fit, 19, 0, 0); }
// malls.ts:217
inline void beaugrenelleMagnetic(MeshBuilder& out, const Fit& fit) { beaug(out, fit, 19, 0, -4); }

// malls.ts:220 — beaugrenellePont: the glass bridge over the Rue Linois between the two drums, in a white frame; `front` along it: it runs on x
inline void beaugrenellePont(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0) + 10;
  const Rgb W = hex("#cfd0c7"), G = hex("#7ea2b0");
  const double hl = std::max(14.0, fit.hx);
  block(out, -hl, hl, -2.4, 2.4, y - 0.4, y, W);
  // (it meets the buildings' walls; these are its feet at each end, against them)
  for (double s : {-1.0, 1.0}) block(out, s * hl - 0.4, s * hl + 0.4, -2.4, 2.4, fit.grade.value_or(0), y, hex("#9fa4a2"));
  block(out, -hl, hl, -2.4, 2.4, y + 4.2, y + 4.6, W);
  for (double s : {-1.0, 1.0}) {
    out.quad({{{-hl, y, s * 2.3}, {hl, y, s * 2.3}, {hl, y + 4.2, s * 2.3}, {-hl, y + 4.2, s * 2.3}}}, {0, 0, s}, UV, G, surfaceTag("glass"));
    for (double x = -hl; x <= hl; x += 3.4) block(out, x - 0.1, x + 0.1, s * 2.3 - 0.1, s * 2.3 + 0.1, y, y + 4.2, W);
  }
}

}  // namespace batch3_malls
}  // namespace geo
