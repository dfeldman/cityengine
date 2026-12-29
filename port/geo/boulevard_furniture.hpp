// boulevard_furniture.hpp — src/render/paris/furniture.ts (complete), src/render/paris/famous-lamps.ts (complete) and the one piece of
// src/render/topiary.ts they draw with (topiaryBall + revolve + the noise). Line-by-line port, tagged `// file.ts:N`; JS numerics
// per jsnum.hpp. Builders are `void name(MeshBuilder&, ...)`; the ones city.ts places as bare functions also have `<name>M` Models
// (LAMP_LIGHTS carried in the Model). Seeded variants (sucette, jardiniere, boulevardPanel, cafeBoard, stoneBench, boxwoodPot,
// boulevardBusStop) stay plain functions: the caller wraps them. Golden: golden/paris-furniture.ts; test: tests/paris_furniture_test.cpp.
#pragma once
#include "furniture_marks.hpp"
#include "tune.hpp"
#include "models.hpp"
#include "js_trig.hpp"

namespace geo {

// ---- render/affiches.ts:60 affiche() — records a face in the builder's affiches (the model's own frame); AFFICHE_LIFT :80
TUNE(double, AFFICHE_LIFT, 0.012);
inline AfficheFace& affiche(MeshBuilder& out, const std::string& family, double x, double y, double z, double nx, double nz,
                            double hw, double hh, double seed, bool lit = true, const std::optional<std::string>& kind = std::nullopt) {
  auto& v = affichesOf(out);
  AfficheFace f;
  f.x = x; f.y = y; f.z = z; f.nx = nx; f.nz = nz; f.hw = hw; f.hh = hh; f.family = family; f.lit = lit; f.seed = seed;
  f.k = (double)v.size(); f.kind = kind;
  v.push_back(f);
  return v.back();
}

// ---- topiary.ts (only what topiaryBall needs)
namespace tp {
constexpr double TOPIARY_SINK = 0.12;                                      // topiary.ts:27
TUNE(double, SIDES_PER_M, 16); TUNE(double, SIDES_MIN, 10); TUNE(double, SIDES_MAX, 22);         // :29
TUNE(double, BANDS_PER_M, 10); TUNE(double, BANDS_MIN, 8); TUNE(double, BANDS_MAX, 14);          // :31
TUNE(double, BALL_SQUASH, 0.93);                                       // :33
TUNE(double, WOBBLE, 0.035); TUNE(double, WOBBLE_CELL, 0.55);                       // :35
TUNE(double, TONE_FOOT, 0.7); TUNE(double, TONE_CROWN, 1.22); TUNE(double, MOTTLE, 0.07);        // :37
inline const double CLIPPED = surfaceTag("clipped");                       // :22

inline double hash3(double x, double y, double z) {                        // :47
  const double s = jsSin(x * 127.1 + y * 311.7 + z * 74.7) * 43758.5453;
  return s - std::floor(s);
}
inline double vnoise(double x, double y, double z) {                       // :52
  const double ix = std::floor(x), iy = std::floor(y), iz = std::floor(z);
  const double fx = x - ix, fy = y - iy, fz = z - iz;
  const double sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy), sz = fz * fz * (3 - 2 * fz);
  auto l = [](double a, double b, double t) { return a + (b - a) * t; };
  auto c = [&](double dx, double dy, double dz) { return hash3(ix + dx, iy + dy, iz + dz); };
  return l(l(l(c(0, 0, 0), c(1, 0, 0), sx), l(c(0, 1, 0), c(1, 1, 0), sx), sy),
           l(l(c(0, 0, 1), c(1, 0, 1), sx), l(c(0, 1, 1), c(1, 1, 1), sx), sy), sz);
}
inline V3 wobble(const V3& p, const V3& n, double amt, double seed) {      // :65
  const double w = (vnoise(p[0] / WOBBLE_CELL + seed * 7.1, p[1] / WOBBLE_CELL, p[2] / WOBBLE_CELL - seed * 3.3) - 0.5) * 2 * amt;
  return {p[0] + n[0] * w, p[1] + n[1] * w, p[2] + n[2] * w};
}
inline Rgb tone(const Rgb& c, double t, const V3& p, double seed) {        // :71
  const double k = (TONE_FOOT + (TONE_CROWN - TONE_FOOT) * jsMin(1, jsMax(0, t))) * (1 + (vnoise(p[0] * 1.3 + seed, p[1] * 1.3, p[2] * 1.3) - 0.5) * 2 * MOTTLE);
  return {c[0] * k, c[1] * k, c[2] * k};
}
inline uint32_t vert(MeshBuilder& out, const V3& p, const V3& n, const Rgb& c, double tag) {  // :77
  out.positions.insert(out.positions.end(), {p[0], p[1], p[2]});
  out.normals.insert(out.normals.end(), {n[0], n[1], n[2]});
  out.uvs.insert(out.uvs.end(), {0, 0});
  out.colors.insert(out.colors.end(), {c[0], c[1], c[2], tag});
  return (uint32_t)(out.positions.size() / 3 - 1);
}
inline void tri(MeshBuilder& out, uint32_t a, uint32_t b, uint32_t c) {    // :86
  const auto& P = out.positions; const auto& N = out.normals;
  const double ax = P[b * 3] - P[a * 3], ay = P[b * 3 + 1] - P[a * 3 + 1], az = P[b * 3 + 2] - P[a * 3 + 2];
  const double bx = P[c * 3] - P[a * 3], by = P[c * 3 + 1] - P[a * 3 + 1], bz = P[c * 3 + 2] - P[a * 3 + 2];
  const double cx = ay * bz - az * by, cy = az * bx - ax * bz, cz = ax * by - ay * bx;
  if (cx * cx + cy * cy + cz * cz < 1e-14) return;
  const double mx = N[a * 3] + N[b * 3] + N[c * 3], my = N[a * 3 + 1] + N[b * 3 + 1] + N[c * 3 + 1], mz = N[a * 3 + 2] + N[b * 3 + 2] + N[c * 3 + 2];
  if (cx * mx + cy * my + cz * mz > 0) out.indices.insert(out.indices.end(), {a, c, b});
  else out.indices.insert(out.indices.end(), {a, b, c});
}
inline double sidesFor(double r) { return jsMax(SIDES_MIN, jsMin(SIDES_MAX, jsRound(r * SIDES_PER_M))); }  // :97

// :104 revolve — one indexed grid; the bottom closed with a flat disc on the same ring
inline void revolve(MeshBuilder& out, double x, double y0, double z, const std::vector<V2>& profile, const std::vector<V2>& normals,
                    int sides, const Rgb& colour, double tag, double seed, double wob) {
  const double H = jsOr1(profile.back()[1] - profile[0][1]);
  const double phase = hash3(seed, 1, 2) * M_PI * 2;
  std::vector<std::vector<uint32_t>> rings;
  for (size_t k = 0; k < profile.size(); k++) {
    const double r = profile[k][0], y = profile[k][1], nr = normals[k][0], ny = normals[k][1];
    std::vector<uint32_t> row;
    const int count = r < 1e-5 ? 1 : sides;
    for (int j = 0; j < count; j++) {
      const double a = ((double)j / sides) * M_PI * 2 + phase;
      const double s = jsSin(a), c = jsCos(a);
      const V3 n = count == 1 ? V3{0, ny >= 0 ? 1.0 : -1.0, 0} : V3{s * nr, ny, c * nr};
      V3 p = {x + s * r, y0 + y, z + c * r};
      if (count > 1 && k > 0) p = wobble(p, n, wob * r, seed);
      row.push_back(vert(out, p, n, tone(colour, (y - profile[0][1]) / H, p, seed), tag));
    }
    rings.push_back(row);
  }
  for (size_t k = 0; k + 1 < rings.size(); k++) {
    const auto& A = rings[k]; const auto& B = rings[k + 1];
    for (int j = 0; j < sides; j++) {
      const int j1 = (j + 1) % sides;
      if (A.size() == 1) tri(out, A[0], B[j], B[j1]);
      else if (B.size() == 1) tri(out, A[j], A[j1], B[0]);
      else { tri(out, A[j], A[j1], B[j1]); tri(out, A[j], B[j1], B[j]); }
    }
  }
  const auto& first = rings[0];
  if (first.size() > 1) {
    const double y = profile[0][1];
    const Rgb foot = tone(colour, 0, {x, y0 + y, z}, seed);
    const uint32_t c = vert(out, {x, y0 + y, z}, {0, -1, 0}, foot, tag);
    std::vector<uint32_t> ring;
    for (uint32_t i : first) {
      const V3 q = {out.positions[i * 3], out.positions[i * 3 + 1], out.positions[i * 3 + 2]};
      ring.push_back(vert(out, q, {0, -1, 0}, foot, tag));
    }
    for (int j = 0; j < sides; j++) tri(out, c, ring[(j + 1) % sides], ring[j]);
  }
}
}  // namespace tp

