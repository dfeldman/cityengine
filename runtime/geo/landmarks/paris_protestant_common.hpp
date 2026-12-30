// landmarks/paris/protestant.ts — helpers shared by the protestant and worship builders (ogive, gothicWindow). `// protestant.ts:N`.
#pragma once
#include <vector>
#include "paris_museums_enframe.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace protestant_ts {

constexpr double PI = 3.141592653589793;

// protestant.ts:169 an equilateral pointed arch standing on a wall: base centre `c`, along-wall unit `u`, outward `nrm`, from height y0, width w, total height h.
inline void ogive(enframe::Tools& T, const enframe::EN& c, const enframe::EN& u, const enframe::EN& nrm, double y0, double w, double h, const Rgb& col, double off) {
  const double rise = w * 0.866, ys = jsMax(y0, y0 + h - rise);
  auto at = [&](double t, double y) -> V3 { return {c[0] + u[0] * t + nrm[0] * off, c[1] + u[1] * t + nrm[1] * off, y}; };
  std::vector<V3> pts = {at(-w / 2, y0), at(w / 2, y0), at(w / 2, ys)};
  const int N = 5;
  for (int i = 1; i <= N; i++) { const double a = (double(i) / N) * (PI / 3); pts.push_back(at(-w / 2 + w * jsCos(a), ys + w * jsSin(a))); }   // right half: arc about the left springing
  for (int i = N - 1; i >= 0; i--) { const double a = (double(i) / N) * (PI / 3); pts.push_back(at(w / 2 - w * jsCos(a), ys + w * jsSin(a))); }  // left half
  pts.push_back(at(-w / 2, ys));
  T.poly(pts, col, {nrm[0], nrm[1], 0});
}

// protestant.ts:181 a glazed pointed window with a pale surround, `mull` mullions and a dark transom band
inline void gothicWindow(enframe::Tools& T, const enframe::EN& c, const enframe::EN& u, const enframe::EN& nrm, double y0, double w, double h, int mull, const Rgb& stone, const Rgb& glass) {
  ogive(T, c, u, nrm, y0 - 0.25, w + 0.7, h + 0.45, enframe::tone(stone, 1.06), 0.04);
  ogive(T, c, u, nrm, y0, w, h, glass, 0.09);
  for (int k = 1; k <= mull; k++) {
    const double t = -w / 2 + (w * k) / (mull + 1), hw = 0.07;
    auto q = [&](double tt, double y) -> V3 { return {c[0] + u[0] * tt + nrm[0] * 0.13, c[1] + u[1] * tt + nrm[1] * 0.13, y}; };
    T.poly({q(t - hw, y0), q(t + hw, y0), q(t + hw, y0 + h - w * 0.5), q(t - hw, y0 + h - w * 0.5)}, enframe::tone(stone, 1.0), {nrm[0], nrm[1], 0});
  }
}

// protestant.ts:1003 rectPoly: a regular n-gon of radius r about c (the name is historical)
inline std::vector<enframe::EN> rectPoly(const enframe::EN& c, double r, int n) {
  std::vector<enframe::EN> o;
  for (int i = 0; i < n; i++) {
    const double a = (double(i) / n) * PI * 2 + PI / n;
    o.push_back({c[0] + jsCos(a) * r, c[1] + jsSin(a) * r});
  }
  return o;
}

}  // namespace protestant_ts
}  // namespace geo
