// lmT23: sf/mission-bay.ts ccaExpanded (:~709) and ccaMain (:~781). Line-by-line; `// mission-bay.ts:N`. Helpers (F, T, edgeFacing) from agent sfB7's sf_mission_bay_a.hpp.
// signText(...) is a documented no-op (a typeface through MeshBuilder.signs): omitted. Names in geo::lmt23_cca_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include "sf_mission_bay_a.hpp"
#include "../js_atrig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt23_cca_ts {
using sf_mission_bay_ts::F;
using sf_mission_bay_ts::T;
using sf_mission_bay_ts::edgeFacing;

// ccaExpanded
inline void ccaExpanded(MeshBuilder& out, const Fit& fit) {
  const double H = 17, BASE = 5.5;
  const Rgb CONC{0.7, 0.69, 0.66}, WOOD{0.68, 0.5, 0.33}, STEEL{0.13, 0.13, 0.14};
  const double hx = fit.hx, hz = fit.hz;
  const double PX = -hx + 7, PZ = hz - 18;
  const Ring pav{{PX, PZ}, {hx, PZ}, {hx, hz}, {PX, hz}};
  const Ring low{{-hx, -hz}, {hx, -hz}, {hx, PZ}, {PX, PZ}, {PX, hz}, {-hx, hz}};
  TowerFace lowFace; lowFace.kind = FaceKind::punched; lowFace.wall = CONC; lowFace.glass = Rgb{0.22, 0.27, 0.27}; lowFace.pitch = 7; lowFace.solid = 0.6; lowFace.floor = BASE; lowFace.material = "concrete";
  {
    Fit f2 = fit; f2.ring = low; f2.height = BASE;
    TowerSpec s; s.height = BASE;
    Tier t; t.to = BASE; t.face = lowFace; s.tiers = {t};
    s.roof = Rgb{0.42, 0.5, 0.33};
    Crown cr; cr.kind = "parapet"; cr.height = 1.1; cr.colour = CONC; cr.material = "concrete"; s.crown = cr;
    tower(out, f2, s);
  }
  {
    Fit f2 = fit; f2.ring = pav; f2.hx = (hx - PX) / 2; f2.hz = 9; f2.height = H;
    TowerSpec s; s.height = H;
    BaseSpec b; b.height = BASE; b.face = lowFace; s.base = b;
    Tier t; t.to = H; t.face.kind = FaceKind::blank; t.face.wall = WOOD; t.face.material = "clapboard"; s.tiers = {t};
    s.roof = Rgb{0.5, 0.5, 0.5};
    Crown cr; cr.kind = "parapet"; cr.height = 0.5; cr.colour = WOOD; cr.material = "clapboard"; s.crown = cr;
    tower(out, f2, s);
  }
  const Rgb GREEN{0.36, 0.48, 0.27};
  for (double x = -hx + 4; x < hx - 6; x += 9) {
    for (double z = -hz + 4; z < PZ - 4; z += 10) {
      box(out, x + 2, BASE + 0.35, z + 2.5, 3, 0.35, 2.5, GREEN, 0);
      if (std::fmod(jsRound(x) + jsRound(z), 3) == 0) prism(out, x + 2, z + 2.5, BASE + 0.7, BASE + 4, 1.4, 6, Rgb{0.3, 0.42, 0.25}, 0, 0.2);
    }
  }
  const Ring& ring = pav;
  const double metal = surfaceTag("metal"), glass = surfaceTag("glass");
  const double FL = (H - BASE) / 3;
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (e.L < 10) continue;
    const auto P = [&](double u, double y, double o) -> V3 { return {e.mid.x + e.tx * u + e.nx * o, y, e.mid.z + e.tz * u + e.nz * o}; };
    const int n = (int)jsMax(2, jsRound(e.L / 6.5));
    const double b = e.L / n;
    for (int f = 0; f < 3; f++) {
      const double y0 = BASE + f * FL, y1 = y0 + FL;
      boxAlong(out, P(0, 0, 0.45)[0], y0 + 0.2, P(0, 0, 0.45)[2], e.L / 2 + 0.3, 0.2, 0.2, e.heading, STEEL, metal);
      for (int k = 0; k < n; k++) {
        const double u0 = -e.L / 2 + k * b;
        const double mid = f % 2 == 0 ? y0 : y1, ends = f % 2 == 0 ? y1 : y0;
        strut(out, P(u0, ends, 0.45), P(u0 + b / 2, mid, 0.45), 0.25, 0.25, STEEL, metal);
        strut(out, P(u0 + b / 2, mid, 0.45), P(u0 + b, ends, 0.45), 0.25, 0.25, STEEL, metal);
        const double wy = f % 2 == 0 ? y0 + FL * 0.62 : y0 + FL * 0.38;
        boxAlong(out, P(u0 + b / 2, 0, 0.06)[0], wy, P(u0 + b / 2, 0, 0.06)[2], b * 0.2, FL * 0.22, 0.04, e.heading, Rgb{0.3, 0.38, 0.42}, glass);
      }
    }
    const V3 top = P(0, 0, 0.45);
    boxAlong(out, top[0], H - 0.2, top[2], e.L / 2 + 0.3, 0.2, 0.2, e.heading, STEEL, metal);
  }
  {  // mission-bay.ts:757 the name cut into the concrete at the street end
    const auto fw = sf_mission_bay_ts::frontWall(fit);
    const EdgeAt at = edgeAt(ring, edgeFacing(ring, 0));
    const double sx = at.mid.x + at.tx * (fw.L / 2 - 8) + at.nx * 0.05, sz = at.mid.z + at.tz * (fw.L / 2 - 8) + at.nz * 0.05;
    signText(out, "CALIFORNIA COLLEGE OF THE ARTS", sx, 3.2, sz, 0.4, Rgb{0.35, 0.34, 0.32}, at.heading);
  }
}

// ccaMain
struct Wall {
  MeshBuilder* out;
  P2 a, b;
  double L, tx, tz, nx, nz, heading;
  void at(double u, double y, double o, double w, double h, double d, const Rgb& c, double tag) const {
    boxAlong(*out, a.x + tx * u + nx * o, y, a.z + tz * u + nz * o, w / 2, h / 2, d / 2, heading, c, tag);
  }
};
inline Wall wallOf(MeshBuilder& out, const P2& a, const P2& b) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx;
  const double heading = jsAtan2(tz, -tx);
  return Wall{&out, a, b, L, tx, tz, nx, nz, heading};
}

inline void ccaMain(MeshBuilder& out, const Fit& fit) {
  const double H = 8.5, BASE = 1.6, RISE = 1.8;
  const Rgb RED{0.8, 0.27, 0.16}, PANE{0.82, 0.87, 0.9}, CONC{0.58, 0.58, 0.56};
  const Rgb CREAM{0.87, 0.85, 0.79}, WHITE{0.95, 0.95, 0.93}, ROOFC{0.58, 0.58, 0.57};
  const double metal = surfaceTag("metal"), glass = surfaceTag("glass");
  const Ring ring = towerRing(fit);
  // side: 0 eighth, 1 ne, 2 nw, 3 se
  const auto sideOf = [&](int i) -> int {
    const EdgeAt e = edgeAt(ring, i);
    return std::fabs(e.nz) >= std::fabs(e.nx) ? (e.nz > 0 ? 0 : 1) : (e.nx > 0 ? 2 : 3);
  };
  const auto edges = [&](int s) -> std::vector<int> {
    std::vector<int> r;
    for (int i = 0; i < (int)ring.size(); i++) if (sideOf(i) == s) r.push_back(i);
    return r;
  };
  TowerFace glazed; glazed.kind = FaceKind::curtain; glazed.wall = RED; glazed.glass = PANE; glazed.pitch = 1.5; glazed.floor = (H - BASE) / 3; glazed.material = "glass";
  TowerFace stucco; stucco.kind = FaceKind::blank; stucco.wall = CREAM; stucco.material = "stucco";
  {
    Fit f2 = fit; f2.height = H;
    TowerSpec s; s.height = H;
    Tier t0; t0.to = BASE; t0.face.kind = FaceKind::blank; t0.face.wall = CONC; t0.face.material = "concrete"; t0.faceOverrides = {FaceOverride{edges(3), stucco}};
    Tier t1; t1.to = H; t1.face = glazed; t1.faceOverrides = {FaceOverride{edges(3), stucco}};
    s.tiers = {t0, t1};
    s.roof = ROOFC;
    Crown cr; cr.kind = "flat"; s.crown = cr;
    tower(out, f2, s);
  }
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const double xm = (x0 + x1) / 2, hw = (x1 - x0) / 2;
  const auto roofY = [&](double x) -> double { return H + RISE * jsMax(0, 1 - std::fabs(x - xm) / hw); };

  const auto sash = [&](const Wall& w, double u0, double u1) {
    const int n = (int)jsMax(1, jsRound((u1 - u0) / 3));
    for (int k = 0; k <= n; k++) w.at(u0 + ((u1 - u0) * k) / n, (BASE + H) / 2, 0.06, 0.24, H - BASE, 0.14, RED, metal);
    w.at((u0 + u1) / 2, BASE + 0.08, 0.07, u1 - u0, 0.16, 0.16, RED, metal);
    w.at((u0 + u1) / 2, H - 0.1, 0.07, u1 - u0, 0.2, 0.16, RED, metal);
  };
  const auto twoRows = [&](const Wall& w, double u0, double u1, bool overlay) {
    if (overlay) w.at((u0 + u1) / 2, H / 2, 0.05, u1 - u0, H, 0.06, CREAM, surfaceTag("stucco"));
    const double rows[2][2] = {{2.3, 4.3}, {5.3, 7.5}};
    for (const auto& r : rows) {
      const double ya = r[0], yb = r[1];
      const int n = (int)jsMax(1, jsRound((u1 - u0 - 2) / 2.6));
      const double s = (u1 - u0 - 2) / n;
      w.at((u0 + u1) / 2, (ya + yb) / 2, 0.1, u1 - u0 - 2, yb - ya, 0.04, PANE, glass);
      w.at((u0 + u1) / 2, ya - 0.06, 0.13, u1 - u0 - 1.8, 0.14, 0.08, RED, metal);
      w.at((u0 + u1) / 2, yb + 0.06, 0.13, u1 - u0 - 1.8, 0.14, 0.08, RED, metal);
      for (int k = 0; k <= n; k++) w.at(u0 + 1 + k * s, (ya + yb) / 2, 0.13, k % 2 ? 0.08 : 0.16, yb - ya, 0.08, RED, metal);
    }
  };

  for (const int i : edges(2)) { const EdgeAt e = edgeAt(ring, i); if (e.L > 4) sash(wallOf(out, e.a, e.b), 0, e.L); }
  for (const int i : edges(3)) { const EdgeAt e = edgeAt(ring, i); if (e.L > 6) twoRows(wallOf(out, e.a, e.b), 0, e.L, false); }
  double zF = z1 - 1;
  for (const int i : edges(0)) zF = jsMax(zF, (ring[i].z + ring[(i + 1) % ring.size()].z) / 2);
  // Math.max(...list, z1 - 1): every term enters the fold; order is irrelevant to a max
  double zB = z0 + 1;
  for (const int i : edges(1)) zB = jsMin(zB, (ring[i].z + ring[(i + 1) % ring.size()].z) / 2);
  const Wall front = wallOf(out, P2{x1, zF}, P2{x0, zF});
  const Wall back = wallOf(out, P2{x0, zB}, P2{x1, zB});
  const double SOLID = 0.38;
  sash(front, 0, front.L * (1 - SOLID));
  twoRows(front, front.L * (1 - SOLID), front.L, true);
  twoRows(back, 0, back.L * SOLID, true);
  sash(back, back.L * SOLID, back.L);

  roof(out, x0, x1, z0, z1, H, RISE, hw, 0, ROOFC);
  for (const double x : {x0, x1}) box(out, x, H + 0.25, (z0 + z1) / 2, 0.12, 0.35, (z1 - z0) / 2 + 0.1, WHITE, metal);
  const double zs[2][2] = {{z1 + 0.08, 1}, {z0 - 0.08, -1}};
  for (const auto& zsd : zs) {
    const double z = zsd[0], s = zsd[1];
    strut(out, {x0 - 0.1, H + 0.25, z}, {xm, H + RISE + 0.25, z}, 0.7, 0.24, WHITE, metal);
    strut(out, {xm, H + RISE + 0.25, z}, {x1 + 0.1, H + RISE * 0 + 0.25, z}, 0.7, 0.24, WHITE, metal);
    const double glassFrom = x0 + (x1 - x0) * SOLID;
    const auto tri = [&](double xa, double xb, const Rgb& c, double tag) {
      const double ya = roofY(xa), yb = roofY(xb);
      const V3 q[4] = {{xa, H, z}, {xb, H, z}, {xb, yb, z}, {xa, ya, z}};
      out.quad(s > 0 ? std::array<V3, 4>{q[0], q[1], q[2], q[3]} : std::array<V3, 4>{q[1], q[0], q[3], q[2]}, {0, 0, s}, UVQ, c, tag);
    };
    tri(x0, glassFrom, CREAM, surfaceTag("stucco"));
    tri(glassFrom, xm, PANE, glass);
    tri(xm, x1, PANE, glass);
    for (double x = glassFrom + 1.5; x < x1 - 0.5; x += 1.5) {
      const double top = roofY(x);
      if (top - H > 0.3) box(out, x, (H + top) / 2, z + s * 0.04, 0.06, (top - H) / 2, 0.04, RED, metal);
    }
  }

  const auto inside = [&](double x, double z) -> bool {
    bool c = false;
    for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
      const P2 a = ring[i], b = ring[j];
      if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) c = !c;
    }
    return c;
  };
  const Rgb PV{0.12, 0.15, 0.24};
  for (double xr = x0 + 5; xr < x1 - 5; xr += 3.4) {
    if (std::fabs(xr - xm) < 3) continue;
    const double yb = roofY(xr) + 0.15;
    for (double za = z0 + 6; za < z1 - 10; za += 27) {
      const double zb = jsMin(za + 19, z1 - 6);
      if (!inside(xr - 2, za) || !inside(xr + 2, zb)) continue;
      out.quad({V3{xr - 0.8, yb, zb}, V3{xr - 0.8, yb, za}, V3{xr + 0.8, yb + 0.75, za}, V3{xr + 0.8, yb + 0.75, zb}}, {-0.42, 0.9, 0}, UVQ, PV, metal);
      for (const double z : {za, zb}) {
        const double d = z == za ? -1 : 1;
        const V3 t[4] = {{xr - 0.8, yb, z}, {xr + 0.8, yb, z}, {xr + 0.8, yb + 0.75, z}, {xr + 0.8, yb + 0.75, z}};
        out.quad(d > 0 ? std::array<V3, 4>{t[0], t[1], t[2], t[3]} : std::array<V3, 4>{t[1], t[0], t[3], t[2]}, {0, 0, d}, UVQ, Rgb{0.55, 0.55, 0.55}, metal);
      }
      box(out, xr - 0.8, yb + 0.04, (za + zb) / 2, 0.05, 0.05, (zb - za) / 2, RED, metal);
    }
  }
  for (int k = 0; k < 5; k++) {
    const double z = z0 + 12 + ((z1 - z0 - 24) * k) / 4;
    if (inside(xm, z)) box(out, xm + (k % 2 ? 3 : -3), roofY(xm + 3) + 0.7, z, 1.4, 0.7, 2.2, Rgb{0.7, 0.7, 0.68}, metal);
  }

  const double ue = front.L * 0.32;
  front.at(ue, 1.7, 0.12, 12, 3.4, 0.05, Rgb{0.3, 0.36, 0.4}, glass);
  for (int k = -3; k <= 3; k++) front.at(ue + k * 2, 1.7, 0.16, 0.12, 3.4, 0.06, Rgb{0.25, 0.25, 0.27}, metal);
  front.at(ue, 3.75, 1.3, 15, 0.4, 2.6, Rgb{0.7, 0.71, 0.72}, metal);
  {  // mission-bay.ts:913
    const auto p = [&](double o) -> P2 { return {front.a.x + front.tx * ue + front.nx * o, front.a.z + front.tz * ue + front.nz * o}; };
    const P2 s1 = p(2.62);
    signText(out, "MONTGOMERY CAMPUS", s1.x, 3.75, s1.z, 0.26, Rgb{0.95, 0.95, 0.93}, front.heading);
    const P2 t1 = p(2.2);
    signText(out, "CALIFORNIA COLLEGE OF THE ARTS", t1.x, 4.3, t1.z, 0.55, Rgb{0.93, 0.93, 0.92}, front.heading);
  }
  {  // the NE end: "cca" in teal on the glass, and the name across its top
    const auto p = [&](double u, double o) -> P2 { return {back.a.x + back.tx * u + back.nx * o, back.a.z + back.tz * u + back.nz * o}; };
    const P2 c1 = p(back.L * 0.58, 0.12);
    signText(out, "cca", c1.x, 4.2, c1.z, 3.6, Rgb{0.22, 0.66, 0.66}, back.heading);
    const P2 n1 = p(back.L * 0.78, 0.12);
    signText(out, "California College of the Arts", n1.x, 7.1, n1.z, 0.8, Rgb{0.95, 0.95, 0.93}, back.heading);
  }
  const auto g = [&](double u, double o) -> double {
    return fit.groundAt ? fit.groundAt(front.a.x + front.tx * u + front.nx * o, front.a.z + front.tz * u + front.nz * o) : 0.0;
  };
  const Rgb STEELG{0.5, 0.5, 0.52};
  for (int k = 0; k < 6; k++) {
    const double u = ue - 9.5 - k * 1.1, y = g(u, 1.6);
    const auto P = [&](double du, double h) -> V3 { return {front.a.x + front.tx * (u + du) + front.nx * 1.6, y + h, front.a.z + front.tz * (u + du) + front.nz * 1.6}; };
    strut(out, P(-0.35, 0), P(-0.35, 0.85), 0.06, 0.06, STEELG, metal);
    strut(out, P(0.35, 0), P(0.35, 0.85), 0.06, 0.06, STEELG, metal);
    strut(out, P(-0.35, 0.85), P(0.35, 0.85), 0.06, 0.06, STEELG, metal);
  }
  const double ud = front.L * 0.72;
  front.at(ud, g(ud, 2.2) + 1.1, 2.2, 0.5, 2.2, 0.35, Rgb{0.16, 0.38, 0.62}, metal);
  for (int k = 1; k <= 9; k++) front.at(ud + k * 0.9, g(ud + k * 0.9, 2.2) + 0.5, 2.2, 0.16, 1.0, 0.22, Rgb{0.82, 0.83, 0.84}, metal);
}

}  // namespace lmt23_cca_ts
}  // namespace geo
