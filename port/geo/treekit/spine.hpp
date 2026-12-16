// treekit/spine.hpp — tools/treekit/spine.py: growing a spine under forces, with a parallel-transported frame
#pragma once
#include "curves.hpp"

namespace geo {
namespace treekit {

constexpr V3 UP{0.0, 0.0, 1.0};  // spine.py:24

inline V3 normalize(V3 v) {  // spine.py:27
  double n = norm(v);
  return n > 1e-9 ? v / n : v;
}
inline V3 any_perpendicular(V3 d) {  // spine.py:32
  V3 a = std::fabs(d.z) < 0.9 ? UP : V3{1.0, 0.0, 0.0};
  return normalize(cross(d, a));
}
inline V3 rotate(V3 v, V3 axis, double angle) {  // spine.py:37 Rodrigues
  double c = std::cos(angle), s = std::sin(angle);
  return v * c + cross(axis, v) * s + axis * dot(axis, v) * (1 - c);
}

struct Spine {  // spine.py:43
  std::vector<V3> points, tangents, normals;
  std::vector<double> radii;
  double length = 0;

  std::vector<double> arc() const {  // spine.py:52 cumulative arc length, 0 at the base
    std::vector<double> a(points.size(), 0.0);
    for (size_t i = 1; i < points.size(); i++) a[i] = a[i - 1] + norm(points[i] - points[i - 1]);
    return a;
  }
  struct At { V3 p, tg, nm; double r; };
  At at(double t) const {  // spine.py:57
    std::vector<double> ar = arc();
    double s = clip(t, 0.0, 1.0) * ar.back();
    int64_t i = (int64_t)(std::upper_bound(ar.begin(), ar.end(), s) - ar.begin()) - 1;
    i = std::max<int64_t>(0, std::min<int64_t>(i, (int64_t)ar.size() - 2));
    double seg = ar[i + 1] - ar[i];
    double f = seg <= 1e-9 ? 0.0 : (s - ar[i]) / seg;
    V3 p = points[i] * (1 - f) + points[i + 1] * f;
    V3 tg = normalize(tangents[i] * (1 - f) + tangents[i + 1] * f);
    V3 nm = normals[i] * (1 - f) + normals[i + 1] * f;
    nm = normalize(nm - tg * dot(nm, tg));
    double r = radii[i] * (1 - f) + radii[i + 1] * f;
    return {p, tg, nm, r};
  }
  Spine truncated(double t) const {  // spine.py:69 first fraction t, cut exactly at t
    if (t >= 1.0) return *this;
    std::vector<double> ar = arc();
    double s = t * ar.back();
    size_t i = (size_t)(std::upper_bound(ar.begin(), ar.end(), s) - ar.begin());
    At a = at(t);
    Spine o;
    o.points.assign(points.begin(), points.begin() + i); o.points.push_back(a.p);
    o.tangents.assign(tangents.begin(), tangents.begin() + i); o.tangents.push_back(a.tg);
    o.normals.assign(normals.begin(), normals.begin() + i); o.normals.push_back(a.nm);
    o.radii.assign(radii.begin(), radii.begin() + i); o.radii.push_back(a.r);
    if (o.points.size() < 2) return *this;
    std::vector<double> d;
    for (size_t k = 1; k < o.points.size(); k++) d.push_back(norm(o.points[k] - o.points[k - 1]));
    o.length = np_sum(d);
    return o;
  }
};

// spine.py:89. taper(t) and tropism(t) are Curves.
inline Spine grow(V3 start, V3 direction, double length, int segments, double radius0, double radius1, const Curve& taper,
                  const Curve& tropism, double wander, double gnarl, double return_force, Generator& rng) {
  V3 d0 = normalize(direction);
  V3 d = d0;
  V3 p = start;
  double step = length / (double)std::max(segments, 1);
  std::vector<V3> pts{p}, tgs{d};
  double twist = rng.uniform(0, 2 * PI);
  V3 kick{0, 0, 0};
  for (int i = 0; i < segments; i++) {
    double t = ((double)i + 0.5) / (double)segments;
    V3 force{0, 0, 0};
    double tr = tropism(t);
    force = force + UP * tr;
    force = force + (d0 - d) * return_force;
    twist += gnarl * step + rng.normal(0, 1.1);
    V3 perp = any_perpendicular(d);
    V3 axis = rotate(perp, d, twist);
    kick = kick * 0.55 + axis * rng.normal(0, 1.0) * wander;
    force = force + kick;
    d = normalize(d + force * step);
    p = p + d * step;
    pts.push_back(p);
    tgs.push_back(d);
  }
  Spine sp;
  sp.points = pts;
  sp.tangents = tgs;
  V3 n = any_perpendicular(tgs[0]);  // seed_normal is never passed by treekit callers
  n = normalize(n - tgs[0] * dot(n, tgs[0]));
  if (norm(n) < 1e-6) n = any_perpendicular(tgs[0]);
  sp.normals.push_back(n);
  for (size_t i = 1; i < tgs.size(); i++) {
    V3 a = tgs[i - 1], b = tgs[i];
    V3 axis = cross(a, b);
    double s = norm(axis), c = dot(a, b);
    if (s > 1e-8) n = rotate(n, axis / s, std::atan2(s, c));
    n = normalize(n - b * dot(n, b));
    sp.normals.push_back(n);
  }
  std::vector<double> ts = linspace01(pts.size());
  for (double tt : ts) sp.radii.push_back(radius0 * taper(tt));
  for (auto& r : sp.radii) r = std::max(r, radius1);
  sp.radii.back() = std::min(sp.radii.back(), radius1);
  sp.length = length;
  return sp;
}

}  // namespace treekit
}  // namespace geo
