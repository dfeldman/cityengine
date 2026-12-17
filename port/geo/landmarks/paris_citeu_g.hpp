// landmarks/paris/citeu/maison-{suede,portugal,japon}.ts. `// file.ts:N` tags. block() is batch2_tag::block, qualified at every call.
// Names live in geo::citeu_g_ts.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_batch2_fronts.hpp"

namespace geo {
namespace citeu_g_ts {

using palaces::rectOn;
using Box = std::array<double, 4>;

namespace suede {
// maison-suede.ts:9-27
inline const Rgb RENDER = hex("#e6dfcc"), BASE = hex("#b8b09c"), FRAME = hex("#f4f2ec"), GLASS = hex("#2e3438");
inline const Rgb TILE = hex("#7a4a36"), SLATE = hex("#3c3a3c"), SHUTTER = hex("#2e5a9a"), PLAQUE = hex("#7a2a22");
inline const double stucco = surfaceTag("stucco");
constexpr double HX = 8.0, HZ = 8.7, PX = 4.45, PD = 1.9;
constexpr double FL = 3.1, LEVELS = 4, PLINTH = 0.5;
constexpr double ROOF_H = 6.2, EAVE = 0.5, PROJ_ROOF_H = 5.2, CORNICE = 0.3;
constexpr double WIN_W = 1.15, WIN_H = 1.6, SILL = 0.8, FR = 0.1, SHUT_W = 0.55;
constexpr int WING_BAYS = 2, MID_BAYS = 3, SIDE_BAYS = 5, BACK_BAYS = 5;
constexpr double DOOR_W = 1.4, DOOR_H = 2.5, OCU_W = 1.1, OCU_X = 1.6;
constexpr double DORM_W = 1.6, DORM_H = 1.3, DORM_ROOF = 0.7, DORM_IN = 2.0;

// maison-suede.ts:29
inline void windowOn(MeshBuilder& out, Face f, double plane, double t, double y, bool shutters) {
  rectOn(out, f, plane, t - WIN_W / 2 - FR, t + WIN_W / 2 + FR, y - FR, y + WIN_H + FR, FRAME, 0.05);
  rectOn(out, f, plane, t - WIN_W / 2, t + WIN_W / 2, y, y + WIN_H, GLASS, 0.07);
  if (!shutters) return;
  const double s0 = WIN_W / 2 + FR + 0.05;
  rectOn(out, f, plane, t - s0 - SHUT_W, t - s0, y - 0.1, y + WIN_H + 0.1, SHUTTER, 0.08);
  rectOn(out, f, plane, t + s0, t + s0 + SHUT_W, y - 0.1, y + WIN_H + 0.1, SHUTTER, 0.08);
}
// maison-suede.ts:37
inline void row(MeshBuilder& out, Face f, double plane, const std::vector<double>& ts, double g, const std::function<bool(double, int)>& skip = nullptr) {
  for (double t : ts) for (int s = 0; s < LEVELS; s++) {
    if (skip && skip(t, s)) continue;
    windowOn(out, f, plane, t, g + PLINTH + s * FL + SILL, s == 0);
  }
}
// maison-suede.ts:43
inline std::vector<double> spread(double a, double b, int n) {
  std::vector<double> v;
  for (int i = 0; i < n; i++) v.push_back(a + ((b - a) * (i + 0.5)) / n);
  return v;
}
// maison-suede.ts:44
inline void dormer(MeshBuilder& out, Face f, double x, double z, double y) {
  batch2_tag::block(out, x - DORM_W / 2, x + DORM_W / 2, z - DORM_W / 2, z + DORM_W / 2, y, y + DORM_H, FRAME, stucco);
  const double plane = f == Face::mx ? x - DORM_W / 2 : f == Face::px ? x + DORM_W / 2 : f == Face::pz ? z + DORM_W / 2 : z - DORM_W / 2;
  const double t = f == Face::mx || f == Face::px ? z : x;
  rectOn(out, f, plane, t - 0.5, t + 0.5, y + 0.2, y + DORM_H - 0.2, GLASS, 0.05);
  palaces::hipRoof(out, x - DORM_W / 2, x + DORM_W / 2, z - DORM_W / 2, z + DORM_W / 2, y + DORM_H, DORM_ROOF, SLATE, 0.15);
}
}  // namespace suede

// maison-suede.ts:51
inline void maisonSuede(MeshBuilder& out, const Fit& fit) {
  using namespace suede;
  const double g = fit.grade.value_or(0), eaves = g + PLINTH + LEVELS * FL, fz = -HZ - PD;
  batch2_tag::block(out, -HX - 0.05, HX + 0.05, -HZ - 0.05, HZ + 0.05, g - 0.3, g + PLINTH, BASE, stucco);
  batch2_tag::block(out, -HX, HX, -HZ, HZ, g + PLINTH, eaves, RENDER, stucco);
  batch2_tag::block(out, -PX - 0.05, PX + 0.05, fz - 0.05, -HZ, g - 0.3, g + PLINTH, BASE, stucco);
  batch2_tag::block(out, -PX, PX, fz, -HZ, g + PLINTH, eaves, RENDER, stucco);
  // a thin cornice under the eaves, then the roofs
  batch2_tag::block(out, -HX - 0.2, HX + 0.2, -HZ - 0.2, HZ + 0.2, eaves - CORNICE, eaves, FRAME, stucco);
  batch2_tag::block(out, -PX - 0.2, PX + 0.2, fz - 0.2, -HZ, eaves - CORNICE, eaves, FRAME, stucco);
  palaces::hipRoof(out, -HX, HX, -HZ, HZ, eaves, ROOF_H, TILE, EAVE);
  palaces::hipRoof(out, -PX, PX, fz, fz + 2 * PX, eaves, PROJ_ROOF_H, SLATE, EAVE);
  // the street front
  const auto wingT = spread(PX, HX, WING_BAYS);
  std::vector<double> both = wingT;
  for (double t : wingT) both.push_back(-t);
  row(out, Face::mz, -HZ, both, g);
  row(out, Face::mz, fz, spread(-PX, PX, MID_BAYS), g, [](double t, int s) { return std::fabs(t) < 0.1 && s == 0; });
  rectOn(out, Face::mz, fz, -DOOR_W / 2 - FR, DOOR_W / 2 + FR, g + PLINTH, g + PLINTH + DOOR_H + FR, FRAME, 0.05);
  rectOn(out, Face::mz, fz, -DOOR_W / 2, DOOR_W / 2, g + PLINTH, g + PLINTH + DOOR_H, GLASS, 0.07);
  rectOn(out, Face::mz, fz, -0.9, 0.9, g + PLINTH + DOOR_H + 0.3, g + PLINTH + FL + 0.1, PLAQUE, 0.07);
  // the two oculi in the projection's roof slope
  const double oz = fz + 1.0, oy = eaves + 0.6;
  for (double x : {-OCU_X, OCU_X}) {
    batch2_tag::block(out, x - OCU_W / 2 - 0.15, x + OCU_W / 2 + 0.15, oz, oz + 1.2, eaves, oy + OCU_W + 0.2, FRAME, stucco);
    palaces::archOn(out, Face::mz, oz, x, oy, OCU_W, OCU_W, GLASS, 0.05);
  }
  // the sides and the garden face
  row(out, Face::mx, -HX, spread(-HZ, HZ, SIDE_BAYS), g);
  row(out, Face::px, HX, spread(-HZ, HZ, SIDE_BAYS), g);
  row(out, Face::pz, HZ, spread(-HX, HX, BACK_BAYS), g);
  // dormers on the garden and side slopes
  const double dy = eaves + 0.4;
  for (double x : spread(-HX + 2, HX - 2, 4)) dormer(out, Face::pz, x, HZ - DORM_IN, dy);
  for (double z : {-2.5, 2.5}) {
    dormer(out, Face::mx, -HX + DORM_IN, z, dy);
    dormer(out, Face::px, HX - DORM_IN, z, dy);
  }
}

namespace portugal {
// maison-portugal.ts:9-26
inline const Rgb CONC = hex("#8e9193"), ATTIC = hex("#a2a5a7"), GLASS = hex("#2e3437"), FRAME = hex("#6d7174");
inline const Rgb GOLD = hex("#9a7836"), GOLD_D = hex("#7a5c26"), BOX = hex("#3d6763"), FLAT = hex("#8a8c8c");
inline const double conc = surfaceTag("concrete"), metal = surfaceTag("metal"), glass = surfaceTag("glass");
inline const Box NORTH = {-33.7, -5.5, -1, 11.5}, HALL = {-33.7, -9.6, -17.2, -1}, GBOX = {-9.6, 5.6, -15.2, -4.9};
inline const Box KNEE = {-9.6, 4, -4.9, 10.5};
constexpr double WING_L = 35, WING_D = 9.6, WING_ANG = -11.5 * M_PI / 180, WING_X = 14.6, WING_Z = 8.2;
constexpr double LEVELS = 5, FL = 2.9, GF = 3.3, ATTIC_H = 2.8, ATTIC_IN = 1.5, PARAPET = 0.6;
constexpr double BAY = 3.0, WIN_W = 1.5, WIN_H = 1.45, SILL = 0.85;
constexpr double HALL_H = 8.2, BOX_H = 6.0, DIAMOND = 2.6;
struct Span { double plane, a, c; };
// maison-portugal.ts:28
inline Span span(Face f, const Box& b) {
  return f == Face::mz ? Span{b[2], b[0], b[1]} : f == Face::pz ? Span{b[3], b[0], b[1]} : f == Face::mx ? Span{b[0], b[2], b[3]} : Span{b[1], b[2], b[3]};
}
// maison-portugal.ts:31 a concrete slab
inline void slab(MeshBuilder& out, const Box& b, double g, const std::vector<Face>& faces, bool attic = true) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], top = g + GF + (LEVELS - 1) * FL;
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, top, CONC, conc);
  batch2_tag::block(out, x0 - 0.1, x1 + 0.1, z0 - 0.1, z1 + 0.1, top, top + PARAPET, ATTIC, conc);
  if (attic) {
    const double i = ATTIC_IN;
    batch2_tag::block(out, x0 + i, x1 - i, z0 + i, z1 - i, top, top + ATTIC_H, ATTIC, conc);
    batch2_tag::block(out, x0 + i - 0.3, x1 - i + 0.3, z0 + i - 0.3, z1 - i + 0.3, top + ATTIC_H, top + ATTIC_H + 0.3, FRAME, conc);
  }
  for (Face f : faces) {
    const Span sp = span(f, b);
    const double n = jsMax(1, std::floor((sp.c - sp.a) / BAY));
    for (int s = 0; s < LEVELS; s++) {
      const double y = s == 0 ? g + 1.0 : g + GF + (s - 1) * FL + SILL;
      for (int k = 0; k < n; k++) {
        const double t = sp.a + (sp.c - sp.a) * (k + 0.5) / n;
        rectOn(out, f, sp.plane, t - WIN_W / 2 - 0.12, t + WIN_W / 2 + 0.12, y - 0.12, y + WIN_H + 0.12, FRAME, 0.04);
        rectOn(out, f, sp.plane, t - WIN_W / 2, t + WIN_W / 2, y, y + WIN_H, GLASS, 0.07);
      }
    }
    if (attic) {
      const double ai = ATTIC_IN;
      const Span ap = span(f, {x0 + ai, x1 - ai, z0 + ai, z1 - ai});
      rectOn(out, f, ap.plane, ap.a + 0.8, ap.c - 0.8, top + 0.8, top + ATTIC_H - 0.5, GLASS, 0.05);
    }
  }
}
// maison-portugal.ts:58 the low gold hall
inline void hall(MeshBuilder& out, double g) {
  const double x0 = HALL[0], x1 = HALL[1], z0 = HALL[2], z1 = HALL[3], y = g + HALL_H;
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, y, GOLD, metal);
  batch2_tag::block(out, x0 + 0.3, x1 - 0.3, z0 + 0.3, z1 - 0.3, y, y + 0.05, FLAT);
  for (Face f : {Face::mz, Face::mx, Face::px}) {
    const Span sp = span(f, HALL);
    const double n = std::floor((sp.c - sp.a) / DIAMOND), rows = std::floor(HALL_H / DIAMOND);
    for (int r = 0; r < rows; r++) {
      const double off = r % 2 ? DIAMOND / 2 : 0, yy = g + 0.3 + r * DIAMOND;
      for (int k = 0; k < n; k++) {
        const double t = sp.a + off + k * DIAMOND + DIAMOND * 0.25;
        if (t + DIAMOND * 0.5 > sp.c) continue;
        rectOn(out, f, sp.plane, t, t + DIAMOND * 0.5, yy + DIAMOND * 0.25, yy + DIAMOND * 0.75, GOLD_D, 0.05);
      }
    }
  }
  // the dark doorway on the front
  rectOn(out, Face::mz, z0, -14.5, -11.5, g, g + 4.2, GLASS, 0.08);
}
// maison-portugal.ts:78 the glazed entrance box
inline void glassBox(MeshBuilder& out, double g) {
  const double x0 = GBOX[0], x1 = GBOX[1], z0 = GBOX[2], z1 = GBOX[3], y = g + BOX_H;
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, y, BOX, glass);
  batch2_tag::block(out, x0 - 0.15, x1 + 0.15, z0 - 0.15, z1 + 0.15, y - 0.4, y, FRAME, metal);
  for (Face f : {Face::mz, Face::px}) {
    const Span sp = span(f, GBOX);
    for (double t = sp.a + 1.6; t < sp.c; t += 1.6) rectOn(out, f, sp.plane, t - 0.06, t + 0.06, g, y - 0.4, FRAME, 0.05);
  }
}
}  // namespace portugal

