// landmarks/sf/yerba-buena.ts — yerbaBuenaGardens, mlkWaterfall, mosconeNorth, mosconeSkybridge, mosconeSouthDeck, mosconeOpenBridge.
// Line-by-line; `// yerba-buena.ts:N` tags. The MeshBuilder.water channel (pools, sheets, splashes) is filled; sign() is documented
// a no-op here (no signs channel yet). File-local names in geo::sf_yerba_buena_ts.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "../models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "signage.hpp"
#include "sf_moscone_hall.hpp"
#include "sf_moscone_west.hpp"
#include "../building_ivy.hpp"

namespace geo {
namespace sf_yerba_buena_ts {

const double GRAN_TAG = surfaceTag("granite");  // :60
const double CONC_TAG = surfaceTag("concrete");
const double GLASS_TAG = surfaceTag("glass");
const double METAL_TAG = surfaceTag("metal");

const Rgb LAWN{0.34, 0.47, 0.24};  // :65
const Rgb LAWN_DK{0.29, 0.41, 0.2};
const Rgb PRECAST{0.74, 0.72, 0.68};
const Rgb PRECAST_DK{0.63, 0.61, 0.57};
const Rgb PAVING{0.68, 0.66, 0.62};
const Rgb PAVING_DK{0.3, 0.29, 0.29};
const Rgb GRANITE{0.58, 0.56, 0.53};
const Rgb GRANITE_LT{0.72, 0.7, 0.66};
const Rgb GRANITE_DK{0.31, 0.3, 0.29};
const Rgb DARKFRAME{0.14, 0.14, 0.13};
const Rgb GREENGLASS{0.18, 0.28, 0.26};
const Rgb PALEMETAL{0.78, 0.79, 0.79};
const Rgb DOMEGLASS{0.72, 0.82, 0.84};
const Rgb MEMGLASS{0.38, 0.6, 0.5};
const Rgb LAVENDER{0.78, 0.77, 0.81};
const Rgb SOFFIT{0.33, 0.34, 0.35};
const Rgb SOFFIT_LT{0.42, 0.43, 0.44};

constexpr double DECK_H = 4;  // :86
constexpr double PATIO_H = DECK_H * 2;  // :267
constexpr double BRIDGE_H = PATIO_H;  // :893 (as in TS, declared late)
constexpr double SOUTH_DECK_H = PATIO_H;

inline Ring ringOf(std::initializer_list<std::array<double, 2>> v) { Ring r; for (const auto& p : v) r.push_back({p[0], p[1]}); return r; }

inline const Ring& GARDEN_RING() {  // :96
  static const Ring r = ringOf({
    {84.3, -4.9}, {76.5, 3.3}, {78.2, 4.9}, {52.4, 31.6}, {50.5, 33.5}, {51.2, 34.4}, {44.3, 41.4},
    {41.6, 38.4}, {31.3, 48.0}, {28.1, 44.7}, {17.7, 54.8}, {8.9, 63.4}, {7.7, 64.6}, {8.9, 65.8},
    {-7.7, 82.9}, {-6.4, 84.1}, {-15.4, 93.3}, {-27.6, 81.1}, {-36.1, 90.0}, {-84.3, 44.1},
    {-71.2, 31.3}, {-72.6, 24.2}, {-72.9, 20.5}, {-72.9, 13.5}, {-71.6, 6.5}, {-68.0, -3.3},
    {-63.4, -9.9}, {-57.1, -16.8}, {-52.0, -21.0}, {-35.8, -32.1}, {-29.2, -37.7}, {-20.9, -47.3},
    {-14.6, -56.8}, {13.0, -91.8}, {13.6, -92.6}, {14.4, -93.3}, {17.1, -90.7}, {19.0, -88.9},
    {21.6, -86.2}, {23.1, -84.6}, {29.4, -78.2}, {12.4, -61.3}, {17.0, -56.7}, {25.4, -65.5}});
  return r;
}
constexpr int MISSION_EDGE = 18;  // :105

// yerba-buena.ts:126 edge — the i-th edge of a ring: ends, unit tangent, OUTWARD normal, length, the heading to hand boxAlong
struct Edge { P2 a, b; double tx, tz, nx, nz, L, h; };
inline Edge edge(const Ring& ring, int i) {
  const P2 a = ring[i % ring.size()];
  const P2 b = ring[(i + 1) % ring.size()];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a, b, tx, tz, tz, -tx, L, jsAtan2(-tz, tx)};
}

// yerba-buena.ts:140 panelWall — a vertical wall down the outside of one edge, in courses of `panel` metres
inline void panelWall(MeshBuilder& out, const Edge& e, double yBot, double yTop, double panel, double thick, const Rgb& c, const Rgb& cAlt, double tag) {
  const int n = (int)jsMax(1, jsRound(e.L / panel));
  const double w = e.L / n;
  for (int i = 0; i < n; i++) {
    const double u = (i + 0.5) * w;
    const double cx = e.a.x + e.tx * u - e.nx * thick / 2;
    const double cz = e.a.z + e.tz * u - e.nz * thick / 2;
    boxAlong(out, cx, (yBot + yTop) / 2, cz, w / 2 - 0.03, (yTop - yBot) / 2, thick / 2, e.h, i % 2 == 0 ? c : cAlt, tag);
  }
}

// yerba-buena.ts:162 pergola — the comb of slats along the top of the wall
inline void pergola(MeshBuilder& out, const Edge& e, double u0, double u1, double y, double reach, double arch = 0) {
  const double span = u1 - u0;
  const int n = (int)jsMax(2, jsRound(span / 1.1));
  const double ang = e.h;
  auto lift = [&](double u) -> double {
    if (arch <= 0) return 0;
    const double t = (u - u0) / span;
    return arch * std::pow(jsMax(0, jsSin(M_PI * t)), 2);
  };
  for (int i = 0; i <= n; i++) {
    const double u = u0 + ((double)i / n) * span;
    const double yy = y + lift(u);
    const double mx = e.a.x + e.tx * u + e.nx * reach / 2;
    const double mz = e.a.z + e.tz * u + e.nz * reach / 2;
    boxAlong(out, mx, yy, mz, 0.06, 0.16, reach / 2, ang, DARKFRAME, METAL_TAG);
  }
  for (double off : {0.15, reach - 0.25}) {  // :186
    for (int i = 0; i < n; i++) {
      const double uA = u0 + ((double)i / n) * span;
      const double uB = u0 + ((double)(i + 1) / n) * span;
      const double um = (uA + uB) / 2;
      const double mx = e.a.x + e.tx * um + e.nx * off;
      const double mz = e.a.z + e.tz * um + e.nz * off;
      boxAlong(out, mx, y + lift(um) + 0.2, mz, (uB - uA) / 2, 0.09, 0.09, ang, DARKFRAME, METAL_TAG);
    }
  }
  for (int i = 0; i < n; i++) {  // :197
    const double um = u0 + ((i + 0.5) / n) * span;
    const double mx = e.a.x + e.tx * um + e.nx * reach * 0.55;
    const double mz = e.a.z + e.tz * um + e.nz * reach * 0.55;
    boxAlong(out, mx, y + lift(um) + 0.45, mz, span / n / 2, 0.22, reach * 0.35, ang, i % 2 == 0 ? LAWN : LAWN_DK, 0);
  }
}

// yerba-buena.ts:207 grille — closely spaced vertical bars filling an opening on an edge
inline void grille(MeshBuilder& out, const Edge& e, double u0, double u1, double y0, double y1) {
  const double ang = e.h;
  const int n = (int)jsMax(4, jsRound((u1 - u0) / 0.14));
  for (int i = 0; i <= n; i++) {
    const double u = u0 + ((u1 - u0) * i) / n;
    const double mx = e.a.x + e.tx * u;
    const double mz = e.a.z + e.tz * u;
    boxAlong(out, mx, (y0 + y1) / 2, mz, 0.025, (y1 - y0) / 2, 0.025, ang, DARKFRAME, METAL_TAG);
  }
  for (double yy : {y0 + 0.1, y1 - 0.1}) {
    const double um = (u0 + u1) / 2;
    boxAlong(out, e.a.x + e.tx * um, yy, e.a.z + e.tz * um, (u1 - u0) / 2, 0.05, 0.04, ang, DARKFRAME, METAL_TAG);
  }
}

inline Ring ellipse(double cx, double cz, double rx, double rz, int n) {  // :272
  Ring o;
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    o.push_back({cx + jsCos(a) * rx, cz + jsSin(a) * rz});
  }
  return o;
}

