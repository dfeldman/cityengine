// landmarks/paris/palaces/palais-femme.ts — palaisFemme (le Palais de la Femme: meuliere ground floor, yellow-brick storeys, pavilions, the cut corner).
// Line-by-line; `// palais-femme.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace palais_femme_ts {

// palais-femme.ts:9-11
constexpr double HX = 36.95;
constexpr double HZ = 26.6;
constexpr double EAVES = 22.6;

// palais-femme.ts:14-17 Way 63638302 in the model's frame.
inline Ring PLAN() {
  return palaces::pts({36.9, -13.8, 35.8, 25.3, 23.9, 25.5, 23.6, 21.1, 20.2, 21.3, 20.4, 25.6, -15, 26.3, -15.1, 18.8, -21.3, 19.8, -21.3, 26.4, -30.3, 26.6,
                       -31.4, 10.9, -30.4, 9.8, -30.6, -11.8, -31.6, -13, -36.9, -12.8, -36.9, -21.8, -31.5, -21.8, -30.7, -26.2, 24.6, -26.6});
}

// palais-femme.ts:20-22 the two street walls and the cut corner between them, in ring order
inline const std::array<P2, 2> CHARONNE = {{{-30.7, -26.4}, {24.6, -26.6}}};
inline const std::array<P2, 2> CORNER = {{{24.6, -26.6}, {36.9, -13.8}}};
inline const std::array<P2, 2> FAIDHERBE = {{{36.9, -13.8}, {35.8, 25.3}}};

// palais-femme.ts:24
struct Tones { Rgb brick, red, stone, rubble, iron, glass; };

// palais-femme.ts:111
inline void balcony(const palaces::Wall& w, double c, double y, double wide, double d, const Tones& t) {
  w.slab(c - wide / 2, c + wide / 2, y - 0.12, y + 0.02, d + 0.7, t.stone, 0);
  w.rect(c - wide / 2, c + wide / 2, y + 0.02, y + 0.95, t.iron, d + 0.68);
  for (double u = -wide / 2 + 0.16; u < wide / 2; u += 0.32) w.rect(c + u - 0.1, c + u + 0.1, y + 0.1, y + 0.87, shade(t.brick, 0.8), d + 0.7);
}

// palais-femme.ts:63 A stretch of street wall: the meuliere and its arches, the brick storeys, the top arcade. `pav`: a pavilion, standing proud.
inline void dress(const palaces::Wall& w, double u0, double u1, const Tones& t, bool pav) {
  const double d = pav ? 0.7 : 0.1;
  const double top = pav ? 24 : EAVES;
  if (pav) {
    w.slab(u0, u1, 0, top, d, t.brick, 0);
  } else {
    w.rect(u0, u1, 0, top, t.brick, d);
  }
  // palais-femme.ts:71-72 the ground floor
  w.rect(u0, u1, 0, 6.2, t.rubble, d + 0.02);
  // palais-femme.ts:74-82 its rough stones, a seeded scatter
  double r = jsRound(u0 * 37 + w.L * 11 + 5);
  auto rnd = [&]() -> double { r = std::fmod(r * 16807 + 11, 2147483647.0); return r / 2147483647; };
  for (int i = 0; i < (u1 - u0) * 4; i++) {
    const double x = u0 + rnd() * (u1 - u0 - 0.6);
    const double y = 0.1 + rnd() * 5.5;
    const double x1 = x + 0.25 + rnd() * 0.4;  // one draw a statement: g++ reads arguments right to left
    const double y1 = y + 0.16 + rnd() * 0.22;
    const Rgb col = shade(t.rubble, 0.72 + rnd() * 0.5);
    w.rect(x, x1, y, y1, col, d + 0.03);
  }
  const palaces::Bays bb = palaces::baysOf(u1 - u0, pav ? 5.6 : 5.2, 0.9);
  for (const double m : bb.mids) {
    const double c = u0 + m;
    const double aw = bb.step * 0.74;
    w.arch(c, 0, aw + 0.5, 5.35, t.red, d + 0.04);
    w.arch(c, 0, aw, 5.1, t.iron, d + 0.05);
    w.rect(c - 0.05, c + 0.05, 0, 4.9, shade(t.iron, 2), d + 0.07);
    w.rect(c - aw / 2, c + aw / 2, 2.8, 2.92, shade(t.iron, 2), d + 0.07);
  }
  w.slab(u0, u1, 6.1, 6.55, d + 0.3, t.stone, 0);
  // palais-femme.ts:93-105 the windows, narrower than the arches, in their brick
  const palaces::Bays win = palaces::baysOf(u1 - u0, pav ? 2.9 : 2.75, 0.8);
  for (const double m : win.mids) {
    const double c = u0 + m;
    for (const double y : {7.3, 10.3, 13.3, 16.3}) {
      w.rect(c - 0.74, c + 0.74, y - 0.1, y + 2.1, t.stone, d + 0.03);
      w.rect(c - 0.58, c + 0.58, y, y + 1.96, t.glass, d + 0.05);
    }
    w.arch(c, 19.4, 1.56, 2.4, t.red, d + 0.03);
    w.arch(c, 19.4, 1.16, 2.1, t.glass, d + 0.05);
  }
  for (const double y : {9.75, 12.75, 15.75, 18.75}) w.rect(u0, u1, y - 0.1, y + 0.1, t.red, d + 0.02);
  if (pav) {
    const double c = (u0 + u1) / 2;
    for (const double y : {7.1, 10.1, 13.1, 16.1}) balcony(w, c, y, 3.3, d, t);
    w.arch(c, 19.4, 3.6, 3.4, t.red, d + 0.04);
    w.arch(c, 19.4, 3.1, 3.1, t.glass, d + 0.06);
  }
}

// palais-femme.ts:118
inline void corner(MeshBuilder& out, const palaces::Wall& w, const Tones& t, const Rgb& slate) {
  const double d = 1.1;
  const double L = w.L;
  const double c = L / 2;
  w.slab(-1, L + 1, 0, 24, d, t.brick, 0);
  // palais-femme.ts:123-130 the stone arcade of three, on piers, and the rubble between
  w.rect(-1, L + 1, 0, 6.2, t.rubble, d + 0.02);
  for (const double u : {-5.2, 0.0, 5.2}) {
    const double a = c + u;
    w.arch(a, 0, 4.7, 5.5, t.stone, d + 0.04);
    w.arch(a, 0, 3.9, 5.1, t.iron, d + 0.05);
    w.rect(a - 0.05, a + 0.05, 0, 4.9, shade(t.iron, 2), d + 0.07);
  }
  w.slab(-1.2, L + 1.2, 6.1, 6.6, d + 0.5, t.stone, 0);
  // palais-femme.ts:132-143 the balcony across the first floor, and the name in its band
  balcony(w, c, 6.75, L * 0.7, d, t);
  w.rect(c - 5.4, c + 5.4, 8, 9.1, t.stone, d + 0.05);
  palaces::lettersAlong(out, w.at(0, d + 0.06), w.at(L, d + 0.06), L / 2, 8.2, "LE PALAIS DE LA FEMME", palaces::LetterOpts{0.66, shade(t.red, 0.7), 0.5, 0.1, 0.09, std::nullopt, 0.02});
  for (const double u : {-3.5, 3.5}) for (const double y : {9.6, 12.6, 15.6}) {
    w.rect(c + u - 0.84, c + u + 0.84, y - 0.1, y + 2.1, t.stone, d + 0.03);
    w.rect(c + u - 0.66, c + u + 0.66, y, y + 1.96, t.glass, d + 0.05);
  }
  for (const double y : {9.6, 12.6, 15.6}) balcony(w, c, y, 3, d, t);
  w.arch(c, 18.6, 4.6, 4.3, t.red, d + 0.04);
  w.arch(c, 18.6, 4, 4, t.glass, d + 0.06);
  for (const double y : {11.75, 14.75, 17.75}) w.rect(-1, L + 1, y, y + 0.2, t.red, d + 0.02);
  // palais-femme.ts:149-163 its broad roof
  const P2 a = w.at(-1.5, d + 1);
  const P2 b = w.at(L + 1.5, d + 1);
  const P2 e = w.at(L + 1.5, -9);
  const P2 f = w.at(-1.5, -9);
  const double cx = (a.x + b.x + e.x + f.x) / 4;
  const double cz = (a.z + b.z + e.z + f.z) / 4;
  const std::array<std::array<P2, 2>, 4> sides = {{{a, b}, {b, e}, {e, f}, {f, a}}};
  for (const auto& qs : sides) {
    const P2& q = qs[0];
    const P2& s = qs[1];
    const double nx = (q.x + s.x) / 2 - cx;
    const double nz = (q.z + s.z) / 2 - cz;
    const double l = jsHypot({nx, 6, nz});
    out.quad({{{q.x, 24, q.z}, {s.x, 24, s.z}, {cx + (s.x - cx) * 0.35, 27, cz + (s.z - cz) * 0.35}, {cx + (q.x - cx) * 0.35, 27, cz + (q.z - cz) * 0.35}}},
             {nx / l, 6 / l, nz / l}, std::array<V2, 4>{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, slate, 0);
  }
  block(out, cx - 2, cx + 2, cz - 2, cz + 2, 26.9, 27.1, shade(slate, 0.8));
  w.slab(-1.5, L + 1.5, 23.6, 24, d + 1, t.stone, 0);
}

// palais-femme.ts:169 A far pavilion's broad low roof, overhanging its walls.
inline void pavilionCap(MeshBuilder& out, double x0, double x1, double z0, double z1, const Tones& t, const Rgb& slate) {
  block(out, x0 - 1, x1 + 1, z0 - 1, z1 + 1, 23.6, 24, t.stone);
  roof(out, x0 - 1, x1 + 1, z0 - 1, z1 + 1, 24, 2.6, 3.5, 3.5, slate);
}

// palais-femme.ts:37 draw
inline void draw(MeshBuilder& out) {
  const palaces::Pal p = palaces::palette("#ccb07a", "#5f5c5b");
  const Tones t{p.stone, hex("#a4604a"), hex("#ded3bb"), hex("#8f7c63"), Rgb{0.13, 0.13, 0.13}, p.glass};
  palaces::ExtrudeOpts eo;
  eo.eaves = EAVES;
  eo.bay = 4;
  eo.rise = 2.4;
  eo.inset = 3;
  eo.dormers = false;
  palaces::extrude(out, std::vector<Ring>{PLAN()}, p, eo);
  // palais-femme.ts:41-48 the two long walls
  const palaces::Wall ch = palaces::wallOn(out, CHARONNE[0], CHARONNE[1]);
  dress(ch, 0, 11.5, t, true);
  dress(ch, 11.5, ch.L, t, false);
  const palaces::Wall fa = palaces::wallOn(out, FAIDHERBE[0], FAIDHERBE[1]);
  dress(fa, 0, fa.L - 11, t, false);
  dress(fa, fa.L - 11, fa.L, t, true);
  // palais-femme.ts:49-51 the corner pavilion
  const palaces::Wall co = palaces::wallOn(out, CORNER[0], CORNER[1]);
  corner(out, co, t, p.slate);
  // palais-femme.ts:52-54 the far pavilions' roofs
  pavilionCap(out, -30.7, -19, -26.4, -15, t, p.slate);
  pavilionCap(out, 25, 36.3, 14, 25.3, t, p.slate);
  // palais-femme.ts:55-57 the eaves' overhang along the two wings
  ch.slab(11.5, ch.L, EAVES - 0.5, EAVES, 1.1, shade(t.stone, 0.92), 0);
  fa.slab(0, fa.L - 11, EAVES - 0.5, EAVES, 1.1, shade(t.stone, 0.92), 0);
}

}  // namespace palais_femme_ts

// palais-femme.ts:33 palaisFemme
inline void palaisFemme(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, palais_femme_ts::HX, palais_femme_ts::HZ, [](MeshBuilder& q) { palais_femme_ts::draw(q); });
}

}  // namespace geo
