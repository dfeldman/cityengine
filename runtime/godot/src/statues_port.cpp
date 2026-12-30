// statues_port.cpp — see statues_port.h. Counterparts: render/statues.ts (Statues), render/vases.ts (Vases), render/paris/roundabout-monuments.ts; geo/statues.hpp, geo/vases.hpp.
#include "helping.hpp"
#include "datafs_godot.h"
#include "ground_port.h"  // first: the geo headers behind it (see layers_port.cpp)
#include "statues_port.h"
#include "quality.h"
#include "foliage_lit.h"
#include "statue_lit.h"
#include "../../geo/statues.hpp"
#include "../../geo/landmarks/rich_switch.hpp"
#include "tune.hpp"
#include "mem_cap.hpp"
#include "../../geo/vases.hpp"
#include "../../geo/bridge_masks.hpp"
#include "../../geo/places/roundabouts.hpp"

#include <godot_cpp/classes/gltf_document.hpp>
#include <godot_cpp/classes/gltf_state.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/core/class_db.hpp>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <mutex>
#include "../../geo/boat_fleet.hpp"
#include "places/moored_ships.hpp"

namespace gp {
TUNE(double, SHIP_RANGE, 2500);   // metres: a ship's model is drawn to there
TUNE(bool, SC_PHOTO_RIDERS, true);   // false together with paris_rich_1.RICH
static bool scRider(const std::string& id) { return id == "statue-equestre-de-jeanne-d-arc-lefebvre" || id == "statue-equestre-de-louis-ix"; }
using namespace godot;
namespace gs = geo::statues;

namespace {
bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
std::string readAll(const std::string& p) { try { return geo::cityReadFile(p); } catch (...) { return ""; } }
double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
std::string kitRoot() { const char* k = std::getenv("ASSETKIT_DIR"); return k && *k ? k : "/Users/dfeldman/assetkit"; }
}

/** what the builder works out once and the pool shares (read-only after init) */
struct StatuesShared {
  bool on = false, vasesOn = false;
  std::string repo, kit;
  gs::ModelIndex models;
  std::vector<gs::Entry> entries;
  std::vector<std::optional<gs::Placement>> at;   // an entry with its own lat/lon (statues.ts:362 `s.at`); the attached ones have none
  std::vector<double> ground;
  std::set<std::string> replaced;   // landmarks whose simple stand-in is not built: the real model stands there (the manifest's `replaces`)
  // per tile: the entries with a pedestal, the roundabout monuments (centre x, z, ground y, ring r, kind)
  std::map<std::pair<int, int>, std::vector<size_t>> pedestalTiles;
  struct RB { double x, z, y, r; int kind; };
  std::map<std::pair<int, int>, std::vector<RB>> rbTiles;
  // vases (Versailles): the entries inside the city's box, and the terrain under each (sampled at init: the terrain's cache is not thread-safe)
  std::vector<geo::vases::Entry> vaseEntries;
  geo::LatLon origin{0, 0};
  std::optional<geo::vases::Box> box;
  std::map<std::pair<double, double>, double> vaseHeights;
  // statues.ts:430 attached statues: by host landmark name -> entry indices; a placed host fills `attPending`, the pool moves it into `at` (main thread)
  geo::Terrain* terrain = nullptr;
  std::map<std::string, std::vector<size_t>> byHost;
  std::shared_ptr<const std::set<size_t>> only;   // (studio) none but these; under attMu
  std::mutex attMu; std::map<size_t, gs::Placement> attPending; std::atomic<long> nAttached{0}, nAttachedPlaced{0};
};

// ---------------------------------------------------------------------------------------------------------------------------------------------------
struct StatuesBuilder::Impl {
  const geo::CityData* cd = nullptr; geo::City* city = nullptr; double TILE = 200; bool on = false, debug = false;
  std::shared_ptr<StatuesShared> sh;
  std::atomic<long> nPed{0}, nMon{0}, nTris{0};
};

StatuesBuilder::StatuesBuilder() {}
StatuesBuilder::~StatuesBuilder() {}
std::shared_ptr<StatuesShared> StatuesBuilder::shared() const { return I && I->on ? I->sh : nullptr; }
long StatuesBuilder::pedestals() const { return I ? I->nPed.load() : 0; }
long StatuesBuilder::monuments() const { return I ? I->nMon.load() : 0; }
long StatuesBuilder::entries() const { return I && I->sh ? (long)I->sh->entries.size() : 0; }
long StatuesBuilder::placed() const { long n = 0; if (I && I->sh) for (const auto& a : I->sh->at) n += a.has_value(); return n; }
long StatuesBuilder::attached() const { return I && I->sh ? I->sh->nAttached.load() : 0; }
long StatuesBuilder::attachedPlaced() const { if (!I || !I->sh) return 0; std::lock_guard<std::mutex> g(I->sh->attMu); return I->sh->nAttachedPlaced.load() + (long)I->sh->attPending.size(); }  // (placed by the pool + resolved and waiting for its next tick)
std::vector<StatueName> StatuesBuilder::names() const { std::vector<StatueName> v; if (I && I->on) for (const auto& e : I->sh->entries) v.push_back({e.id, e.name, e.attach && !(e.lat && e.lon) ? e.attach->to : std::string(), e.height ? *e.height : 3.0, e.lodRanges}); return v; }
std::optional<StatueSpot> StatuesBuilder::placeOf(size_t i) const { if (!I || !I->on || i >= I->sh->at.size()) return std::nullopt; StatuesShared& S = *I->sh; std::lock_guard<std::mutex> g(S.attMu); const auto p = S.attPending.find(i); if (p != S.attPending.end()) return StatueSpot{p->second.x, p->second.y, p->second.z, p->second.y}; if (!S.at[i]) return std::nullopt; return StatueSpot{S.at[i]->x, S.at[i]->y, S.at[i]->z, S.ground[i]}; }
void StatuesBuilder::only(std::shared_ptr<const std::set<size_t>> which) { if (!I || !I->on) return; std::lock_guard<std::mutex> g(I->sh->attMu); I->sh->only = std::move(which); }
bool StatuesBuilder::replaces(const std::string& name) const { return I && I->on && I->sh && I->sh->replaced.count(name); }
bool StatuesBuilder::hosts(const std::string& name) const { return I && I->on && I->sh && I->sh->byHost.count(name) != 0; }
void StatuesBuilder::host(const std::string& name, double x, double y, double z, double rotation) {
  if (!I || !I->on || !I->sh) return;
  StatuesShared& S = *I->sh;
  const auto it = S.byHost.find(name);
  if (it == S.byHost.end()) return;
  gs::Host h; h.x = x; h.z = z; h.rotation = rotation; h.y = y;
  const auto hAt = [&S](double px, double pz) { return S.terrain->heightAt(px, pz); };
  if (const char* pf = std::getenv("GP_STATUE_PRINT")) { std::ofstream o(std::string(pf) + ".hosts", std::ios::app); for (size_t i : it->second) { const gs::Placement p = gs::attachPlace(S.entries[i], h, hAt); o << i << '\t' << S.entries[i].id << '\t' << p.x << '\t' << p.z << '\t' << p.y << '\t' << name << '\t' << hAt(p.x, p.z) << std::endl; } }
  std::lock_guard<std::mutex> g(S.attMu);
  for (size_t i : it->second) { gs::Placement p = gs::attachPlace(S.entries[i], h, hAt); if (scRider(S.entries[i].id)) p.y += geo::rich1::scLift(hAt(h.x + geo::rich1::SC_LIFT_AT * std::sin(h.rotation), h.z + geo::rich1::SC_LIFT_AT * std::cos(h.rotation)) - y); S.attPending[i] = p; }  // statues.ts:430-443
}

void StatuesBuilder::init(const geo::CityData& cd, geo::City& city, const std::string& root) {
  I.reset(new Impl()); Impl& m = *I;
  m.cd = &cd; m.city = &city; m.TILE = cd.TILE; m.debug = envOn("GP_DEBUG");
  m.on = gq::cfg().statues && !envOn("GP_NOSTATUES");
  if (!m.on) return;
  m.sh.reset(new StatuesShared()); StatuesShared& S = *m.sh;
  S.repo = root; S.kit = kitRoot(); S.on = true;
  const geo::Projection proj(geo::LatLon{cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n});
  S.origin = {cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n};
  std::optional<double> sea; if (cd.index["datumMsl"].type == geo::Json::Num) sea = -cd.index["datumMsl"].n;  // adapt.ts:32 sea = -datumMsl
  std::vector<std::string> folders; try { const geo::Json list = geo::Json::parse(readAll(root + "/runtime/assets/statue-models.json")); for (const geo::Json& f : list["folders"].a) folders.push_back(f.s); } catch (const std::exception& e) { std::fprintf(stderr, "[statues] no list of models: %s\n", e.what()); }
  for (const std::string& r : folders) {
    const std::string t = readAll(root + "/runtime/assets/statue-models-" + r + ".json");
    if (!t.empty()) { try { gs::readModelIndex(geo::Json::parse(t), S.models); } catch (const std::exception& e) { std::fprintf(stderr, "[statues] model index %s: %s\n", r.c_str(), e.what()); } }
  }
  // statues.ts:699 statueManifest: <city>-statues.json, else <region>-statues.json, each with its -img2glb.json after it
  auto readList = [&](const std::string& f, std::vector<gs::Entry>& out) {
    const std::string t = readAll(root + "/public/landmarks/" + f);
    const size_t p = t.find_first_not_of(" \t\r\n");
    if (p == std::string::npos || t[p] != '[') return false;
    try { for (const geo::Json& j : geo::Json::parse(t).a) out.push_back(gs::parseEntry(j)); } catch (const std::exception& e) { std::fprintf(stderr, "[statues] %s: %s\n", f.c_str(), e.what()); return false; }
    return true;
  };
  for (const std::string& name : {cd.city, cd.profile->id}) {
    std::vector<gs::Entry> own;
    if (readList(name + "-statues.json", own)) { S.entries = std::move(own); readList(name + "-statues-img2glb.json", S.entries); if (!envOn("GP_NOGENSTAT")) readList(name + "-statues-generic.json", S.entries); break; }
  }
  // the Sacré-Cœur's two riders stand on the piers of its porch (attached to it in the list); where a model cannot be drawn, the church's own plain riders do instead (geo/landmarks/paris_rich_1.hpp)
  { bool all = SC_PHOTO_RIDERS && gq::cfg().statueRange >= 100; int found = 0;
    for (const gs::Entry& e : S.entries) if (scRider(e.id)) { found++; const auto mi = S.models.find(e.asset); const std::string f = mi == S.models.end() ? "" : S.kit + "/" + mi->second.path; const size_t br = f.find("{lod}"); all = all && br != std::string::npos && geo::datafs::exists(f.substr(0, br) + "0" + f.substr(br + 5)); }
    all = all && found == 2; geo::rich1::PHOTO_RIDERS = all;
    if (!all) S.entries.erase(std::remove_if(S.entries.begin(), S.entries.end(), [](const gs::Entry& e) { return scRider(e.id); }), S.entries.end()); }
  // statues.ts:247 `replaces`: the procedural stand-in and the model never both. The TS hides the stand-in while the model is in; here the landmark is not built at all where the
  // model can be drawn, and the ships are seen from farther (nothing stands in for them); with a short statue range (a phone) or no file, the stand-in stays and the entry goes
  for (size_t i = 0; i < S.entries.size();) {
    gs::Entry& e = S.entries[i]; if (e.replaces.empty()) { i++; continue; }
    // the ships made from pictures are out (blurred, one with a whale's tail): the fleet draws them (geo/boat_fleet3.hpp); the Taj Mahal houseboat, and all of them where there are no own boats, are the landmark builders'
    if (e.float_) { bool ours = false; for (const auto& s : cd.profile->places<geo::places::MooredShips>().ships) ours |= e.asset == s.model; if (ours && gq::cfg().boats && !std::getenv("GP_NOBOATS") && !std::getenv("GP_BOXBOATS")) S.replaced.insert(e.replaces); S.entries.erase(S.entries.begin() + (long)i); continue; }
    const auto mi = S.models.find(e.asset); const std::string f = mi == S.models.end() || mi->second.path.empty() ? "" : S.kit + "/" + mi->second.path; const size_t br = f.find("{lod}");
    if (gq::cfg().statueRange >= 250 && br != std::string::npos && geo::datafs::exists(f.substr(0, br) + "0" + f.substr(br + 5))) { S.replaced.insert(e.replaces); if (e.float_ && !e.lodRanges.empty()) e.lodRanges.back() = std::max(e.lodRanges.back(), SHIP_RANGE); i++; }
    else S.entries.erase(S.entries.begin() + (long)i);
  }
  auto& cl = geo::j6(city).figureFree;
  S.at.assign(S.entries.size(), std::nullopt); S.ground.assign(S.entries.size(), 0);
  geo::Terrain& terrain = *cd.terrain;
  S.terrain = &terrain;
  for (size_t i = 0; i < S.entries.size(); i++) if (S.entries[i].attach && !(S.entries[i].lat && S.entries[i].lon)) { S.byHost[S.entries[i].attach->to].push_back(i); S.nAttached++; }
  const auto hAt = [&terrain](double x, double z) { return terrain.heightAt(x, z); };
  for (size_t i = 0; i < S.entries.size(); i++) {
    gs::Entry& e = S.entries[i];
    for (const auto& c : e.clear) { const geo::Point p = proj.toLocal({c.first, c.second}); geo::FigureFree f; f.x = p.x; f.z = p.z; f.r = 6; cl.push_back(f); }  // game.ts:1218 STATUE_FIGURE_CLEAR
    if (!e.lat || !e.lon) continue;
    const geo::Point p = proj.toLocal({*e.lat, *e.lon});
    gs::applyIndexPlinth(e, S.models);
    S.at[i] = gs::place(e, p.x, p.z, hAt, sea);
    S.ground[i] = gs::groundOf(e, p.x, p.z, hAt, sea);
    { geo::FigureFree f; f.x = p.x; f.z = p.z; f.r = 6; cl.push_back(f); }
    if (const char* pf = std::getenv("GP_STATUE_PRINT")) {  // (test: where each stands, for tools/statue-audit.py)
      static std::ofstream o(pf); double lo = 1e18, hi = -1e18;
      for (int k = 0; k < 8; k++) { const double h = terrain.heightAt(p.x + std::cos(k * M_PI / 4), p.z + std::sin(k * M_PI / 4)); lo = std::min(lo, h); hi = std::max(hi, h); }
      o << i << '\t' << e.id << '\t' << p.x << '\t' << p.z << '\t' << S.at[i]->y << '\t' << S.ground[i] << '\t' << terrain.heightAt(p.x, p.z) << '\t' << lo << '\t' << hi << '\t' << (sea ? *sea : 0) << std::endl;
    }
    if (gs::hasPedestal(e)) S.pedestalTiles[{(int)std::floor(p.x / m.TILE), (int)std::floor(p.z / m.TILE)}].push_back(i);
  }
  // roundabout-monuments.ts: Paris only (game.ts:1050), one in the middle of each ring the bake found unless a landmark or a hand-made place is there
  if (cd.profile->modules.has("roundabout-monuments") && cd.index["legacy"]["roundabouts"].type == geo::Json::Arr) {
    std::vector<geo::LatLon> pts; std::set<std::string> seen;
    geo::statues::collectLandmarkPoints([&](const std::string& f) { return readAll(root + "/public/landmarks/" + f); }, cd.profile->id + ".json", pts, seen);
    // (the city's own manifest, when it has one: landmarkManifest tries <city>.json first)
    if (readAll(root + "/public/landmarks/" + cd.city + ".json").size() > 2) { std::set<std::string> s2; geo::statues::collectLandmarkPoints([&](const std::string& f) { return readAll(root + "/public/landmarks/" + f); }, cd.city + ".json", pts, s2); }
    std::vector<geo::Point> placed; for (const geo::LatLon& l : pts) placed.push_back(proj.toLocal(l));
    std::vector<std::pair<geo::Point, double>> hand;
    for (const auto& h : cd.profile->places<geo::places::Roundabouts>().roundabouts) hand.push_back({proj.toLocal(h.at), h.outer});
    const auto taken = [&](double x, double z, double r) {
      for (const geo::Point& p : placed) if (std::hypot(p.x - x, p.z - z) < r) return true;
      for (const auto& h : hand) if (std::hypot(h.first.x - x, h.first.z - z) < h.second) return true;
      return false;
    };
    for (const geo::Json& r : cd.index["legacy"]["roundabouts"].a) {
      const geo::Point p = proj.toLocal({r["lat"].n, r["lon"].n});
      const int kind = gs::rb::kindOf({p.x, p.z, r["r"].n}, taken);
      if (kind < 0) continue;
      S.rbTiles[{(int)std::floor(p.x / m.TILE), (int)std::floor(p.z / m.TILE)}].push_back({p.x, p.z, hAt(p.x, p.z), r["r"].n, kind});
    }
  }
  // vases.ts:Vases.load: the Paris region's versailles-vases.json, inside the city's box
  S.vasesOn = gq::cfg().vases && cd.profile->modules.has("garden-vases");
  if (S.vasesOn) {
    const std::string t = readAll(root + "/public/landmarks/versailles-vases.json");
    const size_t p0 = t.find_first_not_of(" \t\r\n");
    if (p0 != std::string::npos && t[p0] == '[') {
      try { S.vaseEntries = geo::vases::parseEntries(geo::Json::parse(t)); } catch (...) {}
      if (cd.index["box"].type == geo::Json::Obj) S.box = geo::vases::Box{cd.index["box"]["x0"].n, cd.index["box"]["x1"].n, cd.index["box"]["z0"].n, cd.index["box"]["z1"].n};
      for (const auto& q : geo::vases::samplePoints(S.vaseEntries, S.origin, S.box)) S.vaseHeights[q] = hAt(q.first, q.second);
      // (the figure clearance round each vase: game.ts:1223 noFigureNear(…, 1.5))
      const auto pts = geo::vases::samplePoints(S.vaseEntries, S.origin, S.box);
      for (size_t i = 0; i < pts.size(); i += 5) { geo::FigureFree f; f.x = pts[i].first; f.z = pts[i].second; f.r = 1.5; cl.push_back(f); }
      if (pts.empty()) S.vasesOn = false;
    } else S.vasesOn = false;
  }
  std::fprintf(stderr, "[statues] %zu entries, %ld with their own place, %zu pedestal tiles, %zu roundabout tiles, %zu vases, %zu model facts\n", S.entries.size(), placed(), S.pedestalTiles.size(), S.rbTiles.size(), S.vaseEntries.size(), S.models.size());
}

static void append(geo::MeshBuilder& d, const geo::MeshBuilder& s) {
  const uint32_t base = (uint32_t)d.vertexCount();
  d.positions.insert(d.positions.end(), s.positions.begin(), s.positions.end()); d.normals.insert(d.normals.end(), s.normals.begin(), s.normals.end());
  d.uvs.insert(d.uvs.end(), s.uvs.begin(), s.uvs.end()); d.colors.insert(d.colors.end(), s.colors.begin(), s.colors.end());
  for (uint32_t i : s.indices) d.indices.push_back(i + base);
}

void StatuesBuilder::tile(const std::string& key, int tx, int tz, TileGround& out) {
  if (!I || !I->on || !I->sh) return;
  Impl& m = *I; const StatuesShared& S = *m.sh;
  const auto pt = S.pedestalTiles.find({tx, tz});
  if (pt != S.pedestalTiles.end()) {
    geo::MeshBuilder all;
    for (size_t i : pt->second) {
      if (S.only && !S.only->count(i)) continue;   // (studio; the worker itself sets it)
      const gs::Entry& e = S.entries[i];
      geo::MeshBuilder pb = gs::buildPlinth(e);
      const geo::Point p = {S.at[i]->x, S.at[i]->z};
      const gs::PlinthPose pp = gs::plinthPose(e, p.x, p.z, S.ground[i]);
      gs::bakePose(pb, pp.x, pp.y, pp.z, pp.rotY);  // statues.ts:410 the pedestal mesh's position and yaw, baked into the tile's part
      append(all, pb); m.nPed++;
    }
    if (!all.indices.empty()) {
      Part p; p.name = "statues:" + key; p.mat = "cartoonLandmark"; p.pri = 0;  // statues.ts:417 renderingGroupId 3, cartoonMaterial 'cartoonLandmark'
      p.d = pack(all, true); out.parts.push_back(std::move(p)); m.nTris += (long)all.indices.size() / 3;
    }
  }
  const auto rt = S.rbTiles.find({tx, tz});
  if (rt != S.rbTiles.end() && !S.only) {
    geo::MeshBuilder all;
    for (const auto& r : rt->second) { gs::rb::monument(all, r.x, r.y, r.z, r.r, r.kind); m.nMon++; }
    if (!all.indices.empty()) {
      Part p; p.name = "roundabout_monuments:" + key; p.mat = "cartoonLandmark"; p.pri = 0;
      p.d = pack(all, true); out.parts.push_back(std::move(p)); m.nTris += (long)all.indices.size() / 3;
    }
  }
  if (m.debug && (pt != S.pedestalTiles.end() || rt != S.rbTiles.end())) std::fprintf(stderr, "[statues] %s: %zu pedestals %zu monuments\n", key.c_str(), pt != S.pedestalTiles.end() ? pt->second.size() : 0, rt != S.rbTiles.end() ? rt->second.size() : 0);
}
}  // namespace gp

