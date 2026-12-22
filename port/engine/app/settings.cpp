// app/settings.cpp — see settings.hpp
#include "settings.hpp"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "app.hpp"
#include "json.hpp"
#include "render.hpp"
#include "ride_port.h"
#ifdef __EMSCRIPTEN__
void platformSync();   // platform_web.cpp: /user to IndexedDB
#endif
namespace app::settings {
constexpr double WRITE_AFTER_S = 1, PLACE_EVERY_S = 10; constexpr int HEADING_FRAMES = 3;   // frames after the jump before the heading is the new street's
static bool on = false, dirty = false, wantPlace = true; static double writeAt = 0; static geo::Json all = geo::Json::object();
static std::string file() { return eng::userDir() + "/settings.json"; }
void init(bool o) {
  on = o; if (!on) return; std::ifstream f(file(), std::ios::binary); if (!f) return; std::stringstream t; t << f.rdbuf();
  try { geo::Json j = geo::Json::parse(t.str()); if (j.type == geo::Json::Obj) all = std::move(j); } catch (...) { std::fprintf(stderr, "settings: %s cannot be read, starting afresh\n", file().c_str()); }
}
static const geo::Json* find(const std::string& k) { const geo::Json* j = on ? &all : nullptr; for (size_t a = 0; j;) { const size_t e = k.find('.', a); j = j->find(k.substr(a, e == std::string::npos ? e : e - a)); if (e == std::string::npos) return j; a = e + 1; } return nullptr; }
static geo::Json& place(const std::string& k) { geo::Json* j = &all; for (size_t a = 0;;) { const size_t e = k.find('.', a); const std::string n = k.substr(a, e == std::string::npos ? e : e - a); geo::Json* q = const_cast<geo::Json*>(j->find(n)); if (!q) q = &j->set(n, geo::Json()); j = q; if (e == std::string::npos) return *j; a = e + 1; } }
std::string get(const std::string& k, const std::string& d) { const geo::Json* j = find(k); return j && j->type == geo::Json::Str ? j->s : d; }
double get(const std::string& k, double d) { const geo::Json* j = find(k); return j && j->type == geo::Json::Num && std::isfinite(j->n) ? j->n : d; }
static void touched() { if (!dirty) { dirty = true; writeAt = now() + WRITE_AFTER_S; } }
void set(const std::string& k, const std::string& v) { if (!on) return; const geo::Json* j = find(k); if (j && j->type == geo::Json::Str && j->s == v) return; place(k) = v; touched(); }
void set(const std::string& k, double v) { if (!on) return; const geo::Json* j = find(k); if (j && j->type == geo::Json::Num && j->n == v) return; place(k) = v; touched(); }
void erase(const std::string& k) { for (size_t i = 0; on && i < all.o.size(); i++) if (all.o[i].first == k) { all.o.erase(all.o.begin() + (long)i); touched(); return; } }
void flush() {
  if (!on || !dirty) return; dirty = false; const std::string f = file(), t = f + ".tmp"; { std::ofstream o(t, std::ios::binary); o << all.dump() << "\n"; o.close(); if (!o) { std::fprintf(stderr, "settings: cannot write %s\n", t.c_str()); return; } }
  if (std::rename(t.c_str(), f.c_str())) { std::fprintf(stderr, "settings: cannot write %s\n", f.c_str()); return; }
#ifdef __EMSCRIPTEN__
  platformSync();
#endif
}
void step() { if (dirty && now() >= writeAt) flush(); }

// ---- the rider's place ----
static enum { START, JUMPED, KEEP } stage = START; static int frames = 0; static double placeAt = 0;
static std::string key(godot::RidePort* r, const char* what) { return "place." + r->get_city().s + "." + what; }
void resumeFrom(bool w) { wantPlace = w; stage = START; }
void keepPlace(godot::RidePort* r) { if (!on || stage != KEEP || !r) return; const auto p = r->place(); if (!p.ok) return; set(key(r, "x"), std::round(p.x * 10) / 10); set(key(r, "z"), std::round(p.z * 10) / 10); set(key(r, "heading"), std::round(p.heading * 1000) / 1000); }
void ride(godot::RidePort* r) {
  if (!on || !r->is_ready()) return;
  if (stage == START) {
    set("city", r->get_city().s); const double x = get(key(r, "x"), NAN), z = get(key(r, "z"), NAN); const bool go = wantPlace && std::isfinite(x) && std::isfinite(z) && r->go_to_xz(x, z);
    if (go) std::printf("RESUME %s %.0f,%.0f\n", r->get_city().s.c_str(), x, z); stage = go ? JUMPED : KEEP; frames = 0; placeAt = now() + PLACE_EVERY_S;
  } else if (stage == JUMPED) {   // the jump picks the street, not the way along it
    if (++frames < HEADING_FRAMES) return; const auto p = r->place(); if (!p.ok) return; if (std::cos(p.heading - get(key(r, "heading"), p.heading)) < 0) r->steer(2); stage = KEEP;
  } else if (now() >= placeAt) { placeAt = now() + PLACE_EVERY_S; keepPlace(r); }
}
}  // namespace app::settings
