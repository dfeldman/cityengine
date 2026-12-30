// landmarks/paris/notre-dame-full.ts — notreDameFull (row 42 of docs/archive/runtime/LANDMARKS-50.md). Line-by-line port; `// notre-dame-full.ts:N` tags.
// File-local helpers (disc) live in notre_dame_full_ts. Math.sin/cos/hypot are the V8 ports; `i / n` with int i is double division.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {

namespace notre_dame_full_ts {
// notre-dame-full.ts:3 (the cathedral's own PI literal, Math.PI)
inline constexpr double PI = 3.141592653589793;
// notre-dame-full.ts:9 — function disc(out, cx, cy, cz, r, colour, _tag = FIXED, n = 16): a disc on a wall facing -z
inline void disc(MeshBuilder& out, double cx, double cy, double cz, double r, const Rgb& colour, double tag, int n = 16) {
  for (int i = 0; i < n; i += 2) {
    auto p = [&](int k) -> V3 {
      const double a = (static_cast<double>(k) / n) * PI * 2;
      return {cx + jsCos(a) * r, cy + jsSin(a) * r, cz};
    };
    out.quad({{p(i), p(i + 1), p(i + 2), V3{cx, cy, cz}}}, V3{0, 0, -1}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, colour, FIXED);
  }
}
using Pt2 = std::array<double, 2>;
using Outline = std::vector<Pt2>;
}  // namespace notre_dame_full_ts

