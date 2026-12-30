// People and parked things on decks: what drawSims (godot/src/ride_port.cpp) asks, CityFreeWorld::standAt, must give the deck's surface within 5 cm.
// On every second bridge with a street of 40 m or more, in both cities: a walker at the edge's own height in its middle; a scooter that has only a place on the map
// (beside_level.hpp gives its height), at the deck's rim; the same scooter beside a street under no deck stays on the ground.
#include <cstdio>
#include <set>
#include "city_data.hpp"
#include "tile_full.hpp"
#include "ride/ridebin.hpp"
#include "ride/roof_slabs.hpp"
#include "beside_level.hpp"
#ifndef ENGINE_REPO
#define ENGINE_REPO "/Users/dfeldman/cityengine"
#endif
using namespace geo;
static int bad = 0;
static void expect(bool ok, const char* what) { if (!ok) { bad++; std::printf("FAIL %s\n", what); } }
int main() {
  { // a deck 6 m up, a street under it, and a street of its own 40 m off
    PackedEdge up, under, flat; up.points = {-30, 0, 30, 0}; up.width = 8; up.bridge = true; up.heights = std::vector<double>{6, 9}; under.points = {0, -30, 0, 30}; under.width = 6; flat.points = {-30, 40, 30, 40}; flat.width = 6;
    const std::vector<PackedEdge> all{up, under, flat}; const auto y = [&](double x, double z) { return beside::at([&](int i, int j) { return i || j ? nullptr : &all; }, 0, 0, x, z); };
    expect(std::fabs(y(20, 5) - (6 + 3 * 50 / 60.)) < 1e-9, "beside the deck: its height there"); expect(std::isnan(y(0, 3)), "where a street runs under the deck: the ground"); expect(std::isnan(y(20, 36)), "beside a street on the ground: the ground"); expect(std::isnan(y(20, 18)), "far from both: the ground");
  }
  for (const char* id : {"san-francisco", "paris-centre"}) {
    CityData cd; TilePrep tp; tp.install(cd, ENGINE_REPO, id); cd.setup(ENGINE_REPO, id); cd.forgets = true; std::set<std::pair<int, int>> have, in; for (auto& t : cd.index["tiles"].a) have.insert({(int)t["tx"].n, (int)t["ty"].n});
    ride::CityFreeWorld w([&](double x, double z) { return cd.heightAt(x, z); }); w.walls(cd); ride::roofSlabs(w, cd); const ride::RideGraph g = ride::loadRide(std::string(ENGINE_REPO) + "/public/cities/" + id + "/v3");
    long feet = 0, feetOff = 0, two = 0, twoOff = 0, low = 0, none = 0, old = 0; int k = 0; double most = 0;
    for (auto& e : g.edgeList) {
      if (!e.bridge || !e.hasHeights || e.tunnel || e.foot || e.length < 40 || k++ % 2) continue; const size_t i = e.points.size() / 2; if (!i) continue; const double x = e.points[i].x, z = e.points[i].z, y = e.heights[i]; const auto [a, b] = cd.tileOf(x, z);
      std::vector<std::pair<int, int>> want; for (int q = -1; q <= 1; q++) for (int p = -1; p <= 1; p++) if (have.count({a + p, b + q}) && in.insert({a + p, b + q}).second) want.push_back({a + p, b + q});
      for (auto& lt : cd.readSome(want, 1)) if (lt.present) { auto ft = ride::makeFreeTile(lt.t); if (ft->key.empty()) ft->key = tileKeyStr(lt.tx, lt.ty); cd.ingestOne(CityData::slimCopy(lt.t), lt.tx, lt.ty, lt.x, lt.z, false); w.add(std::move(ft)); }
      const auto top = [&](double X, double Z, double Y) { return w.floors.at(X, Z, Y, NAN, 1); }; const auto s = top(x, z, y); if (!s.ok || std::fabs(s.y - y) > 0.3 || y < cd.heightAt(x, z) + 1) { none++; continue; }   // (edge and ribbon part, no ribbon, or hardly over the ground)
      feet++; const double f = std::fabs(w.standAt(x, z, y) - s.y); feetOff += f > 0.05; most = std::max(most, f);
      const double dx = x - e.points[i - 1].x, dz = z - e.points[i - 1].z, l = std::hypot(dx, dz), o = e.width / 2 - 0.5; if (l < 1e-6 || o < 0.5) continue; const double X = x - dz / l * o, Z = z + dx / l * o;   // at the rim
      const auto r = top(X, Z, y); if (!r.ok || std::fabs(r.y - y) > 1) continue; const double lv = beside::at([&](int p, int q) -> const std::vector<PackedEdge>* { const auto it = cd.edgesIn.find(tileKeyStr(p, q)); return it == cd.edgesIn.end() ? nullptr : &it->second; }, a, b, X, Z);
      if (std::isnan(lv)) { low++; continue; }   // (a street under it: taken for the ground's)
      two++; const auto o2 = top(X, Z, lv); const double T = cd.heightAt(X, Z), h = o2.ok && std::fabs(lv - y) < 1.5 ? std::min(std::fabs(w.standAt(X, Z, lv) - o2.y), T > o2.y && T < o2.y + 0.35 ? std::fabs(w.standAt(X, Z, lv) - T) : 9) : 9;   // (two decks can overlap at the rim, half a metre apart: on either; ground that lies a little over the deck is stood on)
       twoOff += h > 0.05; if (h > 0.05) std::printf("  %s at %.1f,%.1f: deck %.2f, level %.2f, stands %.2f\n", e.name.c_str(), X, Z, r.y, lv, w.standAt(X, Z, lv)); old += std::fabs(w.standAt(X, Z, T) - r.y) > 0.05;
    }
    std::printf("%s: %ld people on decks, %ld off by over 5 cm (most %.3f m); %ld scooters, %ld off (without a height %ld); %ld with a street under them, %ld bridges left out\n", id, feet, feetOff, most, two, twoOff, old, low, none);
    expect(feet > 5 && feetOff == 0, "people stand on the deck"); expect(two > 3 && twoOff == 0, "a parked scooter stands on the deck");
  }
  std::printf("stand_on_deck_test: %d wrong\n", bad); return bad != 0;
}
