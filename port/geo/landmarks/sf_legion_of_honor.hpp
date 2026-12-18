// sf/legion.ts — THE CALIFORNIA PALACE OF THE LEGION OF HONOR, legionOfHonor only (line-by-line). `// legion.ts:N` tags.
// legionPyramid and legionFountain are separate rows and are not ported here.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "../js_trig.hpp"
#include "column.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "signage.hpp"

namespace geo {
namespace legion {  // legion.ts module scope

// legion.ts:30-35
constexpr Rgb STONE{0.88, 0.86, 0.80};
constexpr Rgb SHADE{0.74, 0.72, 0.67};
constexpr Rgb ROOF{0.6, 0.6, 0.58};
constexpr Rgb PAVING{0.74, 0.72, 0.66};
constexpr Rgb DARK{0.3, 0.3, 0.3};
constexpr Rgb SKYLIGHT{0.55, 0.68, 0.64};

// legion.ts:41-50 a colonnade whose columns each stand on the ground under them (`gr`), lengthened so every capital
// and the entablature stay level at y0 + height
inline void grounded(MeshBuilder& out, const P2& a, const P2& b, double y0, double height, int n,
                     const std::function<double(double, double)>& gr, const ColonnadeOpts& opts) {
  const double top = y0 + height;
  for (int i = 0; i < n; i++) {
    const P2 p{a.x + (b.x - a.x) * i / n, a.z + (b.z - a.z) * i / n};
    const P2 q{a.x + (b.x - a.x) * (i + 1) / n, a.z + (b.z - a.z) * (i + 1) / n};
    const double g = std::min(y0, gr((p.x + q.x) / 2, (p.z + q.z) / 2) + 0.05);
    colonnade(out, p, q, g, top - g, 1, opts);
  }
}

}  // namespace legion

// legion.ts:52 the square of colonnades round the Court of Honor
inline void legionOfHonor(MeshBuilder& out, const Fit& _fit) {
  using namespace legion;
  // legion.ts:54 (smooth: the real stone is pale, fine-jointed limestone)
  const double stone = surfaceTag("stucco");
  const double W = 30;          // legion.ts:55 half the front
  const double D = 47;          // legion.ts:56 half the depth
  const double wing = 11;       // legion.ts:57 the side wings' width
  const double cx = W - wing;   // legion.ts:58 the court's half-width, wall to wall (19 m)
  const double zF = D - 1;      // legion.ts:59 the front colonnade's outer row
  const double zP = -6;         // legion.ts:60 the museum's court face, where the portico stands
  const double H = 14;          // legion.ts:61 the wings' cornice
  const double CH = 9.5;        // legion.ts:62 the colonnades' columns
  // legion.ts:63-66 the entry's offset lifts the model 5.5 m; the outer walls reach FOOT down
  const double FOOT = 6;
  // legion.ts:67
  const std::function<double(double, double)> gr = [&_fit](double x, double z) -> double {
    return _fit.groundAt ? _fit.groundAt(x, z) : 0;
  };

  out.grounds.push_back({{-cx, zP}, {cx, zP}, {cx, zF}, {-cx, zF}});  // legion.ts:73 THE COURT, paved: handed to the city as draped ground (MeshBuilder::grounds)
  // legion.ts:76-80 the Thinker's plinth (the statue is for the GLB pipeline)
  const double gT = _fit.groundAt ? _fit.groundAt(0, zF - 9) : 0;
  box(out, 0, gT + 0.75, zF - 9, 0.65, 1.25, 0.8, STONE, stone);

  // legion.ts:83-107 THE WINGS down both sides of the court, from the museum to the front pavilions
  for (double s : {-1.0, 1.0}) {
    const double x = s * (cx + wing / 2);
    box(out, x, (H - FOOT) / 2, (zP + D) / 2, wing / 2, (H + FOOT) / 2, (D - zP) / 2, STONE, stone);
    box(out, x, H + 0.5, (zP + D) / 2, wing / 2 + 0.45, 0.5, (D - zP) / 2 + 0.45, SHADE, stone);  // the cornice
    for (int k = 0; k < 4; k++) box(out, x, H + 1.2 + k * 0.6, (zP + D) / 2, wing / 2 - 1 - k * 1.1, 0.3, (D - zP) / 2 - 1 - k * 0.6, ROOF, surfaceTag("concrete"));
    // the pavilion's front: a plinth course, a blind round-arched niche and a tall narrow one, a relief panel up high
    const double zf = D + 0.02;
    box(out, x, 0.6, zf, wing / 2, 0.6, 0.05, SHADE, stone);
    const double nx = x - s * 1.5;
    box(out, nx, 3.6, zf + 0.01, 1.6, 2.6, 0.03, SHADE, stone);
    for (int k = 0; k < 5; k++) {
      const double t = (k + 0.5) / 5;
      box(out, nx, 6.2 + t * 1.6, zf + 0.01, 1.6 * std::sqrt(1 - t * t), 0.16, 0.03, SHADE, stone);
    }
    box(out, x + s * 3, 4.2, zf + 0.01, 0.7, 3.2, 0.03, SHADE, stone);
    box(out, x, 10.6, zf + 0.01, wing / 2 - 1, 1.2, 0.03, Rgb{0.82, 0.8, 0.74}, stone);
    box(out, x, 8.9, zf + 0.06, wing / 2 + 0.1, 0.18, 0.08, SHADE, stone);  // a string course
    // the court colonnade in front of the wing, its roof a flat deck back to the wall
    const double cxIn = s * (cx - 3.2);
    ColonnadeOpts co1;
    co1.order = ColumnOrder::ionic;
    co1.colour = STONE;
    co1.entablature = 1.3;
    co1.radius = 0.42;
    co1.out = 0;
    grounded(out, P2{cxIn, zP + 3}, P2{cxIn, zF - 6}, 0.25, CH, 14, gr, co1);
    box(out, s * (cx - 1.6), CH + 1.55, (zP + zF - 3) / 2, 1.6, 0.18, (zF - zP - 9) / 2, STONE, stone);
    box(out, s * (cx - 0.05), CH / 2, (zP + zF) / 2, 0.05, CH / 2, (zF - zP) / 2, Rgb{0.8, 0.78, 0.72}, stone);  // the wall behind it
    // the outside walls, plain with tall windows dark between pilasters (seen from the drives)
    for (int k = 0; k < 9; k++) {
      const double z = zP + 4 + k * ((D - zP - 8) / 8);
      box(out, s * (W + 0.02), 6.5, z, 0.03, 2.4, 0.9, DARK, surfaceTag("glass"));
    }
  }

  // legion.ts:109-116 THE FRONT: the double colonnade between the pavilions, an entablature and a balustrade
  for (double s : {-1.0, 1.0}) {
    for (double z : {zF, zF - 3.4}) {
      ColonnadeOpts co2;
      co2.order = ColumnOrder::ionic;
      co2.colour = STONE;
      co2.entablature = 1.3;
      co2.radius = 0.42;
      co2.out = 0;
      grounded(out, P2{s * 6.2, z}, P2{s * (cx - 0.6), z}, 0.25, CH, 6, gr, co2);
    }
    box(out, s * (cx + 6.2) / 2, CH + 1.55, zF - 1.7, (cx - 6.2) / 2, 0.18, 2.2, STONE, stone);  // the deck over the walk
    // the balustrade: a rail on balusters
    box(out, s * (cx + 6.2) / 2, CH + 2.95, zF + 0.1, (cx - 6.2) / 2, 0.14, 0.3, STONE, stone);
    for (int k = 0; k < 16; k++) box(out, s * (6.6 + k * ((cx - 7.2) / 15)), CH + 2.25, zF + 0.1, 0.12, 0.55, 0.12, STONE, stone);
    box(out, s * (cx + 6.2) / 2, CH + 1.8, zF + 0.1, (cx - 6.2) / 2, 0.12, 0.3, STONE, stone);
  }
  // legion.ts:118-128 THE ARCH: two piers through both rows, the round-headed opening, the spandrels, the attic, the cornice
  const double AW = 3.6, AH = 9.6;  // legion.ts:119 the opening's half-width, and its springing
  for (double s : {-1.0, 1.0}) box(out, s * (AW + 1.3), 8.5, zF - 1.7, 1.3, 8.5, 2.6, STONE, stone);
  for (int k = 0; k < 9; k++) {
    // the arch's head, as courses closing in to the crown: a spandrel either side of each
    const double t = (k + 0.5) / 9;
    const double half = AW * std::sqrt(1 - t * t);
    const double w = AW - half;
    for (double s : {-1.0, 1.0}) box(out, s * (AW - w / 2), AH + t * AW, zF - 1.7, w / 2, AW / 18, 2.6, STONE, stone);
  }
  box(out, 0, AH + AW + (17 - AH - AW) / 2, zF - 1.7, AW + 2.6, (17 - AH - AW) / 2, 2.6, STONE, stone);
  box(out, 0, 17.3, zF - 1.7, AW + 3.0, 0.3, 2.9, SHADE, stone);
  box(out, 0, 18.4, zF - 1.7, AW + 2.6, 0.8, 2.5, STONE, stone);
  box(out, 0, 0.12, zF + 4, 4.5, 0.12, 4, PAVING, surfaceTag("concrete"));  // legion.ts:129

  // legion.ts:131-138 THE PORTICO across the back of the court: six Corinthian columns, the lettered entablature, the attic
  const double PH = 12.5;
  ColonnadeOpts co3;
  co3.order = ColumnOrder::corinthian;
  co3.colour = STONE;
  co3.entablature = 2.2;
  co3.radius = 0.62;
  co3.out = 0;
  colonnade(out, P2{-8.5, zP + 4}, P2{8.5, zP + 4}, 0.9, PH, 6, co3);
  box(out, 0, -0.3, zP + 2.5, 10.5, 1.2, 3.2, STONE, stone);      // its steps
  box(out, 0, PH + 2.0, zP + 2, 10.2, 1.2, 2.3, STONE, stone);    // the entablature
  box(out, 0, PH + 3.4, zP + 2.1, 10.6, 0.25, 2.5, SHADE, stone);  // its cornice
  box(out, 0, PH + 5.2, zP + 1.6, 9.6, 1.6, 2.0, STONE, stone);   // the attic
  // legion.ts:138 the lettering: a sign side channel, a documented no-op (signage.hpp)
  {
    SignSpec spec;
    spec.type = "flat";
    spec.text = "HONNEUR ET PATRIE";
    spec.h = 0.55;
    spec.face = "engraved";
    spec.colour = Rgb{0.25, 0.24, 0.22};
    spec.tracking = 0.2;
    spec.lit = "none";
    sign(out, spec, signPoint(0, PH + 1.9, zP + 4.32, 0.0)); // legion.ts:138
  }
  // legion.ts:139-141 the doorway and a relief panel in the wall behind the columns
  box(out, 0, 3.2, zP + 0.04, 2.0, 3.2, 0.04, DARK, 0);
  box(out, 0, 9, zP + 0.04, 7, 1.2, 0.04, Rgb{0.8, 0.78, 0.72}, stone);
  // legion.ts:142-143 the colonnade carrying on either side of the portico along the museum's court face
  for (double s : {-1.0, 1.0}) {
    ColonnadeOpts co4;
    co4.order = ColumnOrder::ionic;
    co4.colour = STONE;
    co4.entablature = 1.3;
    co4.radius = 0.42;
    co4.out = 0;
    grounded(out, P2{s * 11.5, zP + 3}, P2{s * (cx - 3.2), zP + 3}, 0.25, CH, 3, gr, co4);
  }

  // legion.ts:145-151 THE MUSEUM behind: the gallery block, its roof with a long skylight, the low dome over the rotunda
  const double zm = (-D + zP) / 2, hd = (zP + D) / 2;
  box(out, 0, (H + 1 - FOOT) / 2, zm, W, (H + 1 + FOOT) / 2, hd, STONE, stone);
  box(out, 0, H + 1.4, zm, W + 0.4, 0.4, hd + 0.4, SHADE, stone);
  box(out, 0, H + 2.0, zm, W - 1.5, 0.2, hd - 1.5, ROOF, surfaceTag("concrete"));
  for (double x : {-12.0, 12.0}) box(out, x, H + 2.6, zm, 3, 0.5, hd - 4, SKYLIGHT, surfaceTag("glass"));
  CupolaOpts cu;
  cu.drum = 2.5;
  cu.dome = 5;
  cu.colour = STONE;
  cu.domeColour = Rgb{0.62, 0.7, 0.66};
  cu.domeMaterial = "copper";
  cu.lantern = true;
  cupola(out, P2{0, zm - 4}, H + 2, 7, cu);

  // legion.ts:153-165 the walk out of the arch towards the fountain, between white railings
  out.grounds.push_back({{-4, D}, {4, D}, {4, D + 26}, {-4, D + 26}});  // legion.ts:154
  for (double s : {-1.0, 1.0}) {
    // (on the ground: the walk falls ~1 m from the arch to the drive, and level rails floated over it)
    for (int k = 0; k < 10; k++) {
      const double za = D + k * 2.6, zb = za + 2.6, ya = gr(s * 4.2, za), yb = gr(s * 4.2, zb);
      strut(out, V3{s * 4.2, ya + 1.0, za}, V3{s * 4.2, yb + 1.0, zb}, 0.06, 0.06, Rgb{0.94, 0.94, 0.92}, surfaceTag("metal"));
    }
    for (int k = 0; k <= 10; k++) {
      const double y = gr(s * 4.2, D + k * 2.6);
      box(out, s * 4.2, y + 0.45, D + k * 2.6, 0.025, 0.6, 0.025, Rgb{0.94, 0.94, 0.92}, surfaceTag("metal"));
    }
  }
}

}  // namespace geo
