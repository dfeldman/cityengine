// pois_test: geo/pois.hpp (the reader of public/cities/<city>/pois.bin) and the bay claiming of geo/signs.hpp, on the real tiles and the walls
// buildings_step draws. From the repo root:
//   clang++ -std=c++17 -O2 -ffp-contract=off -Iport/base -Iport/geo port/tests/pois_test.cpp -lz -o port/build/pois_test
//   port/build/pois_test              checks (reader; claiming on a few tiles of paris-centre, where its data is)
//   port/build/pois_test report       shop bays with a real name before and after at six busy places; NAMES="a|b" prints where those hang
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <random>
#include <set>
#include "landmark_shops.hpp"
#include "city_buildings.hpp"
#include "signs.hpp"
#include "ride/ridebin.hpp"
#include "ride/graph.hpp"
#include "tile_full.hpp"

using namespace geo;
namespace sg = geo::signs;

static long checks = 0, bad = 0;
static void check(bool ok, const std::string& what) { checks++; if (!ok && ++bad <= 10) std::printf("  FAIL %s\n", what.c_str()); }

template <class T> static void put(std::string& s, T v) { s.append((const char*)&v, sizeof v); }
static void putStr(std::string& s, const std::string& t) { put<uint8_t>(s, (uint8_t)t.size()); s += t; }

static std::string slurp(const std::string& p) { std::ifstream f(p, std::ios::binary); return std::string(std::istreambuf_iterator<char>(f), {}); }

static void readerChecks() {
  std::string d = "POIS";
  put<uint32_t>(d, 1); put<double>(d, 48.8605); put<double>(d, 2.332); put<double>(d, 200);
  put<uint32_t>(d, 2); putStr(d, "boulangerie"); putStr(d, "mode");
  put<uint32_t>(d, 1); put<int32_t>(d, -1); put<int32_t>(d, 0); put<uint32_t>(d, 0); put<uint32_t>(d, 2);
  put<int32_t>(d, -5000); put<int32_t>(d, 250); put<uint8_t>(d, 1); put<uint8_t>(d, 3); put<uint8_t>(d, 255); putStr(d, "Zoé");
  put<int32_t>(d, -10000); put<int32_t>(d, 100); put<uint8_t>(d, 0); put<uint8_t>(d, 0); put<uint8_t>(d, 64); putStr(d, "Au Pain");
  pois::Index ix;
  check(ix.parse(d) && ix.count == 2, "round trip parses");
  const auto all = ix.within(-200, 0, 0, 200);
  check(all.size() == 2 && all[0]->name == "Au Pain" && all[0]->x == -100 && all[0]->trade == "boulangerie" && all[0]->facing == 64 && all[1]->name == "Zoé" && all[1]->source == 3, "fields and order");
  check(ix.within(0, 0, 100, 100).empty(), "outside the box");
  check(pois::kindOf("boulangerie") == "food" && pois::kindOf("office") == "service" && pois::kindOf("books") == "culture" && pois::kindOf("mode") == "shop", "kinds");
  for (size_t n = 0; n < d.size(); n++) { pois::Index t; if (t.parse(d.substr(0, n)) || t.count) { check(false, "truncated at " + std::to_string(n)); break; } }
  check(true, "truncations");
  pois::Index none;
  check(!none.parse("") && !none.parse("junkjunkjunkjunk") && none.empty(), "junk is empty");
}

struct Spot6 { const char* label; const char* city; double lat, lon; };
static const Spot6 SPOTS[] = {
  {"Rue de Rivoli", "paris-centre", 48.85930, 2.34400}, {"Rue Montorgueil", "paris-centre", 48.86500, 2.34680}, {"Bd Saint-Germain", "paris-centre", 48.85350, 2.33350},
  {"Union Square", "san-francisco", 37.78790, -122.40750}, {"Valencia St", "san-francisco", 37.76170, -122.42150}, {"Columbus Ave", "san-francisco", 37.79930, -122.40880},
};

