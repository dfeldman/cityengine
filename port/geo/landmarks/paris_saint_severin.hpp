// landmarks/paris/monuments/saint-severin.ts — Saint-Séverin, the Flamboyant church of the Latin Quarter. Line-by-line; `// saint-severin.ts:N`.
// File-local names live in geo::saint_severin_ts. Uses gothic.hpp + paris_gothic.hpp and churches.ts church (paris_monuments_churches_builders.hpp).
#pragma once
#include <array>
#include <vector>
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace saint_severin_ts {
using namespace gothic;
using palaces::Pal;
using monuments::church;
using monuments_churches_ts::tr;
using monuments_churches_ts::bal;
using monuments_churches_ts::fl;
using monuments_churches_ts::chev;
using monuments_churches_ts::portal;
using monuments_churches_ts::lv;
using monuments_churches_ts::gab;

constexpr double HX = 19.45;   // saint-severin.ts:17
constexpr double HZ = 26.45;

inline const Ring& PLAN() {   // :20
  static const Ring r = monuments::ring({
    -12.5, -26.5, 16.8, -26.5, 19.0, -25.6, 19.4, 11.9, 18.0, 16.6, 14.8, 21.3, 9.3, 25.3, 2.4, 26.5, -4.7, 25.3, -9.8, 21.5,
    -13.9, 24.5, -17.3, 24.6, -19.3, 22.5, -19.4, 19.1, -16.9, -20.5, -13.5, -20.3, -13.4, -25.7,
  });
  return r;
}

// saint-severin.ts:29
inline void severin(MeshBuilder& out) {
  const Pal p = church("#a2998a", "#3a4449");
  const double cx = 2.5;
  // the double aisles and chapels to 10.5, their lead flat, and a row of little transverse gables along each side
  monuments::walls(out, PLAN(), 0, 10.5, p.stone, &p.lead);
  const Frame south = faceFrame(out, Face::px, 19.25);
  const Frame north = faceFrame(out, Face::mx, -16.9);
  for (double z = -18.5; z < 12; z += 3.95) {
    roof(out, 8.3, 19.3, z - 1.9, z + 1.9, 10.5, 2.4, 0.01, 1.9, p.slate);
    roof(out, -16.6, -3.3, z - 1.9, z + 1.9, 10.5, 2.0, 0.01, 1.9, p.slate);
    // each its Flamboyant window and its gable, buttress and pinnacle and a gargoyle between
    traceryWindow(south, z, 2.5, 2.5, 6.6, tr(p.trim, p.glass, Head::pointed, 3));
    traceryWindow(north, z, 2.5, 2.5, 6.6, tr(p.trim, p.glass, Head::pointed, 3, true));
    gable(south, z, 10.5, 3.7, 2.4, p.stone, gab(0.04, 0.8));
    gable(north, z, 10.5, 3.7, 2.0, p.stone, gab(0.04, 0.8));
    for (int k = 0; k < 2; k++) {
      const double xb = k == 0 ? 19.4 : -16.9;
      const Frame& fr = k == 0 ? south : north;
      buttress(fr, z + 1.97, 0, 10.2, 0.8, 0.9, p.stone, 3);
      gothic::pinnacle(out, xb + jsSign(xb) * 0.2, z + 1.97, 10.2, 3.8, 0.45, p.trim);
      beam(out, {xb + jsSign(xb) * 0.2, 9.7, z + 1.97}, {xb + jsSign(xb) * 1.3, 10.1, z + 1.97}, 0.14, p.deep);
    }
  }
  boxOn(south, -20.4, 13.5, 0, 1.0, 0, 0.26, shade(p.stone, 0.9));
  boxOn(north, -20.4, 13.5, 0, 1.0, 0, 0.26, shade(p.stone, 0.9));
  // the nave and choir to 20.2, under one steep roof to 28.5; the clerestory
  block(out, cx - 5.6, cx + 5.6, -25.4, 15, 10.5, 20.2, p.stone);
  roof(out, cx - 6.0, cx + 6.0, -25.4, 15, 20.2, 8.3, 6.0, 0.01, p.slate);
  block(out, cx - 0.06, cx + 0.06, -25.4, 15, 28.45, 28.8, p.lead);
  std::vector<double> zs;
  for (double z = -19.1; z < 14; z += 3.95) zs.push_back(z);
  for (double s : {-1.0, 1.0}) {
    const Face f = s < 0 ? Face::mx : Face::px;
    const Frame fr = faceFrame(out, f, cx + s * 5.6);
    {
      FlankOpts o = fl(p.stone, p.glass, 12.2, 6.8, Head::pointed, 3);
      o.share = 0.72; o.cornice = 20.2;
      flank(fr, -23, 14.4, 9, o);
    }
    gothicBalustrade(fr, -25.4, 15, 20.2, 0.8, bal(p.trim, 0.3, 1.2));
    FlyersOpts fo;
    fo.w = 0.9; fo.pin = 2.6;
    flyers(out, zs, cx + s * 10.5, 10.5, 15.2, cx + s * 5.6, 18.6, p.stone, fo);
  }
  // the chevet: the choir's polygonal end and the ring of the double ambulatory under its low roofs
  {
    ChevetOpts c = chev(7, 12, 6.8, Head::pointed, 2);
    c.rad = ChevetOpts::Rad{5, 10.5, 15, 18.4};
    chevet(out, cx, 15, 5.6, 10.5, 20.2, 28.5, p.stone, p.slate, p.glass, c);
  }
  // THE WEST FRONT: the nave's gable with its great flamboyant window and rose, the portal, the balustrade
  const double zf = -26.5;
  block(out, cx - 5.6, cx + 5.6, zf, -25.3, 0, 20.2, p.stone);
  const Frame w = faceFrame(out, Face::mz, zf);
  {
    Tracery t = tr(p.trim, p.glass, Head::pointed, 5);
    t.screen = Tracery::Screen{cx - 5.6, cx + 5.6, 9.4, 19.8, 0.3};
    traceryWindow(w, cx, 10.2, 7.4, 9, t);
  }
  // the 13th-century portal off Saint-Pierre-aux-Boeufs, with its deep orders and a gable over
  gothicPortal(w, cx, 0.15, 5.2, 8, portal(p.trim, p.dark, {0.12, 0.08, 0.055}, 0.95, 3, Head::pointed));
  gable(w, cx, 7.2, 6.6, 2.9, p.stone, gab(0.5, 0.7, 2));
  for (double s : {-1.0, 1.0}) niche(w, cx + s * 3.9, 2.5, 0.95, 3.4, 0.04, p.stone, p.dark);
  boxOn(w, cx - 5.8, cx + 5.8, 19.9, 20.3, 0, 0.42, p.trim, true);
  gothicBalustrade(w, cx - 5.8, cx + 5.8, 20.3, 0.9, bal(p.trim, 0.34, 0.8));
  gable(faceFrame(out, Face::mz, zf + 0.6), cx, 20.2, 11.2, 8.3, p.stone, gab(0.02, 1.8, 3));
  {
    Rose ro;
    ro.stone = p.trim; ro.glass = p.glass; ro.spokes = 8; ro.d = 0.2; ro.far = true;
    roseWindow(faceFrame(out, Face::mz, zf + 0.6), cx, 23.6, 1.3, ro);
  }
  for (double s : {-1.0, 1.0}) {
    block(out, cx + s * 5.9 - 0.55, cx + s * 5.9 + 0.55, zf - 0.6, zf + 0.6, 0, 19.5, p.stone);
    gothic::pinnacle(out, cx + s * 5.9, zf, 19.5, 5.4, 0.55, p.trim, 2);
  }
  // the south aisle's west end: a lower gable with its window
  const Frame wa = faceFrame(out, Face::mz, zf);
  gable(wa, 12.55, 10.5, 8.5, 4, p.stone, gab(0.02, 1));
  traceryWindow(wa, 12.55, 2.5, 4.4, 7.2, tr(p.trim, p.glass, Head::pointed, 3, true));

  // THE TOWER at the north-west corner: to 29.2, its belfry's openings, the balustrade and corner pinnacles, the slate spire to 45.2
  const double tx = -9.15;
  const double tz = -22.3;
  block(out, tx - 3.25, tx + 3.25, tz - 3.25, tz + 3.1, 0, 29.2, p.stone);
  for (const auto& b : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {-1, 1}})
    block(out, tx + b[0] * 3.25 - 0.5, tx + b[0] * 3.25 + 0.5, tz + b[1] * 3.2 - 0.5, tz + b[1] * 3.2 + 0.5, 0, 27.5, p.stone);
  for (const BoxFace& bf : boxFaces(out, tx - 3.25, tx + 3.25, tz - 3.25, tz + 3.1)) {
    louvred(bf.fr, bf.m, 20.6, 3, 7.2, p.trim, p.dark, lv(Head::pointed, 2, 6));
    if (bf.f == Face::mz || bf.f == Face::mx) traceryWindow(bf.fr, bf.m, 11.4, 1.5, 5, tr(p.trim, p.glass, Head::pointed, 1, true));
    if (bf.f == Face::mz) gothicPortal(bf.fr, bf.m, 0.15, 3, 5.2, portal(p.trim, p.dark, {0.12, 0.08, 0.055}, 0.6, 2, Head::pointed));
    for (double y : {10.4, 19.4}) boxOn(bf.fr, bf.u0 - 0.05, bf.u1 + 0.05, y, y + 0.34, 0, 0.3, p.trim, true);
    gothicBalustrade(bf.fr, bf.u0, bf.u1, 29.2, 0.8, bal(p.trim, 0.3, 1.1));
  }
  for (const auto& b : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}) gothic::pinnacle(out, tx + b[0] * 3.1, tz + b[1] * 3.0, 29.2, 3.8, 0.5, p.trim, 2);
  {
    SpireOpts so;
    so.rib = p.lead; so.lucarnes = 4; so.lucarneAt = 0.13; so.lucarneW = 0.7; so.cross = p.gold; so.dark = p.dark;
    spire(out, tx, tz, 29.2, 16, 3.1, p.slate, so);
  }
  // the little lantern up the spire
  prism(out, tx, tz, 39.0, 39.25, 1.15, 8, p.lead, FIXED, 1.15, false);
  for (int i = 0; i < 8; i++) {
    const double a = (((double)i + 0.5) / 8) * M_PI * 2;
    box(out, tx + jsSin(a) * 0.98, 39.9, tz + jsCos(a) * 0.98, 0.16, 0.55, 0.16, p.dark, FIXED);
  }
  prism(out, tx, tz, 40.55, 40.8, 1.12, 8, p.lead, FIXED, 1.12, false);
}

}  // namespace saint_severin_ts

// saint-severin.ts:25
inline void saintSeverin(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, saint_severin_ts::HX, saint_severin_ts::HZ, [](MeshBuilder& q) { saint_severin_ts::severin(q); });
}

}  // namespace geo
