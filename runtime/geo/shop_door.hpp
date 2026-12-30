// shop_door.hpp — PORT-ONLY: a shop's door made of parts: a leaf of true size and thickness (stiles, rails, glass or panels, handle, hinges), shut in its frame, or standing open INWARD in a short entrance
// (floor, mat, low side walls with the shop's display behind their glass, ceiling) whose open end is a pane set back: the photographed room goes on there, its rays starting that far in (shop-interiors.gdshaderinc shopTold).
// What stands behind the wall's plane is lit by the room's lamps and what daylight comes through the doorway (facade-material.gdshaderinc: ENTRY). Included by shopfront.hpp. All ours.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include "mesh_builder.hpp"
#include "tune.hpp"
namespace geo { namespace shop_door {
TUNE(bool, PARTS, false);          // off in the code (the tests' meshes); tune/city.conf turns it on
TUNE(double, OPEN_K, 1.0);         // times the odds that a door stands open
TUNE(double, DEEP, 1.25);          // m: the entrance; the pane at its end carries DEEP / 4 in its red, so under 1.9
TUNE(double, THICK, 0.045); TUNE(double, SWING, 82); TUNE(double, STILE, 0.09);
TUNE(double, ENTRY_CODE, 8.6);     // red: this + 0.1 x how far in
using C3 = std::array<double, 3>; using T3 = std::array<double, 3>;   // T3: along the wall, height, out of the wall (in: below 0)
using At = std::function<V3(double, double, double)>;
enum class Kind { Glazed, Half, Slide };   // glass from kick plate to top rail; wood panels below, glass above; slid aside behind the pane

/** a quad is wound by the normal it is given; what stands in the entrance then carries the wall's, for the shader */
inline void asWall(MeshBuilder& out, size_t v, const V3& n) { for (size_t k = 0; k < 4; k++) for (size_t i = 0; i < 3; i++) out.normals[(v + k) * 3 + i] = n[i]; }
struct Maker {
  MeshBuilder& out; const At& P; V3 n; double mid, y0, rid;   // mid: the doorway's middle, y0: its foot
  static double pack(const C3& c) { const auto q = [](double v) { return std::floor(std::clamp(v, 0., 1.) * 63 + .5); }; return q(c[0]) * 4096 + q(c[1]) * 64 + q(c[2]); }
  /** a face looking along `to`, whichever way its corners were given */
  void face(std::array<T3, 4> q, const T3& to, const C3& c) const {
    const T3 a{q[1][0] - q[0][0], q[1][1] - q[0][1], q[1][2] - q[0][2]}, b{q[2][0] - q[0][0], q[2][1] - q[0][1], q[2][2] - q[0][2]}, x{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    if (x[0] * to[0] + x[1] * to[1] + x[2] * to[2] < 0) std::swap(q[1], q[3]);
    const size_t v = out.vertexCount(); const V2 uv{pack(c), rid}; std::array<V3, 4> p; for (int k = 0; k < 4; k++) p[k] = P(q[k][0], q[k][1], q[k][2]);
    const V3 f = P(q[0][0] + to[0], q[0][1] + to[1], q[0][2] + to[2]); out.quad(p, {f[0] - p[0][0], f[1] - p[0][1], f[2] - p[0][2]}, {uv, uv, uv, uv}, V3{0, 0, 0}, 1); asWall(out, v, n);
    for (size_t k = 0; k < 4; k++) { out.colors[(v + k) * 4] = ENTRY_CODE + 0.1 * std::max(0., -q[k][2]); out.colors[(v + k) * 4 + 1] = q[k][0] - mid; out.colors[(v + k) * 4 + 2] = q[k][1] - y0; }
  }
  /** a box in a frame that is turned about the upright: from `o`, u along it, w across it. skip: bits of the faces nobody sees (1 u-, 2 u+, 4 low, 8 top, 16 w-, 32 w+) */
  void box(const T3& o, double ang, double u0, double u1, double lo, double hi, double w0, double w1, const C3& c, int skip = 0) const {
    const double cs = std::cos(ang), sn = std::sin(ang); const auto q = [&](double u, double y, double w) -> T3 { return {o[0] + u * cs + w * sn, y, o[2] - u * sn + w * cs}; };
    if (!(skip & 1)) face({q(u0, lo, w0), q(u0, lo, w1), q(u0, hi, w1), q(u0, hi, w0)}, {-cs, 0, sn}, c); if (!(skip & 2)) face({q(u1, lo, w0), q(u1, lo, w1), q(u1, hi, w1), q(u1, hi, w0)}, {cs, 0, -sn}, c);
    if (!(skip & 4)) face({q(u0, lo, w0), q(u1, lo, w0), q(u1, lo, w1), q(u0, lo, w1)}, {0, -1, 0}, c); if (!(skip & 8)) face({q(u0, hi, w0), q(u1, hi, w0), q(u1, hi, w1), q(u0, hi, w1)}, {0, 1, 0}, c);
    if (!(skip & 16)) face({q(u0, lo, w0), q(u1, lo, w0), q(u1, hi, w0), q(u0, hi, w0)}, {-sn, 0, -cs}, c); if (!(skip & 32)) face({q(u0, lo, w1), q(u1, lo, w1), q(u1, hi, w1), q(u0, hi, w1)}, {sn, 0, cs}, c);
  }
  /** the leaf: hinge at `o`, its inner frame turned by ang; L wide (below 0: it runs the other way), from lo to hi. metal: slim stiles, a steel kick plate and a long pull */
  void leaf(const T3& o, double ang, double L, double lo, double hi, Kind kind, bool metal, const C3& paint, const C3& brass) const {
    const double s = L < 0 ? -1 : 1, W = std::fabs(L), t = THICK, st = metal ? .06 : (double)STILE, kick = lo + (kind == Kind::Half ? .82 : metal ? .22 : .30), top = hi - (metal ? .07 : .11); const C3 dk{paint[0] * .72, paint[1] * .72, paint[2] * .72}, steel{.62, .62, .60};
    const auto bx = [&](double a, double b, double y, double z, double p, double q, const C3& c, int skip = 0) { box(o, ang, std::min(a * s, b * s), std::max(a * s, b * s), y, z, p, q, c, skip); };
    bx(0, st, lo, hi, -t / 2, t / 2, paint); bx(W - st, W, lo, hi, -t / 2, t / 2, paint); bx(st, W - st, top, hi, -t / 2, t / 2, paint, 3); bx(st, W - st, lo, kick, -t / 2, t / 2, paint, 3);
    if (kind == Kind::Half) for (const double w : {-t / 2 - .004, t / 2 + .004}) { const int sk = w < 0 ? 32 : 16; bx(st + .05, W - st - .05, lo + .16, kick - .13, w < 0 ? w : t / 2, w < 0 ? -t / 2 : w, dk, sk); }
    else bx(st * .5, W - st * .5, lo + .03, kick - .02, -t / 2 - .003, t / 2 + .003, metal ? steel : dk);
    if (!metal && kind == Kind::Half) bx(W / 2 - .012, W / 2 + .012, kick, top, -t / 3, t / 3, paint, 12);   // (a glazing bar)
    for (const double w : {-1., 1.}) {   // the handle on both faces
      const auto g = [&](double a, double b, double y, double z, double p, double q) { bx(a, b, y, z, w < 0 ? -q : p, w < 0 ? -p : q, metal ? steel : brass); };
      if (metal) { g(W - st - .005, W - st + .025, lo + .85, lo + 1.30, t / 2 + .035, t / 2 + .06); for (const double y : {.89, 1.24}) g(W - st, W - st + .02, lo + y, lo + y + .02, t / 2, t / 2 + .035); }
      else { g(W - .065, W - .025, lo + .93, lo + 1.15, t / 2, t / 2 + .008); g(W - .165, W - .035, lo + 1.03, lo + 1.052, t / 2 + .03, t / 2 + .048); }
    }
    for (const double y : {.22, 1.05, hi - lo - .25}) bx(-.012, .014, lo + y, lo + y + .10, -t / 2 - .012, t / 2 + .012, metal ? steel : brass);   // hinges
  }
};

/** odds that a shop of this trade leaves its door open: who sells over the counter or stands goods outside; a bank, an office, a chemist's never */
inline double odds(const std::string& trade, const std::string& kind) {
  const auto is = [&](std::initializer_list<const char*> l) { for (const char* k : l) if (trade == k || kind == k) return true; return false; };
  if (is({"bank", "office", "pharmacie", "pharmacy", "hotel", "theatre", "dentist", "clinic", "estate", "immobilier", "tattoo", "opticien", "optician"})) return 0;
  if (is({"boulangerie", "patisserie", "bakery", "epicerie", "corner", "grocer", "fleuriste", "florist", "butcher"})) return .30;
  if (is({"cafe", "cafe-zinc", "coffee", "coffee-shop", "coffee-mod", "bistrot", "tabac", "bar", "salon-the", "mode", "clothes", "boutique", "librairie", "books"})) return .20;
  return .07;
}
inline std::atomic<long> MADE{0}, VERTS{0};   // (tests: open doors, their corners)
struct Entry { double t0, t1, y0, top; bool right; Kind kind; bool metal; C3 paint, wood, brass, floor, wall; double rid; bool bell; };
/** everything behind the opening t0..t1, y0..top but the pane at its end: that is `pane(a, b, lo, hi, in0, in1)`, a see-through face from the depth in0 at a to in1 at b */
template <class PaneFn> void entrance(MeshBuilder& out, const At& P, const V3& n, const Entry& e, const PaneFn& pane) {
  const Maker m{out, P, n, (e.t0 + e.t1) / 2, e.y0, e.rid}; const double D = DEEP, fl = e.y0 + .05, rail = fl + .92, a = e.t0, b = e.t1, w = b - a; const C3 cap{e.wood[0] * .8, e.wood[1] * .8, e.wood[2] * .8};
  m.face({T3{a, fl, .10}, {b, fl, .10}, {b, fl, -D}, {a, fl, -D}}, {0, 1, 0}, e.floor); m.face({T3{a, e.top, 0}, {b, e.top, 0}, {b, e.top, -D}, {a, e.top, -D}}, {0, -1, 0}, {.80, .78, .73});
  m.box({a, 0, 0}, 0, 0, w, fl, fl + .012, -.075, .02, {.55, .50, .40}, 7);                                                           // the brass strip one steps over
  m.box({a + w * .14, 0, 0}, 0, 0, w * .72, fl, fl + .014, -.80, -.24, {.13, .12, .11}, 4); m.box({a + w * .14 + .03, 0, 0}, 0, 0, w * .72 - .06, fl + .014, fl + .016, -.77, -.27, {.21, .18, .15}, 55);   // the mat
  for (const int s : {0, 1}) { const double x = s ? b : a, in = s ? -1 : 1; const T3 to{in, 0, 0};
    m.face({T3{x, fl, 0}, {x, fl, -D}, {x, rail, -D}, {x, rail, 0}}, to, e.wall); m.box({x, 0, 0}, 0, s ? -.02 : 0, s ? 0 : .02, fl, fl + .10, -D, -.24, cap, s ? 6 : 5);   // the low side wall, its skirting
    m.box({x, 0, 0}, 0, s ? -.03 : 0, s ? 0 : .03, rail, rail + .05, -D, -.24, cap, s ? 2 : 1); m.box({x, 0, 0}, 0, s ? -.045 : 0, s ? 0 : .045, fl, e.top, -D, -D + .05, cap, s ? 6 : 5);   // its rail, the post at its end
    pane(x, x, rail, e.top, s ? D : 0., s ? 0. : D); }
  pane(a, b, fl, e.top, D, D);
  const double lo = fl + .012, hi = e.top - .012;
  if (e.kind == Kind::Slide) { const double x = e.right ? b : a, s = e.right ? 1 : -1; m.leaf({x - s * .13, 0, -.05}, 0, s * w, lo, hi, Kind::Glazed, true, e.paint, e.brass); m.box({a, 0, 0}, 0, 0, w, e.top - .09, e.top, -.12, -.02, e.paint, 3); }
  else { const double th = SWING * 3.14159265 / 180, s = e.right ? -1 : 1; m.leaf({e.right ? b - .034 : a + .034, 0, -.07}, s * th, s * (w - .02), lo, hi, e.kind, e.metal, e.paint, e.brass); }
  if (e.bell) { const double x = e.right ? b - w * .7 : a + w * .7; m.box({x, 0, -.12}, 0, -.006, .006, e.top - .10, e.top, -.006, .006, e.brass, 12); m.box({x, 0, -.12}, .78, -.028, .028, e.top - .17, e.top - .10, -.028, .028, e.brass); m.box({x, 0, -.12}, .78, -.036, .036, e.top - .185, e.top - .17, -.036, .036, e.brass); }
}
} }
