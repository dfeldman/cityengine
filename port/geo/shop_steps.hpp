#pragma once
// shop_steps.hpp (port) — a shop on a hill: its door stands at the pavement of its own bay, its windows follow the pavement bay by bay, and where too little glass would be left the bay is plain wall.
// Used by the ordinary shops (buildings.hpp, shopfront.hpp) and by the shop windows of the landmarks (ground_port.h). Counted by tests/sunk_count.cpp and tests/lm_audit.cpp (PANES=1).
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

#include "tune.hpp"

namespace geo {
namespace shop_steps {
TUNE(double, STEPS, 1);          // 0: one level for a whole wall, as before
TUNE(double, STEP_TOL, 0.12);    // m: so far off the pavement a front may stand as it is; ...
TUNE(double, STEP_TOL_FLAT, 0.3);   // ... in Paris, which is flat: only what is plainly wrong is touched
TUNE(double, STEP_GLASS, 1.9);   // the least height of glass worth a window
TUNE(double, STEP_KICK, 0.14);   // the least wall under it
TUNE(double, STEP_SAME, 0.06);   // bays whose sills differ by less are one window
TUNE(double, STEP_DOWN, 2.6);   // a front reaches so far down below its wall's foot, where the pavement does
TUNE(double, STEP_ROOM, 2.35);   // the least height of a shop, from its threshold to the ground storey's top; where the pavement leaves less there is no door
TUNE(double, STEP_RISER, 0.17);  // a step up to a door that stands over the pavement
struct Run { double p, q, sill, ground; bool plain; };
using Pave = std::function<double(double)>;   // the pavement in front of a point along the wall, over the wall's foot
inline double tol(bool paris) { return paris ? (double)STEP_TOL_FLAT : (double)STEP_TOL; }
inline double highest(const Pave& g, double p, double q) { return std::max({g(p), g((p + q) / 2), g(q)}); }
/** the windows between p and q, floor at y0: how high each begins */
inline std::vector<Run> runs(double p, double q, double y0, double head, double sill, double paneW, const Pave& g, bool paris) {
  std::vector<Run> out; const int n = !g || STEPS < .5 ? 1 : std::max(1, (int)std::lround((q - p) / paneW)); const double T = tol(paris);
  for (int k = 0; k < n; k++) {
    Run r{p + (q - p) * k / n, p + (q - p) * (k + 1) / n, y0 + sill, y0, false};
    if (g && STEPS > .5) { const double h = highest(g, r.p, r.q); if (paris ? h > y0 + sill + T || h < y0 + std::min(0.0, sill - .45) - T : std::fabs(h - y0) > T) { r.ground = h; r.sill = h > y0 ? std::max(h + STEP_KICK, std::min(h + sill, head - STEP_GLASS)) : std::max(y0 + .08, h + sill); r.plain = h > y0 && head - r.sill < STEP_GLASS - 1e-6; } }
    if (!out.empty() && out.back().plain == r.plain && std::fabs(out.back().sill - r.sill) < STEP_SAME) { out.back().q = r.q; out.back().ground = std::max(out.back().ground, r.ground); } else out.push_back(r);
  }
  return out;
}
/** a landmark's window (its bottom y, its height h, its room's floor) in front of which the pavement stands at g: false where no window is left */
inline bool seat(double& y, double& h, double& floor, double g, bool paris, double glassTop = 0) {   // glassTop: the glass itself reaches so high (a storey over the shop's moves up with it)
  static constexpr double ROOM = 3.35;   // shop_glass.hpp TALL
  const bool over = y == floor && glassTop > 0; const double low = over ? floor - ROOM : floor;
  if (STEPS < .5 || (over ? g - low : g - y + STEP_KICK) <= tol(paris)) return true;
  if (glassTop > 0) { floor = std::max(low, g) + (over ? ROOM : 0); y = over ? floor : std::max(y, floor + .35); const double top = std::min(glassTop, floor + ROOM); if (!over && top - y < STEP_GLASS) y = std::max(floor + STEP_KICK, top - STEP_GLASS); h = top - y; return h >= STEP_GLASS - 1e-6; }
  const double top = y + h; if (g > floor) floor = g; y = std::max(y, std::max(g + STEP_KICK, std::min(g + .35, top - STEP_GLASS))); h = top - y; return h >= STEP_GLASS - 1e-6;
}
}  // namespace shop_steps
}  // namespace geo
