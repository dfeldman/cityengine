// JS number semantics the ports must reproduce exactly: ToInt32/ToUint32, Math.imul, Math.round, and the
// shortest round-trip number→string (template literals, Map keys). Shared by every module in runtime/geo.
#pragma once
#include "fast_num.hpp"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <limits>
#include <string>

namespace geo {

// ECMAScript ToInt32: truncate, wrap mod 2^32 (NaN/±Inf → 0). `x | 0`, and every bitwise operand.
inline int32_t toInt32(double x) {
  if (!std::isfinite(x)) return 0;
  double t = std::trunc(x);
  double m = std::fmod(t, 4294967296.0);
  if (m < 0) m += 4294967296.0;
  return (int32_t)(uint32_t)m;
}
// `x >>> 0`
inline uint32_t toUint32(double x) { return (uint32_t)toInt32(x); }
// Math.imul
inline int32_t imul(double a, double b) { return (int32_t)((uint32_t)toInt32(a) * (uint32_t)toInt32(b)); }
// Math.round: ties toward +∞ (std::round rounds half away from zero, which differs on negatives)
inline double jsRound(double x) {
  if (!std::isfinite(x)) return x;
  double f = std::floor(x);
  return (x - f >= 0.5) ? f + 1 : f;
}
// Math.max / Math.min: NaN if either is NaN
inline double jsMax(double a, double b) { return (std::isnan(a) || std::isnan(b)) ? NAN : (a > b ? a : (a < b ? b : (std::signbit(a) ? b : a))); }
inline double jsMin(double a, double b) { return (std::isnan(a) || std::isnan(b)) ? NAN : (a < b ? a : (a > b ? b : (std::signbit(a) ? a : b))); }

// Math.sign
inline double jsSign(double x) { return std::isnan(x) || x == 0 ? x : (x > 0 ? 1.0 : -1.0); }
inline double jsOr1(double v) { return (v == 0 || std::isnan(v)) ? 1.0 : v; }  // `v || 1`
// V8's Math.hypot (builtins math.tq): max-scaled sum of squares with Kahan compensation.
inline double jsHypot(std::initializer_list<double> xs) {
  double mx = 0;
  bool nan = false;
  for (double x : xs) { double v = std::fabs(x); if (std::isnan(v)) nan = true; else if (v > mx) mx = v; }
  if (mx == std::numeric_limits<double>::infinity()) return mx;
  if (nan) return std::numeric_limits<double>::quiet_NaN();
  if (mx == 0) return 0;
  double sum = 0, comp = 0;
  for (double x : xs) {
    const double n = std::fabs(x) / mx;
    const double summand = n * n - comp;
    const double prelim = sum + summand;
    comp = (prelim - sum) - summand;
    sum = prelim;
  }
  return std::sqrt(sum) * mx;
}

// Number.prototype.toString(): shortest digits that round-trip, JS layout (integers plain up to 1e21, exponent beyond).
inline std::string jsNumberToString(double v) {
  if (std::isnan(v)) return "NaN";
  if (std::isinf(v)) return v > 0 ? "Infinity" : "-Infinity";
  if (v == 0) return "0";
  if (std::fabs(v) < 1e15 && v == std::floor(v)) return std::to_string((long long)v);   // (whole numbers, by far the most: the same text, at once)
  char buf[40];
  int prec = 1;
  for (; prec <= 17; prec++) {
    std::snprintf(buf, sizeof buf, "%.*e", prec - 1, v);
    if (geo::fastStrtod(buf, nullptr) == v) break;
  }
  // buf = [-]d.ddde[+-]xx → digits + exponent
  std::string s(buf);
  bool neg = s[0] == '-';
  if (neg) s = s.substr(1);
  size_t e = s.find('e');
  int exp = std::atoi(s.c_str() + e + 1);
  std::string digits;
  for (size_t i = 0; i < e; i++) if (s[i] != '.') digits += s[i];
  while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
  const int k = (int)digits.size(), n = exp + 1;
  std::string out;
  if (k <= n && n <= 21) out = digits + std::string(n - k, '0');
  else if (0 < n && n <= 21) out = digits.substr(0, n) + "." + digits.substr(n);
  else if (-6 < n && n <= 0) out = "0." + std::string(-n, '0') + digits;
  else {
    const int e1 = n - 1;
    out = digits.substr(0, 1) + (k > 1 ? "." + digits.substr(1) : "") + "e" + (e1 >= 0 ? "+" : "-") + std::to_string(std::abs(e1));
  }
  return neg ? "-" + out : out;
}

}  // namespace geo
