// ad_plan_city — the city's plan of street ads (geo/ad_plan.hpp), and its check. tools/ad-plan.sh does all of it on builder.internal. ENGINE_REPO: the data's root.
//   places CITY PART OF        every tile of that part built as the game builds it: its ad places, one a line (PLACE x z family column rank kinds…)
//   make CITY FILE < places    the plan file; counts what hangs twice within 300 m
//   ride CITY FILE x0 z0 x1 z1 the tiles along that line loaded and built from one end, then from the other: does every place wear the same ad, and which hang twice; by the tiles of the start, then by the file
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <set>
#include "city_buildings.hpp"
#include "datafs.hpp"
#include "tile_full.hpp"
#include "ad_plan.hpp"
using namespace geo;
TUNE(int, START_TILES, -1); TUNE(int, RIDE_TILES, 1);   // tiles round the start that are loaded when the ads are planned (ride_port.cpp plans before it has read any: -1); round the ride that are built
struct Face { double x, z; std::string family, kind; double seed; bool lit; };
struct Hang { double x, z; int ad, rank; };
static std::vector<ad_plan::Ad> adsOf(const std::string& root, const std::string& set) {
  std::vector<ad_plan::Ad> ads; const Json j = Json::parse(cityReadFile(root + "/src/city/affiches/" + set + ".json")); const auto str = [](const Json& e, const char* k) { const Json* v = e.find(k); return v && v->type == Json::Str ? v->s : std::string(); };
  for (const Json& e : j.a) ads.push_back({str(e, "family"), str(e, "kind"), str(e, "topic"), str(e, "id")}); return ads;
}
static int rankOf(const Face& f) { return f.family == "flyer" ? 4 : !f.lit ? 3 : f.family == "portrait" ? 2 : 1; }
/** the city read tile by tile */
struct Reader {
  std::string root, name; CityData cd; TilePrep prep; std::unique_ptr<City> city; std::set<std::pair<int, int>> avail, in; double lat0, lon0;
  Reader(const std::string& r, const std::string& n) : root(r), name(n) { prep.install(cd, root, name); cd.setup(root, name); loadStyles(root + "/src/city/styles.json"); loadHandLooks(cityReadFile(root + "/src/city/paris-looks.json")); loadSpecials(cityReadFile(root + "/data/appearance/specials.json")); if (cd.index["origin"].type == Json::Obj) setHandOrigin({cd.index["origin"]["lat"].n, cd.index["origin"]["lon"].n}); for (const Json& t : cd.index["tiles"].a) avail.insert({(int)t["tx"].n, (int)t["ty"].n}); city = std::make_unique<City>(cd.index, cd.profile, root + "/public/cities/" + name + "/v3/"); lat0 = cd.index["origin"]["lat"].n; lon0 = cd.index["origin"]["lon"].n; }
  std::string set() const { return geo::profile::isParisLook(*cd.profile) ? "paris" : "sf"; }
  void need(std::pair<int, int> w, int R) { std::vector<std::pair<int, int>> v; for (int z = -R; z <= R; z++) for (int x = -R; x <= R; x++) if (avail.count({w.first + x, w.second + z}) && in.insert({w.first + x, w.second + z}).second) v.push_back({w.first + x, w.second + z}); for (auto& lt : cd.readSome(v)) if (lt.present) { city->ingest(lt.t); cd.ingestOne(std::move(lt.t), lt.tx, lt.ty, lt.x, lt.z, true); } }
  std::vector<Face> faces(std::pair<int, int> w, std::vector<XZ>& columns) {
    std::vector<Face> o; need(w, 2); FurnitureOut F; std::string err; fine::Collect on(true); buildTileFull(*city, tileKeyStr(w.first, w.second), F, &err); fine::take(F.furniture); fine::COURTS.clear(); if (!err.empty()) std::fprintf(stderr, "%d,%d: %s\n", w.first, w.second, err.c_str());
    for (const AfficheFace& f : affichesOf(F.furniture)) if (f.family != "kiosk" && f.family != "kiosk-sf") o.push_back({f.ax.value_or(f.x), f.az.value_or(f.z), f.family, f.kind.value_or(""), f.seed + f.k * 7, f.lit}); AFFICHES.erase(&F.furniture);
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
  tune::load(root + "/port/tune", [](const std::string& p, std::string& o) { std::ifstream f(p); if (!f) return false; std::stringstream s; s << f.rdbuf(); o = s.str(); return true; });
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
    ad_plan::Plan p; p.quarters = r.cd.profile->places<places::AdQuarters>().quarters; p.build(ads, r.set(), r.lat0, r.lon0, ps); const std::string b = p.bytes(); std::ofstream(argv[3], std::ios::binary) << b;
    ad_plan::Plan q; q.quarters = p.quarters; const bool ok = q.read(b, ads, r.set(), r.lat0, r.lon0) && q.bytes() == b; size_t big = 0; for (auto& s : p.spots) big = std::max(big, s.wear.size());
    std::map<std::string, int> rank; for (auto& w : ps) { char k[64]; std::snprintf(k, sizeof k, "%.1f %.1f %d ", w.x, w.z, (int)w.column); rank[k + w.family] = w.rank; } std::vector<Hang> all; for (auto& s : p.spots) { char k[64]; std::snprintf(k, sizeof k, "%.1f %.1f %d ", s.x, s.z, (int)s.column); for (int i : s.wear) all.push_back({s.x, s.z, i, rank[k + s.family]}); }
    std::printf("%s: %ld of %zu tiles, %zu places, at most %zu ads at one, %zu bytes, read back the same: %s\n", name.c_str(), tiles, r.avail.size(), p.spots.size(), big, b.size(), ok ? "yes" : "NO"); twice("whole city", all, ads); return ok && tiles == (long)r.avail.size() ? 0 : 1;
  }
  // ride
  const double x0 = std::atof(argv[4]), z0 = std::atof(argv[5]), x1 = std::atof(argv[6]), z1 = std::atof(argv[7]), T = r.cd.TILE; int bad = 0; const std::string file = cityReadFile(argv[3]);
  std::map<std::string, int> worn[2][2]; std::map<std::string, std::vector<int>> by; std::map<std::string, int> nth; for (size_t i = 0; i < ads.size(); i++) { by[ads[i].family].push_back((int)i); by[ads[i].family + ":" + ads[i].kind].push_back((int)i); }
  long unknown = 0;
  for (int back = 0; back < 2; back++) {
    Reader q(root, name); std::vector<std::pair<int, int>> way; std::set<std::pair<int, int>> seen;
    for (int i = 0; i <= 60; i++) { const double t = i / 60.0; const int cx = (int)std::floor((x0 + (x1 - x0) * t) / T), cz = (int)std::floor((z0 + (z1 - z0) * t) / T); for (int dz = -RIDE_TILES; dz <= RIDE_TILES; dz++) for (int dx = -RIDE_TILES; dx <= RIDE_TILES; dx++) if (std::pair<int, int> k{cx + dx, cz + dz}; q.avail.count(k) && seen.insert(k).second) way.push_back(k); }
    if (back) std::reverse(way.begin(), way.end());
    q.need({(int)std::floor((back ? x1 : x0) / T), (int)std::floor((back ? z1 : z0) / T)}, START_TILES);
    ad_plan::Plan plan[2]; for (auto& p : plan) p.quarters = q.cd.profile->places<places::AdQuarters>().quarters; plan[0].build(ads, r.set(), r.lat0, r.lon0, q.cd.tiles); if (!plan[1].read(file, ads, r.set(), r.lat0, r.lon0)) { std::printf("the file is not a plan of these ads\n"); return 1; }
    std::vector<Hang> hung[2];
    for (auto& w : way) { std::vector<XZ> cols; const auto fs = q.faces(w, cols);
      for (int p = 0; p < 2; p++) { ad_plan::Plan::Tile tile(plan[p]); std::set<std::string> once;
        for (const Face& f : fs) { char k[120]; std::snprintf(k, sizeof k, "%.1f %.1f %s %.0f", f.x, f.z, f.family.c_str(), f.seed); const int a = tile.wear(f.x, f.z, f.family, f.kind, f.seed, f.lit); if (p && !back && !plan[1].spotAt(f.x, f.z, f.family)) unknown++; if (once.insert(k).second) { hung[p].push_back({f.x, f.z, a, rankOf(f)}); worn[p][back][k] = a; } }
        for (const XZ& c : cols) { std::vector<int> v = plan[p].columnWear(c.x, c.z); if (v.empty()) { const auto& l = by["portrait:event"]; const double seed = std::fabs(std::floor(c.x * 13 + c.z * 7 + 0.5)); for (int k = 0; k < 12; k++) v.push_back(l[(uint32_t)(int64_t)(seed + k * 5) % l.size()]); }
          for (size_t k = 0; k < v.size(); k++) { char s[80]; std::snprintf(s, sizeof s, "column %.1f %.1f %zu", c.x, c.z, k); worn[p][back][s] = v[k]; hung[p].push_back({c.x, c.z, v[k], 0}); } } } }
    for (int p = 0; p < 2; p++) { char s[120]; std::snprintf(s, sizeof s, "%s %s, %s, %zu tiles", name.c_str(), p ? "AFTER" : "BEFORE", back ? "from the far end" : "from the near end", way.size()); twice(s, hung[p], ads); }
  }
  for (int p = 0; p < 2; p++) { long same = 0, other = 0, only = 0; for (auto& [k, a] : worn[p][0]) { const auto it = worn[p][1].find(k); if (it == worn[p][1].end()) only++; else (it->second == a ? same : other)++; } for (auto& [k, a] : worn[p][1]) only += !worn[p][0].count(k);
    std::printf("%s %s: both ways the same ad %ld, another ad %ld, in one of the two only %ld\n", name.c_str(), p ? "AFTER" : "BEFORE", same, other, only); if (p) bad += other > 0 || only > 0; }
  std::printf("faces the file does not know: %ld\n%s\n", unknown, bad ? "FAILED" : "OK"); return bad;
}
