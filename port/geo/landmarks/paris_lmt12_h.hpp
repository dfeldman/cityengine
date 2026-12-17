// lmT12 h: paris/batch12/guimard.ts (castelBeranger, hotelMezzara), decorated.ts (eauxMinerales, sgraffiti), lavirotte.ts (immeubleLavirotte, ceramicHotel).
// guimard.ts panel/lump are shared by the three files; names live in geo::batch12_deco_ts. `// <file>.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace batch12_deco_ts {
constexpr double PI = 3.141592653589793;
// guimard.ts:38
inline void panel(MeshBuilder& out, const EdgeAt& e, double s0, double s1, double y0, double y1, const Rgb& c, double off, double tag = 0) {
  auto p = [&](double s) -> std::array<double, 2> { return {e.a.x + e.tx * s + e.nx * off, e.a.z + e.tz * s + e.nz * off}; };
  const auto A = p(s0), B = p(s1);
  out.quad({{{A[0], y0, A[1]}, {B[0], y0, B[1]}, {B[0], y1, B[1]}, {A[0], y1, A[1]}}}, {e.nx, 0, e.nz}, UVQ, c, tag);
}
// guimard.ts:44
inline void lump(MeshBuilder& out, const EdgeAt& e, double s, double off, double y0, double y1, double w, double d, const Rgb& c) {
  const double cx = e.a.x + e.tx * s + e.nx * off, cz = e.a.z + e.tz * s + e.nz * off;
  const double ux = e.tx * w / 2, uz = e.tz * w / 2, vx = e.nx * d / 2, vz = e.nz * d / 2;
  auto P = [&](double a, double b, double y) -> V3 { return {cx + ux * a + vx * b, y, cz + uz * a + vz * b}; };
  auto side = [&](double a0, double b0, double a1, double b1, const V3& n) { out.quad({{P(a0, b0, y0), P(a1, b1, y0), P(a1, b1, y1), P(a0, b0, y1)}}, n, UVQ, c, 0); };
  side(-1, 1, 1, 1, V3{e.nx, 0, e.nz}); side(1, -1, -1, -1, V3{-e.nx, 0, -e.nz});
  side(1, 1, 1, -1, V3{e.tx, 0, e.tz}); side(-1, -1, -1, 1, V3{-e.tx, 0, -e.tz});
  out.quad({{P(-1, -1, y1), P(-1, 1, y1), P(1, 1, y1), P(1, -1, y1)}}, V3{0, 1, 0}, UVQ, c, 0);
}
// parts.ts:554
inline void stripRoof(MeshBuilder& out, const Ring& ring, double y, double rise, const Rgb& colour, const char* material = "tile") {
  const Ring inner = insetRing(ring, jsMax(0.5, jsMin(6, rise)));
  const double tag = surfaceTag(material);
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    out.quad({V3{ring[i].x, y, ring[i].z}, V3{ring[j].x, y, ring[j].z}, V3{inner[j].x, y + rise, inner[j].z}, V3{inner[i].x, y + rise, inner[i].z}}, V3{0, 0.8, 0}, UVQ, colour, tag);
  }
  for (size_t i = 1; i + 1 < inner.size(); i++) {
    out.quad({V3{inner[0].x, y + rise, inner[0].z}, V3{inner[i].x, y + rise, inner[i].z}, V3{inner[i + 1].x, y + rise, inner[i + 1].z}, V3{inner[0].x, y + rise, inner[0].z}}, V3{0, 1, 0}, UVQ, colour, tag);
  }
}
inline std::array<double, 2> at(const EdgeAt& e, double s, double off) { return {e.a.x + e.tx * s + e.nx * off, e.a.z + e.tz * s + e.nz * off}; }
inline TowerFace punched(const Rgb& wall, const Rgb& glass, double floor, double pitch, double solid, bool arched, const std::string& material) {
  TowerFace f; f.kind = FaceKind::punched; f.wall = wall; f.glass = glass; f.floor = floor; f.pitch = pitch; f.solid = solid; f.arched = arched; f.material = material; return f;
}
}  // namespace batch12_deco_ts

