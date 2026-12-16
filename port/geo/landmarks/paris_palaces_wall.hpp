// landmarks/paris/palaces/wall.ts — dressing on ANY edge of a plan (`Wall`), and baysOf. Line-by-line; `// wall.ts:N`.
#pragma once
#include <functional>
#include "kit.hpp"
#include "parts.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace palaces {

// wall.ts:19 A `Wall` is the small vocabulary on the edge a->b: `u` metres along from a, `y` up, `d` out.
struct ArchRun;
struct Wall {
  double L = 0;
  std::function<P2(double, double)> at;                                                      // the point `u` along it, `d` out
  std::function<void(double, double, double, double, const Rgb&, double)> rect;              // u0, u1, y0, y1, c, d
  std::function<void(double, double, double, double, const Rgb&, double)> arch;              // u, y0, w, h, c, d
  std::function<void(double, double, double, const Rgb&, double)> disc;                      // u, y, r, c, d
  std::function<void(double, double, double, double, double, const Rgb&, double)> slab;      // u0, u1, y0, y1, d, c, back
  std::function<void(double, double, double, double, double, const Rgb&)> ped;              // u0, u1, y0, h, d, c
  std::function<void(double, double, int, const ArchRun&)> arches;                           // u0, u1, n, run
};

// wall.ts:39 An arcade with depth, which a flat dark arch on a wall has not.
struct ArchRun {
  double y0 = 0;
  double spring = 0, top = 0;
  std::optional<double> open;
  double front = 0, back = 0;
  Rgb stone{};
  std::optional<Rgb> reveal;
  Rgb voidc{};  // TS field `void`
};

