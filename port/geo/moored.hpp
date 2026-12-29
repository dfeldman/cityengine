// moored.hpp — the moored-boat kit: src/render/moored.ts (hull, deck clutter, shore hut, gangway, marineFinish), src/render/paris/moored.ts (the Seine's kinds),
// src/render/paris/named-boats.ts (the famous boats by OSM name) and src/render/sf/moored.ts (the Bay's small craft and the Sausalito houseboat).
// Line-by-line port, TS names kept, tagged `// file.ts:N`. Doubles throughout; every r() call keeps its TS order (C++ does not fix the order of argument
// evaluation, so a call that draws r() in several arguments has them hoisted into locals, left to right).
// Namespaces: geo::boatkit (moored.ts, paris/moored.ts, named-boats.ts), geo::sfmoored (sf/moored.ts). Their DARK/GLASS/LIGHT hide geo's models.hpp ones.
#pragma once
#include "tune.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "jsnum.hpp"
#include "landmarks/models.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"

namespace geo {
namespace boatkit {

using Rgb = geo::Rgb;
TUNE(double, F, 0);  // moored.ts:21 FIXED
inline const Rgb DARK = {0.1, 0.11, 0.13}, GLASS = {0.15, 0.22, 0.28}, WHITE = {0.93, 0.93, 0.9}, WOOD = {0.5, 0.33, 0.2}, VARNISH = {0.58, 0.36, 0.18}, STEEL = {0.42, 0.44, 0.46},
  PLANT = {0.22, 0.44, 0.2}, PLANT2 = {0.32, 0.52, 0.22}, POT = {0.62, 0.34, 0.22}, LIGHT = {1, 0.85, 0.55};  // moored.ts:23-31

/** péniche hulls (moored.ts:34) */
inline const std::vector<Rgb> HULLS = {DARK, DARK, {0.1, 0.16, 0.28}, {0.12, 0.3, 0.55}, {0.1, 0.42, 0.45}, {0.15, 0.38, 0.2}, {0.6, 0.12, 0.1}, {0.4, 0.09, 0.08}, {0.12, 0.3, 0.38}, {0.55, 0.4, 0.12}, {0.3, 0.15, 0.35}};
/** the sheer strake along the top of the hull (moored.ts:36) */
inline const std::vector<Rgb> BANDS = {{0.9, 0.9, 0.86}, {0.72, 0.13, 0.11}, {0.2, 0.55, 0.3}, {0.95, 0.75, 0.15}, {0.2, 0.42, 0.75}, {0.95, 0.5, 0.15}, {0.25, 0.65, 0.7}};
/** deckhouses (moored.ts:38) */
inline const std::vector<Rgb> CABINS = {{0.9, 0.87, 0.8}, {0.95, 0.94, 0.9}, VARNISH, WOOD, {0.95, 0.78, 0.3}, {0.5, 0.72, 0.82}, {0.85, 0.55, 0.55}, {0.5, 0.68, 0.48}, {0.9, 0.55, 0.25},
  {0.2, 0.45, 0.55}, {0.62, 0.15, 0.13}, {0.2, 0.32, 0.48}, {0.88, 0.82, 0.55}, {0.6, 0.45, 0.7}};
inline const std::vector<Rgb> PARASOLS = {{0.85, 0.2, 0.17}, {0.92, 0.9, 0.84}, {0.2, 0.4, 0.7}, {0.3, 0.55, 0.3}, {0.95, 0.7, 0.2}};  // moored.ts:39

/** moored.ts:41 rnd: seeded; `seed ^ 0x5bd1e995` is ToInt32 then xor */
struct Rnd {
  uint32_t s;
  explicit Rnd(double seed) : s((uint32_t)(toInt32(seed) ^ (int32_t)0x5bd1e995)) {}
  double operator()() {
    s = (uint32_t)imul((double)(s ^ (s >> 15)), (double)0x2c1b3c6d) + 0x9e3779b9u;
    return (double)(s % 10000u) / 10000.0;
  }
};
inline Rnd rnd(double seed) { return Rnd(seed); }
inline Rgb pick(Rnd& r, const std::vector<Rgb>& a) { const double x = r(); return a[(size_t)std::floor(x * (double)a.size()) % a.size()]; }  // moored.ts:45
inline Rgb pick(Rnd& r, std::initializer_list<Rgb> a) { const double x = r(); const Rgb* p = a.begin(); return p[(size_t)std::floor(x * (double)a.size()) % a.size()]; }

/** moored.ts:56 HullShape (sheer fields default 0: `s.sheer ?? 0`) */
struct HullShape { double bow, bowN, bowTip, stern, sternN, sternTip, sheer = 0, sternSheer = 0; };
inline const HullShape PENICHE_HULL = {3.2, 2.6, 0.5, 2.2, 2.2, 0.55, 0.25, 0.1};
inline const HullShape DUTCH_HULL = {4, 1.7, 0.12, 3, 1.8, 0.3, 0.55, 0.25};
inline const HullShape TJALK_HULL = {3.5, 1.5, 0.15, 3, 1.5, 0.15, 0.7, 0.45};
inline const HullShape YACHT_HULL = {4, 1.25, 0.04, 0.6, 3, 0.85, 0.3, 0};
inline const HullShape SHIP_HULL = {9, 1.4, 0.06, 4, 2.4, 0.55, 0.4, 0};
inline const HullShape BARGE_HULL = {2.4, 3, 0.62, 1.6, 2.5, 0.65, 0.1, 0};
inline const HullShape BOX_HULL = {0.3, 4, 0.9, 0.3, 4, 0.9, 0, 0};

constexpr int TAPER_STEPS = 6;
struct Station { double z, w, rise; };

/** the hull's half-width at z, and how far its deck rises there (moored.ts:73) */
inline void stationAt(double z, double L, double B, const HullShape& s, double& w, double& rise) {
  const double h = L / 2;
  const double bowLen = jsMin(s.bow, L * 0.4);
  const double sternLen = jsMin(s.stern, L * 0.3);
  if (z > h - bowLen) {
    const double t = jsMin(1, (z - (h - bowLen)) / bowLen);
    w = (B / 2) * jsMax(s.bowTip, std::pow(jsMax(0, 1 - std::pow(t, s.bowN)), 1 / s.bowN)); rise = s.sheer * t * t; return;
  }
  if (z < -h + sternLen) {
    const double t = jsMin(1, (-h + sternLen - z) / sternLen);
    w = (B / 2) * jsMax(s.sternTip, std::pow(jsMax(0, 1 - std::pow(t, s.sternN)), 1 / s.sternN)); rise = s.sternSheer * t * t; return;
  }
  w = B / 2; rise = 0;
}
inline std::vector<Station> stations(double L, double B, const HullShape& s, int steps = TAPER_STEPS) {  // moored.ts:91
  const double h = L / 2;
  const double bowLen = jsMin(s.bow, L * 0.4);
  const double sternLen = jsMin(s.stern, L * 0.3);
  std::vector<double> zs;
  for (int i = 0; i <= steps; i++) zs.push_back(-h + (sternLen * i) / steps);
  for (int i = 0; i <= steps; i++) zs.push_back(h - bowLen + (bowLen * i) / steps);
  std::vector<Station> out;
  for (double z : zs) { Station p{z, 0, 0}; stationAt(z, L, B, s, p.w, p.rise); out.push_back(p); }
  return out;
}

inline const std::array<V2, 4> UVQ_ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

/** The hull (moored.ts:107): from y0 up to y1 at the sides in `colour`, the top bandH of it in `band`, and a deck over it in `deck` (none when nullopt). */
inline void hull(MeshBuilder& out, double L, double B, double y0, double y1, const HullShape& s, const Rgb& colour, const std::optional<Rgb>& band, double bandH,
                 const std::optional<Rgb>& deck, int steps = TAPER_STEPS) {
  const std::vector<Station> st = stations(L, B, s, steps);
  auto top = [&](size_t i) { return y1 + st[i].rise; };
  auto side = [&](const std::function<double(size_t)>& ya, const std::function<double(size_t)>& yb, const Rgb& c) {
    for (size_t i = 0; i + 1 < st.size(); i++) {
      const Station &a = st[i], &b = st[i + 1];
      const double dz = b.z - a.z, dw = b.w - a.w;
      const double n = jsOr1(jsHypot({dz, dw}));
      for (double sg : {1.0, -1.0}) {
        out.quad({{{sg * a.w, ya(i), a.z}, {sg * b.w, ya(i + 1), b.z}, {sg * b.w, yb(i + 1), b.z}, {sg * a.w, yb(i), a.z}}}, {(sg * dz) / n, 0, -dw / n}, UVQ_, c, F);
      }
    }
    // the flat of the transom and the stem, where the tapers stop short of a point
    const size_t is[2] = {0, st.size() - 1}; const double nzs[2] = {-1, 1};
    for (int k = 0; k < 2; k++) {
      const size_t i = is[k]; const Station& p = st[i];
      if (p.w < 0.02) continue;
      out.quad({{{-p.w, ya(i), p.z}, {p.w, ya(i), p.z}, {p.w, yb(i), p.z}, {-p.w, yb(i), p.z}}}, {0, 0, nzs[k]}, UVQ_, c, F);
    }
  };
  if (band) {
    side([&](size_t) { return y0; }, [&](size_t i) { return top(i) - bandH; }, colour);
    side([&](size_t i) { return top(i) - bandH; }, [&](size_t i) { return top(i); }, *band);
  } else side([&](size_t) { return y0; }, [&](size_t i) { return top(i); }, colour);
  if (!deck) return;
  const double dy = 0.01;  // a hair under the top so the strake's edge reads
  for (size_t i = 0; i + 1 < st.size(); i++) {
    const Station &a = st[i], &b = st[i + 1];
    out.quad({{{-a.w, top(i) - dy, a.z}, {a.w, top(i) - dy, a.z}, {b.w, top(i + 1) - dy, b.z}, {-b.w, top(i + 1) - dy, b.z}}}, {0, 1, 0}, UVQ_, *deck, F);
  }
}

/** moored.ts:155 the half-width of a hull at z */
inline double halfWidthAt(double z, double L, double B, const HullShape& s) { double w, r; stationAt(z, L, B, s, w, r); return w; }

// ── the small things on deck (moored.ts:159) ──
inline void windows(MeshBuilder& out, double hx, double y, double z0, double z1, double h, double w, double pitch, const Rgb& c = DARK) {
  for (double z = z0 + pitch / 2; z < z1 - w / 2; z += pitch) for (double s : {-1.0, 1.0}) box(out, s * (hx + 0.02), y, z, 0.03, h / 2, w / 2, c, F);
}
inline void planter(MeshBuilder& out, double x, double y, double z, Rnd& r) {
  const bool big = r() > 0.6;
  const bool potc = r() > 0.5;
  box(out, x, y + 0.2, z, 0.28, 0.2, big ? 0.5 : 0.28, potc ? POT : Rgb{0.3, 0.3, 0.3}, F);
  const double ph = 0.3 + r() * (big ? 1.1 : 0.6);
  const bool pc = r() > 0.5;
  prism(out, x, z, y + 0.38, y + 0.38 + ph, big ? 0.5 : 0.36, 6, pc ? PLANT : PLANT2, F, 0.2);
}
inline void parasol(MeshBuilder& out, double x, double y, double z, Rnd& r) {
  prism(out, x, z, y, y + 2.2, 0.035, 5, DARK, F);
  const Rgb c = pick(r, PARASOLS);
  prism(out, x, z, y + 1.85, y + 2.35, 1.4, 8, c, F, 0.05);
  box(out, x, y + 0.36, z, 0.4, 0.03, 0.4, WHITE, F);
  prism(out, x, z, y, y + 0.36, 0.04, 4, DARK, F);
}
inline void railing(MeshBuilder& out, double x, double y, double z0, double z1, const Rgb& c = WHITE, double h = 0.95) {
  box(out, x, y + h, (z0 + z1) / 2, 0.025, 0.025, (z1 - z0) / 2, c, F);
  box(out, x, y + h * 0.5, (z0 + z1) / 2, 0.012, 0.012, (z1 - z0) / 2, c, F);
  for (double z = z0; z <= z1 + 0.01; z += 1.5) box(out, x, y + h / 2, z, 0.02, h / 2, 0.02, c, F);
}
inline void lifebuoy(MeshBuilder& out, double x, double y, double z, double s) {
  box(out, x + s * 0.03, y, z, 0.03, 0.28, 0.28, {0.95, 0.45, 0.1}, F);
  box(out, x + s * 0.05, y, z, 0.03, 0.14, 0.14, DARK, F);
}
inline void bicycle(MeshBuilder& out, double x, double y, double z, const Rgb& c) {
  for (double dz : {-0.5, 0.5}) box(out, x, y + 0.35, z + dz, 0.02, 0.33, 0.33, DARK, F);
  strut(out, {x, y + 0.35, z - 0.5}, {x, y + 0.75, z + 0.35}, 0.04, 0.04, c);
  strut(out, {x, y + 0.75, z - 0.25}, {x, y + 0.75, z + 0.35}, 0.04, 0.04, c);
}
inline void flag(MeshBuilder& out, double x, double y, double z, double h, const std::vector<Rgb>& cols) {
  prism(out, x, z, y, y + h, 0.035, 4, WHITE, F);
  const double w = 0.35;
  for (size_t i = 0; i < cols.size(); i++) box(out, x, y + h - 0.25, z - 0.1 - w / 2 - (double)i * w, 0.01, 0.2, w / 2, cols[i], F);
}
inline void stringLights(MeshBuilder& out, const V3& a, const V3& b, double n) {
  for (int i = 0; i <= n; i++) {
    const double t = i / n;
    const double sag = std::sin(t * M_PI) * 0.25;
    box(out, a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t - sag, a[2] + (b[2] - a[2]) * t, 0.06, 0.06, 0.06, LIGHT, EMIT);
  }
}
inline void wheelhouse(MeshBuilder& out, double z, double y, double hw, double hd, double h, const Rgb& c, const Rgb& roof) {
  box(out, 0, y + h / 2, z, hw, h / 2, hd, c, F);
  box(out, 0, y + h * 0.72, z, hw + 0.02, h * 0.17, hd + 0.02, GLASS, F);
  box(out, 0, y + h + 0.05, z, hw + 0.15, 0.05, hd + 0.15, roof, F);
}

// ── the shore (moored.ts:244) ──
inline const std::vector<Rgb> HUT_WALLS = {{0.95, 0.78, 0.3}, {0.5, 0.72, 0.82}, {0.62, 0.15, 0.13}, {0.5, 0.68, 0.48}, {0.9, 0.87, 0.8}, {0.95, 0.94, 0.9}, WOOD, {0.36, 0.4, 0.34}, {0.82, 0.76, 0.62}, {0.55, 0.6, 0.62}};
struct HutSize { double w[2], d[2], h[2]; };
inline const HutSize HUT = {{2.2, 3.6}, {1.8, 2.6}, {2.3, 2.8}};

/** The péniche's shore hut (moored.ts:256): local +z along the bank, +x towards the water; it stands on y = 0. */
inline void shoreHut(MeshBuilder& out, double seed) {
  Rnd r = rnd(seed * 7 + 3);
  const double w = HUT.w[0] + r() * (HUT.w[1] - HUT.w[0]);
  const double d = HUT.d[0] + r() * (HUT.d[1] - HUT.d[0]);
  const double h = HUT.h[0] + r() * (HUT.h[1] - HUT.h[0]);
  const Rgb wall = pick(r, HUT_WALLS);
  box(out, 0, h / 2, 0, d / 2, h / 2, w / 2, wall, F);
  if (r() > 0.5) box(out, 0, h + 0.06, 0, d / 2 + 0.12, 0.06, w / 2 + 0.12, {0.3, 0.3, 0.32}, F);
  else wedge(out, 0, h + 0.15, 0, d / 2 + 0.15, 0.15, w / 2 + 0.15, 0, {0.42, 0.25, 0.18}, F);
  { const bool dk = r() > 0.5; box(out, d / 2 + 0.02, 1.0, -w / 4, 0.03, 1.0, 0.45, dk ? DARK : Rgb{0.25, 0.4, 0.3}, F); }
  box(out, d / 2 + 0.02, 1.5, w / 4, 0.03, 0.35, 0.4, GLASS, F);
  box(out, d / 2 + 0.6, 0.6, w / 2 + 0.6, 0.03, 0.6, 0.03, DARK, F);
  { const Rgb c = pick(r, {Rgb{0.95, 0.8, 0.1}, Rgb{0.2, 0.3, 0.55}, Rgb{0.6, 0.15, 0.12}}); box(out, d / 2 + 0.6, 1.25, w / 2 + 0.6, 0.15, 0.12, 0.2, c, F); }
  if (r() > 0.4) {
    for (double z : {-w / 2 - 1.6, w / 2 + 1.6}) { const bool dk = r() > 0.5; box(out, d / 2 + 0.3, 0.5, z, 0.03, 0.5, 1.2, dk ? DARK : Rgb{0.3, 0.42, 0.3}, F); }
  }
  if (r() > 0.3) planter(out, d / 2 + 0.5, 0, -w / 2 - 0.6, r);
}

/** a gangway from a on deck to b on the bank (moored.ts:278) */
inline void gangway(MeshBuilder& out, const V3& a, const V3& b, const Rgb& c = STEEL) {
  const double dx = b[0] - a[0], dz = b[2] - a[2];
  const double L = jsOr1(jsHypot({dx, dz}));
  const double px = (-dz / L) * 0.45, pz = (dx / L) * 0.45;
  strut(out, a, b, 0.9, 0.06, {0.45, 0.42, 0.38});
  for (double s : {-1.0, 1.0}) strut(out, {a[0] + px * s, a[1] + 0.9, a[2] + pz * s}, {b[0] + px * s, b[1] + 0.9, b[2] + pz * s}, 0.04, 0.04, c);
}

/** The hull's plan clipped to z0…z1 and inset in from its sides, extruded y0..y1 (moored.ts:293) */
inline void planTier(MeshBuilder& out, double L, double B, const HullShape& s, double z0, double z1, double y0, double y1, double inset, const Rgb& colour, bool top = true) {
  if (z1 - z0 < 0.5) return;
  struct SW { double z, w; };
  auto wAt = [&](double z) { double w, r; stationAt(z, L, B, s, w, r); return jsMax(0.25, w - inset); };
  std::vector<SW> st;
  st.push_back({z0, wAt(z0)});
  for (const Station& p : stations(L, B, s)) if (p.z > z0 + 0.05 && p.z < z1 - 0.05) st.push_back({p.z, wAt(p.z)});
  st.push_back({z1, wAt(z1)});
  for (size_t i = 0; i + 1 < st.size(); i++) {
    const SW &a = st[i], &b = st[i + 1];
    const double dz = b.z - a.z, dw = b.w - a.w;
    const double n = jsOr1(jsHypot({dz, dw}));
    for (double sg : {1.0, -1.0}) out.quad({{{sg * a.w, y0, a.z}, {sg * b.w, y0, b.z}, {sg * b.w, y1, b.z}, {sg * a.w, y1, a.z}}}, {(sg * dz) / n, 0, -dw / n}, UVQ_, colour, F);
    if (top) out.quad({{{-a.w, y1, a.z}, {a.w, y1, a.z}, {b.w, y1, b.z}, {-b.w, y1, b.z}}}, {0, 1, 0}, UVQ_, colour, F);
  }
  const SW ends[2] = {st.front(), st.back()}; const double nzs[2] = {-1, 1};
  for (int k = 0; k < 2; k++) {
    const SW& p = ends[k];
    out.quad({{{-p.w, y0, p.z}, {p.w, y0, p.z}, {p.w, y1, p.z}, {-p.w, y1, p.z}}}, {0, 0, nzs[k]}, UVQ_, colour, F);
  }
}

TUNE(double, MARINE_ROOM, 3);  // moored.ts:~330 metres of glass per lit-or-dark room after dark
/** moored.ts marineFinish: every vertex's uv becomes (run along the boat / MARINE_ROOM, height above the waterline); the shared GLASS is tagged as the glass surface */
inline void marineFinish(MeshBuilder& out) {
  const size_t n = out.positions.size() / 3;
  out.uvs.clear();
  for (size_t i = 0; i < n; i++) { out.uvs.push_back((out.positions[i * 3] + out.positions[i * 3 + 2]) / MARINE_ROOM); out.uvs.push_back(out.positions[i * 3 + 1]); }
  const double tag = 6.0 / 64;  // SURFACES.glass
  for (size_t i = 0; i < out.colors.size(); i += 4) {
    if (out.colors[i + 3] == 0 && std::fabs(out.colors[i] - GLASS[0]) < 1e-4 && std::fabs(out.colors[i + 1] - GLASS[1]) < 1e-4 && std::fabs(out.colors[i + 2] - GLASS[2]) < 1e-4) out.colors[i + 3] = tag;
  }
}

// ============================================================ paris/moored.ts
using Builder = std::function<double(MeshBuilder&, double L, double B, double seed)>;  // paris/moored.ts:14
struct Size { double L0, L1, B; };
inline const std::map<std::string, Size> MOORED_SIZES = {  // paris/moored.ts:18
  {"peniche", {30, 38.5, 5.05}}, {"dutch", {16, 27, 4.4}}, {"cruiser", {8, 14, 3.4}}, {"venue", {32, 50, 6.5}}, {"tourBoat", {28, 45, 7}}, {"hotel", {100, 125, 11.4}},
  {"workBarge", {38, 60, 6.6}}, {"pusher", {12, 18, 6.5}}, {"pontoon", {18, 30, 6}}, {"police", {10, 14, 3.6}}, {"floatHome", {18, 30, 9}}};

TUNE(double, FREEBOARD, 1.05); TUNE(double, CABIN_H, 2.15); TUNE(double, OLD_HOLD_H, 1.25);  // paris/moored.ts:32-34
inline const std::vector<Rgb> FR_FLAG = {{0.1, 0.25, 0.6}, {0.95, 0.95, 0.95}, {0.8, 0.12, 0.15}};
inline const std::vector<Rgb> NL_FLAG = {{0.12, 0.25, 0.55}, {0.95, 0.95, 0.95}, {0.75, 0.12, 0.15}};

inline double peniche(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:46
  Rnd r = rnd(seed);
  const Rgb hc = pick(r, HULLS);
  const Rgb band = pick(r, BANDS);
  const Rgb cab = pick(r, CABINS);
  const Rgb roof = pick(r, {Rgb{0.3, 0.31, 0.33}, Rgb{0.85, 0.85, 0.82}, Rgb{0.62, 0.15, 0.13}, Rgb{0.2, 0.32, 0.5}, Rgb{0.18, 0.4, 0.25}, Rgb{0.15, 0.45, 0.5}});
  const double y = FREEBOARD;
  { const bool w = r() > 0.4; hull(out, L, B, -0.4, y, PENICHE_HULL, hc, band, 0.22, w ? WOOD : Rgb{0.35, 0.36, 0.37}); }
  const double h = L / 2;
  const double hw = B / 2 - 0.45;
  const double v = r();
  const double sternZ = -h + 2.6;
  if (v < 0.38) {
    const double z0 = -h + 6.5, z1 = h - 4.5;
    box(out, 0, y + OLD_HOLD_H / 2, (z0 + z1) / 2, hw, OLD_HOLD_H / 2, (z1 - z0) / 2, cab, F);
    wedge(out, 0, y + OLD_HOLD_H + 0.2, (z0 + z1) / 2, hw, 0.2, (z1 - z0) / 2, hw * 0.55, roof, F);
    windows(out, hw, y + OLD_HOLD_H * 0.55, z0, z1, 0.5, 0.7, 2.6);
    for (double z = z0 + 3; z < z1 - 2; z += 7) box(out, 0, y + OLD_HOLD_H + 0.45, z, 0.6, 0.1, 0.6, GLASS, F);
    box(out, 0, y + 0.9, -h + 4, hw, 0.9, 2.2, cab, F);
    wheelhouse(out, sternZ + 0.6, y + 1.8, 1.25, 1.1, 1.9, cab, roof);
  } else if (v < 0.75) {
    const double z0 = -h + 3.4, z1 = h - 3.8;
    box(out, 0, y + CABIN_H / 2, (z0 + z1) / 2, hw, CABIN_H / 2, (z1 - z0) / 2, cab, F);
    windows(out, hw, y + CABIN_H * 0.58, z0, z1, 0.95, 1.2, 2.2);
    box(out, 0, y + CABIN_H + 0.05, (z0 + z1) / 2, hw + 0.1, 0.05, (z1 - z0) / 2 + 0.1, roof, F);
    const double ty = y + CABIN_H + 0.1;
    for (double s : {-1.0, 1.0}) { const bool wh = r() > 0.5; railing(out, s * hw, ty, z0 + 0.3, z1 - 0.3, wh ? WHITE : DARK); }
    for (double z = z0 + 1.2; z < z1 - 1; z += 2.6 + r() * 3) { const double sg = r() > 0.5 ? 1 : -1; planter(out, sg * (hw - 0.5), ty, z, r); }
    if (r() > 0.3) { const double pz = (z0 + z1) / 2 + (r() - 0.5) * 8; parasol(out, 0, ty, pz, r); }
    if (r() > 0.5) for (int i = 0; i < 3; i++) { const double zz = z0 + 3 + r() * 6; box(out, -0.6 + i * 0.6, ty + 0.12, zz, 0.25, 0.04, 0.5, {0.12, 0.2, 0.42}, F); }
    if (r() > 0.6) wheelhouse(out, z0 + 1.2, ty, 1.1, 0.9, 1.7, cab, roof);
  } else {
    const double z0 = -h + 3.2, z1 = -h + 3.2 + L * 0.35;
    box(out, 0, y + CABIN_H / 2, (z0 + z1) / 2, hw, CABIN_H / 2, (z1 - z0) / 2, cab, F);
    windows(out, hw, y + CABIN_H * 0.58, z0, z1, 0.95, 1.1, 2.3);
    box(out, 0, y + CABIN_H + 0.05, (z0 + z1) / 2, hw + 0.1, 0.05, (z1 - z0) / 2 + 0.1, roof, F);
    const double g1 = z1 + L * 0.2;
    box(out, 0, y + 1.1, (z1 + g1) / 2, hw, 1.1, (g1 - z1) / 2, GLASS, F);
    for (double z = z1; z <= g1 + 0.01; z += 1.3) for (double s : {-1.0, 1.0}) box(out, s * hw, y + 1.1, z, 0.05, 1.1, 0.05, WHITE, F);
    box(out, 0, y + 2.25, (z1 + g1) / 2, hw + 0.05, 0.05, (g1 - z1) / 2 + 0.05, WHITE, F);
    for (double z = g1 + 1.2; z < h - 2.5; z += 1.4 + r() * 1.4) { const double x = (r() - 0.5) * hw * 1.6; planter(out, x, y, z, r); }
    if (r() > 0.4) parasol(out, 0, y, g1 + 3, r);
  }
  if (r() > 0.45) {
    const double z = -h + 6 + r() * 6;
    const Rgb c = pick(r, {Rgb{0.7, 0.1, 0.1}, Rgb{0.1, 0.3, 0.6}, DARK, Rgb{0.9, 0.9, 0.85}});
    bicycle(out, hw - 0.1, y, z, c);
  }
  { const double z = -h + 2.5 + r() * 4; lifebuoy(out, hw + 0.45, y + 0.6, z, 1); }
  if (r() > 0.4) flag(out, 0, y, -h + 0.5, 1.6, FR_FLAG);
  if (r() > 0.6) prism(out, -hw + 0.4, -h + 5, y + CABIN_H + 0.1, y + CABIN_H + 0.6, 0.3, 6, {0.85, 0.85, 0.85}, F);
  for (int i = 0, n = (int)std::floor(r() * 4); i < n; i++) { const double x = (r() - 0.5) * B * 0.5; const double z = h - 1.2 - r() * 1.5; planter(out, x, y, z, r); }
  return y;
}

inline double dutch(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:119
  Rnd r = rnd(seed);
  const bool tjalk = r() > 0.6;
  const Rgb hc = pick(r, {Rgb{0.1, 0.16, 0.28}, Rgb{0.1, 0.35, 0.2}, DARK, Rgb{0.6, 0.12, 0.1}, Rgb{0.12, 0.3, 0.55}, Rgb{0.1, 0.42, 0.45}});
  const Rgb band = pick(r, {Rgb{0.88, 0.7, 0.18}, Rgb{0.72, 0.13, 0.11}, Rgb{0.9, 0.9, 0.86}, Rgb{0.2, 0.45, 0.25}});
  const double y = 1.0;
  const HullShape& shape = tjalk ? TJALK_HULL : DUTCH_HULL;
  hull(out, L, B, -0.4, y, shape, hc, band, 0.28, VARNISH);
  const double h = L / 2;
  const double hw = halfWidthAt(0, L, B, shape) - 0.4;
  const double z0 = -h + 5.5, z1 = h - 4.5;
  box(out, 0, y + 0.55, (z0 + z1) / 2, hw, 0.55, (z1 - z0) / 2, VARNISH, F);
  wedge(out, 0, y + 1.2, (z0 + z1) / 2, hw, 0.1, (z1 - z0) / 2, hw * 0.3, tjalk ? Rgb{0.28, 0.36, 0.3} : Rgb{0.86, 0.85, 0.8}, F);
  windows(out, hw, y + 0.6, z0, z1, 0.35, 0.45, 1.6);
  wheelhouse(out, -h + 3.6, y, 1.25, 1.2, 2.1, VARNISH, WHITE);
  box(out, 0, y + 0.5, -h + 1.3, hw * 0.7, 0.5, 0.9, VARNISH, F);
  if (tjalk) {
    prism(out, 0, h - 5.5, y + 1.3, y + 11, 0.12, 6, VARNISH, F, 0.08);
    strut(out, {0, y + 2.4, h - 5.5}, {0, y + 2.4, -h + 6}, 0.35, 0.35, {0.78, 0.62, 0.42});
    strut(out, {0, y + 11, h - 5.5}, {0, y + 0.3, h - 0.3}, 0.02, 0.02, DARK);
    for (double s : {-1.0, 1.0}) {
      const double w = halfWidthAt(h - 6, L, B, shape);
      box(out, s * (w + 0.07), y - 0.2, h - 6, 0.05, 0.9, 1.0, VARNISH, F);
    }
  } else {
    prism(out, 0, h - 3, y, y + 4.5, 0.1, 6, WHITE, F);
    box(out, 0, y + 4.5, h - 3, 0.12, 0.12, 0.12, WHITE, F);
  }
  { const bool nl = r() > 0.5; flag(out, 0, y, -h + 0.4, 1.6, nl ? NL_FLAG : FR_FLAG); }
  for (int i = 0, n = 1 + (int)std::floor(r() * 4); i < n; i++) { const double x = (r() - 0.5) * hw; const double z = z0 + 1 + r() * (z1 - z0 - 2); planter(out, x, y + 1.25, z, r); }
  if (r() > 0.5) bicycle(out, hw * 0.6, y + 1.25, z0 + 3, DARK);
  return y;
}

inline double cruiser(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:158
  Rnd r = rnd(seed);
  const Rgb stripe = pick(r, {Rgb{0.12, 0.25, 0.55}, Rgb{0.1, 0.11, 0.13}, Rgb{0.55, 0.12, 0.12}, Rgb{0.2, 0.45, 0.5}});
  const double y = 1.0;
  { const bool w = r() > 0.45; const Rgb c = w ? WHITE : pick(r, {Rgb{0.12, 0.2, 0.4}, Rgb{0.6, 0.12, 0.1}, Rgb{0.15, 0.4, 0.25}, Rgb{0.95, 0.75, 0.2}, Rgb{0.1, 0.45, 0.55}, DARK});
    hull(out, L, B, -0.35, y, YACHT_HULL, c, stripe, 0.18, Rgb{0.8, 0.72, 0.58}); }
  const double h = L / 2;
  const double hw = B / 2 - 0.4;
  const double z0 = -h + 1.6, z1 = h - L * 0.38;
  Rgb top;
  { const bool w = r() > 0.55; top = w ? WHITE : pick(r, {Rgb{0.92, 0.88, 0.75}, Rgb{0.55, 0.75, 0.88}, Rgb{0.95, 0.8, 0.35}, Rgb{0.7, 0.85, 0.7}, Rgb{0.85, 0.6, 0.6}}); }
  wedge(out, 0, y + 0.7, (z0 + z1) / 2, hw, 0.7, (z1 - z0) / 2, 0.25, top, F);
  box(out, 0, y + 0.85, (z0 + z1) / 2, hw + 0.01, 0.25, (z1 - z0) / 2 - 0.4, GLASS, F);
  if (r() > 0.25) {
    for (double s : {-1.0, 1.0}) for (double z : {z0 + 0.5, z0 + 2.3}) prism(out, s * (hw - 0.2), z, y + 1.4, y + 2.6, 0.03, 4, STEEL, F);
    const Rgb c = pick(r, {Rgb{0.12, 0.25, 0.55}, Rgb{0.75, 0.15, 0.12}, Rgb{0.15, 0.45, 0.3}, Rgb{0.95, 0.7, 0.15}, Rgb{0.1, 0.45, 0.55}, Rgb{0.85, 0.8, 0.7}});
    box(out, 0, y + 2.62, z0 + 1.4, hw, 0.04, 1.1, c, F);
  }
  for (double s : {-1.0, 1.0}) railing(out, s * (hw + 0.25), y, z1, h - 1.5, STEEL, 0.6);
  if (r() > 0.5) flag(out, 0, y, -h + 0.2, 1.2, FR_FLAG);
  return y;
}

inline double venue(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:187
  Rnd r = rnd(seed);
  const Rgb hc = pick(r, HULLS);
  const Rgb band = pick(r, BANDS);
  const Rgb frame = pick(r, {WHITE, DARK, Rgb{0.15, 0.3, 0.25}, Rgb{0.55, 0.1, 0.1}, VARNISH, Rgb{0.12, 0.3, 0.55}, Rgb{0.9, 0.6, 0.15}, Rgb{0.1, 0.45, 0.45}});
  const double y = FREEBOARD;
  hull(out, L, B, -0.4, y, PENICHE_HULL, hc, band, 0.25, WOOD);
  const double h = L / 2;
  const double hw = B / 2 - 0.35;
  const double z0 = -h + 3.5, z1 = h - 4.5;
  const double H = 2.6;
  box(out, 0, y + H / 2, (z0 + z1) / 2, hw, H / 2, (z1 - z0) / 2, GLASS, F);
  for (double z = z0; z <= z1 + 0.01; z += 1.6) for (double s : {-1.0, 1.0}) box(out, s * hw, y + H / 2, z, 0.06, H / 2, 0.06, frame, F);
  box(out, 0, y + 0.4, (z0 + z1) / 2, hw + 0.02, 0.4, (z1 - z0) / 2, frame, F);
  box(out, 0, y + H + 0.08, (z0 + z1) / 2, hw + 0.25, 0.08, (z1 - z0) / 2 + 0.25, frame, F);
  for (double s : {-1.0, 1.0}) { const Rgb c = pick(r, {Rgb{0.85, 0.75, 0.3}, WHITE, Rgb{0.7, 0.15, 0.12}}); box(out, s * (hw + 0.27), y + H + 0.08, (z0 + z1) / 2, 0.02, 0.22, jsMin(5, (z1 - z0) / 3), c, F); }
  box(out, 0, y + H - 0.2, (z0 + z1) / 2, hw - 0.6, 0.04, (z1 - z0) / 2 - 0.4, LIGHT, EMIT);
  const double ty = y + H + 0.16;
  for (double s : {-1.0, 1.0}) railing(out, s * (hw + 0.2), ty, z0, z1, frame);
  if (r() > 0.45) {
    for (double z = z0 + 2; z < z1 - 1.5; z += 3.2) { const double x = r() > 0.5 ? 0.9 : -0.9; parasol(out, x, ty, z, r); }
  } else {
    const Rgb ac = pick(r, {Rgb{0.85, 0.2, 0.17}, Rgb{0.2, 0.4, 0.7}, Rgb{0.9, 0.88, 0.8}, Rgb{0.25, 0.45, 0.3}});
    for (double z = z0 + 0.5; z <= z1 - 0.4; z += 3) for (double s : {-1.0, 1.0}) prism(out, s * (hw - 0.1), z, ty, ty + 2.3, 0.04, 4, DARK, F);
    wedge(out, 0, ty + 2.45, (z0 + z1) / 2, hw + 0.1, 0.15, (z1 - z0) / 2, hw * 0.6, ac, F);
    for (double z = z0 + 2; z < z1 - 1; z += 3) box(out, 0, ty + 0.36, z, 0.5, 0.03, 0.9, WHITE, F);
  }
  for (double s : {-1.0, 1.0}) stringLights(out, {s * (hw + 0.2), ty + 2.1, z0}, {s * (hw + 0.2), ty + 2.1, z1}, jsRound((z1 - z0) / 1.6));
  for (double z = z0; z < z1; z += 5) planter(out, -hw + 0.4, ty, z, r);
  for (double z = z1 + 1.4; z < h - 1.8; z += 2.2) parasol(out, 0, y, z, r);
  return y;
}

inline double tourBoat(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:228
  Rnd r = rnd(seed);
  const Rgb livery = pick(r, {Rgb{0.1, 0.2, 0.42}, Rgb{0.55, 0.12, 0.12}, Rgb{0.12, 0.12, 0.14}, Rgb{0.12, 0.35, 0.3}});
  const double y = 1.1;
  hull(out, L, B, -0.4, y, SHIP_HULL, livery, WHITE, 0.45, Rgb{0.6, 0.6, 0.58});
  const double h = L / 2;
  const double hw = B / 2 - 0.2;
  const double z0 = -h + 2, z1 = h - 6;
  box(out, 0, y + 1.1, (z0 + z1) / 2, hw, 1.1, (z1 - z0) / 2, GLASS, F);
  for (double z = z0; z <= z1; z += 2.4) for (double s : {-1.0, 1.0}) box(out, s * hw, y + 1.1, z, 0.06, 1.1, 0.08, WHITE, F);
  wedge(out, 0, y + 1.1, z1 + 1.3, hw - 0.5, 1.1, 1.3, 1.0, GLASS, F);
  box(out, 0, y + 2.27, (z0 + z1) / 2, hw + 0.05, 0.07, (z1 - z0) / 2 + 0.2, WHITE, F);
  const double ty = y + 2.34;
  for (double s : {-1.0, 1.0}) railing(out, s * hw, ty, z0, z1, WHITE);
  for (double z = z0 + 1; z < z1 - 3; z += 1.6) for (double s : {-1.0, 1.0}) box(out, s * (hw / 2), ty + 0.22, z, hw / 2 - 0.5, 0.15, 0.25, {0.45, 0.3, 0.2}, F);
  box(out, 0, ty + 0.65, z1 - 1.5, 1.4, 0.65, 1.1, WHITE, F);
  box(out, 0, ty + 0.85, z1 - 0.38, 1.2, 0.3, 0.03, DARK, F);
  flag(out, 0, ty + 1.3, z1 - 1.5, 1.4, FR_FLAG);
  return y;
}

inline double hotel(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:253
  Rnd r = rnd(seed);
  const Rgb accent = pick(r, {Rgb{0.1, 0.2, 0.45}, Rgb{0.1, 0.11, 0.13}, Rgb{0.55, 0.12, 0.12}, Rgb{0.1, 0.35, 0.45}});
  const double y = 1.2;
  hull(out, L, B, -0.5, y, SHIP_HULL, WHITE, accent, 0.25, Rgb{0.62, 0.62, 0.6});
  box(out, 0, 0.05, -2, B / 2 - 0.2, 0.25, L / 2 - 6, accent, F);
  const double h = L / 2;
  const double hw = B / 2 - 0.3;
  const double z0 = -h + 3, z1 = h - 10;
  const double deckH = 2.6;
  windows(out, B / 2, y - 0.55, z0, z1, 0.35, 0.8, 1.8);
  for (int d = 0; d < 2; d++) {
    const double yy = y + d * deckH;
    box(out, 0, yy + deckH / 2, (z0 + z1) / 2, hw, deckH / 2, (z1 - z0) / 2, WHITE, F);
    windows(out, hw, yy + deckH * 0.55, z0, z1, 1.5, 1.8, 2.3, GLASS);
    for (double s : {-1.0, 1.0}) box(out, s * (hw + 0.05), yy + deckH - 0.1, (z0 + z1) / 2, 0.06, 0.06, (z1 - z0) / 2, accent, F);
  }
  const double sy = y + 2 * deckH;
  box(out, 0, sy + 0.05, (z0 + z1) / 2, hw + 0.1, 0.05, (z1 - z0) / 2 + 0.1, {0.55, 0.62, 0.66}, F);
  box(out, 0, sy + 1.2, z1 - 3, hw * 0.6, 1.1, 1.6, WHITE, F);
  box(out, 0, sy + 1.6, z1 - 1.38, hw * 0.6, 0.5, 0.03, GLASS, F);
  for (double s : {-1.0, 1.0}) railing(out, s * hw, sy + 0.1, z0, z1, WHITE);
  for (double z = z0 + 2; z < z0 + 14; z += 3) for (double s : {-1.0, 1.0}) prism(out, s * (hw - 0.3), z, sy, sy + 2.4, 0.05, 4, WHITE, F);
  { const Rgb c = pick(r, {Rgb{0.92, 0.9, 0.84}, accent}); box(out, 0, sy + 2.45, z0 + 8, hw, 0.05, 6.5, c, F); }
  for (double z = z0 + 16; z < z1 - 6; z += 1.4) for (double s : {-1.0, 1.0}) if (r() > 0.4) wedge(out, s * (hw - 1.4), sy + 0.25, z, 0.35, 0.15, 0.9, 0.1, WHITE, F);
  box(out, 0, sy + 0.1, (z0 + z1) / 2 + 6, 1.6, 0.05, 3, {0.25, 0.55, 0.7}, F);
  return y;
}

inline double workBarge(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:287
  Rnd r = rnd(seed);
  const Rgb trim = pick(r, {Rgb{0.7, 0.14, 0.12}, Rgb{0.14, 0.32, 0.6}, Rgb{0.85, 0.65, 0.15}});
  const double y = 0.8;
  hull(out, L, B, -0.4, y, BARGE_HULL, DARK, trim, 0.12, std::nullopt);
  const double h = L / 2;
  const double hw = B / 2 - 0.3;
  for (double s : {-1.0, 1.0}) box(out, s * hw, y + 0.4, 1.5, 0.15, 0.4, h - 6, DARK, F);
  box(out, 0, y - 0.3, 1.5, hw, 0.05, h - 6, {0.25, 0.25, 0.26}, F);
  const Rgb cargo = pick(r, {Rgb{0.72, 0.6, 0.42}, Rgb{0.55, 0.53, 0.5}, Rgb{0.62, 0.5, 0.36}});
  if (r() > 0.25) for (double z = -h + 9; z < h - 4; z += 7) wedge(out, 0, y + 0.3, z, hw - 0.1, 0.6, 3.2, 1.3, cargo, F);
  box(out, 0, y + 1.0, -h + 3.2, hw, 1.0, 2.2, WHITE, F);
  wheelhouse(out, -h + 3.6, y + 2, 1.2, 1.0, 1.8, WHITE, trim);
  return y;
}

inline double pusher(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:306
  Rnd r = rnd(seed);
  const Rgb c = pick(r, {Rgb{0.75, 0.15, 0.12}, Rgb{0.12, 0.3, 0.55}, Rgb{0.15, 0.4, 0.25}});
  const double y = 1.2;
  hull(out, L, B, -0.4, y, BOX_HULL, DARK, c, 0.3, Rgb{0.3, 0.3, 0.32});
  const double h = L / 2;
  box(out, 0, y + 1.0, -1, B / 2 - 0.6, 1.0, L / 4, WHITE, F);
  wheelhouse(out, 0, y + 2, 1.4, 1.3, 2.2, WHITE, c);
  for (double s : {-1.0, 1.0}) box(out, s * (B / 2 - 0.8), y + 0.9, h + 0.15, 0.25, 0.9, 0.15, DARK, F);
  prism(out, 0, -1.5, y + 4.2, y + 6, 0.1, 6, DARK, F);
  return y;
}

inline double pontoon(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:318
  Rnd r = rnd(seed);
  const double y = 0.7;
  hull(out, L, B, -0.4, y, BOX_HULL, Rgb{0.3, 0.32, 0.34}, Rgb{0.85, 0.75, 0.2}, 0.1, Rgb{0.5, 0.5, 0.48});
  for (double s : {-1.0, 1.0}) railing(out, s * (B / 2 - 0.1), y, -L / 2 + 0.3, L / 2 - 0.3, STEEL, 1.0);
  if (r() > 0.4) {
    box(out, -B / 4, y + 1.2, 0, B / 4 - 0.2, 1.2, 2.5, {0.9, 0.9, 0.86}, F);
    box(out, -B / 4, y + 2.45, 0, B / 4, 0.06, 2.8, {0.2, 0.32, 0.5}, F);
  }
  for (double z = -L / 2 + 2; z < L / 2; z += 6) prism(out, B / 2 - 0.4, z, y, y + 0.5, 0.15, 6, DARK, F);
  return y;
}

inline double police(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:333
  Rnd r = rnd(seed);
  const bool fire = r() > 0.5;
  const Rgb c = fire ? Rgb{0.75, 0.1, 0.1} : Rgb{0.1, 0.16, 0.35};
  const double y = 1.0;
  hull(out, L, B, -0.35, y, YACHT_HULL, c, WHITE, 0.2, Rgb{0.4, 0.42, 0.44});
  wheelhouse(out, -0.5, y, B / 2 - 0.5, L * 0.18, 2, WHITE, c);
  box(out, 0, y + 2.25, -0.5, 0.5, 0.08, 0.15, fire ? Rgb{0.95, 0.3, 0.2} : Rgb{0.25, 0.45, 0.95}, EMIT);
  return y;
}

inline double floatHome(MeshBuilder& out, double L, double B, double seed) {  // paris/moored.ts:346
  Rnd r = rnd(seed);
  const double y = 0.8;
  hull(out, L, B, -0.4, y, BOX_HULL, Rgb{0.28, 0.3, 0.32}, std::nullopt, 0, Rgb{0.5, 0.42, 0.32});
  const Rgb clad = pick(r, {Rgb{0.45, 0.32, 0.22}, Rgb{0.93, 0.93, 0.9}, Rgb{0.3, 0.3, 0.32}, Rgb{0.62, 0.55, 0.45}, Rgb{0.2, 0.42, 0.55}, Rgb{0.75, 0.3, 0.2}, Rgb{0.95, 0.78, 0.3}, Rgb{0.4, 0.6, 0.45}, Rgb{0.55, 0.7, 0.8}});
  const bool two = r() > 0.45;
  const double hx = B / 2 - 1.3, hz = L / 2 - 2;
  const double H = 2.8;
  box(out, 0, y + H / 2, 0, hx, H / 2, hz, clad, F);
  for (double z = -hz + 1; z < hz - 0.5; z += 2.4) for (double s : {-1.0, 1.0}) if (r() > 0.3) box(out, s * (hx + 0.02), y + 1.35, z + 0.6, 0.03, 1.1, 0.95, GLASS, F);
  if (two) {
    const double z1 = hz * (0.3 + r() * 0.4);
    { const Rgb c = pick(r, {clad, Rgb{0.93, 0.93, 0.9}, Rgb{0.45, 0.32, 0.22}}); box(out, 0, y + H * 1.5, -hz + z1, hx - 0.4, H / 2, z1, c, F); }
    windows(out, hx - 0.4, y + H * 1.55, -hz, -hz + 2 * z1, 1.3, 1.6, 2.6);
    box(out, 0, y + H * 2 + 0.05, -hz + z1, hx - 0.25, 0.05, z1 + 0.15, {0.3, 0.3, 0.32}, F);
    for (double s : {-1.0, 1.0}) railing(out, s * hx, y + H, -hz + 2 * z1, hz, DARK);
    for (double z = -hz + 2 * z1 + 1; z < hz - 1; z += 3) { const double x = (r() - 0.5) * hx; planter(out, x, y + H + 0.05, z, r); }
  } else box(out, 0, y + H + 0.06, 0, hx + 0.3, 0.06, hz + 0.3, {0.3, 0.3, 0.32}, F);
  for (double s : {-1.0, 1.0}) { const bool st = r() > 0.5; railing(out, s * (B / 2 - 0.15), y, -L / 2 + 0.4, L / 2 - 0.4, st ? STEEL : DARK, 0.9); }
  for (int i = 0; i < 3; i++) { const double x = (r() - 0.5) * B * 0.7; const double sg = r() > 0.5 ? 1 : -1; planter(out, x, y, sg * (hz + 1), r); }
  return y;
}

/** paris/moored.ts MOORED, by kind */
inline const std::map<std::string, Builder>& MOORED() {
  static const std::map<std::string, Builder> m = {{"peniche", peniche}, {"dutch", dutch}, {"cruiser", cruiser}, {"venue", venue}, {"tourBoat", tourBoat}, {"hotel", hotel},
    {"workBarge", workBarge}, {"pusher", pusher}, {"pontoon", pontoon}, {"police", police}, {"floatHome", floatHome}};
  return m;
}

// ============================================================ paris/named-boats.ts
inline const Rgb RED_ = {0.72, 0.1, 0.09}, CREAM = {0.9, 0.87, 0.78}, CONCRETE = {0.62, 0.61, 0.58};

inline double batofar(MeshBuilder& out, double L, double B, double) {  // named-boats.ts:19
  const double y = 2.2;
  hull(out, L, B, -0.5, y, SHIP_HULL, RED_, WHITE, 0.25, Rgb{0.45, 0.35, 0.25});
  const double h = L / 2;
  for (double s : {-1.0, 1.0}) railing(out, s * (B / 2 - 0.25), y, -h + 3, h - 6, RED_, 1.0);
  box(out, 0, y + 1.2, 6, B / 2 - 1.2, 1.2, 4, WHITE, F);
  windows(out, B / 2 - 1.2, y + 1.4, 2, 10, 0.6, 0.6, 1.4);
  box(out, 0, y + 1.0, -9, B / 2 - 1.4, 1.0, 3.5, WHITE, F);
  prism(out, 0, 0, y, y + 8.5, 1.1, 8, WHITE, F, 0.8);
  prism(out, 0, 0, y + 8.5, y + 8.7, 1.7, 12, RED_, F);
  prism(out, 0, 0, y + 8.7, y + 10.2, 1.0, 12, LIGHT, EMIT);
  for (int a = 0; a < 6; a++) box(out, jsSin(a) * 1.0, y + 9.45, jsCos(a) * 1.0, 0.05, 0.75, 0.05, RED_, F);
  prism(out, 0, 0, y + 10.2, y + 11.2, 1.15, 12, RED_, F, 0.1);
  prism(out, 0, 0, y + 11.2, y + 12, 0.04, 4, DARK, F);
  for (double s : {-1.0, 1.0}) box(out, s * (B / 2 + 0.02), y - 0.9, 0, 0.02, 0.35, 4, WHITE, F);
  return y;
}

inline double asile(MeshBuilder& out, double L, double B, double) {  // named-boats.ts:44
  const double y = 1.3;
  hull(out, L, B, -0.5, y, BOX_HULL, CONCRETE, Rgb{0.7, 0.69, 0.66}, 0.3, Rgb{0.5, 0.5, 0.48});
  const double h = L / 2;
  const double z0 = -h + 4, z1 = h - 8;
  box(out, 0, y + 1.3, (z0 + z1) / 2, B / 2 - 0.4, 1.3, (z1 - z0) / 2, CREAM, F);
  windows(out, B / 2 - 0.4, y + 1.5, z0, z1, 0.9, 0.9, 1.6);
  box(out, 0, y + 2.65, (z0 + z1) / 2, B / 2 - 0.3, 0.05, (z1 - z0) / 2 + 0.1, {0.75, 0.74, 0.7}, F);
  for (double x : {-1.5, 1.5}) for (double z : {z1 + 1, z1 + 5}) prism(out, x, z, y, y + 2.6, 0.12, 6, CREAM, F);
  box(out, 0, y + 2.65, z1 + 3, B / 2 - 0.6, 0.08, 3, CREAM, F);
  for (double z = z1 + 1; z < z1 + 6; z += 1.6) prism(out, std::fmod(z, 2.0) - 0.5, z, y + 2.7, y + 4.2, 0.6, 6, PLANT, F, 0.2);
  for (double z = z0 + 2; z < z1 - 2; z += 6) { Rnd rr = rnd((double)toInt32(z)); planter(out, 0, y + 2.7, z, rr); }
  return y;
}

inline double petitBain(MeshBuilder& out, double L, double B, double) {  // named-boats.ts:62
  Rnd r = rnd(7);
  const double y = 1.0;
  hull(out, L, B, -0.5, y, BOX_HULL, DARK, Rgb{0.3, 0.3, 0.3}, 0.2, Rgb{0.45, 0.4, 0.33});
  const double h = L / 2;
  const Rgb timber = {0.42, 0.3, 0.2};
  box(out, 0, y + 1.8, 0, B / 2 - 0.3, 1.8, h - 0.6, timber, F);
  for (double z = -h + 3; z < h - 2; z += 6) for (double s : {-1.0, 1.0}) box(out, s * (B / 2 - 0.27), y + 1.6, z, 0.03, 1.2, 1.8, GLASS, F);
  for (double z = -h + 0.6; z < h; z += 0.9) for (double s : {-1.0, 1.0}) box(out, s * (B / 2 - 0.26), y + 3.2, z, 0.04, 0.4, 0.04, {0.32, 0.22, 0.14}, F);
  const double ty = y + 3.65;
  box(out, 0, ty, 0, B / 2 - 0.2, 0.05, h - 0.5, {0.48, 0.4, 0.3}, F);
  for (double z = -h + 2; z < h - 10; z += 2.2) for (double s : {-1.0, 1.0}) { const double y1 = ty + 0.5 + r() * 0.7; const bool c = r() > 0.5; prism(out, s * (B / 2 - 1.3), z, ty, y1, 0.75, 6, c ? PLANT : PLANT2, F, 0.3); }
  box(out, 0, ty + 1.3, h - 5.5, B / 2 - 0.8, 1.3, 4.5, GLASS, F);
  for (double z = h - 10; z <= h - 1; z += 1.5) box(out, B / 2 - 0.8, ty + 1.3, z, 0.04, 1.3, 0.04, WHITE, F);
  for (double s : {-1.0, 1.0}) railing(out, s * (B / 2 - 0.2), ty, -h + 0.6, h - 0.6, DARK);
  stringLights(out, {-B / 2 + 0.3, ty + 2.2, -h + 1}, {-B / 2 + 0.3, ty + 2.2, h - 10}, 14);
  return y;
}

inline double dameDeCanton(MeshBuilder& out, double L, double B, double) {  // named-boats.ts:84
  const double y = 1.1;
  HullShape hs = TJALK_HULL; hs.sheer = 1.4; hs.sternSheer = 2.4; hs.bow = 5; hs.stern = 4;
  hull(out, L, B, -0.4, y, hs, Rgb{0.32, 0.18, 0.1}, RED_, 0.35, VARNISH);
  const double h = L / 2;
  box(out, 0, y + 1.6, -h + 3.5, B / 2 - 0.6, 1.6, 2.5, RED_, F);
  box(out, 0, y + 3.3, -h + 3.5, B / 2 - 0.4, 0.1, 2.8, {0.85, 0.65, 0.2}, F);
  wedge(out, 0, y + 3.7, -h + 3.5, B / 2 - 0.6, 0.3, 2.5, 1.2, {0.3, 0.16, 0.08}, F);
  box(out, 0, y + 1.15, 0, B / 2 - 1.2, 1.15, 4, {0.55, 0.12, 0.1}, F);
  windows(out, B / 2 - 1.2, y + 1.3, -4, 4, 0.6, 0.7, 1.4, {0.85, 0.65, 0.2});
  wedge(out, 0, y + 2.5, 0, B / 2 - 0.9, 0.2, 4.3, 0.8, {0.3, 0.16, 0.08}, F);
  const double mz[2] = {5, -4.5}, mH[2] = {13, 10};
  for (int i = 0; i < 2; i++) {
    const double z = mz[i], H = mH[i];
    prism(out, 0, z, y, y + H, 0.15, 6, VARNISH, F, 0.1);
    box(out, 0.15, y + H * 0.62, z - 1.2, 0.04, H * 0.3, 2.2, {0.62, 0.22, 0.12}, F);
    for (int k = 0; k < 6; k++) box(out, 0.2, y + H * 0.35 + k * H * 0.1, z - 1.2, 0.04, 0.04, 2.3, VARNISH, F);
  }
  for (double s : {-1.0, 1.0}) {
    box(out, s * 1.95, y + 0.7, h - 2.4, 0.03, 0.35, 0.45, WHITE, F);
    box(out, s * 1.98, y + 0.7, h - 2.35, 0.03, 0.18, 0.2, DARK, F);
  }
  for (double z = -1; z < 4; z += 1.6) box(out, B / 2 - 0.6, y + 2.2, z, 0.15, 0.3, 0.15, {0.9, 0.15, 0.1}, EMIT);
  return y;
}

inline double offRiver(MeshBuilder& out, double L, double B, double) {  // named-boats.ts:109
  const double y = 1.0;
  const double h = L / 2;
  hull(out, L, B, -0.5, y, BOX_HULL, Rgb{0.85, 0.85, 0.83}, Rgb{0.3, 0.3, 0.32}, 0.15, Rgb{0.5, 0.42, 0.32});
  for (double s : {-1.0, 1.0}) {
    const double x = s * (B / 2 - 2.6);
    box(out, x, y + 2.8, -2, 2.4, 2.8, h - 6, {0.92, 0.92, 0.9}, F);
    for (double yy : {y + 1.4, y + 4.2}) for (double z = -h + 5; z < h - 9; z += 2.2) box(out, x + s * 2.42, yy, z + 1.1, 0.03, 0.75, 0.8, GLASS, F);
    for (double z = -h + 5; z < h - 8; z += 2.2) box(out, x + s * 2.42, y + 2.8, z, 0.03, 2.6, 0.06, {0.3, 0.25, 0.2}, F);
  }
  box(out, 0, y + 0.1, 4, B / 2 - 5.2, 0.05, 8, {0.25, 0.6, 0.72}, F);
  box(out, 0, y + 2.2, -h + 6, B / 2 - 5.2, 2.2, 4, GLASS, F);
  for (double z = -h + 18; z < h - 10; z += 4) { Rnd rr = rnd((double)toInt32(z)); parasol(out, 0, y, z, rr); }
  return y;
}

inline double fluctuart(MeshBuilder& out, double L, double B, double) {  // named-boats.ts:128
  Rnd r = rnd(11);
  const double y = 0.9;
  hull(out, L, B, -0.5, y, BOX_HULL, DARK, Rgb{0.25, 0.25, 0.27}, 0.15, Rgb{0.4, 0.4, 0.4});
  const double h = L / 2;
  box(out, 0, y + 2.4, 0, B / 2 - 0.3, 2.4, h - 1, {0.14, 0.14, 0.15}, F);
  const std::vector<Rgb> tags = {{0.9, 0.3, 0.5}, {0.2, 0.6, 0.9}, {0.95, 0.8, 0.15}, {0.3, 0.75, 0.4}, {0.95, 0.95, 0.95}, {0.9, 0.35, 0.1}};
  for (double z = -h + 2; z < h - 2; z += 2.4) for (double s : {-1.0, 1.0}) {
    if (r() > 0.45) {
      const double cy = y + 1.2 + r() * 2.4, hy = 0.4 + r() * 0.8, hz = 0.6 + r() * 0.6;
      const Rgb c = tags[(size_t)std::floor(r() * (double)tags.size())];
      box(out, s * (B / 2 - 0.27), cy, z, 0.03, hy, hz, c, F);
    } else box(out, s * (B / 2 - 0.27), y + 2.4, z, 0.03, 1.6, 1.0, GLASS, F);
  }
  const double ty = y + 4.85;
  box(out, 0, ty, 0, B / 2 - 0.2, 0.05, h - 0.8, {0.45, 0.4, 0.33}, F);
  for (double s : {-1.0, 1.0}) railing(out, s * (B / 2 - 0.2), ty, -h + 1, h - 1, WHITE);
  box(out, 0, ty + 1.3, -h + 5, B / 2 - 2, 1.3, 3, {0.15, 0.35, 0.6}, F);
  for (double z = -h + 10; z < h - 3; z += 3.5) { const double x = (r() - 0.5) * 4; parasol(out, x, ty, z, r); }
  return y;
}

inline double annetteK(MeshBuilder& out, double L, double B, double) {  // named-boats.ts:147
  const double y = 1.1;
  hull(out, L, B, -0.5, y, PENICHE_HULL, Rgb{0.2, 0.22, 0.26}, WHITE, 0.25, Rgb{0.5, 0.45, 0.38});
  const double h = L / 2;
  box(out, 0, y + 2.2, -6, B / 2 - 0.6, 2.2, h - 14, {0.88, 0.88, 0.86}, F);
  windows(out, B / 2 - 0.6, y + 2.4, -h + 8, h - 20, 2.4, 3.2, 4, GLASS);
  const double ty = y + 4.45;
  box(out, 0, ty, -6, B / 2 - 0.4, 0.05, h - 13.8, {0.5, 0.42, 0.32}, F);
  for (double s : {-1.0, 1.0}) railing(out, s * (B / 2 - 0.4), ty, -h + 8, h - 20, DARK);
  for (double z = -h + 12; z < h - 22; z += 4) { Rnd rr = rnd((double)toInt32(z)); parasol(out, std::fmod(z, 8.0) == 0 ? 3 : -3, ty, z, rr); }
  for (double z = h - 18; z < h - 4; z += 3) { Rnd rr = rnd((double)toInt32(z)); planter(out, 0, y, z, rr); }
  return y;
}

inline double stationBuild(bool fire, MeshBuilder& out, double L, double B, double) {  // named-boats.ts:162
  const double y = 0.9;
  hull(out, L, B, -0.5, y, BOX_HULL, Rgb{0.3, 0.32, 0.34}, fire ? RED_ : Rgb{0.15, 0.25, 0.5}, 0.2, Rgb{0.45, 0.45, 0.45});
  const double h = L / 2;
  const double bw = jsMin(B / 2 - 0.8, 3.2);
  box(out, -B / 2 + bw + 0.4, y + 2.6, -h * 0.3, bw, 2.6, h * 0.55, fire ? CREAM : WHITE, F);
  windows(out, bw, y + 1.5, -h * 0.85, h * 0.25, 0.8, 1.0, 2, GLASS);
  box(out, -B / 2 + bw + 0.4, y + 5.25, -h * 0.3, bw + 0.2, 0.06, h * 0.55 + 0.2, fire ? RED_ : Rgb{0.15, 0.25, 0.5}, F);
  flag(out, -B / 2 + 1, y + 5.3, -h * 0.3, 2.5, FR_FLAG);
  for (double s : {-1.0, 1.0}) railing(out, s * (B / 2 - 0.1), y, -h + 0.3, h - 0.3, STEEL);
  for (double z = h * 0.35; z < h - 1; z += 2.2) box(out, B / 2 - 1.2, y + 0.3, z, 0.25, 0.3, 0.25, fire ? RED_ : Rgb{0.15, 0.25, 0.5}, F);
  return y;
}

inline double ilot(MeshBuilder& out, double L, double B, double seed) {  // named-boats.ts:181
  Rnd r = rnd(seed);
  const double y = 0.4;
  hull(out, L, B, -0.3, y, BOX_HULL, Rgb{0.35, 0.3, 0.25}, std::nullopt, 0, Rgb{0.35, 0.42, 0.25});
  for (int i = 0; i < (L * B) / 6; i++) {
    const double cx = (r() - 0.5) * (B - 1), cz = (r() - 0.5) * (L - 1), y1 = y + 0.4 + r() * 1.8, rad = 0.4 + r() * 0.6;
    const bool c = r() > 0.5;
    prism(out, cx, cz, y, y1, rad, 6, c ? PLANT : PLANT2, F, 0.15);
  }
  return y;
}

/** A name pattern: the TS regex's alternatives, each a literal (a '.' is any one character), ^ / $ anchoring the whole pattern (case-insensitive, accents folded the way /i does) */
struct NamePattern { std::vector<std::u32string> alts; bool start = false, end = false; };
inline std::u32string utf8to32(const std::string& s) {
  std::u32string o;
  for (size_t i = 0; i < s.size();) {
    const unsigned char c = (unsigned char)s[i]; char32_t cp; int n;
    if (c < 0x80) { cp = c; n = 1; } else if ((c >> 5) == 6) { cp = c & 31; n = 2; } else if ((c >> 4) == 14) { cp = c & 15; n = 3; } else { cp = c & 7; n = 4; }
    for (int k = 1; k < n && i + (size_t)k < s.size(); k++) cp = (cp << 6) | ((unsigned char)s[i + (size_t)k] & 63);
    o.push_back(cp); i += (size_t)n;
  }
  return o;
}
inline char32_t foldCp(char32_t c) {  // /i: ASCII and Latin-1 letters
  if (c >= 'A' && c <= 'Z') return c + 32;
  if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 32;
  return c;
}
inline bool matchAt(const std::u32string& t, size_t at, const std::u32string& p) {
  if (at + p.size() > t.size()) return false;
  for (size_t i = 0; i < p.size(); i++) if (p[i] != U'.' && foldCp(t[at + i]) != foldCp(p[i])) return false;
  return true;
}
inline bool testPattern(const NamePattern& np, const std::string& name) {
  std::u32string t = utf8to32(name);
  for (const std::u32string& a : np.alts) {
    if (np.start && np.end) { if (t.size() == a.size() && matchAt(t, 0, a)) return true; continue; }
    if (np.start) { if (matchAt(t, 0, a)) return true; continue; }
    if (np.end) { if (t.size() >= a.size() && matchAt(t, t.size() - a.size(), a)) return true; continue; }
    for (size_t i = 0; i + a.size() <= t.size(); i++) if (matchAt(t, i, a)) return true;
  }
  return false;
}
inline NamePattern pat(std::initializer_list<const char*> alts, bool start = false, bool end = false) {
  NamePattern p; p.start = start; p.end = end;
  for (const char* a : alts) p.alts.push_back(utf8to32(a));
  return p;
}

struct Named { NamePattern re; Builder build; std::string kind; std::optional<double> seed; bool skip = false; };  // named-boats.ts:195 (hut is never set)
inline const std::vector<Named>& NAMED_BOATS() {
  static const std::vector<Named> v = {
    {pat({"Joséphine Baker"}), nullptr, "", std::nullopt, true},
    {pat({"Bateau phare", "Batofar"}), batofar, "", std::nullopt, false},
    {pat({"Asile Flottant", "Louise.Catherine"}), asile, "", std::nullopt, false},
    {pat({"Petit Bain"}, true, true), petitBain, "", std::nullopt, false},
    {pat({"Dame De Canton"}), dameDeCanton, "", std::nullopt, false},
    {pat({"Off Paris Seine"}), offRiver, "", std::nullopt, false},
    {pat({"Fluctuart"}), fluctuart, "", std::nullopt, false},
    {pat({"Annette K"}), annetteK, "", std::nullopt, false},
    {pat({"Brigade fluviale"}), [](MeshBuilder& o, double L, double B, double s) { return stationBuild(false, o, L, B, s); }, "", std::nullopt, false},
    {pat({"Centre de Secours"}), [](MeshBuilder& o, double L, double B, double s) { return stationBuild(true, o, L, B, s); }, "", std::nullopt, false},
    {pat({"L'île "}, true, false), ilot, "", std::nullopt, false},
    {pat({"Bateaux parisiens", "Bateaux.Mouches", "Vedettes"}), nullptr, "tourBoat", std::nullopt, false},
    {pat({"Concorde Atlantique", "Rosa Bonheur", "Flow", "Calife", "Balle au Bond", "Nouvelle Seine", "Marcounet", "Maquereaux", "Pélican", "El Alamein", "Nix Nox", "Mazette", "Café Barge",
          "Escale Bleue", "Baleine Blanche", "Péniche B2", "Barge", "River", "Bateau Ivre", "Antipode", "Bistrot", "Maison Jaune", "Quai de la photo", "Péniche"}), nullptr, "venue", std::nullopt, false},
    {pat({"Ponton"}), nullptr, "pontoon", std::nullopt, false},
  };
  return v;
}
/** named-boats.ts:202 namedBoat: the first entry whose pattern matches, or -1 */
inline int namedBoatIndex(const std::string* name) {
  if (!name || name->empty()) return -1;
  const auto& v = NAMED_BOATS();
  for (size_t i = 0; i < v.size(); i++) if (testPattern(v[i].re, *name)) return (int)i;
  return -1;
}

}  // namespace boatkit

// ============================================================ sf/moored.ts
namespace sfmoored {
using boatkit::Rnd; using boatkit::rnd; using boatkit::pick; using boatkit::F; using boatkit::hull; using boatkit::HullShape; using boatkit::Builder; using boatkit::Size;
using boatkit::BOX_HULL; using boatkit::YACHT_HULL; using boatkit::DARK; using boatkit::GLASS; using boatkit::PLANT; using boatkit::POT; using boatkit::STEEL; using boatkit::WHITE; using boatkit::WOOD;
using boatkit::flag; using boatkit::planter; using boatkit::railing; using boatkit::stringLights;
using geo::Rgb;

constexpr int SMALL_STEPS = 3;
struct SailT { double mast0 = 1.2, mast1 = 1.55, ketch = 0.12, cat = 0.07, dodger = 0.45, colourHull = 0.42, colourSail = 0.28, teak = 0.3; };
inline const SailT SAIL{};
struct HbT { double fl = 0.7, storey = 2.6, inset0 = 0.5, inset1 = 1.3, twoStorey = 0.42, tower = 0.12, solar = 0.22, kayak = 0.35, lights = 0.3; };
inline const HbT HB{};

inline const Rgb NAVY = {0.1, 0.16, 0.36};
inline const std::vector<Rgb> YACHT_HULLS = {NAVY, {0.08, 0.09, 0.1}, {0.6, 0.1, 0.1}, {0.1, 0.36, 0.25}, {0.15, 0.42, 0.62}, {0.95, 0.78, 0.25}, {0.2, 0.55, 0.58}, {0.85, 0.85, 0.8}, {0.45, 0.12, 0.2}, {0.9, 0.45, 0.15}};
inline const std::vector<Rgb> STRIPES = {NAVY, {0.7, 0.12, 0.1}, {0.12, 0.4, 0.28}, {0.2, 0.5, 0.78}, {0.95, 0.7, 0.15}, {0.1, 0.1, 0.12}, {0.25, 0.65, 0.68}};
inline const std::vector<Rgb> CANVAS = {{0.1, 0.25, 0.5}, {0.15, 0.35, 0.62}, {0.1, 0.4, 0.42}, {0.55, 0.12, 0.12}, {0.12, 0.32, 0.22}, {0.78, 0.72, 0.6}, {0.35, 0.18, 0.4}, {0.2, 0.52, 0.75}, {0.9, 0.55, 0.15}, {0.12, 0.13, 0.15}};
inline const std::vector<Rgb> SAILS = {{0.95, 0.93, 0.88}, {0.86, 0.6, 0.38}, {0.75, 0.2, 0.18}, {0.2, 0.4, 0.72}, {0.95, 0.8, 0.3}, {0.3, 0.3, 0.32}};
inline const Rgb DECK = {0.86, 0.84, 0.78}, TEAK = {0.62, 0.44, 0.26}, SPAR = {0.78, 0.79, 0.8};
inline const std::vector<Rgb> HOUSE_WALLS = {{0.48, 0.34, 0.22}, {0.6, 0.58, 0.53}, {0.55, 0.62, 0.5}, {0.52, 0.66, 0.78}, {0.2, 0.5, 0.52}, {0.92, 0.78, 0.35}, {0.6, 0.18, 0.14}, {0.92, 0.88, 0.78},
  {0.62, 0.55, 0.72}, {0.88, 0.5, 0.42}, {0.2, 0.36, 0.26}, {0.95, 0.94, 0.9}, {0.36, 0.42, 0.55}};
inline const std::vector<Rgb> TRIMS = {{0.95, 0.94, 0.9}, {0.92, 0.88, 0.78}, {0.12, 0.12, 0.14}, {0.7, 0.15, 0.12}, {0.15, 0.3, 0.6}, {0.95, 0.75, 0.2}};
inline const std::vector<Rgb> ROOFS = {{0.26, 0.27, 0.29}, {0.35, 0.55, 0.48}, {0.55, 0.15, 0.12}, {0.4, 0.3, 0.22}, {0.3, 0.36, 0.48}, {0.62, 0.63, 0.64}};
inline const std::vector<Rgb> FLOATS = {{0.55, 0.55, 0.53}, {0.42, 0.42, 0.41}, {0.2, 0.32, 0.45}, {0.5, 0.2, 0.15}, {0.25, 0.3, 0.25}};

using P3 = V3;
inline V3 normal3(const P3& a, const P3& b, const P3& c) {
  const double u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
  const V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
  return {n[0] / l, n[1] / l, n[2] / l};
}
/** a flat polygon of 3 or 4 points, both faces (sf/moored.ts:~113 panel) */
inline void panel(MeshBuilder& out, const std::vector<P3>& p, const Rgb& c, bool both = true) {
  const std::array<P3, 4> q = p.size() == 3 ? std::array<P3, 4>{p[0], p[1], p[2], p[2]} : std::array<P3, 4>{p[0], p[1], p[2], p[3]};
  const V3 n = normal3(q[0], q[1], q[2]);
  out.quad(q, n, boatkit::UVQ_, c, F);
  if (both) out.quad({{q[3], q[2], q[1], q[0]}}, {-n[0], -n[1], -n[2]}, boatkit::UVQ_, c, F);
}
inline void gable(MeshBuilder& out, double hx, double z0, double z1, double y, double rise, const Rgb& roof, const Rgb& end, bool alongZ = true, double over = 0.3) {
  if (alongZ) {
    const double X = hx + over, a = z0 - over, b = z1 + over;
    panel(out, {{X, y, a}, {X, y, b}, {0, y + rise, b}, {0, y + rise, a}}, roof);
    panel(out, {{-X, y, b}, {-X, y, a}, {0, y + rise, a}, {0, y + rise, b}}, roof);
    panel(out, {{-hx, y, z1}, {hx, y, z1}, {0, y + rise, z1}}, end);
    panel(out, {{hx, y, z0}, {-hx, y, z0}, {0, y + rise, z0}}, end);
  } else {
    const double zc = (z0 + z1) / 2, hz = (z1 - z0) / 2, Z = hz + over, X = hx + over;
    panel(out, {{X, y, zc + Z}, {-X, y, zc + Z}, {-X, y + rise, zc}, {X, y + rise, zc}}, roof);
    panel(out, {{-X, y, zc - Z}, {X, y, zc - Z}, {X, y + rise, zc}, {-X, y + rise, zc}}, roof);
    panel(out, {{hx, y, zc - hz}, {hx, y, zc + hz}, {hx, y + rise, zc}}, end);
    panel(out, {{-hx, y, zc + hz}, {-hx, y, zc - hz}, {-hx, y + rise, zc}}, end);
  }
}
inline void shed(MeshBuilder& out, double hx, double z0, double z1, double y, double rise, const Rgb& roof, const Rgb& end, double s = 1) {
  const double X = hx + 0.3;
  panel(out, {{-s * X, y, z0 - 0.3}, {-s * X, y, z1 + 0.3}, {s * X, y + rise, z1 + 0.3}, {s * X, y + rise, z0 - 0.3}}, roof, true);
  panel(out, {{-s * hx, y, z1}, {s * hx, y, z1}, {s * hx, y + rise, z1}}, end, true);
  panel(out, {{s * hx, y, z0}, {-s * hx, y, z0}, {s * hx, y + rise, z0}}, end, true);
  box(out, s * hx, y + rise / 2, (z0 + z1) / 2, 0.05, rise / 2, (z1 - z0) / 2, end, F);
}
inline void barrel(MeshBuilder& out, double hx, double z0, double z1, double y, double rise, const Rgb& roof, const Rgb& end) {
  const int N = 4;
  auto pt = [&](int i) { const double a = M_PI * ((double)i / N); return std::array<double, 2>{jsCos(a) * (hx + 0.2), y + jsSin(a) * rise}; };
  for (int i = 0; i < N; i++) {
    const auto p0 = pt(i), p1 = pt(i + 1);
    const double x0 = p0[0], y0 = p0[1], x1 = p1[0], y1 = p1[1];
    panel(out, {{x0, y0, z0 - 0.25}, {x0, y0, z1 + 0.25}, {x1, y1, z1 + 0.25}, {x1, y1, z0 - 0.25}}, roof, true);
    panel(out, {{0, y, z1}, {x0 * 0.98, y0, z1}, {x1 * 0.98, y1, z1}}, end, true);
    panel(out, {{0, y, z0}, {x1 * 0.98, y1, z0}, {x0 * 0.98, y0, z0}}, end, true);
  }
}
inline void shift(MeshBuilder& out, const MeshBuilder& part, double dx, double dy, double dz) {
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < part.positions.size(); i += 3) { out.positions.push_back(part.positions[i] + dx); out.positions.push_back(part.positions[i + 1] + dy); out.positions.push_back(part.positions[i + 2] + dz); }
  for (double v : part.normals) out.normals.push_back(v);
  for (double v : part.uvs) out.uvs.push_back(v);
  for (double v : part.colors) out.colors.push_back(v);
  for (uint32_t i : part.indices) out.indices.push_back(base + i);
}

inline void rig(MeshBuilder& out, Rnd& r, double L, double fb, double zm, double H, bool sailing, const Rgb& cover, double tack, double mast = 0.07) {
  prism(out, 0, zm, fb, fb + H, mast, 4, SPAR, F);
  const double zb = zm - L * 0.36;
  const double yb = fb + 1.25;
  const double swing = sailing ? tack * L * 0.12 : 0;
  strut(out, {0, yb, zm}, {swing, yb, zb}, 0.09, 0.09, SPAR, F, false);
  if (sailing) {
    const Rgb sail = r() < SAIL.colourSail ? pick(r, SAILS) : SAILS[0];
    panel(out, {{0, fb + H - 0.2, zm}, {swing, yb + 0.1, zb}, {0, yb + 0.1, zm}}, sail);
    const Rgb jib = r() < 0.7 ? SAILS[0] : sail;
    panel(out, {{0, fb + H * 0.86, zm + 0.05}, {0, fb + 0.35, L / 2 - 0.25}, {tack * L * 0.1, fb + 0.45, zm - L * 0.14}}, jib);
  } else {
    strut(out, {0, yb + 0.17, zm - 0.1}, {swing, yb + 0.15, zb + 0.3}, 0.3, 0.26, cover, F, false);
    strut(out, {0, fb + H * 0.9, zm}, {0, fb + 0.15, L / 2 - 0.2}, 0.1, 0.1, cover, F, false);
  }
}

inline double catamaran(MeshBuilder& out, double L, double B, Rnd& r, bool sailing) {
  const double bw = jsMax(1.1, B * 0.26);
  const double hx = B * 0.72 - bw / 2;
  const Rgb hc = r() < 0.5 ? WHITE : pick(r, YACHT_HULLS);
  const double fb = 0.9;
  for (double s : {-1.0, 1.0}) {
    MeshBuilder p;
    hull(p, L, bw, -0.3, fb, YACHT_HULL, hc, std::nullopt, 0, DECK, SMALL_STEPS);
    shift(out, p, s * hx, 0, 0);
  }
  box(out, 0, fb - 0.05, -L * 0.08, hx, 0.12, L * 0.3, DECK, F);
  box(out, 0, fb + 0.55, -L * 0.1, hx * 0.8, 0.5, L * 0.16, WHITE, F);
  box(out, 0, fb + 0.65, -L * 0.1, hx * 0.81, 0.18, L * 0.14, GLASS, F);
  { const Rgb cv = pick(r, CANVAS); const double tack = r() < 0.5 ? 1 : -1; rig(out, r, L, fb + 1.0, L * 0.1, L * 1.35, sailing, cv, tack, 0.09); }
  return fb;
}

/** A sailboat, 6–16 m (sf/moored.ts:~150) */
inline double sailboat(MeshBuilder& out, double L, double B, double seed, bool sailing = false) {
  Rnd r = rnd(seed);
  if (L > 9 && r() < SAIL.cat) return catamaran(out, L, B, r, sailing);
  const double fb = 0.45 + L * 0.035;
  const bool coloured = r() < SAIL.colourHull;
  const Rgb hc = coloured ? pick(r, YACHT_HULLS) : WHITE;
  const Rgb stripe = coloured ? WHITE : pick(r, STRIPES);
  { const bool teak = r() < SAIL.teak; hull(out, L, B, -0.35, fb, YACHT_HULL, hc, stripe, coloured ? 0.08 : 0.14, teak ? TEAK : DECK, SMALL_STEPS); }
  const Rgb cover = pick(r, CANVAS);
  const double zc = -L * 0.02;
  const double hz = L * 0.2;
  { const bool deck = coloured && r() < 0.5; wedge(out, 0, fb + 0.3, zc, B * 0.31, 0.3, hz, 0.14, deck ? DECK : WHITE, F); }
  box(out, 0, fb + 0.32, zc + 0.1, B * 0.31 - 0.07, 0.08, hz * 0.6, GLASS, F);
  if (r() < SAIL.dodger) wedge(out, 0, fb + 0.62, zc - hz - 0.25, B * 0.27, 0.2, 0.32, 0.18, cover, F);
  const double H = L * (SAIL.mast0 + r() * (SAIL.mast1 - SAIL.mast0)) + 0.8;
  const double tack = r() < 0.5 ? 1 : -1;
  rig(out, r, L, fb, L * 0.1, H, sailing, cover, tack);
  if (L > 11 && r() < SAIL.ketch) prism(out, 0, -L * 0.32, fb, fb + H * 0.55, 0.05, 4, SPAR, F);
  return fb;
}

inline double motorYacht(MeshBuilder& out, double L, double B, double seed) {
  Rnd r = rnd(seed);
  const double fb = 0.8 + L * 0.04;
  const bool coloured = r() < 0.45;
  const Rgb hc = coloured ? pick(r, YACHT_HULLS) : WHITE;
  { const Rgb stripe = coloured ? WHITE : pick(r, STRIPES); const bool teak = r() < 0.4; hull(out, L, B, -0.4, fb, YACHT_HULL, hc, stripe, 0.12, teak ? TEAK : DECK, SMALL_STEPS); }
  const Rgb cabin = r() < 0.75 ? WHITE : Rgb{0.92, 0.88, 0.78};
  const double hz = L * 0.22, zc = -L * 0.06, hw = B * 0.38, h = 0.9 + L * 0.02;
  box(out, 0, fb + h / 2, zc, hw, h / 2, hz, cabin, F);
  wedge(out, 0, fb + h * 0.55, zc + hz + 0.45, hw, h * 0.4, 0.5, 0.45, GLASS, F);
  box(out, 0, fb + h * 0.62, zc, hw + 0.02, h * 0.2, hz * 0.85, GLASS, F);
  if (L > 11) {
    const double top = fb + h;
    box(out, 0, top + 0.4, zc - hz * 0.3, hw * 0.85, 0.4, hz * 0.6, cabin, F);
    const Rgb bim = pick(r, CANVAS);
    { const bool c = r() < 0.4; box(out, 0, top + 1.9, zc - hz * 0.3, hw * 0.9, 0.05, hz * 0.65, c ? cabin : bim, F); }
    for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) strut(out, {sx * hw * 0.8, top + 0.8, zc - hz * 0.3 + sz * hz * 0.55}, {sx * hw * 0.8, top + 1.85, zc - hz * 0.3 + sz * hz * 0.6}, 0.04, 0.04, STEEL, F, false);
    if (r() < 0.5) prism(out, 0, zc - hz * 0.3, top + 1.9, top + 3.2, 0.04, 4, SPAR, F);
  } else if (r() < 0.6) { const Rgb c = pick(r, CANVAS); box(out, 0, fb + h + 0.06, zc - hz - 0.6, hw * 0.9, 0.05, 0.9, c, F); }
  return fb;
}

inline double speedboat(MeshBuilder& out, double L, double B, double seed) {
  Rnd r = rnd(seed);
  const double fb = 0.65;
  const bool colouredHull = r() < 0.75;
  const Rgb hc = colouredHull ? pick(r, YACHT_HULLS) : WHITE;
  hull(out, L, B, -0.25, fb, YACHT_HULL, hc, !colouredHull ? pick(r, STRIPES) : WHITE, 0.1, Rgb{0.82, 0.8, 0.74}, SMALL_STEPS);
  wedge(out, 0, fb + 0.28, L * 0.05, B * 0.4, 0.26, 0.25, 0.22, GLASS, F);
  const Rgb seat = r() < 0.5 ? WHITE : Rgb{0.85, 0.75, 0.6};
  box(out, 0, fb + 0.2, -L * 0.15, B * 0.36, 0.2, L * 0.14, seat, F);
  { const bool d = r() < 0.6; box(out, 0, fb + 0.1, -L / 2 - 0.15, 0.22, 0.5, 0.2, d ? Rgb{0.12, 0.12, 0.13} : WHITE, F); }
  return fb;
}

inline double smallFerry(MeshBuilder& out, double L, double B, double seed) {
  Rnd r = rnd(seed);
  const double fb = 1.1;
  const Rgb livery = pick(r, {Rgb{0.1, 0.25, 0.5}, Rgb{0.95, 0.75, 0.15}, Rgb{0.15, 0.45, 0.3}, Rgb{0.65, 0.12, 0.1}, Rgb{0.2, 0.55, 0.7}});
  HullShape hs = YACHT_HULL; hs.bow = L * 0.25; hs.stern = 0.6; hs.sternTip = 0.9;
  { const bool a = r() < 0.5; const bool b = r() < 0.5; hull(out, L, B, -0.6, fb, hs, a ? livery : WHITE, b ? WHITE : livery, 0.3, DECK, 4); }
  const double hz = L * 0.3, zc = -L * 0.05, hw = B / 2 - 0.35;
  box(out, 0, fb + 1.1, zc, hw, 1.1, hz, WHITE, F);
  box(out, 0, fb + 1.3, zc, hw + 0.02, 0.5, hz - 0.3, GLASS, F);
  box(out, 0, fb + 0.35, zc, hw + 0.03, 0.12, hz, livery, F);
  const double top = fb + 2.2;
  railing(out, hw, top, zc - hz, zc + hz, WHITE);
  railing(out, -hw, top, zc - hz, zc + hz, WHITE);
  box(out, 0, top + 0.9, zc + hz * 0.6, hw * 0.6, 0.9, 1.1, WHITE, F);
  box(out, 0, top + 1.1, zc + hz * 0.6 + 0.05, hw * 0.61, 0.35, 1.0, GLASS, F);
  prism(out, 0, zc + hz * 0.6, top + 1.8, top + 3.2, 0.05, 4, SPAR, F);
  return fb;
}

