// landmarks/paris/defense-famous/works/abstractWest.ts — La Defense's west-end abstract works on the dalle: Takis's Signaux Lumineux,
// Serra's Slat, Buren's two installations, Miyawaki's Utsurohi, Philolaos's Les Cheminees, Bufalino's car on a lamp post.
// `// abstractWest.ts:N` tags. File-local helpers live in geo::abstract_west_ts.
#pragma once
#include <cmath>
#include <vector>

#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "../models.hpp"
#include "fit.hpp"
#include "models.hpp"

namespace geo {

namespace abstract_west_ts {

// abstractWest.ts:12 UV
// abstractWest.ts:15-26 dalle: the ground of the dalle at the model's middle, above the base (the max over a few samples)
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

// abstractWest.ts:28-33 lifted: run a drawing, then lift what it drew by dy (the dalle's height)
template <class F>
inline void lifted(MeshBuilder& out, double dy, F draw) {
  const size_t from = out.positions.size();
  draw();
  for (size_t i = from; i < out.positions.size(); i += 3) out.positions[i + 1] += dy;
}

// abstractWest.ts:35 rnd: deterministic 0..1 noise
inline double rnd(double n) {
  const double s = jsSin(n * 12.9898) * 43758.5453;
  return s - std::floor(s);
}

// abstractWest.ts:38-51 leaning: a flat plate from its bottom centre, width w along horizontal angle ang, thickness t across, h up,
// the top shifted by (lx, lz): a lean
inline void leaning(MeshBuilder& out, double x, double z, double ang, double w, double t, double h, double lx, double lz, const Rgb& col) {
  const double u0 = jsCos(ang), u1 = jsSin(ang);
  const double n0 = -u1, n1 = u0;
  auto P = [&](double a, double b, double top) -> V3 {
    return {x + u0 * a * w / 2 + n0 * b * t / 2 + lx * top, h * top, z + u1 * a * w / 2 + n1 * b * t / 2 + lz * top};
  };
  out.quad({{P(-1, 1, 0), P(1, 1, 0), P(1, 1, 1), P(-1, 1, 1)}}, {n0, 0, n1}, UVQ, col, FIXED);
  out.quad({{P(1, -1, 0), P(-1, -1, 0), P(-1, -1, 1), P(1, -1, 1)}}, {-n0, 0, -n1}, UVQ, col, FIXED);
  out.quad({{P(1, 1, 0), P(1, -1, 0), P(1, -1, 1), P(1, 1, 1)}}, {u0, 0, u1}, UVQ, col, FIXED);
  out.quad({{P(-1, -1, 0), P(-1, 1, 0), P(-1, 1, 1), P(-1, -1, 1)}}, {-u0, 0, -u1}, UVQ, col, FIXED);
  out.quad({{P(-1, 1, 1), P(1, 1, 1), P(1, -1, 1), P(-1, -1, 1)}}, {0, 1, 0}, UVQ, col, FIXED);
}

// abstractWest.ts:53-55 colours
inline const Rgb STEEL = {0.55, 0.57, 0.6};
inline const Rgb DARK = {0.2, 0.21, 0.23};
inline const Rgb WHITE = {0.93, 0.93, 0.92};

// abstractWest.ts:57-65 Takis, Signaux lumineux
inline const double SIG_AXIS = (55 * M_PI) / 180;   // OSM way 186981679's long axis, from +x toward +z
constexpr int SIG_ROWS = 3;
constexpr int SIG_PER_ROW[3] = {6, 5, 6};             // 17 signals in all (parisladefense.com)
constexpr double SIG_LEN = 22, SIG_ACROSS = 11;
constexpr double SIG_H0 = 6.5, SIG_H1 = 11.5;         // masts 6.5 to 11.5 m (artatsite, parisladefense)
inline const Rgb SIG_LAMPS[6] = {{1, 0.2, 0.15}, {1, 0.8, 0.1}, {0.2, 0.85, 0.3}, {0.2, 0.5, 1}, {0.95, 0.95, 0.95}, {0.9, 0.3, 0.9}};

// Serra, Slat
constexpr int SLAT_PLATES = 5;
constexpr double SLAT_R = 2.6, SLAT_H = 12, SLAT_W = 3.65, SLAT_T = 0.1, SLAT_LEAN = 1.2;
inline const Rgb CORTEN = {0.45, 0.24, 0.13};

// Buren, Le Carrefour aux 50 piliers
constexpr int PIL_COLS = 10, PIL_ROWS = 5;
constexpr double PIL_STEP = 2.7;
constexpr double PIL_W = 0.261, PIL_STRIPE = 0.087;
constexpr double PIL_H0 = 3.0, PIL_H1 = 3.0;

// Buren, La Ronde des manches a air
constexpr int RONDE_N = 16;
constexpr double RONDE_R = 15.28, RONDE_POLE = 10;
inline const Rgb RONDE_COLS[5] = {{0.85, 0.15, 0.15}, {0.1, 0.65, 0.65}, {0.15, 0.3, 0.75}, {1, 0.5, 0.1}, {0.2, 0.65, 0.3}};
constexpr double SOCK_LEN = 4.3, SOCK_R0 = 0.42, SOCK_R1 = 0.12;
constexpr int SOCK_RINGS = 8;

// Miyawaki, Utsurohi
inline const double UTS_AXIS = (62 * M_PI) / 180;
constexpr int UTS_ROWS = 3, UTS_PER_ROW = 10;
constexpr double UTS_LEN = 33, UTS_ACROSS = 14, UTS_R = 0.15, UTS_H0 = 3.5, UTS_H1 = 9;
inline const Rgb UTS_COL = {0.82, 0.86, 0.88};

// Philolaos, Les Cheminees
constexpr double CHIM_H_TBL[3][3] = {{0, 0, 6}, {1.9, 0.6, 4.5}, {0.9, -1.8, 7.5}};
constexpr double CHIM_R = 0.85;
inline const Rgb CHIM_PALE = {0.72, 0.74, 0.76};

// Bufalino, La voiture sur le lampadaire
constexpr double LAMP_H = 3.8;
inline const Rgb LAMP_COL = {0.3, 0.32, 0.35};

// abstractWest.ts:72-91 TAKIS, SIGNAUX LUMINEUX (1990): a field of slim steel rods, each topped with a bright lamp that flashes
inline void signauxLumineux(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 6), [&]() {
    const double c = jsCos(SIG_AXIS), s = jsSin(SIG_AXIS);
    int k = 0;
    for (int r = 0; r < SIG_ROWS; r++)
      for (int i = 0; i < SIG_PER_ROW[r]; i++, k++) {
        const double a = (((i + 0.5 + (rnd(k) - 0.5) * 0.4) / SIG_PER_ROW[r]) - 0.5) * SIG_LEN;
        const double b = ((double(r) / (SIG_ROWS - 1)) - 0.5) * SIG_ACROSS + (rnd(k + 50) - 0.5) * 1.2;
        const double x = a * c - b * s;
        const double z = a * s + b * c;
        const double h = SIG_H0 + (SIG_H1 - SIG_H0) * rnd(k + 9);
        prism(out, x, z, 0, h, 0.045, 6, STEEL, FIXED, 0.03);
        const Rgb col = SIG_LAMPS[k % 6];
        const Rgb col2 = SIG_LAMPS[(k * 5 + 2) % 6];
        box(out, x, h + 0.2, z, 0.2, 0.2, 0.2, col, EMIT);
        if (k % 3 == 0) prism(out, x, z, h + 0.4, h + 1.0, 0.28, 4, col2, EMIT, 0.02, true, M_PI / 4);
        else box(out, x, h + 0.6, z, 0.35, 0.02, 0.35, col2, EMIT);
      }
  });
}

