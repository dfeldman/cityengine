// lmF5: the last placed SF builders with no port: goldenGateValleyLibrary (tierA-6.ts), landsEndLookout_250216260 (oddities.ts),
// lottasFountain + powellTurntable (market-mid.ts), mu_* (market-upper.ts), nationalMaritimeMuseum + saintMarysChineseMission +
// notreDameDesVictoires (civic-1.ts), operaPlazaTower + operaPlazaBlock (manual-1.ts). Line-by-line; `// file.ts:N` tags.
// signs (`sign()`, signText) and out.signs are documented no-ops. Names in geo::lmf5.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "church.hpp"
#include "fit.hpp"
#include "sf_recipes.hpp"
#include "sf_lmt1.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmf5 {

// market-upper.ts:19 the edge whose outward normal points most nearly to local -z
inline int frontEdgeF5(const Ring& ring) {
  int best = 0;
  double score = -INFINITY;
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    const double s = -e.nz * (0.6 + e.L * 0.02);
    if (s > score) { score = s; best = i; }
  }
  return best;
}
// market-upper.ts:28 the n longest edges, longest first
inline std::vector<int> longEdgesF5(const Ring& ring, int n) {
  std::vector<int> idx;
  for (int i = 0; i < (int)ring.size(); i++) idx.push_back(i);
  std::stable_sort(idx.begin(), idx.end(), [&](int i, int j) { return edgeAt(ring, j).L - edgeAt(ring, i).L < 0; });
  if ((int)idx.size() > n) idx.resize(n);
  return idx;
}

// market-upper.ts:33
inline void mu_219072560(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM{0.9, 0.85, 0.74};
  TowerFace tf; tf.kind = FaceKind::blank; tf.wall = CREAM; tf.material = "stucco";
  Tier t0; t0.to = 1; t0.face = tf; t0.cornice = TierCornice{0.25, 0.4, Rgb{0.86, 0.8, 0.68}};
  Crown cr; cr.kind = "parapet"; cr.height = 0.7; cr.colour = CREAM; cr.material = "stucco";
  TowerSpec spec; spec.height = 6.5; spec.tiers = {t0}; spec.crown = cr;
  tower(out, fit, spec);
  const Ring ring = towerRing(fit);
  for (const int i : longEdgesF5(ring, 2)) {
    const EdgeAt e = edgeAt(ring, i);
    for (const double t : {0.4, 0.78}) {
      const double u = e.L * t;
      boxAlong(out, e.a.x + e.tx * u + e.nx * 0.08, 2.3, e.a.z + e.tz * u + e.nz * 0.08, jsMin(3.2, e.L * 0.14), 1.5, 0.04, e.heading, Rgb{0.42, 0.37, 0.3}, 0);
    }
  }
  const EdgeAt f = edgeAt(ring, frontEdgeF5(ring));
  { const double cx = f.a.x + f.tx * f.L * 0.2 + f.nx * 0.15, cz = f.a.z + f.tz * f.L * 0.2 + f.nz * 0.15;
    signText(out, "SAFEWAY", cx, 5.0, cz, 1.0, Rgb{0.78, 0.1, 0.12}, f.heading); }  // market-upper.ts:52
}

// market-upper.ts:52
inline void mu_208345091(MeshBuilder& out, const Fit& fit) {
  const Rgb GREY{0.5, 0.5, 0.53}, PALE{0.78, 0.78, 0.79};
  TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.28, 0.29, 0.31}; bf.glass = Rgb{0.2, 0.25, 0.3}; bf.pitch = 3; bf.floor = 4.5; bf.material = "metal";
  BaseSpec base; base.height = 4.5; base.face = bf;
  TowerFace f0; f0.kind = FaceKind::punched; f0.wall = GREY; f0.glass = Rgb{0.22, 0.28, 0.33}; f0.pitch = 2.6; f0.floor = 3.0; f0.solid = 0.55; f0.material = "metal";
  Tier t0; t0.to = 0.7; t0.face = f0;
  TowerFace f1; f1.kind = FaceKind::punched; f1.wall = PALE; f1.glass = Rgb{0.22, 0.28, 0.33}; f1.pitch = 2.6; f1.floor = 3.0; f1.solid = 0.5; f1.material = "metal";
  Tier t1; t1.to = 1; t1.inset = 1.6; t1.face = f1;
  Crown cr; cr.kind = "parapet"; cr.height = 0.9; cr.colour = GREY; cr.material = "metal";
  TowerSpec spec; spec.height = 25; spec.base = base; spec.tiers = {t0, t1}; spec.crown = cr; spec.penthouse = 1;
  tower(out, fit, spec);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, frontEdgeF5(ring));
  for (int k = 0; k < 8; k++) {
    const double u = e.L * (0.2 + 0.08 * k);
    boxAlong(out, e.a.x + e.tx * u - e.nx * 3, fit.height + 1.7, e.a.z + e.tz * u - e.nz * 3, 0.07, 0.07, 1.6, e.heading, Rgb{0.85, 0.85, 0.85}, 0);
  }
}

