// tour test: the guided tours (data, difficulty, times, the guide, the sights, which names are one thing) and the energy bar against golden/out/tour.jsonl (golden/tour.ts)
//   clang++ -std=c++17 -O1 -ffp-contract=off -Iruntime/base -Iruntime/geo -Iruntime/tests runtime/tests/tour_test.cpp -lz -o runtime/build/tour_test && runtime/build/tour_test
#include <cstdio>
#include <fstream>
#include <memory>
#include "compare.hpp"
#include "../geo/places/tours.hpp"
#include "test_profile.hpp"
#include "sim/energy.hpp"
using namespace geo; using namespace geo::game;
static long checks = 0, bad = 0;
static void same(const std::string& what, bool ok) { checks++; if (!ok && ++bad <= 12) std::printf("  FAIL %s\n", what.c_str()); }
static bool near(double a, double b) { return numEq(a, b, 1e-9); }
int main() {
  std::ifstream f("runtime/golden/out/tour.jsonl"); if (!f) { std::printf("FAIL no golden (npx vite-node runtime/golden/tour.ts)\n"); return 1; }
  std::string line; const CityTours* c = nullptr; double la = 0, lo = 0, k = 0, m = 0; size_t at = 0; long events = 0, hits = 0; ToLocal loc = [&](double lat, double lon) { return TourPt{(lon - lo) * k, (lat - la) * m}; };
  while (std::getline(f, line)) {
    if (line.empty()) continue; const Json g = Json::parse(line); const std::string kind = g["kind"].s;
    if (kind == "city") { c = &testProfile(g["city"].s).places<geo::places::Tours>(); at = 0; la = g["lat"].n; lo = g["lon"].n; k = g["k"].n; m = g["m"].n; same("tours of " + g["city"].s, c->tours.size() == (size_t)g["tours"].n); if (c->tours.size() != (size_t)g["tours"].n) return 1; }
    else if (kind == "tour") {
      const Tour& t = c->tours[at++]; const std::string id = g["id"].s; bool ok = t.id == id && t.name == g["name"].s && t.blurb == g["blurb"].s && t.stops.size() == g["stops"].a.size(); for (size_t i = 0; ok && i < t.stops.size(); i++) { const Json& q = g["stops"].a[i]; ok = t.stops[i].lat == q["lat"].n && t.stops[i].lon == q["lon"].n && t.stops[i].name == q["name"].s && t.stops[i].text == q["text"].s; } same(id + " data (run tours-bake.mjs?)", ok);
      if (g["stats"].type == Json::Null) { same(id + " no stats", !t.stats.ok); continue; } same(id + " difficulty", g["diff"].s == difficultyOf(t.stats)); const double v[3] = {1, 1.25, 2}; for (size_t i = 0; i < 3; i++) { const Json& q = g["took"].a[i]; same(id + " minutes", near(minutesOf(t.stats, v[i]), q.a[0].n) && tourDuration(minutesOf(t.stats, v[i])) == q.a[1].s); }
    } else if (kind == "ride") {
      const Tour& t = c->tours[at - 1]; TourGuide guide(t, loc); CityTours plain = *c; plain.notes.clear(); Sights sights(plain, loc); same(t.id + " count", guide.count() == (int)g["count"].n); std::vector<TourPt> stops; for (auto& s : guide.stops) if (s.n) stops.push_back({s.x, s.z});
      for (auto& r : g["rows"].a) {
        const TourPt p{r["at"]["x"].n, r["at"]["z"].n}; std::optional<double> left; std::optional<TourPt> end; if (r["left"].type == Json::Num) { left = r["left"].n; end = TourPt{r["end"]["x"].n, r["end"]["z"].n}; }
        std::vector<GuideEvent> ev; if (r["skip"].b) { if (auto e = guide.skip()) ev.push_back(*e); } else ev = guide.update(p, left, end); const bool can = r["can"].b; const auto hit = sights.update(p, stops, [can] { return can; }, (long)r["i"].n % 2 == 0);
        const Json& w = r["ev"]; const std::string a = t.id + " " + std::to_string((long)r["i"].n); bool ok = ev.size() == w.a.size(); for (size_t i = 0; ok && i < ev.size(); i++) { const Json& e = w.a[i]; ok = (ev[i].kind == GuideEvent::arrive) == (e["k"].s == "arrive") && ev[i].stop.i == (int)e["i"].n && ev[i].stop.n == (int)e["n"].n && ev[i].stop.revisit == e["r"].b && (ev[i].next ? ev[i].next->i : -1) == (int)e["next"].n && ev[i].skipped == (int)e["skipped"].n; events++; } same(a + " events", ok);
        same(a + " sight", (hit ? hit->name : "") == r["hit"].s); hits += hit.has_value(); if (r["up"].type == Json::Num) { const StopAt* u = guide.upcoming(); same(a + " upcoming", (u ? u->i : -1) == (int)r["up"].n); }
      }
      same(t.id + " ends", guide.done());
    } else if (kind == "same") {
      std::set<std::pair<int, int>> want; for (auto& p : g["pairs"].a) want.insert({(int)p.a[0].n, (int)p.a[1].n}); const auto& n = g["names"].a;
      for (size_t i = 0; i < n.size(); i++) for (size_t j = i + 1; j < n.size(); j++) same("'" + n[i].s + "' and '" + n[j].s + "'", sameThing({n[i].s, "", "", 0, 0}, {n[j].s, "", "", 10, 0}) == (want.count({(int)i, (int)j}) > 0));
    } else if (kind == "energy") { sim::Energy e; for (auto& r : g["rows"].a) { const double a = e.allowed(r.a[0].n); e.spend(a, r.a[1].n); same("energy", near(a, r.a[2].n) && near(e.level, r.a[3].n) && e.bonked == (r.a[4].n > 0)); } }
  }
  std::printf("tour: %ld checks, %ld failed (%ld events, %ld sights)\n", checks, bad, events, hits); return bad || !events || !hits;
}
