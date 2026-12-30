// lmF2: paris/montmartre/place-du-tertre.ts and curved-terraces.ts. `// file.ts:N` tags. Names in geo::lmf2::b_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmf2 {
namespace b_ts {
using geo::block; using geo::hex; using geo::shade; using geo::box; using geo::prism;
inline const std::array<V2, 4> UVQ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
using PP = std::array<double, 2>;

// place-du-tertre.ts:13
inline const std::vector<PP> TRING = {{-18.4, -18.2}, {-15.6, -18.9}, {-13.5, -19.5}, {-12.3, -15.6}, {-7.3, -16.7}, {3.4, -18.9}, {7.8, -19.8}, {10.6, -20.4}, {17.6, -21.8}, {17.9, -21.9}, {18.0, -21.2}, {18.2, -20.6}, {18.5, -19.7}, {22.3, -6.0}, {26.4, 8.6}, {27.6, 15.3}, {28.5, 20.4}, {21.8, 22.3}, {11.4, 25.3}, {-0.2, 28.6}, {-1.3, 28.9}, {-4.9, 31.0}, {-5.2, 30.3}, {-6.8, 26.2}, {-8.1, 23.2}, {-9.2, 20.5}, {-10.4, 17.4}, {-11.6, 11.6}, {-12.6, 7.2}, {-12.9, 5.8}, {-14.0, 0.9}, {-15.7, -7.2}, {-16.2, -9.1}, {-17.5, -14.6}, {-17.7, -15.4}};
inline const std::vector<PP> CAFES = {{17.2, 25.3}, {5.6, 28.3}, {29.0, 23.6}, {28.5, 5.0}, {-12.8, 12.7}};
constexpr double TSEED = 18;
constexpr double TERRACE_PULL = 3.2;
constexpr int TABLES_PER_CAFE = 5;
constexpr double TABLE_SPACING = 1.9;
constexpr double TABLE_R = 0.38;
constexpr double TABLE_H = 0.74;
constexpr int CHAIRS_PER_TABLE = 2;
constexpr int UMBRELLA_EVERY = 2;
constexpr double UMBRELLA_R = 1.6;
constexpr double UMBRELLA_H = 2.5;
constexpr int EASELS = 42;
constexpr double EASEL_MIN_GAP = 2.3;
constexpr double EASEL_LEG = 0.02;
constexpr double EASEL_LEG_SPREAD = 0.24;
constexpr double EDGE_CLEAR = 6.0;
constexpr double CAFE_CLEAR = 5.5;
constexpr double PAINTER_FRACTION = 0.45;
constexpr double KERB_H = 0.16;
constexpr double KERB_W = 0.28;
constexpr double KERB_GAP_AT_CAFES = 0;
constexpr double SKIP_KERB_LEN = 0.6;
inline const char* COL_UMB[4] = {"#b3262b", "#b3262b", "#b3262b", "#c8322f"};
inline const char* COL_CANVAS[8] = {"#e9dfc8", "#6d8fb8", "#d6a23a", "#b4553f", "#7aa06b", "#c9c1b5", "#3d4f7a", "#e4b6a0"};
inline const char* COL_PAINTER[5] = {"#2d3a5c", "#7a2e2e", "#3c5a3c", "#555", "#8a6a2a"};

// place-du-tertre.ts:56
inline double tertreRngStep(uint32_t& s) {
  s = (uint32_t)((double)s + (double)0x6d2b79f5);
  double t = (double)s;
  t = (double)imul((double)(toInt32(t) ^ (int32_t)(toUint32(t) >> 15)), (double)(toInt32(t) | 1));
  const double add = t + (double)imul((double)(toInt32(t) ^ (int32_t)(toUint32(t) >> 7)), (double)(toInt32(t) | 61));
  t = (double)(toInt32(t) ^ toInt32(add));
  return (double)toUint32((double)(toInt32(t) ^ (int32_t)(toUint32(t) >> 14))) / 4294967296.0;
}
// place-du-tertre.ts:60
inline bool tertreInside(double x, double z) {
  bool c = false;
  const size_t n = TRING.size();
  for (size_t i = 0, j = n - 1; i < n; j = i++) {
    const double xi = TRING[i][0], zi = TRING[i][1], xj = TRING[j][0], zj = TRING[j][1];
    if ((zi > z) != (zj > z) && x < ((xj - xi) * (z - zi)) / (zj - zi) + xi) c = !c;
  }
  return c;
}
// place-du-tertre.ts:68
inline double tertreEdgeDist(double x, double z) {
  double best = 1e9;
  const size_t n = TRING.size();
  for (size_t i = 0, j = n - 1; i < n; j = i++) {
    const double ax = TRING[j][0], az = TRING[j][1], bx = TRING[i][0], bz = TRING[i][1];
    const double dx = bx - ax, dz = bz - az;
    const double den = dx * dx + dz * dz;
    const double t = std::max(0.0, std::min(1.0, ((x - ax) * dx + (z - az) * dz) / (den == 0 ? 1.0 : den)));
    best = std::min(best, jsHypot({x - ax - t * dx, z - az - t * dz}));
  }
  return best;
}
}  // namespace b_ts

