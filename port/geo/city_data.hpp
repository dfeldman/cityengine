// city_data.hpp — the City state the building call site (city_buildings.hpp) reads, loaded from a v3 bake: region (regions.json
// `region(id)`), facade atlas, Terrain + StreetGrade (city.ts:2559), the tiles' buildings (`buildingsIn`) and edges (`edgesIn`).
// Shared by CityPort (port/godot) and port/tests/city_buildings_test.cpp. Not a port of one TS function: it is the nearest faithful
// equivalent of what City.ingest() leaves on `this` once every tile of the area is in (see the TODOs).
#pragma once
#include "datafs.hpp"
#include <atomic>
#include <chrono>
#include <exception>
#include <thread>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <cstdio>
#include "prof.hpp"
#include <sstream>
#include "buildings.hpp"
#include "facade.hpp"
#include "grade.hpp"
#include "package.hpp"
#include "projection.hpp"
#include "ride/foot_low.hpp"
#include "ride/model_walks.hpp"
#include "roofs.hpp"
#include "terrain.hpp"
#include "beach_surf.hpp"
#include "shore_land.hpp"
#include "upper_ground.hpp"
#include "terrain_tweaks.hpp"
#include "tile.hpp"
#include <zlib.h>
#undef FAR  // (zconf.h defines FAR empty; geo uses FAR as a name: street_extras.hpp)
#include "wall_ground.hpp"
#include "step_walls.hpp"

namespace geo {

// A tile file, plain or gzip-compressed: `p` (…/x_z.json) when present, else `p + ".gz"`. Shipping the tiles
// gzipped cuts paris-centre from 553 MB to ~127 MB (IOS.md); the plain files stay the default. Returns false when
// neither exists.
inline bool readTileText(const std::string& p, std::string& out) {
  if (datafs::read(p, out)) return true;  // a pack entry, or the loose file (ASSETS.md)
  gzFile g = gzopen((p + ".gz").c_str(), "rb");
  if (!g) return false;
  out.clear(); char buf[1 << 16]; int n;
  while ((n = gzread(g, buf, sizeof buf)) > 0) out.append(buf, (size_t)n);
  const bool ok = n == 0; gzclose(g);
  if (!ok) throw std::runtime_error("corrupt " + p + ".gz");
  return true;
}

inline std::string cityReadFile(const std::string& p) {
  std::string s;
  if (!datafs::read(p, s)) throw std::runtime_error("cannot open " + p);  // a pack entry, or the loose file (ASSETS.md)
  return s;
}

// city.ts:351 `key = tileKey`: `${tx},${tz}`
inline std::string tileKeyStr(double tx, double tz) { return jsNumberToString(tx) + "," + jsNumberToString(tz); }

// region.ts:269 region(id): the fields the building call site reads (default ⊕ own, per key for the maps)
struct RegionLite {
  std::string id = "default";
  std::string roadPaint;                                    // '' = undefined
  double awnings = 0.3;                                     // `awnings ?? 0.3` at the use site; regions.json default has 0.2
  std::optional<Roofscape> roofscape;                       // always set after load (default has one)
  std::map<std::string, std::vector<Palette>> palettes;     // by style id
};

inline RegionLite regionLite(const Json& regions, const std::string& rid) {
  RegionLite r;
  const Json* base = regions.find("default");
  const Json* own = rid.empty() ? nullptr : regions.find(rid);
  r.id = own ? rid : "default";
  auto pick = [&](const char* f) -> const Json* { const Json* v = own ? own->find(f) : nullptr; if (v && !v->isNull()) return v; v = base ? base->find(f) : nullptr; return v && !v->isNull() ? v : nullptr; };
  if (const Json* v = pick("roadPaint"); v && v->type == Json::Str) r.roadPaint = v->s;
  if (const Json* v = pick("awnings"); v && v->type == Json::Num) r.awnings = v->n;
  for (const Json* src : {base, own}) {
    const Json* ps = src ? src->find("palettes") : nullptr;
    if (ps && ps->type == Json::Obj) for (auto& kv : ps->o) r.palettes[kv.first] = palettesFromJson(kv.second);
  }
  Roofscape rs;
  for (const Json* src : {base, own}) {  // {...base.roofscape, ...own.roofscape}
    const Json* j = src ? src->find("roofscape") : nullptr;
    if (!j || j->type != Json::Obj) continue;
    if (const Json* v = j->find("chimneys"); v && v->type == Json::Bool) rs.chimneys = v->b;
    if (const Json* v = j->find("dormers"); v && v->type == Json::Bool) rs.dormers = v->b;
    if (const Json* v = j->find("waterTanks"); v && v->type == Json::Bool) rs.waterTanks = v->b;
    if (const Json* v = j->find("pots"); v && v->type == Json::Str) rs.pots = v->s;
  }
  r.roofscape = rs;
  return r;
}

// city.ts:2041 splitLong — a long ground way in pieces of about 120 m that share their cut points (each drawn by the tile it starts in)
#ifndef GEO_HAVE_SPLITLONG
#define GEO_HAVE_SPLITLONG
constexpr double SPLIT_PIECE = 120;
inline std::vector<PackedEdge> splitLong(const PackedEdge& e) {
  const size_t n = e.points.size() / 2;
  if (n < 3) return {e};
  double total = 0;
  for (size_t i = 1; i < n; i++) total += jsHypot({e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1]});
  if (total <= SPLIT_PIECE * 1.6) return {e};
  std::vector<PackedEdge> out;
  size_t start = 0;
  double acc = 0;
  int k = 0;
  auto cut = [&](size_t end, bool last) {
    PackedEdge p = e;
    p.points.assign(e.points.begin() + 2 * start, e.points.begin() + 2 * end + 2);
    if (e.heights) p.heights = std::vector<double>(e.heights->begin() + start, e.heights->begin() + std::min(end + 1, e.heights->size()));
    p.a = start == 0 ? e.a : -(e.id * 1000 + k);
    p.b = last ? e.b : -(e.id * 1000 + k + 1);
    out.push_back(std::move(p));
    k++;
    start = end;
    acc = 0;
  };
  for (size_t i = 1; i < n; i++) {
    acc += jsHypot({e.points[2 * i] - e.points[2 * i - 2], e.points[2 * i + 1] - e.points[2 * i - 1]});
    if (acc >= SPLIT_PIECE && i < n - 1) cut(i, false);
  }
  cut(n - 1, true);
  return out;
}
#endif

