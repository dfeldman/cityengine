// lmT17: sf/margot.ts (theMargot + the at/slab/pane helpers mission-tenth.ts imports) and sf/metreon.ts (metreon_135_fourth).
// Line-by-line; `// <file>.ts:N`. The `signText` and `sign()` calls are the signs side channel (documented no-ops).
// File-local names in geo::sf_lmt17_margot_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "signage.hpp"
#include "blank_wall.hpp"

namespace geo {
namespace sf_lmt17_margot_ts {

// margot.ts:28
constexpr double FIXED_T = 0;
const Rgb CREAM{0.98, 0.94, 0.85}, SILVER{0.56, 0.59, 0.63}, FRAME_C{0.52, 0.54, 0.56}, GLASS_C{0.3, 0.47, 0.72}, SHOP{0.13, 0.15, 0.17}, BASE_C{0.3, 0.31, 0.32};
const Rgb LOUVRE{0.38, 0.38, 0.37}, ROOF_M{0.5, 0.5, 0.49}, SIGN_BLUE{0.13, 0.33, 0.72}, SIGN_RED{0.78, 0.2, 0.14}, SIGN_WHITE{0.97, 0.97, 0.95};
constexpr double G = 5.2;
constexpr int FLOORS = 10;
inline double FH = 3.3;  // margot.ts:96 `let FH`
inline double fh() { return FH; }

// margot.ts:50
inline P2 at(const EdgeAt& e, double u, double o) { return {e.a.x + e.tx * u + e.nx * o, e.a.z + e.tz * u + e.nz * o}; }

// margot.ts:52
inline void slab(MeshBuilder& out, const EdgeAt& e, double u0, double u1, double y0, double y1, double o0, double o1, const Rgb& c, double tag, double turn = 0) {
  const P2 p = at(e, (u0 + u1) / 2, (o0 + o1) / 2);
  boxAlong(out, p.x, (y0 + y1) / 2, p.z, (u1 - u0) / 2, (y1 - y0) / 2, (o1 - o0) / 2, e.heading + turn, c, tag);
}

// margot.ts:58
inline void pane(MeshBuilder& out, const EdgeAt& e, double u, double y0, double w, double h, double o, double col, double row, const Rgb& glass = GLASS_C) {
  const P2 a = at(e, u - w / 2, o);
  const P2 b = at(e, u + w / 2, o);
  const V2 uv = {col + 0.5, row + 0.5};
  out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y0 + h, b.z}, {a.x, y0 + h, a.z}}}, {e.nx, 0, e.nz}, {{uv, uv, uv, uv}}, glass, surfaceTag("glass"));
}

// margot.ts:66
inline void window_(MeshBuilder& out, const EdgeAt& e, double u, double y0, double w, double h, double base, double col, double row) {
  slab(out, e, u - w / 2 - 0.08, u + w / 2 + 0.08, y0 - 0.08, y0 + h + 0.08, base, base + 0.05, FRAME_C, FIXED_T);
  pane(out, e, u, y0, w, h, base + 0.12, col, row);
  slab(out, e, u + w * 0.12 - 0.03, u + w * 0.12 + 0.03, y0, y0 + h, base + 0.12, base + 0.16, FRAME_C, FIXED_T);
}

// margot.ts:74
inline void wall(MeshBuilder& out, const EdgeAt& e, double u0, double u1, double y0, double y1, double base, const Rgb& c) {
  slab(out, e, u0, u1, y0, y1, base - 0.3, base, c, surfaceTag("panel"));
}

// margot.ts:78
inline void punched(MeshBuilder& out, const EdgeAt& e, double u0, double u1, double n, double w, double h, double base, double colBase) {
  const double step = (u1 - u0) / n;
  for (int f = 0; f < FLOORS; f++) {
    const double y = G + f * fh() + 0.8;
    const double shift = (f % 2 == 0 ? -0.22 : 0.22) * step;
    for (int k = 0; k < (int)n; k++) {
      const double u = u0 + step * (k + 0.5) + shift;
      if (u - w / 2 < u0 + 0.4 || u + w / 2 > u1 - 0.4) continue;
      window_(out, e, u, y, w, h, base, colBase + k, f);
    }
  }
}

