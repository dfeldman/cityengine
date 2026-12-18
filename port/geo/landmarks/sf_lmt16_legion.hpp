// lmT16: sf/legion.ts legionPyramid and legionFountain (the water pushes go to MeshBuilder.water).
// Line-by-line; `// legion.ts:N` tags. Names live in geo::lmt16::legion_ts.
#pragma once
#include <cmath>
#include <string>
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt16 {
namespace legion_ts {

inline const Rgb STONE{0.88, 0.86, 0.80};  // legion.ts:30
inline const Rgb SHADE{0.74, 0.72, 0.67};

// legion.ts:170
inline void legionPyramid(MeshBuilder& out, const Fit& fit) {
  const double h = jsMax(2.4, jsMin(fit.hx, fit.hz)), y0 = 0.5, y1 = y0 + h * 0.75;
  box(out, 0, 0.25, 0, h + 0.3, 0.25, h + 0.3, STONE, surfaceTag("ashlar"));
  const double k[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (int i = 0; i < 4; i++) {
    const double ax = k[i][0], az = k[i][1], bx = k[(i + 1) % 4][0], bz = k[(i + 1) % 4][1];
    const double mx = (ax + bx) / 2, mz = (az + bz) / 2, L = jsHypot({mx, 0.75, mz});
    out.quad({{{ax * h, y0, az * h}, {bx * h, y0, bz * h}, {0, y1, 0}, {0, y1, 0}}}, {mx / L, 0.75 / L, mz / L}, {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, {0.55, 0.68, 0.72}, surfaceTag("glass"));
  }
}

// legion.ts:252
inline void cupolaLessDrum(MeshBuilder& out, double r, double h, double tag) {
  const int N = 20;
  for (int k = 0; k < N; k++) {
    const double a = ((k + 0.5) / N) * M_PI * 2, L = 2 * r * jsSin(M_PI / N);
    boxAlong(out, jsSin(a) * r * 0.97, h / 2, jsCos(a) * r * 0.97, L / 2 + 0.02, h / 2, 0.12, a, STONE, tag);
  }
  box(out, 0, h / 2, 0, r * 0.7, h / 2, r * 0.7, STONE, tag);
  for (int k = 0; k < N; k++) {
    const double a = ((k + 0.5) / N) * M_PI * 2, L = 2 * 1.85 * jsSin(M_PI / N);
    boxAlong(out, jsSin(a) * 1.8, h + 0.25, jsCos(a) * 1.8, L / 2 + 0.03, 0.25, 0.1, a, SHADE, tag);
  }
  box(out, 0, h + 0.05, 0, 1.3, 0.05, 1.3, SHADE, tag);
}

// legion.ts:188
inline void legionFountain(MeshBuilder& out, const Fit& fit) {
  const double stone = surfaceTag("ashlar");
  const double R = jsMax(5, jsMin(fit.hx, fit.hz) - 0.3);
  const size_t v0 = out.positions.size(), w0 = out.water.size();
  double lift = 0;
  if (fit.groundAt) for (int k = 0; k < 16; k++) {
    const double a = (k / 16.0) * M_PI * 2;
    lift = jsMax(jsMax(lift, fit.groundAt(jsSin(a) * (R + 0.6), jsCos(a) * (R + 0.6))), fit.groundAt(0, 0));
  }
  const int N = 40;
  for (int k = 0; k < N; k++) {
    const double a0 = (k / (double)N) * M_PI * 2, a1 = ((k + 1) / (double)N) * M_PI * 2;
    const double am = (a0 + a1) / 2, L = 2 * (R + 0.35) * jsSin(M_PI / N);
    boxAlong(out, jsSin(am) * (R + 0.3), 0.3, jsCos(am) * (R + 0.3), L / 2 + 0.02, 0.3, 0.3, am, STONE, stone);
  }
  cupolaLessDrum(out, 1.3, 0.75, stone);
  const double WATER_Y = 0.42;  // :197
  {  // :208-232 the water: the pool, the bowl and its sheets, the tall jets, the ring of arching jets and where they land
    std::vector<P2> pool, bowl;
    for (int k = 0; k < N; k++) { const double a = (k / (double)N) * M_PI * 2; pool.push_back({jsSin(a) * R, jsCos(a) * R}); }
    out.water.push_back(water::poolF(pool, WATER_Y, {0.2, 0.36, 0.4}));
    for (int k = 0; k < 20; k++) { const double a = (k / 20.0) * M_PI * 2; bowl.push_back({jsSin(a) * 1.75, jsCos(a) * 1.75}); }
    out.water.push_back(water::poolF(bowl, 1.22, {0.22, 0.38, 0.42}));
    for (int k = 0; k < 12; k++) {
      const double a0 = (k / 12.0) * M_PI * 2, a1 = ((k + 1) / 12.0) * M_PI * 2;
      out.water.push_back(water::sheetF({jsSin(a1) * 1.85, 1.24, jsCos(a1) * 1.85}, {jsSin(a0) * 1.85, 1.24, jsCos(a0) * 1.85}, 0.5, 1.24 - WATER_Y));
    }
    out.water.push_back(water::jetF({0, 1.3, 0}, {0, 8.5, 0}, 0.09, 0.55));
    out.water.push_back(water::jetF({0, 1.3, 0}, {0.25, 7.6, 0.15}, 0.06, 0.4));
    const int J = 12;
    for (int k = 0; k < J; k++) {
      const double a = (k / (double)J) * M_PI * 2;
      const double sx = jsSin(a), sz = jsCos(a), r0 = R - 0.2;
      out.water.push_back(water::jetF({sx * r0, 0.45, sz * r0}, {-sx * 2.6, 4.6, -sz * 2.6}, 0.035, 0.18));
      out.water.push_back(water::splashF({sx * (r0 - 2.5), WATER_Y + 0.01, sz * (r0 - 2.5)}, 0.55));
    }
    out.water.push_back(water::splashF({0, WATER_Y + 0.01, 0}, 2.6));
  }
  if (lift > 0.01) {
    for (size_t i = v0; i < out.positions.size(); i += 3) out.positions[i + 1] += lift;
    for (int k = 0; k < N; k++) {
      const double am = ((k + 0.5) / N) * M_PI * 2, L = 2 * (R + 0.35) * jsSin(M_PI / N);
      boxAlong(out, jsSin(am) * (R + 0.3), lift / 2 - 0.1, jsCos(am) * (R + 0.3), L / 2 + 0.02, lift / 2 + 0.1, 0.3, am, STONE, stone);
    }
    for (size_t i = w0; i < out.water.size(); i++) {  // :240
      water::Feature& f = out.water[i];
      if (f.kind == water::Feature::Pool) f.y += lift;
      else if (f.kind == water::Feature::Jet || f.kind == water::Feature::Splash) f.at[1] += lift;
      else { f.a[1] += lift; f.b[1] += lift; }
    }
    box(out, 0, lift + 0.05, 0, R * 0.72, 0.05, R * 0.72, {0.16, 0.24, 0.26}, 0);
  }
}

}  // namespace legion_ts

inline bool hasLegion2(const std::string& k) { return k == "legionPyramid" || k == "legionFountain"; }
inline bool buildLegion2(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "legionPyramid") legion_ts::legionPyramid(out, fit);
  else if (k == "legionFountain") legion_ts::legionFountain(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
