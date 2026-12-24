// home_count: what the ground floors of San Francisco's street fronts are (geo/poi_fronts.hpp HOME_GROUND). From the repo root:  home_count > out.tsv ; TUNE_poi_fronts_HOME_GROUND=0 TUNE_home_windows_HOMES_ON=0 before
#define main pois_test_main
#include "landmark_shops.hpp"
#include "pois_test.cpp"
#undef main
int main() {
  tune::load(std::string(".") + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  loadStyles("src/city/styles.json"); loadSpecials(slurp("data/appearance/specials.json")); loadHandLooks(slurp("src/city/paris-looks.json"));
  const std::string city = "san-francisco"; CityData frame; frame.setup(".", city); pois::Index now; now.parse(slurp("port/assets/poi/" + city + ".bin")); shop_names_sf::christen(now);
  struct D { const char* name; double lat, lon; }; for (const D& d : {D{"Alamo Square", 37.7763, -122.4327}, D{"Mission", 37.7575, -122.4155}, D{"Sunset", 37.7540, -122.4900}}) {
    Area A(city, d.lat, d.lon, 1, &now); long real = 0, guess = 0, homes = 0, rooms = 0, both = 0;
    for (auto& kv : A.walls) for (const DrawnWall& w : kv.second) { if (!w.decided) continue; int r = 0, g = 0; for (const auto& s : w.spans) if (s.who) r++; else g++; real += r; guess += g; if (!r && !g) homes++; if (r) both++; }
    std::printf("%s\twalls with a real shop %ld\treal shops %ld\tguessed or empty shop fronts %ld\twalls without a shop %ld\n", d.name, both, real, guess, homes); (void)rooms;
  }
}
