// landmarks/paris/palaces/decouverte.ts — decouverte (le Palais de la Decouverte, the Grand Palais west wing: colonnaded wings, portal and pavilions).
// Line-by-line; `// decouverte.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace decouverte_ts {

// decouverte.ts:8-13
constexpr double HX = 74.5;
constexpr double HZ = 26;
constexpr double CORNICE = 16.6;
constexpr double POD = 2.2;

inline ColumnOpts col(ColumnOrder o, ColumnTier t, const Rgb& trim, double heading) {
  ColumnOpts co;
  co.order = o;
  co.tier = t;
  co.trim = trim;
  co.heading = heading;
  return co;
}

// decouverte.ts:46 wing
inline void wing(MeshBuilder& out, double s, double WALL, double PZ, const palaces::Pal& p, const Rgb& frieze) {
  using palaces::F;
  using palaces::rectOn;
  // decouverte.ts:47-52
  const double X0 = 15.4;
  const double X1 = 61.2;
  const double n = 7;
  const double bay = (X1 - X0) / n;
  const double lo = s < 0 ? -X1 : X0;
  const double hi = s < 0 ? -X0 : X1;
  // decouverte.ts:54-61 the wall behind: a tall window to every bay, the frieze of colour over them
  for (int i = 0; i < n; i++) {
    const double x = lo + bay * (i + 0.5);
    rectOn(out, F::mz, WALL, x - 2.1, x + 2.1, POD + 0.8, 11.2, p.trim, 0.04);
    rectOn(out, F::mz, WALL, x - 1.75, x + 1.75, POD + 1, 11, p.glass, 0.07);
    rectOn(out, F::mz, WALL, x - 0.06, x + 0.06, POD + 1, 11, p.trim, 0.09);
    rectOn(out, F::mz, WALL, x - 1.75, x + 1.75, 7.2, 7.32, p.trim, 0.09);
  }
  // decouverte.ts:62-63
  rectOn(out, F::mz, WALL, lo, hi, 12, 14.4, frieze, 0.05);
  for (double x = lo; x < hi; x += 1.3) rectOn(out, F::mz, WALL, x + 0.1, x + 1, 12.3, 14.1, shade(frieze, 1.24 - (std::fmod(std::fabs(x) * 3, 5)) * 0.09), 0.07);
  // decouverte.ts:64-68 the columns, the entablature over them, the soffit of the walk
  for (int i = 0; i <= n; i++) {
    const double x = lo + bay * i;
    block(out, x - 0.82, x + 0.82, PZ - 0.82, PZ + 0.82, POD, POD + 0.9, shade(p.stone, 0.94));
    classicalColumn(out, x, PZ, POD + 0.9, 14.5, 0.62, p.stone, col(ColumnOrder::ionic, ColumnTier::mid, p.trim, M_PI));
  }
  // decouverte.ts:69-72
  palaces::slabOn(out, F::mz, PZ + 0.8, lo, hi, 14.5, CORNICE, 0.8, p.trim);
  rectOn(out, F::mz, PZ, lo, hi, 15.2, 15.3, p.deep, 0.03);
  block(out, lo, hi, PZ - 0.7, WALL, 14.45, 14.55, shade(p.stone, 0.72));
  block(out, lo, hi, PZ - 0.7, PZ - 0.3, POD, POD + 0.05, p.deep);
}

// decouverte.ts:75 pavilion
inline void pavilion(MeshBuilder& out, double s, const palaces::Pal& p) {
  using palaces::F;
  using palaces::rectOn;
  // decouverte.ts:76-79
  const double a = s < 0 ? -74.4 : 61.2;
  const double b = s < 0 ? -61.2 : 74.4;
  const double Z = -22.6;
  const double cx = (a + b) / 2;
  // decouverte.ts:80-81
  block(out, a, b, Z, 24, 0, CORNICE, p.stone);
  for (double y = 0.6; y < 10; y += 0.6) rectOn(out, F::mz, Z, a, b, y - 0.04, y + 0.04, p.deep, 0.03);
  // decouverte.ts:82-85
  palaces::archOn(out, F::mz, Z, cx, POD + 0.4, 4.6, 8.2, p.trim, 0.04);
  palaces::archOn(out, F::mz, Z, cx, POD + 0.6, 3.8, 7.6, shade(p.stone, 0.66), 0.07);
  palaces::statue(out, cx, Z - 0.3, POD + 0.6, 3.2, shade(p.stone, 0.95));
  rectOn(out, F::mz, Z, a + 1.2, b - 1.2, 12, 14.6, shade(p.stone, 0.94), 0.05);
  // decouverte.ts:86-89
  block(out, a - 0.3, b + 0.3, Z - 0.5, 24, CORNICE - 0.6, CORNICE + 0.5, p.trim);
  block(out, a + 0.5, b - 0.5, Z + 0.5, 24, CORNICE + 0.5, CORNICE + 2.4, shade(p.stone, 0.96));
  block(out, a + 0.3, b - 0.3, Z + 0.3, Z + 1.3, CORNICE + 2.4, CORNICE + 2.8, p.trim);
  block(out, a + 0.3, b - 0.3, Z + 1.3, 24, CORNICE + 2.4, CORNICE + 2.7, p.lead);
}