// notre-dame-full.ts:39 — export function notreDameFull(out, fit)
inline void notreDameFull(MeshBuilder& out, const Fit& fit) {
  using namespace notre_dame_full_ts;
  const Rgb stone = hex("#d0c7b3");
  const Rgb shadowStone = shade(stone, 0.84);
  const Rgb deepStone = shade(stone, 0.7);
  const Rgb lead = hex("#7a838a");
  const Rgb leadDark = shade(lead, 0.85);
  const Rgb glass = hex("#2c3448");
  const Rgb dark = hex("#262523");
  const Rgb copper{0.35, 0.55, 0.47};
  const Rgb gold{0.84, 0.66, 0.26};
  const double L = std::min(std::max(fit.hz, 56.0), 66.0);   // notre-dame-full.ts:49
  const double W = std::min(std::max(fit.hx, 20.0), 25.0);   // notre-dame-full.ts:50
  const double zf = -L;                                       // notre-dame-full.ts:51
  // notre-dame-full.ts:54 a stone plinth down into the ground
  block(out, -W - 2, W + 2, zf - 0.5, L + 14, -4, 0.02, shade(stone, 0.8));
  const double fw = std::min(W, 20.5);   // notre-dame-full.ts:55 half the west front
  const double tIn = 5.5;                // notre-dame-full.ts:56 the towers' inner edge (half the middle bay)
  const double front = 12;               // notre-dame-full.ts:57 the west block's depth
  const double nave = 6.5;               // notre-dame-full.ts:58 half the nave
  const double eaves = 33;               // notre-dame-full.ts:59
  const double zb = zf + front;          // notre-dame-full.ts:60 back of the west block

  // notre-dame-full.ts:65 ---------- the west block: solid to the gallery, set back behind the gallery's screen, then the towers
  block(out, -fw, fw, zf, zb, 0, 32.4, stone);
  block(out, -fw - 0.3, fw + 0.3, zf - 0.5, zb, 32.4, 33, shadowStone);
  for (const double sx : {-1.0, 1.0}) {
    const double x0 = sx > 0 ? tIn : -fw;
    const double x1 = sx > 0 ? fw : -tIn;
    block(out, x0, x1, zf + 2.2, zb, 33, 44, stone);
    block(out, x0, x1, zf, zb, 44, 45.2, shadowStone);
    block(out, x0 - 0.3, x1 + 0.3, zf - 0.4, zb + 0.3, 45.2, 46, stone);
    block(out, x0, x1, zf, zb, 46, 68.4, stone);
    block(out, x0 - 0.35, x1 + 0.35, zf - 0.35, zb + 0.35, 68.4, 69.5, shadowStone);
    for (const auto& c : std::array<std::array<double, 2>, 4>{{{x0, zf}, {x1, zf}, {x0, zb}, {x1, zb}}}) prism(out, c[0], c[1], 69.5, 70.6, 0.35, 6, shadowStone, FIXED, 0.1);
    // corner buttresses up the tower
    for (const double bx : {x0, x1}) {
      block(out, bx - 0.8, bx + 0.8, zf - 0.7, zf + 0.9, 46, 64, shade(stone, 0.95));
      block(out, bx - 0.8, bx + 0.8, zb - 0.9, zb + 0.7, 46, 64, shade(stone, 0.95));
    }
    // the belfry lancets: two per face, very tall, on the front, back and outer side
    auto belfry = [&](MeshBuilder& part, double t) {
      pointedPane(part, -0.03, t, 47, 3.3, 17.3, deepStone);
      pointedPane(part, -0.06, t, 47.4, 2.5, 16.4, dark);
      pane(part, Face::mz, -0.08, t, 47.4, 0.18, 13.6, shadowStone, 0.02);
    };
    const double tw = x1 - x0;
    MeshBuilder faceF;
    for (const double u : {0.28, 0.72}) belfry(faceF, x0 + tw * u);
    placed(out, faceF, 0, 0, zf);
    MeshBuilder faceB;
    for (const double u : {0.28, 0.72}) belfry(faceB, -(x0 + tw * u));
    placed(out, faceB, PI, 0, zb);
    // on the outer side: a part at the origin, turned to face out along x, local x running along world z
    MeshBuilder side;
    for (const double u : {0.28, 0.72}) belfry(side, front * (u - 0.5));
    placed(out, side, sx > 0 ? -PI / 2 : PI / 2, sx > 0 ? x1 : x0, zf + front / 2);
  }
  // notre-dame-full.ts:96 the middle bay above the gallery: open to the sky; the nave's gable stands behind it
  block(out, -tIn, tIn, zb - 1.2, zb, 33, 44, stone);

  // notre-dame-full.ts:101 the front's decoration, drawn on a wall at z = 0 facing -z, then placed on the front
  MeshBuilder f;
  // notre-dame-full.ts:103 four buttresses, dividing the front into three bays
  for (const double bx : {-fw + 1.2, -tIn, tIn, fw - 1.2}) {
    block(f, bx - 1.3, bx + 1.3, -1.6, 0, 0, 15.5, stone);
    block(f, bx - 1.2, bx + 1.2, -1.1, 0, 15.5, 32.4, stone);
    prism(f, bx, -1.75, 5.2, 8.4, 0.45, 6, shadowStone, FIXED, 0.35);   // a statue on it
  }
  // notre-dame-full.ts:114 the portals, as real recesses (BUGS.md #21)
  auto archOutline = [](double w, double h) -> Outline {
    const double spring = std::max(0.5, h - w * 0.866);
    const double k = (h - spring) / (w * 0.866);
    Outline pts{{-w / 2, 0}, {-w / 2, spring}};
    for (int i = 1; i <= 8; i++) {
      const double th = PI - (static_cast<double>(i) / 8) * (PI / 3);
      pts.push_back({w / 2 + w * jsCos(th), spring + k * w * jsSin(th)});
    }
    for (int i = 7; i >= 0; i--) {
      const double th = PI - (static_cast<double>(i) / 8) * (PI / 3);
      pts.push_back({-(w / 2 + w * jsCos(th)), spring + k * w * jsSin(th)});
    }
    pts.push_back({w / 2, 0});
    return pts;
  };
  // notre-dame-full.ts:131 a band between two outlines of the same count at one depth (facing -z), or the same outline at two depths
  auto band = [&](double x, const Outline& a, const Outline& b, double za, double zb2, const Rgb& c) {
    for (size_t i = 1; i < a.size(); i++) {
      const std::array<V3, 4> q{{{x + a[i - 1][0], a[i - 1][1], za}, {x + a[i][0], a[i][1], za}, {x + b[i][0], b[i][1], zb2}, {x + b[i - 1][0], b[i - 1][1], zb2}}};
      V3 n;
      if (za == zb2) n = {0, 0, -1};
      else {
        // inward: towards the outline's middle
        const double mx = (a[i - 1][0] + a[i][0]) / 2;
        const double my = (a[i - 1][1] + a[i][1]) / 2;
        const double dx = -(a[i][1] - a[i - 1][1]);
        const double dy = a[i][0] - a[i - 1][0];
        const double l = jsOr1(jsHypot({dx, dy}));
        const double toward = dx * (0 - mx) + dy * ((a[0][1] + a[a.size() / 2][1]) / 2 - my) > 0 ? 1 : -1;
        n = {(dx / l) * toward, (dy / l) * toward, 0};
      }
      f.quad(q, n, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, FIXED);
    }
  };
  // notre-dame-full.ts:149
  auto portal = [&](double x, double w, double h) {
    const int steps = 5;
    const double depth = 1.55;
    auto outline = [&](int k) -> Outline { return archOutline(w + (steps - k) * 0.6, h + (steps - k) * 0.6); };
    // the porch: its face round the outermost arch, as a rectangle-to-arch band, and its sides and top
    const double W0 = w + steps * 0.6 + 2.2;
    // under the Gallery of Kings, which starts at 15 m
    const double H0 = std::min(14.6, h + steps * 0.6 + 0.8);
    const Outline o0 = outline(0);
    const double cy = H0 * 0.45;
    Outline rect;
    for (const Pt2& p : o0) {
      const double px = p[0], py = p[1];
      const double dx = px;
      const double dy = py - cy;
      const double t = std::min(dx == 0 ? INFINITY : (W0 / 2) / std::fabs(dx), dy == 0 ? INFINITY : dy > 0 ? (H0 - cy) / dy : cy / -dy);
      rect.push_back({dx * t, cy + dy * t});
    }
    band(x, rect, o0, -depth, -depth, stone);
    block(f, x - W0 / 2, x + W0 / 2, -depth, -0.02, H0, H0 + 0.35, shade(stone, 1.03));
    // the archivolts stepping back: each face, then its reveal to the next
    for (int k = 0; k < steps; k++) {
      const double z0 = -depth + (k * depth) / steps;
      const double z1 = -depth + ((k + 1) * depth) / steps;
      const Outline a = outline(k);
      const Outline b = outline(k + 1);
      band(x, a, a, z0, z1, k % 2 ? shade(stone, 0.72) : shadowStone);
      band(x, a, b, z1, z1, k % 2 ? shadowStone : shade(stone, 0.86 - k * 0.03));
    }
    pointedPane(f, -0.06, x, 0, w, h, shade(stone, 0.93));                                  // the tympanum
    pane(f, Face::mz, -0.07, x, 0, w, h * 0.42, dark, 0.01);                                 // the doors
    pane(f, Face::mz, -0.08, x, h * 0.42, w, 0.5, shadowStone, 0.01);                        // the lintel
    pane(f, Face::mz, -0.09, x, 0, 0.5, h * 0.42, stone, 0.01);                              // the trumeau
    // the jamb statues, standing in the reveals either side of the doorway
    for (const double sd : {-1.0, 1.0}) {
      for (int j = 0; j < 4; j++) prism(f, x + sd * (w / 2 + 0.3 + j * 0.6), -0.3 - j * 0.3, 1.4, 4.3, 0.24, 6, shadowStone, FIXED, 0.2);
    }
  };
  portal(0, 7.2, 12.5);     // notre-dame-full.ts:185
  portal(-13, 5.8, 10.8);
  portal(13, 5.8, 10.8);
  // notre-dame-full.ts:188 the Gallery of Kings: a moulding, 28 niches with a king in each, a moulding
  pane(f, Face::mz, -0.3, 0, 15.6, 2 * fw, 0.7, shadowStone, 0.02);
  for (int i = 0; i < 28; i++) {
    const double x = -fw + 0.75 + ((2 * fw - 1.5) * (i + 0.5)) / 28;
    pointedPane(f, -0.04, x, 16.4, 1.05, 3.7, deepStone);
    prism(f, x, -0.25, 16.4, 19.3, 0.3, 6, stone, FIXED, 0.24);
    box(f, x, 19.45, -0.25, 0.2, 0.15, 0.2, stone, FIXED);
  }
  pane(f, Face::mz, -0.3, 0, 20.3, 2 * fw, 0.8, shadowStone, 0.02);
  // notre-dame-full.ts:198 a rose, with its tracery: spokes, two rings, an inner rose
  auto rose = [&](MeshBuilder& part, double x, double y, double r) {
    notre_dame_full_ts::disc(part, x, y, -0.02, r + 0.9, shadowStone, FIXED, 32);
    notre_dame_full_ts::disc(part, x, y, -0.04, r, glass, FIXED, 32);
    for (int i = 0; i < 24; i++) {
      const double a = (static_cast<double>(i) / 24) * PI * 2;
      beam(part, V3{x + jsCos(a) * r * 0.3, y + jsSin(a) * r * 0.3, -0.07}, V3{x + jsCos(a) * r, y + jsSin(a) * r, -0.07}, r * 0.014 + 0.02, stone);
    }
    for (const double rr : {r * 0.62, r * 0.98}) {
      for (int i = 0; i < 32; i++) {
        const double a0 = (static_cast<double>(i) / 32) * PI * 2;
        const double a1 = (static_cast<double>(i + 1) / 32) * PI * 2;
        beam(part, V3{x + jsCos(a0) * rr, y + jsSin(a0) * rr, -0.07}, V3{x + jsCos(a1) * rr, y + jsSin(a1) * rr, -0.07}, r * 0.016 + 0.02, stone);
      }
    }
    notre_dame_full_ts::disc(part, x, y, -0.08, r * 0.3, shadowStone, FIXED, 16);
    notre_dame_full_ts::disc(part, x, y, -0.09, r * 0.22, glass, FIXED, 16);
  };
  rose(f, 0, 26.6, 4.8);   // notre-dame-full.ts:215
  // notre-dame-full.ts:217 the tower bays' paired lancets under a relieving arch, with an oculus between their heads
  for (const double s : {-1.0, 1.0}) {
    const double x = s * (tIn + fw) / 2;
    pointedPane(f, -0.02, x, 21.8, 7.2, 10, deepStone);
    for (const double d : {-1.7, 1.7}) {
      pointedPane(f, -0.04, x + d, 22, 2.4, 7.6, glass);
      pane(f, Face::mz, -0.05, x + d, 22, 0.14, 6, stone, 0.01);
    }
    notre_dame_full_ts::disc(f, x, 30.1, -0.05, 0.9, glass, FIXED, 12);
  }
  // notre-dame-full.ts:227 the Virgin between two angels, on the balustrade before the rose
  for (const std::array<double, 2> xh : {std::array<double, 2>{0, 2.8}, std::array<double, 2>{-3.2, 2.4}, std::array<double, 2>{3.2, 2.4}})
    prism(f, xh[0], -0.8, 21.1, 21.1 + xh[1], 0.42, 8, stone, FIXED, 0.28);
  // notre-dame-full.ts:229 the open gallery: slender columns and pointed arches across the whole front, the sky behind in the middle
  const int cols = 30;
  for (int i = 0; i <= cols; i++) {
    const double x = -fw + (2 * fw * i) / cols;
    box(f, x, 38.2, -0.3, 0.13, 5.2, 0.13, stone, FIXED);
    if (i < cols) {
      const double x1 = -fw + (2 * fw * (i + 1)) / cols;
      const double mx = (x + x1) / 2;
      beam(f, V3{x, 43.4, -0.3}, V3{mx, 44.2, -0.3}, 0.1, stone);
      beam(f, V3{mx, 44.2, -0.3}, V3{x1, 43.4, -0.3}, 0.1, stone);
    }
  }
  pane(f, Face::mz, -0.3, 0, 44.2, 2 * fw, 1.0, shadowStone, 0.08);
  placed(out, f, 0, 0, zf);   // notre-dame-full.ts:241

  // notre-dame-full.ts:243 ---------- the nave, the aisles, the transept, the choir and the chevet
  const double apseR = nave + 1.8;
  const double zApse = L - apseR - 2;
  const double zT = zb + (zApse - zb) * 0.52;
  const double tr = 7;   // half the transept
  // notre-dame-full.ts:249 the nave's gable against the west block
  MeshBuilder gab;
  gab.quad({{{-nave - 0.4, eaves, 0}, {nave + 0.4, eaves, 0}, {0, eaves + 13, 0}, {0, eaves + 13, 0}}}, V3{0, 0, -1},
           {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, stone, FIXED);
  placed(out, gab, 0, 0, zb - 0.2);
  block(out, -nave, nave, zb, zApse, 0, eaves, stone);
  roof(out, -nave - 0.5, nave + 0.5, zb, zApse, eaves, 13, nave + 0.5, 0, lead);
  block(out, -0.25, 0.25, zb, zApse, eaves + 12.9, eaves + 13.6, leadDark);   // the ridge crest
  // notre-dame-full.ts:256 the aisles and clerestory
  for (const double sx : {-1.0, 1.0}) {
    const double x0 = sx > 0 ? nave : -W;
    const double x1 = sx > 0 ? W : -nave;
    block(out, x0, x1, zb, zApse, 0, 19, stone);
    roof(out, x0 - 0.3, x1 + 0.3, zb, zApse, 19, 4, (x1 - x0) / 2 + 0.3, 0, lead);
    // clerestory lancets on the nave wall, and the aisle windows, drawn along each flank. A part turned by
    // -pi/2 faces +x, and its local x runs along world -z (pi/2: faces -x, local x along +z)
    MeshBuilder cl;
    MeshBuilder ai;
    for (double z = zb + 4; z < zApse - 2; z += 6.6) {
      if (std::fabs(z - zT) < tr + 1) continue;
      const double t = sx > 0 ? -z : z;
      pointedPane(cl, -0.03, t, 23.5, 2.6, 8.8, shadowStone);
      pointedPane(cl, -0.05, t, 23.9, 2, 8, glass);
      pane(cl, Face::mz, -0.06, t, 23.9, 0.12, 5.6, stone, 0.01);
      pointedPane(ai, -0.03, t, 5, 2.4, 9, shadowStone);
      pointedPane(ai, -0.05, t, 5.4, 1.8, 8.2, glass);
    }
    placed(out, cl, sx > 0 ? -PI / 2 : PI / 2, sx * nave, 0);
    placed(out, ai, sx > 0 ? -PI / 2 : PI / 2, sx * W, 0);
  }
  // notre-dame-full.ts:278 the transept across the whole width, as tall as the nave, and its two fronts
  const double te = W + 1.5;
  block(out, -te, te, zT - tr, zT + tr, 0, eaves, stone);
  roof(out, -te - 0.3, te + 0.3, zT - tr, zT + tr, eaves, 13, 0, tr, lead);
  for (const double sx : {-1.0, 1.0}) {
    MeshBuilder t;
    // the gable, the great rose with a band of lancets under it, the small rose in the gable, the portal
    t.quad({{{-tr, eaves, 0}, {tr, eaves, 0}, {0, eaves + 12.5, 0}, {0, eaves + 12.5, 0}}}, V3{0, 0, -1},
           {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, stone, FIXED);
    rose(t, 0, 24.5, 5.8);
    for (int i = 0; i < 9; i++) pointedPane(t, -0.04, -4.8 + i * 1.2, 16.2, 0.8, 1.9, glass);
    rose(t, 0, eaves + 5, 1.6);
    for (int k = 0; k < 4; k++) pointedPane(t, -0.02 - k * 0.01, 0, 0, 5.2 + (3 - k) * 0.6, 10 + (3 - k) * 0.6, k % 2 ? shadowStone : shade(stone, 0.9));
    pointedPane(t, -0.08, 0, 0, 5.2, 10, shade(stone, 0.93));
    pane(t, Face::mz, -0.09, 0, 0, 5.2, 4.2, dark, 0.01);
    // its gable over the portal, and the pinnacle turrets at the corners of the front
    t.quad({{{-3.6, 10.6, -0.4}, {3.6, 10.6, -0.4}, {0, 15.5, -0.4}, {0, 15.5, -0.4}}}, V3{0, 0, -1},
           {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, shadowStone, FIXED);
    for (const double px : {-tr, tr}) {
      prism(t, px, -0.6, 0, 34, 1.3, 8, stone, FIXED);
      prism(t, px, -0.6, 34, 42, 1.3, 8, stone, FIXED, 0.9);
      prism(t, px, -0.6, 42, 50, 0.9, 8, stone, FIXED, 0.06);
    }
    placed(out, t, sx > 0 ? -PI / 2 : PI / 2, sx * te, zT);
  }
  // notre-dame-full.ts:303 the chevet: the choir's end, polygonal, its lancets, over the lower ambulatory
  prism(out, 0, zApse, 0, eaves, apseR, 10, stone, FIXED);
  prism(out, 0, zApse, eaves, eaves + 11, apseR + 0.5, 10, lead, FIXED, 0.4);
  prism(out, 0, zApse, 0, 19, W - 1.5, 14, stone, FIXED);
  prism(out, 0, zApse, 19, 22.5, W - 1.2, 14, lead, FIXED, apseR);
  // notre-dame-full.ts:308 the radiating chapels' lancets round the ambulatory, one a facet (the choir side has none)
  for (int i = 0; i < 14; i++) {
    const double a = ((i + 0.5) / 14) * PI * 2;
    if (jsCos(a) < -0.3) continue;
    MeshBuilder w;
    pointedPane(w, -0.03, 0, 6, 2.2, 9, shadowStone);
    pointedPane(w, -0.05, 0, 6.4, 1.6, 8.2, glass);
    const double r = (W - 1.5) * jsCos(PI / 14);
    placed(out, w, a + PI, jsSin(a) * r, zApse + jsCos(a) * r);
  }
  // notre-dame-full.ts:317
  for (int i = 0; i < 10; i++) {
    const double a = ((i + 0.5) / 10) * PI * 2;
    if (jsCos(a) < -0.2) continue;   // not into the choir
    MeshBuilder w;
    pointedPane(w, -0.03, 0, 23.5, 2.4, 8.8, shadowStone);
    pointedPane(w, -0.05, 0, 23.9, 1.8, 8, glass);
    const double r = apseR * jsCos(PI / 10);
    // a facet facing out along (sin a, cos a): a -z part turned by a + pi faces (sin a, cos a)
    placed(out, w, a + PI, jsSin(a) * r, zApse + jsCos(a) * r);
  }

  // notre-dame-full.ts:328 ---------- the flying buttresses: slender piers with pinnacles, and flyers ARCHED up to the high wall
  // A pier and its flyer. The piers are slender and many-sided, stepping in with their pinnacles, and the flyer leaps from
  // the pier's head up to the wall as a thin arched rib with a lighter strut above it (BUGS.md #21).
  auto flyer = [&](double px, double pz, double tx, double tz, double head = 21) {
    prism(out, px, pz, 0, head - 4, 0.95, 8, stone, FIXED, 0.8);
    prism(out, px, pz, head - 4, head, 0.8, 8, stone, FIXED, 0.62);
    prism(out, px, pz, head, head + 2.2, 0.62, 8, stone, FIXED, 0.5);
    prism(out, px, pz, head + 2.2, head + 8, 0.5, 4, stone, FIXED, 0.02);
    const int n = 10;
    std::optional<V3> prev;
    std::optional<V3> prevTop;
    for (int i = 0; i <= n; i++) {
      const double t = static_cast<double>(i) / n;
      // the rib: from the pier's head up to the wall at 29 m, arched underneath
      const double y = head - 0.5 + (29 - head + 0.5) * t + jsSin(t * PI) * 2.2;
      const V3 p{px + (tx - px) * t, y, pz + (tz - pz) * t};
      // the coping strut above it, straight from the pinnacle's foot to the wall's head
      const V3 q{p[0], head + 1.5 + (30.5 - head - 1.5) * t, p[2]};
      if (prev) beam(out, *prev, p, 0.22, stone);
      if (prevTop) beam(out, *prevTop, q, 0.14, stone);
      if (i > 0 && i < n && i % 2 == 0) beam(out, p, q, 0.07, stone);
      prev = p;
      prevTop = q;
    }
  };
  // notre-dame-full.ts:356
  for (const double sx : {-1.0, 1.0}) {
    for (double z = zb + 7.5; z < zApse - 1; z += 6.6) {
      if (std::fabs(z - zT) < tr + 3) continue;
      flyer(sx * (W + 3), z, sx * nave, z, 21);
    }
  }
  // notre-dame-full.ts:362 the chevet's flyers are the long ones: a single leap of about fifteen metres from piers well out
  for (int i = 0; i <= 8; i++) {
    const double a = -PI / 2 + (static_cast<double>(i) / 8) * PI;
    const double R = W - 1.0;
    flyer(jsSin(a) * R, zApse + jsCos(a) * R, jsSin(a) * apseR, zApse + jsCos(a) * apseR, 24);
  }

  // notre-dame-full.ts:370 ---------- the spire over the crossing, with the green copper apostles round its foot
  prism(out, 0, zT, eaves + 9, eaves + 18, 3.6, 8, lead, FIXED, 3.1);
  for (int i = 0; i < 8; i++) {
    const double a = (static_cast<double>(i) / 8) * PI * 2;
    prism(out, jsSin(a) * 2.9, zT + jsCos(a) * 2.9, eaves + 18, eaves + 22, 0.6, 6, lead, FIXED, 0.05);
  }
  prism(out, 0, zT, eaves + 18, 93, 3, 8, lead, FIXED, 0.1);
  for (double y = eaves + 22; y < 90; y += 3.2) {
    // the crockets up its eight edges
    const double r = 3 * (1 - (y - eaves - 18) / (93 - eaves - 18)) + 0.1;
    for (int i = 0; i < 8; i++) {
      const double a = (static_cast<double>(i) / 8) * PI * 2;
      box(out, jsSin(a) * r, y, zT + jsCos(a) * r, 0.18, 0.18, 0.18, leadDark, FIXED);
    }
  }
  box(out, 0, 94.2, zT, 0.08, 1.2, 0.08, gold, FIXED);
  box(out, 0, 95.4, zT, 0.3, 0.2, 0.12, gold, FIXED);   // the rooster
  for (const std::array<int, 2> dd : {std::array<int, 2>{1, 0}, std::array<int, 2>{-1, 0}, std::array<int, 2>{0, 1}, std::array<int, 2>{0, -1}}) {
    // four copper groups stepping down the roof ridges from the spire's foot
    for (int k = 0; k < 3; k++)
      prism(out, dd[0] * (5 + k * 2.2), zT + dd[1] * (5 + k * 2.2), eaves + 11 - k * 1.7, eaves + 13.2 - k * 1.7, 0.4, 6, copper, FIXED, 0.28);
  }
}

}  // namespace geo
