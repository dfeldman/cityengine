// models.hpp — src/render/models.ts, complete (the model kit: boxes, lathe, tube, vehicles, people, street furniture, bikes, signals).
// Line-by-line port, tagged `// models.ts:N`; box/prism/disc/strut come from landmarks/models.hpp (same file, already exact).
// Models handed to placeModel are `Model` objects (city_helpers.hpp): see the *M constants / factories at the end.
// Golden: golden/models.ts (every exported builder, varied args), test tests/models_test.cpp.
#pragma once
#include "furniture_marks.hpp"
#include "tune.hpp"
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include "landmarks/models.hpp"
#include "city_helpers.hpp"

namespace geo {

// models.ts:195 type V3 = [number, number, number]; Rgb = V3 (landmarks/models.hpp)
namespace md {
// models.ts:176 — a vertex straight into a builder, with its own normal
inline uint32_t vtx(MeshBuilder& out, const V3& p, const V3& n, const Rgb& colour, double tag) {
  const uint32_t i = (uint32_t)(out.positions.size() / 3);
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  out.positions.insert(out.positions.end(), {p[0], p[1], p[2]});
  out.normals.insert(out.normals.end(), {n[0] / l, n[1] / l, n[2] / l});
  out.uvs.insert(out.uvs.end(), {0, 0});
  out.colors.insert(out.colors.end(), {colour[0], colour[1], colour[2], tag});
  return i;
}
// models.ts:186 — a triangle of existing vertices, wound to face the mean of their normals
inline void tri(MeshBuilder& out, uint32_t a, uint32_t b, uint32_t c) {
  const auto& P = out.positions; const auto& N = out.normals;
  const double ax = P[b * 3] - P[a * 3], ay = P[b * 3 + 1] - P[a * 3 + 1], az = P[b * 3 + 2] - P[a * 3 + 2];
  const double bx = P[c * 3] - P[a * 3], by = P[c * 3 + 1] - P[a * 3 + 1], bz = P[c * 3 + 2] - P[a * 3 + 2];
  const double nx = N[a * 3] + N[b * 3] + N[c * 3], ny = N[a * 3 + 1] + N[b * 3 + 1] + N[c * 3 + 1], nz = N[a * 3 + 2] + N[b * 3 + 2] + N[c * 3 + 2];
  const double facing = (ay * bz - az * by) * nx + (az * bx - ax * bz) * ny + (ax * by - ay * bx) * nz;
  if (facing > 0) out.indices.insert(out.indices.end(), {a, c, b});
  else out.indices.insert(out.indices.end(), {a, b, c});
}
// a raw (non-quad) vertex: position, normal, uv 0,0, colour+tag
inline void raw(MeshBuilder& out, const V3& v, const V3& n, const Rgb& c, double tag) {
  out.positions.insert(out.positions.end(), {v[0], v[1], v[2]});
  out.normals.insert(out.normals.end(), {n[0], n[1], n[2]});
  out.uvs.insert(out.uvs.end(), {0, 0});
  out.colors.insert(out.colors.end(), {c[0], c[1], c[2], tag});
}
}  // namespace md

// models.ts:53 — A planar quad, subdivided into a grid so no single triangle's edge exceeds maxEdge.
inline void quadGrid(MeshBuilder& out, const std::array<V3, 4>& p, const V3& n, const std::array<V2, 4>& uv, const V3& tint, double kind, double maxEdge) {
  const double lenU = jsHypot({p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]});
  const double lenV = jsHypot({p[3][0] - p[0][0], p[3][1] - p[0][1], p[3][2] - p[0][2]});
  const double nu = std::max(1.0, std::ceil(lenU / maxEdge));
  const double nv = std::max(1.0, std::ceil(lenV / maxEdge));
  auto at = [&](double i, double j) -> V3 {
    const double u = i / nu, v = j / nv;
    const double bx = (1 - u) * (1 - v), by = u * (1 - v), cx2 = u * v, dx = (1 - u) * v;
    return {p[0][0] * bx + p[1][0] * by + p[2][0] * cx2 + p[3][0] * dx,
            p[0][1] * bx + p[1][1] * by + p[2][1] * cx2 + p[3][1] * dx,
            p[0][2] * bx + p[1][2] * by + p[2][2] * cx2 + p[3][2] * dx};
  };
  auto uvAt = [&](double i, double j) -> V2 {
    const double u = i / nu, v = j / nv;
    return {uv[0][0] * (1 - u) * (1 - v) + uv[1][0] * u * (1 - v) + uv[2][0] * u * v + uv[3][0] * (1 - u) * v,
            uv[0][1] * (1 - u) * (1 - v) + uv[1][1] * u * (1 - v) + uv[2][1] * u * v + uv[3][1] * (1 - u) * v};
  };
  for (double j = 0; j < nv; j++)
    for (double i = 0; i < nu; i++)
      out.quad({{at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)}}, n, {{uvAt(i, j), uvAt(i + 1, j), uvAt(i + 1, j + 1), uvAt(i, j + 1)}}, tint, kind);
}

// models.ts:102
inline void boxSubdivided(MeshBuilder& out, double cx, double cy, double cz, double hx, double hy, double hz, const Rgb& colour, double tag = BODY, double maxEdge = 20) {
  auto P = [&](double sx, double sy, double sz) -> V3 { return {cx + sx * hx, cy + sy * hy, cz + sz * hz}; };
  out.quad({{P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1)}}, {1, 0, 0}, UVQ, colour, tag);
  out.quad({{P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1)}}, {-1, 0, 0}, UVQ, colour, tag);
  quadGrid(out, {{P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), P(-1, 1, -1)}}, {0, 1, 0}, UVQ, colour, tag, maxEdge);
  quadGrid(out, {{P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1)}}, {0, -1, 0}, UVQ, colour, tag, maxEdge);
  // PORT-ONLY: its two ends, forgotten in the TS too: seen along the Golden Gate, its towers had no legs, only the struts between them
  out.quad({{P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1)}}, {0, 0, 1}, UVQ, colour, tag);
  out.quad({{P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1)}}, {0, 0, -1}, UVQ, colour, tag);
}

// models.ts:125 — A slab that follows a PROFILE (y(z) at the top)
inline void slopedSlab(MeshBuilder& out, double cx, double hx, double z0, double z1, const std::function<double(double)>& y, double thick, const Rgb& colour,
                       double tag = BODY, double maxEdge = 20, double chunk = 20) {
  const double n = std::max(1.0, std::ceil((z1 - z0) / chunk));
  for (double k = 0; k < n; k++) {
    const double za = z0 + ((z1 - z0) * k) / n;
    const double zb = z0 + ((z1 - z0) * (k + 1)) / n;
    const double ya = y(za), yb = y(zb);
    const double xl = cx - hx, xr = cx + hx;
    quadGrid(out, {{{xl, yb, zb}, {xr, yb, zb}, {xr, ya, za}, {xl, ya, za}}}, {0, 1, 0}, UVQ, colour, tag, maxEdge);
    quadGrid(out, {{{xl, ya - thick, za}, {xr, ya - thick, za}, {xr, yb - thick, zb}, {xl, yb - thick, zb}}}, {0, -1, 0}, UVQ, colour, tag, maxEdge);
    out.quad({{{xr, yb - thick, zb}, {xr, ya - thick, za}, {xr, ya, za}, {xr, yb, zb}}}, {1, 0, 0}, UVQ, colour, tag);
    out.quad({{{xl, ya - thick, za}, {xl, yb - thick, zb}, {xl, yb, zb}, {xl, ya, za}}}, {-1, 0, 0}, UVQ, colour, tag);
  }
}

// models.ts:204 — A SMOOTH-SHADED solid of revolution about the vertical through (cx, cz)
struct LatheOpts { double phase = 0; bool capTop = false, capBottom = false, hard = false; };
using LatheProfile = std::vector<std::pair<double, double>>;
inline void lathe(MeshBuilder& out, double cx, double cz, const LatheProfile& profile, int sides, const Rgb& colour, double tag = FIXED, const LatheOpts& o = {}) {
  using namespace md;
  const double ph = o.phase;
  auto ang = [&](double j) { return (j / sides) * M_PI * 2 + ph; };
  auto segN = [&](size_t k) -> V2 {
    const double r0 = profile[k].first, y0 = profile[k].second, r1 = profile[k + 1].first, y1 = profile[k + 1].second;
    const double dy = y1 - y0, dr = r1 - r0, l = jsOr1(jsHypot({dy, dr}));
    return {dy / l, -dr / l};
  };
  for (size_t k = 0; k + 1 < profile.size(); k++) {
    const double r0 = profile[k].first, y0 = profile[k].second, r1 = profile[k + 1].first, y1 = profile[k + 1].second;
    if (r0 < 1e-5 && r1 < 1e-5) continue;
    const V2 here = segN(k);
    auto blend = [&](long j) -> V2 {
      if (j < 0 || j >= (long)profile.size() - 1) return here;
      const V2 t = segN((size_t)j);
      return here[0] * t[0] + here[1] * t[1] > 0.76 ? V2{(here[0] + t[0]) / 2, (here[1] + t[1]) / 2} : here;
    };
    const V2 nb = blend((long)k - 1), nt = blend((long)k + 1);
    if (o.hard) {
      for (int j = 0; j < sides; j++) {
        const double am = (ang(j) + ang(j + 1)) / 2;
        const V3 n = {std::sin(am) * here[0], here[1], std::cos(am) * here[0]};
        const double rr[4][3] = {{r0, y0, (double)j}, {r0, y0, (double)j + 1}, {r1, y1, (double)j + 1}, {r1, y1, (double)j}};
        uint32_t q[4];
        for (int m = 0; m < 4; m++) q[m] = vtx(out, {cx + std::sin(ang(rr[m][2])) * rr[m][0], rr[m][1], cz + std::cos(ang(rr[m][2])) * rr[m][0]}, n, colour, tag);
        tri(out, q[0], q[1], q[2]); tri(out, q[0], q[2], q[3]);
      }
      continue;
    }
    std::vector<uint32_t> bot, top;
    for (int j = 0; j < sides; j++) {
      const double s = std::sin(ang(j)), c = std::cos(ang(j));
      bot.push_back(vtx(out, {cx + s * r0, y0, cz + c * r0}, {s * nb[0], nb[1], c * nb[0]}, colour, tag));
      top.push_back(vtx(out, {cx + s * r1, y1, cz + c * r1}, {s * nt[0], nt[1], c * nt[0]}, colour, tag));
    }
    for (int j = 0; j < sides; j++) {
      const int j1 = (j + 1) % sides;
      if (r0 > 1e-5) tri(out, bot[j], bot[j1], top[j1]);
      if (r1 > 1e-5) tri(out, bot[j], top[j1], top[j]);
    }
  }
  auto cap = [&](double r, double y, double up) {
    if (r < 1e-5) return;
    const uint32_t c = vtx(out, {cx, y, cz}, {0, up, 0}, colour, tag);
    std::vector<uint32_t> ring;
    for (int j = 0; j < sides; j++) ring.push_back(vtx(out, {cx + std::sin(ang(j)) * r, y, cz + std::cos(ang(j)) * r}, {0, up, 0}, colour, tag));
    for (int j = 0; j < sides; j++) tri(out, c, ring[j], ring[(j + 1) % sides]);
  };
  if (o.capTop) cap(profile.back().first, profile.back().second, 1);
  if (o.capBottom) cap(profile.front().first, profile.front().second, -1);
}

