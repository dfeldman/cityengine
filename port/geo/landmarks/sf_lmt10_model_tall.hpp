// lmT10: sf/districts/model-tall.ts (mira, oneOhOneSecond, oneOhOneSecondAtrium, hiltonFinancialDistrict), model-opus.ts (interContinentalSF),
// batteries.ts (earthworkBattery). Line-by-line; `// model-tall.ts:N` tags. sign() is a documented no-op.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "sf_lmt1.hpp"
#include "facade.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt10 {
namespace model_tall_ts {

inline const Rgb WHITE_PANEL{0.88, 0.89, 0.9};
inline const Rgb MIRA_GLASS{0.45, 0.55, 0.64};
inline const std::array<V2, 4> UVu = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// model-tall.ts:23
inline void mira(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = fit.height > 80 && fit.height < 200 ? fit.height : 129;
  const double y0 = 7;
  const double floors = jsMax(1, jsRound((H - y0) / 3.2));
  const double fh = (H - y0) / floors;
  const double PITCH = 5.5;
  const double DEPTH = 2.2;
  const double panel = surfaceTag("metal");
  const double glassTag = surfaceTag("glass");
  {
    TowerFace f; f.kind = FaceKind::curtain; f.wall = {0.5, 0.52, 0.55}; f.glass = Rgb{0.3, 0.38, 0.44}; f.pitch = 3; f.floor = 5.5;
    faceBand(out, ring, 0, y0, f);
  }
  {
    TowerFace f; f.kind = FaceKind::blank; f.wall = {0.7, 0.72, 0.74}; f.material = "metal";
    faceBand(out, ring, y0, H, f);
  }
  double s = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    const double bays = jsMax(1, jsRound(e.L / PITCH));
    const double bw = e.L / bays;
    for (int k = 0; k < bays; k++) {
      const double su = s + (k + 0.5) * bw;
      for (int f = 0; f < floors; f++) {
        const double t = 0.5 + 0.42 * jsSin(M_PI * 2 * (f / 22.0 + su / 70));
        const double ya = y0 + f * fh;
        const double yb = ya + fh - 0.12;
        const double ua = k * bw;
        const double ub = (k + 1) * bw;
        const double up = ua + (ub - ua) * t;
        auto P = [&](double u, double o, double y) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
        struct Flank { double u0, u1; Rgb c; double tag; };
        const Flank flanks[2] = {t >= 0.5 ? Flank{ua, up, MIRA_GLASS, glassTag} : Flank{ua, up, WHITE_PANEL, panel},
                                 t >= 0.5 ? Flank{up, ub, WHITE_PANEL, panel} : Flank{up, ub, MIRA_GLASS, glassTag}};
        for (const Flank& fl : flanks) {
          const double o0 = fl.u0 == up ? DEPTH : 0;
          const double o1 = fl.u1 == up ? DEPTH : 0;
          const V3 n{e.nx + e.tx * (o0 - o1) * 0.35, 0, e.nz + e.tz * (o0 - o1) * 0.35};
          const double bay = (s + k * bw) / PITCH;
          out.quad({{P(fl.u0, o0, ya), P(fl.u1, o1, ya), P(fl.u1, o1, yb), P(fl.u0, o0, yb)}}, n,
                   std::array<V2, 4>{{{bay, (double)f}, {bay + 0.99, (double)f}, {bay + 0.99, f + 0.99}, {bay, f + 0.99}}}, fl.c, fl.tag);
        }
        out.quad({{P(ua, 0, yb), P(up, DEPTH, yb), P(ub, 0, yb), P(ua, 0, yb)}}, {0, 1, 0}, UVu, WHITE_PANEL, panel);
      }
    }
    s += e.L;
  }
  capPolygon(out, ring, H, {0.62, 0.63, 0.64}, surfaceTag("concrete"));
  {
    double cx = 0, cz = 0;
    for (const P2& q : ring) { cx += q.x / ring.size(); cz += q.z / ring.size(); }
    box(out, cx, H + 2, cz, jsMin(fit.hx, fit.hz) * 0.35, 2, jsMin(fit.hx, fit.hz) * 0.35, {0.7, 0.71, 0.72}, panel);
  }
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    const double n = jsMax(1, jsRound(e.L / PITCH));
    for (int k = 0; k < n; k++) {
      auto P = [&](double t, double y) -> V3 { return {e.a.x + e.tx * t * e.L, y, e.a.z + e.tz * t * e.L}; };
      const double t0 = k / n;
      const double t1 = (k + 1) / n;
      const double tm = (t0 + t1) / 2;
      out.quad({{P(t0, H), P(tm, H + 5), P(tm, H + 5), P(t0, H)}}, {e.nx, 0.4, e.nz}, UVu, WHITE_PANEL, panel);
      out.quad({{P(tm, H + 5), P(t1, H), P(t1, H), P(tm, H + 5)}}, {e.nx, 0.4, e.nz}, UVu, WHITE_PANEL, panel);
    }
  }
}