// place-du-tertre.ts:80
inline void placeDuTertre(MeshBuilder& out, const Fit& fit) {
  using namespace b_ts;
  auto gy = [&](double x, double z) -> double { if (fit.groundAt) return fit.groundAt(x, z); return fit.grade.value_or(0.0); };
  uint32_t rs = (uint32_t)TSEED;
  auto rnd = [&]() { return tertreRngStep(rs); };
  auto c = [](const char* h) { return hex(h); };
  for (const PP& cf : CAFES) {
    const double cx = cf[0], cz = cf[1];
    const double Lh = jsHypot({cx, cz});
    const double L = Lh == 0 ? 1.0 : Lh;
    const double ox = cx - (cx / L) * TERRACE_PULL, oz = cz - (cz / L) * TERRACE_PULL;
    const double tx = -cz / L, tz = cx / L;
    for (int i = 0; i < TABLES_PER_CAFE; i++) {
      const double o = (i - (TABLES_PER_CAFE - 1) / 2.0) * TABLE_SPACING;
      const double row = (i % 2) * 0.9;
      const double x = ox + tx * o - (cx / L) * row, z = oz + tz * o - (cz / L) * row;
      if (!tertreInside(x, z) || tertreEdgeDist(x, z) < 0.5) continue;
      const double y = gy(x, z);
      prism(out, x, z, y, y + TABLE_H - 0.03, 0.04, 5, c("#2b2b2b"));
      prism(out, x, z, y + TABLE_H - 0.03, y + TABLE_H, TABLE_R, 10, c("#2b2b2b"));
      for (int k = 0; k < CHAIRS_PER_TABLE; k++) {
        const double a = rnd() * M_PI * 2 + k * M_PI;
        const double sx = x + jsCos(a) * (TABLE_R + 0.3), sz = z + jsSin(a) * (TABLE_R + 0.3);
        box(out, sx, y + 0.22, sz, 0.17, 0.02, 0.17, c("#5a3b26"));
        box(out, sx, y + 0.1, sz, 0.15, 0.1, 0.15, c("#5a3b26"));
        box(out, sx + jsCos(a) * 0.15, y + 0.5, sz + jsSin(a) * 0.15, 0.03, 0.26, 0.15, c("#5a3b26"));
      }
      if (i % UMBRELLA_EVERY == 0) {
        prism(out, x + 0.6, z, y, y + UMBRELLA_H, 0.025, 5, c("#d8d2c6"));
        prism(out, x + 0.6, z, y + UMBRELLA_H - 0.1, y + UMBRELLA_H + 0.35, UMBRELLA_R, 10, c(COL_UMB[i % 4]), FIXED, 0.05);
      }
    }
  }

  std::vector<PP> easels;
  const double bx0 = -18, bx1 = 28, bz0 = -21, bz1 = 29;
  for (int tries = 0; (int)easels.size() < EASELS && tries < 4000; tries++) {
    const double x = bx0 + rnd() * (bx1 - bx0);
    const double z = bz0 + rnd() * (bz1 - bz0);
    if (!tertreInside(x, z) || tertreEdgeDist(x, z) < EDGE_CLEAR) continue;
    bool nearCafe = false;
    for (const PP& cf : CAFES) if (jsHypot({x - cf[0], z - cf[1]}) < CAFE_CLEAR + TERRACE_PULL * 0.3) { nearCafe = true; break; }
    if (nearCafe) continue;
    bool nearEasel = false;
    for (const PP& e : easels) if (jsHypot({x - e[0], z - e[1]}) < EASEL_MIN_GAP) { nearEasel = true; break; }
    if (nearEasel) continue;
    easels.push_back({x, z});
    const double y = gy(x, z);
    const double a = rnd() * M_PI * 2;
    const double fx = jsCos(a), fz = jsSin(a);
    const bool alongX = std::abs(fx) > std::abs(fz);
    const double hx = alongX ? 0.03 : 0.3, hz = alongX ? 0.3 : 0.03;
    for (double k : {-1.0, 1.0}) box(out, x + (alongX ? 0 : k * EASEL_LEG_SPREAD), y + 0.55, z + (alongX ? k * EASEL_LEG_SPREAD : 0), EASEL_LEG, 0.55, EASEL_LEG, c("#8a6a44"));
    box(out, x - fx * 0.3, y + 0.5, z - fz * 0.3, EASEL_LEG, 0.5, EASEL_LEG, c("#8a6a44"));
    box(out, x, y + 1.25, z + (alongX ? 0 : 0.04), hx, 0.3, hz, c(COL_CANVAS[(int)std::floor(rnd() * 8)]));
    box(out, x + (alongX ? -0.04 * jsSign(fx) : 0), y + 0.95, z + (alongX ? 0 : -0.04 * jsSign(fz)), hx + 0.02, 0.02, hz + 0.02, c("#8a6a44"));
    if (rnd() < PAINTER_FRACTION) {
      const double px = x - fx * 0.9, pz = z - fz * 0.9;
      const double py = gy(px, pz);
      box(out, px, py + 0.2, pz, 0.14, 0.2, 0.14, c("#3b3b40"));
      box(out, px, py + 0.68, pz, 0.15, 0.25, 0.1, c(COL_PAINTER[(int)std::floor(rnd() * 5)]));
      prism(out, px, pz, py + 0.93, py + 1.12, 0.09, 6, c("#e0b898"));
    }
  }

  const Rgb kc = c("#b9b2a4");
  const size_t rn = TRING.size();
  for (size_t i = 0, j = rn - 1; i < rn; j = i++) {
    const double ax = TRING[j][0], az = TRING[j][1], bx = TRING[i][0], bz = TRING[i][1];
    const double len = jsHypot({bx - ax, bz - az});
    if (len < SKIP_KERB_LEN) continue;
    double nx = -(bz - az) / len, nz = (bx - ax) / len;
    if (!tertreInside((ax + bx) / 2 + nx * 0.4, (az + bz) / 2 + nz * 0.4)) { nx = -nx; nz = -nz; }
    const double ya = gy(ax, az), yb = gy(bx, bz);
    const V3 A = {ax, ya + KERB_H, az}, B = {bx, yb + KERB_H, bz};
    const V3 A2 = {ax + nx * KERB_W, ya + KERB_H, az + nz * KERB_W}, B2 = {bx + nx * KERB_W, yb + KERB_H, bz + nz * KERB_W};
    out.quad({{A, B, B2, A2}}, {0, 1, 0}, UVQ, kc, FIXED);
    out.quad({{A2, B2, B, A}}, {0, -1, 0}, UVQ, kc, FIXED);
    const V3 Ag = {ax, ya, az}, Bg = {bx, yb, bz};
    out.quad({{Ag, Bg, B, A}}, {-nx, 0, -nz}, UVQ, kc, FIXED);
    out.quad({{A, B, Bg, Ag}}, {nx, 0, nz}, UVQ, kc, FIXED);
  }
}

namespace b_ts {
// curved-terraces.ts:15
constexpr int FLOORS = 8;
constexpr double GROUND_H = 4.2, FLOOR_H = 3.0, HEIGHT_TOL = 0.25, MIN_EDGE = 3.0, BEND = 0.02, FRONT_MIN_LEN = 8;
constexpr int SETBACK_FLOORS = 3;
constexpr double SETBACK_STEP = 1.1, BALC_DEPTH = 1.5, SLAB_T = 0.22, SLAB_LIP = 0.05, RAIL_H = 1.05, RAIL_POST = 0.05, RAIL_PITCH = 1.0, RAIL_BAR = 0.04;
constexpr int RAIL_BARS = 3;
constexpr double ARCADE_DEPTH = 2.2, PIER_W = 0.7, PIER_PITCH = 4.4, SHOP_BAND = 0.35, SHOP_HEAD = 0.5, LINTEL_H = 0.35;
constexpr double WIN_PITCH = 3.3, WIN_W = 1.15, WIN_H = 1.45, WIN_SILL = 0.95, DOOR_W = 1.35, DOOR_H = 2.15, GLASS_PROUD = 0.04, FRAME = 0.07, FRAME_PROUD = 0.07, SILL_PROUD = 0.14, SILL_H = 0.07, MIN_BAY = 2.2;
constexpr double PARAPET_H = 0.9, PARAPET_T = 0.3, CORNICE_H = 0.25, CORNICE_PROUD = 0.2, STRING_H = 0.18, STRING_PROUD = 0.06;
struct Edge { double sx, sz, ux, uz, nx, nz, len; bool front; };
}  // namespace b_ts