struct TopiaryOpts { std::optional<double> tag, seed, sink, wobble; };
// topiary.ts:157 — a clipped ball of box or yew, r its radius, sitting on y0 (sunk a little into it)
inline void topiaryBall(MeshBuilder& out, double x, double y0, double z, double r, const Rgb& colour, const TopiaryOpts& o = {}) {
  using namespace tp;
  const double sink = o.sink ? *o.sink : TOPIARY_SINK, seed = o.seed ? *o.seed : 0, ry = r * BALL_SQUASH;
  const double bands = jsMax(BANDS_MIN, jsMin(BANDS_MAX, jsRound(r * BANDS_PER_M)));
  const double cy = ry - sink;
  const double theta0 = sink > 0 ? std::acos(jsMin(1, cy / ry)) : 0.35;
  std::vector<V2> profile, normals;
  const double t0 = jsMax(0.05, theta0 - M_PI / bands);
  for (int k = 0; k <= (int)bands; k++) {
    const double t = t0 + ((M_PI - t0) * k) / bands;
    const double s = jsSin(t), c = -jsCos(t);
    profile.push_back({k == (int)bands ? 0.0 : r * s, cy + ry * c});
    const double nr = s / r, ny = c / ry, m = jsOr1(jsHypot({nr, ny}));
    normals.push_back(k == (int)bands ? V2{0, 1} : V2{nr / m, ny / m});
  }
  revolve(out, x, y0, z, profile, normals, (int)sidesFor(r), colour, o.tag ? *o.tag : CLIPPED, seed, o.wobble ? *o.wobble : WOBBLE);
}

// topiary.ts:261 — a standard: a trunk on a clipped ball (UNESCO patios, the showcase), stem tall to the ball's foot
inline void topiaryStandard(MeshBuilder& out, double x, double y0, double z, double stem, double r, const Rgb& colour, const Rgb& trunk, const TopiaryOpts& o = {}) {
  const double sides = 6, tr = jsMax(0.04, r * 0.08);
  const std::vector<V2> prof = {{tr * 1.3, -tp::TOPIARY_SINK}, {tr, stem * 0.5}, {tr * 0.85, stem + r * 0.5}};
  (void)sides;
  tp::revolve(out, x, y0, z, prof, std::vector<V2>(prof.size(), V2{1, 0}), 6, trunk, 0, o.seed ? *o.seed : 0, 0);
  TopiaryOpts b = o; b.sink = 0;
  topiaryBall(out, x, y0 + stem, z, r, colour, b);
}

// ================= furniture.ts =================
namespace pf {
// furniture.ts:18
inline const Rgb IRON = {0.1, 0.14, 0.12}, BOULEVARD_GREEN = {0.16, 0.27, 0.21}, ANTHRACITE = {0.2, 0.21, 0.22}, WHITE = {0.94, 0.94, 0.92};
// :23
inline double hash(double seed, double k) {
  const uint32_t a = (uint32_t)(toInt32(seed) ^ imul(k, 2654435761.0));          // seed ^ Math.imul(k, 0x9e3779b1), >>> 0
  const uint32_t b = (uint32_t)imul((double)a, 2246822507.0);                    // Math.imul(., 0x85ebca6b) >>> 0
  return (double)(b % 1000) / 1000;
}
// :33
inline const Rgb IRON_G = {0.12, 0.165, 0.14}, GLASS = {0.95, 0.88, 0.72};
struct LNT { double base, glass, r0, r1, brimR, brimH, hat, fin, mull; };
inline constexpr LNT LN = {0.07, 0.58, 0.145, 0.215, 0.29, 0.06, 0.2, 0.14, 0.011};
struct COLT { double top, shaftR0, shaftR1; };
inline constexpr COLT COL = {6.75, 0.085, 0.058};
}  // namespace pf
inline constexpr double LN_H = pf::LN.base + pf::LN.glass + pf::LN.brimH + pf::LN.hat + pf::LN.fin;  // :40

