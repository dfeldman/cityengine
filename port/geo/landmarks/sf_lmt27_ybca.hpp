// lmT27: sf/ybca.ts (ybcaGalleries_24563073, ybcaTheatre_24563077). Line-by-line; `// ybca.ts:N` tags. Names in geo::lmt27_ybca_ts.
// sign() is a documented no-op (signage.hpp) so the two sign() calls are omitted (they draw nothing). Generic helpers are called as (name)(args).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "../earcut.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt27_ybca_ts {

inline constexpr double DECK_H = 4;  // yerba-buena.ts:86
inline constexpr double INF = std::numeric_limits<double>::infinity();

inline const Rgb PANEL{0.79, 0.80, 0.81}, PANEL_WHITE{0.88, 0.88, 0.87}, STONE{0.30, 0.30, 0.31}, GLASS{0.22, 0.29, 0.33};  // :84-:91
inline const Rgb GLASS_LIGHT{0.60, 0.69, 0.73}, ROOF{0.30, 0.29, 0.29}, WATER{0.42, 0.58, 0.63};
inline const double T_METAL = surfaceTag("metal");  // :93
inline const double T_GRANITE = surfaceTag("granite");
inline const double T_GLASS = surfaceTag("glass");
inline const double T_STUCCO = surfaceTag("stucco");
inline const double T_CONCRETE = surfaceTag("concrete");

struct Box { double x0, x1, z0, z1; };
struct BoxS { double x0, x1, z0, z1, score; };

// :105
inline Box (bounds)(const Ring& ring) {
  double x0 = INF, x1 = -INF, z0 = INF, z1 = -INF;
  for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  return {x0, x1, z0, z1};
}

// :111
inline bool (inRing)(double x, double z, const Ring& ring) {
  bool hit = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2 a = ring[i];
    const P2 b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit;
  }
  return hit;
}

// :121
inline double (polyArea)(const Ring& ring) {
  double t = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i]; const P2 b = ring[(i + 1) % ring.size()]; t += a.x * b.z - b.x * a.z; }
  return std::abs(t) / 2;
}

// :128
inline bool (segHitsBox)(const P2& a, const P2& b, const Box& r) {
  double t0 = 0;
  double t1 = 1;
  const double slab[2][4] = {{a.x, b.x - a.x, r.x0, r.x1}, {a.z, b.z - a.z, r.z0, r.z1}};
  for (const auto& s : slab) {
    const double p = s[0], d = s[1], lo = s[2], hi = s[3];
    if (std::abs(d) < 1e-9) { if (p <= lo || p >= hi) return false; continue; }
    double ta = (lo - p) / d;
    double tb = (hi - p) / d;
    if (ta > tb) { const double q = ta; ta = tb; tb = q; }
    t0 = jsMax(t0, ta);
    t1 = jsMin(t1, tb);
    if (t0 >= t1) return false;
  }
  return t1 - t0 > 1e-6;
}

// :151
inline BoxS (emptyCorner)(const Ring& ring, double cx, double cz, const Box& bb) {
  const BoxS none{cx, cx, cz, cz, 0};
  if ((inRing)(cx + (cx == bb.x1 ? -0.2 : 0.2), cz + (cz == bb.z1 ? -0.2 : 0.2), ring)) return none;
  std::vector<double> xs, zs;
  {
    std::vector<double> src;
    for (const P2& p : ring) src.push_back(p.x);
    src.push_back(cx == bb.x1 ? bb.x0 : bb.x1);
    for (double v : src) if (std::find(xs.begin(), xs.end(), v) == xs.end()) xs.push_back(v);
    src.clear();
    for (const P2& p : ring) src.push_back(p.z);
    src.push_back(cz == bb.z1 ? bb.z0 : bb.z1);
    for (double v : src) if (std::find(zs.begin(), zs.end(), v) == zs.end()) zs.push_back(v);
  }
  BoxS best = none;
  for (const double ox : xs) {
    const double w = std::abs(ox - cx);
    if (w < 0.5) continue;
    for (const double oz : zs) {
      const double h = std::abs(oz - cz);
      if (h < 0.5) continue;
      const double score = jsMin(w, h);
      if (score <= best.score) continue;
      const double eps = 0.05;
      const Box r{jsMin(cx, ox) + eps, jsMax(cx, ox) - eps, jsMin(cz, oz) + eps, jsMax(cz, oz) - eps};
      if (r.x1 <= r.x0 || r.z1 <= r.z0) continue;
      if ((inRing)((r.x0 + r.x1) / 2, (r.z0 + r.z1) / 2, ring)) continue;
      bool clear = true;
      for (size_t i = 0; i < ring.size() && clear; i++) {
        const P2 p = ring[i];
        if (p.x > r.x0 && p.x < r.x1 && p.z > r.z0 && p.z < r.z1) clear = false;
        else if ((segHitsBox)(p, ring[(i + 1) % ring.size()], r)) clear = false;
      }
      if (clear) best = {jsMin(cx, ox), jsMax(cx, ox), jsMin(cz, oz), jsMax(cz, oz), score};
    }
  }
  return best;
}

// :185
struct Nrm { double tx, tz, nx, nz, L; P2 a, b; };
inline Nrm (normalAt)(const Ring& ring, int i) {
  const P2 a = ring[i];
  const P2 b = ring[(i + 1) % ring.size()];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {tx, tz, tz, -tx, L, a, b};
}

// :195
inline int (sideOf)(double nx, double nz) { return std::abs(nx) >= std::abs(nz) ? (nx > 0 ? 0 : 1) : (nz > 0 ? 2 : 3); }

// :199
inline double (depthInward)(const Ring& ring, const P2& from, double nx, double nz) {
  double best = INF;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double ex = b.x - a.x;
    const double ez = b.z - a.z;
    const double den = nx * ez - nz * ex;
    if (std::abs(den) < 1e-9) continue;
    const double t = ((a.x - from.x) * ez - (a.z - from.z) * ex) / den;
    const double u = ((a.x - from.x) * nz - (a.z - from.z) * nx) / den;
    if (t > 0.5 && u >= 0 && u <= 1) best = jsMin(best, t);
  }
  return std::isfinite(best) ? best : 0;
}

// :216 (axis: 'x' = false, 'z' = true)
inline Ring (clipHalf)(const Ring& ring, bool axisZ, double at, bool keepAbove) {
  auto val = [&](const P2& p) { return axisZ ? p.z : p.x; };
  auto inside = [&](const P2& p) { return keepAbove ? val(p) >= at : val(p) <= at; };
  Ring out;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const bool ia = inside(a);
    const bool ib = inside(b);
    if (ia) out.push_back(a);
    if (ia != ib) {
      const double t = (at - val(a)) / (val(b) - val(a));
      out.push_back({a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t});
    }
  }
  return out;
}

// :235
inline double (crossExtent)(const Ring& ring, bool axisZ, double at) {
  std::vector<double> hits;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double va = axisZ ? a.z : a.x;
    const double vb = axisZ ? b.z : b.x;
    if ((va > at) == (vb > at)) continue;
    const double t = (at - va) / (vb - va);
    hits.push_back(axisZ ? a.x + (b.x - a.x) * t : a.z + (b.z - a.z) * t);
  }
  std::sort(hits.begin(), hits.end());
  double total = 0;
  for (size_t i = 0; i + 1 < hits.size(); i += 2) total += hits[i + 1] - hits[i];
  return total;
}

// :260
inline void (ribbedWall)(MeshBuilder& out, const P2& a, const P2& b, double base, double top, double pitch, double depth) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.4) return;
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  const double n = jsMax(3, jsRound(L / pitch));
  auto at = [&](double u, double o, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
  for (int k = 0; k < (int)n; k++) {
    const double u0 = (k * L) / n;
    const double u1 = ((k + 1) * L) / n;
    const double o0 = k % 2 == 0 ? 0 : depth;
    const double o1 = (k + 1) % 2 == 0 ? 0 : depth;
    const double dx = tx * (u1 - u0) + nx * (o1 - o0);
    const double dz = tz * (u1 - u0) + nz * (o1 - o0);
    const double dl = jsOr1(jsHypot({dx, dz}));
    out.quad({{at(u0, o0, base), at(u1, o1, base), at(u1, o1, top), at(u0, o0, top)}}, {dz / dl, 0, -dx / dl}, UVQ, PANEL, T_METAL);
  }
  const double o = depth * 1.6;
  out.quad({{at(0, o, 0), at(L, o, 0), at(L, o, base), at(0, o, base)}}, {nx, 0, nz}, UVQ, STONE, T_GRANITE);
  out.quad({{at(0, o, base), at(L, o, base), at(L, 0, base), at(0, 0, base)}}, {0, 1, 0}, UVQ, STONE, T_GRANITE);
}

// :291
inline void (panelWall)(MeshBuilder& out, const P2& a, const P2& b, double y0, double sill, double top) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.4) return;
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  auto at = [&](double u, double o, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
  const double d = jsMin(0.35, L * 0.02);
  if (y0 > 0.01) out.quad({{at(0, d * 1.5, 0), at(L, d * 1.5, 0), at(L, d * 1.5, y0), at(0, d * 1.5, y0)}}, {nx, 0, nz}, UVQ, STONE, T_GRANITE);
  out.quad({{at(0, 0, y0), at(L, 0, y0), at(L, 0, sill), at(0, 0, sill)}}, {nx, 0, nz}, UVQ, GLASS, T_GLASS);
  if (blank_wall::BW_ON && L > 5) { const V3 p = at(0, d, 0), q = at(L, d, 0); blank_wall::wall(out, {p[0], p[2]}, {q[0], q[2]}, nx, nz, sill, top, PANEL_WHITE, blank_wall::PANELS, false); }   // (port)
  else out.quad({{at(0, d, sill), at(L, d, sill), at(L, d, top), at(0, d, top)}}, {nx, 0, nz}, UVQ, PANEL_WHITE, T_STUCCO);
  out.quad({{at(0, d, sill), at(L, d, sill), at(L, 0, sill), at(0, 0, sill)}}, {0, 1, 0}, UVQ, STONE, T_CONCRETE);
}

// :308 flat roof over any plan (earcut), lifted by yAt
template <class YAt>
inline void (cap)(MeshBuilder& out, const Ring& ring, YAt yAt, const Rgb& colour, double tag, const V3& n = {0, 1, 0}) {
  if (ring.size() < 3) return;
  std::vector<double> flat;
  for (const P2& p : ring) { flat.push_back(p.x); flat.push_back(p.z); }
  const auto tris = earcut(flat, {});
  for (size_t i = 0; i + 2 < tris.size(); i += 3) {
    const P2 p0 = ring[tris[i]];
    const P2 p1 = ring[tris[i + 1]];
    const P2 p2 = ring[tris[i + 2]];
    out.quad({{{p0.x, yAt(p0), p0.z}, {p1.x, yAt(p1), p1.z}, {p2.x, yAt(p2), p2.z}, {p2.x, yAt(p2), p2.z}}}, n, UVQ, colour, tag);
  }
}

// :330
inline void (barrelVault)(MeshBuilder& out, const P2& mid, double tx, double tz, double nx, double nz,
                          double spring, double r, double depth, double proud) {
  const int N = 16;
  auto at = [&](double theta, double s) -> V3 {
    return {mid.x + tx * jsCos(theta) * r + nx * s, spring + jsSin(theta) * r, mid.z + tz * jsCos(theta) * r + nz * s};
  };
  for (int i = 0; i < N; i++) {
    const double t0 = ((double)i / N) * M_PI;
    const double t1 = ((double)(i + 1) / N) * M_PI;
    const double tm = (t0 + t1) / 2;
    out.quad({{at(t0, proud), at(t1, proud), at(t1, -depth), at(t0, -depth)}},
             {tx * jsCos(tm), jsSin(tm), tz * jsCos(tm)}, UVQ, PANEL, T_METAL);
  }
  for (int i = 0; i < N; i += 2) {
    out.quad({{{mid.x - nx * depth, spring, mid.z - nz * depth}, at(((double)i / N) * M_PI, -depth),
               at(((double)(i + 1) / N) * M_PI, -depth), at(((double)(i + 2) / N) * M_PI, -depth)}},
             {-nx, 0, -nz}, UVQ, PANEL, T_METAL);
  }
  const double gr = r * 0.9;
  auto g = [&](double theta) -> V3 {
    return {mid.x + tx * jsCos(theta) * gr + nx * proud, spring + jsSin(theta) * gr, mid.z + tz * jsCos(theta) * gr + nz * proud};
  };
  for (int i = 0; i < N; i += 2) {
    out.quad({{{mid.x + nx * proud, spring, mid.z + nz * proud}, g(((double)i / N) * M_PI),
               g(((double)(i + 1) / N) * M_PI), g(((double)(i + 2) / N) * M_PI)}}, {nx, 0, nz}, UVQ, GLASS_LIGHT, T_GLASS);
  }
  const double rim = proud + r * 0.06;
  for (int i = 0; i < N; i++) {
    const double t0 = ((double)i / N) * M_PI;
    const double t1 = ((double)(i + 1) / N) * M_PI;
    auto p = [&](double theta, double rr) -> V3 {
      return {mid.x + tx * jsCos(theta) * rr + nx * rim, spring + jsSin(theta) * rr, mid.z + tz * jsCos(theta) * rr + nz * rim};
    };
    out.quad({{p(t0, gr), p(t1, gr), p(t1, r), p(t0, r)}}, {nx, 0, nz}, UVQ, PANEL, T_METAL);
  }
  for (const double theta : {M_PI / 3, (2 * M_PI) / 3}) {
    const double w = r * 0.035;
    const double ux = -tx * jsSin(theta);
    const double uz = -tz * jsSin(theta);
    const double uy = jsCos(theta);
    auto c = [&](double k, double e) -> V3 {
      return {mid.x + tx * jsCos(theta) * gr * k + ux * w * e + nx * rim,
              spring + jsSin(theta) * gr * k + uy * w * e, mid.z + tz * jsCos(theta) * gr * k + uz * w * e};
    };
    out.quad({{c(0, -1), c(1, -1), c(1, 1), c(0, 1)}}, {nx, 0, nz}, UVQ, PANEL, T_METAL);
  }
}

