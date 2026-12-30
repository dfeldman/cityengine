// places test: every list of single places (geo/places) is read from the city's post-bake files, none is empty, and all of them
// together take no time worth naming. A new kind gets one line in `all`.
//   runtime/tools/test.sh places_test   (from the repo's root)
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "places/bridges.hpp"
#include "places/courts.hpp"
#include "places/golf_courses.hpp"
#include "places/kiosks.hpp"
#include "places/metro_entrances.hpp"
#include "places/mural_quarters.hpp"
#include "places/rail_gaps.hpp"
#include "places/roundabouts.hpp"
#include "places/stairs.hpp"
#include "places/stations.hpp"
#include "places/tours.hpp"
#include "places/night_lights.hpp"
#include "places/calm_beaches.hpp"
#include "places/tunnel_styles.hpp"
#include "places/sky.hpp"
#include "places/wildlife.hpp"
#include "places/dry_hills.hpp"
#include "places/markets.hpp"
#include "places/delivery_crossings.hpp"
#include "places/balloons.hpp"
#include "places/ferris_wheels.hpp"
#include "places/moored_ships.hpp"
#include "places/boat_routes.hpp"
#include "places/street_lamps.hpp"
#include "places/locked_bikes.hpp"
#include "places/hill_houses.hpp"
#include "places/bridge_walks.hpp"
#include "places/map_names.hpp"
#include "places/hand_looks.hpp"
#include "places/old_setts.hpp"
#include "places/park_grounds.hpp"
#include "places/rock_ground.hpp"
#include "places/hand_boats.hpp"
#include "places/square_benches.hpp"
#include "places/street_mosaics.hpp"
#include "places/far_towns.hpp"
#include "places/known_trees.hpp"
#include "places/cliffs.hpp"
#include "places/rowing_lakes.hpp"
#include "places/viewpoints.hpp"
#include "places/ad_quarters.hpp"
#include "places/rocks.hpp"
#include "places/flower_gardens.hpp"
#include "places/front_quarters.hpp"
#include "places/zoo_herds.hpp"
#include "places/shore_gardens.hpp"
#include "places/cemeteries.hpp"
#include "places/entertainers.hpp"
#include "places/foot_low.hpp"
#include "places/setts.hpp"
#include "profile/profile.hpp"
using namespace geo;

static int bad = 0;
static double total = 0;

/** reads one kind, counts its entries, compares with whether the file is there */
template <class T, class Count> void one(const Profile& p, Count count) {
  const auto t0 = std::chrono::steady_clock::now();
  const size_t n = count(p.places<T>());
  const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  total += ms;
  const bool there = p.placeFiles->has(T::KIND);
  if (there != (n > 0)) { bad++; std::printf("FAIL %s %s: file %d, entries %zu\n", p.city.c_str(), T::KIND, there, n); }
  else if (there) std::printf("  %-14s %-18s %5zu entries %.2f ms\n", p.city.c_str(), T::KIND, n, ms);
}

