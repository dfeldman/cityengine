// lmT17: sf/sea-lions.ts (seaLionFloats). Line-by-line; `// sea-lions.ts:N`. File-local names in geo::sf_lmt17_sealions_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "sf_lmt17_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt17_sealions_ts {

constexpr double FLOAT_L = 5.0, FLOAT_W = 3.4, FLOAT_GAP_X = 1.3, FLOAT_GAP_Z = 1.9, FLOAT_TOP = 0.32;  // :11
const Rgb FLOAT_DECK{0.4, 0.38, 0.35}, FLOAT_SIDE{0.27, 0.26, 0.24};
constexpr double FLOAT_EMPTY = 0.12, DENSITY = 1.0;
constexpr int MAX_TRIES = 140;
constexpr double BODY_R = 0.22, STACK = 0.45, STACK_Y = 0.26, CLUSTER_JITTER = 0.45, RANDOM_YAW = 0.22;
constexpr int SWIMMERS = 8, SIDES = 8;
constexpr double LEN[2] = {1.6, 2.0};
constexpr double BULL = 0.14, BULL_SCALE = 1.22, P_BANANA = 0.28, P_PROPPED = 0.17, BELLY_SHADE = 0.5, BACK_SHADE = 1.08;
constexpr int NST = 10;
constexpr double ST_T[NST] = {0, 0.07, 0.22, 0.42, 0.58, 0.7, 0.79, 0.86, 0.93, 1};
constexpr double ST_RX[NST] = {0.04, 0.14, 0.26, 0.33, 0.34, 0.27, 0.15, 0.135, 0.08, 0.028};
constexpr double ST_RY[NST] = {0.03, 0.1, 0.19, 0.25, 0.26, 0.22, 0.14, 0.12, 0.068, 0.026};
constexpr double PITCH_FLAT[NST] = {-0.1, -0.05, 0, 0, 0, 0.05, 0.15, 0.08, -0.05, -0.12};
constexpr double PITCH_BANANA[NST] = {-0.65, -0.5, -0.25, 0, 0.12, 0.35, 0.55, 0.35, 0.1, 0};
constexpr double PITCH_PROPPED[NST] = {-0.2, -0.12, 0, 0.25, 0.85, 1.15, 1.05, 0.45, 0.05, -0.1};
inline const std::array<Rgb, 7> COATS = {{{0.64, 0.52, 0.38}, {0.56, 0.43, 0.3}, {0.5, 0.37, 0.24}, {0.4, 0.29, 0.19}, {0.3, 0.22, 0.15}, {0.2, 0.15, 0.11}, {0.13, 0.1, 0.08}}};
const Rgb SWIM_COAT{0.12, 0.1, 0.08};

inline double hash(double i, double k) {  // :60
  const double s = sf_lmt17_common::sinJs(i * 12.9898 + k * 78.233) * 43758.5453;
  return s - std::floor(s);
}

// :63 raw mesh helpers; every vertex here is HIDE
inline uint32_t vtx(MeshBuilder& out, const V3& p, const V3& n, const Rgb& c) {
  const double HIDE = surfaceTag("hide");
  const uint32_t i = (uint32_t)(out.positions.size() / 3);
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  out.positions.insert(out.positions.end(), {p[0], p[1], p[2]});
  out.normals.insert(out.normals.end(), {n[0] / l, n[1] / l, n[2] / l});
  out.uvs.insert(out.uvs.end(), {0, 0});
  out.colors.insert(out.colors.end(), {c[0], c[1], c[2], HIDE});
  return i;
}
inline void tri(MeshBuilder& out, uint32_t a, uint32_t b, uint32_t c) {  // :72
  const auto& P = out.positions;
  const auto& N = out.normals;
  const double ax = P[b * 3] - P[a * 3], ay = P[b * 3 + 1] - P[a * 3 + 1], az = P[b * 3 + 2] - P[a * 3 + 2];
  const double bx = P[c * 3] - P[a * 3], by = P[c * 3 + 1] - P[a * 3 + 1], bz = P[c * 3 + 2] - P[a * 3 + 2];
  const double nx = N[a * 3] + N[b * 3] + N[c * 3], ny = N[a * 3 + 1] + N[b * 3 + 1] + N[c * 3 + 1], nz = N[a * 3 + 2] + N[b * 3 + 2] + N[c * 3 + 2];
  if ((ay * bz - az * by) * nx + (az * bx - ax * bz) * ny + (ax * by - ay * bx) * nz > 0) out.indices.insert(out.indices.end(), {a, c, b});
  else out.indices.insert(out.indices.end(), {a, b, c});
}
inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 add(const V3& a, const V3& b, double s = 1) { return {a[0] + b[0] * s, a[1] + b[1] * s, a[2] + b[2] * s}; }
inline V3 norm(const V3& a) { const double l = jsOr1(jsHypot({a[0], a[1], a[2]})); return {a[0] / l, a[1] / l, a[2] / l}; }
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline Rgb shade(const Rgb& c, double k) { return {c[0] * k, c[1] * k, c[2] * k}; }

// :88
inline void loft(MeshBuilder& out, const std::vector<V3>& spine, const std::vector<double>& rx, const std::vector<double>& ry, const Rgb& coat) {
  const int n = (int)spine.size();
  std::vector<std::vector<uint32_t>> rings;
  for (int i = 0; i < n; i++) {
    const V3 t = norm(sub(spine[std::min(n - 1, i + 1)], spine[std::max(0, i - 1)]));
    const V3 w = std::fabs(t[1]) > 0.97 ? V3{1, 0, 0} : norm(cross(t, {0, 1, 0}));
    const V3 up = norm(cross(w, t));
    std::vector<uint32_t> ring;
    for (int j = 0; j < SIDES; j++) {
      const double a = ((double)j / SIDES) * M_PI * 2;
      const double c = jsCos(a), s = jsSin(a);
      const V3 p = add(add(spine[i], w, c * rx[i]), up, s * ry[i]);
      const V3 nn = add(add({0, 0, 0}, w, c / rx[i]), up, s / ry[i]);
      ring.push_back(vtx(out, p, nn, shade(coat, BELLY_SHADE + (BACK_SHADE - BELLY_SHADE) * (s + 1) / 2)));
    }
    rings.push_back(ring);
  }
  for (int i = 1; i < n; i++) for (int j = 0; j < SIDES; j++) {
    const int j1 = (j + 1) % SIDES;
    const auto& a = rings[i - 1];
    const auto& b = rings[i];
    tri(out, a[j], a[j1], b[j1]); tri(out, a[j], b[j1], b[j]);
  }
  const int eo[2][2] = {{0, 1}, {n - 1, n - 2}};
  for (const auto& eop : eo) {
    const int e = eop[0], o = eop[1];
    const V3 dir = norm(sub(spine[e], spine[o]));
    const uint32_t tip = vtx(out, add(spine[e], dir, jsMin(rx[e], ry[e])), dir, shade(coat, 0.8));
    for (int j = 0; j < SIDES; j++) tri(out, rings[e][j], rings[e][(j + 1) % SIDES], tip);
  }
}

// :113
inline void flipper(MeshBuilder& out, const V3& root, const V3& tip, const V3& nrm, double w0, double w1, const Rgb& c) {
  const V3 side = norm(cross(sub(tip, root), nrm));
  const double th = 0.018;
  for (double sgn : {1.0, -1.0}) {
    const V3 o = {nrm[0] * th * sgn, nrm[1] * th * sgn, nrm[2] * th * sgn};
    const V3 nn = {nrm[0] * sgn, nrm[1] * sgn, nrm[2] * sgn};
    const V3 q[4] = {add(add(root, side, w0), o), add(add(tip, side, w1), o), add(add(tip, side, -w1), o), add(add(root, side, -w0), o)};
    uint32_t v[4];
    for (int i = 0; i < 4; i++) v[i] = vtx(out, q[i], nn, c);
    tri(out, v[0], v[1], v[2]); tri(out, v[0], v[2], v[3]);
  }
}

enum class Pose { flat, banana, propped };

