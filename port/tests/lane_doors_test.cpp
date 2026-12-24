// lane_doors_test: what stands before a wall where the ground is a lane, and see-through rooms in houses too small for them. From the repo root (as poi_bays_test):
//   bin/lane_doors_test site CITY lat lon [radius]   every house and road there: area, narrowest side, part, style, shops, walls and their kerbs
#define BAYS_MAIN bays_test_main
#include "poi_bays_test.cpp"
static double areaOf(const Flat& r) { double s = 0; const size_t m = r.size() / 2; for (size_t i = 0, j = m - 1; i < m; j = i++) s += r[j * 2] * r[i * 2 + 1] - r[i * 2] * r[j * 2 + 1]; return std::fabs(s) / 2; }
static double segD(double x, double z, double ax, double az, double bx, double bz) { const double sx = bx - ax, sz = bz - az, t = std::clamp(((x - ax) * sx + (z - az) * sz) / std::max(1e-9, sx * sx + sz * sz), 0., 1.); return std::hypot(ax + sx * t - x, az + sz * t - z); }
int main(int argc, char** argv) {
  if (argc < 5) return 2; loadStyles("src/city/styles.json"); loadSpecials(slurp("data/appearance/specials.json")); loadHandLooks(slurp("src/city/paris-looks.json"));
  tune::load("port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p, std::ios::binary); if (!f) return false; o.assign(std::istreambuf_iterator<char>(f), {}); return true; });
  const std::string mode = argv[1], city = argv[2]; const pois::Index now = places("port/assets/poi/" + city + ".bin"); const double lat = std::atof(argv[3]), lon = std::atof(argv[4]);
  if (mode == "site") {
    const double R = argc > 5 ? std::atof(argv[5]) : 25; Area a(city, lat, lon, 0, &now); const Point p = a.city.proj->toLocal({lat, lon}); std::printf("at %.1f %.1f tile %d,%d\n", p.x, p.z, a.centreX, a.centreZ);
    std::set<double> seen; for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const TileData* t = a.city.tileAt(tileKeyStr(a.centreX + dx, a.centreZ + dz))) {
      const auto one = [&](const PackedBuilding& b, const char* what) { const size_t n = b.ring.size() / 2; double d = 1e9; for (size_t i = 0; i < n; i++) { const size_t j = (i + 1) % n; d = std::min(d, segD(p.x, p.z, b.ring[i * 2], b.ring[i * 2 + 1], b.ring[j * 2], b.ring[j * 2 + 1])); } if (d > R) return;
        std::printf("%s %.0f d %.1f area %.0f part %.0f style %s arch %s h %.1f min %.1f noShops %d", what, b.id, d, areaOf(b.ring), b.partOf.value_or(0), b.style.c_str(), b.archetype.value_or("").c_str(), b.height.value_or(-1), b.minHeight.value_or(0), b.noShops);
        std::printf(" walls"); if (const auto w = a.walls.find(b.id); w != a.walls.end()) for (const auto& q : w->second) std::printf(" [%.1f shops %zu spans %zu]", q.len, q.shops.size(), q.spans.size()); std::printf("\n"); };
      for (const auto& b : t->buildings) one(b, "house"); for (const auto& b : t->claimedBuildings) one(b, "CLAIMED");
      for (const auto& l : t->landmarks) if (std::hypot(l.x - p.x, l.z - p.z) < R + 60) std::printf("LANDMARK %.0f %s %s d %.0f\n", l.id, l.name.c_str(), l.kind.c_str(), std::hypot(l.x - p.x, l.z - p.z));
      for (const auto& e : t->edges) { double d = 1e9; for (size_t i = 3; i < e.points.size(); i += 2) d = std::min(d, segD(p.x, p.z, e.points[i - 3], e.points[i - 2], e.points[i - 1], e.points[i])); if (d > R || !seen.insert(e.id).second) continue; std::printf("edge %.0f d %.1f width %.1f walk %.1f foot %d kind %s service %s name %s\n", e.id, d, e.width, e.walk, e.foot, e.kind.c_str(), e.service.value_or("").c_str(), e.name.value_or("").c_str()); } }
    return 0;
  }
  return 2;
}
