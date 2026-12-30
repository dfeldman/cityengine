// landmarks/paris/catholic/common.ts — churchKit: a church's own (u, v) frame turned axisDeg from east and the primitives drawn in it. `// common.ts:N`.
#pragma once
#include <array>
#include <optional>
#include <utility>
#include <vector>
#include "paris_museums_enframe.hpp"
#include "kit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace catholic_ts {

using Pt2 = std::array<double, 2>;   // [t, y] pairs of a decal
constexpr double PI = 3.141592653589793;

// common.ts:19 churchKit(opts)
class ChurchKit {
 public:
  ChurchKit(double axisDeg, enframe::Tools& T_, const Rgb& roofC_, const Rgb& stone_, const Rgb& trim_, double discN = 16, double corniceH = 0.7, double corniceOut = 0.3)
      : T(T_), roofC(roofC_), stone(stone_), trim(trim_), N(discN), corniceH_(corniceH), corniceOut_(corniceOut) {
    const double A = (axisDeg * PI) / 180;   // common.ts:32
    CA = jsCos(A); SA = jsSin(A);
  }
  // common.ts:33
  enframe::EN en(double u, double v) const { return {u * CA - v * SA, u * SA + v * CA}; }
  // common.ts:34
  std::vector<enframe::EN> rect(double u0, double u1, double v0, double v1) const {
    return {en(u0, v0), en(u1, v0), en(u1, v1), en(u0, v1)};
  }
  // common.ts:35
  V3 P(double u, double v, double h) const { const enframe::EN e = en(u, v); return {e[0], e[1], h}; }
  // common.ts:36 solid with an explicit top (nullopt = no top)
  void solid(double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& side, const std::optional<Rgb>& top, double mottle = 3) const {
    T.prism(rect(u0, u1, v0, v1), y0, y1, side, top, mottle);
  }
  // common.ts:36 solid with the default top = side
  void solid(double u0, double u1, double v0, double v1, double y0, double y1, const Rgb& side) const { solid(u0, u1, v0, v1, y0, y1, side, std::optional<Rgb>(side), 3); }
  // common.ts:39 a flat shape standing on a wall
  void decal(double u, double v, double nu, double nv, double off, const std::vector<Pt2>& pts, const Rgb& col) const {
    std::vector<V3> q;
    for (const Pt2& p : pts) { const double t = p[0], y = p[1]; q.push_back(P(u - nv * t + nu * off, v + nu * t + nv * off, y)); }
    const enframe::EN e = en(nu, nv);
    T.poly(q, col, {e[0], e[1], 0});
  }
  // common.ts:42 a round-headed arch
  std::vector<Pt2> round(double t, double y0, double w, double h) const {
    const double r = w / 2, ys = y0 + h - r;
    std::vector<Pt2> pts = {{t - r, y0}, {t + r, y0}, {t + r, ys}};
    for (int i = 1; i < 8; i++) { const double a = (double(i) / 8) * PI; pts.push_back({t + r * jsCos(a), ys + r * jsSin(a)}); }
    pts.push_back({t - r, ys});
    return pts;
  }
  // common.ts:49 a pointed (lancet) arch
  std::vector<Pt2> pointed(double t, double y0, double w, double h) const {
    const double r = w / 2, ys = y0 + h - r * 1.2;
    std::vector<Pt2> pts = {{t - r, y0}, {t + r, y0}, {t + r, ys}};
    for (int i = 1; i < 5; i++) { const double a = (double(i) / 5) * (PI / 2); pts.push_back({t + r - r * (1 - jsCos(a)) * 1, ys + r * 1.2 * jsSin(a) * 0.999}); }
    pts.push_back({t, y0 + h});
    for (int i = 4; i >= 1; i--) { const double a = (double(i) / 5) * (PI / 2); pts.push_back({t - r + r * (1 - jsCos(a)) * 1, ys + r * 1.2 * jsSin(a) * 0.999}); }
    pts.push_back({t - r, ys});
    return pts;
  }
  // common.ts:60 disc of N segments
  std::vector<Pt2> disc(double t, double y, double r) const {
    std::vector<Pt2> o;
    for (int i = 0; i < (int)N; i++) o.push_back({t + r * jsCos((double(i) / N) * PI * 2), y + r * jsSin((double(i) / N) * PI * 2)});
    return o;
  }
  // common.ts:61 cornice; h and out_ default to the kit's
  void cornice(double u0, double u1, double v0, double v1, double y) const { cornice(u0, u1, v0, v1, y, corniceH_, corniceOut_); }
  void cornice(double u0, double u1, double v0, double v1, double y, double h) const { cornice(u0, u1, v0, v1, y, h, corniceOut_); }
  void cornice(double u0, double u1, double v0, double v1, double y, double h, double out_) const {
    solid(u0 - out_, u1 + out_, v0 - out_, v1 + out_, y - h, y, trim, std::optional<Rgb>(trim), 0);
  }
  // common.ts:64 a gabled roof, ridge along u (along 'u') or v
  void ridge(char along, double a0, double a1, double c, double half, double hE, double hR, double over = 0.4) const {
    auto q = [&](double a, double d, double h) -> V3 { return along == 'u' ? P(a, c + d, h) : P(c + d, a, h); };   // common.ts:65
    for (int s : {-1, 1}) {   // common.ts:66
      const enframe::EN e = along == 'u' ? en(0, s) : en(s, 0);
      T.poly({q(a0 - over, s * (half + over), hE - over * 0.8), q(a1 + over, s * (half + over), hE - over * 0.8), q(a1 + over, 0, hR), q(a0 - over, 0, hR)}, roofC, {e[0], e[1], 1});
    }
  }
  // common.ts:68 a gable end; col defaults to stone
  void gable(char along, double a, double c, double half, double hE, double hR, int outward) const { gable(along, a, c, half, hE, hR, outward, stone); }
  void gable(char along, double a, double c, double half, double hE, double hR, int outward, const Rgb& col) const {
    auto q = [&](double d, double h) -> V3 { return along == 'u' ? P(c + d, a, h) : P(a, c + d, h); };   // common.ts:69
    const enframe::EN e = along == 'u' ? en(0, outward) : en(outward, 0);
    T.poly({q(-half, hE), q(half, hE), q(0, hR)}, col, {e[0], e[1], 0});
  }

  enframe::Tools& T;
  Rgb roofC, stone, trim;
  double N;

 private:
  double CA = 1, SA = 0, corniceH_, corniceOut_;
};

}  // namespace catholic_ts
}  // namespace geo
