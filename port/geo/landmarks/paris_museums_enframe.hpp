// landmarks/paris/museums/enframe.ts — a builder's own EAST/NORTH/HEIGHT frame registered onto the footprint the loader hands it, COMPLETE:
// mix, tone, hash, hull, registerRing (hull area moments), registerRingEN, ccwEN, arc, offsetPath and the `tools` (poly, mottled, cap, wall,
// prism, beam, band). Line-by-line; `// enframe.ts:N`. Names live in geo::enframe; the TS `P2` ([e, n] pair) is `EN` here because geo::P2 is the
// {x, z} point. `tools()` is a class whose members are the TS closures; the heights `lo`/`hi` may be a number or a function (e, n) -> h (Hgt).
// `prism`'s `top` is three-valued in the TS (omitted = the side colour, null = no top, a colour): omitted is the overload without `top`, null is
// std::nullopt.
#pragma once
#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <type_traits>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace enframe {

constexpr double FIXED_TAG = 0;  // enframe.ts:19 `const FIXED = 0`

using EN = std::array<double, 2>;  // enframe.ts:22 P2 = [number, number] (east, north)

// enframe.ts:24
inline Rgb mix(const Rgb& a, const Rgb& b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; }
// enframe.ts:25
inline Rgb tone(const Rgb& c, double f) { return {c[0] * f, c[1] * f, c[2] * f}; }
// enframe.ts:27 a deterministic jitter in [0, 1) from a cell's position
inline double hash(double a, double b) {
  const double s = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return s - std::floor(s);
}

// enframe.ts:32
struct Frame {
  std::function<V3(double, double, double)> p;  // (east, north, height) -> the builder's local (x, y, z)
  std::function<V3(const V3&)> n;               // a direction in east/north/height -> local
  std::function<P2(double, double)> xz;         // (east, north) -> local (x, z)
  double y0 = 0;                                // the ground level everything stands on, local y
};

// enframe.ts:44 the convex hull, anticlockwise (Andrew's monotone chain)
inline std::vector<EN> hull(const std::vector<EN>& pts) {
  std::vector<EN> s = pts;
  std::stable_sort(s.begin(), s.end(), [](const EN& a, const EN& b) {
    double c = a[0] - b[0];
    if (c == 0 || std::isnan(c)) c = a[1] - b[1];  // a[0] - b[0] || a[1] - b[1]
    return c < 0;
  });
  if (s.size() < 3) return s;
  auto cross = [](const EN& o, const EN& a, const EN& b) { return (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0]); };
  std::vector<EN> lower;
  for (const EN& p : s) {
    while (lower.size() >= 2 && cross(lower[lower.size() - 2], lower[lower.size() - 1], p) <= 0) lower.pop_back();
    lower.push_back(p);
  }
  std::vector<EN> upper;
  for (int i = (int)s.size() - 1; i >= 0; i--) {
    const EN& p = s[i];
    while (upper.size() >= 2 && cross(upper[upper.size() - 2], upper[upper.size() - 1], p) <= 0) upper.pop_back();
    upper.push_back(p);
  }
  std::vector<EN> out(lower.begin(), lower.end() - 1);
  out.insert(out.end(), upper.begin(), upper.end() - 1);
  return out;
}

// enframe.ts:56 a polygon's area centroid and the bearing (from the first axis) of its principal axis
struct Moments { EN c; double theta; };
inline Moments moments(const std::vector<EN>& r) {
  double A = 0, cx = 0, cy = 0, xx = 0, yy = 0, xy = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const double x0 = r[i][0], y0 = r[i][1], x1 = r[(i + 1) % r.size()][0], y1 = r[(i + 1) % r.size()][1];
    const double k = x0 * y1 - x1 * y0;
    A += k; cx += (x0 + x1) * k; cy += (y0 + y1) * k;
    xx += (x0 * x0 + x0 * x1 + x1 * x1) * k;
    yy += (y0 * y0 + y0 * y1 + y1 * y1) * k;
    xy += (x0 * y1 + 2 * x0 * y0 + 2 * x1 * y1 + x1 * y0) * k;
  }
  A /= 2;
  if (std::fabs(A) < 1e-6) return {{0, 0}, 0};
  cx /= 6 * A; cy /= 6 * A;
  const double vxx = xx / (12 * A) - cx * cx, vyy = yy / (12 * A) - cy * cy, vxy = xy / (24 * A) - cx * cy;
  return {{cx, cy}, 0.5 * jsAtan2(2 * vxy, vxx - vyy)};
}

