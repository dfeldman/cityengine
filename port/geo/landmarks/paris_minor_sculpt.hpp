// landmarks/paris/minor/sculpt.ts — figures in relief: Relief (a frame on a wall), Pose, figure, beast, smallFigure. Line-by-line; `// sculpt.ts:N`.
// Namespace geo::minor_sculpt (the monuments kit has its own, simpler `figure`).
#pragma once
#include <array>
#include <optional>
#include <vector>
#include "models.hpp"
#include "kit.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace minor_sculpt {

using V = V3;   // sculpt.ts:16

inline V sub(const V& a, const V& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }   // :18
inline V add(const V& a, const V& b, double k = 1) { return {a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k}; }
inline double len(const V& a) { return jsHypot({a[0], a[1], a[2]}); }
inline V unit(const V& a) { const double l = jsOr1(len(a)); return {a[0] / l, a[1] / l, a[2] / l}; }
inline V cross(const V& a, const V& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline V lerp(const V& a, const V& b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; }

struct LoftRing { V c; double rx, rw; };   // sculpt.ts:136

// :27 The frame faces local -z: u = x, w = -z.
class Relief {
 public:
  // plain stone, not the dressed courses the material cuts into a pale wall: a limb has no mortar joints
  const double tag = surfaceTag("stucco");
  MeshBuilder& out;
  double ox, oy, oz;
  Rgb stone;
  double deep;
  bool flip;
  Relief(MeshBuilder& o, double x, double y, double z, const Rgb& s, double d = 1.5, bool f = false) : out(o), ox(x), oy(y), oz(z), stone(s), deep(d), flip(f) {}

  V w(const V& p) const { return {ox + (flip ? -p[0] : p[0]), oy + p[1], oz - p[2]}; }   // :46
  // :52 The normal, leant out of the wall.
  V n(const V& p) const { const V q = unit({p[0], p[1], p[2] + 0.75}); return {flip ? -q[0] : q[0], q[1], -q[2]}; }
  // :54 the stone at this depth
  Rgb tone(double d) const {
    const double k = 0.74 + 0.26 * std::min(1.0, std::max(0.0, d / deep));
    return {stone[0] * k, stone[1] * k, stone[2] * k};
  }
  // :58 one four-cornered face, its normal given in the frame
  void face(const V& a, const V& b, const V& c, const V& d, const V& nn, const Rgb* col = nullptr) {
    const double depth = (a[2] + b[2] + c[2] + d[2]) / 4;
    out.quad({{w(a), w(b), w(c), w(d)}}, unit(n(unit(nn))), UVQ, col ? *col : tone(depth), tag);
  }
  void face(const V& a, const V& b, const V& c, const V& d, const V& nn, const Rgb& col) { face(a, b, c, d, nn, &col); }
  // :67 The same with a normal at each corner, so the light rolls round a limb.
  void round(const V& a, const V& b, const V& c, const V& d, const V& na, const V& nb, const V& nc, const V& nd, const Rgb* col = nullptr) {
    const double depth = (a[2] + b[2] + c[2] + d[2]) / 4;
    const Rgb tint = col ? *col : tone(depth);
    MeshBuilder& o = out;
    const uint32_t base = (uint32_t)(o.positions.size() / 3);
    const V P[4] = {w(a), w(b), w(c), w(d)};
    const V N[4] = {unit(n(unit(na))), unit(n(unit(nb))), unit(n(unit(nc))), unit(n(unit(nd)))};
    for (int i = 0; i < 4; i++) {
      o.positions.insert(o.positions.end(), {P[i][0], P[i][1], P[i][2]});
      o.normals.insert(o.normals.end(), {N[i][0], N[i][1], N[i][2]});
      o.uvs.insert(o.uvs.end(), {UVQ[i][0], UVQ[i][1]});
      o.colors.insert(o.colors.end(), {tint[0], tint[1], tint[2], tag});
    }
    // wound to face its normal, as MeshBuilder.quad does
    const V e1 = sub(P[1], P[0]), e2 = sub(P[2], P[0]);
    const V f = cross(e1, e2);
    const V m{N[0][0] + N[2][0], N[0][1] + N[2][1], N[0][2] + N[2][2]};
    if (f[0] * m[0] + f[1] * m[1] + f[2] * m[2] > 0) o.indices.insert(o.indices.end(), {base, base + 2, base + 1, base, base + 3, base + 2});
    else o.indices.insert(o.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
  }
  // :88 A tube from a to b, radius ra to rb, its section squashed to `flat` across the wall.
  void tube(const V& a, const V& b, double ra, double rb, int sides = 6, double flat = 0.85, bool half = false) {
    const V ax = unit(sub(b, a));
    // across the limb in the plane of the wall, and out of the wall
    V across = cross(ax, {0, 0, 1});
    if (len(across) < 1e-3) across = {1, 0, 0};
    across = unit(across);
    const V outw = unit(cross(across, ax));
    const V dir = outw[2] < 0 ? V{-outw[0], -outw[1], -outw[2]} : outw;
    auto P = [&](const V& c, double r, double t) -> V { return add(add(c, across, jsCos(t) * r), dir, jsSin(t) * r * flat); };
    const double t0 = half ? 0 : 0;
    const double dt = (half ? M_PI : M_PI * 2) / sides;
    for (int i = 0; i < sides; i++) {
      const double s = t0 + i * dt, e = s + dt;
      const V ns = add(add({0, 0, 0}, across, jsCos(s)), dir, jsSin(s));
      const V ne = add(add({0, 0, 0}, across, jsCos(e)), dir, jsSin(e));
      round(P(a, ra, s), P(a, ra, e), P(b, rb, e), P(b, rb, s), ns, ne, ne, ns);
    }
  }
  // :111 a lump: an ellipsoid, n faces round and three bands up; its back, against the wall, is left off when `half`. (ry/rw default to rx: pass NAN.)
  void lump(const V& c, double rx, double ry = NAN, double rw = NAN, int n_ = 6, bool half = true, int bands = 3) {
    if (std::isnan(ry)) ry = rx;
    if (std::isnan(rw)) rw = rx;
    for (int j = 0; j < bands; j++) {
      const double p0 = -M_PI / 2 + ((double)j / bands) * M_PI, p1 = -M_PI / 2 + (((double)j + 1) / bands) * M_PI;
      const double span = half ? M_PI : M_PI * 2;
      for (int i = 0; i < n_; i++) {
        const double a0 = ((double)i / n_) * span, a1 = (((double)i + 1) / n_) * span;
        auto Q = [&](double p, double a) -> V { return {c[0] + jsCos(p) * jsCos(a) * rx, c[1] + jsSin(p) * ry, c[2] + jsCos(p) * jsSin(a) * rw}; };
        auto N = [&](double p, double a) -> V { return {jsCos(p) * jsCos(a) / rx, jsSin(p) / ry, jsCos(p) * jsSin(a) / rw}; };
        round(Q(p0, a0), Q(p0, a1), Q(p1, a1), Q(p1, a0), N(p0, a0), N(p0, a1), N(p1, a1), N(p1, a0));
      }
    }
  }
  // :125 a thick body lofted through rings
  void loft(const std::vector<LoftRing>& rings, int sides = 8) {
    for (size_t k = 0; k + 1 < rings.size(); k++) {
      const LoftRing& a = rings[k];
      const LoftRing& b = rings[k + 1];
      const V ax = unit(sub(b.c, a.c));
      V across = cross(ax, {0, 0, 1});
      if (len(across) < 1e-3) across = {1, 0, 0};
      across = unit(across);
      const V dir{0, 0, 1};
      auto P = [&](const LoftRing& r, double t) -> V { return add(add(r.c, across, jsCos(t) * r.rx), dir, jsSin(t) * r.rw); };
      for (int i = 0; i < sides; i++) {
        const double s = ((double)i / sides) * M_PI, e = (((double)i + 1) / sides) * M_PI;
        const V ns = add(add({0, 0, 0}, across, jsCos(s)), dir, jsSin(s));
        const V ne = add(add({0, 0, 0}, across, jsCos(e)), dir, jsSin(e));
        round(P(a, s), P(a, e), P(b, e), P(b, s), ns, ne, ne, ns);
      }
    }
  }
  // :142 Cloth: a sheet along the polyline, `widths` its half-width at each point, in `folds` pleats across.
  void drape(const std::vector<V>& line, const std::vector<double>& widths, double fold = 0.22, int folds = 4) {
    auto across = [&](int i) -> V {
      const V& p = line[std::max(0, i - 1)];
      const V& q = line[std::min((int)line.size() - 1, i + 1)];
      const V t = sub(q, p);
      return unit({-t[1], t[0], 0});
    };
    for (size_t i = 0; i + 1 < line.size(); i++) {
      const V A = across((int)i), B = across((int)i + 1);
      for (int k = 0; k < folds; k++) {
        const double u0 = ((double)k / folds) * 2 - 1, u1 = (((double)k + 1) / folds) * 2 - 1;
        auto dw = [&](int j) -> double { return j % 2 ? fold : 0; };
        const V a0 = add(add(line[i], A, u0 * widths[i]), {0, 0, 1}, dw(k));
        const V a1 = add(add(line[i], A, u1 * widths[i]), {0, 0, 1}, dw(k + 1));
        const V b0 = add(add(line[i + 1], B, u0 * widths[i + 1]), {0, 0, 1}, dw(k));
        const V b1 = add(add(line[i + 1], B, u1 * widths[i + 1]), {0, 0, 1}, dw(k + 1));
        const V n_ = cross(sub(a1, a0), sub(b0, a0));
        face(a0, a1, b1, b0, n_[2] < 0 ? V{-n_[0], -n_[1], -n_[2]} : n_);
      }
    }
  }
  // :163 a slim flat leaf or feather from a to b, widest `r`, tilted so it catches the light
  void blade(const V& a, const V& b, double r, double tilt = 0.12) {
    const V t = sub(b, a);
    const V A = unit({-t[1], t[0], 0});
    const V m = lerp(a, b, 0.45);
    const V l = add(m, A, r), rr = add(m, A, -r);
    const V lift{0, 0, tilt};
    face(a, add(l, lift), add(b, lift, 0.5), add(b, lift, 0.5), {A[0] * 0.3, A[1] * 0.3, 1});
    face(a, add(b, lift, 0.5), add(b, lift, 0.5), add(rr, {0, 0, -tilt * 0.4}), {-A[0] * 0.3, -A[1] * 0.3, 1});
  }
  // :176 A wing: its bone from the shoulder out along bearing `a1`, the feathers hanging from the bone.
  void wing(const V& root, double a0, double a1, double length, int n_ = 9) {
    const V tip{root[0] + jsCos(a1) * length * 0.8, root[1] + jsSin(a1) * length * 0.8, std::max(0.1, root[2] - 0.3)};
    const double bend = (a1 - a0 > 0 ? 1 : -1) * length * 0.16;
    const V elbow = add(lerp(root, tip, 0.5), {-jsSin(a1) * bend, jsCos(a1) * bend, 0.05});
    auto bone = [&](double t) -> V { return lerp(lerp(root, elbow, t), lerp(elbow, tip, t), t); };
    auto feather = [&](int i) -> std::array<V, 2> {
      const double t = (double)i / (n_ - 1);
      const double a = a0 + (a1 - a0) * t;
      const V b = bone(t);
      const double L = length * (0.42 + 0.42 * jsSin(t * M_PI * 0.62 + 0.55)) * (i == n_ - 1 ? 0.5 : 1);
      return {b, V{b[0] + jsCos(a) * L, b[1] + jsSin(a) * L, std::max(0.1, b[2] - 0.25)}};
    };
    for (int i = 0; i + 1 < n_; i++) {
      const auto f0 = feather(i), f1 = feather(i + 1);
      const Rgb tn = tone(0.5 + (i % 2) * 0.35);
      face(f0[0], f1[0], f1[1], f0[1], {0, 0, 1}, tn);
      blade(f0[0], add(f0[1], {0, 0, 0.1}), length * 0.075, 0.1);
    }
    for (int i = 0; i < 4; i++) tube(bone(i / 4.0), bone((i + 1) / 4.0), length * (0.13 - i * 0.02), length * (0.11 - i * 0.02), 4);
  }
  // :201 a round boss on the wall: a bevelled ring and a flat field. A shield, a rosette
  void disc(const V& c, double r, double h, int n_ = 10) {
    auto P = [&](double a, double rr, double ww) -> V { return {c[0] + jsCos(a) * rr, c[1] + jsSin(a) * rr, c[2] + ww}; };
    for (int i = 0; i < n_; i++) {
      const double a0 = ((double)i / n_) * M_PI * 2, a1 = (((double)i + 1) / n_) * M_PI * 2, m = (a0 + a1) / 2;
      face(P(a0, r, 0), P(a1, r, 0), P(a1, r * 0.82, h), P(a0, r * 0.82, h), {jsCos(m) * 0.7, jsSin(m) * 0.7, 1});
      face(P(a0, r * 0.82, h), P(a1, r * 0.82, h), P(a1, r * 0.66, h * 0.7), P(a0, r * 0.66, h * 0.7), {-jsCos(m) * 0.4, -jsSin(m) * 0.4, 1});
      face(P(a0, r * 0.66, h * 0.7), P(a1, r * 0.66, h * 0.7), {c[0], c[1], c[2] + h * 0.9}, {c[0], c[1], c[2] + h * 0.9}, {0, 0, 1});
    }
  }
  // :213 a palm or a sheaf of wheat: blades fanned from a point
  void fan(const V& root, double a0, double a1, double length, int n_ = 7, double width = 0.14) {
    for (int i = 0; i < n_; i++) {
      const double a = a0 + ((a1 - a0) * i) / std::max(1, n_ - 1);
      const double L = length * (0.8 + 0.2 * jsSin(i * 2.3));
      blade(root, {root[0] + jsCos(a) * L, root[1] + jsSin(a) * L, root[2] * 0.7}, width);
    }
  }
  // :221 the leafy crown of a tree in relief
  void foliage(const V& c, double r, int n_ = 9) {
    for (int i = 0; i < n_; i++) {
      const double a = i * 2.399963;
      const double d = r * std::sqrt((i + 0.5) / n_);
      lump({c[0] + jsCos(a) * d, c[1] + jsSin(a) * d, c[2] + 0.06 * (i % 3)}, r * 0.4, r * 0.36, 0.3, 5);
    }
  }
};

// :231 A person's joints in a relief's frame. `k` is the figure's size: 1 is about the colossal 5.5 m of the Arc's groups.
struct Skirt { V to; double w; };
struct Pose {
  V hip{}, chest{}, head{};
  std::optional<std::array<V, 2>> armL, armR;   // elbow and hand
  std::optional<std::array<V, 2>> legL, legR;   // knee and foot
  std::optional<double> k;
  std::optional<Skirt> skirt;
  bool helmet = false;
  std::optional<bool> coarse;
};

// :248 A figure: a lofted torso, a head, tubes for the limbs, lumps at the joints that show.
inline void figure(Relief& r, const Pose& p) {
  const double k = p.k ? *p.k : 1;
  const bool c = p.coarse ? *p.coarse : false;
  const V up = unit(sub(p.chest, p.hip));
  const V across = unit({up[1], -up[0], 0});
  auto shoulder = [&](double s) -> V { return add(add(p.chest, across, s * 1.2 * k), up, 0.38 * k); };
  // the torso: hips, waist, chest, shoulders
  if (c) {
    r.loft({
      {p.hip, 1.0 * k, 0.66 * k},
      {p.chest, 1.2 * k, 0.7 * k},
      {add(p.chest, up, 0.72 * k), 0.8 * k, 0.5 * k},
    }, 4);
  } else {
    r.loft({
      {add(p.hip, up, -0.42 * k), 0.86 * k, 0.56 * k},
      {p.hip, 1.04 * k, 0.7 * k},
      {lerp(p.hip, p.chest, 0.5), 0.92 * k, 0.64 * k},
      {p.chest, 1.26 * k, 0.76 * k},
      {add(p.chest, up, 0.7 * k), 0.96 * k, 0.56 * k},
    }, 6);
  }
  // the neck and head
  const V nb = add(p.chest, up, 0.7 * k);
  if (!c) r.tube(nb, p.head, 0.36 * k, 0.32 * k, 4);
  r.lump(p.head, 0.54 * k, 0.66 * k, 0.56 * k, c ? 4 : 6, true, c ? 2 : 3);
  if (p.helmet) {
    r.lump(add(p.head, {0, 0.32 * k, 0}), 0.6 * k, 0.44 * k, 0.6 * k, c ? 3 : 5, true, 2);
    if (!c) r.blade(add(p.head, {0, 0.55 * k, 0.1}), add(p.head, {0, 1.75 * k, 0.1}), 0.34 * k, 0.1);
  }
  auto T = [&](const V& a, const V& b, double ra, double rb) { if (c) r.tube(a, b, ra, rb, 3, 0.85, true); else r.tube(a, b, ra, rb, 5); };
  for (int pass = 0; pass < 2; pass++) {
    const auto& arm = pass == 0 ? p.armL : p.armR;
    const double s = pass == 0 ? -1 : 1;
    if (!arm) continue;
    const V sh = shoulder(s);
    if (!c) r.lump(sh, 0.46 * k, 0.46 * k, 0.44 * k, 4);
    T(sh, (*arm)[0], 0.42 * k, 0.32 * k);
    T((*arm)[0], (*arm)[1], 0.32 * k, 0.19 * k);
    if (!c) r.lump((*arm)[1], 0.24 * k, 0.24 * k, 0.2 * k, 3, true, 2);
  }
  for (int pass = 0; pass < 2; pass++) {
    const auto& leg = pass == 0 ? p.legL : p.legR;
    const double s = pass == 0 ? -1 : 1;
    if (!leg) continue;
    const V h = add(p.hip, across, s * 0.56 * k);
    T(h, (*leg)[0], 0.7 * k, 0.44 * k);
    if (!c) r.lump((*leg)[0], 0.44 * k, 0.46 * k, 0.42 * k, 4);
    T((*leg)[0], (*leg)[1], 0.44 * k, 0.22 * k);
    // the foot, lying along the plinth toward the viewer's side it steps to
    const double dx = (*leg)[1][0] - (*leg)[0][0];
    const double sg = dx > 0 ? 1 : dx < 0 ? -1 : 0;
    const double dir = sg != 0 ? sg : s;
    if (!c) r.tube((*leg)[1], add((*leg)[1], {dir * 0.8 * k, -0.08 * k, 0.2 * k}), 0.25 * k, 0.15 * k, 4);
  }
  if (p.skirt) {
    const V t = p.skirt->to;
    const V m = lerp(p.hip, t, 0.55);
    r.drape({add(p.hip, up, 0.05), m, t}, {1.04 * k, (1.04 * k + p.skirt->w) * 0.55, p.skirt->w}, (c ? 0.2 : 0.34) * k, c ? 3 : 5);
  }
}

// :293 A horse or a bull in relief, from its rump, chest and head, its legs given as knee-and-hoof pairs.
struct BeastOpts {
  V rump, chest, poll, muzzle;
  std::vector<std::array<V, 3>> legs;
  std::vector<V> tail;
  std::optional<double> girth;
  bool bull = false;
};
inline void beast(Relief& r, const BeastOpts& o) {
  const double g = o.girth ? *o.girth : 1;
  const V mid = lerp(o.rump, o.chest, 0.5);
  r.loft({
    {add(o.rump, sub(o.rump, o.chest), 0.14), 0.5 * g, 0.45 * g},
    {o.rump, 1.0 * g, 0.6 * g},
    {mid, 1.05 * g, 0.68 * g},
    {o.chest, 1.0 * g, 0.62 * g},
    {add(o.chest, sub(o.chest, o.rump), 0.12), 0.6 * g, 0.45 * g},
  }, 6);
  r.tube(o.chest, o.poll, 0.86 * g, o.bull ? 0.66 * g : 0.44 * g, 5, 0.7);
  r.tube(o.poll, o.muzzle, o.bull ? 0.56 * g : 0.38 * g, o.bull ? 0.34 * g : 0.24 * g, 5, 0.8);
  for (const auto& l : o.legs) {
    r.tube(l[0], l[1], 0.42 * g, 0.24 * g, 4);
    r.tube(l[1], l[2], 0.22 * g, 0.15 * g, 4);
    r.lump(l[2], 0.24 * g, 0.2 * g, 0.2 * g, 3, true, 2);
  }
  if (o.tail.size() > 1) {
    std::vector<double> ws;
    for (size_t i = 0; i < o.tail.size(); i++) ws.push_back(0.34 * (1 - (((double)i) / o.tail.size()) * 0.5));
    r.drape(o.tail, ws, 0.14, 3);
  }
}

// :316 One small figure of a frieze or a panel, no more than a dozen faces a limb and half-tubes only.
inline void smallFigure(Relief& r, double u, double v, double h, int pose, double w = 0.05) {
  const double s = h / 6;
  static const double LEAN[4] = {0.25, 0.1, 0.35, -0.1};
  static const double STR[4] = {0.9, 0.6, 1.1, 0.4};
  const double lean = LEAN[pose % 4] * s;
  const V hip{u, v + 3.1 * s, w + 0.1 * s};
  const V chest{u + lean, v + 4.6 * s, w + 0.14 * s};
  const V head{u + lean * 1.3, v + 5.5 * s, w + 0.12 * s};
  const double stride = STR[pose % 4] * s;
  r.tube(hip, chest, 0.8 * s, 0.95 * s, 3, 0.5, true);
  r.lump(head, 0.46 * s, 0.56 * s, 0.32 * s, 3, true, 2);
  r.tube(hip, {u + stride, v, w}, 0.42 * s, 0.24 * s, 2, 0.6, true);
  r.tube(hip, {u - stride * 0.8, v, w}, 0.42 * s, 0.24 * s, 2, 0.6, true);
  const V hand = pose % 2 ? V{u + 1.4 * s, v + 5.6 * s, w} : V{u + 1.1 * s, v + 3.5 * s, w};
  r.tube(chest, hand, 0.3 * s, 0.17 * s, 2, 0.6, true);
}

}  // namespace minor_sculpt
}  // namespace geo
