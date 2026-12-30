// landmarks/sf/pier39-fronts.ts — fogHarborFront, playersBubbaFront, seaLionSign, seaLionViewing. `// pier39-fronts.ts:N`.
// sign() calls (k.s) are the documented signs side-channel no-op.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "models.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "sf_wharf_kit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_lmt5_pier39_fronts_ts {

using sf_wharf_kit::lozenge;
using sf_wharf_kit::tube;

inline const double BT = surfaceTag("brick"), MT = surfaceTag("metal"), GT = surfaceTag("glass"), WT = surfaceTag("clapboard");  // :19
constexpr Rgb WARM{1.0, 0.86, 0.55}, WHITE{0.96, 0.96, 0.94}, DARKGL{0.16, 0.19, 0.22};  // :20
constexpr Rgb TIMBER{0.45, 0.37, 0.28}, TIMBERD{0.34, 0.28, 0.21};  // :21

// pier39-fronts.ts:24 kit(out, g): the drawing calls with every y lifted by g
struct Kit {
  MeshBuilder& out;
  double g;
  void b(double x, double y, double z, double hx, double hy, double hz, const Rgb& c, double t) const { box(out, x, y + g, z, hx, hy, hz, c, t); }
  void q(const std::array<V3, 4>& p, const V3& n, const Rgb& c, double t) const {
    std::array<V3, 4> r;
    for (int i = 0; i < 4; i++) r[i] = {p[i][0], p[i][1] + g, p[i][2]};
    out.quad(r, n, UVQ, c, t);
  }
  void t(const V3& p0, const V3& p1, double r, const Rgb& c, double tg, int sides = 6) const { tube(out, {p0[0], p0[1] + g, p0[2]}, {p1[0], p1[1] + g, p1[2]}, r, sides, c, tg); }
  // pier39-fronts.ts:27 s(spec, x, y, z, heading = 0): sign() with the boardwalk lift on y
  void s(const SignSpec& spec, double x, double y, double z, double heading = 0) const { sign(out, spec, signPoint(x, y + g, z, heading)); }
  void lz(const V3& c0, const V3& u, const V3& v, const V3& n, double ru, double rv, double th, const Rgb& c, double tg) const { lozenge(out, {c0[0], c0[1] + g, c0[2]}, u, v, n, ru, rv, th, c, tg); }
};

// pier39-fronts.ts:39 rail
inline void rail(const Kit& k, double x0, double x1, double z, double y, const Rgb& c = TIMBER, double h = 1.05, double step = 0.16) {
  const double L = std::fabs(x1 - x0), xm = (x0 + x1) / 2;
  k.b(xm, y + h, z, L / 2, 0.05, 0.06, c, WT);
  k.b(xm, y + 0.12, z, L / 2, 0.04, 0.05, c, WT);
  const double n = jsMax(1, jsRound(L / step));
  const int pm = (int)jsMax(1, jsRound(1.8 / step));
  for (int i = 0; i <= n; i++) {
    const double x = jsMin(x0, x1) + (L * i) / n;
    const bool post = i % pm == 0;
    k.b(x, y + h / 2, z, post ? 0.06 : 0.022, h / 2, post ? 0.06 : 0.022, post ? TIMBERD : c, WT);
  }
}
// pier39-fronts.ts:52 railZ
inline void railZ(const Kit& k, double z0, double z1, double x, double y, const Rgb& c = TIMBER, double h = 1.05, double step = 0.16) {
  const double L = std::fabs(z1 - z0), zm = (z0 + z1) / 2;
  k.b(x, y + h, zm, 0.06, 0.05, L / 2, c, WT);
  k.b(x, y + 0.12, zm, 0.05, 0.04, L / 2, c, WT);
  const double n = jsMax(1, jsRound(L / step));
  for (int i = 0; i <= n; i++) k.b(x, y + h / 2, jsMin(z0, z1) + (L * i) / n, 0.022, h / 2, 0.022, c, WT);
}

// pier39-fronts.ts:62 silhouette
inline void silhouette(const Kit& k, const std::vector<V2>& pts, double ox, double oy, double z, double sx, double sy, const Rgb& c, double t) {
  const V2 c0 = pts[0];
  auto P = [&](const V2& p, double dz) -> V3 { return {ox + p[0] * sx, oy + p[1] * sy, z + dz}; };
  for (size_t i = 1; i < pts.size(); i++) {
    const V2 a = pts[i], b = pts[i + 1 < pts.size() ? i + 1 : 1];
    k.q({{P(c0, 0.012), P(a, 0.012), P(b, 0.012), P(b, 0.012)}}, {0, 0, 1}, c, t);
    k.q({{P(c0, -0.012), P(b, -0.012), P(a, -0.012), P(a, -0.012)}}, {0, 0, -1}, c, t);
  }
}

inline const std::vector<V2> SEA_LION = {  // :73
  {0.0, 0.3}, {-0.42, 0.0}, {0.2, 0.0}, {0.34, 0.03}, {0.22, 0.13}, {0.16, 0.35}, {0.13, 0.58}, {0.2, 0.7}, {0.3, 0.78},
  {0.27, 0.86}, {0.12, 0.92}, {0.02, 0.86}, {-0.03, 0.66}, {-0.14, 0.4}, {-0.3, 0.2}, {-0.46, 0.06}};

// pier39-fronts.ts:95
inline void fogHarborFront(MeshBuilder& out, const Fit& fit) {
  const Kit k{out, 0};
  const double GR = fit.grade.value_or(0.5);
  const Rgb SKY{0.22, 0.58, 0.82}, ORANGE{0.86, 0.55, 0.16}, YEL{1.0, 0.85, 0.15}, RED{0.85, 0.15, 0.1};
  const Rgb NAVY{0.07, 0.11, 0.24}, PALE{0.66, 0.72, 0.78};
  const double G = 4.2;
  const double W0 = 6.8, W1 = 11.8, WM = (W0 + W1) / 2;  // :105
  k.b(WM, 1.85, 0.08, (W1 - W0) / 2, 1.85, 0.08, SKY, WT);
  for (double x : {W0 + 0.05, W1 - 0.05}) k.b(x, 1.85, 0.18, 0.08, 1.85, 0.04, WHITE, WT);
  k.b(WM, 2.55, 0.2, (W1 - W0) / 2, 0.07, 0.05, WHITE, WT);
  k.b(W1 - 1.3, 1.35, 0.18, 0.95, 1.05, 0.02, DARKGL, GT);  // :110
  for (int i = 0; i <= 3; i++) k.b(W1 - 2.25 + i * 0.63, 1.35, 0.2, 0.025, 1.05, 0.02, WHITE, WT);
  for (int j = 0; j <= 5; j++) k.b(W1 - 1.3, 0.3 + j * 0.42, 0.2, 0.95, 0.025, 0.02, WHITE, WT);
  for (double dx : {-0.65, 0.65}) {  // :113
    const double x = W0 + 1.9 + dx;
    k.b(x, 1.2, 0.18, 0.6, 1.2, 0.02, {0.3, 0.24, 0.16}, GT);
    k.b(x, 1.2, 0.2, 0.6, 1.2, 0.03, ORANGE, WT);
    k.b(x, 1.25, 0.24, 0.48, 1.05, 0.02, DARKGL, GT);
    for (int j = 1; j < 6; j++) k.b(x, 0.2 + j * 0.35, 0.26, 0.48, 0.02, 0.02, ORANGE, WT);
  }
  k.b(WM, 3.0, 0.25, (W1 - W0) / 2 + 0.2, 0.35, 0.1, SKY, WT);  // :120
  for (double x = W0 + 0.4; x < W1; x += 0.9) { k.b(x, 3.38, 0.42, 0.06, 0.05, 0.12, {0.2, 0.2, 0.2}, MT); k.b(x, 3.33, 0.52, 0.05, 0.04, 0.05, WARM, EMIT); }
  const std::array<std::pair<double, Rgb>, 4> boards = {{{W0 + 0.6, YEL}, {W0 + 1.7, RED}, {W1 - 1.6, Rgb{0.95, 0.55, 0.1}}, {W1 - 0.5, Rgb{0.25, 0.7, 0.75}}}};  // :122
  for (const auto& bd : boards) k.lz({bd.first, 3.75, 1.4}, {0, 0.35, 0.94}, {1, 0, 0}, {0, 0.94, -0.35}, 1.1, 0.25, 0.06, bd.second, MT);
  const double SX = WM - 0.2, SY = 3.2, SZ = 2.0;  // :127
  {
    const std::array<std::array<double, 2>, 2> pairs = {{{-1.3, -0.35}, {-0.75, -0.2}}};
    const Rgb cols[2] = {RED, ORANGE};
    for (int i = 0; i < 2; i++) {
      const double dx = pairs[i][0], lean = pairs[i][1];
      k.lz({SX + dx, SY + 0.45, SZ - 0.12}, {jsSin(lean), jsCos(lean), 0}, {jsCos(lean), -jsSin(lean), 0}, {0, 0, 1}, 0.6, 0.15, 0.05, cols[i], MT);
    }
  }
  k.lz({SX, SY, SZ}, {1, 0.08, 0}, {-0.08, 1, 0}, {0, 0, 1}, 2.3, 0.55, 0.14, {0.96, 0.96, 0.92}, MT);
  k.lz({SX, SY, SZ + 0.02}, {1, 0.08, 0}, {-0.08, 1, 0}, {0, 0, 1}, 2.18, 0.47, 0.14, {0.16, 0.5, 0.86}, MT);
  {  // :126
    SignSpec s1; s1.type = "flat"; s1.text = "WIPEOUT"; s1.h = 0.42; s1.face = "block"; s1.weight = "bold"; s1.colour = YEL; s1.halo = RED; s1.lit = "self";
    k.s(s1, SX, SY + 0.18, SZ + 0.1);
    SignSpec s2; s2.type = "flat"; s2.text = "Bar & Grill"; s2.h = 0.15; s2.face = "script"; s2.colour = YEL; s2.lit = "self";  // :127
    k.s(s2, SX + 0.1, SY - 0.28, SZ + 0.1);
  }
  for (double dx : {-1.2, 1.2}) k.t({SX + dx, 3.95, SZ - 0.1}, {SX + dx, SY + 0.3, SZ - 0.1}, 0.025, {0.25, 0.25, 0.25}, MT, 4);  // :135
  const double D = 2.8, X0 = 3.0, X1 = 12.2;  // :138
  k.b((X0 + X1) / 2, G - 0.12, D / 2, (X1 - X0) / 2, 0.12, D / 2, {0.5, 0.42, 0.33}, WT);
  k.b((X0 + X1) / 2, G - 0.4, D - 0.1, (X1 - X0) / 2, 0.18, 0.1, TIMBERD, WT);
  for (double x : {X0 + 0.15, (X0 + X1) / 2, X1 - 0.15}) k.b(x, (G - 0.4) / 2, D - 0.15, 0.13, (G - 0.4) / 2, 0.13, TIMBERD, WT);
  rail(k, X0, X1, D - 0.08, G);
  railZ(k, 0, D, X0, G);
  const double P0 = 12.2, P1 = 19.6, PM = 15.4, RZ = -2.7;  // :146
  k.b((P0 + P1) / 2, G - 0.12, (RZ + D) / 2, (P1 - P0) / 2, 0.12, (D - RZ) / 2, {0.5, 0.42, 0.33}, WT);
  k.b(P1 - 0.2, (G - 0.24) / 2, D - 0.15, 0.13, (G - 0.24) / 2, 0.13, TIMBERD, WT);
  k.b(P1 - 0.2, (G - 0.24) / 2, RZ + 0.3, 0.13, (G - 0.24) / 2, 0.13, TIMBERD, WT);
  k.b(PM, G + 1.5, RZ + 0.06, 2.6, 1.5, 0.04, {0.55, 0.42, 0.28}, EMIT);
  for (double x : {PM - 2.6, PM - 1.3, PM, PM + 1.3, PM + 2.6}) k.b(x, G + 1.5, RZ + 0.12, 0.05, 1.5, 0.04, WHITE, WT);
  const double FZ = 0.6, PW = 2.9;  // :153
  for (double x : {PM - PW + 0.15, PM + PW - 0.15}) for (double z : {FZ, RZ + 0.5}) k.b(x, G + 1.5, z, 0.14, 1.5, 0.14, WHITE, WT);
  k.b(PM, G + 3.15, FZ, PW, 0.18, 0.16, WHITE, WT);
  for (double x : {PM - PW, PM + PW}) k.b(x, G + 3.15, (FZ + RZ) / 2, 0.1, 0.18, (FZ - RZ) / 2, WHITE, WT);
  const double ridge = G + 5.0, eave = G + 3.3;
  k.q({{{PM - PW - 0.2, eave, FZ + 0.1}, {PM + PW + 0.2, eave, FZ + 0.1}, {PM, ridge, FZ + 0.1}, {PM, ridge, FZ + 0.1}}}, {0, 0, 1}, {0.93, 0.94, 0.92}, WT);  // :157
  k.q({{{PM - PW - 0.3, eave - 0.05, FZ + 0.12}, {PM - PW - 0.1, eave - 0.05, FZ + 0.12}, {PM, ridge - 0.12, FZ + 0.12}, {PM, ridge + 0.1, FZ + 0.12}}}, {0, 0, 1}, WHITE, WT);
  k.q({{{PM + PW + 0.1, eave - 0.05, FZ + 0.12}, {PM + PW + 0.3, eave - 0.05, FZ + 0.12}, {PM, ridge + 0.1, FZ + 0.12}, {PM, ridge - 0.12, FZ + 0.12}}}, {0, 0, 1}, WHITE, WT);
  const Rgb ROOF{0.3, 0.32, 0.36};
  const double sl = jsHypot({PW + 0.3, ridge - eave});
  k.q({{{PM - PW - 0.3, eave - 0.05, FZ + 0.4}, {PM, ridge + 0.1, FZ + 0.4}, {PM, ridge + 0.1, RZ}, {PM - PW - 0.3, eave - 0.05, RZ}}}, {-(ridge - eave) / sl, (PW + 0.3) / sl, 0}, ROOF, surfaceTag("tile"));
  k.q({{{PM, ridge + 0.1, FZ + 0.4}, {PM + PW + 0.3, eave - 0.05, FZ + 0.4}, {PM + PW + 0.3, eave - 0.05, RZ}, {PM, ridge + 0.1, RZ}}}, {(ridge - eave) / sl, (PW + 0.3) / sl, 0}, ROOF, surfaceTag("tile"));
  for (double x = PM - 2.2; x <= PM + 2.21; x += 1.1) k.b(x, G + 2.93, FZ - 0.05, 0.07, 0.03, 0.07, WARM, EMIT);  // :167
  k.b(PM, G + 3.75, FZ + 0.2, 2.15, 0.36, 0.05, NAVY, WT);  // :169
  k.lz({PM, G + 4.05, FZ + 0.2}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, 2.15, 0.3, 0.1, NAVY, WT);
  k.b(PM, G + 3.37, FZ + 0.2, 1.3, 0.13, 0.05, NAVY, WT);
  {  // :165
    SignSpec s1; s1.type = "flat"; s1.text = "FOG HARBOR"; s1.h = 0.38; s1.w = 3.9; s1.face = "roman"; s1.weight = "bold"; s1.colour = Rgb{0.99, 0.98, 0.94}; s1.lit = "self";
    k.s(s1, PM, G + 3.88, FZ + 0.27);
    SignSpec s2; s2.type = "flat"; s2.text = "FISH HOUSE"; s2.h = 0.13; s2.face = "grotesque"; s2.weight = "bold"; s2.colour = Rgb{0.99, 0.98, 0.94}; s2.lit = "self"; s2.tracking = 0.15;  // :166
    k.s(s2, PM, G + 3.37, FZ + 0.27);
  }
  rail(k, P0, PM - PW - 0.2, D - 0.08, G);  // :175
  rail(k, PM + PW + 0.2, P1 - 0.1, D - 0.08, G);
  const double S0 = P1, RUN = 7.0, N = 21, Z0 = 0.6, Z1 = 2.6;  // :179
  for (int i = 0; i < N; i++) {
    const double y = G - ((i + 1) * (G - GR)) / (N + 1), x = S0 + ((i + 0.5) * RUN) / N;
    k.b(x, y, (Z0 + Z1) / 2, RUN / N / 2 + 0.02, 0.04, (Z1 - Z0) / 2, {0.5, 0.42, 0.33}, WT);
  }
  for (double z : {Z0, Z1}) {
    k.t({S0, G - 0.15, z}, {S0 + RUN, GR - 0.05, z}, 0.12, TIMBERD, WT, 4);
    k.t({S0, G + 1.0, z}, {S0 + RUN, GR + 1.0, z}, 0.045, TIMBER, WT, 4);
    for (int i = 0; i <= 4; i++) { const double x = S0 + (RUN * i) / 4, y = G - ((G - GR) * i) / 4; k.b(x, y + 0.45, z, 0.06, 0.55, 0.06, TIMBERD, WT); }
  }
  const double C0 = -12.0, C1 = -4.0, CM = (C0 + C1) / 2, CW = (C1 - C0) / 2, CY = 7.4, CR = 2.6, CZ = 0.12;  // :192
  k.b(CM, (G + CY) / 2, CZ, CW, (CY - G) / 2, 0.06, PALE, WT);
  const int arcN = 14;
  for (int i = 0; i < arcN; i++) {
    const double a0 = M_PI * ((double)i / arcN), a1 = M_PI * ((double)(i + 1) / arcN);
    const double x0 = CM + jsCos(a0) * CW, y0 = CY + jsSin(a0) * CR, x1 = CM + jsCos(a1) * CW, y1 = CY + jsSin(a1) * CR;
    k.q({{{x0, CY, CZ + 0.06}, {x0, y0, CZ + 0.06}, {x1, y1, CZ + 0.06}, {x1, CY, CZ + 0.06}}}, {0, 0, 1}, PALE, WT);
    const double nx = jsCos((a0 + a1) / 2), ny = jsSin((a0 + a1) / 2);
    k.q({{{x0, y0, CZ + 0.1}, {x1, y1, CZ + 0.1}, {x1, y1, -6}, {x0, y0, -6}}}, {nx, ny, 0}, {0.36, 0.38, 0.42}, MT);
    k.t({x0, y0, CZ + 0.12}, {x1, y1, CZ + 0.12}, 0.06, WHITE, WT, 4);
  }
  {  // :198
    SignSpec ss; ss.type = "flat"; ss.text = "FOG HARBOR FISH HOUSE"; ss.h = 0.42; ss.w = 7.0; ss.face = "roman"; ss.weight = "bold"; ss.colour = NAVY; ss.lit = "front";
    k.s(ss, CM, CY + 0.7, CZ + 0.1);
  }
  silhouette(k, {{0, 0}, {-0.9, 0.0}, {-0.6, 0.22}, {0, 0.3}, {0.7, 0.18}, {1.0, 0.0}, {0.7, -0.18}, {0, -0.28}, {-0.6, -0.2}, {-0.9, 0.0}}, CM, CY - 0.4, CZ + 0.1, 1.2, 1.2, {0.3, 0.38, 0.5}, WT);  // :210
  silhouette(k, {{0, 0}, {0, 0.3}, {-0.5, 0.0}, {0, -0.3}}, CM - 1.05, CY - 0.4, CZ + 0.1, 1.0, 1.0, {0.3, 0.38, 0.5}, WT);
  for (double x : {C0 + 0.05, C1 - 0.05}) k.b(x, (G + CY) / 2, CZ + 0.1, 0.08, (CY - G) / 2, 0.04, WHITE, WT);
}

// pier39-fronts.ts:228
inline void playersBubbaFront(MeshBuilder& out, const Fit& fit) {
  const Kit k{out, 0};
  const Kit kg{out, fit.grade.value_or(0.5)};
  const double W = 6.55, G = 3.95, UZ = 1.78;
  const Rgb IRON{0.55, 0.55, 0.52}, RUST{0.52, 0.38, 0.28}, BRICK{0.55, 0.26, 0.2}, RED{0.78, 0.13, 0.13};
  const Rgb BLUE{0.1, 0.3, 0.75}, GREEN{0.1, 0.36, 0.26}, CREAM{0.97, 0.95, 0.9};
  k.b(0, G / 2, 0.06, W, G / 2, 0.06, BRICK, BT);  // :236
  { const double xs[3][2] = {{-6.0, -2.4}, {-1.8, 1.8}, {2.4, 5.2}}; for (const auto& x : xs) k.b((x[0] + x[1]) / 2, 1.7, 0.14, (x[1] - x[0]) / 2, 1.2, 0.03, DARKGL, GT); }
  k.b(0, 0.25, 0.15, W, 0.25, 0.05, {0.48, 0.22, 0.17}, BT);
  const double AY0 = 3.85, AY1 = 2.55, AZ = 1.72, AX0 = -6.4, AX1 = 4.6;  // :240
  const double sl = jsHypot({AZ, AY0 - AY1});
  k.q({{{AX0, AY0, 0.12}, {AX1, AY0, 0.12}, {AX1, AY1, AZ}, {AX0, AY1, AZ}}}, {0, AZ / sl, (AY0 - AY1) / sl}, RED, WT);
  k.q({{{AX0, AY0, 0.12}, {AX0, AY1, AZ}, {AX0, AY1 - 0.6, AZ}, {AX0, AY1 - 0.6, 0.12}}}, {-1, 0, 0}, RED, WT);
  k.q({{{AX1, AY0, 0.12}, {AX1, AY0 - 0.6, 0.12}, {AX1, AY1 - 0.6, AZ}, {AX1, AY1, AZ}}}, {1, 0, 0}, RED, WT);
  k.b((AX0 + AX1) / 2, AY1 - 0.3, AZ, (AX1 - AX0) / 2, 0.3, 0.02, RED, WT);
  k.b((AX0 + AX1) / 2, AY1 - 0.55, AZ + 0.02, (AX1 - AX0) / 2, 0.04, 0.02, CREAM, WT);
  {  // :236
    SignSpec s1; s1.type = "flat"; s1.text = "SPORTSGRILL \xC2\xB7 ARCADE"; s1.h = 0.28; s1.w = 7.8; s1.face = "slab"; s1.weight = "bold"; s1.colour = CREAM; s1.lit = "front";
    k.s(s1, (AX0 + AX1) / 2, AY1 - 0.2, AZ + 0.04);
    SignSpec s2; s2.type = "flat"; s2.text = "FAMILY DINING & GAMES  \xC2\xB7  LIVE SPORTS  \xC2\xB7  WATERFRONT DINING"; s2.h = 0.07; s2.w = 7.0; s2.face = "roman"; s2.weight = "bold"; s2.colour = CREAM; s2.lit = "none";  // :237
    k.s(s2, (AX0 + AX1) / 2, AY1 - 0.46, AZ + 0.04);
  }
  auto top = [](double x) -> double { return x > 2.6 ? 8.3 : x > -1.2 ? 9.4 : 8.9; };  // :250
  { const double xs[3][2] = {{-W, -1.2}, {-1.2, 2.6}, {2.6, W}};
    for (const auto& x : xs) {
      const double x0 = x[0], x1 = x[1];
      const double h = top((x0 + x1) / 2);
      k.b((x0 + x1) / 2, (G + h) / 2, UZ, (x1 - x0) / 2, (h - G) / 2, 0.05, IRON, MT);
      for (double xx = x0 + 0.1; xx < x1; xx += 0.18) k.b(xx, (G + h) / 2, UZ + 0.06, 0.03, (h - G) / 2, 0.015, {0.48, 0.48, 0.46}, MT);
      k.b((x0 + x1) / 2, h - 0.75, UZ + 0.08, (x1 - x0) / 2 - 0.2, 0.6, 0.012, RUST, MT);
      k.b((x0 + x1) / 2, h + 0.06, UZ, (x1 - x0) / 2 + 0.03, 0.06, 0.09, {0.4, 0.4, 0.38}, MT);
    } }
  for (double x : {-W, W}) k.b(x, (G + 8.3) / 2, UZ / 2, 0.05, (8.3 - G) / 2, UZ / 2, IRON, MT);  // :259
  auto win = [&](double cx) {  // :261
    k.b(cx, 5.85, UZ + 0.08, 1.85, 1.1, 0.04, WHITE, WT);
    k.b(cx, 5.85, UZ + 0.12, 1.7, 0.98, 0.02, {0.12, 0.13, 0.16}, GT);
  };
  win(2.9); win(-1.3);
  const double OX = 2.9, OY = 5.95, OZ = UZ + 0.16;  // :267
  for (int i = 0; i < 28; i++) {
    const double a0 = (i / 28.0) * M_PI * 2, a1 = ((i + 1) / 28.0) * M_PI * 2;
    k.t({OX + jsCos(a0) * 1.15, OY + jsSin(a0) * 0.62, OZ}, {OX + jsCos(a1) * 1.15, OY + jsSin(a1) * 0.62, OZ}, 0.022, {0.95, 0.95, 1}, EMIT, 4);
  }
  {  // :261
    SignSpec s1; s1.type = "flat"; s1.text = "Bubba Gump"; s1.h = 0.42; s1.face = "script"; s1.colour = Rgb{1, 0.25, 0.22}; s1.halo = Rgb{0.6, 0.05, 0.05}; s1.lit = "self";
    k.s(s1, OX, OY + 0.02, OZ + 0.01);
    SignSpec s2; s2.type = "flat"; s2.text = "SHRIMP CO."; s2.h = 0.08; s2.face = "grotesque"; s2.weight = "bold"; s2.colour = Rgb{0.95, 0.95, 1}; s2.lit = "self";  // :262
    k.s(s2, OX, OY - 0.35, OZ + 0.01);
    SignSpec s3; s3.type = "flat"; s3.text = "SHRIMP"; s3.h = 0.16; s3.face = "grotesque"; s3.colour = Rgb{0.85, 0.9, 1}; s3.lit = "self";  // :263
    k.s(s3, -1.3, 6.4, OZ + 0.01);
  }
  {  // :275 the blue awnings over the windows
    const double cxs[2] = {2.9, -1.3};
    const char* const wordsA[2] = {"SHRIMP \xE2\x80\xA2 FRESH FISH \xE2\x80\xA2 FUN", "\xE2\x80\xA2 \xE2\x80\xA2 \xE2\x80\xA2  OPEN LATE  \xE2\x80\xA2 \xE2\x80\xA2 \xE2\x80\xA2"};
    for (int wi = 0; wi < 2; wi++) {
      const double cx = cxs[wi];
      const double y0 = 7.75, y1 = 7.1, z1 = UZ + 0.9, x0 = cx - 1.95, x1 = cx + 1.95;
      const double s2 = jsHypot({z1 - UZ, y0 - y1});
      k.q({{{x0, y0, UZ + 0.05}, {x1, y0, UZ + 0.05}, {x1, y1, z1}, {x0, y1, z1}}}, {0, (z1 - UZ) / s2, (y0 - y1) / s2}, BLUE, WT);
      k.b(cx, y1 - 0.2, z1, 1.95, 0.2, 0.02, BLUE, WT);
      for (double x : {x0, x1}) k.q({{{x, y0, UZ + 0.05}, {x, y1, z1}, {x, y1 - 0.4, z1}, {x, y1 - 0.4, UZ + 0.05}}}, {x == x0 ? -1.0 : 1.0, 0, 0}, BLUE, WT);
      SignSpec ss; ss.type = "flat"; ss.text = wordsA[wi]; ss.h = 0.15; ss.w = 3.6; ss.face = "slab"; ss.weight = "bold"; ss.colour = CREAM; ss.lit = "front";  // :271
      k.s(ss, cx, y1 - 0.2, z1 + 0.03);
    }
  }
  const double BX = 0.7, BY = 8.35, BZ = UZ + 0.12;  // :285
  k.lz({BX, BY, BZ}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, 0.98, 0.98, 0.06, {0.75, 0.12, 0.12}, WT);
  k.lz({BX, BY, BZ + 0.01}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, 0.93, 0.93, 0.06, {0.96, 0.94, 0.9}, WT);
  k.lz({BX, BY - 0.05, BZ + 0.025}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, 0.72, 0.68, 0.06, {0.1, 0.12, 0.3}, WT);
  k.b(BX, BY + 0.05, BZ + 0.07, 1.16, 0.24, 0.02, {0.75, 0.12, 0.12}, WT);
  k.b(BX, BY + 0.05, BZ + 0.075, 1.11, 0.2, 0.02, {0.96, 0.94, 0.9}, WT);
  {  // :280
    SignSpec s1; s1.type = "flat"; s1.text = "BUBBA GUMP"; s1.h = 0.26; s1.w = 2.1; s1.face = "roman"; s1.weight = "bold"; s1.colour = Rgb{0.75, 0.12, 0.12}; s1.lit = "front"; s1.standoff = 0.03;
    k.s(s1, BX, BY + 0.05, BZ + 0.1);
    SignSpec s2; s2.type = "flat"; s2.text = "SHRIMP CO."; s2.h = 0.13; s2.face = "grotesque"; s2.colour = WHITE; s2.lit = "front";  // :281
    k.s(s2, BX, BY - 0.4, BZ + 0.09);
  }
  const double PZ = 3.6, Q0 = -6.4, Q1 = 3.4, FH = 1.15;  // :293
  auto fence = [&](const V3& a, const V3& b) {
    const double L = jsHypot({b[0] - a[0], b[2] - a[2]}), n = jsMax(1, jsRound(L / 1.6));
    kg.t({a[0], FH, a[2]}, {b[0], FH, b[2]}, 0.05, GREEN, MT, 4);
    kg.t({a[0], 0.15, a[2]}, {b[0], 0.15, b[2]}, 0.04, GREEN, MT, 4);
    for (int i = 0; i <= n; i++) {
      const double x = a[0] + ((b[0] - a[0]) * i) / n, z = a[2] + ((b[2] - a[2]) * i) / n;
      kg.b(x, FH / 2, z, 0.05, FH / 2, 0.05, GREEN, MT);
    }
    const double nx = (b[2] - a[2]) / L, nz = -(b[0] - a[0]) / L;
    kg.q({{{a[0], 0.17, a[2]}, {b[0], 0.17, b[2]}, {b[0], FH - 0.02, b[2]}, {a[0], FH - 0.02, a[2]}}}, {-nx, 0, -nz}, {0.62, 0.72, 0.72}, GT);
    kg.q({{{b[0], 0.17, b[2]}, {a[0], 0.17, a[2]}, {a[0], FH - 0.02, a[2]}, {b[0], FH - 0.02, b[2]}}}, {nx, 0, nz}, {0.62, 0.72, 0.72}, GT);
  };
  fence({Q0, 0, 0.2}, {Q0, 0, PZ - 0.6}); fence({Q0, 0, PZ - 0.6}, {Q0 + 0.6, 0, PZ}); fence({Q0 + 0.6, 0, PZ}, {Q1 - 0.6, 0, PZ});
  fence({Q1 - 0.6, 0, PZ}, {Q1, 0, PZ - 0.6}); fence({Q1, 0, PZ - 0.6}, {Q1, 0, 1.6});
  { const double ts[3][2] = {{-4.6, 2.4}, {-2.0, 2.4}, {0.6, 2.4}};
    for (const auto& t : ts) {
      kg.t({t[0], 0, t[1]}, {t[0], 0.72, t[1]}, 0.04, {0.2, 0.2, 0.2}, MT, 5);
      kg.b(t[0], 0.74, t[1], 0.45, 0.025, 0.45, {0.3, 0.26, 0.22}, WT);
    } }
  kg.t({4.1, 0, PZ + 0.4}, {4.1, 2.1, PZ + 0.4}, 0.05, BLUE, MT, 6);  // :318
  kg.t({5.1, 0, PZ + 0.4}, {5.1, 2.1, PZ + 0.4}, 0.05, BLUE, MT, 6);
  kg.b(4.6, 1.45, PZ + 0.4, 0.5, 0.45, 0.04, {0.95, 0.93, 0.88}, WT);
  kg.b(4.6, 2.0, PZ + 0.42, 0.55, 0.13, 0.05, {0.72, 0.12, 0.14}, WT);
  {  // :308
    SignSpec s1; s1.type = "flat"; s1.text = "PLAYERS"; s1.h = 0.12; s1.face = "slab"; s1.weight = "bold"; s1.colour = Rgb{1, 0.85, 0.3}; s1.lit = "front";
    kg.s(s1, 4.6, 2.0, PZ + 0.48);
    SignSpec s2; s2.type = "flat"; s2.text = "ARCADE & SPORTSGRILL"; s2.h = 0.05; s2.face = "grotesque"; s2.weight = "bold"; s2.colour = Rgb{0.1, 0.2, 0.5}; s2.lit = "none";  // :309
    kg.s(s2, 4.6, 1.75, PZ + 0.45);
  }
}

// pier39-fronts.ts:339
inline void seaLionSign(MeshBuilder& out, const Fit&) {
  const Kit k{out, 0};
  const Rgb BLUE{0.1, 0.3, 0.72}, GOLD{0.9, 0.68, 0.28}, DECK{0.42, 0.38, 0.33};
  auto flt = [&](double cx, double cz, double hx, double hz) {  // :344
    k.b(cx, 0.1, cz, hx - 0.1, 0.2, hz - 0.1, {0.12, 0.12, 0.12}, MT);
    k.b(cx, 0.4, cz, hx, 0.06, hz, DECK, WT);
    for (double x = cx - hx + 0.2; x <= cx + hx - 0.2; x += 0.6) k.b(x, 0.49, cz, 0.012, 0.005, hz - 0.05, {0.38, 0.33, 0.27}, WT);
  };
  flt(0, 0, 3.5, 2.7);
  { const double fs[7][2] = {{-7.6, 0}, {7.6, 0}, {-7.6, -6.2}, {0, -6.2}, {7.6, -6.2}, {-3.8, 6.0}, {3.8, 6.0}}; for (const auto& f : fs) flt(f[0], f[1], 3.5, 2.7); }
  const double R = 1.3, Y0 = 2.0, BH = 0.8;  // :352
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) k.b(sx * (R - 0.06), 1.2, sz * (R - 0.06), 0.06, 0.8, 0.06, TIMBER, WT);
  for (int f = 0; f < 4; f++) {
    const double hd = (f * M_PI) / 2;
    const double s = jsSin(hd), c = jsCos(hd);
    auto P = [&](double a, double y, double d) -> V3 { return {c * a + s * (R + d), y, -s * a + c * (R + d)}; };
    const V3 n{s, 0, c};
    k.q({{P(-R, Y0, 0.02), P(R, Y0, 0.02), P(R, Y0 + BH, 0.02), P(-R, Y0 + BH, 0.02)}}, n, BLUE, WT);
    k.q({{P(R, Y0, -0.02), P(-R, Y0, -0.02), P(-R, Y0 + BH, -0.02), P(R, Y0 + BH, -0.02)}}, {-s, 0, -c}, {0.08, 0.22, 0.55}, WT);
    for (int i = 0; i < 10; i++) {  // :362
      const double a0 = M_PI * (i / 10.0), a1 = M_PI * ((i + 1) / 10.0);
      k.q({{P(jsCos(a0) * 0.62, Y0 + BH, 0.02), P(jsCos(a0) * 0.62, Y0 + BH + jsSin(a0) * 0.42, 0.02), P(jsCos(a1) * 0.62, Y0 + BH + jsSin(a1) * 0.42, 0.02), P(jsCos(a1) * 0.62, Y0 + BH, 0.02)}}, n, BLUE, WT);
      k.q({{P(jsCos(a1) * 0.62, Y0 + BH, -0.02), P(jsCos(a1) * 0.62, Y0 + BH + jsSin(a1) * 0.42, -0.02), P(jsCos(a0) * 0.62, Y0 + BH + jsSin(a0) * 0.42, -0.02), P(jsCos(a0) * 0.62, Y0 + BH, -0.02)}}, {-s, 0, -c}, {0.08, 0.22, 0.55}, WT);
    }
    const V3 L1 = P(-R + 0.08, Y0 + 0.08, 0.03), L2 = P(R - 0.08, Y0 + 0.08, 0.03);  // :368
    k.t(L1, L2, 0.012, WHITE, WT, 4);
    const V3 ptxt = P(0, Y0 + BH + 0.12, 0.04), ntxt = P(0, Y0 + 0.4, 0.04);  // :352
    {
      SignSpec s1; s1.type = "flat"; s1.text = "PIER"; s1.h = 0.16; s1.face = "didone"; s1.weight = "bold"; s1.colour = WHITE; s1.lit = "none";
      k.s(s1, ptxt[0], ptxt[1], ptxt[2], hd);
      SignSpec s2; s2.type = "flat"; s2.text = "39"; s2.h = 0.48; s2.face = "didone"; s2.weight = "bold"; s2.colour = WHITE; s2.lit = "none";  // :354
      k.s(s2, ntxt[0], ntxt[1], ntxt[2], hd);
    }
    for (double side : {-1.0, 1.0}) {  // :374
      std::vector<V2> pts;
      for (const V2& sp : SEA_LION) pts.push_back({-side * sp[0] * 0.62, sp[1] * 0.72});
      auto Q = [&](const V2& p, double d) -> V3 { return P(side * 0.95 + p[0], Y0 + 0.06 + p[1], 0.04 + d); };
      const V2 c0 = pts[0];
      for (size_t i = 1; i < pts.size(); i++) {
        const V2 a = pts[i], b = pts[i + 1 < pts.size() ? i + 1 : 1];
        k.q({{Q(c0, 0), Q(a, 0), Q(b, 0), Q(b, 0)}}, n, GOLD, WT);
      }
    }
  }
  const double NX = 2.4, NZ = 1.6;  // :388
  for (double dx : {-0.45, 0.45}) k.b(NX + dx, 1.4, NZ, 0.05, 1.0, 0.05, TIMBER, WT);
  k.b(NX, 2.0, NZ + 0.07, 0.55, 0.62, 0.025, {0.12, 0.16, 0.42}, WT);
  { std::vector<V2> sm; for (const V2& sp : SEA_LION) sm.push_back({sp[0] * 0.3, sp[1] * 0.3}); silhouette(k, sm, NX, 2.32, NZ + 0.1, 1, 1, GOLD, WT); }
  {  // :372
    const std::pair<const char*, double> notice[3] = {{"PLEASE DON'T FEED", 1.98}, {"OR HARASS OUR", 1.84}, {"SEA LION FRIENDS", 1.7}};
    for (const auto& tn : notice) {
      SignSpec ss; ss.type = "flat"; ss.text = tn.first; ss.h = 0.07; ss.w = 0.95; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "none";
      k.s(ss, NX, tn.second, NZ + 0.11);
    }
    SignSpec s2; s2.type = "flat"; s2.text = "PIER 39"; s2.h = 0.07; s2.face = "didone"; s2.weight = "bold"; s2.colour = WHITE; s2.lit = "none";  // :375
    k.s(s2, NX, 1.52, NZ + 0.11);
  }
}

// pier39-fronts.ts:405
inline void seaLionViewing(MeshBuilder& out, const Fit& fit) {
  const Kit k{out, fit.grade.value_or(0.5)};
  const double L = 20;
  const Rgb NAVY{0.12, 0.16, 0.42}, WIRE{0.55, 0.57, 0.58};
  const double PX0 = -4.5, PX1 = 4.5, PD = 4.0;
  { const double rs[2][2] = {{-L, PX0}, {PX1, L}};
    for (const auto& r : rs) {
      const double x0 = r[0], x1 = r[1];
      rail(k, x0, x1, 0.1, 0, TIMBER, 1.1, 2.2);
      k.q({{{x0, 0.2, 0.12}, {x1, 0.2, 0.12}, {x1, 1.0, 0.12}, {x0, 1.0, 0.12}}}, {0, 0, 1}, WIRE, MT);
      k.q({{{x1, 0.2, 0.08}, {x0, 0.2, 0.08}, {x0, 1.0, 0.08}, {x1, 1.0, 0.08}}}, {0, 0, -1}, WIRE, MT);
    } }
  k.b(0, -0.12, PD / 2 + 0.1, (PX1 - PX0) / 2, 0.12, PD / 2, {0.5, 0.43, 0.35}, WT);
  k.b(0, -0.4, PD, (PX1 - PX0) / 2, 0.16, 0.12, TIMBERD, WT);
  for (double x : {PX0 + 0.2, 0.0, PX1 - 0.2}) k.t({x, -0.3, PD - 0.1}, {x, -1.45, PD - 0.1}, 0.18, {0.28, 0.24, 0.2}, WT, 8);
  for (double x : {PX0 + 0.2, PX1 - 0.2}) k.t({x, -0.3, 1.2}, {x, -1.45, 1.2}, 0.18, {0.28, 0.24, 0.2}, WT, 8);
  rail(k, PX0, PX1, PD + 0.05, 0, TIMBER, 1.1, 0.14);
  railZ(k, 0.1, PD + 0.05, PX0, 0, TIMBER, 1.1, 0.14);
  railZ(k, 0.1, PD + 0.05, PX1, 0, TIMBER, 1.1, 0.14);
  for (double x : {-2.6, 0.0, 2.6}) {
    k.t({x, 0, PD - 0.45}, {x, 1.15, PD - 0.45}, 0.06, {0.25, 0.3, 0.32}, MT, 6);
    k.b(x, 1.3, PD - 0.45, 0.13, 0.15, 0.22, {0.2, 0.36, 0.52}, MT);
    k.b(x, 1.33, PD - 0.18, 0.06, 0.06, 0.06, {0.15, 0.15, 0.15}, MT);
  }
  for (double x : {-12.0, 12.0}) {  // :432
    k.b(x, 1.6, 0.0, 0.9, 0.45, 0.03, NAVY, WT);
    for (double dx : {-0.85, 0.85}) k.b(x + dx, 0.9, 0.0, 0.04, 0.9, 0.04, TIMBERD, WT);
    SignSpec s1; s1.type = "flat"; s1.text = "SEA LIONS"; s1.h = 0.16; s1.face = "didone"; s1.weight = "bold"; s1.colour = WHITE; s1.lit = "front";  // :413
    k.s(s1, x, 1.78, -0.04, SIGN_PI);
    SignSpec s2; s2.type = "flat"; s2.text = "PIER 39 \xC2\xB7 K-DOCK \xC2\xB7 SINCE 1990"; s2.h = 0.06; s2.face = "grotesque"; s2.weight = "bold"; s2.colour = Rgb{0.9, 0.8, 0.5}; s2.lit = "none";  // :414
    k.s(s2, x, 1.5, -0.04, SIGN_PI);
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "fogHarborFront") fogHarborFront(out, f);
  else if (k == "playersBubbaFront") playersBubbaFront(out, f);
  else if (k == "seaLionSign") seaLionSign(out, f);
  else if (k == "seaLionViewing") seaLionViewing(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "fogHarborFront" || k == "playersBubbaFront" || k == "seaLionSign" || k == "seaLionViewing"; }

}  // namespace sf_lmt5_pier39_fronts_ts
}  // namespace geo
