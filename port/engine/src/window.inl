// engine/window.inl — sokol_app's callbacks, the same on every system
static void onInit() { eng::renderInit(app::args().bundle, false); }
static void onFrame() {
  app::Args& a = app::args(); a.w = sapp_width(); a.h = sapp_height(); if (!app::step(sapp_frame_duration())) { sapp_quit(); return; }
  eng::renderFrame(a.w, a.h, app::now()); app::rendered(); eng::stats.frames++; if (godot::SceneTree::get()->quitting) sapp_quit();
}
static void onCleanup() { std::printf("ENGINE-EXIT %d\n", app::exitCode()); std::fflush(stdout); app::stop(); eng::renderShutdown(); }
static void onEvent(const sapp_event* e) {
  auto map = [](sapp_keycode k) { switch (k) { case SAPP_KEYCODE_W: return app::Key::W; case SAPP_KEYCODE_A: return app::Key::A; case SAPP_KEYCODE_S: return app::Key::S; case SAPP_KEYCODE_D: return app::Key::D; case SAPP_KEYCODE_Q: return app::Key::Q; case SAPP_KEYCODE_E: return app::Key::E; case SAPP_KEYCODE_LEFT_SHIFT: case SAPP_KEYCODE_RIGHT_SHIFT: return app::Key::SHIFT; default: return app::Key::N; } };
  static bool drag = false;
  switch (e->type) {
    case SAPP_EVENTTYPE_KEY_DOWN: case SAPP_EVENTTYPE_KEY_UP: { const bool down = e->type == SAPP_EVENTTYPE_KEY_DOWN; const auto k = map(e->key_code); if (k != app::Key::N) app::key(k, down); if (down && e->key_code == SAPP_KEYCODE_TAB) sapp_lock_mouse(!sapp_mouse_locked()); if (down && e->key_code == SAPP_KEYCODE_ESCAPE && sapp_mouse_locked()) sapp_lock_mouse(false); if (down && e->key_code == SAPP_KEYCODE_F) sapp_toggle_fullscreen(); break; }
    case SAPP_EVENTTYPE_CHAR: if (e->char_code < 128) app::tap((char)(e->char_code == '=' ? '+' : e->char_code)); break;
    case SAPP_EVENTTYPE_MOUSE_DOWN: drag = true; break; case SAPP_EVENTTYPE_MOUSE_UP: drag = false; break;
    case SAPP_EVENTTYPE_MOUSE_MOVE: if (drag || sapp_mouse_locked()) app::look(e->mouse_dx, e->mouse_dy); break;
    default: break;
  }
}
int platformRun() {
  window = true; app::Args& a = app::args(); sapp_desc d{}; d.init_cb = onInit; d.frame_cb = onFrame; d.cleanup_cb = onCleanup; d.event_cb = onEvent; d.width = a.w; d.height = a.h; d.high_dpi = !a.sized; d.sample_count = 1; d.window_title = "City Ride"; d.logger.func = slog_func;
#ifdef __EMSCRIPTEN__
  d.html5.canvas_selector = "#canvas"; d.html5.canvas_resize = false;
#endif
  sapp_run(&d); return app::exitCode();
}
