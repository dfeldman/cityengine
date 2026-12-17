// landmarks/paris/palaces/folies-bergere.ts — foliesBergere (les Folies Bergere: the Rue Richer front with its gilt relief, canopy and lit name).
// Line-by-line; `// folies-bergere.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {
namespace folies_ts {

// folies-bergere.ts:7-17
constexpr double FIXED = 0;
constexpr double HX = 14.75;
constexpr double HZ = 43.35;
inline const Rgb WALL = hex("#e2dfd2");
inline const Rgb GREY = hex("#9b9c90");
inline const Rgb GOLD = hex("#c9a24a");
inline const Rgb GOLD_D = hex("#94752e");
inline const Rgb GOLD_L = hex("#e8cf85");
inline const Rgb NEON = hex("#d42a22");

// folies-bergere.ts:19
inline Ring PLAN() { return palaces::pts({-14.7, -43.2, 9.4, -43.3, 14.8, 41, -10.9, 43.3}); }

// folies-bergere.ts:97 relief
inline void relief(MeshBuilder& out, double z, double x0, double x1, double y0, double y1) {
  using palaces::F;
  // folies-bergere.ts:98-100
  palaces::rectOn(out, F::mz, z, x0, x1, y0, y1, GOLD_D, 0.07);
  const double W = x1 - x0;
  const double H = y1 - y0;
  // folies-bergere.ts:101-103
  auto P = [&](double u, double v, double d = 0.1) -> V3 { return V3{x0 + u * W, y0 + v * H, z - d}; };
  const V3 N{0, 0, -1};
  // folies-bergere.ts:105-117 a band wheeling round (cu, cv), from angle a to b, radius r, width w
  auto wheel = [&](double cu, double cv, double r, double w, double a, double b, const Rgb& c) {
    const double m = 9;
    for (int i = 0; i < m; i++) {
      const double t0 = a + ((b - a) * i) / m;
      const double t1 = a + ((b - a) * (i + 1)) / m;
      const double aspect = H / W;
      auto A = [&](double rr, double t) -> V3 {
        const double u = std::max(0.0, std::min(1.0, cu + (jsCos(t) * rr) * aspect));
        const double v = std::max(0.0, std::min(1.0, cv + jsSin(t) * rr));
        return P(u, v);
      };
      out.quad({A(r - w, t0), A(r - w, t1), A(r, t1), A(r, t0)}, N, UVQ, c, FIXED);
    }
  };
  // folies-bergere.ts:119-123 the drapery: great arcs from the lower left and the upper right
  for (int k = 0; k < 4; k++) {
    wheel(0.12, 0.08, 0.34 + k * 0.17, 0.075, -0.1, 1.65, k % 2 ? GOLD : GOLD_L);
    wheel(0.92, 0.9, 0.28 + k * 0.15, 0.065, 3.3, 4.75, k % 2 ? GOLD_L : GOLD);
  }
  // folies-bergere.ts:124-125
  wheel(0.2, 0.92, 0.3, 0.08, 4.5, 6, GOLD_L);
  wheel(0.82, 0.14, 0.28, 0.08, 1.4, 3.1, GOLD);
  // folies-bergere.ts:126-132 the body: leaning from the lower right to the head at the upper left, pale
  const Rgb pale = hex("#f0dfa8");
  out.quad({P(0.6, 0.06, 0.14), P(0.76, 0.2, 0.14), P(0.5, 0.74, 0.14), P(0.38, 0.62, 0.14)}, N, UVQ, pale, FIXED);
  out.quad({P(0.38, 0.62, 0.14), P(0.5, 0.74, 0.14), P(0.46, 0.84, 0.14), P(0.33, 0.78, 0.14)}, N, UVQ, pale, FIXED);
  out.quad({P(0.33, 0.78, 0.14), P(0.46, 0.84, 0.14), P(0.42, 0.95, 0.14), P(0.3, 0.9, 0.14)}, N, UVQ, GOLD_L, FIXED);
  out.quad({P(0.42, 0.68, 0.17), P(0.47, 0.72, 0.17), P(0.16, 0.92, 0.17), P(0.12, 0.88, 0.17)}, N, UVQ, pale, FIXED);
  out.quad({P(0.5, 0.56, 0.17), P(0.55, 0.62, 0.17), P(0.88, 0.5, 0.17), P(0.86, 0.44, 0.17)}, N, UVQ, pale, FIXED);
}

// folies-bergere.ts:25 draw
inline void draw(MeshBuilder& out) {
  using palaces::F;
  using palaces::rectOn;
  using palaces::archOn;
  using palaces::litOn;
  using palaces::LetterOpts;
  // folies-bergere.ts:26-27
  const palaces::Pal p = palaces::palette("#e2dfd2", "#6e7276");
  palaces::ExtrudeOpts eo;
  eo.eaves = 19.5;
  eo.bay = 9;
  eo.rise = 1;
  eo.inset = 0.6;
  eo.dormers = false;
  palaces::extrude(out, std::vector<Ring>{PLAN()}, p, eo);
  // folies-bergere.ts:28-32
  const double z = -43.6;
  const double cx = -2.65;
  const double X0 = -14.7;
  const double X1 = 9.4;
  block(out, X0, X1, z, -42, 0, 19.5, WALL);
  // folies-bergere.ts:33-35 the stepped cornice
  block(out, X0 - 0.2, X1 + 0.2, z - 0.4, -42, 18.9, 19.5, shade(WALL, 1.03));
  block(out, X0 - 0.45, X1 + 0.45, z - 0.65, -42, 19.5, 19.8, shade(WALL, 1.05));
  // folies-bergere.ts:36-37 the name at the head of the wall
  palaces::lettersOn(out, F::mz, z, cx, 16.9, "FOLIES  BERGERE", LetterOpts{1.25, hex("#3b372d"), 0.92, 0.13, 0.26, std::nullopt, 0.04});
  // folies-bergere.ts:38-48 the fluted bands and the stepped frame, the relief in it
  const double rx = 4.4;
  const double ry0 = 8.4;
  const double ry1 = 15.4;
  for (const double s : {-1.0, 1.0}) {
    for (int k = 0; k < 3; k++) {
      const double a = cx + s * (rx + 1.1 + k * 0.92);
      rectOn(out, F::mz, z, a - 0.28, a + 0.28, 6.2, 16.4, GREY, 0.05);
      block(out, a - 0.05, a + 0.05, z - 0.14, z, 6.2, 16.4, shade(GREY, 1.25));
    }
  }
  // folies-bergere.ts:49-52
  rectOn(out, F::mz, z, cx - rx - 0.9, cx + rx + 0.9, ry0 - 0.9, ry1 + 0.9, shade(WALL, 0.88), 0.03);
  rectOn(out, F::mz, z, cx - rx - 0.45, cx + rx + 0.45, ry0 - 0.45, ry1 + 0.45, shade(GREY, 0.9), 0.05);
  relief(out, z, cx - rx, cx + rx, ry0, ry1);
  // folies-bergere.ts:53-58 the shelf under it, the small green windows, the neon
  block(out, cx - rx - 1.6, cx + rx + 1.6, z - 0.7, z, 7.1, 7.5, shade(WALL, 1.04));
  rectOn(out, F::mz, z, cx - rx - 1.2, cx + rx + 1.2, 5.6, 7.1, hex("#59644f"), 0.05);
  for (const double x : {-3.0, -1.0, 1.0, 3.0}) rectOn(out, F::mz, z, cx + x - 0.08, cx + x + 0.08, 5.6, 7.1, shade(WALL, 0.9), 0.07);
  palaces::lettersOn(out, F::mz, z - 0.7, cx, 7.55, "FOLIES BERGERE", LetterOpts{0.48, NEON, 0.72, 0.08, 0.09, EMIT, 0.02});
  palaces::lettersOn(out, F::mz, z, cx, 5.28, "LE PLUS CELEBRE MUSIC-HALL DU MONDE", LetterOpts{0.3, NEON, 0.62, 0.055, 0.05, EMIT, 0.08});
  // folies-bergere.ts:59-68 the two niches, a pale gilt figure in each, the little window under
  for (const double s : {-1.0, 1.0}) {
    const double x = cx + s * 9.6;
    archOn(out, F::mz, z, x, 7.2, 3, 7, shade(WALL, 0.84), 0.03);
    archOn(out, F::mz, z, x, 7.3, 2.4, 6.7, shade(WALL, 0.97), 0.05);
    archOn(out, F::mz, z, x, 8.6, 1.6, 5, GOLD, 0.07);
    for (int t = 0; t < 5; t++) rectOn(out, F::mz, z, x - 0.72 + t * 0.09, x + 0.72 - t * 0.09, 9 + t * 0.85, 9.25 + t * 0.85, t % 2 ? GOLD_L : GOLD_D, 0.08);
    rectOn(out, F::mz, z, x - 0.7, x + 0.7, 7.3, 8.3, p.glass, 0.07);
  }
  // folies-bergere.ts:69-78 the canopy: its dark soffit, the gold fringe, the bulbs and the lit bill
  const double cz = z - 2.6;
  block(out, X0, X1, cz, z, 4.25, 4.45, shade(p.dark, 1.3));
  rectOn(out, F::mz, cz, X0, X1, 4.45, 4.95, shade(GOLD, 0.85), 0.01);
  for (double x = X0 + 0.2; x < X1; x += 0.4) rectOn(out, F::mz, cz, x - 0.09, x + 0.09, 4.45, 4.95, GOLD_L, 0.03);
  out.quad({V3{X0, 4.95, cz}, V3{X1, 4.95, cz}, V3{X1, 5.2, z}, V3{X0, 5.2, z}}, V3{0, 0.99, -0.1}, UVQ, GOLD, FIXED);
  litOn(out, F::mz, cz, X0 + 0.1, X1 - 0.1, 4.05, 4.25, hex("#fff3cf"), 0.03);
  litOn(out, F::mz, cz, cx - 6, cx + 6, 3.45, 4.05, hex("#f6f2e5"), 0.03);
  palaces::lettersOn(out, F::mz, cz, cx, 3.55, "FOLIES BERGERE", LetterOpts{0.4, NEON, 0.7, 0.07, 0.09, std::nullopt, 0.05});
  // folies-bergere.ts:79-89 the street: nine sets of red doors between bronze posts
  rectOn(out, F::mz, z, X0 + 0.2, X1 - 0.2, 0, 3.4, shade(p.dark, 1.2), 0.04);
  const double n = 9;
  const double W = (X1 - X0 - 6) / n;
  for (int i = 0; i < n; i++) {
    const double x = X0 + 3 + W * (i + 0.5);
    rectOn(out, F::mz, z, x - W * 0.42, x + W * 0.42, 0, 3.2, hex("#a4222a"), 0.06);
    rectOn(out, F::mz, z, x - W * 0.26, x + W * 0.26, 1.1, 2.9, hex("#3a2a28"), 0.08);
    rectOn(out, F::mz, z, x - 0.02, x + 0.02, 0, 3.2, p.dark, 0.09);
  }
  // folies-bergere.ts:90
  for (const double x : {X0 + 1.5, X1 - 1.5}) rectOn(out, F::mz, z, x - 1, x + 1, 0.3, 3.2, hex("#2e3f62"), 0.06);
  // folies-bergere.ts:91-94 the frame on the roof: the name again, against the sky, standing back from the wall
  const double rz = -36;
  for (double x = cx - 8; x <= cx + 8; x += 4) strut(out, V3{x, 19.6, rz}, V3{x, 22.2, rz}, 0.07, 0.07, p.dark, FIXED, false);
  strut(out, V3{cx - 8.5, 20.1, rz}, V3{cx + 8.5, 20.1, rz}, 0.07, 0.07, p.dark, FIXED, false);
  LetterOpts top{1.7, hex("#ded9cc"), 0.64, 0.22, 0.22, EMIT, 0.06};
  top.both = true;
  palaces::lettersOn(out, F::mz, rz, cx, 20.25, "FOLIES BERGERE", top);
}

}  // namespace folies_ts

// folies-bergere.ts:21 foliesBergere
inline void foliesBergere(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, folies_ts::HX, folies_ts::HZ, [](MeshBuilder& q) { folies_ts::draw(q); });
}

}  // namespace geo
