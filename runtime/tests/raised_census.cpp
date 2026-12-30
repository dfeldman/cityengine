#include <cstdio>
#include <cstdlib>
#include <set>
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "ground_conform.hpp"
#include "ride/free_world.hpp"
#include "ride/ridebin.hpp"
using namespace geo;
#include <chrono>
using namespace geo;
// raised_census CITY — every metre of raised road (P: the packed ways, three lines across; R: the ride graph's bridges) against the highest road drawn there.
// Only what writes depth can hide a wheel: lidroad, flatroad, lid tops, base ground. The painted layers (road:*:layer:*: corridor, trail, carriage, areas) lie up to .15 m higher but
// are painted before the deck's road and write no depth (godot/src/ground_port.h classify): counted apart, as "painted under". Seen in pictures on 30 December 2026.
// "own road": the way's own surface at its lift (LID_ROAD_LIFT), nothing else on it. For the rest: whose carriageway lies there, and does it meet this way at a node.
// Build with -fno-access-control. PROBE="lat,lon;…": every surface at those points. TILES="lat,lon;…": triangles and build time. OUT=file.tsv: the faults.
struct Tri { float p[9]; int8_t mark; bool paint = false; std::string mat; };
struct Set { std::vector<Tri> t; std::unordered_map<int64_t, std::vector<int>> at; static int64_t key(int x, int z) { return ((int64_t)x << 32) ^ (uint32_t)z; }
  void add(const Tri& q) { const int i = (int)t.size(); t.push_back(q); const float* p = q.p;
    for (int x = (int)std::floor(std::min({p[0], p[3], p[6]}) / 4); x <= (int)std::floor(std::max({p[0], p[3], p[6]}) / 4); x++) for (int z = (int)std::floor(std::min({p[2], p[5], p[8]}) / 4); z <= (int)std::floor(std::max({p[2], p[5], p[8]}) / 4); z++) at[key(x, z)].push_back(i); }
  template <class F> void hits(double x, double z, F f) const { auto it = at.find(key((int)std::floor(x / 4), (int)std::floor(z / 4))); if (it == at.end()) return;
    for (int k : it->second) { const float* p = t[k].p; const double ux = p[3] - p[0], uz = p[5] - p[2], vx = p[6] - p[0], vz = p[8] - p[2], D = ux * vz - uz * vx; if (std::fabs(D) < 1e-9) continue;
      const double s = ((x - p[0]) * vz - (z - p[2]) * vx) / D, r = (ux * (z - p[2]) - uz * (x - p[0])) / D; if (s < -1e-6 || r < -1e-6 || s + r > 1 + 1e-6) continue; f(p[1] + s * (p[4] - p[1]) + r * (p[7] - p[1]), t[k]); } } };
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO");
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in, want;
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});
  for (auto& k : avail) want.insert(k);
  std::fprintf(stderr, "avail %zu T %g\n", avail.size(), T);
  const auto tileAt = [&](double la, double lo) { return std::pair<int, int>{(int)std::floor((la - lat0) * KZ / T), (int)std::floor((lo - lon0) * KX / T)}; };
  const auto places = [](const char* v) { std::vector<std::pair<double, double>> o; std::stringstream ss(v ? v : ""); std::string q; while (std::getline(ss, q, ';')) { double a, b; if (std::sscanf(q.c_str(), "%lf,%lf", &a, &b) == 2) o.push_back({a, b}); } return o; };
  std::unique_ptr<ride::CityFreeWorld> world(new ride::CityFreeWorld([&](double x, double z) { return cd.heightAt(x, z); }));
const auto load = [&](int tz, int tx) {
    std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tz + z, tx + x}) && in.insert({tz + z, tx + x}).second) need.push_back({tx + x, tz + z});
    for (auto& lt : cd.readSome(need)) if (lt.present) { auto ft = ride::makeFreeTile(lt.t); if (ft->key.empty()) ft->key = tileKeyStr(lt.tx, lt.ty); city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  
  std::map<std::pair<int, int>, std::vector<Tri>> built;
  const auto build = [&](int tz, int tx) -> const std::vector<Tri>& { static const std::vector<Tri> none; if (!avail.count({tz, tx})) return none; auto it = built.find({tz, tx}); if (it != built.end()) return it->second;
    load(tz, tx); FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); conform::tile(tb, city); auto& out = built[{tz, tx}];
    for (auto& m : tb.meshes) { if (m.mat == "occluder") continue; const bool mark = m.name.rfind("markings:deck", 0) == 0, road = m.mat.rfind("road:", 0) == 0 && m.mat.rfind("road:grass", 0) != 0; if (!mark && !road && !std::getenv("PROBE")) continue;
      const auto& P = m.b.positions; for (size_t i = 0; i + 2 < m.b.indices.size(); i += 3) { Tri t; t.mark = mark; t.paint = m.name.rfind("lidroad:", 0) != 0 && m.name.rfind("flatroad:", 0) != 0 && m.mat.find(":layer:") != std::string::npos; t.mat = (m.name.rfind("lidroad:pit", 0) == 0 ? "lidroad-pit" : m.name.substr(0, m.name.find(':'))) + "/" + m.mat; for (int q = 0; q < 3; q++) for (int c = 0; c < 3; c++) t.p[3 * q + c] = (float)P[3 * m.b.indices[i + q] + c]; out.push_back(t); } }
    return out; };
  const auto around = [&](int tz, int tx, Set& R) { for (int z = -1; z <= 1; z++) for (int x = -1; x <= 1; x++) for (const Tri& t : build(tz + z, tx + x)) { const float X0 = tx * T - 3000, Z0 = tz * T - 3000; if (std::max({t.p[0], t.p[3], t.p[6]}) < X0 || std::min({t.p[0], t.p[3], t.p[6]}) > X0 + T + 6000 || std::max({t.p[2], t.p[5], t.p[8]}) < Z0 || std::min({t.p[2], t.p[5], t.p[8]}) > Z0 + T + 6000) continue; R.add(t); } };
  if (std::getenv("PROBE")) { for (auto [la, lo] : places(std::getenv("PROBE"))) { const auto [tz, tx] = tileAt(la, lo); Set R; around(tz, tx, R); std::map<std::string, double> top; R.hits((lo - lon0) * KX, (la - lat0) * KZ, [&](double y, const Tri& t) { auto [i, n] = top.insert({t.mat, y}); if (!n) i->second = std::max(i->second, y); });
      std::printf("P %.6f,%.6f", la, lo); for (auto& [m, y] : top) std::printf(" | %s %.2f", m.substr(0, 34).c_str(), y); std::printf("\n"); } return 0; }
  if (std::getenv("TILES")) { for (auto [la, lo] : places(std::getenv("TILES"))) { const auto [tz, tx] = tileAt(la, lo); load(tz, tx); double best = 1e9; size_t tris = 0, decks = 0;
      for (int n = 0; n < 7; n++) { FurnitureOut F; std::string err; const auto a = std::chrono::steady_clock::now(); TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); conform::tile(tb, city); best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count()); tris = decks = 0; for (auto& m : tb.meshes) { tris += m.b.indices.size() / 3; if (m.name.find("deck") != std::string::npos || m.name.rfind("lidroad", 0) == 0) decks += m.b.indices.size() / 3; } }
      std::printf("TILE %.5f,%.5f tris %zu decks+their roads %zu ms %.1f\n", la, lo, tris, decks, best); } return 0; }
  ride::RideGraph rides = ride::loadRide(root + "/public/cities/" + name + "/v3");
  struct Samp { char who; long long id; double x, z, h; }; std::map<std::pair<int, int>, std::vector<Samp>> of;
  struct Way { std::vector<CityPoint> p; std::vector<double> h; double half, a, b; }; std::unordered_map<long long, Way> ways; std::unordered_map<int64_t, std::vector<long long>> near;
  const auto level = [&](const Way& w, double x, double z, double& y) { double best = w.half; bool on = false; for (size_t i = 1; i < w.p.size(); i++) { const double dx = w.p[i].x - w.p[i - 1].x, dz = w.p[i].z - w.p[i - 1].z, L = dx * dx + dz * dz; if (L < 1e-9) continue; const double t = ((x - w.p[i - 1].x) * dx + (z - w.p[i - 1].z) * dz) / L; if (t < 0 || t > 1) continue; const double d = std::hypot(x - w.p[i - 1].x - dx * t, z - w.p[i - 1].z - dz * t); if (d <= best) best = d, on = true, y = w.h[i - 1] + (w.h[i] - w.h[i - 1]) * t; } return on; };
  const auto walk = [&](char who, long long id, const std::vector<CityPoint>& p, const std::vector<double>& h, double half, std::pair<int, int> home) { double next = 0.5, s0 = 0; for (size_t i = 1; i < p.size(); i++) { const double dx = p[i].x - p[i - 1].x, dz = p[i].z - p[i - 1].z, L = std::hypot(dx, dz); if (L < 1e-6) continue;
      for (; next <= s0 + L; next += 1.0) { const double u = (next - s0) / L; for (int sd = -1; sd <= 1; sd++) { if (sd && half <= 0) continue; const double x = p[i - 1].x + dx * u - dz / L * half * sd, z = p[i - 1].z + dz * u + dx / L * half * sd; of[who == 'P' ? home : std::pair<int, int>{(int)std::floor(z / T), (int)std::floor(x / T)}].push_back({who, id, x, z, h[i - 1] + (h[i] - h[i - 1]) * u}); } } s0 += L; } };
  for (const auto& e : rides.edgeList) if (e.bridge && e.hasHeights && !e.tunnel && e.heights.size() == e.points.size()) { std::vector<CityPoint> p; for (auto& q : e.points) p.push_back({q.x, q.z}); std::vector<double> h(e.heights.begin(), e.heights.end()); walk('R', (long long)e.id, p, h, 0, {0, 0}); }
  { // the packed ways, tile by tile
    std::set<double> seen; std::vector<std::pair<int, int>> all(avail.begin(), avail.end());
    for (size_t at = 0; at < all.size(); at += 40) { std::vector<std::pair<int, int>> need; for (size_t i = at; i < std::min(all.size(), at + 40); i++) need.push_back({all[i].second, all[i].first});
      City one(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); for (auto& lt : cd.readSome(need)) if (lt.present) one.ingest(lt.t);
      for (auto& [k, es] : one.edgesIn) { int kx = 0, kz = 0; std::sscanf(k.c_str(), "%d%*[^-0-9]%d", &kx, &kz); for (const PackedEdge& e : es) { if (!one.raisedIds.has(e.id) || e.authored || !e.heights || e.width < 2 || steeperThanWall(e) || !seen.insert(e.id).second) continue;
            std::vector<CityPoint> p; for (size_t i = 0; i + 1 < e.points.size(); i += 2) p.push_back({e.points[i], e.points[i + 1]}); if (p.size() != e.heights->size()) continue; ways[(long long)e.id] = {p, {e.heights->begin(), e.heights->end()}, e.width / 2, (double)e.a, (double)e.b}; std::set<int64_t> ks; for (size_t i = 1; i < p.size(); i++) { const double L = std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z); for (double q = 0; q <= L; q += 8) { const double x = p[i - 1].x + (p[i].x - p[i - 1].x) * q / std::max(L, 1e-9), z = p[i - 1].z + (p[i].z - p[i - 1].z) * q / std::max(L, 1e-9); for (int u = -1; u <= 1; u++) for (int v = -1; v <= 1; v++) ks.insert(Set::key((int)std::floor(x / 16) + u, (int)std::floor(z / 16) + v)); } } for (int64_t q : ks) near[q].push_back((long long)e.id); if (e.foot || e.width < 5.4) continue; walk('P', (long long)e.id, p, *e.heights, e.width / 2 - 0.4, {kz, kx}); } } } }
  FILE* o = std::getenv("OUT") ? std::fopen(std::getenv("OUT"), "w") : nullptr; long n[2] = {}, high[2] = {}, low[2] = {}, none[2] = {}, painted[2] = {}, marks = 0, badMarks = 0; std::map<std::string, long> whys; std::set<std::pair<int, int>> tiles; for (auto& [k, v] : of) if (avail.count(k)) tiles.insert(k);
  for (auto k : tiles) { const auto [tz, tx] = k; Set R; around(tz, tx, R); while (!built.empty() && built.begin()->first < std::make_pair(tz - 1, tx - 1)) built.erase(built.begin());
    for (const Samp& s : of[k]) { const int w = s.who == 'R'; double top = -1e9; std::string mat = "-"; bool deckTop = false, at = false, under = false; R.hits(s.x, s.z, [&](double y, const Tri& t) { if (!t.mark && y >= s.h - 0.5 && y <= s.h + 2.0) { if (t.paint) { if (y > s.h + 0.03) under = true; return; } if (y > top) top = y, mat = t.mat, deckTop = t.mat.rfind("lidroad", 0) == 0; if (std::fabs(y - s.h) <= 0.03) at = true; } }); n[w]++; const double d = top - s.h; if (under && d <= 0.03) painted[w]++;
      if (d > 0.03 && top > -1e8) { std::string why = d < 0.056 && !at ? "own road at its lift" : "no way found"; if (auto it = ways.find(s.id); why[0] == 'n' && s.who == 'P' && it != ways.end()) { const Way& me = it->second; double gap = 1e9; if (auto l = near.find(Set::key((int)std::floor(s.x / 16), (int)std::floor(s.z / 16))); l != near.end()) for (long long id : l->second) { const Way& o = ways[id]; double y; if (!level(o, s.x, s.z, y)) continue; const double g = std::fabs(y + 0.03 - top); if (g < 0.08 && g < gap) { gap = g; const bool meets = o.a == me.a || o.a == me.b || o.b == me.a || o.b == me.b; why = id == s.id ? "itself" : meets ? "way it meets at a node" : "way beside or over it"; } } } char size[16]; std::snprintf(size, sizeof size, d < 0.1 ? " <.1" : d < 0.3 ? " <.3" : " more"); whys[(w ? "R " : "P ") + why + size]++; }
      const char* bad = top < -1e8 ? (++none[w], "none") : d > 0.03 ? (++high[w], deckTop ? (at ? "deck+" : "deck") : (at ? "other+" : "other")) : d < -0.03 ? (++low[w], "low") : nullptr; if (bad && o) std::fprintf(o, "%c\t%s\t%.2f\t%.6f,%.6f\t%lld\t%s\t%.2f\n", s.who, bad, top < -1e8 ? 0 : d, lat0 + s.z / KZ, lon0 + s.x / KX, s.id, mat.c_str(), city.terrain->heightAt(s.x, s.z) - s.h); }
    for (const Tri& t : build(tz, tx)) if (t.mark) { const double x = (t.p[0] + t.p[3] + t.p[6]) / 3, z = (t.p[2] + t.p[5] + t.p[8]) / 3, y = (t.p[1] + t.p[4] + t.p[7]) / 3; double top = -1e9; R.hits(x, z, [&](double h, const Tri& q) { if (!q.mark && h <= y + 0.3) top = std::max(top, h); }); marks++; if (std::fabs(y - top - 0.02) > 0.03) { badMarks++; if (o) std::fprintf(o, "M\tmark\t%.2f\t%.6f,%.6f\t0\n", y - top, lat0 + z / KZ, lon0 + x / KX); } } }
  for (int w = 0; w < 2; w++) std::printf("%s %s: samples %ld high %ld low %ld none %ld, painted under the deck's road %ld\n", name.c_str(), w ? "ride" : "ways", n[w], high[w], low[w], none[w], painted[w]);
  for (auto& [k, v] : whys) std::printf("  %s: %ld\n", k.c_str(), v);
  std::printf("%s marks %ld off %ld\n", name.c_str(), marks, badMarks); if (o) std::fclose(o);
}
