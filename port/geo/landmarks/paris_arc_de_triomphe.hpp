// landmarks/paris/arc-de-triomphe.ts — THE ARC DE TRIOMPHE (Chalgrin). Line-by-line; `// arc-de-triomphe.ts:N` tags.
// Namespace geo::arc_ts (file-local TS names). Shared pieces: kit.hpp, models.hpp (prism, strut, surfaceTag, EMIT),
// paris_minor_sculpt.hpp (Relief, figure, beast, smallFigure). Math.cos/sin are jsCos/jsSin; Math.round is jsRound.
// Side channels: none in this builder (the groups are Modly models in the TS, so their procedural figures are skipped).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_minor_sculpt.hpp"

namespace geo {
namespace arc_ts {

using minor_sculpt::Relief;
using minor_sculpt::Pose;
using minor_sculpt::Skirt;
using minor_sculpt::BeastOpts;
using minor_sculpt::beast;
using minor_sculpt::smallFigure;
using minor_sculpt::figure;
using V = V3;   // arc-de-triomphe.ts (Relief takes V = [x, y, z])
using P2d = std::array<double, 2>;

// arc-de-triomphe.ts:36-42
inline const Rgb STONE = hex("#e4dccb");
inline const Rgb TRIM = shade(STONE, 0.93);
inline const Rgb BAND = shade(STONE, 0.85);
inline const Rgb DEEP = shade(STONE, 0.7);
inline const Rgb VAULT = shade(STONE, 0.56);
inline const Rgb SOFFIT = shade(STONE, 0.62);
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};   // :42

// arc-de-triomphe.ts:44-51
constexpr double HX = 22.41;
constexpr double HZ = 11.1;
constexpr double GW = 7.31;      // half the great arch
constexpr double GS = 21.88;     // its springing; the crown is 29.19
constexpr double TW = 4.22;      // half the transverse arch
constexpr double TS = 14.46;     // its springing; the crown is 18.68
constexpr double PIER = 30.9;    // the walls' head, under the entablature
constexpr double TOP = 49.54;

// arc-de-triomphe.ts:53
inline const double plain = surfaceTag("stucco");

// Helpers for the C++17 port: a quad with the shared UV; braced-list builders for the sculpt structs.
inline void qd(MeshBuilder& q, const V3& a, const V3& b, const V3& c, const V3& d, const V3& n, const V3& col, double tag) {
  q.quad({a, b, c, d}, n, UV, col, tag);
}
inline std::array<V3, 2> A2(const V3& a, const V3& b) { return {a, b}; }
inline std::array<V3, 3> L3(const V3& a, const V3& b, const V3& c) { return {a, b, c}; }
inline Pose mkPose(const V3& hip, const V3& chest, const V3& head) {
  Pose p;
  p.hip = hip;
  p.chest = chest;
  p.head = head;
  return p;
}
inline void beastOf(Relief& r, const V3& rump, const V3& chest, const V3& poll, const V3& muzzle, std::vector<std::array<V3, 3>> legs,
                    std::vector<V3> tail, double girth, bool bull = false) {
  BeastOpts o;
  o.rump = rump;
  o.chest = chest;
  o.poll = poll;
  o.muzzle = muzzle;
  o.legs = std::move(legs);
  o.tail = std::move(tail);
  o.girth = girth;
  o.bull = bull;
  beast(r, o);
}

// arc-de-triomphe.ts:55-65 A wall on the plane z = −d, facing −z, from x0 to x1 and y0 to y1, with a round-headed opening about x = 0.
inline void archedWall(MeshBuilder& q, double d, double hw, double y0, double y1, double r, double s, const Rgb& c, int n = 24) {
  const V3 N = {0, 0, -1};
  qd(q, {-hw, y0, -d}, {-r, y0, -d}, {-r, y1, -d}, {-hw, y1, -d}, N, c, 0);
  qd(q, {r, y0, -d}, {hw, y0, -d}, {hw, y1, -d}, {r, y1, -d}, N, c, 0);
  for (int i = 0; i < n; i++) {
    const double a0 = M_PI - ((double)i / n) * M_PI, a1 = M_PI - ((double)(i + 1) / n) * M_PI;
    const double x0 = jsCos(a0) * r, x1 = jsCos(a1) * r;
    qd(q, {x0, s + jsSin(a0) * r, -d}, {x1, s + jsSin(a1) * r, -d}, {x1, y1, -d}, {x0, y1, -d}, N, c, 0);
  }
}

// arc-de-triomphe.ts:67-77 A band round an arch: from radius r0 to r1 about (0, s), `p` proud of the wall, its inner edge returned to the wall.
inline void archBand(MeshBuilder& q, double d, double r0, double r1, double s, double p, const Rgb& c, int n = 24, double tag = plain) {
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI, a1 = ((double)(i + 1) / n) * M_PI;
    auto P = [&](double r, double a, double w) -> V3 { return {jsCos(a) * r, s + jsSin(a) * r, -d - w}; };
    qd(q, P(r0, a0, p), P(r1, a0, p), P(r1, a1, p), P(r0, a1, p), {0, 0, -1}, c, tag);
    const double m = (a0 + a1) / 2;
    qd(q, P(r0, a0, 0), P(r0, a0, p), P(r0, a1, p), P(r0, a1, 0), {-jsCos(m), -jsSin(m), 0}, shade(c, 0.8), tag);
    qd(q, P(r1, a0, 0), P(r1, a0, p), P(r1, a1, p), P(r1, a1, 0), {jsCos(m), jsSin(m), 0}, shade(c, 0.95), tag);
  }
}

// arc-de-triomphe.ts:79-82 A flat band on a face, t0..t1 along it, y0..y1, `p` proud (a slab, so it has its top and its underside).
inline void slab(MeshBuilder& q, double d, double t0, double t1, double y0, double y1, double p, const Rgb& c, double tag = plain) {
  block(q, t0, t1, -d - p, -d + 0.02, y0, y1, c);
  (void)tag;
}
// arc-de-triomphe.ts:84-88 The same, sloped: a moulding from `p0` proud at y0 to `p1` at y1, its face tilted.
inline void cove(MeshBuilder& q, double d, double t0, double t1, double y0, double y1, double p0, double p1, const Rgb& c) {
  const double ny = (p1 - p0) / jsHypot({y1 - y0, p1 - p0});
  qd(q, {t0, y0, -d - p0}, {t1, y0, -d - p0}, {t1, y1, -d - p1}, {t0, y1, -d - p1}, {0, -ny, -1}, c, plain);
}
// arc-de-triomphe.ts:90-93 A flat rectangle laid on a face, `p` proud.
inline void flat(MeshBuilder& q, double d, double t0, double t1, double y0, double y1, double p, const Rgb& c, double tag = plain) {
  qd(q, {t0, y0, -d - p}, {t1, y0, -d - p}, {t1, y1, -d - p}, {t0, y1, -d - p}, {0, 0, -1}, c, tag);
}

// arc-de-triomphe.ts:95-109 The Greek key of the impost: a meander in the darker tone cut along a band, `h` tall. One unit is five bars.
inline void greekKey(MeshBuilder& q, double d, double t0, double t1, double y0, double h, double p) {
  const int n = (int)std::max(1.0, jsRound((t1 - t0) / (h * 1.15)));
  const double w = (t1 - t0) / n;
  const double b = h * 0.11;
  for (int i = 0; i < n; i++) {
    const double x = t0 + i * w;
    auto bar = [&](double a, double c, double e, double f) { flat(q, d, x + a * w, x + c * w, y0 + e * h, y0 + f * h, p, DEEP); };
    bar(0, 0.84, 0.08, 0.08 + b / h);       // the foot
    bar(0.76, 0.84, 0.08, 0.92);            // the far riser
    bar(0.18, 0.84, 0.92 - b / h, 0.92);    // the head
    bar(0.18, 0.26, 0.38, 0.92);            // back down
    bar(0.18, 0.58, 0.38, 0.38 + b / h);    // and the last turn in
  }
}

// arc-de-triomphe.ts:111-120 A row of little leaves in two tones, an egg-and-dart at riding distance.
inline void leafBand(MeshBuilder& q, double d, double t0, double t1, double y0, double y1, double p, double pitch = 0.55) {
  const int n = (int)std::max(1.0, jsRound((t1 - t0) / pitch));
  const double w = (t1 - t0) / n;
  for (int i = 0; i < n; i++) {
    const double x = t0 + i * w;
    flat(q, d, x + w * 0.14, x + w * 0.86, y0 + (y1 - y0) * 0.1, y1, p, TRIM);
    qd(q, {x + w * 0.14, y0 + (y1 - y0) * 0.1, -d - p}, {x + w * 0.86, y0 + (y1 - y0) * 0.1, -d - p}, {x + w * 0.5, y0, -d - p},
       {x + w * 0.5, y0, -d - p}, {0, 0, -1}, BAND, plain);
  }
}

// arc-de-triomphe.ts:124-176 Rude. Group frame: u across, v up from the plinth's top, 12 m to the Genius's hand.
inline void marseillaise(Relief& r) {
  // what is behind them: the banners and spears, the Genius's cloak, a round shield at the bottom
  r.drape({{-3.3, 8.7, 0.3}, {-1.6, 8.1, 0.7}, {0.8, 6.9, 0.7}, {3.2, 6.4, 0.8}, {4.8, 5.8, 0.6}}, {0.9, 1.5, 1.5, 1.3, 0.5}, 0.28, 5);
  r.drape({{-3.5, 9.6, 0.3}, {-3, 8.6, 0.4}, {-2.2, 7, 0.5}, {-1.2, 6.2, 0.5}}, {0.3, 0.9, 1, 0.6}, 0.22, 3);
  for (int i = 0; i < 5; i++) r.blade({-3 + i * 0.05, 8.2 - i * 0.2, 0.2}, {-4.3 + i * 0.28, 9.5 - i * 0.55, 0.14}, 0.1);
  r.lump({-3.7, 9.6, 0.3}, 0.2, 0.32, 0.2, 4);                   // the cockerel on its staff
  r.tube({-3.6, 9.3, 0.2}, {-3.3, 8.2, 0.3}, 0.08, 0.1, 4);
  r.lump({-0.1, 1.05, 0.5}, 1.05, 1.05, 0.2, 9);                 // the round shield
  // the Genius of Liberty, over them, flying to the viewer's left: the sword arm out, the other arm up
  r.wing({0.9, 8.9, 0.75}, -0.5, 0.5, 4.6, 11);
  r.wing({0.2, 9.2, 0.45}, 1.0, 2.1, 3.2, 8);
  {
    Pose p = mkPose({0.65, 7.4, 1.05}, {0.2, 8.7, 1.1}, {-0.05, 9.9, 1.2});
    p.k = 0.92;
    p.armL = A2({-1.25, 8.75, 1.3}, {-3.0, 9.05, 1.2});
    p.armR = A2({1.15, 10.2, 1.1}, {1.75, 11.9, 0.9});
    p.legL = A2({-0.45, 6.75, 1.25}, {-1.45, 6.3, 1.15});
    p.legR = A2({2.1, 6.95, 1.1}, {3.25, 6.05, 0.9});
    p.helmet = true;
    figure(r, p);
  }
  r.tube({-3.05, 9.05, 1.25}, {-4.85, 9.35, 1.0}, 0.1, 0.03, 3, 0.4);   // the sword, pointing the way
  // the bearded chief at the centre, his arm raised, striding left
  {
    Pose p = mkPose({-0.35, 2.75, 1.2}, {-0.2, 4.35, 1.3}, {-0.15, 5.95, 1.45});
    p.k = 1;
    p.armL = A2({-1.35, 5.05, 1.2}, {-2.1, 6.9, 1.0});
    p.armR = A2({0.75, 4.75, 1.4}, {1.0, 5.55, 1.3});
    p.legL = A2({-1.25, 1.65, 1.35}, {-2.55, 0.15, 1.2});
    p.legR = A2({-0.35, 1.2, 1.4}, {-0.75, 0.12, 1.3});
    figure(r, p);
  }
  // the naked youth pressed to him, on the viewer's right of him
  {
    Pose p = mkPose({1.5, 2.55, 1.35}, {1.55, 3.95, 1.4}, {1.7, 5.15, 1.5});
    p.k = 0.92;
    p.armL = A2({0.8, 4.05, 1.4}, {0.5, 3.3, 1.4});
    p.armR = A2({2.25, 3.25, 1.5}, {2.05, 2.75, 1.55});
    p.legL = A2({0.85, 1.5, 1.45}, {0.05, 0.12, 1.35});
    p.legR = A2({2.15, 1.35, 1.45}, {2.95, 0.12, 1.3});
    figure(r, p);
  }
  // the old warrior in his robe and helmet at the right, the great oval shield behind him
  r.lump({4.25, 3.3, 0.45}, 0.55, 2.15, 0.35, 7);
  {
    Pose p = mkPose({3.15, 2.6, 0.85}, {3.25, 3.95, 0.9}, {3.25, 5.2, 0.95});
    p.k = 1;
    p.helmet = true;
    p.armL = A2({2.55, 3.35, 1.0}, {2.3, 2.6, 1.1});
    p.armR = A2({3.95, 3.1, 0.9}, {4.05, 2.2, 0.9});
    p.skirt = Skirt{{3.5, 0.12, 0.9}, 1.05};
    figure(r, p);
  }
  r.tube({2.7, 2.35, 1.2}, {4.75, 1.35, 0.9}, 0.1, 0.04, 3, 0.5);
  // another old head behind, and the bent youth stringing a bow, the mailed man with his spear at the left
  r.lump({2.45, 5.55, 0.6}, 0.34, 0.45, 0.3, 6);
  {
    Pose p = mkPose({-1.2, 3.1, 0.85}, {-1.95, 3.5, 0.85}, {-2.6, 3.45, 0.95});
    p.k = 0.86;
    p.armL = A2({-2.3, 2.75, 1.0}, {-2.3, 2.1, 1.0});
    p.armR = A2({-2, 4.15, 0.8}, {-1.55, 4.7, 0.8});
    p.legL = A2({-2.05, 1.65, 0.9}, {-2.3, 0.12, 0.8});
    p.legR = A2({-0.85, 1.65, 0.9}, {-1.25, 0.12, 0.8});
    figure(r, p);
  }
  {
    Pose p = mkPose({-3.1, 2.75, 0.5}, {-2.85, 4.2, 0.5}, {-3.05, 5.15, 0.55});
    p.k = 0.9;
    p.helmet = true;
    p.armL = A2({-3.8, 3.15, 0.55}, {-4.05, 2.55, 0.55});
    p.legL = A2({-3.25, 1.45, 0.55}, {-3.3, 0.2, 0.5});
    figure(r, p);
  }
  r.tube({-4.75, 2.95, 0.5}, {-3.5, 1.55, 0.6}, 0.07, 0.07, 3, 0.5);
}

// arc-de-triomphe.ts:178-234 Cortot. Napoleon crowned by Victory, Fame flying over them with her trumpet, Clio writing, the kneeling city, a captive.
inline void triomphe(Relief& r) {
  // the palms and the eagle at the top, the shields and the hanging behind
  r.fan({0.1, 10.55, 0.3}, 0.05, 1.05, 3.2, 8, 0.2);
  r.fan({-0.1, 10.55, 0.3}, 2.05, 3.05, 3.0, 8, 0.2);
  r.lump({-0.3, 11.65, 0.3}, 0.5, 0.42, 0.26, 6);
  r.lump({3.05, 8.75, 0.3}, 1.25, 1.35, 0.2, 7);
  r.drape({{2.35, 7.7, 0.35}, {3.2, 7.65, 0.4}, {3.95, 7.7, 0.35}}, {0.9, 1.0, 0.9}, 0.14, 6);
  // Fame, flying flat across the top, her legs and drapery trailing to the left
  r.wing({-0.1, 9.75, 0.6}, 4.1, 3.4, 4.1, 10);
  r.drape({{0.1, 8.95, 1.0}, {-1.1, 8.3, 1.1}, {-2.3, 7.7, 1.1}, {-3.55, 6.75, 0.9}}, {0.75, 1.1, 1.05, 0.5}, 0.24, 5);
  {
    Pose p = mkPose({-0.85, 8.5, 1.05}, {0.45, 9.55, 1.0}, {0.75, 10.75, 1.0});
    p.k = 0.88;
    p.armL = A2({-0.45, 10.55, 1.05}, {-1.9, 10.85, 1.0});
    p.armR = A2({1.5, 9.35, 1.05}, {2.05, 9.15, 1.05});
    figure(r, p);
  }
  r.tube({0.55, 10.9, 1.1}, {-3.15, 11.15, 0.95}, 0.05, 0.12, 4, 0.8);     // the trumpet
  r.tube({1.25, 10.05, 1.15}, {2.95, 8.45, 1.1}, 0.09, 0.09, 4, 0.8);      // her staff
  // Napoleon at the centre on his rock, in his long cloak, his laurel over his head in Victory's hand
  r.lump({0.1, 0.45, 0.9}, 2.4, 0.75, 0.5, 8);
  {
    Pose p = mkPose({0, 3.65, 1.35}, {-0.05, 5.8, 1.4}, {-0.1, 7.15, 1.5});
    p.k = 1;
    p.armL = A2({-1.35, 5.0, 1.45}, {-2.7, 4.25, 1.4});
    p.armR = A2({0.8, 4.85, 1.65}, {0.65, 5.75, 1.7});
    p.legL = A2({-0.4, 2.1, 1.45}, {-0.3, 1.0, 1.4});
    p.legR = A2({0.7, 2.1, 1.45}, {1.15, 1.0, 1.35});
    p.skirt = Skirt{{0.05, 1.9, 1.5}, 1.3};
    figure(r, p);
  }
  r.tube({0.65, 5.85, 1.95}, {1.0, 3.8, 1.95}, 0.09, 0.08, 4, 0.7);        // the sword held upright
  r.lump({-0.05, 7.95, 1.5}, 0.42, 0.14, 0.2, 5);                          // the laurel
  // Victory to his left, crowning him, a palm in her other hand
  r.wing({2.65, 6.2, 0.45}, 0.1, 1.2, 1.9, 7);
  r.wing({1.75, 6.5, 0.45}, 1.6, 2.6, 1.3, 6);
  {
    Pose p = mkPose({2.35, 3.95, 1.05}, {2.35, 5.7, 1.1}, {2.45, 6.85, 1.15});
    p.k = 0.92;
    p.armL = A2({1.35, 6.65, 1.2}, {0.45, 7.85, 1.35});
    p.armR = A2({3.3, 4.55, 1.1}, {3.5, 3.45, 1.1});
    p.skirt = Skirt{{2.6, 0.2, 1.1}, 1.35};
    figure(r, p);
  }
  r.fan({3.55, 3.3, 0.8}, 1.3, 1.75, 2.9, 5, 0.12);
  // Clio with her tablet behind on the left, the city kneeling in her mural crown in front
  {
    Pose p = mkPose({-2.55, 3.05, 0.6}, {-2.35, 4.85, 0.65}, {-2.55, 6.1, 0.7});
    p.k = 0.85;
    p.armL = A2({-3.1, 5.15, 0.8}, {-3.75, 4.85, 0.85});
    p.armR = A2({-1.7, 3.95, 0.8}, {-2.45, 3.95, 0.95});
    p.skirt = Skirt{{-3.2, 0.5, 0.6}, 1.05};
    figure(r, p);
  }
  r.face({-4.2, 3.25, 0.7}, {-3.1, 3.05, 0.9}, {-3.45, 5.3, 0.9}, {-4.45, 5.5, 0.7}, {0, 0.1, 1});   // the tablet
  {
    Pose p = mkPose({-2.9, 1.45, 1.15}, {-2.35, 2.75, 1.2}, {-1.65, 3.8, 1.3});
    p.k = 0.92;
    p.armL = A2({-2.7, 1.8, 1.4}, {-1.05, 0.85, 1.45});
    p.armR = A2({-1.25, 2.65, 1.3}, {-1.25, 1.55, 1.3});
    p.legR = A2({-1.2, 0.85, 1.35}, {-2.5, 0.2, 1.25});
    p.skirt = Skirt{{-3.15, 0.1, 1.15}, 1.15};
    figure(r, p);
  }
  r.lump({-1.7, 4.3, 1.3}, 0.52, 0.28, 0.3, 7);    // the crown
  // the captive crouching behind Victory on the right
  {
    Pose p = mkPose({3.75, 1.45, 0.6}, {3.95, 2.75, 0.65}, {4.3, 3.55, 0.7});
    p.k = 0.8;
    p.helmet = true;
    p.armR = A2({4.55, 2.35, 0.65}, {4.35, 1.5, 0.65});
    p.legR = A2({4.45, 1.15, 0.7}, {3.9, 0.12, 0.65});
    figure(r, p);
  }
}

