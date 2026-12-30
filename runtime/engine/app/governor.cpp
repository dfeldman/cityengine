// app/governor.cpp — a phone runs at an even 30 pictures a second, always (25 would stand 2 and 3 refreshes by turns on a 60 Hz screen); this keeps it there when the phone gets warm: the render scale in small steps between FLOOR and the preset's, then the dear switches off one by one. Phones only; --gov=0 turns it off, --gov=1 on in a measured ride.
// Signals: the frames that came, and the phone's heat. NOT the GPU's milliseconds: it lowers its clock until any load just fits the frame (31 of 33 ms on a cool phone at LOW, and a first version that went by them sank to the floor for nothing). Up is a trial after a quiet while; one that failed makes the next wait longer.
#include "governor.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "app.hpp"
#include "engine/gd.hpp"
#include "tune.hpp"
#include "platform.hpp"
#include "quality.h"
#include "ui/options.hpp"
namespace app::governor {
TUNE(double, GOV_FLOOR, 0.42); TUNE(double, GOV_STEP, 0.03); TUNE(double, GOV_CAP, 30); TUNE(int, GOV_LATE, 4); TUNE(double, GOV_BUSY, 0.75); TUNE(double, GOV_HOT_S, 20); TUNE(double, GOV_FPS, 0.95);   // of each side; seconds on end that came late before it acts; late frames count as the GPU's fault above this share of a frame; seconds hot for each step down; share of the wanted frames that must come
TUNE(double, GOV_UP_S, 12); TUNE(double, GOV_UP_MOST_S, 180);   // quiet seconds before a step up (doubles after each that failed)
struct Cut { const char* k; int gq::Cfg::*f; int to; }; static const Cut CUTS[] = {{"rayGlass", &gq::Cfg::rayGlass, 0}, {"rayMirrors", &gq::Cfg::rayMirrors, 0}, {"msaa", &gq::Cfg::msaa, 0}, {"rayBounce", &gq::Cfg::rayBounce, 0}};   // dearest first and least missed
static State st; const State& state() { return st; }
void step(double dt, bool playing, double userCap) {
  static double t = 0, busy0 = 0, quiet = 0, wait = 0, still = 3; static int n = 0, bad = 0; static int64_t f0 = 0; static bool begun = false, tried = false; static std::vector<std::pair<int, int>> off; auto* root = godot::SceneTree::get()->root;
  if (!begun) { begun = true; platformGauge(true); st.scale = root->scale3d; wait = GOV_UP_S; } const double most = std::max((double)GOV_FLOOR, gq::cfg().scale3d);
  args().cap = userCap > 0 ? userCap : (double)GOV_CAP; if (!playing || dt > 0.25) { t = n = 0; still = 2; const Gauge g = platformGaugeRead(true); busy0 = g.busyAll; f0 = g.framesAll; return; }
  if (still > 0) { still -= dt; const Gauge g = platformGaugeRead(true); busy0 = g.busyAll; f0 = g.framesAll; t = n = 0; return; }
  t += dt; n++; if (t < 1) return; const Gauge g = platformGaugeRead(true); const double want = args().cap > 0 ? args().cap : 60, fps = n / t, b = (g.busyAll - busy0) / std::max<double>(1, (double)(g.framesAll - f0)), share = b * want / 1000; const double secs = t; busy0 = g.busyAll; f0 = g.framesAll; t = n = 0; st.gpu = b; st.heat = g.heat;
  auto go = [&](double s) { st.scale = std::clamp(s, (double)GOV_FLOOR, most); root->set_scaling_3d_scale((float)st.scale); st.moves++; still = 0.4; };
  static double hot = 0; hot = g.heat >= 2 ? hot + secs : 0; const bool warm = hot >= GOV_HOT_S; if (warm) hot = 0; const bool over = warm || (fps < want * GOV_FPS && share > GOV_BUSY);   // hot for a while: a step, and another as long as it stays so; or late, and not for the processor's sake
  if (over) bad++; else bad = 0;
  if (over) { quiet = 0; if (bad < GOV_LATE && !warm) return;   // (a hitch when tiles arrive is no reason)
    bad = 0; if (tried) { tried = false; wait = std::min((double)GOV_UP_MOST_S, wait * 2); }
    if (st.scale > GOV_FLOOR + 0.001) { go(st.scale - GOV_STEP * (fps < want * 0.8 ? 2 : 1)); return; }
    for (int i = 0; i < (int)std::size(CUTS); i++) if (gq::cfg().*CUTS[i].f > CUTS[i].to) { off.push_back({i, gq::cfg().*CUTS[i].f}); options::script(std::string(CUTS[i].k) + "=" + std::to_string(CUTS[i].to)); st.cuts++; still = 1; return; } return; }
  if (g.heat >= 2) quiet = 0; else quiet += secs; if (quiet < wait) return; quiet = 0;
  if (tried) wait = std::max((double)GOV_UP_S, wait * 0.75);   // the last one held
  if (!off.empty()) { options::script(std::string(CUTS[off.back().first].k) + "=" + std::to_string(off.back().second)); off.pop_back(); st.cuts--; tried = true; still = 1; return; }
  if (st.scale < most - 0.001) { tried = true; go(st.scale + GOV_STEP); }
}
}  // namespace app::governor