enum class RoofK { gableZ, gableX, shed, flat, barrel, aframe };
inline const RoofK ROOF_KINDS[8] = {RoofK::gableZ, RoofK::gableZ, RoofK::gableX, RoofK::shed, RoofK::shed, RoofK::flat, RoofK::barrel, RoofK::aframe};

inline double storey(MeshBuilder& out, Rnd& r, double hx, double z0, double z1, double y, double h, const Rgb& wall, const Rgb& trim, const Rgb& roofC, RoofK roof) {
  const double zc = (z0 + z1) / 2, hz = (z1 - z0) / 2;
  const double wh = roof == RoofK::aframe ? 0.6 : h;
  box(out, 0, y + wh / 2, zc, hx, wh / 2, hz, wall, F);
  if (roof != RoofK::aframe) {
    const double n = jsMax(1, std::floor((2 * hz) / 2.4));
    const double ww = jsMin(0.75, hz / n * 0.6);
    for (int i = 0; i < n; i++) {
      const double z = z0 + (2 * hz) * ((i + 0.5) / n);
      for (double s : {-1.0, 1.0}) {
        box(out, s * (hx + 0.02), y + h * 0.55, z, 0.03, h * 0.26, ww + 0.08, trim, F);
        box(out, s * (hx + 0.05), y + h * 0.55, z, 0.03, h * 0.21, ww, GLASS, F);
      }
    }
    box(out, 0, y + h * 0.5, z1 + 0.04, hx * 0.72, h * 0.34, 0.04, GLASS, F);
    box(out, hx * 0.45, y + h * 0.42, z1 + 0.07, 0.42, h * 0.42, 0.03, trim, F);
  }
  const double top = y + wh;
  const double rise = jsMin(2.4, hx * (0.45 + r() * 0.4));
  switch (roof) {
    case RoofK::gableZ: gable(out, hx, z0, z1, top, rise, roofC, wall, true); break;
    case RoofK::gableX: gable(out, hx, z0, z1, top, jsMin(2.2, hz * 0.6), roofC, wall, false); break;
    case RoofK::shed: { const double s = r() < 0.5 ? 1 : -1; shed(out, hx, z0, z1, top, rise * 0.7, roofC, wall, s); break; }
    case RoofK::barrel: barrel(out, hx, z0, z1, top, rise * 0.8, roofC, wall); break;
    case RoofK::aframe: {
      const double R = h + 1.4;
      gable(out, hx + 0.3, z0, z1, top - 0.3, R, roofC, wall, true, 0.2);
      panel(out, {{-hx * 0.8, top, z1 + 0.02}, {hx * 0.8, top, z1 + 0.02}, {0, top + R * 0.85, z1 + 0.02}}, GLASS);
      return top + R;
    }
    case RoofK::flat:
      box(out, 0, top + 0.12, zc, hx + 0.25, 0.12, hz + 0.25, roofC, F);
      return top + 0.24;
  }
  return top;
}

