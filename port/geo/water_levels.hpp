// water_levels.hpp — the map's waters: how high each one's sheet lies, and which one a place is in (package.ts:558-600, watermask.ts:130).
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <vector>
#include "jsnum.hpp"
#include "json.hpp"
#include "package.hpp"
#include "tune.hpp"
namespace geo {

TUNE(double, RIVER_LIFT, 0.2);                 // city.ts:7354
TUNE(double, RIVER_CLAMP, 0.3);                // city.ts:7356 (null: off)
TUNE(double, WATER_WALL_STEP, 4);              // city.ts:7358
TUNE(double, WATER_WALL_LAND, 30);             // city.ts:7424
TUNE(double, POND, 8000); TUNE(double, POND_DROP, 0.3);     // package.ts:558-561
TUNE(double, WATER_JOIN_STEP, 2);              // package.ts:595

inline bool insideEO(const std::vector<XZ>& r, double x, double z) {  // bridge-structures.ts:353 inside
  bool o = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++)
    if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) o = !o;
  return o;
}
struct WaterBody { Flat ring; std::vector<Flat> holes; std::optional<double> level; bool river = false, sea = false; };
/** adapt.ts:32 adaptIndex: water = legacy.water */
inline std::vector<WaterBody> waterBodies(const Json& index) {
  std::vector<WaterBody> out;
  for (const Json& a : index["legacy"]["water"].a) {
    WaterBody w; for (const Json& v : a["ring"].a) w.ring.push_back(v.n);
    for (const Json& h : a["holes"].a) { Flat f; for (const Json& v : h.a) f.push_back(v.n); w.holes.push_back(f); }
    if (a["level"].type == Json::Num) w.level = a["level"].n;
    w.river = a["river"].type == Json::Bool && a["river"].b; w.sea = a["sea"].type == Json::Bool && a["sea"].b;
    out.push_back(std::move(w));
  }
  return out;
}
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

}  // namespace geo