// arc-de-triomphe.ts:236-290 Etex. The young man at bay, the rearing horse and its falling rider behind him, the Genius of the Future over them.
inline void resistance(Relief& r) {
  // the Genius, frontal, his wings up on either side
  r.wing({1.0, 9.9, 0.4}, -1.35, 1.05, 3.3, 10);
  r.wing({-1.0, 9.9, 0.4}, M_PI + 1.35, M_PI - 1.05, 3.3, 10);
  {
    Pose p = mkPose({-0.05, 8.1, 0.65}, {0, 9.7, 0.7}, {0, 11.15, 0.8});
    p.k = 0.9;
    p.armL = A2({-1.2, 9.05, 0.8}, {-2.1, 8.3, 0.85});
    p.armR = A2({0.85, 8.75, 0.8}, {0.4, 8.1, 0.9});
    p.skirt = Skirt{{0.6, 6.5, 0.7}, 0.8};
    figure(r, p);
  }
  r.lump({0, 12.0, 0.75}, 0.2, 0.35, 0.2, 5);   // the topknot
  // the horse, rearing to the viewer's left, its forelegs folded at the left, its quarters at the right
  beastOf(r, {2.75, 3.65, 0.55}, {-1.45, 5.35, 0.65}, {-2.05, 7.45, 0.75}, {-2.75, 5.85, 0.95},
          {L3({-1.75, 4.7, 0.8}, {-3.4, 4.75, 0.9}, {-3.65, 3.7, 1.0}), L3({-1.45, 4.5, 0.6}, {-3.05, 3.65, 0.8}, {-4.05, 2.95, 0.85})},
          {{3.3, 3.85, 0.5}, {4.35, 3.25, 0.6}, {4.55, 1.75, 0.5}, {4.05, 0.35, 0.35}}, 1.3);
  r.drape({{-2.1, 7.5, 0.5}, {-1.2, 7.35, 0.75}, {0.0, 7.0, 0.7}}, {0.4, 0.7, 0.5}, 0.14, 4);  // the mane
  // the cloak thrown out at the lower left
  r.drape({{-2.1, 3.45, 0.7}, {-3.25, 2.6, 0.75}, {-4.3, 1.75, 0.65}, {-4.35, 0.4, 0.5}}, {0.55, 1.05, 0.95, 0.7}, 0.3, 5);
  // the rider falling back at the right, an arm up with his broken sword, the other flung down
  {
    Pose p = mkPose({1.75, 5.55, 0.85}, {2.1, 6.75, 0.95}, {3.0, 7.45, 0.95});
    p.k = 0.92;
    p.armL = A2({1.65, 8.15, 0.8}, {2.95, 7.85, 0.85});
    p.armR = A2({3.4, 5.9, 0.95}, {4.35, 4.6, 0.95});
    figure(r, p);
  }
  r.drape({{2.55, 6, 0.65}, {3.45, 5, 0.75}, {3.85, 4.1, 0.6}}, {0.7, 0.8, 0.45}, 0.2, 4);
  // the young warrior in front, feet apart, sword down
  {
    Pose p = mkPose({0.3, 3.75, 1.55}, {0.3, 5.55, 1.6}, {0.25, 6.65, 1.7});
    p.k = 1.04;
    p.armL = A2({-1, 4.55, 1.65}, {-2.1, 3.35, 1.7});
    p.armR = A2({1.15, 4.3, 1.65}, {1.35, 3.15, 1.7});
    p.legL = A2({-1.3, 1.85, 1.65}, {-3.2, 0.12, 1.5});
    p.legR = A2({0.7, 1.85, 1.7}, {1.2, 0.12, 1.6});
    figure(r, p);
  }
  r.tube({-2.1, 3.3, 1.8}, {-2.75, 1.65, 1.8}, 0.12, 0.04, 3, 0.5);
  // the old man crouched at his knee on the left
  {
    Pose p = mkPose({-1.05, 1.15, 1.05}, {-1.15, 2.6, 1.1}, {-1.2, 3.65, 1.25});
    p.k = 0.82;
    p.armR = A2({-0.45, 3.0, 1.45}, {0.25, 3.2, 1.75});
    p.skirt = Skirt{{-0.85, 0.12, 1.0}, 1.2};
    figure(r, p);
  }
  // the mother with her dead child on the right
  {
    Pose p = mkPose({2.05, 1.3, 1.05}, {1.95, 2.55, 1.1}, {1.75, 3.55, 1.15});
    p.k = 0.82;
    p.armL = A2({1.45, 2.1, 1.25}, {1.35, 3.0, 1.4});
    p.armR = A2({2.75, 2.1, 1.2}, {3.1, 1.7, 1.3});
    p.legL = A2({1.5, 0.95, 1.2}, {1.75, 0.12, 1.15});
    p.skirt = Skirt{{2.2, 0.12, 1.05}, 0.9};
    figure(r, p);
  }
  {
    Pose p = mkPose({3.0, 1.55, 1.3}, {2.4, 1.95, 1.35}, {3.65, 1.75, 1.3});
    p.k = 0.5;
    p.legL = A2({2.65, 1.1, 1.35}, {2.55, 0.5, 1.3});
    figure(r, p);
  }
}

// arc-de-triomphe.ts:292-346 Etex. Minerva, the warrior sheathing his sword, the man holding the bull, the mother and children, the ploughman among the wheat.
inline void paix(Relief& r) {
  // the olive on her right, the oak on her left, the cloth and the wheat low down
  r.foliage({-2.35, 9.2, 0.35}, 1.75, 11);
  r.foliage({2.1, 9.7, 0.35}, 1.45, 9);
  r.tube({-1.95, 7.4, 0.3}, {-2.4, 9.0, 0.3}, 0.12, 0.05, 4);
  r.drape({{-1.45, 6.7, 0.65}, {-2.9, 6.2, 0.75}, {-4.05, 5.0, 0.7}, {-3.75, 3.7, 0.5}}, {0.6, 1.0, 1.05, 0.6}, 0.28, 5);
  r.fan({3.15, 1.2, 0.4}, 0.15, 1.45, 3.6, 9, 0.17);
  r.fan({-3.4, 0.25, 0.4}, 1.35, 2.55, 2.4, 6, 0.15);
  // Minerva, frontal, helmeted, her lance in her left hand
  {
    Pose p = mkPose({0.05, 7.4, 0.65}, {-0.1, 9.2, 0.7}, {0, 10.75, 0.85});
    p.k = 0.95;
    p.helmet = true;
    p.armL = A2({-1.2, 8.55, 0.8}, {-1.95, 7.75, 0.85});
    p.armR = A2({1.75, 8.65, 0.75}, {2.85, 8.55, 0.85});
    p.skirt = Skirt{{0.1, 5.95, 0.65}, 1.1};
    figure(r, p);
  }
  r.tube({3.1, 7.2, 0.9}, {2.65, 9.5, 0.85}, 0.07, 0.04, 4);
  // the bull, its head at the right, its rump at the left, one foreleg raised
  beastOf(r, {-3.2, 3.95, 0.55}, {1.45, 5.0, 0.65}, {2.75, 6.75, 0.8}, {2.9, 5.15, 1.05},
          {L3({1.8, 4.3, 0.8}, {3.2, 4.85, 1.0}, {4.0, 4.65, 1.05}), L3({1.3, 4.0, 0.6}, {2.0, 2.9, 0.75}, {2.05, 2.1, 0.75})},
          {{-3.85, 3.8, 0.5}, {-4.1, 2.45, 0.55}, {-3.75, 0.2, 0.45}}, 1.3, true);
  r.tube({2.6, 7.0, 0.95}, {2.05, 7.5, 0.75}, 0.1, 0.03, 4);
  r.tube({3.0, 7.0, 0.95}, {3.4, 7.55, 0.75}, 0.1, 0.03, 4);
  // the man holding it, behind the warrior on the left
  {
    Pose p = mkPose({-1.2, 4.3, 1.05}, {-1.85, 5.75, 1.15}, {-1.65, 7.0, 1.2});
    p.k = 0.9;
    p.armL = A2({-0.75, 5.4, 1.35}, {0.2, 5.65, 1.45});
    p.armR = A2({-0.1, 6.2, 1.25}, {1.45, 7.05, 1.15});
    figure(r, p);
  }
  // the warrior at the front, his sword going home
  {
    Pose p = mkPose({0.25, 3.5, 1.6}, {0.2, 5.1, 1.65}, {0.35, 6.45, 1.75});
    p.k = 1.04;
    p.helmet = true;
    p.armL = A2({-1.0, 4.25, 1.75}, {0.5, 4.75, 1.95});
    p.armR = A2({1.45, 4.25, 1.75}, {1.5, 2.8, 1.8});
    p.legL = A2({-0.45, 1.85, 1.75}, {-1.75, 0.12, 1.55});
    p.legR = A2({0.7, 1.85, 1.75}, {0.55, 0.12, 1.65});
    figure(r, p);
  }
  r.tube({0.5, 4.8, 2.15}, {1.45, 2.5, 2.05}, 0.12, 0.05, 3, 0.5);
  // the mother with her children on the left
  {
    Pose p = mkPose({-2.0, 1.7, 1.05}, {-1.9, 3.0, 1.1}, {-2.1, 4.05, 1.15});
    p.k = 0.86;
    p.armL = A2({-2.7, 2.3, 1.2}, {-2.55, 2.0, 1.45});
    p.armR = A2({-1.05, 2.3, 1.25}, {-1.85, 2.15, 1.5});
    p.skirt = Skirt{{-1.9, 0.12, 1.15}, 1.7};
    figure(r, p);
  }
  r.lump({-2.2, 2.25, 1.55}, 0.65, 0.42, 0.34, 6);
  r.lump({-2.65, 2.5, 1.65}, 0.32, 0.32, 0.26, 5);
  r.lump({-3.2, 3.3, 0.95}, 0.32, 0.34, 0.3, 5);
  // the ploughman bending over his share at the right
  {
    Pose p = mkPose({1.75, 1.35, 1.15}, {2.0, 2.65, 1.2}, {3.1, 3.1, 1.3});
    p.k = 0.9;
    p.armL = A2({2.65, 1.75, 1.35}, {3.65, 0.4, 1.35});
    p.armR = A2({3.3, 2.15, 1.25}, {3.85, 2.1, 1.2});
    p.legR = A2({3.05, 0.5, 1.3}, {1.2, 0.12, 1.25});
    p.skirt = Skirt{{1.6, 0.25, 1.15}, 0.8};
    figure(r, p);
  }
}

// arc-de-triomphe.ts:349-353 The groups drawn by the statue pool as Modly models: their procedural figures are left out.
using GroupFn = void (*)(Relief&);
inline bool inModlyGroups(GroupFn g) { return g == &marseillaise || g == &triomphe || g == &resistance || g == &paix; }

// arc-de-triomphe.ts:355-365 A group, its pedestal and plinth, standing on the wall at x = cx.
inline void pedestal(MeshBuilder& q, double d, double cx, GroupFn group) {
  slab(q, d, cx - 4.55, cx + 4.55, 0, 5.8, 1.35, STONE);
  cove(q, d + 1.35, cx - 4.55, cx + 4.55, 5.05, 5.8, 0, 0.32, BAND);
  slab(q, d, cx - 5.05, cx + 5.05, 5.8, 6.25, 1.85, TRIM);
  leafBand(q, d + 1.85, cx - 5.05, cx + 5.05, 5.8, 6.15, 0.03, 0.42);
  slab(q, d, cx - 4.2, cx + 4.2, 6.25, 6.75, 1.65, STONE);
  slab(q, d, cx - 3.95, cx + 3.95, 6.75, 7.25, 1.5, TRIM);
  slab(q, d, cx - 3.75, cx + 3.75, 7.25, 7.7, 1.4, STONE);
  if (!inModlyGroups(group)) {
    Relief r(q, cx, 7.7, -d - 0.02, STONE, 1.9);
    group(r);
  }
}

// arc-de-triomphe.ts:367-401 A framed high relief: a moulded frame `w` by `h`, a battle in two ranks of figures, a horse if it is that kind of battle.
inline void highRelief(MeshBuilder& q, double d, double cx, double y0, double w, double h, int seed) {
  const double x0 = cx - w / 2, x1 = cx + w / 2;
  flat(q, d, x0, x1, y0, y0 + h, 0.02, shade(STONE, 0.68));
  const std::array<std::array<double, 4>, 4> frame = {{{x0 - 0.4, x1 + 0.4, y0 - 0.4, y0}, {x0 - 0.4, x1 + 0.4, y0 + h, y0 + h + 0.4},
                                                       {x0 - 0.4, x0, y0, y0 + h}, {x1, x1 + 0.4, y0, y0 + h}}};
  for (const auto& f : frame) slab(q, d, f[0], f[1], f[2], f[3], 0.28, TRIM);
  Relief r(q, cx, y0, -d - 0.02, STONE, 0.75);
  const int n = (int)jsRound(w / 1.55);
  for (int i = 0; i < n; i++) {
    const double u = -w / 2 + 0.8 + ((w - 1.6) * i) / std::max(1, n - 1);
    const double s = jsSin(seed * 3.1 + i * 2.17), c = jsCos(seed * 1.7 + i * 1.31);
    const double lean = s * 0.55;
    const V3 hip = {u, 1.65, 0.34};
    const V3 chest = {u + lean * 0.5, 2.75, 0.38};
    const V3 head = {u + lean, 3.55 + c * 0.15, 0.4};
    Pose p = mkPose(hip, chest, head);
    p.k = 0.55;
    p.helmet = i % 3 == 0;
    p.coarse = true;
    p.armL = A2({u - 0.55 + lean, 2.85 + c * 0.5, 0.42}, {u - 0.75 + lean, 3.6 + c * 0.55, 0.42});
    p.armR = A2({u + 0.6, 2.2 + s * 0.3, 0.42}, {u + 0.95, 2.1 + s * 0.8, 0.42});
    p.legL = A2({u - 0.5, 0.9, 0.38}, {u - 0.8, 0.08, 0.32});
    p.legR = A2({u + 0.4, 0.85, 0.38}, {u + 0.7, 0.08, 0.32});
    figure(r, p);
    // the rank behind, heads and shoulders over them, and a flag or a sabre in every other gap
    r.lump({u + 0.75, 3.15 + s * 0.3, 0.15}, 0.3, 0.34, 0.18, 3, true, 2);
    r.tube({u + 0.75, 2.2, 0.12}, {u + 0.75, 3.0 + s * 0.3, 0.12}, 0.34, 0.3, 3, 0.5, true);
    if (i % 2 == 0) r.blade({u + 0.4, 3.2, 0.2}, {u + 0.65 + lean, 4.55, 0.2}, 0.09);
  }
  if (seed % 2 == 1) {
    beastOf(r, {w * 0.12, 1.9, 0.14}, {w * 0.12 + 1.9, 2.2, 0.16}, {w * 0.12 + 2.5, 3.2, 0.2}, {w * 0.12 + 3.05, 2.65, 0.25},
            {L3({w * 0.12 + 1.8, 1.7, 0.16}, {w * 0.12 + 2.1, 0.95, 0.2}, {w * 0.12 + 2.05, 0.1, 0.2}),
             L3({w * 0.12, 1.5, 0.16}, {w * 0.12 - 0.15, 0.9, 0.2}, {w * 0.12 - 0.3, 0.1, 0.2})},
            {{w * 0.12 - 0.5, 2.1, 0.14}, {w * 0.12 - 0.85, 1.1, 0.14}}, 0.48);
  }
}

// arc-de-triomphe.ts:403-416 A Victory lying along the arch, in a spandrel: head toward the keystone, her wing behind, her trumpet or palm. `s` which side.
inline void victory(Relief& r, double s, double R, double y) {
  // in the frame of a spandrel about the arch's centre: along the arch from 60° to 25° above the crown's side
  auto P = [&](double a, double rr, double w) -> V3 { return {s * jsCos(a) * rr, y + jsSin(a) * rr, w}; };
  r.wing(P(0.98, R + 0.95, 0.22), s > 0 ? 0.3 : 2.84, s > 0 ? 1.25 : 1.89, R * 0.22, 6);
  Pose p = mkPose(P(0.62, R + 1.15, 0.34), P(0.88, R + 1.25, 0.36), P(1.08, R + 1.7, 0.38));
  p.k = R * 0.09;
  p.coarse = true;
  p.armL = A2(P(1.08, R + 0.7, 0.4), P(1.3, R + 0.65, 0.4));
  p.armR = A2(P(0.98, R + 2.0, 0.38), P(1.2, R + 2.45, 0.34));
  p.legL = A2(P(0.37, R + 0.95, 0.36), P(0.14, R + 0.55, 0.32));
  p.legR = A2(P(0.4, R + 1.5, 0.34), P(0.18, R + 1.25, 0.3));
  figure(r, p);
}

