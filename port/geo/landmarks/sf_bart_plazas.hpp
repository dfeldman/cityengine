// landmarks/sf/bart-plazas.ts — the open BART plazas on Mission Street: the round brick plaza with its well (24th SW) and the
// oblong well (24th NE, 16th NE and SW). Line-by-line; `// bart-plazas.ts:N` tags.
#pragma once
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_bart_plazas_ts {  // file-local TS names (bart-plazas.ts)
constexpr Rgb BRICK{0.6, 0.3, 0.24}, WALL{0.72, 0.68, 0.62}, RAIL{0.3, 0.32, 0.34}, PIT{0.16, 0.15, 0.15},
    TREAD{0.36, 0.35, 0.33}, PLANT{0.26, 0.42, 0.22};

// :26 disc(out, r, y, c, tag, n)
inline void disc(MeshBuilder& out, double r, double y, const Rgb& c, double tag, int n = 32) {
  for (int i = 0; i < n; i++) {
    const double a0 = (i / (double)n) * M_PI * 2;
    const double a1 = ((i + 1) / (double)n) * M_PI * 2;
    out.quad({V3{0, y, 0}, V3{jsCos(a1) * r, y, jsSin(a1) * r}, V3{jsCos(a0) * r, y, jsSin(a0) * r}, V3{0, y, 0}},
             V3{0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, c, tag);
  }
}

// :34 bartPlazaRound(out, fit) — the round plaza (24th St, south-west corner): brick disc, the circular well, the stair across it
inline void bartPlazaRound(MeshBuilder& out, const Fit& fit) {
  const double R = jsMax(10, jsMin(fit.hx, fit.hz));  // :35
  const double W = R * 0.52;  // :36
  const double brick = surfaceTag("brick"), conc = surfaceTag("concrete");  // :37
  disc(out, R, 0.04, BRICK, brick);  // :38
  // the planted ledge, then the dark well floor, inside the parapet
  // (each layer 8 cm over the last: 2 cm apart they shimmered against each other at a distance)
  disc(out, W, 0.12, PLANT, 0);  // :41
  disc(out, W * 0.82, 0.2, PIT, 0);  // :42
  // the stair and the escalators, descending south across the well: treads as pale bars on the dark floor
  for (int k = 0; k < 16; k++) {  // :44
    const double z = W * 0.75 - k * (W * 1.5) / 16;  // :45
    box(out, -W * 0.15, 0.24, z, W * 0.32, 0.01, 0.12, TREAD, conc);  // :46
  }
  for (double x : {W * 0.3, W * 0.45}) box(out, x, 0.26, 0, 0.35, 0.01, W * 0.75, Rgb{0.5, 0.5, 0.52}, surfaceTag("metal"));  // :48
  // the parapet round the well, and the rail on it
  const int n = 28;  // :50
  for (int i = 0; i < n; i++) {  // :51
    const double a0 = (i / (double)n) * M_PI * 2;  // :52
    const double a1 = ((i + 1) / (double)n) * M_PI * 2;
    auto p = [](double a, double r, double y) -> V3 { return V3{jsCos(a) * r, y, jsSin(a) * r}; };  // :53
    const double am = (a0 + a1) / 2;  // :54
    box(out, jsCos(am) * W, 0.45, jsSin(am) * W, (W * M_PI) / n + 0.05, 0.45, 0.2, WALL, conc);  // :55
    strut(out, p(a0, W, 1.05), p(a1, W, 1.05), 0.05, 0.05, RAIL);  // :56
    if (i % 2 == 0) strut(out, p(a0, W, 0.9), p(a0, W, 1.05), 0.03, 0.03, RAIL);  // :57
  }
  // the station sign on its pylon at the plaza's edge
  prism(out, R * 0.75, -R * 0.4, 0, 3.2, 0.12, 6, RAIL);  // :60
  box(out, R * 0.75, 3.0, -R * 0.4, 0.5, 0.35, 0.06, Rgb{0.15, 0.35, 0.65}, 0);  // :61
}

// :65 bartPlazaLong(out, fit) — the oblong well: a brick plaza with a long open stair down its middle
inline void bartPlazaLong(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(8, fit.hx);  // :66
  const double hz = jsMax(6, fit.hz);
  const double brick = surfaceTag("brick"), conc = surfaceTag("concrete");  // :67
  box(out, 0, 0.04, 0, hx, 0.04, hz, BRICK, brick);  // :68
  const double wx = hx * 0.55, wz = hz * 0.4;  // :69
  // (a box has a floor as well as a lid: each layer's bottom 6 cm clear of the lid below)
  box(out, 0, 0.16, 0, wx + 0.6, 0.02, wz + 0.6, PLANT, 0);  // :71
  box(out, 0, 0.26, 0, wx, 0.02, wz, PIT, 0);  // :72
  for (int k = 0; k < 18; k++) box(out, -wx + (k + 0.5) * (2 * wx) / 18, 0.34, 0, 0.12, 0.01, wz * 0.6, TREAD, conc);  // :73
  for (double s : {-1.0, 1.0}) {  // :74
    box(out, 0, 0.45, s * (wz + 0.7), wx + 0.8, 0.45, 0.15, WALL, conc);  // :75
    strut(out, V3{-wx - 0.8, 1.05, s * (wz + 0.7)}, V3{wx + 0.8, 1.05, s * (wz + 0.7)}, 0.05, 0.05, RAIL);  // :76
    box(out, s * (wx + 0.7), 0.45, 0, 0.15, 0.45, wz + 0.8, WALL, conc);  // :77
  }
  prism(out, hx * 0.8, hz * 0.8, 0, 3.2, 0.12, 6, RAIL);  // :79
  box(out, hx * 0.8, 3.0, hz * 0.8, 0.5, 0.35, 0.06, Rgb{0.15, 0.35, 0.65}, 0);  // :80
}

// :84 BART_PLAZAS — one name per plaza (a builder named by several entries reads as a dead duplicate to the audits)
struct Row { std::string key; bool round; };  // round: bartPlazaRound, else bartPlazaLong
inline const std::vector<Row>& rows() {
  static const std::vector<Row> R = {
    {"bartPlaza24thSW", true}, {"bartPlaza24thNE", false}, {"bartPlaza16thNE", false}, {"bartPlaza16thSW", false},
  };
  return R;
}

inline bool has(const std::string& key) {
  for (const Row& r : rows()) if (r.key == key) return true;
  return false;
}

// Builds one BART plaza by its BART_PLAZAS key; false when the key is not in BART_PLAZAS.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  for (const Row& r : rows()) {
    if (r.key != key) continue;
    if (r.round) bartPlazaRound(out, fit);
    else bartPlazaLong(out, fit);
    return true;
  }
  return false;
}

}  // namespace sf_bart_plazas_ts
}  // namespace geo