// enframe.ts:77 The frame for a builder whose outline is `ring` (east/north metres of its own origin) on the footprint the loader fitted. Without a ring
// (tests, a bare `?model=`) east is local +x and north local +z.
inline Frame registerRing(const std::vector<EN>& ring, const Fit& fit) {
  // x = a e + b n + c; z = d e + f n + g
  std::array<double, 6> M = {1, 0, 0, 0, 1, 0};
  const std::optional<Ring>& given = fit.ring;
  if (given && given->size() >= 3) {
    std::vector<EN> gp;
    for (const P2& q : *given) gp.push_back({q.x, q.z});
    const std::vector<EN> G = hull(gp);
    const Moments mg = moments(G);
    double best = INFINITY;
    for (double mirror : {1.0, -1.0}) {
      std::vector<EN> rm;
      for (const EN& en : ring) rm.push_back({en[0], mirror * en[1]});
      const std::vector<EN> R = hull(rm);
      const Moments mr = moments(R);
      for (double k : {0.0, M_PI}) {
        const double phi = mg.theta - mr.theta + k;
        const double c = jsCos(phi), s = jsSin(phi);
        auto map = [&](const EN& en) -> EN {
          return {c * (en[0] - mr.c[0]) - s * (en[1] - mr.c[1]) + mg.c[0], s * (en[0] - mr.c[0]) + c * (en[1] - mr.c[1]) + mg.c[1]};
        };
        std::vector<EN> T;
        for (const EN& p : R) T.push_back(map(p));
        double err = 0;
        auto near = [](const EN& p, const std::vector<EN>& set) -> double {
          double d = INFINITY;
          for (const EN& q : set) d = jsMin(d, (p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]));  // (x) ** 2
          return d;
        };
        for (const EN& p : T) err += near(p, G);
        for (const EN& p : G) err += near(p, T);
        if (err < best) {
          best = err;
          // the map applied to (e, mirror*n) - mr.c, then rotated, then + mg.c
          M = {c, -s * mirror, -c * mr.c[0] + s * mr.c[1] + mg.c[0], s, c * mirror, -s * mr.c[0] - c * mr.c[1] + mg.c[1]};
        }
      }
    }
  }
  const double a = M[0], b = M[1], c = M[2], d = M[3], f = M[4], g = M[5];
  const double y0 = fit.grade.value_or(0.5);
  Frame F;
  F.p = [=](double e, double n, double h) -> V3 { return {a * e + b * n + c, y0 + h, d * e + f * n + g}; };
  F.n = [=](const V3& v) -> V3 { return {a * v[0] + b * v[1], v[2], d * v[0] + f * v[1]}; };
  F.xz = [=](double e, double n) -> P2 { return {a * e + b * n + c, d * e + f * n + g}; };
  F.y0 = y0;
  return F;
}

// enframe.ts:121 registerRing for a footprint too ROUND for its principal axis to mean anything: where the loader gives `fit.toLocal`, east and north are
// taken from it outright and only the area centroids are matched; elsewhere it is registerRing.
inline Frame registerRingEN(const std::vector<EN>& ring, const Fit& fit) {
  const Frame base = registerRing(ring, fit);
  if (!fit.toLocal) return base;
  const P2 o = fit.toLocal(0, 0), ex = fit.toLocal(1, 0), nz = fit.toLocal(0, 1);
  const double a = ex.x - o.x, d = ex.z - o.z, b = nz.x - o.x, f = nz.z - o.z;
  // no footprint (the OSM way was not baked, so the entry is placed at its lat/lon and turned by `front`): the ring's own origin is that lat/lon,
  // the model's origin, and only the turn needs undoing
  if (!fit.ring || fit.ring->size() < 3) {
    const double y0 = base.y0;
    Frame F;
    F.p = [=](double e, double n, double h) -> V3 { return {a * e + b * n, y0 + h, d * e + f * n}; };
    F.n = [=](const V3& v) -> V3 { return {a * v[0] + b * v[1], v[2], d * v[0] + f * v[1]}; };
    F.xz = [=](double e, double n) -> P2 { return {a * e + b * n, d * e + f * n}; };
    F.y0 = y0;
    return F;
  }
  auto centroid = [](const std::vector<EN>& pts) -> EN {
    double A = 0, cx = 0, cy = 0;
    for (size_t i = 0; i < pts.size(); i++) {
      const double x0 = pts[i][0], y0 = pts[i][1], x1 = pts[(i + 1) % pts.size()][0], y1 = pts[(i + 1) % pts.size()][1], k = x0 * y1 - x1 * y0;
      A += k; cx += (x0 + x1) * k; cy += (y0 + y1) * k;
    }
    return {cx / (3 * A), cy / (3 * A)};
  };
  std::vector<EN> gp;
  for (const P2& q : *fit.ring) gp.push_back({q.x, q.z});
  const EN rc = centroid(ring), gc = centroid(gp);
  const double re = rc[0], rn = rc[1], gx = gc[0], gz = gc[1];
  const double c = gx - (a * re + b * rn), g = gz - (d * re + f * rn), y0 = base.y0;
  Frame F;
  F.p = [=](double e, double n, double h) -> V3 { return {a * e + b * n + c, y0 + h, d * e + f * n + g}; };
  F.n = [=](const V3& v) -> V3 { return {a * v[0] + b * v[1], v[2], d * v[0] + f * v[1]}; };
  F.xz = [=](double e, double n) -> P2 { return {a * e + b * n + c, d * e + f * n + g}; };
  F.y0 = y0;
  return F;
}

