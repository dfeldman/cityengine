// js_tan.hpp — V8's Math.tan (base/ieee754.cc = fdlibm 5.3 __kernel_tan + tan), bit for bit; same range rule as js_trig.hpp
// (|x| <= 2^19*pi/2 uses the port, beyond that libm). Built on fdlibm::remPio2.
#pragma once
#include "js_trig.hpp"

namespace geo {
namespace fdlibm {
// ieee754.cc __kernel_tan (iy = 1 for an even quadrant, -1 for odd)
inline double kTan(double x, double y, int iy) {
  static const double pio4 = 7.85398163397448278999e-01, pio4lo = 3.06161699786838301793e-17;
  static const double T[] = {3.33333333333334091986e-01, 1.33333333333201242699e-01, 5.39682539762260521377e-02, 2.18694882948595424599e-02,
                             8.86323982359930005737e-03, 3.59207910759131235356e-03, 1.45620945432529025516e-03, 5.88041240820264096874e-04,
                             2.46463134818469906812e-04, 7.81794442939557092300e-05, 7.14072491382608190305e-05, -1.85586374855275456654e-05,
                             2.59073051863633712884e-05};
  const int32_t hx = (int32_t)hiWord(x);
  const int32_t ix = hx & 0x7fffffff;
  if (ix < 0x3e300000) {  // |x| < 2**-28
    if ((int)x == 0) {
      uint64_t u; std::memcpy(&u, &x, 8);
      if ((((uint32_t)ix | (uint32_t)u) | (uint32_t)(iy + 1)) == 0) return 1.0 / std::fabs(x);
      if (iy == 1) return x;
      double w = x + y, z = w;
      uint64_t zu; std::memcpy(&zu, &z, 8); zu &= 0xffffffff00000000ull; std::memcpy(&z, &zu, 8);
      const double v = y - (z - x);
      double a = -1.0 / w, t = a;
      uint64_t tu; std::memcpy(&tu, &t, 8); tu &= 0xffffffff00000000ull; std::memcpy(&t, &tu, 8);
      const double s = 1.0 + t * z;
      return t + a * (s + t * v);
    }
  }
  if (ix >= 0x3FE59428) {  // |x| >= 0.6744
    if (hx < 0) { x = -x; y = -y; }
    const double z = pio4 - x, w = pio4lo - y;
    x = z + w;
    y = 0.0;
  }
  double z = x * x;
  double w = z * z;
  double r = T[1] + w * (T[3] + w * (T[5] + w * (T[7] + w * (T[9] + w * T[11]))));
  double v = z * (T[2] + w * (T[4] + w * (T[6] + w * (T[8] + w * (T[10] + w * T[12])))));
  const double s = z * x;
  r = y + z * (s * (r + v) + y);
  r += T[0] * s;
  w = x + r;
  if (ix >= 0x3FE59428) {
    v = (double)iy;
    return (double)(1 - ((hx >> 30) & 2)) * (v - 2.0 * (x - (w * w / (w + v) - r)));
  }
  if (iy == 1) return w;
  z = w;
  uint64_t zu; std::memcpy(&zu, &z, 8); zu &= 0xffffffff00000000ull; std::memcpy(&z, &zu, 8);
  v = r - (z - x);
  double t, a = -1.0 / w;
  t = a;
  uint64_t tu; std::memcpy(&tu, &t, 8); tu &= 0xffffffff00000000ull; std::memcpy(&t, &tu, 8);
  const double s2 = 1.0 + t * z;
  return t + a * (s2 + t * v);
}
}  // namespace fdlibm

inline double jsTan(double x) {
  using namespace fdlibm;
  const uint32_t ix = hiWord(x) & 0x7fffffff;
  if (ix <= 0x3fe921fb) return kTan(x, 0.0, 1);
  if (ix >= 0x413921fb) return std::tan(x);  // non-finite or huge: not the medium path
  double y[2];
  const int n = remPio2(x, y);
  return kTan(y[0], y[1], 1 - ((n & 1) << 1));
}
}  // namespace geo
