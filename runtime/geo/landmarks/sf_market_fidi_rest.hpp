// landmarks/sf/market-fidi.ts — the six rows the recipe/tower-row generator could not say (they carry hand code: colonnade, prism, boxAlong).
// unionTrustBank :72, market1017 :625, firstNationalBankNorCal :848, market1000 :1504, market1201 :1912, jackson368BrownBrick :3661.
// Line-by-line; `// market-fidi.ts:N` tags. signText() is a documented no-op (signage.hpp).
#pragma once
#include <optional>
#include <string>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "models.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_market_fidi_rest_ts {

inline TowerFace mfFace(FaceKind k, const Rgb& wall, const char* material) { TowerFace f; f.kind = k; f.wall = wall; f.material = material; return f; }

// market-fidi.ts:72 unionTrustBank
inline void unionTrustBank(MeshBuilder& out, const Fit& fit) {
  const Rgb STONE{0.8, 0.78, 0.73}, GLASS{0.2, 0.22, 0.22};  // :73-74
  TowerFace wall; wall.kind = FaceKind::punched; wall.wall = STONE; wall.glass = GLASS; wall.floor = 7.2; wall.pitch = 6.5; wall.solid = 0.42; wall.arched = true; wall.head = "architrave"; wall.material = "granite";  // :75
  BaseSpec base; base.height = 1.6; base.face = mfFace(FaceKind::blank, Rgb{0.7, 0.68, 0.64}, "granite");  // :78
  Tier t0; t0.to = 17; t0.face = wall; t0.cornice = TierCornice{1.3, 1.1, STONE};  // :80
  Tier t1; t1.to = 1.0; t1.face = mfFace(FaceKind::blank, STONE, "ashlar"); t1.inset = 0.7;  // :81
  Crown cr; cr.kind = "balustrade"; cr.height = 1.0; cr.colour = STONE; cr.material = "ashlar"; cr.pier = true;  // :83
  TowerSpec spec; spec.height = 20; spec.base = base; spec.tiers = {t0, t1}; spec.crown = cr;
  tower(out, fit, spec);  // :76
  const Ring ring = towerRing(fit);  // :85
  for (size_t i = 0; i < ring.size(); i++) {  // :86
    const EdgeAt e = edgeAt(ring, (int)i);  // :87
    if (e.L < 8) continue;  // :88
    ColonnadeOpts co; co.order = ColumnOrder::ionic; co.colour = STONE; co.material = "granite"; co.radius = 0.6; co.out = 0.35; co.entablature = 0.01; co.tier = ColumnTier::far;
    colonnade(out, e.a, e.b, 1.6, 13.6, jsMax(2, jsRound(e.L / 6.5)), co);  // :89
  }
}

// market-fidi.ts:625 market1017
inline void market1017(MeshBuilder& out, const Fit& fit) {
  const Rgb STONE{0.9, 0.89, 0.85}, SHADE{0.78, 0.77, 0.73}, GLASS{0.42, 0.55, 0.49}, FRAME{0.13, 0.27, 0.2};  // :626-629
  const double G = jsMax(0, fit.grade ? *fit.grade : 0);  // :630
  const double H = 27;  // :631
  const double BASE = 4.6, WIN0 = 5.6, WIN1 = 20.2, ENT0 = 20.6, ENT1 = 23.2;  // :632
  TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.16, 0.16, 0.17}; bf.glass = Rgb{0.15, 0.17, 0.19}; bf.pitch = 3; bf.floor = BASE; bf.material = "metal";  // :635
  BaseSpec base; base.height = BASE; base.face = bf;
  Tier t0; t0.to = 1; t0.face = mfFace(FaceKind::blank, STONE, "ashlar");  // :636
  CornicePlace cp; cp.at = ENT1; cp.depth = 1.2; cp.height = 0.7; cp.colour = STONE;  // :637
  Crown cr; cr.kind = "parapet"; cr.height = 1.4; cr.colour = STONE; cr.material = "ashlar";  // :638
  TowerSpec spec; spec.height = H; spec.base = base; spec.tiers = {t0}; spec.cornices = {cp}; spec.crown = cr;
  tower(out, fit, spec);  // :633
  const Ring ring = towerRing(fit);  // :640
  // the street front: the longest edge facing most nearly -z
  int k = 0; double best = -INFINITY;  // :642
  for (int i = 0; i < (int)ring.size(); i++) {  // :643
    const EdgeAt e = edgeAt(ring, i);  // :644
    const double d = -e.nz * jsMin(1, e.L / 8);  // :645
    if (d > best) { best = d; k = i; }  // :646
  }
  const EdgeAt e = edgeAt(ring, k);  // :648
  auto at = [&](double u, double out_) -> P2 { return P2{e.a.x + e.tx * u + e.nx * out_, e.a.z + e.tz * u + e.nz * out_}; };  // :649
  const double L = e.L;  // :650
  // the great window between the columns: the glass, then its grid standing on it
  const double w0 = 0.29 * L, w1 = 0.71 * L, wm = (w0 + w1) / 2, ww = w1 - w0;  // :652
  {
    const P2 c = at(wm, 0.06);  // :654
    boxAlong(out, c.x, G + (WIN0 + WIN1) / 2, c.z, ww / 2, (WIN1 - WIN0) / 2, 0.05, e.heading, GLASS, surfaceTag("glass"));  // :655
  }
  const double fr = surfaceTag("metal");  // :657
  for (int i = 0; i <= 5; i++) {  // :658
    const P2 c = at(w0 + (i / 5.0) * ww, 0.16);  // :659
    boxAlong(out, c.x, G + (WIN0 + WIN1) / 2, c.z, i == 0 || i == 5 ? 0.22 : 0.12, (WIN1 - WIN0) / 2, 0.08, e.heading, FRAME, fr);  // :660
  }
  for (int j = 0; j <= 6; j++) {  // :662
    const P2 c = at(wm, 0.17);  // :663
    boxAlong(out, c.x, G + WIN0 + (j / 6.0) * (WIN1 - WIN0), c.z, ww / 2, j == 0 || j == 6 ? 0.22 : 0.11, 0.08, e.heading, FRAME, fr);  // :664
  }
  // a sill under it, standing out
  { const P2 c = at(wm, 0.35); boxAlong(out, c.x, G + WIN0 - 0.35, c.z, ww / 2 + 0.6, 0.25, 0.35, e.heading, SHADE, surfaceTag("ashlar")); }  // :667
  // the two colossal columns (colonnade sets n columns at (i + 1/2)/n of its run)
  ColonnadeOpts co; co.order = ColumnOrder::corinthian; co.colour = STONE; co.material = "ashlar"; co.radius = jsMin(1.05, L * 0.065); co.out = 1.1; co.entablature = 0.01; co.flutes = true;
  colonnade(out, at(-0.1 * L, 0), at(1.1 * L, 0), G + BASE + 0.2, ENT0 - BASE - 0.4, 2, co);  // :671
  // the entablature across the whole front, lettered FURNITURE
  { const P2 c = at(L / 2, 0.45); boxAlong(out, c.x, G + (ENT0 + ENT1) / 2, c.z, L / 2, (ENT1 - ENT0) / 2, 0.45, e.heading, STONE, surfaceTag("ashlar")); }  // :674
  { const P2 c = at(L / 2, 0.92); signText(out, "FURNITURE", c.x, G + ENT0 + (ENT1 - ENT0) * 0.4, c.z, 1.0, Rgb{0.36, 0.36, 0.34}, e.heading); }  // :675
}

