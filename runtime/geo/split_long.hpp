#pragma once
// split_long.hpp: long ways in pieces, for the city's tables (city_data.hpp) and its helpers (city_helpers.hpp) alike.
#include <algorithm>
#include <vector>
#include "jsnum.hpp"
#include "tile.hpp"

namespace geo {
// city.ts:2041 splitLong — a long ground way in pieces of about 120 m that share their cut points (each drawn by the tile it starts in)
constexpr double SPLIT_PIECE = 120;
inline std::vector<PackedEdge> splitLong(const PackedEdge& e) {
  const size_t n = e.points.size() / 2;
  if (n < 3) return {e};
  double total = 0;
  for (size_t i = 1; i < n; i++) total += jsHypot({e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1]});
  if (total <= SPLIT_PIECE * 1.6) return {e};
  std::vector<PackedEdge> out;
  size_t start = 0;
  double acc = 0;
  int k = 0;
  auto cut = [&](size_t end, bool last) {
    PackedEdge p = e;
    p.points.assign(e.points.begin() + 2 * start, e.points.begin() + 2 * end + 2);
    if (e.heights) p.heights = std::vector<double>(e.heights->begin() + start, e.heights->begin() + std::min(end + 1, e.heights->size()));
    p.a = start == 0 ? e.a : -(e.id * 1000 + k);
    p.b = last ? e.b : -(e.id * 1000 + k + 1);
    out.push_back(std::move(p));
    k++;
    start = end;
    acc = 0;
  };
  for (size_t i = 1; i < n; i++) {
    acc += jsHypot({e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1]});
    if (acc >= SPLIT_PIECE && i < n - 1) cut(i, false);
  }
  cut(n - 1, true);
  return out;
}
}  // namespace geo
