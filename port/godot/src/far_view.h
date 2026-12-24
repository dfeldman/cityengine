// far_view.h — what lies behind the eye: the traffic and the people of one kind are one drawing over the whole town, so whoever cannot be seen is left out by hand. (Phones: quality.h carThin, folkThin)
#pragma once
#include <cmath>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include "tune.hpp"
namespace cityport {
TUNE(double, BEHIND_FROM, 14); TUNE(double, BEHIND_COS, 0.2);   // m: nearer ones are always drawn (their shadows reach into the picture); the cosine of the angle off the line of sight from where one is behind (a wide phone sees 52 degrees to each side)
struct FarView {
  double x = 0, z = 0, fx = 0, fz = 0; bool on = false;   // the city's frame
  void at(godot::Node* n) { godot::Viewport* v = n ? n->get_viewport() : nullptr; godot::Camera3D* c = v ? v->get_camera_3d() : nullptr; on = c != nullptr; if (!on) return; const auto T = c->get_global_transform(); const godot::Vector3 b = T.basis.get_column(2); x = T.origin.x; z = -T.origin.z; fx = -b.x; fz = b.z; const double l = std::hypot(fx, fz); on = l > .3; if (on) fx /= l, fz /= l; }   // (looking straight down: all of them)
  bool behind(double px, double pz) const { const double dx = px - x, dz = pz - z, d = std::hypot(dx, dz); return on && d > BEHIND_FROM && dx * fx + dz * fz < BEHIND_COS * d; }
};
}  // namespace cityport
