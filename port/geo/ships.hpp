// ships.hpp — src/render/ships.ts (containerShip, cruiseShip, SHIP_SIZES) and src/render/sf/big-ships.ts (queenMary2, destroyer, carrier, amphib, BIG_SIZES).
// Line-by-line port, TS names kept. Local +z forward, waterline y = 0, fitted to the L x B given; varieties by seed (moored.ts's Rnd).
#pragma once
#include "tune.hpp"
#include "moored.hpp"

namespace geo {
namespace ships {
using boatkit::Rgb; using boatkit::Rnd; using boatkit::rnd; using boatkit::pick; using boatkit::F; using boatkit::hull; using boatkit::planTier; using boatkit::railing; using boatkit::HullShape;
using boatkit::DARK; using boatkit::GLASS; using boatkit::LIGHT; using boatkit::STEEL; using boatkit::WHITE; using boatkit::SHIP_HULL;

inline const std::vector<Rgb> BOX_COLOURS = {{0.7, 0.13, 0.11}, {0.12, 0.3, 0.6}, {0.15, 0.45, 0.3}, {0.85, 0.55, 0.12}, {0.55, 0.56, 0.58}, {0.9, 0.9, 0.88},
  {0.3, 0.18, 0.12}, {0.08, 0.22, 0.4}, {0.75, 0.3, 0.1}, {0.45, 0.12, 0.35}, {0.2, 0.55, 0.6}, {0.6, 0.15, 0.12}};  // ships.ts:16
struct Livery { Rgb hc, boot, sup; };
inline const Livery LINER_LIVERIES[5] = {{{0.12, 0.2, 0.42}, {0.55, 0.12, 0.1}, WHITE}, {{0.1, 0.11, 0.13}, {0.55, 0.12, 0.1}, WHITE}, {{0.15, 0.45, 0.35}, {0.55, 0.12, 0.1}, WHITE},
  {{0.55, 0.62, 0.68}, {0.55, 0.12, 0.1}, WHITE}, {{0.6, 0.1, 0.08}, {0.25, 0.25, 0.27}, WHITE}};  // ships.ts:22
inline const HullShape OCEAN_HULL = {30, 1.6, 0.04, 14, 2.4, 0.6, 2, 0};
inline const HullShape LINER_HULL = {40, 1.5, 0.03, 16, 2.6, 0.55, 1.5, 0};
TUNE(double, CL, 12.2); TUNE(double, CW, 2.44); TUNE(double, CH, 2.59);  // ships.ts:36 a 40 ft box

/** A CONTAINER SHIP (ships.ts:44) */
inline void containerShip(MeshBuilder& out, double L, double B, double seed) {
  Rnd r = rnd(seed);
  const bool ocean = L > 150;
  Livery lv = {{0.12, 0.13, 0.15}, {0.55, 0.12, 0.1}, WHITE};
  if (ocean) { const double x = r(); lv = LINER_LIVERIES[(size_t)std::floor(x * 5) % 5]; }
  const Rgb hc = lv.hc, boot = lv.boot, sup = lv.sup;
  const double free = ocean ? 3 + B * 0.18 : 0.9;
  { HullShape sh = SHIP_HULL; sh.bow = 6;
    hull(out, L, B, -0.6, free, ocean ? OCEAN_HULL : sh, hc, ocean ? hc : Rgb{0.85, 0.65, 0.15}, 0.3, Rgb{0.32, 0.34, 0.33}); }
  box(out, 0, 0.1, -L * 0.02, B / 2 - 0.05, 0.5, L / 2 - (ocean ? 24 : 6), boot, F);
  const double h = L / 2;
  const bool forwardBridge = ocean && r() > 0.65;
  const double bridgeZ = forwardBridge ? h - L * 0.3 : -h + (ocean ? 22 : 7);
  const double tiers = ocean ? 4 + std::floor(r() * 4) : 2 + std::floor(r() * 2);
  const double rows = jsMax(2, std::floor((B - 1.5) / CW));
  const double x0 = -((rows - 1) * CW) / 2;
  const double fill = 0.75 + r() * 0.25;
  const double zFore = h - (ocean ? 28 : 7), zAft = -h + (ocean ? 10 : 12);
  for (double z = zFore - CL / 2; z > zAft; z -= CL + (ocean ? 0.9 : 0.3)) {
    if (std::fabs(z - bridgeZ) < (ocean ? 12 : 6)) continue;
    const double taper = ocean ? jsMin(1, (h - std::fabs(z)) / 45) : 1;
    for (int i = 0; i < rows; i++) {
      const double x = x0 + i * CW;
      if (std::fabs(x) > (B / 2 - 0.8) * jsMin(1, taper + 0.3)) continue;
      const double f1 = r() < fill ? 1 : r();
      const double n = jsMax(0, jsRound(tiers * taper * f1));
      for (int t = 0; t < n; t++) { const double ci = std::floor(r() * (double)BOX_COLOURS.size()); box(out, x, free + CH * t + CH / 2, z, CW / 2 - 0.04, CH / 2 - 0.05, CL / 2 - 0.05, BOX_COLOURS[(size_t)ci], F); }
    }
    if (ocean) for (double s : {-1.0, 1.0}) box(out, s * (B / 2 - 0.3), free + 2, z - CL / 2 - 0.45, 0.25, 2, 0.3, STEEL, F);
  }
  const double bh = ocean ? CH * tiers + 12 : 6.5;
  const double bw = ocean ? B / 2 - 2 : 2;
  const double bd = ocean ? 7 : 2;
  box(out, 0, free + bh / 2, bridgeZ, bw, bh / 2, bd, sup, F);
  for (double y = free + 3; y < free + bh - 3; y += 2.8) box(out, 0, y, bridgeZ + bd + 0.02, bw - 0.6, 0.45, 0.03, GLASS, F);
  box(out, 0, free + bh - 1.2, bridgeZ, bw + 0.03, 0.9, bd + 0.03, GLASS, F);
  if (ocean) box(out, 0, free + bh - 0.5, bridgeZ + 1, B / 2 + 0.6, 0.35, 2.2, sup, F);
  const double fz = forwardBridge ? -h + 18 : bridgeZ - bd - 4;
  if (ocean) {
    { const Rgb c = pick(r, {boot, DARK, sup, Rgb{0.85, 0.65, 0.15}}); box(out, 0, free + bh * 0.55, fz, 3.5, bh * 0.55, 3, c, F); }
    box(out, 0, free + bh * 1.1 + 0.4, fz, 3.6, 0.4, 3.1, DARK, F);
  }
  prism(out, 0, bridgeZ, free + bh, free + bh + (ocean ? 6 : 2.5), 0.2, 4, sup, F);
  box(out, 0, free + bh + (ocean ? 6 : 2.5), bridgeZ, 0.15, 0.15, 0.15, LIGHT, EMIT);
}

/** A CRUISE SHIP (ships.ts:101): modern / classic / expedition */
enum class Look { modern, classic, expedition, any };
inline void cruiseShip(MeshBuilder& out, double L, double B, double seed, Look only = Look::any) {
  Rnd r = rnd(seed);
  Look picked = Look::expedition;
  if (!(L < 140)) { const double x = r(); picked = (size_t)std::floor(x * 3) % 3 == 2 ? Look::classic : Look::modern; }
  const Look look = only != Look::any ? only : picked;
  const bool modern = look == Look::modern;
  const double h = L / 2;
  const Rgb accent = pick(r, {Rgb{0.1, 0.2, 0.45}, Rgb{0.1, 0.11, 0.13}, Rgb{0.6, 0.1, 0.08}, Rgb{0.1, 0.4, 0.5}, Rgb{0.85, 0.65, 0.15}});
  Rgb hullC = WHITE;
  if (!modern) hullC = look == Look::classic ? pick(r, {DARK, Rgb{0.1, 0.2, 0.45}}) : pick(r, {DARK, Rgb{0.6, 0.1, 0.08}, Rgb{0.1, 0.2, 0.45}});
  HullShape shape = LINER_HULL; shape.bow = L * 0.16; shape.stern = L * 0.05; shape.sternTip = 0.75; shape.sheer = modern ? 0.6 : 1.5;
  const double deckH = 2.9;
  const double free = (look == Look::expedition ? 2 : 3) * deckH;
  hull(out, L, B, -0.6, free, shape, hullC, std::nullopt, 0, Rgb{0.42, 0.47, 0.46});
  box(out, 0, 0.3, -2, B / 2 - 0.05, 0.7, h - L * 0.18, look == Look::classic ? Rgb{0.55, 0.12, 0.1} : accent, F);
  const double zs0 = -h + L * 0.06, zs1 = h - L * 0.17;
  for (double y : {free - 4.3, free - 1.5}) for (double sd : {-1.0, 1.0}) box(out, sd * (B / 2 + 0.02), y, (zs0 + zs1) / 2, 0.03, 0.4, (zs1 - zs0) / 2, modern ? Rgb{0.22, 0.27, 0.32} : Rgb{0.85, 0.85, 0.82}, F);
  const double lb = 3.6;
  planTier(out, L, B, shape, -h + L * 0.08, h - L * 0.11, free, free + lb, 2.2, Rgb{0.3, 0.32, 0.34}, false);
  for (double z = -h + L * 0.16; z < h - L * 0.26; z += 11) for (double sd : {-1.0, 1.0}) {
    box(out, sd * (B / 2 - 1.3), free + 1.7, z, 1.15, 0.95, 4.3, Rgb{0.97, 0.52, 0.1}, F);
    box(out, sd * (B / 2 - 1.3), free + 2.75, z, 0.9, 0.12, 3.6, WHITE, F);
  }
  const double y0 = free + lb;
  planTier(out, L, B, shape, -h + L * 0.07, h - L * 0.1, y0 - 0.25, y0, 0, WHITE);
  const double decks = modern ? jsMax(6, jsRound(B / 3.3)) : look == Look::classic ? 5 + std::floor(r() * 2) : 4;
  auto front = [&](double d) { return h - L * (modern ? 0.075 : 0.15) - d * (modern ? 1.3 : 2.6); };
  auto back = [&](double d) { return -h + L * 0.06 + (modern ? jsMax(0, d - decks + 5) * 4.5 : d * 3.5 + (look == Look::expedition ? L * 0.15 : 0)); };
  for (int d = 0; d < decks; d++) {
    const double y = y0 + d * deckH;
    const double z0 = back(d), z1 = front(d);
    if (z1 - z0 < 12) break;
    planTier(out, L, B, shape, z0, z1, y, y + 0.45, modern ? 0 : 0.3, WHITE);
    planTier(out, L, B, shape, z0 + 0.6, z1 - 0.6, y + 0.45, y + deckH, modern ? 0.9 : 0.3, modern ? Rgb{0.3, 0.37, 0.43} : WHITE, false);
    if (!modern) for (double sd : {-1.0, 1.0}) box(out, sd * (B / 2 - 0.27), y + 1.6, (z0 + z1) / 2, 0.03, 0.45, (z1 - z0) / 2 - 2, GLASS, F);
    if (modern) planTier(out, L, B, shape, z0 + 0.3, z1 - 0.3, y + 1.35, y + 1.45, 0.05, WHITE, false);
  }
  const double top = y0 + decks * deckH;
  if (modern) {
    const double zc0 = back(decks - 1) + 1, zc1 = jsMin(front(decks - 1), h - L * 0.16) - 1;
    for (double z = zc0; z < zc1; z += 4.2) for (double sd : {-1.0, 1.0}) box(out, sd * (B / 2 - 0.45), (y0 + top) / 2, z, 0.45, (top - y0) / 2, 0.09, WHITE, F);
  }
  planTier(out, L, B, shape, back(decks - 1), front(decks - 1), top, top + 0.3, 0.2, WHITE);
  const double bz = front(decks - 1) - 4;
  box(out, 0, top + 1.4, bz, B / 2 + 1.2, 1.1, 2.4, WHITE, F);
  box(out, 0, top + 1.55, bz + 2.42, B / 2 - 0.5, 0.55, 0.03, GLASS, F);
  const double fz = modern ? -h + L * 0.24 : -L * 0.04;
  const double fh = look == Look::expedition ? 7 : modern ? 19 : 15;
  const double fw = look == Look::expedition ? 2.4 : B * 0.17;
  for (int k = 0; k < 3; k++) box(out, 0, top + 0.3 + (fh / 3) * (k + 0.5), fz - k * 1.6, fw * (1 - k * 0.06), fh / 6, fw * 2.1, k == 2 || look == Look::classic ? accent : WHITE, F);
  box(out, 0, top + 0.5 + fh, fz - 3.4, fw * 0.8, 0.35, fw * 1.9, DARK, F);
  if (look != Look::expedition) {
    const double pz = (fz + bz) / 2;
    for (double dz : {-10.0, 8.0}) box(out, 0, top + 0.35, pz + dz, B * 0.18, 0.05, 5, Rgb{0.25, 0.62, 0.78}, F);
    for (double sd : {-1.0, 1.0}) box(out, sd * (B / 2 - 1.5), top + 1.3, pz, 0.04, 1.0, 22, GLASS, F);
    for (double z = pz - 20; z < pz + 20; z += 1.6) for (double sd : {-1.0, 1.0}) if (r() > 0.35) box(out, sd * (B * 0.3), top + 0.5, z, 0.35, 0.15, 0.8, WHITE, F);
    prism(out, 0, pz - 26, top + 0.3, top + 5, B * 0.2, 10, GLASS, F, B * 0.05);
    if (modern) {
      box(out, B * 0.2, top + 0.4, fz - fw * 2.4 - 10, B * 0.15, 0.08, 7, Rgb{0.25, 0.5, 0.3}, F);
      for (int k = 0; k < 8; k++) {
        const double a = k * 0.9;
        const Rgb c = pick(r, {Rgb{0.95, 0.75, 0.1}, Rgb{0.2, 0.5, 0.85}, Rgb{0.9, 0.3, 0.2}});
        box(out, jsSin(a) * 3.5 - B * 0.15, top + 1.5 + k * 1.1, fz + fw * 2.4 + 4 + jsCos(a) * 3.5, 1.4, 0.45, 0.45, c, F);
      }
    }
    for (double sd : {-1.0, 1.0}) railing(out, sd * (B / 2 - 0.4), top + 0.3, back(decks - 1) + 1, bz - 3, WHITE);
  }
  prism(out, 0, bz - 1, top + 2.5, top + 9, 0.25, 4, WHITE, F);
  box(out, 0, top + 9, bz - 1, 0.2, 0.2, 0.2, LIGHT, EMIT);
}

struct Sz { double L, B; };
inline const Sz SZ_CONTAINER_BARGE{110, 11.4}, SZ_FEEDER{160, 25}, SZ_PANAMAX{290, 32}, SZ_ULCV{360, 51}, SZ_EXPEDITION{120, 19}, SZ_CRUISE_MID{240, 30}, SZ_CRUISE_MEGA{330, 40};  // SHIP_SIZES

}  // namespace ships

// ============================================================ sf/big-ships.ts
namespace bigships {
using boatkit::Rgb; using boatkit::F; using boatkit::hull; using boatkit::planTier; using boatkit::railing; using boatkit::HullShape;
using boatkit::DARK; using boatkit::GLASS; using boatkit::LIGHT; using boatkit::WHITE;

inline const Rgb CUNARD_RED = {0.72, 0.12, 0.08}, BOOT = {0.55, 0.12, 0.1}, HAZE = {0.52, 0.55, 0.57}, HAZE_DARK = {0.4, 0.42, 0.44}, NAVY_DECK = {0.27, 0.28, 0.29}, FLIGHT_DECK = {0.22, 0.23, 0.24},
  MARK_W = {0.9, 0.9, 0.86}, MARK_Y = {0.92, 0.75, 0.15}, LIFEBOAT = {0.97, 0.52, 0.1};
struct BigSz { double L, B; };
inline const BigSz BIG_QM2{345, 41}, BIG_DESTROYER{155, 20}, BIG_CARRIER{333, 41}, BIG_AMPHIB{257, 32};
struct CarrierT { double deck = 77, angle = 0.16, aircraft = 22, deckY = 19; };
inline const CarrierT CARRIER{};
TUNE(double, MARK_LIFT, 0.12); TUNE(double, AMPHIB_DECKY, 17); TUNE(double, AMPHIB_AIRCRAFT, 12);

/** a flat slab over a convex polygon (x, z), from y0 to y1 (big-ships.ts:61) */
inline void slab(MeshBuilder& out, const std::vector<std::array<double, 2>>& poly, double y0, double y1, const Rgb& top, const Rgb& side) {
  double cx = 0, cz = 0;
  for (const auto& p : poly) { cx = cx + p[0] / (double)poly.size(); cz = cz + p[1] / (double)poly.size(); }
  for (size_t i = 0; i < poly.size(); i++) {
    const double x0 = poly[i][0], z0 = poly[i][1], x1 = poly[(i + 1) % poly.size()][0], z1 = poly[(i + 1) % poly.size()][1];
    out.quad({{{x0, y1, z0}, {x1, y1, z1}, {cx, y1, cz}, {cx, y1, cz}}}, {0, 1, 0}, boatkit::UVQ_, top, F);
    const double nx = z1 - z0, nz = -(x1 - x0), l = jsOr1(jsHypot({nx, nz}));
    out.quad({{{x0, y0, z0}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z0}}}, {-nx / l, 0, -nz / l}, boatkit::UVQ_, side, F);
    out.quad({{{x0, y1, z0}, {x1, y1, z1}, {x1, y0, z1}, {x0, y0, z0}}}, {nx / l, 0, nz / l}, boatkit::UVQ_, side, F);
  }
}

inline void queenMary2(MeshBuilder& out, double L = BIG_QM2.L, double B = BIG_QM2.B) {
  const double h = L / 2;
  const HullShape shape = {L * 0.2, 1.6, 0.03, L * 0.06, 2.2, 0.6, 3, 0};
  const double free = 16;
  hull(out, L, B, -1, free, shape, DARK, WHITE, 0.7, Rgb{0.45, 0.42, 0.38});
  box(out, 0, 0.2, -4, B / 2 - 0.05, 0.9, h - L * 0.2, BOOT, F);
  const double zs0 = -h + L * 0.07, zs1 = h - L * 0.2;
  for (double y : {free - 7, free - 4}) for (double sd : {-1.0, 1.0}) box(out, sd * (B / 2 + 0.02), y, (zs0 + zs1) / 2, 0.03, 0.35, (zs1 - zs0) / 2, Rgb{0.85, 0.84, 0.78}, F);
  const double lb = 4.2;
  planTier(out, L, B, shape, -h + L * 0.1, h - L * 0.21, free, free + lb, 2.6, Rgb{0.88, 0.88, 0.85}, false);
  for (double z = -h + L * 0.16; z < h - L * 0.3; z += 12) for (double sd : {-1.0, 1.0}) {
    box(out, sd * (B / 2 - 1.5), free + 2, z, 1.3, 1.0, 4.8, LIFEBOAT, F);
    box(out, sd * (B / 2 - 1.5), free + 3.1, z, 1.0, 0.12, 4.0, WHITE, F);
  }
  const double y0 = free + lb;
  planTier(out, L, B, shape, -h + L * 0.08, h - L * 0.2, y0 - 0.3, y0, 0, WHITE);
  const double DH = 2.9, decks = 7;
  auto front = [&](double d) { return h - L * 0.21 - d * 2.4; };
  auto back = [&](double d) { return -h + L * 0.07 + d * 5.5; };
  for (int d = 0; d < decks; d++) {
    const double y = y0 + d * DH;
    const double z0 = back(d), z1 = front(d);
    planTier(out, L, B, shape, z0, z1, y, y + DH, 0.4 + (d > 4 ? 1.5 : 0), WHITE, true);
    for (double sd : {-1.0, 1.0}) box(out, sd * (B / 2 - 0.38 - (d > 4 ? 1.5 : 0)), y + 1.5, (z0 + z1) / 2, 0.03, 0.55, (z1 - z0) / 2 - 2, GLASS, F);
    railing(out, 0, y + DH, z0 - 0.2, z0, WHITE);
  }
  const double top = y0 + decks * DH;
  const double bz = front(decks - 1) - 3;
  box(out, 0, top + 1.5, bz, B / 2 + 1, 1.3, 3, WHITE, F);
  box(out, 0, top + 1.7, bz + 3.02, B / 2 - 1, 0.6, 0.03, GLASS, F);
  wedge(out, 0, free + 1.2, h - L * 0.13, B * 0.34, 1.2, 0.8, 0.5, WHITE, F);
  prism(out, 0, bz - 6, top + 2.8, top + 16, 0.6, 4, WHITE, F, 0.3);
  box(out, 0, top + 16, bz - 6, 0.3, 0.3, 0.3, LIGHT, EMIT);
  const double fz = -L * 0.1, fh = 15, fw = B * 0.19;
  for (int k = 0; k < 4; k++) {
    const double y = top + 0.5 + (fh / 4) * (k + 0.5);
    box(out, 0, y, fz - k * 1.4, fw * (1 - k * 0.05), fh / 8, fw * 1.9, CUNARD_RED, F);
  }
  for (double yb : {0.55, 0.68}) box(out, 0, top + fh * yb, fz - 1.4 * (yb * 4 - 0.5), fw + 0.05, 0.35, fw * 1.92, DARK, F);
  box(out, 0, top + fh + 1, fz - 5, fw * 0.95, 0.9, fw * 1.8, DARK, F);
  const double pz = back(decks - 1) + 18;
  box(out, 0, top + 0.35, pz, B * 0.15, 0.05, 6, Rgb{0.25, 0.62, 0.78}, F);
  for (double sd : {-1.0, 1.0}) railing(out, sd * (B / 2 - 2.2), top, back(decks - 1) + 1, bz - 4, WHITE);
}

inline void destroyer(MeshBuilder& out, double L = BIG_DESTROYER.L, double B = BIG_DESTROYER.B) {
  const double h = L / 2;
  const HullShape shape = {L * 0.35, 1.4, 0.02, L * 0.05, 2.5, 0.8, 3, 0};
  const double free = 6;
  hull(out, L, B, -1, free, shape, HAZE, std::nullopt, 0, NAVY_DECK);
  box(out, 0, 0.05, -2, B / 2 - 0.05, 0.35, h - L * 0.3, DARK, F);
  const double gz = h - L * 0.2;
  wedge(out, 0, free + 1.2, gz, 1.8, 1.0, 2.2, 0.6, HAZE, F);
  strut(out, {0, free + 1.4, gz + 1.5}, {0, free + 1.9, gz + 8}, 0.25, 0.25, HAZE_DARK, F);
  const double vz[2] = {h - L * 0.29, -h + L * 0.22};
  for (double z : vz) for (int i = 0; i < 8; i++) box(out, ((i % 4) - 1.5) * 1.6, free + 0.12, z + std::floor(i / 4) * 1.8, 0.65, 0.08, 0.75, HAZE_DARK, F);
  const double dz0 = -L * 0.1, dz1 = h - L * 0.36;
  wedge(out, 0, free + 5, (dz0 + dz1) / 2, B * 0.42, 5, (dz1 - dz0) / 2, 1.4, HAZE, F);
  wedge(out, 0, free + 12, (dz0 + dz1) / 2 - 2, B * 0.3, 2, (dz1 - dz0) / 2 - 5, 0.8, HAZE, F);
  box(out, 0, free + 12.3, dz1 - 5.6, B * 0.25, 0.5, 0.05, DARK, F);
  for (double sd : {-1.0, 1.0}) box(out, sd * (B * 0.37), free + 8, dz1 - 7, 0.05, 1.8, 1.8, HAZE_DARK, F);
  box(out, 0, free + 8, dz1 - 0.6, 1.8, 1.8, 0.05, HAZE_DARK, F);
  strut(out, {0, free + 14, dz1 - 12}, {0, free + 30, dz1 - 16}, 1.0, 1.0, HAZE, F);
  for (double y : {22.0, 27.0}) box(out, 0, free + y, dz1 - 13.5 - (y - 14) * 0.25, 3.5 - (y - 22) * 0.3, 0.12, 0.2, HAZE, F);
  for (double z : {-L * 0.06, -L * 0.2}) {
    wedge(out, 0, free + 6.5, z, 2.3, 4, 3.2, 0.5, HAZE, F);
    box(out, 0, free + 10.7, z, 1.5, 0.3, 2.4, DARK, F);
  }
  box(out, 0, free + 3, -L * 0.29, B * 0.4, 3, L * 0.06, HAZE, F);
  box(out, 0, free + MARK_LIFT, -h + L * 0.08, B * 0.3, 0.02, L * 0.05, MARK_W, F);
  box(out, 0, free + MARK_LIFT + 0.05, -h + L * 0.08, B * 0.27, 0.02, L * 0.045, NAVY_DECK, F);
  for (double sd : {-1.0, 1.0}) railing(out, sd * (B / 2 - 0.3), free, -h + 2, h - L * 0.25, HAZE);
}

/** a parked aircraft: fuselage, swept wings, tail, nose to +z, at (x, y, z) turned by a (big-ships.ts:~134) */
inline void aircraft(MeshBuilder& out, double x, double y, double z, double a, double s = 1, bool heli = false) {
  const double c = jsCos(a), sn = jsSin(a);
  auto P = [&](double dx, double dy, double dz) -> V3 { return {x + dx * c + dz * sn, y + dy, z - dx * sn + dz * c}; };
  const Rgb col = {0.58, 0.6, 0.62};
  strut(out, P(0, 0.9 * s, -7 * s), P(0, 0.9 * s, 7 * s), 1.4 * s, 1.4 * s, col, F);
  if (heli) {
    strut(out, P(-7 * s, 2.1 * s, 0), P(7 * s, 2.1 * s, 0), 0.4 * s, 0.1 * s, DARK, F, false);
    strut(out, P(0, 2.1 * s, -7 * s), P(0, 2.1 * s, 7 * s), 0.4 * s, 0.1 * s, DARK, F, false);
    return;
  }
  strut(out, P(-5.5 * s, 0.9 * s, -1.5 * s), P(5.5 * s, 0.9 * s, -1.5 * s), 3.2 * s, 0.25 * s, col, F);
  strut(out, P(0, 1.2 * s, -6 * s), P(0, 3.6 * s, -6.5 * s), 1.6 * s, 0.25 * s, col, F);
}

inline void carrier(MeshBuilder& out, double L = BIG_CARRIER.L, double B = BIG_CARRIER.B) {
  const double h = L / 2;
  const HullShape shape = {L * 0.22, 1.5, 0.05, L * 0.04, 3, 0.85, 1, 0};
  const double y = CARRIER.deckY;
  hull(out, L, B, -1, y - 3, shape, HAZE, std::nullopt, 0, std::nullopt);
  box(out, 0, 0, -6, B / 2 - 0.05, 0.6, h - L * 0.22, DARK, F);
  box(out, 0, y - 3.1, -4, B / 2 + 4, 1.9, h - 30, HAZE, F);
  const double W = CARRIER.deck / 2;
  const std::vector<std::array<double, 2>> deck = {{B / 2 + 8, -h + 2}, {B / 2 + 10, h - 70}, {8, h}, {-12, h}, {-B / 2 - 1, h - 60}, {-W, -h + 120}, {-W + 4, -h + 30}, {-B / 2 - 2, -h + 2}};
  slab(out, deck, y - 1.2, y, FLIGHT_DECK, HAZE);
  const double ang = CARRIER.angle;
  for (double t = -120; t < 120; t += 14) box(out, -12 - jsSin(ang) * t, y + MARK_LIFT, -h + 150 + jsCos(ang) * t, 0.4, 0.02, 4, MARK_W, F);
  for (double sd : {-1.0, 1.0}) box(out, sd * 5 + 2, y + MARK_LIFT, h - 50, 0.3, 0.02, 40, MARK_Y, F);
  box(out, -12, y + MARK_LIFT, -h + 40, 12, 0.02, 0.4, MARK_W, F);
  const double ix = B / 2 + 4, iz = -L * 0.12;
  box(out, ix, y + 9, iz, 4, 9, 14, HAZE, F);
  box(out, ix, y + 15, iz + 6, 4.1, 0.9, 7, DARK, F);
  box(out, ix, y + 18.5, iz + 3, 3, 1.5, 6, HAZE, F);
  prism(out, ix, iz - 2, y + 20, y + 38, 0.8, 4, HAZE, F, 0.4);
  box(out, ix, y + 31, iz - 2, 3.5, 0.2, 0.5, HAZE, F);
  box(out, ix, y + 26, iz - 2, 0.2, 2, 2.6, HAZE_DARK, F);
  box(out, ix - 4.05, y + 12, iz + 3, 0.05, 2, 1.6, MARK_W, F);
  for (int i = 0; i < CARRIER.aircraft; i++) {
    const bool fwd = i < CARRIER.aircraft / 2;
    const double z = fwd ? h - 30 - (i % 11) * 14 : -h + 30 + (i % 11) * 13;
    const double x = fwd ? (i % 2 ? B / 2 - 2 : B / 2 - 14) : B / 2 + 1 - (i % 2) * 11;
    if (std::fabs(z - iz) < 22) continue;
    aircraft(out, x, y, z, fwd ? -2.3 : 2.4, 1);
  }
}

inline void amphib(MeshBuilder& out, double L = BIG_AMPHIB.L, double B = BIG_AMPHIB.B) {
  const double h = L / 2;
  const HullShape shape = {L * 0.15, 1.8, 0.2, L * 0.02, 4, 0.95, 1.2, 0};
  const double y = AMPHIB_DECKY;
  hull(out, L, B, -1, y - 1.2, shape, HAZE, std::nullopt, 0, std::nullopt);
  box(out, 0, 0, -4, B / 2 - 0.05, 0.6, h - L * 0.16, DARK, F);
  const double W = B / 2 + 2;
  slab(out, {{W, -h + 1}, {W, h - 30}, {W - 6, h - 4}, {-W + 6, h - 4}, {-W, h - 30}, {-W, -h + 1}}, y - 1.2, y, FLIGHT_DECK, HAZE);
  for (int k = 0; k < 6; k++) {
    const double z = h - 40 - k * 36;
    box(out, -W + 9, y + MARK_LIFT, z, 7, 0.02, 0.25, MARK_W, F);
    box(out, -W + 9, y + MARK_LIFT, z, 0.25, 0.02, 7, MARK_W, F);
  }
  box(out, 2, y + MARK_LIFT, 0, 0.3, 0.02, h - 12, MARK_Y, F);
  const double ix = W - 5, iz = -L * 0.02;
  box(out, ix, y + 8, iz, 4.2, 8, 22, HAZE, F);
  box(out, ix, y + 12.5, iz + 10, 4.3, 1, 8, DARK, F);
  box(out, ix, y + 17, iz + 4, 3.2, 1.2, 9, HAZE, F);
  prism(out, ix, iz - 4, y + 18, y + 33, 0.7, 4, HAZE, F, 0.35);
  for (double z : {iz - 14, iz - 5}) box(out, ix, y + 17.5, z, 2.8, 1.5, 2.8, HAZE, F);
  for (int i = 0; i < AMPHIB_AIRCRAFT; i++) {
    const double z = h - 45 - i * 17;
    aircraft(out, -W + 9 + (i % 3) * 6, y, z, 0.3, 0.75, i % 2 == 0);
  }
}
}  // namespace bigships
}  // namespace geo