// models.ts:261 — A SMOOTH round tube along a polyline; r = one radius or one per point
inline void tube(MeshBuilder& out, const std::vector<V3>& path, const std::vector<double>& r, int sides, const Rgb& colour, double tag = FIXED) {
  using namespace md;
  if (path.size() < 2) return;
  auto rad = [&](size_t i) { return r[std::min(i, r.size() - 1)]; };
  auto sub = [](const V3& a, const V3& b) -> V3 { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; };
  auto norm = [](const V3& a) -> V3 { const double l = jsOr1(jsHypot({a[0], a[1], a[2]})); return {a[0] / l, a[1] / l, a[2] / l}; };
  auto cross = [](const V3& a, const V3& b) -> V3 { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; };
  std::vector<V3> tan;
  for (size_t i = 0; i < path.size(); i++) tan.push_back(norm(sub(path[std::min(path.size() - 1, i + 1)], path[i == 0 ? 0 : i - 1])));
  V3 u = norm(cross(tan[0], std::fabs(tan[0][1]) > 0.9 ? V3{1, 0, 0} : V3{0, 1, 0}));
  std::vector<uint32_t> prev; bool hasPrev = false;
  for (size_t i = 0; i < path.size(); i++) {
    const V3& t = tan[i];
    const double d = u[0] * t[0] + u[1] * t[1] + u[2] * t[2];
    u = norm({u[0] - t[0] * d, u[1] - t[1] * d, u[2] - t[2] * d});
    const V3 v = cross(t, u);
    std::vector<uint32_t> ring;
    for (int j = 0; j < sides; j++) {
      const double a = ((double)j / sides) * M_PI * 2;
      const V3 n = {u[0] * std::cos(a) + v[0] * std::sin(a), u[1] * std::cos(a) + v[1] * std::sin(a), u[2] * std::cos(a) + v[2] * std::sin(a)};
      const double R = rad(i);
      ring.push_back(vtx(out, {path[i][0] + n[0] * R, path[i][1] + n[1] * R, path[i][2] + n[2] * R}, n, colour, tag));
    }
    if (hasPrev) for (int j = 0; j < sides; j++) {
      const int j1 = (j + 1) % sides;
      tri(out, prev[j], prev[j1], ring[j1]); tri(out, prev[j], ring[j1], ring[j]);
    }
    prev = ring; hasPrev = true;
  }
}

// models.ts:292 — A box with its top face inset
inline void wedge(MeshBuilder& out, double cx, double cy, double cz, double hx, double hy, double hz, double inset, const Rgb& colour, double tag = BODY) {
  const double y0 = cy - hy, y1 = cy + hy, i = inset;
  auto p = [&](double x, double y, double z) -> V3 { return {cx + x, y, cz + z}; };
  out.quad({{p(-hx, y0, hz), p(hx, y0, hz), p(hx - i, y1, hz - i), p(-hx + i, y1, hz - i)}}, {0, 0.4, 0.9}, UVQ, colour, tag);
  out.quad({{p(hx, y0, -hz), p(-hx, y0, -hz), p(-hx + i, y1, -hz + i), p(hx - i, y1, -hz + i)}}, {0, 0.4, -0.9}, UVQ, colour, tag);
  out.quad({{p(hx, y0, hz), p(hx, y0, -hz), p(hx - i, y1, -hz + i), p(hx - i, y1, hz - i)}}, {0.9, 0.4, 0}, UVQ, colour, tag);
  out.quad({{p(-hx, y0, -hz), p(-hx, y0, hz), p(-hx + i, y1, hz - i), p(-hx + i, y1, -hz + i)}}, {-0.9, 0.4, 0}, UVQ, colour, tag);
  out.quad({{p(-hx + i, y1, hz - i), p(hx - i, y1, hz - i), p(hx - i, y1, -hz + i), p(-hx + i, y1, -hz + i)}}, {0, 1, 0}, UVQ, colour, tag);
  out.quad({{p(-hx, y0, -hz), p(hx, y0, -hz), p(hx, y0, hz), p(-hx, y0, hz)}}, {0, -1, 0}, UVQ, colour, tag);
}

// models.ts:320 — A short cylinder about the x axis — a wheel.
inline void wheel(MeshBuilder& out, double cx, double cy, double cz, double r, double halfWidth, const Rgb& colour, int segments = 14) {
  auto ring = [&](double s) {
    std::vector<V3> v;
    for (int i = 0; i < segments; i++) { const double a = ((double)i / segments) * M_PI * 2; v.push_back({cx + s * halfWidth, cy + std::sin(a) * r, cz + std::cos(a) * r}); }
    return v;
  };
  const auto left = ring(-1), right = ring(1);
  for (int i = 0; i < segments; i++) {
    const int j = (i + 1) % segments;
    const double ny = (left[i][1] - cy) / r, nz = (left[i][2] - cz) / r;
    out.quad({{left[i], right[i], right[j], left[j]}}, {0, ny, nz}, UVQ, colour, FIXED);
  }
  for (int sd = 0; sd < 2; sd++) {
    const auto& side = sd == 0 ? left : right; const double dir = sd == 0 ? -1 : 1;
    for (int i = 0; i < segments; i++) {
      const int j = (i + 1) % segments;
      const uint32_t base = (uint32_t)(out.positions.size() / 3);
      const V3 centre = {cx + dir * halfWidth, cy, cz};
      const V3 tri3[3] = {centre, dir > 0 ? side[i] : side[j], dir > 0 ? side[j] : side[i]};
      for (const V3& v : tri3) md::raw(out, v, {dir, 0, 0}, colour, FIXED);
      out.indices.insert(out.indices.end(), {base, base + 1, base + 2});
    }
  }
}

namespace md {
inline const Rgb TYRE = {0.09, 0.09, 0.10}, GLASS = {0.30, 0.44, 0.52}, LIGHT = {1.0, 0.94, 0.72}, RED = {0.75, 0.13, 0.10}, DARK = {0.16, 0.16, 0.18};  // models.ts:355
// models.ts:362 — Wheels, as flattened boxes
inline void wheels(MeshBuilder& out, double halfLength, double halfWidth, double r, std::initializer_list<double> axles) {
  for (double z : axles) for (double s : {-1.0, 1.0}) box(out, s * halfWidth, r, z * halfLength, 0.09, r, r, TYRE, FIXED);
}
// the swept-profile bodies of car/bus/carriage: the shell quads between neighbouring slices (models.ts:406 etc.)
inline void shellQuads(MeshBuilder& out, const std::vector<V2>& profile, size_t nSlices, const std::function<V3(size_t, size_t)>& at, const Rgb& paint) {
  for (size_t si = 0; si + 1 < nSlices; si++)
    for (size_t pi = 0; pi + 1 < profile.size(); pi++) {
      const double nz = profile[pi + 1][1] - profile[pi][1];
      const double ny = profile[pi][0] - profile[pi + 1][0];
      const double len = jsOr1(jsHypot({ny, nz}));
      out.quad({{at(si, pi), at(si, pi + 1), at(si + 1, pi + 1), at(si + 1, pi)}}, {0, ny / len, nz / len}, UVQ, paint, BODY);
    }
}
}  // namespace md

// models.ts:384 — A car, swept from a side profile
inline void car(MeshBuilder& out) {
  using namespace md;
  const double L = 2.1, W = 0.86;
  const Rgb paint = {0.8, 0.8, 0.8};
  const std::vector<V2> profile = {{L, 0.34}, {L, 0.62}, {L * 0.86, 0.74}, {L * 0.42, 0.80}, {L * 0.24, 1.16}, {-L * 0.16, 1.24}, {-L * 0.52, 1.10},
                                   {-L * 0.80, 0.86}, {-L, 0.78}, {-L, 0.34}};
  const std::array<V3, 3> slices = {{{-W, 0.90, 0.97}, {0, 1, 1}, {W, 0.90, 0.97}}};
  auto at = [&](size_t si, size_t pi) -> V3 {
    const double x = slices[si][0], tuck = slices[si][1], drop = slices[si][2];
    const double z = profile[pi][0], y = profile[pi][1];
    return {x, 0.34 + (y - 0.34) * drop, z * (si == 1 ? 1 : tuck * 0.02 + 0.98)};
  };
  shellQuads(out, profile, slices.size(), at, paint);
  for (int fl = 0; fl < 2; fl++) {
    const size_t si = fl == 0 ? 0 : slices.size() - 1; const double dir = fl == 0 ? -1 : 1;
    for (size_t pi = 1; pi + 1 < profile.size(); pi++) {
      const V3 a = at(si, 0), b = at(si, pi), c = at(si, pi + 1);
      const uint32_t base = (uint32_t)(out.positions.size() / 3);
      const V3 vs[3] = {a, dir < 0 ? c : b, dir < 0 ? b : c};
      for (const V3& v : vs) raw(out, v, {dir, 0, 0}, paint, BODY);
      out.indices.insert(out.indices.end(), {base, base + 1, base + 2});
    }
  }
  out.quad({{{-W, 0.3, -L}, {W, 0.3, -L}, {W, 0.3, L}, {-W, 0.3, L}}}, {0, -1, 0}, UVQ, {0.12, 0.12, 0.13}, FIXED);
  auto glassAt = [&](double z, double y0, double y1, double w) { box(out, 0, (y0 + y1) / 2, z, w, (y1 - y0) / 2, 0.03, GLASS, FIXED); };
  glassAt(L * 0.30, 0.86, 1.18, W * 0.78);
  glassAt(-L * 0.46, 0.88, 1.12, W * 0.76);
  for (double s : {-1.0, 1.0}) box(out, s * W * 0.93, 1.02, -L * 0.1, 0.03, 0.15, L * 0.28, GLASS, FIXED);
  box(out, 0, 0.55, L * 1.005, W * 0.66, 0.09, 0.05, LIGHT, EMIT);
  box(out, 0, 0.60, -L * 1.005, W * 0.66, 0.08, 0.05, RED, EMIT);
  box(out, 0, 0.40, L * 1.01, W * 0.82, 0.08, 0.04, DARK, FIXED);
  box(out, 0, 0.40, -L * 1.01, W * 0.82, 0.08, 0.04, DARK, FIXED);
  for (double z : {L * 0.62, -L * 0.62}) for (double sx : {-1.0, 1.0}) {
    box(out, sx * W * 0.95, 0.32, z, 0.08, 0.32, 0.32, TYRE, FIXED);
    box(out, sx * W * 1.0, 0.32, z, 0.03, 0.15, 0.15, {0.62, 0.63, 0.66}, FIXED);
  }
}

namespace md {
// bus/carriage flanks: a triangle fan of the side profile at each end of the sweep, (models.ts:498, :561)
inline void flanks(MeshBuilder& out, const std::vector<V2>& profile, size_t nSlices, const std::function<V3(size_t, size_t)>& at, const Rgb& paint) {
  for (int fl = 0; fl < 2; fl++) {
    const size_t si = fl == 0 ? 0 : nSlices - 1; const double dir = fl == 0 ? -1 : 1;
    for (size_t pi = 1; pi + 1 < profile.size(); pi++) {
      const uint32_t base = (uint32_t)(out.positions.size() / 3);
      const V3 vs[3] = {at(si, 0), dir < 0 ? at(si, pi + 1) : at(si, pi), dir < 0 ? at(si, pi) : at(si, pi + 1)};
      for (const V3& v : vs) raw(out, v, {dir, 0, 0}, paint, BODY);
      out.indices.insert(out.indices.end(), {base, base + 1, base + 2});
    }
  }
}
}  // namespace md

// models.ts:470 — A city bus
inline void bus(MeshBuilder& out) {
  using namespace md;
  const double L = 5.6, W = 1.28;
  const Rgb paint = {0.85, 0.35, 0.18};
  const std::vector<V2> profile = {{L, 0.42}, {L, 1.9}, {L * 0.97, 2.62}, {L * 0.84, 3.02}, {L * 0.4, 3.12}, {-L * 0.55, 3.12}, {-L * 0.9, 3.0}, {-L, 2.6}, {-L, 0.42}};
  const std::array<V2, 3> slices = {{{-W, 0.965}, {0, 1}, {W, 0.965}}};
  auto at = [&](size_t si, size_t pi) -> V3 {
    const double x = slices[si][0], tuck = slices[si][1], z = profile[pi][0], y = profile[pi][1];
    return {x, 0.42 + (y - 0.42) * (si == 1 ? 1 : 0.995), z * tuck};
  };
  shellQuads(out, profile, slices.size(), at, paint);
  flanks(out, profile, slices.size(), at, paint);
  out.quad({{{-W, 0.4, -L}, {W, 0.4, -L}, {W, 0.4, L}, {-W, 0.4, L}}}, {0, -1, 0}, UVQ, {0.12, 0.12, 0.13}, FIXED);
  for (double s : {-1.0, 1.0}) box(out, s * W * 0.99, 2.22, -0.2, 0.035, 0.46, L * 0.8, GLASS, FIXED);
  box(out, 0, 2.28, L * 0.955, W * 0.88, 0.5, 0.04, GLASS, FIXED);
  box(out, 0, 2.3, -L * 0.97, W * 0.88, 0.42, 0.04, GLASS, FIXED);
  box(out, 0, 2.86, L * 0.93, W * 0.5, 0.15, 0.05, {0.1, 0.1, 0.12}, FIXED);
  box(out, 0, 0.55, L * 0.99, W * 0.78, 0.2, 0.05, LIGHT, FIXED);
  box(out, 0, 0.68, -L * 0.99, W * 0.78, 0.17, 0.05, RED, FIXED);
  box(out, 0, 0.72, 0, W * 1.0, 0.3, L * 0.97, DARK, FIXED);
  for (double z : {L * 0.55, -L * 0.15}) box(out, W * 1.0, 1.55, z, 0.03, 0.95, 0.42, DARK, FIXED);
  wheels(out, L * 0.72, W * 0.94, 0.46, {-1, 1});
}

// models.ts:534 — One carriage of a train
inline void carriage(MeshBuilder& out) {
  using namespace md;
  const double L = 8.5, W = 1.42;
  const Rgb paint = {0.74, 0.76, 0.80};
  const std::vector<V2> profile = {{L, 0.95}, {L, 2.3}, {L * 0.94, 3.0}, {L * 0.8, 3.36}, {L * 0.45, 3.44}, {-L * 0.45, 3.44}, {-L * 0.8, 3.36}, {-L * 0.94, 3.0}, {-L, 2.3}, {-L, 0.95}};
  const std::array<V2, 3> slices = {{{-W, 0.96}, {0, 1}, {W, 0.96}}};
  auto at = [&](size_t si, size_t pi) -> V3 {
    const double x = slices[si][0], tuck = slices[si][1], z = profile[pi][0], y = profile[pi][1];
    return {x, 0.95 + (y - 0.95) * (si == 1 ? 1 : 0.99), z * tuck};
  };
  shellQuads(out, profile, slices.size(), at, paint);
  flanks(out, profile, slices.size(), at, paint);
  box(out, 0, 1.28, 0, W * 1.005, 0.3, L * 0.99, {0.2, 0.36, 0.62}, FIXED);
  for (double s : {-1.0, 1.0}) box(out, s * W * 0.99, 2.6, 0, 0.035, 0.44, L * 0.86, GLASS, FIXED);
  box(out, 0, 2.62, L * 0.9, W * 0.86, 0.46, 0.05, GLASS, FIXED);
  box(out, 0, 2.62, -L * 0.9, W * 0.86, 0.46, 0.05, GLASS, FIXED);
  box(out, 0, 1.55, L * 0.99, W * 0.6, 0.18, 0.05, LIGHT, FIXED);
  box(out, 0, 1.55, -L * 0.99, W * 0.6, 0.16, 0.05, RED, FIXED);
  box(out, 0, 3.56, 0.4, W * 0.5, 0.14, L * 0.35, DARK, FIXED);
  box(out, 0, 0.78, 0, W * 0.86, 0.22, L * 0.92, DARK, FIXED);
  for (double z : {L * 0.55, -L * 0.55}) box(out, W * 1.0, 2.0, z, 0.03, 0.85, 0.4, DARK, FIXED);
  wheels(out, L * 0.74, W * 0.8, 0.42, {-1, 1});
}

// models.ts:595-636 — people
inline void personBody(MeshBuilder& out) {
  box(out, 0, 1.26, 0, 0.19, 0.28, 0.12, {0.5, 0.5, 0.55});
  box(out, 0, 0.92, 0, 0.17, 0.10, 0.11, {0.28, 0.30, 0.36}, FIXED);
}
inline void personHead(MeshBuilder& out) { box(out, 0, 1.69, 0, 0.115, 0.135, 0.11, {1, 1, 1}); }
inline void personHair(MeshBuilder& out) { box(out, 0, 1.80, -0.01, 0.125, 0.06, 0.125, {1, 1, 1}); }
inline void riderTorso(MeshBuilder& out) {
  box(out, 0, 0.30, 0, 0.19, 0.30, 0.13, {0.5, 0.5, 0.55});
  box(out, 0, 0.04, 0, 0.17, 0.09, 0.12, {0.28, 0.30, 0.36}, FIXED);
  box(out, 0, 0.71, 0.02, 0.115, 0.13, 0.11, {0.86, 0.68, 0.54}, FIXED);
  box(out, 0, 0.83, 0.02, 0.125, 0.05, 0.12, {0.82, 0.24, 0.22}, FIXED);
  box(out, 0, 0.55, 0, 0.21, 0.06, 0.12, {0.5, 0.5, 0.55});
}
inline void personLeg(MeshBuilder& out) {
  box(out, 0, -0.44, 0, 0.075, 0.44, 0.09, {0.22, 0.24, 0.32}, FIXED);
  box(out, 0, -0.86, 0.03, 0.08, 0.05, 0.13, {0.12, 0.12, 0.14}, FIXED);
}
inline void personArm(MeshBuilder& out) {
  box(out, 0, -0.26, 0, 0.055, 0.26, 0.065, {0.5, 0.5, 0.55});
  box(out, 0, -0.55, 0, 0.055, 0.05, 0.06, {0.86, 0.68, 0.54}, FIXED);
}

// models.ts:646 — A bird: a pair of swept wings, drawn double-sided
inline void birdWing(MeshBuilder& out) {
  const Rgb c = {0.12, 0.12, 0.14};
  std::vector<std::array<V3, 3>> tris;
  for (double side : {1.0, -1.0}) {
    const V3 tip = {0.62 * side, 0.10, -0.16}, root = {0, 0, 0.08}, tail = {0, 0, -0.08};
    tris.push_back(side > 0 ? std::array<V3, 3>{root, tail, tip} : std::array<V3, 3>{tail, root, tip});
    tris.push_back(side > 0 ? std::array<V3, 3>{tail, root, tip} : std::array<V3, 3>{root, tail, tip});
  }
  for (const auto& t : tris) {
    const uint32_t base = (uint32_t)(out.positions.size() / 3);
    for (const V3& p : t) md::raw(out, p, {0, 1, 0}, c, 0);
    out.indices.insert(out.indices.end(), {base, base + 1, base + 2});
  }
}

// models.ts:671 — An airliner, seen from a long way down
inline void plane(MeshBuilder& out) {
  const Rgb white = {0.92, 0.93, 0.95};
  box(out, 0, 0, 0, 1.1, 1.1, 9.5, white);
  box(out, 0, 0, 1.0, 12.5, 0.22, 2.2, white);
  box(out, 0, 0, -8.0, 4.6, 0.2, 1.2, white);
  box(out, 0, 1.9, -8.2, 0.18, 1.9, 1.5, {0.22, 0.34, 0.6}, FIXED);
  for (double s : {-1.0, 1.0}) box(out, s * 5.0, -0.7, 1.4, 0.8, 0.8, 1.6, {0.55, 0.57, 0.62}, FIXED);
}

// models.ts:685 — A lamp on a wall, the Paris way
inline void wallLamp(MeshBuilder& out) {
  const Rgb iron = {0.10, 0.11, 0.12};
  box(out, 0, 0, 0.03, 0.08, 0.12, 0.03, iron, FIXED);
  box(out, 0, 0.06, 0.3, 0.025, 0.025, 0.3, iron, FIXED);
  box(out, 0, -0.1, 0.58, 0.02, 0.14, 0.02, iron, FIXED);
  box(out, 0, -0.34, 0.58, 0.13, 0.15, 0.13, {1.0, 0.92, 0.70}, EMIT);
  box(out, 0, -0.16, 0.58, 0.16, 0.03, 0.16, iron, FIXED);
}
// models.ts:694 — A lamp post
inline void lampPost(MeshBuilder& out) {
  const Rgb iron = {0.17, 0.18, 0.19};
  box(out, 0, 0.12, 0, 0.16, 0.12, 0.16, iron, FIXED);
  box(out, 0, 2.3, 0, 0.065, 2.2, 0.065, iron, FIXED);
  box(out, 0, 4.45, 0.28, 0.05, 0.05, 0.32, iron, FIXED);
  box(out, 0, 4.36, 0.58, 0.17, 0.10, 0.17, {1.0, 0.93, 0.72}, EMIT);
}

// models.ts:711 — A traffic light: a post, a head with three lamps, and a hood over each
inline void trafficLight(MeshBuilder& out) {
  const Rgb iron = {0.16, 0.17, 0.18};
  box(out, 0, 0.1, 0, 0.14, 0.1, 0.14, iron, FIXED);
  box(out, 0, 1.6, 0, 0.055, 1.5, 0.055, iron, FIXED);
  box(out, 0, 3.35, 0, 0.16, 0.42, 0.11, {0.1, 0.11, 0.12}, FIXED);
  const std::pair<double, Rgb> lamps[3] = {{3.66, {0.22, 0.06, 0.05}}, {3.35, {0.24, 0.17, 0.05}}, {3.04, {0.05, 0.2, 0.09}}};
  for (const auto& l : lamps) {
    box(out, 0, l.first, 0.12, 0.085, 0.085, 0.03, l.second, FIXED);
    box(out, 0, l.first + 0.11, 0.15, 0.1, 0.02, 0.06, {0.08, 0.09, 0.1}, FIXED);
  }
}

