// landmarks/sf/thirty-otis.ts — thirtyOtis, bayViewTower, yerbaBuenaLofts, eightOctavia. `// thirty-otis.ts:N`.
#pragma once
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "sf_lmt1.hpp"
#include "sf_lmt2_common.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_lmt5_thirty_otis_ts {

constexpr Rgb WHITE{0.9, 0.9, 0.88};  // :15
constexpr Rgb GLASS{0.3, 0.4, 0.5};
constexpr Rgb BLUE{0.32, 0.47, 0.64};

// thirty-otis.ts:18
inline void thirtyOtis(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 40 ? fit.height : 76;
  {
    TowerSpec s;
    s.height = H;
    BaseSpec b; b.height = 6; b.face = lmt1::TFB(FaceKind::curtain, Rgb{0.35, 0.36, 0.38}).glass(Rgb{0.25, 0.3, 0.34}).pitch(3).floor(6);
    s.base = b;
    s.tiers = {lmt1::mkTier(H, lmt1::TFB(FaceKind::punched, WHITE).glass(GLASS).pitch(1.6).solid(0.32).floor(2.9).mat("concrete"))};
    s.roof = Rgb{0.6, 0.6, 0.6};
    s.crown = lmt1::mkCrown("parapet", 1.2, WHITE);
    tower(out, fit, s);
  }
  const Ring ring = towerRing(fit);  // :33
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 90));
  const double w = e.L * 0.4;
  const P2 a{e.mid.x - e.tx * w / 2, e.mid.z - e.tz * w / 2}, b{e.mid.x + e.tx * w / 2, e.mid.z + e.tz * w / 2};
  if (e.L > 4) faceOn(out, Ring{a, b}, 0, 6, H + 1.2, lmt1::TFB(FaceKind::curtain, BLUE).glass(BLUE).glassIsWall().pitch(1.5).floor(2.9).mat("metal"), 0.12);
}

// thirty-otis.ts:47
inline void bayViewTower(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 40 ? fit.height : 63;
  TowerSpec s;
  s.height = H;
  BaseSpec b; b.height = 13; b.face = lmt1::TFB(FaceKind::fins, Rgb{0.14, 0.14, 0.15}).glass(Rgb{0.08, 0.08, 0.09}).pitch(1.2).solid(0.3).depth(0.15).floor(3.2).mat("metal");
  s.base = b;
  Tier t = lmt1::mkTier(H, lmt1::TFB(FaceKind::fins, Rgb{0.34, 0.36, 0.38}).glass(Rgb{0.16, 0.19, 0.23}).pitch(1.5).solid(0.22).depth(0.35).floor(3.6).mat("metal"));
  TierCornice c; c.depth = 0.6; c.height = 0.4; c.colour = Rgb{0.3, 0.31, 0.33}; t.cornice = c;
  s.tiers = {t};
  s.roof = Rgb{0.4, 0.4, 0.4};
  s.crown = lmt1::mkCrown("parapet", 1.4, Rgb{0.3, 0.31, 0.33});
  tower(out, fit, s);
}

// the LCG: k = (k * 1103515245 + 12345) & 0x7fffffff  — the product leaves 2^53 in JS, so it is computed in double then ToInt32'd
struct Lcg {
  double k;
  double operator()() {
    k = (double)(toInt32(k * 1103515245.0 + 12345.0) & 0x7fffffff);
    return std::fmod(k, 1000.0) / 1000;
  }
};

