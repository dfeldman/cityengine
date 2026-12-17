// lmT6: paris/palais-justice.ts (palaisJusticeMai, palaisJusticeHarlay). `// palais-justice.ts:N` tags. Names in geo::lmt6.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "column.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace lmt6 {
namespace justice_ts {
using palaces::Pal;
inline const Pal& P() { static const Pal p = palaces::palette("#c4baa2", "#454c55"); return p; }  // palais-justice.ts:6
inline const Rgb IRON = {0.09, 0.1, 0.11};
inline const Rgb GOLD = {0.88, 0.69, 0.25};
inline Rgb STEP() { return shade(P().stone, 0.93); }
// palais-justice.ts:12
inline void railing(MeshBuilder& q, double x0, double x1, double z0, double h, bool gilt = false) {
  block(q, x0, x1, z0 - 0.35, z0 + 0.35, 0, 0.6, P().deep);
  const Rgb bar = gilt ? GOLD : IRON;
  block(q, x0, x1, z0 - 0.04, z0 + 0.04, 0.85, 0.95, bar);
  block(q, x0, x1, z0 - 0.05, z0 + 0.05, h - 0.45, h - 0.35, GOLD);
  const double n = jsMax(2, jsRound((x1 - x0) / 0.22));
  for (int i = 1; i < (int)n; i++) {
    const double x = x0 + ((x1 - x0) * i) / n;
    block(q, x - 0.025, x + 0.025, z0 - 0.025, z0 + 0.025, 0.6, h, bar);
    if (i % 2 == 0) prism(q, x, z0, h, h + 0.28, 0.06, 4, GOLD, 0, 0.005);
  }
}
// palais-justice.ts:24
inline void pier(MeshBuilder& q, double x, double z, double w, double h, bool vase = true) {
  block(q, x - w / 2, x + w / 2, z - w / 2, z + w / 2, 0, h, P().stone);
  block(q, x - w / 2 - 0.12, x + w / 2 + 0.12, z - w / 2 - 0.12, z + w / 2 + 0.12, h, h + 0.3, P().trim);
  if (vase) {
    prism(q, x, z, h + 0.3, h + 0.75, w * 0.22, 8, GOLD, 0, w * 0.34);
    prism(q, x, z, h + 0.75, h + 1.3, w * 0.34, 8, GOLD, 0, w * 0.18);
    prism(q, x, z, h + 1.3, h + 1.7, w * 0.08, 6, GOLD, 0, 0.02);
  }
}
// palais-justice.ts:33
inline void gate(MeshBuilder& q, double x0, double x1, double h, double crown) {
  const double xm = (x0 + x1) / 2;
  railing(q, x0, x1, 0, h, false);
  for (double x : {x0 + 0.1, xm, x1 - 0.1}) block(q, x - 0.08, x + 0.08, -0.08, 0.08, 0.6, h + 0.2, GOLD);
  for (double y : {1.6, h * 0.55}) block(q, x0, x1, -0.07, 0.07, y, y + 0.14, GOLD);
  const double w = (x1 - x0) / 2;
  const int n = 10;
  const std::array<V2, 4> uv = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  for (int i = 0; i < n; i++) {
    const double a0 = (double(i) / n) * M_PI, a1 = (double(i + 1) / n) * M_PI;
    const double p0x = xm - jsCos(a0) * w, p0y = h + jsSin(a0) * crown * 0.55, p1x = xm - jsCos(a1) * w, p1y = h + jsSin(a1) * crown * 0.55;
    q.quad({{V3{p0x, p0y, -0.06}, V3{p1x, p1y, -0.06}, V3{p1x, p1y + 0.22, -0.06}, V3{p0x, p0y + 0.22, -0.06}}}, {0, 0, -1}, uv, GOLD, 0);
    q.quad({{V3{p1x, p1y, 0.06}, V3{p0x, p0y, 0.06}, V3{p0x, p0y + 0.22, 0.06}, V3{p1x, p1y + 0.22, 0.06}}}, {0, 0, 1}, uv, GOLD, 0);
  }
  for (int i = 1; i < 8; i++) {
    const double x = x0 + ((x1 - x0) * i) / 8;
    const double t = (x - xm) / w;
    block(q, x - 0.04, x + 0.04, -0.04, 0.04, h, h + std::sqrt(jsMax(0, 1 - t * t)) * crown * 0.55, GOLD);
  }
  box(q, xm, h + crown * 0.62, 0, 0.9, 0.85, 0.1, GOLD, 0);
  box(q, xm, h + crown * 0.62, -0.12, 0.55, 0.55, 0.04, hex("#2a3f7a"), 0);
  prism(q, xm, 0, h + crown * 0.62 + 0.85, h + crown, 0.6, 8, GOLD, 0, 0.25);
  prism(q, xm, 0, h + crown, h + crown + 0.5, 0.08, 4, GOLD, 0, 0.02);
}
// palais-justice.ts:58
inline void arcadeZ(MeshBuilder& q, palaces::F f, double plane, double z0, double z1, double bay, double w, double h) {
  const double n = jsMax(1, jsRound((z1 - z0) / bay));
  const double s = (z1 - z0) / n;
  for (int i = 0; i < (int)n; i++) palaces::archOn(q, f, plane, z0 + s * (i + 0.5), 0.3, w, h, P().dark, 0.08);
}
// palais-justice.ts:63
inline void flight(MeshBuilder& q, double x0, double x1, double z0, double z1, double h, double n) {
  for (int i = 0; i < (int)n; i++) {
    const double za = z0 + ((z1 - z0) * i) / n;
    block(q, x0, x1, za, z1 + 0.01, (h * i) / n, (h * (i + 1)) / n, i % 2 ? STEP() : shade(STEP(), 0.96));
  }
}
}  // namespace justice_ts

