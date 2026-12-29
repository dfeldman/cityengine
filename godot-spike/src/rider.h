// The player on the bike (src/render/rider.ts), from tools/rider-dump.mjs: the avatar kit's body and the bike, skinned in the shader from
// a captured pedal stroke (a matrix palette, one row per frame). The legs follow a cadence from the speed, the wheels the road speed.
#pragma once
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <string>
#include <cmath>
#include <vector>

using namespace godot;

struct RiderTune {
  float cadencePerMps = 9, cadenceMin = 40, cadenceMax = 110;  // rpm, as rider.ts update()
  float leanMax = 0.35f, leanSign = -1, leanSmooth = 4;        // radians, cornering lean clamp (rider.ts), sign for the Godot frame, 1/s
  float posSmooth = 6;                                         // 1/s, smoothing of the position derived from the chase camera
  float liftY = 0.05f;                                         // rider.ts root height above the ground
};

class RiderView {
 public:
  RiderTune tune;
  bool load(const std::string &path, Node3D *parent);
  // camera (Godot space) and its forward vector; ground height at Babylon (x, z)
  template <class G> void follow(double dt, const Vector3 &cam, const Vector3 &fwd, const G &ground) {
    float h = std::atan2(fwd.x, -fwd.z);                  // camera heading, Babylon convention: forward (sin h, cos h)
    float sn = std::sin(h), cs = std::cos(h), cx = cam.x, cz = -cam.z;
    float dx = chaseRight_ * cs + chaseFwd_ * sn, dz = -chaseRight_ * sn + chaseFwd_ * cs;
    float x = cx - dx, z = cz - dz;
    step(dt, x, z, h, ground.at(x, z));
  }
  void set_visible(bool v) { if (root_) root_->set_visible(v); }
  bool ok() const { return root_ != nullptr; }

 private:
  void step(double dt, float x, float z, float camHeading, float y);
  Node3D *root_ = nullptr;
  std::vector<MeshInstance3D *> parts_;
  Ref<ImageTexture> pal_;
  int frames_ = 32;
  float chaseRight_ = 0, chaseFwd_ = -7.4f, wheelR_ = 0.33f;
  bool have_ = false;
  float x_ = 0, z_ = 0, y_ = 0, head_ = 0, speed_ = 0, lean_ = 0, phase_ = 0, wheel_ = 0;
};
