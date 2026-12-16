// landmarks/paris/worship.ts — synagogueLevallois (Grande Synagogue de Levallois: pale panelled six-storey block with a
// chamfered corner, proud central bay with a perforated dot panel, star oculus over the dark door wall, tall window pairs).
// Line-by-line; `// worship.ts:N`. block2 is the file-local box helper (worship.ts:190).
#pragma once
#include <algorithm>
#include <cmath>
#include "kit.hpp"
#include "jsnum.hpp"

namespace geo {
namespace synagogueLevallois_ts {

// worship.ts:471-487 — constants
constexpr double GL_H = 25.0;           // central bay parapet
constexpr double GL_WING_H = 22.0;      // flanking wings
constexpr double GL_INSET = 0.3;        // wall inset from the fitted footprint
constexpr double GL_MID_FRAC = 0.46;    // share of the width the central bay takes
constexpr double GL_MID_PROUD = 0.5;    // how far the central bay stands proud of the wings
constexpr double GL_DOOR_W = 6.0;       // dark door wall width
constexpr double GL_DOOR_H = 5.0;       // and height
constexpr double GL_PERF_W = 6.4;       // perforated panel width
constexpr double GL_PERF_Y0 = 12.8;     // its bottom
constexpr double GL_PERF_H = 7.6;       // its height
constexpr double GL_PERF_PITCH = 0.9;   // dot spacing
constexpr double GL_PERF_DOT = 0.34;    // dot size
constexpr double GL_OCULUS_Y = 8.6;     // oculus centre height
constexpr double GL_OCULUS_R = 1.3;     // oculus radius
constexpr double GL_WIN_W = 1.0;        // tall narrow windows
constexpr double GL_WIN_H = 7.6;
constexpr double GL_WIN_PITCH = 3.6;    // window pair spacing along the wings

// worship.ts:190-192 block2 (file-local): a box from its two corners, tagged
inline void block2(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour,
                   double tag) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}

}  // namespace synagogueLevallois_ts

