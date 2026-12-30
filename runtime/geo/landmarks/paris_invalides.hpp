// landmarks/paris/palaces/invalides.ts — the Hotel des Invalides (north front, cour d'honneur, Saint-Louis, side ranges). Line-by-line;
// `// invalides.ts:N`.
#pragma once
#include "../furniture_marks.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace invalides_ts {
using namespace palaces;

constexpr double HX = 136.8;   // invalides.ts:12
constexpr double HZ = 128.2;
// :19 The carriage gate under the frontispiece, opened through the north range into the cour d'honneur
inline constexpr Gate GATE{-3, 4.4, 7.0};

using R = std::array<double, 4>;

// :138 The trophy dormers along the north front: a stone lucarne, and on it a cuirass, a plumed helmet, flags behind.
inline void trophies(MeshBuilder& out, double t0, double t1, double plane, const Pal& p) {
  const double n = jsRound((t1 - t0) / 3.5);
  const double step = (t1 - t0) / n;
  const double z = plane + 1.0;
  for (int i = 0; i < n; i++) {
    const double x = t0 + step * (i + 0.5);
    block(out, x - 1.05, x + 1.05, z, z + 2.0, 20, 22.8, p.trim);
    rectOn(out, Face::mz, z, x - 0.6, x + 0.6, 20.3, 22.4, p.glass, 0.04);
    pedimentOn(out, Face::mz, z, x - 1.25, x + 1.25, 22.8, 0.55, 0.05, p.trim);
    // the trophy: a breastplate, the helmet and its crest, two banners crossed behind
    box(out, x, 23.9, z + 0.6, 0.55, 0.55, 0.3, p.trim, FIXED);
    prism(out, x, z + 0.6, 24.45, 25.2, 0.42, 8, p.trim, FIXED, 0.3);
    box(out, x, 25.45, z + 0.6, 0.07, 0.3, 0.32, p.trim, FIXED);
    box(out, x, 24.4, z + 1.0, 1.0, 0.75, 0.05, p.trim, FIXED);   // the banners spread behind
  }
}

// :156 The frontispiece: the arch through two storeys, the round-headed gable over the cornice, Louis XIV in its lunette.
inline void frontispiece(MeshBuilder& out, const Pal& p) {
  const double x0 = -13.0;
  const double x1 = 7.0;
  const double xm = (x0 + x1) / 2;
  const double z0 = -128.2;
  {
    RangeOpts o; o.eaves = 20; o.bay = 20; o.faces = std::vector<F>{Face::mz}; o.quoins = true; o.cornice = 0.8; o.gate = GATE;
    range(out, x0, x1, z0, -116, p, o);
  }
  // the round-headed gable rising into the roof, its barrel roof back to the ridge
  const double R_ = (x1 - x0) / 2;
  const int seg = 12;
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI;
    const double a1 = ((double)(i + 1) / seg) * M_PI;
    auto P = [&](double a, double r, double z) -> V3 { return {xm + jsCos(a) * r, 20 + jsSin(a) * r, z}; };
    out.quad({{P(a0, 0, z0), P(a0, R_, z0), P(a1, R_, z0), P(a1, 0, z0)}}, {0, 0, -1}, UVQ, p.stone, FIXED);
    const double am = (a0 + a1) / 2;
    out.quad({{P(a0, R_ + 0.4, z0 - 0.4), P(a1, R_ + 0.4, z0 - 0.4), P(a1, R_ + 0.4, -112), P(a0, R_ + 0.4, -112)}}, {jsCos(am), jsSin(am), 0}, UVQ, p.slate, FIXED);
    // the moulded archivolt round the gable
    out.quad({{P(a0, R_, z0 - 0.1), P(a0, R_ + 0.5, z0 - 0.1), P(a1, R_ + 0.5, z0 - 0.1), P(a1, R_, z0 - 0.1)}}, {0, 0, -1}, UVQ, p.trim, FIXED);
  }
  // the lunette: Louis XIV on horseback between Justice and Prudence, in relief on a darker ground
  const Rgb lun = shade(p.stone, 0.78);
  archOn(out, Face::mz, z0, xm, 14.8, 9.0, 9.6, lun, 0.08);
  box(out, xm, 18.0, z0 - 0.35, 2.0, 0.75, 0.3, p.trim, FIXED);   // the horse
  for (double s : {-1.0, 1.0}) box(out, xm + s * 1.5, 16.6, z0 - 0.35, 0.18, 0.7, 0.2, p.trim, FIXED);
  box(out, xm + 1.9, 19.0, z0 - 0.35, 0.45, 0.6, 0.25, p.trim, FIXED);
  prism(out, xm - 0.2, z0 - 0.35, 18.7, 20.6, 0.4, 6, p.trim, FIXED, 0.28);   // the king
  for (double s : {-1.0, 1.0}) prism(out, xm + s * 3.4, z0 - 0.3, 15.0, 18.4, 0.42, 6, p.trim, FIXED, 0.3);   // the Virtues
  // the great arch below it, the door at its foot, and the paired pilasters either side
  const Rgb recess = shade(p.stone, 0.62);
  const double ga = GATE.x - GATE.w / 2, gb = GATE.x + GATE.w / 2, spring = GATE.h - GATE.w / 2;
  rectOn(out, Face::mz, z0, xm - 3.2, ga, 0, spring, recess, 0.06);
  rectOn(out, Face::mz, z0, gb, xm + 3.2, 0, spring, recess, 0.06);
  archOn(out, Face::mz, z0, xm, spring, 6.4, 14.2 - spring, recess, 0.06);
  for (double t : {x0 + 1.6, x1 - 1.6}) pairOn(out, Face::mz, z0, t, 0.6, 19.4, 0.42, p.trim, 1.3);
  // Mars and Minerva on their pedestals by the door
  for (double s : {-1.0, 1.0}) statue(out, xm + s * 5.6, z0 - 1.4, 0, 3.4, p.trim);
}

// :207 A bronze field gun on its carriage, its muzzle toward `heading` (0 = +z).
inline void cannon(MeshBuilder& out, double x, double z, double heading, const Pal& p) {
  if (fine::mark(out, fine::CANNON, x, 0, z, heading)) return;   // (port) furniture_fine.hpp
  const double s = jsSin(heading);
  const double c = jsCos(heading);
  const Rgb wood{0.28, 0.25, 0.2};
  block(out, x - 0.45 * std::fabs(c) - 1.1 * std::fabs(s), x + 0.45 * std::fabs(c) + 1.1 * std::fabs(s),
        z - 0.45 * std::fabs(s) - 1.1 * std::fabs(c), z + 0.45 * std::fabs(s) + 1.1 * std::fabs(c), 0, 0.7, wood);
  for (double k : {-1.0, 1.0}) {
    const double wx = x + c * k * 0.62 + s * 0.5;
    const double wz = z - s * k * 0.62 + c * 0.5;
    prism(out, wx, wz, 0, 1.3, 0.12, 6, wood, FIXED);
  }
  beam(out, {x - s * 1.3, 1.0, z - c * 1.3}, {x + s * 1.6, 1.05, z + c * 1.6}, 0.22, p.bronze);
}

// :197 The moat before the north front and the cannon of the batterie triomphale along its edge.
inline void batterie(MeshBuilder& out, const Pal& p) {
  const double z = -140;
  for (const auto& ab : {std::array<double, 2>{-96, -7}, std::array<double, 2>{1, 92}}) {
    const double a = ab[0], b = ab[1];
    block(out, a, b, z - 0.3, z + 0.3, 0, 0.9, p.trim);       // the moat's parapet
    block(out, a, b, -129.2, -128.6, 0, 0.6, p.deep);          // and its wall under the front
    for (double x = a + 4; x < b - 2; x += 8) cannon(out, x, z - 2.2, M_PI, p);
  }
}

// :222 A sculpted horse on the roof at a corner of the court, trampling a trophy.
inline void horse(MeshBuilder& out, double x, double z, double y, const Pal& p) {
  box(out, x, y, z, 0.9, 0.18, 0.9, p.lead, FIXED);
  box(out, x, y + 1.2, z, 0.35, 0.45, 1.1, p.trim, FIXED);
  box(out, x, y + 1.9, z - 1.0, 0.25, 0.55, 0.3, p.trim, FIXED);
  for (double s : {-1.0, 1.0}) for (double t : {-0.8, 0.8}) box(out, x + s * 0.22, y + 0.55, z + t, 0.08, 0.4, 0.08, p.trim, FIXED);
}

// :230 The clock pavilion at the head of the court, Napoleon in his niche, the gable of Saint-Louis's nave over it.
inline void clockPavilion(MeshBuilder& out, const Pal& p) {
  const double x0 = -14.6;
  const double x1 = 10.4;
  const double xm = (x0 + x1) / 2;
  const double z = -6.1;
  {
    RangeOpts o; o.eaves = 21.5; o.bay = 5; o.faces = std::vector<F>{Face::mz}; o.quoins = true;
    range(out, x0, x1, z - 1.2, 1.3, p, o);
  }
  archOn(out, Face::mz, z - 1.2, xm, 0, 4.4, 7.2, p.dark, 0.08);   // the way into the church
  for (double t : {x0 + 2.2, x1 - 2.2}) {
    pairOn(out, Face::mz, z - 1.2, t, 0, 7.0, 0.4, p.trim, 1.3);
    pairOn(out, Face::mz, z - 1.2, t, 7.6, 14.0, 0.36, p.trim, 1.3);
  }
  archOn(out, Face::mz, z - 1.2, xm, 7.6, 2.6, 5.4, shade(p.stone, 0.7), 0.08);
  prism(out, xm, z - 1.7, 8.0, 10.6, 0.4, 6, p.bronze, FIXED, 0.33);   // Napoleon, in bronze
  box(out, xm, 10.9, z - 1.7, 0.22, 0.25, 0.22, p.bronze, FIXED);
  pedimentOn(out, Face::mz, z - 1.2, x0 - 0.4, x1 + 0.4, 21.5, 4.2, 0.6, p.trim);
  clockOn(out, Face::mz, z - 1.3, xm, 17.6, 1.4, p);
  for (double s : {-1.0, 1.0}) statue(out, xm + s * 11.5, z - 0.4, 21.5, 2.3, p.trim);
}

// :250 Saint-Louis-des-Invalides: the tall nave under its slate roof, the aisles, two round chapels at its south end.
inline void church(MeshBuilder& out, const Pal& p) {
  {
    RangeOpts o; o.eaves = 25.8; o.bay = 5.5; o.win = 2.0; o.faces = std::vector<F>{Face::mx, Face::px}; o.storeys = {{16.4, 6.0, true, 0}};
    range(out, -9.5, 5.9, 1.3, 66.5, p, o);
  }
  hipRoof(out, -9.5, 5.9, 1.3, 66.5, 25.8, 9.8, p.slate, 0.3);
  pedimentOn(out, Face::mz, 1.25, -9.5, 5.9, 25.8, 6.0, 0.2, p.stone);
  struct Side { double x0, x1; F f; };
  for (const Side& sd : {Side{-15.5, -9.5, Face::mx}, Side{5.9, 11.6, Face::px}}) {
    RangeOpts o; o.eaves = 13.5; o.bay = 5.5; o.win = 1.8; o.faces = std::vector<F>{sd.f}; o.storeys = {{0, 7.0, true, 2.5}};
    range(out, sd.x0, sd.x1, 1.3, 64.0, p, o);
    hipRoof(out, sd.x0, sd.x1, 1.3, 64.0, 13.5, 1.6, p.slate, 0.2);
  }
  for (double x : {-14.0, 10.3}) {
    prism(out, x, 64.8, 0, 9.0, 4.5, 16, p.stone, FIXED);
    prism(out, x, 64.8, 9.0, 9.8, 4.8, 16, p.trim, FIXED);
    prism(out, x, 64.8, 9.8, 12.8, 4.4, 16, p.slate, FIXED, 2.2);
    prism(out, x, 64.8, 12.8, 14.6, 2.2, 16, p.slate, FIXED, 0.3);
  }
}

