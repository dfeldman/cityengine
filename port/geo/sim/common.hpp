// Shared bits of the sim port: seeded generators (integer ops only, so C++ == V8), sim collide.ts, two-wheelers.ts.
// Namespace geo::sim. Ids are JS integers held in double-safe int64.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "jsnum.hpp"
#include "ride/graph.hpp"
#include "ride/navigate.hpp"

namespace geo {
namespace sim {

using geo::Point;
using ride::Id;
using ride::RideEdge;
using ride::RideGraph;
using ride::Node;
using ride::Turn;
using ride::Exit;
using ride::distance;
using ride::pointAlong;

inline double clamp(double v, double lo, double hi) { return jsMax(lo, jsMin(hi, v)); }  // traffic.ts:1354
inline int64_t laneKey(Id edgeId, int dir) { return edgeId * 2 + (dir > 0 ? 1 : 0); }     // `${edge}:${dir}`

// traffic.ts:248 / crowd.ts rng(seed): (seed ^ 0x6d2b79f5) >>> 0, then the golden-ratio stepped mulberry
struct Rng {
  uint32_t a;
  explicit Rng(double seed, uint32_t salt = 0x6d2b79f5u) : a((uint32_t)(toInt32(seed) ^ (int32_t)salt)) {}  // crowd.ts rng: salt 0x2545f491
  double operator()() {
    a = a + 0x9e3779b9u;
    uint32_t t = a;
    t = (uint32_t)imul((double)(int32_t)(t ^ (t >> 15)), (double)(int32_t)(t | 1));
    t ^= t + (uint32_t)imul((double)(int32_t)(t ^ (t >> 7)), (double)(int32_t)(t | 61));
    return (double)(t ^ (t >> 14)) / 4294967296.0;
  }
};

// golden mulberry32 (the driver's own generator, golden/ride.ts)
struct Mulberry {
  uint32_t a;
  explicit Mulberry(double seed) : a((uint32_t)toInt32(seed)) {}
  double operator()() {
    a = a + 0x6D2B79F5u;
    uint32_t t = a;
    t = (uint32_t)imul((double)(int32_t)(t ^ (t >> 15)), (double)(int32_t)(t | 1));
    t ^= t + (uint32_t)imul((double)(int32_t)(t ^ (t >> 7)), (double)(int32_t)(t | 61));
    return (double)(t ^ (t >> 14)) / 4294967296.0;
  }
};

// ---- collide.ts
struct Box { double x = 0, z = 0, heading = 0, halfLen = 0, halfWid = 0; };
struct Size { double len, wid; };
constexpr Size SIZE_car{4.4, 1.9}, SIZE_bus{12, 2.55}, SIZE_bike{1.8, 0.6}, SIZE_runner{0.6, 0.6}, SIZE_dog{0.9, 0.4};
inline Box boxOf(double x, double z, double heading, Size s) { return {x, z, heading, s.len / 2, s.wid / 2}; }  // collide.ts boxOf
constexpr double LEAD_REACH = 0.08;
/** PORT-ONLY: the track the rider's own car runs over next, from behind its tail on (Trains::rideWay): people, cyclists and cars look at it and get out of the way */
struct TramWay {
  static constexpr double STEP = 4; std::vector<Point> p; double nose = 0, half = 1.3, v = 0, more = 0;   // more: m further aside, the longer it is held; a point that is not known is NAN; nose: metres from p[0] to the car's front; half its width; its speed
  struct At { double lat = 0, ahead = 0, ux = 0, uz = 1, swing = 0; };   // lat: metres to the side, + on (uz, -ux); ahead of the front (beside the car: negative)
  std::vector<Box> body;       // its cars as they stand
  std::vector<double> swing;   // m its ends stand out in a bend, a point
  bool empty() const { return p.size() < 2; }
  /** the car stands out over the end of its track: the line goes on straight there */
  void fill() {
    int a = -1, b = -1; for (int k = 0; k < (int)p.size(); k++) if (std::isfinite(p[k].x)) { if (a < 0) a = k; b = k; } if (a < 0 || b <= a) return;
    for (int k = a - 1; k >= 0; k--) p[k] = {2 * p[k + 1].x - p[k + 2].x, 2 * p[k + 1].z - p[k + 2].z}; for (int k = b + 1; k < (int)p.size(); k++) p[k] = {2 * p[k - 1].x - p[k - 2].x, 2 * p[k - 1].z - p[k - 2].z};
  }
  void bends(double halfLen) {
    std::vector<double> r(p.size(), 0); for (size_t k = 1; k + 1 < p.size(); k++) { const double ax = p[k].x - p[k - 1].x, az = p[k].z - p[k - 1].z, bx = p[k + 1].x - p[k].x, bz = p[k + 1].z - p[k].z, turn = std::fabs(std::atan2(ax * bz - az * bx, ax * bx + az * bz)); if (turn < 1.5) r[k] = jsMin(1.8, turn / STEP * halfLen * halfLen / 2); }
    swing = r; const int m = (int)std::ceil(halfLen / STEP); for (int k = 0; k < (int)r.size(); k++) for (int j = -m; j <= m; j++) if (k + j >= 0 && k + j < (int)r.size()) swing[k] = jsMax(swing[k], r[k + j]);
  }
  std::optional<At> at(Point q, double wide) const {
    std::optional<At> o; if (empty()) return o; for (size_t k = 1; k < p.size(); k++) { const Point a = p[k - 1], b = p[k]; if (std::fabs(b.x - q.x) > wide + STEP || std::fabs(b.z - q.z) > wide + STEP) continue; const double l = jsHypot({b.x - a.x, b.z - a.z}); if (!(l >= 0.5)) continue;
      const double ux = (b.x - a.x) / l, uz = (b.z - a.z) / l, f = (q.x - a.x) * ux + (q.z - a.z) * uz, lat = (q.x - a.x) * uz - (q.z - a.z) * ux; if (f < -0.3 || f > l + 0.3 || std::fabs(lat) > wide || (o && std::fabs(o->lat) <= std::fabs(lat))) continue; o = At{lat, (double)(k - 1) * STEP + f - nose, ux, uz, k < swing.size() ? swing[k] : 0}; }
    return o;
  }
};

inline void axes(const Box& b, double o[4]) { const double fx = std::sin(b.heading), fz = std::cos(b.heading); o[0] = fx; o[1] = fz; o[2] = fz; o[3] = -fx; }
inline double radiusOf(const Box& b, double ax, double az) {
  double a[4]; axes(b, a);
  return b.halfLen * std::fabs(a[0] * ax + a[1] * az) + b.halfWid * std::fabs(a[2] * ax + a[3] * az);
}
inline bool overlap(const Box& a, const Box& b) {
  const double dx = b.x - a.x, dz = b.z - a.z;
  const double ra = jsHypot({a.halfLen, a.halfWid}), rb = jsHypot({b.halfLen, b.halfWid});
  if (dx * dx + dz * dz > (ra + rb) * (ra + rb)) return false;
  double A[4], B[4]; axes(a, A); axes(b, B);
  const double ax[4][2] = {{A[0], A[1]}, {A[2], A[3]}, {B[0], B[1]}, {B[2], B[3]}};
  for (auto& q : ax) if (std::fabs(dx * q[0] + dz * q[1]) > radiusOf(a, q[0], q[1]) + radiusOf(b, q[0], q[1])) return false;
  return true;
}
// collide.ts:70 segmentHits: does a ground segment a->b (a dog's lead) cross box `b`, grown by `reach`? Tested in the box's own frame (slab clip).
inline bool segmentHits(const Box& b, double ax, double az, double bx, double bz, double reach = LEAD_REACH) {
  double A[4]; axes(b, A);
  const double p0[2] = {(ax - b.x) * A[0] + (az - b.z) * A[1], (ax - b.x) * A[2] + (az - b.z) * A[3]};
  const double p1[2] = {(bx - b.x) * A[0] + (bz - b.z) * A[1], (bx - b.x) * A[2] + (bz - b.z) * A[3]};
  const double half[2] = {b.halfLen + reach, b.halfWid + reach};
  double t0 = 0, t1 = 1;
  for (int i = 0; i < 2; i++) {
    const double d = p1[i] - p0[i];
    if (std::fabs(d) < 1e-9) { if (std::fabs(p0[i]) > half[i]) return false; continue; }
    double ta = (-half[i] - p0[i]) / d, tb = (half[i] - p0[i]) / d;
    if (ta > tb) std::swap(ta, tb);
    t0 = std::max(t0, ta); t1 = std::min(t1, tb);  // (Math.max/min: no NaN can reach here, d != 0)
    if (t0 > t1) return false;
  }
  return true;
}

// ---- two-wheelers.ts
enum class TwoWheel { None = -1, Kick = 0, Vespa, Moto, Cruiser };
struct TwoWheelShares { double v[4]; };
constexpr TwoWheelShares SHARES_SF{{3, 2, 1.5, 1.5}}, SHARES_PARIS{{3, 6, 2.2, 0.8}}, SHARES_NONE{{0, 0, 0, 0}};
constexpr Size TWO_SIZE[4] = {{1.2, 0.6}, {1.9, 0.75}, {2.1, 0.8}, {2.6, 1.0}};
constexpr double TWO_CRUISE[4][2] = {{3.6, 1.2}, {5, 2.5}, {5.5, 2.5}, {5, 2.5}};
inline TwoWheel twoWheelOf(double id, const TwoWheelShares& sh) {
  uint32_t h = (uint32_t)imul((double)(toInt32(id) ^ (int32_t)0x5bd1e995), (double)0x27d4eb2d);
  h = (uint32_t)imul((double)(int32_t)(h ^ (h >> 15)), (double)0x165667b1);
  double x = std::fmod((double)((h ^ (h >> 13))), 1000.0) / 10;
  for (int w = 0; w < 4; w++) { x -= sh.v[w]; if (x < 0) return (TwoWheel)w; }
  return TwoWheel::None;
}

}  // namespace sim
}  // namespace geo
