// lmT17: sf/park-tower.ts (parkTowerTransbay) and sf/waterfront-2.ts (aquariumOfTheBay). Line-by-line; `// <file>.ts:N`.
// The aquarium's `sign()` is the signs side channel (documented no-op). File-local names in geo::sf_lmt17_a_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "signage.hpp"
#include "sf_wharf_kit.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_lmt17_a_ts {

// park-tower.ts:21
const Rgb BLUE{0.20, 0.36, 0.56}, MULL{0.70, 0.74, 0.78}, SLAB{0.78, 0.79, 0.80}, GREEN{0.30, 0.42, 0.24}, RAIL{0.70, 0.80, 0.84};
constexpr double FLOOR = 4.25;
struct Notch { double sx, sz, n; };

inline TowerFace curtainFace() {  // park-tower.ts:30
  TowerFace f; f.kind = FaceKind::curtain; f.wall = MULL; f.glass = BLUE; f.pitch = 1.5; f.floor = FLOOR; f.material = "glass";
  return f;
}

// park-tower.ts:32
inline Ring plate(double cx, double cz, double hx, double hz, const Notch* notch = nullptr) {
  const Ring c = {{cx - hx, cz - hz}, {cx + hx, cz - hz}, {cx + hx, cz + hz}, {cx - hx, cz + hz}};
  if (!notch) return c;
  Ring out;
  for (const P2& p : c) {
    const bool isCorner = jsSign(p.x - cx) == notch->sx && jsSign(p.z - cz) == notch->sz;
    if (!isCorner) { out.push_back(p); continue; }
    const P2 a = {p.x - notch->sx * notch->n, p.z};
    const P2 b = {p.x - notch->sx * notch->n, p.z - notch->sz * notch->n};
    const P2 d = {p.x, p.z - notch->sz * notch->n};
    if (notch->sx * notch->sz > 0) { out.push_back(d); out.push_back(b); out.push_back(a); }
    else { out.push_back(a); out.push_back(b); out.push_back(d); }
  }
  return out;
}

// park-tower.ts:49
inline void volume(MeshBuilder& out, const Ring& ring, double y0, double y1) {
  faceBand(out, ring, y0, y1, curtainFace());
  capPolygon(out, ring, y1, SLAB, surfaceTag("metal"));
}

// park-tower.ts:54
inline void skyDecks(MeshBuilder& out, double x, double z, double n, double y0, double y1) {
  const double GLASS = surfaceTag("glass"), METAL = surfaceTag("metal");
  for (double y = y0; y < y1 - 1; y += 3 * FLOOR) {
    box(out, x, y + 0.2, z, n / 2, 0.2, n / 2, SLAB, METAL);
    box(out, x, y + 0.45, z, n / 2 - 0.6, 0.06, n / 2 - 0.6, GREEN, METAL);
    DeckReq d;
    d.ring = {{x - n / 2 + 0.5, z - n / 2 + 0.5}, {x + n / 2 - 0.5, z - n / 2 + 0.5}, {x + n / 2 - 0.5, z + n / 2 - 0.5}, {x - n / 2 + 0.5, z + n / 2 - 0.5}};
    d.y = y + 0.52; d.hasKeepOff = true; d.keepOff = 0.4; d.hasTrees = true; d.trees = false;
    out.decks.push_back(d);
    box(out, x, y + 0.95, z + n / 2 - 0.05, n / 2, 0.5, 0.04, RAIL, GLASS);
    box(out, x + n / 2 - 0.05, y + 0.95, z, 0.04, 0.5, n / 2, RAIL, GLASS);
    box(out, x - n / 2 + 0.05, y + 0.95, z, 0.04, 0.5, n / 2, RAIL, GLASS);
    box(out, x, y + 0.95, z - n / 2 + 0.05, n / 2, 0.5, 0.04, RAIL, GLASS);
  }
}

// park-tower.ts:73
inline void parkTowerTransbay(MeshBuilder& out, const Fit& fit) {
  const double GLASS = surfaceTag("glass"), METAL = surfaceTag("metal");
  const double H = fit.height > 120 && fit.height < 220 ? fit.height : 184;
  const double hx = jsMax(16, fit.hx);
  const double hz = jsMax(14, fit.hz);
  const double N = jsMin(12.5, hz * 0.6);
  const double yB = H * 0.42, yC = H * 0.74, yTop = H - 9;
  { TowerFace f; f.kind = FaceKind::curtain; f.wall = MULL; f.glass = Rgb{0.42, 0.55, 0.62}; f.pitch = 3; f.floor = 9; f.material = "glass";
    faceBand(out, plate(0, 0, hx - 1.2, hz - 1.2), 0, 9, f); }
  box(out, 0, 9.2, 0, hx + 0.6, 0.25, hz + 0.6, SLAB, METAL);
  { const Notch nt{-1, 1, N}; volume(out, plate(0, 0, hx, hz, &nt), 9.4, yB); }
  skyDecks(out, -hx + N / 2, hz - N / 2, N, 9.4 + 3 * FLOOR, yB);
  volume(out, plate(0.8, 0, hx - 1, hz - 1), yB, yC);
  box(out, 0.8, yB, 0, hx - 0.4, 0.3, hz - 0.4, SLAB, METAL);
  const double shift = jsMin(5, hx * 0.18);
  { const Notch nt{1, -1, N}; volume(out, plate(shift, 0, hx, hz, &nt), yC, yTop); }
  skyDecks(out, shift + hx - N / 2, -hz + N / 2, N, yC, yTop);
  box(out, shift + hx + 0.3, (yC + yTop) / 2, hz - 1, 0.3, (yTop - yC) / 2, 0.3, MULL, METAL);
  const Ring crown = plate(shift, 0, hx, hz);
  const double lo = yTop, hiW = yTop + 13, hiE = yTop + 6;
  auto top = [&](double x) { return hiW + ((x - (shift - hx)) / (2 * hx)) * (hiE - hiW); };
  for (size_t i = 0; i < crown.size(); i++) {
    const P2& a = crown[i];
    const P2& b = crown[(i + 1) % crown.size()];
    const double n0 = b.z - a.z, n2 = -(b.x - a.x);
    const double l = jsOr1(jsHypot({n0, n2}));
    out.quad({{{a.x, lo, a.z}, {b.x, lo, b.z}, {b.x, top(b.x), b.z}, {a.x, top(a.x), a.z}}}, {n0 / l, 0, n2 / l}, UVQ, BLUE, GLASS);
  }
  out.quad({{{crown[0].x, top(crown[0].x), crown[0].z}, {crown[1].x, top(crown[1].x), crown[1].z}, {crown[2].x, top(crown[2].x), crown[2].z}, {crown[3].x, top(crown[3].x), crown[3].z}}},
           {0.25, 0.97, 0}, UVQ, {0.32, 0.44, 0.58}, GLASS);
}

