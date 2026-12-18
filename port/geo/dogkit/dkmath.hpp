// dkmath.hpp — assetkit/dogkit/src/math.ts (the half dogs.hpp does not already have) and meshutil.ts. Namespace geo::dogs, like dogs.hpp.
#pragma once
#include "../dogs.hpp"
namespace geo { namespace dogs {
inline V3 scale(const V3& a, double s) { return {a[0] * s, a[1] * s, a[2] * s}; }
inline double dot(const V3& a, const V3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline V3 fdir(const Frame& f, const V3& l) {   // math.ts:57
  return {f.x[0] * l[0] + f.y[0] * l[1] + f.z[0] * l[2], f.x[1] * l[0] + f.y[1] * l[1] + f.z[1] * l[2], f.x[2] * l[0] + f.y[2] * l[1] + f.z[2] * l[2]};
}
inline double smoothstep(double a, double b, double x) { const double t = clampd((x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline V3 rotateV(const V3& v, const V3& k, double a) {   // math.ts:68 rotate (Rodrigues)
  const double c = jsCos(a), s = jsSin(a), d = dot(k, v);
  const V3 kx = cross(k, v);
  return {v[0] * c + kx[0] * s + k[0] * d * (1 - c), v[1] * c + kx[1] * s + k[1] * d * (1 - c), v[2] * c + kx[2] * s + k[2] * d * (1 - c)};
}
inline double hash3(double x, double y, double z, double seed) {   // math.ts:76
  int32_t h = imul((double)toInt32(x), 374761393) ^ imul((double)toInt32(y), 668265263) ^ imul((double)toInt32(z), 1274126177) ^ imul((double)toInt32(seed), 1442695041);
  h = imul((double)(h ^ (int32_t)((uint32_t)h >> 13)), 1274126177);
  h ^= (int32_t)((uint32_t)h >> 16);
  return ((double)(uint32_t)h / 4294967295.0) * 2 - 1;
}
inline double noise3(double x, double y, double z, double seed) {
  const double xi = std::floor(x), yi = std::floor(y), zi = std::floor(z);
  const double xf = x - xi, yf = y - yi, zf = z - zi;
  const double u = xf * xf * (3 - 2 * xf), v = yf * yf * (3 - 2 * yf), w = zf * zf * (3 - 2 * zf);
  auto c = [&](double dx, double dy, double dz) { return hash3(xi + dx, yi + dy, zi + dz, seed); };
  const double x00 = lerpd(c(0, 0, 0), c(1, 0, 0), u), x10 = lerpd(c(0, 1, 0), c(1, 1, 0), u);
  const double x01 = lerpd(c(0, 0, 1), c(1, 0, 1), u), x11 = lerpd(c(0, 1, 1), c(1, 1, 1), u);
  return lerpd(lerpd(x00, x10, v), lerpd(x01, x11, v), w);
}
inline double fbm(double x, double y, double z, double seed, int oct = 3) {
  double a = 0.5, f = 1, s = 0, n = 0;
  for (int i = 0; i < oct; i++) { s += a * noise3(x * f, y * f, z * f, seed + i * 101); n += a; a *= 0.5; f *= 2.03; }
  return s / n;
}
inline double sgn(double x) { return jsSign(x); }
inline double hyp3(const V3& a) { return jsHypot({a[0], a[1], a[2]}); }
// meshutil.ts orientLike: flip every triangle if the winding disagrees with the normals (majority vote)
inline void orientLike(const float* pos, const float* nrm, uint32_t* idx, size_t n) {
  int agree = 0;
  for (size_t t = 0; t < n; t += 3) {
    const uint32_t a = idx[t], b = idx[t + 1], c = idx[t + 2];
    const V3 ab = {pos[b * 3] - (double)pos[a * 3], pos[b * 3 + 1] - (double)pos[a * 3 + 1], pos[b * 3 + 2] - (double)pos[a * 3 + 2]};
    const V3 ac = {pos[c * 3] - (double)pos[a * 3], pos[c * 3 + 1] - (double)pos[a * 3 + 1], pos[c * 3 + 2] - (double)pos[a * 3 + 2]};
    const V3 fn = cross(ab, ac);
    const double s = fn[0] * nrm[a * 3] + fn[1] * nrm[a * 3 + 1] + fn[2] * nrm[a * 3 + 2];
    agree += s > 0 ? 1 : -1;
  }
  if (agree > 0) for (size_t t = 0; t < n; t += 3) std::swap(idx[t + 1], idx[t + 2]);
}
}}
