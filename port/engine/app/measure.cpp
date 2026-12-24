// app/measure.cpp — see measure.hpp. --measure=S --measure-skip=S (thrown away at the start) --label=NAME; into platformDocs()/ride-NAME.log and stdout, the picture ride-NAME.png beside it
#include "measure.hpp"
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "app.hpp"
#include "governor.hpp"
#include "platform.hpp"
#include "prof.hpp"
#include "render.hpp"
#include "quality.h"
#include "ride_port.h"
namespace app::measure {
#if !defined(__APPLE__) || defined(ENGINE_NULL)
}
void platformGauge(bool, bool) {} std::string platformPasses() { return {}; } bool platformUpscale(sg_image, sg_image, int, int, int, int) { return false; } Gauge platformGaugeRead(bool) { return {}; } std::string platformDocs() { return eng::userDir(); }
namespace app::measure {
#endif
#define line say
static double most = 0, skip = 10; static std::string label = "ride"; static FILE* out = nullptr; constexpr double LOAD_MOST = 240;   // seconds: a load that never ends is a result too
void init(const std::map<std::string, std::string>& o) {
  auto get = [&](const char* k, const char* d) { const auto i = o.find(k); return i == o.end() ? std::string(d) : i->second; };
  most = std::atof(get("measure", "0").c_str()); skip = std::min(std::atof(get("measure-skip", "10").c_str()), most / 2); label = get("label", "ride"); for (char& c : label) if (!std::isalnum((unsigned char)c) && c != '-' && c != '_' && c != '.') c = '_'; stillInit(o);
}
bool on() { return most > 0; }
void say(const char* fmt, ...) {
  char b[700]; va_list a; va_start(a, fmt); std::vsnprintf(b, sizeof b, fmt, a); va_end(a); std::printf("%s\n", b); std::fflush(stdout); if (out) { std::fprintf(out, "%s\n", b); std::fflush(out); }   // (each line at once: a game ended for its memory leaves its last)
}
static const char* heatName(int h) { static const char* n[] = {"cool", "fair", "serious", "critical"}; return h >= 0 && h < 4 ? n[h] : "?"; }
static const char* preset() { for (auto& a : godot::OS::get_singleton()->args) if (a.s.rfind("--phone=", 0) == 0) return a.s.c_str() + 8; return gq::cfg().name; }
struct Sum { double shown = 0, uneven = 0, dt = 0, worst = 0, step = 0, cpu = 0, gpu = 0, gpuWorst = 0; int n = 0, gpuN = 0; void clear() { *this = Sum(); } };
void step(godot::RidePort* r, double dt, double stepMs) {
  if (!on() || !r) return; static double next = 0, readyAt = -1, begun = now(), memMost = 0, leftLeast = 1e9; static Sum sec, all; static std::vector<double> frames; static int phase = 0, shotIn = 0; 
  auto& T = eng::stats; const double t = now();
  static double was = t; dt = t - was; was = t;   // (by the wall: the game's own dt ends at 0.1 s and would hide every longer stall)
  if (!out) {
    out = std::fopen((platformDocs() + "/ride-" + label + ".log").c_str(), "w"); platformGauge(true); const Gauge g = platformGaugeRead(); const float sc = godot::SceneTree::get()->root->scale3d;
    line("PHONE-START label=%s preset=%s px=%dx%d scale=%.2f dpi=%.1f mem=%.0f left=%.0f limit=%.0f heat=%s gpu=\"%s\" astc=%d", label.c_str(), preset(), args().w, args().h, sc, args().dpi, geo::footprintMB(), g.leftMB, g.leftMB > 0 ? geo::footprintMB() + g.leftMB : 0, heatName(g.heat), g.card.c_str(), (int)eng::astcOk());
  }
  if (phase == 3) { if (--shotIn == 0) { const std::string f = platformDocs() + "/ride-" + label + ".png"; line("PHONE-SHOT %s", eng::capture(f) ? "ok" : "failed"); if (out) std::fclose(out); out = nullptr; most = 0; godot::SceneTree::get()->quit(0); } return; }
  sec.n++; sec.dt += dt * 1000; sec.worst = std::max(sec.worst, dt * 1000); sec.step += stepMs; sec.cpu += T.cpuMs; if (phase == 2) { all.n++; all.dt += dt * 1000; all.worst = std::max(all.worst, dt * 1000); all.step += stepMs; all.cpu += T.cpuMs; frames.push_back(dt * 1000); }
  if (readyAt < 0 && r->is_ready() && !loadingUp()) { readyAt = t; phase = 1; line("PHONE-READY after=%.1f", t - begun); }
  static bool stood = false; if (phase == 2 && stillOn() && !stood) { if (!stillStep(r, r->hud().dist)) { stood = true; most = 0.1; next = 0; } else if (extra()) return; }
  if (t < next) return; next = t + 1; const Gauge g = platformGaugeRead(); const double mem = geo::footprintMB(); memMost = std::max(memMost, mem); if (g.leftMB > 0) leftLeast = std::min(leftLeast, g.leftMB);
  if (phase == 2) { all.gpu += g.gpuMs * g.frames; all.gpuN += g.frames; all.shown += g.shown; all.uneven += g.uneven; all.gpuWorst = std::max(all.gpuWorst, g.gpuWorst); }
  const godot::Dictionary q = r->is_ready() ? r->get_stats() : godot::Dictionary(); auto num = [&](const char* k) { return q.get(k, 0).num(); }; const double n = std::max(1, sec.n); const auto h = r->is_ready() ? r->hud() : godot::RidePort::Hud(); const float sc = godot::SceneTree::get()->root->scale3d;
  line("PHONE t=%.0f %s fps=%.1f frame=%.1f worst=%.1f gpu=%.1f gpuworst=%.1f step=%.1f draw=%.1f mem=%.0f left=%.0f heat=%s tiles=%d stalls=%d hold=%.1f px=%dx%d scale=%.2f draws=%d mtri=%.2f noshader=%d gpuerr=%d at=%.0f,%.0f dist=%.0f gov=%d,%d shown=%d uneven=%d metal=%.0f tex=%.0f buf=%.0f heap=%.0f held=%.0f", t - begun, phase == 0 ? "load" : phase == 1 ? "skip" : "ride", 1000 * n / std::max(1.0, sec.dt), sec.dt / n, sec.worst, g.gpuMs, g.gpuWorst, sec.step / n, sec.cpu / n, mem, g.leftMB, heatName(g.heat), (int)num("tiles_loaded"), (int)num("stalls"), num("hold_s"), args().w, args().h, sc, T.draws, T.prims / 1e6, T.missingShaders, T.gpuErrors, h.x, h.z, h.dist, governor::state().moves, governor::state().cuts, g.shown, g.uneven, g.metalMB, T.texBytes / 1048576.0, T.bufBytes / 1048576.0, g.heapMB, g.heapHeldMB);
  sec.clear(); if (phase == 1 && t - readyAt >= skip) phase = 2;
  const bool late = phase == 0 && t - begun > LOAD_MOST; if (!late && !(phase == 2 && t - readyAt >= most)) return;
  std::sort(frames.begin(), frames.end()); const double N = std::max(1, all.n);
  line("PHONE-SUM label=%s preset=%s %s frame=%.1f p95=%.1f worst=%.1f gpu=%.2f gpuworst=%.1f step=%.1f draw=%.1f mem=%.0f left=%.0f heat=%s stalls=%d dist=%.0f px=%dx%d scale=%.2f noshader=%d shown=%.0f uneven=%.0f", label.c_str(), preset(), late ? "NEVER-READY" : "ok", all.dt / N, frames.empty() ? 0 : frames[(size_t)(.95 * (frames.size() - 1))], all.worst, all.gpu / std::max(1, all.gpuN), all.gpuWorst, all.step / N, all.cpu / N, memMost, leftLeast < 1e9 ? leftLeast : 0, heatName(g.heat), (int)num("stalls"), h.dist, args().w, args().h, sc, T.missingShaders, all.shown, all.uneven);
  platformGauge(false); phase = 3; shotIn = 5; eng::drawAside = true;
}
}  // namespace app::measure
