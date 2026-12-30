// home_count: what the ground floors of San Francisco's street fronts are (geo/poi_fronts.hpp HOME_GROUND). From the repo root:  home_count > out.tsv ; TUNE_poi_fronts_HOME_GROUND=0 TUNE_home_windows_HOMES_ON=0 before
#define main pois_test_main
#include "landmark_shops.hpp"
#include "pois_test.cpp"
#undef main
int main() {
  tune::load(std::string(".") + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  loadStyles("runtime/data/buildings/styles.json"); loadSpecials(slurp("data/appearance/specials.json")); loadHandLooks(*profile::load(".", "paris-centre"));
  const std::string city = "san-francisco"; CityData frame; frame.setup(".", city); pois::Index now; now.parse(slurp("runtime/assets/poi/" + city + ".bin")); shop_names::christen(*frame.profile->words, now);
  struct D { const char* name; double lat, lon; }; for (const D& d : {D{"Alamo Square", 37.7763, -122.4327}, D{"Mission", 37.7575, -122.4155}, D{"Sunset", 37.7540, -122.4900}}) {
    Area A(city, d.lat, d.lon, 1, &now); long real = 0, guess = 0, homes = 0; std::vector<const DrawnWall*> all;
    for (auto& kv : A.walls) { bool any = false, r = false, g = false; for (const DrawnWall& w : kv.second) { all.push_back(&w); any = any || w.decided; for (const auto& q : w.spans) (q.who ? r : g) = true; } if (any) (r ? real : g ? guess : homes)++; }
    std::printf("%s\thouses with a real shop %ld\twith only a guessed or empty shop front %ld\twith homes at the street %ld\n", d.name, real, guess, homes);
    // places to look from: 9 m before the middle of a row of fronts across a street
    const auto dist = [](const DrawnWall& w, double x, double z) { const double ex = w.bx - w.ax, ez = w.bz - w.az, t = std::max(0., std::min(1., ((x - w.ax) * ex + (z - w.az) * ez) / (w.len * w.len + 1e-9))); return std::hypot(w.ax + ex * t - x, w.az + ez * t - z); };
    std::vector<std::pair<int, std::string>> best; const Point mid = A.city.proj->toLocal({d.lat, d.lon});
    for (const DrawnWall* w : all) { const double x = (w->ax + w->bx) / 2, z = (w->az + w->bz) / 2; if (w->len < 5.5 || w->len > 13 || w->top - w->base < 7 || std::hypot(x - mid.x, z - mid.z) > 260) continue;
      const double ux = (w->bx - w->ax) / w->len, uz = (w->bz - w->az) / w->len; const sg::Frame f = sg::wallFrame(*w); bool clear = true, over = false; int row = 0;
      for (const DrawnWall* q : all) { if (std::hypot(q->ax - x, q->az - z) > 45) continue; for (double o : {3., 6., 9., 12.}) for (double a : {-9., 0., 9.}) if (dist(*q, x + f.nx * o + ux * a, z + f.nz * o + uz * a) < 1.6) clear = false; if (!clear) break;
        const sg::Frame g = sg::wallFrame(*q); const double qx = (q->ax + q->bx) / 2 - x, qz = (q->az + q->bz) / 2 - z, out = qx * f.nx + qz * f.nz, al = qx * ux + qz * uz; if (g.nx * f.nx + g.nz * f.nz < -.95 && out > 14 && out < 28 && std::fabs(al) < 8) over = true; if (g.nx * f.nx + g.nz * f.nz > .97 && std::fabs(out) < 1.5 && std::fabs(al) < 22 && q->len > 5) row++; }
      if (!clear || !over) continue; const LatLon t = A.city.proj->toLatLon({x + ux * 3, z + uz * 3}), c = A.city.proj->toLatLon({x + f.nx * 8.5 - ux * 6, z + f.nz * 8.5 - uz * 6}); char b[160]; std::snprintf(b, 160, "CAM\tll=%.6f,%.6f from=%.6f,%.6f", t.lat, t.lon, c.lat, c.lon); best.push_back({row, b}); }
    std::sort(best.rbegin(), best.rend()); for (size_t k = 0; k < best.size() && k < 24; k += 8) std::printf("%s %s row %d\n", best[k].second.c_str(), d.name, best[k].first);
  }
}