struct CityData {
  CityData() = default;
  CityData(const CityData&) = delete;
  CityData& operator=(const CityData&) = delete;

  std::string root, city, regionId;
  Json index, regions;
  double TILE = 200;
  RegionLite region;
  AtlasManifest atlas;
  PackedTerrain pt;
  std::unique_ptr<Terrain> terrain;
  StreetGrade grade;
  std::vector<QuayWall> quays; struct WallLine { float ax, az, bx, bz, height; }; std::vector<WallLine> wallLines;   // the map's retaining walls, a piece each (the free rider's: free_world.hpp walls)
  std::unique_ptr<WallGround> wallGround;
  std::optional<Projection> proj;
  std::vector<TileData> tiles;
  std::function<TileData(const TileData&)> prepare;  // render/prepare.ts tilePreparer (game.ts:465): applied to each tile after adaptTile, when set
  std::vector<std::pair<int, int>> keys;
  // city.ts:2470 buildingsIn, :2089 edgesIn (bucketed by the tile of the way's first point), :2084 groundAtWall
  std::map<std::string, std::vector<PackedBuilding>> buildingsIn;
  std::map<std::string, std::vector<PackedEdge>> edgesIn;
  std::set<double> raisedIds;

  double heightAt(double x, double z) { return terrain->heightAt(x, z); }
  double groundAtWall(double x, double z) { return terrain->heightAt(x, z); }  // city.ts:2084

  // tileOf (tiles.ts:28)
  std::pair<int, int> tileOf(double x, double z) const { return {(int)std::floor(x / TILE), (int)std::floor(z / TILE)}; }

  /** one tile file read, parsed, adapted, lifted and prepared (everything load() does per tile before ingest) */
  struct LoadedTile { int x = 0, z = 0; double tx = 0, ty = 0; TileData t; bool present = false; };

