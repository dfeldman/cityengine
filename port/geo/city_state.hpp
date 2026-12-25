// city_state.hpp — BUILDSTEPS-MAP job J0: the City state and the ingest path buildSteps reads (src/render/city.ts constructor's ground wiring,
// ingest(), forget(), ready(), lightsIn(), the water/outline/track queries) + city/region.ts `region()` as a merged JSON.
// Golden: port/golden/city-state.mjs (a fresh TS City in the recorder page, ingested in index order) -> tests/city_state_test.cpp.
// Babylon-only parts (scene, materials, distantGround, groundOccluder, plog) are comments. Landmark covers (coverEdges, takeEdge, ...) and the
// layers' callbacks are TODOs for J10; names follow the TS. Includes city_data.hpp (read only) for splitLong / tileKeyStr / cityReadFile.
#pragma once
#include "kiosk_spots.hpp"
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <set>
#include <map>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include "beach_surf.hpp"
#include "city_data.hpp"
#include "garden_tiles.hpp"
#include "grade.hpp"
#include "jsnum.hpp"
#include "json.hpp"
#include "package.hpp"
#include "projection.hpp"
#include "terrain.hpp"
#include "terrain_tweaks.hpp"
#include "tile.hpp"
#include "wall_ground.hpp"
#include "step_walls.hpp"
#include "upper_ground.hpp"

namespace geo {

// ---- constants (city.ts:100,7329-7424; tiles.ts:25) ----
constexpr double CITY_TILE_M = 200;                // tiles.ts:25 TILE
TUNE(bool, GRADE_FORGETS, true);               // city.ts:100
#ifndef GEO_HAVE_BTP
#define GEO_HAVE_BTP
TUNE(double, BRIDGE_TREE_PAD, 4);              // city.ts:7329
#endif
TUNE(double, RIVER_LIFT, 0.2);                 // city.ts:7354
TUNE(double, RIVER_CLAMP, 0.3);                // city.ts:7356 (null: off)
TUNE(double, WATER_WALL_STEP, 4);              // city.ts:7358
TUNE(double, WT_WALL_FACE_RAISE, 0.6);         // city.ts:7364
TUNE(bool, FLUSH_FOOT_RAMPS, true);            // city.ts:7408
TUNE(double, FLUSH_FOOT_DH, 0.4);
TUNE(double, LID_FLUSH_PAD, 15); TUNE(double, LID_FLUSH_DH, 0.3);  // city.ts:7406
TUNE(bool, LID_FLUSH_RAMPS, true);
TUNE(double, WATER_WALL_LAND, 30);             // city.ts:7424
TUNE(double, POND, 8000); TUNE(double, POND_DROP, 0.3);     // package.ts:558-561
TUNE(double, WATER_JOIN_STEP, 2);              // package.ts:595

// ---- insertion-ordered containers (JS Map / Set) ----
template <class K, class V>
struct OMap {
  std::vector<std::pair<K, V>> items;
  std::unordered_map<K, size_t> idx;
  bool has(const K& k) const { return idx.count(k) > 0; }
  V* find(const K& k) { auto it = idx.find(k); return it == idx.end() ? nullptr : &items[it->second].second; }
  const V* find(const K& k) const { auto it = idx.find(k); return it == idx.end() ? nullptr : &items[it->second].second; }
  V& at(const K& k) { return *find(k); }
  V& getOrAdd(const K& k) { auto it = idx.find(k); if (it != idx.end()) return items[it->second].second; idx[k] = items.size(); items.emplace_back(k, V{}); return items.back().second; }
  void set(const K& k, V v) { getOrAdd(k) = std::move(v); }
  bool erase(const K& k) {
    auto it = idx.find(k);
    if (it == idx.end()) return false;
    items.erase(items.begin() + it->second);
    idx.clear();
    for (size_t i = 0; i < items.size(); i++) idx[items[i].first] = i;
    return true;
  }
  /** erase every key `drop` says (one pass; order of the rest kept) */
  template <class F> size_t eraseIf(F drop) {
    const size_t n0 = items.size();
    items.erase(std::remove_if(items.begin(), items.end(), [&](const std::pair<K, V>& kv) { return drop(kv.first); }), items.end());
    if (items.size() != n0) { idx.clear(); for (size_t i = 0; i < items.size(); i++) idx[items[i].first] = i; }
    return n0 - items.size();
  }
  size_t size() const { return items.size(); }
  auto begin() { return items.begin(); }
  auto end() { return items.end(); }
  auto begin() const { return items.begin(); }
  auto end() const { return items.end(); }
};
template <class K>
struct OSet {
  std::vector<K> items;
  std::unordered_set<K> seen;
  bool has(const K& k) const { return seen.count(k) > 0; }
  bool add(const K& k) { if (!seen.insert(k).second) return false; items.push_back(k); return true; }
  bool erase(const K& k) { if (!seen.erase(k)) return false; items.erase(std::find(items.begin(), items.end(), k)); return true; }
  template <class F> void eraseIf(F drop) { items.erase(std::remove_if(items.begin(), items.end(), [&](const K& k) { if (!drop(k)) return false; seen.erase(k); return true; }), items.end()); }
  size_t size() const { return items.size(); }
  auto begin() const { return items.begin(); }
  auto end() const { return items.end(); }
};

// ---- region.ts:269 region(id): the merged JSON, key order as the TS object literal (undefined keys are absent) ----
inline Json jsSpread(const Json* a, const Json* b) {  // {...a, ...b}
  Json out = Json::object();
  for (const Json* s : {a, b}) if (s && s->type == Json::Obj) for (auto& kv : s->o) out.set(kv.first, kv.second);
  return out;
}
inline Json regionMerged(const Json& all, const std::string& id) {
  const Json* base = all.find("default");
  const Json* own = id.empty() ? nullptr : all.find(id);
  Json r = Json::object();
  r.set("id", own ? id : std::string("default"));
  auto pick = [&](const char* k) -> const Json* {  // own?.k ?? base.k
    const Json* v = own ? own->find(k) : nullptr;
    if (v && !v->isNull()) return v;
    v = base ? base->find(k) : nullptr;
    return v;
  };
  auto scalar = [&](const char* k) { const Json* v = pick(k); if (v) r.set(k, *v); };
  auto spread = [&](const char* k) { r.set(k, jsSpread(base ? base->find(k) : nullptr, own ? own->find(k) : nullptr)); };
  spread("palettes"); spread("furniture");
  for (const char* k : {"crossings", "centreLine", "roadPaint", "hydrants", "hydrantPaint"}) scalar(k);
  spread("park");
  for (const char* k : {"signals", "streetWidth", "shopNames"}) scalar(k);
  spread("defaultLevels"); spread("roofscape");
  scalar("streetSigns");
  {  // own?.roadSigns !== undefined ? own.roadSigns : base.roadSigns
    const Json* v = own ? own->find("roadSigns") : nullptr;
    if (!v) v = base ? base->find("roadSigns") : nullptr;
    if (v) r.set("roadSigns", *v);
  }
  for (const char* k : {"awnings", "riverDrop", "riverLevel", "lowerQuays", "elevatedWalks", "footBridgeLayers", "ferryIslands", "pavedSquares", "courtSports",
                        "wharfAprons", "brickStreets", "timeZone", "lanternStreets", "stripedStreets", "atGrade", "straightDecks", "rideFootBridges", "bareViaducts",
                        "flatStreets", "levelGrounds", "surveyPins", "levelPlans", "deckZones", "bandExclude", "terrainTweaks", "retypeAreas", "modelWalks",
                        "touristStrips", "rainbowCrossings", "rainbowStairs", "units", "streetPaint", "streetWidths", "shopDistricts", "stairways"}) scalar(k);
  spread("pointFurniture"); spread("landmarkPlate");
  for (const char* k : {"elevatedRailColour", "viaduct", "viaductStations"}) scalar(k);
  {  // levelInference: {...base, ...own, types: {...base.types, ...own.types}}
    const Json* bl = base ? base->find("levelInference") : nullptr;
    const Json* ol = own ? own->find("levelInference") : nullptr;
    Json li = jsSpread(bl, ol);
    li.set("types", jsSpread(bl ? bl->find("types") : nullptr, ol ? ol->find("types") : nullptr));
    r.set("levelInference", li);
  }
  return r;
}

// ---- model-walks.ts:18 modelLevelAt ----
inline std::function<std::optional<double>(double, double)> modelLevelAt(const Json& specs, const Projection& proj) {
  if (specs.type != Json::Arr || specs.a.empty()) return nullptr;
  struct M { const Json* m; Point c; double cs, sn, lift; };
  auto ms = std::make_shared<std::vector<M>>();
  for (const Json& m : specs.a) {
    const double r = (m["rotateDeg"].n * JS_PI) / 180;
    ms->push_back({&m, proj.toLocal({m["at"][0].n, m["at"][1].n}), std::cos(r), std::sin(r), m["lift"].type == Json::Num ? m["lift"].n : 0.06});
  }
  auto keep = std::make_shared<Json>(specs);  // the M's point into this copy
  for (size_t i = 0; i < ms->size(); i++) (*ms)[i].m = &keep->a[i];
  return [ms, keep](double x, double z) -> std::optional<double> {
    for (const M& q : *ms) {
      const double dx = x - q.c.x, dz = z - q.c.z, lx = dx * q.cs - dz * q.sn, lz = dx * q.sn + dz * q.cs;
      for (const Json& L : (*q.m)["levels"].a) {
        const double x0 = L[0].n, x1 = L[1].n, z0 = L[2].n, z1 = L[3].n, ya = L[4].n, yb = L[5].n;
        const bool alongX = L.size() > 6 && L[6].type == Json::Num && L[6].n != 0;
        if (lx < x0 || lx > x1 || lz < z0 || lz > z1) continue;
        const double t = alongX ? (lx - x0) / jsOr1(x1 - x0) : (lz - z0) / jsOr1(z1 - z0);
        return (*q.m)["baseY"].n + ya + (yb - ya) * t + q.lift;
      }
    }
    return std::nullopt;
  };
}

// ---- small geometry (bridge-structures.ts:353,484; bridge-axis.ts:4,77; city.ts:7333; tiles.ts:188) ----
inline bool insideEO(const std::vector<XZ>& r, double x, double z) {  // bridge-structures.ts:353 inside
  bool o = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
  return o;
}
inline bool inOutline(const std::vector<XZ>& ring, double x, double z, double pad = 1) {  // bridge-structures.ts:484
  if (insideEO(ring, x, z)) return true;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const XZ a = ring[j], b = ring[i];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double t = std::max(0.0, std::min(1.0, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1(dx * dx + dz * dz)));
    if (jsHypot({a.x + dx * t - x, a.z + dz * t - z}) < pad) return true;
  }
  return false;
}
struct Axis { XZ o; double ux, uz, L, half; };
inline std::optional<Axis> axisOf(const std::vector<XZ>& ring) {  // bridge-axis.ts:4
  if (ring.size() < 3) return std::nullopt;
  std::vector<XZ> pts(ring);
  std::stable_sort(pts.begin(), pts.end(), [](const XZ& a, const XZ& b) { const double d = a.x - b.x; return (d != 0 ? d : a.z - b.z) < 0; });
  auto cross = [](const XZ& o, const XZ& a, const XZ& b) { return (a.x - o.x) * (b.z - o.z) - (a.z - o.z) * (b.x - o.x); };
  std::vector<XZ> lo, hi;
  for (const XZ& p : pts) { while (lo.size() >= 2 && cross(lo[lo.size() - 2], lo[lo.size() - 1], p) <= 0) lo.pop_back(); lo.push_back(p); }
  for (int i = (int)pts.size() - 1; i >= 0; i--) { const XZ& p = pts[i]; while (hi.size() >= 2 && cross(hi[hi.size() - 2], hi[hi.size() - 1], p) <= 0) hi.pop_back(); hi.push_back(p); }
  std::vector<XZ> hull(lo.begin(), lo.end() - 1);
  hull.insert(hull.end(), hi.begin(), hi.end() - 1);
  bool have = false;
  double bArea = 0, bux = 0, buz = 0, bs0 = 0, bs1 = 0, bo0 = 0, bo1 = 0;
  for (size_t i = 0; i < hull.size(); i++) {
    const XZ a = hull[i], b = hull[(i + 1) % hull.size()];
    const double l = jsHypot({b.x - a.x, b.z - a.z});
    if (l < 1e-6) continue;
    const double ux = (b.x - a.x) / l, uz = (b.z - a.z) / l;
    double s0 = INFINITY, s1 = -INFINITY, o0 = INFINITY, o1 = -INFINITY;
    for (const XZ& p : hull) {
      const double s = p.x * ux + p.z * uz, o = p.x * -uz + p.z * ux;
      s0 = std::min(s0, s); s1 = std::max(s1, s); o0 = std::min(o0, o); o1 = std::max(o1, o);
    }
    const double area = (s1 - s0) * (o1 - o0);
    if (!have || area < bArea) { have = true; bArea = area; bux = ux; buz = uz; bs0 = s0; bs1 = s1; bo0 = o0; bo1 = o1; }
  }
  if (!have) return std::nullopt;
  double ux = bux, uz = buz, s0 = bs0, s1 = bs1, o0 = bo0, o1 = bo1;
  if (o1 - o0 > s1 - s0) {
    const double nux = -uz, nuz = ux;
    const double a = o0, b = o1, c = -s1, d = -s0;
    s0 = a; s1 = b; o0 = c; o1 = d;
    ux = nux; uz = nuz;
  }
  const double om = (o0 + o1) / 2;
  return Axis{{ux * s0 + -uz * om, uz * s0 + ux * om}, ux, uz, s1 - s0, (o1 - o0) / 2};
}
inline bool straightOutline(const std::vector<XZ>& ring) {  // bridge-axis.ts:77
  const auto ax = axisOf(ring);
  if (!ax || ax->L <= 0 || ax->half <= 0) return false;
  double a = 0;
  for (size_t i = 0; i < ring.size(); i++) { const XZ p = ring[i], q = ring[(i + 1) % ring.size()]; a += p.x * q.z - q.x * p.z; }
  return std::fabs(a / 2) / (ax->L * 2 * ax->half) >= 0.45;
}
inline std::vector<XZ> padRing(const std::vector<XZ>& r, double pad) {  // city.ts:7333
  const size_t n = r.size();
  if (n < 3) return r;
  double a2 = 0;
  for (size_t i = 0; i < n; i++) { const XZ p = r[i], q = r[(i + 1) % n]; a2 += p.x * q.z - q.x * p.z; }
  const double sgn = a2 > 0 ? 1 : -1;
  std::vector<XZ> out;
  for (size_t i = 0; i < n; i++) {
    const XZ p = r[i], pr = r[(i + n - 1) % n], nx = r[(i + 1) % n];
    auto nrm = [&](double dx, double dz) { const double l = jsOr1(jsHypot({dx, dz})); return XZ{sgn * dz / l, -sgn * dx / l}; };
    const XZ n1 = nrm(p.x - pr.x, p.z - pr.z), n2 = nrm(nx.x - p.x, nx.z - p.z);
    double bx = n1.x + n2.x, bz = n1.z + n2.z;
    const double bl = jsOr1(jsHypot({bx, bz}));
    bx /= bl; bz /= bl;
    const double k = std::min(3.0, 1 / std::max(0.2, bx * n1.x + bz * n1.z));
    out.push_back({p.x + bx * pad * k, p.z + bz * pad * k});
  }
  return out;
}
inline bool freewayKind(const PackedEdge& e) {  // bridge-structures.ts:513 (FREEWAY_KINDS, and not /^Pont\b/)
  static const std::set<std::string> K{"motorway", "motorway_link", "trunk", "trunk_link", "busway"};
  if (!K.count(e.kind)) return false;
  const std::string n = e.name ? *e.name : "";
  if (n.compare(0, 4, "Pont") == 0 && (n.size() == 4 || !(std::isalnum((unsigned char)n[4]) || n[4] == '_'))) return false;
  return true;
}
inline bool steeperThanWall(const PackedEdge& e) {  // package.ts:549
  if (!e.heights || e.kind == "steps") return false;
  for (size_t i = 1; i < e.heights->size(); i++) {
    const double run = jsHypot({e.points[i * 2] - e.points[i * 2 - 2], e.points[i * 2 + 1] - e.points[i * 2 - 1]});
    if (std::fabs((*e.heights)[i] - (*e.heights)[i - 1]) > std::max(1.5, run)) return true;
  }
  return false;
}
inline bool isRaised(const PackedEdge& e) { return e.bridge || e.ramp; }  // package.ts:521

