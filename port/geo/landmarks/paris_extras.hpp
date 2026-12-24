// landmarks/paris/extras.ts — barriereEnfer, railPortal, roadPortal, fontaineGambetta, ecoleDeDroit (bnfEsplanade is not placed: not ported).
// Line-by-line; `// extras.ts:N`. File-local names in geo::extras_ts, which also holds the part of museums/civic.ts (edges, bands, rustic) and
// museums/mairie-5e.ts (mairie5e) that ecoleDeDroit needs, tagged `// civic.ts:N` and `// mairie-5e.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace extras_ts {
using namespace geo::palaces;
using bowl_ts::quadN;
// extras.ts:21
inline constexpr double FIXED_ = 0;
inline const Rgb DARK = {0.09, 0.09, 0.1};
inline constexpr double SUNK = 4.5;
inline constexpr double PARAPET = 1.1;
inline constexpr double BANK_SLOPE = 1.6;
inline const Rgb BANK = {0.09, 0.17, 0.05};
inline constexpr double METRO_ROOM = 5.2, METRO_TAIL = 1.9;   // (port) a metro mouth in a street (height under 6 in portals.json): its height, and its tail's length for each metre of it
inline constexpr double ROAD_PORTAL_SUNK = 3.5;  // extras.ts:68

// civic.ts:14 — area of an outline (twice, signed)
inline double areaOf(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()]; a = a + (p.x * q.z - q.x * p.z); }
  return a;
}
// civic.ts:17 — the edges of an outline, wound so each faces out, longer than `min`
inline std::vector<EdgeAt> edges(const Ring& ring, double min) {
  Ring r = ring;
  if (!(areaOf(ring) > 0)) std::reverse(r.begin(), r.end());
  std::vector<EdgeAt> out;
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    if (e.L >= min) out.push_back(e);
  }
  return out;
}
// civic.ts:29 — bands round an outline
inline void bands(MeshBuilder& out, const Ring& ring, const std::vector<double>& ys, double h, double d, const Rgb& c, double min = 1.5) {
  for (const EdgeAt& e : edges(ring, min)) {
    auto P = [&](double u, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
    for (double y : ys) {
      out.quad({{P(0, y), P(e.L, y), P(e.L, y + h), P(0, y + h)}}, V3{e.nx, 0, e.nz}, UVQ, c, FIXED_);
      out.quad({{P(0, y + h), P(e.L, y + h), V3{e.b.x, y + h, e.b.z}, V3{e.a.x, y + h, e.a.z}}}, V3{0, 1, 0}, UVQ, c, FIXED_);
    }
  }
}
// civic.ts:41 — rustication's joints
inline void rustic(MeshBuilder& out, const Ring& ring, double y0, double y1, double step, const Rgb& c, double min = 1.5) {
  std::vector<double> ys;
  for (double y = y0 + step; y < y1 - 0.1; y += step) ys.push_back(y);
  bands(out, ring, ys, 0.09, 0.04, c, min);
}

// mairie-5e.ts:8
inline constexpr double HX = 40.7;
inline constexpr double HZ = 26.9;
inline const Ring& OUTER() { static const Ring r = pts({-24.8, 26.9, -40.7, -24.7, -39.0, -26.9, 10.3, -24.3, 10.0, -18.6, 40.6, 9.5, 40.2, 22.5, 27.7, 22.2, 15.3, 26.9, 10.9, 15.4}); return r; }
inline const Ring& COURT() { static const Ring r = pts({-11.6, 13.2, 4.5, 6.2, 5.0, -7.6, -19.4, -8.8, -19.4, -4.4, -14.4, 11.7}); return r; }

// mairie-5e.ts:31
inline void mairie5e_draw(MeshBuilder& out) {
  const Pal p = palette("#d8ccb2", "#4d5459");
  const double E = 17;
  ExtrudeOpts eo;
  eo.eaves = E; eo.bay = 4; eo.win = 1.6; eo.rise = 3.2; eo.inset = 1.5; eo.dormers = true;
  eo.storeys = {Storey{0, 3, false, 1.0}, Storey{6.2, 3.8, false, 0.8}, Storey{11.8, 2.4, false, 0.6}};
  extrude(out, {OUTER(), COURT()}, p, eo);
  rustic(out, OUTER(), 0.2, 6, 0.65, p.deep, 5);

  // mairie-5e.ts:40 — the frontispiece, on the middle of the diagonal
  MeshBuilder q;
  const double hw = 9.4;
  block(q, -hw, hw, -1.6, 1, 0, E + 1.6, p.stone);
  for (double y = 0.8; y < 7; y += 0.65) rectOn(q, F::mz, -1.6, -hw, hw, y - 0.04, y + 0.04, p.deep, 0.03);
  for (int i = 0; i < 4; i++) block(q, -8.5 + i * 0.3, 8.5 - i * 0.3, -3.8 + i * 0.5, -1.6, 0, 0.26 * (i + 1), shade(p.stone, 0.88 + (i % 2) * 0.05));
  for (double x : {-5.2, 0.0, 5.2}) archOn(q, F::mz, -1.6, x, 0.9, 3, 5.4, x == 0 ? p.dark : p.glass, 0.06);
  slabOn(q, F::mz, -1.6, -hw - 0.1, hw + 0.1, 7, 7.5, 0.3, p.trim);
  rectOn(q, F::mz, -1.6, -7, 7, 7.5, E - 1.5, shade(p.stone, 0.76), 0.02);
  for (double x : {-5.2, 0.0, 5.2}) {
    rectOn(q, F::mz, -1.6, x - 1.2, x + 1.2, 8.9, 13.4, p.trim, 0.04);
    archOn(q, F::mz, -1.6, x, 9.1, 1.9, 4.2, p.glass, 0.07);
  }
  for (double x : {-7.8, -2.6, 2.6, 7.8}) {
    ColumnOpts co;
    co.order = ColumnOrder::ionic; co.tier = ColumnTier::near; co.tag = FIXED_; co.trim = p.trim;
    classicalColumn(q, x, -3.1, 7.5, E - 1.7, 0.56, p.stone, co);
  }
  block(q, -hw, hw, -3.9, -1.6, 7.4, 7.5, p.trim);
  block(q, -hw, hw, -3.9, -1.6, E - 1.7, E - 0.2, p.trim);
  block(q, -hw - 0.3, hw + 0.3, -4.2, -1.6, E - 0.2, E + 0.2, shade(p.trim, 1.03));
  pedimentOn(q, F::mz, -4.2, -hw - 0.4, hw + 0.4, E + 0.2, 3, 3, p.stone);
  block(q, -1, 1, -3.9, -3.7, E + 0.5, E + 1.8, shade(p.trim, 0.8));
  placed(out, q, -0.742, 25.3, -4.55);
}
// mairie-5e.ts:26
inline void mairie5e(MeshBuilder& out, const Fit& fit) { fitted(out, fit, HX, HZ, [](MeshBuilder& q) { mairie5e_draw(q); }); }

// extras.ts:68 — the portal's mouth: rail (road false) or road
inline void portal(MeshBuilder& out, const Fit& fit, const Rgb& stone, bool road) {
  const double ash = surfaceTag("ashlar");
  double hx = fit.hx; const double hz = fit.hz;
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0; };
  double track = g(hx * -0.8, hz + 2);
  for (double f : {-0.4, 0.0, 0.4, 0.8}) track = jsMin(track, g(hx * f, hz + 2));
  const double street = jsMax(jsMax(g(0, -hz - 5), g(-hx * 0.6, -hz - 5)), g(hx * 0.6, -hz - 5)) - track;
  if (road && street < ROAD_PORTAL_SUNK) return;
  const bool metro = !road && fit.height < 6 && street < SUNK;
  const double span = road ? jsMax(4.5, hx - 3) : jsMax(jsMin(4.5, hx - 0.8), hx - 3);
  if (metro) hx = jsMin(hx, span + 0.7);
  const double room = metro ? jsMax(METRO_ROOM, street + 1) : street > 7 ? street - 0.4 : street > SUNK ? street + PARAPET : jsMax(7, fit.height);
  const double rise = road ? 0.5 : jsMax(1.2, jsMin(jsMin(span * 0.75, 5.5), room - 5));
  const double springing = road ? jsMin(5, room - rise - 0.5) : jsMin(4, room - rise - 0.5);
  const double top = track + jsMax(room, springing + rise + 0.5);
  const double foot = track - 2;
  const double mid = (top + foot) / 2, half = (top - foot) / 2;
  // extras.ts:92 — the wall
  const double face = hz - 0.3;
  box(out, -(span + hx) / 2, mid, face, (hx - span) / 2, half, 0.3, stone, ash);
  box(out, (span + hx) / 2, mid, face, (hx - span) / 2, half, 0.3, stone, ash);
  const int seg = road ? 4 : 28;
  for (int k = 0; k < seg; k++) {
    const double x0 = -span + (2 * span * k) / seg, x1 = -span + (2 * span * (k + 1)) / seg;
    auto y = [&](double x) -> double { return track + springing + rise * std::sqrt(jsMax(0, 1 - std::pow(x / span, 2))); };
    const double low = jsMin(y(x0), y(x1));
    box(out, (x0 + x1) / 2, (low + top) / 2, face, (x1 - x0) / 2, (top - low) / 2, 0.3, stone, ash);
  }
  box(out, 0, top + 0.1, face + 0.05, hx + 0.3, 0.15, 0.45, shade(stone, 1.2), ash);
  // extras.ts:103 — the dark inside
  box(out, 0, mid, -hz + 0.2, span, half, 0.2, DARK, FIXED_);
  box(out, 0, mid, -hz, span + 0.4, half + 0.2, 0.02, stone, ash);
  for (double s : {-1.0, 1.0}) {
    box(out, s * span, mid, 0, 0.1, half, hz - 0.5, DARK, FIXED_);
    box(out, s * (span + 0.25), mid, 0, 0.12, half + 0.2, hz - 0.5, stone, ash);
  }
  box(out, 0, top - 0.1, 0, span, 0.1, hz - 0.5, DARK, FIXED_);
  box(out, 0, top + 0.05, 0, span + 0.35, 0.05, hz - 0.5, stone, ash);
  // extras.ts:120 — from BEHIND, a bank of earth over it
  const double behind = jsMax(jsMax(g(-hx * 0.6, -hz - 2), g(hx * 0.6, -hz - 2)), g(0, -hz - 2));
  if (metro && top - behind > 0.5) {   // the roof goes down into the street between two walls, a pale coping on each
    const double W = span + 0.37, z0 = -hz - 0.02, z1 = z0 - (top - behind) * METRO_TAIL, lo = behind - 0.3, up = top + 0.1;
    quadN(out, {{V3{-W, up, z0}, V3{W, up, z0}, V3{W, lo, z1}, V3{-W, lo, z1}}}, V3{0, 1, -0.5}, shade(stone, 0.8), ash);
    for (double sg : {-1.0, 1.0}) {
      quadN(out, {{V3{sg * W, up, z0}, V3{sg * W, lo, z1}, V3{sg * W, lo, z0}, V3{sg * W, (up + lo) / 2, z0}}}, V3{sg, 0, 0}, stone, ash);
      strut(out, V3{sg * W, up + 0.05, z0}, V3{sg * W, lo + 0.05, z1}, 0.45, 0.35, shade(stone, 1.2), ash);
    }
  }
  if (!road && !metro && top - behind > 1.5) {
    const double W = hx + 0.3, L = (top - behind) * BANK_SLOPE, z0 = -hz - 0.02, z1 = z0 - L, lo = behind - 0.3;
    quadN(out, {{V3{-W, top + 0.25, z0}, V3{W, top + 0.25, z0}, V3{W + L * 0.5, lo, z1}, V3{-W - L * 0.5, lo, z1}}}, V3{0, 1, -0.5}, BANK, FIXED_);
    for (double sg : {-1.0, 1.0}) {
      quadN(out, {{V3{sg * W, top + 0.25, z0}, V3{sg * (W + L * 0.5), lo, z1}, V3{sg * (W + L * 0.5), lo, z0}, V3{sg * (W + L * 0.25), lo, z0}}}, V3{sg, 1, 0}, BANK, FIXED_);
    }
  }
  // extras.ts:128 — and the voussoirs round the arch, a paler ring
  if (!road) for (int k = 0; k < seg; k++) {
    const double a = ((k + 0.5) / seg) * M_PI;
    box(out, jsCos(a) * (span + 0.25), track + springing + jsSin(a) * (rise + 0.25), face + 0.32, 0.3, 0.3, 0.05, shade(stone, 1.25), ash);
  }
}
}  // namespace extras_ts

// extras.ts:31 — Ledoux's barriere d'Enfer
inline void barriereEnfer(MeshBuilder& out, const Fit& fit) {
  using namespace extras_ts;
  using namespace geo::palaces;
  const double H = 12;
  fitted(out, fit, H, H, [&](MeshBuilder& q) {
    const Pal p = palette("#d6cdb8", "#5f6468");
    const Rgb stone = p.stone;
    const Rgb pale = shade(stone, 1.07);
    block(q, -H, H, -H, H, 0, 9.4, stone);
    // extras.ts:38 — the plinth, the frieze of reliefs and the cornice
    block(q, -H - 0.3, H + 0.3, -H - 0.3, H + 0.3, 0, 1, shade(stone, 0.9));
    block(q, -H - 0.12, H + 0.12, -H - 0.12, H + 0.12, 6.9, 8.4, pale);
    block(q, -H - 0.55, H + 0.55, -H - 0.55, H + 0.55, 9.4, 10, pale);
    const std::array<std::pair<F, double>, 4> sides = {{{F::pz, H}, {F::mz, -H}, {F::px, H}, {F::mx, -H}}};
    for (const auto& fp : sides) {
      const F f = fp.first;
      const double plane = fp.second;
      const double out0 = 0.14;
      for (double y = 1.4; y < 6.8; y += 0.9) rectOn(q, f, plane, -H, H, y, y + 0.07, shade(stone, 0.78), 0.03);
      for (double c : {-7.0, 0.0, 7.0}) {
        archOn(q, f, plane, c, 1, 4, 5.3, DARK, out0);
        rectOn(q, f, plane, c - 2.35, c + 2.35, 6.65, 6.85, pale, 0.2);
      }
      for (double c = -H + 1; c < H; c += 1.7) rectOn(q, f, plane, c - 0.35, c + 0.35, 7.1, 8.15, shade(pale, 0.82), 0.2);
    }
    // extras.ts:56 — the attic and its low lead roof
    block(q, -H + 2.5, H - 2.5, -H + 2.5, H - 2.5, 10, 12.2, shade(stone, 0.96));
    block(q, -H + 3, H - 3, -H + 3, H - 3, 12.2, 12.9, p.slate);
  });
}

