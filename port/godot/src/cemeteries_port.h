// cemeteries_port.h — render/cemeteries.ts (geo/cemeteries.hpp) and render/overhead.ts (geo/overhead.hpp) wired as per-tile layers, the way terraces_port.h adds its own.
//
// CemeteriesBuilder  worker thread: init(cityData, city, root) once (reads public/landmarks/<region>-cemeteries.json: cemeteries.ts cemeteryManifest); tile(key, tx, tz, out) per tile.
//   Each cemetery is laid out ONCE, whole, the first time a tile under its outline is built (geo::cemeteries::layout over the ways of the tiles round it: worldFor), and its parts are
//   bucketed by tile. A tile gets one gp::Part per part kind (chapel, slab, ...): mat "cartoonInst" tag "solid" = ONE MultiMesh of the shared proto mesh, a transform per part (Scale(sx,sy,sz),
//   RotY(h), at the ground under the part less 0.03: cemeteries.ts place()) and INSTANCE_CUSTOM = the part's colour (instColor; the recolour-or-keep lives in the vertex alpha as in the TS shader).
//   The tile streaming replaces the TS's NEAR 450 / FAR 750 / SETTLE_MS: a cemetery is drawn while its tiles are. One re-layout fewer: the TS re-lays out when the street graph grows (version()).
// OverheadBuilder    worker thread: tile(key, tx, tz, out): the tile's electric tram track gets its contact wire and bracket poles (overhead.ts addRails(rails, tileKey)): one gp::Part
//   mat "cartoonStatic" tag "solid" (overhead.ts: cartoonMaterial 'cartoonOverhead', static). Poles keep clear of the tiles' point furniture (city.furnitureNear 1.6);
//   the standalone landmark models (landmarks.standalone()) are not in the list.
// Tunables: quality.h `cemeteries` / `cemeteryRange` (metres, 0 = always drawn; mobile 140: GeometryInstance3D visibility_range_end on the MultiMeshes), `overhead`; env GP_NOCEMETERIES=1 / GP_NOOVERHEAD=1 off.
//   GP_CEMDEBUG=1 prints a line per tile, GP_DEBUG too. One line per cemetery laid out is always printed ([cemeteries] name: n parts, ms).
#pragma once
#include <atomic>
#include <memory>
#include <string>

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;

struct CemeteriesBuilder {
  CemeteriesBuilder();
  ~CemeteriesBuilder();
  void init(const geo::CityData& cd, geo::City& city, const std::string& root);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  long builtCemeteries() const;  // cemeteries laid out so far / parts in them / instances in the tiles built so far (the smoke line)
  long layoutParts() const;
  long builtInstances() const;
  struct Impl;
  std::unique_ptr<Impl> I;
};

struct OverheadBuilder {
  OverheadBuilder();
  ~OverheadBuilder();
  void init(const geo::CityData& cd, geo::City& city);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  long builtRails() const;
  long builtTris() const;
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp
