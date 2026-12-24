// ride_under — the ride line of every street and path of a city against what is drawn: how many metres of it lie under the ground, and how many hang over it.
//   bin/ride_under CITY OUT.tsv [lat,lon,half …]    without a place: the city; PART=i/n one strip of it. BEFORE=1 without bank_close.hpp, NOLOW=1 without grade.hpp's open cuts. Every 2 m of every edge:
//   the wheel's height (free_world.hpp ground()) against the drawn ground, road, pavement over it (UNDER: by more than .3 m, not in a tunnel) and against anything drawn below it (FLOAT: by more than .3 m; on bridges FLOATB, whose decks may be a landmark's own)
//   LID: another street's paving 2.4 m or more over a wheel that stands on the ground: a true underpass, not counted. SIDE: the same UNDER 2.2 m right and left of the middle, where he rides; beside the line, where a car is parked and where a walker goes (P, W): Terrain::heightAt, which they stand on, against the same. build/live/notes/ride_under.sh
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
struct RTri { float p[9]; bool ground; const char* name = ""; };
struct RSet { std::vector<RTri> t; std::unordered_map<int64_t, std::vector<int>> at; static int64_t key(int x, int z) { return ((int64_t)x << 32) ^ (uint32_t)z; }
  void add(const RTri& q) { const float* p = q.p; const float D = (p[3] - p[0]) * (p[8] - p[2]) - (p[5] - p[2]) * (p[6] - p[0]); if (std::fabs(D) < 1e-6f) return; const int k = (int)t.size(); t.push_back(q); const auto f = [](float v) { return (int)std::floor(v / 2); };
    for (int x = f(std::min({p[0], p[3], p[6]})); x <= f(std::max({p[0], p[3], p[6]})); x++) for (int z = f(std::min({p[2], p[5], p[8]})); z <= f(std::max({p[2], p[5], p[8]})); z++) at[key(x, z)].push_back(k); }
  /** the lowest drawn ground more than .3 over y (`over`, -1e9 none) and the highest thing at or under y + .3 (`below`); top: the ground's highest */
  void look(double x, double z, double y, double& over, double& below, double& top) const { over = below = top = -1e9; auto it = at.find(key((int)std::floor(x / 2), (int)std::floor(z / 2))); if (it == at.end()) return;
    for (int k : it->second) { const float* p = t[k].p; const double ux = p[3] - p[0], uz = p[5] - p[2], vx = p[6] - p[0], vz = p[8] - p[2], D = ux * vz - uz * vx, s = ((x - p[0]) * vz - (z - p[2]) * vx) / D, r = (ux * (z - p[2]) - uz * (x - p[0])) / D; if (s < -1e-4 || r < -1e-4 || s + r > 1.0001) continue;
      const double h = p[1] + s * (p[4] - p[1]) + r * (p[7] - p[1]); if (h > y + .47) { if (t[k].ground) over = std::max(over, h); } else below = std::max(below, h); if (t[k].ground) top = std::max(top, h); } } };
static std::string tops(const RSet& R, double x, double z) { std::string o; auto it = R.at.find(RSet::key((int)std::floor(x / 2), (int)std::floor(z / 2))); if (it == R.at.end()) return o; for (int k : it->second) { RSet one; one.add(R.t[k]); double v, b, t; one.look(x, z, 1e6, v, b, t); if (b > -1e8) { char q[90]; std::snprintf(q, 90, "%s %.2f, ", R.t[k].name, b); o += q; } } return o; }
static bool groundOf(const TileMesh& m) { if (m.mat == "facade:brutalist:pavement" || m.mat == "facade:brutalist:ground") return true; return m.mat.rfind("road:", 0) == 0 && m.name.rfind("flatroad:", 0) != 0 && m.name.rfind("lid", 0) != 0; }
int main(int argc, char** argv) {
  const std::string name = argv[1], root = std::getenv("ENGINE_REPO"); const double STEP = 2;
struct BCell { float top = -1e9f, slope = 0; int8_t kind = 0; bool cover = false, wall = false; };
  tune::load(root + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in, want;
  for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["ty"].n, (int)t["tx"].n});      // (row, column)
  City city(cd.index, cd.regions, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  if (std::getenv("BEFORE")) const_cast<bool&>(bankclose::ON) = false;
  if (argc > 3) for (int i = 3; i < argc; i++) { double la, lo, h; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &h); const double X = (lo - lon0) * KX, Z = (la - lat0) * KZ; for (int z = (int)std::floor((Z - h) / T); z <= (int)std::floor((Z + h) / T); z++) for (int x = (int)std::floor((X - h) / T); x <= (int)std::floor((X + h) / T); x++) if (avail.count({z, x})) want.insert({z, x}); }
  else { int a = 0, n = 1; if (const char* p = std::getenv("PART")) std::sscanf(p, "%d/%d", &a, &n); size_t i = 0; for (auto& k : avail) { if (i * n / avail.size() == (size_t)a) want.insert(k); i++; } }
  if (std::getenv("NOLOW")) { const_cast<bool&>(OPEN_CUTS) = false; const_cast<double&>(BLEND_FROM) = 1e9; }
  const bool old = std::getenv("NOLOW"); const double LIE = .17;      // the corridor layer lies this much over the ground a wheel stands on (city_roads.hpp)
  ride::RideGraph rides = ride::loadRide(root + "/public/cities/" + name + "/v3"); if (!old) shoreland::rides(rides, shoreland::fromIndex(cd.index)); struct Samp { const ride::RideEdge* e; float s, x, z, y, nx, nz; }; std::map<std::pair<int, int>, std::vector<Samp>> of;
  for (const auto& e : rides.edgeList) { double s0 = 0, next = STEP / 2; for (size_t i = 1; i < e.points.size(); i++) { const auto &a = e.points[i - 1], &b = e.points[i]; const double L = std::hypot(b.x - a.x, b.z - a.z); if (L < 1e-6) continue;
      for (; next <= s0 + L; next += STEP) { const double u = (next - s0) / L, x = a.x + (b.x - a.x) * u, z = a.z + (b.z - a.z) * u; const std::pair<int, int> k{(int)std::floor(z / T), (int)std::floor(x / T)}; if (want.count(k)) of[k].push_back({&e, (float)next, (float)x, (float)z, e.hasHeights && e.heights.size() == e.points.size() ? (float)(e.heights[i - 1] + (e.heights[i] - e.heights[i - 1]) * u) : NAN, (float)((b.z - a.z) / L), (float)(-(b.x - a.x) / L)}); } s0 += L; } }
  std::unique_ptr<ride::CityFreeWorld> world(new ride::CityFreeWorld([&](double x, double z) { return cd.heightAt(x, z); }));
  const auto load = [&](int tz, int tx) {
    std::vector<std::pair<int, int>> need; for (int z = -2; z <= 2; z++) for (int x = -2; x <= 2; x++) if (avail.count({tz + z, tx + x}) && in.insert({tz + z, tx + x}).second) need.push_back({tx + x, tz + z});
    for (auto& lt : cd.readSome(need)) if (lt.present) { auto ft = ride::makeFreeTile(lt.t); if (ft->key.empty()) ft->key = tileKeyStr(lt.tx, lt.ty); world->add(std::move(ft)); city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  std::map<std::pair<int, int>, std::vector<RTri>> built; const auto build = [&](int tz, int tx) -> const std::vector<RTri>& { static const std::vector<RTri> none; if (!avail.count({tz, tx})) return none; auto it = built.find({tz, tx}); if (it != built.end()) return it->second;
    load(tz, tx); FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(tx, tz), F, &err); conform::tile(tb, city); auto& out = built[{tz, tx}];
    for (auto& m : tb.meshes) { if (m.mat == "occluder") continue; const bool g = groundOf(m); const char* nm = ""; const auto& P = m.b.positions; const auto& I = m.b.indices; for (size_t t = 0; t + 2 < I.size(); t += 3) { RTri q; q.ground = g; static std::set<std::string> names; if (!t) nm = names.insert(m.name.substr(0, 14) + "/" + m.mat.substr(m.mat.rfind(':') + 1)).first->c_str(); q.name = nm; for (int v = 0; v < 9; v++) q.p[v] = (float)P[I[t + v / 3] * 3 + v % 3]; out.push_back(q); } }
    return out; };
  FILE* o = std::fopen(argv[2], "w"); enum { UNDER, FLOAT, FLOATB, SIDE, PARK, WALKER, LID, NK }; const char* KN[] = {"UNDER", "FLOAT", "FLOATB", "SIDE", "PARK", "WALKER", "LID"}; double sum[NK] = {}, all = 0, tun = 0, noGround = 0; size_t done = 0;
  for (auto& [k, S] : of) { const auto [tz, tx] = k; RSet R; for (int z = -1; z <= 1; z++) for (int x = -1; x <= 1; x++) { const float X0 = tx * T - 12, X1 = tx * T + T + 12, Z0 = tz * T - 12, Z1 = tz * T + T + 12; for (const RTri& q : build(tz + z, tx + x)) { const float* p = q.p; if (std::max({p[0], p[3], p[6]}) < X0 || std::min({p[0], p[3], p[6]}) > X1 || std::max({p[2], p[5], p[8]}) < Z0 || std::min({p[2], p[5], p[8]}) > Z1) continue; R.add(q); } }
    while (!built.empty() && built.begin()->first < std::make_pair(tz - 1, tx - 1)) built.erase(built.begin());
    struct Run { double m = 0, most = 0; float x = 0, z = 0; }; Run run[NK]; const ride::RideEdge* was = nullptr; float lastS = 0;
    const auto shut = [&](int q) { Run& r = run[q]; if (r.m > 0) { const auto& e = *was; sum[q] += r.m; std::fprintf(o, "%s\t%.0f\t%.2f\t%.6f,%.6f\t%s\t%s\t%s%s%s%s%s\tl%g\t%lld\n", KN[q], r.m, r.most, lat0 + r.z / KZ, lon0 + r.x / KX, e.kind.c_str(), e.name.c_str(), e.foot ? "f" : "", e.bridge ? "b" : "", e.raised ? "r" : "", e.passage ? "p" : "", e.hasHeights ? "h" : "", e.layer.value_or(0), (long long)e.id); } r = Run(); };
    const auto mark = [&](int q, bool bad, double by, float x, float z) { if (!bad) return shut(q); Run& r = run[q]; r.m += STEP; if (by > r.most) r.most = by, r.x = x, r.z = z; };
    for (const Samp& s : S) { if (s.e != was || std::fabs(s.s - lastS) > STEP * 1.5) { for (int q = 0; q < NK; q++) shut(q); } was = s.e; lastS = s.s; const auto& e = *s.e; const double TT = cd.heightAt(s.x, s.z), near = std::isnan(s.y) ? TT : s.y; const auto g = world->ground(s.x, s.z, near); const double y = g.ok ? g.y : near; all += STEP; if (!g.ok) noGround += STEP;
      if (std::getenv("DUMP")) { double v, b, t; R.look(s.x, s.z, y, v, b, t); if (v - y > .47) { std::fprintf(o, "D %lld %s %.6f,%.6f edge %.2f wheel %.2f deck%d over %.2f raw %.2f |", (long long)e.id, e.name.c_str(), lat0 + s.z / KZ, lon0 + s.x / KX, s.y, y, g.deck, v, cd.terrain->rawHeightAt(s.x, s.z)); for (double q : {-6., -3., 3., 6.}) std::fprintf(o, " %.1f", cd.heightAt(s.x + s.nx * q, s.z + s.nz * q)); std::fprintf(o, " | %s", tops(R, s.x, s.z).c_str()); std::fprintf(o, "\n"); } }
      const bool tube = e.tunnel || e.bore; if (tube) tun += STEP; double over, below, top; R.look(s.x, s.z, y, over, below, top); const bool lid = over - y > 2.4 && TT < y + .5; mark(LID, !tube && lid, over - y, s.x, s.z); mark(UNDER, !tube && !lid && over > -1e8, over - y - LIE, s.x, s.z); const bool fl = !tube && over < -1e8 && y - below > .3; mark(FLOAT, fl && !e.bridge, std::min(99., y - below), s.x, s.z); mark(FLOATB, fl && e.bridge, std::min(99., y - below), s.x, s.z);
      { double worst = 0; if (!tube && !std::isnan(e.width)) for (int sd = -1; sd <= 1; sd += 2) { const double off = std::min(2.2, std::max(0., e.width / 2 - .8)), x = s.x + s.nx * off * sd, z = s.z + s.nz * off * sd; const auto h = world->ground(x, z, y); if (!h.ok || (!old && world->buried(x, z, h.y) && !world->buried(s.x, s.z, y))) continue; R.look(x, z, h.y, over, below, top); if (over > -1e8 && !(over - h.y > 2.4 && cd.heightAt(x, z) < h.y + .5)) worst = std::max(worst, over - h.y - LIE); } mark(SIDE, worst > .3, worst, s.x, s.z); }   // where he rides, right or left of the middle (free_rider.hpp level() keeps him off a buried side)
      if (tube || e.bridge || e.foot || (g.ok && g.deck) || std::isnan(e.width)) { shut(PARK); shut(WALKER); continue; }
      for (int q = PARK; q <= WALKER; q++) { const double off = q == PARK ? std::max(0., e.width / 2 - 1) : e.width / 2 + std::max(.6, std::isnan(e.walk) ? 0 : e.walk) / 2; double worst = 0; for (int sd = -1; sd <= 1; sd += 2) { const double x = s.x + s.nx * off * sd, z = s.z + s.nz * off * sd, h = cd.heightAt(x, z); R.look(x, z, h, over, below, top); if (over > -1e8) worst = std::max(worst, over - h); else if (below > -1e8 && h - below > .3) worst = std::max(worst, h - below); } mark(q, worst > .3, worst, s.x, s.z); } }
    for (int q = 0; q < NK; q++) if (was) shut(q); if (++done % 100 == 0) std::fprintf(stderr, "%zu/%zu\n", done, of.size()); }
  std::fclose(o); std::printf("ALL %.0f TUNNEL %.0f NOGROUND %.0f", all, tun, noGround); for (int q = 0; q < NK; q++) std::printf(" %s %.0f", KN[q], sum[q]); std::printf("\n"); return 0;
}
