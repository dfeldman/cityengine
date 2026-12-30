// letters3d_file.hpp — runtime/assets/signs/letters3d.bin: the outlines of the sign typefaces, written by tools/letters-bake.py, read once when a sign first asks.
// "L3D1", count of styles, each a length and its name; count of letters, each style, character, where it starts; count of numbers, the numbers (int16; all else int32).
// A letter: advance, loops, their lengths, points, x y ..., triangles, i j k ...
#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "datafs.hpp"
namespace geo { namespace letters3d {
struct Outlines { std::vector<std::string> styles; std::vector<std::array<int32_t, 3>> index; std::vector<int16_t> numbers; };
inline Outlines readOutlines() {
  const std::string path = datafs::root() + "/runtime/assets/signs/letters3d.bin";
  Outlines o;
  std::string b;
  if (!datafs::read(path, b) || b.size() < 12 || b.compare(0, 4, "L3D1") != 0) { std::fprintf(stderr, "[letters3d] no %s: signs without letters\n", path.c_str()); return o; }
  size_t at = 4;
  const auto number = [&]() { int32_t v = 0; if (at + 4 <= b.size()) std::memcpy(&v, b.data() + at, 4); at += 4; return v; };
  const auto fill = [&](auto& list, size_t n) {
    const size_t bytes = n * sizeof(list[0]);
    if (at + bytes > b.size()) return;
    list.resize(n); std::memcpy(list.data(), b.data() + at, bytes); at += bytes;
  };
  for (int n = number(); n > 0; n--) { const size_t len = (size_t)number(); o.styles.push_back(b.substr(at, len)); at += len; }
  fill(o.index, (size_t)number()); fill(o.numbers, (size_t)number());
  return o;
}
/** never thrown away: the glyphs point into it */
inline const Outlines& outlines() { static const Outlines* o = new Outlines(readOutlines()); return *o; }
}}  // namespace geo::letters3d
