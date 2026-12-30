// landmarks/paris/citeu/pavillon-{pasteur,curie,greard,liard}.ts — the Deutsch-family brick pavilions. `// pavillon-X.ts:N` tags.
// block() is batch2_tag::block, qualified at every call. Names live in geo::citeu_pavillons_ts.
#pragma once
#include <array>
#include <cmath>
#include <utility>
#include <vector>

#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_batch2_fronts.hpp"
#include "paris_citeu_deutsch.hpp"

namespace geo {
namespace citeu_pavillons_ts {

using palaces::rectOn;
using citeu_deutsch_ts::BRICK; using citeu_deutsch_ts::SLATE; using citeu_deutsch_ts::STONE; using citeu_deutsch_ts::GLASS;
using citeu_deutsch_ts::EAVES; using citeu_deutsch_ts::G; using citeu_deutsch_ts::FL;
using citeu_deutsch_ts::range; using citeu_deutsch_ts::gable; using citeu_deutsch_ts::windowAt; using citeu_deutsch_ts::Box;
using citeu_deutsch_ts::isNeg; using citeu_deutsch_ts::isZ;
using FB = std::pair<Face, double>;
struct FBT { Face f; const Box* b; double t; };
inline double planeOf(Face f, const Box& b) { return f == Face::mz ? b[2] : f == Face::pz ? b[3] : f == Face::mx ? b[0] : b[1]; }

// pavillon-pasteur.ts:12-18
inline const double PA_FRONT_GABLES[3] = {-0.62, -0.05, 0.5};
inline const double PA_BACK_GABLES[2] = {-0.35, 0.3};
inline const double PA_DORMERS[4] = {-0.82, -0.33, 0.22, 0.78};
constexpr double PA_DORMER_W = 1.6, PA_DORMER_H = 1.8, PA_DORMER_IN = 0.9;
inline const double PA_CHIMNEYS[3] = {-0.45, 0.12, 0.7};
constexpr double PA_CHIMNEY_UP = 1.2, PA_ROOF_PITCH = 1.25;

// pavillon-pasteur.ts:20
inline void pavillonPasteur(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0), hx = fit.hx, hz = jsMin(fit.hz, 6);
  const Box b = {-hx, hx, -hz, hz};
  const double roofH = (hz + 0.4) * PA_ROOF_PITCH;
  range(out, y, b, true, {}, EAVES, roofH);
  for (double f : PA_FRONT_GABLES) gable(out, y, Face::mz, -hz, f * hx);
  for (double f : PA_BACK_GABLES) gable(out, y, Face::pz, hz, f * hx);
  for (double f : PA_DORMERS) {
    for (int s : {-1, 1}) {
      const double x = f * hx, z = s * (hz - PA_DORMER_IN), zo = s * (hz + 0.1);
      const double z0 = jsMin(z, zo), z1 = jsMax(z, zo), yd = y + EAVES + 0.3;
      batch2_tag::block(out, x - PA_DORMER_W / 2, x + PA_DORMER_W / 2, z0, z1, yd, yd + PA_DORMER_H, STONE);
      windowAt(out, s < 0 ? Face::mz : Face::pz, zo, x, yd + 0.3, 0.9, 1.1);
      roof(out, x - PA_DORMER_W / 2 - 0.15, x + PA_DORMER_W / 2 + 0.15, z0 - 0.5, z1 + 0.1, yd + PA_DORMER_H, 1.0, PA_DORMER_W / 2 + 0.15, 0, SLATE);
    }
  }
  for (double f : PA_CHIMNEYS) batch2_tag::block(out, f * hx - 0.6, f * hx + 0.6, -0.4, 0.4, y + EAVES, y + EAVES + roofH + PA_CHIMNEY_UP, BRICK);
}

// pavillon-curie.ts:9-18
inline const Box CU_MAIN = {-2.8, 7.9, -23.8, 23.8};
inline const std::vector<FB> CU_GABLES = {{Face::mx, -15}, {Face::mx, 0}, {Face::mx, 15}, {Face::px, -9}, {Face::px, 9}};
inline const std::vector<FB> CU_ORIELS = {{Face::mx, -15}, {Face::mx, 15}};
constexpr double CU_ORIEL_W = 3.2, CU_ORIEL_D = 0.8;
inline const std::vector<FB> CU_DORMERS = {{Face::mx, -7.5}, {Face::mx, 7.5}, {Face::mx, -20.5}, {Face::mx, 20.5}, {Face::px, 0}, {Face::px, -18}, {Face::px, 18}};
constexpr double CU_DORMER_W = 1.7, CU_DORMER_H = 1.8, CU_DORMER_GABLE = 1.2;
inline const std::array<std::array<double, 2>, 3> CU_CHIMNEYS = {{{2.5, -11}, {2.5, 4}, {2.5, 19}}};
constexpr double CU_CHIMNEY_H = 8.6;

// pavillon-curie.ts:21
inline void pavillonCurie(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  range(out, y, CU_MAIN, false);
  for (const FB& g : CU_GABLES) gable(out, y, g.first, planeOf(g.first, CU_MAIN), g.second);
  for (const FB& g : CU_ORIELS) {  // two-storey stone bays
    const Face f = g.first; const double t = g.second;
    const double p = planeOf(f, CU_MAIN), s = f == Face::mx ? -1 : 1, n1 = p + s * CU_ORIEL_D;
    const double lo = jsMin(p, n1), hi = jsMax(p, n1);
    batch2_tag::block(out, lo, hi, t - CU_ORIEL_W / 2, t + CU_ORIEL_W / 2, y + 0.6, y + G + FL, STONE);
    for (double yy : {1.1, G + 0.5}) rectOn(out, f, n1, t - CU_ORIEL_W / 2 + 0.3, t + CU_ORIEL_W / 2 - 0.3, y + yy, y + yy + 1.8, GLASS, 0.05);
  }
  for (const FB& g : CU_DORMERS) {  // slate-hung dormers with a small gable
    const Face f = g.first; const double t = g.second;
    const double p = planeOf(f, CU_MAIN), s = f == Face::mx ? -1 : 1, n0 = p - s * 1.2, n1 = p + s * 0.1;
    const double lo = jsMin(n0, n1), hi = jsMax(n0, n1), yd = y + EAVES + 0.3, hw = CU_DORMER_W / 2;
    batch2_tag::block(out, lo, hi, t - hw, t + hw, yd, yd + CU_DORMER_H, SLATE);
    roof(out, lo - 0.1, hi + 0.1, t - hw - 0.15, t + hw + 0.15, yd + CU_DORMER_H, CU_DORMER_GABLE, 0, hw + 0.15, SLATE);
    windowAt(out, f, n1, t, yd + 0.3, 1.0, 1.1);
  }
  for (const auto& c : CU_CHIMNEYS) batch2_tag::block(out, c[0] - 0.6, c[0] + 0.6, c[1] - 0.4, c[1] + 0.4, y + EAVES, y + EAVES + CU_CHIMNEY_H, BRICK);
}

// pavillon-greard.ts:9-26
inline const Box GR_NORTH = {-20.4, -2.4, 4, 15};
inline const Box GR_EAST = {-2.4, 8.6, -9, 15};
inline const Box GR_SOUTH = {8.6, 14.6, -17, -9};
inline const Box GR_SOUTH_W = {-2.4, 8.6, -17, -9};
inline const std::vector<FBT> GR_GABLES = {
  {Face::mz, &GR_NORTH, -16}, {Face::mz, &GR_NORTH, -8}, {Face::pz, &GR_NORTH, -12},
  {Face::mx, &GR_EAST, -3}, {Face::px, &GR_EAST, 1}, {Face::px, &GR_EAST, 10},
  {Face::mz, &GR_SOUTH_W, 3}, {Face::mz, &GR_SOUTH, 12}};
inline const std::vector<FBT> GR_ORIELS = {{Face::mz, &GR_NORTH, -12}, {Face::mx, &GR_EAST, 9}, {Face::mx, &GR_SOUTH_W, -13}};
constexpr double GR_ORIEL_W = 3.4, GR_ORIEL_D = 0.9;
inline const std::vector<FBT> GR_DORMERS = {{Face::mz, &GR_NORTH, -4.5}, {Face::pz, &GR_NORTH, -17}, {Face::pz, &GR_NORTH, -6}, {Face::mx, &GR_EAST, 3}};
constexpr double GR_DORMER_W = 1.6, GR_DORMER_H = 1.8;
inline const std::array<std::array<double, 2>, 4> GR_CHIMNEYS = {{{-14, 9.5}, {3.1, 6}, {3.1, -12}, {12, -13}}};
constexpr double GR_CHIMNEY_H = 8.4;

// pavillon-greard.ts:28
inline void pavillonGreard(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  range(out, y, GR_EAST, false);
  range(out, y, GR_NORTH, true, {Face::px});
  range(out, y, GR_SOUTH_W, true, {Face::pz});
  range(out, y, GR_SOUTH, true, {Face::mx, Face::pz});
  for (const FBT& g : GR_GABLES) gable(out, y, g.f, planeOf(g.f, *g.b), g.t);
  for (const FBT& g : GR_ORIELS) {  // two-storey stone bays
    const Face f = g.f; const double t = g.t;
    const double p = planeOf(f, *g.b), s = isNeg(f) ? -1 : 1, n0 = p, n1 = p + s * GR_ORIEL_D;
    const double lo = jsMin(n0, n1), hi = jsMax(n0, n1), h = y + G + FL;
    if (isZ(f)) batch2_tag::block(out, t - GR_ORIEL_W / 2, t + GR_ORIEL_W / 2, lo, hi, y + 0.6, h, STONE);
    else batch2_tag::block(out, lo, hi, t - GR_ORIEL_W / 2, t + GR_ORIEL_W / 2, y + 0.6, h, STONE);
    for (double yy : {1.1, G + 0.5}) rectOn(out, f, n1, t - GR_ORIEL_W / 2 + 0.3, t + GR_ORIEL_W / 2 - 0.3, y + yy, y + yy + 1.8, GLASS, 0.05);
  }
  for (const FBT& g : GR_DORMERS) {
    const Face f = g.f; const double t = g.t;
    const double p = planeOf(f, *g.b), s = isNeg(f) ? -1 : 1, n0 = p - s * 0.9, n1 = p + s * 0.1;
    const double lo = jsMin(n0, n1), hi = jsMax(n0, n1), yd = y + EAVES + 0.3, hw = GR_DORMER_W / 2;
    if (isZ(f)) {
      batch2_tag::block(out, t - hw, t + hw, lo, hi, yd, yd + GR_DORMER_H, STONE);
      roof(out, t - hw - 0.15, t + hw + 0.15, lo - 0.1, hi + 0.1, yd + GR_DORMER_H, 1.0, hw + 0.15, 0, SLATE);
    } else {
      batch2_tag::block(out, lo, hi, t - hw, t + hw, yd, yd + GR_DORMER_H, STONE);
      roof(out, lo - 0.1, hi + 0.1, t - hw - 0.15, t + hw + 0.15, yd + GR_DORMER_H, 1.0, 0, hw + 0.15, SLATE);
    }
    windowAt(out, f, n1, t, yd + 0.3, 0.9, 1.1);
  }
  for (const auto& c : GR_CHIMNEYS) batch2_tag::block(out, c[0] - 0.6, c[0] + 0.6, c[1] - 0.4, c[1] + 0.4, y + EAVES, y + EAVES + GR_CHIMNEY_H, BRICK);
}

// pavillon-liard.ts:9-26
inline const Box LI_SW = {-14.3, -7.8, -17.4, -9.5};
inline const Box LI_MID_S = {-7.8, 2.8, -17.4, -9.5};
inline const Box LI_MID = {-7.8, 2.9, -9.5, 14};
inline const Box LI_NE = {2.9, 16, 3.2, 13.9};
inline const Box LI_NE_END = {16, 21.2, 4.1, 12.9};
inline const std::vector<FBT> LI_GABLES = {
  {Face::mz, &LI_MID_S, -5.8}, {Face::mz, &LI_SW, -11}, {Face::pz, &LI_SW, -11},
  {Face::px, &LI_MID, -5.8}, {Face::mx, &LI_MID, -0.5}, {Face::mx, &LI_MID, 9},
  {Face::mz, &LI_NE, 12}, {Face::pz, &LI_NE, 8},
  {Face::pz, &LI_MID, -0.5}};
inline const std::vector<FBT> LI_ORIELS = {{Face::mz, &LI_NE, 12}, {Face::mz, &LI_MID_S, -5.8}, {Face::px, &LI_MID, -5.8}};
constexpr double LI_ORIEL_W = 3.1, LI_ORIEL_D = 0.7;
inline const std::vector<FBT> LI_DORMERS = {{Face::mz, &LI_NE, 16.5}, {Face::mz, &LI_NE, 6.5}, {Face::px, &LI_MID, 0}, {Face::mz, &LI_MID_S, -1.5}, {Face::pz, &LI_NE, 13}};
constexpr double LI_DORMER_W = 1.8, LI_DORMER_H = 1.9, LI_DORMER_GABLE = 1.3;
inline const std::array<std::array<double, 2>, 4> LI_CHIMNEYS = {{{-11, -13.5}, {-2.5, 5}, {9, 8.6}, {16, 8.5}}};
constexpr double LI_CHIMNEY_H = 8.8;

// pavillon-liard.ts:28
inline void pavillonLiard(MeshBuilder& out, const Fit& fit) {
  const double y = fit.grade.value_or(0);
  range(out, y, LI_MID, false);
  range(out, y, LI_MID_S, true, {Face::pz, Face::mx});
  range(out, y, LI_SW, true, {Face::px});
  range(out, y, LI_NE, true, {Face::mx, Face::px});
  range(out, y, LI_NE_END, true, {Face::mx});
  for (const FBT& g : LI_GABLES) gable(out, y, g.f, planeOf(g.f, *g.b), g.t);
  for (const FBT& g : LI_ORIELS) {  // two-storey stone bays
    const Face f = g.f; const double t = g.t;
    const double p = planeOf(f, *g.b) + (isNeg(f) ? -0.5 : 0.5), s = isNeg(f) ? -1 : 1, n1 = p + s * LI_ORIEL_D;
    const double lo = jsMin(p, n1), hi = jsMax(p, n1), h = y + G + FL;
    if (isZ(f)) batch2_tag::block(out, t - LI_ORIEL_W / 2, t + LI_ORIEL_W / 2, lo, hi, y + 0.6, h, STONE);
    else batch2_tag::block(out, lo, hi, t - LI_ORIEL_W / 2, t + LI_ORIEL_W / 2, y + 0.6, h, STONE);
    for (double yy : {1.1, G + 0.5}) rectOn(out, f, n1, t - LI_ORIEL_W / 2 + 0.3, t + LI_ORIEL_W / 2 - 0.3, y + yy, y + yy + 1.8, GLASS, 0.05);
  }
  for (const FBT& g : LI_DORMERS) {  // slate-hung dormers with a small gable
    const Face f = g.f; const double t = g.t;
    const double p = planeOf(f, *g.b), s = isNeg(f) ? -1 : 1, n0 = p - s * 1.2, n1 = p + s * 0.1;
    const double lo = jsMin(n0, n1), hi = jsMax(n0, n1), yd = y + EAVES + 0.3, hw = LI_DORMER_W / 2;
    if (isZ(f)) {
      batch2_tag::block(out, t - hw, t + hw, lo, hi, yd, yd + LI_DORMER_H, SLATE);
      roof(out, t - hw - 0.15, t + hw + 0.15, lo - 0.1, hi + 0.1, yd + LI_DORMER_H, LI_DORMER_GABLE, hw + 0.15, 0, SLATE);
    } else {
      batch2_tag::block(out, lo, hi, t - hw, t + hw, yd, yd + LI_DORMER_H, SLATE);
      roof(out, lo - 0.1, hi + 0.1, t - hw - 0.15, t + hw + 0.15, yd + LI_DORMER_H, LI_DORMER_GABLE, 0, hw + 0.15, SLATE);
    }
    windowAt(out, f, n1, t, yd + 0.3, 1.0, 1.2);
  }
  for (const auto& c : LI_CHIMNEYS) batch2_tag::block(out, c[0] - 0.6, c[0] + 0.6, c[1] - 0.4, c[1] + 0.4, y + EAVES, y + EAVES + LI_CHIMNEY_H, BRICK);
}

}  // namespace citeu_pavillons_ts

inline void pavillonPasteur(MeshBuilder& out, const Fit& fit) { citeu_pavillons_ts::pavillonPasteur(out, fit); }
inline void pavillonCurie(MeshBuilder& out, const Fit& fit) { citeu_pavillons_ts::pavillonCurie(out, fit); }
inline void pavillonGreard(MeshBuilder& out, const Fit& fit) { citeu_pavillons_ts::pavillonGreard(out, fit); }
inline void pavillonLiard(MeshBuilder& out, const Fit& fit) { citeu_pavillons_ts::pavillonLiard(out, fit); }

}  // namespace geo