// maison-portugal.ts:86
inline void maisonPortugal(MeshBuilder& out, const Fit& fit) {
  using namespace portugal;
  const double g = fit.grade.value_or(0);
  slab(out, NORTH, g, {Face::mx, Face::pz, Face::mz});
  slab(out, KNEE, g, {Face::mz}, false);
  MeshBuilder w;
  slab(w, {-WING_L / 2, WING_L / 2, -WING_D / 2, WING_D / 2}, g, {Face::mz, Face::pz, Face::px});
  placed(out, w, WING_ANG, WING_X, WING_Z);
  hall(out, g);
  glassBox(out, g);
}

namespace japon {
// maison-japon.ts:9-35
inline const Rgb WALL = hex("#e6d9b4"), TIMBER = hex("#6b5440"), TILE = hex("#5f646b"), GLASS = hex("#2f363d");
inline const Rgb GABLE_C = hex("#efe8d6");
inline const double stucco = surfaceTag("stucco");
constexpr double FL = 3.1, BAND = 0.35, WIN_W = 1.3, WIN_H = 1.6, BAY = 3.4;
inline const Box BASE = {-10.4, 13.6, -7.5, 19.5};
inline const Box NOTCH = {-10.4, -8.5, -7.5, 6.9};
struct Tier { Box b; double floors, over, pent; };
inline const std::array<Tier, 3> TIERS = {{
  {BASE, 4, 1.6, 1.4},
  {{-6.5, 9.5, -4.5, 15.5}, 1, 1.4, 1.2},
  {{-3.5, 6.5, -2.0, 11.5}, 1, 1.2, 1.0},
}};
constexpr double CROWN_H = 5.5, CROWN_OVER = 1.2;
constexpr double HAFU_W = 9, HAFU_H = 3.2;
inline const Box PORCH = {0.2, 5.3, -11.2, -7.5};
constexpr double PORCH_H = 3.6, PORCH_ROOF = 2.2, POST = 0.35;
struct FR { Face f; double plane, t0, t1; };
// maison-japon.ts:36
inline std::array<FR, 4> faces(const Box& b) {
  return {{{Face::mz, b[2], b[0], b[1]}, {Face::pz, b[3], b[0], b[1]}, {Face::mx, b[0], b[2], b[3]}, {Face::px, b[1], b[2], b[3]}}};
}
// maison-japon.ts:40 a rendered box of storeys with a timber band at each floor and windows in bays
inline double storeys(MeshBuilder& out, const Box& b, double y0, double floors, const std::function<bool(Face, double)>& skip = nullptr) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3], y1 = y0 + floors * FL;
  batch2_tag::block(out, x0, x1, z0, z1, y0, y1, WALL, stucco);
  for (int s = 0; s <= floors; s++) {
    const double y = y0 + s * FL;
    batch2_tag::block(out, x0 - 0.05, x1 + 0.05, z0 - 0.05, z1 + 0.05, jsMax(y0, y - BAND), jsMax(y0 + BAND, y), TIMBER);
  }
  for (const FR& r : faces(b)) {
    const double n = jsMax(1, std::floor((r.t1 - r.t0 - 1) / BAY)), step = (r.t1 - r.t0) / n;
    for (int i = 0; i < n; i++) {
      const double t = r.t0 + step * (i + 0.5);
      if (skip && skip(r.f, t)) continue;
      for (int s = 0; s < floors; s++) {
        const double y = y0 + s * FL + 0.9;
        rectOn(out, r.f, r.plane, t - WIN_W / 2 - 0.12, t + WIN_W / 2 + 0.12, y - 0.12, y + WIN_H + 0.12, TIMBER, 0.04);
        rectOn(out, r.f, r.plane, t - WIN_W / 2, t + WIN_W / 2, y, y + WIN_H, GLASS, 0.07);
      }
    }
  }
  return y1;
}
// maison-japon.ts:63
inline void gableRoof(MeshBuilder& out, const Box& b, double y, double h, double over, bool alongX) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  if (alongX) roof(out, x0 - over, x1 + over, z0 - over, z1 + over, y, h, 0, (z1 - z0) / 2 + over, TILE);
  else roof(out, x0 - over, x1 + over, z0 - over, z1 + over, y, h, (x1 - x0) / 2 + over, 0, TILE);
}
}  // namespace japon

