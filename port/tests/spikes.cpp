// spikes — bare ground standing on end in the open, and road surface dropped with nothing over the hole; whole cities, by cause.
//   tools/ml1.sh build spikes ; tools/ml1.sh run 'ENGINE_REPO=/scratch/ce bin/spikes CITY [lat,lon,radius | @x,z,radius …]'   (EVERY=k PART=i as in wall_poke; DUMP=1 each triangle; build/live/notes/spikes-scan.sh TAG adds up the parts)
// A spike: a triangle of the tile's ground steeper than 70 degrees and over 1 m high with no wall, house or other upright thing within .5 m before its face.
#include <cstdio>
#include <cstdlib>
#include <set>
#include <sstream>
#include <fstream>
#include <functional>
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <regex>
#include <deque>
#include <list>
#include <any>
#include <variant>
#include <random>
#include <iomanip>
#define private public   // (Terrain::dataHeightAt)
#include "terrain.hpp"
#undef private
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "bridge_structures.hpp"
#include "quays.hpp"
#include "ground_conform.hpp"
#include "ride/ridebin.hpp"
#include "ride/stairs.hpp"
using namespace geo;
struct Tris { static constexpr double C = 4; std::unordered_map<int64_t, std::vector<uint32_t>> at; std::vector<std::array<float, 9>> tri; static int64_t key(int a, int c) { return ((int64_t)a << 32) ^ (uint32_t)c; }
  void add(const MeshBuilder& m, bool tops) { for (size_t i = 0; i + 2 < m.indices.size(); i += 3) { if (tops && m.normals[m.indices[i] * 3 + 1] < .05) continue; std::array<float, 9> t; for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) t[k * 3 + q] = (float)m.positions[m.indices[i + k] * 3 + q]; const uint32_t id = (uint32_t)tri.size(); tri.push_back(t);
      const float x0 = std::min({t[0], t[3], t[6]}), x1 = std::max({t[0], t[3], t[6]}), z0 = std::min({t[2], t[5], t[8]}), z1 = std::max({t[2], t[5], t[8]}); if ((x1 - x0) * (z1 - z0) > 1e6) continue; for (int a = (int)std::floor(x0 / C); a <= (int)std::floor(x1 / C); a++) for (int c = (int)std::floor(z0 / C); c <= (int)std::floor(z1 / C); c++) at[key(a, c)].push_back(id); } }
  /** the surface nearest to height h; NAN: none */
  double near(double x, double z, double h) const { auto it = at.find(key((int)std::floor(x / C), (int)std::floor(z / C))); double best = NAN; if (it == at.end()) return best; for (uint32_t i : it->second) { const auto& t = tri[i]; const double d = (double)(t[3] - t[0]) * (t[8] - t[2]) - (double)(t[5] - t[2]) * (t[6] - t[0]); if (std::fabs(d) < 1e-6) continue; const double u = ((x - t[0]) * (t[8] - t[2]) - (z - t[2]) * (t[6] - t[0])) / d, v = ((double)(t[3] - t[0]) * (z - t[2]) - (t[5] - t[2]) * (x - t[0])) / d; if (u < -1e-3 || v < -1e-3 || u + v > 1.001) continue; const double q = t[1] + u * (t[4] - t[1]) + v * (t[7] - t[1]); if (!(std::fabs(q - h) >= std::fabs(best - h))) best = q; } return best; } };
/** does the segment p + d t (t 0 to 1) meet a triangle? */
static bool hits(const std::array<float, 9>& t, const double* p, const double* d) { const double e1[3] = {t[3] - t[0], t[4] - t[1], t[5] - t[2]}, e2[3] = {t[6] - t[0], t[7] - t[1], t[8] - t[2]}, h[3] = {d[1] * e2[2] - d[2] * e2[1], d[2] * e2[0] - d[0] * e2[2], d[0] * e2[1] - d[1] * e2[0]}, a = e1[0] * h[0] + e1[1] * h[1] + e1[2] * h[2];
  if (std::fabs(a) < 1e-9) return false; const double s[3] = {p[0] - t[0], p[1] - t[1], p[2] - t[2]}, u = (s[0] * h[0] + s[1] * h[1] + s[2] * h[2]) / a; if (u < -.01 || u > 1.01) return false; const double q[3] = {s[1] * e1[2] - s[2] * e1[1], s[2] * e1[0] - s[0] * e1[2], s[0] * e1[1] - s[1] * e1[0]}, v = (d[0] * q[0] + d[1] * q[1] + d[2] * q[2]) / a; if (v < -.01 || u + v > 1.01) return false; const double r = (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) / a; return r >= -.05 && r <= 1; }
int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "san-francisco", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine"; const bool dump = std::getenv("DUMP") != nullptr;
  tune::load(root + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  if (std::getenv("STEPWALLS")) stepwall::ON = true;
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in; std::vector<std::pair<int, int>> want; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  City city(cd.index, cd.regions, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  struct Spot { double x, z, r; }; std::vector<Spot> spots; for (int i = 2; i < argc; i++) { double la, lo, r = 120; if (argv[i][0] == '@') { std::sscanf(argv[i] + 1, "%lf,%lf,%lf", &la, &lo, &r); spots.push_back({la, lo, r}); } else { std::sscanf(argv[i], "%lf,%lf,%lf", &la, &lo, &r); spots.push_back({(lo - lon0) * KX, (la - lat0) * KZ, r}); } }
  const auto read = [&](int tx, int tz, int R) { std::vector<std::pair<int, int>> need; for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (avail.count({tx + x, tz + z}) && in.insert({tx + x, tz + z}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  if (spots.empty()) { const int k = std::getenv("EVERY") ? std::atoi(std::getenv("EVERY")) : 1, p = std::getenv("PART") ? std::atoi(std::getenv("PART")) : 0; int i = 0; for (auto& q : avail) if (i++ % k == p) want.push_back(q); }
  else for (auto& s : spots) for (int a = (int)std::floor((s.x - s.r) / T); a <= (int)std::floor((s.x + s.r) / T); a++) for (int b = (int)std::floor((s.z - s.r) / T); b <= (int)std::floor((s.z + s.r) / T); b++) if (avail.count({a, b})) want.push_back({a, b});
  std::map<std::string, std::array<double, 3>> sum; struct P { double m, x, z, up; std::string what; }; std::map<std::string, P> worst; std::vector<std::array<double, 10>> dropped; DROPPED = &dropped;
  for (auto& k : want) { read(k.first, k.second, 2); FurnitureOut F; std::string err; dropped.clear(); TileBuild tb = buildTileFull(city, tileKeyStr(k.first, k.second), F, &err); const auto lost = dropped; if (!std::getenv("RAW")) conform::tile(tb, city);
    { static std::unique_ptr<quays::QuaysLayer> ql; if (!ql) ql = std::make_unique<quays::QuaysLayer>(*city.terrain, city.water, city.region["riverDrop"].num(0), city.region["lowerQuays"], city.quayWalls); ql->steps = &city.stepWalls;
      Near n; n.key = tileKeyStr(k.first, k.second); n.tile = cd.tileAt(n.key); std::set<double> ed, ra, br; if (n.tile) { for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if (const TileData* t = cd.tileAt(tileKeyStr(k.first + a, k.second + b))) { for (const PackedEdge& e : t->edges) if (ed.insert(e.id).second) n.edges.push_back(&e); for (const PackedRail& r : t->rails) if (ra.insert(r.id).second) n.rails.push_back(&r); for (const PackedBuilding& q : t->buildings) n.buildings.push_back(&q); for (const PackedBridge& q : t->bridges) if (br.insert(q.id).second) n.bridges.push_back(&q); }
        std::vector<quays::Planting> pl; for (auto& m : ql->build(n, Rect{k.first * T, k.second * T, (k.first + 1) * T, (k.second + 1) * T}, pl)) if (m.mat == "cartoonQuay") tb.meshes.push_back(std::move(m)); } }
    Tris hide, base, top; for (auto& m : tb.meshes) { if (m.mat == "occluder") continue; if (conform::bare(m)) base.add(m.b, true); else { if (!conform::lies(m)) hide.add(m.b, false); if (m.mat.rfind("road:", 0) == 0 || m.mat == "cartoonDeck" || m.mat == "water" || m.mat.rfind("facade:", 0) == 0) top.add(m.b, true); } }
    auto& t = *city.terrain; const auto inSpot = [&](double x, double z) { if (spots.empty()) return true; for (auto& q : spots) if (std::hypot(x - q.x, z - q.z) < q.r) return true; return false; };
    if (std::getenv("MAP")) { double x0, z0, st; int n; std::sscanf(std::getenv("MAP"), "%lf,%lf,%lf,%d", &x0, &z0, &st, &n); if ((int)std::floor(x0 / T) == k.first && (int)std::floor(z0 / T) == k.second) { std::printf("step %.2f\n", t.stepAt(x0, z0)); for (int pass = 0; pass < 5; pass++) { std::printf("%s from x %.1f z %.1f every %.1f\n", (const char*[]){"data", "height - data", "wall side, C cut", "uppermost standing thing", "drawn road layers"}[pass], x0, z0, st); for (int j = 0; j < n; j++) { for (int i = 0; i < n; i++) { const double x = x0 + i * st, z = z0 + j * st, d = t.dataHeightAt(x, z); if (pass == 0) std::printf("%5.1f", d); else if (pass == 1) std::printf("%5.1f", t.heightAt(x, z) - d); else if (pass == 2) std::printf("%3.0f%s", t.walls() ? t.walls()->side(x, z, t.stepAt(x, z)) : 0, t.cut() && t.cut()(x, z) ? "C" : t.grade() && t.grade()(x, z) ? "g" : " "); else std::printf("%5.1f", (pass == 3 ? hide : top).near(x, z, 1e4)); } std::printf("\n"); } } } }
    const auto bad = [&](const std::string& kind, double m, double up, double x, double z, const std::string& what) { auto& S = sum[kind]; S[0] += 1; S[1] += m; S[2] = std::max(S[2], up); P& w = worst[kind.substr(0, 5) + std::to_string((int)std::floor(x / 25)) + "|" + std::to_string((int)std::floor(z / 25))]; w.m += m; if (up > w.up) { w.up = up; w.x = x; w.z = z; w.what = kind + " " + what; } };
    for (auto& m : tb.meshes) { if (!conform::lies(m) || m.name.rfind("markings:", 0) == 0) continue; const MeshBuilder& b = m.b;
      for (size_t i = 0; i + 2 < b.indices.size(); i += 3) { double p[3][3], lo = 1e9, hi = -1e9, c[3] = {0, 0, 0}; for (int a = 0; a < 3; a++) for (int d = 0; d < 3; d++) { p[a][d] = b.positions[b.indices[i + a] * 3 + d]; c[d] += p[a][d] / 3; if (d == 1) { lo = std::min(lo, p[a][1]); hi = std::max(hi, p[a][1]); } }
        if (hi - lo < 1 || !inSpot(c[0], c[2])) continue; double u[3], v[3]; for (int d = 0; d < 3; d++) { u[d] = p[1][d] - p[0][d]; v[d] = p[2][d] - p[0][d]; } double n[3] = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]}; const double l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (l < 1e-6) continue; if (n[1] < 0) for (double& q : n) q = -q; if (n[1] / l > .342) continue;   // (over 70 degrees)
        const double nh = std::hypot(n[0], n[2]), dx = n[0] / nh, dz = n[2] / nh, w = l / 2 / (hi - lo);   // dx, dz: downhill; w: its mean width in metres
        const double from[3] = {c[0], c[1], c[2]}, dir[3] = {dx * .5, 0, dz * .5}; bool hid = false; for (int a = (int)std::floor(std::min(c[0], c[0] + dir[0]) / 4); !hid && a <= (int)std::floor(std::max(c[0], c[0] + dir[0]) / 4); a++) for (int e = (int)std::floor(std::min(c[2], c[2] + dir[2]) / 4); !hid && e <= (int)std::floor(std::max(c[2], c[2] + dir[2]) / 4); e++) if (auto it = hide.at.find(Tris::key(a, e)); it != hide.at.end()) for (uint32_t q : it->second) if (hits(hide.tri[q], from, dir)) { hid = true; break; }
        if (hid) { sum["hidden"][0]++; sum["hidden"][1] += w; continue; }
        const double R = .5, X0 = c[0] - dx * R, Z0 = c[2] - dz * R, X1 = c[0] + dx * R, Z1 = c[2] + dz * R, h = hi - lo; const auto rise = [&](auto f) { return f(X0, Z0) - f(X1, Z1); }; const double dD = rise([&](double x, double z) { return t.dataHeightAt(x, z); }), dR = rise([&](double x, double z) { return t.rawHeightAt(x, z); }), dH = rise([&](double x, double z) { return t.heightAt(x, z); });
        const auto cut = [&](double x, double z) { return t.cut() && t.cut()(x, z); }; const bool ct = cut(X0, Z0) || cut(X1, Z1); const std::string why = dH < .5 * h ? "notheight" : ct && dR < .5 * h ? "cut" : dD > .6 * h ? "data" : dR > .5 * h ? (t.walls() && t.walls()->side(c[0], c[2], t.stepAt(c[0], c[2])) != 0 ? "wall" : "wallend/river/shore") : "grade";
        if (dump) std::printf("TRI %-20s y %.2f to %.2f at %.2f %.2f down %.2f %.2f w %.2f  data %.2f raw %.2f height %.2f side %.0f %.0f %.0f %s\n", m.name.c_str(), lo, hi, c[0], c[2], dx, dz, w, dD, dR, dH, t.walls() ? t.walls()->side(X0, Z0, t.stepAt(X0, Z0)) : 0, t.walls() ? t.walls()->side(c[0], c[2], t.stepAt(c[0], c[2])) : 0, t.walls() ? t.walls()->side(X1, Z1, t.stepAt(X1, Z1)) : 0, why.c_str());
        bad("SPIKE " + why, w, h, c[0], c[2], m.name); } }
    for (auto& d : lost) { const double x = (d[0] + d[3] + d[6]) / 3, z = (d[2] + d[5] + d[8]) / 3, y = (d[1] + d[4] + d[7]) / 3, A = std::fabs((d[3] - d[0]) * (d[8] - d[2]) - (d[5] - d[2]) * (d[6] - d[0])) / 2; if (!inSpot(x, z) || d[9] == OVERLAY_MAX_GRADE || A < 1e-4) continue; const double q = top.near(x, z, y), g = base.near(x, z, 1e4); if (!std::isnan(q) && q > (std::isnan(g) ? -1e9 : g - .05)) continue;
      const double hi = std::max({d[1], d[4], d[7]}) - std::min({d[1], d[4], d[7]}); if (dump) std::printf("HOLE at %.2f %.2f y %.2f rise %.2f area %.3f\n", x, z, y, hi, A); bad(d[9] == ROAD_MAX_GRADE ? "HOLE road m2" : "HOLE walk m2", A, hi, x, z, ""); }
  }
  for (auto& q : sum) std::printf("SUM\t%s\t%.0f\t%.2f\t%.2f\n", q.first.c_str(), q.second[0], q.second[1], q.second[2]);
  for (auto& q : worst) std::printf("AT\t%.2f\t%.2f\t%.1f\t%.1f\t%s\n", q.second.m, q.second.up, q.second.x, q.second.z, q.second.what.c_str());
}
