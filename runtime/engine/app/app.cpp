// app/app.cpp — main.gd in C++: the command line, the scene, the static build with its shot, the ride with its smoke, shots and pack sweep
#include "tune.hpp"
#include "memcap.hpp"
#include "light_port.h"
#include "sound.hpp"
#include "app.hpp"
#include "pills.hpp"
#include "film.hpp"
#include "tours.hpp"
#include "transit.hpp"
#include "ui/jobs.hpp"
#include "ui/menu.hpp"
#include <fstream>
#include "measure.hpp"
#include "platform.hpp"
#include "ui/options.hpp"
#include "ui/ui.hpp"
#include "viewpoints.hpp"
#include "crowd_port.h"
#include <random>
#include <chrono>
#include <cstdlib>
#include <map>
#include <set>
#include <sstream>
#include <unistd.h>
#include "city_port.h"
#include "datafs.hpp"
#include "datapacks_port.h"
#include "json.hpp"
#include "packs.hpp"
#include "post_files.hpp"
#include "render.hpp"
#include "ride_port.h"
#include "settings.hpp"
#include "trainer.hpp"
#include "rotors_port.h"
#include "sky_port.h"
#include "statues_port.h"
#include "studio_port.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
using namespace godot;
#ifndef ENGINE_REPO
#define ENGINE_REPO "/repo"
#endif
namespace app {
static Args A; Args& args() { return A; }
static int code = 0; int exitCode() { return code; }
double now() { return Time::get_singleton()->get_ticks_msec() / 1000.0; }
static double num(const std::string& s) { return std::atof(s.c_str()); }
static std::vector<std::string> split(const std::string& s, char c) { std::vector<std::string> v; std::stringstream f(s); std::string t; while (std::getline(f, t, c)) if (!t.empty()) v.push_back(t); return v; }

static struct S {
  Node3D* main = nullptr; CityPort* port = nullptr; RidePort* ride = nullptr; SkyPort* sky = nullptr; Camera3D* cam = nullptr;
  std::string shot, rideShot, camArg, packs; bool smoke = false, rideMode = false, sweep = false, packsOnly = false, fetchOnly = false, noHud = false; double rideSmoke = 0, fov = 0; std::vector<double> times{10, 40, 80}; size_t shotI = 0; int settle = -1, framesAfter = 0, recAfter = -1, recIdle = 0; int64_t recFrame = -1;
  double wall0 = 0, gpuSum = 0, gpuMax = 0, cpuSum = 0, n = 0, memNext = 60; std::string pendingShot;
  bool keys[Key::N] = {}; float yaw = 0, pitch = -0.5f; bool fly = false; Vector3 flyPos;
} s;
static void quit(int c) { code = c; SceneTree::get()->quit(c); }

static void onBuilt() {
  const Dictionary st = s.port->get_stats(); sayBuilt(st);
  say("CITYPORT-VEG trees=%d palms=%d plants=%d tile_inst=%d groups=%d glbs=%d glb_MB=%.1f tex_MB=%.1f", {st.get("veg_trees", 0), st.get("veg_palms", 0), st.get("veg_plants", 0), st.get("veg_inst", 0), st.get("veg_groups", 0), st.get("veg_glbs", 0), st.get("veg_glb_bytes", 0).num() / 1048576, st.get("veg_tex_bytes", 0).num() / 1048576});
  const Vector3 c = s.port->get_centre(); say("CITYPORT centre %s", {c});
  s.cam->set_position(c + Vector3(0, 180, 220)); s.cam->look_at(c);
  if (s.fov > 0) s.cam->set_fov((float)s.fov);
  if (!s.camArg.empty()) { const auto v = split(s.camArg, ','); if (v.size() >= 6) { s.cam->set_position(Vector3((float)num(v[0]), (float)num(v[1]), (float)num(v[2]))); s.cam->look_at(Vector3((float)num(v[3]), (float)num(v[4]), (float)num(v[5]))); } }
  const Vector3 r = s.cam->get_rotation(); s.pitch = r.x; s.yaw = r.y; s.fly = true;
  if (s.smoke && s.shot.empty()) quit(0); else if (!s.shot.empty()) s.framesAfter = 1;
}
double uiUs = 0;   // what the display costs a frame, microseconds, smoothed: in the scripted test's state line
static std::string mode_; static bool started = false;
static void startRide(const std::map<std::string, std::string>& o) {
  RidePort* r = s.ride; started = false; options::bind(r, s.sky); options::configure(); r->set_repo_root(s.port->get_repo_root()); auto has = [&](const char* k) { return o.count(k) > 0; };
  r->set_city(s.port->get_city());
  if (has("ride-city")) r->set_city(String(o.at("ride-city").c_str()));
#ifdef __EMSCRIPTEN__
  platformMap(r->get_city().s);
#endif
  if (has("view")) r->set_view_ring((int)num(o.at("view"))); r->set_power(has("power") ? num(o.at("power")) : settings::get("power", r->get_power()));
  if (has("rider-kg")) geo::ride::riderKg() = std::clamp(num(o.at("rider-kg")), 30.0, 200.0);
  // a ride someone is at: as they left it (modes.ts), couch by default; a test: the trainer's hands-off ride at x1, rider 0
  const bool still = A.test || measure::on(); mode_ = (!still && !film::on()) || has("mode") ? has("mode") ? o.at("mode") : settings::get("mode", std::string("couch")) : std::string(); if (!mode_.empty()) r->set_play(mode_, has("free") && o.at("free") != "0" ? false : settings::get("deliveries", 1.0) > 0);
  r->set_free(has("free") && o.at("free") == "0" ? false : still || settings::get("ride.free", 1.0) > 0);   // free rider: --free=0 the ride on rails (--free alone: no deliveries)
  { const std::string v = has("first") ? "first" : has("close") ? "close" : still ? "chase" : settings::get("view", std::string("chase")); r->set_view(v == "first" ? 0 : v == "close" ? 1 : 2); }   // free rider: three views
  cityport::setRider(has("rider") ? (int)num(o.at("rider")) : still || film::on() ? 0 : (int)(std::random_device{}() % 8));
  s.noHud = film::on() ? !has("film-hud") : settings::get("hidden", 0.0) > 0; settings::resumeFrom(!has("fresh"));
  r->set_seed(has("seed") ? (int)num(o.at("seed")) : 1); r->set_simple_ground(s.port->get_simple_shader()); r->set_fixed_dt(A.test ? 0.05 : 0); toolsInit(r, has("dev") || settings::get("dev", 0.0) > 0);
  { const std::string w = "," + (has("without") ? o.at("without") : std::string()) + ","; auto sw = [&](const char* k) { return w.find("," + std::string(k) + ",") == std::string::npos && settings::get(k, 1.0) > 0; }; transitInit(r, sw("transit"), sw("travel")); viewInit(r, sw("observe")); }   // --without=transit,travel,observe
  if (has("no-lod")) r->set_lod(false); if (has("lod")) { r->set_lod(true); r->set_lod_threshold(num(o.at("lod"))); }
  r->set_traffic_level(has("traffic") ? (int)num(o.at("traffic")) : options::traffic(r->get_traffic_level())); r->set_crowd_level(has("crowd") ? (int)num(o.at("crowd")) : options::crowd(r->get_crowd_level()));
  options::videoRoom(); r->set_units(options::units()); r->set_steering((int)settings::get("steering", 0.0)); r->set_energy(!A.test && mode_ == "couch"); ui::size(settings::get("hud.size", 1.0)); ui::opacity(settings::get("hud.opacity", 0.8)); jobs::init(r); menu::init(r); toursInit(r, has("tour") ? o.at("tour") : has("game") && o.at("game") == "tour" ? "pick" : "");
  s.sky->set_city(r->get_city()); s.sky->build(); s.wall0 = now(); if (studio::on()) { auto* st = new StudioPort(); st->set_name("StudioPort"); s.main->add_child(st); st->start(s.port->get_repo_root().s, r->get_city().s); s.noHud = true; } else r->start(); options::started();   // (GP_STUDIO=1: one thing on a plain ground, studio_port.h)
}
std::string playMode() { return mode_; }
void setPlayMode(const std::string& m) { mode_ = m; settings::set("mode", m); if (s.ride) { s.ride->set_mode(m); s.ride->set_energy(!A.test && m == "couch"); } }

// --pack-sweep: the streaming focus visits every tile (main.gd _sweep_step)
static struct { std::vector<std::pair<int, int>> stops; int i = -1, idle = 0; double t0 = 0; std::set<std::string> want, built; bool retried = false; } sw;
static std::string tkey(int x, int z) { return std::to_string(x) + "_" + std::to_string(z); }
static void sweepStep() {
  constexpr int IDLE = 10; constexpr double STOP_MAX = 300;
  if (sw.i < 0) {
    const PackedInt32Array f = DataPacks::city_tiles(s.ride->get_city()); int x0 = 1 << 30, x1 = -x0, z0 = x0, z1 = -x0;
    for (int64_t i = 0; i + 1 < f.size(); i += 2) { sw.want.insert(tkey(f[i], f[i + 1])); x0 = std::min(x0, (int)f[i]); x1 = std::max(x1, (int)f[i]); z0 = std::min(z0, (int)f[i + 1]); z1 = std::max(z1, (int)f[i + 1]); }
    const int r = s.ride->get_view_ring(), st = 2 * r + 1; int row = 0;
    for (int z = z0 + r; z <= z1 + r; z += st, row++) { std::vector<int> xs; for (int x = x0 + r; x <= x1 + r; x += st) xs.push_back(x); if (row & 1) std::reverse(xs.begin(), xs.end()); for (int x : xs) { bool any = false; for (int dz = -r; dz <= r; dz++) for (int dx = -r; dx <= r; dx++) any |= sw.want.count(tkey(x + dx, z + dz)) > 0; if (any) sw.stops.push_back({x, z}); } }
    say("SWEEP city=%s tiles=%d view_ring=%d stops=%d", {s.ride->get_city(), (int64_t)sw.want.size(), r, (int64_t)sw.stops.size()}); if (sw.stops.empty()) { quit(1); return; }
    sw.i = std::clamp(A.sweepFrom, 0, (int)sw.stops.size() - 1); sw.t0 = now(); DataPacks::sweep_focus(sw.stops[(size_t)sw.i].first, sw.stops[(size_t)sw.i].second); return;
  }
  sw.idle = s.ride->streaming_idle() ? sw.idle + 1 : 0; const double t = now(); if (sw.idle < IDLE && t - sw.t0 < STOP_MAX) return; if (sw.idle < IDLE) std::fprintf(stderr, "SWEEP stop %d timed out\n", sw.i);
  for (int i = 0; i < s.ride->get_child_count(); i++) { const std::string n = s.ride->get_child(i)->get_name().s; if (sw.want.count(n)) sw.built.insert(n); }
  say("SWEEP stop %d/%d built=%d/%d wall_s=%.0f fp_mb=%.0f", {sw.i + 1, (int64_t)sw.stops.size(), (int64_t)sw.built.size(), (int64_t)sw.want.size(), t - s.wall0, s.ride->get_stats().get("footprint_mb", 0.0)});
  auto go = [&] { DataPacks::sweep_focus(sw.stops[(size_t)sw.i].first, sw.stops[(size_t)sw.i].second); sw.idle = 0; sw.t0 = t; };
  if (++sw.i < (int)sw.stops.size()) { go(); return; }
  std::vector<std::string> un; for (auto& k : sw.want) if (!sw.built.count(k)) un.push_back(k); std::string l; for (size_t i = 0; i < un.size() && i < 20; i++) l += (i ? "," : "") + un[i];
  if (!un.empty() && !sw.retried) { sw.retried = true; say("SWEEP retry %d tiles: %s", {(int64_t)un.size(), l.c_str()}); for (auto& k : un) { const size_t p = k.find('_', 1); sw.stops.push_back({std::atoi(k.c_str()), std::atoi(k.c_str() + p + 1)}); } go(); return; }
  DataPacks::sweep_off(); say("SWEEP done city=%s tiles=%d built=%d unbuilt=%d wall_s=%.0f %s %s", {s.ride->get_city(), (int64_t)sw.want.size(), (int64_t)sw.built.size(), (int64_t)un.size(), t - s.wall0, un.empty() ? "PASS" : "FAIL", l.c_str()}); quit(un.empty() ? 0 : 1);
}
static void rideStep() {
  RidePort* r = s.ride; if (r->has_failed()) { settings::erase("city"); quit(1); return; } if (!r->is_ready()) return; settings::ride(r);   // (a saved city that is gone must not stop the next start too)
  if (!started) { started = true; say("RIDE-ON after %.1f s", {now()}); } if (s.sweep) { sweepStep(); return; }
  if (s.recAfter >= 0) { const int64_t f = eng::stats.frames; if (s.recFrame < 0) { s.recIdle = r->streaming_idle() ? s.recIdle + 1 : 0; if (s.recIdle >= 15) { s.recFrame = f; say("RIDE-READY frame=%d", {f}); } } else if (f - s.recFrame >= s.recAfter) { quit(0); return; } }
  const Dictionary st = r->get_stats(); auto n = [&](const char* k) { return st.get(k, 0).num(); };
  { static double was = now(); const double t = now(), dt = std::min(0.25, t - was); const uint64_t u0 = Time::get_singleton()->get_ticks_usec(); { const auto h = r->hud(); trainer::step(r, dt, n("grade")); speedLines(dt, h.aboard ? 0 : h.speed); } hudDraw(r, dt, !s.noHud); ui::flush(); uiUs += ((double)(Time::get_singleton()->get_ticks_usec() - u0) - uiUs) * 0.05; { static double sw = n("sim_s"); const double sn = n("sim_s"); sound::step(r, std::clamp(sn - sw, 0.0, 0.5)); sw = sn; } pills::begin(!s.noHud && !menu::isOpen()); viewStep(t - was); transitStep(t - was); toursStep(dt); menu::draw(dt); ui::flush(); was = t; }
  if (n("sim_s") > 20) { s.cpuSum += eng::stats.cpuMs; s.n++; }
  if (!st.get("error", "").str().s.empty()) { std::fprintf(stderr, "RIDE error: %s\n", st.get("error", "").str().s.c_str()); quit(1); return; }
  if (s.rideSmoke > 0) {
    if (n("sim_s") >= s.memNext) { s.memNext += 60; sayMemt(st); if (st.has("dbg")) say("RIDE-SIZES sim=%.0f %s", {st.get("sim_s", 0), st.get("dbg", "")}); }
    if (n("sim_s") >= s.rideSmoke) { const bool bad = n("nan_frames") > 0 || n("stalls") > 0 || n("dist_m") < 10 || transitStuck() || eng::stats.gpuErrors > 0 || (eng::stats.missingShaders > 0 && A.mode != HEADLESS); sayRide(st, bad, s.wall0, s.gpuSum, s.gpuMax, s.cpuSum, s.n); transitSay(); sayFrames(); quit(bad ? 1 : 0); }
  } else if (!s.rideShot.empty()) {
    if (s.shotI >= s.times.size()) { quit(0); return; }
    if (s.settle < 0) { if (n("sim_s") >= s.times[s.shotI]) { r->set_paused(true); s.settle = 0; } }
    else if (r->streaming_idle()) {
      if (++s.settle == 10) {
        char tn[32]; std::snprintf(tn, sizeof tn, "%g", s.times[s.shotI]); const std::string f = s.rideShot + "/ride-" + tn + ".png"; s.pendingShot = f; const Vector3 cp = SceneTree::get()->root->cam->get_global_position();
        say("RIDE-CAM ts=%.2f,%.2f,%.2f", {cp.x, cp.y, -cp.z}); say("RIDE shot %s sim=%.1f dist=%.0f tiles=%d speed=%.1f trams_near=%d", {f.c_str(), st.get("sim_s", 0), st.get("dist_m", 0), st.get("tiles_loaded", 0), st.get("speed", 0), st.get("tram_now", 0)});
      }
    } else s.settle = 0;
  }
}
static void flyStep(double dt) {
  if (!s.fly || !s.shot.empty()) return; Vector3 d; const bool* k = s.keys; d.z = (float)(k[Key::S] - k[Key::W]); d.x = (float)(k[Key::D] - k[Key::A]); d.y = (float)(k[Key::E] - k[Key::Q]);
  s.cam->set_rotation(Vector3(s.pitch, s.yaw, 0)); s.cam->set_position(s.cam->get_position() + s.cam->get_basis().xform(d) * (float)(60.0 * (k[Key::SHIFT] ? 4 : 1) * dt));
}
void key(int k, bool down) { s.keys[k] = down; }
void look(float dx, float dy) { s.yaw -= dx * 0.003f; s.pitch = std::clamp(s.pitch - dy * 0.003f, -1.5f, 1.5f); }
bool hidden() { return s.noHud; }
/** K: everything over the picture goes, but the loading screen, the map and the menu */
void setHidden(bool on) { if (on != s.noHud) hudHint(on); s.noHud = on; if (on) hudOff(); settings::set("hidden", (double)on); }
/** ride keys: space pauses, + and - change the power, k hides the display */
void tap(char c) {
  if (!s.rideMode || mapOn()) return; constexpr double POWER_STEP = 25, POWER_MAX = 1000;
  if (c == '+') s.ride->set_power(std::min(POWER_MAX, s.ride->get_power() + POWER_STEP)); else if (c == '-' && backHeld()) return; else if (c == '-') s.ride->set_power(std::max(POWER_STEP, s.ride->get_power() - POWER_STEP)); else if (c == 'k') setHidden(!s.noHud);
  if ((c == '+' || c == '-') && !trainer::on()) settings::set("power", s.ride->get_power());
}

#ifdef ENGINE_IOS
constexpr bool PHONE = true;    // no loose files and no command line of its own (GP_ARGS carries one)
#else
constexpr bool PHONE = false;
#endif
static std::map<std::string, std::string> opts; static std::vector<std::string> packWant; static double packRetry = 0; static bool packing = false; constexpr double PACK_RETRY_S = 10, PACK_NOTE_S = 0.5;
static std::string cityWanted() { return opts.count("ride-city") ? opts["ride-city"] : s.port->get_city().s; }
static void fetchPacks() { packing = true; packRetry = 0; packs::download(opts.count("pack-index") ? opts["pack-index"] : packs::INDEX_URL, packWant); }
static int packRank(const std::string& z) { const std::string m = DataPacks::manifest_of(String(z.c_str())).s; return m.find("\"shared\"") != std::string::npos ? 0 : m.find("\"basic\"") != std::string::npos ? 1 : 2; }
static std::string tuneDir;   // runtime/tune, set by tuneStart
/** the packs are here: mount them and start what was asked for */
static void begin() {
  std::vector<std::string> zips = split(s.packs, ':'); if (zips.empty() && s.packsOnly) zips = packs::installed(); std::stable_sort(zips.begin(), zips.end(), [](const std::string& x, const std::string& y) { return packRank(x) < packRank(y); });
  static std::set<std::string> mounted; for (auto& z : zips) { if (!mounted.insert(z).second) continue; const String id = DataPacks::mount(String(z.c_str())); say("PACK mounted %s", {id.is_empty() ? String(("(failed) " + z).c_str()) : id}); } if (s.packsOnly) DataPacks::set_disk_fallback(false);
  if (!mounted.empty()) tune::load(tuneDir, [](const std::string& f, std::string& t) { return geo::datafs::read(f, t); });   // the numbers lie in the shared pack
  if (s.rideMode) { startRide(opts); return; }
#ifdef __EMSCRIPTEN__
  platformMap(s.port->get_city().s);
#endif
  s.port->signals["built"] = [] { onBuilt(); }; s.sky->set_city(s.port->get_city()); s.sky->build(); s.port->build();
}
// ---- a new ride inside the running game: a setting that the tiles are built with, or another city ----
static bool again = false; static std::string againCity;
void whoStep(const std::string& spec) { if (s.ride) who(s.ride, spec); }
void goStep(double x, double z) { if (s.ride) std::printf("GO %.0f,%.0f %s\n", x, z, s.ride->go_to_xz(x, z) ? "ok" : "no street"); }
extern bool rush;   // loading.cpp
void clockTo(double s) { eng::clockHold(); eng::clockStep(s - now()); }   // the clock stands at s: clouds, water, flags and people are the same in each run (tools/studio.py)
void studioStep(const std::string& spec) { A.uncap = true; if (!studio::now() || !studio::now()->set(spec)) std::printf("STUDIO-ERROR cannot read \"%s\"\n", spec.c_str()); }
bool look(const std::string& spec) {
  if (!s.ride) return false; auto& L = s.ride->lookCam; if (spec == "off") { L.on = false; return true; } L.car = 0; L.turn = 0; L.y = NAN; std::stringstream in(spec); std::string kv, named; int nth = 0;
  const std::map<std::string, double*> K = {{"x", &L.x}, {"y", &L.y}, {"z", &L.z}, {"aim", &L.aim}, {"dist", &L.dist}, {"bearing", &L.bearing}, {"up", &L.up}, {"fov", &L.fov}, {"car", &L.car}};
  while (in >> kv) { const size_t e = kv.find('='); if (kv.rfind("who=", 0) == 0) { named = kv.substr(4); continue; } if (kv.rfind("nth=", 0) == 0) { nth = std::atoi(kv.c_str() + 4); continue; } const auto k = K.find(kv.substr(0, e)); if (e == std::string::npos || k == K.end()) return false; *k->second = std::atof(kv.c_str() + e + 1); } L.on = true; followNamed(named, nth); if (!s.noHud) setHidden(true); hudHint(false); return true;
}
void pad(double bars, double brake) { static double was = 0; if (!s.ride || !s.ride->is_ready() || s.ride->get_paused()) return; if (bars != 0 || was != 0) s.ride->bars(was = bars); s.ride->brake(brake); }   // free rider: a pad's stick and left trigger
bool padMenus() { return !s.ride || s.ride->get_paused() || mapOn() || menu::isOpen(); }
bool padRides() { return s.ride && s.ride->is_ready() && s.ride->get_free(); }
void effort(double w) { if (s.ride && s.ride->is_ready()) s.ride->set_power(w); }
void restartRide(const std::string& city) { again = true; againCity = city; }
static void addNodes() { s.ride = memnew(RidePort); s.sky = memnew(SkyPort); s.ride->set_name("RidePort"); s.sky->set_name("SkyPort"); s.main->add_child(s.ride); s.main->add_child(s.sky); }
/** the numbers in runtime/tune/*.conf: at the start, and in a development build whenever a file is saved */
static bool tuneRead(const std::string& f, std::string& t) { return geo::datafs::read(f, t); }
static void tuneStart(const std::string& repo) {
  tuneDir = repo + "/runtime/tune"; if (s.packs.empty() && !s.packsOnly) tune::load(tuneDir, tuneRead);   // (else begin() reads them, from the packs)
  if (PHONE) tune::state().times.clear();
  tune::onChange([](const std::set<std::string>& c) {
    bool shaders = false, tiles = false, flags = false; for (auto& k : c) { const std::string sec = k.substr(0, k.find('.')); const bool light = sec == "light_port" || sec == "trace" || sec == "lamp_port" || sec == "sky_port"; shaders |= sec == "shader"; flags |= sec == "quality"; tiles |= sec != "shader" && !light && tune::builds(sec); }
    { const auto f = lk::relight; f(); }   // (a copy: setLight sets it anew while it runs) if (shaders) std::printf("tune: %d shaders\n", eng::reloadShaders()); if (tiles || flags) restartRide("");
  });
}
static void renew() {
  again = false; if (!s.rideMode || !s.ride || packing) return; const double t0 = now(); const std::string was = s.ride->get_city().s, city = againCity.empty() ? was : againCity; saveNow(); SceneTree* t = SceneTree::get();
  toolsInit(nullptr, false); transitInit(s.ride, false, false); viewInit(s.ride, false); toursInit(nullptr, ""); options::bind(nullptr, nullptr); for (Node* n : {(Node*)s.ride, (Node*)s.sky}) { s.main->remove_child(n); delete n; } s.ride = nullptr; s.sky = nullptr; t->flush(); addNodes();
  for (const char* k : {"view", "mode", "free", "fresh", "ride-city", "tour"}) opts.erase(k); if (city != was) opts.erase("city"); s.port->set_city(String(city.c_str())); say("RIDE-AGAIN %s after %.2f s", {city.c_str(), now() - t0});
  if (s.packsOnly && !packs::haveCity(city)) { packWant = {"city:" + city}; fetchPacks(); } else startRide(opts);
}
static void packStep() {
  static double noted = 0; const double t = now(); if (packRetry) { if (t < packRetry) return; fetchPacks(); return; }
  packs::step(); if (t > noted + PACK_NOTE_S) { noted = t; if (A.mode != HEADLESS) note(packs::message()); } if (packs::busy()) return;
  say("PACKS %s %s installed=%s", {packs::ok() ? "OK" : "FAILED", packs::message().c_str(), packs::installedText().c_str()});
  if (packs::ok()) { packing = false; if (s.fetchOnly) quit(0); else begin(); } else if (!PHONE || A.test || s.fetchOnly) quit(1); else { note("The city's data did not arrive (" + packs::message() + "). Trying again soon."); packRetry = t + PACK_RETRY_S; }
}
void start(int argc, char** argv) {
  std::vector<std::string> a; for (int i = 1; i < argc; i++) if (std::string(argv[i]) != "--") a.push_back(argv[i]);
  if (const char* e = std::getenv("GP_ARGS")) for (auto& x : split(e, ' ')) a.push_back(x);
#ifdef ENGINE_IOS
  else if (std::ifstream f(platformDocs() + "/args.txt"); f) { std::string x; while (f >> x) a.push_back(x); }   // (switches without a cable)
#endif
  std::map<std::string, std::string> o; for (auto& x : a) { OS::get_singleton()->args.push_back(String(x.c_str())); if (x.rfind("--", 0) == 0) { const size_t q = x.find('='); o[x.substr(2, q == std::string::npos ? std::string::npos : q - 2)] = q == std::string::npos ? "" : x.substr(q + 1); } }
  auto has = [&](const char* k) { return o.count(k) > 0; };
  if (has("as")) geo::postfiles::dress() = o["as"];   // the map in another city's dress (base/post_files.hpp)
  s.smoke = has("smoke"); s.shot = o["shot"]; s.camArg = o["cam"]; s.packs = o["packs"]; s.packsOnly = has("packs-only"); s.sweep = has("pack-sweep"); if (has("fov")) s.fov = num(o["fov"]); if (has("ride-smoke")) s.rideSmoke = num(o["ride-smoke"]); if (has("rec-after-ready")) s.recAfter = (int)num(o["rec-after-ready"]);
  if (has("ride-shot")) s.rideShot = o["ride-shot"].empty() ? "." : o["ride-shot"]; if (has("shot-times")) { s.times.clear(); for (auto& t : split(o["shot-times"], ',')) s.times.push_back(num(t)); }
  s.rideMode = has("ride") || s.rideSmoke > 0 || !s.rideShot.empty() || s.recAfter >= 0 || s.sweep || has("ride-city") || !(!s.shot.empty() || has("smoke") || has("tx") || has("static"));   // the game is the ride; --static (or a shot, a smoke, a tile) is the fixed view
  A.test = s.rideSmoke > 0 || !s.rideShot.empty() || s.sweep || s.recAfter >= 0 || has("fixed");   // tests take 0.05 s a frame, whatever the clock says
  if (has("sweep-from")) A.sweepFrom = (int)num(o["sweep-from"]);
  A.uncap = has("uncap"); measure::init(o); if (has("cap")) A.cap = num(o["cap"]); film::init(o); if (film::on()) A.uncap = true;
  A.mode = has("headless") ? HEADLESS : has("offscreen") || film::on() || !s.shot.empty() || !s.rideShot.empty() ? OFFSCREEN : WINDOW;
  if (A.mode != WINDOW) { A.w = 640; A.h = 400; } if (const char* q = std::getenv("GP_SAFE")) std::sscanf(q, "%d,%d,%d,%d", &A.safe[0], &A.safe[1], &A.safe[2], &A.safe[3]); if (has("safe")) std::sscanf(o["safe"].c_str(), "%d,%d,%d,%d", &A.safe[0], &A.safe[1], &A.safe[2], &A.safe[3]); if (has("size")) { A.sized = true; std::sscanf(o["size"].c_str(), "%dx%d", &A.w, &A.h); } if (has("shaders")) A.bundle = o["shaders"];
  { const char* e = std::getenv("ENGINE_ASIDE"); eng::pipesAside = e ? *e == '1' : (A.mode == WINDOW && !film::on()) || has("measure"); }   // (pictures for tests and films lack nothing: they wait for each pipeline)
  settings::init((A.mode == WINDOW || (A.mode == OFFSCREEN && std::getenv("ENGINE_DO") && std::getenv("ENGINE_USER_DIR"))) && !A.test && !measure::on() && s.rideMode);   // (a scripted run without a window may use a folder of its own)
  // the splash page's choices (web-site/index.html: ?game=delivery|tour|free&time=dawn|day|dusk|night&graphics=auto|low|medium|high) become the settings, so the menu shows them and can change them
  if (has("game")) settings::set("deliveries", o["game"] == "delivery" ? 1.0 : 0.0);
  if (has("time")) { const std::string v = o["time"]; if (v == "day" || v == "dawn" || v == "dusk" || v == "night") settings::set("graphics.time", v == "day" ? std::string("auto") : v); }
  if (has("graphics")) { const std::string v = o["graphics"]; if (v == "auto" || v == "phone" || v == "low" || v == "medium" || v == "high") settings::set("graphics.quality", v); }
  if (has("game")) std::fprintf(stderr, "CHOICES deliveries=%.0f time=%s graphics=%s tour=%d\n", settings::get("deliveries", 1.0), settings::get("graphics.time", std::string("auto")).c_str(), settings::get("graphics.quality", std::string("auto")).c_str(), o["game"] == "tour");
  std::string repo = has("repo") ? o["repo"] : ENGINE_REPO; if (PHONE && !has("repo") && access((repo + "/public/cities").c_str(), R_OK)) { repo = "/packroot"; s.packsOnly = true; }   // (a simulator reads this Mac's disk, a phone its packs)
  SceneTree* t = SceneTree::get(); t->root->set_size(Vector2i(A.w, A.h));
  GDREGISTER_CLASS(DataPacks); GDREGISTER_CLASS(CityPort); GDREGISTER_CLASS(RidePort); GDREGISTER_CLASS(SkyPort); GDREGISTER_CLASS(StatueGltfExt); GDREGISTER_CLASS(StatuePool); GDREGISTER_CLASS(RotorSpin);
  s.main = new Node3D(); s.main->set_name("Main"); s.port = memnew(CityPort); s.ride = memnew(RidePort); s.sky = memnew(SkyPort); s.cam = memnew(Camera3D);
  s.port->set_name("CityPort"); s.ride->set_name("RidePort"); s.sky->set_name("SkyPort"); s.cam->set_name("Camera");
  for (Node* n : {(Node*)s.port, (Node*)s.ride, (Node*)s.sky, (Node*)s.cam}) s.main->add_child(n);
  s.cam->set_position(Vector3(0, 120, 160)); s.cam->set_far(3000); s.cam->set_rotation(Vector3(-0.5f, 0, 0)); t->root->add_child(s.main);
  s.port->set_repo_root(String(repo.c_str())); s.port->set_city(String(has("city") ? o["city"].c_str() : "cite-mini")); if (has("tx")) s.port->set_tx((int)num(o["tx"])); if (has("tz")) s.port->set_tz((int)num(o["tz"])); if (has("radius")) s.port->set_radius((int)num(o["radius"])); s.port->set_simple_shader(has("simple")); if (has("no-landmarks")) s.port->set_landmarks(false);
  DataPacks::set_root(String(repo.c_str())); tuneStart(repo); if (s.rideMode && !has("city")) s.port->set_city(String(settings::get("city", "paris-centre").c_str())); opts = o;
  std::vector<std::string> want = split(o["download"], ','); s.fetchOnly = !want.empty() && !(has("ride") || A.test);   // --download alone fetches and quits; with --ride or a test the game follows
  if (s.fetchOnly && !PHONE) A.mode = HEADLESS;
  if (want.empty() && PHONE && s.packsOnly && s.packs.empty() && !packs::haveCity(cityWanted())) want = {"city:" + cityWanted()};   // the first start on a phone
  if (want.empty()) begin(); else { packWant = want; fetchPacks(); }
}
bool step(double dt) {
  { static int n = 0; if (++n % 30 == 0) tune::poll(tuneRead); }
  if (film::on()) dt = film::before(s.ride, dt); if (again) renew(); followStep(s.ride); ui::frame(); SceneTree* t = SceneTree::get(); t->root->set_size(Vector2i(A.w, A.h)); const uint64_t u0 = Time::get_singleton()->get_ticks_usec(); t->process(dt); const double stepMs = (Time::get_singleton()->get_ticks_usec() - u0) / 1000.0;
  frameTimes(dt, stepMs, s.rideSmoke > 0 && s.n > 1); if (A.mode != HEADLESS) { toolsStep(dt); static const bool tile = std::getenv("GP_STUDIO_TILE") != nullptr; if (tile) { if (s.ride) s.ride->loadingScreen = app::rush; A.uncap = true; } else if (s.rideMode && !A.test && !packing && !studio::on()) loadingStep(s.ride, dt); }
  if (!packing) { measure::step(s.ride, dt, stepMs); if (s.rideMode && s.ride) memcap::step(s.ride->is_ready() && !loadingUp()); } if (packing) packStep(); else if (s.rideMode) rideStep(); else flyStep(dt); settings::step(); if (s.rideMode && s.ride) options::tick(dt, stepMs + eng::stats.cpuMs, s.ride->is_ready() && !loadingUp() && !mapOn() && !s.ride->get_paused() && !film::on());
  if (s.framesAfter > 0 && ++s.framesAfter == 8) s.pendingShot = s.shot;
  return !t->quitting;
}
void rendered() {
  if (film::on()) film::after(s.ride);
  if (s.pendingShot.empty()) return; const std::string f = s.pendingShot; s.pendingShot.clear(); const bool ok = eng::capture(f);
  if (s.rideShot.empty()) { say("CITYPORT-RENDER draws=%d prims=%d cpu_ms=%.2f", {eng::stats.draws, eng::stats.prims, eng::stats.cpuMs}); say("CITYPORT shot %s%s", {f.c_str(), ok ? "" : " FAILED"}); quit(ok ? 0 : 1); } else { if (!ok) { quit(1); return; } s.shotI++; s.settle = -1; s.ride->set_paused(false); }
}
void saveNow() { settings::keepPlace(s.ride); settings::flush(); }
void stop() { saveNow(); if (s.main) { SceneTree* t = SceneTree::get(); t->root->remove_child(s.main); delete s.main; s.main = nullptr; s.ride = nullptr; t->flush(); } statueGltfExtRelease(); }
}  // namespace app
