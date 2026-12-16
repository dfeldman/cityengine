// landmarks/paris/worship.ts — synagogueNazareth (Synagogue Nazareth, 15 rue Notre-Dame-de-Nazareth: a low buff-stone street screen
// with a crenellated parapet, a big round-arched blue portal, and a pale rendered nave gable with a star rose and a clock).
// Line-by-line; `// worship.ts:N`. block2 (worship.ts:190) and discZ (worship.ts:218) are file-local helpers.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "kit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"

namespace geo {
namespace synagogueNazareth_ts {

// worship.ts:203-217 — constants
constexpr double SN_INSET = 0.2;       // walls inset from the footprint
constexpr double SN_FRONT_H = 9.2;     // street screen height (below the crenellation)
constexpr double SN_FRONT_DEPTH = 9.0; // screen thickness before the nave starts
constexpr double SN_CREN_H = 0.75;     // merlon height
constexpr double SN_CREN_PITCH = 1.1;  // merlon spacing
constexpr double SN_NAVE_INSET = 0.6;  // nave wall inset from the footprint sides
constexpr double SN_EAVES = 14.5;      // nave eaves
constexpr double SN_RIDGE = 17.8;      // nave ridge
constexpr double SN_DOOR_W = 3.4;      // portal clear width
constexpr double SN_DOOR_H = 5.6;      // portal clear height
constexpr double SN_ROSE_R = 1.9;      // rose window radius
constexpr double SN_ROSE_Y = 12.0;     // rose window centre height
constexpr double SN_CLOCK_R = 0.6;     // clock radius

// worship.ts:190-192 block2 (file-local): a box from its two corners, tagged
inline void block2(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour,
                   double tag) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}

// worship.ts:218-226 discZ (file-local): a disc facing -z built from horizontal strips
inline void discZ(MeshBuilder& out, double plane, double cx, double cy, double r, const Rgb& colour, double proud) {
  const int n = 9;
  for (int i = 0; i < n; i++) {
    const double y0 = -r + (2 * r * i) / n, y1 = -r + (2 * r * (i + 1)) / n, ym = (y0 + y1) / 2;
    pane(out, Face::mz, plane, cx, cy + y0, 2 * std::sqrt(jsMax(0, r * r - ym * ym)), y1 - y0, colour, proud);
  }
}

}  // namespace synagogueNazareth_ts

