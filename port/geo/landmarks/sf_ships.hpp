// landmarks/sf/ships.ts — balclutha, caThayer, eureka, hercules, alma, santaRosa, sfBelle, jeremiahOBrien. Line-by-line;
// `// ships.ts:N` tags. File-local names in geo::sf_ships_ts (the TS class Ship is a struct here).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "golden_gate.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_ships_ts {

constexpr Rgb BLACK{0.10, 0.10, 0.11};  // :23
constexpr Rgb WHITE{0.90, 0.89, 0.85};
constexpr Rgb BUFF{0.78, 0.66, 0.44};
constexpr Rgb DECK{0.56, 0.47, 0.36};
constexpr Rgb GREY{0.48, 0.50, 0.50};
constexpr Rgb RED{0.55, 0.12, 0.10};
constexpr Rgb SPAR{0.30, 0.24, 0.18};

struct HullBand { double y0, y1; Rgb c; };

// ships.ts:34 class Ship — a ship's own frame: u along (stern -L ... bow +L), v across, y up
struct Ship {
  double L, B;
  MeshBuilder& out;
  bool alongX;
  Ship(MeshBuilder& o, const Fit& fit, double length, double beamW) : out(o) {  // :39
    alongX = fit.hx >= fit.hz;
    const double fl = jsMax(fit.hx, fit.hz) * 2;
    const double fb = jsMin(fit.hx, fit.hz) * 2;
    L = (fl > length * 0.6 && fl < length * 1.5 ? fl : length) / 2;
    B = (fb > beamW * 0.5 && fb < beamW * 2 ? fb : beamW) / 2;
  }
  V3 p(double u, double y, double v) const { return alongX ? V3{u, y, v} : V3{v, y, u}; }  // :48
  void box(double u, double y, double v, double hu, double hy, double hv, const Rgb& c, double tag = 0) {  // :49
    if (alongX) geo::box(out, u, y, v, hu, hy, hv, c, tag);
    else geo::box(out, v, y, u, hv, hy, hu, c, tag);
  }
  void pole(double u, double v, double y0, double y1, double r, const Rgb& c, double tag = 0, double r1 = -1) {  // :55
    if (r1 < 0) r1 = r;
    const V3 q = p(u, 0, v);
    prism(out, q[0], q[2], y0, y1, r, 8, c, tag, r1);
  }
  // ships.ts:61 hull
  void hull(double free, const Rgb& side, const Rgb& deck, const HullBand* band, double bluff = 0.3) {
    struct UV { double u, v; };
    std::vector<UV> ring;
    const int n = 10;
    for (int i = 0; i <= n; i++) { const double t = (double)i / n; ring.push_back({L * (1 - bluff) + L * bluff * jsSin((t * M_PI) / 2), -B * jsCos((t * M_PI) / 2)}); }  // :67
    for (int i = n - 1; i >= 0; i--) { const double t = (double)i / n; ring.push_back({L * (1 - bluff) + L * bluff * jsSin((t * M_PI) / 2), B * jsCos((t * M_PI) / 2)}); }
    for (int i = 0; i <= n; i++) { const double a = ((double)i / n) * M_PI; ring.push_back({-L + B * 0.6 * (1 - jsSin(a)), B * jsCos(a)}); }  // :70
    Ring pts;
    for (const UV& q : ring) { const V3 xyz = p(q.u, 0, q.v); pts.push_back({xyz[0], xyz[2]}); }
    double a2 = 0;  // :73
    for (size_t i = 0; i < pts.size(); i++) { const P2 a = pts[i]; const P2 b = pts[(i + 1) % pts.size()]; a2 += a.x * b.z - b.x * a.z; }
    Ring r = pts;
    if (!(a2 >= 0)) std::reverse(r.begin(), r.end());
    const double metal = surfaceTag("metal");
    TowerFace f; f.kind = FaceKind::blank; f.wall = side; f.material = "metal";
    faceBand(out, r, -1.5, free, f);
    if (band) {
      Ring r2;
      for (const P2& q : r) r2.push_back({q.x * 1.004, q.z * 1.004});
      TowerFace g; g.kind = FaceKind::blank; g.wall = band->c; g.material = "metal";
      faceBand(out, r2, band->y0, band->y1, g);
    }
    capPolygon(out, r, free, deck, metal);
  }
  // ships.ts:83 squareMast
  void squareMast(double u, double y0, double h, int yards, double span) {
    pole(u, 0, y0, y0 + h, 0.35, SPAR, 0, 0.12);
    for (int k = 0; k < yards; k++) {
      const double y = y0 + h * (0.3 + (0.62 * k) / jsMax(1, yards - 1));
      const double w = span * (1 - 0.13 * k);
      box(u, y, 0, 0.12, 0.12, w, SPAR);
      box(u + 0.12, y - 0.25, 0, 0.18, 0.22, w * 0.92, {0.86, 0.83, 0.74});
    }
  }
  // ships.ts:94 schoonerMast
  void schoonerMast(double u, double y0, double h, double boom) {
    pole(u, 0, y0, y0 + h, 0.3, SPAR, 0, 0.1);
    const V3 b0 = p(u, y0 + 2.2, 0), b1 = p(u - boom, y0 + 2.4, 0);
    gg::beam(out, b0, b1, 0.18, 0.18, SPAR);
    const V3 g0 = p(u, y0 + h * 0.62, 0), g1 = p(u - boom * 0.8, y0 + h * 0.7, 0);
    gg::beam(out, g0, g1, 0.15, 0.15, SPAR);
  }
  // ships.ts:101 bowsprit
  void bowsprit(double len, double y) { gg::beam(out, p(L - 1, y, 0), p(L + len, y + len * 0.25, 0), 0.25, 0.25, SPAR); }
  // ships.ts:105 stay
  void stay(double u0, double y0, double u1, double y1) { gg::beam(out, p(u0, y0, 0), p(u1, y1, 0), 0.05, 0.05, {0.2, 0.18, 0.16}, false); }
};

