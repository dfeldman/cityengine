// surfaces/surface.hpp — one thing that can be stood on, or that opens the ground: a plaza, a hole, a deck, a tunnel. A polygon with a
// plane, or a ribbon with a height at each corner of its line. Frame: x east, z north, y up, metres. The why and the plan: runtime/SURFACES.md.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace geo {
namespace surfaces {

/** plaza: the ground itself, made even. hole: its floor. deck: over the ground. tunnel: under it. The numbers are those of post/surfaces.bin. */
enum class Kind : uint8_t { Plaza = 0, Hole = 1, Deck = 2, Tunnel = 3 };

struct Road { float ax, az, bx, bz, reach, ya, yb; };   // a carriageway a plaza meets; reach: its half width with the pavement; ya, yb: its height at both ends

struct Surface {
  Kind kind = Kind::Plaza;
  bool ribbon = false, wall = false;       // wall: a house on a deck, y its roof, thick its height: nobody stands inside
  int tag = 0;                             // the caller's own word for what it is made of (ride::Footing)
  int64_t id = 0;                          // the map's, or a hash of the hand list's name
  double x = 0, z = 0;                     // what the places below are measured from
  double a = 0, b = 0, c = 0;              // the plane: a + b * (px - x) + c * (pz - z)
  double thick = 0, clear = 0;             // of a deck; free height over the floor of a tunnel, 0: open
  double half = 0;                         // a ribbon's half width
  std::vector<std::vector<float>> rings;   // x, z, x, z ...; inside: an odd number of rings. A ribbon's line is the first
  std::vector<float> heights;              // a ribbon's
  std::vector<Road> roads;
  double x0 = 0, x1 = 0, z0 = 0, z1 = 0;   // its box, in the city's frame

  double plane(double px, double pz) const { return a + b * (px - x) + c * (pz - z); }

  void box() {
    x0 = z0 = 1e18; x1 = z1 = -1e18;
    for (const auto& r : rings) for (size_t i = 0; i + 1 < r.size(); i += 2) {
      x0 = std::min(x0, x + r[i] - half); x1 = std::max(x1, x + r[i] + half);
      z0 = std::min(z0, z + r[i + 1] - half); z1 = std::max(z1, z + r[i + 1] + half);
    }
  }
  bool near(double px, double pz, double reach) const { return px >= x0 - reach && px <= x1 + reach && pz >= z0 - reach && pz <= z1 + reach; }

  /** metres outside the polygon, 0 within; `most` or more: too far to matter */
  double outside(double px, double pz, double most) const {
    const double qx = px - x, qz = pz - z;
    bool in = false; double d2 = most * most;
    for (const auto& r : rings) for (size_t n = r.size(), i = 0, j = n - 2; i < n; j = i, i += 2) {
      const double ax = r[j], az = r[j + 1], bx = r[i], bz = r[i + 1];
      if ((bz > qz) != (az > qz) && qx < (ax - bx) * (qz - bz) / (az - bz) + bx) in = !in;
      d2 = std::min(d2, toLine(qx, qz, ax, az, bx, bz).first);
    }
    return in ? 0 : std::sqrt(d2);
  }

  /** past a ribbon's end its round cap goes on at its grade, but only downwards: held level it stood over the ground beyond like a ramp, and
   *  going on uphill it stood over the level street it runs into. t: the place along the last piece, in its lengths (below 0 or over 1: past it) */
  static double pastEnd(double t, double len, double rise) {
    if (len < 0.5) return 0;
    return std::min(0., (t < 0 ? t : t > 1 ? t - 1 : 0) * len * std::clamp(rise / len, -0.5, 0.5));
  }
  /** a lift's line: no wheel or foot rests on it */
  static bool isShaft(double rise, double len) { return std::fabs(rise) > 4 && std::fabs(rise) > 2 * len; }

  /** is a place on it, and how high does it lie there */
  bool covers(double px, double pz, double& y) const {
    if (!near(px, pz, 0)) return false;
    if (!ribbon) { if (outside(px, pz, 1e-6) > 0) return false; y = plane(px, pz); return true; }
    const auto& r = rings[0]; double best = half * half; bool got = false;
    for (size_t i = 0; i + 3 < r.size(); i += 2) {
      const auto [d2, t] = toLine(px - x, pz - z, r[i], r[i + 1], r[i + 2], r[i + 3]);
      if (d2 > best) continue;
      const double dx = r[i + 2] - r[i], dz = r[i + 3] - r[i + 1], len = std::hypot(dx, dz), rise = heights[i / 2 + 1] - heights[i / 2];
      if (isShaft(rise, len)) continue;
      best = d2; got = true; y = heights[i / 2] + rise * t;
      const bool first = i == 0 && t <= 0, last = i + 5 >= r.size() && t >= 1;
      if ((first || last) && len > 0) y += pastEnd(((px - x - r[i]) * dx + (pz - z - r[i + 1]) * dz) / (len * len), len, rise);
    }
    return got;
  }

  /** the squared distance to a line, and how far along it (0 to 1) the nearest place lies */
  static std::pair<double, double> toLine(double px, double pz, double ax, double az, double bx, double bz) {
    const double dx = bx - ax, dz = bz - az, l = dx * dx + dz * dz;
    const double t = l > 1e-12 ? std::clamp(((px - ax) * dx + (pz - az) * dz) / l, 0., 1.) : 0;
    const double ex = ax + dx * t - px, ez = az + dz * t - pz;
    return {ex * ex + ez * ez, t};
  }
};

}  // namespace surfaces
}  // namespace geo
