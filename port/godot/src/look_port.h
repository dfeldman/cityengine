// The ride's light, shared by every material site (facade, ground, road...) and the sky node: one geo::daylight::State (port/geo/daylight.hpp),
// set once by SkyPort::build() before any tile is built (TS: setTimeOfDay/applyCityLook/setWeather run BEFORE anything is built, game.ts:493).
// Header-only so ground_port.h / ride_port.cpp / city_port.cpp need only call lk::apply(material) where they hard-coded the day look.
#pragma once
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include "daylight.hpp"

namespace lk {
inline geo::daylight::State& state() { static geo::daylight::State s; return s; }  // default: the base day look
inline godot::Vector3 v3(const geo::daylight::V3& v) { return godot::Vector3((float)v.x, (float)v.y, (float)v.z); }
// facade-material.ts:1297 applyLook(mat, DAYLIGHT) minus the eye: sun, colours, fog density, zenith/horizon, night. All in the TS frame.
inline void apply(const godot::Ref<godot::ShaderMaterial>& m) {
  const geo::daylight::State& s = state();
  m->set_shader_parameter("sunDir", v3(s.d.sun));
  m->set_shader_parameter("sunColour", v3(s.d.sunColour));
  m->set_shader_parameter("skyColour", v3(s.d.skyColour));
  m->set_shader_parameter("groundColour", v3(s.d.groundColour));
  m->set_shader_parameter("fogColour", v3(s.d.fogColour));
  m->set_shader_parameter("fogDensity", (float)s.d.fogDensity);
  m->set_shader_parameter("zenith", v3(s.d.zenith));
  m->set_shader_parameter("horizon", v3(s.d.horizon));
  m->set_shader_parameter("night", (float)s.NIGHT);
}
}  // namespace lk