// models.ts:731 — a Paris potelet (post and ring, no faces underneath, no cap); the factory body
inline void bollardBuild(MeshBuilder& out, const Rgb& colour, double height) {
  if (fine::mark(out, fine::POTELET, 0, 0, 0, 0, colour, colour, height)) return;   // (port)
  auto open = [&](double cy, double h, double r) {
    auto P = [&](double sx, double sy, double sz) -> V3 { return {sx * r, cy + sy * h, sz * r}; };
    out.quad({{P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1)}}, {0, 0, 1}, UVQ, colour, FIXED);
    out.quad({{P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1)}}, {0, 0, -1}, UVQ, colour, FIXED);
    out.quad({{P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1)}}, {1, 0, 0}, UVQ, colour, FIXED);
    out.quad({{P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1)}}, {-1, 0, 0}, UVQ, colour, FIXED);
    out.quad({{P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), P(-1, 1, -1)}}, {0, 1, 0}, UVQ, colour, FIXED);
  };
  open(height / 2, height / 2, 0.045);
  open(height - 0.09, 0.025, 0.062);
}

// models.ts:754 — A box turned `tilt` radians about the x axis
inline void slab(MeshBuilder& out, double cx, double cy, double cz, double hx, double hy, double hz, double tilt, const Rgb& colour, double tag = FIXED) {
  const double c = std::cos(tilt), s = std::sin(tilt);
  auto P = [&](double sx, double sy, double sz) -> V3 { const double y = sy * hy, z = sz * hz; return {cx + sx * hx, cy + y * c + z * s, cz - y * s + z * c}; };
  auto N = [&](double x, double y, double z) -> V3 { return {x, y * c + z * s, -y * s + z * c}; };
  out.quad({{P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1)}}, N(0, 0, 1), UVQ, colour, tag);
  out.quad({{P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1)}}, N(0, 0, -1), UVQ, colour, tag);
  out.quad({{P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1)}}, N(1, 0, 0), UVQ, colour, tag);
  out.quad({{P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1)}}, N(-1, 0, 0), UVQ, colour, tag);
  out.quad({{P(-1, 1, 1), P(1, 1, 1), P(1, 1, -1), P(-1, 1, -1)}}, N(0, 1, 0), UVQ, colour, tag);
  out.quad({{P(-1, -1, -1), P(1, -1, -1), P(1, -1, 1), P(-1, -1, 1)}}, N(0, -1, 0), UVQ, colour, tag);
}

// models.ts:775 — A member along a side profile at x: boxes from point to point of pts ([z, y])
inline void member(MeshBuilder& out, double x, const std::vector<V2>& pts, double w, double t, const Rgb& colour) {
  for (size_t k = 0; k + 1 < pts.size(); k++) {
    const double za = pts[k][0], ya = pts[k][1], zb = pts[k + 1][0], yb = pts[k + 1][1];
    const double L = jsHypot({zb - za, yb - ya});
    slab(out, x, (ya + yb) / 2, (za + zb) / 2, w / 2, t / 2, L / 2 + t / 2, std::atan2(yb - ya, zb - za), colour);
  }
}

// models.ts:794 — THE SIDEWALK BENCH (SF's cast-iron and hardwood)
inline void bench(MeshBuilder& out) {
  if (fine::mark(out, fine::DOWNTOWN_BENCH)) return;   // (port) furniture_fine.hpp
  const Rgb iron = {0.065, 0.07, 0.075};
  const std::vector<Rgb> woods = {{0.44, 0.37, 0.29}, {0.41, 0.34, 0.27}, {0.46, 0.39, 0.31}, {0.42, 0.36, 0.29}, {0.45, 0.37, 0.28}};
  const double L = 0.9, SLAT = 0.024;
  const std::vector<V2> curve = {{0.25, 0.445}, {0.12, 0.432}, {-0.02, 0.42}, {-0.13, 0.425}, {-0.2, 0.455}, {-0.245, 0.52}, {-0.272, 0.6}, {-0.292, 0.69}, {-0.308, 0.78}, {-0.32, 0.86}};
  std::vector<double> lens = {0};
  for (size_t k = 1; k < curve.size(); k++) lens.push_back(lens[k - 1] + jsHypot({curve[k][0] - curve[k - 1][0], curve[k][1] - curve[k - 1][1]}));
  const double total = lens.back();
  struct At { double z, y, tz, ty; };
  auto at = [&](double s) -> At {
    size_t k = 1;
    while (k < curve.size() - 1 && lens[k] < s) k++;
    const double u = (s - lens[k - 1]) / jsOr1(lens[k] - lens[k - 1]);
    const double za = curve[k - 1][0], ya = curve[k - 1][1], zb = curve[k][0], yb = curve[k][1];
    const double d = jsOr1(lens[k] - lens[k - 1]);
    return {za + (zb - za) * u, ya + (yb - ya) * u, (zb - za) / d, (yb - ya) / d};
  };
  int n = 0;
  for (double s = 0.035; s < total - 0.02; s += 0.085, n++) {
    const At p = at(s);
    const double nz = p.ty, ny = -p.tz;
    slab(out, 0, p.y + ny * SLAT / 2, p.z + nz * SLAT / 2, L, SLAT / 2, 0.0325, std::atan2(p.ty, p.tz), woods[n % woods.size()]);
  }
  const double top = 0.035 + (n - 1) * 0.085 + 0.03;
  std::vector<V2> frame;
  for (double s = 0;; s = std::min(top, s + 0.04)) {
    const At p = at(s);
    frame.push_back({p.z - p.ty * 0.022, p.y + p.tz * 0.022});
    if (s >= top) break;
  }
  for (double x : {-0.8, 0.0, 0.8}) {
    const bool outer = x != 0;
    member(out, x, frame, outer ? 0.045 : 0.035, 0.04, iron);
    member(out, x, {{0.235, 0.41}, {0.25, 0.22}, {0.29, 0.03}}, outer ? 0.05 : 0.04, 0.045, iron);
    member(out, x, {{-0.11, 0.405}, {-0.2, 0.2}, {-0.31, 0.03}}, outer ? 0.05 : 0.04, 0.045, iron);
    box(out, x, 0.015, 0.3, outer ? 0.04 : 0.03, 0.015, 0.055, iron, FIXED);
    box(out, x, 0.015, -0.32, outer ? 0.04 : 0.03, 0.015, 0.055, iron, FIXED);
    if (!outer) continue;
    member(out, x * 1.02, {{-0.275, 0.64}, {-0.1, 0.655}, {0.1, 0.655}, {0.2, 0.645}, {0.245, 0.625}, {0.262, 0.592}, {0.255, 0.56}, {0.232, 0.548}, {0.236, 0.5}, {0.24, 0.45}}, 0.055, 0.032, iron);
  }
  box(out, 0, 0.16, -0.17, 0.8, 0.014, 0.014, iron, FIXED);
}

inline const Rgb BOULEVARD_GREEN = {0.16, 0.27, 0.21};  // models.ts:871

