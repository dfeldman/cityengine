// Driving on the left, without a ride: what turns with the side and what must not (geo/traffic/side.hpp). The rides are traffic_flow_test's (sides=1).
//   left_side_test CITY            (in the repo's root: public/ and runtime/)
#include <cstdio>
#include <set>
#include "city_data.hpp"
#include "downtown_furniture.hpp"
#include "ride/ridebin.hpp"
#include "work_vans.hpp"

using namespace geo;
static int failed = 0;
static void expect(bool ok, const std::string& what) { std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str()); failed += !ok; }

/** small round rings of one-way streets: how many run clockwise seen from above, how many the other way (x to the east, z to the north) */
struct Rings { int clock = 0, counter = 0; };
static Rings rings(const ride::RideGraph& g) {
  constexpr double MOST = 260, ROUND = 0.75; Rings r; std::set<ride::Id> done;
  const auto from = [](const ride::RideEdge& e) { return e.onewayBack ? e.b : e.a; }; const auto to = [](const ride::RideEdge& e) { return e.onewayBack ? e.a : e.b; };
  for (const auto& first : g.edgeList) {
    if (!first.oneway || first.foot || done.count(first.id) || first.length > MOST / 2) continue;
    std::vector<const ride::RideEdge*> way{&first}; double length = first.length; const double sign[2] = {1, -1};
    for (double turn : sign) {   // always the exit furthest to one side: the ring itself
      way.resize(1); length = first.length; bool closed = to(first) == from(first);
      while (!closed && length < MOST && way.size() < 24) {
        const auto& last = *way.back(); const auto P = [&](const ride::RideEdge& e, bool end) { auto p = e.points; if (e.onewayBack) std::reverse(p.begin(), p.end()); const size_t n = p.size(); return end ? std::atan2(p[n - 1].x - p[n - 2].x, p[n - 1].z - p[n - 2].z) : std::atan2(p[1].x - p[0].x, p[1].z - p[0].z); };
        const ride::RideEdge* best = nullptr; double most = -9; const auto* n = g.findNode(to(last)); if (!n) break;
        for (ride::Id id : n->edges) if (const auto* e = g.findEdge(id); e && e->oneway && !e->foot && e != &last && from(*e) == n->id) { const double a = turn * std::remainder(P(*e, false) - P(last, true), 2 * M_PI); if (a > most) { most = a; best = e; } }
        if (!best) break; way.push_back(best); length += best->length; closed = to(*best) == from(first);
      }
      if (!closed || length > MOST) continue;
      std::vector<Point> p; for (const auto* e : way) { auto q = e->points; if (e->onewayBack) std::reverse(q.begin(), q.end()); p.insert(p.end(), q.begin(), q.end()); }
      double area = 0; for (size_t i = 0; i < p.size(); i++) { const Point &a = p[i], &b = p[(i + 1) % p.size()]; area += (a.x * b.z - b.x * a.z) / 2; }
      if (std::fabs(area) * 4 * M_PI / (length * length) < ROUND) continue;
      for (const auto* e : way) done.insert(e->id); (area < 0 ? r.clock : r.counter)++; break;
    }
  }
  return r;
}

/** a one-way street of the tiles and the ride edge over it run the same way: how many do, how many do not */
static std::pair<int, int> agree(const ride::RideGraph& g, const std::vector<TileData>& tiles) {
  std::map<double, const PackedEdge*> by; for (const auto& t : tiles) for (const auto& e : t.edges) if (e.oneway && !e.foot) by[e.id] = &e;
  int same = 0, other = 0;
  for (const auto& e : g.edgeList) if (e.oneway && !e.foot) for (const auto& o : e.over) if (auto it = by.find(o.id); it != by.end()) {
    const Flat& p = it->second->points; const size_t n = p.size(); const double s0 = ride::project(e.points, {p[0], p[1]}).s, s1 = ride::project(e.points, {p[n - 2], p[n - 1]}).s; if (std::fabs(s1 - s0) < 3) continue;
    ((s1 > s0) == !e.onewayBack && o.reversed == e.onewayBack ? same : other)++;
  }
  return {same, other};
}

