// The one question about decks, asked in the whole city (ride/free_world.hpp ground, surfaces/surfaces.hpp at):
//   decks_ask_test compare CITY    every bridge edge of the ride graph against the ribbons of post/surfaces.bin: where they part by over 5 cm
//   decks_ask_test dump CITY       ground() round 60 bridges, at the deck's height, one step over it and under it: to compare two versions
//   decks_ask_test at CITY X Z Y   ground() on 13 x 13 places 2 m apart round one, for a wheel at Y: height, D a deck, s a street, . nothing
//   decks_ask_test cost CITY       nanoseconds of one ground(), round five places, three times
//   decks_ask_test                 what must hold: the edge's own height wins, a deck is found from above and never from below it
#include <chrono>
#include <cstdio>
#include <map>
#include <set>
#include "city_data.hpp"
#include "tile_full.hpp"
#include "ride/ridebin.hpp"
#include "ride/roof_slabs.hpp"
#include "tune.hpp"
#ifndef ENGINE_REPO
#define ENGINE_REPO "/Users/dfeldman/cityengine"
#endif
using namespace geo;

static int bad = 0;
static void expect(bool ok, const char* what) { if (!ok) { bad++; std::printf("FAIL %s\n", what); } }

struct Place {
  CityData cd; TilePrep tp; std::unique_ptr<ride::CityFreeWorld> world; std::set<std::pair<int, int>> have, in;
  explicit Place(const std::string& id) {
    tp.install(cd, ENGINE_REPO, id); cd.setup(ENGINE_REPO, id); cd.forgets = true;
    for (auto& t : cd.index["tiles"].a) have.insert({(int)t["tx"].n, (int)t["ty"].n});
    world.reset(new ride::CityFreeWorld([this](double x, double z) { return cd.heightAt(x, z); }));
    world->walls(cd); ride::roofSlabs(*world, cd);
  }
  void load(double x, double z) {
    const auto [a, b] = cd.tileOf(x, z); std::vector<std::pair<int, int>> want;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (have.count({a + i, b + j}) && in.insert({a + i, b + j}).second) want.push_back({a + i, b + j});
    for (auto& lt : cd.readSome(want, 1)) {
      if (!lt.present) continue;
      auto ft = ride::makeFreeTile(lt.t); if (ft->key.empty()) ft->key = tileKeyStr(lt.tx, lt.ty);
      cd.ingestOne(CityData::slimCopy(lt.t), lt.tx, lt.ty, lt.x, lt.z, false); world->add(std::move(ft));
    }
  }
};

// Nodes of the ride graph where the edges that meet do not agree on the height (the bake's: bridges.ts lifts ends and joining streets apart).
// The counts may only fall: a new bake that heals some lowers the ceiling here.
static const struct { const char* city; long most; } NODE_CEILING[] = {{"san-francisco", 183}, {"paris-centre", 1305}};   // (Paris 1,277 before the bake of 30 Dec 2026, which has 4,600 more ride edges, the paths into the Bois; the ten worst are the same)
static constexpr double NODE_APART = 0.05;
static long nodeSteps(const std::string& city, const ride::RideGraph& g) {
  struct At { double lo = 1e9, hi = -1e9, x = 0, z = 0; long long low = 0, high = 0; bool deck = false; };
  std::unordered_map<long long, At> at;
  for (auto& e : g.edgeList) {
    if (!e.hasHeights || e.heights.empty()) continue;
    for (bool end : {false, true}) {
      At& a = at[(long long)(end ? e.b : e.a)]; const double y = end ? e.heights.back() : e.heights.front(); const auto& q = end ? e.points.back() : e.points.front();
      if (y < a.lo) a.lo = y, a.low = (long long)e.id;
      if (y > a.hi) a.hi = y, a.high = (long long)e.id;
      a.x = q.x; a.z = q.z; a.deck = a.deck || e.bridge;
    }
  }
  std::vector<At> by; long decks = 0; for (auto& q : at) if (q.second.hi - q.second.lo > NODE_APART) by.push_back(q.second), decks += q.second.deck;
  std::sort(by.begin(), by.end(), [](auto& a, auto& b) { return a.hi - a.lo != b.hi - b.lo ? a.hi - a.lo > b.hi - b.lo : a.low < b.low; });
  std::printf("%s: %zu nodes of %zu where edges meet over 5 cm apart, %ld of them on a bridge\n", city.c_str(), by.size(), at.size(), decks);
  for (size_t i = 0; i < by.size() && i < 10; i++) std::printf("  %.2f m at %.0f,%.0f ways %lld and %lld\n", by[i].hi - by[i].lo, by[i].x, by[i].z, by[i].low, by[i].high);
  return (long)by.size();
}

static int compare(const std::string& city) {
  const std::string v3 = std::string(ENGINE_REPO) + "/public/cities/" + city + "/v3";
  const surfaces::Surfaces decks(surfaces::open(v3)); const ride::RideGraph g = ride::loadRide(v3);
  struct Off { double most = 0, x = 0, z = 0; std::string name; }; std::map<std::string, Off> list;
  long n = 0, none = 0, apart = 0, edges = 0, bare = 0;
  for (auto& e : g.edgeList) {
    if (!e.bridge || !e.hasHeights || e.tunnel) continue;
    edges++; long got = 0;
    for (size_t i = 1; i < e.points.size(); i++) {
      const double L = std::hypot(e.points[i].x - e.points[i - 1].x, e.points[i].z - e.points[i - 1].z);
      for (double d = 1; d < L - 1; d += 2) {
        const double u = d / L, x = e.points[i - 1].x + (e.points[i].x - e.points[i - 1].x) * u, z = e.points[i - 1].z + (e.points[i].z - e.points[i - 1].z) * u;
        const double y = e.heights[i - 1] + (e.heights[i] - e.heights[i - 1]) * u;
        const auto s = decks.at(x, z, y); n++;
        if (!s.ok || s.kind != surfaces::Kind::Deck) { none++; continue; }
        got++; const double off = std::fabs(s.y - y); if (off <= 0.05) continue;
        apart++; char k[64]; std::snprintf(k, 64, "%.0f,%.0f", std::floor(x / 100), std::floor(z / 100)); Off& o = list[k];
        if (off > o.most) o = {off, x, z, e.name.empty() ? e.kind : e.name};
      }
    }
    bare += !got;
  }
  std::vector<Off> by; for (auto& q : list) by.push_back(q.second);
  std::sort(by.begin(), by.end(), [](auto& a, auto& b) { return a.most > b.most; });
  std::printf("%s: %ld bridge edges, %ld places on them; no ribbon at %ld (%ld edges have none at all); over 5 cm apart at %ld, in %zu squares of 100 m\n", city.c_str(), edges, n, none, bare, apart, by.size());
  for (size_t i = 0; i < by.size() && i < 15; i++) std::printf("  %.2f m at %.0f,%.0f %s\n", by[i].most, by[i].x, by[i].z, by[i].name.c_str());
  nodeSteps(city, g);
  return n == 0;
}

static int dump(const std::string& city) {
  Place p(city); const ride::RideGraph g = ride::loadRide(std::string(ENGINE_REPO) + "/public/cities/" + city + "/v3");
  std::vector<const ride::RideEdge*> es; for (auto& e : g.edgeList) if (e.bridge && e.hasHeights && !e.tunnel && e.length > 15) es.push_back(&e);
  for (size_t k = 0; k < es.size(); k += std::max<size_t>(1, es.size() / 60)) {
    const auto& e = *es[k];
    for (int end = 0; end < 3; end++) {   // both ends, where deck and ground meet, and the middle
      const size_t i = end == 0 ? 0 : end == 1 ? e.points.size() - 1 : e.points.size() / 2; const Point c = e.points[i]; const double y = e.heights[i]; p.load(c.x, c.z);
      for (double a = -14; a <= 14; a += 1) for (double b = -14; b <= 14; b += 1) for (double up : {0.1, 1.5, -5.}) {
        const auto r = p.world->ground(c.x + a, c.z + b, y + up);
        std::printf("%.1f %.1f %.2f | %d %.2f %d %d\n", c.x + a, c.z + b, y + up, (int)r.ok, r.ok ? r.y : 0., (int)r.deck, (int)r.street);
      }
    }
  }
  return 0;
}

static int cost(const std::string& city) {
  Place p(city); const Point at[5] = {{0, 0}, {600, 300}, {-744, -2300}, {-900, 700}, {1500, -400}}; double sum = 0;
  for (auto& q : at) p.load(q.x, q.z);
  for (int run = 0; run < 4; run++) {   // the first fills the caches
    long n = 0; const auto t0 = std::chrono::steady_clock::now();
    for (int k = 0; k < 6; k++) for (auto& q : at) for (double i = -150; i < 150; i += 1.7) for (double j = -150; j < 150; j += 2.3) { const double y = p.cd.heightAt(q.x + i, q.z + j); sum += p.world->ground(q.x + i, q.z + j, y + (k & 1 ? 6 : 0.1)).y; n++; }
    if (run) std::printf("%s ground(): %.1f ns\n", city.c_str(), std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / n);
  }
  return !std::isfinite(sum);
}

int main(int argc, char** argv) {
  const std::string what = argc > 1 ? argv[1] : "", city = argc > 2 ? argv[2] : "paris-centre";
  if (what == "compare") return compare(city);
  if (what == "dump") return dump(city);
  if (what == "at" && argc > 5) {
    Place p(city); const double x = std::atof(argv[3]), z = std::atof(argv[4]), y = std::atof(argv[5]); p.load(x, z);
    for (int j = 6; j >= -6; j--) { for (int i = -6; i <= 6; i++) { const auto g = p.world->ground(x + 2 * i, z + 2 * j, y); if (g.ok) std::printf(" %6.1f%c%c", g.y, g.deck ? 'D' : ' ', g.street ? 's' : ' '); else std::printf("    .    "); } std::printf("\n"); }
    return 0;
  }
  if (what == "cost") return cost(city);
  {
    ride::CityFreeWorld w([](double, double) { return 0.0; });
    surfaces::Surface d; d.kind = surfaces::Kind::Deck; d.ribbon = true; d.half = 3; d.thick = 0.9; d.rings = {{-30, 0, 0, 0, 30, 0}}; d.heights = {0, 6, 0}; w.slabs({d});
    expect(w.ground(0, 0, 6).y == 6 && w.ground(0, 0, 6).street, "a bridge carries at its top");
    expect(w.ground(0, 0, 0).y == 0 && w.ground(0, 0, 0).ok, "under it the ground carries");
    expect(std::fabs(w.ground(0, 2.9, 6.2).y - 6) < 1e-9 && w.ground(0, 3.1, 6.2).y == 0, "as wide as it is, and no wider");
    expect(w.ground(-31, 0, 0).y == 0 && !w.ground(-31, 0, 0).deck, "past its end the ground");
    for (double x = -34; x < 34; x += 0.1) { const double y = std::max(0., 6 - std::fabs(x) / 5); const auto g = w.ground(x, 0, y); expect(g.ok && std::fabs(g.y - y) < 0.35, "no step from end to end"); }
  }
  for (const char* id : {"san-francisco", "paris-centre"}) {
    Place p(id); const ride::RideGraph g = ride::loadRide(std::string(ENGINE_REPO) + "/public/cities/" + id + "/v3"); long n = 0, off = 0, parted = 0; int k = 0;
    for (auto& e : g.edgeList) {
      if (!e.bridge || !e.hasHeights || e.tunnel || e.length < 40 || k++ % 12) continue;
      const size_t i = e.points.size() / 2; p.load(e.points[i].x, e.points[i].z); const auto q = p.world->ground(e.points[i].x, e.points[i].z, e.heights[i]);
      const auto s = p.world->floors.at(e.points[i].x, e.points[i].z, e.heights[i], NAN, 1);
      if (!s.ok || std::fabs(s.y - e.heights[i]) > 0.3) { parted++; continue; }   // the bake's two heights part, or it has no ribbon (compare lists them)
      const bool no = !q.ok || q.y < e.heights[i] - 0.35;
      n++; off += no; if (no) std::printf("  %s %s at %.1f,%.1f: its height %.2f, carried %d at %.2f, terrain %.2f\n", e.name.c_str(), e.kind.c_str(), e.points[i].x, e.points[i].z, e.heights[i], (int)q.ok, q.y, p.cd.heightAt(e.points[i].x, e.points[i].z));
    }
    std::printf("%s: %ld bridges, not carried at their own height %ld; left out, edge and ribbon part: %ld\n", id, n, off, parted); expect(n > 5 && off == 0, "a wheel on a bridge stands on it");
  }
  for (const auto& c : NODE_CEILING) expect(nodeSteps(c.city, ride::loadRide(std::string(ENGINE_REPO) + "/public/cities/" + c.city + "/v3")) <= c.most, "no more nodes apart than before");
  std::printf("decks_ask_test: %d wrong\n", bad); return bad != 0;
}