// palais-justice.ts:69
inline void palaisJusticeMai(MeshBuilder& q, const Fit& /*fit*/) {
  using namespace justice_ts;
  using namespace palaces;
  const Pal& p = P();
  const double AX = -4;
  railing(q, -30, -18.5, 0, 3.4);  // palais-justice.ts:72
  railing(q, -14.5, AX - 4.2, 0, 3.4);
  railing(q, AX + 4.2, 6.5, 0, 3.4);
  railing(q, 10.5, 14, 0, 3.4);
  for (double x : {-30.0, -24.0}) pier(q, x, 0, 1.0, 3.6);
  for (double x : {-18.5, -14.5, 6.5, 10.5}) pier(q, x, 0, 1.2, 4.6);
  for (double x : {AX - 4.2, AX + 4.2}) pier(q, x, 0, 1.6, 6.2);
  gate(q, -18, -15, 3.6, 2.4);
  gate(q, 7, 10, 3.6, 2.4);
  gate(q, AX - 3.4, AX + 3.4, 5.2, 4.6);
  const double NE = 17;  // palais-justice.ts:84
  {
    RangeOpts ro; ro.eaves = NE; ro.storeys = {Storey{6, 3.3, false, std::nullopt}, Storey{10.8, 2.9, false, std::nullopt}}; ro.bay = 3.9; ro.win = 1.5;
    ro.faces = std::vector<Face>{Face::mx, Face::mz}; ro.rustic = 0.55; ro.rusticTo = 6; ro.quoins = true;
    range(q, 14, 24, 1, 48, p, ro);
  }
  arcadeZ(q, Face::mx, 14, 6, 48, 3.9, 2.4, 4.8);
  mansard(q, 14, 24, 1, 48, NE, 4.2, 1.8, p.slate);
  { DormOpts d; d.round = true; dormers(q, Face::mx, 14, 6, 48, NE + 0.2, 3.9, p, d); }
  slabOn(q, Face::mz, 1, 15.5, 22.5, NE - 1.2, NE - 0.6, 0.3, p.trim);
  const double GE = 14.5;  // palais-justice.ts:93
  {
    RangeOpts ro; ro.eaves = GE; ro.storeys = {Storey{6.5, 3.2, false, std::nullopt}, Storey{10.6, 2.2, false, std::nullopt}}; ro.bay = 3.9; ro.win = 1.5;
    ro.faces = std::vector<Face>{Face::px, Face::mz}; ro.rustic = 0.55; ro.rusticTo = 6.5;
    range(q, -30, -21, 2, 48, p, ro);
  }
  arcadeZ(q, Face::px, -21, 2, 48, 3.9, 2.4, 5);
  block(q, -30, -21, 2, 48, GE - 0.05, GE, p.lead);
  { SideOpts so; so.sides = std::vector<Face>{Face::px, Face::mz}; balustrade(q, -30, -21, 2, 48, GE, p, so); }
  {
    RangeOpts ro; ro.eaves = 24; ro.storeys = {Storey{6, 3.4, false, std::nullopt}, Storey{11, 3.2, false, std::nullopt}, Storey{16, 2.8, false, std::nullopt}}; ro.bay = 3.9; ro.win = 1.6;
    ro.faces = std::vector<Face>{Face::mz}; ro.rustic = 0.55; ro.rusticTo = 6;
    range(q, -30, 24, 48, 70, p, ro);  // palais-justice.ts:101
  }
  mansard(q, -30, 24, 48, 70, 24, 3.4, 1.6, p.slate);
  {
    RangeOpts ro; ro.eaves = 27; ro.storeys = {Storey{6, 3.6, true, std::nullopt}, Storey{12, 3.6, false, std::nullopt}, Storey{18, 3.2, false, std::nullopt}}; ro.bay = 3.9; ro.win = 1.7;
    ro.faces = std::vector<Face>{Face::mz}; ro.rustic = 0.55; ro.rusticTo = 6; ro.cornice = 0.8;
    range(q, -21, 14, 47, 60, p, ro);  // palais-justice.ts:104
  }
  { SideOpts so; so.sides = std::vector<Face>{Face::mz}; balustrade(q, -21, 14, 47, 60, 27, p, so); }
  mansard(q, -20, 13, 48, 59, 27, 2.6, 1.2, p.slate);
  const double X0 = AX - 11, X1 = AX + 11, POD = 4;  // palais-justice.ts:108
  block(q, X0, X1, 44.5, 47, 0, POD, p.deep);
  for (double y = 0.6; y < POD - 0.2; y += 0.6) rectOn(q, Face::mz, 44.5, X0, X1, y - 0.06, y + 0.06, shade(p.deep, 0.85), 0.03);
  flight(q, AX - 8, AX + 8, 36, 44.5, POD, 16);
  for (double s : {-1.0, 1.0}) block(q, AX + s * 8.6 - 0.6, AX + s * 8.6 + 0.6, 36, 44.5, 0, 1.6, p.stone);
  block(q, X0, X1, 47, 48, 0, 29, p.stone);
  for (double x : {AX - 4.6, AX, AX + 4.6}) archOn(q, Face::mz, 47, x, POD, 2.6, 6.2, p.dark, 0.06);
  for (double x : {AX - 4.6, AX, AX + 4.6}) rectOn(q, Face::mz, 47, x - 0.9, x + 0.9, 12.5, 15, p.glass, 0.06);
  const double colX[4] = {AX - 7, AX - 2.4, AX + 2.4, AX + 7};
  for (double x : colX) { ColumnOpts co; co.order = ColumnOrder::doric; column(q, x, 45.6, POD, 16, 0.72, p.stone, co); }
  block(q, X0 - 0.3, X1 + 0.3, 44.6, 47.2, 16, 18.2, p.trim);  // palais-justice.ts:120
  for (double x = X0 + 0.6; x < X1 - 0.4; x += 1.3) rectOn(q, Face::mz, 44.6, x - 0.25, x + 0.25, 16.7, 17.6, p.deep, 0.04);
  block(q, X0 - 0.5, X1 + 0.5, 44.4, 47.4, 18.2, 18.7, p.trim);
  { SideOpts so; so.sides = std::vector<Face>{Face::mz}; balustrade(q, X0, X1, 44.8, 47.2, 18.7, p, so); }
  for (double x : colX) box(q, x, 19.8, 45.4, 0.55, 1.1, 0.55, p.trim, 0);
  for (double x : {AX - 4.6, AX, AX + 4.6}) { archOn(q, Face::mz, 47, x, 21, 1.8, 4.2, p.glass, 0.06); rectOn(q, Face::mz, 47, x - 1.15, x + 1.15, 20.7, 21, p.trim, 0.08); }  // palais-justice.ts:126
  block(q, X0 - 0.6, X1 + 0.6, 46.4, 60.6, 28.2, 29, p.trim);
  block(q, X0, X1, 47.5, 60, 0, 28.2, p.stone);
  squareDome(q, AX, 54, 29, 7.2, 7.4, p.slate, 6, 5.8);  // palais-justice.ts:129
  for (double s : {-1.0, 1.0}) block(q, AX + s * 7.2 - 0.1, AX + s * 7.2 + 0.1, 48.2, 59.8, 29, 29.6, p.lead);
  block(q, AX - 1.2, AX + 1.2, 52.8, 55.2, 36.2, 37.6, p.lead);
  prism(q, AX, 54, 37.6, 39.4, 0.25, 6, GOLD, 0, 0.04);
  box(q, AX, 25, 46.9, 1.2, 1.2, 0.08, hex("#efe9da"), 0);  // palais-justice.ts:135
  box(q, AX, 25, 46.82, 1.32, 1.32, 0.02, GOLD, 0);
}

