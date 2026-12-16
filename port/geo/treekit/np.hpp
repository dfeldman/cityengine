// treekit/np.hpp — the handful of NumPy / Python behaviours treekit relies on, in the same operation order.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#include "../json.hpp"

namespace geo {
namespace treekit {

constexpr double PI = 3.141592653589793;  // np.pi
constexpr double DEG2RAD = PI / 180.0;    // np.deg2rad(x) = x * (pi / 180)
inline double deg2rad(double x) { return x * DEG2RAD; }
inline double pyround(double x) { return std::nearbyint(x); }  // Python round()/np.round: half to even
inline int64_t pyroundi(double x) { return (int64_t)std::nearbyint(x); }
inline double clip(double x, double lo, double hi) { return std::min(std::max(x, lo), hi); }  // np.clip

struct V3 {
  double x = 0, y = 0, z = 0;
  constexpr V3() = default;
  constexpr V3(double a, double b, double c) : x(a), y(b), z(c) {}
  double& operator[](int i) { return i == 0 ? x : i == 1 ? y : z; }
  double operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; }
};
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline V3 operator/(V3 a, double s) { return {a.x / s, a.y / s, a.z / s}; }
inline double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double norm(V3 a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }

// np.sum on a contiguous float64 vector: pairwise summation (numpy loops.c.src pairwise_sum)
inline double pairwise(const double* a, size_t n) {
  if (n < 8) {
    double res = 0.;  // numpy starts the reduction from the first element; -0/0 start is immaterial for our data
    for (size_t i = 0; i < n; i++) res += a[i];
    return res;
  } else if (n <= 128) {
    double r[8];
    for (int k = 0; k < 8; k++) r[k] = a[k];
    size_t i;
    for (i = 8; i < n - (n % 8); i += 8)
      for (int k = 0; k < 8; k++) r[k] += a[i + k];
    double res = ((r[0] + r[1]) + (r[2] + r[3])) + ((r[4] + r[5]) + (r[6] + r[7]));
    for (; i < n; i++) res += a[i];
    return res;
  }
  size_t n2 = n / 2;
  n2 -= n2 % 8;
  return pairwise(a, n2) + pairwise(a + n2, n - n2);
}
inline double np_sum(const std::vector<double>& v) { return v.empty() ? 0.0 : pairwise(v.data(), v.size()); }

// np.linspace(0, 1, n) (endpoint): i * (1/(n-1)), last exactly 1
inline std::vector<double> linspace01(size_t n) {
  std::vector<double> y(n);
  if (n == 1) { y[0] = 0; return y; }
  double step = 1.0 / (double)(n - 1);
  for (size_t i = 0; i < n; i++) y[i] = (double)i * step;
  y[n - 1] = 1.0;
  return y;
}

// np.interp(x, xp, fp) for one scalar (clamped ends)
inline double interp1(double x, const std::vector<double>& xp, const std::vector<double>& fp) {
  size_t n = xp.size();
  if (x > xp[n - 1]) return fp[n - 1];
  if (x < xp[0]) return fp[0];
  // j: largest index with xp[j] <= x
  size_t j = (size_t)(std::upper_bound(xp.begin(), xp.end(), x) - xp.begin()) - 1;
  if (j == n - 1) return fp[j];
  if (xp[j] == x) return fp[j];
  double slope = (fp[j + 1] - fp[j]) / (xp[j + 1] - xp[j]);
  double r = slope * (x - xp[j]) + fp[j];
  if (std::isnan(r)) {
    r = slope * (x - xp[j + 1]) + fp[j + 1];
    if (std::isnan(r) && fp[j] == fp[j + 1]) r = fp[j];
  }
  return r;
}

// ---- Json helpers (Python dict.get / float() / truthiness)
inline bool has(const Json& o, const char* k) { const Json* p = o.find(k); return p && !p->isNull(); }
inline double getnum(const Json& o, const char* k, double d) {
  const Json* p = o.find(k);
  if (!p || p->isNull()) return d;
  if (p->type == Json::Bool) return p->b ? 1.0 : 0.0;
  return p->n;
}
inline bool truthy(const Json& j) {
  switch (j.type) {
    case Json::Null: return false;
    case Json::Bool: return j.b;
    case Json::Num: return j.n != 0;
    case Json::Str: return !j.s.empty();
    case Json::Arr: return !j.a.empty();
    default: return !j.o.empty();
  }
}
inline bool getbool(const Json& o, const char* k, bool d) { const Json* p = o.find(k); return (p && !p->isNull()) ? truthy(*p) : d; }
// spec.get(k, default) with the default given as JSON text
inline Json getj(const Json& o, const char* k, const char* defJson) {
  const Json* p = o.find(k);
  if (p && !p->isNull()) return *p;
  return Json::parse(defJson);
}
inline Json* mget(Json& o, const char* k) {
  for (auto& kv : o.o) if (kv.first == k) return &kv.second;
  return nullptr;
}
inline void jerase(Json& o, const char* k) {
  for (size_t i = 0; i < o.o.size(); i++) if (o.o[i].first == k) { o.o.erase(o.o.begin() + i); return; }
}

}  // namespace treekit
}  // namespace geo
