// landmarks/paris/palaces/louxor.ts — louxor (le Louxor, the neo-Egyptian cinema on the Barbes crossing).
// Line-by-line; `// louxor.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace louxor_ts {

// louxor.ts:8-24
constexpr double FIXED_ = 0;
constexpr double HX = 15.6;
constexpr double HZ = 18.8;
inline const Rgb WHITE = hex("#e6e4da");
inline const Rgb OCHRE = hex("#c29a58");
inline const Rgb BROWN = hex("#7e5a36");
inline const Rgb BLUE = hex("#3f6aa6");
inline const Rgb TEAL = hex("#4c8c95");
inline const Rgb MOSAIC = hex("#6f6a93");
inline const Rgb GOLD = hex("#b8933f");
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// louxor.ts:26-37
inline const P2 A{2, -18.8};
inline const P2 B{7.1, -18.8};
inline const P2 C{15.6, -5.5};
inline const P2 D{-15.6, 8.2};
inline Ring TAIL() { return palaces::pts({6.5, 0.3, 3.4, 5.8, 4.9, 8.1, 0.8, 14.5, 3.9, 16.5, 0.3, 18.8}); }
// louxor.ts:30 Way 63198697: the corner cut A-B on the crossing, the Boulevard de Magenta wall B-C, the Boulevard de la Chapelle wall D-A.
inline Ring PLAN() { Ring r{A, B, C}; for (const P2& q : TAIL()) r.push_back(q); r.push_back(D); return r; }
// louxor.ts:32-35 The upper storeys stand back from the corner on a chord across the wedge.
inline const P2 YL{-2.1, -12.5};
inline const P2 YR{11.1, -12.5};
inline Ring UPPER() { Ring r{YL, YR, C}; for (const P2& q : TAIL()) r.push_back(q); r.push_back(D); return r; }

// louxor.ts:37
inline P2 along(const P2& a, const P2& b, double t) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  return {a.x + ((b.x - a.x) / L) * t, a.z + ((b.z - a.z) / L) * t};
}
// louxor.ts:41-42 The ends of the dressed fronts: 7.5 m back along each boulevard from the corner.
inline const P2 LEFT = along(A, D, 7.5);
inline const P2 RIGHT = along(B, C, 7.5);

// louxor.ts:64 The wall a->b's rectangles, u along it, `d` proud.
struct WallQ {
  MeshBuilder* out;
  double tx, tz, nx, nz;
  P2 a;
  void operator()(double u0, double u1, double y0, double y1, const Rgb& c, double d = 0.05, double tag = FIXED_) const {
    auto P = [&](double u, double y) -> V3 { return {a.x + tx * u + nx * d, y, a.z + tz * u + nz * d}; };
    out->quad({{P(u0, y0), P(u1, y0), P(u1, y1), P(u0, y1)}}, {nx, 0, nz}, UV, c, tag);
  }
};
inline WallQ wall(MeshBuilder& out, const P2& a, const P2& b) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return WallQ{&out, tx, tz, tz, -tx, a};
}

// louxor.ts:155 The winged scarab across the frieze of the corner: a gold disc, the blue wings spreading from it.
inline void scarab(MeshBuilder& out, double x, double z, double y) {
  const Rgb wing = hex("#2f5da3");
  for (const double s : {-1.0, 1.0}) {
    for (int k = 0; k < 4; k++) {
      const double a = 0.45 + k * 0.72;
      const double b = 0.45 + (k + 1) * 0.72;
      auto up = [](double t) { return 0.42 * (1 - t / 3.4); };
      out.quad({{{x + s * a, y - up(a), z - 0.02}, {x + s * b, y - up(b), z - 0.02}, {x + s * b, y + up(b), z - 0.02}, {x + s * a, y + up(a), z - 0.02}}}, {0, 0, -1}, UV, k % 2 ? wing : hex("#5a8fc4"), FIXED_);
    }
  }
  palaces::discFront(out, x, y, z - 0.05, 0.48, OCHRE, FIXED_, 12);
  palaces::discFront(out, x, y, z - 0.07, 0.3, hex("#8c5a2c"), FIXED_, 10);
}

// louxor.ts:169 The crown: the chord across the wedge, its head a hollow curve, its band of lotus, two portholes, the lip.
inline void crown(MeshBuilder& out) {
  const double z = YL.z - 0.2;
  const double x0 = YL.x;
  const double x1 = YR.x;
  const double cx = (x0 + x1) / 2;
  auto top = [&](double x) { return 17.4 + std::pow((x - cx) / ((x1 - x0) / 2), 2) * 1.6; };
  const int m = 12;
  for (int i = 0; i < m; i++) {
    const double a = x0 + ((x1 - x0) * i) / m;
    const double b = x0 + ((x1 - x0) * (i + 1)) / m;
    out.quad({{{a, 13, z}, {b, 13, z}, {b, top(b), z}, {a, top(a), z}}}, {0, 0, -1}, UV, WHITE, FIXED_);
    out.quad({{{a, 15.1, z - 0.05}, {b, 15.1, z - 0.05}, {b, top(b) - 0.35, z - 0.05}, {a, top(a) - 0.35, z - 0.05}}}, {0, 0, -1}, UV, OCHRE, FIXED_);
    const Rgb c = i % 2 ? BROWN : BLUE;
    const double xm = (a + b) / 2;
    out.quad({{{xm - 0.22, 15.25, z - 0.08}, {xm + 0.22, 15.25, z - 0.08}, {xm + 0.1, top(xm) - 0.5, z - 0.08}, {xm - 0.1, top(xm) - 0.5, z - 0.08}}}, {0, 0, -1}, UV, c, FIXED_);
    out.quad({{{a, top(a) + 0.2, z - 0.2}, {b, top(b) + 0.2, z - 0.2}, {b, top(b) - 0.2, z - 0.2}, {a, top(a) - 0.2, z - 0.2}}}, {0, 0, -1}, UV, shade(WHITE, 1.04), FIXED_);
    out.quad({{{a, top(a) + 0.2, z - 0.2}, {b, top(b) + 0.2, z - 0.2}, {b, top(b) + 0.2, z + 6}, {a, top(a) + 0.2, z + 6}}}, {0, 1, 0}, UV, shade(WHITE, 0.96), FIXED_);
    out.quad({{{a, 16.7, z + 6}, {b, 16.7, z + 6}, {b, top(b) + 0.2, z + 6}, {a, top(a) + 0.2, z + 6}}}, {0, 0, 1}, UV, shade(WHITE, 0.9), FIXED_);
  }
  for (const double s : {-1.0, 1.0}) {
    const double x = cx + s * 4.5;
    palaces::discFront(out, x, 16.1, z - 0.1, 0.92, OCHRE, FIXED_, 14);
    palaces::discFront(out, x, 16.1, z - 0.12, 0.76, BLUE, FIXED_, 14);
    palaces::discFront(out, x, 16.1, z - 0.14, 0.58, hex("#c9c8bd"), FIXED_, 12);
  }
  palaces::litOn(out, Face::mz, z, x0, x1, 14.8, 15.05, BROWN, 0.1);
}

// louxor.ts:66 draw
inline void draw(MeshBuilder& out) {
  const palaces::Pal p = palaces::palette("#e6e4da", "#6b7074");
  palaces::ExtrudeOpts e1;
  e1.eaves = 13;
  e1.bay = 9;
  e1.rise = 0.4;
  e1.inset = 0.3;
  e1.dormers = false;
  palaces::extrude(out, std::vector<Ring>{PLAN()}, p, e1);
  palaces::ExtrudeOpts e2;
  e2.eaves = 16.8;
  e2.bay = 3.4;
  e2.win = 1.2;
  e2.storeys = {{13.6, 1.7, false, 0.3}};
  e2.rise = 0.4;
  e2.inset = 0.3;
  e2.dormers = false;
  palaces::extrude(out, std::vector<Ring>{UPPER()}, p, e2);
  // louxor.ts:70-130 the three faces of the corner, the same storeys on each
  struct FaceSpec { P2 a, b; int which; };
  const std::array<FaceSpec, 3> faces = {{{A, B, 1}, {LEFT, A, 0}, {B, RIGHT, 2}}};
  for (const FaceSpec& fs : faces) {
    const P2 a = fs.a, b = fs.b;
    const int which = fs.which;
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const WallQ Q = wall(out, a, b);
    const double mid = L / 2;
    const double hw = which == 1 ? 2.05 : 2.6;
    const double cu = which == 1 ? mid : which == 0 ? L - 3.3 : 3.3;
    Q(cu - hw, cu + hw, 0, 3.75, hex("#3a2c1f"), 0.04);
    Q(cu - hw + 0.2, cu + hw - 0.2, 1.9, 3.6, GOLD, 0.06, EMIT);
    Q(cu - hw + 0.2, cu + hw - 0.2, 0, 1.9, hex("#2b2320"), 0.06);
    for (const double t : {-0.8, 0.8}) Q(cu + t - 0.03, cu + t + 0.03, 0, 1.9, GOLD, 0.08);
    if (which == 1) {
      Q(0, cu - hw, 0, 1.5, MOSAIC, 0.06);
      Q(cu + hw, L, 0, 1.5, MOSAIC, 0.06);
    } else {
      const double a0 = which == 0 ? 0 : cu + hw;
      const double a1 = which == 0 ? cu - hw : L;
      Q(a0, a1, 0, 1.5, MOSAIC, 0.06);
      const double b0 = which == 0 ? cu + hw : 0;
      const double b1 = which == 0 ? L : cu - hw;
      Q(b0, b1, 0, 1.5, MOSAIC, 0.06);
    }
    palaces::lettersAlong(out, a, b, cu, 3.95, "LOUXOR", palaces::LetterOpts{0.5, GOLD, 0.72, 0.075, 0.14, std::nullopt, 0.05});
    const int n = which == 1 ? 3 : 2;
    const double W = which == 1 ? 4.7 : 5.2;
    const double u0 = which == 1 ? mid - W / 2 : cu - W / 2;
    const double bay = W / n;
    for (int i = 0; i < n; i++) {
      const double x = u0 + bay * (i + 0.5);
      Q(x - bay * 0.38, x + bay * 0.38, 6.1, 9.5, p.glass, 0.05);
      Q(x - 0.02, x + 0.02, 6.1, 9.5, WHITE, 0.08);
      Q(x - bay * 0.38, x + bay * 0.38, 7.7, 7.76, WHITE, 0.08);
    }
    for (int i = 0; i <= n; i++) {
      const double x = u0 + bay * i;
      Q(x - 0.17, x + 0.17, 5.5, 9.8, WHITE, 0.14);
      Q(x - 0.18, x + 0.18, 6, 6.35, BROWN, 0.16);
      Q(x - 0.18, x + 0.18, 7.3, 7.55, BLUE, 0.16);
      Q(x - 0.26, x + 0.26, 9.45, 9.85, OCHRE, 0.17);
    }
    for (const double x : {0.25, L - 0.25}) {
      Q(x - 0.2, x + 0.2, 5.5, 10, OCHRE, 0.1);
      Q(x - 0.1, x + 0.1, 5.5, 8.6, BROWN, 0.12);
      Q(x - 0.16, x + 0.16, 8.6, 9.5, BLUE, 0.12);
    }
    Q(0, L, 10, 10.25, BROWN, 0.1);
    Q(0, L, 10.25, 12.2, OCHRE, 0.1);
    for (double x = 0.2; x < L; x += 0.42) Q(x - 0.07, x + 0.07, 10.35, 11.3, BROWN, 0.12);
    Q(0, L, 11.35, 11.5, WHITE, 0.12);
    Q(0, L, 11.55, 12.15, BLUE, 0.12);
    Q(0, L, 12.2, 12.4, BROWN, 0.1);
  }
  scarab(out, (A.x + B.x) / 2, A.z - 0.14, 11.6);
  // louxor.ts:133-135 the heavy cornice over the frieze, following the three faces
  const Ring bend{LEFT, A, B, RIGHT};
  const Ring cornice = offsetRing(bend, 0.9);
  palaces::slab(out, cornice, 12.4, 13, shade(WHITE, 1.03), shade(WHITE, 0.7));
  // louxor.ts:137-141 the canopy
  const Ring canopy = offsetRing(bend, 2.2);
  palaces::slab(out, canopy, 4.7, 5, TEAL, hex("#2c3c44"));
  const Ring inset = offsetRing(bend, 1);
  palaces::slab(out, inset, 5, 5.35, shade(TEAL, 0.85), shade(TEAL, 0.7));
  for (int i = 0; i < 3; i++) {
    const P2 a = canopy[i];
    const P2 b = canopy[i + 1];
    const WallQ Q = wall(out, a, b);
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    Q(0, L, 4.55, 4.72, GOLD, 0.02, EMIT);
    Q(0, L, 5.0, 5.14, WHITE, 0.02);
    for (const double t : {0.5, L - 0.5}) {
      Q(t - 0.34, t + 0.34, 4.72, 5.3, GOLD, 0.05, EMIT);
      Q(t - 0.18, t + 0.18, 4.86, 5.16, BLUE, 0.07);
    }
  }
  // louxor.ts:152-163 the crown, the names on the long walls
  crown(out);
  palaces::lettersAlong(out, D, A, 14.6, 8.4, "LOUXOR", palaces::LetterOpts{2.3, hex("#72332b"), 0.66, 0.34, 0.3, std::nullopt, 0.06});
  palaces::lettersAlong(out, B, C, 11.3, 14, "CINEMA", palaces::LetterOpts{1, hex("#33312e"), 0.66, 0.14, 0.14, std::nullopt, 0.06});
  const WallQ Lw = wall(out, D, A);
  const double LwL = jsHypot({A.x - D.x, A.z - D.z});
  Lw(0, LwL - 7.5, 0, 1.5, MOSAIC, 0.05);
  for (const double u : {3.0, 8.0, 13.0, 18.0}) Lw(u - 0.9, u + 0.9, 0, 2.8, hex("#8c2a2a"), 0.08);
  const WallQ Rw = wall(out, B, C);
  const double RwL = jsHypot({C.x - B.x, C.z - B.z});
  Rw(7.5, RwL, 0, 1.5, MOSAIC, 0.05);
  Rw(10, 12, 0, 2.8, hex("#8c2a2a"), 0.08);
}

}  // namespace louxor_ts

// louxor.ts:61 louxor
inline void louxor(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, louxor_ts::HX, louxor_ts::HZ, [](MeshBuilder& q) { louxor_ts::draw(q); });
}

}  // namespace geo
