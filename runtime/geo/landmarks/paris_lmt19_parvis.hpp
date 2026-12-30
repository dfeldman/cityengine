// lmT19: paris/defense-famous/parvis.ts fontaineAgam, bassinTakis, parvisPaving, parvisSlab. Line-by-line; file-local names in geo::lmt19::parvis_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt19 {
namespace parvis_ts {
// parvis.ts:8
constexpr double FIXED0 = 0;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
constexpr double RIM_H = 0.45, RIM_W = 0.6, WATER_Y = 0.32;
inline const Rgb STONE = {0.78, 0.76, 0.72};

// parvis.ts:20 the dalle under a pool
inline double dalle(const Fit& fit) {
  if (!fit.groundAt) return fit.grade ? *fit.grade : 0;
  double m = fit.grade ? *fit.grade : 0;
  const double pts[7][2] = {{0, 0}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}, {fit.hx, -fit.hz}, {-fit.hx, -fit.hz}, {0, fit.hz}, {0, -fit.hz}};
  for (const auto& p : pts) {
    const double v = fit.groundAt(p[0] * 0.9, p[1] * 0.9);
    if (std::isfinite(v)) m = jsMax(m, v);
  }
  return m;
}
// parvis.ts:34 a builder drawn at the dalle's height
template <class F> inline void lifted(MeshBuilder& out, double dy, F draw) {
  const size_t from = out.positions.size();
  draw();
  for (size_t i = from; i < out.positions.size(); i += 3) out.positions[i + 1] += dy;
}
// parvis.ts:41
inline void pool(MeshBuilder& out, double hx, double hz, const Rgb& water) {
  const double rows[4][4] = {{-hx, hx, -hz, -hz + RIM_W}, {-hx, hx, hz - RIM_W, hz}, {-hx, -hx + RIM_W, -hz, hz}, {hx - RIM_W, hx, -hz, hz}};
  for (const auto& r : rows) block(out, r[0], r[1], r[2], r[3], 0, RIM_H, STONE);
  const double y = WATER_Y;
  out.quad({{{-hx, y, hz}, {hx, y, hz}, {hx, y, -hz}, {-hx, y, -hz}}}, {0, 1, 0}, UV, water, FIXED0);
}
// parvis.ts:49
inline const Rgb AGAM_BANDS[8] = {{0.85, 0.2, 0.2}, {0.95, 0.55, 0.15}, {0.95, 0.85, 0.2}, {0.3, 0.7, 0.35}, {0.2, 0.45, 0.8}, {0.45, 0.3, 0.7}, {0.95, 0.95, 0.95}, {0.1, 0.1, 0.12}};
constexpr double AGAM_STRIPE = 1.6, AGAM_JET_STEP = 4.2;
constexpr int AGAM_JET_ROWS = 3;
// parvis.ts:63
inline void agam(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx - 0.2;
  const double hz = fit.hz - 0.2;
  pool(out, hx, hz, {0.35, 0.55, 0.7});
  const double y = WATER_Y + 0.02;
  int k = 0;
  for (double x = -hx + RIM_W; x < hx - RIM_W; x += AGAM_STRIPE, k++) {
    const double x1 = jsMin(x + AGAM_STRIPE * 0.92, hx - RIM_W);
    const double add[3] = {0.12, 0.25, 0.36};
    Rgb c;
    for (int i = 0; i < 3; i++) c[i] = AGAM_BANDS[k % 8][i] * 0.4 + add[i];
    out.quad({{{x, y, hz - RIM_W}, {x1, y, hz - RIM_W}, {x1, y, -hz + RIM_W}, {x, y, -hz + RIM_W}}}, {0, 1, 0}, UV, c, FIXED0);
  }
  const Rgb foam = {0.95, 0.97, 1};
  for (int r = 0; r < AGAM_JET_ROWS; r++) {
    const double z = -hz * 0.55 + (r * hz * 1.1) / (AGAM_JET_ROWS - 1);
    int i = 0;
    for (double x = -hx + 3; x < hx - 3; x += AGAM_JET_STEP, i++) {
      const double h = 1.2 + 2.6 * (0.5 + 0.5 * jsSin(i * 0.9 + r * 1.3));
      prism(out, x, z, y, y + h, 0.14, 5, foam, FIXED0, 0.05);
    }
  }
}
// parvis.ts:96
constexpr int TAKIS_COLS = 7, TAKIS_ROWS = 7;
inline const Rgb TAKIS_LAMPS[5] = {{1, 0.25, 0.15}, {1, 0.8, 0.2}, {0.25, 0.5, 1}, {0.3, 0.95, 0.4}, {1, 0.5, 0.1}};
inline void takis(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx - 0.2;
  const double hz = fit.hz - 0.2;
  pool(out, hx, hz, {0.16, 0.24, 0.3});
  const Rgb steel = {0.35, 0.37, 0.4};
  int n = 0;
  for (int i = 0; i < TAKIS_COLS; i++) for (int j = 0; j < TAKIS_ROWS; j++, n++) {
    const double jx = jsSin(n * 12.9898) * 0.35;
    const double jz = jsSin(n * 78.233) * 0.35;
    const double x = -hx + RIM_W + (hx * 2 - 2 * RIM_W) * ((i + 0.5 + jx) / TAKIS_COLS);
    const double z = -hz + RIM_W + (hz * 2 - 2 * RIM_W) * ((j + 0.5 + jz) / TAKIS_ROWS);
    const double h = 3 + 6 * (0.5 + 0.5 * jsSin(n * 2.31));
    prism(out, x, z, WATER_Y, WATER_Y + h, 0.07, 5, steel, FIXED0, 0.05);
    const double top = WATER_Y + h;
    box(out, x, top + 0.25, z, 0.22, 0.03, 0.03, steel, FIXED0);
    box(out, x - 0.2, top + 0.25, z, 0.11, 0.11, 0.11, TAKIS_LAMPS[n % 5], EMIT);
    box(out, x + 0.2, top + 0.25, z, 0.11, 0.11, 0.11, TAKIS_LAMPS[(n * 3 + 1) % 5], EMIT);
  }
}
// parvis.ts:131
constexpr double PAVE_LIFT = 0.08, PAVE_STEP = 4, PAVE_GRID_X = 12, PAVE_GRID_Z = 12, PAVE_JOINT_W = 0.45, PAVE_STRIP_W = 3.2, PAVE_BAND_EVERY = 72, PAVE_BAND_W = 5;
constexpr double PAVE_WALK_FROM_X = 40, PAVE_WALK_HALF = 11, PAVE_EAST = -1, PAVE_MAX_RISE = 0.6;
inline const Rgb PAVE_JOINT = {0.6, 0.52, 0.5}, PAVE_STRIP = {0.6, 0.46, 0.44}, PAVE_BAND = {0.64, 0.53, 0.51};
inline const double PAVE_STRIPS_Z[4] = {-26, -9, 9, 26};
// parvis.ts:153
inline const std::vector<std::vector<double>>& PAVE_LAWNS() { static const std::vector<std::vector<double>> v = {
  {139.1, 31.0, 110.9, 31.0, 111.5, -17.3, 115.2, -17.2, 115.1, -0.8, 115.1, 10.3, 115.0, 16.9, 133.3, 17.0, 133.5, -17.0, 140.5, -16.9},
  {34.6, 36.8, 33.3, 38.6, 31.9, 39.7, 30.3, 40.3, 15.0, 40.4, 10.8, 40.4, 8.6, 40.0, 6.6, 38.7, 5.6, 37.1, 5.1, 35.0, 5.1, 19.5, 5.0, 5.4, 4.9, -18.9, 5.1, -20.6, 6.6, -22.8, 9.1, -24.4, 29.2, -24.7, 30.8, -24.2, 32.5, -23.1, 33.9, -21.3, 34.4, -19.5, 35.0, 34.7},
  {-357.6, -14.2, -360.4, -14.2, -360.4, -17.7, -357.6, -17.7},
  {-349.0, -14.2, -355.1, -14.2, -355.1, -17.7, -349.0, -17.7},
  {-343.5, -14.1, -347.1, -14.2, -347.1, -17.7, -343.5, -17.6},
  {-335.8, -14.1, -339.4, -14.1, -339.3, -17.6, -335.8, -17.6},
  {-349.2, -6.4, -355.2, -6.5, -355.2, -10.2, -349.1, -10.1},
  {-343.6, -6.4, -347.2, -6.4, -347.1, -10.1, -343.6, -10.1},
  {-335.9, -6.3, -339.4, -6.3, -339.4, -10.0, -335.9, -10.0},
  {-447.4, -7.2, -451.9, -7.3, -456.3, -8.2, -463.5, -7.4, -463.5, -11.1, -447.4, -11.0},
  {-393.0, -6.8, -396.9, -6.8, -401.1, -7.6, -406.3, -6.9, -410.6, -7.8, -415.4, -7.0, -419.8, -7.9, -425.1, -7.1, -429.5, -7.9, -434.1, -7.1, -438.5, -7.9, -442.8, -7.2, -442.8, -10.9, -392.9, -10.5},
  {-357.6, -6.5, -361.1, -6.5, -365.1, -7.4, -370.1, -6.6, -374.5, -7.3, -379.6, -6.7, -384.1, -7.3, -388.0, -6.7, -387.9, -10.4, -357.6, -10.2}}; return v; }