constexpr double LAWN_CX = -27, LAWN_CZ = 22, LAWN_RX = 44, LAWN_RZ = 30;  // :287

// yerba-buena.ts:302 upperPatio
inline void upperPatio(MeshBuilder& out) {
  const P2 c{44, -30};
  const double a = M_PI / 4;
  const double hx = 26;
  const double hz = 15;
  Ring ring;
  const double sg[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (const auto& s : sg) ring.push_back({c.x + s[0] * hx * jsCos(a) - s[1] * hz * jsSin(a), c.z + s[0] * hx * jsSin(a) + s[1] * hz * jsCos(a)});
  capPolygon(out, ring, PATIO_H, PAVING, CONC_TAG, 5);
  for (int i = 0; i < 4; i++) {
    const Edge e = edge(ring, i);
    panelWall(out, e, DECK_H - 0.2, PATIO_H, 4.0, 0.5, PRECAST, PRECAST_DK, CONC_TAG);
  }
  const Edge up = edge(ring, 3);  // :320
  const int steps = 8;
  for (int i = 0; i < steps; i++) {
    const double y = DECK_H + ((i + 1) * (PATIO_H - DECK_H)) / steps;
    const double outw = 0.55 * (steps - i);
    const double um = up.L / 2;
    boxAlong(out, up.a.x + up.tx * um + up.nx * outw / 2, (DECK_H + y) / 2, up.a.z + up.tz * um + up.nz * outw / 2, up.L * 0.35, (y - DECK_H) / 2, outw / 2,
             up.h, i % 2 == 0 ? PAVING : PAVING_DK, CONC_TAG);
  }
  const Edge col = edge(ring, 1);  // :333
  const int bays = (int)jsMax(3, jsRound(col.L / 4));
  const double cang = col.h;
  for (int i = 0; i <= bays; i++) {
    const double u = ((double)i / bays) * col.L;
    prism(out, col.a.x + col.tx * u - col.nx * 2.4, col.a.z + col.tz * u - col.nz * 2.4, PATIO_H, PATIO_H + 3.4, 0.22, 8, PRECAST, CONC_TAG);
  }
  boxAlong(out, col.a.x + col.tx * (col.L / 2) - col.nx * 1.6, PATIO_H + 3.6, col.a.z + col.tz * (col.L / 2) - col.nz * 1.6, col.L / 2, 0.2, 2.2, cang, PALEMETAL, METAL_TAG);
}

// yerba-buena.ts:349 gardenRooms
inline void gardenRooms(MeshBuilder& out) {
  const double a = M_PI / 4;
  const double c = jsCos(a);
  const double sn = jsSin(a);
  auto at = [&](double u, double v) -> P2 { return {28 + u * c - v * sn, 22 + u * sn + v * c}; };
  for (int i = -3; i < 6; i++) {
    for (int j = -7; j < 7; j++) {
      const P2 p = at(i * 3.0, j * 3.0);
      box(out, p.x, DECK_H + 0.05, p.z, 1.48, 0.03, 1.48, ((i + j) % 2 + 2) % 2 == 0 ? PAVING_DK : PAVING, CONC_TAG);
    }
  }
  for (int j = -5; j < 5; j++) {  // :362
    for (int i : {-1, 3}) {
      const P2 p = at(i * 3.0, j * 6.4);
      const double rm[4][4] = {{-2.4, 0, 0.22, 2.6}, {2.4, 0, 0.22, 2.6}, {0, -2.6, 2.6, 0.22}, {0, 2.6, 2.6, 0.22}};
      for (const auto& q : rm) boxAlong(out, p.x + q[0] * c - q[1] * sn, DECK_H + 0.3, p.z + q[0] * sn + q[1] * c, q[2], 0.3, q[3], a, PRECAST, CONC_TAG);
      box(out, p.x, DECK_H + 0.18, p.z, 2.3, 0.15, 2.3, LAWN_DK, 0);
      const bool big = (((j + 5) % 3) == 0);
      const double r = big ? 1.5 : 0.95;
      prism(out, p.x, p.z, DECK_H + 0.3, DECK_H + 0.3 + r * 0.75, r, big ? 6 : 12, DOMEGLASS, GLASS_TAG, r * 0.45);
    }
  }
}

// yerba-buena.ts:388 esplanadeSpan / :390 constants
inline std::array<double, 2> esplanadeSpan(const Edge& e) { return {e.L * 0.40 + 3, e.L - 1.5}; }
constexpr double ESPL_RISE = 0.67;
constexpr double ESPL_DEPTH = 1.7;
inline int esplSteps() { return (int)jsMax(2, jsRound(DECK_H / ESPL_RISE)); }

// yerba-buena.ts:395 notchedForEsplanade — the deck's outline with the esplanade's notch cut out of it
inline Ring notchedForEsplanade(const Ring& ring) {
  const Edge e = edge(ring, MISSION_EDGE);
  const auto sp = esplanadeSpan(e);
  const double u0 = sp[0], u1 = sp[1];
  const double d = esplSteps() * ESPL_DEPTH;
  auto at = [&](double u, double inward) -> P2 { return {e.a.x + e.tx * u - e.nx * inward, e.a.z + e.tz * u - e.nz * inward}; };
  Ring o(ring.begin(), ring.begin() + MISSION_EDGE + 1);
  o.push_back(at(u0, 0)); o.push_back(at(u0, d)); o.push_back(at(u1, d)); o.push_back(at(u1, 0));
  o.insert(o.end(), ring.begin() + MISSION_EDGE + 1, ring.end());
  return o;
}

// yerba-buena.ts:413 esplanade — alternating grass treads and paved nosings climbing from the pavement to the lawn
inline void esplanade(MeshBuilder& out, const Edge& e, double u0, double u1) {
  const int steps = esplSteps();
  const double rise = DECK_H / steps;
  const double DEPTH = ESPL_DEPTH;
  const double ang = e.h;
  const double um = (u0 + u1) / 2;
  const double hw = (u1 - u0) / 2;
  for (int i = 0; i < steps; i++) {
    const double y = DECK_H - (i + 1) * rise;
    const double outw = (i + 1 - steps) * DEPTH;
    const double cx = e.a.x + e.tx * um + e.nx * (outw - DEPTH / 2);
    const double cz = e.a.z + e.tz * um + e.nz * (outw - DEPTH / 2);
    boxAlong(out, cx, y + rise / 2, cz, hw, rise / 2, DEPTH / 2, ang, i % 2 == 0 ? LAWN : LAWN_DK, 0);
    const double lx = e.a.x + e.tx * um + e.nx * outw;
    const double lz = e.a.z + e.tz * um + e.nz * outw;
    boxAlong(out, lx - e.nx * 0.45, y + rise - 0.02, lz - e.nz * 0.45, hw, 0.07, 0.45, ang, PAVING, CONC_TAG);
    boxAlong(out, lx - e.nx * 0.2, y + rise / 2, lz - e.nz * 0.2, hw, rise / 2, 0.2, ang, PRECAST, CONC_TAG);
  }
  for (double u : {u0, u1}) {  // :443
    const double outw = steps * DEPTH;
    boxAlong(out, e.a.x + e.tx * u - e.nx * outw / 2, DECK_H / 2, e.a.z + e.tz * u - e.nz * outw / 2, 0.35, DECK_H / 2, outw / 2, ang, PRECAST_DK, CONC_TAG);
  }
}

// yerba-buena.ts:455 gatedWall — the wall, the pergola and the gate (the name sign is the signage side channel: no-op)
inline void gatedWall(MeshBuilder& out, const Edge& e, double u0, double u1) {
  const double gate = (u0 + u1) / 2;
  const double half = 3.2;
  const double PIER = 1.0;
  const double ang = e.h;
  pergola(out, e, u0, u1, DECK_H - 0.4, 1.9, 0);
  pergola(out, e, gate - half - 3, gate + half + 3, DECK_H - 0.4, 2.3, 0.9);
  for (int s : {-1, 1}) {  // :464
    const double u = gate + s * (half + PIER / 2);
    boxAlong(out, e.a.x + e.tx * u + e.nx * 0.1, (DECK_H + 1.4) / 2, e.a.z + e.tz * u + e.nz * 0.1, PIER / 2, (DECK_H + 1.4) / 2, 0.75, ang, PRECAST, CONC_TAG);
  }
  grille(out, e, gate - half, gate + half, 0.05, DECK_H + 0.4);
  for (double u : {gate - half - 5, gate + half + 5}) {  // :470
    if (u < u0 || u > u1) continue;
    boxAlong(out, e.a.x + e.tx * u + e.nx * 0.28, 1.15, e.a.z + e.tz * u + e.nz * 0.28, 0.62, 1.15, 0.06, ang, DARKFRAME, METAL_TAG);
  }
  { SignSpec ss; ss.type = "flat"; ss.text = "YERBA BUENA GARDENS"; ss.h = 0.42; ss.face = "roman"; ss.weight = "bold"; ss.colour = Rgb{0.78, 0.26, 0.12}; ss.tracking = 0.1; ss.lit = "none"; ss.w = half * 1.9; ss.standoff = 0.1;
    sign(out, ss, signPoint(e.a.x + e.tx * gate + e.nx * 0.16, DECK_H - 1.0, e.a.z + e.tz * gate + e.nz * 0.16, jsAtan2(e.nx, e.nz))); }  // :494
}

// yerba-buena.ts:445 missionFrontage
inline void missionFrontage(MeshBuilder& out, const Ring& ring) {
  const Edge e = edge(ring, MISSION_EDGE);
  const auto sp = esplanadeSpan(e);
  gatedWall(out, e, 1.5, sp[0] - 3);
  esplanade(out, e, sp[0], sp[1]);
}

// yerba-buena.ts:834 terraceGarden
inline void terraceGarden(MeshBuilder& out, const Edge& e) {
  const int TIERS = 4;
  const double rise = DECK_H / TIERS;
  const double tread = 1.6;
  const double ang = e.h;
  const double um = e.L / 2;
  for (int i = 0; i < TIERS; i++) {
    const double y = DECK_H - (i + 1) * rise;
    const double outw = (i + 1) * tread;
    const double cx = e.a.x + e.tx * um + e.nx * (outw - tread / 2);
    const double cz = e.a.z + e.tz * um + e.nz * (outw - tread / 2);
    boxAlong(out, cx, y + rise / 2, cz, e.L / 2, rise / 2, tread / 2, ang, PRECAST, CONC_TAG);
    const int n = (int)jsMax(2, jsRound(e.L / 1.6));
    for (int k = 0; k < n; k++) {
      const double u = ((k + 0.5) / n) * e.L;
      const double px = e.a.x + e.tx * u + e.nx * (outw - tread * 0.45);
      const double pz = e.a.z + e.tz * u + e.nz * (outw - tread * 0.45);
      boxAlong(out, px, y + rise + 0.3, pz, e.L / n / 2 - 0.08, 0.3, tread * 0.32, ang, (i + k) % 2 == 0 ? LAWN : LAWN_DK, 0);
    }
  }
  boxAlong(out, e.a.x + e.tx * um - e.nx * 1.4, DECK_H + 0.06, e.a.z + e.tz * um - e.nz * 1.4, e.L / 2, 0.06, 1.4, ang, PAVING, CONC_TAG);  // :860
  const int posts = (int)jsMax(2, jsRound(e.L / 1.5));
  for (int k = 0; k <= posts; k++) {
    const double u = ((double)k / posts) * e.L;
    boxAlong(out, e.a.x + e.tx * u + e.nx * 0.1, DECK_H + 0.55, e.a.z + e.tz * u + e.nz * 0.1, 0.04, 0.55, 0.04, ang, PALEMETAL, METAL_TAG);
  }
  boxAlong(out, e.a.x + e.tx * um + e.nx * 0.1, DECK_H + 1.12, e.a.z + e.tz * um + e.nz * 0.1, e.L / 2, 0.05, 0.07, ang, PALEMETAL, METAL_TAG);
}

// yerba-buena.ts:881 passageBridge
inline void passageBridge(MeshBuilder& out, const P2& from, const P2& to) {
  const Edge e = edge(Ring{from, to}, 0);
  const double Y = DECK_H - 0.4;
  const double cx = (from.x + to.x) / 2;
  const double cz = (from.z + to.z) / 2;
  auto along = [&](double u, double off) -> P2 { return {e.a.x + e.tx * u + e.nx * off, e.a.z + e.tz * u + e.nz * off}; };
  boxAlong(out, cx, Y, cz, e.L / 2, 0.14, 1.5, e.h, PALEMETAL, METAL_TAG);
  for (int s : {-1, 1}) {
    const P2 p = along(e.L / 2, s * 1.5);
    boxAlong(out, p.x, Y + 0.6, p.z, e.L / 2, 0.5, 0.05, e.h, DARKFRAME, METAL_TAG);
  }
  for (int i = 0; i <= 6; i++) {  // :896
    const double t = (double)i / 6;
    const double h = 2.4 - 0.5 * std::pow(2 * t - 1, 2);
    const P2 p = along(e.L / 2, (t - 0.5) * 3.0);
    boxAlong(out, p.x, Y + h, p.z, e.L / 2, 0.05, 0.28, e.h, PALEMETAL, METAL_TAG);
  }
  for (double u : {1.5, e.L - 1.5}) {
    const P2 p = along(u, 0);
    for (int k = 0; k < 4; k++) prism(out, p.x, p.z, (k * (Y - 0.2)) / 4, ((k + 1) * (Y - 0.2)) / 4, 0.16, 8, PALEMETAL, METAL_TAG);
  }
}

// yerba-buena.ts:216 yerbaBuenaGardens
inline void yerbaBuenaGardens(MeshBuilder& out, const Fit&) {
  const Ring& ring = GARDEN_RING();
  capPolygon(out, notchedForEsplanade(ring), DECK_H, PAVING, CONC_TAG, 6);
  const Ring lawn = ellipse(LAWN_CX, LAWN_CZ, LAWN_RX, LAWN_RZ, 40);
  capPolygon(out, ellipse(LAWN_CX, LAWN_CZ, LAWN_RX + 2.4, LAWN_RZ + 2.4, 40), DECK_H + 0.10, PAVING_DK, CONC_TAG, 3);
  capPolygon(out, lawn, DECK_H + 0.20, LAWN, 0, 6);
  const double ml[2][3] = {{-18, 26, 20}, {-44, 12, 13}};
  for (const auto& m : ml) prism(out, LAWN_CX + m[0], LAWN_CZ + m[1], DECK_H + 0.21, DECK_H + 0.6, m[2], 16, LAWN_DK, 0, m[2] * 0.4);
  gardenRooms(out);
  upperPatio(out);
  for (size_t i = 0; i < ring.size(); i++) {  // :248
    const Edge e = edge(ring, (int)i);
    if (e.L < 2) continue;
    if (i <= 3) { terraceGarden(out, e); continue; }
    if ((int)i == MISSION_EDGE) continue;
    panelWall(out, e, 0, DECK_H, 4.2, 0.5, PRECAST, PRECAST_DK, CONC_TAG);
    const double um = e.L / 2;
    boxAlong(out, e.a.x + e.tx * um - e.nx * 0.18, DECK_H + 0.09, e.a.z + e.tz * um - e.nz * 0.18, e.L / 2, 0.09, 0.34, e.h, PRECAST_DK, CONC_TAG);
  }
  missionFrontage(out, ring);
  passageBridge(out, {ring[2].x, ring[2].z}, {ring[2].x + 16, ring[2].z + 4});
}

inline const Ring& MLK_WALL() {  // :503
  static const Ring r = ringOf({{-23.9, -24.0}, {-15.6, -19.8}, {-9.2, -15.6}, {-1.3, -9.2}, {6.8, -1.5}, {12.6, 5.8}, {18.5, 14.5}, {23.9, 24.0}});
  return r;
}
inline const Ring& MLK_POOL() {  // :508
  static const Ring r = ringOf({{-22.5, -4.9}, {-14.4, -12.9}, {-2.9, -1.2}, {-2.4, -0.7}, {15.9, 18.0}, {18.4, 20.5}, {10.0, 29.0},
                                {-10.4, 7.2}, {-11.8, 5.8}, {-8.8, 2.8}, {-18.3, -6.7}, {-21.3, -3.8}});
  return r;
}
inline const Ring& MLK_FALLS_WATER() {  // :517
  static const Ring r = ringOf({{23.9, 24.0}, {18.5, 14.4}, {12.6, 5.8}, {6.7, -1.5}, {-1.3, -9.2}, {-9.2, -15.6}, {-15.6, -19.8}, {-23.9, -24.0},
                                {-14.4, -14.4}, {-13.4, -13.5}, {-14.2, -12.7}, {-2.9, -1.3}, {-2.0, -2.1}, {-1.1, -1.1}});
  return r;
}

// yerba-buena.ts:539 mlkWaterfall (the pools, falls and splashes go to out.water)
inline void mlkWaterfall(MeshBuilder& out, const Fit&) {
  const double H = PATIO_H - DECK_H;
  const double walk = PATIO_H;
  const double POOL = DECK_H + 0.28;  // :553
  capPolygon(out, MLK_POOL(), DECK_H + 0.04, GRANITE_DK, GRAN_TAG, 4);
  out.water.push_back(water::poolF(MLK_POOL(), POOL, {0.22, 0.34, 0.36}));  // :555
  capPolygon(out, MLK_FALLS_WATER(), DECK_H + 0.04, GRANITE_DK, GRAN_TAG, 4);
  out.water.push_back(water::poolF(MLK_FALLS_WATER(), POOL, {0.22, 0.34, 0.36}));  // :557
  const Ring& W = MLK_WALL();
  for (int i = 0; i + 1 < (int)W.size(); i++) {  // :560
    const Edge e = edge(W, i);
    const double ang = e.h;
    const int piers = (int)jsMax(1, jsRound(e.L / 3.0));
    const double w = e.L / piers;
    for (int k = 0; k < piers; k++) {
      const double u = (k + 0.5) * w;
      const double cx = e.a.x + e.tx * u;
      const double cz = e.a.z + e.tz * u;
      for (int c = 0; c < 3; c++) {
        const double y0 = DECK_H + (c * H) / 3;
        const double d = 1.1 + 0.12 * ((i + k + c) % 3);
        boxAlong(out, cx + e.nx * d / 2, y0 + H / 6, cz + e.nz * d / 2, w / 2 - 0.45, H / 6, d / 2, ang, (i + k + c) % 2 == 0 ? GRANITE_LT : GRANITE, GRAN_TAG);
      }
      const double ug = k * w;
      boxAlong(out, e.a.x + e.tx * ug - e.nx * 0.1, DECK_H + H / 2, e.a.z + e.tz * ug - e.nz * 0.1, 0.55, H / 2, 0.06, ang, MEMGLASS, GLASS_TAG);
      const double lipx = e.a.x + e.tx * ug - e.nx * 0.25, lipz = e.a.z + e.tz * ug - e.nz * 0.25, top = DECK_H + H - 0.25;  // :584
      out.water.push_back(water::sheetF({lipx + e.tx * 0.45, top, lipz + e.tz * 0.45}, {lipx - e.tx * 0.45, top, lipz - e.tz * 0.45}, 0.5, top - POOL));
      const double reach = 0.5 * std::sqrt((2 * (top - POOL)) / 9.81) + 0.1;
      out.water.push_back(water::splashF({lipx - e.nx * reach, POOL + 0.01, lipz - e.nz * reach}, 0.7));
    }
    boxAlong(out, e.a.x + e.tx * (e.L / 2) + e.nx * 1.9, DECK_H + H / 2, e.a.z + e.tz * (e.L / 2) + e.nz * 1.9, e.L / 2, H / 2, 0.8, ang, GRANITE_DK, GRAN_TAG);  // :590
    boxAlong(out, e.a.x + e.tx * (e.L / 2) + e.nx * 2.6, walk + 0.02, e.a.z + e.tz * (e.L / 2) + e.nz * 2.6, e.L / 2, 0.12, 2.2, ang, PAVING, CONC_TAG);
    const int posts = (int)jsMax(2, jsRound(e.L / 1.4));
    for (int k = 0; k <= posts; k++) {
      const double u = ((double)k / posts) * e.L;
      boxAlong(out, e.a.x + e.tx * u + e.nx * 0.55, walk + 0.5, e.a.z + e.tz * u + e.nz * 0.55, 0.05, 0.5, 0.05, ang, PALEMETAL, METAL_TAG);
    }
    boxAlong(out, e.a.x + e.tx * (e.L / 2) + e.nx * 0.55, walk + 1.02, e.a.z + e.tz * (e.L / 2) + e.nz * 0.55, e.L / 2, 0.06, 0.09, ang, PALEMETAL, METAL_TAG);
  }
  for (int i = 0; i < 7; i++) {  // :604
    const double t = (i + 0.5) / 7;
    const double x = -19 + t * 26;
    const double z = -6 + t * 22;
    box(out, x, DECK_H + 0.34, z, 0.75, 0.06, 0.75, GRANITE, GRAN_TAG);
  }
  const double c = 0.7071067811865476;  // Math.SQRT1_2
  for (int i = -9; i < 9; i++) {  // :614
    for (int j = 0; j < 4; j++) {
      const double u = i * 2.6;
      const double v = -7 - j * 2.6;
      const double x = u * c - v * c;
      const double z = u * c + v * c;
      box(out, x, DECK_H + 0.02, z, 1.28, 0.02, 1.28, ((i + j) % 2 + 2) % 2 == 0 ? PAVING_DK : PAVING, CONC_TAG);
    }
  }
}

// yerba-buena.ts:769 mullions — a run of dark, slim, flush mullions
inline void mullions(MeshBuilder& out, const Edge& e, double u0, double u1, double y0, double y1, double off) {
  const int bays = (int)jsMax(2, jsRound((u1 - u0) / 2.2));
  for (int i = 0; i <= bays; i++) {
    const double u = u0 + ((u1 - u0) * i) / bays;
    boxAlong(out, e.a.x + e.tx * u + e.nx * off, (y0 + y1) / 2, e.a.z + e.tz * u + e.nz * off, 0.05, (y1 - y0) / 2, 0.02, e.h, DARKFRAME, METAL_TAG);
  }
}

// yerba-buena.ts:781 railing
inline void railing(MeshBuilder& out, const Edge& e, double u0, double u1, double y, double off) {
  const int n = (int)jsMax(2, jsRound((u1 - u0) / 1.5));
  for (int i = 0; i <= n; i++) {
    const double u = u0 + ((u1 - u0) * i) / n;
    boxAlong(out, e.a.x + e.tx * u + e.nx * off, y + 0.5, e.a.z + e.tz * u + e.nz * off, 0.04, 0.5, 0.04, e.h, PALEMETAL, METAL_TAG);
  }
  const double um = (u0 + u1) / 2;
  boxAlong(out, e.a.x + e.tx * um + e.nx * off, y + 1.02, e.a.z + e.tz * um + e.nz * off, (u1 - u0) / 2, 0.05, 0.07, e.h, PALEMETAL, METAL_TAG);
}

// yerba-buena.ts:797 glazedFront — one run of the lobby's curtain wall
inline void glazedFront(MeshBuilder& out, const Edge& e, double H, const std::vector<double>& levels) {
  const double ang = e.h;
  const double um = e.L / 2;
  auto face = [&](double off, double y0, double y1, const Rgb& c, double tag, double t = 0.12, double shrink = 0) {
    boxAlong(out, e.a.x + e.tx * um + e.nx * off, (y0 + y1) / 2, e.a.z + e.tz * um + e.nz * off, e.L / 2 - shrink, (y1 - y0) / 2, t, ang, c, tag);
  };
  face(0, 0, H, GREENGLASS, GLASS_TAG, 0.3);
  mullions(out, e, 0, e.L, 0, H, 0.16);
  std::vector<double> lv(levels.begin() + 1, levels.end());
  lv.push_back(H);
  for (double y : lv) face(0.14, y - 0.55, y, PALEMETAL, CONC_TAG, 0.06);
  const double esc[2][2] = {{0.3, 0.56}, {0.66, 0.4}};  // :820
  for (const auto& q : esc) {
    const double u0 = q[0], u1 = q[1];
    const int n = 11;
    for (int i = 0; i < n; i++) {
      const double t = (i + 0.5) / n;
      const double u = (u0 + (u1 - u0) * t) * e.L;
      boxAlong(out, e.a.x + e.tx * u - e.nx * 2.2, 0.6 + t * (levels[2] - 1.2), e.a.z + e.tz * u - e.nz * 2.2, (std::fabs(u1 - u0) * e.L) / n / 2, 0.2, 0.85, ang,
               i % 2 == 0 ? PALEMETAL : Rgb{0.64, 0.65, 0.67}, METAL_TAG);
    }
  }
  auto band = [&](double y) { face(0.32, y + 2.9, y + 3.8, LAVENDER, CONC_TAG, 0.1, 1); };  // :832
  for (double y : {levels[0], levels[1]}) {
    band(y);
    const int doors = (int)jsMax(2, jsRound(e.L / 2.6));
    for (int i = 0; i < doors; i++) {
      const double u = ((i + 0.5) / doors) * e.L;
      boxAlong(out, e.a.x + e.tx * u + e.nx * 0.32, y + 1.4, e.a.z + e.tz * u + e.nz * 0.32, 1.0, 1.4, 0.06, ang, {0.22, 0.33, 0.32}, GLASS_TAG);
    }
  }
  face(0.08, H, H + 0.5, PALEMETAL, METAL_TAG, 0.55);
}

// yerba-buena.ts:643 mosconeNorth (the two wordmarks are the signage side channel: no-ops)
inline void mosconeNorth(MeshBuilder& out, const Fit& fit) {
  const Ring ring = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const std::vector<double> LEVELS = {0, DECK_H, PATIO_H};
  const double H = PATIO_H + DECK_H;
  int longest = 0;
  for (int i = 0; i < (int)ring.size(); i++) if (edge(ring, i).L > edge(ring, longest).L) longest = i;
  const Edge back = edge(ring, longest);
  std::optional<Edge> first;
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge e = edge(ring, i);
    if (e.L < 4) continue;
    if (e.nx * back.nx + e.nz * back.nz > -0.5) continue;
    glazedFront(out, e, H, LEVELS);
    if (!first || e.L > first->L) first = e;
  }
  if (!first) return;
  const Edge e = *first;
  auto at = [&](double u, double off) -> P2 { return {e.a.x + e.tx * u + e.nx * off, e.a.z + e.tz * u + e.nz * off}; };
  const double cornerW = jsMin(e.L * 0.34, 20);
  const double cu = e.L - cornerW / 2 - 1;
  const P2 cp = at(cu, 1.9);
  boxAlong(out, cp.x, (H + DECK_H * 0.75) / 2, cp.z, cornerW / 2, (H + DECK_H * 0.75) / 2, 1.9, e.h, GREENGLASS, GLASS_TAG);
  mullions(out, e, cu - cornerW / 2, cu + cornerW / 2, 0, H + DECK_H * 0.75, 3.75);
  for (double y : {DECK_H, PATIO_H, H, H + DECK_H * 0.75}) boxAlong(out, cp.x, y - 0.22, cp.z, cornerW / 2 + 0.12, 0.22, 2.0, e.h, PALEMETAL, CONC_TAG);  // :701
  const double tw = jsMin(e.L * 0.3, 16);
  const P2 tp = at(tw / 2 + 1, 1.1);
  boxAlong(out, tp.x, H + 0.12, tp.z, tw / 2, 0.12, 1.1, e.h, PAVING, CONC_TAG);
  railing(out, e, 1, tw + 1, H + 0.24, 1.9);
  const double pu0 = 1.0;  // :716
  const double pu1 = jsMin(e.L * 0.40, e.L - cornerW - 2);
  const double pm = (pu0 + pu1) / 2;
  const double REACH = 7;
  const bool more = moscone_hall::on() && blank_wall::more();
  if (more) {   // (port) the glass entrance hall of 2019 in place of patio, stair and ring
    if (!LM_LEVEL) LM_LEVELS = 3; const P2 a0 = at(pu0, 0), b0 = at(e.L - cornerW - 2.2, 0); moscone_west::northHall(out, blank_wall::facing(a0, b0, e.nx, e.nz));
  } else {
  const P2 pc = at(pm, REACH / 2);
  boxAlong(out, pc.x, DECK_H - 0.15, pc.z, (pu1 - pu0) / 2, 0.15, REACH / 2, e.h, PAVING, CONC_TAG);
  const P2 pf = at(pm, REACH);
  boxAlong(out, pf.x, (DECK_H - 0.3) / 2, pf.z, (pu1 - pu0) / 2, (DECK_H - 0.3) / 2, 0.3, e.h, PRECAST, CONC_TAG);
  boxAlong(out, pf.x, DECK_H + 0.55, pf.z, (pu1 - pu0) / 2 - 3.2, 0.55, 0.16, e.h, PRECAST_DK, CONC_TAG);
  const double flight = 5.0;  // :726
  const int steps = (int)jsRound(DECK_H / 0.17);
  for (int i = 0; i < steps; i++) {
    const double y = (i * DECK_H) / steps;
    const double depth = (flight * (steps - i)) / steps;
    const P2 sp = at(pu1 - 2.6, REACH + depth / 2);
    boxAlong(out, sp.x, y + DECK_H / steps / 2, sp.z, 2.6, DECK_H / steps / 2, depth / 2, e.h, i % 2 == 0 ? PAVING : PAVING_DK, CONC_TAG);
  }
  const P2 sc = at(pu0 + 4.5, REACH * 0.72);  // :738
  box(out, sc.x, DECK_H + 0.2, sc.z, 1.3, 0.2, 1.3, GRANITE, GRAN_TAG);
  for (int i = 0; i <= 22; i++) {
    const double t = -0.14 + ((double)i / 22) * 1.28;
    const double a0 = t * M_PI * 2;
    const double a1 = (t + 1.28 / 22) * M_PI * 2;
    const double R = 2.2;
    const V3 p0{sc.x + jsCos(a0) * R * 0.35, DECK_H + 0.4 + R + jsSin(a0) * R, sc.z + jsCos(a0) * R * 0.94};
    const V3 p1{sc.x + jsCos(a1) * R * 0.35, DECK_H + 0.4 + R + jsSin(a1) * R, sc.z + jsCos(a1) * R * 0.94};
    strut(out, p0, p1, 0.5, 0.22, {0.82, 0.83, 0.85}, METAL_TAG);
  }
  }
  auto signAtM = [&](double u, double y, double off) { const P2 p = at(u, off); return signPoint(p.x, y, p.z, jsAtan2(e.nx, e.nz)); };  // :745
  { SignSpec ss; ss.type = "flat"; ss.text = "MOSCONE CENTER"; ss.h = 1.2; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.96, 0.96, 0.97}; ss.tracking = 0.3; ss.lit = "front"; const double right = cu - cornerW / 2 - .8; ss.w = more ? jsMin(30, right - 1.2) : jsMin(e.L * 0.62, 30); ss.standoff = 0.12; sign(out, ss, signAtM(more ? right - *ss.w / 2 : e.L * 0.5, PATIO_H + DECK_H * 0.55, 0.2)); }  // :750
  if (!more) { SignSpec ss; ss.type = "flat"; ss.text = "MOSCONE NORTH"; ss.h = 0.5; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.2, 0.2, 0.23}; ss.tracking = 0.18; ss.lit = "none"; ss.w = jsMin(e.L * 0.3, 12); ss.standoff = 0.1; sign(out, ss, signAtM(pu1 + (e.L - pu1) * 0.38, 3.3, 0.34)); }  // :754
  for (int i = 0; i < 9; i++) {  // :767
    const P2 p = at(pu1 + 1.5 + i * 1.8, REACH + 1.4);
    prism(out, p.x, p.z, 0, 0.9, 0.12, 8, PALEMETAL, METAL_TAG);
  }
}

