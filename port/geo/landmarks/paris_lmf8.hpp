// lmF8 dispatch + builders: paris/recipe/tower.ts parisRecipe (the entry's `kit` JSON rides in the fit / kitJson, as wallFountain's does) and
// paris/versailles/road.ts cloudStatues. Line-by-line; `// tower.ts:N` / `// road.ts:N`. Names in geo::lmf8.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include "../json.hpp"
#include "../topiary_cone.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "paris_versailles_road.hpp"

namespace geo {
namespace lmf8 {

// tower.ts:21 SKIN
struct Skin { FaceKind kind; double pitch, solid, depth; const char* material; };
inline Skin skinOf(const std::string& w) {
  if (w == "ribbon") return {FaceKind::bands, 3, 0.45, 0.2, "concrete"};
  if (w == "fins") return {FaceKind::fins, 1.8, 0.5, 0.4, "concrete"};
  if (w == "curtain") return {FaceKind::curtain, 2.4, 0.3, 0.2, "metal"};
  if (w == "balconies") return {FaceKind::punched, 3.2, 0.42, 0.6, "concrete"};
  return {FaceKind::punched, 3, 0.5, 0.3, "concrete"};  // grid
}

// tower.ts:30 thin: the outline thinned until it has at most `n` corners
inline Fit thin(const Fit& fit, double n = 12) {
  if (!fit.ring || (double)fit.ring->size() <= n) return fit;
  for (double min = 2; min < 40; min += 2) {
    const Ring ring = simplifyRing(*fit.ring, min, 0.1);
    if ((double)ring.size() <= n) { Fit f = fit; f.ring = ring; return f; }
  }
  return fit;
}

// tower.ts:39
inline void parisRecipe(MeshBuilder& out, const Fit& fit, const Json* kit) {
  auto str = [&](const char* k, const char* d) -> std::string { return kit && kit->type == Json::Obj && kit->has(k) && (*kit)[k].type == Json::Str ? (*kit)[k].s : std::string(d); };
  auto has = [&](const char* k) { return kit && kit->type == Json::Obj && kit->has(k) && (*kit)[k].type == Json::Str; };
  const bool kitObj = kit && kit->type == Json::Obj;
  const std::string wallS = kitObj ? str("wall", "") : std::string("#d8d4c8");
  const Skin s = skinOf(str("windows", "grid"));
  const Rgb wall = hex(wallS);
  const Rgb glass = hex(str("glass", "#4a5660"));
  TowerFace face;
  face.kind = s.kind; face.pitch = s.pitch; face.solid = s.solid; face.depth = s.depth; face.material = s.material;
  face.wall = wall; face.glass = glass; face.floor = 3;
  const double H = fit.height > 20 ? fit.height : 60;
  std::vector<Tier> tiers;
  const Json* sb = kitObj && kit->has("setback") && (*kit)["setback"].type == Json::Obj ? &(*kit)["setback"] : nullptr;
  const double at = sb && sb->has("at") ? (*sb)["at"].n : 0, by = sb && sb->has("by") ? (*sb)["by"].n : 0;
  const double cut = sb ? std::min(0.9, std::max(0.3, at)) : 0;
  const std::string taper = str("taper", "");
  if (cut != 0) { Tier a; a.to = cut; a.face = face; tiers.push_back(a); Tier b; b.to = 1; b.face = face; b.inset = by; tiers.push_back(b); }
  else if (taper == "slight") {
    Tier a; a.to = 0.5; a.face = face; tiers.push_back(a);
    Tier b; b.to = 0.8; b.face = face; b.inset = 0.6; tiers.push_back(b);
    Tier c; c.to = 1; c.face = face; c.inset = 0.6; tiers.push_back(c);
  } else { Tier a; a.to = 1; a.face = face; tiers.push_back(a); }
  TowerSpec spec;
  spec.height = H; spec.roof = Rgb{0.42, 0.42, 0.44}; spec.tiers = tiers;
  if (has("base")) {
    BaseSpec b; b.height = kitObj && kit->has("baseH") && (*kit)["baseH"].type == Json::Num ? (*kit)["baseH"].n : 6;
    b.face.kind = FaceKind::curtain; b.face.wall = hex(str("base", "")); b.face.glass = glass; b.face.pitch = 2.4; b.face.solid = 0.3; b.face.floor = 3.5; b.face.depth = 0.2; b.face.material = "metal";
    spec.base = b;
  }
  const std::string crown = str("crown", "");
  if (crown == "stepped") { Crown c; c.kind = "stepped"; c.steps = 2; c.height = 4; c.inset = 2; TowerFace f2 = face; f2.kind = FaceKind::blank; c.face = f2; spec.crown = c; }
  else if (crown == "plant") { Crown c; c.kind = "parapet"; c.height = 1.1; c.colour = hex(wallS); spec.crown = c; spec.penthouse = 2; }
  else { Crown c; c.kind = "flat"; spec.crown = c; }
  tower(out, thin(fit), spec);
}

// road.ts:47 ALLEE
struct AlleeK { double len = 144, half = 17; double walks[3] = {-10.5, 0, 10.5}; double walkW = 5.5, coneStep = 8, coneH = 3.4, coneR = 0.95, statueEvery = 3, kerb = 0.18; };
inline const AlleeK ALLEE{};

// road.ts:50
inline void cloudStatues(MeshBuilder& out, const Fit& fit) {
  using namespace road_ts;
  auto g = [&](double x, double z) { return groundAt(fit, x, z); };
  const AlleeK& A = ALLEE;
  const double L = A.len / 2;
  // the floor, in bands across the allee
  std::vector<double> edges = {-A.half};
  for (double w : A.walks) { edges.push_back(w - A.walkW / 2); edges.push_back(w + A.walkW / 2); }
  edges.push_back(A.half);
  for (size_t k = 0; k + 1 < edges.size(); k++) sheet(out, g, -L, L, edges[k], edges[k + 1], 0.06, k % 2 ? SETT_WALK : SETT, setts);
  // a granite kerb round it
  for (double z : {-A.half, A.half}) strut(out, V3{-L, g(-L, z) + A.kerb / 2, z}, V3{L, g(L, z) + A.kerb / 2, z}, 0.3, A.kerb + 0.06, STONE_DK, ash);
  // the cones: in the middle of each strip that is not a walk
  for (size_t k = 0; k + 1 < edges.size(); k += 2) {
    const double z = (edges[k] + edges[k + 1]) / 2;
    const bool inner = k > 0 && k < edges.size() - 2;
    const double n = std::floor((A.len - 4) / A.coneStep);
    for (int i = 0; i <= n; i++) {
      if (inner && std::fmod((double)i, A.statueEvery) == 1) continue;
      const double x = -((n * A.coneStep) / 2) + i * A.coneStep;
      // road.ts:44 coneYew
      tp::topiaryCone(out, x, g(x, z) + 0.06, z, A.coneH, A.coneR, YEW, TopiaryOpts{clipped, x * 3.1 + z, std::nullopt, std::nullopt});
    }
  }
}

using Fn = void (*)(MeshBuilder&, const Fit&);
inline bool has(const std::string& key) { return key == "cloudStatues"; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "cloudStatues") { cloudStatues(out, fit); return true; }
  return false;
}

}  // namespace lmf8
}  // namespace geo
