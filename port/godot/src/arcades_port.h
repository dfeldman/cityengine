// arcades_port.h — render/arcades.ts + city/arcade-fronts.ts (geo/arcades.hpp) wired as a per-tile layer, the way extras_port.h / layers_port.h add theirs.
//   worker thread:  ArcadesBuilder::init(cityData, city) once; tile(key, tx, tz, out) per tile -> up to two gp::Part's in the tile's TileGround:
//                     mat "cartoonLandmark"  the piers, arches, spandrel, balcony, railing, lanterns and the gallery ceiling (arcades.ts: cartoonMaterial 'cartoonLandmark')
//                     mat "lampGlow"         the lanterns' pools and halos after dark (lamp-glow.ts lampGlowMesh over the lanterns' lights; lamp_port.h)
//   dropped with the tile like every part; no main-thread state.
// Tunables: quality.h `arcades` (--q.arcades=0, both profiles on); env GP_NOARCADES=1 off, GP_DEBUG prints a line per tile with arcades.
#pragma once
#include <atomic>
#include <memory>
#include <string>

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;

struct ArcadesBuilder {
  ArcadesBuilder();
  ~ArcadesBuilder();
  void init(const geo::CityData& cd, geo::City& city);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  void nearParts(const geo::MeshBuilder& m, const std::string& name, TileGround& out);
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp
