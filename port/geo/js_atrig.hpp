// js_atrig.hpp — V8's Math.acos / Math.atan / Math.atan2 (base/ieee754.cc = fdlibm 5.3 e_acos.c, s_atan.c, e_atan2.c), bit for bit.
// The system libm differs from V8 in the last place on ~6-25% of arguments, which flips float32 vertices downstream.
// Verified against 200k node samples each (carkit_test "atrig" section).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include "v8_fma.hpp"

// V8's ieee754.cc is built by clang with its default -ffp-contract=on, so on arm64 the polynomial sums fuse into fma (what node here does).
// The port is compiled with -ffp-contract=off everywhere else, so these three functions switch contraction back on locally.
#if defined(__clang__)
#define GEO_V8_FMA _Pragma("clang fp contract(on)")
#else
#define GEO_V8_FMA
#endif

namespace geo {
namespace fdlibm {
inline uint32_t atHi(double x) { uint64_t u; std::memcpy(&u, &x, 8); return (uint32_t)(u >> 32); }
inline uint32_t atLo(double x) { uint64_t u; std::memcpy(&u, &x, 8); return (uint32_t)u; }
inline double atLoZero(double x) { uint64_t u; std::memcpy(&u, &x, 8); u &= 0xffffffff00000000ull; double r; std::memcpy(&r, &u, 8); return r; }

constexpr double atanhi[] = {4.63647609000806093515e-01, 7.85398163397448278999e-01, 9.82793723247329054082e-01, 1.57079632679489655800e+00};
constexpr double atanlo[] = {2.26987774529616870924e-17, 3.06161699786838301793e-17, 1.39033110312309984516e-17, 6.12323399573676603587e-17};
constexpr double aT[] = {3.33333333333329318027e-01, -1.99999999998764832476e-01, 1.42857142725034663711e-01, -1.11111104054623557880e-01,
                         9.09088713343650656196e-02, -7.69187620504482999495e-02, 6.66107313738753120669e-02, -5.83357013379057348645e-02,
                         4.97687799461593236017e-02, -3.65315727442169155270e-02, 1.62858201153657823623e-02};

inline double atan(double x) {
  GEO_V8_FMA
  int32_t hx = (int32_t)atHi(x);
  int32_t ix = hx & 0x7fffffff;
  int id;
  if (ix >= 0x44100000) {  // |x| >= 2^66
    if (ix > 0x7ff00000 || (ix == 0x7ff00000 && atLo(x) != 0)) return x + x;
    return hx > 0 ? atanhi[3] + atanlo[3] : -atanhi[3] - atanlo[3];
  }
  if (ix < 0x3fdc0000) {  // |x| < 0.4375
    if (ix < 0x3e200000) return x;  // |x| < 2^-29
    id = -1;
  } else {
    x = std::fabs(x);
    if (ix < 0x3ff30000) {
      if (ix < 0x3fe60000) { id = 0; x = (2.0 * x - 1.0) / (2.0 + x); }
      else { id = 1; x = (x - 1.0) / (x + 1.0); }
    } else {
      if (ix < 0x40038000) { id = 2; x = (x - 1.5) / V8_MADD(1.5, x, 1.0); }
      else { id = 3; x = -1.0 / x; }
    }
  }
  double z = x * x;
  double w = z * z;
  double s1 = z * V8_MADD(w, V8_MADD(w, V8_MADD(w, V8_MADD(w, V8_MADD(w, aT[10], aT[8]), aT[6]), aT[4]), aT[2]), aT[0]);
  double s2 = w * V8_MADD(w, V8_MADD(w, V8_MADD(w, V8_MADD(w, aT[9], aT[7]), aT[5]), aT[3]), aT[1]);
  if (id < 0) return V8_MADD(-x, s1 + s2, x);
  z = atanhi[id] - (V8_MADD(x, s1 + s2, -atanlo[id]) - x);
  return hx < 0 ? -z : z;
}

inline double atan2(double y, double x) {
  GEO_V8_FMA
  const double tiny = 1.0e-300, pi_o_2 = 1.5707963267948965580E+00, pi = 3.1415926535897931160E+00, pi_lo = 1.2246467991473531772E-16;
  int32_t hx = (int32_t)atHi(x), ix = hx & 0x7fffffff;
  uint32_t lx = atLo(x);
  int32_t hy = (int32_t)atHi(y), iy = hy & 0x7fffffff;
  uint32_t ly = atLo(y);
  if (((uint32_t)ix | ((lx | (0u - lx)) >> 31)) > 0x7ff00000u || ((uint32_t)iy | ((ly | (0u - ly)) >> 31)) > 0x7ff00000u) return x + y;
  if ((((uint32_t)hx - 0x3ff00000u) | lx) == 0) return atan(y);
  int m = ((hy >> 31) & 1) | ((hx >> 30) & 2);
  if (((uint32_t)iy | ly) == 0) {
    switch (m) { case 0: case 1: return y; case 2: return pi + tiny; default: return -pi - tiny; }
  }
  if (((uint32_t)ix | lx) == 0) return hy < 0 ? -pi_o_2 - tiny : pi_o_2 + tiny;
  if (ix == 0x7ff00000) {
    if (iy == 0x7ff00000) {
      switch (m) { case 0: return 7.8539816339744827900E-01 + tiny; case 1: return -7.8539816339744827900E-01 - tiny;
                   case 2: return 3.0 * 7.8539816339744827900E-01 + tiny; default: return -3.0 * 7.8539816339744827900E-01 - tiny; }
    }
    switch (m) { case 0: return 0.0; case 1: return -0.0; case 2: return pi + tiny; default: return -pi - tiny; }
  }
  if (iy == 0x7ff00000) return hy < 0 ? -pi_o_2 - tiny : pi_o_2 + tiny;
  int32_t k = (iy - ix) >> 20;
  double z;
  if (k > 60) z = pi_o_2 + 0.5 * pi_lo;
  else if (hx < 0 && k < -60) z = 0.0;
  else z = atan(std::fabs(y / x));
  switch (m) {
    case 0: return z;
    case 1: return -z;
    case 2: return pi - (z - pi_lo);
    default: return (z - pi_lo) - pi;
  }
}

inline double acos(double x) {
  GEO_V8_FMA
  const double pi = 3.14159265358979311600e+00, pio2_hi = 1.57079632679489655800e+00, pio2_lo = 6.12323399573676603587e-17;
  const double pS0 = 1.66666666666666657415e-01, pS1 = -3.25565818622400915405e-01, pS2 = 2.01212532134862925881e-01,
               pS3 = -4.00555345006794114027e-02, pS4 = 7.91534994289814532176e-04, pS5 = 3.47933107596021167570e-05,
               qS1 = -2.40339491173441421878e+00, qS2 = 2.02094576023350569471e+00, qS3 = -6.88283971605453293030e-01,
               qS4 = 7.70381505559019352791e-02;
  int32_t hx = (int32_t)atHi(x), ix = hx & 0x7fffffff;
  if (ix >= 0x3ff00000) {
    if ((((uint32_t)ix - 0x3ff00000u) | atLo(x)) == 0) return hx > 0 ? 0.0 : pi + 2.0 * pio2_lo;
    return (x - x) / (x - x);
  }
  if (ix < 0x3fe00000) {
    if (ix <= 0x3c600000) return pio2_hi + pio2_lo;
    double z = x * x;
    double p = z * V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, pS5, pS4), pS3), pS2), pS1), pS0);
    double q = V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, qS4, qS3), qS2), qS1), 1.0);
    double r = p / q;
    return pio2_hi - (x - V8_MADD(-x, r, pio2_lo));
  } else if (hx < 0) {
    double z = (1.0 + x) * 0.5;
    double p = z * V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, pS5, pS4), pS3), pS2), pS1), pS0);
    double q = V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, qS4, qS3), qS2), qS1), 1.0);
    double s = std::sqrt(z);
    double r = p / q;
    double w = V8_MADD(r, s, -pio2_lo);
    return pi - 2.0 * (s + w);
  } else {
    double z = (1.0 - x) * 0.5;
    double s = std::sqrt(z);
    double df = atLoZero(s);
    double c = V8_MADD(-df, df, z) / (s + df);
    double p = z * V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, pS5, pS4), pS3), pS2), pS1), pS0);
    double q = V8_MADD(z, V8_MADD(z, V8_MADD(z, V8_MADD(z, qS4, qS3), qS2), qS1), 1.0);
    double r = p / q;
    double w = V8_MADD(r, s, c);
    return 2.0 * (df + w);
  }
}
}  // namespace fdlibm
inline double jsAtan(double x) { return fdlibm::atan(x); }
inline double jsAtan2(double y, double x) { return fdlibm::atan2(y, x); }
inline double jsAcos(double x) { return fdlibm::acos(x); }
}  // namespace geo
