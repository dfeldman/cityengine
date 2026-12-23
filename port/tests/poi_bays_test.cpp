// poi_bays_test: geo/poi_bays.hpp and its hook in geo/signs.hpp, on the real tiles. From the repo root, on ml1 (tools/ml1.sh):
//   bin/poi_bays_test                      the rules (fill, shutters) and a few tiles of each city: nothing made up, nothing overlapping, any order alike
//   bin/poi_bays_test count CITY N [k m]   N tiles spread over the city (part k of m): how many shop bays, and what each shows, with
//                                          the tile's own names / pois.bin (OSM + Overture) / assets/poi (the registers added)
#define main pois_test_main
#include "pois_test.cpp"
#include "shop_interiors.hpp"
#undef main
namespace pb = geo::poi_bays;

static pois::Index places(const std::string& p) { pois::Index i; i.parse(slurp(p)); return i; }

static int count(const std::string& city, int N, int part, int parts) {
  CityData frame; frame.setup(".", city);
  std::vector<std::pair<int, int>> tiles;
  for (const Json& t : frame.index["tiles"].a) if (t["buildings"].n > 20) tiles.push_back({(int)t["tx"].n, (int)t["ty"].n});
  if (const char* c = std::getenv("MIDDLE")) {  // MIDDLE=lat,lon,km: only the tiles that near
    double la, lo, km; std::sscanf(c, "%lf,%lf,%lf", &la, &lo, &km); const Point m = frame.proj->toLocal({la, lo});
    tiles.erase(std::remove_if(tiles.begin(), tiles.end(), [&](const std::pair<int, int>& t) { return std::hypot((t.first + 0.5) * frame.TILE - m.x, (t.second + 0.5) * frame.TILE - m.z) > km * 1000; }), tiles.end());
  }
  std::sort(tiles.begin(), tiles.end());
  std::mt19937 rng(11); std::shuffle(tiles.begin(), tiles.end(), rng);
  const pois::Index before = places("public/cities/" + city + "/pois.bin"), now = places("port/assets/poi/" + city + ".bin");
  const pois::Index* use[4] = {nullptr, &before, &now, &now};  // 3: and the buildings built by them (poi_fronts.hpp)
  sg::Counts sum[4]; long named[4] = {}, wall[4] = {}, made[4] = {}; double ms[4] = {}, build[2] = {}; long verts[2] = {};
  for (int i = part; i < N && i < (int)tiles.size(); i += parts) {
    const LatLon g = frame.proj->toLatLon({(tiles[(size_t)i].first + 0.5) * frame.TILE, (tiles[(size_t)i].second + 0.5) * frame.TILE});
    Area plain(city, g.lat, g.lon, 0), by(city, g.lat, g.lon, 0, &now);
    build[0] += plain.buildMs; build[1] += by.buildMs; verts[0] += plain.verts; verts[1] += by.verts;
    for (int m = 0; m < 4; m++) {
      Area& a = m == 3 ? by : plain;
      const sg::Signs S(city, a.reg, {}, {}, {}, {}, a.city.TILE);
      const auto t0 = std::chrono::steady_clock::now();
      const sg::Result r = a.signs(S, a.centreX, a.centreZ, use[m]);
      ms[m] += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
      sum[m].bays += r.c.bays; sum[m].bayShop += r.c.bayShop; sum[m].bayTrade += r.c.bayTrade; sum[m].bayJoined += r.c.bayJoined; sum[m].bayPlain += r.c.bayPlain; sum[m].bayShut += r.c.bayShut;
      sum[m].noRoom += r.c.noRoom; sum[m].bayUnsigned += r.c.bayUnsigned; sum[m].bayless += r.c.bayless; sum[m].fronted += r.c.fronted; sum[m].bayNobody += r.c.bayNobody; sum[m].onBay += r.c.onBay; sum[m].onWall += r.c.onWall; for (int q = 0; q < 9; q++) sum[m].bySource[(size_t)q] += r.c.bySource[(size_t)q];
      for (const sg::Hung& h : r.hung) {
        if (!h.real) { if (h.trade.empty()) made[m]++; continue; }
        bool on = false; for (const auto& b : h.wall->shops) if (h.slot.t >= b[0] - 0.3 && h.slot.t <= b[1] + 0.3) on = true;
        if (h.source != 8) (on ? named : wall)[m]++;
      }
    }
  }
  for (int m = 0; m < 4; m++) {
    const sg::Counts& c = sum[m];
    std::printf("ROW %d %d %ld %ld %ld %d %d %d %d %d %d %d %d %.0f", m, (m == 3 ? sum[3] : sum[2]).bays, named[m], wall[m], made[m], c.bayTrade, c.bayJoined, c.bayPlain, c.bayShut, c.noRoom, c.fronted, c.onBay, c.onWall, ms[m]);
    for (int q = 0; q < 9; q++) std::printf(" %d", c.bySource[(size_t)q]);
    std::printf(" %d %d %d %d\n", c.bayShop, c.bayNobody, c.bayUnsigned, c.bayless);
  }
  std::printf("BUILD %.0f %.0f %ld %ld\n", build[0], build[1], verts[0], verts[1]);
  return 0;
}

int main(int argc, char** argv) {
  loadStyles("src/city/styles.json"); loadSpecials(slurp("data/appearance/specials.json")); loadHandLooks(slurp("src/city/paris-looks.json"));
  if (argc > 3 && std::string(argv[1]) == "count") return count(argv[2], std::atoi(argv[3]), argc > 4 ? std::atoi(argv[4]) : 0, argc > 5 ? std::atoi(argv[5]) : 1);

  // the rules: a wall of ten 3.5 m bays, a shop on the third, a vacancy filing by the ninth
  std::vector<pb::Bay> bays;
  for (int i = 0; i < 10; i++) bays.push_back({0, i * 4.0, i * 4.0 + 3.5, 1000 + i * 4.0 + 1.75, 50, 0, 1, i == 2 ? 7 : -1});
  pois::Poi shut; shut.x = 1034; shut.z = 45; shut.trade = "closed"; shut.source = 7;
  std::vector<char> seen(10, 0); bool vacant = false;
  for (const pb::Fill& f : pb::fill(bays, true, {&shut}, 20)) {
    for (size_t i = f.bay0; i <= f.bay1; i++) { check(!seen[i], "a bay has one front"); seen[i] = 1; if (i == 8 && f.what == pb::Fill::Closed) vacant = true; }
    if (f.what == pb::Fill::Joined) check(f.shop == 7 && f.bay0 >= 1 && f.bay1 <= 4, "a shop grows only over its neighbours");
    if (f.what == pb::Fill::Trade) check(!f.trade.empty(), "a nameless shop has a trade");
  }
  for (int i = 0; i < 10; i++) check(i == 2 ? !seen[2] : seen[(size_t)i], "every bay but the claimed one is filled, once");
  check(vacant, "the vacancy filing shuts the bay by it");
  for (double p = 0.05; p < 1; p += 0.2) {
    MeshBuilder m; pb::shutter(m, 0, 0, 3, 0, 0, 1, 0, 2.6, V2{0, 0}, p);
    const double k = m.colors[0] * 17.3 + m.colors[1] * 31.7 + m.colors[2] * 57.1;
    check(m.vertexCount() > 100 && k - std::floor(k) < 0.25 && k - std::floor(k) > 0, "a shutter does not glow after dark");
  }
  for (const bool paris : {true, false}) for (const pb::Kind& k : pb::kinds(paris))
    check(geo::shop_interiors::tradeNamed(paris ? geo::shop_interiors::Region::Paris : geo::shop_interiors::Region::Sf, k.trade, "x") >= 0, std::string("a room for ") + k.trade);

  // the building's side: the shops of a wall get their bays, the rest are not shops
  { shop_wish::WallWish w; w.only = true; w.shops = {{12, 8, &w}, {5, 5, &bays}, {21, 4, &shut}};
    const std::vector<int> own = shop_wish::allot(w, 8, 0.5, 3); int mineN = 0, free = 0; for (const int o : own) { if (o >= 0) mineN++; if (o == -1) free++; }
    for (int i = 0; i < 3; i++) check(std::find(own.begin(), own.end(), i) != own.end(), "every shop has a bay");
    check(mineN >= 4 && free >= 1, "a shop grows, a bay is left for the door");
    w.shops.clear(); w.only = false; for (const int o : shop_wish::allot(w, 8, 0.5, 3)) check(o == -1, "no shops, nothing said"); }

  for (const bool built : {false, true}) for (const Spot6& s : {SPOTS[1], SPOTS[4]}) {
    const pois::Index now = places("port/assets/poi/" + std::string(s.city) + ".bin"); pois::Index none, mixed;
    Area a(s.city, s.lat, s.lon, 0, built ? &now : nullptr);
    check(!now.empty(), "port/assets/poi/" + a.id + ".bin");
    for (auto kv : now.tiles) { std::mt19937 rng(3); std::shuffle(kv.second.begin(), kv.second.end(), rng); for (const pois::Poi& p : kv.second) mixed.add(p); }
    const sg::Signs S(s.city, a.reg, {}, {}, {}, {}, a.city.TILE);
    const sg::Result r = a.signs(S, a.centreX, a.centreZ, &now);
    check(dump(a.signs(S, a.centreX, a.centreZ, nullptr)) == dump(a.signs(S, a.centreX, a.centreZ, &none)), "no file: the same signs");
    if (built) { Area m(s.city, s.lat, s.lon, 0, &mixed); const sg::Signs S2(s.city, m.reg, {}, {}, {}, {}, m.city.TILE); check(dump(r) == dump(m.signs(S2, m.centreX, m.centreZ, &mixed)), "the same fronts and signs whatever order the places came in"); }
    else check(dump(r) == dump(a.signs(S, a.centreX, a.centreZ, &mixed)), "the same signs whatever order the places came in");
    check(r.c.bays == r.c.bayShop + r.c.bayTrade + r.c.bayJoined + r.c.bayPlain + r.c.bayShut + r.c.bayUnsigned, "every bay is accounted for");
    std::set<std::string> made; for (const sg::Invented& v : S.invented) made.insert(v.name);
    for (const sg::Hung& h : r.hung) {
      check(!h.trade.empty(), "every shop has a trade: " + h.name);
      if (!h.real) check(!made.count(h.name), "no made-up brand: " + h.name);
      for (const sg::Hung& o : r.hung) if (&o != &h && o.wall == h.wall && !h.oldWay && !o.oldWay)
        check(std::fabs(o.slot.t - h.slot.t) >= (o.slot.width + h.slot.width) / 2 - 1e-6 || std::fabs(o.slot.y - h.slot.y) > 0.5, "boards do not overlap: " + h.name);
    }
    std::printf("%s: %d bays, true shop %d, true trade %d, second window %d, nameless %d, shut %d\n", s.label, r.c.bays, r.c.bayShop, r.c.bayTrade, r.c.bayJoined, r.c.bayPlain, r.c.bayShut);
  }
  std::printf("poi_bays: %ld checks, %ld failed\n", checks, bad);
  return bad || !checks ? 1 : 0;
}
