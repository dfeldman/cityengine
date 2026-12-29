// app/window_events.cpp — keys, mouse and fingers of the window, for the map, the menus and the ride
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
static const char* clipText() { static const char* t = std::getenv("ENGINE_CLIP"); return t ? t : sapp_get_clipboard_string(); }   // (ENGINE_CLIP: a test's own clipboard)
void onEvent(const sapp_event* e) {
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
}
