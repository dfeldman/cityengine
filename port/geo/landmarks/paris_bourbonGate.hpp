// landmarks/paris/palaces/bourbon-gate.ts — bourbonGate (the Palais Bourbon's entrance on the Place du Palais-Bourbon: the Corinthian
// colonnade screening the cour d'honneur, between two square pavilions with low pyramid roofs). Line-by-line; `// bourbon-gate.ts:N`.
#pragma once
#include <vector>
#include "kit.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace bourbonGate_ts {

// bourbon-gate.ts:7-9 — constants
constexpr double FIXED = 0;
constexpr double HX = 27;
constexpr double HZ = 7;

// bourbon-gate.ts:25 draw
inline void draw(MeshBuilder& out) {
  const palaces::Pal p = palaces::palette("#e3dac6", "#4d5459");
  // ---- the pavilions: two storeys of tall windows in arched recesses, the cornice, a balustrade, the low pyramid (bourbon-gate.ts:27-36)
  const std::vector<std::array<double, 2>> pavilions{{-27, -12.7}, {11.6, 27}};
  for (const auto& pv : pavilions) {
    const double x0 = pv[0], x1 = pv[1];
    palaces::RangeOpts o;
    o.eaves = 15.9;
    o.bay = 4.6;
    o.win = 1.8;
    o.quoins = true;
    o.pediments = true;
    o.storeys = {palaces::Storey{0, 4.6, true, 0.8}, palaces::Storey{7.4, 4.4}};
    palaces::range(out, x0, x1, -7, 7, p, o);
    roof(out, x0 + 0.6, x1 - 0.6, -6.4, 6.4, 15.9, 3.5, (x1 - x0) / 2 - 0.6, 6.4, p.slate);
    palaces::SideOpts so;
    so.sides = std::vector<Face>{Face::mz, Face::pz};
    so.h = 0.9;
    palaces::balustrade(out, x0, x1, -7, 7, 15.9, p, so);
  }
  // ---- the colonnade between them: the stylobate and its steps, the paired Corinthian columns, the entablature (bourbon-gate.ts:38-50)
  const double xa = -12.7;
  const double xb = 11.6;
  for (int i = 0; i < 4; i++) block(out, xa, xb, -6.6 + i * 0.45, 3.5, i * 0.5, (i + 1) * 0.5, p.trim);
  const int cols = 8;
  for (int i = 0; i < cols; i++) {
    const double x = xa + 1.4 + ((xb - xa - 2.8) * i) / (cols - 1);
    for (const double z : {-3.1, 4.3}) {
      ColumnOpts co;
      co.order = ColumnOrder::corinthian;
      co.tier = z < 0 ? ColumnTier::near : ColumnTier::mid;
      co.tag = FIXED;
      co.flutes = z < 0;
      co.trim = p.trim;
      classicalColumn(out, x, z, 2.0, 10.3, 0.42, p.stone, co);
    }
  }
  block(out, xa, xb, -3.8, 5.0, 10.3, 11.0, p.trim);   // architrave
  block(out, xa, xb, -3.9, 5.1, 11.0, 11.6, p.stone);  // frieze
  block(out, xa - 0.2, xb + 0.2, -4.3, 5.5, 11.6, 12.2, p.trim);  // cornice
  palaces::SideOpts bo;
  bo.sides = std::vector<Face>{Face::mz};
  bo.h = 1.0;
  palaces::balustrade(out, xa, xb, -4.3, 3.6, 12.2, p, bo);
  // the court seen through it: the shadowed gate and the far side of the colonnade (bourbon-gate.ts:51-52)
  palaces::rectOn(out, Face::mz, 3.5, xa, xb, 2.0, 10.3, {0.3, 0.3, 0.29}, 0);
  palaces::archOn(out, Face::mz, 3.45, (xa + xb) / 2, 2.0, 4.0, 7.4, {0.16, 0.16, 0.17}, 0.02);
  // the screen's COURT face, as the cour d'honneur sees it from the palace's steps (bourbon-gate.ts:53-60)
  const double xm = (xa + xb) / 2;
  palaces::rectOn(out, Face::pz, 3.5, xa, xb, 0, 10.3, p.stone, 0.04);
  palaces::archOn(out, Face::pz, 3.5, xm, 2.0, 4.0, 7.4, {0.16, 0.16, 0.17}, 0.08);
  for (const double x : {xm - 6, xm + 6}) palaces::archOn(out, Face::pz, 3.5, x, 2.0, 1.8, 5.0, p.glass, 0.08);
  block(out, xm - 2.2, xm + 2.2, 3.2, 5.0, 12.2, 14.8, p.stone);
  block(out, xm - 2.4, xm + 2.4, 3.1, 5.2, 14.8, 15.1, p.trim);
  palaces::clockOn(out, Face::pz, 5.0, xm, 13.5, 0.8, p);
  // a trophy group over the middle, and statues on the pavilions' fronts (bourbon-gate.ts:61-65)
  palaces::pedimentOn(out, Face::mz, -4.3, (xa + xb) / 2 - 3.5, (xa + xb) / 2 + 3.5, 12.2, 1.6, 0.4, p.trim);
  box(out, (xa + xb) / 2, 14.0, -3.9, 0.9, 0.5, 0.3, p.trim, FIXED);
  for (const double x : {-20.0, 19.3}) palaces::statue(out, x, -7.6, 0, 3.2, p.trim);
}

}  // namespace bourbonGate_ts

// bourbon-gate.ts:21 bourbonGate
inline void bourbonGate(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, bourbonGate_ts::HX, bourbonGate_ts::HZ, [](MeshBuilder& q) { bourbonGate_ts::draw(q); });
}

}  // namespace geo
