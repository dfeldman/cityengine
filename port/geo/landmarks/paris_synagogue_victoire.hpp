// landmarks/paris/monuments/synagogue-victoire.ts — the Grande Synagogue de la Victoire (Aldrophe, 1874). Line-by-line; `// synagogue-victoire.ts:N`.
// File-local names live in geo::synagogue_victoire_ts. Uses gothic.hpp + paris_gothic.hpp, churches.ts church.
#pragma once
#include <array>
#include <vector>
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace synagogue_victoire_ts {
using namespace gothic;
using palaces::Pal;
using monuments::church;
using monuments_churches_ts::tr;
using monuments_churches_ts::fl;
using monuments_churches_ts::portal;

constexpr double HX = 21.4;   // :17
constexpr double HZ = 30.75;

inline const Ring& PLAN() {   // :20
  static const Ring r = monuments::ring({-21.4, -30.2, 7.9, -30.7, 7.7, -15.9, 20.9, -15.7, 21.1, 5.0, 11.7, 4.8, 11.6, 26.7, 21.4, 26.8,
                                         21.4, 30.7, -21.4, 30.5});
  return r;
}

inline Rose rose(const Pal& p, int spokes, double d, bool far = false) {
  Rose r;
  r.stone = p.trim; r.glass = p.glass; r.spokes = spokes; r.d = d; r.far = far;
  return r;
}

// synagogue-victoire.ts:27
inline void victoire(MeshBuilder& out) {
  const Pal p = church("#a89f8c", "#3f474d");
  const Rgb door = {0.12, 0.08, 0.055};
  const double cx = -6.75;
  const double zf = -30.8;
  // the ranges round the plan to 18 (the offices and the east wing), lidded
  monuments::walls(out, PLAN(), 0, 18, p.stone, &p.lead);
  const Frame east = faceFrame(out, Face::px, 7.8);
  {
    FlankOpts o = fl(p.stone, p.glass, 4, 9, Head::round, 2);
    o.cornice = 18;
    flank(east, -30, -16.5, 3, o);
  }
  // the nave behind the front: walls to 26, the roof to 33, a row of arched windows down each side
  block(out, cx - 12.5, cx + 12.5, -27, 28, 18, 26, p.stone);
  roof(out, cx - 12.9, cx + 12.9, -27, 28.2, 26, 7.0, 12.9, 0.01, p.slate);
  for (double s : {-1.0, 1.0}) {
    FlankOpts o = fl(p.stone, p.glass, 19.0, 5.2, Head::round, 2);
    o.share = 0.5; o.cornice = 26;
    flank(faceFrame(out, s < 0 ? Face::mx : Face::px, cx + s * 12.5), -26, 27.5, 11, o);
  }
  // THE FRONT. The side bays to 26: the portal, the twin windows, the rose over them, the cornice of little arches
  block(out, cx - 14.65, cx + 14.65, zf, -27, 0, 26.0, p.stone);
  const Frame fr = faceFrame(out, Face::mz, zf);
  boxOn(fr, cx - 14.65, cx + 14.65, 0, 0.6, 0, 0.26, shade(p.stone, 0.9));
  for (double s : {-1.0, 1.0}) {
    const double bx = cx + s * 10.8;
    gothicPortal(fr, bx, 0.5, 3.4, 5.6, portal(p.trim, p.dark, door, 0.55, 2, Head::round));
    roseWindow(fr, bx, 9.1, 1.1, rose(p, 8, 0.2, true));
    // the tall window in its blind arch, its pair of lights and the rose over them
    gothicPortal(fr, bx, 11.2, 5.4, 11.8, portal(p.stone, p.stone, p.stone, 0.42, 2, Head::round));
    const Frame inset = frameAt(fr, 0.12);
    for (double d : {-0.85, 0.85}) traceryWindow(inset, bx + d, 12.6, 1.35, 4.8, tr(p.trim, p.glass, Head::round, 1, true));
    roseWindow(inset, bx, 19.6, 1.55, rose(p, 10, 0.22));
    blindArcade(fr, bx - 3.4, bx + 3.4, 24.2, 1.4, 7, p.trim, p.dark);
  }
  boxOn(fr, cx - 14.9, cx + 14.9, 25.6, 26.05, 0, 0.42, p.trim, true);
  boxOn(fr, cx - 14.9, cx + 14.9, 8, 8.3, 0, 0.26, p.trim);
  // the central bay: a frontispiece 14 m wide, a little proud, to the springing of the great arch at 29
  const double z0 = zf - 0.8;
  block(out, cx - 7.0, cx + 7.0, z0, zf, 0, 29.0, p.stone);
  const Frame c = faceFrame(out, Face::mz, z0);
  // the porch's three portals, a cornice over them
  for (double d : {-4.1, 0.0, 4.1}) gothicPortal(c, cx + d, 0.6, 3.8, 7.6, portal(p.trim, p.dark, door, 0.75, 3, Head::round));
  for (int i = 0; i < 4; i++) boxOn(c, cx - 6.6 + i * 0.3, cx + 6.6 - i * 0.3, 0.15 * i, 0.15 * (i + 1), 0, 2.2 - i * 0.5, shade(p.stone, 0.92 + i * 0.03));
  entablature(c, cx - 7.2, cx + 7.2, 8.4, 1.1, 0.5, p.trim);
  // three tall arched windows with their roses, the gallery of little arches across
  for (double d : {-3.8, 0.0, 3.8}) {
    Tracery t = tr(p.trim, p.glass, Head::round, 2);
    t.screen = Tracery::Screen{cx + d - 1.9, cx + d + 1.9, 9.6, 17.4, 0.28};
    traceryWindow(c, cx + d, 10.6, 2.8, 6.4, t);
  }
  boxOn(c, cx - 7.2, cx + 7.2, 17.4, 17.9, 0, 0.45, p.trim, true);
  blindArcade(c, cx - 6.6, cx + 6.6, 18.1, 2, 11, p.trim, p.dark);
  boxOn(c, cx - 7.2, cx + 7.2, 20.2, 20.7, 0, 0.42, p.trim, true);
  // the great arch: the half-round over the bay from 29 to 36, the inscription band round it, the rose in it
  const int n = 12;
  const double r = 7.0;
  for (int i = 0; i < n; i++) {   // :74
    const double a0 = ((double)i / n) * M_PI;
    const double a1 = ((double)(i + 1) / n) * M_PI;
    auto P = [&](double a, double rr, double d) -> V3 { return {cx + jsCos(a) * rr, 29.0 + jsSin(a) * rr, z0 - d}; };
    out.quad({{P(a0, 0, 0), P(a0, r, 0), P(a1, r, 0), P(a1, 0, 0)}}, {0, 0, -1}, UVQ, p.stone, FIXED);
    // the top of the arch, running back to the roof, and its moulding
    out.quad({{P(a0, r, 0), P(a0, r, -2.5), P(a1, r, -2.5), P(a1, r, 0)}}, {jsCos((a0 + a1) / 2), jsSin((a0 + a1) / 2), 0}, UVQ, p.lead, FIXED);
    beam(out, {cx + jsCos(a0) * (r - 0.3), 29.0 + jsSin(a0) * (r - 0.3), z0 - 0.12}, {cx + jsCos(a1) * (r - 0.3), 29.0 + jsSin(a1) * (r - 0.3), z0 - 0.12}, 0.34, p.trim);
    beam(out, {cx + jsCos(a0) * (r - 1.45), 29.0 + jsSin(a0) * (r - 1.45), z0 - 0.08}, {cx + jsCos(a1) * (r - 1.45), 29.0 + jsSin(a1) * (r - 1.45), z0 - 0.08}, 0.14, p.trim);
    // the inscription: dark marks round the band
    const double am = (a0 + a1) / 2;
    for (double t : {-0.04, 0.04}) {
      const double a = am + t;
      out.quad({{P(a, r - 1.1, 0.06), P(a + 0.02, r - 1.1, 0.06), P(a + 0.02, r - 0.65, 0.06), P(a, r - 0.65, 0.06)}}, {0, 0, -1}, UVQ, p.dark, FIXED);
    }
  }
  // the tall rose in the arch, in its panel, and the Tablets of the Law over the key
  roseWindow(c, cx, 27.2, 3.3, rose(p, 12, 0.3));
  boxOn(c, cx - 0.65, cx + 0.65, 35.9, 37.5, 0, 0.3, p.trim);
  // the slim turrets flanking the bay, their caps
  for (double s : {-1.0, 1.0}) {
    const double x = cx + s * 7.25;
    block(out, x - 0.6, x + 0.6, z0 - 0.4, z0 + 0.8, 0, 31.5, p.stone);
    for (double y : {9.0, 17.6, 25.0}) block(out, x - 0.7, x + 0.7, z0 - 0.5, z0 + 0.8, y, y + 0.3, p.trim);
    prism(out, x, z0 + 0.2, 31.5, 33.2, 0.72, 8, p.lead, FIXED, 0.05);
  }
}

}  // namespace synagogue_victoire_ts

// synagogue-victoire.ts:23
inline void synagogueVictoire(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, synagogue_victoire_ts::HX, synagogue_victoire_ts::HZ, [](MeshBuilder& q) { synagogue_victoire_ts::victoire(q); });
}

}  // namespace geo
