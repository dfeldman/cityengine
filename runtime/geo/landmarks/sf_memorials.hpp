// landmarks/sf/minor/sf-memorials.ts — ussSanFranciscoMemorial, westCoastMemorial, amundsenStele, veteransMemorial,
// koreanWarMemorial, circleOfFriends, vigilanteBell, mexicoLibertyBell. Line-by-line; `// sf-memorials.ts:N` tags.
// File-local names in geo::sf_memorials_ts.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "../models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_tan.hpp"

namespace geo {
namespace sf_memorials_ts {

constexpr Rgb GRANITE{0.62, 0.61, 0.58};  // :16
constexpr Rgb GRANITE_PALE{0.74, 0.72, 0.68};
constexpr Rgb GRANITE_DARK{0.2, 0.2, 0.21};
constexpr Rgb CONCRETE{0.66, 0.65, 0.62};
constexpr Rgb BRONZE{0.2, 0.22, 0.18};
constexpr Rgb NAVY_GREY{0.48, 0.5, 0.52};
constexpr Rgb WOOD{0.36, 0.25, 0.16};

// sf-memorials.ts:24 ground
inline std::function<double(double, double)> ground(const Fit& fit) {
  return [&fit](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.5; };
}

// sf-memorials.ts:27 bell
inline void bell(MeshBuilder& out, double x, double y, double z, double h, double r, const Rgb& c = BRONZE) {
  const std::vector<std::pair<double, double>> p = {{r, 0}, {r * 0.93, 0.08 * h}, {r * 0.7, 0.3 * h}, {r * 0.6, 0.6 * h}, {r * 0.58, 0.85 * h}, {r * 0.45, 0.97 * h}, {0.02, h}};
  LatheProfile prof;
  for (const auto& ab : p) prof.push_back({ab.first, y - h + ab.second});
  LatheOpts o; o.capBottom = true;
  lathe(out, x, z, prof, 16, c, surfaceTag("metal"), o);
  prism(out, x, z, y, y + 0.08 * h, 0.12 * r, 6, c, surfaceTag("metal"));
}

struct UssSf { double baseL, baseW, baseH, wingL, wingH, wingT, wingSplay, wingGap; int holes; double pole, plaqueX; };
constexpr UssSf USS_SF{9, 2.6, 0.45, 4.2, 1.9, 0.06, 0.18, 0.6, 7, 12, 3.5};  // :33

// sf-memorials.ts:34 ussSanFranciscoMemorial
inline void ussSanFranciscoMemorial(MeshBuilder& out, const Fit& fit) {
  const UssSf& P = USS_SF;
  const auto g = ground(fit);
  const double y0 = g(0, 0), gr = surfaceTag("granite"), m = surfaceTag("metal");
  box(out, 0, y0 + P.baseH / 2 - 0.3, 0, P.baseL / 2, P.baseH / 2 + 0.3, P.baseW / 2, GRANITE, gr);
  const double yt = y0 + P.baseH;
  for (int s : {-1, 1}) {
    const double cx = s * (P.wingGap / 2 + P.wingL / 2);
    boxAlong(out, cx, yt + P.wingH / 2, 0, P.wingL / 2, P.wingH / 2, P.wingT, s * P.wingSplay, NAVY_GREY, m);
    boxAlong(out, cx, yt + P.wingH + 0.05, 0, P.wingL / 2 + 0.05, 0.05, 0.14, s * P.wingSplay, NAVY_GREY, m);
    for (int k = 0; k < P.holes; k++) {  // :44
      const double u = (std::fmod(k * 0.618, 1) - 0.5) * P.wingL * 0.8, v = 0.35 + std::fmod(k * 0.37, 0.5) * P.wingH;
      boxAlong(out, cx + u * jsCos(s * P.wingSplay), yt + v, -u * jsSin(s * P.wingSplay), 0.13, 0.11, P.wingT + 0.01, s * P.wingSplay, {0.08, 0.08, 0.09}, m);
    }
  }
  for (int s : {-1, 1}) box(out, s * P.plaqueX, yt + 0.35, P.baseW / 2 + 0.6, 0.55, 0.35 + (yt - g(s * P.plaqueX, P.baseW / 2 + 0.6)) / 2, 0.2, GRANITE_DARK, gr);  // :50
  prism(out, 0, -P.baseW / 2 - 1.2, g(0, -P.baseW / 2 - 1.2) - 0.3, g(0, -P.baseW / 2 - 1.2) + P.pole, 0.07, 8, {0.9, 0.9, 0.9}, m, 0.05);
}

struct Wwii { double r, arc, h, t; int segs; double coping; std::array<double, 3> columbiaPed; double columbiaH; };
constexpr Wwii WWII{22, 1.15, 3.2, 0.7, 14, 0.25, {1.4, 1.4, 1.6}, 4.2};  // :57

// sf-memorials.ts:58 westCoastMemorial
inline void westCoastMemorial(MeshBuilder& out, const Fit& fit) {
  const Wwii& P = WWII;
  const auto g = ground(fit);
  const double gr = surfaceTag("granite");
  const double cz = P.r;
  auto pt = [&](double a) -> std::array<double, 2> { return {jsSin(a) * P.r, cz - jsCos(a) * P.r}; };  // :63
  for (int i = 0; i < P.segs; i++) {
    const double a = -P.arc / 2 + (i + 0.5) * P.arc / P.segs;
    const auto xz = pt(a);
    const double x = xz[0], z = xz[1], half = P.r * P.arc / P.segs / 2 + 0.02, yb = g(x, z);
    boxAlong(out, x, yb - 0.4 + (P.h + 0.4) / 2, z, half, (P.h + 0.4) / 2, P.t / 2, -a, GRANITE_PALE, gr);
    boxAlong(out, x, yb + P.h + P.coping / 2, z, half, P.coping / 2, P.t / 2 + 0.08, -a, GRANITE, gr);
    const double o = P.t / 2 + 0.01;
    boxAlong(out, x - jsSin(a) * o, yb + P.h * 0.55, z + jsCos(a) * o, half - 0.05, P.h * 0.3, 0.01, -a, {0.55, 0.54, 0.51}, gr);
  }
  const auto e = pt(-P.arc / 2 - 0.08);  // :76
  const double ex = e[0], ez = e[1], yb = g(ex, ez), pw = P.columbiaPed[0], pd = P.columbiaPed[1], ph = P.columbiaPed[2];
  box(out, ex, yb - 0.3 + (ph + 0.3) / 2, ez, pw / 2, (ph + 0.3) / 2, pd / 2, GRANITE, gr);
  const double yt = yb + ph;
  LatheOpts o; o.capBottom = true;
  lathe(out, ex, ez, {{0.45, yt}, {0.42, yt + 0.4 * P.columbiaH}, {0.3, yt + 0.75 * P.columbiaH}, {0.22, yt + 0.8 * P.columbiaH}, {0.16, yt + 0.92 * P.columbiaH}, {0.02, yt + P.columbiaH}}, 12, GRANITE_PALE, gr, o);
}

constexpr double AM_W = 1.3, AM_D = 0.55, AM_H = 2.1, AM_PLAQUE = 0.5, AM_BASE = 0.25;  // :81

// sf-memorials.ts:82 amundsenStele
inline void amundsenStele(MeshBuilder& out, const Fit& fit) {
  const double y0 = ground(fit)(0, 0), gr = surfaceTag("granite");
  box(out, 0, y0 - 0.2 + (AM_BASE + 0.2) / 2, 0, AM_W / 2 + 0.3, (AM_BASE + 0.2) / 2, AM_D / 2 + 0.3, GRANITE, gr);
  const double yb = y0 + AM_BASE;
  for (int k = 0; k < 3; k++) box(out, (k - 1) * 0.03, yb + AM_H * (k + 0.5) / 3, 0, AM_W / 2 * (1 - k * 0.06), AM_H / 6, AM_D / 2 * (1 - k * 0.05), {0.56 + k * 0.02, 0.55 + k * 0.02, 0.52}, surfaceTag("rock"));
  box(out, 0, yb + AM_H * 0.62, AM_D / 2 + 0.01, AM_PLAQUE / 2, AM_PLAQUE * 0.65, 0.02, BRONZE, surfaceTag("metal"));
}

// sf-memorials.ts:93 VETERANS
constexpr double VE_APOTHEM = 7.6, VE_WALLH = 0.75, VE_WALLT = 0.5, VE_PYLONW = 0.9, VE_PYLONH = 3.4;
// sf-memorials.ts:94 veteransMemorial
inline void veteransMemorial(MeshBuilder& out, const Fit& fit) {
  const auto g = ground(fit);
  const double y0 = g(0, 0), gr = surfaceTag("granite");
  box(out, 0, y0 - 0.25, 0, VE_APOTHEM, 0.3, VE_APOTHEM, {0.6, 0.59, 0.56}, surfaceTag("concrete"));
  const double side = 2 * VE_APOTHEM * jsTan(M_PI / 8);
  for (int k = 0; k < 8; k++) {
    if (k == 0) continue;  // gaps [0]: the entry, on the south side
    const double a = M_PI + k * M_PI / 4, x = jsSin(a) * (VE_APOTHEM - VE_WALLT / 2), z = jsCos(a) * (VE_APOTHEM - VE_WALLT / 2);
    boxAlong(out, x, y0 + VE_WALLH / 2 - 0.2, z, side / 2, VE_WALLH / 2 + 0.2, VE_WALLT / 2, a, GRANITE_PALE, gr);
    boxAlong(out, x, y0 + VE_WALLH + 0.05, z, side / 2, 0.05, VE_WALLT / 2 + 0.05, a, GRANITE, gr);
  }
  const double pylons[2][2] = {{-0.9, 0.2}, {0.9, -0.2}};  // :104
  for (const auto& p : pylons) {
    box(out, p[0], y0 + VE_PYLONH / 2 - 0.1, p[1], VE_PYLONW / 2, VE_PYLONH / 2 + 0.1, VE_PYLONW / 2, GRANITE, gr);
    box(out, p[0], y0 + VE_PYLONH + 0.05, p[1], VE_PYLONW / 2 + 0.06, 0.05, VE_PYLONW / 2 + 0.06, GRANITE_DARK, gr);
  }
}

// sf-memorials.ts:112 KOREAN
constexpr double KO_PLAZA = 8, KO_WALLR = 6.5, KO_ARC = 1.6, KO_WALLH = 2.4, KO_WALLT = 0.4;
constexpr int KO_SEGS = 10;
// sf-memorials.ts:113 koreanWarMemorial
inline void koreanWarMemorial(MeshBuilder& out, const Fit& fit) {
  const auto g = ground(fit);
  const double y0 = g(0, 0), gr = surfaceTag("granite");
  prism(out, 0, 0, y0 - 0.4, y0 + 0.06, KO_PLAZA, 24, {0.68, 0.66, 0.62}, surfaceTag("concrete"));
  for (int i = 0; i < KO_SEGS; i++) {
    const double a = -KO_ARC / 2 + (i + 0.5) * KO_ARC / KO_SEGS, x = jsSin(a) * KO_WALLR, z = jsCos(a) * KO_WALLR;
    boxAlong(out, x, y0 + KO_WALLH / 2, z, KO_WALLR * KO_ARC / KO_SEGS / 2 + 0.02, KO_WALLH / 2, KO_WALLT / 2, a, GRANITE_DARK, gr);
  }
  const double pw = 1.6, pd = 0.9, ph = 1.1;  // plinth
  box(out, 0, y0 + ph / 2, KO_WALLR * 0.45, pw / 2, ph / 2, pd / 2, GRANITE_DARK, gr);
  for (int s : {-1, 1}) box(out, s * (KO_PLAZA - 1.2), y0 + 0.23, -KO_PLAZA * 0.3, 0.9, 0.04, 0.25, GRANITE, gr);
}

// sf-memorials.ts:127 CIRCLE
constexpr double CI_R = 5.5, CI_RING = 1.6, CI_BOULDERR = 0.55, CI_CENTRE = 0.8;
constexpr int CI_BOULDERS = 9;
// sf-memorials.ts:128 circleOfFriends
inline void circleOfFriends(MeshBuilder& out, const Fit& fit) {
  const auto g = ground(fit);
  const double y0 = g(0, 0), rock = surfaceTag("rock");
  prism(out, 0, 0, y0 - 0.4, y0 + 0.05, CI_R, 32, {0.6, 0.57, 0.52}, surfaceTag("granite"));
  prism(out, 0, 0, y0 + 0.05, y0 + 0.06, CI_R - 0.15, 32, {0.5, 0.48, 0.45}, surfaceTag("granite"), CI_R - 0.15);
  prism(out, 0, 0, y0 + 0.06, y0 + 0.07, CI_R - CI_RING, 32, {0.62, 0.59, 0.54}, surfaceTag("granite"));
  for (int k = 0; k < CI_BOULDERS; k++) {
    const double a = k * 2 * M_PI / CI_BOULDERS + 0.3, x = jsSin(a) * (CI_R + 0.5), z = jsCos(a) * (CI_R + 0.5), s = 0.7 + std::fmod(k * 0.37, 0.5);
    LatheOpts o; o.phase = k;
    lathe(out, x, z, {{CI_BOULDERR * s, g(x, z) - 0.2}, {CI_BOULDERR * s * 1.05, g(x, z) + 0.2 * s}, {CI_BOULDERR * s * 0.6, g(x, z) + 0.5 * s}, {0.05, g(x, z) + 0.58 * s}}, 7, {0.5, 0.49, 0.46}, rock, o);
  }
  lathe(out, 0, 0, {{CI_CENTRE, y0}, {CI_CENTRE * 1.05, y0 + 0.4}, {CI_CENTRE * 0.7, y0 + 0.85}, {0.05, y0 + 0.95}}, 8, {0.42, 0.41, 0.4}, rock);
}

// sf-memorials.ts:142 VIGILANTE
constexpr double VG_BELLH = 0.85, VG_BELLR = 0.5, VG_POSTH = 2.6, VG_SPAN = 1.6, VG_POST = 0.2, VG_PAD = 1.4;
// sf-memorials.ts:143 vigilanteBell
inline void vigilanteBell(MeshBuilder& out, const Fit& fit) {
  const double y0 = ground(fit)(0, 0), w = surfaceTag("planks");
  box(out, 0, y0 - 0.15, 0, VG_PAD, 0.2, VG_PAD * 0.7, CONCRETE, surfaceTag("concrete"));
  for (int s : {-1, 1}) {
    strut(out, {s * (VG_SPAN / 2 + 0.25), y0 + 0.05, 0}, {s * VG_SPAN / 2, y0 + VG_POSTH, 0}, VG_POST, VG_POST, WOOD, w);
    strut(out, {s * (VG_SPAN / 2 + 0.25), y0 + 0.05, -0.5}, {s * VG_SPAN / 2, y0 + VG_POSTH * 0.6, 0}, VG_POST * 0.7, VG_POST * 0.7, WOOD, w);
    strut(out, {s * (VG_SPAN / 2 + 0.25), y0 + 0.05, 0.5}, {s * VG_SPAN / 2, y0 + VG_POSTH * 0.6, 0}, VG_POST * 0.7, VG_POST * 0.7, WOOD, w);
  }
  box(out, 0, y0 + VG_POSTH + 0.12, 0, VG_SPAN / 2 + 0.3, 0.13, 0.15, WOOD, w);
  bell(out, 0, y0 + VG_POSTH - 0.05, 0, VG_BELLH, VG_BELLR);
}

// sf-memorials.ts:157 LIBERTY
constexpr double LB_PIERW = 0.45, LB_ARCHH = 2.3, LB_SPAN = 1.5, LB_BELLH = 1.0, LB_BELLR = 0.58;
// sf-memorials.ts:158 mexicoLibertyBell
inline void mexicoLibertyBell(MeshBuilder& out, const Fit& fit) {
  const double y0 = ground(fit)(0, 0), gr = surfaceTag("granite");
  const double bw = 2.2, bd = 1.2, bh = 0.9;
  box(out, 0, y0 - 0.3 + (bh + 0.3) / 2, 0, bw / 2, (bh + 0.3) / 2, bd / 2, GRANITE, gr);
  const double yb = y0 + bh;
  for (int s : {-1, 1}) box(out, s * (LB_SPAN / 2 + LB_PIERW / 2), yb + LB_ARCHH / 2, 0, LB_PIERW / 2, LB_ARCHH / 2, bd / 2 - 0.15, GRANITE_PALE, gr);
  box(out, 0, yb + LB_ARCHH + 0.25, 0, LB_SPAN / 2 + LB_PIERW, 0.25, bd / 2 - 0.1, GRANITE_PALE, gr);
  box(out, 0, yb + LB_ARCHH + 0.62, 0, 0.25, 0.12, bd / 2 - 0.2, GRANITE, gr);
  bell(out, 0, yb + LB_ARCHH, 0, LB_BELLH, LB_BELLR);
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "ussSanFranciscoMemorial") ussSanFranciscoMemorial(out, f);
  else if (k == "westCoastMemorial") westCoastMemorial(out, f);
  else if (k == "amundsenStele") amundsenStele(out, f);
  else if (k == "veteransMemorial") veteransMemorial(out, f);
  else if (k == "koreanWarMemorial") koreanWarMemorial(out, f);
  else if (k == "circleOfFriends") circleOfFriends(out, f);
  else if (k == "vigilanteBell") vigilanteBell(out, f);
  else if (k == "mexicoLibertyBell") mexicoLibertyBell(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) {
  return k == "ussSanFranciscoMemorial" || k == "westCoastMemorial" || k == "amundsenStele" || k == "veteransMemorial" ||
         k == "koreanWarMemorial" || k == "circleOfFriends" || k == "vigilanteBell" || k == "mexicoLibertyBell";
}

}  // namespace sf_memorials_ts
}  // namespace geo
