// walk_fronts.hpp — (port only) the front behind a covered walk. passage_solid.hpp opens a street wall in bays where a way runs behind it (a Row); the wall on the walk's far side
// was the plain inside of a tunnel: ten metres and more of blank boards where the shops are. A walk behind a street wall is a street's front set back, so its far wall gets the
// house's own ground storey: shops, doors, windows, as the plan has them, squeezed under the walk's ceiling.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <vector>
#include "landmarks/paris_gallery_rows.hpp"
#include "passage_solid.hpp"
namespace geo {
namespace walk_fronts {
TUNE(bool, ON, true);
TUNE(double, DEEP, 6.0);     // m the front's own block reaches into the house (a room's depth: the glass is shaded by it)
TUNE(double, BEND, 0.35);    // m the walk may leave the straight line and still have one front
TUNE(double, LOW, 2.4);      // m: under a lower ceiling no front

struct Front { Ring ring; int wall = 0; double t0 = 0, t1 = 0, in = 0, raise = 0; };

/** the far side of each walk of the plan; a walk that bends, or whose far side is not in the house, has none (and keeps its plain wall) */
inline std::vector<Front> frontsOf(through::Plan& plan) {
  std::vector<Front> out;
  if (!ON) return out;
  for (through::Row& row : plan.rows) {
    const through::Way& way = plan.ways[row.way];
    if (way.top + 0.15 < LOW) continue;
    const P2 &a = plan.ring[(size_t)row.wall], &b = plan.ring[((size_t)row.wall + 1) % plan.ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
    // how far behind the wall the way's middle runs at t
    const auto depthAt = [&](double t) {
      double best = NAN;
      for (size_t i = 1; i < way.p.size(); i++) {
        const P2 &p = way.p[i - 1], &q = way.p[i];
        const double tp = (p.x - a.x) * ux + (p.z - a.z) * uz, tq = (q.x - a.x) * ux + (q.z - a.z) * uz;
        const double dp = -((p.x - a.x) * uz - (p.z - a.z) * ux), dq = -((q.x - a.x) * uz - (q.z - a.z) * ux);
        if (std::fabs(tq - tp) < 1e-6 || t < std::min(tp, tq) - 0.01 || t > std::max(tp, tq) + 0.01) continue;
        const double d = dp + (dq - dp) * (t - tp) / (tq - tp);
        if (std::isnan(best) || d < best) best = d;
      }
      return best;
    };
    const auto at = [&](double t, double d) { return P2{a.x + ux * t + uz * d * -1, a.z + uz * t + ux * d}; };
    const double d0 = depthAt(row.t0) + way.half, d1 = depthAt(row.t1) + way.half;
    bool good = std::isfinite(d0) && std::isfinite(d1);
    for (int k = 0; good && k <= 8; k++) {
      const double u = k / 8.0, t = row.t0 + (row.t1 - row.t0) * u, d = d0 + (d1 - d0) * u;
      const double way_ = depthAt(t) + way.half;
      const P2 behind = at(std::clamp(t, row.t0 + 0.2, row.t1 - 0.2), d + 0.5);
      good = std::fabs(way_ - d) < BEND && through::within(plan, behind.x, behind.z);
    }
    if (!good) continue;
    Front f;
    f.wall = row.wall; f.t0 = row.t0; f.t1 = row.t1; f.in = (d0 + d1) / 2; f.raise = way.top + 0.15;
    f.ring = {at(row.t0, d0), at(row.t1, d1), at(row.t1, d1 + DEEP), at(row.t0, d0 + DEEP)};
    row.fronted = true;
    out.push_back(std::move(f));
  }
  return out;
}

/** the house's shops on the walk's stretch of the wall, moved back to the walk's far side */
inline std::shared_ptr<const shop_wish::Front> shopsBehind(const std::shared_ptr<const shop_wish::Front>& shops, const through::Plan& plan, const Front& f) {
  if (!shops) return shops;
  auto moved = std::make_shared<shop_wish::Front>(*shops);
  const P2 &a = plan.ring[(size_t)f.wall], &b = plan.ring[((size_t)f.wall + 1) % plan.ring.size()];
  const double L = std::hypot(b.x - a.x, b.z - a.z), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
  for (auto& s : moved->shops) {
    const double t = (s.x - a.x) * ux + (s.z - a.z) * uz, d = (s.x - a.x) * uz - (s.z - a.z) * ux;
    if (s.nx * uz - s.nz * ux < 0.98 || std::fabs(d) > 1 || t < f.t0 || t > f.t1) continue;
    s.x -= uz * (f.in + d); s.z += ux * (f.in + d);
  }
  return moved;
}

/** the plan of such a front: the storeys under the walk's ceiling */
inline FacadePlan planOf(const FacadePlan& plan, const through::Plan& ways, const Front& f) {
  FacadePlan low = walks::halve(plan, f.raise).low;
  low.shops = shopsBehind(plan.shops, ways, f);
  if (low.ground == "garage") low.ground = plan.tiny ? "plain" : "shopfront";   // no car gets in between the piers
  return low;
}

/** it looks on the street its wall looks on, without room for an awning; the block's other sides stand in the house */
inline FacesStreetFn streetOf(const FacesStreetFn& street, const Front& f) {
  const int wall = f.wall;
  return [street, wall](int i) -> std::optional<StreetFacing> {
    if (i != 0 || !street) return std::nullopt;
    auto s = street(wall);
    if (s) walks::under(*s);
    return s;
  };
}
}  // namespace walk_fronts
}  // namespace geo
