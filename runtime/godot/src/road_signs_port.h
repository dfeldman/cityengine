// road_signs_port.h — render/road-signs.ts (geo/road_signs.hpp) wired as a per-tile layer, the way arcades_port.h adds its own.
//   worker thread:  RoadSignsBuilder::init(cityData, city) once; tile(key, tx, tz, out) per tile -> one gp::Part in the tile's TileGround:
//                     mat "roadSign:<catalogue>"  every plate and post of the tile (road-signs.ts: one mesh a tile, one material, renderingGroupId 3)
//                   the catalogue's atlas (runtime/assets/roadsigns/<id>.png, baked from signkit by runtime/tools/road-signs-atlas.mjs) comes as the image "roadSign:<id>"
//   main thread:    GroundMats::get builds the material (ground_port.h: shaders/road-signs.gdshader, the `faces` atlas)
//   dropped with the tile like every part; no main-thread state.
// Tunables: quality.h `roadSigns` (--q.roadSigns=0); env GP_NOROADSIGNS=1 off, GP_DEBUG prints a line per tile with signs.
#pragma once
#include <atomic>
#include <memory>
#include <string>

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;

struct RoadSignsBuilder {
  RoadSignsBuilder();
  ~RoadSignsBuilder();
  void init(const geo::CityData& cd, geo::City& city);
  /** the atlas image the tile's part needs ("" when the builder is off): the caller passes it to need() */
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  /** the atlas file's path under the repo root, and its texture key ("" = no road signs here) */
  std::string atlasPath() const;
  std::string atlasKey() const;
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp
