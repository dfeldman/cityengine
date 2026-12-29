// app/gamepad.cpp — ui/gamepad.ts: a pad sends the keys it stands for, so every mode and menu keeps its own meaning for them. The standard layout (an Xbox pad):
//   left stick and d-pad: the arrows (up and down repeat); the right trigger is the effort outright and the left one backs up; A Enter, B and Menu Esc, Y take, X skip an order, LB turn round, RB board, View the map
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "app.hpp"
#include "platform.hpp"
#include "window.hpp"
#include "sokol_app.h"
namespace app::window {
void padStep() {
  constexpr float STICK = 0.5f, DEAD = 0.12f, TRIGGER = 0.06f, MOST_W = 400, BACK_W = -45, STEP_W = 5; constexpr double FIRST = 0.38, NEXT = 0.12;
  static const struct { int b; sapp_keycode k; bool repeat; } MAP[] = {{0, SAPP_KEYCODE_ENTER, false}, {1, SAPP_KEYCODE_ESCAPE, false}, {2, SAPP_KEYCODE_X, false}, {3, SAPP_KEYCODE_Y, false}, {4, SAPP_KEYCODE_U, false}, {5, SAPP_KEYCODE_B, false}, {8, SAPP_KEYCODE_M, false}, {9, SAPP_KEYCODE_ESCAPE, false}, {11, SAPP_KEYCODE_H, false}, {12, SAPP_KEYCODE_UP, true}, {13, SAPP_KEYCODE_DOWN, true}, {14, SAPP_KEYCODE_LEFT, false}, {15, SAPP_KEYCODE_RIGHT, false}};
  static double held[16] = {}; static bool down[16] = {}; static float watts = NAN;   // held: when it repeats next
  static const char* fake = std::getenv("ENGINE_PAD"); Pad p; if (fake) { p.on = true; int k = -1; float from = 0, to = 0; if (std::sscanf(fake, "%d,%f,%f", &k, &from, &to) == 3 && app::now() > from && app::now() < to) { if (k < 16) p.b[k] = true; else if (k == 17) p.lt = 1; else if (k == 18) p.x = 0.6f; else p.rt = 0.5f; } } else p = platformPad();   // (a test's pad: ENGINE_PAD=button,from,to; 16 = the right trigger half way, 17 = the left one, 18 = the stick to the right)
  // free rider: the stick is the bars and the left trigger the brakes; the right stick pressed steps through the views. On rails, and in a menu or on the map (paused), as before
  static bool braked = false; const bool bike = p.on && app::padRides(); if (bike) { const float a = std::fabs(p.x); const double brake = p.lt > TRIGGER ? p.lt : 0; if (a > DEAD || brake > 0 || braked) app::pad(a > DEAD ? (p.x < 0 ? -1 : 1) * (a - DEAD) / (1 - DEAD) * 0.999 : 0, brake); braked = a > DEAD || brake > 0; p.lt = 0; } else if (braked) { braked = false; app::ridesRelease(); }
  const bool menus = !bike || app::padMenus(); p.b[14] = p.b[14] || (menus && p.x < -STICK); p.b[15] = p.b[15] || (menus && p.x > STICK); const double now = app::now();
  for (const auto& m : MAP) {
    const bool on = p.on && p.b[m.b]; if (on == down[m.b] && !(on && m.repeat && now >= held[m.b])) continue;
    sapp_event e{}; e.type = on ? SAPP_EVENTTYPE_KEY_DOWN : SAPP_EVENTTYPE_KEY_UP; e.key_code = m.k; e.key_repeat = on && down[m.b]; held[m.b] = now + (down[m.b] ? NEXT : FIRST); down[m.b] = on; onEvent(&e);
  }
  if (p.rt > TRIGGER || p.lt > TRIGGER) { const float w = std::round((p.rt >= p.lt ? p.rt * MOST_W : p.lt * BACK_W) / STEP_W) * STEP_W; if (w != watts) { watts = w; app::effort(w); } } else watts = NAN;
}
}
