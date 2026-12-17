// landmarks/sf/fremont181.ts, mission-towers.ts, first-plaza.ts — SF towers that add hand-drawn parts to (or build without) the tower() kit.
// Line-by-line; `// <file>.ts:N` tags. out.decks.push (the roof garden) goes to MeshBuilder::decks.
#pragma once
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "golden_gate.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_towers_extra_ts {
constexpr double LOW = 222, HIGH = 240, SPIRE = 268;  // fremont181.ts:22-24

// fremont181.ts:27 fremont181 — the raked glass top, the lattice screen, the spire, the white corner frame and the braces
inline void fremont181(MeshBuilder& out, const Fit& fit) {
  const Rgb GLASS{0.22, 0.30, 0.36}, MULLION{0.55, 0.60, 0.64}, WHITE{0.95, 0.95, 0.94};  // :19-21
  const double hx = jsMax(14, jsMin(fit.hx, 24));  // :28
  const double hz = jsMax(14, jsMin(fit.hz, 24));  // :29
  const double metal = surfaceTag("metal");  // :30
  TowerFace tf; tf.kind = FaceKind::curtain; tf.wall = MULLION; tf.glass = GLASS; tf.pitch = 1.6; tf.floor = 4.0; tf.solid = 0.1; tf.material = "glass";
  Tier t0; t0.to = 1; t0.face = tf;
  Crown cr; cr.kind = "flat";
  TowerSpec spec; spec.height = LOW; spec.tiers = {t0}; spec.crown = cr;
  Fit f = fit; f.ring = std::nullopt; f.hx = hx; f.hz = hz; f.height = LOW;  // :31
  tower(out, f, spec);  // :31
  // the raked top: from LOW along -x to HIGH along +x, glass on its two sloping sides, the roof between
  const std::array<V2, 4> uv = UVQ;  // :37
  const double glass = surfaceTag("glass");  // :38
  const double k = (HIGH - LOW) / (2 * hx);  // :39
  out.quad({V3{-hx, LOW, -hz}, V3{hx, HIGH, -hz}, V3{hx, HIGH, hz}, V3{-hx, LOW, hz}}, V3{-k, 1, 0}, uv, Rgb{0.70, 0.72, 0.74}, metal);  // :40
  for (double s : {-1.0, 1.0}) {  // :41
    out.quad({V3{-hx, LOW, s * hz}, V3{hx, LOW, s * hz}, V3{hx, HIGH, s * hz}, V3{-hx, LOW, s * hz}}, V3{0, 0, s}, uv, GLASS, glass);  // :42
  }
  out.quad({V3{hx, LOW, -hz}, V3{hx, LOW, hz}, V3{hx, HIGH, hz}, V3{hx, HIGH, -hz}}, V3{1, 0, 0}, uv, GLASS, glass);  // :44
  // the lattice screen at the low corner, a frame of white bars
  for (int i = 0; i <= 6; i++) {  // :46
    const double z = -hz + 1 + (i * (hz - 1)) / 6;  // :47
    box(out, -hx + 4, LOW + 6, z, 0.12, 6, 0.12, WHITE, metal);  // :48
  }
  box(out, -hx + 4, LOW + 12, -hz / 2, 0.3, 0.2, hz / 2, WHITE, metal);  // :50
  // the spire on the high corner
  box(out, hx - 3, (HIGH + SPIRE) / 2, hz - 3, 0.6, (SPIRE - HIGH) / 2, 0.6, WHITE, metal);  // :52
  // the white corner frame, standing proud of the glass
  for (const auto& sxz : {std::pair<double, double>{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) {  // :54
    const double sx = sxz.first, sz = sxz.second;
    const double top = sx > 0 ? HIGH : LOW;  // :55
    box(out, sx * (hx + 0.3), top / 2, sz * (hz + 0.3), 1.5, top / 2, 1.5, WHITE, metal);  // :56
  }
  // the braces, face by face
  const double BAND = 0.64 * LOW;  // :59
  struct Face { int id; };
  auto at = [&](int id, double u, double y) -> V3 {  // :60
    switch (id) {
      case 0: return V3{-hx + 2 * hx * u, y, hz + 0.7};
      case 1: return V3{hx - 2 * hx * u, y, -hz - 0.7};
      case 2: return V3{hx + 0.7, y, hz - 2 * hz * u};
      default: return V3{-hx - 0.7, y, -hz + 2 * hz * u};
    }
  };
  for (int fi = 0; fi < 4; fi++) {  // :66
    auto B = [&](const V3& a, const V3& b, double w = 2.2) { gg::beam(out, a, b, w, 1.2, WHITE); };  // :67
    B(at(fi, 0, BAND), at(fi, 1, BAND), 2.6);  // :69
    B(at(fi, 0, BAND + 9), at(fi, 1, BAND + 9), 1.8);  // :70
    B(at(fi, 0, BAND + 9), at(fi, 0.5, BAND));  // :72
    B(at(fi, 1, BAND + 9), at(fi, 0.5, BAND));  // :73
    B(at(fi, 0.03, LOW - 2), at(fi, 0.97, BAND + 9), 2.6);  // :75
    B(at(fi, 0.5, BAND), at(fi, 0.03, 0.18 * LOW), 2.6);  // :77
    B(at(fi, 0, 0.3 * LOW), at(fi, 1, 0.3 * LOW), 1.2);  // :79
  }
}

// mission-towers.ts:36 fiveFiveFiveMission — the tower with its glass lantern crown
inline void fiveFiveFiveMission(MeshBuilder& out, const Fit& fit) {
  const Rgb GREEN_GLASS{0.40, 0.58, 0.56}, FIN{0.72, 0.80, 0.78};  // :18-19
  TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = FIN; bf.glass = Rgb{0.48, 0.62, 0.60}; bf.pitch = 3; bf.floor = 9; bf.material = "glass";
  BaseSpec base; base.height = 9; base.face = bf;
  auto finFace = [&]() { TowerFace x; x.kind = FaceKind::fins; x.wall = FIN; x.glass = GREEN_GLASS; x.floor = 4.0; x.pitch = 1.5; x.solid = 0.08; x.depth = 0.4; x.material = "glass"; return x; };
  Tier t0; t0.to = 0.78; t0.face = finFace();  // :24
  Tier t1; t1.to = 0.88; t1.inset = 2.5; t1.face = finFace();  // :25
  Tier t2; t2.to = 0.95; t2.inset = 2.5; t2.face = finFace();  // :26
  TowerFace lf; lf.kind = FaceKind::curtain; lf.wall = FIN; lf.glass = Rgb{0.78, 0.92, 0.88}; lf.pitch = 1.5; lf.floor = 9; lf.material = "glass";
  Crown cr; cr.kind = "lantern"; cr.height = 9; cr.inset = 2; cr.face = lf;  // :29
  TowerSpec spec; spec.height = 148; spec.base = base; spec.tiers = {t0, t1, t2}; spec.crown = cr;  // :21
  Fit f = fit; f.height = 148;  // :32
  tower(out, f, spec);  // :32
}

// mission-towers.ts:46 chamfered — the footprint with its corners cut back by c
inline Ring chamfered(double hx, double hz, double c) {
  return Ring{P2{-hx + c, -hz}, P2{hx - c, -hz}, P2{hx, -hz + c}, P2{hx, hz - c}, P2{hx - c, hz}, P2{-hx + c, hz}, P2{-hx, hz - c}, P2{-hx, -hz + c}};  // :47-50
}

// mission-towers.ts:54 fiveThreeFiveMission — a blue-silver tower whose corners taper in 36 bands
inline void fiveThreeFiveMission(MeshBuilder& out, const Fit& fit) {
  const Rgb BLUE_SILVER{0.52, 0.62, 0.70}, MULL{0.74, 0.77, 0.80};  // :40-41
  const double GLASS = surfaceTag("glass");  // :42
  const double H = 115;  // :55
  const double hx = jsMax(12, fit.hx);  // :56
  const double hz = jsMax(12, fit.hz);  // :57
  const int bands = 36;  // :59
  for (int k = 0; k < bands; k++) {  // :60
    const double y0 = (H * k) / bands;  // :61
    const double y1 = (H * (k + 1)) / bands;  // :62
    const double c = 1.5 + (jsMin(hx, hz) * 0.42 - 1.5) * ((k + 0.5) / bands);  // :64
    TowerFace tf; tf.kind = FaceKind::curtain; tf.wall = MULL; tf.glass = k < 3 ? Rgb{0.60, 0.70, 0.76} : BLUE_SILVER; tf.pitch = 1.5; tf.floor = 4.1; tf.material = "glass";
    faceBand(out, chamfered(hx, hz, c), y0, y1, tf);  // :65
    if (k == bands - 1) capPolygon(out, chamfered(hx, hz, c), y1, MULL, GLASS);  // :66
  }
}

namespace fp {
const Rgb GRANITE{0.80, 0.70, 0.64}, WINDOW{0.26, 0.32, 0.44}, DARK_BLUE{0.16, 0.24, 0.40};  // first-plaza.ts:15-17
constexpr double H = 136;  // :18
// first-plaza.ts:19 punched(solid)
inline TowerFace punched(double solid) { TowerFace f; f.kind = FaceKind::punched; f.wall = GRANITE; f.glass = WINDOW; f.pitch = 2.4; f.floor = 4.0; f.solid = solid; f.material = "granite"; return f; }
}  // namespace fp

// first-plaza.ts:42 oneHundredFirstPlaza — the stepped granite tower with a dark glass groove down each long face
inline void oneHundredFirstPlaza(MeshBuilder& out, const Fit& fit) {
  using namespace fp;
  BaseSpec base; base.height = 13;  // :22
  { TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = GRANITE; bf.glass = Rgb{0.30, 0.34, 0.40}; bf.pitch = 4.2; bf.floor = 13; bf.material = "granite"; base.face = bf; }
  std::vector<Tier> tiers;  // :23
  { Tier t; t.to = 0.60; t.face = punched(0.55); TierCornice c; c.depth = 0.4; c.height = 0.5; c.colour = GRANITE; t.cornice = c; tiers.push_back(t); }  // :24
  for (double to : {0.70, 0.78, 0.85, 0.92}) { Tier t; t.to = to; t.inset = 2.4; t.face = punched(0.55); tiers.push_back(t); }  // :25-28
  { Tier t; t.to = 1.0; t.inset = 2.4; TowerFace f; f.kind = FaceKind::curtain; f.wall = GRANITE; f.glass = DARK_BLUE; f.pitch = 1.6; f.floor = 4.0; f.material = "glass"; t.face = f; tiers.push_back(t); }  // :29
  Crown cr; cr.kind = "stepped"; cr.steps = 3; cr.height = 9; cr.inset = 2.2; cr.face = punched(0.6); cr.material = "granite";  // :32
  TowerSpec spec; spec.height = H; spec.base = base; spec.tiers = tiers; spec.crown = cr;
  Fit f = fit; f.height = H;  // :36
  tower(out, f, spec);  // :36
  const Ring ring = towerRing(fit);  // :37
  const double glass = surfaceTag("glass");  // :38
  for (int i = 0; i < (int)ring.size(); i++) {  // :39
    const EdgeAt e = edgeAt(ring, i);  // :40
    if (e.L < 12) continue;  // :41
    const double ts[3] = {0.5, 0.06, 0.94};
    const double ws[3] = {jsMin(7, e.L * 0.18), jsMin(3.5, e.L * 0.08), jsMin(3.5, e.L * 0.08)};
    for (int g = 0; g < 3; g++) {  // :44
      const double t = ts[g], w = ws[g], top = 0.6;
      const double cx = e.a.x + e.tx * e.L * t + e.nx * 0.12;  // :45
      const double cz = e.a.z + e.tz * e.L * t + e.nz * 0.12;  // :46
      boxAlong(out, cx, (13 + H * top) / 2, cz, w / 2, (H * top - 13) / 2, 0.15, e.heading, DARK_BLUE, glass);  // :47
    }
  }
}

// first-plaza.ts:53 oneHundredFirstPodium — the glass podium with its colonnade (the roof garden goes to MeshBuilder::decks)
inline void oneHundredFirstPodium(MeshBuilder& out, const Fit& fit) {
  using namespace fp;
  const double P = 13;  // :54
  TowerFace tf; tf.kind = FaceKind::curtain; tf.wall = GRANITE; tf.glass = Rgb{0.30, 0.34, 0.40}; tf.pitch = 4.2; tf.floor = 6.5; tf.material = "granite";
  Tier t0; t0.to = 1; t0.face = tf;
  Crown cr; cr.kind = "parapet"; cr.height = 1.1; cr.colour = GRANITE; cr.material = "granite";
  TowerSpec spec; spec.height = P; spec.tiers = {t0}; spec.crown = cr;
  Fit f = fit; f.height = P;  // :55
  tower(out, f, spec);  // :55
  const Ring ring = towerRing(fit);  // :60
  const double stone = surfaceTag("granite");  // :61
  for (int i = 0; i < (int)ring.size(); i++) {  // :62
    const EdgeAt e = edgeAt(ring, i);  // :63
    if (e.L < 6) continue;  // :64
    const double n = jsMax(2, jsRound(e.L / 6));  // :66
    for (int k = 0; k <= n; k++) {  // :67
      const double t = k / n;  // :68
      boxAlong(out, e.a.x + e.tx * e.L * t + e.nx * 0.5, P / 2, e.a.z + e.tz * e.L * t + e.nz * 0.5, 0.6, P / 2, 0.6, e.heading, Rgb{0.86, 0.80, 0.74}, stone);  // :69
    }
  }
  { DeckReq d; d.ring = ring; d.y = P + 0.05; d.hasKeepOff = true; d.keepOff = 1.5; d.hasTrees = true; d.trees = false; out.decks.push_back(d); }  // first-plaza.ts:79 the roof garden (MeshBuilder::decks)
}

inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "fremont181") { fremont181(out, fit); return true; }
  if (key == "fiveFiveFiveMission") { fiveFiveFiveMission(out, fit); return true; }
  if (key == "fiveThreeFiveMission") { fiveThreeFiveMission(out, fit); return true; }
  if (key == "oneHundredFirstPlaza") { oneHundredFirstPlaza(out, fit); return true; }
  if (key == "oneHundredFirstPodium") { oneHundredFirstPodium(out, fit); return true; }
  return false;
}

inline bool has(const std::string& key) {
  for (const char* k : {"fremont181", "fiveFiveFiveMission", "fiveThreeFiveMission", "oneHundredFirstPlaza", "oneHundredFirstPodium"}) if (key == k) return true;
  return false;
}

}  // namespace sf_towers_extra_ts
}  // namespace geo
