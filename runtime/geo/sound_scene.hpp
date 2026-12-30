#pragma once
// geo/sound_scene.hpp — PORT-ONLY (SOUND.md): what should be heard now. A picture of the ride goes in 5 times a second (World, filled by ride_port.cpp), a list of wanted sounds comes out
// (Want). Reads only; knows no mixer and no device: tests/sound_scene_test.cpp feeds it made-up rides. Levels are of clips evened out by tools/sound-bank.py (loops -24 dB, shots -21 dB).
// Calm is the rule: nothing starts loud, one-offs keep long gaps, and the same take never comes twice running.
#include "tile.hpp"
#include "tune.hpp"
#include <sstream>
#include <functional>
#include <map>
namespace snd {
TUNE(double, S_CLICK, .16); TUNE(double, S_CHAIN, .10); TUNE(double, S_TYRE, .30); TUNE(double, S_AIR, .30); TUNE(double, S_BRAKE, .16); TUNE(double, S_RATTLE, .22);
TUNE(double, S_CAR, 1); TUNE(double, S_IDLE, .22); TUNE(double, S_BED, .75); TUNE(double, S_CALL, .55); TUNE(double, S_WATER, .9); TUNE(double, S_BUSK, .9); TUNE(double, S_TRAIN, .8); TUNE(double, S_BELL, .5); TUNE(double, S_DOG, .35); TUNE(double, S_WINGS, .45);
TUNE(int, S_CARS_NEAR, 6);        // so many cars with a place of their own; the rest is the bed
TUNE(double, S_CAR_REACH, 90); TUNE(double, S_CAR_EDGE, 35); TUNE(double, S_BUSK_REACH, 55); TUNE(double, S_WATER_REACH, 90); TUNE(double, S_FALL_REACH, 110); TUNE(double, S_FOUNT_REACH, 60); TUNE(double, S_TRAIN_REACH, 90);
TUNE(double, S_ZONE_STAY, 6);     // s a new kind of area must last before the beds turn to it
TUNE(double, S_MUSIC_STAY, 90);   // s a song's kind of area must last before another song may come (nothing plays yet)
TUNE(double, S_OCEAN_BELT, 3790);   // m inland from the open sea's coast: a shore here is the ocean's, not the bay's
TUNE(double, S_SHORE_BAY, 90); TUNE(double, S_SHORE_RIVER, 45); TUNE(double, S_SHORE_FULL, 12);   // m from the water: no bay or river sound past this; full to FULL (they played as beds up to 240 m inland: "weird water noise that wasn't near water")
TUNE(double, S_AWAY, .8); TUNE(double, S_AWAY_GAP, 5); TUNE(double, S_PASS, .7); TUNE(double, S_PASS_GAP, 9); TUNE(double, S_HORN, .5); TUNE(double, S_HORN_GAP, 50); TUNE(double, S_HORN_BUSY, 4);   // a car pulls away; one is heard passing; a horn, only in traffic: levels and s between two
TUNE(double, S_DOG_GAP, 45); TUNE(double, S_WINGS_GAP, 14); TUNE(double, S_BELL_GAP, 40);
TUNE(double, S_CLICKS_M, .087);   // m between two clicks: a 2.1 m wheel, 24 notches
enum { G_BIKE = 1, G_STREET, G_NATURE, G_MUSIC, G_VOICES };   // (engine/app/sound_mix.hpp Group)

struct Ring { int kind = 0; std::vector<float> p; float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f; };
enum { A_PARK, A_WOOD, A_CEMETERY, A_WATER, A_SEA, A_SQUARE };
/** what the sounds need of a tile */
struct Places { std::vector<Ring> rings; std::vector<std::array<float, 3>> fountains; };
inline Places placesOf(const geo::TileData& t) {
  Places o; for (const auto& a : t.areas) {
    const std::string& k = a.kind; const int q = k == "park" || k == "garden" ? A_PARK : k == "wood" || k == "forest" ? A_WOOD : k == "cemetery" ? A_CEMETERY : k == "water" ? (a.sea ? A_SEA : A_WATER) : k == "sand" && a.sea ? A_SEA : k == "paved" ? A_SQUARE : -1; if (q < 0 || a.ring.size() < 6) continue;
    Ring r; r.kind = q; for (size_t i = 0; i + 1 < a.ring.size(); i += 2) { const float x = (float)a.ring[i], z = (float)a.ring[i + 1]; r.p.push_back(x); r.p.push_back(z); r.x0 = std::min(r.x0, x); r.x1 = std::max(r.x1, x); r.z0 = std::min(r.z0, z); r.z1 = std::max(r.z1, z); } o.rings.push_back(std::move(r));
  }
  for (const auto& f : t.furniture) if (f.kind == "fountain") o.fountains.push_back({(float)f.x, (float)f.z, f.wallace ? 1.f : 0.f}); return o;
}
/** m to the ring, 0 inside, and the nearest point of it */
inline double toRing(const Ring& r, double x, double z, double& nx, double& nz, double most) {
  if (x < r.x0 - most || x > r.x1 + most || z < r.z0 - most || z > r.z1 + most) return 1e9; bool in = false; double best = 1e18; const size_t n = r.p.size() / 2;
  for (size_t i = 0, j = n - 1; i < n; j = i++) {
    const double ax = r.p[2 * j], az = r.p[2 * j + 1], bx = r.p[2 * i], bz = r.p[2 * i + 1], ex = bx - ax, ez = bz - az; if ((az > z) != (bz > z) && x < ax + ex * (z - az) / ez) in = !in;
    const double l = ex * ex + ez * ez, u = l > 0 ? std::clamp(((x - ax) * ex + (z - az) * ez) / l, 0.0, 1.0) : 0, px = ax + ex * u, pz = az + ez * u, d = (px - x) * (px - x) + (pz - z) * (pz - z); if (d < best) { best = d; nx = px; nz = pz; }
  }
  if (in) { nx = x; nz = z; return 0; } return std::sqrt(best);
}
struct Mover { uint64_t id = 0; double x = 0, y = 0, z = 0, heading = 0, speed = 0; int kind = 0; bool still = false; };   // cars: 0 car 1 bus or lorry 2 motorbike; trains: 0 tram 1 cable car 2 metro; dogs: 0 small 1 large; buskers: people.hpp What
struct BirdsNear { std::string name; double x = 0, y = 0, z = 0; int n = 0, flying = 0; uint64_t id = 0; };
struct World {
  std::string city, water = "river"; std::array<double, 3> ocean{0, 0, 0}; double t = 0, x = 0, y = 0, z = 0, speed = 0, heading = 0, width = 6; std::string surface, streetKind; bool coasting = false, working = false, braking = false, tunnel = false, night = false, aboard = false, park = false;
  std::vector<Mover> cars, dogs, trains, busks; std::vector<BirdsNear> birds; std::vector<const Places*> places; std::function<std::pair<double, double>(double, double)> xz;   // lat, lon -> the map
};
struct Want {
  uint64_t key = 0; std::string clip; int group = G_STREET; float level = 0, pitch = 1, fadeIn = .4f, fadeOut = .8f; bool loop = true, placed = false, wide = false; double x = 0, y = 0, z = 0, vx = 0, vz = 0; float delay = 0;   // wide: a bed, the clip twice over, left and right
};
struct Zone { std::string name; std::vector<std::pair<std::string, double>> beds, calls; std::string music; };
struct Spot { std::string clip, city, name; double lat = 0, lon = 0, level = 1, every = 0, last = -1e9, x = 0, z = 0; bool put = false; };
class Scene {
 public:
  std::map<std::string, Zone> zones; std::vector<Spot> spots; std::string zone; std::function<bool(const std::string&)> has; std::string musicArea; int complaints = 0;
  void conf(const std::string& text) {
    zones.clear(); spots.clear(); std::istringstream in(text); std::string l; auto pairs = [](const std::string& s) { std::vector<std::pair<std::string, double>> o; std::istringstream q(s); std::string w; while (q >> w) { const size_t e = w.find('='); if (e != std::string::npos) o.push_back({w.substr(0, e), std::atof(w.c_str() + e + 1)}); } return o; };
    while (std::getline(in, l)) {
      l = l.substr(0, l.find('#')); std::istringstream q(l); std::string w; if (!(q >> w)) continue;
      if (w == "zone") { Zone z; q >> z.name; std::vector<std::string> f; std::istringstream b(l); std::string c; while (std::getline(b, c, '|')) f.push_back(c); if (f.size() > 1) z.beds = pairs(f[1]); if (f.size() > 2) z.calls = pairs(f[2]); if (f.size() > 3) { const size_t e = f[3].find('='); if (e != std::string::npos) z.music = tune::trim(f[3].substr(e + 1)); } zones[z.name] = z; }
      else if (w == "spot") { Spot s; q >> s.clip >> s.city >> s.lat >> s.lon >> s.level >> s.every; std::getline(q, s.name); s.name = tune::trim(s.name); spots.push_back(s); } else complaints++;
    }
  }
  void look(const World& w, std::vector<Want>& out) {
    out.clear(); const double dt = last_ < 0 ? .2 : std::clamp(w.t - last_, 0.0, 1.0); last_ = w.t; if (w.t >= slow_) { slow_ = w.t + 1; around(w); }
    if (!w.aboard) bike(w, out, dt); beds(w, out); cars(w, out); water(w, out); others(w, out);
  }
  double nearWater() const { return waterD_; }
 private:
  double last_ = -1, slow_ = 0, zoneAt_ = 0, waterD_ = 1e9, wx_ = 0, wz_ = 0, seaD_ = 1e9, sx_ = 0, sz_ = 0, busy_ = 0, clicks_ = 0, rattle_ = 0, dogAt_ = -99, wingsAt_ = -99, bellAt_ = -99, brakeAt_ = -99, musicAt_ = -1e9; std::string next_; double nextAt_ = 0; bool brakeWas_ = false;
  std::map<std::string, double> callAt_; std::map<uint64_t, double> dogs_, flew_; std::map<uint64_t, bool> stood_, halted_; double awayAt_ = -99, passAt_ = 0, hornAt_ = 0; std::vector<uint64_t> near_; uint32_t seed_ = 7; std::vector<std::array<double, 4>> founts_;
  double rnd() { seed_ = seed_ * 1664525u + 1013904223u; return (seed_ >> 8) / 16777216.0; }
  static uint64_t key(int what, uint64_t id) { return (uint64_t)what << 48 ^ id; }
  double shore(double most) const { const double d = std::min(waterD_, seaD_); return std::clamp((most - d) / (most - S_SHORE_FULL), 0.0, 1.0); }
  static double sq(double v) { return v * v; }
  bool have(const std::string& c) const { return !has || has(c); }
  Want shot(const std::string& c, int g, double level) { Want q; q.clip = c; q.group = g; q.level = (float)(level * (.8 + .4 * rnd())); q.pitch = (float)(.96 + .08 * rnd()); q.loop = false; q.fadeIn = .012f; return q; }
  static void at(Want& q, double x, double y, double z) { q.placed = true; q.x = x; q.y = y; q.z = z; }
  void around(const World& w) {
    double parkD = 1e9, woodD = 1e9, cemD = 1e9, sqD = 1e9; waterD_ = seaD_ = 1e9; founts_.clear();
    for (const Places* p : w.places) {
      for (const Ring& r : p->rings) { double nx = 0, nz = 0; const double d = toRing(r, w.x, w.z, nx, nz, r.kind == A_SEA ? 260 : 60); if (d > 1e8 || (r.kind == A_SQUARE && std::min(r.x1 - r.x0, r.z1 - r.z0) < 35)) continue; if (r.kind == A_WATER) { const bool pond = std::max(r.x1 - r.x0, r.z1 - r.z0) < 60; if (!pond && d < waterD_) waterD_ = d, wx_ = nx, wz_ = nz; } else if (r.kind == A_SEA) { if (d < seaD_) seaD_ = d, sx_ = nx, sz_ = nz; } else { double& o = r.kind == A_PARK ? parkD : r.kind == A_WOOD ? woodD : r.kind == A_CEMETERY ? cemD : sqD; o = std::min(o, d); } }
      for (const auto& f : p->fountains) if (std::hypot(f[0] - w.x, f[1] - w.z) < S_WATER_REACH) founts_.push_back({f[0], w.y, f[1], f[2]});
    }
    if (w.ocean[1] < w.ocean[2] && w.z > w.ocean[1] && w.z < w.ocean[2]) { const double d = std::max(0.0, w.x - w.ocean[0]); if (d < 260 && d < seaD_) seaD_ = d, sx_ = w.ocean[0], sz_ = w.z; }   // (the open sea is no area of the tiles: Ocean Beach runs straight north)
    double b = 0; for (const Mover& c : w.cars) { const double d = std::hypot(c.x - w.x, c.z - w.z); if (d < 130) b += (c.still ? .35 : .5 + c.speed / 14) * (1 - d / 130); } busy_ += (b - busy_) * .15;   // the traffic round here, seen over some seconds
    const bool bay = w.water == "bay", atSea = w.ocean[1] < w.ocean[2] && w.x < w.ocean[0] + S_OCEAN_BELT; const std::string now = w.tunnel ? "tunnel" : atSea && seaD_ < 240 ? "ocean" : seaD_ < S_SHORE_BAY ? "bay" : waterD_ < S_SHORE_RIVER && !(bay && (parkD < 3 || w.park)) ? (bay ? "bay" : "river") : woodD < 3 ? "wood" : cemD < 3 ? "cemetery" : parkD < 3 || w.park ? "park" : sqD < 3 ? "square" : w.width > 11 || busy_ > 9 ? "avenue" : w.width > 6.5 || busy_ > 3 ? "street" : "lane";
    if (zone.empty()) zone = now, zoneAt_ = w.t; if (now != next_) next_ = now, nextAt_ = w.t; if (next_ != zone && w.t - nextAt_ >= S_ZONE_STAY) zone = next_, zoneAt_ = w.t;
    if (auto z = zones.find(zone); z != zones.end() && !z->second.music.empty() && z->second.music != musicArea && w.t - musicAt_ >= S_MUSIC_STAY) musicArea = z->second.music, musicAt_ = w.t;
  }
  void bike(const World& w, std::vector<Want>& out, double dt) {
    const double v = w.speed; if (v < .3) { brakeWas_ = false; return; } const double go = std::min(1.0, v / 7); auto loop = [&](int k, const char* c, double l, double p) { if (l > .004 && have(c)) { Want q; q.key = key(1, (uint64_t)k); q.clip = c; q.group = G_BIKE; q.level = (float)l; q.pitch = (float)p; q.fadeIn = q.fadeOut = .5f; out.push_back(q); } };
    const std::string& s = w.surface; const bool setts = s == "cobblestone" || s == "sett" || s == "brick", loose = s == "gravel" || s == "sand", soft = s == "dirt" || s == "grass" || s == "earth";
    loop(1, "tyre.smooth", S_TYRE * go * (loose ? .2 : soft ? .3 : setts ? .9 : .55), .75 + .35 * go); if (loose) loop(2, "tyre.loose", S_TYRE * go * .8, .8 + .3 * go); if (soft) loop(3, "tyre.earth", S_TYRE * go * .8, .8 + .3 * go);
    loop(4, "air", S_AIR * std::min(1.2, sq(v / 11)), .8 + .03 * v); if (w.working) loop(5, "chain", S_CHAIN * std::min(1.0, v / 5), .85 + .02 * v);
    if (setts && have("rattle")) { rattle_ += v * dt; const double gap = 1.7; for (double first = rattle_; rattle_ > gap; rattle_ -= gap) { Want q = shot("rattle", G_BIKE, S_RATTLE * go); q.delay = (float)std::max(0.0, dt - (rattle_ - gap) / v); (void)first; out.push_back(q); } }
    if (w.coasting && v > 1 && have("click")) {   // a real wheel makes 80 a second at 25 km/h; here at most 24, softer as they come faster
      clicks_ += v * dt; const double gap = std::max((double)S_CLICKS_M, v * .042); int n = 0; while (clicks_ > gap && n++ < 6) { clicks_ -= gap; Want q = shot("click", G_BIKE, S_CLICK * (v > 6 ? .7 : 1)); q.fadeIn = .003f; q.delay = (float)std::max(0.0, dt - clicks_ / v); out.push_back(q); } if (n > 6) clicks_ = 0;
    } else clicks_ = 0;
    if (w.braking && !brakeWas_ && v > 3 && w.t - brakeAt_ > 12 && have("brake")) { brakeAt_ = w.t; Want q = shot("brake", G_BIKE, S_BRAKE); q.fadeIn = .12f; out.push_back(q); } brakeWas_ = w.braking;
  }
  void beds(const World& w, std::vector<Want>& out) {
    const auto z = zones.find(zone); if (z == zones.end()) return; const double gust = .82 + .18 * std::sin(w.t * .071) * std::sin(w.t * .0213 + 1), most = std::clamp(.35 + busy_ / 10, .35, 1.15);
    for (const auto& b : z->second.beds) if (have(b.first)) { const bool cars = b.first == "bed.city"; Want q; q.key = key(2, std::hash<std::string>{}(b.first) & 0xffffffff); q.clip = b.first; q.group = b.first.rfind("bed.", 0) == 0 ? G_STREET : G_NATURE; const double night = w.night ? (b.first == "birds" ? .12 : cars ? .6 : .85) : 1; q.level = (float)(S_BED * b.second * (cars ? most : b.first == "leaves" ? gust : b.first == "waves" ? std::clamp(1.15 - seaD_ / 260, .2, 1.0) * gust : b.first == "waves.soft" ? shore(S_SHORE_BAY) * gust : b.first == "river" ? shore(S_SHORE_RIVER) : 1) * night); q.fadeIn = 5; q.fadeOut = 6; q.wide = true; out.push_back(q); }
    for (const auto& c : z->second.calls) if (have(c.first)) {
      auto& next = callAt_[c.first]; if (next == 0) next = w.t + c.second * (.15 + rnd()); if (w.t < next) continue; next = w.t + c.second * (.55 + .9 * rnd()); if (w.night && c.first != "gull" && c.first != "duck") continue;
      const double a = rnd() * 6.283185, d = c.first == "crow" || c.first == "gull" || c.first == "swift" ? 25 + 30 * rnd() : 9 + 16 * rnd(); Want q = shot(c.first, G_NATURE, S_CALL); q.fadeIn = .06f; at(q, w.x + d * std::sin(a), w.y + 5 + 8 * rnd(), w.z + d * std::cos(a)); out.push_back(q);
    }
  }
  void cars(const World& w, std::vector<Want>& out) {   // the bed is all the traffic; these few pass by. Who has a place keeps it until somebody is clearly nearer
    struct C { double s; const Mover* m; }; std::vector<C> c; for (const Mover& m : w.cars) { const double d = std::hypot(m.x - w.x, m.z - w.z); if (d > S_CAR_REACH) continue; const bool had = std::find(near_.begin(), near_.end(), m.id) != near_.end(); c.push_back({d * (had ? .7 : 1) + (m.still ? 14 : 0), &m}); }
    std::sort(c.begin(), c.end(), [](const C& a, const C& b) { return a.s < b.s; }); if ((int)c.size() > S_CARS_NEAR) c.resize((size_t)S_CARS_NEAR); near_.clear(); int idle = 0;
    for (const C& q : c) {
      const Mover& m = *q.m; near_.push_back(m.id); const double d = std::hypot(m.x - w.x, m.z - w.z), edge = std::clamp((S_CAR_REACH - d) / S_CAR_EDGE, 0.0, 1.0), x = m.x, z = m.z; Want o; o.group = G_STREET; at(o, x, m.y + .5, z); o.fadeIn = .7f; o.fadeOut = .9f;
      if (m.still || m.speed < .6) { if (idle++ > 1) continue; o.key = key(4, m.id); o.clip = "car.idle"; o.level = (float)(S_IDLE * edge); o.pitch = (float)((m.kind == 1 ? .7 : 1) * (.94 + .12 * ((m.id * 37 % 100) / 100.0))); }
      else { o.key = key(3, m.id); o.clip = m.kind == 1 ? "bus.roll" : m.kind == 2 ? "moto.roll" : "car.roll"; o.level = (float)(S_CAR * edge * (.25 + .75 * std::min(1.0, m.speed / 13)) * (m.kind == 2 ? .6 : 1)); o.pitch = (float)((.72 + .034 * m.speed) * (.95 + .1 * ((m.id * 37 % 100) / 100.0))); o.vx = m.speed * std::sin(m.heading); o.vz = m.speed * std::cos(m.heading); }
      if (have(o.clip)) out.push_back(o);
      const bool stands = m.still || m.speed < .6; bool& stood = halted_[m.id]; if (stood && !stands && m.kind == 0 && d < 45 && w.t - awayAt_ > S_AWAY_GAP && have("car.away")) { awayAt_ = w.t; Want a = shot("car.away", G_STREET, S_AWAY); a.fadeIn = .1f; a.vx = o.vx; a.vz = o.vz; at(a, x, m.y + .5, z); out.push_back(a); } stood = stands;
    }
    if (halted_.size() > 300) halted_.clear();
    if (c.empty()) return; const Mover& m = *c[(size_t)(rnd() * c.size()) % c.size()].m;   // (what the loops lack: a real car going by, a horn)
    if (m.kind == 0 && m.speed > 4 && w.t >= passAt_ && have("car.pass")) { passAt_ = w.t + S_PASS_GAP * (.6 + rnd()); Want a = shot("car.pass", G_STREET, S_PASS); a.fadeIn = .4f; at(a, m.x, m.y + .5, m.z); out.push_back(a); }
    if (busy_ > S_HORN_BUSY && m.kind != 2 && !w.night && w.t >= hornAt_ && have("horn")) { if (hornAt_ > 0) { Want a = shot("horn", G_STREET, S_HORN); at(a, m.x, m.y + 1, m.z); out.push_back(a); } hornAt_ = w.t + S_HORN_GAP * (.5 + rnd()); }
  }
  void water(const World& w, std::vector<Want>& out) {
    auto put = [&](uint64_t k, const std::string& c, double x, double y, double z, double reach, double level, int g = G_NATURE) { const double d = std::hypot(x - w.x, z - w.z); if (d > reach || !have(c)) return; Want q; q.key = key(5, k); q.clip = c; q.group = g; q.level = (float)(level * std::clamp((reach - d) / (reach * .4), 0.0, 1.0)); q.fadeIn = q.fadeOut = 2; at(q, x, y, z); out.push_back(q); };
    std::sort(founts_.begin(), founts_.end(), [&](const auto& a, const auto& b) { return sq(a[0] - w.x) + sq(a[2] - w.z) < sq(b[0] - w.x) + sq(b[2] - w.z); });
    for (size_t i = 0; i < founts_.size() && i < 2; i++) { const auto& f = founts_[i]; put((uint64_t)((int64_t)(f[0] * 2) * 100003 + (int64_t)(f[2] * 2)) & 0xffffffffffull, f[3] > 0 ? "fountain.small" : "fountain", f[0], f[1], f[2], f[3] > 0 ? 25 : (double)S_WATER_REACH, S_WATER * (f[3] > 0 ? .4 : .55)); }
    if (zone == "river" && waterD_ < 30) put(1, "quay", wx_, w.y - 2, wz_, 30, S_WATER * .4);
    for (size_t i = 0; i < spots.size(); i++) {
      Spot& s = spots[i]; if (s.city != w.city || !w.xz) continue; if (!s.put) { const auto p = w.xz(s.lat, s.lon); s.x = p.first; s.z = p.second; s.put = true; } const double d = std::hypot(s.x - w.x, s.z - w.z);
      if (s.every <= 0) { put(100 + i, s.clip, s.x, w.y, s.z, s.clip == "sealions" ? 220 : s.clip.rfind("fountain", 0) == 0 ? (s.clip == "fountain" ? (double)S_FOUNT_REACH : 25.0) : (double)S_FALL_REACH, S_WATER * s.level); continue; }
      const double reach = s.clip == "foghorn" ? 4000 : 700; if (d > reach || w.t - s.last < s.every || w.t < 12 + 5 * (double)(i % 4) || !have(s.clip)) continue; if (s.last < -1e8 && rnd() > .06) continue; s.last = w.t; Want q = shot(s.clip, G_STREET, S_BELL * s.level); q.pitch = 1; q.fadeIn = .3f; at(q, s.x, w.y + 40, s.z); out.push_back(q);
    }
  }
  void others(const World& w, std::vector<Want>& out) {
    const Mover* bk = nullptr; double bd = S_BUSK_REACH; for (const Mover& b : w.busks) { const double d = std::hypot(b.x - w.x, b.z - w.z); if (d < bd && b.kind >= 0 && b.kind < 3) bd = d, bk = &b; }
    if (bk) { static const char* I[] = {"busk.guitar", "busk.accordion", "busk.trumpet"}; Want q; q.key = key(6, bk->id); q.clip = I[bk->kind]; q.group = G_STREET; q.level = (float)(S_BUSK * std::clamp((S_BUSK_REACH - bd) / 25, 0.0, 1.0)); q.fadeIn = 1.5f; q.fadeOut = 2; at(q, bk->x, bk->y + 1.2, bk->z); if (have(q.clip)) out.push_back(q); }
    int trains = 0; for (const Mover& m : w.trains) {
      const double d = std::hypot(m.x - w.x, m.z - w.z); if (d > S_TRAIN_REACH || trains >= 2) continue; const double edge = std::clamp((S_TRAIN_REACH - d) / 40, 0.0, 1.0); Want q; q.group = G_STREET; q.fadeIn = q.fadeOut = 1.2f; at(q, m.x, m.y + 1, m.z); q.vx = m.speed * std::sin(m.heading); q.vz = m.speed * std::cos(m.heading); bool& stood = stood_[m.id];
      if (m.speed > .5) { trains++; q.key = key(7, m.id); q.clip = m.kind == 1 ? "cable.roll" : m.kind == 2 ? "metro.roll" : "tram.roll"; q.level = (float)(S_TRAIN * edge * (.3 + .7 * std::min(1.0, m.speed / 9))); q.pitch = (float)(.85 + .015 * m.speed); if (have(q.clip)) out.push_back(q);
        if (stood && m.kind != 2 && d < 60 && w.t - bellAt_ > S_BELL_GAP) { bellAt_ = w.t; Want b = shot(m.kind == 1 ? "cable.bell" : "tram.bell", G_STREET, S_TRAIN * .6); b.pitch = 1; b.fadeIn = .05f; at(b, m.x, m.y + 2, m.z); if (have(b.clip)) out.push_back(b); } stood = false; }
      else { stood = true; if (m.kind == 1) { q.key = key(8, m.id); q.clip = "cable.hum"; q.level = (float)(S_TRAIN * .35 * edge); if (have(q.clip)) out.push_back(q); } }
    }
    if (stood_.size() > 200) stood_.clear(); if (dogs_.size() > 400) dogs_.clear(); if (flew_.size() > 400) flew_.clear();
    if (w.t - dogAt_ > S_DOG_GAP) for (const Mover& m : w.dogs) { const double d = std::hypot(m.x - w.x, m.z - w.z); if (d > 7 || d < 1.5 || dogs_.count(m.id)) continue; dogs_[m.id] = w.t; if (rnd() > .4) continue; dogAt_ = w.t; Want q = shot(m.kind ? "dog.large" : "dog.small", G_STREET, S_DOG); q.fadeIn = .03f; at(q, m.x, m.y + .4, m.z); if (have(q.clip)) out.push_back(q); break; }
    for (const BirdsNear& b : w.birds) { double& f = flew_[b.id]; const bool up = b.flying >= 2 && b.flying > f; f = b.flying; if (!up || w.t - wingsAt_ < S_WINGS_GAP || std::hypot(b.x - w.x, b.z - w.z) > 22 || !have("wings")) continue; wingsAt_ = w.t; Want q = shot("wings", G_NATURE, S_WINGS); q.fadeIn = .04f; at(q, b.x, b.y + 1, b.z); out.push_back(q); }
  }
};
}  // namespace snd
