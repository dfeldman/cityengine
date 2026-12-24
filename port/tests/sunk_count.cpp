// sunk_count: ordinary shops whose glass or door stands off the pavement in front of them (geo/shop_steps.hpp). From the repo root:
//   sunk_count CITY N k m  > out.tsv      N tiles spread over the city, part k of m. One line a shop: lat lon | glass under the pavement, over it, door under (-) or over (+), m | what is drawn
//   TUNE_shop_steps_STEPS=0 before        (a sill is 0.45 over its floor: "over" is counted from there)
#define main pois_test_main
#include "landmark_shops.hpp"
#include "pois_test.cpp"
#undef main
int main(int argc, char** argv) {
  const std::string city = argv[1]; const int N = std::atoi(argv[2]), part = std::atoi(argv[3]), parts = std::atoi(argv[4]);
  tune::load(std::string(".") + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  loadStyles("src/city/styles.json"); loadSpecials(slurp("data/appearance/specials.json")); loadHandLooks(slurp("src/city/paris-looks.json"));
  CityData frame; frame.setup(".", city); std::vector<std::pair<int, int>> tiles; for (const Json& t : frame.index["tiles"].a) if (t["buildings"].n > 20) tiles.push_back({(int)t["tx"].n, (int)t["ty"].n});
  std::sort(tiles.begin(), tiles.end()); std::mt19937 rng(11); std::shuffle(tiles.begin(), tiles.end(), rng);
  if (const char* at = std::getenv("AT")) { double la, lo; std::sscanf(at, "%lf,%lf", &la, &lo); const Point p = frame.proj->toLocal({la, lo}); tiles = {{(int)std::floor(p.x / frame.TILE), (int)std::floor(p.z / frame.TILE)}}; }
  pois::Index now; now.parse(slurp("port/assets/poi/" + city + ".bin")); if (city == "san-francisco") shop_names_sf::christen(now); else shop_names_sf::know(now);
  for (int i = part; i < N && i < (int)tiles.size(); i += parts) {
    const LatLon g = frame.proj->toLatLon({(tiles[i].first + .5) * frame.TILE, (tiles[i].second + .5) * frame.TILE}); Area A(city, g.lat, g.lon, 0, &now);
    for (auto& kv : A.walls) for (const DrawnWall& w : kv.second) {
      const double ux = (w.bx - w.ax) / w.len, uz = (w.bz - w.az) / w.len; const sg::Frame f = sg::wallFrame(w); if ((int)std::floor((w.ax + w.bx) / 2 / frame.TILE) != tiles[i].first || (int)std::floor((w.az + w.bz) / 2 / frame.TILE) != tiles[i].second) continue;
      const auto G = [&](double t) { return A.env->heightAt(w.ax + ux * t + f.nx * .8, w.az + uz * t + f.nz * .8) - w.base; };
      for (const auto& s : w.spans) { if (s.panes.empty()) continue; double low = 0, high = 0, door = 0; std::string sig; char b[96];
        for (const auto& p : s.panes) { std::snprintf(b, 96, "%.2f-%.2f@%.2f%s ", p[0], p[1], p[2], p[3] > 0 ? "x" : ""); sig += b; if (p[3] > 0) continue; for (double t = p[0]; t <= p[1] + 1e-6; t += std::max(.2, (p[1] - p[0]) / 8)) { low = std::max(low, G(t) - p[2]); high = std::max(high, p[2] - .45 - G(t)); } }
        if (s.d1 > s.d0) door = s.floor - G((s.d0 + s.d1) / 2);
        const double m = (s.t0 + s.t1) / 2; const LatLon ll = frame.proj->toLatLon({w.ax + ux * m, w.az + uz * m}); std::printf("SHOP\t%.6f,%.6f\t%.2f\t%.2f\t%.2f\t%.0f\t%.2f %s\t%s\n", ll.lat, ll.lon, low, high, door, std::fmod(std::atan2(-f.nx, -f.nz) * 57.29578 + 360, 360), s.floor, sig.c_str(), s.trade.c_str()); }
    }
  }
}
