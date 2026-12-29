// boats_port.cpp — see boats_port.h. Counterparts: render/boats.ts boatsLayer (geo/boats.hpp), render/river-traffic.ts RiverTraffic (geo/river_traffic.hpp).
#include "tune.hpp"
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "boats_port.h"
#include "quality.h"
#include "../../geo/river_traffic.hpp"
#include "boats_own.h"
#include "water_kind.h"
#include "../../geo/harbour.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <mutex>
#include <thread>

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
bool ownBoats() { static const bool on = !envOn("GP_BOXBOATS"); return on; }
// the moored boats a tile's worker found for the port's own bodies (boats_own.h), until the fleet takes the tile in
std::mutex berthsMu; std::map<std::pair<int, int>, std::vector<cityport::OwnBoat>> berths;
/** which of them a kind of moored.hpp or river_traffic.hpp becomes, or -1 (its boxes stay) */
int ownKind(const std::string& k, double L, double seed) {
  using namespace geo::boatfleet; const bool odd = (int64_t)std::llround(std::fabs(seed)) % 2;
  if (k == "peniche") return L < 29 ? LUXEMOTOR : odd ? PENICHE_B : PENICHE;
  if (k == "dutch") return LUXEMOTOR;
  if (k == "workBarge" || k == "barge") return L < 27 ? LUXEMOTOR : WORKBARGE;
  if (k == "tourBoat" || k == "bateauMouche") return L < 31 ? RIVERBUS : TRIPBOAT;
  if (k == "batobus") return RIVERBUS;
  if (k == "ferry" || k == "cruise" || k == "alcatraz") return FERRY;
  if (k == "cruiser") return L < 6 ? SPEEDBOAT : L > 15.5 ? LUXEMOTOR : CRUISER;
  if (k == "venue") return L < 27 ? FLOATHOME : VENUE;
  if (k == "carrier") return CARRIER; if (k == "floatHome") return FLOATHOME; if (k == "pontoon") return PONTOON; if (k == "pusher") return PUSHER; if (k == "police" || k == "launch") return POLICE;
  if (k == "motorYacht" || k == "motor yacht") return MOTORYACHT; if (k == "speedboat") return SPEEDBOAT; if (k == "houseboat") { static const int H[5] = {HOUSEBOAT, HOUSEBOAT_B, SHINGLED, MODERN, ARK}; return L > 17 ? ARK : H[(int64_t)std::llround(std::fabs(seed)) % 5]; } if (k == "tug") return TUG; if (k == "kayak") return KAYAK; if (k == "rowboat") return ROWBOAT; if (k == "sailboat") return SLOOP_BERTH;
  return -1;
}
/** its own length and beam and the height of its deck, metres, and how far it may be stretched: what a boat is fitted from */
struct Own { double L, B, deck, l0 = .72, l1 = 1.3, b0 = .85, b1 = 1.25; };
Own ownSize(int k) {
  using namespace geo::boatfleet;
  switch (k) {
    case LUXEMOTOR: return {24, 4.6, .9}; case TRIPBOAT: return {40, 7.6, 1.0}; case RIVERBUS: return {25, 5.6, 1.0}; case WORKBARGE: return {38.5, 5.05, .8}; case SLOOP: case SLOOP_BERTH: return {11, 3.5, 1.0}; case KETCH: return {14.1, 4.2, 1.2}; case FERRY: return {40, 10, 2.4};
    case MOTORYACHT: return {14, 4.3, 1.35}; case SPEEDBOAT: return {6.8, 2.35, .7}; case CRUISER: return {10.5, 3.4, 1.05, .7, 1.5}; case POLICE: return {10.5, 3.4, .95}; case ROWBOAT: return {4.3, 1.45, .4}; case KAYAK: return {4.3, .64, .2}; case FISHER: return {12.6, 4.0, .6}; case TUG: return {26, 9.4, 1.4}; case PUSHER: return {20, 7.2, .7, .5, 1.45, .7, 1.4};
    case CARRIER: return {333, 77, 19, .96, 1.04, .96, 1.04}; case VENUE: return {40, 11, 1.05, .67, 1.5, .8, 1.55}; case FLOATHOME: return {19, 8, .62, .65, 2.0, .7, 1.5}; case HOUSEBOAT: case HOUSEBOAT_B: return {13, 6, .62, .75, 1.5, .75, 1.4}; case SHINGLED: return {14, 7, .62, .7, 1.4, .7, 1.4}; case MODERN: return {14, 6.6, .62, .7, 1.4, .7, 1.4}; case ARK: return {18, 5.4, 1.0, .7, 1.5, .7, 1.5}; case TAJ: return {10.2, 18.2, .7}; case PONTOON: return {30, 6, .75, .4, 1.8, .7, 1.6};
  }
  return {38.5, 5.05, 1.38};
}
double ownDeck(int k) { return ownSize(k).deck; }
void stretch(cityport::OwnBoat& b, double L, double B) { const Own s = ownSize(b.kind); b.sz = std::clamp(L / s.L, s.l0, s.l1); b.sx = std::clamp(B / s.B, s.b0, s.b1); }
}

// ============================================================ the moored boats (per tile, worker)
namespace gp {
using namespace godot;

struct BoatsBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool on = true, debug = false;
  geo::boats::BoatLibrary lib; bool haveLib = false;
  std::vector<geo::boats::LocalHandBoat> hand;
  std::atomic<long> nTiles{0}, nBoats{0}, nHand{0}, nGang{0}, nTris{0};
  const geo::TileData* tileAt(const std::string& k) const { return cd->tileAt(k); }
};

BoatsBuilder::BoatsBuilder() {}
BoatsBuilder::~BoatsBuilder() {}
long BoatsBuilder::boatsBuilt() const { return I ? I->nBoats.load() : 0; }
long BoatsBuilder::tilesBuilt() const { return I ? I->nTiles.load() : 0; }

void BoatsBuilder::init(const geo::CityData& cd, geo::City& city) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.debug = envOn("GP_DEBUG");
  m.on = gq::cfg().boats && !envOn("GP_NOBOATS") && !envOn("GP_NOEXTRAS");
  if (!m.on) return;
  if (geo::profile::isParisLook(*cd.profile)) {
    m.lib = geo::boats::parisBoats(); m.haveLib = true;
    if (cd.proj) {  // game.ts:1083 the boats hand-placed off aerials, projected from the city origin
      try {
        const geo::Json hb = geo::Json::parse(geo::cityReadFile(cd.root + "/src/render/paris/hand-boats.json"));
        for (size_t i = 0; i < hb.a.size(); i++) {
          const geo::Json& t = hb.a[i];
          for (size_t j = 0; j < t["boats"].a.size(); j++) {
            const geo::Json& h = t["boats"].a[j];
            const geo::Point a = cd.proj->toLocal({h["a"].a[0].n, h["a"].a[1].n}), b = cd.proj->toLocal({h["b"].a[0].n, h["b"].a[1].n});
            m.hand.push_back({a.x, a.z, b.x, b.z, h["w"].n, h["kind"].s, (double)(7001 + (int)i * 131 + (int)j * 17)});
          }
        }
      } catch (const std::exception&) {}
    }
  } else if (geo::profile::isSanFranciscoLook(*cd.profile)) { m.lib = geo::boats::sfBoats(); m.haveLib = true; }
  if (!m.haveLib) m.on = false;
}

void BoatsBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on) return;
  Impl& m = *I;
  if (!m.tileAt(key)) return;
  geo::boats::LayerIn in = geo::boats::assemble([&m](const std::string& k) { return m.tileAt(k); }, tx, tz, m.TILE);
  if (in.boats.empty() && m.hand.empty()) return;
  geo::Terrain& terrain = *m.city->terrain;
  in.ground = [&terrain](double x, double z) -> std::optional<double> { return terrain.heightAt(x, z); };
  if (terrain.walls()) in.wallLandSide = [&terrain](double x, double z) { return terrain.walls()->side(x, z, terrain.stepAt(x, z)) == 1; };
  std::vector<cityport::OwnBoat> mine;
  if (ownBoats()) in.take = [&mine, &m](const geo::boats::LayerIn::Berth& q) -> std::optional<double> {
    std::string kd = q.kind; if (m.cd && m.cd->proj && geo::profile::isSanFranciscoLook(*m.cd->profile)) {
      for (const auto& s : geo::boatfleet::shipBerths()) { const geo::Point p = m.cd->proj->toLocal(geo::LatLon{s.lat, s.lon}); if (std::hypot(p.x - q.x, p.z - q.z) < (s.kind == geo::boatfleet::TAJ ? 9 : 25)) return 1.0; }   // OSM's outline of a ship shipBerths() has
      const geo::Point w = m.cd->proj->toLocal(geo::LatLon{37.862, -122.4905}); if (q.x < w.x && q.z > w.z && (kd == "sailboat" || kd == "motorYacht") && (int64_t)std::llround(std::fabs(q.seed)) % 7) kd = "houseboat"; }   // Waldo Point: narrow outlines too are homes
    const int k = ownKind(kd, q.L, q.seed); if (k < 0) return std::nullopt;
    cityport::OwnBoat b; b.kind = k; b.x = q.x; b.y = q.level; b.z = q.z; b.heading = q.angle; b.seed = q.seed; stretch(b, q.L, q.B);
    const double off = q.qx * std::cos(q.angle) - q.qz * std::sin(q.angle), gap = std::fabs(off) - ownSize(k).B * b.sx / 2, deck = ownDeck(k);   // (+x of the boat is (cos, -sin))
    if (q.quay && gap > -1 && gap < 7 && q.rise - deck > -.6 && q.rise - deck < 6) { b.side = off > 0 ? 1 : 2; b.gap = std::max(0.0, gap); b.rise = std::max(0.0, q.rise - deck); }
    mine.push_back(b); return deck;
  };
  geo::boats::Result r = geo::boats::build(&m.lib, m.hand, in);
  { std::lock_guard<std::mutex> lk(berthsMu); if (mine.empty()) berths.erase({tx, tz}); else berths[{tx, tz}] = mine; }
  if (r.mesh.indices.empty()) { m.nTiles += !mine.empty(); m.nBoats += r.osm + r.hand; m.nHand += r.hand; return; }
  Part p; p.name = "boats:" + key; p.mat = "cartoonBoat"; p.tag = "solid"; p.pri = 0;  // boats.ts: cartoonMaterial 'cartoonBoat', renderingGroupId 3
  p.d = pack(r.mesh, true);
  out.parts.push_back(std::move(p));
  m.nTiles++; m.nBoats += r.osm + r.hand; m.nHand += r.hand; m.nGang += r.gangways; m.nTris += (long)r.mesh.indices.size() / 3;
  if (m.debug || envOn("GP_BOATDEBUG"))
    std::fprintf(stderr, "[boats] %s: %d osm %d hand %d gangways %d huts %ld tris (total %ld boats, %ld tiles)\n", key.c_str(), r.osm, r.hand, r.gangways, r.huts, (long)r.mesh.indices.size() / 3, m.nBoats.load(), m.nTiles.load());
}
}  // namespace gp

// ============================================================ the moving boats (main thread)
namespace cityport {
using namespace godot;
TUNE(double, ROW_SPEED, 0.8);   // m/s of the hired rowing boats on the lakes
TUNE(int, BOATS_PER_FRAME, 1);  // tunable: boats whose meshes are uploaded per frame while the fleet is adopted
namespace rt = geo::rivertraffic;

std::vector<WaterRing> waterOf(const geo::TileData& t) {
  std::vector<WaterRing> v;
  for (const geo::TileArea& a : t.areas) if (a.kind == "water" && a.level) v.push_back({a.ring, *a.level, {a.holes.begin(), a.holes.end()}});
  return v;
}

struct BoatFleet::Impl {
  Node3D* parent = nullptr; gp::GroundMats* mats = nullptr; Node3D* root = nullptr;
  double TILE = 200; bool on = true;
  struct Path { std::unique_ptr<rt::Traffic> tr; std::vector<std::array<gp::PackedMesh, 2>> packed; std::vector<Node3D*> nodes; std::vector<rt::Pose> poses; std::string name; };
  std::vector<Path> paths;
  std::map<std::pair<int, int>, std::vector<WaterRing>> water;
  std::map<long, std::pair<int, int>> keys;
  std::thread worker; std::atomic<bool> built{false}; bool adopted = false;
  std::unique_ptr<OwnBoats> own; std::map<std::pair<int, int>, std::vector<OwnBoat>> lying; double clock = 0, moorAt = 0;   // boats_own.h: the port's own bodies, and which lie in each loaded tile
  std::vector<OwnBoat> ships;   // the historic ships at their piers (boat_fleet3.hpp)
  std::vector<OwnHarbour> harbours; std::map<std::string, std::vector<OwnBoat>> waiting;   // the yacht harbours' boats: by 200 m squares; those whose water is not loaded yet
  struct Lake { double x, z, r; int n; std::vector<OwnBoat> boats; int tries = 0; }; std::vector<Lake> lakes;   // where boats are hired out
  /** the rowing boats of a lake: put on open water as its tiles come in, then rowed about, turning off before the bank */
  void row(double dt, double cx, double cz) {
    const auto wet = [&](double x, double z, double r) { for (int k = 0; k < 6; k++) if (!waterAt(x + r * std::cos(k * 1.0472), z + r * std::sin(k * 1.0472))) return false; return true; };
    for (Lake& l : lakes) {
      if (std::hypot(l.x - cx, l.z - cz) > l.r + 900) { l.tries = 0; continue; }
      for (int k = 0; k < 3 && (int)l.boats.size() < l.n && l.tries < 4000; k++) { const int i = l.tries++; const auto h = [i](double a) { const double v = std::sin(i * a + 1.7) * 43758.5453; return v - std::floor(v); }; const double x = l.x + (h(12.9898) * 2 - 1) * l.r, z = l.z + (h(78.233) * 2 - 1) * l.r; if (!wet(x, z, 9)) continue; bool room = true; for (const OwnBoat& b : l.boats) room &= std::hypot(b.x - x, b.z - z) > 18; if (!room) continue;
        OwnBoat b; b.kind = geo::boatfleet::ROWBOAT; b.x = x; b.z = z; b.y = *waterAt(x, z); b.heading = h(3.71) * 6.283; b.seed = i + 11; b.speed = ROW_SPEED * (.7 + .5 * h(5.13)); l.boats.push_back(b); }
      for (OwnBoat& b : l.boats) {
        if (std::hypot(b.x - cx, b.z - cz) > 700) continue; const double ph = b.seed * 1.7, bend = std::sin(clock * .11 + ph) * .10, side = std::sin(ph) > 0 ? 1 : -1, s = std::sin(b.heading), c = std::cos(b.heading); const bool ahead = wet(b.x + s * 9, b.z + c * 9, 3);
        b.heading += (ahead ? bend : side * .45) * dt; const double v = b.speed * (ahead ? 1 : .3); if (waterAt(b.x + s * 2.6, b.z + c * 2.6)) { b.x += s * v * dt; b.z += c * v * dt; } if (const auto y = waterAt(b.x, b.z)) b.y = *y; }
    }
  }
  /** harbour.hpp's berths, once the tile under each is here and says how high the water stands; what lies on a breakwater is dropped */
  void moor() {
    { std::lock_guard<std::mutex> l(geo::harbour::MU); for (auto& f : geo::harbour::FRESH) { bool had = waiting.count(f.first); for (auto& h : harbours) had |= h.key == f.first; if (had) continue; auto& w = waiting[f.first];
      for (const auto& b : f.second) { static const int K[9] = {geo::boatfleet::SLOOP_BERTH, geo::boatfleet::MOTORYACHT, geo::boatfleet::SPEEDBOAT, geo::boatfleet::FISHER, geo::boatfleet::HOUSEBOAT, geo::boatfleet::HOUSEBOAT_B, geo::boatfleet::SHINGLED, geo::boatfleet::MODERN, geo::boatfleet::ARK}; OwnBoat o; o.kind = K[std::clamp(b.kind, 0, 8)]; o.x = b.x; o.z = b.z; o.heading = b.angle; o.seed = b.seed; o.ground = b.ground; const Own s = ownSize(o.kind); stretch(o, b.L, s.B * std::clamp(b.L / s.L, .85, 1.2)); o.keen = HARBOUR_KEEN; w.push_back(o); } } geo::harbour::FRESH.clear(); }
    for (auto it = waiting.begin(); it != waiting.end();) {
      auto& w = it->second; size_t left = 0; for (OwnBoat& o : w) {
        const int tx = (int)std::floor(o.x / TILE), tz = (int)std::floor(o.z / TILE); if (!water.count({tx, tz})) { w[left++] = o; continue; } const auto y = waterAt(o.x, o.z); if (!y) continue; if (o.ground > *y + .1) { if (std::getenv("GP_BOATDEBUG")) std::fprintf(stderr, "[boats] berth on land %.0f,%.0f ground %.2f water %.2f\n", o.x, o.z, o.ground, *y); continue; }
        { bool met = false; for (const auto& e : harbours) if (e.key != it->first && std::hypot(e.x - o.x, e.z - o.z) < TILE) for (const OwnBoat& n : e.boats) met |= std::hypot(n.x - o.x, n.z - o.z) < 9; if (met) continue; }   // another harbour's boat lies there
        if (std::getenv("GP_BOATDEBUG")) std::fprintf(stderr, "[boats] berth %s %d %.0f,%.0f\n", it->first.c_str(), o.kind, o.x, o.z); const double q = 5, s = std::sin(o.heading), c = std::cos(o.heading); if (!waterAt(o.x + s * q, o.z + c * q) || !waterAt(o.x - s * q, o.z - c * q)) { if (water.count({(int)std::floor((o.x + s * q) / TILE), (int)std::floor((o.z + c * q) / TILE)}) && water.count({(int)std::floor((o.x - s * q) / TILE), (int)std::floor((o.z - c * q) / TILE)})) continue; }
        o.y = *y; OwnHarbour* h = nullptr; for (auto& e : harbours) if (e.key == it->first && e.tx == tx && e.tz == tz) h = &e; if (!h) { harbours.emplace_back(); h = &harbours.back(); h->key = it->first; h->tx = tx; h->tz = tz; h->x = (tx + .5) * TILE; h->z = (tz + .5) * TILE; } h->boats.push_back(o); h->stale = true; }
      w.resize(left); ++it;   // (an empty one stays: its place in the list says it has been here)
    }
  }
  int total = 0, drawn = 0, drawnMaxV = 0; double updMax = 0; long frames = 0;
  std::string city;
  ~Impl() { if (worker.joinable()) worker.join(); }

