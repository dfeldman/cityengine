#include <cmath>
#include <algorithm>
// engine/window.inl — sokol_app's callbacks, the same on every system
static void onInit() { eng::renderInit(app::args().bundle, false); }
static void onFrame() {
  app::Args& a = app::args(); a.w = sapp_width(); a.h = sapp_height(); a.dpi = sapp_dpi_scale(); const double t0 = app::now(); if (!app::step(sapp_frame_duration())) { sapp_quit(); return; } const double t1 = app::now();
  eng::renderFrame(a.w, a.h, app::now()); app::rendered(); eng::stats.frames++; if (godot::SceneTree::get()->quitting) sapp_quit();
  // ENGINE_WINLOG=1: what a window's frames cost, every 2 s (a drawable or the GPU held back shows in render, not step)
  static const bool log = std::getenv("ENGINE_WINLOG") != nullptr; if (log) {
    static double from = t0, st = 0, rd = 0, worst = 0; static int n = 0; const double t2 = app::now(); n++; st += t1 - t0; rd += t2 - t1; worst = std::max(worst, t2 - t0);
    if (t2 - from >= 2) { std::printf("WIN fps=%.1f step_ms=%.1f render_ms=%.1f worst_ms=%.0f size=%dx%d dpi=%.1f\n", n / (t2 - from), st / n * 1000, rd / n * 1000, worst * 1000, a.w, a.h, a.dpi); std::fflush(stdout); from = t2; st = rd = worst = 0; n = 0; }
  }
}
static void onCleanup() { std::printf("ENGINE-EXIT %d\n", app::exitCode()); std::fflush(stdout); app::stop(); eng::renderShutdown(); }
static void onEvent(const sapp_event* e) {
  auto map = [](sapp_keycode k) { switch (k) { case SAPP_KEYCODE_W: return app::Key::W; case SAPP_KEYCODE_A: return app::Key::A; case SAPP_KEYCODE_S: return app::Key::S; case SAPP_KEYCODE_D: return app::Key::D; case SAPP_KEYCODE_Q: return app::Key::Q; case SAPP_KEYCODE_E: return app::Key::E; case SAPP_KEYCODE_LEFT_SHIFT: case SAPP_KEYCODE_RIGHT_SHIFT: return app::Key::SHIFT; default: return app::Key::N; } };
  static bool drag = false, move = false;
  switch (e->type) {
    case SAPP_EVENTTYPE_KEY_DOWN: case SAPP_EVENTTYPE_KEY_UP: {
      const bool down = e->type == SAPP_EVENTTYPE_KEY_DOWN, command = (e->modifiers & (SAPP_MODIFIER_SUPER | SAPP_MODIFIER_CTRL)) != 0; if (down && e->key_repeat) break;
      if (app::rideKey(e->key_code, down, command)) break;
      const auto k = map(e->key_code); if (k != app::Key::N) app::key(k, down); if (!down || command) break;
      if (e->key_code == SAPP_KEYCODE_TAB) sapp_lock_mouse(!sapp_mouse_locked()); if (e->key_code == SAPP_KEYCODE_ESCAPE && sapp_mouse_locked()) sapp_lock_mouse(false); if (e->key_code == SAPP_KEYCODE_F) sapp_toggle_fullscreen(); break;
    }
    case SAPP_EVENTTYPE_CHAR: if (app::mapInput(5, 0, 0, (float)e->char_code)) break; if (e->char_code < 128 && !(e->modifiers & (SAPP_MODIFIER_SUPER | SAPP_MODIFIER_CTRL))) app::tap((char)(e->char_code == '=' ? '+' : e->char_code)); break;
    case SAPP_EVENTTYPE_CLIPBOARD_PASTED: app::pasted(sapp_get_clipboard_string()); break;
    case SAPP_EVENTTYPE_MOUSE_DOWN: if (app::mapInput(0, e->mouse_x, e->mouse_y, (float)e->mouse_button)) break; drag = true; move = e->mouse_button == SAPP_MOUSEBUTTON_RIGHT || (e->modifiers & SAPP_MODIFIER_SHIFT); break; case SAPP_EVENTTYPE_MOUSE_UP: app::mapInput(1, e->mouse_x, e->mouse_y, (float)e->mouse_button); drag = false; break;
    case SAPP_EVENTTYPE_MOUSE_MOVE: if (app::mapInput(2, e->mouse_x, e->mouse_y)) break; if ((drag || sapp_mouse_locked()) && !app::lookDrag(e->mouse_dx, e->mouse_dy, move)) app::look(e->mouse_dx, e->mouse_dy); break;
    case SAPP_EVENTTYPE_MOUSE_SCROLL: if (app::mapInput(3, e->mouse_x, e->mouse_y, e->scroll_y)) break; app::lookZoom(std::pow(0.9f, e->scroll_y)); break;
    case SAPP_EVENTTYPE_TOUCHES_BEGAN: case SAPP_EVENTTYPE_TOUCHES_MOVED: case SAPP_EVENTTYPE_TOUCHES_ENDED: case SAPP_EVENTTYPE_TOUCHES_CANCELLED: {   // one finger turns, two slide and pinch
      static float px = 0, py = 0, pd = 0; static int pn = 0; const int n = std::min(2, e->num_touches); float x = 0, y = 0; for (int i = 0; i < n; i++) { x += e->touches[i].pos_x / n; y += e->touches[i].pos_y / n; } const float d = n == 2 ? std::hypot(e->touches[0].pos_x - e->touches[1].pos_x, e->touches[0].pos_y - e->touches[1].pos_y) : 0;
      if (app::mapOn()) {   // one finger is the mouse
        if (n == 1 && e->type == SAPP_EVENTTYPE_TOUCHES_BEGAN) app::mapInput(0, x, y); else if (n == 1 && e->type == SAPP_EVENTTYPE_TOUCHES_MOVED) app::mapInput(2, x, y); else if (n == 1) app::mapInput(1, x, y); else if (n == 2 && pn == 2 && pd > 1) app::mapInput(4, x, y, d / pd, x - px, y - py);
      } else if (e->type == SAPP_EVENTTYPE_TOUCHES_MOVED && n == pn) { app::lookDrag(x - px, y - py, n == 2); if (n == 2 && pd > 1 && d > 1) app::lookZoom(pd / d); } px = x; py = y; pd = d; pn = e->type == SAPP_EVENTTYPE_TOUCHES_MOVED || e->type == SAPP_EVENTTYPE_TOUCHES_BEGAN ? n : 0; break;
    }
    default: break;
  }
}
int platformRun() {
  window = true; app::Args& a = app::args(); app::setClipboard([](const std::string& t) { sapp_set_clipboard_string(t.c_str()); }); sapp_desc d{}; d.enable_clipboard = true; d.clipboard_size = 1 << 14; d.init_cb = onInit; d.frame_cb = onFrame; d.cleanup_cb = onCleanup; d.event_cb = onEvent; d.width = a.w; d.height = a.h; d.high_dpi = !a.sized; d.sample_count = 1; d.window_title = "City Ride"; d.logger.func = slog_func;
#ifdef __EMSCRIPTEN__
  d.html5.canvas_selector = "#canvas"; d.html5.canvas_resize = false;
#endif
  sapp_run(&d); return app::exitCode();
}
