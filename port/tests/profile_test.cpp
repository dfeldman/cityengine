// The city profile (geo/profile/): the defaults in the structs are those of data/regions/default.json, unknown fields do no harm,
// a city without a file is drawn as the default region, and both cities say what the game relies on.
//   profile_test        (from the repository root, after port/tools/postbake.py all city_profile)
#include <cstdio>
#include <fstream>
#include <sstream>
#include "profile/legacy.hpp"
using namespace geo;

static int bad = 0, n = 0;
static void expect(bool ok, const char* what) { n++; if (!ok) { bad++; std::printf("FAIL %s\n", what); } }
static std::string text(const std::string& path) { std::ifstream f(path); std::stringstream s; s << f.rdbuf(); return s.str(); }

static void defaults() {
  const Profile a, b = profile::parse(Json::parse(text("port/data/regions/default.json")));
  expect(!text("port/data/regions/default.json").empty(), "default.json is there");
  expect(a.roads.paint == b.roads.paint && a.roads.crossings == b.roads.crossings && a.roads.centreLine == b.roads.centreLine && a.roads.signals == b.roads.signals, "default roads");
  expect(a.signs.streets == b.signs.streets && a.signs.road.has_value() == b.signs.road.has_value() && a.signs.plateFill == b.signs.plateFill && a.signs.plateText == b.signs.plateText, "default signs");
  const auto &f = a.furniture, &g = b.furniture;
  expect(f.lampPosts == g.lampPosts && f.boulevardLamps == g.boulevardLamps && f.wallLamps == g.wallLamps && f.benches == g.benches && f.terraces == g.terraces && f.clutter == g.clutter && f.hydrants == g.hydrants && f.bollards.has_value() == g.bollards.has_value(), "default furniture");
  const auto &p = a.pointFurniture, &q = b.pointFurniture;
  expect(p.metro == q.metro && p.fountain == q.fountain && p.kiosk == q.kiosk && p.bikeColour == q.bikeColour && p.busStop == q.busStop && p.callBox == q.callBox && p.bikeShare == q.bikeShare, "default point furniture");
  expect(a.water.riverDrop == b.water.riverDrop && a.water.lowerQuays == b.water.lowerQuays, "default water");
  expect(a.buildings.awnings == b.buildings.awnings && a.buildings.historic == b.buildings.historic, "default buildings");
  const auto &r = a.buildings.roofscape, &s = b.buildings.roofscape;
  expect(r.chimneys == s.chimneys && r.dormers == s.dormers && r.waterTanks == s.waterTanks && r.pots == s.pots, "default roofscape");
  expect(a.park.minPieceM2 == b.park.minPieceM2 && a.park.maxRoadWidth == b.park.maxRoadWidth && a.park.maxTrailWidth == b.park.maxTrailWidth && a.park.pavements == b.park.pavements && a.park.keepFurniture == b.park.keepFurniture, "default park");
}

static void strangeFiles() {
  const Profile p = profile::parse(Json::parse(R"({"id": "x", "nobodyKnowsThis": {"a": [1, 2]}, "traits": ["quays", "castles"], "riverDrop": 3, "awnings": "many", "roadSigns": null})"));
  expect(p.id == "x" && p.traits.quays && !p.traits.haussmann && p.water.riverDrop == 3, "unknown fields and traits are passed over");
  expect(p.buildings.awnings == Profile().buildings.awnings, "a value of the wrong kind leaves the default");
  const ProfilePtr none = profile::load(".", "no-such-city");
  expect(none && none->id == "default" && none->buildings.palettes.empty(), "a city without a file is the default region");
}

static void cities() {
  const ProfilePtr paris = profile::load(".", "paris-centre"), again = profile::load(".", "paris-centre");
  expect(paris == again, "the file is read once");
  expect(profile::isParisLook(*paris) && paris->traits.quays && paris->traits.haussmann && paris->locale.language == "fr" && !paris->locale.imperial, "Paris: head and traits");
  expect(paris->pointFurniture.metro == "guimard" && paris->pointFurniture.kioskByMetro && paris->furniture.terraces && paris->water.lowerQuays.size() > 5, "Paris: furniture and quays");
  expect(!paris->ground.tweaks.empty() && !paris->ground.modelWalks.empty() && paris->buildings.historic == "marais" && paris->buildings.palettes.count("parismodern"), "Paris: ground and houses");
  const ProfilePtr sf = profile::load(".", "san-francisco");
  expect(profile::isSanFranciscoLook(*sf) && sf->traits.seaWall && !sf->traits.quays && sf->modules.has("golf") && !sf->modules.has("chess"), "San Francisco: head, traits, modules");
  expect(sf->roads.signals == "mastArm" && sf->signs.road && sf->signs.road->catalogue == "us" && sf->furniture.hydrantPaint && sf->furniture.hydrantPaint->tops.size() == 4, "San Francisco: signals, signs, hydrants");
  expect(!sf->shops.districts.empty() && sf->shops.districts[0].language == "zh" && sf->shops.districts[0].ring.size() == 6 && sf->buildings.historic == "victorian", "San Francisco: Chinatown and houses");
  expect(profile::load(".", "cite-mini")->city == "paris-centre", "a test map has its big city's profile");
}

int main() {
  defaults(); strangeFiles(); cities();
  std::printf("%s: %d checks, %d bad\n", bad ? "FAIL" : "ok", n, bad);
  return bad ? 1 : 0;
}
