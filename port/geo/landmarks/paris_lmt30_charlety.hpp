// lmT30: paris/venues/charlety.ts, with bowl.ts `fin`, `evenly`, `footballPitch` (not in paris_venues_bowl.hpp) and shell.ts `sail`.
// Line-by-line; `// file.ts:N` tags.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "paris_venues_bowl.hpp"
#include "models.hpp"
#include "kit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt30 {
namespace charlety_ts {
namespace B = ::geo::bowl_ts;
using B::Sup;
using B::supAt;
using SecPt = std::array<double, 2>;
using Section = std::array<SecPt, 2>;

// bowl.ts:88 A curved fin standing in the vertical plane along direction (dx, dz) from the origin
inline void fin(MeshBuilder& out, const std::vector<Section>& sections, double dx, double dz, double t, const Rgb& c, double tag = FIXED) {
  const double tx = -dz;
  const double tz = dx;
  auto P = [&](double r, double y, double s) -> V3 { return {dx * r + tx * s * t / 2, y, dz * r + tz * s * t / 2}; };
  for (size_t k = 0; k + 1 < sections.size(); k++) {
    const SecPt a0 = sections[k][0], a1 = sections[k][1];
    const SecPt b0 = sections[k + 1][0], b1 = sections[k + 1][1];
    for (double s : {-1.0, 1.0}) B::quadN(out, {{P(a0[0], a0[1], s), P(a1[0], a1[1], s), P(b1[0], b1[1], s), P(b0[0], b0[1], s)}}, {tx * s, 0, tz * s}, c, tag);
    const V3 ein = {-(a1[0] - a0[0]) * dx, -(a1[1] - a0[1]), -(a1[0] - a0[0]) * dz};
    B::quadN(out, {{P(a0[0], a0[1], -1), P(a0[0], a0[1], 1), P(b0[0], b0[1], 1), P(b0[0], b0[1], -1)}}, ein, c, tag);
    B::quadN(out, {{P(a1[0], a1[1], -1), P(a1[0], a1[1], 1), P(b1[0], b1[1], 1), P(b1[0], b1[1], -1)}}, {-ein[0], -ein[1], -ein[2]}, c, tag);
  }
  const SecPt e0 = sections[sections.size() - 1][0], e1 = sections[sections.size() - 1][1];
  const SecPt f0 = sections[sections.size() - 2][0], f1 = sections[sections.size() - 2][1];
  B::quadN(out, {{P(e0[0], e0[1], -1), P(e1[0], e1[1], -1), P(e1[0], e1[1], 1), P(e0[0], e0[1], 1)}}, {(e0[0] - f0[0]) * dx, e0[1] - f0[1] + (e1[1] - f1[1]), (e0[0] - f0[0]) * dz}, c, tag);
}

// bowl.ts:107 points spaced equally by arc length round a superellipse: their polar angles
inline std::vector<double> evenly(const Sup& s, int n, double phase = 0) {
  const int K = 720;
  std::vector<double> cum = {0};
  V3 prev = supAt(s, 0, 0);
  for (int i = 1; i <= K; i++) {
    const V3 p = supAt(s, ((double)i / K) * M_PI * 2, 0);
    cum.push_back(cum[i - 1] + jsHypot({p[0] - prev[0], p[2] - prev[2]}));
    prev = p;
  }
  const double L = cum[K];
  std::vector<double> out;
  int j = 0;
  for (int k = 0; k < n; k++) {
    const double want = std::fmod((k + phase) / n, 1.0) * L;
    while (j < K && cum[j + 1] < want) j++;
    const double f = (want - cum[j]) / jsMax(1e-9, cum[j + 1] - cum[j]);
    out.push_back(((j + f) / K) * M_PI * 2);
  }
  return out;
}

struct Track { Sup inner, outer; Rgb colour; int lanes; };
// bowl.ts:137 A football pitch
inline void footballPitch(MeshBuilder& out, double y, double L, double W, const Sup* surround, const Track* track = nullptr) {
  const Rgb G = {0.24, 0.45, 0.2};
  const Rgb G2 = {G[0] * 1.13, G[1] * 1.1, G[2] * 1.12};
  B::BandOpts o72; o72.segs = 72;
  if (track) {
    B::band(out, track->inner, y, track->outer, y, B::UP, [&](int, double) { return track->colour; }, o72);
    for (int k = 1; k < track->lanes; k++) {
      const double f = (double)k / track->lanes;
      auto mid = [&](double s) -> Sup { return {track->inner.a + (track->outer.a - track->inner.a) * f + s, track->inner.b + (track->outer.b - track->inner.b) * f + s, track->inner.n}; };
      B::band(out, mid(-0.05), y + 0.02, mid(0.05), y + 0.02, B::UP, [&](int, double) { return B::LINE; }, o72);
    }
    B::disc(out, track->inner, y, G, 48);
  }
  if (surround) B::disc(out, *surround, y - 0.01, G, 64);
  const int N = 12;
  for (int i = 0; i < N; i++) {
    const double x0 = -L / 2 - 3 + ((L + 6) * i) / N;
    const double x1 = -L / 2 - 3 + ((L + 6) * (i + 1)) / N;
    B::quadN(out, {{{x0, y + 0.03, -W / 2 - 2.5}, {x1, y + 0.03, -W / 2 - 2.5}, {x1, y + 0.03, W / 2 + 2.5}, {x0, y + 0.03, W / 2 + 2.5}}}, {0, 1, 0}, i % 2 ? G : G2);
  }
  double lift = 0;
  auto line = [&](double x0, double z0, double x1, double z1) {
    lift += 0.004;
    box(out, (x0 + x1) / 2, y + 0.06 + lift, (z0 + z1) / 2, jsMax(0.07, std::fabs(x1 - x0) / 2), 0.01, jsMax(0.07, std::fabs(z1 - z0) / 2), B::LINE, FIXED);
  };
  const double hl = L / 2;
  const double hw = W / 2;
  line(-hl, -hw, hl, -hw); line(-hl, hw, hl, hw); line(-hl, -hw, -hl, hw); line(hl, -hw, hl, hw); line(0, -hw, 0, hw);
  for (double s : {-1.0, 1.0}) {
    line(s * hl, -20.16, s * (hl - 16.5), -20.16); line(s * hl, 20.16, s * (hl - 16.5), 20.16); line(s * (hl - 16.5), -20.16, s * (hl - 16.5), 20.16);
    line(s * hl, -9.16, s * (hl - 5.5), -9.16); line(s * hl, 9.16, s * (hl - 5.5), 9.16); line(s * (hl - 5.5), -9.16, s * (hl - 5.5), 9.16);
    for (double g : {-3.66, 3.66}) box(out, s * hl, y + 1.22, g, 0.06, 1.22, 0.06, B::LINE, FIXED);
    box(out, s * hl, y + 2.44, 0, 0.06, 0.06, 3.72, B::LINE, FIXED);
    box(out, s * (hl + 1.5), y + 1.1, 0, 0.02, 1.1, 3.66, {0.8, 0.8, 0.78}, FIXED);
  }
  const double R = 9.15;
  for (int i = 0; i < 32; i++) {
    const double a0 = ((double)i / 32) * M_PI * 2;
    const double a1 = ((double)(i + 1) / 32) * M_PI * 2;
    const double yc = y + 0.13;
    auto p = [&](double a, double r) -> V3 { return {jsCos(a) * r, yc, jsSin(a) * r}; };
    B::quadN(out, {{p(a0, R - 0.06), p(a0, R + 0.06), p(a1, R + 0.06), p(a1, R - 0.06)}}, {0, 1, 0}, B::LINE);
  }
}

// shell.ts:71 a triangle seen from both sides
inline void sail(MeshBuilder& out, const V3& a, const V3& b, const V3& c, const Rgb& col, double tag = FIXED) {
  const V3 u = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  const V3 v = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
  const V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  B::quadN(out, {{a, b, c, c}}, n, col, tag);
  B::quadN(out, {{a, b, c, c}}, {-n[0], -n[1], -n[2]}, col, tag);
}

inline double clampC(double v, double lo, double hi) { return jsMin(jsMax(v, lo), hi); }  // shell.ts:14
inline const Rgb CONC = {0.8, 0.8, 0.77};  // charlety.ts:27
inline const Rgb CONC_DK = {0.7, 0.7, 0.67};
inline const Rgb GLASS = {0.15, 0.19, 0.22};
inline const Rgb SEAT = {0.56, 0.57, 0.59};
inline const Rgb SEAT2 = {0.49, 0.5, 0.52};
inline const Rgb ROOF = {0.78, 0.79, 0.78};
inline const Rgb SOFFIT = {0.24, 0.25, 0.27};
inline const Rgb STEEL = {0.3, 0.32, 0.34};
inline const Rgb WHITE = {0.93, 0.93, 0.92};
inline const Rgb TRACK = {0.13, 0.33, 0.6};
inline const Rgb APRON = {0.17, 0.33, 0.24};
inline double smooth(double a, double b, double v) {  // :40
  const double t = clampC((v - a) / (b - a), 0, 1);
  return t * t * (3 - 2 * t);
}
inline Sup lerpS(const Sup& a, const Sup& b, double f) { return {a.a + (b.a - a.a) * f, a.b + (b.b - a.b) * f, a.n + (b.n - a.n) * f}; }  // :44
}  // namespace charlety_ts

