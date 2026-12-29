// profile/light.hpp — the light of a clear day, the clouds of the week, and the colour and shape of the lamps.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

/** the look of the day; without one (given = false) the hour's own look holds */
struct DayLook {
  bool given = false;
  double sunElevation = 0;                 // degrees
  double fogDensity = 0;
  std::array<double, 3> sun{}, sky{}, ground{}, fog{}, zenith{}, horizon{};
};

struct Light {
  DayLook day;
  std::vector<std::string> days = {"broken", "fair", "cirrus", "broken", "haze", "fair", "cirrus"};   // one kind of cloud per day
  bool warmLamps = false;                  // white street lamps are a good deal yellower
  double pathWarmth = 0.35;                // the same for the lights along garden paths
  std::string pathLight = "hooded-stem";   // or "ring-lens": a slim green post, and a lantern with a cap instead of an acorn globe
};

inline void parse(Light& l, const Json& j) {
  if (const Json& o = j["light"]; o.type == Json::Obj) {
    l.day.given = true;
    take(o, "sunElevation", l.day.sunElevation); take(o, "fogDensity", l.day.fogDensity);
    take(o, "sun", l.day.sun); take(o, "sky", l.day.sky); take(o, "ground", l.day.ground);
    take(o, "fog", l.day.fog); take(o, "zenith", l.day.zenith); take(o, "horizon", l.day.horizon);
  }
  take(j["sky"], "days", l.days);
  const Json& o = j["lamps"];
  take(o, "warm", l.warmLamps); take(o, "pathWarmth", l.pathWarmth); take(o, "pathLight", l.pathLight);
}

}  // namespace profile
}  // namespace geo