// models.ts:879 — A Métro entrance in Hector Guimard's cast iron
// canopy (port): the open glass roof on iron posts of Abbesses and the place Sainte-Opportune (Guimard's édicule, type A): the same railing, no lamps, a hipped glass roof with its
// front thrown up like a fan. The METROPOLITAIN panel hangs where the lamp posts' does (metrosigns.hpp).
inline void guimardCanopy(MeshBuilder& out) {
  const Rgb iron = {0.24, 0.38, 0.32}, pane = {0.55, 0.68, 0.66};
  const double X = 1.12, Z0 = -2.35, Z1 = 2.25, eave = 2.72, ridge = 3.3, over = 0.42, glassKind = -72;   // -72: the landmarks' clear glass (landmarks/kit)
  const auto pane4 = [&](const V3& a, const V3& b, const V3& c, const V3& d) {
    const V3 u = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v = {c[0] - a[0], c[1] - a[1], c[2] - a[2]}; V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    const double l = std::max(1e-9, std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2])); n = {n[0] / l, n[1] / l, n[2] / l};
    out.quad({a, b, c, d}, n, UVQ, pane, FIXED); out.quad({d, c, b, a}, {-n[0], -n[1], -n[2]}, UVQ, pane, FIXED); (void)glassKind;
  };
  for (double s : {-1.0, 1.0}) {
    for (int i = 0; i < 4; i++) {   // posts, forked under the eaves like stems
      const double z = Z0 + (Z1 - Z0) * i / 3;
      prism(out, s * X, z, 0.0, eave, 0.055, 8, iron, FIXED, 0.035);
      strut(out, {s * X, 2.15, z}, {s * (X + over * 0.9), eave + 0.02, z}, 0.035, 0.035, iron);
      strut(out, {s * X, 2.05, z}, {s * (X - 0.55), eave + 0.2, z}, 0.035, 0.035, iron);
      if (i < 3) for (double q : {-1.0, 1.0}) { const double zz = q < 0 ? z : z + (Z1 - Z0) / 3; strut(out, {s * X, 2.3, zz}, {s * X, eave - 0.02, zz - q * 0.42}, 0.03, 0.03, iron); }
    }
    strut(out, {s * X, eave, Z0}, {s * X, eave, Z1}, 0.07, 0.09, iron);
    strut(out, {s * (X + over), eave - 0.06, Z0 - 0.2}, {s * (X + over), eave - 0.06, Z1}, 0.045, 0.045, iron);
    const int n = 7;
    for (int i = 0; i < n; i++) {
      const double a = Z0 - 0.2 + (Z1 - Z0 + 0.2) * i / n, b = Z0 - 0.2 + (Z1 - Z0 + 0.2) * (i + 1) / n;
      pane4({s * (X + over), eave - 0.05, a}, {s * (X + over), eave - 0.05, b}, {0, ridge, std::max(b, Z0 + 0.6)}, {0, ridge, std::max(a, Z0 + 0.6)});
      strut(out, {s * (X + over), eave - 0.04, b}, {0, ridge + 0.01, std::max(b, Z0 + 0.6)}, 0.03, 0.03, iron);
    }
  }
  strut(out, {0, ridge, Z0 + 0.6}, {0, ridge, Z1}, 0.05, 0.05, iron);
  pane4({-(X + over), eave - 0.05, Z0 - 0.2}, {X + over, eave - 0.05, Z0 - 0.2}, {0, ridge, Z0 + 0.6}, {0, ridge, Z0 + 0.6});
  // the fan over the stairs' mouth: up and out from the lintel, highest at the corners
  const int nf = 8; const auto edge = [&](double t) -> V3 { const double u = std::fabs(t); return {t * (X + over + 0.18), ridge + 0.12 + 0.5 * u * u, Z1 + 1.0 - 0.25 * u * u}; };
  const auto root = [&](double t) -> V3 { return {t * (X + 0.05), eave + (ridge - eave) * (1 - std::fabs(t)), Z1}; };
  for (int i = 0; i < nf; i++) { const double a = -1 + 2.0 * i / nf, b = -1 + 2.0 * (i + 1) / nf; pane4(root(a), root(b), edge(b), edge(a)); strut(out, root(a), edge(a), 0.035, 0.035, iron); strut(out, edge(a), edge(b), 0.05, 0.05, iron); }
  strut(out, root(1), edge(1), 0.035, 0.035, iron); strut(out, {-X, eave, Z1}, {X, eave, Z1}, 0.07, 0.09, iron);
  for (double s : {-1.0, 1.0}) strut(out, {s * 0.6, 2.46, 2.05}, {s * 0.6, eave, Z1}, 0.025, 0.025, iron);   // the panel's hangers
}
inline void guimardRailing(MeshBuilder& out, bool lamps) {
  const Rgb iron = {0.24, 0.38, 0.32}, stone = {0.84, 0.76, 0.64};
  const double W = 0.95, L = 2.05;
  box(out, 0, 0.17, 0, 0.75, 0.01, L, {0.05, 0.05, 0.06}, FIXED);
  for (double s : {-1.0, 1.0}) box(out, s * W, 0.38, -0.02, 0.11, 0.23, L + 0.06, stone, FIXED);
  box(out, 0, 0.38, -L - 0.02, W + 0.11, 0.23, 0.11, stone, FIXED);
  const double top = 0.61;
  auto panel = [&](double ax, double az, double bx, double bz, bool post) {
    auto P = [&](double t, double y) -> V3 { return {ax + (bx - ax) * t, y, az + (bz - az) * t}; };
    if (post) prism(out, ax, az, top, top + 0.95, 0.075, 6, iron, FIXED, 0.035);
    strut(out, P(0, top + 0.12), P(1, top + 0.12), 0.03, 0.03, iron);
    strut(out, P(0, top + 0.6), P(1, top + 0.6), 0.025, 0.025, iron);
    const int n = 6;
    for (int i = 0; i < n; i++) {
      const double t0 = (double)i / n, t1 = (double)(i + 1) / n;
      const double y0 = top + 0.68 + 0.2 * std::sin(t0 * M_PI), y1 = top + 0.68 + 0.2 * std::sin(t1 * M_PI);
      strut(out, P(t0, y0), P(t1, y1), 0.035, 0.035, iron);
    }
    for (int i = 0; i < 10; i++) {
      const double a0 = ((double)i / 10) * M_PI * 2, a1 = ((double)(i + 1) / 10) * M_PI * 2;
      strut(out, P(0.5 + std::cos(a0) * 0.2, top + 0.36 + std::sin(a0) * 0.13), P(0.5 + std::cos(a1) * 0.2, top + 0.36 + std::sin(a1) * 0.13), 0.025, 0.025, iron);
    }
    for (double t : {0.2, 0.8}) {
      const V3 q = P(t, top + 0.42);
      prism(out, q[0], q[2], q[1] - 0.08, q[1] + 0.07, 0.05, 6, iron, FIXED, 0.02);
      strut(out, P(t, top + 0.12), P(t + (t < 0.5 ? 0.06 : -0.06), top + 0.36), 0.02, 0.02, iron);
    }
  };
  const int seg = 4;
  for (double s : {-1.0, 1.0}) for (int i = 0; i < seg; i++) {
    const double z0 = -L + ((double)i / seg) * 2 * L, z1 = -L + ((double)(i + 1) / seg) * 2 * L;
    panel(s * W, z0, s * W, z1, true);
  }
  panel(-W, -L, 0, -L, false);
  panel(0, -L, W, -L, true);
  if (lamps) {
  const std::vector<V2> path = {{W, 0.62}, {W, 1.3}, {W - 0.02, 2.0}, {W - 0.06, 2.6}, {W - 0.14, 3.1}, {W - 0.28, 3.45}, {W - 0.45, 3.55}, {W - 0.56, 3.45}};
  for (double s : {-1.0, 1.0}) {
    prism(out, s * W, L, 0.15, 0.62, 0.24, 8, stone, FIXED, 0.17);
    prism(out, s * W, L, 0.62, 1.05, 0.13, 8, iron, FIXED, 0.06);
    for (size_t i = 0; i + 1 < path.size(); i++) {
      const double x0 = path[i][0], y0 = path[i][1], x1 = path[i + 1][0], y1 = path[i + 1][1];
      const double w = 0.075 - (double)i * 0.006;
      strut(out, {s * x0, y0, L}, {s * x1, y1, L}, w, w, iron);
    }
    const double lx = s * (W - 0.56);
    prism(out, lx, L, 3.12, 3.42, 0.06, 6, iron, FIXED, 0.1);
    prism(out, lx, L, 3.0, 3.3, 0.06, 8, {0.95, 0.12, 0.08}, EMIT, 0.1);
  }
  }
  auto cb = [&](double t) -> V3 { return {(t * 2 - 1) * (W - 0.03), 2.62 + 0.12 * std::sin(t * M_PI), L}; };
  if (lamps) for (int i = 0; i < 8; i++) strut(out, cb((double)i / 8), cb((double)(i + 1) / 8), 0.06, 0.06, iron);
  const int n = 16;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2, a1 = ((double)(i + 1) / n) * M_PI * 2;
    auto R = [&](double a) -> V3 { return {std::cos(a) * 0.74, 2.32 + std::sin(a) * 0.2, L}; };
    strut(out, R(a0), R(a1), 0.04, 0.05, iron);
  }
  const Rgb amber = {0.86, 0.79, 0.5};
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2, a1 = ((double)(i + 1) / n) * M_PI * 2;
    for (double f : {-1.0, 1.0}) {
      const double z = L + f * 0.02;
      const V3 c = {0, 2.32, z};
      const V3 A = {std::cos(a0) * 0.73, 2.32 + std::sin(a0) * 0.19, z};
      const V3 B = {std::cos(a1) * 0.73, 2.32 + std::sin(a1) * 0.19, z};
      out.quad(f > 0 ? std::array<V3, 4>{c, A, B, c} : std::array<V3, 4>{c, B, A, c}, {0, 0, f}, UVQ, amber, FIXED);
    }
  }
}

inline void guimardEntrance(MeshBuilder& out) { guimardRailing(out, true); }
inline void guimardOpenEdicule(MeshBuilder& out) { guimardRailing(out, false); guimardCanopy(out); }