// margot.ts:98
inline void theMargot(MeshBuilder& out, const Fit& fit) {
  const double PANEL = surfaceTag("panel"), GRANITE = surfaceTag("granite");
  Ring R;
  if (fit.ring && fit.ring->size() >= 4) R = *fit.ring;
  else R = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  if (jsHypot({R[0].x - R.back().x, R[0].z - R.back().z}) < 0.3) R.pop_back();
  double area = 0;
  for (size_t i = 0; i < R.size(); i++) { const P2 a = R[i], b = R[(i + 1) % R.size()]; area += a.x * b.z - b.x * a.z; }
  if (area < 0) std::reverse(R.begin(), R.end());
  for (int k = 0; k < 8 && R.size() > 4; k++) {
    int found = -1;
    for (int j = 0; j < (int)R.size(); j++) {
      const P2 p = R[j];
      const P2 a = R[(j + R.size() - 1) % R.size()], b = R[(j + 1) % R.size()];
      const double cr = (p.x - a.x) * (b.z - p.z) - (p.z - a.z) * (b.x - p.x);
      if (std::fabs(cr) / jsOr1(jsHypot({p.x - a.x, p.z - a.z}) * jsHypot({b.x - p.x, b.z - p.z})) < 0.08) { found = j; break; }
    }
    if (found < 0) break;
    R.erase(R.begin() + found);
  }
  const int n = (int)R.size();
  std::vector<EdgeAt> edges;
  for (int i = 0; i < n; i++) edges.push_back(edgeAt(R, i));
  int fi = 0;
  for (int i = 0; i < n; i++) if (edges[i].L > 8 && edges[i].nz < edges[fi].nz) fi = i;
  const int ni = (fi + n - 1) % n, wi = (fi + 1) % n;
  const EdgeAt front = edges[fi];
  const EdgeAt ninth = edges[ni];

  const double H = fit.height;
  FH = (H - 1.4 - G) / FLOORS;
  const double g = jsMax(0, jsMin(fit.grade ? *fit.grade : 0.0, 2));
  const double top = H - 1.4;

  for (int i = 0; i < n; i++) {
    const EdgeAt& e = edges[i];
    if (i == fi || i == ni) continue;
    wall(out, e, 0, e.L, 0, H, 0, i == wi ? SILVER : CREAM);
    punched(out, e, 0, e.L, jsMax(1, jsRound(e.L / 5.5)), 1.5, 1.7, 0, 200 + i * 20);
  }
  capPolygon(out, R, H, ROOF_M, FIXED_T);

  const double L = front.L;
  const double c1 = L * 0.38;
  const double c2 = L * 0.73;

  for (const EdgeAt* ep : {&front, &ninth}) {
    const EdgeAt& e = *ep;
    wall(out, e, 0, e.L, g + G - 0.9, top + 1.4, 0, CREAM);
    const double bays = jsMax(2, jsRound(e.L / 4.6));
    const double bw = e.L / bays;
    slab(out, e, 0, e.L, 0, g + G - 0.9, -0.5, -0.45, SHOP, surfaceTag("glass"));
    for (int k = 0; k <= (int)bays; k++) {
      const double u = jsMin(e.L - 0.3, jsMax(0.3, k * bw));
      slab(out, e, u - 0.3, u + 0.3, 0, g + G - 0.9, -0.5, 0, BASE_C, GRANITE);
      if (k < (int)bays) {
        for (double f : {1.0 / 3, 2.0 / 3}) slab(out, e, k * bw + bw * f - 0.05, k * bw + bw * f + 0.05, 0, g + G - 0.9, -0.45, -0.4, FRAME_C, FIXED_T);
        slab(out, e, k * bw, (k + 1) * bw, g + 3.3, g + 3.42, -0.45, -0.4, FRAME_C, FIXED_T);
      }
    }
    slab(out, e, 0, e.L, 0, g + 0.5, -0.45, -0.3, BASE_C, GRANITE);
    slab(out, e, 0.6, e.L - 0.6, g + 4.0, g + 4.12, 0, 1.4, FRAME_C, PANEL);
    slab(out, e, 0, e.L, g + G - 0.9, g + G - 0.5, 0, 0.35, CREAM, PANEL);
  }

  punched(out, ninth, 0.8, ninth.L, jsMax(3, jsRound(ninth.L / 4.4)), 1.7, 1.85, 0, 0);
  punched(out, front, 0.6, c1, 3, 1.7, 1.85, 0, 40);

  const int nb = 3;
  const double sw = (c2 - c1) / nb;
  for (int f = 0; f < FLOORS; f++) {
    const double y = G + f * FH + 0.65;
    const double shift = (f % 2 == 0 ? -0.12 : 0.12) * sw;
    for (int k = 0; k < nb; k++) {
      const double u = c1 + sw * (k + 0.5) + shift;
      const double bw = jsMin(2.9, sw * 0.72);
      slab(out, front, u - bw / 2, u + bw / 2, y - 0.25, y + 2.3, 0, 0.3, CREAM, PANEL, 0.2);
      const double c = jsCos(0.2), s0 = jsSin(0.2);
      const double tx = front.tx * c + front.nx * s0, tz = front.tz * c + front.nz * s0;
      const double nx = front.nx * c - front.tx * s0, nz = front.nz * c - front.tz * s0;
      const P2 mid = at(front, u, 0.15);
      EdgeAt turnE = front;
      turnE.heading = front.heading + 0.2; turnE.tx = tx; turnE.tz = tz; turnE.nx = nx; turnE.nz = nz; turnE.a = {mid.x + nx * 0.15, mid.z + nz * 0.15};
      for (double s : {-1.0, 1.0}) {
        slab(out, turnE, s * 0.66 - 0.62, s * 0.66 + 0.62, y - 0.06, y + 1.96, 0, 0.04, FRAME_C, FIXED_T);
        pane(out, turnE, s * 0.66, y, 1.16, 1.9, 0.05, 60 + k * 2 + (s + 1) / 2, f);
      }
      slab(out, front, u + bw / 2 + 0.3, u + bw / 2 + 0.7, y + 1.7, y + 2.0, 0, 0.05, LOUVRE, FIXED_T);
    }
  }

  slab(out, front, c2, L, G - 0.9 + g, H + 0.4, -0.05, 0.3, SILVER, PANEL);
  punched(out, front, c2, L, 2, 1.45, 1.75, 0.3, 80);
  slab(out, front, c2 - 0.12, c2, G - 0.9 + g, H + 0.4, 0, 0.4, FRAME_C, FIXED_T);

  for (const EdgeAt& e : edges) slab(out, e, 0, e.L, H, H + 0.12, -0.35, 0.02, FRAME_C, FIXED_T);
  const P2 mid = at(front, L * 0.5, -edges[(fi + 1) % n].L * 0.45);
  boxAlong(out, mid.x, H + 1.7, mid.z, 4, 1.7, 3, front.heading, SILVER, PANEL);

  const double su = 1.6, sy0 = g + G + 1.0, sy1 = g + G + 1.0 + 17.5, sOut = 2.4;
  const P2 sc = at(front, su, 0.3 + sOut / 2);
  const double sh = jsAtan2(front.tx, front.tz);
  boxAlong(out, sc.x, (sy0 + sy1) / 2, sc.z, sOut / 2, (sy1 - sy0) / 2, 0.2, sh, SIGN_RED, PANEL);
  for (double s : {-1.0, 1.0}) {
    const double fx = sc.x + front.tx * s * 0.21, fz = sc.z + front.tz * s * 0.21;
    boxAlong(out, fx, (sy0 + sy1) / 2, fz, sOut / 2 - 0.16, (sy1 - sy0) / 2 - 0.16, 0.02, sh, SIGN_BLUE, FIXED_T);
    const double lx = sc.x + front.tx * s * 0.24, lz = sc.z + front.tz * s * 0.24;  // margot.ts:222
    SignTextOpts o; o.vertical = true; o.heading = s > 0 ? sh : sh + M_PI; o.lit = true;
    signText(out, "THE MARGOT", lx, (sy0 + sy1) / 2, lz, 1.45, SIGN_WHITE, o);
  }
  for (double y : {sy0 + 0.6, sy1 - 0.6}) slab(out, front, su - 0.08, su + 0.08, y - 0.08, y + 0.08, 0, 0.35, FRAME_C, FIXED_T);
  (void)SIGN_WHITE;
}

