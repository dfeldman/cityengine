// app/window_script.cpp — ENGINE_DO and ENGINE_LIVE: the game driven by a list of steps instead of hands (tests, pictures)
#include <cctype>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include "app.hpp"
#include "platform.hpp"
#include "render.hpp"
#include "ui/options.hpp"
#include "window.hpp"
#include "sokol_app.h"
#include "datapacks_port.h"
namespace app { extern bool rush, resting; }   // loading.cpp
namespace app::window {
// ENGINE_DO='4:key P;5:drag 600,400,700,420;6:state;7:type coit;8:shot /tmp/a.png;9:end': events through onEvent, that many seconds after the ride is ready; `state` prints what they did
// (paste gives its text straight to the game: the test leaves the machine's clipboard alone)
void script() {
  struct Step { double t; std::string act, arg; }; static std::vector<Step> steps; static size_t at = 0; static double t0 = -1; static bool init = false; static std::string shot;
  if (!init) { init = true; if (const char* e = std::getenv("ENGINE_DO")) { std::stringstream in(e); std::string x; while (std::getline(in, x, ';')) { const size_t c = x.find(':'), sp = x.find(' ', c); if (c == std::string::npos) continue; steps.push_back({std::atof(x.c_str()), x.substr(c + 1, sp == std::string::npos ? sp : sp - c - 1), sp == std::string::npos ? "" : x.substr(sp + 1)}); } } }
  if (!shot.empty()) { platformGrab(false); std::printf("DO shot %s %s\n", shot.c_str(), eng::capture(shot) ? "ok" : "FAILED"); shot.clear(); }
  // ENGINE_LIVE=<folder>: the game stays up and takes steps from <folder>/cmd, one a line ("look x=.. z=..", "shot f.png", "shaders", "wait 0.5"), as runtime/tools/live.py writes them; <folder>/done says they are over
  static const char* live = std::getenv("ENGINE_LIVE"); static bool busy = false; static int tick = 0;
  if (live && at >= steps.size()) {
    if (busy) { busy = false; std::ofstream(std::string(live) + "/done") << app::toolsState() << "\n"; }
    if (app::resting || ++tick % 4 == 0) { const std::string f = std::string(live) + "/cmd"; std::ifstream in(f); if (in) { std::string l; steps.clear(); at = 0; t0 = app::now(); while (std::getline(in, l)) { const size_t sp = l.find(' '); if (!l.empty()) steps.push_back({0, l.substr(0, sp), sp == std::string::npos ? "" : l.substr(sp + 1)}); } in.close(); std::remove(f.c_str()); busy = true; } }
  }
  app::resting = live && at >= steps.size(); if (at >= steps.size()) return; if (t0 < 0) { static const bool now = std::getenv("ENGINE_DO_NOW") != nullptr;   // (ENGINE_DO_NOW: from the start, not from when the ride is ready)
    if (!now && app::toolsState().rfind("ready=1", 0) != 0) return; t0 = app::now(); }
  auto send = [](sapp_event_type t, auto fill) { sapp_event e{}; e.type = t; fill(e); onEvent(&e); };
  while (at < steps.size() && app::now() - t0 >= steps[at].t) {
    if (steps[at].act == "until") {   // "9:until job=3": waits (240 s at most) for the state to say so; the clock stands at 9 meanwhile
      static double since = -1; if (since < 0) since = app::now(); static const bool hurry = live || std::getenv("GP_STUDIO_TILE"); app::rush = hurry && steps[at].arg == "idle=1"; const bool ok = app::toolsState().find(steps[at].arg) != std::string::npos; t0 = app::now() - steps[at].t; if (!ok && app::now() - since < 240) return;
      std::printf("DO until %s: %s after %.1f s\n", steps[at].arg.c_str(), ok ? "yes" : "NEVER", app::now() - since); since = -1; app::rush = false; at++; continue;
    }
    if (steps[at].act == "frames") {   // "frames 30": that many pictures, however long they take (the light gathers over some)
      static int64_t from = -1; if (from < 0) from = eng::stats.frames; t0 = app::now() - steps[at].t; if (eng::stats.frames - from < std::atoi(steps[at].arg.c_str())) return; from = -1; at++; continue;
    }
    if (steps[at].act == "bench") {   // "bench 200 name": that many frames of what is shown, as fast as they come: a frame's time, and on Metal the GPU's, pass by pass (vertex + fragment)
      constexpr int WARM = 40; static int64_t from = -1; static double b0 = 0, list = 0; static bool cap = false; t0 = app::now() - steps[at].t; if (from < 0) { from = eng::stats.frames; cap = app::args().uncap; app::args().uncap = true; } const int64_t k = eng::stats.frames - from; if (k < WARM) return;
      if (k == WARM) platformBenchStart();
      if (k == WARM) b0 = app::now(), list = 0; list += eng::stats.listMs; const int want = std::max(1, std::atoi(steps[at].arg.c_str())); if (k < WARM + want) return; std::string gpu;
      gpu = platformBenchStop();
      std::printf("BENCH %s frame=%.2f list=%.2f draws=%d Mtri=%.2f %s\n", steps[at].arg.c_str(), (app::now() - b0) * 1000 / (double)(k - WARM), list / (double)(k - WARM + 1), eng::stats.draws, (double)eng::stats.prims / 1e6, gpu.c_str()); std::fflush(stdout); from = -1; app::args().uncap = cap; at++; continue;
    }
    const Step s = steps[at++]; float v[8] = {}; const int n = std::sscanf(s.arg.c_str(), "%f,%f,%f,%f,%f,%f,%f,%f", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7);
    if (s.act == "key") {
      static const std::map<std::string, int> K = {{"Space", SAPP_KEYCODE_SPACE}, {"Esc", SAPP_KEYCODE_ESCAPE}, {"Enter", SAPP_KEYCODE_ENTER}, {"Left", SAPP_KEYCODE_LEFT}, {"Right", SAPP_KEYCODE_RIGHT}, {"Up", SAPP_KEYCODE_UP}, {"Down", SAPP_KEYCODE_DOWN}, {"F3", SAPP_KEYCODE_F3}};
      const auto k = K.find(s.arg); const int c = k != K.end() ? k->second : std::toupper(s.arg.empty() ? ' ' : s.arg[0]);
      send(SAPP_EVENTTYPE_KEY_DOWN, [&](sapp_event& e) { e.key_code = (sapp_keycode)c; }); if (k == K.end()) send(SAPP_EVENTTYPE_CHAR, [&](sapp_event& e) { e.char_code = (uint32_t)s.arg[0]; }); send(SAPP_EVENTTYPE_KEY_UP, [&](sapp_event& e) { e.key_code = (sapp_keycode)c; });
    } else if (s.act == "type") { for (char c : s.arg) send(SAPP_EVENTTYPE_CHAR, [&](sapp_event& e) { e.char_code = (uint32_t)c; }); }
    else if (s.act == "down" || s.act == "up") send(s.act == "down" ? SAPP_EVENTTYPE_KEY_DOWN : SAPP_EVENTTYPE_KEY_UP, [&](sapp_event& e) { e.key_code = (sapp_keycode)std::toupper(s.arg.empty() ? ' ' : s.arg[0]); });   // a letter held, and let go
    else if (s.act == "paste") app::pasted(s.arg);
#if defined(__APPLE__) && !defined(ENGINE_IOS)
    else if (s.act == "nskey") macKeyPress(s.arg);   // "9 v cmd": a true key press through the window (key code, letter or -, cmd ctrl shift alt)
#endif
    else if (s.act == "wheel") send(SAPP_EVENTTYPE_MOUSE_SCROLL, [&](sapp_event& e) { e.mouse_x = 640; e.mouse_y = 400; e.scroll_y = v[0]; });
    else if (s.act == "drag" && n >= 4) {
      const auto b = n > 4 && v[4] ? SAPP_MOUSEBUTTON_RIGHT : SAPP_MOUSEBUTTON_LEFT; send(SAPP_EVENTTYPE_MOUSE_DOWN, [&](sapp_event& e) { e.mouse_x = v[0]; e.mouse_y = v[1]; e.mouse_button = b; });
      for (int i = 1; i <= 8; i++) send(SAPP_EVENTTYPE_MOUSE_MOVE, [&](sapp_event& e) { e.mouse_x = v[0] + (v[2] - v[0]) * i / 8; e.mouse_y = v[1] + (v[3] - v[1]) * i / 8; e.mouse_dx = (v[2] - v[0]) / 8; e.mouse_dy = (v[3] - v[1]) / 8; });
      send(SAPP_EVENTTYPE_MOUSE_UP, [&](sapp_event& e) { e.mouse_x = v[2]; e.mouse_y = v[3]; e.mouse_button = b; });
    } else if (s.act == "touch" && (n == 4 || n == 8)) {   // one finger x,y,x2,y2, or two: a's start and end, then b's
      const int f = n / 4; auto put = [&](float k) { return [&, k](sapp_event& e) { e.num_touches = f; for (int i = 0; i < f; i++) { const float* q = v + i * 4; e.touches[i].identifier = (uintptr_t)i + 1; e.touches[i].changed = true; e.touches[i].pos_x = q[0] + (q[2] - q[0]) * k; e.touches[i].pos_y = q[1] + (q[3] - q[1]) * k; } }; };
      send(SAPP_EVENTTYPE_TOUCHES_BEGAN, put(0)); for (int i = 1; i <= 8; i++) send(SAPP_EVENTTYPE_TOUCHES_MOVED, put(i / 8.f)); send(SAPP_EVENTTYPE_TOUCHES_ENDED, put(1));
    } else if (s.act == "shot") { shot = s.arg; platformGrab(true);
#ifdef ENGINE_IOS
      if (!shot.empty() && shot[0] != '/') shot = platformDocs() + "/" + shot;   // (a bare name: into the phone's Documents)
#endif
    }
    else if (s.act == "city") app::restartRide(s.arg);   // the other city, as the menu does it
    else if (s.act == "look") { if (!app::look(s.arg)) std::printf("DO look: cannot read \"%s\"\n", s.arg.c_str()); }
    else if (s.act == "who") app::whoStep(s.arg);
    else if (s.act == "studio") app::studioStep(s.arg); else if (s.act == "clock" && n >= 1) { app::clockTo(v[0]); t0 = app::now() - s.t; }   // studio_port.h: the next thing on the plain ground
    else if (s.act == "go" && n >= 2) app::goStep(v[0], v[1]);   // the rider himself: birds, people and traffic live round him
    else if (s.act == "q") app::options::script(s.arg);   // a field of the graphics settings, now (quality.h; those the tile workers read wait for new tiles)
    else if (s.act == "dbg") { int i = 0; float x = 0; if (std::sscanf(s.arg.c_str(), "%d %f", &i, &x) == 2 && i >= 0 && i < 8) eng::dbg[i] = x; }
    else if (s.act == "shaders") { const int n = eng::reloadShaders(); std::printf("DO shaders %d\n", n); }
    else if (s.act == "focus" && n >= 2) godot::DataPacks::sweep_focus((int)v[0], (int)v[1]);   // the tiles come round this one
    else if (s.act == "env") { const size_t e = s.arg.find('='); if (e != std::string::npos) setenv(s.arg.substr(0, e).c_str(), s.arg.c_str() + e + 1, 1); }
    else if (s.act == "wait") { for (size_t i = at; i < steps.size(); i++) steps[i].t += v[0]; }
    else if (s.act == "end") leave();
    std::printf("DO %.1f %s %s | %s\n", s.t, s.act.c_str(), s.arg.c_str(), app::toolsState().c_str()); std::fflush(stdout); if (platformGrabbing()) break;
  }
}
}