// abstractWest.ts:105-114 RICHARD SERRA, SLAT (1983): five tall Cor-ten plates round a pentagon, each leaning
inline void slatSerra(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit), [&]() {
    for (int i = 0; i < SLAT_PLATES; i++) {
      const double a = (double(i) / SLAT_PLATES) * M_PI * 2 + 0.3;
      const double lean = i % 2 == 0 ? SLAT_LEAN : -SLAT_LEAN;
      leaning(out, jsCos(a) * SLAT_R, jsSin(a) * SLAT_R, a + M_PI / 2, SLAT_W, SLAT_T, SLAT_H, jsCos(a) * lean, jsSin(a) * lean,
              i % 2 ? Rgb{0.4, 0.21, 0.11} : CORTEN);
    }
  });
}

// abstractWest.ts:128-142 DANIEL BUREN, LE CARREFOUR AUX 50 PILIERS: fifty square pillars in 5 rows of 10, banded in white and dark stripes
inline void burenCarrefour(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 8), [&]() {
    int k = 0;
    for (int r = 0; r < PIL_ROWS; r++)
      for (int i = 0; i < PIL_COLS; i++, k++) {
        const double x = (i - (PIL_COLS - 1) / 2.0) * PIL_STEP;
        const double z = (r - (PIL_ROWS - 1) / 2.0) * PIL_STEP;
        const double h = PIL_H0 + (PIL_H1 - PIL_H0) * (0.5 + 0.5 * jsSin(k * 1.7 + r));
        const double hw = PIL_W / 2;
        box(out, x, h / 2, z, hw, h / 2, hw, DARK, FIXED);
        for (double f : {-1.0, 1.0})
          for (double j : {-1.0, 1.0}) {
            const double o = j * PIL_STRIPE;
            box(out, x + o, h / 2, z + f * (hw + 0.004), PIL_STRIPE / 2, h / 2, 0.004, WHITE, FIXED);
            box(out, x + f * (hw + 0.004), h / 2, z + o, 0.004, h / 2, PIL_STRIPE / 2, WHITE, FIXED);
          }
      }
  });
}

