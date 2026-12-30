// cafe_diners.hpp — src/render/cafe-diners.ts: the per-diner decisions of CafeDiners.update (which body variant a seat gets, where the body's root stands, its animation
// phase and its four colours). The bake (Babylon BakedVertexAnimation) and the thin-instance buffers are the caller's: crowd_port.cpp (godot) draws through the crowd's
// baked bodies. Line-by-line port, `// cafe-diners.ts:N` tags, TS names kept.
#pragma once
#include "tune.hpp"
#include <cmath>
#include <cstddef>
#include "js_trig.hpp"

namespace geo {
namespace cafe_diners {

// cafe-diners.ts:28 frames baked over the clip's loop; :32 RANGE and :33 REPICK
TUNE(int, FRAMES, 16);
TUNE(double, RANGE, 140);
constexpr double REPICK = 20;
// :37 the body's root from the chair's foot point: back along the chair's facing, and up
TUNE(double, SEAT_BACK, -0.38);
TUNE(double, SEAT_UP, -0.03);

// :40 Paris dresses dark
inline const double SKINS[6][3] = {{0.96, 0.8, 0.69}, {0.92, 0.72, 0.58}, {0.82, 0.6, 0.45}, {0.66, 0.45, 0.32}, {0.48, 0.32, 0.22}, {0.36, 0.23, 0.16}};
inline const double HAIRS[6][3] = {{0.1, 0.08, 0.07}, {0.24, 0.16, 0.1}, {0.45, 0.32, 0.2}, {0.75, 0.6, 0.38}, {0.55, 0.25, 0.12}, {0.6, 0.6, 0.6}};
inline const double TOPS[9][3] = {{0.12, 0.14, 0.22}, {0.1, 0.1, 0.11}, {0.62, 0.48, 0.32}, {0.45, 0.45, 0.47}, {0.92, 0.91, 0.88}, {0.55, 0.14, 0.14}, {0.2, 0.32, 0.5}, {0.3, 0.36, 0.26}, {0.78, 0.6, 0.5}};
inline const double BOTTOMS[5][3] = {{0.16, 0.2, 0.32}, {0.1, 0.1, 0.12}, {0.5, 0.45, 0.38}, {0.28, 0.28, 0.3}, {0.2, 0.26, 0.42}};

// Math.sin past the jsSin port's range (the hash argument reaches ~3e6 at a 6 km local coordinate): the Cody-Waite reduction of paris_batch3_olympiades.hpp jsSinHuge
// (kept here under its own name), fdlibm's kernels after it; an odd function, so a negative argument is the positive one negated.
inline double dinerSinHuge(double x) {
  static const double P[8] = {1.570770263671875, 2.6063062250614166e-05, 6.076561476220377e-11, 5.390219520728934e-15, 8.333679235349243e-20, 6.368190097923349e-25, 1.2706515401089227e-29, 4.3358109130080075e-35};
  const double fn = std::floor(x * 6.36619772367581382433e-01 + 0.5);
  double t = x;
  for (int k = 0; k < 3; k++) t = t - fn * P[k];
  double lo = 0;
  for (int k = 7; k >= 3; k--) lo = lo - fn * P[k];
  const double y0 = t + lo, y1 = (t - y0) + lo;
  switch ((int)std::fmod(fn, 4.0) & 3) {
    case 0: return fdlibm::kSin(y0, y1, 1);
    case 1: return fdlibm::kCos(y0, y1);
    case 2: return -fdlibm::kSin(y0, y1, 1);
    default: return -fdlibm::kCos(y0, y1);
  }
}
inline double dinerSin(double x) { return x >= 1.6e6 ? dinerSinHuge(x) : x <= -1.6e6 ? -dinerSinHuge(-x) : jsSin(x); }
// :49 hash
inline double hash(double a, double b, double k) { const double v = dinerSin(a * 127.1 + b * 311.7 + k * 74.7) * 43758.5453; return v - std::floor(v); }
// :50 pick: the index (the caller indexes its own list)
inline size_t pickIndex(size_t n, double h) { return (size_t)std::floor(h * (double)n) % n; }
template <size_t N> const double* pick(const double (&list)[N][3], double h) { return list[pickIndex(N, h)]; }

struct Look {
  size_t variant = 0;          // :186 the body variant
  double bx = 0, bz = 0;       // :199 the body's root (the chair's foot point moved back along its facing)
  double phase = 0;            // :202 animation start, in frames
  const double *skin = nullptr, *top = nullptr, *bottom = nullptr, *hair = nullptr;   // :203
};

// :186 + :199..203 one seat (foot point x, z; chair yaw) among `nv` baked variants
inline Look look(double sx, double sz, double yaw, size_t nv) {
  Look l;
  l.variant = (size_t)std::floor(hash(sx, sz, 1) * (double)nv) % nv;
  l.bx = sx - jsSin(yaw) * SEAT_BACK; l.bz = sz - jsCos(yaw) * SEAT_BACK;
  l.phase = hash(sx, sz, 2) * FRAMES;
  l.skin = pick(SKINS, hash(sx, sz, 3)); l.top = pick(TOPS, hash(sx, sz, 4)); l.bottom = pick(BOTTOMS, hash(sx, sz, 5)); l.hair = pick(HAIRS, hash(sx, sz, 6));
  return l;
}

}  // namespace cafe_diners
}  // namespace geo