// models.ts:957
inline void boulevardEntrance(MeshBuilder& out) {
  const Rgb iron = {0.2, 0.3, 0.26}, stone = {0.8, 0.74, 0.64};
  box(out, 0, 0.17, 0, 0.75, 0.01, 2.0, {0.05, 0.05, 0.06}, FIXED);
  for (double s : {-1.0, 1.0}) {
    box(out, s * 0.92, 0.38, 0, 0.1, 0.23, 2.05, stone, FIXED);
    box(out, s * 0.92, 1.5, 0, 0.03, 0.02, 2.05, iron, FIXED);
    for (double z = -1.95; z <= 2.0; z += 0.15) box(out, s * 0.92, 1.05, z, 0.012, 0.45, 0.012, iron, FIXED);
  }
  box(out, 0, 0.38, -2.05, 1.02, 0.23, 0.1, stone, FIXED);
  box(out, 0, 1.5, -2.05, 0.92, 0.02, 0.03, iron, FIXED);
  for (double x = -0.85; x <= 0.86; x += 0.15) box(out, x, 1.05, -2.05, 0.012, 0.45, 0.012, iron, FIXED);
}
// models.ts:972
inline void nycSubwayEntrance(MeshBuilder& out) {
  const Rgb iron = {0.12, 0.2, 0.15};
  box(out, 0, 0.17, 0, 0.75, 0.01, 1.9, {0.05, 0.05, 0.06}, FIXED);
  for (double s : {-1.0, 1.0}) {
    box(out, s * 0.8, 0.95, 0, 0.03, 0.03, 1.95, iron, FIXED);
    box(out, s * 0.8, 0.55, 0, 0.02, 0.4, 1.95, iron, FIXED);
    box(out, s * 0.8, 1.2, 1.95, 0.05, 1.05, 0.05, iron, FIXED);
    prism(out, s * 0.8, 1.95, 2.25, 2.55, 0.16, 8, {0.3, 0.85, 0.4}, EMIT, 0.16);
  }
  box(out, 0, 0.55, -1.95, 0.8, 0.4, 0.02, iron, FIXED);
}
// models.ts:985
inline void ctaEntrance(MeshBuilder& out) {
  const Rgb steel = {0.22, 0.24, 0.26};
  box(out, 0, 0.17, 0, 0.75, 0.01, 1.9, {0.05, 0.05, 0.06}, FIXED);
  for (double s : {-1.0, 1.0}) box(out, s * 0.8, 0.55, 0, 0.03, 0.4, 1.95, steel, FIXED);
  box(out, 0, 0.55, -1.95, 0.8, 0.4, 0.02, steel, FIXED);
  box(out, 1.05, 1.5, 1.9, 0.05, 1.35, 0.05, steel, FIXED);
  box(out, 1.05, 2.75, 1.9, 0.04, 0.3, 0.5, {0.1, 0.3, 0.65}, FIXED);
  box(out, 1.08, 2.75, 1.9, 0.01, 0.12, 0.4, {0.95, 0.95, 0.95}, FIXED);
}
// models.ts:996
inline void genericEntrance(MeshBuilder& out) {
  const Rgb steel = {0.25, 0.26, 0.28};
  box(out, 0, 0.17, 0, 0.75, 0.01, 1.9, {0.05, 0.05, 0.06}, FIXED);
  for (double s : {-1.0, 1.0}) box(out, s * 0.8, 0.55, 0, 0.03, 0.4, 1.95, steel, FIXED);
  box(out, 0, 0.55, -1.95, 0.8, 0.4, 0.02, steel, FIXED);
  box(out, 1.05, 1.4, 1.9, 0.05, 1.25, 0.05, steel, FIXED);
  box(out, 1.05, 2.6, 1.9, 0.04, 0.3, 0.3, {0.9, 0.9, 0.9}, FIXED);
}
// models.ts:1007
inline void drinkingTap(MeshBuilder& out) {
  if (fine::mark(out, fine::TAP)) return;   // (port)
  const Rgb metal = {0.35, 0.37, 0.4};
  box(out, 0, 0.5, 0, 0.1, 0.5, 0.1, metal, FIXED);
  box(out, 0, 0.95, 0.12, 0.16, 0.04, 0.16, metal, FIXED);
}
// models.ts:1017 — A Morris column
inline void morrisColumn(MeshBuilder& out) {
  if (fine::mark(out, fine::MORRIS)) return;   // (port)
  const Rgb g = BOULEVARD_GREEN;
  prism(out, 0, 0, 0, 0.3, 0.72, 12, g);
  prism(out, 0, 0, 0.3, 2.7, 0.6, 12, {0.92, 0.9, 0.84});
  prism(out, 0, 0, 2.7, 2.85, 0.7, 12, g);
  prism(out, 0, 0, 2.85, 3.4, 0.66, 12, g, FIXED, 0.22);
  prism(out, 0, 0, 3.4, 3.7, 0.12, 8, g, FIXED, 0);
}
// models.ts:1032 — One panel of Paris's low kerb barrier
inline void boulevardBarrier(MeshBuilder& out) {
  const Rgb iron = {0.08, 0.1, 0.09};
  const double L = 0.625, H = 0.9;
  for (double z : {-L, L}) box(out, 0, H / 2, z, 0.025, H / 2, 0.025, iron, FIXED);
  box(out, 0, H - 0.02, 0, 0.018, 0.02, L, iron, FIXED);
  box(out, 0, 0.12, 0, 0.018, 0.02, L, iron, FIXED);
  for (double f : {1.0, -1.0}) {
    const double x = f * 0.012, t = 0.02;
    const double segs[2][4] = {{-L, 0.14, L, H - 0.04}, {-L, H - 0.04, L, 0.14}};
    for (const auto& sg : segs) {
      const double z0 = sg[0], y0 = sg[1], z1 = sg[2], y1 = sg[3];
      const double dz = z1 - z0, dy = y1 - y0, l = jsHypot({dz, dy}), nz = (-dy / l) * t, ny = (dz / l) * t;
      const V3 pts[4] = {{x, y0 - ny, z0 - nz}, {x, y1 - ny, z1 - nz}, {x, y1 + ny, z1 + nz}, {x, y0 + ny, z0 + nz}};
      out.quad(f > 0 ? std::array<V3, 4>{pts[3], pts[2], pts[1], pts[0]} : std::array<V3, 4>{pts[0], pts[1], pts[2], pts[3]}, {f, 0, 0}, UVQ, iron, FIXED);
    }
  }
}
// models.ts:1055 — The Métro's totem
inline void metroTotem(MeshBuilder& out) {
  const Rgb post = {0.16, 0.2, 0.22}, yellow = {0.98, 0.78, 0.14}, discC = {0.12, 0.2, 0.3};
  box(out, 0, 1.45, 0, 0.05, 1.45, 0.05, post, FIXED);
  const double cy = 3.2, R = 0.42;
  for (double f : {1.0, -1.0}) {
    const double z = f * 0.045;
    for (int i = 0; i < 16; i++) {
      const double a0 = ((double)i / 16) * M_PI * 2, a1 = ((double)(i + 1) / 16) * M_PI * 2;
      auto ring = [&](double r, double a) -> V3 { return {std::cos(a) * r, cy + std::sin(a) * r, z}; };
      auto flip = [&](const std::array<V3, 4>& p) { return f > 0 ? p : std::array<V3, 4>{p[3], p[2], p[1], p[0]}; };
      out.quad(flip({{ring(R * 0.84, a0), ring(R, a0), ring(R, a1), ring(R * 0.84, a1)}}), {0, 0, f}, UVQ, yellow, EMIT);
      V3 d1 = ring(R * 0.84, a0), d2 = ring(R * 0.84, a1);
      d1[2] = z - f * 0.002; d2[2] = z - f * 0.002;
      out.quad(flip({{{0, cy, z - f * 0.002}, d1, d2, {0, cy, z - f * 0.002}}}), {0, 0, f}, UVQ, discC, FIXED);
    }
    const double zz = z + f * 0.004, h = 0.26, w = 0.2, t = 0.045;
    auto stroke = [&](double x0, double y0, double x1, double y1) {
      const double dx = x1 - x0, dy = y1 - y0, L = jsOr1(jsHypot({dx, dy})), nx = (-dy / L) * t, ny = (dx / L) * t;
      const std::array<V3, 4> pts = {{{x0 - nx, cy + y0 - ny, zz}, {x1 - nx, cy + y1 - ny, zz}, {x1 + nx, cy + y1 + ny, zz}, {x0 + nx, cy + y0 + ny, zz}}};
      out.quad(f > 0 ? pts : std::array<V3, 4>{pts[3], pts[2], pts[1], pts[0]}, {0, 0, f}, UVQ, yellow, EMIT);
    };
    stroke(-w, -h / 2, -w, h / 2); stroke(w, -h / 2, w, h / 2);
    stroke(-w, h / 2, 0, -h / 6); stroke(0, -h / 6, w, h / 2);
  }
}
// models.ts:1090 — A Paris news kiosque, after Davioud's
inline void boulevardNewsstand(MeshBuilder& out) {
  if (fine::mark(out, fine::NEWSSTAND)) return;   // (port)
  const Rgb g = {0.1, 0.25, 0.18}, dark = {0.05, 0.14, 0.1};
  const double R = 1.2;
  struct Face { double cx, cz, nx, nz, tx, tz; };
  auto face = [&](int k) -> Face {
    const double a = (((double)k + 0.5) / 6) * M_PI * 2;
    const double ap = R * std::cos(M_PI / 6);
    return {std::sin(a) * ap, std::cos(a) * ap, std::sin(a), std::cos(a), std::cos(a), -std::sin(a)};
  };
  prism(out, 0, 0, 0, 0.18, R + 0.06, 6, dark, FIXED);
  prism(out, 0, 0, 0.18, 2.3, R, 6, g, FIXED);
  const std::array<Rgb, 6> pc = {{{0.92, 0.86, 0.72}, {0.82, 0.3, 0.24}, {0.25, 0.42, 0.66}, {0.95, 0.78, 0.3}, {0.9, 0.9, 0.88}, {0.55, 0.25, 0.45}}};
  auto flat = [&](const Face& c, double off, double dx, double y, double hw, double hh, const Rgb& col, double tag = FIXED) {
    const double x = c.cx + c.nx * off + c.tx * dx;
    const double z = c.cz + c.nz * off + c.tz * dx;
    out.quad({{{x - c.tx * hw, y - hh, z - c.tz * hw}, {x + c.tx * hw, y - hh, z + c.tz * hw}, {x + c.tx * hw, y + hh, z + c.tz * hw}, {x - c.tx * hw, y + hh, z - c.tz * hw}}},
             {c.nx, 0, c.nz}, UVQ, col, tag);
  };
  for (int k = 0; k < 6; k++) {
    const Face c = face(k);
    flat(c, 0.015, 0, 2.05, 0.5, 0.2, dark);
    flat(c, 0.02, 0, 2.05, 0.46, 0.17, pc[k]);
    if (k == 1) {
      flat(c, 0.02, 0, 1.3, 0.48, 0.55, {0.08, 0.08, 0.08});
      box(out, c.cx + c.nx * 0.2, 0.8, c.cz + c.nz * 0.2, 0.45, 0.03, 0.2, dark, FIXED);
      for (int i = 0; i < 4; i++) flat(c, 0.03, -0.33 + i * 0.22, 1.05, 0.09, 0.13, pc[(i + 2) % 6]);
      flat(c, 0.03, 0, 2.05, 0.46, 0.17, {0.93, 0.88, 0.72});
      for (int i = 0; i < 6; i++) flat(c, 0.04, -0.3 + i * 0.12, 2.05, 0.035, 0.07, dark);
      const double rx = c.cx + c.nx * 0.55 + c.tx * 0.95, rz = c.cz + c.nz * 0.55 + c.tz * 0.95;
      prism(out, rx, rz, 0, 0.05, 0.2, 6, dark);
      prism(out, rx, rz, 0.05, 1.7, 0.02, 6, {0.4, 0.4, 0.4});
      for (int row = 0; row < 4; row++) prism(out, rx, rz, 0.5 + row * 0.3, 0.72 + row * 0.3, 0.16, 6, pc[(row + k) % 6], FIXED, 0.16, false);
    } else {
      for (int r = 0; r < 2; r++) for (int i = 0; i < 3; i++) flat(c, 0.02, -0.3 + i * 0.3, 1.0 + r * 0.42, 0.12, 0.16, pc[(k + r * 2 + i) % 6]);
    }
  }
  prism(out, 0, 0, 2.3, 2.42, R + 0.05, 6, dark, FIXED, R + 0.42);
  for (int k = 0; k < 12; k++) {
    const double a = ((double)k / 12) * M_PI * 2 + M_PI / 12;
    const double x = std::sin(a) * (R + 0.36), z = std::cos(a) * (R + 0.36);
    const double tx = std::cos(a) * 0.17, tz = -std::sin(a) * 0.17;
    out.quad({{{x - tx, 2.3, z - tz}, {x + tx, 2.3, z + tz}, {x, 2.14, z}, {x, 2.14, z}}}, {std::sin(a), 0, std::cos(a)}, UVQ, g, FIXED);
  }
  prism(out, 0, 0, 2.42, 2.7, R + 0.42, 6, g, FIXED, R * 0.72);
  prism(out, 0, 0, 2.7, 2.95, R * 0.72, 6, g, FIXED, R * 0.36);
  prism(out, 0, 0, 2.95, 3.25, 0.22, 6, dark, FIXED, 0.2);
  prism(out, 0, 0, 3.25, 3.35, 0.3, 6, g, FIXED, 0.08);
  prism(out, 0, 0, 3.35, 3.62, 0.05, 6, {0.72, 0.6, 0.3}, FIXED, 0.015);
}
// models.ts:1152
inline void boulevardKiosk(MeshBuilder& out) {
  if (fine::mark(out, fine::NEWSSTAND)) return;   // (port)
  const Rgb g = BOULEVARD_GREEN;
  prism(out, 0, 0, 0, 2.3, 1.2, 8, g);
  const std::array<Rgb, 4> pc = {{{0.85, 0.3, 0.25}, {0.95, 0.85, 0.4}, {0.3, 0.5, 0.75}, {0.9, 0.9, 0.88}}};
  for (int i = 0; i < 8; i++) {
    const double a = (((double)i + 0.5) / 8) * M_PI * 2;
    box(out, std::sin(a) * 1.13, 1.45, std::cos(a) * 1.13, 0.4, 0.3, 0.01, pc[i % 4], FIXED);
  }
  prism(out, 0, 0, 2.3, 2.45, 1.4, 8, g);
  prism(out, 0, 0, 2.45, 3.2, 1.35, 8, g, FIXED, 0.2);
  prism(out, 0, 0, 3.2, 3.5, 0.1, 6, g, FIXED, 0);
}
// models.ts:1166
inline void roundStand(MeshBuilder& out) { fine::mark(out, fine::ROUND_STAND); }   // (port: geo/kiosk_spots.hpp)
inline void roundColumn(MeshBuilder& out) { fine::mark(out, fine::ROUND_COLUMN); }
inline void kiosk(MeshBuilder& out) {
  if (fine::mark(out, fine::HUT)) return;   // (port)
  box(out, 0, 1.2, 0, 1.2, 1.2, 0.9, {0.55, 0.57, 0.6}, FIXED);
  box(out, 0, 2.5, 0.3, 1.35, 0.06, 1.25, {0.75, 0.2, 0.18}, FIXED);
}

// models.ts:1178-1186 — ONE PARKED BICYCLE
TUNE(int, BIKE_TYRE_SEG, 10);
TUNE(double, BIKE_WHEEL_R, 0.33);
TUNE(double, BIKE_TYRE, 0.03);
TUNE(double, BIKE_TYRE_W, 0.036);
TUNE(double, BIKE_TUBE, 0.03);
TUNE(double, BIKE_BASE, 1.05);
constexpr V3 BIKE_BASKET = {0.12, 0.06, 0.13};
struct BikeLook { Rgb colour{}; double bars = 0; std::optional<Rgb> basket; bool step = false; std::optional<Rgb> tyre; };
inline const Rgb BIKE_METAL = {0.55, 0.55, 0.57};

