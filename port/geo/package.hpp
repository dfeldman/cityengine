// Port of the helpers of src/city/package.ts that grade.ts and carriageways.ts import (geo::PackedEdge is in tile.hpp).
#pragma once
#include <set>
#include <string>
#include <vector>
#include "jsnum.hpp"
#include "tile.hpp"

namespace geo {

// `v || 1e-9`
inline double jsOr1Eps(double v) { return (v == 0 || std::isnan(v)) ? 1e-9 : v; }

struct XZ { double x, z; };

// package.ts:511
inline std::vector<XZ> unpackPoints(const std::vector<double>& flat) {
  std::vector<XZ> out;
  for (size_t i = 0; i < flat.size(); i += 2) out.push_back({flat[i], flat[i + 1]});
  return out;
}

// package.ts:536 (SHALLOW)
inline bool shallowKind(const std::string& k) { return k == "footway" || k == "path" || k == "pedestrian" || k == "cycleway"; }

// package.ts:540 Is a way on the open ground (drawn, and ridden)? Not a tunnel; at layer -1 only a walk or a cycle track that is not a tunnel.
// (`e` needs tunnel, layer (optional<double>), bridge, kind: a PackedEdge)
template <class E>
inline bool onSurface(const E& e) {
  const double layer = e.layer ? *e.layer : 0;
  return !e.tunnel && (layer >= 0 || !!e.bridge || (layer == -1 && shallowKind(e.kind)));
}

}  // namespace geo
