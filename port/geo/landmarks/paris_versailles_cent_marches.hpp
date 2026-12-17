// landmarks/paris/versailles/cent-marches.ts — the Escaliers des Cent-Marches: three raked runs, landings, aprons, walls with coping and balustrade.
// Complete line-by-line port; `// cent-marches.ts:N` tags. Names live in geo::cent_marches_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_lmt3_common.hpp"

namespace geo {
namespace cent_marches_ts {

inline const double ASH = surfaceTag("ashlar"), SETT = surfaceTag("setts");   // cent-marches.ts:18

// cent-marches.ts:20-44 CENT
struct Bal { double h, pier, pierW, baluster, balW, cope, copeT; };
struct CentT {
  int runs[3]; double landing, drop, len, width, wall, nose, apron; Bal bal; double wallUp;
  const char *stone, *tread, *riser, *sett, *core;
};
inline const CentT CENT = {{34, 30, 39}, 5.3, 12, 54.6, 18.4, 1.15, 0.04, 4, {0.95, 3.6, 0.5, 0.34, 0.16, 0.1, 0.16}, 0.35,
                           "#d9cdb0", "#cfc3a6", "#b3a78c", "#8a8478", "#a99d84"};

// cent-marches.ts:47 a quad with its outward normal worked out from the corners
inline void quadN(MeshBuilder& out, const V3& a, const V3& b, const V3& c, const V3& d, const Rgb& col, double tag) {
  const V3 u{b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v{d[0] - a[0], d[1] - a[1], d[2] - a[2]};
  V3 n{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  n = {n[0] / l, n[1] / l, n[2] / l};
  out.quad({{a, b, c, d}}, n, UVQ, col, tag);
}

// cent-marches.ts:56 a prism over x a..b, z z0..z1, bottom flat at yb, top raked from ya0 to ya1
inline void raked(MeshBuilder& out, double xa, double xb, double z0, double z1, double yb, double ya0, double ya1, const Rgb& col, double tag,
                  const Rgb* topCol = nullptr, double yb1 = NAN) {
  if (std::isnan(yb1)) yb1 = yb;
  quadN(out, {xa, ya0, z1}, {xb, ya1, z1}, {xb, ya1, z0}, {xa, ya0, z0}, topCol ? *topCol : col, tag);
  quadN(out, {xa, yb, z0}, {xb, yb1, z0}, {xb, ya1, z0}, {xa, ya0, z0}, col, tag);
  quadN(out, {xb, yb1, z1}, {xa, yb, z1}, {xa, ya0, z1}, {xb, ya1, z1}, col, tag);
  quadN(out, {xa, yb, z1}, {xa, yb, z0}, {xa, ya0, z0}, {xa, ya0, z1}, col, tag);
  quadN(out, {xb, yb1, z0}, {xb, yb1, z1}, {xb, ya1, z1}, {xb, ya1, z0}, col, tag);
}

struct Run { double xa, xb, ya, yb; int n; };

// cent-marches.ts:67
inline void versaillesCentMarches(MeshBuilder& out, const Fit& fit) {
  using lmt3::tblock;
  const CentT& C = CENT;
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); };
  const Rgb STONE = hex(C.stone), TREAD = hex(C.tread), RISER = hex(C.riser), SETTC = hex(C.sett), CORE = hex(C.core);
  const int nR = 3;
  int nSteps = 0;
  for (int i = 0; i < nR; i++) nSteps += C.runs[i];
  const int nLand = nR - 1;
  const double tread = (C.len - nLand * C.landing) / nSteps, rise = C.drop / nSteps;
  const double x0 = -C.len / 2, hw = C.width / 2;
  const double yb = g(x0, 0);
  auto lowest = [&](double xa, double xb, double za, double zb) -> double {
    double m = INFINITY;
    for (int i = 0; i <= 4; i++) for (int j = 0; j <= 2; j++) m = std::min(m, g(xa + ((xb - xa) * i) / 4, za + ((zb - za) * j) / 2));
    return m - 0.5;
  };
  std::vector<Run> runs;
  double x = x0; int step = 0;
  for (int r = 0; r < nR; r++) {
    const int n = C.runs[r];
    const double xe = x + n * tread;
    runs.push_back({x, xe, yb + step * rise, yb + (step + n) * rise, n});
    step += n; x = xe;
    if (r < nLand) x += C.landing;
  }
  auto yAt = [&](double px) -> double {
    if (px <= x0) return yb;
    for (size_t i = 0; i < runs.size(); i++) {
      const Run& R = runs[i];
      if (px <= R.xb) return R.ya + (R.yb - R.ya) * ((px - R.xa) / (R.xb - R.xa));
      const Run* nx = i + 1 < runs.size() ? &runs[i + 1] : nullptr;
      if (!nx || px < nx->xa) return R.yb;
    }
    return runs.back().yb;
  };
  const double yTop = yb + C.drop;

  // cent-marches.ts:97 the runs
  for (const Run& R : runs) {
    const double bot = lowest(R.xa, R.xb, -hw, hw);
    raked(out, R.xa, R.xb, -hw, hw, bot, R.ya, R.yb - rise, CORE, ASH);
    for (int i = 0; i < R.n; i++) {
      const double s0 = R.xa + i * tread, top = R.ya + (i + 1) * rise;
      tblock(out, s0 - C.nose, s0 + tread, -hw, hw, top - rise, top, i % 2 ? shade(TREAD, 0.97) : TREAD);
      tblock(out, s0 - C.nose - 0.01, s0 - C.nose + 0.02, -hw, hw, top - rise, top, RISER);
    }
  }
  // cent-marches.ts:108 landings and aprons
  std::vector<std::array<double, 3>> slabs;
  for (int i = 0; i < nLand; i++) slabs.push_back({runs[i].xb, runs[i + 1].xa, runs[i].yb});
  slabs.push_back({x0 - C.apron, x0, yb});
  slabs.push_back({runs.back().xb, runs.back().xb + C.apron, yTop});
  for (const auto& s : slabs) {
    const double a = s[0], b = s[1], y = s[2];
    const double bot = lowest(a, b, -hw, hw);
    tblock(out, a, b, -hw, hw, bot - 0.07, y - 0.06, shade(STONE, 0.8), ASH);
    tblock(out, a, b, -hw, hw, y - 0.02, y + 0.05, SETTC, SETT);
  }
  // cent-marches.ts:118 the walls each side
  std::vector<std::array<double, 2>> spans;
  spans.push_back({x0 - C.apron, x0});
  for (size_t i = 0; i < runs.size(); i++) { spans.push_back({runs[i].xa, runs[i].xb}); if ((int)i < nLand) spans.push_back({runs[i].xb, runs[i + 1].xa}); }
  spans.push_back({runs.back().xb, runs.back().xb + C.apron});
  const Bal& B = C.bal;
  for (const double sz : {-1.0, 1.0}) {
    const double za = sz * hw, zb = sz * (hw + C.wall), z0 = std::min(za, zb), z1 = std::max(za, zb), zc = (za + zb) / 2;
    for (const auto& sp : spans) {
      const double a = sp[0], b = sp[1];
      const double ya = yAt(a) + C.wallUp, ybb = yAt(b) + C.wallUp, bot = lowest(a, b, z0, z1);
      raked(out, a, b, z0, z1, bot, ya, ybb, STONE, ASH);
      const Rgb copeC = shade(STONE, 1.05);
      raked(out, a, b, z0 - B.cope, z1 + B.cope, ya, ya + B.copeT, ybb + B.copeT, copeC, ASH);
      const double len = b - a;
      const int nb = (int)jsMax(1, jsRound(len / B.pier));
      for (int k = 0; k <= nb; k++) {
        const double px = a + (len * k) / nb, py = ya + (ybb - ya) * ((double)k / nb);
        tblock(out, px - B.pierW / 2, px + B.pierW / 2, zc - B.pierW / 2, zc + B.pierW / 2, py + B.copeT, py + B.copeT + B.h + 0.15, STONE, ASH);
      }
      const int m = (int)jsMax(1, std::floor(len / B.baluster));
      for (int k = 0; k < m; k++) {
        const double t = (k + 0.5) / m, px = a + len * t, py = ya + (ybb - ya) * t;
        const double near = std::fabs(std::fmod((px - a) / (len / nb), 1.0));
        if (near < B.pierW / (len / nb) * 0.6 || near > 1 - B.pierW / (len / nb) * 0.6) continue;
        tblock(out, px - B.balW / 2, px + B.balW / 2, zc - B.balW / 2, zc + B.balW / 2, py + B.copeT, py + B.copeT + B.h * 0.82, shade(STONE, 1.04));
      }
      raked(out, a, b, zc - B.pierW * 0.3, zc + B.pierW * 0.3, ya + B.copeT + B.h * 0.82, ya + B.copeT + B.h, ybb + B.copeT + B.h, STONE, ASH, nullptr,
            ybb + B.copeT + B.h * 0.82);
    }
  }
}

}  // namespace cent_marches_ts

// cent-marches.ts:147-148
inline void versaillesCentMarches(MeshBuilder& out, const Fit& fit) { cent_marches_ts::versaillesCentMarches(out, fit); }
inline void versaillesCentMarchesEst(MeshBuilder& out, const Fit& fit) { cent_marches_ts::versaillesCentMarches(out, fit); }

}  // namespace geo
