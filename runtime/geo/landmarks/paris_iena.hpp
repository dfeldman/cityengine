// landmarks/paris/palaces/iena.ts — iena (the Palais d'Iéna, Perret's concrete block round the rotunda on the Place d'Iéna: a colonnade
// of tall columns down both avenues, a deep cornice, flat roofs). Line-by-line; `// iena.ts:N`.
#pragma once
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace iena_ts {

// iena.ts:8-11 — constants (FIXED is the TS tag of the prisms; JS_PI is Math.PI)
constexpr double FIXED = 0;
constexpr double HX = 42.2;
constexpr double HZ = 56.8;
constexpr double JS_PI = 3.141592653589793;

// iena.ts:21-24 the street faces of way 79657345 in this frame, simplified
inline const Ring STREET = palaces::pts({42.2, 40.7, 32.3, 46.0, 17.1, 52.0, 7.9, 54.3, 0.3, 55.6, -6.5, 56.3, -16.8, 56.8, -16.8, 55.9, -29.1, 55.9, -29.0, 50.7,
  -42.1, 50.1, -42.1, -16.7, -41.6, -29.7, -42.0, -34.6, -42.1, -39.1, -41.2, -43.2, -39.7, -46.6, -37.2, -50.0, -34.0, -52.9, -30.4, -55.1,
  -26.8, -56.3, -22.6, -56.8, -18.4, -56.5, -14.7, -55.5, -10.9, -53.4, -8.1, -51.1, -6.2, -48.9, -4.2, -45.9, -2.1, -39.9, 0.3, -37.6, 2.8, -32.1,
  4.9, -31.0, 9.3, -25.6, 7.6, -24.5, 34.5, 15.7, 41.2, 25.6});

// iena.ts:25-27 the court's own faces, back to the start
inline const Ring COURT = palaces::pts({30.5, 32.7, 25.5, 25.3, 20.5, 28.6, -2.4, -5.8, 1.0, -8.2, 0.7, -11.7, -4.3, -8.7, -5.7, -9.4, -7.3, -7.9, -9.9, -6.2, -12.8, -5.1,
  -14.4, -4.7, -17.5, -4.5, -21.9, -4.9, -21.9, 37.3, -16.3, 37.2, -16.3, 39.7, -6.4, 38.5, 2.5, 36.7, 10.0, 34.6, 16.2, 31.9, 21.4, 35.5,
  29.8, 38.2, 31.9, 38.8, 38.9, 40.3});

// iena.ts:45 area (the signed area of a ring)
inline double area(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i];
    const P2 q = r[(i + 1) % r.size()];
    a += p.x * q.z - q.x * p.z;
  }
  return a / 2;
}

// iena.ts:51 draw
inline void draw(MeshBuilder& out) {
  // iena.ts:52-53
  const palaces::Pal p = palaces::palette("#cfc5b0", "#77746c");
  const Rgb concrete = p.stone;
  // iena.ts:54
  Ring ring = STREET;
  ring.insert(ring.end(), COURT.begin(), COURT.end());
  // iena.ts:55-56 the plan extruded
  palaces::Pal pe = p;
  pe.slate = shade(concrete, 0.82);
  palaces::ExtrudeOpts eo;
  eo.eaves = 20.4;
  eo.bay = 4.4;
  eo.win = 2.2;
  eo.rise = 0.4;
  eo.inset = 0.4;
  eo.dormers = false;
  eo.storeys = {palaces::Storey{0, 6.4, false, 0.8}, palaces::Storey{8.6, 6.6, false, 0.4}, palaces::Storey{17.8, 1.4, false, 0.3}};
  palaces::extrude(out, std::vector<Ring>{ring}, pe, eo);
  // iena.ts:57-59 the colonnade along every street face: the ring's outward side, columns at even steps along the run
  const double s = area(ring) > 0 ? 1 : -1;
  const Ring& run = STREET;
  double total = 0;
  for (size_t j = 1; j < run.size(); j++) {
    total = total + jsHypot({run[j].x - run[j - 1].x, run[j].z - run[j - 1].z});
  }
  // iena.ts:61-62
  const double n = jsRound(total / 4.4);
  const double step = total / n;
  // iena.ts:63-64
  int i = 0;
  double done = 0;
  // iena.ts:65-70 one column: a shaft and its base
  auto col = [&out, &concrete](P2 q, double nx, double nz) {
    const double x = q.x + nx * 1.5;
    const double z = q.z + nz * 1.5;
    prism(out, x, z, 0.6, 16.6, 0.42, 12, shade(concrete, 1.04), FIXED, 0.58);
    prism(out, x, z, 0, 0.6, 0.6, 12, shade(concrete, 0.95), FIXED);
  };
  // iena.ts:71-80 the columns, every 4.4 m along the run
  for (int k = 0; k <= n; k++) {
    const double want = k * step;
    while (i < static_cast<int>(run.size()) - 2 && done + jsHypot({run[i + 1].x - run[i].x, run[i + 1].z - run[i].z}) < want) {
      done += jsHypot({run[i + 1].x - run[i].x, run[i + 1].z - run[i].z});
      i++;
    }
    const EdgeAt e = edgeAt(run, i);
    const double u = jsMin(e.L, want - done);
    col(P2{e.a.x + e.tx * u, e.a.z + e.tz * u}, e.nx * s, e.nz * s);
  }
  // iena.ts:81-87 the deep cornice over the columns, edge by edge, the plinth they stand on
  for (int k = 0; k < static_cast<int>(run.size()) - 1; k++) {
    const EdgeAt e = edgeAt(run, k);
    const double h = s > 0 ? e.heading : e.heading + JS_PI;
    boxAlong(out, e.mid.x + e.nx * s * 1.3, 17.05, e.mid.z + e.nz * s * 1.3, e.L / 2 + 0.6, 0.45, 1.45, h, shade(concrete, 1.06));
    boxAlong(out, e.mid.x + e.nx * s * 1.3, 0.15, e.mid.z + e.nz * s * 1.3, e.L / 2 + 0.6, 0.15, 1.5, h, shade(concrete, 0.9));
  }
}

}  // namespace iena_ts

// iena.ts:41 iena
inline void iena(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, iena_ts::HX, iena_ts::HZ, [](MeshBuilder& q) { iena_ts::draw(q); });
}

}  // namespace geo
