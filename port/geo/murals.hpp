// murals.hpp — wall paintings (new here; the TS game has none): a generic building's blank side wall that meets a street front and has open ground before it may carry one of the
// pictures of public/murals (tools/murals-gen.py makes them, tools/murals-pack.py packs them). One MeshBuilder per picture; ground_port.h draws them as "mural:<n>".
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "building_ivy.hpp"
#include "mesh_builder.hpp"
#include "tune.hpp"

namespace geo { namespace murals {
TUNE(double, MURAL_RATE, 0.004);       // the share of fit walls that are painted, anywhere
TUNE(double, MURAL_RATE_HOT, 0.05);   // ... in the painted quarters below
TUNE(double, MURAL_MIN_W, 5.0); TUNE(double, MURAL_MIN_H, 4.5); TUNE(double, MURAL_MAX_H, 15.0);
TUNE(double, MURAL_CLEAR, 7.0);       // open ground before the wall, m
TUNE(double, MURAL_ABOVE, 1.4);      // over a lower neighbour's roof: clear of its parapet
TUNE(double, MURAL_LIFT, 0.17); TUNE(double, MURAL_CROP, 1.35);   // off the wall, past its window sills (the edges are closed); how much of a picture may be cut away to fill its wall
struct Hot { double lat, lon, r; };
inline const std::vector<Hot>& hots() { static const std::vector<Hot> h{
  {37.7599, -122.4168, 900}, {37.7525, -122.4120, 700}, {37.7820, -122.4170, 500}, {37.7690, -122.4480, 500}, {37.7950, -122.4070, 400}, {37.7760, -122.4100, 600},   // Mission, 24th Street, Tenderloin, Haight, Chinatown/North Beach, SoMa
  {48.8700, 2.3830, 800}, {48.8300, 2.3650, 900}, {48.8880, 2.3780, 700}, {48.8640, 2.3780, 500}, {48.8270, 2.3500, 500}, {48.8860, 2.3440, 500}}; return h; }   // Belleville, 13e, Ourcq, Oberkampf, Butte aux Cailles, Montmartre
struct Shape { double aspect; std::vector<int> pics; };
inline const std::vector<Shape>& shapes() { static const std::vector<Shape> s = [] {   // murals-gen.py's order
    std::vector<Shape> v{{1.0, {}}, {1.5, {}}, {2.0 / 3.0, {}}}; auto add = [&](int k, int a, int b) { for (int i = a; i < b; i++) v[(size_t)k].pics.push_back(i); };
    add(0, 0, 8); add(1, 8, 16); add(2, 16, 24); add(0, 24, 44); add(1, 44, 60); add(2, 60, 72); add(0, 72, 84); add(1, 84, 94); add(2, 94, 100); return v; }(); return s; }

using Out = std::map<int, MeshBuilder>;
/** `hot`: this building stands in a painted quarter. `topAt(x, z)`: how high the buildings there reach (absolute; -1e9: none). A wall with open ground before it is painted from its foot, one
 *  that rises above a lower neighbour from that roof up. */
inline void paint(Out& out, double id, const std::vector<P2>& ring, double y, double height, bool hot, const std::function<bool(int)>& streetOf,
                  const std::function<double(double, double)>& groundAt, const std::function<double(double, double)>& topAt) {
  if (height < MURAL_MIN_H + 1.2 || ivy::hash01(id, 211) >= (hot ? MURAL_RATE_HOT : MURAL_RATE)) return;
  const int n = (int)ring.size(); int best = -1; double bs = 0, foot = 0, room = 0, L = 0; const double top = y + height;
  for (int i = 0; i < n; i++) {
    const P2 &a = ring[(size_t)i], &b = ring[(size_t)((i + 1) % n)]; const double l = std::hypot(b.x - a.x, b.z - a.z);
    if (l < MURAL_MIN_W || streetOf(i) || !(streetOf((i + n - 1) % n) || streetOf((i + 1) % n))) continue;
    const double nx = (b.z - a.z) / l, nz = -(b.x - a.x) / l; double by = -1e9, far = -1e9;
    for (double t : {0.1, 0.5, 0.9}) { const double x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;
      for (double d : {0.6, 2.0, MURAL_CLEAR * 0.5}) by = std::max(by, topAt(x + nx * d, z + nz * d)); far = std::max(far, topAt(x + nx * MURAL_CLEAR, z + nz * MURAL_CLEAR)); }
    const double g = std::max(y, std::max(groundAt(a.x + nx, a.z + nz), groundAt(b.x + nx, b.z + nz)));
    const bool above = by > g + 1; if (far > (above ? by + 2 : g + 1)) continue;
    const double f = above ? by + MURAL_ABOVE : g + (height > 9 ? 1.6 : 0.5), r = top - 0.6 - f; if (r < MURAL_MIN_H - 0.5) continue;
    const double s = std::min(l, 18.0) * std::min(r, (double)MURAL_MAX_H); if (s > bs) { best = i; bs = s; foot = f; room = r; L = l; }
  }
  if (best < 0) return;
  const P2 &a = ring[(size_t)best], &b = ring[(size_t)((best + 1) % n)]; const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
  static const bool LOG = std::getenv("GP_MURALLOG") != nullptr; if (LOG) std::fprintf(stderr, "mural x=%.0f z=%.0f y=%.0f w=%.0f h=%.0f facing=%.0f\n", (a.x + b.x) / 2, (a.z + b.z) / 2, foot, L, room, std::fmod(std::atan2(nx, nz) * 57.29578 + 360, 360));
  double H = std::min(room, (double)MURAL_MAX_H), W = L - 0.7; const double as = W / H;
  int k = 0; for (int q = 1; q < 3; q++) if (std::fabs(std::log(as / shapes()[(size_t)q].aspect)) < std::fabs(std::log(as / shapes()[(size_t)k].aspect))) k = q;
  const Shape& S = shapes()[(size_t)k]; const double lim = MURAL_CROP;
  if (as > S.aspect * lim) W = H * S.aspect * lim; else if (as < S.aspect / lim) H = W / S.aspect * lim;
  const double u = std::min(1.0, (W / H) / S.aspect) * 0.5 * 0.97, v = std::min(1.0, S.aspect / (W / H)) * 0.5 * 0.97;   // (0.97: the picture's own ragged edge stays off the wall)
  const int pic = S.pics[(size_t)(ivy::hash01(id, 223) * (double)S.pics.size()) % S.pics.size()];
  const double c = L * 0.5, w0 = c - W / 2, w1 = c + W / 2, lo = foot + (room - H) * 0.35, hi = lo + H, o = MURAL_LIFT;
  auto P = [&](double w, double h) { return V3{a.x + tx * w + nx * o, h, a.z + tz * w + nz * o}; };
MeshBuilder& m = out[pic]; m.quad({{P(w0, lo), P(w1, lo), P(w1, hi), P(w0, hi)}}, {nx, 0, nz}, {{{0.5 - u, 0.5 + v}, {0.5 + u, 0.5 + v}, {0.5 + u, 0.5 - v}, {0.5 - u, 0.5 - v}}}, {1, 1, 1}, 0);
  auto B = [&](double w, double h) { return V3{a.x + tx * w, h, a.z + tz * w}; }; const std::array<V2, 4> E{{{0.5 - u, 0.5 - v}, {0.5 - u, 0.5 - v}, {0.5 - u, 0.5 - v}, {0.5 - u, 0.5 - v}}};
  m.quad({{B(w0, lo), P(w0, lo), P(w0, hi), B(w0, hi)}}, {-tx, 0, -tz}, E, {1, 1, 1}, 0); m.quad({{P(w1, lo), B(w1, lo), B(w1, hi), P(w1, hi)}}, {tx, 0, tz}, E, {1, 1, 1}, 0);
  m.quad({{P(w0, hi), P(w1, hi), B(w1, hi), B(w0, hi)}}, {0, 1, 0}, E, {1, 1, 1}, 0); m.quad({{B(w0, lo), B(w1, lo), P(w1, lo), P(w0, lo)}}, {0, -1, 0}, E, {1, 1, 1}, 0);
}
}}  // namespace geo::murals
