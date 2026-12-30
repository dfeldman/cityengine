// paris/batch7/defense.ts — defenseGreen, tourTriangle and tourCoupoleFar (La Defense), line by line.
// `// defense.ts:N` tags on every block. Uses tower.hpp towerRing/insetRing/tower, mesh_builder.hpp capPolygon,
// kit.hpp hex/shade, jsnum.hpp (jsHypot, jsRound, jsMax, jsMin), js_trig.hpp (jsSin, jsCos).
// The TS file-local helpers live in geo::batch7_defense_ts. tourCoupoleFar takes the early-return branch of
// coupole() (far = true); the near branch belongs to tourCoupole.ts and is not ported here.
#pragma once
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace batch7_defense_ts {  // defense.ts's file-local names
// defense.ts:12
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// defense.ts:13
inline const double GLASS = surfaceTag("glass");
// defense.ts:14
inline const double METAL = surfaceTag("metal");

// defense.ts:19 — a skin: its glass, an optional fin colour and fin spacing, and a module height
struct Skin {
  std::string glass;
  std::optional<std::string> fin;
  std::optional<double> every;
  std::optional<double> module;
};

// defense.ts:20
inline double hash(double a, double b) {
  const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return v - std::floor(v);
}

// defense.ts:21 — lobby(colour = '#39444b')
inline BaseSpec lobby(const std::string& colour = "#39444b") {
  BaseSpec b;
  b.height = 8;
  b.face.kind = FaceKind::blank;
  b.face.wall = hex(colour);
  b.face.material = "concrete";
  return b;
}

// defense.ts:22 — skinned(out, ring, y0, y1, k): storeys of panes, a metal band each row, and optional fins
inline void skinned(MeshBuilder& out, const Ring& ring, double y0, double y1, const Skin& k) {
  const Rgb glass = hex(k.glass);
  const double module = k.module ? *k.module : 7.6, pane = 4.6;
  const double rows = jsMax(1, jsRound((y1 - y0) / module)), h = (y1 - y0) / rows;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.3) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
    const V3 n{nx, 0, nz};
    auto P3 = [&](double u, double y, double o) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    const double cols = jsMax(1, jsRound(L / pane)), w = L / cols;
    for (int r = 0; r < (int)rows; r++) {
      const double ya = y0 + r * h, yb = ya + h;
      for (int c = 0; c < (int)cols; c++) {
        const double tone = 0.86 + hash(a.x + c * 1.3, a.z + r * 2.1) * 0.3;
        out.quad({P3(c * w, ya, 0.08), P3((c + 1) * w, ya, 0.08), P3((c + 1) * w, yb, 0.08), P3(c * w, yb, 0.08)}, n, UV,
                 shade(glass, tone), GLASS);
      }
      out.quad({P3(0, ya, 0.12), P3(L, ya, 0.12), P3(L, ya + 0.9, 0.12), P3(0, ya + 0.9, 0.12)}, n, UV, shade(glass, 0.62), METAL);
    }
    if (k.fin) {
      const Rgb fin = hex(*k.fin);
      const double every = k.every ? *k.every : 7;
      const int m = (int)jsMax(1, jsRound(L / every));
      for (int c = 0; c <= m; c++) {
        const double u = (L * c) / m;
        out.quad({P3(jsMax(0, u - 0.3), y0, 0.5), P3(jsMin(L, u + 0.3), y0, 0.5), P3(jsMin(L, u + 0.3), y1, 0.5),
                  P3(jsMax(0, u - 0.3), y1, 0.5)}, n, UV, fin, METAL);
      }
    }
  }
}

