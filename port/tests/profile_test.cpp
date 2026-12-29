// The city profile (geo/profile/): the defaults in the structs are those of data/regions/default.json, unknown fields do no harm,
// a city without a file is drawn as the default region, and both cities say what the game relies on.
//   profile_test        (from the repository root, after port/tools/postbake.py all city_profile)
#include <tuple>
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
  const auto kinds = [](const profile::FurnitureSet& s) {
    return std::tie(s.metro, s.busStop, s.tramStop, s.fountain, s.kiosk, s.column, s.postbox, s.billboard, s.callBox, s.bikeShare, s.bikeColour,
                    s.street, s.market, s.bench, s.cornerBarrier, s.paradeStreet, s.wallLamp, s.treePit, s.cabinet);
  };
  const auto rates = [](const profile::FurnitureSet& s) {
    return std::tie(s.callBoxFill, s.stopSigns, s.bikeParking, s.motoParking, s.kioskByMetro, s.benchEvery, s.squareBenches, s.cabinetKerb, s.wildPosters);
  };
  expect(kinds(a.furnitureSet) == kinds(b.furnitureSet) && rates(a.furnitureSet) == rates(b.furnitureSet), "default furniture set");
  expect(a.traffic.side == 1 && b.traffic.side == 1, "default driving side");
  expect(a.traffic.density == b.traffic.density && a.traffic.parked == b.traffic.parked && a.people.warmShare == b.people.warmShare, "default densities and warm clothes");
  expect(a.water.riverDrop == b.water.riverDrop && a.water.lowerQuays == b.water.lowerQuays, "default water");
  expect(a.buildings.awnings == b.buildings.awnings && a.buildings.historic == b.buildings.historic, "default buildings");
  const auto &r = a.buildings.roofscape, &s = b.buildings.roofscape;
  expect(r.chimneys == s.chimneys && r.dormers == s.dormers && r.waterTanks == s.waterTanks && r.pots == s.pots, "default roofscape");
  expect(a.park.minPieceM2 == b.park.minPieceM2 && a.park.maxRoadWidth == b.park.maxRoadWidth && a.park.maxTrailWidth == b.park.maxTrailWidth && a.park.pavements == b.park.pavements && a.park.keepFurniture == b.park.keepFurniture, "default park");
}

static void sameStreetLife() {
  const Profile a, b = profile::parse(Json::parse(text("port/data/regions/default.json")));
  expect(!b.light.day.given && a.light.days == b.light.days && a.light.warmLamps == b.light.warmLamps && a.light.pathWarmth == b.light.pathWarmth && a.light.pathLight == b.light.pathLight, "default light");
  const auto &p = a.people, &q = b.people;
  expect(p.density == q.density && p.cycling == q.cycling && p.wardrobe == q.wardrobe && p.helmets == q.helmets && p.carry == q.carry && p.raincoats == q.raincoats && p.buskers == q.buskers && p.acts == q.acts, "default people");
  expect(a.bike.frame == b.bike.frame && a.bike.guard == b.bike.guard && a.bike.letters == b.bike.letters && a.bike.basket == b.bike.basket && a.bike.name == b.bike.name, "default bicycle");
  const auto &t = a.traffic, &u = b.traffic;
  bool mix = t.mix.size() == u.mix.size();
  for (size_t i = 0; mix && i < t.mix.size(); i++) mix = t.mix[i].kind == u.mix[i].kind && t.mix[i].weight == u.mix[i].weight && t.mix[i].livery == u.mix[i].livery;
  expect(mix && t.wagons == u.wagons && t.refuseTrucks == u.refuseTrucks && t.towTrucks == u.towTrucks && t.greyDust == u.greyDust && t.twoWheelers == u.twoWheelers && t.busLivery == u.busLivery, "default traffic");
  expect(t.busSkin == u.busSkin && t.taxi.livery == u.taxi.livery && t.taxi.ownModel == u.taxi.ownModel && t.taxi.freeSign == u.taxi.freeSign && t.deliveryTime == u.deliveryTime && a.sound.bank == b.sound.bank, "default taxis, deliveries, sound");
  const auto &x = a.surface, &y = b.surface;
  expect(x.setts == y.setts && x.stoneSquares == y.stoneSquares && x.stabilisedPaths == y.stabilisedPaths && x.cliffFaces == y.cliffFaces && x.bedEdge == y.bedEdge && x.fences == y.fences, "surface");
  expect(x.mendBanks == y.mendBanks && x.closeBanks == y.closeBanks && x.edgeBanks == y.edgeBanks && x.bankStone == y.bankStone && x.oneDeck == y.oneDeck && x.footStyles == y.footStyles && x.longDecks == y.longDecks, "banks and bridges");
  expect(a.buildings.graded == b.buildings.graded && a.buildings.fireEscapes == b.buildings.fireEscapes && a.buildings.doors == b.buildings.doors && a.buildings.historic == b.buildings.historic, "facade");
  expect(a.transit.stock == b.transit.stock && a.transit.tram == b.transit.tram && a.nature.wildlife == b.nature.wildlife && a.nature.boats == b.nature.boats && a.sound.water == b.sound.water && a.sound.ocean == b.sound.ocean, "transit, wildlife, boats, sound");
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
  expect(paris->furnitureSet.metro == "guimard" && paris->furnitureSet.kioskByMetro && paris->furniture.terraces && paris->water.lowerQuays.size() > 5, "Paris: furniture and quays");
  expect(!paris->ground.tweaks.empty() && !paris->ground.modelWalks.empty() && paris->buildings.historic == "marais" && paris->buildings.palettes.count("parismodern"), "Paris: ground and houses");
  const ProfilePtr sf = profile::load(".", "san-francisco");
  expect(profile::isSanFranciscoLook(*sf) && sf->traits.seaWall && !sf->traits.quays && sf->modules.has("golf") && !sf->modules.has("chess"), "San Francisco: head, traits, modules");
  expect(sf->roads.signals == "mastArm" && sf->signs.road && sf->signs.road->catalogue == "us" && sf->furniture.hydrantPaint && sf->furniture.hydrantPaint->tops.size() == 4, "San Francisco: signals, signs, hydrants");
  expect(!sf->shops.districts.empty() && sf->shops.districts[0].language == "zh" && sf->shops.districts[0].ring.size() == 6 && sf->buildings.historic == "victorian", "San Francisco: Chinatown and houses");
  expect(profile::load(".", "cite-mini")->city == "paris-centre", "a test map has its big city's profile");
}

int main() {
  defaults(); sameStreetLife(); strangeFiles(); cities();
  std::printf("%s: %d checks, %d bad\n", bad ? "FAIL" : "ok", n, bad);
  return bad ? 1 : 0;
}
