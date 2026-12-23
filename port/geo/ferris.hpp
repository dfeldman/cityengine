// ferris.hpp — src/render/sf/ferris.ts: the turning part of a Ferris wheel (the trussed rims, spokes, LED strips, hub), its capsule gondolas / traditional cabins,
// the standing legs of a wheel with no landmark, and the pose of every piece for an angle. Line-by-line port, TS names kept, `// ferris.ts:N` tags.
// The Babylon tail (Mesh, cartoonMaterial, thin instances) is the caller's (godot/src/ferris_port.cpp). Boarding (views / boarded / askOff / cameraAboard) is the
// transit sim's and is not ported: the game is hands-off, the wheel only turns.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "landmarks/models.hpp"

namespace geo {
namespace ferris {

// ferris.ts:29 WheelSpec (style: 'capsule' (SkyStar) or 'traditional' (Roue de Paris))
struct WheelSpec {
  std::string id, name;
  double lat = 0, lon = 0, heading = 0, hub = 0, rim = 0;
  int count = 0;
  double turn = 0;  // one turn, seconds
  bool traditional = false;
  bool legs = false;
};
inline const WheelSpec SKYSTAR{"skystar", "SkyStar wheel", 37.80873, -122.413413, M_PI, 25.8, 18, 36, 150, false, false};                    // ferris.ts:50
inline const WheelSpec ROUE_DE_PARIS{"roue", "Grande Roue de Paris", 48.86568, 2.32270, M_PI * 1.5, 31, 25, 42, 180, true, true};            // ferris.ts:56
inline constexpr double PIVOT_OUT = 3.4;    // ferris.ts:62
inline constexpr double ZR_TRAD = 1.9;      // ferris.ts:64
inline double pivotOf(const WheelSpec& W) { return W.rim + (W.traditional ? 0 : PIVOT_OUT); }  // ferris.ts:65
TUNE(double, DECK_Y, 1.2);       // ferris.ts:67 DECK.y

namespace detail {
inline const Rgb WHITE{0.93, 0.93, 0.92}, STEELW{0.86, 0.87, 0.88}, LED{1.0, 0.18, 0.22}, GLASS_C{0.22, 0.27, 0.32}, DARK{0.18, 0.19, 0.2};  // ferris.ts:72-73

/** ferris.ts:76 a square bar from a to b, `w` thick */
inline void bar(MeshBuilder& out, const V3& a, const V3& b, double w, const Rgb& c, double tag) {
  const double d0 = b[0] - a[0], d1 = b[1] - a[1], d2 = b[2] - a[2];
  double L = std::sqrt(d0 * d0 + d1 * d1 + d2 * d2); if (L == 0) L = 1;
  const V3 f{d0 / L, d1 / L, d2 / L};
  const V3 ref = std::fabs(f[2]) > 0.9 ? V3{1, 0, 0} : V3{0, 0, 1};
  V3 s{f[1] * ref[2] - f[2] * ref[1], f[2] * ref[0] - f[0] * ref[2], f[0] * ref[1] - f[1] * ref[0]};
  double sl = std::sqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]); if (sl == 0) sl = 1;
  s = {s[0] / sl, s[1] / sl, s[2] / sl};
  const V3 t{f[1] * s[2] - f[2] * s[1], f[2] * s[0] - f[0] * s[2], f[0] * s[1] - f[1] * s[0]};
  const double h = w / 2;
  auto P = [&](const V3& p, double i, double j) -> V3 { return {p[0] + (s[0] * i + t[0] * j) * h, p[1] + (s[1] * i + t[1] * j) * h, p[2] + (s[2] * i + t[2] * j) * h}; };
  struct Side { double i0, j0, i1, j1; V3 n; };
  const Side sides[4] = {{1, -1, 1, 1, s}, {-1, 1, -1, -1, {-s[0], -s[1], -s[2]}}, {1, 1, -1, 1, t}, {-1, -1, 1, -1, {-t[0], -t[1], -t[2]}}};
  for (const Side& sd : sides) out.quad({{P(a, sd.i0, sd.j0), P(b, sd.i0, sd.j0), P(b, sd.i1, sd.j1), P(a, sd.i1, sd.j1)}}, sd.n, UVQ, c, tag);
}
}  // namespace detail

/** ferris.ts:99 the turning part, in the wheel's frame with the hub at the origin */
inline MeshBuilder wheelMesh(const WheelSpec& W) {
  using namespace detail;
  MeshBuilder out;
  const double PIVOT = pivotOf(W);
  const bool TRAD = W.traditional;
  const double MT = surfaceTag("metal");
  const double R = W.rim; const int N = W.count, SEG = N * 2;
  auto at = [](double a, double r, double z) -> V3 { return {std::cos(a) * r, std::sin(a) * r, z}; };
  const double ZR = TRAD ? ZR_TRAD : 1.3;
  const double RI = R - 1.7;
  for (int i = 0; i < SEG; i++) {
    const double a0 = ((double)i / SEG) * M_PI * 2, a1 = ((double)(i + 1) / SEG) * M_PI * 2;
    for (double z : {-ZR, ZR}) {
      bar(out, at(a0, R, z), at(a1, R, z), 0.36, WHITE, MT);
      bar(out, at(a0, RI, z * 0.75), at(a1, RI, z * 0.75), 0.22, WHITE, MT);
      bar(out, at(a0, R + 0.24, z), at(a1, R + 0.24, z), 0.2, LED, EMIT);
      bar(out, at(a0, RI - 0.16, z * 0.75), at(a1, RI - 0.16, z * 0.75), 0.14, LED, EMIT);
      bar(out, at(a0, R, z), at(a1, RI, z * 0.75), 0.1, STEELW, MT);
    }
  }
  for (int i = 0; i < N; i++) {
    const double a = ((double)i / N) * M_PI * 2;
    bar(out, at(a, R, -ZR), at(a, R, ZR), 0.22, WHITE, MT);
    if (TRAD) {
      for (double z : {-ZR, ZR}) {
        const double sg = z < 0 ? -1.0 : 1.0;
        bar(out, at(a, RI, z * 0.75), at(a, R, z), 0.14, WHITE, MT);
        for (double da : {-0.05, 0.05}) bar(out, at(a, 1.6, sg * 2.6), at(a + da, RI, z * 0.75), 0.16, WHITE, MT);
        if (i % 2 == 0) bar(out, at(a, 1.9, sg * 2.62), at(a, RI - 0.2, z * 0.75 + sg * 0.12), 0.1, LED, EMIT);
      }
      continue;
    }
    bar(out, at(a, RI, -ZR * 0.75), at(a, RI, ZR * 0.75), 0.14, WHITE, MT);
    for (double z : {-ZR, ZR}) bar(out, at(a, RI, z * 0.75), at(a, R, z), 0.14, WHITE, MT);
    const double zhs[2][2] = {{-2.6, ZR}, {2.6, -ZR}};
    for (const auto& zz : zhs) bar(out, at(a + (zz[0] > 0 ? 0.04 : -0.04), 1.6, zz[0]), at(a, RI, zz[1] * 0.75), 0.07, STEELW, MT);
    if (i % 2 == 0) bar(out, at(a, 1.9, 0), at(a, RI - 0.2, 0), 0.13, LED, EMIT);
    bar(out, at(a, R, -ZR * 0.6), at(a, PIVOT, 0), 0.14, WHITE, MT);
    bar(out, at(a, R, ZR * 0.6), at(a, PIVOT, 0), 0.14, WHITE, MT);
  }
  for (int i = 0; i < 24; i++) {
    const double a0 = ((double)i / 24) * M_PI * 2, a1 = ((double)(i + 1) / 24) * M_PI * 2;
    out.quad({{at(a0, 1.2, -2.8), at(a1, 1.2, -2.8), at(a1, 1.2, 2.8), at(a0, 1.2, 2.8)}}, {std::cos((a0 + a1) / 2), std::sin((a0 + a1) / 2), 0}, UVQ, WHITE, MT);
    for (double z : {-2.6, 2.6}) {
      const double sg = z < 0 ? -1.0 : 1.0;
      out.quad({{at(a0, 0.3, z), at(a1, 0.3, z), at(a1, 1.9, z), at(a0, 1.9, z)}}, {0, 0, sg}, UVQ, WHITE, MT);
      out.quad({{at(a0, 1.9, z + 0.12 * sg), at(a1, 1.9, z + 0.12 * sg), at(a1, 1.92, z), at(a0, 1.92, z)}}, {0, 0, sg}, UVQ, LED, EMIT);
    }
    out.quad({{at(a0, 0, 2.85), at(a1, 0, 2.85), at(a1, 1.2, 2.85), at(a0, 1.2, 2.85)}}, {0, 0, 1}, UVQ, i % 2 ? LED : WHITE, i % 2 ? EMIT : MT);
    out.quad({{at(a0, 0, -2.85), at(a1, 0, -2.85), at(a1, 1.2, -2.85), at(a0, 1.2, -2.85)}}, {0, 0, -1}, UVQ, i % 2 ? LED : WHITE, i % 2 ? EMIT : MT);
  }
  return out;
}

/** ferris.ts:150 a traditional wheel's cabin, hung from its axle between the rims */
inline MeshBuilder cabinMesh() {
  using namespace detail;
  MeshBuilder out;
  const double MT = surfaceTag("metal"), GL = surfaceTag("glass");
  const Rgb CREAM{0.92, 0.88, 0.78}, RED{0.62, 0.1, 0.12};
  const double RX = 1.05, RZ = 0.85, top = -1.0, bot = -3.15, sill = -2.3, eave = -1.2;
  std::vector<std::array<double, 2>> plan;
  for (int k = 0; k < 8; k++) { const double a = (k + 0.5) / 8 * M_PI * 2; plan.push_back({std::cos(a) * RX, std::sin(a) * RZ}); }
  auto band = [&](double y0, double y1, double k0, double k1, const Rgb& c, double tag) {
    for (int i = 0; i < 8; i++) {
      const auto& A = plan[i]; const auto& B = plan[(i + 1) % 8];
      const double ax = A[0], az = A[1], bx = B[0], bz = B[1];
      out.quad({{{bx * k0, y0, bz * k0}, {ax * k0, y0, az * k0}, {ax * k1, y1, az * k1}, {bx * k1, y1, bz * k1}}}, {-(az - bz), 0, -(bx - ax)}, UVQ, c, tag);
    }
  };
  band(bot, sill, 0.9, 1, CREAM, MT);
  band(sill, eave, 1, 1, GLASS_C, GL);
  band(eave, top, 1.08, 0.5, RED, MT);
  for (int i = 1; i + 1 < 8; i++)
    out.quad({{{plan[0][0] * 0.9, bot, plan[0][1] * 0.9}, {plan[i][0] * 0.9, bot, plan[i][1] * 0.9}, {plan[i + 1][0] * 0.9, bot, plan[i + 1][1] * 0.9}, {plan[i + 1][0] * 0.9, bot, plan[i + 1][1] * 0.9}}}, {0, -1, 0}, UVQ, DARK, MT);
  for (const auto& p : plan) bar(out, {p[0], sill, p[1]}, {p[0], eave, p[1]}, 0.06, CREAM, MT);
  bar(out, {0, top, 0}, {0, 0, 0}, 0.12, DARK, MT);
  bar(out, {0, 0, -ZR_TRAD}, {0, 0, ZR_TRAD}, 0.14, DARK, MT);
  return out;
}

/** ferris.ts:181 one capsule gondola, its pivot at the origin */
inline MeshBuilder gondolaMesh() {
  using namespace detail;
  MeshBuilder out;
  const double MT = surfaceTag("metal"), GL = surfaceTag("glass");
  const double W = 1.1, D = 0.95, top = -0.75, bot = -3.15, gl0 = -2.45, gl1 = -1.15;
  std::vector<std::array<double, 2>> plan;
  const double CR = 0.45;
  const double corners[4][3] = {{W - CR, D - CR, 0}, {-(W - CR), D - CR, M_PI / 2}, {-(W - CR), -(D - CR), M_PI}, {W - CR, -(D - CR), M_PI * 1.5}};
  for (const auto& c : corners) for (int k = 0; k <= 3; k++) { const double a = c[2] + ((double)k / 3) * M_PI / 2; plan.push_back({c[0] + std::cos(a) * CR, c[1] + std::sin(a) * CR}); }
  struct Band { double y0, y1, k0, k1; Rgb c; double tag; };
  const Band bands[5] = {
    {bot, bot + 0.35, 0.82, 0.96, WHITE, MT}, {bot + 0.35, gl0, 0.96, 1, WHITE, MT}, {gl0, gl1, 1, 1, GLASS_C, GL},
    {gl1, top - 0.35, 1, 0.97, WHITE, MT}, {top - 0.35, top, 0.97, 0.8, WHITE, MT},
  };
  const size_t n = plan.size();
  for (const Band& b : bands) {
    for (size_t i = 0; i < n; i++) {
      const auto& A = plan[i]; const auto& B = plan[(i + 1) % n];
      const double ax = A[0], az = A[1], bx = B[0], bz = B[1];
      const double nx = az - bz, nz = bx - ax;
      out.quad({{{bx * b.k0, b.y0, bz * b.k0}, {ax * b.k0, b.y0, az * b.k0}, {ax * b.k1, b.y1, az * b.k1}, {bx * b.k1, b.y1, bz * b.k1}}}, {-nx, 0, -nz}, UVQ, b.c, b.tag);
    }
  }
  struct Cap { double y, k; Rgb c; double n; };
  const Cap caps[2] = {{bot, 0.82, DARK, -1}, {top, 0.8, WHITE, 1}};
  for (const Cap& cp : caps)
    for (size_t i = 1; i + 1 < n; i++)
      out.quad({{{plan[0][0] * cp.k, cp.y, plan[0][1] * cp.k}, {plan[i][0] * cp.k, cp.y, plan[i][1] * cp.k}, {plan[i + 1][0] * cp.k, cp.y, plan[i + 1][1] * cp.k}, {plan[i + 1][0] * cp.k, cp.y, plan[i + 1][1] * cp.k}}}, {0, cp.n, 0}, UVQ, cp.c, MT);
  for (double s : {-1.0, 1.0}) bar(out, {s * 0.35, 0, 0}, {s * 0.7, top + 0.05, 0}, 0.1, WHITE, MT);
  bar(out, {-0.4, 0, -0.2}, {-0.4, 0, 0.2}, 0.12, DARK, MT);
  box(out, 0, (gl0 + gl1) / 2 - 0.1, -D - 0.005, 0.42, (gl1 - gl0) / 2 + 0.55, 0.02, STEELW, MT);
  box(out, 0, gl1 + 0.18, -D - 0.02, 0.18, 0.1, 0.01, LED, EMIT);
  return out;
}

