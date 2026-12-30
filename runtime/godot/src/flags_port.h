// flags_port.h — render/flags.ts flagsLayer (geo/flags.hpp) wired as a per-tile layer, the way terraces_port.h / arcades_port.h add theirs.
//   worker thread:  FlagsBuilder::init(cityData, city) once (reads public/flags/<city>.json and <city>-placed.json); tile(key, tx, tz, out) per tile with poles ->
//                     mat "cartoonStatic" tag "solid"   the poles and their gilt balls (flags.ts: cartoonMaterial 'cartoonStatic')
//                     mat "flags"                        the cloth: the atlas texture, unlit, both faces (flags.ts flagMaterial), blown by shaders/flags-port.gdshaderinc
//   the atlas is runtime/assets/flags/atlas.png (tools/flags-atlas.mjs), asked for with the tile's parts (atlasKey / atlasPath).
// Tunables: quality.h `flags` (--q.flags=0), `flagSegs` (cloth segments of a flag; streamers get half as many again), `flagWind` (the gust sway, metres at full wind; 0 = the TS's still cloth);
//           env GP_NOFLAGS=1 off, GP_DEBUG prints a line per tile with poles.
#pragma once
#include <atomic>
#include <memory>
#include <string>

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;

struct FlagsBuilder {
  FlagsBuilder();
  ~FlagsBuilder();
  void init(const geo::CityData& cd, geo::City& city);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  static std::string atlasKey() { return "flags"; }
  static std::string atlasPath() { return "/runtime/assets/flags/atlas.png"; }
  long poles() const;     // totals over the tiles built so far (the smoke line)
  long flags() const;
  long streamers() const;
  long poleCount() const;  // poles loaded for the city
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp
