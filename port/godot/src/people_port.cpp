// people_port.cpp — see people_port.h
#include "helping.hpp"
#include "tune.hpp"
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "people_port.h"
#include "../../geo/sound_scene.hpp"
#include "baked_people.h"
#include "quality.h"
#include "look_port.h"
#include "tile_rays.h"
#include "../../geo/people.hpp"
#include "../../geo/beach_life.hpp"
#include "../../geo/sim/players.hpp"
#include "../../geo/sim/extra_games.hpp"   // boules, table tennis, skating, baseball: it hooks itself into players.hpp
#include "../../geo/cast_sport.hpp"
#include "cast_port.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <thread>

namespace gpl = geo::people;

namespace gp {
using namespace godot;
namespace bl = geo::beachlife;
struct PeopleTile { gpl::beach::Tile beach; bl::Tile life; std::vector<gpl::busk::Busk> busks; std::vector<geo::PackedCourt> courts; };

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
constexpr double REPICK = 15;       // the people in range are picked again when the rider has moved this far (buskers.ts:72)
TUNE(double, LOG_S, 5); TUNE(double, COURTS_NEAR, 160); TUNE(double, LAG_S, 0.4);   // game.ts:4157 city.courtsNear(at, 160)
}  // namespace

// ================================================================ worker side
struct PeopleBuilder::Impl { const geo::CityData* cd = nullptr; geo::City* city = nullptr; bool on = true, debug = false; std::unique_ptr<bl::Beaches> shore; };
PeopleBuilder::PeopleBuilder() {}
PeopleBuilder::~PeopleBuilder() {}
void PeopleBuilder::init(const geo::CityData& cd, geo::City& city) {
  I.reset(new Impl()); Impl& m = *I; m.cd = &cd; m.city = &city; m.on = !envOn("GP_NOPEOPLE") && !envOn("GP_NOEXTRAS"); m.debug = envOn("GP_PEOPLEDEBUG");
  if (!m.on || !gq::cfg().beachCrowd) return;
  m.shore = bl::beachesOf(geo::beachsurf::indexShore(cd.index), cd.proj ? cd.profile->places<geo::places::CalmBeaches>() : geo::places::CalmBeaches{}, [&](double la, double lo) { return cd.proj->toLocal({la, lo}); });   // game.ts:996 beachShore.length
}
void PeopleBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on) return;
  Impl& m = *I; const geo::TileData* own = m.cd->tileAt(key); if (!own) return;
  const double T = m.cd->TILE, x0 = tx * T, z0 = tz * T; geo::Terrain& terrain = *m.city->terrain; auto t = std::make_shared<PeopleTile>();
  if (m.shore) t->beach = gpl::beach::layerBuild(*own, x0, z0, x0 + T, z0 + T, m.shore->shore, m.shore->zones, [&](double x, double z) { return terrain.rawHeightAt(x, z); }), t->life = bl::build(*own, x0, z0, x0 + T, z0 + T, *m.shore, [&](double x, double z) { return terrain.rawHeightAt(x, z); }), bl::seated(t->life, [&](double x, double z) { return terrain.heightAt(x, z); });
  if (gq::cfg().buskers) {
    std::vector<const geo::PackedEdge*> around;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (dx || dz) if (const geo::TileData* n = m.cd->tileAt(geo::tileKeyStr(tx + dx, tz + dz))) for (const geo::PackedEdge& e : n->edges) around.push_back(&e);
    std::vector<gpl::busk::Busk> all = gpl::busk::layerBuild(*own, around, m.cd->profile->people.buskers, [&](double x, double z) { return terrain.heightAt(x, z); });
    if (!all.empty()) {   // buskers.ts:612 clear: nothing standing where they, their case and their listeners would be (this tile's own parts; the TS rays the whole scene)
      TileRays rays(out.parts, x0, z0, x0 + T, z0 + T);
      for (const auto& b : all) { double p[5][2]; gpl::busk::clearPoints(b, p); rays.prepare(b.x, b.z, 1.2); bool ok = true; for (auto& q : p) { const double g = terrain.heightAt(q[0], q[1]), y = rays.top(q[0], q[1], g - 30, g + 30); ok = ok && !(y > g + gpl::busk::CLEAR_H); } if (ok) t->busks.push_back(b); }
    }
  }
  if (gq::cfg().courtPlayers) { geo::TileData q; q.key = own->key; q.courts = own->courts; if (m.cd->proj) geo::extra_courts::add(q, T, m.cd->profile->places<geo::places::Courts>(), [&](double la, double lo) { return m.cd->proj->toLocal({la, lo}); }); t->courts = std::move(q.courts); }   // (the mapped tables, boules and skate courts: in the drawn tile already, not always in this one)
  {   // nobody and nothing of theirs stands in the air over a hole
    const auto& H = m.city->rules.holes; const auto drop = [&](auto& v) { v.erase(std::remove_if(v.begin(), v.end(), [&](const auto& a) { return H.open(a.x, a.z, a.y); }), v.end()); };
    drop(t->life.people); drop(t->life.props); drop(t->beach.people); drop(t->beach.props); drop(t->busks);
    t->courts.erase(std::remove_if(t->courts.begin(), t->courts.end(), [&](const auto& c) { return H.open(c.x, c.z); }), t->courts.end());
  }
  if (m.debug) {
    if (!t->life.people.empty()) { int n[9] = {}; for (const auto& a : t->life.people) n[a.what]++; const auto& p = t->life.people[t->life.people.size() / 2]; std::fprintf(stderr, "BEACHLIFE %s people=%zu (back %d front %d sit %d knees %d chair %d lounger %d stand %d walk %d ball %d) props=%zu balls=%zu x=%.1f z=%.1f\n", key.c_str(), t->life.people.size(), n[0], n[1], n[2], n[3], n[4], n[5], n[6], n[7], n[8], t->life.props.size(), t->life.balls.size(), p.x, p.z); }
    for (const auto& b : t->busks) std::fprintf(stderr, "BUSK %d x=%.1f y=%.1f z=%.1f yaw=%.2f\n", b.what, b.x, b.y, b.z, b.yaw);
    if (!t->beach.people.empty()) { const auto& p = t->beach.people[t->beach.people.size() / 2]; std::fprintf(stderr, "BEACH %s n=%zu props=%zu x=%.1f y=%.1f z=%.1f yaw=%.2f\n", key.c_str(), t->beach.people.size(), t->beach.props.size(), p.x, p.y, p.z, p.yaw); }
    for (const auto& c : t->courts) std::fprintf(stderr, "COURT %s x=%.1f z=%.1f heading=%.2f len=%.1f\n", c.sport.c_str(), c.x, c.z, c.heading, c.len);
  }
  if (!t->beach.people.empty() || !t->beach.props.empty() || !t->life.people.empty() || !t->life.props.empty() || !t->busks.empty() || !t->courts.empty()) out.people = t;
}

