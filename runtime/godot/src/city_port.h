// CityPort — the first native shell over runtime/geo: loads a bake's tiles, builds terrain + street grade + every building through
// geo::buildingsStep (city_buildings.hpp: the call site of city.ts, over planFacade / buildBuilding), merges one mesh per style per tile (plus one ground grid per tile) and shows them.
// Counterpart in the TS: src/render/city.ts (not ported yet; see the TODOs in city_port.cpp).
#pragma once
#include <atomic>
#include <map>
#include <memory>
#include <string>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include "ground_port.h"
#include "skyline_port.h"

namespace godot {
class CityPort : public Node3D {
  GDCLASS(CityPort, Node3D)
 public:
  struct Result;  // worker-thread output (defined in the .cpp)
  CityPort();
  ~CityPort();
  void set_repo_root(const String& v) { repo_root = v; }
  String get_repo_root() const { return repo_root; }
  void set_city(const String& v) { city = v; }
  String get_city() const { return city; }
  void set_tx(int v) { tx = v; }
  int get_tx() const { return tx; }
  void set_tz(int v) { tz = v; }
  int get_tz() const { return tz; }
  void set_radius(int v) { radius = v; }
  int get_radius() const { return radius; }
  void set_simple_shader(bool v) { simple_shader = v; }
  bool get_simple_shader() const { return simple_shader; }
  void set_debug_mode(int v) { debug_mode = v; }
  int get_debug_mode() const { return debug_mode; }
  /** starts the worker; emits `built` on the main thread when the meshes are in the tree */
  void build();
  Dictionary get_stats() const { return stats; }
  Vector3 get_centre() const { return centre; }
  void _process(double dt) override;
  void _job();

 protected:
  static void _bind_methods();

 private:
  String repo_root = "/Users/dfeldman/cityengine", city;   // app.cpp says which city
  int tx = 0, tz = 0, radius = 2;
  bool simple_shader = false;  // fallback: the old placeholder facade shader, z flip baked into the mesh data
  int debug_mode = 0;
  std::string city_id() const { return std::string(city.utf8().get_data()); }
  std::map<std::string, Ref<ShaderMaterial>> facadeMats;  // one material per style
  int64_t task = -1;
  std::atomic<bool> done{false};
  bool finished = false;
  std::unique_ptr<Result> result;
  Dictionary stats;
  Vector3 centre;
  Ref<ShaderMaterial> groundMat;
  gp::GroundMats gmats;  // the ported ground sections' materials (not with simple_shader)
  bool ground_landmarks = true;
  double clockS = 0;
  bool skylineTried = false;
  std::unique_ptr<cityport::SkylinePort> skyline;  // the bay's far clusters from San Francisco (skyline_port.cpp), made on the first frame after the build
 public:
  void set_landmarks(bool v) { ground_landmarks = v; }
  bool get_landmarks() const { return ground_landmarks; }
};
}  // namespace godot
