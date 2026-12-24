// landmarks/sf/districts/transbay.ts — salesforceTransitCenter: the Transit Center, Salesforce Park on its roof, the gondola,
// the lifts and the bridge from the tower (lmT22). Line by line; `// transbay.ts:N` tags. The grounds and decks side channels are
// real (MeshBuilder::grounds / decks); sign() is a documented no-op (signage.hpp). GONDOLA_TRACK and SALESFORCE_LIFTS are
// src/city/sf/bridges.ts's, reproduced here.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "models.hpp"
#include "tower.hpp"
#include "golden_gate.hpp"
#include "fit.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt22 {
namespace transbay_ts {

constexpr double PI = 3.141592653589793;
constexpr double DECK = 21;  // transbay.ts:36
constexpr double SKIN_BOT = 6.2;
constexpr double SKIN_TOP = 22.4;
constexpr double GROUND = 5.4;
constexpr double BUS = 13.5;
inline const Rgb SKIN{0.94, 0.93, 0.90};
inline const Rgb SKIN_ALT{0.86, 0.86, 0.85};
inline const Rgb STEEL{0.80, 0.81, 0.82};
inline const Rgb DARK_GLASS{0.20, 0.23, 0.27};
inline const Rgb PALE_GLASS{0.70, 0.81, 0.83};
inline const Rgb PAVING{0.74, 0.72, 0.67};
inline const Rgb LAWN{0.27, 0.38, 0.19};
inline const Rgb MEADOW{0.40, 0.42, 0.26};
inline const Rgb BED{0.33, 0.27, 0.21};
inline const Rgb GRAVEL{0.58, 0.52, 0.42};
inline const Rgb WATER{0.28, 0.42, 0.45};
inline const Rgb REED{0.34, 0.40, 0.25};
inline const Rgb PLAY{0.24, 0.30, 0.33};
inline const Rgb CONCRETE{0.72, 0.71, 0.68};
inline double METAL() { return surfaceTag("metal"); }
inline double GLASS() { return surfaceTag("glass"); }
inline double STONE() { return surfaceTag("concrete"); }

// src/city/sf/bridges.ts:298 the loop's skin plan and GONDOLA_TRACK / SALESFORCE_LIFTS
constexpr double BR_SKIN_HZ = 28;
constexpr double BR_LOOP_IN = 6.2;
inline double brSkinW(double x) { return BR_SKIN_HZ * (1 + 0.058 * jsSin(x / 33) + 0.03 * jsSin(x / 12.5 + 1.1)); }
inline V3 brLoopSide(double x, double side) { return {x, side * (brSkinW(x) - BR_LOOP_IN), 21 + 0.05}; }
struct Lift { double x, z; };
inline const Lift SALESFORCE_LIFTS[3] = {{122.8, -0.1}, {-95.6, -2.1}, {-193.5, -1.7}};

// transbay.ts:71
inline std::vector<P2> skinRing(double hx, double hz, double inset = 0, int n = 76) {
  const double a = std::max(1.0, hx - hz);
  const double r = std::max(1.0, hz - inset);
  auto w = [&](double x) { return std::max(1.0, hz * (1 + 0.058 * jsSin(x / 33) + 0.03 * jsSin(x / 12.5 + 1.1)) - inset); };
  std::vector<P2> pts;
  for (int i = 0; i <= n; i++) { const double x = -a + (2 * a * i) / n; pts.push_back({x, -w(x)}); }
  for (int i = 1; i < 10; i++) { const double t = ((double)i / 10) * PI; pts.push_back({a + jsSin(t) * r, -w(a) * jsCos(t)}); }
  for (int i = n; i >= 0; i--) { const double x = -a + (2 * a * i) / n; pts.push_back({x, w(x)}); }
  for (int i = 1; i < 10; i++) { const double t = ((double)i / 10) * PI; pts.push_back({-a - jsSin(t) * r, w(-a) * jsCos(t)}); }
  return pts;
}

// transbay.ts:88
inline double skinTop(double x) { return SKIN_TOP + 2.3 * jsSin(x / 41 + 0.4) + 0.7 * jsSin(x / 17); }

// transbay.ts:91
inline V3 outward(const P2& p, double a) {
  const double dx = p.x - std::max(-a, std::min(a, p.x));
  double L = jsHypot({dx, p.z});
  if (!(L != 0) || std::isnan(L)) L = 1;
  return {dx / L, 0, p.z / L};
}

// transbay.ts:98
inline std::vector<P2> oval(double cx, double cz, double rx, double rz, int n = 14) {
  std::vector<P2> pts;
  for (int i = 0; i < n; i++) {
    const double t = ((double)i / n) * PI * 2;
    pts.push_back({cx + jsSin(t) * rx, cz + jsCos(t) * rz});
  }
  return pts;
}

// transbay.ts:112
inline std::vector<P2> lozenge(double cx, double cz, double rx, double rz) {
  const double a = std::max(0.0, rx - rz);
  std::vector<P2> pts{{cx - a, cz - rz}, {cx + a, cz - rz}};
  for (int i = 1; i < 7; i++) { const double t = ((double)i / 7) * PI; pts.push_back({cx + a + jsSin(t) * rz, cz - rz * jsCos(t)}); }
  pts.push_back({cx + a, cz + rz}); pts.push_back({cx - a, cz + rz});
  for (int i = 1; i < 7; i++) { const double t = ((double)i / 7) * PI; pts.push_back({cx - a - jsSin(t) * rz, cz + rz * jsCos(t)}); }
  return pts;
}

// transbay.ts:127
inline const double WELLS[10][3] = {
  {-195.7, 2.6, 7.0}, {-174.3, 6.6, 4.9}, {-141.4, 9.8, 6.0}, {-103.4, 4.9, 7.0},
  {-23.9, 6.0, 4.4}, {-6.6, 17.0, 3.7}, {16.1, 4.6, 4.4},
  {84.2, 9.8, 6.0}, {120.9, 2.9, 4.7}, {160.4, 12.8, 15.3},
};
constexpr double GRAND_HALL = -73.3;

inline TowerFace blank(const Rgb& wall, const char* material) { TowerFace f; f.kind = FaceKind::blank; f.wall = wall; f.material = material; return f; }
inline TowerFace bands(const Rgb& wall, const Rgb& glass, double floor, double solid) {
  TowerFace f; f.kind = FaceKind::bands; f.wall = wall; f.glass = glass; f.floor = floor; f.solid = solid; f.material = "concrete"; return f;
}
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// transbay.ts:145
inline void transitCenter(MeshBuilder& out, const Fit& fit) {
  const double hx = std::max(60.0, fit.hx);
  const double hz = std::max(12.0, fit.hz);
  const double a = hx - hz;
  const std::vector<P2> ring = skinRing(hx, hz);
  const std::vector<P2> lip = skinRing(hx, hz, 0.8);

  capPolygon(out, skinRing(hx, hz, 3.2, 26), GROUND, {0.34, 0.34, 0.33}, STONE());  // transbay.ts:166
  for (double x = -a - hz + 6; x < a + hz - 6; x += 3.5) {  // transbay.ts:169 the soffit's ribs
    const double half = std::max(2.0, (std::abs(x) > a ? std::sqrt(std::max(0.0, hz * hz - std::pow(std::abs(x) - a, 2))) : hz) - 4);
    box(out, x, GROUND - 0.22, 0, 0.12, 0.22, half, SKIN, METAL());
    if (std::fmod(jsRound(x / 3.5), 2) == 0) for (double zl : {-half * 0.5, 0.0, half * 0.5}) box(out, x + 1.75, GROUND - 0.06, zl, 0.5, 0.05, 0.5, {0.98, 0.96, 0.88}, METAL());
  }
  out.grounds.push_back(skinRing(hx, hz, 0.4, 40));  // transbay.ts:176
  const std::vector<P2> col = skinRing(hx, hz, 0.9, 34);
  for (const P2& p : col) prism(out, p.x, p.z, 0, SKIN_BOT + 0.4, 0.55, 6, SKIN, METAL());

  for (size_t i = 0; i < ring.size(); i++) {  // transbay.ts:182 the skin
    const P2& p = ring[i];
    const P2& q = ring[(i + 1) % ring.size()];
    const V3 n = outward({(p.x + q.x) / 2, (p.z + q.z) / 2}, a);
    const double yp = skinTop(p.x);
    const double yq = skinTop(q.x);
    out.quad({V3{p.x, SKIN_BOT, p.z}, V3{q.x, SKIN_BOT, q.z}, V3{q.x, yq, q.z}, V3{p.x, yp, p.z}}, n, UV, i % 2 == 0 ? SKIN : SKIN_ALT, METAL());
    const double k = 0.12;  // transbay.ts:191 its inside face
    out.quad({V3{p.x - n[0] * k, SKIN_BOT, p.z - n[2] * k}, V3{q.x - n[0] * k, SKIN_BOT, q.z - n[2] * k}, V3{q.x - n[0] * k, yq, q.z - n[2] * k}, V3{p.x - n[0] * k, yp, p.z - n[2] * k}},
             V3{-n[0], 0, -n[2]}, UV, SKIN_ALT, METAL());
    const P2& lp = lip[i];  // transbay.ts:195 the skin's thickness
    const P2& lq = lip[(i + 1) % lip.size()];
    out.quad({V3{p.x, yp, p.z}, V3{q.x, yq, q.z}, V3{lq.x, yq, lq.z}, V3{lp.x, yp, lp.z}}, V3{0, 1, 0}, UV, SKIN, METAL());
  }

  faceBand(out, skinRing(hx, hz, 2.4, 26), GROUND, BUS, bands({0.42, 0.42, 0.41}, DARK_GLASS, 4.2, 0.55));  // transbay.ts:202
  faceBand(out, skinRing(hx, hz, 2.4, 26), BUS, DECK, bands({0.46, 0.46, 0.45}, DARK_GLASS, 3.8, 0.6));

  for (double s : {-1.0, 1.0}) {  // transbay.ts:206 the bus ramp
    gg::beam(out, {a + hz - 4, BUS, s * 8}, {a + hz + 46, 4.5, s * 8}, 0.9, 0.7, CONCRETE);
  }
  out.quad({V3{a + hz - 4, BUS + 0.9, -8}, V3{a + hz + 46, 5.4, -8}, V3{a + hz + 46, 5.4, 8}, V3{a + hz - 4, BUS + 0.9, 8}}, V3{0, 1, 0}, UV, CONCRETE, STONE());
  for (double x = a + hz + 2; x < a + hz + 44; x += 11) {
    const double y = BUS - ((x - (a + hz - 4)) / 50) * 9;
    box(out, x, y / 2, 0, 1.1, y / 2, 1.1, CONCRETE, STONE());
  }
}

inline const Rgb PLAZA_PAVING{0.38, 0.37, 0.34};  // transbay.ts:233
inline const Rgb LOOP_PATH{0.50, 0.45, 0.37};
inline const Rgb CURB{0.55, 0.54, 0.51};
inline const Rgb TIMBER{0.52, 0.38, 0.25};
inline const Rgb BENCH{0.44, 0.33, 0.22};
inline const Rgb LAMP{0.24, 0.25, 0.26};
inline const Rgb JET{0.80, 0.90, 0.95};
inline const Rgb PLAY_A{0.86, 0.42, 0.18};
inline const Rgb PLAY_B{0.18, 0.52, 0.72};
inline const Rgb FLOWER_A{0.36, 0.26, 0.30};
inline const Rgb FLOWER_B{0.42, 0.34, 0.20};
constexpr double MISSION = -1;  // transbay.ts:451

// transbay.ts:410
inline void pergola(MeshBuilder& out, double x, double z, double w, double d) {
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) prism(out, x + sx * (w / 2 - 0.4), z + sz * (d / 2 - 0.4), DECK, DECK + 3.2, 0.14, 6, SKIN, METAL());
  for (double sz : {-1.0, 1.0}) box(out, x, DECK + 3.25, z + sz * (d / 2 - 0.4), w / 2, 0.12, 0.08, TIMBER, STONE());
  for (int k = 0; k <= (int)std::floor(w / 0.6); k++) box(out, x - w / 2 + k * 0.6, DECK + 3.42, z, 0.05, 0.06, d / 2, TIMBER, STONE());
}

// transbay.ts:417
inline void playground(MeshBuilder& out, double x, double z, double r) {
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) box(out, x - 6 + sx * 1.4, DECK + 1.8, z + sz * 1.4, 0.08, 1.8, 0.08, PLAY_B, METAL());
  box(out, x - 6, DECK + 2.0, z, 1.5, 0.08, 1.5, PLAY_A, STONE());
  box(out, x - 6, DECK + 3.7, z, 1.6, 0.06, 1.6, PLAY_A, STONE());
  gg::beam(out, {x - 4.5, DECK + 2.0, z}, {x + 1, DECK + 0.4, z}, 0.4, 0.06, PLAY_A);
  const V3 top{x + 6, DECK + 4.2, z};
  box(out, x + 6, DECK + 2.1, z, 0.07, 2.1, 0.07, PLAY_B, METAL());
  for (int k = 0; k < 8; k++) {
    const double t = ((double)k / 8) * PI * 2;
    gg::beam(out, {x + 6 + jsCos(t) * std::min(4.0, r), DECK + 0.1, z + jsSin(t) * std::min(4.0, r) * 0.7}, top, 0.03, 0.03, {0.85, 0.82, 0.72});
  }
}

// transbay.ts:434
inline void boardwalk(MeshBuilder& out, double x0, double x1, double z) {
  const double mid = (x0 + x1) / 2;
  box(out, mid, DECK + 0.62, z, std::abs(x1 - x0) / 2, 0.06, 1.0, TIMBER, STONE());
  for (double x = std::min(x0, x1); x <= std::max(x0, x1); x += 2.5) for (double s : {-1.0, 1.0}) {
    box(out, x, DECK + 0.32, z + s * 0.9, 0.06, 0.3, 0.06, TIMBER, STONE());
    box(out, x, DECK + 1.1, z + s * 1.0, 0.04, 0.45, 0.04, STEEL, METAL());
  }
}

