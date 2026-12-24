// Port of src/city/wall-ground.ts WallGround (lines 1-188). THE GROUND AT A QUAY WALL: near a wall every point reads the ground on
// ITS OWN side, clear of the post cell the wall cuts. The stone (render/quays.ts): WG_THICK on the high side (the RIGHT of a -> b),
// and a deck zone's wall (parapet set) WG_TOE more on the low side.
// TODO wall-ground.ts:212 refineAtWalls (mesh refinement; needs Mesh3 + Terrain, not ported yet)
#pragma once
#include <cstring>
#include <memory>
#include <mutex>
#include "tune.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <unordered_map>
#include <vector>
#include "jsnum.hpp"

namespace geo {

// package.ts:424 QuayWall (only what WallGround reads)
struct QuayWall {
  double ax = 0, az = 0, bx = 0, bz = 0, top = 0, low = 0, cap = 0;
  /** a deck zone's wall: its parapet's height in metres (0: none) */
  std::optional<double> parapet;
  /** (port) not mapped, laid along a step of the ground (step_walls.hpp): 1 limestone, 2 rendered stone, 3 concrete; 0: a mapped one */
  int found = 0;
};

// wall-ground.ts:19 off: the ground read as shipped
TUNE(bool, WG_ON, true);
// wall-ground.ts:21 the stone's thickness on the high side, and a deck zone's toe on the low side
TUNE(double, WG_THICK, 0.6); TUNE(double, WG_TOE, 1.1);
// wall-ground.ts:23 a point this far past the stone (m, and at least WG_CLEAR_CELLS post cells) reads the ground as shipped
TUNE(double, WG_CLEAR, 1.5); TUNE(double, WG_CLEAR_CELLS, 1.45);
// wall-ground.ts:25 not over ground shipped coarser than this (m)
TUNE(double, WG_MAX_STEP, 4);
// wall-ground.ts:27 a piece reaches this far past its ends along its line (m)
TUNE(double, WG_END, 0.3);
// wall-ground.ts:29 the index's cell (m): at least this, and at least the reach / WG_CELL_REACH
TUNE(double, WG_CELL, 8); TUNE(double, WG_CELL_REACH, 1);
// wall-ground.ts:38 per piece: ax, az, ux, uz, len, toe
TUNE(int, PF, 6);

// wall-ground.ts:44 the pieces of a set of walls (PF numbers each). (The TS caches them per walls array in a WeakMap; here each
// WallGround builds its own.)
inline std::vector<double> piecesOf(const std::vector<QuayWall>& walls) {
  std::vector<double> out; out.reserve(walls.size() * 6);
  for (const QuayWall& w : walls) {
    const double len = jsHypot({w.bx - w.ax, w.bz - w.az});
    if (len < 0.2) continue;
    out.insert(out.end(), {w.ax, w.az, (w.bx - w.ax) / len, (w.bz - w.az) / len, len, w.parapet ? WG_TOE : 0});
  }
  return out;
}

// (port) a table that is only read once it is built. The two CityData and the ground City each make a WallGround of the same walls, for
// threads of their own (the answers in it are reused); equal tables are held once: 25 MB in Paris
template <class T> struct Table {
  std::shared_ptr<std::vector<T>> v = std::make_shared<std::vector<T>>();
  void operator=(std::vector<T>&& o) { v = std::make_shared<std::vector<T>>(std::move(o)); }
  void assign(size_t n, T x) { v = std::make_shared<std::vector<T>>(n, x); }
  size_t size() const { return v->size(); }
  T& operator[](size_t i) { return (*v)[i]; }
  const T& operator[](size_t i) const { return (*v)[i]; }
  void pool() {
    static std::mutex mu; static std::vector<std::weak_ptr<std::vector<T>>> all; if (v->empty()) return; std::lock_guard<std::mutex> g(mu);
    for (size_t i = 0; i < all.size();) { auto o = all[i].lock(); if (!o) { all[i] = all.back(); all.pop_back(); continue; } if (o->size() == v->size() && std::memcmp(o->data(), v->data(), v->size() * sizeof(T)) == 0) { v = o; return; } i++; }
    all.push_back(v);
  }
};

// wall-ground.ts:56
class WallGround {
 public:
  size_t count;
  /** (port) the unmapped walls (step_walls.hpp), asked where no mapped one reaches */
  WallGround* more = nullptr;
  /** `land`: how much further the reach runs on the high side (m) */
  double land;

