// landmarks/paris/palaces/rochechouart.ts — L'Hotel de Rochechouart (Cherpitel, 1776), 110 Rue de Grenelle: the street range
// with its rusticated ground floor, two storeys of tall windows and balconettes, the cornice and mansard, and the carriage gate
// between two fluted Doric columns. Line-by-line; `// rochechouart.ts:N`.
#pragma once
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace rochechouart_ts {

// rochechouart.ts:8-11 the design footprint and eaves (metres)
constexpr double HX = 33.75;
constexpr double HZ = 41.45;
constexpr double EAVES = 16.4;

// rochechouart.ts:14-17 the relation's outer ring
inline Ring OUTER() {
  return palaces::pts({
      -25, -41.1, 22, -41.2, 23.1, -40.2, 33.8, 31.6, 20.8, 33.3, 21.2, 38.1, -26.7, 41.5, -28.9, 16.8, -14.8, 15.6, -16.4, -4.5, -27.3, -3.7, -26, 14.5, -31.6, 15.1, -33.8, -11.2, -23.1, -12.2, -23.7, -18.9, -15, -19.7, -15.3, -24.1,
      -17.1, -23.9, -17.5, -28.8, -24.5, -28.7,
  });
}

// rochechouart.ts:18-21 the two courts
inline std::vector<Ring> COURTS() {
  return {
      palaces::pts({-9.8, -27.6, -9.1, -18.7, 12.5, -20.3, 11.8, -28.7}),
      palaces::pts({-8.9, -5, -7.3, 15, -4.2, 14.8, -3.6, 22.5, 14.2, 21, 13.6, 13.3, 16.2, 13.1, 14.7, -6.8, 10.6, -6.5, 10, -14.2, -5.2, -13, -4.7, -5.4}),
  };
}

inline void street(const palaces::Wall& w, const palaces::Pal& p, const Rgb& iron, double gateAt);
inline void gate(MeshBuilder& out, const palaces::Wall& w, const palaces::Pal& p);

// rochechouart.ts:40-51 draw: the extruded plan, then the two street ranges and the gate
inline void draw(MeshBuilder& out) {
  const palaces::Pal p = palaces::palette("#b8aa8f", "#4c5155");
  std::vector<Ring> rings;
  rings.push_back(OUTER());
  for (const Ring& c : COURTS()) rings.push_back(c);
  palaces::ExtrudeOpts eo;
  eo.eaves = EAVES;
  eo.bay = 3.8;
  eo.win = 1.6;
  eo.rise = 3.4;
  eo.inset = 1.8;
  eo.storeys = {palaces::Storey{0.4, 3.4}, palaces::Storey{6.4, 3}, palaces::Storey{11, 2.8}};
  palaces::extrude(out, rings, p, eo);
  const Rgb iron{0.1, 0.1, 0.1};
  const palaces::Wall g = palaces::wallOn(out, P2{-25, -41.1}, P2{22, -41.2});
  street(g, p, iron, 1);
  const palaces::Wall b = palaces::wallOn(out, P2{23.1, -40.2}, P2{33.8, 31.6});
  street(b, p, iron, -1);
  // the gate, on the Rue de Grenelle
  gate(out, g, p);
}

// rochechouart.ts:53-86 street: one street range along its wall
inline void street(const palaces::Wall& w, const palaces::Pal& p, const Rgb& iron, double gateAt) {
  const double d = 0.35;
  w.slab(0, w.L, 0, EAVES, d, p.stone, 0.1);
  const palaces::Bays bays = palaces::baysOf(w.L, 3.9, 0.7);
  for (double y = 0.62; y < 5.6; y += 0.62) w.rect(0, w.L, y - 0.04, y + 0.04, p.deep, d + 0.03);
  w.slab(-0.05, w.L + 0.05, 5.5, 6, 0.3 + d, p.trim, 0);
  w.slab(-0.05, w.L + 0.05, 10.55, 10.75, 0.14 + d, p.trim, 0);
  for (double m : bays.mids) {
    // leave the gate's three bays clear
    const bool skip = gateAt > 0 && std::fabs(m - w.L / 2) < 5.2;
    if (!skip) {
      w.arch(m, 0.7, 2.2, 4.4, shade(p.stone, 1.06), d + 0.04);
      w.arch(m, 0.8, 1.9, 4.1, p.glass, d + 0.06);
      for (double u : {-0.47, 0.0, 0.47}) w.rect(m + u - 0.03, m + u + 0.03, 0.8, 4.2, iron, d + 0.08);
    }
    // the first floor: tall, with its balconette on consoles, every third pair under a head
    w.rect(m - 1.1, m + 1.1, 6.4, 10.1, p.trim, d + 0.03);
    w.rect(m - 0.86, m + 0.86, 6.5, 9.9, p.glass, d + 0.06);
    w.rect(m - 0.04, m + 0.04, 6.5, 9.9, shade(p.stone, 0.8), d + 0.08);
    w.slab(m - 1.15, m + 1.15, 6.25, 6.42, d + 0.55, p.trim, 0);
    for (double s : {-1.0, 1.0}) w.slab(m + s * 0.9 - 0.12, m + s * 0.9 + 0.12, 5.9, 6.25, d + 0.5, p.trim, 0);
    w.rect(m - 1.1, m + 1.1, 6.42, 7.3, iron, d + 0.53);
    w.slab(m - 1.3, m + 1.3, 10.1, 10.32, d + 0.3, p.trim, 0);
    // the second floor
    w.rect(m - 1.02, m + 1.02, 11, 14, p.trim, d + 0.03);
    w.rect(m - 0.8, m + 0.8, 11.1, 13.9, p.glass, d + 0.06);
    w.rect(m - 0.04, m + 0.04, 11.1, 13.9, shade(p.stone, 0.8), d + 0.08);
    w.slab(m - 1.05, m + 1.05, 10.92, 11.06, d + 0.4, p.trim, 0);
    w.rect(m - 1, m + 1, 11.06, 11.8, iron, d + 0.38);
  }
  // the cornice
  w.slab(-0.2, w.L + 0.2, EAVES - 0.95, EAVES - 0.55, d + 0.34, shade(p.trim, 0.96), 0);
  w.slab(-0.3, w.L + 0.3, EAVES - 0.55, EAVES, d + 0.72, p.trim, 0);
}

// rochechouart.ts:88-118 gate: the carriage opening between two fluted columns, the entablature and the banners
inline void gate(MeshBuilder& out, const palaces::Wall& w, const palaces::Pal& p) {
  const double c = w.L / 2;
  const double d = 0.35;
  const double hw = 2.7;
  // the frontispiece it stands in
  w.slab(c - 5.6, c + 5.6, 0, 6, d + 0.28, shade(p.stone, 0.95), 0);
  for (double y = 0.62; y < 5.6; y += 0.62) w.rect(c - 5.6, c + 5.6, y - 0.04, y + 0.04, p.deep, d + 0.31);
  // the opening, and through it the court in daylight, its far wall pale
  w.rect(c - hw, c + hw, 0, 7.1, shade(p.stone, 0.5), d + 0.32);
  w.rect(c - hw + 0.8, c + hw - 0.8, 0.5, 5.1, hex("#d6d0c0"), d + 0.34);
  w.rect(c - hw + 0.8, c + hw - 0.8, 0, 0.5, shade(p.stone, 0.8), d + 0.34);
  for (double u : {-1.0, 0.0, 1.0}) w.rect(c + u * 1.15 - 0.34, c + u * 1.15 + 0.34, 1.3, 3.8, shade(p.glass, 1.5), d + 0.36);
  // one leaf of the green door folded back on its right
  w.rect(c + hw - 0.7, c + hw, 0, 6.4, hex("#2f4a45"), d + 0.36);
  w.rect(c - hw, c - hw + 0.7, 0, 6.4, hex("#2f4a45"), d + 0.36);
  // the two fluted columns on their plinths
  for (double s : {-1.0, 1.0}) {
    const P2 m = w.at(c + s * (hw + 0.95), d + 0.28 + 0.66);
    const P2 b = w.at(c + s * (hw + 0.95), d + 1.1);
    block(out, b.x - 0.95, b.x + 0.95, b.z - 0.95, b.z + 0.95, 0, 1.15, shade(p.stone, 0.88));
    ColumnOpts co;
    co.order = ColumnOrder::doric;
    co.tier = ColumnTier::near;
    co.flutes = true;
    co.trim = shade(p.stone, 0.95);
    co.heading = M_PI;
    classicalColumn(out, m.x, m.z, 1.15, 7.3, 0.6, shade(p.stone, 0.88), co);
  }
  // the entablature, the name on it
  w.slab(c - 5, c + 5, 7.3, 8.5, d + 1.5, shade(p.stone, 0.92), 0);
  w.slab(c - 5.2, c + 5.2, 8.5, 8.85, d + 1.75, p.trim, 0);
  w.rect(c - 4.2, c + 4.2, 7.55, 8.3, shade(p.stone, 0.76), d + 1.52);
  for (double u = -3.9; u < 3.9; u += 0.3) w.rect(c + u, c + u + 0.18, 7.82, 8.04, shade(p.stone, 0.42), d + 1.54);
  // the flag and the tall banners over it
  w.slab(c - 0.45, c + 0.45, 8.85, 15.2, d + 0.25, hex("#3a5a86"), 0);
  for (double s : {-1.0, 1.0}) w.slab(c + s * 1.3 - 0.4, c + s * 1.3 + 0.4, 8.85, 14.8, d + 0.25, hex("#4f6f98"), 0);
}

}  // namespace rochechouart_ts

// rochechouart.ts:36 the public builder, fitted to the footprint the loader gave
inline void rochechouart(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, rochechouart_ts::HX, rochechouart_ts::HZ, [](MeshBuilder& q) { rochechouart_ts::draw(q); });
}

}  // namespace geo
