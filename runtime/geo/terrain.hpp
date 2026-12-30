// Port of src/city/terrain.ts: the ground. A coarse grid from the index, FINE per-tile blocks added as tiles stream in, bilinear
// height lookup, the streets' levelling (`grade`/`cut` hooks), quay walls, profileAt/walk/nearLevel.
#pragma once
#include "tune.hpp"
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <algorithm>
#include <cstring>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "jsnum.hpp"
#include "terrain_tweaks.hpp"
#include "square_smooth.hpp"
#include "tile.hpp"
#include "wall_ground.hpp"

namespace geo {

// terrain.ts:26 how many vertices `Terrain.drapeSteps` drapes between pauses
TUNE(int, DRAPE_SLICE, 128);
// terrain.ts:28 a ground block coarser than this that a terrain tweak reaches is resampled to it before the tweak is applied (metres)
TUNE(double, TWEAK_STEP, 4);

// terrain.ts:30
struct PackedTerrain {
  /** south-west corner of the grid, in local metres */
  double x0 = 0, z0 = 0;
  /** spacing between samples, in metres */
  double step = 0;
  double cols = 0, rows = 0;
  /** row-major, cols * rows heights in metres (a Float32Array in the TS) */
  std::vector<float> heights;
  std::string src;
  double resM = 0;
};

// terrain.ts:80 TileTerrain is geo::TileTerrain (tile.hpp): step, cols, dm.

// terrain.ts:94 A tile block as the sampler holds it: the heights as an Int16Array
struct Block {
  double step = 0, cols = 0;
  std::vector<int16_t> dm;
  /** the shipped step, when a tweak resampled it (TWEAK_STEP) */
  std::optional<double> src;
};

// terrain.ts:108 NO STREET LIFTS THE GROUND OVER A WALL'S FOOT: on a quay wall's low side a street's level or cut may lower the
// ground but never lift it. false: the old rule.
TUNE(bool, WALL_LOW_NO_LIFT, true);

// terrain.ts:111 each height cache's size, log2 of its entries
constexpr int HEIGHT_CACHE_BITS = 16;

// terrain.ts:114 a direct-mapped table of heights by exact (x, z) and generation
class HeightCache {
 public:
  std::vector<double> x, z, v;
  std::vector<int32_t> g;
  explicit HeightCache(int bits) {
    const size_t n = bits > 0 ? (size_t)1 << bits : 0;
    x.assign(n, 0); z.assign(n, 0); v.assign(n, 0); g.assign(n, 0);
    shift = 32 - bits;
  }
  /** ~slot on a hit (read v[~i]), the slot to fill on a miss (>= v.size(): no cache) */
  int32_t find(double xx, double zz, int32_t gen) const {
    const size_t n = v.size();
    if (n == 0) return 0;
    uint32_t u[4];
    std::memcpy(u, &xx, 8); std::memcpy(u + 2, &zz, 8);  // little-endian: u[0] = x's low word
    const uint32_t a = (u[0] ^ (u[1] * 0x9e3779b1u)) * 0x85ebca77u, b = (u[2] ^ (u[3] * 0xc2b2ae3du)) * 0x27d4eb2fu;
    const uint32_t h = (a ^ b) >> shift;
    return g[h] == gen && x[h] == xx && z[h] == zz ? ~(int32_t)h : (int32_t)h;
  }
  void put(int32_t i, double xx, double zz, int32_t gen, double vv) { x[i] = xx; z[i] = zz; g[i] = gen; v[i] = vv; }

 private:
  int shift;
};

// terrain.ts:136
TUNE(double, STEP_LOW, 4);   // (port) metres before an unmapped wall (step_walls.hpp) within which no street lifts the ground
class Terrain {
 public:
  using Hook = std::function<std::optional<double>(double, double)>;
  /** told when a tile's fine ground arrives or goes */
  std::function<void(double, double)> onTile;
  /** a park's grass kept under the streets beside it (city/grade.ts `grassAt`); null: the raw ground */
  std::function<double(double, double, double)> grass;
  /** log2 of each table's entries; 0 turns the cache off */
  static inline int cacheBits = HEIGHT_CACHE_BITS;

  // terrain.ts:149
  explicit Terrain(const PackedTerrain* packed, double tile_ = 200) : hc(cacheBits), rc(cacheBits) {
    if (packed && packed->heights.size() > 0) t = std::make_shared<const PackedTerrain>(*packed);
    tile = tile_;
  }

  // terrain.ts:155 True when the city was baked without elevation, in which case everything here returns zero.
  bool flat() const { return !t && blocks.size() == 0; }
  // terrain.ts:158 The coarse grid itself
  const PackedTerrain* coarse() const { return t.get(); }
  const std::shared_ptr<const PackedTerrain>& coarseShared() const { return t; }  // (port-only: shareCoarse)
  /** port-only (memory): take another Terrain's coarse grid when it is the same one (the ride / build / ground copies read the same terrain.bin; one
   *  copy is ~15 MB on paris-centre). Read only, so the copies on different threads may share it. False (nothing changed) when the grids differ. */
  bool shareCoarse(const std::shared_ptr<const PackedTerrain>& o) {
    if (!o || !t || o == t) return false;
    if (o->x0 != t->x0 || o->z0 != t->z0 || o->step != t->step || o->cols != t->cols || o->rows != t->rows || o->heights != t->heights) return false;
    t = o; invalidateHeights(); return true;
  }

  // terrain.ts:182 the heights changed: every cached height is forgotten
  void invalidateHeights() { gen++; if (squares) squares->clear(); }
  /** (port) they changed inside this box only: the smoothed squares elsewhere (square_smooth.hpp, dear to work out) stay */
  void changed(double x0, double z0, double x1, double z1) { gen++; if (squares) squares->forget(x0, z0, x1, z1); }
  void changedTile(double tx, double tz) { changed(tx * tile, tz * tile, (tx + 1) * tile, (tz + 1) * tile); }
  int32_t heights() const { return gen; }

  // terrain.ts:185 the profile's `terrainTweaks`, in local metres: applied to each fine block as it lands
  const std::vector<TerrainTweak>& tweaks() const { return _tweaks; }
  void setTweaks(std::vector<TerrainTweak> v) { _tweaks = std::move(v); invalidateHeights(); }

  // terrain.ts:190 A tile's ground, as its data lands.
  void addTile(double tx, double tz, const std::optional<TileTerrain>& b) {
    if (!b || b->cols < 2 || (double)b->dm.size() != b->cols * b->cols) return;
    const int32_t k = at(tx, tz);
    // game.ts registers every fetched tile and City.ingest registers the full ones again; copying twice is pure waste
    auto had = blocks.find(k);
    if (had != blocks.end()) {
      const Block& h = had->second;
      if ((h.src ? *h.src : h.step) == b->step && (h.src.has_value() || h.cols == b->cols)) return;
    }
    std::vector<int16_t> dm(b->dm.size());
    for (size_t i = 0; i < dm.size(); i++) dm[i] = toInt16(b->dm[i]);
    double step = b->step, cols = b->cols;
    if (!_tweaks.empty()) {
      // a coarse block a tweak reaches is resampled first: on 20 m posts a pit's one deep post pulled the ground down for 20 m all round it
      const double ox = tx * tile, oz = tz * tile, span = (cols - 1) * step;
      bool reaches = false;
      if (step > TWEAK_STEP)
        for (auto& tw : _tweaks) if (tw.x1 >= ox && tw.x0 <= ox + span && tw.z1 >= oz && tw.z0 <= oz + span) { reaches = true; break; }
      if (reaches) {
        const double n = jsRound(span / TWEAK_STEP) + 1;
        std::vector<int16_t> f((size_t)(n * n));
        for (double r = 0; r < n; r++) {
          const double gz = jsMin(cols - 1.000001, (r * TWEAK_STEP) / step), r0 = std::floor(gz), fz = gz - r0;
          for (double c = 0; c < n; c++) {
            const double gx = jsMin(cols - 1.000001, (c * TWEAK_STEP) / step), c0 = std::floor(gx), fx = gx - c0;
            const double a = dm[(size_t)(r0 * cols + c0)], bb = dm[(size_t)(r0 * cols + c0 + 1)], cc = dm[(size_t)((r0 + 1) * cols + c0)], d = dm[(size_t)((r0 + 1) * cols + c0 + 1)];
            f[(size_t)(r * n + c)] = toInt16(jsRound((a * (1 - fx) + bb * fx) * (1 - fz) + (cc * (1 - fx) + d * fx) * fz));
          }
        }
        dm = std::move(f); step = span / (n - 1); cols = n;
      }
      applyTweaks(_tweaks, dm, cols, step, ox, oz);
    }
    Block blk{step, cols, std::move(dm), std::nullopt};
    if (step != b->step) blk.src = b->step;
    blocks[k] = std::move(blk);
    changedTile(tx, tz);
    if (onTile) onTile(tx, tz);
  }

