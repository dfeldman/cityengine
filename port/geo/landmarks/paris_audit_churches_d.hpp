// landmarks/paris/audit/churches-d.ts — basiliqueSainteJeanneDArc, notreDameDAuteuil, saintOdile, chapelleNotreDameDeCompassion. `// churches-d.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"

namespace geo {
namespace churches_d_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
constexpr double PI = 3.141592653589793;

// churches-d.ts:23 a surface of revolution about (uc, vc): profile [radius, height] from bottom to top, n sides, courses alternate in tone
inline void lathe(enframe::Tools& T, const ChurchKit& k, double uc, double vc, const std::vector<Pt2>& prof, int n, const Rgb& col, double rot = 0, double band = 0.05) {
  for (size_t s = 0; s + 1 < prof.size(); s++) {
    const double r0 = prof[s][0], h0 = prof[s][1], r1 = prof[s + 1][0], h1 = prof[s + 1][1];
    const Rgb c = band != 0 ? shade(col, s % 2 ? 1 + band : 1 - band) : col;
    for (int i = 0; i < n; i++) {
      const double a0 = rot + (double(i) / n) * PI * 2, a1 = rot + (double(i + 1) / n) * PI * 2, am = (a0 + a1) / 2;
      auto q = [&](double a, double r, double h) -> V3 { return k.P(uc + r * jsCos(a), vc + r * jsSin(a), h); };
      std::vector<V3> pts;
      if (r1 < 1e-6) pts = {q(a0, r0, h0), q(a1, r0, h0), q(am, 0, h1)};
      else pts = {q(a0, r0, h0), q(a1, r0, h0), q(a1, r1, h1), q(a0, r1, h1)};
      const double dh = h1 - h0, dr = r0 - r1;
      const EN e = k.en(jsCos(am) * std::max(dh, 0.02), jsSin(am) * std::max(dh, 0.02));
      T.poly(pts, c, {e[0], e[1], dr});
    }
  }
}
// churches-d.ts:38 a flat disc/polygon cap facing up
inline void capUV(enframe::Tools& T, const ChurchKit& k, double uc, double vc, double r, int n, double h, const Rgb& col, double rot = 0) {
  std::vector<V3> pts;
  for (int i = 0; i < n; i++) pts.push_back(k.P(uc + r * jsCos(rot + (double(i) / n) * PI * 2), vc + r * jsSin(rot + (double(i) / n) * PI * 2), h));
  T.poly(pts, col, {0, 0, 1});
}
// churches-d.ts:43 a hipped/pyramid roof over u0..u1 x v0..v1
inline void pyramid(enframe::Tools& T, const ChurchKit& k, double u0, double u1, double v0, double v1, double h0, double h1, const Rgb& col, double over = 0.3) {
  const double uc = (u0 + u1) / 2, vc = (v0 + v1) / 2, a = u0 - over, b = u1 + over, c = v0 - over, d = v1 + over;
  const V3 A = k.P(uc, vc, h1);
  struct S { V3 p, q; double nu, nv; };
  const std::array<S, 4> sides = {{{k.P(a, c, h0), k.P(b, c, h0), 0, -1}, {k.P(b, c, h0), k.P(b, d, h0), 1, 0}, {k.P(b, d, h0), k.P(a, d, h0), 0, 1}, {k.P(a, d, h0), k.P(a, c, h0), -1, 0}}};
  for (const S& s : sides) { const EN e = k.en(s.nu, s.nv); T.poly({s.p, s.q, A}, col, {e[0], e[1], 0.7}); }
}
using WinFn = std::function<void(double, double, double, double, double, double, double, double)>;
// churches-d.ts:51 a window on a wall: frame + glass, round or pointed head
inline WinFn winK(const ChurchKit& k, char kind, const Rgb& trim, const Rgb& glass) {
  return [&k, kind, trim, glass](double u, double v, double nu, double nv, double t, double y0, double w, double h) {
    auto f = [&](double t_, double y_, double w_, double h_) { return kind == 'r' ? k.round(t_, y_, w_, h_) : k.pointed(t_, y_, w_, h_); };
    k.decal(u, v, nu, nv, 0.04, f(t, y0 - 0.15, w + 0.5, h + 0.3), trim);
    k.decal(u, v, nu, nv, 0.09, f(t, y0, w, h), glass);
  };
}
// churches-d.ts:59
inline std::vector<Pt2> rectDec(double t0, double t1, double y0, double y1) { return {{t0, y0}, {t1, y0}, {t1, y1}, {t0, y1}}; }

// churches-d.ts:63 BASILIQUE SAINTE-JEANNE-D'ARC
constexpr double J_AXIS = 187.8;
constexpr double J_FRONT_U = 39.5;
constexpr double J_V0 = -10.2, J_V1 = 12.3;
constexpr double J_NAVE_U0 = -37, J_NAVE_H = 15.8;
constexpr double J_MASS_U0 = 13.5, J_MASS_U1 = 26.5, J_MASS_H = 21.8;
constexpr double J_CROWN_U = 19.5, J_CROWN_V = 1.5, J_CROWN_R = 7.2, J_CROWN_H = 28.6;
constexpr double J_FRONT_H = 16.8, J_CENTRE_H = 19.6, J_CENTRE_V0 = -4.2, J_CENTRE_V1 = 6.3;
constexpr double J_CHAMFER = 4.2;
const char* const J_STONE = "#9b978d"; const char* const J_TRIM = "#b4b0a4"; const char* const J_CONC = "#8c8b86"; const char* const J_DARK = "#2a2a2e"; const char* const J_DOOR = "#4a3b2f";
const std::vector<EN> J_OSM = {{10.3,-11},{-37.5,-17.6},{-37.8,-12.2},{-35.8,-10.4},{-35.5,-10.4},{-35.6,-6},{-35.7,-2.3},{-36.1,-2.3},{-38.2,-0.3},{-38.4,4.8},{-33.6,5.3},{-33.6,5.8},{-33.3,6.2},{-32.6,6.6},{-31.9,6.6},{-31.4,6.1},{-31.2,5.6},{-25.2,6.2},{-25.2,6.6},{-22.1,6.9},{-19.5,6.8},{-19.5,7.2},{-11.3,8.2},{-11.5,9.9},{-9.7,10.2},{-10.4,14.7},{4.5,16.9},{5.6,10.6},{16.1,12.2},{15.9,12.7},{15.8,17.6},{21.1,17.4},{21.6,14.3},{22.5,13.1},{28.6,14},{29.2,9.2},{36.7,10.3},{38.4,-2.1},{34.7,-2.7},{31,-3.3},{31.7,-8.1}};

// churches-d.ts:122 NOTRE-DAME-D'AUTEUIL
constexpr double A_AXIS = -32.6;
constexpr double A_U0 = -26, A_UF = 28;
constexpr double A_NV0 = -5.6, A_NV1 = 6.9;
constexpr double A_AV0 = -11.6, A_AV1 = 12.9;
constexpr double A_EAVE = 19.8, A_RIDGE = 25.2, A_AEAVE = 12.6, A_ACLR = 15.8;
constexpr double A_TR_U0 = 1.5, A_TR_U1 = 14;
constexpr double A_TW_U0 = 19.8, A_TW_V0 = -3.4, A_TW_V1 = 4.8, A_TW_H1 = 27, A_TW_H2 = 34.5, A_SPIRE_TOP = 56.4;
constexpr double A_PORCH_D = 3.2, A_PORCH_H = 8.4;
const char* const A_STONE = "#d3c6a3"; const char* const A_TRIM = "#e2d8bb"; const char* const A_ROOF = "#5a5d66"; const char* const A_GLASS = "#33394a"; const char* const A_SPIRE = "#b6ae96"; const char* const A_DARK = "#26272c";
const std::vector<EN> A_OSM = {{17.2,-24.8},{20.6,-19.4},{21.8,-18.1},{23.6,-18.5},{25.2,-18.2},{26.6,-17.2},{27.5,-15.8},{27.7,-14.1},{27.4,-12.5},{26.4,-11.2},{27.1,-9.5},{30.3,-4},{15.6,5.3},{3.4,12.9},{2.1,10.8},{-20,24.8},{-22.1,21.5},{-28.9,12.2},{-30.3,8.5},{-17.4,0.4},{-8.2,-5.5},{-9.6,-7.6},{-5.4,-10.3},{11.7,-21.2}};

// churches-d.ts:211 SAINTE-ODILE
constexpr double O_AXIS = -30;
constexpr double O_U0 = -34, O_NU0 = -4, O_FU = 43.5;
constexpr double O_V0 = -4.5, O_V1 = 9.5;
constexpr double O_WALL_H = 16.4, O_CREST_H = 17.6;
constexpr double O_DOMES[3] = {2, 17.5, 33};
constexpr double O_DOME_R = 6.4, O_DRUM_H = 20.6, O_DOME_H = 25.8;
constexpr double O_TW_U = 43.6, O_TW_V = -6.0, O_TW_R0 = 4.9, O_TW_H = 72.5;
const char* const O_BRICK = "#a8705a"; const char* const O_TRIM = "#c69a7c"; const char* const O_GREEN = "#6f917f"; const char* const O_GLASS = "#3a3f4c"; const char* const O_DARK = "#24201f"; const char* const O_RELIEF = "#cfae94";
const std::vector<EN> O_OSM = {{-40.5,18.4},{-36.7,18.3},{-18.8,4},{-16.1,2.3},{-7.7,-2.5},{-5.6,-5},{-6,-6.8},{-5.5,-9.3},{-4.2,-11.1},{-2.3,-12.3},{0.5,-12.5},{2.5,-11.7},{4,-10.2},{7.4,-12.2},{7.1,-14.3},{7.3,-16.2},{9,-18.5},{10.9,-19.5},{12.3,-19.8},{14.1,-19.6},{16,-18.6},{17,-17.6},{20.5,-19.4},{20,-21.8},{20.5,-23.7},{21.6,-25.4},{22.7,-26.3},{24.1,-26.9},{25.6,-27.1},{27,-26.9},{28.4,-26.2},{29.6,-25.3},{30.3,-24.3},{31.4,-24.4},{33.4,-24.8},{33.1,-26.8},{34,-28.7},{35.8,-29.8},{38.3,-29.6},{39.3,-28.3},{40.2,-26},{41.1,-20.5},{41.9,-15},{42.2,-13.5},{39.9,-12.5},{38.2,-11.3},{37.6,-11.2},{25.6,-4.4},{23.8,-2.1},{22.8,-2.9},{14.9,1.6},{14.8,2.9},{12.9,4},{11.9,3.3},{-0.7,10.2},{-34.5,29.8},{-42.2,28.3}};

// churches-d.ts:278 CHAPELLE NOTRE-DAME-DE-COMPASSION
constexpr double C_AXIS = -120;
constexpr double C_CROSS = 4.6;
constexpr double C_ARM_L = 9.2, C_ARM_HW = 3.7;
constexpr double C_EAVE = 6.4, C_RIDGE = 9.6, C_CROSS_H = 10.8;
const char* const C_STONE = "#c4b690"; const char* const C_TRIM = "#d6cba9"; const char* const C_ROOF = "#6a6d72"; const char* const C_GLASS = "#2b3140"; const char* const C_DARK = "#23201f";
const std::vector<EN> C_OSM = {{6,-6.5},{8.6,-5.4},{7.7,-4.6},{9.4,-3.2},{8.5,-2.4},{5.4,-0.3},{5.5,0.4},{6.9,2.1},{8,2.8},{7,3.6},{3.3,6.1},{2.6,7.2},{1.8,6.3},{0.6,4.4},{0,4.3},{-1.3,5.3},{-2.2,6.1},{-3.8,5.5},{-4.5,5.9},{-4.5,7},{-6.2,8.4},{-7.9,8.4},{-9.4,6.6},{-9.3,5},{-7.6,3.4},{-6.4,2.9},{-5.9,1.5},{-5.7,0.2},{-4.2,-0.4},{-5.6,-2.8},{-6.7,-3.5},{-5.7,-4.4},{-2.2,-6.9},{-1.5,-8},{-0.7,-7},{0.5,-5.2},{1.4,-5.1},{4.2,-7.5},{4.9,-8.4},{5.7,-7.5}};
}  // namespace churches_d_ts