// defense.ts:52 — raised(o): tower.ts draws the base, the setbacks and the crown on a plain core; the skins go on it
struct RaisedTier { double to = 0; std::optional<double> inset; Skin skin; };
struct RaisedSpec {
  double height = 0;
  std::string roof;
  std::optional<BaseSpec> base;
  std::vector<RaisedTier> tiers;
  std::optional<Crown> crown;
};
inline void raised(MeshBuilder& out, const Fit& fit, const RaisedSpec& o) {
  TowerSpec s;
  s.height = o.height;
  s.roof = hex(o.roof);
  s.base = o.base;
  s.crown = o.crown;
  for (const RaisedTier& t : o.tiers) {
    Tier tier;
    tier.to = t.to;
    tier.inset = t.inset;
    tier.face.kind = FaceKind::blank;
    tier.face.wall = shade(hex(t.skin.glass), 0.8);
    tier.face.material = "concrete";
    s.tiers.push_back(tier);
  }
  tower(out, fit, s);
  const double H = fit.height > 0.6 * o.height && fit.height < 1.6 * o.height ? fit.height : o.height;
  Ring ring = towerRing(fit);
  double y = o.base ? o.base->height : 0;
  for (const RaisedTier& t : o.tiers) {
    if (t.inset) ring = insetRing(ring, *t.inset);
    const double top = t.to <= 1.5 ? t.to * H : t.to;
    if (top > y) skinned(out, ring, y, top, t.skin);
    y = jsMax(y, top);
  }
}

// defense.ts:66 — ROOF: a parapet of concrete
inline Crown roofCrown() {
  Crown c;
  c.kind = "parapet";
  c.height = 2;
  c.colour = hex("#5a6368");
  c.material = "concrete";
  return c;
}

// defense.ts:70 — loft(out, at, y0, y1, step, glass, line, roof): storeys of glass, a slab line each, a capped top
inline void loft(MeshBuilder& out, const std::function<Ring(double)>& at, double y0, double y1, double step, const Rgb& glass,
                 const Rgb& line, const Rgb& roof) {
  const double n = jsMax(1, jsRound((y1 - y0) / step));
  const double h = (y1 - y0) / n;
  for (int k = 0; k < (int)n; k++) {
    const double ya = y0 + k * h, yb = ya + h;
    const Ring ra = at(ya), rb = at(yb);
    for (size_t i = 0; i < ra.size(); i++) {
      const size_t j = (i + 1) % ra.size();
      const P2 a = ra[i], b = ra[j], c = rb[j], d = rb[i];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.1) continue;
      const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
      out.quad({V3{a.x, ya, a.z}, V3{b.x, ya, b.z}, V3{c.x, yb, c.z}, V3{d.x, yb, d.z}}, V3{nx, 0, nz}, UV, glass, GLASS);
      // the floor's slab line
      const double t = 0.9 / h;
      const P2 e{a.x + (d.x - a.x) * t, a.z + (d.z - a.z) * t}, f{b.x + (c.x - b.x) * t, b.z + (c.z - b.z) * t};
      const double o = 0.06;
      out.quad({V3{a.x + nx * o, ya, a.z + nz * o}, V3{b.x + nx * o, ya, b.z + nz * o}, V3{f.x + nx * o, ya + 0.9, f.z + nz * o},
                V3{e.x + nx * o, ya + 0.9, e.z + nz * o}}, V3{nx, 0, nz}, UV, line, METAL);
    }
  }
  capPolygon(out, at(y1), y1, roof, 0);
}

// defense.ts:95 — perimeterAt(r, t, off): the point t of the way round the ring (t wraps), offset off inward
struct PerimeterPoint { P2 p; double nx; double nz; };
inline PerimeterPoint perimeterAt(const Ring& r, double t, double off) {
  double total = 0;
  for (size_t i = 0; i < r.size(); i++) total += jsHypot({r[(i + 1) % r.size()].x - r[i].x, r[(i + 1) % r.size()].z - r[i].z});
  double s = std::fmod(std::fmod(t, 1.0) + 1.0, 1.0) * total;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (s <= L && L > 0) {
      const double u = s / L;
      const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
      return {P2{a.x + (b.x - a.x) * u + nx * off, a.z + (b.z - a.z) * u + nz * off}, nx, nz};
    }
    s -= L;
  }
  return {r[0], 1, 0};
}

// defense.ts:112 — lattice(out, at, y0, y1, pitch, rise, w, colour, off): struts rising both ways round the perimeter
inline void lattice(MeshBuilder& out, const std::function<Ring(double)>& at, double y0, double y1, double pitch, double rise, double w,
                    const Rgb& colour, double off = 0.45) {
  const Ring r0 = at(y0);
  double total = 0;
  for (size_t i = 0; i < r0.size(); i++) total += jsHypot({r0[(i + 1) % r0.size()].x - r0[i].x, r0[(i + 1) % r0.size()].z - r0[i].z});
  const double cols = jsMax(4, jsRound(total / pitch));
  const double rows = jsMax(1, jsRound((y1 - y0) / rise));
  const double h = (y1 - y0) / rows;
  for (int row = 0; row < (int)rows; row++) {
    const double ya = y0 + row * h, yb = ya + h;
    const Ring ra = at(ya), rb = at(yb);
    for (int c = 0; c < (int)cols; c++) {
      for (int dir : {1, -1}) {
        // (half a bay along, every other row: the struts cross on the row line, and the lattice is continuous up the tower)
        const double ta = (c + (row % 2 ? 0.5 : 0)) / cols, tb = ta + (dir * 0.5) / cols;
        const PerimeterPoint a = perimeterAt(ra, ta, off), b = perimeterAt(rb, tb, off);
        // (a strut's width runs round the perimeter, near enough)
        const double sx = (a.nz * w) / 2, sz = (-a.nx * w) / 2;
        out.quad({V3{a.p.x - sx, ya, a.p.z - sz}, V3{a.p.x + sx, ya, a.p.z + sz}, V3{b.p.x + sx, yb, b.p.z + sz},
                  V3{b.p.x - sx, yb, b.p.z - sz}}, V3{a.nx, 0, a.nz}, UV, colour, METAL);
      }
    }
  }
}

// defense.ts:211 — signedArea(r): half the shoelace sum
inline double signedArea(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    a += p.x * q.z - q.x * p.z;
  }
  return a / 2;
}

// defense.ts:302–321 — the coupole's tunables and its lobes (plan in metres, about the chain's middle)
inline const double COUPOLE_H = 187;
inline const double COUPOLE_LEN = 105;
inline const double COUPOLE_PX_LEN = 830, COUPOLE_PX_CX = 450, COUPOLE_PX_CY = 965;
// defense.ts:306 — px, py, L, W, ang, top
inline const std::vector<std::array<double, 6>> COUPOLE_LOBES = {
    {365, 690, 260, 130, 15, 0.84},  // north
    {480, 860, 330, 260, 15, 1},     // middle, the plant on its roof
    {520, 1180, 380, 220, 15, 0.92}, // south
    {275, 960, 200, 170, 15, 0.22},  // west lobes: glass lattice roofs
    {350, 1170, 190, 180, 15, 0.22},
};
inline const char* COUPOLE_SKY = "#7fa6cf";
inline const char* COUPOLE_CLOUD = "#dfe8f0";
inline const char* COUPOLE_DEEP = "#3f5f86";
inline const char* COUPOLE_ROOF = "#b8b2a2";
inline const char* COUPOLE_ATRIUM = "#8fa3a4";
inline const char* COUPOLE_FRAME = "#c9d0d6";
inline const double COUPOLE_PANE = 3.6, COUPOLE_ROW = 3.9;

struct CoupoleLobe { Ring ring; double top; bool low; };

// defense.ts:317 — coupoleLobes(): each lobe's hexagon, anticlockwise, with its top
inline std::vector<CoupoleLobe> coupoleLobes() {
  const double k = COUPOLE_LEN / COUPOLE_PX_LEN;
  std::vector<CoupoleLobe> out;
  for (const auto& lobe : COUPOLE_LOBES) {
    const double px = lobe[0], py = lobe[1], L = lobe[2], W = lobe[3], ang = lobe[4], top = lobe[5];
    const double cx = (px - COUPOLE_PX_CX) * k, cz = -(py - COUPOLE_PX_CY) * k, h = (L * k) / 2, w = (W * k) / 2;
    const double t = (ang * M_PI) / 180, ux = jsSin(t), uz = -jsCos(t);
    const double vx = -uz, vz = ux, a = jsMax(0.2 * h, h - w * 0.6);
    const std::vector<std::array<double, 2>> loc = {{h, 0}, {a, w}, {-a, w}, {-h, 0}, {-a, -w}, {a, -w}};
    Ring ring;
    for (const auto& sr : loc) ring.push_back(P2{cx + ux * sr[0] + vx * sr[1], cz + uz * sr[0] + vz * sr[1]});
    if (!(signedArea(ring) >= 0)) std::reverse(ring.begin(), ring.end());
    out.push_back(CoupoleLobe{ring, top, top < 0.5});
  }
  return out;
}