inline const Ring& SKYBRIDGE() {  // :860
  static const Ring r = ringOf({{-15.5, 15.7}, {-14.0, 14.3}, {-12.8, 13.0}, {15.4, -15.6}});
  return r;
}

// yerba-buena.ts:853 mosconeSkybridge
inline void mosconeSkybridge(MeshBuilder& out, const Fit&) {
  const double Y = BRIDGE_H - 0.4;
  const double W = 5.0;
  const double D = 2.6;
  Ring SB = SKYBRIDGE(); if (moscone_hall::on()) SB.back() = {21.6, -21.9};   // (port) on into the hall of 2019, whose front stands 8 m further back
  for (int i = 0; i + 1 < (int)SB.size(); i++) {
    const Edge e = edge(SB, i);
    const double ang = e.h;
    const double um = e.L / 2;
    const double cx = e.a.x + e.tx * um;
    const double cz = e.a.z + e.tz * um;
    boxAlong(out, cx, Y - 0.2, cz, e.L / 2, 0.2, W / 2 - 0.3, ang, SOFFIT, METAL_TAG);
    const int cols = (int)jsMax(2, jsRound(e.L / 2.6));
    for (int a = 0; a < cols; a++) {
      for (int off : {-1, 1}) {
        const double u = ((a + 0.5) / cols) * e.L;
        const P2 p{e.a.x + e.tx * u + e.nx * off * (W / 4 - 0.1), e.a.z + e.tz * u + e.nz * off * (W / 4 - 0.1)};
        boxAlong(out, p.x, Y - 0.47, p.z, e.L / cols / 2 - 0.07, 0.03, W / 4 - 0.22, e.h, SOFFIT_LT, METAL_TAG);
      }
    }
    for (int s : {-1, 1}) {  // :922
      boxAlong(out, cx + e.nx * s * W / 2, Y + 0.25, cz + e.nz * s * W / 2, e.L / 2, 0.65, 0.22, ang, PALEMETAL, METAL_TAG);
      boxAlong(out, cx + e.nx * s * (W / 2 - 0.22), Y + 0.9 + D / 2, cz + e.nz * s * (W / 2 - 0.22), e.L / 2, D / 2, 0.1, ang, GREENGLASS, GLASS_TAG);
      const int bays = (int)jsMax(2, jsRound(e.L / 1.5));
      for (int k = 0; k <= bays; k++) {
        const double u = ((double)k / bays) * e.L;
        boxAlong(out, e.a.x + e.tx * u + e.nx * s * (W / 2 - 0.14), Y + 0.9 + D / 2, e.a.z + e.tz * u + e.nz * s * (W / 2 - 0.14), 0.05, D / 2, 0.05, ang, PALEMETAL, METAL_TAG);
      }
    }
    boxAlong(out, cx, Y + 0.9 + D + 0.15, cz, e.L / 2, 0.15, W / 2, ang, PALEMETAL, METAL_TAG);
  }
}

