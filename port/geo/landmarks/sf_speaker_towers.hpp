// landmarks/sf/speaker-towers.ts — Aquatic Park's two speaker towers, the Potrero power-station stack and the two Nob Hill
// water tanks. Line-by-line; `// speaker-towers.ts:N` tags. surfaceTag() is the cartoon-material channel (models.hpp).
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_speaker_towers_ts {  // file-local TS names (speaker-towers.ts)
constexpr Rgb WHITE{0.92, 0.92, 0.9}, SLOT{0.3, 0.32, 0.34};

// :15 speakerTower(out, _fit)
inline void speakerTower(MeshBuilder& out, const Fit& /*_fit*/) {
  const double c = surfaceTag("concrete");  // :16
  prism(out, 0, 0, 0, 7.4, 0.8, 12, WHITE, c, 0.75);  // :17
  // the flare, the drum and its louvres: white rings with dark slots between them
  prism(out, 0, 0, 7.4, 8.3, 0.75, 20, WHITE, c, 2.1);  // :19
  prism(out, 0, 0, 8.3, 8.6, 2.15, 24, WHITE, c);  // :20
  for (int k = 0; k < 4; k++) {  // :21
    const double y = 8.6 + k * 0.55;  // :22
    prism(out, 0, 0, y, y + 0.35, 1.95, 24, SLOT, 0);  // :23
    prism(out, 0, 0, y + 0.35, y + 0.55, 2.15, 24, WHITE, c);  // :24
  }
  prism(out, 0, 0, 10.8, 11, 2.25, 24, WHITE, c);  // :26
}

// :35 potreroStack(out, fit)
inline void potreroStack(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 40 ? fit.height : 91.44;  // :36
  const double R0 = jsMax(3.5, jsMin(fit.hx, fit.hz));  // :37
  const double R1 = R0 * 0.55;
  const double c = surfaceTag("concrete");  // :38
  auto at = [&](double y) -> double { return R0 + (R1 - R0) * (y / H); };  // :39
  prism(out, 0, 0, 0, H - 4, R0, 20, Rgb{0.72, 0.71, 0.68}, c, at(H - 4));  // :40
  prism(out, 0, 0, H - 4, H, at(H - 4), 20, Rgb{0.36, 0.34, 0.32}, c, R1);  // :41
  prism(out, 0, 0, H - 9, H - 8.5, at(H - 9) + 0.9, 20, Rgb{0.3, 0.3, 0.3}, surfaceTag("metal"), at(H - 8.5) + 0.9);  // :42
}

// :51 waterTank(out, fit)
inline void waterTank(MeshBuilder& out, const Fit& fit) {
  const double R = jsMax(5, jsMin(fit.hx, fit.hz) - 0.3);  // :52
  const double H = fit.height > 6 && fit.height < 20 ? fit.height : 11;  // :53
  const Rgb STEEL{0.72, 0.72, 0.68}, ROOF{0.36, 0.36, 0.35};  // :54
  const double m = surfaceTag("metal");
  prism(out, 0, 0, 0, H, R, 24, STEEL, m);  // :55
  for (int k = 1; k < 4; k++) prism(out, 0, 0, (H * k) / 4 - 0.08, (H * k) / 4 + 0.08, R + 0.05, 24, Rgb{0.6, 0.6, 0.57}, m);  // :56
  prism(out, 0, 0, H, H + 0.5, R + 0.9, 24, ROOF, m, R + 0.9);  // :57
  prism(out, 0, 0, H + 0.5, H + 0.5 + R * 0.35, R + 0.9, 24, ROOF, m, 1.2);  // :58
  prism(out, 0, 0, H + 0.5 + R * 0.33, H + 1.6 + R * 0.35, 1.1, 8, ROOF, m, 0.9);  // :59
}

// :63 SPEAKER_TOWERS — one name per tower (a builder named by two entries reads as a dead duplicate to the audits)
struct Row { std::string key; int kind; };  // kind: 0 speakerTower, 1 potreroStack, 2 waterTank
inline const std::vector<Row>& rows() {
  static const std::vector<Row> R = {
    {"speakerTowerEast", 0}, {"speakerTowerWest", 0}, {"potreroStack", 1}, {"ashburyTank", 2}, {"jonesStreetTank", 2},
  };
  return R;
}

inline bool has(const std::string& key) {
  for (const Row& r : rows()) if (r.key == key) return true;
  return false;
}

// Builds one speaker-tower family key; false when the key is not in SPEAKER_TOWERS.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  for (const Row& r : rows()) {
    if (r.key != key) continue;
    if (r.kind == 0) speakerTower(out, fit);
    else if (r.kind == 1) potreroStack(out, fit);
    else waterTank(out, fit);
    return true;
  }
  return false;
}

}  // namespace sf_speaker_towers_ts
}  // namespace geo
