// golf.hpp — golf courses: nothing grows on a grass or sand area inside a course (its fairways, greens, tees and bunkers); the
// woods between the holes stay. conformGolf is applied to each tile as it arrives (tile_full.hpp TilePrep, after the preparer).
// The outlines: places/golf_courses.hpp. Port of src/render/sf/golf.ts and of the golf part of game.ts conformTile
// (`// golf.ts:N`, `// game.ts:N`).
#pragma once
#include <vector>
#include "mesh_builder.hpp"
#include "projection.hpp"
#include "places/golf_courses.hpp"
#include "tile.hpp"

namespace geo {
namespace golf {

struct Course {
  std::vector<P2> r; double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  // golf.ts:35: the box first, then even-odd
  bool contains(double x, double z) const {
    if (x < x0 || x > x1 || z < z0 || z > z1) return false;
    bool hit = false;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
      if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) hit = !hit;
    }
    return hit;
  }
};
inline Course courseOf(const std::vector<LatLon>& ring, const Projection& proj) {
  Course c;
  for (const LatLon& ll : ring) { const auto p = proj.toLocal(ll); c.r.push_back({p.x, p.z}); }
  for (const P2& p : c.r) { c.x0 = std::min(c.x0, p.x); c.x1 = std::max(c.x1, p.x); c.z0 = std::min(c.z0, p.z); c.z1 = std::max(c.z1, p.z); }
  return c;
}

/** all the courses of a city */
struct Courses {
  std::vector<Course> all;
  bool contains(double x, double z) const {
    for (const Course& c : all) if (c.contains(x, z)) return true;
    return false;
  }
  /** on a course or within `m` metres of it (the lawns drawn along its outline follow it only roughly) */
  bool near(double x, double z, double m) const { return !all.empty() && (contains(x, z) || contains(x - m, z) || contains(x + m, z) || contains(x, z - m) || contains(x, z + m)); }
};
inline Courses coursesOf(const places::GolfCourses& list, const Projection& proj) {
  Courses out;
  for (const auto& c : list.courses) if (c.ring.size() > 2) out.all.push_back(courseOf(c.ring, proj));
  return out;
}

// game.ts:410 the tile's plantings (x, z, ... stride 5, plantingY one per planting) minus those on the course's mown and sandy ground. Returns how many were dropped.
inline int conformGolf(TileData& t, const Courses& golfAt) {
  std::vector<double>& p = t.plantings;
  if (p.empty()) return 0;
  std::vector<const TileArea*> open;
  for (const TileArea& a : t.areas) if ((a.kind == "grass" || a.kind == "sand") && a.ring.size() >= 6 && golfAt.contains(a.ring[0], a.ring[1])) open.push_back(&a);
  if (open.empty()) return 0;
  const auto onOpen = [&](double x, double z) {
    for (const TileArea* a : open) {
      const Flat& r = a->ring; bool hit = false;
      for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) {
        if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) hit = !hit;
      }
      if (hit) return true;
    }
    return false;
  };
  std::vector<double> keep, keepY;
  for (size_t i = 0; i + 4 < p.size(); i += 5) {
    if (golfAt.contains(p[i], p[i + 1]) && onOpen(p[i], p[i + 1])) continue;
    keep.insert(keep.end(), {p[i], p[i + 1], p[i + 2], p[i + 3], p[i + 4]});
    if (t.plantingY) keepY.push_back((*t.plantingY)[i / 5]);
  }
  const int dropped = (int)((p.size() - keep.size()) / 5);
  if (keep.size() != p.size()) { t.plantings = std::move(keep); if (t.plantingY) t.plantingY = std::move(keepY); }
  return dropped;
}

}  // namespace golf
}  // namespace geo
