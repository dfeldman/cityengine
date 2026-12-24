// furniture_port.h — PORT-ONLY: the well modelled street and park furniture (geo/furniture_fine.hpp) in the game. Worker: parts(marks, make) turns the marks a tile's or a landmark's builders left
// (geo/furniture_marks.hpp) into one MultiMesh of the far shape for each kind (a gp::Part, so the light's height grid sees it as it sees everything else). Main thread: node() draws it, and swaps in
// the near shape for what stands within FURN_NEAR of the camera. GP_OLDFURN=1: the TS's boxes instead.
#pragma once
#include "../../geo/furniture_fine.hpp"
#include <functional>
#include <string>
#include <vector>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include "furniture_marks.hpp"

namespace furn {
bool on();
/** any thread: for each kind among the marks, its far mesh, its places, its triangles and how many */
constexpr int PLAN = 1000;   // (a kind of its own: map_board.hpp)
void plan(const geo::fine::Piece& b, double x, double z, const std::function<void(int kind, godot::Ref<godot::ArrayMesh>, godot::Ref<godot::MultiMesh>, int64_t nv, int64_t nt)>& make);
void parts(const std::vector<geo::fine::Mark>& marks, const std::function<void(int kind, godot::Ref<godot::ArrayMesh>, godot::Ref<godot::MultiMesh>, int64_t nv, int64_t nt)>& make);
/** main thread */
godot::Node3D* node(const godot::Ref<godot::MultiMesh>& far, int kind, const godot::String& name);
}  // namespace furn

namespace godot {
class FurnField : public Node3D {
  GDCLASS(FurnField, Node3D)
 protected:
  static void _bind_methods() {}
  Ref<MultiMesh> closeM; MultiMeshInstance3D* closeN = nullptr;   // within FURN_CLOSE: bolts, words, litter
 public:
  void setup(const Ref<MultiMesh>& far, int kind);
  void _process(double dt) override;
 private:
  void beds(double x, double z, double R0, double F);   // the low iron round street trees
  Ref<MultiMesh> farM, nearM; MultiMeshInstance3D *farN = nullptr, *nearN = nullptr; PackedFloat32Array all; std::vector<uint8_t> isNear; int kind = 0, count = 0; double cx = 0, cz = 0, reach = 0, lastX = 1e18, lastZ = 1e18, wait = 0; bool any = false;
};
}  // namespace godot
