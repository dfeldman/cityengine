// geo::veg park planting — the raised-deck half of src/city/park-planting.ts: deckPlantings (plantParks over one synthetic park area with no
// edges), deckRow, singleForm, DECK_PLANTING and the helpers they read (valueNoise, lattice, mulberry, clumping, weighted, SegGrid). The bake-time
// plantParks over a whole package is NOT here (its result is baked into tile.plantings). Golden: runtime/golden/deck-plantings.ts, tests/deck_plantings_test.cpp.
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "trees.hpp"

namespace geo {
namespace veg {
namespace park_planting {

constexpr int TILE_TREES = 380;              // park-planting.ts:71
constexpr double MAX_DENSITY = 0.0078;       // :72
constexpr double SMALL_PARK_M2 = 10000;      // :78
constexpr double SMALL_PARK_MAX_DENSITY = 0.02;
constexpr double HUGE_AREA_SPAN = 40000;     // :84
constexpr double EDGE_BAND = 22, EDGE_BOOST = 0.55;  // :188
constexpr double PLANT_TILE = 200;           // tiles.ts:25 TILE
inline double capFor(double size) { return size < SMALL_PARK_M2 ? SMALL_PARK_MAX_DENSITY : MAX_DENSITY; }

struct XZp { double x, z; };
struct ParkSpecies { std::string form; double weight; double h[2]; };
struct ParkSpot { double density, clump; std::vector<ParkSpecies> species; };
// a deck's rule is constant over the deck (DECK_PLANTING, singleForm): the spot itself stands in for the ParkRule closure
inline ParkSpot DECK_PLANTING() {  // :469
  return {MAX_DENSITY, 0.1, {{"oak", 4, {8, 13}}, {"cypress", 2, {11, 17}}, {"olive", 2, {5, 8}}, {"laurel", 2, {6, 10}}, {"queen", 1, {7, 11}}}};
}
inline ParkSpot singleForm(const std::string& form, double h0, double h1) { return {MAX_DENSITY, 0.1, {{form, 1, {h0, h1}}}}; }  // :467

inline uint32_t u32(double v) { return (uint32_t)toInt32(v); }
// :367 lattice
inline double lattice(double x, double z, int32_t seed) {
  uint32_t h = (uint32_t)imul(toInt32(x), 0x27d4eb2d) ^ (uint32_t)imul(toInt32(z), 0x165667b1) ^ (uint32_t)seed;
  h = (uint32_t)imul((double)(int32_t)(h ^ (h >> 15)), (double)(int32_t)0x85ebca6b);
  return (double)(h ^ (h >> 13)) / 4294967296.0;
}
// :353 valueNoise
inline double valueNoise(double x, double z, int32_t seed) {
  const double xi = std::floor(x), zi = std::floor(z), fx = x - xi, fz = z - zi;
  const double sx = fx * fx * (3 - 2 * fx), sz = fz * fz * (3 - 2 * fz);
  const double a = lattice(xi, zi, seed), b = lattice(xi + 1, zi, seed), c = lattice(xi, zi + 1, seed), d = lattice(xi + 1, zi + 1, seed);
  return (a + (b - a) * sx) * (1 - sz) + (c + (d - c) * sx) * sz;
}
// :373 mulberry
struct Mulberry {
  uint32_t a;
  explicit Mulberry(int32_t seed) : a((uint32_t)seed) {}
  double operator()() {
    a = a + 0x6d2b79f5u;
    uint32_t t = a;
    t = (uint32_t)imul((double)(int32_t)(t ^ (t >> 15)), (double)(int32_t)(t | 1));
    t ^= t + (uint32_t)imul((double)(int32_t)(t ^ (t >> 7)), (double)(int32_t)(t | 61));
    return (double)(t ^ (t >> 14)) / 4294967296.0;
  }
};
// :203 clumping
inline double clumping(double x, double z, double clump, int32_t seed) {
  if (clump <= 0) return 1;
  const double big = valueNoise(x / 80, z / 80, seed);
  const double fine = valueNoise(x / 26, z / 26, seed ^ 0x5bd1e995);
  auto spread = [](double v) { return jsMax(0, jsMin(1, (v - 0.5) * 1.8 + 0.5)); };
  const double b = spread(big);
  if (b < 0.34 * clump) return 0;
  const double n = 0.65 * b + 0.35 * spread(fine);
  return jsMax(0, 1 - clump + clump * 2.4 * n);
}
// :234 weighted
inline const ParkSpecies& weighted(const std::vector<ParkSpecies>& species, double u) {
  double total = 0;
  for (const ParkSpecies& s : species) total += s.weight;
  double acc = u * total;
  for (const ParkSpecies& s : species) { acc -= s.weight; if (acc <= 0) return s; }
  return species.back();
}
// :330 inside (even-odd)
inline bool inside(const std::vector<XZp>& ring, double x, double z) {
  bool hit = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const XZp& a = ring[i]; const XZp& b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit;
  }
  return hit;
}
// :303 SegGrid.distance with no holes: every segment a 32 m cell away is past EDGE_BAND, so the min over all segments capped at EDGE_BAND is the same
inline double edgeDistance(const std::vector<XZp>& r, double x, double z) {
  double best = EDGE_BAND;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    const double s0 = r[j].x, s1 = r[j].z, dx = r[i].x - s0, dz = r[i].z - s1;
    double L2 = dx * dx + dz * dz; if (L2 == 0) L2 = 1;
    const double t = jsMax(0, jsMin(1, ((x - s0) * dx + (z - s1) * dz) / L2));
    best = jsMin(best, jsHypot({x - (s0 + dx * t), z - (s1 + dz * t)}));
  }
  return best;
}
inline double ringArea(const std::vector<XZp>& ring) {  // :346
  double a = 0;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) a += ring[j].x * ring[i].z - ring[i].x * ring[j].z;
  return std::fabs(a / 2);
}