// :43 the Paris lantern, base plate at y; `full` false drops the corner mullions
inline void lanternBoulevard(MeshBuilder& out, double x, double y, double z, double scale = 1, bool full = true) {
  using namespace pf;
  const double s = scale, q = M_PI / 4;
  const double yb = y + LN.base * s, yg = yb + LN.glass * s, yh = yg + LN.brimH * s, yt = yh + LN.hat * s;
  { LatheOpts o; o.phase = q; o.capBottom = full;
    lathe(out, x, z, {{0.1 * s, y}, {LN.r0 * s * 1.15, y + 0.02 * s}, {LN.r0 * s * 1.15, yb}}, 4, IRON_G, FIXED, o); }
  { LatheOpts o; o.phase = q; o.hard = true; lathe(out, x, z, {{LN.r0 * s, yb}, {LN.r1 * s, yg}}, 4, GLASS, EMIT, o); }
  { LatheOpts o; o.phase = q; lathe(out, x, z, {{LN.r1 * s * 1.05, yg}, {LN.brimR * s, yg + 0.02 * s}, {LN.brimR * s, yh}}, 4, IRON_G, FIXED, o); }
  { LatheOpts o; o.phase = q; lathe(out, x, z, {{LN.brimR * s * 0.88, yh}, {0.045 * s, yt}}, 4, IRON_G, FIXED, o); }
  lathe(out, x, z, full ? LatheProfile{{0.05 * s, yt}, {0.028 * s, yt + 0.03 * s}, {0.04 * s, yt + 0.07 * s}, {0.0, yt + LN.fin * s}}
                        : LatheProfile{{0.04 * s, yt}, {0.0, yt + LN.fin * s}}, 3, IRON_G, FIXED);
  if (full) for (int k = 0; k < 4; k++) {
    const double a = q + k * M_PI / 2, sn = std::sin(a), cs = std::cos(a);
    tube(out, {{x + sn * LN.r0 * s, yb, z + cs * LN.r0 * s}, {x + sn * LN.r1 * s, yg, z + cs * LN.r1 * s}}, {LN.mull * 1.6 * s}, 3, IRON_G);
  }
}

namespace pf {
// :64 the cast-iron column from the pavement to the lantern's seat at `top`
inline void column(MeshBuilder& out, double top) {
  if (fine::mark(out, fine::LAMP_COLUMN, 0, 0, 0, 0, {1, 1, 1}, {1, 1, 1}, top / COL.top)) return;
  const double R0 = COL.shaftR0, R1 = COL.shaftR1;
  lathe(out, 0, 0, {{0.33, 0}, {0.33, 0.12}, {0.25, 0.16}, {0.25, 0.32}, {0.2, 0.4}, {0.23, 0.62}, {0.1, 1.2}, {0.13, 1.3}}, 8, IRON_G, FIXED);
  lathe(out, 0, 0, {{R0, 1.3}, {R0 * 0.92, 3.4}, {0.115, 3.4}, {0.115, 3.5}, {R1, 3.58}, {R1 * 0.85, top - 0.5}}, 6, IRON_G, FIXED);
  lathe(out, 0, 0, {{R1 * 0.85, top - 0.5}, {0.1, top - 0.46}, {0.1, top - 0.4}, {0.07, top - 0.34}, {0.12, top - 0.2}, {0.12, top - 0.1}, {0.17, top - 0.1}, {0.17, top}}, 6, IRON_G, FIXED);
}
/** (port) a lantern in its place: its iron as a mark (furniture_fine3.hpp boulevardLantern), its lit panes in the street's own mesh; nobody collecting: lanternBoulevard */
inline void seat(MeshBuilder& out, double x, double y, double z, double s, bool full = true) {
  if (!fine::mark(out, fine::LANTERN, x, y, z, 0, {1, 1, 1}, {1, 1, 1}, s, s)) { lanternBoulevard(out, x, y, z, s, full); return; }
  LatheOpts o; o.phase = M_PI / 4; o.hard = true; lathe(out, x, z, {{LN.r0 * s, y + LN.base * s}, {LN.r1 * s, y + (LN.base + LN.glass) * s}}, 4, GLASS, EMIT, o);
}
}  // namespace pf

// :84
inline void boulevardLamp(MeshBuilder& out) { pf::column(out, pf::COL.top); pf::seat(out, 0, pf::COL.top, 0, 1); }
// :96
struct TAPED_T { double every, hw, hh, y; };
inline constexpr TAPED_T TAPED = {4, 0.074, 0.1, 1.55};
inline void boulevardLampTaped(MeshBuilder& out) {
  boulevardLamp(out);
  for (int i = 0; i < 2; i++) {
    const double a = 0.9 + i * 2.6, r = pf::COL.shaftR0 + 0.008;
    affiche(out, "flyer", std::sin(a) * r, TAPED.y + i * 0.24, std::cos(a) * r, std::sin(a), std::cos(a), TAPED.hw, TAPED.hh, 11 + i, false).tilt = i ? -0.06 : 0.09;
  }
}
// :111 the avenue's candelabra
inline void boulevardLampConsole(MeshBuilder& out) {
  using namespace pf;
  const double top = 7.1, hs = 0.8;
  column(out, top);
  seat(out, 0, top, 0, 0.85);
  for (double s : {-1.0, 1.0}) {
    const double hang = top - 1.75, hy = hang + LN_H * hs + 0.03;
    tube(out, {{0, top - 1.2, 0}, {s * 0.4, top - 0.9, 0}, {s * 0.95, top - 0.72, 0}, {s * 1.25, top - 0.95, 0}, {s * 1.3, hy, 0}},
         {0.06, 0.045, 0.038, 0.034, 0.025}, 5, IRON_G);
    tube(out, {{s * 0.1, top - 1.65, 0}, {s * 0.45, top - 1.4, 0}, {s * 0.62, top - 1.05, 0}, {s * 0.5, top - 0.9, 0}, {s * 0.4, top - 1.0, 0}}, {0.026}, 3, IRON_G);
    seat(out, s * 1.3, hang, 0, hs, false);
  }
}
// :132
TUNE(double, WALL_S, 1.3);
inline void boulevardWallLamp(MeshBuilder& out) {
  using namespace pf;
  const double S = WALL_S, ls = 0.78 * S, out1 = 0.8 * S;
  auto P = [&](double y, double z) -> V3 { return {0, y * S, z * S}; };
  box(out, 0, 0, 0.02, 0.05 * S, 0.14 * S, 0.02, IRON_G, FIXED);
  tube(out, {P(0.1, 0.04), P(0.11, 0.3), P(0.12, 0.6), P(0.12, 0.8)}, {0.02 * S}, 5, IRON_G);
  { LatheOpts o; o.capBottom = true; lathe(out, 0, out1, {{0.1 * S, 0.1 * S}, {0.1 * S, 0.12 * S}, {0.07 * S, 0.13 * S}}, 6, IRON_G, FIXED, o); }
  tube(out, {P(-0.2, 0.04), P(-0.12, 0.2), P(-0.02, 0.4), P(0.07, 0.56), P(0.04, 0.64), P(-0.02, 0.6)}, {0.022 * S}, 4, IRON_G);
  seat(out, 0, 0.13 * S, out1, ls, true);
}

// :155 THE DAVIOUD BENCH
inline void boulevardBench(MeshBuilder& out) {
  if (fine::mark(out, fine::BOULEVARD_BENCH)) return;   // (port) furniture_fine.hpp
  using namespace pf;
  const Rgb greens[4] = {{0.13, 0.27, 0.19}, {0.12, 0.25, 0.18}, {0.14, 0.28, 0.2}, {0.12, 0.26, 0.19}};
  const double L = 0.9;
  box(out, 0, 0.45, 0.17, L, 0.02, 0.075, greens[0], FIXED);
  box(out, 0, 0.445, -0.03, L, 0.02, 0.075, greens[1], FIXED);
  slab(out, 0, 0.64, -0.195, L, 0.075, 0.02, 0.3, greens[2]);
  slab(out, 0, 0.84, -0.256, L, 0.075, 0.02, 0.3, greens[3]);
  for (double x : {-0.82, 0.82}) {
    member(out, x, {{0.31, 0.0}, {0.27, 0.2}, {0.21, 0.42}}, 0.05, 0.045, IRON);
    member(out, x, {{-0.34, 0.0}, {-0.28, 0.2}, {-0.16, 0.42}}, 0.05, 0.045, IRON);
    member(out, x, {{0.28, 0.43}, {-0.2, 0.43}}, 0.05, 0.035, IRON);
    member(out, x, {{-0.16, 0.43}, {-0.2, 0.6}, {-0.27, 0.8}, {-0.3, 0.97}}, 0.05, 0.04, IRON);
    box(out, x, 0.012, 0.32, 0.04, 0.012, 0.06, IRON, FIXED);
    box(out, x, 0.012, -0.35, 0.04, 0.012, 0.06, IRON, FIXED);
  }
  box(out, 0, 0.13, -0.02, L - 0.08, 0.012, 0.012, IRON, FIXED);
}

// :180 the Wallace fountain stand-in
inline void wallaceFountain(MeshBuilder& out) {
  const Rgb g = pf::BOULEVARD_GREEN;
  prism(out, 0, 0, 0, 0.35, 0.45, 8, g);
  prism(out, 0, 0, 0.35, 0.95, 0.3, 8, g, FIXED, 0.26);
  for (int i = 0; i < 4; i++) {
    const double a = ((double)i / 4) * M_PI * 2 + M_PI / 4;
    prism(out, std::sin(a) * 0.2, std::cos(a) * 0.2, 0.95, 1.95, 0.06, 6, g);
  }
  prism(out, 0, 0, 1.95, 2.15, 0.36, 8, g);
  prism(out, 0, 0, 2.15, 2.55, 0.34, 8, g, FIXED, 0.08);
  prism(out, 0, 0, 2.55, 2.72, 0.05, 6, g, FIXED, 0.0);
}

namespace pf {
// :199 an ad from the library: the 2 m2 sheet, or the 8 m2 panel's landscape, facing dir (+-z)
inline void poster(MeshBuilder& out, double cx, double cy, double cz, double hw, double hh, double dir, double seed) {
  affiche(out, hw / hh > 1.2 ? "landscape" : "portrait", cx, cy, cz + dir * AFFICHE_LIFT, 0, dir, hw, hh, seed);
}
// :242 RATP's stop post
inline void ratpPost(MeshBuilder& out, double x, double z, double seed) {
  const Rgb LINES[7] = {{0.0, 0.62, 0.52}, {0.95, 0.82, 0.1}, {0.84, 0.22, 0.2}, {0.2, 0.42, 0.72}, {0.9, 0.55, 0.12}, {0.55, 0.3, 0.6}, {0.45, 0.72, 0.25}};
  box(out, x, 1.45, z, 0.035, 1.45, 0.035, {0.45, 0.47, 0.49}, FIXED);
  box(out, x, 2.75, z, 0.02, 0.32, 0.26, ANTHRACITE, FIXED);
  const int n = 2 + (int)std::floor(hash(seed, 5) * 2);
  for (double sx : {-1.0, 1.0}) {
    box(out, x + sx * 0.024, 2.96, z, 0.003, 0.05, 0.22, WHITE, FIXED);
    box(out, x + sx * 0.024, 2.62, z - 0.16, 0.003, 0.08, 0.08, {0.0, 0.62, 0.52}, FIXED);
    for (int i = 0; i < n; i++) {
      const Rgb c = LINES[(int)std::floor(hash(seed, 7 + i) * 7)];
      box(out, x + sx * 0.024, 2.62, z - 0.02 + i * 0.13, 0.003, 0.055, 0.055, c, FIXED);
      box(out, x + sx * 0.028, 2.62, z - 0.02 + i * 0.13, 0.002, 0.025, 0.03, WHITE, FIXED);
    }
  }
}
}  // namespace pf

