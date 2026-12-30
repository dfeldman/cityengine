// San Francisco's rolling-stock models, line-by-line ports of src/render/sf/trains.ts (the Powell and California cable
// cars, the F-line PCC streetcars and Peter Witt, the Muni LRV, the Caltrain KISS cars and the Salesforce Park gondola).
// Each `// file.ts:N` tag gives the TS line the code below follows. Helpers local to the TS file live in
// namespace geo::bart_trains. TS names kept. Math.sin/cos are V8's (js_trig.hpp); Math.hypot is jsHypot; Math.sign is
// jsSign; `**` is std::pow (within the 1e-9 golden tolerance, as in sim/traffic).
// Golden: runtime/golden/trains.ts (SF_STOCK and every variant) vs runtime/tests/trains_test.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

#include "jsnum.hpp"
#include "trains_helpers.hpp"

namespace geo {
namespace bart_trains {

// sf/trains.ts:21-29
const Rgb CREAM{0.9, 0.86, 0.72};
const Rgb WOOD{0.48, 0.3, 0.18};
const Rgb DARK{0.12, 0.12, 0.13};
const Rgb GLASS{0.28, 0.33, 0.37};
const Rgb BRASS{0.78, 0.7, 0.44};
const Rgb LAMP{1, 0.95, 0.78};
const Rgb SHIRTS[8] = {{0.8, 0.2, 0.2}, {0.2, 0.35, 0.7}, {0.95, 0.85, 0.3}, {0.92, 0.92, 0.92}, {0.15, 0.15, 0.18}, {0.3, 0.6, 0.35}, {0.85, 0.5, 0.6}, {0.55, 0.4, 0.3}};
const Rgb SKIN[4] = {{0.87, 0.7, 0.58}, {0.65, 0.47, 0.35}, {0.45, 0.32, 0.23}, {0.93, 0.78, 0.66}};

// a paint: a colour, and optionally the tag it carries (the TS paint returns Rgb or [Rgb, tag])
struct PaintV { V3 c; double tag = 0; bool hasTag = false; };
using Paint = std::function<PaintV(double x, double y, double z)>;
inline Paint constP(const Rgb& c) { return [c](double, double, double) { return PaintV{c, 0, false}; }; }

// sf/trains.ts:31 rider(out, x, y, z, k, standing)
inline void rider(MeshBuilder& out, double x, double y, double z, int k, bool standing) {
  const Rgb shirt = SHIRTS[k % 8];
  const Rgb skin = SKIN[(k * 7) % 4];
  if (standing) {
    box(out, x, y + 0.45, z, 0.13, 0.45, 0.12, {0.2, 0.22, 0.3}, FIXED);         // the legs
    box(out, x, y + 1.2, z, 0.2, 0.32, 0.14, shirt, FIXED);                     // the body
    box(out, x - jsSign(x) * 0.18, y + 1.55, z, 0.06, 0.22, 0.06, shirt, FIXED);   // the arm up to the pole
    box(out, x, y + 1.67, z, 0.1, 0.12, 0.1, skin, FIXED);
  } else {
    box(out, x, y + 0.35, z, 0.19, 0.3, 0.14, shirt, FIXED);
    box(out, x, y + 0.8, z, 0.1, 0.12, 0.1, skin, FIXED);
  }
}

// sf/trains.ts:50 archedRoof(out, z0, z1, half, y0, rise, droop, colour)
inline void archedRoof(MeshBuilder& out, double z0, double z1, double half, double y0, double rise, double droop, const Rgb& colour) {
  const int N = 8;
  std::vector<double> xs((size_t)N + 1);
  for (int i = 0; i <= N; i++) xs[(size_t)i] = -half + (2 * half * i) / N;
  auto y = [&](double x, double f) { return y0 + rise * f * (1 - std::pow(x / half, 2)); };
  struct St { double z, f; };
  const St stations[6] = {{z0, 0.25}, {z0 + droop * 0.5, 0.75}, {z0 + droop, 1}, {z1 - droop, 1}, {z1 - droop * 0.5, 0.75}, {z1, 0.25}};
  const std::array<V2, 4> UV = UVQ;
  auto normal = [&](const std::array<V3, 4>& p) {
    const double a[3] = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]};
    const double b[3] = {p[3][0] - p[0][0], p[3][1] - p[0][1], p[3][2] - p[0][2]};
    V3 n = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
    n = {n[0] / l, n[1] / l, n[2] / l};
    return n[1] < 0 ? V3{-n[0], -n[1], -n[2]} : n;
  };
  for (int k = 1; k < 6; k++) {
    const double za = stations[k - 1].z, fa = stations[k - 1].f;
    const double zb = stations[k].z, fb = stations[k].f;
    for (int i = 0; i < N; i++) {
      const std::array<V3, 4> p = {{{xs[(size_t)i], y(xs[(size_t)i], fa), za}, {xs[(size_t)i + 1], y(xs[(size_t)i + 1], fa), za},
                                    {xs[(size_t)i + 1], y(xs[(size_t)i + 1], fb), zb}, {xs[(size_t)i], y(xs[(size_t)i], fb), zb}}};
      out.quad(p, normal(p), UV, colour, FIXED);
    }
  }
  // the underside, and the ends closed down to the eaves
  out.quad({{{-half, y0, z0}, {half, y0, z0}, {half, y0, z1}, {-half, y0, z1}}}, {0, -1, 0}, UV, colour, FIXED);
  const struct { double z, f, nz; } ends[2] = {{z0, 0.25, -1}, {z1, 0.25, 1}};
  for (const auto& e : ends) {
    for (int i = 0; i < N; i++) {
      out.quad({{{xs[(size_t)i], y0, e.z}, {xs[(size_t)i + 1], y0, e.z}, {xs[(size_t)i + 1], y(xs[(size_t)i + 1], e.f), e.z}, {xs[(size_t)i], y(xs[(size_t)i], e.f), e.z}}},
               {0, 0, e.nz}, UV, colour, FIXED);
    }
  }
  // the eaves: a thin dark board down each side
  for (int sd : {-1, 1}) box(out, sd * half, y0 - 0.05, (z0 + z1) / 2, 0.03, 0.06, (z1 - z0) / 2, {0.28, 0.17, 0.1}, FIXED);
}

// sf/trains.ts:94 saloonShell(out, floor, half, z0, z1): the hollow lower body, benches inside
inline void saloonShell(MeshBuilder& out, double floor, double half, double z0, double z1) {
  const double zm = (z0 + z1) / 2, hz = (z1 - z0) / 2;
  for (int s : {-1, 1}) {
    box(out, s * (half - 0.03), floor + 0.45, zm, 0.03, 0.45, hz, {1, 1, 1}, BODY);                     // the panel (livery)
    box(out, s * (half - 0.28), floor + 0.44, zm, 0.22, 0.04, hz - 0.1, WOOD, FIXED);              // the bench seat
    box(out, s * (half - 0.28), floor + 0.2, zm, 0.2, 0.2, hz - 0.1, {0.3, 0.2, 0.13}, FIXED);     // its front
  }
  box(out, 0, floor + 0.01, zm, half - 0.06, 0.01, hz, {0.36, 0.24, 0.15}, FIXED);                 // the saloon floor
}

// sf/trains.ts:112 cableTrucks(out, zs)
inline void cableTrucks(MeshBuilder& out, const std::vector<double>& zs) {
  for (double z : zs) {
    box(out, 0, 0.36, z, 0.8, 0.12, 0.7, DARK, FIXED);
    for (double dz : {-0.45, 0.45})
      for (double x : {-0.72, 0.72}) trainWheel(out, x, 0.28, z + dz, 0.28, 0.05, {0.2, 0.2, 0.21}, 12);
  }
}

// sf/trains.ts:120 discZ(out, cx, cy, z, r, c, tag, back = false, n = 14)
inline void discZ(MeshBuilder& out, double cx, double cy, double z, double r, const Rgb& c, double tag, bool back = false, int n = 14) {
  for (int k = 0; k < n; k++) {
    const double a0 = ((double)k / n) * M_PI * 2, a1 = ((double)(k + 1) / n) * M_PI * 2;
    auto p = [&](double a) -> V3 { return {cx + jsCos(a) * r, cy + jsSin(a) * r, z}; };
    const std::array<V3, 4> q = back ? std::array<V3, 4>{{{cx, cy, z}, p(a1), p(a0), p(a0)}} : std::array<V3, 4>{{{cx, cy, z}, p(a0), p(a1), p(a1)}};
    out.quad(q, {0, 0, back ? -1.0 : 1.0}, UVQ, c, tag);
  }
}

// sf/trains.ts:131 archWindow(out, sx, z, y0, h, w, frame)
inline void archWindow(MeshBuilder& out, double sx, double z, double y0, double h, double w, const Rgb& frame) {
  const double s = jsSign(sx), x = sx + s * 0.01;
  const V3 nrm = {s, 0, 0};
  auto q = [&](const std::array<V3, 4>& pts, const Rgb& c, double tag) {
    out.quad(s > 0 ? pts : std::array<V3, 4>{pts[1], pts[0], pts[3], pts[2]}, nrm, UVQ, c, tag);
  };
  // the frame round it, then the glass over the frame a hair further out
  q({{{x, y0 - 0.06, z - w / 2 - 0.06}, {x, y0 - 0.06, z + w / 2 + 0.06}, {x, y0 + h, z + w / 2 + 0.06}, {x, y0 + h, z - w / 2 - 0.06}}}, frame, FIXED);
  const double xg = sx + s * 0.02;
  out.quad(s > 0 ? std::array<V3, 4>{{{xg, y0, z - w / 2}, {xg, y0, z + w / 2}, {xg, y0 + h, z + w / 2}, {xg, y0 + h, z - w / 2}}}
                 : std::array<V3, 4>{{{xg, y0, z + w / 2}, {xg, y0, z - w / 2}, {xg, y0 + h, z - w / 2}, {xg, y0 + h, z + w / 2}}},
           nrm, UVQ, GLASS, FIXED);
  // the arched head: a half-disc of glass in a frame band
  const int n = 8;
  const double r = w / 2;
  for (int k = 0; k < n; k++) {
    const double a0 = ((double)k / n) * M_PI, a1 = ((double)(k + 1) / n) * M_PI;
    auto p = [&](double a, double rr, double xx) -> V3 { return {xx, y0 + h + jsSin(a) * rr, z + jsCos(a) * rr}; };
    q({{p(a0, r + 0.06, x), p(a1, r + 0.06, x), {x, y0 + h, z}, {x, y0 + h, z}}}, frame, FIXED);
    q({{p(a0, r, xg), p(a1, r, xg), {xg, y0 + h, z}, {xg, y0 + h, z}}}, GLASS, FIXED);
  }
}

