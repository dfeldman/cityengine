// quay_steps - every public stair along the quay walls (geo/stairs.hpp, the `quay` ones), drawn or not: its line, its heights and the drawn ground under it, at its ends and beside it. Helper for one question: does it lead down through an opening?
//   bin/quay_steps paris-centre [lat,lon,radius ...]   build/live/quaiwall3/ends.sh with T=quay_steps
#include <cstdlib>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "bridge_structures.hpp"
#include "quays.hpp"
#include "ground_conform.hpp"
#include "ride/ridebin.hpp"
#include "stairs.hpp"
#include "ride/stairs.hpp"
using namespace geo;
struct Tris { static constexpr double C = 4; std::unordered_map<int64_t, std::vector<uint32_t>> at; std::vector<std::array<float, 9>> tri; static int64_t key(int a, int c) { return ((int64_t)a << 32) ^ (uint32_t)c; }
  void add(const MeshBuilder& m, bool tops) { for (size_t i = 0; i + 2 < m.indices.size(); i += 3) { if (tops && m.normals[m.indices[i] * 3 + 1] < .05) continue; std::array<float, 9> t; for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) t[k * 3 + q] = (float)m.positions[m.indices[i + k] * 3 + q]; const uint32_t id = (uint32_t)tri.size(); tri.push_back(t);
      const float x0 = std::min({t[0], t[3], t[6]}), x1 = std::max({t[0], t[3], t[6]}), z0 = std::min({t[2], t[5], t[8]}), z1 = std::max({t[2], t[5], t[8]}); if ((x1 - x0) * (z1 - z0) > 1e6) continue; for (int a = (int)std::floor(x0 / C); a <= (int)std::floor(x1 / C); a++) for (int c = (int)std::floor(z0 / C); c <= (int)std::floor(z1 / C); c++) at[key(a, c)].push_back(id); } }
  /** the surface nearest to height h; NAN: none */
  double near(double x, double z, double h) const { auto it = at.find(key((int)std::floor(x / C), (int)std::floor(z / C))); double best = NAN; if (it == at.end()) return best; for (uint32_t i : it->second) { const auto& t = tri[i]; const double d = (double)(t[3] - t[0]) * (t[8] - t[2]) - (double)(t[5] - t[2]) * (t[6] - t[0]); if (std::fabs(d) < 1e-6) continue; const double u = ((x - t[0]) * (t[8] - t[2]) - (z - t[2]) * (t[6] - t[0])) / d, v = ((double)(t[3] - t[0]) * (z - t[2]) - (t[5] - t[2]) * (x - t[0])) / d; if (u < -1e-3 || v < -1e-3 || u + v > 1.001) continue; const double q = t[1] + u * (t[4] - t[1]) + v * (t[7] - t[1]); if (!(std::fabs(q - h) >= std::fabs(best - h))) best = q; } return best; } };
int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "san-francisco", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine"; const bool dump = std::getenv("DUMP") != nullptr;
  tune::load(root + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in; std::vector<std::pair<int, int>> want; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  City city(cd.index, cd.regions, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  struct Spot { double x, z, r; }; std::vector<Spot> spots; for (int i = 2; i < argc; i++) { double la, lo, r = 120; std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &r); spots.push_back({(lo - lon0) * KX, (la - lat0) * KZ, r}); }
  const auto read = [&](int tx, int tz, int R) { std::vector<std::pair<int, int>> need; for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (avail.count({tx + x, tz + z}) && in.insert({tx + x, tz + z}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  if (spots.empty()) { const int k = std::getenv("EVERY") ? std::atoi(std::getenv("EVERY")) : 1, p = std::getenv("PART") ? std::atoi(std::getenv("PART")) : 0; int i = 0; for (auto& q : avail) if (i++ % k == p) want.push_back(q); }
  else for (auto& s : spots) for (int a = (int)std::floor((s.x - s.r) / T); a <= (int)std::floor((s.x + s.r) / T); a++) for (int b = (int)std::floor((s.z - s.r) / T); b <= (int)std::floor((s.z + s.r) / T); b++) if (avail.count({a, b})) want.push_back({a, b});
  std::map<std::string, std::array<double, 3>> sum; std::map<std::string, std::array<double, 7>> sum7; std::map<std::string, std::map<int, double>> hist; const bool lines = std::getenv("LINES_") != nullptr; struct P { double m, x, z, up; std::string what; }; std::map<std::string, P> worst;
  { std::set<std::pair<int, int>> has; for (const QuayWall& w : city.quayWalls) has.insert({(int)std::floor((w.ax + w.bx) / 2 / T), (int)std::floor((w.az + w.bz) / 2 / T)}); if (spots.empty()) { want.clear(); const int ev = std::getenv("EVERY") ? std::atoi(std::getenv("EVERY")) : 1, pt = std::getenv("PART") ? std::atoi(std::getenv("PART")) : 0; int i = 0; for (auto& q : has) if (avail.count(q) && i++ * ev / (int)has.size() == pt) want.push_back(q); } std::fprintf(stderr, "%zu tiles of %zu\n", want.size(), has.size()); }
  for (auto& k : want) { read(k.first, k.second, 2); FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(k.first, k.second), F, &err); if (!std::getenv("RAW")) conform::tile(tb, city);
    std::vector<quaycut::Drawn> made;
    Tris ground; for (auto& m : tb.meshes) if (m.mat.rfind("ground", 0) == 0 || m.mat.rfind("road:", 0) == 0 || m.mat.rfind("Ground", 0) != std::string::npos || m.name.rfind("ground", 0) == 0) if (m.mat != "occluder" && m.name.find("retaining") == std::string::npos) ground.add(m.b, true);
    Tris soil; for (auto& m : tb.meshes) if (conform::lies(m) && m.name.rfind("markings:", 0) != 0 && m.mat.find(":layer:corridor") == std::string::npos) soil.add(m.b, true);   // the earth alone, without streets and decks: only this is a fault for certain
    if (dump) for (auto& m : tb.meshes) std::printf("mesh %-34s %-26s %zu\n", m.name.c_str(), m.mat.c_str(), m.b.indices.size() / 3);
    { static std::unique_ptr<quays::QuaysLayer> ql; if (!ql) ql = std::make_unique<quays::QuaysLayer>(*city.terrain, city.water, city.region["riverDrop"].num(0), city.region["lowerQuays"], city.quayWalls);
      Near n; n.key = tileKeyStr(k.first, k.second); n.tile = cd.tileAt(n.key); std::set<double> ed, ra, br; if (n.tile) { for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if (const TileData* t = cd.tileAt(tileKeyStr(k.first + a, k.second + b))) { for (const PackedEdge& e : t->edges) if (ed.insert(e.id).second) n.edges.push_back(&e); for (const PackedRail& r : t->rails) if (ra.insert(r.id).second) n.rails.push_back(&r); for (const PackedBuilding& q : t->buildings) n.buildings.push_back(&q); for (const PackedBridge& q : t->bridges) if (br.insert(q.id).second) n.bridges.push_back(&q); }
        std::vector<quays::Planting> pl; quaycut::log = &made; for (auto& m : ql->build(n, Rect{k.first * T, k.second * T, (k.first + 1) * T, (k.second + 1) * T}, pl)) if (m.mat == "cartoonQuay") tb.meshes.push_back(std::move(m)); } }
    Tris solid; for (auto& m : tb.meshes) if (m.mat != "occluder") for (const char* p : {"quay", "retaining:", "bankwall:", "bankedge:", "bridge", "ramp", "stair", "fence", "rail"}) if (m.name.rfind(p, 0) == 0 || (p[0] == 'q' && m.mat == "cartoonQuay")) { solid.add(m.b, true); break; }
    static std::vector<quays::Water> W = quays::prepareWater(city.water, *city.terrain, city.region["riverDrop"].num(0)); const auto wet = [&](double x, double z) { for (auto& w : W) if (x >= w.x0 && x <= w.x1 && z >= w.z0 && z <= w.z1 && w.wet(x, z)) return true; return false; };
    static std::unique_ptr<stairs::StairsLayer> sl; if (!sl) { sl = std::make_unique<stairs::StairsLayer>(); sl->worn = !std::getenv("GP_OLDQUAYSTEPS"); sl->terrain = city.terrain.get(); sl->quayWalls = &city.quayWalls; }
    Near n; n.key = tileKeyStr(k.first, k.second); n.tile = cd.tileAt(n.key); if (!n.tile) continue; std::set<double> ed; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if (const TileData* t = cd.tileAt(tileKeyStr(k.first + a, k.second + b))) for (const PackedEdge& e : t->edges) if (ed.insert(e.id).second) n.edges.push_back(&e);
    const auto said = [&](const std::vector<double>& q, double width, bool drawn) {
      const size_t N = q.size() / 3; double L = 0; for (size_t i = 1; i < N; i++) L += std::hypot(q[i * 3] - q[i * 3 - 3], q[i * 3 + 1] - q[i * 3 - 2]);
      const double x = q[(N / 2) * 3], z = q[(N / 2) * 3 + 1]; if (!spots.empty()) { bool in = false; for (auto& s : spots) in |= std::hypot(x - s.x, z - s.z) < s.r; if (!in) return; }
      bool river = false; for (double r : {8., 20., 40., 60.}) for (int a = 0; a < 12 && !river; a++) river = wet(x + r * std::cos(a * M_PI / 6), z + r * std::sin(a * M_PI / 6));
      const double w = std::max(1.6, width) / 2; std::string row; double most = -9, least = 9, rise = std::fabs(q[2] - q[(N - 1) * 3 + 2]); double eA = 0, eB = 0; int up = 0, all = 0;
      double done = 0; for (size_t i = 0; i + 1 < N; i++) { const double ax = q[i * 3], az = q[i * 3 + 1], bx = q[i * 3 + 3], bz = q[i * 3 + 4], l = std::hypot(bx - ax, bz - az), ux = (bx - ax) / std::max(l, .01), uz = (bz - az) / std::max(l, .01);
        for (double s = 0; s < l; s += 1) { const double px = ax + ux * s, pz = az + uz * s, y = q[i * 3 + 2] + (q[i * 3 + 5] - q[i * 3 + 2]) * s / l, g = ground.near(px, pz, y), hl = ground.near(px - uz * (w + .6), pz + ux * (w + .6), y), hr = ground.near(px + uz * (w + .6), pz - ux * (w + .6), y); if (!std::isnan(g)) { most = std::max(most, y - g); least = std::min(least, y - g); all++; up += y - g > .5; } char b[90]; std::snprintf(b, 90, " %.1f/%.1f/%.1f,%.1f", y, g, hl, hr); if ((int)done % 2 == 0) row += b; done++; } }
      eA = q[2] - ground.near(q[0], q[1], q[2]); eB = q[N * 3 - 1] - ground.near(q[N * 3 - 3], q[N * 3 - 2], q[N * 3 - 1]);
      std::printf("STEP%s %s %.6f,%.6f L %5.1f w %.1f rise %5.2f ends %5.2f %5.2f over %5.2f under %5.2f up %d/%d |%s\n", river ? "R" : "-", drawn ? "drawn" : "LEFT-OUT", lat0 + z / KZ, lon0 + x / KX, L, w * 2, rise, eA, eB, most, least, up, all, spots.empty() ? "" : row.c_str()); };
    sl->special = [&](MeshBuilder&, const std::string&, const std::vector<double>& q, double w) { said(q, w, true); };
    std::vector<std::pair<std::vector<quaysteps::P3>, double>> F2; sl->quaySaid = [&](const std::vector<quaysteps::P3>& p, double w, bool ok) { std::vector<double> q; for (auto& a : p) { q.push_back(a.x); q.push_back(a.z); q.push_back(a.y); } said(q, w, ok); if (ok) F2.push_back({p, w}); };
    auto sm = sl->build(n, Rect{k.first * T, k.second * T, (k.first + 1) * T, (k.second + 1) * T}); for (auto& m : sm) solid.add(m.b, true);
    // open drops beside the drawn flights: ground more than a metre over the treads within 1.6 m of the side, nothing between that stands .6 m over it; and treads a metre over the ground without a side
    for (auto& [p, w] : F2) { double open = 0, all = 0, oU = 0, oD = 0; for (size_t i = 0; i + 1 < p.size(); i++) { const double l = std::hypot(p[i + 1].x - p[i].x, p[i + 1].z - p[i].z), dx = (p[i + 1].x - p[i].x) / l, dz = (p[i + 1].z - p[i].z) / l;
        for (double t = .5; t < l; t += 1) for (double s : {-1., 1.}) { const double y = p[i].y + (p[i + 1].y - p[i].y) * t / l, x = p[i].x + dx * t, z = p[i].z + dz * t; const auto g = [&](double o) { return ground.near(x - dz * s * o, z + dx * s * o, y); }; const double h = std::max(g(w / 2 + .9), g(w / 2 + 1.6)), low = g(w / 2 + .9); all++; const double hi = std::max(h, y); if (!(h > y + 1) && !(low < y - 1)) continue;
          bool shut = false; for (double o = w / 2 - .1; o < w / 2 + 2 && !shut; o += .1) { const double q = solid.near(x - dz * s * o, z + dx * s * o, 1e4); shut = !std::isnan(q) && q > hi + .55; } if (!shut) { open++; (h > y + 1 ? oU : oD)++; } } }
      std::printf("SIDE %.6f,%.6f up %.0f down %.0f open %.0f of %.0f m\n", lat0 + p[p.size() / 2].z / KZ, lon0 + p[p.size() / 2].x / KX, oU, oD, open, all); }
    std::fflush(stdout);
  }
}