inline double houseboat(MeshBuilder& out, double L, double B, double seed) {
  Rnd r = rnd(seed);
  const double fy = HB.fl;
  { const Rgb fc = pick(r, FLOATS); const bool wd = r() < 0.6; hull(out, L, B, -0.6, fy, BOX_HULL, fc, std::nullopt, 0, wd ? WOOD : Rgb{0.62, 0.6, 0.56}, 2); }
  const Rgb wall = pick(r, HOUSE_WALLS);
  Rgb trim = pick(r, TRIMS);
  if (trim[0] == wall[0]) trim = WHITE;
  const Rgb roofC = pick(r, ROOFS);
  const double inset = HB.inset0 + r() * (HB.inset1 - HB.inset0);
  const double hx = B / 2 - inset;
  const double front = L * (0.12 + r() * 0.18);
  const double z0 = -L / 2 + inset * 0.8, z1 = L / 2 - front;
  const bool two = L > 9 && r() < HB.twoStorey;
  const double rk = r();
  RoofK roof = ROOF_KINDS[(size_t)std::floor(rk * 8) % 8];
  if (two && roof == RoofK::aframe) roof = RoofK::gableZ;
  double top;
  if (two) {
    const double lower = storey(out, r, hx, z0, z1, fy, HB.storey, wall, trim, roofC, RoofK::flat);
    const double ux = hx * (0.7 + r() * 0.3);
    const double uz1 = z0 + (z1 - z0) * (0.5 + r() * 0.2);
    const Rgb wall2 = r() < 0.6 ? wall : pick(r, HOUSE_WALLS);
    top = storey(out, r, ux, z0 + 0.2, uz1, lower, HB.storey * 0.92, wall2, trim, roofC, roof == RoofK::flat ? RoofK::shed : roof);
    railing(out, hx, lower, uz1, z1, trim, 0.9);
    railing(out, -hx, lower, uz1, z1, trim, 0.9);
    if (r() < 0.5) planter(out, hx * 0.5, lower, z1 - 0.8, r);
  } else { const double hh = HB.storey + r() * 0.5; top = storey(out, r, hx, z0, z1, fy, hh, wall, trim, roofC, roof); }
  railing(out, 0, fy, L / 2 - 0.3, L / 2 - 0.25, trim, 0.9);
  for (int i = 0, n = 1 + (int)std::floor(r() * 3); i < n; i++) { const double x = (r() - 0.5) * (B - 1.5); const double z = z1 + 0.6 + r() * jsMax(0.2, front - 1.4); planter(out, x, fy, z, r); }
  if (r() < 0.5) { const double x = (r() - 0.5) * B * 0.5; const Rgb c = pick(r, TRIMS); box(out, x, fy + 0.25, z1 + front * 0.5, 0.3, 0.25, 0.3, c, F); }
  if (r() < HB.tower) {
    const double sg = r() < 0.5 ? -1 : 1;
    const double tx = sg * hx * 0.55, tz = z0 + 1.4;
    box(out, tx, top + 0.9, tz, 0.9, 0.9, 0.9, wall, F);
    box(out, tx, top + 1.05, tz, 0.92, 0.35, 0.6, GLASS, F);
    wedge(out, tx, top + 2.25, tz, 1.1, 0.45, 1.1, 1.08, roofC, F);
  } else if (r() < HB.solar && roof != RoofK::barrel) box(out, 0, top + 0.08, (z0 + z1) / 2, hx * 0.5, 0.04, (z1 - z0) * 0.25, {0.12, 0.18, 0.32}, F);
  if (r() < 0.45) prism(out, -hx * 0.6, z0 + 0.8, top - 0.2, top + 1.0, 0.1, 4, DARK, F);
  if (r() < HB.kayak) { const Rgb c = pick(r, {Rgb{0.95, 0.75, 0.1}, Rgb{0.9, 0.3, 0.1}, Rgb{0.15, 0.5, 0.75}, Rgb{0.2, 0.6, 0.3}}); box(out, B / 2 - 0.35, fy + 0.15, (z0 + z1) / 2, 0.28, 0.13, jsMin(2.4, L * 0.25), c, F); }
  if (r() < HB.lights) stringLights(out, {-hx, fy + 2.2, z1}, {hx, fy + 2.2, L / 2 - 0.4}, 5);
  if (r() < 0.25) { const Rgb a = pick(r, TRIMS); const Rgb b = pick(r, HOUSE_WALLS); flag(out, hx, top, z1 - 0.3, 1.6, {a, b}); }
  if (r() < 0.3) { box(out, -B / 2 + 0.6, fy + 0.3, z1 + 0.5, 0.3, 0.3, 0.3, POT, F); box(out, -B / 2 + 0.6, fy + 0.8, z1 + 0.5, 0.45, 0.35, 0.45, PLANT, F); }
  return fy;
}