// decouverte.ts:92 portal
inline void portal(MeshBuilder& out, const palaces::Pal& p) {
  using palaces::F;
  using palaces::rectOn;
  // decouverte.ts:93-96
  const double FRONT = -24.2;
  const double W = 15.3;
  const double TOP = 19;
  const Rgb bronze = hex("#3f4a42");
  // decouverte.ts:97-98 the block
  block(out, -W, W, FRONT, -17, 0, TOP, p.stone);
  // decouverte.ts:99-103 the arch: the surround, the void, the door and its fanlight
  const double aw = 11.4;
  const palaces::Wall w = palaces::wallOn(out, P2{-W, FRONT}, P2{W, FRONT});
  w.arch(W, POD, aw + 1.6, 14.2, p.trim, 0.04);
  w.arch(W, POD, aw, 13.4, shade(p.glass, 0.82), 0.07);
  // decouverte.ts:104-107
  for (double t = -4.4; t <= 4.5; t += 2.2) rectOn(out, F::mz, FRONT, t - 0.09, t + 0.09, POD, POD + 8 + 4.6 * std::sqrt(std::max(0.0, 1 - (t / 5.7) * (t / 5.7))), hex("#3a3a36"), 0.09);
  rectOn(out, F::mz, FRONT, -5.7, 5.7, POD + 7.6, POD + 7.9, hex("#3a3a36"), 0.09);
  rectOn(out, F::mz, FRONT, -2.4, 2.4, POD, POD + 5.2, hex("#403c35"), 0.1);
  // decouverte.ts:108-109 the carved spandrels
  for (const double s : {-1.0, 1.0}) rectOn(out, F::mz, FRONT, s * 6.9 - 1, s * 6.9 + 1, 11.4, 15.2, shade(p.stone, 0.9), 0.05);
  // decouverte.ts:110-134 the pairs of columns either side
  for (const double s : {-1.0, 1.0}) {
    for (const double x : {s * 9.4, s * 12.4}) {
      block(out, x - 1, x + 1, FRONT - 2.2, FRONT - 0.2, POD, POD + 1.5, shade(p.stone, 0.93));
      classicalColumn(out, x, FRONT - 1.2, POD + 1.5, 15.7, 0.72, p.stone, col(ColumnOrder::corinthian, ColumnTier::near, p.trim, M_PI));
    }
    // decouverte.ts:116 the entablature broken forward over them
    block(out, s * 10.9 - 3.1, s * 10.9 + 3.1, FRONT - 2.4, FRONT, 15.7, 17.5, p.trim);
    // decouverte.ts:118-121 the great pylon standing over each pair, with its wreath
    block(out, s * 10.9 - 2.3, s * 10.9 + 2.3, FRONT - 1.2, FRONT + 2.4, 17.5, 25, shade(p.stone, 1.02));
    block(out, s * 10.9 - 2.7, s * 10.9 + 2.7, FRONT - 1.5, FRONT + 2.7, 24.6, 25.4, p.trim);
    rectOn(out, F::mz, FRONT - 1.2, s * 10.9 - 1.3, s * 10.9 + 1.3, 19.3, 22.8, shade(p.stone, 0.88), 0.04);
    // decouverte.ts:122-130 the bronze group before it, on its pedestal at the foot of the steps
    const double gx = s * 10.9;
    const double gz = FRONT - 5.2;
    block(out, gx - 1.7, gx + 1.7, gz - 1.5, gz + 1.5, 0, 2.8, shade(p.stone, 0.93));
    block(out, gx - 1.9, gx + 1.9, gz - 1.7, gz + 1.7, 2.8, 3.1, p.trim);
    block(out, gx - 0.45, gx + 0.45, gz - 1.25, gz + 1.25, 3.9, 5, bronze);
    prism(out, gx, gz - 1, 4.8, 6.4, 0.3, 6, bronze, 0, 0.18);
    prism(out, gx, gz + 0.2, 4.8, 7.2, 0.44, 6, bronze, 0, 0.25);
    for (const std::array<double, 2> dd : {std::array<double, 2>{-0.3, -1}, std::array<double, 2>{0.3, -1}, std::array<double, 2>{-0.3, 1}, std::array<double, 2>{0.3, 1}}) {
      block(out, gx + dd[0] - 0.12, gx + dd[0] + 0.12, gz + dd[1] - 0.12, gz + dd[1] + 0.12, 3.1, 4, bronze);
    }
  }
  // decouverte.ts:135-139 the attic between the pylons, sculpted panels, the cornice
  block(out, -W, W, FRONT, -17, TOP - 2.1, TOP - 1, p.trim);
  block(out, -8.6, 8.6, FRONT + 1, -17, TOP, 23.4, shade(p.stone, 1.01));
  rectOn(out, F::mz, FRONT + 1, -7.4, 7.4, 19.7, 22.3, shade(p.stone, 0.88), 0.05);
  block(out, -8.9, 8.9, FRONT + 0.7, -17, 23.4, 24.1, p.trim);
  // decouverte.ts:140-144 the steps
  for (int k = 0; k < 7; k++) {
    const double z = FRONT - 3.6 + k * 0.42;
    block(out, -6.4 - (6 - k) * 0.16, 6.4 + (6 - k) * 0.16, z, FRONT, 0, 0.31 * (k + 1), shade(p.stone, 0.96));
  }
}

