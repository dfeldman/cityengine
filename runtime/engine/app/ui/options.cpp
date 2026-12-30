// app/ui/options.cpp — see options.hpp
#include "tune.hpp"
#include "datafs.hpp"
#include "options.hpp"
#include "profile/profile.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include "app.hpp"
#include "../cities.hpp"
#include "governor.hpp"
#include "engine/gd.hpp"
#include "quality.h"
#include "ride_port.h"
#include "render.hpp"
#include "settings.hpp"
#include "mem_cap.hpp"
#include "sky_port.h"
#include "ui.hpp"
#include "viewport_aa.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
EM_JS(int, web_phone, (), { const u = navigator.userAgent; return globalThis.rideLighter || (/AppleWebKit/.test(u) && !/Chrom|Edg|Android/.test(u)) || (navigator.maxTouchPoints > 1 && Math.min(screen.width, screen.height) <= 500) ? 1 : 0; });   // (Safari too: it gives the context up sooner)
EM_JS(int, web_handheld, (), { return globalThis.rideHandheld ? 1 : 0; });   // a phone or a tablet (web/shell.html)
#endif
namespace app::options {
using namespace godot;
static RidePort* ride = nullptr; static SkyPort* sky = nullptr; static gq::Cfg preset; static std::string startedWith;
void bind(RidePort* r, SkyPort* s) { ride = r; sky = s; }
static double num(const std::string& k, double d = -1) { return settings::get("graphics." + k, d); }
static bool given(const std::string& start) { for (const String& a : OS::get_singleton()->args) if (a.s.rfind(start, 0) == 0) return true; return false; }
#ifdef __EMSCRIPTEN__
constexpr bool WEB = true;
#else
constexpr bool WEB = false;
#endif

// ---- the switches: what each one turns off, and its value when it is turned on against the preset ----
struct Switch { const char *key, *group, *label; bool ride; std::vector<std::pair<const char*, double>> fields; bool (*on)(const gq::Cfg&); };
#define ON(e) [](const gq::Cfg& c) { return (bool)(e); }
static const std::vector<Switch>& switches() {
  static const std::vector<Switch> s = {
    {"shadows", "Graphics", "Sun shadows", false, {{"rayShadows", 3}}, ON(c.rayShadows)},
    {"shadows_far", "Performance", "Shadows far away", false, {{"rayFar", 1}}, ON(c.rayFar)},
    {"mirrors", "Graphics", "Reflections of the city", false, {{"rayMirrors", 1}}, ON(c.rayMirrors)},
    {"mirrors_far", "Performance", "Reflections far away", false, {{"rayMirrorFar", 1}}, ON(c.rayMirrorFar)},
    {"bounce", "Graphics", "Bounced light", false, {{"rayBounce", 1}}, ON(c.rayBounce)},
    {"scans", "Graphics", "Scanned stone and paving", false, {{"rayScans", 1}}, ON(c.rayScans)},
    {"glasswalls", "Graphics", "Rooms and frames in glass towers", false, {{"rayGlass", 2}}, ON(c.rayGlass > 1)},
    {"lamplight", "Graphics", "Lamps light the street", false, {{"rayLamps", 1}}, ON(c.rayLamps)},
    {"fxaa", "Performance", "Smooth edges, extra (FXAA)", false, {{"fxaa", 1}}, ON(c.fxaa)},
    {"glow", "Graphics", "Glow of bright lights", false, {{"glow", 1}}, ON(c.glow)},
    {"grade", "Graphics", "Colour grading", false, {{"grade", 1}}, ON(c.grade)},
    {"film", "Graphics", "Film colour (needs grading)", false, {{"film", 1}}, ON(c.film)},
    {"vignette", "Graphics", "Vignette (needs grading)", false, {{"vignette", 1}}, ON(c.vignette)},
    {"grain", "Graphics", "Film grain (needs grading)", false, {{"grain", 1}}, ON(c.grain)},
    {"grass", "Graphics", "Detailed grass", true, {{"grass", 2}}, ON(c.grass > 1)},
    {"grass_near", "Graphics", "Blades of grass by the road", true, {{"grassNear", 2}}, ON(c.grassNear > 0 || (c.grassNear < 0 && c.grass > 1))},
    {"setts", "Graphics", "Deep cobblestones", true, {{"setts", 2}}, ON(c.setts)},
    {"interiors", "Graphics", "Rooms behind shop windows", true, {{"shopInteriors", 1}}, ON(c.shopInteriors)},
    {"facades", "Graphics", "Fine detail on house walls", true, {{"facadeDetail", 2}}, ON(c.facadeDetail > 1)},
    {"trees", "World", "Trees", true, {{"trees", 1}}, ON(c.trees)},
    {"plants", "World", "Plants and flower beds", true, {{"plants", 1}}, ON(c.plants)},
    {"car_models", "Performance", "Detailed cars", true, {{"carModels", 1}}, ON(c.carModels)},
    {"murals", "World", "Murals", true, {{"murals", 1}}, ON(c.murals)},
    {"ivy", "World", "Ivy on walls", true, {{"ivy", 1}}, ON(c.ivy)},
    {"parked", "World", "Parked cars", true, {{"parked", 1}}, ON(c.parked)},
    {"trams", "World", "Trams, cable cars and trains", true, {{"trams", 1}}, ON(c.trams)},
    {"boats", "World", "Boats", true, {{"boats", 1}}, ON(c.boats)},
    {"aircraft", "World", "Aircraft", true, {{"aircraft", 1}}, ON(c.aircraft)},
    {"birds", "World", "Birds on the ground", true, {{"birds", 1}}, ON(c.birds)},
    {"critters", "World", "Squirrels, foxes and cats", true, {{"critters", 1}}, ON(c.critters)},
    {"dogs", "World", "Dogs", true, {{"dogs", 1}}, ON(c.dogs)},
    {"entertainers", "World", "Street entertainers", true, {{"entertainers", 1}}, ON(c.entertainers)},
    {"terraces", "World", "Caf\u00e9 terraces", true, {{"terraces", 1}, {"cafeDiners", 1}}, ON(c.terraces)},
    {"statues", "World", "Statues", true, {{"statues", 1}, {"vases", 1}}, ON(c.statues)},
    {"crowdExtras", "World", "Wheelchairs, prams and skateboards", true, {{"crowdExtras", 1}}, ON(c.crowdExtras)},
    {"beach_people", "World", "People on the beach", true, {{"beachCrowd", 1}}, ON(c.beachCrowd)},
    {"cable_riders", "World", "Passengers on cable cars", true, {{"cableRiders", 1}}, ON(c.cableRiders)},
    {"buskers", "World", "Buskers", true, {{"buskers", 1}}, ON(c.buskers)},
    {"players", "World", "Players on sports courts", true, {{"courtPlayers", 1}}, ON(c.courtPlayers)},
    {"zoo", "World", "Zoo animals, swans and deer", true, {{"zoo", 1}}, ON(c.zoo)},
    {"litter", "World", "Litter, leaves and graffiti", true, {{"litter", 1}}, ON(c.litter)},
    {"posters", "World", "Posters and street ads", true, {{"affiches", 1}}, ON(c.affiches)},
    {"shop_signs", "World", "Shop and street signs", true, {{"shopSigns", 1}}, ON(c.shopSigns)},
    {"road_signs", "World", "Road signs", true, {{"roadSigns", 1}}, ON(c.roadSigns)},
    {"flags", "World", "Flags", true, {{"flags", 1}, {"quickmarks", 1}}, ON(c.flags)},
    {"lamps", "World", "Street lamps' light", true, {{"lamps", 1}}, ON(c.lamps)},
    {"fountains", "World", "Fountains", true, {{"fountains", 1}, {"wallace", 1}}, ON(c.fountains)},
    {"waves", "World", "Waves on the beaches", true, {{"surf", 1}}, ON(c.surf)},
    {"wheel", "World", "Ferris wheel", true, {{"ferris", 1}}, ON(c.ferris)},
    {"balloons", "World", "Tethered balloons", true, {{"balloons", 1}}, ON(c.balloons)},
    {"turning", "World", "Carousels, vanes and clock hands", true, {{"rotors", 1}, {"clockHands", 1}}, ON(c.rotors)},
    {"mosaics", "World", "Pavement mosaics", true, {{"mosaics", 1}}, ON(c.mosaics)},
    {"graves", "World", "Gravestones", true, {{"cemeteries", 1}}, ON(c.cemeteries)},
    {"wires", "World", "Overhead wires", true, {{"overhead", 1}}, ON(c.overhead)},
    {"cliffs", "World", "Cliff rocks", true, {{"cliffs", 1}}, ON(c.cliffs)},
    {"far_city", "Performance", "Far city", true, {{"farMass", 1}, {"farClusters", 1}, {"fringe", 1}}, ON(c.farMass)},
  };
  return s;
}
/** between Low and High: the desktop's city, nearer in, without its dearest pixels (this port's own; tier.ts's middle tier is a phone's) */
static gq::Cfg medium() {
  gq::Cfg c; c.name = "medium"; c.viewRing = 2; c.midRing = 5; c.crowdRange = 85; c.carFar = 80; c.carFarNight = 120; c.parkedRange = 140; c.lodThreshold = 3; c.msaa = 2; c.grassNear = 0; c.shopInteriors = false; c.glowLevels = 0x1C; c.farMass = 0; c.cafeDinerRange = 90; c.entertainerRange = 100; c.blobRange = 100; c.leafNear = 25; c.leafFar = 70; c.dogMax = 12; c.birdDraw = 70; return c;
}
/** --phone=low|middle|high: runtime/tune/phone/<it>.conf over the mobile preset; an iPhone starts at low, a browser at middle (a phone's: low) with runtime/tune/web.conf on top */
static std::string phoneFile() {
  for (const String& a : OS::get_singleton()->args) if (a.s.rfind("--phone=", 0) == 0) return a.s.substr(8);
#ifdef ENGINE_IOS
  const std::string q = settings::get("graphics.quality", "auto"); return given("--quality") ? "" : q == "medium" ? "middle" : q == "high" ? "high" : "low";
#elif defined(__EMSCRIPTEN__)
  const std::string q = settings::get("graphics.quality", "auto"); return given("--quality") || std::getenv("GP_QUALITY") ? "" : q == "low" ? "low" : q == "medium" ? "middle" : q == "high" ? "high" : q == "phone" ? "phone" : web_handheld() ? "phone" : web_phone() ? "low" : "middle";
#else
  return "";
#endif
}
/** the preset, then the switches, then the command line's own fields, then the script's ("q field=value") */
static std::vector<std::pair<std::string, double>> scripted;
static gq::Cfg wanted() {
  gq::Cfg c = gq::build(); const std::string q = settings::get("graphics.quality", "auto"); const bool asked = given("--quality") || std::getenv("GP_QUALITY"); if (!phoneFile().empty()) c = gq::mobile(); else
  if (!asked) { if (q == "low") c = gq::mobile(); else if (q == "medium") c = medium(); else if (q == "high") c = gq::Cfg();
#ifdef __EMSCRIPTEN__
    else if (web_phone()) c = gq::mobile();
#endif
  }
  preset = c;
  for (auto& s : switches()) { const double v = num(s.key); if (v < 0 || (v > 0 && s.on(c))) continue; for (auto& f : s.fields) gq::setField(c, f.first, v > 0 ? f.second : 0); }
  for (auto& [k, v] : tune::state().set) if (k.rfind("quality.", 0) == 0) gq::setField(c, k.substr(8), v);   // runtime/tune/flags.conf
  auto conf = [&](const std::string& f) { std::string t; std::map<std::string, double> m; if (geo::datafs::read(tune::state().dir + "/" + f, t)) tune::parse(t, f, m); else std::fprintf(stderr, "no tune/%s\n", f.c_str()); for (auto& [k, v] : m) if (!gq::setField(c, k, v)) std::fprintf(stderr, "tune/%s: nothing reads %s\n", f.c_str(), k.c_str()); };
  if (const std::string f = phoneFile(); !f.empty()) { const bool tiny = WEB && f == "phone"; conf("phone/" + (tiny ? std::string("low") : f) + ".conf"); if (WEB) { conf("web.conf"); if (f == "high") conf("web-high.conf"); } if (tiny) { conf("web-phone.conf"); geo::memcap::tiny = geo::memcap::lean = geo::memcap::phone = geo::memcap::packs = true; } }
  if (const double v = num("msaa"); v >= 0) c.msaa = (int)v; if (const double v = num("view_ring"); v > 0) c.viewRing = (int)v; if (const double v = num("detail"); v > 0) c.lodThreshold = v;
  if (const double v = num("distance"); v > 0) { c.crowdRange *= v; c.carFar *= v; c.carFarNight *= v; c.parkedRange *= v; }
  for (const String& a : OS::get_singleton()->args) if (a.s.rfind("--q.", 0) == 0) { const size_t e = a.s.find('='); if (e != std::string::npos) gq::setField(c, a.s.substr(4, e - 4), std::atof(a.s.c_str() + e + 1)); }
  for (auto& [k, v] : scripted) gq::setField(c, k, v);
  return c;
}
// the sun over the city now, by the date and the place (NOAA's short form): "real time in the city"
static const char* realHour(const std::string& city) {
  const cities::City* c = cities::find(city); if (!c && ride) c = cities::find(ride->profile().city); const double lat = c ? c->lat : 45, lon = c ? c->lon : 0, R = 3.14159265358979 / 180, LOW_SUN = 6; const std::time_t t = std::time(nullptr); std::tm u{}; gmtime_r(&t, &u);
  const double h = u.tm_hour + u.tm_min / 60.0, g = 2 * R * 180 / 365 * (u.tm_yday + (h - 12) / 24), eq = 229.18 * (0.000075 + 0.001868 * std::cos(g) - 0.032077 * std::sin(g) - 0.014615 * std::cos(2 * g) - 0.040849 * std::sin(2 * g)), dec = 0.006918 - 0.399912 * std::cos(g) + 0.070257 * std::sin(g) - 0.006758 * std::cos(2 * g) + 0.000907 * std::sin(2 * g);
  double ha = (h * 60 + eq + 4 * lon) / 4 - 180; while (ha < -180) ha += 360; while (ha > 180) ha -= 360; const double up = std::asin(std::sin(lat * R) * std::sin(dec) + std::cos(lat * R) * std::cos(dec) * std::cos(ha * R)) / R; return up > LOW_SUN ? "day" : up < -LOW_SUN ? "night" : ha < 0 ? "dawn" : "dusk";
}
static void environment(const char* name, const char* value) { if (value) setenv(name, value, 1); else unsetenv(name); }
static std::string rideValues() { std::string s; for (auto& o : all()) if (o.ride) s += std::to_string(at(o)) + ","; return s; }

// ---- the render resolution ----
static double autoScale = 1; static double scaleSetting() { return num("scale", WEB || preset.mobile ? 0 : 1); }
static Viewport* root() { return SceneTree::get()->root; }
static bool scaleGiven() { return given("--q.scale3d") || given("--measure") || args().test; }
double scaleNow() { return root()->scale3d; }
// The browser: windows run from 1280 x 800 to a full Retina screen's 3420 x 1820, so there the preset gives a NUMBER of pixels, not a share of the window. autoScale is then the share of that number's side the hand below leaves.
TUNE(double, WEB_PX_LOW, 1280 * 720); TUNE(double, WEB_PX_MIDDLE, 1600 * 900); TUNE(double, WEB_PX_HIGH, 1920 * 1200); TUNE(double, WEB_PX_LEAST, 880 * 495); TUNE(double, WEB_LOW_FPS, 28.5); TUNE(double, WEB_PX_PHONE, 820 * 380); TUNE(double, WEB_PX_PHONE_LEAST, 560 * 260); TUNE(double, WEB_PHONE_FPS, 30);   // ... fewer than LEAST never; below LOW_FPS it takes pixels away
static double sideFor(double px) { return std::min(1.0, std::sqrt(px / std::max(1.0, (double)args().w * args().h))); }
static double webMost() { const std::string f = phoneFile(); return sideFor(f == "phone" ? WEB_PX_PHONE : f == "low" ? WEB_PX_LOW : f == "middle" ? WEB_PX_MIDDLE : WEB_PX_HIGH); }
static double webLeast() { return std::min(1.0, sideFor(phoneFile() == "phone" ? WEB_PX_PHONE_LEAST : WEB_PX_LEAST) / webMost()); }
static void applyScale() {
  if (WEB && !given("--q.scale3d") && !args().test) { const double v = scaleSetting(); eng::upscaler = 1; root()->set_scaling_3d_scale((float)(v > 0 ? std::clamp(v, 0.5, 1.0) : std::clamp(autoScale, webLeast(), 1.0) * webMost())); return; }
  if (scaleGiven()) return; const double v = scaleSetting(); root()->set_scaling_3d_scale((float)(v > 0 ? std::clamp(v, 0.5, 1.0) : autoScale)); }
void configure() {
  static const bool time = std::getenv("GP_TIME"), weather = std::getenv("GP_WEATHER"), fog = std::getenv("GP_FOG"); const std::string t = settings::get("graphics.time", "auto"), w = settings::get("graphics.weather", "auto");
  if (!time) environment("GP_TIME", t == "auto" ? nullptr : t == "real" ? realHour(ride ? ride->get_city().s : "") : t.c_str()); if (!weather) environment("GP_WEATHER", w == "auto" ? nullptr : w.c_str()); if (!fog) environment("GP_FOG", num("fog", 1) == 0 ? "0" : nullptr);
  gq::cfg() = wanted(); autoScale = WEB ? 1 : std::clamp(gq::cfg().scale3d, 0.5, 1.0); applyScale(); startedWith = rideValues();
}
void started() { applyScale(); }   // (RidePort::start has set the preset's own)
bool pending() { return rideValues() != startedWith; }
int crowd(int usual) { const double v = num("people"); return v < 0 ? usual : (int)v; }
int traffic(int usual) { const double v = num("traffic"); return v < 0 ? usual : (int)v; }
/** the fields read every frame, into the running ride; the rest wait for the restart (the tile workers read them) */
static void live() {
  const gq::Cfg w = wanted(); gq::Cfg& c = gq::cfg(); c.glow = w.glow; c.grade = w.grade; c.film = w.film; c.vignette = w.vignette; c.grain = w.grain; c.msaa = w.msaa; c.fxaa = w.fxaa; c.crowdRange = w.crowdRange; c.carFar = w.carFar; c.carFarNight = w.carFarNight; c.parkedRange = w.parkedRange; c.lodThreshold = w.lodThreshold;
  c.rayShadows = w.rayShadows; c.rayFar = w.rayFar; c.rayMirrors = w.rayMirrors; c.rayMirrorFar = w.rayMirrorFar; c.rayMirrorReach = w.rayMirrorReach; c.rayMirrorSteps = w.rayMirrorSteps; c.rayBounce = w.rayBounce; c.rayScans = w.rayScans; c.rayLamps = w.rayLamps; c.rayGlass = w.rayGlass; c.raySkyPx = w.raySkyPx; for (auto& [k, v] : scripted) gq::setField(c, k, v);
  if (sky) sky->post(); applyViewportAA(root()); if (ride && ride->get_lod()) { ride->set_lod_threshold(c.lodThreshold); root()->set_mesh_lod_threshold((float)c.lodThreshold); }
}
void script(const std::string& kv) { const size_t e = kv.find('='); if (e == std::string::npos) return; scripted.push_back({kv.substr(0, e), std::atof(kv.c_str() + e + 1)}); live(); if (kv.rfind("scale3d", 0) == 0) root()->set_scaling_3d_scale((float)scripted.back().second); }
static bool governed() {   // a phone keeps itself smooth (governor.cpp); a measured ride only with --gov=1
#ifdef ENGINE_IOS
  static const bool no = given("--gov=0"), yes = given("--gov=1"); return !no && (yes || (!given("--measure") && !args().test && scaleSetting() <= 0));
#else
  return false;
#endif
}
static double cap() { const double c = settings::get("graphics.frame_cap", 0.0); return geo::memcap::tiny ? (c > 0 ? std::min(c, (double)WEB_PHONE_FPS) : (double)WEB_PHONE_FPS) : c; }
constexpr double WANT_FPS = 60, LOW = 0.9, FULL = 0.975, LOOK_S = 2, SETTLE_S = 1.5, NOTCH = 0.1, UP_FIRST_S = 12, UP_MOST_S = 400, CPU_SHARE = 0.85, GAIN = 1.04;
void tick(double dt, double cpuMs, bool playing) {
  if (governed()) { governor::step(dt, playing, given("--cap") ? args().cap : 0); return; }
  if (WEB) { static int w = 0, h = 0; if (w != args().w || h != args().h) { w = args().w; h = args().h; applyScale(); } }   // (the window has another size)
  if (!given("--cap")) args().cap = cap(); static double t = 0, n = 0, sum = 0, cpu = 0, still = 0, goodFor = 0, upAfter = UP_FIRST_S, before = 0; static int downs = 0; static bool raised = false; if ((scaleGiven() && !(WEB && given("--gov=1"))) || scaleSetting() > 0) return; if (!playing || dt > 0.25) { t = n = sum = cpu = 0; still = SETTLE_S; return; }
  if ((still -= dt) > 0) return; t += dt; n++; sum += dt; cpu += cpuMs; if (t < LOOK_S) return; const double want = cap() > 0 ? std::min(WANT_FPS, cap()) : WANT_FPS, fps = n / sum, busy = cpu / n / (1000 * sum / n), most = WEB ? 1 : std::clamp(gq::cfg().scale3d, 0.5, 1.0), least = WEB ? webLeast() : 0.5; t = n = sum = cpu = 0;
  auto go = [&](double s) { autoScale = std::clamp(std::round(s * 10) / 10, least, most); still = SETTLE_S; applyScale(); };
  if (fps < (geo::memcap::tiny ? want * LOW : WEB ? std::min((double)WEB_LOW_FPS, want * LOW) : want * LOW)) {
    goodFor = 0; if (raised) { raised = false; upAfter = std::min(UP_MOST_S, upAfter * 2); }
    if (busy > CPU_SHARE) return;   // it is the processor: fewer pixels would not help
    if (downs >= 2 && fps < before * GAIN) { downs = -15; go(autoScale + 2 * NOTCH); return; }   // two notches bought nothing (a slow display, a page held at 30): give them back, and leave it for half a minute
    if (downs < 0) { downs++; return; } if (autoScale > least + 1e-3) { if (!downs) before = fps; downs++; go(autoScale - NOTCH); }
  } else { downs = std::min(downs, 0); if (fps >= want * FULL && autoScale < most && (goodFor += LOOK_S) >= upAfter) { goodFor = 0; raised = true; go(autoScale + NOTCH); } }
}

// ---- the table ----
struct Element { const char *key, *label; bool minimal; };
static const Element ELEMENTS[] = {{"hud.speed", "Speed", true}, {"hud.power", "Power", false}, {"hud.distance", "Distance", false}, {"hud.time", "Riding time", false}, {"hud.energy", "Energy", false}, {"hud.money", "Level and money", false}, {"hud.order", "Order under way", false}, {"hud.turns", "Turn arrows", false}, {"hud.names", "Junction names", false}};
bool hud(const char* name) { return settings::get(std::string("hud.") + name, 1.0) > 0; }
const std::vector<std::string>& hudPresets() { static const std::vector<std::string> v = {"Usual", "Everything", "Minimal"}; return v; }
int hudPreset() { bool usual = true, every = true, least = true; for (auto& e : ELEMENTS) { const bool timed = std::string(e.key) == "hud.time"; const double v = settings::get(e.key, timed ? -1.0 : 1.0); usual &= timed ? v < 0 : v > 0; every &= v > 0; least &= (v > 0) == e.minimal && v >= 0; } return usual ? 0 : every ? 1 : least ? 2 : -1; }
void setHudPreset(int i) { for (auto& e : ELEMENTS) settings::set(e.key, i == 2 ? (double)e.minimal : i == 0 && std::string(e.key) == "hud.time" ? -1.0 : 1.0); }
/** the corner a video lies in stays free of the display (ui/legible.hpp) */
void videoRoom() {
  static const char* const AT[5] = {"off", "top_left", "top_right", "bottom_left", "bottom_right"}; const std::string v = settings::get("hud.video", std::string("off"));
  int c = 0; for (int i = 1; i < 5; i++) if (v == AT[i]) c = i; ui::keepFree(c);
}
int units() { const std::string u = settings::get("units", "auto"); return u == "mph" ? 1 : u == "kmh" ? 0 : -1; }
bool imperial(const geo::Profile& city) { const int u = units(); return u < 0 ? city.locale.imperial : u > 0; }
bool clock(const std::string& mode) { const double v = settings::get("hud.time", -1.0); return v < 0 ? mode != "couch" : v > 0; }
static std::string yes(bool b) { return b ? "on" : "off"; }
const std::vector<const char*>& groups() { static const std::vector<const char*> g = {"Graphics", "Performance", "World", "Weather and time", "HUD layout", "Ride"}; return g; }
std::vector<Option>& all() {
  static std::vector<Option> t; if (!t.empty()) return t; auto add = [&](Option o) { t.push_back(std::move(o)); }; const std::vector<Choice> three = {{-1, nullptr, "Auto"}, {1, nullptr, "On"}, {0, nullptr, "Off"}};
  const std::vector<Choice> two = {{1, nullptr, "On"}, {0, nullptr, "Off"}};
  // Graphics
#ifdef __EMSCRIPTEN__
#define WEB_PHONE_CHOICE {0, "phone", "Phone"},
#else
#define WEB_PHONE_CHOICE
#endif
  add({"graphics.quality", "Graphics", "Quality preset", {{0, "auto", "Auto"}, WEB_PHONE_CHOICE {0, "low", "Low"}, {0, "medium", "Medium"}, {0, "high", "High"}}, true, nullptr, [] { return std::string(geo::memcap::tiny ? "phone" : preset.mobile ? "low" : std::string(preset.name) == "medium" ? "medium" : "high"); }});
  auto switchesOf = [&](const char* g) { for (auto& s : switches()) if (std::string(s.group) == g) { const auto on = s.on; add({std::string("graphics.") + s.key, s.group, s.label, three, s.ride, s.ride ? std::function<void()>() : std::function<void()>(live), [on] { return yes(on(preset)); }}); } };
  add({"graphics.distance", "Graphics", "People and cars seen from", {{-1, nullptr, "Usual"}, {0.5, nullptr, "Half as far"}, {1.5, nullptr, "Half as far again"}, {2, nullptr, "Twice as far"}}, false, live});
  switchesOf("Graphics");
  // Performance
  { std::vector<Choice> c = {{0, nullptr, "Auto (keeps 60 fps)"}}; for (int p = 100; p >= 50; p -= 10) c.push_back({p / 100.0, nullptr, std::to_string(p) + " %"}); add({"graphics.scale", "Performance", "Render resolution", c, false, applyScale, nullptr, -1}); }
  add({"graphics.frame_cap", "Performance", "Frame rate", {{0, nullptr, "As the screen"}, {60, nullptr, "60 at most"}, {30, nullptr, "30 at most"}}});
  add({"graphics.msaa", "Performance", "Smooth edges (MSAA)", {{-1, nullptr, "Auto"}, {0, nullptr, "Off"}, {2, nullptr, "2x"}, {4, nullptr, "4x"}}, false, live, [] { return preset.msaa ? std::to_string(WEB ? 4 : preset.msaa) + "x" : std::string("off"); }});
  if (WEB) t.back().choices.erase(t.back().choices.begin() + 2);   // (render.cpp makes 4 of 2 there)
  add({"graphics.view_ring", "Performance", "City drawn in full, each way", {{-1, nullptr, "Auto"}, {1, nullptr, "1 tile"}, {2, nullptr, "2 tiles"}, {3, nullptr, "3 tiles"}, {4, nullptr, "4 tiles"}}, true, nullptr, [] { return std::to_string(preset.viewRing); }});
  add({"graphics.detail", "Performance", "Detail of far models", {{-1, nullptr, "Auto"}, {1, nullptr, "Finest"}, {3, nullptr, "Medium"}, {8, nullptr, "Coarse"}}, false, live});
  switchesOf("Performance");
  add({"facts", "HUD layout", "Landmark notes (I)", two, false, nullptr, nullptr, 1});
  add({"speedlines", "HUD layout", "Speed streaks on fast descents", two, false, nullptr, nullptr, 1});
  add({"sound.all", "HUD layout", "All sound", two, false, nullptr, nullptr, 1});   // (off: the audio device is given back, app/sound.cpp)
  add({"sound.street", "HUD layout", "Street sounds", {{0, nullptr, "Off"}, {0.45, nullptr, "Quiet"}, {0.8, nullptr, "Normal"}, {1.2, nullptr, "Loud"}}, false, nullptr, nullptr, 0});
  add({"sound.bike", "HUD layout", "Street sounds: the bike", {{0, nullptr, "Off"}, {0.5, nullptr, "Quiet"}, {1, nullptr, "Normal"}}, false, nullptr, nullptr, 1});
  add({"sound.nature", "HUD layout", "Street sounds: birds, wind, water", {{0, nullptr, "Off"}, {0.5, nullptr, "Quiet"}, {1, nullptr, "Normal"}}, false, nullptr, nullptr, 1});
  add({"sound", "HUD layout", "Sounds (short cues)", two, false, nullptr, nullptr, 1});
  add({"hud.fps", "Performance", "Show frames a second", two, false, nullptr, nullptr, 1});
  // World
  add({"graphics.people", "World", "People", {{-1, nullptr, "Auto"}, {0, nullptr, "None"}, {1, nullptr, "Some"}, {2, nullptr, "Busy"}, {3, nullptr, "Crowded"}}, true, nullptr, [] { return std::string("some"); }});
  add({"graphics.traffic", "World", "Traffic", {{-1, nullptr, "Auto"}, {0, nullptr, "None"}, {1, nullptr, "Some"}, {2, nullptr, "Busy"}, {3, nullptr, "Dense"}}, true, nullptr, [] { return std::string("dense"); }});
  switchesOf("World");
  add({"transit", "World", "Riding aboard (trams, wheel, balloons)", two, true});   // read by startRide, as the next two
  add({"travel", "World", "Travel by ferry and Metro", two, true});
  add({"observe", "World", "Viewpoints to go up", two, true});
  // Weather and time
  add({"graphics.weather", "Weather and time", "Weather", {{0, "auto", "Clear"}, {0, "overcast", "Overcast"}, {0, "rain", "Drizzle"}, {0, "downpour", "Downpour"}}, true});
  add({"graphics.time", "Weather and time", "Time of day", {{0, "auto", "Day"}, {0, "dawn", "Dawn"}, {0, "dusk", "Dusk"}, {0, "night", "Night"}, {0, "real", "Real time in the city"}}, true});
  add({"graphics.fog", "Weather and time", "Fog", two, true});
  // HUD layout
  add({"hidden", "HUD layout", "Display (key K)", {{0, nullptr, "Shown"}, {1, nullptr, "Hidden"}}, false, [] { setHidden(settings::get("hidden", 0.0) > 0); }});
  for (auto& e : ELEMENTS) { if (std::string(e.key) == "hud.time") add({e.key, "HUD layout", e.label, three, false, nullptr, [] { return yes(playMode() != "couch"); }}); else add({e.key, "HUD layout", e.label, two}); }
  add({"hud.size", "HUD layout", "Size", {{0.8, nullptr, "Small"}, {1, nullptr, "Normal"}, {1.35, nullptr, "Large"}, {2.2, nullptr, "TV"}}, false, [] { ui::size(settings::get("hud.size", 1.0)); }, nullptr, 1});
  add({"hud.position", "HUD layout", "Numbers at", {{0, "top", "Top"}, {0, "top_left", "Top left"}, {0, "top_right", "Top right"}, {0, "bottom", "Bottom"}, {0, "bottom_left", "Bottom left"}, {0, "bottom_right", "Bottom right"}}});
  add({"hud.order_at", "HUD layout", "Order card at", {{0, "top_left", "Top left"}, {0, "top_right", "Top right"}, {0, "bottom_left", "Bottom left"}, {0, "bottom_right", "Bottom right"}}});
  add({"hud.video", "HUD layout", "Room for a video", {{0, "off", "Off"}, {0, "top_left", "Top left"}, {0, "top_right", "Top right"}, {0, "bottom_left", "Bottom left"}, {0, "bottom_right", "Bottom right"}}, false, videoRoom});
  add({"hud.opacity", "HUD layout", "Panels", {{0, nullptr, "Clear"}, {0.4, nullptr, "Light"}, {0.8, nullptr, "Usual"}, {1, nullptr, "Solid"}}, false, [] { ui::opacity(settings::get("hud.opacity", 0.8)); }, nullptr, 2});
  add({"controls", "HUD layout", "Effort buttons", {{-1, nullptr, "When touched"}, {1, nullptr, "Always"}, {0, nullptr, "Never"}}});
  // Ride
  add({"units", "Ride", "Speed units", {{0, "auto", "Local"}, {0, "kmh", "km/h"}, {0, "mph", "mph"}}, false, [] { if (ride) ride->set_units(units()); }});
  add({"view", "Ride", "Camera", {{0, "chase", "Far behind"}, {0, "close", "Close behind"}, {0, "first", "Rider's eyes"}}, false, [] { if (ride) { const std::string v = settings::get("view", std::string("chase")); ride->set_view(v == "first" ? 0 : v == "close" ? 1 : 2); } }});   // free rider: three views
  add({"ride.free", "Ride", "Riding", {{1, nullptr, "Free"}, {0, nullptr, "On rails"}}, false, [] { if (ride) ride->set_free(settings::get("ride.free", 1.0) > 0); }});   // free rider
  add({"steering", "Ride", "Steering", {{0, nullptr, "By mode"}, {1, nullptr, "Hold to steer"}, {2, nullptr, "Pick at junctions"}}, false, [] { if (ride) ride->set_steering((int)settings::get("steering", 0.0)); }});
  add({"touch", "Ride", "Clicks are touches", two, false, nullptr, nullptr, 1});
  return t;
}
int at(const Option& o) {
  if (o.key == "graphics.scale") { const double v = scaleSetting(); for (size_t i = 0; i < o.choices.size(); i++) if (std::fabs(o.choices[i].v - v) < 0.051) return (int)i; return 1; }
  if (o.choices[0].s) { const std::string v = settings::get(o.key, std::string(o.choices[(size_t)o.def].s)); for (size_t i = 0; i < o.choices.size(); i++) if (v == o.choices[i].s) return (int)i; return o.def; }
  const double v = settings::get(o.key, o.choices[(size_t)o.def].v); for (size_t i = 0; i < o.choices.size(); i++) if (std::fabs(o.choices[i].v - v) < 1e-6) return (int)i; return o.def;
}
void set(const Option& o, int i) { const Choice& c = o.choices[(size_t)i]; if (c.s) settings::set(o.key, std::string(c.s)); else settings::set(o.key, c.v); if (o.now) o.now(); }
std::string shown(const Option& o) { const int i = at(o); std::string s = o.choices[(size_t)i].label; if (o.key == "graphics.scale" && !i) s = "Auto (now " + std::to_string((int)std::lround(scaleNow() * 100)) + " %)"; else if (i == 0 && o.autoIs) s += " (" + o.autoIs() + ")"; return s; }
}  // namespace app::options