  // wall-ground.ts:71
  explicit WallGround(const std::vector<QuayWall>& walls, double land_ = 0) : land(land_) {
    const double reach = WG_TOE + WG_CLEAR + WG_MAX_STEP * WG_CLEAR_CELLS + land;
    const double C = cell = jsMax(WG_CELL, reach / WG_CELL_REACH);
    P = piecesOf(walls);
    const size_t n = count = P.size() / PF;
    // Only the cells the reach can touch, not the whole box round it
    auto cells = [&](size_t i, auto&& f) {
      const size_t o = i * PF;
      const double ax = P[o], az = P[o + 1], ux = P[o + 2], uz = P[o + 3], len = P[o + 4];
      const double bx = ax + ux * len, bz = az + uz * len, far = reach + WG_END + C * 0.7071067811865476;  // Math.SQRT1_2
      for (double cx = std::floor((jsMin(ax, bx) - reach) / C); cx <= std::floor((jsMax(ax, bx) + reach) / C); cx++)
        for (double cz = std::floor((jsMin(az, bz) - reach) / C); cz <= std::floor((jsMax(az, bz) + reach) / C); cz++) {
          const double dx = (cx + 0.5) * C - ax, dz = (cz + 0.5) * C - az;
          const double t = jsMax(0, jsMin(len, dx * ux + dz * uz));
          if (jsHypot({dx - t * ux, dz - t * uz}) <= far) f(key(cx, cz));
        }
    };
    // Map<number, number> keeps insertion order: the runs are numbered in it
    std::unordered_map<int32_t, double> counts;
    std::vector<int32_t> order;
    for (size_t i = 0; i < n; i++) cells(i, [&](int32_t k) { auto it = counts.find(k); if (it == counts.end()) { counts[k] = 1; order.push_back(k); } else it->second += 1; });
    size_t cap = 16;
    while ((double)cap < (double)counts.size() * 2) cap *= 2;
    hk.assign(cap, 0); hv.assign(cap, 0); mask = (int32_t)(cap - 1);
    start.assign(counts.size() + 1, 0);
    uint32_t r = 0, at = 0;
    for (int32_t k : order) {
      const double c = counts[k];
      int32_t h = hash(k) & mask;
      while (hv[h]) h = (h + 1) & mask;
      hk[h] = k; hv[h] = (int32_t)(r + 1);
      start[r] = at; counts[k] = at; at += (uint32_t)c; r++;
    }
    start[r] = at;
    ent.assign(at, 0);
    // (counts now holds each run's next free slot)
    for (size_t i = 0; i < n; i++) cells(i, [&](int32_t k) { const uint32_t s = (uint32_t)counts[k]; ent[s] = (uint32_t)i; counts[k] = s + 1; });
    P.pool(); hk.pool(); hv.pool(); start.pool(); ent.pool();
  }

  // wall-ground.ts:177 where to read the ground for a point near a wall (nullptr: where it is), for ground shipped at `step` m.
  // The answer is reused: read it before the next call.
  const std::array<double, 2>* readAt(double x, double z, double step) {
    if (step > WG_MAX_STEP) return nullptr;
    const double c = clearFor(step);
    const int o = find(x, z, c);
    if (o < 0) return more ? more->readAt(x, z, step) : nullptr;
    const double toe = P[o + 5], s = fs, mid = (WG_THICK - toe) / 2;
    const double to = s >= mid ? jsMax(s, WG_THICK + c) : jsMin(s, -toe - c);
    if (to == s) return nullptr;
    at[0] = x + P[o + 3] * (to - s); at[1] = z - P[o + 2] * (to - s);
    return &at;
  }

  // wall-ground.ts:189 signed metres from the walls' steps, + on a high side: the MOST landward over every wall whose reach holds the
  // point, nullopt out of every reach
  std::optional<double> signed_(double x, double z, double step) {
    if (step > WG_MAX_STEP) return std::nullopt;
    run(x, z);
    if (r0 == r1) return std::nullopt;
    const double clear = clearFor(step);
    std::optional<double> best;
    for (uint32_t e = r0; e < r1; e++) {
      const size_t o = (size_t)ent[e] * PF;
      const double dx = x - P[o], dz = z - P[o + 1], t = dx * P[o + 2] + dz * P[o + 3];
      if (t < -WG_END || t > P[o + 4] + WG_END) continue;
      const double s = dx * P[o + 3] - dz * P[o + 2], toe = P[o + 5];
      if (s > WG_THICK + clear + land || s < -toe - clear) continue;
      const double v = s - (WG_THICK - toe) / 2;
      if (!best || v > *best) best = v;
    }
    return best;
  }

  // wall-ground.ts:206 which side of the nearest wall's step the point is on (+1 high, -1 low), 0 out of every wall's reach
  /** (port) before an unmapped wall's foot, up to `reach` out: no street lifts the ground there */
  bool lowOfMore(double x, double z, double step, double reach) { if (!more || step > WG_MAX_STEP) return false; const int o = more->find(x, z, reach); return o >= 0 && more->fs < (WG_THICK - more->P[o + 5]) / 2; }
  double side(double x, double z, double step) {
    if (step > WG_MAX_STEP) return 0;
    const int o = find(x, z, clearFor(step));
    return o >= 0 ? (fs >= (WG_THICK - P[o + 5]) / 2 ? 1 : -1) : more ? more->side(x, z, step) : 0;
  }

 private:
  /** the pieces, PF numbers each */
  Table<double> P;
  double cell = 0;
  /** the hash: cell key, and (its run's number + 1), 0 = empty */
  Table<int32_t> hk, hv;
  int32_t mask = 0;
  /** run r's piece numbers are ent[start[r] .. start[r + 1]) */
  Table<uint32_t> start, ent;
  uint32_t r0 = 0, r1 = 0;
  /** `find`'s signed s for the piece it returned */
  double fs = 0;
  /** `readAt`'s answer, reused */
  std::array<double, 2> at{0, 0};

  // wall-ground.ts:117
  static int32_t key(double cx, double cz) { return (int32_t)(((uint32_t)toInt32(cx) & 0xffffu) << 16 | ((uint32_t)toInt32(cz) & 0xffffu)); }
  // wall-ground.ts:118
  static int32_t hash(int32_t k) { return (int32_t)((uint32_t)imul(k, 0x9e3779b1) >> 7); }
  // wall-ground.ts:120 the run of piece numbers for the cell holding (x, z), as [r0, r1) in `ent` (equal: none)
  void run(double x, double z) {
    const int32_t k = key(std::floor(x / cell), std::floor(z / cell));
    int32_t h = hash(k) & mask;
    for (;;) {
      const int32_t v = hv[h];
      if (!v) { r0 = r1 = 0; return; }
      if (hk[h] == k) { r0 = start[v - 1]; r1 = start[v]; return; }
      h = (h + 1) & mask;
    }
  }
  // wall-ground.ts:140 the nearest piece (its offset into P, or -1) whose reach holds the point (its signed s left in `fs`)
  int find(double x, double z, double clear) {
    run(x, z);
    double bs = 0, bd = std::numeric_limits<double>::infinity();
    int best = -1;
    for (uint32_t e = r0; e < r1; e++) {
      const size_t o = (size_t)ent[e] * PF;
      const double dx = x - P[o], dz = z - P[o + 1], t = dx * P[o + 2] + dz * P[o + 3];
      if (t < -WG_END || t > P[o + 4] + WG_END) continue;
      const double s = dx * P[o + 3] - dz * P[o + 2], toe = P[o + 5];
      if (s > WG_THICK + clear + land || s < -toe - clear) continue;
      const double d = std::fabs(s - (WG_THICK - toe) / 2);
      if (d < bd) { bd = d; best = (int)o; bs = s; }
    }
    fs = bs;
    return best;
  }
  // wall-ground.ts:156
  double clearFor(double step) const { return jsMax(WG_CLEAR, step * WG_CLEAR_CELLS); }
};

}  // namespace geo
