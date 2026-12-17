// landmarks/paris/audit/gobelins.ts — galerieGobelins. `// gobelins.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_audit_evolution.hpp"

namespace geo {
namespace gobelins_ts {
using evolution_ts::E;
constexpr double plinth = 1.0, ground = 6.6, eaves = 13.2, roofRise = 4.2, roofLip = 0.5;   // gobelins.ts:25 T
constexpr double bay = 3.9, pavW = 14, pavProj = 1.6, pavTop = 17.4, atticH = 2.6;
constexpr double domeR = 6.4, domeH = 4.0, drumH = 1.4;
inline void wall(MeshBuilder& out, const E& e, const Rgb& c, double y0, double y1, double tag) { evolution_ts::panel(out, e, 0, e.L, y0, y1, 0, c, tag); }   // gobelins.ts:33
}  // namespace gobelins_ts

// gobelins.ts:35
inline void galerieGobelins(MeshBuilder& out, const Fit& fit) {
  using namespace gobelins_ts;
  using evolution_ts::STUCCO; using evolution_ts::METAL; using evolution_ts::GLASSY;
  using evolution_ts::arched; using evolution_ts::band; using evolution_ts::head; using evolution_ts::panel; using evolution_ts::pil;
  const double BRICK = surfaceTag("brick");   // gobelins.ts:23
  const Rgb STONE{0.84, 0.8, 0.7}, BRICKC{0.7, 0.38, 0.28}, SLATE = hex("#4f565d"), DOME = hex("#46586a");
  const Rgb IRON{0.12, 0.13, 0.14};
  const double hx = fit.hx, hz = std::min(fit.hz, 11.0);   // :36
  const Ring R = {{-hx, -hz}, {hx, -hz}, {hx, hz}, {-hx, hz}};
  const E front = edgeAt(R, 0);   // :38
  for (int i = 0; i < 4; i++) {
    const E e = edgeAt(R, i);
    const bool isFront = i == 0;
    wall(out, e, STONE, 0, ground, 0);
    wall(out, e, BRICKC, ground, eaves, BRICK);
    band(out, e, -0.2, e.L + 0.2, 0, plinth, 0.35, STONE);
    band(out, e, -0.2, e.L + 0.2, ground - 0.3, ground + 0.4, 0.45, STONE);
    band(out, e, -0.3, e.L + 0.3, eaves - 1.8, eaves, 0.8, STONE);
    const double n = std::max(1.0, jsRound((e.L - 2) / (isFront ? bay : 4.2))), step = (e.L - 2) / n;   // :46
    for (int j = 0; j < n; j++) {
      const double u = 1 + step * (j + 0.5), w = std::min(step - 1.4, 2.2);
      arched(out, e, u, plinth + 0.8, ground - 0.6, w, 0.1);
      const double mx = e.a.x + e.tx * u + e.nx * 0.12, mz = e.a.z + e.tz * u + e.nz * 0.12;
      for (int k = 0; k < 8; k++) {   // :51
        const double a0 = (double(k) / 8) * 6.283, a1 = (double(k + 1) / 8) * 6.283, r = 0.9, yc = (ground + eaves - 1.8) / 2;
        auto q = [&](double a, double rr) -> V3 { return V3{mx + e.tx * jsCos(a) * rr, yc + jsSin(a) * rr, mz + e.tz * jsCos(a) * rr}; };
        out.quad({q(0, 0), q(a0, r), q(a1, r), q(0, 0)}, V3{e.nx, 0, e.nz}, std::array<V2, 4>{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, STONE, STUCCO);
      }
      if (isFront && j > 0) pil(out, e, 1 + step * j, ground + 0.4, eaves - 1.7, 0.9, 0.25);
    }
    if (isFront) for (const double u : {0.7, e.L - 0.7}) pil(out, e, u, ground + 0.4, eaves - 1.7, 1.2, 0.3);
  }
  roof(out, -hx - roofLip, hx + roofLip, -hz - roofLip, hz + roofLip, eaves, roofRise, std::min(hz, 8.0), std::min(hz, 8.0) - 0.001, SLATE);   // :61
  const E& e = front; const double uc = e.L / 2, w = pavW, d = pavProj;   // :63
  auto P = [&](double u, double dd) -> P2 { return P2{e.a.x + e.tx * u + e.nx * dd, e.a.z + e.tz * u + e.nz * dd}; };
  const P2 c0 = P(uc, d - 5);
  boxAlong(out, c0.x, pavTop / 2, c0.z, w / 2, pavTop / 2, 5, e.heading, STONE, 0);
  band(out, e, uc - w / 2 - 0.3, uc + w / 2 + 0.3, 0, plinth, d + 0.35, STONE);
  band(out, e, uc - w / 2 - 0.3, uc + w / 2 + 0.3, ground - 0.3, ground + 0.4, d + 0.45, STONE);
  band(out, e, uc - w / 2 - 0.3, uc + w / 2 + 0.3, eaves - 1.8, eaves, d + 0.8, STONE);
  panel(out, e, uc - 1.5, uc + 1.5, plinth, ground - 1.6, d + 0.06, IRON, GLASSY);   // :70
  head(out, e, uc, ground - 1.6, 3.0, d + 0.06, IRON, GLASSY);
  arched(out, e, uc, ground + 1.0, pavTop - 3.2, 4.8, d + 0.1, 0.5);
  for (const int s : {-1, 1}) {
    arched(out, e, uc + s * 4.6, ground + 1.2, eaves - 1.6, 1.5, d + 0.1, 0.25);
    for (const double dx : {2.9, 3.9}) {
      const P2 p = P(uc + s * (dx + 0.6), d + 0.45);
      geo::prism(out, p.x, p.z, plinth, eaves - 1.8, 0.32, 10, STONE, 0);
    }
  }
  band(out, e, uc - w / 2, uc + w / 2, eaves, pavTop, d + 0.4, STONE);   // :79
  band(out, e, uc - 2.4, uc + 2.4, pavTop - atticH + 0.3, pavTop - 0.4, d + 0.7, Rgb{0.68, 0.64, 0.54});
  band(out, e, uc - w / 2 - 0.3, uc + w / 2 + 0.3, pavTop, pavTop + 0.7, d + 0.8, STONE);
  const P2 dc = P(uc, -2.4);   // :83
  geo::prism(out, dc.x, dc.z, pavTop + 0.7, pavTop + 0.7 + drumH, domeR * 1.02, 16, STONE, 0);
  geo::dome(out, dc.x, dc.z, pavTop + 0.7 + drumH, domeR, domeH, DOME, 20);
  geo::prism(out, dc.x, dc.z, pavTop + 0.7 + drumH + domeH, pavTop + 0.7 + drumH + domeH + 2.2, 0.1, 6, IRON, METAL);
  geo::box(out, 0, 0.5, -hz - 1.6, hx, 0.5, 0.03, IRON, METAL);   // :87
}
}  // namespace geo
