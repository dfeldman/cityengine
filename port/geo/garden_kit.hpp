// garden_kit.hpp — a planted shore laid by rule, after what makes San Francisco's Japanese Tea Garden good (landmarks/sf_lmt23_tea_layout.hpp, measured 2026-12-23): round its ponds
// (298 m of shore) 40 plants and stones a 100 m2 in the first 2.5 m and 15 in the next 7.5 m, an edge stone each 4.3 m (0.4 to 0.85 high) with a second row behind, moss and mondo
// grass first, then ferns and azaleas, then pines. Here: walk the outline of a whole body of water, lay stones in families, shingle, pads, reeds, then the layers of the style in drifts.
// Everything comes from garden_parts.hpp by kind, style and place. Same place, same garden: seeds are the shore's own coordinates; a tile keeps what stands in it. No engine in here.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>
#include "garden_parts.hpp"
#include "tune.hpp"
namespace geo { namespace garden {
TUNE(double, DENSITY, 1);         // plants and stones, as a share of the rule's; 0: no garden kit at all; small machines 0.5
TUNE(double, NEXT_PLACES, 0);     // 1: also the places of the list that nobody has looked at yet
TUNE(double, STONES, 1);          // the stone families along the water, as a share
TUNE(double, SEE_WATER, 0.9);     // between a path and the water nothing grows higher than this, m
TUNE(double, PATH_CLEAR, 0.45);   // free beside a path, m
TUNE(double, SINK, 0.36);         // of a stone's height that is under the water or the ground
TUNE(double, VEIL, 1.7);          // ... but on half of the shore, where shrubs may stand between, this, m
TUNE(double, VEILED, 0.35);        // that share
TUNE(double, DRY, 0.06);          // the shore is where the ground lies this much under the water, m: a lawn is drawn 2 to 7 cm over the ground, and by a path the ground stands above the water inside the mapped outline
TUNE(double, SHORE_IN, 30);        // how far inside the outline that shore is looked for, m
TUNE(double, LEAN, 0.34);         // the most a tree by the water leans over it
constexpr double STEP = 0.5, REACH = 14;
using RingF = std::vector<double>;
struct Item { int part = 0; double x = 0, y = 0, z = 0, h = 0, spin = 0, lean = 0, leanTo = 0, wide = 1; };   // leanTo: bearing it leans to (atan2(x, z)); y absolute
struct Layer { Kind kind; unsigned where; double d0, d1, per100, drift; bool lowInOpen; };   // d0..d1: metres from the water; drift: length of a run of one part, m; lowInOpen: also where the lawn comes down to the water
struct Rule { unsigned style; double family, big, open, shingle, reeds, pads; std::vector<Layer> layers; };   // family: metres between families of stones; big: size of the lead stone; open, shingle, reeds, pads: share of the shore
inline const Rule& rule(unsigned style) {
  static const Rule J{JAPANESE, 4.2, 0.80, 0.18, 0.16, 0.22, 0.30, {{GROUND, EDGE | BANK, 0.15, 2.5, 26, 5, true}, {FERN, EDGE | BANK, 0.5, 7, 7, 4, false}, {DOME, BANK, 0.9, 3.5, 5, 9, false}, {SHRUB, BANK, 2, 10, 8, 6, false}, {COVER, EDGE | BANK, 0.25, 4, 150, 9, false}, {ROCK, BANK, 1, 8, 3, 5, true}, {ACCENT, BANK, 1.6, 8, 1.2, 9, false}, {TREE, BANK, 7, 13, 0.5, 20, false}}};
  static const Rule E{ENGLISH, 5.0, 0.6, 0.30, 0.14, 0.24, 0.34, {{TREE, BANK, 1.3, 6, 1.6, 18, false}, {SHRUB, EDGE | BANK, 1.2, 10, 17, 6, false}, {FERN, EDGE | BANK, 0.4, 5, 24, 7, false}, {FLOWER, EDGE | BANK, 0.2, 1.8, 13, 4, false}, {GROUND, EDGE | BANK, 0.15, 2.6, 34, 5, true}, {GROUND, BANK, 2.6, 9, 9, 5, false}, {COVER, EDGE | BANK, 0.25, 3.6, 110, 9, false}, {ROCK, BANK, 0.9, 4, 3, 5, false}, {ACCENT, BANK, 3, 8, 0.4, 20, false}}};
  static const Rule W{WOODLAND, 4.6, 0.62, 0.03, 0.10, 0.22, 0.26, {{TREE, BANK, 0.9, 4, 4.0, 14, false}, {TREE, BANK, 5, 13, 0.7, 14, false}, {SHRUB, EDGE | BANK, 0.9, 11, 24, 8, false}, {FERN, EDGE | BANK, 0.3, 9, 38, 8, false}, {FLOWER, EDGE | BANK, 0.3, 3, 8, 5, false}, {GROUND, EDGE | BANK, 0.15, 3, 26, 5, true}, {GROUND, BANK, 3, 10, 9, 5, false}, {SHRUB, BANK, 8, 14, 9, 7, false}, {COVER, EDGE | BANK, 0.25, 6, 95, 9, false}, {ROCK, BANK, 0.9, 6, 4, 5, false}, {ACCENT, BANK, 3, 8, 0.4, 20, false}}};
  static const Rule A{ALPINE, 2.4, 1.05, 0.12, 0.26, 0.10, 0.06, {{ROCK, BANK, 0.8, 9, 14, 4, true}, {GROUND, BANK, 0.4, 9, 20, 4, true}, {SHRUB, BANK, 1.5, 10, 9, 5, false}, {TREE, BANK, 5, 13, 0.4, 18, false}}};
  return style & JAPANESE ? J : style & ALPINE ? A : style & WOODLAND ? W : E;
}
struct Place { const char* city; const char* name; unsigned style; double lat, lon; bool seen; };   // lat, lon: by the water's edge or in the middle; the nearest outline within 60 m is taken. seen: looked at, on
inline const std::vector<Place>& places() {
  static const std::vector<Place> P = {
    {"paris", "Parc Monceau, the Naumachie", ENGLISH, 48.87988, 2.31035, true},
    {"sf", "Botanical Garden, the Waterfowl Pond", WOODLAND, 37.76830, -122.46999, true},
    {"paris", "Buttes-Chaumont, the lake", ENGLISH, 48.87985, 2.38283, false},
    {"paris", "Bagatelle, pond by the Grand Rocher", ENGLISH, 48.87119, 2.24821, false}, {"paris", "Bagatelle, water-lily pond", ENGLISH, 48.87087, 2.24741, false},
    {"paris", "Bagatelle, south pond", ENGLISH, 48.87017, 2.24762, false},
    {"paris", "Albert-Kahn, the Japanese garden", JAPANESE, 48.84162, 2.22853, false}, {"paris", "Albert-Kahn, the marsh", WOODLAND, 48.84178, 2.22667, false},
    {"paris", "Jardin des Plantes, alpine garden pond", ALPINE, 48.84433, 2.35760, false},
    {"paris", "Montsouris, the lake", ENGLISH, 48.82337, 2.33907, false},
    {"paris", "Batignolles, the pond", ENGLISH, 48.88749, 2.31637, false},
    {"paris", "Pre Catelan, stream", WOODLAND, 48.86538, 2.25192, false},
    {"sf", "Botanical Garden, south ponds", WOODLAND, 37.76654, -122.46854, false},
    {"sf", "Stow Lake", WOODLAND, 37.76883, -122.47494, false}, {"sf", "Mallard Lake", WOODLAND, 37.76639, -122.48610, false}, {"sf", "Lily Pond by Fern Dell", WOODLAND, 37.77084, -122.46172, false},
    {"sf", "Alvord Lake", ENGLISH, 37.76913, -122.45449, false}, {"sf", "Metson Lake", WOODLAND, 37.76715, -122.48942, false},
  };
  return P;
}
struct Rnd { uint32_t s; double operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) / 16777216.0; } };
inline Rnd seeded(double x, double z, int k) { uint32_t q = (uint32_t)(int32_t)std::floor(x * 16) * 73856093u ^ (uint32_t)(int32_t)std::floor(z * 16) * 19349663u ^ (uint32_t)k * 83492791u; q = (q ^ (q >> 15)) * 2246822519u; q ^= q >> 13; Rnd r{q | 1u}; r(); return r; }
inline double noise1(double s, double len, double seed) {   // smooth 0..1 along the shore
  const double u = s / len, i = std::floor(u), f = u - i, w = f * f * (3 - 2 * f); const auto v = [&](double k) { return seeded(k * 3.7 + seed, seed * 1.3 - k, 5)(); }; return v(i) + (v(i + 1) - v(i)) * w;
}
struct Water {   // one body: its outline and islands
  std::vector<RingF> rings; double x0 = 1e30, z0 = 1e30, x1 = -1e30, z1 = -1e30;
  void add(const RingF& r) { rings.push_back(r); for (size_t i = 0; i + 1 < r.size(); i += 2) { x0 = std::min(x0, r[i]); x1 = std::max(x1, r[i]); z0 = std::min(z0, r[i + 1]); z1 = std::max(z1, r[i + 1]); } }
  bool wet(double x, double z) const { bool o = false; for (const RingF& r : rings) for (size_t i = 0, j = r.size() - 2; i + 1 < r.size(); j = i, i += 2) if ((r[i + 1] > z) != (r[j + 1] > z) && x < (r[j] - r[i]) * (z - r[i + 1]) / (r[j + 1] - r[i + 1]) + r[i]) o = !o; return o; }
  double off(double x, double z) const { double b = 1e30; for (const RingF& r : rings) for (size_t i = 0, j = r.size() - 2; i + 1 < r.size(); j = i, i += 2) { const double dx = r[i] - r[j], dz = r[i + 1] - r[j + 1], L = dx * dx + dz * dz, t = L > 0 ? std::clamp(((x - r[j]) * dx + (z - r[j + 1]) * dz) / L, 0.0, 1.0) : 0; b = std::min(b, std::hypot(x - r[j] - dx * t, z - r[j + 1] - dz * t)); } return b; }
};
struct Site {   // what the kit asks of the city
  double level = 0;                                              // the water as drawn
  std::function<double(double, double)> ground;
  std::function<bool(double, double, double)> onPath;            // within r (at most 4.4) of a path, a road or a bridge
  std::function<bool(double, double)> keepOff;                   // other water, paving, buildings, a view kept free
  std::function<bool(double, double)> shade;                     // under a tree that the park has already
  double x0 = -1e30, z0 = -1e30, x1 = 1e30, z1 = 1e30;           // the tile
};
struct Count { double shore = 0, landNear = 0, landBack = 0; int near = 0, back = 0, noPath = 0, noPlace = 0, noRoom = 0, noLow = 0;   // land and what stands on it, to 2.5 m and to 10 m from the water; why a plant was not set
  int stones = 0, pads = 0, plants = 0, trees = 0, cover = 0; long tris = 0; double bankLow = 1e9, bankMid = 0, bankHigh = -1e9; };