// :208 THE BUS SHELTER (JCDecaux for RATP); without a shelter, the post alone
inline void boulevardBusStop(MeshBuilder& out, bool shelter = true, double seed = 0) {
  using namespace pf;
  if (!shelter) { ratpPost(out, 0, 0, seed); return; }
  if (fine::mark(out, fine::BOULEVARD_SHELTER)) { for (double d : {1.0, -1.0}) affiche(out, "portrait", 1.78 + d * (0.05 + AFFICHE_LIFT), 1.45, -0.15, d, 0, 0.58, 0.86, seed + d); ratpPost(out, 2.3, 0.3, seed); return; }   // (port)
  const Rgb glass = {0.6, 0.68, 0.72}, frit = {0.72, 0.74, 0.74};
  box(out, 0, 2.52, -0.12, 1.85, 0.05, 0.85, ANTHRACITE, FIXED);
  box(out, 0, 2.66, 0.7, 1.4, 0.12, 0.025, ANTHRACITE, FIXED);
  box(out, -0.3, 2.68, 0.73, 0.65, 0.045, 0.006, WHITE, FIXED);
  box(out, 0.9, 2.66, 0.73, 0.14, 0.08, 0.006, {0.95, 0.82, 0.1}, FIXED);
  for (double x : {-1.78, 0.0, 1.78}) box(out, x, 1.25, -0.9, 0.04, 1.25, 0.04, ANTHRACITE, FIXED);
  for (double x : {-1.78, 1.78}) box(out, x, 1.25, 0.6, 0.035, 1.25, 0.035, ANTHRACITE, FIXED);
  box(out, 0, 1.4, -0.93, 1.74, 1.0, 0.012, glass, FIXED);
  box(out, 0, 1.05, -0.95, 1.74, 0.03, 0.004, frit, FIXED);
  box(out, -1.78, 1.3, -0.15, 0.03, 0.95, 0.7, ANTHRACITE, FIXED);
  box(out, -1.74, 1.4, -0.15, 0.005, 0.7, 0.55, {0.9, 0.9, 0.86}, FIXED);
  box(out, -1.74, 1.4, -0.15, 0.007, 0.5, 0.4, {0.78, 0.84, 0.9}, FIXED);
  box(out, 1.78, 1.45, -0.15, 0.05, 0.95, 0.68, ANTHRACITE, FIXED);
  for (double d : {1.0, -1.0}) affiche(out, "portrait", 1.78 + d * (0.05 + AFFICHE_LIFT), 1.45, -0.15, d, 0, 0.58, 0.86, seed + d);
  for (double z : {-0.74, -0.58}) box(out, 0.1, 0.47, z, 1.1, 0.025, 0.06, {0.5, 0.52, 0.52}, FIXED);
  for (double x : {-0.7, 0.9}) {
    box(out, x, 0.24, -0.84, 0.03, 0.24, 0.03, ANTHRACITE, FIXED);
    box(out, x, 0.45, -0.7, 0.03, 0.015, 0.16, ANTHRACITE, FIXED);
  }
  ratpPost(out, 2.3, 0.3, seed);
}

// :263 THE HORODATEUR
inline void horodateur(MeshBuilder& out) {
  if (fine::mark(out, fine::HORODATEUR)) return;   // (port)
  using namespace pf;
  const Rgb body = {0.3, 0.31, 0.32}, dark = {0.12, 0.13, 0.14};
  box(out, 0, 0.04, 0, 0.17, 0.04, 0.12, dark, FIXED);
  box(out, 0, 0.8, 0, 0.14, 0.72, 0.1, body, FIXED);
  slab(out, 0, 1.68, -0.02, 0.16, 0.18, 0.12, 0, body);
  box(out, 0.165, 1.72, 0, 0.004, 0.09, 0.09, dark, FIXED);
  box(out, 0.165, 1.56, 0, 0.004, 0.04, 0.08, {0.75, 0.75, 0.73}, FIXED);
  box(out, 0.165, 1.2, 0, 0.004, 0.06, 0.07, {0.1, 0.5, 0.3}, FIXED);
  box(out, 0, 1.98, 0, 0.012, 0.12, 0.012, body, FIXED);
  box(out, 0, 2.18, 0, 0.11, 0.11, 0.015, {0.1, 0.3, 0.68}, FIXED);
  box(out, 0, 2.18, 0, 0.035, 0.07, 0.018, WHITE, FIXED);
}

// :286 THE SUCETTE: the low one or the tall one by seed
inline void sucette(MeshBuilder& out, double seed = 0) {
  using namespace pf;
  const Rgb frame = {0.2, 0.23, 0.22};
  const bool tall = hash(seed, 9) < 0.4;
  auto fluted = [&](double y0, double y1, double hx, double hz) {
    box(out, 0, (y0 + y1) / 2, 0, hx, (y1 - y0) / 2, hz, frame, FIXED);
    for (double s : {-1.0, 1.0}) {
      for (int i = 0; i < 4; i++) box(out, -hx + (i + 0.5) * (hx * 2 / 4), (y0 + y1) / 2, s * (hz + 0.008), 0.012, (y1 - y0) / 2 - 0.02, 0.008, {0.26, 0.3, 0.28}, FIXED);
      for (int i = 0; i < 3; i++) box(out, s * (hx + 0.008), (y0 + y1) / 2, -hz + (i + 0.5) * (hz * 2 / 3), 0.008, (y1 - y0) / 2 - 0.02, 0.012, {0.26, 0.3, 0.28}, FIXED);
    }
  };
  const double y = tall ? 2.95 : 1.3;
  const bool fineOne = fine::mark(out, tall ? fine::SUCETTE_TALL : fine::SUCETTE); if (!fineOne) {   // (port)
  if (tall) {
    box(out, 0, 0.42, 0, 0.17, 0.42, 0.13, frame, FIXED);
    fluted(0.84, 2.07, 0.14, 0.1);
    box(out, 0, 1.7, 0.115, 0.07, 0.07, 0.01, {0.32, 0.36, 0.33}, FIXED);
    box(out, 0, 1.7, -0.115, 0.07, 0.07, 0.01, {0.32, 0.36, 0.33}, FIXED);
  } else {
    fluted(0, 0.34, 0.6, 0.08);
  }
  box(out, 0, y, 0, 0.7, 0.98, 0.07, frame, FIXED);
  box(out, 0, y + 1.02, 0, 0.74, 0.04, 0.1, frame, FIXED);
  }
  poster(out, 0, y, 0.07, 0.6, 0.88, 1, seed);
  poster(out, 0, y, -0.07, 0.6, 0.88, -1, seed + 1);
}

