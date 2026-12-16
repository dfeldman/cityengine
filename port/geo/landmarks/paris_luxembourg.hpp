// landmarks/paris/palaces/luxembourg.ts — the Palais du Luxembourg. Line-by-line; `// luxembourg.ts:N`.
#pragma once
#include "paris_palaces_common.hpp"

namespace geo {
namespace luxembourg_ts {
using namespace palaces;

constexpr double HX = 59.3;   // luxembourg.ts:12 the design footprint: OSM relation 975955's box, turned 2 degrees
constexpr double HZ = 74.9;

// :187
inline void flag(MeshBuilder& out, double x, double y, double z, const Pal& p) {
  box(out, x, y - 1.6, z, 0.05, 1.6, 0.05, p.lead, FIXED);
  box(out, x + 0.3, y - 0.6, z, 0.3, 0.55, 0.02, {0.12, 0.22, 0.55}, FIXED);
  box(out, x + 0.9, y - 0.6, z, 0.3, 0.55, 0.02, {0.95, 0.95, 0.95}, FIXED);
  box(out, x + 1.5, y - 0.6, z, 0.3, 0.55, 0.02, {0.78, 0.13, 0.16}, FIXED);
}

// :36
inline void draw(MeshBuilder& out) {
  const Pal p = palette("#cdbd9b", "#4c5357");  // (top-25 audit, 2026-10-30: at #e2d1ad the south front clipped to cream and its rustication went)
  RangeOpts tall;
  tall.eaves = 23.6; tall.bay = 3.6; tall.win = 1.6; tall.rustic = 0.9; tall.quoins = true; tall.pediments = true;
  tall.storeys = {{0, 4.2, true, 1.2}, {8.3, 4.6, false, std::nullopt}, {15.9, 4.2, false, std::nullopt}};
  // ---- the six pavilions down the sides of the main body, and their steep roofs with the little pyramid caps
  auto pav = [&](double x0, double x1, double z0, double z1) {                       // :43
    range(out, x0, x1, z0, z1, p, tall);
    PavOpts po; po.top = 7.4; po.cap = 2.2;
    pavilionRoof(out, x0, x1, z0, z1, 23.6, 7.6, p, po);
    DormOpts d; d.round = true; d.set = 1.2;
    dormers(out, Face::mz, z0, x0 + 3, x1 - 3, 23.6, 6, p, d);
    dormers(out, Face::pz, z1, x0 + 3, x1 - 3, 23.6, 6, p, d);
  };
  for (const auto& zz : {std::array<double, 2>{-74.9, -53.8}, std::array<double, 2>{-43.5, -23.0}, std::array<double, 2>{-13.6, 6.8}}) {   // :49
    pav(-30.6, -10.2, zz[0], zz[1]);
    pav(38.5, 59.0, zz[0], zz[1]);
  }
  // the links between them, a little back from their outer faces
  for (const auto& xx : {std::array<double, 2>{-26.1, -10.2}, std::array<double, 2>{38.5, 54.3}}) {   // :54
    const double x0 = xx[0], x1 = xx[1];
    RangeOpts o = tall; o.eaves = 23.1; o.quoins = false; o.pediments = false; o.faces = std::vector<F>{x0 < 0 ? Face::mx : Face::px};
    range(out, x0, x1, -53.8, -43.5, p, o);
    hipRoof(out, x0, x1, -53.8, -43.5, 23.1, 3.7, p.slate);
  }
  // the old corps de logis across the court's head: two storeys and the mansard, its frontispiece with the clock
  {                                                                                  // :59
    RangeOpts o = tall; o.eaves = 20.1; o.quoins = false; o.faces = std::vector<F>{Face::pz}; o.storeys = std::vector<palaces::Storey>(tall.storeys.begin(), tall.storeys.begin() + 2);
    range(out, -26.0, 54.4, -25.3, -11.5, p, o);
  }
  mansard(out, -26.0, 54.4, -25.3, -11.5, 20.1, 4.4, 2.2, p.slate);
  { DormOpts d; d.set = 1.1; dormers(out, Face::pz, -11.5, -10, 38.5, 20.1, 4.5, p, d); }
  block(out, 7.6, 21.2, -12.4, -11.4, 0, 22.4, p.trim);
  pedimentOn(out, Face::pz, -11.4, 7.4, 21.4, 22.4, 3.0, 0.6, p.trim);
  clockOn(out, Face::pz, -11.4, 14.4, 19.6, 1.3, p);
  for (double t : {8.4, 20.4}) pairOn(out, Face::pz, -11.4, t, 0, 22.2, 0.42, p.trim, 1.2);
  // between the court and the garden front: the Senate's hemicycle (Gisors), its half-drum and glazed cone over the block that fills the middle of the palace
  block(out, -10.2, 38.5, -53.8, -25.3, 0, 21.4, p.deep);                            // :68
  const P2 hc{14.4, -33.2};
  const double R = 15;
  const int seg = 10;
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI + ((double)i / seg) * M_PI;
    const double a1 = M_PI + ((double)(i + 1) / seg) * M_PI;
    auto P = [&](double a, double r, double y) -> V3 { return {hc.x + jsCos(a) * r, y, hc.z + jsSin(a) * r}; };
    const double am = (a0 + a1) / 2;
    out.quad({{P(a0, R, 21.4), P(a1, R, 21.4), P(a1, R, 23.6), P(a0, R, 23.6)}}, {jsCos(am), 0, jsSin(am)}, UVQ, p.stone, FIXED);
    out.quad({{P(a0, R + 0.3, 23.6), P(a1, R + 0.3, 23.6), P(a1, 3.4, 27.2), P(a0, 3.4, 27.2)}}, {jsCos(am) * 0.5, 0.86, jsSin(am) * 0.5}, UVQ, p.slate, FIXED);
  }
  block(out, hc.x - R, hc.x + R, hc.z - 0.1, hc.z + 1.5, 21.4, 23.6, p.stone);
  prism(out, hc.x, hc.z - 1.5, 27.0, 28.2, 3.4, 12, {0.42, 0.52, 0.56}, FIXED, 2.6);   // the glazed lantern

  // ---- the GARDEN FRONT: Gisors' two-storey gallery between the corner pavilions, a terrace over it
  {                                                                                  // :84
    RangeOpts o; o.eaves = 16.4; o.bay = 4.0; o.win = 1.9; o.rustic = 0.9; o.faces = std::vector<F>{Face::mz}; o.pediments = true;
    o.storeys = {{0, 4.6, true, 1.0}, {7.8, 4.8, false, std::nullopt}};
    range(out, -10.2, 38.5, -62.7, -54.6, p, o);
  }
  { SideOpts so; so.sides = std::vector<F>{Face::mz}; terrace(out, -10.2, 38.5, -62.7, -54.6, 16.4, p, so); }
  for (int i = 0; i < 6; i++) statue(out, -6 + i * 8.8 + (i >= 3 ? 2.6 : 0), -62.4, 17.5, 2.0, p.trim);
  // the old front's attic, standing up behind the terrace
  {                                                                                  // :91
    RangeOpts o; o.eaves = 22.6; o.bay = 4.0; o.faces = std::vector<F>{Face::mz}; o.storeys = {{16.4, 3.2, false, 1.2}};
    range(out, -10.2, 38.5, -54.6, -53.8, p, o);
  }
  // the frontispiece: three storeys, paired columns on each, the clock in a curved pediment, the square dome over it
  {                                                                                  // :93
    RangeOpts o; o.eaves = 21.1; o.bay = 4.1; o.win = 1.8; o.rustic = 0.9; o.faces = std::vector<F>{Face::mz, Face::mx, Face::px};
    o.storeys = {{0, 5.0, true, 0.6}, {7.8, 4.8, false, std::nullopt}, {14.3, 3.6, false, std::nullopt}};
    range(out, 8.3, 20.6, -66.8, -54.6, p, o);
  }
  for (double t : {8.9, 20.0}) {                                                     // :97
    pairOn(out, Face::mz, -66.8, t, 0.4, 7.8, 0.45, p.trim, 1.0);
    pairOn(out, Face::mz, -66.8, t, 7.8, 14.3, 0.42, p.trim, 1.0);
    pairOn(out, Face::mz, -66.8, t, 14.3, 20.4, 0.38, p.trim, 1.0);
  }
  segmentOn(out, Face::mz, -66.8, 14.45, 21.1, 12.6, 2.6, p.trim, 0.25);
  clockOn(out, Face::mz, -66.95, 14.45, 22.2, 0.85, p);
  block(out, 8.6, 20.3, -64.6, -55.0, 21.1, 22.6, p.stone);
  squareDome(out, 14.45, -59.8, 22.6, 5.9, 7.2, p.slate, 7, 4.8);
  // the dome's ribs, lead, down its four hips
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) {                     // :107
    for (int k = 0; k < 6; k++) {
      const double a0 = ((double)k / 6) * M_PI / 2;
      const double a1 = ((double)(k + 1) / 6) * M_PI / 2;
      box(out, 14.45 + sx * 5.9 * (jsCos(a0) + jsCos(a1)) / 2, 22.6 + 7.2 * (jsSin(a0) + jsSin(a1)) / 2,
          -59.8 + sz * 4.8 * (jsCos(a0) + jsCos(a1)) / 2, 0.16, 7.2 * (jsSin(a1) - jsSin(a0)) / 2 + 0.1, 0.16, p.lead, FIXED);
    }
  }
  prism(out, 14.45, -59.8, 29.6, 31.8, 1.2, 8, p.trim, FIXED);
  prism(out, 14.45, -59.8, 31.8, 33.4, 1.35, 8, p.slate, FIXED, 0.15);
  box(out, 14.45, 34.1, -59.8, 0.08, 0.7, 0.08, p.gold, FIXED);