// parvis.ts:170
inline bool onLawn(double x, double z) {
  for (const auto& r : PAVE_LAWNS()) {
    bool inside = false;
    for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) {
      const double xi = r[i], zi = r[i + 1], xj = r[j], zj = r[j + 1];
      if ((zi > z) != (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) inside = !inside;
    }
    if (inside) return true;
  }
  return false;
}
// parvis.ts:180
inline void paving(MeshBuilder& out, const Fit& fit) {
  auto y = [&](double x, double z) -> double {
    const double v = fit.groundAt ? fit.groundAt(x, z) : NAN;
    return (std::isfinite(v) ? v : (fit.grade ? *fit.grade : 0)) + PAVE_LIFT;
  };
  auto half = [&](double x) -> double { return PAVE_EAST * x > PAVE_WALK_FROM_X ? jsMin(PAVE_WALK_HALF, fit.hz) : fit.hz; };
  auto piece = [&](const double (&p)[4][2], const Rgb& c) {
    if (onLawn((p[0][0] + p[2][0]) / 2, (p[0][1] + p[2][1]) / 2)) return;
    double ys[4];
    for (int i = 0; i < 4; i++) ys[i] = y(p[i][0], p[i][1]);
    double mx = -INFINITY, mn = INFINITY;
    for (double v : ys) { mx = jsMax(mx, v); mn = jsMin(mn, v); }
    if (mx - mn > PAVE_MAX_RISE) return;
    out.quad({{{p[0][0], ys[0], p[0][1]}, {p[1][0], ys[1], p[1][1]}, {p[2][0], ys[2], p[2][1]}, {p[3][0], ys[3], p[3][1]}}}, {0, 1, 0}, UV, c, FIXED0);
  };
  auto alongX = [&](double z0, double z1, const Rgb& c) {
    for (double x = -fit.hx; x < fit.hx; x += PAVE_STEP) {
      const double x1 = jsMin(x + PAVE_STEP, fit.hx);
      if (jsMax(std::fabs(z0), std::fabs(z1)) > half(x)) continue;
      const double p[4][2] = {{x, z1}, {x1, z1}, {x1, z0}, {x, z0}};
      piece(p, c);
    }
  };
  auto alongZ = [&](double x0, double x1, const Rgb& c) {
    const double h = half(x0);
    for (double z = -h; z < h; z += PAVE_STEP) {
      const double z1 = jsMin(z + PAVE_STEP, h);
      const double p[4][2] = {{x0, z1}, {x1, z1}, {x1, z}, {x0, z}};
      piece(p, c);
    }
  };
  for (double z = -fit.hz + PAVE_GRID_Z; z < fit.hz; z += PAVE_GRID_Z) alongX(z - PAVE_JOINT_W / 2, z + PAVE_JOINT_W / 2, PAVE_JOINT);
  for (double x = -fit.hx + PAVE_GRID_X; x < fit.hx; x += PAVE_GRID_X) {
    const bool band = std::fmod(jsRound((x + fit.hx) / PAVE_GRID_X), jsRound(PAVE_BAND_EVERY / PAVE_GRID_X)) == 0;
    const double w = band ? PAVE_BAND_W : PAVE_JOINT_W;
    alongZ(x - w / 2, x + w / 2, band ? PAVE_BAND : PAVE_JOINT);
  }
  for (double z : PAVE_STRIPS_Z) if (std::fabs(z) < fit.hz) alongX(z - PAVE_STRIP_W / 2, z + PAVE_STRIP_W / 2, PAVE_STRIP);
}
// parvis.ts:232
constexpr double SLAB_STEP = 3, SLAB_LIFT = 0.25, SLAB_SAMPLE = 10, SLAB_PCT = 0.9, SLAB_MAX_SLOPE = 0.015, SLAB_GRID = 18, SLAB_JOINT_W = 0.5, SLAB_TONE = 0.03;
inline const Rgb SLAB_STONE = {0.4, 0.37, 0.34}, SLAB_JOINT = {0.3, 0.27, 0.25};
inline void slab(MeshBuilder& out, const Fit& fit) {
  struct Pt { double x, z, v; };
  std::vector<Pt> pts;
  for (double x = -fit.hx; x <= fit.hx; x += SLAB_SAMPLE) for (double z = -fit.hz; z <= fit.hz; z += SLAB_SAMPLE) {
    const double v = fit.groundAt ? fit.groundAt(x, z) : NAN;
    if (std::isfinite(v)) pts.push_back({x, z, v});
  }
  double a = 0, b = 0, c0 = fit.grade ? *fit.grade : 0;
  if (pts.size() > 10) {
    double sxx = 0, szz = 0, sxz = 0, sx = 0, sz = 0, sy = 0, sxy = 0, szy = 0;
    for (const Pt& q : pts) { sxx += q.x * q.x; szz += q.z * q.z; sxz += q.x * q.z; sx += q.x; sz += q.z; sy += q.v; sxy += q.x * q.v; szy += q.z * q.v; }
    const double n = (double)pts.size(), mx = sx / n, mz = sz / n, my = sy / n;
    const double cxx = sxx / n - mx * mx, czz = szz / n - mz * mz, cxz = sxz / n - mx * mz, cxy = sxy / n - mx * my, czy = szy / n - mz * my;
    double det = cxx * czz - cxz * cxz;
    if (det == 0 || std::isnan(det)) det = 1;
    a = (cxy * czz - czy * cxz) / det; b = (czy * cxx - cxy * cxz) / det; c0 = my - a * mx - b * mz;
    a = jsMax(-SLAB_MAX_SLOPE, jsMin(SLAB_MAX_SLOPE, a)); b = jsMax(-SLAB_MAX_SLOPE, jsMin(SLAB_MAX_SLOPE, b)); c0 = my - a * mx - b * mz;
    std::vector<double> res;
    for (const Pt& q : pts) res.push_back(q.v - (a * q.x + b * q.z + c0));
    std::sort(res.begin(), res.end());
    c0 += res[(size_t)jsMin((double)(res.size() - 1), std::floor(res.size() * SLAB_PCT))];
  }
  auto y = [&](double x, double z) -> double { const double v = fit.groundAt ? fit.groundAt(x, z) : NAN; return (std::isfinite(v) ? v : a * x + b * z + c0) + SLAB_LIFT; };
  auto quad = [&](double x0, double z0, double x1, double z1, const Rgb& c, double dy = 0) {
    const double p[4][2] = {{x0, z1}, {x1, z1}, {x1, z0}, {x0, z0}};
    double ys[4];
    for (int i = 0; i < 4; i++) ys[i] = y(p[i][0], p[i][1]) + dy;
    out.quad({{{p[0][0], ys[0], p[0][1]}, {p[1][0], ys[1], p[1][1]}, {p[2][0], ys[2], p[2][1]}, {p[3][0], ys[3], p[3][1]}}}, {0, 1, 0}, UV, c, FIXED0);
  };
  for (double x = -fit.hx; x < fit.hx; x += SLAB_STEP) for (double z = -fit.hz; z < fit.hz; z += SLAB_STEP) {
    const double t = 1 + (jsSin(x * 0.37 + z * 0.71) * 0.5) * SLAB_TONE * 2;
    quad(x, z, jsMin(x + SLAB_STEP, fit.hx), jsMin(z + SLAB_STEP, fit.hz), {SLAB_STONE[0] * t, SLAB_STONE[1] * t, SLAB_STONE[2] * t});
  }
  auto lines = [&](bool alongx) {
    const double span = alongx ? fit.hz : fit.hx, run = alongx ? fit.hx : fit.hz;
    double k = -span + SLAB_GRID;
    int n = 1;
    for (; k < span; k += SLAB_GRID, n++) {
      const bool band = n % (int)jsRound(PAVE_BAND_EVERY / SLAB_GRID) == 0;
      const double w = band ? PAVE_BAND_W : SLAB_JOINT_W;
      const Rgb& c = band ? PAVE_BAND : SLAB_JOINT;
      for (double u = -run; u < run; u += SLAB_STEP) {
        const double u1 = jsMin(u + SLAB_STEP, run);
        if (alongx) quad(u, k - w / 2, u1, k + w / 2, c, 0.02);
        else quad(k - w / 2, u, k + w / 2, u1, c, 0.02);
      }
    }
  };
  lines(true); lines(false);
}
}  // namespace parvis_ts

// parvis.ts:55
inline void fontaineAgam(MeshBuilder& out, const Fit& fit) { parvis_ts::lifted(out, parvis_ts::dalle(fit), [&]() { parvis_ts::agam(out, fit); }); }
// parvis.ts:104
inline void bassinTakis(MeshBuilder& out, const Fit& fit) { parvis_ts::lifted(out, parvis_ts::dalle(fit), [&]() { parvis_ts::takis(out, fit); }); }
// parvis.ts:178
inline void parvisPaving(MeshBuilder& out, const Fit& fit) { parvis_ts::paving(out, fit); }
// parvis.ts:239
inline void parvisSlab(MeshBuilder& out, const Fit& fit) { parvis_ts::slab(out, fit); }
}  // namespace lmt19
}  // namespace geo
