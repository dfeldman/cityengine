// front_styles_test: geo/front_styles.hpp over real tiles: which share of the houses on avenues, in Haussmann's quarters, the faubourgs and the old centre
// ends as a Haussmann front, before and after; and that FRONTS off changes nothing.   front_styles_test REPO [city]
#include <cstdio>
#include <map>
#include "tile_full.hpp"
#include "city_data.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string root = argc > 1 ? argv[1] : ".", name = argc > 2 ? argv[2] : "paris-centre"; int bad = 0;
  loadStyles(root + "/runtime/data/buildings/styles.json");
  const std::string dir = root + "/public/cities/" + name + "/v3/"; const Json index = Json::parse(cityReadFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]}; const Projection proj({index["origin"]["lat"].n, index["origin"]["lon"].n}); const auto c = proj.toLocal({48.8550, 2.3470}); const ProfilePtr profile = profile::load(root, name); const auto& FQ = profile->places<places::FrontQuarters>();
  const auto ll = [&](double x, double z) { const auto l = proj.toLatLon({x, z}); return std::make_pair(l.lat, l.lon); };
  std::map<std::string, std::map<std::string, int>> was, now; int n = 0;
  for (int tx = -26; tx <= 26; tx += 2) for (int tz = -20; tz <= 20; tz += 2) {
    std::string text; if (!readTileText(dir + std::to_string(tx) + "_" + std::to_string(tz) + ".json", text)) continue;
    TileData t = adaptTile(Json::parse(text), idx), o = t;
    FRONTS = false; if (front_styles::restyle(t, FQ, ll, c.x, c.z)) bad++;
    FRONTS = true; n += front_styles::restyle(t, FQ, ll, c.x, c.z);
    TileData again = o; front_styles::restyle(again, FQ, ll, c.x, c.z);
    for (size_t i = 0; i < t.buildings.size(); i++) {
      const PackedBuilding &a = o.buildings[i], &b = t.buildings[i]; if (again.buildings[i].style != b.style) bad++;
      if (a.partOf || a.height.value_or(0) < 13.5 || (a.archetype && *a.archetype == "parishouse")) continue;
      const double d = std::hypot(a.ring[0] - c.x, a.ring[1] - c.z); if (d > 5600) continue; const auto p = ll(a.ring[0], a.ring[1]); const auto q = front_styles::quarterOf(FQ, p.first, p.second);
      const std::string k = front_styles::onGrandStreet(o, a.ring) ? "grand street" : q == front_styles::Quarter::Old ? "old centre" : q == front_styles::Quarter::Haussmann ? "his quarters" : d > 3400 ? "outer" : "faubourg";
      was[k][a.style]++; now[k][b.style]++;
    }
  }
  for (auto& [k, m] : now) { int s = 0; for (auto& e : m) s += e.second; std::printf("%-13s %5d:", k.c_str(), s); for (auto& [st, v] : m) std::printf(" %s %.0f>%.0f%%", st.c_str(), 100.0 * was[k][st] / s, 100.0 * v / s); std::puts(""); }
  std::printf("%d changed, %d bad\n%s\n", n, bad, bad || !n ? "FAIL" : "ok"); return bad || !n;
}
