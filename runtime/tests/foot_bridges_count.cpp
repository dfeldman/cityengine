// foot_bridges_count: every footbridge edge of a city: what it crosses, how it is drawn, how its ends meet the next path
//   tools/ml1.sh build foot_bridges_count ; tools/ml1.sh run "ENGINE_REPO=/scratch/ce bin/foot_bridges_count san-francisco"
#include <cstdio>
#include <cstdlib>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "bridge_structures.hpp"
#include "ground_conform.hpp"
#include "ride/ridebin.hpp"
using namespace geo;
static bool inFlat(const Flat& r, double x, double z) { bool o = false; for (size_t i = 0, n = r.size() / 2, j = n - 1; i < n; j = i++) if ((r[2*i+1] > z) != (r[2*j+1] > z) && x < (r[2*j] - r[2*i]) * (z - r[2*i+1]) / (r[2*j+1] - r[2*i+1]) + r[2*i]) o = !o; return o; }
int main(int argc, char** argv) {
  const std::string name = argc > 1 ? argv[1] : "san-francisco", root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : "/Users/dfeldman/cityengine";
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  CityData cd; TilePrep prep; prep.install(cd, root, name); cd.setup(root, name); const double T = cd.TILE; std::set<std::pair<int, int>> avail, in; std::vector<std::pair<int, int>> want; for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n});
  City city(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); const double lat0 = cd.index["origin"]["lat"].n, lon0 = cd.index["origin"]["lon"].n, KZ = M_PI / 180 * 6378137, KX = KZ * std::cos(lat0 * M_PI / 180);
  const auto read = [&](int tx, int tz, int R) { std::vector<std::pair<int, int>> need; for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (avail.count({tx + x, tz + z}) && in.insert({tx + x, tz + z}).second) need.push_back({tx + x, tz + z}); for (auto& lt : cd.readSome(need)) if (lt.present) { city.ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } };
  int n = 0, ends = 0, bad = 0;
  for (auto& w : avail) {
    in.clear(); read(w.first, w.second, 1);
    const std::string key = tileKeyStr(w.first, w.second);
    FurnitureOut F; const auto* es = city.edgesIn.find(key); if (!es) continue;
    bool some = false; for (const PackedEdge& e : *es) some = some || (e.foot && e.bridge && e.heights); if (!some) continue;
    std::vector<const PackedEdge*> all; for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) if (const auto* l = city.edgesIn.find(tileKeyStr(w.first + a, w.second + b))) for (const PackedEdge& o : *l) all.push_back(&o);
    for (const PackedEdge& e : *es) { if (!e.foot || !e.bridge || !e.heights) continue; n++;
      const auto pts = unpackPoints(e.points); const auto& H = *e.heights; double len = 0, clear = -1e9; bool wet = false; std::string over = "-"; double ow = 0; const std::string nm = e.name ? *e.name : "";
      for (size_t i = 0; i < pts.size(); i++) { if (i) len += std::hypot(pts[i].x - pts[i-1].x, pts[i].z - pts[i-1].z); }
      for (size_t i = 1; i < pts.size(); i++) for (int k = 0; k <= 8; k++) { const double t = k / 8., x = pts[i-1].x + (pts[i].x - pts[i-1].x) * t, z = pts[i-1].z + (pts[i].z - pts[i-1].z) * t, y = H[i-1] + (H[i] - H[i-1]) * t; clear = std::max(clear, y - city.terrain->heightAt(x, z));
        for (const auto& b : city.water) if (!wet && inFlat(b.ring, x, z)) { bool h = false; for (const auto& r : b.holes) h = h || inFlat(r, x, z); wet = !h; }
        for (const PackedEdge* o : all) { if (o == &e || o->bridge || o->tunnel || !o->heights) continue; const auto q = unpackPoints(o->points); for (size_t j = 1; j < q.size(); j++) { const double dx = q[j].x - q[j-1].x, dz = q[j].z - q[j-1].z, u = std::clamp(((x - q[j-1].x) * dx + (z - q[j-1].z) * dz) / std::max(1e-6, dx * dx + dz * dz), 0., 1.); if (std::hypot(q[j-1].x + dx * u - x, q[j-1].z + dz * u - z) < o->width / 2 && (*o->heights)[j-1] < y - 2 && o->width > ow) { ow = o->width; over = o->kind; } } } }
      double st[2]; for (int k = 0; k < 2; k++) { const XZ p = k ? pts.back() : pts[0]; const double y = k ? H.back() : H[0]; double best = 1e9; for (const PackedEdge* o : all) { if (o->id == e.id || o->tunnel) continue; const auto q = unpackPoints(o->points); for (int m = 0; m < 2; m++) { const XZ v = m ? q.back() : q[0]; if (std::hypot(v.x - p.x, v.z - p.z) > 0.3) continue; const double h = o->heights && city.raisedIds.has(o->id) ? (m ? o->heights->back() : o->heights->front()) : city.terrain->heightAt(p.x, p.z); if (std::fabs(y - h) < std::fabs(best)) best = y - h; } } if (best > 1e8) best = y - city.terrain->heightAt(p.x, p.z); st[k] = best; ends++; bad += std::fabs(best) > 0.05; }
      std::printf("F\t%.0f\t%s\t%.1f\t%.1f\t%s\t%s\tpark%d\tstruct%d\twet%d\t%s\t%.1f\tclear%.1f\tends %.2f %.2f\t%.1f,%.1f\t%.6f,%.6f\n", e.id, nm.c_str(), len, e.width, e.kind.c_str(), e.surface.c_str(), e.park, city.structured(e) ? 1 : 0, wet, over.c_str(), ow, clear, st[0], st[1], pts[pts.size()/2].x, pts[pts.size()/2].z, lat0 + pts[pts.size()/2].z / KZ, lon0 + pts[pts.size()/2].x / KX); }
  }
  std::printf("ORIGIN %.6f %.6f\nTOTAL %d ends %d over5cm %d\n", lat0, lon0, n, ends, bad);
}
