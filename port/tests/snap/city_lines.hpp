// snap/city_lines.hpp — the lines of what a city is as a whole: its merged region, light, tours, viewpoints, ads, traffic rules, crowd settings, ride graph.
#pragma once
#include "../../geo/places/tours.hpp"
#include "../test_profile.hpp"
#include "../../geo/game/viewpoints.hpp"
#include "hash.hpp"

namespace snap {

inline void put(Hash& h, const geo::daylight::V3& v) { h << v.x << v.y << v.z; }

/** the merged region, a line a key, so that a difference names the field */
inline void regionLines(Lines& L, const geo::Json& region) {
  for (const auto& kv : region.o) {
    Hash h;
    const std::string s = kv.second.dump();
    h << s;
    L.add("region:" + kv.first, (long long)s.size(), h);
  }
}

inline void lightLines(Lines& L, const std::string& city) {
  const char* names[] = {"dawn", "day", "dusk", "night"};
  for (int t = 0; t < 4; t++) {
    const geo::daylight::State s = geo::daylight::ride(geo::profile::load(".", city)->light.day, (geo::daylight::TimeOfDay)t);
    Hash h;
    for (const auto* v : {&s.d.sun, &s.d.sunColour, &s.d.skyColour, &s.d.groundColour, &s.d.fogColour, &s.d.zenith, &s.d.horizon}) put(h, *v);
    h << s.d.fogDensity << s.NIGHT << s.OVERCAST;
    L.add(std::string("daylight:") + names[t], 1, h);
  }
}

inline void tourLines(Lines& L, const std::string& city) {
  const geo::ProfilePtr profile = geo::profile::load(ENGINE_REPO, city);   // (holds the list as long as we read it)
  const geo::game::CityTours& c = profile->places<geo::places::Tours>();
  for (const auto& t : c.tours) {
    Hash h;
    h << t.id << t.name << t.blurb << t.stats.km << t.stats.climb << t.stats.descent << t.stats.steepest;
    for (const auto& s : t.stops) h << s.lat << s.lon << s.name << s.text;
    L.add("tour:" + t.id, (long long)t.stops.size(), h);
  }
  Hash h;
  for (const auto* v : {&c.sights, &c.notes})
    for (const auto& s : *v) h << s.lat << s.lon << s.name << s.text << s.meta;
  L.add("tour-sights", (long long)(c.sights.size() + c.notes.size()), h);
}

inline void viewpointLines(Lines& L, const geo::places::Viewpoints& list, const geo::Projection& pr) {
  for (const auto& o : geo::game::observePoints(list, pr)) {
    Hash h;
    h << o.name << o.at.lat << o.at.lon << o.top << o.reach << o.exact << o.aloft << o.obscura << o.skyspace << o.x << o.z << geo::game::offerText(o, false);
    L.add("viewpoint:" + o.name, 1, h);
  }
}

/** the traffic's rules on every street of the ride graph: density by place, closed and car-free streets, taxis, parking bays */
inline void trafficLines(Lines& L, const geo::CityData& cd, const std::string& root, const std::string& region, const geo::ride::RideGraph& g) {
  geo::sim::TrafficOptions o;
  gp::rules::fill(o, cd);
  Hash zone, taxis, bays, free, closed, factor, graph;
  for (const auto& e : g.edgeList) {
    graph << e.id << e.kind << e.name << e.width << e.oneway << e.bridge << e.tunnel << e.foot;
    for (const auto& p : e.points) graph << p.x << p.z;
    if (e.points.empty()) continue;
    const geo::Point m = gp::rules::middle(e);
    zone << o.zoneFactor(m);
    taxis << o.taxis(m);
    bays << o.bayLeft(e);
    free << o.carFree(e);
    closed << o.closed(e);
    factor << o.edgeFactor(e);
  }
  const long long n = (long long)g.edgeList.size();
  L.add("ride-graph", n, graph);
  L.add("traffic:zone-factor", n, zone);
  L.add("traffic:taxis", n, taxis);
  L.add("traffic:parking-bays", n, bays);
  L.add("traffic:car-free", n, free);
  L.add("traffic:closed", n, closed);
  L.add("traffic:edge-factor", n, factor);
}

inline void crowdLines(Lines& L, const geo::sim::Crowd& c) {
  Hash h;
  h << c.density << c.cycling << c.longDecks << c.G.dogShare << c.G.chairShare << c.G.pramShare << c.G.skateShare << c.G.runSpread;
  h << *c.G.tops << *c.G.bottoms;
  L.add("crowd-settings", 1, h);
}

/** the plan of the street ads of the whole city */
template <class Plan> void adLines(Lines& L, const Plan& p) {
  Hash h;
  h << p.city << p.whole;
  for (const auto& a : p.ads) h << a.id;
  for (const auto& s : p.spots) h << s.x << s.z << s.family << s.wear << s.column;
  L.add("ad-plan", (long long)p.spots.size(), h);
}

/** the coarse ground past the tiles */
inline void terrainLine(Lines& L, geo::CityData& cd) {
  Hash h;
  long long n = 0;
  for (int x = -8000; x <= 8000; x += 500)
    for (int z = -8000; z <= 8000; z += 500, n++) h << cd.heightAt(x + 0.5, z + 0.5);
  L.add("terrain-samples", n, h);
}

}  // namespace snap