static void all(const Profile& p) {
  one<places::Bridges>(p, [](auto& l) { return l.bridges.size(); });
  one<places::Courts>(p, [](auto& l) { return l.courts.size(); });
  one<places::GolfCourses>(p, [](auto& l) { return l.courses.size(); });
  one<places::Kiosks>(p, [](auto& l) { return l.spots.size(); });
  one<places::MetroEntrances>(p, [](auto& l) { return l.listed.size(); });
  one<places::MuralQuarters>(p, [](auto& l) { return l.quarters.size(); });
  one<places::RailGaps>(p, [](auto& l) { return l.gaps.size(); });
  one<places::Roundabouts>(p, [](auto& l) { return l.roundabouts.size(); });
  one<places::Stairs>(p, [](auto& l) { return l.streets.size(); });
  one<places::Stations>(p, [](auto& l) { return l.stations.size(); });
  one<places::Tours>(p, [](auto& l) { return l.tours.size() + l.sights.size() + l.notes.size(); });
  one<places::AdQuarters>(p, [](auto& l) { return l.quarters.size(); });
  one<places::Rocks>(p, [](auto& l) { return l.hills.size() + l.banks.size(); });
  one<places::FlowerGardens>(p, [](auto& l) { return l.gardens.size(); });
  one<places::FrontQuarters>(p, [](auto& l) { return l.boxes.size(); });
  one<places::ZooHerds>(p, [](auto& l) { return l.herds.size(); });
  one<places::ShoreGardens>(p, [](auto& l) { return l.gardens.size(); });
  one<places::Cemeteries>(p, [](auto& l) { return l.keepOff.size(); });
  one<places::Entertainers>(p, [](auto& l) { return l.hotspots.size(); });
  one<places::FootLow>(p, [](auto& l) { return l.ways.size(); });
  one<places::Setts>(p, [](auto& l) { return l.squares.size(); });
  one<places::NightLights>(p, [](auto& l) { return l.places.size() + l.streets.size(); });
  one<places::CalmBeaches>(p, [](auto& l) { return l.beaches.size(); });
  one<places::TunnelStyles>(p, [](auto& l) { return l.tunnels.size(); });
  one<places::Sky>(p, [](auto& l) { return l.heliports.size() + l.soaring.size() + l.seaRoute.size(); });
  one<places::Wildlife>(p, [](auto& l) { return l.birds.size() + l.cats.size() + l.ponds.size(); });
  one<places::DryHills>(p, [](auto& l) { return l.hills.size(); });
  one<places::Markets>(p, [](auto& l) { return l.markets.size(); });
  one<places::DeliveryCrossings>(p, [](auto& l) { return l.crossings.size(); });
  one<places::Balloons>(p, [](auto& l) { return l.balloons.size(); });
  one<places::FerrisWheels>(p, [](auto& l) { return l.wheels.size(); });
  one<places::MooredShips>(p, [](auto& l) { return l.ships.size(); });
  one<places::BoatRoutes>(p, [](auto& l) { return l.routes.size(); });
  one<places::StreetLamps>(p, [](auto& l) { return l.rules.size(); });
  one<places::LockedBikes>(p, [](auto& l) { return l.quarters.size(); });
  one<places::HillHouses>(p, [](auto& l) { return l.corners.size(); });
  one<places::BridgeWalks>(p, [](auto& l) { return l.walks.size(); });
  one<places::MapNames>(p, [](auto& l) { return l.names.size(); });
  one<places::HandLooks>(p, [](auto& l) { return l.entries.size(); });
  one<places::HandBoats>(p, [](auto& l) { return l.sheets.a.size(); });
  one<places::SquareBenches>(p, [](auto& l) { return l.lists.o.size(); });
  one<places::StreetMosaics>(p, [](auto& l) { return l.data.o.size(); });
  one<places::FarTowns>(p, [](auto& l) { return l.towns.o.size(); });
  one<places::OldSetts>(p, [](auto& l) { return l.ovals.size(); });
  one<places::ParkGrounds>(p, [](auto& l) { return l.boxes.size(); });
  one<places::RockGround>(p, [](auto& l) { return l.chert.size(); });
  one<places::BuildingLabels>(p, [](auto& l) { return l.labels.o.size(); });
  one<places::KnownTrees>(p, [](auto& l) { return l.trees.size(); });
  one<places::Cliffs>(p, [](auto& l) { return l.cliffs.size(); });
  one<places::RowingLakes>(p, [](auto& l) { return l.lakes.size(); });
  one<places::Viewpoints>(p, [](auto& l) { return l.points.size(); });
}

/** a missing, a changed and an outdated file each give a line (profile/stamp.hpp); the real cities give none */
static void stamps() {
  const std::string root = "runtime/build/stamp-test", post = root + "/public/cities/x/post";
  const auto put = [&](const std::string& path, const std::string& text) { std::ofstream(root + "/" + path) << text; };
  std::system(("rm -rf " + root + " && mkdir -p " + post + " " + root + "/runtime/data/regions").c_str());
  put("runtime/data/regions/default.json", "{}");
  put("public/cities/x/post/good.json", "{}");
  put("public/cities/x/post/long.json", "{ }");
  put("public/cities/x/post/old.json", "{}");
  const std::string now = std::to_string(stamp::crcOf("{}")), names = std::to_string(stamp::crcOf("default.json"));
  put("public/cities/x/post/stamp.json", "{\"files\":{\"gone.json\":{\"size\":2},\"long.json\":{\"size\":2},\"good.json\":{\"size\":2,\"from\":{\"runtime/data/regions/default.json\":" + now +
    ",\"runtime/data/regions/\":" + names + ",\"runtime/tools/none.py\":5}},\"old.json\":{\"size\":2,\"from\":{\"runtime/data/regions/default.json\":1}}}}");
  datafs::setRoot(root);
  const auto lines = stamp::faults(root, "x");
  if (lines.size() != 3) { bad++; std::printf("FAIL stamp: %zu lines, not 3\n", lines.size()); for (auto& l : lines) std::printf("  %s\n", l.c_str()); }
  if (stamp::faults(root, "y").size() != 1) { bad++; std::printf("FAIL stamp: a city without a stamp says nothing\n"); }
  datafs::setRoot(".");
  for (const char* city : {"san-francisco", "paris-centre"})
    for (auto& l : stamp::faults(".", city)) { bad++; std::printf("FAIL %s/post/%s\n", city, l.c_str()); }
}

int main() {
  for (const char* city : {"san-francisco", "paris-centre", "sf-mini"}) {
    const ProfilePtr p = profile::load(".", city);
    total = 0;
    all(*p);
    std::printf("%s: %.1f ms\n", city, total);
  }
  if (!profile::none()->places<places::Stairs>().streets.empty()) { bad++; std::printf("FAIL a city without files has places\n"); }
  stamps();
  std::printf(bad ? "places: FAIL\n" : "places: ok\n");
  return bad != 0;
}
