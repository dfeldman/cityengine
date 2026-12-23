// wall_taken.hpp — what is taken on a wall already: one list of rectangles for everything that is fixed to it later (a street's name plate; for murals, posters, ivy, lamps, numbers: ask the same list). The
// shop comes first, whole: its glass, fascia, sign, blade and awning; then ledges, brackets and awnings as drawn. Metres along the wall from its beginning, and over the building's foot.
#pragma once
#include <algorithm>
#include <vector>
#include "buildings.hpp"

namespace geo {
namespace wall_taken {
struct Box { double t0, t1, y0, y1; };
inline bool meets(const Box& a, const Box& b) { return a.t0 < b.t1 && b.t0 < a.t1 && a.y0 < b.y1 && b.y0 < a.y1; }
TUNE(double, FLAT, 0.1);     // what stands out less than this is no obstacle (a band of stone)
inline std::vector<Box> of(const DrawnWall& w) {
  std::vector<Box> o; const double top = w.groundTop ? *w.groundTop - w.base : 0;
  for (const auto& s : w.spans) { double hi = std::max({s.band, s.head, s.sign.y + s.sign.hh}); if (s.sign.tall > 1) o.push_back({s.t1 - .3, s.t1, 0, s.sign.tall}); o.push_back({s.t0, s.t1, 0, hi + .10}); }
  for (const auto& q : w.shops) if (spanAt(w.spans, (q[0] + q[1]) / 2) < 0) o.push_back({q[0], q[1], 0, top});
  for (const auto& q : w.obstacles) if (q.d > FLAT) o.push_back({q.t0, q.t1, q.y0 - w.base, q.y1 - w.base});
  return o;
}
inline bool clear(const std::vector<Box>& all, const Box& b) { for (const Box& a : all) if (meets(a, b)) return false; return true; }
}  // namespace wall_taken
}  // namespace geo