/** the garden round one body of water */
inline std::vector<Item> lay(const Water& w, unsigned style, const Site& site, Count* count = nullptr) {
  std::vector<Item> out; if (DENSITY <= 0) return out; const Rule& R = rule(style); const auto& T = parts(); Count C; std::vector<double> banks;   struct Spot { double x, z, r; }; std::unordered_map<int64_t, std::vector<Spot>> taken; const auto cell = [](double x, double z) { return ((int64_t)(int32_t)std::floor(x / 2) << 32) ^ (uint32_t)(int32_t)std::floor(z / 2); };
  const auto wet = [&](double x, double z) { return w.wet(x, z) && site.ground(x, z) < site.level - DRY; };   // water to be SEEN: the outline alone puts plants under the lawn
  const auto nearWet = [&](double x, double z, double q) { if (q <= 0) return wet(x, z); for (int i = 0; i < 6; i++) if (wet(x + q * std::cos(i * 1.0472), z + q * std::sin(i * 1.0472))) return true; return wet(x, z); };
  std::vector<Spot> shades; const auto shaded = [&](double x, double z) { for (const Spot& s : shades) if (std::hypot(s.x - x, s.z - z) < s.r) return true; return site.shade && site.shade(x, z); };
  const auto free = [&](double x, double z, double r) { for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) { const auto it = taken.find(cell(x + i * 2, z + j * 2)); if (it != taken.end()) for (const Spot& s : it->second) if (std::hypot(s.x - x, s.z - z) < s.r + r) return false; } return true; };
  const auto put = [&](Item q, double r) { if (T[(size_t)q.part].kind != COVER) taken[cell(q.x, q.z)].push_back({q.x, q.z, r}); if (T[(size_t)q.part].kind == TREE) shades.push_back({q.x, q.z, q.h * 0.36}); if (q.x < site.x0 || q.x >= site.x1 || q.z < site.z0 || q.z >= site.z1) return; const Part& p = T[(size_t)q.part]; (p.kind == ROCK || p.kind == SHINGLE ? C.stones : p.kind == PAD ? C.pads : p.kind == TREE ? C.trees : p.kind == COVER ? C.cover : C.plants)++; C.tris += p.tris; if (p.kind != PAD && p.kind != SHINGLE && p.kind != COVER) { if (nearWet(q.x, q.z, 2.5) || nearWet(q.x, q.z, 1.2)) C.near++; else C.back++; } out.push_back(q); };
  /** a stone bedded at d metres from the water's edge (under 0: in the water) */
  const auto stone = [&](const std::vector<int>& from, double x, double z, double h, Rnd& r, bool touch) {
    if (from.empty()) return; const int p = from[(size_t)(r() * from.size()) % from.size()]; const double rad = h * T[(size_t)p].spread; if (site.onPath(x, z, std::min(4.3, rad + PATH_CLEAR)) || site.keepOff(x, z) || (!touch && !free(x, z, rad * 0.8))) return;
    const bool in = wet(x, z); const double g = site.ground(x, z), base = in ? site.level : std::max(g, site.level - 0.05); if (!in && g > site.level + 0.9 && nearWet(x, z, 0.5)) return;   // (a wall, not a bank)
    put({p, x, base - h * SINK, z, h, r() * 6.2832, 0, 0, 0.95 + 0.35 * r()}, rad * 0.7);
  };
  const std::vector<int> ROCKS = choose(ROCK, style, EDGE), PEBBLES = choose(SHINGLE, style, EDGE), REEDS = choose(REED, style, WATER | EDGE), PADS = choose(PAD, style, WATER);
  for (size_t ri = 0; ri < w.rings.size(); ri++) {
    const RingF& ring = w.rings[ri]; const size_t n = ring.size() / 2; if (n < 3) continue; const double seed = ring[0] * 0.37 + ring[1] * 0.71; double s = 0, nextFamily = 0;
    std::vector<double> len(n); double all = 0; for (size_t i = 0; i < n; i++) { const size_t j = (i + 1) % n; len[i] = std::hypot(ring[j * 2] - ring[i * 2], ring[j * 2 + 1] - ring[i * 2 + 1]); all += len[i]; }
    for (int pass = 0; pass < 2; pass++) {   // stones and trees have the first choice of the ground, the rest grows round them
    size_t i = 0; double before = 0; nextFamily = 0;
    for (s = STEP / 2; s < all; s += STEP) {
      while (i + 1 < n && s > before + len[i]) before += len[i++];
      const size_t j = (i + 1) % n; if (len[i] < 1e-6) continue; const double t = std::min(1.0, (s - before) / len[i]), ax = ring[i * 2], az = ring[i * 2 + 1], ux = (ring[j * 2] - ax) / len[i], uz = (ring[j * 2 + 1] - az) / len[i], px0 = ax + ux * len[i] * t, pz0 = az + uz * len[i] * t, ox = px0, oz = pz0; double px = px0, pz = pz0;
      double nx = uz, nz = -ux; if (w.wet(ox + nx * 0.12, pz + nz * 0.12)) { nx = -nx; nz = -nz; }   // n: to the land
      if (px < site.x0 - REACH - 8 || px > site.x1 + REACH + 8 || pz < site.z0 - REACH - 8 || pz > site.z1 + REACH + 8) { if (s > nextFamily) nextFamily = s + R.family * (0.55 + 0.9 * seeded(px, pz, 1)()); continue; }
      { double in = 0; while (in < SHORE_IN && !wet(px0 - nx * (in + 0.15), pz0 - nz * (in + 0.15))) in += 0.25; if (in >= SHORE_IN) { if (s > nextFamily) nextFamily = s + R.family; continue; } px = px0 - nx * in; pz = pz0 - nz * in; }   // to the shore as seen; seeds stay the outline's
      Rnd r = seeded(px0, pz0, 2); if (!pass && px >= site.x0 && px < site.x1 && pz >= site.z0 && pz < site.z1) { C.shore += STEP; for (const double d : {0.4, 1.25, 2.1, 3.5, 5.0, 6.5, 8.0, 9.5}) { const double lx = px + nx * d, lz = pz + nz * d; if (!nearWet(lx, lz, d * 0.9) && !site.onPath(lx, lz, 0.2) && !site.keepOff(lx, lz)) (d < 2.5 ? C.landNear : C.landBack) += STEP * (d < 2.5 ? 0.833 : 1.5); } banks.push_back(site.ground(px + nx * 0.6, pz + nz * 0.6) - site.level); }
      const bool open = noise1(s, 9, seed) < R.open * 0.82 + 0.06, pebbly = noise1(s, 5, seed + 31) < R.shingle * 0.9 + 0.04, reedy = noise1(s, 6, seed + 67) > 1.0 - R.reeds * 0.95;
      const auto at = [&](double along, double d, double& x, double& z) { x = px + ux * along + nx * d; z = pz + uz * along + nz * d; };
      double x, z;
      if (!pass && s > nextFamily) {   // a family of stones: the lead one half in the water, smaller ones leaning on it, now and then one standing off in the water
        nextFamily = s + R.family * (0.55 + 0.9 * seeded(px0, pz0, 1)()) / std::max(0.2, STONES * std::min(1.0, 0.4 + 0.6 * DENSITY)); const double lead = R.big * (0.7 + 0.65 * r()) * (open ? 0.65 : 1);
        at(0, -0.05 + 0.25 * r(), x, z); stone(ROCKS, x, z, lead, r, true); const int kin = 2 + (int)(r() * 3); double side = r() < 0.5 ? -1 : 1;
        for (int k = 0; k < kin; k++, side = -side) { const double h = std::max(0.2, lead * (0.35 + 0.35 * r())); at(side * (lead * 0.75 + h * 0.5 + 0.35 * k * r()), -0.2 + 0.55 * r(), x, z); stone(ROCKS, x, z, h, r, true); }
        if (r() < 0.3) { at((r() - 0.5) * 1.5, -0.9 - r() * 0.9, x, z); if (wet(x, z)) stone(ROCKS, x, z, lead * 0.6, r, false); }
      }
      if (pass && pebbly) for (double k = 5 * STEP * DENSITY * 2; k > r(); k--) { at((r() - 0.5) * STEP, -0.35 + 0.95 * r() * r() + 0.25 * r(), x, z); const Part& p = T[(size_t)PEBBLES[0]]; stone(PEBBLES, x, z, p.h0 + (p.h1 - p.h0) * r() * r(), r, true); }
      if (pass && reedy && !pebbly && !REEDS.empty()) for (double k = 2.6 * STEP * DENSITY; k > r(); k--) {
        const int p = REEDS[(size_t)(noise1(s, 5, seed + 11) * 1.4 * REEDS.size()) % REEDS.size()]; const Part& P = T[(size_t)p]; at((r() - 0.5) * STEP, P.where & WATER ? 0.1 - 0.95 * r() : -0.1 + 0.5 * r(), x, z);
        const double h = P.h0 + (P.h1 - P.h0) * r(); if (site.onPath(x, z, 1.2) || site.keepOff(x, z) || !free(x, z, 0.09)) continue; put({p, x, std::max(site.level - 0.04, wet(x, z) ? -1e9 : site.ground(x, z) - 0.03), z, h, r() * 6.2832, 0, 0, 1}, 0.09);
      }
      if (pass && !PADS.empty() && noise1(s, 7, seed + 93) > 1.0 - R.pads * 0.95) for (double k = 2.4 * STEP * DENSITY; k > r(); k--) {   // rafts of pads, thin towards the middle
        const double d = 0.9 + 3.6 * r() * r() + 0.5 * r(); at((r() - 0.5) * 1.2, -d, x, z); if (!wet(x, z) || !wet(x + 0.4, z) || !wet(x - 0.4, z) || !wet(x, z + 0.4) || !wet(x, z - 0.4) || site.onPath(x, z, 0.6)) continue; const int p = PADS[0]; const Part& P = T[(size_t)p]; const double b = P.h0 + (P.h1 - P.h0) * r(); if (!free(x, z, b * 0.42)) continue;
        put({p, x, site.level + 0.012 + 0.012 * r(), z, b, r() * 6.2832, 0, 0, 1}, b * 0.42);
      }
      for (size_t li = 0; li < R.layers.size(); li++) { const Layer& L = R.layers[li]; if ((open && !L.lowInOpen) || (L.kind == TREE || L.kind == ACCENT) == (pass == 1)) continue; Rnd q = seeded(px0, pz0, 100 + (int)li);
        const bool mass = L.kind == TREE || L.kind == SHRUB || L.kind == FERN; const double th = noise1(s, mass ? 11 : 8, seed + 200 + li * 17), thick = mass ? 0.12 + 1.85 * std::clamp((th - 0.25) / 0.5, 0.0, 1.0) : 0.45 + 1.1 * th;   // some stretches fuller than others; what has mass stands in groups with gaps
        for (double k = L.per100 / 100 * STEP * (L.d1 - L.d0) * DENSITY * thick; k > 0; k--) { if (k < 1 && q() > k) break;
          const double d = L.d0 + (L.d1 - L.d0) * q(); at((q() - 0.5) * STEP, d, x, z); const double off = d; if (nearWet(x, z, std::min(L.d0, d) * 0.8)) continue;
          const bool byPath = L.kind != TREE && site.onPath(x, z, 4.2); const double most = byPath ? (noise1(s, 11, seed + 401) < VEILED ? VEIL : SEE_WATER) : 1e9; const unsigned where = off < 1 ? EDGE : BANK;
          std::vector<int> can = choose(L.kind, style, where, most, shaded(x, z) ? SHADE : SUN); if (can.empty()) can = choose(L.kind, style, where, most); if (can.empty()) { C.noPath += byPath; continue; }
          const double cx = std::floor(x / L.drift + 0.5 * noise1(z, 6, seed)), cz = std::floor(z / L.drift + 0.5 * noise1(x, 6, seed)); int p = can[0]; { double best = -1; for (const int c : can) { const double v = std::pow(seeded(cx * 5.1 + seed, cz * 5.3, 300 + (int)li * 64 + c)(), 1 / std::max(0.01, T[(size_t)c].weight)); if (v > best) { best = v; p = c; } } } const Part& P = T[(size_t)p];   // a drift: neighbours are the same, whatever else the light or the path rules out
          double h = P.h0 + (P.h1 - P.h0) * std::pow(q(), 1.3); h = std::min(h, most);
          const double foot = P.kind == TREE ? 0.5 : h * P.spread, room = P.kind == TREE ? 1.6 : P.kind == ACCENT ? 1.0 : foot * 0.42; if (site.onPath(x, z, std::min(4.3, foot * (P.kind == TREE ? 1 : 0.55) + PATH_CLEAR * (P.kind == COVER || P.kind == GROUND ? 0.35 : 1)))) { C.noPath++; continue; } if (site.keepOff(x, z)) { C.noPlace++; continue; }
          if (P.kind == ROCK) { stone({p}, x, z, h, q, false); continue; } if (P.kind != COVER && !free(x, z, room)) { C.noRoom++; continue; } const double g = site.ground(x, z); if (g < site.level - 0.15) { C.noLow++; continue; }
          Item it{p, x, g - 0.03, z, h, q() * 6.2832, 0, 0, P.kind == COVER ? 1.1 + 0.5 * q() : 1.0 + 0.3 * q()}; if (P.kind == TREE && off < 5) { it.lean = LEAN * (0.5 + 0.5 * q()); it.leanTo = std::atan2(-nx, -nz) + (q() - 0.5) * 0.7; it.y -= 0.12; } else if ((P.kind == SHRUB || P.kind == FERN) && off < 1.6) { it.lean = 0.06 + 0.16 * q(); it.leanTo = std::atan2(-nx, -nz); } else if (P.kind == ACCENT) { it.lean = 0.04 + 0.05 * q(); it.leanTo = std::atan2(-nx, -nz); }
          put(it, room);
        } }
    } }
  }
  if (count) { if (!banks.empty()) { std::sort(banks.begin(), banks.end()); C.bankLow = banks.front(); C.bankMid = banks[banks.size() / 2]; C.bankHigh = banks.back(); } *count = C; }
  return out;
}
/** scale, turn, lean, stand: a column-major 4 x 4 as veg/trees.hpp composeY makes them */
inline void matrix(const Item& q, double k, float* m) {
  const double c = std::cos(q.spin), s = std::sin(q.spin), w = k * q.wide; double X[3] = {c * w, 0, -s * w}, Y[3] = {0, k, 0}, Z[3] = {s * w, 0, c * w};
  if (q.lean != 0) { const double ax = std::cos(q.leanTo), az = -std::sin(q.leanTo), C = std::cos(q.lean), S = std::sin(q.lean);   // about the level axis across the lean
    for (double* v : {X, Y, Z}) { const double d = (v[0] * ax + v[2] * az) * (1 - C), a = v[0], b = v[1], e = v[2]; v[0] = a * C - az * b * S + ax * d; v[1] = b * C + (az * a - ax * e) * S; v[2] = e * C + ax * b * S + az * d; } }
  const float M[16] = {(float)X[0], (float)X[1], (float)X[2], 0, (float)Y[0], (float)Y[1], (float)Y[2], 0, (float)Z[0], (float)Z[1], (float)Z[2], 0, (float)q.x, (float)q.y, (float)q.z, 1}; std::copy(M, M + 16, m);
}
} }
