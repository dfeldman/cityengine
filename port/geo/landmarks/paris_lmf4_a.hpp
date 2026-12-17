// lmF4 (a): paris/bugs/fulton.ts. Line-by-line; `// fulton.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "jsnum.hpp"
#include "js_atrig.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_monuments_common.hpp"

namespace geo {
namespace lmf4 {
namespace fulton_ts {
inline const Rgb CONCRETE = {0.74, 0.73, 0.7};
inline const Rgb PANEL = {0.82, 0.83, 0.83};
inline const std::array<Rgb, 6> GLASS = {{{0.86, 0.84, 0.32}, {0.78, 0.86, 0.36}, {0.62, 0.8, 0.46}, {0.88, 0.8, 0.28}, {0.7, 0.84, 0.5}, {0.36, 0.48, 0.82}}};
inline Ring RING() {  // :16
  const double a[][2] = {{1.3, 21.2}, {-5.6, 32.2}, {-5.0, 32.6}, {5.0, 38.9}, {13.1, 44.0}, {17.9, 47.0}, {22.2, 42.4}, {24.6, 44.5}, {38.3, 29.4},
                         {35.7, 27.1}, {42.9, 15.3}, {32.9, 3.4}, {25.6, 9.8}, {25.8, 11.1}, {29.2, 10.6}, {25.5, 19.6}, {14.9, 28.2}, {11.6, 27.9}};
  Ring r;
  for (const auto& p : a) r.push_back({p[0], p[1]});
  return r;
}

// fulton.ts:28 A tower on the base: a pale core and, floor by floor, glass boxes jutting from its faces at angles.
inline void tower(MeshBuilder& out, double cx, double cz, double turn, double base, int floors, double seed) {
  MeshBuilder t;
  const double plain = surfaceTag("stucco");
  const double H = 3.0;
  const double top = base + floors * H;
  const double hw = 4.8, hd = 5.6;
  box(t, 0, (base + top) / 2, 0, hw, (top - base) / 2, hd, PANEL, surfaceTag("panel"));
  for (int f = 0; f < floors; f++) for (const double s : {-1.0, 1.0}) box(t, s * (hw + 0.02), base + f * H + 1.5, (f % 3 - 1) * 1.8, 0.02, 0.9, 0.35, {0.25, 0.3, 0.4}, surfaceTag("glass"));
  double r = seed;
  auto rnd = [&]() { r = std::fmod(r * 16807, 2147483647.0); return r / 2147483647; };
  for (int f = 0; f < floors; f++) {
    const double y = base + f * H + 0.15;
    const int boxes = 4 + (int)std::floor(rnd() * 2);
    for (int b = 0; b < boxes; b++) {
      const int face = b < 4 ? (b + f) % 4 : (int)std::floor(rnd() * 4);
      const double along = (rnd() - 0.5) * 5;
      const double w = 5.5 + rnd() * 4, d = 2.6 + rnd() * 2.2;
      const double yaw = (rnd() - 0.5) * 1.1;
      const double m1 = rnd();
      const double m2 = rnd();
      const Rgb c = GLASS[(int)std::floor(m1 * (m2 < 0.12 ? 6 : 5))];
      MeshBuilder q;
      box(q, 0, 0.12, d / 2, w / 2, 0.12, d / 2, {0.3, 0.31, 0.32}, surfaceTag("concrete"));
      box(q, 0, 1.45, d / 2, w / 2, 1.2, d / 2, c, plain);
      box(q, 0, 2.62, d / 2, w / 2 + 0.03, 0.04, d / 2 + 0.03, {0.55, 0.58, 0.55}, surfaceTag("metal"));
      double fx, fz, ang;
      if (face == 0) { fx = along; fz = hd; ang = 0; }
      else if (face == 1) { fx = hw; fz = along; ang = M_PI / 2; }
      else if (face == 2) { fx = along; fz = -hd; ang = M_PI; }
      else { fx = -hw; fz = along; ang = -M_PI / 2; }
      MeshBuilder lifted;
      placed(lifted, q, ang + yaw, fx, fz);
      for (size_t i = 1; i < lifted.positions.size(); i += 3) lifted.positions[i] += y;
      placed(t, lifted, 0, 0, 0);
    }
  }
  box(t, 0, top + 0.6, 0, hw + 0.3, 0.6, hd + 0.3, GLASS[1], plain);
  placed(out, t, turn, cx, cz);
}

// fulton.ts:70
inline void immeubleFulton(MeshBuilder& out, const Fit&) {
  const Ring plan = monuments::ccw(RING());
  const double base = 12.4;
  monuments::walls(out, plan, 0, base, CONCRETE);
  capPolygonWithHoles(out, {plan}, base, {0.6, 0.6, 0.58}, 0);
  for (size_t i = 0; i < plan.size(); i++) {
    const P2 a = plan[i], b = plan[(i + 1) % plan.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 4) continue;
    const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    const int n = (int)std::floor(L / 4);
    for (int k = 0; k < n; k++) {
      const double t = (k + 0.5) / n;
      for (const double y : {4.8, 8.0, 11.0}) {
        const double x = a.x + (b.x - a.x) * t + nx * 0.05, z = a.z + (b.z - a.z) * t + nz * 0.05;
        MeshBuilder u;
        box(u, 0, 0, 0, 0.55, 0.65, 0.04, ((k + (int)jsRound(y)) % 5 == 0) ? Rgb{0.25, 0.35, 0.75} : Rgb{0.3, 0.32, 0.36}, surfaceTag("glass"));
        MeshBuilder lifted;
        placed(lifted, u, jsAtan2(nx, nz), x, z);
        for (size_t j = 1; j < lifted.positions.size(); j += 3) lifted.positions[j] += y;
        placed(out, lifted, 0, 0, 0);
      }
    }
  }
  {
    P2 a = plan[0];
    for (const P2& p : plan) if (p.x == 1.3 && p.z == 21.2) { a = p; break; }
    const P2 b = {11.6, 27.9};
    const double L = jsHypot({b.x - a.x, b.z - a.z}), nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    MeshBuilder u;
    box(u, 0, 3.4, 0, L / 2, 3.4, 0.6, {0.5, 0.6, 0.6}, surfaceTag("glass"));
    placed(out, u, jsAtan2(-nx, -nz), (a.x + b.x) / 2 - nx * 0.6, (a.z + b.z) / 2 - nz * 0.6);
  }
  const double turn = jsAtan2(5.0 - -5.6, 38.9 - 32.2);
  tower(out, 7.5, 36.5, turn, base, 11, 1871);
  tower(out, 33.0, 19.0, turn, base, 11, 4409);
}
}  // namespace fulton_ts
}  // namespace lmf4
}  // namespace geo