// waterfront-2.ts:25
inline void aquariumOfTheBay(MeshBuilder& out, const Fit& fit) {
  using namespace sf_wharf_kit;
  const Rgb NAVY{0.12, 0.3, 0.72}, CREAM{0.92, 0.91, 0.86}, DECK{0.82, 0.8, 0.74}, DARK_GLASS{0.14, 0.18, 0.24};
  TowerSpec spec;
  spec.height = 15;
  { Tier t; t.to = 0.62; t.face.kind = FaceKind::blank; t.face.wall = NAVY; t.face.material = "concrete"; spec.tiers.push_back(t); }
  { Tier t; t.to = 1.0; t.inset = 0.3; t.face.kind = FaceKind::blank; t.face.wall = CREAM; t.face.material = "stucco";
    TierCornice c; c.depth = 0.35; c.height = 0.3; c.colour = CREAM; t.cornice = c; spec.tiers.push_back(t); }
  { Crown c; c.kind = "balustrade"; c.height = 1.1; c.colour = DECK; c.material = "concrete"; spec.crown = c; }
  spec.roof = DECK;
  tower(out, fit, spec);

  const Ring ring = towerRing(fit);
  const double H = fit.height > 0.6 * spec.height && fit.height < 1.6 * spec.height ? fit.height : spec.height;
  const double lowerTop = H * 0.62;
  int front = 0;
  { double bestL = 0; for (int i = 0; i < (int)ring.size(); i++) { const EdgeAt e = edgeAt(ring, i); if (e.L > bestL) { bestL = e.L; front = i; } } }
  const Rgb scenes[3] = {{0.16, 0.5, 0.6}, {0.95, 0.55, 0.2}, {0.2, 0.62, 0.45}};
  std::vector<int> lettered;
  for (int i = 0; i < (int)ring.size(); i++) if (edgeAt(ring, i).L >= 9) lettered.push_back(i);
  std::stable_sort(lettered.begin(), lettered.end(), [&](int a, int b) { return edgeAt(ring, b).L - edgeAt(ring, a).L < 0; });
  if (lettered.size() > 3) lettered.resize(3);
  int n = 0;
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (e.L < 9) continue;
    const V3 u = {e.tx, 0, e.tz}, up = {0, 1, 0}, nn = {e.nx, 0, e.nz};
    const int count = (int)jsMin(3, std::floor(e.L / 9));
    for (int k = 0; k < count; k++) {
      const double t = (k + 0.5) / count, r = jsMin(1.4, lowerTop * 0.15);
      const double px = e.a.x + e.tx * e.L * t + e.nx * 0.05, pz = e.a.z + e.tz * e.L * t + e.nz * 0.05;
      const V3 c = {px, (fit.groundAt ? fit.groundAt(px + e.nx, pz + e.nz) : 0.0) + r + 0.35, pz};
      lozenge(out, c, u, up, nn, r, r, 0.3, {0.12, 0.12, 0.13}, surfaceTag("metal"), 24);
      ellipse(out, {c[0] + e.nx * 0.16, c[1], c[2] + e.nz * 0.16}, u, up, nn, r * 0.8, r * 0.8, 24, scenes[n % 3], 0);
      const V3 at = {c[0] + e.nx * 0.18, c[1] - r * 0.1, c[2] + e.nz * 0.18};
      if (n % 3 == 2) crab(out, at, u, up, nn, r * 1.1, {0.9, 0.35, 0.15}, {0.7, 0.22, 0.1}, 0);
      else if (n % 3 == 1) {
        lozenge(out, at, u, up, nn, r * 0.45, r * 0.22, 0.06, {0.98, 0.85, 0.3}, 0, 16);
        sf_wharf_kit::tube(out, {at[0] - e.tx * r * 0.4, at[1], at[2] - e.tz * r * 0.4}, {at[0] - e.tx * r * 0.7, at[1], at[2] - e.tz * r * 0.7}, r * 0.03, 4, {0.98, 0.85, 0.3}, 0, r * 0.22);
      } else {
        lozenge(out, at, u, up, nn, r * 0.42, r * 0.38, 0.06, {0.45, 0.32, 0.22}, 0, 18);
        for (double s2 : {-1.0, 1.0}) lozenge(out, {at[0] + e.tx * s2 * r * 0.16 + e.nx * 0.05, at[1] + r * 0.1, at[2] + e.tz * s2 * r * 0.16 + e.nz * 0.05}, u, up, nn, r * 0.06, r * 0.07, 0.02, {0.05, 0.05, 0.06}, 0, 10);
      }
      n++;
    }
    if (std::find(lettered.begin(), lettered.end(), i) != lettered.end()) {  // waterfront-2.ts:92
      SignSpec ss; ss.type = "flat"; ss.text = "AQUARIUM of the BAY"; ss.h = 1.6; ss.w = jsMin(e.L * 0.78, 20); ss.face = "roman"; ss.colour = Rgb{0.97, 0.97, 0.95}; ss.lit = "front";
      SignPlace w; w.ring = ring; w.edge = i; w.y = jsMin(lowerTop - 1.2, (fit.groundAt ? fit.groundAt(e.mid.x + e.nx, e.mid.z + e.nz) : 0.0) + 5.0);
      sign(out, ss, w);
    }
  }
  const EdgeAt e = edgeAt(ring, front);
  { CupolaOpts o; o.colour = CREAM; o.domeColour = Rgb{0.3, 0.3, 0.32}; o.domeMaterial = "metal"; o.drum = 1.4; o.dome = 0.8;
    cupola(out, {e.mid.x - e.nx * fit.hz * 0.3, e.mid.z - e.nz * fit.hz * 0.3}, H, 0.9, o); }
  for (int i = 1; i <= 4; i++) {
    const double u = ((double)i / 5) * e.L;
    const double px = e.a.x + e.tx * u + e.nx * 0.2;
    const double pz = e.a.z + e.tz * u + e.nz * 0.2;
    prism(out, px, pz, H, H + 2.4, 0.05, 6, {0.75, 0.75, 0.72}, 0);
    box(out, px + e.tx * 0.35, H + 2.1, pz + e.tz * 0.35, 0.4, 0.22, 0.02, {0.7, 0.15, 0.15}, 0);
  }
  box(out, e.mid.x, lowerTop + 0.2, e.mid.z, e.L * 0.32, 0.5, 0.08, DARK_GLASS, 0);
}

}  // namespace sf_lmt17_a_ts
}  // namespace geo