// ---- metreon.ts
namespace mt {
const Rgb PALE{0.85, 0.85, 0.84}, PALE_HI{0.90, 0.90, 0.89}, DARKGLASS{0.13, 0.16, 0.19}, GARDEN_GLASS{0.46, 0.58, 0.62}, MULLION{0.30, 0.31, 0.33}, DECK{0.36, 0.35, 0.34};
const Rgb ROOF{0.32, 0.31, 0.31}, PANEL_MID{0.55, 0.55, 0.55};

// metreon.ts:49
inline void rect(MeshBuilder& out, const EdgeAt& e, double u0, double u1, double y0, double y1, const Rgb& colour, double tag, double off = 0) {
  auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * off, y, e.a.z + e.tz * u + e.nz * off}; };
  out.quad({{P(u0, y0), P(u1, y0), P(u1, y1), P(u0, y1)}}, {e.nx, 0, e.nz}, UVQ, colour, tag);
}
inline double hash01(double i, double j) {  // metreon.ts:54
  const double s = jsSin(i * 12.9898 + j * 78.233) * 43758.5453;
  return s - std::floor(s);
}
// metreon.ts:59
inline void mosaic(MeshBuilder& out, const EdgeAt& e, double u0, double u1, double y0, double y1, int cols, int rows, const std::vector<Rgb>& palette, double tag, double off, double gap = 0.28) {
  const double cw = (u1 - u0) / cols;
  const double ch = (y1 - y0) / rows;
  for (int r = 0; r < rows; r++) {
    for (int c = 0; c < cols; c++) {
      const Rgb& colour = palette[((size_t)std::floor(hash01(c, r) * palette.size())) % palette.size()];
      const double u = u0 + c * cw;
      const double y = y0 + r * ch;
      rect(out, e, u + cw * gap * 0.5, u + cw * (1 - gap * 0.5), y + ch * gap * 0.5, y + ch * (1 - gap * 0.5), colour, tag, off);
    }
  }
}
}  // namespace mt

