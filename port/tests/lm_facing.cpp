// lm_facing — which triangles of the landmarks are seen from the wrong side: the engine culls backs, and a triangle's corners must run against its corners' normals (MeshBuilder::quad). Every manifest entry
// built once as the game builds it (finish and relief included). One line per builder with any: builder  entries  triangles  wrong  of them roofs (normal up)  m2 wrong  m2 of roofs  first place
//   lm_facing paris-centre|san-francisco        (linked as lm_audit)
#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include "city_data.hpp"
#include "../geo/places/tours.hpp"
#include "test_profile.hpp"
#include "landmarks_port.h"
#include "prepare.hpp"
using namespace geo;
static V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
static V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
struct Sum { long n = 0, tri = 0, bad = 0, badUp = 0; double area = 0, badArea = 0, badUpArea = 0; int failed = 0; std::string at; };
int main(int argc, char** argv) {
  const std::string root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "..", city = argc > 1 ? argv[1] : "paris-centre"; CityData cd; cd.setup(root, city); const bool paris = city != "san-francisco";
  std::vector<std::pair<int, int>> ks; for (const Json& t : cd.index["tiles"].a) ks.push_back({(int)t["tx"].n, (int)t["ty"].n});
  std::unordered_map<double, PackedBuilding> ring; std::map<std::pair<int, int>, std::vector<std::pair<double, double>>> road;
  for (size_t i = 0; i < ks.size(); i += 64) for (auto& lt : cd.readSome({ks.begin() + i, ks.begin() + std::min(ks.size(), i + 64)}, 6)) if (lt.present) {
    for (auto* v : {&lt.t.buildings, &lt.t.claimedBuildings}) for (auto& b : *v) { auto it = ring.find(b.id); if (it == ring.end() || it->second.ring.size() < b.ring.size()) ring[b.id] = b; }
    for (auto& e : lt.t.edges) if (!e.foot && !e.tunnel) for (size_t k = 0; k + 1 < e.points.size(); k += 2) road[{(int)std::floor(e.points[k] / 100), (int)std::floor(e.points[k + 1] / 100)}].push_back({e.points[k], e.points[k + 1]});
    cd.terrain->addTile(lt.tx, lt.ty, lt.t.terrain);
  }
  std::vector<std::pair<double, double>> stops; const auto& T = testProfile(paris ? "paris-centre" : "san-francisco").places<geo::places::Tours>(); for (auto& t : T.tours) for (auto& s : t.stops) { const Point p = cd.proj->toLocal({s.lat, s.lon}); stops.push_back({p.x, p.z}); } for (auto& s : T.sights) { const Point p = cd.proj->toLocal({s.lat, s.lon}); stops.push_back({p.x, p.z}); }
  std::fprintf(stderr, "%zu tiles, %zu buildings, %zu stops\n", ks.size(), ring.size(), stops.size());
  std::vector<Json> want; std::function<void(const std::string&, int)> rd = [&](const std::string& f, int d) { if (d > 4) return; Json a; try { a = Json::parse(cityReadFile(root + "/public/landmarks/" + f)); } catch (...) { return; }
    if (a.type == Json::Arr) for (const Json& e : a.a) { if (e.has("include")) rd(e["include"].s, d + 1); else if (e.has("procedural") && lmk::isPorted(e["procedural"].s)) want.push_back(e); } }; rd(cd.profile->id + ".json", 0);
  std::map<std::string, Sum> P; std::mutex mu; std::atomic<size_t> next{0}; const char* only = std::getenv("ONLY");
  auto work = [&] { for (;;) { const size_t i = next++; if (i >= want.size()) return; const Json& j = want[i]; lmk::Input I; I.proc = j["procedural"].s; I.haussmann = paris; if (only && I.proc != only) continue;
    if (j.has("front") && j["front"].type == Json::Num) { I.hasFront = true; I.front = j["front"].n; } if (j.has("size")) { I.hasSize = true; I.sx = j["size"][0].n; I.sz = j["size"][1].n; } if (j.has("height")) { I.hasHeight = true; I.height = j["height"].n; }
    if (j.has("kit") && j["kit"].type == Json::Obj) I.kitJson = j["kit"].dump(); if (j.has("scale")) I.scale = j["scale"].n;
    double x = 0, z = 0; const PackedBuilding* best = nullptr; size_t bn = 0; for (double id : lm::packedIds(j)) if (auto it = ring.find(id); it != ring.end() && it->second.ring.size() > bn) { best = &it->second; bn = it->second.ring.size(); }
    if (best && !(j.has("lat") && I.hasSize)) { I.hasRing = true; I.ring = best->ring; I.buildingHeight = best->height ? *best->height : 30; for (size_t k = 0; k + 1 < bn; k += 2) { x += I.ring[k] * 2 / bn; z += I.ring[k + 1] * 2 / bn; } }
    else if (j.has("lat")) { const Point p = cd.proj->toLocal({j["lat"].n, j["lon"].n}); x = I.pointX = p.x; z = I.pointZ = p.z; I.atPoint = I.hasSize; } else continue;
    lmk::Output o; bool ok = false; try { ok = lmk::build(I, [&](double, double) { return 20.0; }, o); } catch (...) {}
    Sum q; q.n = 1; q.failed = !ok; std::set<std::array<uint32_t, 3>> has; auto turn = [](uint32_t a, uint32_t b, uint32_t c) { return a < b && a < c ? std::array<uint32_t, 3>{a, b, c} : b < c ? std::array<uint32_t, 3>{b, c, a} : std::array<uint32_t, 3>{c, a, b}; }; if (ok) for (size_t t = 0; t + 2 < o.indices.size(); t += 3) has.insert(turn(o.indices[t], o.indices[t + 1], o.indices[t + 2]));
    if (ok) for (size_t t = 0; t + 2 < o.indices.size(); t += 3) { const uint32_t* v = &o.indices[t]; V3 p[3], n{0, 0, 0}; for (int k = 0; k < 3; k++) for (int c = 0; c < 3; c++) { p[k][c] = o.positions[v[k] * 3 + c]; n[c] += o.normals[v[k] * 3 + c] / 3; }
      const V3 f = cross(sub(p[1], p[0]), sub(p[2], p[0])); const double fl = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]), nl = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (fl < 1e-4 || nl < 1e-6) continue; const double c = (f[0] * n[0] + f[1] * n[1] + f[2] * n[2]) / fl / nl; q.tri++; q.area += fl / 2;
      if (c > .2 && !has.count(turn(v[0], v[2], v[1]))) {   // (landmarkSides gives such a one its other side)
        q.bad++; q.badArea += fl / 2; if (n[1] / nl > .3) { q.badUp++; q.badUpArea += fl / 2; } } }
    char w[80]; std::snprintf(w, 80, "%.0f,%.0f", x, z); std::lock_guard<std::mutex> lk(mu); Sum& s = P[I.proc]; if (s.at.empty() && q.bad) s.at = w; s.n++; s.tri += q.tri; s.bad += q.bad; s.badUp += q.badUp; s.area += q.area; s.badArea += q.badArea; s.badUpArea += q.badUpArea; s.failed += q.failed; } };
  std::vector<std::thread> th; for (int i = 0; i < 6; i++) th.emplace_back(work); for (auto& t : th) t.join();
  Sum a; int hit = 0; for (auto& [n, q] : P) { a.n += q.n; a.tri += q.tri; a.bad += q.bad; a.badUp += q.badUp; a.area += q.area; a.badArea += q.badArea; a.badUpArea += q.badUpArea; a.failed += q.failed; if (!q.bad) continue; hit++; std::printf("%s\t%ld\t%ld\t%ld\t%ld\t%.0f\t%.0f\t%s\n", n.c_str(), q.n, q.tri, q.bad, q.badUp, q.badArea, q.badUpArea, q.at.c_str()); }
  std::printf("ALL %s: %ld entries (%d not built), %zu builders, %d with wrong triangles; %ld triangles, %ld wrong, %ld of them roofs; %.0f m2 of %.0f wrong, roofs %.0f\n", city.c_str(), a.n, a.failed, P.size(), hit, a.tri, a.bad, a.badUp, a.badArea, a.area, a.badUpArea);
}