// sf/trains.ts:164 cableCar(out): the Powell Street cable car, 8.4 m
inline void cableCar(MeshBuilder& out) {
  const double floor = 0.78;
  const double front = 4.1;
  const double split = 0.6;             // where the open section meets the saloon
  const double back = -3.7;
  const double half = 1.2;
  const double roofY = 2.95;
  const Rgb WOODD{0.36, 0.22, 0.13}, BELT{0.32, 0.12, 0.1}, POLE{0.92, 0.92, 0.88}, GOLD{0.82, 0.68, 0.32};
  // the running gear, dark under the floor, and the floor itself
  box(out, 0, 0.4, 0.2, 0.85, 0.25, 3.4, DARK, FIXED);
  box(out, 0, floor - 0.06, 0.2, half, 0.08, 3.9, WOOD, FIXED);
  // the skirts below the floor's edge, in the livery, the length of the car
  for (int s : {-1, 1}) box(out, s * (half - 0.01), floor - 0.2, 0.2, 0.02, 0.14, 3.85, {1, 1, 1}, BODY);
  // the running boards the length of the open section, on their brackets
  for (int s : {-1, 1}) {
    box(out, s * (half + 0.18), floor - 0.25, (front + split) / 2, 0.2, 0.035, (front - split) / 2, WOOD, FIXED);
    for (double z : {split + 0.3, (front + split) / 2, front - 0.3}) box(out, s * (half + 0.08), floor - 0.18, z, 0.1, 0.05, 0.04, DARK, FIXED);
  }
  // ---- the grip section
  // the dash at the front: cream, its gold-lined number board, the headlamp, the destination board over it
  box(out, 0, floor + 0.55, front - 0.05, half, 0.55, 0.06, CREAM, FIXED);
  // (each layer a couple of centimetres proud of the one under it: BUGS.md #299)
  box(out, 0, floor + 0.2, front, half, 0.2, 0.02, {1, 1, 1}, BODY);                              // the lower dash: the livery
  box(out, 0, floor + 0.98, front + 0.035, 0.22, 0.1, 0.01, GOLD, FIXED);
  box(out, 0, floor + 0.98, front + 0.055, 0.18, 0.07, 0.01, DARK, FIXED);                        // the number
  discZ(out, 0, floor + 0.62, front + 0.03, 0.17, BRASS, FIXED);
  discZ(out, 0, floor + 0.62, front + 0.04, 0.13, LAMP, EMIT);                                    // the headlamp
  box(out, -0.62, floor + 0.7, front + 0.035, 0.3, 0.18, 0.01, {0.45, 0.22, 0.18}, FIXED);         // the ad panels either side
  box(out, 0.62, floor + 0.7, front + 0.035, 0.3, 0.18, 0.01, {0.2, 0.45, 0.35}, FIXED);
  box(out, 0, roofY - 0.2, front + 0.12, 0.85, 0.13, 0.02, DARK, FIXED);                          // the destination board
  box(out, 0, roofY - 0.2, front + 0.155, 0.7, 0.07, 0.01, {0.95, 0.9, 0.7}, FIXED);
  // the benches: outward-facing seats back to back, the backrest between, the end arm posts
  const double gz = (front + split) / 2, gl = (front - split) / 2 - 0.25;
  box(out, 0, floor + 0.62, gz, 0.07, 0.42, gl, WOODD, FIXED);                                    // the backrest
  for (int s : {-1, 1}) {
    box(out, s * 0.42, floor + 0.43, gz, 0.33, 0.04, gl, WOOD, FIXED);                           // the seat
    box(out, s * 0.62, floor + 0.2, gz, 0.12, 0.2, gl - 0.05, WOODD, FIXED);                     // its front
    for (double z : {gz - gl, gz + gl}) box(out, s * 0.4, floor + 0.62, z, 0.36, 0.2, 0.03, WOODD, FIXED);
  }
  // the grab poles at the corners and the middle of the open sides, and the rail over the running boards
  for (double z : {front - 0.15, gz, split + 0.15}) {
    for (int s : {-1, 1}) {
      box(out, s * (half - 0.04), (floor + roofY) / 2, z, 0.035, (roofY - floor) / 2, 0.035, POLE, FIXED);
      box(out, s * (half - 0.04), floor + 1.1, z, 0.045, 0.05, 0.045, BRASS, FIXED);
    }
  }
  for (int s : {-1, 1}) box(out, s * (half - 0.04), roofY - 0.35, gz, 0.025, 0.025, gl + 0.25, BRASS, FIXED);
  // the grip lever standing up in the middle of the floor, the brake handles beside it
  box(out, 0.15, floor + 0.7, front - 0.8, 0.04, 0.7, 0.04, BRASS, FIXED);
  box(out, 0.15, floor + 1.42, front - 0.8, 0.08, 0.04, 0.04, DARK, FIXED);
  for (int s : {-1, 1}) box(out, s * 0.45, floor + 0.55, front - 0.55, 0.03, 0.55, 0.03, DARK, FIXED);
  // ---- the saloon
  saloonShell(out, floor, half, back + 0.6, split);
  for (int s : {-1, 1}) {
    // the belt rail at the sill, the posts between the windows, the arched windows, the frieze over them
    box(out, s * half, floor + 0.93, (split + back + 0.6) / 2, 0.035, 0.05, (split - back - 0.6) / 2, BELT, FIXED);
    const double z0 = back + 0.6, z1 = split;
    const int n = 5;
    const double pitch = (z1 - z0) / n;
    for (int k = 0; k <= n; k++) box(out, s * half, (floor + 0.98 + roofY - 0.1) / 2, z0 + k * pitch, 0.04, (roofY - 0.1 - floor - 0.98) / 2, 0.06, CREAM, FIXED);
    for (int k = 0; k < n; k++) archWindow(out, s * half, z0 + (k + 0.5) * pitch, floor + 1.0, 0.95, pitch - 0.16, WOODD);
    box(out, s * half, roofY - 0.22, (z0 + z1) / 2, 0.03, 0.12, (z1 - z0) / 2, CREAM, FIXED);
    // the number roundel on the panel
    for (double z : {-1.6}) {
      const double x = s * (half + 0.01);
      for (int k = 0; k < 12; k++) {
        const double a0 = ((double)k / 12) * M_PI * 2, a1 = ((double)(k + 1) / 12) * M_PI * 2;
        auto p = [&](double a, double r) -> V3 { return {x, floor + 0.5 + jsSin(a) * r, z + jsCos(a) * r}; };
        const std::array<V3, 4> pts = {{{x, floor + 0.5, z}, p(a0, 0.2), p(a1, 0.2), p(a1, 0.2)}};
        out.quad(s > 0 ? pts : std::array<V3, 4>{{pts[0], pts[2], pts[1], pts[1]}}, {(double)s, 0, 0}, UVQ, GOLD, FIXED);
      }
    }
  }
  // the bulkhead between the sections: cream, its door and the windows either side
  box(out, 0, (floor + roofY) / 2, split, half, (roofY - floor) / 2, 0.05, CREAM, FIXED);
  box(out, 0, floor + 0.95, split + 0.06, 0.32, 0.95, 0.01, WOODD, FIXED);
  box(out, 0, floor + 1.45, split + 0.07, 0.24, 0.35, 0.01, GLASS, FIXED);
  for (int s : {-1, 1}) box(out, s * 0.75, floor + 1.45, split + 0.06, 0.28, 0.38, 0.01, GLASS, FIXED);
  // ---- the back: the saloon's end wall, the open platform behind it with its railing
  box(out, 0, (floor + roofY) / 2, back + 0.6, half, (roofY - floor) / 2, 0.05, CREAM, FIXED);
  box(out, 0, floor + 1.45, back + 0.54, 0.75, 0.38, 0.01, GLASS, FIXED);
  box(out, 0, floor + 0.95, back + 0.02, half, 0.04, 0.03, BRASS, FIXED);
  for (double x : {-half + 0.05, -0.4, 0.4, half - 0.05}) box(out, x, floor + 0.48, back + 0.02, 0.025, 0.48, 0.025, BRASS, FIXED);
  for (int s : {-1, 1}) box(out, s * (half - 0.04), (floor + roofY) / 2, back + 0.05, 0.035, (roofY - floor) / 2, 0.035, POLE, FIXED);
  // ---- the roof: an arch the length of the car, the eaves boards and the route boards on them, the clerestory
  archedRoof(out, back - 0.25, front + 0.3, half + 0.14, roofY - 0.04, 0.34, 0.75, WOOD);
  for (int s : {-1, 1}) {
    box(out, s * (half + 0.16), roofY - 0.1, (back + front) / 2, 0.02, 0.1, (front - back) / 2, {1, 1, 1}, BODY);
    box(out, s * (half + 0.18), roofY - 0.1, (back + front) / 2 - 0.5, 0.01, 0.06, 2.0, {0.95, 0.9, 0.7}, FIXED);   // the route board
  }
  box(out, 0, roofY + 0.42, -1.2, 0.5, 0.12, 2.0, {0.62, 0.12, 0.1}, FIXED);
  for (int s : {-1, 1}) for (int k = 0; k < 5; k++) box(out, s * 0.51, roofY + 0.42, -2.8 + k * 0.8, 0.01, 0.07, 0.25, GLASS, FIXED);
  archedRoof(out, -3.2, 0.8, 0.56, roofY + 0.54, 0.1, 0.3, WOOD);
  prism(out, 0, front - 0.25, roofY + 0.18, roofY + 0.36, 0.13, 10, LAMP, EMIT);
  cableTrucks(out, {front - 1.3, back + 1.2});
}

