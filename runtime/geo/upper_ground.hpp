#pragma once
// upper_ground.hpp — PORT-ONLY (24 December): the street's level beside a lid. Where a road runs under a square the bake pulled the height posts down to the lower road; the lid (lidtop, lidroad) stands at street level, but
// between two posts, 4 m and more, the ground outside the lid slid down with them: the holes along its rim, and every plate laid on that ground dipped into them. The true level (IGN's lidar ground, joined to the lid's
// level on one side and the untouched ground on the other) is kept for just those cells, .5 m apart, in assets/upper/CITY.bin (made by build/live/upper/gen.py). Raw ground: paving, riders, people, cars and houses all get it.
// Never lowers anything; nothing within a lower road. GP_NOUPPER=1: off.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include "datafs.hpp"
#include "tune.hpp"
namespace geo::upper {
TUNE(bool, ON, true);
TUNE(bool, SMOOTH_LID, true);   // a lid's top is one surface through all its streets (city_ground.hpp lidLevel)
TUNE(double, LID_ROUND, 15);    // m round a lid whose streets its top runs out to
constexpr double CELL = .5; constexpr int B = 32; constexpr int16_t NONE = -32768;
struct Levels {
  std::unordered_map<int64_t, std::vector<int16_t>> at; size_t cells = 0;
  static int64_t key(int a, int b) { return ((int64_t)a << 32) ^ (uint32_t)b; }
  bool read(const std::string& s) {
    if (s.size() < 8 || std::memcmp(s.data(), "UPG1", 4)) return false; uint32_t n = 0; std::memcpy(&n, s.data() + 4, 4); size_t p = 8;
    for (uint32_t i = 0; i < n; i++) { int32_t h[3]; if (p + 12 > s.size()) return false; std::memcpy(h, s.data() + p, 12); p += 12; if (h[2] < 0 || p + (size_t)h[2] * 2 > s.size()) return false;
      for (int k = 0; k < h[2]; k++, p += 2) { int16_t v; std::memcpy(&v, s.data() + p, 2); const int x = h[0] + k, z = h[1]; auto& b = at[key(x >> 5, z >> 5)]; if (b.empty()) b.assign(B * B, NONE); b[(z & 31) * B + (x & 31)] = v; cells++; } }
    return true;
  }
  int16_t cell(int x, int z) const { const auto i = at.find(key(x >> 5, z >> 5)); return i == at.end() ? NONE : i->second[(z & 31) * B + (x & 31)]; }
  double over(double x, double z, double h) const {
    const double fx = x / CELL, fz = z / CELL; const int a = (int)std::floor(fx), b = (int)std::floor(fz); const double u = fx - a, v = fz - b; double s = 0, w = 0;
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { const int16_t c = cell(a + i, b + j); if (c == NONE) continue; const double q = (i ? u : 1 - u) * (j ? v : 1 - v); s += c * .01 * q; w += q; }
    return w < .5 ? h : std::max(h, s / w);
  }
};
inline bool lids() { static const bool off = std::getenv("GP_NOUPPER"); return SMOOTH_LID && !off; }
/** the level between streets: each counts by 1 / distance^6, so on a street it is that street's own */
template <class Segs> double among(const Segs& segs, double x, double z, double none) {
  double w = 0, s = 0; for (const auto& g : segs) { const double dx = g.bx - g.ax, dz = g.bz - g.az, l = dx * dx + dz * dz, t = l > 1e-9 ? std::min(1., std::max(0., ((x - g.ax) * dx + (z - g.az) * dz) / l)) : 0, ex = g.ax + dx * t - x, ez = g.az + dz * t - z, d = ex * ex + ez * ez + .01, q = 1 / (d * d * d); w += q; s += q * (g.ha + (g.hb - g.ha) * t); }
  return w > 0 ? s / w : none;
}
using Hook = std::function<double(double, double, double)>;
/** the terrain's last word on its raw height (Terrain::setShore), with the levels laid over it; `root`: any path into the project before "/public/" */
inline Hook with(Hook before, std::string root, const std::string& city) {
  static const bool off = std::getenv("GP_NOUPPER"); if (!ON || off) return before; static std::mutex m; static std::unordered_map<std::string, std::shared_ptr<Levels>> all;
  if (const size_t p = root.find("/public/"); p != std::string::npos) root.resize(p);
  std::shared_ptr<Levels> l; { std::lock_guard<std::mutex> g(m); auto& e = all[root + "|" + city]; if (!e) { e = std::make_shared<Levels>(); std::string s; if (datafs::read(root + "/runtime/assets/upper/" + city + ".bin", s) && !e->read(s)) e->at.clear(); } l = e; }
  if (l->at.empty()) return before;
  return [before, l](double x, double z, double h) { return l->over(x, z, before ? before(x, z, h) : h); };
}
}  // namespace geo::upper
