// lmT33: paris/vosges-garden.ts, synagogue-guimard.ts, synagogue-boulogne.ts, rivegauche/le-monde.ts. `// file.ts:N` tags. Names in geo::lmt29::misc1_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "paris_palaces_common.hpp"
#include "paris_lmt33_rg.hpp"

namespace geo {
namespace lmt29 {
namespace misc1_ts {
using geo::block; using geo::beam; using geo::hex; using geo::shade; using geo::pane; using geo::archedPane; using geo::roof;
constexpr double FIXED = 0;
inline const std::array<V2, 4> UVQ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
}  // namespace misc1_ts

// vosges-garden.ts:5
inline void vosgesGarden(MeshBuilder& out, const Fit&) {
  using namespace misc1_ts;
  const double g = 0.7;
  const double half = 55;
  const Rgb iron = hex("#1d1f21");
  const Rgb gilt = hex("#c9a646");
  const Rgb gravel = hex("#bdb095");
  const Rgb box_ = hex("#3f6433");
  const Rgb stoneC = hex("#e3ddd0");
  const Rgb marble = hex("#eeeae2");
  const Rgb water = hex("#6f8a96");
  MeshBuilder side;
  for (double x = -half; x <= half + 0.01; x += 2.5) {
    if (std::abs(x) < 3) continue;
    block(side, x - 0.04, x + 0.04, -half - 0.04, -half + 0.04, g, g + 2.1, iron);
    prism(side, x, -half, g + 2.1, g + 2.35, 0.07, 4, gilt, FIXED, 0.01);
  }
  for (double y : {g + 0.25, g + 1.9}) {
    block(side, -half, -3, -half - 0.03, -half + 0.03, y, y + 0.06, iron);
    block(side, 3, half, -half - 0.03, -half + 0.03, y, y + 0.06, iron);
  }
  for (double s : {-1.0, 1.0}) block(side, s * 3 - 0.18, s * 3 + 0.18, -half - 0.18, -half + 0.18, g, g + 2.8, stoneC);
  fourSides(out, side);
  block(out, -half, half, -half, -half + 5, g, g + 0.06, gravel);
  block(out, -half, half, half - 5, half, g, g + 0.06, gravel);
  block(out, -half, -half + 5, -half + 5, half - 5, g, g + 0.06, gravel);
  block(out, half - 5, half, -half + 5, half - 5, g, g + 0.06, gravel);
  block(out, -3, 3, -half + 5, half - 5, g, g + 0.06, gravel);
  block(out, -half + 5, half - 5, -3, 3, g, g + 0.06, gravel);
  block(out, -12, 12, -12, 12, g, g + 0.06, gravel);
  for (double sx : {-1.0, 1.0}) {
    for (double sz : {-1.0, 1.0}) {
      const double x0 = sx < 0 ? -half + 5 : 3;
      const double x1 = sx < 0 ? -3 : half - 5;
      const double z0 = sz < 0 ? -half + 5 : 3;
      const double z1 = sz < 0 ? -3 : half - 5;
      block(out, x0, x1, z0, z1, g, g + 0.08, hex("#4f7539"));
      const double edges[4][4] = {{x0, x1, z0, z0 + 0.6}, {x0, x1, z1 - 0.6, z1}, {x0, x0 + 0.6, z0, z1}, {x1 - 0.6, x1, z0, z1}};
      for (const auto& e : edges) block(out, e[0], e[1], e[2], e[3], g, g + 0.55, box_);
      const double fx = (x0 + x1) / 2;
      const double fz = (z0 + z1) / 2;
      prism(out, fx, fz, g, g + 0.6, 3.4, 20, stoneC);
      prism(out, fx, fz, g + 0.5, g + 0.62, 3.1, 20, water);
      prism(out, fx, fz, g + 0.6, g + 1.8, 0.35, 10, stoneC, FIXED, 0.25);
      prism(out, fx, fz, g + 1.8, g + 2.1, 0.3, 14, stoneC, FIXED, 1.4);
      prism(out, fx, fz, g + 2.1, g + 2.9, 0.2, 10, stoneC, FIXED, 0.15);
      prism(out, fx, fz, g + 2.9, g + 3.1, 0.15, 12, stoneC, FIXED, 0.8);
      prism(out, fx, fz, g + 3.1, g + 4.2, 0.08, 6, hex("#dfe8ec"), FIXED, 0.02);
    }
  }
  block(out, -3.4, 3.4, -2, 2, g, g + 0.5, stoneC);
  block(out, -2.6, 2.6, -1.3, 1.3, g + 0.5, g + 4.2, marble);
  block(out, -2.8, 2.8, -1.5, 1.5, g + 4.2, g + 4.5, marble);
  const double y = g + 4.5;
  block(out, -1.4, 1.2, -0.45, 0.45, y + 1.3, y + 2.3, marble);
  const double legs[4][2] = {{-1.15, -0.3}, {-1.15, 0.3}, {0.95, -0.3}, {0.95, 0.3}};
  for (const auto& l : legs) block(out, l[0] - 0.12, l[0] + 0.12, l[1] - 0.12, l[1] + 0.12, y, y + 1.4, marble);
  beam(out, {1.1, y + 2.1, 0}, {1.7, y + 3.0, 0}, 0.22, marble, 0.28);
  beam(out, {1.6, y + 3.0, 0}, {2.1, y + 2.7, 0}, 0.18, marble, 0.22);
  beam(out, {-1.4, y + 2.1, 0}, {-1.9, y + 1.1, 0}, 0.08, marble);
  prism(out, -0.1, 0, y + 2.3, y + 3.3, 0.32, 8, marble, FIXED, 0.26);
  prism(out, -0.1, 0, y + 3.3, y + 3.75, 0.2, 8, marble);
  box(out, -0.1, y + 3.8, 0, 0.32, 0.06, 0.32, marble, FIXED);
  beam(out, {0, y + 3.0, 0}, {0.8, y + 3.4, 0.3}, 0.07, marble);
}

// synagogue-guimard.ts:6
inline void synagogueGuimard(MeshBuilder& out, const Fit& fit) {
  using namespace misc1_ts;
  const Rgb stone = hex("#e9e1cf");
  const Rgb dark = hex("#2b2a28");
  const double hx = std::min(fit.hx, 7.0);
  const double hz = std::max(4.0, fit.hz);
  const double H = 21;
  const double sag = 1.3;
  auto zf = [&](double x) { return -hz + sag * (1 - std::pow(x / hx, 2)); };
  block(out, -hx, hx, -hz + sag, hz, 0, H, stone);
  roof(out, -hx, hx, -hz + sag, hz, H, 2.5, 1.5, 1.5, hex("#5b6066"));
  const int N = 16;
  for (int i = 0; i < N; i++) {
    const double x0 = -hx + (2 * hx * i) / N;
    const double x1 = x0 + (2 * hx) / N;
    const double z0 = zf(x0);
    const double z1 = zf(x1);
    const double tx = x1 - x0;
    const double tz = z1 - z0;
    const double l = jsHypot({tx, tz});
    out.quad({{V3{x1, 0, z1}, V3{x0, 0, z0}, V3{x0, H, z0}, V3{x1, H, z1}}}, {tz / l, 0, -tx / l}, UVQ, stone, FIXED);
  }
  for (int i = 0; i < N; i++) {
    const double x0 = -hx + (2 * hx * i) / N;
    const double x1 = x0 + (2 * hx) / N;
    block(out, x0, x1, zf((x0 + x1) / 2) - 0.25, zf((x0 + x1) / 2) + 0.3, H - 0.5, H, shade(stone, 1.05));
  }
  for (double s : {-1.0, 1.0}) {
    const double x = s * hx * 0.42;
    block(out, x - 0.7, x + 0.7, zf(x) - 0.9, zf(x) + 0.2, 0, H + 1.2, shade(stone, 1.06));
    prism(out, x, zf(x) - 0.35, H + 1.2, H + 2.4, 0.75, 12, shade(stone, 1.06), FIXED, 0.2);
  }
  for (int i = -6; i <= 6; i++) {
    const double x = (i / 6.0) * hx * 0.4;
    const double top = H + 2.4 * std::sqrt(std::max(0.0, 1 - std::pow(i / 6.5, 2)));
    block(out, x - hx * 0.034, x + hx * 0.034, zf(x) - 0.05, zf(x) + 0.6, H, top, stone);
  }
  for (int f = 1; f <= 4; f++) {
    const double y = 4.6 + (f - 1) * 3.9;
    const double hgt = f == 4 ? 3.6 : 2.7;
    pane(out, Face::mz, zf(0) - 0.02, 0, y, 2.2, hgt, dark);
    pane(out, Face::mz, zf(0) - 0.04, 0, y, 0.12, hgt, stone, 0.03);
    for (double s : {-1.0, 1.0}) {
      const double x = s * hx * 0.72;
      pane(out, Face::mz, zf(x) - 0.02, x, y + 0.3, 0.9, 2.2, dark);
    }
  }
  archedPane(out, zf(0) - 0.02, 0, 1.6, 2.4, 2.4, dark);
  for (double x : {-hx * 0.62, 0.0, hx * 0.62}) archedPane(out, zf(x) - 0.03, x, 0, 1.5, 3.1, dark);
  const double yc = H + 1.1;
  const double zc = zf(0) - 0.08;
  const double r = 0.55;
  auto tri = [&](double up) {
    std::array<V3, 3> v;
    for (int k = 0; k < 3; k++) {
      const double a = up * M_PI / 2 + (k * 2 * M_PI) / 3;
      v[k] = {jsCos(a) * r, yc + jsSin(a) * r, zc};
    }
    return v;
  };
  const auto t1 = tri(1);
  const auto t2 = tri(-1);
  out.quad({{t1[0], t1[1], t1[2], t1[2]}}, {0, 0, -1}, UVQ, hex("#3a4f78"), FIXED);
  out.quad({{t2[0], t2[1], t2[2], t2[2]}}, {0, 0, -1}, UVQ, hex("#3a4f78"), FIXED);
}

namespace misc1_ts {
// synagogue-boulogne.ts:7
constexpr double HOUSE_EAVES = 8.2, ANNEX_EAVES = 7.6, HALL_EAVES = 13.5, LANTERN_H = 3.2, GABLE_PITCH = 0.42, OVERHANG = 0.7, FENCE_H = 2.4, STAR_R = 0.9;
// :17
inline void sash(MeshBuilder& out, double plane, double t, double y0, double w, double h, const Rgb& glass) {
  archedPane(out, plane, t, y0, w, h, glass);
  const Rgb bar = hex("#8f8a7c");
  const double n = std::max(1.0, jsRound(w / 0.4));
  for (int k = 1; k < n + 1; k++) pane(out, Face::mz, plane - 0.02, t - w / 2 + (k * w) / (n + 1), y0, 0.04, h - w / 2, bar);
  for (double y = y0 + 0.45; y < y0 + h - w / 2; y += 0.45) pane(out, Face::mz, plane - 0.02, t, y, w, 0.04, bar);
}
// :87
inline void gabled(MeshBuilder& out, double x0, double x1, double z0, double z1, double eaves, const Rgb& brick, const Rgb& stone, const Rgb& tile) {
  const double w = (x1 - x0) / 2, c = (x0 + x1) / 2, rise = w * GABLE_PITCH * 2;
  block(out, x0, x1, z0, z1, 0, eaves, brick);
  roof(out, x0 - OVERHANG, x1 + OVERHANG, z0 - OVERHANG * 0.6, z1, eaves - OVERHANG * GABLE_PITCH * 2, rise + OVERHANG * GABLE_PITCH * 2, w + OVERHANG, 0, tile);
  auto tri = [&](double y0, double r, double h, double z, const Rgb& col) {
    out.quad({{V3{c + r, y0, z}, V3{c - r, y0, z}, V3{c, y0 + h, z}, V3{c, y0 + h, z}}}, {0, 0, -1}, UVQ, col, 0);
  };
  const double zg = z0 - OVERHANG * 0.6 - 0.02;
  tri(eaves - 0.25, w + 0.1, rise + 0.25, zg, stone);
  tri(eaves, w - 0.35, rise - 0.35 * GABLE_PITCH * 2, zg - 0.02, brick);
  block(out, x0, x1, zg, z0, eaves - 0.4, eaves, brick);
  block(out, x0 - 0.05, x1 + 0.05, z0 - 0.08, z1, eaves - 0.4, eaves - 0.1, stone);
}
// :98
inline void discC(MeshBuilder& out, double cx, double cy, double z, double r, const Rgb& col) {
  for (int k = 0; k < 16; k++) {
    const double a0 = (k * M_PI) / 8, a1 = ((k + 1) * M_PI) / 8;
    out.quad({{V3{cx, cy, z}, V3{cx + jsCos(a1) * r, cy + jsSin(a1) * r, z}, V3{cx + jsCos(a0) * r, cy + jsSin(a0) * r, z}, V3{cx, cy, z}}}, {0, 0, -1}, UVQ, col, 0);
  }
}
// :104
inline void star(MeshBuilder& out, double cx, double cy, double z, double r, const Rgb& col, double t) {
  for (double up : {1.0, -1.0}) {
    std::array<V3, 3> v;
    for (int k = 0; k < 3; k++) {
      const double a = up * M_PI / 2 + (k * 2 * M_PI) / 3;
      v[k] = {cx + jsCos(a) * r, cy + jsSin(a) * r, z};
    }
    for (int k = 0; k < 3; k++) {
      const V3 a = v[k], b = v[(k + 1) % 3];
      const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
      const double nx = (-(b[1] - a[1]) / l) * t, ny = ((b[0] - a[0]) / l) * t;
      out.quad({{V3{a[0] + nx, a[1] + ny, z}, V3{b[0] + nx, b[1] + ny, z}, V3{b[0] - nx, b[1] - ny, z}, V3{a[0] - nx, a[1] - ny, z}}}, {0, 0, -1}, UVQ, col, 0);
    }
  }
}
}  // namespace misc1_ts

// synagogue-boulogne.ts:25
inline void synagogueBoulogne(MeshBuilder& out, const Fit& fit) {
  using namespace misc1_ts;
  const Rgb brick = hex("#cdb98a"), stone = hex("#d9cfb6"), tile = hex("#5b4a40"), glass = hex("#2c3330"), steel = hex("#4d5863");
  const double hx = fit.hx, hz = fit.hz, zf = -hz;
  const double xm = -hx + 0.45 * 2 * hx;
  const double hz0 = zf + 0.38 * 2 * hz;
  block(out, -hx + 1.5, hx - 1.5, hz0, hz - 0.5, 0, HALL_EAVES, brick);
  block(out, -hx + 1.3, hx - 1.3, hz0 - 0.2, hz - 0.3, HALL_EAVES - 1.1, HALL_EAVES - 0.5, stone);
  roof(out, -hx + 1.5 - OVERHANG, hx - 1.5 + OVERHANG, hz0 - OVERHANG, hz - 0.5 + OVERHANG, HALL_EAVES, 2.6, (hx - 1.5) * 0.55, (hz - 0.5 - hz0) * 0.3, tile);
  const double lw = (hx - 1.5) * 0.45, lc = (hz0 + hz - 0.5) / 2, ld = (hz - 0.5 - hz0) * 0.22;
  block(out, -lw, lw, lc - ld, lc + ld, HALL_EAVES + 1.5, HALL_EAVES + 1.5 + LANTERN_H, brick);
  roof(out, -lw - 0.5, lw + 0.5, lc - ld - 0.5, lc + ld + 0.5, HALL_EAVES + 1.5 + LANTERN_H, 1.2, lw * 0.7, ld * 0.5, tile);
  for (int i = -2; i <= 2; i++) sash(out, lc - ld, i * lw * 0.38, HALL_EAVES + 2.2, 0.45, 1.5, glass);
  const double hw = 2 * hx - 3;
  for (int i = 0; i < 5; i++) {
    const double t = -hx + 1.5 + (i + 0.5) * hw / 5;
    sash(out, hz0, t, HALL_EAVES - 4.6, 1.0, 2.8, glass);
    sash(out, hz0, t, HALL_EAVES - 0.9 - 1.0, 0.5, 0.9, glass);
  }
  for (double t : {-hx + 1.5, hx - 1.5}) block(out, t - 0.8, t + 0.8, hz0 - 0.5, hz0 + 1, 0, HALL_EAVES - 1.1, shade(brick, 1.04));
  gabled(out, -hx, xm - 0.3, zf, hz0 + 1, HOUSE_EAVES, brick, stone, tile);
  gabled(out, xm + 0.3, hx, zf + 0.8, hz0 + 1, ANNEX_EAVES, brick, stone, tile);
  block(out, xm - 0.3, xm + 0.3, zf + 1.5, hz0, 0, 4.2, shade(brick, 0.9));
  block(out, xm - 1.2, xm + 1.2, zf + 0.6, zf + 1.6, 4.2, 4.35, tile);
  const double hc = (-hx + xm - 0.3) / 2, hwid = xm - 0.3 + hx;
  block(out, -hx - 0.05, xm - 0.25, zf - 0.08, zf, 4.0, 4.3, stone);
  block(out, -hx - 0.05, xm - 0.25, zf - 0.1, zf, 0, 0.9, shade(stone, 0.85));
  for (double k : {-1.0, 0.0, 1.0}) {
    const double t = hc + k * hwid * 0.27;
    sash(out, zf - 0.04, t, 1.1, 1.5 + 0.5, 2.6 + 0.3, stone);
    archedPane(out, zf - 0.06, t, 1.25, 1.3, 2.6, glass);
  }
  for (double k : {-0.5, 0.5}) {
    const double t = hc + k * 1.6;
    sash(out, zf - 0.04, t, 5.0, 1.45, 2.4, stone);
    archedPane(out, zf - 0.06, t, 5.1, 1.2, 2.2, glass);
  }
  const double ac = (xm + 0.3 + hx) / 2, aw = hx - xm - 0.3, az = zf + 0.8;
  for (double t : {ac - 0.4, ac + 0.4}) sash(out, az - 0.06, t, 4.3, 0.4, 2.4, glass);
  archedPane(out, az - 0.04, ac, 4.2, 1.6, 2.7, stone);
  for (double t : {ac - aw * 0.33, ac + aw * 0.33}) { archedPane(out, az - 0.04, t, 3.2, 0.9, 2.0, stone); sash(out, az - 0.06, t, 3.3, 0.4, 1.8, glass); }
  discC(out, ac, 2.6, az - 0.05, STAR_R * 1.3, stone);
  star(out, ac, 2.6, az - 0.08, STAR_R, shade(stone, 0.6), 0.09);
  const double fz = zf - 1.2;
  pane(out, Face::mz, fz, 0, 0.6, 2 * hx, FENCE_H - 0.9, steel, 0);
  block(out, -hx, hx, fz, fz + 0.3, 0, 0.6, hex("#b9b5aa"));
  for (double x = -hx; x <= hx; x += 0.25) block(out, x - 0.02, x + 0.02, fz - 0.03, fz + 0.03, 0.6, FENCE_H, steel);
}

namespace misc1_ts {
// le-monde.ts:5
constexpr double LM_HX = 69.8, LM_HZ = 23.2, LM_H = 30, LM_FLOOR = 3.75, ARCH_HW = 33, ARCH_C = 4, ARCH_Y = 14;
inline const Ring& LM_PLAN() { static const Ring r = palaces::pts({-69.8, -23.1, -69.7, 20.1, -33.1, 23.1, -32.7, 7.9, 50.2, 10.7, 49.9, 8.1, 69.8, 8.7, 69.4, -23.2}); return r; }
inline double under(double x) {  // :11
  const double u = (x - ARCH_C) / ARCH_HW;
  return std::abs(u) < 1 ? ARCH_Y * (1 - u * u) : 0;
}
inline const std::array<Rgb, 6>& PIXELS() { static const std::array<Rgb, 6> p = {{hex("#c9d3d6"), hex("#dfe5e6"), hex("#aebcc2"), hex("#8ea1aa"), hex("#eef0ee"), hex("#6f858f")}}; return p; }
// :24
inline void pixelWall(MeshBuilder& out, const P2& a, const P2& b, const V3& inner, double seed) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  const double n = std::max(1.0, jsRound(L / 2.6));
  const double rows = jsRound(LM_H / LM_FLOOR);
  for (int i = 0; i < n; i++) {
    const P2 pa{a.x + ((b.x - a.x) * i) / n, a.z + ((b.z - a.z) * i) / n};
    const P2 pb{a.x + ((b.x - a.x) * (i + 1)) / n, a.z + ((b.z - a.z) * (i + 1)) / n};
    const double ua = under(pa.x), ub = under(pb.x);
    for (int r = 0; r < rows; r++) {
      const double y0 = (r * LM_H) / rows, y1 = ((r + 1) * LM_H) / rows;
      const double ya = std::max(y0, ua), yb = std::max(y0, ub);
      if (ya >= y1 && yb >= y1) continue;
      const double k = rivegauche_ts::noise(seed + i * 1.3, r * 2.1);
      const Rgb c = PIXELS()[(size_t)std::floor(k * k * PIXELS().size() * 0.99)];
      const bool dark = r == 0 && !ua && !ub;
      rivegauche_ts::panel(out, {{V3{pa.x, ya, pa.z}, V3{pb.x, yb, pb.z}, V3{pb.x, std::max(y1, yb), pb.z}, V3{pa.x, std::max(y1, ya), pa.z}}}, inner, dark ? hex("#2d3a40") : c);
    }
  }
}
// :41
inline void drawLeMonde(MeshBuilder& out) {
  const Ring plan = rivegauche_ts::wound({LM_PLAN()})[0];
  const V3 inner = {0, LM_H / 2, 0};
  for (size_t i = 0; i < plan.size(); i++) pixelWall(out, plan[i], plan[(i + 1) % plan.size()], inner, i * 37 + 1);
  lmt29::rg::cap(out, plan, LM_H, hex("#7f8a8a"));
  for (size_t i = 0; i < plan.size(); i++) {
    const EdgeAt e = edgeAt(plan, (int)i);
    out.quad({{V3{e.a.x, LM_H, e.a.z}, V3{e.b.x, LM_H, e.b.z}, V3{e.b.x, LM_H + 0.5, e.b.z}, V3{e.a.x, LM_H + 0.5, e.a.z}}}, {e.nx, 0, e.nz}, UVQ, hex("#c9cfcf"), 0);
  }
  const double z0 = -23.15, z1 = 9.4;
  const int steps = 22;
  for (int i = 0; i < steps; i++) {
    const double xa = ARCH_C - ARCH_HW + (2 * ARCH_HW * i) / steps;
    const double xb = ARCH_C - ARCH_HW + (2 * ARCH_HW * (i + 1)) / steps;
    const Rgb c = shade(hex("#b9a88e"), 0.78 + rivegauche_ts::noise(i, 8) * 0.14);
    rivegauche_ts::panel(out, {{V3{xa, under(xa), z0}, V3{xb, under(xb), z0}, V3{xb, under(xb), z1}, V3{xa, under(xa), z1}}}, {(xa + xb) / 2, LM_H, 0}, c);
  }
  const double lob[2][2] = {{ARCH_C - ARCH_HW - 7, ARCH_C - ARCH_HW + 3}, {ARCH_C + ARCH_HW - 3, ARCH_C + ARCH_HW + 7}};
  for (const auto& xx : lob) {
    const double x0 = xx[0], x1 = xx[1];
    const Ring q = palaces::pts({x0, z0 + 0.1, x1, z0 + 0.1, x1, z1 - 0.1, x0, z1 - 0.1});
    for (int i = 0; i < 4; i++) {
      const int j = (i + 1) % 4;
      const double u = under((q[i].x + q[j].x) / 2);
      const double top = u != 0 ? u : 6;
      rivegauche_ts::panel(out, {{V3{q[i].x, 0, q[i].z}, V3{q[j].x, 0, q[j].z}, V3{q[j].x, top, q[j].z}, V3{q[i].x, top, q[i].z}}}, {(x0 + x1) / 2, 2, 0}, hex("#2d3a40"));
    }
  }
}
}  // namespace misc1_ts

// le-monde.ts:21
inline void leMonde(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, misc1_ts::LM_HX, misc1_ts::LM_HZ, [](MeshBuilder& q) { misc1_ts::drawLeMonde(q); });
}
}  // namespace lmt29
}  // namespace geo
