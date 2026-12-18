// landmarks/paris/versailles/garden-structures.ts — the Bains d'Apollon grotto, the Encelade treillage and La Lanterne. Complete line-by-line port;
// `// garden-structures.ts:N` tags. Names live in geo::garden_structures_ts. `out.water.push` (falls, splashes) goes to MeshBuilder.water.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <set>
#include <vector>

#include "../jsnum.hpp"
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_batch3_parks.hpp"
#include "paris_lmt3_common.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace garden_structures_ts {

// garden-structures.ts:30
inline double hash(double a, double b) { const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453; return v - std::floor(v); }
// garden-structures.ts:32 boxAlong's heading for a box whose local x runs along (tx, tz)
inline double headingOf(double tx, double tz) { return jsAtan2(-tz, tx); }

// garden-structures.ts:37-55 GROTTO
struct Hole { double x, w, h, depth; };
struct Fall { double x, y, w; };
struct GrottoT {
  double half, front, back, peak, wing, course, step;
  double crag[3]; double vary;
  const char *rock, *moss, *dark;
  double recess, lean;
  Hole mouth; Hole niches[2]; Fall falls[4];
};
inline const GrottoT GROTTO = {16.5, -6.5, 8.5, 14, 5, 2, 2.8, {2, 1.7, 1.7}, 0.9, "#8b8475", "#6f7458", "#1e1b16", 3, 4.5,
                               {0, 8.5, 8.2, 7}, {{-10.5, 5.5, 6, 5}, {10.5, 5.5, 6, 5}},
                               {{-5.6, 10.5, 1.6}, {5.8, 10.2, 1.4}, {14.6, 5, 1}, {-14.2, 4.4, 0.8}}};

// garden-structures.ts:57
inline void versaillesBainsApollon(MeshBuilder& out, const Fit& fit) {
  using lmt3::tblock;
  const GrottoT& G = GROTTO;
  const double y = fit.grade.value_or(0);
  const Rgb ROCK = hex(G.rock), MOSS = hex(G.moss), DARK = hex(G.dark);
  auto H = [&](double x) -> double { return G.wing + (G.peak - G.wing) * jsMax(0, 1 - std::pow(std::fabs(x) / G.half, 1.6)); };
  const Hole holes[3] = {G.mouth, G.niches[0], G.niches[1]};
  auto holeAt = [&](double x) -> const Hole* { for (const Hole& o : holes) if (std::fabs(x - o.x) < o.w / 2) return &o; return nullptr; };
  auto faceZ = [&](double yy) -> double { return G.front + G.recess * 0.5 + (yy / G.peak) * G.lean; };
  const double rockTag = surfaceTag("rock");
  // garden-structures.ts:63 the cliff's body
  const int n = (int)jsRound((2 * G.half) / G.step);
  for (int i = 0; i < n; i++) {
    const double x0 = -G.half + i * G.step, x1 = x0 + G.step, xm = (x0 + x1) / 2, top = H(xm) - 0.8;
    const Hole* o = holeAt(xm);
    const double from = o ? o->h : -0.5;
    if (top > from) tblock(out, x0, x1, faceZ(from) + 0.6, G.back - 1, y + from, y + top, shade(ROCK, 0.62), rockTag);
    if (o) {
      tblock(out, x0, x1, G.front + G.recess + o->depth, G.back - 1, y - 0.5, y + o->h, shade(ROCK, 0.5), rockTag);
      tblock(out, x0, x1, G.front + G.recess, G.front + G.recess + o->depth, y - 0.2, y + 0.5, shade(ROCK, 1.1), rockTag);
    }
  }
  // garden-structures.ts:73 the grottoes' dark
  for (const Hole& o : holes) {
    tblock(out, o.x - o.w / 2, o.x + o.w / 2, G.front + G.recess + o.depth - 0.3, G.front + G.recess + o.depth, y, y + o.h, DARK);
    for (const double sx : {-1.0, 1.0}) tblock(out, o.x + sx * o.w / 2 - 0.3, o.x + sx * o.w / 2 + 0.3, G.front + G.recess - 0.5, G.front + G.recess + o.depth, y, y + o.h, shade(DARK, 1.6), rockTag);
    tblock(out, o.x - o.w / 2, o.x + o.w / 2, G.front + G.recess, G.front + G.recess + o.depth, y + o.h - 0.4, y + o.h, shade(DARK, 1.3));
  }
  // garden-structures.ts:79 crags draped on the face
  int seed = 0;
  for (int c = 0; c * G.course <= G.peak; c++) {
    const double yy = c * G.course;
    for (double x = -G.half - 0.5; x <= G.half + 0.5; x += G.step * 0.8) {
      const double xx = x + (c % 2) * G.step * 0.4 + (hash(c, x) - 0.5) * 0.8;
      if (yy > H(xx) + 0.5) continue;
      const Hole* o = holeAt(xx);
      if (o && yy < o->h - 1.2 && std::fabs(xx - o->x) < o->w / 2 - 0.8) continue;
      const double up = yy / G.peak;
      const Rgb col = up > 0.5 && hash(c + 3, x) > 0.45 ? MOSS : ROCK;
      const double ry = G.crag[1] + hash(c, xx) * G.vary * 0.7;
      const double cx = xx, cy = y + (c == 0 ? -0.3 : yy - ry * 0.45), cz = faceZ(yy) - 0.4 + hash(x, c) * 0.6;
      const double rx = G.crag[0] + hash(xx, c) * G.vary, rz = G.crag[2] + hash(xx + 1, c) * G.vary * 0.6;
      const double sd = seed++ * 1.37;
      batch3_parks::crag(out, cx, cy, cz, rx, ry, rz, sd, shade(col, 0.86 + hash(seed, 2) * 0.26));
    }
  }
  // garden-structures.ts:92 boulders at the foot
  for (int i = 0; i < 9; i++) {
    const double x = -G.half + 2 + (i / 8.0) * (2 * G.half - 4) + (hash(i, 9) - 0.5) * 2;
    if (holeAt(x)) continue;
    const double sd = seed++ * 1.37;
    batch3_parks::crag(out, x, y - 0.7, G.front - 0.5 + (hash(9, i) - 0.5) * 1.5, 1.4 + hash(i, 3), 1, 1.2, sd, shade(ROCK, 0.85));
  }
  for (const Fall& f : G.falls) {  // garden-structures.ts:97 the falls, down the face into the lake
    const double z = faceZ(f.y) - 1.6;
    out.water.push_back(water::sheetF({f.x - f.w / 2, y + f.y, z}, {f.x + f.w / 2, y + f.y, z}, 0.35, f.y + 0.4));
    out.water.push_back(water::splashF({f.x, y - 0.2, G.front - 0.2}, 0.6 + f.w * 0.5));
  }
}