// market-upper.ts:84
inline void mu_208795260(MeshBuilder& out, const Fit& fit) {
  const Rgb CHAR{0.2, 0.2, 0.23}, ORANGE{0.82, 0.36, 0.14}, SILVER{0.72, 0.76, 0.8};
  TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.6, 0.62, 0.64}; bf.glass = Rgb{0.3, 0.38, 0.46}; bf.pitch = 2.6; bf.floor = 4.2; bf.material = "metal";
  BaseSpec base; base.height = 4.2; base.face = bf;
  TowerFace f0; f0.kind = FaceKind::punched; f0.wall = CHAR; f0.glass = Rgb{0.5, 0.6, 0.68}; f0.pitch = 2.8; f0.floor = 3.0; f0.solid = 0.6; f0.material = "metal";
  Tier t0; t0.to = 1; t0.face = f0;
  Crown cr; cr.kind = "parapet"; cr.height = 0.5; cr.colour = Rgb{0.28, 0.28, 0.3}; cr.material = "metal";
  TowerSpec spec; spec.height = 16; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
  tower(out, fit, spec);
  const Ring ring = towerRing(fit);
  for (const int i : longEdgesF5(ring, 2)) {
    const EdgeAt e = edgeAt(ring, i);
    for (const double t : {0.12, 0.35, 0.62, 0.86}) for (const double y : {7.4, 10.4, 13.4}) {
      if (((int)jsRound(t * 10) + (int)jsRound(y)) % 2) continue;
      const double u = e.L * t;
      boxAlong(out, e.a.x + e.tx * u + e.nx * 0.35, y, e.a.z + e.tz * u + e.nz * 0.35, 1.0, 1.15, 0.38, e.heading, ORANGE, 0);
    }
  }
  const std::vector<int> le = longEdgesF5(ring, 2);
  const int i = le[0], j = le[1];
  const EdgeAt a = edgeAt(ring, i);
  const int n = (int)ring.size();
  const P2 corner = (n + j - i) % n == 1 ? ring[j] : (n + i - j) % n == 1 ? ring[i] : a.mid;
  double cx = 0, cz = 0;
  for (const P2& p : ring) cx += p.x;
  for (const P2& p : ring) cz += p.z;
  cx = cx / ring.size(); cz = cz / ring.size();
  const double dx = cx - corner.x, dz = cz - corner.z, dl = jsOr1(jsHypot({dx, dz}));
  boxAlong(out, corner.x + dx / dl * 1.8, 9, corner.z + dz / dl * 1.8, 1.9, 9.2, 1.9, a.heading, SILVER, surfaceTag("glass"));
}

// market-upper.ts:114
inline void mu_240219341(MeshBuilder& out, const Fit& fit) {
  const Rgb GREY{0.74, 0.75, 0.76};
  TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = Rgb{0.6, 0.62, 0.64}; bf.glass = Rgb{0.3, 0.36, 0.42}; bf.pitch = 3; bf.floor = 4; bf.material = "concrete";
  BaseSpec base; base.height = 4; base.face = bf;
  TowerFace f0; f0.kind = FaceKind::punched; f0.wall = GREY; f0.glass = Rgb{0.24, 0.3, 0.36}; f0.pitch = 3.4; f0.floor = 3.2; f0.solid = 0.6; f0.material = "stucco";
  Tier t0; t0.to = 1; t0.face = f0;
  Crown cr; cr.kind = "parapet"; cr.height = 0.5; cr.colour = Rgb{0.6, 0.62, 0.64}; cr.material = "concrete";
  TowerSpec spec; spec.height = 15; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
  tower(out, fit, spec);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, frontEdgeF5(ring));
  for (int k = 0; k < 6; k++) {
    const double u = e.L * (0.14 + 0.14 * k);
    boxAlong(out, e.a.x + e.tx * u - e.nx * 2.2, fit.height + 1.0, e.a.z + e.tz * u - e.nz * 2.2, 1.0, 1.0, 1.1, e.heading, Rgb{0.78, 0.82, 0.85}, surfaceTag("metal"));
  }
}

