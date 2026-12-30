// world_snap — both cities as text, to prove that a refactor changed nothing (runtime/tools/world-snap.sh saves and compares).
//   world_snap tiles CITY LIST [--quick]   the city's own tables, then every tile of LIST as the game's worker builds it
//   world_snap holes CITY                  what lies in the holes of the ground (tests/snap/hole_lines.hpp)
//   world_snap places | built CITY         where the landmarks stand, and what each builds (tests/snap/place_lines.hpp)
//   world_snap ride CITY [SECONDS]         the start of a hands-off ride, step by step: the simulations and the whole scene
// One line a thing: "place name count hash". It is the game itself (all its objects but main.cpp), with ride_port.cpp compiled in here
// to reach its worker: the driver below only says which tile is wanted and waits. No GPU, no window, a fixed date.
#include "../godot/src/ride_port.cpp"

#include "../base/helping.hpp"
#include "../engine/app/app.hpp"
#include "../engine/src/render.hpp"
#include "snap/city_lines.hpp"
#include "snap/hole_lines.hpp"
#include "snap/room_lines.hpp"
#include "snap/landmark_lines.hpp"
#include "snap/place_lines.hpp"
#include "snap/scene_lines.hpp"
#include "snap/tile_lines.hpp"

/** the date for all that asks for it: the month's leaves, the days of the week (15 January 2027) */
extern "C" time_t time(time_t* t) {
  constexpr time_t NOW = 1800000000;
  if (t) *t = NOW;
  return NOW;
}

