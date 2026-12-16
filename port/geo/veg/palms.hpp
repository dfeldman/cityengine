// geo::palm — src/render/palms.ts, the generated palms (canary, fan, queen, windmill, spiky/cabbage tree, tree fern). Line-by-line port of
// the geometry only (palmModel's Babylon meshes/materials/textures are the renderer's: three parts a level of detail, trunk / collar / leaves,
// each its own material — TEXTURES below says which PNG each wears). Every `r()` call is hoisted to a named local in SOURCE order: JS evaluates
// argument lists left to right, C++ does not. palms.ts:LINE tags below.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include "../jsnum.hpp"
#include "../mesh_builder.hpp"

namespace geo {
namespace palms {

using Rgb = V3;
enum class PalmKind { canary, fan, queen, spiky, windmill, treefern };
inline const char* palmKindName(PalmKind k) {
  switch (k) { case PalmKind::canary: return "canary"; case PalmKind::fan: return "fan"; case PalmKind::queen: return "queen"; case PalmKind::spiky: return "spiky";
               case PalmKind::windmill: return "windmill"; default: return "treefern"; }
}
inline bool palmKindFromName(const std::string& s, PalmKind& k) {
  for (PalmKind c : {PalmKind::canary, PalmKind::fan, PalmKind::queen, PalmKind::spiky, PalmKind::windmill, PalmKind::treefern}) if (s == palmKindName(c)) { k = c; return true; }
  return false;
}
// vegetation.ts:49 PALM_SEEDS: each kind's seed family
inline int palmSeedFamily(PalmKind k) { switch (k) { case PalmKind::canary: return 1; case PalmKind::fan: return 2; case PalmKind::queen: return 3; case PalmKind::spiky: return 4; case PalmKind::windmill: return 5; default: return 6; } }
// vegetation.ts:301 palmOf: `1000 * (PALM_SEEDS[kind] ?? 1) + i * 7919`
inline uint32_t palmSeed(PalmKind k, int i) { return (uint32_t)(1000 * palmSeedFamily(k) + i * 7919); }

// palms.ts:44 (the texture each part wears; the renderer's)
struct PalmTextures { const char *trunk, *collar, *leaf[2]; };
inline PalmTextures palmTextures(PalmKind k) {
  switch (k) {
    case PalmKind::canary: return {"canary-trunk.png", "canary-knob.png", {"canary-frond-a.png", "canary-frond-b.png"}};
    case PalmKind::fan: return {"fan-trunk.png", "fan-skirt.png", {"fan-leaf-a.png", "fan-leaf-b.png"}};
    case PalmKind::queen: return {"queen-trunk.png", "queen-trunk.png", {"queen-frond-a.png", "queen-frond-b.png"}};
    case PalmKind::windmill: return {"fan-skirt.png", "fan-skirt.png", {"fan-leaf-a.png", "fan-leaf-b.png"}};
    case PalmKind::spiky: return {"fan-trunk.png", "fan-skirt.png", {"strap-tuft-a.png", "strap-tuft-b.png"}};
    default: return {"fan-skirt.png", "fan-skirt.png", {"queen-frond-a.png", "queen-frond-b.png"}};
  }
}
// palms.ts:253 palmModel: the leaf texture is `leaves[seed % 2]`; the collar is alpha-cut for fan/spiky/windmill (palmModel's `cutout` flags)
inline const char* palmLeafTexture(PalmKind k, uint32_t seed) { return palmTextures(k).leaf[seed % 2]; }

struct Rng {
  uint32_t s;
  explicit Rng(uint32_t seed) : s(seed) {}
  // palms.ts:41 rng
  double operator()() { s = (s ^ (s >> 15)) * 0x2c1b3c6du + 0x9e3779b9u; return (double)(s % 100000) / 100000; }
};
inline V3 norm(const V3& v) { double l = jsHypot({v[0], v[1], v[2]}); if (l == 0 || std::isnan(l)) l = 1; return {v[0] / l, v[1] / l, v[2] / l}; }
inline V3 add(const V3& a, const V3& b, double k = 1) { return {a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k}; }
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }

inline void quad(MeshBuilder& out, const std::array<V3, 4>& p, const std::array<V2, 4>& uv, const V3& n, const Rgb& c) { out.quad(p, n, uv, c, 0); }  // palms.ts:51

using XFn = std::function<double(double)>;

// palms.ts:58 column
inline void column(MeshBuilder& out, double y0, double y1, double r0, double r1, int sides, int rings, double tile, double wraps, const Rgb& c, const XFn& x) {
  for (int j = 0; j < rings; j++) {
    const double ya = y0 + ((y1 - y0) * j) / rings, yb = y0 + ((y1 - y0) * (j + 1)) / rings;
    const double ra = r0 + ((r1 - r0) * j) / rings, rb = r0 + ((r1 - r0) * (j + 1)) / rings;
    for (int i = 0; i < sides; i++) {
      const double a0 = ((double)i / sides) * M_PI * 2, a1 = ((double)(i + 1) / sides) * M_PI * 2, am = (a0 + a1) / 2;
      quad(out, {V3{x(ya) + std::sin(a0) * ra, ya, std::cos(a0) * ra}, V3{x(ya) + std::sin(a1) * ra, ya, std::cos(a1) * ra},
                 V3{x(yb) + std::sin(a1) * rb, yb, std::cos(a1) * rb}, V3{x(yb) + std::sin(a0) * rb, yb, std::cos(a0) * rb}},
           {V2{((double)i / sides) * wraps, ya / tile}, V2{((double)(i + 1) / sides) * wraps, ya / tile}, V2{((double)(i + 1) / sides) * wraps, yb / tile}, V2{((double)i / sides) * wraps, yb / tile}},
           V3{std::sin(am), (ra - rb) / jsMax(0.01, yb - ya), std::cos(am)}, c);
    }
  }
}

struct FrondPt { V3 p, dir; double t; };
// palms.ts:86 featherFrond
inline void featherFrond(MeshBuilder& out, const V3& base, const V3& centre, double yaw, double pitch, double droop, double len, double halfWidth, double twist,
                         double fold, int segs, const Rgb& c, double uOffset) {
  const V3 fwd0{std::sin(yaw), 0, std::cos(yaw)}, side{std::cos(yaw), 0, -std::sin(yaw)};
  V3 p = base;
  std::vector<FrondPt> pts;
  for (int i = 0; i <= segs; i++) {
    const double t = (double)i / segs, a = pitch - droop * std::pow(t, 1.4);
    const V3 dir{fwd0[0] * std::cos(a), std::sin(a), fwd0[2] * std::cos(a)};
    pts.push_back({p, dir, t});
    p = add(p, dir, len / segs);
  }
  for (int i = 0; i < segs; i++) {
    const FrondPt &A = pts[i], &B = pts[i + 1];
    auto w = [&](double t) { return halfWidth * jsMin(1, 0.35 + t * 5); };
    for (int s : {-1, 1}) {
      auto edge = [&](const FrondPt& q) {
        const double roll = twist * q.t * s;
        const V3 up = norm(cross(q.dir, side));
        const V3 across = add(side, up, std::tan(roll));
        const V3 ac = norm(across);
        return add(add(q.p, ac, s * w(q.t) * std::cos(fold)), up, w(q.t) * std::sin(fold) * -1);
      };
      const V3 eA = edge(A), eB = edge(B), mid = add(A.p, B.p);
      const V3 n = norm(add({mid[0] / 2 - centre[0], mid[1] / 2 - centre[1], mid[2] / 2 - centre[2]}, {0, 1.2, 0}));
      const double v0 = 0.5, v1 = s > 0 ? 0 : 1;
      quad(out, {A.p, B.p, eB, eA}, {V2{uOffset + A.t, v0}, V2{uOffset + B.t, v0}, V2{uOffset + B.t, v1}, V2{uOffset + A.t, v1}}, n, c);
    }
  }
}

// palms.ts:125 fanLeaf
inline void fanLeaf(MeshBuilder& out, const V3& stalkBase, const V3& centre, double yaw, double pitch, double stalk, double R, double cup, int n, const Rgb& c,
                    const Rgb& stalkC, bool flip, double roll) {
  const V3 fwd{std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
  const V3 side = norm({std::cos(yaw), 0, -std::sin(yaw)});
  const V3 up = norm(cross(side, fwd));
  const V3 tip = add(stalkBase, fwd, stalk);
  const V3 sw{side[0] * 0.04, 0, side[2] * 0.04};
  quad(out, {add(stalkBase, sw, -1), add(stalkBase, sw), add(tip, sw), add(tip, sw, -1)}, {V2{0.49, 0.43}, V2{0.51, 0.43}, V2{0.51, 0.45}, V2{0.49, 0.45}}, up, stalkC);
  const V3 face = norm(add(fwd, up, -0.2));
  const V3 pv0 = norm(cross(face, side));
  const V3 planeU = norm(add({side[0] * std::cos(roll), side[1] * std::cos(roll), side[2] * std::cos(roll)}, pv0, std::sin(roll)));
  const V3 planeV = norm(cross(face, planeU));
  auto at = [&](double a, double b) {
    const double k = flip ? -1 : 1;
    V3 q = add(add(tip, planeU, a * R * k), planeV, b * R);
    q = add(q, face, -cup * R * (a * a) + 0.12 * R * b);
    q = add(q, {0, 1, 0}, -0.35 * R * std::pow(jsMax(0, std::fabs(a) - 0.3), 1.5));
    return q;
  };
  for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
    const double a0 = -1 + (2.0 * i) / n, a1 = -1 + (2.0 * (i + 1)) / n, b0 = -1 + (2.0 * j) / n, b1 = -1 + (2.0 * (j + 1)) / n;
    auto uv = [](double a, double b) { return V2{0.5 + a * 0.5, 0.44 + b * 0.5}; };
    const V3 nn = norm(add(add(at((a0 + a1) / 2, (b0 + b1) / 2), centre, -1), {0, 0.8, 0}));
    quad(out, {at(a0, b0), at(a1, b0), at(a1, b1), at(a0, b1)}, {uv(a0, b0), uv(a1, b0), uv(a1, b1), uv(a0, b1)}, nn, c);
  }
}

// palms.ts:167 stem
inline void stem(MeshBuilder& out, const V3& a, const V3& b, double r0, double r1, int sides, double tile, const Rgb& c) {
  const V3 ax = norm(add(b, a, -1));
  const V3 ref = std::fabs(ax[1]) < 0.9 ? V3{0, 1, 0} : V3{1, 0, 0};
  const V3 u = norm(cross(ax, ref)), v = cross(ax, u);
  const double L = jsHypot({b[0] - a[0], b[1] - a[1], b[2] - a[2]});
  for (int i = 0; i < sides; i++) {
    const double t0 = ((double)i / sides) * M_PI * 2, t1 = ((double)(i + 1) / sides) * M_PI * 2;
    auto ring = [&](const V3& p, double r, double t) { return add(add(p, u, std::cos(t) * r), v, std::sin(t) * r); };
    const V3 n = norm(add(add({0, 0, 0}, u, std::cos((t0 + t1) / 2)), v, std::sin((t0 + t1) / 2)));
    quad(out, {ring(a, r0, t0), ring(a, r0, t1), ring(b, r1, t1), ring(b, r1, t0)},
         {V2{(double)i / sides, 0}, V2{(double)(i + 1) / sides, 0}, V2{(double)(i + 1) / sides, L / tile}, V2{(double)i / sides, L / tile}}, n, c);
  }
}

// palms.ts:186 tuft
inline void tuft(MeshBuilder& out, const V3& p, double size, int cards, double spin, const Rgb& c) {
  for (int k = 0; k < cards; k++) {
    const double a = spin + ((double)k / cards) * M_PI;
    const V3 side{std::cos(a), 0, std::sin(a)};
    const double lo = -0.38 * size, hi = 0.62 * size;
    const V3 A = add(add(p, side, -size / 2), {0, 1, 0}, lo), B = add(add(p, side, size / 2), {0, 1, 0}, lo);
    const V3 C = add(add(p, side, size / 2), {0, 1, 0}, hi), D = add(add(p, side, -size / 2), {0, 1, 0}, hi);
    quad(out, {A, B, C, D}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, norm({std::sin(a) * 0.3, 1, -std::cos(a) * 0.3}), c);
  }
}

struct PalmBuild { MeshBuilder trunk, collar, leaves; double top = 0; };

// palms.ts:202 palm(kind, seed, lod): one palm at one level of detail (0 near, 1 mid, 2 far)
inline PalmBuild palm(PalmKind kind, uint32_t seed, int lod) {
  Rng r(seed);
  PalmBuild B;
  MeshBuilder &trunk = B.trunk, &collar = B.collar, &leaves = B.leaves;
  const Rgb white{1, 1, 1};
  const double golden = 2.39996323;
  if (kind == PalmKind::canary) {
    const double h = 8 + r() * 5;
    const double lean = (r() - 0.5) * 0.04;
    const XFn x = [=](double y) { return lean * y; };
    const int sd = lod == 2 ? 6 : 12;
    column(trunk, 0, 0.6, 0.85, 0.62, sd, 1, 1.4, 2, white, x);
    column(trunk, 0.6, h - 0.9, 0.62, 0.55, sd, lod == 0 ? 4 : 1, 1.4, 2, white, x);
    column(collar, h - 0.9, h - 0.3, 0.55, 0.85, sd, 1, 0.6, 3, white, x);
    column(collar, h - 0.3, h + 0.15, 0.85, 0.55, sd, 1, 0.6, 3, white, x);
    const V3 centre{x(h), h + 0.4, 0};
    const int n = lod == 0 ? 64 : lod == 1 ? 34 : 22;
    for (int i = 0; i < n; i++) {
      const double k = ((double)i / n) * 0.8;
      const double yaw = i * golden + (r() - 0.5) * 0.35;
      const double pitch = 0.95 - k * 1.05 + (r() - 0.5) * 0.18;
      const double droop = 0.9 + k * 1.3 + r() * 0.35;
      const double len = (5.0 + k * 1.2) * (0.9 + r() * 0.2);
      const double tone = 0.85 + r() * 0.2;
      const double age = k * k;
      const Rgb c{tone * (1 + age * 0.35), tone * (1 - age * 0.08), tone * (1 - age * 0.25)};
      const V3 start = add(centre, {std::sin(yaw), 0, std::cos(yaw)}, 0.25 + k * 0.3);
      const double hw = 0.72 * (0.9 + r() * 0.2) * (lod == 2 ? 1.35 : lod == 1 ? 1.12 : 1);
      const double tw = (r() - 0.5) * 0.9;
      const double fo = 0.3 + r() * 0.25;
      featherFrond(leaves, {start[0], centre[1] - k * 0.45, start[2]}, centre, yaw, pitch, droop, len, hw, tw, fo, lod == 0 ? 9 : lod == 1 ? 5 : 3, c, 0);
    }
    B.top = h + 3;
    return B;
  }
  if (kind == PalmKind::queen) {
    const double h = 8 + r() * 4;
    const double lean = (r() - 0.5) * 0.05;
    const XFn x = [=](double y) { return lean * y * y / h; };
    column(trunk, 0, 0.5, 0.3, 0.2, lod == 2 ? 5 : 9, 1, 1.4, 2, white, x);
    column(trunk, 0.5, h - 1, 0.2, 0.17, lod == 2 ? 5 : 9, lod == 0 ? 5 : 2, 1.4, 2, white, x);
    column(collar, h - 1, h + 0.2, 0.19, 0.24, lod == 2 ? 5 : 8, 1, 1.2, 1, {0.62, 0.78, 0.5}, x);
    const V3 centre{x(h), h + 0.3, 0};
    const int n = lod == 0 ? 24 : lod == 1 ? 16 : 10;
    for (int i = 0; i < n; i++) {
      const double k = (double)i / n;
      const double yaw = i * 2.39996323 + (r() - 0.5) * 0.4;
      const double pitch = 0.85 - k * 0.9 + (r() - 0.5) * 0.2;
      const double droop = 1.9 + k * 1.3 + r() * 0.4;
      const double len = (4.4 + k * 0.9) * (0.9 + r() * 0.2);
      const double tone = 0.9 + r() * 0.15;
      const Rgb c{tone * (1 + k * k * 0.25), tone, tone * (1 - k * k * 0.2)};
      const double hw = 0.8 * (lod == 2 ? 1.3 : lod == 1 ? 1.1 : 1);
      const double tw = (r() - 0.5) * 1.4;
      const double fo = 0.55 + r() * 0.25;
      featherFrond(leaves, {centre[0], centre[1] - k * 0.3, centre[2]}, centre, yaw, pitch, droop, len, hw, tw, fo, lod == 0 ? 9 : lod == 1 ? 5 : 3, c, 0);
    }
    B.top = h + 2.4;
    return B;
  }
  if (kind == PalmKind::treefern) {
    const double h = 2.2 + r() * 3;
    const double lean = (r() - 0.5) * 0.12;
    const XFn x = [=](double y) { return lean * y; };
    column(trunk, 0, h, 0.26, 0.2, lod == 2 ? 5 : 8, lod == 0 ? 3 : 1, 0.7, 2, white, x);
    column(collar, h - 0.35, h + 0.1, 0.24, 0.3, lod == 2 ? 5 : 8, 1, 0.5, 1, white, x);
    const V3 centre{x(h), h + 0.05, 0};
    const int n = lod == 0 ? 18 : lod == 1 ? 12 : 8;
    for (int i = 0; i < n; i++) {
      const double k = (double)i / n;
      const double yaw = i * 2.39996323 + (r() - 0.5) * 0.3;
      const double pitch = 0.55 - k * 0.6 + (r() - 0.5) * 0.15;
      const double droop = 1.1 + k * 0.8 + r() * 0.3;
      const double len = (2.4 + k * 0.9) * (0.9 + r() * 0.2);
      const double tone = 0.95 + r() * 0.1;
      const Rgb c{tone * 0.85, tone * 1.12, tone * 0.72};
      const double hw = 0.95 * (lod == 2 ? 1.3 : lod == 1 ? 1.1 : 1);
      const double tw = (r() - 0.5) * 0.8;
      const double fo = 0.45 + r() * 0.2;
      featherFrond(leaves, {centre[0], centre[1] - k * 0.15, centre[2]}, centre, yaw, pitch, droop, len, hw, tw, fo, lod == 0 ? 8 : lod == 1 ? 5 : 3, c, 0);
    }
    B.top = h + 1.2;
    return B;
  }
  if (kind == PalmKind::spiky) {
    const double h = 1.6 + r() * 1.6;
    const int sides = lod == 2 ? 4 : 7;
    stem(trunk, {0, 0, 0}, {0, h, 0}, 0.22, 0.16, sides, 1.2, white);
    const int forks = 2 + (int)std::floor(r() * 3);
    for (int i = 0; i < forks; i++) {
      const double a = ((double)i / forks) * M_PI * 2 + r() * 0.8;
      const double out = 0.5 + r() * 0.9;
      const double up = 0.8 + r() * 1.4;
      const V3 tip{std::cos(a) * out, h + up, std::sin(a) * out};
      stem(trunk, {0, h - 0.1, 0}, tip, 0.13, 0.09, sides, 1.2, white);
      stem(collar, add(tip, {0, -0.5, 0}), add(tip, {0, 0.05, 0}), 0.2, 0.14, sides, 0.8, white);
      const double tone = 0.88 + r() * 0.12;
      const double size = 2.4 + r() * 0.7;
      const double spin = r() * M_PI;
      tuft(leaves, tip, size, lod == 2 ? 2 : 4, spin, {tone, tone, tone});
    }
    B.top = h + 2.9;
    return B;
  }
  // the fan palm (and the windmill palm: the same plan small)
  const bool small = kind == PalmKind::windmill;
  const double h = small ? 2.8 + r() * 3.5 : 14 + r() * 8;
  const double lean = (r() - 0.5) * 0.06;
  const XFn x = [=](double y) { return lean * y * y / h; };
  if (small) {
    column(trunk, 0, h - 0.1, 0.17, 0.15, lod == 2 ? 5 : 8, lod == 0 ? 3 : 1, 0.9, 2, white, x);
  } else {
    column(trunk, 0, 0.6, 0.42, 0.3, lod == 2 ? 5 : 9, 1, 1.2, 2, white, x);
    column(trunk, 0.6, h - 0.1, 0.3, 0.21, lod == 2 ? 5 : 9, lod == 0 ? 6 : 2, 1.2, 2, white, x);
  }
  const bool trimmed = small || r() < 0.6;
  const int hang = small ? 0 : lod == 0 ? 30 : lod == 1 ? 16 : 8;
  for (int i = 0; i < hang; i++) {
    const double a = ((double)i / hang) * M_PI * 2 + (r() - 0.5) * 0.3;
    const double L = trimmed ? 0.6 + r() * 0.7 : 2.2 + r() * 1.6;
    const double top = h - 0.25 - r() * 0.3;
    const double rt = 0.7 + r() * 0.25;
    const double rb = 0.3 + r() * 0.1;
    const double half = 0.32 + r() * 0.12;
    const V3 ax{std::sin(a), 0, std::cos(a)}, tan{std::cos(a), 0, -std::sin(a)};
    const double tx = x(top), bx = x(top - L);
    const V3 T{tx + ax[0] * rt, top, ax[2] * rt}, Bm{bx + ax[0] * rb, top - L, ax[2] * rb};
    const double u0 = (i % 4) * 0.25;
    const double tone = 0.7 + r() * 0.3;
    quad(collar, {add(T, tan, -half), add(T, tan, half), add(Bm, tan, half * 0.7), add(Bm, tan, -half * 0.7)},
         {V2{u0, 1}, V2{u0 + 0.25, 1}, V2{u0 + 0.25, 0}, V2{u0, 0}}, ax, {tone, tone * 0.95, tone * 0.88});
  }
  const V3 centre{x(h), h + 0.6, 0};
  const int n = lod == 0 ? 24 : lod == 1 ? 16 : 12;
  for (int i = 0; i < n; i++) {
    const double k = (double)i / n;
    const double yaw = i * 2.39996323 + (r() - 0.5) * 0.4;
    const double pitch = 1.25 - k * 1.55 + (r() - 0.5) * 0.25;
    const double tone = 0.88 + r() * 0.18;
    const double age = k * k * 0.5;
    const Rgb c{tone * (1 + age * 0.4), tone, tone * (1 - age * 0.3)};
    const double stalk = small ? 0.9 + r() * 0.5 : 1.5 + r() * 0.9;
    const double R = (small ? 0.62 + r() * 0.15 : 0.9 + r() * 0.3) * (lod == 2 ? 1.25 : 1);
    const double cup = 0.25 + r() * 0.15;
    const bool flip = r() < 0.5;
    const double roll = (r() - 0.5) * 2.2;
    fanLeaf(leaves, {centre[0], h + 0.1 + (1 - k) * (small ? 0.25 : 0.5), centre[2]}, centre, yaw, pitch, stalk, R, cup, lod == 0 ? 5 : lod == 1 ? 3 : 2, c, {0.6, 0.62, 0.4}, flip, roll);
  }
  B.top = h + (small ? 1.2 : 1.8);
  return B;
}

}  // namespace palms
using palms::PalmKind;
using palms::palm;
}  // namespace geo
