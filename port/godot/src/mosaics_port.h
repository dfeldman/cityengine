// mosaics_port.h — render/street-mosaics.ts StreetMosaics (geo/street_mosaics.hpp) wired as a per-tile layer, the way flags_port.h adds its own.
//   worker thread:  MosaicsBuilder::init(cityData, city) once (Paris only: reads public/landmarks/paris-mosaics.json and port/assets/mosaics/atlas.json); tile(key, tx, tz, out) per tile with a piece ->
//                     mat "mosaics"   the tiles' quads: the atlas texture (tools/mosaics-atlas.mjs), unlit, alpha-cut, fogged by the shaders/street-mosaics.gdshaderinc (zOffset -3 as BJS_ZBIAS)
// Tunables: quality.h `mosaics` (--q.mosaics=0), `mosaicSquare` (?mosaics=N: a multiplier on the share of paved squares that take a piece); env GP_NOMOSAICS=1 off, GP_DEBUG prints a line per tile with pieces.
#pragma once
#include <atomic>
#include <memory>
#include <string>

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;

struct MosaicsBuilder {
  MosaicsBuilder();
  ~MosaicsBuilder();
  void init(const geo::CityData& cd, geo::City& city);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  static std::string atlasKey() { return "mosaics"; }
  static std::string atlasPath() { return "/port/assets/mosaics/atlas.png"; }
  long pieces() const;   // totals over the tiles built so far (the smoke line)
  long tiles() const;
  long halls() const;
  long squares() const;
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp
