// engine/window.inl — sokol_app's window for whoever brings the calls (platform.hpp WindowCalls); the same on every system, part of each platform file
#include <algorithm>
#include <cmath>
#include "gamepad.inl"
eng::Host& eng::host() { static Host h; return h; }
void platformGrab(bool on) { grabFrame = on; }
bool platformGrabbing() { return grabFrame; }
void platformRun(const WindowCalls& c) {
  window = true; sapp_desc d{}; d.enable_clipboard = true; d.clipboard_size = 1 << 14; d.init_cb = c.init; d.frame_cb = c.frame; d.cleanup_cb = c.cleanup; d.event_cb = c.event; d.width = c.w; d.height = c.h; d.high_dpi = c.highDpi; d.sample_count = 1; d.window_title = c.title; d.logger.func = slog_func;
#ifdef __EMSCRIPTEN__
  d.html5.canvas_selector = "#canvas"; d.html5.canvas_resize = false;
#endif
  sapp_run(&d);
}
