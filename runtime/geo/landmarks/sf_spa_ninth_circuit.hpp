// landmarks/sf/showpieces/ninth-circuit.ts — ninthCircuitCourthouse_19306325 (lmF1, for lmSPa's dispatch). Line by line;
// `// ninth-circuit.ts:N` tags. The edge frame, slab and panel are the file's own (identical to mark-hopkins.ts's, reused from
// sf_spa_mark_hopkins.hpp). File helpers are called as (name)(args).
#pragma once
#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "sf_spa_mark_hopkins.hpp"
#include "parts.hpp"

namespace geo {
namespace spa {
namespace nc_ts {
using mh_ts::Fr;
using mh_ts::frameOf;
using mh_ts::P;
using mh_ts::pt;
using mh_ts::slab;
using mh_ts::panel;
using common_ts::UV;

constexpr double FIXED_ = 0;
constexpr double EMIT = 0.5;
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline double Tconcrete() { return surfaceTag("concrete"); }

// ninth-circuit.ts:52
inline const Rgb GRANITE{0.83, 0.82, 0.78};
inline const Rgb RUSTIC{0.78, 0.77, 0.73};
inline const Rgb JOINT{0.52, 0.52, 0.5};
inline const Rgb VOUSSOIR{0.84, 0.83, 0.79};
inline const Rgb DEEP{0.6, 0.6, 0.57};
inline const Rgb SHADE{0.5, 0.5, 0.48};
inline const Rgb ANNEX{0.83, 0.82, 0.78};
inline const Rgb GLASS{0.2, 0.22, 0.24};
inline const Rgb DARK{0.15, 0.14, 0.13};
inline const Rgb DOOR{0.24, 0.17, 0.11};
inline const Rgb ROOF{0.5, 0.5, 0.5};
inline const Rgb VERDIGRIS{0.33, 0.5, 0.44};
inline const Rgb LAMP{1, 0.88, 0.62};
inline const Rgb PLANT{0.36, 0.48, 0.24};

// ninth-circuit.ts:70
struct YT { double table, base, string, frieze, cornice, eaves, rail, pFrieze, pCornice, pEaves, pRail; };
inline const YT Y{1.1, 12.4, 13.2, 20.8, 22.4, 23.6, 25.0, 24.6, 26.2, 27.4, 28.9};

// ninth-circuit.ts:117
inline void arch(MeshBuilder& out, const Fr& f, double u, double o, double y0, double w, double h, const Rgb& c, int seg = 5, double tag = FIXED_) {
  const double r = w / 2;
  const double spring = y0 + h - r;
  if (spring > y0) (panel)(out, f, u - r, u + r, o, y0, spring, c, tag);
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI - ((double)i / seg) * M_PI;
    const double a1 = M_PI - ((double)(i + 1) / seg) * M_PI;
    out.quad({(P)(f, u, o, spring), (P)(f, u + jsCos(a0) * r, o, spring + jsSin(a0) * r), (P)(f, u + jsCos(a1) * r, o, spring + jsSin(a1) * r), (P)(f, u, o, spring)},
             V3{f.nx, 0, f.nz}, UV, c, tag);
  }
}
// ninth-circuit.ts:130
inline void pediment(MeshBuilder& out, const Fr& f, double u, double y0, double w, double h, double d, const Rgb& c, const Rgb& tym) {
  const double u0 = u - w / 2;
  const double u1 = u + w / 2;
  out.quad({(P)(f, u0, d, y0), (P)(f, u1, d, y0), (P)(f, u, d, y0 + h), (P)(f, u, d, y0 + h)}, V3{f.nx, 0, f.nz}, UV, tym, FIXED_);
  const double k = jsOr1(jsHypot({h, w / 2}));
  out.quad({(P)(f, u0, 0, y0), (P)(f, u0, d, y0), (P)(f, u, d, y0 + h), (P)(f, u, 0, y0 + h)},
           V3{(-f.tx * h) / k, (w / 2) / k, (-f.tz * h) / k}, UV, c, FIXED_);
  out.quad({(P)(f, u, 0, y0 + h), (P)(f, u, d, y0 + h), (P)(f, u1, d, y0), (P)(f, u1, 0, y0)},
           V3{(f.tx * h) / k, (w / 2) / k, (f.tz * h) / k}, UV, c, FIXED_);
}
inline void pediment(MeshBuilder& out, const Fr& f, double u, double y0, double w, double h, double d, const Rgb& c) { (pediment)(out, f, u, y0, w, h, d, c, c); }

// ninth-circuit.ts:144
inline double depthOf(const Ring& ring, const Fr& f) {
  double d = 0;
  for (const P2& p : ring) d = jsMax(d, -((p.x - f.ox) * f.nx + (p.z - f.oz) * f.nz));
  return d;
}

// ninth-circuit.ts:153
inline void courses(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double y1, double step = 0.72) {
  for (double y = y0 + step; y < y1 - 0.15; y += step) (panel)(out, f, u0, u1, 0.03, y - 0.06, y + 0.06, JOINT);
}
// ninth-circuit.ts:158
inline void fan(MeshBuilder& out, const Fr& f, double u, double o, double ys, double r0, double r1, int n) {
  for (int k = 1; k < n; k++) {
    const double a = (M_PI * k) / n;
    const double c = jsCos(a);
    const double sn = jsSin(a);
    const double hw = 0.05;
    out.quad({(P)(f, u + c * r0 + sn * hw, o, ys + sn * r0 - c * hw), (P)(f, u + c * r1 + sn * hw, o, ys + sn * r1 - c * hw),
              (P)(f, u + c * r1 - sn * hw, o, ys + sn * r1 + c * hw), (P)(f, u + c * r0 - sn * hw, o, ys + sn * r0 + c * hw)}, V3{f.nx, 0, f.nz}, UV, JOINT, FIXED_);
  }
}
// ninth-circuit.ts:171
inline void groundArch(MeshBuilder& out, const Fr& f, double u, double w, double h) {
  const double y0 = Y.table + 0.5;
  (arch)(out, f, u, 0.05, y0 - 0.1, w + 1.6, h + 0.9, VOUSSOIR);
  (arch)(out, f, u, 0.08, y0, w, h, GLASS);
  (fan)(out, f, u, 0.07, y0 + h - w / 2, w / 2, w / 2 + 0.8, 6);
  (panel)(out, f, u - w / 2, u + w / 2, 0.1, y0 + h - w / 2 - 0.12, y0 + h - w / 2 + 0.05, DEEP);
  (slab)(out, f, u - 0.3, u + 0.3, 0, 0.22, y0 + h - 0.1, y0 + h + 0.8, GRANITE, Tgranite());
  (slab)(out, f, u - w / 2 - 0.25, u + w / 2 + 0.25, 0, 0.25, y0 - 0.3, y0, GRANITE, Tgranite());
}
// ninth-circuit.ts:183
inline void mezzWindow(MeshBuilder& out, const Fr& f, double u, double w) {
  (panel)(out, f, u - w / 2 - 0.7, u + w / 2 + 0.7, 0.05, Y.base - 2.0, Y.base - 0.6, VOUSSOIR);
  (panel)(out, f, u - w / 2, u + w / 2, 0.07, Y.base - 4.3, Y.base - 2.0, GLASS);
  (slab)(out, f, u - w / 2 - 0.2, u + w / 2 + 0.2, 0, 0.2, Y.base - 4.5, Y.base - 4.3, GRANITE, Tgranite());
}
enum class Ped { tri, seg, none };
// ninth-circuit.ts:190
inline void nobleWindow(MeshBuilder& out, const Fr& f, double u, double w, double y0, double y1, Ped kind) {
  (panel)(out, f, u - w / 2 - 0.35, u + w / 2 + 0.35, 0.05, y0 - 0.2, y1 + 0.3, VOUSSOIR);
  (panel)(out, f, u - w / 2, u + w / 2, 0.08, y0, y1, GLASS);
  (panel)(out, f, u - w / 2, u + w / 2, 0.09, y1 - (y1 - y0) * 0.3, y1 - (y1 - y0) * 0.3 + 0.1, DEEP);
  (slab)(out, f, u - w / 2 - 0.5, u + w / 2 + 0.5, 0, 0.32, y0 - 0.45, y0 - 0.2, GRANITE, Tgranite());
  if (kind == Ped::none) return;
  (slab)(out, f, u - w / 2 - 0.65, u + w / 2 + 0.65, 0, 0.42, y1 + 0.3, y1 + 0.6, GRANITE, Tgranite());
  if (kind == Ped::tri) (pediment)(out, f, u, y1 + 0.6, w + 1.3, 0.85, 0.42, GRANITE, DEEP);
  else {
    (arch)(out, f, u, 0.42, y1 + 0.6 - (w + 1.3) / 2 + 0.75, w + 1.3, (w + 1.3) / 2, GRANITE, 4);
    (panel)(out, f, u - w / 2 - 0.65, u + w / 2 + 0.65, 0.43, y1 + 0.3, y1 + 0.6, GRANITE);
  }
}
// ninth-circuit.ts:207
inline void balustrade(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y, double h, bool urns, double spacing = 0.5) {
  if (u1 - u0 < 0.8) return;
  (slab)(out, f, u0, u1, o - 0.5, o, y, y + 0.22, GRANITE, Tgranite());
  (slab)(out, f, u0 - 0.05, u1 + 0.05, o - 0.55, o + 0.05, y + h - 0.2, y + h, GRANITE, Tgranite());
  (panel)(out, f, u0, u1, o - 0.3, y + 0.22, y + h - 0.2, SHADE);
  for (double u = u0 + spacing / 2; u < u1; u += spacing) (panel)(out, f, u - 0.1, u + 0.1, o - 0.22, y + 0.22, y + h - 0.2, GRANITE);
  const int posts = (int)jsMax(1, jsRound((u1 - u0) / 4.2));
  for (int k = 0; k <= posts; k++) {
    const double u = u0 + ((u1 - u0) * k) / posts;
    (slab)(out, f, u - 0.3, u + 0.3, o - 0.6, o + 0.05, y, y + h + 0.1, GRANITE, Tgranite());
    if (urns) {
      const P2 c = (pt)(f, u, o - 0.27);
      geo::prism(out, c.x, c.z, y + h + 0.1, y + h + 0.7, 0.24, 4, GRANITE, Tgranite(), 0.06);
    }
  }
}
// ninth-circuit.ts:227
inline void cornice(MeshBuilder& out, const Fr& f, double u0, double u1, double yf, double yc, double ye) {
  (panel)(out, f, u0, u1, 0.02, yf, yf + 0.1, JOINT);
  (slab)(out, f, u0 - 0.1, u1 + 0.1, -0.2, 0.18, yf - 0.35, yf, GRANITE, Tgranite());
  (slab)(out, f, u0 - 0.4, u1 + 0.4, -0.3, 0.45, yc, yc + 0.4, GRANITE, Tgranite());
  (panel)(out, f, u0 - 0.4, u1 + 0.4, 0.46, yc + 0.05, yc + 0.35, SHADE);
  (slab)(out, f, u0 - 1.0, u1 + 1.0, -0.4, 1.1, yc + 0.4, ye, GRANITE, Tgranite(), true);
  (panel)(out, f, u0 - 1.0, u1 + 1.0, 1.11, ye - 0.3, ye - 0.22, JOINT);
}
// ninth-circuit.ts:239
inline void wallLantern(MeshBuilder& out, const Fr& f, double u, double y) {
  (slab)(out, f, u - 0.08, u + 0.08, 0, 0.5, y - 0.9, y - 0.1, VERDIGRIS, Tmetal());
  (slab)(out, f, u - 0.28, u + 0.28, 0.35, 0.95, y - 0.1, y + 1.2, VERDIGRIS, Tmetal());
  (slab)(out, f, u - 0.22, u + 0.22, 0.4, 0.9, y + 0.05, y + 1.05, LAMP, EMIT);
  const P2 c = (pt)(f, u, 0.65);
  geo::prism(out, c.x, c.z, y + 1.2, y + 1.75, 0.3, 4, VERDIGRIS, Tmetal(), 0.05);
}
// ninth-circuit.ts:248
inline void lampStandard(MeshBuilder& out, const P2& c) {
  geo::prism(out, c.x, c.z, 0, 0.7, 0.3, 6, VERDIGRIS, Tmetal(), 0.2);
  geo::prism(out, c.x, c.z, 0.7, 3.9, 0.11, 6, VERDIGRIS, Tmetal(), 0.08);
  geo::prism(out, c.x, c.z, 3.9, 4.15, 0.2, 6, VERDIGRIS, Tmetal());
  geo::prism(out, c.x, c.z, 4.15, 4.75, 0.3, 6, LAMP, EMIT, 0.2);
}
inline Fr offsetFr(const Fr& f, double o) { Fr F2 = f; F2.ox = f.ox + f.nx * o; F2.oz = f.oz + f.nz * o; return F2; }
// ninth-circuit.ts:259
inline void entrance(MeshBuilder& out, const Fr& f, double u, double o0, bool steps) {
  const Fr F2 = (offsetFr)(f, o0);
  (arch)(out, F2, u, 0.06, Y.table, 8.2, Y.base - 0.8, VOUSSOIR, 6);
  (arch)(out, F2, u, 0.09, Y.table, 5.0, Y.base - 2.6, GRANITE, 6);
  (fan)(out, F2, u, 0.08, Y.table + Y.base - 0.8 - 4.1, 2.5, 4.1, 11);
  (slab)(out, F2, u - 0.45, u + 0.45, 0, 0.3, Y.base - 2.2, Y.base - 0.4, GRANITE, Tgranite());
  (panel)(out, F2, u - 1.1, u + 1.1, 0.12, Y.table + 6.9, Y.table + 8.6, GLASS);
  (slab)(out, F2, u - 1.6, u + 1.6, 0, 0.35, Y.table + 6.4, Y.table + 6.7, GRANITE, Tgranite());
  for (int s : {-1, 1}) {
    (slab)(out, F2, u + s * 1.55 - 0.32, u + s * 1.55 + 0.32, 0, 0.6, Y.table, Y.table + 4.0, GRANITE, Tgranite());
    for (double y = Y.table + 0.6; y < Y.table + 4; y += 0.7) (slab)(out, F2, u + s * 1.55 - 0.38, u + s * 1.55 + 0.38, 0, 0.66, y, y + 0.22, VOUSSOIR, Tgranite());
  }
  (panel)(out, F2, u - 1.15, u + 1.15, 0.12, Y.table, Y.table + 3.8, DOOR);
  for (double du : {-0.55, 0.0, 0.55}) (panel)(out, F2, u + du - 0.03, u + du + 0.03, 0.13, Y.table + 0.2, Y.table + 3.6, DARK);
  (slab)(out, F2, u - 2.1, u + 2.1, 0, 0.75, Y.table + 4.0, Y.table + 4.9, GRANITE, Tgranite());
  (pediment)(out, F2, u, Y.table + 4.9, 4.5, 1.25, 0.75, GRANITE, DEEP);
  for (int s : {-1, 1}) (wallLantern)(out, F2, u + s * 3.4, Y.table + 3.2);
  if (!steps) return;
  const double run = 2.0;
  StairOpts so;
  so.anchor = "top"; so.riser = 0.16; so.run = run; so.colour = GRANITE; so.material = "granite";
  geo::stair(out, (pt)(F2, u - 2.0, 0), (pt)(F2, u + 2.0, 0), 0, Y.table, so);
  for (int s : {-1, 1}) {
    const double c0 = u + s * 3.3;
    (slab)(out, F2, c0 - 1.3, c0 + 1.3, 0, run + 0.3, 0, Y.table + 0.1, RUSTIC, Tgranite());
    const P2 c = (pt)(F2, c0, run / 2 + 0.1);
    geo::prism(out, c.x, c.z, Y.table + 0.1, Y.table + 0.55, 0.45, 8, VERDIGRIS, Tmetal(), 1.05);
    geo::prism(out, c.x, c.z, Y.table + 0.55, Y.table + 0.8, 0.95, 8, PLANT, FIXED_, 0.85);
  }
}

// ninth-circuit.ts:297
inline void oldBase(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double top) {
  const Fr F2 = (offsetFr)(f, o);
  (panel)(out, F2, u0, u1, 0, 0, top, GRANITE, Tgranite());
  (panel)(out, F2, u0, u1, 0.01, Y.table, Y.base, RUSTIC, Tgranite());
  (slab)(out, F2, u0 - 0.05, u1 + 0.05, -0.2, 0.25, 0, Y.table, RUSTIC, Tgranite());
  (courses)(out, F2, u0, u1, Y.table, Y.base);
  (slab)(out, F2, u0 - 0.25, u1 + 0.25, -0.3, 0.35, Y.base, Y.string, GRANITE, Tgranite());
}
// ninth-circuit.ts:307
inline void range(MeshBuilder& out, const Fr& f, double u0, double u1, bool street, double pitch = 5.0) {
  (oldBase)(out, f, u0, u1, 0, Y.eaves);
  (cornice)(out, f, u0, u1, Y.frieze, Y.cornice, Y.eaves);
  (balustrade)(out, f, u0 - 0.6, u1 + 0.6, 0.6, Y.eaves, Y.rail - Y.eaves, false, 0.75);
  const double span = u1 - u0;
  if (span < 3) return;
  const int n = (int)jsMax(1, jsRound(span / pitch));
  const double bay = span / n;
  for (int i = 0; i < n; i++) {
    const double u = u0 + bay * (i + 0.5);
    (groundArch)(out, f, u, jsMin(2.4, bay * 0.5), 5.4);
    (mezzWindow)(out, f, u, jsMin(1.5, bay * 0.32));
    (nobleWindow)(out, f, u, jsMin(1.8, bay * 0.36), Y.string + 1.0, Y.frieze - 1.75, Ped::tri);
    (panel)(out, f, u - 1.2, u + 1.2, 0.04, Y.frieze + 0.25, Y.cornice - 0.25, VOUSSOIR);
  }
  if (street) (balustrade)(out, f, u0 + 0.6, u1 - 0.6, 1.7, 0, 1.0, false, 0.8);
}

enum class PK { tower, grand, gable, window };
// ninth-circuit.ts:336
inline void pavilion(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double depth, PK kind, bool mass = true) {
  const Fr F2 = (offsetFr)(f, o0);
  const double w = u1 - u0;
  const double um = (u0 + u1) / 2;
  if (mass) {
    if (o0 > 0.05) (slab)(out, f, u0, u1, -0.2, o0, 0, Y.pEaves, GRANITE, Tgranite());
    (slab)(out, f, u0, u1, -depth, 0, Y.eaves - 0.2, Y.pEaves, GRANITE, Tgranite());
  }
  (oldBase)(out, f, u0, u1, o0 + 0.01, Y.pEaves);
  (cornice)(out, F2, u0, u1, Y.pFrieze, Y.pCornice, Y.pEaves);
  (balustrade)(out, F2, u0 - 0.7, u1 + 0.7, 0.7, Y.pEaves, Y.pRail - Y.pEaves, true, 0.6);
  if (mass && depth > 3) {
    const Fr sideL = (frameOf)((pt)(F2, u0 - 0.7, 0.7 - depth), (pt)(F2, u0 - 0.7, 0.7));
    const Fr sideR = (frameOf)((pt)(F2, u1 + 0.7, 0.7), (pt)(F2, u1 + 0.7, 0.7 - depth));
    for (const Fr& s : {sideL, sideR}) (balustrade)(out, s, 0.6, s.L - 0.6, 0, Y.pEaves, Y.pRail - Y.pEaves, false, 0.9);
  }
  for (double e : {u0 + 0.75, u1 - 0.75}) {
    for (double d : {-0.42, 0.42}) {
      (slab)(out, F2, e + d - 0.27, e + d + 0.27, 0, 0.3, Y.string, Y.pFrieze - 0.35, GRANITE, Tgranite());
      (slab)(out, F2, e + d - 0.36, e + d + 0.36, 0, 0.4, Y.pFrieze - 1.0, Y.pFrieze - 0.35, VOUSSOIR, Tgranite());
    }
  }
  auto upper = [&](double u, Ped ped, double ww = 1.9) {
    (nobleWindow)(out, F2, u, ww, Y.string + 1.2, Y.string + 6.3, ped);
    (nobleWindow)(out, F2, u, 1.4, Y.string + 8.1, Y.pFrieze - 1.3, Ped::none);
  };
  if (kind == PK::tower) {
    (groundArch)(out, F2, um, jsMin(2.6, w * 0.3), 5.8);
    (mezzWindow)(out, F2, um, 1.5);
    upper(um, Ped::tri);
    const double a0 = u0 + 0.2;
    const double a1 = u1 - 0.2;
    (slab)(out, F2, a0, a1, jsMin(-4, 0.9 - depth), 0.9, Y.pEaves, Y.pRail + 0.6, GRANITE, Tgranite());
    (slab)(out, F2, a0 - 0.2, a1 + 0.2, jsMin(-4, 0.9 - depth) - 0.2, 1.1, Y.pRail + 0.6, Y.pRail + 0.9, GRANITE, Tgranite());
    for (double u : {a0 + 0.4, a1 - 0.4}) {
      const P2 c = (pt)(F2, u, 0.5);
      geo::prism(out, c.x, c.z, Y.pRail + 0.9, Y.pRail + 1.2, 0.25, 6, GRANITE, Tgranite(), 0.35);
      geo::prism(out, c.x, c.z, Y.pRail + 1.2, Y.pRail + 1.8, 0.38, 6, GRANITE, Tgranite(), 0.1);
    }
    return;
  }
  if (kind == PK::grand) {
    (entrance)(out, f, um, o0, true);
    const double side = jsMin(4.6, w / 2 - 2.2);
    for (int s : {-1, 1}) {
      const double u = um + s * side;
      (groundArch)(out, F2, u, 2.0, 4.6);
      (mezzWindow)(out, F2, u, 1.4);
      upper(u, Ped::none, 1.6);
    }
    upper(um, Ped::seg, 2.0);
    (panel)(out, F2, um - 2.8, um + 2.8, 0.06, Y.pFrieze - 0.9, Y.pFrieze - 0.1, DEEP);
    (panel)(out, F2, um - 2.2, um + 2.2, 0.04, Y.base - 0.6, Y.base - 0.1, VOUSSOIR);
    return;
  }
  if (kind == PK::gable) {
    (entrance)(out, f, um, o0, true);
    upper(um, Ped::seg);
    (pediment)(out, F2, um, Y.pEaves, w + 1.6, 3.0, 1.1, VOUSSOIR, DEEP);
    (slab)(out, F2, u0 - 0.8, u1 + 0.8, -3, 1.1, Y.pEaves - 0.01, Y.pEaves + 0.15, GRANITE, Tgranite());
    return;
  }
  (groundArch)(out, F2, um, 2.8, 6.2);
  (mezzWindow)(out, F2, um, 1.6);
  upper(um, Ped::seg);
  if (w > 9) {
    for (int s : {-1, 1}) {
      const double c = um + s * jsMin(3.6, w / 2 - 1.9);
      (arch)(out, F2, c, 0.06, Y.table + 5.4, 1.0, 1.0, VOUSSOIR, 4);
      (arch)(out, F2, c, 0.06, Y.table + 6.4, 1.0, 0.5, VOUSSOIR, 4);
      upper(c, Ped::none, 1.2);
    }
  }
}

// ninth-circuit.ts:418
inline P2 seventh(MeshBuilder& out, const Fr& F, double tw0, double tw1) {
  const double L = F.L;
  const double gw = 9.5;
  (pavilion)(out, F, 0, tw0, 0.5, tw0, PK::tower);
  (pavilion)(out, F, L - tw1, L, 0.5, tw1, PK::tower);
  (pavilion)(out, F, L - tw1 - gw, L - tw1, 1.1, 10, PK::gable);
  (range)(out, F, tw0, L - tw1 - gw, true, 5.0);
  for (double u : {tw0 + 4, L * 0.35, L * 0.6, L - tw1 - gw - 3}) (lampStandard)(out, (pt)(F, u, 4.6));
  return (pt)(F, L - tw1 - gw / 2, -5);
}

// ninth-circuit.ts:431
inline void annexWall(MeshBuilder& out, const Fr& f, double top) {
  const double L = f.L;
  (panel)(out, f, 0, L, 0, 0, top, ANNEX, Tgranite());
  (panel)(out, f, 0, L, 0.01, Y.table, 8.6, RUSTIC, Tgranite());
  (slab)(out, f, -0.05, L + 0.05, -0.2, 0.25, 0, Y.table, RUSTIC, Tgranite());
  (courses)(out, f, 0, L, Y.table, 8.6, 0.6);
  (slab)(out, f, -0.2, L + 0.2, -0.3, 0.3, 8.6, 9.2, ANNEX, Tgranite());
  (slab)(out, f, -0.6, L + 0.6, -0.4, 0.7, top - 1.0, top, ANNEX, Tgranite(), true);
  (slab)(out, f, -0.3, L + 0.3, -0.3, 0.15, top, top + 1.1, ANNEX, Tgranite());
  if (L < 5) return;
  const int n = (int)jsMax(1, jsRound((L - 2) / 4.4));
  const double step = (L - 2) / n;
  for (int i = 0; i < n; i++) {
    const double u = 1 + step * (i + 0.5);
    (panel)(out, f, u - 0.75, u + 0.75, 0.06, 2.6, 5.4, GLASS);
    (panel)(out, f, u - 0.75, u + 0.75, 0.06, 6.3, 7.9, GLASS);
    (nobleWindow)(out, f, u, 1.4, 10.6, 14.4, i % 2 ? Ped::none : Ped::tri);
    (panel)(out, f, u - 0.7, u + 0.7, 0.06, 16.4, 19.0, GLASS);
    (panel)(out, f, u - 0.6, u + 0.6, 0.06, 20.0, 21.4, GLASS);
  }
}

enum class Kind { front, range, pavilion, tower, step, annex };
// ninth-circuit.ts:461
inline void ninthCircuit(MeshBuilder& out, const Fit& fit) {
  const Ring raw = common_ts::rawRing(fit);
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  const Ring ring0 = area >= 0 ? raw : Ring(raw.rbegin(), raw.rend());
  const Ring ring = geo::lmt9::simplifyRing(ring0, 0.6);
  const int n = (int)ring.size();
  auto edge = [&](int i) -> Fr { return (frameOf)(ring[((i % n) + n) % n], ring[(((i + 1) % n) + n) % n]); };

  int iF = 0;
  for (int i = 1; i < n; i++) if (edge(i).L > edge(iF).L) iF = i;
  const Fr F = edge(iF);
  const double deepest = (depthOf)(ring, F);
  auto depthAt = [&](const P2& p) -> double { return -((p.x - F.ox) * F.nx + (p.z - F.oz) * F.nz); };

  std::vector<Kind> kinds;
  auto alongF = [&](const P2& p) -> double { return (p.x - F.ox) * F.tx + (p.z - F.oz) * F.tz; };
  for (int i = 0; i < n; i++) {
    if (i == iF) { kinds.push_back(Kind::front); continue; }
    const Fr f = edge(i);
    const P2 mid = (pt)(f, f.L / 2, 0);
    if (depthAt(mid) > deepest - 19) { kinds.push_back(Kind::annex); continue; }
    if ((i == (iF + 1) % n || i == (iF - 1 + n) % n) && f.L < 13) { kinds.push_back(Kind::tower); continue; }
    if (f.L < 6) { kinds.push_back(Kind::step); continue; }
    const Fr prev = edge(i - 1);
    const Fr next = edge(i + 1);
    const bool outIn = (prev.tx * f.nx + prev.tz * f.nz) > 0.7 && (next.tx * f.nx + next.tz * f.nz) < -0.7;
    kinds.push_back(outIn && f.L < 22 ? Kind::pavilion : Kind::range);
  }
  // ninth-circuit.ts:492
  std::optional<int> nMission, nStevenson;
  for (int i = 0; i < n; i++) {
    if (kinds[i] != Kind::pavilion) continue;
    const P2 mid = (pt)(edge(i), edge(i).L / 2, 0);
    std::optional<int>& j = alongF(mid) > F.L / 2 ? nMission : nStevenson;
    if (!j || depthAt(mid) < depthAt((pt)(edge(*j), edge(*j).L / 2, 0))) j = i;
  }
  const double tw0 = kinds[(iF - 1 + n) % n] == Kind::tower ? edge(iF - 1).L : 9;
  const double tw1 = kinds[(iF + 1) % n] == Kind::tower ? edge(iF + 1).L : 9;

  for (int i = 0; i < n; i++) {
    const Fr f = edge(i);
    const bool mission = alongF((pt)(f, f.L / 2, 0)) > F.L / 2;
    switch (kinds[i]) {
      case Kind::front: break;
      case Kind::annex: (annexWall)(out, f, Y.cornice + 0.6); break;
      case Kind::tower: (pavilion)(out, f, 0, f.L, 0, 0, PK::tower, false); break;
      case Kind::step: {
        const bool tall = kinds[(i + 1) % n] == Kind::pavilion || kinds[(i - 1 + n) % n] == Kind::pavilion;
        (oldBase)(out, f, 0, f.L, 0, tall ? Y.pEaves : Y.eaves);
        if (tall) (cornice)(out, f, 0, f.L, Y.pFrieze, Y.pCornice, Y.pEaves);
        else (cornice)(out, f, 0, f.L, Y.frieze, Y.cornice, Y.eaves);
        break;
      }
      case Kind::pavilion:
        (pavilion)(out, f, 0, f.L, 0, 12, (nMission && *nMission == i) ? PK::grand : PK::window);
        break;
      case Kind::range:
        (range)(out, f, 0, f.L, true);
        if (mission && f.L > 15) (lampStandard)(out, (pt)(f, f.L / 2, 4.6));
        break;
    }
  }
  const P2 flag = (seventh)(out, F, tw0, tw1);
  std::optional<P2> grand;
  if (nMission) grand = (pt)(edge(*nMission), edge(*nMission).L / 2, -5);

  geo::capPolygon(out, ring, Y.eaves, ROOF, Tconcrete());

  // ninth-circuit.ts:532
  struct FlagAt { P2 p; double y0, h; };
  std::vector<FlagAt> flags{{flag, Y.pEaves, 12}};
  if (grand) flags.push_back({*grand, Y.pEaves, 10});
  for (const FlagAt& fa : flags) {
    const P2& p = fa.p;
    const double y0 = fa.y0, h = fa.h;
    geo::prism(out, p.x, p.z, y0, y0 + 0.6, 0.35, 6, GRANITE, Tgranite());
    geo::prism(out, p.x, p.z, y0 + 0.6, y0 + h, 0.1, 6, Rgb{0.86, 0.86, 0.84}, Tmetal(), 0.06);
    geo::prism(out, p.x, p.z, y0 + h, y0 + h + 0.5, 0.18, 6, Rgb{0.82, 0.66, 0.3}, FIXED_, 0.02);
  }
}

}  // namespace nc_ts

inline bool hasNinthCircuit(const std::string& k) { return k == "ninthCircuitCourthouse_19306325"; }
inline bool buildNinthCircuit(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "ninthCircuitCourthouse_19306325") { nc_ts::ninthCircuit(out, fit); return true; }
  return false;
}

}  // namespace spa
}  // namespace geo
