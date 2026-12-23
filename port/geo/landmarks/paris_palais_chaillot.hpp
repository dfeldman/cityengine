// landmarks/paris/palais-chaillot.ts — THE PALAIS DE CHAILLOT, line-by-line. `// palais-chaillot.ts:N` tags on every block.
// Imports along/cornice/fin from louvre-palace (paris_louvre_palace.hpp, namespace geo::louvre) and rectOn from palaces/common
// (geo::palaces). File-local names live in geo::palais_chaillot_ts. The TS sign() (Valery's frieze words) is real (signage.hpp).
#pragma once
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "paris_louvre_palace.hpp"
#include "paris_palaces_common.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace palais_chaillot_ts {

// palais-chaillot.ts:12 (const FIXED = 0)
// (FIXED: geo::FIXED from models.hpp)
// palais-chaillot.ts:13 const UV
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// palais-chaillot.ts:14 type P = [number, number]
using P = std::array<double, 2>;

// palais-chaillot.ts:25
inline const Rgb STONE = hex("#b9b09c");
// palais-chaillot.ts:26
inline const Rgb TRIM = shade(STONE, 1.07);
// palais-chaillot.ts:27
inline const Rgb DEEP = shade(STONE, 0.72);
// palais-chaillot.ts:28
inline const Rgb GLASS = {0.14, 0.16, 0.17};
// palais-chaillot.ts:29
inline const Rgb BRONZE = hex("#3b3a33");
// palais-chaillot.ts:30
inline const Rgb GOLD = {0.76, 0.6, 0.26};
// palais-chaillot.ts:31
inline const Rgb LEAD = hex("#70767a");
// palais-chaillot.ts:32
constexpr double LOW = -26;
// palais-chaillot.ts:33
constexpr double WING = 9;

// palais-chaillot.ts:36 A garden-side bay wall along one polyline segment: pier, tall window.
inline void garden(MeshBuilder& q, double L) {
  q.quad({{{0, LOW, 0}, {L, LOW, 0}, {L, WING, 0}, {0, WING, 0}}}, {0, 0, -1}, UV, STONE, FIXED);
  const double n = jsMax(1, jsRound(L / 5.7));
  const double b = L / n;
  for (double i = 0; i < n; i++) {
    const double x = (i + 0.5) * b;
    palaces::rectOn(q, Face::mz, 0, x - 1.65, x + 1.65, -19, 5.9, GLASS, 0.05);
    // the mullions and the spandrel at each floor
    palaces::rectOn(q, Face::mz, 0, x - 0.07, x + 0.07, -19, 5.9, BRONZE, 0.08);
    for (double y : {-8.0, 0.0}) palaces::rectOn(q, Face::mz, 0, x - 1.65, x + 1.65, y, y + 0.55, DEEP, 0.08);
    louvre::fin(q, x - b / 2 - 0.5, x - b / 2 + 0.5, LOW, 7, 0.55, TRIM);
  }
  louvre::cornice(q, 0, L, 7, 7.7, 0.7, TRIM);
  louvre::fin(q, 0, L, 7.7, WING, 0.16, STONE);
}

// palais-chaillot.ts:54 The street side: plain stone, a row of square windows.
inline void street(MeshBuilder& q, double L) {
  q.quad({{{0, LOW, 0}, {L, LOW, 0}, {L, WING, 0}, {0, WING, 0}}}, {0, 0, -1}, UV, STONE, FIXED);
  const double n = jsMax(1, jsRound(L / 6.4));
  for (double i = 0; i < n; i++) {
    const double x = (i + 0.5) * (L / n);
    palaces::rectOn(q, Face::mz, 0, x - 1, x + 1, 2.4, 5.6, GLASS, 0.05);
    palaces::rectOn(q, Face::mz, 0, x - 1, x + 1, -3.6, 0, GLASS, 0.05);
  }
  louvre::cornice(q, 0, L, 7.4, 7.9, 0.5, TRIM);
}