// :386
inline double m0(double w) { return w * 0.014; }

// :388
inline void (entrance)(MeshBuilder& out, const P2& a, const P2& b, double H, double rib, double floor) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  const double w = L * 0.5;
  const double u0 = (L - w) / 2;
  const double head = floor + (H - floor) * 0.42;
  auto at = [&](double u, double o, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
  const double g = rib * 2.2;
  out.quad({{at(u0, g, floor), at(u0 + w, g, floor), at(u0 + w, g, head), at(u0, g, head)}}, {nx, 0, nz}, UVQ, GLASS_LIGHT, T_GLASS);
  for (int k = 0; k <= 4; k++) {
    const double u = u0 + (w * k) / 4;
    const double m = w * 0.014;
    out.quad({{at(u - m, g * 1.3, floor), at(u + m, g * 1.3, floor), at(u + m, g * 1.3, head), at(u - m, g * 1.3, head)}},
             {nx, 0, nz}, UVQ, PANEL_WHITE, T_METAL);
  }
  out.quad({{at(u0 - m0(w), g * 1.3, head), at(u0 + w + m0(w), g * 1.3, head), at(u0 + w + m0(w), g * 1.3, head * 1.05),
             at(u0 - m0(w), g * 1.3, head * 1.05)}}, {nx, 0, nz}, UVQ, PANEL_WHITE, T_METAL);
  const double proj = L * 0.17;
  const double th = H * 0.04;
  const double y0 = head * 1.05;
  out.quad({{at(u0 - th, proj, y0), at(u0 + w + th, proj, y0), at(u0 + w + th, proj, y0 + th), at(u0 - th, proj, y0 + th)}},
           {nx, 0, nz}, UVQ, PANEL_WHITE, T_STUCCO);
  for (const auto& us : std::array<std::array<double, 2>, 2>{{{u0 - th, -1}, {u0 + w + th, 1}}}) {
    const double uu = us[0], sgn = us[1];
    out.quad({{at(uu, 0, y0), at(uu, proj, y0), at(uu, proj, y0 + th), at(uu, 0, y0 + th)}}, {tx * sgn, 0, tz * sgn}, UVQ, PANEL_WHITE, T_STUCCO);
  }
  out.quad({{at(u0 - th, proj, y0 + th), at(u0 + w + th, proj, y0 + th), at(u0 + w + th, 0, y0 + th), at(u0 - th, 0, y0 + th)}},
           {0, 1, 0}, UVQ, PANEL_WHITE, T_STUCCO);
  out.quad({{at(u0 - th, proj, y0), at(u0 + w + th, proj, y0), at(u0 + w + th, 0, y0), at(u0 - th, 0, y0)}},
           {0, -1, 0}, UVQ, Rgb{0.86, 0.84, 0.80}, T_STUCCO);
  for (const double f : {0.28, 0.74}) {
    const V3 c = at(u0 + w * f, proj * 0.7, 0);
    prism(out, c[0], c[2], floor, y0, th * 0.7, 10, PANEL_WHITE, T_STUCCO);
  }
  const double steps = jsMax(3, jsRound(floor / (H * 0.022)));
  const double rise = floor / steps;
  for (int s = 0; s < (int)steps; s++) {
    const double o = proj * 0.45 + s * rise * 1.8;
    const double y = (steps - s) * rise;
    out.quad({{at(u0 - th, o, 0), at(u0 + w + th, o, 0), at(u0 + w + th, o, y), at(u0 - th, o, y)}}, {nx, 0, nz}, UVQ, STONE, T_GRANITE);
    out.quad({{at(u0 - th, o, y), at(u0 + w + th, o, y), at(u0 + w + th, o - rise * 1.8, y), at(u0 - th, o - rise * 1.8, y)}},
             {0, 1, 0}, UVQ, STONE, T_GRANITE);
  }
}

// :454
inline void (patioCourt)(MeshBuilder& out, const Box& r, const Ring& ring, double H, double deck) {
  const double w = r.x1 - r.x0;
  const double d = r.z1 - r.z0;
  const Ring corner = {{r.x0, r.z0}, {r.x1, r.z0}, {r.x1, r.z1}, {r.x0, r.z1}};
  (cap)(out, corner, [&](const P2&) { return deck; }, Rgb{0.66, 0.66, 0.64}, T_GRANITE);
  const double par = H * 0.075;
  for (int i = 0; i < 4; i++) {
    const P2 a = corner[i];
    const P2 b = corner[(i + 1) % 4];
    const double mx = (a.x + b.x) / 2;
    const double mz = (a.z + b.z) / 2;
    const double ex = (b.z - a.z) / jsHypot({b.x - a.x, b.z - a.z});
    const double ez = -(b.x - a.x) / jsHypot({b.x - a.x, b.z - a.z});
    if ((inRing)(mx + ex * 0.6, mz + ez * 0.6, ring)) continue;
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const V3 t = {(b.x - a.x) / L, 0, (b.z - a.z) / L};
    const double th = par * 0.3;
    auto p = [&](double u, double y) -> V3 { return {a.x + t[0] * u, y, a.z + t[2] * u}; };
    auto q = [&](double u, double y) -> V3 { return {a.x + t[0] * u - ex * th, y, a.z + t[2] * u - ez * th}; };
    out.quad({{p(0, 0), p(L, 0), p(L, par), p(0, par)}}, {ex, 0, ez}, UVQ, STONE, T_GRANITE);
    out.quad({{q(0, 0), q(L, 0), q(L, par), q(0, par)}}, {-ex, 0, -ez}, UVQ, STONE, T_GRANITE);
    out.quad({{p(0, par), p(L, par), q(L, par), q(0, par)}}, {0, 1, 0}, UVQ, STONE, T_GRANITE);
  }
  const bool alongZ = !(w >= d);
  auto half = [&](int k) -> Box {
    return !alongZ ? Box{r.x0 + (w / 2) * k, r.x0 + (w / 2) * (k + 1), r.z0, r.z1}
                   : Box{r.x0, r.x1, r.z0 + (d / 2) * k, r.z0 + (d / 2) * (k + 1)};
  };
  auto mid = [&](const Box& b) -> P2 { return {(b.x0 + b.x1) / 2, (b.z0 + b.z1) / 2}; };
  auto probe = [&](const Box& b) -> int {
    int n = 0;
    for (const double s : {-1.0, 1.0}) {
      if ((inRing)(mid(b).x + s * w * 0.62, mid(b).z, ring)) n++;
      if ((inRing)(mid(b).x, mid(b).z + s * d * 0.62, ring)) n++;
    }
    return n;
  };
  const Box h0 = half(0);
  const Box h1 = half(1);
  const bool boatIs0 = probe(h0) >= probe(h1);
  const Box boatBox = boatIs0 ? h0 : h1;
  const Box poolBox = boatIs0 ? h1 : h0;

  const double inset = jsMin(poolBox.x1 - poolBox.x0, poolBox.z1 - poolBox.z0) * 0.18;
  const Box b{poolBox.x0 + inset, poolBox.x1 - inset, poolBox.z0 + inset, poolBox.z1 - inset};
  const double rim = deck + H * 0.05;
  const Ring basin = {{b.x0, b.z0}, {b.x1, b.z0}, {b.x1, b.z1}, {b.x0, b.z1}};
  for (int i = 0; i < 4; i++) {
    const P2 p = basin[i];
    const P2 q = basin[(i + 1) % 4];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    const double ex = (q.z - p.z) / L;
    const double ez = -(q.x - p.x) / L;
    out.quad({{{p.x, deck, p.z}, {q.x, deck, q.z}, {q.x, rim, q.z}, {p.x, rim, p.z}}}, {ex, 0, ez}, UVQ, STONE, T_GRANITE);
  }
  (cap)(out, basin, [&](const P2&) { return rim; }, STONE, T_GRANITE);
  const double wi = inset * 0.5;
  (cap)(out, Ring{{b.x0 + wi, b.z0 + wi}, {b.x1 - wi, b.z0 + wi}, {b.x1 - wi, b.z1 - wi}, {b.x0 + wi, b.z1 - wi}},
        [&](const P2&) { return rim - wi * 0.2; }, WATER, T_GLASS);

  const double bw = boatBox.x1 - boatBox.x0;
  const double bd = boatBox.z1 - boatBox.z0;
  const bool runX = bw >= bd;
  const double halfW = (runX ? bd : bw) * 0.26;
  const double cxm = (boatBox.x0 + boatBox.x1) / 2;
  const double czm = (boatBox.z0 + boatBox.z1) / 2;
  const double hi = H * 0.34;
  const double lo = H * 0.05;
  const P2 endA = runX ? P2{boatBox.x0, czm} : P2{cxm, boatBox.z0};
  const P2 endB = runX ? P2{boatBox.x1, czm} : P2{cxm, boatBox.z1};
  const double reach = jsMax(w, d) * 0.3;
  auto beyond = [&](const P2& p, double s) -> bool {
    return (inRing)(p.x + (runX ? s * reach : 0), p.z + (runX ? 0 : s * reach), ring);
  };
  const bool aIsInner = beyond(endA, -1) || !beyond(endB, 1);
  const double yA = aIsInner ? hi : lo;
  const double yB = aIsInner ? lo : hi;
  auto side = [&](double s) -> std::array<V3, 4> {
    const double ox = runX ? 0 : halfW * s;
    const double oz = runX ? halfW * s : 0;
    return {{{endA.x + ox, deck, endA.z + oz}, {endB.x + ox, deck, endB.z + oz}, {endB.x, deck + yB, endB.z}, {endA.x, deck + yA, endA.z}}};
  };
  for (const double s : {1.0, -1.0}) {
    const auto q = side(s);
    const V3 nrm = runX ? V3{0, halfW, s * (yA + yB) * 0.5} : V3{s * (yA + yB) * 0.5, halfW, 0};
    out.quad(q, nrm, UVQ, GLASS_LIGHT, T_GLASS);
  }
  for (int e = 0; e < 2; e++) {
    const P2 end = e == 0 ? endA : endB;
    const double y = e == 0 ? yA : yB;
    const double sgn = e == 0 ? -1 : 1;
    const double ox = runX ? 0 : halfW;
    const double oz = runX ? halfW : 0;
    out.quad({{{end.x - ox, deck, end.z - oz}, {end.x + ox, deck, end.z + oz}, {end.x, deck + y, end.z}, {end.x, deck + y, end.z}}},
             runX ? V3{sgn, 0, 0} : V3{0, 0, sgn}, UVQ, GLASS_LIGHT, T_GLASS);
  }
}

// :564
inline void ybcaGalleries_24563073(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = fit.height;
  const Box bb = (bounds)(ring);
  const double span = jsMin(bb.x1 - bb.x0, bb.z1 - bb.z0);

  struct Corner { double cx, cz; BoxS e; };
  std::vector<Corner> corners;
  for (const auto& c : std::array<std::array<double, 2>, 4>{{{bb.x1, bb.z1}, {bb.x1, bb.z0}, {bb.x0, bb.z1}, {bb.x0, bb.z0}}})
    corners.push_back({c[0], c[1], (emptyCorner)(ring, c[0], c[1], bb)});
  std::stable_sort(corners.begin(), corners.end(), [](const Corner& p, const Corner& q) { return q.e.score - p.e.score < 0; });
  const Corner cutC = corners[0];
  const Corner patioC = corners[1];
  const BoxS cut = cutC.e;
  const BoxS patio = patioC.e;
  const bool shaped = cut.score > span * 0.18;

  const int sxSide = cutC.cx == bb.x1 ? 0 : 1;
  const int szSide = cutC.cz == bb.z1 ? 2 : 3;
  const double innerX = cutC.cx == bb.x1 ? cut.x0 : cut.x1;
  const double innerZ = cutC.cz == bb.z1 ? cut.z0 : cut.z1;
  auto beyondZ = [&](const P2& p) { return cutC.cz == bb.z1 ? p.z < innerZ : p.z > innerZ; };
  auto beyondX = [&](const P2& p) { return cutC.cx == bb.x1 ? p.x < innerX : p.x > innerX; };
  auto armOf = [&](int side) {
    std::vector<int> got;
    for (int i = 0; i < (int)ring.size(); i++) {
      const Nrm e = (normalAt)(ring, i);
      if ((sideOf)(e.nx, e.nz) != side) continue;
      const P2 mid{(e.a.x + e.b.x) / 2, (e.a.z + e.b.z) / 2};
      if (!shaped || (side == sxSide ? beyondZ(mid) : beyondX(mid))) got.push_back(i);
    }
    return got;
  };
  auto total = [&](const std::vector<int>& ids) {
    double t = 0;
    for (int i : ids) t += (normalAt)(ring, i).L;
    return t;
  };
  const std::vector<int> armA = armOf(sxSide);
  const std::vector<int> armB = armOf(szSide);
  const int front = total(armA) >= total(armB) ? sxSide : szSide;
  const int other = front == sxSide ? szSide : sxSide;
  auto isStreet = [&](int s) { return s == front || s == other; };

  const std::vector<int>& frontEdges = front == sxSide ? armA : armB;
  auto near = [&](int i) {
    const Nrm e = (normalAt)(ring, i);
    return jsHypot({(e.a.x + e.b.x) / 2 - cutC.cx, (e.a.z + e.b.z) / 2 - cutC.cz});
  };
  int vaultEdge = -1;
  if (!frontEdges.empty()) {
    std::vector<int> s = frontEdges;
    std::stable_sort(s.begin(), s.end(), [&](int p, int q) { return near(p) - near(q) < 0; });
    vaultEdge = s[0];
  }
  int entryEdge = -1;
  {
    std::vector<int> s;
    for (int i : frontEdges) if (i != vaultEdge) s.push_back(i);
    std::stable_sort(s.begin(), s.end(), [&](int p, int q) { return (normalAt)(ring, q).L - (normalAt)(ring, p).L < 0; });
    if (!s.empty()) entryEdge = s[0];
  }

  double Hbay = H * 0.78;
  Ring mass = ring;
  std::optional<Ring> bay;
  struct Vault { P2 mid; Nrm e; double r, depth; };
  std::optional<Vault> vault;
  if (vaultEdge >= 0) {
    const Nrm e = (normalAt)(ring, vaultEdge);
    const double r = e.L / 6;
    if (r > H * 0.08) {
      Hbay = jsMin(H * 0.78, H * 1.06 - r);
      const P2 mid{(e.a.x + e.b.x) / 2, (e.a.z + e.b.z) / 2};
      const double deep = (depthInward)(ring, mid, -e.nx, -e.nz);
      const double depth = jsMax(r * 1.6, jsMin(e.L, deep - r * 0.4));
      double hold = 0;
      P2 inA = e.a;
      P2 inB = e.b;
      for (const double f : {0.02, 0.05, 0.09, 0.15}) {
        hold = e.L * f;
        inA = {e.a.x + e.tx * hold - e.nx * depth, e.a.z + e.tz * hold - e.nz * depth};
        inB = {e.b.x - e.tx * hold - e.nx * depth, e.b.z - e.tz * hold - e.nz * depth};
        if ((inRing)(inA.x, inA.z, ring) && (inRing)(inB.x, inB.z, ring)) break;
      }
      const P2 outA{e.a.x + e.tx * hold, e.a.z + e.tz * hold};
      const P2 outB{e.b.x - e.tx * hold, e.b.z - e.tz * hold};
      bay = Ring{outA, outB, inB, inA};
      mass.clear();
      for (int i = 0; i < (int)ring.size(); i++) {
        mass.push_back(ring[i]);
        if (i == vaultEdge) { mass.push_back(outA); mass.push_back(inA); mass.push_back(inB); mass.push_back(outB); }
      }
      const double bw = jsHypot({outB.x - outA.x, outB.z - outA.z});
      vault = Vault{{(outA.x + outB.x) / 2, (outA.z + outB.z) / 2}, e, bw / 6, depth};
    }
  }

  const double deck = jsMin(DECK_H, H * 0.35);
  const double pitch = H * 0.075;
  const double rib = H * 0.012;
  const double baseH = deck;
  const double sill = deck + (H - deck) * 0.22;
  auto wall = [&](const Ring& poly, double top) {
    for (int i = 0; i < (int)poly.size(); i++) {
      const P2 a = poly[i];
      const P2 b = poly[(i + 1) % poly.size()];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.4) continue;
      const double nx = (b.z - a.z) / L;
      const double nz = -(b.x - a.x) / L;
      const int s = (sideOf)(nx, nz);
      const P2 mid{(a.x + b.x) / 2, (a.z + b.z) / 2};
      const bool onArm = !shaped || (s == sxSide ? beyondZ(mid) : beyondX(mid));
      if (isStreet(s) && onArm) (ribbedWall)(out, a, b, baseH, top, pitch, rib);
      else (panelWall)(out, a, b, deck, sill, top);
    }
  };
  wall(mass, H);
  (cap)(out, mass, [&](const P2&) { return H; }, ROOF, T_CONCRETE);
  if (bay) {
    wall(*bay, Hbay);
    (cap)(out, *bay, [&](const P2&) { return Hbay; }, ROOF, T_CONCRETE);
  }

  if (vault) {
    const P2 mid = vault->mid;
    const Nrm e = vault->e;
    const double r = vault->r, depth = vault->depth;
    for (int k = -1; k <= 1; k++) {
      const P2 c{mid.x + e.tx * k * 2 * r, mid.z + e.tz * k * 2 * r};
      (barrelVault)(out, c, e.tx, e.tz, e.nx, e.nz, Hbay, r, depth, r * 0.28);
    }
  }

  if (entryEdge >= 0) {
    const Nrm e = (normalAt)(ring, entryEdge);
    (entrance)(out, e.a, e.b, H, rib, deck);
  }

  if (patio.score > span * 0.07) (patioCourt)(out, Box{patio.x0, patio.x1, patio.z0, patio.z1}, ring, H, deck);
}

// :738
inline void (gridPanelWall)(MeshBuilder& out, const P2& a, const P2& b, double y1, double base, const Rgb& colour) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.4) return;
  if (blank_wall::BW_ON && L > 5) { blank_wall::wall(out, a, b, (b.z - a.z) / L, -(b.x - a.x) / L, 0, y1, colour, blank_wall::PANELS, true); return; }   // (port) thin joints from the shader, not strips 20 cm wide
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  auto at = [&](double u, double o, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
  out.quad({{at(0, 0, base), at(L, 0, base), at(L, 0, y1), at(0, 0, y1)}}, {nx, 0, nz}, UVQ, colour, T_STUCCO);
  out.quad({{at(0, 0.12, 0), at(L, 0.12, 0), at(L, 0.12, base), at(0, 0.12, base)}}, {nx, 0, nz}, UVQ, STONE, T_GRANITE);
  out.quad({{at(0, 0.12, base), at(L, 0.12, base), at(L, 0, base), at(0, 0, base)}}, {0, 1, 0}, UVQ, STONE, T_GRANITE);
  const double pitch = jsMax(1.5, (y1 - base) / 5);
  const double j = jsMin(0.1, pitch * 0.05);
  const double cols = jsMax(1, jsRound(L / pitch));
  const Rgb jc = {colour[0] * 0.82, colour[1] * 0.82, colour[2] * 0.83};
  for (int k = 1; k < (int)cols; k++) {
    const double u = (L * k) / cols;
    out.quad({{at(u - j, 0.05, base), at(u + j, 0.05, base), at(u + j, 0.05, y1), at(u - j, 0.05, y1)}}, {nx, 0, nz}, UVQ, jc, T_STUCCO);
  }
  const double rows = jsMax(1, jsRound((y1 - base) / pitch));
  for (int k = 1; k < (int)rows; k++) {
    const double y = base + ((y1 - base) * k) / rows;
    out.quad({{at(0, 0.05, y - j), at(L, 0.05, y - j), at(L, 0.05, y + j), at(0, 0.05, y + j)}}, {nx, 0, nz}, UVQ, jc, T_STUCCO);
  }
}

// :775
inline double (firstSlab)(const Ring& ring, bool axisZ, double at, double from, double sgn) {
  std::vector<double> hits;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double va = axisZ ? a.z : a.x;
    const double vb = axisZ ? b.z : b.x;
    if ((va > at) == (vb > at)) continue;
    const double t = (at - va) / (vb - va);
    hits.push_back(axisZ ? a.x + (b.x - a.x) * t : a.z + (b.z - a.z) * t);
  }
  if (hits.size() < 2) return from;
  if (sgn > 0) std::sort(hits.begin(), hits.end(), [](double p, double q) { return p > q; });
  else std::sort(hits.begin(), hits.end());
  return hits[1];
}

// :797
inline void (hexLogo)(MeshBuilder& out, double cx, double cy, double cz, double nx, double nz, double r, const Rgb& colour) {
  const double tx = nz;
  const double tz = -nx;
  auto p = [&](int i) -> V3 {
    const double a = ((double)i / 6) * M_PI * 2 + M_PI / 6;
    return {cx + tx * jsCos(a) * r, cy + jsSin(a) * r, cz + tz * jsCos(a) * r};
  };
  for (int i = 0; i < 6; i += 2) out.quad({{{cx, cy, cz}, p(i), p(i + 1), p(i + 2)}}, {nx, 0, nz}, UVQ, colour, T_STUCCO);
}

// parts.ts:643 notch (edge form only, which is what the theatre calls)
inline double signedArea_(const Ring& ring) {
  double a = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 p = ring[i]; const P2 q = ring[(i + 1) % ring.size()]; a += p.x * q.z - q.x * p.z; }
  return a / 2;
}
struct Notched { Ring ring, cut; };
inline Notched (notch)(const Ring& ring, int edge, double along, double wideIn, double deepIn) {
  const double wide = jsMax(0.02, jsMin(0.9, wideIn));
  const double deep = jsMax(0.02, jsMin(0.9, deepIn));
  const int n = (int)ring.size();
  Ring out;
  Ring cut;
  const int i = ((edge % n) + n) % n;
  const EdgeAt e = edgeAt(ring, i);
  const double u0 = jsMax(0, (along - wide / 2)) * e.L;
  const double u1 = jsMin(1, (along + wide / 2)) * e.L;
  const double d = deep * e.L;
  auto P = [&](double u, double o) -> P2 { return {e.a.x + e.tx * u - e.nx * o, e.a.z + e.tz * u - e.nz * o}; };
  const P2 q0 = P(u0, 0);
  const P2 q1 = P(u0, d);
  const P2 q2 = P(u1, d);
  const P2 q3 = P(u1, 0);
  for (int k = 0; k < n; k++) {
    out.push_back(ring[k]);
    if (k == i) { out.push_back(q0); out.push_back(q1); out.push_back(q2); out.push_back(q3); }
  }
  cut = {q0, q3, q2, q1};
  if (signedArea_(cut) * signedArea_(ring) < 0) std::reverse(cut.begin(), cut.end());
  return {out, cut};
}

inline const Rgb DARK_PANEL{0.13, 0.13, 0.145};  // :833
inline const Rgb CANOPY_RED{0.70, 0.11, 0.10};

