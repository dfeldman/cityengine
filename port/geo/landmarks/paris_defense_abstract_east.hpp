// landmarks/paris/defense-famous/works/abstractEast.ts — La Defense's east-end abstract works on the dalle (Esplanade, Reflets, Michelet,
// Corolles sectors): Lim's Point-Croissance, Morellet's Defonce, Venet's Lignes, Atila's Sculpteur de nuages, Jankovic's Traces, Caro's
// After Olympia, Lancelin's Cube Sphere Gold, Jakober's BC1, Bourgeat's Banc public, Philolaos's Nympheas and Oiseau mecanique.
// `// abstractEast.ts:N` tags. File-local helpers live in geo::abstract_east_ts; the builders are re-exported into geo at the end.
#pragma once
#include <cmath>
#include <vector>

#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "../models.hpp"
#include "fit.hpp"
#include "models.hpp"

namespace geo {

namespace abstract_east_ts {

// abstractEast.ts:14-25 dalle: the ground of the dalle at the model's middle (max over a few samples)
inline double dalle(const Fit& fit, double r = 0) {
  if (!fit.groundAt) return fit.grade.value_or(0);
  double m = -INFINITY;
  std::vector<P2> pts = r > 0 ? std::vector<P2>{{0, 0}, {r, 0}, {-r, 0}, {0, r}, {0, -r}} : std::vector<P2>{{0, 0}};
  for (const P2& p : pts) {
    const double v = fit.groundAt(p.x, p.z);
    if (std::isfinite(v)) m = jsMax(m, v);
  }
  return std::isfinite(m) ? m : fit.grade.value_or(0);
}

// abstractEast.ts:27-32 lifted: run a drawing, then lift what it drew by dy (the dalle's height)
template <class F>
inline void lifted(MeshBuilder& out, double dy, F draw) {
  const size_t from = out.positions.size();
  draw();
  for (size_t i = from; i < out.positions.size(); i += 3) out.positions[i + 1] += dy;
}

// abstractEast.ts:34-40 ball: a ball of radius r centred (cx, cy, cz), from stacked tapered prisms
inline void ball(MeshBuilder& out, double cx, double cy, double cz, double r, const Rgb& col, int bands = 8, int sides = 12) {
  for (int i = 0; i < bands; i++) {
    const double a0 = M_PI * (double(i) / bands) - M_PI / 2;
    const double a1 = M_PI * (double(i + 1) / bands) - M_PI / 2;
    prism(out, cx, cz, cy + r * jsSin(a0), cy + r * jsSin(a1), jsMax(0.001, r * jsCos(a0)), sides, col, FIXED, jsMax(0.001, r * jsCos(a1)),
          i == bands - 1);
  }
}

// abstractEast.ts:42-47 colours
inline const Rgb GRANITE = {0.5, 0.5, 0.5};
inline const Rgb BLACK = {0.1, 0.1, 0.11};
inline const Rgb MIRROR = {0.78, 0.8, 0.84};

// abstractEast.ts:47 rnd: small deterministic pseudo-random in [0,1)
inline double rnd(double i) {
  const double s = jsSin(i * 127.1 + 311.7) * 43758.5453;
  return s - std::floor(s);
}

// abstractEast.ts:50-54 Lim Dong-lak, Point - Croissance
constexpr double POINT_BALL = 1.25;
constexpr double POINT_STALK_W = 0.2;
inline const std::vector<V3> POINT_STALK = {{0.1, 2.2, 0}, {0.0, 3.0, 0.1}, {-0.35, 3.7, 0.1}, {-0.15, 4.3, 0}, {0.3, 4.8, 0}, {0.35, 5.3, 0.05}, {0.0, 5.6, 0.05}};

// abstractEast.ts:66-73 Morellet, La Defonce
constexpr double DEF_LEN = 25.5, DEF_W = 8.4, DEF_RISE = 8, DEF_BAR = 0.4, DEF_AXIS = 25.6;
constexpr double DEF_CX = 0.5, DEF_CZ = -12.5;
inline const Rgb DEF_COL = {0.27, 0.14, 0.14};
inline const double DEF_CROSS[3] = {0, 0.38, 1};

// abstractEast.ts:89-95 Venet, Doubles lignes indeterminees: yaw deg, tilt deg, rx, ry, spin offset
struct VenLoop { double yawD, tiltD, rx, ry; int sp; };
inline const VenLoop VEN_LOOPS[5] = {{0, 80, 3.0, 3.1, 0}, {40, 70, 2.8, 3.3, 1}, {95, 85, 3.2, 3.0, 2}, {140, 62, 2.6, 3.2, 3}, {65, 40, 3.4, 2.4, 4}};
constexpr double VEN_BAR = 0.38, VEN_PLATFORM = 5.2;

// abstractEast.ts:117-119 Atila, Le Sculpteur de nuages
constexpr double ATI_W = 8, ATI_D = 5, ATI_H = 4.6;
inline const Rgb ATI_COLS[7] = {{0.9, 0.72, 0.12}, {0.15, 0.32, 0.65}, {0.78, 0.2, 0.15}, {0.93, 0.5, 0.12}, {0.95, 0.95, 0.9}, {0.1, 0.12, 0.35}, {0.2, 0.55, 0.45}};
constexpr int ATI_NX = 5, ATI_NY = 3;

// abstractEast.ts:141-143 Jankovic, Dans les traces de nos peres
inline const Rgb JAN_RED = {0.55, 0.26, 0.19};
constexpr double JAN_LEG_H = 3.1;
constexpr int JAN_PAIRS = 2;

// abstractEast.ts:166-168 Caro, After Olympia
inline const Rgb CARO_RUST = {0.42, 0.25, 0.16};
inline const Rgb CARO_RUST2 = {0.5, 0.3, 0.19};
constexpr double CARO_LEN = 23, CARO_W = 2.6, CARO_BASE = 0.8, CARO_PEAK = 3.2;
constexpr int CARO_PIECES = 16;

// abstractEast.ts:188-191 Lancelin, Cube Sphere Gold
constexpr int CSG_N = 6;
constexpr double CSG_R = 0.27, CSG_PLINTH = 0.5;
inline const Rgb GOLD_SHINE = {0.92, 0.72, 0.2};

// abstractEast.ts:208-210 Jakober, BC1
constexpr double BC1_RX = 1.55, BC1_RZ = 1.2, BC1_H = 1.9, BC1_BAR = 0.14;
inline const Rgb BC1_COL = {0.16, 0.13, 0.12};

// abstractEast.ts:229-235 Bourgeat, Banc public
constexpr double BAN_L = 5.0, BAN_D = 1.25, BAN_SEAT_H = 1.15;
constexpr int BAN_SLATS = 4;
constexpr double BAN_BACK_H = 1.1;
inline const Rgb BAN_COL = {0.2, 0.55, 0.27};
inline const Rgb BAN_LEG = {0.9, 0.9, 0.87};

// abstractEast.ts:257-259 Philolaos, Les Nympheas
inline const P2 NYM_BASIN = {6.5, 3.2};
inline const V3 NYM_FLOWERS[3] = {{-1.7, 0, 0.8}, {0.5, 0.3, 1.0}, {2.2, -0.2, 0.7}};
constexpr int NYM_PETALS = 5;

// abstractEast.ts:276-279 Philolaos, L'Oiseau mecanique: x, z, height, lean x, lean z
struct Fin { double x, z, h, lx, lz; };
inline const Fin OIS_FINS[6] = {{-1.1, 0.3, 3.4, 0.5, 0.2}, {-0.2, -0.5, 4.3, 0.1, 0.4}, {0.7, 0.4, 3.8, -0.4, -0.3},
                                {1.5, -0.3, 2.9, -0.6, 0.2}, {0.1, 1.0, 2.4, 0.2, -0.6}, {-0.8, -1.0, 2.7, 0.5, 0.4}};

// abstractEast.ts:74-87 FRANCOIS MORELLET, LA DEFONCE: a rectangle of square-section dark-maroon steel bars, rising along the glass pavilion
inline void defonce(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 5), [&]() {
    const double a = (DEF_AXIS * M_PI) / 180, ux = jsCos(a), uz = jsSin(a), vx = -uz, vz = ux;
    auto P = [&](double s, double t) -> V3 {
      const double u = (s - 0.5) * DEF_LEN, v = t * DEF_W / 2;
      return {DEF_CX + u * ux + v * vx, s * DEF_RISE, DEF_CZ + u * uz + v * vz};
    };
    for (double t : {-1.0, 1.0}) strut(out, P(0, t), P(1, t), DEF_BAR, DEF_BAR, DEF_COL);
    for (double s : DEF_CROSS) strut(out, P(s, -1), P(s, 1), DEF_BAR, DEF_BAR, DEF_COL);
  });
}

// abstractEast.ts:96-115 BERNAR VENET, DOUBLES LIGNES INDETERMINEES: a tangle of thick black steel bands looping in space, on a stone platform
inline void venetLignes(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 8), [&]() {
    prism(out, 0, 0, 0, 0.3, VEN_PLATFORM, 24, GRANITE, FIXED);
    const int SEG = 28;
    for (const VenLoop& L : VEN_LOOPS) {
      const double f = (L.yawD * M_PI) / 180, th = (L.tiltD * M_PI) / 180;
      const V3 U = {jsCos(f), 0, jsSin(f)}, V = {-jsSin(f) * jsCos(th), jsSin(th), jsCos(f) * jsCos(th)};
      const double cy = 0.3 + L.ry * std::fabs(jsSin(th)) + 0.1;
      const double ox = (rnd(L.sp) - 0.5) * 1.6, oz = (rnd(L.sp + 9) - 0.5) * 1.6;
      bool hasPrev = false;
      V3 prev{};
      for (int i = 0; i <= SEG; i++) {
        const double t = (double(i) / SEG) * M_PI * 2;
        const V3 p = {ox + L.rx * jsCos(t) * U[0] + L.ry * jsSin(t) * V[0], cy + L.ry * jsSin(t) * V[1],
                      oz + L.rx * jsCos(t) * U[2] + L.ry * jsSin(t) * V[2]};
        if (hasPrev) strut(out, prev, p, VEN_BAR, VEN_BAR, BLACK);
        prev = p;
        hasPrev = true;
      }
    }
  });
}

// abstractEast.ts:120-137 ATILA, LE SCULPTEUR DE NUAGES: a tile-covered kiosk on the dalle, its faces patchworked in enamel colours
inline void sculpteurDeNuages(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 4), [&]() {
    box(out, 0, ATI_H / 2, 0, ATI_W / 2, ATI_H / 2, ATI_D / 2, {0.2, 0.22, 0.3}, FIXED);
    int n = 0;
    for (int face : {0, 1, 2, 3}) {
      const bool alongX = face < 2;
      const double L = alongX ? ATI_W : ATI_D, s = face % 2 ? -1 : 1;
      const int cols = (int)jsRound(ATI_NX * L / ATI_W) + 1;
      for (int i = 0; i < cols; i++)
        for (int j = 0; j < ATI_NY; j++) {
          const Rgb c = ATI_COLS[(int)std::floor(rnd(n++) * 7)];
          const double w = L / cols, h = ATI_H / ATI_NY;
          const double a = -L / 2 + (i + 0.5) * w, y = (j + 0.5) * h;
          if (alongX) box(out, a, y, s * (ATI_D / 2 + 0.03), w / 2 * 0.98, h / 2 * 0.98, 0.03, c, FIXED);
          else box(out, s * (ATI_W / 2 + 0.03), y, a, 0.03, h / 2 * 0.98, w / 2 * 0.98, c, FIXED);
        }
    }
  });
}

// abstractEast.ts:144-163 JOZEF JANKOVIC, DANS LES TRACES DE NOS PERES: two pairs of red-brown legs and feet on a stone plinth, a child between
inline void tracesDeNosPeres(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 4), [&]() {
    box(out, 0, 0.25, 0, 2.0, 0.25, 1.1, GRANITE, FIXED);
    for (int k = 0; k < JAN_PAIRS; k++) {
      const double z = (k - (JAN_PAIRS - 1) / 2.0) * 0.01, x0 = (k ? 1.0 : -1.0) * 0.0;
      for (double s : {-1.0, 1.0}) {
        const double x = x0 + s * 0.62;
        box(out, x, 0.6, z + 0.35, 0.3, 0.1, 0.55, JAN_RED, FIXED);                    // foot
        prism(out, x, z, 0.5, 0.5 + JAN_LEG_H, 0.42, 10, JAN_RED, FIXED, 0.5);          // leg, swelling to the thigh
      }
      box(out, x0, 0.5 + JAN_LEG_H, z, 1.2, 0.18, 0.5, JAN_RED, FIXED);                 // hips
      // child climbing between: torso and raised arm
      prism(out, x0, z + 0.15, 0.8, 2.6, 0.26, 8, JAN_RED, FIXED, 0.3);
      strut(out, {x0, 2.5, z + 0.15}, {x0 + 0.35, 3.9, z + 0.1}, 0.18, 0.18, JAN_RED);
      ball(out, x0 - 0.1, 2.8, z + 0.15, 0.22, JAN_RED, 4, 8);
    }
  });
}

// abstractEast.ts:172-186 ANTHONY CARO, AFTER OLYMPIA: a long steel slab base with rolled plates and sheets peaking in the middle
inline void afterOlympia(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 4), [&]() {
    box(out, 0, CARO_BASE / 2, 0, CARO_LEN / 2, CARO_BASE / 2, CARO_W / 2, CARO_RUST, FIXED);
    for (int i = 0; i < CARO_PIECES; i++) {
      const double t = (i + 0.5) / CARO_PIECES * 2 - 1;
      const double h = 0.8 + (CARO_PEAK - 0.8) * (1 - std::fabs(t)) * (0.7 + 0.5 * rnd(i));
      const double x = t * (CARO_LEN / 2 - 1.2), z = (rnd(i + 20) - 0.5) * (CARO_W - 0.8);
      const Rgb c = i % 2 ? CARO_RUST2 : CARO_RUST;
      const int kind = i % 3;
      if (kind == 0) prism(out, x, z, CARO_BASE, CARO_BASE + h, 0.3 + 0.15 * rnd(i + 5), 10, c, FIXED);
      else if (kind == 1) box(out, x, CARO_BASE + h / 2, z, 0.08, h / 2, 0.5 + 0.3 * rnd(i + 7), c, FIXED);
      else strut(out, {x - 0.7, CARO_BASE + 0.1, z}, {x + 0.7, CARO_BASE + h, z + (rnd(i + 3) - 0.5)}, 0.9, 0.1, c);
    }
  });
}

// abstractEast.ts:192-206 CYRIL LANCELIN, CUBE SPHERE GOLD: a cube of mirror-gold balls, hollowed in all three directions
inline void cubeSphereGold(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 2), [&]() {
    const double e = CSG_N * CSG_R * 2;
    box(out, 0, CSG_PLINTH / 2, 0, e / 2 + 0.3, CSG_PLINTH / 2, e / 2 + 0.3, GRANITE, FIXED);
    const int lo = (int)std::floor(CSG_N / 2.0) - 1, hi = CSG_N - lo - 1;
    auto inner = [&](int k) { return k >= lo && k <= hi; };
    for (int i = 0; i < CSG_N; i++)
      for (int j = 0; j < CSG_N; j++)
        for (int k = 0; k < CSG_N; k++) {
          if (((int)inner(i) + (int)inner(j) + (int)inner(k)) >= 2) continue;
          ball(out, -e / 2 + CSG_R + i * CSG_R * 2, CSG_PLINTH + CSG_R + j * CSG_R * 2, -e / 2 + CSG_R + k * CSG_R * 2, CSG_R, GOLD_SHINE, 4, 8);
        }
  });
}

// abstractEast.ts:211-227 BEN JAKOBER, BC1: a dark open-lattice dome of bent rings on a pale stone slab
inline void bc1Jakober(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 2), [&]() {
    box(out, 0, 0.1, 0, 2.6, 0.1, 2.6, {0.78, 0.76, 0.7}, FIXED);
    const double y0 = 0.25;
    const int RINGS = 5, MER = 10, SEG = 16;
    auto at = [&](double lat, double lon) -> V3 {
      return {BC1_RX * jsCos(lat) * jsCos(lon), y0 + BC1_H * jsSin(lat), BC1_RZ * jsCos(lat) * jsSin(lon)};
    };
    for (int r = 0; r < RINGS; r++) {
      const double lat = ((r + 0.4) / RINGS) * (M_PI / 2) * 0.95;
      for (int i = 0; i < SEG; i++) strut(out, at(lat, (double(i) / SEG) * M_PI * 2), at(lat, (double(i + 1) / SEG) * M_PI * 2), BC1_BAR, BC1_BAR, BC1_COL);
    }
    for (int m = 0; m < MER; m++) {
      const double lon = (double(m) / MER) * M_PI * 2 + 0.2;
      for (int r = 0; r < 6; r++)
        strut(out, at((double(r) / 6) * (M_PI / 2), lon), at((double(r + 1) / 6) * (M_PI / 2), lon), BC1_BAR, BC1_BAR, BC1_COL);
    }
  });
}

// abstractEast.ts:236-254 LILIAN BOURGEAT, BANC PUBLIC: a green-slatted bench on white legs, about 5 m long
inline void bancPublic(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 4), [&]() {
    for (double sx : {-1.0, 1.0}) {
      const double x = sx * (BAN_L / 2 - 0.45);
      for (double sz : {-1.0, 1.0}) box(out, x, BAN_SEAT_H / 2, sz * (BAN_D / 2 - 0.12), 0.07, BAN_SEAT_H / 2, 0.07, BAN_LEG, FIXED);
      strut(out, {x, BAN_SEAT_H, -BAN_D / 2 + 0.1}, {x, BAN_SEAT_H + BAN_BACK_H, -BAN_D / 2 - 0.25}, 0.14, 0.14, BAN_LEG);
    }
    for (int i = 0; i < BAN_SLATS; i++) {
      const double z = -BAN_D / 2 + 0.15 + (double(i) / (BAN_SLATS - 1)) * (BAN_D - 0.3);
      box(out, 0, BAN_SEAT_H + 0.05, z, BAN_L / 2, 0.05, 0.13, BAN_COL, FIXED);
    }
    for (int i = 0; i < 3; i++) {
      const double t = (i + 0.5) / 3;
      box(out, 0, BAN_SEAT_H + 0.25 + t * (BAN_BACK_H - 0.35), -BAN_D / 2 - t * 0.25 + 0.08, BAN_L / 2, 0.13, 0.04, BAN_COL, FIXED);
    }
  });
}

// abstractEast.ts:260-274 PHILOLAOS, LES NYMPHEAS: folded stainless-steel flowers in a raised concrete trough of water
inline void nympheasPhilolaos(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 4), [&]() {
    const double bx = NYM_BASIN.x, bz = NYM_BASIN.z;
    box(out, 0, 0.35, 0, bx / 2, 0.35, bz / 2, {0.6, 0.6, 0.58}, FIXED);
    box(out, 0, 0.72, 0, bx / 2 - 0.35, 0.02, bz / 2 - 0.35, {0.38, 0.55, 0.62}, FIXED);
    for (const V3& fl : NYM_FLOWERS) {
      const double x = fl[0], z = fl[1], sc = fl[2];
      for (int p = 0; p < NYM_PETALS; p++) {
        const double a = (double(p) / NYM_PETALS) * M_PI * 2 + x;
        const double dx = jsCos(a), dz = jsSin(a);
        strut(out, {x + dx * 0.1, 0.8, z + dz * 0.1}, {x + dx * 1.2 * sc, 0.8 + 0.9 * sc, z + dz * 1.2 * sc}, 0.7 * sc, 0.04, MIRROR);
      }
    }
  });
}

// abstractEast.ts:280-292 PHILOLAOS, L'OISEAU MECANIQUE: a cluster of big tilted stainless sails of unequal height from a low planter
inline void oiseauMecanique(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 2), [&]() {
    box(out, 0, 0.2, 0, 2.6, 0.2, 2.0, GRANITE, FIXED);
    for (const Fin& F : OIS_FINS) {
      const int N = 5;
      for (int s = 0; s < N; s++) {
        const double t0 = double(s) / N, t1 = double(s + 1) / N;
        prism(out, F.x + F.lx * t0 * F.h * 0.3, F.z + F.lz * t0 * F.h * 0.3, 0.4 + t0 * F.h, 0.4 + t1 * F.h, 0.85 * (1 - 0.8 * t0), 10, MIRROR,
              FIXED, 0.85 * (1 - 0.8 * t1), s == 0);
      }
    }
  });
}

// abstractEast.ts:50-65 LIM DONG-LAK, POINT - CROISSANCE: a mirror-polished stainless sphere with a thin black wavy stalk
inline void pointCroissance(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 3), [&]() {
    ball(out, 0, POINT_BALL, 0, POINT_BALL, MIRROR, 10, 16);
    for (size_t i = 0; i + 1 < POINT_STALK.size(); i++) {
      const double w = POINT_STALK_W * (1 - 0.6 * double(i) / POINT_STALK.size());
      strut(out, POINT_STALK[i], POINT_STALK[i + 1], w, w, BLACK);
    }
  });
}

}  // namespace abstract_east_ts

// the builders' public names, in geo
using abstract_east_ts::afterOlympia;
using abstract_east_ts::bancPublic;
using abstract_east_ts::bc1Jakober;
using abstract_east_ts::cubeSphereGold;
using abstract_east_ts::defonce;
using abstract_east_ts::nympheasPhilolaos;
using abstract_east_ts::oiseauMecanique;
using abstract_east_ts::sculpteurDeNuages;
using abstract_east_ts::tracesDeNosPeres;
using abstract_east_ts::venetLignes;
using abstract_east_ts::pointCroissance;

}  // namespace geo