// sf/trains.ts:343 californiaCar(out): the California Street car, double-ended, 9.2 m
inline void californiaCar(MeshBuilder& out) {
  const double floor = 0.78;
  const double half = 1.22;
  const double end = 4.6;
  const double inner = 1.7;
  const double roofY = 2.98;
  box(out, 0, 0.4, 0, 0.85, 0.25, end - 0.8, DARK, FIXED);
  box(out, 0, floor - 0.06, 0, half, 0.08, end - 0.1, WOOD, FIXED);
  for (int e : {-1, 1}) {
    // the dash and its lamp, the running boards, the outward benches, the poles, the riders standing and sitting
    box(out, 0, floor + 0.55, e * (end - 0.05), half, 0.55, 0.06, CREAM, FIXED);
    box(out, 0, floor + 0.2, e * (end - 0.02), half, 0.2, 0.04, {1, 1, 1}, BODY);
    box(out, 0, floor + 0.75, e * (end + 0.02), 0.5, 0.2, 0.01, {0.2, 0.3, 0.55}, FIXED);
    box(out, 0, floor + 0.4, e * (end + 0.04), 0.12, 0.12, 0.02, LAMP, EMIT);
    for (int s : {-1, 1}) {
      box(out, s * (half + 0.18), floor - 0.25, e * (end + inner) / 2, 0.2, 0.04, (end - inner) / 2, WOOD, FIXED);
      box(out, s * 0.45, floor + 0.42, e * (end + inner) / 2, 0.32, 0.05, (end - inner) / 2 - 0.2, WOOD, FIXED);
      for (double z : {end - 0.15, inner + 0.15}) box(out, s * (half - 0.05), (floor + roofY) / 2, e * z, 0.04, (roofY - floor) / 2, 0.04, {0.9, 0.9, 0.86}, FIXED);
    }
    box(out, 0, floor + 0.45, e * (end + inner) / 2, 0.12, 0.45, (end - inner) / 2 - 0.15, WOOD, FIXED);
    box(out, 0.15, floor + 0.7, e * (end - 0.8), 0.04, 0.7, 0.04, BRASS, FIXED);
    box(out, 0, floor + 1.35, e * inner, half, 0.55, 0.05, CREAM, FIXED);
    box(out, 0, floor + 1.4, e * (inner + 0.01), 0.9, 0.36, 0.02, GLASS, FIXED);
  }
  // the saloon between the two open ends
  saloonShell(out, floor, half, -inner, inner);
  for (int s : {-1, 1}) {
    box(out, s * half, floor + 0.93, 0, 0.035, 0.05, inner, {0.32, 0.12, 0.1}, FIXED);               // the belt rail
    const double pitch = (2 * inner) / 4;
    for (int w = 0; w <= 4; w++) box(out, s * half, (floor + 0.98 + roofY - 0.1) / 2, -inner + w * pitch, 0.04, (roofY - 0.1 - floor - 0.98) / 2, 0.06, CREAM, FIXED);
    for (int w = 0; w < 4; w++) archWindow(out, s * half, -inner + (w + 0.5) * pitch, floor + 1.0, 0.95, pitch - 0.16, {0.36, 0.22, 0.13});
    box(out, s * half, roofY - 0.22, 0, 0.03, 0.12, inner, CREAM, FIXED);
  }
  // the roof, the clerestory, the lamps at both ends, the route boards
  archedRoof(out, -end - 0.25, end + 0.25, half + 0.14, roofY - 0.04, 0.34, 0.75, WOOD);
  box(out, 0, roofY + 0.42, 0, 0.5, 0.12, inner + 0.2, {0.62, 0.12, 0.1}, FIXED);
  for (int s : {-1, 1}) for (int k = 0; k < 4; k++) box(out, s * 0.51, roofY + 0.42, -inner + 0.4 + k * ((2 * inner - 0.8) / 3), 0.01, 0.07, 0.22, GLASS, FIXED);
  archedRoof(out, -inner - 0.3, inner + 0.3, 0.56, roofY + 0.54, 0.1, 0.3, WOOD);
  for (int e : {-1, 1}) prism(out, 0, e * (end - 0.25), roofY + 0.18, roofY + 0.36, 0.13, 10, LAMP, EMIT);
  cableTrucks(out, {end - 1.3, -end + 1.3});
}

// sf/trains.ts:402 — lofted-body helpers (plan, tipAt, band, cap, loft)
struct Stage { double h; std::vector<P2> pl; };
inline double spow(double v, double p) { return jsSign(v) * std::pow(std::fabs(v), p); }

// sf/trains.ts:413 plan(zB, zF, half, noseB, noseF, e, breaks = [], n = 12)
inline std::vector<P2> plan(double zB, double zF, double half, double noseB, double noseF, double e, std::vector<double> breaks = {}, int n = 12) {
  const double cF = zF - noseF;
  const double cB = zB + noseB;
  std::vector<double> side;   // [...new Set(breaks)].filter(...).sort(...)
  for (double z : breaks) if (z > cB + 1e-3 && z < cF - 1e-3) side.push_back(z);
  std::sort(side.begin(), side.end());
  side.erase(std::unique(side.begin(), side.end()), side.end());
  std::vector<P2> out;
  out.push_back({half, cB});
  for (double z : side) out.push_back({half, z});
  for (int i = 0; i <= n; i++) {
    const double t = (M_PI * i) / n;
    out.push_back({half * spow(jsCos(t), 2 / e), cF + noseF * spow(jsSin(t), 2 / e)});
  }
  for (auto it = side.rbegin(); it != side.rend(); ++it) out.push_back({-half, *it});
  for (int i = 0; i <= n; i++) {
    const double t = M_PI + (M_PI * i) / n;
    out.push_back({half * spow(jsCos(t), 2 / e), cB + noseB * spow(jsSin(t), 2 / e)});
  }
  return out;
}

// sf/trains.ts:441 tipAt(x, zF, half, noseF, e)
inline double tipAt(double x, double zF, double half, double noseF, double e) {
  return zF - noseF + noseF * std::pow(jsMax(0, 1 - std::pow(std::fabs(x / half), e)), 1 / e);
}