// market-mid.ts:474
inline void lottasFountain(MeshBuilder& out, const Fit&) {
  const Rgb bronze{0.5, 0.36, 0.2};
  const double tag = surfaceTag("copper");
  const double stone = surfaceTag("granite");
  box(out, 0, 0.1, 0, 1.5, 0.1, 1.5, Rgb{0.55, 0.54, 0.52}, stone);
  box(out, 0, 0.45, 0, 1.15, 0.35, 1.15, bronze, tag);
  box(out, 0, 1.6, 0, 0.95, 1.0, 0.95, bronze, tag);
  const double D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& d : D) {
    const double dx = d[0], dz = d[1];
    box(out, dx * 0.98, 1.9, dz * 0.98, dx != 0 ? 0.1 : 0.3, 0.22, dz != 0 ? 0.1 : 0.3, bronze, tag);
    box(out, dx * 0.9, 2.75, dz * 0.9, dx != 0 ? 0.12 : 0.75, 0.45, dz != 0 ? 0.12 : 0.75, bronze, tag);
  }
  box(out, 0, 2.7, 0, 0.8, 0.7, 0.8, bronze, tag);
  prism(out, 0, 0, 3.4, 3.9, 0.62, 12, bronze, tag);
  prism(out, 0, 0, 3.9, 4.9, 0.48, 12, bronze, tag);
  prism(out, 0, 0, 4.9, 5.4, 0.62, 12, bronze, tag);
  prism(out, 0, 0, 5.4, 5.75, 0.75, 12, bronze, tag);
  prism(out, 0, 0, 5.75, 6.05, 0.4, 8, bronze, tag);
  lmt1::mmDome(out, 0, 0, 6.35, 0.42, 0.42, Rgb{0.85, 0.87, 0.85}, surfaceTag("glass"));
  lmt1::mmDome(out, 0, 0, 6.35, 0.42, -0.42, Rgb{0.85, 0.87, 0.85}, surfaceTag("glass"));
  prism(out, 0, 0, 6.8, 7.1, 0.5, 8, bronze, tag);
  prism(out, 0, 0, 7.1, 7.6, 0.3, 8, bronze, tag, 0.05);
  strut(out, V3{0, 7.5, 0}, V3{0, 8.1, 0}, 0.07, 0.07, bronze, tag);
}

// market-mid.ts:505
inline void powellTurntable(MeshBuilder& out, const Fit&) {
  const Rgb steel{0.4, 0.41, 0.43}, timber{0.38, 0.32, 0.27};
  const double metal = surfaceTag("metal");
  prism(out, 0, 0, 0.02, 0.1, 4.6, 24, steel, metal);
  prism(out, 0, 0, 0.04, 0.12, 4.2, 24, timber, surfaceTag("clapboard"));
  for (const double s : {-1.0, 1.0}) {
    box(out, s * 0.75, 0.16, 0, 0.05, 0.05, 4.1, Rgb{0.6, 0.6, 0.62}, metal);
    box(out, s * 0.75, 0.16, -6, 0.05, 0.05, 2, Rgb{0.6, 0.6, 0.62}, metal);
  }
  for (int k = 0; k < 8; k++) {
    const double a = ((double)k / 8) * M_PI * 2;
    box(out, jsSin(a) * 4.45, 0.2, jsCos(a) * 4.45, 0.1, 0.1, 0.1, steel, metal);
  }
}

// tierA-6.ts:42
inline void goldenGateValleyLibrary(MeshBuilder& out, const Fit& fit) {
  sf_recipes::RecipeOverrides o;
  o.height = 9; o.base = 2.0; o.wall = Rgb{0.85, 0.81, 0.71}; o.baseWall = Rgb{0.6, 0.52, 0.4};
  o.crown = lmt1::mkCrown("hip", 3, Rgb{0.55, 0.28, 0.22}, "tile");
  o.crown->inset = 0.5;
  sf_recipes::fromRecipe("edwardian-terracotta", o)(out, fit);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, 0);
  ColonnadeOpts co; co.colour = Rgb{0.85, 0.81, 0.71};
  colonnade(out, e.a, e.b, 0, 3.2, 4, co);
}

// civic-1.ts:23
inline void saintMarysChineseMission(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM{0.86, 0.82, 0.72};
  sf_recipes::RecipeOverrides o;
  o.height = 15; o.base = 3.0; o.wall = CREAM; o.baseWall = Rgb{0.55, 0.5, 0.42};
  o.crown = lmt1::mkCrown("hip", 3, Rgb{0.4, 0.32, 0.26}, "tile");
  o.crown->inset = 0.6;
  sf_recipes::fromRecipe("edwardian-terracotta", o)(out, fit);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 0));
  ColonnadeOpts co; co.colour = CREAM;
  colonnade(out, e.a, e.b, 0, 3.6, 4, co);
}

// civic-1.ts:71
inline void notreDameDesVictoires(MeshBuilder& out, const Fit& fit) {
  ChurchSpec s;
  s.nave = Nave{6, 1, "gable", "low"};
  s.aisles = std::nullopt;
  s.transept = std::nullopt;
  s.chancel = Chancel{"apse"};
  s.tower = ChurchTowerSpec{"twin", 3, "square", "parapet"};
  s.front = Front{"gable", "porch", "wheel", 5};
  s.walls = Walls{"sandstone", "round", "none", std::nullopt, false};
  church(out, fit, s);
}

