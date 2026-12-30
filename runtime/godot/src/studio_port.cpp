// studio_port.cpp — see studio_port.h
#include "studio_port.h"
#include "tune.hpp"
#include "ground_port.h"
#include "statues_port.h"
#include "boats_own.h"
#include "cast_port.h"
#include "crowd_port.h"
#include "lamp_port.h"
#include "shadows_port.h"
#include "trace_grid_port.h"
#include "trace_grid_feed.h"
#include "../../geo/cast_riding.hpp"
#include "../../geo/city_data.hpp"
#include "../../geo/city_ground.hpp"
#include "../../geo/sim/crowd.hpp"
#include "../../engine/include/engine/trace.hpp"
#include "../../engine/src/render.hpp"
#include <array>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <deque>
#include <future>
#include <mutex>
#include <sstream>
#include <thread>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/viewport.hpp>

namespace godot {
namespace {
TUNE(double, GROUND_R, 420);        // half the width of the plain ground (m): the fine trace window is 512 m wide
TUNE(double, GROUND_STEP, 12);      // its triangles' edge
TUNE(double, PERSON_M, 1.75);       // the person for scale
TUNE(double, PERSON_BESIDE, 0.9);   // m from a small thing's side
TUNE(double, SMALL_M, 4);           // a thing narrower than this from its middle: the person stands beside it, else before its front
TUNE(double, FILL, 0.72);           // share of the picture's height or width a thing fills when no dist is given
TUNE(double, CLOCK_S, 100);         // the hour glass of everything that moves
TUNE(int, DATA_RING, 2);            // tiles read round a landmark (its buildings)
TUNE(double, WAIT_SAY_MS, 300);     // a wait longer than this is named in the log
TUNE(int, NEAREST, 8);              // names offered for an unknown one
constexpr double PI = 3.14159265358979;
double ms() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct Cam { double bearing = 200, dist = NAN, up = NAN, aim = NAN, fov = 50, x = NAN, z = NAN, close = NAN; };   // close: that many metres before a door (else a window) low on a front that looks towards the bearing
struct Job { int n = 0; std::string kind, name, ground, level; };
struct Made {   // what the worker hands over
  int n = 0; std::string kind, name, error; double x = 0, z = 0, y = 0; Vector3 lo, hi; bool box = false; std::unique_ptr<gp::TileGround> g; int64_t tris[3] = {0, 0, 0}; int boat = -1; int64_t model = 0; double lodAt[3] = {0, 1e9, 1e9}; std::vector<std::array<float, 6>> spots;   // spots: x y z, the way it faces x z, 2 a door 1 a framed window 0 a wall
};
std::string lower(std::string s) { for (char& c : s) c = (char)std::tolower((unsigned char)c); return s; }
/** letters and figures only, so that "City Hall", "cityHall" and "city-hall" are one name */
std::string plain(const std::string& s) { std::string o; for (unsigned char c : s) if (std::isalnum(c) || c > 127) o += (char)std::tolower(c); return o; }
int apart(const std::string& a, const std::string& b) {
  std::vector<int> d(b.size() + 1); for (size_t j = 0; j <= b.size(); j++) d[j] = (int)j;
  for (size_t i = 1; i <= a.size(); i++) { int was = d[0]; d[0] = (int)i; for (size_t j = 1; j <= b.size(); j++) { const int t = d[j]; d[j] = std::min({d[j] + 1, d[j - 1] + 1, was + (a[i - 1] != b[j - 1])}); was = t; } }
  return d[b.size()];
}
std::string nearest(const std::string& want, const std::vector<std::string>& all) {
  const std::string w = plain(want); std::vector<std::pair<int, std::string>> v; std::set<std::string> seen;
  for (const auto& n : all) { if (!seen.insert(n).second) continue; const std::string p = plain(n); v.push_back({w.size() > 2 && p.find(w) != std::string::npos ? (int)(p.size() - w.size()) / 8 : 4 + apart(w, p), n}); }
  std::sort(v.begin(), v.end()); std::string o; for (size_t i = 0; i < v.size() && i < (size_t)NEAREST; i++) o += (i ? ", " : "") + v[i].second; return o;
}
}  // namespace

struct StudioPort::Impl {
  std::string root, cityId; geo::CityData cd; gp::GroundBuilder ground; gp::GroundMats gmats; Ref<Image> atlas; std::unique_ptr<geo::trace::TraceGrid> trace;
  std::vector<gp::GroundBuilder::Pending> entries; std::map<double, std::pair<double, double>> where;   // every landmark of the city; where each named building stands (public/landmarks/<region>.where.json)
  std::set<std::pair<int, int>> avail; double pin = NAN; float flatY[4] = {0, 0, 0, 0};
  std::thread th; std::mutex mu; std::condition_variable cv; std::deque<Job> todo; std::deque<std::unique_ptr<Made>> done; std::atomic<bool> stop{false}, up{false}, failed{false}; std::string error; double openMs = 0;
  // main thread
  std::unique_ptr<Made> cur; Node3D *stage = nullptr, *sims = nullptr; StatuePool* pool = nullptr; bool dressed = false; int asked = 0, shown = 0, quiet = 0; Job last; Cam cam; bool person = true; int who = 0; std::string level; double clock = 0, waitAt = 0; std::string waits;
  Node3D* bike = nullptr;      // the player's, for rider:
  std::unique_ptr<cityport::OwnBoats> boats; std::unique_ptr<geo::ride::RideGraph> map; std::unique_ptr<geo::sim::Crowd> crowd; std::unique_ptr<cityport::CastFleet> cast;
  ~Impl() { stop = true; cv.notify_all(); if (th.joinable()) th.join(); }

