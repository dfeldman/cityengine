// landmarks/sf/bay-bridge.ts — the San Francisco–Oakland Bay Bridge, west span: bayBridge (far level) and bayBridgeNear (rider level).
// Line-by-line, `// bay-bridge.ts:N` tags. File-local TS names live in geo::bay_bridge_ts. The frame constants, bayLowerY/bayUpperY, HELIX
// and BAY_BIKEWAY are in downtown_bridges.hpp (bridges.ts). TS `let NEAR` is bay_bridge_ts::NEAR. The TS `fit` is unused by the builder.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "models.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "golden_gate.hpp"
#include "sf_bridges.hpp"
#include "../models.hpp"
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace bay_bridge_ts {

using downtown_bridges::BAY_ANCHOR_HALF;
using downtown_bridges::BAY_BETWEEN;
using downtown_bridges::BAY_MAIN;
using downtown_bridges::BAY_SIDE;
using downtown_bridges::BAY_BIKEWAY;
using downtown_bridges::HELIX;
using downtown_bridges::bayLowerY;
using downtown_bridges::bayUpperY;

// bay-bridge.ts:31-35
inline const Rgb STEEL{0.7, 0.72, 0.74};
inline const Rgb STEEL_DARK{0.56, 0.58, 0.6};
inline const Rgb CONCRETE{0.74, 0.72, 0.68};
inline const Rgb RUST{0.46, 0.36, 0.28};
inline const Rgb ROAD{0.24, 0.24, 0.25};

// bay-bridge.ts:37-45
constexpr double TRUSS = 11;
constexpr double TOWER_TOP = 160;
constexpr double SADDLE = 156;
constexpr double LEG_X = 14;
constexpr double CABLE_X = 11.5;

// bay-bridge.ts:44 — the towers' positions along the bridge
inline const std::array<double, 4> TOWERS{{-(BAY_ANCHOR_HALF + BAY_SIDE + BAY_MAIN), -(BAY_ANCHOR_HALF + BAY_SIDE), BAY_ANCHOR_HALF + BAY_SIDE,
                                           BAY_ANCHOR_HALF + BAY_SIDE + BAY_MAIN}};
// bay-bridge.ts:45
constexpr double END = BAY_ANCHOR_HALF + BAY_SIDE + BAY_MAIN + BAY_SIDE;

// bay-bridge.ts:51 — the NEAR level flag (TS `let NEAR`); set only by bayBridgeNear
inline bool NEAR = false;

// bay-bridge.ts:58 — True over open water in the middle of one of the two main spans, well clear of any tower
inline bool isMainSpan(double z) {
  return (z > TOWERS[0] + 20 && z < TOWERS[1] - 20) || (z > TOWERS[2] + 20 && z < TOWERS[3] - 20);
}

// bay-bridge.ts:63 — the cable's height at z: parabolas over the main spans, flatter curves down the side spans
inline double cableY(double z) {
  const double a = std::fabs(z);
  const double t2 = BAY_ANCHOR_HALF + BAY_SIDE;   // the inner tower
  const double t3 = t2 + BAY_MAIN;                // the outer tower
  // (the low points and the anchorages ride on the deck, which is on a grade)
  const double low = bayUpperY(jsSign(z) * (t2 + t3) / 2) + 2.5;
  const double anchorY = bayUpperY(a < t2 ? 0 : jsSign(z) * END) + 1;
  if (a < t2) {
    const double t = (a - BAY_ANCHOR_HALF) / BAY_SIDE;
    return anchorY + (SADDLE - anchorY) * jsMax(0, t) - 12 * jsSin(M_PI * jsMax(0, jsMin(1, t)));
  }
  if (a <= t3) {
    const double u = (a - (t2 + t3) / 2) / (BAY_MAIN / 2);
    return low + (SADDLE - low) * u * u;
  }
  const double t = jsMin(1, (a - t3) / BAY_SIDE);
  return SADDLE + (anchorY - SADDLE) * t - 12 * jsSin(M_PI * t);
}

// bay-bridge.ts:83 — A leg's braced frame: two chords 18 m apart along the bridge, laced with X's between y0 and y1
inline void legFrame(MeshBuilder& out, double x, double zc, double y0, double y1, int panels, double chord) {
  const double zA = zc - 9;
  const double zB = zc + 9;
  gg::beam(out, {x, y0, zA}, {x, y1, zA}, chord, chord, STEEL);
  gg::beam(out, {x, y0, zB}, {x, y1, zB}, chord, chord, STEEL);
  for (int i = 0; i < panels; i++) {
    const double ya = y0 + ((y1 - y0) * i) / panels;
    const double yb = y0 + ((y1 - y0) * (i + 1)) / panels;
    gg::beam(out, {x, ya, zA}, {x, yb, zB}, 1.4, 1.4, STEEL);
    gg::beam(out, {x, ya, zB}, {x, yb, zA}, 1.4, 1.4, STEEL);
    gg::beam(out, {x, yb, zA}, {x, yb, zB}, 1.2, 1.2, STEEL_DARK);
  }
}

// bay-bridge.ts:97
inline void tower(MeshBuilder& out, double zc) {
  const double top = bayUpperY(zc);
  // the caisson, its rust-stained waterline and the pedestal on it
  box(out, 0, 2, zc, 34, 2, 18, RUST, 0);
  box(out, 0, 7, zc, 30, 3, 15, CONCRETE, 0);
  for (int side : {-1, 1}) {
    const double x = side * LEG_X;
    legFrame(out, x, zc, 10, top - TRUSS - 2, 2, 3.6);
    legFrame(out, x, zc, top + 2, TOWER_TOP - 10, 4, 3.2);
    // through the deck: the chords continue as solid posts
    for (double zf : {-9.0, 9.0}) box(out, x, top - TRUSS / 2, zc + zf, 1.8, TRUSS / 2 + 2, 1.8, STEEL, 0);
    // the cap: the saddle housing, with its openings
    box(out, x, TOWER_TOP - 5, zc, 2.6, 5, 10.5, STEEL, 0);
    box(out, x + side * 2.65, TOWER_TOP - 5, zc, 0.1, 2.2, 4.5, STEEL_DARK, 0);
  }
  // across the bridge: struts under the deck, high up, and an X over the top between the caps
  for (double y : {top - TRUSS - 3, 118.0, TOWER_TOP - 11.0}) {
    for (double zf : {-9.0, 9.0}) gg::beam(out, {-LEG_X, y, zc + zf}, {LEG_X, y, zc + zf}, 2, 2.4, STEEL);
  }
  for (double zf : {-9.0, 9.0}) {
    gg::beam(out, {-LEG_X, 118, zc + zf}, {LEG_X, TOWER_TOP - 11, zc + zf}, 1.4, 1.4, STEEL);
    gg::beam(out, {LEG_X, 118, zc + zf}, {-LEG_X, TOWER_TOP - 11, zc + zf}, 1.4, 1.4, STEEL);
  }
}

// bay-bridge.ts:123-127
constexpr double UPPER_HALF = 10;
constexpr double LOWER_HALF = 9.5;
constexpr double TRUSS_X = 10.2;
inline const Rgb PAINT{0.86, 0.86, 0.82};
inline const std::array<V2, 4> UVB{{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}};

// bay-bridge.ts:129 — the lanes: five each way, 3.6 m, a broken white line between them (the near level only)
inline void lanes(MeshBuilder& out, double half, double z0, double z1, const std::function<double(double)>& y) {
  auto stripe = [&](double x, double za, double zb, double w) {
    const double ya = y(za) + 0.04;
    const double yb = y(zb) + 0.04;
    out.quad({{V3{x - w, yb, zb}, V3{x + w, yb, zb}, V3{x + w, ya, za}, V3{x - w, ya, za}}}, V3{0, 1, 0}, UVB, PAINT, 0);
  };
  for (double z = std::ceil(z0 / 12) * 12; z + 3 <= z1; z += 12) {
    for (double x : {-5.4, -1.8, 1.8, 5.4}) stripe(x, z, z + 3, 0.07);
  }
  // port only: the deck's joints, a steel comb every 80 m and a tarred seam every 20
  for (double z = std::ceil(z0 / 20) * 20; z + 0.3 <= z1; z += 20) {
    const bool big = std::fmod(std::fabs(jsRound(z / 20)), 4) == 0; const double w = big ? 0.22 : 0.05, ya = y(z - w) + 0.03, yb = y(z + w) + 0.03, h = half - 0.1;
    out.quad({{V3{-h, yb, z + w}, V3{h, yb, z + w}, V3{h, ya, z - w}, V3{-h, ya, z - w}}}, V3{0, 1, 0}, UVB, big ? Rgb{0.4, 0.4, 0.41} : Rgb{0.12, 0.12, 0.12}, 0);
  }
  // the solid edge lines
  for (double z = z0; z < z1; z += 20) {
    for (int side : {-1, 1}) stripe(side * (half - 0.9), z, jsMin(z1, z + 20), 0.07);
  }
}

// bay-bridge.ts:146 — the two roadways from z0 to z1 (the upper from upperFrom), and the truss they hang in
inline void deck(MeshBuilder& out, double z0, double z1, double upperFrom) {
  const double panel = 20;   // seen from across the city: the truss's rhythm, not its every member
  // The roadways: each a slab on its profile (slopedSlab). Tessellated for a rider (finer on the near level).
  for (double z = z0; z < z1; z += 4 * panel) {
    const double zg = jsMin(z1, z + 4 * panel);
    const double maxEdge = NEAR ? 4 : (isMainSpan((z + zg) / 2) ? 16 : 6);
    const double zu = jsMax(z, upperFrom);
    if (zu < zg) slopedSlab(out, 0, UPPER_HALF, zu, zg + 0.02, bayUpperY, 0.6, ROAD, 0, maxEdge);
    slopedSlab(out, 0, LOWER_HALF, z, zg + 0.02, bayLowerY, 0.6, ROAD, 0, maxEdge);
    for (int side : {-1, 1}) {
      // the upper deck's railing, and the lower's kerb inside the truss
      if (zu < zg) gg::beam(out, {side * (UPPER_HALF + 0.3), bayUpperY(zu) + 0.6, zu}, {side * (UPPER_HALF + 0.3), bayUpperY(zg) + 0.6, zg}, 0.16, 1.2, STEEL, false);
      if (NEAR) gg::beam(out, {side * (LOWER_HALF + 0.2), bayLowerY(z) + 0.45, z}, {side * (LOWER_HALF + 0.2), bayLowerY(zg) + 0.45, zg}, 0.3, 0.9, CONCRETE, false);
    }
    if (NEAR) {
      if (zu < zg) lanes(out, UPPER_HALF, zu, zg, bayUpperY);
      lanes(out, LOWER_HALF, z, zg, bayLowerY);
    }
  }
  for (double z = z0; z < z1; z += panel) {
    const double za = z;
    const double zb = jsMin(z1, z + panel);
    const double zm = (za + zb) / 2;
    const double ta = bayUpperY(za);
    const double tb = bayUpperY(zb);
    const bool span = zm > -END && zm < END;
    const long long rk = (long long)jsRound(za / panel);
    // under the upper roadway, the floor beams a rider on the lower one looks up at
    if (NEAR && za >= upperFrom) gg::beam(out, {-TRUSS_X, ta - 1.1, za}, {TRUSS_X, ta - 1.1, za}, 0.5, 1, STEEL_DARK, false);
    if (!span) {
      // a bent every other panel: two columns outside the lower roadway up to the upper one, and a beam under each
      if (rk % 2 != 0) continue;
      const double top = za >= upperFrom ? ta - 0.6 : bayLowerY(za) - 0.6;
      for (int side : {-1, 1}) box(out, side * (TRUSS_X + 1.2), top / 2, za, 1.1, top / 2, 1.1, CONCRETE, 0);
      box(out, 0, bayLowerY(za) - 1.4, za, TRUSS_X + 2.3, 0.8, 1.2, CONCRETE, 0);
      if (za >= upperFrom) box(out, 0, ta - 1.4, za, TRUSS_X + 2.3, 0.8, 1.2, CONCRETE, 0);
      continue;
    }
    bool nearTower = false;
    for (double t : TOWERS) {
      if (std::fabs(zm - t) < 11) nearTower = true;
    }
    if (nearTower) continue;
    // the truss's depth: from the upper roadway down past the lower one
    const double bottom = BAY_BETWEEN + 1.5;
    for (int side : {-1, 1}) {
      const double x = side * TRUSS_X;
      gg::beam(out, {x, ta, za}, {x, tb, zb}, 0.8, 1, STEEL, false);
      gg::beam(out, {x, ta - bottom, za}, {x, tb - bottom, zb}, 0.8, 1, STEEL, false);
      const bool up = rk % 2 == 0;
      gg::beam(out, {x, up ? ta - bottom : ta, za}, {x, up ? tb : tb - bottom, zb}, 0.5, 0.5, STEEL, false);
      gg::beam(out, {x, ta - bottom, za}, {x, ta, za}, 0.4, 0.4, STEEL_DARK, false);
    }
  }
}

inline void deck(MeshBuilder& out, double z0, double z1) { deck(out, z0, z1, z0); }

// bay-bridge.ts:201 — the cables, two to a side, and the suspenders
TUNE(double, BEAD, 0.8); TUNE(double, DECK_BULB, 1.0);   // PORT-ONLY: half sizes of the lights, m: larger than true, or they are thinner than a pixel from the Embarcadero
inline void cables(MeshBuilder& out) {
  const double step = 16;
  for (double x : {-CABLE_X, CABLE_X}) {
    for (double z = -END; z < END; z += step) {
      const double z1 = jsMin(END, z + step);
      if (std::fabs(z) < BAY_ANCHOR_HALF && std::fabs(z1) < BAY_ANCHOR_HALF) continue;   // into the anchorage
      // (the two cables side by side, as one member two cables wide)
      gg::beam(out, {x + jsSign(x) * 0.45, cableY(z), z}, {x + jsSign(x) * 0.45, cableY(z1), z1}, 1.7, 0.8, STEEL, false);
    }
  }
  // PORT-ONLY: the lights on the suspenders (white, on the north side only, as the real ones hang) and the lamps along the upper deck
  constexpr double BEAD_EVERY = 9, BEAD_ROW = 8, DECK_EVERY = 45; const Rgb WHITE_LED{0.93, 0.96, 1.0}, DECK_LAMP{1.0, 0.86, 0.62};
  for (double z = -END + 6; z < END - 6; z += BEAD_EVERY) {
    if (std::fabs(z) < BAY_ANCHOR_HALF + 4) continue; const double top = cableY(z), road = bayUpperY(z);
    for (double y = top; y > road + 3; y -= BEAD_ROW) box(out, CABLE_X + 1.5, y, z, BEAD, BEAD, BEAD, WHITE_LED, EMIT);
  }
  for (double z = -END + 20; z < END; z += DECK_EVERY) if (std::fabs(z) > BAY_ANCHOR_HALF) for (int side : {-1, 1}) box(out, side * (CABLE_X - 1.2), bayUpperY(z) + 8.5, z, DECK_BULB, DECK_BULB * 0.7, DECK_BULB, DECK_LAMP, EMIT);
  // the suspenders
  for (double z = -END + 6; z < END - 6; z += 18) {
    bool skip = std::fabs(z) < BAY_ANCHOR_HALF + 4;
    for (double t : TOWERS) {
      if (std::fabs(z - t) < 11) skip = true;
    }
    if (skip) continue;
    const double top = cableY(z);
    const double road = bayUpperY(z);
    if (top - road < 1.5) continue;
    for (int side : {-1, 1}) box(out, side * (CABLE_X + 0.45), (top + road) / 2, z, 0.08, (top - road) / 2, 0.08, STEEL_DARK, 0);
  }
}

// bay-bridge.ts:222 — A rough wooded island: a dome of rings, green above a rocky shore
inline void island(MeshBuilder& out, double cx, double cz, double r, double h) {
  const int rings = 6;
  const int sides = 18;
  for (int j = 0; j < rings; j++) {
    const double t0 = (double)j / rings;
    const double t1 = (double)(j + 1) / rings;
    const double r0 = r * jsCos((t0 * M_PI) / 2);
    const double r1 = r * jsCos((t1 * M_PI) / 2);
    const double y0 = h * jsSin((t0 * M_PI) / 2);
    const double y1 = h * jsSin((t1 * M_PI) / 2);
    const Rgb c = j == 0 ? Rgb{0.5, 0.46, 0.38} : Rgb{0.3, 0.38, 0.24};
    for (int i = 0; i < sides; i++) {
      const double a0 = ((double)i / sides) * M_PI * 2;
      const double a1 = ((double)(i + 1) / sides) * M_PI * 2;
      auto wob = [](double a, double k) -> double { return 1 + 0.12 * jsSin(a * 3 + k) + 0.06 * jsSin(a * 7); };
      auto P = [&](double a, double rr, double y, double k) -> V3 {
        return {cx + jsSin(a) * rr * wob(a, k), y, cz + jsCos(a) * rr * 0.8 * wob(a, k)};
      };
      out.quad({{P(a0, r0, y0, j), P(a1, r0, y0, j), P(a1, r1, y1, j + 1), P(a0, r1, y1, j + 1)}},
               V3{jsSin((a0 + a1) / 2), 0.6, jsCos((a0 + a1) / 2)}, UVB, c, 0);
    }
  }
}

// bay-bridge.ts:278 — One housing of a shore anchorage, either side of the roadways (Art Deco concrete, battered plinth)
inline void shoreAnchorage(MeshBuilder& out, double x, double z, double H) {
  const double HX = 5, HZ = 26;
  const Rgb DARK{0.6, 0.6, 0.58}, LIGHT{0.8, 0.8, 0.77};
  const double P = 2.5;   // the plinth
  box(out, x, P / 2, z, HX + 0.8, P / 2, HZ + 0.8, DARK, 0);
  const double top = H - 4;
  box(out, x, (P + top) / 2, z, HX, (top - P) / 2, HZ, CONCRETE, 0);
  // the pilasters standing proud, the recessed panels between them darker
  for (double k = -HZ + 2; k <= HZ - 2 + 1e-6; k += 4) {
    for (int s : {-1, 1}) box(out, x + s * (HX + 0.25), (P + top) / 2, z + k, 0.25, (top - P) / 2, 0.55, LIGHT, 0);
  }
  for (double k = -HX + 1.5; k <= HX - 1.5 + 1e-6; k += 3.5) {
    for (int s : {-1, 1}) box(out, x + k, (P + top) / 2, z + s * (HZ + 0.25), 0.55, (top - P) / 2, 0.25, LIGHT, 0);
  }
  for (int s : {-1, 1}) {
    box(out, x + s * (HX + 0.03), (P + top) / 2 - 1, z, 0.02, (top - P) / 2 - 2, HZ - 1, DARK, 0);
    box(out, x, (P + top) / 2 - 1, z + s * (HZ + 0.03), HX - 1, (top - P) / 2 - 2, 0.02, DARK, 0);
  }
  // a band of fluting under the crown, the crown stepped in twice, and the housing the cables run down into
  box(out, x, top - 0.6, z, HX + 0.6, 0.6, HZ + 0.6, LIGHT, 0);
  box(out, x, top + 1, z, HX + 0.2, 1, HZ + 0.2, CONCRETE, 0);
  box(out, x, top + 2.8, z, HX - 1, 0.8, HZ - 2, LIGHT, 0);
  box(out, x, top + 3.8, z, HX - 2.2, 0.4, HZ - 6, CONCRETE, 0);
}

// bay-bridge.ts:304-309 — how far the near level's roadways run
constexpr double NEAR_FROM = -1662;
constexpr double NEAR_UPPER_FROM = -1636;
constexpr double NEAR_TO = 1560;
inline const Rgb BIKE_LANE{0.52, 0.27, 0.23};
constexpr double BIKE_HALF = 2;

// bay-bridge.ts:317 — THE BAY BRIDGE BIKEWAY: the helix, the boardwalk and the two bridges across, drawn from BAY_BIKEWAY's points
inline void bikeway(MeshBuilder& out) {
  auto strip = [&](const std::vector<downtown_bridges::XZY>& pts) {
    for (size_t i = 1; i < pts.size(); i++) {
      const downtown_bridges::XZY a = pts[i - 1];
      const downtown_bridges::XZY b = pts[i];
      const double l = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
      const double rx = (b.z - a.z) / l;
      const double rz = -(b.x - a.x) / l;
      auto at = [&](const downtown_bridges::XZY& q, double side, double dy) -> V3 {
        return {q.x + rx * side * BIKE_HALF, q.y + dy, q.z + rz * side * BIKE_HALF};
      };
      out.quad({{at(b, -1, 0), at(b, 1, 0), at(a, 1, 0), at(a, -1, 0)}}, V3{0, 1, 0}, UVB, BIKE_LANE, 0);
      out.quad({{at(a, -1, -0.5), at(a, 1, -0.5), at(b, 1, -0.5), at(b, -1, -0.5)}}, V3{0, -1, 0}, UVB, CONCRETE, 0);
      out.quad({{at(b, 1, -0.5), at(a, 1, -0.5), at(a, 1, 0), at(b, 1, 0)}}, V3{rx, 0, rz}, UVB, CONCRETE, 0);
      out.quad({{at(a, -1, -0.5), at(b, -1, -0.5), at(b, -1, 0), at(a, -1, 0)}}, V3{-rx, 0, -rz}, UVB, CONCRETE, 0);
      for (int side : {-1, 1}) {
        const V3 p0 = at(a, side * 1.03, 1.1);
        const V3 p1 = at(b, side * 1.03, 1.1);
        gg::beam(out, p0, p1, 0.08, 0.08, STEEL, false);
        gg::beam(out, at(a, side * 1.03, 0.5), at(b, side * 1.03, 0.5), 0.05, 0.05, STEEL, false);
        if (i % 2 == 0) gg::beam(out, at(a, side * 1.03, 0), p0, 0.06, 0.06, STEEL, false);
      }
    }
  };
  for (const auto& w : BAY_BIKEWAY) strip(w.points);
  // the helix's structure: a core, posts round the outside, and arms under the ramp to both
  double mx = -std::numeric_limits<double>::infinity();
  for (const auto& w : BAY_BIKEWAY) {
    for (const auto& q : w.points) mx = jsMax(mx, q.y);
  }
  const double top = mx + 2;
  const int n = 8;
  for (int k = 0; k < n; k++) {
    const double a0 = (2 * M_PI * k) / n;
    const double a1 = (2 * M_PI * (k + 1)) / n;
    auto P = [&](double a, double r, double y) -> V3 { return {HELIX.x + r * jsCos(a), y, HELIX.z + r * jsSin(a)}; };
    out.quad({{P(a0, 5, -1), P(a1, 5, -1), P(a1, 5, top), P(a0, 5, top)}}, V3{jsCos((a0 + a1) / 2), 0, jsSin((a0 + a1) / 2)}, UVB, CONCRETE, 0);
  }
  std::vector<const downtown_bridges::BayWay*> helix;
  for (const auto& w : BAY_BIKEWAY) {
    if (w.points.size() > 40) helix.push_back(&w);
  }
  const double postR = HELIX.r + 0.3 * (HELIX.landTurns + HELIX.upperTurns) + 3;
  for (int k = 0; k < 12; k++) {
    const double a = (2 * M_PI * k) / 12;
    const double px = HELIX.x + postR * jsCos(a);
    const double pz = HELIX.z + postR * jsSin(a);
    gg::beam(out, {px, -1, pz}, {px, top, pz}, 0.7, 0.7, STEEL, true);
    // under each pass of the ramp at this angle, an arm from the core to the post
    for (const downtown_bridges::BayWay* w : helix) {
      for (size_t i = 1; i < w->points.size(); i++) {
        const downtown_bridges::XZY q = w->points[i];
        const downtown_bridges::XZY p = w->points[i - 1];
        const double aq = jsAtan2(q.z - HELIX.z, q.x - HELIX.x);
        const double ap = jsAtan2(p.z - HELIX.z, p.x - HELIX.x);
        const double da = std::fmod(aq - a + 3 * M_PI, 2 * M_PI) - M_PI;
        const double dp = std::fmod(ap - a + 3 * M_PI, 2 * M_PI) - M_PI;
        if (!(da >= 0 && dp < 0)) continue;
        gg::beam(out, {HELIX.x + 5 * jsCos(a), q.y - 0.7, HELIX.z + 5 * jsSin(a)}, {px, q.y - 0.7, pz}, 0.35, 0.5, STEEL_DARK, false);
      }
    }
  }
  // the boardwalk on piles
  const std::vector<downtown_bridges::XZY>& walk = BAY_BIKEWAY[0].points;
  for (size_t i = 0; i + 1 < walk.size(); i++) {
    const downtown_bridges::XZY a = walk[i];
    const downtown_bridges::XZY b = walk[i + 1];
    const double m = jsMax(1, jsRound(jsHypot({b.x - a.x, b.z - a.z}) / 8));
    for (int j = 0; j < (int)m; j++) {
      const double t = j / m;
      box(out, a.x + (b.x - a.x) * t, (a.y + (b.y - a.y) * t - 0.5 - 2) / 2, a.z + (b.z - a.z) * t, 0.3, (a.y + (b.y - a.y) * t - 0.5 + 2) / 2, 0.3, RUST, 0);
    }
  }
}

}  // namespace bay_bridge_ts

