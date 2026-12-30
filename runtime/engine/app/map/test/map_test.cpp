// map_test.cpp — the map alone: asserts on search and coordinates, then offscreen shots of a scripted session. Build: test/build.sh
#include <cassert>
#include <chrono>
#include <cmath>
#include <set>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <mach/mach.h>
#include "app.hpp"
#include "datafs.hpp"
#include "engine/gd.hpp"
#include "map.hpp"
#include "map_build.hpp"
#include "map_font.hpp"
#include "map_search.hpp"
#include "platform.hpp"
#include "render.hpp"
#include "sokol_app.h"
// window.inl (inside platform_apple.mm) calls the shell; the test has no window
namespace app {
Args& args() { static Args a; return a; }
double now() { static const auto t = std::chrono::steady_clock::now(); return std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); }
void start(int, char**) {} bool step(double) { return true; } void rendered() {} int exitCode() { return 0; } void stop() {}
void key(int, bool) {} void look(float, float) {} void tap(char) {}
}
namespace m = app::map;
static void asserts() {
  assert(m::normalize("Sacr\xC3\xA9-C\xC5\x93ur") == "sacre coeur"); assert(m::normalize("saintMerri") == "saint merri"); assert(m::normalize("Fisherman\xE2\x80\x99s  Wharf!") == "fishermans wharf"); assert(m::normalize("\xC3\x89glise") == "eglise");
  std::vector<m::Place> v; for (const char* n : {"Sacr\xC3\xA9-C\xC5\x93ur", "Transamerica Pyramid", "Coit Tower", "City Hall", "Rue de Rivoli", "Place de Rivoli Hotel"}) { m::Place p; p.name = n; m::prepare(p, ""); v.push_back(p); }
  auto first = [&](const char* q) { auto r = m::search(v, q, 10); return r.empty() ? std::string() : v[r[0]].name; };
  assert(first("sacre coeur") == v[0].name); assert(first("transamerca") == "Transamerica Pyramid"); assert(first("coit") == "Coit Tower" && m::search(v, "coit", 10).size() == 1); assert(first("RIVOLI rue") == "Rue de Rivoli"); assert(m::search(v, "zzzz", 10).empty()); assert(m::search(v, "  ", 10).empty());
  double a, b;
  assert(m::parseCoords("48.854774, 2.362375", a, b) && std::fabs(a - 48.854774) < 1e-9 && std::fabs(b - 2.362375) < 1e-9);
  assert(m::parseCoords(" (37.7949 -122.3937) ", a, b) && b < -122); assert(m::parseCoords("48.8547\xC2\xB0 N, 2.3623\xC2\xB0 W", a, b) && b < 0);
  assert(m::parseCoords("https://www.google.com/maps/@48.8584,2.2945,17z", a, b) && std::fabs(b - 2.2945) < 1e-9);
  assert(!m::parseCoords("12 14", a, b)); assert(!m::parseCoords("1 Kearny Street", a, b)); assert(!m::parseCoords("95.0, 2.0", a, b)); assert(!m::parseCoords("48.85, 2.35 rue", a, b));
  std::puts("asserts ok");
}
// the labels of two builds 150 px apart: how many of those in the overlap stay where they were
static void stability(const std::string& repo, const std::string& city, double x, double z) {
  std::vector<m::Place> places; auto base = m::loadBase(repo, city, places); m::loadLandmarks(repo, *base, places); m::TileCache tiles;
  for (double s : {0.13, 0.33, 0.9, 2.6}) {
    std::vector<std::pair<int, int>> miss; auto key = [](const m::Scene& sc, const m::Label& l) { std::string k; for (uint32_t i = l.first; i < l.first + l.n; i++) k += m::utf8(sc.glyphs[i].cp); return k + "@" + std::to_string((int)std::lround((sc.v.cx * sc.v.s + l.x) / 4)) + "," + std::to_string((int)std::lround((-sc.v.cz * sc.v.s + l.y) / 4)); };
    auto a = m::build({*base, tiles, places, {x, z, s, 1280, 800, 1}}, miss), b = m::build({*base, tiles, places, {x + 150 / s, z, s, 1280, 800, 1}}, miss);
    std::set<std::string> in; for (auto& l : b->labels) in.insert(key(*b, l)); int n = 0, kept = 0;
    for (auto& l : a->labels) { const double px = l.x - 150; if (std::fabs(px) > 640 || std::fabs(l.y) > 400 || std::fabs(l.x) > 640) continue; n++; kept += in.count(key(*a, l)); }
    std::printf("labels z %.2f: %d of %d kept after a 150 px pan\n", s, kept, n);
  }
}
int main(int argc, char** argv) {
  std::setvbuf(stdout, nullptr, _IOLBF, 1 << 14); asserts(); if (argc < 2) return 0;
  const std::string repo = "/Users/dfeldman/cityengine", out = repo + "/runtime/build/map-shots/", city = argv[1]; const float dpi = argc > 2 ? (float)std::atof(argv[2]) : 1; const int lw = argc > 3 ? std::atoi(argv[3]) : 1280, lh = argc > 4 ? std::atoi(argv[4]) : 800, W = (int)(lw * dpi), H = (int)(lh * dpi); const std::string tag = dpi == 1 && lw == 1280 ? "" : "-x" + std::to_string(W);
  geo::datafs::setRoot(repo); if (!platformOffscreen()) return 1; eng::renderInit("", false);
  godot::SceneTree* t = godot::SceneTree::get(); t->root->set_size(godot::Vector2i(W, H)); t->root->add_child(memnew(godot::Camera3D)); eng::cover3D(true);
  m::Rider r; eng::cover3D(true); for (int i = 0; i < 10; i++) platformPool([&] { eng::renderFrame(W, H, app::now()); });
  double rss0 = 0; { task_vm_info_data_t i; mach_msg_type_number_t n = TASK_VM_INFO_COUNT; task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&i, &n); rss0 = i.phys_footprint / 1048576.0; }
  std::printf("closed baseline footprint %.0f MB\n", rss0); m::start(repo, city); m::open(true);
  auto frame = [&](double dt = 1.0 / 60) { platformPool([&] { m::draw(W, H, dpi, dt, r); eng::renderFrame(W, H, app::now()); }); };
  auto rss = [] { task_vm_info_data_t i; mach_msg_type_number_t n = TASK_VM_INFO_COUNT; task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&i, &n); return i.phys_footprint / 1048576.0; };
  auto settle = [&] { const double t0 = app::now(); int calm = 0; while (app::now() - t0 < 60 && calm < 20) { frame(); calm = m::mapStats().ready && app::now() - t0 > 0.5 ? calm + 1 : 0; std::this_thread::sleep_for(std::chrono::milliseconds(12)); } if (calm < 20) std::printf("  (not settled)\n"); };
  auto shot = [&](const std::string& name) {
    settle(); double ms = 0; constexpr int N = 60; for (int i = 0; i < N; i++) { const auto a = std::chrono::steady_clock::now(); platformPool([&] { m::draw(W, H, dpi, 1.0 / 60, r); }); ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); frame(); }
    double cpu = 0; frame(); cpu = eng::stats.cpuMs; eng::capture(out + city + tag + "-" + name + ".png"); const m::MapStats s = m::mapStats();
    if (const char* p = std::getenv("MAP_PAUSE"); p && name == p) { std::printf("paused\n"); std::this_thread::sleep_for(std::chrono::seconds(25)); }
    std::printf("%-10s draw %.2f ms render %.2f ms verts %zu build %.0f ms map %.0f MB footprint +%.0f MB places %zu load %.0f ms errors %d\n", name.c_str(), ms / N, cpu, s.verts, s.buildMs, s.bytes / 1048576.0, rss() - rss0, s.places, s.loadMs, eng::stats.gpuErrors);
  };
  settle();
  const bool paris = city.rfind("paris", 0) == 0;
  double x = 0, z = 0; m::toCity(paris ? 48.8566 : 37.7946, paris ? 2.3445 : -122.3999, x, z);
  r.valid = true; r.x = x; r.z = z; r.heading = 0.9; r.haveDest = true; r.destX = x + 900; r.destZ = z - 250; r.destName = "Destination";
  for (int i = 0; i <= 30; i++) r.route.push_back({x + i * 30, z - (i > 15 ? (i - 15) * 16.6 : 0)});
  const double fit = std::min(W / 30000.0, H / 15000.0);
  const std::vector<std::pair<const char*, double>> zooms = {{"z0-city", paris ? fit : 0.07}, {"z1", 0.13}, {"z2", 0.33}, {"z3", 0.9}, {"z4", 2.6}, {"z5", 6}};
  double cx0 = x, cz0 = z; if (paris) m::toCity(48.855, 2.27, cx0, cz0); else m::toCity(37.776, -122.44, cx0, cz0);
  for (auto& q : zooms) { m::view(q.second < 0.2 ? cx0 : x, q.second < 0.2 ? cz0 : z, q.second * dpi); shot(q.first); }
  // search: open, type, shoot, choose
  m::view(x, z, 0.33 * dpi); frame(); m::text('/'); double typeWorst = 0; for (const char* p = paris ? "eglise saint" : "ferry build"; *p; p++) { const double a = app::now(); m::text((uint32_t)*p); typeWorst = std::max(typeWorst, (app::now() - a) * 1000); } std::printf("keystroke worst %.2f ms\n", typeWorst); shot("search");
  m::key(SAPP_KEYCODE_ENTER, true); for (int i = 0; i < 120; i++) { frame(); std::this_thread::sleep_for(std::chrono::milliseconds(10)); } shot("chosen");
  // a drag with inertia and a wheel zoom, timed while the worker rebuilds
  m::key(SAPP_KEYCODE_ESCAPE, true); double worst = 0, sum = 0; int n = 0;
  m::mouse(0, true, 700, 400); for (int i = 1; i < 90; i++) { m::move(700 - i * 8, 400 + i * 2); const auto a = std::chrono::steady_clock::now(); platformPool([&] { m::draw(W, H, dpi, 1.0 / 60, r); }); double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); platformPool([&] { m::draw(W, H, dpi, 0, r); eng::renderFrame(W, H, app::now()); }); ms = std::max(ms, 0.0) + eng::stats.cpuMs; worst = std::max(worst, ms); sum += ms; n++; std::this_thread::sleep_for(std::chrono::milliseconds(8)); } m::mouse(0, false, 0, 580);
  for (int i = 0; i < 120; i++) { if (i % 12 == 0) m::wheel(i < 60 ? -1.f : 1.f, 640, 400); const auto a = std::chrono::steady_clock::now(); platformPool([&] { m::draw(W, H, dpi, 1.0 / 60, r); }); double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); platformPool([&] { m::draw(W, H, dpi, 0, r); eng::renderFrame(W, H, app::now()); }); ms = std::max(ms, 0.0) + eng::stats.cpuMs; worst = std::max(worst, ms); sum += ms; n++; std::this_thread::sleep_for(std::chrono::milliseconds(8)); }
  std::printf("moving: whole frame (draw+render) avg %.2f ms worst %.2f ms\n", sum / n, worst);
  m::mouse(0, true, 600, 500); m::mouse(0, false, 600, 500); frame(); shot("click");
  m::open(false); frame(); m::open(true); shot("reopen");
  // leak watch: the same tour five times over, then closed
  for (int round = 0; round < 5; round++) { for (double q : {0.33, 0.9, 2.6}) { m::view(x + round * 40, z, q * dpi); settle(); } m::open(false); for (int i = 0; i < 20; i++) { frame(); std::this_thread::sleep_for(std::chrono::milliseconds(10)); } std::printf("round %d closed footprint +%.0f MB map %.0f MB\n", round, rss() - rss0, m::mapStats().bytes / 1048576.0); m::open(true); }
  if (std::getenv("MAP_PAUSE")) { m::open(false); for (int i = 0; i < 20; i++) frame(); std::printf("paused\n"); std::this_thread::sleep_for(std::chrono::seconds(25)); }
  std::printf("atlas resets %d\n", m::mapStats().atlasResets);
  stability(repo, city, x, z);
  return 0;
}