// ================================================================ main side
namespace {
enum Group { BEACH = 0, CABLE, BUSK, NGROUPS };
constexpr int BODIES[NGROUPS] = {gpl::beach::BODIES, gpl::cable::BODIES, gpl::busk::NKINDS};
const char* GROUP_NAME[NGROUPS] = {"beach", "cable", "busk"};

// life.ts:118 ballModel: a metre across, eight round and four up, faceted
geo::MeshBuilder ballModel() {
  geo::MeshBuilder o; const int SEG = 8, RINGS = 4; auto pt = [&](int i, int j) { const double a = ((double)i / SEG) * M_PI * 2, b = ((double)j / RINGS) * M_PI; return geo::V3{std::sin(b) * std::cos(a) * 0.5, std::cos(b) * 0.5, std::sin(b) * std::sin(a) * 0.5}; };
  for (int j = 0; j < RINGS; j++) for (int i = 0; i < SEG; i++) { const geo::V3 q[4] = {pt(i, j + 1), pt(i + 1, j + 1), pt(i + 1, j), pt(i, j)}; geo::V3 c = {0, 0, 0}; for (auto& v : q) for (int k = 0; k < 3; k++) c[(size_t)k] += v[(size_t)k]; const double l = std::hypot(std::hypot(c[0], c[1]), c[2]); for (double& x : c) x /= l; o.quad({q[0], q[1], q[2], q[3]}, c, gpl::busk::QUV, {1, 1, 1}, 1); }
  return o;
}

geo::MeshBuilder roundBall() {   // a metre across, smooth
  geo::MeshBuilder o; const int SEG = 16, RINGS = 10; auto pt = [&](int i, int j) { const double a = ((double)i / SEG) * M_PI * 2, b = ((double)j / RINGS) * M_PI; return geo::V3{std::sin(b) * std::cos(a) * 0.5, std::cos(b) * 0.5, std::sin(b) * std::sin(a) * 0.5}; };
  for (int j = 0; j < RINGS; j++) for (int i = 0; i < SEG; i++) o.quad({{pt(i, j + 1), pt(i + 1, j + 1), pt(i + 1, j), pt(i, j)}}, pt(i, j), {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, {1, 1, 1}, 1); for (size_t i = 0; i < o.positions.size(); i++) o.normals[i] = o.positions[i] * 2; return o;
}

struct Fleet {
  Node3D* node = nullptr; uint64_t rootId = 0; BakedShader sh; std::map<long, std::shared_ptr<PeopleTile>> tiles;
  std::vector<BakedBody> body[NGROUPS]; bool asked[NGROUPS] = {}; int built = 0, failed = 0;
  std::mutex mu; struct Done { int g; cityport::CrowdBody second; Ref<Image> hair; }; std::deque<Done> done; std::set<std::string> hairRead; std::deque<std::pair<int, int>> jobs; std::thread worker; std::atomic<bool> stop{false}, busy{false};
  Fleetlet lifeProp[bl::NPROPS]; bl::Handed handed; bl::Choice choice; int nGuests = 0;
  Fleetlet beachProp[gpl::beach::NPROPS]; bool beachOpen = false, dirty = true;
  Fleetlet held[3][2], ground[3], balls; bool heldOpen[3] = {}, groundOpen = false, ballOpen = false; gpl::busk::Accordion acc; std::vector<gpl::busk::Drawn> near; std::vector<int> nearWhat;
  geo::sim::players::CourtPlayers players; double time = 0, logAt = 0, msMax = 0, msSum = 0; long msN = 0; int nPlayers = 0, maxDrawn[NGROUPS + 1] = {};
  ~Fleet() { join(); }
  void join() { stop = true; if (worker.joinable()) worker.join(); }

  void open(Node3D* root) { rootId = root->get_instance_id(); node = memnew(Node3D); node->set_name("people"); root->add_child(node); sh.open(); for (int g = 0; g < NGROUPS; g++) body[g].resize((size_t)BODIES[g]); }
  void want(int g) {   // bake a group's bodies, once
    if (asked[g]) return; asked[g] = true; { std::lock_guard<std::mutex> l(mu); for (int i = 0; i < BODIES[g]; i++) jobs.push_back({g, i}); if (busy) return; busy = true; }
    if (worker.joinable()) worker.join();
    helping::start(); worker = std::thread([this]() { const helping::End end;
      while (!stop) { std::pair<int, int> j; { std::lock_guard<std::mutex> l(mu); if (jobs.empty()) { busy = false; return; } j = jobs.front(); jobs.pop_front(); }
        cityport::CrowdBody b = j.first == BEACH ? cityport::bakeBeachBody(j.second) : j.first == CABLE ? cityport::bakeCableBody(j.second) : cityport::bakeBuskerBody(j.second);
        b.entKind = j.second; Ref<Image> hr; if (hairRead.insert(b.hairTexture).second) hr = BakedShader::readHair(b.hairTexture); std::lock_guard<std::mutex> l(mu); done.push_back({j.first, std::move(b), hr}); }
    });
  }
  void adopt() {
    Done d; { std::lock_guard<std::mutex> l(mu); if (done.empty()) return; d = std::move(done.front()); done.pop_front(); }
    if (!d.second.ok) { failed++; if (d.hair.is_valid()) sh.addHair(d.second.hairTexture, d.hair); return; }
    sh.addHair(d.second.hairTexture, d.hair); const int g = d.g, i = d.second.entKind; body[g][(size_t)i].adopt(d.second, sh, node, (std::string(GROUP_NAME[g]) + std::to_string(i)).c_str()); built++; dirty = true;
    if (g == BUSK && i < 3) {   // buskers.ts:423 the instrument at the body's own hands: the part that takes the busker's colour, and the rest
      auto V = [](const double* p) { return gpl::Vector3(p[0], p[1], p[2]); }; const gpl::busk::Grip gr{V(d.second.entHandR), V(d.second.entHandL), V(d.second.entHead), V(d.second.entHips), V(d.second.entHub)};
      if (i == gpl::busk::ACCORDION) acc = gpl::busk::accordionMesh(gr); const geo::MeshBuilder m = i == gpl::busk::GUITAR ? gpl::busk::guitarMesh(gr) : i == gpl::busk::TRUMPET ? gpl::busk::trumpetMesh(gr) : acc.mesh;
      for (int k = 0; k < 2; k++) if (i != gpl::busk::TRUMPET || k == 0) held[i][k].open(node, propArrayMesh(m, sh.props, k), false, k ? "busk.tinted" : "busk.fixed");
      heldOpen[i] = true;
    }
  }

  void beach(double x, double z) {   // beach-crowd.ts:277: the buffers are laid out again only when the people in range change
    const double R = gq::cfg().beachCrowdRange; for (auto& b : body[BEACH]) b.f.used = 0; for (auto& p : beachProp) p.used = 0; for (auto& p : lifeProp) p.used = 0; handed.clear();
    if (dressedBeach()) {      // the dressed ones, with their umbrellas and chairs (geo/beach_life.hpp)
      const auto& C = *cityport::CastFleet::now()->cast(); for (const auto& kv : tiles) bl::hand(C, kv.second->life, x, z, R, choice.share, handed);
      { for (const auto* pp : handed.props) { const auto& p = *pp; float* d = lifeProp[p.prop].add(); const double at[3] = {p.x, p.y, p.z}; for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) d[r * 4 + c] = (float)p.col[(size_t)c][(size_t)r]; d[r * 4 + 3] = (float)at[r]; } tintProp(d, {1, 1, 1}); } }
      for (auto& b : body[BEACH]) if (b.ok) b.f.flush(); for (auto& p : beachProp) p.flush(); for (int i = 0; i < bl::NPROPS; i++) if (i != bl::BALLP && i != bl::BALLP + 1) lifeProp[i].flush(); return; }
    for (auto& p : lifeProp) p.flush();
    for (const auto& kv : tiles) { for (const auto& p : kv.second->beach.people) if (std::hypot(p.x - x, p.z - z) < R) { BakedBody& b = body[BEACH][(size_t)p.variant]; if (b.ok && !cityport::CastRiders::now()) b.put(p); }
      for (const auto& p : kv.second->beach.props) if (std::hypot(p.x - x, p.z - z) < R) { float* d = beachProp[p.prop].add(); const double at[3] = {p.x, p.y, p.z}; for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) d[r * 4 + c] = (float)p.col[(size_t)c][(size_t)r]; d[r * 4 + 3] = (float)at[r]; } tintProp(d, {1, 1, 1}); } }
    for (auto& b : body[BEACH]) if (b.ok) b.f.flush(); for (auto& p : beachProp) p.flush();
  }
  static bool dressedBeach() { if (!cityport::CastRiders::now() || !cityport::CastFleet::now()) return false; const auto* C = cityport::CastFleet::now()->cast(); return C && C->town < (int)C->people.size(); }
  void beachLife(double x, double z) {
    const double R = gq::cfg().beachCrowdRange; const auto& C = *cityport::CastFleet::now()->cast(); auto* riders = cityport::CastRiders::now(); using namespace geo::cast; nGuests = 0;
    for (const auto& g : handed.guests) { const bl::Actor& a = *g.a; if (a.what != bl::WALK && std::hypot(a.x - x, a.z - z) > R) continue; const Person& P = C.people[(size_t)g.person];
      if (a.what < bl::CHAIR) { const int v = (P.male > .5f ? 0 : gpl::beach::BODIES / 8 * 4) + a.what; BakedBody& b = body[BEACH][(size_t)(v % gpl::beach::BODIES)]; if (!b.ok) continue; gpl::PersonAt p; p.x = a.x; p.y = a.y; p.z = a.z; p.yaw = a.yaw; p.variant = v; p.phase = unit(a.id, 4) * gpl::BAKE_FRAMES; b.act(p, time, HANDS | FEET | HIPS_AT, "beach", .25f, g.person, &g.dress); nGuests++; continue; }
      const bl::Placing o = bl::pose(C, P, a, time); if (std::hypot(o.x - x, o.z - z) > R) continue; float size, head; bl::shapeOf(P, a, size, head); riders->posed(17, g.person, o.f, g.dress, o.x, o.y, o.z, o.yaw, a.id, size, head); nGuests++; }
    for (int k = 0; k < 2; k++) lifeProp[bl::BALLP + k].used = 0; for (const auto* b : handed.balls) { double p[3]; bl::ballPlace(*b, time, p); float* d = lifeProp[bl::BALLP + b->look].add(); yawAt(d, p[0], p[1], p[2], time * 1.7 + unit(b->id, 8) * 6); tintProp(d, {1, 1, 1}); } for (int k = 0; k < 2; k++) lifeProp[bl::BALLP + k].flush();
  }
  bool beachDressed = false;
  void beachPeople(double x, double z) {   // people: the dressed ones breathe and look about, so they are posed every frame
    const bool on = cityport::CastRiders::now(); if (on != beachDressed) { beachDressed = on; dirty = true; } if (!on) return; if (dressedBeach()) { if (!dirty) beachLife(x, z); return; } const double R = gq::cfg().beachCrowdRange; using namespace geo::cast;
    for (const auto& kv : tiles) for (const auto& p : kv.second->beach.people) if (std::hypot(p.x - x, p.z - z) < R) { BakedBody& b = body[BEACH][(size_t)p.variant]; if (b.ok) b.act(p, time, HANDS | FEET | HIPS_AT, p.variant % 4 == 1 ? "beach" : "beach, no dress"); /* dresses only on those who lie on their front */ }
  }
  void pickBuskers(double x, double z, const HeightAt& h) {   // buskers.ts:641 in hash order, so the spacing keeps the same ones whichever tiles they came from
    std::vector<const gpl::busk::Busk*> all, kept; const double R = gq::cfg().buskerRange; for (const auto& kv : tiles) for (const auto& b : kv.second->busks) if (std::hypot(b.x - x, b.z - z) < R) all.push_back(&b);
    std::stable_sort(all.begin(), all.end(), [](auto* a, auto* b) { return a->h < b->h; }); near.clear(); nearWhat.clear();
    for (auto* b : all) { bool ok = true; for (auto* o : kept) ok = ok && std::hypot(o->x - b->x, o->z - b->z) >= gpl::busk::SPACING; if (ok) { kept.push_back(b); near.push_back(gpl::busk::layout(*b, h)); nearWhat.push_back(b->what); } }
  }
  void buskers() {   // buskers.ts:655
    if (!groundOpen) { if (near.empty()) return; for (int k = 0; k < 3; k++) ground[k].open(node, propArrayMesh(gpl::busk::groundMesh(k), sh.props), false, "busk.ground"); groundOpen = true; }
    for (auto& b : body[BUSK]) b.f.used = 0; for (auto& p : ground) p.used = 0; for (auto& h : held) for (auto& p : h) p.used = 0;
    for (size_t i = 0; i < near.size(); i++) {
      const int w = nearWhat[i]; BakedBody& b = body[BUSK][(size_t)w]; if (!b.ok) continue; const auto& d = near[i]; { using namespace geo::cast; if (!b.act(d.who, time, HANDS | FEET, "act", .55f)) b.put(d.who); } const auto& q = d.who;
      for (int k = 0; k < 2; k++) if (heldOpen[w] && held[w][k].node) { float* o = held[w][k].add(); if (w == gpl::busk::ACCORDION) { const double c = std::cos(q.yaw), s = std::sin(q.yaw), ax = acc.centre.x, az = acc.centre.z; yawAt(o, q.x + ax * c + az * s, q.y + b.lift + acc.centre.y, q.z - ax * s + az * c, q.yaw, gpl::busk::bellows(acc.width, q.phase, time, b.fps)); } else yawAt(o, q.x, q.y + b.lift, q.z, q.yaw); tintProp(o, k ? d.held : gpl::busk::ONE); }
      float* o = ground[w].add(); yawAt(o, d.ground.x, d.ground.y, d.ground.z, d.ground.yaw); tintProp(o, gpl::busk::ONE); if (body[BUSK][gpl::busk::CROWD].ok) for (const auto& p : d.crowd) { BakedBody& c = body[BUSK][gpl::busk::CROWD]; if (!c.act(p, time, geo::cast::LOOKS, "any")) c.put(p); }
    }
    for (auto& b : body[BUSK]) if (b.ok) b.f.flush(); for (auto& p : ground) p.flush(); for (auto& h : held) for (auto& p : h) if (p.node) p.flush();
  }
  void cable(double x, double z, const std::vector<CableCar>& cars) {   // cable-riders.ts:138
    const double R = gq::cfg().cableRiderRange; for (auto& b : body[CABLE]) b.f.used = 0;
    for (const CableCar& c : cars) { if (c.kind != gpl::cable::CABLE || std::hypot(c.x - x, c.z - z) > R) continue; want(CABLE); gpl::cable::riders(c.x, c.y, c.z, c.heading, c.pitch, c.len, c.seed, [&](const gpl::PersonAt& p) { using namespace geo::cast; BakedBody& b = body[CABLE][(size_t)p.variant]; const bool sits = p.variant & 1; if (b.ok && !b.act(p, time, (sits ? HIPS_AT | FEET : 0) | LOOKS, sits ? "sit" : "any")) b.put(p); }); }
    for (auto& b : body[CABLE]) if (b.ok) b.f.flush();
  }

  void tick(double dt, double x, double z, const std::vector<CableCar>& cars, const HeightAt& h) {
    const double t0 = nowMs(); time += dt; adopt();
    if (choice.stale(x, z, dressedBeach(), bl::stay(lk::state().NIGHT, lk::state().POUR), REPICK)) dirty = true;
    if (dirty) {
      dirty = false; bool any = false; for (const auto& kv : tiles) any = any || !kv.second->beach.props.empty() || !kv.second->life.people.empty();
      if (any && !beachOpen) { beachOpen = true; want(BEACH); for (int i = 0; i < gpl::beach::NPROPS; i++) beachProp[i].open(node, propArrayMesh(gpl::beach::propMesh(i), sh.props), false, "beach.prop"); for (int i = 0; i < bl::NPROPS; i++) { lifeProp[i].open(node, propArrayMesh(bl::propMesh(i), sh.props), false, "beach.life"); lifeProp[i].node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_ON); } }
      if (beachOpen) beach(x, z);
      pickBuskers(x, z, h); if (!near.empty()) want(BUSK);
    }
    if (beachOpen) beachPeople(x, z); buskers(); if (gq::cfg().cableRiders) cable(x, z, cars);
    for (auto& g : body) for (auto& b : g) if (b.ok && b.f.used) b.mat->set_shader_parameter("crowd_time", (float)time);
    int n[NGROUPS] = {}; long tris = 0; for (int g = 0; g < NGROUPS; g++) { for (auto& b : body[g]) { n[g] += b.f.used; tris += b.f.used * b.f.tris; } maxDrawn[g] = std::max(maxDrawn[g], n[g]); } maxDrawn[NGROUPS] = std::max(maxDrawn[NGROUPS], nPlayers);
    if (auto* sp = shotSpots()) for (int g = 0; g < NGROUPS; g++) { auto& v = (*sp)[GROUP_NAME[g]]; v.clear(); if (g == BUSK) { for (const auto& d : this->near) v.push_back({d.who.x, d.who.y, d.who.z, d.who.yaw}); continue; } for (auto& b : body[g]) for (int k = 0; k < b.f.used; k++) { const float* q = b.f.buf.ptr() + (int64_t)k * b.f.stride; v.push_back({q[3], q[7] - b.lift, q[11], std::atan2(q[2], q[10])}); } }
    const double ms = nowMs() - t0; msMax = std::max(msMax, ms); msSum += ms; msN++;
    if (time - logAt >= LOG_S && gq::rideLog()) { logAt = time; std::fprintf(stderr, "RIDE-PEOPLE bodies=%d failed=%d beach=%d cable=%d busk=%d players=%d tris=%ld max=%d,%d,%d,%d ms_max=%.3f ms_avg=%.3f\n", built, failed, n[BEACH], n[CABLE], n[BUSK], nPlayers, tris, maxDrawn[0], maxDrawn[1], maxDrawn[2], maxDrawn[3], msMax, msSum / (double)msN); }
  }
  // ---- the sports courts: the crowd's body for the feet, geo/cast_sport.hpp for the arms, a racket in the hand
  Fleetlet rackets, frames; bool racketOpen = false; std::map<int, geo::cast::Hands> hands;
  static void beam(geo::MeshBuilder& o, geo::V3 a, geo::V3 b, double r) { const double d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); const double u[3] = {0, 0, 1}, v[3] = {d[1] / l, -d[0] / l, 0};      // (rackets lie in the plane z = 0)
    auto at = [&](const geo::V3& c, double p, double q) { return geo::V3{c[0] + v[0] * p + u[0] * q, c[1] + v[1] * p, c[2] + u[2] * q}; }; const double e[4][2] = {{-r, -r}, {r, -r}, {r, r}, {-r, r}}; for (int k = 0; k < 4; k++) { const auto &g = e[k], &h = e[(k + 1) % 4]; const double np = (g[0] + h[0]) / (2 * r), nq = (g[1] + h[1]) / (2 * r); o.quad({{at(a, g[0], g[1]), at(b, g[0], g[1]), at(b, h[0], h[1]), at(a, h[0], h[1])}}, {v[0] * np, v[1] * np, nq}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, {1, 1, 1}, 1); } }
  static geo::MeshBuilder racketMesh(bool strings) {      // hand at the origin, along +y, the face to +z
    geo::MeshBuilder o; const double cy = 0.50, a = 0.128, b = 0.168; const int N = 16; auto rim = [&](int i) { const double t = (double)i / N * 2 * M_PI; return geo::V3{std::sin(t) * a, cy - std::cos(t) * b, 0}; };
    if (!strings) { beam(o, {0, -0.12, 0}, {0, 0.17, 0}, 0.015); beam(o, {0, 0.17, 0}, rim(1), 0.008); beam(o, {0, 0.17, 0}, rim(N - 1), 0.008); for (int i = 0; i < N; i++) beam(o, rim(i), rim(i + 1), 0.010); return o; }
    for (int i = -3; i <= 3; i++) { const double q = i / 4.0, w = std::sqrt(1 - q * q); beam(o, {q * a, cy - w * b, 0}, {q * a, cy + w * b, 0}, 0.0016); beam(o, {-w * a, cy + q * b, 0}, {w * a, cy + q * b, 0}, 0.0016); } return o; }
  bool athlete(const geo::sim::Walker& w, geo::sim::players::Do d, double dt, const HeightAt& h) {
    using namespace geo::cast; auto* F = cityport::CastFleet::now(); if (!F) return false; const double g = h(w.at.x, w.at.z); const geo::sim::Stroller* s = F->walk(w, g, [&h](double a, double b) { return h(a, b); }); if (!s) return F->away(w.at.x, w.at.z) > gq::cfg().crowdRange + 5; const Person& P = F->cast()->people[(size_t)s->person];
    const float c = std::cos(s->yaw), q = std::sin(s->yaw), k = s->size;
    // the body follows its place in the game with a lag: what it holds is where the body is, what it is about to hit or catch comes to it
    geo::sim::players::Ball* b = d.ball >= 0 && (size_t)d.ball < players.shown.size() ? &players.shown[(size_t)d.ball] : nullptr; if (b && d.held()) { b->x = d.x = s->x + q * d.hz + c * d.hx; b->z = d.z = s->z + c * d.hz - q * d.hx; }
    else if (d.what && std::fabs(d.tau) < 1) { const double lx = s->x - w.at.x, lz = s->z - w.at.z, u = std::clamp(1.3 - std::fabs(d.tau) / LAG_S, 0., 1.); if (std::hypot(lx, lz) < 1.5) { d.x += lx; d.z += lz; if (b) { b->x += lx * u; b->z += lz * u; } } }
    const double dx = d.x - s->x, dz = d.z - s->z; const Vec ball{(float)(dx * c - dz * q) / (k * P.scale), (float)d.y / (k * P.scale), (float)(dx * q + dz * c) / (k * P.scale)}; Racket R; const Figure f = sport(P, s->pose, d, ball, (float)dt, hands[w.id], R);
    Dress dr = s->dress; bool top = false; const uint32_t cols[2] = {d.kit ? d.kit : (uint32_t)std::strtol(w.look.top.c_str() + 1, nullptr, 16), (uint32_t)std::strtol(w.look.bottom.c_str() + 1, nullptr, 16)}; for (int e = 0; e < SLOTS; e++) { const int t = (int)P.wear[e].type; if (t == W_NONE || t == W_SHOES || t == W_HAT) continue; const uint32_t col = cols[top ? 1 : 0]; top = true; for (int a = 0; a < 3; a++) dr.dye[e][a] = std::clamp((float)std::pow((col >> (16 - 8 * a) & 255) / 255., 2.2), .006f, .8f); }
    const double at[3] = {s->x, s->y, s->z}; const float B[9] = {c * k, 0, q * k, 0, k, 0, -q * k, 0, c * k}; F->figure(s->person, f, dr, at, B, unit((uint32_t)w.id, 5), s->head, 0);
    if (R.on && F->away(s->x, s->z) < 60) { const Vec X = cross(R.along, R.face); const float rs = d.small ? .52f : 1.f; auto put = [&](Fleetlet& fl, std::array<double, 3> col) { float* o = fl.add(); const Vec ax[3] = {X, R.along, R.face}; for (int j = 0; j < 3; j++) { const float kr = k * rs * (d.small && j == 1 ? .62f : 1.f); o[j] = (ax[j].x * c + ax[j].z * q) * kr; o[4 + j] = ax[j].y * kr; o[8 + j] = (-ax[j].x * q + ax[j].z * c) * kr; } o[3] = (float)(s->x + (R.at.x * c + R.at.z * q) * k); o[7] = (float)(s->y + R.at.y * k); o[11] = (float)(s->z + (-R.at.x * q + R.at.z * c) * k); tintProp(o, col); };
      static const std::array<double, 3> COL[5] = {{0.08, 0.08, 0.09}, {0.75, 0.12, 0.08}, {0.10, 0.25, 0.60}, {0.85, 0.75, 0.10}, {0.85, 0.85, 0.86}}; put(frames, COL[(size_t)(unit((uint32_t)w.id, 8) * 4.99f)]); put(rackets, {0.86, 0.86, 0.80}); }
    return true; }
  void courts(double dt, double x, double z, const std::function<void(const geo::sim::Walker&)>& draw, const HeightAt& h) {
    std::vector<geo::PackedCourt> cs; std::set<std::pair<long, long>> seen; for (const auto& kv : tiles) for (const auto& c : kv.second->courts) if (std::fabs(c.x - x) < COURTS_NEAR && std::fabs(c.z - z) < COURTS_NEAR && seen.insert({std::lround(c.x * 10), std::lround(c.z * 10)}).second) cs.push_back(c);
    const auto ws = players.update(dt, {x, z}, cs); nPlayers = (int)ws.size(); if (!racketOpen && !players.balls.empty()) { racketOpen = true; frames.open(node, propArrayMesh(racketMesh(false), sh.props), false, "court.rackets"); rackets.open(node, propArrayMesh(racketMesh(true), sh.props), false, "court.strings"); }
    if (racketOpen) frames.used = rackets.used = 0; for (size_t i = 0; i < ws.size(); i++) { const geo::sim::players::Do& d = players.acts[i]; if (ws[i]->skate || !racketOpen || !cityport::CastFleet::now() || !athlete(*ws[i], d, dt, h)) draw(*ws[i]); } if (racketOpen) { frames.flush(); rackets.flush(); } if (hands.size() > 400) hands.clear();
    if (auto* sp = shotSpots()) { auto& v = (*sp)["player"]; v.clear(); for (const auto* w : ws) v.push_back({w->at.x, h(w->at.x, w->at.z), w->at.z, w->heading}); }
    if (players.shown.empty() && !ballOpen) return; if (!ballOpen) { ballOpen = true; balls.open(node, propArrayMesh(roundBall(), sh.props), false, "court.balls"); }
    balls.used = 0; for (const auto& b : players.shown) { float* d = balls.add(); yawAt(d, b.x, h(b.x, b.z) + b.y, b.z, 0); d[0] = d[5] = d[10] = (float)b.d; if (b.along != 1) { const double cy = std::cos(b.yaw), sy = std::sin(b.yaw), ct = std::cos(b.tip), st = std::sin(b.tip), n = b.d * .92, m = b.d * b.along; const double X[3] = {cy, 0, -sy}, Z[3] = {sy * ct, st, cy * ct}, Y[3] = {-sy * st, ct, -cy * st}; for (int r = 0; r < 3; r++) { d[r * 4] = (float)(X[r] * n); d[r * 4 + 1] = (float)(Y[r] * n); d[r * 4 + 2] = (float)(Z[r] * m); } } tintProp(d, b.colour); } balls.flush();
  }
};

