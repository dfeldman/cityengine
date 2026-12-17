// landmarks/paris/monuments/saint-vincent-de-paul.ts — Saint-Vincent-de-Paul (Hittorff), the basilica over its terrace and steps. Line-by-line;
// `// saint-vincent-de-paul.ts:N`. File-local names live in geo::saint_vincent_de_paul_ts. Uses gothic.hpp + paris_gothic.hpp, churches.ts church.
#pragma once
#include <array>
#include <vector>
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace saint_vincent_de_paul_ts {
using namespace gothic;
using palaces::Pal;
using monuments::church;
using monuments_churches_ts::tr;
using monuments_churches_ts::fl;
using monuments_churches_ts::chev;
using monuments_churches_ts::lv;
using monuments_churches_ts::relief;

constexpr double HX = 18.1;   // :18
constexpr double HZ = 47.1;

// saint-vincent-de-paul.ts:25
inline void svdp(MeshBuilder& out) {
  const Pal p = church("#a89f8c", "#454c50");
  // the terrace the church stands on, the steps up to the portico
  const double t = 2.4;
  block(out, -18.1, 18.1, -40, 28, 0, t, p.deep);
  for (int k = 0; k < 8; k++) block(out, -10.8 + k * 0.1, 10.8 - k * 0.1, -47.1 + k * 0.45, -40, 0, t * (k + 1) / 8, k % 2 ? p.trim : p.stone);
  // the aisles to 17 and the nave to 27, under low Roman roofs; their windows
  block(out, -18.1, 18.1, -27, 28, t, 17, p.stone);
  roof(out, -18.4, 18.4, -27, 28.2, 17, 2.2, 7.2, 0.01, p.slate);
  block(out, -11.4, 11.4, -27, 34.5, t, 27, p.stone);
  roof(out, -11.8, 11.8, -27, 34.7, 27, 4.0, 11.8, 0.01, p.slate);
  for (double s : {-1.0, 1.0}) {
    const Face f = s < 0 ? Face::mx : Face::px;
    // the aisles' pilastered bays, on their terrace; the high round-headed clerestory
    const Frame aisle = faceFrame(out, f, s * 18.1);
    {
      FlankOpts o = fl(p.stone, p.glass, 6, 6.6, Head::round, 1);
      o.share = 0.48; o.far = false; o.cornice = 17;
      flank(aisle, -25.4, 27.8, 11, o);
    }
    for (int i = 0; i <= 11; i++) pilaster(aisle, -25.4 + (53.2 * i) / 11, t, 15.6, 0.7, 0.28, p.stone);
    const Frame nave = faceFrame(out, f, s * 11.4);
    {
      FlankOpts o = fl(p.stone, p.glass, 19.2, 5.8, Head::round, 1);
      o.share = 0.5; o.cornice = 27;
      flank(nave, -25.4, 33.8, 12, o);
    }
  }
  // the apse
  chevet(out, 0, 34.5, 7.3, t, 18, 22, p.stone, p.slate, p.glass, chev(7, 8, 7, Head::round, 1));
  block(out, -7.3, 7.3, 28, 34.6, t, 18, p.stone);

  // THE FRONT: the wall between the towers, the portico of six Ionic columns, the pediment, the attic's balustrade with the Evangelists
  const double zf = -34.0;
  block(out, -11.4, 11.4, zf, -26.8, t, 27.6, p.stone);
  const double zp = -46.0;
  for (int i = 0; i < 6; i++) {
    const double x = -8.75 + i * 3.5;
    classicalColumn(out, x, zp + 0.8, t, 16.2, 0.62, p.stone, monuments::colOpts(ColumnOrder::ionic, ColumnTier::mid, M_PI));
    if (i == 0 || i == 5) classicalColumn(out, x, zp + 5.6, t, 16.2, 0.62, p.stone, monuments::colOpts(ColumnOrder::ionic, ColumnTier::mid, M_PI));
  }
  block(out, -10.4, 10.4, zp - 0.3, zf, 16.2, 18.4, p.trim);
  roof(out, -10.6, 10.6, zp - 0.3, zf, 18.4, 3.8, 10.6, 0.01, p.slate);
  const std::array<Rgb, 4> lava = {hex("#5d6f86"), hex("#8f5f4c"), hex("#a8905c"), hex("#62786a")};
  for (int i = 0; i < 4; i++) palaces::rectOn(out, Face::mz, zf, -7.5 + i * 3.9, -4.6 + i * 3.9, 6.0, 13.5, shade(lava[i], 0.82), 0.06);
  const Frame wall = faceFrame(out, Face::mz, zf);
  {
    DoorOpts d;
    d.pediment = true;
    classicalDoor(wall, 0, t, 3, 3.4, p.trim, {0.1, 0.1, 0.08}, d);
  }
  for (double s : {-1.0, 1.0}) classicalDoor(wall, s * 6.4, t, 2, 3.2, p.trim, {0.1, 0.1, 0.08}, DoorOpts{});
  traceryWindow(wall, 0, 18.4, 3.4, 6.8, tr(p.trim, p.glass, Head::round, 3, true));
  // the frieze's words and the pediment's Glory of Saint Vincent, on its column-front
  pedimentFront(faceFrame(out, Face::mz, zp - 0.3), -10.6, 10.6, 18.4, 3.8, 0.75, p.trim, relief(13));
  {
    palaces::SideOpts so;
    so.sides = std::vector<Face>{Face::mz};
    so.h = 1.0;
    palaces::balustrade(out, -11.4, 11.4, zf, zf + 1.4, 27.6, p, so);
  }
  for (double x : {-6.0, -2.0, 2.0, 6.0}) statue(out, x, 27.6, zf + 0.6, 2.6, p.trim);

  // THE TOWERS: square to 45, a cornice at the portico's height, the clock stage, the belfry's paired openings, the balustraded top
  for (double s : {-1.0, 1.0}) {
    const double tx = s * 14.75;
    const double tz = -30.45;
    block(out, tx - 3.4, tx + 3.4, tz - 3.6, tz + 3.6, t, 43.6, p.stone);
    for (double y : {18.0, 27.0, 34.2}) block(out, tx - 3.7, tx + 3.7, tz - 3.9, tz + 3.9, y, y + 0.9, p.trim);
    for (Face f : {Face::mz, s < 0 ? Face::mx : Face::px, Face::pz}) {
      const double plane = f == Face::mz ? tz - 3.6 : f == Face::pz ? tz + 3.6 : tx + s * 3.4;
      const double u = f == Face::mz || f == Face::pz ? tx : tz;
      const bool along = f == Face::mz || f == Face::pz;
      // the clock and the belfry's two tall openings
      box(out, along ? u : plane + s * 0.05, 30.8, f == Face::mz ? plane - 0.05 : f == Face::pz ? plane + 0.05 : u,
          along ? 1.15 : 0.04, 1.15, along ? 0.04 : 1.15, p.trim, FIXED);
      box(out, along ? u : plane + s * 0.08, 30.8, f == Face::mz ? plane - 0.08 : f == Face::pz ? plane + 0.08 : u,
          along ? 0.8 : 0.04, 0.8, along ? 0.04 : 0.8, p.dark, FIXED);
      const Frame fr = faceFrame(out, f, plane);
      for (double d : {-1.3, 1.3}) louvred(fr, u + d, 35.4, 1.5, 6.6, p.trim, p.dark, lv(Head::round, 1, 6));
      traceryWindow(fr, u, 20.6, 1.5, 4.6, tr(p.trim, p.glass, Head::round, 1, true));
    }
    block(out, tx - 3.8, tx + 3.8, tz - 4.0, tz + 4.0, 43.6, 44.4, p.trim);
    palaces::SideOpts so;
    so.h = 0.8;
    palaces::balustrade(out, tx - 3.6, tx + 3.6, tz - 3.8, tz + 3.8, 44.4, p, so);
  }
}

}  // namespace saint_vincent_de_paul_ts

// saint-vincent-de-paul.ts:21
inline void stVincentDePaulParis(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, saint_vincent_de_paul_ts::HX, saint_vincent_de_paul_ts::HZ, [](MeshBuilder& q) { saint_vincent_de_paul_ts::svdp(q); });
}

}  // namespace geo
