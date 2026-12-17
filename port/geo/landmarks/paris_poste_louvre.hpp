// landmarks/paris/palaces/poste-louvre.ts — posteLouvre (la Poste du Louvre: arcaded street walls and the cut corner with its clock).
// Line-by-line; `// poste-louvre.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace poste_louvre_ts {

// poste-louvre.ts:8-10
constexpr double HX = 38.3;
constexpr double HZ = 61.8;
constexpr double EAVES = 23.6;

// poste-louvre.ts:12-16
constexpr P2 CORNER_A{-38.3, -53};
constexpr P2 CORNER_B{-29.5, -61.4};
inline Ring PLAN() {
  return palaces::pts({36.1, -60.3, 38.1, -58.2, 38.3, 17.1, -31.8, 61.3, -35.3, 61.5, -38.2, 56.6, CORNER_A.x, CORNER_A.z, CORNER_B.x, CORNER_B.z});
}

// poste-louvre.ts:18
struct Tones { Rgb stone, trim, deep, dark, glass; };

// poste-louvre.ts:38 street
inline void street(const palaces::Wall& w, const Tones& t) {
  // poste-louvre.ts:39
  const palaces::Bays bays = palaces::baysOf(w.L, 6.6, 0.3);
  const std::vector<double>& mids = bays.mids;
  const double step = bays.step;
  // poste-louvre.ts:41-44 the arcade, a real one, standing out from the mass
  const double a = 0.3;
  const double b = w.L - 0.3;
  palaces::ArchRun ar;
  ar.y0 = 0;
  ar.spring = 5.4;
  ar.top = 8.4;
  ar.open = 0.68;
  ar.front = 1.1;
  ar.back = 0.06;
  ar.stone = t.stone;
  ar.voidc = shade(t.glass, 1.05);
  w.arches(a, b, (int)mids.size(), ar);
  // poste-louvre.ts:45
  w.slab(a, b, 8.1, 8.75, 1.45, t.trim, 0);
  // poste-louvre.ts:46-52 the piers' channelled courses, every 0.7 m up to the springing
  for (double y = 0.7; y < 8; y += 0.7) {
    for (size_t i = 0; i <= mids.size(); i++) {
      const double u = a + step * (double)i;
      w.rect(u - step * 0.16, u + step * 0.16, y - 0.035, y + 0.035, t.deep, 1.13);
    }
  }
  // poste-louvre.ts:53-58 the iron fence and the arcade's lower lights
  for (const double m : mids) {
    w.rect(m - step * 0.3, m + step * 0.3, 0, 1.25, t.dark, 1);
    w.rect(m - 0.05, m + 0.05, 0, 7.6, t.dark, 0.2);
    w.rect(m - step * 0.34, m + step * 0.34, 4.8, 4.94, t.dark, 0.2);
  }
  // poste-louvre.ts:59-60 the wall over the arcade
  w.rect(a, b, 8.75, EAVES, t.stone, 0.5);
  const std::array<std::array<double, 2>, 4> rows = {{{9.5, 3}, {13.4, 2.8}, {17.2, 2.5}, {20.6, 1.6}}};
  // poste-louvre.ts:62-77
  for (size_t i = 0; i < mids.size(); i++) {
    const double m = mids[i];
    for (const double s : {-1.0, 1.0}) {
      const double u = m + s * step * 0.25;
      for (int k = 0; k < 4; k++) {
        const double y = rows[k][0];
        const double h = rows[k][1];
        w.rect(u - 0.92, u + 0.92, y - 0.14, y + h + 0.14, t.trim, 0.54);
        w.rect(u - 0.72, u + 0.72, y, y + h, t.glass, 0.58);
        if (k < 2) w.slab(u - 0.98, u + 0.98, y - 0.2, y - 0.04, 0.95, t.trim, 0);
        if (k == 0) w.rect(u - 0.98, u + 0.98, y - 0.04, y + 0.72, t.dark, 0.93);
      }
    }
    // poste-louvre.ts:73 the pier up the wall, between each pair of windows
    if (i < mids.size()) w.slab(m + step * 0.5 - 0.72, m + step * 0.5 + 0.72, 8.75, 22.3, 0.9, shade(t.stone, 1.03), 0);
    w.slab(m - 0.34, m + 0.34, 8.75, 22.3, 0.68, shade(t.stone, 0.98), 0);
  }
  // poste-louvre.ts:78
  for (const double y : {13.0, 16.85, 20.25}) w.slab(a, b, y - 0.11, y + 0.11, 0.66, t.trim, 0);
  // poste-louvre.ts:79-82 the bracketed cornice
  w.slab(a - 0.2, b + 0.2, 22.3, 22.75, 0.92, t.deep, 0);
  for (double u = a; u < b; u += 1.55) w.slab(u - 0.2, u + 0.2, 22.75, 23.25, 1.3, t.trim, 0);
  w.slab(a - 0.3, b + 0.3, 23.25, EAVES, 1.65, t.trim, 0);
}

// poste-louvre.ts:125 wallEdge
inline P2 wallEdge(const palaces::Wall& w) {
  const P2 a = w.at(0, 0);
  const P2 b = w.at(0, 1);
  return P2{b.x - a.x, b.z - a.z};
}

// poste-louvre.ts:92 corner
inline void corner(MeshBuilder& out, const palaces::Wall& w, const Tones& t, const Rgb& slate) {
  // poste-louvre.ts:93-94
  const double L = w.L;
  const double c = L / 2;
  // poste-louvre.ts:95
  palaces::ArchRun ar;
  ar.y0 = 0;
  ar.spring = 5.4;
  ar.top = 8.4;
  ar.open = 0.62;
  ar.front = 1.1;
  ar.back = 0.06;
  ar.stone = t.stone;
  ar.voidc = shade(t.glass, 1.05);
  w.arches(0, L, 1, ar);
  // poste-louvre.ts:96-97
  w.slab(-0.4, L + 0.4, 8.1, 8.75, 1.5, t.trim, 0);
  w.rect(0, L, 8.75, EAVES, t.stone, 1);
  // poste-louvre.ts:98-101
  for (const std::array<double, 2> yh : {std::array<double, 2>{9.5, 3}, std::array<double, 2>{13.4, 2.8}}) {
    const double y = yh[0];
    const double h = yh[1];
    w.rect(c - 1.3, c + 1.3, y - 0.14, y + h + 0.14, t.trim, 1.04);
    w.rect(c - 1.05, c + 1.05, y, y + h, t.glass, 1.08);
  }
  // poste-louvre.ts:102-103
  w.slab(c - 1.5, c + 1.5, 9.3, 9.46, 1.7, t.trim, 0);
  w.rect(c - 1.5, c + 1.5, 9.46, 10.2, t.dark, 1.68);
  // poste-louvre.ts:104-109 the clock in its arch
  w.arch(c, 16.6, 5.2, 5.2, t.trim, 1.03);
  const P2 m = w.at(c, 1.1);
  const P2 e = wallEdge(w);
  ClockOpts co;
  co.dial = hex("#efe9d8");
  co.hands = t.dark;
  co.rim = t.dark;
  co.out = 0.05;
  clockFace(out, m.x, 19, m.z, e.x, e.z, 1.25, co);
  // poste-louvre.ts:110-113 the cornice carried round it
  w.slab(-0.5, L + 0.5, 22.3, 22.75, 1.92, t.deep, 0);
  for (double u = 0.2; u < L; u += 1.55) w.slab(u - 0.2, u + 0.2, 22.75, 23.25, 2.3, t.trim, 0);
  w.slab(-0.6, L + 0.6, 23.25, EAVES, 2.65, t.trim, 0);
  // poste-louvre.ts:114-120 the small arched head over the cornice, the lantern standing on the roof behind
  w.slab(c - 3.4, c + 3.4, EAVES, 25.4, 0.6, t.stone, 0);
  w.arch(c, 25.4, 6.8, 1.3, t.stone, 0.6);
  const P2 roofAt = w.at(c, -3.6);
  block(out, roofAt.x - 3, roofAt.x + 3, roofAt.z - 3, roofAt.z + 3, EAVES, 27.2, slate);
  CupolaOpts cu;
  cu.drum = 2.8;
  cu.dome = 2.2;
  cu.colour = shade(slate, 0.72);
  cu.domeColour = slate;
  cu.lantern = true;
  cupola(out, roofAt, 27.2, 2.5, cu);
}

// poste-louvre.ts:24 draw
inline void draw(MeshBuilder& out) {
  // poste-louvre.ts:25-26
  const palaces::Pal p = palaces::palette("#d6cab0", "#4d5459");
  const Tones t{p.stone, p.trim, p.deep, Rgb{0.12, 0.13, 0.14}, p.glass};
  // poste-louvre.ts:27
  palaces::ExtrudeOpts eo;
  eo.eaves = EAVES;
  eo.bay = 4;
  eo.rise = 2.8;
  eo.inset = 3.4;
  eo.dormers = false;
  palaces::extrude(out, std::vector<Ring>{PLAN()}, p, eo);
  // poste-louvre.ts:29-33 the walls, in ring order (a to b, the outward normal the right way)
  street(palaces::wallOn(out, CORNER_B, P2{36.1, -60.3}), t);
  street(palaces::wallOn(out, P2{38.1, -58.2}, P2{38.3, 17.1}), t);
  street(palaces::wallOn(out, P2{38.3, 17.1}, P2{-31.8, 61.3}), t);
  street(palaces::wallOn(out, P2{-38.2, 56.6}, CORNER_A), t);
  // poste-louvre.ts:35-36 the cut corner
  const palaces::Wall c = palaces::wallOn(out, CORNER_A, CORNER_B);
  corner(out, c, t, p.slate);
}

}  // namespace poste_louvre_ts

// poste-louvre.ts:20 posteLouvre
inline void posteLouvre(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, poste_louvre_ts::HX, poste_louvre_ts::HZ, [](MeshBuilder& q) { poste_louvre_ts::draw(q); });
}

}  // namespace geo
