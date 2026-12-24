// rooms_sf_count: which photographed rooms San Francisco's places and halls get, by kind (geo/shop_interiors.hpp refined(), geo/room_slots.hpp). From the repo root: rooms_sf_count [phone]
#define main pois_test_main
#include "landmark_shops.hpp"
#include "pois_test.cpp"
#undef main
struct Glass { int use, storeys, slot; double x, z, nx, nz, wall; }; static std::vector<Glass> glass; static std::mutex glassMu;
int main(int argc, char** argv) {
  namespace si = shop_interiors; namespace rs = room_slots; si::phoneSheet = argc > 1;
  tune::load("./port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  for (int c : {0, 1}) std::printf("city %d: %d rooms, slots %zu of %d\n", c, si::roomCount(c), rs::setOf(c).slots.size(), rs::MOST);
  loadStyles("src/city/styles.json"); loadSpecials(slurp("data/appearance/specials.json")); loadHandLooks(slurp("src/city/paris-looks.json"));
  const std::string city = "san-francisco"; CityData frame; frame.setup(".", city); pois::Index now; now.parse(slurp("port/assets/poi/" + city + ".bin")); shop_names_sf::christen(now);
  const auto kindAt = [&](int q) -> std::string { for (const auto& r : si::roomRuns(1)) if (q >= r.first && q < r.first + r.count) return r.kind; return "?"; };
  struct Nothing {}; const auto t0 = clock(); poi_fronts::Decider D; D.init(now, false, poi_fronts::Palettes{}); std::printf("turns: %zu places in %.2f s\n", D.turns.size(), (double)(clock() - t0) / CLOCKS_PER_SEC);
  const Point mid = frame.proj->toLocal({37.7910, -122.4030}); std::map<std::string, std::array<long, 2>> n; std::map<std::string, std::vector<std::string>> eg; struct R { double x, z; int room; }; std::vector<R> all;
  for (const auto& kv : now.tiles) for (const auto& p : kv.second) {
    if (poi_bays::isClosed(p)) continue; const int q = si::roomFor(si::Region::Sf, std::max(0, si::tradeNamed(si::Region::Sf, p.trade, p.name)), p.name, p.x, p.z, p.kind, D.turns.count(&p) ? D.turns.at(&p) : -1);
    const std::string k = kindAt(q); n[k][0]++; if (std::hypot(p.x - mid.x, p.z - mid.z) < 900) { n[k][1]++; all.push_back({p.x, p.z, q}); if (eg[k].size() < 4) eg[k].push_back(p.name.substr(0, 22)); }
  }
  for (const auto& kv : n) { std::printf("%-12s %6ld city %5ld downtown ", kv.first.c_str(), kv.second[0], kv.second[1]); for (const auto& e : eg[kv.first]) std::printf(" | %s", e.c_str()); std::printf("\n"); }
  long twins = 0, near = 0; for (const R& a : all) { bool t = false, k = false; for (const R& b : all) if (&a != &b && std::hypot(a.x - b.x, a.z - b.z) < 20) { k = k || kindAt(a.room) == kindAt(b.room); t = t || a.room == b.room; } twins += t; near += k; }
  std::printf("downtown places %zu, with one of their kind within 20 m %ld, with the very same room %ld\n", all.size(), near, twins);
  rs::hallSpy = [](uint8_t u, int st, int sl, double x, double z, double nx, double nz, double wall) { std::lock_guard<std::mutex> g(glassMu); glass.push_back({u, st, sl, x, z, nx, nz, wall}); };
  Area A(city, 37.7922, -122.3990, 1, &now); auto uses = std::make_shared<building_use::Table>(); uses->parse(slurp("port/assets/poi/" + city + "-use.bin")); A.env->uses = uses; glass.clear();
  { const Point p = A.city.proj->toLocal({37.7922, -122.3990}); const int tx = (int)std::floor(p.x / A.city.TILE), tz = (int)std::floor(p.z / A.city.TILE);
    for (int dx = -2; dx <= 2; dx++) for (int dz = -2; dz <= 2; dz++) { std::map<std::string, MeshBuilder> by; buildingsStep(*A.env, tileKeyStr(tx + dx, tz + dz), by, {}, [](const BuildingCall&, const std::exception&) {}); } }
  const auto& set = rs::setOf(1); std::map<std::string, long> got; std::vector<std::string> seen;
  for (const Glass& g : glass) { const std::string k = g.slot < 0 ? (g.wall < 4.5 ? "none (narrow wall)" : "none (corner or odds)") : kindAt(set.slots[(size_t)g.slot].room); got["use " + std::to_string(g.use) + (g.storeys >= 8 ? " high " : " low ") + k]++;
    if (k == "tower" && g.wall > 18 && g.storeys >= 12 && seen.size() < 400) { const LatLon e = frame.proj->toLatLon({g.x + g.nx * 11, g.z + g.nz * 11}); char b[200]; std::snprintf(b, sizeof b, "tower %d storeys, wall %.0f m: ll=%.6f,%.6f bearing=%.0f room %d", g.storeys, g.wall, e.lat, e.lon, std::fmod(std::atan2(-g.nx, g.nz) * 180 / 3.14159265 + 360, 360), set.slots[(size_t)g.slot].room); seen.push_back(b); } }
  for (const auto& kv : got) std::printf("glass at the street, %s: %ld\n", kv.first.c_str(), kv.second);
  for (size_t i = 0; i < seen.size(); i += std::max<size_t>(1, seen.size() / 8)) std::printf("%s\n", seen[i].c_str());
  std::map<std::string, int> shown;   // a camera before some of the real shops of each new kind
  for (auto& kv : A.walls) for (const DrawnWall& w : kv.second) for (const auto& q : w.spans) { if (!q.who || q.shut || q.room < 0 || w.len < 6 || q.t1 - q.t0 < 4) continue; const std::string k = kindAt(q.room);
    static const std::set<std::string> want{"hotelbar", "cocktail", "dive", "sportsbar", "winebar", "dimsum", "sushi", "whitecloth", "inn", "gallery"}; if (!want.count(k) || shown[k]++ >= 4) continue;
    const double t = (q.t0 + q.t1) / 2, ux = (w.bx - w.ax) / w.len, uz = (w.bz - w.az) / w.len; const sg::Frame f = sg::wallFrame(w); const LatLon e = frame.proj->toLatLon({w.ax + ux * t + f.nx * 8, w.az + uz * t + f.nz * 8});
    std::printf("CAM %s room %d %s: ll=%.6f,%.6f bearing=%.0f\n", k.c_str(), q.room, ((const pois::Poi*)q.who)->name.substr(0, 26).c_str(), e.lat, e.lon, std::fmod(std::atan2(-f.nx, f.nz) * 180 / 3.14159265 + 360, 360)); }
}