namespace {
constexpr int QUICK = 6;             // tiles of a quick run
constexpr double CLOCK_AT = 1000;    // s: where the ride's clock starts (clouds, water, flags)
constexpr double REFRESH_S = 1;
const double WAIT_MOST_S = std::getenv("SNAP_WAIT") ? std::atof(std::getenv("SNAP_WAIT")) : 120;  // for one tile, or for the city (tools/asan-run.sh waits longer)

using Impl = RidePort::Impl;
struct Stop { double lat, lon; std::string name; };

[[noreturn]] void fail(const std::string& why) {
  std::fprintf(stderr, "world_snap: %s\n", why.c_str());
  std::_Exit(2);
}

void waitFor(const std::string& what, const std::function<bool()>& done, const std::string* held = nullptr) {
  const double t0 = nowMs();
  while (!done()) {
    if (nowMs() - t0 > WAIT_MOST_S * 1000) fail("waited too long for " + what + (held ? " (" + *held + ")" : ""));
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
}

std::vector<Stop> readStops(const std::string& file) {
  std::vector<Stop> v;
  std::ifstream f(file);
  for (std::string l; std::getline(f, l);) {
    Stop s;
    std::istringstream in(l.substr(0, l.find('#')));
    if (in >> s.lat >> s.lon >> s.name) v.push_back(s);
  }
  if (v.empty()) fail("no tiles in " + file);
  return v;
}

RidePort* findRide(Node* n) {
  if (n->name == "RidePort") return static_cast<RidePort*>(n);
  for (Node* k : n->kids)
    if (RidePort* r = findRide(k)) return r;
  return nullptr;
}

/** the game's own start, without a window; the ride's worker is running when it returns */
RidePort* startGame(const std::string& city, bool ride) {
  setenv("GP_SKYSEED", "1", 1);
  std::vector<std::string> args = {"world_snap", "--headless", "--fixed", "--ride", "--quality=desktop", "--rider=0", "--city=" + city};
  if (!ride) args.push_back("--traffic=0");
  std::vector<char*> argv;
  for (auto& a : args) argv.push_back(a.data());
  app::start((int)argv.size(), argv.data());
  eng::renderInit(app::args().bundle, true);
  RidePort* r = findRide(SceneTree::get()->root);
  if (!r) fail("no ride");
  if (!r->I) SceneTree::get()->process(0);
  if (!r->I) fail("the ride did not start");
  return r;
}

/** the worker has looked at all that was asked, built it and found nothing more to do */
void waitWorker(Impl& m, const std::string& what) {
  const long was = m.idles;
  waitFor(what, [&] {
    std::lock_guard<std::mutex> lk(m.mu);
    return m.idles >= was + 3 && !m.busy;
  });
}

void cityLines(RidePort* r, const std::string& city) {
  Impl& m = *r->I;
  snap::Lines L;
  snap::regionLines(L, geo::Json::parse(geo::cityReadFile(geo::profile::pathOf(m.root, m.buildCity.city))));
  snap::lightLines(L, city);
  snap::tourLines(L, city);
  snap::viewpointLines(L, m.rideCity.profile->places<geo::places::Viewpoints>(), *m.rideCity.proj);
  snap::trafficLines(L, m.rideCity, m.root, m.region, *m.graph);
  snap::crowdLines(L, *m.crowd);
  snap::adLines(L, m.ground.affichePage.plan);
  snap::terrainLine(L, m.rideCity);
  L.print(stdout, "city");
}

/** this tile next, whatever was built before */
void wantTile(Impl& m, const TKey& k) {
  std::lock_guard<std::mutex> lk(m.mu);
  m.focus = k;
  m.wanted.assign(1, k);
  m.dataWanted.clear();
  m.claimed.erase(k);
  m.pending.clear();
  m.rideIn.clear();
  m.lmIn.clear();
}

int holes(const std::string& city) {
  RidePort* r = startGame(city, false);
  Impl& m = *r->I;
  std::mutex mu;
  snap::InHole* now = nullptr;
  m.onTile = [&](const TileOut& o) {
    std::lock_guard<std::mutex> lk(mu);
    if (now) now->tile(o);
  };
  waitFor("the city", [&] { return r->loaded.load(); });
  if (!m.error.empty()) fail(m.error);
  const auto before = m.ground.beforeMesh;
  waitWorker(m, "the start");
  m.ground.beforeMesh = [&, before](int id, gp::TileGround& g) {
    {
      std::lock_guard<std::mutex> lk(mu);
      if (now) for (const gp::Part& p : g.parts) now->part("landmark:" + m.ground.lms[(size_t)id].name + ":", p);
    }
    if (before) before(id, g);
  };
  constexpr double WHOLE = 30000;
  for (const auto& s : m.rideCity.rules.holes.in(-WHOLE, -WHOLE, WHOLE, WHOLE)) {
    std::vector<TKey> tiles;
    for (int a = (int)std::floor(s->x0 / m.TILE); a <= (int)std::floor(s->x1 / m.TILE); a++)
      for (int b = (int)std::floor(s->z0 / m.TILE); b <= (int)std::floor(s->z1 / m.TILE); b++)
        if (m.avail.count({a, b})) tiles.push_back({a, b});
    const auto build = [&] { for (const TKey& k : tiles) wantTile(m, k), waitWorker(m, "a hole's tile"); };
    build();  // (the first time only for the ground's heights: the worker is at rest when they are read)
    double lo = 1e9, hi = -1e9, sum = 0;
    const auto corners = geo::holecut::ringOf(*s, s->rings[0], .5);
    for (const auto& c : corners) { const double y = m.buildCity.heightAt(c[0], c[1]); lo = std::min(lo, y); hi = std::max(hi, y); sum += y; }
    snap::InHole h{*s, sum / corners.size()};
    std::printf("hole at %.1f,%.1f: %.1f x %.1f m, floor %.2f, ground at its corners %.2f .. %.2f\n", s->x, s->z, s->x1 - s->x0, s->z1 - s->z0, s->a, lo, hi);
    for (const TKey& k : tiles)
      if (const geo::TileData* t = m.buildCity.tileAt(geo::tileKeyStr(k.first, k.second)))
        for (const auto& q : t->courts) if (std::hypot(q.x - s->x, q.z - s->z) < 60) std::printf("  court %s at %.1f,%.1f heading %.2f, %.1f x %.1f\n", q.sport.c_str(), q.x, q.z, q.heading, q.len, q.wid);
    { std::lock_guard<std::mutex> lk(mu); now = &h; }
    build();
    { std::lock_guard<std::mutex> lk(mu); now = nullptr; }
    std::this_thread::sleep_for(std::chrono::seconds(3));  // (the grid's part is made on the meshing thread)
    h.print();
    if (m.trace) snap::gridLines(*m.trace, h);
  }
  return 0;
}

/** who draws in a box: x z dx dz len half y0 y1 */
int room(const std::string& city, const std::vector<double>& b) {
  RidePort* r = startGame(city, false);
  Impl& m = *r->I;
  std::mutex mu;
  bool on = false;
  snap::InRoom h{b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], {}};
  m.onTile = [&](const TileOut& o) { std::lock_guard<std::mutex> lk(mu); if (on) h.tile(o); };
  waitFor("the city", [&] { return r->loaded.load(); });
  if (!m.error.empty()) fail(m.error);
  const auto before = m.ground.beforeMesh;
  waitWorker(m, "the start");
  m.ground.beforeMesh = [&, before](int id, gp::TileGround& g) {
    { std::lock_guard<std::mutex> lk(mu); if (on) for (const gp::Part& p : g.parts) h.part("landmark:" + m.ground.lms[(size_t)id].name + ":", p); }
    if (before) before(id, g);
  };
  std::vector<TKey> tiles;
  const int tx = (int)std::floor(b[0] / m.TILE), tz = (int)std::floor(b[1] / m.TILE);
  for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (m.avail.count({tx + i, tz + j})) tiles.push_back({tx + i, tz + j});
  for (int round = 0; round < 2; round++) {  // (the first only brings the neighbours' data)
    { std::lock_guard<std::mutex> lk(mu); on = round == 1; }
    for (const TKey& k : tiles) wantTile(m, k), waitWorker(m, "a tile of the box");
  }
  std::lock_guard<std::mutex> lk(mu);
  h.print();
  return 0;
}

int tiles(const std::string& city, const std::string& list, bool quick) {
  std::vector<Stop> stops = readStops(list);
  if (quick && stops.size() > QUICK) stops.resize(QUICK);
  RidePort* r = startGame(city, false);
  Impl& m = *r->I;
  std::mutex mu;
  std::map<std::string, snap::Lines> built;  // by "tx,tz": the last build of each
  snap::Lines models;                        // the landmarks built on their own since the last stop
  m.onTile = [&](const TileOut& o) {
    snap::Lines l = snap::tileLines(o);
    std::lock_guard<std::mutex> lk(mu);
    built[geo::tileKeyStr(o.tx, o.tz)] = std::move(l);
  };
  waitFor("the city", [&] { return r->loaded.load(); });
  if (!m.error.empty()) fail(m.error);
  const auto before = m.ground.beforeMesh;
  // (set while the worker may already build: the first tile's landmarks are not in the list, they are built again further on)
  waitWorker(m, "the start");
  m.ground.beforeMesh = [&, before](int id, gp::TileGround& g) {
    std::lock_guard<std::mutex> lk(mu);
    for (const gp::Part& p : g.parts) snap::partLine(models, "landmark:" + m.ground.lms[(size_t)id].name + ":", p);
    if (before) before(id, g);
  };
  cityLines(r, city);
  int missing = 0;
  for (const Stop& s : stops) {
    const geo::Point p = m.rideCity.proj->toLocal({s.lat, s.lon});
    const TKey k{(int)std::floor(p.x / m.TILE), (int)std::floor(p.z / m.TILE)};
    const std::string key = geo::tileKeyStr(k.first, k.second);
    const double t0 = nowMs();
    if (!m.avail.count(k)) {
      std::printf("%s MISSING 0 0\n", s.name.c_str());
      TKey near = k;
      int best = 1 << 30;
      for (const TKey& t : m.avail)
        if (const int d = std::abs(t.first - k.first) + std::abs(t.second - k.second); d < best) best = d, near = t;
      std::fprintf(stderr, "world_snap: %s: no tile %d,%d; the nearest is %d,%d\n", s.name.c_str(), k.first, k.second, near.first, near.second);
      missing++;
      continue;
    }
    wantTile(m, k);
    waitWorker(m, s.name);
    std::lock_guard<std::mutex> lk(mu);
    if (!built.count(key)) fail(s.name + " was not built");
    built[key].print(stdout, s.name);
    models.print(stdout, s.name);
    models = snap::Lines();
    built.clear();
    std::fprintf(stderr, "world_snap: %s %s in %.1f s\n", s.name.c_str(), key.c_str(), (nowMs() - t0) / 1000);
  }
  return missing ? 1 : 0;
}

/** frames without a step of the simulations, till every tile asked for is read, built and in the scene */
void settle(RidePort* r) {
  Impl& m = *r->I;
  r->set_paused(true);
  r->loadingScreen = true;  // (tiles are taken in whatever a frame takes)
  int still = 0;
  std::string held;  // what is not at rest, for the message
  waitFor("the tiles round the rider", [&] {
    const long was = m.idles;
    app::step(0.05);
    if (!r->ready) return false;
    std::lock_guard<std::mutex> lk(m.mu);
    const bool rooms = !m.shop.on || m.shop.applied || m.shop.magenta;  // (the sheet of rooms behind shop windows comes from a thread of its own)
    static const bool hurry = std::getenv("SNAP_HURRY");  // (a test: not waited for; the scene may differ then, traffic, crowd and rider may not)
    const bool helped = hurry || helping::now == 0;  // (a body or a model is taken in by the step that finds it made: all are, before the next one)
    const bool calm = rooms && helped && r->ready && m.pending.empty() && !m.cur && m.rideIn.empty() && m.lmIn.empty() && !m.busy;
    held = "tiles " + std::to_string(m.pending.size()) + ", ride data " + std::to_string(m.rideIn.size()) + ", landmarks " + std::to_string(m.lmIn.size()) +
      ", wanted " + std::to_string(m.wanted.size()) + (m.cur ? ", one coming in" : "") + (m.busy ? ", worker busy" : "") + (rooms ? "" : ", no shop rooms") + (helped ? "" : ", helpers at work");
    still = !calm ? 0 : still + (m.idles > was ? 1 : 0);
    return still >= 3;
  }, &held);
  r->set_paused(false);
  r->loadingScreen = false;
}

void rideLines(RidePort* r, const std::string& name) {
  Impl& m = *r->I;
  snap::Lines L;
  snap::Hash rider, cars, folk;
  rider << m.out.at.x << m.out.at.z << m.out.groundY << m.out.state.speed << m.out.heading;
  L.add("rider", 1, rider);
  for (const auto& c : m.traffic->all()) cars << c->id << c->at.x << c->at.z << c->heading;
  L.add("traffic", (long long)m.traffic->all().size(), cars);
  for (const auto& w : m.crowd->all()) folk << w->id << w->at.x << w->at.z << w->heading;
  L.add("crowd", (long long)m.crowd->all().size(), folk);
  snap::nodeLines(L, "node:", r);
  snap::nodeLines(L, "sims:", m.simRoot);
  snap::materialLines(L, "facade-material:", m.mats);
  snap::materialLines(L, "ground-material:", m.gmats.mats);
  L.print(stdout, name);
}

/** SNAP_STEPS=1: every step's lines and every vehicle of it, to find the first one that differs between two runs */
void stepLines(RidePort* r, int step) {
  const std::string name = "step-" + std::to_string(step);
  for (const auto& c : r->I->traffic->all()) std::printf("%s car %d edge %.0f at %.6f,%.6f heading %.5f\n", name.c_str(), c->id, (double)c->edgeId, c->at.x, c->at.z, c->heading);
  rideLines(r, name);
}

int places(const std::string& city, bool build, const char* buildings) {
  RidePort* r = startGame(city, false);
  Impl& m = *r->I;
  waitFor("the city", [&] { return r->loaded.load(); });
  if (!m.error.empty()) fail(m.error);
  waitWorker(m, "the start");
  { std::lock_guard<std::mutex> lk(m.mu); m.wanted.clear(); m.dataWanted.clear(); m.pending.clear(); }
  const std::vector<std::pair<int, int>> tiles(m.avail.begin(), m.avail.end());
  snap::places(m, tiles, [&](const std::pair<int, int>& k, const auto& use) { for (auto& lt : m.buildCity.readSome({k})) if (lt.present) use(lt); }, build, buildings);
  return 0;
}

int ride(const std::string& city, int seconds) {
  RidePort* r = startGame(city, true);
  eng::clockHold();
  std::this_thread::sleep_for(std::chrono::milliseconds(3));  // (a held clock still runs for 1 ms: past it the time is exact)
  eng::clockStep(CLOCK_AT - Time::get_singleton()->get_ticks_usec() / 1e6);
  const int perSecond = 20;  // (--fixed: 0.05 s a step)
  r->set_paused(true);  // (before the first step: what the start itself gave to other threads)
  waitFor("the start's helpers", [&] { return app::step(1.0 / perSecond), r->ready && (helping::now == 0 || std::getenv("SNAP_HURRY")); });
  r->set_paused(false);
  waitFor("the ride", [&] { return app::step(1.0 / perSecond), r->ready && r->I->haveOut; });  // (the first step only: from it on the tiles are asked for)
  settle(r);
  const bool each = std::getenv("SNAP_STEPS");
  if (each) stepLines(r, -1);
  for (int i = 0; i <= seconds * perSecond; i++) {
    eng::clockStep(1.0 / perSecond);
    app::step(1.0 / perSecond);
    settle(r);
    if (each) stepLines(r, i);
    if (i != perSecond && i != seconds * perSecond) continue;
    eng::clockStep(REFRESH_S);  // (what is redrawn a few times a second, as the signals' lamps, is redrawn once more now that all is at rest)
    settle(r);
    rideLines(r, "ride-" + std::to_string(i / perSecond) + "s");
  }
  return 0;
}
}  // namespace

int main(int argc, char** argv) {
  const std::vector<std::string> a(argv + 1, argv + argc);
  if (a.size() == 1 && a[0] == "ported") return snap::ported();
  if (a.size() == 1 && a[0] == "skyline") return snap::skyline();
  if (a.size() == 2 && a[0] == "builders") return snap::builders(a[1].c_str());
  if (a.size() == 2 && a[0] == "holes") {
    const int rc = holes(a[1]);
    std::fflush(stdout);
    std::_Exit(rc);
  }
  if (a.size() >= 2 && (a[0] == "places" || a[0] == "built")) {
    const int rc = places(a[1], a[0] == "built", a.size() > 2 ? a[2].c_str() : nullptr);
    std::fflush(stdout);
    std::_Exit(rc);
  }
  if (a.size() == 10 && a[0] == "room") {
    std::vector<double> b; for (size_t i = 2; i < a.size(); i++) b.push_back(std::atof(a[i].c_str()));
    const int rc = room(a[1], b);
    std::fflush(stdout);
    std::_Exit(rc);
  }
  if (a.size() < 2 || (a[0] == "tiles" && a.size() < 3)) fail("tiles CITY LIST [--quick] | ride CITY [SECONDS] | ported < NAMES | skyline < NAMES | builders NAMES | room CITY X Z DX DZ LEN HALF Y0 Y1");
  const int rc = a[0] == "tiles" ? tiles(a[1], a[2], a.size() > 3 && a[3] == "--quick") : ride(a[1], a.size() > 2 ? std::atoi(a[2].c_str()) : 10);
  std::fflush(stdout);
  std::_Exit(rc);  // (the worker waits for the next tile: no tidy end)
}
