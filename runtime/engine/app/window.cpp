// app/window.cpp — the game in a sokol_app window, the same on every system: its frame and its end. Events: window_events.cpp
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include "app.hpp"
#include "measure.hpp"
#include "pills.hpp"
#include "platform.hpp"
#include "render.hpp"
#include "settings.hpp"
#include "ui/menu.hpp"
#include "ui/ui.hpp"
#include "window.hpp"
#include "sokol_app.h"
namespace app::window {
static void onCleanup();
#ifdef ENGINE_GPU_TIME
void gpuTime(bool begin);
#endif
static void onInit() {
  eng::renderInit(app::args().bundle, false);
#if defined(__APPLE__) && !defined(ENGINE_IOS)
  macMenuBar();
#endif
}
/** the game asks to end. An iPhone's app has no way out in sokol_app (a test needs one) */
void leave() {
#ifdef ENGINE_IOS
  onCleanup(); std::_Exit(app::exitCode());
#else
  if (app::args().mode == app::OFFSCREEN) godot::SceneTree::get()->quit(app::exitCode()); else sapp_quit();
#endif
}
void drive() { eng::host().w = app::args().w; eng::host().h = app::args().h; script(); padStep(); }
static void onFrame() {
  double frameS = sapp_frame_duration(); {   // the settings' frame cap: a frame of the screen's that comes too early is let go by
    static double owed = 0; const double cap = app::args().cap; if (cap > 0) { owed += frameS; if (owed + frameS * 0.5 < 1 / cap) return; frameS = owed; } owed = 0; }
  script(); padStep();
  app::Args& a = app::args(); a.w = sapp_width(); a.h = sapp_height(); a.dpi = sapp_dpi_scale();
#ifdef ENGINE_IOS
  platformSafe(a.safe);
#endif
  const double t0 = app::now(); if (!app::step(frameS)) { leave(); return; } eng::host().cap = a.cap; const double t1 = app::now();
  // hidden: the ride and its loading go on, one picture in HIDDEN_EVERY is made (what the renderer is owed: uploads, buffers let go)
  constexpr int HIDDEN_EVERY = 15; static int hid = 0; if (platformHidden() && !platformGrabbing()) { if (hid++ % HIDDEN_EVERY) { eng::stats.frames++; if (godot::SceneTree::get()->quitting) leave(); return; } } else hid = 0;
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
void attach() { eng::host().save = app::saveNow; }
int run() {
  app::Args& a = app::args(); app::setClipboard([](const std::string& t) { sapp_set_clipboard_string(t.c_str()); });
  WindowCalls c; c.init = onInit; c.frame = onFrame; c.cleanup = onCleanup; c.event = onEvent; c.w = a.w; c.h = a.h; c.highDpi = !a.sized; c.title = "City Ride";
  platformRun(c); return app::exitCode();
}
}
