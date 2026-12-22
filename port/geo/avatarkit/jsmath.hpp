// avatarkit/jsmath.hpp — V8's Math.exp / Math.log / Math.pow / Math.asin (base/ieee754.cc = fdlibm 5.3 e_exp.c, e_log.c, e_pow.c, e_asin.c).
// Transcribed from the JDK's FdLibm.java (the same fdlibm), checked bit for bit against node samples (golden/avatarkit.ts "math", avatarkit_test "math").
// V8 is built with arm64 FMA contraction on, so (like js_atrig.hpp) this header switches contraction on locally.
// Needed by: spec.ts randomSpec (log, pow), animator.ts (exp), poser.ts (pow, asin), mhbody.ts complexion (exp).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include "../v8_fma.hpp"

#if defined(__clang__)
#define AK_V8_FMA _Pragma("clang fp contract(on)")
#else
#define AK_V8_FMA
#endif

namespace geo {
namespace avatarkit {
namespace fdlibm {
inline int32_t hi(double x) { uint64_t u; std::memcpy(&u, &x, 8); return (int32_t)(u >> 32); }
inline int32_t lo(double x) { uint64_t u; std::memcpy(&u, &x, 8); return (int32_t)(uint32_t)u; }
inline double setHi(double x, int32_t h) { uint64_t u; std::memcpy(&u, &x, 8); u = ((uint64_t)(uint32_t)h << 32) | (u & 0xffffffffull); double r; std::memcpy(&r, &u, 8); return r; }
inline double setLo(double x, int32_t l) { uint64_t u; std::memcpy(&u, &x, 8); u = (u & 0xffffffff00000000ull) | (uint32_t)l; double r; std::memcpy(&r, &u, 8); return r; }
constexpr int32_t EXP_SIGNIF_BITS = 0x7fffffff;
constexpr int32_t EXP_BITS = 0x7ff00000;
constexpr double TWO54 = 18014398509481984.0;
constexpr double HUGE_ = 1.0e+300;

AK_V8_FMA
inline double asin(double x) {  // e_asin.c
  constexpr double pio2_hi = 0x1.921fb54442d18p0, pio2_lo = 0x1.1a62633145c07p-54, pio4_hi = 0x1.921fb54442d18p-1;
  constexpr double pS0 = 0x1.5555555555555p-3, pS1 = -0x1.4d61203eb6f7dp-2, pS2 = 0x1.9c1550e884455p-3, pS3 = -0x1.48228b5688f3bp-5,
                   pS4 = 0x1.9efe07501b288p-11, pS5 = 0x1.23de10dfdf709p-15, qS1 = -0x1.33a271c8a2d4bp1, qS2 = 0x1.02ae59c598ac8p1,
                   qS3 = -0x1.6066c1b8d0159p-1, qS4 = 0x1.3b8c5b12e9282p-4;
  double t = 0, w, p, q, c, r, s;
  int32_t hx = hi(x), ix = hx & EXP_SIGNIF_BITS;
  if (ix >= 0x3ff00000) {
    if (((ix - 0x3ff00000) | lo(x)) == 0) return V8_MADD(x, pio2_hi, x * pio2_lo);
    return (x - x) / (x - x);
  } else if (ix < 0x3fe00000) {
    if (ix < 0x3e400000) {
      if (HUGE_ + x > 1.0) return x;
    } else {
      t = x * x;
    }
    p = t * V8_MADD(t, V8_MADD(t, V8_MADD(t, V8_MADD(t, V8_MADD(t, pS5, pS4), pS3), pS2), pS1), pS0);
    q = V8_MADD(t, V8_MADD(t, V8_MADD(t, V8_MADD(t, qS4, qS3), qS2), qS1), 1.0);
    w = p / q;
    return V8_MADD(x, w, x);
  }
  w = 1.0 - std::fabs(x);
  t = w * 0.5;
  p = t * V8_MADD(t, V8_MADD(t, V8_MADD(t, V8_MADD(t, V8_MADD(t, pS5, pS4), pS3), pS2), pS1), pS0);
  q = V8_MADD(t, V8_MADD(t, V8_MADD(t, V8_MADD(t, qS4, qS3), qS2), qS1), 1.0);
  s = std::sqrt(t);
  if (ix >= 0x3FEF3333) {
    w = p / q;
    t = pio2_hi - (2.0 * V8_MADD(s, w, s) - pio2_lo);
  } else {
    w = s;
    w = setLo(w, 0);
    c = V8_MADD(-w, w, t) / (s + w);
    r = p / q;
    p = V8_MADD(2.0 * s, r, -(pio2_lo - 2.0 * c));
    q = pio4_hi - 2.0 * w;
    t = pio4_hi - (p - q);
  }
  return (hx > 0) ? t : -t;
}

AK_V8_FMA
inline double exp(double x) {  // e_exp.c
  constexpr double half[2] = {0.5, -0.5};
  constexpr double twom1000 = 0x1.0p-1000, o_threshold = 0x1.62e42fefa39efp9, u_threshold = -0x1.74910d52d3051p9;
  constexpr double ln2HI[2] = {0x1.62e42feep-1, -0x1.62e42feep-1}, ln2LO[2] = {0x1.a39ef35793c76p-33, -0x1.a39ef35793c76p-33};
  constexpr double invln2 = 0x1.71547652b82fep0;
  constexpr double P1 = 0x1.555555555553ep-3, P2 = -0x1.6c16c16bebd93p-9, P3 = 0x1.1566aaf25de2cp-14, P4 = -0x1.bbd41c5d26bf1p-20, P5 = 0x1.6376972bea4d0p-25;
  double y, hi_ = 0.0, lo_ = 0.0, c, t;
  int32_t k = 0, xsb, hx = hi(x);
  xsb = (hx >> 31) & 1;
  hx &= EXP_SIGNIF_BITS;
  if (hx >= 0x40862E42) {
    if (hx >= 0x7ff00000) {
      if (((hx & 0xfffff) | lo(x)) != 0) return x + x;
      return (xsb == 0) ? x : 0.0;
    }
    if (x > o_threshold) return HUGE_ * HUGE_;
    if (x < u_threshold) return twom1000 * twom1000;
  }
  if (hx > 0x3fd62e42) {
    if (hx < 0x3FF0A2B2) {
      hi_ = x - ln2HI[xsb];
      lo_ = ln2LO[xsb];
      k = 1 - xsb - xsb;
    } else {
      k = (int32_t)V8_MADD(invln2, x, half[xsb]);
      t = k;
      hi_ = V8_MADD(-t, ln2HI[0], x);
      lo_ = t * ln2LO[0];
    }
    x = hi_ - lo_;
  } else if (hx < 0x3e300000) {
    if (HUGE_ + x > 1.0) return 1.0 + x;
  } else {
    k = 0;
  }
  t = x * x;
  c = V8_MADD(-t, V8_MADD(t, V8_MADD(t, V8_MADD(t, V8_MADD(t, P5, P4), P3), P2), P1), x);
  if (k == 0) return 1.0 - ((x * c) / (c - 2.0) - x);
  y = 1.0 - ((lo_ - (x * c) / (2.0 - c)) - hi_);
  if (k >= -1021) {
    y = setHi(y, hi(y) + (k << 20));
    return y;
  }
  y = setHi(y, hi(y) + ((k + 1000) << 20));
  return y * twom1000;
}

AK_V8_FMA
inline double log(double x) {  // e_log.c
  constexpr double ln2_hi = 0x1.62e42feep-1, ln2_lo = 0x1.a39ef35793c76p-33, Lg1 = 0x1.5555555555593p-1, Lg2 = 0x1.999999997fa04p-2,
                   Lg3 = 0x1.2492494229359p-2, Lg4 = 0x1.c71c51d8e78afp-3, Lg5 = 0x1.7466496cb03dep-3, Lg6 = 0x1.39a09d078c69fp-3, Lg7 = 0x1.2f112df3e5244p-3;
  double hfsq, f, s, z, R, w, t1, t2, dk;
  int32_t k, hx, i, j, lx;
  hx = hi(x);
  lx = lo(x);
  k = 0;
  if (hx < 0x00100000) {
    if (((hx & EXP_SIGNIF_BITS) | lx) == 0) return -TWO54 / 0.0;
    if (hx < 0) return (x - x) / 0.0;
    k -= 54;
    x *= TWO54;
    hx = hi(x);
  }
  if (hx >= EXP_BITS) return x + x;
  k += (hx >> 20) - 1023;
  hx &= 0x000fffff;
  i = (hx + 0x95f64) & 0x100000;
  x = setHi(x, hx | (i ^ 0x3ff00000));
  k += (i >> 20);
  f = x - 1.0;
  if ((0x000fffff & (2 + hx)) < 3) {
    if (f == 0.0) {
      if (k == 0) return 0.0;
      dk = (double)k;
      return V8_MADD(dk, ln2_hi, dk * ln2_lo);
    }
    R = f * f * V8_MADD(-0.33333333333333333, f, 0.5);
    if (k == 0) return f - R;
    dk = (double)k;
    return V8_MADD(dk, ln2_hi, -(V8_MADD(-dk, ln2_lo, R) - f));
  }
  s = f / (2.0 + f);
  dk = (double)k;
  z = s * s;
  i = hx - 0x6147a;
  w = z * z;
  j = 0x6b851 - hx;
  t1 = w * V8_MADD(w, V8_MADD(w, Lg6, Lg4), Lg2);
  t2 = z * V8_MADD(w, V8_MADD(w, V8_MADD(w, Lg7, Lg5), Lg3), Lg1);
  i |= j;
  R = t2 + t1;
  if (i > 0) {
    hfsq = 0.5 * f * f;
    if (k == 0) return f - V8_MADD(-s, hfsq + R, hfsq);
    return V8_MADD(dk, ln2_hi, -((hfsq - V8_MADD(s, hfsq + R, dk * ln2_lo)) - f));
  }
  if (k == 0) return V8_MADD(-s, f - R, f);
  return V8_MADD(dk, ln2_hi, -(V8_MADD(s, f - R, -(dk * ln2_lo)) - f));
}

}  // namespace fdlibm
#if defined(__clang__)
#pragma clang fp contract(off)  // the FMA pragma above is file scope: switch it back so the includer's arithmetic stays uncontracted
#endif

inline double jsAsin(double x) { return fdlibm::asin(x); }
inline double jsExp(double x) { return fdlibm::exp(x); }
inline double jsLog(double x) { return fdlibm::log(x); }
// Math.pow: this V8 (14.x) returns x*x for y == 2 and otherwise the platform libm's pow, bit for bit (800k node samples, macOS arm64: 0 differences;
// the JDK's fdlibm pow differs on 8% of arguments, so it is not used). Off Apple libm the last bit of pow may differ.
inline double jsPow(double x, double y) { return y == 2.0 ? x * x : std::pow(x, y); }
}  // namespace avatarkit
}  // namespace geo
