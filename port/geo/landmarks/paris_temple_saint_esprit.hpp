// landmarks/paris/protestant.ts — Temple protestant du Saint-Esprit (Paris). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"
#include "paris_protestant_common.hpp"

namespace geo {
namespace temple_saint_esprit_ts {
using enframe::EN;
using enframe::tone;

// protestant.ts:404 the OSM plan, shifted by (+890, -1415) as the TS .map does
inline std::vector<EN> seRingRaw() {
  const std::vector<EN> raw = {{-875.1, 1424.9}, {-876.4, 1434.0}, {-889.9, 1432.0}, {-895.2, 1431.3}, {-902.6, 1430.2}, {-903.4, 1429.8}, {-905.7, 1427.4},
    {-906.1, 1426.7}, {-906.9, 1420.6}, {-898.7, 1419.4}, {-897.5, 1411.0}, {-896.4, 1402.4}, {-878.2, 1399.4}, {-874.3, 1398.7}, {-872.6, 1398.4},
    {-872.1, 1402.8}, {-872.9, 1409.0}, {-873.4, 1412.4}, {-876.3, 1412.0}, {-878.0, 1424.5}};
  std::vector<EN> o;
  for (const EN& p : raw) o.push_back({p[0] + 890, p[1] - 1415});
  return o;
}
inline const std::vector<EN>& SE_RING() { static const std::vector<EN> r = seRingRaw(); return r; }
const Rgb SE_STONE = {0.78, 0.70, 0.55};     // protestant.ts:407 warm buff ashlar
const Rgb SE_SLATE = {0.30, 0.31, 0.34};     // protestant.ts:408
const Rgb SE_GREEN = {0.27, 0.40, 0.31};     // protestant.ts:409 the green window grilles and doors
const Rgb SE_GLASS = {0.18, 0.22, 0.24};     // protestant.ts:410
constexpr double SE_BASE_H = 3.6;            // protestant.ts:411 rusticated ground storey (to the first string course)
constexpr double SE_EAVE = 14.2;             // protestant.ts:412 cornice
constexpr double SE_ROOF_H = 3.6;            // protestant.ts:413 low slate mansard above the cornice
constexpr double SE_ROOF_INSET = 0.12;       // protestant.ts:414 fraction of the plan the roof pulls in (toward the centroid)
constexpr double SE_BAY = 3.4;               // protestant.ts:415 window bay along a wall
constexpr double SE_WIN_W = 1.5;             // protestant.ts:416
constexpr double SE_WIN_H1 = 3.0;            // protestant.ts:417 ground storey windows
constexpr double SE_WIN_H2 = 2.6;            // protestant.ts:418 upper storeys
const std::array<double, 3> SE_FLOORS_Y = {0.9, 4.9, 9.0};   // protestant.ts:419 window sill heights per storey
const EN SE_FRONT_A = {-12.6, 15.2}, SE_FRONT_B = {13.6, 19.0};   // protestant.ts:420 the rue Roquepine edge, west to east
constexpr double SE_PORT_U0 = 9.0;           // protestant.ts:421 portico start along the front (m from A)
constexpr double SE_PORT_U1 = 18.5;          // protestant.ts:422 and end
constexpr double SE_PORT_D = 1.8;            // protestant.ts:423 projection of the portico
constexpr double SE_PORT_H = 11.2;           // protestant.ts:424 top of the portico entablature
constexpr double SE_PED_H = 2.4;             // protestant.ts:425 pediment rise
constexpr int SE_COLS = 4;                   // protestant.ts:426
constexpr double SE_TOWER_W = 5.0;           // protestant.ts:427 belfry plan
constexpr double SE_TOWER_U = 13.7;          // protestant.ts:428 its centre along the front
constexpr double SE_TOWER_V = 6.5;           // protestant.ts:429 and its depth behind the front
constexpr double SE_TOWER_TOP = 25.5;        // protestant.ts:430 belfry cornice
constexpr double SE_TOWER_PED = 3.0;         // protestant.ts:431 belfry pediment rise
constexpr double SE_BELFRY_Y = 17.0;         // protestant.ts:432 lattice openings start

}  // namespace temple_saint_esprit_ts

// protestant.ts:434 templeSaintEsprit
inline void templeSaintEsprit(MeshBuilder& out, const Fit& fit) {
  using namespace temple_saint_esprit_ts;
  const enframe::Frame F = enframe::registerRing(SE_RING(), fit);
  enframe::Tools T = enframe::tools(out, F);
  const Rgb stone = SE_STONE;
  auto pr = [&](const std::vector<EN>& ring, const enframe::Hgt& lo, const enframe::Hgt& hi, const Rgb& side, const std::optional<Rgb>& top, double mottle = 0) {
    T.prism(ring, lo, hi, side, top, mottle);
  };
  const std::vector<EN>& R = SE_RING();
  double area2 = 0;
  for (size_t i = 0; i < R.size(); i++) { const EN& p = R[i]; const EN& q = R[(i + 1) % R.size()]; area2 += p[0] * q[1] - q[0] * p[1]; }
  const double sa = area2 > 0 ? 1 : -1;
  EN cen = {0, 0};
  { double sx = 0, sy = 0; for (const EN& p : R) { sx += p[0]; sy += p[1]; } cen = {sx / R.size(), sy / R.size()}; }

  // protestant.ts:446 the block: rusticated base, string course, upper walls, cornice, slate roof pulled in
  pr(R, 0, SE_EAVE, stone, std::nullopt, 1.6);
  auto ex = [&](double k) -> std::vector<EN> {
    std::vector<EN> o;
    for (const EN& p : R) { const double dx = p[0] - cen[0], dn = p[1] - cen[1]; double l = jsHypot({dx, dn}); if (l == 0 || std::isnan(l)) l = 1; o.push_back({p[0] + (dx / l) * k, p[1] + (dn / l) * k}); }
    return o;
  };
  pr(ex(0.18), SE_BASE_H - 0.25, SE_BASE_H + 0.1, tone(stone, 1.05), std::nullopt);
  pr(ex(0.3), SE_EAVE - 0.7, SE_EAVE, tone(stone, 1.06), tone(stone, 0.9));
  std::vector<EN> roof;
  for (const EN& p : R) roof.push_back({p[0] + (cen[0] - p[0]) * SE_ROOF_INSET, p[1] + (cen[1] - p[1]) * SE_ROOF_INSET});
  pr(roof, SE_EAVE, SE_EAVE + SE_ROOF_H, SE_SLATE, tone(SE_SLATE, 0.9));

  // protestant.ts:459 windows with pale surrounds on every wall of useful length
  const double frontLen = jsHypot({SE_FRONT_B[0] - SE_FRONT_A[0], SE_FRONT_B[1] - SE_FRONT_A[1]});
  const EN fu = {(SE_FRONT_B[0] - SE_FRONT_A[0]) / frontLen, (SE_FRONT_B[1] - SE_FRONT_A[1]) / frontLen};
  const EN fn = {-fu[1], fu[0]};   // outward (north) of the front
  auto at = [](const EN& c, const EN& u, const EN& nrm, double t, double y, double off) -> V3 {
    return {c[0] + u[0] * t + nrm[0] * off, c[1] + u[1] * t + nrm[1] * off, y};
  };
  auto win = [&](const EN& c, const EN& u, const EN& nrm, double y0, double w, double h, bool ground) {
    const V3 hint = {nrm[0], nrm[1], 0};
    auto q = [&](double ww, double hh, double yy, double off) -> std::vector<V3> {
      return {at(c, u, nrm, -ww / 2, yy, off), at(c, u, nrm, ww / 2, yy, off), at(c, u, nrm, ww / 2, yy + hh, off), at(c, u, nrm, -ww / 2, yy + hh, off)};
    };
    T.poly(q(w + 0.5, h + 0.45, y0 - 0.2, 0.05), tone(stone, 1.1), hint);
    T.poly(q(w, h, y0, 0.1), ground ? SE_GREEN : SE_GLASS, hint);
    if (!ground) T.poly(q(w + 0.35, 0.12, y0 + h + 0.2, 0.12), tone(stone, 0.95), hint);
  };
  for (size_t i = 0; i < R.size(); i++) {
    const EN a = R[i], b = R[(i + 1) % R.size()];
    const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
    if (L < 4) continue;
    const EN u = {(b[0] - a[0]) / L, (b[1] - a[1]) / L}, nrm = {u[1] * sa, -u[0] * sa};
    const double nb = jsMax(1, std::floor((L - 1) / SE_BAY + 0.5)), bl = L / nb;
    for (int k = 0; k < (int)nb; k++) {
      const EN c = {a[0] + u[0] * (k + 0.5) * bl, a[1] + u[1] * (k + 0.5) * bl};
      // protestant.ts:471 skip the bays the portico stands in front of
      const double rel = (c[0] - SE_FRONT_A[0]) * fu[0] + (c[1] - SE_FRONT_A[1]) * fu[1], off = (c[0] - SE_FRONT_A[0]) * fn[0] + (c[1] - SE_FRONT_A[1]) * fn[1];
      if (std::fabs(off) < 1.2 && rel > SE_PORT_U0 - 0.5 && rel < SE_PORT_U1 + 0.5) continue;
      win(c, u, nrm, SE_FLOORS_Y[0], SE_WIN_W, SE_WIN_H1, true);
      win(c, u, nrm, SE_FLOORS_Y[1], SE_WIN_W, SE_WIN_H2, false);
      win(c, u, nrm, SE_FLOORS_Y[2], SE_WIN_W, SE_WIN_H2, false);
    }
  }

  // protestant.ts:481 the portico: four columns under an entablature and a flat pediment, three green doors behind
  auto EN_ = [&](double u, double v) -> EN { return {SE_FRONT_A[0] + fu[0] * u + fn[0] * v, SE_FRONT_A[1] + fu[1] * u + fn[1] * v}; };
  auto rect = [&](double u0, double u1, double v0, double v1) -> std::vector<EN> { return {EN_(u0, v0), EN_(u1, v0), EN_(u1, v1), EN_(u0, v1)}; };
  const double pw = SE_PORT_U1 - SE_PORT_U0, pm = (SE_PORT_U0 + SE_PORT_U1) / 2;
  pr(rect(SE_PORT_U0, SE_PORT_U1, 0, 0.5), 0, SE_PORT_H - 1.1, tone(stone, 0.92), std::nullopt);      // recess
  for (int k = 0; k < 3; k++) {
    const double u = SE_PORT_U0 + pw * (k + 0.5) / 3;
    const EN c = EN_(u, 0.52);
    auto q = [&](double ww, double hh, double off) -> std::vector<V3> {
      return {at(c, fu, fn, -ww / 2, 0.4, off), at(c, fu, fn, ww / 2, 0.4, off), at(c, fu, fn, ww / 2, 0.4 + hh, off), at(c, fu, fn, -ww / 2, 0.4 + hh, off)};
    };
    T.poly(q(2.0, 4.6, 0.03), SE_GREEN, {fn[0], fn[1], 0});
  }
  for (int k = 0; k < SE_COLS; k++) {
    const double u = SE_PORT_U0 + 0.5 + (pw - 1.0) * k / (SE_COLS - 1);
    const EN c = EN_(u, SE_PORT_D - 0.5);
    pr({{c[0] - 0.42, c[1] - 0.42}, {c[0] + 0.42, c[1] - 0.42}, {c[0] + 0.42, c[1] + 0.42}, {c[0] - 0.42, c[1] + 0.42}}, 0, SE_PORT_H - 1.1, tone(stone, 1.03), tone(stone, 0.9));
    pr({{c[0] - 0.6, c[1] - 0.6}, {c[0] + 0.6, c[1] - 0.6}, {c[0] + 0.6, c[1] + 0.6}, {c[0] - 0.6, c[1] + 0.6}}, SE_PORT_H - 1.5, SE_PORT_H - 1.1, tone(stone, 1.08), std::nullopt);
  }
  pr(rect(SE_PORT_U0 - 0.4, SE_PORT_U1 + 0.4, 0, SE_PORT_D + 0.2), SE_PORT_H - 1.1, SE_PORT_H, tone(stone, 1.06), tone(stone, 0.9));   // entablature
  auto pedFace = [&](const EN& c, const EN& u, const EN& nrm, double w, double y0, double h, double d) {
    const V3 hint = {nrm[0], nrm[1], 0};
    T.poly({at(c, u, nrm, -w / 2, y0, d), at(c, u, nrm, w / 2, y0, d), at(c, u, nrm, 0, y0 + h, d)}, stone, hint);
    T.poly({at(c, u, nrm, -w / 2 + 0.5, y0 + 0.2, d + 0.05), at(c, u, nrm, w / 2 - 0.5, y0 + 0.2, d + 0.05), at(c, u, nrm, 0, y0 + h - 0.5, d + 0.05)}, tone(stone, 0.9), hint);
  };
  pedFace(EN_(pm, SE_PORT_D + 0.2), fu, fn, pw + 0.8, SE_PORT_H, SE_PED_H, 0);
  const EN pr0 = EN_(SE_PORT_U0 - 0.4, 0), pr1 = EN_(SE_PORT_U1 + 0.4, 0), tp = EN_(pm, 0);
  // protestant.ts:497 slate flanks of the pediment roof, running back into the wall
  T.poly({{pr0[0], pr0[1], SE_PORT_H}, {pr0[0] + fn[0] * (SE_PORT_D + 0.2), pr0[1] + fn[1] * (SE_PORT_D + 0.2), SE_PORT_H}, {tp[0] + fn[0] * (SE_PORT_D + 0.2), tp[1] + fn[1] * (SE_PORT_D + 0.2), SE_PORT_H + SE_PED_H}, {tp[0], tp[1], SE_PORT_H + SE_PED_H}}, SE_SLATE, {-fu[0] * 0.5, -fu[1] * 0.5, 0.8});
  T.poly({{pr1[0] + fn[0] * (SE_PORT_D + 0.2), pr1[1] + fn[1] * (SE_PORT_D + 0.2), SE_PORT_H}, {pr1[0], pr1[1], SE_PORT_H}, {tp[0], tp[1], SE_PORT_H + SE_PED_H}, {tp[0] + fn[0] * (SE_PORT_D + 0.2), tp[1] + fn[1] * (SE_PORT_D + 0.2), SE_PORT_H + SE_PED_H}}, SE_SLATE, {fu[0] * 0.5, fu[1] * 0.5, 0.8});

  // protestant.ts:502 the belfry behind the portico: square shaft, lattice screens in recessed panels, a pediment on each face, a cross
  const EN tc = EN_(SE_TOWER_U, -SE_TOWER_V);
  const double tw = SE_TOWER_W, h2 = tw / 2;
  auto tring = [&](double k) -> std::vector<EN> {
    return {{tc[0] - h2 - k, tc[1] - h2 - k}, {tc[0] + h2 + k, tc[1] - h2 - k}, {tc[0] + h2 + k, tc[1] + h2 + k}, {tc[0] - h2 - k, tc[1] + h2 + k}};
  };
  pr(tring(0), SE_EAVE, SE_TOWER_TOP, stone, std::nullopt, 1.6);
  pr(tring(0.3), SE_BELFRY_Y - 1.0, SE_BELFRY_Y - 0.6, tone(stone, 1.06), tone(stone, 0.9));
  pr(tring(0.35), SE_TOWER_TOP - 0.8, SE_TOWER_TOP, tone(stone, 1.06), tone(stone, 0.9));
  struct Face { EN c; EN u; EN nrm; };
  const std::vector<Face> faces = {
    {{tc[0], tc[1] + h2}, {1, 0}, {0, 1}}, {{tc[0], tc[1] - h2}, {-1, 0}, {0, -1}},
    {{tc[0] - h2, tc[1]}, {0, 1}, {-1, 0}}, {{tc[0] + h2, tc[1]}, {0, -1}, {1, 0}}};
  for (const Face& f : faces) {
    const V3 hint = {f.nrm[0], f.nrm[1], 0};
    // protestant.ts:516 two lattice panels (dark grille) either side of the middle pilaster
    for (int s : {-1, 1}) {
      const EN cc = {f.c[0] + f.u[0] * s * 1.15, f.c[1] + f.u[1] * s * 1.15};
      T.poly({at(cc, f.u, f.nrm, -0.7, SE_BELFRY_Y + 0.4, 0.1), at(cc, f.u, f.nrm, 0.7, SE_BELFRY_Y + 0.4, 0.1), at(cc, f.u, f.nrm, 0.7, SE_TOWER_TOP - 1.9, 0.1), at(cc, f.u, f.nrm, -0.7, SE_TOWER_TOP - 1.9, 0.1)}, Rgb{0.42, 0.45, 0.47}, hint);
    }
    pedFace(f.c, f.u, f.nrm, tw + 0.8, SE_TOWER_TOP, SE_TOWER_PED, 0.18);
  }
  // protestant.ts:524 the pyramid of slate behind the four pediments and the cross
  const V3 sp = F.p(tc[0], tc[1], SE_TOWER_TOP);
  const double sx = sp[0], sy = sp[1], sz = sp[2];
  prism(out, sx, sz, sy, sy + SE_TOWER_PED * 0.95, tw * 0.62, 4, SE_SLATE, protestant_ts::PI / 4, 0.3);
  box(out, sx, sy + SE_TOWER_PED + 0.9, sz, 0.08, 0.9, 0.08, hex("#3c3c3c"), 0);
  box(out, sx, sy + SE_TOWER_PED + 1.2, sz, 0.4, 0.08, 0.08, hex("#3c3c3c"), 0);
}

}  // namespace geo
