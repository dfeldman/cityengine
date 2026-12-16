// river_traffic.hpp — src/render/river-traffic.ts (the path mover: boats going to and fro along a river line or a bay route, keeping right, turning at the ends, a slow roll),
// src/render/paris/boats.ts (the Seine's fleet: bateaux-mouches, Batobus, sand barge, convoys ...) and src/render/sf/boats.ts (the Bay's routes and kinds).
// Line-by-line port, TS names kept. The TS class's Babylon bodies (Mesh, materials) are the caller's: this header builds each boat's body and wake as MeshBuilders,
// and `update` returns each boat's pose (enabled, position, rotation) for the caller to draw.
#pragma once
#include "boats.hpp"
#include "js_tan.hpp"
#include "ships.hpp"

namespace geo {
namespace rivertraffic {
using boatkit::Rgb; using boatkit::F; using boatkit::GLASS; using boatkit::DARK; using boatkit::WHITE;

inline const std::vector<Rgb> SHIRTS = {{0.8, 0.2, 0.2}, {0.2, 0.35, 0.7}, {0.95, 0.85, 0.3}, {0.9, 0.9, 0.9}, {0.15, 0.15, 0.18}, {0.3, 0.6, 0.35}, {0.85, 0.5, 0.6}};  // river-traffic.ts:26

/** river-traffic.ts:28 rnd: `s = seed >>> 0` (not moored.ts's) */
struct Rnd {
  uint32_t s;
  explicit Rnd(double seed) : s(toUint32(seed)) {}
  double operator()() { s = (uint32_t)imul((double)(s ^ (s >> 15)), (double)0x2c1b3c6d) + 0x9e3779b9u; return (double)(s % 10000u) / 10000.0; }
};

/** the bow: a hull narrowed in three steps ahead of z0 (river-traffic.ts:34) */
inline void bow(MeshBuilder& out, double z0, double B, double y, double h, const Rgb& c, double step = 0.9) {
  for (int k = 0; k < 3; k++) box(out, 0, y, z0 + k * step + step / 2, B * (0.82 - k * 0.24), h, step / 2, c, F);
}

/** A boat's wake (river-traffic.ts:44): the two arms of the V from the bow and the churned water behind the stern; kind 3 in the fountains' material */
inline void wake(MeshBuilder& out, double L, double B) {
  const double y = 0.05;
  auto q = [&](const std::array<V3, 4>& p) { out.quad(p, {0, 1, 0}, boatkit::UVQ_, {3, 0, 0}, 0); };
  const double len = jsMax(jsMin(14, L * 6), L * 2.6);
  const double k = jsTan((19.5 * M_PI) / 180);
  for (double s : {-1.0, 1.0}) {
    const double x0 = s * B * 0.9, z0 = L - 1;
    const double x1 = s * (B + len * k), z1 = L - 1 - len;
    const double w0 = 0.5, w1 = 2.5 + L * 0.08;
    q({{{x0 - w0 * s, y, z0}, {x0 + w0 * s, y, z0}, {x1 + w1 * s, y, z1}, {x1 - w1 * s, y, z1}}});
  }
  q({{{-B * 0.7, y + 0.01, -L}, {B * 0.7, y + 0.01, -L}, {B * 1.6, y + 0.01, -L - len * 1.2}, {-B * 1.6, y + 0.01, -L - len * 1.2}}});
}

/** people on a deck: seated blocks with heads, in rows (river-traffic.ts:67) */
inline void passengers(MeshBuilder& out, double y, double z0, double z1, double halfW, Rnd& r, double fill, double pitch = 1.1) {
  for (double z = z0; z < z1; z += pitch) {
    for (double x = -halfW; x <= halfW + 0.01; x += 0.62) {
      if (std::fabs(x) < 0.5 || r() > fill) continue;
      const Rgb c = SHIRTS[(size_t)std::floor(r() * (double)SHIRTS.size())];
      box(out, x, y + 0.35, z, 0.19, 0.3, 0.14, c, F);
      box(out, x, y + 0.82, z, 0.11, 0.12, 0.11, {0.85, 0.66, 0.52}, F);
    }
  }
}

struct LB { double L, B; };
using KindBuild = std::function<LB(MeshBuilder&, double seed)>;
/** a kind of boat in a region's fleet: how to build it (local +z forward, waterline y = 0), its pace, its lane (river-traffic.ts:~93) */
struct BoatKind { std::string name; KindBuild build; double speed = 0, lane = 0; double hideEnds = 0; };

inline LB launchBoat(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const double L = 3.8, B = 1.25;
  box(out, 0, 0.3, -0.3, B, 0.4, L - 0.3, WHITE, F);
  box(out, 0, 0.3, -0.3, B + 0.02, 0.06, L - 0.3, {0.1, 0.25, 0.55}, F);
  bow(out, L - 0.6, B, 0.3, 0.38, WHITE, 0.35);
  wedge(out, 0, 0.95, 0.6, B - 0.2, 0.25, 0.7, 0.35, GLASS, F);
  passengers(out, 0.45, -L + 1, -0.2, B - 0.5, r, 0.7);
  return {L, B};
}
inline const BoatKind LAUNCH = {"launch", launchBoat, 6.5, 14, 0};

// ============================================================ paris/boats.ts
inline LB bateauMoucheBoat(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const double L = 19 + r() * 5;
  const double B = 3.9;
  const Rgb band = r() > 0.5 ? Rgb{0.1, 0.2, 0.42} : Rgb{0.55, 0.12, 0.12};
  box(out, 0, 0.1, -0.9, B, 0.55, L - 0.9, band, F);
  box(out, 0, 0.95, -0.9, B, 0.3, L - 0.9, WHITE, F);
  bow(out, L - 1.8, B, 0.55, 0.7, WHITE);
  const double s0 = -L + 1.5, s1 = L - 3.5;
  box(out, 0, 2.3, (s0 + s1) / 2, B - 0.15, 1.05, (s1 - s0) / 2, GLASS, F);
  for (double z = s0; z <= s1; z += 2.4) for (double s : {-1.0, 1.0}) box(out, s * (B - 0.12), 2.3, z, 0.06, 1.05, 0.08, WHITE, F);
  wedge(out, 0, 2.3, s1 + 1.2, B - 0.4, 1.05, 1.2, 0.9, GLASS, F);
  box(out, 0, 3.4, (s0 + s1) / 2, B, 0.07, (s1 - s0) / 2 + 0.2, WHITE, F);
  for (double s : {-1.0, 1.0}) box(out, s * (B - 0.05), 3.9, (s0 + s1) / 2, 0.04, 0.03, (s1 - s0) / 2, WHITE, F);
  for (double z = s0 + 1; z < s1 - 4; z += 1.6) for (double s : {-1.0, 1.0}) box(out, s * (B / 2), 3.62, z, B / 2 - 0.5, 0.15, 0.25, {0.45, 0.3, 0.2}, F);
  passengers(out, 3.45, s0 + 1.35, s1 - 4, B - 0.9, r, 0.4, 1.6);
  box(out, 0, 4.1, s1 - 2, 1.4, 0.6, 1.2, WHITE, F);
  box(out, 0, 4.25, s1 - 0.78, 1.2, 0.3, 0.03, DARK, F);
  prism(out, 0, s1 - 2, 4.7, 5.9, 0.04, 5, WHITE, F);
  box(out, 0.28, 5.7, s1 - 2, 0.24, 0.16, 0.01, {0.1, 0.25, 0.6}, F);
  box(out, 0.76, 5.7, s1 - 2, 0.24, 0.16, 0.01, {0.95, 0.95, 0.95}, F);
  return {L, B};
}
inline LB batobusBoat(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const double L = 11.5, B = 2.9;
  box(out, 0, 0.15, -0.6, B, 0.6, L - 0.6, {0.13, 0.36, 0.3}, F);
  box(out, 0, 0.9, -0.6, B, 0.15, L - 0.6, WHITE, F);
  bow(out, L - 1.2, B, 0.45, 0.6, WHITE, 0.6);
  box(out, 0, 1.85, -0.5, B - 0.1, 0.8, L - 2.4, {0.28, 0.42, 0.46}, F);
  wedge(out, 0, 2.95, -0.5, B - 0.1, 0.3, L - 2.4, 1.2, {0.42, 0.58, 0.62}, F);
  passengers(out, 1.05, -L + 3, L - 3.5, B - 0.8, r, 0.45);
  return {L, B};
}
inline LB bargeBoat(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const double L = 19, B = 2.6;
  const Rgb trim = r() > 0.5 ? Rgb{0.7, 0.14, 0.12} : Rgb{0.14, 0.32, 0.6};
  box(out, 0, 0.1, -0.6, B, 0.65, L - 0.6, DARK, F);
  box(out, 0, 0.77, -0.6, B + 0.03, 0.05, L - 0.6, trim, F);
  bow(out, L - 1.2, B, 0.35, 0.55, DARK, 0.6);
  for (double s : {-1.0, 1.0}) box(out, s * (B - 0.2), 1.0, 0, 0.12, 0.2, L - 7, DARK, F);
  for (double z = -L + 8; z < L - 3; z += 6) wedge(out, 0, 1.2, z, B - 0.4, 0.45, 2.8, 1.1, {0.72, 0.6, 0.42}, F);
  box(out, 0, 1.5, -L + 3.2, B - 0.2, 0.75, 1.8, {0.9, 0.88, 0.82}, F);
  box(out, 0, 2.9, -L + 3.8, 1.2, 0.65, 0.9, {0.9, 0.88, 0.82}, F);
  box(out, 0, 3.05, -L + 4.72, 1.0, 0.3, 0.03, DARK, F);
  box(out, 0, 3.6, -L + 3.8, 1.3, 0.05, 1.0, trim, F);
  { const Rgb c = SHIRTS[(size_t)std::floor(r() * (double)SHIRTS.size())]; wedge(out, 0, 1.25, -L + 0.9, 0.85, 0.35, 1.9, 0.25, c, F); }
  return {L, B};
}
/** a library boat under way (paris/boats.ts:73): MOORED builds whole lengths; a fleet kind returns halves */
inline BoatKind underWay(const std::string& name, const std::string& kind, double L, double B, double speed, double lane, double hideEnds = 0) {
  BoatKind k; k.name = name; k.speed = speed; k.lane = lane; k.hideEnds = hideEnds;
  k.build = [kind, L, B](MeshBuilder& out, double seed) { boatkit::MOORED().at(kind)(out, L, B, seed); return LB{L / 2, B / 2}; };
  return k;
}
inline void append(MeshBuilder& out, const MeshBuilder& part, double dz) {
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t k = 0; k < part.positions.size(); k += 3) { out.positions.push_back(part.positions[k]); out.positions.push_back(part.positions[k + 1]); out.positions.push_back(part.positions[k + 2] + dz); }
  for (double v : part.normals) out.normals.push_back(v);
  for (double v : part.uvs) out.uvs.push_back(v);
  for (double v : part.colors) out.colors.push_back(v);
  for (uint32_t idx : part.indices) out.indices.push_back(base + idx);
}
/** A PUSH CONVOY: a pusher behind one or two loaded barges, rigid as one boat (paris/boats.ts:92) */
inline LB convoyBoat(MeshBuilder& out, double seed) {
  Rnd rr(seed);  // (TS: rnd(seed)() — river-traffic's rnd)
  const int n = rr() > 0.5 ? 2 : 1;
  const double bl = 38, B = 9.5;
  const double L = n * bl + 15;
  for (int i = 0; i < n; i++) { MeshBuilder part; boatkit::workBarge(part, bl, B, seed + i); append(out, part, L / 2 - bl / 2 - i * bl); }
  { MeshBuilder part; boatkit::pusher(part, 15, B, seed); append(out, part, -L / 2 + 7.5); }
  return {L / 2, B / 2};
}

inline std::vector<BoatKind> parisFleet() {
  const BoatKind MOUCHE = {"bateauMouche", bateauMoucheBoat, 3.6, 20, 0};
  const BoatKind BATOBUS = {"batobus", batobusBoat, 4.2, 20, 0};
  const BoatKind BARGE = {"barge", bargeBoat, 2.8, 20, 0};
  const BoatKind PENICHE = underWay("peniche", "workBarge", 38.5, 5.05, 3.0, 22);
  const BoatKind DUTCH = underWay("dutch", "dutch", 22, 4.4, 3.4, 22);
  const BoatKind CRUISER = underWay("cruiser", "cruiser", 11, 3.4, 5, 18);
  const BoatKind RIVER_CRUISE = underWay("riverCruise", "hotel", 110, 11.4, 3.0, 24, 220);
  const BoatKind CONVOY = {"convoy", convoyBoat, 2.4, 24, 200};
  const BoatKind CONTAINERS = {"containerBarge", [](MeshBuilder& out, double seed) { ships::containerShip(out, 110, 11.4, seed); return LB{55, 5.7}; }, 2.6, 24, 220};
  const BoatKind L = LAUNCH;
  return {MOUCHE, MOUCHE, BATOBUS, BARGE, MOUCHE, L, RIVER_CRUISE, PENICHE, BATOBUS, MOUCHE, DUTCH, CONVOY,
          MOUCHE, CRUISER, BARGE, RIVER_CRUISE, L, PENICHE, CONTAINERS, MOUCHE, BATOBUS, CRUISER};
}

// ============================================================ sf/boats.ts
namespace sfb {
inline const Rgb NAVY = {0.12, 0.2, 0.42}, SAIL = {0.95, 0.95, 0.92}, SPAR = {0.75, 0.76, 0.78};

inline LB ferry(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const double L = 20, B = 5;
  for (double s : {-1.0, 1.0}) {
    box(out, s * (B - 1.1), 0.6, -0.5, 1.1, 1.1, L - 1.5, WHITE, F);
    bow(out, L - 2, 1.1, 0.6, 1.0, WHITE, 0.7);
  }
  box(out, 0, 2.6, -1, B, 1.1, L - 4, WHITE, F);
  box(out, 0, 2.5, -1, B + 0.03, 0.55, L - 4.2, GLASS, F);
  box(out, 0, 1.75, -1, B + 0.04, 0.22, L - 3.8, NAVY, F);
  box(out, 0, 4.5, -3, B - 0.6, 0.8, L - 9, WHITE, F);
  box(out, 0, 4.45, -3, B - 0.57, 0.45, L - 9.2, GLASS, F);
  wedge(out, 0, 5.8, L - 13, B - 2, 0.6, 1.6, 0.8, GLASS, F);
  box(out, 0, 5.8, L - 15.5, B - 2, 0.6, 1.2, WHITE, F);
  passengers(out, 5.3, -L + 4, -6, B - 1.4, r, 0.35, 1.4);
  return {L, B};
}
inline LB alcatrazBoat(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const double L = 15, B = 4.2;
  box(out, 0, 0.8, -0.8, B, 1.3, L - 2.2, WHITE, F);
  box(out, 0, 1.4, -0.8, B + 0.03, 0.25, L - 2.2, {0.16, 0.4, 0.7}, F);
  bow(out, L - 3, B, 0.8, 1.25, WHITE, 1.0);
  box(out, 0, 3.0, -1.5, B - 0.3, 0.9, L - 5, WHITE, F);
  box(out, 0, 3.0, -1.5, B - 0.27, 0.45, L - 5.2, GLASS, F);
  wedge(out, 0, 4.4, L - 8, B - 1.6, 0.5, 1.4, 0.6, GLASS, F);
  passengers(out, 3.9, -L + 3, L - 9, B - 0.8, r, 0.6);
  return {L, B};
}
inline LB sailboat(MeshBuilder& out, double seed) {
  const double L = 8 + Rnd(seed)() * 6;
  sfmoored::sailboat(out, L, L * 0.32, seed, true);
  return {L / 2, L * 0.16};
}
using SmallB = std::function<double(MeshBuilder&, double, double, double)>;
inline KindBuild small(SmallB b, double L0, double L1, double B) {
  return [b, L0, L1, B](MeshBuilder& out, double seed) { const double l = L0 + Rnd(seed + 3)() * (L1 - L0); b(out, l, B, seed); return LB{l / 2, B / 2}; };
}
inline LB cruiseBoat(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const double L = 22, B = 5.5;
  box(out, 0, 0.9, -1, B, 1.5, L - 3, WHITE, F);
  box(out, 0, 0.5, -1, B + 0.03, 0.55, L - 3, NAVY, F);
  bow(out, L - 4, B, 0.9, 1.45, WHITE, 1.3);
  box(out, 0, 3.4, -2, B - 0.3, 1.1, L - 7, WHITE, F);
  box(out, 0, 3.3, -2, B - 0.27, 0.55, L - 7.2, GLASS, F);
  box(out, 0, 2.55, -2, B - 0.26, 0.12, L - 7.1, {0.85, 0.66, 0.2}, F);
  wedge(out, 0, 5.2, L - 11, B - 2.2, 0.5, 1.5, 0.6, GLASS, F);
  passengers(out, 4.6, -L + 5, L - 13, B - 0.8, r, 0.75);
  return {L, B};
}
inline LB containerShipSmall(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const double L = 120, B = 16;
  box(out, 0, 1.5, 0, B, 3.5, L - 10, {0.12, 0.13, 0.15}, F);
  box(out, 0, -0.6, 0, B + 0.02, 1.0, L - 10, {0.55, 0.12, 0.1}, F);
  bow(out, L - 10, B, 1.5, 3.4, {0.12, 0.13, 0.15}, 3.4);
  const std::vector<Rgb> COLS = {{0.7, 0.2, 0.15}, {0.15, 0.35, 0.6}, {0.85, 0.6, 0.15}, {0.2, 0.45, 0.3}, {0.6, 0.6, 0.62}, {0.45, 0.2, 0.4}};
  for (double z = -L + 24; z < L - 18; z += 13) {
    const double tiers = 2 + std::floor(r() * 4);
    for (double x = -B + 3; x <= B - 3; x += 5.6) {
      for (int t = 0; t < tiers; t++) { const Rgb c = COLS[(size_t)std::floor(r() * (double)COLS.size())]; box(out, x, 5.6 + t * 2.6, z, 2.7, 1.25, 6.1, c, F); }
    }
  }
  box(out, 0, 12, -L + 14, B - 3, 9, 5, WHITE, F);
  box(out, 0, 20.5, -L + 14, B, 0.6, 5.5, WHITE, F);
  box(out, 0, 19.5, -L + 18.6, B - 4, 0.6, 0.1, GLASS, F);
  box(out, 0, 16, -L + 6, 2.5, 7, 2.5, {0.7, 0.2, 0.15}, F);
  return {L, B};
}
inline LB tug(MeshBuilder& out, double) {
  const double L = 9, B = 3.6;
  box(out, 0, 0.9, -0.5, B, 1.4, L - 1.5, {0.62, 0.12, 0.1}, F);
  box(out, 0, 0.1, -0.5, B + 0.02, 0.6, L - 1.5, DARK, F);
  bow(out, L - 2, B, 0.9, 1.35, {0.62, 0.12, 0.1}, 0.8);
  box(out, 0, 1.2, L - 0.6, B * 0.7, 0.9, 0.5, DARK, F);
  box(out, 0, 3.6, 1, 2.2, 1.3, 2.6, WHITE, F);
  box(out, 0, 5.7, 1.6, 2.0, 0.8, 1.6, WHITE, F);
  box(out, 0, 5.75, 3.25, 1.8, 0.45, 0.05, GLASS, F);
  box(out, 0, 6.8, -0.6, 0.35, 1.3, 0.35, DARK, F);
  return {L, B};
}
inline LB kayak(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const double L = 2.2, B = 0.35;
  const std::vector<Rgb> cs = {{0.9, 0.5, 0.1}, {0.85, 0.15, 0.15}, {0.95, 0.85, 0.2}, {0.2, 0.6, 0.35}};
  const Rgb c = cs[(size_t)std::floor(r() * 4)];
  box(out, 0, 0.12, 0, B, 0.12, L - 0.4, c, F);
  bow(out, L - 0.5, B, 0.12, 0.11, c, 0.15);
  const std::vector<Rgb> ts = {{0.2, 0.3, 0.6}, {0.8, 0.2, 0.2}, {0.15, 0.15, 0.18}};
  box(out, 0, 0.5, -0.2, 0.18, 0.28, 0.14, ts[(size_t)std::floor(r() * 3)], F);
  box(out, 0, 0.88, -0.2, 0.1, 0.1, 0.1, {0.85, 0.66, 0.52}, F);
  box(out, 0, 0.62, -0.1, 1.1, 0.03, 0.06, DARK, F);
  return {L, B};
}
inline LB modelYacht(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const double L = 0.6, B = 0.13;
  Rgb hull;
  { const bool a = r() < 0.5; if (a) hull = WHITE; else { const bool b = r() < 0.5; hull = b ? NAVY : Rgb{0.6, 0.12, 0.12}; } }
  box(out, 0, 0.05, 0, B, 0.06, L - 0.12, hull, F);
  bow(out, L - 0.15, B, 0.05, 0.05, hull, 0.05);
  prism(out, 0, 0.05, 0.1, 1.7, 0.012, 4, SPAR, F, 0.01, true);
  auto tri = [&](const V3& a, const V3& b, const V3& c) {
    out.quad({{a, b, c, c}}, {1, 0, 0}, boatkit::UVQ_, SAIL, F);
    out.quad({{c, b, a, a}}, {-1, 0, 0}, boatkit::UVQ_, SAIL, F);
  };
  tri({0, 0.2, 0.04}, {0.08, 0.2, -0.45}, {0, 1.6, 0.04});
  tri({0, 0.15, 0.08}, {0, 1.3, 0.07}, {0.05, 0.16, L - 0.08});
  return {L, B};
}
inline LB swimmer(MeshBuilder& out, double seed) {
  Rnd r(seed);
  const std::vector<Rgb> cs = {{0.95, 0.5, 0.1}, {0.95, 0.9, 0.2}, {0.9, 0.2, 0.2}, {0.95, 0.95, 0.95}};
  const Rgb cap = cs[(size_t)std::floor(r() * 4)];
  box(out, 0, 0.02, -0.3, 0.2, 0.06, 0.55, {0.12, 0.13, 0.15}, F);
  box(out, 0, 0.1, 0.32, 0.11, 0.1, 0.12, cap, F);
  box(out, 0.22, 0.25, 0.15, 0.05, 0.25, 0.05, {0.82, 0.62, 0.5}, F);
  return {0.6, 0.25};
}
/** the ocean ships, built full size and handed back at half size (sf/boats.ts:~170 big) */
inline BoatKind big(const std::string& name, double L, double B, std::function<void(MeshBuilder&, double)> b, double speed = 6, double lane = 140) {
  BoatKind k; k.name = name; k.speed = speed; k.lane = lane; k.hideEnds = 450;
  k.build = [L, B, b](MeshBuilder& out, double seed) { b(out, seed); return LB{L / 2, B / 2}; };
  return k;
}
}  // namespace sfb

struct BayRoute { std::string name; std::vector<std::array<double, 2>> points; std::vector<BoatKind> fleet; };

/** The routes, [lat, lon] (sf/boats.ts:~180 SF_ROUTES) */
inline std::vector<BayRoute> sfRoutes() {
  using namespace sfb;
  const BoatKind FERRY = {"ferry", ferry, 11, 45, 0}, ALCATRAZ = {"alcatraz", alcatrazBoat, 6, 30, 0}, SAILBOAT = {"sailboat", sailboat, 3.2, 60, 0}, CRUISE = {"cruise", cruiseBoat, 7, 40, 0};
  const BoatKind SHIP = {"container ship", containerShipSmall, 6, 120, 450};
  const ships::Sz& ULCV_ = ships::SZ_ULCV; const ships::Sz& PAN = ships::SZ_PANAMAX; const ships::Sz& FEE = ships::SZ_FEEDER; const ships::Sz& MEGA = ships::SZ_CRUISE_MEGA; const ships::Sz& MID = ships::SZ_CRUISE_MID;
  const BoatKind ULCV = big("ULCV", ULCV_.L, ULCV_.B, [=](MeshBuilder& o, double s) { ships::containerShip(o, ULCV_.L, ULCV_.B, s); });
  const BoatKind PANAMAX = big("panamax", PAN.L, PAN.B, [=](MeshBuilder& o, double s) { ships::containerShip(o, PAN.L, PAN.B, s); });
  const BoatKind FEEDER = big("feeder", FEE.L, FEE.B, [=](MeshBuilder& o, double s) { ships::containerShip(o, FEE.L, FEE.B, s); });
  const BoatKind CRUISE_MEGA = big("cruise ship", MEGA.L, MEGA.B, [=](MeshBuilder& o, double s) { ships::cruiseShip(o, MEGA.L, MEGA.B, s); }, 7);
  const BoatKind CRUISE_MID = big("cruise ship", MID.L, MID.B, [=](MeshBuilder& o, double s) { ships::cruiseShip(o, MID.L, MID.B, s); }, 7);
  const BoatKind QM2 = big("Queen Mary 2", bigships::BIG_QM2.L, bigships::BIG_QM2.B, [](MeshBuilder& o, double) { bigships::queenMary2(o); }, 7);
  const BoatKind DDG = big("destroyer", bigships::BIG_DESTROYER.L, bigships::BIG_DESTROYER.B, [](MeshBuilder& o, double) { bigships::destroyer(o); }, 5, 90);
  const BoatKind CVN = big("carrier", bigships::BIG_CARRIER.L, 77, [](MeshBuilder& o, double) { bigships::carrier(o); }, 4, 110);
  const BoatKind LHD = big("amphibious assault ship", bigships::BIG_AMPHIB.L, bigships::BIG_AMPHIB.B, [](MeshBuilder& o, double) { bigships::amphib(o); }, 4.5, 90);
  const BoatKind TUG = {"tug", tug, 5, 30, 0}, KAYAK = {"kayak", kayak, 1.4, 5, 0}, MODEL_YACHT = {"model yacht", modelYacht, 0.7, 4, 0}, SWIMMER = {"swimmer", swimmer, 0.8, 3, 0};
  const BoatKind SPEEDBOAT = {"speedboat", small(sfmoored::speedboat, 5, 8.5, 2.3), 9, 10, 0};
  const BoatKind YACHT = {"motor yacht", small(sfmoored::motorYacht, 10, 18, 4.2), 5, 14, 0};
  const BoatKind WATER_TAXI = {"water taxi", small(sfmoored::smallFerry, 14, 20, 5.5), 8, 24, 0};
  return {
    {"Sausalito ferry", {{37.7952, -122.3897}, {37.8010, -122.3920}, {37.8120, -122.4030}, {37.8150, -122.4150}, {37.8185, -122.4400}, {37.8280, -122.4580}, {37.8400, -122.4690}, {37.8500, -122.4735}, {37.8560, -122.4772}}, {FERRY, FERRY}},
    {"Larkspur ferry (east of Angel Island)", {{37.7958, -122.3893}, {37.8060, -122.3880}, {37.8200, -122.3960}, {37.8420, -122.4130}, {37.8560, -122.4110}}, {FERRY, FERRY}},
    {"Oakland and Alameda ferry", {{37.7945, -122.3893}, {37.7930, -122.3800}, {37.7960, -122.3600}, {37.7990, -122.3400}, {37.7985, -122.3300}}, {FERRY, FERRY}},
    {"Alcatraz boat", {{37.8095, -122.4040}, {37.8140, -122.4080}, {37.8200, -122.4150}, {37.8255, -122.4205}}, {ALCATRAZ, ALCATRAZ}},
    {"Cityfront sailing", {{37.8110, -122.4700}, {37.8120, -122.4550}, {37.8150, -122.4380}, {37.8190, -122.4250}, {37.8240, -122.4350}, {37.8230, -122.4550}, {37.8170, -122.4680}},
      {SAILBOAT, SAILBOAT, SAILBOAT, SPEEDBOAT, SAILBOAT, SAILBOAT, YACHT, SAILBOAT, SAILBOAT, SAILBOAT, SPEEDBOAT}},
    {"Off Ocean Beach", {{37.7560, -122.5195}, {37.7640, -122.5215}, {37.7720, -122.5222}, {37.7765, -122.5200}, {37.7700, -122.5180}, {37.7610, -122.5172}}, {SAILBOAT, SAILBOAT, SAILBOAT, SAILBOAT, SAILBOAT}},
    {"Richardson Bay sailing", {{37.8530, -122.4700}, {37.8600, -122.4640}, {37.8610, -122.4620}, {37.8580, -122.4560}, {37.8540, -122.4600}}, {SAILBOAT, SAILBOAT, SPEEDBOAT, SAILBOAT, YACHT, SAILBOAT}},
    {"Bay cruise: Pier 39, under the Golden Gate, round Alcatraz", {{37.8110, -122.4100}, {37.8135, -122.4300}, {37.8120, -122.4600}, {37.8125, -122.4760}, {37.8140, -122.4840}, {37.8200, -122.4780}, {37.8260, -122.4500}, {37.8300, -122.4300}, {37.8290, -122.4180}, {37.8215, -122.4140}}, {CRUISE, CRUISE}},
    {"Deep-water lane: the Golden Gate to the Oakland bar", {{37.8040, -122.5200}, {37.8080, -122.4990}, {37.8140, -122.4780}, {37.8195, -122.4500}, {37.8195, -122.4300}, {37.8150, -122.4030}, {37.8050, -122.3870}, {37.8000, -122.3700}, {37.8010, -122.3450}, {37.8050, -122.3300}},
      {ULCV, CRUISE_MEGA, PANAMAX, QM2, SHIP, FEEDER, CRUISE_MID}},
    {"Water taxis along the Cityfront", {{37.7830, -122.3822}, {37.7900, -122.3832}, {37.7990, -122.3885}, {37.8095, -122.3985}, {37.8120, -122.4150}}, {WATER_TAXI, YACHT, WATER_TAXI, SPEEDBOAT}},
    {"Fleet Week: the Gate along the Cityfront to the piers", {{37.8080, -122.4990}, {37.8125, -122.4600}, {37.8120, -122.4400}, {37.8130, -122.4200}, {37.8100, -122.4050}, {37.8030, -122.3930}, {37.7950, -122.3860}}, {DDG, LHD, DDG, CVN}},
    {"Tugs along the Cityfront", {{37.7830, -122.3822}, {37.7900, -122.3832}, {37.7990, -122.3885}, {37.8095, -122.3985}, {37.8120, -122.4150}}, {TUG, TUG}},
    {"Kayaks in McCovey Cove", {{37.7770, -122.3902}, {37.7771, -122.3890}, {37.7773, -122.3879}, {37.7778, -122.3879}, {37.7773, -122.3886}}, {KAYAK, KAYAK, KAYAK, KAYAK, KAYAK}},
    {"Treasure Island ferry (OSM way/1036802523)", {{37.7968, -122.3925}, {37.8004, -122.3897}, {37.8080, -122.3820}, {37.8161, -122.3736}}, {FERRY}},
    {"Model yachts on Spreckels Lake", {{37.77125, -122.49520}, {37.77135, -122.49420}, {37.77100, -122.49360}, {37.77070, -122.49430}, {37.77090, -122.49500}}, {MODEL_YACHT, MODEL_YACHT, MODEL_YACHT, MODEL_YACHT}},
    {"Swimmers in Aquatic Park", {{37.80780, -122.42450}, {37.80860, -122.42400}, {37.80900, -122.42500}, {37.80820, -122.42550}}, {SWIMMER, SWIMMER, SWIMMER, SWIMMER}},
    {"Motorboats out of the Marina", {{37.80749, -122.44114}, {37.80775, -122.43960}, {37.80901, -122.43960}, {37.81200, -122.43900}, {37.81450, -122.43850}}, {SPEEDBOAT, YACHT, SPEEDBOAT}},
  };
}

// ============================================================ river-traffic.ts RiverTraffic (the mover)
/** where a boat is drawn this frame: not enabled when it is far, at an end it hides, or off the built tiles */
struct Pose { bool enabled = false; double x = 0, y = 0, z = 0, rx = 0, ry = 0, rz = 0; };

struct Boat {
  std::string kind; MeshBuilder body, wake;
  double s = 0, speed = 0, lane = 0, half = 0, phase = 0, x = 0, z = 0, heading = 0, hideEnds = 0; int dir = 1;
  double bodyL = 0, bodyB = 0;
};

class Traffic {
 public:
  std::vector<std::array<double, 2>> pts;
  std::vector<double> cum{0};
  std::vector<Boat> boats;
  double t = 0;
  /** `buildBodies`: also build each boat's body and wake (false: just the movers, e.g. in tests that only read positions — the half-lengths still need the builds, so they run, then the meshes drop) */
  Traffic(const std::vector<double>& points, const std::vector<BoatKind>& fleet, bool keepMeshes = true, int forceN = 0) {
    for (size_t i = 0; i + 1 < points.size(); i += 2) pts.push_back({points[i], points[i + 1]});
    for (size_t i = 1; i < pts.size(); i++) cum.push_back(cum[i - 1] + jsHypot({pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1]}));
    const double length = cum.back();
    const int n = forceN > 0 ? forceN : (int)jsMax(2, jsMin((double)fleet.size(), jsRound(length / 700)));  // a boat every 700 m or so, both ways
    if (fleet.empty() || pts.size() < 2) return;
    for (int i = 0; i < n; i++) {
      const BoatKind& kind = fleet[(size_t)i % fleet.size()];
      Boat b;
      const LB lb = kind.build(b.body, 7919.0 * (i + 1));
      boatkit::marineFinish(b.body);
      rivertraffic::wake(b.wake, lb.L, lb.B);
      if (!keepMeshes) { b.body = MeshBuilder(); b.wake = MeshBuilder(); }
      b.kind = kind.name; b.s = ((i + 0.5) / n) * length; b.dir = i % 2 ? 1 : -1; b.speed = kind.speed; b.lane = kind.lane; b.half = lb.L; b.phase = i * 1.7; b.hideEnds = kind.hideEnds;
      b.bodyL = lb.L; b.bodyB = lb.B;
      boats.push_back(std::move(b));
    }
  }
  double length() const { return cum.back(); }