// churches-d.ts:73
inline void basiliqueSainteJeanneDArc(MeshBuilder& out, const Fit& fit) {
  using namespace churches_d_ts;
  const enframe::Frame F = enframe::registerRing(J_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-d.ts:74
  const Rgb stone = hex(J_STONE), trim = hex(J_TRIM), conc = hex(J_CONC), dark = hex(J_DARK), door = hex(J_DOOR);   // churches-d.ts:75
  const ChurchKit k(J_AXIS, T, conc, stone, trim, 8, 0.5, 0.25);   // churches-d.ts:76
  const WinFn lanc = winK(k, 'p', trim, dark);   // churches-d.ts:78
  const double vc = (J_V0 + J_V1) / 2;   // churches-d.ts:79
  auto poly = [&](const std::vector<EN>& pts, double y0, double y1, const Rgb& col, const std::optional<Rgb>& top, double m) {   // churches-d.ts:80
    std::vector<EN> r;
    for (const EN& uv : pts) r.push_back(k.en(uv[0], uv[1]));
    T.prism(r, y0, y1, col, top, m);
  };
  // nave: a plain flat-roofed concrete box with tall slit windows between shallow piers   // churches-d.ts:81
  const double NV0 = J_V0 + 0.3, NV1 = J_V1 - 0.3;   // churches-d.ts:82
  k.solid(J_NAVE_U0, J_MASS_U0 + 0.5, NV0, NV1, 0, J_NAVE_H, conc, shade(conc, 0.9), 3);   // churches-d.ts:83
  k.cornice(J_NAVE_U0, J_MASS_U0 + 0.5, NV0, NV1, J_NAVE_H, 0.7, 0.3);   // churches-d.ts:84
  for (double u = J_NAVE_U0 + 4; u < J_MASS_U0 - 2; u += 6) for (const std::array<double, 2>& vs : {std::array<double, 2>{NV0, -1}, std::array<double, 2>{NV1, 1}}) {   // churches-d.ts:85
    const double v = vs[0], s = vs[1];
    k.solid(u - 0.45, u + 0.45, s > 0 ? v - 0.05 : v - 0.45, s > 0 ? v + 0.45 : v + 0.05, 0, J_NAVE_H, shade(conc, 1.05), trim, 1);   // churches-d.ts:86 piers
    lanc(u + 3, v, 0, s, 0, 4.2, 1.5, 8.6);   // churches-d.ts:87
  }
  k.solid(J_NAVE_U0 - 0.3, J_NAVE_U0 + 0.1, NV0 + 3, NV1 - 3, 3, 12.5, conc, conc, 2);   // churches-d.ts:89 east end
  // the crossing mass and its octagonal crown   // churches-d.ts:90
  k.solid(J_MASS_U0, J_MASS_U1, J_V0, J_V1, 0, J_MASS_H, stone, trim, 2.4);   // churches-d.ts:91
  k.cornice(J_MASS_U0, J_MASS_U1, J_V0, J_V1, J_MASS_H, 0.7, 0.3);   // churches-d.ts:92
  for (const std::array<double, 5>& f : {std::array<double, 5>{J_MASS_U0, vc, -1, 0, 8}, std::array<double, 5>{J_MASS_U1, vc, 1, 0, 8}}) { const double u = f[0], v = f[1], nu = f[2], nv = f[3], w = f[4]; lanc(u, v, nu, nv, -w, 9, 1.4, 8); lanc(u, v, nu, nv, w, 9, 1.4, 8); }   // churches-d.ts:93
  for (const std::array<double, 2>& vs : {std::array<double, 2>{J_V0, -1}, std::array<double, 2>{J_V1, 1}}) for (double u = J_MASS_U0 + 3; u < J_MASS_U1 - 2; u += 4.2) lanc(u, vs[0], 0, vs[1], 0, 11, 1.3, 7);   // churches-d.ts:94
  lathe(T, k, J_CROWN_U, J_CROWN_V, {{J_CROWN_R, J_MASS_H - 0.2}, {J_CROWN_R, J_CROWN_H - 0.7}, {J_CROWN_R + 0.35, J_CROWN_H - 0.7}, {J_CROWN_R + 0.35, J_CROWN_H}, {J_CROWN_R - 0.5, J_CROWN_H}}, 8, stone, 0.3927, 0.03);   // churches-d.ts:95
  capUV(T, k, J_CROWN_U, J_CROWN_V, J_CROWN_R - 0.5, 8, J_CROWN_H, shade(conc, 0.9), 0.3927);   // churches-d.ts:96
  for (int i = 0; i < 8; i++) {   // churches-d.ts:97 tall slits round the crown
    const double a = 0.3927 + ((i + 0.5) / 8) * PI * 2, r = J_CROWN_R * 0.93;   // churches-d.ts:98
    for (const double d : {-0.5, 0.5}) k.decal(J_CROWN_U + r * jsCos(a), J_CROWN_V + r * jsSin(a), jsCos(a), jsSin(a), 0.1, rectDec(d - 0.2, d + 0.2, J_MASS_H + 1.2, J_CROWN_H - 1.6), dark);   // churches-d.ts:99
  }
  // the front: canted flank towers, a taller central block, a great pointed portal   // churches-d.ts:101
  const double FU = J_FRONT_U, c = J_CHAMFER;   // churches-d.ts:102
  poly({{J_MASS_U1 - 0.5, J_V0}, {FU - c, J_V0}, {FU, J_V0 + c}, {FU, J_V1 - c}, {FU - c, J_V1}, {J_MASS_U1 - 0.5, J_V1}}, 0, J_FRONT_H, stone, trim, 2.4);   // churches-d.ts:103
  k.cornice(J_MASS_U1 - 0.5, FU - c + 0.3, J_V0, J_V1, J_FRONT_H, 0.6, 0.25);   // churches-d.ts:104
  k.solid(J_MASS_U1 - 0.5, FU + 0.4, J_CENTRE_V0, J_CENTRE_V1, J_FRONT_H - 1, J_CENTRE_H, stone, trim, 2.4);   // churches-d.ts:105
  k.cornice(J_MASS_U1 - 0.5, FU + 0.4, J_CENTRE_V0, J_CENTRE_V1, J_CENTRE_H, 0.7, 0.3);   // churches-d.ts:106
  const double fcv = (J_CENTRE_V0 + J_CENTRE_V1) / 2;   // churches-d.ts:107
  // stepped ribs up the canted corners   // churches-d.ts:108
  for (int s : {-1, 1}) for (int i = 0; i < 4; i++) {   // churches-d.ts:109
    const double vv = s > 0 ? J_V1 - c * 0.5 : J_V0 + c * 0.5;   // churches-d.ts:110
    k.solid(FU - c * 0.5 - 0.5, FU - c * 0.5 + 0.5, vv - 0.4 * s - 0.5, vv - 0.4 * s + 0.5, 2 + i * 3.6, 2.3 + i * 3.6, trim, trim, 0);   // churches-d.ts:111
  }
  // portal: pointed arch (width 6.6, 10.6 high) with a darker reveal and door   // churches-d.ts:113
  k.decal(FU + 0.4, fcv, 1, 0, 0.05, k.pointed(0, 0, 7.6, 11.4), shade(trim, 0.9));   // churches-d.ts:114
  k.decal(FU + 0.4, fcv, 1, 0, 0.1, k.pointed(0, 0, 6.4, 10.4), dark);   // churches-d.ts:115
  k.decal(FU + 0.4, fcv, 1, 0, 0.14, k.pointed(0, 0, 3.8, 6), door);   // churches-d.ts:116
  // flank windows: tall narrow lancets, two a side; the central block gets a grid of small slit windows   // churches-d.ts:117
  for (int s : {-1, 1}) {   // churches-d.ts:118
    const double v = s > 0 ? J_V1 - c - 0.8 : J_V0 + c + 0.8;   // churches-d.ts:119
    for (const double d : {-2.0, 2.0}) lanc(FU - c + 0.1 + 0 * d, s > 0 ? J_V1 - c + 0.1 : J_V0 + c - 0.1, 0, s, d * 0.0 + (d > 0 ? 1.3 : -1.3), 3.6, 1.1, 8.6);   // churches-d.ts:120
    lanc(FU - 0.05 - 0, v, 1, 0, 0, 3.4, 1.2, 8.4);   // churches-d.ts:121
  }
  for (int r = 0; r < 3; r++) for (int q = -2; q <= 2; q++) if (!(r == 0 && std::fabs(double(q)) < 2)) k.decal(FU + 0.42, fcv, 1, 0, 0.1, rectDec(q * 1.5 - 0.3, q * 1.5 + 0.3, 11.2 + r * 2.4, 12.6 + r * 2.4), dark);   // churches-d.ts:123
}

// churches-d.ts:138
inline void notreDameDAuteuil(MeshBuilder& out, const Fit& fit) {
  using namespace churches_d_ts;
  const enframe::Frame F = enframe::registerRing(A_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-d.ts:139
  const Rgb stone = hex(A_STONE), trim = hex(A_TRIM), roofC = hex(A_ROOF), glass = hex(A_GLASS), spireC = hex(A_SPIRE), dark = hex(A_DARK);   // churches-d.ts:140
  const ChurchKit k(A_AXIS, T, roofC, stone, trim, 16, 0.55, 0.28);   // churches-d.ts:141
  const WinFn win = winK(k, 'r', trim, glass);   // churches-d.ts:143
  const double nc = (A_NV0 + A_NV1) / 2, nh = (A_NV1 - A_NV0) / 2;   // churches-d.ts:144
  const double tvc = (A_TW_V0 + A_TW_V1) / 2, thv = (A_TW_V1 - A_TW_V0) / 2, tuc = (A_TW_U0 + A_UF) / 2, thu = (A_UF - A_TW_U0) / 2;   // churches-d.ts:145
  // aisles: front stretch full width, rear stretch narrower; lean-to slate against the nave wall   // churches-d.ts:146
  for (const std::array<double, 4>& f : {std::array<double, 4>{A_AV0, A_NV0, -1, -9.1}, std::array<double, 4>{A_NV1, A_AV1, 1, 10.1}}) {   // churches-d.ts:147
    const double va = f[0], vb = f[1], s = f[2], vrear = f[3];
    k.solid(A_TR_U0, A_UF, va, vb, 0, A_AEAVE, stone, std::nullopt, 3);   // churches-d.ts:148
    const double vr = s > 0 ? vrear : vrear;   // churches-d.ts:149
    k.solid(A_U0 + 4, A_TR_U0 + 0.2, s > 0 ? vb : vr, s > 0 ? vr : vb, 0, A_AEAVE, stone, std::nullopt, 3);   // churches-d.ts:150
    const double vo = s > 0 ? vb : va, vi = s > 0 ? va : vb;   // churches-d.ts:151
    { const EN e = k.en(0, s); T.poly({k.P(A_U0 + 3.7, (s > 0 ? vr : vr) + s * 0.3, A_AEAVE - 0.2), k.P(A_UF - 0.2, vo + s * 0.35, A_AEAVE - 0.2), k.P(A_UF - 0.2, vi, A_ACLR), k.P(A_U0 + 3.7, vi, A_ACLR)}, roofC, {e[0], e[1], 0.8}); }   // churches-d.ts:152
    k.cornice(A_TR_U0, A_UF, s > 0 ? vb - 0.1 : va, s > 0 ? vb : va + 0.1, A_AEAVE, 0.5, 0.25);   // churches-d.ts:153
    for (double u = A_TR_U1 + 3; u < A_UF - 3; u += 4.6) win(u, vo, 0, s, 0, 3.6, 1.7, 5.6);   // churches-d.ts:154
    for (double u = A_TR_U1 + 5.3; u < A_UF - 2; u += 4.6) k.solid(u - 0.4, u + 0.4, s > 0 ? vb - 0.1 : va - 0.7, s > 0 ? vb + 0.7 : va + 0.1, 0, A_AEAVE, shade(stone, 0.97), trim, 1);   // churches-d.ts:155
  }
  // nave: clerestory and one long slate gable   // churches-d.ts:157
  k.solid(A_U0, A_UF, A_NV0, A_NV1, A_ACLR - 0.6, A_EAVE, stone, std::nullopt, 3);   // churches-d.ts:158
  k.solid(A_U0 + 4, A_UF, A_NV0, A_NV1, 0, A_ACLR, stone, std::nullopt, 3);   // churches-d.ts:159
  k.cornice(A_U0, A_UF, A_NV0, A_NV1, A_EAVE, 0.55, 0.3);   // churches-d.ts:160
  k.ridge('u', A_U0, A_UF - 0.4, nc, nh + 0.3, A_EAVE, A_RIDGE);   // churches-d.ts:161
  k.gable('u', A_U0 - 0.1, nc, nh + 0.3, A_EAVE, A_RIDGE, -1);   // churches-d.ts:162
  for (double u = A_U0 + 3; u < A_UF - 3; u += 4.6) if (u < A_TR_U0 - 1.5 || u > A_TR_U1 + 1.5) for (const std::array<double, 2>& vs : {std::array<double, 2>{A_NV0, -1}, std::array<double, 2>{A_NV1, 1}}) win(u, vs[0], 0, vs[1], 0, 14.4, 1.5, 4.2);   // churches-d.ts:163
  // transept: a gabled arm across, round windows in the ends   // churches-d.ts:164
  k.solid(A_TR_U0, A_TR_U1, A_AV0, A_AV1, 0, A_EAVE, stone, std::nullopt, 3);   // churches-d.ts:165
  k.cornice(A_TR_U0, A_TR_U1, A_AV0, A_AV1, A_EAVE, 0.55, 0.3);   // churches-d.ts:166
  const double tc = (A_TR_U0 + A_TR_U1) / 2, th = (A_TR_U1 - A_TR_U0) / 2;   // churches-d.ts:167 (cv unused)
  k.ridge('v', A_AV0, A_AV1, tc, th + 0.3, A_EAVE, A_RIDGE - 0.4);   // churches-d.ts:168
  k.gable('v', A_AV0 - 0.3, tc, th + 0.3, A_EAVE, A_RIDGE - 0.4, -1); k.gable('v', A_AV1 + 0.3, tc, th + 0.3, A_EAVE, A_RIDGE - 0.4, 1);   // churches-d.ts:169
  for (const std::array<double, 2>& vs : {std::array<double, 2>{A_AV0, -1}, std::array<double, 2>{A_AV1, 1}}) { const double v = vs[0], s = vs[1]; win(tc, v, 0, s, 0, 5.5, 2.2, 7.2); k.decal(tc, v, 0, s, 0.08, k.disc(0, 17.2, 1.5), glass); win(tc - 4, v, 0, s, 0, 4, 1.3, 5); win(tc + 4, v, 0, s, 0, 4, 1.3, 5); }   // churches-d.ts:170
  // chevet: a low semicircular apse   // churches-d.ts:172
  k.solid(A_U0 - 3, A_U0 + 4.5, A_NV0 + 0.8, A_NV1 - 0.8, 0, 13.4, stone, trim, 3);   // churches-d.ts:173
  lathe(T, k, A_U0 - 3, nc, {{nh - 0.8, 0}, {nh - 0.8, 13.4}, {nh + 0.1, 13.4}, {nh + 0.1, 14}, {0, 19.5}}, 10, stone, PI / 2 + 0.1, 0.0);   // churches-d.ts:174
  // front: gable, aisle ends, the tower over a gabled porch   // churches-d.ts:175
  k.gable('u', A_UF, nc, nh + 0.3, A_EAVE, A_RIDGE, 1);   // churches-d.ts:176
  k.solid(A_UF - 0.2, A_UF + 0.35, A_AV0, A_AV1, 0, A_AEAVE + 0.5, shade(stone, 1.02), trim, 2);   // churches-d.ts:177
  k.solid(A_UF - 0.2, A_UF + 0.3, A_NV0, A_NV1, A_AEAVE, A_EAVE, stone, trim, 2.4);   // churches-d.ts:178
  for (int s : {-1, 1}) { const double v = s > 0 ? (A_NV1 + A_AV1) / 2 : (A_NV0 + A_AV0) / 2; win(A_UF + 0.35, v, 1, 0, 0, 3.6, 1.8, 5.8); win(A_UF + 0.35, nc + s * 3.8, 1, 0, 0, 12.5, 1.1, 4.4); }   // churches-d.ts:179
  // porch   // churches-d.ts:180
  const double pc = tvc, pu1 = A_UF + A_PORCH_D;   // churches-d.ts:181
  k.solid(A_UF, pu1, pc - 2.8, pc + 2.8, 0, A_PORCH_H, shade(stone, 1.03), trim, 1.4);   // churches-d.ts:182
  k.ridge('u', A_UF, pu1 + 0.2, pc, 3.1, A_PORCH_H, A_PORCH_H + 2.4, 0.3);   // churches-d.ts:183
  k.gable('u', pu1 + 0.25, pc, 3.1, A_PORCH_H, A_PORCH_H + 2.4, 1, trim);   // churches-d.ts:184
  k.decal(pu1 + 0.02, pc, 1, 0, 0.05, k.round(0, 0, 3.4, 5.6), shade(trim, 0.9)); k.decal(pu1 + 0.02, pc, 1, 0, 0.1, k.round(0, 0, 2.6, 5), hex("#3a2a20"));   // churches-d.ts:185
  for (int s : {-1, 1}) { k.solid(pu1 - 0.1, pu1 + 0.55, pc + s * 2.6 - 0.4, pc + s * 2.6 + 0.4, 0, A_PORCH_H - 0.6, trim, trim, 0.5); }   // churches-d.ts:186
  for (int i = 0; i < 3; i++) k.solid(pu1 + 0.1 + i * 0.4, pu1 + 0.5 + i * 0.4, pc - 2.2 - i * 0.2, pc + 2.2 + i * 0.2, 0, 0.5 - i * 0.16, stone, trim, 0);   // churches-d.ts:187
  // tower: shaft, belfry, cornice, ogival scaled spire with corner pinnacles   // churches-d.ts:188
  k.solid(A_TW_U0, A_UF + 0.4, A_TW_V0, A_TW_V1, A_EAVE - 3, A_TW_H1, stone, trim, 2.4);   // churches-d.ts:189
  k.cornice(A_TW_U0, A_UF + 0.4, A_TW_V0, A_TW_V1, A_TW_H1, 0.7, 0.28);   // churches-d.ts:190
  k.solid(A_TW_U0 + 0.6, A_UF - 0.2, A_TW_V0 + 0.6, A_TW_V1 - 0.6, A_TW_H1, A_TW_H2, shade(stone, 1.02), trim, 2);   // churches-d.ts:191
  k.cornice(A_TW_U0 + 0.6, A_UF - 0.2, A_TW_V0 + 0.6, A_TW_V1 - 0.6, A_TW_H2, 0.6, 0.25);   // churches-d.ts:192
  for (const std::array<double, 5>& f : {std::array<double, 5>{A_UF - 0.2, tvc, 1, 0, thv - 0.6}, std::array<double, 5>{A_TW_U0 + 0.6, tvc, -1, 0, thv - 0.6}, std::array<double, 5>{tuc, A_TW_V0 + 0.6, 0, -1, thu - 0.6}, std::array<double, 5>{tuc, A_TW_V1 - 0.6, 0, 1, thu - 0.6}}) {   // churches-d.ts:193
    const double u = f[0], v = f[1], nu = f[2], nv = f[3], half = f[4];
    for (const double t : {-half * 0.4, half * 0.4}) { k.decal(u, v, nu, nv, 0.04, k.round(t, A_TW_H1 + 0.9, half * 0.62, 5.8), trim); k.decal(u, v, nu, nv, 0.09, k.round(t, A_TW_H1 + 1.1, half * 0.42, 5.4), dark); }   // churches-d.ts:194
  }
  const double fu = A_UF + 0.4;   // churches-d.ts:196
  k.decal(fu, tvc, 1, 0, 0.06, k.disc(0, 21.6, 1.35), trim); k.decal(fu, tvc, 1, 0, 0.1, k.disc(0, 21.6, 1.1), hex("#ece6d0"));   // churches-d.ts:197
  k.decal(fu, tvc, 1, 0, 0.14, rectDec(-0.06, 0.06, 21.6, 22.5), dark);   // churches-d.ts:198
  win(fu, tvc, 1, 0, -1.9, 14.6, 1.0, 3.6); win(fu, tvc, 1, 0, 1.9, 14.6, 1.0, 3.6);   // churches-d.ts:199
  win(fu, tvc, 1, 0, 0, 9.8, 1.5, 3.6);   // churches-d.ts:200
  // spire: eight-sided ogive, scaled; its drum and lucarnes   // churches-d.ts:201
  const double SU = tuc, SV = tvc;   // churches-d.ts:202
  lathe(T, k, SU, SV, {{4.2, A_TW_H2}, {4.5, A_TW_H2 + 1.4}, {4.7, A_TW_H2 + 4.5}, {4.55, A_TW_H2 + 8}, {3.9, A_TW_H2 + 11.5}, {2.9, A_TW_H2 + 15}, {1.8, A_TW_H2 + 18.2}, {0.9, A_TW_H2 + 20.3}, {0.25, A_TW_H2 + 21.6}, {0, A_SPIRE_TOP}}, 8, spireC, 0.3927, 0.045);   // churches-d.ts:203
  for (const std::array<double, 2>& uv : {std::array<double, 2>{A_TW_U0 + 0.5, A_TW_V0 + 0.5}, std::array<double, 2>{A_UF - 0.6, A_TW_V0 + 0.5}, std::array<double, 2>{A_TW_U0 + 0.5, A_TW_V1 - 0.5}, std::array<double, 2>{A_UF - 0.6, A_TW_V1 - 0.5}}) {   // churches-d.ts:204
    const double u = uv[0], v = uv[1];
    k.solid(u - 0.4, u + 0.4, v - 0.4, v + 0.4, A_TW_H2, A_TW_H2 + 1.6, stone, trim, 1);   // churches-d.ts:205
    pyramid(T, k, u - 0.4, u + 0.4, v - 0.4, v + 0.4, A_TW_H2 + 1.6, A_TW_H2 + 3.6, spireC, 0.1);   // churches-d.ts:206
  }
}

// churches-d.ts:220
inline void saintOdile(MeshBuilder& out, const Fit& fit) {
  using namespace churches_d_ts;
  const enframe::Frame F = enframe::registerRing(O_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-d.ts:221
  const Rgb brick = hex(O_BRICK), trim = hex(O_TRIM), green = hex(O_GREEN), glass = hex(O_GLASS), dark = hex(O_DARK), relief = hex(O_RELIEF);   // churches-d.ts:222
  const ChurchKit k(O_AXIS, T, green, brick, trim, 16, 0.5, 0.25);   // churches-d.ts:223
  const WinFn win = winK(k, 'r', trim, glass);   // churches-d.ts:225
  const double nc = (O_V0 + O_V1) / 2;   // churches-d.ts:226
  // nave: brick walls, tall arched window groups of vertical blades under each dome, a crenellated crest   // churches-d.ts:227
  k.solid(O_NU0, O_FU, O_V0, O_V1, 0, O_WALL_H, brick, shade(brick, 0.9), 3);   // churches-d.ts:228
  k.cornice(O_NU0, O_FU, O_V0, O_V1, O_CREST_H - 0.6, 0.6, 0.3);   // churches-d.ts:229
  for (const std::array<double, 2>& vs : {std::array<double, 2>{O_V0, -1}, std::array<double, 2>{O_V1, 1}}) {   // churches-d.ts:230
    const double v = vs[0], s = vs[1];
    for (double u = O_NU0 + 0.6; u < O_FU - 0.6; u += 1.9) k.solid(u, u + 1.0, s > 0 ? v - 0.3 : v - 0.1, s > 0 ? v + 0.1 : v + 0.3, O_CREST_H - 0.6, O_CREST_H + 0.5, brick, trim, 0);   // churches-d.ts:231 merlons
    for (const double du : O_DOMES) {   // churches-d.ts:232
      k.decal(du, v, 0, s, 0.04, k.round(0, 1.2, 8.6, 13.6), shade(trim, 0.95));   // churches-d.ts:233
      k.decal(du, v, 0, s, 0.08, k.round(0, 1.4, 8.0, 13.2), shade(brick, 0.82));   // churches-d.ts:234
      for (int i = -3; i <= 3; i++) k.decal(du, v, 0, s, 0.12, k.round(i * 1.05, 2.2, 0.7, 8.8 - std::fabs(double(i)) * 0.9), glass);   // churches-d.ts:235
    }
    for (const double u : {(O_DOMES[0] + O_DOMES[1]) / 2, (O_DOMES[1] + O_DOMES[2]) / 2, O_NU0 + 0.4}) k.solid(u - 0.5, u + 0.5, s > 0 ? v - 0.1 : v - 0.9, s > 0 ? v + 0.9 : v + 0.1, 0, O_WALL_H, shade(brick, 1.04), trim, 1);   // churches-d.ts:237 piers
  }
  // domes on drums   // churches-d.ts:239
  for (const double du : O_DOMES) {   // churches-d.ts:240
    lathe(T, k, du, nc, {{O_DOME_R, O_WALL_H - 0.2}, {O_DOME_R, O_DRUM_H - 0.4}, {O_DOME_R + 0.4, O_DRUM_H - 0.4}, {O_DOME_R + 0.4, O_DRUM_H}}, 16, brick, 0, 0.03);   // churches-d.ts:241
    lathe(T, k, du, nc, {{O_DOME_R + 0.2, O_DRUM_H}, {O_DOME_R - 0.4, O_DRUM_H + 0.3}, {O_DOME_R - 1.4, O_DRUM_H + 1.6}, {O_DOME_R - 2.8, O_DRUM_H + 3.2}, {O_DOME_R - 4.6, O_DRUM_H + 4.5}, {1.0, O_DOME_H}, {0, O_DOME_H + 0.4}}, 16, green, 0, 0.0);   // churches-d.ts:242
    for (int i = 0; i < 16; i += 1) { const double a = ((i + 0.5) / 16) * PI * 2; k.decal(du + O_DOME_R * jsCos(a), nc + O_DOME_R * jsSin(a), jsCos(a), jsSin(a), 0.12, k.round(0, O_WALL_H + 0.8, 0.8, 2.4), dark); }   // churches-d.ts:243
  }
  // choir (hipped green roof), a lower apse annex behind it   // churches-d.ts:245
  const double CV0 = nc - 6, CV1 = nc + 6;   // churches-d.ts:246
  k.solid(-14, O_NU0 + 0.4, CV0, CV1, 0, 15.8, brick, std::nullopt, 3); k.cornice(-14, O_NU0 + 0.4, CV0, CV1, 15.8, 0.5, 0.25);   // churches-d.ts:247
  k.ridge('u', -14, O_NU0 + 0.4, nc, 6.2, 15.8, 19.4, 0.4);   // churches-d.ts:248
  k.gable('u', -14.2, nc, 6.2, 15.8, 19.4, -1);   // churches-d.ts:249
  lathe(T, k, -14, nc, {{5.9, 0}, {5.9, 12.6}, {6.3, 12.8}, {4.6, 14.6}, {0, 16.6}}, 12, brick, 0, 0.02);   // churches-d.ts:250
  k.solid(O_U0, -14, nc - 5, nc + 5, 0, 8, shade(brick, 0.97), std::nullopt, 3); k.cornice(O_U0, -14, nc - 5, nc + 5, 8, 0.45, 0.25);   // churches-d.ts:251
  k.ridge('u', O_U0, -14, nc, 5, 8, 10.2, 0.3); k.gable('u', O_U0 - 0.2, nc, 5, 8, 10.2, -1);   // churches-d.ts:252
  for (double u = O_U0 + 3; u < -16; u += 4.2) for (int s : {-1, 1}) win(u, nc + s * 5, 0, s, 0, 2.4, 1.2, 3.8);   // churches-d.ts:253
  // front: crenellated bay, a deep round portal with the relief tympanum   // churches-d.ts:254
  k.solid(O_FU - 0.1, O_FU + 0.5, O_V0 + 0.3, O_V1 - 0.3, 0, O_CREST_H, shade(brick, 1.03), trim, 2);   // churches-d.ts:255
  k.decal(O_FU + 0.5, nc + 2, 1, 0, 0.05, k.round(0, 0, 8.4, 12.8), shade(trim, 0.92)); k.decal(O_FU + 0.5, nc + 2, 1, 0, 0.1, k.round(0, 0, 7.2, 11.6), relief);   // churches-d.ts:256
  k.decal(O_FU + 0.5, nc + 2, 1, 0, 0.14, k.round(0, 0, 3.8, 5.0), dark); k.decal(O_FU + 0.5, nc + 2, 1, 0, 0.16, k.round(0, 0, 3.0, 4.4), hex("#2b2c30"));   // churches-d.ts:257
  for (int s : {-1, 1}) for (int i = 0; i < 3; i++) k.decal(O_FU + 0.5, nc + 2, 1, 0, 0.18, rectDec(s * 2.8 - 0.4 + i * 0.0, s * 2.8 + 0.4, 5.6 + i * 1.6, 6.8 + i * 1.6), shade(relief, 0.8));   // churches-d.ts:258
  for (int i = 0; i < 3; i++) k.solid(O_FU + 0.5 + i * 0.4, O_FU + 0.9 + i * 0.4, nc + 2 - 2.2 - i * 0.3, nc + 2 + 2.2 + i * 0.3, 0, 0.45 - i * 0.14, trim, trim, 0);   // churches-d.ts:259
  // the tower: round, tapering, vertical blades of slit lights in the top third, a lantern   // churches-d.ts:260
  const double TU = O_TW_U, TV = O_TW_V, R0 = O_TW_R0;   // churches-d.ts:261
  std::vector<Pt2> tp;   // churches-d.ts:262
  for (double h = 0; h <= 60; h += 4) tp.push_back({R0 - (R0 - 3.7) * (h / 60), h});   // churches-d.ts:263
  tp.push_back({3.55, 68}); tp.push_back({3.55, 68.4}); tp.push_back({3.95, 68.4}); tp.push_back({3.95, 69.2}); tp.push_back({3.3, 69.2}); tp.push_back({2.2, 70.6}); tp.push_back({1.0, 71.8}); tp.push_back({0, O_TW_H});   // churches-d.ts:264
  lathe(T, k, TU, TV, tp, 16, brick, 0.1, 0.045);   // churches-d.ts:265
  auto rAt = [&](double h) -> double { return (h <= 60 ? R0 - (R0 - 3.7) * (h / 60) : 3.6) * jsCos(PI / 16); };   // churches-d.ts:266
  for (int i = 0; i < 16; i++) {   // churches-d.ts:267
    const double a = 0.1 + ((i + 0.5) / 16) * PI * 2, nu = jsCos(a), nv = jsSin(a);   // churches-d.ts:268
    for (const std::array<double, 3>& f : {std::array<double, 3>{3, 5.5, 0.5}, std::array<double, 3>{18, 21, 0.4}, std::array<double, 3>{32, 35.5, 0.4}, std::array<double, 3>{46, 50, 0.4}}) { const double h0 = f[0], h1 = f[1], w = f[2]; if (i % 4 == 0) k.decal(TU + rAt(h0) * nu, TV + rAt(h0) * nv, nu, nv, 0.1, rectDec(-w, w, h0, h1), dark); }   // churches-d.ts:269
    for (const double t : {-0.7, 0.0, 0.7}) k.decal(TU + rAt(60) * nu, TV + rAt(60) * nv, nu, nv, 0.1, rectDec(t - 0.22, t + 0.22, 55, 67.4), dark);   // churches-d.ts:270
    k.decal(TU + rAt(60) * nu, TV + rAt(60) * nv, nu, nv, 0.08, rectDec(-1.1, 1.1, 54.6, 67.8), shade(brick, 0.82));   // churches-d.ts:271
  }
  for (double h = 12; h < 60; h += 12) lathe(T, k, TU, TV, {{R0 - (R0 - 3.7) * (h / 60) + 0.15, h}, {R0 - (R0 - 3.7) * (h / 60) + 0.15, h + 0.35}}, 16, trim, 0.1, 0);   // churches-d.ts:273
}

// churches-d.ts:285
inline void chapelleNotreDameDeCompassion(MeshBuilder& out, const Fit& fit) {
  using namespace churches_d_ts;
  const enframe::Frame F = enframe::registerRing(C_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // churches-d.ts:286
  const Rgb stone = hex(C_STONE), trim = hex(C_TRIM), roofC = hex(C_ROOF), glass = hex(C_GLASS), dark = hex(C_DARK);   // churches-d.ts:287
  const ChurchKit k(C_AXIS, T, roofC, stone, trim, 14, 0.4, 0.22);   // churches-d.ts:288
  const WinFn win = winK(k, 'r', trim, glass);   // churches-d.ts:290
  const double hw = C_ARM_HW, L = C_ARM_L, X = C_CROSS;   // churches-d.ts:291
  // crossing block with a low octagonal lantern, four gabled arms   // churches-d.ts:292
  k.solid(-X, X, -X, X, 0, C_EAVE + 1, stone, std::nullopt, 2); k.cornice(-X, X, -X, X, C_EAVE + 1, 0.4, 0.2);   // churches-d.ts:293
  lathe(T, k, 0, 0, {{X * 0.78, C_EAVE + 0.8}, {X * 0.78, C_CROSS_H - 1.2}, {X * 0.9, C_CROSS_H - 1.2}, {X * 0.55, C_CROSS_H + 0.8}, {0, C_CROSS_H + 2.4}}, 8, roofC, 0.3927, 0);   // churches-d.ts:294
  for (int i = 0; i < 8; i++) { const double a = 0.3927 + ((i + 0.5) / 8) * PI * 2; k.decal(X * 0.78 * jsCos(a), X * 0.78 * jsSin(a), jsCos(a), jsSin(a), 0.1, k.round(0, C_EAVE + 1.4, 0.9, 2.2), glass); }   // churches-d.ts:295
  auto arm = [&](int a, bool front) {   // churches-d.ts:296
    // `a`: 0 = +u, 1 = +v, 2 = -u, 3 = -v
    const int sg = a < 2 ? 1 : -1; const bool alongU = a % 2 == 0;   // churches-d.ts:298
    const double u0 = alongU ? (sg > 0 ? X - 0.3 : -L) : -hw, u1 = alongU ? (sg > 0 ? L : -X + 0.3) : hw;   // churches-d.ts:299
    const double v0 = alongU ? -hw : (sg > 0 ? X - 0.3 : -L), v1 = alongU ? hw : (sg > 0 ? L : -X + 0.3);   // churches-d.ts:300
    k.solid(u0, u1, v0, v1, 0, C_EAVE, stone, std::nullopt, 2); k.cornice(u0, u1, v0, v1, C_EAVE, 0.4, 0.2);   // churches-d.ts:301
    const double a0 = alongU ? u0 : v0, a1 = alongU ? u1 : v1;   // churches-d.ts:302
    k.ridge(alongU ? 'u' : 'v', a0 - 0.1, a1 + 0.1, 0, hw + 0.2, C_EAVE, C_RIDGE, 0.3);   // churches-d.ts:303
    const double wallA = sg > 0 ? L : -L;   // churches-d.ts:304
    const double nu = alongU ? sg : 0, nv = alongU ? 0 : sg;   // churches-d.ts:305
    k.gable(alongU ? 'u' : 'v', wallA + sg * 0.05, 0, hw + 0.2, C_EAVE, C_RIDGE, sg);   // churches-d.ts:306
    const double wu = alongU ? wallA : 0, wv = alongU ? 0 : wallA;   // churches-d.ts:307
    if (front) {   // churches-d.ts:308
      // great archivolt over the portal, flanked by pilasters; round fanlight above   // churches-d.ts:309
      k.decal(wu, wv, nu, nv, 0.05, k.round(0, 0, 2 * hw - 0.4, C_RIDGE - 0.2), shade(trim, 0.88));   // churches-d.ts:310
      k.decal(wu, wv, nu, nv, 0.1, k.round(0, 0.6, 2 * hw - 1.6, C_RIDGE - 1.6), shade(stone, 1.04));   // churches-d.ts:311
      k.decal(wu, wv, nu, nv, 0.15, k.round(0, 0, 2.2, 4.1), dark);   // churches-d.ts:312
      k.decal(wu, wv, nu, nv, 0.16, k.round(0, 0, 1.6, 3.7), glass);   // churches-d.ts:313
      k.decal(wu, wv, nu, nv, 0.14, k.disc(0, 6.8, 0.9), glass);   // churches-d.ts:314
    } else {
      win(wu, wv, nu, nv, 0, 2.2, 1.3, 3.6); k.decal(wu, wv, nu, nv, 0.09, k.disc(0, 7, 0.7), glass);   // churches-d.ts:316
    }
  };
  arm(0, true); arm(1, false); arm(2, false); arm(3, false);   // churches-d.ts:319
  // small half-round bays beside the front arm and the entrance steps   // churches-d.ts:320
  for (int s : {-1, 1}) lathe(T, k, X + 2.2, s * (hw + 0.2), {{1.8, 0}, {1.8, 3.8}, {2.1, 4.0}, {0, 5.4}}, 8, stone, 0, 0.02);   // churches-d.ts:321
  for (int i = 0; i < 5; i++) k.solid(L + 0.1 + i * 0.45, L + 0.55 + i * 0.45, -2.1 - i * 0.2, 2.1 + i * 0.2, 0, 0.9 - i * 0.18, stone, trim, 0);   // churches-d.ts:322
}

}  // namespace geo
