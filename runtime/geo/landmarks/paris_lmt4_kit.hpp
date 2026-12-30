// landmarks/paris/monuments/minor/monument-kit.ts (whole file) + plaza-common.ts (G, circle, octagon, basin, falls, spout). `// monument-kit.ts:N`.
// Names live in geo::mk_ts; options objects become structs whose defaults are the TS `??` defaults.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"
#include "fountain_kit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_tan.hpp"

namespace geo {
namespace mk_ts {
constexpr double PI = 3.141592653589793;
constexpr double G = 0.5;   // plaza-common.ts:12
using monuments::ccw;
using monuments::walls;

// plaza-common.ts:15 A ring of `n` points, radius r, anticlockwise.
inline Ring circle(double r, int n = 28) {
  Ring out;
  for (int i = 0; i < n; i++) {
    const double a = (double(i) / n) * PI * 2;
    out.push_back({jsCos(a) * r, jsSin(a) * r});
  }
  return out;
}

// plaza-common.ts:24 A regular octagon whose flats face +-x, +-z and the diagonals.
inline Ring octagon(double r) {
  const double k = r * jsTan(PI / 8);
  return ccw(Ring{{r, -k}, {r, k}, {k, r}, {-k, r}, {-r, k}, {-r, -k}, {-k, -r}, {k, -r}});
}

// plaza-common.ts:34 A basin of any plan: wall y0..y1, a rim, water just under the rim.
inline void basin(MeshBuilder& out, const Ring& plan, const Ring& inner, double y0, double y1, const Rgb& stone, const Rgb& water) {
  if (fkit::on() && y1 - std::max(y0, 0.0) > 0.25) fkit::kerbWall(out, plan, inner, y0, y1, stone, y1 - 0.07); else   // (port) fountain_kit.hpp
  walls(out, plan, y0, y1, stone);
  Ring ic = ccw(inner);
  Ring ir(ic.rbegin(), ic.rend());
  capPolygonWithHoles(out, {ccw(plan), ir}, y1, stone, FIXED);
  capPolygonWithHoles(out, {ccw(inner)}, y1 - 0.07, water, FIXED);
}

// plaza-common.ts:41 A sheet of water down a basin's wall.
inline void falls(MeshBuilder& out, const Ring& plan, double y0, double y1, const Rgb& c) {
  if (fkit::on()) return fkit::veil(out, plan, y0, y1);   // (port)
  const Ring r = ccw(plan);
  double sx = 0, sz = 0;
  for (const P2& p : r) sx += p.x;
  for (const P2& p : r) sz += p.z;
  const double cx = sx / r.size();
  const double cz = sz / r.size();
  Ring o;
  for (const P2& p : r) o.push_back({cx + (p.x - cx) * 1.012, cz + (p.z - cz) * 1.012});
  walls(out, o, y0, y1, c);
}

// plaza-common.ts:48 An arc of water from a to b, rising `rise` over the straight line between them.
inline void spout(MeshBuilder& out, const V3& a, const V3& b, double rise, double r, const Rgb& c) {
  if (fkit::on()) return fkit::spray(out, a, b, rise, r);   // (port)
  const int n = 5;
  V3 p = a;
  for (int i = 1; i <= n; i++) {
    const double t = double(i) / n;
    const V3 q{a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t + 4 * rise * t * (1 - t), a[2] + (b[2] - a[2]) * t};
    beam(out, p, q, r, c);
    p = q;
  }
}

// monument-kit.ts:20 wallRun
struct WallRunO {
  double x0 = 0, x1 = 0, y0 = 0, y1 = 0, t = 0;
  Rgb stone{0, 0, 0};
  double course = 0;                  // 0 = none
  std::optional<Rgb> mortar, coping;
  std::optional<double> cope, over;
};
inline void wallRun(MeshBuilder& out, const WallRunO& o) {
  const double h = o.t / 2;
  block(out, o.x0, o.x1, -h, h, o.y0, o.y1, o.stone);
  if (o.course != 0) {
    const Rgb m = o.mortar ? *o.mortar : shade(o.stone, 0.72);
    for (double y = o.y0 + o.course; y < o.y1 - 0.05; y += o.course) {
      block(out, o.x0, o.x1, -h - 0.02, -h, y, y + 0.03, m);
      block(out, o.x0, o.x1, h, h + 0.02, y, y + 0.03, m);
    }
  }
  if (o.coping) {
    const double ov = o.over ? *o.over : 0.06;
    roof(out, o.x0 - ov, o.x1 + ov, -h - ov, h + ov, o.y1, o.cope ? *o.cope : 0.22, 0, h * 0.55, *o.coping);
  }
}

// monument-kit.ts:42 plaque
struct PlaqueO {
  double x = 0, z = 0, y0 = 0, w = 0, h = 0;
  Rgb panel{0, 0, 0};
  std::optional<Rgb> frame;
  double fw = 0.06;
  std::optional<Rgb> letters;
  std::vector<double> lines;
};
inline void plaque(MeshBuilder& out, const PlaqueO& o) {
  const double fw = o.fw;
  const double d = 0.05;
  if (o.frame) block(out, o.x - o.w / 2 - fw, o.x + o.w / 2 + fw, o.z - d - 0.02, o.z, o.y0 - fw, o.y0 + o.h + fw, *o.frame);
  block(out, o.x - o.w / 2, o.x + o.w / 2, o.z - d - 0.04, o.z, o.y0, o.y0 + o.h, o.panel);
  const std::vector<double>& rows = o.lines;
  if (!o.letters || rows.empty()) return;
  const double step = (o.h * 0.8) / double(rows.size());
  for (size_t i = 0; i < rows.size(); i++) {
    const double f = rows[i];
    if (f <= 0) continue;
    const double yc = o.y0 + o.h * 0.9 - step * (double(i) + 0.5);
    const double lw = o.w * 0.86 * f;
    block(out, o.x - lw / 2, o.x + lw / 2, o.z - d - 0.055, o.z - d - 0.04, yc - step * 0.28, yc + step * 0.28, *o.letters);
  }
}

// monument-kit.ts:60 pavedPatch
inline void pavedPatch(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c, double pitch = 0.9, std::optional<Rgb> jointO = std::nullopt) {
  const Rgb joint = jointO ? *jointO : shade(c, 0.78);
  block(out, x0, x1, z0, z1, y0, y1, c);
  if (pitch <= 0) return;
  for (double x = x0 + pitch / 2; x < x1; x += pitch) block(out, x - 0.012, x + 0.012, z0, z1, y1, y1 + 0.006, joint);
  for (double z = z0 + pitch / 2; z < z1; z += pitch) block(out, x0, x1, z - 0.012, z + 0.012, y1, y1 + 0.006, joint);
}

// monument-kit.ts:68 kerbedBed
struct KerbedBedO {
  double x0 = 0, x1 = 0, z0 = 0, z1 = 0, y = 0;
  Rgb kerb{0, 0, 0};
  double kw = 0.18, kh = 0.16;
  Rgb soil{0, 0, 0};
  std::vector<Rgb> plants;
  int n = 20;
  double seed = 7;
  double top = 0.5;
};
inline void kerbedBed(MeshBuilder& out, const KerbedBedO& o) {
  const double kw = o.kw;
  const double kh = o.kh;
  block(out, o.x0, o.x1, o.z0, o.z1, o.y, o.y + kh, o.kerb);
  block(out, o.x0 + kw, o.x1 - kw, o.z0 + kw, o.z1 - kw, o.y + kh, o.y + kh + 0.02, o.soil);
  double s = o.seed;
  auto rnd = [&]() { s = std::fmod(s * 16807, 2147483647); return s / 2147483647; };
  const int n = o.n;
  for (int i = 0; i < n; i++) {
    const Rgb c = o.plants[size_t(std::floor(rnd() * double(o.plants.size())))];
    const double r = 0.14 + rnd() * 0.22;
    const double x = o.x0 + kw + r + rnd() * std::max(0.0, o.x1 - o.x0 - 2 * kw - 2 * r);
    const double z = o.z0 + kw + r + rnd() * std::max(0.0, o.z1 - o.z0 - 2 * kw - 2 * r);
    prism(out, x, z, o.y + kh, o.y + kh + o.top * (0.5 + rnd() * 0.6), r, 6, c, FIXED, r * 0.55, true);
  }
}

// monument-kit.ts:86 steppedBase
inline double steppedBase(MeshBuilder& out, double cx, double cz, double y0, const std::vector<std::array<double, 2>>& steps, const Rgb& c, bool round = false) {
  double y = y0;
  for (size_t i = 0; i < steps.size(); i++) {
    const double r = steps[i][0], h = steps[i][1];
    const Rgb col = shade(c, 1 - 0.03 * double(steps.size() - 1 - i));
    if (round) prism(out, cx, cz, y, y + h, r, 24, col, FIXED, r, true);
    else block(out, cx - r, cx + r, cz - r, cz + r, y, y + h, col);
    y += h;
  }
  return y;
}

// monument-kit.ts:99 roundBasin
struct RoundBasinO {
  std::optional<double> rim, depth, lip;
  Rgb stone{0, 0, 0}, water{0, 0, 0};
  int sides = 28;
};
inline double roundBasin(MeshBuilder& out, double cx, double cz, double y0, double r, const RoundBasinO& o) {
  const double rim = o.rim ? *o.rim : 0.35;
  const double depth = o.depth ? *o.depth : 0.6;
  const int sides = o.sides;
  auto mv = [&](double rr) { Ring c = circle(rr, sides); for (P2& p : c) p = {p.x + cx, p.z + cz}; return c; };
  basin(out, mv(r), mv(r - rim), y0, y0 + depth, o.stone, o.water);
  if (o.lip && *o.lip != 0) {
    const Rgb lc = shade(o.stone, 1.06);
    walls(out, mv(r + 0.06), y0 + depth, y0 + depth + *o.lip, lc);
    Ring ic = ccw(mv(r - rim));
    Ring ir(ic.rbegin(), ic.rend());
    capPolygonWithHoles(out, {ccw(mv(r + 0.06)), ir}, y0 + depth + *o.lip, lc, FIXED);
  }
  return y0 + depth;
}

// monument-kit.ts:113 obelisk
struct ObeliskO {
  double w0 = 0, w1 = 0;
  int sides = 4;
  Rgb c{0, 0, 0};
  double tip = 0;                    // 0 = none
  std::optional<Rgb> tipC;
  double turn = 0;
};
inline void obelisk(MeshBuilder& out, double cx, double cz, double y0, double y1, const ObeliskO& o) {
  const int n = o.sides;
  const double k = n == 4 ? 0.7071067811865476 : 1 / std::sqrt(3.0);
  const double phase = (n == 4 ? PI / 4 : 0) + o.turn;
  prism(out, cx, cz, y0, y1, o.w0 * k, n, o.c, FIXED, o.w1 * k, true, phase);
  if (o.tip != 0) prism(out, cx, cz, y1, y1 + o.tip, o.w1 * k, n, o.tipC ? *o.tipC : o.c, FIXED, 0, true, phase);
}

// monument-kit.ts:123 batteredTower
inline void batteredTower(MeshBuilder& out, double cx, double cz, double y0, double y1, double h0, double h1, const Rgb& c, double course = 0) {
  const double k = 0.7071067811865476;
  prism(out, cx, cz, y0, y1, 2 * h0 * k, 4, c, FIXED, 2 * h1 * k, true, PI / 4);
  if (course == 0) return;
  const Rgb m = shade(c, 0.8);
  for (double y = y0 + course; y < y1 - 0.1; y += course) {
    const double h = h0 + (h1 - h0) * ((y - y0) / (y1 - y0)) + 0.012;
    block(out, cx - h, cx + h, cz - h, cz + h, y, y + 0.025, m);
  }
}

// monument-kit.ts:135 firePot
struct FirePotO {
  std::optional<double> r, block;
  Rgb stone{0, 0, 0}, bronze{0, 0, 0};
};
inline double firePot(MeshBuilder& out, double cx, double cz, double y0, const FirePotO& o) {
  const double r = o.r ? *o.r : 0.8;
  const double bh = o.block ? *o.block : 0.5;
  geo::block(out, cx - r * 0.85, cx + r * 0.85, cz - r * 0.85, cz + r * 0.85, y0, y0 + bh, o.stone);
  const double y = y0 + bh;
  prism(out, cx, cz, y, y + 0.25, r * 0.4, 12, o.bronze, FIXED, r * 0.55, true);
  prism(out, cx, cz, y + 0.25, y + 0.7, r * 0.55, 16, o.bronze, FIXED, r, true);
  prism(out, cx, cz, y + 0.7, y + 0.95, r, 16, o.bronze, FIXED, r * 0.82, true);
  prism(out, cx, cz, y + 0.95, y + 1.02, r * 0.88, 16, shade(o.bronze, 0.6), FIXED, r * 0.88, true);
  return y + 1.02;
}

// monument-kit.ts:148 drumPedestal
struct DrumPedestalO {
  std::optional<double> r, h;
  Rgb drum{0, 0, 0}, trim{0, 0, 0};
};
inline double drumPedestal(MeshBuilder& out, double cx, double cz, double y0, const DrumPedestalO& o) {
  const double r = o.r ? *o.r : 0.75;
  const double h = o.h ? *o.h : 0.9;
  prism(out, cx, cz, y0, y0 + 0.12, r * 1.18, 20, o.trim, FIXED, r * 1.18, true);
  prism(out, cx, cz, y0 + 0.12, y0 + 0.12 + h, r, 20, o.drum, FIXED, r, true);
  prism(out, cx, cz, y0 + 0.12 + h, y0 + 0.2 + h, r * 1.14, 20, o.trim, FIXED, r * 1.14, true);
  return y0 + 0.2 + h;
}

// monument-kit.ts:157 fountainBowl
struct FountainBowlO {
  std::optional<double> depth, stem, drop;
  int sides = 32;
  Rgb body{0, 0, 0}, water{0, 0, 0};
};
inline double fountainBowl(MeshBuilder& out, double cx, double cz, double y0, double r, const FountainBowlO& o) {
  const double d = o.depth ? *o.depth : 1.0;
  const double stem = o.stem ? *o.stem : 0.5;
  const int n = o.sides;
  const double top = y0 + d;
  column_ts::lathe(out, cx, cz, {{stem, y0}, {r * 0.45, y0 + d * 0.12}, {r * 0.8, y0 + d * 0.35}, {r * 0.97, y0 + d * 0.7}, {r, y0 + d * 0.86}, {r * 1.03, y0 + d * 0.9}, {r * 1.03, top}, {r * 0.93, top + 0.03}}, n, o.body);
  const double dr = o.drop ? *o.drop : 0.12;
  prism(out, cx, cz, top - dr, top - dr + 0.01, r * 0.93, n, o.water, FIXED, r * 0.93, true);
  return top;
}

// monument-kit.ts:171 jetRing
struct JetRingO {
  std::optional<double> rise, r;
  Rgb c{0, 0, 0};
  double phase = 0;
};
inline void jetRing(MeshBuilder& out, double cx, double cz, int n, double r0, double y0, double r1, double y1, const JetRingO& o) {
  for (int i = 0; i < n; i++) {
    const double a = (double(i) / n) * PI * 2 + o.phase;
    spout(out, V3{cx + jsSin(a) * r0, y0, cz + jsCos(a) * r0}, V3{cx + jsSin(a) * r1, y1, cz + jsCos(a) * r1}, o.rise ? *o.rise : 0.25, o.r ? *o.r : 0.025, o.c);
  }
}

// monument-kit.ts:184 sweptTube
inline void sweptTube(MeshBuilder& out, const std::vector<V3>& path, const std::function<double(double)>& rr, int n, const Rgb& c, bool caps = true) {
  struct R { std::vector<V3> p, nn; V3 c, t; };
  std::vector<R> rings;
  for (size_t i = 0; i < path.size(); i++) {
    const V3 a = path[i == 0 ? 0 : i - 1], b = path[std::min(path.size() - 1, i + 1)];
    V3 t{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    const double tl = jsOr1(jsHypot({t[0], t[1], t[2]}));
    t = {t[0] / tl, t[1] / tl, t[2] / tl};
    V3 s{t[2], 0, -t[0]};
    const double sl = jsHypot({s[0], s[2]});
    s = sl < 1e-3 ? V3{1, 0, 0} : V3{s[0] / sl, 0, s[2] / sl};
    const V3 u{t[1] * s[2] - t[2] * s[1], t[2] * s[0] - t[0] * s[2], t[0] * s[1] - t[1] * s[0]};
    const double r = rr(double(i) / double(path.size() - 1));
    std::vector<V3> p, nn;
    for (int k = 0; k < n; k++) {
      const double th = (double(k) / n) * PI * 2;
      const V3 d{s[0] * jsCos(th) + u[0] * jsSin(th), s[1] * jsCos(th) + u[1] * jsSin(th), s[2] * jsCos(th) + u[2] * jsSin(th)};
      nn.push_back(d);
      p.push_back({path[i][0] + d[0] * r, path[i][1] + d[1] * r, path[i][2] + d[2] * r});
    }
    rings.push_back({p, nn, path[i], t});
  }
  for (size_t i = 0; i + 1 < rings.size(); i++) {
    const R& A = rings[i];
    const R& B = rings[i + 1];
    for (int k = 0; k < n; k++) {
      const int k2 = (k + 1) % n;
      const V3 m{A.nn[k][0] + A.nn[k2][0], A.nn[k][1] + A.nn[k2][1], A.nn[k][2] + A.nn[k2][2]};
      const double ml = jsOr1(jsHypot({m[0], m[1], m[2]}));
      out.quad({{A.p[k], A.p[k2], B.p[k2], B.p[k]}}, V3{m[0] / ml, m[1] / ml, m[2] / ml}, UVQ, c, FIXED);
    }
  }
  if (!caps) return;
  for (int ci = 0; ci < 2; ci++) {
    const R& Rg = ci == 0 ? rings.front() : rings.back();
    const double sg = ci == 0 ? -1 : 1;
    const V3 nrm{Rg.t[0] * sg, Rg.t[1] * sg, Rg.t[2] * sg};
    for (int k = 0; k < n; k++) {
      const int k2 = (k + 1) % n;
      out.quad({{Rg.c, Rg.p[k], Rg.p[k2], Rg.c}}, nrm, UVQ, c, FIXED);
    }
  }
}
inline void sweptTube(MeshBuilder& out, const std::vector<V3>& path, double r, int n, const Rgb& c, bool caps = true) {
  sweptTube(out, path, [r](double) { return r; }, n, c, caps);
}

// monument-kit.ts:227 hoop
inline void hoop(MeshBuilder& out, const V3& c, const V3& t, double r, double w, const Rgb& col, int n = 14) {
  const double tl = jsOr1(jsHypot({t[0], t[1], t[2]}));
  const V3 T{t[0] / tl, t[1] / tl, t[2] / tl};
  V3 s{T[2], 0, -T[0]};
  const double sl = jsHypot({s[0], s[2]});
  s = sl < 1e-3 ? V3{1, 0, 0} : V3{s[0] / sl, 0, s[2] / sl};
  const V3 u{T[1] * s[2] - T[2] * s[1], T[2] * s[0] - T[0] * s[2], T[0] * s[1] - T[1] * s[0]};
  auto pt = [&](int k) -> V3 {
    const double th = (double(k) / n) * PI * 2;
    return {c[0] + (s[0] * jsCos(th) + u[0] * jsSin(th)) * r, c[1] + (s[1] * jsCos(th) + u[1] * jsSin(th)) * r, c[2] + (s[2] * jsCos(th) + u[2] * jsSin(th)) * r};
  };
  for (int k = 0; k < n; k++) beam(out, pt(k), pt(k + 1), w, col);
}

// monument-kit.ts:240 finPlate
struct FinPlateO { double h = 0, len = 0, thick = 0; Rgb c{0, 0, 0}; };
inline void finPlate(MeshBuilder& out, const V3& base, const V3& lean, const V3& side, const FinPlateO& o) {
  const double hl = o.len / 2, ht = o.thick / 2;
  for (int sgi = 0; sgi < 2; sgi++) {
    const double sg = sgi == 0 ? -1 : 1;
    const V3 so{side[0] * ht * sg, side[1] * ht * sg, side[2] * ht * sg};
    auto P = [&](double a, double h) -> V3 { return {base[0] + lean[0] * a + so[0], base[1] + h + so[1], base[2] + lean[2] * a + so[2]}; };
    out.quad({{P(-hl, 0), P(hl, 0), P(hl * 0.35, o.h), P(-hl * 0.55, o.h * 0.8)}}, V3{side[0] * sg, side[1] * sg, side[2] * sg}, UVQ, o.c, FIXED);
  }
  auto P2f = [&](double a, double h, double sg) -> V3 { return {base[0] + lean[0] * a + side[0] * ht * sg, base[1] + h, base[2] + lean[2] * a + side[2] * ht * sg}; };
  out.quad({{P2f(-hl * 0.55, o.h * 0.8, -1), P2f(hl * 0.35, o.h, -1), P2f(hl * 0.35, o.h, 1), P2f(-hl * 0.55, o.h * 0.8, 1)}}, V3{0, 1, 0}, UVQ, o.c, FIXED);
}

// monument-kit.ts:263 hittorffFountain
struct HittorffO {
  double basinR = 0;
  std::optional<double> wall, rim, pedW, pedH, neckH, vasqueR, vasqueDepth, fall, jetH, pedBase;
  std::optional<int> masks, dolphins;
  Rgb stone{0, 0, 0}, metal{0, 0, 0}, water{0, 0, 0}, jet{0, 0, 0};
};
struct HittorffR { double rim, plinthTop; };
inline HittorffR hittorffFountain(MeshBuilder& out, double cx, double cz, double y0, const HittorffO& o) {
  const double wall = o.wall ? *o.wall : 0.75, rim = o.rim ? *o.rim : 0.32;
  const double pedW = o.pedW ? *o.pedW : 1.5, pedH = o.pedH ? *o.pedH : 0.85, neckH = o.neckH ? *o.neckH : 0.95;
  const double vR = o.vasqueR ? *o.vasqueR : 2.0, vD = o.vasqueDepth ? *o.vasqueDepth : 0.62;
  const double yBase = y0 + (o.pedBase ? *o.pedBase : 0.25);
  { RoundBasinO rb; rb.rim = rim; rb.depth = wall; rb.lip = 0.06; rb.stone = o.stone; rb.water = o.water; rb.sides = 40; roundBasin(out, cx, cz, y0, o.basinR, rb); }
  const Rgb jc = shade(o.stone, 0.8);
  const int nj = int(jsRound((PI * 2 * o.basinR) / 0.95));
  for (int i = 0; i < nj; i++) {
    const double a = (double(i) / nj) * PI * 2;
    prism(out, cx + jsSin(a) * o.basinR, cz + jsCos(a) * o.basinR, y0 + 0.08, y0 + wall - 0.04, 0.03, 4, jc, FIXED, 0.03, true);
  }
  const double rc = (pedW / 2) / jsCos(PI / 8);
  prism(out, cx, cz, y0, yBase, rc * 1.25, 8, shade(o.stone, 0.95), FIXED, rc * 1.25, true, PI / 8);
  prism(out, cx, cz, yBase, yBase + 0.1, rc * 1.12, 8, shade(o.metal, 0.9), FIXED, rc * 1.12, true, PI / 8);
  const double yb = yBase + 0.1, yt = yBase + pedH;
  prism(out, cx, cz, yb, yt, rc, 8, o.metal, FIXED, rc * 0.96, true, PI / 8);
  prism(out, cx, cz, yt, yt + 0.1, rc * 1.12, 8, shade(o.metal, 1.08), FIXED, rc * 1.12, true, PI / 8);
  const Rgb pc = shade(o.metal, 0.82), sc = shade(o.metal, 1.14);
  for (int i = 0; i < 8; i++) {
    const double a = (double(i) / 8) * PI * 2, s = jsSin(a), c = jsCos(a);
    const double ap = pedW / 2 + 0.012;
    auto P = [&](double u, double y) -> V3 { return {cx + s * ap + c * u, y, cz + c * ap - s * u}; };
    const double hw = pedW * 0.36, ya = yb + 0.12, yz = yt - 0.14;
    out.quad({{P(-hw, ya), P(hw, ya), P(hw, yz), P(-hw, yz)}}, V3{s, 0, c}, UVQ, pc, FIXED);
    const double ap2 = ap + 0.01;
    auto Q = [&](double u, double y) -> V3 { return {cx + s * ap2 + c * u, y, cz + c * ap2 - s * u}; };
    const double hs = pedW * 0.2, ys = yb + 0.22, yu = yt - 0.24;
    out.quad({{Q(-hs * 0.35, ys), Q(hs * 0.35, ys), Q(hs, yu), Q(-hs, yu)}}, V3{s, 0, c}, UVQ, sc, FIXED);
    for (double k : {-0.5, 0.0, 0.5}) out.quad({{Q(k * hs - 0.015, ys + 0.03), Q(k * hs + 0.015, ys + 0.03), Q(k * hs * 1.8 + 0.015, yu - 0.02), Q(k * hs * 1.8 - 0.015, yu - 0.02)}}, V3{s, 0, c}, UVQ, pc, FIXED);
  }
  const double yn = yt + 0.1, yv = yn + neckH;
  column_ts::lathe(out, cx, cz, {{rc * 0.78, yn}, {rc * 0.9, yn + neckH * 0.2}, {rc * 0.78, yn + neckH * 0.45}, {rc * 0.5, yn + neckH * 0.72}, {rc * 0.42, yv}}, 24, o.metal);
  for (int i = 0; i < 12; i++) {
    const double a = (double(i) / 12) * PI * 2;
    beam(out, V3{cx + jsSin(a) * rc * 0.82, yn + neckH * 0.15, cz + jsCos(a) * rc * 0.82}, V3{cx + jsSin(a) * rc * 0.62, yn + neckH * 0.62, cz + jsCos(a) * rc * 0.62}, 0.05, shade(o.metal, 1.12));
  }
  const int nd = o.dolphins ? *o.dolphins : 4;
  for (int i = 0; i < nd; i++) {
    const double a = ((double(i) + 0.5) / nd) * PI * 2, s = jsSin(a), c = jsCos(a);
    auto P = [&](double rr, double y) -> V3 { return {cx + s * rr, y, cz + c * rr}; };
    sweptTube(out, {P(rc * 0.98, yn + neckH * 0.1), P(rc * 0.82, yn + neckH * 0.3), P(rc * 0.74, yn + neckH * 0.55), P(rc * 0.9, yn + neckH * 0.78), P(rc * 1.2, yn + neckH * 0.9)},
              [](double t) { return 0.11 * (1 - 0.6 * t) + 0.03; }, 8, shade(o.metal, 1.05));
  }
  FountainBowlO fb; fb.depth = vD; fb.stem = rc * 0.42; fb.drop = 0.1; fb.sides = 36; fb.body = o.metal; fb.water = o.water;
  const double rimY = fountainBowl(out, cx, cz, yv, vR, fb);
  const int nm = o.masks ? *o.masks : 12;
  for (int i = 0; i < nm; i++) {
    const double a = (double(i) / nm) * PI * 2, s = jsSin(a), c = jsCos(a);
    prism(out, cx + s * vR * 1.02, cz + c * vR * 1.02, rimY - 0.24, rimY + 0.06, 0.12, 6, shade(o.metal, 1.12), FIXED, 0.11, true);
    prism(out, cx + s * vR * 1.04, cz + c * vR * 1.04, rimY - 0.16, rimY + 0.0, 0.06, 5, shade(o.metal, 0.8), FIXED, 0.06, true);
  }
  const double fall = o.fall ? *o.fall : 0.05;
  { JetRingO j; j.rise = fall; j.r = 0.02; j.c = o.jet; jetRing(out, cx, cz, 56, vR * 1.0, rimY - 0.05, std::min(o.basinR - rim - 0.15, vR + 0.35), y0 + wall - 0.06, j); }
  if (o.jetH) {
    const double jh = *o.jetH;
    prism(out, cx, cz, rimY - 0.05, rimY + 0.12, 0.3, 12, shade(o.metal, 0.9), FIXED, 0.22, true);
    column_ts::lathe(out, cx, cz, {{0.05, rimY + 0.1}, {0.035, rimY + 0.1 + jh * 0.6}, {0.02, rimY + 0.1 + jh}}, 8, o.jet);
    { JetRingO j; j.rise = 0.25; j.r = 0.014; j.c = o.jet; jetRing(out, cx, cz, 10, 0.12, rimY + 0.1 + jh, 0.7, rimY - 0.04, j); }
    return {rimY, rimY + 0.12};
  }
  const double tuft = rimY + 0.04;
  prism(out, cx, cz, rimY, tuft + 0.1, 0.5, 12, shade(o.metal, 0.9), FIXED, 0.42, true);
  for (int i = 0; i < 14; i++) {
    const double a = (double(i) / 14) * PI * 2;
    beam(out, V3{cx + jsSin(a) * 0.3, tuft + 0.05, cz + jsCos(a) * 0.3}, V3{cx + jsSin(a) * 0.6, tuft + 0.45 + double(i % 3) * 0.08, cz + jsCos(a) * 0.6}, 0.04, shade(o.metal, 1.1));
  }
  prism(out, cx, cz, tuft + 0.1, tuft + 0.38, 0.38, 14, o.metal, FIXED, 0.3, true);
  return {rimY, tuft + 0.38};
}

// monument-kit.ts:341 tiltedSlab
struct TiltedSlabO { double yawDeg = 0, pitchDeg = 0, len = 0, wid = 0, thick = 0; Rgb c{0, 0, 0}; };
inline void tiltedSlab(MeshBuilder& out, double ax, double ay, double az, const TiltedSlabO& o) {
  const double y = (o.yawDeg * PI) / 180, p = (o.pitchDeg * PI) / 180;
  const V3 d{jsCos(y), 0, jsSin(y)};
  const V3 u{d[0] * jsCos(p), jsSin(p), d[2] * jsCos(p)};
  const V3 w{-jsSin(y), 0, jsCos(y)};
  const V3 n{-d[0] * jsSin(p), jsCos(p), -d[2] * jsSin(p)};
  auto C = [&](double a, double b, double t) -> V3 {
    return {ax + u[0] * a * o.len + w[0] * (b - 0.5) * o.wid + n[0] * t * o.thick,
            ay + u[1] * a * o.len + w[1] * (b - 0.5) * o.wid + n[1] * t * o.thick,
            az + u[2] * a * o.len + w[2] * (b - 0.5) * o.wid + n[2] * t * o.thick};
  };
  const Rgb side = shade(o.c, 0.78);
  auto face = [&](const std::array<V3, 4>& pts, const V3& nn, const Rgb& c) { out.quad(pts, nn, UVQ, c, FIXED); };
  auto neg = [](const V3& v) -> V3 { return {-v[0], -v[1], -v[2]}; };
  face({{C(0, 0, 1), C(1, 0, 1), C(1, 1, 1), C(0, 1, 1)}}, n, o.c);
  face({{C(0, 0, 0), C(1, 0, 0), C(1, 1, 0), C(0, 1, 0)}}, neg(n), shade(o.c, 0.6));
  face({{C(1, 0, 0), C(1, 1, 0), C(1, 1, 1), C(1, 0, 1)}}, u, side);
  face({{C(0, 0, 0), C(0, 1, 0), C(0, 1, 1), C(0, 0, 1)}}, neg(u), side);
  face({{C(0, 0, 0), C(1, 0, 0), C(1, 0, 1), C(0, 0, 1)}}, neg(w), shade(o.c, 0.7));
  face({{C(0, 1, 0), C(1, 1, 0), C(1, 1, 1), C(0, 1, 1)}}, w, shade(o.c, 0.7));
}

// monument-kit.ts:366 stadiumPlan
inline Ring stadiumPlan(double cx, double cz, double hl, double hw, int n = 10) {
  Ring o;
  const double s = hl - hw;
  for (int i = 0; i <= n; i++) {
    const double a = -PI / 2 + (double(i) / n) * PI;
    o.push_back({cx + s + jsCos(a) * hw, cz + jsSin(a) * hw});
  }
  for (int i = 0; i <= n; i++) {
    const double a = PI / 2 + (double(i) / n) * PI;
    o.push_back({cx - s + jsCos(a) * hw, cz + jsSin(a) * hw});
  }
  return o;
}

// monument-kit.ts:380 blob
struct BlobO { double yawDeg = 0, pitchDeg = 0; std::optional<double> tag; int rings = 10, segs = 16; };
inline void blob(MeshBuilder& out, const V3& c, const V3& r, const Rgb& col, const BlobO& o = {}) {
  const int rings = o.rings, segs = o.segs;
  const double tag = o.tag ? *o.tag : FIXED;
  const double yw = (o.yawDeg * PI) / 180, pt = (o.pitchDeg * PI) / 180;
  auto rot = [&](const V3& v) -> V3 {
    const double x1 = v[0] * jsCos(pt) - v[1] * jsSin(pt), y1 = v[0] * jsSin(pt) + v[1] * jsCos(pt);
    return {x1 * jsCos(yw) - v[2] * jsSin(yw), y1, x1 * jsSin(yw) + v[2] * jsCos(yw)};
  };
  struct PN { V3 p, n; };
  auto at = [&](int i, int j) -> PN {
    const double t = (double(i) / rings) * PI, a = (double(j) / segs) * PI * 2;
    const V3 u{jsSin(t) * jsCos(a), jsCos(t), jsSin(t) * jsSin(a)};
    const V3 p = rot({u[0] * r[0], u[1] * r[1], u[2] * r[2]});
    const V3 n = rot({u[0] / r[0], u[1] / r[1], u[2] / r[2]});
    const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
    return {{c[0] + p[0], c[1] + p[1], c[2] + p[2]}, {n[0] / l, n[1] / l, n[2] / l}};
  };
  for (int i = 0; i < rings; i++) {
    for (int j = 0; j < segs; j++) {
      const PN a = at(i, j), b = at(i + 1, j), d = at(i + 1, j + 1), e = at(i, j + 1);
      const V3 m{a.n[0] + b.n[0] + d.n[0] + e.n[0], a.n[1] + b.n[1] + d.n[1] + e.n[1], a.n[2] + b.n[2] + d.n[2] + e.n[2]};
      const double ml = jsOr1(jsHypot({m[0], m[1], m[2]}));
      out.quad({{a.p, e.p, d.p, b.p}}, V3{m[0] / ml, m[1] / ml, m[2] / ml}, UVQ, col, tag);
    }
  }
}

// monument-kit.ts:406 limb
inline V3 limb(MeshBuilder& out, const V3& a, const V3& b, double r0, double r1, const Rgb& col, double bend = 0, const V3& side = {0, 1, 0}, int n = 6) {
  std::vector<V3> path;
  for (int i = 0; i <= n; i++) {
    const double t = double(i) / n, s = jsSin(t * PI) * bend;
    path.push_back({a[0] + (b[0] - a[0]) * t + side[0] * s, a[1] + (b[1] - a[1]) * t + side[1] * s, a[2] + (b[2] - a[2]) * t + side[2] * s});
  }
  sweptTube(out, path, [r0, r1](double t) { return r0 + (r1 - r0) * t; }, r0 > 0.25 ? 10 : 6, col);
  return b;
}

// monument-kit.ts:416 taperedPlate
inline void taperedPlate(MeshBuilder& q, const V3& a, const V3& b, const V3& s, double w0, double w1, double t, const Rgb& c, double tag) {
  const V3 d{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  V3 n{d[1] * s[2] - d[2] * s[1], d[2] * s[0] - d[0] * s[2], d[0] * s[1] - d[1] * s[0]};
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  n = {n[0] / l, n[1] / l, n[2] / l};
  auto P = [&](const V3& p, double w, double k, double side) -> V3 { return {p[0] + s[0] * w * k + n[0] * t * side, p[1] + s[1] * w * k + n[1] * t * side, p[2] + s[2] * w * k + n[2] * t * side}; };
  for (double side : {-1.0, 1.0}) {
    const V3 nn{n[0] * side, n[1] * side, n[2] * side};
    q.quad({{P(a, w0 / 2, -1, side), P(a, w0 / 2, 1, side), P(b, w1 / 2, 1, side), P(b, w1 / 2, -1, side)}}, nn, UVQ, c, tag);
  }
  for (double k : {-1.0, 1.0}) {
    q.quad({{P(a, w0 / 2, k, -1), P(a, w0 / 2, k, 1), P(b, w1 / 2, k, 1), P(b, w1 / 2, k, -1)}}, V3{s[0] * k, s[1] * k, s[2] * k}, UVQ, c, tag);
  }
}

}  // namespace mk_ts
}  // namespace geo
