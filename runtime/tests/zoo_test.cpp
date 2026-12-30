// zoo_test — geo/zoo.hpp against runtime/golden/out/zoo.json (golden/zoo.ts): where the animals of fourteen herds go over 100 s, their wading, rocks and fences
#include <cstdio>
#include <fstream>
#include <algorithm>
#include <sstream>
#include "json.hpp"
#include "profile/profile.hpp"
#include "zoo.hpp"
using namespace geo;
/** the golden ran the herds of both cities in one list, in the order of their draw */
static places::ZooHerds bothCities() {
  places::ZooHerds all;
  for (const char* c : {"san-francisco", "paris-centre"}) { const ProfilePtr p = profile::load(".", c); for (const auto& h : p->places<places::ZooHerds>().herds) if (h.name.find("-deer") == std::string::npos || h.draw < 50) all.herds.push_back(h); }
  std::sort(all.herds.begin(), all.herds.end(), [](const auto& a, const auto& b) { return a.draw < b.draw; });
  return all;
}
int main() {
  const places::ZooHerds list = bothCities();
  std::ifstream f("runtime/golden/out/zoo.json"); if (!f) { std::printf("FAIL no golden\n"); return 1; } std::stringstream ss; ss << f.rdbuf(); const Json G = Json::parse(ss.str()); long checks = 0, bad = 0; double worst = 0; std::string at;
  auto near = [&](double a, double b, double tol, const char* w) { checks++; const double e = std::fabs(a - b); worst = std::max(worst, e); if (!(e <= tol) && ++bad <= 15) std::printf("  FAIL %s %s: %.12g want %.12g\n", at.c_str(), w, a, b); };
  auto H = [](double x, double z) { return 2 + 0.8 * std::fabs(std::fmod(x * 0.013 + z * 0.007, 2) - 1); };
  for (const Json& r : G["runs"].a) {
    zoo::Zoo z(Projection({r["city"].a[0].n, r["city"].a[1].n}), list); z.rawHeightAt = H; z.wet = [](double x, double q) { const double k = std::fmod((x + q) * 0.02, 2); return k > 0.9 || k < -1.1; }; z.surface = [](double x, double, double& s) { if (!(std::fmod(x, 3) > 1)) return false; s = 1.9; return true; };
    for (const auto& kv : G["clips"].o) for (const Json& c : kv.second.a) z.clips[kv.first].push_back({c["name"].s, c["secs"].n});
    zoo::Pen& pen = z.pens[(size_t)r["herd"].n]; at = pen.herd->name; z.time += 0.1; z.load(pen); size_t row = 0;
    for (int k = 0; k < 1500; k++) { z.time += 1.0 / 15; for (auto& b : pen.beasts) z.step(pen, b, 1.0 / 15); if (k % 50) continue; const auto& w = r["rows"].a[row++].a; near((double)pen.beasts.size() * 7, (double)w.size(), 0, "animals"); if (pen.beasts.size() * 7 != w.size()) break;
      for (size_t i = 0; i < pen.beasts.size(); i++) { const zoo::Beast& b = pen.beasts[i]; const double v[7] = {b.at.x, b.at.z, b.heading, b.sink, (double)b.clip, b.fade, b.y}; for (size_t j = 0; j < 7; j++) near(v[j], w[i * 7 + j].n, 1e-6, "animal"); } }
    near((double)pen.rocks.size(), (double)r["rocks"].a.size(), 0, "rocks"); near((double)(pen.rocks.size() + pen.shrubs.size()), r["planted"].n, 0, "dressing"); for (size_t i = 0; i < pen.rocks.size() && i < r["rocks"].a.size(); i++) near(pen.rocks[i].x, r["rocks"].a[i].a[0].n, 1e-9, "rock x");
    if (r["fence"].type == Json::Obj) { const auto bs = z.fence(pen); near((double)bs.size(), r["fence"]["n"].n, 0, "fence n"); double s = 0; size_t i = 0; auto add = [&](double v) { s += (double)(float)v * ((double)(i++ % 97) + 1); };
      for (const auto& b : bs) { const double cy = std::cos(b.yaw), sy = std::sin(b.yaw), cp = std::cos(b.pitch), sp = std::sin(b.pitch); const double m[16] = {b.sx * cy, 0, -b.sx * sy, 0, b.sy * sy * sp, b.sy * cp, b.sy * cy * sp, 0, b.sz * sy * cp, -b.sz * sp, b.sz * cy * cp, 0, b.x, b.y, b.z, 1}; for (double v : m) add(v); } near(s / 1e6, r["fence"]["sum"].n / 1e6, 1e-5, "fence"); }
  }
  std::printf("zoo: %ld checks, %ld failed, worst %.2g\n", checks, bad, worst); return bad ? 1 : 0;
}
