// houses_port.h — render/paris-houses.ts (geo/mansard_houses.hpp) wired as a per-tile layer, the way arcades_port.h adds its own.
//   worker thread:  HousesBuilder::init(cityData, city) once; tile(key, tx, tz, out) per tile -> one gp::Part in the tile's TileGround:
//                     mat "cartoonLandmark"  the tile's `parishouse` buildings: walls, windows, shutters, doors, roofs, dormers, chimneys, street walls,
//                                            gates and hedges (paris-houses.ts: cartoonMaterial 'cartoonLandmark', renderingGroupId 3)
//   on() tells the generic building loop to leave those buildings out (geo::BuildingsEnv::housesLayer, city.ts:2519 / :6825): set it from on() after init.
// Tunables: quality.h `mansardHouses` (--q.mansardHouses=0, both profiles on); env GP_NOHOUSES=1 off (the generic loop draws them again),
// GP_DEBUG prints a line per tile with houses. Log line RIDE-HOUSES (main.gd, from the stats houses_tiles / houses / houses_tris).
#pragma once
#include <atomic>
#include <memory>
#include <string>

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;

struct HousesBuilder {
  HousesBuilder();
  ~HousesBuilder();
  void init(const geo::CityData& cd, geo::City& city);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  bool on() const;
  long tiles() const;   // tiles with houses built so far
  long houses() const;  // houses drawn
  long tris() const;
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp
