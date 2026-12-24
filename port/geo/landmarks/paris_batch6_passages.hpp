// landmarks/paris/batch6/passages.ts — the street mouths of three covered passages, line-by-line. `// passages.ts:N` tags on every block.
// Names: geo::batch6_passages (public), geo::batch6_passages_ts (file-local: Mouth, mouth, the palette constants).
// Side channels: none (no sign(), clocks or water). The TS `Mouth` interface is a struct with default values, filled field by field.
#pragma once
#include <algorithm>
#include <optional>
#include <string>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {

namespace batch6_passages_ts {  // passages.ts file-local names
using namespace palaces;  // palette, Pal, rectOn, archOn, slabOn (common.ts), lettersOn, litOn (showfront.ts)
// passages.ts:12
inline const Rgb GOLD = {0.74, 0.58, 0.22}, LAMP = hex("#e8b865"), PAVING = hex("#6b665e"), WARM = hex("#c98f4e");

// passages.ts:14 — interface Mouth
struct Mouth {
  std::string stone;
  // shopfronts, ironwork and doors
  Rgb iron{};
  // the opening: width and height, metres
  double open = 0;
  double h = 0;
  // stone either side of the opening, and how far the portal stands proud of the wall
  double jamb = 0;
  double proud = 0;
  // the sign band over the opening, its height and its text
  double band = 0;
  std::string name;
  double letter = 0;
  // a round-headed opening (Vivienne's carved portal) rather than a lintel
  bool round = false;
  // a projecting glass-and-iron canopy: how far it stands out (Jouffroy)
  std::optional<double> canopy;
  // a clock in the face over the canopy
  bool clock = false;
  // the wall carried up over the opening to this height, with its windows (the passage is under flats); 0 for none
  double up = 0;
  // the gallery's ceiling height and the length of it drawn
  double ceil = 0;
  double depth = 0;
};

// passages.ts:41
inline void mouth(MeshBuilder& out, const Fit& fit, const Mouth& o) {
  // passages.ts:42
  const double y = fit.grade.value_or(0);
  const Pal p = palette(o.stone, "#4d5458");
  const double z = -fit.hz, hw = o.open / 2, W = hw + o.jamb;
  // passages.ts:43
  const double D = std::min(o.depth, 2 * fit.hz - 0.2), far = z + D, top = y + o.h + o.band;
  const Rgb dark = shade(o.iron, 0.5);
  // passages.ts:45 — the portal: jambs, the sign band, the cornice over it
  for (int s : {-1, 1}) block(out, s < 0 ? -W : hw, s < 0 ? -hw : W, z - o.proud, z + 0.1, y, top, p.stone);
  // passages.ts:47
  if (o.round) {
    block(out, -hw, hw, z - o.proud, z + 0.1, y + o.h - hw, top, p.stone);
    archOn(out, Face::mz, z - o.proud, 0, y, o.open, o.h, dark, 0.04);
    for (int s : {0, 1}) { ShopPane q; q.ax = s ? -hw * .96 : hw * .04; q.bx = s ? -hw * .04 : hw * .96; q.az = q.bz = z - o.proud - 0.09; q.y = y + 0.12; q.h = o.h - hw - 0.12; q.nz = -1; q.foot = y; q.seed = 3 + s * 8; q.kind = s ? "gallery" : "gifts"; out.shopPanes.push_back(q); }   // (port) the lit gallery behind its glazed doors, under the round head
    // passages.ts:50 — the voussoirs: a band of deeper stone about the arch
    for (int s : {-1, 1}) block(out, s < 0 ? -hw - 0.15 : hw - 0.02, s < 0 ? -hw + 0.02 : hw + 0.15, z - o.proud - 0.08, z - o.proud, y + o.h - hw, y + o.h, p.deep);
  } else {
    // passages.ts:52
    block(out, -hw, hw, z - o.proud, z + 0.1, y + o.h, top, p.stone);
  }
  // passages.ts:53
  block(out, -W - 0.15, W + 0.15, z - o.proud - 0.2, z + 0.1, top, top + 0.3, p.trim);
  // passages.ts:54
  block(out, -hw, hw, z - o.proud - 0.02, z + 0.1, y + o.h, top, p.trim);
  // passages.ts:55
  rectOn(out, Face::mz, z - o.proud - 0.02, -hw + 0.1, hw - 0.1, y + o.h + 0.12, top - 0.12, dark, 0.04);
  // passages.ts:56
  lettersOn(out, Face::mz, z - o.proud - 0.06, 0, y + o.h + (o.band - o.letter) / 2, o.name, LetterOpts{o.letter, GOLD, 0.62, o.letter / 7, o.letter * 0.16, std::nullopt, 0.03});
  // passages.ts:57 — the wall carried up over it
  if (o.up > top + 0.5) {
    // passages.ts:59
    block(out, -W, W, z - o.proud, z + 0.1, top + 0.3, o.up, p.stone);
    // passages.ts:60
    for (double yy = top + 1.4; yy + 2.2 < o.up; yy += 3.4) rectOn(out, Face::mz, z - o.proud, -W * 0.55, W * 0.55, yy, yy + 2.2, p.glass, 0.05);
    // passages.ts:61
    block(out, -W - 0.1, W + 0.1, z - o.proud - 0.15, z + 0.1, o.up, o.up + 0.35, p.trim);
  }
  // passages.ts:63 — the iron canopy over the opening, on two brackets: a glass pane under a deep valance
  if (o.canopy) {
    // passages.ts:65
    const double c = *o.canopy, zc = z - o.proud;
    // passages.ts:66
    block(out, -W, W, zc - c, zc, y + o.h + 0.2, y + o.h + 0.3, o.iron);
    // passages.ts:67
    slabOn(out, Face::mz, zc, -W, W, y + o.h + 0.3, y + o.h + 0.34, c, p.glass);
    // passages.ts:68
    block(out, -W, W, zc - c, zc - c + 0.08, y + o.h - 0.25, y + o.h + 0.34, o.iron);
    // passages.ts:69
    for (double t = -W; t <= W + 0.01; t += W / 3) block(out, t - 0.03, t + 0.03, zc - c, zc, y + o.h + 0.3, y + o.h + 0.42, o.iron);
    // passages.ts:70
    for (int s : {-1, 1}) block(out, s * (W - 0.1) - 0.04, s * (W - 0.1) + 0.04, zc - c + 0.04, zc - c + 0.12, y + o.h - 1.2, y + o.h + 0.2, o.iron);
  }
  // passages.ts:72
  if (o.clock) {
    // passages.ts:73
    const double cy = top + 1.1, zc = z - o.proud - 0.08;
    // passages.ts:74
    block(out, -0.62, 0.62, zc - 0.1, zc + 0.05, cy - 0.62, cy + 0.62, o.iron);
    // passages.ts:75
    rectOn(out, Face::mz, zc - 0.1, -0.5, 0.5, cy - 0.5, cy + 0.5, hex("#e8e2d0"), 0.02);
    // passages.ts:76
    rectOn(out, Face::mz, zc - 0.1, -0.03, 0.03, cy, cy + 0.38, dark, 0.04);
    // passages.ts:77
    rectOn(out, Face::mz, zc - 0.1, 0, 0.28, cy - 0.03, cy + 0.03, dark, 0.04);
  }
  // passages.ts:79 — the gallery behind: floor, ceiling, the shopfronts down both walls, lamps, a lit end
  block(out, -hw, hw, z + 0.1, far, y - 0.05, y + 0.04, PAVING);
  // passages.ts:81
  block(out, -hw, hw, z + 0.1, far, y + o.ceil, y + o.ceil + 0.2, shade(p.deep, 0.7));
  // passages.ts:82
  for (int s : {-1, 1}) {
    // passages.ts:83
    block(out, s < 0 ? -hw - 0.3 : hw, s < 0 ? -hw : hw + 0.3, z + 0.1, far, y, y + o.ceil + 0.2, shade(o.iron, 1.1));
    // passages.ts:84
    const Face face = s < 0 ? Face::px : Face::mx;
    const double plane = s * hw;
    // passages.ts:85
    for (double t = z + 0.6; t + 1.6 < far; t += 2.2) {
      // passages.ts:86
      rectOn(out, face, plane, t, t + 1.6, y + 0.35, y + 2.5, LAMP, 0.02);
      // passages.ts:87
      rectOn(out, face, plane, t - 0.12, t + 1.72, y + 2.6, y + 3.0, p.trim, 0.04);
    }
    // passages.ts:89
    rectOn(out, face, plane, z + 0.1, far, y + 3.2, y + o.ceil - 0.3, p.stone, 0.03);
  }
  // passages.ts:91 — the lamps hung down the gallery
  for (double t = z + 1.2; t < far - 0.4; t += 2.6) {
    // passages.ts:92
    block(out, -0.015, 0.015, t - 0.015, t + 0.015, y + o.ceil - 0.6, y + o.ceil, dark);
    // passages.ts:93
    prism(out, 0, t, y + o.ceil - 1.0, y + o.ceil - 0.6, 0.16, 6, LAMP);
  }
  // passages.ts:95
  litOn(out, Face::mz, far, -hw, hw, y, y + o.ceil, WARM, 0.02);
}

}  // namespace batch6_passages_ts

namespace batch6_passages {
using namespace batch6_passages_ts;

// passages.ts:98 — LE PASSAGE DES PANORAMAS, 11 boulevard Montmartre: a narrow mouth, gilt name on a dark band over it, shopfronts down both sides, the flats carried over.
inline void passagePanoramas(MeshBuilder& out, const Fit& fit) {
  // passages.ts:100
  Mouth o;
  o.stone = "#dcd1b9";
  o.iron = hex("#2b2018");
  o.open = 2.9;
  o.h = 3.6;
  o.jamb = 0.9;
  o.proud = 0.35;
  o.band = 0.9;
  o.name = "PASSAGE DES PANORAMAS";
  o.letter = 0.3;
  o.up = 15;
  o.ceil = 4.4;
  o.depth = 6;
  mouth(out, fit, o);
}

// passages.ts:102 — LE PASSAGE JOUFFROY, 10 boulevard Montmartre: the glass-and-iron canopy over the mouth, the name in its band, the clock above.
inline void passageJouffroy(MeshBuilder& out, const Fit& fit) {
  // passages.ts:104
  Mouth o;
  o.stone = "#dcd1b9";
  o.iron = hex("#2f4a3c");
  o.open = 3.8;
  o.h = 3.7;
  o.jamb = 1.0;
  o.proud = 0.4;
  o.band = 1.0;
  o.name = "PASSAGE JOUFFROY";
  o.letter = 0.4;
  o.canopy = 1.4;
  o.clock = true;
  o.up = 15;
  o.ceil = 4.6;
  o.depth = 6;
  mouth(out, fit, o);
}

// passages.ts:106 — LA GALERIE VIVIENNE, 4 rue des Petits-Champs: the round-headed portal of carved stone with the name gilt over it, iron gates dark in the opening, the gallery with its shops running back.
inline void galerieVivienne(MeshBuilder& out, const Fit& fit) {
  // passages.ts:108
  Mouth o;
  o.stone = "#dcd1b9";
  o.iron = hex("#2a2a26");
  o.open = 3.4;
  o.h = 4.6;
  o.jamb = 0.8;
  o.proud = 0.5;
  o.band = 0.9;
  o.name = "GALERIE VIVIENNE";
  o.letter = 0.38;
  o.round = true;
  o.up = 0;
  o.ceil = 5.4;
  o.depth = 6;
  mouth(out, fit, o);
}

}  // namespace batch6_passages
}  // namespace geo