// (port) for the free rider: what of the roof carries a wheel. kind 0 paving, 1 lawn, 2 gravel; wall: a house up to y
struct RoofPiece { std::vector<P2> ring; double y; int kind; bool wall; };
inline thread_local std::vector<RoofPiece>* roofPieces = nullptr;
inline void roofPiece(const std::vector<P2>& ring, double y, int kind = 0, bool wall = false) { if (roofPieces) roofPieces->push_back({ring, y, kind, wall}); }

// transbay.ts:245
inline void park(MeshBuilder& out, const Fit& fit) {
  const double hx = std::max(60.0, fit.hx);
  const double hz = std::max(12.0, fit.hz);
  const double a = hx - hz;
  const std::vector<P2> deck = skinRing(hx, hz, 2.2);

  capPolygon(out, deck, DECK, PLAZA_PAVING, STONE());  // transbay.ts:252
  roofPiece(skinRing(hx, hz, 2.7), DECK);   // (half a metre inside its balustrade)
  faceBand(out, deck, DECK, DECK + 1.3, blank(PALE_GLASS, "glass"));
  for (size_t i = 0; i < deck.size(); i += 2) box(out, deck[i].x, DECK + 1.32, deck[i].z, 0.06, 0.03, 0.06, STEEL, METAL());

  const std::vector<P2> outer = skinRing(hx, hz, 4.0);  // transbay.ts:258 the path loop
  const std::vector<P2> inner = skinRing(hx, hz, 8.4);
  for (size_t i = 0; i < outer.size(); i++) {
    const size_t j = (i + 1) % outer.size();
    out.quad({V3{outer[i].x, DECK + 0.04, outer[i].z}, V3{outer[j].x, DECK + 0.04, outer[j].z}, V3{inner[j].x, DECK + 0.04, inner[j].z}, V3{inner[i].x, DECK + 0.04, inner[i].z}},
             V3{0, 1, 0}, UV, LOOP_PATH, STONE());
  }

  auto core = [&](double x) { return std::max(2.0, hz * (1 + 0.058 * jsSin(x / 33)) - 9.2); };  // transbay.ts:271
  // plant: 0 'grove', 1 'beds', 2 'none'
  auto bed = [&](double x0, double x1, const Rgb& c, double fill, double off, int plant, double raise = 0.45) {
    const double tag = STONE();
    const double cx = (x0 + x1) / 2;
    const std::vector<P2> ring = lozenge(cx, off * core(cx), (x1 - x0) / 2, core(cx) * fill);
    if (raise > 0) faceBand(out, ring, DECK, DECK + raise, blank(CURB, "concrete"));
    capPolygon(out, ring, DECK + std::max(0.06, raise - 0.05), c, tag); roofPiece(ring, DECK + std::max(0.06, raise - 0.05), &c == &GRAVEL ? 2 : 1);
    if (plant != 2) {
      DeckReq d; d.ring = ring; d.y = DECK + std::max(0.06, raise - 0.05);
      d.hasKeepOff = true; d.keepOff = plant == 0 ? 1.2 : 0.6; d.hasTrees = true; d.trees = plant == 0;
      out.decks.push_back(d);
    }
    return ring;
  };
  const double E = std::min(a - 6, 184.0);

  bed(120, E, GRAVEL, 0.98, 0, 1, 0.3);  // transbay.ts:285 the desert garden
  bed(142, 178, BED, 0.45, 0.42, 1);
  bed(126, 158, BED, 0.38, -0.5, 1);
  bed(160, 176, FLOWER_B, 0.3, -0.45, 1, 0.5);
  bed(86, 118, BED, 0.96, 0, 0, 0.6);  // transbay.ts:290 palms and redwoods
  bed(68, 86, MEADOW, 0.8, 0.1, 0, 0.6);
  bed(38, 64, PLAY, 0.6, -0.15, 2, 0.2);  // transbay.ts:293 the play area
  bed(36, 66, BED, 0.25, 0.7, 0, 0.5);
  playground(out, 51, -0.15 * core(51), core(51) * 0.55);
  bed(-28, 34, LAWN, 0.96, 0, 2, 0.15);  // transbay.ts:297 the great lawn
  bed(-20, 26, FLOWER_A, 0.18, 0.78, 0, 0.5);
  bed(-70, -50, BED, 0.32, 0.62, 0, 0.7);  // transbay.ts:301 the plaza's planters
  bed(-70, -50, BED, 0.32, -0.62, 0, 0.7);
  bed(-110, -88, BED, 0.3, 0.6, 0, 0.7);
  bed(-152, -112, MEADOW, 0.96, 0, 0, 0.4);  // transbay.ts:305 the meadow and the wetland
  bed(-144, -118, FLOWER_B, 0.3, -0.5, 1, 0.5);
  bed(-E, -150, REED, 0.96, 0, 1, 0.25);
  // (port) a pond stands in its bed: a kerb round it from the deck up, the water a hand under the kerb's top and over the bed's earth (as a bare sheet it hung in the air past the bed's end)
  auto pond = [&](double x0, double x1, double rz, double bedTop) {
    const double cx = (x0 + x1) / 2, rx = (x1 - x0) / 2, top = DECK + bedTop + 0.14, kerb = 0.3; const auto rim = lozenge(cx, 0, rx, rz), in = lozenge(cx, 0, rx - kerb, rz - kerb);
    faceBand(out, rim, DECK, top, blank(CURB, "concrete"));
    for (size_t i = 0; i < rim.size(); i++) { const size_t j = (i + 1) % rim.size(); capPolygon(out, {rim[i], rim[j], in[j], in[i]}, top, CURB, STONE()); }
    out.water.push_back(water::poolF(in, top - 0.08, {WATER[0], WATER[1], WATER[2]}));
  };
  pond(-E + 3, -154, core(-172) * 0.55, 0.2);
  boardwalk(out, -E + 6, -154, core(-172) * 0.15);

  auto w = [&](double x) { return hz * (1 + 0.058 * jsSin(x / 33) + 0.03 * jsSin(x / 12.5 + 1.1)); };  // transbay.ts:318 the garden strips
  for (double side : {-1.0, 1.0}) {
    for (double x0 = -a + 4; x0 < a - 8; x0 += 26) {
      const double x1 = std::min(a - 4, x0 + 22);
      if (x1 > -114 && x0 < -30) continue;
      std::vector<P2> strip;
      for (double x = x0; x <= x1 + 0.01; x += 2) strip.push_back({x, side * (w(x) - 8.7)});
      for (double x = x1; x >= x0 - 0.01; x -= 2) strip.push_back({x, side * (w(x) - 10.9)});
      if (side > 0) std::reverse(strip.begin(), strip.end());
      faceBand(out, strip, DECK, DECK + 0.5, blank(CURB, "concrete"));
      capPolygon(out, strip, DECK + 0.45, BED, STONE()); roofPiece(strip, DECK + 0.45, 1);
      DeckReq d; d.ring = strip; d.y = DECK + 0.45; d.hasKeepOff = true; d.keepOff = 0.5; d.hasTrees = true; d.trees = true; d.hasSpacing = true; d.spacing = 7;
      out.decks.push_back(d);
    }
  }

  for (int k = 0; k < 4; k++) {  // transbay.ts:334 the amphitheatre
    const double r = 16 - k * 3.2;
    const double y = DECK + 0.12 + k * 0.62;
    const std::vector<P2> ringK = oval(-45, 0, r, std::min(r, core(-45)), 16);
    capPolygon(out, ringK, y, k == 3 ? LAWN : CONCRETE, STONE()); roofPiece(ringK, y, k == 3);
    faceBand(out, ringK, y - 0.62, y, blank(CONCRETE, "concrete"));
  }

  box(out, -96, DECK + 2.4, 0, 11, 2.4, 7, PALE_GLASS, GLASS());  // transbay.ts:343 the café
  box(out, -96, DECK + 5.0, 0, 13.5, 0.3, 9.5, SKIN, METAL()); roofPiece({{-107, -7}, {-85, -7}, {-85, 7}, {-107, 7}}, DECK + 4.8, 0, true);
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) box(out, -96 + sx * 13, DECK + 2.4, sz * 9, 0.15, 2.4, 0.15, SKIN, METAL());

  pergola(out, -104, MISSION * 12, 14, 6);  // transbay.ts:348
  pergola(out, -80, -MISSION * 12, 12, 6);

  for (const auto& wl : WELLS) {  // transbay.ts:352 the light wells
    const double x = wl[0], rx = wl[1], rz = wl[2];
    const std::vector<P2> r = oval(x, 0, std::min(rx, 11.0), std::min(rz, core(x) * 0.45), 14);
    faceBand(out, r, DECK + 0.05, DECK + 0.32, blank(PLAZA_PAVING, "concrete"));
    capPolygon(out, r, DECK + 0.62, {0.24, 0.30, 0.34}, GLASS()); roofPiece(oval(x, 0, std::min(rx, 11.0) + 0.6, std::min(rz, core(x) * 0.45) + 0.6, 12), DECK + 1.45, 0, true);
    for (const P2& p : oval(x, 0, std::min(rx, 11.0) + 0.6, std::min(rz, core(x) * 0.45) + 0.6, 12)) {
      box(out, p.x, DECK + 0.9, p.z, 0.07, 0.55, 0.07, STEEL, METAL());
    }
  }

  const double lensX = GRAND_HALL;  // transbay.ts:363 the Grand Hall's oculus
  const std::vector<P2> drum = oval(lensX, 0, 14.5, std::min(11.0, core(lensX) + 7), 20);
  { TowerFace f; f.kind = FaceKind::curtain; f.wall = SKIN; f.glass = PALE_GLASS; f.pitch = 3; f.floor = 3.4; f.solid = 0.2; f.material = "metal";
    faceBand(out, drum, DECK + 0.05, DECK + 3.4, f); }
  capPolygon(out, drum, DECK + 3.5, PALE_GLASS, GLASS());
  for (const P2& p : oval(lensX, 0, 15.3, std::min(11.0, core(lensX) + 7) + 0.8, 16)) {
    box(out, p.x, DECK + 0.6, p.z, 0.07, 0.55, 0.07, STEEL, METAL());
  }

  pond(-146, -114, std::min(4.0, core(-130) * 0.3), 0.35);  // transbay.ts:373 the Bus Jet Fountain
  for (int k = 0; k < 24; k++) {
    const double x = -144 + k * 1.2;
    const double h = 0.8 + 2.6 * std::abs(jsSin(k * 1.7));
    box(out, x, DECK + 0.1 + h / 2, (k % 2 ? 1 : -1) * 0.9, 0.05, h / 2, 0.05, JET, GLASS());
  }

  for (double side : {-1.0, 1.0}) {  // transbay.ts:381 benches and lamps
    for (double x = -a + 6; x < a - 6; x += 18) {
      const double wx = hz * (1 + 0.058 * jsSin(x / 33) + 0.03 * jsSin(x / 12.5 + 1.1));
      const double z = side * (wx - 8.1);
      box(out, x, DECK + 0.45, z, 0.9, 0.06, 0.25, BENCH, STONE());
      box(out, x, DECK + 0.72, z + side * 0.22, 0.9, 0.22, 0.04, BENCH, STONE());
      for (double dx : {-0.75, 0.75}) box(out, x + dx, DECK + 0.22, z, 0.05, 0.22, 0.22, LAMP, METAL());
    }
    for (double x = -a + 12; x < a - 12; x += 24) {
      const double wx = hz * (1 + 0.058 * jsSin(x / 33) + 0.03 * jsSin(x / 12.5 + 1.1));
      const double z = side * (wx - 3.6);
      box(out, x, DECK + 2.0, z, 0.06, 2.0, 0.06, LAMP, METAL());
      box(out, x, DECK + 4.05, z, 0.22, 0.08, 0.22, {0.96, 0.94, 0.86}, METAL());
    }
  }
}

