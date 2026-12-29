// us_furniture.hpp — src/render/us-furniture.ts, complete (stop sign, bus stops and shelter, billboard, USPS box, fire alarm boxes, news racks,
// parking meter, utility pole, Path of Gold lamp, tourist-strip furniture). Line-by-line, tagged `// us-furniture.ts:N`.
// Builders are `void f(MeshBuilder&)` / `void f(MeshBuilder&, double seed = 0)`; the ones city.ts places bare are `inline const Model <name>M`.
// Ads: affiches go to affichesOf(out) through afficheFace (render/affiches.ts:41 `affiche`), the face returned so a caller can set .tilt.
#pragma once
#include "furniture_marks.hpp"
#include "tune.hpp"
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "models.hpp"
#include "js_trig.hpp"

namespace geo {

// render/affiches.ts:56 — how far an ad stands off the panel behind it, metres (named for this header: another may define AFFICHE_LIFT)
TUNE(double, US_AFFICHE_LIFT, 0.012);
// render/affiches.ts:41 — Record an ad face in a model's frame; returns the face (valid until the next push to the same builder)
#ifndef GEO_AFFICHE_FACE_DEFINED
#define GEO_AFFICHE_FACE_DEFINED
inline AfficheFace& afficheFace(MeshBuilder& out, const std::string& family, double x, double y, double z, double nx, double nz,
                                double hw, double hh, double seed, bool lit = true, std::optional<std::string> kind = std::nullopt) {
  std::vector<AfficheFace>& v = affichesOf(out);
  AfficheFace f; f.x = x; f.y = y; f.z = z; f.nx = nx; f.nz = nz; f.hw = hw; f.hh = hh; f.family = family; f.lit = lit; f.seed = seed;
  f.k = (double)v.size(); f.kind = std::move(kind);
  v.push_back(std::move(f));
  return v.back();
}
#endif

namespace usf {
inline const Rgb STEEL = {0.5, 0.52, 0.54};
inline const Rgb DARK = {0.14, 0.14, 0.15};
inline const Rgb WHITE = {0.94, 0.94, 0.92};
inline const Rgb ALARM_RED = {0.74, 0.07, 0.05};
inline const Rgb ALARM_SHADE = {0.56, 0.05, 0.04};
// (k) -> [0,1): the seeded hash the news racks / bike racks / cafe sets share
inline double rnd(double seed, double k) { return (double)((uint32_t)imul((double)(toInt32(seed) ^ toInt32(k * 2654435761.0)), 2246822507.0) % 1000) / 1000; }
}  // namespace usf

// us-furniture.ts:25
inline void stopSign(MeshBuilder& out) {
  using namespace usf;
  box(out, 0, 0.95, 0, 0.035, 0.95, 0.035, STEEL, FIXED);
  auto oct = [&](double r, double z, const Rgb& c, V3 n = {0, 0, 1}) {
    for (int i = 0; i < 8; i++) {
      const double a0 = ((double)i / 8) * M_PI * 2 + M_PI / 8;
      const double a1 = ((double)(i + 1) / 8) * M_PI * 2 + M_PI / 8;
      const std::array<V3, 4> q = {{{0, 2.25, z}, {jsCos(a0) * r, 2.25 + jsSin(a0) * r, z}, {jsCos(a1) * r, 2.25 + jsSin(a1) * r, z}, {0, 2.25, z}}};
      out.quad(n[2] > 0 ? q : std::array<V3, 4>{{q[3], q[2], q[1], q[0]}}, n, UVQ, c, FIXED);
    }
  };
  oct(0.4, 0.05, WHITE);
  oct(0.36, 0.07, {0.78, 0.1, 0.1});
  oct(0.4, 0.04, {0.6, 0.6, 0.62}, {0, 0, -1});
  const double H = 0.17, W = 0.1, t = 0.022, z = 0.085;
  auto seg = [&](double cx, double x0, double y0, double x1, double y1) {
    const double X = cx - W / 2 + std::min(x0, x1) * W, Y = 2.25 - H / 2 + std::min(y0, y1) * H;
    const double w = std::max(std::fabs(x1 - x0) * W, t), h = std::max(std::fabs(y1 - y0) * H, t);
    box(out, -(X + w / 2 - (x0 == x1 ? t / 2 : 0)), Y + h / 2 - (y0 == y1 ? t / 2 : 0), z, w / 2, h / 2, 0.004, WHITE, FIXED);
  };
  const double xs[4] = {-0.195, -0.065, 0.065, 0.195};
  seg(xs[0], 0, 1, 1, 1); seg(xs[0], 0, 0.5, 0, 1); seg(xs[0], 0, 0.5, 1, 0.5); seg(xs[0], 1, 0, 1, 0.5); seg(xs[0], 0, 0, 1, 0);
  seg(xs[1], 0, 1, 1, 1); seg(xs[1], 0.5, 0, 0.5, 1);
  seg(xs[2], 0, 0, 1, 0); seg(xs[2], 0, 1, 1, 1); seg(xs[2], 0, 0, 0, 1); seg(xs[2], 1, 0, 1, 1);
  seg(xs[3], 0, 0, 0, 1); seg(xs[3], 0, 1, 1, 1); seg(xs[3], 1, 0.5, 1, 1); seg(xs[3], 0, 0.5, 1, 0.5);
}

// us-furniture.ts:76
inline void muniStop(MeshBuilder& out) {
  using namespace usf;
  box(out, 0, 1.5, 0, 0.04, 1.5, 0.04, STEEL, FIXED);
  box(out, 0, 1.9, 0, 0.05, 0.25, 0.05, {0.95, 0.78, 0.1}, FIXED);
  box(out, 0.28, 2.8, 0, 0.26, 0.18, 0.02, {0.86, 0.3, 0.14}, FIXED);
  box(out, 0.28, 2.8, 0.021, 0.18, 0.05, 0.002, WHITE, FIXED);
}
// us-furniture.ts:84
inline void plainStop(MeshBuilder& out) {
  using namespace usf;
  box(out, 0, 1.5, 0, 0.04, 1.5, 0.04, STEEL, FIXED);
  box(out, 0.26, 2.75, 0, 0.24, 0.2, 0.02, {0.2, 0.4, 0.7}, FIXED);
  box(out, 0.26, 2.75, 0.021, 0.16, 0.05, 0.002, WHITE, FIXED);
}

// us-furniture.ts:112 — An ad from the library: a bulletin's wide one or the 2 m2 sheet, facing +axis ('x' or 'z')
inline void adFace(MeshBuilder& out, const V3& c, double hw, double hh, char axis, double seed) {
  const double x = c[0], y = c[1], z = c[2];
  afficheFace(out, hw / hh > 2 ? "wide" : "portrait", x + (axis == 'x' ? US_AFFICHE_LIFT : 0), y, z + (axis == 'z' ? US_AFFICHE_LIFT : 0),
              axis == 'x' ? 1 : 0, axis == 'z' ? 1 : 0, hw, hh, seed);
}
// us-furniture.ts:92
inline void busShelter(MeshBuilder& out, double seed = 0) {
  using namespace usf;
  if (fine::mark(out, fine::DOWNTOWN_SHELTER)) { adFace(out, {1.92, 1.3, -0.1}, 0.58, 0.9, 'x', seed); return; }   // (port)
  const Rgb glass = {0.55, 0.64, 0.68};
  box(out, 0, 2.5, 0, 1.9, 0.05, 0.8, DARK, FIXED);
  for (double x : {-1.85, 1.85}) box(out, x, 1.25, -0.75, 0.04, 1.25, 0.04, DARK, FIXED);
  box(out, 0, 1.3, -0.78, 1.8, 0.95, 0.02, glass, FIXED);
  box(out, -1.85, 1.3, -0.1, 0.02, 0.95, 0.65, glass, FIXED);
  box(out, 0, 0.45, -0.55, 1.4, 0.04, 0.18, STEEL, FIXED);
  box(out, 1.85, 1.3, -0.1, 0.06, 0.95, 0.6, DARK, FIXED);
  adFace(out, {1.92, 1.3, -0.1}, 0.58, 0.9, 'x', seed);
}

// us-furniture.ts:120 — A billboard: 14.6 x 4.3 m on a steel post, with its catwalk and the lamps along it
inline void billboard(MeshBuilder& out, double seed = 0) {
  using namespace usf;
  const double top = 11, hw = 7.3, hh = 2.15;
  if (fine::mark(out, fine::BILLBOARD)) { adFace(out, {0, top, -0.1}, hw, hh, 'z', seed); return; }   // (port)
  strut(out, {0, 0, -0.6}, {0, top - hh, -0.6}, 0.9, 0.9, STEEL, FIXED);
  box(out, 0, top, -0.35, hw + 0.2, hh + 0.2, 0.2, DARK, FIXED);
  adFace(out, {0, top, -0.1}, hw, hh, 'z', seed);
  box(out, 0, top - hh - 0.35, 0.3, hw, 0.05, 0.5, STEEL, FIXED);
  for (double x = -hw + 1; x < hw; x += 3.2) {
    strut(out, {x, top - hh - 0.3, 0.5}, {x, top - hh - 0.1, 1.2}, 0.06, 0.06, STEEL, FIXED);
    box(out, x, top - hh - 0.05, 1.25, 0.2, 0.06, 0.12, {1, 0.96, 0.85}, EMIT);
  }
  box(out, 0, top, -0.6, hw, hh, 0.02, {0.42, 0.44, 0.46}, FIXED);
}

// us-furniture.ts:137 — The USPS collection box
inline void uspsBox(MeshBuilder& out) {
  if (fine::mark(out, fine::USPS_BOX)) return;   // (port) furniture_fine.hpp
  using namespace usf;
  const Rgb blue = {0.12, 0.24, 0.52};
  const double pts[4][2] = {{-0.22, -0.2}, {0.22, -0.2}, {-0.22, 0.2}, {0.22, 0.2}};
  for (const auto& p : pts) box(out, p[0], 0.12, p[1], 0.03, 0.12, 0.03, blue, FIXED);
  box(out, 0, 0.72, 0, 0.3, 0.48, 0.26, blue, FIXED);
  prism(out, 0, 0, 1.2, 1.36, 0.3, 10, blue, FIXED, 0.22);
  box(out, 0, 1.0, 0.27, 0.18, 0.04, 0.01, {0.72, 0.72, 0.7}, FIXED);
  box(out, 0, 0.6, 0.265, 0.12, 0.08, 0.005, WHITE, FIXED);
}

// us-furniture.ts:158 — A gable roof, its ridge along z
inline void gableRoof(MeshBuilder& out, double ye, double yr, double hw, double hd, double t, const Rgb& c) {
  const double s = jsHypot({hw, yr - ye});
  for (double sx : {-1.0, 1.0}) {
    const V3 n = {sx * (yr - ye) / s, hw / s, 0};
    const std::array<V3, 4> top = {{{0, yr, hd}, {sx * hw, ye, hd}, {sx * hw, ye, -hd}, {0, yr, -hd}}};
    out.quad(sx > 0 ? top : std::array<V3, 4>{{top[3], top[2], top[1], top[0]}}, n, UVQ, c, FIXED);
    std::array<V3, 4> under;
    for (int i = 0; i < 4; i++) under[i] = {top[i][0], top[i][1] - t, top[i][2]};
    out.quad(sx > 0 ? std::array<V3, 4>{{under[3], under[2], under[1], under[0]}} : under, {-n[0], -n[1], 0}, UVQ, c, FIXED);
    out.quad(sx > 0 ? std::array<V3, 4>{{{hw, ye - t, hd}, {hw, ye - t, -hd}, {hw, ye, -hd}, {hw, ye, hd}}}
                    : std::array<V3, 4>{{{-hw, ye - t, -hd}, {-hw, ye - t, hd}, {-hw, ye, hd}, {-hw, ye, -hd}}},
             {sx, 0, 0}, UVQ, c, FIXED);
  }
  for (double sz : {-1.0, 1.0}) for (double sx : {-1.0, 1.0}) {
    const std::array<V3, 4> q = {{{0, yr - t, sz * hd}, {sx * hw, ye - t, sz * hd}, {sx * hw, ye, sz * hd}, {0, yr, sz * hd}}};
    out.quad(sx * sz > 0 ? q : std::array<V3, 4>{{q[3], q[2], q[1], q[0]}}, {0, 0, sz}, UVQ, c, FIXED);
  }
}
// us-furniture.ts:177 — A gable end: the triangle under the roof
inline void pediment(MeshBuilder& out, double y0, double h, double hw, double z, double sz, const Rgb& c) {
  const std::array<V3, 4> q = {{{-hw, y0, z}, {hw, y0, z}, {0, y0 + h, z}, {0, y0 + h, z}}};
  out.quad(sz > 0 ? q : std::array<V3, 4>{{q[1], q[0], q[3], q[2]}}, {0, 0, sz}, {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, c, FIXED);
}

// us-furniture.ts:191 — SAN FRANCISCO'S GAMEWELL BOX
inline void downtownFireAlarmBox(MeshBuilder& out) {
  using namespace usf;
  const Rgb &R = ALARM_RED, &D = ALARM_SHADE;
  prism(out, 0, 0, 0, 0.08, 0.15, 10, D, FIXED, 0.13);
  prism(out, 0, 0, 0.08, 0.2, 0.12, 10, R, FIXED, 0.085);
  prism(out, 0, 0, 0.2, 0.84, 0.088, 10, R, FIXED, 0.082);
  prism(out, 0, 0, 0.5, 0.56, 0.105, 10, R, FIXED);
  prism(out, 0, 0, 0.84, 0.92, 0.082, 10, R, FIXED, 0.11);
  prism(out, 0, 0, 0.92, 0.96, 0.115, 10, D, FIXED);
  box(out, 0, 0.975, 0, 0.215, 0.015, 0.135, D, FIXED);
  box(out, 0, 0.995, 0, 0.2, 0.01, 0.125, R, FIXED);
  const double bw = 0.18, bd = 0.11, y0 = 1.0, y1 = 1.42, gh = 0.12;
  box(out, 0, (y0 + y1) / 2, 0, bw, (y1 - y0) / 2, bd, R, FIXED);
  for (double sz : {-1.0, 1.0}) pediment(out, y1, gh, bw, sz * bd, sz, R);
  for (double sx : {-1.0, 1.0}) {
    const std::array<V3, 4> q = {{{0, y1 + gh, bd}, {sx * bw, y1, bd}, {sx * bw, y1, -bd}, {0, y1 + gh, -bd}}};
    out.quad(sx > 0 ? q : std::array<V3, 4>{{q[3], q[2], q[1], q[0]}}, {sx * 0.55, 0.83, 0}, UVQ, R, FIXED);
  }
  gableRoof(out, y1 - 0.005, y1 + gh + 0.03, bw + 0.035, bd + 0.03, 0.025, R);
  const double fz = bd;
  box(out, 0, y1 - 0.02, fz + 0.008, bw - 0.015, 0.01, 0.008, D, FIXED);
  box(out, 0, y0 + 0.035, fz + 0.008, bw - 0.015, 0.012, 0.008, D, FIXED);
  for (double sx : {-1.0, 1.0}) box(out, sx * (bw - 0.025), (y0 + y1) / 2, fz + 0.008, 0.01, (y1 - y0) / 2 - 0.02, 0.008, D, FIXED);
  box(out, 0, 1.235, fz + 0.022, 0.055, 0.075, 0.022, R, FIXED);
  box(out, 0, 1.235, fz + 0.045, 0.035, 0.05, 0.002, {0.08, 0.06, 0.06}, FIXED);
  box(out, 0, 1.225, fz + 0.047, 0.008, 0.022, 0.002, {0.7, 0.7, 0.68}, FIXED);
  box(out, 0, 1.36, fz + 0.012, 0.13, 0.016, 0.004, D, FIXED);
  box(out, 0, 1.12, fz + 0.012, 0.085, 0.012, 0.004, D, FIXED);
  box(out, 0, 1.085, fz + 0.012, 0.095, 0.012, 0.004, D, FIXED);
  box(out, -bw - 0.006, (y0 + y1) / 2, fz - 0.01, 0.006, 0.17, 0.012, D, FIXED);
  box(out, bw - 0.04, 1.27, fz + 0.012, 0.006, 0.01, 0.004, {0.1, 0.08, 0.08}, FIXED);
  const double ridge = y1 + gh + 0.03;
  prism(out, 0, bd - 0.01, ridge - 0.01, ridge + 0.03, 0.025, 8, R, FIXED, 0.03);
  prism(out, 0, bd - 0.01, ridge + 0.03, ridge + 0.1, 0.03, 8, R, FIXED, 0.004);
}

// us-furniture.ts:249 — NEW YORK'S ALARM POST
inline void nycFireAlarmBox(MeshBuilder& out) {
  using namespace usf;
  const Rgb &R = ALARM_RED, &D = ALARM_SHADE;
  prism(out, 0, 0, 0, 0.12, 0.2, 12, D, FIXED, 0.17);
  prism(out, 0, 0, 0.12, 0.42, 0.15, 12, R, FIXED, 0.1);
  prism(out, 0, 0, 0.42, 0.48, 0.12, 12, D, FIXED);
  prism(out, 0, 0, 0.48, 2.05, 0.085, 12, R, FIXED, 0.075);
  for (double y : {0.92, 1.72}) prism(out, 0, 0, y, y + 0.05, 0.1, 12, D, FIXED);
  prism(out, 0, 0, 2.05, 2.12, 0.11, 12, D, FIXED);
  prism(out, 0, 0, 2.12, 2.24, 0.06, 10, R, FIXED, 0.1);
  prism(out, 0, 0, 2.24, 2.42, 0.08, 10, R, FIXED, 0.006);
  box(out, 0, 1.32, 0.15, 0.17, 0.25, 0.08, R, FIXED);
  box(out, 0, 1.6, 0.15, 0.18, 0.02, 0.09, D, FIXED);
  box(out, 0, 1.3, 0.233, 0.13, 0.19, 0.004, {0.82, 0.82, 0.8}, FIXED);
  box(out, 0, 1.44, 0.239, 0.1, 0.025, 0.003, R, FIXED);
  box(out, 0.06, 1.33, 0.245, 0.035, 0.035, 0.01, {0.86, 0.12, 0.08}, FIXED);
  box(out, -0.06, 1.33, 0.245, 0.035, 0.035, 0.01, {0.12, 0.28, 0.66}, FIXED);
  box(out, 0, 1.2, 0.239, 0.1, 0.025, 0.003, {0.12, 0.28, 0.66}, FIXED);
  for (int k = 0; k < 4; k++) box(out, 0, 1.15 - k * 0.022, 0.238, 0.05, 0.004, 0.003, {0.2, 0.2, 0.22}, FIXED);
}

// us-furniture.ts:278 — A bank of newspaper racks at a corner
inline void newsRacks(MeshBuilder& out, double seed = 0) {
  using namespace usf;
  auto r = [&](double k) { return rnd(seed, k); };
  const Rgb colours[8] = {{0.12, 0.28, 0.6}, {0.78, 0.12, 0.1}, {0.95, 0.78, 0.12}, {0.9, 0.9, 0.88}, {0.1, 0.42, 0.24}, {0.1, 0.1, 0.11}, {0.9, 0.45, 0.1}, {0.45, 0.2, 0.55}};
  const int n = 3 + (int)std::floor(r(1) * 4);
  for (int i = 0; i < n; i++) {
    const double x = (i - (n - 1) / 2.0) * 0.5;
    const Rgb c = colours[(int)std::floor(r(i + 2) * 8)];
    const double tall = r(i + 20) < 0.3 ? 0.62 : 0.52;
    if (fine::mark(out, tall > 0.6 ? fine::NEWS_TALL : fine::NEWS_LOW, x, 0, 0, 0, c)) continue;   // (port)
    box(out, x, tall, 0, 0.23, tall, 0.2, c, FIXED);
    box(out, x, tall + 0.1, 0.205, 0.17, 0.2, 0.004, {0.62, 0.7, 0.74}, FIXED);
    box(out, x, tall * 2 + 0.03, -0.05, 0.12, 0.03, 0.1, STEEL, FIXED);
  }
}

// us-furniture.ts:298 — A single-space parking meter
inline void parkingMeter(MeshBuilder& out) {
  if (fine::mark(out, fine::METER)) return;   // (port)
  box(out, 0, 0.6, 0, 0.035, 0.6, 0.035, {0.25, 0.26, 0.28}, FIXED);
  box(out, 0, 1.3, 0, 0.1, 0.14, 0.08, {0.42, 0.44, 0.47}, FIXED);
  box(out, 0, 1.36, 0.081, 0.07, 0.05, 0.003, {0.2, 0.26, 0.3}, FIXED);
}

// us-furniture.ts:309 — A wooden utility pole
inline void utilityPole(MeshBuilder& out, double seed = 0) {
  const Rgb wood = {0.35, 0.29, 0.23}, arm = {0.3, 0.24, 0.18};
  { LatheOpts lo; lo.capTop = true; lathe(out, 0, 0, {{0.16, 0}, {0.15, 0.3}, {0.128, 6}, {0.11, 11}}, 8, wood, FIXED, lo); }
  box(out, 0, 10.2, 0, 1.2, 0.06, 0.06, arm, FIXED);
  for (double x : {-1.05, -0.4, 0.4, 1.05}) box(out, x, 10.35, 0, 0.03, 0.09, 0.03, {0.6, 0.62, 0.6}, FIXED);
  box(out, 0, 9.3, 0, 0.9, 0.05, 0.05, arm, FIXED);
  for (double s : {-1.0, 1.0}) strut(out, {s * 0.15, 9.75, 0.1}, {s * 0.7, 10.2, 0.1}, 0.03, 0.03, arm, FIXED, false);
  const int n = std::fmod(seed, 3) == 2 ? 0 : (int)(1 + std::fmod(std::fmod(seed, 5), 3));
  for (int i = 0; i < n; i++) {
    const double a = std::fmod(seed * 2.4 + i * 2.1, M_PI * 2);
    const double r = 0.152 + i * 0.002;
    const double sh = (double)((toInt32(seed) >> i) % 3);
    AfficheFace& f = afficheFace(out, "flyer", jsSin(a) * r, 1.45 + i * 0.27 + sh * 0.05, jsCos(a) * r, jsSin(a), jsCos(a), 0.108, 0.14, seed + i * 3, false);
    f.tilt = (std::fmod(seed * 7 + i * 5, 9) - 4) * 0.035;
  }
  if (std::fmod(seed, 3) == 0) {
    LatheOpts lo; lo.capTop = true;
    lathe(out, 0.3, 0, {{0.2, 8.0}, {0.2, 8.8}, {0.15, 8.86}}, 8, {0.5, 0.52, 0.53}, FIXED, lo);
  }
  if (std::fmod(seed, 2) == 1) box(out, 0.2, 6.2, 0.1, 0.45, 0.08, 0.015, {0.1, 0.34, 0.2}, FIXED);
}

// us-furniture.ts:351 — MARKET STREET'S "PATH OF GOLD" lamp
inline void pathOfGold(MeshBuilder& out) {
  const Rgb green = {0.12, 0.2, 0.15}, dark = {0.08, 0.13, 0.1}, glow = {1.0, 0.9, 0.6}, gold = {0.7, 0.55, 0.22};
  const double H = 7.7;
  { LatheOpts lo; lo.phase = M_PI / 8; lo.hard = true;
    lathe(out, 0, 0, {{0.5, 0}, {0.5, 0.14}, {0.42, 0.2}, {0.4, 0.34}, {0.36, 0.36}, {0.36, 1.3}, {0.4, 1.34}, {0.4, 1.46}, {0.24, 1.55}, {0.2, 1.75}}, 8, green, FIXED, lo); }
  for (int k = 0; k < 4; k++) {
    const double a = (k * M_PI) / 2;
    box(out, jsSin(a) * 0.37, 0.82, jsCos(a) * 0.37, std::fabs(jsCos(a)) * 0.2 + 0.025, 0.36, std::fabs(jsSin(a)) * 0.2 + 0.025, dark, FIXED);
  }
  { LatheOpts lo; lo.phase = M_PI / 12; lathe(out, 0, 0, {{0.16, 1.75}, {0.14, 3}, {0.115, 5.6}, {0.1, H}}, 12, green, FIXED, lo); }
  lathe(out, 0, 0, {{0.125, 5.55}, {0.17, 5.62}, {0.17, 5.75}, {0.115, 5.82}}, 8, dark, FIXED);
  lathe(out, 0, 0, {{0.11, H - 0.05}, {0.2, H + 0.05}, {0.2, H + 0.18}, {0.1, H + 0.3}}, 8, dark, FIXED);
  for (double sx : {-1.0, 1.0}) {
    const V3 arm[5] = {{0.08, H + 0.15, 0}, {0.4, H + 0.05, 0}, {0.72, H + 0.14, 0}, {0.9, H + 0.4, 0}, {0.88, H + 0.65, 0}};
    std::vector<V3> pth;
    for (const V3& p : arm) pth.push_back({sx * p[0], p[1], p[2]});
    tube(out, pth, {0.04, 0.035, 0.03, 0.028, 0.026}, 5, green, FIXED);
    lathe(out, sx * 0.88, 0, {{0.05, H + 0.6}, {0.16, H + 0.7}, {0.15, H + 0.76}}, 8, gold, FIXED);
    lathe(out, sx * 0.88, 0, {{0.15, H + 0.76}, {0.22, H + 1.0}, {0.21, H + 1.35}, {0.1, H + 1.58}, {0.001, H + 1.62}}, 8, glow, EMIT);
  }
  lathe(out, 0, 0, {{0.1, H + 0.3}, {0.07, H + 0.7}, {0.06, H + 0.95}, {0.16, H + 1.05}, {0.15, H + 1.12}}, 8, dark, FIXED);
  lathe(out, 0, 0, {{0.15, H + 1.12}, {0.26, H + 1.4}, {0.25, H + 1.85}, {0.12, H + 2.1}, {0.001, H + 2.14}}, 8, glow, EMIT);
  { LatheOpts lo; lo.capTop = true; lathe(out, 0, 0, {{0.03, H + 2.12}, {0.02, H + 2.25}}, 5, gold, FIXED, lo); }
}

// us-furniture.ts:408 — A row of inverted-U bike racks, a bike locked to some
inline void bikeRack(MeshBuilder& out, double seed = 0) {
  using namespace usf;
  auto r = [&](double k) { return rnd(seed, k); };
  const int n = 3 + (int)std::floor(r(1) * 2);
  const Rgb HOOP = {0.2, 0.21, 0.23};
  for (int i = 0; i < n; i++) {
    const double x = (i - (n - 1) / 2.0) * 0.9;
    hoop(out, -0.35, 0.35, x, 0.85, HOOP, true);
    if (r(i + 5) < 0.55) {
      static const Rgb cols[5] = {{0.75, 0.12, 0.1}, {0.12, 0.3, 0.6}, {0.1, 0.1, 0.1}, {0.2, 0.5, 0.3}, {0.85, 0.85, 0.82}};
      BikeLook look;
      look.colour = cols[(int)std::floor(r(i + 9) * 5)];
      look.bars = (r(i + 13) - 0.5) * 0.8;
      look.step = r(i + 17) < 0.3;
      parkedBike(out, x + 0.12, -0.52, -M_PI / 2, look);
    }
  }
}

// us-furniture.ts:424 — The city's triple bin
inline void tripleBin(MeshBuilder& out, double seed = 0) {
  const bool fineBin = fine::mark(out, fine::TRIPLE_BIN); if (!fineBin) {   // (port)
  box(out, 0, 0.55, 0, 0.9, 0.55, 0.32, {0.2, 0.22, 0.22}, FIXED);
  const Rgb lids[3] = {{0.12, 0.12, 0.12}, {0.15, 0.35, 0.7}, {0.2, 0.55, 0.25}};
  for (int i = 0; i < 3; i++) box(out, (i - 1) * 0.58, 1.12, 0, 0.27, 0.03, 0.3, lids[i], FIXED);
  for (int i = 0; i < 3; i++) box(out, (i - 1) * 0.58, 0.75, 0.33, 0.2, 0.06, 0.01, lids[i], FIXED);
  box(out, 0.92, 0.75, 0, 0.025, 0.52, 0.32, {0.2, 0.22, 0.22}, FIXED);
  }
  afficheFace(out, "portrait", 0.945 + US_AFFICHE_LIFT, 0.75, 0, 1, 0, 0.3, 0.46, seed);
}

// us-furniture.ts:435 — A free-standing poster board
inline void posterBoard(MeshBuilder& out, double seed = 0) {
  const Rgb FR = {0.16, 0.17, 0.18};
  const bool fineBoard = fine::mark(out, fine::POSTER_BOARD);   // (port)
  if (!fineBoard) box(out, 0, 1.25, 0, 0.62, 0.9, 0.12, FR, FIXED);
  for (double sd : {1.0, -1.0}) afficheFace(out, "portrait", 0, 1.25, sd * (0.12 + US_AFFICHE_LIFT), 0, sd, 0.55, 0.81, seed + sd);
  if (!fineBoard) box(out, 0, 0.18, 0, 0.3, 0.18, 0.1, FR, FIXED);
}

// us-furniture.ts:443 — A wayfinding kiosk
inline void mapKiosk(MeshBuilder& out) {
  if (fine::mark(out, fine::MAP_KIOSK)) return;   // (port)
  const Rgb M = {0.35, 0.37, 0.4};
  box(out, 0, 1.2, 0, 0.45, 1.2, 0.12, M, FIXED);
  box(out, 0, 1.3, 0.125, 0.4, 0.7, 0.005, {0.86, 0.88, 0.8}, FIXED);
  box(out, 0.05, 1.35, 0.13, 0.2, 0.25, 0.004, {0.55, 0.75, 0.6}, FIXED);
  box(out, -0.15, 1.1, 0.13, 0.12, 0.3, 0.004, {0.55, 0.7, 0.85}, FIXED);
  box(out, 0, 2.3, 0, 0.47, 0.1, 0.14, {0.1, 0.35, 0.6}, FIXED);
  box(out, 0, 0.04, 0, 0.5, 0.04, 0.18, M, FIXED);
}

// us-furniture.ts:454 — Outdoor dining: a round table and two chairs, a parasol over some
inline void cafeSet(MeshBuilder& out, double seed = 0) {
  using namespace usf;
  auto r = [&](double k) { return rnd(seed, k); };
  const Rgb T = {0.16, 0.16, 0.17};
  if (fine::mark(out, fine::BISTRO_TABLE, 0, 0, 0, 0, {0.85, 0.84, 0.8})) for (double sx : {-0.65, 0.65}) fine::mark(out, fine::METAL_CHAIR, sx, 0, 0, sx > 0 ? -M_PI / 2 : M_PI / 2); else {   // (port)
  prism(out, 0, 0, 0, 0.72, 0.04, 6, T, FIXED);
  prism(out, 0, 0, 0.72, 0.75, 0.35, 12, {0.85, 0.84, 0.8}, FIXED);
  for (double sx : {-0.65, 0.65}) {
    box(out, sx, 0.45, 0, 0.2, 0.02, 0.2, T, FIXED);
    for (double dx : {-0.17, 0.17}) for (double dz : {-0.17, 0.17}) box(out, sx + dx, 0.22, dz, 0.015, 0.22, 0.015, T, FIXED);
    box(out, sx + jsSign(sx) * 0.19, 0.7, 0, 0.015, 0.25, 0.19, T, FIXED);
  } }
  if (r(1) < 0.6) {
    static const Rgb cols[4] = {{0.75, 0.15, 0.12}, {0.12, 0.3, 0.55}, {0.92, 0.9, 0.84}, {0.2, 0.45, 0.3}};
    const Rgb P = cols[(int)std::floor(r(2) * 4)];
    if (fine::mark(out, fine::PARASOL, 0, 0, 0, 0, P, {P[0] * .92, P[1] * .92, P[2] * .92})) return;   // (port)
    strut(out, {0, 0.75, 0}, {0, 2.3, 0}, 0.02, 0.02, {0.8, 0.8, 0.8}, FIXED, false);
    prism(out, 0, 0, 2.05, 2.3, 1.2, 8, P, FIXED, 0.05);
  }
}

// us-furniture.ts:474 — A wooden planter box of flowers
inline void planterBox(MeshBuilder& out, double seed = 0) {
  using namespace usf;
  auto r = [&](double k) { return rnd(seed, k); };
  if (fine::mark(out, fine::FLOWER_BOX + fine::pick(seed, 4))) return;   // (port)
  box(out, 0, 0.3, 0, 0.6, 0.3, 0.3, {0.4, 0.3, 0.2}, FIXED);
  box(out, 0, 0.62, 0, 0.55, 0.06, 0.26, {0.18, 0.4, 0.15}, FIXED);
  static const Rgb cols[4] = {{0.95, 0.3, 0.3}, {0.98, 0.8, 0.2}, {0.85, 0.45, 0.8}, {1, 1, 1}};
  for (int i = 0; i < 6; i++) box(out, -0.45 + i * 0.18, 0.72, (r(i) - 0.5) * 0.3, 0.07, 0.06, 0.07, cols[(int)std::floor(r(i + 9) * 4)], FIXED);
}

// Model objects for the builders city.ts places bare (LAMP_LIGHTS.set(pathOfGold, [{ at: [0, 9.5, 0], r: 6.5 }]) carried)
#define GEO_US_MODEL(NAME) inline const Model NAME##M{#NAME, [](MeshBuilder& o) { NAME(o); }, false, {}}
GEO_US_MODEL(stopSign);
GEO_US_MODEL(muniStop);
GEO_US_MODEL(plainStop);
GEO_US_MODEL(uspsBox);
GEO_US_MODEL(downtownFireAlarmBox);
GEO_US_MODEL(nycFireAlarmBox);
GEO_US_MODEL(parkingMeter);
GEO_US_MODEL(mapKiosk);
#undef GEO_US_MODEL
inline const Model pathOfGoldM{"pathOfGold", [](MeshBuilder& o) { pathOfGold(o); }, true, {ModelLight{{0, 9.5, 0}, 6.5, std::nullopt}}};

}  // namespace geo
