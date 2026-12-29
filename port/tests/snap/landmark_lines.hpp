// snap/landmark_lines.hpp — the landmark builders without a city (tests/world_snap.cpp).
//   world_snap ported < NAMES   prints the names no C++ builder answers to (tools/landmarks-left.py asks)
//   world_snap skyline < NAMES  prints the names that draw nothing as a far stand-in on the skyline
//   world_snap builders NAMES   builds each name on three footprints and prints a hash of everything it hands over
#pragma once
#include <fstream>
#include <iostream>
#include "../../godot/src/landmarks_port.h"
#include "hash.hpp"

namespace snap {

inline int ported() {
  for (std::string name; std::getline(std::cin, name);)
    if (!name.empty() && !lmk::isPorted(name)) std::printf("%s\n", name.c_str());
  return 0;
}

inline int skyline() {
  for (std::string name; std::getline(std::cin, name);) {
    lmk::StairOut o;
    if (!name.empty() && !lmk::buildSkyline(name, 20, 20, 100, o)) std::printf("%s\n", name.c_str());
  }
  return 0;
}

inline void put(Hash& h, const lmk::Output& o) {
  h << o.positions << o.normals << o.uvs << o.colors << o.indices << o.cx << o.cz << o.y << o.rotation << o.modelH;
  h << o.clocks << o.fine << o.signs.size() << o.rotors.size() << o.decks.size() << o.water.size() << o.shopPanes.size();
  for (const auto& s : o.signs) h << s.type << s.text << s.h << s.x << s.y << s.z << s.heading << s.w;
  for (const auto& g : o.grounds) h << g;
}

inline int builders(const char* list) {
  const std::vector<std::vector<double>> RINGS = {
      {-15, -10, 15, -10, 15, 10, -15, 10},                         // a plain block
      {-30, -20, 34, -26, 30, 6, 4, 9, 6, 28, -26, 24},             // an L, askew
      {-9, -7, -2, -10, 6, -9, 11, -3, 9, 6, 2, 10, -6, 8, -11, 1}  // eight-sided
  };
  const double HEIGHTS[] = {24, 95, 9};
  std::ifstream in(list);
  for (std::string name; std::getline(in, name);) {
    Hash h;
    long long n = 0;
    for (size_t k = 0; k < RINGS.size(); k++) {
      lmk::Input i;
      i.proc = name, i.hasRing = true, i.ring = RINGS[k], i.buildingHeight = HEIGHTS[k];
      lmk::Output o;
      const bool ok = lmk::build(i, [](double x, double z) { return 5 + .02 * x - .01 * z; }, o);
      h << ok;
      put(h, o);
      n += (long long)o.indices.size() / 3;
    }
    std::printf("%s %lld %016llx\n", name.c_str(), n, (unsigned long long)h.h), std::fflush(stdout);
  }
  return 0;
}

}  // namespace snap
