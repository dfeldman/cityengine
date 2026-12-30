// landmarks/sf/painted-ladies.ts — THE PAINTED LADIES, 710–722 Steiner Street: the shared lady() builder (one narrow Queen Anne
// house: body, steep gable, bay, door and stoop, fish-scale shingles, porch hood) and its seven presets. Line-by-line; `// painted-ladies.ts:N` tags.
// Colours are the TS hex() + lift() values, computed with the same double arithmetic. Fit frame: x across the lot, +z the street front.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace sf_painted_ladies_ts {  // file-local TS names (painted-ladies.ts), apart from the shared models.hpp helpers
constexpr Rgb WHITE{0.93, 0.92, 0.88};   // painted-ladies.ts:15
constexpr Rgb GLASS{0.16, 0.19, 0.22};   // painted-ladies.ts:16
constexpr Rgb ROOF{0.3, 0.3, 0.31};      // painted-ladies.ts:17

// painted-ladies.ts:19 hex(h): '#rrggbb' to a colour in 0..1
inline Rgb hexRgb(int r, int g, int b) { return Rgb{r / 255.0, g / 255.0, b / 255.0}; }
// painted-ladies.ts:21 lift(c, k = 1.5): pull a colour away from grey
inline Rgb lift(const Rgb& c, double k = 1.5) {
  const double m = (c[0] + c[1] + c[2]) / 3;
  Rgb o{};
  for (int i = 0; i < 3; i++) o[i] = jsMax(0, jsMin(1, m + (c[i] - m) * k));
  return o;
}

// painted-ladies.ts:23 lady(body, accent, bayLeft)(out, fit)
inline void lady(MeshBuilder& out, const Fit& fit, const Rgb& body, const Rgb& accent, bool bayLeft) {
  const double clap = surfaceTag("clapboard");  // :25
  const double hx = jsMin(fit.hx, 4.2), hz = fit.hz;  // :26
  const double E = 9;   // :27 the eaves, over a raised basement
  const double G = 4.6; // :28 the gable's rise
  const double f = hz;  // :29 the front face
  // :30 the body, and the raised basement in the accent
  box(out, 0, E / 2, 0, hx, E / 2, hz, body, clap);  // :31
  box(out, 0, 0.9, f - 0.02, hx + 0.03, 0.9, 0.05, accent, 0);  // :32
  // :33 the roof: a gable running back from the front, its triangular end over the street
  const std::array<V2, 4> uv{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};  // :34
  for (double s : {-1.0, 1.0}) {  // :35
    const std::array<V3, 4> q = s > 0
      ? std::array<V3, 4>{{{0, E + G, -hz}, {0, E + G, f + 0.3}, {hx + 0.3, E, f + 0.3}, {hx + 0.3, E, -hz}}}
      : std::array<V3, 4>{{{-hx - 0.3, E, -hz}, {-hx - 0.3, E, f + 0.3}, {0, E + G, f + 0.3}, {0, E + G, -hz}}};
    out.quad(q, V3{s * G, hx, 0}, uv, ROOF, 0);
  }
  // :38 the gable end: the triangle in the body colour, framed in white, a small window in it
  out.quad({{{-hx, E, f + 0.25}, {hx, E, f + 0.25}, {0, E + G - 0.1, f + 0.25}, {0, E + G - 0.1, f + 0.25}}}, V3{0, 0, 1}, uv, body, clap);  // :39
  box(out, 0, E + 0.12, f + 0.3, hx + 0.35, 0.14, 0.12, WHITE, 0);  // :40
  for (double s : {-1.0, 1.0}) {  // :41
    const double a = jsAtan2(G, hx);  // :42
    const double L = jsHypot({hx, G}) / 2;  // :43
    // :44 the bargeboards, as short steps up the rake (a box cannot lean)
    for (int k = 0; k < 6; k++) {  // :45
      const double t = (k + 0.5) / 6;
      box(out, s * hx * (1 - t), E + G * t, f + 0.32, L / 6 * jsCos(a) + 0.08, 0.12, 0.08, WHITE, 0);
    }
  }
  box(out, 0, E + G * 0.42, f + 0.3, 0.55, 0.6, 0.06, GLASS, 0);  // :50
  box(out, 0, E + G * 0.42, f + 0.33, 0.7, 0.75, 0.03, accent, 0);  // :51
  // :52 the bay: two storeys, proud of the front on one side, a window in each face and the cornice over it
  const double bx = (bayLeft ? -1 : 1) * hx * 0.45;  // :53
  const double bw = hx * 0.48;  // :54
  box(out, bx, 5.05, f + 0.55, bw, 3.25, 0.55, body, clap);  // :55
  for (double y : {3.4, 6.6}) {  // :56
    box(out, bx, y, f + 1.12, bw * 0.62, 1.05, 0.04, GLASS, 0);
    box(out, bx, y + 1.2, f + 1.13, bw * 0.75, 0.12, 0.05, WHITE, 0);
    box(out, bx, y - 1.18, f + 1.13, bw * 0.75, 0.08, 0.05, WHITE, 0);
  }
  box(out, bx, 8.4, f + 0.65, bw + 0.15, 0.2, 0.68, accent, 0);  // :61
  box(out, bx, 8.65, f + 0.7, bw + 0.25, 0.08, 0.75, WHITE, 0);  // :62
  // :63 the other side: the door at the top of the stoop, a tall window over it
  const double dx = -bx * 1.05;  // :64
  box(out, dx, 2.9, f + 0.04, 0.6, 1.1, 0.04, accent, 0);  // :65
  box(out, dx, 4.15, f + 0.06, 0.75, 0.12, 0.06, WHITE, 0);  // :66
  box(out, dx, 6.6, f + 0.04, 0.55, 1.0, 0.04, GLASS, 0);  // :67
  box(out, dx, 7.75, f + 0.06, 0.7, 0.12, 0.06, WHITE, 0);  // :68
  for (int k = 0; k < 8; k++) box(out, dx, 0.11 + k * 0.22, f + 0.3 + (8 - k) * 0.28, 0.75, 0.11 + k * 0.22, 0.14, WHITE, 0);  // :69
  // :70 corner boards
  for (double s : {-1.0, 1.0}) box(out, s * (hx - 0.06), E / 2, f + 0.02, 0.1, E / 2, 0.06, WHITE, 0);  // :71
  // :72-77 MORE ELABORATE (owner, 2026-10-06): fish-scale shingles, sunburst, spindlework, brackets, colonnettes, porch hood, garage
  // :78 the gable's fish-scale shingles, in courses of scallops between bands
  for (int r = 0; r < 5; r++) {
    const double y = E + 0.5 + r * 0.55;  // :79
    const double w = hx * (1 - (y - E) / G) - 0.2;  // :80
    if (w < 0.4) break;  // :81
    const int n = (int)jsMax(2, jsRound((2 * w) / 0.32));  // :82
    for (int k = 0; k < n; k++) {  // :83
      const double x = -w + ((k + 0.5) / n) * 2 * w;  // :84
      box(out, x, y, f + 0.27, 0.13, 0.13, 0.02, (r % 2) ? accent : body, 0);  // :85
    }
    box(out, 0, y - 0.28, f + 0.28, w, 0.03, 0.02, WHITE, 0);  // :88
  }
  for (int k = 0; k < 5; k++) box(out, 0, E + G - 0.9, f + 0.29, 0.03, 0.55, 0.02, WHITE, 0);  // :89 the sunburst panel's rays
  box(out, 0, E + G + 0.25, f + 0.25, 0.05, 0.35, 0.05, WHITE, 0);  // :90 the finial's stem
  box(out, 0, E + G + 0.62, f + 0.25, 0.09, 0.09, 0.09, accent, 0);  // :91 the finial
  // :92 the spindlework frieze under the eaves, and the brackets
  for (double x = -hx + 0.2; x <= hx - 0.19; x += 0.18) box(out, x, E - 0.35, f + 0.18, 0.025, 0.18, 0.025, WHITE, 0);  // :93
  box(out, 0, E - 0.12, f + 0.2, hx, 0.05, 0.06, accent, 0);  // :94
  for (double s : {-1.0, 1.0}) for (double d : {0.0, 0.3}) box(out, s * (hx - 0.25 - d), E - 0.3, f + 0.25, 0.06, 0.28, 0.2, WHITE, 0);  // :95
  // :96 colonnettes at the bay's front corners, and its panels picked out
  for (double s : {-1.0, 1.0}) box(out, bx + s * bw, 5.05, f + 1.1, 0.07, 3.25, 0.07, WHITE, 0);  // :97
  for (double y : {2.05, 5.25}) box(out, bx, y, f + 1.13, bw * 0.7, 0.18, 0.03, accent, 0);  // :98
  // :99 the porch hood: an arch on two colonnettes over the door, a pediment over it
  for (double s : {-1.0, 1.0}) box(out, dx + s * 0.78, 3.0, f + 0.55, 0.06, 1.2, 0.06, WHITE, 0);  // :100
  for (int k = 0; k < 5; k++) {  // :101
    const double t = (k + 0.5) / 5;
    box(out, dx + 0.78 * (1 - std::sqrt(1 - t * t)) * (k % 2 ? 1 : -1) * 0, 4.2 + t * 0.4, f + 0.55, 0.78 * std::sqrt(1 - t * t) + 0.04, 0.05, 0.08, WHITE, 0);
  }
  box(out, dx, 4.75, f + 0.55, 0.95, 0.08, 0.6, accent, 0);  // :102
  // :103 the garage under the bay
  box(out, bx, 0.95, f + 0.04, bw * 0.85, 0.9, 0.04, Rgb{0.32, 0.3, 0.3}, 0);  // :104
  box(out, bx, 1.92, f + 0.06, bw * 0.95, 0.08, 0.06, WHITE, 0);  // :105
}