// thirty-otis.ts:67
inline void yerbaBuenaLofts(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 15 ? fit.height : 26;
  const Rgb CONC{0.72, 0.72, 0.7}, FROST{0.68, 0.75, 0.79}, DARK{0.16, 0.17, 0.18};
  const double conc = surfaceTag("concrete"), glass = surfaceTag("glass");
  {
    TowerSpec s;
    s.height = H;
    BaseSpec b; b.height = 4; b.face = lmt1::TFB(FaceKind::curtain, Rgb{0.62, 0.62, 0.6}).glass(Rgb{0.3, 0.4, 0.44}).pitch(3).floor(4);
    s.base = b;
    s.tiers = {lmt1::mkTier(H, lmt1::TFB(FaceKind::blank, DARK).mat("concrete"))};
    s.roof = Rgb{0.5, 0.5, 0.5};
    s.crown = lmt1::mkCrown("parapet", 0.6, CONC);
    tower(out, fit, s);
  }
  const Ring ring = towerRing(fit);
  const double FL = 3.6, CELL = 4.2;
  Lcg rnd{7};
  for (size_t i = 0; i < ring.size(); i++) {  // :84
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 6) continue;
    const double n = jsMax(1, jsRound(e.L / CELL)), cw = e.L / n;
    auto at = [&](double u, double o) -> std::array<double, 2> { return {e.mid.x + e.tx * u + e.nx * o, e.mid.z + e.tz * u + e.nz * o}; };
    for (double y = 4; y <= H + 0.01; y += FL) {
      const auto p = at(0, 0.15);
      boxAlong(out, p[0], y, p[1], e.L / 2, 0.2, 0.15, e.heading, CONC, conc);
    }
    for (int c = 0; c <= n; c++) {
      const auto p = at(-e.L / 2 + c * cw, 0.15);
      boxAlong(out, p[0], (4 + H) / 2, p[1], 0.2, (H - 4) / 2, 0.15, e.heading, CONC, conc);
    }
    for (double y = 4; y + FL <= H + 0.01; y += FL) {
      for (int c = 0; c < n; c++) {
        const double r = rnd();
        if (r < 0.32) continue;
        const bool proud = r > 0.82;
        const auto p = at(-e.L / 2 + (c + 0.5) * cw, proud ? 0.7 : 0.05);
        boxAlong(out, p[0], y + FL / 2, p[1], cw / 2 - 0.25, FL / 2 - 0.25, proud ? 0.65 : 0.05, e.heading, FROST, glass);
      }
    }
  }
}

// thirty-otis.ts:117
inline void eightOctavia(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 10 && fit.height < 25 ? fit.height : 17;
  const Rgb PANEL{0.56, 0.66, 0.72}, LOUVRE{0.72, 0.78, 0.82}, DARK{0.2, 0.24, 0.27};
  const double metal = surfaceTag("metal");
  {
    TowerSpec s;
    s.height = H;
    BaseSpec b; b.height = 4; b.face = lmt1::TFB(FaceKind::curtain, Rgb{0.4, 0.42, 0.44}).glass(Rgb{0.18, 0.22, 0.25}).pitch(3.5).floor(4);
    s.base = b;
    s.tiers = {lmt1::mkTier(H, lmt1::TFB(FaceKind::blank, DARK).mat("metal"))};
    s.roof = Rgb{0.5, 0.5, 0.5};
    s.crown = lmt1::mkCrown("parapet", 0.5, PANEL);
    tower(out, fit, s);
  }
  const Ring ring = towerRing(fit);
  const double FL = 3.1, CELL = 2.6;
  Lcg rnd{11};
  for (size_t i = 0; i < ring.size(); i++) {  // :134
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 5) continue;
    const double n = jsMax(1, jsRound(e.L / CELL)), cw = e.L / n;
    auto at = [&](double u, double o) -> std::array<double, 2> { return {e.mid.x + e.tx * u + e.nx * o, e.mid.z + e.tz * u + e.nz * o}; };
    for (double y = 4; y + FL <= H + 0.01; y += FL) {
      for (int c = 0; c < n; c++) {
        const double u = -e.L / 2 + (c + 0.5) * cw;
        if (rnd() < 0.55) {
          const auto p = at(u, 0.06);
          boxAlong(out, p[0], y + FL / 2, p[1], cw / 2 - 0.04, FL / 2 - 0.08, 0.05, e.heading, PANEL, metal);
        } else {
          const auto bp = at(u, 0.05);
          boxAlong(out, bp[0], y + FL / 2, bp[1], cw / 2 - 0.04, FL / 2 - 0.08, 0.04, e.heading, DARK, 0);
          for (int f = 0; f < 3; f++) {
            const auto p = at(u - cw / 2 + (f + 0.5) * (cw / 3), 0.18);
            boxAlong(out, p[0], y + FL / 2, p[1], 0.06, FL / 2 - 0.08, 0.12, e.heading, LOUVRE, metal);
          }
        }
      }
      const auto p = at(0, 0.1);
      boxAlong(out, p[0], y, p[1], e.L / 2, 0.08, 0.1, e.heading, LOUVRE, metal);
    }
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "thirtyOtis") thirtyOtis(out, f);
  else if (k == "bayViewTower") bayViewTower(out, f);
  else if (k == "yerbaBuenaLofts") yerbaBuenaLofts(out, f);
  else if (k == "eightOctavia") eightOctavia(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "thirtyOtis" || k == "bayViewTower" || k == "yerbaBuenaLofts" || k == "eightOctavia"; }

}  // namespace sf_lmt5_thirty_otis_ts
}  // namespace geo
