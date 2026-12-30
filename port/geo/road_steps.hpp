// road_steps.hpp — (port only) no street climbs a wall. The bake gives a street the height of the elevation posts under each of its points; where those posts stand on
// another level (a bank, a wall, the street above) the profile has a step: 3.4 m within 3.6 m beside Richardson Way, in a street that is gentle from end to end. Ground, road, pavement
// and wheels all follow that profile, so the roadway became a wall or a pit.
// The rule: a piece steeper than STEP is steeper than any street that is built. Such a street is laid anew no steeper than LAID (or than it must be from end to end); its two ends, where other
// streets meet it, stay as they are, and so does every part that is far enough from the step. Applied as a tile is read (city_data.hpp), so that all who ask get the same profile.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "tile.hpp"
#include "tune.hpp"
namespace geo {
namespace roadsteps {
TUNE(bool, ON, false);        // on only together with levelRide in ride/ridebin.hpp, or the ride keeps the old steps
TUNE(double, STEP, 0.4);        // the steepest streets of San Francisco climb .32 to .37
TUNE(double, STEP_LEAST, 0.6);  // m such a piece must rise: less is a kerb or a short joint
TUNE(double, LAID, 0.25);       // how steep the new profile may be
TUNE(double, ROOM, 1.15);       // and at least this much steeper than from end to end

/** distances along the line -> the new heights; false: the street has no step, or cannot be better */
inline bool relay(const std::vector<double>& at, std::vector<double>& h) {
  const size_t n = h.size();
  if (n < 3 || at.size() != n) return false;
  double worst = 0;
  for (size_t i = 1; i < n; i++) {
    const double rise = std::fabs(h[i] - h[i - 1]);
    if (rise >= STEP_LEAST) worst = std::max(worst, rise / std::max(at[i] - at[i - 1], 0.1));
  }
  const double most = std::max((double)LAID, ROOM * std::fabs(h[n - 1] - h[0]) / std::max(at[n - 1], 0.1));
  if (!(worst > STEP) || worst <= most) return false;
  // what can be reached from both ends
  for (size_t i = 1; i + 1 < n; i++) {
    const double a = most * at[i], b = most * (at[n - 1] - at[i]);
    h[i] = std::clamp(h[i], std::max(h[0] - a, h[n - 1] - b), std::min(h[0] + a, h[n - 1] + b));
  }
  // the middle between the lowest and the highest profile of that steepness
  std::vector<double> top = h, low = h;
  for (size_t i = 1; i < n; i++) {
    const double d = most * (at[i] - at[i - 1]);
    top[i] = std::min(top[i], top[i - 1] + d);
    low[i] = std::max(low[i], low[i - 1] - d);
  }
  for (size_t i = n - 1; i-- > 0;) {
    const double d = most * (at[i + 1] - at[i]);
    top[i] = std::min(top[i], top[i + 1] + d);
    low[i] = std::max(low[i], low[i + 1] - d);
  }
  for (size_t i = 1; i + 1 < n; i++) h[i] = (top[i] + low[i]) / 2;
  return true;
}
/** a tile's streets, as it is read: how many were laid anew. Not footways (stairs climb), bridges and tunnels (their ends are the bake's) */
inline int level(std::vector<PackedEdge>& edges) {
  int count = 0;
  if (!ON) return count;
  std::vector<double> at;
  for (PackedEdge& e : edges) {
    if (e.foot || e.bridge || e.tunnel || !e.heights) continue;
    const size_t n = e.heights->size();
    if (n < 3 || e.points.size() != 2 * n) continue;
    at.assign(n, 0);
    for (size_t i = 1; i < n; i++)
      at[i] = at[i - 1] + std::hypot(e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1]);
    count += relay(at, *e.heights);
  }
  return count;
}
/** the same for the ride graph (ride/graph.hpp), whose edges run over one or more of the map's streets (RideEdge::over): each street's stretch is laid as its tile lays it. A template: geo/ride includes
    this file, not the other way round */
template <class Graph> inline int levelRide(Graph& graph) {
  int count = 0;
  if (!ON) return count;
  std::vector<double> at, part, h;
  for (auto& e : graph.edgeList) {
    const size_t n = e.points.size();
    if (e.foot || e.bridge || e.tunnel || !e.hasHeights || n < 3 || e.heights.size() != n) continue;
    at.assign(n, 0);
    for (size_t i = 1; i < n; i++) at[i] = at[i - 1] + std::hypot(e.points[i].x - e.points[i - 1].x, e.points[i].z - e.points[i - 1].z);
    size_t from = 0;
    double sum = 0;
    for (size_t k = 0; k < e.over.size() || k == 0; k++) {
      const bool last = k + 1 >= e.over.size();
      size_t to = n - 1;
      if (!last) {   // the corner where this street ends
        sum += e.over[k].length;
        to = from;
        while (to + 1 < n && std::fabs(at[to + 1] - sum) <= std::fabs(at[to] - sum)) to++;
      }
      if (to < from + 2) { from = std::max(from, to); continue; }
      part.clear();
      for (size_t i = from; i <= to; i++) part.push_back(at[i] - at[from]);
      h.assign(e.heights.begin() + (long)from, e.heights.begin() + (long)to + 1);
      if (relay(part, h)) { std::copy(h.begin(), h.end(), e.heights.begin() + (long)from); count++; }
      from = to;
    }
  }
  return count;
}
}  // namespace roadsteps
}  // namespace geo