// curved-terraces.ts:98
inline void curvedTerraces(MeshBuilder& out, const Fit& fit) {
  using namespace b_ts;
  const double STUCCO = surfaceTag("stucco");
  const Rgb cream = hex("#e0cfa4"), creamDark = hex("#c9b78a"), slabCol = hex("#d9ceb4"), pierCol = hex("#d6c7a0");
  const Rgb rail = hex("#1f2124"), glass = hex("#4a5864"), shop = hex("#2e3a44"), shopFrame = hex("#26282b");
  const Rgb frameCol = hex("#efe8d8"), roofCol = hex("#7a7a76"), parCol = hex("#d8c9a0");

  Ring ring;
  if (fit.ring && fit.ring->size() >= 3) ring = simplifyRing(*fit.ring, MIN_EDGE, BEND);
  else ring = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2& a = ring[i]; const P2& b = ring[(i + 1) % ring.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(ring.begin(), ring.end());
  const int n = (int)ring.size();

  const double nominal = GROUND_H + (FLOORS - 1) * FLOOR_H;
  const double H = (fit.height > nominal * (1 - HEIGHT_TOL) && fit.height < nominal * (1 + HEIGHT_TOL)) ? fit.height : nominal;
  const double upperH = (H - GROUND_H) / (FLOORS - 1);
  auto floorY = [&](int k) -> double { return k == 0 ? 0 : GROUND_H + (k - 1) * upperH; };
  auto setback = [&](int k) -> double { return std::max(0.0, (double)(k - (FLOORS - SETBACK_FLOORS))) * SETBACK_STEP; };

  std::vector<Edge> edges;
  for (int i = 0; i < n; i++) {
    const P2& a = ring[i]; const P2& b = ring[(i + 1) % n];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double lh = jsHypot({dx, dz});
    const double len = lh == 0 ? 1.0 : lh;
    const double ux = dx / len, uz = dz / len;
    const double nx = uz, nz = -ux;
    edges.push_back({a.x, a.z, ux, uz, nx, nz, len, len >= FRONT_MIN_LEN});
  }

  auto P = [&](const Edge& e, double t, double y, double o) -> V3 { return {e.sx + e.ux * t + e.nx * o, y, e.sz + e.uz * t + e.nz * o}; };
  auto rect = [&](const Edge& e, double t0, double t1, double y0, double y1, double o, const Rgb& col) {
    if (t1 - t0 < 1e-3 || y1 - y0 < 1e-3) return;
    out.quad({{P(e, t0, y0, o), P(e, t1, y0, o), P(e, t1, y1, o), P(e, t0, y1, o)}}, {e.nx, 0, e.nz}, UVQ, col, STUCCO);
  };
  auto ebox = [&](const Edge& e, double t0, double t1, double y0, double y1, double o0, double o1, const Rgb& col) {
    if (t1 - t0 < 1e-3 || y1 - y0 < 1e-3) return;
    rect(e, t0, t1, y0, y1, o1, col);
    out.quad({{P(e, t0, y1, o0), P(e, t0, y1, o1), P(e, t1, y1, o1), P(e, t1, y1, o0)}}, {0, 1, 0}, UVQ, shade(col, 1.08), STUCCO);
    out.quad({{P(e, t0, y0, o0), P(e, t1, y0, o0), P(e, t1, y0, o1), P(e, t0, y0, o1)}}, {0, -1, 0}, UVQ, shade(col, 0.7), STUCCO);
    out.quad({{P(e, t1, y0, o1), P(e, t1, y0, o0), P(e, t1, y1, o0), P(e, t1, y1, o1)}}, {e.ux, 0, e.uz}, UVQ, shade(col, 0.88), STUCCO);
    out.quad({{P(e, t0, y0, o0), P(e, t0, y0, o1), P(e, t0, y1, o1), P(e, t0, y1, o0)}}, {-e.ux, 0, -e.uz}, UVQ, shade(col, 0.88), STUCCO);
  };
  auto opening = [&](const Edge& e, double tc, double w, double y0, double h, double o, bool sill) {
    const double t0 = tc - w / 2, t1 = tc + w / 2;
    rect(e, t0 - FRAME, t1 + FRAME, y0 - FRAME, y0 + h + FRAME, o + FRAME_PROUD, frameCol);
    rect(e, t0, t1, y0, y0 + h, o + FRAME_PROUD + GLASS_PROUD, glass);
    rect(e, tc - FRAME / 2, tc + FRAME / 2, y0, y0 + h, o + FRAME_PROUD + GLASS_PROUD * 1.5, frameCol);
    if (sill) ebox(e, t0 - 0.12, t1 + 0.12, y0 - FRAME - SILL_H, y0 - FRAME, o, o + SILL_PROUD, frameCol);
  };

  std::vector<double> topInset;
  for (const Edge& e : edges) topInset.push_back(e.front ? setback(FLOORS - 1) : 0);
  for (int i = 0; i < n; i++) {
    const Edge& e = edges[i];
    const Edge& prev = edges[(i - 1 + n) % n]; const Edge& next = edges[(i + 1) % n];
    const int bays = (int)jsMax(1, jsRound(e.len / WIN_PITCH));
    const double pitch = e.len / bays;
    for (int k = 0; k < FLOORS; k++) {
      const double y0 = floorY(k), y1 = k == FLOORS - 1 ? H : floorY(k + 1);
      if (k == 0) {
        if (e.front) {
          const double o = -ARCADE_DEPTH;
          rect(e, 0, e.len, y0, y0 + SHOP_BAND, o, creamDark);
          rect(e, 0, e.len, y0 + SHOP_BAND, y1 - SHOP_HEAD, o + 0.03, shop);
          rect(e, 0, e.len, y1 - SHOP_HEAD, y1, o, shopFrame);
          const int nb = (int)jsMax(1, jsRound(e.len / PIER_PITCH));
          const double sp = e.len / nb;
          for (int j = 0; j <= nb; j++) {
            const double t = j * sp;
            ebox(e, std::max(0.0, t - PIER_W / 2), std::min(e.len, t + PIER_W / 2), y0, y1 - LINTEL_H, o, 0, pierCol);
            if (j < nb) rect(e, t + PIER_W / 2, t + sp - PIER_W / 2, y0 + SHOP_BAND, y1 - SHOP_HEAD, o + 0.1, shopFrame);
          }
          ebox(e, 0, e.len, y1 - LINTEL_H, y1, o, 0, creamDark);
        } else {
          rect(e, 0, e.len, y0, y1, 0, cream);
          rect(e, 0, e.len, y0 + SHOP_BAND, y1 - SHOP_HEAD, GLASS_PROUD, shop);
          rect(e, 0, e.len, y1 - SHOP_HEAD, y1, 0.02, shopFrame);
        }
        continue;
      }
      const double d = e.front ? setback(k) : 0;
      rect(e, 0, e.len, y0, y1, -d, cream);
      if (d > 0) {
        if (!prev.front) out.quad({{P(e, 0, y0, 0), P(e, 0, y0, -d), P(e, 0, y1, -d), P(e, 0, y1, 0)}}, {-e.ux, 0, -e.uz}, UVQ, shade(cream, 0.88), STUCCO);
        if (!next.front) out.quad({{P(e, e.len, y0, -d), P(e, e.len, y0, 0), P(e, e.len, y1, 0), P(e, e.len, y1, -d)}}, {e.ux, 0, e.uz}, UVQ, shade(cream, 0.88), STUCCO);
      }
      if (!e.front && k > 1) ebox(e, 0, e.len, y0 - STRING_H / 2, y0 + STRING_H / 2, 0, STRING_PROUD, creamDark);
      if (e.len < MIN_BAY) continue;
      for (int j = 0; j < bays; j++) {
        const double tc = (j + 0.5) * pitch;
        if (e.front && (j % 2 == 0)) opening(e, tc, DOOR_W, y0 + 0.05, DOOR_H, -d, false);
        else opening(e, tc, WIN_W, y0 + WIN_SILL, WIN_H, -d, true);
      }
    }
    if (e.front) {
      for (int k = 1; k < FLOORS; k++) {
        const double y0 = floorY(k);
        const double d = setback(k);
        const double outer = BALC_DEPTH;
        ebox(e, 0, e.len, y0 - SLAB_T, y0, -d, outer + SLAB_LIP, slabCol);
        const double ry = y0;
        const double o = outer;
        ebox(e, 0, e.len, ry + RAIL_H - RAIL_POST, ry + RAIL_H, o - RAIL_POST, o, rail);
        for (int b = 0; b < RAIL_BARS; b++) {
          const double y = ry + 0.12 + (b * (RAIL_H - 0.3)) / jsMax(1, RAIL_BARS);
          ebox(e, 0, e.len, y, y + RAIL_BAR, o - RAIL_BAR, o, rail);
        }
        const int np = (int)jsMax(1, jsRound(e.len / RAIL_PITCH));
        for (int j = 0; j <= np; j++) {
          const double t = (j * e.len) / np;
          ebox(e, std::max(0.0, t - RAIL_POST / 2), std::min(e.len, t + RAIL_POST / 2), ry, ry + RAIL_H, o - RAIL_POST, o, rail);
        }
        if (!prev.front) ebox(e, 0, RAIL_POST, ry, ry + RAIL_H, -d, o, rail);
        if (!next.front) ebox(e, e.len - RAIL_POST, e.len, ry, ry + RAIL_H, -d, o, rail);
      }
    }
    const double top = topInset[i];
    ebox(e, 0, e.len, H - CORNICE_H, H, -top, -top + CORNICE_PROUD, creamDark);
    ebox(e, 0, e.len, H, H + PARAPET_H, -top - PARAPET_T, -top, parCol);
  }

  Ring roofRing;
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i];
    const Edge& a = edges[(i - 1 + n) % n]; const Edge& b = edges[i];
    const double da = topInset[(i - 1 + n) % n], db = topInset[i];
    const double mx = a.nx + b.nx, mz = a.nz + b.nz;
    const double k = 1 + a.nx * b.nx + a.nz * b.nz;
    const double f = (da + db) / 2 / (k == 0 ? 1.0 : k);
    roofRing.push_back({p.x - mx * f, p.z - mz * f});
  }
  capPolygon(out, roofRing, H + 0.02, roofCol, 0);
}
}  // namespace lmf2
}  // namespace geo