/** every `step`-th tile of the city */
static std::vector<TileData> sideTiles(const std::string& dir, int most) {
  const Json index = Json::parse(cityReadFile(dir + "/index.json")); MapIndexLite idx; idx.zFloor = index["zFloor"].n; idx.tile = index["tile"].n; idx.dict = index["dict"];
  std::vector<TileData> out; const auto& all = index["tiles"].a; const size_t step = std::max<size_t>(1, all.size() / (size_t)most);
  for (size_t i = 0; i < all.size(); i += step) { std::string text; try { text = cityReadFile(dir + "/" + std::to_string((int)all[i]["tx"].n) + "_" + std::to_string((int)all[i]["ty"].n) + ".json"); } catch (const std::exception&) {} if (!text.empty()) out.push_back(adaptTile(Json::parse(text), idx)); }
  return out;
}

int main(int argc, char** argv) {
  tune::apply({}); const std::string city = argc > 1 ? argv[1] : "paris-centre", dir = "public/cities/" + city + "/v3"; fineSignals = true;
  const auto turned = [](bool on) { setenv("TUNE_turned_map_ON", on ? "1" : "0", 1); tune::apply({}); };
  { profile::Traffic t; expect(t.side == 1 && !t.driverRight, "nothing said: keeps right, the wheel on the left"); profile::parse(t, Json::parse(R"({"traffic":{"side":"left","driver":"right"}})")); expect(t.side == -1 && t.driverRight, "left, the wheel on the right");
    profile::Traffic v; profile::parse(v, Json::parse(R"({"traffic":{"side":"left"}})")); expect(v.side == -1 && !v.driverRight, "the wheel does not follow the side of the road by itself"); }
  for (const char* style : {"mastArm", "fr"}) for (double half : {4.0, 7.5}) {   // the lamps of a signal: mirrored, nothing else
    const auto a = signalLamps(std::string(style), half, half * 1.1 + 1.5, 1), b = signalLamps(std::string(style), half, half * 1.1 + 1.5, -1); double off = a.size() == b.size() ? 0 : 9; double arm = 0;
    for (size_t i = 0; i < std::min(a.size(), b.size()); i++) for (size_t k = 0; k < a[i].at.size(); k++) { off = std::max({off, std::fabs(a[i].at[k][0] + b[i].at[k][0]), std::fabs(a[i].at[k][1] - b[i].at[k][1]), std::fabs(a[i].at[k][2] - b[i].at[k][2]), std::fabs(std::sin(a[i].facing + b[i].facing))}); arm = std::max(arm, b[i].at[k][0]); }
    expect(off < 1e-9, std::string("lamps of ") + style + " are the mirrored ones"); (void)arm;
  }
  { const auto r = vans::build(vans::VAN, 2), l = vans::build(vans::VAN, 2, nullptr, -1); double x[2] = {0, 0}; const vans::Van* q[2] = {&r, &l}; for (int k = 0; k < 2; k++) for (const auto& v : q[k]->v) x[k] += v.p[0];
    expect(r.v.size() == l.v.size() && std::fabs(x[0] - x[1]) > 1, "the van's sliding door changes sides"); }
  turned(false); const auto g = ride::loadRide(dir); const auto tiles = sideTiles(dir, 60); turned(true); const auto h = ride::loadRide(dir); const auto tiles2 = sideTiles(dir, 60); turned(false);
  const Rings a = rings(g), b = rings(h); std::printf("     rings of one-way streets: %d clockwise, %d the other way; turned: %d, %d\n", a.clock, a.counter, b.clock, b.counter);
  expect(a.counter > 4 * a.clock && a.counter > 5, "a map for the right: roundabouts run counter-clockwise"); expect(b.clock > 4 * b.counter && b.clock > 5, "MAP_TURNED: roundabouts run clockwise");
  const auto s = agree(g, tiles), t = agree(h, tiles2); std::printf("     one-way streets, tiles and ride graph: %d agree, %d do not; turned: %d, %d\n", s.first, s.second, t.first, t.second);
  expect(s.first > 30 && s.second * 50 < s.first, "tiles and ride graph agree"); expect(t.first == s.first && t.second == s.second, "MAP_TURNED turns both");
  setenv("TUNE_side_DRIVE_SIDE", "-1", 1); tune::apply({}); const auto k = ride::loadRide(dir); const Rings c = rings(k); expect(c.clock == a.clock && c.counter == a.counter, "the side alone turns no street of the map");
  std::printf("%s left_side_test %s\n", failed ? "FAIL" : "PASS", city.c_str()); return failed != 0;
}
