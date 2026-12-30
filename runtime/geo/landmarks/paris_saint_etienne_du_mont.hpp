// landmarks/paris/monuments/saint-etienne-du-mont.ts — Saint-Étienne-du-Mont, its Renaissance front and belfry. Line-by-line;
// `// saint-etienne-du-mont.ts:N`. File-local names live in geo::saint_etienne_du_mont_ts. Uses gothic.hpp + paris_gothic.hpp, churches.ts church.
#pragma once
#include <array>
#include <vector>
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace saint_etienne_du_mont_ts {
using namespace gothic;
using palaces::Pal;
using monuments::church;
using monuments::domeOf;
using monuments::quarter;
using monuments_churches_ts::tr;
using monuments_churches_ts::bal;
using monuments_churches_ts::fl;
using monuments_churches_ts::chev;
using monuments_churches_ts::lv;
using monuments_churches_ts::gab;
using monuments_churches_ts::relief;
using monuments_churches_ts::dome;

constexpr double HX = 17.35;   // :17
constexpr double HZ = 38.0;

inline Rose rose(const Pal& p, int spokes, double d, bool far = false) {
  Rose r;
  r.stone = p.trim; r.glass = p.glass; r.spokes = spokes; r.d = d; r.far = far;
  return r;
}
inline DoorOpts doorOpts(bool round, bool pediment = false) {
  DoorOpts d;
  d.round = round; d.pediment = pediment;
  return d;
}

// saint-etienne-du-mont.ts:24
inline void etienne(MeshBuilder& out) {
  const Pal p = church("#a89f8c", "#3c454a");
  const Rgb door = {0.12, 0.08, 0.055};
  const double cx = 0.95;
  const double zf = -38.0;
  // the chapels and aisles to 19.5 under hipped roofs, the nave to 23.9 eaves and its roof to 34.4
  block(out, -15.4, 17.3, -31, 18, 0, 19.5, p.stone);
  roof(out, -15.7, 17.6, -31.2, 18.2, 19.5, 3.5, 4.0, 1.5, p.slate);
  block(out, cx - 6.35, cx + 6.35, -36.5, 22, 19.5, 23.9, p.stone);
  roof(out, cx - 6.7, cx + 6.7, zf + 0.1, 22, 23.9, 10.5, 6.7, 0.01, p.slate);
  block(out, cx - 6.5, cx + 6.5, zf, -36.4, 22.8, 23.9, p.stone);
  block(out, cx - 0.07, cx + 0.07, zf + 1, 22, 34.35, 34.65, p.lead);
  for (double s : {-1.0, 1.0}) {
    const Face f = s < 0 ? Face::mx : Face::px;
    // the flanks: tall three-light Flamboyant windows between stepped buttresses with their pinnacles
    {
      FlankOpts o = fl(p.stone, p.glass, 3.8, 11.5, Head::pointed, 3);
      o.far = false; o.plinth = 1.2; o.string = true; o.cornice = 19.5;
      o.buttress = FlankOpts::Butt{18.2, 1.15, 0.95, 3.6, 3};
      flank(faceFrame(out, f, s < 0 ? -15.4 : 17.3), -30.5, 17.5, 9, o);
    }
    gothicBalustrade(faceFrame(out, f, s < 0 ? -15.4 : 17.3), -30.5, 17.5, 19.5, 0.85, bal(p.trim, 0.3, 1.2));
    // the clerestory, short over the aisles' roofs, and the flyers to it
    flank(faceFrame(out, f, cx + s * 6.35), -30, 22, 10, fl(p.stone, p.glass, 20.1, 3.3, Head::pointed, 2));
    FlyersOpts fo;
    fo.w = 0.85; fo.pin = 2.8; fo.drop = 2.2;
    flyers(out, {-27.4, -22.2, -17, -11.8, -6.6, -1.4, 3.8, 9, 14.2}, cx + s * 10.8, 19.4, 24.6, cx + s * 6.35, 23.6, p.stone, fo);
  }
  // the choir and apse, the chevet round to the east
  block(out, -13, 15, 18, 26, 0, 19.5, p.stone);
  roof(out, -13.2, 15.2, 18, 25.2, 19.5, 2.4, 2, 0.01, p.slate);
  {
    ChevetOpts c1 = chev(9, 3.8, 11.2, Head::pointed, 2);
    c1.lean = true;
    c1.butt = 1;
    chevet(out, cx, 25, 14.5, 0, 19.5, 22.4, p.stone, p.slate, p.glass, c1);
    chevet(out, cx, 22, 6.35, 19.5, 23.9, 31.5, p.stone, p.slate, p.glass, chev(7, 20.2, 3.2, Head::pointed, 1));
  }

  // THE FRONT. The central frontispiece, x = cx +- 6.5, on the front plane z = -38
  block(out, cx - 6.5, cx + 6.5, zf, -36.4, 0, 23.0, p.stone);
  const Frame fr = faceFrame(out, Face::mz, zf);
  // the steps, the portal between four columns under the pediment carved with the Stoning of Saint Stephen
  for (int k = 0; k < 4; k++) block(out, cx - 8 + k * 0.3, cx + 8 - k * 0.3, zf - 2.0 + k * 0.5, zf, 0, 0.18 * (k + 1), p.trim);
  boxOn(fr, cx - 6.5, cx + 6.5, 0, 0.75, 0, 0.5, shade(p.stone, 0.9));
  for (double dx : {-5.0, -3.5, 3.5, 5.0}) engaged(fr, cx + dx, 0.75, 8.6, 0.42, p.trim, gothic::Order::corinthian);
  entablature(fr, cx - 5.9, cx + 5.9, 8.6, 1.2, 0.68, p.trim);
  pedimentFront(fr, cx - 6.05, cx + 6.05, 9.8, 2.6, 1.0, p.trim, relief(9));
  // the door in its round head, the tympanum of the arch, the niches beside it
  classicalDoor(fr, cx, 0.75, 3.4, 7.2, p.trim, door, doorOpts(true));
  for (double s : {-1.0, 1.0}) niche(fr, cx + s * 4.25, 3.4, 0.95, 2.8, 0.06, p.stone, p.dark);
  // the second storey: the rose between niches under the curved pediment, its pilasters
  roseWindow(fr, cx, 16.5, 2.45, rose(p, 12, 0.34));
  for (double s : {-1.0, 1.0}) {
    niche(fr, cx + s * 4.4, 13.5, 1.15, 3.6, 0.06, p.stone, p.dark);
    engaged(fr, cx + s * 6.0, 12.9, 19.8, 0.3, p.trim, gothic::Order::ionic, true);
    engaged(fr, cx + s * 3.0, 12.9, 19.8, 0.3, p.trim, gothic::Order::ionic, true);
  }
  boxOn(fr, cx - 6.5, cx + 6.5, 12.6, 12.9, 0, 0.3, p.trim);
  entablature(fr, cx - 6.5, cx + 6.5, 19.8, 1, 0.5, p.trim);
  {
    PedOpts po = relief(3);
    po.curved = true;
    pedimentFront(fr, cx - 6.5, cx + 6.5, 20.8, 2.7, 0.8, p.trim, po);
  }
  for (double s : {-1.0, 1.0}) prism(out, cx + s * 6.2, zf - 0.2, 20.8, 22.8, 0.32, 6, p.trim, FIXED, 0.08, false);
  // the gable, its small rose, its cross
  gable(fr, cx, 23.0, 13, 10.4, p.stone, gab(0.12, 0.0, 5));
  roseWindow(fr, cx, 26.0, 1.15, rose(p, 8, 0.26, true));
  traceryWindow(fr, cx, 28.4, 1, 2.6, tr(p.trim, p.glass, Head::pointed, 1, true));
  box(out, cx, 34.6, zf + 0.3, 0.1, 1.1, 0.1, p.trim, FIXED);
  box(out, cx, 35.0, zf + 0.3, 0.55, 0.1, 0.1, p.trim, FIXED);
  // the south aisle's front, x 7.5..17.3: its door, window and rose, a scroll up to the frontispiece
  block(out, 7.4, 17.3, zf + 0.4, -30, 0, 19.0, p.stone);
  const Frame south = faceFrame(out, Face::mz, zf + 0.4);
  classicalDoor(south, 12.3, 0.4, 2.1, 4.8, p.trim, door, doorOpts(true));
  pedimentFront(south, 10.8, 13.8, 5.6, 1.1, 0.45, p.trim);
  traceryWindow(south, 15.3, 8.0, 2, 6.2, tr(p.trim, p.glass, Head::pointed, 2, true));
  roseWindow(south, 10.5, 12.6, 1.25, rose(p, 8, 0.24, true));
  boxOn(south, 7.4, 17.3, 7.2, 7.5, 0, 0.26, p.trim);
  boxOn(south, 7.4, 17.3, 18.5, 19.05, 0, 0.42, p.trim, true);
  volute(south, 15.2, 19.05, 7.8, 22.9, 0.36, p.trim);
  roof(out, 7.4, 17.3, zf + 0.6, -30, 19.0, 2.0, 0.01, 1.5, p.slate);
  // the north side: a lower front set back, the little round turret at its corner with its cone
  block(out, -15.4, cx - 6.5, -34.5, -30, 0, 17.5, p.stone);
  const Frame north = faceFrame(out, Face::mz, -34.5);
  classicalDoor(north, -10, 0.4, 1.9, 4.2, p.trim, door, doorOpts(false, true));
  traceryWindow(north, -9.8, 8, 3.2, 7.6, tr(p.trim, p.glass, Head::pointed, 2, true));
  boxOn(north, -15.4, cx - 6.5, 16.9, 17.5, 0, 0.42, p.trim, true);
  gothicBalustrade(north, -15.4, cx - 6.5, 17.5, 0.8, bal(p.trim, 0.26, 1));
  prism(out, -16.0, -32.0, 0, 14.5, 1.7, 10, p.stone, FIXED);
  for (double y : {4.2, 9.2}) prism(out, -16.0, -32.0, y, y + 0.28, 1.84, 10, p.trim, FIXED, 1.84, false);
  prism(out, -16.0, -32.0, 14.5, 18.5, 1.9, 10, p.slate, FIXED, 0.05);

  // THE BELFRY at (-6.3, -26.2): the square tower with its clock to 33, the octagonal belfry, the lead dome and lantern; the stair turret
  const double bx = -6.3;
  const double bz = -26.2;
  block(out, bx - 3.45, bx + 3.45, bz - 3.4, bz + 3.4, 0, 33.0, p.stone);
  for (const BoxFace& bf : boxFaces(out, bx - 3.45, bx + 3.45, bz - 3.4, bz + 3.4, {Face::mz, Face::mx, Face::px})) {
    for (double d : {-1.05, 1.05}) louvred(bf.fr, bf.m + d, 22.2, 1.35, 5, p.trim, p.dark, lv(Head::round, 1, 5));
    boxOn(bf.fr, bf.u0 - 0.1, bf.u1 + 0.1, 21.4, 21.75, 0, 0.3, p.trim);
    boxOn(bf.fr, bf.u0 - 0.1, bf.u1 + 0.1, 27.7, 28.05, 0, 0.3, p.trim);
    // the clock's face in its square
    rect(bf.fr, bf.m - 1.3, bf.m + 1.3, 28.3, 30.9, 0.1, p.trim);
    rect(bf.fr, bf.m - 1.05, bf.m + 1.05, 28.55, 30.65, 0.13, {0.06, 0.07, 0.09});
    rect(bf.fr, bf.m - 0.03, bf.m + 0.03, 29.6, 30.45, 0.15, p.gold);
    rect(bf.fr, bf.m - 0.03, bf.m + 0.62, 29.56, 29.64, 0.15, p.gold);
  }
  block(out, bx - 3.7, bx + 3.7, bz - 3.65, bz + 3.65, 32.5, 33.4, p.trim);
  for (const BoxFace& bf : boxFaces(out, bx - 3.45, bx + 3.45, bz - 3.4, bz + 3.4)) gothicBalustrade(bf.fr, bf.u0, bf.u1, 33.4, 0.8, bal(p.trim, -0.2, 1.3));
  prism(out, bx, bz, 33.4, 41.5, 2.9, 8, p.stone, FIXED);
  for (int i = 0; i < 8; i++) {
    const double a0 = ((double)i / 8) * M_PI * 2, a1 = ((double)(i + 1) / 8) * M_PI * 2;
    const EdgeFrame e = edgeFrame(out, P2{bx + jsSin(a0) * 2.9, bz + jsCos(a0) * 2.9}, P2{bx + jsSin(a1) * 2.9, bz + jsCos(a1) * 2.9}, P2{bx, bz});
    louvred(e, e.L / 2, 34.6, e.L * 0.62, 5.6, p.trim, p.dark, lv(Head::round, 1, 4));
  }
  prism(out, bx, bz, 41.5, 42.3, 3.2, 8, p.trim, FIXED);
  domeOf(out, bx, bz, 42.3, 2.9, 5.0, p.lead, quarter, dome(16, 6, 8));
  prism(out, bx, bz, 47.0, 49.6, 0.85, 8, p.lead, FIXED);
  for (int i = 0; i < 8; i++) {
    const double a = (((double)i + 0.5) / 8) * M_PI * 2;
    box(out, bx + jsSin(a) * 0.86, 48.2, bz + jsCos(a) * 0.86, 0.14, 0.7, 0.14, p.dark, FIXED);
  }
  domeOf(out, bx, bz, 49.6, 0.95, 1.6, p.lead, quarter, dome(8, 4));
  box(out, bx, 52.2, bz, 0.06, 0.9, 0.06, p.dark, FIXED);
  box(out, bx, 52.5, bz, 0.4, 0.06, 0.06, p.dark, FIXED);
  // the stair turret: its courses and little slit windows
  prism(out, bx - 1.2, bz - 3.6, 0, 43.5, 1.2, 12, p.stone, FIXED);
  for (double y : {12.0, 22.0, 32.0, 43.2}) prism(out, bx - 1.2, bz - 3.6, y, y + 0.4, 1.35, 12, p.trim, FIXED);
  for (double y = 4; y < 42; y += 6) box(out, bx - 1.2, y, bz - 3.6 - 1.2, 0.17, 0.75, 0.04, p.dark, FIXED);
  prism(out, bx - 1.2, bz - 3.6, 43.9, 48.0, 1.35, 12, p.slate, FIXED, 0.05);
}

}  // namespace saint_etienne_du_mont_ts

// saint-etienne-du-mont.ts:20
inline void saintEtienneDuMont(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, saint_etienne_du_mont_ts::HX, saint_etienne_du_mont_ts::HZ, [](MeshBuilder& q) { saint_etienne_du_mont_ts::etienne(q); });
}

}  // namespace geo