Fleet* g_fleet = nullptr;   // replaced when the ride's root changes, never destroyed (as entertainers_port.cpp's)
Fleet* fleetFor(Node3D* root) {
  if (g_fleet && g_fleet->rootId != (uint64_t)root->get_instance_id()) { g_fleet->join(); g_fleet = nullptr; }
  if (!g_fleet) { g_fleet = new Fleet(); g_fleet->open(root); }
  return g_fleet;
}
bool off() { static const bool o = envOn("GP_NOPEOPLE") || envOn("GP_NOEXTRAS"); return o; }
}  // namespace

void peopleSetTile(Node3D* root, long key, const std::shared_ptr<PeopleTile>& t) { static const bool sayBusks = std::getenv("GP_BUSKLOG") != nullptr; if (sayBusks && t) for (const auto& b : t->busks) std::printf("BUSK %d %.0f,%.0f\n", b.what, b.x, b.z); if (!root || off()) return; Fleet* f = fleetFor(root); f->handed.clear(); f->dirty = true; if (t) f->tiles[key] = t; else f->tiles.erase(key); }
void busksNear(Node3D* root, double x, double z, double r, std::vector<snd::Mover>& out) { if (!root || off()) return; Fleet* f = fleetFor(root); for (const auto& t : f->tiles) if (t.second) for (const auto& b : t.second->busks) if (std::hypot(b.x - x, b.z - z) < r) out.push_back({(uint64_t)(int64_t)std::llround(b.x * 1000 + b.z * 7) & 0xffffffffffull, b.x, b.y, b.z, b.yaw, 0, b.what, true}); }
void peopleDropTile(Node3D* root, long key) { if (!root || !g_fleet || g_fleet->rootId != (uint64_t)root->get_instance_id()) return; if (g_fleet->tiles.erase(key)) { g_fleet->dirty = true; g_fleet->handed.clear(); } }
void peopleTick(Node3D* root, double dt, double x, double z, const std::vector<CableCar>& cars, const HeightAt& h) { if (root && !off()) fleetFor(root)->tick(dt, x, z, cars, h); }
void courtPlayersTick(Node3D* root, double dt, double x, double z, const std::function<void(const geo::sim::Walker&)>& draw, const HeightAt& h) { geo::sim::players::GUARDIANS = true; if (root && !off() && gq::cfg().courtPlayers) fleetFor(root)->courts(dt, x, z, draw, h); }
}  // namespace gp