// extras.ts:62
inline void railPortal(MeshBuilder& out, const Fit& fit) { extras_ts::portal(out, fit, Rgb{0.5, 0.48, 0.44}, false); }
// extras.ts:70
inline void roadPortal(MeshBuilder& out, const Fit& fit) { extras_ts::portal(out, fit, Rgb{0.62, 0.61, 0.58}, true); }

// extras.ts:142 — the fountain on the Place Gambetta
inline void fontaineGambetta(MeshBuilder& out, const Fit& fit) {
  using namespace extras_ts;
  const double R = jsMin(fit.hx, fit.hz);
  const Rgb stone = {0.72, 0.6, 0.5};
  const Rgb glass = {0.74, 0.88, 0.8};
  const Rgb rib = {0.1, 0.17, 0.13};
  const Rgb water = {0.2, 0.3, 0.27};
  const double metal = surfaceTag("metal");
  // extras.ts:150 — the two low steps and the basin's wide stone rim, the water in it
  prism(out, 0, 0, 0, 0.25, R, 40, shade(stone, 0.85), FIXED_);
  prism(out, 0, 0, 0.25, 0.8, R * 0.9, 40, stone, surfaceTag("ashlar"), R * 0.88);
  prism(out, 0, 0, 0.8, 0.84, R * 0.82, 40, water, FIXED_);
  auto blade = [&](double x, double z, double turn, double w, double h, double lean) {
    const double c = jsCos(turn), s = jsSin(turn);
    auto at = [&](double u, double v, double d) -> V3 { return {x + c * u + s * d, 0.84 + v, z - s * u + c * d}; };
    const double nx = s, nz = c;
    const V3 foot = at(0, 0, 0), l = at(-w / 2, h * 0.62, lean * 0.62), r = at(w / 2, h * 0.5, lean * 0.5), tip = at(w * 0.08, h, lean);
    for (double sg : {1.0, -1.0}) {
      const std::array<V3, 4> q = sg > 0 ? std::array<V3, 4>{{foot, r, tip, l}} : std::array<V3, 4>{{foot, l, tip, r}};
      quadN(out, q, V3{nx * sg, 0.15, nz * sg}, glass, FIXED_);
    }
    strut(out, at(0, -0.1, 0), at(w * 0.05, h * 0.72, lean * 0.72), 0.14, 0.2, rib, metal, false);
  };
  const double small = R * 0.42;
  const int n = 16;
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2 + 0.2;
    const double k = 0.45 + 0.3 * std::fabs(jsSin(i * 1.7));
    const double d = R * (0.28 + 0.36 * k);
    blade(jsSin(a) * d, jsCos(a) * d, a + (i % 2 ? 0.5 : -0.5), small * (0.8 + 0.4 * k), R * (0.3 + 0.28 * std::fabs(jsCos(i * 2.3))), R * 0.16);
  }
  // extras.ts:176 — the two great fans
  for (double s : {-1.0, 1.0}) {
    for (int i = 0; i < 4; i++) blade(s * R * (0.08 + i * 0.05), (i - 1.5) * R * 0.09, s * (M_PI / 2 - 0.45 + i * 0.3), R * 0.5, R * (0.74 + (i % 2 ? 0.14 : 0)), R * 0.26);
  }
  // extras.ts:180 — the jets
  const Rgb white = {0.93, 0.95, 0.96};
  for (double s : {-1.0, 1.0}) prism(out, s * R * 0.09, 0, 0.84, R * 1.55, R * 0.1, 8, white, FIXED_, R * 0.02);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2;
    V3 prev = {jsSin(a) * R * 0.78, 0.9, jsCos(a) * R * 0.78};
    for (int k = 1; k <= 5; k++) {
      const double t = (double)k / 5, d = R * (0.78 - 0.22 * t);
      const V3 p = {jsSin(a) * d, 0.9 + 4 * R * 0.1 * t * (1 - t), jsCos(a) * d};
      strut(out, prev, p, 0.05, 0.05, white, FIXED_, false);
      prev = p;
    }
  }
}

// extras.ts:236 — the Ecole de Droit, the Mairie du 5e's twin: its model, mirrored
inline void ecoleDeDroit(MeshBuilder& out, const Fit& fit) {
  MeshBuilder q;
  extras_ts::mairie5e(q, fit);
  const size_t base = out.positions.size() / 3;
  for (size_t i = 0; i < q.positions.size(); i += 3) { out.positions.push_back(-q.positions[i]); out.positions.push_back(q.positions[i + 1]); out.positions.push_back(q.positions[i + 2]); }
  for (size_t i = 0; i < q.normals.size(); i += 3) { out.normals.push_back(-q.normals[i]); out.normals.push_back(q.normals[i + 1]); out.normals.push_back(q.normals[i + 2]); }
  for (double u : q.uvs) out.uvs.push_back(u);
  for (double c : q.colors) out.colors.push_back(c);
  for (size_t i = 0; i < q.indices.size(); i += 3) { out.indices.push_back((uint32_t)base + q.indices[i]); out.indices.push_back((uint32_t)base + q.indices[i + 2]); out.indices.push_back((uint32_t)base + q.indices[i + 1]); }
}

}  // namespace geo