  std::optional<double> waterAt(double x, double z) const {
    const auto it = water.find({(int)std::floor(x / TILE), (int)std::floor(z / TILE)});
    if (it == water.end()) return std::nullopt;
    for (const WaterRing& w : it->second) if (geo::boats::inside(w.ring, x, z)) { bool dry = false; for (const auto& h : w.holes) dry |= geo::boats::inside(h, x, z); if (!dry) return w.level + 0.03; }  // city.ts waterLevelAt
    return std::nullopt;
  }
  size_t ap = 0, ab = 0; Node3D* grp = nullptr;
  /** adopts up to `n` boats (the meshes upload on this thread: a few a frame, so no frame stalls) */
  void adopt(int n) {
    while (n > 0 && ap < paths.size()) {
      Path& p = paths[ap];
      if (!grp) { grp = memnew(Node3D); grp->set_name(String(("river:" + p.name).c_str())); root->add_child(grp); }
      if (ab >= p.tr->boats.size()) { ap++; ab = 0; grp = nullptr; continue; }
      rt::Boat& b = p.tr->boats[ab];
      if (p.packed[ab][0].P.is_empty()) { p.nodes.push_back(nullptr); ab++; adoptedBoats++; continue; }   // (one of our own)
      Node3D* nd = memnew(Node3D); nd->set_name(String((b.kind + ":" + std::to_string(ab)).c_str())); nd->set_visible(false);
      { gp::Part pt; pt.name = "riverboat:" + b.kind; pt.mat = "cartoonBoat"; pt.tag = "solid"; pt.pri = 0;
        pt.d = std::move(p.packed[ab][0]); pt.mesh = gp::toMesh(pt.d, false); pt.d = gp::PackedMesh();
        nd->add_child(gp::makeNode(pt, mats->get(pt), String(pt.name.c_str()))); }
      { gp::Part pt; pt.name = "wake:" + b.kind; pt.mat = "fountain"; pt.pri = 2;  // river-traffic.ts:129 the wake in the fountains' material (kind 3), group 3
        pt.d = std::move(p.packed[ab][1]); pt.mesh = gp::toMesh(pt.d, false); pt.d = gp::PackedMesh();
        nd->add_child(gp::makeNode(pt, mats->get(pt), String(pt.name.c_str()))); }
      b.body = geo::MeshBuilder(); b.wake = geo::MeshBuilder();
      grp->add_child(nd); p.nodes.push_back(nd);
      ab++; n--; adoptedBoats++;
    }
    if (ap >= paths.size()) adopted = true;
  }
  int adoptedBoats = 0; double adoptMax = 0;
};

/** which water this is and how high it stands (water_kind.h): the sea's level, or the Seine's where its middle line crosses the first of these tiles that has it */
static void whichWater(const geo::CityData& cd) {
  WATER_BAY = geo::profile::isSanFranciscoLook(*cd.profile) ? 1.f : 0.f; WATER_TOP = 1e5f;
  if (!geo::profile::isParisLook(*cd.profile)) { if (cd.index["sea"].type == geo::Json::Num) WATER_TOP = (float)cd.index["sea"].n; return; }
  try {
    const geo::Json rj = geo::Json::parse(geo::cityReadFile(cd.root + "/public/cities/" + cd.city + "/v3/river.json")); const auto& q = rj["points"].a; const size_t n = q.size() / 2;
    for (int k = 0; k < 9 && n; k++) {
      const size_t i = n * (size_t)(k * 4 % 9 + 1) / 11; const double x = q[i * 2].n, z = q[i * 2 + 1].n; const std::string f = cd.root + "/public/cities/" + cd.city + "/v3/" + std::to_string((int)std::floor(x / cd.TILE)) + "_" + std::to_string((int)std::floor(z / cd.TILE)) + ".json"; if (!std::filesystem::exists(f)) continue;
      const geo::Json t = geo::Json::parse(geo::cityReadFile(f)); double low = 1e9; for (const geo::Json& a : t["areas"].a) if (a["kind"].type == geo::Json::Str && a["kind"].s == "water" && a["level"].type == geo::Json::Num) low = std::min(low, a["level"].n); if (low < 1e9) { WATER_TOP = (float)((low + cd.index["zFloor"].n) / 100); return; }   // (centimetres over the city's floor, as tile.hpp reads them)
    }
  } catch (const std::exception&) {}
}
BoatFleet::BoatFleet(Node3D* parent, gp::GroundMats* mats, const geo::CityData& cd) : I(new Impl()) {
  Impl& m = *I; m.parent = parent; m.mats = mats; m.TILE = cd.TILE; m.city = cd.city;
  m.on = gq::cfg().boats && !envOn("GP_NOBOATS"); whichWater(cd); if (envOn("GP_BOATLOG")) std::fprintf(stderr, "BOATWATER bay %.0f, level %.2f\n", WATER_BAY.load(), WATER_TOP.load());
  if (!m.on) return;
  m.root = memnew(Node3D); m.root->set_name("river_traffic"); parent->add_child(m.root);
  if (ownBoats()) { m.own.reset(new OwnBoats()); m.own->bay = geo::profile::isSanFranciscoLook(*cd.profile); m.own->start();
    if (m.own->bay && cd.proj) for (const auto& s : geo::boatfleet::shipBerths()) { const geo::Point q = cd.proj->toLocal(geo::LatLon{s.lat, s.lon}); OwnBoat o; o.kind = s.kind; o.x = q.x; o.z = q.z; o.heading = s.bearing * M_PI / 180; o.seed = 1; m.ships.push_back(o); }
    struct L { double lat, lon, r; int n; }; static const L PARIS[] = {{48.8655, 2.2635, 520, 14}, {48.8318, 2.4140, 330, 10}, {48.8125, 2.1000, 700, 10}}, BAY[] = {{37.7686, -122.4745, 260, 10}};   // the lower lake of the Bois de Boulogne, Daumesnil, Versailles' great canal; Stow Lake
    if (cd.proj) for (const L* l = geo::profile::isParisLook(*cd.profile) ? PARIS : BAY, *e = geo::profile::isParisLook(*cd.profile) ? std::end(PARIS) : geo::profile::isSanFranciscoLook(*cd.profile) ? std::end(BAY) : BAY; l < e; l++) { const geo::Point q = cd.proj->toLocal({l->lat, l->lon}); m.lakes.push_back({q.x, q.z, l->r, l->n, {}}); } }
  if (!gq::cfg().riverTraffic) { m.built = true; return; }
  const int cap = std::getenv("GP_BOATDENSE") ? 100000 : std::max(0, gq::cfg().boatCap);
  struct Spec { std::string name; std::vector<double> pts; std::vector<rt::BoatKind> fleet; };
  std::vector<Spec> specs;
  if (geo::profile::isParisLook(*cd.profile)) {
    try {  // river-traffic.ts riverLine: the Seine's centre line, where the bake has one
      // (test aid GP_RIVERFROM=<city>: that city's river line shifted onto this city's origin, so a mini city beside the Seine gets traffic)
      const char* from = std::getenv("GP_RIVERFROM");
      const std::string rc = from && *from ? std::string(from) : cd.city;
      const geo::Json rj = geo::Json::parse(geo::cityReadFile(cd.root + "/public/cities/" + rc + "/v3/river.json"));
      Spec s; s.name = "Seine";
      double ox = 0, oz = 0;
      if (rc != cd.city && cd.proj) {
        const geo::Json ij = geo::Json::parse(geo::cityReadFile(cd.root + "/public/cities/" + rc + "/v3/index.json"));
        const geo::Point o = cd.proj->toLocal({ij["origin"]["lat"].n, ij["origin"]["lon"].n}); ox = o.x; oz = o.z;
      }
      for (size_t i = 0; i + 1 < rj["points"].a.size(); i += 2) { s.pts.push_back(rj["points"].a[i].n + ox); s.pts.push_back(rj["points"].a[i + 1].n + oz); }
      s.fleet = rt::parisFleet();
      if (s.pts.size() >= 4) specs.push_back(std::move(s));
    } catch (const std::exception&) {}
  } else if (geo::profile::isSanFranciscoLook(*cd.profile) && cd.proj) {
    for (const rt::BayRoute& r : rt::sfRoutes()) {
      Spec s; s.name = r.name; s.fleet = r.fleet;
      for (const auto& ll : r.points) { const geo::Point q = cd.proj->toLocal({ll[0], ll[1]}); s.pts.push_back(q.x); s.pts.push_back(q.z); }
      specs.push_back(std::move(s));
    }
  }
  if (specs.empty()) { m.built = true; return; }
  Impl* mp = &m;
  const int dense = std::getenv("GP_BOATDENSE") ? std::atoi(std::getenv("GP_BOATDENSE")) : 0;  // test aid: this many boats on the path (so one is over loaded water)
  m.worker = std::thread([mp, specs = std::move(specs), cap, dense]() mutable {
    // our own bodies are instances and cost nothing here; the others are dealt out one a path a round until `cap` are given (mobile: fewer movers), so no path goes without
    std::vector<std::unique_ptr<rt::Traffic>> trs; std::vector<std::vector<char>> keep; size_t most = 0; int left = cap;
    const auto ours = [](const rt::Boat& b) { return ownBoats() && (b.kind == "sailboat" || ownKind(b.kind, b.bodyL * 2, 0) >= 0); };
    for (Spec& s : specs) { trs.push_back(std::make_unique<rt::Traffic>(s.pts, s.fleet, true, dense)); keep.emplace_back(trs.back()->boats.size(), 0); most = std::max(most, keep.back().size()); }
    for (size_t r = 0; r < most; r++) for (size_t k = 0; k < trs.size(); k++) if (r < keep[k].size()) { if (ours(trs[k]->boats[r])) keep[k][r] = 1; else if (left > 0) { keep[k][r] = 1; left--; } }
    for (size_t k = 0; k < trs.size(); k++) {
      auto& bs = trs[k]->boats; size_t w = 0; for (size_t i = 0; i < bs.size(); i++) if (keep[k][i]) { if (w != i) bs[w] = std::move(bs[i]); w++; } bs.resize(w); if (!w) continue;
      Impl::Path p; p.tr = std::move(trs[k]); p.name = specs[k].name;
      for (rt::Boat& b : p.tr->boats) { if (b.kind == "carrier") b.lane = 30;   // (77 m wide: 110 m to the right of the route took her along the pier heads)
        if (ours(b)) p.packed.push_back({}); else p.packed.push_back({gp::pack(b.body, true), gp::pack(b.wake, false)}); b.body = geo::MeshBuilder(); b.wake = geo::MeshBuilder(); }
      if (envOn("GP_BOATLOG")) { std::string l; for (const rt::Boat& b : p.tr->boats) l += " " + b.kind + (ours(b) ? "*" : ""); std::fprintf(stderr, "BOATPATH %s:%s\n", p.name.c_str(), l.c_str()); }
      mp->total += (int)p.tr->boats.size(); mp->paths.push_back(std::move(p));
    }
    mp->built = true;
  });
}
BoatFleet::~BoatFleet() { if (I->worker.joinable()) I->worker.join(); }

void BoatFleet::tileIn(long key, int tx, int tz, std::vector<WaterRing> water) {
  if (!I->on) return;
  I->water[{tx, tz}] = std::move(water); I->keys[key] = {tx, tz};
  std::lock_guard<std::mutex> lk(berthsMu); if (const auto it = berths.find({tx, tz}); it != berths.end()) { I->lying[{tx, tz}] = std::move(it->second); berths.erase(it); } else I->lying.erase({tx, tz});
}
void BoatFleet::tileOut(long key) {
  const auto it = I->keys.find(key);
  if (it == I->keys.end()) return;
  I->water.erase(it->second); I->lying.erase(it->second); I->keys.erase(it);
}

void BoatFleet::update(double dt, double x, double z, double fx, double fz) {
  Impl& m = *I;
  if (!m.on) return;
  m.clock += std::min(dt, 0.25); OwnBoats* own = m.own && m.own->ready(m.root) ? m.own.get() : nullptr; if (own) own->begin();
  struct End { OwnBoats* o; ~End() { if (o) o->end(); } } atEnd{own};
  if (own) { if (m.clock >= m.moorAt) { m.moorAt = m.clock + .5; m.moor(); } m.row(envOn("GP_BOATSTILL") ? 0.0 : std::min(dt, 0.1), x, z); for (const Impl::Lake& l : m.lakes) for (const OwnBoat& b : l.boats) own->put(b, m.clock, x, z, fx, fz);
    for (OwnBoat& s : m.ships) if (std::hypot(s.x - x, s.z - z) < BOAT_FAR + 200) { const auto w = m.waterAt(s.x, s.z); s.y = w ? *w : (double)WATER_TOP.load(); own->put(s, m.clock, x, z, fx, fz); }
    for (OwnHarbour& h : m.harbours) own->harbour(h, m.clock, x, z, fx, fz); }
  if (own) for (const auto& t : m.lying) for (const OwnBoat& b : t.second) own->put(b, m.clock, x, z, fx, fz);
  if (!m.built) return;   // (the worker is still filling `paths`)
  if (!m.adopted) { const auto a0 = std::chrono::steady_clock::now(); m.adopt(BOATS_PER_FRAME); m.adoptMax = std::max(m.adoptMax, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a0).count()); }
  if (m.paths.empty()) return;
  const auto t0 = std::chrono::steady_clock::now();
  const double range = gq::cfg().boatRange;
  m.drawn = 0;
  const auto waterAt = [&m](double px, double pz) { return m.waterAt(px, pz); };
  for (Impl::Path& p : m.paths) {
    static const bool STILL = envOn("GP_BOATSTILL");   // test aid: every boat stays where she started (her wake too), to be photographed
    p.tr->update(STILL ? 0.0 : std::min(dt, 0.25), x, z, waterAt, p.poses, range);
    for (size_t i = 0; i < p.poses.size() && i < p.nodes.size(); i++) {
      const rt::Pose& s = p.poses[i]; Node3D* n = p.nodes[i];
      if (!n && p.tr->boats[i].kind == "carrier") { static const bool LOG = envOn("GP_BOATLOG"); static double next = 0; if (LOG && m.clock > next) { next = m.clock + 5; std::fprintf(stderr, "CARRIER x=%.0f z=%.0f y=%.1f heading=%.2f %s\n", p.tr->boats[i].x, p.tr->boats[i].z, s.y, p.tr->boats[i].heading, s.enabled ? "drawn" : "out of range"); } }
      if (!n) { if (!own || !s.enabled) continue; const rt::Boat& b = p.tr->boats[i]; OwnBoat o; o.kind = b.kind == "sailboat" ? (i % 4 == 3 ? geo::boatfleet::KETCH : geo::boatfleet::SLOOP) : b.kind == "peniche" ? geo::boatfleet::WORKBARGE : ownKind(b.kind, b.bodyL * 2, 0); o.x = s.x; o.z = s.z; o.y = m.waterAt(s.x, s.z).value_or(s.y); o.heading = s.ry; o.seed = 7919.0 * ((double)i + 1); o.speed = b.speed; stretch(o, b.bodyL * 2, b.bodyB * 2); own->put(o, m.clock, x, z, fx, fz); m.drawn++; continue; }
      if (!s.enabled) { if (n->is_visible()) n->set_visible(false); continue; }
      n->set_transform(Transform3D(Basis::from_euler(Vector3((real_t)s.rx, (real_t)s.ry, (real_t)s.rz)), Vector3((real_t)s.x, (real_t)s.y, (real_t)s.z)));  // Babylon yaw-pitch-roll = Godot YXZ
      if (!n->is_visible()) n->set_visible(true);
      m.drawn++;
    }
  }
  m.drawnMaxV = std::max(m.drawnMaxV, m.drawn);
  static const bool LOG = envOn("GP_BOATLOG");
  if (LOG && (m.frames % 120) == 1) std::fprintf(stderr, "BOATLOG %s\n", tally().c_str());
  if (LOG && (m.frames % 600) == 60) { for (const Impl::Lake& l : m.lakes) for (const OwnBoat& b : l.boats) std::fprintf(stderr, "BOATAT rowing %.0f,%.0f heading %.0f\n", b.x, b.z, b.heading * 57.3); for (const OwnHarbour& h : m.harbours) std::fprintf(stderr, "BOATHARB %s %zu, first %s %.0f,%.0f\n", h.key.c_str(), h.boats.size(), geo::boatfleet::nameOf(h.boats[0].kind), h.boats[0].x, h.boats[0].z); for (const auto& t : m.lying) for (const OwnBoat& b : t.second) std::fprintf(stderr, "BOATLIES %s %.0f,%.0f\n", geo::boatfleet::nameOf(b.kind), b.x, b.z); }
  if (LOG && (m.frames % 600) == 60) for (Impl::Path& p : m.paths) for (const rt::Boat& b : p.tr->boats) std::fprintf(stderr, "BOATAT %s %.0f,%.0f\n", b.kind.c_str(), b.x, b.z);   // where every one of them is
  if (LOG && (++m.frames % 120) == 0) for (Impl::Path& p : m.paths) {
    int best = -1; double bd = 1e18;
    for (size_t i = 0; i < p.tr->boats.size(); i++) { const double d = std::hypot(p.tr->boats[i].x - x, p.tr->boats[i].z - z); if (d < bd) { bd = d; best = (int)i; } }
    { int wet = 0, near = 0; for (rt::Boat& b : p.tr->boats) { if (m.waterAt(b.x, b.z)) wet++; if (std::hypot(b.x - x, b.z - z) < range) near++; } std::fprintf(stderr, "BOATLOG %s boats=%zu over-loaded-water=%d within-range=%d\n", p.name.c_str(), p.tr->boats.size(), wet, near); }
    if (best >= 0) std::fprintf(stderr, "BOATLOG %s nearest %s #%d at (%.0f,%.0f) rider (%.0f,%.0f) d=%.0f water=%s tiles=%zu drawn=%d\n", p.name.c_str(), p.tr->boats[(size_t)best].kind.c_str(), best, p.tr->boats[(size_t)best].x, p.tr->boats[(size_t)best].z, x, z, bd, m.waterAt(p.tr->boats[(size_t)best].x, p.tr->boats[(size_t)best].z) ? "yes" : "no", m.water.size(), m.drawn);
  }
  m.updMax = std::max(m.updMax, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
}
std::string BoatFleet::tally() const { if (!I->own) return "box boats"; const OwnBoats& o = *I->own; int n = 0; for (auto& t : I->lying) n += (int)t.second.size(); return "own boats: " + std::to_string(n) + " lying in the loaded tiles; drawn near " + std::to_string(o.count(0)) + ", mid " + std::to_string(o.count(1)) + ", far " + std::to_string(o.count(2)) + [&] { size_t h = 0, w = 0, r = 0; for (auto& q : I->harbours) h += q.boats.size(); for (auto& q : I->waiting) w += q.second.size(); for (auto& l : I->lakes) r += l.boats.size(); return "; harbours " + std::to_string(h) + " in " + std::to_string(I->harbours.size()) + " squares, " + std::to_string(w) + " waiting; rowing " + std::to_string(r); }(); }
int BoatFleet::moving() const { return I->adoptedBoats; }
int BoatFleet::drawnNow() const { return I->drawn; }
int BoatFleet::drawnMax() const { return I->drawnMaxV; }
int BoatFleet::paths() const { return I->built ? (int)I->paths.size() : 0; }
double BoatFleet::updateMsMax() const { return I->updMax; }
double BoatFleet::adoptMsMax() const { return I->adoptMax; }
}  // namespace cityport
