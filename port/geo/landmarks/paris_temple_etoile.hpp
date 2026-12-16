// landmarks/paris/protestant.ts — Temple de l'Étoile (Protestant temple, Paris). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace temple_etoile_ts {
using enframe::EN;
using enframe::tone;
using protestant_ts::ogive;
using protestant_ts::gothicWindow;

// protestant.ts:277 the OSM plan, shifted by (+3290, -1822) as the TS .map does
inline std::vector<EN> etRingRaw() {
  const std::vector<EN> raw = {{-3289.7, 1845.6}, {-3293.8, 1847.1}, {-3296.4, 1841.9}, {-3301.8, 1844.7}, {-3307.9, 1832.3}, {-3311.5, 1824.9}, {-3307.5, 1822.7},
    {-3305.6, 1826.3}, {-3298.2, 1822.7}, {-3299.9, 1819.1}, {-3302.6, 1820.3}, {-3305.0, 1815.6}, {-3307.1, 1816.6}, {-3310.7, 1809.0}, {-3293.0, 1800.5},
    {-3282.5, 1822.0}, {-3276.0, 1818.8}, {-3273.7, 1817.4}, {-3272.9, 1819.6}, {-3271.7, 1819.2}, {-3268.6, 1828.5}, {-3272.9, 1830.3}, {-3278.8, 1833.3},
    {-3278.1, 1837.3}, {-3277.9, 1837.9}, {-3284.5, 1840.3}, {-3283.0, 1843.3}};
  std::vector<EN> o;
  for (const EN& p : raw) o.push_back({p[0] + 3290, p[1] - 1822});
  return o;
}
inline const std::vector<EN>& ET_RING() { static const std::vector<EN> r = etRingRaw(); return r; }
inline EN ET_FRONT0() { return ET_RING()[13]; }   // protestant.ts:281 the avenue edge, left end to right end
inline EN ET_FRONT1() { return ET_RING()[14]; }
const Rgb ET_STONE = {0.74, 0.69, 0.58};    // protestant.ts:282 pale buff limestone
const Rgb ET_SLATE = {0.30, 0.31, 0.34};    // protestant.ts:283
const Rgb ET_GLASS = {0.34, 0.40, 0.55};    // protestant.ts:284 the great window, pale milky glass
const Rgb ET_DARK = {0.12, 0.13, 0.14};     // protestant.ts:285
const Rgb ET_DOOR = {0.38, 0.42, 0.38};     // protestant.ts:286 the grey-green glazed doors
constexpr double ET_SX = 0.0195;            // protestant.ts:287 metres per pixel across b.jpg
constexpr double ET_SY = 0.0165;            // protestant.ts:288 and up it (the photograph stretches upward)
constexpr double ET_X0 = 10;                // protestant.ts:289 pixel column of the front's left edge
constexpr double ET_GY = 1742;              // protestant.ts:290 pixel row of the pavement
constexpr double ET_MARGIN = 0.75;          // protestant.ts:291 metres of party wall between the lot edge and the first pier
constexpr double ET_FRONT_D = 3.6;          // protestant.ts:292 depth of the front block (the three bays)
constexpr double ET_NAVE_L = 24.0;          // protestant.ts:293 the nave behind
constexpr double ET_SIDE_H = 9.0;           // protestant.ts:294 the flat-roofed halls on the rest of the OSM plan
constexpr double ET_ROOF_PX = 440;          // protestant.ts:295 pixel row where the nave gable starts
constexpr double ET_APEX_PX = 160;          // protestant.ts:296 its apex
constexpr double ET_CORNICE_PX = 1048;      // protestant.ts:297 the cornice over the lower storey
constexpr double ET_AISLE_PX = 745;         // protestant.ts:298 the low end of the aisles' stepped top
constexpr double ET_CROSS_H = 2.2;          // protestant.ts:299

}  // namespace temple_etoile_ts