inline const Rgb NAVY{0.10, 0.16, 0.30};  // transbay.ts:497
// transbay.ts:488 board(): a navy-backed flat sign
inline SignSpec board(const std::string& text, double h) {
  SignSpec ss; ss.type = "flat"; ss.text = text; ss.h = h; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.95, 0.95, 0.93}; ss.panel = NAVY; ss.lit = "front";
  return ss;
}

// transbay.ts:461 the gondola's track and stations (the cabin is a vehicle; the signs are documented no-ops)
inline void gondola(MeshBuilder& out, const Fit&) {
  const V3 lower{-101.1, 0.94, -67.5};  // bridges.ts:352 GONDOLA_TRACK, as {x, y, z}
  const V3 upB = brLoopSide(-102, -1);
  const V3 upper{upB[0], upB[2], upB[1]};
  const double X = (lower[0] + upper[0]) / 2;
  auto on = [&](double f, double dz = 0) -> V3 {
    return {lower[0] + f * (upper[0] - lower[0]), lower[1] + 1.4 + f * (upper[1] - lower[1] - 1.4), lower[2] + f * (upper[2] - lower[2]) + dz};
  };
  for (double s : {-1.0, 1.0}) {  // transbay.ts:470
    const V3 a = on(0), b = on(1);
    (void)a; (void)b;
  }
  // PORT-ONLY (the owner, D3): the cabin hangs from two cables CABLE_UP over its path (park_cabin.hpp), carried by portals that stand clear of it; before, it ran on beams and through their cross pieces
  { const double CABLE_UP = 4.75; const auto way = [&](double f, double x, double up) -> V3 { return {lower[0] + f * (upper[0] - lower[0]) + x, lower[1] + f * (upper[1] - lower[1]) + up, lower[2] + f * (upper[2] - lower[2])}; };
    for (double s : {-1.0, 1.0}) gg::beam(out, way(-0.05, s * 0.34, CABLE_UP), way(1.04, s * 0.34, CABLE_UP), 0.035, 0.035, STEEL);
    gg::beam(out, way(-0.05, 0, CABLE_UP + 0.42), way(1.04, 0, CABLE_UP + 0.42), 0.02, 0.02, STEEL);
    for (double f : {0.3, 0.52, 0.74, 1.04}) { const V3 p = way(f, 0, CABLE_UP); const double foot = f > 1 ? upper[1] - 0.3 : lower[1];
      for (double s : {-1.0, 1.0}) { gg::beam(out, {p[0] + s * 3.3, foot, p[2]}, {p[0] + s * 2.7, p[1] + 1.05, p[2]}, 0.24, 0.24, SKIN); gg::beam(out, {p[0] + s * 0.34, p[1] + 0.95, p[2]}, {p[0] + s * 0.34, p[1] + 0.03, p[2]}, 0.05, 0.12, STEEL); box(out, p[0] + s * 0.34, p[1] + 0.06, p[2], 0.05, 0.05, 0.5, STEEL, METAL()); box(out, p[0] + s * 3.3, foot + 0.1, p[2], 0.45, 0.12, 0.45, SKIN, METAL()); }
      box(out, p[0], p[1] + 1.05, p[2], 2.95, 0.22, 0.26, SKIN, METAL()); } }
  const double zs = lower[2] + MISSION * 4.5;  // transbay.ts:484 the lower station
  box(out, X, lower[1] + 0.25, zs, 6.5, 0.25, 5.5, PAVING, STONE());
  box(out, X, lower[1] + 5.4, zs, 7.0, 0.3, 6.0, SKIN, METAL());
  for (double s : {-1.0, 1.0}) for (double u : {-1.0, 1.0}) box(out, X + s * 6.3, lower[1] + 2.7, zs + u * 5.2, 0.26, 2.7, 0.26, SKIN, METAL());
  for (const double u : {-1.0, 1.0}) {  // transbay.ts:476
    SignSpec ss = board("SALESFORCE PARK \xC2\xB7 GONDOLA", 0.55); ss.w = 12.5;  // transbay.ts:477
    sign(out, ss, signPoint(X, lower[1] + 5.4, zs + u * 6.05, u > 0 ? 0.0 : SIGN_PI));
  }
  box(out, upper[0], DECK - 0.25, upper[2] + MISSION * 1.5, 4, 0.25, 4, PAVING, STONE());  // transbay.ts:495 the upper landing
  box(out, upper[0], DECK + 2.6, upper[2] - MISSION * 2.4, 2.4, 0.4, 0.08, NAVY, METAL());
  sign(out, board("GONDOLA \xE2\x86\x93 SALESFORCE PLAZA", 0.32), signPoint(upper[0], DECK + 2.6, upper[2] - MISSION * 2.32, MISSION > 0 ? SIGN_PI : 0.0));  // transbay.ts:483
}

// transbay.ts:505
inline void towerBridge(MeshBuilder& out, const Fit& fit) {
  const double hz = std::max(12.0, fit.hz);
  const double X = -50;
  const double z0 = MISSION * (hz * (1 + 0.058 * jsSin(X / 33) + 0.03 * jsSin(X / 12.5 + 1.1)) - 1);
  const double z1 = MISSION * 36;
  const double mid = (z0 + z1) / 2;
  const double len = std::abs(z1 - z0) / 2;
  box(out, X, DECK - 0.35, mid, 3.0, 0.35, len, CONCRETE, STONE());
  box(out, X, DECK + 1.5, mid, 2.6, 1.5, len - 0.3, PALE_GLASS, GLASS());
  box(out, X, DECK + 3.2, mid, 3.1, 0.22, len, SKIN, METAL());
  for (double s : {-1.0, 1.0}) {
    gg::beam(out, {X + s * 3.0, DECK - 0.7, z0}, {X + s * 3.0, DECK - 0.7, z1}, 0.25, 0.5, STEEL);
    gg::beam(out, {X + s * 3.0, DECK + 3.2, z0}, {X + s * 3.0, DECK + 3.2, z1}, 0.25, 0.4, STEEL);
    for (int i = 0; i < 4; i++) {
      const double za = z0 + ((z1 - z0) * i) / 4;
      const double zb = z0 + ((z1 - z0) * (i + 1)) / 4;
      gg::beam(out, {X + s * 3.0, DECK - 0.7, i % 2 ? zb : za}, {X + s * 3.0, DECK + 3.2, i % 2 ? za : zb}, 0.18, 0.18, STEEL);
    }
  }
}

// transbay.ts:526
inline void lifts(MeshBuilder& out) {
  for (const Lift& l : SALESFORCE_LIFTS) {
    for (double dz : {-1.6, 1.6}) {
      box(out, l.x, (DECK + 3.0) / 2, l.z + dz, 1.3, (DECK + 3.0) / 2, 1.3, PALE_GLASS, GLASS());
      for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) box(out, l.x + sx * 1.3, (DECK + 3.0) / 2, l.z + dz + sz * 1.3, 0.08, (DECK + 3.0) / 2, 0.08, SKIN, METAL());
    }
    box(out, l.x + 1.5, DECK + 3.25, l.z, 3.4, 0.2, 3.6, SKIN, METAL());
    for (const double sx : {-1.0, 1.0}) {  // transbay.ts:531
      sign(out, board("LIFT \xC2\xB7 SALESFORCE PARK", 0.3), signPoint(l.x + sx * 1.42, 3.2, l.z, sx * SIGN_PI / 2));  // transbay.ts:532
      sign(out, board("LIFT \xC2\xB7 STREET", 0.3), signPoint(l.x + sx * 1.42, DECK + 2.7, l.z, sx * SIGN_PI / 2));  // transbay.ts:533
    }
  }
}

// transbay.ts:540
inline void salesforceTransitCenter(MeshBuilder& out, const Fit& fit) {
  transitCenter(out, fit);
  park(out, fit);
  gondola(out, fit);
  lifts(out);
  towerBridge(out, fit);
}

}  // namespace transbay_ts

inline bool hasTransbay(const std::string& k) { return k == "salesforceTransitCenter"; }
inline bool buildTransbay(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "salesforceTransitCenter") transbay_ts::salesforceTransitCenter(out, f);
  else return false;
  return true;
}

}  // namespace lmt22
}  // namespace geo
