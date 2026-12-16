// landmarks/paris/monuments/common.ts — the monument kit: walls from a plan, domes turned on a profile, drums ringed by arches or columns,
// a horseman, a figure, vaults. Complete line-by-line port; `// common.ts:N`. Names live in geo::monuments.
// (`FIXED` and `UV` are re-exported by the TS: geo::FIXED and UVQ are the same values.) `signText` (parts.ts) is in parts.hpp as a no-op.
#pragma once
#include <functional>
#include <optional>
#include <vector>
#include "paris_palaces_common.hpp"

namespace geo {
namespace monuments {

using palaces::fitted;

// parts.ts:113 signText(out, text, cx, cy, z, h, c, opts): the TS draws a real typeface through `sign()` onto MeshBuilder.signs and no geometry
// (signage.hpp); a documented no-op here, as `sign()` is. (Lives here until parts.hpp takes it; geo::signText.)
}  // namespace monuments
inline void signText(MeshBuilder& /*out*/, const std::string& /*text*/, double /*cx*/, double /*cy*/, double /*z*/, double /*h*/, const Rgb& /*c*/, double /*heading*/ = 0) {}
namespace monuments {

// (C++ convenience, not in the TS: the `{ order, tier, heading, tag, trim }` object literal classicalColumn takes)
inline ColumnOpts colOpts(ColumnOrder order, ColumnTier tier, std::optional<double> heading = std::nullopt, std::optional<double> tag = std::nullopt,
                          std::optional<Rgb> trim = std::nullopt) {
  ColumnOpts o;
  o.order = order; o.tier = tier; o.heading = heading; o.tag = tag; o.trim = trim;
  return o;
}

// common.ts:23 [x, z, x, z, ...] as points.
inline Ring ring(const std::vector<double>& a) {
  Ring r;
  for (size_t i = 0; i < a.size() / 2; i++) r.push_back({a[2 * i], a[2 * i + 1]});
  return r;
}

// common.ts:25
inline double area(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  return a / 2;
}
// common.ts:30 The ring wound anticlockwise (seen from above, x east z north), so `edgeAt`'s normals face out.
inline Ring ccw(const Ring& r) { return area(r) > 0 ? r : Ring(r.rbegin(), r.rend()); }

// common.ts:33 The plan's walls from y0 to y1, each facing out, and a lid over them at y1 if asked.
inline void walls(MeshBuilder& out, const Ring& plan, double y0, double y1, const Rgb& c, const Rgb* lid = nullptr) {
  const Ring r = ccw(plan);
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    if (e.L < 0.01) continue;
    out.quad({{{e.a.x, y0, e.a.z}, {e.b.x, y0, e.b.z}, {e.b.x, y1, e.b.z}, {e.a.x, y1, e.a.z}}}, {e.nx, 0, e.nz}, UVQ, c, FIXED);
  }
  if (lid) capPolygonWithHoles(out, {r}, y1, *lid, FIXED);
}

// common.ts:44 A moulded band round the plan at y (a string course, a cornice): `d` proud of the walls, `h` tall.
inline void band(MeshBuilder& out, const Ring& plan, double y, double h, double d, const Rgb& c) {
  const Ring r = ccw(plan);
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    if (e.L < 0.3) continue;
    boxAlong(out, e.mid.x + e.nx * d / 2, y + h / 2, e.mid.z + e.nz * d / 2, e.L / 2 + d / 2, h / 2, d / 2, e.heading, c);
  }
}

// common.ts:77 One round-headed opening, flat on a face whose along-direction is (tx, tz) and normal (nx, nz), centred at (x, z).
inline void archAlong(MeshBuilder& out, double x, double z, double tx, double tz, double nx, double nz, double y0, double w, double h, const Rgb& c) {
  const double r = w / 2;
  const double spring = y0 + std::max(0.0, h - r);
  auto P = [&](double u, double y) -> V3 { return {x + tx * u, y, z + tz * u}; };
  const V3 n{nx, 0, nz};
  out.quad({{P(-r, y0), P(r, y0), P(r, spring), P(-r, spring)}}, n, UVQ, c, FIXED);
  const int seg = 4;
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI;
    const double a1 = ((double)(i + 1) / seg) * M_PI;
    out.quad({{P(0, spring), P(jsCos(a0) * r, spring + jsSin(a0) * r), P(jsCos(a1) * r, spring + jsSin(a1) * r), P(0, spring)}}, n, UVQ, c, FIXED);
  }
}

// common.ts:59 Round-headed openings along every wall of the plan at least `min` long, `pitch` apart: dark insets on the face.
inline void archesOn(MeshBuilder& out, const Ring& plan, double y, double w, double h, double pitch, const Rgb& c, double min = 3) {
  const Ring r = ccw(plan);
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    if (e.L < min) continue;
    const double n = std::max(1.0, std::floor(e.L / pitch));
    for (int k = 0; k < n; k++) {
      const double u = (e.L * (k + 0.5)) / n;
      archAlong(out, e.a.x + e.tx * u + e.nx * 0.06, e.a.z + e.tz * u + e.nz * 0.06, e.tx, e.tz, e.nx, e.nz, y, w, h, c);
    }
  }
}

// common.ts:101 A ring of round-headed openings round a drum of radius `r` at (cx, cz): `n` of them, with a colonnette between each pair if `posts`.
inline void drumArches(MeshBuilder& out, double cx, double cz, double r, double y0, int n, double w, double h, const Rgb& c, const Rgb* posts = nullptr) {
  for (int i = 0; i < n; i++) {
    const double a = (((double)i + 0.5) / n) * M_PI * 2;
    const double nx = jsSin(a);
    const double nz = jsCos(a);
    archAlong(out, cx + nx * (r + 0.05), cz + nz * (r + 0.05), nz, -nx, nx, nz, y0, w, h, c);
    if (posts) {
      const double b = ((double)i / n) * M_PI * 2;
      prism(out, cx + jsSin(b) * (r + 0.25), cz + jsCos(b) * (r + 0.25), y0, y0 + h, 0.22, 6, *posts, FIXED);
    }
  }
}

struct DomeOpts { std::optional<int> sides, steps; int ribs = 0; std::optional<Rgb> rib; };
// common.ts:118 A DOME turned on a profile: from radius r at y0 up h, its section given by `shape(t)`; `ribs` raised bands up it in a lighter shade.
inline void domeOf(MeshBuilder& out, double cx, double cz, double y0, double r, double h, const Rgb& c, const std::function<double(double)>& shape, const DomeOpts& o = {}) {
  const int steps = o.steps ? *o.steps : 12;
  const int sides = o.sides ? *o.sides : 24;
  Profile prof;
  for (int k = 0; k <= steps; k++) {
    const double t = (double)k / steps;
    prof.push_back({std::max(0.02, r * shape(t)), y0 + h * t});
  }
  column_ts::lathe(out, cx, cz, prof, sides, c);
  if (o.ribs) {
    const Rgb rc = o.rib ? *o.rib : shade(c, 1.06);
    for (int i = 0; i < o.ribs; i++) {
      const double a = ((double)i / o.ribs) * M_PI * 2;
      // (two courses to a beam: a rib reads as a line, and it is most of a dome's triangles)
      for (int k = 0; k < steps - 1; k += 2) {
        const double r0 = prof[k].first, ya = prof[k].second;
        const double r1 = prof[std::min(steps - 1, k + 2)].first, yb = prof[std::min(steps - 1, k + 2)].second;
        beam(out, {cx + jsSin(a) * (r0 + 0.05), ya, cz + jsCos(a) * (r0 + 0.05)},
             {cx + jsSin(a) * (r1 + 0.05), yb, cz + jsCos(a) * (r1 + 0.05)}, std::max(0.12, r * 0.022), rc);
      }
    }
  }
}