// ---- package.ts water: waterLevels (600), watermask.ts waterLookup (130) ----
struct WaterBody { Flat ring; std::vector<Flat> holes; std::optional<double> level; bool river = false, sea = false; };
inline double ringArea(const Flat& r) {  // package.ts:562
  double a = 0;
  for (size_t i = 0; i < r.size(); i += 2) { const size_t j = (i + 2) % r.size(); a += r[i] * r[j + 1] - r[j] * r[i + 1]; }
  return std::fabs(a / 2);
}
inline std::vector<double> waterLevels(const std::vector<WaterBody>& water, const std::function<double(double, double)>& heightAt, double drop, std::optional<double> seaLevel = std::nullopt) {
  std::vector<double> own;
  for (const auto& a : water) {
    double lv = INFINITY;
    for (size_t i = 0; i < a.ring.size(); i += 2) lv = jsMin(lv, heightAt(a.ring[i], a.ring[i + 1]));
    own.push_back(lv);
  }
  std::vector<int> parent(water.size());
  for (size_t i = 0; i < parent.size(); i++) parent[i] = (int)i;
  std::function<int(int)> find = [&](int i) { return parent[i] == i ? i : (parent[i] = find(parent[i])); };
  const double CELL = 3;
  auto joins = [&](int a, int b) { return water[a].level || water[b].level || water[a].sea || water[b].sea || std::fabs(own[a] - own[b]) < WATER_JOIN_STEP; };
  std::map<std::pair<long long, long long>, std::vector<int>> grid;
  for (size_t k = 0; k < water.size(); k++) {
    const Flat& ring = water[k].ring;
    for (size_t i = 0; i < ring.size(); i += 2) {
      const long long gx = (long long)std::floor(ring[i] / CELL), gz = (long long)std::floor(ring[i + 1] / CELL);
      for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) {
        auto it = grid.find({gx + dx, gz + dz});
        if (it == grid.end()) continue;
        for (int o : it->second) if (o != (int)k && joins(o, (int)k)) parent[find(o)] = find((int)k);
      }
      auto& list = grid[{gx, gz}];
      if (std::find(list.begin(), list.end(), (int)k) == list.end()) list.push_back((int)k);
    }
  }
  std::map<int, double> low, size;
  for (size_t k = 0; k < own.size(); k++) { const int r = find((int)k); auto it = low.find(r); low[r] = it == low.end() ? jsMin(INFINITY, own[k]) : jsMin(it->second, own[k]); }
  for (size_t k = 0; k < water.size(); k++) { const int r = find((int)k); size[r] += ringArea(water[k].ring); }
  bool riverKnown = false;
  for (const auto& a : water) if (a.level) riverKnown = true;
  for (auto& kv : low) kv.second = kv.second - (riverKnown || size[kv.first] < POND ? jsMin(drop, POND_DROP) : drop);
  for (size_t k = 0; k < water.size(); k++) if (water[k].level) low[find((int)k)] = *water[k].level;
  std::set<int> salt;
  if (seaLevel) for (size_t k = 0; k < water.size(); k++) if (water[k].sea) salt.insert(find((int)k));
  std::vector<double> out;
  for (size_t k = 0; k < own.size(); k++) out.push_back(salt.count(find((int)k)) ? *seaLevel : low[find((int)k)]);
  return out;
}
// watermask.ts:130 — the lowest level among the bodies holding (x, z), or nullopt (the cell index is only a broad phase; same answers)
struct WetBody { std::vector<XZ> ring; std::vector<std::vector<XZ>> holes; double x0, x1, z0, z1, level; };
/** insideEO, asked often of a long ring: the edges filed by the bands of z they cross, so a point meets only those of its own band. The same answer to the bit. */
struct BandRing {
  std::vector<XZ> r; std::vector<std::vector<uint32_t>> bands; double z0 = 0, k = 0;
  explicit BandRing(std::vector<XZ> ring) : r(std::move(ring)) {
    constexpr size_t EDGES_A_BAND = 2, BANDS_MAX = 4096; if (r.size() < 24) return;
    double a = r[0].z, b = a; for (const XZ& p : r) { a = std::min(a, p.z); b = std::max(b, p.z); } if (!(b > a)) return;
    bands.resize(std::min(BANDS_MAX, r.size() / EDGES_A_BAND)); z0 = a; k = (double)bands.size() / (b - a);
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) for (size_t q = band(std::min(r[i].z, r[j].z)), e = band(std::max(r[i].z, r[j].z)); q <= e; q++) bands[q].push_back((uint32_t)i);
  }
  size_t band(double z) const { return (size_t)std::min(std::max((z - z0) * k, 0.0), (double)bands.size() - 1); }
  bool inside(double x, double z) const {
    if (bands.empty()) return !r.empty() && insideEO(r, x, z); bool o = false;
    for (const uint32_t i : bands[band(z)]) { const XZ &a = r[i], &b = r[i ? i - 1 : r.size() - 1]; if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) o = !o; }
    return o;
  }
};
inline std::function<std::optional<double>(double, double)> waterLookup(std::vector<WetBody> bodies) {
  struct Banded { BandRing ring; std::vector<BandRing> holes; double x0, x1, z0, z1, level; };
  auto B = std::make_shared<std::vector<Banded>>();
  for (WetBody& w : bodies) { std::vector<BandRing> hs; for (auto& h : w.holes) hs.emplace_back(std::move(h)); B->push_back({BandRing(std::move(w.ring)), std::move(hs), w.x0, w.x1, w.z0, w.z1, w.level}); }
  return [B](double x, double z) -> std::optional<double> {
    std::optional<double> lv;
    for (const Banded& w : *B) {
      if (x < w.x0 || x > w.x1 || z < w.z0 || z > w.z1) continue;
      if (!w.ring.inside(x, z)) continue;
      bool holed = false;
      for (const BandRing& h : w.holes) if (h.inside(x, z)) { holed = true; break; }
      if (!holed) lv = !lv || w.level < *lv ? std::optional<double>(w.level) : lv;
    }
    return lv;
  };
}

// ---- the junctions and outlines City.ingest files (city.ts:2085-2430) ----
struct Arm { double ux = 0, uz = 0, half = 0; bool foot = false; std::string surface; bool raised = false; double edgeId = 0;  bool arrives = true; };  // arrives (port-only): traffic comes in along it (signal_heads.hpp)
struct Junction { XZ at{}; double radius = 0, walk = 0; int edges = 0; std::vector<Arm> arms; bool park = false; };
struct Outline { std::vector<XZ> ring; double x0 = 0, x1 = 0, z0 = 0, z1 = 0; std::optional<double> lid; };
struct BentOutline { std::vector<XZ> ring; double x0 = 0, x1 = 0, z0 = 0, z1 = 0; bool tracks = false; };
struct LidSeg { double ax, az, bx, bz, ha, hb; };
// city.ts:2279 lidList entry; segs/surface/grown are filled by city_ground.hpp lidLevel / liftOnLids
struct LidOutline { double id = 0; std::vector<XZ> ring; double x0 = 0, x1 = 0, z0 = 0, z1 = 0, y = 0; std::vector<LidSeg> segs; std::optional<std::string> surface; std::vector<XZ> grown; bool grownSet = false; };
struct TramSeg { double ax, az, bx, bz; bool cable; };
struct TrackSeg { double ax, az, bx, bz; };
struct AreaIn : TileArea { std::optional<std::array<double, 3>> tint; };  // city.ts:2545 areasIn (+ retypeAreas' tint)
struct Retype { std::string from, to; std::optional<std::array<double, 3>> tint; std::vector<double> ring; };

inline std::vector<std::string> splitKey(const std::string& k) {
  std::vector<std::string> out;
  size_t p = 0;
  while (true) { size_t q = k.find(',', p); out.push_back(k.substr(p, q == std::string::npos ? std::string::npos : q - p)); if (q == std::string::npos) break; p = q + 1; }
  return out;
}
inline std::pair<double, double> keyTile(const std::string& k) { const auto s = splitKey(k); return {std::stod(s[0]), std::stod(s[1])}; }

class City {
 public:
  static constexpr double TILE = CITY_TILE_M;
  std::string repoRoot;
  Json index, regions, region;  // region = regionMerged (region.ts)
  std::string regionId;
  std::optional<Projection> proj;                     // pkg.origin
  PackedTerrain pt;
  std::unique_ptr<Terrain> terrain;
  StreetGrade grade;
  std::vector<QuayWall> quayWalls;
  /** (port) the unmapped walls of each tile held (step_walls.hpp), and the ground read beside them */
  std::map<std::string, std::vector<QuayWall>> stepWalls; std::unique_ptr<WallGround> stepGround;
  void fileStepWalls(const std::string& k, std::vector<QuayWall> w) {
    if (!WG_ON) return; const auto it = stepWalls.find(k); if (w.empty() && it == stepWalls.end()) return;
    if (w.empty()) stepWalls.erase(it); else stepWalls[k] = std::move(w);
    std::vector<QuayWall> all; for (auto& q : stepWalls) all.insert(all.end(), q.second.begin(), q.second.end());
    auto g = std::make_unique<WallGround>(all); wallGround->more = all.empty() ? nullptr : g.get(); stepGround = std::move(g); terrain->invalidateHeights();
  }
  std::unique_ptr<WallGround> wallGround, waterWalls;
  std::vector<WaterBody> water;                       // pkg.water = wholeWater(pkg)
  std::set<std::string> off;                          // omit(): sections to leave out ('grade' is read here)
  std::vector<Retype> retypes;                        // city.ts:2753
  std::map<double, std::map<std::array<double, 3>, std::shared_ptr<void>>> bayCache;   // (the port keeps each piece's own: BAYS_BY_PIECE)   // city.ts:2155 bayCache, keyed by edge id: SHARED by every piece of a split way, across tiles (type-erased: city_roads.hpp)
  // city.ts:2138,2278: what the game / landmarks set (empty on a fresh City, as in the tile-section golden)
  struct PavedGround { std::vector<XZ> ring; double x0 = 0, x1 = 0, z0 = 0, z1 = 0; };
  std::vector<PavedGround> pavedGrounds;
  struct DryZone { std::vector<double> ring; double bbox[4] = {0, 0, 0, 0}; };
  std::vector<DryZone> dryZones;
  // city.ts:3377 gardenTiles(): the package's formal garden, filed by tile (null when the bake has none)
  GardenTiles* gardenTiles() {
    if (!gardenFiled && index["legacy"]["garden"].type == Json::Obj) gardenFiled.reset(new GardenTiles(index["legacy"]["garden"], TILE, proj ? &*proj : nullptr));
    return gardenFiled.get();
  }
  std::unique_ptr<GardenTiles> gardenFiled;
  // set by the game (city.ts:2272-2278), empty on a fresh City: Region `stripedStreets` / `rainbowCrossings`, in local metres
  struct StripedStretch { std::string street; XZ a, b; double cobbles = 0; };
  std::vector<StripedStretch> stripedStretches;
  struct RainbowSpot { double x, z, radius; };
  std::vector<RainbowSpot> rainbowSpots;
  // city.ts:3440 overWater's rings (made on first asking)
  struct WaterRingBox { std::vector<XZ> ring; std::vector<std::vector<XZ>> holes; double x0, x1, z0, z1; };
  std::vector<WaterRingBox> waterRings;
  bool waterRingsSet = false;

