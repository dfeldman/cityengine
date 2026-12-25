#pragma once
// quay_steps.hpp — PORT-ONLY, not Paris (24 December): the public stairs along the quay walls (geo/stairs.hpp, `quay`). They were the SF stairway kit's: cream treads, cheeks cut in steps 0.95 m over them and square newels, so
// that a row of white steps stood over the pavement where a stair goes down beside a street. Now: the quay wall's own stone; grey treads; at the side of the pavement a level parapet as the quay's (none where the quay wall itself
// runs there), at the open side a sloping one, elsewhere a low curb. A flight that ends in the air is not drawn. GP_OLDQUAYSTEPS=1: as before. Counted by tests/quay_steps.cpp.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>
#include "mesh_builder.hpp"
#include "tune.hpp"
namespace geo {
namespace quaysteps {
TUNE(double, RISE, 0.16);
TUNE(double, GUARD, 0.96);         // the parapet over the pavement beside the pit, and over the treads at the open side
TUNE(double, CURB, 0.12);          // where the ground beside lies level with the treads
TUNE(double, DEEP, 0.5);           // ground beside this much higher or lower: a pit's side, an open side
TUNE(double, THICK, 0.34); TUNE(double, COPE_H, 0.14); TUNE(double, COPE_OUT, 0.04);
TUNE(double, MEETS, 0.75);         // an end this near to ground or to a bridge's way in height leads there
TUNE(double, SLIM, 1.6); TUNE(double, JOIN, 4.5); TUNE(double, HEAD, 1.9);   // the pit's parapet runs on to the quay's, this far; not across the way in, where the treads lie less than HEAD under the pavement
TUNE(double, WALL_NEAR, 1.3);      // a quay wall within this of the flight's side is its guard
constexpr std::array<double, 3> STONE{0.72, 0.66, 0.56}, CAP{0.76, 0.7, 0.6}, TREADS{0.40, 0.39, 0.365}, RISERS{0.46, 0.44, 0.40}, TOPS{0.36, 0.34, 0.29};   // STONE, CAP, STONE_TOP of quays.hpp
inline bool on() { static const bool off = std::getenv("GP_OLDQUAYSTEPS") != nullptr; return !off; }
struct P3 { double x, z, y; };

/** does an end of the flight lead somewhere: ground (or `way`, a bridge's height there) at its height, straight on or to either side */
template <class H, class W> bool meets(H&& height, W&& way, const P3& e, double ox, double oz, double half) {
  for (double f : {0., .8, 1.8, 2.8}) for (double s : {0., -half - .7, half + .7}) if (std::fabs(height(e.x + ox * f - oz * s, e.z + oz * f + ox * s) - e.y) < MEETS) return true;
  return way(e.x, e.z, e.y);
}
template <class H, class W> bool leads(H&& height, W&& way, const std::vector<P3>& p, double half) {
  const auto dir = [](const P3& a, const P3& b, double& x, double& z) { const double l = std::max(.01, std::hypot(b.x - a.x, b.z - a.z)); x = (b.x - a.x) / l; z = (b.z - a.z) / l; };
  double ax, az, bx, bz; dir(p[1], p[0], ax, az); dir(p[p.size() - 2], p.back(), bx, bz);
  return meets(height, way, p.front(), ax, az, half) && meets(height, way, p.back(), bx, bz, half);
}

/** height(x, z): the ground; wall(x, z, pavement): a quay wall with a parapet, as high as the pavement, is within WALL_NEAR */
/** join(x, z, pavement): the nearest place of a quay's parapet within JOIN, y its top; false: none */
template <class H, class G, class J> void build(MeshBuilder& out, const std::vector<P3>& path, double width, H&& height, G&& wall, J&& join) {
  const double half = std::max(.7, width / 2); std::vector<double> cum{0}; for (size_t i = 1; i < path.size(); i++) cum.push_back(cum.back() + std::hypot(path[i].x - path[i - 1].x, path[i].z - path[i - 1].z));
  const double total = cum.back(), rise = path.back().y - path.front().y; if (total < 1) return; const int n = std::max(1, (int)std::lround(std::fabs(rise) / RISE)); const double r = std::fabs(rise) / n, lo = std::min(path.front().y, path.back().y);
  struct At { double x, z, dx, dz, y; };   // y: the line's own height
  const auto at = [&](double u) { size_t i = 1; while (i + 1 < cum.size() && cum[i] < u) i++; const P3 &a = path[i - 1], &b = path[i]; const double l = std::max(.01, cum[i] - cum[i - 1]), t = std::clamp((u - cum[i - 1]) / l, 0., 1.); return At{a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t, (b.x - a.x) / l, (b.z - a.z) / l, a.y + (b.y - a.y) * t}; };
  const auto level = [&](double y) { return lo + std::clamp(std::round((y - lo) / r), 0., (double)n) * r + .02; };
  const int m = std::max(2, (int)std::ceil(total / .08)); std::vector<double> cut{0}; double was = level(path.front().y); std::vector<double> ys{was};
  for (int i = 1; i <= m; i++) { const double y = level(at(total * i / m).y); if (std::fabs(y - was) > .01) { cut.push_back(total * (i - .5) / m); ys.push_back(y); was = y; } }
  cut.push_back(total); const std::array<V2, 4> uv = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}; const auto P = [](const At& a, double o, double h) -> V3 { return {a.x - a.dz * o, h, a.z + a.dx * o}; };
  for (size_t i = 0; i + 1 < cut.size(); i++) {
    const At a = at(cut[i]), b = at(cut[i + 1]); out.quad({P(a, -half, ys[i]), P(a, half, ys[i]), P(b, half, ys[i]), P(b, -half, ys[i])}, {0, 1, 0}, uv, TREADS, 0);
    if (i + 2 < cut.size()) { const double f = ys[i + 1] > ys[i] ? -1 : 1, y0 = std::min(ys[i], ys[i + 1]), y1 = std::max(ys[i], ys[i + 1]); out.quad({P(b, -half, y0), P(b, half, y0), P(b, half, y1), P(b, -half, y1)}, {b.dx * f, 0, b.dz * f}, uv, RISERS, 0); }
  }
  for (int end : {0, 1}) { const At a = at(end ? total : 0); const double y = end ? ys.back() : ys.front(), f = end ? 1 : -1, g = height(a.x, a.z); if (g < y - .05) out.quad({P(a, -half, g - .3), P(a, half, g - .3), P(a, half, y), P(a, -half, y)}, {a.dx * f, 0, a.dz * f}, uv, STONE, 0); }
  // the sides, a piece a metre
  const int k = std::max(1, (int)std::lround(total)); for (double s : {-1., 1.}) {
    struct Side { At a; double y, g, foot; int kind; }; std::vector<Side> v;
    for (int i = 0; i <= k; i++) { const At a = at(total * i / k); const double o = s * (half + THICK), y = a.y; double g = -1e9, low = 1e9; for (double q : {.35, .8}) { const double h = height(a.x - a.dz * (o + s * q), a.z + a.dx * (o + s * q)); g = std::max(g, h); low = std::min(low, h); }
      const bool held = g > y + DEEP && wall(a.x - a.dz * o, a.z + a.dx * o, g); v.push_back({a, y, g, std::min({low, height(a.x, a.z), y}) - .35, held ? 0 : g > y + DEEP ? 2 : g < y - DEEP ? 1 : 0}); }
    // the pit's parapet is level with the pavement: it runs on to the head, where the treads come up to it
    int pits = 0, open = 0; for (const Side& q : v) { pits += q.kind == 2; open += q.kind == 1; }
    std::vector<double> top; for (size_t i = 0; i < v.size(); i++) { const Side& q = v[i]; double t = q.y + CURB; if (q.kind == 1) t = q.y + GUARD; if (q.kind == 2) t = q.g + GUARD; if (q.kind == 0 && !wall(q.a.x - q.a.dz * s * (half + THICK), q.a.z + q.a.dx * s * (half + THICK), q.g)) { for (int d : {-1, 1}) { const size_t j = i + d; if (j < v.size() && v[j].kind == 2) t = std::max(t, q.g + GUARD); if (j < v.size() && v[j].kind == 1) t = std::max(t, q.y + GUARD); } } top.push_back(t); }
    // both ends of the pit's parapet run on to the quay's: it does not stand alone in the pavement
    if (pits) for (int end : {0, 1}) { size_t i = end ? v.size() - 1 : 0; const auto high = [&](size_t j) { return v[j].kind != 1 && top[j] > v[j].g + .6; }; while (i < v.size() && !high(i)) i += end ? -1 : 1; if (i >= v.size()) continue;
      const At& a = v[i].a; const double o = s * (half + THICK / 2), x = a.x - a.dz * o, z = a.z + a.dx * o; P3 to{x, z, 0}; if (!join(x, z, v[i].g, to)) continue; const double l = std::hypot(to.x - x, to.z - z); if (l < THICK) continue;
      const double side = (to.x - a.x) * -a.dz + (to.z - a.z) * a.dx; const bool across = side * s < half; if (across && v[i].g - a.y < HEAD) continue;
      const double dx = (to.x - x) / l, dz = (to.z - z) / l, h = THICK / 2, t0 = v[i].g + GUARD, t1 = to.y, f0 = v[i].g - (across ? .45 : .8), f1 = std::min(f0, t1 - 1.4); const At p{x - dx * h, z - dz * h, dx, dz, 0}, q{to.x, to.z, dx, dz, 0}; const auto hv = [&](double y) { return std::array<V2, 4>{V2{320, 0}, V2{320, 0}, V2{320, y}, V2{320, y}}; };
      for (double e : {-1., 1.}) { const V3 n{-dz * e, 0, dx * e}; out.quad({P(p, e * h, f0), P(q, e * h, f1), P(q, e * h, t1), P(p, e * h, t0)}, n, hv(1.4), STONE, 0); out.quad({P(p, e * (h + COPE_OUT), t0 - COPE_H), P(q, e * (h + COPE_OUT), t1 - COPE_H), P(q, e * (h + COPE_OUT), t1), P(p, e * (h + COPE_OUT), t0)}, n, hv(COPE_H), CAP, 0); }
      out.quad({P(p, -h - COPE_OUT, t0), P(p, h + COPE_OUT, t0), P(q, h + COPE_OUT, t1), P(q, -h - COPE_OUT, t1)}, {0, 1, 0}, hv(1), TOPS, 0); out.quad({P(p, -h, f0), P(p, h, f0), P(p, h, t0), P(p, -h, t0)}, {-dx, 0, -dz}, hv(1.4), STONE, 0); if (across) out.quad({P(p, -h, f0), P(p, h, f0), P(q, h, f1), P(q, -h, f1)}, {0, -1, 0}, hv(1), STONE, 0); }
    for (size_t i = 0; i + 1 < v.size(); i++) {
      const At &a = v[i].a, &b = v[i + 1].a; double ta = top[i], tb = top[i + 1]; if (std::fabs(ta - tb) > .75) ta = tb = std::max(ta, tb);   // a parapet begins upright, not in a slope
      const double i0 = s * half, o0 = s * (half + THICK), ci = i0 - s * COPE_OUT, co = o0 + s * COPE_OUT, nx = -a.dz * s, nz = a.dx * s, fa = v[i].foot, fb = v[i + 1].foot; const auto hv = [&](double x, double y) { return std::array<V2, 4>{V2{320, x}, V2{320, x}, V2{320, y}, V2{320, y}}; };
      out.quad({P(a, o0, fa), P(b, o0, fb), P(b, o0, tb), P(a, o0, ta)}, {nx, 0, nz}, hv(0, ta - fa), STONE, 0); out.quad({P(a, i0, fa), P(b, i0, fb), P(b, i0, tb), P(a, i0, ta)}, {-nx, 0, -nz}, hv(0, ta - fa), STONE, 0);
      const bool cope = ta - v[i].y > .4; const double e0 = cope ? ci : i0, e1 = cope ? co : o0;
      if (cope) { out.quad({P(a, e1, ta - COPE_H), P(b, e1, tb - COPE_H), P(b, e1, tb), P(a, e1, ta)}, {nx, 0, nz}, hv(0, COPE_H), CAP, 0); out.quad({P(a, e0, ta - COPE_H), P(b, e0, tb - COPE_H), P(b, e0, tb), P(a, e0, ta)}, {-nx, 0, -nz}, hv(0, COPE_H), CAP, 0); }
      out.quad({P(a, e0, ta), P(a, e1, ta), P(b, e1, tb), P(b, e0, tb)}, {0, 1, 0}, hv(1, 1), TOPS, 0);
      for (int end : {0, 1}) { const bool first = i == 0, last = i + 2 == v.size(); const double me = end ? tb : ta; if (end ? !(last || std::fabs(std::max(top[i + 1], top[i + 2]) - me) > .05) : !(first || std::fabs(std::max(top[i - 1], top[i]) - me) > .05)) continue; const At& q = end ? b : a; const double f = end ? 1 : -1; out.quad({P(q, e0, end ? fb : fa), P(q, e1, end ? fb : fa), P(q, e1, me), P(q, e0, me)}, {q.dx * f, 0, q.dz * f}, hv(0, 1), STONE, 0); }
    }
  }
}
}  // namespace quaysteps
}  // namespace geo
