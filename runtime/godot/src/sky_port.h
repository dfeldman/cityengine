// SkyPort — the sky dome (render/sky.ts DOME shader, translated: shaders/port/sky.gdshader), the sun (a DirectionalLight3D with DAYLIGHT.sun/sunColour),
// the ambient and the fog (DAYLIGHT.skyColour/groundColour/fogColour/fogDensity), all from runtime/geo/daylight.hpp. Env: GP_TIME=dawn|day|dusk|night,
// GP_WEATHER=clear|overcast|rain, GP_FOG=0 (Settings fog off), GP_SHADOWS=1 / GP_NOSHADOWS=1 (the sun's shadow map, see sky_port.cpp).
#pragma once
#include <godot_cpp/classes/directional_light3d.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/node3d.hpp>

namespace godot {
class CanvasItem;
class SkyPort : public Node3D {
  GDCLASS(SkyPort, Node3D)
 public:
  void set_city(const String& v) { city = v; }
  String get_city() const { return city; }
  /** sets the shared look (look_port.h) from `city` + the env, then makes the dome, sun and environment. Call BEFORE the city / ride is started. */
  void build();
  void post();
  bool get_shadows() const { return shadows_on; }
  void _process(double delta) override;
 protected:
  static void _bind_methods();
 private:
  String city;
  bool built = false, shadows_on = false;
  double t = 0;
  Node3D* flip = nullptr;
  MeshInstance3D* domeNode = nullptr;
  Ref<ShaderMaterial> mat;
  DirectionalLight3D* sun = nullptr; Ref<Environment> env; Ref<ShaderMaterial> gm; CanvasItem* grade = nullptr; double night = 0;
};
}  // namespace godot