// arc-de-triomphe.ts:418-489 Everything that is the same on all four faces, above the walls' head: the frieze, the cornice, the attic.
inline void upperWorks(MeshBuilder& q, double d, double hw, int nShields) {
  // the architrave
  slab(q, d, -hw - 0.12, hw + 0.12, PIER, PIER + 0.7, 0.14, TRIM);
  leafBand(q, d + 0.14, -hw - 0.12, hw + 0.12, PIER + 0.62, PIER + 0.9, 0.02, 1.0);
  // the great frieze, its men in low relief on a band a shade darker, the army going out on one side of the middle and home on the other
  const double fy = PIER + 0.9, fh = 2.3;
  flat(q, d, -hw, hw, fy, fy + fh, 0.03, shade(STONE, 0.72));
  Relief r(q, 0, fy + 0.1, -d - 0.03, STONE, 0.3);
  const double pitch = 0.92;
  const int n = (int)std::floor((2 * hw - 0.6) / pitch);
  for (int i = 0; i < n; i++) {
    const double u = -hw + 0.3 + (i + 0.5) * pitch;
    smallFigure(r, u, 0, fh * 0.92, (i * 7) % 11);
  }
  // the head of the frieze
  slab(q, d, -hw - 0.2, hw + 0.2, fy + fh, fy + fh + 0.45, 0.22, TRIM);
  // the cornice: the bed, the consoles, the deep corona and the cymatium
  const double c0 = fy + fh + 0.45;
  cove(q, d + 0.22, -hw - 0.2, hw + 0.2, c0, c0 + 0.5, 0, 0.42, BAND);
  block(q, -hw - 1.7, hw + 1.7, -d - 1.7, -d + 0.02, c0 + 1.3, c0 + 1.95, TRIM);   // the corona; its underside is the soffit
  qd(q, {-hw - 1.7, c0 + 1.25, -d - 1.7}, {hw + 1.7, c0 + 1.25, -d - 1.7}, {hw + 1.7, c0 + 1.25, -d}, {-hw - 1.7, c0 + 1.25, -d}, {0, -1, 0}, SOFFIT, plain);
  const int nc = (int)jsRound((2 * hw + 2.6) / 1.45);
  for (int i = 0; i <= nc; i++) {
    const double x = -hw - 1.3 + ((2 * hw + 2.6) * i) / nc;
    strut(q, {x, c0 + 0.6, -d - 0.1}, {x, c0 + 1.28, -d - 1.45}, 0.42, 0.42, TRIM, plain, false);
    block(q, x - 0.21, x + 0.21, -d - 1.5, -d - 1.2, c0 + 0.9, c0 + 1.3, TRIM);
  }
  cove(q, d + 1.7, -hw - 1.7, hw + 1.7, c0 + 1.95, c0 + 2.5, 0, -0.5, BAND);
  // what stands on it: the heads at every other console
  for (int i = 0; i <= nc; i += 2) {
    const double x = -hw - 1.3 + ((2 * hw + 2.6) * i) / nc;
    Relief a(q, x, c0 + 2.5, -d - 1.2, STONE, 0.4);
    a.lump({0, 0.1, 0.05}, 0.32, 0.36, 0.3, 4);
  }
  // the attic: its plinth, the wall, the shields between panels
  const double a0 = c0 + 2.5;
  slab(q, d, -hw - 0.08, hw + 0.08, a0, a0 + 1.15, 0.2, STONE);
  cove(q, d + 0.2, -hw - 0.08, hw + 0.08, a0 + 1.15, a0 + 1.5, 0, -0.2, TRIM);
  const double top = TOP - 1.9;
  flat(q, d, -hw, hw, a0 + 1.5, top, 0.01, STONE, 0);
  const double pitchS = (2 * hw) / (nShields + 0.25);
  for (int i = 0; i <= nShields; i++) {
    // a sword panel between each pair of shields, and one at each corner
    const double x = -hw + pitchS * 0.125 + i * pitchS;
    const double yc = (a0 + 1.5 + top) / 2;
    flat(q, d, x - 0.6, x + 0.6, yc - 2.5, yc + 2.5, 0.08, TRIM);
    flat(q, d, x - 0.42, x + 0.42, yc - 2.3, yc + 2.3, 0.1, shade(STONE, 0.8));
    strut(q, {x, yc - 1.6, -d - 0.14}, {x, yc + 1.7, -d - 0.14}, 0.14, 0.12, TRIM, plain, false);
    block(q, x - 0.3, x + 0.3, -d - 0.2, -d - 0.08, yc + 0.95, yc + 1.08, TRIM);
    if (i == nShields) break;
    const double sx = x + pitchS / 2;
    Relief s(q, sx, yc, -d - 0.02, STONE, 0.55);
    s.disc({0, 0, 0}, 1.08, 0.3);                // the shield, its rim and its field
    // its garland beneath
    s.tube({-1.15, -0.9, 0}, {0, -1.35, 0.1}, 0.16, 0.08, 3, 0.5, true);
    s.tube({1.15, -0.9, 0}, {0, -1.35, 0.1}, 0.16, 0.08, 3, 0.5, true);
  }
  // the attic's head: a cornice, the dentils, and the crest of palmettes standing along it
  slab(q, d, -hw - 0.15, hw + 0.15, top, top + 0.4, 0.2, TRIM);
  leafBand(q, d + 0.2, -hw - 0.15, hw + 0.15, top + 0.05, top + 0.38, 0.02, 1.1);
  block(q, -hw - 0.85, hw + 0.85, -d - 0.85, -d + 0.02, top + 0.75, top + 1.25, TRIM);
  cove(q, d + 0.2, -hw - 0.85, hw + 0.85, top + 0.4, top + 0.75, 0, 0.65, BAND);
  const int crest = (int)jsRound((2 * hw + 1.7) / 2.3);
  for (int i = 0; i <= crest; i++) {
    const double x = -hw - 0.75 + ((2 * hw + 1.5) * i) / crest;
    Relief cr(q, x, top + 1.25, -d - 0.7, STONE, 0.3);
    if (i % 2) {
      cr.fan({0, 0, 0.1}, 0.6, 2.54, 0.62, 3, 0.16);
    } else {
      cr.lump({0, 0.16, 0.1}, 0.3, 0.26, 0.24, 4);
    }
  }
}

// arc-de-triomphe.ts:491-521 One long face, drawn looking at −z: `right` and `left` are the viewer's.
inline void longFace(MeshBuilder& q, GroupFn right, GroupFn left, int seedR, int seedL) {
  const double d = HZ;
  // the plinth, the wall with its arch
  archedWall(q, d, HX, 0, PIER, GW, GS, STONE, 28);
  for (double s : {-1.0, 1.0}) {
    const double a = s < 0 ? -HX : GW, b = s < 0 ? -GW : HX;
    slab(q, d, a, b, 0, 0.9, 0.3, TRIM);
    cove(q, d + 0.3, a, b, 0.9, 1.25, 0, -0.3, BAND);
    // the string at the pedestals' head
    slab(q, d, a, b, 5.45, 5.8, 0.12, BAND);
    // the impost: the Greek key under its leaf and its cap, breaking at the arch
    const double a2 = a - (s > 0 ? 0 : 0.5), b2 = b + (s > 0 ? 0.5 : 0);
    slab(q, d, a2, b2, 19.9, 21.2, 0.2, TRIM);
    greekKey(q, d + 0.2, a2, b2, 19.95, 1.2, 0.02);
    cove(q, d + 0.2, a2, b2, 21.2, 21.5, 0, 0.28, BAND);
    slab(q, d, a2, b2, 21.5, 21.88, 0.5, TRIM);
    leafBand(q, d + 0.5, a2, b2, 21.52, 21.84, 0.02, 0.5);
    pedestal(q, d, s * 14.85, s > 0 ? right : left);
    highRelief(q, d, s * 14.95, 23.3, 9.7, 5.4, s > 0 ? seedR : seedL);
  }
  // the archivolt, three bands stepped out, its keystone a console
  archBand(q, d, GW, GW + 0.55, GS, 0.15, BAND, 24);
  archBand(q, d, GW + 0.55, GW + 1.25, GS, 0.3, TRIM, 24);
  archBand(q, d, GW + 1.25, GW + 1.45, GS, 0.45, BAND, 24);
  block(q, -0.7, 0.7, -d - 0.75, -d + 0.02, GS + GW - 0.2, GS + GW + 1.75, TRIM);
  // the spandrels' Victories
  Relief sp(q, 0, GS, -d - 0.02, STONE, 0.55);
  victory(sp, 1, GW, 0);
  victory(sp, -1, GW, 0);
  upperWorks(q, d, HX, 11);
}

// arc-de-triomphe.ts:523-558 One short face, looking at −z in its own frame: the transverse arch, a battle over it.
inline void shortFace(MeshBuilder& q, int seed) {
  const double d = HX;
  archedWall(q, d, HZ, 0, PIER, TW, TS, STONE, 20);
  for (double s : {-1.0, 1.0}) {
    const double a = s < 0 ? -HZ : TW, b = s < 0 ? -TW : HZ;
    slab(q, d, a, b, 0, 0.9, 0.3, TRIM);
    cove(q, d + 0.3, a, b, 0.9, 1.25, 0, -0.3, BAND);
    slab(q, d, a, b, 5.45, 5.8, 0.12, BAND);
    // the transverse arch's impost and the panel of the names of victories on each pier
    slab(q, d, a, b, 13.6, 14.46, 0.3, TRIM);
    leafBand(q, d + 0.3, a, b, 13.75, 14.3, 0.02, 0.5);
    const double cx = s * (TW + HZ) / 2;
    flat(q, d, cx - 1.7, cx + 1.7, 6.6, 12.6, 0.06, TRIM);
    flat(q, d, cx - 1.42, cx + 1.42, 6.85, 12.35, 0.08, shade(STONE, 0.84));
    for (int k = 0; k < 6; k++) flat(q, d, cx - 0.95, cx + 0.95, 7.3 + k * 0.82, 7.46 + k * 0.82, 0.09, DEEP);
  }
  archBand(q, d, TW, TW + 0.4, TS, 0.12, BAND, 18);
  archBand(q, d, TW + 0.4, TW + 0.95, TS, 0.25, TRIM, 18);
  block(q, -0.5, 0.5, -d - 0.5, -d + 0.02, TS + TW - 0.15, TS + TW + 1.2, TRIM);
  Relief sp(q, 0, TS, -d - 0.02, STONE, 0.45);
  victory(sp, 1, TW, 0);
  victory(sp, -1, TW, 0);
  // the impost of the great arch runs round: the Greek key above the Victories
  slab(q, d, -HZ, HZ, 19.9, 21.2, 0.2, TRIM);
  greekKey(q, d + 0.2, -HZ, HZ, 19.95, 1.2, 0.02);
  cove(q, d + 0.2, -HZ, HZ, 21.2, 21.5, 0, 0.28, BAND);
  slab(q, d, -HZ, HZ, 21.5, 21.88, 0.5, TRIM);
  leafBand(q, d + 0.5, -HZ, HZ, 21.52, 21.84, 0.02, 0.5);
  highRelief(q, d, 0, 23.3, 17.2, 5.4, seed);
  upperWorks(q, d, HZ, 4);
}

// arc-de-triomphe.ts:560-613 A barrel vault, coffered: `at(theta, t, r)` is its point at angle theta from the springing, t along its length.
inline void vault(MeshBuilder& q, const std::function<V3(double, double, double)>& at, const std::function<V3(double)>& normal, double R,
                  double t0, double t1, int n, int m, double end) {
  auto Q = [&](const V3& a, const V3& b, const V3& c, const V3& d, const V3& nn, const V3& col) { qd(q, a, b, c, d, nn, col, plain); };
  // the plain soffit either end, the ornament band on it, then the coffers between
  const double T0 = t0 + end, T1 = t1 - end;
  const int seg = n * 2;
  for (int i = 0; i < seg; i++) {
    const double a0 = ((double)i / seg) * M_PI, a1 = ((double)(i + 1) / seg) * M_PI, am = (a0 + a1) / 2;
    for (const auto& se : std::array<std::array<double, 2>, 2>{{{t0, T0}, {T1, t1}}}) {
      Q(at(a0, se[0], R), at(a1, se[0], R), at(a1, se[1], R), at(a0, se[1], R), normal(am), BAND);
    }
    for (const auto& se : std::array<std::array<double, 2>, 2>{{{t0 + end * 0.25, t0 + end * 0.75}, {t1 - end * 0.75, t1 - end * 0.25}}}) {
      Q(at(a0, se[0], R - 0.08), at(a1, se[0], R - 0.08), at(a1, se[1], R - 0.08), at(a0, se[1], R - 0.08), normal(am),
        i % 2 ? shade(STONE, 0.72) : shade(STONE, 0.8));
    }
    Q(at(a0, T0, R + 0.14), at(a1, T0, R + 0.14), at(a1, T1, R + 0.14), at(a0, T1, R + 0.14), normal(am), VAULT);
  }
  const double dA = M_PI / n;
  const double dT = (T1 - T0) / m;
  const double rib = 0.13;
  const Rgb ribC = shade(STONE, 0.78);
  // the ribs
  for (int i = 0; i <= n; i++) {
    const double a = i * dA;
    const double hw = rib / R;
    Q(at(a - hw, T0, R), at(a + hw, T0, R), at(a + hw, T1, R), at(a - hw, T1, R), normal(a), ribC);
  }
  for (int j = 0; j <= m; j++) {
    const double t = T0 + j * dT;
    for (int i = 0; i < n; i++) {
      const double a0 = i * dA, a1 = (i + 1) * dA;
      Q(at(a0, t - rib, R), at(a1, t - rib, R), at(a1, t + rib, R), at(a0, t + rib, R), normal((a0 + a1) / 2), ribC);
    }
  }
  // each coffer's stepped frame and its rosette
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < m; j++) {
      const double a0 = i * dA, a1 = (i + 1) * dA, s = T0 + j * dT, e = s + dT;
      const double am = (a0 + a1) / 2, tm = (s + e) / 2;
      const double f = 0.2 * (dT < R * dA ? dT : R * dA);
      const double fa = f / R;
      const Rgb c = shade(STONE, 0.66);
      Q(at(a0 + rib / R, s + rib, R + 0.07), at(a1 - rib / R, s + rib, R + 0.07), at(a1 - rib / R, s + rib + f, R + 0.07), at(a0 + rib / R, s + rib + f, R + 0.07), normal(am), c);
      Q(at(a0 + rib / R, e - rib - f, R + 0.07), at(a1 - rib / R, e - rib - f, R + 0.07), at(a1 - rib / R, e - rib, R + 0.07), at(a0 + rib / R, e - rib, R + 0.07), normal(am), c);
      Q(at(a0 + rib / R, s + rib + f, R + 0.07), at(a0 + rib / R + fa, s + rib + f, R + 0.07), at(a0 + rib / R + fa, e - rib - f, R + 0.07), at(a0 + rib / R, e - rib - f, R + 0.07), normal(am), c);
      Q(at(a1 - rib / R - fa, s + rib + f, R + 0.07), at(a1 - rib / R, s + rib + f, R + 0.07), at(a1 - rib / R, e - rib - f, R + 0.07), at(a1 - rib / R - fa, e - rib - f, R + 0.07), normal(am), c);
      // the rosette, a little raised disc of six petals
      const double rr = std::min(dT, R * dA) * 0.22;
      const V3 ctr = at(am, tm, R - 0.05);
      for (int k = 0; k < 6; k++) {
        const double b0 = (k / 6.0) * M_PI * 2, b1 = ((k + 1) / 6.0) * M_PI * 2;
        auto P = [&](double b) -> V3 { return at(am + (jsCos(b) * rr) / R, tm + jsSin(b) * rr, R + 0.06); };
        Q(ctr, P(b0), P(b1), P(b1), normal(am), k % 2 ? shade(STONE, 0.9) : shade(STONE, 0.82));
      }
    }
  }
}

// arc-de-triomphe.ts:676-690 kit `rotated`, a vertex at a time, appended to out.
inline void arcAppend(MeshBuilder& out, const MeshBuilder& part) {
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (double v : part.positions) out.positions.push_back(v);
  for (double v : part.normals) out.normals.push_back(v);
  for (double v : part.uvs) out.uvs.push_back(v);
  for (double v : part.colors) out.colors.push_back(v);
  for (uint32_t i : part.indices) out.indices.push_back(base + i);
}
inline void arcRotated(MeshBuilder& out, const MeshBuilder& part, double angle) {
  const double c = jsCos(angle), s = jsSin(angle);
  MeshBuilder turned;
  for (size_t i = 0; i < part.positions.size(); i += 3) {
    const double px = part.positions[i], pz = part.positions[i + 2];
    turned.positions.push_back(px * c + pz * s);
    turned.positions.push_back(part.positions[i + 1]);
    turned.positions.push_back(-px * s + pz * c);
    const double nx = part.normals[i], nz = part.normals[i + 2];
    turned.normals.push_back(nx * c + nz * s);
    turned.normals.push_back(part.normals[i + 1]);
    turned.normals.push_back(-nx * s + nz * c);
  }
  for (double v : part.uvs) turned.uvs.push_back(v);
  for (double v : part.colors) turned.colors.push_back(v);
  for (uint32_t v : part.indices) turned.indices.push_back(v);
  arcAppend(out, turned);
}

// arc-de-triomphe.ts:615-674 The passage: both vaults, their jambs with the transverse arch cut through, the names on them, the allegories over the arches.
inline void passage(MeshBuilder& out) {
  // the great vault, along z
  auto gAt = [](double a, double t, double r) -> V3 { return {jsCos(a) * r, GS + jsSin(a) * r, t}; };
  auto gN = [](double a) -> V3 { return {-jsCos(a), -jsSin(a), 0}; };
  vault(out, gAt, gN, GW, -HZ, HZ, 10, 7, 2.3);
  // the great vault's jambs on x = ±GW, facing the passage, cut by the transverse arch
  for (double s : {-1.0, 1.0}) {
    const double x = s * GW;
    MeshBuilder q;
    // drawn in a frame looking at −z, d = 0, then turned: −z becomes the jamb's inward normal
    archedWall(q, 0, HZ, 0, GS, TW, TS, shade(STONE, 0.88), 18);
    archBand(q, 0, TW, TW + 0.45, TS, 0.12, shade(STONE, 0.78), 16);
    // the impost of the transverse arch, carried along the jamb
    for (double p : {-1.0, 1.0}) {
      const double a = p < 0 ? -HZ : TW, b = p < 0 ? -TW : HZ;
      slab(q, 0, a, b, 13.75, 14.46, 0.25, shade(STONE, 0.82));
      slab(q, 0, a, b, 0, 0.9, 0.25, shade(STONE, 0.84));
      // the columns of names, in the jambs between the impost and the plinth
      const double w = b - a;
      const int cols = 5;
      for (int c = 0; c < cols; c++) {
        const double cx = a + (w * (c + 0.5)) / cols;
        for (int k = 0; k < 14; k++) {
          const double hw = 0.42 + 0.14 * jsSin(c * 2.1 + k * 1.7);
          flat(q, 0, cx - hw, cx + hw, 2.0 + k * 0.8, 2.16 + k * 0.8, 0.02, shade(STONE, 0.5));
        }
      }
    }
    // the allegory over the transverse arch: a seated Victory and her genii in low relief
    Relief r(q, 0, 19.05, -0.02, shade(STONE, 0.86), 0.5);
    flat(q, 0, -HZ + 1.8, HZ - 1.8, 18.9, 21.4, 0.015, shade(STONE, 0.62));
    for (int i = -3; i <= 3; i++) {
      if (i == 0) continue;
      smallFigure(r, i * 2.3, 0, 2.2, i + 4, 0.08);
    }
    {
      Pose p = mkPose({0, 0.75, 0.25}, {0, 1.45, 0.26}, {0, 2.05, 0.28});
      p.k = 0.42;
      p.armL = A2({-0.5, 1.5, 0.3}, {-0.95, 1.85, 0.3});
      p.armR = A2({0.5, 1.5, 0.3}, {0.95, 1.85, 0.3});
      p.skirt = Skirt{{0, 0.05, 0.3}, 0.7};
      figure(r, p);
    }
    slab(q, 0, -HZ, HZ, 21.5, GS, 0.35, shade(STONE, 0.84));
    // inside, the frame looks at −z from x = −GW looking +x: turn it so −z points along +x (s < 0) or −x (s > 0)
    MeshBuilder placedQ;
    arcRotated(placedQ, q, s > 0 ? M_PI / 2 : -M_PI / 2);
    for (size_t i = 0; i < placedQ.positions.size(); i += 3) placedQ.positions[i] += x;
    arcAppend(out, placedQ);
  }
  // the transverse vaults, along x between the great jambs and the short faces
  for (double s : {-1.0, 1.0}) {
    const double x0 = s > 0 ? GW : -HX, x1 = s > 0 ? HX : -GW;
    auto tAt = [](double a, double t, double r) -> V3 { return {t, TS + jsSin(a) * r, jsCos(a) * r}; };
    auto tN = [](double a) -> V3 { return {0, -jsSin(a), -jsCos(a)}; };
    vault(out, tAt, tN, TW, x0, x1, 6, 6, 1.3);
    // its jambs, facing each other across it
    for (double p : {-1.0, 1.0}) {
      const double z = p * TW;
      const V3 nn = {0, 0, -p};
      qd(out, {x0, 0, z}, {x1, 0, z}, {x1, TS, z}, {x0, TS, z}, nn, shade(STONE, 0.84), 0);
      qd(out, {x0, 0.9, z - p * 0.2}, {x1, 0.9, z - p * 0.2}, {x1, 0, z - p * 0.2}, {x0, 0, z - p * 0.2}, nn, shade(STONE, 0.78), plain);
      qd(out, {x0, 13.75, z - p * 0.2}, {x1, 13.75, z - p * 0.2}, {x1, TS, z - p * 0.2}, {x0, TS, z - p * 0.2}, nn, shade(STONE, 0.78), plain);
    }
  }
}

