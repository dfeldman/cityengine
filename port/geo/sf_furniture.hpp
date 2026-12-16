// sf_furniture.hpp — src/render/sf/street-lights.ts (SF's street lights) and src/render/signal-models.ts (+ signalLamps of render/lamps.ts), complete.
// Line-by-line ports, tagged `// file.ts:N`. Builders are `void f(MeshBuilder&)`; the ones city.ts hands to placeModel bare are `inline const Model <name>M`
// (LAMP_LIGHTS carried); sfMast(reach) is a memoised Model; signalFor returns the stable Model of the chosen post/mast/paris model.
// Golden: golden/us-furniture.ts, test tests/us_furniture_test.cpp.
#pragma once
#include <optional>
#include <string>
#include <vector>
#include "models.hpp"
#include "js_trig.hpp"

namespace geo {

// ============================== sf/street-lights.ts ==============================
namespace sfl {
// street-lights.ts:17-27 tunables
constexpr double HEAD_LEN = 0.72, HEAD_W = 0.32, HEAD_T = 0.12;
inline const Rgb HEAD_GREY = {0.46, 0.48, 0.5};
inline const Rgb HEAD_TOP = {0.56, 0.58, 0.6};
inline const Rgb LENS = {0.98, 0.9, 0.76};
inline const Rgb GALV = {0.52, 0.54, 0.56};
inline const Rgb CONCRETE = {0.66, 0.66, 0.64};
inline const Rgb STEEL = {0.54, 0.56, 0.58};
constexpr int ARM_SIDES = 5;
constexpr double HEAD_DROP = 0.04;
// street-lights.ts:32
inline const std::array<std::array<double, 2>, 8> SEC = {{{-0.85, -1}, {0.85, -1}, {1, -0.35}, {0.78, 0.55}, {0.3, 1}, {-0.3, 1}, {-0.78, 0.55}, {-1, -0.35}}};
// street-lights.ts:34
inline const std::array<std::array<double, 3>, 4> STATIONS = {{{0, 0.8, 0.85}, {0.3, 1, 1}, {0.75, 0.96, 0.9}, {1, 0.72, 0.5}}};
// vtx / tri of street-lights.ts:37-50 are models.ts's md::vtx / md::tri (same arithmetic)
}  // namespace sfl

// street-lights.ts:57 — The LED cobra head; returns the lens centre.
inline V3 cobraHead(MeshBuilder& out, double x, double y, double z, double scale = 1) {
  using namespace sfl;
  const double L = HEAD_LEN * scale, hw = HEAD_W / 2 * scale, ht = HEAD_T / 2 * scale;
  const double cy = y - HEAD_DROP * scale;
  std::vector<std::vector<uint32_t>> rings;
  for (const auto& st : STATIONS) {
    const double t = st[0], ws = st[1], ts = st[2];
    std::vector<uint32_t> ring;
    for (int k = 0; k < 8; k++) {
      const double sz = SEC[k][0], sy = SEC[k][1];
      const bool top = sy > 0.5;
      const V3 n = k < 2 ? V3{0, -1, sz * 0.25} : V3{0, sy * 0.8, sz * 0.9};
      ring.push_back(md::vtx(out, {x - t * L, cy + sy * ht * ts, z + sz * hw * ws}, n, top ? HEAD_TOP : HEAD_GREY, FIXED));
    }
    rings.push_back(ring);
  }
  for (size_t i = 0; i + 1 < rings.size(); i++) for (int k = 0; k < 8; k++) {
    const int k1 = (k + 1) % 8;
    md::tri(out, rings[i][k], rings[i][k1], rings[i + 1][k1]); md::tri(out, rings[i][k], rings[i + 1][k1], rings[i + 1][k]);
  }
  const double wsT = STATIONS[3][1], tsT = STATIONS[3][2];
  const uint32_t tc = md::vtx(out, {x - L, cy, z}, {-1, 0, 0}, HEAD_GREY, FIXED);
  std::vector<uint32_t> tp;
  for (int k = 0; k < 8; k++) tp.push_back(md::vtx(out, {x - L, cy + SEC[k][1] * ht * tsT, z + SEC[k][0] * hw * wsT}, {-1, 0, 0}, HEAD_GREY, FIXED));
  for (int k = 0; k < 8; k++) md::tri(out, tc, tp[k], tp[(k + 1) % 8]);
  const double ly = cy - ht * STATIONS[1][2] - 0.003 * scale;
  const double x0 = x - L * 0.1, x1 = x - L * 0.9, lz = hw * 0.74;
  out.quad({{{x0, ly, z - lz}, {x0, ly, z + lz}, {x1, ly, z + lz}, {x1, ly, z - lz}}}, {0, -1, 0}, UVQ, LENS, EMIT);
  {
    LatheOpts lo; lo.capTop = true;
    lathe(out, x - L * 0.3, z, {{0.045 * scale, cy + ht * 0.95}, {0.04 * scale, cy + ht * 0.95 + 0.07 * scale}}, 5, {0.3, 0.31, 0.32}, FIXED, lo);
  }
  return {x - L * 0.5, ly, z};
}

// street-lights.ts:90
inline std::vector<V3> armPath(double x0, double y0, double len, double rise, double endLift = 0.14) {
  std::vector<V3> pts;
  for (int k = 0; k <= 4; k++) {
    const double t = (double)k / 4;
    pts.push_back({x0 - len * t, y0 + rise * t * t + (k == 4 ? 0.0 : 0.0) - 0 * endLift, 0});
  }
  return pts;
}

// street-lights.ts:100-111
constexpr double POLE_R = 0.125;
constexpr double COBRA_ARM_Y = 8.3, COBRA_ARM_LEN = 2.2, COBRA_ARM_RISE = 0.34;
inline const V3 COBRA_ON_POLE_LIGHT = [] {
  const double x = -POLE_R - COBRA_ARM_LEN;
  return V3{x - sfl::HEAD_LEN * 0.5, COBRA_ARM_Y + COBRA_ARM_RISE + 0.01 - sfl::HEAD_DROP - sfl::HEAD_T / 2 * 1.0 - 0.003, 0};
}();

// street-lights.ts:113
inline void cobraHeadArm(MeshBuilder& out) {
  using namespace sfl;
  const double y0 = COBRA_ARM_Y;
  box(out, -POLE_R - 0.03, y0, 0, 0.07, 0.07, 0.06, GALV, FIXED);
  const std::vector<V3> path = armPath(-POLE_R, y0, COBRA_ARM_LEN, COBRA_ARM_RISE);
  tube(out, path, {0.038, 0.034, 0.03, 0.028, 0.026}, ARM_SIDES, GALV, FIXED);
  tube(out, {{-POLE_R, y0 - 0.5, 0}, {-COBRA_ARM_LEN * 0.7 - POLE_R, y0 + COBRA_ARM_RISE * 0.45, 0}}, {0.013}, 4, GALV, FIXED);
  const V3 end = path.back();
  cobraHead(out, end[0] + 0.07, end[1] + 0.01, 0, 1);
}

// street-lights.ts:126
inline void sfConcreteLight(MeshBuilder& out) {
  using namespace sfl;
  const double H = 8.9;
  { LatheOpts lo; lo.capTop = true; lathe(out, 0, 0, {{0.215, 0}, {0.2, 0.3}, {0.17, 0.5}, {0.074, H}}, 8, CONCRETE, FIXED, lo); }
  lathe(out, 0, 0, {{0.088, H - 0.5}, {0.088, H - 0.38}}, 8, GALV, FIXED);
  const std::vector<V3> path = armPath(-0.07, H - 0.42, 2.4, 0.5);
  tube(out, path, {0.045, 0.038, 0.033, 0.03, 0.028}, ARM_SIDES, GALV, FIXED);
  const V3 end = path.back();
  cobraHead(out, end[0] + 0.07, end[1] + 0.01, 0, 1);
}
// street-lights.ts:136
inline const V3 SF_CONCRETE_LIGHT = {-0.07 - 2.4 - 0.07 - sfl::HEAD_LEN * 0.5, 8.9 - 0.42 + 0.5 + 0.01 - sfl::HEAD_DROP - sfl::HEAD_T / 2 - 0.003, 0};

// street-lights.ts:140
inline void sfSteelLight(MeshBuilder& out) {
  using namespace sfl;
  const double H = 10.5;
  { LatheOpts lo; lo.phase = M_PI / 8; lo.hard = true;
    lathe(out, 0, 0, {{0.2, 0}, {0.2, 0.55}, {0.15, 0.6}, {0.14, 0.62}}, 8, {0.36, 0.38, 0.4}, FIXED, lo); }
  { LatheOpts lo; lo.phase = M_PI / 8; lo.hard = true; lo.capTop = true;
    lathe(out, 0, 0, {{0.135, 0.62}, {0.065, H}}, 8, STEEL, FIXED, lo); }
  const std::vector<V3> path = armPath(-0.06, H - 0.9, 3.0, 0.75);
  tube(out, path, {0.06, 0.052, 0.045, 0.04, 0.036}, ARM_SIDES, STEEL, FIXED);
  tube(out, {{-0.06, H - 1.7, 0}, {-1.9, H - 0.9 + 0.75 * 0.4, 0}}, {0.02}, 4, STEEL, FIXED);
  const V3 end = path.back();
  cobraHead(out, end[0] + 0.08, end[1] + 0.012, 0, 1.2);
}
// street-lights.ts:152
inline const V3 SF_STEEL_LIGHT = {-0.06 - 3.0 - 0.08 - sfl::HEAD_LEN * 1.2 * 0.5, 10.5 - 0.9 + 0.75 + 0.012 - (sfl::HEAD_DROP + sfl::HEAD_T / 2) * 1.2 - 0.004, 0};

// street-lights.ts:165-170
namespace sfl {
inline const Rgb DRAGON_PAINT = {0.09, 0.2, 0.14};
inline const Rgb GILT = {0.86, 0.66, 0.2};
inline const Rgb ROOF_RED = {0.62, 0.1, 0.08};
inline const Rgb AMBER = {1.0, 0.82, 0.5};
constexpr double DRAGON_POLE_H = 3.9, DRAGON_TURNS = 2.25, DRAGON_Y0 = 0.9, DRAGON_Y1 = 3.5, DRAGON_COIL_R = 0.17;
constexpr int DRAGON_PTS = 13;
}  // namespace sfl

// street-lights.ts:172
inline void dragonLamp(MeshBuilder& out) {
  using namespace sfl;
  const double PH = DRAGON_POLE_H;
  lathe(out, 0, 0, {{0.3, 0}, {0.3, 0.14}, {0.24, 0.22}, {0.2, 0.5}, {0.16, 0.7}, {0.13, 0.9}}, 8, DRAGON_PAINT, FIXED, [] { LatheOpts o; o.phase = M_PI / 8; return o; }());
  { LatheOpts lo; lo.capTop = true;
    lathe(out, 0, 0, {{0.13, 0.9}, {0.115, PH - 0.1}, {0.16, PH - 0.05}, {0.16, PH}}, 8, DRAGON_PAINT, FIXED, lo); }
  lathe(out, 0, 0, {{0.22, 0.5}, {0.22, 0.56}}, 8, GILT, FIXED);
  for (int d = 0; d < 2; d++) {
    std::vector<V3> pts; std::vector<double> rad;
    for (int k = 0; k < DRAGON_PTS; k++) {
      const double t = (double)k / (DRAGON_PTS - 1), a = d * M_PI + t * DRAGON_TURNS * M_PI * 2;
      const double r = DRAGON_COIL_R - 0.02 * t;
      pts.push_back({jsCos(a) * r, DRAGON_Y0 + t * (DRAGON_Y1 - DRAGON_Y0), jsSin(a) * r});
      rad.push_back(0.018 + 0.045 * jsSin(std::min(1.0, t * 1.3) * M_PI * 0.5) * (1 - 0.35 * t));
    }
    tube(out, pts, rad, 4, GILT, FIXED);
    const double hx = pts[DRAGON_PTS - 1][0], hy = pts[DRAGON_PTS - 1][1], hz = pts[DRAGON_PTS - 1][2];
    const double l = jsOr1(jsHypot({hx, hz})), ox = hx / l, oz = hz / l;
    tube(out, {{hx, hy, hz}, {hx + ox * 0.08, hy + 0.06, hz + oz * 0.08}, {hx + ox * 0.17, hy + 0.1, hz + oz * 0.17}}, {0.03, 0.028, 0.012}, 4, GILT, FIXED);
  }
  lathe(out, 0, 0, {{0.17, PH}, {0.15, PH + 0.1}}, 8, GILT, FIXED);
  const double P6 = M_PI / 6;
  { LatheOpts lo; lo.phase = P6; lo.hard = true;
    lathe(out, 0, 0, {{0.14, PH + 0.1}, {0.22, PH + 0.3}, {0.22, PH + 0.75}, {0.15, PH + 0.95}}, 6, AMBER, EMIT, lo); }
  { LatheOpts lo; lo.phase = P6;
    lathe(out, 0, 0, {{0.235, PH + 0.28}, {0.235, PH + 0.33}}, 6, GILT, FIXED, lo);
    lathe(out, 0, 0, {{0.235, PH + 0.72}, {0.235, PH + 0.77}}, 6, GILT, FIXED, lo); }
  const double T = PH + 0.95;
  { LatheOpts lo; lo.phase = P6; lo.hard = true;
    lathe(out, 0, 0, {{0.4, T + 0.02}, {0.37, T + 0.05}, {0.2, T + 0.16}, {0.2, T + 0.2}}, 6, ROOF_RED, FIXED, lo);
    lathe(out, 0, 0, {{0.3, T + 0.18}, {0.27, T + 0.22}, {0.11, T + 0.4}, {0.05, T + 0.5}}, 6, ROOF_RED, FIXED, lo); }
  tube(out, {{0, T + 0.48, 0}, {0, T + 0.62, 0}, {0, T + 0.78, 0}}, {0.03, 0.02, 0.008}, 5, GILT, FIXED);
}

// Model objects (the functions as placeModel's memo keys), LAMP_LIGHTS.set(...) carried
inline const Model cobraHeadArmM{"cobraHeadArm", [](MeshBuilder& o) { cobraHeadArm(o); }, false, {}};
inline const Model sfConcreteLightM{"sfConcreteLight", [](MeshBuilder& o) { sfConcreteLight(o); }, true, {ModelLight{SF_CONCRETE_LIGHT, std::nullopt, std::nullopt}}};
inline const Model sfSteelLightM{"sfSteelLight", [](MeshBuilder& o) { sfSteelLight(o); }, true, {ModelLight{SF_STEEL_LIGHT, std::nullopt, std::nullopt}}};
inline const Model dragonLampM{"dragonLamp", [](MeshBuilder& o) { dragonLamp(o); }, true, {ModelLight{{0, sfl::DRAGON_POLE_H + 0.5, 0}, 6.0, std::nullopt}}};

// ============================== signal-models.ts ==============================
// signal-models.ts:25-61 tunables
constexpr double LENS_DY = 0.29, LENS_R = 0.1, LENS_Z = 0.121;
constexpr double VISOR_DEPTH = 0.2, VISOR_WRAP = 0.75;
constexpr double SF_MAST_MIN_HALF = 5.5;
inline const Rgb SF_POLE = {0.3, 0.31, 0.32};
inline const Rgb SF_HEAD = {0.07, 0.075, 0.08};
inline const Rgb SF_BACKPLATE = {0.05, 0.05, 0.055};
inline const std::optional<Rgb> SF_BORDER = Rgb{0.85, 0.72, 0.18};
constexpr double SF_POST_HEIGHT = 3.7, SF_POST_HEAD_Y = 3.15, SF_MAST_POLE_HEAD_Y = 3.3;
constexpr double US_PED_Y = 2.55, US_PED_HALF = 0.2;
inline const Rgb PARIS_POST = {0.15, 0.17, 0.16};
inline const Rgb PARIS_HEAD = {0.06, 0.065, 0.07};
constexpr double PARIS_HEAD_Y = 2.6, PARIS_HEAD_SCALE = 0.8;
inline const V3 PARIS_REPEATER = {0.14, 1.55, 0.05};
constexpr double PARIS_REPEATER_SCALE = 0.35;
constexpr double FR_PED_Y = 2.0, FR_PED_DY = 0.13, FR_PED_R = 0.085;

// signal-models.ts:~87 — A lamp set, in the model's frame (kind 'traffic' | 'ped'; look "us" | "fr" | "" for undefined)
struct Lamp { std::string kind; std::string look; double scale = 1, facing = 0; std::vector<V3> at; };

namespace sgm {
// box / disc over any quad sink (a MeshBuilder, or a Turned): the same arithmetic as landmarks/models.hpp box / disc
template <class Q> inline void qbox(Q& out, double cx, double cy, double cz, double hx, double hy, double hz, const Rgb& colour, double tag) {
  struct F { double c[4][3]; V3 n; };
  static const F faces[6] = {
    {{{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}}, {0, 0, 1}},
    {{{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}}, {0, 0, -1}},
    {{{1, -1, 1}, {1, -1, -1}, {1, 1, -1}, {1, 1, 1}}, {1, 0, 0}},
    {{{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}}, {-1, 0, 0}},
    {{{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}}, {0, 1, 0}},
    {{{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}}, {0, -1, 0}},
  };
  for (const F& f : faces) {
    std::array<V3, 4> p;
    for (int i = 0; i < 4; i++) p[i] = {cx + f.c[i][0] * hx, cy + f.c[i][1] * hy, cz + f.c[i][2] * hz};
    out.quad(p, f.n, UVQ, colour, tag);
  }
}
template <class Q> inline void qdisc(Q& out, double cx, double cy, double cz, double r, const Rgb& colour, double tag, int n) {
  for (int i = 0; i < n; i += 2) {
    auto p = [&](int k) -> V3 { const double a = ((double)k / n) * M_PI * 2; return {cx + jsCos(a) * r, cy + jsSin(a) * r, cz}; };
    out.quad({{{cx, cy, cz}, p(i + 2), p(i + 1), p(i)}}, {0, 0, 1}, UVQ, colour, tag);
  }
}
// signal-models.ts:77 — `turned`: a builder that turns everything by `a` about y and moves it to (x, y, z)
struct Turned {
  MeshBuilder& out; double x, y, z, a, c, s;
  Turned(MeshBuilder& o, double x_, double y_, double z_, double a_) : out(o), x(x_), y(y_), z(z_), a(a_), c(jsCos(a_)), s(jsSin(a_)) {}
  V3 T(const V3& p) const { return {x + p[0] * c + p[2] * s, y + p[1], z - p[0] * s + p[2] * c}; }
  void quad(const std::array<V3, 4>& p, const V3& n, const std::array<V2, 4>& uv, const V3& tint, double kind) {
    out.quad({{T(p[0]), T(p[1]), T(p[2]), T(p[3])}}, {n[0] * c + n[2] * s, n[1], -n[0] * s + n[2] * c}, uv, tint, kind);
  }
};
// signal-models.ts:87 — the same turn for one point
inline V3 turn(double x, double z, double a, const V3& p) {
  return {x + p[0] * jsCos(a) + p[2] * jsSin(a), p[1], z - p[0] * jsSin(a) + p[2] * jsCos(a)};
}
inline const double ACROSS = -M_PI / 2;

// signal-models.ts:128 — A visor over a round lens facing +z
template <class Q> inline void visor(Q& out, double x, double y, double z, double r, double depth, const Rgb& c) {
  const double t = 0.008;
  qbox(out, x, y + r, z + depth / 2, r, t, depth / 2, c, FIXED);
  const double h = r * VISOR_WRAP;
  for (double sx : {-1.0, 1.0}) qbox(out, x + sx * r, y + r - h / 2, z + depth / 2 * 0.8, t, h / 2, depth / 2 * 0.8, c, FIXED);
}
// signal-models.ts:100 — A three-lens vehicle head facing +z
template <class Q> inline void vehicleHead(Q& out, double x, double y, double z, const Rgb& housing, double s = 1,
                                           const std::optional<Rgb>& backplate = std::nullopt, const std::optional<Rgb>& border = std::nullopt) {
  qbox(out, x, y, z, 0.15 * s, 0.46 * s, 0.12 * s, housing, FIXED);
  if (backplate) {
    qbox(out, x, y, z - 0.13 * s, 0.27 * s, 0.57 * s, 0.008, *backplate, FIXED);
    if (border) {
      for (double sy : {-1.0, 1.0}) qbox(out, x, y + sy * 0.55 * s, z - 0.12 * s, 0.27 * s, 0.022 * s, 0.004, *border, FIXED);
      for (double sx : {-1.0, 1.0}) qbox(out, x + sx * 0.25 * s, y, z - 0.12 * s, 0.022 * s, 0.57 * s, 0.004, *border, FIXED);
    }
  }
  static const Rgb dark[3] = {{0.2, 0.04, 0.035}, {0.22, 0.15, 0.035}, {0.035, 0.17, 0.07}};
  const double dys[3] = {LENS_DY, 0, -LENS_DY};
  for (int i = 0; i < 3; i++) {
    const double ly = y + dys[i] * s;
    qdisc(out, x, ly, z + LENS_Z * s, LENS_R * s, dark[i], FIXED, 12);
    visor(out, x, ly, z + LENS_Z * s, LENS_R * 1.15 * s, VISOR_DEPTH * s, housing);
  }
}
// signal-models.ts:136
inline Lamp vehicleLamps(double x, double y, double z, double s) {
  Lamp l; l.kind = "traffic"; l.scale = s; l.facing = 0;
  for (double dy : {LENS_DY, 0.0, -LENS_DY}) l.at.push_back({x, y + dy * s, z + LENS_Z * s + 0.006});
  return l;
}
// signal-models.ts:144 — The US pedestrian signal: a 16-inch box facing +z
template <class Q> inline void usPedHead(Q& out, const Rgb& housing) {
  const double h = US_PED_HALF;
  qbox(out, 0, 0, 0, h * 1.05, h, 0.09, housing, FIXED);
  const Rgb cell = {0.03, 0.03, 0.03};
  for (double sx : {-1.0, 1.0}) qbox(out, sx * h * 0.5, 0, 0.091, h * 0.45, h * 0.8, 0.002, cell, FIXED);
  qbox(out, 0, h + 0.005, 0.15, h * 1.05, 0.006, 0.06, housing, FIXED);
  for (double sx : {-1.0, 1.0}) qbox(out, sx * h * 1.05, h * 0.4, 0.15, 0.006, h * 0.6, 0.06, housing, FIXED);
}
// signal-models.ts:155
inline Lamp usPedLamps(double x, double y, double z) {
  const double h = US_PED_HALF;
  const V3 cells[3] = {{-h * 0.5, 0, 0.098}, {-h * 0.5, 0, 0.098}, {h * 0.5, 0, 0.098}};
  Lamp l; l.kind = "ped"; l.look = "us"; l.scale = 1; l.facing = ACROSS;
  for (const V3& c : cells) { const V3 q = turn(x, z, ACROSS, c); l.at.push_back({q[0], y, q[2]}); }
  return l;
}
// signal-models.ts:162 — The French R12
template <class Q> inline void frPedHead(Q& out, const Rgb& housing) {
  qbox(out, 0, 0, 0, 0.12, 0.27, 0.07, housing, FIXED);
  for (double dy : {FR_PED_DY, -FR_PED_DY}) {
    qdisc(out, 0, dy, 0.071, FR_PED_R, {0.03, 0.03, 0.03}, FIXED, 12);
    visor(out, 0, dy, 0.071, FR_PED_R * 1.15, 0.1, housing);
  }
}
// signal-models.ts:170
inline Lamp frPedLamps(double x, double z) {
  Lamp l; l.kind = "ped"; l.look = "fr"; l.scale = 1; l.facing = ACROSS;
  for (double dy : {FR_PED_DY, -FR_PED_DY}) { const V3 q = turn(x, z, ACROSS, {0, 0, 0.077}); l.at.push_back({q[0], FR_PED_Y + dy, q[2]}); }
  return l;
}
// signal-models.ts:~145 mastHeads
inline std::vector<double> mastHeads(double arm) { return arm > 5 ? std::vector<double>{arm * 0.55, arm * 0.95} : std::vector<double>{arm * 0.9}; }
}  // namespace sgm

// signal-models.ts:187 — SF corner post
inline void sfPost(MeshBuilder& out) {
  using namespace sgm;
  prism(out, 0, 0, 0, 0.2, 0.16, 8, SF_POLE);
  prism(out, 0, 0, 0.2, SF_POST_HEIGHT, 0.075, 8, SF_POLE, FIXED, 0.065);
  box(out, 0, SF_POST_HEAD_Y, 0.1, 0.03, 0.05, 0.06, SF_POLE, FIXED);
  vehicleHead(out, 0, SF_POST_HEAD_Y, 0.2, SF_HEAD, 1);
  Turned t(out, -0.18, US_PED_Y, 0, ACROSS);
  usPedHead(t, SF_HEAD);
}
// signal-models.ts:197 — SF mast arm (the closure body)
inline void sfMastBuild(MeshBuilder& out, double reach) {
  using namespace sgm;
  prism(out, 0, 0, 0, 0.25, 0.22, 8, SF_POLE);
  prism(out, 0, 0, 0.25, 6.2, 0.13, 8, SF_POLE, FIXED, 0.1);
  const double arm = jsMax(2, reach);
  box(out, -arm / 2, 5.9, 0, arm / 2, 0.07, 0.07, SF_POLE, FIXED);
  box(out, -0.7, 5.5, 0, 0.7, 0.03, 0.03, SF_POLE, FIXED);
  for (double hx : mastHeads(arm)) {
    box(out, -hx, 5.72, 0, 0.02, 0.12, 0.02, SF_POLE, FIXED);
    vehicleHead(out, -hx, 5.12, 0.02, SF_HEAD, 1, SF_BACKPLATE, SF_BORDER);
  }
  box(out, 0, SF_MAST_POLE_HEAD_Y, 0.12, 0.03, 0.05, 0.06, SF_POLE, FIXED);
  vehicleHead(out, 0, SF_MAST_POLE_HEAD_Y, 0.25, SF_HEAD, 1);
  Turned t(out, -0.24, US_PED_Y, 0, ACROSS);
  usPedHead(t, SF_HEAD);
}
// signal-models.ts:195 — sfMast(reach) returns a model (TS: a fresh closure each call; here ONE stable Model per reach)
inline const Model& sfMast(double reach) {
  return memoModel("sfMast|" + jsNumberToString(reach), [&] { return Model{"sfMast", [reach](MeshBuilder& o) { sfMastBuild(o, reach); }, false, {}}; });
}
// signal-models.ts:219 — Paris
inline void parisSignal(MeshBuilder& out) {
  using namespace sgm;
  prism(out, 0, 0, 0, 0.12, 0.13, 8, PARIS_POST);
  prism(out, 0, 0, 0.12, 3.1, 0.055, 8, PARIS_POST, FIXED, 0.05);
  box(out, 0, 3.12, 0, 0.07, 0.02, 0.07, PARIS_POST, FIXED);
  vehicleHead(out, 0, PARIS_HEAD_Y, 0.1, PARIS_HEAD, PARIS_HEAD_SCALE);
  const double rx = PARIS_REPEATER[0], ry = PARIS_REPEATER[1], rz = PARIS_REPEATER[2];
  vehicleHead(out, rx, ry, rz, PARIS_HEAD, PARIS_REPEATER_SCALE);
  box(out, -0.07, FR_PED_Y, 0, 0.02, 0.04, 0.03, PARIS_POST, FIXED);
  Turned t(out, -0.16, FR_PED_Y, 0, ACROSS);
  frPedHead(t, PARIS_HEAD);
}
inline const Model sfPostM{"sfPost", [](MeshBuilder& o) { sfPost(o); }, false, {}};
inline const Model parisSignalM{"parisSignal", [](MeshBuilder& o) { parisSignal(o); }, false, {}};

// signal-models.ts:236 — The signal model for a region's style on an arm, and where its lamps are. null: nullopt.
struct SignalFor { const Model* model; std::vector<Lamp> lamps; };
inline std::optional<SignalFor> signalFor(const std::optional<std::string>& style, double half, double reach) {
  using namespace sgm;
  if (style && *style == "mastArm") {
    if (half < SF_MAST_MIN_HALF) return SignalFor{&sfPostM, {vehicleLamps(0, SF_POST_HEAD_Y, 0.2, 1), usPedLamps(-0.18, US_PED_Y, 0)}};
    const double arm = jsMax(2, reach);
    SignalFor r{&sfMast(reach), {}};
    for (double hx : mastHeads(arm)) r.lamps.push_back(vehicleLamps(-hx, 5.12, 0.02, 1));
    r.lamps.push_back(vehicleLamps(0, SF_MAST_POLE_HEAD_Y, 0.25, 1));
    r.lamps.push_back(usPedLamps(-0.24, US_PED_Y, 0));
    return r;
  }
  if (style && *style == "paris") {
    const double rx = PARIS_REPEATER[0], ry = PARIS_REPEATER[1], rz = PARIS_REPEATER[2];
    return SignalFor{&parisSignalM, {vehicleLamps(0, PARIS_HEAD_Y, 0.1, PARIS_HEAD_SCALE), vehicleLamps(rx, ry, rz, PARIS_REPEATER_SCALE), frPedLamps(-0.16, 0)}};
  }
  return std::nullopt;
}

// lamps.ts:42 — signalLamps: the lenses of each region's signal model, in the model's frame (ped: "us" | "fr" | "" for undefined)
struct SignalLamp { double scale = 1; std::vector<V3> at; double facing = 0; std::string ped; };
inline std::vector<SignalLamp> signalLamps(const std::optional<std::string>& style, double half, double reach) {
  const auto own = signalFor(style, half, reach);
  std::vector<SignalLamp> out;
  if (own) {
    for (const Lamp& l : own->lamps) out.push_back({l.scale, l.at, l.facing, l.kind == "ped" ? l.look : std::string()});
    return out;
  }
  out.push_back({0.95, {{0, 3.66, 0.156}, {0, 3.35, 0.156}, {0, 3.04, 0.156}}, 0, ""});
  return out;
}

}  // namespace geo
