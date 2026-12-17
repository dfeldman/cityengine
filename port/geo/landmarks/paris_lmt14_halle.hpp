// lmT14: paris/schools/halle-saint-pierre.ts (halleSaintPierre). `// halle-saint-pierre.ts:N` tags. Names in geo::lmt14.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {
namespace lmt14 {
namespace hsp_ts {
// halle-saint-pierre.ts:12
constexpr double EAVES_H = 9.0, ROOF_RIDGE_H = 11.2, LANTERN_H = 1.4, LANTERN_CAP_H = 0.6, LANTERN_W = 8.0, LANTERN_END_GAP = 1.5, LANTERN_BAY = 2.4;
constexpr double HIP_FRAC = 0.9, OVERHANG = 1.4, EAVES_DROP = 0.35, FASCIA_H = 0.3;
constexpr double MIN_EDGE = 3.6, BEND = 0.02, BAY = 4.0, PIL_W = 0.4, PIL_PROUD = 0.2, PIL_TOP = 0.45, PLINTH_H = 0.9, PLINTH_PROUD = 0.1, CORNICE_H = 0.5, CORNICE_PROUD = 0.25;
constexpr double WIN_W = 2.7, WIN_SILL = 1.5, WIN_CROWN = 8.0, WIN_MARGIN = 0.8, SURROUND = 0.3, SURROUND_PROUD = 0.08, GLASS_PROUD = 0.04, BAR_PROUD = 0.07, BAR_W = 0.045;
constexpr int VBARS = 6;
constexpr double HBAR_PITCH = 0.55;
constexpr int ARCH_SEGS = 10, ARCH_RADIALS = 5;
constexpr double MIN_WIN_PITCH = 1.8;
struct Edge { double sx, sz, ux, uz, nx, nz, len; };  // halle-saint-pierre.ts:56
using Pt2 = std::array<double, 2>;
}  // namespace hsp_ts

// halle-saint-pierre.ts:58
inline void halleSaintPierre(MeshBuilder& out, const Fit& fit) {
  using namespace hsp_ts;
  const Rgb brick = hex("#b8532f"), arch = hex("#9c3f27"), plinth = hex("#7d776c"), iron = hex("#2f4d3b");
  const Rgb glass = hex("#44525d"), zinc = hex("#4b4f54");
  const Ring ring = fit.ring && fit.ring->size() >= 3 ? simplifyRing(*fit.ring, MIN_EDGE, BEND) : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const int n = (int)ring.size();
  double cx = 0, cz = 0, xmin = INFINITY, xmax = -INFINITY, zmin = INFINITY, zmax = -INFINITY;  // halle-saint-pierre.ts:66
  for (const P2& p : ring) {
    cx += p.x / n; cz += p.z / n;
    xmin = jsMin(xmin, p.x); xmax = jsMax(xmax, p.x); zmin = jsMin(zmin, p.z); zmax = jsMax(zmax, p.z);
  }
  const double zc = (zmin + zmax) / 2;
  auto frameOf = [&](const P2& a, const P2& b) -> Edge {  // halle-saint-pierre.ts:73
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double len = jsOr1(jsHypot({dx, dz}));
    const double ux = dx / len, uz = dz / len;
    double nx = -uz, nz = ux;
    if (nx * ((a.x + b.x) / 2 - cx) + nz * ((a.z + b.z) / 2 - cz) < 0) { nx = -nx; nz = -nz; }
    return Edge{a.x, a.z, ux, uz, nx, nz, len};
  };
  std::vector<Edge> edges;  // halle-saint-pierre.ts:82
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    Edge e = frameOf(a, b);
    if (-e.uz * e.nx + e.ux * e.nz < 0) e = frameOf(b, a);
    edges.push_back(e);
  }
  auto P = [](const Edge& e, double t, double y, double o) -> V3 { return {e.sx + e.ux * t + e.nx * o, y, e.sz + e.uz * t + e.nz * o}; };  // :91
  auto flat = [&](const Edge& e, const std::array<Pt2, 4>& pts, double o, const Rgb& col) {  // :94
    double area = 0;
    for (int i = 0; i < 4; i++) { const Pt2 p = pts[i], q = pts[(i + 1) % 4]; area += p[0] * q[1] - q[0] * p[1]; }
    std::array<Pt2, 4> ps = pts;
    if (area < 0) std::reverse(ps.begin(), ps.end());
    out.quad({{P(e, ps[0][0], ps[0][1], o), P(e, ps[1][0], ps[1][1], o), P(e, ps[2][0], ps[2][1], o), P(e, ps[3][0], ps[3][1], o)}}, {e.nx, 0, e.nz}, UVQ, col, 0);
  };
  auto rect = [&](const Edge& e, double t0, double t1, double y0, double y1, double o, const Rgb& col) { flat(e, {{{t0, y0}, {t1, y0}, {t1, y1}, {t0, y1}}}, o, col); };  // :102
  auto fbox = [&](const Edge& e, double t0, double t1, double y0, double y1, double o1, const Rgb& col) {  // :104
    rect(e, t0, t1, y0, y1, o1, col);
    out.quad({{P(e, t1, y0, o1), P(e, t1, y0, 0), P(e, t1, y1, 0), P(e, t1, y1, o1)}}, {e.ux, 0, e.uz}, UVQ, shade(col, 0.85), 0);
    out.quad({{P(e, t0, y0, 0), P(e, t0, y0, o1), P(e, t0, y1, o1), P(e, t0, y1, 0)}}, {-e.ux, 0, -e.uz}, UVQ, shade(col, 0.85), 0);
    out.quad({{P(e, t0, y1, 0), P(e, t0, y1, o1), P(e, t1, y1, o1), P(e, t1, y1, 0)}}, {0, 1, 0}, UVQ, shade(col, 1.1), 0);
  };
  auto bar = [&](const Edge& e, double ta, double ya, double tb, double yb, double o) {  // :116
    const double dt = tb - ta, dy = yb - ya;
    const double l = jsOr1(jsHypot({dt, dy}));
    const double pt = -dy / l * BAR_W / 2, py = dt / l * BAR_W / 2;
    flat(e, {{{ta - pt, ya - py}, {tb - pt, yb - py}, {tb + pt, yb + py}, {ta + pt, ya + py}}}, o, iron);
  };
  for (const Edge& e : edges) {  // :124
    rect(e, 0, e.len, 0, EAVES_H, 0, brick);
    fbox(e, 0, e.len, 0, PLINTH_H, PLINTH_PROUD, plinth);
    fbox(e, 0, e.len, EAVES_H - CORNICE_H, EAVES_H, CORNICE_PROUD, iron);
    const double bays = jsMax(1, jsRound(e.len / BAY));
    const double pitch = e.len / bays;
    for (int i = 0; i <= (int)bays; i++) {
      const double t = i * pitch;
      fbox(e, jsMax(0, t - PIL_W / 2), jsMin(e.len, t + PIL_W / 2), PLINTH_H, EAVES_H - PIL_TOP, PIL_PROUD, iron);
    }
    if (pitch < MIN_WIN_PITCH) continue;
    const double w = jsMin(WIN_W, pitch - WIN_MARGIN);
    const double r = w / 2;
    const double spring = WIN_CROWN - r;
    for (int i = 0; i < (int)bays; i++) {
      const double t = (i + 0.5) * pitch;
      const double t0 = t - r, t1 = t + r;
      rect(e, t0 - SURROUND, t0, WIN_SILL - 0.15, spring, SURROUND_PROUD, arch);  // :141
      rect(e, t1, t1 + SURROUND, WIN_SILL - 0.15, spring, SURROUND_PROUD, arch);
      rect(e, t0 - SURROUND, t1 + SURROUND, WIN_SILL - 0.3, WIN_SILL - 0.15, SURROUND_PROUD, arch);
      rect(e, t0, t1, WIN_SILL, spring, GLASS_PROUD, glass);
      for (int k = 0; k < ARCH_SEGS; k++) {
        const double a0 = ((double)k / ARCH_SEGS) * M_PI, a1 = ((double)(k + 1) / ARCH_SEGS) * M_PI;
        auto q = [&](double a, double rad) -> Pt2 { return {t + jsCos(a) * rad, spring + jsSin(a) * rad}; };
        flat(e, {{{t, spring}, q(a0, r), q(a1, r), q(a1, r)}}, GLASS_PROUD, glass);
        flat(e, {{q(a1, r), q(a0, r), q(a0, r + SURROUND), q(a1, r + SURROUND)}}, SURROUND_PROUD, arch);
      }
      for (int k = 1; k < VBARS; k++) { const double tt = t0 + (w * k) / VBARS; bar(e, tt, WIN_SILL, tt, spring + std::sqrt(jsMax(0, r * r - (tt - t) * (tt - t))), BAR_PROUD); }  // :156
      for (double y = WIN_SILL + HBAR_PITCH; y < spring; y += HBAR_PITCH) bar(e, t0, y, t1, y, BAR_PROUD);
      bar(e, t0, spring, t1, spring, BAR_PROUD);
      for (int k = 1; k < ARCH_RADIALS; k++) {
        const double a = ((double)k / ARCH_RADIALS) * M_PI;
        bar(e, t, spring, t + jsCos(a) * r, spring + jsSin(a) * r, BAR_PROUD);
      }
      for (double f : {0.45, 0.75}) {
        for (int k = 0; k < ARCH_SEGS; k++) {
          const double a0 = ((double)k / ARCH_SEGS) * M_PI, a1 = ((double)(k + 1) / ARCH_SEGS) * M_PI;
          bar(e, t + jsCos(a0) * r * f, spring + jsSin(a0) * r * f, t + jsCos(a1) * r * f, spring + jsSin(a1) * r * f, BAR_PROUD);
        }
      }
    }
  }
  std::vector<P2> vn;  // :171
  for (int i = 0; i < n; i++) {
    const Edge& a = edges[(i - 1 + n) % n]; const Edge& b = edges[i];
    const double mx = a.nx + b.nx, mz = a.nz + b.nz;
    const double k = 1 + a.nx * b.nx + a.nz * b.nz;
    vn.push_back(P2{mx / jsOr1(k), mz / jsOr1(k)});
  }
  std::vector<P2> outer;
  for (int i = 0; i < n; i++) outer.push_back(P2{ring[i].x + vn[i].x * OVERHANG, ring[i].z + vn[i].z * OVERHANG});
  const double hip = HIP_FRAC * (zmax - zmin) / 2;
  const double rx0 = jsMin(xmin + hip, (xmin + xmax) / 2), rx1 = jsMax(xmax - hip, (xmin + xmax) / 2);
  auto ridgeOf = [&](const P2& p) -> V3 { return {jsMin(rx1, jsMax(rx0, p.x)), ROOF_RIDGE_H, zc}; };
  const double eavesY = EAVES_H - EAVES_DROP;
  auto upFacing = [&](const std::array<V3, 4>& pts, const Rgb& col, bool up) {  // :183
    const V3 u{pts[1][0] - pts[0][0], pts[1][1] - pts[0][1], pts[1][2] - pts[0][2]};
    const V3 v{pts[2][0] - pts[1][0], pts[2][1] - pts[1][1], pts[2][2] - pts[1][2]};
    double ny = u[2] * v[0] - u[0] * v[2];
    const double nxv = u[1] * v[2] - u[2] * v[1], nzv = u[0] * v[1] - u[1] * v[0];
    std::array<V3, 4> ps = pts;
    const bool same = (ny > 0) == up;
    if (!same) std::reverse(ps.begin(), ps.end());
    const double s = same ? 1 : -1;
    ny *= s;
    out.quad(ps, {nxv * s, ny, nzv * s}, UVQ, col, 0);
  };
  for (int i = 0; i < n; i++) {  // :194
    const int j = (i + 1) % n;
    const P2 a = outer[i], b = outer[j];
    upFacing({{{a.x, eavesY, a.z}, {b.x, eavesY, b.z}, ridgeOf(b), ridgeOf(a)}}, zinc, true);
    upFacing({{{ring[i].x, EAVES_H, ring[i].z}, {ring[j].x, EAVES_H, ring[j].z}, {b.x, eavesY, b.z}, {a.x, eavesY, a.z}}}, shade(zinc, 0.7), false);
    const Edge f = frameOf(a, b);
    const Edge fe = -f.uz * f.nx + f.ux * f.nz < 0 ? frameOf(b, a) : f;
    rect(fe, 0, fe.len, eavesY - FASCIA_H, eavesY, 0, shade(zinc, 0.85));
  }
  const double slope = (ROOF_RIDGE_H - EAVES_H) / jsMax(1, (zmax - zmin) / 2);  // :205
  const double lx0 = rx0 + LANTERN_END_GAP, lx1 = rx1 - LANTERN_END_GAP;
  if (lx1 - lx0 > 2) {
    const double lz0 = zc - LANTERN_W / 2, lz1 = zc + LANTERN_W / 2;
    const double base = ROOF_RIDGE_H - slope * LANTERN_W / 2 - 0.05;
    const double top = ROOF_RIDGE_H + LANTERN_H;
    const Rgb lglass = hex("#8fa9b4");
    block(out, lx0, lx1, lz0, lz1, base, base + 0.5, iron);
    const double nb = jsMax(1, jsRound((lx1 - lx0) / LANTERN_BAY));
    const double step = (lx1 - lx0) / nb;
    for (int i = 0; i < (int)nb; i++) {
      const double t = lx0 + step * (i + 0.5);
      pane(out, Face::mz, lz0, t, base + 0.5, step - 0.2, top - base - 0.5, lglass);
      pane(out, Face::pz, lz1, t, base + 0.5, step - 0.2, top - base - 0.5, lglass);
    }
    for (int i = 0; i <= (int)nb; i++) {
      const double t = lx0 + step * i;
      block(out, t - 0.06, t + 0.06, lz0 - 0.05, lz0 + 0.05, base, top, iron);
      block(out, t - 0.06, t + 0.06, lz1 - 0.05, lz1 + 0.05, base, top, iron);
    }
    pane(out, Face::mx, lx0, zc, base + 0.5, LANTERN_W - 0.4, top - base - 0.5, lglass);
    pane(out, Face::px, lx1, zc, base + 0.5, LANTERN_W - 0.4, top - base - 0.5, lglass);
    block(out, lx0 - 0.3, lx1 + 0.3, lz0 - 0.3, lz1 + 0.3, top, top + 0.12, iron);
    roof(out, lx0 - 0.3, lx1 + 0.3, lz0 - 0.3, lz1 + 0.3, top + 0.12, LANTERN_CAP_H, 0, LANTERN_W / 2 - 0.5, zinc);
  }
}

inline bool halleHas(const std::string& k) { return k == "halleSaintPierre"; }
inline bool halleBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "halleSaintPierre") halleSaintPierre(out, fit);
  else return false;
  return true;
}

}  // namespace lmt14
}  // namespace geo