// ships.ts:112 balclutha
inline void balclutha(MeshBuilder& out, const Fit& fit) {
  Ship s(out, fit, 78, 12);
  const double F = 6;
  const HullBand hb{F - 1.4, F - 0.6, WHITE};
  s.hull(F, BLACK, DECK, &hb, 0.28);
  s.box(-s.L + 8, F + 1.2, 0, 6, 1.2, s.B * 0.7, WHITE, surfaceTag("metal"));
  const double masts[3][2] = {{s.L * 0.5, 44}, {0, 46}, {-s.L * 0.45, 38}};  // :116
  for (const auto& m : masts) s.squareMast(m[0], F, m[1], 5, s.B * 1.5);
  s.bowsprit(14, F + 1);
  s.stay(s.L + 13, F + 4, s.L * 0.5, F + 40);
  s.stay(s.L * 0.5, F + 42, 0, F + 44);
  s.stay(0, F + 44, -s.L * 0.45, F + 36);
}

// ships.ts:125 caThayer
inline void caThayer(MeshBuilder& out, const Fit& fit) {
  Ship s(out, fit, 47, 11);
  const double F = 4;
  const HullBand hb{F - 0.5, F, WHITE};
  s.hull(F, {0.12, 0.17, 0.14}, DECK, &hb, 0.35);
  s.box(-s.L + 6, F + 1.0, 0, 4, 1.0, s.B * 0.6, WHITE);
  for (double u : {s.L * 0.45, 0.0, -s.L * 0.45}) s.schoonerMast(u, F, 32, 11);
  s.bowsprit(12, F + 0.8);
  s.stay(s.L + 11, F + 3.5, s.L * 0.45, F + 30);
}

