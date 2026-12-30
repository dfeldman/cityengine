// lmT17: shared helper. V8 Math.sin past the jsSin port's range (|x| > 2^19*pi/2): same Cody-Waite reduction as paris_batch3_olympiades.hpp's
// jsSinHuge, kept here under its own name so no other agent's header is pulled in. Positive x only.
#pragma once
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_lmt17_common {

inline double sinHuge(double x) {
  static const double P[8] = {1.570770263671875, 2.6063062250614166e-05, 6.076561476220377e-11, 5.390219520728934e-15, 8.333679235349243e-20, 6.368190097923349e-25, 1.2706515401089227e-29, 4.3358109130080075e-35};
  const double fn = std::floor(x * 6.36619772367581382433e-01 + 0.5);
  double t = x;
  for (int k = 0; k < 3; k++) t = t - fn * P[k];
  double lo = 0;
  for (int k = 7; k >= 3; k--) lo = lo - fn * P[k];
  const double y0 = t + lo;
  const double y1 = (t - y0) + lo;
  const int n = (int)std::fmod(fn, 4.0);
  switch (n & 3) {
    case 0: return fdlibm::kSin(y0, y1, 1);
    case 1: return fdlibm::kCos(y0, y1);
    case 2: return -fdlibm::kSin(y0, y1, 1);
    default: return -fdlibm::kCos(y0, y1);
  }
}
// Math.sin for any positive argument
inline double sinJs(double x) { return x >= 8.0e5 ? sinHuge(x) : jsSin(x); }


// parts.ts:1267 railing(): the posts / solid / glass rail along a polyline (not in parts.hpp yet)
struct RailOpts {
  std::string kind = "posts";
  std::optional<double> height, spacing, thickness;
  std::optional<Rgb> colour, glass;
  std::string material;  // '' = concrete
};
inline void railing(MeshBuilder& out, const Ring& polyline, double y, const RailOpts& opts = {}) {
  if (polyline.size() < 2) return;
  const std::string& kind = opts.kind;
  const double h = jsMax(0.3, opts.height ? *opts.height : 1.05);
  const Rgb DARKRAIL{0.17, 0.18, 0.21};
  const double mtag = surfaceTag("metal");
  const double cap = 0.05;
  for (size_t i = 0; i + 1 < polyline.size(); i++) {
    const P2 a = polyline[i];
    const P2 b = polyline[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double heading = jsAtan2(tz, -tx);
    const P2 mid = {(a.x + b.x) / 2, (a.z + b.z) / 2};
    if (kind == "solid") {
      const double t = opts.thickness ? *opts.thickness : 0.22;
      boxAlong(out, mid.x, y + h / 2, mid.z, L / 2, h / 2, t / 2, heading, opts.colour ? *opts.colour : Rgb{0.74, 0.73, 0.7}, surfaceTag(!opts.material.empty() ? opts.material : "concrete"));
      continue;
    }
    boxAlong(out, mid.x, y + h - cap / 2, mid.z, L / 2, cap / 2, 0.045, heading, opts.colour ? *opts.colour : DARKRAIL, mtag);
    if (kind == "glass") {
      const double t = opts.thickness ? *opts.thickness : 0.03;
      boxAlong(out, mid.x, y + (h - cap) / 2 + 0.04, mid.z, L / 2 - 0.02, (h - cap) / 2 - 0.04, t / 2, heading, opts.glass ? *opts.glass : Rgb{0.56, 0.66, 0.7}, surfaceTag("glass"));
    }
    const double n = jsMax(1, jsRound(L / (opts.spacing ? *opts.spacing : 1.5)));
    for (int k = 0; k <= (int)n; k++) {
      const double u = (k / n) * L;
      boxAlong(out, a.x + tx * u, y + (h - cap) / 2, a.z + tz * u, 0.035, (h - cap) / 2, 0.035, heading, DARKRAIL, mtag);
    }
  }
}

}  // namespace sf_lmt17_common
}  // namespace geo