// worship.ts:226 synagogueNazareth. Local -z is the street front (outward normal of the 12.8 m SW edge).
inline void synagogueNazareth(MeshBuilder& out, const Fit& fit) {
  using synagogueNazareth_ts::block2;
  using synagogueNazareth_ts::discZ;
  using synagogueNazareth_ts::SN_INSET;
  using synagogueNazareth_ts::SN_FRONT_H;
  using synagogueNazareth_ts::SN_FRONT_DEPTH;
  using synagogueNazareth_ts::SN_CREN_H;
  using synagogueNazareth_ts::SN_CREN_PITCH;
  using synagogueNazareth_ts::SN_NAVE_INSET;
  using synagogueNazareth_ts::SN_EAVES;
  using synagogueNazareth_ts::SN_RIDGE;
  using synagogueNazareth_ts::SN_DOOR_W;
  using synagogueNazareth_ts::SN_DOOR_H;
  using synagogueNazareth_ts::SN_ROSE_R;
  using synagogueNazareth_ts::SN_ROSE_Y;
  using synagogueNazareth_ts::SN_CLOCK_R;
  const double PI = 3.141592653589793;  // Math.PI

  // worship.ts:227-229
  const Rgb stone = hex("#c4a578"), dark = hex("#2a2620"), door = hex("#1f3566"), glass = hex("#3a4a6a"), render = hex("#e6e0d0"),
            slate = hex("#6a6e74"), lite = hex("#d3b88a"), gold = hex("#b8963e");
  const double ASH = surfaceTag("ashlar"), STU = surfaceTag("stucco");
  // worship.ts:230
  const double x0 = -fit.hx + SN_INSET, x1 = fit.hx - SN_INSET, z0 = -fit.hz + SN_INSET, zEnd = fit.hz - SN_INSET;
  const double cx = (x0 + x1) / 2, W = x1 - x0, zn = z0 + SN_FRONT_DEPTH;
  // the stone screen, its string course and the crenellated parapet (worship.ts:232-237)
  block2(out, x0, x1, z0, zn, 0, SN_FRONT_H, stone, ASH);
  block2(out, x0 - 0.08, x1 + 0.08, z0 - 0.2, zn, SN_FRONT_H - 0.5, SN_FRONT_H + 0.15, lite, ASH);
  block2(out, x0 - 0.05, x1 + 0.05, z0 - 0.1, zn, 0, 0.6, shade(stone, 0.85), ASH);
  const double nmD = std::floor(W / SN_CREN_PITCH);
  const int nm = (int)nmD;
  for (int i = 0; i < nm; i++) {
    const double t = x0 + ((i + 0.5) * W) / nm;
    block2(out, t - 0.3, t + 0.3, z0 - 0.1, z0 + 0.35, SN_FRONT_H + 0.15, SN_FRONT_H + 0.15 + SN_CREN_H, lite, ASH);
  }
  // central portal: pilasters, two archivolts, the fanlighted blue door (worship.ts:239-249)
  const double pw = SN_DOOR_W;
  for (const double s : {-1.0, 1.0})
    block2(out, cx + s * (pw / 2 + 0.55) - 0.3, cx + s * (pw / 2 + 0.55) + 0.3, z0 - 0.3, z0, 0, SN_DOOR_H - 0.6, lite, ASH);
  archedPane(out, z0 - 0.02, cx, 0, pw + 2.6, SN_DOOR_H + 1.9, lite);
  archedPane(out, z0 - 0.05, cx, 0, pw + 1.7, SN_DOOR_H + 1.3, stone);
  archedPane(out, z0 - 0.08, cx, 0, pw + 0.8, SN_DOOR_H + 0.6, lite);
  archedPane(out, z0 - 0.11, cx, 0, pw, SN_DOOR_H, door);
  pane(out, Face::mz, z0 - 0.15, cx, 0, 0.08, SN_DOOR_H * 0.62, dark, 0.02);       // the door's centre seam
  pane(out, Face::mz, z0 - 0.15, cx, SN_DOOR_H * 0.62, pw, 0.08, dark, 0.02);      // transom bar under the fanlight
  // flank bays: a pair of narrow arched windows low down, a small round window above (worship.ts:250-258)
  for (const double s : {-1.0, 1.0}) {
    const double bx = cx + s * (pw / 2 + 0.55 + (x1 - cx - pw / 2 - 0.55) / 2 + 0.2);
    for (const double d : {-0.6, 0.6}) {
      archedPane(out, z0 - 0.02, bx + d, 1.4, 0.95, 3.2, lite);
      archedPane(out, z0 - 0.06, bx + d, 1.5, 0.65, 2.9, glass);
    }
    discZ(out, z0 - 0.02, bx, 6.9, 0.62, lite, 0.03);
    discZ(out, z0 - 0.06, bx, 6.9, 0.42, dark, 0.03);
  }
  // the nave behind: rendered, under a slate gable whose end shows over the screen with its rose and clock (worship.ts:260-263)
  const double nl = x0 + SN_NAVE_INSET - SN_INSET, nr = x1 - SN_NAVE_INSET + SN_INSET, zf = zn - 0.5;
  block2(out, nl, nr, zf, zEnd, 0, SN_EAVES, render, STU);
  roof(out, nl, nr, zf, zEnd, SN_EAVES, SN_RIDGE - SN_EAVES, (nr - nl) / 2, 0, slate);
  block2(out, nl - 0.1, nr + 0.1, zf - 0.15, zf, SN_EAVES - 0.35, SN_EAVES, shade(render, 0.92), STU);  // the eaves cornice on the gable face
  const double zg = zf - 0.02;
  discZ(out, zg - 0.02, cx, SN_ROSE_Y, SN_ROSE_R + 0.3, shade(lite, 0.9), 0.03);  // the moulded surround
  discZ(out, zg - 0.06, cx, SN_ROSE_Y, SN_ROSE_R, dark, 0.03);
  discZ(out, zg - 0.1, cx, SN_ROSE_Y, SN_ROSE_R * 0.78, glass, 0.03);
  for (int k = 0; k < 3; k++) {  // star tracery spokes
    const double a = (k * PI) / 3;
    for (int j = -3; j <= 3; j++) {
      if (!j) continue;
      const double px = jsCos(a) * j * SN_ROSE_R * 0.24, py = jsSin(a) * j * SN_ROSE_R * 0.24;
      pane(out, Face::mz, zg - 0.14, cx + px, SN_ROSE_Y + py - 0.13, 0.26, 0.26, lite, 0.02);
    }
  }
  discZ(out, zg - 0.04, cx, SN_EAVES + 2.1, SN_CLOCK_R + 0.12, lite, 0.03);
  discZ(out, zg - 0.08, cx, SN_EAVES + 2.1, SN_CLOCK_R, hex("#efe8d2"), 0.03);
  pane(out, Face::mz, zg - 0.12, cx, SN_EAVES + 2.1, 0.06, SN_CLOCK_R * 0.8, dark, 0.02);
  pane(out, Face::mz, zg - 0.12, cx + 0.15, SN_EAVES + 2.05, SN_CLOCK_R * 0.5, 0.06, dark, 0.02);
  block2(out, cx - 0.12, cx + 0.12, zg - 0.1, zg, SN_RIDGE - 0.1, SN_RIDGE + 0.5, gold, 0);  // small finial on the gable
}

}  // namespace geo
