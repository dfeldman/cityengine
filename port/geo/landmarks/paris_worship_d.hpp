// landmarks/paris/worship.ts — synagogueBelleville (:817). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_helpers.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:808-826 constants
constexpr double SB_WALL_H = 8.4, SB_PARAPET = 0.7, SB_TOP_H = 11.3, SB_TOP_W = 6.0, SB_TOP_D = 5.0, SB_TOP_AT = 0.28, SB_DOOR_AT = 3.4,
                 SB_DOOR_W = 1.2, SB_DOOR_H = 2.5, SB_SHUTTER_W = 3.0, SB_WIN_W = 1.25, SB_WIN_H = 1.45, SB_WIN_PITCH = 2.35,
                 SB_TABLET_W = 1.9, SB_TABLET_H = 1.4;
constexpr double SB_WIN_Y[2] = {3.0, 6.1};
}  // namespace worship_more_ts

// worship.ts:817 synagogueBelleville
inline void synagogueBelleville(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb wall = hex("#b9aa8a"), ochre = hex("#d2b46f"), cornice = hex("#8e8470"), dark = hex("#2b2620"), door = hex("#6b3f22"),
            shutter = hex("#6e6f6c"), stone = hex("#a8a79f"), bars = hex("#3b3a38"), roofc = hex("#6e6a63");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal"), CON = surfaceTag("concrete");
  using V = V3;
  const Ring ring0 = fit.ring ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};  // worship.ts:822
  double area = 0;
  for (size_t i = 0; i < ring0.size(); i++) { const P2& p = ring0[i]; const P2& q = ring0[(i + 1) % ring0.size()]; area += p.x * q.z - q.x * p.z; }
  const Ring ring = area < 0 ? Ring(ring0.rbegin(), ring0.rend()) : ring0;
  const int n = (int)ring.size();
  auto quad = [&](const std::array<V, 4>& p, const V& o, const Rgb& col, double tag) {  // worship.ts:828
    const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
    const double vx = p[2][0] - p[0][0], vy = p[2][1] - p[0][1], vz = p[2][2] - p[0][2];
    const V c = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
    const std::array<V, 4> pts = c[0] * o[0] + c[1] * o[1] + c[2] * o[2] > 0 ? std::array<V, 4>{p[3], p[2], p[1], p[0]} : p;
    out.quad(pts, o, UVQ, col, tag);
  };
  for (int i = 0; i < n; i++) {  // worship.ts:837
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L};
    quad({{{p.x, 0, p.z}, {q.x, 0, q.z}, {q.x, SB_WALL_H, q.z}, {p.x, SB_WALL_H, p.z}}}, o, wall, STU);
    const double k = 0.12;
    quad({{{p.x + o[0] * k, SB_WALL_H - 0.3, p.z + o[2] * k}, {q.x + o[0] * k, SB_WALL_H - 0.3, q.z + o[2] * k}, {q.x + o[0] * k, SB_WALL_H + 0.1, q.z + o[2] * k}, {p.x + o[0] * k, SB_WALL_H + 0.1, p.z + o[2] * k}}}, o, cornice, STU);
    quad({{{p.x, SB_WALL_H, p.z}, {q.x, SB_WALL_H, q.z}, {q.x, SB_WALL_H + SB_PARAPET, q.z}, {p.x, SB_WALL_H + SB_PARAPET, p.z}}}, o, shade(wall, 0.92), STU);
  }
  capPolygon(out, ring, SB_WALL_H + SB_PARAPET, roofc, MET);  // worship.ts:847
  int bi = 0; double bl = 0;  // worship.ts:849
  for (int i = 0; i < n; i++) { const P2& p = ring[i]; const P2& q = ring[(i + 1) % n]; const double L = jsHypot({q.x - p.x, q.z - p.z}); if (L > bl) { bl = L; bi = i; } }
  P2 a = ring[bi], b = ring[(bi + 1) % n];
  const double nextL = jsHypot({ring[(bi + 2) % n].x - b.x, ring[(bi + 2) % n].z - b.z});
  const double prevL = jsHypot({a.x - ring[(bi + n - 1) % n].x, a.z - ring[(bi + n - 1) % n].z});
  if (prevL < nextL) { const P2 t = a; a = b; b = t; }
  const double L = jsHypot({b.x - a.x, b.z - a.z}), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;  // worship.ts:855
  double cx = 0, cz = 0;
  for (const P2& r : ring) { cx += r.x / n; cz += r.z / n; }
  double nx = -uz, nz = ux;
  if ((a.x - cx) * nx + (a.z - cz) * nz < 0) { nx = -nx; nz = -nz; }
  auto P = [&](double s, double y, double d) -> V { return {a.x + ux * s + nx * d, y, a.z + uz * s + nz * d}; };  // worship.ts:861
  const V O = {nx, 0, nz};
  auto F = [&](double s0, double s1, double y0, double y1, double d, const Rgb& col, double tag) {
    quad({P(s0, y0, d), P(s1, y0, d), P(s1, y1, d), P(s0, y1, d)}, O, col, tag);
  };
  const double sd = SB_DOOR_AT;  // worship.ts:866
  F(sd - SB_DOOR_W / 2, sd + SB_DOOR_W / 2, 0, SB_DOOR_H, 0.06, door, 0);
  const double ss = sd + SB_DOOR_W / 2 + 0.5;
  F(ss, ss + SB_SHUTTER_W, 0, SB_DOOR_H - 0.1, 0.06, shutter, MET);
  for (int j = 0; j < 8; j++) F(ss, ss + SB_SHUTTER_W, 0.2 + j * 0.28, 0.24 + j * 0.28, 0.08, shade(shutter, 0.8), MET);
  const double c0 = sd - SB_DOOR_W / 2 - 0.3, c1 = ss + SB_SHUTTER_W + 0.3;
  F(c0, c1, SB_DOOR_H, SB_DOOR_H + 0.18, 0.5, dark, MET);
  quad({P(c0, SB_DOOR_H + 0.18, 0), P(c1, SB_DOOR_H + 0.18, 0), P(c1, SB_DOOR_H + 0.18, 0.5), P(c0, SB_DOOR_H + 0.18, 0.5)}, {0, 1, 0}, dark, MET);
  for (const double t : {-1.0, 1.0}) F(sd + t * (SB_TABLET_W * 0.26) - SB_TABLET_W * 0.22, sd + t * (SB_TABLET_W * 0.26) + SB_TABLET_W * 0.22, SB_WALL_H - 0.2 - SB_TABLET_H, SB_WALL_H - 0.2, 0.07, stone, CON);  // worship.ts:875
  for (double s = c1 + 1.2; s + SB_WIN_W < L - 0.6; s += SB_WIN_PITCH) for (const double y : SB_WIN_Y) {  // worship.ts:877
    F(s, s + SB_WIN_W, y, y + SB_WIN_H, 0.05, dark, 0);
    for (int k = 1; k < 4; k++) F(s + (SB_WIN_W * k) / 4 - 0.025, s + (SB_WIN_W * k) / 4 + 0.025, y, y + SB_WIN_H, 0.07, bars, MET);
    F(s - 0.1, s + SB_WIN_W + 0.1, y - 0.12, y, 0.1, cornice, CON);
  }
  {  // worship.ts:884
    const double s0 = L * SB_TOP_AT - SB_TOP_W / 2, s1 = s0 + SB_TOP_W, d0 = -1.0 - SB_TOP_D, d1 = -1.0;
    const double base = SB_WALL_H + SB_PARAPET, ch = 0.9;
    const double pts[8][2] = {{s0 + ch, d1}, {s1 - ch, d1}, {s1, d1 - ch}, {s1, d0 + ch}, {s1 - ch, d0}, {s0 + ch, d0}, {s0, d0 + ch}, {s0, d1 - ch}};
    Ring poly;
    for (const auto& sd2 : pts) { const V v = P(sd2[0], 0, sd2[1]); poly.push_back({v[0], v[2]}); }
    for (size_t i = 0; i < poly.size(); i++) {
      const P2& p = poly[i]; const P2& q = poly[(i + 1) % poly.size()];
      const double l = jsHypot({q.x - p.x, q.z - p.z});
      const V outward = {-(q.z - p.z) / l, 0, (q.x - p.x) / l};  // worship.ts:892
      quad({{{p.x, base, p.z}, {q.x, base, q.z}, {q.x, SB_TOP_H, q.z}, {p.x, SB_TOP_H, p.z}}}, outward, ochre, STU);
      if (i % 2 == 0) {  // worship.ts:895
        const double mx = (p.x + q.x) / 2, mz = (p.z + q.z) / 2, w = l * 0.72;
        const double ex = (q.x - p.x) / l, ez = (q.z - p.z) / l;
        quad({{{mx - ex * w / 2 + outward[0] * 0.05, base + 0.7, mz - ez * w / 2 + outward[2] * 0.05}, {mx + ex * w / 2 + outward[0] * 0.05, base + 0.7, mz + ez * w / 2 + outward[2] * 0.05},
               {mx + ex * w / 2 + outward[0] * 0.05, SB_TOP_H - 0.5, mz + ez * w / 2 + outward[2] * 0.05}, {mx - ex * w / 2 + outward[0] * 0.05, SB_TOP_H - 0.5, mz - ez * w / 2 + outward[2] * 0.05}}}, outward, dark, 0);
      }
    }
    capPolygon(out, poly, SB_TOP_H, roofc, MET);
  }
}

}  // namespace geo
