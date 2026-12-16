// landmarks/paris/protestant.ts — The American Church in Paris (way/69049385). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace eglise_americaine_ts {
using enframe::EN;
using protestant_ts::gothicWindow;
using protestant_ts::ogive;

constexpr std::array<EN, 15> AC_RING = {EN{-2.2, -16.6}, EN{6.1, -16.4}, EN{7.1, -16.4}, EN{10.2, -11}, EN{12.2, -11}, EN{11.9, -1.4}, EN{11.3, 20.2},
  EN{3.9, 19.9}, EN{-4.9, 19.9}, EN{-4.9, 11.7}, EN{-12.9, 11.5}, EN{-13, 19.4}, EN{-12.9, 13.1}, EN{-4.7, -1.3}, EN{-3.2, -14.7}};   // protestant.ts:139
constexpr std::array<EN, 8> AC_NAVE = {EN{-2.2, -16.6}, EN{7.1, -16.4}, EN{10.2, -11}, EN{12.2, -11}, EN{11.7, 20}, EN{-4.9, 20}, EN{-4.8, -1.3}, EN{-3.2, -14.7}};   // protestant.ts:141 the nave and quai front block
constexpr double AC_TOWER[4] = {-13, -4.9, 11.5, 19.6};   // protestant.ts:142 tower footprint: e0 e1 n0 n1
const Rgb AC_STONE = {0.74, 0.68, 0.55};       // protestant.ts:143 pale buff ashlar
const Rgb AC_BRICK = {0.55, 0.30, 0.22};       // protestant.ts:144
const Rgb AC_SLATE = {0.30, 0.31, 0.34};       // protestant.ts:145
const Rgb AC_COPPER = {0.36, 0.60, 0.50};      // protestant.ts:146 the green spire
const Rgb AC_GLASS = {0.13, 0.16, 0.22};       // protestant.ts:147
const Rgb AC_DOOR = {0.45, 0.28, 0.13};        // protestant.ts:148
constexpr double AC_EAVE = 17.0;               // protestant.ts:149 nave wall top
constexpr double AC_RISE = 7.5;                // protestant.ts:150 roof ridge above the eaves
constexpr double AC_BAY = 6.4;                 // protestant.ts:151 buttress / window bay along the nave
constexpr double AC_BUTT_OUT = 0.9;            // protestant.ts:152 buttress projection
constexpr double AC_BUTT_W = 1.0;              // protestant.ts:153 buttress width
constexpr double AC_WIN_W = 2.4;               // protestant.ts:154 nave window width
constexpr double AC_WIN_Y = 4.5;               // protestant.ts:155 nave window sill
constexpr double AC_WIN_H = 9.5;               // protestant.ts:156 nave window height to the apex
constexpr double AC_BRICK_Y = 9.0;             // protestant.ts:157 brick below this height on the nave walls, stone above
constexpr double AC_TOWER_STONE = 27.0;        // protestant.ts:158 top of the belfry stage (parapet)
constexpr double AC_TOWER_BELFRY = 17.0;       // protestant.ts:159 where the plain shaft ends and the belfry begins
constexpr double AC_SPIRE_H = 36.0;            // protestant.ts:160 the spire's height above the parapet
constexpr double AC_SPIRE_R = 3.6;             // protestant.ts:161 its base radius
constexpr double AC_FACADE_WIN_W = 6.0;        // protestant.ts:162
constexpr double AC_FACADE_WIN_Y = 7.5;        // protestant.ts:163
constexpr double AC_FACADE_WIN_H = 12.0;       // protestant.ts:164
constexpr double AC_PORTAL_W = 3.4;            // protestant.ts:165
constexpr double AC_PORTAL_H = 6.8;            // protestant.ts:166

}  // namespace eglise_americaine_ts