// model-tall.ts:107
inline void oneOhOneSecond(MeshBuilder& out, const Fit& fit) {
  TowerSpec sp; sp.height = 108;
  { BaseSpec b; b.height = 9; b.face.kind = FaceKind::curtain; b.face.wall = {0.62, 0.6, 0.56}; b.face.glass = Rgb{0.4, 0.5, 0.5}; b.face.pitch = 3; b.face.floor = 6; sp.base = b; }
  { Tier t; t.to = 1; t.face.kind = FaceKind::curtain; t.face.wall = {0.7, 0.72, 0.72}; t.face.glass = Rgb{0.5, 0.62, 0.6}; t.face.pitch = 1.6; t.face.solid = 0.12; t.face.floor = 3.9; t.face.material = "metal"; sp.tiers.push_back(t); }
  sp.roof = Rgb{0.45, 0.46, 0.46};
  { Crown c; c.kind = "parapet"; c.height = 1; sp.crown = c; }
  tower(out, fit, sp);
  const Ring ring = towerRing(fit);
  const double H = fit.height > 70 && fit.height < 160 ? fit.height : 108;
  const EdgeAt e = edgeAt(ring, longestEdge(ring));
  const double cx = e.a.x + e.tx * e.L * 0.7;
  const double cz = e.a.z + e.tz * e.L * 0.7;
  boxAlong(out, cx + e.nx * 2.4, (H + 9) / 2, cz + e.nz * 2.4, e.L * 0.17, (H + 9) / 2, 6, e.heading, {0.84, 0.82, 0.76}, surfaceTag("ashlar"));
  boxAlong(out, cx + e.nx * 2.4, H + 13, cz + e.nz * 2.4, e.L * 0.15, 4, 5.4, e.heading, {0.55, 0.62, 0.62}, surfaceTag("glass"));
}

// model-tall.ts:129
inline void oneOhOneSecondAtrium(MeshBuilder& out, const Fit& fit) {
  const double H = 21;
  Fit f2 = fit; f2.height = H;
  TowerSpec sp; sp.height = H;
  { Tier t; t.to = 1; t.face.kind = FaceKind::curtain; t.face.wall = {0.9, 0.9, 0.88}; t.face.glass = Rgb{0.34, 0.48, 0.64}; t.face.pitch = 3; t.face.floor = 2.6; t.face.material = "glass"; sp.tiers.push_back(t); }
  sp.roof = Rgb{0.9, 0.9, 0.88};
  { Crown c; c.kind = "flat"; sp.crown = c; }
  tower(out, f2, sp);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, longestEdge(ring));
  const double W = jsMin(fit.hx, fit.hz) * 2;
  boxAlong(out, e.a.x + e.tx * e.L / 2 - e.nx * (W / 2 - 1), H + 0.3, e.a.z + e.tz * e.L / 2 - e.nz * (W / 2 - 1),
           e.L / 2 + 1.2, 0.3, W / 2 + 1, e.heading, {0.92, 0.92, 0.9}, surfaceTag("metal"));
}

// model-opus.ts:42
inline void interContinentalSF(MeshBuilder& out, const Fit& fit) {
  TowerSpec sp; sp.height = 104;
  {
    BaseSpec b; b.height = 14; b.face.kind = FaceKind::punched; b.face.wall = {0.82, 0.76, 0.63}; b.face.glass = Rgb{0.24, 0.4, 0.44}; b.face.pitch = 5; b.face.floor = 4.7; b.face.solid = 0.34; b.face.material = "concrete";
    b.canopy = BaseSpec::Canopy{2.2, {0.82, 0.76, 0.63}};
    sp.base = b;
  }
  { Tier t; t.to = 1; t.face.kind = FaceKind::fins; t.face.wall = {0.7, 0.73, 0.71}; t.face.glass = Rgb{0.3, 0.55, 0.58}; t.face.pitch = 5.5; t.face.solid = 0.16; t.face.depth = 0.85; t.face.floor = 3.1; t.face.material = "metal"; sp.tiers.push_back(t); }
  sp.roof = Rgb{0.3, 0.36, 0.38};
  { Crown c; c.kind = "parapet"; c.height = 1.6; c.colour = Rgb{0.72, 0.75, 0.73}; c.material = "metal"; sp.crown = c; }
  tower(out, fit, sp);
}

