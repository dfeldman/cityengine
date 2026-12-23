// moto_mesh.hpp -- turned, bent and swept shapes with one material a vertex, for moto.hpp and cable_car.hpp. Drawn by shaders/moto.gdshader.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>
#include "tune.hpp"

namespace geo {
namespace moto {

enum Mat : uint8_t { RUBBER = 0, LEATHER = 1, CAST = 2, CHROME = 3, PAINT = 4, HEADLAMP = 5, TAILLAMP = 6, AMBER = 7, BLACK = 8, PLATE = 9 };
struct P3 { double x = 0, y = 0, z = 0; };
inline P3 operator+(P3 a, P3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline P3 operator-(P3 a, P3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline P3 operator*(P3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
inline P3 cross(P3 a, P3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline double dot(P3 a, P3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline P3 unit(P3 a) { const double l = std::sqrt(dot(a, a)); return l > 1e-9 ? a * (1 / l) : P3{0, 1, 0}; }

struct Mesh {
  struct V { float p[3], n[3], axle[2]; uint8_t mat; };   // axle: the wheel's own y and z where the vertex turns with it, else 0
  std::vector<V> v; std::vector<uint32_t> i;
  int fine = 2;                                            // 2 near, 1 further off: fewer sides, no spokes, no fins
  double ay = 0, az = 0;                                   // the axle what is laid now turns about
  int sides(int n) const { return fine > 1 ? n : std::max(5, n / 2); }
  /** a sheet of rows x cols points, smooth all over; shut: the last column joins the first */
  void sheet(const std::vector<P3>& g, int rows, int cols, bool shut, Mat m) {
    const uint32_t b = (uint32_t)v.size(); const auto at = [&](int r, int c) { r = std::clamp(r, 0, rows - 1); c = shut ? (c + cols) % cols : std::clamp(c, 0, cols - 1); return g[(size_t)(r * cols + c)]; };
    for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) {
      P3 du = at(r, c + 1) - at(r, c - 1), dv = at(r + 1, c) - at(r - 1, c); P3 n = cross(du, dv);
      if (dot(n, n) < 1e-16) { const int q = r == 0 ? 1 : r == rows - 1 ? rows - 2 : r; n = cross(at(q, c + 1) - at(q, c - 1), at(q + 1, c) - at(q - 1, c)); if (dot(n, n) < 1e-16) n = dv; }   // (the tip of a closed end)
      n = unit(n); const P3 p = at(r, c); v.push_back({{(float)p.x, (float)p.y, (float)p.z}, {(float)n.x, (float)n.y, (float)n.z}, {(float)ay, (float)az}, (uint8_t)m});
    }
    for (int r = 0; r + 1 < rows; r++) for (int c = 0; c < (shut ? cols : cols - 1); c++) { const uint32_t a = b + (uint32_t)(r * cols + c), d = b + (uint32_t)(r * cols + (c + 1) % cols); i.insert(i.end(), {a, d, a + (uint32_t)cols, d, d + (uint32_t)cols, a + (uint32_t)cols}); }
  }
  /** turned about the axis d through o: profile points are (along the axis, radius). Hard: a corner at every point */
  void lathe(P3 o, P3 d, const std::vector<std::pair<double, double>>& prof, int seg, Mat m, bool hard = false) {
    seg = sides(seg); d = unit(d); const P3 a = unit(std::fabs(d.x) > .8 ? cross(d, {0, 1, 0}) : cross(d, {1, 0, 0})), b = cross(d, a);
    const auto ring = [&](std::vector<P3>& g, std::pair<double, double> q) { for (int s = 0; s < seg; s++) { const double t = 2 * M_PI * s / seg; g.push_back(o + d * q.first + (a * std::cos(t) + b * std::sin(t)) * std::max(q.second, 1e-4)); } };
    if (!hard) { std::vector<P3> g; for (auto& q : prof) ring(g, q); sheet(g, (int)prof.size(), seg, true, m); } else for (size_t k = 0; k + 1 < prof.size(); k++) { std::vector<P3> g; ring(g, prof[k]); ring(g, prof[k + 1]); sheet(g, 2, seg, true, m); }
  }
  void disc(P3 o, P3 d, double r, double h, int seg, Mat m, double round = 0.2) { const double e = std::min(r, h) * round; lathe(o, d, {{0, 0}, {0, r - e}, {e, r}, {h - e, r}, {h, r - e}, {h, 0}}, seg, m, round < 0.3); }
  void ball(P3 o, double r, Mat m, int seg = 10, P3 stretch = {1, 1, 1}) { seg = sides(seg); std::vector<P3> g; const int rows = seg / 2 + 1; for (int k = 0; k < rows; k++) { const double t = M_PI * k / (rows - 1); for (int s = 0; s < seg; s++) { const double u = 2 * M_PI * s / seg; g.push_back(o + P3{std::sin(t) * std::cos(u) * stretch.x, std::cos(t) * stretch.y, std::sin(t) * std::sin(u) * stretch.z} * r); } } sheet(g, rows, seg, true, m); }
  static std::vector<P3> curve(const std::vector<P3>& k, int per) {   // a smooth line through the points
    std::vector<P3> o; for (size_t s = 0; s + 1 < k.size(); s++) { const P3 a = k[s ? s - 1 : 0], b = k[s], c = k[s + 1], d = k[std::min(s + 2, k.size() - 1)]; for (int j = 0; j < per; j++) { const double t = (double)j / per; o.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * (t * t) + (b * 3 - a - c * 3 + d) * (t * t * t)) * .5); } } o.push_back(k.back()); return o;
  }
  /** a pipe: r(t) its radius from 0 to 1 along it; ends shut */
  void pipe(const std::vector<P3>& path, const std::function<double(double)>& r, int seg, Mat m) {
    seg = sides(seg); const int n = (int)path.size(); std::vector<P3> g; P3 up{0, 1, 0}; const P3 d0 = unit(path[1] - path[0]); if (std::fabs(d0.y) > .9) up = {1, 0, 0}; P3 a = unit(cross(up, d0));
    const auto ring = [&](P3 o, P3 A, P3 B, double q) { for (int s = 0; s < seg; s++) { const double t = 2 * M_PI * s / seg; g.push_back(o + (A * std::cos(t) + B * std::sin(t)) * q); } };
    for (int k = 0; k < n; k++) { const P3 d = unit(path[(size_t)std::min(k + 1, n - 1)] - path[(size_t)std::max(k - 1, 0)]); a = unit(a - d * dot(a, d)); const P3 b = cross(d, a); const double q = r((double)k / (n - 1)); if (!k) ring(path[0], a, b, 1e-4); ring(path[(size_t)k], a, b, q); if (k == n - 1) ring(path[(size_t)k], a, b, 1e-4); }
    sheet(g, n + 2, seg, true, m);
  }
  void pipe(const std::vector<P3>& path, double r, int seg, Mat m) { pipe(path, [r](double) { return r; }, seg, m); }
  void rod(P3 a, P3 b, double r, int seg, Mat m) { pipe({a, b}, r, seg, m); }
  /** a body along z: at each station its middle's height, half width, half height and how square it is (2 round, 6 a soft box) */
  struct Station { double z, y, w, h, sq = 2.4, x = 0; };
  void body(const std::vector<Station>& st, int seg, Mat m) {
    seg = sides(seg); std::vector<P3> g; const auto ring = [&](const Station& q, double k) { for (int s = 0; s < seg; s++) { const double t = 2 * M_PI * s / seg, c = std::cos(t), e = std::sin(t); const double pw = 2 / q.sq; g.push_back({q.x + q.w * k * std::copysign(std::pow(std::fabs(c), pw), c), q.y + q.h * k * std::copysign(std::pow(std::fabs(e), pw), e), q.z}); } };
    std::vector<Station> f; for (size_t s = 0; s + 1 < st.size(); s++) for (int j = 0; j < (fine > 1 ? 3 : 1); j++) { const double t = (double)j / (fine > 1 ? 3 : 1), u = t * t * (3 - 2 * t); const Station &a = st[s], &b = st[s + 1]; f.push_back({a.z + (b.z - a.z) * t, a.y + (b.y - a.y) * u, a.w + (b.w - a.w) * u, a.h + (b.h - a.h) * u, a.sq + (b.sq - a.sq) * t, a.x + (b.x - a.x) * u}); } f.push_back(st.back());
    ring(f.front(), 1e-3); ring(f.front(), .82); for (auto& q : f) ring(q, 1); ring(f.back(), .82); ring(f.back(), 1e-3); sheet(g, (int)f.size() + 4, seg, true, m);
  }
  /** a mudguard: round the axle from angle a0 to a1 (0 ahead, up +), a shell with its edges turned down */
  void guard(double cy, double cz, double R, double hw, double drop, double a0, double a1, Mat m) {
    const int n = sides(18), c = 9; std::vector<P3> g; for (int k = 0; k <= n; k++) { const double t = (double)k / n, a = a0 + (a1 - a0) * t, end = std::min(1.0, std::min(t, 1 - t) * 9 + .55); for (int s = 0; s < c; s++) { const double u = -1 + 2.0 * s / (c - 1), r = R - drop * std::pow(std::fabs(u), 3.2); g.push_back({hw * std::sin(u * M_PI / 2) * end, cy + std::sin(a) * r, cz + std::cos(a) * r}); } } sheet(g, n + 1, c, false, m);
  }
  void wheel(double y, double z, double R, double tyre, double halfW, bool spokes, double disc_, int nDiscs) {
    ay = y; az = z; const P3 o{0, y, z}, X{1, 0, 0}; std::vector<std::pair<double, double>> t; const int n = sides(12); const double rim = R - tyre;
    for (int k = 0; k <= n; k++) { const double a = M_PI * (-.12 + 1.24 * k / n); t.push_back({-halfW * std::cos(a), rim + (R - rim) * (std::sin(a) * .8 + .2 * (std::sin(a) > 0 ? std::sqrt(std::sin(a)) : 0))}); } lathe(o, X, t, 40, RUBBER);
    const double w = halfW * .72; lathe(o, X, {{-w, rim + .012}, {-w - .004, rim}, {-w * .8, rim - .012}, {-w * .35, rim - .026}, {w * .35, rim - .026}, {w * .8, rim - .012}, {w + .004, rim}, {w, rim + .012}}, 40, CHROME);
    lathe(o, X, {{-.055, 0}, {-.055, .03}, {-.05, .05}, {-.03, .05}, {-.026, .03}, {.026, .03}, {.03, .05}, {.05, .05}, {.055, .03}, {.055, 0}}, 16, CAST, true); lathe(o, X, {{-.09, 0}, {-.09, .012}, {.09, .012}, {.09, 0}}, 8, CHROME, true);
    if (spokes && fine > 1) for (int k = 0; k < 36; k++) { const double a = 2 * M_PI * k / 36, sg = k % 2 ? 1 : -1, cr = (k / 2 % 2 ? 1 : -1) * .42; rod(o + P3{sg * .04, std::sin(a + cr) * .048, std::cos(a + cr) * .048}, o + P3{sg * w * .2, std::sin(a) * (rim - .024), std::cos(a) * (rim - .024)}, .0022, 5, CHROME); }
    else for (int k = 0; k < (fine > 1 ? 9 : 5); k++) { const double a = 2 * M_PI * k / (fine > 1 ? 9 : 5); rod(o + P3{0, std::sin(a) * .04, std::cos(a) * .04}, o + P3{0, std::sin(a) * (rim - .02), std::cos(a) * (rim - .02)}, fine > 1 ? .013 : .007, 6, CAST); }
    for (int s = 0; s < nDiscs; s++) { const double x = (s ? -1 : 1) * .066; lathe(o + P3{x, 0, 0}, X, {{-.0025, disc_ * .62}, {-.0025, disc_}, {.0025, disc_}, {.0025, disc_ * .62}, {-.0025, disc_ * .62}}, 32, CHROME, true); lathe(o + P3{x, 0, 0}, X, {{-.004, .04}, {-.004, disc_ * .64}, {.004, disc_ * .64}, {.004, .04}}, 12, BLACK, true); }
    ay = az = 0;
  }
  /** a finned barrel along d */
  void barrel(P3 o, P3 d, double len, double r, int fins, Mat m) {
    d = unit(d); lathe(o, d, {{0, 0}, {0, r * .78}, {len, r * .78}, {len, 0}}, 14, BLACK, true); if (fine < 2) { lathe(o, d, {{0, r * .7}, {len * .1, r}, {len * .95, r}, {len, r * .7}}, 12, m); return; }
    for (int k = 0; k < fins; k++) { const double t = len * (k + .5) / fins, h = len / fins * .22; lathe(o + d * t, d, {{-h, r * .75}, {-h * .5, r}, {h * .5, r}, {h, r * .75}}, 18, m, true); }
  }
};

}  // namespace moto
}  // namespace geo