// sf/trains.ts:447 band(out, a, ya, b, yb, paint, tag = FIXED)
inline void band(MeshBuilder& out, const std::vector<P2>& a, double ya, const std::vector<P2>& b, double yb, const Paint& paint, double tag = FIXED) {
  const std::array<V2, 4> UV = UVQ;
  for (size_t i = 0; i + 1 < a.size(); i++) {
    const P2 p0 = a[i], p1 = a[i + 1], q0 = b[i], q1 = b[i + 1];
    if (jsHypot({p1.x - p0.x, p1.z - p0.z}) < 1e-4 && jsHypot({q1.x - q0.x, q1.z - q0.z}) < 1e-4) continue;
    const std::array<V3, 4> P = {{{p0.x, ya, p0.z}, {p1.x, ya, p1.z}, {q1.x, yb, q1.z}, {q0.x, yb, q0.z}}};
    // the normal from the diagonals (sound when one edge has shrunk to a point), turned outward
    const double d1[3] = {P[2][0] - P[0][0], P[2][1] - P[0][1], P[2][2] - P[0][2]};
    const double d2[3] = {P[3][0] - P[1][0], P[3][1] - P[1][1], P[3][2] - P[1][2]};
    V3 n = {d1[1] * d2[2] - d1[2] * d2[1], d1[2] * d2[0] - d1[0] * d2[2], d1[0] * d2[1] - d1[1] * d2[0]};
    const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
    n = {n[0] / l, n[1] / l, n[2] / l};
    const double mx = (P[0][0] + P[1][0] + P[2][0] + P[3][0]) / 4;
    const double mz = (P[0][2] + P[1][2] + P[2][2] + P[3][2]) / 4;
    const double outv = n[0] * mx + n[2] * mz;
    if (outv < -1e-4 || (std::fabs(outv) <= 1e-4 && n[1] < 0)) n = {-n[0], -n[1], -n[2]};
    const PaintV r = paint(mx, (ya + yb) / 2, mz);
    out.quad(P, n, UV, r.c, r.hasTag ? r.tag : tag);
  }
}

// sf/trains.ts:474 cap(out, a, y, up, colour, tag = FIXED): a fan from the centreline
inline void cap(MeshBuilder& out, const std::vector<P2>& a, double y, bool up, const Rgb& colour, double tag = FIXED) {
  double cz = 0;
  for (const P2& p : a) cz += p.z;
  cz /= a.size();
  for (size_t i = 0; i + 1 < a.size(); i++) {
    const V3 c = {0, y, cz};
    const V3 p = {a[i].x, y, a[i].z};
    const V3 q = {a[i + 1].x, y, a[i + 1].z};
    out.quad({{c, p, q, q}}, {0, up ? 1.0 : -1.0, 0}, UVQ, colour, tag);
  }
}

// sf/trains.ts:487 loft(out, stack, paint): a stack of bands, [height, plan] bottom up
inline void loft(MeshBuilder& out, const std::vector<Stage>& stack, const Paint& paint) {
  for (size_t i = 0; i + 1 < stack.size(); i++) band(out, stack[i].pl, stack[i].h, stack[i + 1].pl, stack[i + 1].h, paint);
}

// sf/trains.ts:494 — a PCC livery
struct Livery { Rgb lower, belt, upper, roof; const char* name; };
inline const std::vector<Livery>& PCC_LIVERIES() {
  static const std::vector<Livery> v = {
    {{0.14, 0.32, 0.22}, {0.84, 0.3, 0.14}, {0.9, 0.86, 0.72}, {0.88, 0.88, 0.84}, "Birmingham"},
    {{0.22, 0.4, 0.3}, {0.72, 0.15, 0.14}, {0.9, 0.87, 0.74}, {0.62, 0.64, 0.6}, "Muni wings"},
    {{0.9, 0.72, 0.18}, {0.2, 0.35, 0.22}, {0.9, 0.72, 0.18}, {0.3, 0.34, 0.3}, "Los Angeles"},
    {{0.2, 0.36, 0.3}, {0.9, 0.86, 0.74}, {0.9, 0.86, 0.74}, {0.72, 0.72, 0.68}, "Philadelphia"},
    {{0.66, 0.16, 0.14}, {0.9, 0.84, 0.66}, {0.9, 0.84, 0.66}, {0.56, 0.3, 0.26}, "Kansas City"},
    {{0.3, 0.44, 0.3}, {0.94, 0.6, 0.2}, {0.92, 0.9, 0.8}, {0.62, 0.64, 0.6}, "Chicago"},
  };
  return v;
}
const Rgb PCC_DOOR{0.2, 0.22, 0.24};
const PaintV PCC_SIGN{{0.98, 0.94, 0.8}, EMIT, true};

