// geo::veg trees — the RUNTIME half of the trees: src/city/plantings.ts (unpack, plantHash), src/city/tree-forms.ts, src/render/flora.ts + paris/sf flora,
// src/render/infill.ts thicken, src/render/vegetation.ts (load's model pools, seat, cleared, plant's LOD buckets, makeCrown, collapseFarTiers).
// The bake-time half (plantCity, park-planting) is NOT here: its result is already in tile.plantings (tile.hpp). The GLBs are not here either: a Model is
// an id + height + three part ids; the native renderer maps a part id to its instanced mesh group. Tunables keep the TS names.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include "../carriageways.hpp"
#include "json.hpp"
#include "../projection.hpp"
#include "../tile.hpp"
#include "palms.hpp"

namespace geo {
namespace veg {

// ---- tree-forms.ts
inline int formCode(const std::string& f) { const auto& v = TREE_FORMS(); for (size_t i = 0; i < v.size(); i++) if (v[i] == f) return (int)i; return -1; }
inline const std::string& formOf(int code) { static const std::string none; const auto& v = TREE_FORMS(); return code >= 0 && (size_t)code < v.size() ? v[code] : none; }
// tree-forms.ts:44 CROWN: a form's crown radius as a fraction of the tree's height
inline double crownFraction(int form) {
  static const std::map<std::string, double> C = {{"", 0.3}, {"plane", 0.3}, {"evergreen", 0.22}, {"laurel", 0.22}, {"ficus", 0.25}, {"myrtle", 0.3}, {"olive", 0.3},
    {"bottlebrush", 0.25}, {"plum", 0.3}, {"blossom", 0.35}, {"pear", 0.2}, {"flowering", 0.3}, {"deciduous", 0.3}, {"columnar", 0.08}, {"weeping", 0.3},
    {"eucalyptus", 0.2}, {"pine", 0.25}, {"cypress", 0.27}, {"canary", 0.3}, {"fan", 0.12}, {"queen", 0.15}, {"spiky", 0.15}, {"windmill", 0.12},
    {"oak", 0.35}, {"treefern", 0.6}, {"ficusGiant", 0.5}};
  auto it = C.find(formOf(form));
  return it == C.end() ? 0.3 : it->second;
}
inline double crownRadius(int form, double height) { return crownFraction(form) * height; }  // tree-forms.ts:60

// ---- plantings.ts
struct Planting {
  double x = 0, z = 0, height = 0, spin = 0; bool park = false; int form = 0;
  std::optional<double> y;       // an EXPLICIT height (a raised deck); never packed
  std::optional<double> ground;  // map format v3: the ground under the tree as the bake decided it
};
// plantings.ts:42 unpackPlantings(flat, ground)
inline std::vector<Planting> unpackPlantings(const std::vector<double>& flat, const std::vector<double>* ground = nullptr) {
  std::vector<Planting> out;
  for (size_t i = 0; i + 4 < flat.size(); i += 5) {
    const int32_t f = toInt32(flat[i + 4]);
    Planting p; p.x = flat[i]; p.z = flat[i + 1]; p.height = flat[i + 2]; p.spin = flat[i + 3]; p.park = (f & 1) == 1; p.form = f >> 1;
    if (ground && i / 5 < ground->size() && std::isfinite((*ground)[i / 5])) p.ground = (*ground)[i / 5];
    out.push_back(p);
  }
  return out;
}
// plantings.ts:60 plantHash: a stable small hash of a position, for choosing a tree's model where it stands
inline uint32_t plantHash(double x, double z) {
  uint32_t h = (uint32_t)imul(toInt32(jsRound(x * 10)), 0x27d4eb2d) ^ (uint32_t)imul(toInt32(jsRound(z * 10)), 0x165667b1);
  h = (uint32_t)imul((double)(int32_t)(h ^ (h >> 15)), 0x85ebca6b);
  return h ^ (h >> 13);
}

// ---- infill.ts thicken (the canopy's satellites)
constexpr double INFILL_NEAR = 2.2, INFILL_FAR = 4.6, INFILL_NEIGHBOUR = 14, INFILL_FOREST = 2, INFILL_ROAD_CLEAR = 1.6, INFILL_PAVING_CLEAR = 0.6;
inline double h01(double x, double z, double salt) {  // infill.ts:56
  int32_t h = imul(toInt32(jsRound(x * 10)) ^ 0x27d4eb2d, 0x9e3779b1);
  h ^= imul(toInt32(jsRound(z * 10)) + salt * 0x9e37, 0x85ebca77);
  h ^= (int32_t)((uint32_t)h >> 15);
  h = imul(h, 0xc2b2ae3d);
  h ^= (int32_t)((uint32_t)h >> 13);
  return (double)(uint32_t)h / 4294967296.0;
}
inline int32_t cellKey(double x, double z, double cell) { return ((toInt32(std::floor(x / cell)) & 0x7fff) << 15) | (toInt32(std::floor(z / cell)) & 0x7fff); }
// infill.ts:100 thicken(ps, edges, mult)
inline std::vector<Planting> thicken(const std::vector<Planting>& ps, const std::vector<PackedEdge>& edges, double mult) {
  if (!(mult > 1) || ps.empty()) return ps;
  std::vector<const Planting*> park;
  for (const Planting& p : ps) if (p.park) park.push_back(&p);
  if (park.empty()) return ps;
  const double cell = INFILL_NEIGHBOUR;
  std::unordered_map<int32_t, std::vector<const Planting*>> grid;
  for (const Planting* p : park) grid[cellKey(p->x, p->z, cell)].push_back(p);
  auto neighbours = [&](const Planting& p) {
    int n = 0;
    for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) {
      auto it = grid.find(cellKey(p.x + dx * cell, p.z + dz * cell, cell));
      if (it == grid.end()) continue;
      for (const Planting* q : it->second) if (q != &p && jsHypot({q->x - p.x, q->z - p.z}) < INFILL_NEIGHBOUR) n++;
    }
    return n;
  };
  std::optional<Carriageways> ways;
  if (!edges.empty()) ways.emplace(edges, true);
  auto blocked = [&](double x, double z) { return ways && (ways->inside(x, z, INFILL_ROAD_CLEAR) || ways->onPaving(x, z, INFILL_PAVING_CLEAR)); };
  std::vector<Planting> out = ps;
  for (const Planting* pp : park) {
    const Planting& p = *pp;
    const double f = jsMin(1, neighbours(p) / INFILL_FOREST);
    if (f <= 0) continue;
    const double want = (mult - 1) * f;
    const int k = (int)(std::floor(want) + (h01(p.x, p.z, 41) < want - std::floor(want) ? 1 : 0));
    for (int i = 0; i < k; i++) {
      const double a = h01(p.x, p.z, i * 7 + 1) * M_PI * 2;
      const double r = INFILL_NEAR + h01(p.x, p.z, i * 7 + 2) * (INFILL_FAR - INFILL_NEAR);
      const double x = p.x + std::cos(a) * r, z = p.z + std::sin(a) * r;
      if (blocked(x, z)) continue;
      const double s = 0.42 + std::pow(h01(p.x, p.z, i * 7 + 3), 1.7) * 0.72;
      Planting q; q.x = x; q.z = z; q.height = jsMax(2.5, p.height * s); q.spin = h01(p.x, p.z, i * 7 + 4) * 6.283; q.park = true; q.form = p.form;
      if (p.y) q.y = p.y;
      out.push_back(q);
    }
  }
  return out;
}

// (port) No trunk on a path or cycleway. A tree there steps to the way's edge, or goes if the edge is another way or a roadway. A street tree beside a
// roadway (its pit) stays where it is mapped, footway or not.
TUNE(bool, TREES_OFF_PATHS, true); TUNE(double, TREE_PATH_ROOM, 0.3); TUNE(double, TREE_PATH_STEP, 0.5); TUNE(double, TREE_PIT_REACH, 0.5);
inline std::vector<Planting> offPaths(std::vector<Planting> ps, const std::vector<PackedEdge>& edges, int* moved = nullptr, int* gone = nullptr) {
  if (!TREES_OFF_PATHS || ps.empty() || edges.empty()) return ps;
  std::vector<PackedEdge> paths, roads;
  for (const PackedEdge& e : edges) { if (e.foot || e.kind == "cycleway") paths.push_back(e); if (!e.foot && e.kind != "cycleway") roads.push_back(e); }
  if (paths.empty()) return ps;
  const Carriageways way(paths, true), road(roads);
  std::vector<Planting> out; out.reserve(ps.size());
  for (Planting p : ps) {
    if (!way.inside(p.x, p.z, TREE_PATH_ROOM) || (!p.park && road.onPaving(p.x, p.z, TREE_PIT_REACH))) { out.push_back(p); continue; }
    bool placed = false;
    for (const CwNear& n : way.near(p.x, p.z)) {   // out of the way it is on, to the side it already leans to
      if (n.d >= n.s->half + TREE_PATH_ROOM) continue;
      const double dx = n.s->bx - n.s->ax, dz = n.s->bz - n.s->az, L2 = dx * dx + dz * dz;
      const double t = jsMax(0, jsMin(1, ((p.x - n.s->ax) * dx + (p.z - n.s->az) * dz) / L2));
      const double fx = n.s->ax + t * dx, fz = n.s->az + t * dz, L = std::sqrt(L2);
      double ux = n.d > 0.05 ? (p.x - fx) / n.d : -dz / L, uz = n.d > 0.05 ? (p.z - fz) / n.d : dx / L;
      const double x = fx + ux * (n.s->half + TREE_PATH_STEP), z = fz + uz * (n.s->half + TREE_PATH_STEP);
      if (!way.inside(x, z, TREE_PATH_ROOM) && !road.inside(x, z, TREE_PATH_ROOM)) { p.x = x; p.z = z; placed = true; }
      break;
    }
    if (placed) { if (moved) ++*moved; out.push_back(p); } else if (gone) ++*gone;
  }
  return out;
}

// ---- flora.ts
using Spec = std::vector<std::pair<std::string, double>>;
struct Flora {
  Spec street, park;
  struct PalmDef { PalmKind kind; int models; };
  std::vector<PalmDef> palms;
  std::function<double(double, double)> palmChance;  // empty = none
  std::function<int(double, double)> formAt;         // form code, 0 = null
  std::string library;
  std::vector<std::pair<std::string, Spec>> forms;   // insertion-ordered
  std::map<std::string, int> formModels;
};
// paris/flora.ts
inline Flora boulevardFlora() {
  Flora f;
  f.street = {{"sf_plane", 6}, {"sf_plane_pollard", 3}, {"beech", 2}, {"elm", 2}, {"ash", 2}, {"maple", 1}};
  f.park = {{"oak", 4}, {"beech", 3}, {"sf_plane", 3}, {"elm", 2}, {"maple", 1}, {"scots_pine", 1}};
  f.forms = {{"plane", {{"sf_plane", 3}, {"sf_plane_pollard", 1}}}, {"pine", {{"scots_pine", 2}, {"black_pine", 1}}}, {"cypress", {{"sf_cypress", 1}, {"cypress", 1}}},
             {"columnar", {{"poplar", 1}, {"cypress", 1}}}, {"weeping", {{"sf_pepper", 1}}}, {"blossom", {{"sf_blossom", 1}}}, {"laurel", {{"sf_laurel", 1}}},
             {"oak", {{"oak", 2}, {"beech", 1}}}, {"deciduous", {{"maple", 2}, {"birch", 1}, {"ash", 1}, {"elm", 1}}}};
  f.formModels = {{"plane", 2}, {"pine", 2}, {"cypress", 2}, {"columnar", 2}, {"weeping", 2}, {"blossom", 2}, {"laurel", 2}, {"oak", 2}, {"deciduous", 3}};
  f.library = "sftrees";
  return f;
}
// sf/flora.ts. `districts` is src/city/sf/districts.json (its seeds drive palmChance — the native build packs the table)
inline Flora mildCoastFlora(const Projection& proj, const Json& districts) {
  struct Seed { std::string d; double lat, lon; };
  auto seeds = std::make_shared<std::vector<Seed>>();
  for (const auto& kv : districts["districts"].o) for (const Json& s : kv.second["seeds"].a) seeds->push_back({kv.first, s[0].n, s[1].n});
  Flora f;
  f.street = {{"sf_brisbane", 2}, {"sf_laurel", 2}, {"sf_plane", 2}, {"sf_ficus", 1}};
  f.park = {{"sf_cypress", 3}, {"sf_mpine", 2}, {"sf_gum", 2}, {"oak", 2}, {"sf_laurel", 1}};
  f.palms = {{PalmKind::canary, 4}, {PalmKind::fan, 3}};
  f.library = "sftrees";
  f.forms = {{"plane", {{"sf_plane", 3}, {"sf_plane_pollard", 1}}}, {"evergreen", {{"sf_brisbane", 1}}}, {"laurel", {{"sf_laurel", 1}}}, {"ficus", {{"sf_ficus", 1}}},
    {"ficusGiant", {{"sf_ficus_giant", 1}}}, {"myrtle", {{"sf_myrtle", 1}}}, {"olive", {{"sf_olive", 1}}}, {"bottlebrush", {{"sf_bottlebrush", 1}}},
    {"plum", {{"sf_plum", 3}, {"sf_blossom", 1}}}, {"blossom", {{"sf_blossom", 1}}}, {"pear", {{"sf_pear", 1}}}, {"flowering", {{"sf_jacaranda", 2}, {"sf_plum", 1}}},
    {"deciduous", {{"maple", 2}, {"elm", 1}, {"ash", 1}}}, {"columnar", {{"poplar", 1}}}, {"weeping", {{"sf_mayten", 2}, {"sf_pepper", 1}}}, {"eucalyptus", {{"sf_gum", 1}}},
    {"pine", {{"sf_mpine", 3}, {"black_pine", 1}}}, {"cypress", {{"sf_cypress", 1}}}, {"oak", {{"oak", 1}}}, {"canary", {{"palm:canary", 1}}}, {"fan", {{"palm:fan", 1}}},
    {"queen", {{"palm:queen", 1}}}, {"spiky", {{"palm:spiky", 1}}}, {"windmill", {{"palm:windmill", 1}}}, {"treefern", {{"palm:treefern", 1}}}};
  f.formModels = {{"oak", 4}, {"cypress", 6}, {"pine", 6}, {"eucalyptus", 4}, {"plane", 5}, {"laurel", 4}, {"evergreen", 4}, {"ficus", 4}, {"ficusGiant", 3}, {"deciduous", 4},
                  {"plum", 4}, {"canary", 4}, {"fan", 3}, {"queen", 3}, {"spiky", 3}, {"treefern", 3}};
  const Projection p = proj;
  f.formAt = [p](double x, double z) {  // SEEN: three Monterey cypresses at Pier 27
    const LatLon ll = p.toLatLon({x, z});
    static const double SEEN[3][2] = {{37.8044924, -122.4018024}, {37.8044405, -122.4017441}, {37.8045035, -122.4017011}};
    for (auto& s : SEEN) if (jsHypot({(ll.lat - s[0]) * 110574, (ll.lon - s[1]) * 87950}) < 3) return formCode("cypress");
    return 0;
  };
  f.palmChance = [p, seeds](double x, double z) {
    static const std::map<std::string, double> PALMS = {{"embarcadero", 0.85}, {"marina", 0.3}, {"wharf", 0.35}, {"fortmason", 0.25}, {"civic", 0.15}, {"soma", 0.1},
      {"rincon", 0.12}, {"hayes", 0.08}, {"western", 0.06}, {"yerbabuena", 0.12}, {"cowhollow", 0.12}, {"mission", 0.1}, {"potrero", 0.1}, {"dogpatch", 0.1}};
    const LatLon ll = p.toLatLon({x, z});
    const double COS = std::cos((37.79 * M_PI) / 180);
    const std::string* best = &(*seeds)[0].d; double bd = INFINITY;  // btype.ts:31 districtOf: the nearest seed's district
    for (const auto& s : *seeds) { const double d = (s.lat - ll.lat) * (s.lat - ll.lat) + ((s.lon - ll.lon) * COS) * ((s.lon - ll.lon) * COS); if (d < bd) { bd = d; best = &s.d; } }
    auto it = PALMS.find(*best);
    return it == PALMS.end() ? 0.03 : it->second;
  };
  return f;
}

// ---- the library index (public/trees/index.json, public/sftrees/index.json)
struct LibEntry { std::string species, file; double height = 0; std::optional<double> topBound; std::string season; double bytes = 0; int lib = 0; };
inline std::vector<LibEntry> readLibrary(const Json& index, int lib, bool summerOnly) {
  std::vector<LibEntry> out;
  for (const Json& t : index["trees"].a) {
    LibEntry e; e.species = t["species"].s; e.file = t["file"].s; e.height = t["height"].num(0); e.season = t["season"].type == Json::Str ? t["season"].s : ""; e.bytes = t["bytes"].num(0); e.lib = lib;
    if (t["bounds"].has("top")) e.topBound = t["bounds"]["top"].n;
    if (summerOnly && !e.season.empty() && e.season != "summer") continue;  // vegetation.ts:307
    out.push_back(e);
  }
  return out;
}

// ---- vegetation.ts models
struct Model {
  std::string key;               // identity: `lib:file:park` for a tree, `palm:kind:i` for a palm
  bool park = false, palm = false;
  double top = 12;
  std::optional<double> farTop;  // collapseFarTiers: the top of the model its LOD2 was borrowed from
  std::string part[3];           // ids of the LOD0 / LOD1 / LOD2 mesh groups (the renderer's)
  std::string file; double bytes = 0;  // tree models: GLB file + size (for the mobile budget)
  PalmKind kind = PalmKind::canary; uint32_t seed = 0;
};
inline std::string treePart(const std::string& file, int lod) { return "f:" + file + ":LOD" + std::to_string(lod) + "_primitive0"; }

constexpr double NEAR_LOD = 90, FAR_CROWN = 350, CLEAR_MAX_HEIGHT = 30;
constexpr int MAX_FULL = 50, MAX_LIGHT = 300;
constexpr bool COLLAPSE_MID = false;

struct Seated { std::vector<float> mats; std::vector<int> model; };
struct Clearing { std::vector<P2> ring; double x0, x1, z0, z1, reach; };
using Terrain = std::function<double(double, double)>;

// Matrix.Compose(scale(s,s,s), RotationAxis(Up, spin), t) written into a Float32Array (math.vector.pure.js ComposeToRef): doubles, narrowed per element
inline void composeY(double sx, double sy, double sz, double spin, double tx, double ty, double tz, float* m) {
  const double w = std::cos(spin / 2), sbl = std::sin(spin / 2) / jsHypot({0, 1, 0}), x = 0 * sbl, y = 1 * sbl, z = 0 * sbl;
  const double x2 = x + x, y2 = y + y, z2 = z + z, xx = x * x2, xy = x * y2, xz = x * z2, yy = y * y2, yz = y * z2, zz = z * z2, wx = w * x2, wy = w * y2, wz = w * z2;
  m[0] = (float)((1 - (yy + zz)) * sx); m[1] = (float)((xy + wz) * sx); m[2] = (float)((xz - wy) * sx); m[3] = 0;
  m[4] = (float)((xy - wz) * sy); m[5] = (float)((1 - (xx + zz)) * sy); m[6] = (float)((yz + wx) * sy); m[7] = 0;
  m[8] = (float)((xz + wy) * sz); m[9] = (float)((yz - wx) * sz); m[10] = (float)((1 - (xx + yy)) * sz); m[11] = 0;
  m[12] = (float)tx; m[13] = (float)ty; m[14] = (float)tz; m[15] = 1;
}

struct LodOut {
  std::vector<std::string> order;                       // part ids in first-use order
  std::map<std::string, std::vector<float>> buckets;    // part id -> matrices, 16 floats each, in draw order
};

class Vegetation {
 public:
  Flora flora; double thickness = 3; bool farCrowns = false; bool merge = true;
  std::vector<Model> models;
  std::vector<std::pair<int, std::vector<int>>> formPools;  // form code -> model indices, insertion-ordered (vegetation.ts formPools)
  std::vector<int> districtPalms;
  std::vector<std::pair<std::string, std::vector<Planting>>> byTile;  // insertion-ordered
  std::vector<Clearing> clearings;
  Terrain heightAt;

