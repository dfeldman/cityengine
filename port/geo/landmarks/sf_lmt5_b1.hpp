// lmT5b batch 1: sf/park-buildings.ts (mclarenLodge, stowLakeBoathouse), sf/alcatraz.ts (alcatrazLighthouse, alcatrazWaterTower).
// `// file.ts:N` tags. sign() is the documented no-op.
#pragma once
#include <cmath>
#include <string>
#include <tuple>
#include <utility>
#include "kit.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "sf_lmt1.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_lmt5_b1_ts {

// ---- park-buildings.ts
constexpr Rgb SANDSTONE{0.5, 0.49, 0.46};  // park-buildings.ts:13
constexpr Rgb TILE{0.42, 0.21, 0.16};
constexpr Rgb DARK{0.15, 0.15, 0.16};

// park-buildings.ts:17
inline void mclarenLodge(MeshBuilder& out, const Fit& fit) {
  const double H = 8;
  {
    TowerSpec s;
    s.height = H;
    s.tiers = {lmt1::mkTier(H, lmt1::TFB(FaceKind::punched, SANDSTONE).glass(Rgb{0.2, 0.21, 0.22}).pitch(3.4).floor(4).solid(0.6).arched().mat("ashlar"))};
    s.roof = TILE;
    Crown c = lmt1::mkCrown("hip", 3.5, TILE, "tile"); c.inset = 0.2; c.dormers = 3;
    s.crown = c;
    tower(out, fit, s);
  }
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 180));
  const double st = surfaceTag("ashlar");
  auto at = [&](double u, double o) -> std::pair<double, double> { return {e.mid.x + e.tx * u + e.nx * o, e.mid.z + e.tz * u + e.nz * o}; };
  const double u0 = -e.L * 0.18;
  auto [x, z] = at(u0, 2.5);
  boxAlong(out, x, 4.6, z, 5.5, 4.6, 2.5, e.heading, SANDSTONE, st);
  for (int k = 0; k < 5; k++) {  // :32
    std::tie(x, z) = at(u0, 2.5);
    boxAlong(out, x, 9.4 + k * 0.6, z, 5.9 - k * 1.1, 0.3, 2.9 - k * 0.55, e.heading, TILE, surfaceTag("tile"));
  }
  for (const double du : {-3.4, 0.0, 3.4}) {  // :36
    std::tie(x, z) = at(u0 + du, 5.02);
    boxAlong(out, x, 1.6, z, 1.25, 1.6, 0.04, e.heading, DARK, 0);
    boxAlong(out, x, 3.3, z, 0.9, 0.25, 0.04, e.heading, DARK, 0);
    boxAlong(out, x, 6.3, z, 1.3, 1.3, 0.04, e.heading, DARK, 0);
  }
  std::tie(x, z) = at(u0, 5.1);  // :43
  boxAlong(out, x, 5.3, z, 5.5, 0.4, 0.12, e.heading, Rgb{0.62, 0.6, 0.56}, st);
  for (int k = 0; k < 5; k++) {  // :46
    std::tie(x, z) = at(e.L * 0.08 + k * 3.2, 0.06);
    boxAlong(out, x, 1.6, z, 1.1, 1.6, 0.04, e.heading, DARK, 0);
  }
}

// park-buildings.ts:55
inline void stowLakeBoathouse(MeshBuilder& out, const Fit& fit) {
  const Rgb LOG{0.36, 0.27, 0.2}, ROOF{0.24, 0.22, 0.2}, DECK{0.48, 0.4, 0.32};
  {
    TowerSpec s;
    s.height = 3.6;
    s.tiers = {lmt1::mkTier(3.6, lmt1::TFB(FaceKind::punched, LOG).glass(Rgb{0.18, 0.18, 0.18}).pitch(3).floor(3.6).solid(0.55).mat("clapboard"))};
    s.roof = ROOF;
    Crown c = lmt1::mkCrown("hip", 2.6, ROOF, "tile"); c.inset = -0.9;
    s.crown = c;
    tower(out, fit, s);
  }
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 180));
  auto at = [&](double u, double o) -> std::pair<double, double> { return {e.mid.x + e.tx * u + e.nx * o, e.mid.z + e.tz * u + e.nz * o}; };
  for (int k = 0; k < 4; k++) {  // :66
    const auto [x, z] = at(0, 1.2);
    boxAlong(out, x, 4.0 + k * 0.55, z, 3.6 - k * 0.9, 0.28, 1.6, e.heading, ROOF, surfaceTag("tile"));
  }
  const auto [dx, dz] = at(0, 3.5);
  boxAlong(out, dx, 0.25, dz, e.L / 2, 0.25, 3, e.heading, DECK, surfaceTag("clapboard"));
  for (double u = -e.L / 2 + 1; u < e.L / 2; u += 3) {  // :72
    const auto [rx, rz] = at(u, 6.4);
    boxAlong(out, rx, 0.95, rz, 0.06, 0.45, 0.06, e.heading, LOG, 0);
  }
  const auto [rx, rz] = at(0, 6.4);
  boxAlong(out, rx, 1.4, rz, e.L / 2, 0.05, 0.06, e.heading, LOG, 0);
}