inline const Ring& SOUTH_RING() {  // :917
  static const Ring r = ringOf({{-46.19, -13.12}, {1.3, 36.7}, {11.1, 46.5}, {46.4, 11.3}, {31.6, -3.6}, {31.5, -3.7},
                                {18.2, -17.0}, {-11.1, -46.5}, {-17.5, -40.1}, {-49.85, -21.12}});
  return r;
}

// yerba-buena.ts:960 mosconeSouthDeck
inline void mosconeSouthDeck(MeshBuilder& out, const Fit&) {
  const Ring& ring = SOUTH_RING();
  capPolygon(out, ring, SOUTH_DECK_H, PAVING, CONC_TAG, 6);
  const bool now = moscone_hall::on();
  if (now) {   // (port) the hall of 2019 along Howard Street, from the corner hall to the deck's end, on the deck's own edge
    moscone_hall::Hall h; h.U = SOUTH_DECK_H; h.T = 20; h.D = 20; h.nearEnd = false; h.doors = {33, 66}; h.name = "MOSCONE SOUTH"; h.portal = 16.7; h.seed = 3;
    moscone_hall::hall(out, blank_wall::along({11.1, 46.5}, {-46.19, -13.12}, -.7209, .6930), h);
  }
  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge e = edge(ring, i);
    if (e.L < 2) continue;
    if (now) { if (i <= 2) continue; blank_wall::wall(out, e.b, e.a, -e.nx, -e.nz, 0, SOUTH_DECK_H, {.40, .39, .37}, blank_wall::PRECAST, true, false);
      if (i == 8 && blank_wall::more()) {   // climbing plants on the long wall to the south-west, clear of its doors
        const blank_wall::At w = blank_wall::along(e.b, e.a, -e.nx, -e.nz); const std::vector<double> doors = blank_wall::doorPlaces(w); geo::ivy::IvyOpts o; o.y = 0; o.reach = 5.2; o.vary = 2.2; o.max = SOUTH_DECK_H - .3; o.seed = 41; o.colour = Rgb{.13, .215, .10};
        o.skip = [doors](double u) { for (double d : doors) if (std::fabs(d - u) < 2.0) return true; return false; }; geo::ivy::ivyWall(out, w(0, 0), w(w.L, 0), P2{w.nx, w.nz}, o);
      } }   // (port) one cast wall; the ring runs clockwise, so outwards is -n; 0 and 1 are the new front, 2 is the corner hall's own end
    else panelWall(out, e, 0, SOUTH_DECK_H, 5.0, 0.6, PRECAST, PRECAST_DK, CONC_TAG);
    if (i == 6 || i == 8 || i == 9) continue;
    const double um = e.L / 2;
    const double ang = e.h;
    boxAlong(out, e.a.x + e.tx * um - e.nx * 0.2, SOUTH_DECK_H + 0.1, e.a.z + e.tz * um - e.nz * 0.2, e.L / 2, 0.1, 0.4, ang, PRECAST_DK, CONC_TAG);
    boxAlong(out, e.a.x + e.tx * um - e.nx * 0.35, SOUTH_DECK_H + 0.65, e.a.z + e.tz * um - e.nz * 0.65, e.L / 2, 0.55, 0.22, ang, PRECAST, CONC_TAG);
  }
  const Edge up = edge(ring, 0);  // :985
  const int steps = (int)jsRound(SOUTH_DECK_H / 0.17);
  if (!now) for (int i = 0; i < steps; i++) {   // (port: these steps lay hidden under the deck)
    const double y = (i * SOUTH_DECK_H) / steps;
    const double outw = 0.32 * (steps - i);
    const double um = up.L / 2;
    boxAlong(out, up.a.x + up.tx * um + up.nx * outw / 2, y + SOUTH_DECK_H / steps / 2, up.a.z + up.tz * um + up.nz * outw / 2, up.L * 0.34, SOUTH_DECK_H / steps / 2, outw / 2,
             up.h, i % 2 == 0 ? PAVING : PAVING_DK, CONC_TAG);
  }
  for (int i = 0; i < 4; i++) {  // :997
    prism(out, 6 + i * 1.6, -8 - i * 1.6, SOUTH_DECK_H + 0.05 * i, SOUTH_DECK_H + 0.45 + 0.35 * i, 13 - i * 2.6, 20, i % 2 == 0 ? LAWN : LAWN_DK, 0, (13 - i * 2.6) * 0.92);
  }
}

// yerba-buena.ts:1010 mosconeOpenBridge
inline void mosconeOpenBridge(MeshBuilder& out, const Fit&) {
  const Ring OB = ringOf({{-16.6, 7.6}, {16.6, -7.6}});  // :1008
  const double Y = SOUTH_DECK_H;
  const double W = 9.0;
  const Edge e = edge(OB, 0);
  const double ang = e.h;
  const double um = e.L / 2;
  const double cx = e.a.x + e.tx * um;
  const double cz = e.a.z + e.tz * um;
  boxAlong(out, cx, Y - 0.55, cz, e.L / 2 + 1.2, 0.3, W / 2 - 0.45, ang, PALEMETAL, CONC_TAG);
  for (int s : {-1, 1}) {
    boxAlong(out, cx + e.nx * s * W / 2, Y - 0.45, cz + e.nz * s * W / 2, e.L / 2 + 1.2, 0.5, 0.45, ang, PRECAST_DK, CONC_TAG);
    boxAlong(out, cx + e.nx * s * (W / 2 - 0.1), Y + 0.5, cz + e.nz * s * (W / 2 - 0.1), e.L / 2 + 1.2, 0.55, 0.2, ang, PRECAST, CONC_TAG);
  }
  boxAlong(out, cx, Y - 0.06, cz, e.L / 2 + 1.2, 0.06, W / 2 - 0.3, ang, PAVING, CONC_TAG);
  for (int s : {-1, 1}) {  // :1033
    const double u = um + s * (e.L / 2 - 2.5);
    for (int k = 0; k < 6; k++) {
      const double y0 = (k * (Y - 0.85)) / 6;
      const double y1 = ((k + 1) * (Y - 0.85)) / 6;
      const double r = 0.95 - 0.55 * ((double)k / 6);
      prism(out, e.a.x + e.tx * u, e.a.z + e.tz * u, y0, y1, r, 10, PRECAST_DK, CONC_TAG, r);
    }
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "yerbaBuenaGardens") yerbaBuenaGardens(out, f);
  else if (k == "mlkWaterfall") mlkWaterfall(out, f);
  else if (k == "mosconeNorth") mosconeNorth(out, f);
  else if (k == "mosconeSkybridge") mosconeSkybridge(out, f);
  else if (k == "mosconeSouthDeck") mosconeSouthDeck(out, f);
  else if (k == "mosconeOpenBridge") mosconeOpenBridge(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) {
  return k == "yerbaBuenaGardens" || k == "mlkWaterfall" || k == "mosconeNorth" || k == "mosconeSkybridge" || k == "mosconeSouthDeck" || k == "mosconeOpenBridge";
}

}  // namespace sf_yerba_buena_ts
}  // namespace geo