  // vegetation.ts:298 load(): the pools. `libs` = [trees index, region library index]; a model never loaded (a GLB that failed) is not modelled.
  void load(const std::vector<LibEntry>& index) {
    std::vector<Model> reg; std::map<std::string, int> byKey;
    auto intern = [&](Model m) { auto it = byKey.find(m.key); if (it != byKey.end()) return it->second; reg.push_back(m); byKey[m.key] = (int)reg.size() - 1; return (int)reg.size() - 1; };
    auto palmOf = [&](PalmKind k, int i) {
      Model m; m.key = std::string("palm:") + palms::palmKindName(k) + ":" + std::to_string(i); m.palm = true; m.kind = k; m.seed = palms::palmSeed(k, i);
      const std::string b = std::string("palm:") + palms::palmKindName(k) + ":" + std::to_string(m.seed) + ":";
      for (int l = 0; l < 3; l++) m.part[l] = b + std::to_string(l) + ":trunk";
      m.top = palms::palm(k, m.seed, 2).top;  // palmModel: `top` of the last LOD built
      return intern(m);
    };
    auto pick = [&](const Spec& spec, int n) {  // vegetation.ts:313
      std::vector<const LibEntry*> out; double total = 0;
      for (auto& s : spec) total += s.second;
      for (auto& [species, weight] : spec) {
        std::vector<const LibEntry*> of;
        for (const LibEntry& t : index) if (t.species == species) of.push_back(&t);
        const int want = (int)jsMax(1, jsRound((weight / total) * n));
        for (int i = 0; i < want && i < (int)of.size(); i++) out.push_back(of[(i * 7) % of.size()]);
      }
      return out;
    };
    auto treeOf = [&](const LibEntry& e, bool park) {
      Model m; m.key = std::to_string(e.lib) + ":" + e.file + ":" + (park ? "1" : "0"); m.park = park; m.file = e.file; m.bytes = e.bytes;
      m.top = e.topBound ? *e.topBound : (e.height != 0 ? e.height : 12);  // `entry.bounds?.top ?? entry.height ?? 12`
      for (int l = 0; l < 3; l++) m.part[l] = treePart(e.file, l);
      return intern(m);
    };
    std::vector<int> dp;
    for (auto& pd : flora.palms) for (int i = 0; i < pd.models; i++) dp.push_back(palmOf(pd.kind, i));
    std::vector<int> sp;
    for (const LibEntry* e : pick(flora.street, 5)) sp.push_back(treeOf(*e, false));
    for (const LibEntry* e : pick(flora.park, 5)) sp.push_back(treeOf(*e, true));
    std::vector<std::pair<int, std::vector<int>>> pools;
    for (auto& [form, spec] : flora.forms) {
      auto fm = flora.formModels.find(form);
      const int n = fm != flora.formModels.end() ? fm->second : 3;
      std::vector<int> pool; Spec trees; double all = 0;
      for (auto& s : spec) { all += s.second; if (s.first.rfind("palm:", 0) != 0) trees.push_back(s); }
      for (auto& [sp2, w] : spec) {
        if (sp2.rfind("palm:", 0) != 0) continue;
        const int want = (int)jsMax(1, jsRound((w / all) * n));
        PalmKind k; palms::palmKindFromName(sp2.substr(5), k);
        for (int i = 0; i < want; i++) pool.push_back(palmOf(k, i));
      }
      if (!trees.empty()) for (const LibEntry* e : pick(trees, n)) pool.push_back(treeOf(*e, false));
      pools.push_back({formCode(form), pool});
    }
    pools.erase(std::remove_if(pools.begin(), pools.end(), [](auto& p) { return p.second.empty(); }), pools.end());
    // `ordered`: the palms, the street and park picks, then each form's — a Set, so first appearance wins
    std::vector<int> ordered; std::map<int, int> remap;
    auto take = [&](int r) { if (!remap.count(r)) { remap[r] = (int)ordered.size(); ordered.push_back(r); } };
    for (int r : dp) take(r);
    for (int r : sp) take(r);
    for (auto& p : pools) for (int r : p.second) take(r);
    models.clear();
    for (int r : ordered) models.push_back(reg[r]);
    formPools.clear();
    for (auto& p : pools) { std::vector<int> v; for (int r : p.second) v.push_back(remap[r]); formPools.push_back({p.first, v}); }
    districtPalms.clear();
    for (int r : dp) districtPalms.push_back(remap[r]);
    if (merge) collapseFarTiers();
    byTile.clear();
  }