// :125
inline void seaLion(MeshBuilder& out, double x, double y0, double z, double a, double i, double tilt = 0) {
  const bool bull = hash(i, 13) < BULL;
  const double L = (LEN[0] + hash(i, 11) * (LEN[1] - LEN[0])) * (bull ? BULL_SCALE : 1);
  const Rgb coat = COATS[bull ? COATS.size() - 1 - (size_t)std::floor(hash(i, 3) * 3) : (size_t)std::floor(hash(i, 3) * COATS.size())];
  const double r = hash(i, 7);
  const Pose pose = r < P_PROPPED ? Pose::propped : r < P_PROPPED + P_BANANA ? Pose::banana : Pose::flat;
  const double* pitch = pose == Pose::propped ? PITCH_PROPPED : pose == Pose::banana ? PITCH_BANANA : PITCH_FLAT;
  const double headLift = pose == Pose::flat ? hash(i, 17) * 0.5 : pose == Pose::propped ? (hash(i, 17) - 0.3) * 0.5 : 0;
  const double curl = (hash(i, 19) * 2 - 1) * (pose == Pose::propped ? 0.3 : 0.9);
  const double sc = L / 2;
  const double neck = bull ? 1.45 : 1;
  std::vector<double> rx, ry;
  for (int k = 0; k < NST; k++) { rx.push_back(ST_RX[k] * sc * (k >= 5 && k <= 7 ? neck : 1)); ry.push_back(ST_RY[k] * sc * (k >= 5 && k <= 7 ? neck : 1)); }
  std::vector<V3> loc = {{0, 0, 0}};
  for (int k = 1; k < NST; k++) {
    const double ds = (ST_T[k] - ST_T[k - 1]) * L;
    const double p = (pitch[k] + pitch[k - 1]) / 2 + (ST_T[k] > 0.75 ? headLift : 0) + tilt;
    const double yaw = curl * ((ST_T[k] + ST_T[k - 1]) / 2 - 0.5);
    const V3 q = loc[k - 1];
    loc.push_back({q[0] + jsCos(p) * jsCos(yaw) * ds, q[1] + jsSin(p) * ds, q[2] + jsCos(p) * jsSin(yaw) * ds});
  }
  const V3 mid = loc[3];
  double drop = INFINITY;
  for (int k = 0; k < (int)loc.size(); k++) drop = jsMin(drop, loc[k][1] - ry[k]);
  const double ca = jsCos(a), sa = jsSin(a);
  auto W = [&](const V3& p) -> V3 {
    const double u = p[0] - mid[0], s = p[2] - mid[2];
    return {x + sa * u + ca * s, y0 + p[1] - drop, z + ca * u - sa * s};
  };
  std::vector<V3> spine;
  for (const V3& p : loc) spine.push_back(W(p));
  loft(out, spine, rx, ry, coat);
  const Rgb fc = shade(coat, 0.62);
  const V3 fwd = {sa, 0, ca}, left = {ca, 0, -sa};
  const double ground = y0 + 0.02;
  for (double sgn : {1.0, -1.0}) {
    const V3 sh = spine[5];
    const V3 sideV = {left[0] * sgn, 0, left[2] * sgn};
    const V3 root = add(add(sh, sideV, rx[5] * 0.75), {0, 1, 0}, -ry[5] * 0.4);
    if (pose == Pose::propped) {
      const V3 tip = add(add({root[0], ground, root[2]}, fwd, 0.12 * sc), sideV, 0.12 * sc);
      flipper(out, root, tip, fwd, 0.07 * sc, 0.1 * sc, fc);
    } else {
      const V3 tip = add(add({root[0], ground + 0.02, root[2]}, sideV, 0.36 * sc), fwd, -0.3 * sc);
      flipper(out, {root[0], jsMax(ground + 0.03, root[1] - 0.06), root[2]}, tip, {0, 1, 0}, 0.08 * sc, 0.05 * sc, fc);
    }
    const V3 tail = spine[1];
    const V3 back = norm(sub(spine[0], spine[2]));
    const V3 htip = add(add(spine[0], back, 0.28 * sc), sideV, 0.2 * sc);
    flipper(out, add(tail, sideV, rx[1] * 0.5), htip, {0, 1, 0}, 0.05 * sc, 0.11 * sc, fc);
  }
}

// :163
inline void swimmer(MeshBuilder& out, double x, double z, double a, double i) {
  const double ca = jsCos(a), sa = jsSin(a);
  auto P = [&](double u, double y) -> V3 { return {x + sa * u, y, z + ca * u}; };
  const double up = hash(i, 23) * 0.12;
  loft(out, {P(-0.7, -0.1), P(-0.35, -0.02), P(0, 0.0), P(0.2, 0.06 + up), P(0.34, 0.09 + up), P(0.46, 0.07 + up)},
       {0.1, 0.16, 0.13, 0.1, 0.07, 0.03}, {0.06, 0.08, 0.08, 0.08, 0.055, 0.025}, SWIM_COAT);
}

struct Body { double x, z, a, y; };  // :172

// :175
inline bool hits(const Body& b, double x, double z, double a) {
  auto pts = [&](double px, double pz, double pa) {
    std::array<std::array<double, 2>, 3> r;
    const double us[3] = {-0.6, 0, 0.6};
    for (int i = 0; i < 3; i++) r[i] = {px + jsSin(pa) * us[i], pz + jsCos(pa) * us[i]};
    return r;
  };
  const auto P = pts(b.x, b.z, b.a), Q = pts(x, z, a);
  for (const auto& p : P) for (const auto& q : Q) if (jsHypot({p[0] - q[0], p[1] - q[1]}) < BODY_R * 2) return true;
  return false;
}

// :183
inline void seaLionFloats(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(12, fit.hx);
  const double hz = jsMax(10, fit.hz);
  const int nx = (int)jsMax(1, std::floor((2 * hx + FLOAT_GAP_X) / (FLOAT_L + FLOAT_GAP_X)));
  const int nz = (int)jsMax(1, std::floor((2 * hz + FLOAT_GAP_Z) / (FLOAT_W + FLOAT_GAP_Z)));
  const double x0 = -((nx * (FLOAT_L + FLOAT_GAP_X) - FLOAT_GAP_X) / 2) + FLOAT_L / 2;
  const double z0 = -((nz * (FLOAT_W + FLOAT_GAP_Z) - FLOAT_GAP_Z) / 2) + FLOAT_W / 2;
  int n = 0;
  for (int row = 0; row < nz; row++) for (int k = 0; k < nx; k++) {
    const int f = row * nx + k;
    const double cx = x0 + k * (FLOAT_L + FLOAT_GAP_X), cz = z0 + row * (FLOAT_W + FLOAT_GAP_Z);
    box(out, cx, FLOAT_TOP - 0.06, cz, FLOAT_L / 2, 0.06, FLOAT_W / 2, FLOAT_DECK, 0);
    box(out, cx, FLOAT_TOP / 2 - 0.06, cz, FLOAT_L / 2 + 0.04, FLOAT_TOP / 2 - 0.02, FLOAT_W / 2 + 0.04, FLOAT_SIDE, 0);
    if (row < nz - 1 && hash(f, 31) < FLOAT_EMPTY) continue;
    const double base = (hash(f, 37) < 0.6 ? 0 : M_PI / 2) + (hash(f, 41) < 0.5 ? 0 : M_PI);
    std::vector<Body> bodies;
    const double want = std::floor(FLOAT_L * FLOAT_W * DENSITY * (0.6 + 0.4 * hash(f, 43)));
    for (int t = 0; t < MAX_TRIES && (double)bodies.size() < want; t++) {
      const double s = f * 1000 + t;
      const double a = hash(s, 47) < RANDOM_YAW ? hash(s, 53) * M_PI * 2
        : base + (hash(s, 59) * 2 - 1) * CLUSTER_JITTER + (hash(s, 61) < 0.3 ? M_PI : 0);
      const double x = cx + (hash(s, 67) * 2 - 1) * (FLOAT_L / 2 - 0.4);
      const double z = cz + (hash(s, 71) * 2 - 1) * (FLOAT_W / 2 - 0.4);
      bool hit = false;
      for (const Body& b : bodies) if (b.y == FLOAT_TOP && hits(b, x, z, a)) { hit = true; break; }
      if (hit) {
        bool over = false;
        for (const Body& b : bodies) if (b.y > FLOAT_TOP && hits(b, x, z, a)) { over = true; break; }
        if (hash(s, 73) > STACK || over) continue;
      }
      const double y = hit ? FLOAT_TOP + STACK_Y : FLOAT_TOP;
      bodies.push_back({x, z, a, y});
      seaLion(out, x, y, z, a, n++, hit ? (hash(s, 79) - 0.5) * 0.25 : 0);
    }
  }
  for (int i = 0; i < SWIMMERS; i++) {
    const double row = std::floor(hash(i, 83) * jsMax(1, nz - 1));
    const double z = z0 + row * (FLOAT_W + FLOAT_GAP_Z) + FLOAT_W / 2 + FLOAT_GAP_Z / 2 + (hash(i, 89) - 0.5) * 0.6;
    swimmer(out, (hash(i, 97) * 2 - 1) * hx * 0.9, z, hash(i, 101) * M_PI * 2, i);
  }
}

}  // namespace sf_lmt17_sealions_ts
}  // namespace geo
