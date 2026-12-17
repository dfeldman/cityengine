// lmT19: paris/batch6/roseraie.ts bagatelleRoseraie. Line-by-line; names in geo::lmt19::roseraie_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_batch3_parks.hpp"
#include "../roses.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt19 {
namespace roseraie_ts {
// roseraie.ts:24
struct Apse { double u, v, r, span, out; };
inline const Apse APSES[2] = {{35, -2, 18.9, 78, 1}, {-34, 0.5, 21.9, 74, -1}};
constexpr double BEARING = 222.4, POST_STEP = 3.4, WEEP_OUT = 0.9, KNOLL_H = 1.8, KNOLL_R = 5.2, KIOSK_R = 2.3;
inline const double PERGOLA[2][2] = {{48.867145, 2.243517}, {48.86685, 2.24379}};
struct Sq { double u, v, h; };
inline const Sq SQUARES[3] = {{0, -13, 4.3}, {0, -0.8, 4.3}, {0.4, 11.4, 4.3}};
inline const double KIOSK[2] = {48.867007, 2.244715};
constexpr double ORIGIN[2] = {48.8673, 2.2442};
constexpr double M_LAT = 111320;
// roseraie.ts:49
inline P2 enOf(const double (&ll)[2]) { return {(ll[1] - ORIGIN[1]) * M_LAT * jsCos((ORIGIN[0] * M_PI) / 180), (ll[0] - ORIGIN[0]) * M_LAT}; }
// roseraie.ts:53
inline P2 uvOf(double u, double v) {
  const double b = (BEARING * M_PI) / 180;
  return {u * jsSin(b) + v * jsCos(b), u * jsCos(b) - v * jsSin(b)};
}
// roseraie.ts:95 the kiosk
inline void kiosk(MeshBuilder& out, const P2& c, const std::function<double(double, double)>& g) {
  const double base = jsMin(jsMin(jsMin(jsMin(g(c.x, c.z), g(c.x + 3, c.z)), g(c.x - 3, c.z)), g(c.x, c.z + 3)), g(c.x, c.z - 3));
  const Rgb ROCK = hex("#6a6252"), STONE = hex("#b8ad96"), ZINC = hex("#5d6669"), PALE = hex("#c9c1a6"), GILT = {0.72, 0.56, 0.2};
  const double K = base + KNOLL_H;
  batch3_parks::crag(out, c.x, base - 0.4, c.z, KNOLL_R, KNOLL_H + 0.5, KNOLL_R * 0.92, 5.3, ROCK);
  const P2 d = uvOf(-1, 0);
  const double L = jsHypot({d.x, d.z}), ux = d.x / L, uz = d.z / L;
  for (int i = 0; i < 6; i++) {
    const double r = KNOLL_R + 0.6 - i * 0.55, y = base + ((i + 1) * KNOLL_H) / 6;
    const double px = c.x + ux * r, pz = c.z + uz * r;
    strut(out, {px - uz * 0.8, y - 0.09, pz + ux * 0.8}, {px + uz * 0.8, y - 0.09, pz - ux * 0.8}, 0.6, 0.18, shade(STONE, 0.85), surfaceTag("ashlar"), true);
  }
  prism(out, c.x, c.z, K - 0.5, K, KIOSK_R + 0.5, 8, shade(STONE, 0.9), surfaceTag("ashlar"));
  const double r = KIOSK_R;
  for (int i = 0; i < 8; i++) {
    const double a = ((i + 0.5) / 8) * M_PI * 2, b = ((i + 1.5) / 8) * M_PI * 2;
    const double x = c.x + jsCos(a) * r, z = c.z + jsSin(a) * r, xb = c.x + jsCos(b) * r, zb = c.z + jsSin(b) * r;
    block(out, x - 0.07, x + 0.07, z - 0.07, z + 0.07, K, K + 2.7, rose::TRELLIS);
    strut(out, {x, K + 0.85, z}, {xb, K + 0.85, zb}, 0.06, 0.06, rose::TRELLIS, 0, false);
    strut(out, {x, K + 2.45, z}, {xb, K + 2.45, zb}, 0.07, 0.36, PALE, 0, false);
    if (i % 2 == 0) rose::climber(out, x, K, z, rose::varietyOf(60 + i), 300 + i, 2.3, false);
  }
  prism(out, c.x, c.z, K + 2.65, K + 2.8, r + 0.75, 8, shade(ZINC, 1.05), surfaceTag("metal"));
  prism(out, c.x, c.z, K + 2.8, K + 3.9, r + 0.65, 8, ZINC, surfaceTag("metal"), 0.35);
  prism(out, c.x, c.z, K + 3.9, K + 4.3, 0.14, 6, GILT, surfaceTag("metal"), 0.03);
}
}  // namespace roseraie_ts

// roseraie.ts:60
inline void bagatelleRoseraie(MeshBuilder& out, const Fit& fit) {
  using namespace roseraie_ts;
  const std::function<double(double, double)> g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : (fit.grade ? *fit.grade : 0.0); };
  for (int ai = 0; ai < 2; ai++) {
    const Apse& a = APSES[ai];
    const double arc = (a.span * M_PI) / 90;
    const double n = jsMax(2, jsRound((arc * a.r) / POST_STEP));
    std::vector<V3> heads;
    for (int k = 0; k <= n; k++) {
      const double t = ((k / n) - 0.5) * arc;
      const P2 p = uvOf(a.u + a.out * jsCos(t) * a.r, a.v + jsSin(t) * a.r);
      const double y = g(p.x, p.z);
      const Rgb bloom = rose::varietyOf(ai * 5 + (k % 3));
      rose::climber(out, p.x, y, p.z, bloom, ai * 100 + k);
      heads.push_back({p.x, y + rose::ROSE.CLIMBER_H + 0.05, p.z});
    }
    for (size_t k = 1; k < heads.size(); k++) rose::swag(out, heads[k - 1], heads[k], rose::varietyOf(ai * 5 + 1));
  }
  rose::pergola(out, enOf(PERGOLA[0]), enOf(PERGOLA[1]), g, 77);
  for (int si = 0; si < 3; si++) {
    const Sq& s = SQUARES[si];
    const int du4[4] = {-1, 1, 1, -1}, dv4[4] = {-1, -1, 1, 1};
    for (int q = 0; q < 4; q++) {
      const int du = du4[q], dv = dv4[q];
      const P2 p = uvOf(s.u + du * (s.h + WEEP_OUT), s.v + dv * (s.h + WEEP_OUT));
      rose::standardRose(out, p.x, g(p.x, p.z), p.z, rose::varietyOf(40 + si * 2 + (du > 0 ? 1 : 0)), si * 9 + du + dv * 3, true);
    }
  }
  kiosk(out, enOf(KIOSK), g);
}
}  // namespace lmt19
}  // namespace geo