// civic-1.ts:88
inline void nationalMaritimeMuseum(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE{0.9, 0.89, 0.86};
  const Ring ring = roundRing(towerRing(fit), 7.0, 8);
  const Ring deck = insetRing(ring, 3.4);
  const double HULL = 8.2, HOUSE = 11.8;
  const Rgb rail{0.72, 0.73, 0.74}, slate{0.38, 0.47, 0.44}, glass{0.13, 0.16, 0.19};
  const double metal = surfaceTag("metal");
  { TowerFace f; f.kind = FaceKind::blank; f.wall = Rgb{0.62, 0.62, 0.6}; f.material = "concrete"; faceBand(out, ring, 0, 0.6, f); }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = WHITE; f.material = "stucco"; faceBand(out, ring, 0.6, HULL, f); }
  capPolygon(out, ring, HULL, Rgb{0.78, 0.77, 0.74}, 0);
  const int front = lmt2::edgeFacing(ring, 0);
  const std::array<V2, 4> UVQ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
  auto porthole = [&](double x, double y, double z, double nx, double nz, double r) {
    const double tx = -nz, tz = nx;
    const int N = 14;
    auto at = [&](int k, double rr, double off) -> V3 {
      const double a = ((double)k / N) * M_PI * 2;
      return V3{x + tx * jsCos(a) * rr + nx * off, y + jsSin(a) * rr, z + tz * jsCos(a) * rr + nz * off};
    };
    for (int k = 0; k < N; k++) {
      out.quad({{V3{x + nx * 0.06, y, z + nz * 0.06}, V3{x + nx * 0.06, y, z + nz * 0.06}, at(k + 1, r, 0.06), at(k, r, 0.06)}}, V3{nx, 0, nz}, UVQ, glass, 0);
      out.quad({{at(k, r, 0.1), at(k + 1, r, 0.1), at(k + 1, r + 0.16, 0.1), at(k, r + 0.16, 0.1)}}, V3{nx, 0, nz}, UVQ, Rgb{0.93, 0.92, 0.89}, 0);
    }
  };
  const int bay = lmt2::edgeFacing(ring);
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (e.L < 10 || i == bay) continue;
    const double skip0 = i == front ? e.L / 2 - 7 : INFINITY, skip1 = i == front ? e.L / 2 + 7 : -INFINITY;
    const double n = std::floor((e.L - 2) / 3.2);
    for (int k = 0; k < n; k++) {
      const double s = 1 + (e.L - 2) * ((k + 0.5) / n);
      if (s > skip0 && s < skip1) continue;
      const double x = e.a.x + e.tx * s, z = e.a.z + e.tz * s;
      if (k % 5 < 3) {
        boxAlong(out, x + e.nx * 0.02, 4.2, z + e.nz * 0.02, 0.5, 2.4, 0.06, e.heading, Rgb{0.27, 0.34, 0.38}, 0);
        for (int g = 0; g < 5; g++) boxAlong(out, x + e.nx * 0.06, 2.2 + g * 1.0, z + e.nz * 0.06, 0.5, 0.035, 0.03, e.heading, Rgb{0.85, 0.85, 0.83}, 0);
        for (int g = 0; g < 3; g++) boxAlong(out, x + e.tx * 1.15 + e.nx * 0.05, 6.1 + g * 0.3, z + e.tz * 1.15 + e.nz * 0.05, 0.45, 0.05, 0.05, e.heading, Rgb{0.8, 0.79, 0.76}, 0);
        boxAlong(out, x + e.tx * 1.15 + e.nx * 0.12, 3.6, z + e.tz * 1.15 + e.nz * 0.12, 0.32, 3.0, 0.12, e.heading, WHITE, 0);
      } else {
        porthole(x, 4.0, z, e.nx, e.nz, 0.62);
        for (int g = 0; g < 4; g++) boxAlong(out, x + e.nx * 0.04, 6.4 + g * 0.16, z + e.nz * 0.04, 0.6, 0.035, 0.06, e.heading, Rgb{0.3, 0.31, 0.32}, 0);
      }
    }
  }
  // the entrance
  {
    const EdgeAt e = edgeAt(ring, front);
    const double cx = e.mid.x, cz = e.mid.z;
    auto P = [&](double along, double out_, double& x, double& z) { x = cx + e.tx * along + e.nx * out_; z = cz + e.tz * along + e.nz * out_; };
    double x, z;
    for (const double side : {-1.0, 1.0}) {
      for (int st = 0; st < 3; st++) {
        P(side * (4.2 + st * 0.9), 0.35, x, z);
        boxAlong(out, x, (4.6 - st * 1.3) / 2, z, 0.45, (4.6 - st * 1.3) / 2, 0.35, e.heading, slate, 0);
      }
    }
    P(0, 0.1, x, z);
    boxAlong(out, x, 2.4, z, 3.6, 2.4, 0.08, e.heading, glass, 0);
    for (const double d : {-2.4, -0.8, 0.8, 2.4}) { P(d, 0.2, x, z); boxAlong(out, x, 2.4, z, 0.06, 2.4, 0.06, e.heading, Rgb{0.55, 0.56, 0.57}, metal); }
    P(0, 0.55, x, z);
    boxAlong(out, x, 5.7, z, 7.2, 0.95, 0.55, e.heading, slate, 0);
    for (int k = -6; k <= 6; k++) { P(k * 1.05, 1.12, x, z); boxAlong(out, x, 5.7 + (k % 2 ? 0.25 : -0.25), z, 0.35, 0.12, 0.03, e.heading, Rgb{0.52, 0.6, 0.57}, 0); }
    for (int st = 0; st < 3; st++) { P(0, 1.2 + st * 0.45, x, z); boxAlong(out, x, 0.27 - st * 0.09, z, 4.2, 0.27 - st * 0.09, 0.23, e.heading, Rgb{0.74, 0.73, 0.7}, 0); }
  }
  // the bay face
  {
    const EdgeAt e = edgeAt(ring, bay);
    auto P = [&](double along, double out_, double& x, double& z) { x = e.a.x + e.tx * along + e.nx * out_; z = e.a.z + e.tz * along + e.nz * out_; };
    const double L = e.L;
    double x, z;
    P(L / 2, 0.04, x, z);
    boxAlong(out, x, 1.0, z, L / 2 - 1, 0.4, 0.04, e.heading, Rgb{0.62, 0.72, 0.66}, 0);
    for (double s = 2; s < L - 2; s += 1.5) {
      const bool door = (long)jsRound(s / 1.5) % 5 == 0;
      P(s, 0.05, x, z);
      boxAlong(out, x, door ? 1.65 : 2.45, z, 0.6, door ? 1.05 : 0.8, 0.04, e.heading, door ? Rgb{0.12, 0.16, 0.3} : Rgb{0.34, 0.42, 0.46}, 0);
      P(s + 0.72, 0.08, x, z);
      boxAlong(out, x, 2.0, z, 0.07, 1.4, 0.05, e.heading, WHITE, 0);
    }
    const double l0 = L * 0.2, l1 = L * 0.8;
    const double nb = jsMax(4, jsRound((l1 - l0) / 5));
    const double bw = (l1 - l0) / nb;
    const Rgb MURAL[4] = {{0.2, 0.55, 0.38}, {0.88, 0.9, 0.86}, {0.12, 0.42, 0.32}, {0.55, 0.78, 0.6}};
    P((l0 + l1) / 2, 0.03, x, z);
    boxAlong(out, x, 5.9, z, (l1 - l0) / 2, 1.5, 0.03, e.heading, Rgb{0.3, 0.42, 0.38}, 0);
    for (int b = 0; b < nb; b++) {
      const double c = l0 + (b + 0.5) * bw;
      for (int k = 0; k < 4; k++) {
        P(c - bw * 0.3 + k * bw * 0.2, 0.06, x, z);
        boxAlong(out, x, 5.4 + ((k + b) % 3) * 0.45, z, bw * 0.09, 0.9 - ((k + b) % 2) * 0.3, 0.02, e.heading, MURAL[(k + b) % 4], 0);
      }
      P(c, 1.1, x, z);
      boxAlong(out, x, 7.0, z, 0.02, 0.3, 0.02, e.heading, Rgb{0.2, 0.2, 0.2}, metal);
      boxAlong(out, x, 6.65, z, 0.28, 0.08, 0.28, e.heading, Rgb{0.25, 0.3, 0.28}, 0);
      double a0x, a0z, a1x, a1z;
      P(c - bw / 2 + 0.4, 2.0, a0x, a0z); P(c + bw / 2 - 0.4, 2.0, a1x, a1z);
      for (const double h : {4.9, 5.35, 5.8}) strut(out, V3{a0x, h, a0z}, V3{a1x, h, a1z}, 0.04, 0.04, rail, metal, false);
    }
    for (int b = 0; b <= nb; b++) { P(l0 + b * bw, 1.0, x, z); boxAlong(out, x, 6.1, z, 0.35, 1.7, 1.0, e.heading, WHITE, 0); }
    P((l0 + l1) / 2, 1.0, x, z);
    boxAlong(out, x, 4.45, z, (l1 - l0) / 2 + 0.35, 0.15, 1.0, e.heading, WHITE, 0);
    boxAlong(out, x, 7.65, z, (l1 - l0) / 2 + 0.35, 0.25, 1.0, e.heading, WHITE, 0);
    P((l0 + l1) / 2, 2.02, x, z);  // civic-1.ts:213
    signText(out, "MARITIME MUSEUM", x, 8.05, z, 0.5, Rgb{0.55, 0.57, 0.6}, e.heading);  // :214
    P(L * 0.9, 0.05, x, z);
    boxAlong(out, x, 5.9, z, 1.4, 1.6, 0.04, e.heading, Rgb{0.27, 0.4, 0.44}, 0);
    for (int g = 0; g < 5; g++) boxAlong(out, x, 4.4 + g * 0.75, z, 1.4, 0.04, 0.07, e.heading, WHITE, 0);
  }
  auto pipeRail = [&](const Ring& r, double y) {
    const Ring inner = insetRing(r, 0.25);
    for (int i = 0; i < (int)inner.size(); i++) {
      const P2 a = inner[i], b = inner[(i + 1) % inner.size()];
      for (const double h : {0.35, 0.7, 1.05}) strut(out, V3{a.x, y + h, a.z}, V3{b.x, y + h, b.z}, 0.05, 0.05, rail, metal, false);
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      for (double s = 0; s < L; s += 2.4) {
        const double t = s / L;
        strut(out, V3{a.x + (b.x - a.x) * t, y, a.z + (b.z - a.z) * t}, V3{a.x + (b.x - a.x) * t, y + 1.08, a.z + (b.z - a.z) * t}, 0.05, 0.05, rail, metal, false);
      }
    }
  };
  pipeRail(ring, HULL);
  std::vector<int> ends, sides;
  for (int i = 0; i < (int)deck.size(); i++) (edgeAt(deck, i).L < 6 ? ends : sides).push_back(i);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = WHITE; f.material = "stucco"; faceBand(out, deck, HULL, HOUSE, f, &sides); }
  { TowerFace f; f.kind = FaceKind::bands; f.wall = WHITE; f.glass = Rgb{0.32, 0.4, 0.44}; f.pitch = 1.4; f.floor = 1.2; f.solid = 0.35; f.material = "stucco"; faceBand(out, deck, HULL, HOUSE, f, &ends); }
  capPolygon(out, deck, HOUSE, Rgb{0.78, 0.77, 0.74}, 0);
  for (const int i : sides) {
    const EdgeAt e = edgeAt(deck, i);
    for (double s = 3; s < e.L - 3; s += 7) for (int g = 0; g < 4; g++) {
      boxAlong(out, e.a.x + e.tx * s + e.nx * 0.04, 10.0 + g * 0.18, e.a.z + e.tz * s + e.nz * 0.04, 0.8, 0.04, 0.06, e.heading, Rgb{0.3, 0.31, 0.32}, 0);
    }
  }
  pipeRail(deck, HOUSE);
  {  // civic-1.ts:248 MARITIME MUSEUM along the deck house's front
    const EdgeAt df = edgeAt(deck, lmt2::edgeFacing(deck, 0));
    signText(out, "MARITIME MUSEUM", df.mid.x + df.nx * 0.05, 10.9, df.mid.z + df.nz * 0.05, 0.55, Rgb{0.62, 0.62, 0.62}, df.heading);
  }
  {
    const EdgeAt e = edgeAt(ring, front);
    for (const double f : {-0.32, 0.32}) {
      const double x = e.mid.x + e.tx * e.L * f - e.nx * 1.4, z = e.mid.z + e.tz * e.L * f - e.nz * 1.4;
      prism(out, x, z, HULL, HULL + 1.6, 0.26, 10, WHITE, 0);
      prism(out, x, z, HULL + 1.6, HULL + 2.2, 0.3, 10, WHITE, 0, 0.5);
      boxAlong(out, x + e.nx * 0.3, HULL + 2.0, z + e.nz * 0.3, 0.3, 0.3, 0.05, e.heading, Rgb{0.2, 0.2, 0.2}, 0);
    }
  }
  double mx = 0, mz = 0;
  for (const P2& p : deck) { mx += p.x; mz += p.z; }
  mx /= deck.size(); mz /= deck.size();
  prism(out, mx, mz, HOUSE, HOUSE + 2.4, 3.4, 20, WHITE, 0);
  prism(out, mx, mz, HOUSE + 2.4, HOUSE + 3.4, 3.4, 20, Rgb{0.86, 0.85, 0.82}, 0, 2.0);
  { Ring cir; for (int k = 0; k < 12; k++) cir.push_back({mx + jsCos(((double)k / 12) * M_PI * 2) * 3.4, mz + jsSin(((double)k / 12) * M_PI * 2) * 3.4}); pipeRail(cir, HOUSE + 3.4); }
  const double M = HOUSE + 3.4;
  prism(out, mx, mz, M, M + 10, 0.13, 8, Rgb{0.92, 0.92, 0.9}, metal, 0.08);
  {
    const EdgeAt e = edgeAt(ring, front);
    strut(out, V3{mx - e.tx * 2.6, M + 6.8, mz - e.tz * 2.6}, V3{mx + e.tx * 2.6, M + 6.8, mz + e.tz * 2.6}, 0.08, 0.08, Rgb{0.92, 0.92, 0.9}, metal);
    strut(out, V3{mx - e.tx * 1.5, M + 8.6, mz - e.tz * 1.5}, V3{mx + e.tx * 1.5, M + 8.6, mz + e.tz * 1.5}, 0.06, 0.06, Rgb{0.92, 0.92, 0.9}, metal);
    for (const double f : {-0.3, 0.3}) {
      const double x = mx + e.tx * e.L * f, z = mz + e.tz * e.L * f;
      prism(out, x, z, HOUSE, HOUSE + 5.5, 0.06, 6, Rgb{0.85, 0.85, 0.83}, metal);
    }
  }
}

