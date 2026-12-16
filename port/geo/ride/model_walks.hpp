// Port of src/city/model-walks.ts (region `modelWalks`: a model that draws its own paved levels, the Trocadéro's parvis) and the two places the
// game applies it: the ride graph as it loads (game.ts:474-487) and each tile's packed edges as it loads (map/store.ts:62,77 liftPackedWalks).
// The walks on a level take the level's height instead of the lidar's, so the rider (felt grade = profileAt on the ride edge's OWN heights,
// RIDE-PORT.md) and the walkers ride at the model's height. Numerics: Math.cos/sin through js_trig.hpp (V8 fdlibm), Math.hypot via jsHypot.
// geo/city_state.hpp keeps its own modelLevelAt over the raw Json for the renderer's onModelLevel (city.ts:2113); this one is the typed copy the ride
// side uses (no city_state.hpp include) and is compared to the TS at eps 0 (tests/model_walks_test.cpp).
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "../js_trig.hpp"
#include "../json.hpp"
#include "../jsnum.hpp"
#include "../projection.hpp"
#include "../package.hpp"
#include "../tile.hpp"
#include "graph.hpp"

namespace geo {
namespace ride {

// model-walks.ts:19 `m.lift ?? 0.06`
constexpr double MODEL_WALK_LIFT = 0.06;
// model-walks.ts:46 `r + 1`: the circle holding all a spec's levels, grown by this
constexpr double MODEL_WALK_CIRCLE_PAD = 1;

// model-walks.ts:11 ModelLevel: a local rect [x0, x1, z0, z1, y at z0, y at z1], or with a 7th value 1 sloping along x (y at x0, y at x1)
struct ModelLevel { double x0 = 0, x1 = 0, z0 = 0, z1 = 0, ya = 0, yb = 0; bool alongX = false; };
// model-walks.ts:12 ModelWalkSpec
struct ModelWalkSpec {
  std::string name;
  double lat = 0, lon = 0, rotateDeg = 0, baseY = 0;
  std::optional<double> lift;
  std::vector<ModelLevel> levels;
};

// the regions.json `modelWalks` array as specs (an absent / empty array is none)
inline std::vector<ModelWalkSpec> modelWalkSpecs(const Json& specs) {
  std::vector<ModelWalkSpec> out;
  if (specs.type != Json::Arr) return out;
  for (const Json& m : specs.a) {
    ModelWalkSpec s;
    if (m["name"].type == Json::Str) s.name = m["name"].s;
    s.lat = m["at"][0].n; s.lon = m["at"][1].n; s.rotateDeg = m["rotateDeg"].n; s.baseY = m["baseY"].n;
    if (m["lift"].type == Json::Num) s.lift = m["lift"].n;
    for (const Json& L : m["levels"].a) {
      ModelLevel l;
      l.x0 = L[0].n; l.x1 = L[1].n; l.z0 = L[2].n; l.z1 = L[3].n; l.ya = L[4].n; l.yb = L[5].n;
      l.alongX = L.size() > 6 && L[6].type == Json::Num && L[6].n != 0;  // `alongX` truthy
      s.levels.push_back(l);
    }
    out.push_back(std::move(s));
  }
  return out;
}

using LevelAt = std::function<std::optional<double>(double, double)>;

// model-walks.ts:18 modelLevelAt: the level's height (city datum, with the walk's lift) at local point (x, z), or none off every level; first level wins.
// An empty function when there are no specs (the TS returns null).
inline LevelAt modelLevelAt(const std::vector<ModelWalkSpec>& specs, const Projection& proj) {
  if (specs.empty()) return nullptr;
  struct M { const ModelWalkSpec* m; Point c; double cos, sin, lift; };
  auto keep = std::make_shared<std::vector<ModelWalkSpec>>(specs);
  auto ms = std::make_shared<std::vector<M>>();
  for (const ModelWalkSpec& m : *keep) {
    const double r = (m.rotateDeg * JS_PI) / 180;
    ms->push_back({&m, proj.toLocal({m.lat, m.lon}), jsCos(r), jsSin(r), m.lift ? *m.lift : MODEL_WALK_LIFT});
  }
  return [keep, ms](double x, double z) -> std::optional<double> {
    for (const M& q : *ms) {
      const double dx = x - q.c.x, dz = z - q.c.z, lx = dx * q.cos - dz * q.sin, lz = dx * q.sin + dz * q.cos;
      for (const ModelLevel& L : q.m->levels) {
        if (lx < L.x0 || lx > L.x1 || lz < L.z0 || lz > L.z1) continue;
        const double t = L.alongX ? (lx - L.x0) / jsOr1(L.x1 - L.x0) : (lz - L.z0) / jsOr1(L.z1 - L.z0);
        return q.m->baseY + L.ya + (L.yb - L.ya) * t + q.lift;
      }
    }
    return std::nullopt;
  };
}

struct ModelCircle { double x = 0, z = 0, r = 0; };
// model-walks.ts:43 modelWalkCircles: each spec's world circle holding all its levels (the rotation keeps distances)
inline std::vector<ModelCircle> modelWalkCircles(const std::vector<ModelWalkSpec>& specs, const Projection& proj) {
  std::vector<ModelCircle> out;
  for (const ModelWalkSpec& m : specs) {
    const Point c = proj.toLocal({m.lat, m.lon});
    double r = 0;
    for (const ModelLevel& L : m.levels)
      for (double x : {L.x0, L.x1}) for (double z : {L.z0, L.z1}) r = std::max(r, jsHypot({x, z}));
    out.push_back({c.x, c.z, r + MODEL_WALK_CIRCLE_PAD});
  }
  return out;
}

// model-walks.ts:54 onLevels: each point on a level takes its height. `on` is how many did; the heights are only to be used when on > 0 (the TS returns null otherwise).
struct OnLevels { std::vector<double> heights; int on = 0; };
template <class Pt>
inline OnLevels onLevels(const LevelAt& levelAt, const std::vector<Pt>& pts, const std::vector<double>& heights) {
  OnLevels r;
  r.heights.reserve(heights.size());
  for (size_t i = 0; i < heights.size(); i++) {
    const std::optional<double> y = levelAt(pts[i].x, pts[i].z);
    if (!y) { r.heights.push_back(heights[i]); continue; }
    r.on++;
    r.heights.push_back(*y);
  }
  return r;
}

// game.ts:474-487: the loaded ride graph's foot ways near a model take its levels (only the ways with a point inside a model's circle are read)
// Returns how many edges were lifted.
inline int liftRideWalks(RideGraph& rides, const std::vector<ModelWalkSpec>& specs, const Projection& proj) {
  const LevelAt modelLevel = modelLevelAt(specs, proj);
  if (!modelLevel) return 0;
  const std::vector<ModelCircle> circles = modelWalkCircles(specs, proj);
  const RideColumns& c = rides.columns;
  int lifted = 0;
  for (size_t i = 0; i < c.ids.size(); i++) {
    bool near = false;
    for (uint32_t p = c.pOff[i]; p < c.pOff[i + 1] && !near; p++)
      for (const ModelCircle& k : circles) if (jsHypot({(double)c.px[p] - k.x, (double)c.pz[p] - k.z}) <= k.r) { near = true; break; }
    if (!near) continue;
    auto it = rides.edgeIdx.find((Id)c.ids[i]);
    if (it == rides.edgeIdx.end()) continue;
    RideEdge& e = rides.edgeList[it->second];
    if (e.foot && e.hasHeights) {
      OnLevels r = onLevels(modelLevel, e.points, e.heights);
      if (r.on) { e.heights = std::move(r.heights); e.onModel = true; lifted++; }
    }
  }
  return lifted;
}

// model-walks.ts:58 liftPackedWalks: the same on a tile's packed edges as it loads (map/store.ts:77, after adaptTile): the foot ways' heights, in place,
// and marked onModel (the ground under the levels is sunk out of the paving's way, so the walkers stand on the heights, sim/crowd.ts:895)
inline int liftPackedWalks(const LevelAt& levelAt, std::vector<PackedEdge>& edges) {
  int lifted = 0;
  for (PackedEdge& e : edges) {
    if (!e.foot || !e.heights) continue;
    OnLevels r = onLevels(levelAt, unpackPoints(e.points), *e.heights);
    if (r.on) { e.heights = std::move(r.heights); e.onModel = true; lifted++; }
  }
  return lifted;
}

}  // namespace ride
}  // namespace geo
