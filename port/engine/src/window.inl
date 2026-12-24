#include <cmath>
#include <algorithm>
#include <utility>
#include "measure.hpp"
#include "pills.hpp"
#include "ui/menu.hpp"
#include "ui/ui.hpp"
#include "settings.hpp"
#include <fstream>
#include "datapacks_port.h"
#include "ui/options.hpp"
// engine/window.inl — sokol_app's callbacks, the same on every system
static void onInit() { eng::renderInit(app::args().bundle, false); }
static void script(); static void onCleanup(); namespace app { extern bool rush, resting; }   // loading.cpp
#include "gamepad.inl"
/** the game asks to end. An iPhone's app has no way out in sokol_app (a test needs one) */
static void leave() {
#ifdef ENGINE_IOS
  onCleanup(); std::_Exit(app::exitCode());
#else
  if (app::args().mode == app::OFFSCREEN) godot::SceneTree::get()->quit(app::exitCode()); else sapp_quit();
#endif
}
void platformScript() { script(); padStep(); }
static void onFrame() {
  double frameS = sapp_frame_duration(); {   // the settings' frame cap: a frame of the screen's that comes too early is let go by
    static double owed = 0; const double cap = app::args().cap; if (cap > 0) { owed += frameS; if (owed + frameS * 0.5 < 1 / cap) return; frameS = owed; } owed = 0; }
  script(); padStep();
  app::Args& a = app::args(); a.w = sapp_width(); a.h = sapp_height(); a.dpi = sapp_dpi_scale();
#ifdef ENGINE_IOS
  platformSafe(a.safe);
#endif
  const double t0 = app::now(); if (!app::step(frameS)) { leave(); return; } const double t1 = app::now();
  // hidden: the ride and its loading go on, one picture in HIDDEN_EVERY is made (what the renderer is owed: uploads, buffers let go)
  constexpr int HIDDEN_EVERY = 15; static int hid = 0; if (platformHidden() && !grabFrame) { if (hid++ % HIDDEN_EVERY) { eng::stats.frames++; if (godot::SceneTree::get()->quitting) leave(); return; } } else hid = 0;
#ifdef ENGINE_GPU_TIME
  gpuTime(true); eng::renderFrame(a.w, a.h, app::now()); gpuTime(false); app::rendered();
#else
  eng::renderFrame(a.w, a.h, app::now()); app::rendered(); for (int k = app::measure::extra(); k > 0; k--) { const bool was = std::exchange(eng::drawAside, true); eng::renderFrame(a.w, a.h, app::now()); eng::drawAside = was; }   // (app/still.cpp: a GPU that is never idle)
#endif
  eng::stats.frames++; if (godot::SceneTree::get()->quitting) leave();
  // ENGINE_WINLOG=1: what a window's frames cost, every 2 s (a drawable or the GPU held back shows in render, not step)
  static const bool log = std::getenv("ENGINE_WINLOG") != nullptr; if (log) {
    static double from = t0, st = 0, rd = 0, worst = 0; static int n = 0; const double t2 = app::now(); n++; st += t1 - t0; rd += t2 - t1; worst = std::max(worst, t2 - t0);
    if (t2 - from >= 2) { std::printf("WIN fps=%.1f step_ms=%.1f render_ms=%.1f worst_ms=%.0f size=%dx%d dpi=%.1f\n", n / (t2 - from), st / n * 1000, rd / n * 1000, worst * 1000, a.w, a.h, a.dpi); std::fflush(stdout); from = t2; st = rd = worst = 0; n = 0; }
  }
}
static void onCleanup() { std::printf("ENGINE-EXIT %d\n", app::exitCode()); std::fflush(stdout); app::stop(); eng::renderShutdown(); }
static const char* clipText() { static const char* t = std::getenv("ENGINE_CLIP"); return t ? t : sapp_get_clipboard_string(); }   // (ENGINE_CLIP: a test's own clipboard)
static void onEvent(const sapp_event* e) {
  auto map = [](sapp_keycode k) { switch (k) { case SAPP_KEYCODE_W: return app::Key::W; case SAPP_KEYCODE_A: return app::Key::A; case SAPP_KEYCODE_S: return app::Key::S; case SAPP_KEYCODE_D: return app::Key::D; case SAPP_KEYCODE_Q: return app::Key::Q; case SAPP_KEYCODE_E: return app::Key::E; case SAPP_KEYCODE_LEFT_SHIFT: case SAPP_KEYCODE_RIGHT_SHIFT: return app::Key::SHIFT; default: return app::Key::N; } };
  static bool drag = false, move = false;
  switch (e->type) {
    case SAPP_EVENTTYPE_UNFOCUSED: app::ridesRelease(); break;   // free rider: a key let go of elsewhere
    case SAPP_EVENTTYPE_KEY_DOWN: case SAPP_EVENTTYPE_KEY_UP: {
      const bool down = e->type == SAPP_EVENTTYPE_KEY_DOWN, command = (e->modifiers & (SAPP_MODIFIER_SUPER | SAPP_MODIFIER_CTRL)) != 0; if (down && e->key_repeat && !app::mapOn() && e->key_code != SAPP_KEYCODE_UP && e->key_code != SAPP_KEYCODE_DOWN) break;
#ifndef __EMSCRIPTEN__
      if (down && command && e->key_code == SAPP_KEYCODE_V) { if (!e->key_repeat) app::pasted(clipText()); break; }   // (cmd or ctrl; a browser gives its clipboard only to its own paste event)
#endif
      if (down && e->key_code == SAPP_KEYCODE_ESCAPE && sapp_mouse_locked()) { sapp_lock_mouse(false); break; }
      if (app::rideKey(e->key_code, down, (command ? 1 : 0) | (e->modifiers & SAPP_MODIFIER_SHIFT ? 2 : 0) | (e->modifiers & SAPP_MODIFIER_ALT ? 4 : 0))) break;
      const auto k = map(e->key_code); if (k != app::Key::N) app::key(k, down); if (!down || command) break;
      if (e->key_code == SAPP_KEYCODE_TAB) sapp_lock_mouse(!sapp_mouse_locked()); if (e->key_code == SAPP_KEYCODE_ESCAPE && sapp_mouse_locked()) sapp_lock_mouse(false); if (e->key_code == SAPP_KEYCODE_F) sapp_toggle_fullscreen(); break;
    }
    case SAPP_EVENTTYPE_CHAR: if (e->modifiers & (SAPP_MODIFIER_SUPER | SAPP_MODIFIER_CTRL)) break; if (app::mapInput(5, 0, 0, (float)e->char_code) || app::menu::isOpen()) break; if (e->char_code == '+' || e->char_code == '=' || e->char_code == '-') app::tap((char)(e->char_code == '=' ? '+' : e->char_code)); break;
#ifdef __EMSCRIPTEN__
    case SAPP_EVENTTYPE_CLIPBOARD_PASTED: app::pasted(clipText()); break;
#endif
    case SAPP_EVENTTYPE_MOUSE_DOWN: if (app::mapInput(0, e->mouse_x, e->mouse_y, (float)e->mouse_button)) break; { const bool f = app::settings::get("touch", 0.0) > 0; app::pills::touched(f); app::ui::finger(f); } if (e->mouse_button == SAPP_MOUSEBUTTON_LEFT && app::menu::pointer(0, e->mouse_x, e->mouse_y)) break; if (e->mouse_button == SAPP_MOUSEBUTTON_LEFT && app::pills::press(e->mouse_x, e->mouse_y)) break; drag = true; move = e->mouse_button == SAPP_MOUSEBUTTON_RIGHT || (e->modifiers & SAPP_MODIFIER_SHIFT); break; case SAPP_EVENTTYPE_MOUSE_UP: if (!app::mapOn() && !drag && app::menu::pointer(1, e->mouse_x, e->mouse_y)) break; app::mapInput(1, e->mouse_x, e->mouse_y, (float)e->mouse_button); drag = false; break;
    case SAPP_EVENTTYPE_MOUSE_MOVE: if (app::mapInput(2, e->mouse_x, e->mouse_y)) break; if (!drag && !sapp_mouse_locked() && app::menu::pointer(2, e->mouse_x, e->mouse_y)) break; if ((drag || sapp_mouse_locked()) && !app::lookDrag(e->mouse_dx, e->mouse_dy, move)) app::look(e->mouse_dx, e->mouse_dy); break;
    case SAPP_EVENTTYPE_MOUSE_SCROLL: if (app::mapInput(3, e->mouse_x, e->mouse_y, e->scroll_y) || app::menu::pointer(3, e->mouse_x, e->mouse_y, e->scroll_y)) break; app::lookZoom(std::pow(0.9f, e->scroll_y)); break;
    case SAPP_EVENTTYPE_TOUCHES_BEGAN: case SAPP_EVENTTYPE_TOUCHES_MOVED: case SAPP_EVENTTYPE_TOUCHES_ENDED: case SAPP_EVENTTYPE_TOUCHES_CANCELLED: {   // one finger turns, two slide and pinch
      constexpr float TAP_MOVE = 12; static float px = 0, py = 0, pd = 0, bx = 0, by = 0; static int pn = 0; static bool still = false; const int n = std::min(2, e->num_touches); float x = 0, y = 0; for (int i = 0; i < n; i++) { x += e->touches[i].pos_x / n; y += e->touches[i].pos_y / n; } const float d = n == 2 ? std::hypot(e->touches[0].pos_x - e->touches[1].pos_x, e->touches[0].pos_y - e->touches[1].pos_y) : 0;
      if (e->type == SAPP_EVENTTYPE_TOUCHES_BEGAN) { still = n == 1; bx = x; by = y; } else if (std::hypot(x - bx, y - by) > TAP_MOVE * sapp_dpi_scale()) still = false;   // a tap: one finger that stayed
      static bool ours = false, held = false; if (!app::mapOn()) {   // the interface's buttons and lists first; then a rest on a side steers (couch)
        if (e->type == SAPP_EVENTTYPE_TOUCHES_BEGAN) { app::ui::finger(true); if (n == 1) ours = app::menu::pointer(0, x, y); if (held) { held = false; app::touchHold(0, false); } if (n == 1 && !ours && !app::pills::over(x, y)) { held = true; app::touchHold(x / std::max(1, sapp_width()), true); } }
        const bool over = e->type == SAPP_EVENTTYPE_TOUCHES_ENDED || e->type == SAPP_EVENTTYPE_TOUCHES_CANCELLED; if (over && held) { held = false; app::touchHold(0, false); }
        if (ours || app::menu::isOpen()) { if (ours) app::menu::pointer(e->type == SAPP_EVENTTYPE_TOUCHES_MOVED ? 2 : e->type == SAPP_EVENTTYPE_TOUCHES_ENDED ? 1 : e->type == SAPP_EVENTTYPE_TOUCHES_CANCELLED ? 4 : 2, x, y); if (over) { ours = false; pn = 0; } still = false; break; }
      }
      if (e->type == SAPP_EVENTTYPE_TOUCHES_ENDED && still && n == 1 && !app::mapOn()) { still = false; app::pills::touched(true); if (!app::pills::press(x, y)) app::touchTap(x / std::max(1, sapp_width())); }
      if (app::mapOn()) {   // one finger is the mouse
        if (n == 1 && e->type == SAPP_EVENTTYPE_TOUCHES_BEGAN) app::mapInput(0, x, y); else if (n == 1 && e->type == SAPP_EVENTTYPE_TOUCHES_MOVED) app::mapInput(2, x, y); else if (n == 1) app::mapInput(1, x, y); else if (n == 2 && pn == 2 && pd > 1) app::mapInput(4, x, y, d / pd, x - px, y - py);
      } else if (e->type == SAPP_EVENTTYPE_TOUCHES_MOVED && n == pn) { app::lookDrag(x - px, y - py, n == 2); if (n == 2 && pd > 1 && d > 1) app::lookZoom(pd / d); } px = x; py = y; pd = d; pn = e->type == SAPP_EVENTTYPE_TOUCHES_MOVED || e->type == SAPP_EVENTTYPE_TOUCHES_BEGAN ? n : 0; break;
    }
    case SAPP_EVENTTYPE_SUSPENDED: case SAPP_EVENTTYPE_ICONIFIED: app::ridesRelease(); app::saveNow(); break;
    default: break;
  }
}
// ENGINE_DO='4:key P;5:drag 600,400,700,420;6:state;7:type coit;8:shot /tmp/a.png;9:end': events through onEvent, that many seconds after the ride is ready; `state` prints what they did
// (paste gives its text straight to the game: the test leaves the machine's clipboard alone)
static void script() {
  struct Step { double t; std::string act, arg; }; static std::vector<Step> steps; static size_t at = 0; static double t0 = -1; static bool init = false; static std::string shot;
  if (!init) { init = true; if (const char* e = std::getenv("ENGINE_DO")) { std::stringstream in(e); std::string x; while (std::getline(in, x, ';')) { const size_t c = x.find(':'), sp = x.find(' ', c); if (c == std::string::npos) continue; steps.push_back({std::atof(x.c_str()), x.substr(c + 1, sp == std::string::npos ? sp : sp - c - 1), sp == std::string::npos ? "" : x.substr(sp + 1)}); } } }
  if (!shot.empty()) { grabFrame = false; std::printf("DO shot %s %s\n", shot.c_str(), eng::capture(shot) ? "ok" : "FAILED"); shot.clear(); }
  // ENGINE_LIVE=<folder>: the game stays up and takes steps from <folder>/cmd, one a line ("look x=.. z=..", "shot f.png", "shaders", "wait 0.5"), as port/tools/live.py writes them; <folder>/done says they are over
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
#ifdef __OBJC__
      if (k == WARM) profStart();
#endif
      if (k == WARM) b0 = app::now(), list = 0; list += eng::stats.listMs; const int want = std::max(1, std::atoi(steps[at].arg.c_str())); if (k < WARM + want) return; std::string gpu;
#ifdef __OBJC__
      gpu = profStop();
#endif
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
#ifdef __OBJC__
#if !TARGET_OS_IPHONE
    else if (s.act == "nskey") {   // "9 v cmd": a true key press through the window (key code, letter or -, cmd ctrl shift alt)
      std::stringstream in(s.arg); int code = 0; std::string ch, m; in >> code >> ch; NSEventModifierFlags f = 0; while (in >> m) f |= m == "cmd" ? NSEventModifierFlagCommand : m == "ctrl" ? NSEventModifierFlagControl : m == "shift" ? NSEventModifierFlagShift : NSEventModifierFlagOption;
      NSString* t = ch == "-" ? @"" : [NSString stringWithUTF8String:(f & NSEventModifierFlagControl ? std::string(1, (char)(ch[0] & 31)) : ch).c_str()]; NSWindow* w = (__bridge NSWindow*)sapp_macos_get_window();
      for (NSEventType k : {NSEventTypeKeyDown, NSEventTypeKeyUp}) [NSApp sendEvent:[NSEvent keyEventWithType:k location:NSZeroPoint modifierFlags:f timestamp:0 windowNumber:w.windowNumber context:nil characters:t charactersIgnoringModifiers:t isARepeat:NO keyCode:(unsigned short)code]];
    }
#endif
#endif
    else if (s.act == "wheel") send(SAPP_EVENTTYPE_MOUSE_SCROLL, [&](sapp_event& e) { e.mouse_x = 640; e.mouse_y = 400; e.scroll_y = v[0]; });
    else if (s.act == "drag" && n >= 4) {
      const auto b = n > 4 && v[4] ? SAPP_MOUSEBUTTON_RIGHT : SAPP_MOUSEBUTTON_LEFT; send(SAPP_EVENTTYPE_MOUSE_DOWN, [&](sapp_event& e) { e.mouse_x = v[0]; e.mouse_y = v[1]; e.mouse_button = b; });
      for (int i = 1; i <= 8; i++) send(SAPP_EVENTTYPE_MOUSE_MOVE, [&](sapp_event& e) { e.mouse_x = v[0] + (v[2] - v[0]) * i / 8; e.mouse_y = v[1] + (v[3] - v[1]) * i / 8; e.mouse_dx = (v[2] - v[0]) / 8; e.mouse_dy = (v[3] - v[1]) / 8; });
      send(SAPP_EVENTTYPE_MOUSE_UP, [&](sapp_event& e) { e.mouse_x = v[2]; e.mouse_y = v[3]; e.mouse_button = b; });
    } else if (s.act == "touch" && (n == 4 || n == 8)) {   // one finger x,y,x2,y2, or two: a's start and end, then b's
      const int f = n / 4; auto put = [&](float k) { return [&, k](sapp_event& e) { e.num_touches = f; for (int i = 0; i < f; i++) { const float* q = v + i * 4; e.touches[i].identifier = (uintptr_t)i + 1; e.touches[i].changed = true; e.touches[i].pos_x = q[0] + (q[2] - q[0]) * k; e.touches[i].pos_y = q[1] + (q[3] - q[1]) * k; } }; };
      send(SAPP_EVENTTYPE_TOUCHES_BEGAN, put(0)); for (int i = 1; i <= 8; i++) send(SAPP_EVENTTYPE_TOUCHES_MOVED, put(i / 8.f)); send(SAPP_EVENTTYPE_TOUCHES_ENDED, put(1));
    } else if (s.act == "shot") { shot = s.arg; grabFrame = true;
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
    std::printf("DO %.1f %s %s | %s\n", s.t, s.act.c_str(), s.arg.c_str(), app::toolsState().c_str()); std::fflush(stdout); if (grabFrame) break;
  }
}
int platformRun() {
  window = true; app::Args& a = app::args(); app::setClipboard([](const std::string& t) { sapp_set_clipboard_string(t.c_str()); }); sapp_desc d{}; d.enable_clipboard = true; d.clipboard_size = 1 << 14; d.init_cb = onInit; d.frame_cb = onFrame; d.cleanup_cb = onCleanup; d.event_cb = onEvent; d.width = a.w; d.height = a.h; d.high_dpi = !a.sized; d.sample_count = 1; d.window_title = "City Ride"; d.logger.func = slog_func;
#ifdef __EMSCRIPTEN__
  d.html5.canvas_selector = "#canvas"; d.html5.canvas_resize = false;
#endif
  sapp_run(&d); return app::exitCode();
}
