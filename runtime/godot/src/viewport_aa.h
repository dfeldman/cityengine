// Antialiasing for the 3D viewport, from the quality profile (quality.h msaa / fxaa). Shared by the ride (ride_port.cpp)
// and the fixed-camera shot (city_port.cpp --shot), so a screenshot shows the same edges the game does.
#pragma once
#include <godot_cpp/classes/viewport.hpp>
#include "quality.h"

inline void applyViewportAA(godot::Viewport* vp) {
  if (!vp) return;
  const gq::Cfg& q = gq::cfg();
  using godot::Viewport;
  vp->set_msaa_3d(q.msaa >= 8 ? Viewport::MSAA_8X : q.msaa >= 4 ? Viewport::MSAA_4X : q.msaa >= 2 ? Viewport::MSAA_2X : Viewport::MSAA_DISABLED);
  vp->set_screen_space_aa(q.fxaa ? Viewport::SCREEN_SPACE_AA_FXAA : Viewport::SCREEN_SPACE_AA_DISABLED);
}
