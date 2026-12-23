// two_wheelers.hpp -- the machines of src/render/two-wheelers.ts (`machine`, the traffic's kick scooters, vespas, motorcycles and cruisers) from avatarkit's
// src/render/two-wheeler.ts (`twoWheelerParts`, `mountFor`, the KICK / VESPA / MOTO / CRUISER constants), as render/models.ts parts in one MeshBuilder per type.
// The rider is not avatarkit's body here (the native crowd has no seated / standing ride poses yet), so the mount is avatarkit's own fallback fit (`fit = null`
// in mountFor), the one the TS uses until a rider's pose is measured. Line-by-line, `// two-wheeler.ts:<line>` (avatarkit) / `// two-wheelers.ts:<line>`.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <unordered_map>
#include <vector>
#include "js_trig.hpp"
#include "models.hpp"

namespace geo {
namespace twowheel {

enum Kind { KICK_K = 0, VESPA_K = 1, MOTO_K = 2, CRUISER_K = 3 };
enum Role { PAINT, DARK, TYRE, ALLOY, LAMP, GLASS };
struct Vec3 { double x = 0, y = 0, z = 0; };
struct Fit { double low = 0; Vec3 hip, hand, foot; };
struct Mount { Vec3 root, grip, foot; };

// two-wheeler.ts:35-47 tunables
struct KickC { double deck = 0.13, deckHalf = 0.36, wheelR = 0.1, axle = 0.42, rake = 0.05; };
struct VespaC { double seat = 0.8, seatZ = -0.25, floor = 0.3, wheelR = 0.2, rearAxle = -0.62, shieldAhead = 0.1, axleAhead = 0.24, shieldThick = 0.08; };
struct MotoC { double seat = 0.8, seatZ = -0.18, wheelR = 0.31, tyre = 0.065, rake = 0.44, rearBehind = 0.6, tank = 0.12; };
struct CruiserC { double seat = 0.7, seatZ = -0.3, wheelR = 0.34, tyre = 0.09, rake = 0.55, rearBehind = 0.72, tank = 0.17; };
TUNE(double, HIP_UP, 0.1); TUNE(double, GRIP_AHEAD, 0.06);  // two-wheeler.ts:49 :51

// two-wheeler.ts:79 mountFor(kind, fit): `fit` null = the fallback fit (a rider not yet measured)
inline Mount mountFor(Kind kind, const Fit* fit) {
  if (kind == KICK_K) {
    const KickC K; const Fit f = fit ? *fit : Fit{-0.02, {0, 0.95, 0}, {0.22, 1.0, 0.42}, {0.1, 0.08, 0}};
    const double stemTop = K.axle - K.rake;
    Mount m; m.root = {0, K.deck - f.low, stemTop - f.hand.z - GRIP_AHEAD};
    m.grip = {f.hand.x, m.root.y + f.hand.y, stemTop}; m.foot = {f.foot.x + m.root.x, f.foot.y + m.root.y, f.foot.z + m.root.z};
    return m;
  }
  double seat, seatZ;
  if (kind == VESPA_K) { VespaC c; seat = c.seat; seatZ = c.seatZ; } else if (kind == MOTO_K) { MotoC c; seat = c.seat; seatZ = c.seatZ; } else { CruiserC c; seat = c.seat; seatZ = c.seatZ; }
  const Fit f = fit ? *fit : Fit{0, {0, 0.55, -0.25}, {0.2, 0.85, 0.2}, {0.15, 0.1, 0.2}};
  Mount m; m.root = {0, seat + HIP_UP - f.hip.y, seatZ - f.hip.z};
  m.grip = {f.hand.x, m.root.y + f.hand.y, m.root.z + f.hand.z + GRIP_AHEAD}; m.foot = {f.foot.x + m.root.x, f.foot.y + m.root.y, f.foot.z + m.root.z};
  return m;
}
inline Mount mountFor(Kind kind) { return mountFor(kind, nullptr); }
// two-wheeler.ts:21 TWO_WHEEL_POSE: the ride pose (clip) each machine is ridden in; 0 stand, 1 seat, 2 moto
inline int poseOf(Kind kind) { return kind == KICK_K ? 0 : kind == MOTO_K ? 2 : 1; }

// two-wheelers.ts:56 hash01 and :57 pick (the traffic's per-vehicle choices); vehicle ids are small, so jsSin is in range
inline double hash01(double a, double b) { const double v = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return v - std::floor(v); }
template <size_t N> inline const double* pick(const double (&list)[N][3], double h) { return list[(size_t)std::floor(h * (double)N) % N]; }
// two-wheelers.ts:44-47 the riders' colours (cable-riders')
inline const double RIDER_SKINS[6][3] = {{0.96, 0.8, 0.69}, {0.92, 0.72, 0.58}, {0.82, 0.6, 0.45}, {0.66, 0.45, 0.32}, {0.48, 0.32, 0.22}, {0.36, 0.23, 0.16}};
inline const double RIDER_HAIRS[6][3] = {{0.1, 0.08, 0.07}, {0.24, 0.16, 0.1}, {0.45, 0.32, 0.2}, {0.75, 0.6, 0.38}, {0.55, 0.25, 0.12}, {0.6, 0.6, 0.6}};
inline const double RIDER_TOPS[8][3] = {{0.8, 0.2, 0.2}, {0.2, 0.35, 0.7}, {0.95, 0.85, 0.3}, {0.92, 0.92, 0.92}, {0.15, 0.15, 0.18}, {0.3, 0.6, 0.35}, {0.55, 0.4, 0.3}, {0.9, 0.55, 0.2}};
inline const double RIDER_BOTTOMS[4][3] = {{0.18, 0.22, 0.35}, {0.12, 0.12, 0.14}, {0.55, 0.5, 0.42}, {0.3, 0.3, 0.32}};
// two-wheelers.ts:279 a rider's four colours by seed (the vehicle's id)
struct RiderLook { const double *skin, *top, *bottom, *hair; };
inline RiderLook riderLook(double seed) { return {pick(RIDER_SKINS, hash01(seed, 1)), pick(RIDER_TOPS, hash01(seed, 2)), pick(RIDER_BOTTOMS, hash01(seed, 3)), pick(RIDER_HAIRS, hash01(seed, 4))}; }

// two-wheelers.ts:36-38 lean into a turn: roll = LEAN * speed * turn rate / g, at most LEAN_MAX (tunable)
TUNE(double, LEAN, 0.7); TUNE(double, LEAN_MAX, 0.25); TUNE(double, LEAN_EASE, 4);   // :37 :38; :241 `dt * 4`
// two-wheelers.ts:39-45 paints per type, by vehicle id
inline const double PAINT_KICK[4][3] = {{0.12, 0.12, 0.13}, {0.2, 0.6, 0.35}, {0.85, 0.85, 0.82}, {0.9, 0.35, 0.1}};
inline const double PAINT_VESPA[6][3] = {{0.62, 0.82, 0.72}, {0.85, 0.1, 0.1}, {0.94, 0.92, 0.86}, {0.2, 0.3, 0.55}, {0.14, 0.14, 0.15}, {0.95, 0.75, 0.2}};
inline const double PAINT_MOTO[5][3] = {{0.1, 0.1, 0.11}, {0.7, 0.08, 0.08}, {0.2, 0.25, 0.5}, {0.55, 0.56, 0.58}, {0.9, 0.5, 0.1}};
inline const double PAINT_CRUISER[5][3] = {{0.08, 0.08, 0.09}, {0.45, 0.06, 0.08}, {0.85, 0.85, 0.83}, {0.12, 0.18, 0.3}, {0.35, 0.36, 0.38}};
// two-wheelers.ts:259 pick(PAINT[w], hash01(v.id, 5)): the vehicle's own frame colour
inline const double* paintOf(Kind k, double id) {
  const double h = hash01(id, 5);
  return k == KICK_K ? pick(PAINT_KICK, h) : k == VESPA_K ? pick(PAINT_VESPA, h) : k == MOTO_K ? pick(PAINT_MOTO, h) : pick(PAINT_CRUISER, h);
}

// two-wheelers.ts:121 `lean` / :233-258 the per-vehicle roll, from the heading's change frame to frame (smoothed); a vehicle not seen in a frame is forgotten (:258)
struct LeanTracks {
  struct T { double heading = 0, roll = 0; long seen = 0; };
  std::unordered_map<long, T> map;
  long frame = 0;
  void beginFrame() { frame++; }   // :195 this.frame++
  /** :233-241: the roll of vehicle `id` this frame (heading `heading`, `speed` m/s, `dt` s) */
  double step(long id, double heading, double speed, double dt) {
    auto it = map.find(id);
    if (it == map.end()) { T t; t.heading = heading; it = map.emplace(id, t).first; }   // :235
    T& t = it->second;
    double dh = heading - t.heading;
    while (dh > 3.14159265358979323846) dh -= 3.14159265358979323846 * 2;
    while (dh < -3.14159265358979323846) dh += 3.14159265358979323846 * 2;
    const double want = dt > 0 && std::fabs(dh) < 0.5 ? std::max(-LEAN_MAX, std::min(LEAN_MAX, -LEAN * speed * (dh / dt) / 9.8)) : 0;   // :240
    t.roll += (want - t.roll) * std::min(1.0, dt * LEAN_EASE);   // :241
    t.heading = heading; t.seen = frame;
    return t.roll;
  }
  void endFrame() { for (auto it = map.begin(); it != map.end();) { if (it->second.seen != frame) it = map.erase(it); else ++it; } }   // :258
};

// models.ts ROLE (two-wheelers.ts:107): paint is the machine's own colour (BODY = recoloured per copy), the rest fixed
inline void roleOf(Role r, Rgb& c, double& tag) {
  switch (r) {
    case PAINT: c = {1, 1, 1}; tag = BODY; break;
    case DARK: c = {0.16, 0.16, 0.17}; tag = FIXED; break;
    case TYRE: c = {0.07, 0.07, 0.08}; tag = FIXED; break;
    case ALLOY: c = {0.62, 0.63, 0.65}; tag = FIXED; break;
    case LAMP: c = {1, 0.96, 0.82}; tag = FIXED; break;
    case GLASS: c = {0.32, 0.38, 0.42}; tag = FIXED; break;
  }
}

struct Out {  // two-wheelers.ts:118 machine(): twoWheelerParts into render/models.ts parts as they come
  MeshBuilder& o;
  void box(const V3& c, const V3& h, Role r) { Rgb col; double tag; roleOf(r, col, tag); geo::box(o, c[0], c[1], c[2], h[0], h[1], h[2], col, tag); }
  void strut(const V3& a, const V3& b, double w, double h, Role r) { Rgb col; double tag; roleOf(r, col, tag); geo::strut(o, a, b, w, h, col, tag); }
  void tube(const std::vector<V3>& p, const std::vector<double>& rr, int sides, Role r) { Rgb col; double tag; roleOf(r, col, tag); geo::tube(o, p, rr, sides, col, tag); }
  void wheel(const V3& c, double r, double hw, Role role, int seg) { Rgb col; double tag; roleOf(role, col, tag); geo::wheel(o, c[0], c[1], c[2], r, hw, col, seg); }
};

// two-wheeler.ts:105 an ellipsoid-ish blob along z
struct Blob { std::vector<V3> path; std::vector<double> r; };
inline Blob blob(double y, double z0, double z1, double r, double x = 0, int n = 6) {
  Blob b;
  for (int i = 0; i <= n; i++) { const double t = (double)i / n; b.path.push_back({x, y, z0 + (z1 - z0) * t}); b.r.push_back(r * std::sqrt(std::max(0.0, 1 - std::pow(2 * t - 1, 2)))); }
  return b;
}
// two-wheeler.ts:114 an arc round an axle (y-z)
inline std::vector<V3> arc(double cy, double cz, double R, double a0, double a1, double x = 0, int n = 6) {
  std::vector<V3> v;
  for (int i = 0; i <= n; i++) { const double a = a0 + (a1 - a0) * ((double)i / n); v.push_back({x, cy + std::sin(a) * R, cz + std::cos(a) * R}); }
  return v;
}

// two-wheeler.ts:121 twoWheelerParts -> machine(): the machine, +z ahead, standing on y = 0, fitted to `mount`
inline void machineParts(MeshBuilder& mb, Kind kind, const Mount& mount) {
  Out out{mb};
  const Vec3 grip = mount.grip;
  auto strutP = [&](const V3& a, const V3& b, double w, Role r, double h = -1) { out.strut(a, b, w, h < 0 ? w : h, r); };
  auto blobP = [&](const Blob& b, Role r, int sides = 10) { out.tube(b.path, b.r, sides, r); };
  auto wheelP = [&](double z, double r, double tyre, double hw, int segments) { out.wheel({0, r, z}, r, hw, TYRE, segments); out.wheel({0, r, z}, r - tyre, hw + 0.006, ALLOY, segments); };
  const double half = std::max(0.18, std::fabs(grip.x) + 0.06);
  auto bar = [&]() { strutP({-half, grip.y, grip.z}, {half, grip.y, grip.z}, 0.03, DARK); };

  if (kind == KICK_K) {
    const KickC k;
    for (double z : {-k.axle, k.axle}) wheelP(z, k.wheelR, 0.03, 0.025, 10);
    out.box({0, k.deck - 0.025, -0.02}, {0.08, 0.025, k.deckHalf}, PAINT);
    out.box({0, k.wheelR * 2 + 0.01, -k.axle}, {0.04, 0.01, 0.1}, DARK);
    strutP({0, k.wheelR, k.axle}, {0, grip.y, grip.z}, 0.04, PAINT);
    bar();
    return;
  }
  if (kind == VESPA_K) {
    const VespaC v;
    const double shieldZ = grip.z + v.shieldAhead, front = shieldZ + v.axleAhead, R = v.wheelR;
    const double shieldTop = grip.y - 0.1;
    wheelP(v.rearAxle, R, 0.06, 0.05, 12);
    wheelP(front, R, 0.06, 0.05, 12);
    blobP(blob(0.5, v.rearAxle - 0.28, v.seatZ + 0.32, 0.2), PAINT);
    for (double x : {-0.1, 0.1}) blobP(blob(0.44, v.rearAxle - 0.18, v.seatZ + 0.12, 0.15, x), PAINT);
    out.box({0, v.seat - 0.05, v.seatZ}, {0.13, 0.05, 0.3}, DARK);
    const double fb0 = v.seatZ + 0.25, fb1 = shieldZ - 0.12;
    out.box({0, v.floor - 0.025, (fb0 + fb1) / 2}, {0.15, 0.025, std::max(0.05, (fb1 - fb0) / 2)}, DARK);
    const V3 apron[4] = {{0, v.floor - 0.03, fb1}, {0, v.floor + 0.1, shieldZ - 0.03}, {0, (v.floor + shieldTop) / 2 + 0.05, shieldZ + 0.01}, {0, shieldTop, shieldZ - 0.02}};
    for (int i = 0; i < 3; i++) strutP(apron[i], apron[i + 1], 0.4 - i * 0.04, PAINT, v.shieldThick);
    out.tube({{0, v.floor + 0.08, shieldZ + 0.02}, {0, v.floor + 0.12, shieldZ + 0.04}, {0, shieldTop - 0.08, shieldZ + 0.05}, {0, shieldTop - 0.02, shieldZ + 0.03}}, {0, 0.06, 0.06, 0}, 8, PAINT);
    strutP({0, shieldTop - 0.05, shieldZ - 0.06}, {0, grip.y, grip.z + 0.02}, 0.06, PAINT);
    out.box({0, grip.y + 0.03, grip.z + 0.03}, {0.12, 0.05, 0.08}, PAINT);
    out.tube({{0, grip.y + 0.04, grip.z + 0.08}, {0, grip.y + 0.04, grip.z + 0.1}, {0, grip.y + 0.04, grip.z + 0.15}, {0, grip.y + 0.04, grip.z + 0.16}}, {0, 0.055, 0.055, 0}, 8, LAMP);
    strutP({0.05, R, front}, {0.05, R * 2 + 0.06, shieldZ + 0.04}, 0.04, DARK);
    out.tube(arc(R, front, R + 0.05, 0.35, 2.4), {0, 0.07, 0.08, 0.08, 0.08, 0.07, 0}, 8, PAINT);
    bar();
    return;
  }
  const bool big = kind == CRUISER_K;
  const CruiserC cc; const MotoC mc;
  const double cSeat = big ? cc.seat : mc.seat, cSeatZ = big ? cc.seatZ : mc.seatZ, R = big ? cc.wheelR : mc.wheelR, cTyre = big ? cc.tyre : mc.tyre,
               cRake = big ? cc.rake : mc.rake, cRear = big ? cc.rearBehind : mc.rearBehind, cTank = big ? cc.tank : mc.tank;
  const V3 head = {0, grip.y - (big ? 0.18 : 0.1), grip.z + 0.06};
  const double front = head[2] + (head[1] - R) * std::tan(cRake);
  const double rear = cSeatZ - cRear;
  wheelP(rear, R, cTyre, big ? 0.09 : 0.065, 16);
  wheelP(front, R, cTyre, big ? 0.08 : 0.055, 16);
  for (double x : {-0.09, 0.09}) strutP({x, R, front}, {x, head[1], head[2]}, big ? 0.06 : 0.045, ALLOY);
  strutP({-0.11, head[1] + 0.02, head[2]}, {0.11, head[1] + 0.02, head[2]}, 0.05, ALLOY);
  for (double x : {-0.07, 0.07}) strutP({x, head[1], head[2]}, {x, grip.y, grip.z}, 0.03, DARK);
  bar();
  const double lz = head[2] + 0.12, ly = head[1] - 0.06, lr = big ? 0.1 : 0.08;
  out.tube({{0, ly, lz - 0.06}, {0, ly, lz - 0.03}, {0, ly, lz + 0.05}, {0, ly, lz + 0.06}}, {0, lr, lr, 0}, 8, LAMP);
  const double eMid = (front + rear) / 2 - 0.02;
  out.box({0, 0.38, eMid}, {big ? 0.18 : 0.13, 0.13, big ? 0.28 : 0.2}, DARK);
  if (big) for (double s : {-1.0, 1.0}) strutP({0, 0.48, eMid}, {s * 0.2, 0.68, eMid + s * 0.12}, 0.13, ALLOY);
  else strutP({0, 0.45, eMid + 0.05}, {0, 0.66, eMid + 0.16}, 0.16, ALLOY);
  strutP(head, {0, cSeat - 0.1, cSeatZ + 0.1}, 0.06, DARK);
  strutP({0, cSeat - 0.1, cSeatZ + 0.1}, {0, 0.3, eMid - 0.15}, 0.05, DARK);
  for (double x : {-0.1, 0.1}) strutP({x, 0.32, eMid - 0.15}, {x, R, rear}, 0.04, DARK);
  const double t0 = cSeatZ + 0.24, t1 = head[2] - 0.04;
  blobP(blob(cSeat + (big ? 0.06 : 0.1), t0, t1 + 0.05, cTank), PAINT);
  if (big) for (double x : {-0.06, 0.06}) blobP(blob(cSeat + 0.04, t0, t1, cTank * 0.8, x), PAINT);
  out.box({0, cSeat - 0.04, cSeatZ}, {big ? 0.18 : 0.13, 0.05, 0.27}, DARK);
  const double fr = big ? 0.13 : 0.08;
  out.tube(arc(R, rear, R + 0.05, 0.9, 2.9), {0, fr * 0.9, fr, fr, fr, fr * 0.7, 0}, 8, big ? PAINT : DARK);
  if (!big) strutP({0, cSeat - 0.03, cSeatZ - 0.25}, {0, cSeat + 0.06, rear - 0.1}, 0.13, PAINT, 0.06);
  const std::vector<V3> ex = {{0.08, 0.36, eMid + 0.2}, {0.15, 0.24, eMid + 0.05}, {0.18, 0.26, eMid - 0.25}, {0.19, big ? 0.3 : 0.42, rear - 0.05}, {0.19, big ? 0.32 : 0.46, rear - 0.3}};
  out.tube(ex, {0.035, 0.035, 0.04, big ? 0.06 : 0.055, 0}, 6, ALLOY);
  const double fz = mount.foot.z, fy = std::max(0.22, mount.foot.y - 0.04);
  if (big) for (double s : {-1.0, 1.0}) out.box({s * 0.24, fy, fz}, {0.08, 0.015, 0.14}, DARK);
  else for (double s : {-1.0, 1.0}) strutP({s * 0.1, fy, fz}, {s * 0.24, fy, fz}, 0.03, DARK);
  if (big) {
    blobP(blob(head[1] + 0.02, head[2] - 0.08, head[2] + 0.22, 0.28), PAINT, 12);
    strutP({0, grip.y + 0.04, head[2] + 0.12}, {0, grip.y + 0.34, head[2] + 0.02}, 0.5, GLASS, 0.015);
    for (double s : {-1.0, 1.0}) blobP(blob(0.58, rear - 0.3, rear + 0.3, 0.17, s * 0.27), PAINT, 8);
  }
}

// two-wheelers.ts:118 machine(w, mount)
inline MeshBuilder machine(Kind kind, const Fit* fit = nullptr) { MeshBuilder o; machineParts(o, kind, mountFor(kind, fit)); return o; }

}  // namespace twowheel
}  // namespace geo