  // ingest state (city.ts:2085-2440, 2610-2640)
  OMap<std::string, std::vector<PackedEdge>> edgesIn;
  std::map<double, PackedEdge> boresSeen;   // the tunnels in tubes (tunnels.hpp), not among the surface streets above: their mouths are holes in the ground (bore_cut.hpp)
  OMap<std::string, std::vector<XZ>> shopsIn;
  OMap<std::string, std::vector<PackedFurniture>> pointsIn;
  OMap<std::string, std::vector<double>> plantingsIn;
  OSet<double> raisedIds, edgeSeen, railSeen;
  OMap<double, Outline> outlines;
  OMap<double, BentOutline> bentOutlines;
  std::vector<LidOutline> lidList;
  OMap<double, std::vector<XZ>> railLeaps;
  OMap<double, double> deckWalk;            // city.ts:2467 (filled by coverEdges: landmark covers, J10)
  OSet<double> coveredDecks;               // city.ts:2127
  // landmark-cover hooks (covers.hpp Covers wires them; empty on a fresh City = no landmarks, as in the tile-section golden)
  std::function<bool(double, double)> inCover;                           // city.ts:3245
  std::function<std::vector<PackedEdge>(const PackedEdge&)> outsideCovers; // city.ts:3190
  std::function<void(const std::string&)> coverEdges;                     // city.ts:3250
  std::function<bool(double)> coversOutline;                              // city.ts:3127 (bridge-structures.ts `covered`)
  std::vector<XZ> viaductStations;         // city.ts:2143: set by the game (game.ts:671); empty on a fresh City, as in the golden
  OMap<std::string, std::vector<TrackSeg>> tracksIn;
  OMap<std::string, std::vector<TramSeg>> tramsIn;
  OMap<std::string, std::vector<PackedRail>> railsIn;
  OMap<std::string, std::vector<PackedBuilding>> buildingsIn;
  OMap<std::string, std::vector<PackedCourt>> courtsIn;
  OMap<std::string, std::vector<AreaIn>> areasIn;
  OMap<double, Junction> nodes;
  OMap<std::string, std::vector<double>> nodesIn;
  OMap<std::string, std::vector<PackedFurniture>> signalGrid;
  OSet<std::string> ingested, light;
  OMap<std::string, std::vector<double>> gradeIn;
  OMap<double, int> gradeRefs;
  OSet<double> lit;                                   // city.ts:3027 (written by buildSteps)
  // STREAMING FORGETS STREETS TOO (port, beyond city.ts: the TS City keeps every street it ever ingested, MAP-MEMORY.md "still growing"). With
  // `streetsForget` on, each tile's streets, rail decks, bridge outlines and point furniture are counted per tile, and forgetDeep(k) takes out the ones no other
  // ingested tile carries; the tile is then not ingested at all (not `light`), so its return takes the whole ingest path again. Off: the TS behaviour (goldens).
  bool streetsForget = false;
  struct TileOwn { std::vector<double> edges, rails, bridges; std::vector<std::pair<std::string, PackedFurniture>> points; std::vector<std::pair<std::string, XZ>> shops; std::vector<PackedFurniture> signals; };
  std::unordered_map<std::string, TileOwn> own;
  std::unordered_map<double, int> edgeRefs, railRefs, bridgeRefs;
  std::unordered_map<double, std::vector<std::string>> edgeBuckets, railBuckets;  // where each street's pieces / rail deck went
  std::unordered_map<double, std::vector<double>> edgeNodes;                     // the junctions its pieces' ends made or joined
  OSet<std::string> litTiles;
  std::function<bool(const std::string&)> exists;    // city.ts:2979
  std::function<void(const std::vector<XZ>&)> onBridgeOutline;  // city.ts:2370 (eachBridgeOutline)

  // `v3dir`: the bake's v3/ directory ("public/cities/<id>/v3/"), for the coarse ground's sidecar terrain.bin (tilestore.ts:17 readTerrainBin)
  City(const Json& index_, const Json& regions_, const std::string& v3dir = "") : index(index_), regions(regions_) {
    // adapt.ts:32 adaptIndex: the sea's surface in the code frame, sea = -datumMsl (the bake writes datumMsl only for a city with a sea)
    if (index["sea"].type != Json::Num && index["datumMsl"].type == Json::Num) { Json s; s.type = Json::Num; s.n = -index["datumMsl"].n; index.o.emplace_back("sea", std::move(s)); }
    regionId = index["region"].type == Json::Str ? index["region"].s : "";
    region = regionMerged(regions, regionId);
    if (index["origin"].type == Json::Obj) proj = Projection({index["origin"]["lat"].n, index["origin"]["lon"].n});
    for (const Json& a : index["legacy"]["water"].a) {  // adaptIndex: water = legacy.water
      WaterBody w; for (const Json& v : a["ring"].a) w.ring.push_back(v.n);
      for (const Json& h : a["holes"].a) { Flat f; for (const Json& v : h.a) f.push_back(v.n); w.holes.push_back(f); }
      if (a["level"].type == Json::Num) w.level = a["level"].n;
      w.river = a["river"].type == Json::Bool && a["river"].b; w.sea = a["sea"].type == Json::Bool && a["sea"].b;
      water.push_back(std::move(w));
    }
    bool hasT = false;
    if (index["terrain"].type == Json::Obj) {
      const Json& g = index["terrain"];
      pt.x0 = g["x0"].n; pt.z0 = g["z0"].n; pt.step = g["step"].n; pt.cols = g["cols"].n; pt.rows = g["rows"].n;
      for (const Json& h : g["heights"].a) pt.heights.push_back((float)h.n);
      if (pt.heights.empty() && g["bin"].type == Json::Str && !v3dir.empty()) {  // Int16 LE decimetres -> Float32 metres
        const std::string b = cityReadFile(v3dir + g["bin"].s);
        const size_t n = b.size() / 2;
        if (n == (size_t)(pt.cols * pt.rows)) for (size_t i = 0; i < n; i++) pt.heights.push_back((float)((int16_t)(uint8_t(b[2 * i]) | (uint8_t(b[2 * i + 1]) << 8)) / 10.0));
      }
      hasT = true;
    }
    // city.ts:2559 (Babylon: groundLayerMaterial, setPavementStyle — nothing to port)
    terrain.reset(new Terrain(hasT ? &pt : nullptr, TILE));
    terrain->setGrade([this](double x, double z) -> std::optional<double> { return off.count("grade") ? std::nullopt : gradeAt(x, z); });
    terrain->grass = [this](double x, double z, double raw) { return off.count("grade") ? raw : grade.grassAt(x, z, raw); };
    terrain->setOpen([this](double x, double z, double raw) { return off.count("grade") ? raw : grade.openAt(x, z, raw); });
    terrain->setCut([this](double x, double z) -> std::optional<double> { return off.count("grade") ? std::nullopt : grade.cutAt(x, z); });
    if (squares::ON) {      // (port) square_smooth.hpp
      auto f = std::make_unique<squares::Field>(); Terrain* t = terrain.get(); f->paved = [this](double x, double z) { return pavedAt(x, z); }; f->step = [t](double x, double z) { return t->stepAt(x, z); };
      f->look = [t](double x, double z, double& off, double& raw) { bool s = false; raw = t->rawHeightAt(x, z); off = t->heightBase(x, z, s) - raw; return s; }; terrain->squares = std::move(f); }
    if (proj) {
      std::vector<TerrainTweakSpec> specs = levelPlanTweaks(region["levelPlans"]);
      { auto more = specsFromJson(region["terrainTweaks"]); specs.insert(specs.end(), more.begin(), more.end()); }
      terrain->setTweaks(prepareTweaks(specs, *proj, [this](double x, double z) { return terrain->rawHeightAt(x, z); }));
      for (const Json& r : region["retypeAreas"].a) {  // city.ts:2576
        Retype t; t.from = r["from"].s; t.to = r["to"].s;
        if (r["tint"].type == Json::Arr) t.tint = std::array<double, 3>{r["tint"][0].n, r["tint"][1].n, r["tint"][2].n};
        for (const Json& ll : r["ring"].a) { const Point q = proj->toLocal({ll[0].n, ll[1].n}); t.ring.push_back(q.x); t.ring.push_back(q.z); }
        retypes.push_back(std::move(t));
      }
    }
    for (const Json& w : index["legacy"]["quayWalls"].a) {
      QuayWall q; q.ax = w["ax"].n; q.az = w["az"].n; q.bx = w["bx"].n; q.bz = w["bz"].n; q.top = w["top"].num(0); q.low = w["low"].num(0); q.cap = w["cap"].num(0);
      if (w["parapet"].type == Json::Num) q.parapet = w["parapet"].n;
      quayWalls.push_back(q);
    }
    if (WG_ON) { wallGround.reset(new WallGround(quayWalls)); if (!quayWalls.empty() || stepwall::on()) terrain->setWalls(wallGround.get()); }   // (port: also with none mapped, for step_walls.hpp)
    if (!stepwall::mapped()) stepwall::setup(index);
    if (!quayWalls.empty()) waterWalls.reset(new WallGround(quayWalls, WATER_WALL_LAND));
    // game.ts:655 the sandy beaches' coastline and the beach face it gives the ground (the elevation data has the sand 3 m over the sea at the waterline),
    // and the seabed off those beaches held under the sea (game.ts:662 seaShore: beach-surf.ts seaClamp, the data's offshore sandbars)
    if (auto ramp = upper::with(shoreland::fromIndex(index).all, v3dir, index["id"].type == Json::Str ? index["id"].s : "")) terrain->setShore(std::move(ramp));  // (shore_land.hpp: and the dry land over the sea)
    // RIVER_CLAMP (city.ts:2592): inside a river's outline the ground is held RIVER_CLAMP under the sheet, except on a quay wall's land side
    {
      std::vector<size_t> riv;
      for (size_t i = 0; i < water.size(); i++) if (water[i].river) riv.push_back(i);
      if (!riv.empty()) {
        const auto lv = waterLevels(water, [this](double x, double z) { return terrain->heightAt(x, z); }, region["riverDrop"].num(0));
        std::vector<WetBody> bodies;
        for (size_t i : riv) {
          const WaterBody& a = water[i];
          WetBody b; for (size_t k = 0; k < a.ring.size(); k += 2) b.ring.push_back({a.ring[k], a.ring[k + 1]});
          b.x0 = INFINITY; b.x1 = -INFINITY; b.z0 = INFINITY; b.z1 = -INFINITY;
          for (const XZ& q : b.ring) { b.x0 = std::min(b.x0, q.x); b.x1 = std::max(b.x1, q.x); b.z0 = std::min(b.z0, q.z); b.z1 = std::max(b.z1, q.z); }
          for (const Flat& h : a.holes) b.holes.push_back(unpackPoints_(h));
          b.level = (a.level ? *a.level : lv[i]) + 0.03 + RIVER_LIFT - RIVER_CLAMP;
          bodies.push_back(std::move(b));
        }
        auto look = waterLookup(std::move(bodies));
        WallGround* W = waterWalls.get();
        terrain->setRiver([look, W](double x, double z, double h) {
          const auto top = look(x, z);
          if (!top || h <= *top) return h;
          if (W && W->signed_(x, z, WATER_WALL_STEP).value_or(-1) > 0) return h;
          return *top;
        });
      }
    }
    // distantGround, distantSea, groundOccluder: Babylon meshes (J10 / render side)
    terrain->onTile = nullptr;
  }

