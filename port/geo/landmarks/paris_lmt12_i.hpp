// lmT12 i: paris/ceinture/stations.ts (ceintureStation, ceintureStationBrick, ceintureStationPlain), paris/stations/alma.ts (gareAlmaRiver, gareAlmaStreet).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace ceinture_stations_ts {
constexpr double FIXED = 0, STOREY = 4.4, PLINTH = 0.6, ARCH_W = 1.6, ARCH_H = 3.1, BAY = 3.4, WIN_W = 1.1, WIN_H = 1.7, QUOIN = 0.45;
constexpr double QUOIN_W[2] = {0.7, 0.45};
constexpr double ROOF_PITCH = 0.55, ROOF_MAX = 4, CANOPY_D = 3.2, CANOPY_Y = 3.7;
inline const Rgb RENDER{0.86, 0.81, 0.7}, BRICK{0.6, 0.35, 0.27}, STONE{0.88, 0.85, 0.77}, SLATE{0.3, 0.33, 0.36}, GLASS{0.15, 0.17, 0.19}, IRON{0.17, 0.25, 0.22};
inline void station(MeshBuilder& out, const Fit& fit, const Rgb& wall, bool canopy) {  // ceinture/stations.ts:33
  using palaces::archOn; using palaces::rectOn; using Fc = palaces::F;
  const double hx = jsMax(3, fit.hx), hz = jsMax(2.5, fit.hz);
  const double roofH = jsMin(ROOF_MAX, hz * ROOF_PITCH);
  const double floors = jsMax(1, jsMin(3, jsRound((fit.height - roofH * 0.6) / STOREY)));
  const double eave = floors * STOREY + 0.6;
  block(out, -hx, hx, -hz, hz, 0, eave, wall);
  block(out, -hx - 0.06, hx + 0.06, -hz - 0.06, hz + 0.06, 0, PLINTH, shade(STONE, 0.78));
  for (int f = 1; f < floors; f++) block(out, -hx - 0.05, hx + 0.05, -hz - 0.05, hz + 0.05, f * STOREY - 0.1, f * STOREY + 0.12, STONE);
  block(out, -hx - 0.3, hx + 0.3, -hz - 0.3, hz + 0.3, eave - 0.25, eave + 0.15, STONE);
  block(out, -hx - 0.15, hx + 0.15, -hz - 0.15, hz + 0.15, eave - 0.55, eave - 0.25, shade(STONE, 0.94));
  for (int sx : {-1, 1}) for (int sz : {-1, 1}) {
    int k = 0;
    for (double y = PLINTH; y < eave - 0.6; y += QUOIN, k++) {
      const double w = QUOIN_W[k % 2];
      const double x0 = sx > 0 ? hx - w : -hx, z0 = sz > 0 ? hz - 0.25 : -hz - 0.04;
      block(out, x0, x0 + w, z0, z0 + 0.29, y, y + QUOIN - 0.04, STONE);
      const double xa = sx > 0 ? hx - 0.25 : -hx - 0.04, za = sz > 0 ? hz - w : -hz;
      block(out, xa, xa + 0.29, za, za + w, y, y + QUOIN - 0.04, STONE);
    }
  }
  struct FF { Fc f; double plane, half; };
  const FF faces[4] = {{Fc::mz, -hz, hx}, {Fc::pz, hz, hx}, {Fc::mx, -hx, hz}, {Fc::px, hx, hz}};
  for (const auto& ff : faces) {
    const double n = jsMax(1, std::floor((2 * ff.half - 1.6) / BAY));
    for (int i = 0; i < n; i++) {
      const double t = -ff.half + (2 * ff.half) * (i + 0.5) / n;
      archOn(out, ff.f, ff.plane, t, PLINTH, ARCH_W + 0.5, ARCH_H + 0.3, STONE, 0.05);
      archOn(out, ff.f, ff.plane, t, PLINTH, ARCH_W, ARCH_H, GLASS, 0.08);
      for (int fl = 1; fl < floors; fl++) {
        const double y0 = fl * STOREY + 0.9;
        rectOn(out, ff.f, ff.plane, t - WIN_W / 2 - 0.15, t + WIN_W / 2 + 0.15, y0 - 0.15, y0 + WIN_H + 0.2, STONE, 0.05);
        rectOn(out, ff.f, ff.plane, t - WIN_W / 2, t + WIN_W / 2, y0, y0 + WIN_H, GLASS, 0.08);
      }
    }
  }
  const double r = jsMin(hx, hz) + 0.3, X = hx + 0.3, Z = hz + 0.3, y0 = eave + 0.15, y1 = y0 + roofH, rx = X - r;
  out.quad({{{-X, y0, -Z}, {X, y0, -Z}, {rx, y1, 0}, {-rx, y1, 0}}}, {0, r, -roofH}, UVQ, SLATE, FIXED);
  out.quad({{{X, y0, Z}, {-X, y0, Z}, {-rx, y1, 0}, {rx, y1, 0}}}, {0, r, roofH}, UVQ, SLATE, FIXED);
  out.quad({{{X, y0, -Z}, {X, y0, Z}, {rx, y1, 0}, {rx, y1, 0}}}, {roofH, r, 0}, UVQ, SLATE, FIXED);
  out.quad({{{-X, y0, Z}, {-X, y0, -Z}, {-rx, y1, 0}, {-rx, y1, 0}}}, {-roofH, r, 0}, UVQ, SLATE, FIXED);
  for (int s : {-1, 1}) block(out, s * rx - 0.35, s * rx + 0.35, -0.3, 0.3, y1 - 0.8, y1 + 1.1, shade(wall, 0.9));
  if (canopy) {
    const double z1 = hz + CANOPY_D;
    for (double x = -hx + 0.8; x <= hx - 0.8 + 1e-6; x += 2.4) {
      block(out, x - 0.05, x + 0.05, hz, z1, CANOPY_Y - 0.12, CANOPY_Y, IRON);
      block(out, x - 0.04, x + 0.04, hz, hz + 0.9, CANOPY_Y - 1.1, CANOPY_Y - 0.12, IRON);
    }
    out.quad({{{-hx, CANOPY_Y + 0.5, hz}, {hx, CANOPY_Y + 0.5, hz}, {hx, CANOPY_Y, z1}, {-hx, CANOPY_Y, z1}}}, {0, 1, 0.15}, UVQ, GLASS, FIXED);
    block(out, -hx, hx, z1 - 0.04, z1, CANOPY_Y - 0.45, CANOPY_Y, IRON);
  }
}
}  // namespace ceinture_stations_ts
inline void ceintureStation(MeshBuilder& out, const Fit& fit) { ceinture_stations_ts::station(out, fit, ceinture_stations_ts::RENDER, true); }
inline void ceintureStationBrick(MeshBuilder& out, const Fit& fit) { ceinture_stations_ts::station(out, fit, ceinture_stations_ts::BRICK, true); }
inline void ceintureStationPlain(MeshBuilder& out, const Fit& fit) { ceinture_stations_ts::station(out, fit, ceinture_stations_ts::RENDER, false); }

namespace alma_stations_ts {
inline const double CONCRETE = surfaceTag("concrete"), METAL = surfaceTag("metal"), GLASS_T = surfaceTag("glass"), PLANKS = surfaceTag("planks"), ASHLAR = surfaceTag("ashlar"), PANEL = surfaceTag("panel");
constexpr double A_slab = 0.32, A_step = 0.3, A_split = 0.52, A_stagger = 0.7, A_post = 0.09, A_slat = 0.05, A_slatEvery = 0.22, A_slatDepth = 0.06, A_mullion = 1.35, A_rail = 1.05;
struct C_ { Rgb slab = hex("#d9d7d0"), soffit = hex("#c9c6be"), steel = hex("#3d4044"), wood = hex("#a8683a"), woodDark = hex("#5a3a22"), glass = hex("#3e4d55"), frame = hex("#2f3336"), fascia = hex("#1d1f22"), grey = hex("#a9a69c"), stone = hex("#d8d1c2"), stair = hex("#2a2b2c"), balustrade = hex("#9fb3b8"), floor = hex("#8d8a84"); };
inline const C_ C;
struct Span { double u0, u1, n, s; };
struct Pavilion { bool river; Span box; bool hasTicket; Span ticket; Span stair; std::vector<std::array<double, 2>> posts; };
inline const Pavilion& RIVER() { static const Pavilion P = {true, {0.3, 0.9, 1.1, 6.6}, true, {0.28, 0.67, 8.1, 12}, {0.7, 0.9, 7.4, 9.6}, {{0.08, 7.5}, {0.68, 7.4}, {0.95, 7.4}, {0.95, 2}}}; return P; }
inline const Pavilion& STREET() { static const Pavilion P = {false, {0.29, 0.91, 3.3, 9.1}, false, {0, 0, 0, 0}, {0.58, 0.88, 0.5, 2.9}, {{0.08, 2.4}, {0.4, 2.6}, {0.95, 2.6}, {0.95, 8.5}}}; return P; }
inline void blk(MeshBuilder& out, double x0, double x1, double y0, double y1, double z0, double z1, const Rgb& c, double tag) {  // alma.ts:63
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, std::fabs(x1 - x0) / 2, std::fabs(y1 - y0) / 2, std::fabs(z1 - z0) / 2, c, tag);
}
inline void slatsX(MeshBuilder& out, double x0, double x1, double z, double dir, double y0, double y1) {
  blk(out, x0, x1, y0, y1, z - dir * 0.04, z, C.woodDark, CONCRETE);
  for (double x = x0 + A_slatEvery / 2; x < x1; x += A_slatEvery) blk(out, x - A_slat, x + A_slat, y0, y1, z, z + dir * A_slatDepth, C.wood, PLANKS);
}
inline void slatsZ(MeshBuilder& out, double z0, double z1, double x, double dir, double y0, double y1) {
  blk(out, x - dir * 0.04, x, y0, y1, z0, z1, C.woodDark, CONCRETE);
  for (double z = z0 + A_slatEvery / 2; z < z1; z += A_slatEvery) blk(out, x, x + dir * A_slatDepth, y0, y1, z - A_slat, z + A_slat, C.wood, PLANKS);
}
inline void glazingX(MeshBuilder& out, double x0, double x1, double z, double dir, double y0, double y1) {
  blk(out, x0, x1, y0, y1, z - dir * 0.05, z, C.glass, GLASS_T);
  const double n = jsMax(1, jsRound((x1 - x0) / A_mullion));
  for (int i = 0; i <= n; i++) { const double x = x0 + (x1 - x0) * i / n; blk(out, x - 0.05, x + 0.05, y0, y1, z, z + dir * 0.08, C.frame, METAL); }
  blk(out, x0, x1, y0 + 2.5, y0 + 2.6, z, z + dir * 0.08, C.frame, METAL);
}
inline void glazingZ(MeshBuilder& out, double z0, double z1, double x, double dir, double y0, double y1) {
  blk(out, x - dir * 0.05, x, y0, y1, z0, z1, C.glass, GLASS_T);
  const double n = jsMax(1, jsRound((z1 - z0) / A_mullion));
  for (int i = 0; i <= n; i++) { const double z = z0 + (z1 - z0) * i / n; blk(out, x, x + dir * 0.08, y0, y1, z - 0.05, z + 0.05, C.frame, METAL); }
  blk(out, x, x + dir * 0.08, y0 + 2.5, y0 + 2.6, z0, z1, C.frame, METAL);
}
inline void pavilion(MeshBuilder& out, const Fit& fit, const Pavilion& P) {  // alma.ts:96
  const double hx = fit.hx, hz = fit.hz, H = fit.height;
  auto X = [&](double u) { return -hx + 2 * hx * u; };
  auto Z = [&](double m) { return -hz + m; };
  const double top = H - A_step, xs = X(A_split);
  blk(out, -hx, xs + 0.6, top - A_slab, top, -hz, hz - A_stagger, C.slab, CONCRETE);
  blk(out, xs - 0.6, hx, H - A_slab, H, -hz + A_stagger, hz, C.slab, CONCRETE);
  blk(out, -hx + 0.3, xs, top - A_slab - 0.04, top - A_slab, -hz + 0.3, hz - A_stagger - 0.3, C.soffit, CONCRETE);
  blk(out, xs, hx - 0.3, H - A_slab - 0.04, H - A_slab, -hz + A_stagger + 0.3, hz - 0.3, C.soffit, CONCRETE);
  const Span& b = P.box;
  const double bx0 = X(b.u0), bx1 = X(b.u1), bz0 = Z(b.n), bz1 = Z(b.s), bh = top - A_slab - 0.04;
  for (const auto& um : P.posts) {
    const double x = X(um[0]), z = Z(um[1]), yTop = x < xs ? top - A_slab : H - A_slab;
    blk(out, x - A_post, x + A_post, 0, yTop, z - A_post, z + A_post, C.steel, METAL);
  }
  blk(out, bx0, bx1, 0, bh, bz0 + 0.1, bz1 - 0.1, C.floor, CONCRETE);
  if (P.river) {
    const double cx = bx0 + (bx1 - bx0) * 0.45;
    glazingX(out, cx, bx1, bz1, 1, 0, bh); glazingX(out, cx, bx1, bz0, -1, 0, bh); glazingZ(out, bz0, bz1, bx1, 1, 0, bh);
    blk(out, cx + 0.8, bx1 - 0.6, bh - 1.25, bh - 0.55, bz1 + 0.1, bz1 + 0.18, C.fascia, PANEL);
    blk(out, bx1 + 0.1, bx1 + 0.18, bh - 1.25, bh - 0.55, bz0 + 0.8, bz1 - 0.8, C.fascia, PANEL);
    slatsX(out, bx0, cx, bz1, 1, 0, bh); slatsX(out, bx0, cx, bz0, -1, 0, bh); slatsZ(out, bz0, bz1, bx0, -1, 0, bh);
    const Span& t = P.ticket;
    const double tx0 = X(t.u0), tx1 = X(t.u1), tz0 = Z(t.n), tz1 = Z(t.s);
    blk(out, tx0, tx1, 0, bh - 0.2, tz0, tz1, C.grey, CONCRETE);
    blk(out, tx0 + 0.6, tx1 - 0.6, 2.3, 2.42, tz1, tz1 + 0.9, C.grey, CONCRETE);
    for (double f : {0.3, 0.45}) blk(out, tx0 + (tx1 - tx0) * f - 0.45, tx0 + (tx1 - tx0) * f + 0.45, 0, 1.75, tz1, tz1 + 0.45, hex("#d8d8d4"), METAL);
    blk(out, tx0 + (tx1 - tx0) * 0.12, tx0 + (tx1 - tx0) * 0.6, 0.3, 2.2, tz1, tz1 + 0.05, C.wood, PLANKS);
  } else {
    const double cl = bh - 0.9;
    slatsX(out, bx0, bx1, bz1, 1, 0, cl); slatsX(out, bx0, bx1, bz0, -1, 0, cl);
    slatsZ(out, bz0, bz1, bx1, 1, 0, cl); slatsZ(out, bz0, bz1, bx0, -1, 0, cl);
    glazingX(out, bx0, bx1, bz0, -1, cl, bh); glazingX(out, bx0, bx1, bz1, 1, cl, bh);
    blk(out, bx0 - 1.3, bx0 - 0.3, 0, top - A_slab, bz0 + 0.5, bz0 + 1.6, C.stone, ASHLAR);
    blk(out, bx0 + (bx1 - bx0) * 0.35, bx0 + (bx1 - bx0) * 0.5, 0, 2.3, bz0 - 0.06, bz0, C.glass, GLASS_T);
  }
  const Span& st = P.stair;
  const double sx0 = X(st.u0), sx1 = X(st.u1), sz0 = Z(st.n), sz1 = Z(st.s);
  blk(out, sx0, sx1, 0, 0.04, sz0, sz1, C.stair, CONCRETE);
  const double r = A_rail, zz = P.river ? sz1 : sz0;
  blk(out, sx0, sx1, 0, r, zz, zz + 0.04, C.balustrade, GLASS_T);
  blk(out, sx0, sx0 + 0.04, 0, r, sz0, sz1, C.balustrade, GLASS_T);
  blk(out, sx1 - 0.04, sx1, 0, r, sz0, sz1, C.balustrade, GLASS_T);
}
}  // namespace alma_stations_ts
inline void gareAlmaRiver(MeshBuilder& out, const Fit& fit) { alma_stations_ts::pavilion(out, fit, alma_stations_ts::RIVER()); }
inline void gareAlmaStreet(MeshBuilder& out, const Fit& fit) { alma_stations_ts::pavilion(out, fit, alma_stations_ts::STREET()); }
}  // namespace geo
