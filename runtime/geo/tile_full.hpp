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
#include "extra_courts.hpp"
#include "golf.hpp"
#include "prepare.hpp"
#include "front_styles.hpp"
#include "land.hpp"
#include "bank_edge.hpp"
#include "marin_trees.hpp"

namespace geo {

/** render/prepare.ts tilePreparer as game.ts:465 builds it: the city's landmark manifest (else its region's), the park rules, the restyles. Owns what the
 * preparer points into (`manifest`). Call installPreparer BEFORE CityData::load (load applies `prepare` to each tile after adaptTile). */
/** PORT-ONLY. Sausalito's floating homes are mapped as plain buildings (building=yes) out on the water: three-storey stone houses standing in the bay. The small ones of
 * unknown height whose ground is under the sea go to the moored boats instead, where geo/boats.hpp gives them a houseboat of their size. sea: the water's height; north: m from the city's origin */
TUNE(double, AFLOAT_NORTH, 5000); TUNE(double, AFLOAT_UNDER, 0.4); TUNE(double, AFLOAT_MOST, 250);
inline int setAfloat(TileData& t, double sea) {
  int n = 0; auto& B = t.buildings; for (size_t i = 0; i < B.size();) { const PackedBuilding& b = B[i]; bool go = b.baseY && *b.baseY < sea - AFLOAT_UNDER && b.levelsInferred && b.ring.size() >= 6 && b.ring[1] > AFLOAT_NORTH; if (go) { double a = 0; for (size_t k = 0, m = b.ring.size(); k < m; k += 2) a += b.ring[k] * b.ring[(k + 3) % m] - b.ring[(k + 2) % m] * b.ring[k + 1]; go = std::fabs(a) / 2 < AFLOAT_MOST; }
    if (!go) { i++; continue; } PackedBoat q; q.id = Json(b.id); q.ring = b.ring; t.boats.push_back(std::move(q)); B.erase(B.begin() + (long)i); n++; } return n;
}

/** PORT-ONLY. No tree stands on a sports court (the planted woods of the bake run through some). COURT_TREE_CLEAR: metres kept free round it */
TUNE(double, COURT_TREE_CLEAR, 0.8);
inline int clearCourts(TileData& t) {
  if (t.courts.empty()) return 0; auto on = [&](double x, double z) { for (const PackedCourt& q : t.courts) { const double c = std::cos(q.heading), s = std::sin(q.heading), dx = x - q.x, dz = z - q.z; if (q.sport != "playground" && std::fabs(dx * c + dz * s) < q.len / 2 + COURT_TREE_CLEAR && std::fabs(-dx * s + dz * c) < q.wid / 2 + COURT_TREE_CLEAR) return true; } return false; };
  int n = 0; std::vector<double> p, y; const bool hasY = t.plantingY && t.plantingY->size() * 5 >= t.plantings.size(); for (size_t i = 0; i + 4 < t.plantings.size(); i += 5) { if (on(t.plantings[i], t.plantings[i + 1])) { n++; continue; } p.insert(p.end(), t.plantings.begin() + (long)i, t.plantings.begin() + (long)i + 5); if (hasY) y.push_back((*t.plantingY)[i / 5]); }
  if (n) { t.plantings = std::move(p); if (hasY) t.plantingY = std::move(y); } return n;
}

struct TilePrep {
  std::vector<Json> manifest;
  TilePreparer prep;
  bool installed = false;
  bool golfOn = false; golf::Courses golfCourse; std::atomic<long> golfDropped{0};  // game.ts:402 the Presidio golf course (San Francisco): no tree on its mown grass or sand (golf.hpp); GP_NOGOLF=1 kills it
  void install(CityData& cd, const std::string& root, const std::string& cityId) {
    const std::string dir = root + "/public/cities/" + cityId + "/v3/";
    const Json index = Json::parse(cityReadFile(dir + "index.json"));
    const ProfilePtr profile = profile::load(root, cityId);
    loadStyles(root + "/runtime/data/buildings/styles.json");
    loadSpecials(cityReadFile(root + "/data/appearance/specials.json"));
    manifest = landmarkManifest(root + "/public/landmarks", cityId, profile->id);
    park::loadParkRoads(cityReadFile(root + "/runtime/data/roads/park-roads.json"));
    prep.init(manifest, index, *profile, index["tile"].n);
    installed = true;
    golfOn = profile->placeFiles->has("golf-courses") && !(std::getenv("GP_NOGOLF") && *std::getenv("GP_NOGOLF") && std::string(std::getenv("GP_NOGOLF")) != "0");
    if (golfOn) golfCourse = golf::coursesOf(profile->places<places::GolfCourses>(), Projection({index["origin"]["lat"].n, index["origin"]["lon"].n}));
    land::load(root + "/runtime/assets/land/" + cityId + ".txt", index["tile"].n);   // containers, masts (land.hpp)
    const double sea = index["datumMsl"].type == Json::Num ? -index["datumMsl"].n : -1e9;
    const bool haussmann = profile->traits.haussmann, hillHouses = profile->traits.hillHouses, houseboats = profile->modules.has("houseboats"); const double tile = index["tile"].n; const Projection proj({index["origin"]["lat"].n, index["origin"]["lon"].n});
    { const char* e = std::getenv("GP_FRONTS"); FRONTS = !(e && std::string(e) == "0"); }   // richer fronts (front_styles.hpp)
    const auto cite = proj.toLocal(profile->places<places::FrontQuarters>().centre);
    const shoreland::Shore shore = shoreland::fromIndex(index);   // the land over the sea, the trails on the sand (shore_land.hpp)
    cd.prepare = [this, profile, shore, sea, haussmann, hillHouses, houseboats, tile, proj, cite](const TileData& t) { TileData r = prep(t); if (haussmann) front_styles::restyle(r, profile->places<places::FrontQuarters>(), [&](double x, double z) { const auto l = proj.toLatLon({x, z}); return std::make_pair(l.lat, l.lon); }, cite.x, cite.z); extra_courts::add(r, tile, profile->places<places::Courts>(), [&](double la, double lo) { return proj.toLocal({la, lo}); }); clearCourts(r); if (houseboats) setAfloat(r, sea); if (golfOn) { const int d = golf::conformGolf(r, golfCourse); if (d) { golfDropped += d; std::fprintf(stderr, "[golf] %s: %d tree(s) off the Presidio course\n", r.key.c_str(), d); } } shoreland::tile(r, shore); if (hillHouses) marin::trees(r, proj, profile->places<places::HillHouses>()); return r; };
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
  bankedge::tile(c, T); if (c.profile->traits.seaWall) { searim::wall(T, *c.terrain, City::TILE); searim::loosen(bankedge::PIECES); }      // (port: a low wall along drops, bank_edge.hpp; last, so that it sees what stands there already)
  return T;
}

}  // namespace geo
