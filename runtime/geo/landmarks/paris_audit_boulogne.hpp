// landmarks/paris/audit/boulogne.ts — basiliqueNotreDameDeBoulogne, hotelDeVilleBoulogne, immeubleMolitor. `// boulogne.ts:N`.
// lathe (boulogne.ts:23) is churches-d.ts:23's, every call here passes `band` explicitly, so churches_d_ts::lathe is used.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "paris_catholic_common.hpp"
#include "paris_audit_churches_d.hpp"

namespace geo {
namespace boulogne_ts {
using enframe::EN;
using catholic_ts::ChurchKit;
using catholic_ts::Pt2;
using churches_d_ts::lathe;
constexpr double PI = 3.141592653589793;

// boulogne.ts:39 BASILIQUE NOTRE-DAME DE BOULOGNE
constexpr double B_NAVE_U0 = -23, B_NAVE_U1 = 22, B_NAVE_V0 = -6.5, B_NAVE_V1 = 6.5;
constexpr double B_EAVE = 12.5, B_RIDGE = 20.4, B_APSE_H = 19.0;
constexpr double B_TR_U0 = -2.5, B_TR_U1 = 8.5, B_TR_V0 = -12.5, B_TR_V1 = 14.8, B_TR_RIDGE = 20.8;
constexpr double B_CROSS_U = 3, B_CROSS_V = 0;
constexpr double B_SPIRE_R = 2.7, B_SPIRE_BASE = 20.8, B_DRUM_H = 3, B_SPIRE_TOP = 44;
constexpr double B_BUTT_PITCH = 5.2;
const char* const B_STONE = "#d6c7a0"; const char* const B_TRIM = "#e4d8b8"; const char* const B_ROOF = "#5d6068"; const char* const B_GLASS = "#2e3544"; const char* const B_SPIRE = "#a9a38f"; const char* const B_DOOR = "#5a3a2a";
const std::vector<EN> B_OSM = {{-21.2,-7.0},{-21.2,-8.1},{-22.2,-8.3},{-23.1,-7.6},{-23.1,-6.7},{-22.4,-5.7},{-22.7,-2.7},{-23.0,0.4},{-24.0,1.2},{-24.1,2.1},{-23.1,3.1},{-22.3,3.2},{-22.1,2.2},{-21.2,2.3},{-21.2,3.4},{-20.4,4.9},{-18.9,5.0},{-18.2,4.3},{-18.0,3.3},{-17.1,3.3},{-17.1,4.3},{-16.6,4.4},{-16.7,5.3},{-17.2,5.7},{-16.8,6.2},{-16.4,5.9},{-13.3,6.2},{-13.3,6.9},{-12.6,6.9},{-12.5,6.4},{-9.9,6.6},{-9.4,7.2},{-8.9,6.8},{-9.3,6.3},{-9.2,5.3},{-8.7,5.3},{-8.5,4.3},{-3.4,4.7},{-3.4,5.9},{-2.6,6.0},{-3.6,14.6},{-2.7,14.7},{-2.5,14.0},{5.5,14.9},{5.1,18.7},{18.3,20.1},{19.7,9.3},{20.1,9.3},{20.4,7.3},{22.1,6.9},{23.3,8.7},{24.1,8.2},{23.2,6.3},{24.4,5.3},{26.1,5.8},{26.5,4.9},{24.9,4.0},{25.1,2.1},{27.0,1.5},{27.0,0.7},{24.8,0.6},{23.9,-0.8},{25.4,-2.1},{24.9,-2.9},{23.1,-1.4},{21.3,-2.1},{21.5,-4.0},{20.6,-4.0},{20.4,-2.2},{18.6,-2.5},{18.8,-4.3},{17.6,-4.4},{17.4,-2.7},{13.7,-3.1},{13.9,-4.7},{12.7,-4.8},{12.6,-3.2},{9.4,-3.6},{9.4,-4.6},{8.3,-4.7},{9.1,-10.9},{10.1,-10.8},{10.2,-11.7},{9.2,-11.9},{9.2,-12.8},{8.2,-12.8},{8.1,-12.0},{0.6,-12.8},{0.6,-13.7},{-0.3,-13.8},{-0.4,-12.9},{-1.2,-13.1},{-1.4,-12.0},{-0.5,-11.9},{-1.0,-7.8},{-2.5,-7.9},{-3.1,-7.5},{-5.2,-7.7},{-7.6,-7.9},{-7.8,-6.9},{-8.5,-7.0},{-8.8,-5.8},{-15.0,-6.4},{-15.0,-7.6},{-15.9,-7.8},{-16.1,-6.5}};

// boulogne.ts:124 HOTEL DE VILLE
constexpr double H_AXIS_DEG = -28.7;
constexpr double H_HEIGHT = 21, H_TALL = 25.5, H_FLOOR = 3.5, H_WIN_W = 1.3, H_WIN_H = 2.2, H_PITCH = 3.0, H_SILL = 1.0;
constexpr double H_TALL_U0 = -29, H_TALL_U1 = 37, H_TALL_V0 = 11.4, H_TALL_V1 = 26.0;
constexpr double H_CANOPY_R = 5.2, H_CANOPY_Y = 5.0;
constexpr int H_ENTRY_EDGE = 3;
const char* const H_WALL = "#e9e4d6"; const char* const H_TOP = "#c9c3b4"; const char* const H_GLASS = "#34404f"; const char* const H_TRIM = "#efe9db"; const char* const H_DARK = "#2a2420";
const std::vector<EN> H_OSM = {{-20.6,41.0},{-34.4,15.7},{-25.3,10.6},{-37.6,-11.8},{-16.3,-23.5},{-8.6,-27.7},{-1.4,-31.7},{19.8,-43.3},{32.1,-20.8},{41.4,-25.9},{55.2,-0.5},{20.1,18.7},{17.2,20.3},{12.8,22.7}};

// boulogne.ts:204 IMMEUBLE MOLITOR
constexpr double M_AXIS = 166.1;
constexpr double M_FRONT_U = 12.95, M_BACK_U = -12.8, M_V0 = -5.8, M_V1 = 6.8;
constexpr double M_GROUND = 4.3, M_FLOOR = 2.95, M_FLOORS = 7, M_TOP = M_GROUND + M_FLOOR * M_FLOORS + 0.5;
constexpr double M_STUDIO_H = 3.0;
const char* const M_WALL = "#e9e3d4"; const char* const M_ROOF = "#bdb7a8"; const char* const M_GLASS = "#232c36"; const char* const M_BLOCK = "#aeb8bb"; const char* const M_FRAME = "#1c2126"; const char* const M_STONE = "#a89c88"; const char* const M_COL = "#f0ece2";
const std::vector<EN> M_OSM = {{-3.1,6.6},{-11.2,8.7},{-12.7,2.6},{-14.2,-3.5},{-5.2,-5.8},{-4.7,-3.7},{3.0,-5.7},{2.5,-7.7},{10.3,-9.7},{12.3,-3.6},{14.2,2.3},{5.5,4.5},{4.4,4.7},{-1.6,6.2}};
}  // namespace boulogne_ts

// boulogne.ts:49
inline void basiliqueNotreDameDeBoulogne(MeshBuilder& out, const Fit& fit) {
  using namespace boulogne_ts;
  const enframe::Frame F = enframe::registerRing(B_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // boulogne.ts:50
  const Rgb stone = hex(B_STONE), trim = hex(B_TRIM), roofC = hex(B_ROOF), glass = hex(B_GLASS), spireC = hex(B_SPIRE), door = hex(B_DOOR);   // boulogne.ts:51
  const ChurchKit k(0, T, roofC, stone, trim, 12, 0.45, 0.25);   // boulogne.ts:52
  auto lanc = [&](double u, double v, double nu, double nv, double t, double y0, double w, double h) {   // boulogne.ts:54
    k.decal(u, v, nu, nv, 0.04, k.pointed(t, y0 - 0.15, w + 0.5, h + 0.3), trim);
    k.decal(u, v, nu, nv, 0.09, k.pointed(t, y0, w, h), glass);
  };
  auto gableU = [&](double uPlane, double vc, double half, double hE, double hR, int outward) {   // boulogne.ts:58
    const EN e = k.en(outward, 0);
    T.poly({k.P(uPlane, vc - half, hE), k.P(uPlane, vc + half, hE), k.P(uPlane, vc, hR)}, stone, {e[0], e[1], 0});
  };
  auto gableV = [&](double vPlane, double uc, double half, double hE, double hR, int outward) {   // boulogne.ts:60
    const EN e = k.en(0, outward);
    T.poly({k.P(uc - half, vPlane, hE), k.P(uc + half, vPlane, hE), k.P(uc, vPlane, hR)}, stone, {e[0], e[1], 0});
  };
  const double nc = (B_NAVE_V0 + B_NAVE_V1) / 2, nh = (B_NAVE_V1 - B_NAVE_V0) / 2;   // boulogne.ts:62
  const double tc = (B_TR_U0 + B_TR_U1) / 2, th = (B_TR_U1 - B_TR_U0) / 2;   // boulogne.ts:63
  // nave and choir: one long slate gable   // boulogne.ts:65
  k.solid(B_NAVE_U0, B_NAVE_U1, B_NAVE_V0, B_NAVE_V1, 0, B_EAVE, stone, std::nullopt, 3);   // boulogne.ts:66
  k.cornice(B_NAVE_U0, B_NAVE_U1, B_NAVE_V0, B_NAVE_V1, B_EAVE, 0.5, 0.3);   // boulogne.ts:67
  k.ridge('u', B_NAVE_U0, B_NAVE_U1, nc, nh + 0.3, B_EAVE, B_RIDGE);   // boulogne.ts:68
  gableU(B_NAVE_U0 - 0.05, nc, nh + 0.3, B_EAVE, B_RIDGE, -1);   // boulogne.ts:69
  // polygonal apse (a hexagon whose west half is inside the nave)   // boulogne.ts:70
  lathe(T, k, B_NAVE_U1, nc, {{7.5, 0}, {7.5, B_EAVE}, {7.9, B_EAVE}, {7.9, B_EAVE + 0.4}, {0, B_APSE_H}}, 6, stone, 0, 0.0);   // boulogne.ts:71
  // transept: a gabled arm across the nave   // boulogne.ts:72
  k.solid(B_TR_U0, B_TR_U1, B_TR_V0, B_TR_V1, 0, B_EAVE, stone, std::nullopt, 3);   // boulogne.ts:73
  k.cornice(B_TR_U0, B_TR_U1, B_TR_V0, B_TR_V1, B_EAVE, 0.5, 0.3);   // boulogne.ts:74
  k.ridge('v', B_TR_V0, B_TR_V1, tc, th + 0.3, B_EAVE, B_TR_RIDGE);   // boulogne.ts:75
  gableV(B_TR_V0 - 0.05, tc, th + 0.3, B_EAVE, B_TR_RIDGE, -1);   // boulogne.ts:76
  gableV(B_TR_V1 + 0.05, tc, th + 0.3, B_EAVE, B_TR_RIDGE, 1);   // boulogne.ts:77
  // low sacristy annex on the north-east   // boulogne.ts:78
  k.solid(5.5, 19, 9.5, 19.5, 0, 4.6, shade(stone, 0.96), shade(stone, 0.8), 3);   // boulogne.ts:79
  // buttresses and lancets down both nave flanks   // boulogne.ts:81
  for (double u = B_NAVE_U0 + 2.6; u < B_NAVE_U1 - 1; u += B_BUTT_PITCH) {   // boulogne.ts:82
    if (u > B_TR_U0 - 1.2 && u < B_TR_U1 + 1.2) continue;   // boulogne.ts:83
    for (const std::array<double, 2>& vs : {std::array<double, 2>{B_NAVE_V0, -1}, std::array<double, 2>{B_NAVE_V1, 1}}) {   // boulogne.ts:84
      const double v = vs[0], s = vs[1];
      k.solid(u - 0.45, u + 0.45, s > 0 ? v : v - 1.15, s > 0 ? v + 1.15 : v, 0, 9.2, shade(stone, 0.97), trim, 1);   // boulogne.ts:85
      k.solid(u - 0.35, u + 0.35, s > 0 ? v : v - 0.7, s > 0 ? v + 0.7 : v, 9.2, 12.9, shade(stone, 0.97), trim, 1);   // boulogne.ts:86
      lanc(u + B_BUTT_PITCH / 2, v, 0, s, 0, 3.6, 1.6, 7.4);   // boulogne.ts:87
    }
  }
  // transept ends: great three-light window over a portal, corner buttresses with pinnacles   // boulogne.ts:90
  for (const std::array<double, 2>& vs : {std::array<double, 2>{B_TR_V0, -1}, std::array<double, 2>{B_TR_V1, 1}}) {   // boulogne.ts:91
    const double v = vs[0], s = vs[1];
    lanc(tc, v, 0, s, 0, 6.2, 3.4, 11.6);   // boulogne.ts:92
    lanc(tc, v, 0, s, -3.6, 4.6, 1.2, 6.4); lanc(tc, v, 0, s, 3.6, 4.6, 1.2, 6.4);   // boulogne.ts:93
    k.decal(tc, v, 0, s, 0.06, k.pointed(0, 0, 3.6, 5.2), shade(trim, 0.92));   // boulogne.ts:94
    k.decal(tc, v, 0, s, 0.1, k.pointed(0, 0, 2.8, 4.4), door);   // boulogne.ts:95
    for (const double u : {B_TR_U0 + 0.1, B_TR_U1 - 0.1}) {   // boulogne.ts:96
      k.solid(u - 0.7, u + 0.7, s > 0 ? v - 0.1 : v - 1.0, s > 0 ? v + 1.0 : v + 0.1, 0, 13.5, shade(stone, 0.97), trim, 1);   // boulogne.ts:97
      lathe(T, k, u, s > 0 ? v + 0.45 : v - 0.45, {{0.55, 13.5}, {0.55, 14.6}, {0, 17.2}}, 4, trim, 0.785, 0.0);   // boulogne.ts:98
    }
  }
  // west front: portal and a big window in the gable   // boulogne.ts:101
  const double wu = B_NAVE_U0 - 0.05;   // boulogne.ts:102
  k.decal(wu, nc, -1, 0, 0.06, k.pointed(0, 0, 4.0, 6.2), shade(trim, 0.92));   // boulogne.ts:103
  k.decal(wu, nc, -1, 0, 0.1, k.pointed(0, 0, 3.0, 5.2), door);   // boulogne.ts:104
  lanc(wu, nc, -1, 0, 0, 7.4, 3.0, 9.4);   // boulogne.ts:105
  for (int s : {-1, 1}) { k.solid(wu - 1.1, wu + 0.2, s > 0 ? B_NAVE_V1 - 1.2 : B_NAVE_V0 - 0.1, s > 0 ? B_NAVE_V1 + 0.1 : B_NAVE_V0 + 1.2, 0, 13.6, shade(stone, 0.97), trim, 1); }   // boulogne.ts:106
  // apse windows: one lancet per face   // boulogne.ts:107
  for (int i = 0; i < 6; i++) {   // boulogne.ts:108
    const double a = ((i + 0.5) / 6) * PI * 2;   // boulogne.ts:109
    const double c = jsCos(a), s = jsSin(a);   // boulogne.ts:110
    if (c < 0.2) continue;   // boulogne.ts:111
    lanc(B_NAVE_U1 + 7.0 * c, nc + 7.0 * s, c, s, 0, 3.6, 1.5, 7.2);   // boulogne.ts:112
  }
  // the spire: octagonal drum over the crossing, then a tall tapering stone spire with a cross   // boulogne.ts:114
  lathe(T, k, B_CROSS_U, B_CROSS_V, {{B_SPIRE_R + 0.1, B_SPIRE_BASE - 0.4}, {B_SPIRE_R + 0.1, B_SPIRE_BASE + B_DRUM_H}, {B_SPIRE_R + 0.45, B_SPIRE_BASE + B_DRUM_H}, {B_SPIRE_R - 0.3, B_SPIRE_BASE + B_DRUM_H + 0.35}}, 8, stone, 0.3927, 0.03);   // boulogne.ts:115
  lathe(T, k, B_CROSS_U, B_CROSS_V, {{B_SPIRE_R - 0.3, B_SPIRE_BASE + B_DRUM_H + 0.35}, {B_SPIRE_R - 0.6, B_SPIRE_BASE + B_DRUM_H + 6}, {0.35, B_SPIRE_TOP - 1.2}, {0.0, B_SPIRE_TOP}}, 8, spireC, 0.3927, 0.05);   // boulogne.ts:116
  for (int i = 0; i < 4; i++) {   // boulogne.ts:117 lucarnes on the drum
    const double a = (double(i) / 4) * PI * 2;   // boulogne.ts:118
    k.decal(B_CROSS_U + (B_SPIRE_R + 0.1) * jsCos(a), B_CROSS_V + (B_SPIRE_R + 0.1) * jsSin(a), jsCos(a), jsSin(a), 0.05, k.pointed(0, B_SPIRE_BASE + 0.6, 1.0, 2.2), glass);   // boulogne.ts:119
  }
  k.solid(B_CROSS_U - 0.04, B_CROSS_U + 0.04, B_CROSS_V - 0.3, B_CROSS_V + 0.3, B_SPIRE_TOP - 1.8, B_SPIRE_TOP - 1.4, trim, trim, 0);   // boulogne.ts:121
}

// boulogne.ts:133
inline void hotelDeVilleBoulogne(MeshBuilder& out, const Fit& fit) {
  using namespace boulogne_ts;
  const enframe::Frame F = enframe::registerRing(H_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // boulogne.ts:134
  const Rgb wall = hex(H_WALL), top = hex(H_TOP), glass = hex(H_GLASS), trim = hex(H_TRIM), dark = hex(H_DARK);   // boulogne.ts:135
  const std::vector<EN> ring = enframe::ccwEN(H_OSM);   // boulogne.ts:136
  const double A = (H_AXIS_DEG * PI) / 180, CA = jsCos(A), SA = jsSin(A);   // boulogne.ts:137
  auto en = [&](double u, double v) -> EN { return {u * CA - v * SA, u * SA + v * CA}; };   // boulogne.ts:138
  // the main mass: the OSM outline, and the taller NE bar over its north-east part   // boulogne.ts:139
  T.prism(ring, 0, H_HEIGHT, wall, top, 4);   // boulogne.ts:140
  const std::vector<EN> bar = {en(H_TALL_U0, H_TALL_V0), en(H_TALL_U1, H_TALL_V0), en(H_TALL_U1, H_TALL_V1), en(H_TALL_U0, H_TALL_V1)};   // boulogne.ts:141
  T.prism(bar, H_HEIGHT - 0.5, H_TALL, wall, top, 4);   // boulogne.ts:142
  // cornice band round the lower roof   // boulogne.ts:143
  for (size_t i = 0; i < ring.size(); i++) {   // boulogne.ts:144
    const EN a = ring[i], b = ring[(i + 1) % ring.size()];
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});   // boulogne.ts:145
    if (l < 0.5) continue;   // boulogne.ts:146
    const double dx = (b[0] - a[0]) / l, dy = (b[1] - a[1]) / l, ox = dy, oy = -dx;   // boulogne.ts:147
    T.prism({{a[0], a[1]}, {b[0], b[1]}, {b[0] + ox * 0.35, b[1] + oy * 0.35}, {a[0] + ox * 0.35, a[1] + oy * 0.35}}, H_HEIGHT - 0.7, H_HEIGHT, trim, trim, 0);   // boulogne.ts:148
  }
  // the entrance: the middle of one long outer edge   // boulogne.ts:150
  int entryIdx = -1;   // boulogne.ts:151 findIndex
  for (size_t i = 0; i < ring.size(); i++) if (jsHypot({ring[i][0] - H_OSM[H_ENTRY_EDGE][0], ring[i][1] - H_OSM[H_ENTRY_EDGE][1]}) < 0.05) { entryIdx = int(i); break; }
  const EN ea0 = ring[entryIdx], eb0 = ring[(entryIdx + 1) % ring.size()];   // boulogne.ts:152
  // windows: a grid on every outer edge, except round the entrance bay   // boulogne.ts:153
  auto faceWindows = [&](const EN& a, const EN& b, double yMin, double yMax, const std::optional<std::array<double, 2>>& skip) {   // boulogne.ts:154
    const double l = jsHypot({b[0] - a[0], b[1] - a[1]});   // boulogne.ts:155
    if (l < 5) return;   // boulogne.ts:156
    const double dx = (b[0] - a[0]) / l, dy = (b[1] - a[1]) / l; const V3 hint = {dy, -dx, 0};   // boulogne.ts:157
    const int n = int(std::floor((l - 2) / H_PITCH));   // boulogne.ts:158
    for (int i = 0; i < n; i++) {   // boulogne.ts:159
      const double t = 1 + (l - 2) * ((i + 0.5) / n);   // boulogne.ts:160
      if (skip && t > (*skip)[0] && t < (*skip)[1]) continue;   // boulogne.ts:161
      for (double y = yMin; y + H_WIN_H < yMax - 0.2; y += H_FLOOR) {   // boulogne.ts:162
        auto p = [&](double tt, double yy) -> V3 { return {a[0] + dx * tt + dy * 0.06, a[1] + dy * tt - dx * 0.06, yy}; };   // boulogne.ts:163
        const double w = H_WIN_W / 2;   // boulogne.ts:164
        T.poly({p(t - w - 0.1, y - 0.1), p(t + w + 0.1, y - 0.1), p(t + w + 0.1, y + H_WIN_H + 0.1), p(t - w - 0.1, y + H_WIN_H + 0.1)}, trim, hint);   // boulogne.ts:165
        auto q = [&](double tt, double yy) -> V3 { return {a[0] + dx * tt + dy * 0.1, a[1] + dy * tt - dx * 0.1, yy}; };   // boulogne.ts:166
        T.poly({q(t - w, y), q(t + w, y), q(t + w, y + H_WIN_H), q(t - w, y + H_WIN_H)}, glass, hint);   // boulogne.ts:167
      }
    }
  };
  const EN entMid = {(ea0[0] + eb0[0]) / 2, (ea0[1] + eb0[1]) / 2}; const double entLen = jsHypot({eb0[0] - ea0[0], eb0[1] - ea0[1]});   // boulogne.ts:171 ent
  for (size_t i = 0; i < ring.size(); i++) {   // boulogne.ts:172
    const EN a = ring[i], b = ring[(i + 1) % ring.size()];
    faceWindows(a, b, H_SILL, H_HEIGHT, int(i) == entryIdx ? std::optional<std::array<double, 2>>(std::array<double, 2>{entLen / 2 - 5, entLen / 2 + 5}) : std::nullopt);   // boulogne.ts:174
  }
  // the NE bar's own faces above the lower roof: one storey of windows on its SW and end faces   // boulogne.ts:176
  const std::array<std::array<EN, 2>, 3> barEdges = {{{bar[0], bar[1]}, {bar[1], bar[2]}, {bar[3], bar[0]}}};   // boulogne.ts:177
  for (const auto& ab : barEdges) faceWindows(ab[0], ab[1], H_HEIGHT + 0.9, H_TALL, std::nullopt);   // boulogne.ts:178
  // entrance: half-round canopy on piers, a tall glazed hall bay above it, steps in a fan   // boulogne.ts:179
  {
    const EN a = ea0, b = eb0; const double l = entLen, dx = (b[0] - a[0]) / l, dy = (b[1] - a[1]) / l, ox = dy, oy = -dx;   // boulogne.ts:181
    const EN m = entMid;   // boulogne.ts:182
    auto semi = [&](double r, int n = 14) -> std::vector<EN> {   // boulogne.ts:183
      std::vector<EN> pts;
      for (int i = 0; i <= n; i++) { const double f = -PI / 2 + (double(i) / n) * PI; pts.push_back({m[0] + r * (jsCos(f) * ox + jsSin(f) * dx), m[1] + r * (jsCos(f) * oy + jsSin(f) * dy)}); }   // boulogne.ts:185
      return pts;
    };
    for (int s = 0; s < 3; s++) T.prism(semi(H_CANOPY_R + 3.2 - s * 1.0), 0, 0.4 + s * 0.4, trim, top, 0);   // boulogne.ts:188
    T.prism(semi(H_CANOPY_R), H_CANOPY_Y, H_CANOPY_Y + 0.7, trim, shade(top, 0.95), 0);   // boulogne.ts:189
    // glazed hall bay: tall glass wall with stone mullions from the canopy to the roof   // boulogne.ts:190
    auto pt = [&](double t, double y, double off) -> V3 { return {m[0] + dx * t + ox * off, m[1] + dy * t + oy * off, y}; };   // boulogne.ts:191
    const V3 hint = {ox, oy, 0};   // boulogne.ts:192
    T.poly({pt(-4.6, H_CANOPY_Y + 0.7, 0.12), pt(4.6, H_CANOPY_Y + 0.7, 0.12), pt(4.6, H_HEIGHT - 0.9, 0.12), pt(-4.6, H_HEIGHT - 0.9, 0.12)}, glass, hint);   // boulogne.ts:193
    for (double t = -4.6; t <= 4.61; t += 1.15) T.poly({pt(t - 0.1, H_CANOPY_Y + 0.7, 0.2), pt(t + 0.1, H_CANOPY_Y + 0.7, 0.2), pt(t + 0.1, H_HEIGHT - 0.9, 0.2), pt(t - 0.1, H_HEIGHT - 0.9, 0.2)}, trim, hint);   // boulogne.ts:194
    for (double y = H_CANOPY_Y + 0.7 + 3.5; y < H_HEIGHT - 1; y += 3.5) T.poly({pt(-4.6, y, 0.2), pt(4.6, y, 0.2), pt(4.6, y + 0.18, 0.2), pt(-4.6, y + 0.18, 0.2)}, trim, hint);   // boulogne.ts:195
    T.poly({pt(-1.9, 0.4, 0.14), pt(1.9, 0.4, 0.14), pt(1.9, H_CANOPY_Y - 0.4, 0.14), pt(-1.9, H_CANOPY_Y - 0.4, 0.14)}, dark, hint);   // boulogne.ts:196
    for (const double t : {-3.4, 3.4}) {   // boulogne.ts:197
      const std::array<V3, 4> q = {pt(t - 0.4, 0, 3.4), pt(t + 0.4, 0, 3.4), pt(t + 0.4, 0, 3.0), pt(t - 0.4, 0, 3.0)};
      T.prism({{q[0][0], q[0][1]}, {q[1][0], q[1][1]}, {q[2][0], q[2][1]}, {q[3][0], q[3][1]}}, 0, H_CANOPY_Y, wall, std::nullopt, 0);
    }
  }
  // flat roof: dark skylights along the lower roof   // boulogne.ts:199
  auto sky = [&](double u0, double u1, double v0, double v1, double h) { T.prism({en(u0, v0), en(u1, v0), en(u1, v1), en(u0, v1)}, h, h + 0.35, shade(glass, 1.2), shade(glass, 1.3), 0); };   // boulogne.ts:200
  sky(-20, 8, -6, 0, H_HEIGHT); sky(-18, 20, -22, -14, H_HEIGHT);   // boulogne.ts:201
}

// boulogne.ts:213
inline void immeubleMolitor(MeshBuilder& out, const Fit& fit) {
  using namespace boulogne_ts;
  const enframe::Frame F = enframe::registerRing(M_OSM, fit);
  enframe::Tools T = enframe::tools(out, F);   // boulogne.ts:214
  const Rgb wall = hex(M_WALL), roof = hex(M_ROOF), glass = hex(M_GLASS), block = hex(M_BLOCK), frame = hex(M_FRAME), stoneC = hex(M_STONE), colC = hex(M_COL);   // boulogne.ts:215
  const ChurchKit k(M_AXIS, T, roof, wall, wall, 8);   // boulogne.ts:216
  const double FU = M_FRONT_U; const V3 hint = [&]() -> V3 { const EN e = k.en(1, 0); return {e[0], e[1], 0}; }();   // boulogne.ts:218
  auto fr = [&](double v0, double v1, double y0, double y1, double off, const Rgb& col) { T.poly({k.P(FU + off, v0, y0), k.P(FU + off, v1, y0), k.P(FU + off, v1, y1), k.P(FU + off, v0, y1)}, col, hint); };   // boulogne.ts:219
  // the core: a plain white block; the front is drawn over it   // boulogne.ts:220
  k.solid(M_BACK_U, FU - 0.1, M_V0, M_V1, M_GROUND, M_TOP, wall, roof, 3);   // boulogne.ts:221
  // ground floor: a recessed glazed shop front behind white pilotis   // boulogne.ts:222
  k.solid(M_BACK_U, FU - 2.0, M_V0, M_V1, 0, M_GROUND, wall, std::nullopt, 3);   // boulogne.ts:223
  fr(M_V0 + 0.2, M_V1 - 0.2, 0.2, M_GROUND - 0.5, -1.95, glass);   // boulogne.ts:224
  for (double v = M_V0 + 0.7; v < M_V1; v += 2.1) lathe(T, k, FU - 0.5, v, {{0.28, 0}, {0.28, M_GROUND}}, 8, colC, 0, 0);   // boulogne.ts:225
  k.solid(FU - 1.9, FU - 0.1, M_V0, M_V1, M_GROUND - 0.5, M_GROUND, wall, wall, 0);   // boulogne.ts:226 slab over the pilotis
  // the curtain wall: glazed bays with white spandrels, glass-block edges, steel mullions   // boulogne.ts:227
  const double G0 = M_V0 + 1.3, G1 = M_V1 - 1.3;   // boulogne.ts:228
  for (int f = 0; f < M_FLOORS; f++) {   // boulogne.ts:229
    const double y0 = M_GROUND + f * M_FLOOR;   // boulogne.ts:230
    fr(G0, G1, y0 + 0.95, y0 + M_FLOOR - 0.05, 0.0, glass);   // boulogne.ts:231
    fr(M_V0, M_V1, y0, y0 + 0.95, 0.04, wall);   // boulogne.ts:232
    for (const std::array<double, 2>& ab : {std::array<double, 2>{M_V0, G0}, std::array<double, 2>{G1, M_V1}}) {   // boulogne.ts:233
      const double a = ab[0], b = ab[1];
      fr(a, b, y0 + 0.95, y0 + M_FLOOR - 0.05, 0.05, block);   // boulogne.ts:234
      for (double y = y0 + 1.4; y < y0 + M_FLOOR - 0.1; y += 0.45) fr(a, b, y, y + 0.05, 0.07, shade(block, 0.75));   // boulogne.ts:235
    }
    for (double v = G0 + 1.1; v < G1 - 0.2; v += 1.1) fr(v - 0.04, v + 0.04, y0 + 0.95, y0 + M_FLOOR - 0.05, 0.08, frame);   // boulogne.ts:237
    fr(G0 - 0.05, G0 + 0.05, y0 + 0.95, y0 + M_FLOOR - 0.05, 0.08, frame); fr(G1 - 0.05, G1 + 0.05, y0 + 0.95, y0 + M_FLOOR - 0.05, 0.08, frame);   // boulogne.ts:238
    fr(G0, G1, y0 + 1.55, y0 + 1.6, 0.09, frame);   // boulogne.ts:239
  }
  // balconies with black rails on the second and fourth floors   // boulogne.ts:241
  for (const int f : {1, 3}) {   // boulogne.ts:242
    const double y = M_GROUND + f * M_FLOOR;   // boulogne.ts:243
    k.solid(FU, FU + 1.0, G0 - 0.3, G1 + 0.3, y, y + 0.16, wall, roof, 0);   // boulogne.ts:244
    k.solid(FU + 0.92, FU + 0.98, G0 - 0.3, G1 + 0.3, y + 0.16, y + 1.1, frame, frame, 0);   // boulogne.ts:245
  }
  // party-wall return at the front corners, and the roof edge   // boulogne.ts:247
  k.solid(M_BACK_U, FU + 0.05, M_V0 - 0.05, M_V1 + 0.05, M_TOP - 0.25, M_TOP, wall, roof, 0);   // boulogne.ts:248
  // the rooftop studio: set back, white, with a rubble-stone side wall   // boulogne.ts:249
  k.solid(M_BACK_U + 2.2, FU - 8.0, M_V0 + 1.0, M_V1 - 2.0, M_TOP, M_TOP + M_STUDIO_H, wall, roof, 3);   // boulogne.ts:250
  k.solid(M_BACK_U + 2.2, FU - 8.0, M_V1 - 2.05, M_V1 - 1.9, M_TOP, M_TOP + M_STUDIO_H, stoneC, stoneC, 3);   // boulogne.ts:251
  fr(M_V0 + 1.5, M_V1 - 2.5, M_TOP + 0.6, M_TOP + M_STUDIO_H - 0.3, -7.95, glass);   // boulogne.ts:252
  // vault over the studio   // boulogne.ts:253
  for (int i = 0; i < 6; i++) {   // boulogne.ts:254
    const double v0 = M_V0 + 1.0 + ((M_V1 - 2.0 - M_V0 - 1.0) * i) / 6, v1 = M_V0 + 1.0 + ((M_V1 - 2.0 - M_V0 - 1.0) * (i + 1)) / 6;   // boulogne.ts:255
    auto h = [&](double v) -> double { return M_TOP + M_STUDIO_H + 0.5 * jsSin(((v - (M_V0 + 1.0)) / (M_V1 - 2.0 - M_V0 - 1.0)) * PI); };   // boulogne.ts:256
    T.poly({k.P(M_BACK_U + 2.2, v0, h(v0)), k.P(FU - 8.0, v0, h(v0)), k.P(FU - 8.0, v1, h(v1)), k.P(M_BACK_U + 2.2, v1, h(v1))}, roof, {0, 0, 1});   // boulogne.ts:257
  }
}

}  // namespace geo
