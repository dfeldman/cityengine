// landmarks/paris/vincennes/hippodrome.ts + floral.ts — the Hippodrome de Paris-Vincennes grandstand, the Parc Floral pavilions and the Espace Delta.
// Complete line-by-line port; `// hippodrome.ts:N` / `// floral.ts:N` tags. Names live in geo::vincennes_hf_ts. quadN is bowl_ts::quadN.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_venues_bowl.hpp"

namespace geo {
namespace vincennes_hf_ts {

using bowl_ts::quadN;

// hippodrome.ts:13-14
inline const Rgb CONC = hex("#9e9a92"), STEP = hex("#8e8a83"), GLASS{0.26, 0.33, 0.37}, ROOF = hex("#ecebe6");
inline const Rgb BLUE = hex("#2f6fb0"), BACK = hex("#a9a59c");
// hippodrome.ts:19-21
constexpr double H_INSET = 6, H_STEP_D = 16, H_STEP_R = 5, H_BODY_Y = 20, H_ROOF_Y = 26, H_ROOF_T = 1.2;
constexpr int H_STEPS = 10;
constexpr double H_ROOF_OVER = -2, H_BOX_W = 6, H_BOX_H = 2.2, H_BOX_D = 3, H_BOX_GAP = 22, H_GLASS_TILT = 3;

using ZY = std::array<double, 2>;

// hippodrome.ts:25
inline void hippodromeVincennes(MeshBuilder& out, const Fit& fit) {
  const double x0 = -fit.hx + H_INSET, x1 = fit.hx - H_INSET, zf = -fit.hz, zb = fit.hz, zg = zf + H_STEP_D;
  auto side = [&](const std::vector<ZY>& pts, const Rgb& c) {
    for (const auto& xs : {std::array<double, 2>{x0, -1}, std::array<double, 2>{x1, 1}}) {
      const double x = xs[0], s = xs[1];
      for (size_t i = 1; i + 1 < pts.size(); i++) {
        const V3 q0{x, pts[0][1], pts[0][0]}, q1{x, pts[i][1], pts[i][0]}, q2{x, pts[i + 1][1], pts[i + 1][0]};
        quadN(out, {{q0, q1, q2, q2}}, {s, 0, 0}, c);
      }
    }
  };
  auto strip = [&](const ZY& a, const ZY& b, const V3& want, const Rgb& c) {
    quadN(out, {{{x0, a[1], a[0]}, {x1, a[1], a[0]}, {x1, b[1], b[0]}, {x0, b[1], b[0]}}}, want, c);
  };
  for (int i = 0; i < H_STEPS; i++) {
    const double za = zf + H_STEP_D * i / H_STEPS, zn = zf + H_STEP_D * (i + 1) / H_STEPS;
    const double ya = H_STEP_R * i / H_STEPS, yn = H_STEP_R * (i + 1) / H_STEPS;
    strip({za, ya}, {za, yn}, {0, 0, -1}, STEP);
    strip({za, yn}, {zn, yn}, {0, 1, 0}, i % 2 ? STEP : CONC);
  }
  side({{zf, 0}, {zg, 0}, {zg, H_STEP_R}, {zf + H_STEP_D / H_STEPS, H_STEP_R}}, CONC);
  const ZY gTop{zg - H_GLASS_TILT, H_BODY_Y};
  strip({zg, H_STEP_R}, gTop, {0, 0.2, -1}, GLASS);
  strip(gTop, {gTop[0], H_ROOF_Y}, {0, 0, -1}, CONC);
  strip({zb, H_ROOF_Y}, {zb, 0}, {0, 0, 1}, BACK);
  side({{zg, 0}, {zb, 0}, {zb, H_ROOF_Y}, {gTop[0], H_ROOF_Y}, gTop, {zg, H_STEP_R}}, CONC);
  const double zr = zf + H_ROOF_OVER, yt = H_ROOF_Y + H_ROOF_T;
  strip({zr, yt}, {zb, yt}, {0, 1, 0}, ROOF);
  strip({zr, H_ROOF_Y}, {zr, yt}, {0, 0, -1}, ROOF);
  strip({zb, H_ROOF_Y}, {zr, H_ROOF_Y}, {0, -1, 0}, ROOF);
  side({{zr, H_ROOF_Y}, {zb, H_ROOF_Y}, {zb, yt}, {zr, yt}}, ROOF);
  const double zbx = zr + 2;
  const int n = (int)jsMax(1, std::floor((x1 - x0) / H_BOX_GAP));
  for (int k = 0; k < n; k++) {
    const double cx = x0 + (x1 - x0) * (k + 0.5) / n, a = cx - H_BOX_W / 2, b = cx + H_BOX_W / 2;
    const double y0 = H_ROOF_Y - H_BOX_H, y1 = H_ROOF_Y, z0 = zbx, z1 = zbx + H_BOX_D;
    quadN(out, {{{a, y0, z0}, {b, y0, z0}, {b, y1, z0}, {a, y1, z0}}}, {0, 0, -1}, BLUE);
    quadN(out, {{{a, y0, z1}, {b, y0, z1}, {b, y0, z0}, {a, y0, z0}}}, {0, -1, 0}, BLUE);
    quadN(out, {{{a, y0, z0}, {a, y0, z1}, {a, y1, z1}, {a, y1, z0}}}, {-1, 0, 0}, BLUE);
    quadN(out, {{{b, y0, z1}, {b, y0, z0}, {b, y1, z0}, {b, y1, z1}}}, {1, 0, 0}, BLUE);
  }
}

// floral.ts:19-20
inline const Rgb TILE = hex("#5a4038"), TILE_U = hex("#6e5448"), POST = hex("#3c3430"), FLOOR = hex("#a8a296"),
  CANVAS = hex("#ece6d8"), CANVAS_U = hex("#c8c2b4"), MAST = hex("#9aa0a4"), STONE = hex("#b4aa98");

// floral.ts:22-26
inline P2 centre(const Ring& r) {
  double sx = 0, sz = 0;
  for (const P2& p : r) sx += p.x;
  for (const P2& p : r) sz += p.z;
  return {sx / r.size(), sz / r.size()};
}
inline P2 toward(const P2& p, const P2& c, double f) { return {c.x + (p.x - c.x) * f, c.z + (p.z - c.z) * f}; }
inline Ring ringOf(const Fit& fit) {
  if (fit.ring && fit.ring->size() >= 3) return *fit.ring;
  return {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
}

// floral.ts:29
constexpr double PV_EAVE = 2.7, PV_APEX = 6.2, PV_INSET = 0.8, PV_POST_R = 0.14, PV_FLOOR = 0.25, PV_FASCIA = 0.3;

// floral.ts:31
inline void pavillonFloral(MeshBuilder& out, const Fit& fit) {
  const double y = 0;
  const Ring ring = ringOf(fit);
  const P2 c = centre(ring);
  const size_t n = ring.size();
  Ring floor;
  for (const P2& p : ring) floor.push_back(toward(p, c, PV_INSET));
  for (size_t i = 0; i < n; i++) {
    const P2& a = floor[i]; const P2& b = floor[(i + 1) % n];
    quadN(out, {{{c.x, y + PV_FLOOR, c.z}, {a.x, y + PV_FLOOR, a.z}, {b.x, y + PV_FLOOR, b.z}, {b.x, y + PV_FLOOR, b.z}}}, {0, 1, 0}, FLOOR);
    prism(out, a.x, a.z, y + PV_FLOOR, y + PV_EAVE, PV_POST_R, 6, POST);
  }
  const double ye = y + PV_EAVE, ya = y + PV_APEX;
  for (size_t i = 0; i < n; i++) {
    const P2& a = ring[i]; const P2& b = ring[(i + 1) % n];
    const double ox = (a.x + b.x) / 2 - c.x, oz = (a.z + b.z) / 2 - c.z;
    const V3 A{a.x, ye, a.z}, B{b.x, ye, b.z};
    quadN(out, {{A, B, {c.x, ya, c.z}, {c.x, ya, c.z}}}, {ox, 4, oz}, TILE);
    quadN(out, {{A, B, {c.x, ye + 0.4, c.z}, {c.x, ye + 0.4, c.z}}}, {0, -1, 0}, TILE_U);
    quadN(out, {{{a.x, ye - PV_FASCIA, a.z}, {b.x, ye - PV_FASCIA, b.z}, B, A}}, {ox, 0, oz}, POST);
    const P2& pa = floor[i]; const P2& pb = floor[(i + 1) % n];
    quadN(out, {{{pa.x, ye - 0.35, pa.z}, {pb.x, ye - 0.35, pb.z}, {pb.x, ye, pb.z}, {pa.x, ye, pa.z}}}, {ox, 0, oz}, POST);
  }
}

// floral.ts:55
constexpr double DL_TERRACE = 1.2, DL_RIM = 6.4, DL_CROWN = 8.6, DL_CROWN_F = 0.3, DL_SAG = 0.9, DL_MAST_F = 0.82, DL_MAST_TOP = 9.4;

// floral.ts:57
inline void espaceDelta(MeshBuilder& out, const Fit& fit) {
  const double y = 0;
  const Ring ring = ringOf(fit);
  const P2 c = centre(ring);
  const size_t n = ring.size();
  block(out, -fit.hx * 0.9, fit.hx * 0.9, -fit.hz * 0.9, fit.hz * 0.9, y, y + DL_TERRACE, STONE);
  const double yr = y + DL_RIM, yc = y + DL_CROWN;
  for (size_t i = 0; i < n; i++) {
    const P2& a = ring[i]; const P2& b = ring[(i + 1) % n];
    const P2 m = toward(P2{(a.x + b.x) / 2, (a.z + b.z) / 2}, c, 0.94);
    const P2 ca = toward(a, c, DL_CROWN_F), cb = toward(b, c, DL_CROWN_F);
    const double ox = m.x - c.x, oz = m.z - c.z;
    const P2 mc = toward(m, c, DL_CROWN_F / 0.94);
    struct Half { P2 p0, p1, p2, p3; double h0, h1; };
    const Half halves[2] = {{a, m, mc, ca, yr, yr - DL_SAG}, {m, b, cb, mc, yr - DL_SAG, yr}};
    for (const Half& hf : halves) {
      const std::array<V3, 4> q = {{{hf.p0.x, hf.h0, hf.p0.z}, {hf.p1.x, hf.h1, hf.p1.z}, {hf.p2.x, yc, hf.p2.z}, {hf.p3.x, yc, hf.p3.z}}};
      quadN(out, q, {ox, 3, oz}, CANVAS);
      quadN(out, {{q[3], q[2], q[1], q[0]}}, {-ox, -3, -oz}, CANVAS_U);
    }
    const P2 top = toward(a, c, DL_MAST_F);
    prism(out, a.x, a.z, y + DL_TERRACE, yr, 0.12, 6, MAST);
    prism(out, top.x, top.z, yr, y + DL_MAST_TOP, 0.1, 6, MAST);
  }
  for (size_t i = 0; i < n; i++) {
    const P2 a = toward(ring[i], c, DL_CROWN_F), b = toward(ring[(i + 1) % n], c, DL_CROWN_F);
    quadN(out, {{{a.x, yc, a.z}, {b.x, yc, b.z}, {c.x, yc + 0.5, c.z}, {c.x, yc + 0.5, c.z}}}, {0, 1, 0}, CANVAS);
  }
}

}  // namespace vincennes_hf_ts

inline void hippodromeVincennes(MeshBuilder& out, const Fit& fit) { vincennes_hf_ts::hippodromeVincennes(out, fit); }
inline void pavillonFloral(MeshBuilder& out, const Fit& fit) { vincennes_hf_ts::pavillonFloral(out, fit); }
inline void espaceDelta(MeshBuilder& out, const Fit& fit) { vincennes_hf_ts::espaceDelta(out, fit); }

}  // namespace geo