/** the walls and the signs of the tiles round (tx, tz), as the game builds them (buildings_step, signs.hpp) */
struct Area {
  CityData city; TilePrep prep;
  std::unique_ptr<BuildingsEnv> env;
  ProfilePtr profile;
  std::map<double, std::vector<DrawnWall>> walls;
  pois::Index places;
  std::string id;
  poi_fronts::Decider decider; double buildMs = 0; long verts = 0;  // the middle tiles' building step
  Area(const std::string& id_, double lat, double lon, int reach, const pois::Index* dec = nullptr, bool landmarksOwn = true) : id(id_) {
    if (!std::getenv("NOPREPARE")) prep.install(city, ".", id);  // (the tiles as the game reads them)
    city.setup(".", id);
    const Point p = city.proj->toLocal({lat, lon});
    const int tx = (int)std::floor(p.x / city.TILE), tz = (int)std::floor(p.z / city.TILE);
    city.ingest(city.readAll(tx, tz, reach + 2));
    env.reset(new BuildingsEnv()); env->city = &city;
    env->drawn = &walls;
    profile = city.profile;
    if (dec) { decider.init(*dec, profile->words, profile::isParisLook(*profile), profile->buildings.palettes); env->poi = &decider; if (landmarksOwn) decider.taken = [this](double x, double z) { return landmark_shops::inLandmark(city, x, z); }; }
    for (int dz = -reach - 1; dz <= reach + 1; dz++) for (int dx = -reach - 1; dx <= reach + 1; dx++) {
      std::map<std::string, MeshBuilder> byStyle;
      const auto t0 = std::chrono::steady_clock::now();
      buildingsStep(*env, tileKeyStr(tx + dx, tz + dz), byStyle, {}, [](const BuildingCall&, const std::exception&) {});
      if (std::abs(dx) <= reach && std::abs(dz) <= reach) { buildMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); for (auto& kv : byStyle) verts += (long)kv.second.vertexCount(); }
    }
    std::ifstream f("public/cities/" + id + "/pois.bin", std::ios::binary);
    if (f) places.parse(std::string(std::istreambuf_iterator<char>(f), {}));
    centreX = tx; centreZ = tz;
  }
  int centreX = 0, centreZ = 0;
  sg::Result signs(const sg::Signs& S, int tx, int tz, const pois::Index* ix, sg::TileIn* used = nullptr) {
    const std::string key = tileKeyStr(tx, tz);
    sg::TileIn tin; tin.key = key; tin.places = ix; const auto fronts = decider.get(key); if (fronts && ix == decider.places) tin.fronts = fronts.get();
    if (const TileData* own = city.tileAt(key)) { tin.pois = &own->pois; tin.landmarks = &own->landmarks; }
    std::set<double> seen;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const TileData* t = city.tileAt(tileKeyStr(tx + dx, tz + dz))) {
      for (const PackedEdge& e : t->edges) if (seen.insert(e.id).second) tin.edges.push_back(&e);
      for (const PackedBuilding& b : t->buildings) tin.buildings.push_back(&b);
    }
    if (used) *used = tin;
    sg::Atlases A(*profile);
    const double T = city.TILE;
    const sg::WallsOf wallsOf = [this](double b) -> const std::vector<DrawnWall>* { auto it = walls.find(b); return it == walls.end() ? nullptr : &it->second; };
    const sg::HeightAt ground = [this](double x, double z) { return env->heightAt(x, z); };
    return S.build(A, tin, tx * T, tz * T, (tx + 1) * T, (tz + 1) * T, ground, wallsOf);
  }
};

static std::string dump(const sg::Result& r) {
  std::string s;
  for (const sg::Hung& h : r.hung) { char b[160]; std::snprintf(b, sizeof b, "%.3f,%.3f,%.3f %d %s;", h.spot.x, h.spot.z, h.slot.y, (int)h.real, h.name.c_str()); s += b; }
  return s;
}