  /** The per-tile half of load(), pure per tile, so it runs on `threads` workers (GP_LOAD_THREADS overrides; 1 = in line) and the result is in loop order,
   *  identical to a serial read. A CityData of the same city/prepare may ingest the result too (load's `pre`), so two copies need one read. */
  static std::vector<LoadedTile> readTiles(const std::string& dir, const MapIndexLite& idx, int tx, int tz, int radius, const ride::LevelAt& modelLevel,
                                           const std::function<TileData(const TileData&)>& prepare, int threads = 0) {
    const int side = 2 * radius + 1;
    std::vector<std::pair<int, int>> keys((size_t)side * side);
    for (size_t i = 0; i < keys.size(); i++) keys[i] = {tx + (int)(i % (size_t)side) - radius, tz + (int)(i / (size_t)side) - radius};
    return readKeys(dir, idx, keys, modelLevel, prepare, threads);
  }
  /** the same read for a list of tiles (streaming: the ring round the rider's tile that is not in yet), results in `keys` order */
  static std::vector<LoadedTile> readKeys(const std::string& dir, const MapIndexLite& idx, const std::vector<std::pair<int, int>>& keys, const ride::LevelAt& modelLevel,
                                          const std::function<TileData(const TileData&)>& prepare, int threads = 0) {
    ProfTimer pt("readTiles (parse+adapt+prepare)");
    std::vector<LoadedTile> out(keys.size());
    if (threads <= 0) { const char* e = std::getenv("GP_LOAD_THREADS"); threads = e ? std::atoi(e) : (int)std::min(8u, std::max(1u, std::thread::hardware_concurrency())); }
    threads = std::max(1, std::min(threads, (int)out.size()));
    std::atomic<size_t> next{0};
    std::exception_ptr err; std::atomic<bool> failed{false};
    auto work = [&]() {
      for (;;) {
        const size_t i = next.fetch_add(1);
        if (i >= out.size() || failed) return;
        LoadedTile& lt = out[i];
        lt.x = keys[i].first; lt.z = keys[i].second;
        try {
          const std::string f = dir + std::to_string(lt.x) + "_" + std::to_string(lt.z) + ".json";
          std::string text;
          if (!readTileText(f, text)) continue;
          const Json m = Json::parse(text);
          lt.t = adaptTile(m, idx);
          footlow::lower(footlow::tableOf(dir), lt.t.edges);  // (port) footbridges down to their banks (ride/foot_low.hpp)
          if (modelLevel) ride::liftPackedWalks(modelLevel, lt.t.edges);  // map/store.ts:77
          if (prepare) lt.t = prepare(lt.t);
          lt.tx = m["tx"].n; lt.ty = m["ty"].n; lt.present = true;
        } catch (...) { if (!failed.exchange(true)) err = std::current_exception(); return; }
      }
    };
    std::vector<std::thread> pool;
    for (int i = 1; i < threads; i++) pool.emplace_back(work);
    work();
    for (std::thread& th : pool) th.join();
    if (err) std::rethrow_exception(err);
    return out;
  }

  ride::LevelAt modelLevel_;  // set by setup(): map/store.ts:62, applied to each tile as it is read

