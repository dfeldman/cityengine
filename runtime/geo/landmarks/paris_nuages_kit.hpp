// paris/defense2/nuages-kit.ts — Aillaud's Tours Nuages, whole file. Line-by-line; `// nuages-kit.ts:N` tags.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "jsnum.hpp"
#include "kit.hpp"
#include "tower.hpp"

namespace geo {

namespace nuages_kit_ts {  // nuages-kit.ts's file-local names
// nuages-kit.ts:18 palette, darkest/bluest first; the band's height shifts the pick toward the pale end
inline const std::vector<std::string> NUAGES_TONES = {"#5f7f9e", "#7894b0", "#8fa79c", "#c9988a", "#9aabbd", "#dcb3a0", "#b4c5d6", "#cfd9e2", "#e6e9e8"};
// nuages-kit.ts:22 per-tower palette families
inline const std::vector<std::string> SKY = {"#4f6f95", "#6d8db3", "#8eaacb", "#a9c0da", "#c3d4e6", "#d8e3ee", "#e8eef3", "#f1f3f4"};
inline const std::vector<std::string> RUST = {"#4a5f78", "#62788f", "#7a6862", "#8c7a70", "#8095aa", "#a59487", "#adbccb", "#d3dae0"};
inline const std::vector<std::string> GREEN = {"#56675f", "#6d7f73", "#83948a", "#98a89f", "#8a9db0", "#b2beb6", "#ccd5d0", "#e2e6e3"};
// nuages-kit.ts:26 FAMILY_WEIGHTS
struct FamilyWeight { const char* key; double w; };
inline const FamilyWeight FAMILY_WEIGHTS[3] = {{"sky", 0.7}, {"rust", 0.18}, {"green", 0.12}};
// nuages-kit.ts:28
inline const std::string GLASS = "#3b434c", ROOF = "#8f9396", LOBBY = "#6d7479", PARAPET = "#d2d8dc";
// nuages-kit.ts:29
constexpr double LOBBY_H = 3.5, FLOOR = 2.7, PITCH = 1.7, SOLID = 0.74, PARAPET_H = 1.0;
// nuages-kit.ts:31 horizontal colour bands up the tower, edges per patch, and how strongly height lightens the tone
constexpr int BANDS = 7, RUN = 3;
constexpr double LIFT = 0.4;

// nuages-kit.ts:33
inline double hash(double a, double b, double s) {
  int32_t h = toInt32(a * 374761393 + b * 668265263 + s * 2147483647);
  h = imul(static_cast<double>(h ^ static_cast<int32_t>(static_cast<uint32_t>(h) >> 13)), 1274126177);
  const uint32_t y = static_cast<uint32_t>(h) ^ (static_cast<uint32_t>(h) >> 16);
  return static_cast<double>(y) / 4294967296.0;
}

// nuages-kit.ts:39
inline TowerFace face(const std::string& tone) {
  TowerFace f;
  f.kind = FaceKind::punched;
  f.wall = hex(tone);
  f.glass = hex(GLASS);
  f.floor = FLOOR;
  f.pitch = PITCH;
  f.solid = SOLID;
  f.material = "concrete";
  return f;
}
}  // namespace nuages_kit_ts

// nuages-kit.ts:42 — nuages: the lobed tower with per-edge, per-band mosaic colours; `family` '' = undefined
inline void nuages(MeshBuilder& out, const Fit& fit, double height, double seed, const std::string& family = "") {
  double pick = nuages_kit_ts::hash(seed, 7, 3);  // nuages-kit.ts:43
  std::string fam = family;
  for (const nuages_kit_ts::FamilyWeight& fw : nuages_kit_ts::FAMILY_WEIGHTS) {  // nuages-kit.ts:44
    if (!fam.empty()) break;
    if (pick < fw.w) fam = fw.key;
    else pick -= fw.w;
  }
  std::vector<std::string> tones;  // nuages-kit.ts:45 NUAGES_FAMILIES[fam ?? 'sky'] ?? NUAGES_TONES
  if (fam == "sky" || fam.empty()) tones = nuages_kit_ts::SKY;
  else if (fam == "rust") tones = nuages_kit_ts::RUST;
  else if (fam == "green") tones = nuages_kit_ts::GREEN;
  else tones = nuages_kit_ts::NUAGES_TONES;
  const size_t n = towerRing(fit).size();  // nuages-kit.ts:46
  std::vector<Tier> tiers;  // nuages-kit.ts:47
  for (int b = 0; b < nuages_kit_ts::BANDS; b++) {  // nuages-kit.ts:48
    const double up = static_cast<double>(b) / (nuages_kit_ts::BANDS - 1);  // nuages-kit.ts:49
    // nuages-kit.ts:50 Map<tone, edges> in insertion order
    std::vector<std::pair<int, std::vector<int>>> groups;
    for (size_t e = 0; e < n; e++) {  // nuages-kit.ts:51
      const double r = nuages_kit_ts::hash(std::floor((static_cast<double>(e) + (b % 2) * 1.5) / nuages_kit_ts::RUN), b, seed);  // nuages-kit.ts:52
      const int t = static_cast<int>(std::min(static_cast<double>(tones.size() - 1), std::floor((r * (1 - nuages_kit_ts::LIFT) + up * nuages_kit_ts::LIFT) * tones.size())));  // nuages-kit.ts:53
      size_t gi = 0;
      while (gi < groups.size() && groups[gi].first != t) gi++;
      if (gi == groups.size()) groups.push_back({t, {}});
      groups[gi].second.push_back(static_cast<int>(e));  // nuages-kit.ts:54
    }
    Tier tier;  // nuages-kit.ts:56
    tier.to = static_cast<double>(b + 1) / nuages_kit_ts::BANDS;
    tier.face = nuages_kit_ts::face(tones[groups[0].first]);  // nuages-kit.ts:57 face(tones[first[0]])
    for (size_t gi = 1; gi < groups.size(); gi++) {  // nuages-kit.ts:58 faceOverrides: rest.map
      FaceOverride ov;
      ov.edges = groups[gi].second;
      ov.face = nuages_kit_ts::face(tones[groups[gi].first]);
      tier.faceOverrides.push_back(ov);
    }
    tiers.push_back(tier);
  }
  TowerSpec spec;  // nuages-kit.ts:61
  spec.height = height;
  spec.roof = hex(nuages_kit_ts::ROOF);
  BaseSpec base;  // nuages-kit.ts:63
  base.height = nuages_kit_ts::LOBBY_H;
  base.face.kind = FaceKind::blank;
  base.face.wall = hex(nuages_kit_ts::LOBBY);
  base.face.material = "concrete";
  spec.base = base;
  spec.tiers = tiers;  // nuages-kit.ts:66
  Crown crown;  // nuages-kit.ts:67
  crown.kind = "parapet";
  crown.height = nuages_kit_ts::PARAPET_H;
  crown.colour = hex(nuages_kit_ts::PARAPET);
  spec.crown = crown;
  tower(out, fit, spec);  // nuages-kit.ts:61-68
}

// nuages-kit.ts:71 — the generic family member (the unnamed Aillaud towers); height comes from the manifest entry
inline void nuagesTower(MeshBuilder& out, const Fit& fit) {
  const double height = (fit.height != 0 && !std::isnan(fit.height)) ? fit.height : 54.0;  // fit.height || 54
  nuages(out, fit, height, jsRound(fit.hx * 97 + fit.hz * 31));  // Math.round(hx*97 + hz*31)
}

}  // namespace geo