// common.ts:146 The Byzantine egg of Montmartre: straight-sided at the foot, swelling a little, then drawn up to a blunt point.
inline double egg(double t) {
  if (t < 0.18) return 1 + 0.04 * jsSin((t / 0.18) * M_PI / 2);
  const double u = std::min(1.0, (t - 0.18) / 0.82);
  return 1.04 * std::pow(std::max(0.0, jsCos(u * M_PI / 2)), 0.85);
}
// common.ts:152 A classical dome's section: a quarter circle (the Pantheon's, the Invalides'), flattened by `k` < 1.
inline double quarter(double t) { return jsCos(std::asin(std::min(1.0, t))); }

// common.ts:155 A ring of `n` Corinthian columns round (cx, cz) at radius r, from y0 to y1.
inline void peristyle(MeshBuilder& out, double cx, double cz, double r, double y0, double y1, int n, double cr, const Rgb& c, ColumnTier tier = ColumnTier::mid) {
  for (int i = 0; i < n; i++) {
    const double a = (((double)i + 0.5) / n) * M_PI * 2;
    ColumnOpts o; o.order = ColumnOrder::corinthian; o.tier = tier; o.heading = a;
    classicalColumn(out, cx + jsSin(a) * r, cz + jsCos(a) * r, y0, y1, cr, c, o);
  }
}

// common.ts:164 A balustrade round a circle: plinth, rail and posts.
inline void roundBalustrade(MeshBuilder& out, double cx, double cz, double r, double y, const Rgb& c, double h = 1.1, int n = 32) {
  prism(out, cx, cz, y, y + 0.22, r + 0.15, n, c, FIXED, r + 0.15, false);
  prism(out, cx, cz, y + h - 0.18, y + h, r + 0.15, n, c, FIXED, r + 0.15, false);
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    box(out, cx + jsSin(a) * r, y + h / 2, cz + jsCos(a) * r, 0.09, h / 2 - 0.15, 0.09, c, FIXED);
  }
}

// common.ts:178 A bronze HORSEMAN, life-and-a-half size (the horse ~3.3 m long), standing at (x, y, z) and facing `heading` (0 faces +z).
inline void horseman(MeshBuilder& out, double x, double y, double z, double heading, const Rgb& c, double s = 1, bool arm = true) {
  MeshBuilder q;
  auto L = [&](const V3& a, const V3& b, double r) { beam(q, a, b, r, c); };
  // the body, neck and head, facing +z
  L({0, 1.55, -0.95}, {0, 1.65, 0.85}, 0.42);
  L({0, 1.85, 0.8}, {0, 2.55, 1.35}, 0.24);
  L({0, 2.55, 1.35}, {0, 2.3, 1.85}, 0.16);
  // the legs, one fore lifted, and the tail
  L({-0.22, 1.3, 0.75}, {-0.22, 0, 0.8}, 0.11);
  L({0.22, 1.3, 0.75}, {0.22, 0.75, 1.15}, 0.11);
  L({0.22, 0.75, 1.15}, {0.22, 0.45, 0.95}, 0.1);
  for (double sx : {-0.22, 0.22}) L({sx, 1.3, -0.8}, {sx, 0, -0.95}, 0.12);
  L({0, 1.75, -1.05}, {0, 0.9, -1.35}, 0.1);
  // the rider: legs astride, the body, the head, the arm raised
  for (double sx : {-0.38, 0.38}) L({sx, 2.0, 0.05}, {sx, 1.35, 0.25}, 0.1);
  L({0, 1.95, 0}, {0, 2.85, 0.05}, 0.24);
  box(q, 0, 3.05, 0.05, 0.13, 0.16, 0.14, c, FIXED);
  if (arm) {
    L({0.25, 2.65, 0.05}, {0.45, 3.25, 0.35}, 0.07);
    L({0.45, 3.25, 0.35}, {0.5, 4.1, 0.55}, 0.04);
  }
  const double co = jsCos(heading);
  const double si = jsSin(heading);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < q.positions.size(); i += 3) {
    const double px = q.positions[i] * s;
    const double pz = q.positions[i + 2] * s;
    out.positions.push_back(x + px * co + pz * si);
    out.positions.push_back(y + q.positions[i + 1] * s);
    out.positions.push_back(z - px * si + pz * co);
    const double nx = q.normals[i];
    const double nz = q.normals[i + 2];
    out.normals.push_back(nx * co + nz * si);
    out.normals.push_back(q.normals[i + 1]);
    out.normals.push_back(-nx * si + nz * co);
  }
  for (double u : q.uvs) out.uvs.push_back(u);
  for (double col : q.colors) out.colors.push_back(col);
  for (uint32_t i : q.indices) out.indices.push_back(base + i);
}

// common.ts:215 A standing figure in bronze or stone, `h` tall, at (x, y, z): a draped mass, shoulders, a head.
inline void figure(MeshBuilder& out, double x, double y, double z, double h, const Rgb& c) {
  prism(out, x, z, y, y + h * 0.78, h * 0.15, 7, c, FIXED, h * 0.11);
  box(out, x, y + h * 0.72, z, h * 0.16, h * 0.06, h * 0.09, c, FIXED);
  prism(out, x, z, y + h * 0.8, y + h, h * 0.06, 6, c, FIXED, h * 0.045);
}

// common.ts:229 An ARCHWAY through a block: the vault of an opening centred at x = xc, `hw` wide each side, through z0..z1.
inline void vault(MeshBuilder& out, double xc, double hw, double z0, double z1, double spring, double top, const Rgb& c, int slices = 12) {
  for (int i = 0; i < slices; i++) {
    const double y0 = spring + (hw * i) / slices;
    const double y1 = spring + (hw * (i + 1)) / slices;
    const double d = (y0 + y1) / 2 - spring;
    const double w = hw * std::sqrt(std::max(0.0, 1 - (d * d) / (hw * hw)));
    if (hw - w > 0.01) {
      block(out, xc - hw, xc - w, z0, z1, y0, y1, c);
      block(out, xc + w, xc + hw, z0, z1, y0, y1, c);
    }
  }
  if (top > spring + hw) block(out, xc - hw, xc + hw, z0, z1, spring + hw, top, c);
}

// common.ts:246 A rusticated band course across a face at z = plane (facing -z if `s` < 0, +z if > 0): a slim groove every `pitch` from y0 to y1.
inline void rustication(MeshBuilder& out, double x0, double x1, double plane, double s, double y0, double y1, double pitch, const Rgb& c) {
  for (double y = y0 + pitch; y < y1 - 0.05; y += pitch) block(out, x0, x1, std::min(plane, plane + s * 0.04), std::max(plane, plane + s * 0.04), y - 0.05, y + 0.05, c);
}

