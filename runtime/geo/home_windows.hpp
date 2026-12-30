// home_windows.hpp — PORT-ONLY: what hangs in a home's window (OWNER-LIST "HOMES"): a style a flat, a variant a window. The window's number (buildings.hpp WINDOW_CODE)
// is HOME_FIRST + style * 3 + variant; shaders/home-windows.gdshaderinc draws it. A window with a room to look into has a slot's number instead (room_slots.hpp).
#pragma once
#include <array>
#include <cstdint>
#include "room_slots.hpp"
#include "tune.hpp"

namespace geo {
namespace home_windows {
constexpr int HOME_FIRST = 24, DRESS = 1000;   // (1 .. HOME_FIRST-1: a window of no home, dressed by its style's glassMix; DRESS + n in MeshBuilder::rooms: home number n)
TUNE(double, HOMES_ON, 1);                     // 0: as before (glassMix)
TUNE(double, HOME_COVERED, 0.94);              // of the home windows without a room behind them, the share with something hung in them; with the rooms (room_slots.hpp OPEN_HOMES, OPEN_BAY) about 80 % of all
TUNE(double, FLAT_NEW, 7.6); TUNE(double, FLAT_OLD, 9.0);   // m of wall a flat has
//                                                net  net+drapes drapes venetian roller shutters sheet/flag/plants
constexpr std::array<double, 7> NEW_UP{.25, .15, .15, .15, .14, .11, .05}, NEW_LOW{.26, .10, .12, .20, .15, .15, .02}, OLD{.52, .22, .13, .01, .06, .05, .01};
/** the number (0 .. 23) of the window at x0 on this storey */
inline int dress(uint32_t seed, bool newWorld, bool ground, int storey, double x0) {
  using room_slots::mix; using room_slots::unit;
  const uint32_t flat = mix(seed * 2654435761u + (uint32_t)(storey + 1) * 7919u + (uint32_t)((int)(x0 / (newWorld ? FLAT_NEW : FLAT_OLD)) + 3) * 104729u), win = mix(flat + (uint32_t)(int)(x0 * 4 + 64) * 31u);
  const int variant = (int)(unit(win ^ 5) * 2.999);
  if (unit(win ^ 7) > HOME_COVERED) return 21 + variant;   // bare
  double u = unit(flat ^ 9); const auto& w = !newWorld ? OLD : ground ? NEW_LOW : NEW_UP;
  for (int k = 0; k < 7; k++) { u -= w[(size_t)k]; if (u < 0) return k * 3 + variant; }
  return variant;
}
}  // namespace home_windows
}  // namespace geo