// protestant.ts:191 egliseAmericaine
inline void egliseAmericaine(MeshBuilder& out, const Fit& fit) {
  using namespace eglise_americaine_ts;
  const enframe::Frame F = enframe::registerRing(std::vector<EN>(AC_RING.begin(), AC_RING.end()), fit);
  enframe::Tools T = enframe::tools(out, F);
  const Rgb stone = AC_STONE, brick = AC_BRICK;
  auto rect = [](double e0, double e1, double n0, double n1) -> std::vector<EN> { return {{e0, n0}, {e1, n0}, {e1, n1}, {e0, n1}}; };
  auto loc = [&](double e, double n, double h) -> V3 { return F.p(e, n, h); };
  auto ringOf = [](const std::array<EN, 8>& r, double dx0, double dx1, double mid) -> std::vector<EN> {   // (AC_NAVE.map with a nudge either side of mid)
    std::vector<EN> o;
    for (const EN& p : r) o.push_back({p[0] + (p[0] > mid ? dx1 : dx0), p[1]});
    return o;
  };
  const std::vector<EN> navRing(AC_NAVE.begin(), AC_NAVE.end());

  // protestant.ts:198 nave and quai front: brick below, a stone cornice band above, slate hipped roof
  const double ne0 = -4.9, ne1 = 12.2, nmid = (ne0 + ne1) / 2;
  T.prism(navRing, 0, AC_BRICK_Y, brick, std::nullopt, 1.1);
  T.prism(ringOf(AC_NAVE, -0.12, 0.12, nmid), AC_BRICK_Y, AC_EAVE, stone, std::nullopt, 2.2);
  T.prism(ringOf(AC_NAVE, -0.3, 0.3, nmid), AC_EAVE - 0.5, AC_EAVE, enframe::tone(stone, 1.06), enframe::tone(stone, 0.9));
  const double ns = -16.6 + (ne1 - ne0) / 2, nn = 20.0, rid = AC_EAVE + AC_RISE;
  T.poly({{ne0, -16.6, AC_EAVE}, {ne0, nn, AC_EAVE}, {nmid, nn, rid}, {nmid, ns, rid}}, AC_SLATE, {-0.6, 0, 0.8});
  T.poly({{ne1, nn, AC_EAVE}, {ne1, -16.6, AC_EAVE}, {nmid, ns, rid}, {nmid, nn, rid}}, AC_SLATE, {0.6, 0, 0.8});
  T.poly({{ne1, -16.6, AC_EAVE}, {ne0, -16.6, AC_EAVE}, {nmid, ns, rid}}, enframe::tone(AC_SLATE, 0.92), {0, -0.6, 0.8});
  T.poly({{ne0, nn, AC_EAVE}, {ne1, nn, AC_EAVE}, {nmid, nn, rid}}, stone, {0, 1, 0});                      // the quai gable, in stone
  T.poly({{ne0 - 0.3, nn + 0.12, AC_EAVE}, {ne1 + 0.3, nn + 0.12, AC_EAVE}, {nmid, nn + 0.12, rid + 0.4}}, enframe::tone(stone, 0.96), {0, 1, 0});

  // protestant.ts:210 buttresses and windows down the east and west walls
  struct Side { double e; EN nrm; double n0, n1; };
  const std::vector<Side> sides = {{12.2, {1, 0}, -10.5, 19.5}, {-4.9, {-1, 0}, 0.5, 11.3}};
  for (const Side& s : sides) {
    const double bays = jsMax(1, jsRound((s.n1 - s.n0) / AC_BAY)), bl = (s.n1 - s.n0) / bays;
    for (int i = 0; i <= bays; i++) {
      const double n = s.n0 + i * bl, e0 = jsMin(s.e, s.e + s.nrm[0] * AC_BUTT_OUT), e1 = jsMax(s.e, s.e + s.nrm[0] * AC_BUTT_OUT);
      T.prism(rect(e0, e1, n - AC_BUTT_W / 2, n + AC_BUTT_W / 2), 0, AC_EAVE + 0.8, enframe::tone(stone, 0.97), enframe::tone(stone, 0.9));
      const V3 p = loc(s.e + s.nrm[0] * AC_BUTT_OUT * 0.5, n, AC_EAVE + 0.8);
      pinnacle(out, p[0], p[2], p[1], 3.2, AC_BUTT_W * 0.9, stone);
    }
    for (int i = 0; i < bays; i++) gothicWindow(T, {s.e, s.n0 + (i + 0.5) * bl}, {0, 1}, s.nrm, AC_WIN_Y, AC_WIN_W, AC_WIN_H, 2, stone, AC_GLASS);
  }
  // protestant.ts:222 the south chamfers: a window on each cut corner and the apse end
  gothicWindow(T, {2.5, -16.6}, {1, 0}, {0, -1}, AC_WIN_Y, AC_WIN_W + 0.8, AC_WIN_H + 1, 3, stone, AC_GLASS);
  gothicWindow(T, {8.65, -13.7}, {0.7, 0.71}, {0.71, -0.7}, AC_WIN_Y, AC_WIN_W, AC_WIN_H, 2, stone, AC_GLASS);

  // protestant.ts:226 the quai front: corner buttresses, the great window over the pointed, crocketed portal, a cross on the gable
  for (double e : {ne0 + 0.3, ne1 - 0.1}) {
    T.prism(rect(e - 0.7, e + 0.7, nn, nn + AC_BUTT_OUT), 0, AC_EAVE + 1.2, enframe::tone(stone, 0.97), enframe::tone(stone, 0.9));
    const V3 p = loc(e, nn + 0.4, AC_EAVE + 1.2);
    pinnacle(out, p[0], p[2], p[1], 3.6, 1.1, stone);
  }
  gothicWindow(T, {nmid, nn}, {1, 0}, {0, 1}, AC_FACADE_WIN_Y, AC_FACADE_WIN_W, AC_FACADE_WIN_H, 3, stone, AC_GLASS);
  ogive(T, {nmid, nn}, {1, 0}, {0, 1}, 0, AC_PORTAL_W + 1.4, AC_PORTAL_H + 1.2, enframe::tone(stone, 1.08), 0.08);
  ogive(T, {nmid, nn}, {1, 0}, {0, 1}, 0, AC_PORTAL_W, AC_PORTAL_H, AC_DOOR, 0.14);
  ogive(T, {nmid, nn}, {1, 0}, {0, 1}, AC_PORTAL_H * 0.62, AC_PORTAL_W * 0.8, AC_PORTAL_H * 0.38, enframe::tone(stone, 0.78), 0.18);   // the tympanum
  const V3 c = loc(nmid, nn + 0.3, rid + 0.4);
  box(out, c[0], c[1] + 0.8, c[2], 0.1, 0.8, 0.1, hex("#3c3c3c"), 0);
  box(out, c[0], c[1] + 1.1, c[2], 0.4, 0.1, 0.1, hex("#3c3c3c"), 0);

  // protestant.ts:240 the tower at the west end of the quai front: shaft, belfry with pairs of pointed openings, pinnacled parapet, green spire
  const double te0 = AC_TOWER[0], te1 = AC_TOWER[1], tn0 = AC_TOWER[2], tn1 = AC_TOWER[3];
  const EN tc = {(te0 + te1) / 2, (tn0 + tn1) / 2};
  const double tw = te1 - te0;
  T.prism(rect(te0, te1, tn0, tn1), 0, AC_TOWER_BELFRY, stone, std::nullopt, 2.2);
  T.prism(rect(te0 - 0.15, te1 + 0.15, tn0 - 0.15, tn1 + 0.15), AC_TOWER_BELFRY - 0.5, AC_TOWER_BELFRY, enframe::tone(stone, 1.06), enframe::tone(stone, 0.92));   // string course
  T.prism(rect(te0 - 0.1, te1 + 0.1, tn0 - 0.1, tn1 + 0.1), AC_TOWER_BELFRY, AC_TOWER_STONE, enframe::tone(stone, 1.03), std::nullopt, 2.2);
  T.prism(rect(te0 - 0.45, te1 + 0.45, tn0 - 0.45, tn1 + 0.45), AC_TOWER_STONE - 1.0, AC_TOWER_STONE, enframe::tone(stone, 1.06), enframe::tone(stone, 0.85));        // the parapet band
  struct Face2 { EN c, u, nrm; };
  const std::vector<Face2> faces = {
    {{tc[0], tn1 + 0.1}, {1, 0}, {0, 1}}, {{tc[0], tn0 - 0.1}, {-1, 0}, {0, -1}},
    {{te0 - 0.1, tc[1]}, {0, -1}, {-1, 0}}, {{te1 + 0.1, tc[1]}, {0, 1}, {1, 0}}};
  for (const Face2& f : faces) {
    for (double k : {-1.0, 1.0}) {
      const EN c = {f.c[0] + f.u[0] * k * tw * 0.21, f.c[1] + f.u[1] * k * tw * 0.21};
      gothicWindow(T, c, f.u, f.nrm, AC_TOWER_BELFRY + 2.2, 1.7, 6.2, 1, stone, AC_GLASS);
    }
    gothicWindow(T, f.c, f.u, f.nrm, 6.5, 2.0, 7.0, 1, stone, AC_GLASS);                    // the shaft's lancet
  }
  for (const EN& corner : {EN{te0, tn0}, EN{te1, tn0}, EN{te0, tn1}, EN{te1, tn1}}) {
    const double e = corner[0], n = corner[1];
    T.prism(rect(e - 0.55, e + 0.55, n - 0.55, n + 0.55), 0, AC_TOWER_STONE + 0.6, enframe::tone(stone, 0.96), enframe::tone(stone, 0.9));   // corner buttresses
    const V3 p = loc(e, n, AC_TOWER_STONE + 0.6);
    pinnacle(out, p[0], p[2], p[1], 4.8, 1.2, stone);
  }
  const V3 sp = loc(tc[0], tc[1], AC_TOWER_STONE);
  prism(out, sp[0], sp[2], sp[1], sp[1] + AC_SPIRE_H * 0.78, AC_SPIRE_R, 8, AC_COPPER, 0, AC_SPIRE_R * 0.30);
  prism(out, sp[0], sp[2], sp[1] + AC_SPIRE_H * 0.78, sp[1] + AC_SPIRE_H, AC_SPIRE_R * 0.30, 8, AC_COPPER, 0, 0.12);
  box(out, sp[0], sp[1] + AC_SPIRE_H + 0.9, sp[2], 0.08, 1.0, 0.08, hex("#3c3c3c"), 0);
  box(out, sp[0], sp[1] + AC_SPIRE_H + 1.4, sp[2], 0.35, 0.08, 0.08, hex("#3c3c3c"), 0);
}

}  // namespace geo
