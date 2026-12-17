// rotors_port.h — render/rotors.ts on the Godot side: a landmark's turning part (MeshBuilder::rotors: a carousel's deck and riders, a
// windmill's sails, a weather vane) as its own MeshInstance3D in the landmark's material, posed each frame about its hub. The angle is
// recomputed from the monotonic clock every frame (phase + t * rate, wrapped in double), never accumulated, so it stays exact however
// long the game runs hands-off. ground_port.h makes one for each Part that carries `rotor` numbers (landmarks_port Output::rotors).
#pragma once
#include <vector>
#include <godot_cpp/classes/mesh_instance3d.hpp>

namespace godot {
class RotorSpin : public MeshInstance3D {
  GDCLASS(RotorSpin, MeshInstance3D)
 protected:
  static void _bind_methods() {}
 public:
  /** r: pivot x y z (the city frame, TS), the placement's turn about y, its scale, the axis in the model's frame (x y z), rate (rad/s), phase (rad) */
  void setup(const std::vector<double>& r);
  void _process(double dt) override;
 private:
  void pose();
  double px = 0, py = 0, pz = 0, rot = 0, scale = 1, ax = 0, ay = 1, az = 0, rate = 0, phase = 0;
};
}  // namespace godot