// ships.ts:136 eureka
inline void eureka(MeshBuilder& out, const Fit& fit) {
  Ship s(out, fit, 91, 13);
  const double F = 2.5;
  s.hull(F, WHITE, {0.4, 0.38, 0.36}, nullptr, 0.15);
  s.box(0, F + 2.0, 0, s.L * 0.86, 2.0, s.B * 0.92, WHITE);
  s.box(0, F + 2.4, 0, s.L * 0.86 + 0.05, 0.6, s.B * 0.92 + 0.05, {0.25, 0.27, 0.3});
  s.box(0, F + 5.6, 0, s.L * 0.72, 1.6, s.B * 0.78, WHITE);
  s.box(0, F + 5.9, 0, s.L * 0.72 + 0.05, 0.5, s.B * 0.78 + 0.05, {0.25, 0.27, 0.3});
  for (int e : {-1, 1}) s.box(e * s.L * 0.62, F + 8.4, 0, 2.2, 1.2, 2.6, WHITE);  // :145
  for (int v : {-1, 1}) s.box(0, F + 2.6, v * (s.B + 2.2), 6.5, 3.6, 2.2, WHITE);
  s.box(-4, F + 11, 0, 0.4, 3.5, 2.8, BLACK);
  s.box(-4, F + 14.3, 0, 5, 0.35, 0.35, BLACK);
  s.pole(6, 0, F + 7.2, F + 20, 1.1, BLACK);
}

// ships.ts:156 hercules
inline void hercules(MeshBuilder& out, const Fit& fit) {
  Ship s(out, fit, 41, 8);
  const double F = 3;
  const HullBand hb{F - 0.5, F, RED};
  s.hull(F, BLACK, DECK, &hb, 0.35);
  s.box(-1, F + 1.6, 0, s.L * 0.45, 1.6, s.B * 0.62, BUFF);
  s.box(s.L * 0.25, F + 4.0, 0, 2.6, 1.0, s.B * 0.55, WHITE);
  s.pole(-2, 0, F + 3.2, F + 12, 0.9, BUFF);
  s.pole(-2, 0, F + 12, F + 13.4, 0.92, BLACK);
  s.pole(s.L * 0.55, 0, F, F + 14, 0.15, SPAR);
}

// ships.ts:168 alma
inline void alma(MeshBuilder& out, const Fit& fit) {
  Ship s(out, fit, 18, 6.8);
  const double F = 1.4;
  const HullBand hb{F - 0.3, F, WHITE};
  s.hull(F, {0.30, 0.22, 0.16}, DECK, &hb, 0.12);
  s.box(-s.L + 3, F + 0.8, 0, 1.6, 0.8, 1.6, WHITE);
  s.schoonerMast(s.L * 0.45, F, 20, 7);
  s.schoonerMast(-s.L * 0.15, F, 19, 7);
  s.bowsprit(5, F + 0.6);
}

// ships.ts:179 santaRosa
inline void santaRosa(MeshBuilder& out, const Fit& fit) {
  Ship s(out, fit, 78, 19);
  const double F = 2.2;
  const HullBand hb{0, 0.8, {0.3, 0.32, 0.35}};
  s.hull(F, WHITE, {0.4, 0.38, 0.36}, &hb, 0.12);
  s.box(0, F + 2.1, 0, s.L * 0.88, 2.1, s.B * 0.95, WHITE);
  s.box(0, F + 2.6, 0, s.L * 0.88 + 0.05, 0.7, s.B * 0.95 + 0.05, {0.24, 0.27, 0.3});
  s.box(0, F + 5.8, 0, s.L * 0.7, 1.6, s.B * 0.82, WHITE);
  s.box(0, F + 6.1, 0, s.L * 0.7 + 0.05, 0.55, s.B * 0.82 + 0.05, {0.24, 0.27, 0.3});
  for (int e : {-1, 1}) s.box(e * s.L * 0.55, F + 8.6, 0, 2.4, 1.2, 3.2, WHITE);  // :190
  s.pole(0, 0, F + 7.4, F + 14, 1.3, WHITE);
  s.pole(0, 0, F + 14, F + 15, 1.32, BLACK);
}