// :91 plantParks over ONE park area, no holes, no edges (all deckPlantings hands it): the green/blocked indices and the carriageways drop out
inline std::vector<Planting> plantOnePark(const std::vector<XZp>& ring, const ParkSpot& spot, int32_t seed) {
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const XZp& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const double size = ringArea(ring);
  if (!(size >= 200) || x1 - x0 > HUGE_AREA_SPAN || z1 - z0 > HUGE_AREA_SPAN) return {};
  std::vector<std::pair<std::string, std::vector<Planting>>> perTile;  // a JS Map: insertion order
  Mulberry r(seed ^ imul(0 + 1, (double)(int32_t)0x85ebca6b));
  const double peak = jsMax(1e-5, jsMin(capFor(size), spot.density) * 2.2);  // :221 peakDensity (the rule is constant)
  const double step = 1 / std::sqrt(jsMax(1e-6, peak)), cell = step * step;
  for (double z = z0 + r() * step; z < z1; z += step) {
    for (double x = x0 + r() * step; x < x1; x += step) {
      const double px = x + (r() - 0.5) * step * 0.9;
      const double pz = z + (r() - 0.5) * step * 0.9;
      if (!inside(ring, px, pz)) continue;
      if (!(spot.density > 0) || spot.species.empty()) continue;
      double f = clumping(px, pz, spot.clump, seed);
      const double d = edgeDistance(ring, px, pz);
      if (d < EDGE_BAND) f *= 1 + EDGE_BOOST * (1 - d / EDGE_BAND);
      if (r() > jsMin(capFor(size), spot.density) * f * cell) continue;
      const ParkSpecies& sp = weighted(spot.species, r());
      Planting p; p.x = px; p.z = pz;
      p.height = sp.h[0] + r() * (sp.h[1] - sp.h[0]);
      p.spin = r() * 6.28; p.park = true; p.form = formCode(sp.form);
      const std::string key = std::to_string((long)std::floor(px / PLANT_TILE)) + "," + std::to_string((long)std::floor(pz / PLANT_TILE));
      size_t k = 0; while (k < perTile.size() && perTile[k].first != key) k++;
      if (k == perTile.size()) perTile.push_back({key, {}});
      perTile[k].second.push_back(p);
    }
  }
  std::vector<Planting> out;
  for (auto& kv : perTile) {
    const auto& list = kv.second;
    if ((int)list.size() <= TILE_TREES) { out.insert(out.end(), list.begin(), list.end()); continue; }
    const double keep = (double)TILE_TREES / list.size();
    double acc = 0;
    for (const Planting& p : list) { acc += keep; if (acc >= 1) { acc -= 1; out.push_back(p); } }
  }
  return out;
}