  // city.ts:351,2937 key/tileOf/bucket
  static std::string key(double tx, double tz) { return tileKeyStr(tx, tz); }
  static std::pair<double, double> tileOf(double x, double z) { return {std::floor(x / TILE), std::floor(z / TILE)}; }
  static std::string keyAt(double x, double z) { const auto t = tileOf(x, z); return key(t.first, t.second); }
  template <class T> void bucket(OMap<std::string, std::vector<T>>& into, double x, double z, T item) { into.getOrAdd(keyAt(x, z)).push_back(std::move(item)); }

  bool has(const std::string& k) const { return ingested.has(k) && !light.has(k); }

  // city.ts:2629 fileGrade / fileTileGrade / forgetTileGrade
  void fileGrade(const PackedEdge& e) { if (grade.add(e)) terrain->invalidateHeights(); }
  void fileTileGrade(const TileData& t) {
    std::vector<double> ids;
    for (const PackedEdge& e : t.edges) {
      if (!onSurface(e) || onModelLevel(e)) continue;
      fileGrade(e);
      if (!GRADE_FORGETS) continue;
      ids.push_back(e.id);
      gradeRefs.set(e.id, gradeRefs.has(e.id) ? gradeRefs.at(e.id) + 1 : 1);
    }
    if (GRADE_FORGETS) gradeIn.set(t.key, std::move(ids));
  }
  void forgetTileGrade(const std::string& k) {
    auto* ids = gradeIn.find(k);
    if (!ids) return;
    const std::vector<double> mine = *ids;
    gradeIn.erase(k);
    bool gone = false;
    std::unordered_set<double> dead;   // (they leave together: one erase of an OMap goes over all of it)
    for (double id : mine) {
      if (dead.count(id)) continue;
      const int n = (gradeRefs.has(id) ? gradeRefs.at(id) : 1) - 1;
      if (n > 0) { gradeRefs.set(id, n); continue; }
      dead.insert(id);
      if (grade.remove(id)) gone = true;
    }
    if (!dead.empty()) gradeRefs.eraseIf([&](double id) { return dead.count(id) > 0; });
    if (gone) terrain->invalidateHeights();
  }

  std::optional<double> gradeAt(double x, double z) { return grade.at(x, z); }       // city.ts:2757
  std::optional<double> deckAt(double x, double z) { return grade.deckAt(x, z); }    // city.ts:2759

  // city.ts:2113 onModelLevel
  bool onModelLevel(const PackedEdge& e) {
    if (!e.foot) return false;
    if (!onModelTestSet) { onModelTestSet = true; onModelTest = proj ? modelLevelAt(region["modelWalks"], *proj) : nullptr; }
    if (!onModelTest) return false;
    if (auto* v = onModelCache.find(e.id)) return *v;
    const auto ps = unpackPoints(e.points);
    size_t n = 0;
    for (const XZ& q : ps) if (onModelTest(q.x, q.z)) n++;
    const bool v = n * 2 >= ps.size();
    onModelCache.set(e.id, v);
    return v;
  }

