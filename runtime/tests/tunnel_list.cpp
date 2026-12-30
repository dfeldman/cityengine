// tunnel_list — every street tunnel a rider can enter, with what the game knows of it: ENGINE_REPO=$PWD runtime/build/tunnel_list CITY [all]
// One line a tunnel (edges that meet and are tunnels): length, bore (m of it flagged), who draws it, ribbon (share of it that lies on a tunnel of
// post/surfaces.bin), deep (share where the ground is over head height), the highest ground over its floor, its middle, its name.
#include <cstdio>
#include <map>
#include <set>
#include "city_data.hpp"
#include "ride/ridebin.hpp"
#include "ride/route.hpp"
using namespace geo;

int main(int argc, char** argv) {
  if (argc < 2) return 0;
  const std::string repo = std::getenv("ENGINE_REPO"), city = argv[1], v3 = repo + "/public/cities/" + city + "/v3";
  CityData cd; cd.setup(repo, city); cd.forgets = true;
  std::set<std::pair<int, int>> have, in; for (auto& t : cd.index["tiles"].a) have.insert({(int)t["tx"].n, (int)t["ty"].n});
  const surfaces::Surfaces tubes(surfaces::open(v3), surfaces::Kind::Tunnel);
  const ride::RideGraph g = ride::loadRide(v3); std::map<ride::Id, std::vector<const ride::RideEdge*>> at; std::set<ride::Id> seen;
  int edges = 0, foot = 0, cars = 0, rideable = 0, bores = 0;
  const auto can = [&](const ride::RideEdge& e) { return (e.tunnel || e.bore) && !e.foot && !e.noBike && !ride::carsOnly(e); };
  for (const auto& e : g.edgeList) { if (!e.tunnel && !e.bore) continue; edges++; foot += e.foot; if (!e.foot && !can(e)) cars++; if (!can(e)) continue; rideable++; bores += e.bore; at[e.a].push_back(&e); at[e.b].push_back(&e); }
  std::printf("%s: %d tunnel edges, %d on foot, %d for cars only, %d rideable, %d of these bores\n", city.c_str(), edges, foot, cars, rideable, bores);
  std::printf("%6s %6s %5s %7s %6s %5s %5s %4s %-20s %s\n", "m", "bore", "wide", "ribbon", "deep", "most", "clear", "ends", "lat,lon", "drawn, kind, name");
  struct Row { double len; std::string s; }; std::vector<Row> rows; std::map<std::string, std::pair<int, double>> sum;
  for (const auto& e0 : g.edgeList) {
    if (!can(e0) || !seen.insert(e0.id).second) continue;
    std::vector<const ride::RideEdge*> all, todo{&e0}; std::map<ride::Id, int> ends;
    while (!todo.empty()) { const auto* e = todo.back(); todo.pop_back(); all.push_back(e); for (auto n : {e->a, e->b}) { ends[n]++; for (auto* o : at[n]) if (seen.insert(o->id).second) todo.push_back(o); } }
    double len = 0, bore = 0, on = 0, deep = 0, n = 0, most = -99, clear = 0, wide = 0; bool heights = true, fork = false; std::string name, kind; Point mid = all[all.size() / 2]->points[all[all.size() / 2]->points.size() / 2];
    for (auto& q : ends) fork |= q.second > 2;
    for (auto* e : all) {
      len += e->length; if (e->bore) bore += e->length; wide = std::max(wide, e->width); heights &= e->hasHeights; if (name.empty()) name = e->name; kind = e->kind;
      for (size_t i = 1; i < e->points.size(); i++) { const auto &a = e->points[i - 1], &b = e->points[i]; const double L = std::hypot(b.x - a.x, b.z - a.z);
        for (int k = 0, K = std::max(1, (int)(L / 4)); k < K; k++) { const double u = (k + .5) / K, x = a.x + (b.x - a.x) * u, z = a.z + (b.z - a.z) * u;
          const auto [tx, tz] = cd.tileOf(x, z); std::vector<std::pair<int, int>> want; for (int j = -1; j <= 1; j++) for (int i2 = -1; i2 <= 1; i2++) if (have.count({tx + i2, tz + j}) && in.insert({tx + i2, tz + j}).second) want.push_back({tx + i2, tz + j}); if (!want.empty()) cd.ingest(cd.readSome(want, 4));
          const double T = cd.heightAt(x, z), y = e->hasHeights ? e->heights[i - 1] + (e->heights[i] - e->heights[i - 1]) * u : T; const double w = L / K; n += w; most = std::max(most, T - y); if (T - y > 2.6) deep += w;
          if (const auto s = tubes.at(x, z, y, NAN, 1.5); s.ok) { on += w; clear = std::max(clear, s.what->clear); } } } }
    int open = 0; for (auto& q : ends) open += q.second == 1;
    const std::string who = bore < 1 ? "nobody" : fork ? "forked" : bore > len - 1 && heights ? "tunnels" : "part";
    sum[who].first++; sum[who].second += len; const auto ll = cd.proj->toLatLon({mid.x, mid.z}); char buf[400];
    std::snprintf(buf, sizeof buf, "%6.0f %6.0f %5.1f %6.0f%% %5.0f%% %5.1f %5.1f %4d %.5f,%.5f   %s, %s, %s", len, bore, wide, 100 * on / n, 100 * deep / n, most, clear, open, ll.lat, ll.lon, who.c_str(), kind.c_str(), name.c_str()); std::string line = buf;
    for (auto* e : all) for (int w = 0; w < 2; w++) if (ends[w ? e->b : e->a] == 1 && e->hasHeights && e->points.size() > 1) {   // its mouths: place, floor, ground, and the way in
      const size_t i = w ? e->points.size() - 1 : 0, j = w ? i - 1 : 1; const auto &p = e->points[i], &q = e->points[j]; const double l = std::hypot(q.x - p.x, q.z - p.z);
      std::snprintf(buf, sizeof buf, "\n         mouth %.1f,%.1f floor %.2f in %.3f,%.3f ground %.2f, 12 m in: floor %.2f ground %.2f", p.x, p.z, e->heights[i], (q.x - p.x) / l, (q.z - p.z) / l, cd.heightAt(p.x, p.z), e->heights[j], cd.heightAt(p.x + (q.x - p.x) / l * 12, p.z + (q.z - p.z) / l * 12)); line += buf; }
    rows.push_back({len, line});
  }
  std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.len > b.len; });
  for (auto& s : sum) std::printf("%s: %d tunnels, %.0f m\n", s.first.c_str(), s.second.first, s.second.second);
  for (auto& r : rows) if (argc > 2 || r.len >= 25) std::printf("%s\n", r.s.c_str());
  std::printf("ribbons:\n");   // the tunnels of the file, and how much of each lies on a bore of the ride graph
  const auto f = surfaces::open(v3); double sumB = 0; int nB = 0;
  for (size_t i = 0; i < f->size(); i++) {
    const auto s = f->read((uint32_t)i); if (!s || s->kind != surfaces::Kind::Tunnel || !s->ribbon) continue;
    const auto& r = s->rings[0]; double len = 0, on = 0; for (size_t k = 2; k + 1 < r.size(); k += 2) len += std::hypot(r[k] - r[k - 2], r[k + 1] - r[k - 1]);
    for (size_t k = 0; k + 1 < r.size(); k += 2) { double best = 1e9; for (auto& q : g.edgeList) if (can(q)) for (size_t m = 1; m < q.points.size(); m++) best = std::min(best, surfaces::Surface::toLine(s->x + r[k], s->z + r[k + 1], q.points[m - 1].x, q.points[m - 1].z, q.points[m].x, q.points[m].z).first); on += best < 9; }
    nB++; sumB += len; if (on * 2 >= r.size() / 2) continue; const auto ll = cd.proj->toLatLon({s->x + r[r.size() / 4 * 2], s->z + r[r.size() / 4 * 2 + 1]});
    std::printf("%6.0f m, half %.1f, clear %.1f, %.5f,%.5f id %lld: no rideable bore\n", len, s->half, s->clear, ll.lat, ll.lon, (long long)s->id);
  }
  std::printf("%d ribbons, %.0f m\n", nB, sumB);
  if (argc > 2 && std::atoll(argv[2]) > 0) for (size_t i = 0; i < f->size(); i++) {   // an id: its floor and the ground over it, every few metres
    const auto s = f->read((uint32_t)i); if (!s || s->id != std::atoll(argv[2])) continue; const auto& r = s->rings[0];
    for (size_t k = 0; k + 1 < r.size(); k += 2) { const double x = s->x + r[k], z = s->z + r[k + 1]; const auto [tx, tz] = cd.tileOf(x, z); std::vector<std::pair<int, int>> want; for (int j = -1; j <= 1; j++) for (int i2 = -1; i2 <= 1; i2++) if (have.count({tx + i2, tz + j}) && in.insert({tx + i2, tz + j}).second) want.push_back({tx + i2, tz + j}); if (!want.empty()) cd.ingest(cd.readSome(want, 4));
      std::printf("  %.1f,%.1f floor %.2f ground", x, z, s->heights[k / 2]); const size_t o = k + 3 < r.size() ? k + 2 : k - 2; double nx = r[o + 1] - r[k + 1], nz = r[k] - r[o]; const double l = std::hypot(nx, nz); for (double d : {-20., -10., 0., 10., 20.}) std::printf(" %.2f", cd.heightAt(x + nx / l * d, z + nz / l * d)); std::printf("\n"); }
  }
  return 0;
}
