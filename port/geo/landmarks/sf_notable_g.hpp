// landmarks/sf/districts/notable.ts — Bohemian Club (lmT13). Line-by-line; `// notable.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "sf_notable_f.hpp"
#include "../building_ivy.hpp"

namespace geo {
namespace sf_notable_g_ts {

using sf_notable_b_ts::ringOf;
using sf_notable_b_ts::UVN;
using sf_notable_f_ts::emOpening;

inline const Rgb BC_BRICK{0.36, 0.19, 0.14}, BC_BRICK_LT{0.41, 0.22, 0.16}, BC_STONE{0.78, 0.74, 0.66}, BC_GLASS{0.15, 0.17, 0.19}, BC_FRAME{0.3, 0.38, 0.34}, BC_DOOR{0.1, 0.09, 0.08}, BC_ROOF{0.42, 0.4, 0.38};

// notable.ts:2206
inline void bohemianClub_624_Taylor(MeshBuilder& out, const Fit& fit) {
  const double BK = surfaceTag("brick"), ST = surfaceTag("stucco"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  const double TOP = 27, ROOF = 26.6;
  struct Info { int i; P2 a, b; double l, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double l = jsOr1(std::hypot(b.x - a.x, b.z - a.z));
    info.push_back({i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  auto best = [&](const std::function<double(const Info&)>& fn) -> int {
    int bi = 0;
    for (const Info& e : info) if (fn(e) + e.l * 0.002 > fn(info[bi]) + info[bi].l * 0.002) bi = e.i;
    return bi;
  };
  const int pi = best([](const Info& e) { return -e.nz; }), ti = best([](const Info& e) { return -e.nx; });
  auto win = [&](const P2& a, double tx, double tz, double nx, double nz, double u, double y0, double y1, double hw, bool sill) {
    const double cx = a.x + tx * u, cz = a.z + tz * u;
    emOpening(out, cx, cz, tx, tz, nx, nz, y0 - 0.15, y1 + 0.2, hw + 0.2, 0, BC_STONE, BK, 0.2);
    emOpening(out, cx, cz, tx, tz, nx, nz, y0, y1, hw, 0, BC_GLASS, GL, 0.25);
    emOpening(out, cx, cz, tx, tz, nx, nz, y0, y1, 0.04, 0, BC_FRAME, ST, 0.28);
    const double yt = y0 + (y1 - y0) * 0.7;
    emOpening(out, cx, cz, tx, tz, nx, nz, yt, yt + 0.07, hw, 0, BC_FRAME, ST, 0.28);
    if (sill) emOpening(out, cx, cz, tx, tz, nx, nz, y0 - 0.32, y0 - 0.15, hw + 0.3, 0, BC_STONE, BK, 0.3);
  };
  for (const Info& e : info) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.5) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l;
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    const bool street = e.i == pi || e.i == ti;
    panel(0, l, -3, TOP, 0, BC_BRICK, BK);
    for (double y = 1.6; y < 23; y += 2.4) panel(0, l, y, y + 0.05, 0.015, BC_BRICK_LT, BK);
    panel(0, l, -3, 1.3, 0.07, BC_STONE, BK);
    panel(0, l, 1.3, 1.5, 0.12, BC_STONE, BK);
    panel(0, l, 22.95, 23.55, 0.12, BC_STONE, BK);
    panel(0, l, 23.55, 26.0, 0.02, Rgb{0.42, 0.2, 0.15}, BK);
    const double cx = a.x + tx * l / 2, cz = a.z + tz * l / 2, h = std::atan2(nx, nz);
    boxAlong(out, cx + nx * 0.4, 26.25, cz + nz * 0.4, l / 2 + 0.3, 0.4, 0.4, h, BC_STONE, BK);
    boxAlong(out, cx + nx * 0.05, 25.6, cz + nz * 0.05, l / 2, 0.2, 0.15, h, BC_STONE, BK);
    if (!street && e.l < 8) continue;
    const double k = jsMax(1, std::floor((l - 3) / 3.3));
    const double door = e.i == ti ? (a.z > b.z ? l - 8.5 : 8.5) : -99;
    for (int j = 0; j < k; j++) {
      const double u = 1.5 + ((l - 3) * (j + 0.5)) / k;
      for (int r = 0; r < 6; r++) {
        const double y0 = 2.35 + 3.55 * r;
        if (r == 0 && std::fabs(u - door) < 2.2) continue;
        win(a, tx, tz, nx, nz, u, y0, y0 + 2.45, 0.72, true);
      }
      for (double du : {-0.45, 0.45}) win(a, tx, tz, nx, nz, u + du, 23.95, 25.45, 0.27, false);
    }
    for (int j = 0; j <= k; j++) {
      const double u = 1.5 + ((l - 3) * j) / k;
      panel(u - 0.3, u + 0.3, 23.55, 26.0, 0.07, BC_BRICK_LT, BK);
    }
    if (e.i == ti) {
      const double cx0 = a.x + tx * door, cz0 = a.z + tz * door;
      emOpening(out, cx0, cz0, tx, tz, nx, nz, 0, 3.4, 1.9, 1.9, BC_STONE, BK, 0.22, 8);
      emOpening(out, cx0, cz0, tx, tz, nx, nz, 0.05, 3.3, 1.5, 1.5, BC_DOOR, GL, 0.3, 8);
      emOpening(out, cx0, cz0, tx, tz, nx, nz, 0.05, 3.3, 0.04, 1.5, BC_FRAME, ST, 0.33, 8);
      boxAlong(out, cx0 + nx * 0.3, 0.12, cz0 + nz * 0.3, 2.0, 0.12, 0.6, h, BC_STONE, BK);
      boxAlong(out, cx0 + nx * 0.3, 5.5, cz0 + nz * 0.3, 2.3, 0.15, 0.3, h, BC_STONE, BK);
    }
    if (!street) continue;
    const double seed = e.i * 31 + 7;
    auto topAt = [&](double u, double layer) -> double {
      const double ph = seed * 1.7 + layer * 4.1;
      double hgt = (e.i == ti ? 12.5 : 7.5) + std::sin(u * 0.19 + ph) * 3.4 + std::sin(u * 0.47 + ph * 2) * 2.2 + std::sin(u * 1.3 + ph * 3) * 1.1;
      if (e.i == pi && u > l * 0.62) hgt = -1;
      if (e.i == ti && u > l - 4) hgt *= 0.5;
      if (layer == 1) hgt = hgt * 0.7 - 1;
      if (std::fabs(u - door) < 1.9) hgt = -1;
      return hgt;
    };
    geo::ivy::IvyOpts o; o.fromGround = true; o.y = -0.2; o.reach = 0; o.extent = [&](double u) { return topAt(u, 0); }; o.taper = 0; o.seed = seed;
    geo::ivy::ivyWall(out, a, b, P2{nx, nz}, o);
  }
  capPolygonWithHoles(out, {ring}, ROOF, BC_ROOF, surfaceTag("concrete"));
  const P2 cA = info[pi].a;
  const P2 cn{info[pi].nx + info[ti].nx, info[pi].nz + info[ti].nz};
  const double cl = jsOr1(std::hypot(cn.x, cn.z));
  const double inx = -cn.x / cl, inz = -cn.z / cl;
  const Rgb flagCols[3] = {{0.78, 0.12, 0.14}, {0.95, 0.95, 0.95}, {0.85, 0.7, 0.18}};
  const double poles[3][3] = {{1.7, 1.2, 8.5}, {3.4, 0.6, 6.8}, {2.4, 2.8, 6.0}};
  const double tdx = info[pi].b.x - info[pi].a.x, tdz = info[pi].b.z - info[pi].a.z, tl = jsOr1(std::hypot(tdx, tdz));
  for (int k = 0; k < 3; k++) {
    const double di = poles[k][0], dt = poles[k][1], ph = poles[k][2];
    const double px = cA.x + inx * di + (tdx / tl) * dt, pz = cA.z + inz * di + (tdz / tl) * dt;
    prism(out, px, pz, ROOF, ROOF + ph, 0.05, 4, Rgb{0.85, 0.85, 0.85}, ST);
    const double fx = tdx / tl, fz = tdz / tl;
    const double fw = 1.6, fh = 1.0, y1 = ROOF + ph - 0.1, y0 = y1 - fh;
    const V3 Q[4] = {{px, y0, pz}, {px + fx * fw, y0 + 0.05, pz + fz * fw}, {px + fx * fw, y1 - 0.1, pz + fz * fw}, {px, y1, pz}};
    out.quad({{Q[0], Q[1], Q[2], Q[3]}}, V3{fz, 0, -fx}, UVN, flagCols[k], ST);
    out.quad({{Q[1], Q[0], Q[3], Q[2]}}, V3{-fz, 0, fx}, UVN, flagCols[k], ST);
  }
}

// ---- YWCA Residence (notable.ts:2734-2913) ----
inline const Rgb YW_BRICK{0.52, 0.265, 0.2}, YW_STONE{0.74, 0.66, 0.52}, YW_STONE_DK{0.6, 0.53, 0.42}, YW_GLASS{0.1, 0.12, 0.14}, YW_TILE{0.56, 0.3, 0.2};
// notable.ts:2756
inline void ywcaResidence_940_Powell(MeshBuilder& out, const Fit& fit) {
  const double BK = surfaceTag("brick"), ST = surfaceTag("stucco"), GL = surfaceTag("glass"), TL = surfaceTag("tile");
  const Ring ring = ringOf(fit);
  const int n = (int)ring.size();
  struct Info { int i; P2 a, b; double l, nx, nz; };
  std::vector<Info> info;
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double l = jsOr1(std::hypot(b.x - a.x, b.z - a.z));
    info.push_back({i, a, b, l, (b.z - a.z) / l, -(b.x - a.x) / l});
  }
  int fi = -1; double bestZ = INFINITY;
  for (const Info& e : info) if (-e.nz > 0.64 && e.l > 8 && (e.a.z + e.b.z) / 2 < bestZ) { bestZ = (e.a.z + e.b.z) / 2; fi = e.i; }
  if (fi < 0) { int bi = 0; for (const Info& e : info) if (-e.nz > -info[bi].nz) bi = e.i; fi = bi; }
  const Info F0 = info[fi];
  const double fgrade = fit.grade ? *fit.grade : 0;
  const double G = jsMax(0, fit.groundAt ? fit.groundAt((F0.a.x + F0.b.x) / 2 + F0.nx * 1.5, (F0.a.z + F0.b.z) / 2 + F0.nz * 1.5) : fgrade);
  const double Y_BELT = G + 5.4, Y_WING = G + 24.6, Y_TOP = G + 27.6, STOREY = 2.65;
  for (const Info& e : info) {
    const P2 a = e.a, b = e.b; const double l = e.l, nx = e.nx, nz = e.nz;
    if (l < 0.5) continue;
    const double tx = (b.x - a.x) / l, tz = (b.z - a.z) / l, h = std::atan2(nx, nz);
    const bool front = e.i == fi;
    auto P = [&](double u, double y, double pr) -> V3 { return {a.x + tx * u + nx * pr, y, a.z + tz * u + nz * pr}; };
    auto panel = [&](double u0, double u1, double y0, double y1, double pr, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, pr), P(u1, y0, pr), P(u1, y1, pr), P(u0, y1, pr)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto W = [&](double u, double pr) -> P2 { return {a.x + tx * u + nx * pr, a.z + tz * u + nz * pr}; };
    auto slab = [&](double u0, double u1, double y0, double y1, double pr0, double pr1, const Rgb& c, double tag) {
      const P2 w = W((u0 + u1) / 2, (pr0 + pr1) / 2);
      boxAlong(out, w.x, (y0 + y1) / 2, w.z, (u1 - u0) / 2, (y1 - y0) / 2, (pr1 - pr0) / 2, h, c, tag);
    };
    auto open = [&](double u, double y0, double spring, double hw, double rise, const Rgb& c, double tag, double proud, int seg = 6) {
      const P2 w = W(u, 0);
      emOpening(out, w.x, w.z, tx, tz, nx, nz, y0, spring, hw, rise, c, tag, proud, seg);
    };
    const bool back = nz > 0.5;
    panel(0, l, G + 5.4, Y_WING, 0, YW_BRICK, BK);
    panel(0, l, -4, G + 5.4, 0.04, YW_STONE, ST);
    for (double y = G + 0.9; y < Y_BELT - 0.2; y += 1.5) panel(0, l, y, y + 0.05, 0.07, YW_STONE_DK, ST);
    slab(0, l, Y_BELT, Y_BELT + 0.85, 0, 0.35, YW_STONE, ST);
    slab(0, l, Y_BELT + 0.85, Y_BELT + 1.0, 0, 0.45, YW_STONE, ST);
    if (front && l > 6) {
      for (int k = 0; k < 4; k++) panel(l * 0.5 - 1.5 + k * 1.0, l * 0.5 - 1.5 + k * 1.0 + 0.5, Y_BELT + 0.2, Y_BELT + 0.8, 0.4, Rgb{0.88, 0.86, 0.8}, ST);
    }
    slab(-0.1, l + 0.1, Y_WING - 0.35, Y_WING + 0.1, 0, 0.45, YW_STONE, ST);
    slab(-0.15, l + 0.15, Y_WING + 0.1, Y_WING + 0.38, 0, 0.8, YW_TILE, TL);
    if (!(l >= 3)) continue;
    if (back && !front) {
      const double k = jsMax(1, std::floor((l - 2) / 3.5));
      for (int j = 0; j < k; j++) for (int r = 0; r < 7; r++) {
        const double u = 1 + ((l - 2) * (j + 0.5)) / k;
        open(u, G + 6.9 + STOREY * r, G + 8.6 + STOREY * r, 0.5, 0, YW_GLASS, GL, 0.04);
      }
      continue;
    }
    const double kg = jsMax(1, std::floor((l - 1) / 3.4));
    for (int j = 0; j < kg; j++) {
      const double u = 0.5 + ((l - 1) * (j + 0.5)) / kg;
      const bool door = front && j == 0;
      if (door) {
        open(u, G, G + 3.2, 1.3, 1.3, YW_STONE_DK, ST, 0.12, 8);
        open(u, G, G + 3.1, 1.0, 1.0, Rgb{0.07, 0.06, 0.05}, GL, 0.16, 8);
        continue;
      }
      open(u, G + 1.1, G + 3.6, 1.2, 1.2, YW_STONE, ST, 0.1, 8);
      open(u, G + 1.3, G + 3.55, 0.95, 0.95, YW_GLASS, GL, 0.14, 8);
      open(u, G + 1.3, G + 4.5, 0.03, 0, YW_STONE_DK, ST, 0.17);
      open(u, G + 0.3, G + 0.7, 0.3, 0, YW_GLASS, GL, 0.1, 4);
    }
    const double kw = jsMax(1, std::floor((l - 1) / 2.4));
    for (int j = 0; j < kw; j++) {
      const double u = 0.5 + ((l - 1) * (j + 0.5)) / kw;
      for (int r = 0; r < 7; r++) {
        const double y0 = G + 6.9 + STOREY * r;
        if (front && ((u < l * 0.1 + 0.9 && u > l * 0.1 - 0.9) || (u > l * 0.9 - 0.9 && u < l * 0.9 + 0.9))) continue;
        open(u, y0, y0 + 1.75, 0.58, 0, YW_STONE, ST, 0.05);
        open(u, y0 + 0.05, y0 + 1.7, 0.5, 0, YW_GLASS, GL, 0.1);
      }
    }
    if (front && l > 6) {
      for (double uc : {l * 0.1, l * 0.9}) {
        slab(uc - 0.55, uc + 0.55, Y_BELT + 1.0, Y_WING, 0, 0.18, YW_STONE, ST);
        for (double y = Y_BELT + 1.6; y < Y_WING - 0.2; y += 2.1) slab(uc - 0.6, uc + 0.6, y, y + 0.08, 0.18, 0.24, YW_STONE_DK, ST);
      }
      const double sw0 = l * 0.12, sw1 = l * 0.88;
      slab(sw0, sw1, Y_WING - 0.2, Y_TOP - 0.1, 0.0, 0.3, YW_STONE, ST);
      const int ku = 4;
      for (int j = 0; j < ku; j++) {
        const double u = sw0 + ((sw1 - sw0) * (j + 0.5)) / ku;
        open(u, Y_WING + 0.7, Y_WING + 1.9, 0.5, 0.5, YW_STONE_DK, ST, 0.36, 8);
        open(u, Y_WING + 0.8, Y_WING + 1.85, 0.4, 0.4, YW_GLASS, GL, 0.4, 8);
        slab(u - 0.55, u + 0.55, Y_WING + 0.45, Y_WING + 0.7, 0.3, 0.55, YW_STONE_DK, ST);
      }
      slab(sw0 - 0.4, sw1 + 0.4, Y_TOP - 0.2, Y_TOP + 0.15, 0, 1.3, YW_TILE, TL);
      for (int j = 0; j <= 4; j++) slab(sw0 + ((sw1 - sw0) * j) / 4 - 0.1, sw0 + ((sw1 - sw0) * j) / 4 + 0.1, Y_TOP - 1.4, Y_TOP - 0.2, 0.3, 1.0, YW_STONE_DK, ST);
      const double run = 2.8, rise = 1.4, sl = std::hypot(rise, run);
      out.quad({{P(sw0 - 0.4, Y_TOP + 0.15, 1.3), P(sw1 + 0.4, Y_TOP + 0.15, 1.3), P(sw1 + 0.4, Y_TOP + rise + 0.15, 1.3 - run), P(sw0 - 0.4, Y_TOP + rise + 0.15, 1.3 - run)}},
               V3{nx * rise / sl, run / sl, nz * rise / sl}, UVN, YW_TILE, TL);
    }
  }
  capPolygonWithHoles(out, {ring}, Y_WING + 0.3, Rgb{0.45, 0.43, 0.4}, surfaceTag("concrete"));
  const Info fa = info[fi];
  const double ftx = (fa.b.x - fa.a.x) / fa.l, ftz = (fa.b.z - fa.a.z) / fa.l;
  const double bcx = fa.a.x + ftx * fa.l / 2 - fa.nx * 3.2, bcz = fa.a.z + ftz * fa.l / 2 - fa.nz * 3.2;
  boxAlong(out, bcx, (Y_WING + Y_TOP) / 2, bcz, fa.l * 0.38, (Y_TOP - Y_WING) / 2, 3.2, std::atan2(fa.nx, fa.nz), YW_STONE, ST);
}

inline bool has(const std::string& key) { return key == "bohemianClub_624_Taylor" || key == "ywcaResidence_940_Powell"; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "bohemianClub_624_Taylor") { bohemianClub_624_Taylor(out, fit); return true; }
  if (key == "ywcaResidence_940_Powell") { ywcaResidence_940_Powell(out, fit); return true; }
  return false;
}

}  // namespace sf_notable_g_ts
}  // namespace geo
