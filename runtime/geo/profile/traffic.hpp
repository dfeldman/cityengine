// profile/traffic.hpp — which cars drive and park here, how they are painted, and how long a delivery may take.
#pragma once
#include "read.hpp"
#include "../traffic/side.hpp"

namespace geo {
namespace profile {

/** a kind of car (carkit's archetype), its weight among all, its livery ("none": a private car) */
struct CarKind { std::string kind; int weight = 0; std::string livery = "none"; };

struct Taxi {
  std::string livery = "taxi";             // carkit's
  std::vector<std::array<double, 3>> paints;   // any colour: one of these; empty: the livery's own
  bool ownModel = true;                    // the yellow cab; else ordinary saloons and estates
  std::array<double, 3> freeSign = {1.0, 0.93, 0.70}, takenSign = {0.62, 0.60, 0.52};
};

struct Traffic {
  double side = 1;                         // "right" 1, "left" -1 (traffic/side.hpp)
  bool driverRight = false;                // "driver": the wheel is on the right ("left": false); of the cars sold there, whatever the side of the road
  double density = 1, parked = 1;          // times the usual number of cars that drive, of cars at the kerb and in car parks
  std::vector<CarKind> mix = {{"sedan", 22}, {"hatchback", 18}, {"suv", 12}, {"van", 7}, {"minivan", 7}, {"sedan", 6, "taxi"}};
  int wagons = 2;                          // of twelve saloons, how many are estates
  int refuseTrucks = 9;                    // of twelve plain lorries, how many are refuse or breakdown trucks
  bool towTrucks = true;
  bool greyDust = false;                   // the dirt of a stone city on the paint (car-wear.gdshaderinc)
  std::array<double, 4> twoWheelers = {3, 2, 1.5, 1.5};   // sim/common.hpp TwoWheelShares
  std::string busLivery = "transit";       // or "ratp"
  int busSkin = 1;
  Taxi taxi;
  double deliveryTime = 1;                 // slower streets: times the usual seconds
  std::string kitchens;                    // restaurants to fetch orders from: a file from the repo's root; "": made up
};

inline void parse(Traffic& t, const Json& j) {
  const Json& o = j["traffic"];
  std::string word = t.side < 0 ? "left" : "right"; take(o, "side", word); t.side = side::sideSign(word);
  word = t.driverRight ? "right" : "left"; take(o, "driver", word); t.driverRight = word == "right";
  take(o, "density", t.density); take(o, "parked", t.parked);
  if (const Json& m = o["mix"]; m.type == Json::Arr) {
    t.mix.clear();
    for (const Json& r : m.a) if (r.a.size() >= 2) t.mix.push_back({r.a[0].s, (int)r.a[1].n, r.a.size() > 2 ? r.a[2].s : "none"});
  }
  const auto whole = [&](const char* k, int& out) { double v = out; take(o, k, v); out = (int)v; };
  whole("wagons", t.wagons); whole("refuseTrucks", t.refuseTrucks); whole("busSkin", t.busSkin);
  take(o, "towTrucks", t.towTrucks); take(o, "greyDust", t.greyDust); take(o, "busLivery", t.busLivery);
  if (const Json& w = o["twoWheelers"]; w.type == Json::Arr && w.a.size() == 4) for (int i = 0; i < 4; i++) t.twoWheelers[i] = w.a[i].n;
  const Json& x = o["taxi"];
  take(x, "livery", t.taxi.livery); take(x, "ownModel", t.taxi.ownModel);
  take(x, "freeSign", t.taxi.freeSign); take(x, "takenSign", t.taxi.takenSign);
  if (const Json& p = x["paints"]; p.type == Json::Arr) for (const Json& c : p.a) if (c.a.size() == 3) t.taxi.paints.push_back({c.a[0].n, c.a[1].n, c.a[2].n});
  take(j["delivery"], "timeFactor", t.deliveryTime);
  take(j["delivery"], "kitchens", t.kitchens);
}

}  // namespace profile
}  // namespace geo