// enframe.ts:151 anticlockwise in east/north (east x north = up); `reversed` says which of the two arrays came back (the TS's `ring[0] === outer[0]`)
inline std::vector<EN> ccwEN(const std::vector<EN>& r, bool* reversed = nullptr) {
  double A = 0;
  for (size_t i = 0; i < r.size(); i++) { const EN& p = r[i]; const EN& q = r[(i + 1) % r.size()]; A += p[0] * q[1] - q[0] * p[1]; }
  if (reversed) *reversed = A < 0;
  if (A < 0) return std::vector<EN>(r.rbegin(), r.rend());
  return r;
}

// enframe.ts:158 points along an arc about `c`, radius `r`, from bearing `b0` to `b1` (degrees clockwise from north), `n` steps
inline std::vector<EN> arc(const EN& c, double r, double b0, double b1, double n) {
  std::vector<EN> out;
  for (double i = 0; i <= n; i++) {
    const double b = ((b0 + ((b1 - b0) * i) / n) * M_PI) / 180;
    out.push_back({c[0] + r * jsSin(b), c[1] + r * jsCos(b)});
  }
  return out;
}

// enframe.ts:168 a polyline moved `d` metres to the LEFT of its direction of travel (mitred at the joints)
inline std::vector<EN> offsetPath(const std::vector<EN>& path, double d) {
  std::vector<EN> out;
  const int len = (int)path.size();
  auto dir = [&](int i) -> EN {
    const EN& a = path[std::max(0, i)];
    const EN& b = path[std::min(len - 1, i + 1)];
    const double l = jsOr1(jsHypot({b[0] - a[0], b[1] - a[1]}));
    return {(b[0] - a[0]) / l, (b[1] - a[1]) / l};
  };
  for (int i = 0; i < len; i++) {
    const EN d0 = dir(i - 1), d1 = dir(i);
    const EN t = i == 0 ? d1 : i == len - 1 ? d0 : EN{d0[0] + d1[0], d0[1] + d1[1]};
    const double l = jsOr1(jsHypot({t[0], t[1]}));
    const EN left = {-t[1] / l, t[0] / l};
    const double cosHalf = jsMax(0.5, (d0[0] * t[0] + d0[1] * t[1]) / l);
    out.push_back({path[i][0] + (left[0] * d) / cosHalf, path[i][1] + (left[1] * d) / cosHalf});
  }
  return out;
}

// enframe.ts:186 a height that is a number or a function of (east, north)
struct Hgt {
  bool isFn = false;
  double v = 0;
  std::function<double(double, double)> f;
  Hgt(double n) : v(n) {}
  template <class Fn, class = std::enable_if_t<!std::is_arithmetic<std::decay_t<Fn>>::value && !std::is_same<std::decay_t<Fn>, Hgt>::value>>
  Hgt(Fn fn) : isFn(true), f(std::move(fn)) {}
  double operator()(double e, double n) const { return isFn ? f(e, n) : v; }
};

// enframe.ts:186 Tools / :209 tools(out, F): the drawing primitives in the frame
class Tools {
 public:
  Tools(MeshBuilder& out, const Frame& F) : out_(out), F_(F) {}