// wall.ts:56
inline Wall wallOn(MeshBuilder& out, const P2& a, const P2& b) {
  const EdgeAt e = edgeAt({a, b}, 0);
  const V3 n{e.nx, 0, e.nz};
  auto P = [e, a](double u, double y, double d) -> V3 { return {a.x + e.tx * u + e.nx * d, y, a.z + e.tz * u + e.nz * d}; };
  MeshBuilder* o = &out;
  auto rect = [o, P, n](double u0, double u1, double y0, double y1, const Rgb& c, double d) {
    o->quad({{P(u0, y0, d), P(u1, y0, d), P(u1, y1, d), P(u0, y1, d)}}, n, UVQ, c, FIXED);
  };
  Wall w;
  w.L = e.L;
  w.at = [P](double u, double d) -> P2 { const V3 p = P(u, 0, d); return {p[0], p[2]}; };
  w.rect = rect;
  w.arch = [o, P, n, rect](double u, double y0, double ww, double h, const Rgb& c, double d) {
    const double r = ww / 2;
    const double spring = y0 + std::max(0.0, h - r);
    rect(u - r, u + r, y0, spring, c, d);
    const int k = (int)std::max(7.0, std::ceil(ww * 1.6));
    for (int i = 0; i < k; i++) {
      const double a0 = ((double)i / k) * M_PI;
      const double a1 = ((double)(i + 1) / k) * M_PI;
      o->quad({{P(u, spring, d), P(u + jsCos(a0) * r, spring + jsSin(a0) * r, d), P(u + jsCos(a1) * r, spring + jsSin(a1) * r, d), P(u, spring, d)}}, n, UVQ, c, FIXED);
    }
  };
  w.disc = [o, P, n](double u, double y, double r, const Rgb& c, double d) {
    const int k = 14;
    for (int i = 0; i < k; i++) {
      const double a0 = ((double)i / k) * 2 * M_PI;
      const double a1 = ((double)(i + 1) / k) * 2 * M_PI;
      o->quad({{P(u, y, d), P(u + jsCos(a0) * r, y + jsSin(a0) * r, d), P(u + jsCos(a1) * r, y + jsSin(a1) * r, d), P(u, y, d)}}, n, UVQ, c, FIXED);
    }
  };
  w.slab = [o, P, e](double u0, double u1, double y0, double y1, double d, const Rgb& c, double back) {
    const V3 m = P((u0 + u1) / 2, (y0 + y1) / 2, (d - back) / 2);
    boxAlong(*o, m[0], m[1], m[2], (u1 - u0) / 2, (y1 - y0) / 2, (d + back) / 2, e.heading, c);
  };
  w.arches = [o, P, n, e, rect](double u0, double u1, int count, const ArchRun& r) {
    const double bay = (u1 - u0) / count;
    const double rr = (bay * (r.open ? *r.open : 0.72)) / 2;
    const Rgb reveal = r.reveal ? *r.reveal : Rgb{r.stone[0] * 0.72, r.stone[1] * 0.72, r.stone[2] * 0.72};
    const int k = 8;
    for (int i = 0; i < count; i++) {
      const double c = u0 + bay * (i + 0.5);
      rect(c - bay / 2, c - rr, r.y0, r.top, r.stone, r.front);
      rect(c + rr, c + bay / 2, r.y0, r.top, r.stone, r.front);
      rect(c - rr, c + rr, r.y0, r.top, r.voidc, r.back);
      for (double s : {-1.0, 1.0}) {
        o->quad({{P(c + s * rr, r.y0, r.front), P(c + s * rr, r.spring, r.front), P(c + s * rr, r.spring, r.back), P(c + s * rr, r.y0, r.back)}},
                {-s * e.tx, 0, -s * e.tz}, UVQ, reveal, FIXED);
      }
      for (int j = 0; j < k; j++) {
        const double a0 = M_PI * (1 - (double)j / k);
        const double a1 = M_PI * (1 - (double)(j + 1) / k);
        auto u = [&](double a) -> double { return c + jsCos(a) * rr; };
        auto y = [&](double a) -> double { return r.spring + jsSin(a) * rr; };
        o->quad({{P(u(a0), y(a0), r.front), P(u(a1), y(a1), r.front), P(u(a1), r.top, r.front), P(u(a0), r.top, r.front)}}, n, UVQ, r.stone, FIXED);
        const double am = (a0 + a1) / 2;
        o->quad({{P(u(a0), y(a0), r.front), P(u(a1), y(a1), r.front), P(u(a1), y(a1), r.back), P(u(a0), y(a0), r.back)}},
                {-jsCos(am) * e.tx, -jsSin(am), -jsCos(am) * e.tz}, UVQ, reveal, FIXED);
      }
    }
  };
  w.ped = [o, P, n, e](double u0, double u1, double y0, double h, double d, const Rgb& c) {
    const double m = (u0 + u1) / 2;
    o->quad({{P(u0, y0, d), P(u1, y0, d), P(m, y0 + h, d), P(m, y0 + h, d)}}, n, UVQ, c, FIXED);
    const double run = jsOr1(jsHypot({(u1 - u0) / 2, h}));
    const double up = ((u1 - u0) / 2) / run;
    const double side = h / run;
    for (const auto& t : {std::array<double, 3>{u0, m, -1}, std::array<double, 3>{u1, m, 1}}) {
      const double ua = t[0], ub = t[1], s = t[2];
      o->quad({{P(ua, y0, d), P(ub, y0 + h, d), P(ub, y0 + h, 0), P(ua, y0, 0)}}, {e.tx * s * side, up, e.tz * s * side}, UVQ, c, FIXED);
    }
  };
  return w;
}

struct Bays { std::vector<double> mids; double step; };
// wall.ts:~120 The bays of a wall: `n` of about `bay` metres between `margin`s, as their middles, and the step.
inline Bays baysOf(double L, double bay, double margin = 0.6) {
  const double n = std::max(1.0, jsRound((L - 2 * margin) / bay));
  const double step = (L - 2 * margin) / n;
  Bays r;
  r.step = step;
  for (int i = 0; i < n; i++) r.mids.push_back(margin + step * (i + 0.5));
  return r;
}

}  // namespace palaces
}  // namespace geo
