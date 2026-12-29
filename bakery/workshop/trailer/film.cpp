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
extern "C" { double film_car[5]; }
namespace app::film {
constexpr double MAX_DT = 0.1, LOAD_MAX_S = 240, WAIT_MAX_S = 20, WAIT_MORE_S = 1.5, STALL_S = 45, STALL_M = 5, ARRIVED_M = 25, END_CARD_S = 14, PACE_EVERY_S = 1, W_MIN = 45, W_MAX = 330, W_STEP = 15;   // tour-movie.ts's; WAIT_MAX_S: of the wall clock, for the streets ahead to be built
constexpr int READY_FRAMES = 30, LOG_EVERY = 150;
static struct { std::string path, at, to; double fps = 30, speed = 1, seconds = 1e18, skip = 0, kmh = 20; bool power = false; } O; static FILE* out = nullptr;
static struct { bool placed = false, run = false, go = false, picture = false; int ready = 0, sub = 0; double wall = 0, waited = 0, s0 = 0, paceAt = 0, stallS = 0, stallM = 0, overAt = -1; long frames = 0, late = 0; } F;
bool on() { return !O.path.empty(); }
bool between() { return F.go && !F.picture; }
static double C[9]; static bool camOn = false;
static void camera(RidePort* r, double dt) {
  static double hx = 0, hz = 0, y = 0; static bool first = true; Camera3D* c = SceneTree::get()->root->cam; const auto p = r->place(); if (!c || !p.ok) return; const double sx = std::sin(p.heading), sz = -std::cos(p.heading), k = first ? 1 : 1 - std::exp(-dt / 1.1), q = first ? 1 : 1 - std::exp(-dt / 0.35);
  hx += (sx - hx) * k; hz += (sz - hz) * k; y += (p.y - y) * q; first = false; const double l = std::max(1e-6, std::hypot(hx, hz)), fx = hx / l, fz = hz / l; const double t = std::clamp((r->hud().sim - F.s0 - O.skip) / std::max(0.1, O.seconds), 0.0, 1.0); auto mix = [&](int i) { return C[i] + (C[i + 1] - C[i]) * t; };
  const double a = mix(0) * M_PI / 180, d = mix(2), up = mix(4), bx = -(fx * std::cos(a) - fz * std::sin(a)), bz = -(fx * std::sin(a) + fz * std::cos(a)); r->freeCamera = true; c->set_fov((float)C[8]); double Y = y + up; const double wx = p.x + bx * d, wz = -p.z + bz * d; { const double g = r->ground(wx, -wz); if (g < y + 3.2) Y = std::max(Y, g + 0.5); }
  c->look_at_from_position(Vector3((float)wx, (float)Y, (float)wz), Vector3((float)(p.x + fx * C[7]), (float)(y + C[6]), (float)(-p.z + fz * C[7])), Vector3(0, 1, 0));
}
static double num(std::map<std::string, std::string>& o, const char* k, double d) { return o.count(k) ? std::atof(o[k].c_str()) : d; }
void init(std::map<std::string, std::string>& o) {
  if (!o.count("film")) return; O.path = o["film"]; O.at = o["film-at"]; O.to = o["film-to"]; O.fps = std::max(1.0, num(o, "film-fps", 30)); O.speed = std::max(0.05, num(o, "film-speed", 1)); O.seconds = num(o, "film-s", 1e18); O.skip = num(o, "film-skip", 0); O.kmh = num(o, "film-kmh", 20); O.power = o.count("power") > 0; if (o.count("film-cam")) camOn = std::sscanf(o["film-cam"].c_str(), "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf", C, C+1, C+2, C+3, C+4, C+5, C+6, C+7, C+8) == 9;
}
static void end(RidePort* r, const char* why) { const auto p = r->place(); say("FILM end '%s' at %.5f,%.5f: %d pictures, %d of them with streets still to come, %.0f s", {why, p.lat, p.lon, (int64_t)F.frames, (int64_t)F.late, now() - F.wall}); if (out) std::fclose(out); out = nullptr; SceneTree::get()->quit(F.frames > 0 ? 0 : 1); }
/** where the film starts and where the GPS takes it */
static bool place(RidePort* r) {
  double a = 0, b = 0, d = NAN, x = 0, z = 0; r->set_deliveries(false); if (O.at.empty()) return true; std::sscanf(O.at.c_str(), "%lf,%lf,%lf", &a, &b, &d); double tx = 0, tz = 0; const bool to = !O.to.empty() && std::sscanf(O.to.c_str(), "%lf,%lf", &a, &b) == 2 && r->to_xz(a, b, tx, tz);
  std::sscanf(O.at.c_str(), "%lf,%lf", &a, &b); if (!r->to_xz(a, b, x, z)) return false; if (!r->go_to_xz(x, z, std::isfinite(d) ? d * M_PI / 180 : to ? std::atan2(tx - x, tz - z) : NAN)) return false; if (to) r->tour_route(true, tx, tz); return !to || r->route_left() >= 0;
}
static void pace(RidePort* r, double kmh, double sim) { if (O.power || sim - F.paceAt < PACE_EVERY_S) return; F.paceAt = sim; const double w = r->get_power(); if (kmh < O.kmh * 0.8 && w < W_MAX) r->set_power(w + W_STEP); else if (kmh > O.kmh * 1.15 && w > W_MIN) r->set_power(w - W_STEP); }
static bool filmWait() { static const bool w = std::getenv("GP_FILMWAIT") != nullptr; return w && O.skip > 1e8; }
static void filmLook(RidePort* r, double t) {
  static double skip = O.skip; if (!std::getenv("GP_FILMWAIT")) return; if (skip < 1e8 && O.skip == skip && t < 0.5) { O.skip = 1e9; return; } if (!filmWait() || t < skip) return;
  const auto p = r->place(); const double dx = film_car[1] - p.x, dz = film_car[3] - p.z, fx = std::sin(p.heading), fz = std::cos(p.heading), on = dx * fx + dz * fz, side = std::fabs(dx * fz - dz * fx), same = std::sin(film_car[4]) * fx + std::cos(film_car[4]) * fz; const bool cable = std::getenv("GP_FILMWAIT")[0] == 'c';
  static double lx = 0, lz = 0, lt = -9, jumpAt = -9, said = 0; double v = 0; if (t > lt + 0.05) { v = std::hypot(film_car[1] - lx, film_car[3] - lz) / (t - lt); lx = film_car[1]; lz = film_car[3]; lt = t; }
  if (film_car[0] > 0 && t > said + 20) { said = t; say("FILM car %.0f m on, %.0f m aside, %.1f m/s, same way %.1f", {on, side, v, same}); }
  double a = 0, b = 0, tx = 0, tz = 0; if (film_car[0] > 0 && t > jumpAt + 25 && t > 6 && v > 2.2 && v < 12 && std::sscanf(O.to.c_str(), "%lf,%lf", &a, &b) == 2 && r->to_xz(a, b, tx, tz)) {   // set the rider down behind it
    const double hx = std::sin(film_car[4]), hz = std::cos(film_car[4]), wx = tx - film_car[1], wz = tz - film_car[3], wl = std::hypot(wx, wz), back = cable ? 17 : 24; if (wl > 90 && (hx * wx + hz * wz) / wl > 0.75) { jumpAt = t; const bool ok = r->go_to_xz(film_car[1] - hx * back, film_car[3] - hz * back, film_car[4]); r->tour_route(true, tx, tz); O.kmh = cable ? 17 : 24; say("FILM set behind it %d after %.0f s", {(int64_t)ok, t}); }
  }
  const bool met = film_car[0] > 0 && t > jumpAt + 2.5 && jumpAt > 0 && on > (cable ? 5 : 8) && on < (cable ? 20 : 34) && side < 7 && std::fabs(same) > 0.9 && r->hud().speed > 2.5;
  if (met || t > 420) { O.skip = t; if (met && cable && same > 0) O.kmh = 17; say("FILM met %d: %.0f m on, %.1f m aside, same way %.1f, after %.0f s", {(int64_t)met, on, side, same, t}); }
}
double before(RidePort* r, double dt) {
  F.picture = false; if (!r || r->has_failed()) return dt; const double wall = eng::wallS(); if (!F.wall) F.wall = wall; if (!r->is_ready() || !r->place().ok) return dt;
  if (!F.placed) { F.placed = true; if (!place(r)) { std::fprintf(stderr, "FILM no way from %s to %s\n", O.at.c_str(), O.to.c_str()); end(r, "no route"); return 0; } F.ready = 0; return dt; }   // (a tour begins by itself: tours.cpp)
  if (!F.run) {   // the streets first: the rider waits where the film starts (loadingScreen: tiles are taken in as they come, whatever a frame takes)
    r->set_paused(true); r->loadingScreen = true; F.ready = r->streaming_idle() && r->loading() >= 1 && !loadingUp() ? F.ready + 1 : 0; if (F.ready < READY_FRAMES && wall - F.wall < LOAD_MAX_S) return dt;
    F.run = true; const auto h = r->hud(); F.s0 = F.paceAt = F.stallS = h.sim; F.stallM = h.dist; eng::clockHold(); say("FILM on after %.0f s", {wall - F.wall}); F.waited = 0;
  }
  if (!r->streaming_idle()) { if (!F.waited) F.waited = wall; if (wall - F.waited < WAIT_MAX_S) { r->set_paused(true); r->loadingScreen = true; return 0; } if (F.sub == 0) F.late++; } F.waited = r->streaming_idle() ? 0 : F.sub == 0 ? wall - WAIT_MAX_S + WAIT_MORE_S : F.waited;   // (streets that never come: one picture, then a short wait again; the film must not race ahead of the streets)
 
  const double per = filmWait() ? 0.1 : O.speed / O.fps; const int subs = std::max(1, (int)std::ceil(per / MAX_DT - 1e-9)); const double step = per / subs; eng::clockStep(step); r->loadingScreen = false; r->set_paused(false); r->set_fixed_dt(step); F.go = true; if (camOn) camera(r, step); if (++F.sub >= subs) { F.sub = 0; F.picture = true; } return step;
}
void after(RidePort* r) {
  if (!F.go) return; F.go = false; if (!F.picture || !r) return; const auto h = r->hud(); const auto p = r->place(); const double t = h.sim - F.s0; pace(r, h.speed * 3.6, h.sim); if (h.dist - F.stallM > STALL_M) { F.stallM = h.dist; F.stallS = h.sim; }
  filmLook(r, t); if (t >= O.skip) {
    static std::vector<uint8_t> px; int w = 0, H = 0; if (!eng::grab(px, w, H)) { end(r, "no picture"); return; } if (!out && !(out = std::fopen(O.path.c_str(), "wb"))) { end(r, "cannot write"); return; }
    if (std::fwrite(px.data(), 1, px.size(), out) != px.size()) { end(r, "the film's file is full or closed"); return; }
    say("FILM-ROW {\"f\":%d,\"t\":%.3f,\"s\":%.3f,\"lat\":%.6f,\"lon\":%.6f,\"kmh\":%.1f}", {(int64_t)F.frames, F.frames / O.fps, h.sim, p.lat, p.lon, h.speed * 3.6}); F.frames++; if (F.frames % LOG_EVERY == 0) say("FILM %d pictures, %.0f s of the ride, %.0f s by the clock", {(int64_t)F.frames, t, eng::wallS() - F.wall});
  }
  if (toursEnded() && F.overAt < 0) F.overAt = h.sim; if (F.overAt >= 0 && h.sim - F.overAt > END_CARD_S) { end(r, "tour finished"); return; }   // (its last card and the end's are in it)
  if (!O.to.empty() && r->route_left() >= 0 && r->route_left() < ARRIVED_M) { end(r, "arrived"); return; } if (h.sim - F.stallS > STALL_S) { end(r, "STALLED"); return; } if (t >= O.skip + O.seconds) end(r, "duration reached");
}
}  // namespace app::film