// common.ts:255 A half-round APSE at (cx, cz), its round end toward +z.
inline void apseWall(MeshBuilder& out, double cx, double cz, double r, double y0, double eaves, double ridge, const Rgb& wall, const Rgb& roofC, const Rgb& glass, int n = 10) {
  auto P = [&](double i, double rr) -> P2 {
    const double a = -M_PI / 2 + (i / n) * M_PI;
    return {cx + jsSin(a) * rr, cz + jsCos(a) * rr};
  };
  for (int i = 0; i < n; i++) {
    const P2 a = P(i, r);
    const P2 b = P(i + 1, r);
    const double mx = (a.x + b.x) / 2 - cx;
    const double mz = (a.z + b.z) / 2 - cz;
    const double l = jsOr1(jsHypot({mx, mz}));
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, eaves, b.z}, {a.x, eaves, a.z}}}, {mx / l, 0, mz / l}, UVQ, wall, FIXED);
    const P2 a2 = P(i, r + 0.4);
    const P2 b2 = P(i + 1, r + 0.4);
    out.quad({{{a2.x, eaves, a2.z}, {b2.x, eaves, b2.z}, {cx, ridge, cz}, {cx, ridge, cz}}}, {mx / l, 0.8, mz / l}, UVQ, roofC, FIXED);
    if (i % 2 == 1 && eaves - y0 > 5) {
      const double ang = -M_PI / 2 + ((i + 0.5) / n) * M_PI;
      const P2 m = P(i + 0.5, r + 0.06);
      const double ex = jsCos(ang);
      const double ez = -jsSin(ang);
      out.quad({{{m.x - ex * 0.8, y0 + (eaves - y0) * 0.22, m.z - ez * 0.8}, {m.x + ex * 0.8, y0 + (eaves - y0) * 0.22, m.z + ez * 0.8},
                 {m.x + ex * 0.8, y0 + (eaves - y0) * 0.8, m.z + ez * 0.8}, {m.x - ex * 0.8, y0 + (eaves - y0) * 0.8, m.z - ez * 0.8}}}, {mx / l, 0, mz / l}, UVQ, glass, FIXED);
    }
  }
}

// common.ts:285 `fitted()` for a building on a slope: lifted to the front's grade onto a plain stone plinth. On level ground it is `fitted()` exactly.
inline void graded(MeshBuilder& out, const Fit& fit, double hx, double hz, const std::function<void(MeshBuilder&)>& draw, const Rgb& plinth = {0.6, 0.58, 0.54}) {
  const double lift = std::max(0.0, (fit.grade ? *fit.grade : 0) - 0.5);
  const size_t p0 = out.positions.size();
  fitted(out, fit, hx, hz, draw);
  if (lift < 0.8) return;
  for (size_t i = p0 + 1; i < out.positions.size(); i += 3) out.positions[i] += lift;
  const Ring base = fit.ring && fit.ring->size() >= 3 ? *fit.ring : ring({-fit.hx, -fit.hz, fit.hx, -fit.hz, fit.hx, fit.hz, -fit.hx, fit.hz});
  walls(out, base, 0, lift + 0.05, plinth, &plinth);
}

// common.ts:297 A Russian ONION's section: a tucked-in foot, the swell a quarter of the way up, the long concave draw to a point.
inline double onion(double t) {
  static const double k[13][2] = {{0, 0.74}, {0.07, 0.9}, {0.16, 0.99}, {0.25, 1}, {0.35, 0.97}, {0.46, 0.86}, {0.56, 0.68}, {0.64, 0.47}, {0.71, 0.28}, {0.78, 0.14}, {0.86, 0.07}, {0.93, 0.04}, {1, 0.012}};
  for (int i = 1; i < 13; i++) {
    if (t <= k[i][0]) return k[i - 1][1] + ((t - k[i - 1][0]) / (k[i][0] - k[i - 1][0])) * (k[i][1] - k[i - 1][1]);
  }
  return k[12][1];
}

// common.ts:306 A three-barred Orthodox cross `h` tall standing at (x, y0, z), its bars along x (the lowest one slanted), on a slim stem.
inline void orthodoxCross(MeshBuilder& out, double x, double z, double y0, double h, const Rgb& c) {
  const double t = std::max(0.05, h * 0.028);
  auto bar = [&](double u, double hw, double tilt) {
    beam(out, {x - hw, y0 + h * u - tilt, z}, {x + hw, y0 + h * u + tilt, z}, t, c);
  };
  beam(out, {x, y0, z}, {x, y0 + h, z}, t, c);
  bar(0.74, h * 0.2, 0);
  bar(0.88, h * 0.1, 0);
  bar(0.44, h * 0.13, h * 0.06);
}

}  // namespace monuments
}  // namespace geo
