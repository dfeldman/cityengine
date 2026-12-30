// bridge_masks_file.hpp — runtime/assets/bridges/masks.bin: carved heads for the keystones of a bridge, two levels each, written by tools/masks-bin.py. Read once, when a bridge
// with heads is first built. "MSK1", count of heads; then for each head and level: points, triangles, depth (int32), the points (int16 x, y, z, light), the triangles (uint16).
// Heads from Paris Musees' photographs of the original stones (CC0).
#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "datafs.hpp"
namespace geo { namespace masks {
struct Head { int nv = 0, nt = 0, depth = 1; std::vector<int16_t> v; std::vector<uint16_t> f; };   // v: x, y, z in thousandths of the height, and the light that gets in (0..255)
inline const std::vector<std::array<Head, 2>>& heads() {
  static const std::vector<std::array<Head, 2>> all = [] {
    const std::string path = datafs::root() + "/runtime/assets/bridges/masks.bin";
    std::vector<std::array<Head, 2>> list;
    std::string b;
    if (!datafs::read(path, b) || b.size() < 8 || b.compare(0, 4, "MSK1") != 0) { std::fprintf(stderr, "[masks] no %s: a bridge without heads\n", path.c_str()); return list; }
    size_t at = 4;
    const auto take = [&](void* to, size_t n) { if (at + n <= b.size()) std::memcpy(to, b.data() + at, n); at += n; };
    int32_t count = 0;
    take(&count, 4);
    list.resize((size_t)count);
    for (auto& two : list) for (Head& h : two) {
      int32_t n[3] = {};
      take(n, 12);
      h.nv = n[0]; h.nt = n[1]; h.depth = n[2];
      h.v.resize((size_t)h.nv * 4); h.f.resize((size_t)h.nt * 3);
      take(h.v.data(), h.v.size() * 2); take(h.f.data(), h.f.size() * 2);
    }
    return list;
  }();
  return all;
}
}}  // namespace geo::masks