// model-tall.ts:198
inline void hiltonFinancialDistrict(MeshBuilder& out, const Fit& fit) {
  const Ring ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double xmin = INFINITY, xmax = -INFINITY, zmin = INFINITY, zmax = -INFINITY;
  for (const P2& p : ring) { xmin = jsMin(xmin, p.x); xmax = jsMax(xmax, p.x); zmin = jsMin(zmin, p.z); zmax = jsMax(zmax, p.z); }
  auto depthNear = [&](double x0) -> double {
    double lo = INFINITY, hi = -INFINITY;
    for (const P2& p : ring) if (std::fabs(p.x - x0) < 10) { lo = jsMin(lo, p.z); hi = jsMax(hi, p.z); }
    return hi - lo;
  };
  const double e = depthNear(xmin) < depthNear(xmax) ? -1 : 1;
  const double podEnd = e < 0 ? xmin : xmax, farEnd = e < 0 ? xmax : xmin;
  const double LEN = jsMin(63, (xmax - xmin) * 0.82);
  const double cx = farEnd + e * LEN / 2, cz = (zmin + zmax) / 2;
  const double ZG = jsMin(19.5, (zmax - zmin) / 2);
  const double A = LEN / 2 - 3;
  const double T = 11.5, FLARE = 15, ROOF = 88, PY = 6.5, PYTOP = 92;
  const Rgb wall{0.74, 0.73, 0.7}, rib{0.8, 0.79, 0.76}, glass{0.24, 0.26, 0.29};
  const double concrete = surfaceTag("concrete"), glz = surfaceTag("glass");
  auto X = [&](double x) -> double { return cx + x; };
  auto Z = [&](double z) -> double { return cz + z; };
  const Ring slab = {{X(-A), Z(-T)}, {X(A), Z(-T)}, {X(A), Z(T)}, {X(-A), Z(T)}};
  {
    TowerFace f; f.kind = FaceKind::punched; f.wall = wall; f.glass = glass; f.pitch = 3.1; f.floor = 3.15; f.solid = 0.38; f.material = "concrete";
    faceBand(out, slab, FLARE, ROOF - 3, f);
  }
  for (double s : {-1.0, 1.0}) {
    const double n = jsRound((2 * A) / 3.1);
    for (int k = 1; k < n; k++) {
      const double x = -A + (2 * A * k) / n;
      box(out, X(x), (FLARE + ROOF) / 2, Z(s * (T + 0.3)), 0.22, (ROOF - FLARE) / 2, 0.3, rib, concrete);
    }
    box(out, cx, ROOF - 1.5, Z(s * (T + 0.7)), A, 1.5, 0.7, rib, concrete);
    for (int k = 0; k <= n; k++) {
      const double x = -A + (2 * A * k) / n;
      out.quad({{{X(x) - 0.2, ROOF - 3, Z(s * T)}, {X(x) + 0.2, ROOF - 3, Z(s * T)}, {X(x) + 0.2, ROOF - 3, Z(s * (T + 1.4))}, {X(x) - 0.2, ROOF - 3, Z(s * (T + 1.4))}}}, {0, -1, 0}, UVu, wall, concrete);
      boxAlong(out, X(x), ROOF - 4.6, Z(s * (T + 0.45)), 0.18, 1.6, 0.45, 0, rib, concrete);
    }
    const double k = (ZG - T) / FLARE;
    out.quad({{{X(-A), 0, Z(s * ZG)}, {X(A), 0, Z(s * ZG)}, {X(A), FLARE, Z(s * T)}, {X(-A), FLARE, Z(s * T)}}}, {0, k, s}, UVu, glass, glz);
    for (int f = 1; f < 5; f++) {
      const double y = (f / 5.0) * FLARE, z = ZG + (T - ZG) * (y / FLARE);
      out.quad({{{X(-A), y - 0.18, Z(s * (z + 0.05))}, {X(A), y - 0.18, Z(s * (z + 0.05))}, {X(A), y + 0.18, Z(s * (z + 0.03))}, {X(-A), y + 0.18, Z(s * (z + 0.03))}}}, {0, k, s}, UVu, wall, concrete);
    }
  }
  capPolygon(out, slab, ROOF, {0.6, 0.59, 0.56}, concrete);
  for (double s : {-1.0, 1.0}) {
    const double x0 = X(s * A), x1 = X(s * (A + 3)), xm = (x0 + x1) / 2;
    box(out, xm, (FLARE + PYTOP) / 2, cz, 1.5, (PYTOP - FLARE) / 2, PY, wall, concrete);
    for (double y = FLARE + 2; y < PYTOP - 4; y += 3.15) box(out, x1 + s * 0.02, y, cz, 0.05, 0.75, 0.45, glass, glz);
    const double yb = FLARE + 4;
    out.quad({{{x1, 0, Z(-ZG)}, {x1, 0, Z(ZG)}, {x1, yb, Z(PY)}, {x1, yb, Z(-PY)}}}, {s, 0, 0}, UVu, wall, concrete);
    for (double t : {-1.0, 1.0}) {
      const double nz = t, ny = (ZG - PY) / yb;
      out.quad({{{x0, 0, Z(t * ZG)}, {x1, 0, Z(t * ZG)}, {x1, yb, Z(t * PY)}, {x0, yb, Z(t * PY)}}}, {0, ny, nz}, UVu, wall, concrete);
    }
    for (double t : {-1.0, 1.0}) {
      box(out, xm, PYTOP + 2.5, Z(t * 2.6), 1.5, 2.5, 2.2, wall, concrete);
      box(out, xm, PYTOP + 4.6, Z(t * 2.6), 0.8, 0.45, 1.4, {0.2, 0.2, 0.21}, concrete);
    }
    box(out, xm, PYTOP + 0.4, cz, 1.6, 0.4, PY + 0.2, rib, concrete);
  }
  const double p0 = X(e * (A + 3)), p1 = podEnd;
  const double pm = (p0 + p1) / 2, ph = std::fabs(p1 - p0) / 2, PD = jsMin(12, ZG - 1);
  if (ph > 2) {
    box(out, pm, 7.4, cz, ph, 0.9, PD, wall, concrete);
    box(out, p1 - e * 0.6, 3.25, cz, 0.6, 3.25, PD * 0.7, {0.3, 0.32, 0.34}, glz);
    for (double t : {-1.0, 1.0}) box(out, p1 - e * 2, 3.25, Z(t * (PD - 1.5)), 0.7, 3.25, 0.7, wall, concrete);
    box(out, pm, 9.6, cz, ph * 0.7, 1.3, PD * 0.55, {0.62, 0.22, 0.16}, surfaceTag("tile"));
    box(out, pm, 11.2, cz, ph * 0.45, 0.6, PD * 0.35, {0.62, 0.22, 0.16}, surfaceTag("tile"));
    SignSpec ss; ss.type = "flat"; ss.text = "Hilton"; ss.h = 1.1; ss.face = "roman"; ss.weight = "bold"; ss.colour = Rgb{0.97, 0.97, 0.97}; ss.panel = Rgb{0.12, 0.2, 0.42}; ss.lit = "back";  // model-tall.ts:290
    sign(out, ss, signPoint(p1 + e * 0.15, 7.4, cz, e * SIGN_PI / 2));
  }
}