// palais-chaillot.ts:65 A curved gallery between its two polylines, going the same way.
inline void chaillotGallery(MeshBuilder& out, const std::vector<P>& gardenLine, const std::vector<P>& streetLine, bool gardenRight) {
  auto walk = [&](const std::vector<P>& line, const std::function<void(MeshBuilder&, double)>& draw, bool right) {
    std::vector<P> l = line;
    if (!right) std::reverse(l.begin(), l.end());
    for (size_t i = 0; i + 1 < l.size(); i++) louvre::along(out, l[i], l[i + 1], draw);
  };
  walk(gardenLine, garden, gardenRight);
  walk(streetLine, street, !gardenRight);
  // the roof: a strip between the two lines, sampled along each by length
  auto at = [](const std::vector<P>& line, double t) -> P {
    std::vector<double> lens;
    for (size_t i = 1; i < line.size(); i++) lens.push_back(jsHypot({line[i][0] - line[i - 1][0], line[i][1] - line[i - 1][1]}));
    double total = 0;
    for (double v : lens) total = total + v;
    double d = t * total;
    for (size_t i = 0; i < lens.size(); i++) {
      if (d <= lens[i] || i == lens.size() - 1) {
        const double k = d / lens[i];
        return {line[i][0] + (line[i + 1][0] - line[i][0]) * k, line[i][1] + (line[i + 1][1] - line[i][1]) * k};
      }
      d -= lens[i];
    }
    return line.back();
  };
  const double N = 22;
  const double Y = WING - 0.05;
  for (int i = 0; i < (int)N; i++) {
    const P a = at(gardenLine, i / N), b = at(gardenLine, (i + 1) / N), c = at(streetLine, (i + 1) / N), d = at(streetLine, i / N);
    out.quad({{{a[0], Y, a[1]}, {b[0], Y, b[1]}, {c[0], Y, c[1]}, {d[0], Y, d[1]}}}, {0, 1, 0}, UV, LEAD, FIXED);
    // a skylight in the garden band, as on the aerial
    auto mm = [](const P& u, const P& v, double k) -> P { return {u[0] + (v[0] - u[0]) * k, u[1] + (v[1] - u[1]) * k}; };
    const P p0 = mm(a, d, 0.2), p1 = mm(b, c, 0.2), p2 = mm(b, c, 0.5), p3 = mm(a, d, 0.5);
    const P q0 = mm(p0, p1, 0.18), q1 = mm(p0, p1, 0.82), q2 = mm(p3, p2, 0.82), q3 = mm(p3, p2, 0.18);
    out.quad({{{q0[0], Y + 0.25, q0[1]}, {q1[0], Y + 0.25, q1[1]}, {q2[0], Y + 0.25, q2[1]}, {q3[0], Y + 0.25, q3[1]}}}, {0, 1, 0}, UV, shade(GLASS, 2), FIXED);
  }
}

// palais-chaillot.ts:100 A head pavilion, x0..x1 across (`inner` the parvis side), z −30..28.
inline void head(MeshBuilder& out, double x0, double x1, double inner) {
  const double TOP = 17;
  const double Z0 = -30;
  const double Z1 = 28;
  const double s = jsSign(x0 + x1);
  // the walls: front (toward the Tower) and back, the parvis side, the outer side
  std::function<void(MeshBuilder&, double)> front = [&](MeshBuilder& q, double L) {
    q.quad({{{0, LOW, 0}, {L, LOW, 0}, {L, TOP, 0}, {0, TOP, 0}}}, {0, 0, -1}, UV, STONE, FIXED);
    const double m = L / 2;
    // the great bay: a tall recess, three bronze-framed lights, a stone lintel
    palaces::rectOn(q, Face::mz, 0, m - 7, m + 7, -6, 12.8, BRONZE, 0.04);
    for (double u : {-4.6, 0.0, 4.6}) {
      palaces::rectOn(q, Face::mz, 0, m + u - 2, m + u + 2, -5, 11.8, GLASS, 0.07);
      palaces::rectOn(q, Face::mz, 0, m + u - 2, m + u + 2, 2.5, 2.8, BRONZE, 0.09);
    }
    louvre::fin(q, m - 7.6, m + 7.6, 12.8, 14.4, 0.25, TRIM);
    // the great flat pylons either side
    for (double x : {m - 15.2, m + 15.2}) louvre::fin(q, x - 5.8, x + 5.8, -22, TOP - 0.2, 0.9, TRIM);
    for (double x : {m - 10.2, m + 10.2}) palaces::rectOn(q, Face::mz, 0, x - 0.6, x + 0.6, -5, 10.6, GLASS, 0.05);
    louvre::cornice(q, -0.2, L + 0.2, TOP - 0.9, TOP, 1, TRIM);
  };
  std::function<void(MeshBuilder&, double)> parvis = [&](MeshBuilder& q, double L) {
    q.quad({{{0, LOW, 0}, {L, LOW, 0}, {L, TOP, 0}, {0, TOP, 0}}}, {0, 0, -1}, UV, STONE, FIXED);
    const double n = 9;
    const double b = (L - 6) / n;
    for (double i = 0; i < n; i++) {
      const double x = 3 + (i + 0.5) * b;
      palaces::rectOn(q, Face::mz, 0, x - b * 0.33, x + b * 0.33, 0.6, 11.8, GLASS, 0.05);
      palaces::rectOn(q, Face::mz, 0, x - b * 0.33, x + b * 0.33, 5.2, 5.5, BRONZE, 0.08);
      louvre::fin(q, x + b / 2 - 0.42, x + b / 2 + 0.42, 0, 12.8, 0.4, TRIM);
    }
    louvre::cornice(q, 0, L, 12.8, 13.2, 0.45, TRIM);
    // palais-chaillot.ts:124 Val\u00E9ry's words in gold along the frieze, the ones every photograph of the parvis looks up at
    {
      SignSpec ss; ss.type = "flat"; ss.text = s < 0 ? "TOUT HOMME CR\u00C9E SANS LE SAVOIR" : "COMME IL RESPIRE MAIS L\u2019ARTISTE"; ss.h = 1; ss.w = L - 12; ss.face = "roman"; ss.colour = GOLD; ss.tracking = 0.12; ss.lit = "none";  // palais-chaillot.ts:125
      sign(q, ss, signPoint(L / 2, 14.3, -0.08, SIGN_PI));
    }
    louvre::cornice(q, -0.2, L + 0.2, TOP - 0.9, TOP, 1, TRIM);
  };
  std::function<void(MeshBuilder&, double)> plainWall = [&](MeshBuilder& q, double L) {
    q.quad({{{0, LOW, 0}, {L, LOW, 0}, {L, TOP, 0}, {0, TOP, 0}}}, {0, 0, -1}, UV, STONE, FIXED);
    const double n = jsRound(L / 6);
    for (double i = 0; i < n; i++) {
      const double x = (i + 0.5) * (L / n);
      palaces::rectOn(q, Face::mz, 0, x - 1.1, x + 1.1, 1, 11, GLASS, 0.05);
    }
    louvre::cornice(q, -0.2, L + 0.2, TOP - 0.9, TOP, 1, TRIM);
  };
  louvre::along(out, {x0, Z0}, {x1, Z0}, front);
  louvre::along(out, {x1, Z1}, {x0, Z1}, plainWall);
  // walk so that the outside is on the right
  if (s > 0) {
    louvre::along(out, {x0, Z1}, {x0, Z0}, inner == x0 ? parvis : plainWall);
    louvre::along(out, {x1, Z0}, {x1, Z1}, plainWall);
  } else {
    louvre::along(out, {x1, Z0}, {x1, Z1}, inner == x1 ? parvis : plainWall);
    louvre::along(out, {x0, Z1}, {x0, Z0}, plainWall);
  }
  // the roof and the attic that stands back on it, the lights in it (the aerial's)
  block(out, x0, x1, Z0, Z1, TOP - 0.1, TOP, LEAD);
  block(out, x0 + 7, x1 - 7, Z0 + 9, Z1 - 9, TOP, TOP + 4.6, STONE);
  block(out, x0 + 6.8, x1 - 6.8, Z0 + 8.8, Z1 - 8.8, TOP + 4.6, TOP + 5, TRIM);
  block(out, x0 + 12, x1 - 12, Z0 + 14, Z1 - 14, TOP + 5, TOP + 5.3, shade(GLASS, 1.8));
}

