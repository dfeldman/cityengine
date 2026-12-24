// app/trainer.cpp — a real trainer's ride: the watts, cadence and heart rate that web-site/trainer.js gets from Dandyhorse's server drive the rider, and where the ride is goes back to it. Only on the web, only with ?session=; everywhere else on() is false and nothing happens.
// The rider needs no key: the bike steers itself as ever, no watts lets it roll out, pause and end come from the server.
#include "trainer.hpp"
#include <algorithm>
#include <cmath>
#include "app.hpp"
#include "ride_port.h"
#include "settings.hpp"
#include "tune.hpp"
#include "ui/menu.hpp"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
EM_JS(int, web_trainer, (double* to), { const t = globalThis.trainer; if (!t) return 0; const v = t.read(); for (let i = 0; i < 8; i++) HEAPF64[(to >>> 3) + i] = v[i]; return 1; });
EM_JS(void, web_trainer_tell, (double x, double y, double z, double lat, double lon, double speed, double grade, double dist, int paused, const char* street), { globalThis.trainer.tell({ x, y, z, lat, lon, speed, grade, dist, paused: !!paused, street: UTF8ToString(street) }); });
#else
static int web_trainer(double*) { return 0; }
static void web_trainer_tell(double, double, double, double, double, double, double, double, int, const char*) {}
#endif
namespace app::trainer {
TUNE(double, WATTS_TAU, 0.7); TUNE(double, WATTS_MOST, 2000); TUNE(double, TELL_S, 0.25); TUNE(double, RESUME_FAR, 150); TUNE(double, GRADE_TAU, 0.5);   // seconds, watts, metres
static bool on_ = false, held = false, placed = false; static double watts = 0, cad = -1, heart_ = -1, told = 0, grade_ = 0;
bool on() { return on_; } double cadence() { return cad; } double heart() { return heart_; }
void step(godot::RidePort* r, double dt, double grade) {
  double v[8]; if (!(on_ = web_trainer(v) != 0)) return;
  if (!placed && r->place().ok) { placed = true; if (v[5] || v[6]) { double x, z; const auto p = r->place(); if (r->to_xz(v[5], v[6], x, z) && std::hypot(x - p.x, z - p.z) > RESUME_FAR) r->go_to_xz(x, z); } }   // where the last ride stopped, on whatever computer that was
  // one reading a second, eased; none (a dropout, a lost line) is no push: the ride rolls out and waits
  const double want = v[3] ? 0 : std::clamp(v[0], 0.0, (double)WATTS_MOST); watts += (want - watts) * (1 - std::exp(-dt / WATTS_TAU)); if (want == 0 && watts < 3) watts = 0;
  r->set_power(watts); cad = v[1]; heart_ = v[2]; grade_ += (grade - grade_) * (1 - std::exp(-dt / GRADE_TAU));
  const bool busy = menu::isOpen() || mapOn();
  if (v[3]) { held = true; if (!r->get_paused()) r->set_paused(true); } else if (held) { held = false; if (!busy) r->set_paused(false); }   // (the menu and the map let go of the ride by themselves)
  if (!r->get_paused()) switch ((int)v[4]) { case 1: r->steer(-1); break; case 2: r->steer(1); break; case 3: r->steer(0); break; case 4: r->steer(2); break; default: break; }
  if ((told += dt) < TELL_S) return; told = 0; const auto p = r->place(); if (!p.ok) return; const auto h = r->hud();
  web_trainer_tell(p.x, p.y, p.z, p.lat, p.lon, h.speed, h.aboard ? 0 : grade_, h.dist, r->get_paused(), p.street.c_str());
}
}
