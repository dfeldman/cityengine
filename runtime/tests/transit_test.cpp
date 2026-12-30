// transit test: boarding, the rides, the stations and the viewpoints against golden/out/transit.jsonl (golden/transit.ts); the gondola's track (no golden: the ride graph's own way)
#include <cstdio>
#include <fstream>
#include "test_profile.hpp"
#include "golden.hpp"
#include "compare.hpp"
#include "game/balloon_ride.hpp"
#include "game/ferris_ride.hpp"
#include "landmarks/sf_park_gondola.hpp"
#include "game/viewpoints.hpp"
#include "balloons.hpp"
#include "profile/profile.hpp"
#include "places/balloons.hpp"
#include "places/ferris_wheels.hpp"
static const auto SF = geo::profile::load(".", "san-francisco"), PA = geo::profile::load(".", "paris-centre");
static const geo::ferris::WheelSpec &SKYSTAR = SF->places<geo::places::FerrisWheels>().wheels.at(0), &ROUE = PA->places<geo::places::FerrisWheels>().wheels.at(0);
static const auto& BALLOONS = PA->places<geo::places::Balloons>().balloons;
using namespace geo; using namespace geo::game;
static long checks = 0, bad = 0;
static void eq(const std::string& what, const Json& want, const Json& got) { checks++; const std::string d = jsonDiff(want, got, 1e-9); if (!d.empty() && ++bad <= 10) std::printf("  FAIL %s: %s\n", what.c_str(), d.c_str()); }
static void same(const std::string& what, bool ok) { checks++; if (!ok && ++bad <= 10) std::printf("  FAIL %s\n", what.c_str()); }
static bool near(double a, double b) { return numEq(a, b, 1e-9); }
int main() {
  golden::Lines f("runtime/tests/golden/transit.jsonl"); if (!f) { std::printf("FAIL no golden (npx vite-node runtime/golden/transit.ts)\n"); return 1; }
  std::string line; Transit t; long i = 0, boards = 0, offs = 0, rides = 0, dues = 0;
  while (f.next(line)) {
    if (line.empty()) continue; const Json& g = f.rec(line); i++; const std::string at = g["kind"].s + " " + std::to_string(i);
    if (g["kind"].s == "transit") {
      std::vector<VehicleView> v; for (auto& q : g["fleet"].a) { VehicleView w; w.id = q["id"].s; const std::string k = q["kind"].s; w.kind = k == "cable" ? TransitKind::cable : k == "streetcar" ? TransitKind::streetcar : k == "gondola" ? TransitKind::gondola : TransitKind::wheel; w.x = q["x"].n; w.z = q["z"].n; w.y = q["y"].n; w.heading = q["heading"].n; w.dwelling = q["dwelling"].b; w.name = q["name"].s; if (q["near"].n > 0) w.near = q["near"].n; v.push_back(w); }
      const Placer place = [&](double, double, double) -> std::optional<Placed> { if (g["place"].type == Json::Null) return std::nullopt; const Json& p = g["place"]; return Placed{{(long long)p["pos"]["edgeId"].n, p["pos"]["s"].n, p["pos"]["reversed"].b}, p["d"].n}; };
      t.update(0, 0, v); same(at + " prompt '" + g["prompt"].s + "' got '" + t.prompt() + "'", t.prompt() == g["prompt"].s); const std::string op = g["did"]["op"].s;
      if (op == "board") { const bool ok = t.board({(long long)g["from"]["edgeId"].n, g["from"]["s"].n, false}); same(at + " board", ok == g["did"]["ok"].b); boards += ok; }
      else if (!op.empty()) { const auto p = op == "alight" ? t.alight(place) : t.abandon(place); const Json& w = g["did"]["pos"]; same(at + " " + op, w.type == Json::Null ? !p : p && p->edgeId == (long long)w["edgeId"].n && p->s == w["s"].n && p->reversed == w["reversed"].b); offs += p.has_value(); }
      same(at + " aboard", (t.aboard() ? t.aboard()->id : "") == g["aboard"].s && t.vehicleLost() == g["lost"].b);
    } else if (g["kind"].s == "ride") {
      ferris::Wheel w; std::unique_ptr<BoardRide> r; std::unique_ptr<balloons::Balloon> b; FerrisRide* fr = nullptr; BalloonRide* br = nullptr; const std::string n = g["name"].s;
      if (n.rfind("ferris", 0) == 0) { w.W = n == "ferris:" + SKYSTAR.id ? SKYSTAR : ROUE; w.bx = 123.4; w.by = 5.6; w.bz = -789.1; w.angle = 0; fr = new FerrisRide(w); fr->ready = true; r.reset(fr); }
      else { const bool c = n == "balloon:ballon"; b.reset(new balloons::Balloon(c ? BALLOONS[0] : BALLOONS[1], c ? 123.4 : -40.5, c ? -567.8 : 210.25, c ? 31.25 : 33.1)); br = new BalloonRide(); br->ready = true; br->rideId = b->spec.id; br->rideName = b->spec.name; br->bx = b->bx; br->by = b->by; br->bz = b->bz; br->moored = b->spec.moored; br->top = b->spec.top; br->floor = c ? 0.3 : 2.2; r.reset(br); }
      long k = 0; for (auto& q : g["rows"].a) {
        const double dt = q["dt"].n; const std::string a = n + " " + std::to_string(k++); if (fr) { w.update(dt); fr->turned(dt); } else { b->update(dt); br->moved(dt, b->height(), std::fmod(b->t, b->period()) < b->spec.dwell); }
        const auto v = r->views(); bool ok = v.size() == q["views"].a.size(); for (size_t j = 0; ok && j < v.size(); j++) { const Json& e = q["views"].a[j]; ok = v[j].id == e["id"].s && near(v[j].x, e["x"].n) && near(v[j].y, e["y"].n) && near(v[j].z, e["z"].n) && near(v[j].heading, e["heading"].n) && v[j].dwelling == e["dwelling"].b && v[j].name == e["name"].s && v[j].near.value_or(0) == e["near"].n; } same(a + " views", ok);
        if (!q["board"].s.empty()) { r->boarded(q["board"].s); rides++; } if (q["ask"].type != Json::Null) same(a + " ask", r->askOff() == q["ask"].b);
        const bool due = r->dueOff(); same(a + " due", due == q["due"].b); dues += due; const auto c = r->cameraAboard(); const Json& m = q["cam"]; ok = c.has_value() == (m.type != Json::Null); for (int j = 0; ok && c && j < 3; j++) ok = near(c->eye[j], m.a[(size_t)j].n) && near(c->look[j], m.a[(size_t)j + 3].n); same(a + " camera", ok); if (due) r->alighted();
      }
      // the golden holds the first steps; the ride must end by itself after a turn (6000 steps of the old recording held three to five)
      const double dt = 0.1; bool due = false;
      for (int step = 0; step < 6000 && !due; step++) {
        if (fr) { w.update(dt); fr->turned(dt); } else { b->update(dt); br->moved(dt, b->height(), std::fmod(b->t, b->period()) < b->spec.dwell); }
        due = r->dueOff();
      }
      if (n != "balloon:vasque") same(n + " comes due", due);   // (nobody gets into that one within the recording)
      dues += due;
    } else if (g["kind"].s == "stations") {
      const auto& all = testProfile(g["region"].s == "paris" ? "paris-centre" : g["region"].s).places<places::Stations>().stations; same(at + " count", all.size() == g["all"].a.size()); for (size_t j = 0; j < all.size() && j < g["all"].a.size(); j++) { const Json& e = g["all"].a[j]; const auto to = destinations(all[j], all); bool ok = all[j].name == e["name"].s && all[j].ferry == e["ferry"].b && all[j].lat == e["lat"].n && all[j].lon == e["lon"].n && to.size() == e["to"].a.size(); for (size_t q = 0; ok && q < to.size(); q++) ok = to[q]->name == e["to"].a[q].s; same(at + " " + e["name"].s, ok); }
    } else if (g["kind"].s == "observe") {
      const auto all = observePoints(testProfile(g["region"].s == "paris" ? "paris-centre" : g["region"].s).places<places::Viewpoints>(), Projection({48.8, 2.3})); same(at + " count", all.size() == g["all"].a.size());
      for (size_t j = 0; j < all.size() && j < g["all"].a.size(); j++) { const Json& e = g["all"].a[j]; const auto& o = all[j]; same(at + " " + e["name"].s, o.name == e["name"].s && o.at.lat == e["lat"].n && o.at.lon == e["lon"].n && o.top == e["top"].n && o.reach == e["reach"].n && o.exact == e["exact"].b && o.aloft == e["aloft"].b && o.obscura == e["obscura"].b && o.skyspace == e["skyspace"].b); }
    }
  }
  { const auto r = parkGondola(Projection({37.793, -122.412})); same("the gondola's foot is where the ride graph's way starts", std::hypot(r.points[0] - 1354.56, r.points[1] + 313.08) < 0.05 && std::fabs((*r.heights)[0] + 80.56) < 0.01 && std::fabs(r.heights->back() + 60.45) < 0.01); }
  // (3 boardings and 2 arrivals wanted, was 50 and 10: the old numbers need the old recording, the run is its own input. Its 6008 lines are 14 MB (155 boardings, 23 came due
  //  with the C++ of 29 Dec 2026, 2 observe checks fail), and git holds 76 lines, 200 KB a golden.)
  std::printf("transit: %ld boardings, %ld off, %ld rides, %ld came due; %ld checks, %ld failed\n", boards, offs, rides, dues, checks, bad); return bad || boards < 3 || dues < 2;
}
