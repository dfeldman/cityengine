// tunnel_room_test: nothing solid in the clear room of a tube.   tunnel_room_test [CITY...]
// The room: from 1.2 m over the floor (a wall reaches far higher) to the vault, wall to wall (.8 m clear of it: the cut leaves slivers along the walkway), mouth to mouth, along every rideable tube. Against it: every triangle the tiles draw (ground, walls, buildings, street things) and the tubes' own portals.
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include "../godot/src/landmarks_port.h"   // (its .cpp is linked beside it: tools/check.sh)
#include "furniture_fine.hpp"
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
using namespace geo;
#include "ground_conform.hpp"
#include "ride/ridebin.hpp"
#include "ride/route.hpp"
static int bad = 0;
struct Found { int n = 0; double a0 = 1e9, a1 = -1e9, o0 = 1e9, o1 = -1e9, h0 = 1e9, h1 = -1e9, g0 = 1e9, g1 = -1e9; };
static void test(const std::string& root, const std::string& name) {
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); cd.forgets = false; const ride::RideGraph g = ride::loadRide(root + "/public/cities/" + name + "/v3");
  std::set<std::pair<int, int>> have, need, build; for (auto& t : cd.index["tiles"].a) have.insert({(int)t["ty"].n, (int)t["tx"].n});
  for (auto& e : g.edgeList) if (e.bore && !e.foot && !ride::carsOnly(e)) for (size_t i = 0; i + 1 < e.points.size(); i++) { const auto &a = e.points[i], &b = e.points[i + 1]; const int n = 1 + (int)(std::hypot(b.x - a.x, b.z - a.z) / 20);
      for (int k = 0; k <= n; k++) { const auto [x, z] = cd.tileOf(a.x + (b.x - a.x) * k / n, a.z + (b.z - a.z) * k / n); if (have.count({z, x})) build.insert({z, x}); } }
  for (auto [z, x] : build) for (int i = -2; i <= 2; i++) for (int j = -2; j <= 2; j++) if (have.count({z + i, x + j})) need.insert({z + i, x + j});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); std::vector<PackedEdge> edges; std::set<double> once;
  std::set<std::pair<int, int>> xz; for (auto [z, x] : need) xz.insert({x, z});   // (readSome asks (tx, ty))
  auto tiles = cd.readSome({xz.begin(), xz.end()}, 4); cd.ingest(tiles); for (auto& lt : tiles) if (lt.present) { city.ingest(lt.t); for (auto& e : lt.t.edges) if (e.bore && !e.foot && once.insert(e.id).second) edges.push_back(e); }
  tunnels::Tunnels T(cd.terrain.get(), portals::stylesOf(cd.profile->places<places::TunnelStyles>())); T.fit = true; T.add(edges); T.rebuild();
  std::vector<double> least(T.tunnels.size(), 1e9); std::vector<std::array<double, 4>> box;
  for (size_t k = 0; k < T.tunnels.size(); k++) { auto& t = T.tunnels[k]; for (auto& e : edges) if (t.edges.count(e.id)) least[k] = std::min(least[k], tunnels::leastClear(e)); std::array<double, 4> b{1e9, 1e9, -1e9, -1e9};
    for (auto& p : t.line) b = {std::min(b[0], p.x - t.section.half), std::min(b[1], p.z - t.section.half), std::max(b[2], p.x + t.section.half), std::max(b[3], p.z + t.section.half)}; box.push_back(b); }
  std::map<std::string, Found> found;
  const auto check = [&](const std::string& what, const MeshBuilder& m, size_t own, size_t only = (size_t)-1) {
    const auto& P = m.positions; const auto& I = m.indices;
    for (size_t i = 0; i + 2 < I.size(); i += 3) { const double* v[3] = {&P[I[i] * 3], &P[I[i + 1] * 3], &P[I[i + 2] * 3]};
      const double x0 = std::min({v[0][0], v[1][0], v[2][0]}), x1 = std::max({v[0][0], v[1][0], v[2][0]}), z0 = std::min({v[0][2], v[1][2], v[2][2]}), z1 = std::max({v[0][2], v[1][2], v[2][2]});
      for (size_t k = 0; k < T.tunnels.size(); k++) { if (k == own || (only != (size_t)-1 && k != only) || x1 < box[k][0] || x0 > box[k][2] || z1 < box[k][1] || z0 > box[k][3]) continue; const auto& t = T.tunnels[k]; const double L = t.cum.back();
        double most = 0; for (int q = 0; q < 3; q++) most = std::max(most, std::hypot(v[q][0] - v[(q + 1) % 3][0], v[q][1] - v[(q + 1) % 3][1], v[q][2] - v[(q + 1) % 3][2])); const int n = std::min(120, 1 + (int)(most / 0.3)); bool hit = false; Found* f = nullptr;
        for (int a = 0; a <= n; a++) for (int b = 0; a + b <= n; b++) { const double u = (double)a / n, w = (double)b / n; double p[3]; for (int e = 0; e < 3; e++) p[e] = v[0][e] * (1 - u - w) + v[1][e] * u + v[2][e] * w;
          const auto near = tunnels::nearest(t.line, t.cum, {p[0], p[2]}); if (near.off > t.section.half - 0.8 || near.along < 0.05 || near.along > L - 0.05) continue;
          const double h = p[1] - tunnels::interp(t.cum, t.ys, near.along); if (h < 1.2) continue; const auto top = t.section.top(near.off); if (!top || h > std::min(least[k], *top * tunnels::Tunnels::topAt(t.tops, near.along)) - 0.3) continue;
          if (!f) f = &found[t.name + " " + std::to_string((int)L) + " m: " + what]; hit = true; f->a0 = std::min(f->a0, near.along); f->a1 = std::max(f->a1, near.along); f->o0 = std::min(f->o0, near.off); f->o1 = std::max(f->o1, near.off); f->h0 = std::min(f->h0, h); f->h1 = std::max(f->h1, h); const double g = cd.heightAt(p[0], p[2]) - (p[1] - h); f->g0 = std::min(f->g0, g); f->g1 = std::max(f->g1, g); }
        if (hit) f->n++; } }
  };
  for (auto [z, x] : build) { FurnitureOut F; std::string err; TileBuild tb = buildTileFull(city, tileKeyStr(x, z), F, &err); conform::tile(tb, city); for (auto& m : tb.meshes) if (m.mat != "occluder" && m.mat.find("shadow") == std::string::npos) check(m.name.substr(0, m.name.find(':')) + " [" + m.mat + "]", m.b, (size_t)-1); }
  // the landmarks placed at a point (painted tunnel mouths among them), as the game draws them: cut out of the tubes
  { std::vector<Json> want; std::function<void(const std::string&, int)> rd = [&](const std::string& f, int d) { if (d > 4) return; Json a; try { a = Json::parse(cityReadFile(root + "/public/landmarks/" + f)); } catch (...) { return; }
      if (a.type == Json::Arr) for (const Json& e : a.a) { if (e.has("include")) rd(e["include"].s, d + 1); else if (e.has("procedural") && lmk::isPorted(e["procedural"].s) && e.has("lat") && e.has("lon") && e.has("size")) want.push_back(e); } }; rd(cd.profile->id + ".json", 0);
    int built = 0, cut = 0; for (const Json& j : want) { const Point p = cd.proj->toLocal({j["lat"].n, j["lon"].n}); const double r = std::hypot(j["size"][0].n, j["size"][1].n); bool near = false; for (auto& b : box) near |= p.x > b[0] - r && p.x < b[2] + r && p.z > b[1] - r && p.z < b[3] + r; if (!near) continue;
      lmk::Input I; I.proc = j["procedural"].s; I.haussmann = name != "san-francisco"; I.hasSize = I.atPoint = true; I.sx = j["size"][0].n; I.sz = j["size"][1].n; I.pointX = p.x; I.pointZ = p.z; if (j.has("front") && j["front"].type == Json::Num) { I.hasFront = true; I.front = j["front"].n; } if (j.has("height")) { I.hasHeight = true; I.height = j["height"].n; } if (j.has("scale")) I.scale = j["scale"].n; if (j.has("kit") && j["kit"].type == Json::Obj) I.kitJson = j["kit"].dump();
      lmk::Output o; try { if (!lmk::build(I, [&](double x, double z) { return city.terrain->heightAt(x, z); }, o)) continue; } catch (...) { continue; } MeshBuilder m; m.positions = std::move(o.positions); m.normals = std::move(o.normals); m.uvs = std::move(o.uvs); m.colors = std::move(o.colors); m.indices = std::move(o.indices);
      built++; static const bool raw = std::getenv("NO_CUT") != nullptr; if (const size_t c = raw ? 0 : borecut::model(m, city.boresSeen, *city.profile)) { cut++; std::printf("  opened: %s, %zu triangles\n", j["name"].s.c_str(), c); } check("landmark " + j["name"].s, m, (size_t)-1); }
    std::printf("  %d landmarks near a tube, %d of them opened\n", built, cut); }
  for (size_t k = 0; k < T.tunnels.size(); k++) { auto& t = T.tunnels[k]; if (t.mass) check("own portal mass", *t.mass, (size_t)-1); for (auto& m : t.mouths) check("portal face", m.portal, (size_t)-1); check("another tube", t.tube, k);
    std::printf("  %-34s %4.0f m, tube %zu triangles\n", t.name.c_str(), t.cum.back(), t.tube.indices.size() / 3); }
  int n = 0, twin = 0; for (auto& [what, f] : found) { std::printf("  %-90s %4d tri, along %.1f..%.1f off %.1f..%.1f up %.1f..%.1f ground %.1f..%.1f\n", what.c_str(), f.n, f.a0, f.a1, f.o0, f.o1, f.h0, f.h1, f.g0, f.g1); const std::string tube = what.substr(0, what.find(':')); int same = 0; for (auto& t : T.tunnels) same += tube.rfind(t.name + " " + std::to_string((int)t.cum.back()) + " m", 0) == 0 || (!t.name.empty() && tube.rfind(t.name + " ", 0) == 0);
    // the tunnels' own shells: the other bore of a pair standing in this one, or a mouth's roof under a lid lower than the way needs
    const bool shell = what.find("another tube") != std::string::npos || (what.find("portal face") != std::string::npos && (same > 1 || f.h0 >= 3.2)); if (shell) twin += f.n; else n += f.n; }
  std::printf("%s: %zu tunnels, %zu tiles: %d triangles in the clear room; %d of the tunnels' own shells (two bores too close, or a lid too low: the bake's)\n", name.c_str(), T.tunnels.size(), build.size(), n, twin); bad += n + T.tunnels.empty();
}
int main(int argc, char** argv) {
  const std::string root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : ".";
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  if (argc > 1) for (int i = 1; i < argc; i++) test(root, argv[i]); else test(root, "paris-centre"), test(root, "san-francisco");
  std::printf("%s\n", bad ? "tunnel_room_test FAILED" : "0 mismatches, ok"); return bad != 0;
}