// :848
inline void ybcaTheatre_24563077(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = fit.height;
  const Box bb = (bounds)(ring);
  const bool axisZ = !(bb.x1 - bb.x0 >= bb.z1 - bb.z0);
  const bool crossX = axisZ;  // cross === 'x' exactly when axis === 'z'
  const double lo = !axisZ ? bb.x0 : bb.z0;
  const double hi = !axisZ ? bb.x1 : bb.z1;
  const double span = hi - lo;
  if (span < 1) return;

  const int N = 64;
  auto atK = [&](int k) { return lo + (span * k) / N; };
  auto width = [&](int k) { return (crossExtent)(ring, axisZ, atK(k)); };
  auto usable = [&](int k) { return k > N * 0.14 && k < N * 0.86 && width(k) > 0; };
  int k1 = -1;
  for (int k = 0; k <= N; k++) if (usable(k) && (k1 < 0 || width(k) < width(k1))) k1 = k;
  int k2 = -1;
  for (int k = 0; k <= N; k++) {
    if (!usable(k) || k1 < 0 || std::abs(k - k1) < N * 0.15) continue;
    if (k2 < 0 || width(k) < width(k2)) k2 = k;
  }
  if (k1 < 0 || k2 < 0) return;
  const double jointC = (atK(k1) + atK(k2)) / 2;
  const double halfMid = jsMax(std::abs(atK(k1) - atK(k2)) / 2, span * 0.13);
  const double sA = jsMax(lo + span * 0.12, jointC - halfMid);
  const double sB = jsMin(hi - span * 0.12, jointC + halfMid);

  const Ring endHigh = (clipHalf)(ring, axisZ, sB, true);
  const Ring middle = (clipHalf)((clipHalf)(ring, axisZ, sA, true), axisZ, sB, false);
  const Ring endLow = (clipHalf)(ring, axisZ, sA, false);
  if (endHigh.size() < 3 || middle.size() < 3 || endLow.size() < 3) return;
  const bool cubeUp = (polyArea)(endHigh) < (polyArea)(endLow);
  const Ring cubePoly = cubeUp ? endHigh : endLow;
  const Ring towerPoly = cubeUp ? endLow : endHigh;
  const double sMid = cubeUp ? sB - (sB - sA) * 0.62 : sA + (sB - sA) * 0.62;
  const Ring darkBand = (clipHalf)(middle, axisZ, sMid, cubeUp);
  const Ring smallBand = (clipHalf)(middle, axisZ, sMid, !cubeUp);

  double plus = 0;
  double minus = 0;
  for (int i = 0; i < (int)ring.size(); i++) {
    const Nrm e = (normalAt)(ring, i);
    const double n = crossX ? e.nx : e.nz;
    if (std::abs(n) < 0.7) continue;
    if (n > 0) plus += e.L;
    else minus += e.L;
  }
  const double sgn = minus >= plus ? -1 : 1;
  const double nx = crossX ? sgn : 0;
  const double nz = crossX ? 0 : sgn;
  auto faceOf = [&](const Ring& poly) -> double {
    const Box b = (bounds)(poly);
    return crossX ? (sgn < 0 ? b.x0 : b.x1) : (sgn < 0 ? b.z0 : b.z1);
  };
  auto pt = [&](double along, double across) -> P2 { return !axisZ ? P2{along, across} : P2{across, along}; };
  auto alongOf = [&](const P2& p) { return !axisZ ? p.x : p.z; };
  auto midAlong = [&](const Ring& poly) {
    const Box b = (bounds)(poly);
    return !axisZ ? (b.x0 + b.x1) / 2 : (b.z0 + b.z1) / 2;
  };

  const double deck = jsMin(DECK_H, H * 0.25);
  auto blockOf = [&](const Ring& poly) -> Ring {
    const Box b = (bounds)(poly);
    const double aLo = !axisZ ? b.x0 : b.z0;
    const double aHi = !axisZ ? b.x1 : b.z1;
    const double front = faceOf(poly);
    double back = front - sgn * 1e6;
    for (int k = 0; k <= 8; k++) {
      const double st = aLo + (aHi - aLo) * (0.08 + (0.84 * k) / 8);
      const double f = (firstSlab)(ring, axisZ, st, front, sgn);
      if (sgn < 0 ? f < back : f > back) back = f;
    }
    if (!std::isfinite(back) || std::abs(back - front) < 0.5) return poly;
    return {pt(aLo, front), pt(aHi, front), pt(aHi, back), pt(aLo, back)};
  };
  const Ring darkPoly = blockOf(darkBand);
  const Ring smallPoly = blockOf(smallBand);

  const double above = H - deck;
  const double Hcube = deck + above * 0.63;
  const double Hdark = deck + above * 0.74;
  const double Hsmall = deck + above * 0.52;
  const double baseCourse = H * 0.055;
  auto wallsOf = [&](const Ring& poly, double y1, const Rgb& colour, double tag, double y0 = 0) {
    for (int i = 0; i < (int)poly.size(); i++) {
      const P2 a = poly[i];
      const P2 b = poly[(i + 1) % poly.size()];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.4) continue;
      const double ex = (b.z - a.z) / L;
      const double ez = -(b.x - a.x) / L;
      const double outward = crossX ? ex : ez;
      if (outward * sgn < -0.7 && y1 > baseCourse * 2 && y0 < 0.01) (gridPanelWall)(out, a, b, y1, baseCourse, PANEL_WHITE);
      else if (blank_wall::BW_ON && L > 5 && y1 - y0 > 3) blank_wall::wall(out, a, b, ex, ez, y0, y1, colour, colour[0] < 0.45 ? blank_wall::TILES : blank_wall::PANELS, y0 < .3);   // (port)
      else out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, {ex, 0, ez}, UVQ, colour, tag);
    }
  };
  wallsOf(darkPoly, Hdark, DARK_PANEL, T_STUCCO);
  (cap)(out, darkPoly, [&](const P2&) { return Hdark; }, DARK_PANEL, T_STUCCO);
  wallsOf(smallPoly, Hsmall, PANEL_WHITE, T_STUCCO);
  (cap)(out, smallPoly, [&](const P2&) { return Hsmall; }, ROOF, T_CONCRETE);
  const Box tb = (bounds)(towerPoly);
  int passageEdge = -1;
  double passageLen = 0;
  for (int i = 0; i < (int)towerPoly.size(); i++) {
    const P2 pa = towerPoly[i];
    const P2 pb = towerPoly[(i + 1) % towerPoly.size()];
    const double L = jsHypot({pb.x - pa.x, pb.z - pa.z});
    if (L < 0.4) continue;
    const double ex = (pb.z - pa.z) / L;
    const double ez = -(pb.x - pa.x) / L;
    const double outward = crossX ? ex : ez;
    if (outward * sgn < -0.7 && L > passageLen) { passageLen = L; passageEdge = i; }
  }
  const double PASSAGE_H = deck;
  Ring groundTowerPoly = towerPoly;
  std::optional<Ring> passageCut;
  if (passageEdge >= 0) {
    const Notched bite = (notch)(towerPoly, passageEdge, 0.5, 0.85, 0.18);
    groundTowerPoly = bite.ring;
    passageCut = bite.cut;
  }
  wallsOf(groundTowerPoly, PASSAGE_H, PANEL_WHITE, T_STUCCO);
  wallsOf(towerPoly, H, PANEL_WHITE, T_STUCCO, PASSAGE_H);
  (cap)(out, towerPoly, [&](const P2&) { return H; }, ROOF, T_CONCRETE);
  if (passageCut) {
    (cap)(out, *passageCut, [&](const P2&) { return PASSAGE_H; }, DARK_PANEL, T_STUCCO, V3{0, -1, 0});
    (cap)(out, *passageCut, [&](const P2&) { return 0.02; }, STONE, T_GRANITE);
  }
  const double frontT = faceOf(towerPoly);
  (void)frontT;
  (void)tb;
  wallsOf(cubePoly, deck, STONE, T_GRANITE);
  {
    TowerFace f;
    f.kind = FaceKind::curtain; f.wall = PANEL_WHITE; f.glass = GLASS_LIGHT; f.material = "metal";
    f.pitch = jsMax(2, H * 0.06); f.floor = jsMax(3.2, H * 0.12);
    faceBand(out, cubePoly, deck, Hcube, f);
  }
  (cap)(out, cubePoly, [&](const P2&) { return Hcube; }, ROOF, T_CONCRETE);

  const Box cbb0 = (bounds)(cubePoly);
  const double cLo = !axisZ ? cbb0.x0 : cbb0.z0;
  const double cHi = !axisZ ? cbb0.x1 : cbb0.z1;
  const double grow = (cHi - cLo) * 0.22;
  const double a0 = cubeUp ? cLo - grow : cLo;
  const double a1 = cubeUp ? cHi : cHi + grow;
  const double faceAll = faceOf(cubePoly);
  const double treads = jsMax(4, jsRound(deck / (H * 0.019)));
  const double rise = deck / treads;
  const double going = rise * 1.9;
  for (int s = 0; s < (int)treads; s++) {
    const double y0 = s * rise;
    const double y1 = (s + 1) * rise;
    const double off = (treads - s) * going;
    const double c0 = faceAll + sgn * off;
    const double c1 = faceAll + sgn * (off - going);
    const P2 p0 = pt(a0, c0);
    const P2 p1 = pt(a1, c0);
    const P2 q0 = pt(a0, c1);
    const P2 q1 = pt(a1, c1);
    out.quad({{{p0.x, y0, p0.z}, {p1.x, y0, p1.z}, {p1.x, y1, p1.z}, {p0.x, y1, p0.z}}}, {nx, 0, nz}, UVQ, STONE, T_GRANITE);
    out.quad({{{p0.x, y1, p0.z}, {p1.x, y1, p1.z}, {q1.x, y1, q1.z}, {q0.x, y1, q0.z}}}, {0, 1, 0}, UVQ, STONE, T_GRANITE);
    const std::array<std::array<P2, 2>, 2> ends = {{{p0, q0}, {p1, q1}}};
    const double sgs[2] = {-1, 1};
    for (int ei = 0; ei < 2; ei++) {
      const P2 g = ends[ei][0], h = ends[ei][1];
      const double sg = sgs[ei];
      out.quad({{{g.x, 0, g.z}, {h.x, 0, h.z}, {h.x, y1, h.z}, {g.x, y1, g.z}}}, {nz * sg, 0, -nx * sg}, UVQ, STONE, T_GRANITE);
    }
  }
  const double railY = deck + H * 0.028;
  for (const double e : {a0 + (a1 - a0) * 0.04, a0 + (a1 - a0) * 0.96}) {
    const P2 near = pt(e, faceAll + sgn * going * treads);
    const P2 far = pt(e, faceAll + sgn * going * 0.3);
    prism(out, near.x, near.z, 0, railY - deck + rise, H * 0.0035, 6, PANEL_WHITE, T_METAL);
    prism(out, far.x, far.z, deck - rise, railY, H * 0.0035, 6, PANEL_WHITE, T_METAL);
    out.quad({{{near.x, railY - deck + rise, near.z}, {far.x, railY, far.z}, {far.x, railY - H * 0.007, far.z},
               {near.x, railY - deck + rise - H * 0.007, near.z}}}, {nx, 0, nz}, UVQ, PANEL_WHITE, T_METAL);
  }

  const double cubeFace = faceOf(cubePoly);
  const Box cb = (bounds)(cubePoly);
  const double cLen = !axisZ ? cb.x1 - cb.x0 : cb.z1 - cb.z0;
  const double cMid = midAlong(cubePoly);
  const double cw = cLen * 0.3;
  const double cProj = cLen * 0.11;
  const double cy = deck + (Hcube - deck) * 0.42;
  const double cth = H * 0.012;
  {
    const double o0 = cubeFace;
    const double o1 = cubeFace + sgn * cProj;
    const P2 e0 = pt(cMid - cw / 2, o0);
    const P2 e1 = pt(cMid + cw / 2, o0);
    const P2 f0 = pt(cMid - cw / 2, o1);
    const P2 f1 = pt(cMid + cw / 2, o1);
    out.quad({{{f0.x, cy, f0.z}, {f1.x, cy, f1.z}, {f1.x, cy + cth, f1.z}, {f0.x, cy + cth, f0.z}}}, {nx, 0, nz}, UVQ, CANOPY_RED, T_METAL);
    out.quad({{{f0.x, cy + cth, f0.z}, {f1.x, cy + cth, f1.z}, {e1.x, cy + cth, e1.z}, {e0.x, cy + cth, e0.z}}}, {0, 1, 0}, UVQ, CANOPY_RED, T_METAL);
    out.quad({{{f0.x, cy, f0.z}, {f1.x, cy, f1.z}, {e1.x, cy, e1.z}, {e0.x, cy, e0.z}}}, {0, -1, 0}, UVQ, CANOPY_RED, T_METAL);
    const P2 gs[2] = {e0, e1};
    const double sgs[2] = {-1, 1};
    for (int gi = 0; gi < 2; gi++) {
      const P2 g = gs[gi];
      const double sg = sgs[gi];
      const P2 h = pt(alongOf(g), o1);
      out.quad({{{g.x, cy, g.z}, {h.x, cy, h.z}, {h.x, cy + cth, h.z}, {g.x, cy + cth, g.z}}}, {nz * sg, 0, -nx * sg}, UVQ, CANOPY_RED, T_METAL);
    }
    for (const double f : {0.15, 0.85}) {
      const P2 c = pt(cMid - cw / 2 + cw * f, cubeFace + sgn * cProj * 0.85);
      prism(out, c.x, c.z, 0, cy, H * 0.004, 8, PANEL_WHITE, T_METAL);
    }
  }

  {
    const double seamNear = cubeUp ? sB : sA;
    const double far = cubeUp ? (!axisZ ? cb.x1 : cb.z1) : (!axisZ ? cb.x0 : cb.z0);
    const double dir = jsOr1(jsSign(far - seamNear));
    const double rLen = cLen * 0.34;
    const double rW = cProj * 1.5;
    const double u0 = far - dir * rLen;
    const double o0 = cubeFace + sgn * rW;
    const int steps2 = 6;
    const double cInset = rW * 0.22;
    for (int k = 0; k < steps2; k++) {
      const double uA = u0 + dir * rLen * ((double)k / steps2);
      const double uB = u0 + dir * rLen * ((double)(k + 1) / steps2);
      const double yA = (deck * k) / steps2;
      const double yB = (deck * (k + 1)) / steps2;
      const P2 pA = pt(uA, o0);
      const P2 pB = pt(uB, o0);
      const P2 qA = pt(uA, cubeFace);
      const P2 qB = pt(uB, cubeFace);
      out.quad({{{pA.x, yA, pA.z}, {pB.x, yB, pB.z}, {qB.x, yB, qB.z}, {qA.x, yA, qA.z}}}, {0, 1, 0}, UVQ, STONE, T_GRANITE);
      out.quad({{{pA.x, 0, pA.z}, {pB.x, 0, pB.z}, {pB.x, yB + H * 0.028, pB.z}, {pA.x, yA + H * 0.028, pA.z}}},
               {nx, 0, nz}, UVQ, PANEL_WHITE, T_STUCCO);
      out.quad({{{pA.x, yA + H * 0.028, pA.z}, {pB.x, yB + H * 0.028, pB.z}, {qB.x, yB + H * 0.028, qB.z},
                 {qA.x, yA + H * 0.028, qA.z}}}, {0, 1, 0}, UVQ, PANEL_WHITE, T_STUCCO);
      const double cyA = yA + H * 0.075;
      const double cyB = yB + H * 0.075;
      const double th = H * 0.008;
      const P2 gA = pt(uA, o0 - sgn * cInset);
      const P2 gB = pt(uB, o0 - sgn * cInset);
      const P2 hA = pt(uA, cubeFace);
      const P2 hB = pt(uB, cubeFace);
      out.quad({{{gA.x, cyA + th, gA.z}, {gB.x, cyB + th, gB.z}, {hB.x, cyB + th, hB.z}, {hA.x, cyA + th, hA.z}}},
               {0, 1, 0}, UVQ, PANEL_WHITE, T_STUCCO);
      out.quad({{{gA.x, cyA, gA.z}, {gB.x, cyB, gB.z}, {hB.x, cyB, hB.z}, {hA.x, cyA, hA.z}}},
               {0, -1, 0}, UVQ, Rgb{0.82, 0.82, 0.81}, T_STUCCO);
      out.quad({{{gA.x, cyA, gA.z}, {gB.x, cyB, gB.z}, {gB.x, cyB + th, gB.z}, {gA.x, cyA + th, gA.z}}},
               {nx, 0, nz}, UVQ, PANEL_WHITE, T_STUCCO);
      prism(out, gA.x, gA.z, yA + H * 0.028, cyA, H * 0.0035, 6, PANEL_WHITE, T_METAL);
    }
    {
      const P2 e0 = pt(u0, o0);
      const P2 e1 = pt(u0, cubeFace);
      out.quad({{{e0.x, 0, e0.z}, {e1.x, 0, e1.z}, {e1.x, H * 0.028, e1.z}, {e0.x, H * 0.028, e0.z}}},
               {-nz * dir, 0, nx * dir}, UVQ, PANEL_WHITE, T_STUCCO);
    }
  }

  const double heading = jsAtan2(nx, nz);  // :924
  const std::string NAME = "Yerba Buena Theater";   // (port) our own words, no sponsor  // :1243
  {
    const double capH = cLen * 0.034;
    const P2 p = pt(cMid, cubeFace);  // :1246
    { SignSpec ss; ss.type = "flat"; ss.text = NAME; ss.h = capH; ss.face = "grotesque"; ss.colour = Rgb{0.97, 0.97, 0.98}; ss.tracking = 0.06; ss.lit = "front"; ss.w = cw * 2.6; ss.standoff = 0.08; sign(out, ss, signPoint(p.x, deck + (Hcube - deck) * 0.68, p.z, heading)); }  // :1247
    const P2 hx = pt(cMid + cw * 1.35, cubeFace);
    if (!blank_wall::BW_ON) (hexLogo)(out, hx.x, deck + (Hcube - deck) * 0.68, hx.z, nx, nz, capH * 1.5, Rgb{0.93, 0.94, 0.95});   // (port) a sponsor's mark: left out
  }
  {
    const double tLen = !axisZ ? tb.x1 - tb.x0 : tb.z1 - tb.z0;
    const double tMid = midAlong(towerPoly);
    const double capH = tLen * 0.045;
    const P2 p = pt(tMid, frontT);  // :1256
    { SignSpec ss; ss.type = "flat"; ss.text = NAME; ss.h = capH; ss.face = "grotesque"; ss.colour = Rgb{0.42, 0.44, 0.47}; ss.tracking = 0.06; ss.lit = "none"; ss.w = tLen * 0.62; ss.standoff = 0.08; sign(out, ss, signPoint(p.x, H * 0.74, p.z, heading)); }  // :1258
    const P2 hx = pt(tMid - tLen * 0.38, frontT);
    if (!blank_wall::BW_ON) (hexLogo)(out, hx.x, H * 0.74, hx.z, nx, nz, capH * 1.6, Rgb{0.42, 0.44, 0.47});   // (port) a sponsor's mark: left out
  }
}

}  // namespace lmt27_ybca_ts
}  // namespace geo
