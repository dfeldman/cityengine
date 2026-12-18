// lmT16: sf/harrison-waterfront.ts (redsJavaHouse, hiDive, main401, fremont390) and sf/hospitals.ts (cpmcVanNess, zuckerbergSFGH, daviesDuboceTower).
// Line-by-line; `// file.ts:N` tags. Names live in geo::lmt16::hw_ts. sign() is a documented no-op.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "sf_ec4_helpers.hpp"
#include "sf_lmt2_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt16 {
namespace hw_ts {

using sf_ec4_ts::orientedBox;
using sf_ec4_ts::outward;

// harrison-waterfront.ts:9
inline double len(const Ring& r, int i) { const P2 a = r[i], b = r[(i + 1) % r.size()]; return jsHypot({b.x - a.x, b.z - a.z}); }
// harrison-waterfront.ts:10 — stable sort by descending length
inline std::vector<int> byLength(const Ring& r) {
  std::vector<int> ix;
  for (size_t i = 0; i < r.size(); i++) ix.push_back((int)i);
  std::stable_sort(ix.begin(), ix.end(), [&](int i, int j) { return len(r, j) - len(r, i) < 0; });
  return ix;
}

inline TowerFace mkFace(FaceKind k, const Rgb& wall, const std::optional<Rgb>& glass, const char* mat) {
  TowerFace f; f.kind = k; f.wall = wall; f.glass = glass; f.material = mat; return f;
}

// harrison-waterfront.ts:12
inline void redsJavaHouse(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.94, 0.93, 0.9};
  TowerSpec sp; sp.height = 4;
  { Tier t; t.to = 1; t.face = mkFace(FaceKind::punched, WHITE, Rgb{0.22, 0.26, 0.3}, "clapboard"); t.face.pitch = 2.6; t.face.floor = 4; t.face.solid = 0.62; sp.tiers.push_back(t); }
  { Crown c; c.kind = "parapet"; c.height = 0.5; c.colour = WHITE; c.material = "clapboard"; sp.crown = c; }
  tower(out, fit, sp);
  const Ring ring = towerRing(fit);
  const double H = jsMin(4.5, jsMax(3.4, fit.height));
  const std::vector<int> bl = byLength(ring);
  for (size_t q = 0; q < bl.size() && q < 2; q++) {
    const int i = bl[q];
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = outward(ring, i);
    const double L = len(ring, i);
    const double mx = (a.x + b.x) / 2 + o.x * 0.12, mz = (a.z + b.z) / 2 + o.z * 0.12;
    orientedBox(out, mx, H + 0.9, mz, jsMin(L / 2 - 0.3, 4.5), 0.55, 0.06, (b.x - a.x) / L, (b.z - a.z) / L, WHITE, 0);
    {  // harrison-waterfront.ts:42
      SignSpec ss; ss.type = "flat"; ss.text = "RED'S JAVA HOUSE"; ss.h = 0.62; ss.face = "slab"; ss.colour = Rgb{0.78, 0.1, 0.1}; ss.lit = "none";
      sign(out, ss, signPoint(mx + o.x * 0.08, H + 0.62, mz + o.z * 0.08, jsAtan2(o.x, o.z)));
    }
    for (double t : {0.2, 0.8}) {
      const double px = a.x + (b.x - a.x) * t + o.x * 0.05, pz = a.z + (b.z - a.z) * t + o.z * 0.05;
      orientedBox(out, px, 1.6, pz, 0.45, 0.6, 0.02, (b.x - a.x) / L, (b.z - a.z) / L, t < 0.5 ? Rgb{0.9, 0.75, 0.2} : Rgb{0.25, 0.4, 0.7}, 0);
    }
  }
}

// harrison-waterfront.ts:33
inline void hiDive(MeshBuilder& out, const Fit& fit) {
  const Rgb TEAL{0.38, 0.52, 0.5};
  TowerSpec sp; sp.height = 5;
  { Tier t; t.to = 1; t.face = mkFace(FaceKind::punched, TEAL, Rgb{0.2, 0.24, 0.26}, "clapboard"); t.face.pitch = 2.4; t.face.floor = 5; t.face.solid = 0.55; sp.tiers.push_back(t); }
  { Crown c; c.kind = "hip"; c.height = 2.2; c.inset = 0; c.colour = Rgb{0.32, 0.36, 0.36}; c.material = "tile"; sp.crown = c; }
  tower(out, fit, sp);
  const Ring ring = towerRing(fit);
  const int i = byLength(ring)[0];
  const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = outward(ring, i);
  const double L = len(ring, i), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
  const double D = 3.6;
  const Rgb WOOD{0.36, 0.24, 0.16};
  const double cx = (a.x + b.x) / 2 + o.x * D / 2, cz = (a.z + b.z) / 2 + o.z * D / 2;
  orientedBox(out, cx, 0.3, cz, L / 2, 0.3, D / 2, ux, uz, {0.5, 0.38, 0.26}, surfaceTag("clapboard"));
  for (double t : {-0.5, 0.5}) orientedBox(out, cx + ux * t * L, 1.0, cz + uz * t * L, 0.06, 0.4, D / 2, ux, uz, WOOD, 0);
  const double ex = cx + o.x * D / 2, ez = cz + o.z * D / 2;
  orientedBox(out, ex, 1.35, ez, L / 2, 0.06, 0.06, ux, uz, WOOD, 0);
  for (double s = -L / 2; s <= L / 2 + 1e-6; s += 1.8) orientedBox(out, ex + ux * s, 0.95, ez + uz * s, 0.06, 0.35, 0.06, ux, uz, WOOD, 0);
  for (double t : {-0.3, 0.05, 0.4}) {
    const double x = cx + ux * t * L, z = cz + uz * t * L;
    box(out, x, 1.5, z, 0.04, 0.9, 0.04, {0.25, 0.25, 0.25}, 0);
    box(out, x, 2.45, z, 1.1, 0.08, 1.1, {0.85, 0.3, 0.2}, 0);
  }
}

// harrison-waterfront.ts:63
inline void main401(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.94, 0.94, 0.92};
  TowerSpec sp; sp.height = 26;
  { BaseSpec b; b.height = 4; b.face = mkFace(FaceKind::punched, {0.78, 0.78, 0.76}, Rgb{0.2, 0.25, 0.28}, "concrete"); b.face.pitch = 3; b.face.floor = 4; b.face.solid = 0.45; sp.base = b; }
  { Tier t; t.to = 1; t.face = mkFace(FaceKind::bands, WHITE, Rgb{0.36, 0.46, 0.52}, "stucco"); t.face.floor = 2.95; t.face.solid = 0.5; sp.tiers.push_back(t); }
  { Crown c; c.kind = "parapet"; c.height = 1; c.colour = WHITE; c.material = "stucco"; sp.crown = c; }
  tower(out, fit, sp);
  const Ring ring = towerRing(fit);
  for (double y = 4 + 2.95; y < fit.height - 1; y += 2.95) {
    for (size_t k = 0; k < ring.size(); k++) {
      const int i = (int)k;
      const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = outward(ring, i);
      const double L = len(ring, i);
      if (L < 3) continue;
      const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L, mx = (a.x + b.x) / 2 + o.x * 0.7, mz = (a.z + b.z) / 2 + o.z * 0.7;
      orientedBox(out, mx, y - 0.1, mz, L / 2 + 0.6, 0.1, 0.7, ux, uz, WHITE, surfaceTag("concrete"));
      orientedBox(out, mx + o.x * 0.65, y + 0.45, mz + o.z * 0.65, L / 2 + 0.6, 0.45, 0.03, ux, uz, {0.55, 0.62, 0.66}, surfaceTag("glass"));
    }
  }
}

// harrison-waterfront.ts:92
inline void fremont390(MeshBuilder& out, const Fit& fit) {
  const Rgb GREY{0.6, 0.62, 0.61};
  TowerSpec sp; sp.height = 8.5;
  { Tier t; t.to = 1; t.face = mkFace(FaceKind::punched, GREY, Rgb{0.26, 0.3, 0.32}, "concrete"); t.face.pitch = 3.8; t.face.floor = 4.1; t.face.solid = 0.3; sp.tiers.push_back(t); }
  { Crown c; c.kind = "parapet"; c.height = 0.9; c.colour = GREY; c.material = "concrete"; sp.crown = c; }
  tower(out, fit, sp);
  const Ring ring = towerRing(fit);
  for (size_t k = 0; k < ring.size(); k++) {
    const int i = (int)k;
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = outward(ring, i);
    const double L = len(ring, i);
    if (L < 4) continue;
    const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
    for (int f = 0; f < 2; f++) for (double dy : {0.36, 0.66}) {
      orientedBox(out, (a.x + b.x) / 2 + o.x * 0.05, f * 4.1 + 4.1 * (0.14 + 0.72 * dy), (a.z + b.z) / 2 + o.z * 0.05, L / 2 - 0.4, 0.03, 0.03, ux, uz, GREY, 0);
    }
  }
  const int i = byLength(ring)[0];
  const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = outward(ring, i);
  const double L = len(ring, i);
  orientedBox(out, a.x + (b.x - a.x) * 0.7 + o.x * 0.08, 5.6, a.z + (b.z - a.z) * 0.7 + o.z * 0.08, 2.2, 0.9, 0.04, (b.x - a.x) / L, (b.z - a.z) / L, {0.8, 0.12, 0.12}, 0);
}

// hospitals.ts:9
inline Ring clipZ(const Ring& ring, double z0) {
  Ring out;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const bool ain = a.z >= z0, bin = b.z >= z0;
    if (ain) out.push_back(a);
    if (ain != bin) { const double t = (z0 - a.z) / (b.z - a.z); out.push_back({a.x + (b.x - a.x) * t, z0}); }
  }
  return out;
}

// hospitals.ts:23
inline void cpmcVanNess(MeshBuilder& out, const Fit& fit) {
  const Rgb PANEL{0.64, 0.65, 0.66}, GRANITE{0.24, 0.24, 0.25}, GLASS{0.24, 0.31, 0.37};
  const Ring ring = towerRing(fit);
  const double PODIUM = 22;
  {
    Fit f = fit; f.height = PODIUM;
    TowerSpec sp; sp.height = PODIUM;
    { BaseSpec b; b.height = 6; b.face = mkFace(FaceKind::curtain, GRANITE, Rgb{0.18, 0.2, 0.22}, "granite"); b.face.pitch = 3; b.face.floor = 6; sp.base = b; }
    { Tier t; t.to = PODIUM; t.face = mkFace(FaceKind::bands, PANEL, GLASS, "metal"); t.face.solid = 0.72; t.face.floor = 4.0; sp.tiers.push_back(t); }
    sp.roof = Rgb{0.5, 0.5, 0.5};
    tower(out, f, sp);
  }
  double z1 = -std::numeric_limits<double>::infinity(), z0 = std::numeric_limits<double>::infinity();
  for (const P2& p : ring) { z1 = jsMax(z1, p.z); z0 = jsMin(z0, p.z); }
  Ring flip;
  for (const P2& p : ring) flip.push_back({p.x, -p.z});
  Ring tw = clipZ(flip, -z0 - jsMin(34, (z1 - z0) * 0.4));
  for (P2& p : tw) p = {p.x, -p.z};
  std::reverse(tw.begin(), tw.end());
  if (tw.size() >= 3) {
    const double H = 64;
    Fit f = fit; f.ring = tw; f.height = H;
    TowerSpec sp; sp.height = H;
    { BaseSpec b; b.height = PODIUM; b.face = mkFace(FaceKind::bands, PANEL, GLASS, "metal"); b.face.solid = 0.6; b.face.floor = 4.0; sp.base = b; }
    { Tier t; t.to = H - 6; t.face = mkFace(FaceKind::bands, PANEL, GLASS, "metal"); t.face.solid = 0.5; t.face.floor = 3.8; sp.tiers.push_back(t); }
    { Tier t; t.to = H; t.face = mkFace(FaceKind::fins, {0.62, 0.63, 0.64}, Rgb{0.3, 0.32, 0.34}, "metal"); t.face.pitch = 0.8; t.face.solid = 0.5; t.face.depth = 0.15; t.face.floor = 6; sp.tiers.push_back(t); }
    sp.roof = Rgb{0.45, 0.45, 0.45};
    tower(out, f, sp);
    double xmin = std::numeric_limits<double>::infinity(), xmax = -std::numeric_limits<double>::infinity(), zmin = std::numeric_limits<double>::infinity();
    for (const P2& p : tw) { xmin = jsMin(xmin, p.x); xmax = jsMax(xmax, p.x); zmin = jsMin(zmin, p.z); }
    for (double x : {xmin + 4, xmax - 4}) box(out, x, (PODIUM + H - 6) / 2 + 2, zmin - 0.3, 4.2, (H - 6 - PODIUM) / 2 + 2, 0.35, GLASS, surfaceTag("glass"));
  }
  double xa = std::numeric_limits<double>::infinity(), xb = -std::numeric_limits<double>::infinity();
  for (const P2& p : ring) { xa = jsMin(xa, p.x); xb = jsMax(xb, p.x); }
  for (double x = xa + 20; x < xb - 10; x += 30) box(out, x, 14, z0 - 0.25, 2, 8, 0.3, {0.32, 0.33, 0.34}, surfaceTag("metal"));
}

// hospitals.ts:64
inline void zuckerbergSFGH(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const Rgb WHITE{0.93, 0.94, 0.94}, BRICK{0.42, 0.2, 0.17}, GLASS{0.3, 0.42, 0.44};
  const double P = 11, TOP = 34, FL = 3.3;
  {
    TowerSpec sp; sp.height = P;
    { Tier t; t.to = 1; t.face = mkFace(FaceKind::curtain, WHITE, GLASS, "metal"); t.face.pitch = 2.4; t.face.floor = 4; t.face.solid = 0.1; sp.tiers.push_back(t); }
    sp.roof = Rgb{0.62, 0.62, 0.6};
    { Crown c; c.kind = "flat"; sp.crown = c; }
    tower(out, fit, sp);
  }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = BRICK; f.material = "brick"; faceBand(out, insetRing(ring, -0.06), P - 3, P + 0.6, f); }
  const Ring d = insetRing(ring, 3);
  { TowerFace f = mkFace(FaceKind::curtain, {0.75, 0.8, 0.8}, GLASS, "glass"); f.pitch = 1.6; f.floor = FL; f.solid = 0.06; faceBand(out, d, P, TOP, f); }
  capPolygon(out, d, TOP, {0.6, 0.6, 0.6}, surfaceTag("concrete"));
  const double metal = surfaceTag("metal");
  const auto band = [&](const Ring& r0, const Ring& r1, double y) {
    if (r0.size() != r1.size()) return;
    for (size_t i = 0; i < r0.size(); i++) {
      const size_t j = (i + 1) % r0.size();
      out.quad({{{r0[i].x, y, r0[i].z}, {r1[i].x, y, r1[i].z}, {r1[j].x, y, r1[j].z}, {r0[j].x, y, r0[j].z}}}, {0, 1, 0}, UVQ, WHITE, metal);
    }
  };
  const Ring shelf = insetRing(d, -1.1);
  for (double y = P + FL; y < TOP - 0.5; y += FL) { band(d, shelf, y + 0.12); band(d, shelf, y); }
  for (size_t i = 0; i < d.size(); i++) {
    const EdgeAt e = edgeAt(d, (int)i);
    const double n = jsMax(1, jsRound(e.L / 2.2));
    for (int k = 0; k <= n - 1; k++) {
      const double u = -e.L / 2 + (k + 0.5) * (e.L / n);
      boxAlong(out, e.mid.x + e.tx * u + e.nx * 0.55, (P + TOP) / 2, e.mid.z + e.tz * u + e.nz * 0.55, 0.07, (TOP - P) / 2, 0.55, e.heading, WHITE, metal);
    }
  }
  const Ring crown = insetRing(d, -1.1);
  for (double y : {TOP + 0.1, TOP + 3.2}) band(d, crown, y);
  for (size_t i = 0; i < crown.size(); i++) {
    const EdgeAt e = edgeAt(crown, (int)i);
    const double n = jsMax(1, jsRound(e.L / 0.9));
    for (int k = 0; k < n; k++) {
      const double u = -e.L / 2 + (k + 0.5) * (e.L / n);
      boxAlong(out, e.mid.x + e.tx * u, TOP + 1.65, e.mid.z + e.tz * u, 0.05, 1.55, 0.5, e.heading, WHITE, metal);
    }
  }
}

// hospitals.ts:109 daviesConcrete
inline void daviesConcrete(MeshBuilder& out, const Fit& fit, double H) {
  const Rgb DAVIES{0.62, 0.62, 0.59};
  Fit f = fit; f.height = H;
  TowerSpec sp; sp.height = H;
  { BaseSpec b; b.height = 3.5; b.face = mkFace(FaceKind::blank, {0.55, 0.55, 0.52}, std::nullopt, "concrete"); sp.base = b; }
  { Tier t; t.to = H; t.face = mkFace(FaceKind::fins, DAVIES, Rgb{0.2, 0.22, 0.24}, "concrete"); t.face.pitch = 1.8; t.face.solid = 0.55; t.face.depth = 0.7; t.face.floor = 3.8; sp.tiers.push_back(t); }
  sp.roof = Rgb{0.5, 0.5, 0.48};
  { Crown c; c.kind = "parapet"; c.height = 1; c.colour = DAVIES; c.material = "concrete"; sp.crown = c; }
  tower(out, f, sp);
}

// hospitals.ts:122
inline void daviesDuboceTower(MeshBuilder& out, const Fit& fit) {
  const double H = 15;
  daviesConcrete(out, fit, H);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 0));
  const double conc = surfaceTag("concrete");
  const Rgb SHAFT{0.68, 0.68, 0.65};
  const double shafts[2][4] = {{-e.L * 0.2, 4, 22, 8}, {e.L * 0.22, 2.5, 19, 9}};
  for (const auto& s : shafts) {
    const double u = s[0], o = s[1], h = s[2], w = s[3];
    const double x = e.mid.x + e.tx * u + e.nx * (o - 3), z = e.mid.z + e.tz * u + e.nz * (o - 3);
    boxAlong(out, x, h / 2, z, w / 2, h / 2, 3.5, e.heading, SHAFT, conc);
    boxAlong(out, x - e.nx * 0.6, h + 0.6, z - e.nz * 0.6, w / 2 - 0.8, 0.6, 2.9, e.heading, SHAFT, conc);
    for (double y : {h * 0.35, h * 0.7}) boxAlong(out, x + e.nx * 3.52, y, z + e.nz * 3.52, w / 2 - 0.3, 0.06, 0.04, e.heading, {0.55, 0.55, 0.52}, conc);
  }
}

}  // namespace hw_ts

inline bool hasHw(const std::string& k) {
  return k == "redsJavaHouse" || k == "hiDive" || k == "main401" || k == "fremont390" || k == "cpmcVanNess" || k == "zuckerbergSFGH" || k == "daviesDuboceTower";
}
inline bool buildHw(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "redsJavaHouse") hw_ts::redsJavaHouse(out, fit);
  else if (k == "hiDive") hw_ts::hiDive(out, fit);
  else if (k == "main401") hw_ts::main401(out, fit);
  else if (k == "fremont390") hw_ts::fremont390(out, fit);
  else if (k == "cpmcVanNess") hw_ts::cpmcVanNess(out, fit);
  else if (k == "zuckerbergSFGH") hw_ts::zuckerbergSFGH(out, fit);
  else if (k == "daviesDuboceTower") hw_ts::daviesDuboceTower(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
