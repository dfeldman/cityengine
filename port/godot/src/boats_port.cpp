// boats_port.cpp — see boats_port.h. Counterparts: render/boats.ts boatsLayer (geo/boats.hpp), render/river-traffic.ts RiverTraffic (geo/river_traffic.hpp).
#include "tune.hpp"
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "boats_port.h"
#include "quality.h"
#include "../../geo/river_traffic.hpp"

#include <chrono>
#include <cstdlib>
#include <map>
#include <thread>

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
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
  if (cd.regionId == "paris") {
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
  } else if (cd.regionId == "san-francisco") { m.lib = geo::boats::sfBoats(); m.haveLib = true; }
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
  geo::boats::Result r = geo::boats::build(&m.lib, m.hand, in);
  if (r.mesh.indices.empty()) return;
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
TUNE(int, BOATS_PER_FRAME, 1);  // tunable: boats whose meshes are uploaded per frame while the fleet is adopted
namespace rt = geo::rivertraffic;

std::vector<WaterRing> waterOf(const geo::TileData& t) {
  std::vector<WaterRing> v;
  for (const geo::TileArea& a : t.areas) if (a.kind == "water" && a.level) v.push_back({a.ring, *a.level});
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
  int total = 0, drawn = 0, drawnMaxV = 0; double updMax = 0; long frames = 0;
  std::string city;
  ~Impl() { if (worker.joinable()) worker.join(); }

  std::optional<double> waterAt(double x, double z) const {
    const auto it = water.find({(int)std::floor(x / TILE), (int)std::floor(z / TILE)});
    if (it == water.end()) return std::nullopt;
    for (const WaterRing& w : it->second) if (geo::boats::inside(w.ring, x, z)) return w.level + 0.03;  // city.ts waterLevelAt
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

BoatFleet::BoatFleet(Node3D* parent, gp::GroundMats* mats, const geo::CityData& cd) : I(new Impl()) {
  Impl& m = *I; m.parent = parent; m.mats = mats; m.TILE = cd.TILE; m.city = cd.city;
  m.on = gq::cfg().boats && gq::cfg().riverTraffic && !envOn("GP_NOBOATS");
  if (!m.on) return;
  m.root = memnew(Node3D); m.root->set_name("river_traffic"); parent->add_child(m.root);
  const int cap = std::getenv("GP_BOATDENSE") ? 100000 : std::max(0, gq::cfg().boatCap);
  struct Spec { std::string name; std::vector<double> pts; std::vector<rt::BoatKind> fleet; };
  std::vector<Spec> specs;
  if (cd.regionId == "paris") {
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
  } else if (cd.regionId == "san-francisco" && cd.proj) {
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
    int left = cap;
    for (Spec& s : specs) {
      if (left <= 0) break;
      auto tr = std::make_unique<rt::Traffic>(s.pts, s.fleet, true, dense);
      if ((int)tr->boats.size() > left) tr->boats.resize((size_t)left);  // mobile: fewer movers (the cap is across all paths)
      left -= (int)tr->boats.size();
      Impl::Path p; p.tr = std::move(tr); p.name = s.name;
      for (rt::Boat& b : p.tr->boats) { p.packed.push_back({gp::pack(b.body, true), gp::pack(b.wake, false)}); b.body = geo::MeshBuilder(); b.wake = geo::MeshBuilder(); }  // (packed here: the main thread only uploads)
      mp->total += (int)p.tr->boats.size();
      mp->paths.push_back(std::move(p));
    }
    mp->built = true;
  });
}
BoatFleet::~BoatFleet() { if (I->worker.joinable()) I->worker.join(); }

void BoatFleet::tileIn(long key, int tx, int tz, std::vector<WaterRing> water) {
  if (!I->on) return;
  I->water[{tx, tz}] = std::move(water); I->keys[key] = {tx, tz};
}
void BoatFleet::tileOut(long key) {
  const auto it = I->keys.find(key);
  if (it == I->keys.end()) return;
  I->water.erase(it->second); I->keys.erase(it);
}

void BoatFleet::update(double dt, double x, double z) {
  Impl& m = *I;
  if (!m.on) return;
  if (!m.built) return;   // (the worker is still filling `paths`)
  if (!m.adopted) { const auto a0 = std::chrono::steady_clock::now(); m.adopt(BOATS_PER_FRAME); m.adoptMax = std::max(m.adoptMax, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a0).count()); }
  if (m.paths.empty()) return;
  const auto t0 = std::chrono::steady_clock::now();
  const double range = gq::cfg().boatRange;
  m.drawn = 0;
  const auto waterAt = [&m](double px, double pz) { return m.waterAt(px, pz); };
  for (Impl::Path& p : m.paths) {
    p.tr->update(std::min(dt, 0.25), x, z, waterAt, p.poses, range);
    for (size_t i = 0; i < p.poses.size() && i < p.nodes.size(); i++) {
      const rt::Pose& s = p.poses[i]; Node3D* n = p.nodes[i];
      if (!s.enabled) { if (n->is_visible()) n->set_visible(false); continue; }
      n->set_transform(Transform3D(Basis::from_euler(Vector3((real_t)s.rx, (real_t)s.ry, (real_t)s.rz)), Vector3((real_t)s.x, (real_t)s.y, (real_t)s.z)));  // Babylon yaw-pitch-roll = Godot YXZ
      if (!n->is_visible()) n->set_visible(true);
      m.drawn++;
    }
  }
  m.drawnMaxV = std::max(m.drawnMaxV, m.drawn);
  static const bool LOG = envOn("GP_BOATLOG");
  if (LOG && (m.frames % 600) == 60) for (Impl::Path& p : m.paths) for (const rt::Boat& b : p.tr->boats) std::fprintf(stderr, "BOATAT %s %.0f,%.0f\n", b.kind.c_str(), b.x, b.z);   // where every one of them is
  if (LOG && (++m.frames % 120) == 0) for (Impl::Path& p : m.paths) {
    int best = -1; double bd = 1e18;
    for (size_t i = 0; i < p.tr->boats.size(); i++) { const double d = std::hypot(p.tr->boats[i].x - x, p.tr->boats[i].z - z); if (d < bd) { bd = d; best = (int)i; } }
    { int wet = 0, near = 0; for (rt::Boat& b : p.tr->boats) { if (m.waterAt(b.x, b.z)) wet++; if (std::hypot(b.x - x, b.z - z) < range) near++; } std::fprintf(stderr, "BOATLOG %s boats=%zu over-loaded-water=%d within-range=%d\n", p.name.c_str(), p.tr->boats.size(), wet, near); }
    if (best >= 0) std::fprintf(stderr, "BOATLOG %s nearest %s #%d at (%.0f,%.0f) rider (%.0f,%.0f) d=%.0f water=%s tiles=%zu drawn=%d\n", p.name.c_str(), p.tr->boats[(size_t)best].kind.c_str(), best, p.tr->boats[(size_t)best].x, p.tr->boats[(size_t)best].z, x, z, bd, m.waterAt(p.tr->boats[(size_t)best].x, p.tr->boats[(size_t)best].z) ? "yes" : "no", m.water.size(), m.drawn);
  }
  m.updMax = std::max(m.updMax, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
}
int BoatFleet::moving() const { return I->adoptedBoats; }
int BoatFleet::drawnNow() const { return I->drawn; }
int BoatFleet::drawnMax() const { return I->drawnMaxV; }
int BoatFleet::paths() const { return I->built ? (int)I->paths.size() : 0; }
double BoatFleet::updateMsMax() const { return I->updMax; }
double BoatFleet::adoptMsMax() const { return I->adoptMax; }
}  // namespace cityport