// batteries.ts:52
inline void earthworkBattery(MeshBuilder& out, const Fit& fit) {
  const Rgb CONCRETE{0.65, 0.64, 0.61}, CONCRETE_DARK{0.48, 0.47, 0.44}, CONCRETE_DARKER{0.42, 0.41, 0.38};
  const Ring ring = towerRing(fit);
  const Rgb GRASS{0.25, 0.33, 0.19};
  const double conc = surfaceTag("concrete");
  const double rise = jsMin(6, jsMax(3, jsMin(fit.hx, fit.hz) * 0.18));
  {
    TowerFace f; f.kind = FaceKind::blank; f.wall = CONCRETE_DARK; f.material = "concrete";
    faceBand(out, ring, -1, 1.6, f);
  }
  lmt1::stripRoof(out, ring, 1.6, rise, GRASS, "concrete");
  const EdgeAt e = edgeAt(ring, longestEdge(ring));
  const double face = jsMin(e.L * 0.7, 60);
  const double fx = e.mid.x - e.nx * 1.2, fz = e.mid.z - e.nz * 1.2;
  boxAlong(out, fx, 2.6, fz, face / 2, 2.6, 1.2, e.heading, CONCRETE_DARK, conc);
  const double doors = jsMax(2, jsRound(face / 12));
  for (int k = 0; k < doors; k++) {
    const double u = -face / 2 + ((k + 0.5) * face) / doors;
    boxAlong(out, fx + e.tx * u + e.nx * 1.22, 1.5, fz + e.tz * u + e.nz * 1.22, 1.3, 1.5, 0.04, e.heading, {0.08, 0.08, 0.08}, 0);
  }
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x; cz += p.z; }
  cx /= ring.size(); cz /= ring.size();
  const int guns = e.L > 60 ? 2 : 1;
  for (int g = 0; g < guns; g++) {
    const double u = guns == 1 ? 0 : (g ? 1 : -1) * jsMin(e.L * 0.25, 30);
    const double gx = cx + e.tx * u, gz = cz + e.tz * u;
    const double R = jsMin(7, jsMin(fit.hx, fit.hz) * 0.3);
    prism(out, gx, gz, 1.6 + rise - 0.6, 1.6 + rise + 0.6, R + 0.8, 20, CONCRETE, conc);
    prism(out, gx, gz, 1.6 + rise + 0.6, 1.6 + rise + 0.65, R, 20, CONCRETE_DARKER, conc);
  }
}

// rebuild-e15.ts:79 — fifteenHundredMissionRebuilt: facade() spec (crown 'sliced')
inline void fifteenHundredMissionRebuilt(MeshBuilder& out, const Fit& fit) {
  FacadeSpec s;
  { Ground g; g.kind = "recessed"; g.storeys = 1; g.depth = 1.2; g.material = "glass"; s.ground = g; }
  { Shaft sh; sh.windows = "balanced"; sh.storeys = 34; sh.material = ""; s.shaft = sh; }
  { Bands bd; bd.aboveGround = "cornice"; bd.belowTop = ""; bd.top = ""; s.bands = bd; }
  { Crown c; c.kind = "sliced"; c.height = 26; c.colour = Rgb{0.8, 0.8, 0.78}; s.crown = c; }
  { Entrance en; en.at = "corner"; en.kind = "recessed"; en.steps = 0; s.entrance = en; }
  s.material = "precast";
  facade(out, fit, s);
}

}  // namespace model_tall_ts

inline bool hasModelTall(const std::string& k) {
  return k == "mira" || k == "oneOhOneSecond" || k == "oneOhOneSecondAtrium" || k == "hiltonFinancialDistrict" || k == "interContinentalSF" || k == "earthworkBattery" || k == "fifteenHundredMissionRebuilt";
}
inline bool buildModelTall(const std::string& k, MeshBuilder& out, const Fit& fit) {
  using namespace model_tall_ts;
  if (k == "mira") mira(out, fit);
  else if (k == "oneOhOneSecond") oneOhOneSecond(out, fit);
  else if (k == "oneOhOneSecondAtrium") oneOhOneSecondAtrium(out, fit);
  else if (k == "hiltonFinancialDistrict") hiltonFinancialDistrict(out, fit);
  else if (k == "interContinentalSF") interContinentalSF(out, fit);
  else if (k == "earthworkBattery") earthworkBattery(out, fit);
  else if (k == "fifteenHundredMissionRebuilt") fifteenHundredMissionRebuilt(out, fit);
  else return false;
  return true;
}

}  // namespace lmt10
}  // namespace geo