// :45
inline void draw(MeshBuilder& out) {
  const Pal p = palette("#ddd5c3", "#495055");
  RangeOpts main;
  main.eaves = 20; main.bay = 3.5; main.win = 1.5; main.quoins = false;
  main.storeys = {{0, 3.0, true, 0.9}, {5.3, 2.9, false, std::nullopt}, {10.0, 2.7, false, std::nullopt}, {14.6, 2.4, false, std::nullopt}};
  RangeOpts low;
  low.eaves = 10.5; low.bay = 4.2; low.win = 1.4; low.frames = false; low.courses = false; low.storeys = {{0, 2.6, false, 0.9}, {5.2, 2.6, false, std::nullopt}};

  // ---- the main block round the cour d'honneur and the four side courts on each side
  struct Cour { double x0, x1, z0, z1; };
  const Cour cour{-35.2, 30.0, -110, -6.1};
  struct Main { R r; std::optional<std::vector<F>> faces; };
  const std::vector<Main> mains = {
    {{-86, 81, -122.4, -110}, std::nullopt},                       // the north range, between the pavilions
    {{-103, -86, -110, 2.5}, std::nullopt},                        // east outer
    {{-48, cour.x0, -110, -6.1}, std::vector<F>{Face::mx}},        // east, on the court
    {{-86, -48, -64.3, -51.2}, std::nullopt},                      // east, between its two courts
    {{-99, cour.x0, -6.1, 2.5}, std::vector<F>{Face::mz, Face::pz}},   // east south
    {{cour.x1, 42.5, -110, -6.1}, std::vector<F>{Face::px}},       // west, on the court
    {{81, 98, -110, 2.3}, std::nullopt},                           // west outer
    {{42.5, 81, -64.6, -51.8}, std::nullopt},                      // west, between its two courts
    {{cour.x1, 94, -6.6, 2.1}, std::vector<F>{Face::mz, Face::pz}},    // west south
    {{cour.x0, cour.x1, -6.1, 1.3}, std::vector<F>{Face::pz}},     // the court's head, against Saint-Louis
  };
  for (size_t i = 0; i < mains.size(); i++) {                                       // :67
    const R& r = mains[i].r;
    RangeOpts o = main;
    if (i == 0) o.gate = GATE;
    else {
      // (window surrounds on the north front only: round the side courts they cost more than they show)
      o.bay = 4.0; o.faces = mains[i].faces; o.frames = false;
      std::vector<palaces::Storey> st = {main.storeys[0]};
      st[0].arched = false;
      st.insert(st.end(), main.storeys.begin() + 1, main.storeys.end());
      o.storeys = st;
    }
    range(out, r[0], r[1], r[2], r[3], p, o);
    hipRoof(out, r[0], r[1], r[2], r[3], 20, 9, p.slate, 0.3);
  }
  // the pavilions at the ends of the north front, standing forward, with their own steeper roofs
  for (const auto& xx : {std::array<double, 2>{-103, -86}, std::array<double, 2>{81, 98}}) {    // :73
    const double x0 = xx[0], x1 = xx[1];
    RangeOpts o = main; o.eaves = 21; o.quoins = true;
    range(out, x0, x1, -127.2, -110, p, o);
    PavOpts po; po.top = 2.5; po.crest = false;
    pavilionRoof(out, x0, x1, -127.2, -110, 21, 10.5, p, po);
    DormOpts d; d.set = 1.4;
    dormers(out, Face::mz, -127.2, x0 + 2, x1 - 2, 21, 4.2, p, d);
  }
  // the north front's dormers: one in every bay, each a lucarne carrying a trophy of armour
  trophies(out, -86, -13.5, -122.4, p);
  trophies(out, 7.5, 81, -122.4, p);
  frontispiece(out, p);
  batterie(out, p);

  // ---- the cour d'honneur: two storeys of arcades on all four sides, the attic over, cannon, the horses on the corners
  struct CF { F f; double plane, t0, t1; };
  const CF courFaces[4] = {{Face::pz, cour.z0, cour.x0, cour.x1}, {Face::mz, cour.z1, cour.x0, cour.x1}, {Face::px, cour.x0, cour.z0, cour.z1}, {Face::mx, cour.x1, cour.z0, cour.z1}};
  for (const CF& cf : courFaces) {                                                  // :88
    const F f = cf.f;
    const double plane = cf.plane, t0 = cf.t0, t1 = cf.t1;
    const double n = jsRound((t1 - t0) / 4.6);
    const double step = (t1 - t0) / n;
    for (int i = 0; i < n; i++) {
      const double t = t0 + step * (i + 0.5);
      // the head of the court is the clock pavilion: no arcade across its middle
      if (f == Face::mz && std::fabs(t + 2.1) < 13) continue;
      const bool gate = f == Face::pz && std::fabs(t - GATE.x) < GATE.w / 2 + 1.55;
      if (!gate) archOn(out, f, plane, t, 0, 3.1, 5.6, p.dark, 0.08);
      archOn(out, f, plane, t, 7.0, 2.9, 4.8, p.dark, 0.08);
      rectOn(out, f, plane, t - 0.8, t + 0.8, 14.3, 16.8, p.glass, 0.08);
      const double pier = t + step / 2;
      const bool overGate = f == Face::pz && std::fabs(pier - GATE.x) < GATE.w / 2 + 0.45;
      if (i < n - 1) rectOn(out, f, plane, pier - 0.45, pier + 0.45, overGate ? GATE.h + 0.3 : 0, 13.0, p.trim, 0.12);   // the piers
    }
    // the gallery floor between the storeys, and a cornice over the arcades
    const bool flat = f == Face::mz || f == Face::pz;
    const double d = f == Face::pz || f == Face::px ? 1 : -1;
    auto sl = [&](double y0, double y1, double out_) {
      if (flat) block(out, t0, t1, std::min(plane, plane + d * out_), std::max(plane, plane + d * out_), y0, y1, p.trim);
      else block(out, std::min(plane, plane + d * out_), std::max(plane, plane + d * out_), t0, t1, y0, y1, p.trim);
    };
    sl(6.4, 6.9, 0.4);
    sl(12.8, 13.4, 0.5);
    if (f != Face::mz) { DormOpts dd; dd.set = 1.0; dd.round = true; dd.every = 2; dormers(out, f, plane, t0 + 3, t1 - 3, 20, 4.6, p, dd); }
  }
  for (const auto& xz : {std::array<double, 2>{cour.x0 - 3, cour.z0 - 3}, std::array<double, 2>{cour.x1 + 3, cour.z0 - 3},
                         std::array<double, 2>{cour.x0 - 3, cour.z1 + 3}, std::array<double, 2>{cour.x1 + 3, cour.z1 + 3}}) horse(out, xz[0], xz[1], 26.5, p);
  for (double z = cour.z0 + 8; z < cour.z1 - 6; z += 9) {
    cannon(out, cour.x0 + 2.2, z, M_PI / 2, p);
    cannon(out, cour.x1 - 2.2, z, -M_PI / 2, p);
  }
  clockPavilion(out, p);

  // ---- Saint-Louis-des-Invalides: the nave, its aisles, the round chapels where it meets the Dome
  church(out, p);

  // ---- the lower ranges round the courts to the south, either side of the Dome
  const std::vector<R> lows = {                                                     // :125
    {-137, -127.9, 2.3, 128}, {-96, -85.4, 2.3, 128}, {-54.9, -41.5, 45.4, 128}, {-47.3, -41.5, 2.3, 45.4},
    {-127.9, -96, 2.3, 11.7}, {-85.4, -47.3, 2.5, 6.9}, {-137, -41.5, 45.7, 54.7}, {-137, -41.5, 82.5, 91.6}, {-137, -41.5, 118.5, 128},
    {125.2, 136.9, 2.0, 127.5}, {85.9, 96.6, 2.0, 127.5}, {38.2, 48.2, 61.2, 127.5}, {38.2, 43.3, 2.0, 61.2},
    {42.5, 136.9, 2.0, 10.6}, {38.2, 136.9, 61.2, 72.9}, {38.2, 136.9, 116.4, 127.5},
  };
  for (const R& r : lows) {
    range(out, r[0], r[1], r[2], r[3], p, low);
    hipRoof(out, r[0], r[1], r[2], r[3], 10.5, 4.5, p.slate, 0.3);
  }
}

}  // namespace invalides_ts

// invalides.ts:39
inline void invalides(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, invalides_ts::HX, invalides_ts::HZ, [](MeshBuilder& q) { invalides_ts::draw(q); });
}

}  // namespace geo
