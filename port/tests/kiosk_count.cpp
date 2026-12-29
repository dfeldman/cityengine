// kiosk_count — how many news kiosks of a city stand in something: kiosk_count CITY PART OF (ENGINE_REPO: the data's root; GP_KIOSKOLD=1: as before geo/kiosk_spots.hpp)
#include <cstdio>
#include <cstdlib>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "furniture_clear.hpp"
using namespace geo;
struct Reader {
  std::string root, name; CityData cd; TilePrep prep; std::unique_ptr<City> city; std::set<std::pair<int, int>> avail, in; double lat0, lon0;
  Reader(const std::string& r, const std::string& n) : root(r), name(n) { prep.install(cd, root, name); cd.setup(root, name); loadStyles(root + "/src/city/styles.json"); loadHandLooks(cityReadFile(root + "/src/city/paris-looks.json")); loadSpecials(cityReadFile(root + "/data/appearance/specials.json")); if (cd.index["origin"].type == Json::Obj) setHandOrigin({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n}); for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n}); city = std::make_unique<City>(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); lat0 = cd.index["origin"]["lat"].n; lon0 = cd.index["origin"]["lon"].n; }
  std::string set() const { return geo::profile::isParisLook(*cd.profile) ? "paris" : "sf"; }
  void need(std::pair<int, int> w, int R) { std::vector<std::pair<int, int>> v; for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (avail.count({w.first + x, w.second + z}) && in.insert({w.first + x, w.second + z}).second) v.push_back({w.first + x, w.second + z}); for (auto& lt : cd.readSome(v)) if (lt.present) { city->ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } }
};
int main(int c, char** v) {
  if (c < 4) return 2; Reader r(std::getenv("ENGINE_REPO"), v[1]); const int part = std::atoi(v[2]), of = std::atoi(v[3]); int i = 0; std::map<std::string, int> hit; int kiosks = 0, bad = 0, wrong = 0, cols = 0;
  for (auto& w : r.avail) { if (i++ % of != part) continue; r.need(w, 1); FurnitureOut F; std::string err; fine::Collect on(true); buildTileFull(*r.city, tileKeyStr(w.first, w.second), F, &err); auto m = fine::take(F.furniture); fine::COURTS.clear(); AFFICHES.erase(&F.furniture);
    if (kiosk_spots::SETTLE) fine::clear(m, {});
    const Carriageways K = [&] { std::vector<PackedEdge> es; for (int a = -1; a <= 1; a++) for (int b = -1; b <= 1; b++) if (auto* l = r.city->edgesIn.find(City::key(w.first + a, w.second + b))) for (const auto& e : *l) es.push_back(e); return Carriageways(es); }();
    for (const auto& q : m) { if (q.kind == fine::SF_COLUMN) cols++; if (q.kind != fine::NEWSSTAND && q.kind != fine::SF_STAND) continue; kiosks++; const auto b = fine::blockOf(q); std::set<std::string> on;
      for (const auto& o : m) if (&o != &q && std::hypot(o.x - q.x, o.z - q.z) < 9 && !(o.kind >= fine::COVER_CROSSED && o.kind <= fine::COVER_RINGED) && fine::meet(b, fine::blockOf(o), 0)) on.insert(fine::nameOf(o.kind));
      for (int a = -1; a <= 1; a++) for (int d = -1; d <= 1; d++) if (auto* l = r.city->plantingsIn.find(City::key(w.first + a, w.second + d))) for (size_t k = 0; k + 4 < l->size(); k += 5) if (std::hypot((*l)[k] - q.x, (*l)[k + 1] - q.z) < 5 && fine::meet(b, {(*l)[k], (*l)[k + 1], 0, .25, .25}, 0)) on.insert("tree");
      if (K.inside(q.x, q.z, 0)) on.insert("road"); bad += !on.empty(); for (auto& s : on) hit[s]++; if (kiosk_spots::SETTLE && c > 4) std::printf("AT %.1f %.1f %.2f\n", q.x, q.z, q.yaw); } }
  std::printf("SUM kiosks %d bad %d columns %d", kiosks, bad, cols); for (auto& h : hit) std::printf(" | %s %d", h.first.c_str(), h.second); std::puts("");
}
