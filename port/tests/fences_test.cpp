// fences_test REPO CITY [LAT LON R] : real tiles, metres by part, greens by kind, crossings with ways (must be 0), triangles by part
#include <cstdio>
#include <map>
#include <set>
#include "tile_full.hpp"
#include "city_data.hpp"
#include "fence_parts.hpp"
#include "fences.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const std::string root = argv[1], name = argv[2]; const bool paris = name.find("san-f") == std::string::npos; const double R = argc > 5 ? atof(argv[5]) : 1500;
  const std::string dir = root + "/public/cities/" + name + "/v3/"; const Json index = Json::parse(cityReadFile(dir + "index.json")); const double T = index["tile"].n;
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]}; const Projection proj({index["origin"]["lat"].n, index["origin"]["lon"].n}); const auto c = proj.toLocal({atof(argv[3]), atof(argv[4])});
  for (int p = 0; p < fence::PARTS; p++) std::printf("%s %zu/%zu  ", fence::partName(p), fence::build(p, true).i.size() / 3, fence::build(p, false).i.size() / 3); std::puts("(triangles near/far)");
  const auto pts = [](const std::vector<double>& f) { std::vector<fence::Pt> q; for (size_t i = 0; i + 1 < f.size(); i += 2) q.push_back({f[i], f[i + 1]}); return q; };
  std::map<std::string, double> mapped, kinds; std::vector<fence::Line> rails; const Json& ws = index["legacy"]["walls"]; if (ws.type == Json::Arr) for (const Json& w : ws.a) { std::vector<double> f; for (const Json& v : w["points"].a) f.push_back(v.n); std::vector<fence::Pt> q; for (const auto& o : unpackPoints(f)) q.push_back({o.x, o.z}); double l = 0; for (size_t i = 1; i < q.size(); i++) l += std::hypot(q[i].x - q[i - 1].x, q[i].z - q[i - 1].z); const std::string r = w["railing"].type == Json::Str ? w["railing"].s : "-"; mapped[r] += l; if (r != "-" && r != "wall" && r != "retaining" && q.size() > 1) { const int p = paris ? (fence::h01(q[0].x) < .5 ? 0 : 2) : 13; rails.push_back({q, false, p, fence::postOf(p), q[0].x, true}); } }
  for (auto& k : mapped) std::printf("mapped, whole city: %s %.0f m\n", k.first.c_str(), k.second);
  const int cx = (int)std::floor(c.x / T), cz = (int)std::floor(c.z / T), n = (int)std::ceil(R / T); std::map<std::pair<int, int>, TileData> tiles; for (int x = cx - n - 1; x <= cx + n + 1; x++) for (int z = cz - n - 1; z <= cz + n + 1; z++) { std::string t; if (readTileText(dir + std::to_string(x) + "_" + std::to_string(z) + ".json", t)) tiles[{x, z}] = adaptTile(Json::parse(t), idx); }
  std::map<int, double> m; long cross = 0, panels = 0; double nearT = 0;
  for (int x = cx - n; x <= cx + n; x++) for (int z = cz - n; z <= cz + n; z++) { if (!tiles.count({x, z})) continue; std::vector<fence::Way> ways; std::vector<std::vector<fence::Pt>> houses; std::vector<fence::Line> lines;
    for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) { const auto it = tiles.find({x + i, z + j}); if (it == tiles.end()) continue; for (const auto& e : it->second.edges) if (!e.tunnel && !e.bridge && !e.bore) { std::vector<fence::Pt> q; for (const auto& o : unpackPoints(e.points)) q.push_back({o.x, o.z}); ways.push_back({q, e.width / 2, e.foot ? 0 : e.walk}); } for (const auto& b : it->second.buildings) houses.push_back(pts(b.ring)); }
    for (const auto& l : rails) for (const auto& p : l.p) if (std::fabs(p.x - (x + .5) * T) < T && std::fabs(p.z - (z + .5) * T) < T) { lines.push_back(l); break; }
    const TileData& t = tiles[{x, z}]; for (const auto& a : t.areas) { auto q = pts(a.ring); const double s = std::fabs(fence::area2(q)) / 2; kinds[a.kind] += s; static const std::set<std::string> G{"park", "garden", "grass", "green", "cemetery", "lawn", "flowerbed"}; if (!G.count(a.kind)) continue; const int p = fence::greenPart(paris, s, a.of ? a.of : a.ring[0]); if (p >= 0) lines.push_back({q, true, p, fence::postOf(p), a.of, false}); }
    for (const auto& k : t.courts) { if (fence::h01(k.x) >= fence::FENCE_DENSITY) continue; const double u = k.len / 2 + 2, v = k.wid / 2 + 2, sn = std::sin(k.heading), cs = std::cos(k.heading); std::vector<fence::Pt> q; for (auto [a, b] : {std::pair{-1., -1.}, {1., -1.}, {1., 1.}, {-1., 1.}}) q.push_back({k.x + sn * u * a + cs * v * b, k.z + cs * u * a - sn * v * b}); lines.push_back({q, true, 11, 12, k.x, false}); }
    fence::lay(lines, ways, houses, [](double, double) { return 0.; }, [&](double a, double b) { return std::floor(a / T) == x && std::floor(b / T) == z; }, T, [&](const fence::Put& p) { const double l = std::hypot(p.b.x - p.a.x, p.b.z - p.a.z); if (l < .01) return; panels++; m[p.part] += l; for (const auto& w : ways) for (size_t q = 1; q < w.p.size(); q++) if (fence::cross(p.a, p.b, w.p[q - 1], w.p[q])) { cross++; q = w.p.size(); } });
  }
  std::printf("%s, %zu tiles of %.0f m: %ld panels, crossings %ld\n", name.c_str(), tiles.size(), T, panels, cross); for (auto& k : m) std::printf("  %s %.0f m\n", fence::partName(k.first), k.second); for (auto& k : kinds) std::printf(" %s:%.0f", k.first.c_str(), k.second); std::puts(" (m2 by kind)"); return cross != 0;
}