// ships.ts:195 sfBelle
inline void sfBelle(MeshBuilder& out, const Fit& fit) {
  Ship s(out, fit, 80, 18);
  const double F = 2;
  const HullBand hb{0, 0.6, RED};
  s.hull(F, WHITE, {0.4, 0.38, 0.36}, &hb, 0.25);
  const double decks[3][2] = {{0.86, 0.95}, {0.78, 0.86}, {0.55, 0.62}};  // :200
  for (int k = 0; k < 3; k++) {
    const double lu = decks[k][0], lv = decks[k][1];
    const double y = F + k * 3.2;
    s.box(-2, y + 1.5, 0, s.L * lu, 1.5, s.B * lv, WHITE);
    s.box(-2, y + 1.6, 0, s.L * lu + 0.05, 0.6, s.B * lv + 0.05, {0.24, 0.27, 0.3});
    s.box(-2, y + 3.1, 0, s.L * lu + 0.4, 0.1, s.B * lv + 0.4, WHITE);
  }
  for (int v : {-1, 1}) { s.pole(s.L * 0.45, v * 3, F + 9, F + 21, 0.7, BLACK); s.pole(s.L * 0.45, v * 3, F + 21, F + 21.8, 1.1, BLACK); }  // :209
  s.box(s.L * 0.4, F + 11.5, 0, 2.4, 1.3, 3.4, WHITE);
  s.box(-s.L - 2.5, F + 2.5, 0, 2.5, 3.5, s.B * 0.7, RED);
  for (int k = 0; k < 6; k++) s.box(-s.L - 2.5, F + 2.5, 0, 0.12, 3.6, s.B * 0.72, {0.4, 0.08, 0.06});
}

// ships.ts:217 jeremiahOBrien
inline void jeremiahOBrien(MeshBuilder& out, const Fit& fit) {
  Ship s(out, fit, 135, 17);
  const double F = 8;
  const HullBand hb{-0.2, 0.8, RED};
  s.hull(F, GREY, {0.36, 0.34, 0.3}, &hb, 0.22);
  s.box(s.L - 10, F + 1.2, 0, 9, 1.2, s.B * 0.8, GREY);
  s.box(-s.L + 9, F + 1.4, 0, 8, 1.4, s.B * 0.85, GREY);
  s.box(0, F + 3, 0, 12, 3, s.B * 0.85, {0.84, 0.84, 0.8});
  s.box(1, F + 7.2, 0, 8, 1.2, s.B * 0.7, {0.84, 0.84, 0.8});
  s.box(3, F + 9.6, 0, 4, 1.2, s.B * 0.55, {0.84, 0.84, 0.8});
  s.pole(-6, 0, F + 6, F + 15, 1.6, GREY);
  s.pole(-6, 0, F + 15, F + 16, 1.62, BLACK);
  for (double u : {s.L * 0.55, s.L * 0.22, -s.L * 0.4}) {  // :232
    s.pole(u, 0, F, F + 22, 0.4, GREY);
    s.box(u, F + 12, 0, 0.3, 0.3, 2.8, GREY);
    for (int d : {-1, 1}) gg::beam(out, s.p(u, F + 1.5, 0), s.p(u + d * 10, F + 9, 0), 0.22, 0.22, GREY);
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "balclutha") balclutha(out, f);
  else if (k == "caThayer") caThayer(out, f);
  else if (k == "eureka") eureka(out, f);
  else if (k == "hercules") hercules(out, f);
  else if (k == "alma") alma(out, f);
  else if (k == "santaRosa") santaRosa(out, f);
  else if (k == "sfBelle") sfBelle(out, f);
  else if (k == "jeremiahOBrien") jeremiahOBrien(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) {
  return k == "balclutha" || k == "caThayer" || k == "eureka" || k == "hercules" || k == "alma" || k == "santaRosa" || k == "sfBelle" || k == "jeremiahOBrien";
}

}  // namespace sf_ships_ts
}  // namespace geo
