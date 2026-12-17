// landmarks/paris/defense-famous/works/figurativeWest.ts — the west dalle's ten sculptures (plinth + stand-in): defenseTindaro (not present: empty),
// Ikaria, Colosse, QuatreTetes, Telephone, Connaissance, BronzeVoyageur, BeauTemps, Envol, Poire, Serpent. `// figurativeWest.ts:N` tags.
// File-local names (lathe, plinth, ...) live in geo::figwest_ts and are called qualified: geo::lathe (models.hpp) has another signature.
// sweptTube is monuments/minor/monument-kit.ts:184, copied here as figwest_ts::sweptTube (a constant radius is all this file passes).
#pragma once
#include <cmath>
#include <functional>
#include <utility>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"

namespace geo {
namespace figwest_ts {
using Prof = std::vector<std::pair<double, double>>;
inline const std::array<V2, 4> UVQ_{{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}};

// monument-kit.ts:184
inline void sweptTube(MeshBuilder& out, const std::vector<V3>& path, double rconst, int n, const Rgb& c, bool caps) {
  struct R { std::vector<V3> p, nn; V3 c, t; };
  std::vector<R> rings;
  for (size_t i = 0; i < path.size(); i++) {
    const V3 a = path[i == 0 ? 0 : i - 1], b = path[std::min(path.size() - 1, i + 1)];
    V3 t{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    const double tl = jsOr1(jsHypot({t[0], t[1], t[2]}));
    t = {t[0] / tl, t[1] / tl, t[2] / tl};
    V3 s{t[2], 0, -t[0]};
    const double sl = jsHypot({s[0], s[2]});
    s = sl < 1e-3 ? V3{1, 0, 0} : V3{s[0] / sl, 0, s[2] / sl};
    const V3 u{t[1] * s[2] - t[2] * s[1], t[2] * s[0] - t[0] * s[2], t[0] * s[1] - t[1] * s[0]};
    const double r = rconst;
    std::vector<V3> p, nn;
    for (int k = 0; k < n; k++) {
      const double th = ((double)k / n) * M_PI * 2;
      const V3 d{s[0] * jsCos(th) + u[0] * jsSin(th), s[1] * jsCos(th) + u[1] * jsSin(th), s[2] * jsCos(th) + u[2] * jsSin(th)};
      nn.push_back(d);
      p.push_back({path[i][0] + d[0] * r, path[i][1] + d[1] * r, path[i][2] + d[2] * r});
    }
    rings.push_back({p, nn, path[i], t});
  }
  for (size_t i = 0; i + 1 < rings.size(); i++) {
    const R& A = rings[i];
    const R& B = rings[i + 1];
    for (int k = 0; k < n; k++) {
      const int k2 = (k + 1) % n;
      const V3 m{A.nn[k][0] + A.nn[k2][0], A.nn[k][1] + A.nn[k2][1], A.nn[k][2] + A.nn[k2][2]};
      const double ml = jsOr1(jsHypot({m[0], m[1], m[2]}));
      out.quad({{A.p[k], A.p[k2], B.p[k2], B.p[k]}}, V3{m[0] / ml, m[1] / ml, m[2] / ml}, UVQ_, c, 0);
    }
  }
  if (!caps) return;
  for (int ci = 0; ci < 2; ci++) {
    const R& Rg = ci == 0 ? rings.front() : rings.back();
    const double sg = ci == 0 ? -1 : 1;
    const V3 nrm{Rg.t[0] * sg, Rg.t[1] * sg, Rg.t[2] * sg};
    for (int k = 0; k < n; k++) {
      const int k2 = (k + 1) % n;
      out.quad({{Rg.c, Rg.p[k], Rg.p[k2], Rg.c}}, nrm, UVQ_, c, 0);
    }
  }
}

// figurativeWest.ts:23 — the stand-ins, per work
inline const bool STAND_IN_ALL = true;
inline const Rgb BRONZE = hex("#4a3a28");  // :27
inline const Rgb PLINTH_STONE = hex("#a9a69d");  // :28

// figurativeWest.ts:32 — the highest ground sampled across a small box round the model's origin (the dalle)
inline const double SAMPLE_R = 2.5;
inline double dalle(const Fit& fit) {
  if (!fit.groundAt) return fit.grade.value_or(0);
  double m = fit.grade.value_or(0);
  const double PT[5][2] = {{0, 0}, {SAMPLE_R, 0}, {-SAMPLE_R, 0}, {0, SAMPLE_R}, {0, -SAMPLE_R}};
  for (const auto& p : PT) {
    const double v = fit.groundAt(p[0], p[1]);
    if (std::isfinite(v)) m = jsMax(m, v);
  }
  return m;
}
// figurativeWest.ts:41
inline void lifted(MeshBuilder& out, double dy, const std::function<void()>& draw) {
  const size_t from = out.positions.size();
  draw();
  for (size_t i = from; i < out.positions.size(); i += 3) out.positions[i + 1] += dy;
}

// figurativeWest.ts:48 — a body of revolution: profile [height above y0, radius] pairs, joined by prisms
inline void lathe(MeshBuilder& out, double cx, double cz, double y0, const Prof& prof, const Rgb& c, int sides = 14) {
  for (size_t i = 0; i + 1 < prof.size(); i++) {
    const double h0 = prof[i].first, r0 = prof[i].second, h1 = prof[i + 1].first, r1 = prof[i + 1].second;
    prism(out, cx, cz, y0 + h0, y0 + h1, jsMax(0.01, r0), sides, c, 0, jsMax(0.01, r1), i == 0 || i + 2 == prof.size());
  }
}
// figurativeWest.ts:55 — a plinth of one or two stone steps: half-sizes, height; returns its top
inline double plinth(MeshBuilder& out, double cx, double cz, double hx, double hz, double h, const Rgb& c = PLINTH_STONE) {
  block(out, cx - hx, cx + hx, cz - hz, cz + hz, 0, h * 0.4, shade(c, 0.9));
  block(out, cx - hx * 0.85, cx + hx * 0.85, cz - hz * 0.85, cz + hz * 0.85, h * 0.4, h, c);
  return h;
}

inline const Rgb PATINA = hex("#6a6f62");  // :72
inline const Rgb PALE_BLOCK = hex("#cdc3b2");  // :73
inline const double PLINTH_TAPER = 0.78;  // :75
// figurativeWest.ts:76 — a tall tapered plinth: three stacked blocks, narrowing upward; returns its top
inline double tallPlinth(MeshBuilder& out, double cx, double cz, double hx, double hz, double h, const Rgb& c = PALE_BLOCK) {
  const int n = 3;
  for (int i = 0; i < n; i++) {
    const double k = 1 - (1 - PLINTH_TAPER) * ((double)i / (n - 1));
    block(out, cx - hx * k, cx + hx * k, cz - hz * k, cz + hz * k, h * i / n, h * (i + 1) / n, shade(c, 1 - 0.03 * i));
  }
  return h;
}
// figurativeWest.ts:84 — a standing figure from stacked prisms
inline void standing(MeshBuilder& out, double cx, double cz, double y, double h, double w, bool head, const Rgb& c) {
  for (double s : {-1.0, 1.0}) lathe(out, cx + s * 0.12 * w, cz, y, {{0, 0.1 * w}, {0.2 * h, 0.075 * w}, {0.5 * h, 0.12 * w}, {0.52 * h, 0.1 * w}}, c, 8);
  lathe(out, cx, cz, y + 0.5 * h, {{0, 0.22 * w}, {0.15 * h, 0.2 * w}, {0.38 * h, 0.27 * w}, {0.44 * h, 0.14 * w}}, c, 10);
  if (head) lathe(out, cx, cz, y + 0.9 * h, {{0, 0.07 * w}, {0.04 * h, 0.1 * w}, {0.1 * h, 0.07 * w}, {0.1 * h, 0.001}}, c, 8);
}

// figurativeWest.ts:92 — Tindaro (Mitoraj): sold in 2025, site empty: TINDARO_PRESENT false draws nothing
inline const bool TINDARO_PRESENT = false;
inline const double TINDARO_H = 4.07, TINDARO_R = 1.3;
inline void tindaro(MeshBuilder& out, const Fit&) {
  if (!TINDARO_PRESENT) return;
  const double y = plinth(out, 0, 0, 1.3, 1.1, 0.5);
  if (!STAND_IN_ALL) return;
  lathe(out, 0, 0, y, {{0, 0.8}, {0.3 * TINDARO_H, TINDARO_R * 0.9}, {0.62 * TINDARO_H, TINDARO_R}, {0.9 * TINDARO_H, TINDARO_R * 0.65}, {TINDARO_H, 0.2}}, BRONZE);
}
// figurativeWest.ts:104 — Mitoraj's Ikaria
inline const double IKARIA_H = 3.6, IKARIA_PLINTH = 2.2;
inline void ikaria(MeshBuilder& out, const Fit&) {
  const double y = tallPlinth(out, 0, 0, 0.75, 0.7, IKARIA_PLINTH);
  standing(out, 0, 0, y, IKARIA_H, 1.05, false, PATINA);
  // figurativeWest.ts:109 — the wings: stepped slabs sweeping up and outward from the shoulders
  for (double s : {-1.0, 1.0}) for (int i = 0; i < 4; i++) {
    const double x0 = s * (0.3 + 0.38 * i), t = i / 3.0;
    block(out, jsMin(x0, x0 + s * 0.38), jsMax(x0, x0 + s * 0.38), -0.16, 0.16, y + IKARIA_H * (0.5 + 0.1 * t * 2.2 - 0.04 * i), y + IKARIA_H * (0.78 + 0.2 * t), shade(PATINA, 0.9));
  }
}
// figurativeWest.ts:118 — Mitoraj's Colosse / Icare
inline const double COLOSSE_H = 3.8, COLOSSE_PLINTH = 2.2;
inline void colosse(MeshBuilder& out, const Fit&) {
  const double y = tallPlinth(out, 0, 0, 0.8, 0.75, COLOSSE_PLINTH);
  standing(out, 0, 0, y, COLOSSE_H, 1.15, true, PATINA);
}
// figurativeWest.ts:126 — Emily Young's Les Quatre Tetes
inline const double HEAD_H = 1.3;
inline const Rgb HEAD_ROCK = hex("#a89a8a");
inline const Rgb HEAD_FACE = hex("#e8e4da");
inline void quatreTetes(MeshBuilder& out, const Fit&) {
  block(out, -0.6, 0.6, -0.5, 0.5, 0, 0.3, shade(PLINTH_STONE, 0.9));
  const double y = 0.3;
  for (double s : {-1.0, 1.0}) block(out, s * 0.28 - 0.2, s * 0.28 + 0.2, -0.22, 0.22, y + 0.15 * HEAD_H, y + 0.95 * HEAD_H, HEAD_ROCK);
  lathe(out, 0, 0, y, {{0, 0.3}, {0.25 * HEAD_H, 0.34}, {0.6 * HEAD_H, 0.3}, {0.92 * HEAD_H, 0.22}, {HEAD_H, 0.05}}, HEAD_FACE, 12);
}
// figurativeWest.ts:140 — Barelier's Le Telephone
inline const Rgb VERDIGRIS = hex("#5a7766");
inline const double TEL_FRAME_H = 3.0, TEL_FRAME_HX = 0.75, TEL_FRAME_HZ = 0.6, TEL_POST = 0.1;
inline void telephone(MeshBuilder& out, const Fit&) {
  block(out, -1.5, 1.5, -1.2, 1.2, 0, 0.45, hex("#4e4a46"));
  const double y = 0.45;
  block(out, -1.25, 1.25, -1.0, 1.0, y, y + 0.25, hex("#5d6a63"));
  const double y0 = y + 0.25;
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) {
    const double x = sx * TEL_FRAME_HX, z = sz * TEL_FRAME_HZ;
    block(out, x - TEL_POST, x + TEL_POST, z - TEL_POST, z + TEL_POST, y0, y0 + TEL_FRAME_H - 0.55, VERDIGRIS);
  }
  block(out, -TEL_FRAME_HX - 0.15, TEL_FRAME_HX + 0.15, -TEL_FRAME_HZ - 0.15, TEL_FRAME_HZ + 0.15, y0 + TEL_FRAME_H - 0.55, y0 + TEL_FRAME_H, shade(VERDIGRIS, 0.9));
  standing(out, 0, 0, y0 + 0.1, 1.8, 1.4, true, VERDIGRIS);
  block(out, -0.45, 0.45, -0.25, 0.25, y0 + 0.5, y0 + 1.0, shade(VERDIGRIS, 1.1));
}
// figurativeWest.ts:158 — Paul Flury's La Connaissance
inline const double CONN_H = 5.5, CONN_W = 0.5, CONN_T = 0.25;
inline const int CONN_BANDS = 9;
inline const Rgb CONN_RED = hex("#c4402e"), CONN_BLUE = hex("#3f7db8");
inline void connaissance(MeshBuilder& out, const Fit&) {
  block(out, -0.9, 0.9, -0.5, 0.5, 0, 0.12, shade(PLINTH_STONE, 0.9));
  const double SX[2] = {-1, 1};
  for (int i = 0; i < 2; i++) {
    const double sx = SX[i];
    for (int b = 0; b < CONN_BANDS; b++) {
      const double lean = sx * 0.08 * ((double)b / CONN_BANDS);
      const double x = sx * 0.45 - sx * lean * 2.2;
      block(out, x - CONN_W / 2, x + CONN_W / 2, -CONN_T / 2, CONN_T / 2, 0.12 + CONN_H * b / CONN_BANDS, 0.12 + CONN_H * (b + 1) / CONN_BANDS, (b + i) % 2 ? CONN_RED : CONN_BLUE);
    }
  }
}
// figurativeWest.ts:173 — alias of the telephone
inline void bronze(MeshBuilder& out, const Fit& fit) { telephone(out, fit); }

// figurativeWest.ts:177 — Fenosa's Le Beau Temps Pourchassant la Tempete
inline const double BEAU_H = 2.26, BEAU_W = 2.5, BEAU_D = 0.9;
inline void beauTemps(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(fit.hx, BEAU_W / 2 + 0.3), hz = jsMax(fit.hz, BEAU_D / 2 + 0.4);
  const double y = plinth(out, 0, 0, hx, hz, 0.6);
  // figurativeWest.ts:182 — a wave of five leaning masses, tallest at the left
  const double hs[5] = {1.0, 0.8, 0.5, 0.65, 0.35};
  for (int i = 0; i < 5; i++) {
    const double x0 = -BEAU_W / 2 + (BEAU_W / 5) * i;
    block(out, x0, x0 + BEAU_W / 5 * 1.1, -BEAU_D / 2 * (0.6 + 0.4 * hs[i]), BEAU_D / 2 * (0.6 + 0.4 * hs[i]), y, y + BEAU_H * hs[i], BRONZE);
  }
}
// figurativeWest.ts:190 — Etienne Pirot's L'Envol
inline const double ENVOL_H = 3.2;
inline void envol(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(fit.hx, 0.9), hz = jsMax(fit.hz, 0.9);
  const double y = plinth(out, 0, 0, hx, hz, 0.5);
  lathe(out, 0, 0, y, {{0, 0.5}, {0.4 * ENVOL_H, 0.3}, {ENVOL_H, 0.12}}, BRONZE, 8);
}
// figurativeWest.ts:199 — Laurence Rieti's mosaic Poire
inline const double POIRE_H = 2.6;
inline void poire(MeshBuilder& out, const Fit&) {
  const Rgb MOSAIC[5] = {hex("#c9b23a"), hex("#8fb04a"), hex("#d8c85a"), hex("#6f9a3e"), hex("#e0a63a")};
  const double y = plinth(out, 0, 0, 1.0, 1.0, 0.25);
  const Prof prof = {{0, 0.45}, {0.12, 0.8}, {0.3, 0.98}, {0.45, 0.9}, {0.6, 0.62}, {0.78, 0.4}, {0.92, 0.3}, {1, 0.12}};
  for (size_t i = 0; i + 1 < prof.size(); i++) {
    lathe(out, 0, 0, y, {{prof[i].first * POIRE_H, prof[i].second}, {prof[i + 1].first * POIRE_H, prof[i + 1].second}}, MOSAIC[i % 5], 14);
  }
  block(out, -0.04, 0.04, -0.04, 0.04, y + POIRE_H, y + POIRE_H + 0.3, hex("#4b3a22"));
}
// figurativeWest.ts:212 — Rieti's mosaic Serpent: a coiled tube along the ground
inline const double SERPENT_R = 0.28, SERPENT_L = 6.0;
inline const int SERPENT_BANDS = 8;
inline void serpent(MeshBuilder& out, const Fit&) {
  const Rgb MOSAIC[5] = {hex("#c9b23a"), hex("#8fb04a"), hex("#d8c85a"), hex("#6f9a3e"), hex("#e0a63a")};
  for (int b = 0; b < SERPENT_BANDS; b++) {
    std::vector<V3> pts;
    for (int i = 0; i <= 6; i++) {
      const double t = (b + i / 6.0) / SERPENT_BANDS;
      pts.push_back(V3{(t - 0.5) * SERPENT_L, SERPENT_R * (1 + 0.15 * jsSin(t * 20)), 1.0 * jsSin(t * M_PI * 2.4)});
    }
    sweptTube(out, pts, SERPENT_R, 8, MOSAIC[b % 5], true);
  }
}
// figurativeWest.ts:227 — wrap: lifted by the dalle
template <typename F> inline void wrap(MeshBuilder& out, const Fit& fit, F d) { lifted(out, dalle(fit), [&]() { d(out, fit); }); }
}  // namespace figwest_ts

// figurativeWest.ts:229-239
inline void defenseTindaro(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::tindaro); }
inline void defenseIkaria(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::ikaria); }
inline void defenseColosse(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::colosse); }
inline void defenseQuatreTetes(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::quatreTetes); }
inline void defenseTelephone(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::telephone); }
inline void defenseConnaissance(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::connaissance); }
inline void defenseBronzeVoyageur(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::bronze); }
inline void defenseBeauTemps(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::beauTemps); }
inline void defenseEnvol(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::envol); }
inline void defensePoire(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::poire); }
inline void defenseSerpent(MeshBuilder& out, const Fit& fit) { figwest_ts::wrap(out, fit, figwest_ts::serpent); }

}  // namespace geo