  /** setup() + readAll() + ingest(): load the tiles within `radius` of (tx, tz) (a missing file is skipped) and everything City.ingest builds from them.
   *  `pre`: the tiles of a sibling CityData (same city, same prepare) already read, so this one skips the read. */
  void load(const std::string& repoRoot, const std::string& cityId, int tx, int tz, int radius, const std::vector<LoadedTile>* pre = nullptr) {
    setup(repoRoot, cityId);
    std::vector<LoadedTile> own;
    if (!pre) { own = readAll(tx, tz, radius); pre = &own; }
    ingest(*pre);
  }
  std::vector<LoadedTile> readAll(int tx, int tz, int radius) const {
    const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
    return readTiles(root + "/public/cities/" + city + "/v3/", idx, tx, tz, radius, modelLevel_, prepare);
  }
  /** streaming: read just these tiles (a missing file comes back !present) */
  std::vector<LoadedTile> readSome(const std::vector<std::pair<int, int>>& ks, int threads = 0) const {
    const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
    return readKeys(root + "/public/cities/" + city + "/v3/", idx, ks, modelLevel_, prepare, threads);
  }
  /** index, regions, terrain, quays, projection: everything before the tiles */
  void setup(const std::string& repoRoot, const std::string& cityId) {
    ProfTimer profAll("CityData::setup");
    root = repoRoot; city = cityId;
    const std::string dir = root + "/public/cities/" + city + "/v3/";
    index = Json::parse(cityReadFile(dir + "index.json"));
    // adapt.ts:32 adaptIndex: the sea's surface in the code frame, sea = -datumMsl (the bake writes datumMsl only for a city with a sea)
    if (index["sea"].type != Json::Num && index["datumMsl"].type == Json::Num) { Json s; s.type = Json::Num; s.n = -index["datumMsl"].n; index.o.emplace_back("sea", std::move(s)); }
    regions = Json::parse(cityReadFile(root + "/src/city/regions.json"));
    TILE = index["tile"].n; stepwall::setup(index);
    regionId = index["region"].type == Json::Str ? index["region"].s : "";
    region = regionLite(regions, regionId);
    atlas = AtlasManifest::fromJson(Json::parse(cityReadFile(root + "/public/facades/atlas.json")));

    // Terrain + StreetGrade as city.ts:2559
    bool hasT = false;
    if (index["terrain"].type == Json::Obj) {
      const Json& g = index["terrain"];
      pt.x0 = g["x0"].n; pt.z0 = g["z0"].n; pt.step = g["step"].n; pt.cols = g["cols"].n; pt.rows = g["rows"].n;
      for (const Json& h : g["heights"].a) pt.heights.push_back((float)h.n);
      if (pt.heights.empty() && g["bin"].type == Json::Str) {  // tilestore.ts:17 readTerrainBin: v3/terrain.bin, Int16 LE decimetres -> metres
        const std::string b = cityReadFile(dir + g["bin"].s);
        const size_t n = b.size() / 2;
        if (n == (size_t)(pt.cols * pt.rows)) for (size_t i = 0; i < n; i++) pt.heights.push_back((float)((int16_t)(uint8_t(b[2 * i]) | (uint8_t(b[2 * i + 1]) << 8)) / 10.0));
      }
      hasT = true;
    }
    terrain.reset(new Terrain(hasT ? &pt : nullptr, TILE));
    terrain->setGrade([this](double x, double z) { return grade.at(x, z); });
    terrain->grass = [this](double x, double z, double r) { return grade.grassAt(x, z, r); };
    terrain->setCut([this](double x, double z) { return grade.cutAt(x, z); }); terrain->setOpen([this](double x, double z, double raw) { return grade.openAt(x, z, raw); });
    if (auto ramp = upper::with(shoreland::fromIndex(index).all, root + "/public/", index["id"].type == Json::Str ? index["id"].s : "")) terrain->setShore(std::move(ramp));  // game.ts:655 the beach face and the seabed (as City: city_state.hpp)
    std::vector<TerrainTweakSpec> specs = levelPlanTweaks(regionField(regions, regionId, "levelPlans"));
    { auto more = specsFromJson(regionField(regions, regionId, "terrainTweaks")); specs.insert(specs.end(), more.begin(), more.end()); }
    if (index["origin"].type == Json::Obj) {
      proj = Projection({index["origin"]["lat"].n, index["origin"]["lon"].n});
      terrain->setTweaks(prepareTweaks(specs, *proj, [this](double x, double z) { return terrain->rawHeightAt(x, z); }));
    }
    for (const Json& w : index["legacy"]["quayWalls"].a) {
      QuayWall q; q.ax = w["ax"].n; q.az = w["az"].n; q.bx = w["bx"].n; q.bz = w["bz"].n;
      if (w["parapet"].type == Json::Num) q.parapet = w["parapet"].n; q.top = w["top"].num(0); q.low = w["low"].num(0);
      quays.push_back(q);
    }
    for (const Json& w : index["legacy"]["walls"].a) { const Json& rl = w["railing"]; const bool drawn = rl.type == Json::Str && !rl.s.empty(); if (drawn && rl.s != "retaining") continue; if (!drawn && w["sea"].type == Json::Bool && w["sea"].b) continue; const auto& p = w["points"].a;
      for (size_t i = 3; i < p.size(); i += 2) wallLines.push_back({(float)p[i - 3].n, (float)p[i - 2].n, (float)p[i - 1].n, (float)p[i].n, (float)(drawn && w["height"].type == Json::Num ? w["height"].n : 0)}); }
    quays.shrink_to_fit(); wallLines.shrink_to_fit();
    wallGround.reset(new WallGround(quays));
    if (WG_ON && !quays.empty()) terrain->setWalls(wallGround.get());

    // map/store.ts:62 walks on a model's own paved levels take its levels as each tile loads (city/model-walks.ts); region modelWalks
    modelLevel_ = proj ? ride::modelLevelAt(ride::modelWalkSpecs(regionField(regions, regionId, "modelWalks")), *proj) : nullptr;
  }
  /** City.ingest of the tiles, in order (the read may have run on any thread; this is the one serial part) */
  void ingest(const std::vector<LoadedTile>& pre) { ingestImpl(pre, 0); }
  /** memory: ingest while a sibling copy is also ingesting the same `pre`. mode 1 (ride side): reads each tile of `pre` const, keeping only what it needs
   *  (key, edges for grade/edgesIn/map graph, buildings for deliveries, terrain) and no buildingsIn; `done` counts the tiles finished.
   *  mode 2 (build side): moves each tile out of `pre`, waiting until `done` has passed it, so there is never a third copy of the tile data. */
  void ingestRide(const std::vector<LoadedTile>& pre, std::atomic<size_t>& done) { ingestImpl(pre, 1, &done); }
  void ingestBuild(std::vector<LoadedTile>& pre, std::atomic<size_t>& done) { ingestImpl(pre, 2, &done); }
  /** drop what is only needed at ingest from the tiles kept (edges live on in edgesIn / the graphs); `edges` = the map graph is built */
  void trimKept(bool edgesToo) { for (TileData& t : tiles) { if (edgesToo) std::vector<PackedEdge>().swap(t.edges); t.terrain.reset(); } }
  template <class V> void ingestImpl(V& pre, int mode, std::atomic<size_t>* done = nullptr) {
    ProfTimer profIngest("ingest (grade, terrain, edges)");
    struct Rep { CityData& c; ~Rep() { if (profOn()) std::fprintf(stderr, "GP_PROFILE ingest heap: terrain %.0f grade %.0f edges %.0f bldgs %.0f MB\n", c.hT_, c.hG_, c.hE_, c.hB_); } } rep{*this};
    tiles.reserve(tiles.size() + pre.size());
    size_t at = 0;
    struct Step { std::atomic<size_t>* d; size_t& at; bool on; ~Step() { if (on) d->store(++at); } };
    for (auto& lt : pre) {
      Step step{done, at, mode == 1 && done};
      if (mode == 2) { const size_t i = at++; while (done->load() < i + 1) std::this_thread::yield(); }  // wait until the ride side has read tile i
      if (!lt.present) continue;
      TileData t;
      if (mode == 2) t = std::move(const_cast<LoadedTile&>(lt).t);
      else if (mode == 1) t = slimCopy(lt.t);
      else t = lt.t;
      ingestOne(std::move(t), lt.tx, lt.ty, lt.x, lt.z, mode != 1);
    }
    const double hF0 = profOn() ? heapMB() : 0;
    grade.freeze();
    if (profOn()) std::fprintf(stderr, "GP_PROFILE grade.freeze mode %d: heap %.0f -> %.0f MB\n", mode, hF0, heapMB());
    // memory: the street grade's cell lists go compact (it is read only from here)
    // TODO city.ts:2780 ingest(): `retypes` (area re-kinds), the light/whole tile distinction and decksNear/coverEdges (edges taken into cover areas) are not applied
  }
  /** what the ride copy keeps of a tile: the key, streets (grade, edgesIn, the map graph), buildings (deliveries) and terrain */
  static TileData slimCopy(const TileData& s) { TileData t; t.key = s.key; t.edges = s.edges; t.buildings = s.buildings; t.terrain = s.terrain; return t; }