// palais-justice.ts:138
inline void palaisJusticeHarlay(MeshBuilder& q, const Fit& /*fit*/) {
  using namespace justice_ts;
  using namespace palaces;
  const Pal& p = P();
  const double POD = 5.5, EAVES = 24.5, RIDGE = 30.5, D = 16, W = 31;
  block(q, -W, W, 1.2, D, 0, EAVES - 1.2, p.stone);  // palais-justice.ts:141
  block(q, -W, W, -0.6, 1.2, 0, POD, p.deep);
  for (double y = 0.6; y < POD - 0.2; y += 0.7) rectOn(q, Face::mz, -0.6, -W, W, y - 0.07, y + 0.07, shade(p.deep, 0.84), 0.03);
  for (double x : {-24.4, -18.3, 18.3, 24.4}) archOn(q, Face::mz, -0.6, x, 0, 2.2, 3.8, p.dark, 0.05);
  flight(q, -13, 13, -12, -0.6, POD, 22);
  for (double s : {-1.0, 1.0}) {
    block(q, s * 13.6 - 0.8, s * 13.6 + 0.8, -12.4, -0.6, 0, 2, p.stone);
    block(q, s * 13.6 - 0.9, s * 13.6 + 0.9, -1.6, -0.6, 0, POD + 1.4, p.stone);
  }
  double cols[10];
  for (int i = 0; i < 10; i++) cols[i] = -27.5 + (55.0 * i) / 9;  // palais-justice.ts:152
  for (double x : cols) {
    ColumnOpts co; co.order = ColumnOrder::doric;
    column(q, x, 0.35, POD, 20.6, 0.95, p.stone, co);
    block(q, x - 1.25, x + 1.25, -0.9, 1.2, POD, POD + 0.6, p.trim);
  }
  for (int i = 0; i < 9; i++) {  // palais-justice.ts:157
    const double x = (cols[i] + cols[i + 1]) / 2;
    rectOn(q, Face::mz, 1.2, x - 1.7, x + 1.7, POD + 1.2, 17.6, p.trim, 0.04);
    archOn(q, Face::mz, 1.2, x, POD + 1.4, 2.6, 11.4, p.glass, 0.08);
    rectOn(q, Face::mz, 1.2, x - 1.5, x + 1.5, POD + 1.2, POD + 2.2, p.trim, 0.1);
    prism(q, x, 1.25, 18.4, 18.5, 0.75, 10, p.glass, 0);
  }
  for (double s : {-1.0, 1.0}) {  // palais-justice.ts:164
    block(q, s * W - 1.2, s * W + 1.2, 0.6, 1.5, POD, 20.6, p.trim);
    rectOn(q, Face::mz, 1.2, s * 29.2 - 0.8, s * 29.2 + 0.8, 8, 15, p.glass, 0.08);
  }
  block(q, -W - 0.4, W + 0.4, -0.7, D, 20.6, 21.6, p.trim);  // palais-justice.ts:169
  block(q, -W - 0.4, W + 0.4, -0.5, D, 21.6, 23.1, p.stone);
  for (double x = -W + 0.6; x < W - 0.3; x += 1.53) rectOn(q, Face::mz, -0.5, x - 0.3, x + 0.3, 21.75, 22.95, p.deep, 0.04);
  block(q, -W - 0.9, W + 0.9, -1.2, D + 0.5, 23.1, 23.7, p.trim);
  block(q, -W, W, -0.4, D, 23.7, EAVES, p.stone);
  roof(q, -W - 0.2, W + 0.2, -0.6, D + 0.2, EAVES, RIDGE - EAVES, (D + 0.8) / 2, (D + 0.8) / 2 - 0.001, p.slate);  // palais-justice.ts:175
  block(q, -W + 8.4, W - 8.4, D / 2 - 0.4, D / 2 - 0.2, RIDGE, RIDGE + 0.6, p.lead);
  for (double x : {-18.0, -6.0, 6.0, 18.0}) {
    const double t = 2.8;
    block(q, x - 0.9, x + 0.9, 1.4 + t, 3.2 + t, EAVES, EAVES + 3.2, p.trim);
    roof(q, x - 1.1, x + 1.1, 1.2 + t, 3.4 + t, EAVES + 3.2, 0.9, 1.1, 0.001, p.slate);
    rectOn(q, Face::mz, 1.4 + t, x - 0.5, x + 0.5, EAVES + 0.5, EAVES + 2.6, p.glass, 0.04);
  }
  for (double x : {-24.0, 24.0}) block(q, x - 0.7, x + 0.7, 6.5, 9.5, EAVES + 2, RIDGE + 1.6, p.trim);  // palais-justice.ts:183
  for (double s : {-1.0, 1.0}) for (double z : {4.5, 9.0, 13.5}) rectOn(q, s < 0 ? Face::mx : Face::px, s * W, z - 0.8, z + 0.8, 8, 15, p.glass, 0.06);
}

inline bool justiceHas(const std::string& k) { return k == "palaisJusticeMai" || k == "palaisJusticeHarlay"; }
inline bool justiceBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "palaisJusticeMai") palaisJusticeMai(out, fit); else if (k == "palaisJusticeHarlay") palaisJusticeHarlay(out, fit);
  else return false;
  return true;
}
}  // namespace lmt6
}  // namespace geo