// arc-de-triomphe.ts:701-741 The top: the terrace behind its low wall, the visitors' railing, the glass dome over the museum, the stair and lift houses.
inline void terrace(MeshBuilder& out) {
  const double y = TOP - 0.65;
  // a roof deck, pale as IGN's photograph has it, in the crest's shelter
  block(out, -HX - 0.6, HX + 0.6, -HZ - 0.6, HZ + 0.6, y - 1.2, y, hex("#a2978a"));
  const Rgb iron = {0.2, 0.2, 0.2};
  // the railing along the top: posts and two rails, a metre and a half up
  const std::vector<std::pair<V2, V2>> sides = {{V2{-HX + 0.4, -HZ + 0.4}, V2{HX - 0.4, -HZ + 0.4}},
                                                {V2{HX - 0.4, -HZ + 0.4}, V2{HX - 0.4, HZ - 0.4}},
                                                {V2{HX - 0.4, HZ - 0.4}, V2{-HX + 0.4, HZ - 0.4}},
                                                {V2{-HX + 0.4, HZ - 0.4}, V2{-HX + 0.4, -HZ + 0.4}}};
  for (const auto& sd : sides) {
    const V2 a = sd.first, b = sd.second;
    const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
    const int n = (int)jsRound(L / 2.4);
    for (int i = 0; i < n; i++) {
      const double t = (double)i / n;
      const double x = a[0] + (b[0] - a[0]) * t, z = a[1] + (b[1] - a[1]) * t;
      strut(out, {x, y, z}, {x, y + 1.5, z}, 0.06, 0.06, iron, surfaceTag("metal"), false);
    }
    for (double h : {0.75, 1.5}) strut(out, {a[0], y + h, a[1]}, {b[0], y + h, b[1]}, 0.05, 0.05, iron, surfaceTag("metal"), false);
  }
  // the glass dome, 14 m across: IGN's aerial, a little off the centre toward the Champs face
  const double gx = 0, gz = 0.5;
  const Rgb glass = {0.52, 0.6, 0.62};
  const int rings = 4;
  for (int k = 0; k < rings; k++) {
    const double a0 = ((double)k / rings) * M_PI * 0.42, a1 = ((double)(k + 1) / rings) * M_PI * 0.42;
    prism(out, gx, gz, y + jsSin(a0) * 2.6 + 0.3, y + jsSin(a1) * 2.6 + 0.3, jsCos(a0) * 7, 16, shade(glass, k % 2 ? 1 : 0.92),
          surfaceTag("glass"), jsCos(a1) * 7, k == rings - 1);
  }
  prism(out, gx, gz, y, y + 0.3, 7.15, 16, shade(STONE, 0.8), 0, 7.15, false);
  // the stair and lift houses at either end, and the small cabin
  block(out, 13.6, 16.5, -3.2, 3.2, y, y + 2.6, shade(STONE, 0.8));
  block(out, -17.5, -14.5, -2.4, 2.4, y, y + 2.2, shade(STONE, 0.8));
  // the two lamp globes the photograph has on the attic
  for (double x : {-2.0, -1.2}) {
    strut(out, {x, y, HZ - 1.2}, {x, y + 2.1, HZ - 1.2}, 0.08, 0.08, iron, surfaceTag("metal"), false);
    prism(out, x, HZ - 1.2, y + 2.1, y + 2.5, 0.22, 6, {0.92, 0.92, 0.9}, EMIT, 0.2);
  }
}

// arc-de-triomphe.ts:743-747 The Unknown Soldier's tomb constants (off the owner's two photographs, 2026-12-10).
constexpr double TOMB_SLAB_HX = 1.1, TOMB_SLAB_Z0 = -2.4, TOMB_SLAB_Z1 = 1.55, TOMB_SLAB_Y = 0.07, TOMB_BORDER = 0.12;
constexpr double TOMB_PLATE_HX = 0.85, TOMB_PLATE_Z0 = 1.6, TOMB_PLATE_Z1 = 3.15;
constexpr double TOMB_ROSE_Z = 2.38, TOMB_ROSE_R = 0.62, TOMB_ROSE_BOWL = 0.24;
constexpr int TOMB_ROSE_RIBS = 28;
constexpr double TOMB_POST_R = 0.17, TOMB_POST_H = 0.55, TOMB_POST_CAP = 0.08, TOMB_POST_X = 1.8;
const std::array<double, 4> TOMB_POST_ZS = {-2.75, -1.1, 0.55, 2.2};
constexpr double TOMB_HEAD_X = 0.62, TOMB_HEAD_Z = 3.45;
constexpr double TOMB_CHAIN_Y = 0.42, TOMB_CHAIN_SAG = 0.17, TOMB_CHAIN_R = 0.035;
constexpr int TOMB_CHAIN_LINKS = 7;

// arc-de-triomphe.ts:749-750 The inscription's lines, by width in metres, from the head down.
inline const std::array<std::array<double, 2>, 7> EPITAPH = {{{1.0, 0.33}, {0.78, 0.72}, {0.56, 1.25}, {0.34, 1.15}, {0.12, 0.55}, {-0.1, 1.45}, {-0.85, 1.2}}};

// arc-de-triomphe.ts:833-836 The bollard ring's shape, and the Unknown Soldier's flame.
constexpr double RING_R = 56, RING_POST_H = 0.72, RING_POST_R = 0.17, RING_HEAD_R = 0.12, RING_CHAIN_Y = 0.6, RING_SAG = 0.24, RING_CHAIN_R = 0.034;
constexpr int RING_N = 64, RING_LINKS = 8;
constexpr int FLAME_TONGUES = 5;
constexpr double FLAME_H = 0.3, FLAME_R = 0.055, FLAME_SPREAD = 0.06, FLAME_CORE = 0.55, FLAME_CORE_R = 0.08;

// arc-de-triomphe.ts:752-831 The tomb of the Unknown Soldier under the vault, with its flame, posts and chain, wreaths.
inline void tomb(MeshBuilder& out, double g) {
  const Rgb granite = hex("#8f8c85");
  const Rgb brass = {0.62, 0.45, 0.24};
  const Rgb bronze = {0.5, 0.35, 0.18};
  const Rgb darkBronze = {0.17, 0.18, 0.16};
  const double metal = surfaceTag("metal");
  const double top = g + TOMB_SLAB_Y;
  // the slab in its brass border, and the bronze plate the rose stands on
  block(out, -TOMB_SLAB_HX - TOMB_BORDER, TOMB_SLAB_HX + TOMB_BORDER, TOMB_SLAB_Z0 - TOMB_BORDER, TOMB_SLAB_Z1 + TOMB_BORDER, g, top - 0.03, brass);
  block(out, -TOMB_SLAB_HX, TOMB_SLAB_HX, TOMB_SLAB_Z0, TOMB_SLAB_Z1, g, top, granite);
  block(out, -TOMB_PLATE_HX, TOMB_PLATE_HX, TOMB_PLATE_Z0, TOMB_PLATE_Z1, g, top - 0.015, shade(bronze, 1.15));
  // the inscription, letter by letter as dark strokes, read from the foot
  const Rgb ink = shade(granite, 0.45);
  for (const auto& e : EPITAPH) {
    const double z = e[0], w = e[1];
    const double lh = z < -0.5 ? 0.17 : 0.13;
    const int n = (int)std::max(2.0, jsRound(w / 0.12));
    for (int i = 0; i < n; i++) {
      const double x0 = -w / 2 + (i * w) / n + 0.022, x1 = -w / 2 + ((i + 1) * w) / n - 0.022;
      qd(out, {x0, top + 0.015, z - lh / 2}, {x1, top + 0.015, z - lh / 2}, {x1, top + 0.015, z + lh / 2}, {x0, top + 0.015, z + lh / 2},
         {0, 1, 0}, ink, surfaceTag("granite"));
    }
  }
  // the rose: a low bronze drum, its sunburst of ribs, the dark bowl
  prism(out, 0, TOMB_ROSE_Z, g, top + 0.07, TOMB_ROSE_R, 32, bronze, metal, TOMB_ROSE_R * 0.95);
  for (int i = 0; i < TOMB_ROSE_RIBS; i++) {
    const double a = ((double)i / TOMB_ROSE_RIBS) * M_PI * 2;
    strut(out, {jsCos(a) * (TOMB_ROSE_BOWL + 0.04), top + 0.075, TOMB_ROSE_Z + jsSin(a) * (TOMB_ROSE_BOWL + 0.04)},
          {jsCos(a) * TOMB_ROSE_R * 0.92, top + 0.07, TOMB_ROSE_Z + jsSin(a) * TOMB_ROSE_R * 0.92}, 0.012, 0.012, shade(bronze, 1.3), metal, false);
  }
  prism(out, 0, TOMB_ROSE_Z, top + 0.07, top + 0.13, TOMB_ROSE_BOWL, 20, shade(bronze, 0.7), metal, TOMB_ROSE_BOWL * 0.92);
  prism(out, 0, TOMB_ROSE_Z, top + 0.13, top + 0.132, TOMB_ROSE_BOWL * 0.8, 20, {0.05, 0.04, 0.03}, metal);
  // the flame out of the bowl: an orange sheath, a pale core
  const double fy = top + 0.13;
  for (int i = 0; i < FLAME_TONGUES; i++) {
    const double a = ((double)i / FLAME_TONGUES) * M_PI * 2 + 0.4;
    const double h = FLAME_H * (0.55 + 0.45 * std::fabs(jsSin(i * 2.3 + 1)));
    prism(out, jsCos(a) * FLAME_SPREAD, TOMB_ROSE_Z + jsSin(a) * FLAME_SPREAD, fy, fy + h, FLAME_R, 5, {1, 0.62, 0.18}, EMIT, 0.005);
  }
  prism(out, 0, TOMB_ROSE_Z, fy, fy + FLAME_CORE, FLAME_CORE_R, 6, {1, 0.93, 0.62}, EMIT, 0.008);
  // the plaque at the foot, its bronze half-round
  prism(out, 0, TOMB_SLAB_Z0 - 0.75, g, g + 0.02, 0.55, 16, bronze, metal);
  // the posts and their chain: down each side, then in to the two posts across the head
  std::array<std::vector<P2d>, 2> posts;
  for (int k = 0; k < 2; k++) {
    const double sx = k == 0 ? -1 : 1;
    for (double z : TOMB_POST_ZS) posts[k].push_back({sx * TOMB_POST_X, z});
    posts[k].push_back({sx * TOMB_HEAD_X, TOMB_HEAD_Z});
  }
  auto postAt = [&](const P2d& pt) {
    prism(out, pt[0], pt[1], g, g + TOMB_POST_H, TOMB_POST_R, 4, darkBronze, metal, TOMB_POST_R, false, M_PI / 4);
    prism(out, pt[0], pt[1], g + TOMB_POST_H, g + TOMB_POST_H + TOMB_POST_CAP, TOMB_POST_R, 4, darkBronze, metal, 0.02, true, M_PI / 4);
  };
  auto hang = [&](const P2d& a, const P2d& b) {
    V3 prev = {a[0], g + TOMB_CHAIN_Y, a[1]};
    for (int i = 1; i <= TOMB_CHAIN_LINKS; i++) {
      const double t = (double)i / TOMB_CHAIN_LINKS;
      const double sag = TOMB_CHAIN_SAG * (1 - (2 * t - 1) * (2 * t - 1));
      const V3 p = {a[0] + (b[0] - a[0]) * t, g + TOMB_CHAIN_Y - sag, a[1] + (b[1] - a[1]) * t};
      strut(out, prev, p, TOMB_CHAIN_R, TOMB_CHAIN_R, darkBronze, metal, false);
      prev = p;
    }
  };
  for (int k = 0; k < 2; k++) {
    for (const auto& pt : posts[k]) postAt(pt);
    for (size_t i = 1; i < posts[k].size(); i++) hang(posts[k][i - 1], posts[k][i]);
  }
  hang(posts[0].back(), posts[1].back());
  // the wreaths against the posts: rings of poppies on straw, and sprays of white, pink and blue among leaves
  const Rgb poppy = {0.78, 0.06, 0.05}, straw = {0.6, 0.52, 0.25}, leaf = {0.18, 0.32, 0.14};
  const double stucco = surfaceTag("stucco");
  for (double sx : {-1.0, 1.0}) {
    for (double z : {-2.1, 0.05}) {
      const double x = sx * (TOMB_POST_X + 0.4);
      for (int i = 0; i < 12; i++) {
        const double a = ((double)i / 12) * M_PI * 2, cx = x + jsCos(a) * 0.27, cz = z + jsSin(a) * 0.27;
        prism(out, cx, cz, g, g + 0.07, 0.1, 5, straw, stucco, 0.09);
        prism(out, cx, cz, g + 0.07, g + 0.14, 0.09, 5, i % 4 ? poppy : shade(poppy, 0.6), stucco, 0.05);
      }
    }
    const std::array<std::pair<double, Rgb>, 3> sprays = {{{-1.45, {0.93, 0.91, 0.86}}, {1.3, {0.88, 0.5, 0.62}}, {2.85, {0.25, 0.4, 0.82}}}};
    for (const auto& sp : sprays) {
      const double z = sp.first;
      const Rgb c = sp.second;
      const double x = sx * (TOMB_POST_X - 0.32);
      prism(out, x, z, g, g + 0.09, 0.26, 7, leaf, stucco, 0.22);
      for (int i = 0; i < 5; i++) {
        const double a = i * 1.26, cx = x + jsCos(a) * 0.12, cz = z + jsSin(a) * 0.12;
        prism(out, cx, cz, g + 0.08, g + 0.16 + (i % 2) * 0.03, 0.07, 5, c, stucco, 0.03);
      }
    }
  }
}