  // vegetation.ts:554 collapseFarTiers: a pool's LOD2 is its median-height model's, drawn at this tree's height (farTop)
  void collapseFarTiers() {
    std::vector<std::vector<int>> pools;
    std::set<int> inForms;
    for (auto& p : formPools) { pools.push_back(p.second); for (int i : p.second) inForms.insert(i); }
    std::vector<int> street, parkp;
    for (int i = 0; i < (int)models.size(); i++) if (!models[i].palm && !inForms.count(i)) (models[i].park ? parkp : street).push_back(i);
    pools.push_back(street); pools.push_back(parkp);
    for (auto& pool : pools) {
      std::vector<int> trees;
      for (int i : pool) if (!models[i].palm) trees.push_back(i);
      if (trees.size() < 2) continue;
      std::vector<int> sorted = trees;
      std::stable_sort(sorted.begin(), sorted.end(), [&](int a, int b) { return models[a].top < models[b].top; });
      const int rep = sorted[trees.size() / 2];
      const std::string farther = models[rep].part[2]; const double top = models[rep].top;
      for (int i : trees) { models[i].part[2] = farther; models[i].farTop = top; }
    }
  }

  // render/vegetation.ts:173 layer().build: unpack, thicken, clear
  void build(const std::string& key, const TileData& tile) {
    std::vector<Planting> ps = cleared(offPaths(thicken(unpackPlantings(tile.plantings, tile.plantingY ? &*tile.plantingY : nullptr), tile.edges, thickness), tile.edges));
    for (auto& kv : byTile) if (kv.first == key) { kv.second = ps; return; }
    byTile.push_back({key, ps});
  }