// :414 deckRow
inline std::vector<Planting> deckRow(const std::vector<XZp>& ring, double y, double keepOff, double spacing, const ParkSpot& spot) {
  double mx = 0, mz = 0;
  for (const XZp& p : ring) { mx += p.x; mz += p.z; }
  mx /= ring.size(); mz /= ring.size();
  double sxx = 0, szz = 0, sxz = 0;
  for (const XZp& p : ring) { const double dx = p.x - mx, dz = p.z - mz; sxx += dx * dx; szz += dz * dz; sxz += dx * dz; }
  const double t = 0.5 * jsAtan2(2 * sxz, sxx - szz);
  const double c = jsCos(t), sn = jsSin(t);
  double u0 = INFINITY, u1 = -INFINITY, v0 = INFINITY, v1 = -INFINITY;
  for (const XZp& p : ring) {
    const double u = (p.x - mx) * c + (p.z - mz) * sn, v = -(p.x - mx) * sn + (p.z - mz) * c;
    u0 = jsMin(u0, u); u1 = jsMax(u1, u); v0 = jsMin(v0, v); v1 = jsMax(v1, v);
  }
  Mulberry r(toInt32(jsRound(mx * 7 + mz * 13)) ^ 0x7ee5);
  std::vector<Planting> out;
  const double nu = jsMax(1, std::floor((u1 - u0) / spacing)), nv = jsMax(1, std::floor((v1 - v0) / spacing));
  for (double iv = 0; iv < nv; iv++) {
    for (double iu = 0; iu < nu; iu++) {
      const double u = u0 + ((iu + 0.5 + (r() - 0.5) * 0.4) * (u1 - u0)) / nu;
      const double v = v0 + ((iv + 0.5 + (r() - 0.5) * 0.2) * (v1 - v0)) / nv;
      const double px = mx + u * c - v * sn, pz = mz + u * sn + v * c;
      if (!inside(ring, px, pz) || edgeDistance(ring, px, pz) < jsMin(keepOff, 0.4)) continue;
      if (spot.species.empty()) continue;
      const ParkSpecies& sp = weighted(spot.species, r());
      Planting p; p.x = px; p.z = pz; p.y = y;
      p.height = sp.h[0] + r() * (sp.h[1] - sp.h[0]); p.spin = r() * 6.28; p.park = true; p.form = formCode(sp.form);
      out.push_back(p);
    }
  }
  return out;
}

// :398 deckPlantings(ring, y, keepOff = 6.5, rule = DECK_PLANTING, spacing)
inline std::vector<Planting> deckPlantings(const std::vector<XZp>& ring, double y, double keepOff = 6.5, const ParkSpot& spot = DECK_PLANTING(), double spacing = 0) {
  if (ring.size() < 3) return {};
  if (spacing != 0 && !std::isnan(spacing)) return deckRow(ring, y, keepOff, spacing, spot);
  std::vector<XZp> packed;  // package.ts:517 packPoints, then unpackPoints: centimetres
  for (const XZp& p : ring) packed.push_back({jsRound(p.x * 100) / 100, jsRound(p.z * 100) / 100});
  std::vector<Planting> out;
  for (Planting& p : plantOnePark(packed, spot, (int32_t)0x5ca1eb1e)) if (edgeDistance(ring, p.x, p.z) > keepOff) { p.y = y; out.push_back(p); }
  return out;
}

}  // namespace park_planting
}  // namespace veg
}  // namespace geo
