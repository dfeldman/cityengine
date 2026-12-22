#pragma once
// strtod with Clinger's exact path in front: a decimal whose digits fit 2^53 and whose power of ten is within 10^22 is one correctly rounded
// multiply or divide, so the result is strtod's to the bit. Emscripten's strtod works in 128-bit software floats (617 ns against 15), and the city is JSON.
#include <cstdint>
#include <cstdlib>
namespace geo {
inline double fastStrtod(const char* s, char** end) {
  static constexpr double P[23] = {1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
  const char* p = s; const bool neg = *p == '-'; if (neg) p++;
  uint64_t m = 0; int n = 0, e = 0; const char* d0 = p;
  for (; *p >= '0' && *p <= '9'; p++) { m = m * 10 + (uint64_t)(*p - '0'); if (m) n++; if (n > 18) return std::strtod(s, end); }
  if (p == d0 || (*p | 32) == 'x') return std::strtod(s, end);   // (blanks, signs, hex, inf, nan)
  if (*p == '.') { const char* f = ++p; for (; *p >= '0' && *p <= '9'; p++) { m = m * 10 + (uint64_t)(*p - '0'); if (m) n++; if (n > 18) return std::strtod(s, end); } e = -(int)(p - f); }
  if ((*p | 32) == 'e') { const char* q = p + 1; const bool en = *q == '-'; if (*q == '-' || *q == '+') q++; if (*q >= '0' && *q <= '9') { int x = 0; for (; *q >= '0' && *q <= '9'; q++) if (x < 10000) x = x * 10 + (*q - '0'); e += en ? -x : x; p = q; } }
  if (m > (1ull << 53) || e < -22 || e > 22) return std::strtod(s, end);
  if (end) *end = const_cast<char*>(p);
  const double v = e < 0 ? (double)m / P[-e] : (double)m * P[e]; return neg ? -v : v;
}
}  // namespace geo
