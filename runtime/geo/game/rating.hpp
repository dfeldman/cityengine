// rating.hpp — src/game/delivery.ts:354 expected, :469-513 rate: the customer's stars, the pay and what they said. `pick` (0..1) is the caller's own chance, never the sims' generator.
#pragma once
#include "../words/words.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "delivery.hpp"
#include "tune.hpp"
namespace geo {
namespace game {
struct Rating { int stars = 0; double fee = 0, tip = 0; std::string line; };
constexpr double STEADY_PACE = 6.5;   // delivery.ts:500; game.ts:2316 (times the mode's speedup)
TUNE(double, DELIVERY_TIME, 3);        // (owner: "at least triple the target time": the rider meets red lights, hills and tired legs) times the old target
TUNE(double, DELIVERY_ODD, 60);        // seconds whatever the way, before the factor (was 15): a short order's way is often twice the crow's, round one-way streets and hills
TUNE(int, DELIVERY_BUMP_STARS, 1);      // the most stars that bumps can cost: small collisions may slide
inline double expectedSeconds(double metres, double pace, double timeFactor /* profile traffic.deliveryTime */) { return (metres * 1.35 / pace + DELIVERY_ODD) * timeFactor * DELIVERY_TIME; }
inline double payHalf(double v) { return std::floor(v * 2 + 0.5) / 2; }   // Math.round
inline double payBoost(int level) { return 1 + 0.25 * (std::max(1, level) - 1); }
inline double feeFor(double metres, int level) { return payHalf((3 + 2 * metres / 1000) * payBoost(level)); }
inline const std::string& pickLine(const std::vector<std::string>& l, double pick) { static const std::string none; return l.empty() ? none : l[(size_t)std::floor(pick * (double)l.size()) % l.size()]; }
inline Rating rate(double metres, double seconds, int bumps, int level, double pace, double pick, double timeFactor, const words::Shouts& said) {
  const double r = seconds / expectedSeconds(metres, pace, timeFactor);
  Rating o; o.stars = std::max(1, (r <= 0.8 ? 5 : r <= 1.0 ? 4 : r <= 1.3 ? 3 : r <= 1.7 ? 2 : 1) - std::min(bumps, (int)DELIVERY_BUMP_STARS));
  static const double TIP[6] = {0, 0, 0.5, 1.5, 2.5, 4}; o.fee = feeFor(metres, level); o.tip = payHalf(TIP[o.stars] * payBoost(level)); o.line = pickLine(said.customers[(size_t)std::clamp(o.stars, 1, 5)], pick); return o;
}
}  // namespace game
}  // namespace geo
