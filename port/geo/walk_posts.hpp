// walk_posts.hpp — PORT-ONLY: what people on foot walk round (sim/strollers.hpp setPosts), from the pieces noted on a tile: cafe_guests.hpp postRadius for the slim ones, and for the works, bins,
// bags, bicycles, pots, benches, lamps and boxes a row of circles along the piece's own foot (furniture_clear.hpp blockOf).
#pragma once
#include "city_data.hpp"
#include "cafe_guests.hpp"
#include "furniture_clear.hpp"
#include "furniture_fine.hpp"
#include "pot_places.hpp"
#include "tune.hpp"
namespace geo {
TUNE(double, WALK_PIECES, 1); TUNE(double, WALK_SLIM, .06);      // 1: the works and the kerb's things too; m at least, half a piece's thickness
inline bool walkRound(int k) {
  using namespace fine; if (k >= WORKS && k < WORKS + fine::works::N) return k != WORKS + fine::works::PLATE && k != WORKS + fine::works::TAPE; if (k >= KERB && k < KERB + fine::kerb::N) return k != KERB + fine::kerb::TOPPING && k != KERB + fine::kerb::VAN; return pots::isPot(k) || (k >= NEWS_LOW && k <= DOCK) || (k >= BOULEVARD_BENCH && k <= STONE_BENCH) || k == LAMP_COLUMN || k == MAP_KIOSK || k == NEWSSTAND || k == ROUND_STAND || k == ROUND_COLUMN || k == MORRIS || k == DOOR_STEPS;
}
/** put(x, z, r) for each circle */
template <class Put> inline void walkPosts(const std::vector<fine::Mark>& marks, const Put& put) {
  for (const auto& q : marks) {
    if (const float r = postRadius(q.kind); r > 0) { put(q.x, q.z, (double)r); continue; } if (WALK_PIECES <= 0 || !walkRound(q.kind)) continue;
    const fine::Block b = fine::blockOf(q); const bool X = b.hx > b.hz; const double L = std::max(b.hx, b.hz), r = std::max(WALK_SLIM + 0., std::min(b.hx, b.hz)), c = std::cos(b.yaw), s = std::sin(b.yaw); const int n = L < r * 1.2 ? 1 : (int)std::ceil((L - r) / std::max(r, .22)) + 1;
    for (int k = 0; k < n; k++) { const double u = n == 1 ? 0 : (2. * k / (n - 1) - 1) * (L - r); put(b.x + (X ? c : s) * u, b.z + (X ? -s : c) * u, r); }
  }
}
}  // namespace geo