// abstractWest.ts:146-174 DANIEL BUREN, LA RONDE DES MANCHES A AIR: sixteen 10 m poles on a ring about 30 m across, each with a striped sock
inline void burenRonde(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, RONDE_R), [&]() {
    for (int i = 0; i < RONDE_N; i++) {
      const double a = (double(i) / RONDE_N) * M_PI * 2;
      const double x = jsCos(a) * RONDE_R;
      const double z = jsSin(a) * RONDE_R;
      prism(out, x, z, 0, RONDE_POLE, 0.07, 6, STEEL, FIXED, 0.045);
      const Rgb col = RONDE_COLS[i % 5];
      const double lean = 0.06 + 0.05 * (i % 3);   // each hangs a little off the vertical, toward the east
      for (int s = 0; s < SOCK_RINGS; s++) {
        const double t0 = double(s) / SOCK_RINGS, t1 = double(s + 1) / SOCK_RINGS;
        const double r0 = SOCK_R0 + (SOCK_R1 - SOCK_R0) * t0, r1 = SOCK_R0 + (SOCK_R1 - SOCK_R0) * t1;
        prism(out, x + 0.45 + lean * t0 * SOCK_LEN, z, RONDE_POLE - 0.2 - t1 * SOCK_LEN, RONDE_POLE - 0.2 - t0 * SOCK_LEN, r1, 8,
              s % 2 ? WHITE : col, FIXED, r0);
      }
    }
  });
}

// abstractWest.ts:191-214 AIKO MIYAWAKI, UTSUROHI: thirty linked columns, joined by steel rods (layout and heights guessed)
inline void utsurohiMiyawaki(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 8), [&]() {
    const double c = jsCos(UTS_AXIS), s = jsSin(UTS_AXIS);
    std::vector<std::vector<V3>> tops;
    for (int r = 0; r < UTS_ROWS; r++) {
      std::vector<V3> row;
      for (int i = 0; i < UTS_PER_ROW; i++) {
        const double a = ((double(i) / (UTS_PER_ROW - 1)) - 0.5) * UTS_LEN;
        const double b = ((double(r) / (UTS_ROWS - 1)) - 0.5) * UTS_ACROSS;
        const double x = a * c - b * s;
        const double z = a * s + b * c;
        const double h = UTS_H0 + (UTS_H1 - UTS_H0) * (0.5 + 0.5 * jsSin(i * 0.8 + r * 2.1));
        prism(out, x, z, 0, h, UTS_R, 8, UTS_COL, FIXED);
        row.push_back({x, h, z});
      }
      tops.push_back(row);
    }
    for (int r = 0; r < UTS_ROWS; r++)
      for (int i = 0; i < UTS_PER_ROW; i++) {
        if (i + 1 < UTS_PER_ROW) strut(out, tops[r][i], tops[r][i + 1], 0.04, 0.04, STEEL, FIXED, false);
        if (r + 1 < UTS_ROWS && i % 2 == 0) strut(out, tops[r][i], tops[r + 1][i], 0.04, 0.04, STEEL, FIXED, false);
      }
  });
}

// abstractWest.ts:216-237 PHILOLAOS, LES CHEMINEES: two clusters of three round stacks of unequal height
inline void cheminees(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit, 6), [&]() {
    const double OX[2] = {-5.5, 5.5}, OZ[2] = {1.5, -1.5}, FLIP[2] = {1, -1};
    for (int q = 0; q < 2; q++) {
      for (int m = 0; m < 3; m++) {
        const double dx = CHIM_H_TBL[m][0], dz = CHIM_H_TBL[m][1], h = CHIM_H_TBL[m][2];
        const double x = OX[q] + dx * FLIP[q];
        const double z = OZ[q] + dz * FLIP[q];
        prism(out, x, z, 0, h, CHIM_R, 12, CHIM_PALE, FIXED, CHIM_R * 0.8);
        prism(out, x, z, h - 0.02, h + 0.06, CHIM_R * 0.55, 12, DARK, FIXED);
      }
    }
  });
}

// abstractWest.ts:246-257 BENEDETTO BUFALINO, LA VOITURE SUR LE LAMPADAIRE: a white car, inverted, on a ~4 m lamp pole
inline void voitureLampadaireBufalino(MeshBuilder& out, const Fit& fit) {
  lifted(out, dalle(fit), [&]() {
    prism(out, 0, 0, 0, LAMP_H, 0.13, 8, LAMP_COL, FIXED, 0.09);
    prism(out, 0, 0, 0, 0.5, 0.2, 8, LAMP_COL, FIXED);
    const size_t from = out.positions.size();
    car(out);   // a white Peugeot 406, upside down on its roof: turned 180 deg about its long axis
    for (size_t i = from; i < out.positions.size(); i += 3) {
      out.positions[i] = -out.positions[i];
      out.positions[i + 1] = LAMP_H + 1.2 - out.positions[i + 1];
      out.normals[i] = -out.normals[i];
      out.normals[i + 1] = -out.normals[i + 1];
    }
  });
}

}  // namespace abstract_west_ts

using abstract_west_ts::signauxLumineux;
using abstract_west_ts::slatSerra;
using abstract_west_ts::burenCarrefour;
using abstract_west_ts::burenRonde;
using abstract_west_ts::utsurohiMiyawaki;
using abstract_west_ts::cheminees;
using abstract_west_ts::voitureLampadaireBufalino;

}  // namespace geo
