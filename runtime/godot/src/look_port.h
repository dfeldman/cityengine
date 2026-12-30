// The ride's light, shared by every material site (facade, ground, road...) and the sky node: one geo::daylight::State (runtime/geo/daylight.hpp),
// set once by SkyPort::build() before any tile is built (TS: setTimeOfDay/applyCityLook/setWeather run BEFORE anything is built, game.ts:493).
// Header-only so ground_port.h / ride_port.cpp / city_port.cpp need only call lk::apply(material) where they hard-coded the day look.
#pragma once
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <mutex>
#include <unordered_map>
#include <godot_cpp/core/object.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include "daylight.hpp"

namespace lk {
inline geo::daylight::State& state() { static geo::daylight::State s; return s; }  // default: the base day look
inline godot::Vector3 v3(const geo::daylight::V3& v) { return godot::Vector3((float)v.x, (float)v.y, (float)v.z); }
// photo.ts:94 setRegionFog: the place's air (game.ts:463 placeAir, e.g. far-massing.ts FAR_FOG while the far city shows) overrides every
// looked material's fogDensity; < 0 = none (each keeps its own, the hour's). Materials are tracked by ObjectID (dead ones pruned), with the base they got.
struct Air { std::mutex mu; double density = -1; std::unordered_map<uint64_t, float> mats; };
inline Air& air() { static Air a; return a; }
inline void track(const godot::Ref<godot::ShaderMaterial>& m, float base) {
  Air& a = air(); std::lock_guard<std::mutex> g(a.mu);
  a.mats.emplace(m->get_instance_id(), base);  // (applied again: the first base stays)
  if (a.density >= 0) m->set_shader_parameter("fogDensity", (float)a.density);
}
/** setRegionFog(scene, density): density < 0 gives every tracked material its own base back. Main thread. */
inline void setAir(double density) {
  Air& a = air(); std::lock_guard<std::mutex> g(a.mu);
  a.density = density;
  for (auto it = a.mats.begin(); it != a.mats.end();) {
    godot::ShaderMaterial* m = godot::Object::cast_to<godot::ShaderMaterial>(godot::ObjectDB::get_instance(godot::ObjectID(it->first)));
    if (!m) { it = a.mats.erase(it); continue; }  // freed: drop it
    m->set_shader_parameter("fogDensity", density >= 0 ? (float)density : it->second);
    ++it;
  }
}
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
  track(m, (float)s.d.fogDensity);
}
}  // namespace lk
