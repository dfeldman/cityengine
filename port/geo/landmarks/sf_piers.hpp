// landmarks/sf/piers.ts — The Embarcadero's piers: the shared pier() bulkhead + shed, its presets and Pier 15. Line-by-line; `// piers.ts:N` tags.
// sign()/signText() are Babylon-textured side channels (signage.hpp, parts.hpp): documented no-ops here.
#pragma once
#include <cmath>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "kit.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_piers_ts {  // file-local TS names (piers.ts), apart from the shared models.ts helpers
constexpr Rgb STUCCO{0.9, 0.85, 0.72}, SEA_GREEN{0.13, 0.36, 0.33}, ROOF{0.42, 0.44, 0.45}, TILE{0.55, 0.28, 0.2}, DARK{0.12, 0.13, 0.14};
constexpr Rgb GLAZE{0.2, 0.25, 0.28};

// :24 PierSpec
enum class PierStyle { beaux, mission, plain };
struct PierSpec {
  std::string number;                       // :26 the number over the portal, as it is painted
  PierStyle style = PierStyle::beaux;       // :28
  std::optional<double> height;             // :30 the bulkhead's height, metres (default 11)
  std::optional<Rgb> wall;                  // :31
  std::optional<Rgb> trim;                  // :33 doors, sash and ironwork: the Port's sea green
};

// :41 pier(out, fit, spec) — the bulkhead across the front, the shed running out to -z.
inline void pier(MeshBuilder& out, const Fit& fit, const PierSpec& spec) {
  const double stucco = surfaceTag("stucco");   // :42
  const double metal = surfaceTag("metal");     // :43
  const double concrete = surfaceTag("concrete");  // :44
  const Rgb wall = spec.wall ? *spec.wall : STUCCO;   // :45
  const Rgb trim = spec.trim ? *spec.trim : SEA_GREEN;  // :46
  const double H = spec.height ? *spec.height : 11.0;   // :47
  const double hx = jsMax(8, fit.hx);   // :48
  const double hz = jsMax(12, fit.hz);  // :49
  const double front = hz;              // :50 the bulkhead's face, toward the street
  const double bulk = jsMin(14, hz * 0.3);  // :51 how deep the bulkhead building is

  // :53 the bulkhead: a box with its front dressed
  box(out, 0, H / 2, front - bulk / 2, hx, H / 2, bulk / 2, wall, stucco);  // :54
  // :55 the pilasters: a bay every 6 m across the front, standing a little proud
  const int bays = (int)jsMax(3, jsRound((hx * 2) / 6));  // :56
  const double bw = (hx * 2) / bays;  // :57
  for (int i = 0; i <= bays; i++) {   // :58
    const double x = -hx + i * bw;
    box(out, x, H / 2, front + 0.12, 0.5, H / 2 - 0.4, 0.25, wall, stucco);
  }
  // :62 the openings: glazing with the Port's sea-green sash, and the portal under a solid round head (2026-10-06)
  auto sash = [&](double x, double y, double hw, double hh, bool arched) {  // :66
    box(out, x, y, front + 0.04, hw + 0.15, hh + 0.15, 0.06, trim, metal);
    box(out, x, y, front + 0.09, hw, hh, 0.04, GLAZE, surfaceTag("glass"));
    for (double f : {-0.5, 0.0, 0.5}) box(out, x + f * hw, y, front + 0.15, 0.05, hh, 0.03, trim, metal);
    for (double f : {-0.34, 0.34}) box(out, x, y + f * hh, front + 0.15, hw, 0.05, 0.03, trim, metal);
    if (arched) {
      // the round head over the sash: glazing in four steps, and its sash ring
      for (int k = 0; k < 4; k++) {
        const double t = (k + 0.5) / 4, w = hw * std::sqrt(1 - t * t);
        box(out, x, y + hh + hw * 0.6 * (k + 0.5) / 4, front + 0.09, w, (hw * 0.6) / 8, 0.04, GLAZE, surfaceTag("glass"));
      }
      for (int k = 0; k <= 8; k++) {
        const double a = (M_PI * k) / 8;
        box(out, x + jsCos(a) * hw, y + hh + jsSin(a) * hw * 0.6, front + 0.14, 0.09, 0.09, 0.04, trim, metal);
      }
    }
  };
  const int mid = bays / 2;  // :83 Math.floor(bays / 2)
  const bool historic = spec.style != PierStyle::plain;  // :84
  for (int i = 0; i < bays; i++) {  // :85
    const double x = -hx + (i + 0.5) * bw;
    const bool portal = i == mid || (bays > 5 && (i == mid - 1 || i == mid + 1));
    if (portal) {
      const double r = bw / 2 - 0.7, spring = 5.6;
      // the doorway: a dark recess with the sea-green roller door, under a round head filled in dark
      box(out, x, spring / 2, front + 0.06, r, spring / 2, 0.1, DARK, concrete);
      box(out, x, 2.6, front + 0.13, r - 0.2, 2.6, 0.06, trim, metal);
      if (historic) {
        for (int k = 0; k < 6; k++) {
          const double t = (k + 0.5) / 6, w = r * std::sqrt(1 - t * t);
          box(out, x, spring + r * (k + 0.5) / 6, front + 0.06, w, r / 12, 0.1, DARK, concrete);
        }
        // the voussoirs round it, and a keystone
        for (int k = 0; k <= 10; k++) {
          const double a = (M_PI * k) / 10;
          box(out, x + jsCos(a) * (r + 0.3), spring + jsSin(a) * (r + 0.3), front + 0.16, 0.32, 0.32, 0.1, wall, stucco);
        }
        box(out, x, spring + r + 0.45, front + 0.22, 0.4, 0.55, 0.12, wall, stucco);
      }
    } else {
      // two storeys of windows: the upper ones round-headed on the historic fronts
      sash(x, 3.0, bw / 2 - 1.2, 1.4, false);
      sash(x, 7.0, bw / 2 - 1.3, 1.1, historic);
    }
  }
  // :111 the cornice: a moulded band across the front, and the parapet standing on the building behind it
  box(out, 0, H - 0.5, front + 0.25, hx + 0.3, 0.4, 0.35, wall, stucco);
  box(out, 0, H - 0.05, front + 0.45, hx + 0.45, 0.12, 0.5, {0.95, 0.92, 0.82}, stucco);
  box(out, 0, H - 1.05, front + 0.18, hx + 0.2, 0.1, 0.25, {0.8, 0.75, 0.62}, stucco);
  box(out, 0, H + 0.6, front - bulk / 2, hx, 0.7, bulk / 2 - 0.15, wall, stucco);
  // :116 and the panel the number is painted on, standing proud of the parapet's face
  box(out, 0, H + 0.6, front + 0.02, hx * 0.22, 0.75, 0.06, wall, stucco);
  if (spec.style == PierStyle::mission) {  // :118 a pent of red tile over the parapet
    const int n = (int)jsRound(hx);
    for (int i = 0; i < n; i++) {
      const double x = -hx + (i + 0.5) * ((hx * 2) / n);
      box(out, x, H + 1.5, front + 0.15, (hx * 2) / n / 2, 0.12, 0.7, TILE, surfaceTag("tile"));
    }
  }
  {  // :126 PIER and its number over the portal, in the frieze
    const bool mission = spec.style == PierStyle::mission;
    SignSpec ss; ss.type = "flat"; ss.text = "PIER " + spec.number; ss.h = mission ? 0.85 : 1.2; ss.face = "roman"; ss.weight = "bold"; ss.colour = spec.style == PierStyle::plain ? DARK : trim; ss.tracking = 0.12; ss.lit = "none";
    ss.w = mission ? jsMin(hx * 0.3, 5 + (double)spec.number.size() * 0.8) : jsMin(hx * 0.42, 6 + (double)spec.number.size() * 0.9);
    sign(out, ss, signPoint(0, mission ? H + 0.45 : H + 0.6, front + 0.08, 0.0));
  }

  // :129 the shed behind: a long hall with a clerestory, on the deck
  const double shedH = jsMin(7.5, H - 3);
  const double back = -hz;
  box(out, 0, (shedH + 0.8) / 2, (front - bulk + back) / 2, hx - 1.5, (shedH - 0.8) / 2, (front - bulk - back) / 2 - 0.05, wall, stucco);
  // :133 the roof: a shallow barrel of a few facets, or a gable for the plain ones
  const double rz0 = back;   // :134
  const double rz1 = front - bulk;  // :135
  const int facets = spec.style == PierStyle::plain ? 2 : 6;  // :136
  for (int i = 0; i < facets; i++) {  // :137
    const double a0 = (i / (double)facets) * M_PI;
    const double a1 = ((i + 1) / (double)facets) * M_PI;
    auto P = [&](double a) -> V2 {
      return {jsCos(a) * (hx - 1.5), shedH + jsSin(a) * (spec.style == PierStyle::plain ? 2.2 : 3.4)};
    };
    const V2 p0 = P(a0), p1 = P(a1);
    out.quad({{{p0[0], p0[1], rz0}, {p1[0], p1[1], rz0}, {p1[0], p1[1], rz1}, {p0[0], p0[1], rz1}}},
             {jsCos((a0 + a1) / 2), jsSin((a0 + a1) / 2), 0},
             {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, ROOF, metal);
  }
  // :146 the clerestory windows down both flanks of the shed
  for (double s : {-1.0, 1.0}) {  // :147
    for (double z = rz0 + 6; z < rz1 - 4; z += 6) {
      box(out, s * (hx - 1.45), shedH - 1.2, z, 0.05, 0.7, 2, trim, metal);
    }
  }
  // :152 the substructure: dark timber and concrete from the deck down past the waterline (BUGS.md #258, 2026-10-03)
  box(out, 0, -2.85, 0, hx - 0.05, 2.75, hz - 0.05, {0.24, 0.22, 0.2}, concrete);  // :157
  // :158 the deck's edge and its piles, out over the water
  box(out, 0, 0.4, (rz0 + rz1) / 2, hx, 0.4, (rz1 - rz0) / 2, {0.5, 0.49, 0.47}, concrete);  // :159
  for (double s : {-1.0, 1.0}) {  // :160
    for (double z = rz0 + 3; z < rz1; z += 9) strut(out, {s * (hx - 0.3), 0, z}, {s * (hx - 0.3), -4, z}, 0.35, 0.35, {0.36, 0.34, 0.3}, concrete);
  }
}

// :177 pier15: the Exploratorium — the bulkhead, the name band, and the glass bay observatory at the bay end.
inline void pier15(MeshBuilder& out, const Fit& fit) {
  pier(out, fit, PierSpec{"15", PierStyle::mission});
  // :179 the name on its own dark band across the bulkhead (owner, 2026-10-17)
  box(out, 0, 8.55, fit.hz + 0.75, jsMin(fit.hx * 0.75, 11), 0.85, 0.08, {0.12, 0.13, 0.14}, surfaceTag("metal"));
  signText(out, "EXPLORATORIUM", 0, 8.55, fit.hz + 0.86, 1.1, Rgb{0.95, 0.95, 0.93});  // :183
  // :183 at the bay end, from the deck up past the crown of the shed's roof
  const double L = jsMin(22, fit.hz * 0.3), W = fit.hx - 1.5 + 0.35;
  box(out, 0, 6.1, -fit.hz + L / 2 + 1, W, 5.3, L / 2, {0.34, 0.45, 0.5}, surfaceTag("glass"));
  box(out, 0, 11.55, -fit.hz + L / 2 + 1, W + 0.3, 0.15, L / 2 + 0.3, {0.85, 0.85, 0.83}, surfaceTag("metal"));
}

// :168 PIERS — the presets (one per manifest key; the Fort Mason three share a plain wall).
struct PierRow { std::string key; PierSpec spec; };
inline const std::vector<PierRow>& presetRows() {
  static const std::vector<PierRow> R = {
    {"pier1", {"1", PierStyle::beaux}},
    {"pier3", {"3", PierStyle::beaux}},
    {"pier5", {"5", PierStyle::beaux}},
    {"pier9", {"9", PierStyle::beaux}},
    {"pier17", {"17", PierStyle::mission}},   // :190
    {"pier19", {"19", PierStyle::mission}},
    {"pier23", {"23", PierStyle::mission}},
    {"pier29", {"29", PierStyle::beaux}},     // :193
    {"pier31", {"31", PierStyle::beaux}},
    {"pier33", {"33", PierStyle::beaux}},
    {"pier35", {"35", PierStyle::plain}},
    {"pier45", {"45", PierStyle::plain}},
    {"pier24", {"24", PierStyle::beaux, 10.0}},  // :199 south of the Bay Bridge
    {"pier26", {"26", PierStyle::beaux, 10.0}},
    {"pier28", {"28", PierStyle::beaux, 10.0}},
    {"pier38", {"38", PierStyle::plain, 9.0}},
    {"pier40", {"40", PierStyle::plain, 9.0}},
    {"pier48", {"48", PierStyle::plain, 13.0}},
    {"fortMasonPier1", {"1", PierStyle::plain, 10.0, Rgb{0.8, 0.79, 0.75}}},  // :206
    {"fortMasonPier2", {"2", PierStyle::plain, 10.0, Rgb{0.8, 0.79, 0.75}}},
    {"fortMasonPier3", {"3", PierStyle::plain, 10.0, Rgb{0.8, 0.79, 0.75}}},
  };
  return R;
}

inline bool has(const std::string& key) {
  if (key == "pier15") return true;
  for (const auto& r : presetRows()) if (r.key == key) return true;
  return false;
}

// Builds one SF pier by its PIERS key (piers.ts:168); false when the key is not a pier preset.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "pier15") { pier15(out, fit); return true; }
  for (const auto& r : presetRows()) if (r.key == key) { pier(out, fit, r.spec); return true; }
  return false;
}

}  // namespace sf_piers_ts
}  // namespace geo