  // ---- the side wings down the court, two storeys, arcaded on the court side, gabled
  for (const auto& xx : {std::array<double, 2>{-25.1, -14.8}, std::array<double, 2>{44.0, 54.2}}) {   // :120
    const double x0 = xx[0], x1 = xx[1];
    const F inner = x0 < 0 ? Face::px : Face::mx;
    RangeOpts o; o.eaves = 16.0; o.bay = 3.8; o.rustic = 0.9; o.faces = std::vector<F>{x0 < 0 ? Face::mx : Face::px, inner};
    o.storeys = {{0, 4.4, true, 0.4}, {7.6, 4.4, false, std::nullopt}};
    range(out, x0, x1, 6.8, 59.4, p, o);
    hipRoof(out, x0, x1, 6.8, 59.4, 16.0, 6.0, p.slate);
    DormOpts d; d.set = 1.0;
    dormers(out, inner, inner == Face::px ? x1 : x0, 9, 57, 16.0, 7.6, p, d);
  }
  // ---- the Vaugirard pavilions, with their tall hipped roofs and stacks
  for (const auto& xx : {std::array<double, 2>{-30.2, -14.7}, std::array<double, 2>{44.0, 59.3}}) {   // :130
    const double x0 = xx[0], x1 = xx[1];
    RangeOpts o = tall; o.eaves = 21.4;
    range(out, x0, x1, 59.4, 74.9, p, o);
    hipRoof(out, x0, x1, 59.4, 74.9, 21.4, 9.4, p.slate, 0.3);
    DormOpts d; d.round = true; d.set = 1.4;
    dormers(out, Face::pz, 74.9, x0 + 2, x1 - 2, 21.4, 5.5, p, d);
    const double cx = x0 < 0 ? -23.3 : 54.9;
    block(out, cx - 1.9, cx + 1.9, 69.5, 72.1, 26, 31.6, p.stone);
    block(out, cx - 2.1, cx + 2.1, 69.3, 72.3, 31.6, 32.0, p.trim);
  }
  // ---- the screen along the street: rusticated Tuscan pilasters, arched bays, the balustrade; open arcade on the court
  auto scr = [&](double x0, double x1) {                                             // :139
    RangeOpts o; o.eaves = 7.7; o.bay = 3.5; o.win = 2.0; o.rustic = 0.75; o.faces = std::vector<F>{Face::pz, Face::mz}; o.courses = false; o.frames = false;
    o.storeys = {{0, 5.4, true, 0.35}};
    range(out, x0, x1, 58.0, 67.5, p, o);
    for (double x = x0 + 1.7; x < x1 - 1; x += 3.5) block(out, x - 0.45, x + 0.45, 67.5, 67.95, 0, 7.5, p.trim);
    SideOpts so; so.sides = std::vector<F>{Face::pz, Face::mz};
    terrace(out, x0, x1, 58.0, 67.5, 7.7, p, so);
  };
  scr(-14.7, 8.4);
  scr(21.0, 44.0);
  // the GATEHOUSE: a rusticated block with the carriage arch, paired columns at its corners, the balustrade
  {                                                                                  // :150
    RangeOpts o; o.eaves = 15.6; o.bay = 12; o.win = 4.4; o.rustic = 0.75; o.faces = std::vector<F>{Face::pz, Face::mz}; o.frames = false; o.courses = true;
    o.storeys = {{0, 7.4, true, 0}, {9.0, 3.6, false, 0.8}};
    range(out, 8.4, 21.0, 56.7, 70.4, p, o);
  }
  for (double t : {9.4, 20.0}) for (F f : {Face::pz, Face::mz}) {                  // :154
    pairOn(out, f, f == Face::pz ? 70.4 : 56.7, t, 0, 8.6, 0.5, p.trim, 1.1);
    pairOn(out, f, f == Face::pz ? 70.4 : 56.7, t, 8.6, 15.1, 0.45, p.trim, 1.1);
  }
  { SideOpts so; so.h = 1.0; balustrade(out, 8.4, 21.0, 56.7, 70.4, 15.6, p, so); }
  for (const auto& xz : {std::array<double, 2>{9.0, 57.2}, std::array<double, 2>{20.4, 57.2}, std::array<double, 2>{9.0, 69.9}, std::array<double, 2>{20.4, 69.9}})
    statue(out, xz[0], xz[1], 16.6, 2.0, p.trim);
  // the octagonal drum ringed by columns, the dome, the lantern
  const double gx = 14.6;                                                            // :161
  const double gz = 63.6;
  prism(out, gx, gz, 15.6, 21.5, 4.0, 8, p.stone, FIXED);
  for (int i = 0; i < 8; i++) {
    const double a = ((double)i / 8) * M_PI * 2 + M_PI / 8;
    prism(out, gx + jsSin(a) * 4.45, gz + jsCos(a) * 4.45, 16.0, 20.9, 0.3, 8, p.trim, FIXED);
    const double w = a + M_PI / 8;
    box(out, gx + jsSin(w) * 3.95, 18.4, gz + jsCos(w) * 3.95, 0.55, 1.5, 0.55, p.glass, FIXED);
  }
  prism(out, gx, gz, 20.9, 21.6, 4.8, 8, p.trim, FIXED);
  dome(out, gx, gz, 21.6, 4.3, 4.1, p.slate, 16, &p.lead);
  prism(out, gx, gz, 25.4, 27.6, 1.05, 8, p.trim, FIXED);
  prism(out, gx, gz, 27.6, 28.8, 1.25, 8, p.slate, FIXED, 0.12);
  box(out, gx, 29.5, gz, 0.08, 0.7, 0.08, p.gold, FIXED);

  // ---- toward the Petit Luxembourg: the low range along Vaugirard at the north-west
  {                                                                                  // :177
    RangeOpts o; o.eaves = 10.5; o.bay = 3.6; o.rustic = 0.9; o.faces = std::vector<F>{Face::pz, Face::mz, Face::mx};
    o.storeys = {{0, 3.4, true, 0.9}, {5.6, 3.0, false, std::nullopt}};
    range(out, -59.3, -30.2, 59.6, 71.8, p, o);
  }
  hipRoof(out, -59.3, -30.2, 59.6, 71.8, 10.5, 4.2, p.slate);

  // the tricolour over the gatehouse, as the Senate flies it
  flag(out, gx, 32.6, gz, p);
}

}  // namespace luxembourg_ts

// luxembourg.ts:32
inline void luxembourgPalace(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, luxembourg_ts::HX, luxembourg_ts::HZ, [](MeshBuilder& q) { luxembourg_ts::draw(q); });
}

}  // namespace geo
