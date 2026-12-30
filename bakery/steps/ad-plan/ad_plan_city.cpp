// ad_plan_city.cpp: which ad hangs where in a whole city (geo/ad_plan.hpp). Copied from runtime/tests/ad_plan_city.cpp without its check `ride`, for one reason:
// that one takes the hand-made looks of houses from one city by name, for every city; here they are those of the map itself, as in the game.
//   places CITY PART OF        every tile of that part built as the game builds it: its ad places, one a line (PLACE x z family column rank kinds...)
//   make CITY FILE < places    the plan file; counts what hangs twice within 300 m
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "ad_plan.hpp"
using namespace geo;
struct Face { double x, z; std::string family, kind; double seed; bool lit; };
struct Hang { double x, z; int ad, rank; };
static std::vector<ad_plan::Ad> adsOf(const std::string& root, const std::string& set) {
  std::vector<ad_plan::Ad> ads; const Json j = Json::parse(cityReadFile(root + "/runtime/data/posters/" + set + ".json")); const auto str = [](const Json& e, const char* k) { const Json* v = e.find(k); return v && v->type == Json::Str ? v->s : std::string(); };
  for (const Json& e : j.a) ads.push_back({str(e, "family"), str(e, "kind"), str(e, "topic"), str(e, "id")}); return ads;
}
static int rankOf(const Face& f) { return f.family == "flyer" ? 4 : !f.lit ? 3 : f.family == "portrait" ? 2 : 1; }
/** the city read tile by tile */
struct Reader {
  std::string root, name; CityData cd; TilePrep prep; std::unique_ptr<City> city; std::set<std::pair<int, int>> avail, in; double lat0, lon0;
  Reader(const std::string& r, const std::string& n) : root(r), name(n) { prep.install(cd, root, name); cd.setup(root, name); loadStyles(root + "/runtime/data/buildings/styles.json"); loadHandLooks(*cd.profile); loadSpecials(cityReadFile(root + "/data/appearance/specials.json")); if (cd.index["origin"].type == Json::Obj) setHandOrigin({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n}); for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n}); city = std::make_unique<City>(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); lat0 = cd.index["origin"]["lat"].n; lon0 = cd.index["origin"]["lon"].n; }
  std::string set() const { return cd.profile->words->pictures.posters; }
  void need(std::pair<int, int> w, int R) { std::vector<std::pair<int, int>> v; for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (avail.count({w.first + x, w.second + z}) && in.insert({w.first + x, w.second + z}).second) v.push_back({w.first + x, w.second + z}); for (auto& lt : cd.readSome(v)) if (lt.present) { city->ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } }
  std::vector<Face> faces(std::pair<int, int> w, std::vector<XZ>& columns) {
    std::vector<Face> o; need(w, 2); FurnitureOut F; std::string err; fine::Collect on(true); buildTileFull(*city, tileKeyStr(w.first, w.second), F, &err); fine::take(F.furniture); fine::COURTS.clear(); if (!err.empty()) std::fprintf(stderr, "%d,%d: %s\n", w.first, w.second, err.c_str());
    for (const AfficheFace& f : affichesOf(F.furniture)) if (f.family != "kiosk" && f.family != "kiosk-round") o.push_back({f.ax.value_or(f.x), f.az.value_or(f.z), f.family, f.kind.value_or(""), f.seed + f.k * 7, f.lit}); AFFICHES.erase(&F.furniture);
    if (const TileData* td = cd.tileAt(tileKeyStr(w.first, w.second))) for (const PackedFurniture& f : td->furniture) if (f.kind == "column") columns.push_back({f.x, f.z}); return o;
  }
};
static void twice(const char* what, const std::vector<Hang>& all, const std::vector<ad_plan::Ad>& ads) {
  ad_plan::Hung h; for (const Hang& a : all) h.add(a.x, a.z, a.ad); long pairs = 0, pp = 0, near = 0, n[5] = {}, t[5] = {}; static const char* R[5] = {"columns", "billboards", "shelters and panels", "bills on walls", "flyers"};
  for (const Hang& a : all) { int same = 0; h.around(a.x, a.z, [&](int b, double d) { same += b == a.ad; near += b == a.ad && d < 100; }); near--; n[a.rank]++; t[a.rank] += same > 1; pairs += same - 1; }
  std::vector<Hang> big; ad_plan::Hung g; for (const Hang& a : all) if (a.rank < 3) { big.push_back(a); g.add(a.x, a.z, a.ad); } for (const Hang& a : big) { int same = 0; g.around(a.x, a.z, [&](int b, double) { same += b == a.ad; }); pp += same - 1; }
  std::printf("%s: %zu ads hung, %ld pairs of the same ad within 300 m (%ld among columns, billboards, shelters; %ld of all within 100 m);", what, all.size(), pairs / 2, pp / 2, near / 2); for (int i = 0; i < 5; i++) if (n[i]) std::printf(" %s %ld of %ld;", R[i], t[i], n[i]); std::printf("\n"); (void)ads;
}
int main(int argc, char** argv) {
  if (argc < 4) return 2; const std::string mode = argv[1], name = argv[2], root = std::getenv("ENGINE_REPO") ? std::getenv("ENGINE_REPO") : ".";
  tune::load(root + "/runtime/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
  if (mode == "places") {
    Reader r(root, name); const int part = std::atoi(argv[3]), of = std::atoi(argv[4]), n = (int)r.avail.size(); int i = 0, done = 0;
    for (auto& w : r.avail) { if ((long)i++ * of / n != part) continue; done++; std::vector<XZ> cols; const auto fs = r.faces(w, cols); for (const XZ& c : cols) std::printf("PLACE %.3f %.3f portrait 1 0 event event event\n", c.x, c.z);
      // as ad_plan.hpp Tile::wear: one ad for one place, seed and family; the places in the order they come, their ads in the order they are asked for
      std::vector<ad_plan::Place> ps; std::map<std::string, size_t> at; std::set<std::string> given;
      for (const Face& f : fs) { char k[96]; std::snprintf(k, sizeof k, "%.1f %.1f ", f.x, f.z); const std::string key = k + f.family; char s[40]; std::snprintf(s, sizeof s, " %.0f", f.seed); if (!given.insert(key + s).second) continue; const auto [it, fresh] = at.emplace(key, ps.size()); if (fresh) ps.push_back({f.x, f.z, f.family, false, rankOf(f), {}}); ps[it->second].kinds.push_back(f.kind); }
      for (const auto& p : ps) { std::printf("PLACE %.3f %.3f %s 0 %d", p.x, p.z, p.family.c_str(), p.rank); for (const auto& k : p.kinds) std::printf(" %s", k.empty() ? "-" : k.c_str()); std::printf("\n"); } }
    std::printf("TILES %d of %d\n", done, n); return 0;
  }
  Reader r(root, name); const auto ads = adsOf(root, r.set());
  if (mode == "make") {
    std::vector<ad_plan::Place> ps; std::string l; long tiles = 0; while (std::getline(std::cin, l)) { std::istringstream s(l); std::string w; s >> w; if (w == "TILES") { long n; s >> n; tiles += n; } if (w != "PLACE") continue; ad_plan::Place p; s >> p.x >> p.z >> p.family >> p.column >> p.rank; while (s >> w) p.kinds.push_back(w == "-" ? "" : w); ps.push_back(p); }
    ad_plan::Plan p; p.of(*r.cd.profile); p.build(ads, r.set(), r.lat0, r.lon0, ps); const std::string b = p.bytes(); std::ofstream(argv[3], std::ios::binary) << b;
    ad_plan::Plan q; q.quarters = p.quarters; const bool ok = q.read(b, ads, r.set(), r.lat0, r.lon0) && q.bytes() == b; size_t big = 0; for (auto& s : p.spots) big = std::max(big, s.wear.size());
    std::map<std::string, int> rank; for (auto& w : ps) { char k[64]; std::snprintf(k, sizeof k, "%.1f %.1f %d ", w.x, w.z, (int)w.column); rank[k + w.family] = w.rank; } std::vector<Hang> all; for (auto& s : p.spots) { char k[64]; std::snprintf(k, sizeof k, "%.1f %.1f %d ", s.x, s.z, (int)s.column); for (int i : s.wear) all.push_back({s.x, s.z, i, rank[k + s.family]}); }
    std::printf("%s: %ld of %zu tiles, %zu places, at most %zu ads at one, %zu bytes, read back the same: %s\n", name.c_str(), tiles, r.avail.size(), p.spots.size(), big, b.size(), ok ? "yes" : "NO"); twice("whole city", all, ads); return ok && tiles == (long)r.avail.size() ? 0 : 1;
  }
  return 2;
}
