// landmarks/sf/showpieces/embarcadero-center.ts — embarcaderoCenter (lmSPa). Line by line; `// embarcadero-center.ts:N` tags.
#pragma once
#include <array>
#include <cmath>
#include <limits>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace spa {
namespace emb_ts {

inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline double Tconcrete() { return surfaceTag("concrete"); }
inline double Tglass() { return surfaceTag("glass"); }
inline double Tgranite() { return surfaceTag("granite"); }

// embarcadero-center.ts:43
struct Look { Rgb wall, pier, glass, base, roof; double tag, pitch, window, sill; };
inline Look SLAB() { return {{0.91, 0.9, 0.86}, {0.93, 0.92, 0.88}, {0.17, 0.19, 0.23}, {0.74, 0.73, 0.7}, {0.6, 0.6, 0.6}, Tconcrete(), 1.95, 0.55, 0.42}; }
inline Look WEST() { return {{0.76, 0.7, 0.64}, {0.78, 0.72, 0.66}, {0.2, 0.2, 0.23}, {0.64, 0.6, 0.55}, {0.55, 0.53, 0.52}, Tgranite(), 3.0, 0.45, 0.4}; }

// embarcadero-center.ts:55
inline double area(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  return a / 2;
}
// embarcadero-center.ts:61
inline Ring outline(const Fit& fit) {
  const Ring raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const Ring r = geo::simplifyRing(raw, 0.8, 0.05);
  if ((area)(r) >= 0) return r;
  return Ring(r.rbegin(), r.rend());
}
// embarcadero-center.ts:72
inline Ring notchCorners(const Ring& r, double a, double b) {
  Ring out;
  const int n = (int)r.size();
  for (int i = 0; i < n; i++) {
    const P2 p = r[(i - 1 + n) % n];
    const P2 c = r[i];
    const P2 q = r[(i + 1) % n];
    const double l1 = jsHypot({c.x - p.x, c.z - p.z});
    const double l2 = jsHypot({q.x - c.x, q.z - c.z});
    if (l1 < 4 * b || l2 < 4 * b) { out.push_back(c); continue; }
    const double ux = (c.x - p.x) / l1, uz = (c.z - p.z) / l1;
    const double vx = (q.x - c.x) / l2, vz = (q.z - c.z) / l2;
    out.push_back({c.x - ux * b, c.z - uz * b});
    out.push_back({c.x - ux * b + vx * a, c.z - uz * b + vz * a});
    out.push_back({c.x - ux * a + vx * a, c.z - uz * a + vz * a});
    out.push_back({c.x - ux * a + vx * b, c.z - uz * a + vz * b});
  }
  return out;
}

// embarcadero-center.ts:103
inline void grid(MeshBuilder& out, const Ring& ring, double y0, double y1, double floor, const Look& L, double d = 0.45) {
  const double floors = jsMax(1, jsRound((y1 - y0) / floor));
  const double fh = (y1 - y0) / floors;
  const int m = (int)ring.size();
  std::vector<bool> convex(m);
  for (int i = 0; i < m; i++) {
    const P2& b = ring[i];
    const P2& a = ring[(i - 1 + m) % m];
    const P2& c = ring[(i + 1) % m];
    convex[i] = (b.x - a.x) * (c.z - b.z) - (b.z - a.z) * (c.x - b.x) > 1e-6;
  }
  for (int i = 0; i < m; i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % m];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    if (len < 0.3) continue;
    const double e0 = convex[i] ? -d : 0, e1 = convex[(i + 1) % m] ? len + d : len;
    const double tx = (b.x - a.x) / len, tz = (b.z - a.z) / len;
    const double nx = tz, nz = -tx;
    const V3 n{nx, 0, nz};
    auto P = [&](double u, double o, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    auto R = [&](double u0, double u1, double ya, double yb, double o, const Rgb& c, double tag, const std::array<V2, 4>& uv) {
      out.quad({P(u0, o, ya), P(u1, o, ya), P(u1, o, yb), P(u0, o, yb)}, n, uv, c, tag);
    };
    if (len < L.pitch * 0.9) { R(e0, e1, y0, y1, d, L.wall, L.tag, UV); continue; }
    const double bays = jsMax(1, jsRound(len / L.pitch));
    const double bw = len / bays;
    R(0, len, y0, y1, 0, L.glass, len < 7 ? 0 : Tglass(), {{{0, 0}, {bays, 0}, {bays, floors}, {0, floors}}});
    const double pw = bw * (1 - L.window) / 2;
    for (int k = 0; k <= bays; k++) {
      const double u0 = k == 0 ? e0 : k * bw - pw, u1 = k == bays ? e1 : k * bw + pw;
      R(u0, u1, y0, y1, d, L.pier, L.tag, UV);
      if (k > 0) out.quad({P(u0, 0, y0), P(u0, d, y0), P(u0, d, y1), P(u0, 0, y1)}, V3{-tx, 0, -tz}, UV, L.pier, L.tag);
      if (k < bays) out.quad({P(u1, d, y0), P(u1, 0, y0), P(u1, 0, y1), P(u1, d, y1)}, V3{tx, 0, tz}, UV, L.pier, L.tag);
    }
    const double sh = fh * L.sill;
    for (int f = 0; f < floors; f++) {
      const double ya = y0 + f * fh;
      R(e0, e1, ya, ya + sh, d * 0.98, L.wall, L.tag, UV);
      if (len > 12 && f > 0) out.quad({P(0, 0, ya), P(len, 0, ya), P(len, d * 0.98, ya), P(0, d * 0.98, ya)}, V3{0, -1, 0}, UV, L.wall, L.tag);
    }
  }
}

// embarcadero-center.ts:152
inline Ring clipHalf(const Ring& r, bool lower, double zc) {
  Ring o;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    const bool pi = lower ? p.z >= zc : p.z <= zc, qi = lower ? q.z >= zc : q.z <= zc;
    if (pi) o.push_back(p);
    if (pi != qi) { const double t = (zc - p.z) / (q.z - p.z); o.push_back({p.x + (q.x - p.x) * t, zc}); }
  }
  return o;
}
inline Ring clipZ(const Ring& ring, double z0, double z1) {
  const Ring r = (clipHalf)((clipHalf)(ring, true, z0), false, z1);
  return r.size() >= 3 ? geo::simplifyRing(r, 0.3, 0.02) : r;
}

// embarcadero-center.ts:170
inline void band(MeshBuilder& out, const Ring& ring, double y0, double y1, double o, const Rgb& c, double tag) {
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    if (len < 0.05) continue;
    const double tx = (b.x - a.x) / len, tz = (b.z - a.z) / len;
    const double nx = tz, nz = -tx;
    auto P = [&](double u, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    out.quad({P(0, y0), P(len, y0), P(len, y1), P(0, y1)}, V3{nx, 0, nz}, UV, c, tag);
  }
}

// embarcadero-center.ts:184
inline void ledge(MeshBuilder& out, const Ring& outer, const Ring& inner, double y, const Rgb& c, double tag, bool down = false) {
  for (size_t i = 0; i < outer.size(); i++) {
    const size_t j = (i + 1) % outer.size();
    const std::array<V3, 4> q{{{outer[i].x, y, outer[i].z}, {outer[j].x, y, outer[j].z}, {inner[j].x, y, inner[j].z}, {inner[i].x, y, inner[i].z}}};
    out.quad(down ? std::array<V3, 4>{q[3], q[2], q[1], q[0]} : q, V3{0, down ? -1.0 : 1.0, 0}, UV, c, tag);
  }
}

// embarcadero-center.ts:289
inline const double BAND[2] = {0.36, 0.18};
inline const double STEP[2] = {2, 4};

// embarcadero-center.ts:262
inline void westDress(MeshBuilder& out, const Ring& ring, double y0, double roofY, double parapet, double floor, const Look& L) {
  const double top = roofY + parapet;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double len = jsHypot({b.x - a.x, b.z - a.z});
    if (len < 18) continue;
    const double tx = (b.x - a.x) / len, tz = (b.z - a.z) / len;
    const double nx = tz, nz = -tx;
    const V3 n{nx, 0, nz};
    auto P = [&](double u, double o, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    const double mid = len / 2;
    const double hw = jsMin(2.6, len * 0.08);
    const double o = 0.5;
    out.quad({P(mid - hw, o, y0), P(mid + hw, o, y0), P(mid + hw, o, roofY), P(mid - hw, o, roofY)}, n,
      {{{0, 0}, {1, 0}, {1, (roofY - y0) / floor}, {0, (roofY - y0) / floor}}}, L.glass, Tglass());
    const double us[2][2] = {{mid - hw, -1}, {mid + hw, 1}};
    for (const auto& us_ : us) {
      const double u = us_[0], s = us_[1];
      out.quad({P(u, 0.45, y0), P(u, o + 0.05, y0), P(u, o + 0.05, roofY), P(u, 0.45, roofY)}, V3{tx * s, 0, tz * s}, UV, L.pier, L.tag);
    }
    for (double y = y0 + floor; y < roofY - 0.5; y += floor) {
      out.quad({P(mid - hw, o + 0.03, y - 0.12), P(mid + hw, o + 0.03, y - 0.12), P(mid + hw, o + 0.03, y + 0.12), P(mid - hw, o + 0.03, y + 0.12)}, n, UV, L.pier, L.tag);
    }
    const double span = len * 0.62;
    const double rise = jsMin(5, span * 0.18);
    const int seg = 8;
    const double t = 0.4;
    for (int k = 0; k < seg; k++) {
      const double u0 = mid - span / 2 + (span * k) / seg, u1 = mid - span / 2 + (span * (k + 1)) / seg;
      const double h0 = top + rise * jsSin((M_PI * k) / seg), h1 = top + rise * jsSin((M_PI * (k + 1)) / seg);
      out.quad({P(u0, 0.45, top), P(u1, 0.45, top), P(u1, 0.45, h1), P(u0, 0.45, h0)}, n, UV, L.wall, L.tag);
      out.quad({P(u1, 0.45 - t, top - 0.2), P(u0, 0.45 - t, top - 0.2), P(u0, 0.45 - t, h0), P(u1, 0.45 - t, h1)}, V3{-nx, 0, -nz}, UV, L.wall, L.tag);
      out.quad({P(u0, 0.45, h0), P(u1, 0.45, h1), P(u1, 0.45 - t, h1), P(u0, 0.45 - t, h0)}, V3{0, 1, 0}, UV, L.wall, L.tag);
    }
  }
}

// embarcadero-center.ts:194
inline void embarcaderoCenter(MeshBuilder& out, const Fit& fit) {
  Ring ring = (outline)(fit);
  const double H = fit.height > 40 ? fit.height : 130;
  double xmin = INFINITY, xmax = -INFINITY, zmin = INFINITY, zmax = -INFINITY;
  for (const P2& p : ring) { xmin = jsMin(xmin, p.x); xmax = jsMax(xmax, p.x); zmin = jsMin(zmin, p.z); zmax = jsMax(zmax, p.z); }
  const double w = xmax - xmin, dep = zmax - zmin;
  const bool west = ring.size() <= 8 && jsMax(w, dep) / jsMin(w, dep) < 1.6;
  const Look L = west ? WEST() : SLAB();
  if (ring.size() <= 8) ring = (notchCorners)(ring, 3, 6.5);
  const double floors = west ? 34 : H > 150 ? 45 : 31;
  const double g = jsMax(0, jsMin(fit.grade ? *fit.grade : 0, 12));
  const double parapet = 1.4;
  const double roofY = H - parapet;
  const double baseTop = g + (3 * H) / (floors + 0.4);
  const double floor = (roofY - baseTop) / (floors - 3);

  // embarcadero-center.ts:211
  const Ring recess = geo::offsetRing(ring, -2);
  (band)(out, recess, 0, baseTop, 0, L.base, L.tag);
  (band)(out, recess, g + 0.3, g + 4.6, 0.06, L.glass, Tglass());
  (band)(out, recess, g + 4.6, g + 5.2, 0.12, L.base, L.tag);
  (ledge)(out, ring, recess, baseTop, L.base, L.tag, true);

  // embarcadero-center.ts:223
  double z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : ring) { z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const double zc = (z0 + z1) / 2, W = z1 - z0;
  auto snap = [&](double z) {
    double best = z, d = W * 0.09;
    for (const P2& p : ring) if (std::fabs(p.z - z) < d && std::fabs(p.z - zc) > 1) { best = p.z; d = std::fabs(p.z - z); }
    return best;
  };
  struct Tier { Ring ring; double top; };
  std::vector<Tier> tiers;
  if (west) tiers.push_back({ring, roofY});
  else {
    tiers.push_back({ring, roofY - floor * STEP[1]});
    { const double a = snap(zc - W * BAND[0]); const double b = snap(zc + W * BAND[0]); tiers.push_back({(clipZ)(ring, a, b), roofY - floor * STEP[0]}); }
    { const double a = snap(zc - W * BAND[1]); const double b = snap(zc + W * BAND[1]); tiers.push_back({(clipZ)(ring, a, b), roofY}); }
  }
  double y = baseTop;
  for (const Tier& t : tiers) {
    if (t.ring.size() < 3) continue;
    (grid)(out, t.ring, y, t.top, floor, L);
    const Ring proud = geo::offsetRing(t.ring, 0.45);
    (band)(out, proud, t.top, t.top + parapet, 0, L.wall, L.tag);
    (ledge)(out, proud, t.ring, t.top + parapet, L.wall, L.tag);
    geo::capPolygon(out, t.ring, t.top + parapet - 0.3, L.roof, 0);
    y = t.top;
  }
  if (west) (westDress)(out, ring, baseTop, roofY, parapet, floor, L);
}

}  // namespace emb_ts

inline bool hasEmbarcadero(const std::string& k) { return k == "embarcaderoCenter"; }
inline bool buildEmbarcadero(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "embarcaderoCenter") { emb_ts::embarcaderoCenter(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