// maison-japon.ts:69
inline void maisonJapon(MeshBuilder& out, const Fit& fit) {
  using namespace japon;
  const double g = fit.grade.value_or(0);
  double y = g;
  for (size_t i = 0; i < TIERS.size(); i++) {
    const Box b = TIERS[i].b; const double floors = TIERS[i].floors, over = TIERS[i].over, pent = TIERS[i].pent;
    double top;
    if (i == 0) top = storeys(out, {NOTCH[1], b[1], b[2], b[3]}, y, floors, [](Face f, double t) { return f == Face::mz && t > PORCH[0] - 1 && t < PORCH[1] + 1; });
    else top = storeys(out, b, y, floors);
    if (i == 0) storeys(out, {b[0], NOTCH[1], NOTCH[3], b[3]}, y, floors);
    // the flared pent roof ringing the tier, its top tucked under the next tier
    const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
    const bool hasN = i + 1 < TIERS.size();
    const Box n = hasN ? TIERS[i + 1].b : Box{0, 0, 0, 0};
    const double ix = hasN ? jsMin(n[0] - x0, x1 - n[1]) + over : (x1 - x0) / 2 + over;
    const double iz = hasN ? jsMin(n[2] - z0, z1 - n[3]) + over : (z1 - z0) / 2 + over;
    if (hasN) roof(out, x0 - over, x1 + over, z0 - over, z1 + over, top - 0.1, pent, jsMax(0.5, ix * 0.5), jsMax(0.5, iz * 0.5), TILE);
    y = top + (hasN ? pent * 0.6 : 0);
  }
  // the crown: a steep gable with its end to the front, a pale gable face with windows
  const Box c = TIERS[TIERS.size() - 1].b;
  gableRoof(out, c, y, CROWN_H, CROWN_OVER, false);
  const double cx = (c[0] + c[1]) / 2, hw = (c[1] - c[0]) / 2;
  for (double z : {c[2], c[3]}) {
    const double s = z == c[2] ? -1 : 1;
    auto p = [&](double dx, double dy) -> V3 { return {cx + dx, y + dy, z + s * 0.05}; };
    const V3 t0 = p(-hw, 0), t1 = p(0, CROWN_H * hw / (hw + CROWN_OVER)), t2 = p(hw, 0);
    out.quad({t0, t2, t1, t1}, V3{0, 0, s}, {V2{0, 0}, V2{1, 0}, V2{0.5, 1}, V2{0.5, 1}}, GABLE_C, 0);
    rectOn(out, s < 0 ? Face::mz : Face::pz, z, cx - 2.2, cx + 2.2, y + 0.6, y + 1.9, GLASS, 0.1);
  }
  // the hafu: a gable on the front of the first pent roof, centred on the second tier's front
  const Box t1 = TIERS[1].b; const double top0 = g + TIERS[0].floors * FL;
  const double hx = (t1[0] + t1[1]) / 2, hz = BASE[2] - TIERS[0].over * 0.3;
  batch2_tag::block(out, hx - HAFU_W / 2 + 0.6, hx + HAFU_W / 2 - 0.6, hz, t1[2], top0, top0 + 1.4, GABLE_C, stucco);
  roof(out, hx - HAFU_W / 2, hx + HAFU_W / 2, hz - 0.6, t1[2], top0 + 0.4, HAFU_H, HAFU_W / 2, 0, TILE);
  // the entrance porch
  const double px0 = PORCH[0], px1 = PORCH[1], pz0 = PORCH[2], pz1 = PORCH[3], yg = g + PORCH_H;
  for (double x : {px0 + POST, px1 - POST}) batch2_tag::block(out, x - POST, x + POST, pz0, pz0 + POST * 2, g, yg, TIMBER);
  batch2_tag::block(out, px0, px1, pz0, pz1, yg - 0.5, yg, TIMBER);
  batch2_tag::block(out, px0 - 0.6, px1 + 0.6, pz0 - 1.4, pz0, g, g + 0.45, WALL);
  roof(out, px0 - 0.7, px1 + 0.7, pz0 - 0.8, pz1, yg, PORCH_ROOF, (px1 - px0) / 2 + 0.7, 0, TILE);
  rectOn(out, Face::mz, BASE[2], px0 + 1, px1 - 1, g, g + 2.6, GLASS, 0.08);
}

}  // namespace citeu_g_ts

inline void maisonSuede(MeshBuilder& out, const Fit& fit) { citeu_g_ts::maisonSuede(out, fit); }
inline void maisonPortugal(MeshBuilder& out, const Fit& fit) { citeu_g_ts::maisonPortugal(out, fit); }
inline void maisonJapon(MeshBuilder& out, const Fit& fit) { citeu_g_ts::maisonJapon(out, fit); }

}  // namespace geo
