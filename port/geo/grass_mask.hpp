// grass_mask.hpp — port of src/render/grass-mask.ts (where the grass is, and which grass): the per-tile raster (rasterTile), the rider's window (GrassMask::near:
// type bytes x50 and the lifted ground-height window) and typeAt. No Babylon: `texture` is the `bytes` array and `heightTexture` the `heights` array, uploaded by the shell.
// v3 tile areas never carry `garden` / `meadow` (adapt.ts:166 copies neither; only the pre-v3 tiles.ts:282 path set them), so they are false here, as in the running game;
// `fullArea` is not passed by game.ts:1189 (area 0). Line by line, `// grass-mask.ts:<line>`.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "carriageways.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "layers.hpp"
#include "tile.hpp"

namespace geo {
namespace grassmask {

// grass-mask.ts:29
namespace GM {
TUNE(double, cell, 1); TUNE(double, meadowArea, 1000000); TUNE(double, pathClear, 0.25);
TUNE(int, window, 128);
TUNE(double, recentre, 8);
TUNE(int, heightCells, 65);
TUNE(double, lift, 0.02); TUNE(double, liftSlope, 0.8); TUNE(double, liftMax, 0.8); TUNE(double, shellLiftKeep, 0.15);
}  // namespace GM

constexpr uint8_t GRASS_NONE = 0, GRASS_MANICURED = 1, GRASS_LAWN = 2, GRASS_UNKEMPT = 3, GRASS_MEADOW = 4;
// grass-mask.ts:121
TUNE(double, COURT_CLEAR, 0.6);

// grass-mask.ts:51
inline double rankOf(const TileArea& a) {
  return a.kind == "paved" || a.kind == "lot" ? 0 : a.kind == "sand" || a.kind == "dirt" ? 2 : a.beds ? 1.5 : a.kind == "grass" ? 1.6 : a.kind == "pitch" ? 1.7 : 1;
}

struct Extra { std::vector<double> ring; int type; };
// grass-mask.ts:58
struct Options {
  std::function<double(double)> fullArea;                 // empty: area 0
  std::function<bool(double, double)> dry;
  std::function<double(double, double)> heightAt;
  std::function<std::vector<Extra>(const Rect&)> extra;
};

// grass-mask.ts:75 Even-odd scanline fill of a ring and its holes into the tile raster.
inline void fill(std::vector<uint8_t>& out, int n, const Rect& rect, const std::vector<const std::vector<double>*>& rings, uint8_t value, const std::function<uint8_t(double, double)>* valueFn = nullptr) {
  const double c = GM::cell;
  std::vector<double> xs;
  for (int row = 0; row < n; row++) {
    const double z = rect.z0 + (row + 0.5) * c;
    xs.clear();
    for (const auto* rp : rings) {
      const std::vector<double>& r = *rp;
      for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) {
        const double za = r[j + 1], zb = r[i + 1];
        if ((za > z) == (zb > z)) continue;
        xs.push_back(r[j] + (z - za) / (zb - za) * (r[i] - r[j]));
      }
    }
    if (xs.size() < 2) continue;
    std::sort(xs.begin(), xs.end());
    for (size_t k = 0; k + 1 < xs.size(); k += 2) {
      const double c0 = jsMax(0, std::ceil((xs[k] - rect.x0) / c - 0.5)), c1 = jsMin(n - 1, std::floor((xs[k + 1] - rect.x0) / c - 0.5));
      for (double col = c0; col <= c1; col++) out[(size_t)(row * n + (int)col)] = valueFn ? (*valueFn)(rect.x0 + (col + 0.5) * c, z) : value;
    }
  }
}

// grass-mask.ts:101 One tile's raster: n×n bytes, row-major from (x0, z0).
inline std::vector<uint8_t> rasterTile(const std::vector<TileArea>& areas, const std::vector<PackedEdge>* edges, const Rect& rect, const Options& opt = {}, const std::vector<PackedCourt>& courts = {}) {
  const int n = (int)jsRound((rect.x1 - rect.x0) / GM::cell);
  std::vector<uint8_t> out((size_t)n * n, 0);
  std::vector<const TileArea*> sorted;
  for (const TileArea& a : areas) sorted.push_back(&a);
  std::stable_sort(sorted.begin(), sorted.end(), [](const TileArea* p, const TileArea* q) { return rankOf(*p) - rankOf(*q) < 0; });
  for (const TileArea* ap : sorted) {
    const TileArea& a = *ap;
    uint8_t type = GRASS_NONE;
    // (a.garden / a.meadow: false in a v3 tile, see the header)
    if (a.kind == "pitch" || (a.kind == "park" && false)) type = GRASS_MANICURED;
    else if ((a.kind == "park" && !a.beds) || a.kind == "grass") {
      const double area = opt.fullArea ? opt.fullArea(a.of) : 0;
      type = (a.kind == "park" && false) || area > GM::meadowArea ? GRASS_MEADOW : GRASS_LAWN;
    }
    std::vector<const std::vector<double>*> rings{&a.ring};
    for (const Flat& h : a.holes) rings.push_back(&h);
    if (type != GRASS_NONE && opt.dry) {
      const uint8_t ty = type;
      const std::function<uint8_t(double, double)> fn = [&opt, ty](double x, double z) -> uint8_t { return opt.dry(x, z) ? GRASS_MEADOW : ty; };
      fill(out, n, rect, rings, 0, &fn);
    } else fill(out, n, rect, rings, type);
  }
  if (opt.extra) for (const Extra& e : opt.extra(rect)) fill(out, n, rect, {&e.ring}, (uint8_t)e.type);
  for (const PackedCourt& c : courts) {
    if (c.sport == "soccer" || c.sport == "rugby" || c.sport == "handball" || c.sport == "american_football" || c.sport == "playground") continue;
    const double ca = jsCos(c.heading), sa = jsSin(c.heading), hl = c.len / 2 + COURT_CLEAR, hw = c.wid / 2 + COURT_CLEAR;
    std::vector<double> ring;
    const double uv[4][2] = {{-hl, -hw}, {hl, -hw}, {hl, hw}, {-hl, hw}};
    for (const auto& q : uv) { ring.push_back(c.x + q[0] * ca - q[1] * sa); ring.push_back(c.z + q[0] * sa + q[1] * ca); }
    fill(out, n, rect, {&ring}, GRASS_NONE);
  }
  if (edges && !edges->empty()) {
    const Carriageways ways(*edges, true);
    for (int row = 0; row < n; row++)
      for (int col = 0; col < n; col++) {
        const size_t i = (size_t)row * n + col;
        if (out[i] && ways.onPaving(rect.x0 + (col + 0.5) * GM::cell, rect.z0 + (row + 0.5) * GM::cell, GM::pathClear)) out[i] = GRASS_NONE;
      }
  }
  return out;
}

struct MaskTile { Rect rect; std::vector<uint8_t> cells; };
struct Origin { double x = 0, z = 0, size = GM::window * GM::cell; };

// grass-mask.ts:150
class GrassMask {
 public:
  Options opt;
  std::map<std::string, MaskTile> tiles;
  std::vector<uint8_t> bytes = std::vector<uint8_t>((size_t)GM::window * GM::window, 0);   // the R8 texture
  std::vector<float> heights = std::vector<float>((size_t)GM::heightCells * GM::heightCells, 0.f);   // the R32F height texture (when opt.heightAt)
  Origin origin;
  bool hasHeightTexture() const { return (bool)opt.heightAt; }

