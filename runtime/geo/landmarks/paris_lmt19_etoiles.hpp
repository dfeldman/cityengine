// lmT19: paris/ivry/etoiles.ts ivryJeanneHachette, ivryEtoile (terraces). Line-by-line; file-local names live in geo::lmt19::etoiles_ts. ivryTourRaspail is already in runtime/data/landmarks/paris-towers.json.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmt19 {
namespace etoiles_ts {
// etoiles.ts:13
inline const Rgb CONCRETE = hex("#a8a59c"), SOFFIT = hex("#8a8780"), GLASS = hex("#3c4247"), GREEN = hex("#5d7a3e");
constexpr double FLOOR = 3.0, PARAPET = 1.1, PLANT_H = 0.7, PLANT_IN = 0.9, STEP = 2.6, WIN_SET = 0.5, MIN_AREA = 0.18;
constexpr double SOLID = 1, EVERY = 2;
inline const double C = surfaceTag("concrete"), G = surfaceTag("glass"), F = surfaceTag("foliage");

// etoiles.ts:31
inline double area(const Ring& r) { double a = 0; for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; } return a / 2; }
inline Ring ccw(const Ring& r) { if (area(r) < 0) return Ring(r.rbegin(), r.rend()); return r; }

// etoiles.ts:34
inline void walls(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, double tag) {
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const V3 n = {(b.z - a.z) / L, 0, -(b.x - a.x) / L};
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, n, {{{0, 0}, {L / 4, 0}, {L / 4, (y1 - y0) / 4}, {0, (y1 - y0) / 4}}}, c, tag);
  }
}

// etoiles.ts:45 a ring offset that is still sane or none
inline std::optional<Ring> stepIn(const Ring& base, double d) {
  if (d <= 0) return base;
  const Ring r = offsetRing(base, -d);
  const double a0 = area(base);
  const double a = area(r);
  if (!(a > 0) || a > a0 || a < a0 * MIN_AREA) return std::nullopt;
  double mx = -INFINITY;
  for (const P2& p : base) mx = jsMax(mx, jsHypot({p.x, p.z}));
  const double lim = mx + 1;
  for (const P2& p : r) if (!(jsHypot({p.x, p.z}) < lim)) return std::nullopt;
  return r;
}

// etoiles.ts:92 a planter band just inside a terrace's lip
inline void plants(MeshBuilder& out, const Ring& edge, double y) {
  walls(out, edge, y, y + PARAPET, CONCRETE, C);
  const Ring inner = offsetRing(edge, -PLANT_IN);
  if (!(area(inner) > 0)) return;
  walls(out, offsetRing(edge, -0.15), y + PARAPET, y + PARAPET + PLANT_H, GREEN, F);
  const double top = y + PARAPET + PLANT_H;
  for (size_t i = 0; i < edge.size(); i++) {
    const size_t j = (i + 1) % edge.size();
    out.quad({{{edge[i].x, top, edge[i].z}, {inner[i].x, top, inner[i].z}, {inner[j].x, top, inner[j].z}, {edge[j].x, top, edge[j].z}}},
             {0, 1, 0}, {{{0, 0}, {0, 1}, {1, 1}, {1, 0}}}, GREEN, F);
  }
}

// etoiles.ts:62
inline void terraces(MeshBuilder& out, const Fit& fit, std::optional<double> storeys) {
  const Ring raw = fit.ring ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const Ring base = ccw(simplifyRing(ccw(raw), 1.5, 0.06));
  const double n = storeys ? *storeys : jsMax(2, jsRound(fit.height / FLOOR));
  std::optional<Ring> prev;
  for (int k = 0; k < n; k++) {
    const auto ringo = stepIn(base, jsMax(0, std::floor((k - SOLID + 1) / EVERY)) * STEP);
    if (!ringo) break;
    const Ring& ring = *ringo;
    const double y = k * FLOOR;
    const bool last = k == n - 1 || !stepIn(base, jsMax(0, std::floor((k - SOLID + 2) / EVERY)) * STEP);
    walls(out, ring, y, y + PARAPET, CONCRETE, C);
    const Ring back = offsetRing(ring, -WIN_SET);
    walls(out, back, y + PARAPET, y + FLOOR - 0.5, GLASS, G);
    capPolygon(out, ring, y + PARAPET, SOFFIT, C);
    walls(out, ring, y + FLOOR - 0.5, y + FLOOR, CONCRETE, C);
    capPolygon(out, ring, y + FLOOR, SOFFIT, C);
    if (prev && area(*prev) - area(ring) > 1) plants(out, *prev, y);
    prev = ring;
    if (last) { plants(out, ring, y + FLOOR); break; }
  }
}
}  // namespace etoiles_ts

// etoiles.ts:122
inline void ivryJeanneHachette(MeshBuilder& out, const Fit& fit) { etoiles_ts::terraces(out, fit, 7.0); }
// etoiles.ts:124
inline void ivryEtoile(MeshBuilder& out, const Fit& fit) { etoiles_ts::terraces(out, fit, std::nullopt); }
}  // namespace lmt19
}  // namespace geo