// palais-chaillot.ts:157 An end pavilion: x0..x1, z0..z1 (z0 to the gardens), four square columns over a high base, flat.
inline void endPavilion(MeshBuilder& out, double x0, double x1, double z0, double z1) {
  const double TOP = 5;
  block(out, x0, x1, z0 + 2.4, z1, LOW, TOP, STONE);
  block(out, x0 - 0.1, x1 + 0.1, z0, z1, -16, -14.4, TRIM);
  block(out, x0, x1, z0, z0 + 2.4, LOW, -16, STONE);
  const double w = x1 - x0;
  for (int i = 0; i < 4; i++) {
    const double x = x0 + (w * ((double)i + 0.5)) / 4;
    block(out, x - 1.15, x + 1.15, z0 + 0.1, z0 + 2.3, -14.4, 2.7, TRIM);
  }
  // the dark wall behind the columns, the entablature, the lid
  block(out, x0 + 0.5, x1 - 0.5, z0 + 2.3, z0 + 2.45, -14.4, 2.7, GLASS);
  block(out, x0 - 0.2, x1 + 0.2, z0, z1, 2.7, TOP, TRIM);
  block(out, x0, x1, z0 + 0.5, z1 - 0.5, TOP, TOP + 0.1, LEAD);
}

}  // namespace palais_chaillot_ts

namespace palais_chaillot {
using namespace palais_chaillot_ts;

// palais-chaillot.ts:168 export function palaisChaillot(out): the Palais de Chaillot, its two heads, galleries and end pavilions.
inline void palaisChaillot(MeshBuilder& out) {
  head(out, 27.5, 70, 27.5);
  head(out, -70, -27.5, -27.5);
  // north-east: garden line and street line, both walked from the head out (the garden is on the right)
  chaillotGallery(out, {{70, -21.6}, {116.3, -26.4}, {148, -37.4}, {162, -47.5}, {172.5, -59.6}, {177.9, -76.7}, {178, -93.6}},
          {{70, 7.4}, {121.6, 1.1}, {147, -6.3}, {165.3, -15}, {182.8, -27.2}, {194.6, -40.8}, {202.2, -55.7}, {206.2, -74.2}}, true);
  // south-west, the same out the other way: walked from the head the garden is on the left
  chaillotGallery(out, {{-70.3, -21.2}, {-108.5, -24.9}, {-140.5, -35.1}, {-162.5, -48.3}, {-171.9, -58.8}, {-177, -72.1}, {-179.4, -96.9}},
          {{-70.5, 13.5}, {-108.1, 3.4}, {-133.7, -2}, {-157.1, -12.3}, {-179.2, -25.4}, {-195, -40.8}, {-205.2, -67.5}}, false);
  endPavilion(out, 178, 212.5, -100.4, -73.6);
  endPavilion(out, -213.5, -179, -102, -72);
}

}  // namespace palais_chaillot
}  // namespace geo