// manual-1.ts:10
inline const Rgb PRECAST{0.86, 0.85, 0.81};
inline const Rgb PRECAST_DARK{0.6, 0.59, 0.56};

// manual-1.ts:105
inline void operaPlazaTower(MeshBuilder& out, const Fit& fit) {
  const Ring ring = roundRing(towerRing(fit), 2.4, 3);
  Fit f = fit; f.ring = ring;
  TowerFace bf; bf.kind = FaceKind::punched; bf.wall = PRECAST; bf.glass = Rgb{0.22, 0.24, 0.26}; bf.pitch = 3.4; bf.floor = 4.0; bf.solid = 0.7; bf.material = "concrete";
  BaseSpec base; base.height = 20; base.face = bf;
  TowerFace tf; tf.kind = FaceKind::punched; tf.wall = PRECAST; tf.glass = Rgb{0.2, 0.23, 0.26}; tf.pitch = 3.2; tf.floor = 3.2; tf.solid = 0.58; tf.material = "concrete";
  Tier t0; t0.to = 1; t0.face = tf;
  CornicePlace cp; cp.at = 20; cp.depth = 0.5; cp.height = 0.5; cp.colour = PRECAST_DARK;
  Crown cr; cr.kind = "parapet"; cr.height = 1.2; cr.colour = PRECAST_DARK;
  TowerSpec spec; spec.height = 73; spec.base = base; spec.tiers = {t0}; spec.cornices = {cp}; spec.crown = cr;
  tower(out, f, spec);
}