// market-fidi.ts:848 firstNationalBankNorCal
inline void firstNationalBankNorCal(MeshBuilder& out, const Fit& fit) {
  const Rgb STONE{0.84, 0.8, 0.7}, DARK{0.2, 0.22, 0.24};  // :849-850
  TowerFace hall; hall.kind = FaceKind::punched; hall.wall = STONE; hall.glass = DARK; hall.floor = 7; hall.pitch = 4.6; hall.solid = 0.45; hall.arched = true; hall.material = "ashlar";  // :851
  TowerFace shaft; shaft.kind = FaceKind::punched; shaft.wall = STONE; shaft.glass = DARK; shaft.floor = 3.4; shaft.pitch = 3.4; shaft.solid = 0.5; shaft.material = "ashlar";  // :852
  TowerFace bf; bf.kind = FaceKind::punched; bf.wall = Rgb{0.78, 0.74, 0.65}; bf.glass = DARK; bf.floor = 4.5; bf.pitch = 5; bf.solid = 0.4; bf.material = "granite";  // :856
  BaseSpec base; base.height = 4.5; base.face = bf;
  CornicePlace cp; cp.at = 5; cp.depth = 0.5; cp.height = 0.6; cp.colour = STONE;  // :857
  Tier t0; t0.to = 15; t0.face = hall; t0.cornice = TierCornice{1.0, 1.0, STONE};  // :859
  Tier t1; t1.to = 38.5; t1.face = shaft; t1.cornice = TierCornice{1.2, 1.2, STONE};  // :860
  Tier t2; t2.to = 1.0; t2.face = mfFace(FaceKind::blank, STONE, "ashlar"); t2.inset = 0.4;  // :861
  Crown cr; cr.kind = "balustrade"; cr.height = 1.0; cr.colour = STONE; cr.material = "ashlar"; cr.pier = true;  // :864
  TowerSpec spec; spec.height = 43; spec.base = base; spec.cornices = {cp}; spec.tiers = {t0, t1, t2}; spec.roof = Rgb{0.55, 0.53, 0.5}; spec.crown = cr;
  tower(out, fit, spec);  // :853
  const Ring ring = towerRing(fit);  // :866
  for (size_t i = 0; i < ring.size(); i++) {  // :867
    const EdgeAt e = edgeAt(ring, (int)i);  // :868
    if (e.L < 8) continue;  // :869
    ColonnadeOpts co; co.order = ColumnOrder::ionic; co.colour = STONE; co.material = "ashlar"; co.radius = 0.4; co.out = 0.3; co.entablature = 0.01; co.tier = ColumnTier::far;
    colonnade(out, e.a, e.b, 4.5, 14.5, jsMax(2, jsRound(e.L / 4.6)), co);  // :870
  }
}

// market-fidi.ts:1504 market1000
inline void market1000(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM{0.93, 0.91, 0.86}, GLASS{0.22, 0.25, 0.28}, SHOP{0.12, 0.12, 0.13};  // :1505
  TowerFace f0; f0.kind = FaceKind::punched; f0.wall = CREAM; f0.glass = GLASS; f0.pitch = 3; f0.floor = 3.6; f0.solid = 0.6; f0.material = "stucco";  // :1509
  BaseSpec base; base.height = 4; base.face = mfFace(FaceKind::blank, SHOP, "stucco");  // :1508
  Tier t0; t0.to = 1; t0.face = f0; t0.cornice = TierCornice{0.5, 0.5, CREAM};
  Crown cr; cr.kind = "parapet"; cr.height = 0.6; cr.colour = CREAM; cr.material = "stucco";  // :1510
  TowerSpec spec; spec.height = 15; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
  tower(out, fit, spec);  // :1506
  // the rounded corner at the wedge's EAST point: the vertex furthest along +x
  const Ring ring = towerRing(fit); const size_t n = ring.size();  // :1516
  size_t best = 0;  // :1517
  for (size_t i = 1; i < n; i++) if (ring[i].x > ring[best].x) best = i;  // :1518
  const P2 v = ring[best];  // :1519
  double sx = 0, sz = 0;  // :1520
  for (const P2& p : ring) sx += p.x;
  for (const P2& p : ring) sz += p.z;
  const double gx = sx / n, gz = sz / n;
  const double dl = jsOr1(jsHypot({gx - v.x, gz - v.z}));  // :1521
  const double R = 3.0, cx = v.x + (gx - v.x) / dl * 2.2, cz = v.z + (gz - v.z) / dl * 2.2;  // :1522
  const double y0 = 0, H = 15;  // :1523
  prism(out, cx, cz, y0, y0 + H, R, 12, CREAM, surfaceTag("stucco"));  // :1524
  // the drum's windows, the punched rhythm carried round the curve
  for (int f = 0; f < 4; f++) for (int k = -2; k <= 2; k++) {  // :1526
    const double th = k * 0.42, wx = cx + jsSin(th) * (R + 0.06), wz = cz + jsCos(th) * (R + 0.06);  // :1527
    box(out, wx, y0 + 2.2 + f * 3.6, wz, 0.45, 0.8, 0.05, GLASS, 0);  // :1528
  }
  // a dentilled cap over the drum, a little wider than the shaft
  prism(out, cx, cz, y0 + H, y0 + H + 0.7, R + 0.4, 12, CREAM, surfaceTag("stucco"));  // :1531
}

