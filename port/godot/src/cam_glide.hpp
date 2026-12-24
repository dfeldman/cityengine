// cam_glide.hpp — on to a tram or cable car and off again: the camera glides from where it was to where it will be, instead of being pulled there in a few frames.
// Eye and look are blended (the look by its bearing and its tilt, the short way round) with a soft start and end. Deterministic, no engine.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace cityport {
TUNE(double, GLIDE_S, 1.1);        // s, with no turn in it
TUNE(double, GLIDE_TURN_S, 1.1);   // s more for a half turn
TUNE(double, GLIDE_MOST_M, 90);    // m: further than this it is a new place, and a cut
struct CamGlide {
  using V = std::array<double, 3>;
  bool on = false, known = false, aboard = false; double t = 0, T = 1, yaw0 = 0, tilt0 = 0, turned = 0; V eye0{}, eyeWas{}; double yawWas = 0, tiltWas = 0;
  /** eye, look at: as wanted this frame; heading: where he will look in the end. Both are changed while it glides */
  void frame(double dt, bool riding, double heading, V& eye, V& at) {
    const auto wrap = [](double a) { return std::remainder(a, 2 * 3.14159265358979); };
    double dx = at[0] - eye[0], dy = at[1] - eye[1], dz = at[2] - eye[2]; const double flat = std::hypot(dx, dz), yaw = std::atan2(dx, dz), tilt = std::atan2(dy, flat), far = std::hypot(flat, dy);
    if (known && riding != aboard) {
      on = std::hypot(eye[0] - eyeWas[0], eye[2] - eyeWas[2]) < GLIDE_MOST_M; t = 0; eye0 = eyeWas; yaw0 = yawWas; tilt0 = tiltWas; turned = wrap(heading - yaw0); T = GLIDE_S + GLIDE_TURN_S * std::fabs(turned) / 3.14159265358979;
    }
    aboard = riding; known = true;
    if (on) {
      t += std::min(dt, 0.1); const double x = std::min(1.0, t / T), k = x * x * x * (x * (6 * x - 15) + 10);
      turned += wrap(yaw - yaw0 - turned);   // (it stays on the side it began to turn to)
      for (int i = 0; i < 3; i++) eye[i] = eye0[i] + (eye[i] - eye0[i]) * k;
      const double y = yaw0 + turned * k, p = tilt0 + (tilt - tilt0) * k; at = {eye[0] + std::sin(y) * std::cos(p) * far, eye[1] + std::sin(p) * far, eye[2] + std::cos(y) * std::cos(p) * far};
      yawWas = y; tiltWas = p; if (x >= 1) on = false;
    } else { yawWas = yaw; tiltWas = tilt; }
    eyeWas = eye;
  }
};
}  // namespace cityport