// painted-ladies.ts:109 PAINTED_LADIES: the seven houses, body colour from OSM building:colour (lifted), accent and bay side
struct LadyPreset { std::string key; Rgb body; Rgb accent; bool bayLeft; };
inline const std::vector<LadyPreset>& presetRows() {
  static const std::vector<LadyPreset> R = {
    {"paintedLady710", lift(hexRgb(0xc9, 0xb0, 0x85)), Rgb{0.42, 0.16, 0.18}, true},    // :110
    {"paintedLady712", lift(hexRgb(0xca, 0xd8, 0xd5), 2.2), Rgb{0.16, 0.36, 0.42}, false},  // :111
    {"paintedLady714", lift(hexRgb(0xda, 0xdb, 0xde), 2.2), Rgb{0.5, 0.26, 0.4}, true},  // :112
    {"paintedLady716", lift(hexRgb(0xe4, 0xc7, 0x8b)), Rgb{0.2, 0.4, 0.32}, false},      // :113
    {"paintedLady718", lift(hexRgb(0xd4, 0xce, 0xb0), 2.0), Rgb{0.56, 0.2, 0.16}, true},  // :114
    {"paintedLady720", lift(hexRgb(0xd5, 0xc0, 0x9d), 1.8), Rgb{0.18, 0.28, 0.5}, false},  // :115
    {"paintedLady722", lift(hexRgb(0x96, 0xa5, 0x5b), 1.2), Rgb{0.46, 0.22, 0.2}, true},  // :116
  };
  return R;
}

inline bool has(const std::string& key) {
  for (const auto& r : presetRows()) if (r.key == key) return true;
  return false;
}

// Builds one painted lady by its PAINTED_LADIES key (painted-ladies.ts:109); false when the key is not a preset.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  for (const auto& r : presetRows()) if (r.key == key) { lady(out, fit, r.body, r.accent, r.bayLeft); return true; }
  return false;
}

}  // namespace sf_painted_ladies_ts
}  // namespace geo