  explicit GrassMask(Options o = {}) : opt(std::move(o)) {}

  // grass-mask.ts:187 the layer's build/release
  void build(const std::string& key, const TileData& tile, const Rect& rect) { tiles[key] = {rect, rasterTile(tile.areas, &tile.edges, rect, opt, tile.courts)}; stale = true; }
  void release(const std::string& k) { if (tiles.erase(k)) stale = true; }

  // grass-mask.ts:197 the type at a world point
  int typeAt(double x, double z) const {
    for (const auto& kv : tiles) {
      const MaskTile& t = kv.second;
      if (x < t.rect.x0 || x >= t.rect.x1 || z < t.rect.z0 || z >= t.rect.z1) continue;
      const int n = (int)jsRound((t.rect.x1 - t.rect.x0) / GM::cell);
      return t.cells[(size_t)(std::floor((z - t.rect.z0) / GM::cell) * n + std::floor((x - t.rect.x0) / GM::cell))];
    }
    return GRASS_NONE;
  }

  // grass-mask.ts:208 Each frame: cheap unless the rider has moved GM.recentre metres or a tile arrived. Returns true when redrawn.
  bool near(double x, double z) {
    if (!stale && std::fabs(x - cx) < GM::recentre && std::fabs(z - cz) < GM::recentre) return false;
    cx = x; cz = z; stale = false;
    const double c = GM::cell;
    const int w = GM::window;
    const double x0 = std::floor(x / c - w / 2) * c, z0 = std::floor(z / c - w / 2) * c;
    origin.x = x0; origin.z = z0;
    std::fill(bytes.begin(), bytes.end(), 0);
    for (const auto& kv : tiles) {
      const MaskTile& t = kv.second;
      if (t.rect.x1 <= x0 || t.rect.x0 >= x0 + w * c || t.rect.z1 <= z0 || t.rect.z0 >= z0 + w * c) continue;
      const int n = (int)jsRound((t.rect.x1 - t.rect.x0) / c);
      const int ox = (int)jsRound((t.rect.x0 - x0) / c), oz = (int)jsRound((t.rect.z0 - z0) / c);
      const int r0 = std::max(0, -oz), r1 = std::min(n, w - oz), q0 = std::max(0, -ox), q1 = std::min(n, w - ox);
      for (int r = r0; r < r1; r++) {
        const uint8_t* src = &t.cells[(size_t)r * n + q0];
        const size_t len = q1 > q0 ? (size_t)(q1 - q0) : 0, dst = (size_t)(oz + r) * w + ox + q0;
        for (size_t q = 0; q < len; q++) bytes[dst + q] = (uint8_t)(src[q] * 50);
      }
    }
    if (opt.heightAt) {
      const int h = GM::heightCells;
      const double step = (w * c) / (h - 1);
      for (int r = 0; r < h; r++) for (int q = 0; q < h; q++) heights[(size_t)r * h + q] = (float)opt.heightAt(x0 + q * step, z0 + r * step);
      const std::vector<float> hs = heights;
      for (int r = 0; r < h; r++) for (int q = 0; q < h; q++) {
        const size_t i = (size_t)r * h + q;
        const double gx = ((double)hs[(size_t)r * h + std::min(h - 1, q + 1)] - (double)hs[(size_t)r * h + std::max(0, q - 1)]) / (2 * step);
        const double gz = ((double)hs[(size_t)std::min(h - 1, r + 1) * h + q] - (double)hs[(size_t)std::max(0, r - 1) * h + q]) / (2 * step);
        heights[i] = (float)((double)hs[i] + jsMin(GM::liftMax, GM::lift + GM::liftSlope * jsHypot({gx, gz})));
      }
    }
    return true;
  }

 private:
  double cx = INFINITY, cz = INFINITY;
  bool stale = true;
};

}  // namespace grassmask
}  // namespace geo
