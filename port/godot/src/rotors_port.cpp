// rotors_port.cpp — see rotors_port.h (render/rotors.ts Rotors.raise / update).
#include "rotors_port.h"
#include <chrono>
#include <cmath>
#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace godot {
void RotorSpin::setup(const std::vector<double>& r) {
  if (r.size() < 10) return;
  px = r[0]; py = r[1]; pz = r[2]; rot = r[3]; scale = r[4]; ax = r[5]; ay = r[6]; az = r[7]; rate = r[8]; phase = r[9];
  const double l = std::sqrt(ax * ax + ay * ay + az * az);
  if (l > 0) { ax /= l; ay /= l; az /= l; } else { ax = 0; ay = 1; az = 0; }
  pose();
  set_process(true);
}
void RotorSpin::_process(double) { pose(); }
void RotorSpin::pose() {
  // rotors.ts update: rotationQuaternion = RotationAxis(axis, phase + t * rate), t = performance.now() / 1000 (here the monotonic clock)
  static const auto t0 = std::chrono::steady_clock::now();
  const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  const double a = std::fmod(phase + std::fmod(t * rate, 2 * M_PI), 2 * M_PI);
  // the host's place: landmarks.ts m.rotation.y and m.scaling (worldPosition's turn), then the part's own turn about its hub
  const Basis host = Basis(Vector3(0, 1, 0), (real_t)rot) * Basis::from_scale(Vector3((real_t)scale, (real_t)scale, (real_t)scale));
  const Basis spin = Basis(Vector3((real_t)ax, (real_t)ay, (real_t)az), (real_t)a);
  set_transform(Transform3D(host * spin, Vector3((real_t)px, (real_t)py, (real_t)pz)));
}
}  // namespace godot
