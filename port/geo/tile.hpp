// geo::TileData + adaptTile — src/map/adapt.ts (v3 tile JSON → the runtime TileData every builder reads), line by line.
// Field names follow src/city/package.ts / tiles.ts. Rarely-read nested records (palette, form, lid…) stay geo::Json.
// FRAME: v3 {x, y} cm from the tile corner → {x, z} metres; v3 z (cm above zFloor) → metres.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "json.hpp"
#include "jsnum.hpp"
#include "traffic/turned_map.hpp"

namespace geo {

// format.ts:231 street flags, :233 rail flags, :353 item stride, :356 item flags
namespace SF { enum : int { foot = 1, oneway = 2, bridge = 4, tunnel = 8, passage = 16, ramp = 32, crossing = 64, park = 128, bore = 256, cut = 512,
  authored = 1024, busRight = 2048, busLeft = 4096, paintTransit = 8192, paintBike = 16384, trench = 32768 }; }
namespace RF { enum : int { bridge = 1, cable = 2, light = 4, funicular = 8, disused = 16 }; }
TUNE(int, ITEM_STRIDE, 8);
namespace IF { enum : int { park = 1 }; }

// tree-forms.ts:9
inline const std::vector<std::string>& TREE_FORMS() {
  static const std::vector<std::string> v = {"", "plane", "evergreen", "laurel", "ficus", "myrtle", "olive", "bottlebrush", "plum", "blossom",
    "pear", "flowering", "deciduous", "columnar", "weeping", "eucalyptus", "pine", "cypress", "canary", "fan", "queen", "spiky", "windmill",
    "oak", "treefern", "ficusGiant"};
  return v;
}
// convert.ts:94 FURNITURE_TYPE, inverted (adapt.ts FURNITURE_KIND: v → k)
inline std::string furnitureKind(const std::string& type) {
  static const std::pair<const char*, const char*> T[] = {{"metro", "metro.entrance"}, {"fountain", "fountain"}, {"column", "column.advert"},
    {"kiosk", "kiosk"}, {"bikeshare", "bikeshare"}, {"signals", "signals"}, {"tramstop", "tramstop"}, {"billboard", "billboard"},
    {"stop", "sign.stop"}, {"busstop", "busstop"}, {"postbox", "postbox"}, {"hydrant", "hydrant"}, {"clock", "clock.street"},
    {"callbox", "callbox.fire"}};
  for (auto& kv : T) if (type == kv.second) return kv.first;
  return type;
}

using Flat = std::vector<double>;  // x,z pairs, metres

struct PackedEdge {
  double id = 0, a = 0, b = 0; Flat points; std::string surface; double width = 0, walk = 0; bool foot = false; std::string kind;
  std::optional<std::string> name; std::optional<std::vector<double>> heights; std::optional<std::string> service; std::optional<double> stepPitch;
  bool sideRamp = false, stoneSteps = false, oneway = false; std::optional<double> layer;
  bool bridge = false, tunnel = false, passage = false, ramp = false, bore = false, cut = false, trench = false;
  std::optional<double> trenchTo; bool authored = false, crossing = false, park = false; int busSide = 0; int paint = 0;
  std::string walkStyle;  // package.ts:62 'steel'|'glazed'|'timber' (tools/defense-decks only: never in a v3 tile)
  bool inSquare = false;  // park-area.ts squareWalks: a footway across a paved square (ridden, not painted)
  bool onModel = false;  // package.ts:39 on a model's own paved level (city/model-walks.ts liftPackedWalks): set as the tile loads, not baked
};
struct PackedRail {
  double id = 0; Flat points; std::string kind; bool bridge = false; std::optional<double> layer; std::optional<std::vector<double>> heights;
  bool cable = false, light = false, funicular = false, disused = false;
};
struct PackedBridge { double id = 0; Flat ring; std::optional<std::string> name; std::optional<std::array<double, 3>> lid; };
struct PackedBuilding {
  double id = 0; Flat ring; std::string style; std::string roof; double roofHeight = 0; std::array<double, 3> roofColour{};
  std::optional<double> roofDirection, levels, height, minHeight, partOf; std::optional<bool> stretch; bool noShops = false;
  Json palette; std::vector<Flat> holes; bool levelsInferred = false; std::optional<std::string> archetype; Json form;
  std::optional<double> baseY;
  bool vault = false;  // prepare.ts: a landmark's claimed building the city's passage vault is drawn into
};
TUNE(double, TINY_HOUSE, 0.0);   // m2 of ground (port): smaller than this, and there is no shop glass with a room behind it (the rooms are 6 m deep); 0 in the code, set in tune/city.conf
TUNE(double, NARROW_HOUSE, 0.0);   // m: nor in one whose narrowest side is under this
TUNE(double, NARROW_SHOP, 0.0);   // m: but a real shop, one the map knows, keeps its front in a house at least this wide (0: as NARROW_HOUSE)
inline bool tinyHouse(const PackedBuilding& b, bool mapped = false) { const double NARROW = mapped && NARROW_SHOP > 0 ? std::min((double)NARROW_SHOP, (double)NARROW_HOUSE) : (double)NARROW_HOUSE; if (b.partOf || TINY_HOUSE <= 0) return false; double a = 0; const size_t n = b.ring.size() / 2; for (size_t i = 0; i < n; i++) { const size_t j = (i + 1) % n; a += b.ring[i * 2] * b.ring[j * 2 + 1] - b.ring[j * 2] * b.ring[i * 2 + 1]; } if (std::fabs(a) / 2 < TINY_HOUSE) return true;
  if (NARROW > 0) for (size_t i = 0; i < n; i++) { const size_t j = (i + 1) % n; const double ex = b.ring[j * 2] - b.ring[i * 2], ez = b.ring[j * 2 + 1] - b.ring[i * 2 + 1], l = std::hypot(ex, ez); if (l < .3) continue; double lo = 1e9, hi = -1e9; for (size_t k = 0; k < n; k++) { const double d = (b.ring[k * 2] * ez - b.ring[k * 2 + 1] * ex) / l; lo = std::min(lo, d); hi = std::max(hi, d); } if (hi - lo < NARROW) return true; }   // (its narrowest side)
  return false; }
struct PackedFringe {
  Flat ring; double height = 0; std::string style; double id = 0; std::string roof; double roofHeight = 0; std::array<double, 3> roofColour{};
  Json palette; std::optional<double> baseY;
};
struct TileArea {
  std::string kind; Flat ring; double of = 0; std::vector<Flat> holes; bool hasHoles = false;
  bool top = false, sea = false, brick = false; std::optional<std::string> surface; bool beds = false, moss = false, parking = false;
  std::optional<double> level;
};
struct PackedFurniture { double x = 0, z = 0; std::string kind; bool wallace = false, shelter = false; std::optional<double> y; };
struct PackedPoi { double x = 0, z = 0; std::string name, kind; };
struct PackedLandmark {
  double id = 0; std::string name, kind; double tier = 0, x = 0, z = 0;
  struct { double x, z, nx, nz, len; } frontage{}; std::optional<std::array<double, 2>> totem;
};
struct PackedBoat { Json id; Flat ring; Json name; };
struct PackedCourt { std::string sport; double x = 0, z = 0, heading = 0, len = 0, wid = 0; bool half = false, clay = false; };
struct TileTerrain { double step = 0, cols = 0; std::vector<double> dm; Json src; std::optional<double> resM; };

struct PavedTile;
struct TileData {
  std::string key;
  std::vector<PackedEdge> edges; std::vector<PackedBuilding> buildings; std::vector<PackedBuilding> claimedBuildings; std::vector<PackedFringe> fringe; std::vector<TileArea> areas;
  std::vector<double> trees; std::vector<PackedPoi> pois; std::vector<PackedFurniture> furniture; std::vector<PackedLandmark> landmarks;
  std::vector<PackedRail> rails; std::vector<double> plantings; std::optional<std::vector<double>> plantingY;
  std::vector<PackedBoat> boats; std::vector<PackedBridge> bridges; std::vector<PackedCourt> courts; std::optional<TileTerrain> terrain;
  std::shared_ptr<const PavedTile> paving;   // (port) paving.hpp: made as the tile is read, shared by the terrains that take it; null: not yet
};

struct MapIndexLite { double zFloor = 0, tile = 0; Json dict; };

// adapt.ts:20-22
constexpr double CDEG_TO_RAD = 3.141592653589793 / 18000;
inline double r2(double v) { return jsRound(v * 100) / 100; }
inline std::array<double, 3> intToRgb(double c) {
  const int32_t i = toInt32(c);
  return {((i >> 16) & 255) / 255.0, ((i >> 8) & 255) / 255.0, (i & 255) / 255.0};
}

// adapt.ts:52
inline TileData adaptTile(const Json& m, const MapIndexLite& idx) {
  const double ox = m["tx"].n * idx.tile * 100;
  const double oy = m["ty"].n * idx.tile * 100;
  const double zf = idx.zFloor;
  const Json& dict = idx.dict;
  auto X = [&](double v) { return (v + ox) / 100; };
  auto Z = [&](double v) { return (v + oy) / 100; };
  auto H = [&](double z) { return (z + zf) / 100; };
  const Json& nodes = m["nodes"];
  auto nx = [&](double i) { return X(nodes.a[(size_t)(3 * i)].n); };
  auto nz = [&](double i) { return Z(nodes.a[(size_t)(3 * i + 1)].n); };
  const Json& ways = m["ways"];
  auto flat = [&](double way) {
    Flat out;
    for (const Json& n : ways.a[(size_t)way]["nodes"].a) { out.push_back(nx(n.n)); out.push_back(nz(n.n)); }
    return out;
  };
  auto zsOf = [&](size_t way) {
    std::vector<double> zs;
    const Json& w = ways.a[way];
    if (w.has("z") && !w["z"].isNull()) for (const Json& z : w["z"].a) zs.push_back(z.n);
    else for (const Json& n : w["nodes"].a) zs.push_back(nodes.a[(size_t)(3 * n.n + 2)].n);
    return zs;
  };
  auto any = [](const std::vector<double>& zs) { for (double z : zs) if (z != 0) return true; return false; };
  auto dictStr = [&](const char* table, double i) { return dict[table].a[(size_t)i].s; };
  auto opt = [](const Json& j) -> std::optional<double> { if (j.type == Json::Num) return j.n; return std::nullopt; };
  auto truthy = [](const Json& j) { return (j.type == Json::Bool && j.b) || (j.type == Json::Num && j.n != 0 && !std::isnan(j.n)) ||
                                       (j.type == Json::Str && !j.s.empty()) || j.type == Json::Arr || j.type == Json::Obj; };

  TileData t;
  t.key = m["key"].s;

  for (size_t wi = 0; wi < ways.a.size(); wi++) {
    const Json& w = ways.a[wi];
    const std::string& role = w["role"].s;
    if (role == "street") {
      const auto zs = zsOf(wi);
      const int f = toInt32(w["flags"].num(0));
      PackedEdge e;
      e.id = w["id"].n; e.a = w["a"].n; e.b = w["b"].n; e.points = flat(wi); e.surface = w["surface"].s;
      e.width = w["width"].n / 100; e.walk = w["walk"].n / 100; e.foot = !!(f & SF::foot); e.kind = dictStr("kinds", w["kind"].n);
      if (w.has("name")) e.name = dictStr("names", w["name"].n);
      if (any(zs)) { std::vector<double> h; for (double z : zs) h.push_back(H(z)); e.heights = h; }
      if (w.has("service")) e.service = w["service"].s;
      if (w.has("stepPitch")) e.stepPitch = w["stepPitch"].n / 100;
      if (truthy(w["sideRamp"])) e.sideRamp = true;
      if (truthy(w["stoneSteps"])) e.stoneSteps = true;
      if (f & SF::oneway) e.oneway = true;
      e.layer = opt(w["layer"]);
      if (f & SF::bridge) e.bridge = true;
      if (f & SF::tunnel) e.tunnel = true;
      if (f & SF::passage) e.passage = true;
      if (f & SF::ramp) e.ramp = true;
      if (f & SF::bore) e.bore = true;
      if (f & SF::cut) e.cut = true;
      if (f & SF::trench) e.trench = true;
      if (w.has("trenchTo")) e.trenchTo = w["trenchTo"].n / 10;
      if (f & SF::authored) e.authored = true;
      if (f & SF::crossing) e.crossing = true;
      if (f & SF::park) e.park = true;
      if (f & (SF::busRight | SF::busLeft)) e.busSide = ((f & SF::busRight) ? 1 : 0) | ((f & SF::busLeft) ? 2 : 0);
      if (f & (SF::paintTransit | SF::paintBike)) e.paint = ((f & SF::paintTransit) ? 1 : 0) | ((f & SF::paintBike) ? 2 : 0);
      turned_map::turnTile(e);   // (tests only)
      t.edges.push_back(std::move(e));
    } else if (role == "rail") {
      const auto zs = zsOf(wi);
      const int f = toInt32(w["flags"].num(0));
      PackedRail r;
      r.id = w["id"].n; r.points = flat(wi); r.kind = dictStr("kinds", w["kind"].n);
      if (f & RF::bridge) r.bridge = true;
      r.layer = opt(w["layer"]);
      if (any(zs)) { std::vector<double> h; for (double z : zs) h.push_back(H(z)); r.heights = h; }
      if (f & RF::cable) r.cable = true;
      if (f & RF::light) r.light = true;
      if (f & RF::funicular) r.funicular = true;
      if (f & RF::disused) r.disused = true;
      t.rails.push_back(std::move(r));
    } else if (role == "bridge") {
      PackedBridge b;
      b.id = w["id"].n; b.ring = flat(wi);
      if (w.has("name")) b.name = dictStr("names", w["name"].n);
      if (truthy(w["lid"])) b.lid = std::array<double, 3>{w["lid"][0].n, w["lid"][1].n, w["lid"][2].n};
      t.bridges.push_back(std::move(b));
    }
  }

  // adapt.ts:127 roofFields, :131 packed
  auto packed = [&](const Json& b, double id, std::optional<double> partOf) {
    PackedBuilding p;
    p.id = id; p.ring = flat(b["way"].n); p.style = dictStr("styles", b["style"].n);
    const Json& r = b["roof"];
    p.roof = r["shape"].s; p.roofHeight = r["h"].n / 100; p.roofColour = intToRgb(r["colour"].n);
    if (r.has("dir")) p.roofDirection = r["dir"].n * CDEG_TO_RAD;
    p.levels = opt(b["levels"]);
    if (b.has("h")) p.height = b["h"].n / 100;
    if (b.has("minH")) p.minHeight = b["minH"].n / 100;
    p.partOf = partOf;
    if (b.has("stretch")) p.stretch = b["stretch"].b;
    if (truthy(b["noShops"])) p.noShops = true;
    if (truthy(b["palette"])) p.palette = b["palette"];
    if (truthy(b["holes"])) for (const Json& h : b["holes"].a) p.holes.push_back(flat(h.n));
    if (truthy(b["levelsInferred"])) p.levelsInferred = true;
    if (b.has("archetype")) p.archetype = dictStr("archetypes", b["archetype"].n);
    if (truthy(b["form"])) p.form = b["form"];
    if (b["z"].num(0) > 0) p.baseY = H(b["z"].n);
    return p;
  };
  for (const Json& b : m["buildings"].a) {
    const std::string& kind = b["kind"].s;
    if (kind == "simple" || kind == "kit" || kind == "mesh" || kind == "procedural") continue;  // no v2 form (adapt.ts:155)
    if (b["lod"].s == "far") {
      const Json& r = b["roof"];
      PackedFringe fr;
      fr.ring = flat(b["way"].n); fr.height = b["h"].n / 100; fr.style = dictStr("styles", b["style"].n); fr.id = b["seed"].n;
      fr.roof = r["shape"].s; fr.roofHeight = r["h"].n / 100; fr.roofColour = intToRgb(r["colour"].n);
      if (truthy(b["palette"])) fr.palette = b["palette"];
      if (b["z"].num(0) > 0) fr.baseY = H(b["z"].n);
      t.fringe.push_back(std::move(fr));
      continue;
    }
    if (b.has("way")) t.buildings.push_back(packed(b, b["seed"].n, std::nullopt));
    if (b.has("parts"))
      for (const Json& p : b["parts"].a) t.buildings.push_back(packed(p, p["seed"].n, b.has("way") ? std::nullopt : std::optional<double>(b["seed"].n)));
  }

  for (const Json& a : m["areas"].a) {
    TileArea r;
    r.kind = a["kind"].s; r.ring = flat(a["way"].n); r.of = a["of"].n;
    if (truthy(a["holes"])) { r.hasHoles = true; for (const Json& h : a["holes"].a) r.holes.push_back(flat(h.n)); }
    if (truthy(a["top"])) r.top = true;
    if (truthy(a["sea"])) r.sea = true;
    if (truthy(a["brick"])) r.brick = true;
    if (truthy(a["surface"])) r.surface = a["surface"].s;
    if (truthy(a["beds"])) r.beds = true;
    if (truthy(a["moss"])) r.moss = true;
    if (truthy(a["parking"])) r.parking = true;
    if (a.has("level")) r.level = H(a["level"].n);
    t.areas.push_back(std::move(r));
  }

  // adapt.ts:184 items
  const Json& it = m["items"];
  if (truthy(it)) {
    const auto& d = it["data"].a;
    const Json& flags = it["flags"];
    for (size_t i = 0, k = 0; i < d.size(); i += ITEM_STRIDE, k++) {
      const double x = X(d[i].n), z = Z(d[i + 1].n);
      const std::string& type = dictStr("items", d[i + 4].n);
      if (type == "tree.osm") { t.trees.push_back(x); t.trees.push_back(z); continue; }
      if (type == "tree" || type.rfind("tree.", 0) == 0) {
        const std::string name = type == "tree" ? "" : type.substr(5);
        double form = 0;
        if (!name.empty()) {
          form = -1;
          const auto& F = TREE_FORMS();
          for (size_t q = 0; q < F.size(); q++) if (F[q] == name) { form = (double)q; break; }
        }
        if (form < 0) {
          bool fnum = name.size() > 1 && name[0] == 'f';
          for (size_t q = 1; q < name.size() && fnum; q++) fnum = name[q] >= '0' && name[q] <= '9';
          form = fnum ? std::strtod(name.c_str() + 1, nullptr) : 0;
        }
        const double fl = flags.type == Json::Arr && k < flags.a.size() ? flags.a[k].num(0) : 0;
        const int park = (toInt32(fl) & IF::park) ? 1 : 0;
        t.plantings.insert(t.plantings.end(), {x, z, d[i + 5].n / 100, r2(d[i + 3].n * CDEG_TO_RAD), park + 2 * form});
        if (!t.plantingY) t.plantingY.emplace();
        t.plantingY->push_back(d[i + 2].n > 0 ? H(d[i + 2].n) : NAN);
        continue;
      }
      PackedFurniture f;
      f.x = x; f.z = z;
      if (type == "fountain.wallace") { f.kind = "fountain"; f.wallace = true; }
      else if (type == "busstop.shelter") { f.kind = "busstop"; f.shelter = true; }
      else f.kind = furnitureKind(type);
      if (d[i + 2].n > 0) f.y = H(d[i + 2].n);
      t.furniture.push_back(std::move(f));
    }
  }

  for (const Json& p : m["places"].a) {
    if (!p.has("tier")) { t.pois.push_back({X(p["x"].n), Z(p["y"].n), dictStr("names", p["name"].n), p["kind"].s}); continue; }
    const Json& pl = p["plate"];
    PackedLandmark l;
    l.id = std::strtod(p["building"].s.c_str() + 1, nullptr); l.name = dictStr("names", p["name"].n); l.kind = p["kind"].s; l.tier = p["tier"].n;
    l.x = X(p["x"].n); l.z = Z(p["y"].n);
    l.frontage = {X(pl[0].n), Z(pl[1].n), pl[2].n / 1e4, pl[3].n / 1e4, pl[4].n / 100};
    if (truthy(p["totem"])) l.totem = std::array<double, 2>{X(p["totem"][0].n), Z(p["totem"][1].n)};
    t.landmarks.push_back(std::move(l));
  }
  for (const Json& b : m["boats"].a) {
    PackedBoat boat;
    boat.id = b["id"];
    for (size_t i = 0; i < b["ring"].a.size(); i++) boat.ring.push_back(i % 2 ? Z(b["ring"].a[i].n) : X(b["ring"].a[i].n));
    if (b.has("name")) boat.name = b["name"];
    t.boats.push_back(std::move(boat));
  }
  for (const Json& c : m["courts"].a) {
    PackedCourt court{c["sport"].s, X(c["x"].n), Z(c["y"].n), c["heading"].n, c["len"].n / 100, c["wid"].n / 100};
    if (truthy(c["half"])) court.half = true;
    if (truthy(c["clay"])) court.clay = true;
    t.courts.push_back(std::move(court));
  }
  if (truthy(m["terrain"])) {
    const Json& g = m["terrain"];
    TileTerrain tt;
    tt.step = g["step"].n; tt.cols = g["cols"].n;
    for (const Json& z : g["z"].a) tt.dm.push_back((z.n + zf) / 10);
    if (truthy(g["src"])) tt.src = g["src"];
    if (truthy(g["resM"])) tt.resM = g["resM"].n;
    t.terrain = std::move(tt);
  }
  return t;
}

}  // namespace geo