  // vegetation.ts:208 cleared: drop the plantings standing in (or, with reach, under the crown of) a clearing
  std::vector<Planting> cleared(const std::vector<Planting>& ps, const std::vector<Clearing>* only = nullptr) const {
    const std::vector<Clearing>& cl = only ? *only : clearings;
    if (cl.empty()) return ps;
    auto inside = [](const std::vector<P2>& r, double x, double z) {
      bool o = false;
      for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
        if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
      return o;
    };
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const Planting& p : ps) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
    std::vector<const Clearing*> near;
    for (const Clearing& c : cl)
      if (c.x1 >= x0 - 2 - c.reach * CLEAR_MAX_HEIGHT && c.x0 <= x1 + 2 + c.reach * CLEAR_MAX_HEIGHT && c.z1 >= z0 - 2 - c.reach * CLEAR_MAX_HEIGHT && c.z0 <= z1 + 2 + c.reach * CLEAR_MAX_HEIGHT) near.push_back(&c);
    if (near.empty()) return ps;
    auto edgeDist = [](const std::vector<P2>& r, double x, double z) {
      double m = INFINITY;
      for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
        const P2 &a = r[j], &b = r[i]; const double dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz;
        const double t = l2 > 0 ? jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / l2)) : 0;
        m = jsMin(m, jsHypot({x - a.x - t * dx, z - a.z - t * dz}));
      }
      return m;
    };
    std::vector<Planting> out;
    for (const Planting& p : ps) {
      bool gone = false;
      for (const Clearing* c : near) {
        const double r = c->reach * p.height;
        if (p.x < c->x0 - 2 - r || p.x > c->x1 + 2 + r || p.z < c->z0 - 2 - r || p.z > c->z1 + 2 + r) continue;
        if (inside(c->ring, p.x, p.z) || (r > 0 && edgeDist(c->ring, p.x, p.z) < r)) { gone = true; break; }
      }
      if (!gone) out.push_back(p);
    }
    return out;
  }
  // vegetation.ts:197 clear(ring, reach): a ring arriving after its tiles were planted
  void clear(const std::vector<P2>& ring, double reach = 0) {
    Clearing c{ring, INFINITY, -INFINITY, INFINITY, -INFINITY, reach};
    for (const P2& q : ring) { c.x0 = jsMin(c.x0, q.x); c.x1 = jsMax(c.x1, q.x); c.z0 = jsMin(c.z0, q.z); c.z1 = jsMax(c.z1, q.z); }
    clearings.push_back(c);
    std::vector<Clearing> one{c};
    for (auto& kv : byTile) kv.second = cleared(kv.second, &one);
  }

  // vegetation.ts:575 seat(ps): which model each tree stands on, and its 16-float world matrix
  Seated seat(const std::vector<Planting>& ps) const {
    std::set<int> inForms;
    for (auto& p : formPools) for (int i : p.second) inForms.insert(i);
    std::vector<int> street, parkland, all;
    for (int i = 0; i < (int)models.size(); i++) {
      all.push_back(i);
      if (!models[i].park && !models[i].palm && !inForms.count(i)) street.push_back(i);
      if (models[i].park) parkland.push_back(i);
    }
    auto poolOf = [&](int code) -> const std::vector<int>* { for (auto& p : formPools) if (p.first == code) return &p.second; return nullptr; };
    Seated out; out.mats.assign(ps.size() * 16, 0.f);
    for (size_t i = 0; i < ps.size(); i++) {
      const Planting& p = ps[i];
      const uint32_t h = plantHash(p.x, p.z);
      const int seen = p.form ? 0 : (flora.formAt ? flora.formAt(p.x, p.z) : 0);
      const std::vector<int>* own = p.form ? poolOf(p.form) : seen ? poolOf(seen) : nullptr;
      bool palmHere = false;
      if (!own && !districtPalms.empty() && flora.palmChance)
        palmHere = (double)((h >> 11) % 1000) / 1000 < flora.palmChance(p.x, p.z) * (p.park ? 0.5 : 1);
      const std::vector<int>& pool = own ? *own : palmHere ? districtPalms : (p.park && !parkland.empty()) ? parkland : !street.empty() ? street : all;
      const int mi = pool[h % pool.size()];
      const Model& m = models[mi];
      const double scale = m.palm ? (own ? jsMin(1.5, jsMax(0.25, p.height / m.top)) : 0.85 + (double)((h >> 5) % 100) / 330)
                                  : jsMin(2, jsMax(0.1, p.height / m.top));
      const double gy = p.y ? *p.y + 0.02 : 0.16 + (p.ground ? *p.ground : heightAt(p.x, p.z));
      composeY(scale, scale, scale, p.spin, p.x, gy, p.z, &out.mats[i * 16]);
      out.model.push_back(mi);
    }
    return out;
  }

  // vegetation.ts:620 plant(): the instance buckets for an eye at `focus` (none: everything at LOD0)
  LodOut plant(const std::optional<P2>& focus) const {
    std::vector<Seated> seats;
    for (auto& kv : byTile) seats.push_back(seat(kv.second));
    const bool crownMesh = farCrowns && std::any_of(models.begin(), models.end(), [](const Model& m) { return !m.palm; });  // MIRROR: makeCrown's leaf-material probe
    double nearR = NEAR_LOD, midR = 2.5 * NEAR_LOD;
    if (focus) {
      std::vector<double> near;
      for (auto& kv : byTile) for (const Planting& p : kv.second) { const double d = jsHypot({p.x - focus->x, p.z - focus->z}); if (d < midR) near.push_back(d); }
      if ((int)near.size() > MAX_FULL) {
        std::sort(near.begin(), near.end());
        nearR = jsMin(nearR, near[MAX_FULL]);
        if ((int)near.size() > MAX_LIGHT) midR = jsMin(midR, near[MAX_LIGHT]);
      }
    }
    LodOut out;
    auto push = [&](const std::string& id, const float* m) {
      auto it = out.buckets.find(id);
      if (it == out.buckets.end()) { out.order.push_back(id); it = out.buckets.emplace(id, std::vector<float>()).first; }
      it->second.insert(it->second.end(), m, m + 16);
    };
    std::vector<float> crowns;  // x, y, z, height
    size_t t = 0;
    for (auto& kv : byTile) {
      const Seated& seat = seats[t++];
      for (size_t i = 0; i < kv.second.size(); i++) {
        const Planting& p = kv.second[i];
        const Model& model = models[seat.model[i]];
        const double d = focus ? jsHypot({p.x - focus->x, p.z - focus->z}) : 0;
        const float* mat = &seat.mats[i * 16];
        if (farCrowns && crownMesh && d > FAR_CROWN && !model.palm) { crowns.insert(crowns.end(), {mat[12], mat[13], mat[14], (float)p.height}); continue; }
        const int tier = d < nearR ? 0 : d < midR ? 1 : 2;
        float m4[16]; std::copy(mat, mat + 16, m4);
        const bool borrowed = model.farTop && *model.farTop != model.top && (tier == 2 || (tier == 1 && COLLAPSE_MID));
        if (borrowed) { const double k = model.top / *model.farTop; for (int j = 0; j < 12; j++) if (j % 4 != 3) m4[j] = (float)((double)m4[j] * k); }
        push(model.part[tier], m4);
      }
    }
    if (!crowns.empty()) {  // vegetation.ts:693 the crown mesh's matrices: a mound of height 1 scaled by the tree's height
      const size_t n = crowns.size() / 4;
      for (size_t i = 0; i < n; i++) {
        float m[16] = {0};
        const float h = (float)crowns[i * 4 + 3];
        m[0] = h; m[5] = h; m[10] = h; m[15] = 1; m[12] = crowns[i * 4]; m[13] = crowns[i * 4 + 1]; m[14] = crowns[i * 4 + 2];
        push("trees:crown", m);
      }
    }
    return out;
  }
};

