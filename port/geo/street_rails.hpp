// street_rails.hpp — src/render/street-rails.ts streetRailsLayer: the track the trams and trains run on, per tile. Tram track lies flush in the street (a cable car's has the slot between), heavy rail on its
// own ballast with sleepers; the Montmartre funicular's on its incline. TS names kept. Port only: rails have sides, the ballast has shoulders, and track on a raised deck (railDeck draws only the deck) has rails too.
#pragma once
#include "tune.hpp"
#include <functional>
#include <vector>
#include "jsnum.hpp"
#include "landmarks/models.hpp"
#include "package.hpp"
#include "tile.hpp"

namespace geo {
namespace streetrails {
inline const Rgb STEEL{0.62, 0.63, 0.64}, SLOT{0.1, 0.1, 0.1}, BALLAST{0.44, 0.42, 0.39}, SLEEPER{0.3, 0.26, 0.22}, OVERGROWN{0.36, 0.42, 0.28}, RUST{0.4, 0.3, 0.24};   // OVERGROWN, RUST: a line nothing runs on (the Petite Ceinture)
TUNE(double, STEP_M, 4); TUNE(double, SLEEPER_GAP, 0.7); TUNE(double, TRAM_LIFT, 0.195); TUNE(double, HEAVY_LIFT, 0.34); TUNE(double, BED_LIFT, 0.08); TUNE(double, SLEEPER_LIFT, 0.2); TUNE(double, DECK_LIFT, 0.12); TUNE(double, SHOULDER_M, 0.7);
using Ground = std::function<double(double, double)>; using In = std::function<bool(double, double)>;

/** a line's pieces of at most STEP_M inside the tile: fn(a, b, across x, across z, share along the segment at a, at b, segment) */
template <class F> inline void pieces(const std::vector<XZ>& pts, const In& in, F fn) {
  for (size_t i = 1; i < pts.size(); i++) {
    const XZ a = pts[i - 1], b = pts[i]; const double L = jsHypot({b.x - a.x, b.z - a.z}); if (L < 0.05) continue;
    const int n = (int)std::max(1.0, std::ceil(L / STEP_M)); const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    for (int k = 0; k < n; k++) { const double t0 = (double)k / n, t1 = (double)(k + 1) / n; const XZ p{a.x + (b.x - a.x) * t0, a.z + (b.z - a.z) * t0}, q{a.x + (b.x - a.x) * t1, a.z + (b.z - a.z) * t1}; if (in((p.x + q.x) / 2, (p.z + q.z) / 2)) fn(p, q, nx, nz, t0, t1, i); }
  }
}
/** one band between the offsets o0 and o1 (metres to the right of the line), at y0 over the ground on the o0 side and y1 on the o1 side */
template <class Y> inline void band(MeshBuilder& out, const XZ& p, const XZ& q, double nx, double nz, double o0, double o1, double y0, double y1, const Rgb& c, double kind, Y y) {
  auto P = [&](const XZ& r, double o, double up, bool far) -> V3 { const double x = r.x + nx * o, z = r.z + nz * o; return {x, y(x, z, far) + up, z}; };
  const double w = o1 - o0, h = y1 - y0, l = jsHypot({w, h}); V3 n{-nx * h / l, w / l, -nz * h / l}; if (n[1] < 0 || w == 0) n = {nx * (o0 < 0 ? -1.0 : 1.0), 0, nz * (o0 < 0 ? -1.0 : 1.0)};
  out.quad({{P(p, o0, y0, false), P(q, o0, y0, true), P(q, o1, y1, true), P(p, o1, y1, false)}}, n, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, kind);
}
/** the two rails (and the cable's slot), their feet `foot` under their heads */
template <class Y> inline void rails(MeshBuilder& out, const XZ& p, const XZ& q, double nx, double nz, double gauge, double lift, double foot, const Rgb& c, bool cable, Y y) {
  static const double metal = surfaceTag("metal"); constexpr double HALF = 0.04;
  for (int s : {-1, 1}) { const double m = s * gauge / 2; band(out, p, q, nx, nz, m - HALF, m + HALF, lift, lift, c, metal, y);
    if (foot > 0) for (int e : {-1, 1}) { const double o = m + e * HALF; auto P = [&](const XZ& r, double up, bool far) -> V3 { const double x = r.x + nx * o, z = r.z + nz * o; return {x, y(x, z, far) + up, z}; }; out.quad({{P(p, lift - foot, false), P(q, lift - foot, true), P(q, lift, true), P(p, lift, false)}}, {nx * e, 0, nz * e}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, RUST, 0); } }
  if (cable) band(out, p, q, nx, nz, -0.03, 0.03, lift, lift, SLOT, 0, y);
}
/** sleepers across a heavy line: a short dark bar every SLEEPER_GAP, lying in the ballast under the rails */
inline void sleepers(MeshBuilder& out, const std::vector<XZ>& pts, const Ground& ground, const In& in) {
  double carry = 0;
  for (size_t i = 1; i < pts.size(); i++) {
    const XZ a = pts[i - 1], b = pts[i]; const double L = jsHypot({b.x - a.x, b.z - a.z}); if (L < 0.05) continue; const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
    for (double d = carry; d < L; d += SLEEPER_GAP) {
      const double cx = a.x + ux * d, cz = a.z + uz * d; if (!in(cx, cz)) continue;
      auto P = [&](double o, double t) -> V3 { const double x = cx + uz * o + ux * t, z = cz - ux * o + uz * t; return {x, ground(x, z) + SLEEPER_LIFT, z}; };
      out.quad({{P(-1.3, -0.13), P(1.3, -0.13), P(1.3, 0.13), P(-1.3, 0.13)}}, {0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, SLEEPER, 0);
    }
    carry = std::fmod(carry - L, SLEEPER_GAP); if (carry < 0) carry += SLEEPER_GAP;
  }
}
/** the tile's track at grade, on its decks and the funicular's. bed: where a main line lies (Paris: under a street's corridor, not draped over it) */
inline void streetRails(MeshBuilder& out, const std::vector<PackedRail>& all, const Ground& street, const Ground& bed, const In& in) {
  for (const PackedRail& r : all) {
    const std::vector<XZ> pts = unpackPoints(r.points); if (pts.size() < 2) continue; const double gauge = r.cable ? 1.067 : 1.435; const Rgb& steel = r.disused ? RUST : STEEL;
    if (r.heights) {
      const std::vector<double>& h = *r.heights; if (h.size() < pts.size()) continue; size_t seg = 1; double t0 = 0, t1 = 0; auto y = [&](double, double, bool far) { return h[seg - 1] + (h[seg] - h[seg - 1]) * (far ? t1 : t0); };
      pieces(pts, in, [&](const XZ& p, const XZ& q, double nx, double nz, double a, double b, size_t i) { seg = i; t0 = a; t1 = b; if (r.funicular) { band(out, p, q, nx, nz, -1.4, 1.4, 0.1, 0.1, BALLAST, 0, y); rails(out, p, q, nx, nz, 1.0, 0.3, 0.2, STEEL, false, y); } else rails(out, p, q, nx, nz, gauge, DECK_LIFT, DECK_LIFT, steel, false, y); });
      continue;
    }
    if (r.kind != "tram" && r.kind != "rail" && r.kind != "subway") continue;
    const bool heavy = r.kind != "tram"; const Ground& g = heavy ? bed : street; auto y = [&](double x, double z, bool) { return g(x, z); }; const Rgb& stone = r.disused ? OVERGROWN : BALLAST;
    pieces(pts, in, [&](const XZ& p, const XZ& q, double nx, double nz, double, double, size_t) {
      if (heavy) { band(out, p, q, nx, nz, -2.0, 2.0, BED_LIFT, BED_LIFT, stone, 0, y); band(out, p, q, nx, nz, -2.0 - SHOULDER_M, -2.0, -0.1, BED_LIFT, stone, 0, y); band(out, p, q, nx, nz, 2.0, 2.0 + SHOULDER_M, BED_LIFT, -0.1, stone, 0, y); }
      rails(out, p, q, nx, nz, gauge, heavy ? HEAVY_LIFT : TRAM_LIFT, heavy ? HEAVY_LIFT - BED_LIFT : 0, steel, r.cable, y); });
    if (heavy) sleepers(out, pts, bed, in);
  }
}
}  // namespace streetrails
}  // namespace geo
