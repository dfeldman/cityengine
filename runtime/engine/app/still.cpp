// app/still.cpp — what one switch costs on a phone (tools/phone.sh still, IOS.md). --measure=... --still="NAME:field=B/A,field=B/A;..." --still-at=60,250,450,650 --still-load=4
// The ride goes to each place (metres of its route), stands still there (paused: same camera, same traffic) and every item flips A B A B ... PAIRS times; reported: the median of B less the mean of the two A beside it, and the middle half.
// LOAD pictures are made for each one shown, so the GPU is never idle and its clock stays at the top; without that it slows down until any load just fits the frame, and milliseconds mean nothing.
// Fields: those of quality.h that may change in a ride (options.cpp live()), d0..d11 = the renderer's measuring switches (render.cpp dbg), up = the way to full size (render.hpp upscaler). "passes": the GPU's time pass by pass; "shaders": the scene without each of its shaders in turn
#include "measure.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <vector>
#include "app.hpp"
#include "platform.hpp"
#include "render.hpp"
#include "ride_port.h"
#include "ui/options.hpp"
namespace app::measure {
struct Set { std::string k; float a = 0, b = 0; }; struct Item { std::string name; std::vector<Set> s; };
static std::vector<Item> items, now_; static std::vector<double> at; static int load = 4; static bool holding = false; constexpr int PAIRS = 5, SETTLE = 24, LOOK = 60, SHADERS = 18; constexpr double WAIT_S = 2.5;
static std::vector<std::string> cut(const std::string& t, char c) { std::vector<std::string> o; std::stringstream s(t); for (std::string p; std::getline(s, p, c);) if (!p.empty()) o.push_back(p); return o; }
void stillInit(const std::map<std::string, std::string>& o) {
  const auto i = o.find("still"); if (i == o.end()) return; const auto l = o.find("still-load"); if (l != o.end()) load = std::max(1, std::atoi(l->second.c_str())); const auto p = o.find("still-at"); for (auto& d : cut(p == o.end() ? "60,250,450,650" : p->second, ',')) at.push_back(std::atof(d.c_str()));
  for (auto& t : cut(i->second, ';')) { Item q; const size_t c = t.find(':'); q.name = t.substr(0, c); if (c != std::string::npos) for (auto& f : cut(t.substr(c + 1), ',')) { Set s; char k[64] = {}; if (std::sscanf(f.c_str(), "%63[^=]=%f/%f", k, &s.b, &s.a) == 3) { s.k = k; q.s.push_back(s); } } items.push_back(q); }
}
bool stillOn() { return !items.empty(); }
int extra() { return holding ? load - 1 : 0; }
static void put(const Item& q, bool b) { for (auto& s : q.s) { const float v = b ? s.b : s.a; if (s.k[0] == 'd' && std::isdigit((unsigned char)s.k[1])) eng::dbg[std::clamp(std::atoi(s.k.c_str() + 1), 0, 11)] = v; else if (s.k == "up") eng::upscaler = (int)v; else options::script(s.k + "=" + std::to_string(v)); } }
static double mid(std::vector<double> v, double f = 0.5) { if (v.empty()) return 0; std::sort(v.begin(), v.end()); return v[(size_t)(f * (double)(v.size() - 1) + 0.5)]; }
/** in the ride: false when all places are done */
bool stillStep(godot::RidePort* r, double dist) {
  static size_t place = 0, item = 0; static int seg = -1; static double from = 0, b0 = 0; static int64_t f0 = 0; static std::vector<double> ms; const Gauge g = platformGaugeRead(); const double t = now();
  if (!holding) { if (place >= at.size()) return false; if (dist < at[place]) return true; r->set_paused(true); holding = true; from = t; item = 0; seg = -2; now_ = items; eng::shadersWanted = true; return true; }
  if (seg == -2) { if (t - from < WAIT_S) return true; seg = -1; const auto h = r->hud(); say("STILL-PLACE %d dist=%.0f at=%.0f,%.0f heat=%d draws=%d mtri=%.2f", (int)place, dist, h.x, h.z, g.heat, eng::stats.draws, eng::stats.prims / 1e6);
    std::vector<Item> o; for (auto& q : now_) if (q.name != "shaders") o.push_back(q); else { auto sh = eng::shadersShown; std::sort(sh.begin(), sh.end(), [](auto& a, auto& b) { return a.prims > b.prims; }); for (size_t i = 0; i < sh.size() && i < (size_t)SHADERS; i++) { Item x; x.name = "sh-" + sh[i].key + "-n" + std::to_string(sh[i].draws) + "-k" + std::to_string(sh[i].prims / 1000); x.s = {{"d0", 0, (float)sh[i].id}}; o.push_back(x); } } now_ = o; }
  if (item >= now_.size()) { holding = false; r->set_paused(false); place++; return place < at.size(); }
  const Item& q = now_[item]; const bool passes = q.name == "passes";
  if (seg < 0) { seg = 0; ms.clear(); put(q, false); platformGauge(true, passes); f0 = g.framesAll; from = -1; return true; }
  if (from < 0) { if (g.framesAll - f0 < SETTLE) return true; from = t; f0 = g.framesAll; b0 = g.busyAll; if (passes) platformPasses(); return true; }
  if (g.framesAll - f0 < LOOK) return true; ms.push_back((g.busyAll - b0) / (double)(g.framesAll - f0)); seg++;
  if (passes) { say("STILL-PASSES %d busy=%.2f %s", (int)place, ms[0], platformPasses().c_str()); platformGauge(true); seg = -1; item++; return true; }
  if (seg <= PAIRS * 2) { put(q, seg & 1); f0 = g.framesAll; from = -1; return true; }
  std::vector<double> a, d; for (size_t i = 0; i < ms.size(); i += 2) a.push_back(ms[i]); for (size_t i = 1; i + 1 < ms.size(); i += 2) d.push_back(ms[i] - (ms[i - 1] + ms[i + 1]) / 2);
  say("STILL %d %s a=%.2f diff=%.2f lo=%.2f hi=%.2f drift=%.2f heat=%d noshader=%d gpuerr=%d", (int)place, q.name.c_str(), mid(a), mid(d), mid(d, .25), mid(d, .75), a.back() - a[0], g.heat, eng::stats.missingShaders, eng::stats.gpuErrors); seg = -1; item++; return true;
}
}  // namespace app::measure