// defense.ts:349 — coupoleSkin(out, ring, y1, far), far branch only: one flat-toned face per edge
inline Rgb mix(const Rgb& a, const Rgb& b, double t) {
  return Rgb{a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t};
}
inline void coupoleSkinFar(MeshBuilder& out, const Ring& ring, double y1) {
  const Rgb sky = hex(COUPOLE_SKY), deep = hex(COUPOLE_DEEP);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.3) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
    const V3 n{nx, 0, nz};
    auto P3 = [&](double s, double y, double o) -> V3 { return {a.x + tx * s + nx * o, y, a.z + tz * s + nz * o}; };
    // faces turned one way catch more sky, the other more of the dark city: what makes the sawtooth read
    const double facing = 0.5 + 0.5 * (nx * 0.6 - nz * 0.8);
    out.quad({P3(0, 0, 0), P3(L, 0, 0), P3(L, y1, 0), P3(0, y1, 0)}, n, UV, mix(deep, sky, 0.4 + 0.5 * facing), GLASS);
  }
}

// defense.ts:389 — coupole(out, fit, far) with far = true: each lobe's skin on its own rectangle, then its cap
inline void coupoleFar(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 0.6 * COUPOLE_H && fit.height < 1.6 * COUPOLE_H ? fit.height : COUPOLE_H;
  for (const CoupoleLobe& l : coupoleLobes()) {
    coupoleSkinFar(out, l.ring, H * l.top);
    capPolygon(out, l.ring, H * l.top, hex(l.low ? COUPOLE_ATRIUM : COUPOLE_ROOF), 0);
  }
}

// defense.ts:168–181 — TRIANGLE_* and tourTriangle's tapering loft and lattice
inline const char* TRIANGLE_GLASS = "#b9c3c9";
inline const char* TRIANGLE_BAND = "#f1f1ee";
inline const double TRIANGLE_FLOOR = 4.2;

}  // namespace batch7_defense_ts

namespace batch7_defense {
using namespace batch7_defense_ts;

// defense.ts:160 — defenseGreen: a raised tower with a green glass skin and a parapet
inline void defenseGreen(MeshBuilder& out, const Fit& fit) {
  RaisedSpec s;
  s.height = 150;
  s.roof = "#4c5451";
  s.base = lobby();
  RaisedTier t;
  t.to = 1;
  t.skin.glass = "#2f433e";
  s.tiers.push_back(t);
  s.crown = roofCrown();
  raised(out, fit, s);
}

// defense.ts:269 — tourTriangle: a tapering triangular loft of pale glass, white floor bands and a lattice
inline void tourTriangle(MeshBuilder& out, const Fit& fit) {
  const Ring r = towerRing(fit);
  const double H = (fit.height != 0 && !std::isnan(fit.height)) ? fit.height : 180;
  double cx = 0, cz = 0;
  for (const P2& p : r) { cx += p.x / r.size(); cz += p.z / r.size(); }
  // (the long axis: the ring's longest edge; the farthest corners are a diagonal, which skewed the far rectangle's taper)
  double far = 0, ax = 1, az = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    const double d = jsHypot({p.x - q.x, p.z - q.z});
    if (d > far) { far = d; ax = (q.x - p.x) / d; az = (q.z - p.z) / d; }
  }
  auto at = [&](double y) -> Ring {
    const double t = y / H;
    const double sl = 1 - 0.9 * t, sw = 1 - 0.3 * t;
    Ring o;
    for (const P2& p : r) {
      const double dx = p.x - cx, dz = p.z - cz;
      const double u = dx * ax + dz * az, v = -dx * az + dz * ax;
      o.push_back(P2{cx + ax * u * sl - az * v * sw, cz + az * u * sl + ax * v * sw});
    }
    return o;
  };
  // white: pale glass between white floor bands (owner's photograph, 2026-11-05)
  loft(out, at, 0, H, TRIANGLE_FLOOR, hex(TRIANGLE_GLASS), hex(TRIANGLE_BAND), hex(TRIANGLE_BAND));
  lattice(out, at, 0, H, 14, 14.4, 1, hex(TRIANGLE_BAND), 0.3);
}

// defense.ts:411 — tourCoupoleFar: the skyline version of the coupole, on the outline's lobes
inline void tourCoupoleFar(MeshBuilder& out, const Fit& fit) { coupoleFar(out, fit); }

}  // namespace batch7_defense

}  // namespace geo
