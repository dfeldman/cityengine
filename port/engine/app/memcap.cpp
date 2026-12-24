// app/memcap.cpp — the memory cap of a phone: once a second the footprint against a budget; over it, one rung of geo/mem_cap.hpp at a time, far and unseen things first, with time to settle between; well under it for a
// while, one rung back. The budget is the preset's, or less where the system leaves less. The system's own warning: all rungs at once for a moment, everything free handed back piece by piece, and a lower budget until there is room again.
// On an iPhone always (--memcap=0: off); elsewhere with --memlimit=MB, which plays a phone whose apps may have that much. GP_MEMWARN=seconds: a warning, made up. Its lines: PHONE-CAP.
#include "memcap.hpp"
#include "../../geo/stage_ms.hpp"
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
#include <malloc.h>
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
TUNE(double, CAP_BACK, 0.93); TUNE(double, CAP_CALM_S, 45); TUNE(double, CAP_WARN, 0.85);   // a rung back under this share of the budget, after so long; after a warning: this share of what we held is the budget, until there is room again

static double footprint() {
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
  long a = 0, r = 0; if (FILE* f = std::fopen("/proc/self/statm", "r")) { if (std::fscanf(f, "%ld %ld", &a, &r) != 2) r = 0; std::fclose(f); } return (double)r * (double)sysconf(_SC_PAGESIZE) / 1048576.0;
#else
  return geo::footprintMB();
#endif
}
static double arg(const char* k, double d) { const std::string p = std::string("--") + k + "="; for (auto& a : godot::OS::get_singleton()->args) if (a.s.rfind(p, 0) == 0) return std::atof(a.s.c_str() + p.size()); return d; }
static void say(const char* fmt, ...) {
  char b[700]; va_list a; va_start(a, fmt); std::vsnprintf(b, sizeof b, fmt, a); va_end(a); if (measure::on()) measure::say("%s", b); else { std::printf("%s\n", b); std::fflush(stdout); }
}
void step(bool playing) {
  static const double limit = arg("memlimit", 0), most = arg("membudget", 0), fake = std::getenv("GP_MEMWARN") ? std::atof(std::getenv("GP_MEMWARN")) : 0;
#if defined(__APPLE__) && TARGET_OS_IPHONE
  static const bool on = arg("memcap", 1) != 0;
#else
  static const bool on = (limit > 0 || most > 0 || fake > 0) && arg("memcap", 1) != 0;
#endif
  using namespace geo::memcap; if (!on) return; const double t = now(); static double next = 0, begun = t, told = 0; static bool faked = false; static Ladder lad;
  phone = true; geo::stage::always = true; const bool low = gq::cfg().rayScanPx <= 256; lean = low; packs = gq::cfg().rayScanPx <= 512;
  if (fake > 0 && !faked && playing && t - begun > fake) { faked = true; warned = true; } if (!warned && t < next) return; next = t + 1;
  const double used = footprint(); double left = limit > 0 ? limit - used : 0;
#if defined(__APPLE__) && TARGET_OS_IPHONE
  { const double l = (double)os_proc_available_memory() / 1048576.0; if (l > 0) left = limit > 0 ? std::min(left, l) : l; }
#endif
  lad.reserve = CAP_RESERVE; lad.back = CAP_BACK; lad.calmS = CAP_CALM_S; lad.warnShare = CAP_WARN;
  lad.step(t, used, left, limit > 0 || left > 0, most > 0 ? most : low ? CAP_LOW : CAP_MIDDLE, warned.exchange(false)); level = lad.level; if (lad.trim) trim = lad.trim;
  static double kindsAt = 0; if (t - kindsAt >= 60) { kindsAt = t; say("PHONE-BUFS t=%.0f%s", t - begun, eng::bufKinds().c_str()); }
  const char* why = lad.why ? lad.why : t - told > (limit > 0 || most > 0 ? 15 : 60) ? "still" : nullptr; if (!why) return; told = t;
  const auto b = eng::bufSplit(); char mem[160] = "";
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
  { long an = 0, fi = 0, sh = 0; if (FILE* f = std::fopen("/proc/self/status", "r")) { char q[200]; while (std::fgets(q, sizeof q, f)) { std::sscanf(q, "RssAnon: %ld", &an); std::sscanf(q, "RssFile: %ld", &fi); std::sscanf(q, "RssShmem: %ld", &sh); } std::fclose(f); }
    const auto m = mallinfo2(); std::snprintf(mem, sizeof mem, " anon=%ld file=%ld shm=%ld inuse=%zu mmapped=%zu free=%zu", an >> 10, fi >> 10, sh >> 10, m.uordblks >> 20, m.hblkhd >> 20, m.fordblks >> 20); }
#endif
  say("PHONE-CAP t=%.0f %s level=%d used=%.0f budget=%.0f left=%.0f tex=%.0f buf=%.0f shown=%.0f idle=%.0f inst=%.0f packed=%.0f meshes=%d trimmed=%.0f trimworst=%.1f%s", t - begun, why, lad.level, used, lad.budget, left, eng::stats.texBytes / 1048576.0, eng::stats.bufBytes / 1048576.0, b.shown, b.idle, b.inst, b.packed, b.n, trimGot.load(), trimWorst.load(), mem);
}
}  // namespace app::memcap
