// skyline_geo — the bay's skyline stand-ins' meshes (runtime/geo/far_clusters.hpp over src/city/sf/far/*.json) as plain vectors. Its own translation unit, as landmarks_port.cpp:
// geo/landmarks/kit.hpp + parts.hpp redefine names ground_port.h's geo headers already define.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "json.hpp"
namespace sky {
struct Item {
  std::string name, procedural;
  double lat = 0, lon = 0, ground = 0, heightM = 0, boost = 1, hazeMax = 1;  // far-clusters.ts FAR_SKYLINE
  std::vector<double> positions, normals, uvs, colors; std::vector<uint32_t> indices;
};
/** the five stand-ins from `<root>/src/city/sf/far/*.json`; buildings under minH metres are left out (0: all, as the TS). false: a file is missing */
bool buildFar(const geo::Json& towns, double minH, std::vector<Item>& out);
}  // namespace sky
