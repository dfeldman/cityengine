// landmarks/paris/monuments/sainte-clotilde.ts — Sainte-Clotilde (Gau and Ballu), the neo-Gothic basilica with its twin spires. Line-by-line;
// `// sainte-clotilde.ts:N`. File-local names live in geo::sainte_clotilde_ts. Uses gothic.hpp + paris_gothic.hpp, churches.ts church.
#pragma once
#include <array>
#include <vector>
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace sainte_clotilde_ts {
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

constexpr double HX = 19.25;   // :16
constexpr double HZ = 46.7;

inline Rose rose(const Pal& p, int spokes, double d, std::optional<double> panel, bool far = false) {
  Rose r;
  r.stone = p.trim; r.glass = p.glass; r.spokes = spokes; r.d = d; r.panel = panel; r.far = far;
  return r;
}

// sainte-clotilde.ts:23
inline void clotilde(MeshBuilder& out) {
  const Pal p = church("#a69e8e", "#3f4a52");
  const Rgb door = {0.12, 0.08, 0.055};
  const double zf = -46.6;
  // the aisles and side chapels to 17.5 under their lean-to roofs, the nave and choir to 28.2 with the steep roof to 37
  block(out, -14.0, 14.0, -38, 28, 0, 17.5, p.stone);
  roof(out, -14.3, 14.3, -38, 28, 17.5, 3.6, 8.5, 0.01, p.slate);
  block(out, -5.4, 5.4, -38, 30, 17.5, 28.2, p.stone);
  roof(out, -5.8, 5.8, -38, 30, 28.2, 8.8, 5.8, 0.01, p.slate);
  block(out, -0.07, 0.07, -38, 30, 36.95, 37.35, p.lead);
  // the transept: its arms to the full width, gables with roses at the ends
  block(out, -17.8, 17.8, -2.3, 9.6, 0, 28.2, p.stone);
  roof(out, -18.1, 18.1, -2.5, 9.8, 28.2, 8.8, 0.01, 6.15, p.slate);
  for (double s : {-1.0, 1.0}) {
    const Face f = s < 0 ? Face::mx : Face::px;
    const double x = s * 17.8;
    const Frame trf = faceFrame(out, f, x);
    gable(trf, 3.65, 28.2, 11.9, 8.8, p.stone, gab(0.05, 1.8, 3));
    roseWindow(trf, 3.65, 21.4, 3.4, rose(p, 12, 0.34, 4.1));
    traceryWindow(trf, 3.65, 31.2, 1.7, 2.8, tr(p.trim, p.glass, Head::pointed, 1, true));
    gothicPortal(trf, 3.65, 0.1, 6.2, 9.6, portal(p.trim, p.dark, door, 0.9, 3, Head::pointed));
    gable(trf, 3.65, 9, 7.2, 4.4, p.stone, gab(0.55, 1, 2));
    gothicBalustrade(trf, -2.3, 9.6, 16.4, 1, bal(p.trim, 0.34, 0.9));
    for (double z : {-2.3, 9.6}) {
      buttress(trf, z, 0, 26, 1.4, 1.5, p.stone, 4);
      gothic::pinnacle(out, x + s * 0.3, z, 26, 8, 0.8, p.trim, 2);
    }
    // the bays: the aisle windows and buttresses, the clerestory, the flyers from the piers with their pinnacles
    const Frame aisle = faceFrame(out, f, s * 14);
    const Frame nave = faceFrame(out, f, s * 5.4);
    {
      FlankOpts o = fl(p.stone, p.glass, 3, 10.8, Head::pointed, 3);
      o.far = false; o.plinth = 1.2; o.string = true; o.cornice = 17.5;
      o.buttress = FlankOpts::Butt{16.4, 1.1, 1.0, 4, 3};
      flank(aisle, -37.5, -2.3, 6, o);
      flank(aisle, 9.6, 27.8, 3, o);
    }
    gothicBalustrade(aisle, -37.5, 28, 17.5, 0.8, bal(p.trim, 0.3, 1.7));
    {
      FlankOpts o = fl(p.stone, p.glass, 19.6, 7.4, Head::pointed, 3);
      o.share = 0.7; o.cornice = 28.2;
      flank(nave, -37.5, -2.3, 6, o);
      flank(nave, 9.6, 29.8, 4, o);
    }
    gothicBalustrade(nave, -37.5, 30, 28.2, 0.8, bal(p.trim, 0.3, 1.8));
    FlyersOpts fo;
    fo.w = 1.1; fo.pin = 4;
    flyers(out, {-31.65, -25.8, -19.9, -14.05, -8.2, 15.65, 21.7}, s * 12.6, 17.5, 23.3, s * 5.4, 26.9, p.stone, fo);
  }
  // the apse and its chapels
  block(out, -14, 14, 27.8, 28.1, 17.4, 17.6, p.lead);
  {
    ChevetOpts c1 = chev(9, 3, 10.8, Head::pointed, 2);
    c1.lean = true;
    c1.butt = 1;
    chevet(out, 0, 28, 14.0, 0, 17.5, 21.0, p.stone, p.slate, p.glass, c1);
    ChevetOpts c2 = chev(7, 19.6, 7.4, Head::pointed, 2);
    c2.rad = ChevetOpts::Rad{6, 17.5, 23.3, 26.8};
    chevet(out, 0, 30, 5.4, 17.5, 28.2, 37, p.stone, p.slate, p.glass, c2);
  }

  // the front: the block between and under the towers, the three portals with their gables, the rose, the gallery, the central gable
  block(out, -11.1, 11.1, zf + 1.5, -37.8, 0, 28.2, p.stone);
  const Frame fr = faceFrame(out, Face::mz, zf);
  const Frame wall = faceFrame(out, Face::mz, zf + 1.5);
  for (const auto& xwhg : std::vector<std::array<double, 4>>{{0, 6.4, 10, 6.0}, {-8.6, 4.8, 8, 4.5}, {8.6, 4.8, 8, 4.5}}) {
    const double x = xwhg[0], w = xwhg[1], h = xwhg[2], g = xwhg[3];
    block(out, x - w / 2 - 0.5, x + w / 2 + 0.5, zf, zf + 1.6, 0, h + 0.8, p.stone);
    gothicPortal(fr, x, 0.1, w, h, portal(p.trim, p.dark, door, 0.95, 3, Head::pointed));
    gable(fr, x, h + 0.8, w + 1, g, p.stone, gab(0.1, 1.3, 3));
    for (double s : {-1.0, 1.0}) gothic::pinnacle(out, x + s * (w / 2 + 0.5), zf + 0.8, h + 0.8, 3.2, 0.42, p.trim);
  }
  roseWindow(wall, 0, 20.2, 3.7, rose(p, 16, 0.34, 4.4));
  boxOn(wall, -5.6, 5.6, 15.5, 16, 0, 0.4, p.trim, true);
  gothicBalustrade(wall, -5.2, 5.2, 25.2, 1, bal(p.trim, 0.4, 0.8));
  gable(faceFrame(out, Face::mz, zf + 1.5), 0, 26.2, 10, 10.4, p.stone, gab(0.05, 0.0, 5));
  roseWindow(wall, 0, 30.0, 1.35, rose(p, 8, 0.2, std::nullopt, true));
  statue(out, 0, 36.7, zf + 1.9, 2.2, p.trim);
  // the towers: buttressed to the gallery at 28; the belfry stage and corner pinnacles to 44; the octagonal spire of open stone to 66
  for (double s : {-1.0, 1.0}) {
    const double tx = s * 8.5;
    const double tz = -40.5;
    block(out, tx - 3.9, tx + 3.9, tz - 4.6, tz + 3.9, 0, 28.2, p.stone);
    const auto lower = boxFaces(out, tx - 3.9, tx + 3.9, tz - 4.6, tz + 3.9, {Face::mz, s < 0 ? Face::mx : Face::px});
    for (const BoxFace& bf : lower) {
      traceryWindow(bf.fr, bf.m, 13.5, 3.6, 10.6, tr(p.trim, p.glass, Head::pointed, 2, true));
      for (double y : {12.6, 24.8}) boxOn(bf.fr, bf.u0 - 0.1, bf.u1 + 0.1, y, y + 0.35, 0, 0.35, p.trim, true);
      for (double u : {bf.u0 + 0.1, bf.u1 - 0.1}) {
        buttress(bf.fr, u, 0, 30, 1.2, 1.3, p.stone, 4);
      }
      gothicBalustrade(bf.fr, bf.u0, bf.u1, 28.6, 0.8, bal(p.trim, 0.26, 1));
    }
    for (const auto& b : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}) gothic::pinnacle(out, tx + b[0] * 3.9, tz + b[1] * 4.2, 30, 4.4, 0.62, p.trim, 2);
    block(out, tx - 4.2, tx + 4.2, tz - 4.9, tz + 4.2, 27.6, 28.6, p.trim);
    // the belfry stage
    block(out, tx - 3.1, tx + 3.1, tz - 3.1, tz + 3.1, 28.6, 43.6, p.stone);
    for (const BoxFace& bf : boxFaces(out, tx - 3.1, tx + 3.1, tz - 3.1, tz + 3.1)) {
      for (double d : {-1.3, 1.3}) louvred(bf.fr, bf.m + d, 30.8, 1.9, 9.6, p.trim, p.dark, lv(Head::pointed, 1, 7));
      gable(bf.fr, bf.m, 40.8, 6.2, 5.2, p.stone, gab(0.14, 1.1, 2));
    }
    for (const auto& b : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}) gothic::pinnacle(out, tx + b[0] * 3.0, tz + b[1] * 3.0, 40.5, 7.0, 0.7, p.trim, 2);
    // the spire: an octagon drawn in to the point, its eight edges ribbed with crockets, lucarnes at its foot
    prism(out, tx, tz, 43.6, 44.4, 3.3, 8, p.trim, FIXED);
    {
      SpireOpts so;
      so.rib = p.trim; so.crockets = 6; so.lucarnes = 4; so.lucarneAt = 0.1; so.lucarneW = 0.65; so.cross = p.dark; so.dark = p.dark;
      spire(out, tx, tz, 44.4, 21.6, 2.9, shade(p.stone, 0.96), so);
    }
    for (int i = 0; i < 8; i++) {
      // the bands of openings up the spire
      for (double yy : {53.0, 58.5}) {
        const double b = (((double)i + 0.5) / 8) * M_PI * 2 + M_PI / 8;
        const double r = 2.9 * (1 - (yy - 44.4) / 21.6) + 0.06 * ((yy - 44.4) / 21.6);
        box(out, tx + jsSin(b) * (r * 0.93 + 0.02), yy, tz + jsCos(b) * (r * 0.93 + 0.02), 0.14, 0.6, 0.14, p.dark, FIXED);
      }
    }
  }
}

}  // namespace sainte_clotilde_ts

// sainte-clotilde.ts:19
inline void sainteClotilde(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, sainte_clotilde_ts::HX, sainte_clotilde_ts::HZ, [](MeshBuilder& q) { sainte_clotilde_ts::clotilde(q); });
}

}  // namespace geo