// ---- alcatraz.ts
constexpr Rgb AL_WHITE{0.90, 0.89, 0.85};  // alcatraz.ts:15
constexpr Rgb AL_BLACK{0.12, 0.12, 0.13};
constexpr Rgb AL_LANTERN{0.55, 0.62, 0.60};

// alcatraz.ts:36
inline void alcatrazLighthouse(MeshBuilder& out, const Fit&) {
  const double stone = surfaceTag("concrete");
  box(out, 0, 1.6, 0, 3.4, 1.6, 3.4, AL_WHITE, stone);
  prism(out, 0, 0, 3.2, 20.2, 2.4, 8, AL_WHITE, stone, 1.7);
  prism(out, 0, 0, 20.2, 20.6, 2.5, 8, AL_BLACK, surfaceTag("metal"));
  prism(out, 0, 0, 20.6, 23.2, 1.5, 8, AL_LANTERN, surfaceTag("glass"));
  prism(out, 0, 0, 23.2, 24.4, 1.7, 8, AL_BLACK, surfaceTag("metal"));
  prism(out, 0, 0, 24.4, 25.6, 0.5, 8, AL_BLACK, surfaceTag("metal"));
}

// alcatraz.ts:47
inline void alcatrazWaterTower(MeshBuilder& out, const Fit&) {
  const double metal = surfaceTag("metal");
  const Rgb RUSTY{0.72, 0.7, 0.64};
  const double LEG = 14;
  const double R = 4.2;
  for (int k = 0; k < 8; k++) {
    const double a = ((double)k / 8) * M_PI * 2;
    const double x = jsCos(a) * R * 0.95, z = jsSin(a) * R * 0.95;
    prism(out, x, z, 0, LEG, 0.2, 6, RUSTY, metal, 0.17);
  }
  for (const double y : {LEG * 0.35, LEG * 0.7}) prism(out, 0, 0, y - 0.1, y + 0.1, R * 0.97, 8, RUSTY, metal, R * 0.97, false);
  prism(out, 0, 0, LEG - 0.3, LEG, R + 0.6, 16, AL_BLACK, metal);
  prism(out, 0, 0, LEG, LEG + 8, R, 20, RUSTY, metal);
  prism(out, 0, 0, LEG + 8, LEG + 10.2, R + 0.15, 20, RUSTY, metal, 0.3);
  // alcatraz.ts:74 the red lettering of the 1969 occupation: each word its own flat sign laid tangent to the tank at its angle
  const Rgb RED{0.66, 0.14, 0.12};
  const std::vector<std::pair<std::string, double>> lines = {{"PEACE AND FREEDOM", 0.48}, {"WELCOME", 0.85}, {"HOME OF THE FREE", 0.5}, {"INDIAN LAND", 0.66}};
  for (size_t k = 0; k < lines.size(); k++) {
    const std::string& text = lines[k].first;
    const double h = lines[k].second;
    const double y = LEG + 6.7 - (double)k * 1.55;
    std::vector<std::string> words;
    { size_t st = 0; while (true) { const size_t sp = text.find(' ', st); if (sp == std::string::npos) { words.push_back(text.substr(st)); break; } words.push_back(text.substr(st, sp - st)); st = sp + 1; } }
    std::vector<double> ww;
    for (const std::string& wd : words) ww.push_back((double)wd.length() * h * 0.85);
    const double gap = h * 0.5;
    double sum = 0;
    for (const double q : ww) sum = sum + q;
    const double total = sum + gap * (double)(words.size() - 1);
    double arc = -total / 2;
    for (size_t j = 0; j < words.size(); j++) {
      const double a = (arc + ww[j] / 2) / R;
      arc += ww[j] + gap;
      const double r = R + 0.06;
      SignSpec ss; ss.type = "flat"; ss.text = words[j]; ss.h = h; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.lit = "none"; ss.w = ww[j];
      sign(out, ss, signPoint(jsSin(a) * r, y, -jsCos(a) * r, jsAtan2(jsSin(a), -jsCos(a))));
    }
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "mclarenLodge") mclarenLodge(out, f);
  else if (k == "stowLakeBoathouse") stowLakeBoathouse(out, f);
  else if (k == "alcatrazLighthouse") alcatrazLighthouse(out, f);
  else if (k == "alcatrazWaterTower") alcatrazWaterTower(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "mclarenLodge" || k == "stowLakeBoathouse" || k == "alcatrazLighthouse" || k == "alcatrazWaterTower"; }

}  // namespace sf_lmt5_b1_ts
}  // namespace geo
