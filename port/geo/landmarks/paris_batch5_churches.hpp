// landmarks/paris/batch5/churches.ts — Saint-Julien-le-Pauvre and the American Cathedral. Line-by-line; `// churches.ts:N` (batch5).
// File-local names live in geo::batch5_churches_ts. Uses gothic.hpp + paris_gothic.hpp, monuments churches.ts church, palaces::fitted.
#pragma once
#include <array>
#include <vector>
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace batch5_churches_ts {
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

inline const Rgb DOOR = {0.12, 0.08, 0.055};   // :14

inline Rose rose(const Pal& p, int spokes, double d, bool far) {
  Rose r;
  r.stone = p.trim; r.glass = p.glass; r.spokes = spokes; r.d = d; r.far = far;
  return r;
}

constexpr double JX = 8.6;   // :16
constexpr double JZ = 14.2;

// churches.ts:22
inline void julien(MeshBuilder& out) {
  const Pal p = church("#9c927c", "#6f4c3a");
  const double zf = -14.2;
  const double ze = 5.8;
  // the nave, high and short; its aisles, lean-to in tile
  block(out, -8.4, 8.4, zf + 0.7, ze, 0, 6.2, p.stone);
  block(out, -4.2, 4.2, zf + 0.7, ze + 0.3, 6.2, 12, p.stone);
  roof(out, -4.5, 4.5, zf + 0.7, ze + 0.3, 12, 5.4, 4.5, 0.01, p.slate);
  for (double s : {-1.0, 1.0}) {
    const Face f = s < 0 ? Face::mx : Face::px;
    out.quad({{V3{s * 8.7, 6.2, zf + 0.7}, V3{s * 8.7, 6.2, ze}, V3{s * 4.2, 9.1, ze}, V3{s * 4.2, 9.1, zf + 0.7}}}, {s * 0.4, 0.9, 0}, UVQ, p.slate, FIXED);
    {
      FlankOpts o = fl(p.stone, p.glass, 2, 3.2, Head::round, 1);
      o.share = 0.32; o.far = false; o.plinth = 0.7; o.cornice = 6.2;
      o.buttress = FlankOpts::Butt{5.6, 0.7, 0.8, 0, 2};
      flank(faceFrame(out, f, s * 8.4), zf + 0.9, ze, 5, o);
    }
    {
      FlankOpts o = fl(p.stone, p.glass, 9.4, 2.1, Head::pointed, 1);
      o.share = 0.3; o.cornice = 12;
      flank(faceFrame(out, f, s * 4.2), zf + 0.9, ze, 4, o);
    }
    // the side apse, its own little half-round
    {
      ChevetOpts c = chev(4, 2, 2.6, Head::round, 1);
      c.butt = 0.45;
      c.cornice = false;
      chevet(out, s * 6.3, ze, 2.5, 0, 5.6, 7.5, p.stone, p.slate, p.glass, c);
    }
  }
  // the choir's great apse with its buttresses, to the nave's eaves
  {
    ChevetOpts c = chev(5, 2.5, 7.4, Head::pointed, 2);
    c.win->far = false;
    c.butt = 0.7;
    chevet(out, 0, ze + 0.3, 4.2, 0, 12, 17.4, p.stone, p.slate, p.glass, c);
  }
  // THE WEST FRONT of 1651: a plain wall, a pedimented door, a small round window, the gable with its bellcote
  block(out, -9, 9, zf, zf + 0.7, 0, 7.2, p.stone);
  block(out, -4.2, 4.2, zf, zf + 0.7, 7.2, 12, p.stone);
  const Frame w = faceFrame(out, Face::mz, zf);
  boxOn(w, -9, 9, 0, 0.7, 0, 0.2, shade(p.stone, 0.9));
  {
    DoorOpts d;
    d.pediment = true;
    classicalDoor(w, 0, 0.3, 2.3, 4.6, p.trim, DOOR, d);
  }
  for (double s : {-1.0, 1.0}) {
    engaged(w, s * 1.95, 0.3, 4.4, 0.24, p.trim, gothic::Order::doric, true);
    buttress(w, s * 4.2, 0, 7, 0.9, 0.9, p.stone, 2);
    traceryWindow(w, s * 6.5, 3.2, 1.3, 2.6, tr(p.trim, p.glass, Head::round, 1, true));
  }
  roseWindow(w, 0, 8.3, 0.9, rose(p, 6, 0.18, true));
  gable(w, 0, 12, 8.8, 5.4, p.stone, gab(0.02, 0.0));
  // the bellcote on the gable's head
  block(out, -0.55, 0.55, zf + 0.15, zf + 0.6, 15.2, 17.6, p.stone);
  box(out, 0, 16.5, zf + 0.12, 0.26, 0.55, 0.03, p.dark, FIXED);
  prism(out, 0, zf + 0.37, 17.6, 18.4, 0.55, 4, p.slate, FIXED, 0.04);
}

constexpr double AX = 21.5;   // :61
constexpr double AZ = 24.1;

// churches.ts:67
inline void american(MeshBuilder& out) {
  const Pal p = church("#a69e8c", "#39424a");
  const double ax = 7.5;
  const double z0 = -22.8;
  const double z1 = 21.8;
  // the nave and aisles
  block(out, ax - 13, ax + 13, z0 + 1, z1 - 3, 0, 9, p.stone);
  block(out, ax - 6.6, ax + 6.6, z0, z1, 9, 17, p.stone);
  roof(out, ax - 7, ax + 7, z0, z1, 17, 10, 7, 0.01, p.slate);
  block(out, ax - 0.06, ax + 0.06, z0, z1, 26.95, 27.25, p.lead);
  for (double s : {-1.0, 1.0}) {
    const Face f = s < 0 ? Face::mx : Face::px;
    out.quad({{V3{ax + s * 13.3, 9, z0 + 1}, V3{ax + s * 13.3, 9, z1 - 3}, V3{ax + s * 6.6, 12.5, z1 - 3}, V3{ax + s * 6.6, 12.5, z0 + 1}}}, {s * 0.3, 0.95, 0}, UVQ, p.slate, FIXED);
    {
      FlankOpts o = fl(p.stone, p.glass, 2.6, 5.2, Head::pointed, 2);
      o.share = 0.56; o.far = false; o.plinth = 0.9; o.string = true; o.cornice = 9;
      o.buttress = FlankOpts::Butt{8.2, 0.85, 0.75, 1.6, 2};
      flank(faceFrame(out, f, ax + s * 13), z0 + 1.5, z1 - 3, 8, o);
    }
    {
      FlankOpts o = fl(p.stone, p.glass, 12.6, 4, Head::pointed, 2);
      o.share = 0.6; o.cornice = 17;
      flank(faceFrame(out, f, ax + s * 6.6), z0 + 1.5, z1 - 3, 8, o);
    }
    FlyersOpts fo;
    fo.w = 0.7; fo.pin = 2; fo.drop = 2;
    flyers(out, {-12.9, -7.3, -1.7, 3.9, 9.5, 15.1}, ax + s * 11.4, 9, 13, ax + s * 6.6, 16.2, p.stone, fo);
  }
  // the choir's straight east end (the English way), its great window: local +z, on the Rue Bassano side
  const Frame e = faceFrame(out, Face::pz, z1);
  traceryWindow(e, ax, 9, 6.4, 11, tr(p.trim, p.glass, Head::pointed, 4, true));
  gable(e, ax, 17, 13.6, 10, p.stone, gab(0.02, 1.6));
  // the front on the avenue: the portal under its gable, the great west window, the gable over
  const double zf = z0;
  const Frame w = faceFrame(out, Face::mz, zf);
  gothicPortal(w, ax, 0.1, 5.2, 7, portal(p.trim, p.dark, DOOR, 0.95, 3, Head::pointed));
  gable(w, ax, 6.4, 6.4, 3.4, p.stone, gab(0.55, 0.9, 2));
  block(out, ax - 6.6, ax + 6.6, zf, zf + 1, 0, 9, p.stone);
  traceryWindow(w, ax, 9.8, 7.4, 9.4, tr(p.trim, p.glass, Head::pointed, 4));
  roseWindow(w, ax, 22.2, 1.5, rose(p, 8, 0.2, true));
  gable(w, ax, 17, 13.6, 10, p.stone, gab(0.02, 1.7, 4));
  for (double s : {-1.0, 1.0}) {
    buttress(w, ax + s * 6.8, 0, 17, 1.1, 1.2, p.stone, 4);
    gothic::pinnacle(out, ax + s * 6.8, zf - 0.3, 17, 4.6, 0.55, p.trim, 2);
    traceryWindow(faceFrame(out, Face::mz, zf + 1), ax + s * 9.9, 2.6, 3.4, 5.2, tr(p.trim, p.glass, Head::pointed, 2, true));
  }
  // the cloister's range south of the nave: low, slate, with its lancets and arcaded court
  block(out, -21.4, -5, z0 + 1.6, 23, 0, 6.6, p.stone);
  roof(out, -21.6, -4.8, z0 + 1.6, 23, 6.6, 3, 2, 0.01, p.slate);
  {
    FlankOpts o = fl(p.stone, p.glass, 1.8, 3.6, Head::pointed, 1);
    o.share = 0.34; o.cornice = 6.6;
    o.buttress = FlankOpts::Butt{5.6, 0.5, 0.6, 0, 2};
    flank(faceFrame(out, Face::mx, -21.4), -21, 23, 8, o);
  }
  // THE TOWER on the avenue: stepped corner buttresses, the belfry's louvred openings, a pierced parapet, the spire to 85
  const double tx = -9;
  const double tz = -18.6;
  const double hw = 5.2;
  block(out, tx - hw, tx + hw, tz - hw, tz + hw, 0, 44.6, p.stone);
  for (const BoxFace& bf : boxFaces(out, tx - hw, tx + hw, tz - hw, tz + hw)) {
    if (bf.f == Face::mz) {
      gothicPortal(bf.fr, bf.m, 0.1, 4, 6.2, portal(p.trim, p.dark, DOOR, 0.8, 3, Head::pointed));
      gable(bf.fr, bf.m, 5.8, 5, 2.8, p.stone, gab(0.5, 0.7));
    } else traceryWindow(bf.fr, bf.m, 3, 2.6, 6, tr(p.trim, p.glass, Head::pointed, 2, true));
    traceryWindow(bf.fr, bf.m, 12, 3, 8.4, tr(p.trim, p.glass, Head::pointed, 2, true));
    for (double d : {-1.9, 0.0, 1.9}) traceryWindow(bf.fr, bf.m + d, 23, 1.3, 5.6, tr(p.trim, p.dark, Head::pointed, 1, true));
    for (double d : {-1.65, 1.65}) louvred(bf.fr, bf.m + d, 31, 2.6, 11.4, p.trim, p.dark, lv(Head::pointed, 2, 9));
    for (double y : {10.8, 21.8, 30.0}) boxOn(bf.fr, bf.u0 - 0.05, bf.u1 + 0.05, y, y + 0.38, 0, 0.34, p.trim, true);
    for (double u : {bf.u0 + 0.35, bf.u1 - 0.35}) buttress(bf.fr, u, 0, 41, 1.2, 1.5, p.stone, 5);
    boxOn(bf.fr, bf.u0 - 0.2, bf.u1 + 0.2, 44.2, 44.75, 0, 0.44, p.trim, true);
    gothicBalustrade(bf.fr, bf.u0, bf.u1, 44.75, 1, bal(p.trim, 0.34, 0.95));
  }
  for (const auto& xz : std::vector<std::array<double, 2>>{{-1, -1}, {1, -1}, {-1, 1}, {1, 1}}) {
    gothic::pinnacle(out, tx + xz[0] * (hw + 0.1), tz + xz[1] * (hw + 0.1), 41, 8.6, 0.72, p.trim, 2);
  }
  {
    SpireOpts so;
    so.rib = p.trim; so.crockets = 8; so.lucarnes = 4; so.lucarneAt = 0.09; so.lucarneW = 0.72; so.cross = p.dark; so.dark = p.dark;
    spire(out, tx, tz, 45.7, 37.4, 4.3, shade(p.stone, 0.92), so);
  }
}

}  // namespace batch5_churches_ts

// churches.ts:18
inline void saintJulienPauvre(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, batch5_churches_ts::JX, batch5_churches_ts::JZ, [](MeshBuilder& q) { batch5_churches_ts::julien(q); });
}
// churches.ts:63
inline void americanCathedral(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, batch5_churches_ts::AX, batch5_churches_ts::AZ, [](MeshBuilder& q) { batch5_churches_ts::american(q); });
}

}  // namespace geo
