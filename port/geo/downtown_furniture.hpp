// downtown_furniture.hpp — src/render/sf/street-lights.ts (SF's street lights) and src/render/signal-models.ts (+ signalLamps of render/lamps.ts), complete.
// Line-by-line ports, tagged `// file.ts:N`. Builders are `void f(MeshBuilder&)`; the ones city.ts hands to placeModel bare are `inline const Model <name>M`
// (LAMP_LIGHTS carried); downtownMast(reach) is a memoised Model; signalFor returns the stable Model of the chosen post/mast/paris model.
// Golden: golden/us-furniture.ts, test tests/us_furniture_test.cpp.
#pragma once
#include "tune.hpp"
#include <optional>
#include <string>
#include <vector>
#include "signal_heads.hpp"
#include "models.hpp"
#include "js_trig.hpp"

namespace geo {

// ============================== sf/street-lights.ts ==============================
namespace sfl {
// street-lights.ts:17-27 tunables
TUNE(double, HEAD_LEN, 0.72); TUNE(double, HEAD_W, 0.32); TUNE(double, HEAD_T, 0.12);
inline const Rgb HEAD_GREY = {0.46, 0.48, 0.5};
inline const Rgb HEAD_TOP = {0.56, 0.58, 0.6};
inline const Rgb LENS = {0.98, 0.9, 0.76};
inline const Rgb GALV = {0.52, 0.54, 0.56};
inline const Rgb CONCRETE = {0.66, 0.66, 0.64};
inline const Rgb STEEL = {0.54, 0.56, 0.58};
TUNE(int, ARM_SIDES, 5);
TUNE(double, HEAD_DROP, 0.04);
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
TUNE(double, POLE_R, 0.125);
TUNE(double, COBRA_ARM_Y, 8.3); TUNE(double, COBRA_ARM_LEN, 2.2); TUNE(double, COBRA_ARM_RISE, 0.34);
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
inline void downtownConcreteLight(MeshBuilder& out) {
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
inline const V3 DOWNTOWN_CONCRETE_LIGHT = {-0.07 - 2.4 - 0.07 - sfl::HEAD_LEN * 0.5, 8.9 - 0.42 + 0.5 + 0.01 - sfl::HEAD_DROP - sfl::HEAD_T / 2 - 0.003, 0};

// street-lights.ts:140
inline void downtownSteelLight(MeshBuilder& out) {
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
inline const V3 DOWNTOWN_STEEL_LIGHT = {-0.06 - 3.0 - 0.08 - sfl::HEAD_LEN * 1.2 * 0.5, 10.5 - 0.9 + 0.75 + 0.012 - (sfl::HEAD_DROP + sfl::HEAD_T / 2) * 1.2 - 0.004, 0};

// street-lights.ts:165-170
namespace sfl {
inline const Rgb DRAGON_PAINT = {0.09, 0.2, 0.14};
inline const Rgb GILT = {0.86, 0.66, 0.2};
inline const Rgb ROOF_RED = {0.62, 0.1, 0.08};
inline const Rgb AMBER = {1.0, 0.82, 0.5};
TUNE(double, DRAGON_POLE_H, 3.9); TUNE(double, DRAGON_TURNS, 2.25); TUNE(double, DRAGON_Y0, 0.9); TUNE(double, DRAGON_Y1, 3.5); TUNE(double, DRAGON_COIL_R, 0.17);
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
inline const Model downtownConcreteLightM{"downtownConcreteLight", [](MeshBuilder& o) { downtownConcreteLight(o); }, true, {ModelLight{DOWNTOWN_CONCRETE_LIGHT, std::nullopt, std::nullopt}}};
inline const Model downtownSteelLightM{"downtownSteelLight", [](MeshBuilder& o) { downtownSteelLight(o); }, true, {ModelLight{DOWNTOWN_STEEL_LIGHT, std::nullopt, std::nullopt}}};
inline const Model dragonLampM{"dragonLamp", [](MeshBuilder& o) { dragonLamp(o); }, true, {ModelLight{{0, sfl::DRAGON_POLE_H + 0.5, 0}, 6.0, std::nullopt}}};

// ============================== signal-models.ts ==============================
// signal-models.ts:25-61 tunables
TUNE(double, LENS_DY, 0.29); TUNE(double, LENS_R, 0.1); TUNE(double, LENS_Z, 0.121);
TUNE(double, VISOR_DEPTH, 0.2); TUNE(double, VISOR_WRAP, 0.75);
TUNE(double, DOWNTOWN_MAST_MIN_HALF, 5.5);
inline const Rgb DOWNTOWN_POLE = {0.3, 0.31, 0.32};
inline const Rgb DOWNTOWN_HEAD = {0.07, 0.075, 0.08};
inline const Rgb DOWNTOWN_BACKPLATE = {0.05, 0.05, 0.055};
inline const std::optional<Rgb> DOWNTOWN_BORDER = Rgb{0.85, 0.72, 0.18};
TUNE(double, DOWNTOWN_POST_HEIGHT, 3.7); TUNE(double, DOWNTOWN_POST_HEAD_Y, 3.15); TUNE(double, DOWNTOWN_MAST_POLE_HEAD_Y, 3.3);
TUNE(double, US_PED_Y, 2.55); TUNE(double, US_PED_HALF, 0.2);
inline const Rgb BOULEVARD_POST = {0.15, 0.17, 0.16};
inline const Rgb BOULEVARD_HEAD = {0.06, 0.065, 0.07};
TUNE(double, BOULEVARD_HEAD_Y, 2.6); TUNE(double, BOULEVARD_HEAD_SCALE, 0.8);
inline const V3 BOULEVARD_REPEATER = {0.14, 1.55, 0.05};
TUNE(double, BOULEVARD_REPEATER_SCALE, 0.35);
TUNE(double, FR_PED_Y, 2.0); TUNE(double, FR_PED_DY, 0.13); TUNE(double, FR_PED_R, 0.085);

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
inline void downtownPost(MeshBuilder& out) {
  using namespace sgm;
  prism(out, 0, 0, 0, 0.2, 0.16, 8, DOWNTOWN_POLE);
  prism(out, 0, 0, 0.2, DOWNTOWN_POST_HEIGHT, 0.075, 8, DOWNTOWN_POLE, FIXED, 0.065);
  box(out, 0, DOWNTOWN_POST_HEAD_Y, 0.1, 0.03, 0.05, 0.06, DOWNTOWN_POLE, FIXED);
  vehicleHead(out, 0, DOWNTOWN_POST_HEAD_Y, 0.2, DOWNTOWN_HEAD, 1);
  Turned t(out, -0.18, US_PED_Y, 0, ACROSS);
  usPedHead(t, DOWNTOWN_HEAD);
}
// signal-models.ts:197 — SF mast arm (the closure body)
inline void downtownMastBuild(MeshBuilder& out, double reach) {
  using namespace sgm;
  prism(out, 0, 0, 0, 0.25, 0.22, 8, DOWNTOWN_POLE);
  prism(out, 0, 0, 0.25, 6.2, 0.13, 8, DOWNTOWN_POLE, FIXED, 0.1);
  const double arm = jsMax(2, reach);
  box(out, -arm / 2, 5.9, 0, arm / 2, 0.07, 0.07, DOWNTOWN_POLE, FIXED);
  box(out, -0.7, 5.5, 0, 0.7, 0.03, 0.03, DOWNTOWN_POLE, FIXED);
  for (double hx : mastHeads(arm)) {
    box(out, -hx, 5.72, 0, 0.02, 0.12, 0.02, DOWNTOWN_POLE, FIXED);
    vehicleHead(out, -hx, 5.12, 0.02, DOWNTOWN_HEAD, 1, DOWNTOWN_BACKPLATE, DOWNTOWN_BORDER);
  }
  box(out, 0, DOWNTOWN_MAST_POLE_HEAD_Y, 0.12, 0.03, 0.05, 0.06, DOWNTOWN_POLE, FIXED);
  vehicleHead(out, 0, DOWNTOWN_MAST_POLE_HEAD_Y, 0.25, DOWNTOWN_HEAD, 1);
  Turned t(out, -0.24, US_PED_Y, 0, ACROSS);
  usPedHead(t, DOWNTOWN_HEAD);
}
// signal-models.ts:195 — downtownMast(reach) returns a model (TS: a fresh closure each call; here ONE stable Model per reach)
inline const Model& downtownMast(double reach) {
  return memoModel("downtownMast|" + jsNumberToString(reach), [&] { return Model{"downtownMast", [reach](MeshBuilder& o) { downtownMastBuild(o, reach); }, false, {}}; });
}
// signal-models.ts:219 — Paris
inline void boulevardSignal(MeshBuilder& out) {
  using namespace sgm;
  prism(out, 0, 0, 0, 0.12, 0.13, 8, BOULEVARD_POST);
  prism(out, 0, 0, 0.12, 3.1, 0.055, 8, BOULEVARD_POST, FIXED, 0.05);
  box(out, 0, 3.12, 0, 0.07, 0.02, 0.07, BOULEVARD_POST, FIXED);
  vehicleHead(out, 0, BOULEVARD_HEAD_Y, 0.1, BOULEVARD_HEAD, BOULEVARD_HEAD_SCALE);
  const double rx = BOULEVARD_REPEATER[0], ry = BOULEVARD_REPEATER[1], rz = BOULEVARD_REPEATER[2];
  vehicleHead(out, rx, ry, rz, BOULEVARD_HEAD, BOULEVARD_REPEATER_SCALE);
  box(out, -0.07, FR_PED_Y, 0, 0.02, 0.04, 0.03, BOULEVARD_POST, FIXED);
  Turned t(out, -0.16, FR_PED_Y, 0, ACROSS);
  frPedHead(t, BOULEVARD_HEAD);
}
inline const Model downtownPostM{"downtownPost", [](MeshBuilder& o) { downtownPost(o); }, false, {}};
inline const Model boulevardSignalM{"boulevardSignal", [](MeshBuilder& o) { boulevardSignal(o); }, false, {}};

// ---- PORT-ONLY: the well modelled ones (signal_heads.hpp)
namespace sgf {
using sgm::Turned; using sgm::ACROSS; using sgm::mastHeads;
inline Lamp lampsOf(double x, double y, double z, const HeadSize& h) { Lamp l; l.kind = "traffic"; l.scale = h.lens / QUAD_R; for (int i = 0; i < 3; i++) l.at.push_back({x, y + (1 - i) * h.dy, z + h.hz + 0.003 + h.lens * DOME + LAMP_OUT}); return l; }
/** the fine models look at the driver from his right: the road, the arm and the pedestrian head are towards +x. They are drawn the other way about and mirrored here */
inline void mirrorX(MeshBuilder& o) { for (size_t i = 0; i < o.positions.size(); i += 3) { o.positions[i] = -o.positions[i]; o.normals[i] = -o.normals[i]; } for (size_t i = 0; i + 2 < o.indices.size(); i += 3) std::swap(o.indices[i + 1], o.indices[i + 2]); }
inline void mirrorX(std::vector<Lamp>& l) { for (Lamp& q : l) { q.facing = -q.facing; for (V3& p : q.at) p[0] = -p[0]; } }
inline double armY(double arm, double x) { return ARM_Y + ARM_RISE * (1 - std::pow(1 - std::min(1.0, x / arm), 2.2)); }
inline const double US_HEAD_Z = 0.23, US_ARM_Z = 0.2, US_PED_X = -0.36, FR_HEAD_Z = 0.17, FR_EYE_Z = 0.125, FR_PED_X = -0.2;
template <class Q> inline void qboxDark(Q& o, double x, double y, double z, double hx, double hy) { face(o, V3{x - hx, y - hy, z}, V3{x + hx, y - hy, z}, V3{x + hx, y + hy, z}, V3{x - hx, y + hy, z}, V3{0, 0, 1}, INSIDE); }
template <class Q> inline void usWalk(Q& o) {   // the 16-inch countdown head, facing +z
  const double h = DOWNTOWN_PED; block(o, 0, -h, h, 0, h, 0.085, 0.03, BLACK); for (int s = -1; s <= 1; s += 2) qboxDark(o, s * h * 0.47, 0, 0.0865, h * 0.44, h * 0.82);
  auto lid = [&](const V3& a, const V3& b, double da, double db, const V3& n) { const V3 c{b[0], b[1], b[2] + db}, d{a[0], a[1], a[2] + da}; face(o, a, b, c, d, n, BLACK); face(o, a, b, c, d, V3{-n[0], -n[1], -n[2]}, INSIDE); };
  const double e = h * 0.95, z = 0.08; lid({-e, e, z}, {e, e, z}, 0.17, 0.17, {0, 1, 0}); lid({-e, e, z}, {-e, -e * 0.7, z}, 0.17, 0.05, {-1, 0, 0}); lid({e, e, z}, {e, -e * 0.7, z}, 0.17, 0.05, {1, 0, 0});
}
inline void pole(MeshBuilder& o, double r, double r1, double top, const Rgb& c, double foot) {
  LatheOpts lo; lathe(o, 0, 0, {{r * 2.3, 0}, {r * 2.3, foot * 0.35}, {r * 1.75, foot * 0.5}, {r * 1.45, foot}, {r, foot + 0.05}, {(r + r1) / 2, top * 0.6}, {r1, top}, {r1 * 1.25, top + 0.012}, {r1 * 1.1, top + 0.045}, {0.004, top + 0.085}}, POLE_SIDES, c, FIXED, lo);
}
inline void rod(MeshBuilder& o, const V3& a, const V3& b, double r, const Rgb& c) { tube(o, {a, b}, {r, r}, 6, c, FIXED); }
inline void usSide(MeshBuilder& o, double poleR, const Rgb& housing) {   // what hangs on either SF pole: the side head, the pedestrian head, the button
  const double y = DOWNTOWN_HEAD_POST_Y, d = US12.dy * 1.5; head(o, 0, y, US_HEAD_Z, US12, housing, false);
  for (double s : {-1.0, 1.0}) { rod(o, {0, y + s * (d + 0.045), 0}, {0, y + s * (d + 0.045), US_HEAD_Z}, 0.022, STEEL); rod(o, {0, y + s * (d + 0.05), US_HEAD_Z}, {0, y + s * (d - 0.02), US_HEAD_Z}, 0.03, STEEL); block(o, 0, y + s * (d + 0.045) - 0.03, y + s * (d + 0.045) + 0.03, 0, poleR + 0.018, poleR + 0.018, poleR * 0.5, STEEL_DARK); }
  Turned t(o, US_PED_X, DOWNTOWN_PED_AT, 0, ACROSS); usWalk(t); for (double s : {-1.0, 1.0}) rod(o, {0, DOWNTOWN_PED_AT + s * 0.15, 0}, {US_PED_X + 0.05, DOWNTOWN_PED_AT + s * 0.15, 0}, 0.018, STEEL);
  Turned b(o, -poleR, DOWNTOWN_BUTTON_Y, 0, ACROSS); block(b, 0, -0.07, 0.07, 0.02, 0.05, 0.03, 0.012, YELLOW); lens(b, 0, -0.01, 0.052, 0.028, STEEL); block(b, 0, 0.1, 0.33, 0.012, 0.075, 0.004, 0.002, PLATE); block(b, 0, 0.21, 0.3, 0.0175, 0.035, 0.002, 0.001, BLACK);
}
inline void usPost(MeshBuilder& o, const Rgb& housing) { pole(o, 0.055, 0.05, POST_TOP, STEEL, 0.3); usSide(o, 0.055, housing); }
inline void usMast(MeshBuilder& o, double arm, const Rgb& housing) {
  pole(o, 0.125, 0.095, MAST_TOP, STEEL, 0.35); std::vector<V3> path{{0, ARM_FOOT, 0}, {-0.12, ARM_FOOT + 0.34, 0}}; std::vector<double> r{0.085, 0.082}; for (int i = 1; i <= 6; i++) { const double x = arm * i / 6; path.push_back({-x, armY(arm, x), 0}); r.push_back(0.078 - 0.04 * i / 6); } tube(o, path, r, 8, STEEL, FIXED);
  block(o, 0, ARM_FOOT - 0.14, ARM_FOOT + 0.18, 0, 0.14, 0.14, 0.05, STEEL_DARK);
  for (double x : mastHeads(arm)) { const double y = armY(arm, x) - 0.02; head(o, -x, y, US_ARM_Z, US12, housing, true); block(o, -x, y - 0.1, y + 0.1, 0.03, 0.05, 0.085, 0.015, STEEL_DARK); rod(o, {-x, y - 0.42, 0.09}, {-x, y + 0.42, 0.09}, 0.02, STEEL); }
  usSide(o, 0.12, housing);
}
inline void usArm(MeshBuilder& o, double arm) { std::vector<V3> path{{0, ARM_FOOT, 0}, {-0.12, ARM_FOOT + 0.34, 0}}; std::vector<double> r{0.085, 0.082}; for (int i = 1; i <= 6; i++) { const double x = arm * i / 6; path.push_back({-x, armY(arm, x), 0}); r.push_back(0.078 - 0.04 * i / 6); } tube(o, path, r, 8, STEEL, FIXED); }
/** the same as marks (furniture_signals.hpp), when somebody collects: the post or the mast, the heads along its arm; the arm itself stays in the street's mesh. arm 0: a post */
inline bool marks(MeshBuilder& o, double arm, const Rgb& housing, bool left = false) { const fine::Tint t = housing[0] > 0.3 ? fine::Tint{0.86, 0.60, 0.06} : fine::Tint{0.10, 0.105, 0.11}; if (!fine::mark(o, arm > 0 ? (left ? fine::SIGNAL_US_MAST_L : fine::SIGNAL_US_MAST) : left ? fine::SIGNAL_US_L : fine::SIGNAL_US, 0, 0, 0, 0, t, t)) return false; if (arm > 0) { for (double x : mastHeads(arm)) fine::mark(o, fine::SIGNAL_HEAD, left ? -x : x, armY(arm, x) - 0.02, 0, 0, t, t); usArm(o, arm); if (!left) mirrorX(o); } return true; }
inline void boulevardLight(MeshBuilder& o) {
  pole(o, 0.045, 0.042, FR_TOP, FR_POLE, 0.42); head(o, 0, FR_HEAD, FR_HEAD_Z, FR200, FR_HOUSING, false); head(o, 0, FR_EYE, FR_EYE_Z, FR_SMALL, FR_HOUSING, false);
  for (double s : {-1.0, 1.0}) { const double y = FR_HEAD + s * (FR200.dy * 1.5 + 0.02); block(o, 0, y - 0.02, y + 0.02, 0.07, 0.035, 0.11, 0.012, FR_POLE); const double q = FR_EYE + s * (FR_SMALL.dy * 1.5 + 0.008); block(o, 0, q - 0.01, q + 0.01, 0.06, 0.02, 0.085, 0.006, FR_POLE); }
  Turned t(o, FR_PED_X, FR_PED, 0, ACROSS); for (int i = 0; i < 2; i++) { const double y = i ? -FR_PED_D : FR_PED_D; block(t, 0, y - FR_PED_D + GAP, y + FR_PED_D - GAP, 0, 0.128, 0.075, 0.03, FR_HOUSING); lens(t, 0, y, 0.077, FR_PED_LENS, i ? Rgb{0.018, 0.05, 0.03} : Rgb{0.06, 0.02, 0.018}); hood(t, 0, y, 0.075, FR_PED_LENS * 1.1, 0.13, FR_HOUSING); }
  for (double s : {-1.0, 1.0}) { const double y = FR_PED + s * 0.17; block(o, -0.075, y - 0.018, y + 0.018, 0, 0.09, 0.03, 0.01, FR_POLE); }
  Turned b(o, -0.045, 1.12, 0, ACROSS); block(b, 0, -0.1, 0.1, 0.025, 0.045, 0.03, 0.014, FR_HOUSING); lens(b, 0, 0.035, 0.056, 0.02, YELLOW);   // the blind's sounder
}
/** a junction's arms share `walk`, so its lights share a colour */
inline bool yellowAt(double half, double reach) { return ((int)std::lround((reach - half * 1.1) * 20)) % 3 == 0; }
}  // namespace sgf
inline const Model finePostLeftM{"finePostLeft", [](MeshBuilder& o) { if (!sgf::marks(o, 0, sgf::BLACK, true)) sgf::usPost(o, sgf::BLACK); }, false, {}},   // where one keeps left
  finePostYellowLeftM{"finePostYellowLeft", [](MeshBuilder& o) { if (!sgf::marks(o, 0, sgf::YELLOW, true)) sgf::usPost(o, sgf::YELLOW); }, false, {}},
  fineBoulevardLeftM{"fineParisLeft", [](MeshBuilder& o) { if (!fine::mark(o, fine::SIGNAL_SLIM_L)) sgf::boulevardLight(o); }, false, {}};
inline const Model finePostM{"finePost", [](MeshBuilder& o) { if (sgf::marks(o, 0, sgf::BLACK)) return; sgf::usPost(o, sgf::BLACK); sgf::mirrorX(o); }, false, {}}, finePostYellowM{"finePostYellow", [](MeshBuilder& o) { if (sgf::marks(o, 0, sgf::YELLOW)) return; sgf::usPost(o, sgf::YELLOW); sgf::mirrorX(o); }, false, {}}, fineBoulevardM{"fineParis", [](MeshBuilder& o) { if (fine::mark(o, fine::SIGNAL_SLIM)) return; sgf::boulevardLight(o); sgf::mirrorX(o); }, false, {}};

// signal-models.ts:236 — The signal model for a region's style on an arm, and where its lamps are. null: nullopt.
struct SignalFor { const Model* model; std::vector<Lamp> lamps; };
inline std::optional<SignalFor> signalFor(const std::optional<std::string>& style, double half, double reach, double side = 1) {   // side: traffic/side.hpp; -1 the models as they are drawn, not mirrored
  using namespace sgm; const bool L = side < 0;
  if (fineSignals && style && *style == "mastArm") {
    using namespace sgf; const bool yellow = yellowAt(half, reach), mast = half >= DOWNTOWN_MAST_MIN_HALF; const double arm = std::round(jsMax(2.5, reach) * 4) / 4; SignalFor r{L ? (yellow ? &finePostYellowLeftM : &finePostLeftM) : yellow ? &finePostYellowM : &finePostM, {}};   // (arms by the quarter metre: a few models, not one per street)
    if (mast) { r.model = &memoModel(std::string("fineMast|") + (yellow ? "y" : "b") + (L ? "L" : "") + jsNumberToString(arm), [&] { return Model{"fineMast", [arm, yellow, L](MeshBuilder& o) { if (sgf::marks(o, arm, yellow ? sgf::YELLOW : sgf::BLACK, L)) return; usMast(o, arm, yellow ? sgf::YELLOW : sgf::BLACK); if (!L) mirrorX(o); }, false, {}}; }); for (double x : mastHeads(arm)) r.lamps.push_back(lampsOf(-x, armY(arm, x) - 0.02, US_ARM_Z, US12)); }
    r.lamps.push_back(lampsOf(0, DOWNTOWN_HEAD_POST_Y, US_HEAD_Z, US12)); Lamp p; p.kind = "ped"; p.look = "us"; p.scale = DOWNTOWN_PED / US_PED_HALF; p.facing = ACROSS; for (double x : {-0.47, -0.47, 0.47}) { const V3 q = turn(US_PED_X, 0, ACROSS, {x * DOWNTOWN_PED, 0, 0.094}); p.at.push_back({q[0], DOWNTOWN_PED_AT, q[2]}); } r.lamps.push_back(p); if (!L) mirrorX(r.lamps); return r;
  }
  if (fineSignals && style && *style == "fr") {
    using namespace sgf; Lamp p; p.kind = "ped"; p.look = "fr"; p.scale = FR_PED_LENS * 2 / 0.166; p.facing = ACROSS; for (double y : {FR_PED_D, -FR_PED_D}) { const V3 q = turn(FR_PED_X, 0, ACROSS, {0, 0, 0.077 + FR_PED_LENS * DOME + LAMP_OUT}); p.at.push_back({q[0], FR_PED + y, q[2]}); }
    SignalFor r{L ? &fineBoulevardLeftM : &fineBoulevardM, {lampsOf(0, FR_HEAD, FR_HEAD_Z, FR200), lampsOf(0, FR_EYE, FR_EYE_Z, FR_SMALL), p}}; if (!L) mirrorX(r.lamps); return r;
  }
  if (style && *style == "mastArm") {
    if (half < DOWNTOWN_MAST_MIN_HALF) return SignalFor{&downtownPostM, {vehicleLamps(0, DOWNTOWN_POST_HEAD_Y, 0.2, 1), usPedLamps(-0.18, US_PED_Y, 0)}};
    const double arm = jsMax(2, reach);
    SignalFor r{&downtownMast(reach), {}};
    for (double hx : mastHeads(arm)) r.lamps.push_back(vehicleLamps(-hx, 5.12, 0.02, 1));
    r.lamps.push_back(vehicleLamps(0, DOWNTOWN_MAST_POLE_HEAD_Y, 0.25, 1));
    r.lamps.push_back(usPedLamps(-0.24, US_PED_Y, 0));
    return r;
  }
  if (style && *style == "fr") {
    const double rx = BOULEVARD_REPEATER[0], ry = BOULEVARD_REPEATER[1], rz = BOULEVARD_REPEATER[2];
    return SignalFor{&boulevardSignalM, {vehicleLamps(0, BOULEVARD_HEAD_Y, 0.1, BOULEVARD_HEAD_SCALE), vehicleLamps(rx, ry, rz, BOULEVARD_REPEATER_SCALE), frPedLamps(-0.16, 0)}};
  }
  return std::nullopt;
}

// lamps.ts:42 — signalLamps: the lenses of each region's signal model, in the model's frame (ped: "us" | "fr" | "" for undefined)
struct SignalLamp { double scale = 1; std::vector<V3> at; double facing = 0; std::string ped; };
inline std::vector<SignalLamp> signalLamps(const std::optional<std::string>& style, double half, double reach, double side = 1) {
  const auto own = signalFor(style, half, reach, side);
  std::vector<SignalLamp> out;
  if (own) {
    for (const Lamp& l : own->lamps) out.push_back({l.scale, l.at, l.facing, l.kind == "ped" ? l.look : std::string()});
    return out;
  }
  out.push_back({0.95, {{0, 3.66, 0.156}, {0, 3.35, 0.156}, {0, 3.04, 0.156}}, 0, ""});
  return out;
}

}  // namespace geo