/** the name of the street a wall looks at: the first named edge met going out from it */
static std::string streetAhead(const sg::TileIn& tin, const sg::Hung& h) {
  for (double d = 1; d <= 45; d += 1) {
    const double x = h.spot.x + h.spot.nx * d, z = h.spot.z + h.spot.nz * d;
    for (const PackedEdge* e : tin.edges) {
      if (!e->name || e->name->empty()) continue;
      const std::vector<XZ> pts = unpackPoints(e->points);
      for (size_t i = 0; i + 1 < pts.size(); i++) {
        const double ex = pts[i + 1].x - pts[i].x, ez = pts[i + 1].z - pts[i].z, L = ex * ex + ez * ez;
        const double t = L > 0 ? std::max(0.0, std::min(1.0, ((x - pts[i].x) * ex + (z - pts[i].z) * ez) / L)) : 0;
        if (std::hypot(x - pts[i].x - ex * t, z - pts[i].z - ez * t) < 1.0) return *e->name;
      }
    }
  }
  return "?";
}
static const char* compass(double x, double z) {  // z is north
  static const char* d[] = {"E", "NE", "N", "NW", "W", "SW", "S", "SE"};
  return d[((int)std::lround(std::atan2(z, x) / (3.141592653589793 / 4)) + 8) % 8];
}

struct Tally { long bays = 0, baysNamed = 0, real = 0, invented = 0; };

static int report() {
  std::ofstream boards("port/build/poi-src/boards.tsv");
  std::vector<std::string> names;
  if (const char* n = std::getenv("NAMES")) { std::string s = n; size_t a = 0, b; while ((b = s.find('|', a)) != std::string::npos) { names.push_back(s.substr(a, b - a)); a = b + 1; } names.push_back(s.substr(a)); }
  std::printf("%-18s %6s | %-22s | %-22s\n", "3x3 tiles, 600 m", "bays", "before: named real inv", "after: named real inv");
  for (const Spot6& s : SPOTS) {
    Area a(s.city, s.lat, s.lon, 1);
    const sg::Signs S(s.city, a.profile, {}, {}, {}, {}, a.city.TILE);
    Tally t[2];
    double ms[2] = {0, 0};
    std::set<std::string> was, is;
    long fallback = 0, fronted = 0, onBay = 0, onWall = 0, bySource[5] = {0, 0, 0, 0, 0};
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      sg::TileIn tin;
      for (int after = 0; after < 2; after++) {
        const auto t0 = std::chrono::steady_clock::now();
        const sg::Result r = a.signs(S, a.centreX + dx, a.centreZ + dz, after ? &a.places : nullptr, &tin);
        ms[after] += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        for (const sg::Hung& h : r.hung) {
          (h.real ? t[after].real : t[after].invented)++;
          if (h.real) (after ? is : was).insert(h.name);
          if (after && h.real) boards << s.city << '\t' << s.label << '\t' << h.spot.x << '\t' << h.spot.z << '\t' << h.name << '\t' << streetAhead(tin, h) << '\n';
          if (h.real) for (const auto& bay : h.wall->shops) if (h.slot.t >= bay[0] - 0.3 && h.slot.t <= bay[1] + 0.3) { t[after].baysNamed++; break; }
          if (after && h.real) for (const std::string& n : names) if (h.name.find(n) != std::string::npos)
            std::printf("  NAME %s: '%s' (%s) on %s, %s side, at %.0f,%.0f\n", s.city, h.name.c_str(), h.trade.c_str(), streetAhead(tin, h).c_str(), compass(-h.spot.nx, -h.spot.nz), h.spot.x, h.spot.z);
        }
      }
      { const sg::Result r = a.signs(S, a.centreX + dx, a.centreZ + dz, &a.places);
        fallback += r.c.fallback; fronted += r.c.fronted; onBay += r.c.onBay; onWall += r.c.onWall; for (int q = 0; q < 5; q++) bySource[q] += r.c.bySource[(size_t)q]; }
      // the drawn shop bays on street walls of this tile's own buildings
      std::vector<PackedEdge> surf; for (const PackedEdge* e : tin.edges) if (onSurface(*e)) { surf.push_back(*e); if (e->foot && e->name && !e->name->empty()) surf.back().foot = false; }
      const StreetIndex streets = streetIndex(surf);
      const OpenFront open(streets, tin.buildings);
      const TileData* own = a.city.tileAt(tin.key);
      if (own) for (const PackedBuilding& b : own->buildings) {
        auto w = a.walls.find(b.id);
        if (w != a.walls.end()) for (const sg::Bay& y : sg::streetBays(w->second, [&]() -> const OpenFront& { return open; })) if (y.drawn) t[0].bays++;
      }
    }
    std::printf("%-18s %6ld | %6ld %5ld %5ld      | %6ld %5ld %5ld   (signs %.0f -> %.0f ms, %zu places loaded)\n", s.label, t[0].bays,
                t[0].baysNamed, t[0].real, t[0].invented, t[1].baysNamed, t[1].real, t[1].invented, ms[0] / 9, ms[1] / 9, a.places.count);
    std::printf("    places with a front %ld, hung %ld (%ld on a drawn bay, %ld on plain wall); by source OSM %ld, AllThePlaces %ld, Overture %ld, Foursquare %ld, BrightQuery %ld; %ld OSM names hung the old way\n",
                fronted, onBay + onWall, onBay, onWall, bySource[0], bySource[1], bySource[2], bySource[3], bySource[4], fallback);
    // the names shown before that are not now: dropped by the bake, or in the file and without a bay
    long gone = 0, inFile = 0; std::string sample;
    std::set<std::string> filed; for (const auto& kv : a.places.tiles) for (const pois::Poi& p : kv.second) filed.insert(p.name);
    for (const std::string& n : was) if (!is.count(n)) { gone++; if (filed.count(n)) inFile++; if (gone % 6 == 1) sample += n + (filed.count(n) ? "*; " : "; "); }
    std::printf("    of %zu names shown before, %ld are not shown now (%ld of them are in the file): %s\n", was.size(), gone, inFile, sample.substr(0, 700).c_str());
    std::fflush(stdout);
  }
  return 0;
}

/** `find <city> <name>...`: where each named place's board hangs (the street its wall looks at, which side of it) against where the data has it */
static int find(int argc, char** argv) {
  const std::string city = argv[2];
  pois::Index ix; ix.parse(slurp("public/cities/" + city + "/pois.bin"));
  CityData frame; frame.setup(".", city);
  for (int i = 3; i < argc; i++) {  // "Name@Street": every place of that name whose board looks at that street, or what became of each
    const std::string arg = argv[i];
    const size_t cut = arg.find('@');
    const std::string name = arg.substr(0, cut), street = cut == std::string::npos ? "" : arg.substr(cut + 1);
    std::vector<const pois::Poi*> all;
    for (const auto& kv : ix.tiles) for (const pois::Poi& p : kv.second) if (p.name.find(name) != std::string::npos) all.push_back(&p);
    int shown = 0; std::string rest;
    for (const pois::Poi* at : all) {
      if (all.size() > 40) break;
      const LatLon g = frame.proj->toLatLon({at->x, at->z});
      Area a(city, g.lat, g.lon, 0);
      const sg::Signs S(city, a.profile, {}, {}, {}, {}, a.city.TILE);
      bool hung = false;
      for (int dz = -1; dz <= 1 && !hung; dz++) for (int dx = -1; dx <= 1 && !hung; dx++) {
        sg::TileIn tin;
        const sg::Result r = a.signs(S, a.centreX + dx, a.centreZ + dz, &ix, &tin);
        for (const sg::Hung& h : r.hung) if (h.real && h.name == at->name && std::hypot(h.spot.x - at->x, h.spot.z - at->z) < 25) {
          const std::string on = streetAhead(tin, h);
          hung = true;
          if (on.find(street) != std::string::npos) { shown++; std::printf("%-28s '%s' on %s, %s side (%.5f, %.5f)\n", arg.c_str(), h.name.c_str(), on.c_str(), compass(-h.spot.nx, -h.spot.nz), g.lat, g.lon); }
          else rest += " [board on " + on + "]";
          break;
        }
      }
      if (!hung) { char b[80]; std::snprintf(b, sizeof b, " [no board for '%s' at %.5f,%.5f]", at->name.c_str(), g.lat, g.lon); rest += b; }
    }
    if (!shown) std::printf("%-28s MISS: %zu in the file%s\n", arg.c_str(), all.size(), rest.c_str());
    std::fflush(stdout);
  }
  return 0;
}

int main(int argc, char** argv) {
  loadStyles("src/city/styles.json");
  loadSpecials(slurp("data/appearance/specials.json"));
  loadHandLooks(slurp("src/city/paris-looks.json"));
  if (argc > 1 && std::string(argv[1]) == "report") return report();
  if (argc > 3 && std::string(argv[1]) == "find") return find(argc, argv);
  readerChecks();

  // claiming, on 3x3 tiles round Rue Montorgueil
  Area a("paris-centre", 48.86500, 2.34680, 1);
  const sg::Signs S("paris-centre", a.profile, {}, {}, {}, {}, a.city.TILE);
  check(!a.places.empty(), "public/cities/paris-centre/pois.bin (port/tools/poi-bake.py)");
  pois::Index none, shuffled = a.places;
  std::mt19937 rng(1);
  for (auto& kv : shuffled.tiles) std::shuffle(kv.second.begin(), kv.second.end(), rng);
  // (re-added one by one, so the order comes from add(), as from any file)
  pois::Index readded;
  for (const auto& kv : shuffled.tiles) for (const pois::Poi& p : kv.second) readded.add(p);
  long claimed = 0, tiles = 0;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const int tx = a.centreX + dx, tz = a.centreZ + dz;
    const sg::Result before = a.signs(S, tx, tz, nullptr), missing = a.signs(S, tx, tz, &none);
    check(dump(before) == dump(missing), "no file: the same signs");
    sg::TileIn tin;
    const sg::Result r = a.signs(S, tx, tz, &a.places, &tin), again = a.signs(S, tx, tz, &readded);
    check(dump(r) == dump(again), "the same signs whatever order the places came in");
    tiles++;
    std::set<std::pair<const DrawnWall*, long>> at;
    std::multiset<std::string> used;
    for (const sg::Hung& h : r.hung) {
      if (!h.real) { check(!h.trade.empty(), "a shop nobody knows has a trade and no brand (poi_bays.hpp)"); continue; }
      claimed++;
      check(!h.trade.empty(), "a real place has its trade");
      if (h.oldWay) continue;  // (no promise of side)
      for (const sg::Hung& o : r.hung)
        if (&o != &h && o.wall == h.wall) check(std::fabs(o.slot.t - h.slot.t) >= (o.slot.width + h.slot.width) / 2 - 1e-6 || std::fabs(o.slot.y - h.slot.y) > 0.5, "boards do not overlap: " + h.name);
      // one place a board, and near where it is
      bool near = false;
      for (const pois::Poi* p : a.places.within(h.spot.x - 22, h.spot.z - 22, h.spot.x + 22, h.spot.z + 22))
        if (p->name == h.name && p->trade == h.trade && poiFaces(*p, h.spot.nx, h.spot.nz)) near = true;
      check(near, "a board is near its place, on the side of its street: " + h.name);
    }
  }
  check(claimed > 50, "places claim bays (" + std::to_string(claimed) + ")");
  std::printf("pois: %ld checks, %ld failed (%zu places, %ld boards claimed over %ld tiles)\n", checks, bad, a.places.count, claimed, tiles);
  return bad || !checks ? 1 : 0;
}