// bay-bridge.ts:243 — the far level, for the skyline
inline void bayBridge(MeshBuilder& out, const Fit& /*fit*/) {
  using namespace bay_bridge_ts;
  for (double zc : TOWERS) tower(out, zc);
  // the central anchorage: a tall concrete block, battered, its top at the deck where the four cables go in
  const double crest = bayUpperY(0);
  box(out, 0, 3, 0, 32, 3, BAY_ANCHOR_HALF + 4, RUST, 0);
  box(out, 0, (crest - TRUSS - 4) / 2 + 3, 0, 28, (crest - TRUSS - 4) / 2 - 3, BAY_ANCHOR_HALF, CONCRETE, 0);
  for (int side : {-1, 1}) box(out, side * 17, crest - 2, 0, 5, 7, BAY_ANCHOR_HALF - 4, CONCRETE, 0);
  cables(out);
  if (!NEAR) {
    deck(out, -END, END);
    // Yerba Buena Island: a wooded hill 105 m high and a kilometre across, drawn roughly
    island(out, 0, END + 480, 560, 105);
    return;
  }
  // bay-bridge.ts:262 — For a rider: the roadways run on as far as OSM's two long bridge ways do, and the anchorage on each shore
  deck(out, NEAR_FROM, NEAR_TO, NEAR_UPPER_FROM);
  bikeway(out);
  for (double end : {-END, END}) {
    for (int side : {-1, 1}) shoreAnchorage(out, side * 17, end + jsSign(end) * 22, bayUpperY(end) + 4);
  }
}

// bay-bridge.ts:376 — the near level: the same builder with NEAR set
inline void bayBridgeNear(MeshBuilder& out, const Fit& fit) {
  bay_bridge_ts::NEAR = true;
  bayBridge(out, fit);
  bay_bridge_ts::NEAR = false;
}

}  // namespace geo