// protestant.ts:301 templeEtoile
inline void templeEtoile(MeshBuilder& out, const Fit& fit) {
  using namespace temple_etoile_ts;
  const enframe::Frame F = enframe::registerRing(ET_RING(), fit);
  enframe::Tools T = enframe::tools(out, F);
  // protestant.ts:302 destructured prism/poly and the local helpers
  const Rgb stone = ET_STONE;
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0) {
    T.prism(ring, lo, hi, side, top, mottle);
  };
  const double dx = ET_FRONT1()[0] - ET_FRONT0()[0], dn = ET_FRONT1()[1] - ET_FRONT0()[1], FW = jsHypot({dx, dn});
  const EN UV = {dx / FW, dn / FW}, VV = {-UV[1], UV[0]}, NRM = {-VV[0], -VV[1]};   // along the front, into the lot, outward
  auto ENP = [&](double u, double v) -> EN { return {ET_FRONT0()[0] + u * UV[0] + v * VV[0], ET_FRONT0()[1] + u * UV[1] + v * VV[1]}; };
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {ENP(u0, v0), ENP(u1, v0), ENP(u1, v1), ENP(u0, v1)}; };
  auto U = [&](double px) -> double { return ET_MARGIN + (px - ET_X0) * ET_SX; };
  auto H = [&](double py) -> double { return (ET_GY - py) * ET_SY; };
  const V3 hintOut = {NRM[0], NRM[1], 0};
  auto fp = [&](double u, double y, double d = 0) -> V3 { const EN p = ENP(u, -d); return {p[0], p[1], y}; };
  const double eave = H(ET_ROOF_PX), apex = H(ET_APEX_PX), corn = H(ET_CORNICE_PX), aisle = H(ET_AISLE_PX);
  const double nU0 = U(245), nU1 = U(690), nMid = (nU0 + nU1) / 2;
  const double fU0 = ET_MARGIN, fU1 = U(935);
  auto pin = [&](double u, double v, double h, double ph, double w) {
    const EN e = ENP(u, v);
    const V3 q = F.p(e[0], e[1], h);
    pinnacle(out, q[0], q[2], q[1], ph, w, stone);
  };
  // protestant.ts:316 a front-facing stone band / pier: u0..u1, projecting `d`, from y0 to y1
  auto slab = [&](double u0, double u1, double d, double y0, double y1, double k = 1) {
    pr(rect(u0, u1, -d, 0.3), y0, y1, tone(stone, k), tone(stone, 0.95 * k));
  };
  auto round_ = [&](double u, double y, double r, double d, const Rgb& col) {
    std::vector<V3> pts;
    for (int i = 0; i < 20; i++) { const double a = (double(i) / 20) * protestant_ts::PI * 2; pts.push_back(fp(u + jsCos(a) * r, y + jsSin(a) * r, d)); }
    T.poly(pts, col, hintOut);
  };
  auto tri = [&](double ua, double ub, double y0, double y1, double d, const Rgb& col) {
    T.poly({fp(ua, y0, d), fp(ub, y0, d), fp((ua + ub) / 2, y1, d)}, col, hintOut);
  };
  auto arch = [&](double u, double y0, double w, double h, const Rgb& col, double d) {
    ogive(T, ENP(u, 0), UV, NRM, y0, w, h, col, d);
  };
  auto rl = [&](double u, double v, double y) -> V3 { const EN p = ENP(u, v); return {p[0], p[1], y}; };

  // protestant.ts:339 the flat-roofed halls on the whole OSM plan, then the front block and the nave on top
  pr(ET_RING(), 0, ET_SIDE_H, stone, Rgb{0.40, 0.40, 0.42}, 1.6);
  pr(rect(fU0, fU1, 0, ET_FRONT_D), 0, corn, stone, Rgb{0.40, 0.40, 0.42}, 1.1);
  for (const auto& ab : std::vector<std::array<double, 2>>{{10, 80}, {240, 330}, {630, 700}, {860, 935}}) slab(U(ab[0]), U(ab[1]), 0.35, 0, corn + 0.35, 0.97);   // the piers
  slab(fU0 - 0.1, fU1 + 0.1, 0.3, corn - 0.3, corn + 0.2, 1.06);                                                  // cornice
  slab(fU0, fU1, 0.15, 0.0, 0.7, 0.94);                                                                            // plinth

  // protestant.ts:350 aisles above the cornice: stepped blind arcade rising toward the nave, an outer pinnacle
  for (const auto& ad : std::vector<std::array<double, 3>>{{ET_X0 + 20, 245, 1}, {690, 915, -1}}) {
    const double a = ad[0], b = ad[1], dir = ad[2];
    const int steps = 4;
    const double ua = U(a), ub = U(b);
    for (int i = 0; i < steps; i++) {
      const double s0 = ua + (ub - ua) * (double(i) / steps), s1 = ua + (ub - ua) * (double(i + 1) / steps);
      const int k = dir > 0 ? i : steps - 1 - i;
      pr(rect(s0, s1, -0.05, ET_FRONT_D), corn, aisle + (H(660) - aisle) * (double(k) / (steps - 1)), tone(stone, 0.99), tone(stone, 0.9), 1.1);
      arch((s0 + s1) / 2, corn + 0.9, (s1 - s0) * 0.55, 2.6, tone(stone, 0.68), 0.08);
    }
    pin(dir > 0 ? U(a + 40) : U(b - 40), 0.4, aisle + 0.4, 3.4, 1.0);
  }
  // protestant.ts:361 balustrade bays at the foot of the aisles
  for (const auto& ab : std::vector<std::array<double, 2>>{{85, 235}, {705, 855}})
    for (int i = 0; i < 3; i++) {
      const double s = U(ab[0]) + (U(ab[1]) - U(ab[0])) * (double(i) / 3);
      arch(s + (U(ab[1]) - U(ab[0])) / 6, corn + 0.35, 0.9, 1.0, tone(stone, 0.6), 0.1);
    }

  // protestant.ts:367 the nave's gable and roof
  pr(rect(nU0, nU1, 0, ET_NAVE_L), corn, eave, stone, std::nullopt, 1.3);
  T.poly({fp(nU0, eave, 0.02), fp(nU1, eave, 0.02), fp(nMid, apex, 0.02)}, stone, hintOut);
  T.poly({fp(nU0 - 0.25, eave, 0.2), fp(nU1 + 0.25, eave, 0.2), fp(nMid, apex + 0.35, 0.2)}, tone(stone, 0.94), hintOut);   // projecting verge
  T.poly({rl(nU0 - 0.2, 0, eave), rl(nU0 - 0.2, ET_NAVE_L, eave), rl(nMid, ET_NAVE_L, apex), rl(nMid, 0, apex)}, ET_SLATE, {-UV[0] * 0.6, -UV[1] * 0.6, 0.8});
  T.poly({rl(nU1 + 0.2, ET_NAVE_L, eave), rl(nU1 + 0.2, 0, eave), rl(nMid, 0, apex), rl(nMid, ET_NAVE_L, apex)}, ET_SLATE, {UV[0] * 0.6, UV[1] * 0.6, 0.8});
  T.poly({rl(nU0, ET_NAVE_L, eave), rl(nU1, ET_NAVE_L, eave), rl(nMid, ET_NAVE_L, apex)}, stone, {VV[0], VV[1], 0});
  for (const double u : {nU0 + 0.1, nU1 - 0.1}) pin(u, 0.1, eave, 2.4, 0.9);                       // gable-foot pinnacles
  for (const auto& ab : std::vector<std::array<double, 2>>{{262, 316}, {636, 690}}) slab(U(ab[0]), U(ab[1]), 0.3, corn + 0.2, eave - 0.2, 0.96);   // pilasters either side of the window
  // protestant.ts:379 gable blind arcade, the rose, the cross
  for (int i = 0; i < 5; i++) {
    const double u = nMid + (i - 2) * 1.35, top = apex - 0.8 - std::fabs(i - 2) * 1.25;
    arch(u, eave + 0.6, 0.8, jsMax(1.0, top - eave - 0.6), tone(stone, 0.68), 0.06);
  }
  const double roseY = H(455);
  round_(nMid, roseY, 1.25, 0.08, tone(stone, 1.1)); round_(nMid, roseY, 0.95, 0.12, ET_DARK);
  pr(rect(nMid - 0.12, nMid + 0.12, 0.35, 0.65), apex + 0.2, apex + 0.2 + ET_CROSS_H, tone(stone, 1.0), tone(stone, 0.95));
  pr(rect(nMid - 0.6, nMid + 0.6, 0.38, 0.62), apex + 0.2 + ET_CROSS_H * 0.62, apex + 0.2 + ET_CROSS_H * 0.62 + 0.24, tone(stone, 1.0), tone(stone, 0.95));

  // protestant.ts:389 the great pointed window over the portal, with its drip-mould and a small balustrade
  const double gW = (570 - 375) * ET_SX, gU = U(472), gY0 = H(960), gH = H(630) - gY0;
  gothicWindow(T, ENP(gU, 0), UV, NRM, gY0, gW, gH, 3, stone, ET_GLASS);
  arch(gU, gY0 + gH - gW * 0.866 - 0.2, gW + 1.4, gW * 0.866 + 0.9, tone(stone, 1.05), 0.03);
  slab(gU - gW / 2 - 0.25, gU + gW / 2 + 0.25, 0.5, gY0 - 0.7, gY0 - 0.05, 1.04);
  for (int i = 0; i < 7; i++) arch(gU - gW / 2 + 0.2 + i * (gW - 0.4) / 6, gY0 - 0.6, 0.3, 0.5, tone(stone, 0.6), 0.52);

  // protestant.ts:396 the portal: a gable over the pointed archway, inscription band, trefoil lunette, glazed doors
  const double pU = U(470), pW = (590 - 350) * ET_SX, pApex = H(1245), gabY0 = H(1330), gabY1 = H(1090);
  tri(pU - (610 - 325) * ET_SX / 2, pU + (610 - 325) * ET_SX / 2, gabY0, gabY1, 0.28, tone(stone, 0.98));
  tri(pU - (610 - 325) * ET_SX / 2 + 0.55, pU + (610 - 325) * ET_SX / 2 - 0.55, gabY0 + 0.5, gabY1 - 0.7, 0.32, tone(stone, 0.8));
  arch(pU, 0, pW + 0.7, pApex + 0.3, tone(stone, 1.1), 0.36);
  arch(pU, 0, pW - 0.5, pApex - 0.4, tone(stone, 0.72), 0.40);
  const double dW = (545 - 400) * ET_SX, dTop = H(1470);
  T.poly({fp(pU - dW / 2, 0, 0.44), fp(pU + dW / 2, 0, 0.44), fp(pU + dW / 2, dTop, 0.44), fp(pU - dW / 2, dTop, 0.44)}, ET_DARK, hintOut);
  T.poly({fp(pU - dW / 2 - 0.1, dTop, 0.46), fp(pU + dW / 2 + 0.1, dTop, 0.46), fp(pU + dW / 2 + 0.1, dTop + 0.55, 0.46), fp(pU - dW / 2 - 0.1, dTop + 0.55, 0.46)}, tone(stone, 0.85), hintOut);   // inscription
  arch(pU, dTop + 0.75, dW - 0.3, 2.2, Rgb{0.25, 0.32, 0.5}, 0.47);                                      // the trefoil lunette
  round_(pU, H(1262), 0.28, 0.5, tone(stone, 1.0));                                                       // the cross in the gablet
  // protestant.ts:411 side doors under hoods, roundels, blind trefoil friezes
  for (const auto& abc : std::vector<std::array<double, 3>>{{110, 235, 180}, {715, 835, 765}}) {
    const double a = abc[0], b = abc[1], rc = abc[2];
    const double u = U((a + b) / 2), w = (b - a) * ET_SX;
    tri(u - w * 0.78, u + w * 0.78, H(1480), H(1355), 0.24, tone(stone, 1.0));
    arch(u, 0, w + 0.5, H(1455) + 0.4, tone(stone, 0.78), 0.28);
    arch(u, 0, w - 0.1, H(1455), ET_DOOR, 0.34);
    round_(U(rc), H(1235), 1.45, 0.08, tone(stone, 1.06)); round_(U(rc), H(1235), 1.05, 0.12, ET_DARK);
    for (int i = -1; i <= 1; i += 2) round_(U(rc) + i * 0.4, H(1235), 0.35, 0.16, tone(stone, 0.7));
    for (int i = -2; i <= 2; i++) arch(U(rc) + i * 0.75, H(1152), 0.55, 0.7, tone(stone, 0.65), 0.08);
  }
}

}  // namespace geo