// ---- guimard.ts
namespace guimard_ts {
using namespace batch12_deco_ts;
struct Spec {
  Rgb base, body, trim, iron, glass, slate;
  std::string baseMat, bodyMat;
  double F0, FH, floors, bay, gateT, gateW, gateH, orielT, orielW, orielD, orielF0, orielF1;
  std::vector<double> balconies;
  double balD, waveA, waveN;
  std::vector<double> gables;
  double gableW, gableH, studioW, studioF, roofRise;
};
inline void balcony(MeshBuilder& out, const EdgeAt& e, double s0, double s1, double y, const Spec& sp) {  // guimard.ts:50
  lump(out, e, (s0 + s1) / 2, sp.balD / 2, y - 0.15, y, s1 - s0, sp.balD, sp.trim);
  const double n = jsMax(4, jsRound((s1 - s0) / 0.35));
  for (int i = 0; i < n; i++) {
    const double a = s0 + (s1 - s0) * i / n, b = s0 + (s1 - s0) * (i + 1) / n;
    const double top = y + 0.95 + sp.waveA * jsSin((i + 0.5) / n * PI * 2 * sp.waveN);
    panel(out, e, a, b, y, top, sp.iron, sp.balD, surfaceTag("metal"));
  }
}
inline void guimard(MeshBuilder& out, const Fit& fit, const Spec& sp) {  // :59
  const Ring ring = towerRing(fit);
  const double top = sp.F0 + sp.FH * sp.floors;
  faceBand(out, ring, 0, sp.F0, punched(sp.base, sp.glass, sp.F0, sp.bay, 0.55, true, sp.baseMat));
  faceBand(out, ring, sp.F0, top, punched(sp.body, sp.glass, sp.FH, sp.bay, 0.5, false, sp.bodyMat));
  stripRoof(out, ring, top, sp.roofRise, sp.slate, "tile");
  std::vector<int> fronts;
  for (int i = 0; i < int(ring.size()); i++) { const EdgeAt e = edgeAt(ring, i); if (-e.nz > 0.7 && e.L > 4) fronts.push_back(i); }
  int mainI = fronts.empty() ? 0 : fronts[0];
  for (int i : fronts) if (edgeAt(ring, i).L > edgeAt(ring, mainI).L) mainI = i;
  for (int i : fronts) {
    const EdgeAt e = edgeAt(ring, i);
    const double L = e.L;
    const bool isMain = i == mainI;
    panel(out, e, 0, L, 0, 1.1, sp.base, 0.08, surfaceTag(sp.baseMat.c_str()));
    lump(out, e, L / 2, 0.12, sp.F0 - 0.2, sp.F0 + 0.15, L, 0.24, sp.trim);
    for (int k = 2; k < sp.floors; k += 2) lump(out, e, L / 2, 0.06, sp.F0 + sp.FH * k - 0.1, sp.F0 + sp.FH * k + 0.1, L, 0.12, sp.trim);
    const double nb = jsMax(1, std::floor(L / sp.bay));
    for (double k : sp.balconies) {
      for (int b = 0; b < nb; b++) {
        if (std::fmod(b + k, 3) == 1) continue;
        const double s0 = (L - nb * sp.bay) / 2 + b * sp.bay + 0.25;
        balcony(out, e, s0, s0 + sp.bay - 0.5, sp.F0 + sp.FH * k, sp);
      }
    }
    if (isMain && sp.orielW > 0) {
      const double s = L * sp.orielT, y0 = sp.F0 + sp.FH * sp.orielF0, y1 = sp.F0 + sp.FH * (sp.orielF1 + 1);
      prism(out, e.a.x + e.tx * s + e.nx * sp.orielD * 0.5, e.a.z + e.tz * s + e.nz * sp.orielD * 0.5, y0 - 1.2, y0, sp.orielD * 0.55, 6, sp.trim, 0, 0.2);
      lump(out, e, s, sp.orielD / 2, y0, y1, sp.orielW, sp.orielD, sp.trim);
      for (int k = int(sp.orielF0); k <= sp.orielF1; k++) panel(out, e, s - sp.orielW * 0.38, s + sp.orielW * 0.38, sp.F0 + sp.FH * k + 0.5, sp.F0 + sp.FH * k + sp.FH - 0.4, sp.glass, sp.orielD + 0.02);
      lump(out, e, s, sp.orielD / 2, y1, y1 + 1.4, sp.orielW * 0.7, sp.orielD * 0.8, sp.iron);
    }
    if (isMain && sp.gateW > 0) {
      const double s = L * sp.gateT, w = sp.gateW;
      lump(out, e, s - w / 2 - 0.35, 0.25, 0, sp.gateH + 0.6, 0.7, 0.5, sp.trim);
      lump(out, e, s + w / 2 + 0.35, 0.25, 0, sp.gateH + 0.9, 0.7, 0.5, sp.trim);
      lump(out, e, s, 0.25, sp.gateH, sp.gateH + 0.7, w + 1.4, 0.5, sp.trim);
      panel(out, e, s - w / 2, s + w / 2, 0, sp.gateH, hex("#1b1f1c"), 0.02);
      const int bars = 9;
      for (int j = 0; j < bars; j++) {
        const double c = s - w / 2 + w * (j + 0.5) / bars, rise = sp.gateH * (0.75 + 0.22 * jsSin(double(j) / (bars - 1) * PI));
        panel(out, e, c - 0.04, c + 0.04, 0, rise, sp.iron, 0.3, surfaceTag("metal"));
        lump(out, e, c, 0.3, rise - 0.15, rise + 0.12, 0.28, 0.08, sp.iron);
      }
    }
    if (isMain && sp.studioW > 0) panel(out, e, L / 2 - sp.studioW / 2, L / 2 + sp.studioW / 2, sp.F0 + 0.4, sp.F0 + sp.FH * sp.studioF - 0.4, sp.glass, 0.05);
    if (isMain) for (size_t g = 0; g < sp.gables.size(); g++) {
      const double s = L * sp.gables[g], hgt = sp.gableH * (1 - 0.25 * g);
      const int steps = 5;
      for (int j = 0; j < steps; j++) {
        const double w = sp.gableW * (1 - ((j + 0.5) / steps) * 0.8);
        lump(out, e, s, 0.15, top + hgt * j / steps, top + hgt * (j + 1) / steps, w, 0.5, j % 2 ? sp.trim : sp.body);
      }
      panel(out, e, s - sp.gableW * 0.2, s + sp.gableW * 0.2, top + 0.4, top + hgt * 0.55, sp.glass, 0.42);
      prism(out, e.a.x + e.tx * (s + sp.gableW * 0.7) - e.nx * 1.5, e.a.z + e.tz * (s + sp.gableW * 0.7) - e.nz * 1.5, top, top + hgt + 1.2, 0.45, 4, sp.body, 0, 0);
    }
  }
}
inline const Spec& CASTEL() {
  static const Spec S = {hex("#9a7f5c"), hex("#a8553e"), hex("#e2d6bc"), hex("#3f6a4d"), hex("#2c3437"), hex("#5d6268"), "rock", "brick", 4.0, 2.95, 6, 3.3,
    0.42, 2.6, 3.6, 0.7, 2.6, 0.9, 1, 4, {1, 3, 5}, 0.75, 0.16, 2, {0.22, 0.7, 0.92}, 3.4, 3.6, 0, 0, 2.6};
  return S;
}
inline const Spec& MEZZARA() {
  static const Spec S = {hex("#cfc6b0"), hex("#ddd3bd"), hex("#a3533d"), hex("#3f5d4c"), hex("#2c3437"), hex("#5d6268"), "ashlar", "stucco", 3.6, 3.2, 3, 3.6,
    0.2, 1.8, 2.8, 0, 0, 0, 0, 0, {1}, 0.6, 0.12, 1, {0.5}, 4.6, 3.0, 3.2, 2, 2.2};
  return S;
}
}  // namespace guimard_ts
inline void castelBeranger(MeshBuilder& out, const Fit& fit) { guimard_ts::guimard(out, fit, guimard_ts::CASTEL()); }
inline void hotelMezzara(MeshBuilder& out, const Fit& fit) { guimard_ts::guimard(out, fit, guimard_ts::MEZZARA()); }

// ---- decorated.ts
namespace decorated_ts {
using namespace batch12_deco_ts;
struct Spec {
  Rgb wall, skin, deco, trim, glass, slate, shop;
  std::string skinMat, wallMat;
  double F0, FH, floors, bay, roofRise, sideW, bubbles, bubbleR, crowns;
  bool sgraffito;
  double vine;
};
inline void dressFront(MeshBuilder& out, const EdgeAt& e, const Spec& sp, double top) {  // decorated.ts:24
  const double L = e.L;
  panel(out, e, 0.3, L - 0.3, 0.2, sp.F0 - 0.5, sp.shop, 0.06);
  panel(out, e, 0.6, L - 0.6, 0.4, sp.F0 - 0.9, sp.glass, 0.09, surfaceTag("glass"));
  lump(out, e, L / 2, 0.15, sp.F0 - 0.5, sp.F0, L, 0.3, sp.trim);
  lump(out, e, L / 2, 0.3, top - 0.35, top, L + 0.3, 0.6, sp.trim);
  const double nb = jsMax(2, jsRound(L / sp.bay));
  for (int k = 0; k < sp.floors; k++) {
    const double y = sp.F0 + sp.FH * k;
    lump(out, e, L / 2, 0.05, y - 0.06, y + 0.1, L, 0.1, sp.trim);
    if (sp.skinMat == "tessera") {
      const double AC[2][2] = {{y + 0.1, y + 0.95}, {y + sp.FH - 0.55, y + sp.FH - 0.06}};
      for (const auto& ac : AC) panel(out, e, 0, L, ac[0], ac[1], sp.skin, 0.035, surfaceTag(sp.skinMat.c_str()));
    }
    for (int b = 0; b <= nb; b++) {
      const double s = L * b / nb, w = b == 0 || b == nb ? 0.6 : 0.9;
      panel(out, e, jsMax(0, s - w / 2), jsMin(L, s + w / 2), y + 0.1, y + sp.FH - 0.06, sp.skin, 0.04, surfaceTag(sp.skinMat.c_str()));
      if (sp.sgraffito && b > 0 && b < nb) {
        for (int j = 0; j < sp.vine; j++) {
          const double f = (j + 0.5) / sp.vine, ds = 0.22 * jsSin(f * PI * 3);
          lump(out, e, s + ds, 0.07, y + 0.3 + f * (sp.FH - 0.7), y + 0.42 + f * (sp.FH - 0.7), 0.16, 0.04, sp.deco);
          lump(out, e, s + ds + (j % 2 ? 0.18 : -0.18), 0.07, y + 0.34 + f * (sp.FH - 0.7), y + 0.4 + f * (sp.FH - 0.7), 0.14, 0.04, sp.deco);
        }
        lump(out, e, s, 0.07, y + sp.FH - 0.45, y + sp.FH - 0.3, 0.42, 0.04, sp.deco);
      }
    }
    if (sp.sgraffito) lump(out, e, L / 2, 0.07, y + sp.FH - 0.28, y + sp.FH - 0.16, L - 0.4, 0.04, sp.deco);
  }
  if (sp.sideW > 0) for (double c : {L * sp.sideW / 2, L * (1 - sp.sideW / 2)}) {
    for (int j = 0; j < sp.bubbles; j++) {
      const double f = (j + 0.5) / sp.bubbles, r = sp.bubbleR * (0.6 + 0.4 * ((j * 7) % 5) / 4);
      const auto xz = at(e, c + (j % 2 ? 0.35 : -0.35) * L * sp.sideW, 0.12);
      const double y = sp.F0 + f * (top - sp.F0 - 0.6);
      prism(out, xz[0], xz[1], y - r, y + r, r * 0.6, 8, sp.deco, 0, r);
    }
  }
  for (int q = 0; q < sp.crowns; q++) {
    const double s = L * (q + 1) / (sp.crowns + 1), y = top - sp.FH + 0.3;
    lump(out, e, s, 0.1, y, y + 0.35, 1.0, 0.12, sp.deco);
    for (int j = 0; j < 5; j++) {
      const auto xz = at(e, s - 0.45 + j * 0.225, 0.14);
      prism(out, xz[0], xz[1], y + 0.35, y + 0.55 + (j == 2 ? 0.25 : 0), 0.07, 6, sp.deco);
      prism(out, xz[0], xz[1], y + 0.55 + (j == 2 ? 0.25 : 0), y + 0.7 + (j == 2 ? 0.25 : 0), 0.09, 6, sp.trim);
    }
  }
  if (sp.crowns > 0) panel(out, e, L / 2 - 1.6, L / 2 + 1.6, sp.F0 - 1.2, sp.F0 - 0.6, sp.deco, 0.12);
}
inline void decorated(MeshBuilder& out, const Fit& fit, const Spec& sp) {  // :73
  const Ring ring = towerRing(fit);
  const double top = sp.F0 + sp.FH * sp.floors;
  { TowerFace f = punched(sp.wall, sp.glass, sp.F0, sp.bay, 0.5, false, sp.wallMat); faceBand(out, ring, 0, sp.F0, f); }
  { TowerFace f = punched(sp.wall, sp.glass, sp.FH, sp.bay, 0.55, false, sp.wallMat); faceBand(out, ring, sp.F0, top, f); }
  stripRoof(out, ring, top, sp.roofRise, sp.slate, "tile");
  int best = -1;
  double bestNz = 0.3;
  for (int i = 0; i < int(ring.size()); i++) { const EdgeAt e = edgeAt(ring, i); if (e.L > 3 && -e.nz > bestNz) { best = i; bestNz = -e.nz; } }
  if (best >= 0) for (int i = 0; i < int(ring.size()); i++) { const EdgeAt e = edgeAt(ring, i); if (e.L > 2 && -e.nz > bestNz - 0.08) dressFront(out, e, sp, top); }
}
inline const Spec& EAUX() {
  static const Spec S = {hex("#d9d2c2"), hex("#3f8fc4"), hex("#e9f2f6"), hex("#1f5f8c"), hex("#2a3338"), hex("#5d6268"), hex("#1f5f8c"), "tessera", "stucco",
    4.2, 3.0, 6, 2.7, 2.6, 0.2, 14, 0.28, 3, false, 0};
  return S;
}
inline const Spec& SGRAFFITI() {
  static const Spec S = {hex("#e6dcc4"), hex("#ece2c8"), hex("#6b5a44"), hex("#cbbd9d"), hex("#2a3338"), hex("#6a6e72"), hex("#7a2b22"), "stucco", "stucco",
    3.8, 2.8, 4, 2.4, 2.2, 0, 0, 0, 0, true, 9};
  return S;
}
}  // namespace decorated_ts
inline void eauxMinerales(MeshBuilder& out, const Fit& fit) { decorated_ts::decorated(out, fit, decorated_ts::EAUX()); }
inline void sgraffiti(MeshBuilder& out, const Fit& fit) { decorated_ts::decorated(out, fit, decorated_ts::SGRAFFITI()); }