// arc-de-triomphe.ts:838-871 The ring of stone bollards and sagging chains on the place, and the inner ring of dark posts.
inline void rings(MeshBuilder& out, const Fit& fit, double g) {
  auto at = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : g; };
  const Rgb granite = hex("#a7a299");
  const Rgb iron = {0.07, 0.07, 0.075};
  const double metal = surfaceTag("metal");
  const double R = RING_R;
  const int n = RING_N;
  auto P = [&](int k) -> P2d { return {jsCos((k / (double)n) * M_PI * 2) * R, jsSin((k / (double)n) * M_PI * 2) * R}; };
  for (int k = 0; k < n; k++) {
    const P2d pa = P(k), pb = P(k + 1);
    const double x = pa[0], z = pa[1], x1 = pb[0], z1 = pb[1];
    const double y = at(x, z), y1 = at(x1, z1);
    // the post, a little tapered, and its rounded head
    prism(out, x, z, y - 0.1, y + RING_POST_H, RING_POST_R, 8, granite, 0, RING_POST_R * 0.85, false);
    prism(out, x, z, y + RING_POST_H, y + RING_POST_H + 0.07, RING_POST_R * 0.85, 8, granite, 0, RING_HEAD_R, false);
    prism(out, x, z, y + RING_POST_H + 0.07, y + RING_POST_H + 0.12, RING_HEAD_R, 8, granite, 0, 0.03);
    // the chain, hung in a catenary of short links from post to post
    V3 prev = {x, y + RING_CHAIN_Y, z};
    for (int i = 1; i <= RING_LINKS; i++) {
      const double t = (double)i / RING_LINKS;
      const double sag = RING_SAG * (1 - (2 * t - 1) * (2 * t - 1));
      const V3 p = {x + (x1 - x) * t, y + (y1 - y) * t + RING_CHAIN_Y - sag, z + (z1 - z) * t};
      strut(out, prev, p, RING_CHAIN_R, RING_CHAIN_R, iron, metal, false);
      prev = p;
    }
  }
  const int m = 56;
  for (int k = 0; k < m; k++) {
    const double x = jsCos((k / (double)m) * M_PI * 2) * 39, z = jsSin((k / (double)m) * M_PI * 2) * 39;
    const double y = at(x, z);
    prism(out, x, z, y - 0.1, y + 0.7, 0.07, 6, iron, metal, 0.06, false);
    prism(out, x, z, y + 0.7, y + 0.76, 0.06, 6, iron, metal, 0.02);
  }
}

// arc-de-triomphe.ts:873-894 The place round it, laid on the ground in rings. Hollow round the arch's own feet.
inline void place(MeshBuilder& out, const Fit& fit, double g) {
  auto at = [&](double x, double z) -> double { return (fit.groundAt ? fit.groundAt(x, z) : g) + 0.1; };
  const Rgb flags = hex("#7d766b");
  const Rgb setts = hex("#625a54");
  const int n = 96;
  const std::vector<std::pair<double, Rgb>> radii = {{4, flags}, {8, flags}, {11, flags}, {13, flags}, {16, flags}, {19.5, flags}, {22.5, flags},
                                                     {26, flags}, {32, flags}, {39, flags}, {47.5, setts}, {56.2, setts}};
  for (size_t j = 0; j < radii.size(); j++) {
    const double r1 = radii[j].first, r0 = j ? radii[j - 1].first : 0;
    const Rgb c = radii[j].second;
    for (int i = 0; i < n; i++) {
      const double a0 = ((double)i / n) * M_PI * 2, a1 = ((double)(i + 1) / n) * M_PI * 2;
      auto P = [&](double r, double a) -> V3 {
        const double x = jsCos(a) * r, z = jsSin(a) * r;
        return {x, at(x, z), z};
      };
      const double tag = surfaceTag("granite");
      // (none under the arch itself: the passage has its own pavement and the tomb)
      auto inside = [&](double r, double a) -> bool { return std::fabs(jsCos(a) * r) < HX && std::fabs(jsSin(a) * r) < HZ; };
      if (inside(r0, a0) && inside(r1, a0) && inside(r1, a1) && inside(r0, a1)) continue;
      qd(out, P(r0, a0), P(r1, a0), P(r1, a1), P(r0, a1), {0, 1, 0}, c, tag);
    }
  }
}

// arc-de-triomphe.ts:896-927 The whole monument.
inline void arcDeTriomphe(MeshBuilder& out, const Fit& fit) {
  const double g = fit.grade ? *fit.grade : 0.5;
  // the Champs-Élysées' face is −z (front 116), the Marseillaise on the viewer's right
  MeshBuilder champs;
  longFace(champs, &marseillaise, &triomphe, 1, 2);
  arcAppend(out, champs);
  // the Grande Armée's, turned half round: the Résistance on the viewer's right
  MeshBuilder armee;
  longFace(armee, &resistance, &paix, 3, 4);
  arcRotated(out, armee, M_PI);
  // the two short faces, each with its one long battle
  for (const auto& sa : std::array<std::pair<double, int>, 2>{{{M_PI / 2, 5}, {-M_PI / 2, 6}}}) {
    MeshBuilder s;
    shortFace(s, sa.second);
    arcRotated(out, s, sa.first);
  }
  passage(out);
  // the solid over the vault and under the corona, closing the top of everything
  block(out, -HX, HX, -HZ, HZ, PIER, TOP - 1.9, shade(STONE, 0.9));
  terrace(out);
  // the pavement through the passage, a hand above the ground the model is sunk in, and the tomb on it
  const Rgb floor = hex("#6f6d67");
  double fy = g + 0.06;
  for (const P2d& pt : std::vector<P2d>{{0, -HZ - 1}, {0, HZ + 1}, {-HX - 1, 0}, {HX + 1, 0}}) {
    const double v = (fit.groundAt ? fit.groundAt(pt[0], pt[1]) : g) + 0.11;
    fy = jsMax(fy, v);
  }
  qd(out, {-GW, fy, -HZ}, {GW, fy, -HZ}, {GW, fy, HZ}, {-GW, fy, HZ}, {0, 1, 0}, floor, surfaceTag("granite"));
  for (double s : {-1.0, 1.0}) {
    const double x0 = s > 0 ? GW : -HX, x1 = s > 0 ? HX : -GW;
    qd(out, {x0, fy, -TW}, {x1, fy, -TW}, {x1, fy, TW}, {x0, fy, TW}, {0, 1, 0}, floor, surfaceTag("granite"));
  }
  tomb(out, fy);
  rings(out, fit, g);
  place(out, fit, g);
}

}  // namespace arc_ts

using arc_ts::arcDeTriomphe;

}  // namespace geo