  struct At { double x, z, dx, dz; };
  At at(double s) const {
    size_t lo = 0, hi = cum.size() - 1;
    while (hi - lo > 1) { const size_t m = (lo + hi) >> 1; if (cum[m] <= s) lo = m; else hi = m; }
    const auto &a = pts[lo], &b = pts[hi];
    const double t_ = cum[hi] > cum[lo] ? jsMax(0, jsMin(1, (s - cum[lo]) / (cum[hi] - cum[lo]))) : 0;
    const auto& p = pts[lo >= 3 ? lo - 3 : 0];
    const auto& q = pts[std::min(pts.size() - 1, hi + 3)];
    const double l = jsOr1(jsHypot({q[0] - p[0], q[1] - p[1]}));
    return {a[0] + (b[0] - a[0]) * t_, a[1] + (b[1] - a[1]) * t_, (q[0] - p[0]) / l, (q[1] - p[1]) / l};
  }

  /** river-traffic.ts:update: steps every boat, fills `poses` (one per boat); `waterAt` is the water level at (x, z) or nullopt off the built tiles */
  void update(double dt, double riderX, double riderZ, const std::function<std::optional<double>(double, double)>& waterAt, std::vector<Pose>& poses, double range = 1600) {
    t += dt;
    poses.resize(boats.size());
    if (boats.empty()) return;
    const double L = length();
    for (size_t i = 0; i < boats.size(); i++) {
      Boat& b = boats[i];
      b.s += b.dir * b.speed * dt;
      // at the end of the line it goes about, crossing to the other side of the channel as it turns
      if (b.s > L - b.half - 30 || b.s < b.half + 30) { b.dir = (b.s > L / 2 ? -1 : 1); b.s = jsMax(b.half + 30, jsMin(L - b.half - 30, b.s)); }
      const At p = at(b.s);
      const double fx = p.dx * b.dir, fz = p.dz * b.dir;
      const double x = p.x + fz * b.lane, z = p.z - fx * b.lane;  // keep right: the right of the way it is going is (fz, -fx)
      b.x = x; b.z = z; b.heading = jsAtan2(fx, fz);
      const bool far = jsHypot({x - riderX, z - riderZ}) > range || b.s < b.hideEnds || b.s > L - b.hideEnds;
      std::optional<double> level;
      if (!far) level = waterAt(x, z);
      Pose& po = poses[i];
      if (!level) { po.enabled = false; continue; }
      po.enabled = true;
      po.x = x; po.y = *level + jsSin(t * 0.9 + b.phase) * 0.04; po.z = z;
      po.rx = jsSin(t * 0.6 + b.phase) * 0.006; po.ry = jsAtan2(fx, fz); po.rz = jsSin(t * 0.7 + b.phase) * 0.012;
    }
  }
};

}  // namespace rivertraffic
}  // namespace geo