// sf/trains.ts:515 pcc(liv): the PCC streetcar (1946-52), 14.2 m
inline Build pcc(const Livery& liv) {
  return [liv](MeshBuilder& out) {
    const double L = 7.1;
    const double W = 1.32;
    const double NOSE = 1.55;
    const double E = 2.4;
    const double F = FIXED;
    auto bay = [&](int k) { return -L + 1.75 + k * 1.52; };
    std::vector<double> breaks;
    for (int k = 0; k < 8; k++) { breaks.push_back(bay(k) - 0.6); breaks.push_back(bay(k) + 0.6); }
    // `rake` pulls both ends in (the windscreen leaning back, the roof domed over the ends), keeping their inner edges
    auto P = [&](double half, double rake = 0) { return plan(-L + rake, L - rake, half, NOSE - rake, NOSE - rake, E, breaks); };
    auto inBay = [&](double z) -> int {
      for (int k = 0; k < 8; k++) if (std::fabs(z - bay(k)) < 0.6) return k;
      return -1;
    };
    auto end = [&](double z) { return std::fabs(z) > L - NOSE + 0.02; };
    auto door = [&](double x, double z) { return x > 0 && !end(z) && (inBay(z) == 7 || inBay(z) == 3); };
    auto body = [&](const Rgb& c) -> Paint {
      return [&, c](double x, double, double z) { return PaintV{door(x, z) ? PCC_DOOR : c, 0, false}; };
    };
    loft(out, {{0.42, P(W - 0.1)}, {0.82, P(W)}, {1.42, P(W)}}, body(liv.lower));
    loft(out, {{1.42, P(W)}, {1.58, P(W)}}, body(liv.belt));
    loft(out, {{1.58, P(W)}, {1.74, P(W)}}, body(liv.upper));
    // the window band: the side windows, and round the ends the windscreen in three panes between two posts
    loft(out, {{1.74, P(W)}, {2.4, P(W - 0.05, 0.16)}}, [&](double x, double, double z) {
      return PaintV{end(z) ? (std::fabs(std::fabs(x) - 0.48) < 0.05 ? liv.upper : GLASS) : inBay(z) >= 0 ? GLASS : liv.upper, 0, false};
    });
    // over it: the standee windows along the sides, the destination board lit over the windscreen
    loft(out, {{2.4, P(W - 0.05, 0.16)}, {2.46, P(W - 0.055, 0.18)}}, constP(liv.upper));
    loft(out, {{2.46, P(W - 0.055, 0.18)}, {2.58, P(W - 0.065, 0.2)}}, [&](double x, double, double z) {
      if (end(z)) return std::fabs(x) < 0.42 ? PCC_SIGN : PaintV{liv.upper, 0, false};
      return inBay(z) >= 0 && !door(x, z) ? PaintV{GLASS, 0, false} : PaintV{liv.upper, 0, false};
    });
    loft(out, {{2.58, P(W - 0.065, 0.2)}, {2.66, P(W - 0.07, 0.22)}}, constP(liv.upper));
    // the roof, domed across and down over the ends
    const std::vector<P2> top = P(W - 0.8, 0.9);
    loft(out, {{2.66, P(W - 0.07, 0.22)}, {2.74, P(W - 0.3, 0.4)}, {2.82, P(W - 0.55, 0.62)}, {2.87, top}}, constP(liv.roof));
    cap(out, top, 2.87, true, liv.roof);
    cap(out, P(W - 0.1), 0.42, false, DARK);
    for (int e : {-1, 1}) {
      box(out, 0, 1.0, e * (L - 0.01), 0.13, 0.13, 0.03, e > 0 ? LAMP : Rgb{0.9, 0.12, 0.08}, EMIT);   // the headlamp, the tail lamp
      box(out, 0, 0.62, e * (L + 0.04), 0.62, 0.06, 0.08, {0.55, 0.56, 0.58}, F);                   // the anti-climber
    }
    // the ventilator hatch, the trolley pole up from its base trailing back to the wire, its wheel; the retriever
    box(out, 0, 2.92, -1.8, 0.45, 0.07, 1.4, liv.roof, F);
    box(out, 0, 2.94, -L + 1.6, 0.2, 0.08, 0.28, DARK, F);
    strut(out, {0, 3.0, -L + 1.6}, {0, 5.55, -L - 5.6}, 0.05, 0.05, DARK, F);
    box(out, 0, 5.6, -L - 5.6, 0.03, 0.08, 0.08, {0.4, 0.4, 0.42}, F);
    box(out, 0, 1.3, -L - 0.08, 0.14, 0.14, 0.08, DARK, F);
    // the trucks, mostly under the skirt
    for (int e : {-1, 1}) {
      box(out, 0, 0.35, e * (L - 2.3), 1.0, 0.18, 1.1, DARK, F);
      for (double w : {-0.9, 0.9}) for (double x : {-0.72, 0.72}) trainWheel(out, x, 0.33, e * (L - 2.3) + w, 0.33, 0.06, {0.18, 0.18, 0.19});
    }
  };
}

// sf/trains.ts:566 peterWitt(out): the Milan Peter Witt tram (1928), 13.8 m
inline void peterWitt(MeshBuilder& out) {
  const double L = 6.9;
  const double W = 1.2;
  const double NOSE = 0.42;
  const double E = 2.2;
  const double F = FIXED;
  const Rgb ORANGE{0.9, 0.5, 0.12};
  const Rgb ROOF{0.36, 0.26, 0.2};
  auto bay = [&](int k) { return -L + 0.95 + k * 1.2; };
  std::vector<double> breaks;
  for (int k = 0; k < 11; k++) { breaks.push_back(bay(k) - 0.5); breaks.push_back(bay(k) + 0.5); }
  auto P = [&](double half, double rake = 0) { return plan(-L + rake, L - rake, half, NOSE - rake, NOSE - rake, E, breaks); };
  auto inBay = [&](double z) {
    for (int k = 0; k < 11; k++) if (std::fabs(z - bay(k)) < 0.5) return true;
    return false;
  };
  auto end = [&](double z) { return std::fabs(z) > L - NOSE + 0.02; };
  // the centre doors on the right: the middle bay
  auto door = [&](double x, double z) { return x > 0 && std::fabs(z - bay(5)) < 0.5; };
  loft(out, {{0.66, P(W - 0.05)}, {1.0, P(W)}, {1.8, P(W)}}, [&](double x, double, double z) { return PaintV{door(x, z) ? PCC_DOOR : ORANGE, 0, false}; });
  loft(out, {{1.8, P(W)}, {1.88, P(W)}}, [&](double x, double, double z) { return PaintV{door(x, z) ? PCC_DOOR : CREAM, 0, false}; });
  // the windows; at each end three, between two posts
  auto win = [&](double x, double z) -> Rgb { return end(z) ? (std::fabs(std::fabs(x) - 0.42) < 0.06 ? ORANGE : GLASS) : inBay(z) ? GLASS : ORANGE; };
  loft(out, {{1.88, P(W)}, {2.5, P(W)}}, [&](double x, double, double z) { return PaintV{win(x, z), 0, false}; });
  loft(out, {{2.5, P(W)}, {2.56, P(W)}}, constP(ORANGE));
  loft(out, {{2.56, P(W)}, {2.68, P(W)}}, [&](double x, double, double z) {
    if (end(z)) return std::fabs(x) < 0.45 ? PCC_SIGN : PaintV{ORANGE, 0, false};
    return PaintV{inBay(z) ? GLASS : ORANGE, 0, false};
  });
  loft(out, {{2.68, P(W)}, {2.72, P(W)}}, constP(ORANGE));
  // the roof: its eaves standing out a little, arched across, down over the ends
  const std::vector<P2> top = P(W - 0.55, 0.25);
  loft(out, {{2.72, P(W + 0.05)}, {2.77, P(W + 0.05)}, {2.86, P(W - 0.25, 0.12)}, {2.92, top}}, constP(ROOF));
  cap(out, top, 2.92, true, ROOF);
  cap(out, P(W - 0.05), 0.66, false, DARK);
  // the monitor along the crown, its little windows
  box(out, 0, 3.02, 0, 0.5, 0.1, L - 1.0, ROOF, F);
  for (int s : {-1, 1}) for (int k = 0; k < 8; k++) box(out, s * 0.505, 3.02, -L + 1.6 + k * 1.53, 0.01, 0.05, 0.4, GLASS, F);
  for (int e : {-1, 1}) {
    box(out, 0, 1.35, e * (tipAt(0, L, W, NOSE, E) - 0.01), 0.16, 0.16, 0.03, e > 0 ? LAMP : Rgb{0.9, 0.12, 0.08}, EMIT);
    box(out, 0, 0.74, e * (L + 0.06), 0.72, 0.07, 0.08, DARK, F);
  }
  strut(out, {0, 3.1, -L + 2.4}, {0, 5.55, -L - 4.6}, 0.05, 0.05, DARK, F);
  // the trucks, open to view
  for (int e : {-1, 1}) {
    box(out, 0, 0.45, e * (L - 2), 0.95, 0.2, 1.0, DARK, F);
    for (double w : {-0.8, 0.8}) for (double x : {-0.7, 0.7}) trainWheel(out, x, 0.38, e * (L - 2) + w, 0.36, 0.06, {0.18, 0.18, 0.19});
  }
}

