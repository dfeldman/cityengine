// lmT2 shared helpers for the SF civic/venue ports: parts.ts edgeFacing, turned and bladeSign (geometry only; the signText side channel is a no-op).
#pragma once
#include <cmath>
#include <string>
#include "kit.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "church.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt2 {

// parts.ts:580 — which edge of the ring faces a bearing most squarely
inline int edgeFacing(const Ring& ring, double bearing = 180) {
  const double bx = jsSin((bearing * M_PI) / 180);
  const double bz = jsCos((bearing * M_PI) / 180);
  int best = 0;
  double score = -INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    const double s = ((b.z - a.z) / L) * bx + (-(b.x - a.x) / L) * bz + L * 0.02;
    if (s > score) { score = s; best = (int)i; }
  }
  return best;
}

// signs side channel: documented no-op (signage.hpp)
inline void signTextNoop(MeshBuilder&, const std::string&, double, double, double, double, const Rgb&) {}

// parts.ts:178
inline void turned(double ax, double az, double x, double z, double heading, double& ox, double& oz) {
  const double s = jsSin(heading);
  const double c = jsCos(heading);
  const double dx = x - ax;
  const double dz = z - az;
  ox = ax + dx * c + dz * s;
  oz = az - dx * s + dz * c;
}

struct BladeOpts { std::optional<Rgb> body, letters; std::optional<double> width, out, heading; };
// parts.ts:227
inline void bladeSign(MeshBuilder& out, double cx, double yTop, double z, double h, const std::string& name, const BladeOpts& opts = {}) {
  const Rgb body = opts.body ? *opts.body : Rgb{0.1, 0.12, 0.16};
  const Rgb letters = opts.letters ? *opts.letters : Rgb{1, 0.86, 0.4};
  const double w = opts.width ? *opts.width : 1.5;
  const double o = opts.out ? *opts.out : 1.2;
  const double a = opts.heading ? *opts.heading : 0;
  const double metal = surfaceTag("metal");
  auto put = [&](double u, double v, double oo, double hu, double hv, double ho, const Rgb& c, double tag) {
    double x, zz;
    turned(cx, z, cx + u, z + oo, a, x, zz);
    boxAlong(out, x, v, zz, hu, hv, ho, a, c, tag);
  };
  put(0, yTop - h / 2, o, w / 2, h / 2, 0.12, body, metal);
  for (const double sgn : {-1.0, 1.0}) {
    double tx, tz;
    turned(cx, z, cx, z + o + sgn * 0.14, a, tx, tz);
    SignTextOpts sto; sto.lit = true; sto.vertical = true; sto.heading = a;  // parts.ts:242
    signText(out, name, tx, yTop - h / 2, tz, jsMin(w * 0.62, h / (name.size() * 1.25)), letters, sto);
  }
  for (const double v : {yTop - 0.4, yTop - h + 0.4}) {
    double ax, az, bx, bz;
    turned(cx, z, cx, z, a, ax, az);
    turned(cx, z, cx, z + o, a, bx, bz);
    strut(out, V3{ax, v, az}, V3{bx, v, bz}, 0.06, 0.06, body, 0, false);
  }
  const double n = jsMax(4, jsRound(h / 0.8));
  for (int i = 0; i <= n; i++) {
    for (const double sgn : {-1.0, 1.0}) put(sgn * (w / 2 + 0.03), yTop - (i * h) / n, o, 0.05, 0.05, 0.12, Rgb{1, 0.9, 0.6}, EMIT);
  }
}

}  // namespace lmt2
}  // namespace geo
