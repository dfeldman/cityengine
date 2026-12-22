// app/ui/options.cpp — see options.hpp
#include "options.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "app.hpp"
#include "engine/gd.hpp"
#include "quality.h"
#include "ride_port.h"
#include "settings.hpp"
#include "sky_port.h"
#include "ui.hpp"
#include "viewport_aa.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
EM_JS(int, web_phone, (), { return navigator.maxTouchPoints > 1 && Math.min(screen.width, screen.height) <= 500 ? 1 : 0; });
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
    {"shadows", "Picture", "Shadows on the ground", true, {{"blobs", 1}, {"leafShade", 1}, {"lmShadow", 1}}, ON(c.leafShade || c.lmShadow)},
    {"glow", "Picture", "Glow of bright lights", false, {{"glow", 1}}, ON(c.glow)},
    {"grade", "Picture", "Colour grading", false, {{"grade", 1}}, ON(c.grade)},
    {"film", "Picture", "Film colour", false, {{"film", 1}}, ON(c.film)},
    {"vignette", "Picture", "Vignette", false, {{"vignette", 1}}, ON(c.vignette)},
    {"grain", "Picture", "Film grain", false, {{"grain", 1}}, ON(c.grain)},
    {"grass", "Picture", "Detailed grass", true, {{"grass", 2}}, ON(c.grass > 1)},
    {"grass_near", "Picture", "Blades of grass by the road", true, {{"grassNear", 2}}, ON(c.grassNear > 0 || (c.grassNear < 0 && c.grass > 1))},
    {"interiors", "Picture", "Rooms behind shop windows", true, {{"shopInteriors", 1}}, ON(c.shopInteriors)},
    {"trees", "World", "Trees", true, {{"trees", 1}}, ON(c.trees)},
    {"plants", "World", "Plants and flower beds", true, {{"plants", 1}}, ON(c.plants)},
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
    {"far_city", "World", "Far city", true, {{"farMass", 1}, {"farClusters", 1}, {"fringe", 1}}, ON(c.farMass)},
  };
  return s;
}
/** between Low and High: the desktop's city, nearer in, without its dearest pixels (this port's own; tier.ts's middle tier is a phone's) */
static gq::Cfg medium() {
  gq::Cfg c; c.name = "medium"; c.viewRing = 2; c.midRing = 5; c.crowdRange = 85; c.carFar = 80; c.carFarNight = 120; c.parkedRange = 140; c.lodThreshold = 7; c.msaa = 2; c.grassNear = 0; c.shopInteriors = false; c.glowLevels = 0x1C; c.farMass = 0; c.cafeDinerRange = 90; c.entertainerRange = 100; c.blobRange = 100; c.leafNear = 25; c.leafFar = 70; c.dogMax = 12; c.birdDraw = 70; return c;
}
/** the preset, then the switches, then the command line's own fields */
static gq::Cfg wanted() {
  gq::Cfg c = gq::build(); const std::string q = settings::get("graphics.quality", "auto"); const bool asked = given("--quality") || std::getenv("GP_QUALITY");
  if (!asked) { if (q == "low") c = gq::mobile(); else if (q == "medium") c = medium(); else if (q == "high") c = gq::Cfg();
#ifdef __EMSCRIPTEN__
    else if (web_phone()) c = gq::mobile();
#endif
  }
  preset = c;
  for (auto& s : switches()) { const double v = num(s.key); if (v < 0 || (v > 0 && s.on(c))) continue; for (auto& f : s.fields) gq::setField(c, f.first, v > 0 ? f.second : 0); }
  if (const double v = num("msaa"); v >= 0) c.msaa = (int)v; if (const double v = num("view_ring"); v > 0) c.viewRing = (int)v; if (const double v = num("detail"); v > 0) c.lodThreshold = v;
  if (const double v = num("distance"); v > 0) { c.crowdRange *= v; c.carFar *= v; c.carFarNight *= v; c.parkedRange *= v; }
  for (const String& a : OS::get_singleton()->args) if (a.s.rfind("--q.", 0) == 0) { const size_t e = a.s.find('='); if (e != std::string::npos) gq::setField(c, a.s.substr(4, e - 4), std::atof(a.s.c_str() + e + 1)); }
  return c;
}
static void environment(const char* name, const char* value) { if (value) setenv(name, value, 1); else unsetenv(name); }
static std::string rideValues() { std::string s; for (auto& o : all()) if (o.ride) s += std::to_string(at(o)) + ","; return s; }

// ---- the render resolution ----
static double autoScale = 1; static double scaleSetting() { return num("scale", WEB || preset.mobile ? 0 : 1); }
static Viewport* root() { return SceneTree::get()->root; }
static bool scaleGiven() { return given("--q.scale3d") || args().test; }
double scaleNow() { return root()->scale3d; }
static void applyScale() { if (scaleGiven()) return; const double v = scaleSetting(); root()->set_scaling_3d_scale((float)(v > 0 ? std::clamp(v, 0.5, 1.0) : autoScale)); }
void configure() {
  static const bool time = std::getenv("GP_TIME"), weather = std::getenv("GP_WEATHER"), fog = std::getenv("GP_FOG"); const std::string t = settings::get("graphics.time", "auto"), w = settings::get("graphics.weather", "auto");
  if (!time) environment("GP_TIME", t == "auto" ? nullptr : t.c_str()); if (!weather) environment("GP_WEATHER", w == "auto" ? nullptr : w.c_str()); if (!fog) environment("GP_FOG", num("fog", 1) == 0 ? "0" : nullptr);
  gq::cfg() = wanted(); autoScale = std::clamp(gq::cfg().scale3d, 0.5, 1.0); applyScale(); startedWith = rideValues();
}
void started() { applyScale(); }   // (RidePort::start has set the preset's own)
bool pending() { return rideValues() != startedWith; }
int crowd(int usual) { const double v = num("people"); return v < 0 ? usual : (int)v; }
int traffic(int usual) { const double v = num("traffic"); return v < 0 ? usual : (int)v; }
/** the fields read every frame, into the running ride; the rest wait for the restart (the tile workers read them) */
static void live() {
  const gq::Cfg w = wanted(); gq::Cfg& c = gq::cfg(); c.glow = w.glow; c.grade = w.grade; c.film = w.film; c.vignette = w.vignette; c.grain = w.grain; c.msaa = w.msaa; c.crowdRange = w.crowdRange; c.carFar = w.carFar; c.carFarNight = w.carFarNight; c.parkedRange = w.parkedRange; c.lodThreshold = w.lodThreshold;
  if (sky) sky->post(); applyViewportAA(root()); if (ride && ride->get_lod()) { ride->set_lod_threshold(c.lodThreshold); root()->set_mesh_lod_threshold((float)c.lodThreshold); }
}
constexpr double WANT_FPS = 60, LOW_FPS = 54, FULL_FPS = 58.5, LOOK_S = 2, SETTLE_S = 1.5, NOTCH = 0.1, UP_FIRST_S = 12, UP_MOST_S = 400, CPU_SHARE = 0.85, GAIN = 1.04;
void tick(double dt, double cpuMs, bool playing) {
  static double t = 0, n = 0, sum = 0, cpu = 0, still = 0, goodFor = 0, upAfter = UP_FIRST_S, before = 0; static int downs = 0; static bool raised = false; if (scaleGiven() || scaleSetting() > 0) return; if (!playing || dt > 0.25) { t = n = sum = cpu = 0; still = SETTLE_S; return; }
  if ((still -= dt) > 0) return; t += dt; n++; sum += dt; cpu += cpuMs; if (t < LOOK_S) return; const double fps = n / sum, busy = cpu / n / (1000 * sum / n), most = std::clamp(gq::cfg().scale3d, 0.5, 1.0); t = n = sum = cpu = 0;
  auto go = [&](double s) { autoScale = std::clamp(std::round(s * 10) / 10, 0.5, most); still = SETTLE_S; applyScale(); };
  if (fps < LOW_FPS) {
    goodFor = 0; if (raised) { raised = false; upAfter = std::min(UP_MOST_S, upAfter * 2); }
    if (busy > CPU_SHARE) return;   // it is the processor: fewer pixels would not help
    if (downs >= 2 && fps < before * GAIN) { downs = -15; go(autoScale + 2 * NOTCH); return; }   // two notches bought nothing (a slow display, a page held at 30): give them back, and leave it for half a minute
    if (downs < 0) { downs++; return; } if (autoScale > 0.5) { if (!downs) before = fps; downs++; go(autoScale - NOTCH); }
  } else { downs = std::min(downs, 0); if (fps >= FULL_FPS && autoScale < most && (goodFor += LOOK_S) >= upAfter) { goodFor = 0; raised = true; go(autoScale + NOTCH); } }
}

// ---- the table ----
bool imperial(const std::string& region) { const std::string u = settings::get("units", "auto"); return u == "mph" || (u != "kmh" && region != "paris"); }
bool clock(const std::string& mode) { const double v = settings::get("clock", -1.0); return v < 0 ? mode != "couch" : v > 0; }
static std::string yes(bool b) { return b ? "on" : "off"; }
const std::vector<const char*>& groups() { static const std::vector<const char*> g = {"Display", "Picture", "World", "Controls"}; return g; }
std::vector<Option>& all() {
  static std::vector<Option> t; if (!t.empty()) return t; auto add = [&](Option o) { t.push_back(std::move(o)); }; const std::vector<Choice> three = {{-1, nullptr, "Auto"}, {1, nullptr, "On"}, {0, nullptr, "Off"}};
  add({"units", "Display", "Speed units", {{0, "auto", "Local"}, {0, "kmh", "km/h"}, {0, "mph", "mph"}}});
  add({"clock", "Display", "Riding time", {{-1, nullptr, "Auto"}, {1, nullptr, "On"}, {0, nullptr, "Off"}}, false, nullptr, [] { return yes(settings::get("mode", std::string("couch")) != "couch"); }});
  add({"view", "Display", "View", {{0, "chase", "Behind the rider"}, {0, "first", "Rider's eyes"}}, false, [] { if (ride) ride->firstPerson = settings::get("view", std::string("chase")) == "first"; }});
  add({"size", "Display", "Size of the display", {{0.8, nullptr, "Small"}, {1, nullptr, "Usual"}, {1.3, nullptr, "Large"}, {1.6, nullptr, "Largest"}}, false, [] { ui::size(settings::get("size", 1.0)); }, nullptr, 1});
  add({"graphics.quality", "Picture", "Quality", {{0, "auto", "Auto"}, {0, "low", "Low"}, {0, "medium", "Medium"}, {0, "high", "High"}}, true});
  { std::vector<Choice> c = {{0, nullptr, "Auto (keeps 60 fps)"}}; for (int p = 100; p >= 50; p -= 10) c.push_back({p / 100.0, nullptr, std::to_string(p) + " %"}); add({"graphics.scale", "Picture", "Render resolution", c, false, applyScale, nullptr, -1}); }
  add({"graphics.msaa", "Picture", "Smooth edges (MSAA)", {{-1, nullptr, "Auto"}, {0, nullptr, "Off"}, {2, nullptr, WEB ? "On (4x)" : "2x"}, {4, nullptr, "4x"}}, false, live, [] { return preset.msaa ? std::to_string(preset.msaa) + "x" : std::string("off"); }});
  if (WEB) t.back().choices.erase(t.back().choices.begin() + 2);   // (WebGL has no 2x worth the name: render.cpp takes 4)
  add({"graphics.detail", "Picture", "Detail of far models", {{-1, nullptr, "Auto"}, {2, nullptr, "Fine"}, {4, nullptr, "Usual"}, {12, nullptr, "Coarse"}}, false, live});
  add({"graphics.time", "Picture", "Time of day", {{0, "auto", "Auto"}, {0, "dawn", "Dawn"}, {0, "day", "Day"}, {0, "dusk", "Dusk"}, {0, "night", "Night"}}, true});
  add({"graphics.weather", "Picture", "Weather", {{0, "auto", "Auto"}, {0, "clear", "Clear"}, {0, "overcast", "Overcast"}, {0, "rain", "Rain"}}, true});
  add({"graphics.fog", "Picture", "Fog", {{1, nullptr, "On"}, {0, nullptr, "Off"}}, true});
  add({"graphics.view_ring", "World", "City drawn in full, each way", {{-1, nullptr, "Auto"}, {1, nullptr, "1 tile"}, {2, nullptr, "2 tiles"}, {3, nullptr, "3 tiles"}, {4, nullptr, "4 tiles"}}, true, nullptr, [] { return std::to_string(preset.viewRing); }});
  add({"graphics.distance", "World", "People and cars seen from", {{-1, nullptr, "Auto"}, {0.5, nullptr, "Half as far"}, {1.5, nullptr, "Half as far again"}, {2, nullptr, "Twice as far"}}, false, live});
  add({"graphics.people", "World", "People", {{-1, nullptr, "Auto"}, {0, nullptr, "None"}, {1, nullptr, "Some"}, {2, nullptr, "Busy"}, {3, nullptr, "Crowded"}}, true, nullptr, [] { return std::string("some"); }});
  add({"graphics.traffic", "World", "Traffic", {{-1, nullptr, "Auto"}, {0, nullptr, "None"}, {1, nullptr, "Some"}, {2, nullptr, "Busy"}, {3, nullptr, "Dense"}}, true, nullptr, [] { return std::string("dense"); }});
  for (auto& s : switches()) { const auto on = s.on; add({std::string("graphics.") + s.key, s.group, s.label, three, s.ride, s.ride ? std::function<void()>() : std::function<void()>(live), [on] { return yes(on(preset)); }}); }
  add({"steering", "Controls", "Steering", {{0, nullptr, "Auto"}, {1, nullptr, "Hold to steer"}, {2, nullptr, "Pick at junctions"}}, false, [] { if (ride) ride->set_steering((int)settings::get("steering", 0.0)); }});
  add({"controls", "Controls", "Effort buttons", {{-1, nullptr, "When touched"}, {1, nullptr, "Always"}, {0, nullptr, "Never"}}});
  add({"touch", "Controls", "Clicks are touches", {{0, nullptr, "Off"}, {1, nullptr, "On"}}});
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