// sf/trains.ts:632 muniLRV(out): the Muni Metro light-rail car (Siemens S200SF), 23 m, two coupled
inline void muniLRV(MeshBuilder& out) {
  const double L = 11.5;
  const double W = 1.33;
  const double NOSE = 1.0;
  const double E = 3.2;
  const double F = FIXED;
  const Rgb SILVER{0.84, 0.85, 0.87};
  const Rgb RED{0.78, 0.12, 0.14};
  const Rgb BAND{0.1, 0.11, 0.12};
  const std::vector<double> DOORS = {-8.2, -3.0, 3.0, 8.2};
  std::vector<double> breaks = {-0.25, 0.25};
  for (double z : DOORS) { breaks.push_back(z - 0.68); breaks.push_back(z + 0.68); }
  for (int k = 0; k < 18; k++) breaks.push_back(-L + 1.5 + k * 1.18);
  auto P = [&](double half, double rake = 0) { return plan(-L + rake, L - rake, half, NOSE - rake, NOSE - rake, E, breaks); };
  auto door = [&](double z) { for (double d : DOORS) if (std::fabs(z - d) < 0.68) return true; return false; };
  auto end = [&](double z) { return std::fabs(z) > L - NOSE + 0.02; };
  auto joint = [&](double z) { return std::fabs(z) < 0.25; };
  auto paint = [&](const Rgb& c) -> Paint {
    return [&, c](double, double, double z) { return PaintV{joint(z) ? BAND : door(z) ? Rgb{0.62, 0.64, 0.67} : c, 0, false}; };
  };
  loft(out, {{0.4, P(W - 0.08)}, {0.72, P(W)}}, [&](double, double, double z) { return PaintV{joint(z) ? BAND : Rgb{0.32, 0.33, 0.35}, 0, false}; });
  loft(out, {{0.72, P(W)}, {0.95, P(W)}}, paint(RED));
  loft(out, {{0.95, P(W)}, {1.42, P(W)}}, paint(SILVER));
  // the window band, dark right round: the windows in it, the doors' glass, and the cab's windscreen raked back
  loft(out, {{1.42, P(W)}, {2.42, P(W - 0.05, 0.62)}}, [&](double x, double, double z) {
    Rgb c = joint(z) ? BAND : end(z) ? (std::fabs(x) < W - 0.12 ? GLASS : BAND) : door(z) ? GLASS : GLASS;
    return PaintV{c, 0, false};
  });
  loft(out, {{2.42, P(W - 0.05, 0.62)}, {2.6, P(W - 0.06, 0.66)}}, [&](double x, double, double z) {
    if (joint(z)) return PaintV{BAND, 0, false};
    if (end(z)) return std::fabs(x) < 0.55 ? PaintV{{1, 0.62, 0.18}, EMIT, true} : PaintV{BAND, 0, false};
    return PaintV{SILVER, 0, false};
  });
  const std::vector<P2> top = P(W - 0.75, 0.9);
  loft(out, {{2.6, P(W - 0.06, 0.66)}, {2.78, P(W - 0.1, 0.7)}, {2.9, P(W - 0.4, 0.8)}, {2.96, top}}, paint(SILVER));
  cap(out, top, 2.96, true, SILVER);
  cap(out, P(W - 0.08), 0.4, false, DARK);
  // the window posts: the band's glass split into panes
  for (int s : {-1, 1}) for (int k = 0; k < 18; k++) {
    const double z = -L + 1.5 + k * 1.18;
    if (!door(z) && !joint(z) && !end(z)) box(out, s * (W - 0.01), 1.92, z, 0.02, 0.48, 0.04, BAND, F);
  }
  for (int e : {-1, 1}) {
    const Rgb lamp = e > 0 ? LAMP : Rgb{0.9, 0.12, 0.08};
    for (double x : {-0.85, 0.85}) box(out, x, 1.12, e * (tipAt(x, L, W, NOSE, E) - 0.01), 0.14, 0.07, 0.03, lamp, EMIT);
    box(out, 0, 0.75, e * (L + 0.1), 0.2, 0.12, 0.14, DARK, F);                              // the coupler
  }
  // the roof's equipment pods, and the pantograph: a single arm up from its base, its knee forward, the head bar across under the wire
  for (double z : {-6.5, 6.5}) box(out, 0, 3.06, z, 0.72, 0.1, 2.2, {0.7, 0.71, 0.73}, F);
  box(out, 0, 3.02, 2.6, 0.5, 0.06, 0.6, DARK, F);
  strut(out, {0, 3.08, 2.3}, {0, 4.35, 4.0}, 0.06, 0.06, DARK, F);
  strut(out, {0, 4.35, 4.0}, {0, 5.48, 2.6}, 0.04, 0.04, DARK, F);
  box(out, 0, 5.5, 2.6, 0.8, 0.03, 0.06, DARK, F);
  // the trucks under the skirt: one under each cab, one under the joint
  for (double z : {-L + 2.6, 0.0, L - 2.6}) {
    box(out, 0, 0.36, z, 0.95, 0.16, 1.1, DARK, F);
    for (double w : {-0.85, 0.85}) for (double x : {-0.72, 0.72}) trainWheel(out, x, 0.33, z + w, 0.33, 0.06, {0.18, 0.18, 0.19});
  }
}

// sf/trains.ts:690 kiss(cab): Caltrain's Stadler KISS, 26 m a car; the cab car's nose long and raked
inline Build kiss(bool cab) {
  return [cab](MeshBuilder& out) {
    const Rgb CT_WHITE{0.9, 0.91, 0.92}, CT_RED{0.74, 0.1, 0.13}, CT_GREY{0.36, 0.37, 0.4};
    const double L = 13;
    const double W = 1.42;
    const double NOSE_F = cab ? 3.2 : 0.3;
    const double NOSE_B = 0.3;
    const double F = FIXED;
    const std::vector<double> DOORS = {-9.6, 9.6};
    std::vector<double> breaks;
    for (double z : DOORS) { breaks.push_back(z - 0.7); breaks.push_back(z + 0.7); }
    for (int k = 0; k < 9; k++) { breaks.push_back(-7.4 + k * 1.85 - 0.75); breaks.push_back(-7.4 + k * 1.85 + 0.75); }
    auto P = [&](double half, double rakeF = 0, double rakeB = 0) { return plan(-L + rakeB, L - rakeF, half, NOSE_B - rakeB, NOSE_F - rakeF, cab ? 2.4 : 4, breaks); };
    auto door = [&](double z) { for (double d : DOORS) if (std::fabs(z - d) < 0.7) return true; return false; };
    auto deck = [&](double z) { return std::fabs(z) < 8.2 && !door(z) && std::fmod(std::fmod(z + 7.4 + 0.925, 1.85) + 1.85, 1.85) < 1.5; };
    auto nose = [&](double z) { return cab && z > L - NOSE_F + 0.02; };
    auto ends = [&](double z) { return std::fabs(z) > 10.4; };
    // the nose slopes back as it rises: at each height, how far its tip has come in
    auto r = [&](double k) { return cab ? k : 0.0; };
    auto rb = [&](double k) { return jsMin(k, 0.25); };
    loft(out, {{0.45, P(W - 0.1)}, {0.9, P(W)}}, [&](double, double, double z) { return PaintV{nose(z) ? CT_RED : CT_GREY, 0, false}; });
    loft(out, {{0.9, P(W)}, {1.2, P(W)}}, [&](double, double, double z) { return PaintV{(door(z) || nose(z)) ? CT_RED : CT_RED, 0, false}; });
    loft(out, {{1.2, P(W)}, {1.35, P(W)}}, [&](double, double, double z) { return PaintV{(door(z) || nose(z)) ? CT_RED : CT_WHITE, 0, false}; });
    // the lower deck's windows (the low floor between the trucks; over them, the ends' mid-level windows)
    loft(out, {{1.35, P(W)}, {2.2, P(W, r(0.15))}}, [&](double, double, double z) {
      Rgb c = nose(z) ? CT_RED : door(z) ? GLASS : deck(z) ? GLASS : CT_WHITE;
      return PaintV{c, 0, false};
    });
    loft(out, {{2.2, P(W, r(0.15))}, {2.6, P(W - 0.02, r(0.35))}}, [&](double, double, double z) {
      Rgb c = nose(z) ? CT_RED : door(z) ? CT_RED : ends(z) ? GLASS : CT_WHITE;
      return PaintV{c, 0, false};
    });
    // the upper deck's windows; on the cab, the windscreen wrapping round the raked nose
    loft(out, {{2.6, P(W - 0.02, r(0.35))}, {3.55, P(W - 0.1, r(1.5), rb(0.1))}}, [&](double x, double, double z) {
      Rgb c = nose(z) ? (std::fabs(x) < W - 0.25 ? GLASS : CT_RED) : deck(z) ? GLASS : ends(z) ? CT_WHITE : CT_WHITE;
      return PaintV{c, 0, false};
    });
    loft(out, {{3.55, P(W - 0.1, r(1.5), rb(0.1))}, {3.85, P(W - 0.18, r(2.2), rb(0.15))}}, [&](double x, double, double z) {
      if (nose(z)) return std::fabs(x) < 0.5 ? PaintV{{1, 0.62, 0.18}, EMIT, true} : PaintV{CT_RED, 0, false};
      return PaintV{CT_WHITE, 0, false};
    });
    const std::vector<P2> top = P(W - 0.8, r(2.85), rb(0.25));
    loft(out, {{3.85, P(W - 0.18, r(2.2), rb(0.15))}, {4.1, P(W - 0.42, r(2.6), rb(0.2))}, {4.25, top}}, constP(CT_WHITE));
    cap(out, top, 4.25, true, CT_WHITE);
    cap(out, P(W - 0.1), 0.45, false, DARK);
    if (cab) {
      for (double x : {-0.9, 0.9}) box(out, x, 1.05, tipAt(x, L, W, NOSE_F, 2.4) - 0.01, 0.16, 0.08, 0.03, LAMP, EMIT);
      box(out, 0, 0.6, L + 0.05, 0.6, 0.1, 0.1, DARK, F);
      // the pantograph, on the cab car's roof
      box(out, 0, 4.3, 3.0, 0.5, 0.05, 0.6, DARK, F);
      strut(out, {0, 4.35, 2.7}, {0, 5.1, 4.2}, 0.06, 0.06, DARK, F);
      strut(out, {0, 5.1, 4.2}, {0, 5.85, 3.0}, 0.04, 0.04, DARK, F);
      box(out, 0, 5.87, 3.0, 0.8, 0.03, 0.06, DARK, F);
    }
    // the gangway bellows at the square ends
    if (cab) box(out, 0, 2.4, -1 * (L + 0.05), 0.75, 1.3, 0.08, DARK, F);
    else for (int e : {-1, 1}) box(out, 0, 2.4, e * (L + 0.05), 0.75, 1.3, 0.08, DARK, F);
    for (double z : {-L + 2.4, L - 2.4}) {
      box(out, 0, 0.4, z, 1.0, 0.16, 1.2, DARK, F);
      for (double w : {-0.95, 0.95}) for (double x : {-0.72, 0.72}) trainWheel(out, x, 0.42, z + w, 0.42, 0.06, {0.18, 0.18, 0.19});
    }
  };
}

// sf/trains.ts:735 gondolaCabin(out): Salesforce Park's gondola, one glass cabin, 21 m track
inline void gondolaCabin(MeshBuilder& out) {
  const double F = FIXED;
  const Rgb WHITE{0.94, 0.94, 0.92};
  const Rgb PALE{0.62, 0.74, 0.78};
  box(out, 0, 1.9, 0, 1.9, 1.5, 2.5, PALE, F);
  box(out, 0, 0.32, 0, 2.05, 0.2, 2.65, WHITE, F);
  box(out, 0, 3.5, 0, 2.05, 0.2, 2.65, WHITE, F);
  for (int s : {-1, 1}) for (int u : {-1, 1}) box(out, s * 1.95, 1.9, u * 2.55, 0.12, 1.5, 0.12, WHITE, F);
  // the carriage under it, on the rails
  box(out, 0, 0.0, 0, 1.6, 0.18, 2.2, {0.5, 0.52, 0.54}, F);
  // riders inside
  const struct { double x, z; int k; } riders[3] = {{-0.9, 1.2, 1}, {0.8, -0.4, 4}, {-0.5, -1.4, 6}};
  for (const auto& rd : riders) rider(out, rd.x, 0.5, rd.z, rd.k, true);
}

}  // namespace bart_trains

}  // namespace geo
