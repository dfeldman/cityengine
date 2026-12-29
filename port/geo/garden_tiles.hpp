// The ground-flats part of src/render/garden.ts GardenTiles (lines 439-524): a formal garden's gravel, lawns and beds filed by tile.
// FLOWER_GARDENS (Musee Rodin roseraie, Bagatelle, Parc Floral de Vincennes; flower_gardens.hpp) turn a bed inside their ring into a lawn / rose bed (garden.ts:447-515);
// hedges, topiary and beds (furniture jobs J5/J6) are not read here.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "json.hpp"
#include "mesh_builder.hpp"
#include "flower_gardens.hpp"

namespace geo {

struct GardenFlat { Ring ring; std::string kind; };  // kind: gravel | lawn | bed

class GardenTiles {
 public:
  // garden.ts:446 `g` = the package's PackedGarden JSON (index.legacy.garden)
  GardenTiles(const Json& g, double tile, const Projection* proj = nullptr, const places::FlowerGardens* flowers = nullptr) {
    const std::vector<rose::FlowerRing> roseRings = rose::flowerRings(proj, flowers);  // garden.ts:447
    // garden.ts:486 a rose garden's own lawns, laid like the plans' over their gravel
    for (const Ring& ring : rose::flowerLawns(proj, flowers)) {
      double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
      for (const P2& p : ring) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
      for (double tz = std::floor(z0 / tile); tz <= std::floor(z1 / tile); tz++)
        for (double tx = std::floor(x0 / tile); tx <= std::floor(x1 / tile); tx++) flats[{(long long)tx, (long long)tz}].push_back({ring, "lawn"});
    }
    int fi = 0;
    for (const Json& f : g["flats"].a) {
      Ring ring;
      for (size_t i = 0; i + 1 < f["ring"].a.size(); i += 2) ring.push_back({f["ring"].a[i].n, f["ring"].a[i + 1].n});
      double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
      for (const P2& p : ring) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
      // garden.ts:495-503 (a bed in a rosarium: its shape says whether it is roses, or a lawn the mapper called a bed)
      const rose::FlatRose fr = rose::flatRose(roseRings, f["kind"].s, ring, x0, z0, x1, z1);
      const std::string kind = fr.has && fr.shape.role != rose::Role::Roses ? "lawn" : f["kind"].s;
      for (double tz = std::floor(z0 / tile); tz <= std::floor(z1 / tile); tz++)
        for (double tx = std::floor(x0 / tile); tx <= std::floor(x1 / tile); tx++) flats[{(long long)tx, (long long)tz}].push_back({ring, kind});
      fi++;
    }
  }
  // garden.ts:522 the gravel, lawns and beds in a tile, in the order they are laid: each over the last
  std::vector<GardenFlat> flatsIn(double tx, double tz) const {
    auto it = flats.find({(long long)tx, (long long)tz});
    std::vector<GardenFlat> out;
    if (it != flats.end()) out = it->second;
    auto ord = [](const std::string& k) { return k == "gravel" ? 0 : k == "lawn" ? 1 : 2; };
    std::stable_sort(out.begin(), out.end(), [&](const GardenFlat& a, const GardenFlat& b) { return ord(a.kind) < ord(b.kind); });
    return out;
  }
 private:
  std::map<std::pair<long long, long long>, std::vector<GardenFlat>> flats;
};

}  // namespace geo
