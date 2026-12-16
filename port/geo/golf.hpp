// golf.hpp -- port of src/render/sf/golf.ts (the Presidio golf course's outline, inGolfCourse) and of the golf part of game.ts conformTile (:395-:430): nothing grows on a grass or sand
// area inside the course (its fairways, greens, tees and bunkers); the woods between the holes stay. `conformGolf` is applied to each San Francisco tile as it arrives (tile_full.hpp
// TilePrep, after the preparer). NOT ported (still unported in the port): conformTile's bridge-deck filter (bridgeDecks.covers) and the National Cemetery's one-tree-in-twelve (inCemetery).
// Line-by-line, `// golf.ts:N` / `// game.ts:N`.
#pragma once
#include <vector>
#include "mesh_builder.hpp"
#include "projection.hpp"
#include "tile.hpp"

namespace geo {
namespace golf {

// golf.ts:13 RING (lat, lon): OSM way/16650363, leisure=golf_course
inline const std::vector<LatLon>& RING() {
  static const std::vector<LatLon> r = {
  {37.7901834, -122.4720414}, {37.7900857, -122.4714831}, {37.7904633, -122.4712053}, {37.7914214, -122.4705747},
  {37.79226, -122.4701867}, {37.7927749, -122.4699886}, {37.7929127, -122.469295}, {37.792613, -122.4694208},
  {37.7920447, -122.4693872}, {37.7911886, -122.4696072}, {37.7911375, -122.4694122}, {37.7916083, -122.4685813},
  {37.7913727, -122.468181}, {37.7911763, -122.467896}, {37.7909706, -122.4678581}, {37.7902762, -122.468767},
  {37.7895402, -122.4696854}, {37.7888289, -122.4702017}, {37.788478, -122.4701789}, {37.7882629, -122.4693834},
  {37.7885405, -122.4690132}, {37.7888695, -122.4683808}, {37.7895584, -122.4668023}, {37.7900752, -122.4662781},
  {37.7893662, -122.4660377}, {37.7886451, -122.4649782}, {37.7896004, -122.4598411}, {37.789703, -122.4596821},
  {37.7899762, -122.4596941}, {37.7900469, -122.4597193}, {37.7901823, -122.4596739}, {37.7903209, -122.4598754},
  {37.7902392, -122.4599581}, {37.7903608, -122.4600155}, {37.7904533, -122.4601211}, {37.7905314, -122.460252},
  {37.7905513, -122.4603759}, {37.7905858, -122.4605183}, {37.792101, -122.4622226}, {37.7929769, -122.4632083},
  {37.7932437, -122.4638512}, {37.7935722, -122.465111}, {37.7940963, -122.4649588}, {37.794163, -122.4652403},
  {37.7945728, -122.4655571}, {37.7947492, -122.4660747}, {37.7947664, -122.4661252}, {37.7947882, -122.4661891},
  {37.7949102, -122.4665472}, {37.7949653, -122.466994}, {37.7949992, -122.4672698}, {37.7948305, -122.4680582},
  {37.7946432, -122.4696654}, {37.794087, -122.4706625}, {37.7936884, -122.4711599}, {37.7935605, -122.4712679},
  {37.7932879, -122.4712796}, {37.7931618, -122.4714673}, {37.7932026, -122.4716785}, {37.7933714, -122.4720116},
  {37.7942873, -122.4722815}, {37.7941816, -122.472624}, {37.7939835, -122.4727193}, {37.7939847, -122.4729451},
  {37.7939004, -122.473039}, {37.7939708, -122.4732345}, {37.7938166, -122.4733977}, {37.7936132, -122.4733535},
  {37.7930249, -122.4730695}, {37.7926178, -122.4729697}, {37.7921697, -122.4728959}, {37.7917849, -122.4727693},
  {37.7916477, -122.4727147}, {37.7914244, -122.472647}, {37.7913022, -122.4724316}, {37.790859, -122.4723706},
  {37.7905086, -122.4724363}, {37.7903232, -122.4723823},
  };
  return r;
}

struct Course {
  std::vector<P2> r; double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  // golf.ts:35 inGolfCourse(proj)(x, z): the box first, then even-odd
  bool contains(double x, double z) const {
    if (x < x0 || x > x1 || z < z0 || z > z1) return false;
    bool hit = false;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
      if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) hit = !hit;
    }
    return hit;
  }
};
inline Course inGolfCourse(const Projection& proj) {
  Course c;
  for (const LatLon& ll : RING()) { const auto p = proj.toLocal(ll); c.r.push_back({p.x, p.z}); }
  for (const P2& p : c.r) { c.x0 = std::min(c.x0, p.x); c.x1 = std::max(c.x1, p.x); c.z0 = std::min(c.z0, p.z); c.z1 = std::max(c.z1, p.z); }
  return c;
}

// game.ts:410 the tile's plantings (x, z, ... stride 5, plantingY one per planting) minus those on the course's mown and sandy ground. Returns how many were dropped.
inline int conformGolf(TileData& t, const Course& golfAt) {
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
