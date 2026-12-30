// foot_low_test: every footbridge that ride/foot_low.hpp lowers: the drawn deck, the ride graph and the free rider's ground against the way's own height, the ends, the slope.   bin/foot_low_test CITY
#include <cstdio>
#include <cstdlib>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "bridge_structures.hpp"
#include "city_bridges.hpp"
#include "ground_conform.hpp"
#include "ride/ridebin.hpp"
#include "ride/free_world.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO");
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); std::vector<std::pair<int, int>> want; for (const Json& t : cd.index["tiles"].a) want.push_back({(int)t["tx"].n, (int)t["ty"].n});
  const std::string dir = root + "/public/cities/" + name + "/v3"; City city(cd.index, cd.profile, dir + "/"); const footlow::Table* tab = footlow::tableOf(*cd.profile);
  ride::CityFreeWorld world([&](double x, double z) { return city.terrain->heightAt(x, z); }); std::map<double, PackedEdge> E; std::map<double, std::vector<std::pair<double, double>>> at;   // node: (edge, its height there)
  for (size_t i = 0; i < want.size(); i += 64) { std::vector<std::pair<int, int>> need(want.begin() + i, want.begin() + std::min(want.size(), i + 64)); for (auto& lt : cd.readSome(need)) if (lt.present) { for (auto& e : lt.t.edges) if (onSurface(e)) E.emplace(e.id, e); city.ingest(lt.t); bool some = false; for (auto& e : lt.t.edges) some = some || tab->count((long long)e.id); if (some) world.add(ride::makeFreeTile(lt.t)); } }
  ride::RideGraph g = ride::loadRide(dir); std::map<double, std::vector<std::pair<const ride::RideEdge*, const ride::OverEntry*>>> over; for (auto& e : g.edgeList) for (auto& o : e.over) over[o.id].push_back({&e, &o});
  const auto G = [&](double x, double z) { return city.terrain->heightAt(x, z); };
  for (auto& kv : E) for (int k = 0; k < 2; k++) { const PackedEdge& e = kv.second; at[k ? e.b : e.a].push_back({e.id, e.heights && isRaised(e) ? (k ? e.heights->back() : e.heights->front()) : NAN}); }
  int n = 0, missing = 0, flat = 0, badDeck = 0, badRide = 0, badFree = 0, badEnd = 0, steep = 0, noDeck = 0, noRide = 0, ends = 0; std::map<std::string, TileBuild> built;
  if (std::getenv("SHOWRIDE")) for (auto& kv : *tab) for (auto& o : over[(double)kv.first]) { const ride::RideEdge& r = *o.first; double at0 = 0, L = 0, tot = 0; for (auto& q : r.over) { if (&q == o.second) at0 = tot; tot += q.length; } for (size_t i = 1; i < r.points.size(); i++) L += std::hypot(r.points[i].x - r.points[i-1].x, r.points[i].z - r.points[i-1].z); std::printf("R %lld row len %.2f h %.2f %.2f | over len %.2f rev%d at %.2f of %.2f, ride len %.2f h0 %.2f h1 %.2f hasH%d n%zu\n", kv.first, kv.second.len, kv.second.h0, kv.second.h1, o.second->length, o.second->reversed, at0, tot, L, r.heights.empty() ? 0 : r.heights.front(), r.heights.empty() ? 0 : r.heights.back(), r.hasHeights, r.points.size()); }
  for (auto& kv : *tab) { const auto it = E.find((double)kv.first); if (it == E.end()) { missing++; continue; } const PackedEdge& e = it->second; if (kv.second.flat) { flat++; if (e.heights || e.ramp) missing++; } if (!e.bridge || !e.heights) continue; n++;
    const auto P = unpackPoints(e.points); const auto& H = *e.heights; std::vector<const MeshBuilder*> decks; 
    for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) { const std::string k = tileKeyStr(std::floor(P[0].x / City::TILE) + a, std::floor(P[0].z / City::TILE) + b); if (!built.count(k) && !city.edgesIn.find(k)) continue; if (!built.count(k)) { TileBuild T; groundPrologue(city, T, k); buildBridges(city, T); built.emplace(k, std::move(T)); } for (auto& m : built[k].meshes) decks.push_back(&m.b); }
    double dDeck = 0, dRide = 0, dFree = 0, sl = 0, s = 0; bool anyDeck = false, anyRide = false;
    for (size_t j = 1; j < P.size(); j++) { const double l = std::hypot(P[j].x - P[j-1].x, P[j].z - P[j-1].z); if (j > 1) s += std::hypot(P[j-1].x - P[j-2].x, P[j-1].z - P[j-2].z); if (l > 0.3 && e.kind != "steps") sl = std::max(sl, std::fabs(H[j] - H[j-1]) / l);
      for (int k = 0; k < 3; k++) { const double t = (k + 0.5) / 3, x = P[j-1].x + (P[j].x - P[j-1].x) * t + 0.011, z = P[j-1].z + (P[j].z - P[j-1].z) * t + 0.007, y = H[j-1] + (H[j] - H[j-1]) * t; double top = -1e9;
        for (const MeshBuilder* m : decks) for (size_t i = 0; i + 2 < m->indices.size(); i += 3) { const double* a = &m->positions[3 * m->indices[i]]; const double* b = &m->positions[3 * m->indices[i+1]]; const double* c = &m->positions[3 * m->indices[i+2]]; if (std::fabs(a[0] - x) > 60 || std::fabs(a[2] - z) > 60) continue; const double d = (b[2] - c[2]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[2] - c[2]); if (std::fabs(d) < 1e-9) continue; const double u = ((b[2] - c[2]) * (x - c[0]) + (c[0] - b[0]) * (z - c[2])) / d, v = ((c[2] - a[2]) * (x - c[0]) + (a[0] - c[0]) * (z - c[2])) / d; if (u < 0 || v < 0 || u + v > 1) continue; const double q = u * a[1] + v * b[1] + (1 - u - v) * c[1]; if (q < y + 0.6 && q > top) top = q; }
        if (top > y - 1) { anyDeck = true; if (std::fabs(top - 0.05 - y) > std::fabs(dDeck)) dDeck = top - 0.05 - y; }
        const double f = world.ground(x, z, y).y - y; if (std::fabs(f) > std::fabs(dFree)) dFree = f; if (const char* w = std::getenv("SHOW")) if (std::atof(w) == e.id) std::printf("  s%.1f y%.3f free%+.3f terrain%+.3f\n", s + l * t, y, f, G(x, z) - y);
        for (auto& o : over[e.id]) { double at0 = 0; for (auto& q : o.first->over) { if (&q == o.second) break; at0 += q.length; } const ride::RideEdge& r = *o.first; if (!r.hasHeights) continue; double best = 1e9, ry = 0; for (size_t i = 1; i < r.points.size(); i++) { const double ax = r.points[i-1].x, az = r.points[i-1].z, dx = r.points[i].x - ax, dz = r.points[i].z - az, w = std::clamp(((x - ax) * dx + (z - az) * dz) / std::max(1e-9, dx * dx + dz * dz), 0., 1.), dd = std::hypot(ax + dx * w - x, az + dz * w - z); if (dd < best) { best = dd; ry = r.heights[i-1] + (r.heights[i] - r.heights[i-1]) * w; } } if (best < 0.5) { anyRide = true; if (std::fabs(ry - y) > std::fabs(dRide)) dRide = ry - y; } } } }
    double dEnd = 0; for (int k = 0; k < 2; k++) { double best = 1e9; const double y = k ? H.back() : H.front(); for (auto& q : at[k ? e.b : e.a]) if (q.first != e.id) { const double h = std::isnan(q.second) ? G(k ? P.back().x : P[0].x, k ? P.back().z : P[0].z) : q.second; if (std::fabs(y - h) > std::fabs(best) || best > 1e8) best = y - h; } if (best > 1e8) best = y - G(k ? P.back().x : P[0].x, k ? P.back().z : P[0].z); ends++; if (std::fabs(best) > 0.05) badEnd++; if (std::fabs(best) > std::fabs(dEnd)) dEnd = best; }
    noDeck += !anyDeck; noRide += !anyRide; const bool b1 = std::fabs(dDeck) > 0.03, b2 = std::fabs(dRide) > 0.03, b3 = std::fabs(dFree) > 0.03, b4 = std::fabs(dEnd) > 0.05, b5 = sl > 0.083; badDeck += b1; badRide += b2; badFree += b3; steep += b5;
    if (b1 || b2 || b3 || b4 || b5 || !e.walkStyle.empty()) std::printf("%.0f %s w%.1f %s deck %.3f%s ride %.3f%s free %.3f end %.2f slope %.3f struct%d at %.1f,%.1f\n", e.id, e.kind.c_str(), e.width, e.walkStyle.c_str(), dDeck, anyDeck ? "" : "(none)", dRide, anyRide ? "" : "(none)", dFree, dEnd, sl, city.structured(e) ? 1 : 0, P[P.size()/2].x, P[P.size()/2].z);
  }
  std::printf("%s bridges %d ground again %d missing %d | over 3 cm: deck %d ride %d free %d | ends %d over 5 cm %d | steep %d | no deck %d no ride way %d\n", name.c_str(), n, flat, missing, badDeck, badRide, badFree, ends, badEnd, steep, noDeck, noRide);
  // the worst allowed: what both cities gave on 29 Dec 2026 (not all of it is right; see known-fails.txt and RUNTIME-LEFT.md)
  const bool sf = name == "san-francisco"; const auto most = [&](const char* what, int got, int inSf, int inParis) { const int m = sf ? inSf : inParis; if (got <= m) return 0; std::printf("FAIL %s %d, at most %d\n", what, got, m); return 1; };
  // (deck, Paris: 9 until 30 December. The drawn road was lowered from 2.5 cm over the way to 5 mm, so that wheels do not sink: two footbridges, 197468 and 110877, came from 2.5 and 1.8 cm to 4.5 and 3.8 cm)
  // (30 Dec 2026, new bakes: a new bridge of Paris, way 197465, ends 44 cm off its ride edge, way 190189 14 cm; told to the bake)
  int worse = most("missing", missing, 3, 0) + most("deck over 3 cm", badDeck, 12, 11) + most("ride over 3 cm", badRide, 0, 3) + most("free over 3 cm", badFree, 31, 21) + most("ends over 5 cm", badEnd, 17, 3) + most("steep", steep, 23, 1) + most("no deck", noDeck, 0, 0) + most("no ride way", noRide, 62, 56);
  if (n < (sf ? 107 : 80)) { std::printf("FAIL only %d bridges\n", n); worse++; }
  return worse ? 1 : 0;
}
