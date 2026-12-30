// stilts.hpp — a house that starts above the street (OSM min_height) and has nothing under it stands on something (port only; the TS let it hang in the air, a sheet of soffit). Where its outline is farther than HELD
// from any lower building there are round-cornered piers, a pace inside the edge, never on a way. tests/arch_check.cpp counts.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "mesh_builder.hpp"
#include "passage_solid.hpp"
#include "tune.hpp"

namespace geo {
namespace stilts {
TUNE(double, FROM, 2.3);       // a foot this high to this high over the ground is an open storey; higher is a bridge or a crown
TUNE(double, TO, 10.0);
TUNE(double, HELD, 3.0);       // so far a floor may reach out from what carries it
TUNE(double, BAY, 6.5);        // pier to pier
TUNE(double, PIER, 0.80);      // ... and its thickness
TUNE(double, INSIDE, 0.75);    // its middle from the edge
TUNE(double, CLEAR, 0.60);     // from a way's edge
TUNE(double, HEAD, 0.35);      // the beam under the edge: how deep
TUNE(double, SINK, 0.40);      // into the ground
struct Under { Ring ring; double foot = 0, top = 0; };
struct Plan { std::vector<P2> piers; long asked = 0, onWay = 0; };

inline double toRing(const Ring& r, double x, double z) { if (through::in(r, x, z)) return 0; through::Way w; for (const P2& p : r) w.p.push_back(p); w.p.push_back(r[0]); return through::toWay(w, x, z); }

/** where the piers stand. `under`: the other buildings near, `ways`: middle lines with their half widths */
inline Plan plan(const Ring& ring, double foot, const std::vector<Under>& under, const std::vector<through::Way>& ways) {
  Plan P; if (ring.size() < 3 || foot < FROM || foot > TO) return P; double turn = 0; for (size_t i = 0; i < ring.size(); i++) { const P2 &a = ring[i], &b = ring[(i + 1) % ring.size()]; turn += a.x * b.z - b.x * a.z; } const double s = turn > 0 ? 1 : -1;
  const auto put = [&](double x, double z) {
    for (const Under& u : under) if (u.foot < foot - 1 && u.top > foot - 1.5 && toRing(u.ring, x, z) < HELD) return; P.asked++;
    for (const through::Way& w : ways) if (through::toWay(w, x, z) < w.half + CLEAR + PIER / 2) { P.onWay++; return; }
    for (const P2& p : P.piers) if (std::hypot(p.x - x, p.z - z) < BAY * .45) return; P.piers.push_back({x, z}); };
  for (size_t i = 0; i < ring.size(); i++) { const P2 &a = ring[i], &b = ring[(i + 1) % ring.size()]; const double L = std::hypot(b.x - a.x, b.z - a.z); if (L < 2 * INSIDE + PIER) continue; const double dx = (b.x - a.x) / L, dz = (b.z - a.z) / L, nx = -dz * s, nz = dx * s; const int n = std::max(1, (int)std::lround((L - 2 * INSIDE) / BAY));
    for (int k = 0; k <= n; k++) { const double t = INSIDE + (L - 2 * INSIDE) * k / n, x = a.x + dx * t + nx * INSIDE, z = a.z + dz * t + nz * INSIDE; if (through::in(ring, x, z)) put(x, z); } }
  return P;
}

/** the piers, eight-sided, with a beam's head; grey as cast concrete against the wall's own colour */
template <class H> inline void build(MeshBuilder& out, const Plan& P, double top, const Rgb& wall, H&& ground) {
  const std::array<double, 3> c{wall[0] * .86, wall[1] * .86, wall[2] * .86};
  const through::Tool q{out, c, c, top - 3};
  for (const P2& p : P.piers) { const double y0 = ground(p.x, p.z) - SINK, y1 = top - HEAD, R = PIER / 2 / std::cos(M_PI / 8), R2 = PIER * .75;
    for (int i = 0; i < 8; i++) { const double u = (i + .5) * M_PI / 4, v = (i + 1.5) * M_PI / 4, m = (i + 1) * M_PI / 4; const auto at = [&](double r, double a, double y) { return V3{p.x + r * std::cos(a), y, p.z + r * std::sin(a)}; }; const V3 n{std::cos(m), 0, std::sin(m)};
      q.q({at(R, u, y0), at(R, v, y0), at(R, v, y1), at(R, u, y1)}, n, c); q.q({at(R2, u, y1), at(R2, v, y1), at(R2, v, top + .02), at(R2, u, top + .02)}, n, c); q.q({at(R, u, y1), at(R, v, y1), at(R2, v, y1), at(R2, u, y1)}, V3{0, -1, 0}, c); } }
}
}  // namespace stilts
}  // namespace geo
