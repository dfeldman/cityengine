// landmarks/paris/palaces/marche-saint-germain.ts — marcheSaintGermain (Le Marché Saint-Germain: the arcade round four sides, the
// second storey stepped back, the wide terracotta roof, MARCHE SAINT-GERMAIN cut over the Rue Clément arches). Line-by-line; `// marche-saint-germain.ts:N`.
#pragma once
#include <array>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_wall.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace marche_ts {

// marche-saint-germain.ts:9-11 — constants
constexpr double HX = 46.2;
constexpr double HZ = 37.9;

// marche-saint-germain.ts:29 draw
inline void draw(MeshBuilder& out) {
  // marche-saint-germain.ts:30
  const palaces::Pal p = palaces::palette("#d8cdb2", "#8f4b35");
  // marche-saint-germain.ts:31
  const Rgb tile = p.slate;
  // marche-saint-germain.ts:32
  const Rgb shadow{0.2, 0.2, 0.2};
  // marche-saint-germain.ts:33-34
  const double X = 46;
  const double Z = 37.6;
  // marche-saint-germain.ts:35 COUNTS: the arches per face (the long faces 16, the short 13)
  auto COUNT = [](palaces::F f) -> int { return (f == palaces::F::mz || f == palaces::F::pz) ? 16 : 13; };
  // marche-saint-germain.ts:36-37 the hall behind the arches, in shadow
  block(out, -X + 2, X - 2, -Z + 2, Z - 2, 0, 7.4, shadow);
  // marche-saint-germain.ts:38-49 the arcade, in ring order so every wall faces out
  const std::array<P2, 4> corners = {P2{-X, -Z}, P2{X, -Z}, P2{X, Z}, P2{-X, Z}};
  const std::array<palaces::F, 4> faces = {palaces::F::mz, palaces::F::px, palaces::F::pz, palaces::F::mx};
  for (int i = 0; i < 4; i++) {
    const palaces::F f = faces[i];
    const palaces::Wall w = palaces::wallOn(out, corners[i], corners[(i + 1) % 4]);
    // marche-saint-germain.ts:43
    palaces::ArchRun run;
    run.y0 = 0;
    run.spring = 3.8;
    run.top = 7.1;
    run.open = 0.74;
    run.front = 0;
    run.back = -1.9;
    run.stone = p.stone;
    run.voidc = shade(p.glass, 1.15);
    w.arches(1.2, w.L - 1.2, COUNT(f), run);
    // marche-saint-germain.ts:44-48 the imposts the arches spring from
    for (int k = 0; k <= COUNT(f); k++) {
      const double u = 1.2 + ((w.L - 2.4) * k) / COUNT(f);
      w.slab(u - 0.86, u + 0.86, 3.62, 3.86, 0.1, p.trim, 0);
    }
  }
  // marche-saint-germain.ts:50-54 the corner piers, heavier and banded
  for (const P2& c : corners) {
    const double x = c.x;
    const double z = c.z;
    block(out, x - 1.7, x + 1.7, z - 1.7, z + 1.7, 0, 7.2, shade(p.stone, 1.03));
    for (double y = 0.7; y < 7; y += 0.7) block(out, x - 1.74, x + 1.74, z - 1.74, z + 1.74, y - 0.03, y + 0.03, p.deep);
  }
  // marche-saint-germain.ts:56 the cornice over the arches, round all four sides
  block(out, -X - 0.35, X + 0.35, -Z - 0.35, Z + 0.35, 7, 7.65, p.trim);
  // marche-saint-germain.ts:58-59 the second storey, set back
  const double back = 1.6;
  block(out, -X + back, X - back, -Z + back, Z - back, 7.65, 11.2, shade(p.glass, 1.2));
  // marche-saint-germain.ts:60-72 a stone pier to every bay
  for (const palaces::F f : palaces::ALL) {
    const bool along = f == palaces::F::mz || f == palaces::F::pz;
    const double t0 = along ? -X + back : -Z + back;
    const double t1 = along ? X - back : Z - back;
    const double plane = f == palaces::F::mz ? -Z + back : f == palaces::F::pz ? Z - back : f == palaces::F::mx ? -X + back : X - back;
    const int n = COUNT(f);
    for (int i = 0; i <= n; i++) {
      const double t = t0 + ((t1 - t0) * i) / n;
      palaces::slabOn(out, f, plane, t - 0.8, t + 0.8, 7.65, 11.2, 0.5, p.stone);
    }
    // marche-saint-germain.ts:71 the sill along the glass
    palaces::slabOn(out, f, plane, t0, t1, 7.65, 8.3, 0.25, shade(p.stone, 0.97));
  }
  // marche-saint-germain.ts:74-76 the name over the three middle arches of the Rue Clément, on a stone panel that rises through the sill
  block(out, -9, 9, -Z + 0.3, -Z + back + 0.6, 7.65, 9.7, p.stone);
  palaces::rectOn(out, palaces::F::mz, -Z + 0.3, -9, 9, 9.45, 9.7, p.trim, 0.05);
  palaces::LetterOpts lo;
  lo.h = 0.86;
  lo.c = shade(p.stone, 0.42);
  lo.wide = 0.62;
  lo.th = 0.11;
  lo.gap = 0.2;
  lo.d = 0.04;
  palaces::lettersOn(out, palaces::F::mz, -Z + 0.3, 0, 7.98, std::string("MARCHE SAINT-GERMAIN"), lo);
  // marche-saint-germain.ts:78-80 the wide eaves and the great slope
  const double eave = 11.2;
  block(out, -X + 0.6, X - 0.6, -Z + 0.6, Z - 0.6, eave, eave + 0.22, shade(p.stone, 0.9));
  roof(out, -X + 0.6, X - 0.6, -Z + 0.6, Z - 0.6, eave + 0.22, 2.9, 4.6, 4.6, tile);
  // marche-saint-germain.ts:81-82 the strip of clerestory
  const double u = 5.2;
  block(out, -X + u, X - u, -Z + u, Z - u, eave + 3.1, eave + 3.85, shade(p.glass, 1.3));
  // marche-saint-germain.ts:83-85 the glazing bars along both edges of the clerestory
  const double a = -X + u;
  const double b = X - u;
  for (const double z : {-Z + u, Z - u}) {
    for (double x = a; x <= b + 0.01; x += (b - a) / 24) block(out, x - 0.1, x + 0.1, z - 0.06, z + 0.06, eave + 3.1, eave + 3.85, shade(tile, 0.8));
  }
  // marche-saint-germain.ts:86 the upper slope
  roof(out, -X + u - 0.3, X - u + 0.3, -Z + u - 0.3, Z - u + 0.3, eave + 3.85, 1.15, 4, 4, shade(tile, 0.94));
}

}  // namespace marche_ts

// marche-saint-germain.ts:25 marcheSaintGermain
inline void marcheSaintGermain(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, marche_ts::HX, marche_ts::HZ, [](MeshBuilder& q) { marche_ts::draw(q); });
}

}  // namespace geo
