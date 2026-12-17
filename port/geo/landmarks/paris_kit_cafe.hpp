// landmarks/paris/kit/cafe.ts — the cafe-front kit: shopfront, awnings, terrace, Art Deco extras. Line-by-line; `// cafe.ts:N`.
// CafeStyle's Partial<> overrides become a copy of CAFE_DEFAULT() with fields set.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "jsnum.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace cafe_ts {

constexpr double FIXED_ = 0;  // cafe.ts:14

// cafe.ts:18 CafeStyle
struct CafeStyle {
  Rgb wood, glass;
  double height, base, mullion;
  Rgb fascia;
  std::string fasciaText;
  Rgb gold;
  double fasciaLetter;
  std::vector<Rgb> awning;
  std::string awningText;
  Rgb awningLetter;
  double awningDepth, awningDrop, awningBay, valance;
  double terraceDepth, tableStep;
  int rows;
  Rgb chairs, tableTop;
  bool screen;
  std::string signText;
  double signLetter;
  Rgb signBoard, signGold;
  double signHeight, signRise;
  double pierStep, pierWidth;
};

// cafe.ts:57
inline CafeStyle CAFE_DEFAULT() {
  return CafeStyle{hex("#2f4a36"), hex("#2a3236"), 4.4, 0.85, 1.5,
                   hex("#2f4a36"), "", hex("#d8b24a"), 0.5,
                   {hex("#7a1d1d")}, "", hex("#efe6cf"), 1.9, 0.7, 3.2, 0.4,
                   3.6, 1.25, 2, hex("#b0763a"), hex("#d9d2c0"), true,
                   "", 1.1, hex("#1c2a24"), hex("#e0b94e"), 1.8, 0.0,
                   0, 0.35};
}

// cafe.ts:93 where (t along the face, y up, d out from the wall) is in the block's frame
inline V3 at(Face f, double plane, double t, double y, double d) { return palaces::at(f, plane, t, y, d); }
inline V3 NORMAL(Face f) { return palaces::NORMAL(f); }
// cafe.ts:99
inline double OUT(Face f) { return (f == Face::mz || f == Face::mx) ? -1 : 1; }

// cafe.ts:103 a box in face terms: centre (t, y, d), half sizes along the face, up, out
inline void bx(MeshBuilder& o, Face f, double plane, double t, double y, double d, double ht, double hy, double hd, const Rgb& c) {
  const V3 p = at(f, plane, t, y, d);
  const bool zAxis = f == Face::mz || f == Face::pz;
  box(o, p[0], p[1], p[2], zAxis ? ht : hd, hy, zAxis ? hd : ht, c, FIXED_);
}

// cafe.ts:109 a flat rectangle on the face, `d` out, facing out
inline void rect(MeshBuilder& o, Face f, double plane, double t0, double t1, double y0, double y1, double d, const Rgb& c) {
  o.quad({{at(f, plane, t0, y0, d), at(f, plane, t1, y0, d), at(f, plane, t1, y1, d), at(f, plane, t0, y1, d)}}, NORMAL(f), UVQ, c, FIXED_);
}

// cafe.ts:114 The painted wooden shopfront and its fascia.
inline void shopfront(MeshBuilder& o, Face f, double plane, double t0, double t1, const CafeStyle& s) {
  const double top = s.height;
  const double fasciaH = jsMax(0.7, s.fasciaLetter * 1.5);
  const double gTop = top - fasciaH;
  bx(o, f, plane, (t0 + t1) / 2, s.base / 2, 0.08, (t1 - t0) / 2, s.base / 2, 0.08, s.wood);
  rect(o, f, plane, t0, t1, s.base, gTop, 0.05, s.glass);
  const int n = (int)jsMax(1, jsRound((t1 - t0) / s.mullion));
  for (int i = 0; i <= n; i++) {
    const double t = t0 + ((t1 - t0) * i) / n;
    bx(o, f, plane, t, (s.base + gTop) / 2, 0.1, 0.06, (gTop - s.base) / 2, 0.06, s.wood);
  }
  bx(o, f, plane, (t0 + t1) / 2, s.base + 0.03, 0.1, (t1 - t0) / 2, 0.04, 0.07, s.wood);
  bx(o, f, plane, (t0 + t1) / 2, gTop, 0.1, (t1 - t0) / 2, 0.04, 0.07, s.wood);
  bx(o, f, plane, (t0 + t1) / 2, (gTop + top) / 2, 0.1, (t1 - t0) / 2, fasciaH / 2, 0.06, s.fascia);
  if (!s.fasciaText.empty()) {
    palaces::LetterOpts o2{s.fasciaLetter, s.gold};
    o2.wide = 0.62;
    o2.th = s.fasciaLetter / 7;
    o2.d = 0.2;
    const double need = palaces::lettersWidth(s.fasciaText, o2);
    const double avail = t1 - t0 - 0.6;
    const double k = need > avail ? avail / need : 1;
    palaces::LetterOpts o3 = o2;
    o3.h = s.fasciaLetter * k;
    o3.th = (s.fasciaLetter / 7) * k;
    palaces::lettersOn(o, f, plane, (t0 + t1) / 2, gTop + (fasciaH - s.fasciaLetter * k) / 2, s.fasciaText, o3);
  }
}

// cafe.ts:139 The sloped awnings along the front, a bay each, with the valance lettered on the middle ones.
inline void awnings(MeshBuilder& o, Face f, double plane, double t0, double t1, const CafeStyle& s) {
  const int n = (int)jsMax(1, jsRound((t1 - t0) / s.awningBay));
  const double w = (t1 - t0) / n;
  const double yTop = s.height + 0.15;
  const double yLow = yTop - s.awningDrop;
  const double dep = s.awningDepth;
  const double sgn = OUT(f);
  for (int i = 0; i < n; i++) {
    const Rgb c = s.awning[i % s.awning.size()];
    const double a = t0 + i * w + 0.03;
    const double b = t0 + (i + 1) * w - 0.03;
    // cafe.ts:151 the slope, up toward the wall
    o.quad({{at(f, plane, a, yTop, 0.1), at(f, plane, b, yTop, 0.1), at(f, plane, b, yLow, dep), at(f, plane, a, yLow, dep)}},
           V3{NORMAL(f)[0] * 0.5, 0.85, NORMAL(f)[2] * 0.5}, UVQ, c, FIXED_);
    // cafe.ts:154 the valance hanging from the front edge
    o.quad({{at(f, plane, a, yLow - s.valance, dep), at(f, plane, b, yLow - s.valance, dep), at(f, plane, b, yLow, dep), at(f, plane, a, yLow, dep)}},
           NORMAL(f), UVQ, shade(c, 0.9), FIXED_);
    // cafe.ts:157 the end cheek, so it reads as a shape from the side
    for (const double t : {a, b}) {
      o.quad({{at(f, plane, t, yTop, 0.1), at(f, plane, t, yLow, dep), at(f, plane, t, yLow - s.valance, dep), at(f, plane, t, yLow - s.valance, 0.1)}},
             (f == Face::mz || f == Face::pz) ? V3{1, 0, 0} : V3{0, 0, 1}, UVQ, shade(c, 0.75), FIXED_);
    }
    if (!s.awningText.empty()) {
      const double ch = jsMin(s.valance * 0.7, 0.28);
      const std::string& word = s.awningText;
      palaces::LetterOpts lo{ch, s.awningLetter};
      lo.wide = 0.62;
      lo.th = ch / 7;
      lo.d = 0.02;
      if (palaces::lettersWidth(word, lo) < w - 0.3) {
        palaces::lettersOn(o, f, plane + sgn * dep, (a + b) / 2, yLow - s.valance + (s.valance - ch) / 2, word, lo);
      }
    }
  }
}

// cafe.ts:176 Tables and chairs on the pavement, `rows` deep, and the glass windscreen at its open end.
inline void terrace(MeshBuilder& o, Face f, double plane, double t0, double t1, const CafeStyle& s) {
  const int n = (int)jsMax(1, std::floor((t1 - t0) / s.tableStep));
  const double step = (t1 - t0) / n;
  const double rowStep = (s.terraceDepth - 0.5) / jsMax(1, s.rows);
  const Rgb iron = hex("#2a2a2c");
  for (int r = 0; r < s.rows; r++) {
    const double d = 0.9 + r * rowStep + rowStep * 0.2;
    for (int i = 0; i < n; i++) {
      const double t = t0 + step * (i + 0.5);
      bx(o, f, plane, t, 0.37, d, 0.03, 0.37, 0.03, iron);
      bx(o, f, plane, t, 0.74, d, 0.32, 0.025, 0.32, s.tableTop);
      // cafe.ts:187 two chairs a side, on the wall side, backs to the wall, facing the street
      for (const double k : {-1.0, 1.0}) {
        const double ct = t + k * 0.38;
        const double cd = d - 0.52;
        bx(o, f, plane, ct, 0.22, cd, 0.18, 0.22, 0.18, shade(s.chairs, 0.7));
        bx(o, f, plane, ct, 0.46, cd, 0.2, 0.025, 0.2, s.chairs);
        bx(o, f, plane, ct, 0.72, cd - 0.19, 0.19, 0.24, 0.02, s.chairs);
      }
    }
  }
  if (s.screen) {
    const double d = s.terraceDepth;
    const Rgb glass = {0.55, 0.68, 0.72};
    rect(o, f, plane, t0, t1, 0.35, 1.5, d, glass);
    bx(o, f, plane, (t0 + t1) / 2, 1.5, d, (t1 - t0) / 2, 0.03, 0.03, s.wood);
    bx(o, f, plane, (t0 + t1) / 2, 0.32, d, (t1 - t0) / 2, 0.03, 0.04, s.wood);
  }
}

// cafe.ts:204 Art Deco extras: a tall lettered sign board above the awnings' line, and slim piers between glazing bays.
inline void deco(MeshBuilder& o, Face f, double plane, double t0, double t1, const CafeStyle& s) {
  const double mid = (t0 + t1) / 2;
  if (s.pierStep > 0) {
    const int n = (int)jsMax(1, jsRound((t1 - t0) / s.pierStep));
    const double gTop = s.height - jsMax(0.7, s.fasciaLetter * 1.5);
    for (int i = 0; i <= n; i++) {
      const double t = t0 + ((t1 - t0) * i) / n;
      bx(o, f, plane, t, (s.base + gTop) / 2, 0.14, s.pierWidth / 2, (gTop - s.base) / 2, 0.1, shade(s.wood, 1.1));
    }
  }
  if (!s.signText.empty()) {
    const double y0 = s.height + s.signRise;
    bx(o, f, plane, mid, y0 + s.signHeight / 2, 0.12, (t1 - t0) / 2, s.signHeight / 2, 0.1, s.signBoard);
    palaces::LetterOpts lo{s.signLetter, s.signGold};
    lo.wide = 0.7;
    lo.th = s.signLetter / 6;
    lo.d = 0.24;
    const double need = palaces::lettersWidth(s.signText, lo);
    const double k = jsMin(1, (t1 - t0 - 1) / need);
    palaces::LetterOpts l2 = lo;
    l2.h = s.signLetter * k;
    l2.th = (s.signLetter / 6) * k;
    palaces::lettersOn(o, f, plane, mid, y0 + (s.signHeight - s.signLetter * k) / 2, s.signText, l2);
  }
}

}  // namespace cafe_ts

// cafe.ts:218 The whole cafe front on one face.
inline void cafeFront(MeshBuilder& o, Face f, double plane, double t0, double t1, const cafe_ts::CafeStyle& s) {
  cafe_ts::shopfront(o, f, plane, t0, t1, s);
  cafe_ts::deco(o, f, plane, t0, t1, s);
  cafe_ts::awnings(o, f, plane, t0, t1, s);
  cafe_ts::terrace(o, f, plane, t0 + 0.2, t1 - 0.2, s);
}

}  // namespace geo