  // enframe.ts:211 a planar polygon as a fan (convex), facing the way `hint` points
  void poly(const std::vector<V3>& pts, const Rgb& colour, const V3& hint) {
    if (pts.size() < 3) return;
    double nx = 0, ny = 0, nz = 0;
    for (size_t i = 0; i < pts.size(); i++) {
      const V3& p = pts[i];
      const V3& q = pts[(i + 1) % pts.size()];
      nx += (p[1] - q[1]) * (p[2] + q[2]); ny += (p[2] - q[2]) * (p[0] + q[0]); nz += (p[0] - q[0]) * (p[1] + q[1]);
    }
    const double l = jsHypot({nx, ny, nz});
    if (l < 1e-6) return;
    nx /= l; ny /= l; nz /= l;
    if (nx * hint[0] + ny * hint[1] + nz * hint[2] < 0) { nx = -nx; ny = -ny; nz = -nz; }
    const V3 n = F_.n({nx, ny, nz});
    // a quad is one quad (two triangles); anything else a fan of triangles, each a quad with a doubled corner
    if (pts.size() == 4) { out_.quad({{P(pts[0]), P(pts[1]), P(pts[2]), P(pts[3])}}, n, UVQ, colour, FIXED_TAG); return; }
    for (size_t i = 1; i + 1 < pts.size(); i++) out_.quad({{P(pts[0]), P(pts[i]), P(pts[i + 1]), P(pts[i + 1])}}, n, UVQ, colour, FIXED_TAG);
  }

  // enframe.ts:229 a quad split into cells of about `cell` metres, each its own tone: a panelled wall
  void mottled(const std::array<V3, 4>& q, const Rgb& colour, const V3& hint, double cell = 3, double spread = 0.035) {
    const V3 &p00 = q[0], &p10 = q[1], &p11 = q[2], &p01 = q[3];
    auto lerp = [](const V3& a, const V3& b, double t) -> V3 { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; };
    auto at = [&](double u, double v) -> V3 { return lerp(lerp(p00, p10, u), lerp(p01, p11, u), v); };
    const double nu = jsMax(1, jsRound(jsHypot({p10[0] - p00[0], p10[1] - p00[1], p10[2] - p00[2]}) / cell));
    const double nv = jsMax(1, jsRound(jsHypot({p01[0] - p00[0], p01[1] - p00[1], p01[2] - p00[2]}) / cell));
    for (double i = 0; i < nu; i++) {
      for (double j = 0; j < nv; j++) {
        const double t = 1 + (hash(p00[0] + i * 3.1 + p00[1] * 0.7, p00[2] + j * 1.7 + p00[0] * 0.3) - 0.5) * 2 * spread;
        poly({at(i / nu, j / nv), at((i + 1) / nu, j / nv), at((i + 1) / nu, (j + 1) / nv), at(i / nu, (j + 1) / nv)}, tone(colour, t), hint);
      }
    }
  }

  // enframe.ts:242 a flat polygon at `h` facing up, any plan (earcut)
  void cap(const std::vector<EN>& ring, double h, const Rgb& colour) {
    Ring r;
    for (const EN& en : ring) r.push_back(F_.xz(en[0], en[1]));
    capPolygon(out_, r, F_.y0 + h, colour, FIXED_TAG);
  }

  // enframe.ts:245 one wall from `a` to `b` between heights, facing out of an anticlockwise ring
  void wall(const EN& a, const EN& b, const Hgt& lo, const Hgt& hi, const Rgb& colour, double mottle = 0, double spread = 0.035) {
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (l < 0.05) return;
    // outward of an anticlockwise ring is to the right of travel
    const V3 hint = {(b[1] - a[1]) / l, -(b[0] - a[0]) / l, 0};
    const std::array<V3, 4> q = {{{a[0], a[1], lo(a[0], a[1])}, {b[0], b[1], lo(b[0], b[1])}, {b[0], b[1], hi(b[0], b[1])}, {a[0], a[1], hi(a[0], a[1])}}};
    if (mottle != 0 && !std::isnan(mottle)) mottled(q, colour, hint, mottle, spread);
    else poly({q[0], q[1], q[2], q[3]}, colour, hint);
  }