// :46
inline void stadeCharlety(MeshBuilder& out, const Fit& fit) {
  using namespace charlety_ts;
  const double conc = surfaceTag("concrete");
  const double metal = surfaceTag("metal");
  const double glass = surfaceTag("glass");
  const double A = clampC(fit.hx, 60, 115);
  const double Bz = clampC(fit.hz, 45, 95);
  const double kx = A / 110;
  const double kz = Bz / 92;
  auto S = [&](double a, double b, double n) -> Sup { return {a * kx, b * kz, n}; };
  const double g = B::groundMid(fit);
  auto rise = [&](double th) -> double { return smooth(0.38, 0.86, std::fabs(jsSin(th))); };
  auto rimY = [&](double th) -> double { return g + 15 + 16 * rise(th); };

  // :58 the floor
  const Sup trackIn = S(80, 38.5, 3.6);
  const Sup trackOut = S(90, 48.5, 3.4);
  const Sup foot = S(93, 52, 3.2);
  const double y = g + 0.4;
  const Track trk = {trackIn, trackOut, TRACK, 8};
  footballPitch(out, y, 105 * jsMin(kx, 1), 68 * jsMin(kz, 1), nullptr, &trk);
  B::BandOpts o72; o72.segs = 72;
  B::band(out, trackOut, y - 0.01, foot, y - 0.01, B::UP, [&](int, double) { return APRON; }, o72);
  auto bo = [&](int segs, double tag) { B::BandOpts o; o.segs = segs; o.tag = tag; return o; };

  // :66 the seats
  B::band(out, foot, y, foot, g + 2.2, B::IN, [&](int, double) { return CONC_DK; }, bo(96, conc));
  const Sup lowTop = S(101, 62, 2.9);
  const int rows = 6;
  for (int r = 0; r < rows; r++) {
    B::band(out, lerpS(foot, lowTop, (double)r / rows), g + 2.2 + (8.6 * r) / rows, lerpS(foot, lowTop, (double)(r + 1) / rows), g + 2.2 + (8.6 * (r + 1)) / rows, B::IN, [&](int, double) { return r % 2 ? SEAT : SEAT2; }, bo(96, FIXED));
  }
  const Sup upFoot = S(102.5, 64, 2.85);
  B::band(out, lowTop, g + 10.8, upFoot, g + 10.8, B::UP, [&](int, double) { return CONC; }, bo(96, conc));
  B::band(out, upFoot, g + 10.8, upFoot, g + 13, B::IN, [&](int, double) { return GLASS; }, bo(96, glass));
  const Sup rim = S(107.5, 86, 2.5);
  for (int r = 0; r < rows; r++) {
    const double f0 = (double)r / rows;
    const double f1 = (double)(r + 1) / rows;
    B::band(out, lerpS(upFoot, rim, f0), [&, f0](double th) { return g + 13 + (rimY(th) - g - 13) * f0; }, lerpS(upFoot, rim, f1), [&, f1](double th) { return g + 13 + (rimY(th) - g - 13) * f1; }, B::IN, [&](int, double) { return r % 2 ? SEAT : SEAT2; }, bo(96, FIXED));
  }

  // :82 the outer wall
  const Sup wall = S(110, 92, 2.5);
  B::band(out, rim, rimY, wall, rimY, B::UP, [&](int, double) { return CONC; }, bo(96, conc));
  B::band(out, wall, g - 0.5, wall, g + 4.6, B::OUT, [&](int, double) { return GLASS; }, bo(96, glass));
  B::band(out, wall, g + 4.6, wall, rimY, B::OUT, [&](int, double) { return CONC_DK; }, bo(96, conc));
  const int fins = 92;
  for (double th : evenly(wall, fins)) {
    const V3 p = supAt(wall, th, 0);
    const double l = jsOr1(jsHypot({p[0], p[2]}));
    const double dx = p[0] / l;
    const double dz = p[2] / l;
    const double r = l;
    const double top = rimY(th) + 0.5;
    const std::vector<Section> secs = {Section{SecPt{r - 0.1, g + 4.2}, SecPt{r + 1.5, g + 4.2}}, Section{SecPt{r - 0.1, top}, SecPt{r + 1.5, top}}};
    fin(out, secs, dx, dz, 0.9, CONC, conc);
  }
  const Sup deck = S(112.5, 94.5, 2.5);
  B::band(out, wall, g + 4.5, deck, g + 4.5, B::UP, [&](int, double) { return CONC; }, bo(96, conc));
  B::band(out, wall, g + 4.5, deck, g + 4.5, B::DOWN, [&](int, double) { return CONC_DK; }, bo(96, conc));
  B::band(out, deck, g + 3.9, deck, g + 4.5, B::OUT, [&](int, double) { return WHITE; }, bo(96, conc));

  // :100 the two long roofs
  const double span = 0.98;
  const Sup back = S(108.5, 88, 2.5);
  const Sup lip = S(103, 67, 2.75);
  for (double c : {-M_PI / 2, M_PI / 2}) {
    B::BandOpts o = bo(28, FIXED); o.th0 = c - span; o.th1 = c + span;
    B::BandOpts om = o; om.tag = metal;
    auto yB = [&](double th) -> double { return rimY(th) + 6.5 - 5 * (1 - rise(th)); };
    auto yL = [&](double th) -> double { return rimY(th) + 9.5 - 5 * (1 - rise(th)); };
    B::band(out, back, yB, lip, yL, B::UP, [&](int, double) { return ROOF; }, om);
    B::band(out, back, [&](double th) { return yB(th) - 0.25; }, lip, [&](double th) { return yL(th) - 0.25; }, B::DOWN, [&](int, double) { return SOFFIT; }, om);
    B::band(out, lip, [&](double th) { return yL(th) - 0.7; }, lip, yL, B::OUT, [&](int, double) { return WHITE; }, om);
    B::band(out, back, [&](double th) { return yB(th) - 0.7; }, back, yB, B::OUT, [&](int, double) { return ROOF; }, om);
    for (int i = 0; i <= 14; i++) {
      const double th = c - span + (2 * span * i) / 14;
      const V3 pb = supAt(back, th, yB(th) - 0.2);
      const V3 pr = supAt(rim, th, rimY(th));
      strut(out, pr, pb, 0.5, 0.5, STEEL, metal, false);
      strut(out, pb, supAt(lip, th, yL(th) + 0.25), 0.3, 0.4, STEEL, metal, false);
    }
  }

  // :124 the four masts
  const double mastTop = g + 60;
  for (double th : {0.6, M_PI - 0.6, M_PI + 0.6, -0.6}) {
    const V3 m = supAt(S(113, 90, 2.5), th, g);
    prism(out, m[0], m[2], g - 0.5, mastTop, 1.15, 10, WHITE, metal, 0.42);
    const double l = jsOr1(jsHypot({m[0], m[2]}));
    const double ix = -m[0] / l;
    const double iz = -m[2] / l;
    box(out, m[0] + ix * 0.9, mastTop + 0.8, m[2] + iz * 0.9, 2.5, 1.5, 2.5, WHITE, metal);
    box(out, m[0] + ix * 2.2, mastTop + 0.8, m[2] + iz * 2.2, 2.2, 1.25, 2.2, {1, 0.98, 0.9}, EMIT);
    const V3 apex = {m[0], g + 42, m[2]};
    const double sign = jsSin(th) > 0 ? 1 : -1;
    const double c = sign * M_PI / 2;
    const double end = c + (th > -M_PI / 2 && th < M_PI / 2 ? -sign : sign) * span;
    const V3 onRoof = supAt(back, end, rimY(end) + 2);
    const V3 onRim = supAt(rim, th + (end - th) * 0.15, rimY(th));
    const V3 low = supAt(lip, end, rimY(end) + 4.6);
    sail(out, apex, onRoof, onRim, WHITE, metal);
    sail(out, apex, low, onRoof, {0.88, 0.88, 0.87}, metal);
    strut(out, apex, onRoof, 0.14, 0.14, STEEL, metal, false);
  }

  // :147 the scoreboard
  const V3 sb = supAt(rim, M_PI, rimY(M_PI));
  box(out, sb[0], rimY(M_PI) + 3.6, 0, 0.5, 3.8, 9, {0.05, 0.05, 0.06}, glass);
  box(out, sb[0] + 0.3, rimY(M_PI) + 0.8, 0, 0.8, 1.1, 2, CONC_DK, conc);
}

}  // namespace lmt30
}  // namespace geo
