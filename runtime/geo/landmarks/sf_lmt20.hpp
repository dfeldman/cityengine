// lmT20 dispatch: the last SF notable.ts builders (sf_notable_i.hpp). Wired once into landmarks_test.cpp and landmarks_port.cpp. Namespace geo::lmt20.
#pragma once
#include <string>
#include "sf_notable_i.hpp"

namespace geo {
namespace lmt20 {
inline bool has(const std::string& key) { return sf_notable_i_ts::has(key); }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) { return sf_notable_i_ts::build(key, out, fit); }
}  // namespace lmt20
}  // namespace geo
