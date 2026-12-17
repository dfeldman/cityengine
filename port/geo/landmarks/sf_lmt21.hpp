// lmT21 dispatch: has/build over the SF long-tail builders agent lmT21 ported. Wired once into landmarks_test.cpp and landmarks_port.cpp.
#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include "sf_lmt21_stanne.hpp"
#include "sf_lmt21_sfmoma.hpp"

namespace geo {
namespace lmt21 {

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::unordered_map<std::string, Fn>& tbl() {
  static const std::unordered_map<std::string, Fn> T = {
    {"stAnneOfTheSunset_850_Judah", &sf_lmt21_stanne_ts::stAnneOfTheSunset_850_Judah},
    {"sfmoma_151_third", &sf_lmt21_sfmoma_ts::sfmoma_151_third},
  };
  return T;
}
inline bool has(const std::string& key) { return tbl().count(key) != 0; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  auto it = tbl().find(key);
  if (it == tbl().end()) return false;
  it->second(out, fit);
  return true;
}

}  // namespace lmt21
}  // namespace geo