// :323 THE TREE PIT (body); treePit(guard) below returns the Model
inline void treePitBuild(MeshBuilder& out, bool guard) {
  using namespace pf;
  if (fine::mark(out, guard ? fine::TREE_GUARD : fine::TREE_PIT)) return;   // (port)
  const Rgb grate = {0.14, 0.15, 0.15};
  const double H = 0.012;
  out.quad({{{-0.75, H, -0.75}, {-0.75, H, 0.75}, {0.75, H, 0.75}, {0.75, H, -0.75}}}, {0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, grate, FIXED);
  out.quad({{{-0.55, H + 0.004, -0.55}, {-0.55, H + 0.004, 0.55}, {0.55, H + 0.004, 0.55}, {0.55, H + 0.004, -0.55}}}, {0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, {0.2, 0.21, 0.2}, FIXED);
  if (!guard) return;
  const double R = 0.36;
  for (int i = 0; i < 6; i++) {
    const double a = ((double)i / 6) * M_PI * 2 + M_PI / 6;
    strut(out, {std::sin(a) * R, 0.01, std::cos(a) * R}, {std::sin(a) * R, 1.65, std::cos(a) * R}, 0.022, 0.022, IRON, FIXED, false);
  }
  for (double y : {0.35, 1.55}) prism(out, 0, 0, y, y + 0.03, R + 0.012, 8, IRON, FIXED, R + 0.012, false);
}

namespace pf {
// :346 a round of leaves: a clipped shrub as a short flaring prism under a taper
inline void shrub(MeshBuilder& out, double x, double y, double z, double r, double h, const Rgb& c) {
  prism(out, x, z, y, y + h * 0.45, r * 0.75, 8, c, FIXED, r, false);
  prism(out, x, z, y + h * 0.45, y + h, r, 8, c, FIXED, r * 0.3);
}
}  // namespace pf

// :357 THE JARDINIERE
inline void jardiniere(MeshBuilder& out, double seed = 0) {
  using namespace pf;
  const bool green = hash(seed, 1) < 0.6;
  const Rgb body = green ? pf::BOULEVARD_GREEN : Rgb{0.62, 0.61, 0.58};
  const Rgb trim = green ? IRON : Rgb{0.55, 0.54, 0.51};
  if (fine::mark(out, fine::PLANTER + fine::pick(seed, 4), 0, 0, 0, 0, body, trim)) return;   // (port)
  box(out, 0, 0.3, 0, 0.26, 0.3, 0.62, body, FIXED);
  box(out, 0, 0.6, 0, 0.28, 0.02, 0.64, trim, FIXED);
  box(out, 0, 0.6, 0, 0.22, 0.012, 0.56, {0.22, 0.17, 0.12}, FIXED);
  const Rgb leaves[4] = {{0.2, 0.36, 0.17}, {0.26, 0.42, 0.2}, {0.42, 0.46, 0.34}, {0.16, 0.3, 0.16}};
  for (int i = 0; i < 3; i++) {
    const double z = -0.4 + i * 0.4;
    const double k = hash(seed, 3 + i);
    if (k < 0.55) shrub(out, 0, 0.6, z, 0.2 + k * 0.1, 0.42, leaves[(int)std::floor(hash(seed, 9 + i) * 4)]);
    else {
      shrub(out, 0, 0.6, z, 0.22, 0.3, {0.46, 0.52, 0.4});
      for (int j = 0; j < 5; j++) box(out, (hash(seed, 20 + i * 5 + j) - 0.5) * 0.3, 1.0, z + (hash(seed, 40 + i * 5 + j) - 0.5) * 0.3, 0.012, 0.07, 0.012, {0.48, 0.38, 0.68}, FIXED);
    }
  }
  if (hash(seed, 2) < 0.4) for (int j = 0; j < 6; j++) {
    const Rgb fl[3] = {{0.95, 0.3, 0.3}, {0.98, 0.8, 0.2}, {0.9, 0.9, 0.88}};
    box(out, (hash(seed, 60 + j) - 0.5) * 0.4, 0.86 + hash(seed, 70 + j) * 0.1, (hash(seed, 80 + j) - 0.5) * 1.1, 0.03, 0.03, 0.03, fl[j % 3], FIXED);
  }
}

// :381 a box ball in its pot
inline void boxwoodPot(MeshBuilder& out, double seed = 0) {
  using namespace pf;
  const Rgb pot = hash(seed, 1) < 0.5 ? Rgb{0.62, 0.38, 0.26} : Rgb{0.14, 0.15, 0.15};
  prism(out, 0, 0, 0, 0.42, 0.2, 8, pot, FIXED, 0.25, false);
  prism(out, 0, 0, 0.42, 0.47, 0.27, 8, pot, FIXED, 0.27);
  prism(out, 0, 0, 0.46, 0.475, 0.22, 8, {0.22, 0.17, 0.12});
  TopiaryOpts o; o.seed = seed; o.sink = 0;
  topiaryBall(out, 0, 0.45, 0, 0.3, hash(seed, 2) < 0.7 ? Rgb{0.18, 0.34, 0.16} : Rgb{0.26, 0.42, 0.2}, o);
}

// :395 THE LA POSTE BOX
inline void laPosteBox(MeshBuilder& out) {
  if (fine::mark(out, fine::POSTE_BOX)) return;   // (port)
  using namespace pf;
  const Rgb yellow = {1.0, 0.85, 0.12}, blue = {0.1, 0.24, 0.55};
  box(out, 0, 0.03, 0, 0.12, 0.03, 0.12, ANTHRACITE, FIXED);
  box(out, 0, 0.42, 0, 0.05, 0.4, 0.05, {0.45, 0.46, 0.47}, FIXED);
  box(out, 0, 1.02, 0, 0.19, 0.22, 0.24, yellow, FIXED);
  slab(out, 0, 1.27, 0, 0.19, 0.03, 0.22, 0, yellow);
  slab(out, 0, 1.3, 0, 0.17, 0.02, 0.17, 0, yellow);
  box(out, 0.192, 1.14, 0, 0.006, 0.02, 0.15, {0.08, 0.08, 0.09}, FIXED);
  box(out, 0.2, 1.17, 0, 0.012, 0.012, 0.17, yellow, FIXED);
  box(out, 0.194, 0.96, 0, 0.004, 0.08, 0.13, blue, FIXED);
  box(out, 0.198, 0.96, 0, 0.003, 0.035, 0.06, yellow, FIXED);
  box(out, 0.194, 0.86, 0, 0.004, 0.012, 0.13, {0.92, 0.92, 0.9}, FIXED);
}

// :416 A PARIS AD PANEL, the 8 m2 "senior"
inline void boulevardPanel(MeshBuilder& out, double seed = 0) {
  using namespace pf;
  if (!fine::mark(out, fine::SENIOR)) {   // (port)
  box(out, 0, 1.2, 0, 0.12, 1.2, 0.12, ANTHRACITE, FIXED);
  box(out, 0, 3.5, 0, 1.75, 1.25, 0.09, ANTHRACITE, FIXED);
  box(out, 0, 4.8, 0, 1.6, 0.04, 0.2, ANTHRACITE, FIXED);
  }
  poster(out, 0, 3.5, 0.09, 1.6, 1.2, 1, seed);
  poster(out, 0, 3.5, -0.09, 1.6, 1.2, -1, seed + 3);
}

namespace pf {
inline const Rgb COLOURS[6] = {{0.85, 0.3, 0.25}, {0.95, 0.78, 0.3}, {0.3, 0.5, 0.75}, {0.62, 0.42, 0.22}, {0.55, 0.25, 0.45}, {0.3, 0.55, 0.32}};  // :456
}
// :430 THE CAFE BOARD
TUNE(int, BOARDS_BY_SHOP, 1);
inline void cafeBoard(MeshBuilder& out, double seed = 0) {
  using namespace pf;
  if (BOARDS_BY_SHOP && fine::collecting) return;   // (port) shop_goods.hpp sets the boards by their doors, with words on them
  const bool white = hash(seed, 1) < 0.5;
  const Rgb frame = white ? Rgb{0.9, 0.9, 0.88} : Rgb{0.12, 0.12, 0.13};
  const bool slate = hash(seed, 2) < 0.65;
  if (fine::mark(out, slate ? fine::CAFE_SLATE : fine::CAFE_PAINTED, 0, 0, 0, 0, frame, slate ? Rgb{0.075, 0.09, 0.085} : COLOURS[(int)std::floor(hash(seed, 3) * 6)])) return;   // (port)
  const double T = 0.2;
  for (double s : {1.0, -1.0}) {
    const double t = s * T;
    const double z0 = s * 0.2;
    auto at = [&](double v, double d) -> V2 { return {v * std::cos(T) + 0, z0 - s * v * std::sin(T) + s * d * std::cos(T)}; };
    const V2 c = at(0.56, 0);
    slab(out, 0, c[0], c[1], 0.33, 0.56, 0.015, t, frame);
    const V2 f = at(0.5, 0.018);
    slab(out, 0, f[0], f[1], 0.27, 0.4, 0.004, t, slate ? Rgb{0.1, 0.12, 0.11} : COLOURS[(int)std::floor(hash(seed, 3 + (s > 0 ? 0 : 1)) * 6)]);
    const V2 h = at(1.0, 0.018);
    slab(out, 0, h[0], h[1], 0.27, 0.06, 0.004, t, white ? Rgb{0.25, 0.22, 0.2} : Rgb{0.92, 0.9, 0.84});
    if (slate) for (int k = 0; k < 6; k++) {
      const V2 l = at(0.78 - k * 0.11, 0.024);
      slab(out, -0.05 + (hash(seed, 10 + k) - 0.5) * 0.08, l[0], l[1], 0.12 + hash(seed, 20 + k) * 0.1, 0.012, 0.003, t, {0.9, 0.9, 0.86});
    }
  }
}

// :467 THE STONE BENCH of the Paris squares
inline void stoneBench(MeshBuilder& out, double seed = 0) {
  if (fine::mark(out, fine::STONE_BENCH)) return;   // (port)
  const Rgb tones[4] = {{0.5, 0.5, 0.48}, {0.47, 0.47, 0.46}, {0.52, 0.51, 0.49}, {0.48, 0.48, 0.47}};
  for (int i = 0; i < 4; i++) box(out, -1.65 + i * 1.1, 0.4, 0, 0.545, 0.075, 0.22, tones[((i + (int)seed) % 4 + 4) % 4], FIXED);
  for (double x : {-1.9, -0.65, 0.65, 1.9}) box(out, x, 0.165, 0, 0.13, 0.165, 0.13, {0.44, 0.44, 0.43}, FIXED);
}

namespace pf {
// :478
inline const Rgb WOOD[5] = {{0.55, 0.38, 0.22}, {0.5, 0.34, 0.2}, {0.58, 0.41, 0.25}, {0.52, 0.36, 0.21}, {0.56, 0.39, 0.23}};
inline const Rgb CONCRETE = {0.62, 0.61, 0.58}, STEEL = {0.27, 0.29, 0.3}, STEEL_SEAT = {0.34, 0.36, 0.37};
}
// :484 a backless wooden plank bench
inline void plankBench(MeshBuilder& out) {
  if (fine::mark(out, fine::PLANK_BENCH)) return;   // (port)
  using namespace pf;
  for (int i = 0; i < 5; i++) box(out, 0, 0.44, -0.2 + i * 0.1, 1.0, 0.02, 0.04, WOOD[i], FIXED);
  for (double x : {-0.72, 0.72}) box(out, x, 0.21, 0, 0.13, 0.21, 0.24, CONCRETE, FIXED);
}
// :490 a modern steel bench, with a raked back or none
inline void steelBench(MeshBuilder& out, bool back = false) {
  if (fine::mark(out, back ? fine::STEEL_BACK_BENCH : fine::STEEL_BENCH)) return;   // (port)
  using namespace pf;
  for (int i = 0; i < 7; i++) box(out, 0, 0.44, -0.2 + i * 0.065, 0.95, 0.012, 0.024, STEEL_SEAT, FIXED);
  if (back) for (int i = 0; i < 4; i++) slab(out, 0, 0.56 + i * 0.1, -0.24 - i * 0.03, 0.95, 0.03, 0.012, 0.28, STEEL_SEAT);
  for (double x : {-0.78, 0.78}) {
    box(out, x, 0.42, 0, 0.02, 0.02, 0.25, STEEL, FIXED);
    box(out, x, 0.21, 0.2, 0.02, 0.21, 0.02, STEEL, FIXED);
    box(out, x, back ? 0.45 : 0.21, -0.22, 0.02, back ? 0.45 : 0.21, 0.02, STEEL, FIXED);
  }
}

// ================= famous-lamps.ts =================
struct CE_T { double h, arm, rise, baseR, mastR0, mastR1; };
inline constexpr CE_T CE = {12, 1.7, 0.75, 0.2, 0.1, 0.05};          // famous-lamps.ts:21
struct MAR_T { double h, arm, mastR0, mastR1; };
inline constexpr MAR_T MAR = {9, 1.9, 0.1, 0.055};                   // :22
namespace pf {
inline const Rgb MAST_GREY = {0.3, 0.34, 0.32}, GLASS_FL = {0.95, 0.9, 0.78}, LED = {0.92, 0.95, 1};  // famous-lamps.ts:17 (IRON as above)
}
// :25 Champs-Elysees Wilmotte mast
inline void champsElyseesMast(MeshBuilder& out) {
  using namespace pf;
  const double H = CE.h;
  lathe(out, 0, 0, {{CE.baseR, 0}, {CE.baseR, 0.18}, {0.14, 0.24}, {0.14, 1.0}, {0.12, 1.06}, {CE.mastR0 + 0.01, 1.12}}, 8, IRON, FIXED);
  lathe(out, 0, 0, {{CE.mastR0, 1.12}, {0.075, H * 0.62}, {0.088, H * 0.62}, {0.088, H * 0.62 + 0.06}, {0.07, H * 0.62 + 0.1}, {CE.mastR1, H - 0.1}}, 6, IRON, FIXED);
  const double a = CE.arm, y0 = H - 0.15;
  tube(out, {{0, y0, 0}, {-0.1, y0 + 0.35, 0}, {-0.45, y0 + CE.rise, 0}, {-a * 0.8, y0 + CE.rise - 0.06, 0}, {-a, y0 + CE.rise - 0.3, 0}},
       {0.052, 0.045, 0.04, 0.034, 0.03}, 5, IRON);
  lathe(out, 0, 0, {{0.06, H - 0.1}, {0.045, H + 0.02}, {0, H + 0.2}}, 4, IRON, FIXED);
  const double lx = -a, ly = y0 + CE.rise - 0.38;
  { LatheOpts o; o.capBottom = false; lathe(out, lx, 0, {{0.05, ly + 0.34}, {0.2, ly + 0.28}, {0.3, ly + 0.12}, {0.3, ly + 0.04}}, 8, IRON, FIXED, o); }
  lathe(out, lx, 0, {{0.29, ly + 0.05}, {0.2, ly - 0.02}, {0.0, ly - 0.05}}, 8, GLASS_FL, EMIT);
}
// :52 Marechaux masts
inline void marechauxMast(MeshBuilder& out) {
  using namespace pf;
  const double H = MAR.h, a = MAR.arm;
  lathe(out, 0, 0, {{0.16, 0}, {0.16, 0.5}, {0.12, 0.55}, {MAR.mastR0, 0.6}, {MAR.mastR1, H}}, 8, MAST_GREY, FIXED);
  tube(out, {{0, H - 0.2, 0}, {-0.25, H + 0.1, 0}, {-a * 0.6, H + 0.28, 0}, {-a, H + 0.36, 0}}, {0.05, 0.042, 0.035, 0.03}, 5, MAST_GREY);
  box(out, -a - 0.1, H + 0.38, 0, 0.3, 0.06, 0.12, MAST_GREY, FIXED);
  box(out, -a - 0.1, H + 0.31, 0, 0.27, 0.012, 0.1, LED, EMIT);
}

// ================= Model objects (placeModel's memo keys; LAMP_LIGHTS carried) =================
#define GEO_PF_MODEL(NAME) inline const Model NAME##M{#NAME, [](MeshBuilder& o) { NAME(o); }, false, {}}
GEO_PF_MODEL(boulevardBench);
GEO_PF_MODEL(horodateur);
GEO_PF_MODEL(laPosteBox);
GEO_PF_MODEL(wallaceFountain);
GEO_PF_MODEL(plankBench);
#undef GEO_PF_MODEL
// furniture.ts:84/:109/:130/:153 LAMP_LIGHTS.set(...)
inline const Model boulevardLampM{"boulevardLamp", [](MeshBuilder& o) { boulevardLamp(o); }, true, {ModelLight{{0, pf::COL.top + 0.4, 0}, std::nullopt, std::nullopt}}};
inline const Model boulevardLampTapedM{"boulevardLampTaped", [](MeshBuilder& o) { boulevardLampTaped(o); }, true, {ModelLight{{0, pf::COL.top + 0.4, 0}, std::nullopt, std::nullopt}}};
inline const Model boulevardLampConsoleM{"boulevardLampConsole", [](MeshBuilder& o) { boulevardLampConsole(o); }, true,
  {ModelLight{{0, 7.1 + 0.35, 0}, std::nullopt, std::nullopt}, ModelLight{{-1.3, 5.4, 0}, std::nullopt, std::nullopt}, ModelLight{{1.3, 5.4, 0}, std::nullopt, std::nullopt}}};
inline const Model boulevardWallLampM{"boulevardWallLamp", [](MeshBuilder& o) { boulevardWallLamp(o); }, true,
  {ModelLight{{0, (0.13 + LN_H * 0.78 * 0.5) * WALL_S, 0.8 * WALL_S}, std::nullopt, std::nullopt}}};
// famous-lamps.ts:48, :63
inline const Model champsElyseesMastM{"champsElyseesMast", [](MeshBuilder& o) { champsElyseesMast(o); }, true,
  {ModelLight{{-CE.arm, CE.h + CE.rise - 0.45, 0}, 11.0, std::nullopt}}};
inline const Model marechauxMastM{"marechauxMast", [](MeshBuilder& o) { marechauxMast(o); }, true,
  {ModelLight{{-MAR.arm - 0.1, MAR.h + 0.3, 0}, 10.0, std::nullopt}}};
// station-panels.ts:79 parisTramShelter = (o) => boulevardBusStop(o, true, 0)
inline const Model boulevardTramShelterM{"boulevardTramShelter", [](MeshBuilder& o) { boulevardBusStop(o, true, 0); }, false, {}};
// :323 treePit(guard): one stable Model per guard (the TS makes a closure per call; city.ts calls it per tree, so the memo there is by closure and never hits)
inline const Model& treePit(bool guard) {
  return memoModel(guard ? "treePit|1" : "treePit|0", [&] { return Model{"treePit", [guard](MeshBuilder& o) { treePitBuild(o, guard); }, false, {}}; });
}
// the closures square-benches.ts keeps (one per model): stone 0..3, steel, steelBack
inline const Model& stoneBenchM(int i) {
  return memoModel("stoneBench|" + std::to_string(i), [&] { return Model{"stoneBench", [i](MeshBuilder& o) { stoneBench(o, i); }, false, {}}; });
}
inline const Model& steelBenchM(bool back) {
  return memoModel(back ? "steelBench|1" : "steelBench|0", [&] { return Model{"steelBench", [back](MeshBuilder& o) { steelBench(o, back); }, false, {}}; });
}

}  // namespace geo
