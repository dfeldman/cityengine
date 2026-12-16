// tile_full.hpp — the whole tile, in City.buildSteps order (city.ts:3889-4912), as ONE entry point for every caller:
//   prepare (render/prepare.ts tilePreparer, game.ts:465: applied to each tile as it arrives, before City.ingest) -> installPreparer()
//   ground, areas, water, roads, markings, walks, courts, retaining walls, bridges (J1-J3, J8, J9)  -> buildTile (city_roads.hpp)
//   street furniture S10-S17 (one merged `street:k` mesh)                                              -> furnitureS10S11/S12/S13/S16S17
// The J10 quays / bridge-structures sections live in their own headers and are added to buildTile by the quays agent; callers get them here for free.
// Tile building is NOT thread safe (geo globals MODEL_MEMO / RIGID / INSTANCES / setWallGround): exactly one builder at a time, asserted by TileBuildGuard.
#pragma once
#include <atomic>
#include <fstream>
#include <memory>
#include <stdexcept>
#include "city_clutter.hpp"
#include "city_data.hpp"
#include "city_roads.hpp"
#include "garden_plant.hpp"
#include "golf.hpp"
#include "prepare.hpp"

namespace geo {

/** render/prepare.ts tilePreparer as game.ts:465 builds it: the city's landmark manifest (else its region's), the park rules, the restyles. Owns what the
 * preparer points into (`manifest`). Call installPreparer BEFORE CityData::load (load applies `prepare` to each tile after adaptTile). */
struct TilePrep {
  std::vector<Json> manifest;
  TilePreparer prep;
  bool installed = false;
  bool golfOn = false; golf::Course golfCourse; std::atomic<long> golfDropped{0};  // game.ts:402 the Presidio golf course (San Francisco): no tree on its mown grass or sand (golf.hpp); GP_NOGOLF=1 kills it
  void install(CityData& cd, const std::string& root, const std::string& cityId) {
    const std::string dir = root + "/public/cities/" + cityId + "/v3/";
    const Json index = Json::parse(cityReadFile(dir + "index.json"));
    const Json regions = Json::parse(cityReadFile(root + "/src/city/regions.json"));
    loadStyles(root + "/src/city/styles.json");
    loadSpecials(cityReadFile(root + "/data/appearance/specials.json"));
    manifest = landmarkManifest(root + "/public/landmarks", cityId, index["region"].type == Json::Str ? index["region"].s : "");
    park::loadParkRoads(cityReadFile(root + "/src/city/park-roads.json"));
    prep.init(manifest, index, regions, index["tile"].n);
    installed = true;
    golfOn = index["region"].type == Json::Str && index["region"].s == "san-francisco" && !(std::getenv("GP_NOGOLF") && *std::getenv("GP_NOGOLF") && std::string(std::getenv("GP_NOGOLF")) != "0");
    if (golfOn) golfCourse = golf::inGolfCourse(Projection({index["origin"]["lat"].n, index["origin"]["lon"].n}));
    cd.prepare = [this](const TileData& t) { TileData r = prep(t); if (golfOn) { const int d = golf::conformGolf(r, golfCourse); if (d) { golfDropped += d; std::fprintf(stderr, "[golf] %s: %d tree(s) off the Presidio course\n", r.key.c_str(), d); } } return r; };
  }
};

/** one tile builder at a time (the geo model/instance globals are not thread safe): a second concurrent entry throws instead of corrupting them */
struct TileBuildGuard {
  static std::atomic<int>& inside() { static std::atomic<int> n{0}; return n; }
  TileBuildGuard() {
    if (inside().fetch_add(1) != 0) { inside().fetch_sub(1); throw std::logic_error("tile build re-entered: exactly one tile build worker is allowed (geo globals are not thread safe)"); }
  }
  ~TileBuildGuard() { inside().fetch_sub(1); }
  TileBuildGuard(const TileBuildGuard&) = delete;
  TileBuildGuard& operator=(const TileBuildGuard&) = delete;
};

/** buildSteps for tile `k` of an ingested City: sections J1-J9 into the returned TileBuild, then the furniture (S10-S17) into `F` (the caller keeps `F`
 * alive while it reads INSTANCES[&F.furniture]); the merged `street:k` mesh is pushed by the furniture sections into T.meshes. */
inline TileBuild buildTileFull(City& c, const std::string& k, FurnitureOut& F, std::string* furnitureError = nullptr) {
  TileBuildGuard guard;
  TileBuild T = buildTile(c, k);
  try {
    furnitureS10S11(c, T, F);
    furnitureS12(c, T, F);
    furnitureS13(c, T, F);
    furnitureS16S17(c, T, F);
  } catch (const std::exception& e) {
    if (!furnitureError) throw;
    *furnitureError = e.what();  // the ground sections stand without their street mesh (a caller that can draw the rest)
  }
  return T;
}

}  // namespace geo