  // ---- worker ----
  /** both terrains answer the pinned height everywhere (NAN: the true one) */
  void flatten(double y) {
    pin = y; for (geo::Terrain* t : {cd.terrain.get(), ground.city->terrain.get()}) if (t) {
      t->setWalls(nullptr); t->setShore(nullptr); t->grass = nullptr; t->setGrade(nullptr);
      t->setRiver([this](double, double, double h) { return std::isnan(pin) ? h : pin; }); }
  }
  void open() {
    std::future<Ref<Image>> at = std::async(std::launch::async, [r = root] { return tc::load(r + "/public/facades/atlas.png"); });
    cd.setup(root, cityId); for (const geo::Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
    geo::loadStyles(root + "/runtime/data/buildings/styles.json"); geo::GRASS_DETAIL = gq::cfg().grass; ground.init(cd, root); ground.midRing = 0; ground.meshesLater = false;
    entries = std::move(ground.pendingLm); ground.pendingLm.clear();
    try { const geo::Json w = geo::Json::parse(geo::cityReadFile(root + "/public/landmarks/" + cd.profile->id + ".where.json")); for (const auto& kv : w["at"].o) { geo::Json e; e.type = geo::Json::Obj; geo::Json l; l.type = geo::Json::Arr; geo::Json s; s.type = geo::Json::Str; s.s = kv.first; l.a.push_back(s); e.o.emplace_back("osm", l); for (double id : geo::lm::packedIds(e)) where[id] = {kv.second[0].n, kv.second[1].n}; } } catch (const std::exception& e) { std::fprintf(stderr, "STUDIO no list of places: %s\n", e.what()); }
    trace.reset(new geo::trace::TraceGrid()); atlas = at.get();
  }
  std::vector<std::string> names(const std::string& kind) const {
    std::vector<std::string> v; if (kind == "landmark") for (const auto& q : entries) { v.push_back(q.e["procedural"].s); v.push_back(q.e["name"].s); }
    if (kind == "statue") for (const auto& s : ground.statues.names()) v.push_back(s.id); if (kind == "boat") for (int k = 0; k < geo::boatfleet::KINDS; k++) v.push_back(geo::boatfleet::nameOf(k));
    if (kind == "person") v.push_back("0 and up"); return v;
  }
  /** the plain ground: the game's own lawn under it all, and on it the paving of a square (city_ground.hpp), or water */
  void floor(Made& o, const std::string& kind) {
    const double R = GROUND_R, x0 = o.x - R, z0 = o.z - R; gp::TileGround& g = *o.g; const geo::Ring ring{{x0, z0}, {x0 + 2 * R, z0}, {x0 + 2 * R, z0 + 2 * R}, {x0, z0 + 2 * R}}; const auto lift = [&](geo::MeshBuilder& b, double y) { for (size_t i = 1; i < b.positions.size(); i += 3) b.positions[i] += y; };
    if (kind == "water") { geo::MeshBuilder b; geo::capPolygonWithHoles(b, {ring}, 0, {1, 1, 1}, 0, 2.4, GROUND_STEP); lift(b, o.y); gp::Part p; p.name = "water:studio"; p.mat = "water"; p.tag = "sea"; p.pri = gp::PRI_WATER; p.d = gp::pack(b, false); g.parts.push_back(std::move(p)); return; }
    { geo::MeshBuilder b; geo::capPolygonWithHoles(b, {ring}, -0.03, {1, 1, 1}, 0, 6, GROUND_STEP); lift(b, o.y); gp::Part p; p.name = "ground:studio"; p.mat = "road:grass"; p.pri = gp::PRI_BASE; p.d = gp::pack(b, false); g.parts.push_back(std::move(p)); ground.need(g, "roads/grass", "/public/roads/grass.png"); }
    if (kind == "grass") return;
    geo::MeshBuilder b; const double pz = ground.city->profile->surface.stoneSquares ? geo::plazaType(true, ring) : 0;   /* San Francisco's squares have red bands: too much under a thing to be judged */ const auto* t = geo::AREA_TINT("paved"); geo::capPolygonWithHoles(b, {ring}, 0, *t, pz != 0 ? geo::plazaCode(pz) : 0, 2.4, GROUND_STEP); if (pz != 0) geo::layPlazaUvs(b, 0, ring); lift(b, o.y + gp::LIFT_AREAS);
    gp::Part p; p.name = "areas:studio"; p.mat = "facade:brutalist:ground"; p.pri = gp::PRI_AREAS; p.d = gp::pack(b, false); g.parts.push_back(std::move(p)); ground.need(g, "walls/" + geo::wallPageOf("brutalist"), "/public/facades/walls/" + geo::wallPageOf("brutalist") + ".png");
  }
  void landmark(const std::string& name, Made& o) {
    const std::string w = plain(name); std::vector<const gp::GroundBuilder::Pending*> hit; for (const auto& q : entries) if (plain(q.e["name"].s) == w) hit.push_back(&q);
    if (hit.empty()) for (const auto& q : entries) if (plain(q.e["procedural"].s) == w) hit.push_back(&q);
    if (hit.empty()) { o.error = "no landmark \"" + name + "\" in " + cityId + "; nearest: " + nearest(name, names("landmark")); return; }
    // the place: its own point, else its buildings'
    const gp::GroundBuilder::Pending* q = nullptr; geo::Point at{0, 0};
    for (const auto* h : hit) {
      if (h->hasPoint) { at = cd.proj->toLocal({h->e["lat"].n, h->e["lon"].n}); q = h; break; }
      for (double id : h->ids) if (auto it = where.find(id); it != where.end()) { at = cd.proj->toLocal({it->second.first, it->second.second}); q = h; break; } if (q) break;
    }
    if (!q) { o.error = "\"" + name + "\" is in the list but its place is not known (public/landmarks/" + cd.profile->id + ".where.json)"; return; }
    ground.byIdIndex.clear(); ground.partsOf.clear(); ground.seenTiles.clear(); ground.wantedIds.clear(); ground.pendingLm.clear(); ground.lms.clear(); for (double id : q->ids) ground.wantedIds.insert(id);
    flatten(NAN); double y = cd.terrain->heightAt(at.x, at.z);
    if (!q->ids.empty()) { std::vector<std::pair<int, int>> ks; const auto [tx, tz] = cd.tileOf(at.x, at.z); for (int dz = -DATA_RING; dz <= DATA_RING; dz++) for (int dx = -DATA_RING; dx <= DATA_RING; dx++) if (avail.count({tx + dx, tz + dz})) ks.push_back({tx + dx, tz + dz});
      std::vector<std::string> re; const auto ex = [this](int x, int z) { return avail.count({x, z}) > 0; }; for (auto& lt : cd.readSome(ks, 4)) if (lt.present) ground.lmAddTile(lt.t, ex, re); }
    if (q->e.has("baseY")) y = std::min(y, q->e["baseY"].n); else if (q->e.has("deckAbove") && ground.seaShore.has) y = ground.seaShore.sea;
    flatten(y); std::vector<std::string> re; gp::GroundBuilder::Pending copy = *q; ground.lmPlace(copy, re); if (ground.lms.empty()) { o.error = "\"" + name + "\": its building is not in the tiles round its place"; return; }
    gp::LM& L = ground.lms.back(); if (ground.statues.replaces(L.name)) { o.error = "\"" + L.name + "\" is not built in the game: a statue model stands there (statue:…)"; return; }
    ground.groundRe.clear(); ground.lmParts(L, L.tx, L.tz, *o.g, true); o.name = L.name; o.x = at.x; o.z = at.z; o.y = y; if (!o.g->error.empty()) std::fprintf(stderr, "STUDIO %s\n", o.g->error.c_str());
    for (const gp::Part& p : o.g->parts) { if (p.name.rfind("landmark_", 0)) continue; const int l = p.name.size() > 2 && p.name[p.name.size() - 2] == '~' ? p.name.back() - '0' : 0; if (l < 3) o.tris[l] += p.d.I.size() / 3; if (!l) { span(o, p.d); spots(o, p.d); } }
    if (!o.box) { o.error = "\"" + L.name + "\": the builder drew nothing"; return; } o.x = (o.lo.x + o.hi.x) / 2; o.z = (o.lo.z + o.hi.z) / 2; const std::string nm = o.name; statueOnly([nm](const gp::StatueName& s) { return s.host == nm; });
  }
  static void spots(Made& o, const gp::PackedMesh& d) {
    for (int64_t i = 0; i + 2 < d.P.size() && i < d.U.size(); i++) { const Vector3 p = d.P[i], n = d.N[i]; const float u = d.U[i].x; if (std::abs(n.y) > .1f || p.y < o.y - 1 || p.y > o.y + 5) continue; const float k = u < -122.5f && u > -126.5f ? 2.f : u < -98.9f && u > -108.5f ? 1.f : 0.f; if (k == 0 && i % 7) continue; const Vector3 m = (p + d.P[std::min(i + 2, d.P.size() - 1)]) * .5f; o.spots.push_back({k > 0 && i % 4 == 0 ? m.x : p.x, p.y, k > 0 && i % 4 == 0 ? m.z : p.z, n.x, n.z, k}); }
  }
  static void span(Made& o, const gp::PackedMesh& d) { for (int64_t i = 0; i < d.P.size(); i++) { const Vector3 p = d.P[i]; o.lo = o.box ? o.lo.min(p) : p; o.hi = o.box ? o.hi.max(p) : p; o.box = true; } }
  void statueOnly(std::function<bool(const gp::StatueName&)> f) { auto s = std::make_shared<std::set<size_t>>(); size_t i = 0; for (const auto& n : ground.statues.names()) { if (f && f(n)) s->insert(i); i++; } ground.statues.only(s); }
  void statue(const std::string& name, Made& o) {
    const auto all = ground.statues.names(); const std::string w = plain(name); int k = -1; for (size_t i = 0; i < all.size() && k < 0; i++) if (plain(all[i].id) == w) k = (int)i; for (size_t i = 0; i < all.size() && k < 0; i++) if (plain(all[i].name) == w) k = (int)i;
    if (k < 0) { o.error = "no statue \"" + name + "\" in " + cityId + "; nearest: " + nearest(name, names("statue")); return; }
    const gp::StatueName& s = all[(size_t)k]; for (int l = 0; l < 3; l++) o.lodAt[l] = l < (int)s.ranges.size() ? s.ranges[(size_t)l] : 1e9;
    if (!s.host.empty()) { landmark(s.host, o); if (!o.error.empty()) { o.error = "statue " + s.id + " stands on a landmark: " + o.error; return; } o.name = s.id + " on " + s.host; const auto h = ground.statues.placeOf((size_t)k); if (h) { o.x = h->x; o.z = h->z; o.lo = Vector3((float)h->x - 1, (float)h->y, (float)h->z - 1); o.hi = Vector3((float)h->x + 1, (float)(h->y + s.height), (float)h->z + 1); } return; }
    const auto h = ground.statues.placeOf((size_t)k); if (!h) { o.error = "statue " + s.id + " has no place"; return; }
    flatten(h->ground); statueOnly([id = s.id](const gp::StatueName& n) { return n.id == id; }); o.name = s.id; o.x = h->x; o.z = h->z; o.y = h->ground; ground.statues.tile("studio", (int)std::floor(h->x / ground.TILE), (int)std::floor(h->z / ground.TILE), *o.g);
    for (const gp::Part& p : o.g->parts) { o.tris[0] += p.d.I.size() / 3; span(o, p.d); }
    const Vector3 a((float)(h->x - .4), (float)h->y, (float)(h->z - .4)), b((float)(h->x + .4), (float)(h->y + s.height), (float)(h->z + .4)); o.lo = o.box ? o.lo.min(a) : a; o.hi = o.box ? o.hi.max(b) : b; o.box = true; ground.need(*o.g, "rock", "/public/rocks/textures/rock_grey_diff.jpg", true);
  }
  void build(const Job& j) {
    const auto t0 = std::chrono::steady_clock::now(); std::unique_ptr<Made> o(new Made()); o->n = j.n; o->kind = j.kind; o->name = j.name; o->g.reset(new gp::TileGround()); std::string gr = j.ground;
    try {
      statueOnly(nullptr);
      if (j.kind == "landmark") landmark(j.name, *o); else if (j.kind == "statue") statue(j.name, *o);
      else if (j.kind == "boat") {
        for (int k = 0; k < geo::boatfleet::KINDS; k++) if (plain(geo::boatfleet::nameOf(k)) == plain(j.name)) o->boat = k; if (o->boat < 0) o->error = "no boat \"" + j.name + "\"; there are: " + nearest(j.name, names("boat"));
        else { const auto b = geo::boatfleet::build(o->boat, 2); for (const auto& v : b.v) { const Vector3 p(v.p[0], v.p[1], v.p[2]); o->lo = o->box ? o->lo.min(p) : p; o->hi = o->box ? o->hi.max(p) : p; o->box = true; } if (gr.empty()) gr = "water"; }
      } else if (j.kind == "rider") { o->lo = Vector3(-.45f, 0, -.75f); o->hi = Vector3(.45f, 1.75f, .95f); o->box = true; } else if (j.kind == "person" || j.kind == "runner") { o->lo = Vector3(-.4f, 0, -.4f); o->hi = Vector3(.4f, 1.8f, .4f); o->box = true; }
      else o->error = "the studio knows landmark: statue: boat: person: runner: rider:, not \"" + j.kind + ":\"";
      if (o->error.empty()) {
        floor(*o, gr); for (gp::Part& p : o->g->parts) if (p.name.rfind("landmark:shadow", 0) == 0) p.d = gp::PackedMesh();
        auto far = std::make_shared<geo::trace::FarField>(); for (float& v : flatY) v = (float)o->y; auto fy = std::make_shared<std::vector<float>>(4, (float)o->y); far->x0 = far->z0 = -1e6; far->step = 2e6; far->cols = far->rows = 2; far->posts(fy->data(), fy);
        if (gr == "water") far->groundCol = far->waterCol; else if (gr != "grass") far->groundCol = geo::trace::rgb565(.5f, .48f, .43f);
        trace->setFar(far); const double y = o->y, R = GROUND_R; tgp::tr::TileRaster r(o->x - R, o->z - R, o->x + R, o->z + R, [y](double, double) { return y; }); for (const gp::Part& p : o->g->parts) tgp::addPart(r, p); tgp::put(*trace, "studio", r);
        o->g->parts.erase(std::remove_if(o->g->parts.begin(), o->g->parts.end(), [](const gp::Part& p) { return !p.mesh.is_valid() && !p.mm.is_valid() && !p.d.I.size(); }), o->g->parts.end()); gp::GroundBuilder::meshParts(*o->g);
      }
    } catch (const std::exception& e) { o->error = e.what(); }
    if (!o->error.empty()) std::printf("STUDIO-ERROR %s:%s: %s\n", j.kind.c_str(), j.name.c_str(), o->error.c_str());
    else std::printf("STUDIO built %s:%s in %.0f ms at x=%.1f z=%.1f y=%.1f, %.1f x %.1f x %.1f m, %lld triangles\n", j.kind.c_str(), o->name.c_str(), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(), o->x, o->z, o->y, o->hi.x - o->lo.x, o->hi.z - o->lo.z, o->hi.y - o->lo.y, (long long)o->tris[0]);
    std::fflush(stdout); std::lock_guard<std::mutex> l(mu); done.push_back(std::move(o));
  }
  void work() {
    const auto t0 = std::chrono::steady_clock::now(); try { open(); } catch (const std::exception& e) { error = e.what(); failed = true; std::printf("STUDIO-ERROR %s\n", error.c_str()); return; }
    openMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); std::printf("STUDIO %s open in %.0f ms: %zu landmarks\n", cityId.c_str(), openMs, entries.size()); std::fflush(stdout); up = true;
    while (!stop) { Job j; { std::unique_lock<std::mutex> l(mu); cv.wait(l, [&] { return stop || !todo.empty(); }); if (stop) return; j = todo.front(); todo.pop_front(); } build(j); }
  }

  // ---- main thread ----
  int levelOf() const { return level == "near" ? 0 : level == "mid" ? 1 : level == "far" ? 2 : -1; }
  void adopt(StudioPort* self, std::unique_ptr<Made> o) {
    if (!dressed) { dressed = true; gmats.atlas = atlas.is_valid() ? ImageTexture::create_from_image(atlas) : Ref<ImageTexture>(); atlas = Ref<Image>(); gmats.stones = ground.city->profile->surface; sims = memnew(Node3D); sims->set_name("sims"); self->add_child(sims); }
    if (!o->error.empty()) { cur = std::move(o); return; }
    if (stage) { stage->queue_free(); self->remove_child(stage); } stage = memnew(Node3D); stage->set_name("stage"); self->add_child(stage); gmats.addImages(o->g->images);
    for (const gp::Part& p : o->g->parts) stage->add_child(gp::makeNode(p, sp::isShadowPart(p) ? sp::material(p.mat) : gmats.get(p), String(p.name.c_str())));
    if (!pool && (o->kind == "statue" || o->kind == "landmark")) if (auto sh = ground.statues.shared()) { pool = memnew(StatuePool); pool->set_name("statues"); sims->add_child(pool); pool->setup(sh, &gmats); }
    if (o->boat >= 0 && !boats) { boats.reset(new cityport::OwnBoats()); boats->start(); }
    o->g.reset(); cur = std::move(o); levels(); if (pool) pool->ask();
  }
  /** level=: only that model of a landmark; else as far away as the game changes them */
  void levels() {
    if (!stage || !cur) return; const int want = levelOf(); const int have = cur->tris[2] ? 2 : cur->tris[1] ? 1 : 0;
    for (int i = 0; i < stage->get_child_count(); i++) { auto* n = Object::cast_to<MeshInstance3D>(stage->get_child(i)); if (!n) continue; const std::string s = n->get_name().s; if (s.rfind("landmark_", 0)) continue; const int l = s.size() > 2 && s[s.size() - 2] == '~' ? s.back() - '0' : 0; n->set_visible(want < 0 || l == std::min(want, have)); n->set_lod_bias(want == 0 ? 1e4f : 1.f); if (want >= 0) { n->set_visibility_range_begin(0); n->set_visibility_range_end(0); } }
  }
  double half() const { return cur ? std::hypot(cur->hi.x - cur->lo.x, cur->hi.z - cur->lo.z) / 2 : 1; }
};

StudioPort::StudioPort() : I(new Impl()) { set_scale(Vector3(1, 1, -1)); }   // the one root flip, as RidePort's
StudioPort::~StudioPort() { if (studio::now() == this) studio::now() = nullptr; eng::traceGridGone(); }
void StudioPort::start(const std::string& repo, const std::string& city) { I->root = repo; I->cityId = city; studio::now() = this; I->th = std::thread([this] { I->work(); }); }
bool StudioPort::set(const std::string& spec) {
  Impl& m = *I; std::stringstream in(spec); std::string t; Job j; Cam c; bool person = true; int who = 0; std::string level;
  while (std::getline(in, t, '\t')) {   // tab between the words: a name may have spaces
    if (t.empty()) continue; const size_t e = t.find('='), k = t.find(':'); if (k != std::string::npos && (e == std::string::npos || k < e)) { j.kind = lower(t.substr(0, k)); j.name = t.substr(k + 1); continue; } if (e == std::string::npos) return false;
    const std::string a = t.substr(0, e), v = t.substr(e + 1); const double n = std::atof(v.c_str());
    if (a == "bearing") c.bearing = n; else if (a == "dist") c.dist = n; else if (a == "up") c.up = n; else if (a == "aim") c.aim = n; else if (a == "fov") c.fov = n; else if (a == "x") c.x = n; else if (a == "z") c.z = n; else if (a == "close") c.close = n; else if (a == "person") person = n != 0; else if (a == "who") who = (int)n; else if (a == "ground") j.ground = v; else if (a == "level") level = v; else return false;
  }
  if (j.kind.empty()) return false; if (j.kind == "person" || j.kind == "runner" || j.kind == "rider") who = std::atoi(j.name.c_str()); m.cam = c; m.person = person || j.kind == "person" || j.kind == "runner" || j.kind == "rider"; m.who = who; m.level = level; m.quiet = 0;
  if (m.asked && j.kind == m.last.kind && j.name == m.last.name && j.ground == m.last.ground) { m.levels(); if (m.pool) m.pool->ask(); m.shown = -1; return true; }
  j.n = ++m.asked; m.last = j; { std::lock_guard<std::mutex> l(m.mu); m.todo.push_back(j); } m.cv.notify_all(); return true;
}
std::string StudioPort::state() const {
  const Impl& m = *I; char b[700]; const Made* c = m.cur.get(); const int l = std::max(0, m.levelOf()); const long long own = c ? (long long)((c->tris[l] ? c->tris[l] : c->tris[0]) + c->model) : 0;
  std::snprintf(b, sizeof b, "ready=%d stage=%d shown=%d idle=%d failed=%d own=%lld draws=%d prims=%lld tex=%.0f buf=%.0f x=%.1f z=%.1f y=%.1f h=%.1f r=%.1f open=%.0f", (int)m.up.load(), m.asked, m.shown, (int)(m.shown == m.asked), (int)(m.failed || (c && !c->error.empty())), own, eng::stats.draws, (long long)eng::stats.prims, eng::stats.texBytes / 1048576.0, eng::stats.bufBytes / 1048576.0, c ? c->x : 0, c ? c->z : 0, c ? c->y : 0, c ? c->hi.y - c->lo.y : 0, m.half(), m.openMs); return b;
}
void StudioPort::_process(double delta) {
  Impl& m = *I; if (m.failed) { m.shown = m.asked; return; } if (!m.up) return; m.clock += delta;
  { std::unique_ptr<Made> o; { std::lock_guard<std::mutex> l(m.mu); if (!m.done.empty()) { o = std::move(m.done.front()); m.done.pop_front(); } } if (o) { m.adopt(this, std::move(o)); m.quiet = 0; } }
  if (!m.cur) return; const Made& o = *m.cur; if (!o.error.empty()) { m.shown = o.n; return; }
  Viewport* vp = get_viewport(); Camera3D* cam = vp ? vp->get_camera_3d() : nullptr; if (!cam) return;
  // the camera: as the game's own (ride_port.cpp lookCam), bearing from the thing to the eye; what is not said is chosen so that the thing fills the picture
  Cam c = m.cam;
  if (!std::isnan(c.close) && !o.spots.empty()) {
    const double bx = std::sin(c.bearing * PI / 180), bz = std::cos(c.bearing * PI / 180), mx = (o.lo.x + o.hi.x) / 2, mz = (o.lo.z + o.hi.z) / 2; const std::array<float, 6>* best = nullptr; double most = -1e18;
    for (const auto& q : o.spots) { const double t = (q[0] - mx) * q[3] + (q[2] - mz) * q[4], side = std::abs((q[0] - mx) * q[4] - (q[2] - mz) * q[3]), v = 40 * (q[3] * bx + q[4] * bz) + t - .1 * side + 40 * q[5]; if (v > most) { most = v; best = &q; } }
    const double a = std::atan2((*best)[3], (*best)[4]), off = c.close > 5 ? .35 : .2; c.x = (*best)[0]; c.z = (*best)[2]; c.dist = c.close; c.bearing = (a + off) * 180 / PI; if (std::isnan(c.up)) c.up = 1.7; if (std::isnan(c.aim)) c.aim = c.close * .3 + .6; if (m.cam.fov == 50) c.fov = 65;
  }
  const double tall = o.hi.y - o.y, sb = std::abs(std::sin(c.bearing * PI / 180)), cb = std::abs(std::cos(c.bearing * PI / 180)), hx = (o.hi.x - o.lo.x) / 2, hz = (o.hi.z - o.lo.z) / 2, wide = hx * cb + hz * sb, deep = hx * sb + hz * cb, k = std::tan(c.fov * PI / 360) * FILL; const double dist = std::isnan(c.dist) ? deep + std::max(tall / 2 / k, wide / k / 1.6) : c.dist, aim = std::isnan(c.aim) ? tall / 2 : c.aim, up = std::isnan(c.up) ? std::max(1.7, tall * .25) : c.up;
  const double b = c.bearing * PI / 180, tx = std::isnan(c.x) ? o.x : c.x, tz = std::isnan(c.z) ? o.z : c.z, ex = tx + std::sin(b) * dist, ez = tz + std::cos(b) * dist;
  cam->set_fov((float)c.fov); cam->look_at_from_position(Vector3((float)ex, (float)(o.y + up), (float)-ez), Vector3((float)tx, (float)(o.y + aim), (float)-tz), Vector3(0, 1, 0));
  // statues: the pool ranks and loads by where the eye is; level= puts it where that model is used
  if (m.pool) { const int w = m.levelOf(); double sx = ex, sz = ez; if (w >= 0) { const double at = w == 0 ? 0 : w == 1 ? o.lodAt[0] * 1.1 : o.lodAt[1] * 1.1; sx = o.x + std::min(at, 5e3); sz = o.z; } if (!m.pool->settled()) m.pool->ask(); m.pool->tick(delta, sx, sz); }
  if (o.kind == "statue" && m.pool && m.pool->settled()) {   // its true size, once the model is there
    Made& w = *m.cur; double top = 0, half = 0; int64_t t = 0; if (m.pool->sizeOf(w.name.substr(0, w.name.find(" on ")), top, half, t)) { const float h = (float)half; w.hi = w.hi.max(Vector3((float)w.x + h, (float)top, (float)w.z + h)); w.lo = w.lo.min(Vector3((float)w.x - h, (float)w.y, (float)w.z - h)); w.model = t; }
  }
  const char* wait = m.pool && !m.pool->settled() ? "statue model" : nullptr;
  if (o.boat >= 0 && m.boats) { if (m.boats->ready(m.sims)) { m.boats->begin(); cityport::OwnBoat q; q.kind = o.boat; q.x = o.x; q.y = o.y; q.z = o.z; q.seed = 3 + m.who; const int w = m.levelOf(); q.keen = w == 0 ? 50 : w == 2 ? .02 : 1; m.boats->put(q, 0, ex, ez, 0, 0); m.boats->end(); } else wait = "boats"; } else if (m.boats && m.boats->ready(m.sims)) { m.boats->begin(); m.boats->end(); }
  if (m.person && !m.cast) { m.map.reset(new geo::ride::RideGraph()); m.crowd.reset(new geo::sim::Crowd(*m.map, geo::sim::CROWD_none)); m.cast.reset(new cityport::CastFleet(m.sims, m.root, *m.map)); m.cast->livesIn(m.ground.city->profile->people); }
  if (m.cast) {
    m.cast->begin(delta, ex, ez, *m.crowd, {}, {}); if (!m.cast->ready()) wait = "people";
    else if (m.person) {
      const auto& C = *m.cast->cast(); const int w = std::abs(m.who) % (int)C.people.size(); const auto& P = C.people[(size_t)w]; geo::cast::Figure f; f.p = C.stand(P, std::max(0, C.clip("standa")), .1f); f.j = geo::cast::Cast::place(P, f.p); const bool rides = o.kind == "rider", runs = o.kind == "runner", alone = o.kind == "person" || rides || runs; geo::cast::Dress dress = geo::cast::dress(P, 7u + (uint32_t)m.who);
      if (runs) { const int rc = std::max({0, C.clip("jog"), C.clip("runa")}); f.p = geo::sim::Strollers::runner(C, P, rc, (float)(m.who % 8) / 8, 3.1f); f.j = geo::cast::Cast::place(P, f.p); geo::cast::sporty(dress, P, 7u + (uint32_t)m.who); }
      if (rides) { static geo::cast::Ride r; r = {}; r.city = true; r.crank = 1.1f; r.steer = .12f; f = geo::cast::cycle(C, P, r, 77, 1.0); dress.gloves = true; static int whose = -1; if (m.bike && whose != w) { m.sims->remove_child(m.bike); memdelete(m.bike); m.bike = nullptr; } if (!m.bike) { whose = w; m.bike = memnew(Node3D); m.sims->add_child(m.bike); cityport::CrowdFleet::showBike(m.bike, *m.ground.city->profile, geo::cast::bikeSize(P), r.crank, r.steer); } m.bike->set_position(Vector3((float)o.x, (float)(o.y + gp::LIFT_AREAS), (float)o.z)); } if (m.bike) m.bike->set_visible(rides);
      const double s = std::sin(b), q = std::cos(b), side = alone ? 0 : wide < SMALL_M ? wide + PERSON_BESIDE : dist * .12, fore = alone || wide < SMALL_M ? 0 : std::min({s != 0 ? (o.hi.x - o.lo.x) / 2 / std::fabs(s) : 1e9, q != 0 ? (o.hi.z - o.lo.z) / 2 / std::fabs(q) : 1e9, dist * .6}) + 2;
      const double at[3] = {o.x + s * fore + q * side, o.y + gp::LIFT_AREAS, o.z + q * fore - s * side}; const float z = alone ? 1.f : (float)(PERSON_M / P.height), a = rides ? 0.f : runs ? 0.f : (float)b, B[9] = {std::cos(a) * z, 0, std::sin(a) * z, 0, z, 0, -std::sin(a) * z, 0, std::cos(a) * z}; m.cast->figure(w, f, dress, at, B, .3f);
    }
    m.cast->end([y = o.y](double, double) { return y; });
  }
  const Vector3 ts((float)ex, (float)(o.y + up), (float)ez); m.gmats.frame(ts, CLOCK_S); sp::tick(CLOCK_S);   // (water, grass and flags stand still: two pictures of the same thing are the same)
  m.trace->update(tx, tz); tgp::feed(*m.trace); lamps::feed(tx, tz); if (!m.trace->idle()) wait = "light grid";
  constexpr int QUIET = 4; m.quiet = wait ? 0 : m.quiet + 1; if (const std::string w = wait ? wait : ""; w != m.waits) { const double t = ms(); if (!m.waits.empty() && t - m.waitAt > WAIT_SAY_MS) std::printf("STUDIO waited %.1f s for: %s\n", (t - m.waitAt) / 1000, m.waits.c_str()); m.waits = w; m.waitAt = t; } if (m.quiet >= QUIET) m.shown = o.n;
}
namespace studio {
bool on() { static const bool v = [] { const char* e = std::getenv("GP_STUDIO"); return e && *e && *e != '0'; }(); return v; }
StudioPort*& now() { static StudioPort* p = nullptr; return p; }
}
}  // namespace godot