// manual-1.ts:146
inline void operaPlazaBlock(MeshBuilder& out, const Fit& fit) {
  const Ring ring = roundRing(towerRing(fit), 1.8, 2);
  const double OPEN = 5.0;
  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    const double n = jsMax(1, jsRound(e.L / 7));
    for (int k = 0; k < n; k++) {
      const double t = (k + 0.5) / n;
      const double x = e.a.x + (e.b.x - e.a.x) * t;
      const double z = e.a.z + (e.b.z - e.a.z) * t;
      boxAlong(out, x, OPEN / 2, z, 0.55, OPEN / 2, 0.55, e.heading, PRECAST_DARK, 0);
    }
  }
  capPolygon(out, ring, OPEN, Rgb{0.26, 0.25, 0.24}, 0);
  for (const double k : {0.3, 0.7}) {
    const P2 a = ring[(size_t)std::floor(ring.size() * k)];
    boxAlong(out, a.x * 0.55, OPEN / 2, a.z * 0.55, 3.0, OPEN / 2, 3.0, 0, Rgb{0.34, 0.33, 0.31}, 0);
  }
  { TowerFace f; f.kind = FaceKind::punched; f.wall = PRECAST; f.glass = Rgb{0.22, 0.24, 0.26}; f.pitch = 3.2; f.floor = 2.9; f.solid = 0.62; f.material = "concrete"; faceBand(out, ring, OPEN, 19.5, f); }
  { TowerFace f; f.kind = FaceKind::blank; f.wall = Rgb{0.29, 0.36, 0.33}; f.material = "metal"; faceBand(out, ring, 19.5, 21.0, f); }
  capPolygon(out, ring, 21.0, Rgb{0.32, 0.38, 0.35}, 0);
}