  // enframe.ts:256 a prism over a plan: walls facing out (the ring is put anticlockwise), a flat top (`top`, any plan) or a sloped one (`hi` a function:
  // a fan, so convex plans only), and `mottle` the cell size of the walls' panelling. `top` omitted = the side colour.
  void prism(const std::vector<EN>& ring0, const Hgt& lo, const Hgt& hi, const Rgb& side) { prism(ring0, lo, hi, side, std::optional<Rgb>(side)); }
  void prism(const std::vector<EN>& ring0, const Hgt& lo, const Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0, double spread = 0.035) {
    const std::vector<EN> ring = ccwEN(ring0);
    for (size_t i = 0; i < ring.size(); i++) wall(ring[i], ring[(i + 1) % ring.size()], lo, hi, side, mottle, spread);
    if (!top) return;
    if (!hi.isFn) cap(ring, hi.v, *top);
    else {
      std::vector<V3> pts;
      for (const EN& en : ring) pts.push_back({en[0], en[1], hi(en[0], en[1])});
      poly(pts, *top, {0, 0, 1});
    }
  }

  // enframe.ts:263 a square tube between two points (`rv` defaults to `r`)
  void beam(const V3& a, const V3& b, double r, const Rgb& colour) { beam(a, b, r, colour, r); }
  void beam(const V3& a, const V3& b, double r, const Rgb& colour, double rv) {
    const V3 d = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    const double len = jsHypot({d[0], d[1], d[2]});
    if (len < 1e-3) return;
    const V3 dn = {d[0] / len, d[1] / len, d[2] / len};
    V3 u = {-dn[1], dn[0], 0};
    const double ul = jsHypot({u[0], u[1]});
    u = ul < 1e-3 ? V3{1, 0, 0} : V3{u[0] / ul, u[1] / ul, 0};
    const V3 v = {dn[1] * u[2] - dn[2] * u[1], dn[2] * u[0] - dn[0] * u[2], dn[0] * u[1] - dn[1] * u[0]};
    auto c = [&](const V3& p, double su, double sv) -> V3 {
      return {p[0] + u[0] * r * su + v[0] * rv * sv, p[1] + u[1] * r * su + v[1] * rv * sv, p[2] + u[2] * r * su + v[2] * rv * sv};
    };
    static const double S[4][4] = {{1, -1, 1, 1}, {1, 1, -1, 1}, {-1, 1, -1, -1}, {-1, -1, 1, -1}};
    for (const auto& s : S) {
      const double su0 = s[0], sv0 = s[1], su1 = s[2], sv1 = s[3];
      const V3 hint = {u[0] * (su0 + su1) + v[0] * (sv0 + sv1), u[1] * (su0 + su1) + v[1] * (sv0 + sv1), u[2] * (su0 + su1) + v[2] * (sv0 + sv1)};
      poly({c(a, su0, sv0), c(b, su0, sv0), c(b, su1, sv1), c(a, su1, sv1)}, colour, hint);
    }
    poly({c(a, -1, -1), c(a, 1, -1), c(a, 1, 1), c(a, -1, 1)}, colour, {-dn[0], -dn[1], -dn[2]});
    poly({c(b, -1, -1), c(b, 1, -1), c(b, 1, 1), c(b, -1, 1)}, colour, dn);
  }

  // enframe.ts:280 a terrace: the solid between an outer path and an inner one (both running the same way), from `lo` to `h`, its outer walls panelled and its
  // ends plain, and NO inner wall, since the next terrace up stands against it
  void band(const std::vector<EN>& outer, const std::vector<EN>& inner, const Hgt& lo, double h, const Rgb& side, const Rgb& top, double mottle = 0, double spread = 0.035) {
    std::vector<EN> both = outer;
    both.insert(both.end(), inner.rbegin(), inner.rend());
    bool reversed = false;
    const std::vector<EN> ring = ccwEN(both, &reversed);
    // the walls of the outer path, facing out of the anticlockwise ring, whichever way the paths were given
    const bool forward = !reversed;  // ring[0] === outer[0]
    const std::vector<EN> o = forward ? outer : std::vector<EN>(outer.rbegin(), outer.rend());
    for (size_t i = 0; i + 1 < o.size(); i++) wall(o[i], o[i + 1], lo, h, side, mottle, spread);
    const std::vector<EN> inn = forward ? std::vector<EN>(inner.rbegin(), inner.rend()) : inner;
    wall(o[o.size() - 1], inn[0], lo, h, side, mottle, spread);
    wall(inn[inn.size() - 1], o[0], lo, h, side, mottle, spread);
    cap(ring, h, top);
  }

 private:
  V3 P(const V3& e) const { return F_.p(e[0], e[1], e[2]); }
  MeshBuilder& out_;
  const Frame F_;
};

// enframe.ts:209
inline Tools tools(MeshBuilder& out, const Frame& F) { return Tools(out, F); }

}  // namespace enframe
}  // namespace geo