// garden-structures.ts:107-118 TREILLAGE
struct Cabinet { double half, wall, dome; const char* green; };
struct TreillageT { double bay, wall, rise, lattice, slat, post; const char *green, *leaves; double cover; Cabinet cabinet; double door; };
inline const TreillageT TREILLAGE = {3.2, 3, 2, 0.9, 0.035, 0.11, "#3f6b4c", "#3d5a2e", 0.7, {2.5, 4, 2.2, "#2c4f36"}, 3.4};

// garden-structures.ts:121
inline P2 centroid(const Ring& r) {
  double sx = 0, sz = 0;
  for (const P2& p : r) sx += p.x;
  for (const P2& p : r) sz += p.z;
  return {sx / r.size(), sz / r.size()};
}
// garden-structures.ts:123 how far from c along angle a the ring's edge is (the nearest crossing)
inline double rayHit(const Ring& r, const P2& c, double a) {
  const double dx = jsCos(a), dz = jsSin(a);
  double best = INFINITY;
  for (size_t i = 0; i < r.size(); i++) {
    const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()];
    const double ex = q.x - p.x, ez = q.z - p.z;
    const double den = dx * ez - dz * ex;
    if (std::fabs(den) < 1e-9) continue;
    const double t = ((p.x - c.x) * ez - (p.z - c.z) * ex) / den, u = ((p.x - c.x) * dz - (p.z - c.z) * dx) / den;
    if (t > 0 && u >= 0 && u <= 1 && t < best) best = t;
  }
  return best;
}

struct RingPt { double a, ro, ri; };

// garden-structures.ts:136
inline void versaillesEnceladeTreillage(MeshBuilder& out, const Fit& fit) {
  const TreillageT& T = TREILLAGE;
  const double y = fit.grade.value_or(0);
  const Rgb GREEN = hex(T.green), LEAVES = hex(T.leaves);
  const Ring outer = fit.ring && fit.ring->size() > 2 ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const P2 c = centroid(outer);
  Ring inner;
  if (fit.holes && !fit.holes->empty()) inner = (*fit.holes)[0];
  else for (const P2& p : outer) inner.push_back({c.x + (p.x - c.x) * 0.83, c.z + (p.z - c.z) * 0.83});
  double rs = 0;
  for (const P2& p : outer) rs += jsHypot({p.x - c.x, p.z - c.z});
  const double rMean = rs / outer.size();
  const int n = (int)jsMax(16, jsRound((2 * M_PI * rMean * 0.92) / T.bay));
  std::vector<RingPt> ring;
  for (int k = 0; k < n; k++) {
    const double a = ((double)k / n) * M_PI * 2;
    const double ro = rayHit(outer, c, a), ri = rayHit(inner, c, a);
    ring.push_back({a, std::isfinite(ro) ? ro - 0.15 : rMean, std::isfinite(ri) ? ri + 0.15 : rMean * 0.83});
  }
  auto at = [&](int k, double r) -> P2 { const RingPt& s = ring[((k % n) + n) % n]; return {c.x + jsCos(s.a) * r, c.z + jsSin(s.a) * r}; };
  auto nearest = [&](double deg) -> int { return (int)jsRound((deg / 360) * n) % n; };
  std::set<int> doors;
  for (const double d : {0.0, 90.0, 180.0, 270.0}) doors.insert(nearest(d));
  std::vector<int> cabinets;
  for (const double d : {45.0, 135.0, 225.0, 315.0}) { const int v = nearest(d); if (std::find(cabinets.begin(), cabinets.end(), v) == cabinets.end()) cabinets.push_back(v); }
  auto isCab = [&](int k) { return std::find(cabinets.begin(), cabinets.end(), k) != cabinets.end(); };
  auto across = [&](int k, double s) -> P2 { const RingPt& g = ring[((k % n) + n) % n]; return at(k, g.ri + (g.ro - g.ri) * s); };
  const int SEG = 6;
  auto prof = [&](int j) -> std::array<double, 2> { const double t = ((double)j / SEG) * M_PI; return {(1 - jsCos(t)) / 2, jsSin(t)}; };
  for (int k = 0; k < n; k++) {
    // garden-structures.ts:165 the rib
    for (const int s : {0, 1}) { const P2 p = across(k, s); boxAlong(out, p.x, y + T.wall / 2, p.z, T.post, T.wall / 2, T.post, 0, GREEN); }
    for (int j = 0; j < SEG; j++) {
      const auto sh0 = prof(j), sh1 = prof(j + 1);
      const double s0 = sh0[0], h0 = sh0[1], s1 = sh1[0], h1 = sh1[1];
      const P2 p = across(k, s0), q = across(k, s1);
      const double L = jsOr1(jsHypot({q.x - p.x, q.z - p.z})), yy = y + T.wall + (h0 + h1) / 2 * T.rise;
      boxAlong(out, (p.x + q.x) / 2, yy, (p.z + q.z) / 2, L / 2 + 0.05, 0.08 + std::fabs(h1 - h0) * T.rise / 2, T.post * 0.8, headingOf((q.x - p.x) / L, (q.z - p.z) / L), GREEN);
    }
    // garden-structures.ts:173 the vault
    const int k1 = k + 1;
    for (int j = 0; j < SEG; j++) {
      if (hash(k, j) > T.cover) continue;
      const auto sh0 = prof(j), sh1 = prof(j + 1);
      const double s0 = sh0[0], h0 = sh0[1], s1 = sh1[0], h1 = sh1[1];
      const P2 a0 = across(k, s0), b0 = across(k, s1), a1 = across(k1, s0), b1 = across(k1, s1);
      const double y0 = y + T.wall + h0 * T.rise + 0.12, y1 = y + T.wall + h1 * T.rise + 0.12;
      out.quad({{{a0.x, y0, a0.z}, {a1.x, y0, a1.z}, {b1.x, y1, b1.z}, {b0.x, y1, b0.z}}}, {0, 1, 0}, UVQ, shade(LEAVES, 0.85 + hash(j, k) * 0.3), surfaceTag("foliage"));
    }
    if (isCab(k)) continue;
    // garden-structures.ts:182 the trellis walls
    for (const int s : {0, 1}) {
      if (doors.count(k)) continue;
      const P2 p = across(k, s), q = across(k1, s);
      const double L = jsHypot({q.x - p.x, q.z - p.z});
      const double tx = (q.x - p.x) / L, tz = (q.z - p.z) / L, hd = headingOf(tx, tz);
      boxAlong(out, (p.x + q.x) / 2, y + 0.3, (p.z + q.z) / 2, L / 2, 0.05, T.slat * 2, hd, GREEN);
      boxAlong(out, (p.x + q.x) / 2, y + T.wall - 0.05, (p.z + q.z) / 2, L / 2, 0.05, T.slat * 2, hd, GREEN);
      const double h = T.wall - 0.4;
      for (const int dir : {1, -1}) for (double u = -h; u < L; u += T.lattice) {
        const double u0 = jsMax(0, u), u1 = jsMin(L, u + h);
        if (u1 - u0 < 0.2) continue;
        const double v0 = u0 - u, v1 = u1 - u;
        const double ua = dir > 0 ? u0 : L - u0, ub = dir > 0 ? u1 : L - u1;
        const double ax = p.x + tx * ua, az = p.z + tz * ua, bx = p.x + tx * ub, bz = p.z + tz * ub;
        const double ya = y + 0.3 + v0, yb = y + 0.3 + v1, len = jsHypot({bx - ax, bz - az, yb - ya});
        const double ox = -tz * T.slat, oz = tx * T.slat;
        for (const double sgn : {1.0, -1.0}) {
          out.quad({{{ax + ox * sgn, ya - T.slat, az + oz * sgn}, {bx + ox * sgn, yb - T.slat, bz + oz * sgn}, {bx + ox * sgn, yb + T.slat, bz + oz * sgn}, {ax + ox * sgn, ya + T.slat, az + oz * sgn}}},
                   {-tz * sgn, 0, tx * sgn}, {{{0, 0}, {len, 0}, {len, 1}, {0, 1}}}, GREEN, 0);
        }
      }
    }
  }
  // garden-structures.ts:207 the cabinets
  for (const int k : cabinets) {
    const P2 m0 = across(k, 0.5), m1 = across(k + 1, 0.5);
    const P2 m{(m0.x + m1.x) / 2, (m0.z + m1.z) / 2};
    const RingPt& g = ring[k];
    const Cabinet& C = T.cabinet;
    const double half = jsMax(C.half, (g.ro - g.ri) / 2 + 0.3);
    const double a = ring[k].a + M_PI / n, ux = jsCos(a), uz = jsSin(a);
    for (const auto& sg : std::array<std::array<double, 2>, 4>{{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}}) {
      const double sx = sg[0], sz = sg[1];
      const double px = m.x + (ux * sx - uz * sz) * half, pz = m.z + (uz * sx + ux * sz) * half;
      boxAlong(out, px, y + C.wall / 2, pz, 0.18, C.wall / 2, 0.18, 0, GREEN);
    }
    boxAlong(out, m.x, y + C.wall + 0.15, m.z, half + 0.2, 0.15, half + 0.2, headingOf(ux, uz), GREEN);
    dome(out, m.x, m.z, y + C.wall + 0.3, half, C.dome, hex(C.green), 12);
  }
}

