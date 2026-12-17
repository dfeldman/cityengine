// landmarks/paris/palaces/olympia.ts — L'Olympia music hall, 28 Boulevard des Capucines: the stone front block, the black foyer,
// the white-barred screen with its neon bill, the tipped red canopy with its lettering, the house above under its mansard.
// Line-by-line; `// olympia.ts:N`.
#pragma once
#include <array>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace olympia_ts {

// olympia.ts:5-6 — the design footprint
constexpr double FIXED = 0;
constexpr double HX = 4.5;
constexpr double HZ = 6.2;
// olympia.ts:7-9
const Rgb NEON = hex("#e0261f");
const Rgb SIGN_RED = hex("#b62a2e");
const Rgb WHITE = {0.95, 0.95, 0.93};

// olympia.ts:65-79 — the options a tipped line takes (its colour, letter shape and spacing)
struct TipOpts { Rgb c; double wide, th, gap; };

// olympia.ts:72 — a line of letters on the canopy's tipped face, its feet at height y
inline void tipped(MeshBuilder& out, const std::string& text, double y, double h, double zA, double yA, double zB, double yB, const TipOpts& o) {
  // olympia.ts:73
  MeshBuilder q;
  palaces::LetterOpts lo;
  lo.h = h;
  lo.c = o.c;
  lo.wide = o.wide;
  lo.th = o.th;
  lo.gap = o.gap;
  lo.tag = EMIT;
  lo.d = 0;
  palaces::lettersOn(q, palaces::F::mz, 0, 0, 0, text, lo);
  // olympia.ts:74-78
  const double slope = (zB - zA) / (yB - yA);
  for (size_t i = 0; i < q.positions.size(); i += 3) {
    const double yy = y + q.positions[i + 1];
    out.positions.push_back(q.positions[i]);
    out.positions.push_back(yy);
    out.positions.push_back(zA + (yy - yA) * slope - 0.03);
    out.normals.push_back(q.normals[i]);
    out.normals.push_back(0.27);
    out.normals.push_back(q.normals[i + 2]);
  }
  // olympia.ts:79
  const size_t base = out.vertexCount() - q.vertexCount();
  for (const double u : q.uvs) out.uvs.push_back(u);
  for (const double c : q.colors) out.colors.push_back(c);
  for (const uint32_t i : q.indices) out.indices.push_back((uint32_t)(base + i));
}

// olympia.ts:30 draw
inline void draw(MeshBuilder& out) {
  // olympia.ts:31
  const palaces::Pal p = palaces::palette("#e0d6c0", "#50575c");
  // olympia.ts:32
  const double z = -6.2;
  block(out, -HX, HX, z, HZ, 0, 20, p.stone);
  // olympia.ts:34-39 the foyer: black between stone piers, the warm light of the lobby behind it
  palaces::rectOn(out, palaces::F::mz, z, -3.7, 3.7, 0, 4.3, p.dark, 0.06);
  palaces::litOn(out, palaces::F::mz, z, -3.1, 3.1, 2.8, 3.5, hex("#c98f4e"), 0.09);
  palaces::rectOn(out, palaces::F::mz, z, -3.1, 3.1, 0, 2.3, hex("#3d3029"), 0.08);
  for (const double x : {-1.6, 0.0, 1.6}) palaces::rectOn(out, palaces::F::mz, z, x - 0.04, x + 0.04, 0, 2.3, p.dark, 0.1);
  block(out, -3.9, 3.9, z - 0.25, z, 4.3, 5.0, hex("#1d1c1e"));
  palaces::lettersOn(out, palaces::F::mz, z - 0.25, 0, 4.47, "WWW.OLYMPIAHALL.COM", palaces::LetterOpts{0.3, NEON, 0.56, 0.05, 0.05, EMIT, 0.02});
  // olympia.ts:41-54 the screen: the pale wall, the white bars standing off it, the bill in red neon on them
  const double y0 = 5.0;
  const double y1 = 12.4;
  palaces::rectOn(out, palaces::F::mz, z, -3.8, 3.8, y0, y1, hex("#d6d1c6"), 0.04);
  for (double y = y0 + 0.2; y < y1; y += 0.52) strut(out, V3{-4, y, z - 0.45}, V3{4, y, z - 0.45}, 0.06, 0.07, WHITE, FIXED, false);
  for (const double s : {-1.0, 1.0}) {
    for (int k = 0; k < 4; k++) {
      const double x = s * (3.05 + k * 0.28);
      block(out, x - 0.06, x + 0.06, z - 0.6, z, y0, y1, WHITE);
    }
  }
  const double d = 0.55;
  palaces::lettersOn(out, palaces::F::mz, z, 0, 11.3, "MUSIC - HALL", palaces::LetterOpts{0.62, NEON, 0.56, 0.1, 0.09, EMIT, d});
  palaces::lettersOn(out, palaces::F::mz, z, 0, 10.4, "CE SOIR A 20 H 30", palaces::LetterOpts{0.36, NEON, 0.56, 0.06, 0.05, EMIT, d});
  palaces::lettersOn(out, palaces::F::mz, z, 0, 7.9, "CONCERT", palaces::LetterOpts{1.45, NEON, 0.5, 0.19, 0.12, EMIT, d});
  palaces::lettersOn(out, palaces::F::mz, z, 0, 6.5, "ET AUSSI", palaces::LetterOpts{0.5, NEON, 0.56, 0.08, 0.1, EMIT, d});
  palaces::lettersOn(out, palaces::F::mz, z, 0, 5.5, "COMPLET", palaces::LetterOpts{0.62, NEON, 0.56, 0.1, 0.1, EMIT, d});
  // olympia.ts:56-69 the canopy: the ribbed soffit rising from the head of the screen to the red box's lower edge
  const double yS = 12.4;
  const double zS = z - 0.1;
  const double yF = 13.7;
  const double zF = z - 2.7;
  const double W = 5.1;
  const Rgb soff = hex("#d8d0be");
  const double nS = jsHypot({yF - yS, zS - zF});
  out.quad({V3{-W, yS, zS}, V3{W, yS, zS}, V3{W, yF, zF}, V3{-W, yF, zF}}, V3{0, -(zS - zF) / nS, -(yF - yS) / nS},
           {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, soff, EMIT);
  for (double x = -W + 0.25; x < W; x += 0.5) strut(out, V3{x, yS - 0.03, zS}, V3{x, yF - 0.03, zF}, 0.08, 0.05, shade(soff, 0.55), FIXED, false);
  // olympia.ts:70-88 the box, leaning back a little as it rises
  const double yT = 15.5;
  const double zT = zF + 0.5;
  const double n = jsHypot({yT - yF, zT - zF});
  const std::array<V3, 4> front = {{V3{-W, yF, zF}, V3{W, yF, zF}, V3{W, yT, zT}, V3{-W, yT, zT}}};
  out.quad(front, V3{0, (zT - zF) / n, -(yT - yF) / n}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, SIGN_RED, FIXED);
  // its top, back to the house, and its ends
  out.quad({V3{-W, yT, zT}, V3{W, yT, zT}, V3{W, yT - 0.8, z}, V3{-W, yT - 0.8, z}}, V3{0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, shade(SIGN_RED, 0.8), FIXED);
  for (const double s : {-1.0, 1.0}) {
    out.quad({V3{s * W, yS, zS}, V3{s * W, yF, zF}, V3{s * W, yT, zT}, V3{s * W, yT - 0.8, z}}, V3{s, 0, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}},
             shade(SIGN_RED, 0.72), FIXED);
  }
  // the letters on the tipped face: drawn on a plane lifted to its slope
  tipped(out, "OLYMPIA", 14.25, 1.0, zF, yF, zT, yT, TipOpts{WHITE, 0.92, 0.24, 0.16});
  tipped(out, "BRUNO COQUATRIX", 13.86, 0.26, zF, yF, zT, yT, TipOpts{WHITE, 0.72, 0.06, 0.09});
  // olympia.ts:90-98 the house above: two storeys and the attic of stone, three bays, the slates
  for (const double x : {-2.7, 0.0, 2.7}) {
    const double y = 16.2;
    const double h = 1.7;
    palaces::rectOn(out, palaces::F::mz, z, x - 0.72, x + 0.72, y - 0.14, y + h + 0.14, p.trim, 0.05);
    palaces::rectOn(out, palaces::F::mz, z, x - 0.55, x + 0.55, y, y + h, p.glass, 0.08);
    palaces::rectOn(out, palaces::F::mz, z, x - 0.72, x + 0.72, y + 0.45, y + 0.52, p.dark, 0.14);
  }
  block(out, -HX - 0.05, HX + 0.05, z - 0.3, z + 0.3, 19.3, 20, p.trim);
  palaces::mansard(out, -HX, HX, z, HZ, 20, 2.6, 0.8, p.slate, 1.2);
}

}  // namespace olympia_ts

// olympia.ts:21 olympia
inline void olympia(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, olympia_ts::HX, olympia_ts::HZ, [](MeshBuilder& q) { olympia_ts::draw(q); });
}

}  // namespace geo