  // city.ts:2343 flushRamp
  bool flushRamp(const PackedEdge& e, bool nearLid) {
    if (!e.heights || (nearLid && lidList.empty())) return false;
    const auto p = unpackPoints(e.points);
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const XZ& q : p) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); }
    if (nearLid) {
      bool any = false;
      for (const auto& o : lidList) if (x1 >= o.x0 - LID_FLUSH_PAD && x0 <= o.x1 + LID_FLUSH_PAD && z1 >= o.z0 - LID_FLUSH_PAD && z0 <= o.z1 + LID_FLUSH_PAD) { any = true; break; }
      if (!any) return false;
    }
    const double dh = nearLid ? LID_FLUSH_DH : FLUSH_FOOT_DH;
    for (size_t i = 0; i < p.size(); i++) if (!(std::fabs((*e.heights)[i] - terrain->heightAt(p[i].x, p[i].z)) <= dh)) return false;
    return true;
  }

  // city.ts:2781 ingest (the tile is mutated, as the TS does: retypes, addRailDecks)
  void ingest(TileData& t) {
    for (const Retype& r : retypes) {
      for (TileArea& a : t.areas) {
        if (a.kind != r.from) continue;
        const auto p = unpackPoints(a.ring);
        double x = 0, z = 0;
        for (const XZ& q : p) { x += q.x; z += q.z; }
        if (!p.empty() && inRing(r.ring, x / p.size(), z / p.size())) {
          a.kind = r.to; a.level.reset();
          if (r.tint) { retintOf[&a] = *r.tint; a.surface.reset(); }
        }
      }
    }
    auto areasOf = [&]() {
      std::vector<AreaIn> v;
      for (TileArea& a : t.areas) { AreaIn i; static_cast<TileArea&>(i) = a; auto it = retintOf.find(&a); if (it != retintOf.end()) i.tint = it->second; v.push_back(std::move(i)); }
      retintOf.clear();
      return v;
    };
    if (light.has(t.key)) {
      light.erase(t.key);
      const auto [tx, tz] = keyTile(t.key);
      terrain->addTile(tx, tz, t.terrain); fileStepWalls(t.key, stepwall::find(t));
      buildingsIn.set(t.key, t.buildings);
      areasIn.set(t.key, areasOf());
      if (!t.courts.empty()) courtsIn.set(t.key, t.courts);
      fileTileGrade(t);
      return;
    }
    if (ingested.has(t.key)) { retintOf.clear(); return; }
    ingested.add(t.key);
    TileOwn* mine = streetsForget ? &own[t.key] : nullptr;
    if (!t.plantings.empty()) plantingsIn.set(t.key, t.plantings);
    if (region["viaduct"].type == Json::Str && region["viaduct"].s == "paris") addRailDecks(t);
    {
      const auto [tx, tz] = keyTile(t.key);
      terrain->addTile(tx, tz, t.terrain); fileStepWalls(t.key, stepwall::find(t));
    }
    fileTileGrade(t);
    const bool parisViaduct = region["viaduct"].type == Json::Str && region["viaduct"].s == "paris";
    for (const PackedBridge& b : t.bridges) {
      if (mine) { mine->bridges.push_back(b.id); bridgeRefs[b.id]++; }
      if (outlines.has(b.id)) continue;
      const auto ring = unpackXZ(b.ring);
      if (b.name && RAIL_ARCHES().count(*b.name) && !railLeaps.has(b.id)) railLeaps.set(b.id, ring);
      const bool bent = !straightOutline(ring) && !(b.name && *b.name == "Pont de l'Archev\xC3\xAA" "ch\xC3\xA9");  // FLARED_OUTLINES
      if (bent && !parisViaduct) continue;
      double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
      for (const XZ& q : ring) { x0 = std::min(x0, q.x); x1 = std::max(x1, q.x); z0 = std::min(z0, q.z); z1 = std::max(z1, q.z); }
      if (bent) bentOutlines.set(b.id, BentOutline{ring, x0, x1, z0, z1, false});
      else {
        Outline o{ring, x0, x1, z0, z1, b.lid ? std::optional<double>((*b.lid)[2]) : std::nullopt};
        outlines.set(b.id, o);
        if (b.lid) { bool dup = false; for (const auto& l : lidList) if (l.id == b.id) dup = true; if (!dup) lidList.push_back({b.id, ring, x0, x1, z0, z1, (*b.lid)[2]}); }
      }
      if (onBridgeOutline) onBridgeOutline(padRing(ring, BRIDGE_TREE_PAD));
    }
    for (const PackedPoi& p : t.pois) if (p.kind == "shop" || p.kind == "food") { bucket(shopsIn, p.x, p.z, XZ{p.x, p.z}); if (mine) mine->shops.push_back({keyAt(p.x, p.z), XZ{p.x, p.z}}); }
    for (const PackedEdge& whole : t.edges) {
      if (mine && onSurface(whole)) { mine->edges.push_back(whole.id); edgeRefs[whole.id]++; }
      if (whole.bore && !whole.foot) boresSeen.emplace(whole.id, whole);
      if (!onSurface(whole) || edgeSeen.has(whole.id)) continue;
      edgeSeen.add(whole.id);
      const bool raised = isRaised(whole) && !(FLUSH_FOOT_RAMPS && parisViaduct && whole.foot && whole.ramp && !whole.bridge && whole.kind != "steps" && flushRamp(whole, false));
      if (raised) raisedIds.add(whole.id);
      for (const PackedEdge& e : raised ? std::vector<PackedEdge>{whole} : splitLong(whole)) {
        bucket(edgesIn, e.points[0], e.points[1], e);
        if (mine) { edgeBuckets[whole.id].push_back(keyAt(e.points[0], e.points[1])); edgeNodes[whole.id].push_back(e.a); edgeNodes[whole.id].push_back(e.b); }
        const auto pts = unpackPoints(e.points);
        struct End { double id; XZ from, to; };
        const End ends[2] = {{e.a, pts[0], pts[std::min<size_t>(1, pts.size() - 1)]}, {e.b, pts[pts.size() - 1], pts[pts.size() >= 2 ? pts.size() - 2 : 0]}};
        for (const End& en : ends) {
          const double dx = en.to.x - en.from.x, dz = en.to.z - en.from.z;
          const double len = jsOr1(jsHypot({dx, dz}));
          Arm arm{dx / len, dz / len, e.width / 2, e.foot, e.surface, raised, e.id}; arm.arrives = !e.oneway || en.id == e.b;
          const double r = e.width / 2 + 0.7;
          if (Junction* got = nodes.find(en.id)) {
            got->radius = std::max(got->radius, r);
            got->walk = std::max(got->walk, e.walk);
            got->park = got->park && e.park;
            got->edges++;
            got->arms.push_back(arm);
          } else {
            Junction j; j.at = en.from; j.radius = r; j.walk = e.walk; j.edges = 1; j.arms = {arm}; j.park = e.park;
            nodes.set(en.id, std::move(j));
            bucket(nodesIn, en.from.x, en.from.z, en.id);
          }
        }
      }
    }
    buildingsIn.set(t.key, t.buildings);
    for (const PackedFurniture& f : t.furniture) {
      if (f.kind == "signals") { signalGrid.getOrAdd(jsNumberToString(std::floor(f.x / 30)) + "," + jsNumberToString(std::floor(f.z / 30))).push_back(f); if (mine) mine->signals.push_back(f); }
      else { bucket(pointsIn, f.x, f.z, f); if (mine) mine->points.push_back({keyAt(f.x, f.z), f}); }
    }
    if (regionId == "san-francisco") { const auto [tx, tz] = keyTile(t.key); for (const auto& s : kiosk_spots::SF) if (!s.mapped) { const auto [sx, sz] = kiosk_spots::at(*this, s.lat, s.lon); int nth = 0; for (const auto* q = kiosk_spots::SF; q != &s; q++) nth += !q->mapped && std::hypot((q->lat - s.lat) * 111000, (q->lon - s.lon) * 88000) < 30; const double along = 17 * (nth % 2 ? -1 : 1) * (1 + nth / 2), kx = sx + std::sin(s.bearing) * along, kz = sz + std::cos(s.bearing) * along; if (std::floor(kx / TILE) != tx || std::floor(kz / TILE) != tz) continue;   // (port) the city's own kiosks that OSM lacks, on the first named street of their corner
      PackedFurniture k; k.x = kx; k.z = kz; k.kind = s.news ? "kiosk" : "column"; bucket(pointsIn, k.x, k.z, k); if (mine) mine->points.push_back({keyAt(k.x, k.z), k}); } }
    // a newsstand by every métro station (city.ts:2870), where the region has them
    if (region["pointFurniture"]["kiosk"].type == Json::Str && region["pointFurniture"]["kiosk"].s == "paris") {
      const auto [tx, tz] = keyTile(t.key);
      std::vector<XZ> stands;
      for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++)
        if (auto* l = pointsIn.find(key(tx + dx, tz + dz))) for (const auto& f : *l) if (f.kind == "kiosk") stands.push_back({f.x, f.z});
      for (const PackedFurniture& f : t.furniture) {
        if (f.kind != "metro") continue;
        bool near = false;
        for (const XZ& q : stands) if (jsHypot({q.x - f.x, q.z - f.z}) < 60) { near = true; break; }
        if (near) continue;
        const double h = streetBearing(f.x, f.z);
        PackedFurniture k; k.x = f.x + std::sin(h) * 7; k.z = f.z + std::cos(h) * 7; k.kind = "kiosk";
        stands.push_back({k.x, k.z});
        bucket(pointsIn, k.x, k.z, k);
        if (mine) mine->points.push_back({keyAt(k.x, k.z), k});
      }
    }
    {
      const auto [tx, tz] = keyTile(t.key);
      std::vector<TramSeg> mine;
      for (const PackedRail& r : t.rails) {
        if (r.kind != "tram" || r.heights || r.disused) continue;
        for (size_t i = 2; i < r.points.size(); i += 2) {
          const double mx = (r.points[i - 2] + r.points[i]) / 2, mz = (r.points[i - 1] + r.points[i + 1]) / 2;
          if (std::floor(mx / TILE) != tx || std::floor(mz / TILE) != tz) continue;
          mine.push_back({r.points[i - 2], r.points[i - 1], r.points[i], r.points[i + 1], r.cable});
        }
      }
      tramsIn.set(key(tx, tz), std::move(mine));
    }
    if (parisViaduct) for (const PackedRail& r : t.rails) {
      if (r.kind != "rail" || r.funicular) continue;
      const auto [tx, tz] = keyTile(t.key);
      for (size_t i = 2; i < r.points.size(); i += 2) {
        const double mx = (r.points[i - 2] + r.points[i]) / 2, mz = (r.points[i - 1] + r.points[i + 1]) / 2;
        if (std::floor(mx / TILE) != tx || std::floor(mz / TILE) != tz) continue;
        if (r.heights && ((*r.heights)[i / 2 - 1] + (*r.heights)[i / 2]) / 2 - terrain->rawHeightAt(mx, mz) > 2) continue;
        tracksIn.getOrAdd(key(tx, tz)).push_back({r.points[i - 2], r.points[i - 1], r.points[i], r.points[i + 1]});
      }
    }
    for (const PackedRail& r : t.rails) {
      if (mine && r.bridge && r.heights) { mine->rails.push_back(r.id); railRefs[r.id]++; }
      if (!r.bridge || !r.heights || railSeen.has(r.id)) continue;
      railSeen.add(r.id);
      for (const std::string& tk : tilesOfLine(r.points)) { railsIn.getOrAdd(tk).push_back(r); if (mine) railBuckets[r.id].push_back(tk); }
    }
    areasIn.set(t.key, areasOf());
    if (!t.courts.empty()) courtsIn.set(t.key, t.courts);
  }

  // city.ts:2957 ready — every tile round k has its data in (the ones the city has at all)
  bool ready(const std::string& k) const {
    const auto [tx, tz] = keyTile(k);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      const std::string n = key(tx + dx, tz + dz);
      if ((!ingested.has(n) || light.has(n)) && (exists ? exists(n) : true)) return false;
    }
    return true;
  }

  // city.ts:2756 forget — a far tile's raw data lets go; its streets, junctions and furniture stay
  void forget(const std::string& k) {
    if (!ingested.has(k) || light.has(k)) return;
    buildingsIn.erase(k); areasIn.erase(k); courtsIn.erase(k);
    // TODO stallCache.delete(k) (J3 stallsIn)
    forgetTileGrade(k);
    light.add(k);
  }

  /** streaming, `streetsForget` on (port, beyond city.ts): forget(k), and the tile's own share of everything else ingest filed — its point furniture, shops,
   *  signals, plantings, trams and tracks, and every street / rail deck / bridge outline no other ingested tile carries (with its pieces, its arms at the
   *  junctions, and the junctions left with none). The tile is no longer ingested: coming back, it is taken in whole again. */
  void forgetDeep(const std::string& k) {
    if (!ingested.has(k)) return;
    forget(k);
    ingested.erase(k); light.erase(k); fileStepWalls(k, {});
    plantingsIn.erase(k); tramsIn.erase(k); tracksIn.erase(k); litTiles.erase(k);
    auto oi = own.find(k);
    if (oi == own.end()) return;
    TileOwn o = std::move(oi->second);
    own.erase(oi);
    auto same = [](const PackedFurniture& a, const PackedFurniture& b) { return a.x == b.x && a.z == b.z && a.kind == b.kind; };
    for (auto& [bk, f] : o.points) if (auto* l = pointsIn.find(bk)) { auto it = std::find_if(l->begin(), l->end(), [&](const PackedFurniture& q) { return same(q, f); }); if (it != l->end()) l->erase(it); }
    for (auto& [bk, q] : o.shops) if (auto* l = shopsIn.find(bk)) { auto it = std::find_if(l->begin(), l->end(), [&](const XZ& p) { return p.x == q.x && p.z == q.z; }); if (it != l->end()) l->erase(it); }
    for (const PackedFurniture& f : o.signals) if (auto* l = signalGrid.find(jsNumberToString(std::floor(f.x / 30)) + "," + jsNumberToString(std::floor(f.z / 30)))) { auto it = std::find_if(l->begin(), l->end(), [&](const PackedFurniture& q) { return same(q, f); }); if (it != l->end()) l->erase(it); }
    pointsIn.eraseIf([&](const std::string& bk) { const auto* l = pointsIn.find(bk); return l && l->empty(); });
    shopsIn.eraseIf([&](const std::string& bk) { const auto* l = shopsIn.find(bk); return l && l->empty(); });
    signalGrid.eraseIf([&](const std::string& bk) { const auto* l = signalGrid.find(bk); return l && l->empty(); });
    // streets nobody else carries
    std::unordered_set<double> gone;
    for (double id : o.edges) { auto r = edgeRefs.find(id); if (r == edgeRefs.end()) continue; if (--r->second > 0) continue; edgeRefs.erase(r); gone.insert(id); }
    if (!gone.empty()) {
      std::unordered_set<std::string> buckets; std::unordered_set<double> touched;
      for (double id : gone) {
        for (const std::string& bk : edgeBuckets[id]) buckets.insert(bk);
        for (double n : edgeNodes[id]) touched.insert(n);
        edgeBuckets.erase(id); edgeNodes.erase(id);
        bayCache.erase(id);
      }
      onModelCache.eraseIf([&](double id) { return gone.count(id) > 0; }); deckWalk.eraseIf([&](double id) { return gone.count(id) > 0; });
      for (const std::string& bk : buckets) if (auto* l = edgesIn.find(bk)) l->erase(std::remove_if(l->begin(), l->end(), [&](const PackedEdge& e) { return gone.count(e.id) > 0; }), l->end());
      edgesIn.eraseIf([&](const std::string& bk) { if (!buckets.count(bk)) return false; const auto* l = edgesIn.find(bk); return l && l->empty(); });
      edgeSeen.eraseIf([&](double id) { return gone.count(id) > 0; });
      raisedIds.eraseIf([&](double id) { return gone.count(id) > 0; });
      coveredDecks.eraseIf([&](double id) { return gone.count(id) > 0; });
      // their arms leave the junctions (radius / walk / park stay as they were: the same streets come back with the tiles round the junction, so the maxima agree)
      std::unordered_set<double> dead;
      std::unordered_set<std::string> nodeBuckets;
      for (double nid : touched) {
        Junction* j = nodes.find(nid);
        if (!j) continue;
        const size_t n0 = j->arms.size();
        j->arms.erase(std::remove_if(j->arms.begin(), j->arms.end(), [&](const Arm& a) { return gone.count(a.edgeId) > 0; }), j->arms.end());
        j->edges -= (int)(n0 - j->arms.size());
        if (j->arms.empty()) { dead.insert(nid); nodeBuckets.insert(keyAt(j->at.x, j->at.z)); }
      }
      if (!dead.empty()) {
        nodes.eraseIf([&](double id) { return dead.count(id) > 0; });
        lit.eraseIf([&](double id) { return dead.count(id) > 0; });
        for (const std::string& bk : nodeBuckets) if (auto* l = nodesIn.find(bk)) l->erase(std::remove_if(l->begin(), l->end(), [&](double id) { return dead.count(id) > 0; }), l->end());
        nodesIn.eraseIf([&](const std::string& bk) { if (!nodeBuckets.count(bk)) return false; const auto* l = nodesIn.find(bk); return l && l->empty(); });
      }
    }
    // rail decks and bridge outlines nobody else carries
    std::unordered_set<double> rgone;
    for (double id : o.rails) { auto r = railRefs.find(id); if (r == railRefs.end()) continue; if (--r->second > 0) continue; railRefs.erase(r); rgone.insert(id); }
    for (double id : rgone) {
      for (const std::string& bk : railBuckets[id]) if (auto* l = railsIn.find(bk)) l->erase(std::remove_if(l->begin(), l->end(), [&](const PackedRail& r) { return r.id == id; }), l->end());
      railBuckets.erase(id); railSeen.erase(id);
    }
    railsIn.eraseIf([&](const std::string& bk) { const auto* l = railsIn.find(bk); return l && l->empty(); });
    std::unordered_set<double> bgone;
    for (double id : o.bridges) { auto r = bridgeRefs.find(id); if (r == bridgeRefs.end()) continue; if (--r->second > 0) continue; bridgeRefs.erase(r); bgone.insert(id); }
    if (!bgone.empty()) {
      outlines.eraseIf([&](double id) { return bgone.count(id) > 0; });
      bentOutlines.eraseIf([&](double id) { return bgone.count(id) > 0; });
      railLeaps.eraseIf([&](double id) { return bgone.count(id) > 0; });
      lidList.erase(std::remove_if(lidList.begin(), lidList.end(), [&](const LidOutline& l) { return bgone.count(l.id) > 0; }), lidList.end());
    }
  }

  // city.ts:3622 cutback
  double cutback(double nodeId) const { const Junction* n = nodes.find(nodeId); return n && n->edges >= 3 ? n->radius : 0; }

  // city.ts:2977 litDecided; city.ts:3004 lightsIn — the junctions of tile k that carry lights, in the order they were found
  bool litDecided(double nodeId) const { const Junction* n = nodes.find(nodeId); if (!n) return false; const auto t = tileOf(n->at.x, n->at.z); return litTiles.has(key(t.first, t.second)); }
  OSet<double> lightsIn(const std::string& k) {
    auto drive = [](const Junction& n) { int c = 0; for (const Arm& a : n.arms) if (!a.foot && a.half >= 3) c++; return c; };
    const auto [tx, tz] = keyTile(k);
    std::vector<std::pair<double, const Junction*>> around;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++)
      if (auto* l = nodesIn.find(key(tx + dx, tz + dz))) for (double id : *l) around.push_back({id, nodes.find(id)});
    auto signalled = [&](const Junction& n) {
      int roads = 0; for (const Arm& a : n.arms) if (!a.foot) roads++;
      if (roads < 2) return false;
      const double gx = std::floor(n.at.x / 30), gz = std::floor(n.at.z / 30);
      for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) {
        auto* l = signalGrid.find(jsNumberToString(gx + dx) + "," + jsNumberToString(gz + dz));
        if (l) for (const auto& q : *l) if (jsHypot({q.x - n.at.x, q.z - n.at.z}) < 15) return true;
      }
      return false;
    };
    std::vector<std::pair<double, const Junction*>> big, litv;
    for (auto& p : around) if (drive(*p.second) >= 3) big.push_back(p);
    for (auto& [id, np] : around) {
      const Junction& n = *np;
      const int d = drive(n);
      const bool byRule = d >= 3 && n.walk >= 1.2;
      if (!byRule && !signalled(n)) continue;
      if (d < 3) { bool nearBig = false; for (auto& b : big) if (jsHypot({b.second->at.x - n.at.x, b.second->at.z - n.at.z}) < 25) { nearBig = true; break; } if (nearBig) continue; }
      if (d < 2) continue;
      if (n.park) { bool wide = false; for (const Arm& a : n.arms) if (!a.foot && a.half >= 5) wide = true; if (!wide) continue; }
      litv.push_back({id, np});
    }
    OSet<double> out;
    std::set<double> mine; if (auto* l = nodesIn.find(k)) mine.insert(l->begin(), l->end());
    for (auto& [id, np] : litv) {
      if (!mine.count(id)) continue;
      const Junction& n = *np;
      bool beaten = false;
      for (auto& [other, op] : litv) {
        if (other == id || !(jsHypot({op->at.x - n.at.x, op->at.z - n.at.z}) < 18)) continue;
        if (drive(*op) > drive(n) || (drive(*op) == drive(n) && other < id)) { beaten = true; break; }
      }
      if (!beaten) out.add(id);
    }
    return out;
  }

  /** (port) paving of the map's own, a square's or a yard's, at a place (square_smooth.hpp) */
  bool pavedAt(double x, double z) {
    const auto* here = areasIn.find(keyAt(x, z)); if (!here) return false; const auto in = [&](const Flat& r) { bool o = false; if (r.size() < 6) return o; for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o; return o; };
    for (const AreaIn& a : *here) if ((a.kind == "paved" || a.kind == "lot") && in(a.ring)) { bool hole = false; for (const Flat& h : a.holes) if (in(h)) { hole = true; break; } if (!hole) return true; }
    return false;
  }

  // ---- water (city.ts:2662-2750, 3405-3430) ----
  bool dryAt(double x, double z) {
    auto* here = areasIn.find(keyAt(x, z));
    if (!here) return !inWholeWater(x, z);
    if (!waterLevelAt(x, z)) return true;
    for (const AreaIn& a : *here) {
      if (a.kind == "water") continue;
      const Flat& r = a.ring;
      bool o = false;
      for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2)
        if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
      if (o) return true;
    }
    return false;
  }
  std::optional<double> waterLevelAt(double x, double z) {
    auto* here = areasIn.find(keyAt(x, z));
    if (!here) return std::nullopt;
    for (const AreaIn& a : *here) {
      if (a.kind != "water" || !a.level) continue;
      const Flat& r = a.ring;
      bool o = false;
      for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2)
        if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
      if (o) return *a.level + 0.03 + 0;  // (a.river is not in a tile's pieces: RIVER_LIFT never applies)
    }
    return std::nullopt;
  }
  bool inWholeWater(double x, double z) {  // city.ts:3410
    constexpr double BAND = 8;
    if (!waterBands) {
      waterBands.emplace();
      for (const WaterBody& a : water) {
        std::vector<Flat> rings{a.ring}; rings.insert(rings.end(), a.holes.begin(), a.holes.end());
        for (const Flat& rf : rings) {
          const auto ring = unpackXZ(rf);
          for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
            const XZ p = ring[j], q = ring[i];
            if (p.z == q.z) continue;
            for (double r = std::floor(std::min(p.z, q.z) / BAND); r <= std::floor(std::max(p.z, q.z) / BAND); r++) {
              auto& list = (*waterBands)[(long long)r];
              list.insert(list.end(), {p.x, p.z, q.x, q.z});
            }
          }
        }
      }
    }
    auto it = waterBands->find((long long)std::floor(z / BAND));
    if (it == waterBands->end()) return false;
    const auto& e = it->second;
    bool o = false;
    for (size_t k = 0; k < e.size(); k += 4) {
      const double ax = e[k], az = e[k + 1], bx = e[k + 2], bz = e[k + 3];
      if ((az > z) != (bz > z) && x < ((bx - ax) * (z - az)) / (bz - az) + ax) o = !o;
    }
    return o;
  }
  // city.ts:2723 nearQuayWall (+ quayWallsByTile 2728), 2740 nearWallOrCut, 2712 underStone
  const OMap<std::string, std::vector<QuayWall>>& quayWallsByTile() {
    if (!wallsByTile) {
      wallsByTile.emplace();
      for (const QuayWall& w : quayWalls) wallsByTile->getOrAdd(key(std::floor((w.ax + w.bx) / 2 / TILE), std::floor((w.az + w.bz) / 2 / TILE))).push_back(w);
    }
    return *wallsByTile;
  }
  bool nearQuayWall(double x, double z, double r) {
    const auto& by = quayWallsByTile();
    const double tx = std::floor(x / TILE), tz = std::floor(z / TILE);
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
      auto* l = by.find(key(tx + i, tz + j));
      if (!l) continue;
      for (const QuayWall& w : *l) {
        const double dx = w.bx - w.ax, dz = w.bz - w.az, len = jsOr1Eps(dx * dx + dz * dz), t = std::max(0.0, std::min(1.0, ((x - w.ax) * dx + (z - w.az) * dz) / len));
        if (jsHypot({w.ax + dx * t - x, w.az + dz * t - z}) < r) return true;
      }
    }
    return false;
  }
  bool nearWallOrCut(double x, double z) {
    Terrain& t = *terrain;
    if (t.walls() && t.walls()->side(x, z, t.stepAt(x, z)) != 0) return true;
    return std::fabs(t.heightAt(x, z) - t.rawHeightAt(x, z)) > 0.05;
  }
  bool underStone(const std::array<std::array<double, 3>, 3>& v) {
    Terrain& t = *terrain;
    double raise = 0;
    for (const auto& q : v) raise = std::max(raise, t.heightAt(q[0], q[2]) - t.rawHeightAt(q[0], q[2]));
    if (raise < WT_WALL_FACE_RAISE) return false;
    return !(region["viaduct"].type == Json::Str && region["viaduct"].s == "paris" && onOutline((v[0][0] + v[1][0] + v[2][0]) / 3, (v[0][2] + v[1][2] + v[2][2]) / 3));
  }

  // ---- outlines and tracks (city.ts:2370-2470) ----
  bool structured(const PackedEdge& e) {
    if (freewayKind(e)) return false;
    const size_t n = e.points.size() / 2, k = n / 2;
    const double x = n % 2 ? e.points[2 * k] : (e.points[2 * k - 2] + e.points[2 * k]) / 2;
    const double z = n % 2 ? e.points[2 * k + 1] : (e.points[2 * k - 1] + e.points[2 * k + 1]) / 2;
    for (auto& kv : outlines) { const Outline& o = kv.second; if (x < o.x0 - 2 || x > o.x1 + 2 || z < o.z0 - 2 || z > o.z1 + 2) continue; if (inOutline(o.ring, x, z, 1.5)) return true; }
    for (auto& kv : bentOutlines) { BentOutline& o = kv.second; if (x < o.x0 - 2 || x > o.x1 + 2 || z < o.z0 - 2 || z > o.z1 + 2) continue; if (inOutline(o.ring, x, z, 1.5) && bentOverTracks(o)) return true; }
    return false;
  }
  bool bentOverTracks(BentOutline& o) {
    if (o.tracks) return true;
    for (size_t i = 0, j = o.ring.size() - 1; i < o.ring.size(); j = i++) {
      const XZ a = o.ring[j], b = o.ring[i];
      const double n = jsOr1(std::ceil(jsHypot({b.x - a.x, b.z - a.z}) / 6));
      for (double k = 0; k <= n; k++) if (trackNear(a.x + ((b.x - a.x) * k) / n, a.z + ((b.z - a.z) * k) / n, 8)) return (o.tracks = true);
    }
    return false;
  }
  bool trackNear(double x, double z, double r) {
    const double tx = std::floor(x / TILE), tz = std::floor(z / TILE);
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
      auto* l = tracksIn.find(key(tx + a, tz + b));
      if (!l) continue;
      for (const TrackSeg& s : *l) {
        const double dx = s.bx - s.ax, dz = s.bz - s.az, t = std::max(0.0, std::min(1.0, ((x - s.ax) * dx + (z - s.az) * dz) / jsOr1(dx * dx + dz * dz)));
        if (jsHypot({s.ax + dx * t - x, s.az + dz * t - z}) < r) return true;
      }
    }
    return false;
  }
  bool overTracks(const PackedEdge& e) {
    if (e.foot || !e.bridge) return false;
    const auto& p = e.points;
    for (size_t i = 2; i < p.size(); i += 2) {
      const double n = jsOr1(std::ceil(jsHypot({p[i] - p[i - 2], p[i + 1] - p[i - 1]}) / 3));
      for (double k = 0; k <= n; k++) if (trackNear(p[i - 2] + ((p[i] - p[i - 2]) * k) / n, p[i - 1] + ((p[i + 1] - p[i - 1]) * k) / n, e.width / 2 + 1)) return true;
    }
    return false;
  }
  std::optional<double> lidOver(double x, double z, double pad = 0) {
    for (auto& kv : outlines) {
      const Outline& o = kv.second;
      if (!o.lid || x < o.x0 - pad || x > o.x1 + pad || z < o.z0 - pad || z > o.z1 + pad) continue;
      if (inOutline(o.ring, x, z, pad)) return o.lid;
    }
    return std::nullopt;
  }
  bool onOutline(double x, double z) {
    for (auto& kv : outlines) { const Outline& o = kv.second; if (x < o.x0 - 2 || x > o.x1 + 2 || z < o.z0 - 2 || z > o.z1 + 2) continue; if (inOutline(o.ring, x, z, 1)) return true; }
    for (auto& kv : bentOutlines) { BentOutline& o = kv.second; if (x < o.x0 - 2 || x > o.x1 + 2 || z < o.z0 - 2 || z > o.z1 + 2) continue; if (inOutline(o.ring, x, z, 1) && bentOverTracks(o)) return true; }
    return false;
  }
  double bridgeWidthAt(const PackedEdge& e) {  // city.ts:2403
    if (!e.name) return 0;
    const double tx = std::floor(e.points[0] / TILE), tz = std::floor(e.points[1] / TILE);
    double best = 0;
    std::set<double> seen{e.id};
    std::set<double> ns{e.a, e.b};
    for (int hop = 0; hop < 3; hop++) {
      std::set<double> next;
      for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) {
        auto* l = edgesIn.find(key(tx + a, tz + b));
        if (!l) continue;
        for (const PackedEdge& o : *l) {
          if (seen.count(o.id) || o.name != e.name || o.foot || !(ns.count(o.a) || ns.count(o.b))) continue;
          seen.insert(o.id);
          if (o.bridge) best = std::max(best, o.width);
          else if (o.ramp) { next.insert(o.a); next.insert(o.b); }
        }
      }
      ns = next;
    }
    return best;
  }

  // city.ts:7198 streetBearing / 7213 edgesNear
  double streetBearing(double x, double z, bool pedestrian = false) {
    const auto [tx, tz] = tileOf(x, z);
    double best = INFINITY, heading = 0;
    for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) {
      auto* l = edgesIn.find(key(tx + dx, tz + dz));
      if (!l) continue;
      for (const PackedEdge& e : *l) {
        if (e.foot && !(pedestrian && e.kind == "pedestrian")) continue;
        for (size_t i = 2; i < e.points.size(); i += 2) {
          const double ax = e.points[i - 2], az = e.points[i - 1], bx = e.points[i], bz = e.points[i + 1];
          const double sx = bx - ax, sz = bz - az, l2 = jsOr1(sx * sx + sz * sz);
          const double t = std::max(0.0, std::min(1.0, ((x - ax) * sx + (z - az) * sz) / l2));
          const double d = jsHypot({x - ax - sx * t, z - az - sz * t});
          if (d < best) { best = d; heading = std::atan2(sx, sz); }
        }
      }
    }
    return heading;
  }
  std::vector<double> edgesNear(double x, double z) {
    const auto [cx, cz] = tileOf(x, z);
    std::vector<double> out;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++)
      if (auto* l = edgesIn.find(key(cx + dx, cz + dz))) for (const PackedEdge& e : *l) out.push_back(e.id);
    return out;
  }

  // TODO (J10, landmark covers): coverEdges / decksNear / takeEdge / outsideCovers / inCover / rebuild / paveGround — no-ops without landmarks;
  // TODO (J5) lampRuleFor; (J1) overWater, refineAtWalls; (J3) stallsIn/stallCache.

 private:
  static std::vector<XZ> unpackXZ(const Flat& f) { std::vector<XZ> o; for (size_t i = 0; i + 1 < f.size(); i += 2) o.push_back({f[i], f[i + 1]}); return o; }
  static std::vector<XZ> unpackPoints_(const Flat& f) { return unpackXZ(f); }
  static const std::set<std::string>& RAIL_ARCHES() { static const std::set<std::string> s{"Viaduc d'Austerlitz", "Pont Rouelle"}; return s; }
  // rail-decks.ts:13 addRailDecks (the three decks of rail-decks-data.ts)
  static void addRailDecks(TileData& t) {
    static const std::vector<std::pair<double, Flat>> DECKS{
      {900000000, {2849.4, -2746.8, 2894.4, -2719.5, 2862.5, -2697.9, 2830.2, -2717.6}},
      {900000001, {2279.4, 2676.7, 2245, 2689.1, 2231.2, 2644.3, 2264.7, 2632.3}},
      {900000002, {-809.6, 2447, -850.7, 2420.5, -826.3, 2379.7, -786.8, 2405.1}}};
    const auto [tx, tz] = keyTile(t.key);
    for (const auto& d : DECKS) {
      double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
      for (size_t i = 0; i < d.second.size(); i += 2) { x0 = std::min(x0, d.second[i]); x1 = std::max(x1, d.second[i]); z0 = std::min(z0, d.second[i + 1]); z1 = std::max(z1, d.second[i + 1]); }
      if (x1 < tx * CITY_TILE_M || x0 >= (tx + 1) * CITY_TILE_M || z1 < tz * CITY_TILE_M || z0 >= (tz + 1) * CITY_TILE_M) continue;
      bool has = false; for (const auto& b : t.bridges) if (b.id == d.first) has = true;
      if (!has) { PackedBridge b; b.id = d.first; b.ring = d.second; t.bridges.push_back(b); }
    }
  }
  // tiles.ts:188 tilesOfLine
  static std::vector<std::string> tilesOfLine(const Flat& flat) {
    OSet<std::string> out;
    for (size_t i = 0; i < flat.size(); i += 2) {
      auto [tx, tz] = tileOf(flat[i], flat[i + 1]);
      out.add(key(tx, tz));
      if (i < 2) continue;
      const double ax = flat[i - 2], az = flat[i - 1];
      const double len = jsHypot({flat[i] - ax, flat[i + 1] - az});
      const double n = std::ceil(len / (TILE / 4));
      for (double k = 1; k < n; k++) { auto [sx, sz] = tileOf(ax + ((flat[i] - ax) * k) / n, az + ((flat[i + 1] - az) * k) / n); out.add(key(sx, sz)); }
    }
    return out.items;
  }

  std::map<const TileArea*, std::array<double, 3>> retintOf;  // a retyped piece's tint, until ingest copies it to areasIn
  bool onModelTestSet = false;
  std::function<std::optional<double>(double, double)> onModelTest;
  OMap<double, bool> onModelCache;
  std::optional<std::map<long long, std::vector<double>>> waterBands;
  std::optional<OMap<std::string, std::vector<QuayWall>>> wallsByTile;
};

}  // namespace geo