// garden-structures.ts:219-229 LANTERNE and its U ring
inline const Ring& LANTERNE_U() {
  static const Ring R = palaces::pts({-27.3, -17.6, -19.8, -19.1, -12.7, 12.3, 17.7, 4.8, 10.5, -26.5, 18.1, -28.4, 25.6, 3.1, 21.5, 3.8,
                                      22.1, 7.1, 13.5, 8.9, 14.0, 12.8, -8.2, 17.7, -9.0, 14.2, -19.9, 16.8, -22.0, 7.5});
  return R;
}

// garden-structures.ts:231
inline void versaillesLanterne(MeshBuilder& out, const Fit& fit) {
  const Ring ring = fit.ring && fit.ring->size() > 2 ? *fit.ring : LANTERNE_U();
  const palaces::Pal p = palaces::palette("#ece5d6", "#4b5359");
  palaces::ExtrudeOpts eo;
  eo.eaves = 8.4;
  eo.storeys = {palaces::Storey{0, 2.7, false, 0.8}, palaces::Storey{4.3, 2.3, false, 0.6}};
  eo.bay = 3.6;
  eo.win = 1.35;
  eo.rise = 3.2;
  eo.inset = 1.3;
  eo.dormers = true;
  std::vector<Ring> rings{ring};
  if (fit.holes) for (const Ring& h : *fit.holes) rings.push_back(h);
  palaces::extrude(out, rings, p, eo);
}

}  // namespace garden_structures_ts

inline void versaillesBainsApollon(MeshBuilder& out, const Fit& fit) { garden_structures_ts::versaillesBainsApollon(out, fit); }
inline void versaillesEnceladeTreillage(MeshBuilder& out, const Fit& fit) { garden_structures_ts::versaillesEnceladeTreillage(out, fit); }
inline void versaillesLanterne(MeshBuilder& out, const Fit& fit) { garden_structures_ts::versaillesLanterne(out, fit); }

}  // namespace geo