enum class BayKind { sailboat, motorYacht, speedboat, smallFerry, houseboat };
inline const char* bayKindName(BayKind k) { static const char* n[] = {"sailboat", "motorYacht", "speedboat", "smallFerry", "houseboat"}; return n[(int)k]; }
inline BayKind bayKindOf(double len, double beam, double id) {
  Rnd rr = rnd(id); const double r = rr();
  if (len < 7 && beam < 3) return BayKind::speedboat;
  if (len < 16 && beam < len * 0.42) return r < 0.6 ? BayKind::sailboat : BayKind::motorYacht;
  return BayKind::houseboat;
}
inline const std::map<std::string, Builder>& BAY_MOORED() {
  static const std::map<std::string, Builder> m = {
    {"sailboat", [](MeshBuilder& o, double L, double B, double s) { return sailboat(o, L, B, s); }}, {"motorYacht", motorYacht}, {"speedboat", speedboat}, {"smallFerry", smallFerry}, {"houseboat", houseboat}};
  return m;
}
inline const std::map<std::string, Size> BAY_SIZES = {{"sailboat", {7, 15, 3.4}}, {"motorYacht", {9, 19, 4.2}}, {"speedboat", {5, 8.5, 2.3}}, {"smallFerry", {16, 26, 6.5}}, {"houseboat", {10, 18, 7}}};
}  // namespace sfmoored
}  // namespace geo