  // ---- one tile in / out (render/city.ts:2781 ingest, :2756 forget; game.ts wantTiles: terrain.dropTile) -------------------------------------------
  /** streaming: count each tile's claim on a grade corridor so forget() can take the street out with the last tile carrying it (city.ts fileTileGrade / GRADE_FORGETS) */
  bool forgets = false;
  std::set<double> edgeSeen;  // city.ts:2840 every surface way once, across ingests
  std::unordered_map<std::string, std::vector<double>> gradeIn;
  std::unordered_map<double, int> gradeRefs;                         // also how many held tiles carry each street: at 0 it leaves edgesIn too (port: the TS keeps it)
  std::unordered_map<double, std::vector<std::string>> edgeBuckets;  // where each street's pieces went
  std::unordered_map<std::string, size_t> tileIdx;  // key -> index in `tiles`
  double hT_ = 0, hG_ = 0, hE_ = 0, hB_ = 0;
  const TileData* tileAt(const std::string& k) const { auto it = tileIdx.find(k); return it == tileIdx.end() ? nullptr : &tiles[it->second]; }
  bool has(const std::string& k) const { return tileIdx.count(k) > 0; }
  // (port) a house on a slope whose roof would come out through the street above it by a little (Sausalito, 1.1 m: the rider sat under a white slab) ends below the street
  static constexpr double STREET_OVER_HOUSE = 4.0, STREET_ROOF_UP = 2.5;   // metres the street must lie over the house's foot; a roof higher than this over the street is a real house
  static bool inFlat_(const Flat& r, double x, double z) { bool o = false; for (size_t i = 0, j = r.size() - 2; i + 1 < r.size(); j = i, i += 2) if ((r[i + 1] > z) != (r[j + 1] > z) && x < (r[j] - r[i]) * (z - r[i + 1]) / (r[j + 1] - r[i + 1]) + r[i]) o = !o; return o; }
  static void lowerUnderStreets(TileData& t) {
    for (PackedBuilding& b : t.buildings) {
      if (!b.baseY || !b.height || (b.minHeight && *b.minHeight > 0.1) || b.partOf || b.ring.size() < 6) continue;
      double x0 = 1e18, z0 = 1e18, x1 = -1e18, z1 = -1e18; for (size_t i = 0; i + 1 < b.ring.size(); i += 2) x0 = std::min(x0, b.ring[i]), x1 = std::max(x1, b.ring[i]), z0 = std::min(z0, b.ring[i + 1]), z1 = std::max(z1, b.ring[i + 1]);
      double low = 1e18; for (const PackedEdge& e : t.edges) {
        if (!e.heights || e.foot || e.bridge || e.tunnel || e.ramp) continue; const auto& H = *e.heights; const double W = e.width / 2;
        for (size_t k = 1; k * 2 + 1 < e.points.size() && k < H.size(); k++) { const double ax = e.points[k * 2 - 2], az = e.points[k * 2 - 1], bx = e.points[k * 2], bz = e.points[k * 2 + 1];
          if (std::max(ax, bx) + W < x0 || std::min(ax, bx) - W > x1 || std::max(az, bz) + W < z0 || std::min(az, bz) - W > z1) continue; const int n = std::max(1, (int)std::ceil(std::hypot(bx - ax, bz - az)));
          for (int q = 0; q <= n; q++) { const double u = (double)q / n; const double L = std::max(1e-6, std::hypot(bx - ax, bz - az)), nx = (bz - az) / L * W, nz = (ax - bx) / L * W;
            for (double s : {-1.0, 0.0, 1.0}) if (inFlat_(b.ring, ax + (bx - ax) * u + nx * s, az + (bz - az) * u + nz * s)) low = std::min(low, H[k - 1] + (H[k] - H[k - 1]) * u); } } }
      const double roof = *b.baseY + *b.height; if (low < 1e17 && low - *b.baseY > STREET_OVER_HOUSE && roof > low - 0.4 && roof < low + STREET_ROOF_UP) { b.height = low - 0.6 - *b.baseY; b.roof = "flat"; b.roofHeight = 0; }
    }
  }
  /** City.ingest of one tile (x, z: its grid key; tx, ty: the file's own) */
  void ingestOne(TileData&& t, double tx, double ty, int x, int z, bool keepBuildingsIn) {
    const std::string key = t.key.empty() ? tileKeyStr(tx, ty) : t.key;
    if (tileIdx.count(key)) return;
    struct H { double& a; double h0 = profOn() ? heapMB() : 0; explicit H(double& x) : a(x) {} ~H() { if (profOn()) a += heapMB() - h0; } };
    { H h(hT_); terrain->addTile(tx, ty, t.terrain); }
    std::vector<double> mine;
    // city.ts:2840 ingest(): every surface way once (edgeSeen), a raised one whole, a ground one in pieces, each bucketed by its first point
    for (const PackedEdge& e : t.edges) {
      if (!onSurface(e)) continue;
      { H h(hG_); if (grade.add(e)) terrain->invalidateHeights(); }  // (fileTileGrade: city.ts:2800)
      if (forgets) { mine.push_back(e.id); gradeRefs[e.id]++; }
      if (edgeSeen.count(e.id)) continue;
      edgeSeen.insert(e.id);
      // TODO city.ts:2835 FLUSH_FOOT_RAMPS: a foot ramp lying on the ground at every vertex is a footway on it, not raised (viaduct 'paris' only)
      const bool raised = e.bridge || e.ramp;  // package.ts:521 isRaised
      if (raised) raisedIds.insert(e.id);
      for (const PackedEdge& p : raised ? std::vector<PackedEdge>{e} : splitLong(e)) {
        const auto [bx, bz] = tileOf(p.points[0], p.points[1]);
        { H h(hE_); edgesIn[tileKeyStr(bx, bz)].push_back(p); }
        if (forgets) edgeBuckets[e.id].push_back(tileKeyStr(bx, bz));
      }
    }
    if (forgets) gradeIn[key] = std::move(mine);
    lowerUnderStreets(t);
    { H h(hB_); if (keepBuildingsIn) buildingsIn[key] = t.buildings; }
    keys.push_back({x, z});
    tileIdx[key] = tiles.size();
    tiles.push_back(std::move(t));
  }
  /** city.ts:2756 forget + terrain.dropTile: a far tile's buildings, grade claims, terrain block and tile data go; its streets stay in edgesIn (as the TS City keeps them) */
  void forget(const std::string& k) {
    auto it = tileIdx.find(k);
    if (it == tileIdx.end()) return;
    const size_t i = it->second;
    buildingsIn.erase(k);
    bool gone = false;
    if (auto g = gradeIn.find(k); g != gradeIn.end()) {
      std::unordered_set<double> dead;
      for (double id : g->second) { auto r = gradeRefs.find(id); if (r == gradeRefs.end()) continue; if (--r->second > 0) continue; gradeRefs.erase(r); dead.insert(id); if (grade.remove(id)) gone = true; }
      gradeIn.erase(g);
      // the streets no held tile carries: their pieces leave edgesIn, and coming back they are filed again (bounded forever: MOBILE-PROFILE.md Memory)
      std::set<std::string> bks;
      for (double id : dead) { auto b = edgeBuckets.find(id); if (b == edgeBuckets.end()) continue; bks.insert(b->second.begin(), b->second.end()); edgeBuckets.erase(b); edgeSeen.erase(id); raisedIds.erase(id); }
      for (const std::string& bk : bks) {
        auto l = edgesIn.find(bk); if (l == edgesIn.end()) continue;
        l->second.erase(std::remove_if(l->second.begin(), l->second.end(), [&](const PackedEdge& e) { return dead.count(e.id) > 0; }), l->second.end());
        if (l->second.empty()) edgesIn.erase(l);
      }
    }
    if (gone) terrain->invalidateHeights();
    double tx = 0, tz = 0;
    std::sscanf(k.c_str(), "%lf,%lf", &tx, &tz);
    terrain->dropTile(tx, tz);
    tiles.erase(tiles.begin() + (long)i);  // (order kept: buildingsNear / the map graph read the tiles in arrival order, as the TS Maps do)
    keys.erase(keys.begin() + (long)i);
    tileIdx.clear();
    for (size_t j = 0; j < tiles.size(); j++) tileIdx[tiles[j].key] = j;
  }
};

}  // namespace geo