// metreon.ts:72
inline void metreon_135_fourth(MeshBuilder& out, const Fit& fit) {
  using namespace mt;
  const double T_METAL = surfaceTag("metal"), T_GLASS = surfaceTag("glass"), T_CONC = surfaceTag("concrete");
  const Ring ring = towerRing(fit);
  const int n = (int)ring.size();
  const double H = fit.height;
  const int gardenEdge = longestEdge(ring);
  const double canopyY = H * 0.10;
  const double deckY = H * 0.17;
  const double roofMain = H * 0.80;
  const double roofTop = H;
  const double insetD = fit.hx * 0.05 + fit.hz * 0.05;
  const Ring ring2 = insetRing(ring, jsMax(1.5, insetD));
  std::vector<int> streetEdges;
  for (int i = 0; i < n; i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (e.L < 0.5) continue;
    if (i == gardenEdge) {
      if (blank_wall::more()) { const blank_wall::At w = blank_wall::facing(e.a, e.b, e.nx, e.nz); blank_wall::wall(out, w(0, 0), w(w.L, 0), w.nx, w.nz, 0, deckY, {.46, .455, .44}, blank_wall::PRECAST, true); }   // (port) 82 m along 4th Street
      else rect(out, e, 0, e.L, 0, deckY, DECK, T_CONC);
      rect(out, e, 0, e.L, deckY, roofMain, GARDEN_GLASS, T_GLASS);
      const double bays = jsMax(4, jsRound(e.L / 4));
      for (int k = 1; k < (int)bays; k++) {
        const double u = (e.L * k) / bays;
        rect(out, e, u - 0.12, u + 0.12, deckY, roofMain, MULLION, T_METAL, 0.02);
      }
      rect(out, e, 0, e.L, deckY - 0.4, deckY + 0.1, MULLION, T_METAL, 0.05);
    } else {
      rect(out, e, 0, e.L, 0, canopyY, DARKGLASS, T_GLASS);
      rect(out, e, 0, e.L, canopyY - 0.3, canopyY, MULLION, T_METAL, 0.05);
      if (blank_wall::more() && e.L > 6) { const blank_wall::At w = blank_wall::facing(e.a, e.b, e.nx, e.nz); blank_wall::wall(out, w(0, 0), w(w.L, 0), w.nx, w.nz, canopyY, roofMain, PALE, blank_wall::PANELS, false, false); }
      else rect(out, e, 0, e.L, canopyY, roofMain, PALE, T_METAL);
      const int slits = e.L > 30 ? 2 : 1;
      for (int k = 0; k < slits; k++) {
        const double u = e.L * (slits == 1 ? 0.5 : 0.28 + 0.44 * k);
        rect(out, e, u - 1.1, u + 1.1, canopyY + H * 0.22, canopyY + H * 0.22 + 2.2, DARKGLASS, T_GLASS, 0.04);
      }
      streetEdges.push_back(i);
    }
  }
  capPolygonWithHoles(out, {ring, ring2}, roofMain, ROOF, T_CONC);
  for (int i = 0; i < n; i++) {
    const EdgeAt e = edgeAt(ring2, i);
    if (e.L < 0.5) continue;
    rect(out, e, 0, e.L, roofMain, roofTop, PALE_HI, T_METAL);
  }
  capPolygon(out, ring2, roofTop, ROOF, T_CONC);

  int mainEdge = streetEdges.empty() ? 0 : streetEdges[0];
  double mainL = -1;
  for (int i : streetEdges) { const double L = edgeAt(ring, i).L; if (L > mainL) { mainL = L; mainEdge = i; } }
  int cornerEdge = -1;
  double cornerL = -1;
  for (int i : streetEdges) {
    if (i == mainEdge) continue;
    const double L = edgeAt(ring, i).L;
    if (L > cornerL) { cornerL = L; cornerEdge = i; }
  }
  if (cornerEdge < 0) cornerEdge = (mainEdge + 1) % n;
  {  // metreon.ts:177
    SignSpec ss; ss.type = "flat"; ss.text = "METREON"; ss.h = jsMax(1.8, H * 0.05); ss.face = "block"; ss.weight = "bold"; ss.colour = Rgb{0.14, 0.14, 0.15}; ss.lit = "front";
    SignPlace w; w.ring = ring; w.edge = mainEdge; w.y = roofMain * 0.88; w.along = 0.5;
    sign(out, ss, w);
  }
  const EdgeAt cE = edgeAt(ring, cornerEdge);
  const double panelY0 = canopyY + 0.5;
  const double panelY1 = roofMain * 0.72;
  const double panelU0 = cE.L * 0.12;
  const double panelU1 = cE.L * 0.88;
  mosaic(out, cE, panelU0, panelU1, panelY0, panelY1, (int)jsMax(6, jsRound((panelU1 - panelU0) / 2)),
         (int)jsMax(4, jsRound((panelY1 - panelY0) / 2)), {PALE, PANEL_MID, {0.68, 0.68, 0.67}}, T_METAL, 0.03);
  {  // metreon.ts:191
    SignSpec ss; ss.type = "flat"; ss.text = "AMC"; ss.h = jsMax(1.4, H * 0.032); ss.face = "block"; ss.weight = "bold"; ss.colour = Rgb{0.80, 0.09, 0.10}; ss.lit = "self";
    SignPlace w; w.ring = ring; w.edge = cornerEdge; w.y = roofMain * 0.60; w.along = 0.5;
    sign(out, ss, w);
  }
  {  // metreon.ts:193
    SignSpec ss; ss.type = "flat"; ss.text = "IMAX"; ss.h = jsMax(1.0, H * 0.022); ss.face = "condensed"; ss.weight = "bold"; ss.colour = Rgb{0.09, 0.27, 0.60}; ss.lit = "self";
    SignPlace w; w.ring = ring; w.edge = cornerEdge; w.y = roofMain * 0.60 - jsMax(1.4, H * 0.032) * 1.4; w.along = 0.5;
    sign(out, ss, w);
  }
  int greenEdge = mainEdge;
  for (int i : streetEdges) if (i != mainEdge && i != cornerEdge) { greenEdge = i; break; }
  const EdgeAt gE = edgeAt(ring, greenEdge);
  const double gU0 = gE.L * 0.2;
  const double gU1 = gE.L * 0.8;
  mosaic(out, gE, gU0, gU1, canopyY + 1, roofMain * 0.7, (int)jsMax(6, jsRound((gU1 - gU0) / 1.6)),
         (int)jsMax(6, jsRound((roofMain * 0.7 - canopyY) / 1.6)),
         {{0.16, 0.42, 0.22}, {0.24, 0.55, 0.28}, {0.30, 0.62, 0.32}, {0.10, 0.30, 0.16}}, T_GLASS, 0.03);
}

}  // namespace sf_lmt17_margot_ts
}  // namespace geo