// ---- landsEndLookout_250216260 (oddities.ts:239) ----
inline void landsEndLookout_250216260(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(fit.hx, 8), hz = jsMax(fit.hz, 4);
  const Rgb CONCRETE{0.71, 0.7, 0.67}, TIMBER{0.33, 0.28, 0.24}, TILE{0.55, 0.69, 0.67}, FASCIA{0.19, 0.2, 0.21}, BLUE{0.14, 0.34, 0.76};
  const double conc = surfaceTag("concrete"), wood = surfaceTag("clapboard");
  const double wallEnd = hx * 0.6;
  const size_t v0 = out.positions.size(), i0 = out.indices.size(), s0 = out.signs.size();
  box(out, 0, 2.3, -0.3, hx - 0.4, 2.3, hz - 0.6, TIMBER, wood);
  box(out, (-hx + wallEnd) / 2, 1.85, hz - 0.2, (hx + wallEnd) / 2, 1.85, 0.2, CONCRETE, conc);
  for (double x = -hx + 2.4; x < wallEnd; x += 2.4) box(out, x, 1.85, hz + 0.005, 0.012, 1.85, 0.005, Rgb{0.64, 0.63, 0.6}, conc);
  const double b0 = -hx * 0.62, b1 = wallEnd - 0.6;
  box(out, (b0 + b1) / 2, 2.45, hz + 0.02, (b1 - b0) / 2, 0.52, 0.02, TILE, surfaceTag("tile"));
  box(out, b0 + 0.7, 2.45, hz + 0.05, 0.22, 0.34, 0.02, Rgb{0.86, 0.85, 0.8}, conc);
  box(out, b0 + 0.7, 2.43, hz + 0.065, 0.15, 0.26, 0.01, Rgb{0.42, 0.33, 0.24}, conc);
  {  // oddities.ts:263
    SignSpec ss; ss.type = "flat"; ss.text = "LANDS END LOOKOUT"; ss.h = 0.36; ss.face = "grotesque"; ss.colour = Rgb{0.93, 0.94, 0.92}; ss.tracking = 0.32; ss.lit = "none"; ss.w = (b1 - b0) - 2.2;
    sign(out, ss, signPoint((b0 + 1.4 + b1) / 2, 2.45, hz + 0.06, 0.0));
  }
  {  // oddities.ts:266
    SignSpec ss; ss.type = "flat"; ss.text = "680"; ss.h = 0.28; ss.face = "grotesque"; ss.colour = Rgb{0.85, 0.85, 0.82}; ss.lit = "none";
    sign(out, ss, signPoint(wallEnd - 0.7, 3.35, hz + 0.02, 0.0));
  }
  box(out, wallEnd + 0.25, 1.85, hz - 0.2, 0.25, 1.85, 0.2, CONCRETE, conc);
  box(out, hx - 0.25, 1.85, hz - 0.2, 0.25, 1.85, 0.2, CONCRETE, conc);
  box(out, (wallEnd + hx) / 2, 3.45, hz - 0.2, (hx - wallEnd) / 2, 0.25, 0.2, CONCRETE, conc);
  box(out, (wallEnd + hx) / 2, 0.3, hz - 0.2, (hx - wallEnd) / 2, 0.3, 0.2, CONCRETE, conc);
  box(out, (wallEnd + 0.5 + hx * 0.8) / 2, 1.9, hz - 0.3, (hx * 0.8 - wallEnd - 0.5) / 2, 1.3, 0.02, Rgb{0.2, 0.3, 0.3}, surfaceTag("glass"));
  for (double x = -hx + 1.2; x < hx - 1; x += 2.1) {
    box(out, x, 4.15, hz - 0.62, 0.95, 0.42, 0.04, Rgb{0.32, 0.42, 0.48}, surfaceTag("glass"));
    box(out, x, 4.15, hz - 0.6, 1.0, 0.47, 0.03, Rgb{0.93, 0.93, 0.9}, surfaceTag("metal"));
  }
  box(out, 0, 4.82, -0.1, hx + 1.0, 0.1, hz + 0.9, FASCIA, surfaceTag("metal"));
  box(out, 0, 4.7, -0.1, hx + 0.95, 0.04, hz + 0.85, Rgb{0.55, 0.5, 0.45}, wood);
  for (const double x : {hx - 0.35, hx - 3.2}) box(out, x, 5.15, 0.8, 0.14, 0.2, hz + 1.6, BLUE, surfaceTag("metal"));
  box(out, hx - 1.8, 5.15, hz + 2.3, 1.9, 0.18, 0.14, BLUE, surfaceTag("metal"));
  box(out, hx - 1.8, 4.6, hz + 2.3, 1.9, 0.08, 0.1, BLUE, surfaceTag("metal"));
  box(out, hx * 0.86, 1.15, hz - 0.15, 0.6, 1.15, 0.03, Rgb{0.62, 0.7, 0.2}, wood);
  for (int k = 0; k < 4; k++) {
    const double x = wallEnd + 0.8 + k * ((hx - wallEnd) / 3.4);
    box(out, x, 0.55, hz + 1.6, 0.06, 0.55, 0.06, Rgb{0.72, 0.28, 0.18}, wood);
  }
  box(out, (wallEnd + 0.8 + hx) / 2, 0.85, hz + 1.6, (hx - wallEnd - 0.8) / 2, 0.012, 0.012, Rgb{0.85, 0.85, 0.82}, 0);
  for (size_t i = v0; i < out.positions.size(); i += 3) { out.positions[i] = -out.positions[i]; out.normals[i] = -out.normals[i]; }
  for (size_t i = i0; i < out.indices.size(); i += 3) std::swap(out.indices[i + 1], out.indices[i + 2]);
  for (size_t i = s0; i < out.signs.size(); i++) out.signs[i].x = -out.signs[i].x;  // :293
}

using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::vector<std::pair<const char*, Fn>>& table() {
  static const std::vector<std::pair<const char*, Fn>> T = {
    {"goldenGateValleyLibrary", goldenGateValleyLibrary},
    {"landsEndLookout_250216260", landsEndLookout_250216260},
    {"lottasFountain", lottasFountain},
    {"mu_208345091", mu_208345091},
    {"mu_208795260", mu_208795260},
    {"mu_219072560", mu_219072560},
    {"mu_240219341", mu_240219341},
    {"nationalMaritimeMuseum", nationalMaritimeMuseum},
    {"notreDameDesVictoires", notreDameDesVictoires},
    {"operaPlazaBlock", operaPlazaBlock},
    {"operaPlazaTower", operaPlazaTower},
    {"powellTurntable", powellTurntable},
    {"saintMarysChineseMission", saintMarysChineseMission},
  };
  return T;
}
inline bool has(const std::string& key) { for (const auto& r : table()) if (key == r.first) return true; return false; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  for (const auto& r : table()) if (key == r.first) { r.second(out, fit); return true; }
  return false;
}

}  // namespace lmf5
}  // namespace geo
