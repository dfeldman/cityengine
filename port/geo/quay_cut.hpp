#pragma once
// quay_cut.hpp — PORT-ONLY, not Paris (24 December): the quay walls cut to what they hold. The baked list has two kinds: deck zones' walls (parapet set) and the river outline's plain ones, whose top was read from the
// street far behind: they stood up to 8 m free over the lower quay (owner: "way too high and thick, much taller than the people"); and every wall at the water got a street's parapet. Now, by the ground really there:
//   no top over the ground on the high side; a wall that holds nothing, or runs beside another one, is not drawn; at the water's edge of a lower quay a kerb, no parapet; a parapet stands at the wall's face, the thickness lies under the paving.
// Drawing only: the list itself, the ground at the walls and the rider's unseen limit at the water (free_world.hpp) stay as they were. GP_NOQUAYCUT=1: as before. Counted by tests/quay_shape.cpp.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>
#include "tune.hpp"
#include "wall_ground.hpp"
namespace geo {
namespace quaycut {
TUNE(bool, ON, true);
TUNE(double, PARAPET, 0.9);        // a street's parapet over the wall's top (with coping and cap 0.99 over the ground)
TUNE(double, CAP_UP, 0.03);        // the paving over the stone, above the ground
TUNE(double, COPING_HW, 0.25);
TUNE(double, KERB_H, 0.24); TUNE(double, KERB_W, 0.45);
TUNE(double, HOLDS, 0.4);          // a wall whose ground stands less than this over its foot holds nothing
TUNE(double, LOW_ALWAYS, 3.4);     // this little over the water: a kerb in any case (canals, ports)
TUNE(double, LOW_MOST, 5.8);       // and up to this where higher ground lies behind
TUNE(double, BEHIND, 45); TUNE(double, BEHIND_UP, 2.2); TUNE(double, ALONG, 12);
TUNE(double, TWIN, 3); TUNE(double, TWIN_TOP, 0.7); TUNE(double, TWIN_LOW, 0.6);
TUNE(double, FACE, 0.42);          // a deck zone's stone stands this far before its line (the ground ends 0 to 0.3 m before it), not WG_TOE's 1.1: the parapet meets the pavement, no strip of bare stone
TUNE(double, UNDER, -0.01);        // the paving over the stone lies this much under the ground (minus: over it): it shows only where the drawn ground has a hole behind the wall
TUNE(double, FOOTING, 0.12);       // where the river begins farther out than the face: a footing out to WG_TOE, this much over the water
TUNE(double, RAISE_LEAST, 0.12); TUNE(double, RAISE_MOST, 1.6); TUNE(double, RAISE_FLAT, 0.35);   // ground standing over the baked top, level behind the wall: the wall is raised to it (its parapet was sunk in the earth: gaps)
TUNE(double, RAISE_STREET, 4.5);
TUNE(double, STRIP_DEEP, 0.9); TUNE(double, STRIP_JUMP, 0.2); TUNE(double, STRIP_MOST, 3.4);   // a sunk strip between the wall and the pavement, this deep and at most this wide: paved over
TUNE(double, BED, 2.2);             // the bed of paving under the ground beside a parapet reaches this far from the wall's line
constexpr double PAVING[3] = {0.40, 0.39, 0.375};
inline bool on() { static const bool off = std::getenv("GP_NOQUAYCUT") != nullptr; return ON && !off; }

/** what became of each baked wall, for tests/quay_ends.cpp: K kerb, P parapet, O bare top, S stairs, s stray, h holds nothing, r in the river, t twin, m at a canal's mouth */
struct Drawn { size_t w; char what; double ax, az, bx, bz, ta, tb, low; };
inline thread_local std::vector<Drawn>* log = nullptr;
inline void say(size_t i, const QuayWall& w, char what, double ta, double tb) { if (log) log->push_back({i, what, w.ax, w.az, w.bx, w.bz, ta, tb, w.low}); }

/** the ground a wall holds at (x, z) of its line: two steps back on its high side */
template <class H> double held(H&& height, double x, double z, double nx, double nz) {
  double g = -1e9; for (double s : {1.2, 2.2}) g = std::max(g, (double)height(x + nx * s, z + nz * s)); return g;
}
/** the top at one place of its line: the ground it holds, neither over it nor sunk in it */
template <class H> double topAt(H&& height, double baked, double x, double z, double nx, double nz, bool street = false) {
  const double g = held(height, x, z, nx, nz); if (g <= baked + RAISE_LEAST) return std::min(baked, g);
  const double a = height(x + nx * 1.2, z + nz * 1.2), b = height(x + nx * 2.2, z + nz * 2.2), c = height(x + nx * 3.4, z + nz * 3.4);
  if (street && std::min(a, b) - baked < RAISE_STREET) return std::max(baked, std::min(a, b));   // a street's wall: its parapet never sinks in the ground beside it, level or not (it left open drops)
  return std::fabs(a - b) < RAISE_FLAT && std::fabs(c - b) < RAISE_FLAT && g - baked < RAISE_MOST ? std::min(a, b) : baked;
}
/** how far the paving reaches back from the wall's line: over its thickness, or over a sunk strip to the pavement behind it. low(x, z): a stair or a way runs down there */
template <class H, class W> double paved(H&& height, W&& low, double top, double x, double z, double ux, double uz, double half, double thick) {
  const double nx = uz, nz = -ux; double far = thick;
  for (double a : {-half * .9, 0., half * .9}) {
    const auto h = [&](double s) { return height(x + ux * a + nx * s, z + uz * a + nz * s) - top; }; if (h(thick + .3) > -STRIP_DEEP) continue;
    double s = thick + .3; while (s <= STRIP_MOST && h(s) < -.2) s += .2; if (s > STRIP_MOST || h(s + .4) < -.3 || h(s) - h(s - .4) < STRIP_JUMP) return thick;   // no pavement at the wall's height behind it
    for (double q = thick; q < s; q += .4) if (low(x + ux * a + nx * q, z + uz * a + nz * q)) return thick; far = std::max(far, s + .1);
  }
  return far;
}
/** higher ground behind: this is a lower quay (two of three places along the wall say so) */
template <class H> bool lowerQuay(H&& height, double x, double z, double ux, double uz, double top) {
  const double nx = uz, nz = -ux; int yes = 0;
  for (double a : {-ALONG, 0., (double)ALONG}) for (double s = 6; s <= BEHIND; s += 3) if (height(x + ux * a + nx * s, z + uz * a + nz * s) > top + BEHIND_UP) { yes++; break; }
  return yes >= 2;
}
/** another wall runs beside w and is the one to keep: a deck zone's before a plain one, else the deeper */
template <class H> bool twin(H&& height, double myTop, const std::vector<QuayWall>& ws, const std::vector<size_t>& near, size_t me) {
  const QuayWall& w = ws[me]; const double L = std::hypot(w.bx - w.ax, w.bz - w.az), ux = (w.bx - w.ax) / L, uz = (w.bz - w.az) / L; int in = 0;
  for (double t : {.15, .5, .85}) {
    const double x = w.ax + (w.bx - w.ax) * t, z = w.az + (w.bz - w.az) * t; bool hit = false;
    for (size_t i : near) {
      if (i == me) continue; const QuayWall& o = ws[i]; const double l = std::hypot(o.bx - o.ax, o.bz - o.az); if (l < .2) continue;
      const double vx = (o.bx - o.ax) / l, vz = (o.bz - o.az) / l; if (vx * ux + vz * uz < .75) continue;   // the same way round: the same side high
      const double s = (x - o.ax) * vx + (z - o.az) * vz, d = std::fabs((x - o.ax) * vz - (z - o.az) * vx); if (s < -.3 || s > l + .3 || d > TWIN || o.low > w.low + TWIN_LOW + (o.parapet ? .6 : 0)) continue;
      const bool deck = o.parapet.has_value(), mine = w.parapet.has_value(); if (mine && !deck) continue;
      if (deck == mine && (d < .05 || std::fabs(o.top - w.top) > TWIN_TOP || o.low > w.low + .05 || (std::fabs(o.low - w.low) <= .05 && i > me))) continue;
      { const double rx = o.ax + vx * std::clamp(s, 0., l), rz = o.az + vz * std::clamp(s, 0., l), t = topAt(height, o.top, rx, rz, vz, -vx); if (t < o.low + HOLDS || t < myTop - TWIN_TOP) continue; }   // the other one, as drawn, must stand as high: else dropping this one opens the drop (Ile Saint-Louis)
      hit = true; break;
    }
    in += hit;
  }
  return in >= (w.parapet ? 3 : 2);
}
}  // namespace quaycut
}  // namespace geo
