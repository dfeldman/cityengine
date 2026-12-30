// under_check.cpp: every place where a street runs under a deck (under_check CITY [NAME]): what is over it, head room, length.   g++ -std=c++17 -O2 -Ibase -Igeo -Iengine/include tests/under_check.cpp -lz
#include <cstdio>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "underpass.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "san-francisco", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine"; const char* only = argc > 2 ? argv[2] : nullptr;
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); std::vector<std::pair<int, int>> all; for (const Json& t : cd.index["tiles"].a) all.push_back({(int)t["tx"].n, (int)t["ty"].n});
  for (size_t i = 0; i < all.size(); i += 64) { std::vector<std::pair<int, int>> some(all.begin() + i, all.begin() + std::min(all.size(), i + 64)); for (auto& lt : cd.readSome(some)) if (lt.present) city.ingest(lt.t); }
  std::vector<underpass::Spot> v; for (auto& k : all) for (auto& s : underpass::spots(city, k.first, k.second)) v.push_back(s); std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.len > b.len; }); double m = 0; for (auto& s : v) m += s.len; std::printf("%s: %zu places, %.0f m\n", name.c_str(), v.size(), m);
  for (auto& s : v) { const std::string t = s.over + " over " + s.under; if (only && t.find(only) == std::string::npos) continue; std::printf("%5.0f m  %-60s %s x=%.0f z=%.0f y=%.1f room %.1f heading %.0f\n", s.len, t.substr(0, 60).c_str(), s.foot ? "foot" : "road", s.x, s.z, s.y, s.top - s.y, std::fmod(std::atan2(s.ux, s.uz) * 180 / M_PI + 360, 360)); }
}
