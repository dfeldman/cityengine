// profile/air.hpp — what flies over the city: airliners, light planes, helicopters, balloons, flocks (geo/aircraft.hpp).
// Where single things fly (heliports, a float plane's round, soaring places) is places/sky.hpp. An empty list: nothing of that kind flies.
#pragma once
#include "read.hpp"

namespace geo {
namespace profile {

/** a flock passing over; vee: in a wedge */
struct Flock {
  std::string name;
  int nLo = 1, nHi = 1;
  std::vector<std::array<double, 3>> colour;
  double scale = 1, speed = 11, flap = 3;
  bool vee = false;
};
struct Air {
  using Colours = std::vector<std::array<double, 3>>;
  std::vector<double> jetHeadings;         // degrees; the busy ones stand twice
  std::array<double, 2> jetAlt{500, 1400}, propAlt{300, 650};   // m, from and to
  double propRate = 1;                     // light planes, times the usual number
  bool airship = false;
  Colours jets, props, helicopters, balloons, floatPlanes;      // their colours
  std::vector<Flock> flocks;               // one is drawn at random: a frequent kind stands twice
};

inline void take(const Json& j, const char* k, Air::Colours& out) {
  const Json* v = j.find(k);
  if (!v || v->type != Json::Arr) return;
  out.clear();
  for (const Json& c : v->a) if (c.a.size() == 3) out.push_back({c.a[0].n, c.a[1].n, c.a[2].n});
}
inline void take(const Json& j, const char* k, std::array<double, 2>& out) {
  const Json* v = j.find(k);
  if (v && v->a.size() == 2) out = {v->a[0].n, v->a[1].n};
}
inline void parse(Air& a, const Json& j) {
  const Json& o = j["air"];
  if (const Json* v = o.find("jetHeadings")) { a.jetHeadings.clear(); for (const Json& h : v->a) a.jetHeadings.push_back(h.n); }
  take(o, "jetAlt", a.jetAlt); take(o, "propAlt", a.propAlt); take(o, "propRate", a.propRate); take(o, "airship", a.airship);
  take(o, "jets", a.jets); take(o, "props", a.props); take(o, "helicopters", a.helicopters);
  take(o, "balloons", a.balloons); take(o, "floatPlanes", a.floatPlanes);
  if (const Json* v = o.find("flocks")) a.flocks.clear(), [&] {
    for (const Json& e : v->a) {
      Flock f;
      take(e, "name", f.name); take(e, "colour", f.colour);
      take(e, "scale", f.scale); take(e, "speed", f.speed); take(e, "flap", f.flap); take(e, "vee", f.vee);
      if (e["count"].a.size() == 2) f.nLo = (int)e["count"].a[0].n, f.nHi = (int)e["count"].a[1].n;
      a.flocks.push_back(std::move(f));
    }
  }();
}

}  // namespace profile
}  // namespace geo
