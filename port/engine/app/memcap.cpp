// app/memcap.cpp — the memory cap of a phone: once a second the footprint against a budget; over it, one rung of geo/mem_cap.hpp at a time, far and unseen things first, with time to settle between; well under it for a
// while, one rung back. The budget is the preset's, or less where the system leaves less. The system's own warning: all rungs at once, everything free handed back, and a lower budget for the rest of the ride.
// On an iPhone always (--memcap=0: off); elsewhere with --memlimit=MB, which plays a phone whose apps may have that much. GP_MEMWARN=seconds: a warning, made up. Its lines: PHONE-CAP.
#include "memcap.hpp"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <string>
#if defined(__APPLE__)
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
#include <os/proc.h>
#endif
#elif defined(__linux__)
#include <unistd.h>
#endif
#include "../../geo/mem_cap.hpp"
#include "app.hpp"
#include "engine/gd.hpp"
#include "measure.hpp"
#include "prof.hpp"
#include "quality.h"
#include "render.hpp"
#include "tune.hpp"
namespace app::memcap {
TUNE(double, CAP_LOW, 1350); TUNE(double, CAP_MIDDLE, 1900); TUNE(double, CAP_RESERVE, 350);   // MB: the budgets, and what must stay free of what the system allows us
TUNE(double, CAP_DANGER, 140); TUNE(double, CAP_BACK, 0.88); TUNE(double, CAP_SETTLE_S, 8); TUNE(double, CAP_CALM_S, 45); TUNE(double, CAP_CALM_MOST_S, 600);   // left of it: as good as a warning; a rung back under this share, after so long
TUNE(double, CAP_WARN, 0.85); TUNE(double, CAP_FLOOR, 900); TUNE(double, CAP_WARN_AGAIN_S, 20); TUNE(int, CAP_TRIM_MB, 48); TUNE(double, CAP_TRIM_S, 12);   // after a warning: this share of what we held is the budget; free heap handed back so much at a time while over
static double footprint() {
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
  long a = 0, r = 0; if (FILE* f = std::fopen("/proc/self/statm", "r")) { if (std::fscanf(f, "%ld %ld", &a, &r) != 2) r = 0; std::fclose(f); } return (double)r * (double)sysconf(_SC_PAGESIZE) / 1048576.0;
#else
  return geo::footprintMB();
#endif
}
static double arg(const char* k, double d) { const std::string p = std::string("--") + k + "="; for (auto& a : godot::OS::get_singleton()->args) if (a.s.rfind(p, 0) == 0) return std::atof(a.s.c_str() + p.size()); return d; }
static void say(const char* fmt, ...) {
  char b[400]; va_list a; va_start(a, fmt); std::vsnprintf(b, sizeof b, fmt, a); va_end(a); if (measure::on()) measure::say("%s", b); else { std::printf("%s\n", b); std::fflush(stdout); }
}
void step(bool playing) {
  static const double limit = arg("memlimit", 0), most = arg("membudget", 0), fake = std::getenv("GP_MEMWARN") ? std::atof(std::getenv("GP_MEMWARN")) : 0;
#if defined(__APPLE__) && TARGET_OS_IPHONE
  static const bool on = arg("memcap", 1) != 0;
#else
  static const bool on = (limit > 0 || most > 0 || fake > 0) && arg("memcap", 1) != 0;
#endif
  using namespace geo::memcap; if (!on) return; phone = true; const double t = now(); static double next = 0, begun = t, settle = 0, calm = 0, wait = CAP_CALM_S, sticky = 1e9, trimmed = -1e9, warnAt = -1e9, told = 0; static int over = 0; static bool faked = false, stepped = false;
  if (fake > 0 && !faked && playing && t - begun > fake) { faked = true; warned = true; } if (!warned && t < next) return; next = t + 1;
  const double used = footprint(); double left = limit > 0 ? limit - used : 0;
#if defined(__APPLE__) && TARGET_OS_IPHONE
  { const double l = (double)os_proc_available_memory() / 1048576.0; if (l > 0) left = limit > 0 ? std::min(left, l) : l; }
#endif
  const bool known = limit > 0 || left > 0; double budget = most > 0 ? most : gq::cfg().rayScanPx <= 256 ? CAP_LOW : CAP_MIDDLE; if (known) budget = std::min(budget, used + left - CAP_RESERVE); budget = std::min(budget, sticky);
  auto line = [&](const char* why) { const auto b = eng::bufSplit(); say("PHONE-CAP t=%.0f %s level=%d used=%.0f budget=%.0f left=%.0f tex=%.0f buf=%.0f shown=%.0f idle=%.0f inst=%.0f packed=%.0f meshes=%d", t - begun, why, level.load(), used, budget, left, eng::stats.texBytes / 1048576.0, eng::stats.bufBytes / 1048576.0, b.shown, b.idle, b.inst, b.packed, b.n); told = t; };
  const bool danger = known && left < CAP_DANGER;
  if ((warned || danger) && t - warnAt > CAP_WARN_AGAIN_S) {
    const bool sys = warned; warned = false; warnAt = t; sticky = std::max((double)CAP_FLOOR, std::min(sticky, used * CAP_WARN)); level = 4; trim = -1; trimmed = t; settle = t + CAP_SETTLE_S; calm = 0; stepped = true; line(sys ? "WARNING" : "DANGER"); return;
  }
  warned = false; if (stepped && t >= settle) { stepped = false; line("after"); }
  if (t - told > (limit > 0 || most > 0 ? 15 : 60)) line("still");
  if (t < settle) return; over = used > budget ? over + 1 : 0;
  if (over >= 2) {
    calm = 0; if (t - trimmed > CAP_TRIM_S) { trim = (int)CAP_TRIM_MB; trimmed = t; }
    if (level < 3) { level++; if (level > 1) wait = std::min((double)CAP_CALM_MOST_S, wait * 1.5); settle = t + CAP_SETTLE_S; stepped = true; line("over"); } return;   // (the last rung is for a warning; at the third it stays quiet however far over)
  }
  if (level > 0 && used < budget * CAP_BACK) { if ((calm += 1) >= wait) { calm = 0; level--; settle = t + CAP_SETTLE_S; line("back"); } } else calm = 0;
}
}  // namespace app::memcap