// ---- lavirotte.ts
namespace lavirotte_ts {
using namespace batch12_deco_ts;
struct Spec {
  Rgb body, dark, trim, iron, glass, slate;
  double F0, FH, floors, bay, doorW, doorH, figH, swirls;
  std::vector<double> balconies;
  double balD, waveA, waveN;
  std::vector<double> bows;
  double bowR, bowF0, bowF1, crownW, crownH, roofRise;
};
inline void curvedBalcony(MeshBuilder& out, const EdgeAt& e, double s0, double s1, double y, const Spec& sp) {  // lavirotte.ts:30
  const double n = jsMax(6, jsRound((s1 - s0) / 0.3));
  for (int i = 0; i < n; i++) {
    const double a = s0 + (s1 - s0) * i / n, b = s0 + (s1 - s0) * (i + 1) / n;
    const double d = 0.25 + (sp.balD - 0.25) * jsSin((i + 0.5) / n * PI);
    lump(out, e, (a + b) / 2, d / 2, y - 0.25, y, b - a + 0.02, d, sp.dark);
    const double top = y + 0.95 + sp.waveA * jsSin((i + 0.5) / n * PI * 2 * sp.waveN);
    panel(out, e, a, b, y, top, sp.iron, d, surfaceTag("metal"));
  }
}
inline void doorway(MeshBuilder& out, const EdgeAt& e, double s, const Spec& sp) {  // :41
  const double w = sp.doorW, r = w / 2 + 0.5;
  panel(out, e, s - w / 2, s + w / 2, 0, sp.doorH, hex("#2a1d14"), 0.03);
  for (double k : {-1.0, 1.0}) lump(out, e, s + k * (w / 2 + 0.3), 0.3, 0, sp.doorH, 0.6, 0.6, sp.trim);
  const int nv = 13;
  for (int j = 0; j < nv; j++) {
    const double t = PI * (j + 0.5) / nv, c = s - jsCos(t) * r, y = sp.doorH + jsSin(t) * r;
    lump(out, e, c, 0.32, y - 0.32, y + 0.32, 0.62, 0.64, j % 2 ? sp.trim : sp.dark);
  }
  for (int j = 0; j < 6; j++) {
    const double f = (j + 0.5) / 6, hw = (w / 2) * std::sqrt(1 - f * f);
    panel(out, e, s - hw, s + hw, sp.doorH + (w / 2) * j / 6, sp.doorH + (w / 2) * (j + 1) / 6, sp.glass, 0.04);
  }
  if (sp.figH > 0) for (double k : {-1.0, 1.0}) {
    const auto xz = at(e, s + k * (w / 2 + 0.3), 0.75);
    prism(out, xz[0], xz[1], sp.doorH - 0.3, sp.doorH, 0.4, 8, sp.trim);
    prism(out, xz[0], xz[1], sp.doorH, sp.doorH + sp.figH * 0.72, 0.22, 8, sp.dark, 0, 0.17);
    prism(out, xz[0], xz[1], sp.doorH + sp.figH * 0.72, sp.doorH + sp.figH, 0.14, 8, sp.dark, 0, 0.12);
  }
  for (int q = 0; q < sp.swirls; q++) {
    const double k = q % 2 ? 1 : -1, cs = s + k * (0.5 + 0.35 * q), cy = sp.doorH + r + 0.4 + 0.45 * q;
    for (int j = 0; j < 7; j++) {
      const double t = double(j) / 7 * PI * 1.6, rr = 0.55 * (1 - double(j) / 9);
      lump(out, e, cs + k * jsCos(t) * rr, 0.2, cy + jsSin(t) * rr - 0.11, cy + jsSin(t) * rr + 0.11, 0.24, 0.4, j % 2 ? sp.trim : sp.iron);
    }
  }
}
inline void lavirotte(MeshBuilder& out, const Fit& fit, const Spec& sp) {  // :78
  const Ring ring = towerRing(fit);
  const double top = sp.F0 + sp.FH * sp.floors;
  faceBand(out, ring, 0, sp.F0, punched(sp.dark, sp.glass, sp.F0, sp.bay, 0.55, true, "terracotta"));
  faceBand(out, ring, sp.F0, top, punched(sp.body, sp.glass, sp.FH, sp.bay, 0.5, true, "terracotta"));
  stripRoof(out, ring, top, sp.roofRise, sp.slate, "tile");
  std::vector<int> fronts;
  for (int i = 0; i < int(ring.size()); i++) { const EdgeAt e = edgeAt(ring, i); if (-e.nz > 0.7 && e.L > 3) fronts.push_back(i); }
  int mainI = fronts.empty() ? 0 : fronts[0];
  for (int i : fronts) if (edgeAt(ring, i).L > edgeAt(ring, mainI).L) mainI = i;
  for (int i : fronts) {
    const EdgeAt e = edgeAt(ring, i);
    const double L = e.L;
    const bool isMain = i == mainI;
    lump(out, e, L / 2, 0.12, sp.F0 - 0.2, sp.F0 + 0.15, L, 0.24, sp.trim);
    for (int k = 1; k < sp.floors; k++) lump(out, e, L / 2, 0.05, sp.F0 + sp.FH * k - 0.08, sp.F0 + sp.FH * k + 0.08, L, 0.1, sp.dark);
    for (double k : sp.balconies) curvedBalcony(out, e, 0.4, L - 0.4, sp.F0 + sp.FH * k, sp);
    for (double t : sp.bows) {
      const auto xz = at(e, L * t, 0);
      prism(out, xz[0], xz[1], sp.F0 + sp.FH * sp.bowF0 - 0.6, sp.F0 + sp.FH * sp.bowF0, sp.bowR * 0.85, 12, sp.dark, 0, sp.bowR);
      for (int k = int(sp.bowF0); k <= sp.bowF1; k++) {
        const double y = sp.F0 + sp.FH * k;
        prism(out, xz[0], xz[1], y, y + 0.7, sp.bowR, 12, sp.body, surfaceTag("terracotta"));
        prism(out, xz[0], xz[1], y + 0.7, y + sp.FH - 0.35, sp.bowR - 0.05, 12, sp.glass, surfaceTag("glass"));
        prism(out, xz[0], xz[1], y + sp.FH - 0.35, y + sp.FH, sp.bowR + 0.05, 12, sp.trim);
      }
    }
    if (!isMain) continue;
    doorway(out, e, L / 2, sp);
    if (sp.crownW > 0) {
      const double w = L * sp.crownW;
      const int n = 9;
      for (int j = 0; j < n; j++) {
        const double f0 = double(j) / n, f1 = double(j + 1) / n, hw = (w / 2) * std::sqrt(1 - f0 * f0);
        lump(out, e, L / 2, 0.2, top + sp.crownH * f0, top + sp.crownH * f1, 2 * hw, 0.4, j % 2 ? sp.trim : sp.body);
      }
      panel(out, e, L / 2 - w * 0.18, L / 2 + w * 0.18, top + 0.3, top + sp.crownH * 0.6, sp.glass, 0.41);
    }
  }
}
inline const Spec& RAPP() {
  static const Spec S = {hex("#b98a4e"), hex("#7a5232"), hex("#d9b97c"), hex("#3b3a2c"), hex("#2c3437"), hex("#5d6268"), 4.2, 3.0, 6, 2.6, 2.2, 3.4, 1.8, 6,
    {1, 3, 5}, 0.9, 0.18, 2, {}, 0, 0, 0, 0.6, 3.2, 2.2};
  return S;
}
inline const Spec& CERAMIC() {
  static const Spec S = {hex("#c9a46e"), hex("#8a6440"), hex("#e6d2a6"), hex("#3b3a2c"), hex("#2c3437"), hex("#5d6268"), 4.0, 3.0, 7, 2.8, 2.0, 3.0, 0, 4,
    {6}, 0.7, 0.14, 2, {0.22, 0.78}, 1.1, 1, 5, 0, 0, 2.6};
  return S;
}
}  // namespace lavirotte_ts
inline void immeubleLavirotte(MeshBuilder& out, const Fit& fit) { lavirotte_ts::lavirotte(out, fit, lavirotte_ts::RAPP()); }
inline void ceramicHotel(MeshBuilder& out, const Fit& fit) { lavirotte_ts::lavirotte(out, fit, lavirotte_ts::CERAMIC()); }

}  // namespace geo
