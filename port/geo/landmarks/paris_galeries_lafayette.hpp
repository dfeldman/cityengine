// landmarks/paris/batch3/grands.ts — LES GALERIES LAFAYETTE only, with the helpers it needs (vitrine, storeWall, storeBody, cupola,
// area/ccw, the constants). `// grands.ts:N` tags. File-local TS names live in geo::grands_ts. The TS `sign()` calls (the gilt name over the
// doors and the extruded blue capitals) are real (signage.hpp).
#pragma once
#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "models.hpp"
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "signage.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "paris_palaces_wall.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace grands_ts {

// grands.ts:19
inline const std::array<V2, 4> UV{{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}};
// grands.ts:20 — shoelace signed area of a ring
inline double area(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) a += r[i].x * r[(i + 1) % r.size()].z - r[(i + 1) % r.size()].x * r[i].z;
  return a;
}
// grands.ts:21 — the ring counter-clockwise (reversed if its area is not positive)
inline Ring ccw(const Ring& r) {
  if (area(r) > 0) return r;
  return Ring(r.rbegin(), r.rend());
}
// grands.ts:22-23
inline const std::string STONE = "#a99f88";
inline const Rgb IRON = hex("#20282b"), GILT{0.72, 0.55, 0.2}, GLASS = hex("#3d4c54"), LIT = hex("#7d6b4e");

// grands.ts:30-37 — the vitrine's constants
inline const Rgb VT_FRAME = hex("#262b2a");
inline const Rgb VT_LIT = hex("#bfa078");
inline const Rgb VT_DEEP = hex("#5e5044");
constexpr double VT_DEEP_FROM = 0.5;
inline const Rgb VT_FLOOR = hex("#9c8466");
constexpr double VT_RISER = 0.55;
constexpr double VT_FRAME_W = 0.24;
inline const std::array<Rgb, 7> VT_GOODS{{hex("#a8343a"), hex("#2f4f6e"), hex("#d8d2c4"), hex("#1f1f22"), hex("#b8893a"), hex("#5b7a4a"), hex("#c46e8a")}};

// grands.ts:38 — a lit display window in a dark bronze frame on a low riser
inline void vitrine(const palaces::Wall& w, double m, double hw, double top, int i) {
  const double y0 = 0.25, g0 = y0 + VT_RISER, g1 = top - VT_FRAME_W;
  w.rect(m - hw, m + hw, y0, top, VT_FRAME, 0.12);
  w.rect(m - hw + VT_FRAME_W, m + hw - VT_FRAME_W, g0, g1, VT_LIT, 0.16);
  w.rect(m - hw + VT_FRAME_W, m + hw - VT_FRAME_W, g0 + (g1 - g0) * VT_DEEP_FROM, g1, VT_DEEP, 0.2);
  w.rect(m - hw + VT_FRAME_W, m + hw - VT_FRAME_W, g0, g0 + 0.35, VT_FLOOR, 0.24);
  // grands.ts:48 — the goods: three to five pieces, a mannequin's height or a stack's, each its own colour
  const int n = 3 + (i % 3);
  const double span = (hw - VT_FRAME_W) * 2;
  for (int k = 0; k < n; k++) {
    const double u = m - hw + VT_FRAME_W + span * ((k + 0.5) / n), gw = span / n * 0.32, gh = 0.6 + ((i * 7 + k * 3) % 5) * 0.3;
    w.rect(u - gw, u + gw, g0 + 0.2, jsMin(g0 + 0.2 + gh, g1 - 0.3), VT_GOODS[(i * 3 + k * 5) % VT_GOODS.size()], 0.28);
  }
  // grands.ts:52
  for (double t : {-1.0 / 3, 1.0 / 3}) w.rect(m + t * hw * 2 - VT_FRAME_W / 2, m + t * hw * 2 + VT_FRAME_W / 2, g0, g1, VT_FRAME, 0.32);
}

struct StoreWallOpts {
  double eaves = 0;
  double bay = 0;
  bool arched = true;                 // grands.ts:56 `arched !== false`: undefined counts as true
  std::optional<Rgb> marquise;
  std::optional<double> shop;
};

// grands.ts:56 — the department store's front on a street wall: shop glass, arched windows, pilasters, cornice
inline void storeWall(const palaces::Wall& w, const palaces::Pal& p, const StoreWallOpts& o) {
  const palaces::Bays bays = palaces::baysOf(w.L, o.bay, 0.3);
  const double shop = o.shop.value_or(5.4), spring = o.eaves - 6.2;
  for (size_t i = 0; i < bays.mids.size(); i++) {
    const double m = bays.mids[i], step = bays.step;
    const double hw = step * 0.38;
    vitrine(w, m, hw, shop - 0.7, (int)i);
    w.rect(m - step * 0.46, m + step * 0.46, shop - 0.7, shop, shade(p.stone, 0.92), 0.14);
    if (o.arched) {
      w.arch(m, shop + 0.35, hw * 2 + 0.5, spring - shop, p.trim, 0.1);
      w.arch(m, shop + 0.55, hw * 2, spring - shop - 0.4, GLASS, 0.14);
    } else {
      w.rect(m - hw - 0.2, m + hw + 0.2, shop + 0.35, spring + 0.2, p.trim, 0.1);
      w.rect(m - hw, m + hw, shop + 0.55, spring, GLASS, 0.14);
    }
    // grands.ts:73 — the iron of the great window
    for (double t : {-0.34, 0.0, 0.34}) w.rect(m + t * hw * 2 - 0.05, m + t * hw * 2 + 0.05, shop + 0.55, spring - (o.arched ? hw * 0.55 : 0), IRON, 0.17);
    for (double y = shop + 3.6; y < spring - 1; y += 3.6) w.rect(m - hw, m + hw, y - 0.17, y + 0.17, IRON, 0.17);
    // grands.ts:76 — the pier's pilaster, its capital
    const double u = m - step / 2;
    if (i > 0) {
      w.slab(u - 0.5, u + 0.5, shop, spring + 1.2, 0.34, p.trim, 0);
      w.slab(u - 0.72, u + 0.72, spring + 1.2, spring + 1.85, 0.5, shade(p.trim, 1.03), 0);
    }
    // grands.ts:83 — the attic's windows
    w.rect(m - 1.1, m + 1.1, o.eaves - 3.7, o.eaves - 1.3, GLASS, 0.12);
  }
  w.slab(0, w.L, spring + 1.85, spring + 2.3, 0.62, p.trim, 0);
  w.slab(0, w.L, o.eaves - 0.7, o.eaves + 0.2, 0.95, shade(p.trim, 1.04), 0);
  w.slab(0, w.L, shop + 0.05, shop + 0.4, 2.2, o.marquise.value_or(IRON), 0);
}

struct StoreBodyOpts {
  double eaves = 0;
  std::optional<double> bay, rise, inset;
  std::optional<std::string> stone, slate;
  bool arched = true;
  std::optional<Rgb> marquise;
};

// grands.ts:88 — one store's body: OSM's outline to its eaves, the mansard, the street walls
inline palaces::Pal storeBody(MeshBuilder& out, const Ring& ring0, const StoreBodyOpts& o) {
  const Ring ring = ccw(ring0);
  const palaces::Pal p = palaces::palette(o.stone.value_or(STONE), o.slate.value_or("#454d52"));
  palaces::ExtrudeOpts eo;
  eo.eaves = o.eaves;
  eo.bay = 6;
  eo.rise = o.rise.value_or(4);
  eo.inset = o.inset.value_or(2.6);
  eo.dormers = false;
  palaces::extrude(out, std::vector<Ring>{ring}, p, eo);
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (e.L < 6) continue;
    StoreWallOpts so;
    so.eaves = o.eaves;
    so.bay = o.bay.value_or(7.4);
    so.arched = o.arched;
    so.marquise = o.marquise;
    storeWall(palaces::wallOn(out, e.a, e.b), p, so);
  }
  return p;
}

// grands.ts:153 — the glass cupola: a ribbed dome on a drum, hoops, a finial
inline void cupola(MeshBuilder& out, double x, double z, double r, double y0, double h, const Rgb& c, const Rgb& rib, int sides = 16, int hoops = 3,
                   double tag = surfaceTag("glass")) {
  const int bands = 6;
  auto R = [&](double t) -> double { return r * jsMax(0.08, std::pow(jsCos((t * M_PI) / 2), 0.85)); };
  for (int b = 0; b < bands; b++) {
    const double t0 = (double)b / bands, t1 = (double)(b + 1) / bands;
    prism(out, x, z, y0 + t0 * h, y0 + t1 * h, R(t0), sides, shade(c, 0.94 + b * 0.03), tag, R(t1), false);
  }
  for (int i = 0; i < sides; i++) {
    const double a = ((i + 0.5) / sides) * M_PI * 2;
    const double cx = jsCos(a), sx = jsSin(a), w = 0.16;
    for (int b = 0; b < bands; b++) {
      const double t0 = (double)b / bands, t1 = (double)(b + 1) / bands;
      const double r0 = R(t0) * jsCos(M_PI / sides) + 0.06, r1 = R(t1) * jsCos(M_PI / sides) + 0.06;
      out.quad({{V3{x + cx * r0 + sx * w, y0 + t0 * h, z + sx * r0 - cx * w}, V3{x + cx * r0 - sx * w, y0 + t0 * h, z + sx * r0 + cx * w},
                 V3{x + cx * r1 - sx * w, y0 + t1 * h, z + sx * r1 + cx * w}, V3{x + cx * r1 + sx * w, y0 + t1 * h, z + sx * r1 - cx * w}}},
               V3{cx, 0.6, sx}, UV, rib, 0);
    }
  }
  for (int k = 1; k <= hoops; k++) {
    const double t = (double)k / (hoops + 1);
    palaces::BandOpts bo;
    bo.segs = sides;
    palaces::bandRound(out, x, z, R(t) + 0.08, R(t) + 0.08, -M_PI, M_PI, y0 + t * h - 0.13, y0 + t * h + 0.13, rib, bo);
  }
  prism(out, x, z, y0 + h - 0.2, y0 + h + 1.5, r * 0.11, 8, rib, 0, r * 0.05);
}

// grands.ts:246
inline const Ring GL = palaces::pts({-64.9, -27.6, -58.4, -36.2, 54.9, -59.8, 64.9, -48.5, 50.9, 1.1, 47.4, 1.5, 34.5, 45.9, 36.7, 47.7, 36.3, 49, -18.3, 46.9, -18.6, 58.4, -23, 58.3, -23, 59.8, -35.1, 58, -35, 40.7, -44, 41.4, -44.2, 46.6, -58.4, 46.2});

}  // namespace grands_ts

// grands.ts:247 — LES GALERIES LAFAYETTE (Chedanne and Chanut, 1908-12): the arched boulevard front, the terrace, the glass COUPOLE
inline void galeriesLafayette(MeshBuilder& out, const Fit& fit) {
  using namespace grands_ts;
  palaces::fitted(out, fit, 64.9, 59.8, [&](MeshBuilder& q) {
    const double eaves = 30;
    StoreBodyOpts bo;
    bo.eaves = eaves;
    bo.bay = 8.2;
    bo.rise = 1;
    bo.inset = 0.8;
    bo.stone = std::string("#a89e88");
    bo.slate = std::string("#7f7c72");
    bo.marquise = hex("#27333a");
    const palaces::Pal p = storeBody(q, GL, bo);
    const double y = eaves + 1;
    // the square base of the dome, and the terrace about it
    block(q, -28, 10.2, -25, 10.5, y, y + 5, shade(p.stone, 0.93));
    block(q, -29, 11.2, -26, 11.5, y + 4.7, y + 5.3, p.trim);
    cupola(q, -8.6, -7.3, 15.8, y + 5.2, 8.3, hex("#558079"), hex("#253130"), 20, 3);
    // the two floors of offices behind the dome, its plant, the long skylights on the Chaussee d'Antin wing
    block(q, -48, -24, 12, 44, y, y + 4.2, hex("#7c786c"));
    block(q, -5, 30, 14, 42, y, y + 3.2, hex("#7c786c"));
    for (int i = 0; i < 4; i++) block(q, 28 + i * 0.9 - 2, 28 + i * 0.9 + 5, -32 + i * 11, -24 + i * 11, y, y + 1.6, hex("#55636a"));
    // the terrace's parasols on its south-east corner
    const Rgb U = hex("#c7a79a");
    for (int i = 0; i < 8; i++) {
      const double x = 24 + (i % 4) * 4.2, z = -45 + ((i * 3) % 4) * 3.4 + (i % 4);
      prism(q, x, z, y, y + 2.4, 0.05, 4, IRON, 0);
      prism(q, x, z, y + 2, y + 3, 1.6, 8, U, 0, 0.1);
    }
    // grands.ts:267 the Haussmann front's sign and a parapet you can look over
    const P2 a = GL[1], b = GL[2];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    // grands.ts:271 over the doors a flat gilt name; under the cornice the extruded blue capitals
    const double DOOR_Y = 3.65, CORNICE_Y = eaves - 4.8, CORNICE_OFF = 0.25 + 0.08;
    {
      SignSpec sp; sp.type = "flat"; sp.text = "GALERIES LAFAYETTE"; sp.h = 1.25; sp.face = "didone"; sp.colour = GILT; sp.tracking = 0.12; sp.lit = "front"; sp.standoff = 0.2;  // grands.ts:272
      SignPlace w; w.ring = GL; w.edge = 1; w.y = DOOR_Y;
      sign(q, sp, w);
    }
    const double ex = (a.x + b.x) / 2 + ((b.z - a.z) / L) * CORNICE_OFF, ez = (a.z + b.z) / 2 - ((b.x - a.x) / L) * CORNICE_OFF;  // grands.ts:274
    {
      SignSpec sp; sp.type = "extruded"; sp.text = "GALERIES LAFAYETTE"; sp.h = 2.3; sp.model = "signs/galeries-lafayette.glb"; sp.lit = "front";  // grands.ts:275
      sign(q, sp, signPoint(ex, CORNICE_Y, ez, jsAtan2((b.z - a.z) / L, -(b.x - a.x) / L)));
    }
    // the parapet runs along the slanting front, set in 1.75 m
    const double PARAPET_IN = 1.75, tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = -tz, nz = tx;
    auto at = [&](const P2& pt, double s) -> V3 { return {pt.x + nx * PARAPET_IN + tx * s, y + 0.55, pt.z + nz * PARAPET_IN + tz * s}; };
    strut(q, at(a, PARAPET_IN), at(b, -PARAPET_IN), 0.3, 1.1, IRON, 0, true);
  });
}

}  // namespace geo