// worship.ts:489 synagogueLevallois. Local -z is the corner/entrance face (outward normal of the 6 m chamfer edge).
inline void synagogueLevallois(MeshBuilder& out, const Fit& fit) {
  using synagogueLevallois_ts::block2;
  using synagogueLevallois_ts::GL_H;
  using synagogueLevallois_ts::GL_WING_H;
  using synagogueLevallois_ts::GL_INSET;
  using synagogueLevallois_ts::GL_MID_FRAC;
  using synagogueLevallois_ts::GL_MID_PROUD;
  using synagogueLevallois_ts::GL_DOOR_W;
  using synagogueLevallois_ts::GL_DOOR_H;
  using synagogueLevallois_ts::GL_PERF_W;
  using synagogueLevallois_ts::GL_PERF_Y0;
  using synagogueLevallois_ts::GL_PERF_H;
  using synagogueLevallois_ts::GL_PERF_PITCH;
  using synagogueLevallois_ts::GL_PERF_DOT;
  using synagogueLevallois_ts::GL_OCULUS_Y;
  using synagogueLevallois_ts::GL_OCULUS_R;
  using synagogueLevallois_ts::GL_WIN_W;
  using synagogueLevallois_ts::GL_WIN_H;
  using synagogueLevallois_ts::GL_WIN_PITCH;

  // worship.ts:490
  const Rgb stone = hex("#dcdbd6"), seam = hex("#c8c7c1"), dark = hex("#2c2f33"), glass = hex("#3f4c58"), gold = hex("#b89a52"), plinth = hex("#a9a8a2");
  // worship.ts:491
  const double PAN = surfaceTag("panel"), CON = surfaceTag("concrete");
  // worship.ts:492
  const double x0 = -fit.hx + GL_INSET, x1 = fit.hx - GL_INSET, z0 = -fit.hz + GL_INSET, z1 = fit.hz - GL_INSET;
  // worship.ts:493
  const double W = x1 - x0, cx = (x0 + x1) / 2, mw = W * GL_MID_FRAC / 2;
  // worship.ts:494 wing front plane; the central bay stands out to z0
  const double zf = z0 + GL_MID_PROUD;
  // worship.ts:495-500
  block2(out, x0, x1, zf, z1, 0, GL_WING_H, stone, PAN);
  block2(out, cx - mw, cx + mw, z0, z1, 0, GL_H, stone, PAN);
  block2(out, x0 - 0.05, x1 + 0.05, zf - 0.05, z1 + 0.05, 0, 0.5, plinth, CON);
  block2(out, cx - mw - 0.05, cx + mw + 0.05, z0 - 0.05, z1 + 0.05, 0, 0.5, plinth, CON);
  block2(out, x0 - 0.1, x1 + 0.1, zf - 0.1, z1 + 0.1, GL_WING_H, GL_WING_H + 0.35, seam, CON);
  block2(out, cx - mw - 0.1, cx + mw + 0.1, z0 - 0.1, z1 + 0.1, GL_H, GL_H + 0.35, seam, CON);
  // worship.ts:501 panel joints: horizontal seams on the central bay front
  for (double y = 3.2; y < GL_H; y += 3.2) pane(out, Face::mz, z0, cx, y, mw * 2, 0.06, seam, 0.03);
  // worship.ts:503 dark door wall: recess, glazed centre, flanking leaves
  // worship.ts:504
  block2(out, cx - GL_DOOR_W / 2, cx + GL_DOOR_W / 2, z0 - 0.08, z0 + 0.05, 0, GL_DOOR_H, dark, CON);
  // worship.ts:505
  pane(out, Face::mz, z0 - 0.1, cx, 0.3, GL_DOOR_W * 0.4, GL_DOOR_H - 1.2, glass, 0.04);
  // worship.ts:506
  pane(out, Face::mz, z0 - 0.1, cx, GL_DOOR_H + 0.15, GL_DOOR_W + 2.4, 0.22, dark, 0.03);
  // worship.ts:507 oculus with a gold star (stacked panes: a disc approximated by three overlapping rectangles, star by two)
  // worship.ts:508
  const double r = GL_OCULUS_R;
  // worship.ts:509
  pane(out, Face::mz, z0, cx, GL_OCULUS_Y - r, r * 2, r * 2, seam, 0.04);
  // worship.ts:510
  pane(out, Face::mz, z0, cx, GL_OCULUS_Y - r * 0.8, r * 1.6, r * 1.6, dark, 0.07);
  // worship.ts:511
  pane(out, Face::mz, z0, cx, GL_OCULUS_Y - r * 0.45, r * 0.9, r * 0.9, gold, 0.1);
  // worship.ts:512
  pane(out, Face::mz, z0, cx, GL_OCULUS_Y - r * 0.12, r * 1.3, r * 0.24, gold, 0.11);
  // worship.ts:513-518 perforated panel: a grid of dark dots
  // worship.ts:514
  const double nx = std::floor(GL_PERF_W / GL_PERF_PITCH), ny = std::floor(GL_PERF_H / GL_PERF_PITCH);
  // worship.ts:515
  for (int j = 0; j < ny; j++)
    for (int i = 0; i < nx; i++) {
      // worship.ts:516
      const double off = (j % 2) * GL_PERF_PITCH / 2 - GL_PERF_PITCH / 4;
      // worship.ts:517
      pane(out, Face::mz, z0, cx + (i - (nx - 1) / 2) * GL_PERF_PITCH + off, GL_PERF_Y0 + j * GL_PERF_PITCH, GL_PERF_DOT,
           GL_PERF_DOT, dark, 0.04);
    }
  // worship.ts:519-520 small twin-arched window at the top
  for (const double d : {-0.45, 0.45}) archedPane(out, z0 - 0.02, cx + d, GL_H - 3.0, 0.7, 1.4, glass);
  // worship.ts:521-529 tall narrow window pairs: both wings on the front, and along both flanks
  auto winCol = [&](Face face, double plane, double t) {
    // worship.ts:523
    pane(out, face, plane, t - 0.7, 3.6, GL_WIN_W, GL_WIN_H, glass, 0.06);
    // worship.ts:524
    pane(out, face, plane, t + 0.7, 3.6, GL_WIN_W, GL_WIN_H, glass, 0.06);
    // worship.ts:525
    pane(out, face, plane, t - 0.7, 3.6 + GL_WIN_H + 0.1, GL_WIN_W, 0.1, dark, 0.07);
    // worship.ts:526
    pane(out, face, plane, t + 0.7, 3.6 + GL_WIN_H + 0.1, GL_WIN_W, 0.1, dark, 0.07);
    // worship.ts:527
    pane(out, face, plane, t - 0.7, 13.0, GL_WIN_W, GL_WIN_H - 1.5, glass, 0.06);
    // worship.ts:528
    pane(out, face, plane, t + 0.7, 13.0, GL_WIN_W, GL_WIN_H - 1.5, glass, 0.06);
  };
  // worship.ts:530-533
  auto row = [&](Face face, double plane, double a, double b) {
    // worship.ts:531
    const double n = jsMax(1, std::floor((b - a) / GL_WIN_PITCH)), st = (b - a) / n;
    // worship.ts:532
    for (int i = 0; i < n; i++) winCol(face, plane, a + (i + 0.5) * st);
  };
  // worship.ts:534-538
  row(Face::mz, zf, x0 + 0.8, cx - mw - 0.8);
  row(Face::mz, zf, cx + mw + 0.8, x1 - 0.8);
  row(Face::mx, x0, zf + 1, z1 - 1);
  row(Face::px, x1, zf + 1, z1 - 1);
  row(Face::pz, z1, x0 + 1, x1 - 1);
}

}  // namespace geo
