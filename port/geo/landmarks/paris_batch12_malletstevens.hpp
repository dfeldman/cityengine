// landmarks/paris/batch12/malletstevens.ts — villaAllatini, villaDreyfus, hotelMartel, villaReifenberg, hotelMalletStevens (one parametric villa).
// Line-by-line; `// malletstevens.ts:N`. guimard.ts panel/lump (:38, :44) are file-local here. Names in geo::malletstevens_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"

namespace geo {
namespace malletstevens_ts {
// malletstevens.ts:16 — everything tunable about one villa
struct Spec {
  Rgb white, frame, glass, roof;
  double floors, FH;
  double sillH, stripH, stripFrac, mullion;
  double slabK, slabFrac, slabOut, slabT;
  double doorT, doorW, doorH;
  double boxT, boxW, boxD, boxH;
  double rail;
  double towerT, towerR, towerRise;
};
// malletstevens.ts:35
inline Spec BASE() {
  Spec s;
  s.white = hex("#f1efe8"); s.frame = hex("#26292b"); s.glass = hex("#33424b"); s.roof = hex("#9a9893");
  s.floors = 3; s.FH = 3.1; s.sillH = 0.8; s.stripH = 1.4; s.stripFrac = 0.8; s.mullion = 1.5;
  s.slabK = 1; s.slabFrac = 0.5; s.slabOut = 1.2; s.slabT = 0.28;
  s.doorT = 0.2; s.doorW = 1.2; s.doorH = 2.3;
  s.boxT = 0.65; s.boxW = 4; s.boxD = 3; s.boxH = 2.6; s.rail = 1.0;
  s.towerT = 0; s.towerR = 0; s.towerRise = 0;
  return s;
}
// malletstevens.ts:43
inline Spec ALLATINI() { Spec s = BASE(); s.floors = 3; s.slabK = 2; s.slabFrac = 0.45; s.boxT = 0.3; s.boxW = 3.6; s.doorT = 0.75; return s; }
inline Spec DREYFUS() { Spec s = BASE(); s.floors = 2; s.FH = 3.2; s.stripFrac = 0.7; s.slabK = 1; s.slabFrac = 0.6; s.boxW = 0; s.rail = 0.9; s.doorT = 0.5; return s; }
inline Spec MARTEL() {
  Spec s = BASE(); s.floors = 3; s.FH = 3.2; s.slabK = 2; s.slabFrac = 0.4; s.boxT = 0.2; s.boxW = 3.2; s.boxH = 2.4;
  s.towerT = 0.82; s.towerR = 1.5; s.towerRise = 2.8; s.doorT = 0.35; return s;
}
inline Spec REIFENBERG() { Spec s = BASE(); s.floors = 4; s.FH = 3.0; s.stripFrac = 0.72; s.slabK = 2; s.slabFrac = 0.55; s.slabOut = 1.5; s.boxT = 0.6; s.boxW = 3.4; s.doorT = 0.2; return s; }
inline Spec HOTEL_MS() { Spec s = BASE(); s.floors = 4; s.FH = 3.1; s.stripFrac = 0.85; s.slabK = 2; s.slabFrac = 0.9; s.slabOut = 1.0; s.boxT = 0.5; s.boxW = 3; s.boxD = 2.5; s.doorT = 0.5; return s; }

// guimard.ts:38 — a vertical quad along an edge from s0 to s1, offset out by `off`
inline void panel(MeshBuilder& out, const EdgeAt& e, double s0, double s1, double y0, double y1, const Rgb& c, double off, double tag = 0) {
  auto p = [&](double s) -> std::array<double, 2> { return {e.a.x + e.tx * s + e.nx * off, e.a.z + e.tz * s + e.nz * off}; };
  const auto A = p(s0), B = p(s1);
  out.quad({{V3{A[0], y0, A[1]}, V3{B[0], y0, B[1]}, V3{B[0], y1, B[1]}, V3{A[0], y1, A[1]}}}, V3{e.nx, 0, e.nz}, UVQ, c, tag);
}
// guimard.ts:44 — a box sitting on the edge at s, its centre `off` out
inline void lump(MeshBuilder& out, const EdgeAt& e, double s, double off, double y0, double y1, double w, double d, const Rgb& c) {
  const double cx = e.a.x + e.tx * s + e.nx * off, cz = e.a.z + e.tz * s + e.nz * off;
  const double ux = e.tx * w / 2, uz = e.tz * w / 2, vx = e.nx * d / 2, vz = e.nz * d / 2;
  auto P = [&](double a, double b, double y) -> V3 { return {cx + ux * a + vx * b, y, cz + uz * a + vz * b}; };
  auto side = [&](double a0, double b0, double a1, double b1, const V3& n) {
    out.quad({{P(a0, b0, y0), P(a1, b1, y0), P(a1, b1, y1), P(a0, b0, y1)}}, n, UVQ, c, 0);
  };
  side(-1, 1, 1, 1, V3{e.nx, 0, e.nz}); side(1, -1, -1, -1, V3{-e.nx, 0, -e.nz});
  side(1, 1, 1, -1, V3{e.tx, 0, e.tz}); side(-1, -1, -1, 1, V3{-e.tx, 0, -e.tz});
  out.quad({{P(-1, -1, y1), P(-1, 1, y1), P(1, 1, y1), P(1, -1, y1)}}, V3{0, 1, 0}, UVQ, c, 0);
}

// malletstevens.ts:50
inline void villa(MeshBuilder& out, const Fit& fit, const Spec& sp) {
  const Ring ring = towerRing(fit);
  const double top = sp.floors * sp.FH;
  TowerFace stucco;
  stucco.kind = FaceKind::punched; stucco.wall = sp.white; stucco.glass = sp.glass; stucco.floor = sp.FH; stucco.pitch = 4; stucco.solid = 0.78; stucco.material = "stucco";
  faceBand(out, ring, 0, top, stucco);
  TowerFace blank;
  blank.kind = FaceKind::blank; blank.wall = sp.white; blank.material = "stucco";
  faceBand(out, ring, top, top + 0.45, blank);
  capPolygon(out, ring, top + 0.02, sp.roof, 0);
  std::vector<int> fronts;
  for (int i = 0; i < (int)ring.size(); i++) { const EdgeAt e = edgeAt(ring, i); if (-e.nz > 0.6 && e.L > 3) fronts.push_back(i); }
  int mainI = fronts.empty() ? 0 : fronts[0];
  for (int i : fronts) if (edgeAt(ring, i).L > edgeAt(ring, mainI).L) mainI = i;
  const double metal = surfaceTag("metal");
  for (int i : fronts) {
    const EdgeAt e = edgeAt(ring, i);
    const double L = e.L;
    const bool isMain = i == mainI;
    const double s0 = L * (1 - sp.stripFrac) / 2, s1 = L - s0;
    // malletstevens.ts:60 — glazed strip windows in dark frames
    for (int k = 0; k < sp.floors; k++) {
      const double y0 = k * sp.FH + sp.sillH, y1 = y0 + sp.stripH;
      const double a = k == 0 ? L * 0.5 : s0, b = k == 0 ? L - 0.7 : s1;
      if (b - a < 1) continue;
      panel(out, e, a, b, y0, y1, sp.glass, 0.04);
      lump(out, e, (a + b) / 2, 0.06, y0 - 0.08, y0 + 0.04, b - a, 0.12, sp.frame);
      lump(out, e, (a + b) / 2, 0.06, y1 - 0.04, y1 + 0.08, b - a, 0.12, sp.frame);
      const double n = jsMax(1, jsRound((b - a) / sp.mullion));
      for (int m = 0; m <= n; m++) lump(out, e, a + (b - a) * m / n, 0.06, y0, y1, 0.07, 0.12, sp.frame);
    }
    if (!isMain) continue;
    // malletstevens.ts:72 — the door
    const double ds = L * sp.doorT;
    panel(out, e, ds - sp.doorW / 2, ds + sp.doorW / 2, 0, sp.doorH, sp.frame, 0.05, metal);
    lump(out, e, ds, 0.2, sp.doorH, sp.doorH + 0.1, sp.doorW + 0.6, 0.45, sp.white);
    // malletstevens.ts:76 — the cantilevered slab
    if (sp.slabFrac > 0) {
      const double w = L * sp.slabFrac, c = jsMin(jsMax(ds, w / 2), L - w / 2), y = sp.slabK * sp.FH;
      lump(out, e, c, sp.slabOut / 2, y - sp.slabT, y, w, sp.slabOut, sp.white);
      lump(out, e, c, sp.slabOut - 0.04, y, y + 0.9, w, 0.08, sp.white);
    }
    // malletstevens.ts:82 — the stair tower
    if (sp.towerR > 0) {
      const double s = L * sp.towerT, cx = e.a.x + e.tx * s + e.nx * (sp.towerR * 0.35), cz = e.a.z + e.tz * s + e.nz * (sp.towerR * 0.35);
      prism(out, cx, cz, 0, top + sp.towerRise, sp.towerR, 18, sp.white, surfaceTag("stucco"));
      lump(out, e, s, sp.towerR * 0.35 + sp.towerR, 0.6, top + sp.towerRise - 0.8, 0.9, 0.12, sp.glass);
      for (int k = 1; k < sp.floors + 1; k++) lump(out, e, s, sp.towerR * 0.35 + sp.towerR, k * sp.FH - 0.05, k * sp.FH + 0.05, 1.0, 0.16, sp.frame);
      prism(out, cx, cz, top + sp.towerRise, top + sp.towerRise + 0.12, sp.towerR + 0.1, 18, sp.roof);
    }
    // malletstevens.ts:89 — the roof: a set-back box with a strip window, and a thin railing
    if (sp.boxW > 0) {
      const double s = L * sp.boxT;
      lump(out, e, s, -sp.boxD / 2 - 1.2, top + 0.45, top + 0.45 + sp.boxH, sp.boxW, sp.boxD, sp.white);
      panel(out, e, s - sp.boxW * 0.4, s + sp.boxW * 0.4, top + 1.2, top + 2.0, sp.glass, -1.2 + 0.02 + 0.0);
    }
    if (sp.rail > 0) {
      const double n = jsMax(2, jsRound(L / 1.2));
      for (int r = 0; r <= n; r++) lump(out, e, 0.1 + (L - 0.2) * r / n, 0.0, top + 0.45, top + 0.45 + sp.rail, 0.04, 0.04, sp.frame);
      lump(out, e, L / 2, 0.0, top + 0.45 + sp.rail, top + 0.45 + sp.rail + 0.04, L - 0.2, 0.05, sp.frame);
    }
  }
}
}  // namespace malletstevens_ts

// malletstevens.ts:107
inline void villaAllatini(MeshBuilder& out, const Fit& fit) { malletstevens_ts::villa(out, fit, malletstevens_ts::ALLATINI()); }
inline void villaDreyfus(MeshBuilder& out, const Fit& fit) { malletstevens_ts::villa(out, fit, malletstevens_ts::DREYFUS()); }
inline void hotelMartel(MeshBuilder& out, const Fit& fit) { malletstevens_ts::villa(out, fit, malletstevens_ts::MARTEL()); }
inline void villaReifenberg(MeshBuilder& out, const Fit& fit) { malletstevens_ts::villa(out, fit, malletstevens_ts::REIFENBERG()); }
inline void hotelMalletStevens(MeshBuilder& out, const Fit& fit) { malletstevens_ts::villa(out, fit, malletstevens_ts::HOTEL_MS()); }

}  // namespace geo
