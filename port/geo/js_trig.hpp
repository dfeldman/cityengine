// js_trig.hpp — V8's Math.sin / Math.cos (base/ieee754.cc = fdlibm 5.3 k_sin / k_cos / rem_pio2), bit for bit, so the doubles that reach
// float32 only after further arithmetic (ad faces, lamp positions) match the TS. |x| <= 2^19*pi/2 uses the port; beyond that (never
// reached by the furniture) it falls back to libm.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include "v8_fma.hpp"

namespace geo {
namespace fdlibm {
inline uint32_t hiWord(double x) { uint64_t u; std::memcpy(&u, &x, 8); return (uint32_t)(u >> 32); }
inline double withHi(double x, uint32_t hi) { uint64_t u; std::memcpy(&u, &x, 8); u = ((uint64_t)hi << 32) | (u & 0xffffffffu); double r; std::memcpy(&r, &u, 8); return r; }
inline double kSin(double x, double y, int iy) {
  _Pragma("clang fp contract(on)")
  const double half = 0.5, S1 = -1.66666666666666324348e-01, S2 = 8.33333333332248946124e-03, S3 = -1.98412698298579493134e-04,
               S4 = 2.75573137070700676789e-06, S5 = -2.50507602534068634195e-08, S6 = 1.58969099521155010221e-10;
  const uint32_t ix = hiWord(x) & 0x7fffffff;
  if (ix < 0x3e400000) { if ((int)x == 0) return x; }
  const double z = x * x, v = z * x, r = V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, S6, S5), S4), S3), S2);
  if (iy == 0) return V8_MADD(v, V8_MADD(z, r, S1), x);
  return x - V8_MADD(-v, S1, V8_MADD(z, half * y - v * r, -y));
}
inline double kCos(double x, double y) {
  _Pragma("clang fp contract(on)")
  const double one = 1.0, C1 = 4.16666666666666019037e-02, C2 = -1.38888888888741095749e-03, C3 = 2.48015872894767294178e-05,
               C4 = -2.75573143513906633035e-07, C5 = 2.08757232129817482790e-09, C6 = -1.13596475577881948265e-11;
  const uint32_t ix = hiWord(x) & 0x7fffffff;
  if (ix < 0x3e400000) { if ((int)x == 0) return one; }
  const double z = x * x, r = z * V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, C6, C5), C4), C3), C2), C1);
  if (ix < 0x3FD33333) return one - (0.5 * z - V8_MADD(z, r, -(x * y)));
  double qx;
  if (ix > 0x3fe90000) qx = 0.28125; else qx = withHi(0.0, ix - 0x00200000);
  const double hz = 0.5 * z - qx, a = one - qx;
  return a - (hz - V8_MADD(z, r, -(x * y)));
}
// __ieee754_rem_pio2 for |x| <= 2^19*pi/2 (the medium path always refines: equivalent to fdlibm's quick check, which only skips refinement it would not do)
inline int remPio2(double x, double* y) {
  const double half = 0.5, invpio2 = 6.36619772367581382433e-01, pio2_1 = 1.57079632673412561417e+00, pio2_1t = 6.07710050650619224932e-11,
               pio2_2 = 6.07710050630396597660e-11, pio2_2t = 2.02226624879595063154e-21, pio2_3 = 2.02226624871116645580e-21, pio2_3t = 8.47842766036889956997e-32;
  const uint32_t hx = hiWord(x), ix = hx & 0x7fffffff;
  double z, w, t, r, fn;
  if (ix <= 0x3fe921fb) { y[0] = x; y[1] = 0; return 0; }
  if (ix < 0x4002d97c) {
    if ((int32_t)hx > 0) {
      z = x - pio2_1;
      if (ix != 0x3ff921fb) { y[0] = z - pio2_1t; y[1] = (z - y[0]) - pio2_1t; }
      else { z -= pio2_2; y[0] = z - pio2_2t; y[1] = (z - y[0]) - pio2_2t; }
      return 1;
    }
    z = x + pio2_1;
    if (ix != 0x3ff921fb) { y[0] = z + pio2_1t; y[1] = (z - y[0]) + pio2_1t; }
    else { z += pio2_2; y[0] = z + pio2_2t; y[1] = (z - y[0]) + pio2_2t; }
    return -1;
  }
  t = std::fabs(x);
  const int n = (int)(t * invpio2 + half);
  fn = (double)n;
  r = t - fn * pio2_1;
  w = fn * pio2_1t;
  const int j = (int)(ix >> 20);
  y[0] = r - w;
  int i = j - (int)((hiWord(y[0]) >> 20) & 0x7ff);
  if (i > 16) {
    t = r; w = fn * pio2_2; r = t - w; w = fn * pio2_2t - ((t - r) - w); y[0] = r - w;
    i = j - (int)((hiWord(y[0]) >> 20) & 0x7ff);
    if (i > 49) { t = r; w = fn * pio2_3; r = t - w; w = fn * pio2_3t - ((t - r) - w); y[0] = r - w; }
  }
  y[1] = (r - y[0]) - w;
  if ((int32_t)hx < 0) { y[0] = -y[0]; y[1] = -y[1]; return -n; }
  return n;
}
}  // namespace fdlibm

inline double jsSin(double x) {
  using namespace fdlibm;
  const uint32_t ix = hiWord(x) & 0x7fffffff;
  if (ix <= 0x3fe921fb) return kSin(x, 0, 0);
  if (ix >= 0x413921fb) return std::sin(x);  // non-finite or huge: not the medium path
  double y[2];
  const int n = remPio2(x, y);
  switch (n & 3) {
    case 0: return kSin(y[0], y[1], 1);
    case 1: return kCos(y[0], y[1]);
    case 2: return -kSin(y[0], y[1], 1);
    default: return -kCos(y[0], y[1]);
  }
}
inline double jsCos(double x) {
  using namespace fdlibm;
  const uint32_t ix = hiWord(x) & 0x7fffffff;
  if (ix <= 0x3fe921fb) return kCos(x, 0);
  if (ix >= 0x413921fb) return std::cos(x);
  double y[2];
  const int n = remPio2(x, y);
  switch (n & 3) {
    case 0: return kCos(y[0], y[1]);
    case 1: return -kSin(y[0], y[1], 1);
    case 2: return -kCos(y[0], y[1]);
    default: return kSin(y[0], y[1], 1);
  }
}
}  // namespace geo
