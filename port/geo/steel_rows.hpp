// steel_rows.hpp — PORT-ONLY: rows of plain brushed steel bollards (furniture_signals.hpp STEEL_BOLLARD) at the kerb of a broad pavement or the edge of a square that stands empty, where the city's own
// posts do not stand. Short rows with long gaps between; none in a carriageway, at a crossing, or within reach of a path or cycle way somebody walks or rides; between two posts a bicycle passes.
#pragma once
#include "carriageways.hpp"
#include "furniture_marks.hpp"
#include "tune.hpp"

namespace geo {
namespace steel {
TUNE(double, STEEL_WALK, 7.0); TUNE(double, STEEL_WALK_US, 3.7);   // m: a pavement at least this broad (Paris: beyond where the potelets end; the map gives it none over 2.4, so there they stand on squares)
TUNE(double, STEEL_SQ0, 1.2); TUNE(double, STEEL_SQ1, 7.0); TUNE(double, STEEL_SQ_IN, 0.6);   // a square's edge counts where a road's edge is this near and no nearer; how far inside the square they stand
TUNE(double, STEEL_PITCH, 1.75); TUNE(double, STEEL_IN, 0.50); TUNE(int, STEEL_ROW, 7); TUNE(double, STEEL_EVERY, 38); TUNE(double, STEEL_SHARE, 0.42);   // between posts, from the kerb, posts a row, a row's stretch of kerb, how many stretches have one
TUNE(double, STEEL_PATH, 1.6); TUNE(double, STEEL_THING, 1.5); TUNE(double, STEEL_END, 9.0);   // clear of a path's edge, of other furniture, of a street's ends
/** every post of the tile: (x, z, heading) */
template <class City, class Tile, class Fn> inline int rows(City& c, const Tile& T, bool us, const Carriageways& road, Fn&& put) {
  int n = 0; std::vector<std::pair<std::vector<XZ>, double>> paths; for (const PackedEdge* e : T.aroundEdges) if ((e->foot || e->kind == "cycleway" || e->kind == "path") && !e->tunnel) paths.push_back({unpackPoints(e->points), e->width / 2 + STEEL_PATH});
  const auto onPath = [&](double x, double z) { for (const auto& p : paths) for (size_t i = 1; i < p.first.size(); i++) { const XZ &a = p.first[i - 1], &b = p.first[i]; const double dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz, t = l2 < 1e-6 ? 0 : std::min(1.0, std::max(0.0, ((x - a.x) * dx + (z - a.z) * dz) / l2)); if (std::hypot(x - a.x - dx * t, z - a.z - dz * t) < p.second) return true; } return false; };
  const auto thing = [&](double x, double z) { const double tx = std::floor(x / City::TILE), tz = std::floor(z / City::TILE); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const auto* l = c.pointsIn.find(City::key(tx + i, tz + j))) for (const PackedFurniture& f : *l) if (std::hypot(f.x - x, f.z - z) < (f.kind == "busstop" ? 6 : STEEL_THING)) return true; return false; };
  for (const PackedEdge* ep : T.groundEdges) { const PackedEdge& e = *ep; if (e.foot || e.tunnel || e.bridge || e.walk < (us ? STEEL_WALK_US : STEEL_WALK)) continue; const auto p = unpackPoints(e.points); double total = 0; for (size_t i = 1; i < p.size(); i++) total += std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z); if (total < 2 * STEEL_END + STEEL_ROW * STEEL_PITCH) continue;
    for (int side = -1; side <= 1; side += 2) for (int k = 0; STEEL_END + k * STEEL_EVERY + STEEL_ROW * STEEL_PITCH < total - STEEL_END; k++) {
      const uint32_t h = (uint32_t)imul(e.id * 37 + k * 2 + (side > 0), 2654435761.0); if ((h >> 8) % 1000 >= STEEL_SHARE * 1000) continue; std::vector<std::array<double, 3>> row; double s = STEEL_END + k * STEEL_EVERY, at = 0; size_t i = 1;
      for (int q = 0; q < STEEL_ROW; q++, s += STEEL_PITCH) { while (i + 1 < p.size() && at + std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z) < s) { at += std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z); i++; } const double dx = p[i].x - p[i - 1].x, dz = p[i].z - p[i - 1].z, l = std::hypot(dx, dz); if (l < 1e-3) continue; const double t = (s - at) / l, off = (e.width / 2 + STEEL_IN) * side, x = p[i - 1].x + dx * t - dz / l * off, z = p[i - 1].z + dz * t + dx / l * off;
        if (road.whyNoFurniture(x, z, 3) == nullptr && !onPath(x, z) && !thing(x, z)) row.push_back({x, z, std::atan2(dx, dz)}); }
      if (row.size() < 4) continue; for (const auto& q : row) { put(q[0], q[1], q[2]); n++; } } }   // (three posts are no row)
  // the edge of a paved square that looks on a road
  if (const auto* l = c.areasIn.find(T.k)) for (const auto& a : *l) if (a.kind == "paved" && a.ring.size() >= 8) { const Flat& r = a.ring; const size_t m = r.size() / 2; double area = 0; for (size_t i = 0; i < m; i++) { const size_t j = (i + 1) % m; area += r[i * 2] * r[j * 2 + 1] - r[j * 2] * r[i * 2 + 1]; } if (std::fabs(area) < 500) continue; const double in = area > 0 ? 1 : -1; double run = 0; std::vector<std::array<double, 3>> row; const auto end = [&] { if (row.size() >= 4) for (const auto& q : row) { put(q[0], q[1], q[2]); n++; } row.clear(); };
    for (size_t i = 0; i < m; i++) { const size_t j = (i + 1) % m; const double dx = r[j * 2] - r[i * 2], dz = r[j * 2 + 1] - r[i * 2 + 1], len = std::hypot(dx, dz); if (len < STEEL_PITCH * 4) { end(); continue; }
      for (double s = 1.2; s < len - 1.2; s += STEEL_PITCH) { run += STEEL_PITCH; const double x = r[i * 2] + dx / len * s - dz / len * STEEL_SQ_IN * in, z = r[i * 2 + 1] + dz / len * s + dx / len * STEEL_SQ_IN * in; double gap = 1e9; for (const CwNear& q : road.near(x, z)) gap = std::min(gap, q.d - q.s->half); if (std::fmod(run, STEEL_EVERY) > STEEL_ROW * STEEL_PITCH || gap < STEEL_SQ0 || gap > STEEL_SQ1 || road.whyNoFurniture(x, z, 3) != nullptr || onPath(x, z) || thing(x, z)) { end(); continue; } row.push_back({x, z, std::atan2(dx, dz)}); } end(); } }
  return n;
}
}  // namespace steel
}  // namespace geo
