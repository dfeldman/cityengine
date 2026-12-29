// zoo_species.hpp — the animals a herd can be of: model, size, gait, how they rest and walk. The herds themselves: data/cities/<city>/places/zoo-herds.json
#pragma once
#include <array>
#include <stdexcept>
#include <string>
#include <vector>
namespace geo {
namespace zoo {
constexpr double JS_PI_Z = 3.141592653589793;
struct Species { std::string name, file; double size, yaw, walk, turn, rest0, rest1, oddsWalk, oddsIdle, margin, spacing, walkMin, walkMax; std::string habitat; };
inline const std::vector<Species>& species() {
  static const std::vector<Species> s = {
    {"giraffe", "common/giraffe.glb", 4.8, 1.5707963267948966, 1.1, 0.45, 6, 18, 0.5, 0.3, 3.5, 6, 10, 45, ""},
    {"bison", "common/bison.glb", 3, 0, 1, 0.4, 8, 20, 0.35, 0.25, 3.5, 6, 10, 45, ""},
    {"elephant", "common/elephant.glb", 4.75, 0, 0.4, 0.35, 8, 22, 0.35, 0.3, 3.5, 7, 6, 22, ""},
    {"lion", "common/lion.glb", 2.75, 0, 0.72, 0.6, 12, 40, 0.25, 0.35, 3, 4, 6, 25, ""},
    {"deer", "common/deer.glb", 2.25, 0, 0.7, 0.6, 8, 25, 0.3, 0.3, 3, 4, 6, 25, "land"},
    {"doe", "common/doe.glb", 2.2, 0, 0.7, 0.6, 8, 25, 0.3, 0.3, 3, 4, 6, 25, "land"},
    {"fawn", "common/fawn.glb", 1.05, 0, 0.7, 1, 4, 14, 0.35, 0.3, 2, 3, 6, 25, "land"},
    {"bear", "common/bear.glb", 2.1, 0, 0.65, 0.6, 8, 25, 0.35, 0.25, 2.5, 4, 5, 20, ""},
    {"peacock", "common/peacock.glb", 1.7, 0, 0.45, 1.2, 4, 12, 0.45, 0.3, 1.5, 2.5, 4, 18, ""},
    {"flamingo", "common/flamingo.glb", 1.3, 1.5707963267948966, 0.3, 0.5, 10, 30, 0, 0.65, 0.4, 1.1, 2, 6, ""},
    {"swan", "common/swan.glb", 1.4, 0, 0.35, 0.35, 8, 25, 0.5, 0.3, 3, 3, 5, 25, "water"},
    {"goose", "common/goose.glb", 0.95, 0, 0.4, 1, 5, 15, 0.35, 0.25, 1.5, 1.6, 3, 12, ""},
    {"rabbit", "common/rabbit.glb", 0.42, 0, 0.8, 3, 4, 14, 0.3, 0.4, 1, 1.5, 1.5, 6, "land"},
  };
  return s;
}
inline const Species& speciesOf(const std::string& n) { for (const Species& s : species()) if (s.name == n) return s; throw std::runtime_error("zoo: no species " + n); }
}  // namespace zoo
}  // namespace geo
