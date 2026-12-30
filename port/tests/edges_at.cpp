// edges_at: the named ways of a city and all that share a node with them, with their heights and the ground under them.   edges_at CITY X Z WAY...
#include <cstdio>
#include <set>
#include "city_data.hpp"
#include "tile_full.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string root = std::getenv("ENGINE_REPO"), name = argv[1]; CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double X = atof(argv[2]), Z = atof(argv[3]); const auto [x, z] = cd.tileOf(X, Z);
  std::set<std::pair<int,int>> w; for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) w.insert({x + i, z + j}); std::set<double> want; for (int i = 4; i < argc; i++) want.insert(atof(argv[i]));
  auto tiles = cd.readSome({w.begin(), w.end()}, 4); cd.ingest(tiles); std::set<double> nodes, once;
  for (int pass = 0; pass < 2; pass++) for (auto& lt : tiles) if (lt.present) for (auto& e : lt.t.edges) { const bool in = want.count(e.id); if (pass == 0) { if (in) nodes.insert(e.a), nodes.insert(e.b); continue; }
    if (!nodes.count(e.a) && !nodes.count(e.b)) continue; if (!once.insert(e.id).second) continue; auto p = unpackPoints(e.points);
    std::printf("%s%.0f %s '%s' layer %.0f%s%s%s%s a %.0f b %.0f:", in ? "* " : "  ", e.id, e.kind.c_str(), e.name ? e.name->c_str() : "", e.layer.value_or(0), e.tunnel ? " tunnel" : "", e.bore ? " bore" : "", e.bridge ? " bridge" : "", e.foot ? " foot" : "", e.a, e.b);
    for (size_t i = 0; i < p.size(); i += std::max<size_t>(1, p.size() / 5)) std::printf(" (%.0f,%.0f h %.2f g %.2f)", p[i].x, p[i].z, e.heights ? (*e.heights)[i] : NAN, cd.terrain->heightAt(p[i].x, p[i].z)); std::printf(" end (%.0f,%.0f h %.2f)\n", p.back().x, p.back().z, e.heights ? e.heights->back() : NAN); }
}
