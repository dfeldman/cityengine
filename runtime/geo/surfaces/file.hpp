// surfaces/file.hpp — reads post/surfaces.bin (written by runtime/tools/postbake/surf/bin.py, which describes it). The bytes are read once and
// shared by all who ask; a tile's surfaces are unpacked when that tile is first asked for. A city without the file has no surfaces.
#pragma once
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include "datafs.hpp"
#include "surface.hpp"

namespace geo {
namespace surfaces {

class File {
 public:
  explicit File(std::string bytes) : s(std::move(bytes)) {
    if (s.size() < 20 || std::memcmp(s.data(), "SRF1", 4)) { s.clear(); return; }
    size_t p = 4; n = take<uint32_t>(p); tiles = take<uint32_t>(p); entries = take<uint32_t>(p); T = take<float>(p);
    if (!(T > 0) || recordsAt() > s.size()) { s.clear(); n = tiles = 0; }
  }
  double tile() const { return T; }
  bool empty() const { return tiles == 0; }
  size_t size() const { return n; }

  /** the numbers of the surfaces that reach into a tile */
  std::vector<uint32_t> in(int tx, int tz) const {
    size_t lo = 0, hi = tiles;
    while (lo < hi) {
      const size_t mid = (lo + hi) / 2; size_t p = 20 + 16 * mid; const int x = take<int32_t>(p), z = take<int32_t>(p);
      if (std::make_pair(x, z) < std::make_pair(tx, tz)) lo = mid + 1; else hi = mid;
    }
    if (lo >= tiles) return {};
    size_t p = 20 + 16 * lo; const int x = take<int32_t>(p), z = take<int32_t>(p); const uint32_t first = take<uint32_t>(p), count = take<uint32_t>(p);
    if (x != tx || z != tz || (size_t)first + count > entries) return {};
    std::vector<uint32_t> out(count); std::memcpy(out.data(), s.data() + 20 + 16 * tiles + 4 * (size_t)first, 4 * (size_t)count);
    return out;
  }

  /** null when the record is broken */
  std::shared_ptr<const Surface> read(uint32_t i) const {
    if (i >= n) return nullptr;
    size_t q = 20 + 16 * tiles + 4 * entries + 4 * (size_t)i; size_t p = take<uint32_t>(q); const size_t end = take<uint32_t>(q);
    if (end > s.size() || p + 60 > end) return nullptr;
    auto o = std::make_shared<Surface>();
    o->kind = (Kind)take<uint8_t>(p); o->ribbon = take<uint8_t>(p) & 1;
    const int rings = take<uint16_t>(p), roads = take<uint16_t>(p); p += 2;
    o->id = take<int64_t>(p); o->x = take<double>(p); o->z = take<double>(p);
    o->a = take<float>(p); o->b = take<float>(p); o->c = take<float>(p); o->thick = take<float>(p); o->clear = take<float>(p);
    const float unit = take<float>(p);
    for (int r = 0; r < rings; r++) {
      if (p + 2 > end) return nullptr;
      const int m = take<uint16_t>(p); if (p + (size_t)m * (o->ribbon ? 8 : 4) + (o->ribbon ? 4 : 0) > end) return nullptr;
      if (o->ribbon) o->half = take<float>(p);
      std::vector<float> line;
      for (int k = 0; k < m; k++) {
        const float x = take<int16_t>(p) * unit, z = take<int16_t>(p) * unit; line.push_back(x); line.push_back(z);
        if (o->ribbon) o->heights.push_back(take<float>(p));
      }
      if (m > 1) o->rings.push_back(std::move(line));
    }
    if (o->rings.empty() || p + (size_t)roads * 18 > end) return nullptr;
    for (int r = 0; r < roads; r++) {
      Road w; w.ax = take<int16_t>(p) * unit; w.az = take<int16_t>(p) * unit; w.bx = take<int16_t>(p) * unit; w.bz = take<int16_t>(p) * unit;
      w.reach = take<uint16_t>(p) * .01f; w.ya = take<float>(p); w.yb = take<float>(p); o->roads.push_back(w);
    }
    o->box(); return o;
  }

 private:
  std::string s; size_t n = 0, tiles = 0, entries = 0; float T = 200;
  size_t recordsAt() const { return 20 + 16 * tiles + 4 * entries + 4 * (n + 1); }
  template <class V> V take(size_t& p) const { V v; std::memcpy(&v, s.data() + p, sizeof v); p += sizeof v; return v; }
};

/** the file of a city, given its bake's folder (".../public/cities/CITY/v3/"). Never null. */
inline std::shared_ptr<const File> open(const std::string& v3) {
  static std::mutex m; static std::map<std::string, std::weak_ptr<const File>> all;
  const size_t cut = v3.rfind("/v3"); if (cut == std::string::npos) return std::make_shared<const File>(std::string());
  const std::string path = v3.substr(0, cut) + "/post/surfaces.bin";
  std::lock_guard<std::mutex> lock(m);
  if (auto f = all[path].lock()) return f;
  std::string bytes; if (!datafs::read(path, bytes)) bytes.clear();
  auto f = std::make_shared<const File>(std::move(bytes)); all[path] = f; return f;
}

}  // namespace surfaces
}  // namespace geo