// decouverte.ts:19 draw
inline void draw(MeshBuilder& out) {
  using palaces::F;
  using palaces::rectOn;
  // decouverte.ts:20-23
  const palaces::Pal p = palaces::palette("#d9cfb8", "#50565a");
  const Rgb frieze = hex("#8a7a58");
  const double WALL = -17;
  const double PZ = -21;
  // decouverte.ts:24-27 the body behind the colonnade and the podium under everything
  block(out, -71, 71, WALL, 24, 0, CORNICE - 0.2, p.stone);
  block(out, -74.5, 74.5, -23, -9, 0, POD, shade(p.stone, 0.95));
  for (double y = 0.55; y < POD; y += 0.55) rectOn(out, F::mz, -23, -74.5, 74.5, y - 0.03, y + 0.03, p.deep, 0.03);
  // decouverte.ts:28-29 the two wings
  for (const double s : {-1.0, 1.0}) wing(out, s, WALL, PZ, p, frieze);
  // decouverte.ts:30-34 the flat roof behind its balustrade, and the urns on it
  palaces::SideOpts so;
  so.sides = std::vector<F>{F::mz};
  so.h = 1;
  palaces::terrace(out, -71, 71, PZ - 0.7, 24, CORNICE + 0.5, p, so);
  block(out, -71, 71, PZ - 0.7, PZ + 0.8, CORNICE, CORNICE + 0.5, p.trim);
  block(out, -71, 71, PZ + 0.8, 24, CORNICE, CORNICE + 0.42, p.lead);
  for (const double s : {-1.0, 1.0}) for (double x = 20; x < 61; x += 8.25) prism(out, s * x, PZ - 0.5, CORNICE + 1.5, CORNICE + 2.7, 0.34, 8, shade(p.stone, 1.02), 0, 0.14);
  // decouverte.ts:35-36 the portal
  portal(out, p);
  // decouverte.ts:37-38 the end pavilions, standing forward, the plain wall with a niche
  for (const double s : {-1.0, 1.0}) pavilion(out, s, p);
  // decouverte.ts:39-40 the plain ends and back of the wing, a window to every bay
  for (double x = -66; x < 67; x += 6.6) rectOn(out, F::pz, 24, x - 1.3, x + 1.3, 3, 11, p.glass, 0.05);
}

}  // namespace decouverte_ts

// decouverte.ts:15 decouverte
inline void decouverte(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, decouverte_ts::HX, decouverte_ts::HZ, [](MeshBuilder& q) { decouverte_ts::draw(q); });
}

}  // namespace geo
