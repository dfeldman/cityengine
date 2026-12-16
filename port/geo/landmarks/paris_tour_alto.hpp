// paris/defense-famous/tourAlto.ts — TOUR ALTO (La Defense), WHOLE FILE. Line-by-line; `// tourAlto.ts:N` tags.
// Uses tower.hpp towerRing, mesh_builder.hpp capPolygon, kit.hpp hex/shade, jsnum.hpp (jsHypot, jsRound, jsMin, jsMax), js_trig.hpp jsSin.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace tour_alto_ts {  // tourAlto.ts's file-local constants and helpers
// tourAlto.ts:19
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// tourAlto.ts:20
inline const double GLASS = surfaceTag("glass");
// tourAlto.ts:21
inline const double METAL = surfaceTag("metal");

// tourAlto.ts:24
inline const double ALTO_ROOF = 146;
// tourAlto.ts:25
inline const double ALTO_TOP = 154;
// tourAlto.ts:26
inline const double ALTO_FOOT = 0.66;
// tourAlto.ts:27
inline const double ALTO_FULL = 0.97;
// tourAlto.ts:28
inline const double ALTO_LOBBY_H = 9;
// tourAlto.ts:29
inline const double ALTO_FLOOR = 3.85;
// tourAlto.ts:30
inline const char* ALTO_GLASS = "#abc0cf";
// tourAlto.ts:31
inline const char* ALTO_BAND = "#dde2e4";
// tourAlto.ts:32
inline const double ALTO_BAND_H = 0.75;
// tourAlto.ts:33
inline const char* ALTO_LOBBY = "#56636b";
// tourAlto.ts:34
inline const char* ALTO_ROOFC = "#8f989c";
// tourAlto.ts:35
inline const double ALTO_PLANT = 0.55;

// tourAlto.ts:37
inline double hash(double a, double b) {
  const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return v - std::floor(v);
}

// tourAlto.ts:39
inline P2 centroid(const Ring& r) {
  double x = 0, z = 0;
  for (const P2& p : r) {
    x += p.x / r.size();
    z += p.z / r.size();
  }
  return {x, z};
}
// tourAlto.ts:40
inline Ring scaleAbout(const Ring& r, const P2& c, double s) {
  Ring out;
  for (const P2& p : r) out.push_back({c.x + (p.x - c.x) * s, c.z + (p.z - c.z) * s});
  return out;
}

// tourAlto.ts:46 storeys of glass on a ring that may change with height: each edge cut into panes, a spandrel band at every floor
inline void skin(MeshBuilder& out, const std::function<Ring(double)>& at, double y0, double y1, double floor_, double pane, const Rgb& glass,
                 const Rgb& band, double bandH, double spread = 0.22) {
  const double n = jsMax(1, jsRound((y1 - y0) / floor_)), h = (y1 - y0) / n;
  for (int k = 0; k < (int)n; k++) {
    const double ya = y0 + k * h, yb = ya + h;
    const Ring ra = at(ya), rb = at(yb);
    const double yc = ya + jsMin(bandH, h * 0.5);
    for (size_t i = 0; i < ra.size(); i++) {
      const size_t j = (i + 1) % ra.size();
      const P2 a = ra[i], b = ra[j], d = rb[i], c = rb[j];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.1) continue;
      const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
      const double cols = jsMax(1, jsRound(L / pane));
      auto lerp = [](const P2& p, const P2& q, double t) -> P2 { return {p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t}; };
      const double t = (yc - ya) / h;
      for (int cc = 0; cc < (int)cols; cc++) {
        const double u0 = cc / cols, u1 = (cc + 1) / cols;
        const P2 p0 = lerp(a, b, u0), p1 = lerp(a, b, u1), q0 = lerp(d, c, u0), q1 = lerp(d, c, u1);
        const P2 m0 = lerp(p0, q0, t), m1 = lerp(p1, q1, t);
        const double tone = 1 - spread / 2 + hash(p0.x * 0.7 + k * 3.1, p0.z * 0.7 + cc) * spread;
        out.quad({V3{m0.x, yc, m0.z}, V3{m1.x, yc, m1.z}, V3{q1.x, yb, q1.z}, V3{q0.x, yb, q0.z}}, V3{nx, 0, nz}, UV, shade(glass, tone), GLASS);
      }
      out.quad({V3{a.x, ya, a.z}, V3{b.x, ya, b.z}, V3{lerp(b, c, t).x, yc, lerp(b, c, t).z}, V3{lerp(a, d, t).x, yc, lerp(a, d, t).z}}, V3{nx, 0, nz},
               UV, band, METAL);
    }
  }
}

// tourAlto.ts:73 plain walls on a ring between two heights
inline void walls(MeshBuilder& out, const Ring& r, double y0, double y1, const Rgb& c, double mat = METAL) {
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.1) continue;
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}, V3{(b.z - a.z) / L, 0, -(b.x - a.x) / L}, UV, c, mat);
  }
}
}  // namespace tour_alto_ts

// tourAlto.ts:81 — export function tourAlto(out, fit)
inline void tourAlto(MeshBuilder& out, const Fit& fit) {
  using namespace tour_alto_ts;
  const Ring r = towerRing(fit);
  const P2 c = centroid(r);
  const double top = (fit.height > 140 && fit.height < 170) ? fit.height : ALTO_TOP;  // tourAlto.ts:83
  const double roof = top * (ALTO_ROOF / ALTO_TOP);                                   // tourAlto.ts:84
  const double yFull = roof * ALTO_FULL;                                              // tourAlto.ts:85
  auto at = [&](double y) -> Ring {                                                   // tourAlto.ts:86
    return scaleAbout(r, c, ALTO_FOOT + (1 - ALTO_FOOT) * jsMin(1, jsMax(0, y / yFull)));
  };
  const Ring lobby = at(0);  // tourAlto.ts:87
  walls(out, scaleAbout(r, c, ALTO_FOOT * 0.97), 0, ALTO_LOBBY_H, hex(ALTO_LOBBY), GLASS);  // tourAlto.ts:88
  capPolygon(out, lobby, ALTO_LOBBY_H, hex(ALTO_LOBBY), 0);                                 // tourAlto.ts:89
  skin(out, at, ALTO_LOBBY_H, roof, ALTO_FLOOR, 3.6, hex(ALTO_GLASS), hex(ALTO_BAND), ALTO_BAND_H);  // tourAlto.ts:90
  // tourAlto.ts:91 parapet hoop and roof
  const Ring rr = at(roof);                                              // tourAlto.ts:92
  walls(out, rr, roof, roof + 1.4, hex(ALTO_BAND));                      // tourAlto.ts:93
  capPolygon(out, rr, roof + 0.2, hex(ALTO_ROOFC), 0);                   // tourAlto.ts:94
  const Ring plant = scaleAbout(rr, c, ALTO_PLANT);                      // tourAlto.ts:95
  walls(out, plant, roof, top, hex("#b9c0c3"));                          // tourAlto.ts:96
  capPolygon(out, plant, top, hex(ALTO_ROOFC), 0);                       // tourAlto.ts:97
}

}  // namespace geo