  // terrain.ts:222 Forget a tile's ground (game.ts, as the tile leaves the ring).
  void dropTile(double tx, double tz) { if (blocks.erase(at(tx, tz))) { changedTile(tx, tz); if (onTile) onTile(tx, tz); } }

  // terrain.ts:228 How many tiles have their own fine ground right now
  size_t blockCount() const { return blocks.size(); }

  // terrain.ts:231 The grid step a tile's ground is stored at, or nullopt when it has none ("tx,tz")
  std::optional<double> stepIn(const std::string& key) const {
    const size_t c = key.find(',');
    const double tx = std::strtod(key.substr(0, c).c_str(), nullptr), tz = c == std::string::npos ? std::numeric_limits<double>::quiet_NaN() : std::strtod(key.substr(c + 1).c_str(), nullptr);
    auto it = blocks.find(at(tx, tz));
    if (it == blocks.end()) return std::nullopt;
    return it->second.step;
  }

  // terrain.ts:241 The streets' own level, where a street is: the bake gives each street the highest ground across its corridor
  const Hook& grade() const { return _grade; }
  void setGrade(Hook v) { _grade = std::move(v); invalidateHeights(); }
  // terrain.ts:246 the level of a street in a cut here (StreetGrade `cutAt`), which wins over the ground
  const Hook& cut() const { return _cut; }
  void setOpen(std::function<double(double, double, double)> v) { _open = std::move(v); invalidateHeights(); }      // (port) grade.hpp openAt
  void setCut(Hook v) { _cut = std::move(v); invalidateHeights(); }

  // terrain.ts:250
  double heightAt(double x, double z) {
    const int32_t i = hc.find(x, z, gen);
    if (i < 0) return hc.v[~i];
    const double h = heightNow(x, z);
    if ((size_t)i < hc.v.size()) hc.put(i, x, z, gen, h);
    return h;
  }

  // terrain.ts:291 A beach's own slope (render/beach-surf.ts `shoreRamp`): given the data's height, returns the ground's
  using HeightHook = std::function<double(double, double, double)>;
  const HeightHook& shore() const { return _shore; }
  void setShore(HeightHook v) { _shore = std::move(v); invalidateHeights(); }

  // terrain.ts:299 the raw ground as a park's grass is draped on it: below any street beside it
  double grassHeightAt(double x, double z) {
    double raw = rawHeightAt(x, z) + (squares ? squares->at(x, z) : 0);
    if (_plaza) raw = _plaza(x, z, raw);
    return grass ? grass(x, z, raw) : raw;
  }

  /** plazas made even (surfaces/plaza.hpp): given the ground without them, returns the ground */
  void setPlaza(HeightHook v) { _plaza = std::move(v); invalidateHeights(); }

  // terrain.ts:305 the quay walls: near one, the ground is read on the point's own side of it
  WallGround* walls() const { return _walls; }
  void setWalls(WallGround* v) { _walls = v; invalidateHeights(); }

  // terrain.ts:310 the post spacing of the ground shipped at a point (the tile's block, else the coarse grid's)
  double stepAt(double x, double z) const {
    if (blocks.size() > 0) {
      auto it = blocks.find(at(std::floor(x / tile), std::floor(z / tile)));
      if (it != blocks.end()) return it->second.step;
    }
    return t ? t->step : std::numeric_limits<double>::infinity();
  }

  // terrain.ts:316 inside a river: the ground held under the water's sheet (RIVER_CLAMP)
  const HeightHook& river() const { return _river; }
  void setRiver(HeightHook v) { _river = std::move(v); invalidateHeights(); }

  // terrain.ts:320 The elevation data itself, without the streets' levelling.
  double rawHeightAt(double x, double z) {
    const int32_t i = rc.find(x, z, gen);
    if (i < 0) return rc.v[~i];
    const double h = rawHeightNow(x, z);
    if ((size_t)i < rc.v.size()) rc.put(i, x, z, gen, h);
    return h;
  }

  // terrain.ts:378 Lift a mesh's vertices onto the ground. `positions` x, y, z triples.
  void drape(std::vector<double>& positions) {
    if (flat()) return;
    for (size_t i = 0; i < positions.size(); i += 3) positions[i + 1] += heightAt(positions[i], positions[i + 2]);
  }

  // terrain.ts:386 `drape` (or, `raw`, `drapeRaw`) in steps, pausing every DRAPE_SLICE vertices (the TS generator): call step() until false
  struct DrapeSteps {
    Terrain& terrain; std::vector<double>& positions; bool raw; size_t i = 0; long t = 0;
    bool step() {
      if (terrain.flat()) return false;
      for (; i < positions.size(); i += 3) {
        positions[i + 1] += raw ? terrain.grassHeightAt(positions[i], positions[i + 2]) : terrain.heightAt(positions[i], positions[i + 2]);
        if (++t % DRAPE_SLICE == 0) { i += 3; return true; }
      }
      return false;
    }
  };
  DrapeSteps drapeSteps(std::vector<double>& positions, bool raw = false) { return DrapeSteps{*this, positions, raw}; }

  // terrain.ts:396 Draped on the raw ground, ignoring the streets' levelling
  void drapeRaw(std::vector<double>& positions) {
    if (flat()) return;
    for (size_t i = 0; i < positions.size(); i += 3) positions[i + 1] += grassHeightAt(positions[i], positions[i + 2]);
  }

 private:
  /** the COARSE grid, from the index */
  std::shared_ptr<const PackedTerrain> t;  // (port: shared, read only; the TS holds one per City)
  /** the FINE per-tile blocks, by tile, added as tiles stream in */
  std::unordered_map<int32_t, Block> blocks;
  double tile;
  int32_t gen = 1;
  HeightCache hc, rc;
  std::vector<TerrainTweak> _tweaks;
  Hook _grade, _cut; HeightHook _open;
  HeightHook _shore, _river, _plaza;
  WallGround* _walls = nullptr;

  // terrain.ts:167 tiles are keyed by one packed integer (15 bits each)
  static int32_t at(double tx, double tz) { return ((toInt32(tx) & 0x7fff) << 15) | (toInt32(tz) & 0x7fff); }

  // terrain.ts:258
  double heightNow(double x, double z) {
    bool street = false; const double h = heightBase(x, z, street); const double s = street || !squares ? h : h + squares->at(x, z);      // (port) square_smooth.hpp
    return _plaza ? _plaza(x, z, s) : s;
  }
 public:
  std::unique_ptr<squares::Field> squares;      // (port) set by ground_rules.hpp
  /** the ground without square_smooth.hpp; `street`: a levelled street's or a cut's */
  double heightBase(double x, double z, bool& street) {
    // in a street's cut (into a tunnel mouth) what is drawn follows the street, below the ground
    std::optional<double> c;
    if (_cut) c = _cut(x, z);
    if (c) {
      street = true;
      if (!WALL_LOW_NO_LIFT || !_walls) return *c;
      const double raw = rawHeightAt(x, z);
      return *c > raw && lowOfWall(x, z) ? raw : *c;
    }
    const double raw = rawHeightAt(x, z);
    std::optional<double> g;
    if (_grade) g = _grade(x, z);
    if (!g) return raw;
    street = true;
    if (*g <= raw) return _open ? _open(x, z, raw) : raw;      // (port) a street under the bare ground: grade.hpp openAt
    return WALL_LOW_NO_LIFT && lowOfWall(x, z) ? raw : *g;
  }

 private:
  // terrain.ts:273 on a quay wall's low side, within its reach (WALL_LOW_NO_LIFT)
  bool lowOfWall(double x, double z) {
    return _walls && (_walls->side(x, z, stepAt(x, z)) < 0 || _walls->lowOfMore(x, z, stepAt(x, z), STEP_LOW));
  }

  // terrain.ts:328
  double rawHeightNow(double x, double z) {
    const std::array<double, 2>* q = _walls ? _walls->readAt(x, z, stepAt(x, z)) : nullptr;
    double h = q ? dataHeightAt((*q)[0], (*q)[1]) : dataHeightAt(x, z);
    if (_river) h = _river(x, z, h);
    return _shore ? _shore(x, z, h) : h;
  }

  // terrain.ts:335
  double dataHeightAt(double x, double z) const {
    if (blocks.size() > 0) {
      auto it = blocks.find(at(std::floor(x / tile), std::floor(z / tile)));
      if (it != blocks.end()) {
        const Block& b = it->second;
        const double fx = (x - std::floor(x / tile) * tile) / b.step;
        const double fz = (z - std::floor(z / tile) * tile) / b.step;
        const double ix = jsMax(0, jsMin(b.cols - 2, std::floor(fx)));
        const double iz = jsMax(0, jsMin(b.cols - 2, std::floor(fz)));
        const double tx = fx - ix;
        const double tz = fz - iz;
        const auto& d = b.dm;
        const double c = b.cols;
        const double a0 = d[(size_t)(iz * c + ix)] * (1 - tx) + d[(size_t)(iz * c + ix + 1)] * tx;
        const double b0 = d[(size_t)((iz + 1) * c + ix)] * (1 - tx) + d[(size_t)((iz + 1) * c + ix + 1)] * tx;
        return (a0 * (1 - tz) + b0 * tz) / 10;
      }
    }
    if (!t) return 0;
    const double fx = (x - t->x0) / t->step;
    const double fz = (z - t->z0) / t->step;
    const double ix = std::floor(fx);
    const double iz = std::floor(fz);
    const double tx = fx - ix;
    const double tz = fz - iz;
    auto h = [&](double cx, double cz) -> double {
      const double ax = jsMax(0, jsMin(t->cols - 1, cx));
      const double az = jsMax(0, jsMin(t->rows - 1, cz));
      return t->heights[(size_t)(az * t->cols + ax)];
    };
    const double a = h(ix, iz) * (1 - tx) + h(ix + 1, iz) * tx;
    const double b = h(ix, iz + 1) * (1 - tx) + h(ix + 1, iz + 1) * tx;
    return a * (1 - tz) + b * tz;
  }
};

// profileAt's point
struct ProfPt { double x = 0, z = 0; };
struct ProfileOut { double y = 0, grade = 0; };
struct WalkOut { double y = 0, at = 0; };

// terrain.ts:437 Height at a distance along the polyline, clamped to its ends, with the distance actually reached.
inline WalkOut walk(const std::vector<ProfPt>& points, const std::vector<double>& heights, double s) {
  double total = 0;
  for (size_t i = 1; i < points.size(); i++) total += jsHypot({points[i].x - points[i - 1].x, points[i].z - points[i - 1].z});
  const double clamped = jsMax(0, jsMin(total, s));
  double acc = 0;
  for (size_t i = 1; i < points.size(); i++) {
    const double d = jsHypot({points[i].x - points[i - 1].x, points[i].z - points[i - 1].z});
    if (acc + d >= clamped) {
      const double t = d == 0 ? 0 : (clamped - acc) / d;
      return {heights[i - 1] + (heights[i] - heights[i - 1]) * t, clamped};
    }
    acc += d;
  }
  return {heights[heights.size() - 1], clamped};
}

// terrain.ts:412 The height and the grade a street has at a point along it, from that street's own profile (`heights` may be null).
inline ProfileOut profileAt(const std::vector<ProfPt>& points, const std::vector<double>* heights, double s) {
  if (!heights || heights->size() != points.size() || points.size() < 2) return {0, 0};

  double acc = 0;
  size_t i = 1;
  for (; i < points.size(); i++) {
    const double d = jsHypot({points[i].x - points[i - 1].x, points[i].z - points[i - 1].z});
    if (acc + d >= s) break;
    acc += d;
  }
  i = std::min(i, points.size() - 1);
  const double seg = jsHypot({points[i].x - points[i - 1].x, points[i].z - points[i - 1].z});
  const double t = seg == 0 ? 0 : jsMax(0, jsMin(1, (s - acc) / seg));
  const double y = (*heights)[i - 1] + ((*heights)[i] - (*heights)[i - 1]) * t;

  // the grade over a window of about twenty metres either side, which is the scale a rider feels
  const double WINDOW = 20;
  const WalkOut back = walk(points, *heights, s - WINDOW);
  const WalkOut fwd = walk(points, *heights, s + WINDOW);
  const double run = fwd.at - back.at;
  return {y, run > 1 ? (fwd.y - back.y) / run : 0};
}

// terrain.ts:462 The ground under something that moves along a street, given the street's own level there (nullopt: none)
inline double nearLevel(double ground, std::optional<double> level, double tolerance = 1.5) {
  return level && std::fabs(ground - *level) > tolerance ? *level : ground;
}

}  // namespace geo