/** ferris.ts:243 standing legs for a wheel that has no landmark of its own */
inline MeshBuilder legsMesh(const WheelSpec& W) {
  using namespace detail;
  MeshBuilder out;
  const double MT = surfaceTag("metal");
  const double H = W.hub, SPLAY = W.hub * 0.42, ZL = 3.4, ZF = 7;
  for (double zs : {-1.0, 1.0}) {
    const V3 top{0, H, zs * ZL};
    for (double xs : {-1.0, 1.0}) bar(out, {xs * SPLAY, 0, zs * ZF}, top, 0.9, STEELW, MT);
    for (double f : {0.35, 0.65}) bar(out, {-SPLAY * (1 - f), H * f, zs * (ZF - (ZF - ZL) * f)}, {SPLAY * (1 - f), H * f, zs * (ZF - (ZF - ZL) * f)}, 0.4, STEELW, MT);
    for (double xs : {-1.0, 1.0}) box(out, xs * SPLAY, 0.4, zs * ZF, 0.8, 0.4, 0.8, DARK, MT);
  }
  bar(out, {0, H, -ZL - 0.5}, {0, H, ZL + 0.5}, 1.0, WHITE, MT);
  box(out, 0, DECK_Y / 2, -6, 6, DECK_Y / 2, 3, DARK, MT);
  return out;
}

/** The wheel's turn: ferris.ts:306 update(dt) and :290 toWorld/pivot, as plain numbers (Babylon row-vector frame; the Godot side applies yaw / roll). */
struct Wheel {
  WheelSpec W; double bx = 0, by = 0, bz = 0;  // base: the hub's place in the city and the ground there
  double angle = 0;                            // the wheel's turn, radians
  double face() const { return W.heading; }
  double yaw() const { return W.heading + M_PI; }
  V3 toWorld(double lx, double ly, double lz) const {  // ferris.ts:290
    const double c = std::cos(yaw()), s = std::sin(yaw());
    return {bx + lx * c + lz * s, by + W.hub + ly, bz - lx * s + lz * c};
  }
  V3 pivot(int i) const {  // ferris.ts:299 where gondola i's pivot is now
    const double a = angle + ((double)i / W.count) * M_PI * 2;
    return toWorld(std::cos(a) * pivotOf(W), std::sin(a) * pivotOf(W), 0);
  }
  /** gondola i's sway about the axle, radians (ferris.ts:318 RotationZ(0.03 sin(2a + i))) */
  double sway(int i) const { const double a = angle + ((double)i / W.count) * M_PI * 2; return 0.03 * std::sin(a * 2 + i); }
  void update(double dt) { const double w = (M_PI * 2) / W.turn; angle = std::fmod(angle + w * dt, M_PI * 2); }  // ferris.ts:307
};

}  // namespace ferris
}  // namespace geo
