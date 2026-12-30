// extras_port.h — water.ts / fountains.ts / cliffs.ts (+ rock-material) wired as per-tile parts, the same way layers_port.h adds the J10 layers.
//   worker thread:  ExtrasBuilder::init(cityData, city, root) once; tile(key, tx, tz, out) per tile -> extra gp::Part's in the tile's TileGround:
//                     mat "rockFace"    cliffs.ts: SF zones with props.cliffs (rock cells, boulders, crags), plain COLOR, rock-material shader
//                     mat "fountain"    fountains.ts: public/landmarks/<city|region>-fountains.json specs by lat/lon (CUSTOM0: r kind, g shimmer), fountains shader
//                     mat "waterFlow" | "waterPool" | "waterSplash"   water.ts: a landmark's out.water features (none are fed yet: see appendWater)
//   main thread:    GroundMats::get(part) builds the materials (ground_port.h); GroundMats::frame sets time / light.
// Tunables: quality.h (cliffs, cliffBlockShare, fountains, fountainTris); env GP_NOEXTRAS=1 all off, GP_NOCLIFFS, GP_NOFOUNTAINS,
//           GP_WATERDEMO=x,z puts the Legion of Honor fountain's water (legion.ts:210-230) at that TS-frame point (debug feed for the water.ts shaders).
#pragma once
#include "landmarks_port.h"
#include <memory>
#include <string>
#include <vector>
#include "../../geo/water_features.hpp"

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;

struct ExtrasBuilder {
  ExtrasBuilder();
  ~ExtrasBuilder();
  /** once, before any tile (GroundBuilder::init) */
  void init(const geo::CityData& cd, geo::City& city, const std::string& root);
  /** one tile's rock, fountains and landmark water, appended to out.parts as packed (not yet meshed) parts */
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  /** water.ts Water.raise for a landmark placed at (x, y, z) turned `rot` (landmarks.ts frame: world = (x + lx cos + lz sin, y + ly, z - lx sin + lz cos)):
   *  appends the three meshes as parts. The landmark builders that push out.water are not ported, so only GP_WATERDEMO calls this. */
  void appendWater(TileGround& out, const std::vector<geo::water::Feature>& features, double x, double y, double z, double rot, const std::string& name, double scale = 1);
  /** a placed landmark's MeshBuilder.water (lmk::Output::water, in the model's own frame, at Output::waterAt): the same meshes Water.raise parents to it */
  void appendLandmarkFountains(TileGround& out, const lmk::Output& lm, const std::string& name);
  void appendLandmarkWater(TileGround& out, const lmk::Output& lm, const std::string& name);
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp
