// paris/defense-famous/engieT1.ts — TOUR ENGIE T1 (the sail), WHOLE FILE. Line-by-line; `// engieT1.ts:N` tags.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "paris_museums_enframe.hpp"

namespace geo {

using enframe::EN;

namespace engie_t1_ts {  // engieT1.ts's file-local constants and tables
// engieT1.ts:14
inline const std::array<std::array<double, 2>, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// engieT1.ts:15
inline const double GLASS = surfaceTag("glass");
// engieT1.ts:16
inline const double METAL = surfaceTag("metal");

// ---- tunables ----  engieT1.ts:19-35
inline const std::string T1_GLASS = "#a2b6c3";   // silver-blue glass with the sky in it  engieT1.ts:19
inline const std::string T1_BAND = "#d3dbe0";    // pale floor-edge band  engieT1.ts:20
inline const std::string T1_SCREEN = "#bccbd6";  // crown screen  engieT1.ts:21
inline const std::string T1_RIB = "#eef0f0";     // white crown ribs  engieT1.ts:22
inline const std::string T1_LOBBY = "#5f707a";  // engieT1.ts:23
inline const std::string T1_ROOF = "#9aa2a6";   // engieT1.ts:24
inline constexpr double T1_ROOF_H = 167;         // MNS 164-169  engieT1.ts:25
inline constexpr double T1_CROWN_H = 185;        // Wikipedia  engieT1.ts:26
inline constexpr double T1_STOREY = 4.15;        // engieT1.ts:27
inline constexpr double T1_BAND_H = 0.7;         // engieT1.ts:28
inline constexpr double T1_LOBBY_H = 8;          // engieT1.ts:29
inline constexpr double T1_K_ROOF = 0.6;         // share of the depth (along SAIL) left at the roof  engieT1.ts:30
inline constexpr double T1_K_CROWN = 0.45;       // ... at the crown screen's top  engieT1.ts:31
inline constexpr double T1_CURVE = 2.2;          // exponent of the lean: higher keeps the foot straighter  engieT1.ts:32
inline constexpr double T1_RIBS = 9;             // crown ribs round the curved side  engieT1.ts:33
// direction the curved face recedes towards the top (east, north), from the MNS roof plan  engieT1.ts:34
inline const EN SAIL{-0.301, 0.954};

// OSM way/82486329, east/north metres from its box centre, anticlockwise  engieT1.ts:37-41
inline const std::vector<EN> PLAN{{-29.2, 0.8}, {-2.8, -20.9}, {1.1, -23.6}, {6.6, -26.8}, {10.7, -28.6}, {15.4, -30.1}, {17.2, -30.4},
  {18.8, -30.4}, {20.4, -30.1}, {21.9, -29.5}, {23.4, -28.6}, {24.7, -27.3}, {25.8, -26.0}, {26.5, -24.6}, {28.2, -17.7},
  {29.0, -12.6}, {29.2, -7.5}, {29.0, -1.7}, {25.9, 30.4}, {17.2, 29.6}, {11.0, 29.8}, {7.7, 29.3}, {1.5, 27.8},
  {-1.4, 26.8}, {-6.4, 24.5}, {-11.0, 21.6}, {-13.7, 19.6}, {-15.9, 17.7}, {-18.2, 15.4}, {-20.4, 12.9}, {-24.0, 8.1}};
}  // namespace engie_t1_ts

// engieT1.ts:43 — export function engieT1(out, fit)
inline void engieT1(MeshBuilder& out, const Fit& fit) {
  using namespace engie_t1_ts;
  using namespace enframe;
  const Frame F = registerRing(PLAN, fit);  // engieT1.ts:44
  Tools T(out, F);  // engieT1.ts:45
  const auto P = [&](const V3& v) -> V3 { return F.p(v[0], v[1], v[2]); };  // engieT1.ts:46
  const double sc = fit.height > 150 && fit.height < 200 ? fit.height / 169 : 1;  // engieT1.ts:47
  const double ROOF = T1_ROOF_H * sc, CROWN = T1_CROWN_H * sc;  // engieT1.ts:48
  double d0 = PLAN[0][0] * SAIL[0] + PLAN[0][1] * SAIL[1];  // engieT1.ts:49
  for (const EN& p : PLAN) d0 = jsMin(d0, p[0] * SAIL[0] + p[1] * SAIL[1]);  // engieT1.ts:49
  // engieT1.ts:50-52
  const auto kAt = [&](double h) -> double {
    return h <= ROOF
        ? 1 - (1 - T1_K_ROOF) * std::pow(h / ROOF, T1_CURVE)
        : T1_K_ROOF - (T1_K_ROOF - T1_K_CROWN) * ((h - ROOF) / (CROWN - ROOF));
  };
  // engieT1.ts:53-56
  const auto ring = [&](double h) -> std::vector<EN> {
    const double k = kAt(h);
    std::vector<EN> out_;
    for (const EN& p : PLAN) {
      const double d = p[0] * SAIL[0] + p[1] * SAIL[1] - d0;
      out_.push_back(EN{p[0] - SAIL[0] * d * (1 - k), p[1] - SAIL[1] * d * (1 - k)});
    }
    return out_;
  };
  double ce = 0, cn = 0;  // engieT1.ts:57
  for (const EN& p : PLAN) { ce += p[0] / PLAN.size(); cn += p[1] / PLAN.size(); }  // engieT1.ts:58

  // engieT1.ts:60-68 — one shaded quad of a skin, its normal turned outward and lit by the face's angle to the sun
  const auto face = [&](const std::array<V3, 4>& q, const Rgb& col, double tag) -> void {
    const V3 a = q[0], b = q[1], c = q[2];  // engieT1.ts:61
    const V3 u{b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v{c[0] - a[0], c[1] - a[1], c[2] - a[2]};  // engieT1.ts:62
    V3 n{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};  // engieT1.ts:63
    double L = jsHypot({n[0], n[1], n[2]});  // engieT1.ts:63
    if (!(L != 0 && !std::isnan(L))) L = 1;  // engieT1.ts:63 (|| 1)
    n = V3{n[0] / L, n[1] / L, n[2] / L};  // engieT1.ts:63
    const V3 h{(a[0] + b[0]) / 2 - ce, (a[1] + b[1]) / 2 - cn, 0};  // engieT1.ts:64
    if (n[0] * h[0] + n[1] * h[1] < 0) n = V3{-n[0], -n[1], -n[2]};  // engieT1.ts:65
    const double t = 0.86 + 0.1 * (n[0] * -0.6 + n[1] * -0.8) + 0.18 * n[2];  // engieT1.ts:66
    std::array<V3, 4> pq{P(q[0]), P(q[1]), P(q[2]), P(q[3])};  // engieT1.ts:67
    out.quad(pq, F.n(n), UV, shade(col, t), tag);  // engieT1.ts:67
  };
  // engieT1.ts:69-74 — a band of the curved skin between heights lo and hi
  const auto skin = [&](double lo, double hi, const Rgb& col, double tag) -> void {
    const std::vector<EN> A = ring(lo), B = ring(hi);  // engieT1.ts:70
    for (size_t i = 0; i < A.size(); i++) {  // engieT1.ts:71
      const size_t j = (i + 1) % A.size();  // engieT1.ts:72
      face({V3{A[i][0], A[i][1], lo}, V3{A[j][0], A[j][1], lo}, V3{B[j][0], B[j][1], hi}, V3{B[i][0], B[i][1], hi}}, col, tag);  // engieT1.ts:73
    }  // engieT1.ts:74
  };

  const Rgb glass = hex(T1_GLASS), band = hex(T1_BAND);  // engieT1.ts:76
  skin(0, T1_LOBBY_H, hex(T1_LOBBY), GLASS);  // engieT1.ts:77
  for (double h = T1_LOBBY_H; h < ROOF - 0.01; h += T1_STOREY) {  // engieT1.ts:78
    const double top = jsMin(ROOF, h + T1_STOREY);  // engieT1.ts:79
    skin(h, h + T1_BAND_H, band, METAL);  // engieT1.ts:80
    skin(h + T1_BAND_H, top, glass, GLASS);  // engieT1.ts:81
  }  // engieT1.ts:82
  T.cap(ring(ROOF), ROOF, hex(T1_ROOF));  // engieT1.ts:83
  // engieT1.ts:84-92 — the crown screen: the curve carried on past the roof, open at the top, white ribs on the curved side
  skin(ROOF, CROWN, hex(T1_SCREEN), GLASS);  // engieT1.ts:85
  const std::vector<EN> R0 = ring(ROOF), R1 = ring(CROWN);  // engieT1.ts:86
  const Rgb rib = hex(T1_RIB);  // engieT1.ts:86
  std::vector<size_t> curved;  // engieT1.ts:87 — indices of the PLAN points with d > 25
  for (size_t i = 0; i < PLAN.size(); i++) {
    const double d = PLAN[i][0] * SAIL[0] + PLAN[i][1] * SAIL[1] - d0;  // engieT1.ts:87
    if (d > 25) curved.push_back(i);  // engieT1.ts:87
  }
  for (int r = 0; r < T1_RIBS; r++) {  // engieT1.ts:88
    const size_t i = curved[static_cast<size_t>(jsRound((r / (T1_RIBS - 1)) * (curved.size() - 1)))];  // engieT1.ts:89
    T.beam(V3{R0[i][0], R0[i][1], ROOF}, V3{R1[i][0], R1[i][1], CROWN}, 0.35, rib);  // engieT1.ts:89
  }  // engieT1.ts:90
  for (size_t i = 0; i < R1.size(); i++) {  // engieT1.ts:91
    const size_t j = (i + 1) % R1.size();  // engieT1.ts:92
    T.beam(V3{R1[i][0], R1[i][1], CROWN}, V3{R1[j][0], R1[j][1], CROWN}, 0.3, rib);  // engieT1.ts:92
  }  // engieT1.ts:93
}  // engieT1.ts:94

}  // namespace geo
