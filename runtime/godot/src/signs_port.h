// signs_port.h — render/signs.ts (geo/signs.hpp) wired as a per-tile layer, the way road_signs_port.h adds its own.
//   worker thread:  SignsBuilder::init(cityData, city) once; setJunctions(rideGraph) once the ride graph is loaded (game.ts:1250 the junctions the rider is
//                   asked about: the corner plaques / street blades and the wayfinding posts); addWalls(key, drawn) after each tile's buildings (city.ts:6956
//                   DRAWN_WALLS: geo::BuildingsEnv::drawn); tile(key, tx, tz, out) per tile -> up to one gp::Part per lettering look in the tile's TileGround:
//                     mat "shopSign:<ink r,g,b>:<c|n>"  boards, blades, plaques, plates and posts tinted by their vertex colour, the lettering as glyph quads over
//                                                       them from the glyph page (runtime/assets/signs/glyphs.png, baked by runtime/tools/sign-glyphs.mjs; geo/sign_letters.hpp)
//                   the glyph page comes as the image "signGlyphs"
//   main thread:    GroundMats::get builds the material (ground_port.h: shaders/port/signs.gdshaderinc); its vertex stage hides a tile's signs past `signRange`
//                   tiles from the camera's tile (signs.ts `range = 2`: the TS builds them only that near) — the tile is in UV2
//   dropped with the tile like every part; no main-thread state.
// Each tile letters its own texts (a fresh geo::signs::Atlases per tile: the cells are only how a quad finds its text, the pixels are glyph quads).
// Not ported: a tile's signs are not rebuilt when a neighbour's walls arrive later (signs.ts stale()), noSign (the
// landmark manifest's sign:false), lookFor (LOOKS_ON is false in the port).
// Tunables: quality.h `shopSigns` (--q.shopSigns=0), `signRange` (tiles), `signLetters` (0 = boards without lettering); env GP_NOSIGNS=1 off,
// GP_DEBUG / GP_SIGNDEBUG print a line per tile with signs.
#pragma once
#include <atomic>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace lmk { struct Output; }
namespace geo { struct CityData; class City; struct DrawnWall; namespace ride { struct RideGraph; } namespace shop_interiors { struct Registry; } namespace poi_fronts { struct Decider; } }

namespace gp {
struct TileGround;

struct SignsBuilder {
  SignsBuilder();
  ~SignsBuilder();
  void init(const geo::CityData& cd, geo::City& city, const std::string& root);
  /** game.ts:1250 the junctions of the ride graph (call once, after loadRide; before it, no corner signs) */
  void setJunctions(const geo::ride::RideGraph& rides);
  /** city.ts:6956 the walls each of a tile's buildings was drawn with (geo::BuildingsEnv::drawn), kept for the last few dozen tiles */
  void addWalls(const std::string& key, std::map<double, std::vector<geo::DrawnWall>>&& drawn);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  /** landmarks.ts:1852 raiseSigns: the signs a placed landmark asked for (MeshBuilder.signs, runtime/geo/landmark_signs.hpp) as panel + glyph quads, up to two parts (one-sided, two-sided)
   *  in the owner tile's TileGround: mat "lmSign:<c|n>:<cut m>", the glyph page "signGlyphsLm". GP_NOLMSIGNS=1 off (landmarks_port.cpp), GP_DEBUG logs a line per landmark. */
  void landmarkSigns(const std::string& name, int tx, int tz, const lmk::Output& lm, TileGround& out);
  bool on() const;
  /** the real places, for the buildings' ground floors (geo::BuildingsEnv::poi, geo/poi_fronts.hpp); null without them (GP_NOPOI=1, no city file) */
  geo::poi_fronts::Decider* decider() const;
  /** signs.ts:633 registerShopFront: where each tile's signed shops go (shop_interiors_port.h; null = nobody wants them); set once, before the first tile */
  void setShopRegistry(geo::shop_interiors::Registry* r);
  /** the glyph page's texture key and its path under the repo root */
  static const char* atlasKey() { return "signGlyphs"; }
  static const char* atlasPath() { return "/runtime/assets/signs/glyphs.png"; }
  /** the landmark signs' glyph page (runtime/tools/sign-glyphs-lm.mjs) */
  /** the shopfronts' page of free fonts (tools/sign-fonts.py) */
  static const char* atlasKeyShop() { return "signGlyphsShop"; }
  static const char* atlasPathShop() { return "/runtime/assets/signs/glyphs-shop.png"; }
  /** the things behind the glass (tools/shop-interiors/near.py) */
  static const char* atlasKeyNear() { return "shopNear"; }
  static const char* atlasPathNear() { return "/runtime/assets/signs/near.webp"; }
  static const char* atlasKeyLm() { return "signGlyphsLm"; }
  static const char* atlasPathLm() { return "/runtime/assets/signs/glyphs-lm.png"; }
  long builtSigns() const;
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp
