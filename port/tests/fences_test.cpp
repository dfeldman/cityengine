// fences_test REPO CITY [LAT LON R] : real tiles, metres by part, greens by kind, crossings with ways (must be 0), triangles by part
#include <cstdio>
#include <map>
#include <set>
#include "tile_full.hpp"
#include "city_data.hpp"
#include "furniture_fine.hpp"
#include "fences.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string root = argv[1], name = argv[2]; const bool paris = name.find("san-f") == std::string::npos; const double R = argc > 5 ? atof(argv[5]) : 1500;
  const std::string dir = root + "/public/cities/" + name + "/v3/"; const Json index = Json::parse(cityReadFile(dir + "index.json")); const double T = index["tile"].n;
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]}; const Projection proj({index["origin"]["lat"].n, index["origin"]["lon"].n}); const auto c = proj.toLocal({atof(argv[3]), atof(argv[4])});
  for (int p = 0; p < fence::PARTS; p++) std::printf("%s %zu/%zu  ", fence::partName(p), fence::build(p, true).i.size() / 3, fence::build(p, false).i.size() / 3); std::puts("(triangles near/far)"); int fat = 0; for (int p = 0; p < fence::PARTS; p++) { const size_t a = fence::build(p, true).i.size() / 3, b = fence::build(p, false).i.size() / 3; const size_t sides = p == fence::BED_IRON || p == fence::BED_ARCS ? 4 : 1; fat += a > 150 * sides || b > 45 * sides || !b;   /* (a tree bed's fence is one piece of four sides since 150829bb, the others are one panel) */ }
  const auto pts = [](const std::vector<double>& f) { std::vector<fence::Pt> q; for (size_t i = 0; i + 1 < f.size(); i += 2) q.push_back({f[i], f[i + 1]}); return q; };
  std::map<std::string, double> mapped, kinds; std::vector<fence::Line> rails; const Json& ws = index["legacy"]["walls"]; if (ws.type == Json::Arr) for (const Json& w : ws.a) { std::vector<double> f; for (const Json& v : w["points"].a) f.push_back(v.n); std::vector<fence::Pt> q; for (const auto& o : unpackPoints(f)) q.push_back({o.x, o.z}); double l = 0; for (size_t i = 1; i < q.size(); i++) l += std::hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z); const std::string r = w["railing"].type == Json::Str ? w["railing"].s : "-"; mapped[r] += l; if (r != "-" && r != "wall" && r != "retaining" && q.size() > 1) { const int p = paris ? (fence::h01(q[0].x) < .5 ? 0 : 2) : 13; rails.push_back({q, false, p, fence::postOf(p), q[0].x, true}); } }
  for (auto& k : mapped) std::printf("mapped, whole city: %s %.0f m\n", k.first.c_str(), k.second);
  const int cx = (int)std::floor(c.x / T), cz = (int)std::floor(c.z / T), n = (int)std::ceil(R / T); std::map<std::pair<int, int>, TileData> tiles; for (int x = cx - n - 1; x <= cx + n + 1; x++) for (int z = cz - n - 1; z <= cz + n + 1; z++) { std::string t; if (readTileText(dir + std::to_string(x) + "_" + std::to_string(z) + ".json", t)) tiles[{x, z}] = adaptTile(Json::parse(t), idx); }
  std::map<int, double> m; long cross = 0, panels = 0; double nearT = 0;
  for (int x = cx - n; x <= cx + n; x++) for (int z = cz - n; z <= cz + n; z++) { if (!tiles.count({x, z})) continue; std::vector<fence::Way> ways; std::vector<std::vector<fence::Pt>> houses; std::vector<fence::Line> lines;
    for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) { const auto it = tiles.find({x + i, z + j}); if (it == tiles.end()) continue; for (const auto& e : it->second.edges) if (!e.tunnel && !e.bridge && !e.bore) { std::vector<fence::Pt> q; for (const auto& o : unpackPoints(e.points)) q.push_back({o.x, o.z}); ways.push_back({q, e.width / 2, e.foot ? 0 : e.walk}); } for (const auto& b : it->second.buildings) houses.push_back(pts(b.ring)); }
    const TileData& t = tiles[{x, z}]; std::vector<std::pair<fence::Pt, fence::Pt>> here; for (const auto& l : rails) for (size_t q = 1; q < l.p.size(); q++) if (std::floor(l.p[q - 1].x / T) == x && std::floor(l.p[q - 1].z / T) == z) here.push_back({l.p[q - 1], l.p[q]}); fence::joined(paris, here, lines);
    for (const auto& a : t.areas) kinds[a.kind] += std::fabs(fence::area2(pts(a.ring))) / 2; fence::greens(paris, t.areas, lines); fence::courts(t.courts, lines);
    fence::lay(lines, ways, houses, [](double, double) { return 0.; }, [&](double a, double b) { return std::floor(a / T) == x && std::floor(b / T) == z; }, T, [&](const fence::Put& p) { { static std::map<int, int> n; if ((p.part == 0 || p.part == 11) && ++n[p.part] % 60 == 30 && n[p.part] < 400) { const auto g = proj.toLatLon({p.x, p.z}); std::printf("eg part %d ll=%.6f,%.6f faces %.0f\n", p.part, g.lat, g.lon, std::fmod(p.yaw * 180 / M_PI + 720, 360)); } } const double l = std::hypot(p.b.x - p.a.x, p.b.z - p.a.z); if (l < .01) return; panels++; m[p.part] += l; for (const auto& w : ways) for (size_t q = 1; q < w.p.size(); q++) if (fence::cross(p.a, p.b, w.p[q - 1], w.p[q])) { cross++; q = w.p.size(); } });
  }
  std::printf("%s, %zu tiles of %.0f m: %ld panels, crossings %ld\n", name.c_str(), tiles.size(), T, panels, cross); for (auto& k : m) std::printf("  %s %.0f m\n", fence::partName(k.first), k.second); for (auto& k : kinds) std::printf(" %s:%.0f", k.first.c_str(), k.second); std::puts(" (m2 by kind)"); long tri = 0; for (auto& k : m) if (k.first < 1000) tri += (long)(k.second / 2 * fence::build(k.first, false).i.size() / 3); std::printf("too heavy %d; far triangles %ld in all\n", fat, tri); return cross != 0 || fat;
}