// vegetation.ts:114 makeCrown: the far tree, a mound of height 1 (R=3, S=6). The TS draws it with the far tree's leaf texture (alpha cut), whose
// ragged edge hides the six sides; the port's crown is a plain colour, so the same six sides read as a hexagon: CROWN_RINGS / CROWN_SEGS round it
// (veg_port.h passes them; VEG_CROWN_SEGS / VEG_CROWN_RINGS env). makeCrownMesh(3, 6) is the TS mesh exactly.
constexpr int CROWN_RINGS = 3, CROWN_SEGS = 6;  // TS R, S (an A/B at 4 x 12 showed no visible change from 500 m: the far look is the plain material, see above)
inline MeshBuilder makeCrownMesh(int R = CROWN_RINGS, int S = CROWN_SEGS) {
  MeshBuilder mb;
  for (int i = 0; i <= R; i++) {
    const double t = ((double)i / R) * M_PI;
    for (int j = 0; j <= S; j++) {
      const double a = ((double)j / S) * M_PI * 2, nx = std::sin(t) * std::cos(a), ny = std::cos(t), nz = std::sin(t) * std::sin(a);
      mb.positions.insert(mb.positions.end(), {nx * 0.36, 0.62 + ny * 0.38, nz * 0.36});
      mb.normals.insert(mb.normals.end(), {nx, ny, nz});
      mb.uvs.insert(mb.uvs.end(), {((double)j / S) * 2, ((double)i / R) * 1.5});
      mb.colors.insert(mb.colors.end(), {1, 1, 1, 1});
    }
  }
  for (int i = 0; i < R; i++) for (int j = 0; j < S; j++) {
    const uint32_t k = i * (S + 1) + j, b = k + 1, c = k + S + 1, d = c + 1;
    mb.indices.insert(mb.indices.end(), {k, d, b, k, c, d});
  }
  return mb;
}

}  // namespace veg
}  // namespace geo
