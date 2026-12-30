// app/film.cpp — see film.hpp
#include "film.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "app.hpp"
#include "render.hpp"
#include "ride_port.h"
#include "tours.hpp"
using namespace godot;
namespace app::film {
constexpr double MAX_DT = 0.1, LOAD_MAX_S = 240, WAIT_MAX_S = 20, WAIT_MORE_S = 1.5, STALL_S = 45, STALL_M = 5, ARRIVED_M = 25, END_CARD_S = 14, PACE_EVERY_S = 1, W_MIN = 45, W_MAX = 330, W_STEP = 15;   // tour-movie.ts's; WAIT_MAX_S: of the wall clock, for the streets ahead to be built
constexpr int READY_FRAMES = 30, LOG_EVERY = 150;
static struct { std::string path, at, to; double fps = 30, speed = 1, seconds = 1e18, skip = 0, kmh = 20; bool power = false; } O; static FILE* out = nullptr;
static struct { bool placed = false, run = false, go = false, picture = false; int ready = 0, sub = 0; double wall = 0, waited = 0, s0 = 0, paceAt = 0, stallS = 0, stallM = 0, overAt = -1; long frames = 0, late = 0; } F;
bool on() { return !O.path.empty(); }
bool between() { return F.go && !F.picture; }
static double num(std::map<std::string, std::string>& o, const char* k, double d) { return o.count(k) ? std::atof(o[k].c_str()) : d; }
void init(std::map<std::string, std::string>& o) {
  if (!o.count("film")) return; O.path = o["film"]; O.at = o["film-at"]; O.to = o["film-to"]; O.fps = std::max(1.0, num(o, "film-fps", 30)); O.speed = std::max(0.05, num(o, "film-speed", 1)); O.seconds = num(o, "film-s", 1e18); O.skip = num(o, "film-skip", 0); O.kmh = num(o, "film-kmh", 20); O.power = o.count("power") > 0;
}
static void end(RidePort* r, const char* why) { const auto p = r->place(); say("FILM end '%s' at %.5f,%.5f: %d pictures, %d of them with streets still to come, %.0f s", {why, p.lat, p.lon, (int64_t)F.frames, (int64_t)F.late, now() - F.wall}); if (out) std::fclose(out); out = nullptr; SceneTree::get()->quit(F.frames > 0 ? 0 : 1); }
/** where the film starts and where the GPS takes it */
static bool place(RidePort* r) {
  double a = 0, b = 0, d = NAN, x = 0, z = 0; r->set_deliveries(false); if (O.at.empty()) return true; std::sscanf(O.at.c_str(), "%lf,%lf,%lf", &a, &b, &d); double tx = 0, tz = 0; const bool to = !O.to.empty() && std::sscanf(O.to.c_str(), "%lf,%lf", &a, &b) == 2 && r->to_xz(a, b, tx, tz);
  std::sscanf(O.at.c_str(), "%lf,%lf", &a, &b); if (!r->to_xz(a, b, x, z)) return false; if (!r->go_to_xz(x, z, std::isfinite(d) ? d * M_PI / 180 : to ? std::atan2(tx - x, tz - z) : NAN)) return false; if (to) r->tour_route(true, tx, tz); return !to || r->route_left() >= 0;
}
static void pace(RidePort* r, double kmh, double sim) { if (O.power || sim - F.paceAt < PACE_EVERY_S) return; F.paceAt = sim; const double w = r->get_power(); if (kmh < O.kmh * 0.8 && w < W_MAX) r->set_power(w + W_STEP); else if (kmh > O.kmh * 1.15 && w > W_MIN) r->set_power(w - W_STEP); }
double before(RidePort* r, double dt) {
  F.picture = false; if (!r || r->has_failed()) return dt; const double wall = eng::wallS(); if (!F.wall) F.wall = wall; if (!r->is_ready() || !r->place().ok) return dt;
  if (!F.placed) { F.placed = true; if (!place(r)) { std::fprintf(stderr, "FILM no way from %s to %s\n", O.at.c_str(), O.to.c_str()); end(r, "no route"); return 0; } F.ready = 0; return dt; }   // (a tour begins by itself: tours.cpp)
  if (!F.run) {   // the streets first: the rider waits where the film starts (loadingScreen: tiles are taken in as they come, whatever a frame takes)
    r->set_paused(true); r->loadingScreen = true; F.ready = r->streaming_idle() && r->loading() >= 1 && !loadingUp() ? F.ready + 1 : 0; if (F.ready < READY_FRAMES && wall - F.wall < LOAD_MAX_S) return dt;
    F.run = true; const auto h = r->hud(); F.s0 = F.paceAt = F.stallS = h.sim; F.stallM = h.dist; eng::clockHold(); say("FILM on after %.0f s", {wall - F.wall}); F.waited = 0;
  }
  if (!r->streaming_idle()) { if (!F.waited) F.waited = wall; if (wall - F.waited < WAIT_MAX_S) { r->set_paused(true); r->loadingScreen = true; return 0; } if (F.sub == 0) F.late++; } F.waited = r->streaming_idle() ? 0 : F.sub == 0 ? wall - WAIT_MAX_S + WAIT_MORE_S : F.waited;   // (streets that never come: one picture, then a short wait again; the film must not race ahead of the streets)
 
  const double per = O.speed / O.fps; const int subs = std::max(1, (int)std::ceil(per / MAX_DT - 1e-9)); const double step = per / subs; eng::clockStep(step); r->loadingScreen = false; r->set_paused(false); r->set_fixed_dt(step); F.go = true; if (++F.sub >= subs) { F.sub = 0; F.picture = true; } return step;
}
void after(RidePort* r) {
  if (!F.go) return; F.go = false; if (!F.picture || !r) return; const auto h = r->hud(); const auto p = r->place(); const double t = h.sim - F.s0; pace(r, h.speed * 3.6, h.sim); if (h.dist - F.stallM > STALL_M) { F.stallM = h.dist; F.stallS = h.sim; }
  if (t >= O.skip) {
    static std::vector<uint8_t> px; int w = 0, H = 0; if (!eng::grab(px, w, H)) { end(r, "no picture"); return; } if (!out && !(out = std::fopen(O.path.c_str(), "wb"))) { end(r, "cannot write"); return; }
    if (std::fwrite(px.data(), 1, px.size(), out) != px.size()) { end(r, "the film's file is full or closed"); return; }
    say("FILM-ROW {\"f\":%d,\"t\":%.3f,\"s\":%.3f,\"lat\":%.6f,\"lon\":%.6f,\"kmh\":%.1f}", {(int64_t)F.frames, F.frames / O.fps, h.sim, p.lat, p.lon, h.speed * 3.6}); F.frames++; if (F.frames % LOG_EVERY == 0) say("FILM %d pictures, %.0f s of the ride, %.0f s by the clock", {(int64_t)F.frames, t, eng::wallS() - F.wall});
  }
  if (toursEnded() && F.overAt < 0) F.overAt = h.sim; if (F.overAt >= 0 && h.sim - F.overAt > END_CARD_S) { end(r, "tour finished"); return; }   // (its last card and the end's are in it)
  if (!O.to.empty() && r->route_left() >= 0 && r->route_left() < ARRIVED_M) { end(r, "arrived"); return; } if (h.sim - F.stallS > STALL_S) { end(r, "STALLED"); return; } if (t >= O.skip + O.seconds) end(r, "duration reached");
}
}  // namespace app::film
