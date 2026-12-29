// profile/ground.hpp — places where the ground is not what the elevation data says: beds and pits, areas of another surface,
// the paved levels that a landmark's model lays out, painted stairs.
#pragma once
#include <array>
#include "read.hpp"

namespace geo {

// terrain-tweaks.ts:17 (names: pit | level)
struct TerrainTweakSpec {
  std::string name;
  std::string kind;  // 'pit' | 'level'
  std::vector<std::array<double, 2>> ring;
  /** the level or the floor, in metres on the city's datum */
  std::optional<double> y;
  /** pit: metres below the coarse ground at the ring's centre, when no `y` */
  std::optional<double> depth;
  /** level: metres eased back into the ground outside the ring (default 8) */
  std::optional<double> fade;
  /** level: rings inside it left as they are */
  std::vector<std::vector<std::array<double, 2>>> holes;
  struct Slope { std::array<double, 2> from, to; double y1 = 0; };
  std::optional<Slope> slope;
};

// ---- JSON readers ----
inline std::array<double, 2> jsonLL(const Json& j) { return {j[0].n, j[1].n}; }
inline std::vector<std::array<double, 2>> jsonRingLL(const Json& j) {
  std::vector<std::array<double, 2>> r;
  for (const Json& p : j.a) r.push_back(jsonLL(p));
  return r;
}
inline std::optional<double> optN(const Json& o, const char* k) {
  const Json* p = o.find(k);
  if (p && p->type == Json::Num) return p->n;
  return std::nullopt;
}
inline TerrainTweakSpec specFromJson(const Json& j) {
  TerrainTweakSpec s;
  s.name = j["name"].s; s.kind = j["kind"].s; s.ring = jsonRingLL(j["ring"]);
  s.y = optN(j, "y"); s.depth = optN(j, "depth"); s.fade = optN(j, "fade");
  for (const Json& h : j["holes"].a) s.holes.push_back(jsonRingLL(h));
  if (j["slope"].type == Json::Obj) s.slope = TerrainTweakSpec::Slope{jsonLL(j["slope"]["from"]), jsonLL(j["slope"]["to"]), j["slope"]["y1"].n};
  return s;
}

// terrain-tweaks.ts:34 The runtime ground of `levelPlans`: each surface with `ground` a `level` tweak at its y,
// over its own ring (`ground: true`) or the ring `ground` gives. `plans` is the levelPlans JSON array (or null).
inline std::vector<TerrainTweakSpec> levelPlanTweaks(const Json& plans) {
  std::vector<TerrainTweakSpec> out;
  for (const Json& p : plans.a) {
    for (const Json& s : p["surfaces"].a) {
      const Json& g = s["ground"];
      // `.filter((s) => s.ground)`: true or any array (an empty array is truthy too)
      if (!(g.type == Json::Arr || (g.type == Json::Bool && g.b))) continue;
      TerrainTweakSpec t;
      t.name = s["name"].s; t.kind = "level"; t.y = s["y"].n;
      t.fade = optN(s, "groundFade").value_or(4);
      t.ring = jsonRingLL(g.type == Json::Bool ? s["ring"] : g);
      out.push_back(std::move(t));
    }
  }
  return out;
}

namespace profile {

// model-walks.ts:11 ModelLevel: a local rect [x0, x1, z0, z1, y at z0, y at z1], or with a 7th value 1 sloping along x (y at x0, y at x1)
struct ModelLevel { double x0 = 0, x1 = 0, z0 = 0, z1 = 0, ya = 0, yb = 0; bool alongX = false; };
// model-walks.ts:12 ModelWalkSpec
struct ModelWalkSpec {
  std::string name;
  double lat = 0, lon = 0, rotateDeg = 0, baseY = 0;
  std::optional<double> lift;
  std::vector<ModelLevel> levels;
};

// the `modelWalks` array as specs (an absent / empty array is none)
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

/** an area drawn as another kind of ground */
struct RetypeArea {
  std::string from, to;
  std::optional<std::array<double, 3>> tint;
  std::vector<LatLon> ring;
};

struct Ground {
  std::vector<TerrainTweakSpec> tweaks;    // the grounds of `levelPlans` first, then `terrainTweaks`
  std::vector<RetypeArea> retypes;
  std::vector<ModelWalkSpec> modelWalks;
  std::vector<Spot> rainbowStairs;
};

inline void parse(Ground& g, const Json& j) {
  g.tweaks = levelPlanTweaks(j["levelPlans"]);
  for (const Json& t : j["terrainTweaks"].a) g.tweaks.push_back(specFromJson(t));
  for (const Json& r : j["retypeAreas"].a) {
    RetypeArea q;
    take(r, "from", q.from); take(r, "to", q.to); take(r, "tint", q.tint); take(r, "ring", q.ring);
    g.retypes.push_back(std::move(q));
  }
  g.modelWalks = modelWalkSpecs(j["modelWalks"]);
  take(j, "rainbowStairs", g.rainbowStairs);
}

}  // namespace profile
}  // namespace geo