// market-fidi.ts:1880 frontEdgeIndex — the ring edge that faces local -z
inline int frontEdgeIndex(const Ring& ring) {
  int best = 0; double bestNz = INFINITY;  // :1881
  for (int i = 0; i < (int)ring.size(); i++) { const EdgeAt e = edgeAt(ring, i); if (e.nz < bestNz) { bestNz = e.nz; best = i; } }  // :1882
  return best;  // :1883
}

// market-fidi.ts:1912 market1201
inline void market1201(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.9, 0.9, 0.87}, BLUE{0.12, 0.25, 0.5}, DARK{0.1, 0.1, 0.12};  // :1913
  BaseSpec base; base.height = 6.2; base.face = mfFace(FaceKind::blank, DARK, "glass");  // :1917
  Tier t0; t0.to = 1; t0.face = mfFace(FaceKind::blank, WHITE, "stucco");  // :1918
  Crown cr; cr.kind = "parapet"; cr.height = 0.4; cr.colour = WHITE; cr.material = "stucco";  // :1919
  TowerSpec spec; spec.height = 8; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
  tower(out, fit, spec);  // :1915
  const Ring ring = towerRing(fit); const EdgeAt e = edgeAt(ring, frontEdgeIndex(ring));  // :1921
  // the blue fascia along the front, and six fluted columns standing proud of the glass
  boxAlong(out, e.mid.x + e.nx * 0.3, 6.9, e.mid.z + e.nz * 0.3, e.L / 2, 0.6, 0.15, e.heading, BLUE, 0);  // :1923
  for (int k = 0; k < 6; k++) {  // :1924
    const double t = (k + 0.5) / 6, x = e.a.x + e.tx * e.L * t + e.nx * 0.35, z = e.a.z + e.tz * e.L * t + e.nz * 0.35;  // :1925
    boxAlong(out, x, 3.1, z, 0.25, 3.1, 0.25, e.heading, WHITE, surfaceTag("stucco"));  // :1926
  }
}

// market-fidi.ts:3661 jackson368BrownBrick
inline void jackson368BrownBrick(MeshBuilder& out, const Fit& fit) {
  const Rgb BROWN{0.42, 0.22, 0.17}, DARK{0.18, 0.19, 0.2}, GLASS{0.2, 0.23, 0.26};  // :3662
  TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = BROWN; bf.glass = GLASS; bf.pitch = 2.8; bf.floor = 3.6; bf.material = "brick";  // :3666
  BaseSpec base; base.height = 3.6; base.face = bf;
  TowerFace f0; f0.kind = FaceKind::punched; f0.wall = BROWN; f0.glass = Rgb{0.18, 0.2, 0.22}; f0.pitch = 3; f0.floor = 3.2; f0.solid = 0.6; f0.material = "brick";  // :3668
  Tier t0; t0.to = 0.72; t0.face = f0; t0.cornice = TierCornice{0.3, 0.4, BROWN};
  TowerFace f1; f1.kind = FaceKind::curtain; f1.wall = DARK; f1.glass = DARK; f1.pitch = 2.4; f1.floor = 3.2; f1.material = "metal"; f1.glassIsWall = true;  // :3669
  Tier t1; t1.to = 1; t1.face = f1;
  Crown cr; cr.kind = "parapet"; cr.height = 0.5; cr.colour = DARK; cr.material = "metal";  // :3671
  TowerSpec spec; spec.height = 12; spec.base = base; spec.tiers = {t0, t1}; spec.crown = cr;
  tower(out, fit, spec);  // :3664
}

inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "unionTrustBank") { unionTrustBank(out, fit); return true; }
  if (key == "market1017") { market1017(out, fit); return true; }
  if (key == "firstNationalBankNorCal") { firstNationalBankNorCal(out, fit); return true; }
  if (key == "market1000") { market1000(out, fit); return true; }
  if (key == "market1201") { market1201(out, fit); return true; }
  if (key == "jackson368BrownBrick") { jackson368BrownBrick(out, fit); return true; }
  return false;
}

inline bool has(const std::string& key) {
  for (const char* k : {"unionTrustBank", "market1017", "firstNationalBankNorCal", "market1000", "market1201", "jackson368BrownBrick"}) if (key == k) return true;
  return false;
}

}  // namespace sf_market_fidi_rest_ts
}  // namespace geo