// ---------------------------------------------------------------------------------------------------------------------------------------------------
namespace godot {
namespace gs = geo::statues;
using gp::StatuesShared;
static bool envOn_(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }
static double nowMs() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct StatuePool::Impl {
  std::shared_ptr<StatuesShared> sh; gp::GroundMats* mats = nullptr;
  bool on = false;
  bool settled = false; double acc = 0, tickMax = 0, adoptMax = 0; long loads = 0; int copiesMaxV = 0, filesMaxV = 0;
  std::string assetLog;
  std::set<std::string> logged;
  // one slot per entry that has a place
  struct Slot { double top = 0, half = 0; Node3D* holder = nullptr; int lod = 0; bool failed = false; std::string key, pending; };
  std::vector<Slot> slots;
  struct Model { Node3D* proto = nullptr; bool loading = false; int refs = 0; geo::V3 mn{0, 0, 0}, mx{0, 0, 0}; };
  std::map<std::string, Model> models;
  // the loading tasks: a job's fields are the task's until `done`
  struct Job { std::string key, path, metal; Node3D* root = nullptr; geo::V3 mn{0, 0, 0}, mx{0, 0, 0}; bool ok = false; std::atomic<bool> done{false}; int64_t task = -1; };
  std::mutex mu; std::deque<std::unique_ptr<Job>> jobs;
  int inflight = 0;
  // why slots stand bare (one summary line at teardown, not a line per statue): 0 no model key for its LOD, 1 asset not in the model index, 2 file not on disk / in a pack, 3 file did not parse
  static constexpr int WHY_N = 4;
  int whyN[WHY_N] = {0, 0, 0, 0}; std::string whyEx[WHY_N];
  void why(int k, const std::string& ex) { if (!whyN[k]++) whyEx[k] = ex; }
  // vases
  struct VCell { double cx, cz; MeshInstance3D* near = nullptr; MeshInstance3D* far = nullptr; int state = -1; };
  std::vector<std::pair<Ref<ArrayMesh>, Ref<ArrayMesh>>> vmesh;
  // the Pont Neuf's heads (geo/bridge_masks.hpp): cells of them, fine near the eye and coarse farther off; built when the bridge's builder has said where they hang
  struct MCell { double cx = 0, cz = 0; std::vector<geo::masks::Spot> spots; MeshInstance3D* at[2] = {nullptr, nullptr}; };
  std::vector<MCell> mcells; int maskVersion = 0; double mlx = 1e18, mlz = 1e18; Node3D* mroot = nullptr;
  std::vector<VCell> vcells; geo::vases::CellsOut vout; std::atomic<bool> vdone{false}; std::atomic<bool> vstart{false}; size_t vnext = 0; int64_t vtask = -1;
  double vlx = 1e18, vlz = 1e18;
  int vShown = 0; double vNearest = 1e18;
  Node3D* vroot = nullptr;

  int copiesNow() const { int n = 0; for (const auto& s : slots) n += s.holder != nullptr; return n; }
};

StatuePool::StatuePool() : I(new Impl()) {}
// the glTF extension (KHR_mesh_quantization) lives from the first pool until the module's terminator (register_types.cpp term):
// a function-level static Ref was destroyed at library unload, after Godot's own teardown -> segfault on every exit
static Ref<StatueGltfExt>* gExt = nullptr;
void statueGltfExtRegister() {
  if (gExt) return;
  gExt = new Ref<StatueGltfExt>(); gExt->instantiate();
  GLTFDocument::register_gltf_document_extension(*gExt, false);
}
void statueGltfExtRelease() {
  if (!gExt) return;
  GLTFDocument::unregister_gltf_document_extension(*gExt);
  delete gExt; gExt = nullptr;
}

StatuePool::~StatuePool() {
  if (!I) return;
  if (I->whyN[0] + I->whyN[1] + I->whyN[2] + I->whyN[3])
    std::fprintf(stderr, "[statues] bare pedestals: %d no model for the LOD (e.g. %s), %d not in the model index (e.g. %s), %d files not on disk or in a pack (e.g. %s), %d files did not load (e.g. %s)\n",
                 I->whyN[0], I->whyEx[0].c_str(), I->whyN[1], I->whyEx[1].c_str(), I->whyN[2], I->whyEx[2].c_str(), I->whyN[3], I->whyEx[3].c_str());
  WorkerThreadPool* wp = WorkerThreadPool::get_singleton();
  // (the task ids are copied out: a task not yet started takes `mu` first thing in _load, so waiting on it while holding `mu` would never return)
  std::vector<int64_t> tasks; { std::lock_guard<std::mutex> g(I->mu); for (auto& j : I->jobs) if (j->task >= 0) tasks.push_back(j->task); }
  if (wp) for (int64_t t : tasks) wp->wait_for_task_completion(t);
  if (I->vtask >= 0 && wp) wp->wait_for_task_completion(I->vtask);
  for (auto& j : I->jobs) if (j->root) memdelete(j->root);
  for (auto& kv : I->models) if (kv.second.proto) memdelete(kv.second.proto);
}

void StatuePool::_bind_methods() {
  ClassDB::bind_method(D_METHOD("_load", "job"), &StatuePool::_load);
  ClassDB::bind_method(D_METHOD("_vases"), &StatuePool::_vases);
}

void StatuePool::setup(std::shared_ptr<StatuesShared> sh, gp::GroundMats* mats) {
  Impl& m = *I; m.sh = sh; m.mats = mats; m.on = sh && sh->on;
  if (!m.on) return;
  statueGltfExtRegister();
  if (const char* l = std::getenv("GP_STATUE_ASSETLOG")) m.assetLog = l;
  m.slots.resize(sh->entries.size());
  if (sh->vasesOn && !sh->vaseEntries.empty()) {
    m.vroot = memnew(Node3D); m.vroot->set_name("vases"); add_child(m.vroot);
    helping::start(); m.vtask = WorkerThreadPool::get_singleton()->add_task(Callable(this, "_vases"), false, "vases");
  }
}

/** statues.ts:455 the vases' cells, built off the main thread: the vases.ts constructor over the terrain heights sampled at init */
void StatuePool::_vases() {
  const helping::End end;
  Impl& m = *I; const StatuesShared& S = *m.sh;
  const auto h = [&S](double x, double z) { const auto it = S.vaseHeights.find({x, z}); return it == S.vaseHeights.end() ? 0.0 : it->second; };
  m.vout = geo::vases::buildCells(S.vaseEntries, S.origin, h, S.box);
  for (geo::vases::Cell& c : m.vout.cells) {  // (the upload too: a cell's vases are tens of thousands of triangles)
    m.vmesh.push_back({gp::toMesh(gp::pack(c.near, true), false), gp::toMesh(gp::pack(c.far, true), false)});
    c.near = geo::MeshBuilder(); c.far = geo::MeshBuilder();
  }
  m.vdone = true;
}

/** a model file read by GLTFDocument (a worker task): its scene, its bounds in the loader's own frame (Babylon's: glTF's x mirrored) */
void StatuePool::_load(int jobId) {
  const helping::End end;
  Impl& m = *I; Impl::Job* job = nullptr;
  { std::lock_guard<std::mutex> g(m.mu); if (jobId >= 0 && (size_t)jobId < m.jobs.size()) job = m.jobs[(size_t)jobId].get(); }
  if (!job) return;
  Ref<GLTFDocument> doc; doc.instantiate(); Ref<GLTFState> st; st.instantiate();
  bool have = false; const PackedByteArray glb = gp::dfBytes(job->path, &have);  // (pack or loose file)
  const String base = String(job->path.substr(0, job->path.find_last_of('/') + 1).c_str());
  const Error er = have ? doc->append_from_buffer(glb, base, st, 0) : ERR_FILE_NOT_FOUND;
  if (er == OK) {
    Node* n = doc->generate_scene(st);
    Node3D* root = Object::cast_to<Node3D>(n);
    if (root) {
      // an untextured model's metal (statues.ts:262 SHADERS) or the landmark stone (CARTOON_SHADERS, as a flat albedo here)
      Ref<Material> metal;
      if (!job->metal.empty()) {
        if (const geo::Rgb* c = gs::cartoonShader(job->metal)) metal = sl::material(Ref<Texture2D>(), false, Color((float)(*c)[0], (float)(*c)[1], (float)(*c)[2]), 0.f, 0.9f);
        else {
          const gs::Shader* s = gs::shaderFor(job->metal);
          if (!fl::off()) metal = sl::material(Ref<Texture2D>(), false, Color((float)s->r, (float)s->g, (float)s->b), (float)s->metallic, (float)s->roughness);  // statues.ts:303 PBR baseColor (linear)
          else { Ref<StandardMaterial3D> sm; sm.instantiate(); sm->set_albedo(Color((float)s->r, (float)s->g, (float)s->b)); sm->set_metallic((float)s->metallic); sm->set_roughness((float)s->roughness); metal = sm; }
        }
      }
      bool any = false; Vector3 lo, hi;
      std::function<void(Node*, const Transform3D&)> walk = [&](Node* nd, const Transform3D& parent) {
        Transform3D xf = parent;
        if (Node3D* n3 = Object::cast_to<Node3D>(nd)) xf = parent * n3->get_transform();
        if (MeshInstance3D* mi = Object::cast_to<MeshInstance3D>(nd)) {
          if (metal.is_valid() && job->metal.rfind("gs-", 0) == 0 && !fl::off() && mi->get_mesh().is_valid()) {   // the generic library: one of four looks over the model's own grey picture
            const gs::Shader* s = gs::shaderFor(job->metal); const Ref<BaseMaterial3D> bm = mi->get_mesh()->get_surface_count() ? mi->get_mesh()->surface_get_material(0) : Ref<Material>();
            Ref<ShaderMaterial> gm = sl::material(bm.is_valid() ? bm->get_texture(BaseMaterial3D::TEXTURE_ALBEDO) : Ref<Texture2D>(), false, Color((float)s->r, (float)s->g, (float)s->b), (float)s->metallic, (float)s->roughness);
            gm->set_shader_parameter("patina", job->metal == "gs-green" ? 1.f : job->metal == "gs-bronze" ? 2.f : job->metal == "gs-steel" ? 0.f : 3.f); mi->set_material_override(gm);
          } else if (metal.is_valid()) mi->set_material_override(metal);
          else if (!fl::off() && mi->get_mesh().is_valid()) {  // a textured model: its glTF PBR under the foliage lights (statues.ts:268), not Godot's Sun + sRGB ambient (foliage_lit.h)
            const Ref<Mesh> me = mi->get_mesh();
            for (int si = 0; si < me->get_surface_count(); si++) {
              const Ref<BaseMaterial3D> bm = me->surface_get_material(si);
              if (bm.is_null()) continue;
              const bool cut = bm->get_transparency() != BaseMaterial3D::TRANSPARENCY_DISABLED;
              mi->set_surface_override_material(si, sl::material(bm->get_texture(BaseMaterial3D::TEXTURE_ALBEDO), cut, bm->get_albedo().srgb_to_linear(),
                bm->get_texture(BaseMaterial3D::TEXTURE_METALLIC).is_valid() ? 0.f : bm->get_metallic(), 0.8f));  // (a metallic MAP is not sampled: taken as dielectric rather than black)
            }
          }
          if (mi->get_mesh().is_valid()) {
            const AABB b = mi->get_mesh()->get_aabb();
            for (int k = 0; k < 8; k++) {
              const Vector3 c = xf.xform(b.position + Vector3(b.size.x * (k & 1), b.size.y * ((k >> 1) & 1), b.size.z * ((k >> 2) & 1)));
              if (!any) { lo = hi = c; any = true; } else { lo = lo.min(c); hi = hi.max(c); }
            }
          }
        }
        for (int i = 0; i < nd->get_child_count(); i++) walk(nd->get_child(i), xf);
      };
      walk(root, Transform3D());
      if (any) {
        job->root = root; job->ok = true;
        job->mn = {-hi.x, lo.y, lo.z}; job->mx = {-lo.x, hi.y, hi.z};  // Babylon's loader gives (−x, y, z)
      } else memdelete(root);
    } else if (n) memdelete(n);
  }
  if (!job->ok && envOn_("GP_DEBUG")) std::fprintf(stderr, "[statues] %s did not load (error %d)\n", job->path.c_str(), (int)er);
  job->done = true;
}

static double slotRange(const gs::Entry& e) { return std::min(gs::rangeOf(e), gq::cfg().statueRange); }

void StatuePool::tick(double dt, double x, double z) {
  Impl& m = *I; if (!m.on) return;
  { static const char* eye = std::getenv("GP_STATUE_EYE"); double ex, ez; if (eye && std::sscanf(eye, "%lf,%lf", &ex, &ez) == 2) { x = ex; z = ez; } }  // (test: the pool sees the rider here, whatever the ride does)
  const double t0 = nowMs();
  // vases: a cell adopted a tick; near / far / hidden by the eye's distance to the cell's nearest edge (vases.ts update)
  if (m.sh->vasesOn && m.vdone.load()) {
    if (m.vcells.empty() && !m.vout.cells.empty()) { for (const auto& c : m.vout.cells) m.vcells.push_back({c.cx, c.cz}); }
    if (m.vnext < m.vout.cells.size()) {  // a mesh node a tick (near, then far)
      geo::vases::Cell& c = m.vout.cells[m.vnext]; Impl::VCell& vc = m.vcells[m.vnext];
      const int far = vc.near ? 1 : 0;
      gp::Part pt; pt.name = std::string(far ? "vases-far:" : "vases:") + c.key; pt.mat = "cartoonLandmark"; pt.pri = 0;
      pt.mesh = far ? m.vmesh[m.vnext].second : m.vmesh[m.vnext].first;
      Node3D* nd = gp::makeNode(pt, m.mats->get(pt), String(pt.name.c_str()));
      nd->set_visible(false); m.vroot->add_child(nd);
      (far ? vc.far : vc.near) = Object::cast_to<MeshInstance3D>(nd);
      if (far) { m.vnext++; }
      m.vlx = 1e18;
    }
    if (std::hypot(x - m.vlx, z - m.vlz) >= 4 && !m.vcells.empty()) {
      m.vlx = x; m.vlz = z; m.vShown = 0; m.vNearest = 1e18;
      const double half = geo::vases::VASE.CELL / 2;
      for (Impl::VCell& c : m.vcells) {
        if (!c.near || !c.far) continue;
        const double d = std::hypot(std::max(0.0, std::fabs(x - c.cx) - half), std::max(0.0, std::fabs(z - c.cz) - half));
        c.near->set_visible(d < geo::vases::VASE.NEAR); c.far->set_visible(d >= geo::vases::VASE.NEAR && d < geo::vases::VASE.FAR);
        m.vShown += (d < geo::vases::VASE.FAR); m.vNearest = std::min(m.vNearest, d);
      }
      if (envOn_("GP_DEBUG")) std::fprintf(stderr, "[vases] eye %.0f,%.0f: %d cells shown, nearest %.0f m\n", x, z, m.vShown, m.vNearest);
    }
  }
  if (geo::masks::store().version.load() != m.maskVersion) {
    std::map<std::pair<int, int>, Impl::MCell> by;
    { std::lock_guard<std::mutex> g(geo::masks::store().mu); m.maskVersion = geo::masks::store().version.load();
      for (const auto& kv : geo::masks::store().by) for (const geo::masks::Spot& p : kv.second) by[{(int)std::floor(p.x / geo::masks::CELL), (int)std::floor(p.z / geo::masks::CELL)}].spots.push_back(p); }
    for (Impl::MCell& c : m.mcells) for (MeshInstance3D* n : c.at) if (n) n->queue_free();
    m.mcells.clear(); m.mlx = 1e18;
    for (auto& kv : by) { Impl::MCell c = std::move(kv.second); for (const auto& p : c.spots) { c.cx += p.x / (double)c.spots.size(); c.cz += p.z / (double)c.spots.size(); } m.mcells.push_back(std::move(c)); }
  }
  if (!m.mcells.empty() && std::hypot(x - m.mlx, z - m.mlz) >= 3) {
    m.mlx = x; m.mlz = z; bool built = false;
    if (!m.mroot) { m.mroot = memnew(Node3D); m.mroot->set_name("bridge_masks"); add_child(m.mroot); }
    for (Impl::MCell& c : m.mcells) {
      const double d = std::hypot(x - c.cx, z - c.cz) - geo::masks::CELL / 2; const int want = d < geo::masks::NEAR ? 0 : d < geo::masks::FAR ? 1 : -1;
      if (want >= 0 && !c.at[want]) {
        if (built) { m.mlx = 1e18; continue; }   // (one mesh a tick)
        built = true; geo::MeshBuilder b; for (const auto& p : c.spots) geo::masks::add(b, p, want == 0, {0.80, 0.76, 0.67}, 0);
        gp::Part pt; pt.name = want ? "masks-far" : "masks"; pt.mat = "cartoonLandmark"; pt.pri = 0; pt.mesh = gp::toMesh(gp::pack(b, true), false);
        Node3D* nd = gp::makeNode(pt, m.mats->get(pt), String(pt.name.c_str())); m.mroot->add_child(nd); c.at[want] = Object::cast_to<MeshInstance3D>(nd);
      }
      for (int k = 0; k < 2; k++) if (c.at[k]) c.at[k]->set_visible(k == want);
    }
  }
  const double tVases = nowMs() - t0;
  // adopt the files that came in
  {
    std::lock_guard<std::mutex> g(m.mu);
    for (auto& jp : m.jobs) {
      Impl::Job& j = *jp;
      if (!j.done.load() || j.key.empty()) continue;
      Impl::Model& md = m.models[j.key];
      md.loading = false; m.inflight--;
      if (j.ok) { md.proto = j.root; md.mn = j.mn; md.mx = j.mx; m.loads++; if (!m.assetLog.empty() && m.logged.insert(j.path).second) { std::ofstream o(m.assetLog, std::ios::app); o << j.path << "\n"; } }
      else { m.why(3, j.path); for (auto& s : m.slots) if (s.pending == j.key) { s.pending.clear(); s.failed = true; } m.models.erase(j.key); }
      j.root = nullptr; j.key.clear();
      if (j.task >= 0) { WorkerThreadPool::get_singleton()->wait_for_task_completion(j.task); j.task = -1; }
    }
  }
  m.acc += dt;
  if (m.acc < 0.25) { m.tickMax = std::max(m.tickMax, nowMs() - t0); return; }
  m.acc = 0;
  StatuesShared& S = *m.sh;
  { std::lock_guard<std::mutex> g(S.attMu); for (auto& kv : S.attPending) { if (!S.at[kv.first]) S.nAttachedPlaced++; S.at[kv.first] = kv.second; } S.attPending.clear(); }  // statues.ts:430 resolve the attachments (hosts placed since the last tick)
  const gq::Cfg& q = gq::cfg();
  auto dist = [&](size_t i) { return S.at[i] ? std::hypot(S.at[i]->x - x, S.at[i]->z - z) : 1e18; };
  // statues.ts:468 ranked: the nearest within range; wanted: as far as the caps go (a slot whose file is among them costs a copy, not another file)
  std::vector<size_t> ranked; std::shared_ptr<const std::set<size_t>> only; { std::lock_guard<std::mutex> g(S.attMu); only = S.only; }
  for (size_t i = 0; i < S.entries.size(); i++) {
    if (only && !only->count(i)) { if (m.slots[i].holder) { m.slots[i].holder->queue_free(); m.slots[i].holder = nullptr; const std::string k = m.slots[i].key; m.slots[i].key.clear(); if (auto it = m.models.find(k); it != m.models.end() && --it->second.refs <= 0 && it->second.proto && !it->second.loading) { memdelete(it->second.proto); m.models.erase(it); } } continue; }
    if (!S.at[i] || m.slots[i].failed || (S.entries[i].asset.empty() && S.entries[i].model.empty())) continue;
    if (dist(i) < slotRange(S.entries[i])) ranked.push_back(i);
  }
  std::sort(ranked.begin(), ranked.end(), [&](size_t a, size_t b) { return dist(a) < dist(b); });
  auto lodOf = [&](size_t i) { return std::max(gs::lodFor(S.entries[i], dist(i), m.slots[i].holder ? m.slots[i].lod : -1), S.entries[i].asset.empty() ? 0 : q.statueLodMin); };
  std::set<size_t> wanted; std::map<size_t, std::string> wantKey; std::set<std::string> keys;
  for (size_t i : ranked) {
    if ((int)wanted.size() >= q.statueMaxPlaced) break;
    const std::string k = gs::keyFor(S.entries[i], lodOf(i), S.models);
    if (k.empty()) { if (!S.entries[i].asset.empty()) { m.slots[i].failed = true; m.why(0, S.entries[i].asset); } continue; }
    if (!keys.count(k) && (int)keys.size() >= geo::memcap::fewer(q.statueMaxLoaded)) continue;
    keys.insert(k); wanted.insert(i); wantKey[i] = k;
  }
  auto release = [&](Impl::Slot& s, const std::string& key) {
    if (s.pending == key) s.pending.clear();
    auto it = m.models.find(key); if (it == m.models.end()) return;
    if (--it->second.refs <= 0 && it->second.proto && !it->second.loading) { memdelete(it->second.proto); m.models.erase(it); }
  };
  auto unload = [&](Impl::Slot& s) {
    if (!s.holder) return;
    s.holder->queue_free(); s.holder = nullptr;
    const std::string k = s.key; s.key.clear(); release(s, k);
  };
  int placedNow = 0;
  for (size_t i = 0; i < m.slots.size(); i++) {
    Impl::Slot& s = m.slots[i];
    if (!s.pending.empty() && (!wanted.count(i) || wantKey[i] != s.pending)) release(s, s.pending);
    if (!s.holder) continue;
    const bool farAway = dist(i) > slotRange(S.entries[i]) * (1 + gs::LOD_HYSTERESIS);
    const bool waiting = std::any_of(wanted.begin(), wanted.end(), [&](size_t w) { return !m.slots[w].holder; });
    const bool crowded = !wanted.count(i) && waiting && ((int)m.models.size() >= geo::memcap::fewer(q.statueMaxLoaded) || m.copiesNow() >= q.statueMaxPlaced);
    if (farAway || crowded) unload(s);
  }
  // copies of loaded files go in (a few a tick); a missing file is read, one at a time
  int budget = gs::PLACE_PER_TICK;
  for (size_t i : ranked) {
    const auto wk = wantKey.find(i); if (wk == wantKey.end()) continue;
    Impl::Slot& s = m.slots[i]; const gs::Entry& e = S.entries[i]; const std::string& k = wk->second; const int lod = lodOf(i);
    if (s.holder && s.key == k) continue;
    auto it = m.models.find(k);
    if (it == m.models.end()) {
      if (m.inflight >= 2) continue;
      if (!(s.holder) && (int)m.models.size() >= geo::memcap::fewer(q.statueMaxLoaded)) continue;
      // the file: the asset's LOD under the kit, or a hand-made GLB under public/models
      std::string path;
      if (e.asset.empty()) path = S.repo + "/public/models/" + e.model;
      else {
        const auto mi = S.models.find(e.asset);
        if (mi == S.models.end() || mi->second.path.empty()) { s.failed = true; m.why(1, e.asset); continue; }
        path = S.kit + "/" + mi->second.path;
        const size_t at = path.find("{lod}"); path.replace(at, 5, std::to_string(std::min(lod, mi->second.lods - 1)));
      }
      std::string metal;
      if (!e.shader.empty()) metal = e.shader;
      else if (!e.asset.empty()) { const auto mi = S.models.find(e.asset); if (mi != S.models.end() && mi->second.material != "textured") metal = mi->second.material; }
      if (!geo::datafs::exists(path)) { s.failed = true; m.why(2, path); continue; }  // (an asset that is not on this disk: its pedestal stands bare)
      std::lock_guard<std::mutex> g(m.mu);
      m.jobs.push_back(std::unique_ptr<Impl::Job>(new Impl::Job()));
      Impl::Job& j = *m.jobs.back(); j.key = k; j.path = path; j.metal = metal;
      it = m.models.emplace(k, Impl::Model()).first; it->second.loading = true; m.inflight++;
      helping::start(); j.task = WorkerThreadPool::get_singleton()->add_task(Callable(this, "_load").bind((int)m.jobs.size() - 1), false, "statue");
    }
    Impl::Model& md = it->second;
    if (s.pending != k) { md.refs++; s.pending = k; }
    if (!md.proto || budget <= 0) continue;
    budget--;
    // statues.ts:603 place(): a copy sharing the file's meshes and materials, in a holder in the TS frame; the loader's mirror (x) is the inner node's
    const gs::ModelInfo* info = nullptr; if (!e.asset.empty()) { const auto mi = S.models.find(e.asset); if (mi != S.models.end()) info = &mi->second; }
    const gs::Pose po = gs::position(e, *S.at[i], info, md.mn, md.mx);
    { static const char* pl = std::getenv("GP_STATUE_POSE"); if (pl && *pl && e.id.find(pl) != std::string::npos) std::fprintf(stderr, "[statues] pose %s lod %d at %.1f,%.2f,%.1f scale %.3f rotY %.2f mn %.2f,%.2f,%.2f mx %.2f,%.2f,%.2f\n", e.id.c_str(), lod, po.x, po.y, po.z, po.scale, po.rotY, md.mn[0], md.mn[1], md.mn[2], md.mx[0], md.mx[1], md.mx[2]); }  // (test aid, off by default) GP_STATUE_POSE=<id substring>
    Node3D* holder = memnew(Node3D); holder->set_name(String(("statue:" + e.id).c_str()));
    Node3D* flip = memnew(Node3D); flip->set_scale(Vector3(-1, 1, 1)); holder->add_child(flip);
    Node* copy = md.proto->duplicate();
    flip->add_child(copy);
    holder->set_transform(Transform3D(Basis::from_euler(Vector3(0, (real_t)po.rotY, 0)).scaled(Vector3((real_t)po.scale, (real_t)po.scale, (real_t)po.scale)), Vector3((real_t)po.x, (real_t)po.y, (real_t)po.z)));
    add_child(holder);
    s.pending.clear();
    if (s.holder) { const std::string old = s.key; s.holder->queue_free(); s.holder = nullptr; s.key.clear(); release(s, old); }
    s.holder = holder; s.key = k; s.lod = lod; s.top = po.y + md.mx[1] * po.scale; s.half = std::hypot(std::max(-md.mn[0], md.mx[0]), std::max(-md.mn[2], md.mx[2])) * po.scale;
  }
  for (const auto& s : m.slots) placedNow += s.holder != nullptr;
  m.settled = std::all_of(ranked.begin(), ranked.end(), [&](size_t i) { const auto k = wantKey.find(i); return m.slots[i].failed || k == wantKey.end() || (m.slots[i].holder && m.slots[i].key == k->second); });
  m.copiesMaxV = std::max(m.copiesMaxV, placedNow);
  m.filesMaxV = std::max(m.filesMaxV, (int)m.models.size());
  const double ms = nowMs() - t0; if (ms > 5 && envOn_("GP_DEBUG")) std::fprintf(stderr, "[statues] slow tick %.1f ms (vases %.1f, rest %.1f)\n", ms, tVases, ms - tVases);
  m.tickMax = std::max(m.tickMax, ms); m.adoptMax = std::max(m.adoptMax, ms);
}

bool StatuePool::settled() const { return !I || !I->on || I->settled; }
#if __has_include("engine/gd.hpp")
static int64_t trisUnder(Node* n) { int64_t t = 0; if (auto* mi = Object::cast_to<MeshInstance3D>(n)) { const Ref<Mesh> me = mi->get_mesh(); if (me.is_valid()) for (const auto& q : me->surfaces) t += q.ni / 3; } for (int i = 0; i < n->get_child_count(); i++) t += trisUnder(n->get_child(i)); return t; }
#else
static int64_t trisUnder(Node*) { return 0; }
#endif
bool StatuePool::sizeOf(const std::string& id, double& top, double& half, int64_t& tris) const { if (!I || !I->sh) return false; for (size_t i = 0; i < I->slots.size(); i++) if (const auto& s = I->slots[i]; s.holder && I->sh->entries[i].id == id) { top = s.top; half = s.half; tris = trisUnder(s.holder); return true; } return false; }
void StatuePool::ask() { I->acc = 1; I->settled = false; }
int StatuePool::copies() const { int n = 0; if (I) for (const auto& s : I->slots) n += s.holder != nullptr; return n; }
int StatuePool::copiesMax() const { return I ? I->copiesMaxV : 0; }
int StatuePool::files() const { return I ? (int)I->models.size() : 0; }
int StatuePool::filesMax() const { return I ? I->filesMaxV : 0; }
int StatuePool::failed() const { int n = 0; if (I) for (const auto& s : I->slots) n += s.failed; return n; }
long StatuePool::loads() const { return I ? I->loads : 0; }
int StatuePool::vaseCount() const { return I && I->sh && I->vdone.load() ? (int)I->vout.positions.size() : 0; }
int StatuePool::vaseCellsShown() const { return I ? I->vShown : 0; }
double StatuePool::tickMsMax() const { return I ? I->tickMax : 0; }
double StatuePool::adoptMsMax() const { return I ? I->adoptMax : 0; }
}  // namespace godot
