// terrain_same_test — the three terrains of a ride (what is drawn: City; what people, wheels and sims ask: the ride copy; what plants and
// houses ask: the build copy) must give the same height at the same place, also while tiles come and go. Tiles all over both cities.
//   bin/terrain_same_test [CITY]     EVERY=n: one tile of n (default: about 60 a city)     SHOW=n: the n worst places, as lat,lon
//   TIME=1: what a height costs, for a crowd that walks and just after a tile has come in
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <time.h>
#include "city_data.hpp"
#include "city_state.hpp"
#include "tile_full.hpp"
using namespace geo;
using Tile = std::pair<int, int>;   // tx, tz

static const double LIMIT = 1e-6;   // metres two terrains may differ by
static int bad = 0;

/** the differences of one kind of place */
struct Tally {
  const char* name; std::vector<float> d; double most = 0;
  explicit Tally(const char* n) : name(n) {}
  void add(double v) { d.push_back((float)v); most = std::max(most, v); }
  void print() {
    if (d.empty()) { std::printf("  %-18s none\n", name); return; }
    std::sort(d.begin(), d.end()); size_t off = 0; for (float v : d) off += v > .02;
    std::printf("  %-18s %8zu places  most %.3f m  99%% %.3f m  over 2 cm %.2f %%\n", name, d.size(), most, d[(size_t)((d.size() - 1) * .99)], 100. * off / d.size());
  }
};

struct Three {
  CityData ride, build; TilePrep prep; std::unique_ptr<City> drawn; std::set<Tile> avail, in; std::string root;
  Three(const std::string& r, const std::string& name) : root(r) {
    prep.install(ride, root, name); ride.setup(root, name); build.setup(root, name);
    build.prepare = ride.prepare; build.modelLevel_ = ride.modelLevel_; ride.forgets = build.forgets = true;
    drawn = std::make_unique<City>(build.index, build.profile, root + "/public/cities/" + name + "/v3/"); drawn->streetsForget = true;
    for (const Json& t : build.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  }
  /** as ride_port.cpp ingestBatch does it: the ride copy gets the slim tile */
  void take(int tx, int tz, int R) {
    std::vector<Tile> need;
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) if (const Tile k{tx + i, tz + j}; avail.count(k) && in.insert(k).second) need.push_back(k);
    for (auto& lt : build.readSome(need, 4)) if (lt.present) {
      TileData slim = CityData::slimCopy(lt.t), d = lt.t;
      drawn->ingest(d); build.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); ride.ingestOne(std::move(slim), lt.tx, lt.ty, lt.x, lt.z, false);
    }
  }
  void drop(const Tile& k) { const std::string s = tileKeyStr(k.first, k.second); in.erase(k); drawn->forgetDeep(s); drawn->terrain->dropTile(k.first, k.second); build.forget(s); ride.forget(s); }
  void dropFar(int tx, int tz, int R) { const std::set<Tile> was = in; for (const Tile& k : was) if (std::abs(k.first - tx) > R || std::abs(k.second - tz) > R) drop(k); }
};

/** along the banks of every river, a tile each 600 m */
static std::set<Tile> bankTiles(City& c) {
  std::set<Tile> out;
  for (const WaterBody& w : c.water) if (w.river) {
    double run = 1e9;
    for (size_t i = 0; i + 1 < w.ring.size(); i += 2) {
      if (i) run += std::hypot(w.ring[i] - w.ring[i - 2], w.ring[i + 1] - w.ring[i - 1]);
      if (run > 600) { run = 0; out.insert({(int)std::floor(w.ring[i] / c.TILE), (int)std::floor(w.ring[i + 1] / c.TILE)}); }
    }
  }
  return out;
}

static double clockMs() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1e3 + t.tv_nsec * 1e-6; }   // (the machine may be busy)

/** 400 people about a place, each asking two heights a frame; every 60 frames the next tile to the east comes in */
static void crowdCost(Three& T, double cx, double cz) {
  Terrain* ts[2] = {T.ride.terrain.get(), T.drawn->terrain.get()}; const char* names[2] = {"ride", "drawn"};
  for (int which = 0; which < 2; which++) {
    Terrain& t = *ts[which]; unsigned s = 7; const auto rnd = [&s] { s = s * 1103515245u + 12345u; return ((s >> 16) & 0x7fff) / 32768.; };
    struct P { double x, z, vx, vz; }; std::vector<P> ps; for (int i = 0; i < 400; i++) { const double a = rnd() * 6.283; ps.push_back({cx + (rnd() - .5) * 180, cz + (rnd() - .5) * 180, std::cos(a) * .022, std::sin(a) * .022}); }
    double still = 0, first = 0, cold = 0, sum = 0; int ns = 0;
    for (int f = 0; f < 600; f++) {
      if (f % 60 == 0) t.changed(cx + 200, cz - 100, cx + 400, cz + 100);
      const double t0 = clockMs(); for (P& p : ps) { p.x += p.vx; p.z += p.vz; sum += t.heightAt(p.x, p.z) + t.heightAt(p.x + .3, p.z); } const double d = clockMs() - t0;
      if (f == 0) cold = d; else if (f % 60 == 0) first = std::max(first, d); else still += d, ns++;
    }
    std::printf("  cost %-5s 400 people: %.3f ms a frame, the first %.2f ms, worst after a tile came in beside them %.2f ms (%g)\n", names[which], still / ns, cold, first, sum > 1e300 ? 1. : 0.);
  }
}

static void city(const std::string& root, const std::string& name) {
  Three T(root, name); const double S = T.build.TILE; City& c = *T.drawn;
  std::set<Tile> want = bankTiles(c); const int every = std::getenv("EVERY") ? std::atoi(std::getenv("EVERY")) : std::max<int>(1, (int)T.avail.size() / 60);
  int n = 0; for (const Tile& k : T.avail) if (n++ % every == every / 2) want.insert(k);
  Tally paved("paving"), kerb("beside a street"), street("on a street"), bank("river and banks"), rest("elsewhere"), lawn("as a lawn"), again("tiles came back");
  struct Worst { double d, x, z; const char* kind; }; std::vector<Worst> worst;
  const auto spread = [&](double x, double z) { const double a = c.terrain->heightAt(x, z), b = T.ride.heightAt(x, z), d = T.build.heightAt(x, z); return std::max(std::fabs(a - b), std::fabs(a - d)); };
  int tiles = 0; double sum = 0;
  for (const Tile& k : want) {
    if (!T.avail.count(k)) continue; tiles++; T.take(k.first, k.second, 1); const double x0 = k.first * S, z0 = k.second * S;
    const std::vector<std::pair<Tally*, const char*>> kinds{{&paved, "paving"}, {&kerb, "beside a street"}, {&street, "on a street"}, {&bank, "river"}, {&rest, "elsewhere"}};
    for (double z = z0 + .7; z < z0 + S; z += 2.3) for (double x = x0 + .4; x < x0 + S; x += 2.3) {
      int kind = 4; if (c.gradeAt(x, z)) kind = 2; else if (c.pavedAt(x, z)) kind = 0;
      else { for (int q = 0; q < 8 && kind == 4; q++) if (c.gradeAt(x + 6 * std::cos(q * .785), z + 6 * std::sin(q * .785))) kind = 1; }
      if (kind == 4 || kind == 1) for (const WaterBody& w : c.water) if (w.river && (c.inWholeWater(x, z) || c.inWholeWater(x + 8, z) || c.inWholeWater(x - 8, z) || c.inWholeWater(x, z + 8) || c.inWholeWater(x, z - 8))) { kind = 3; break; }
      const double d = spread(x, z); sum += c.terrain->heightAt(x, z) + c.terrain->grassHeightAt(x, z) * 3; kinds[kind].first->add(d); if (d > .02) worst.push_back({d, x, z, kinds[kind].second});
      const double g = c.terrain->grassHeightAt(x, z); lawn.add(std::max(std::fabs(g - T.ride.terrain->grassHeightAt(x, z)), std::fabs(g - T.build.terrain->grassHeightAt(x, z))));
    }
    // a neighbour goes and comes back: the heights must follow on all three
    if (tiles % 5 == 0) { const Tile nb{k.first + 1, k.second}; if (T.in.count(nb)) { for (int r = 0; r < 2; r++) { if (r) T.take(nb.first, nb.second, 0); else T.drop(nb); for (double z = z0 + 1; z < z0 + S; z += 3.1) for (double x = x0 + S - 24; x < x0 + S; x += 1.9) again.add(spread(x, z)); } } }
    if (std::getenv("TIME") && tiles % 10 == 0) crowdCost(T, x0 + S / 2, z0 + S / 2);
    T.dropFar(k.first, k.second, 3);
  }
  std::printf("%s: %d tiles (all drawn heights together %.6f)\n", name.c_str(), tiles, sum); double most = 0;
  for (Tally* t : {&paved, &kerb, &street, &bank, &rest, &lawn, &again}) { t->print(); most = std::max(most, t->most); if (t->most > LIMIT) bad++; }
  if (paved.d.empty() || kerb.d.empty() || street.d.empty()) { std::printf("  FAIL nothing compared\n"); bad++; }
  if (const char* s = std::getenv("SHOW")) { std::sort(worst.begin(), worst.end(), [](const Worst& a, const Worst& b) { return a.d > b.d; }); double lx = 1e9, lz = 1e9; int left = std::atoi(s);
    for (const Worst& w : worst) { if (std::hypot(w.x - lx, w.z - lz) < 30) continue; if (left-- <= 0) break; lx = w.x; lz = w.z; const auto ll = T.build.proj->toLatLon({w.x, w.z}); std::printf("  %.2f m  %.6f,%.6f  %s: drawn %.2f ride %.2f build %.2f bare %.2f / %.2f\n", w.d, ll.lat, ll.lon, w.kind, c.terrain->heightAt(w.x, w.z), T.ride.heightAt(w.x, w.z), T.build.heightAt(w.x, w.z), c.terrain->rawHeightAt(w.x, w.z), T.ride.terrain->rawHeightAt(w.x, w.z)); } }
  if (most > LIMIT) std::printf("  FAIL %s: the terrains differ by up to %.3f m\n", name.c_str(), most);
}

int main(int argc, char** argv) {
  const std::string root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : ".";
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  if (argc > 1) city(root, argv[1]); else for (const char* n : {"san-francisco", "paris-centre"}) city(root, n);
  std::printf("terrain_same_test: %d failures\n", bad); std::fflush(nullptr); std::_Exit(bad ? 1 : 0);
}