// models.ts:1188
inline void bikeAt0(MeshBuilder& b, const BikeLook& o) {
  const Rgb tyre = o.tyre ? *o.tyre : Rgb{0.08, 0.08, 0.08};
  const Rgb c = o.colour;
  const double R = BIKE_WHEEL_R, Y = R, hw = BIKE_TYRE_W / 2, T = BIKE_TUBE;
  for (double wx : {0.0, BIKE_BASE}) {
    auto pt = [&](double a, double r, double z) -> V3 { return {wx + std::cos(a) * r, Y + std::sin(a) * r, z}; };
    for (int k = 0; k < BIKE_TYRE_SEG; k++) {
      const double a0 = ((double)k / BIKE_TYRE_SEG) * M_PI * 2, a1 = ((double)(k + 1) / BIKE_TYRE_SEG) * M_PI * 2, am = (a0 + a1) / 2;
      b.quad({{pt(a0, R, -hw), pt(a0, R, hw), pt(a1, R, hw), pt(a1, R, -hw)}}, {std::cos(am), std::sin(am), 0}, UVQ, tyre, FIXED);
      for (double s : {1.0, -1.0}) {
        const std::array<V3, 4> q = {{pt(a0, R, s * hw), pt(a0, R - BIKE_TYRE, s * hw), pt(a1, R - BIKE_TYRE, s * hw), pt(a1, R, s * hw)}};
        b.quad(s > 0 ? q : std::array<V3, 4>{q[3], q[2], q[1], q[0]}, {0, 0, s}, UVQ, tyre, FIXED);
      }
    }
    strut(b, {wx, Y, -0.05}, {wx, Y, 0.05}, 0.025, 0.025, BIKE_METAL, FIXED, false);
  }
  const V3 bb = {0.42, 0.3, 0}, seat = {0.32, 0.8, 0}, headT = {0.9, 0.84, 0}, headB = {0.94, 0.68, 0};
  auto tubeF = [&](const V3& a, const V3& e, double w = BIKE_TUBE) { strut(b, a, e, w, w, c, FIXED, false); };
  tubeF(bb, seat);
  tubeF(headB, bb, T * 1.2);
  if (o.step) tubeF({0.92, 0.6, 0}, {0.5, 0.36, 0}, T * 1.2);
  else tubeF(seat, headT);
  tubeF(headT, headB, T * 1.2);
  for (double s : {-1.0, 1.0}) {
    tubeF(bb, {0, Y, s * 0.05}, T * 0.7);
    tubeF({0.33, 0.76, 0}, {0, Y, s * 0.05}, T * 0.7);
    tubeF(headB, {BIKE_BASE, Y, s * 0.045}, T * 0.8);
  }
  strut(b, seat, {0.3, 0.9, 0}, 0.022, 0.022, BIKE_METAL, FIXED, false);
  strut(b, {0.19, 0.92, 0}, {0.42, 0.92, 0}, 0.075, 0.04, tyre, FIXED, true);
  const V3 stem = {0.88, 0.98, 0};
  tubeF(headT, stem, 0.024);
  const double ba = o.bars, bx = std::sin(ba) * 0.25, bz = std::cos(ba) * 0.25;
  strut(b, {stem[0] - bx, stem[1], -bz}, {stem[0] + bx, stem[1], bz}, 0.024, 0.024, tyre, FIXED, false);
  if (o.basket) box(b, 1.1, 0.86, 0, BIKE_BASKET[0], BIKE_BASKET[1], BIKE_BASKET[2], *o.basket, FIXED);
}
// models.ts:1226 — Stamp one parked bike into out
inline void parkedBike(MeshBuilder& out, double x0, double z, double yaw, const BikeLook& look) {
  if (fine::mark(out, look.basket ? look.step ? fine::BIKE_STEP_BASKET : fine::BIKE_BASKET : look.step ? fine::BIKE_STEP : fine::BIKE, x0, 0, z, yaw, look.colour, look.basket ? *look.basket : look.colour)) return;   // (port)
  MeshBuilder b;
  bikeAt0(b, look);
  const double cs = std::cos(yaw), sn = std::sin(yaw);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < b.positions.size(); i += 3) {
    const double px = b.positions[i], pz = b.positions[i + 2];
    out.positions.insert(out.positions.end(), {x0 + px * cs + pz * sn, b.positions[i + 1], z - px * sn + pz * cs});
    const double nx = b.normals[i], nz = b.normals[i + 2];
    out.normals.insert(out.normals.end(), {nx * cs + nz * sn, b.normals[i + 1], -nx * sn + nz * cs});
  }
  for (double u : b.uvs) out.uvs.push_back(u);
  for (double u : b.colors) out.colors.push_back(u);
  for (uint32_t k : b.indices) out.indices.push_back(base + k);
}
// models.ts:1242 — An inverted-U hoop of round-ish steel
inline void hoop(MeshBuilder& out, double xa, double xb, double z, double h, const Rgb& colour, bool alongZ = false) {
  const double r = (xb - xa) / 2, cx = (xa + xb) / 2, yk = h - r * 0.8;
  if (fine::mark(out, fine::HOOP, alongZ ? z : cx, 0, alongZ ? cx : z, alongZ ? M_PI / 2 : 0, colour, colour, h / .82, (xb - xa) / .6)) return;   // (port)
  auto P = [&](double u, double y) -> V3 { return alongZ ? V3{z, y, u} : V3{u, y, z}; };
  std::vector<V3> pts = {P(xa, 0), P(xa, yk)};
  for (int k = 1; k < 4; k++) { const double a = M_PI - ((double)k / 4) * M_PI; pts.push_back(P(cx + std::cos(a) * r, yk + std::sin(a) * r * 0.8)); }
  pts.push_back(P(xb, yk)); pts.push_back(P(xb, 0));
  for (size_t i = 0; i + 1 < pts.size(); i++) strut(out, pts[i], pts[i + 1], 0.045, 0.045, colour, FIXED, false);
}

// models.ts:1257 — the seeded generator the parked-row models share: h = (imul(h ^ (h >>> 15), 0x2c1b3c6d) + 0x9e3779b9) >>> 0; h / 2^32
struct SeedRand {
  uint32_t h;
  explicit SeedRand(double seed) : h(toUint32(seed)) {}
  double operator()() { h = (uint32_t)((uint32_t)imul((double)(h ^ (h >> 15)), 0x2c1b3c6d) + 0x9e3779b9u); return h / 4294967296.0; }
};

// models.ts:1270 — the bike-share station body
inline void bikeDocksBuild(MeshBuilder& out, const Rgb& colour) {
  if (!fine::mark(out, fine::TERMINAL, 0, 0, -3.4, -M_PI / 2, colour)) {   // (port)
  box(out, 0, 0.7, -3.4, 0.16, 0.7, 0.14, colour, FIXED);
  box(out, 0, 1.15, -3.26, 0.13, 0.18, 0.01, {0.1, 0.12, 0.14}, FIXED);
  }
  for (int i = 0; i < 7; i++) {
    const double z = -2.6 + i * 0.85;
    if (!fine::mark(out, fine::DOCK, 0, 0, z, 0, colour)) box(out, 0, 0.38, z, 0.04, 0.38, 0.07, colour, FIXED);
    if (i % 3 != 1) { BikeLook l; l.colour = colour; l.step = true; l.basket = Rgb{0.2, 0.21, 0.22}; l.bars = (i % 2 - 0.5) * 0.4; parkedBike(out, 0.15, z, 0, l); }
  }
}
// models.ts:1288 — A VÉLIB' station
inline void velibStationBuild(MeshBuilder& out, double n, double seed) {
  const Rgb grey = {0.42, 0.44, 0.45}, tyre = {0.08, 0.08, 0.08};
  const double L = (n - 1) * 0.8;
  if (!fine::mark(out, fine::VELIB_TERMINAL, 0, 0, -L / 2 - 0.9, 0, grey)) {   // (port)
  box(out, 0, 0.95, -L / 2 - 0.9, 0.22, 0.95, 0.16, grey, FIXED);
  box(out, 0.17, 1.2, -L / 2 - 0.9, 0.06, 0.45, 0.13, {0.86, 0.86, 0.82}, FIXED);
  }
  SeedRand r(seed);
  for (int i = 0; i < n; i++) {
    const double z = -L / 2 + i * 0.8;
    if (!fine::mark(out, fine::DOCK, 0, 0, z, 0, grey, grey, 0.84 / 0.765)) box(out, 0, 0.42, z, 0.06, 0.42, 0.09, grey, FIXED);
    if (r() < 0.33) continue;
    const Rgb c = r() < 0.35 ? Rgb{0.32, 0.62, 0.66} : Rgb{0.42, 0.68, 0.28};
    BikeLook l; l.colour = c; l.step = true; l.basket = Rgb{0.2, 0.21, 0.22}; l.bars = (r() - 0.5) * 0.5; l.tyre = tyre;
    parkedBike(out, 0.3, z, 0, l);
  }
}
// models.ts:1324 — bike parking rows
inline void bikeParkingBuild(MeshBuilder& out, double n, double seed) {
  const Rgb steel = {0.42, 0.43, 0.44}, tyre = {0.08, 0.08, 0.08};
  const std::vector<Rgb> PAINT = {{0.1, 0.1, 0.11}, {0.12, 0.13, 0.16}, {0.55, 0.56, 0.58}, {0.72, 0.12, 0.12}, {0.16, 0.3, 0.55}, {0.48, 0.74, 0.2}, {0.88, 0.88, 0.86}, {0.3, 0.32, 0.3}, {0.75, 0.45, 0.2}};
  SeedRand r(seed);
  const double L = (n - 1) * 0.9;
  auto pick = [&]() { return PAINT[(size_t)std::floor(r() * (double)PAINT.size())]; };
  auto bike = [&](double z, double x0, const Rgb& c, double yaw) {
    BikeLook l; l.colour = c; l.tyre = tyre;
    l.bars = (r() - 0.5) * 0.9;
    if (r() < 0.25) l.basket = r() < 0.5 ? Rgb{0.1, 0.1, 0.1} : Rgb{0.5, 0.38, 0.22};
    l.step = r() < 0.3;
    parkedBike(out, x0, z, yaw, l);
  };
  auto skew = [&]() { return (r() - 0.5) * 0.36; };
  const double fill = 0.45 + r() * 0.55;
  for (int i = 0; i < n; i++) {
    const double z = -L / 2 + i * 0.9;
    hoop(out, 0.15, 0.75, z, 0.82, steel);
    if (r() < fill) {
      const double zz = z + 0.12 + (r() - 0.5) * 0.08; const double xx = -0.05 - r() * 0.25; const Rgb c = pick(); const double sk = skew();
      bike(zz, xx, c, sk);
    }
    if (r() < fill * 0.8) {
      const double zz = z - 0.12 + (r() - 0.5) * 0.08; const double xx = 0.05 - r() * 0.2; const Rgb c = pick(); const double sk = skew();
      bike(zz, xx, c, sk);
    }
  }
  if (r() < 0.35) { const Rgb c = pick(); const double u = r(); bike(L / 2 + 0.35, 0.35, c, -M_PI / 2 + (u - 0.5) * 0.5); }
}
// models.ts:1363 — Two-wheelers parked in a row
inline void motoParkingBuild(MeshBuilder& out, double n, double seed) {
  const Rgb tyre = {0.07, 0.07, 0.07}, seat = {0.1, 0.09, 0.09}, chrome = {0.55, 0.56, 0.58};
  const std::vector<Rgb> PAINT = {{0.08, 0.08, 0.09}, {0.9, 0.9, 0.88}, {0.55, 0.56, 0.58}, {0.2, 0.21, 0.24}, {0.62, 0.1, 0.1}, {0.14, 0.24, 0.45}, {0.7, 0.72, 0.62}, {0.1, 0.1, 0.11}};
  SeedRand r(seed);
  const double L = (n - 1) * 1.0;
  for (int i = 0; i < n; i++) {
    if (r() < 0.12) continue;
    const double z = -L / 2 + i * 1.0 + (r() - 0.5) * 0.15;
    const Rgb c = PAINT[(size_t)std::floor(r() * (double)PAINT.size())];
    if (r() < 0.7) {
      for (double wx : {0.25, 1.55}) box(out, wx, 0.22, z, 0.22, 0.22, 0.05, tyre, FIXED);
      box(out, 0.9, 0.32, z, 0.4, 0.06, 0.17, c, FIXED);
      box(out, 1.4, 0.65, z, 0.08, 0.33, 0.2, c, FIXED);
      box(out, 0.45, 0.5, z, 0.3, 0.16, 0.18, c, FIXED);
      box(out, 0.5, 0.71, z, 0.32, 0.05, 0.15, seat, FIXED);
      box(out, 1.42, 1.02, z, 0.05, 0.03, 0.33, chrome, FIXED);
      if (r() < 0.35) box(out, 0.08, 0.9, z, 0.16, 0.14, 0.19, PAINT[0], FIXED);
    } else {
      for (double wx : {0.3, 1.75}) box(out, wx, 0.32, z, 0.32, 0.32, 0.06, tyre, FIXED);
      box(out, 1.0, 0.55, z, 0.45, 0.14, 0.13, chrome, FIXED);
      box(out, 1.2, 0.85, z, 0.25, 0.12, 0.16, c, FIXED);
      box(out, 0.65, 0.83, z, 0.3, 0.05, 0.14, seat, FIXED);
      box(out, 1.62, 0.75, z, 0.04, 0.35, 0.05, chrome, FIXED);
      box(out, 1.55, 1.08, z, 0.04, 0.03, 0.36, tyre, FIXED);
    }
  }
}

// models.ts:1401 — A fire hydrant (red unless painted otherwise)
inline void hydrant(MeshBuilder& out, const Rgb& body, const Rgb& top) {
  if (fine::mark(out, fine::HYDRANT, 0, 0, 0, 0, body, top)) return;   // (port)
  prism(out, 0, 0, 0, 0.08, 0.17, 8, body);
  prism(out, 0, 0, 0.08, 0.6, 0.12, 8, body);
  prism(out, 0, 0, 0.6, 0.66, 0.15, 8, top);
  prism(out, 0, 0, 0.66, 0.78, 0.12, 8, top, FIXED, 0.04);
  for (double s : {-1.0, 1.0}) box(out, s * 0.16, 0.42, 0, 0.05, 0.05, 0.05, body, FIXED);
  box(out, 0, 0.42, 0.15, 0.06, 0.06, 0.04, {0.85, 0.85, 0.8}, FIXED);
}
inline void hydrant(MeshBuilder& out) { const Rgb b = {0.78, 0.16, 0.12}; hydrant(out, b, b); }
inline void hydrant(MeshBuilder& out, const Rgb& body) { hydrant(out, body, body); }

namespace md {
// models.ts:1425 — A signal head facing +z
inline void signalHead(MeshBuilder& out, double x, double y, double z, const Rgb& housing, bool backplate, double scale = 1) {
  const double s = scale;
  box(out, x, y, z, 0.15 * s, 0.46 * s, 0.12 * s, housing, FIXED);
  if (backplate) box(out, x, y, z - 0.13 * s, 0.26 * s, 0.56 * s, 0.01, {0.06, 0.06, 0.07}, FIXED);
  const std::pair<double, Rgb> lamps[3] = {{0.29, {0.22, 0.05, 0.04}}, {0, {0.24, 0.17, 0.04}}, {-0.29, {0.04, 0.2, 0.08}}};
  for (const auto& l : lamps) {
    const double dy = l.first;
    disc(out, x, y + dy * s, z + 0.121 * s, 0.1 * s, l.second, FIXED);
    box(out, x, y + (dy + 0.12) * s, z + 0.19 * s, 0.12 * s, 0.012 * s, 0.07 * s, housing, FIXED);
    for (double sx : {-1.0, 1.0}) box(out, x + sx * 0.115 * s, y + (dy + 0.04) * s, z + 0.19 * s, 0.006, 0.08 * s, 0.07 * s, housing, FIXED);
  }
}
}  // namespace md

// models.ts:1443 — A Paris signal
inline void trafficLightBoulevard(MeshBuilder& out) {
  const Rgb green = {0.13, 0.2, 0.17};
  prism(out, 0, 0, 0, 0.12, 0.13, 8, green);
  prism(out, 0, 0, 0.12, 3.1, 0.055, 8, green, FIXED, 0.05);
  md::signalHead(out, 0, 2.6, 0.1, {0.08, 0.09, 0.1}, false, 0.8);
  md::signalHead(out, 0.14, 1.55, 0.05, {0.08, 0.09, 0.1}, false, 0.35);
  box(out, 0, 3.12, 0, 0.07, 0.02, 0.07, green, FIXED);
}
// models.ts:1460 — A North American signal: mast arm over the carriageway (the factory body)
inline void trafficLightMastBuild(MeshBuilder& out, double reach) {
  const Rgb steel = {0.55, 0.57, 0.58};
  prism(out, 0, 0, 0, 0.25, 0.22, 8, steel);
  prism(out, 0, 0, 0.25, 6.2, 0.13, 8, steel, FIXED, 0.1);
  const double arm = jsMax(2, reach);
  box(out, -arm / 2, 5.9, 0, arm / 2, 0.07, 0.07, steel, FIXED);
  box(out, -0.7, 5.5, 0, 0.7, 0.03, 0.03, steel, FIXED);
  const Rgb yellow = {0.9, 0.72, 0.1};
  const std::vector<double> heads = arm > 5 ? std::vector<double>{arm * 0.55, arm * 0.95} : std::vector<double>{arm * 0.9};
  for (double hx : heads) {
    box(out, -hx, 5.72, 0, 0.02, 0.12, 0.02, steel, FIXED);
    md::signalHead(out, -hx, 5.12, 0.02, yellow, true, 1);
  }
  box(out, 0.22, 2.6, 0, 0.08, 0.2, 0.2, yellow, FIXED);
  box(out, 0.305, 2.6, 0, 0.005, 0.15, 0.15, {0.95, 0.5, 0.2}, EMIT);
}

// ---- Model objects (the TS functions as placeModel's memo keys: one stable object per function) ----
#define GEO_MODEL(NAME, BUILD) inline const Model NAME##M{#NAME, [](MeshBuilder& o) { BUILD(o); }, false, {}}
GEO_MODEL(trafficLight, trafficLight);
GEO_MODEL(boulevardBarrier, boulevardBarrier);
GEO_MODEL(bench, bench);
GEO_MODEL(metroTotem, metroTotem);
GEO_MODEL(boulevardNewsstand, boulevardNewsstand);
GEO_MODEL(boulevardKiosk, boulevardKiosk);
GEO_MODEL(kiosk, kiosk);
GEO_MODEL(guimardEntrance, guimardEntrance);
GEO_MODEL(guimardOpenEdicule, guimardOpenEdicule);
GEO_MODEL(boulevardEntrance, boulevardEntrance);
GEO_MODEL(nycSubwayEntrance, nycSubwayEntrance);
GEO_MODEL(ctaEntrance, ctaEntrance);
GEO_MODEL(genericEntrance, genericEntrance);
GEO_MODEL(drinkingTap, drinkingTap);
GEO_MODEL(morrisColumn, morrisColumn);
GEO_MODEL(trafficLightBoulevard, trafficLightBoulevard);
#undef GEO_MODEL
// LAMP_LIGHTS.set(lampPost, [{ at: [0, 4.3, 0.58] }]) ; LAMP_LIGHTS.set(wallLamp, [{ at: [0, -0.34, 0.9] }])   (models.ts:701)
inline const Model lampPostM{"lampPost", [](MeshBuilder& o) { lampPost(o); }, true, {ModelLight{{0, 4.3, 0.58}, std::nullopt, std::nullopt}}};
inline const Model wallLampM{"wallLamp", [](MeshBuilder& o) { wallLamp(o); }, true, {ModelLight{{0, -0.34, 0.9}, std::nullopt, std::nullopt}}};

/** a factory's Model kept by key so the same arguments give the SAME object (placeModel's memo is by identity: models.ts:1253 docksMemo/parkingMemo) */
inline std::map<std::string, std::unique_ptr<Model>>& memoModels() { static std::map<std::string, std::unique_ptr<Model>> memo; return memo; }
inline const Model& memoModel(const std::string& key, const std::function<Model()>& make) {
  auto& memo = memoModels();
  auto it = memo.find(key);
  if (it == memo.end()) it = memo.emplace(key, std::make_unique<Model>(make())).first;
  return *it->second;
}
/** port-only (memory, streaming): let go of the memoModel factories' models whose key starts with one of `prefixes` (velib stations, bike and moto
 *  parking: keyed by count and seed, so a long ride memoised a new one per station, ~60 MB over 4 km on paris-centre) with their built mesh.
 *  Call between tile builds only: within a build the same arguments still give the same Model (instancing groups by it); rebuilt on demand
 *  from the same arguments, the geometry is the same. Returns how many went. */
inline size_t forgetMemoModels(std::initializer_list<const char*> prefixes) {
  auto& memo = memoModels();
  size_t n = 0;
  for (auto it = memo.begin(); it != memo.end();) {
    bool hit = false;
    for (const char* p : prefixes) if (it->first.rfind(p, 0) == 0) { hit = true; break; }
    if (!hit) { ++it; continue; }
    auto mm = MODEL_MEMO.find(it->second.get());
    if (mm != MODEL_MEMO.end()) { AFFICHES.erase(&mm->second); MODEL_MEMO.erase(mm); }
    it = memo.erase(it); n++;
  }
  return n;
}
inline std::string rgbKey(const Rgb& c) { return jsNumberToString(c[0]) + "," + jsNumberToString(c[1]) + "," + jsNumberToString(c[2]); }
// models.ts:731
inline const Model& bollard(const Rgb& colour, double height) {
  return memoModel("bollard|" + rgbKey(colour) + "|" + jsNumberToString(height), [&] { return Model{"bollard", [colour, height](MeshBuilder& o) { bollardBuild(o, colour, height); }, false, {}}; });
}
// models.ts:1261
inline const Model& bikeDocks(const Rgb& colour) {
  return memoModel("docks|" + rgbKey(colour), [&] { return Model{"bikeDocks", [colour](MeshBuilder& o) { bikeDocksBuild(o, colour); }, false, {}}; });
}
// models.ts:1288 (not memoised in TS: a closure per call)
inline const Model& velibStation(double n, double seed) {
  return memoModel("velib|" + jsNumberToString(n) + "|" + jsNumberToString(seed), [&] { return Model{"velibStation", [n, seed](MeshBuilder& o) { velibStationBuild(o, n, seed); }, false, {}}; });
}
// models.ts:1314
inline const Model& bikeParking(double n, double seed) {
  const double v = (double)(toUint32(seed) % 8);
  return memoModel("parking|" + jsNumberToString(n) + "," + jsNumberToString(v), [&] {
    const double s = v * 2654435761.0;  // v * 0x9e3779b1
    return Model{"bikeParking", [n, s](MeshBuilder& o) { bikeParkingBuild(o, n, s); }, false, {}};
  });
}
// models.ts:1363
inline const Model& motoParking(double n, double seed) {
  return memoModel("moto|" + jsNumberToString(n) + "|" + jsNumberToString(seed), [&] { return Model{"motoParking", [n, seed](MeshBuilder& o) { motoParkingBuild(o, n, seed); }, false, {}}; });
}
// models.ts:1460
inline const Model& trafficLightMast(double reach) {
  return memoModel("mast|" + jsNumberToString(reach), [&] { return Model{"trafficLightMast", [reach](MeshBuilder& o) { trafficLightMastBuild(o, reach); }, false, {}}; });
}

}  // namespace geo
