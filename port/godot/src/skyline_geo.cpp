#include "skyline_geo.h"
#include <fstream>
#include <sstream>
#include "far_clusters.hpp"

namespace sky {
static bool slurp(const std::string& path, std::string& s) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;
  std::ostringstream ss; ss << f.rdbuf(); s = ss.str();
  return true;
}
bool buildFar(const std::string& root, double minH, std::vector<Item>& out) {
  const char* names[5] = {"oakland", "emeryville", "berkeley", "burlingame", "port-cranes"};
  geo::Json d[5];
  for (int i = 0; i < 5; i++) {
    std::string t;
    if (!slurp(root + "/src/city/sf/far/" + names[i] + ".json", t)) return false;
    d[i] = geo::Json::parse(t);
  }
  const auto es = geo::farclusters::farSkyline(d[0], d[1], d[2], d[3], d[4]);
  for (size_t i = 0; i < es.size(); i++) {
    geo::MeshBuilder mb;
    if (i < 4) geo::farclusters::cluster(mb, d[i], minH); else geo::farclusters::portOfOaklandCranes(mb, d[4]);
    Item it; it.name = es[i].name; it.procedural = es[i].procedural; it.lat = es[i].lat; it.lon = es[i].lon; it.ground = es[i].ground; it.heightM = es[i].heightM;
    it.boost = es[i].boost; it.hazeMax = es[i].hazeMax;
    it.positions = std::move(mb.positions); it.normals = std::move(mb.normals); it.uvs = std::move(mb.uvs); it.colors = std::move(mb.colors); it.indices = std::move(mb.indices);
    out.push_back(std::move(it));
  }
  return true;
}
}  // namespace sky
