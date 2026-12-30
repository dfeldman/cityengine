// city_buildings.hpp — the BUILDING CALL SITE of src/render/city.ts: the `yield 'buildings'` loop of City.buildSteps (city.ts:6812-7005)
// plus the helpers it closes over (City.archesFor :7126, the ATTIC table :7291, groundAtWall :2084) and the data the loop needs from
// src/city/specials.ts. In the TS this is a slice of one 400-line generator method; here `buildingsStep` is the loop (name: what the TS
// calls that section, `yield 'buildings'`), `planBuildingCall` is one pass of its body up to the `buildBuilding(...)` call (so a test can read
// the arguments), and BuildingsEnv carries the City fields the body reads (`this.nearEdges`, `this.awningStreets`, `this.mainStreets`,
// `this.passageGrid`, `this.profile`, `this.terrain`, `this.buildingsIn`, `this.off`).
//
// Not here (each a `// TODO city.ts:<line>` where it would sit): hand-placed sign meshes of a label (flatSignMesh), ivy (building-ivy.ts),
// recordWalls/DRAWN_WALLS (signs.ts slotFor), the pickable spans, ZCHECK, `coversBuilding` (landmarks' claimed buildings), the parishouses layer.
#pragma once
#include "roof_posts.hpp"
#include "landmarks/paris_gallery_rows.hpp"
#include "tune.hpp"
#include <functional>
#include <set>
#include "appearance.hpp"
#include "building_ivy.hpp"
#include "murals.hpp"
#include "city_helpers.hpp"
#include "buildings.hpp"
#include "city_data.hpp"
#include "deck_cap.hpp"
#include "facade.hpp"
#include "footing.hpp"
#include "frontage.hpp"
#include "hand_looks.hpp"
#include "poi_fronts.hpp"
#include "limestone_grade.hpp"
#include "passages.hpp"
#include "passage_solid.hpp"
#include "walk_fronts.hpp"
#include "marin_houses.hpp"
#include "stilts.hpp"
#include "apart.hpp"
#include "roofs.hpp"
#include "sliver.hpp"
#include "front_fences.hpp"
#include "lane_before.hpp"
#include "shop_goods.hpp"

namespace geo {

// city.ts:321
inline bool isMainStreet(const std::string& kind) { return kind == "primary" || kind == "secondary" || kind == "tertiary"; }

// appearance.ts:228 `LOOKS_ON = LOOKS_MODE !== 'generic'`: the game's default is generic (the owner's `?looks` switch is off), so lookFor is never asked.
// TODO city.ts:6882 lookFor(b.id, b.style) (appearance.ts:100, the experimental labels/haiku data) is not ported; LOOKS_ON stays false.
TUNE(bool, LOOKS_ON, false);

// ---- city.ts:7291 the mansard storey ---------------------------------------------------------------------------------------
struct AtticTable {
  double minRoof = 2.5, minLevels = 3, minWalls = 6, ground = 4.6, storey = 3.2, maxWalls = 5, maxStorey = 4.4;
  std::vector<std::string> roofs{"mansard", "hipped"}, styles{"haussmann", "marais", "classical"};
};
inline const AtticTable ATTIC;
inline bool inList(const std::vector<std::string>& v, const std::string& s) { for (auto& x : v) if (x == s) return true; return false; }

// ---- src/city/specials.ts --------------------------------------------------------------------------------------------------
struct Special { std::string kind, part, brand; };
inline std::map<long long, Special> SPECIALS;  // data/appearance/specials.json
inline void loadSpecials(const std::string& json) {
  SPECIALS.clear();
  const Json t = Json::parse(json);
  for (auto& kv : t.o) SPECIALS[std::strtoll(kv.first.c_str(), nullptr, 10)] = {kv.second["kind"].s, kv.second["part"].s, kv.second["brand"].s};
}
// specials.ts:22
inline const Special* specialFor(double id) { auto it = SPECIALS.find((long long)id); return it == SPECIALS.end() ? nullptr : &it->second; }

TUNE(double, SHOP_SEAT, 0);          // 1 (port): a house with real shops stands at its shops' pavement, not at its lowest corner (0: as the TS)
TUNE(double, SHOP_SEAT_FROM, 1.0);   // m: where the pavement at a shop's door lies more than this over the lowest corner; up to it the shop's own step does
TUNE(double, SHOP_SEAT_MOST, 3.0);   // m: a house that would go up further stays (its other side is a front too, a storey lower, and would be a bare wall)
TUNE(double, SHOP_SEAT_LEAST, 3.4);  // m of house that must be left over the pavement
inline void (*SHOP_SEATED)(const PackedBuilding&, double) = nullptr;   // (tests) told of each
namespace special_detail {
inline std::string lower(std::string s) { for (char& c : s) c = (char)std::tolower((unsigned char)c); return s; }
// specials.ts:25 BRANDS / :32 PLAIN / :33 brandOf
inline std::pair<const char*, const char*> brandOf(const std::string& b) {
  const std::string l = lower(b);
  if (l == "shell") return {"#f6c400", "#d52b1e"};
  if (l == "chevron") return {"#f4f4f2", "#0b5aa8"};
  if (l == "76") return {"#f37021", "#1c4f9c"};
  if (l == "arco") return {"#0b5aa8", "#f4f4f2"};
  if (l == "valero") return {"#f4f4f2", "#00539b"};
  if (l == "roof") return {"#cfcdc6", "#a3a19b"};   // (port) any other roof on posts: roof_posts.hpp
  return {"#f2f1ec", "#c0392b"};
}
inline Json obj(std::initializer_list<std::pair<const char*, Json>> kv) { Json o = Json::object(); for (auto& p : kv) o.set(p.first, p.second); return o; }
// `{...a, ...b}`
inline Json spread(const std::optional<Json>& a, const Json& b) { Json o = Json::object(); if (a) for (auto& kv : a->o) o.set(kv.first, kv.second); for (auto& kv : b.o) o.set(kv.first, kv.second); return o; }
}  // namespace special_detail

// specials.ts:36 The look a special building is drawn with, over any photo label it also has.
inline AppearanceLook specialLook(const Special& s, const std::optional<AppearanceLook>& label) {
  using namespace special_detail;
  const auto [fascia, stripe] = brandOf(s.brand);
  AppearanceLook k;
  std::optional<std::string> sign;
  if (!s.brand.empty() && s.brand != "independent") { std::string u = s.brand; for (char& c : u) c = (char)std::toupper((unsigned char)c); sign = u; }
  k.style = "bauhaus";
  if (s.part == "canopy") {
    // a flat slab in the brand's colour, its edge striped: no windows, no storeys, nothing below but its columns
    k.palette = obj({{"wall", fascia}, {"trim", stripe}, {"ground", fascia}});
    k.dress = obj({{"blank", true}, {"solid", true}, {"cap", "plain"}, {"balconies", false}, {"fireEscape", false}, {"bayStacks", 0}, {"shops", "none"}, {"canopy", false}});
    return k;
  }
  if (s.part == "shop") {
    k.levels = 1; k.sign = sign;
    k.palette = obj({{"wall", "#ecebe6"}, {"accent", fascia}, {"trim", stripe}});
    k.dress = obj({{"ground", obj({{"garages", 0}, {"shops", "all"}, {"entrance", "none"}})}, {"shopGlass", "full"}, {"fascia", true}, {"blank", true},
                   {"cap", "plain"}, {"balconies", false}, {"fireEscape", false}, {"bayStacks", 0}});
    return k;
  }
  // a car wash: open bays under a fascia, its name over them
  if (label) k = *label;
  k.style = "bauhaus"; k.levels = 1; k.sign = label && label->sign ? label->sign : sign;
  k.palette = spread(label ? label->palette : std::nullopt, obj({{"accent", stripe}}));
  k.dress = spread(label ? label->dress : std::nullopt,
                   obj({{"ground", obj({{"garages", 99}, {"shops", "none"}, {"entrance", "none"}})}, {"garageTint", "#2e2e30"}, {"fascia", true},
                        {"blank", true}, {"cap", "panel"}, {"balconies", false}, {"fireEscape", false}, {"bayStacks", 0}}));
  return k;
}

// ---- the City state the loop reads ------------------------------------------------------------------------------------------
struct BuildingsEnv {
  CityData* city = nullptr;                     // this.profile, this.terrain, this.atlas, this.buildingsIn, this.edgesIn
  std::set<std::string> off;                    // this.off: debug switches ('bury', 'courts', 'ivy', …)
  bool housesLayer = false;                     // city.ts:2517: the parishouses layer was added (it draws isMansardHouse buildings itself)
  /** city.ts:3161 coversBuilding: a building a landmark / bridge model draws itself. TODO city.ts:3161: needs the landmarks' coverAreas (not ported) */
  std::function<bool(const PackedBuilding&)> coversBuilding;

  // per tile, set by beginTile (city.ts:3898-3908)
  std::vector<PackedEdge> nearEdges;            // this.nearEdges: the ways of the 3x3 tiles round the tile
  bool galleries = false;  // (port) the covered walks of paris_gallery_rows.hpp are cut out of the houses (the game; the goldens keep the TS's)
  std::optional<StreetIndex> awningStreets, mainStreets;  // this.awningStreets / this.mainStreets, built on the first streetOf
  // city.ts:7127 this.passageGrid: nearEdges' passages by 50 m cell
  std::map<std::string, std::vector<const PackedEdge*>> passageGrid;
  bool passageBuilt = false;
  /** city.ts:6956 DRAWN_WALLS: when set, each building's walls as drawn (buildings.ts recordWalls) go in here by id, for the shop signs (signs.hpp) */
  std::map<double, std::vector<DrawnWall>>* drawn = nullptr;
  /** city.ts:6817 `const ivy = new MeshBuilder()`: when set, the tile's ivy (building-ivy.ts) is built into it (absolute heights); null = no ivy (the TS `off.has('ivy')`) */
  MeshBuilder* ivyOut = nullptr;
  poi_fronts::Decider* poi = nullptr;  // when set (and it has places): the real shops decide the ground floors (poi_fronts.hpp); null = every front as the style guesses it, as the TS
  std::shared_ptr<const poi_fronts::Tile> poiTile;  // ... this tile's
  std::shared_ptr<const building_use::Table> uses;  // when set: rooms behind the windows upstairs, by what each building is for (building_use.hpp); null: none, as the TS
  murals::Out* muralOut = nullptr;   // when set, the wall paintings (murals.hpp) go in here, by picture

  double heightAt(double x, double z) const { return city->terrain->heightAt(x, z); }

  // city.ts:3901 `the streets round this tile, for which way walls and shopfronts face`
  void beginTile(const std::string& k) {
    const size_t comma = k.find(',');
    const double ktx = std::strtod(k.substr(0, comma).c_str(), nullptr), ktz = std::strtod(k.substr(comma + 1).c_str(), nullptr);
    nearEdges.clear();
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
      auto it = city->edgesIn.find(tileKeyStr(ktx + dx, ktz + dz));
      if (it != city->edgesIn.end()) nearEdges.insert(nearEdges.end(), it->second.begin(), it->second.end());
    }
    // TODO city.ts:3897 coverEdges(k) / decksNear(k): edges taken into cover areas, raised decks' own ids
    poiTile = nullptr;
    if (poi && poi->on()) {
      std::vector<const PackedBuilding*> near; std::unordered_set<double> own;
      for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto it = city->buildingsIn.find(tileKeyStr(ktx + dx, ktz + dz)); it != city->buildingsIn.end())
        for (const PackedBuilding& b : it->second) { near.push_back(&b); if (!dx && !dz) own.insert(b.id); }
      if (!own.empty()) poiTile = poi->make(k, near, nearEdges, [&own](const PackedBuilding& b) { return own.count(b.id) > 0; });
    }
    awningStreets.reset(); mainStreets.reset();  // (this.streets = streetIndex(aroundEdges) is only the road drawer's)
    passageGrid.clear(); passageBuilt = false;
  }
};

// everything one pass of the loop body works out and hands buildBuilding (city.ts:6862-6969)
struct BuildingCall {
  bool skyline = false; bool seated = false;   // (port) its floor stands at the street front, over a plinth
  const PackedBuilding* b0 = nullptr;
  PackedBuilding b;                       // after sliverTamed (a copy)
  Ring ring;                              // simplifyRing(unpackPoints(b0.ring))
  double foot = 0;
  std::string styleId; marin::Pick marin; bool marinLow = false;   // (port) marin: the house's kind across the Golden Gate
  const Special* special = nullptr;
  bool posted = false;                    // (port) a roof on posts that no list names (roof_posts.hpp)
  std::optional<AppearanceLook> look;
  std::optional<double> height, minHeight;
  bool attic = false;
  FacadePlan plan;                        // after noFireEscape and gradePalette
  double baseY = 0;                       // 0.16 + foot
  std::optional<RoofIn> roofSpec;
  Roofscape roofscape;                    // the 7th argument (the profile's)
  FacesStreetFn streetOf;
  std::vector<Ring> holes;
  ArchesFn arches;                        // empty = undefined
};

namespace city_buildings_detail {
inline Ring ringOfXZ(const std::vector<double>& flat) { Ring r; for (const XZ& p : unpackPoints(flat)) r.push_back({p.x, p.z}); return r; }
}  // namespace city_buildings_detail

// city.ts:6926 `const streetOf = (i) => …` — what the wall a→c of ring faces
inline FacesStreetFn makeStreetOf(BuildingsEnv& env, const Ring& ring, double foot) {
  return [&env, ring, foot](int i) -> std::optional<StreetFacing> {
    // the ring is anticlockwise, so the outward normal of a→c is (ez, −ex)
    const P2& a = ring[(size_t)i];
    const P2& c = ring[((size_t)i + 1) % ring.size()];
    const double len = jsOr1(jsHypot({c.x - a.x, c.z - a.z}));
    if (!env.awningStreets) {  // city.ts:6931
      std::set<std::string> mainNames;
      for (const PackedEdge& e : env.nearEdges) if (isMainStreet(e.kind) && e.name && !e.name->empty()) mainNames.insert(*e.name);
      std::vector<PackedEdge> road, mainRoad;
      for (const PackedEdge& e : env.nearEdges) if (!e.foot) road.push_back(e);
      env.awningStreets = streetIndex(road, 8);
      for (const PackedEdge& e : road) if (isMainStreet(e.kind) || (e.name && !e.name->empty() && mainNames.count(*e.name))) mainRoad.push_back(e);
      env.mainStreets = streetIndex(mainRoad, 10);
    }
    const double nx = (c.z - a.z) / len;
    const double nz = -(c.x - a.x) / len;
    const double rate = env.city->profile->buildings.awnings;
    const double rise = env.heightAt((a.x + c.x) / 2 + nx * 2, (a.z + c.z) / 2 + nz * 2) - (0.16 + foot);
    // sampled along the wall, not only at its middle
    const int n = (int)jsMax(1, jsMin(8, jsRound(len / 12)));
    auto t = [&](int k) -> std::pair<double, double> {
      const double f = ((double)k + 0.5) / n;
      return {a.x + (c.x - a.x) * f, a.z + (c.z - a.z) * f};
    };
    auto pavement = [&]() -> std::optional<double> { return pavementDepth(*env.awningStreets, (a.x + c.x) / 2, (a.z + c.z) / 2, nx, nz); };
    // an ALLEY in front — the way's centre within 2.6 m of the wall: no shops
    const auto centre = centreDistance(*env.awningStreets, (a.x + c.x) / 2, (a.z + c.z) / 2, nx, nz);
    StreetFacing sf;
    if (centre && *centre < 2.6) { sf.rate = 0; sf.main = false; sf.rise = rise; sf.pavement = pavement(); sf.alley = true; return sf; }
    for (int k = 0; k < n; k++) { const auto p = t(k); if (facesStreet(*env.mainStreets, p.first, p.second, nx, nz)) { sf.rate = rate; sf.main = true; sf.rise = rise; sf.pavement = pavement(); return sf; } }
    for (int k = 0; k < n; k++) { const auto p = t(k); if (facesStreet(*env.awningStreets, p.first, p.second, nx, nz)) { sf.rate = rate * 0.35; sf.main = false; sf.rise = rise; sf.pavement = pavement(); return sf; } }
    return std::nullopt;
  };
}

// city.ts:7126 Where passages cut arches through this building's walls (render/passages.ts), as a per-wall lookup. Empty = undefined.
inline std::vector<PassageEdge> passagesAt(BuildingsEnv& env, const PackedBuilding& b, const Ring& ring) {
  if (!env.passageBuilt) {
    env.passageBuilt = true;
    env.passageGrid.clear();
    for (const PackedEdge& e : env.nearEdges) {
      if (!e.passage) continue;
      std::set<std::string> seen;
      for (size_t i = 0; i < e.points.size(); i += 2) {
        const std::string k = frontageKey(std::floor(e.points[i] / 50), std::floor(e.points[i + 1] / 50));
        if (!seen.insert(k).second) continue;
        env.passageGrid[k].push_back(&e);
      }
    }
  }
  if (b.minHeight.value_or(0) > 0.5) return {};
  std::vector<const PackedEdge*> near;  // a Set<PackedEdge>, insertion order
  std::set<const PackedEdge*> have;
  for (const P2& q : ring) for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) {
    auto it = env.passageGrid.find(frontageKey(std::floor(q.x / 50) + dx, std::floor(q.z / 50) + dz));
    if (it == env.passageGrid.end()) continue;
    for (const PackedEdge* e : it->second) if (have.insert(e).second) near.push_back(e);
  }
  std::vector<PassageEdge> pe;
  for (const PackedEdge* e : near) pe.push_back({e->points, e->width, e->foot, e->name});
  return pe;
}
/** (port) the piers of a house that starts above the street (stilts.hpp): what carries it already, and the ways that go under it */
/** the other buildings and the ways within 12 m of an outline */
inline void nearOf(BuildingsEnv& env, const PackedBuilding& b, const Ring& ring, double baseY, std::vector<stilts::Under>& under, std::vector<through::Way>& ways) {
  double x0 = 1e18, z0 = 1e18, x1 = -1e18, z1 = -1e18; for (const P2& p : ring) x0 = std::min(x0, p.x), x1 = std::max(x1, p.x), z0 = std::min(z0, p.z), z1 = std::max(z1, p.z);
  const auto far = [&](const auto& r) { double a = 1e18, c = 1e18, d = -1e18, e = -1e18; for (const auto& p : r) a = std::min(a, (double)p.x), d = std::max(d, (double)p.x), c = std::min(c, (double)p.z), e = std::max(e, (double)p.z); return a > x1 + 12 || d < x0 - 12 || c > z1 + 12 || e < z0 - 12; };
  const double T = env.city->TILE; const int tx = (int)std::floor(ring[0].x / T), tz = (int)std::floor(ring[0].z / T);
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { const auto it = env.city->buildingsIn.find(tileKeyStr(tx + dx, tz + dz)); if (it == env.city->buildingsIn.end()) continue;
    for (const PackedBuilding& o : it->second) { if (o.id == b.id && o.minHeight.value_or(0) == b.minHeight.value_or(0)) continue; const auto r = unpackPoints(o.ring); if (r.size() < 3 || far(r)) continue; stilts::Under u; for (const XZ& p : r) u.ring.push_back({p.x, p.z}); const double y = o.baseY ? *o.baseY : env.heightAt(r[0].x, r[0].z); u.foot = y + o.minHeight.value_or(0) - baseY; u.top = y + (o.height ? *o.height : o.levels.value_or(2) * 3.2) - baseY; under.push_back(std::move(u)); } }
  for (const PackedEdge& e : env.nearEdges) { const auto r = unpackPoints(e.points); if (r.size() < 2 || far(r)) continue; through::Way w; for (const XZ& p : r) w.p.push_back({p.x, p.z}); w.half = e.width / 2; ways.push_back(std::move(w)); }
}
inline stilts::Plan stiltsOf(BuildingsEnv& env, const PackedBuilding& b, const Ring& ring, double baseY, double foot) {
  if (foot < stilts::FROM || foot > stilts::TO || ring.empty()) return {}; std::vector<stilts::Under> under; std::vector<through::Way> ways; nearOf(env, b, ring, baseY, under, ways); return stilts::plan(ring, foot, under, ways);
}

inline ArchesFn archesFor(BuildingsEnv& env, const PackedBuilding& b, const Ring& ring, double height) {
  const std::vector<PassageEdge> pe = passagesAt(env, b, ring); if (pe.empty()) return ArchesFn();
  const PassageArches byWall = passageArches(ring, height, pe);
  if (byWall.empty()) return ArchesFn();
  auto m = std::make_shared<PassageArches>(byWall);
  return [m](int i) -> std::vector<Arch> { for (auto& kv : *m) if (kv.first == i) return kv.second; return {}; };
}

// One pass of the loop body of city.ts:6821-6969, up to the buildBuilding call. nullopt = the `continue`s (covered by a landmark, a parishouse).
inline std::optional<BuildingCall> planBuildingCall(BuildingsEnv& env, const std::string& k, const PackedBuilding& b0) {
  using namespace city_buildings_detail;
  CityData& city = *env.city;
  const profile::Buildings& looks = city.profile->buildings;
  const places::HillHouses& slope = city.profile->places<places::HillHouses>();
  const profile::Traits& has = city.profile->traits; const bool graded = city.profile->buildings.graded;
  // a `building:part` of a bridge a landmark draws itself (BUGS.md #211)
  if (env.coversBuilding && env.coversBuilding(b0)) return std::nullopt;
  // a suburban house is drawn by its own layer (render/paris-houses.ts), where the game has added it
  if (env.housesLayer && b0.archetype && *b0.archetype == "parishouse") return std::nullopt;
  BuildingCall c;
  c.b0 = &b0;
  // curves as chords a bay or more long
  c.ring = simplifyRing(ringOfXZ(b0.ring));
  // (a thin footprint with a guessed height is a shed, not a tower: render/sliver.ts)
  c.b = sliverTamed(b0, c.ring);
  const bool tamed = c.b.height != b0.height || c.b.levels != b0.levels || c.b.roof != b0.roof || c.b.roofHeight != b0.roofHeight;
  const PackedBuilding& b = tamed ? c.b : b0;  // (the TS returns `b` itself when sliverTamed has nothing to say: identity matters to snappedMinHeight)
  const Ring& ring = c.ring;
  auto heightAt = [&](double x, double z) { return env.heightAt(x, z); };
  // EXPLICIT Z (map format v3): a baked city says where each building's walls start (`baseY`); a v2 city has none
  double foot;
  if (!b.baseY) foot = buildingFooting(ring, heightAt).foot;
  else foot = *b.baseY;  // (`pad` is only read by ZCHECK: TODO city.ts:6879 zcheck)
  c.foot = foot;
  // (`?labels=1`: a building with a street-photo label is drawn as the label says — src/city/appearance.ts)
  // (…and a fuel canopy, a station shop or a car wash, which the map names outright, from its recipe — city/specials.ts)
  static const Special ROOF{"roof", "canopy", "roof"};
  const Special* special = specialFor(b.id); if (!special && roof_posts::isRoof(b)) special = &ROOF;   // (port) roof_posts.hpp
  c.special = special; c.posted = special == &ROOF;
  std::optional<AppearanceLook> baseLook;  // special ? specialLook(special, LOOKS_ON ? lookFor(...) : null) : LOOKS_ON ? lookFor(...) : null
  if (special) baseLook = specialLook(*special, std::nullopt);
  const std::optional<AppearanceLook> look = handLook(b.id, baseLook);
  c.look = look;
  // (a region with a post-war palette of its own draws its baked modern boxes as that: Paris, facade.ts PostwarDress)
  const std::string lookStyle = look && look->style ? *look->style : b.style;
  if (has.hillHouses && !look && !special && !b.partOf && b.minHeight.value_or(0) < .5 && marin::here(slope, ring[0].x, ring[0].z)) {   // (port) marin_houses.hpp
    double lo = 1e18, hi = -1e18; for (const P2& p : ring) { const double h = heightAt(p.x, p.z); lo = std::min(lo, h); hi = std::max(hi, h); } c.marin = marin::pick(slope, ring[0].x, ring[0].z, lookStyle, ringArea(b.ring), b.height.value_or(8), hi - lo, b.id); }
  const std::string styleId = c.marin.kind ? c.marin.style : lookStyle == "bauhaus" && !(look && look->style) && looks.palettes.count("parismodern") ? "parismodern" : lookStyle;
  c.styleId = styleId;
  // (a label's storey count wins, and the walls are kept within what that many storeys can be)
  const bool lvT = look && look->levels && *look->levels != 0;  // `lv` truthy
  const std::optional<double> lv = look ? look->levels : std::nullopt;
  // (and the count holds: `stretch` keeps it however the height stretches the storeys)
  std::optional<double> height0 = b.height;
  if (lvT && b.height && *b.height != 0) height0 = jsMin(jsMax(*b.height, *lv * 2.9), *lv * 3.3 + 0.8);
  // (a raised deck through the footprint: the building stands under it, render/deck-cap.ts)
  std::optional<double> height = height0;
  if (height0) height = capUnderDecks(b.ring, *height0, b.minHeight.value_or(0), foot, env.nearEdges);
  if (c.marin.kind && c.marin.kind != marin::SHOPS && height) { double lo = 1e18, hi = -1e18; for (const P2& p : ring) { const double h = heightAt(p.x, p.z); lo = std::min(lo, h); hi = std::max(hi, h); } const double was = *height; height = marin::heightOf(ringArea(b.ring), was, hi - lo, b.id); c.marinLow = *height < was - .5; }
  c.height = height;
  // (a pump canopy's edge is a fascia a metre deep, whatever thin slab the map gives it)
  std::optional<double> minHeight;
  if (c.posted) minHeight = b.minHeight;
  else if (special && special->part == "canopy" && b.minHeight && *b.minHeight != 0 && b.height && *b.height != 0) minHeight = jsMin(*b.minHeight, *b.height - 0.9);
  else minHeight = snappedMinHeight(b, k, city.buildingsIn);
  c.minHeight = minHeight;
  /*
   * THE MANSARD IS A STOREY (owner, 2026-11-05): Paris counts the lived-in mansard in building:levels, and the height runs to the ridge.
   * The roof draws that storey, so the walls take one storey fewer and stop at the eaves.
   */
  const double mh = minHeight.value_or(0);
  const bool attic = !lvT && !(b.stretch && *b.stretch) && has.haussmann && inList(ATTIC.roofs, b.roof) && b.roofHeight >= ATTIC.minRoof &&
                     b.levels.value_or(0) >= ATTIC.minLevels && inList(ATTIC.styles, styleId) && height && *height - mh - b.roofHeight >= ATTIC.minWalls;
  c.attic = attic;
  // (#261: ground + at most MAXWALL storeys under the mansard …)
  const double atticN = attic ? jsMin(*b.levels - 1, jsMax(2, 1 + jsRound((*height - mh - b.roofHeight - ATTIC.ground) / ATTIC.storey))) : 0;
  const double atticCap = attic ? jsMax(ATTIC.maxWalls, std::ceil(1 + (*height - mh - b.roofHeight - ATTIC.ground) / ATTIC.maxStorey)) : 0;
  Osm osm;
  if (attic) {
    osm.levels = jsMin(atticN, atticCap); osm.stretch = atticN > atticCap; osm.height = *height - b.roofHeight; osm.minHeight = minHeight; osm.noShops = b.noShops; osm.tiny = tinyHouse(b); osm.attic = true;
  } else {
    osm.levels = lv ? lv : c.marinLow ? std::optional<double>() : b.levels;  // `lv ?? b.levels`
    osm.height = height; osm.minHeight = minHeight; osm.stretch = (b.stretch && *b.stretch) || lvT; osm.noShops = b.noShops; osm.tiny = tinyHouse(b);
  }
  std::vector<Palette> own;
  const std::vector<Palette>* palp = nullptr;
  if (c.marin.kind) { own = {c.marin.paint}; palp = &own; }
  else if (!b.palette.isNull()) { own = {paletteFromJson(b.palette)}; palp = &own; }
  else if (const std::vector<Palette>* ap = areaPalettes(ring[0].x, ring[0].z, styleId)) palp = ap;
  else { auto it = looks.palettes.find(styleId); if (it != looks.palettes.end()) palp = &it->second; }
  Look pl; const Look* plp = nullptr;
  if (look) { pl.palette = look->palette; pl.dress = look->dress; plp = &pl; }
  c.plan = planFacade(styleId, b.id, osm, palp, plp);
  // (port) a San Francisco house with its garage below lives on the floor above it: what the map has as one low storey (it measures from the yard behind) stands two storeys high
  const bool twoUp = FRONTS && has.woodHouses && bay_houses::SFH_LOW > 0 && !look && !special && mh < .5 && height && c.plan.ground == "garage" && !b.partOf && ringArea(b.ring) > bay_houses::SFH_LOW_AREA;
  const auto lifted = [&](double h) { return twoUp && h > 2.6 && h < bay_houses::SFH_LOW ? bay_houses::SFH_LOW + .7 * bay_houses::hash01(b.id, 0x51f7) : h; };
  // (port) San Francisco's houses on a slope: the floor at the height of the street front, not of the lowest corner; the top stays where the map has it, the storeys below the street go, a plinth stands under the rest
  if (FRONTS && has.woodHouses && bay_houses::SFH_SEAT > .5 && !look && !special && mh < .5 && height && (c.plan.ground == "garage" || c.plan.ground == "stoop" || c.plan.ground == "recessed")) {
    const FacesStreetFn so = makeStreetOf(env, ring, foot); Streets st; for (size_t i = 0; i < ring.size(); i++) st.push_back(so((int)i)); const std::vector<WallRole> roles = fronts(ring, st); double lo = 1e9, hi = -1e9;
    for (size_t i = 0; i < roles.size(); i++) if (roles[i].foot && st[i] && !st[i]->alley) { const P2 &p = ring[i], &q = ring[(i + 1) % ring.size()]; const double l = std::max(.1, std::hypot(q.x - p.x, q.z - p.z)), ox = (q.z - p.z) / l * .5, oz = -(q.x - p.x) / l * .5; for (double f : {.08, .3, .5, .7, .92}) { const double g = env.heightAt(p.x + (q.x - p.x) * f + ox, p.z + (q.z - p.z) * f + oz) - (foot + .16); lo = std::min(lo, g); hi = std::max(hi, g); } }
    const double lift = hi > lo - 1 ? std::max(lo, hi - bay_houses::SFH_SEAT_TOL) : 0;
    if (lift > .15 && lift < 14) { c.seated = true; foot += lift; c.foot = foot; const double low = std::max((double)bay_houses::SFH_SEAT_MIN, *height - lift), left = lifted(low); if (left > low) osm.levels = 2; else if (osm.levels) osm.levels = std::min(*osm.levels, std::max(1.0, std::floor(left / 2.75))); height = left; c.height = left; osm.height = left; c.plan = planFacade(styleId, b.id, osm, palp, plp); }
    else if (const double up = lifted(*height); up > *height) { height = up; c.height = up; osm.height = up; osm.levels = 2; c.plan = planFacade(styleId, b.id, osm, palp, plp); }
  }
  // (port) a house with real shops whose pavement lies well over its lowest corner: its floor goes up to the shops' doors, the top stays; the rest of a slope is shop_steps.hpp's
  std::shared_ptr<const shop_wish::Front> shopsHere; const bool asksShops = env.poiTile && !look && !special && !b.noShops && !tinyHouse(b, true) && b.minHeight.value_or(0) < 1.5 && ring.size() > 2;
  if (asksShops) shopsHere = env.poi->front(b, ring, *env.poiTile);
  if (SHOP_SEAT > .5 && shopsHere && !c.seated && !b.partOf && !attic && mh < .5 && height) {
    double lo = 1e9, hi = -1e9; for (const auto& s : shopsHere->shops) if (!s.shut) { const double g = env.city->groundAtWall(s.x + s.nx * BURY_OUT, s.z + s.nz * BURY_OUT) - (foot + .16); lo = std::min(lo, g); hi = std::max(hi, g); }
    const double lift = hi > SHOP_SEAT_FROM ? std::max(lo, std::min(hi - SHOP_SEAT_FROM, lo + shop_steps::STEP_DOWN)) : 0;
    if (lift > .15 && lift <= SHOP_SEAT_MOST && *height - lift >= SHOP_SEAT_LEAST) {
      c.seated = true; foot += lift; c.foot = foot; height = *height - lift; c.height = height; osm.height = height; if (osm.levels) osm.levels = std::min(*osm.levels, std::max(1.0, std::floor(*height / 2.75)));
      c.plan = planFacade(styleId, b.id, osm, palp, plp); if (SHOP_SEATED) SHOP_SEATED(b, lift);
    }
  }
  // what it is for, by the map's tags or by its style: the rooms upstairs (room_slots.hpp)
  if (env.uses) {
    uint8_t u = env.uses->at(b.id); if (!u && b.partOf) u = env.uses->at(*b.partOf); u = room_slots::fitting(u, ringArea(b.ring));
    const std::string kind = b.archetype.value_or(""); if (!u) u = kind == "office" ? building_use::Office : kind == "hospital" ? building_use::Hospital : kind == "civic" ? building_use::None : building_use::Unknown;   // (the bake's own guess)
    c.plan.use = u ? u : building_use::guess(styleId, truthy(c.plan.glassTint), c.plan.institution.value_or(false)); c.plan.newWorld = has.woodHouses; if (tinyHouse(b)) c.plan.use = building_use::None;   // (no photographed room in a hut)
  }
  // the real shops of the building (not a hand-made front, a recipe's, a school's, or a storey in the air: those stay as they are)
  if (asksShops) { c.plan.shops = shopsHere; if (c.plan.shops && c.plan.shops->shops.empty() && tinyHouse(b)) c.plan.shops = nullptr; }
  // Paris has no outside fire escapes (owner, 2026-11-16, PARIS_BUGS #169): the brick and tenement draws are San Francisco's
  if (!city.profile->buildings.fireEscapes) c.plan.noFireEscape = true;
  // Paris colour grade (render/paris-grade.ts): tan walls toward cream, slate roofs lighter, whatever the colour's source
  const V3 mansardRoof = graded ? gradeRoof(V3{b.roofColour[0], b.roofColour[1], b.roofColour[2]}) : V3{b.roofColour[0], b.roofColour[1], b.roofColour[2]};
  if (graded) { c.plan.palette = gradePalette(c.plan.palette); if (FRONTS && styleId != "brick") c.plan.palette.trim = stoneTrim(c.plan.palette.wall); }
  // TODO city.ts:6916 `byStyleSpans` (this.pickable): the triangle spans per building for picking
  c.streetOf = makeStreetOf(env, ring, foot);
  // (city.ts:6954 DRAWN_WALLS / recordWalls(drawn): buildingsStep, when env.drawn is set)
  c.baseY = 0.16 + foot;
  if (look && look->roof) {
    // (a label's roof: a gable, a hip or a mansard is most of a small building's outline against the sky)
    // (a pitched roof the map calls flat has no height of its own: `||`, not `??`)
    RoofIn r; r.shape = *look->roof;
    r.height = (*look->roof != "flat" && b.roofHeight != 0) ? b.roofHeight : jsMin(4, 1.2 + c.plan.height * 0.18);
    r.direction = b.roofDirection; r.colour = mansardRoof;
    c.roofSpec = r;
  } else {
    RoofIn r;
    if (!b.roof.empty()) r.shape = b.roof;
    r.height = b.roofHeight; r.direction = b.roofDirection; r.colour = mansardRoof; r.walled = has.haussmann;
    if (FRONTS && has.woodHouses && (b.roof.empty() || b.roof == "flat")) { double up = 0; const std::string s = bay_houses::roofOf(c.plan.style, c.ring, c.plan.height, b.id, up); if (!s.empty()) { r.shape = s; r.height = up; r.direction.reset(); } }   // (port)
    if (c.marin.kind) { r.shape = c.marin.roof; r.direction.reset(); r.colour = rgb(c.marin.paint.roof); r.height = c.marin.roof == "flat" ? 0 : std::min(3.4, marin::breadth(c.ring) / 2 * c.marin.rise); if (c.plan.dress && c.plan.dress->gable) c.plan.dress->gable = false; if (c.plan.top == "gable") c.plan.top = "cornice"; }
    c.roofSpec = r;
  }
  if (c.posted && c.roofSpec) roof_posts::shape(c.roofSpec->shape, c.roofSpec->height);   // (the map guesses a storey under the roof even for a shelter)
  // (a label's dormers, or none where it saw none)
  c.roofscape = looks.roofscape;
  c.skyline = FRONTS && has.woodHouses && !look && !special && !b.partOf && mh < .5 && (!c.marin.kind || c.marin.kind == marin::SHOPS) && (b.roof.empty() || b.roof == "flat");   // (port) flat_rooftops.hpp
  if (c.skyline && c.plan.style == "victorian" && flat_rooftops::SFR_ON > .5 && bay_houses::hash01(b.id, 0x7a07) < flat_rooftops::SFR_OTHER) { if (c.plan.top == "gable") c.plan.top = "cornice"; if (c.plan.dress && c.plan.dress->gable) c.plan.dress->gable = false; }   // (not every Victorian the same gable)
  if (look && look->dormers) c.roofscape.dormers = *look->dormers;
  if (!env.off.count("courts")) for (const Flat& h : b.holes) c.holes.push_back(ringOfXZ(h));
  if (special && special->part == "canopy") c.arches = [](int) { return std::vector<Arch>(); };
  else c.arches = archesFor(env, b, ring, c.plan.height);
  return c;
}

// The loop itself: `for (const b0 of this.buildingsIn.get(k) ?? [])` (city.ts:6821). One MeshBuilder per style (`byStyle`), as the TS.
// `observe` sees each call's arguments just before buildBuilding runs (tests).
// `onError` (native port only; the TS has no try/catch): a building whose builder throws is reported and skipped instead of ending the tile.
inline void buildingsStep(BuildingsEnv& env, const std::string& k, std::map<std::string, MeshBuilder>& byStyle,
                          const std::function<void(const BuildingCall&)>& observe = {},
                          const std::function<void(const BuildingCall&, const std::exception&)>& onError = {}) {
  CityData& city = *env.city;
  env.beginTile(k);
  // (port) the lanes round the tile, for what stands or opens at the foot of a wall
  std::optional<goods::Streets> lanes; if (lane_before::DOOR_CLEAR > 0) lanes.emplace(env.nearEdges); const std::function<double(double, double, double, double)> laneAt = [&lanes](double x, double z, double nx, double nz) { return lanes->lane(x, z, nx, nz, lane_before::RIDDEN); };
  struct LaneOff { ~LaneOff() { lane_before::AT = nullptr; } } laneOff; lane_before::AT = lanes ? &laneAt : nullptr;
  auto it = city.buildingsIn.find(k);
  if (it == city.buildingsIn.end()) return;
  if (door_side::SIDE) fence::readyFronts(env.nearEdges, *door_side::SIDE);
  std::optional<std::vector<std::vector<CityPoint>>> blockRings;  // (ivy's, above)
  std::vector<double> blockTops;   // ... and how high each reaches (the murals')
  for (const PackedBuilding& b0 : it->second) {
    if (b0.ring.size() < 6) continue;  // (not a polygon)
    std::optional<BuildingCall> c = planBuildingCall(env, k, b0);
    if (!c) continue;
    if (observe) observe(*c);
    MeshBuilder& out = byStyle[c->styleId];
    const PackedBuilding& b = c->b;
    if (env.off.count("bury")) setWallGround(nullptr); else setWallGround([&city](double x, double z) { return city.groundAtWall(x, z); });
    // (each wall as drawn, for the shop signs: city.ts:6956)
    if (env.drawn) { std::vector<DrawnWall>& dw = (*env.drawn)[b.id]; dw.clear(); recordWalls(&dw); }
    PLINTH = door_side::PLINTH_UNDER = c->seated; flat_rooftops::ON = c->skyline; struct PlinthOff { ~PlinthOff() { PLINTH = door_side::PLINTH_UNDER = flat_rooftops::ON = false; } } plinthOff;
    try {
      // (port) a house over a covered walk (paris_gallery_rows.hpp): the storeys under the arches' foot stand back, those above on the whole footprint
      std::optional<walks::Cut> walk; if (env.galleries && !c->special && b.minHeight.value_or(0) < 1) walk = walks::cutOf(c->ring, c->baseY, [&](double x, double z) { return env.heightAt(x, z); });
      if (env.galleries && !c->special && b.minHeight.value_or(0) >= 1) walks::seatStrip(c->plan, c->ring, c->baseY, [&](double x, double z) { return env.heightAt(x, z); });
      if (env.galleries && !walk && walks::standsBehind(c->ring)) c->plan.hasBalconyAt = [](int) { return false; };   // (its wall is the back of the walk)
      if (walk) {
        walks::Halves h = walks::halve(c->plan, walk->raise); h.low.shops = walks::shopsIn(c->plan.shops, *walk);
        buildBuilding(out, walk->inner, h.low, city.atlas, b.id, c->baseY, std::nullopt, nullptr, walks::streetsIn(c->streetOf, c->ring, walk->inner), {}, archesFor(env, b, walk->inner, walk->raise));
        buildBuilding(out, c->ring, h.high, city.atlas, b.id, c->baseY, c->roofSpec, &c->roofscape, FacesStreetFn(), c->holes, ArchesFn());
      } else {
        // (port) no columns the map does not know of (PostwarDress.inset is a coin toss); and what goes through a house is solid (passage_solid.hpp)
        std::shared_ptr<through::Plan> thru;
        if (env.galleries) { if (c->plan.dress && c->plan.dress->postwar) c->plan.dress->postwar->inset = false;
          if (!(c->special && c->special->part == "canopy")) if (const auto pe = passagesAt(env, b, c->ring); !pe.empty()) { const FacesStreetFn& so = c->streetOf; const std::string& st = c->plan.style; thru = through::plan(c->ring, c->holes, pe, c->plan.height, [&so](int i) { return so && so(i).has_value(); }, st == "bauhaus" || st == "skyscraper" || st == "postwar" || (c->plan.dress && c->plan.dress->postwar)); } }
        ROOF_SAID = c->marin.kind && c->marin.paint.roof != "#7a4a34" && c->marin.paint.roof != "#74462f" ? (int)ROOF_KIND_SLATE : 0;   // (grey and brown shingles, or clay tiles)
        if (thru) for (const walk_fronts::Front& f : walk_fronts::frontsOf(*thru)) {   // (port) the shops behind a covered walk
          buildBuilding(out, f.ring, walk_fronts::planOf(c->plan, *thru, f), city.atlas, b.id, c->baseY, std::nullopt, nullptr, walk_fronts::streetOf(c->streetOf, f), {}, archesFor(env, b, f.ring, f.raise));
        }
        COURT_ARCHES = (bool)thru; const size_t v0 = out.vertexCount(); const size_t side0 = door_side::SIDE ? door_side::SIDE->marks.size() : 0;
        buildBuilding(out, c->ring, c->plan, city.atlas, b.id, c->baseY, c->roofSpec, c->posted ? nullptr : &c->roofscape /* (no chimneys on a shelter) */, env.galleries ? walks::behindStrip(c->streetOf, c->ring) : c->streetOf, c->holes, thru ? through::arches(thru) : c->arches);
        COURT_ARCHES = false; ROOF_SAID = 0;
        if (env.galleries && !c->special && out.vertexCount() > v0 && !c->plan.storeys.empty() && c->plan.storeys[0].y0 >= stilts::FROM) { const double y0 = c->plan.storeys[0].y0, sd = out.uvs2.empty() ? 0 : out.uvs2.back() - std::floor(out.uvs2.back()); const bool u2 = !out.uvs2.empty();
          if (const auto st = stiltsOf(env, b, c->ring, c->baseY, y0); !st.piers.empty()) { stilts::build(out, st, c->baseY + y0, rgb(c->plan.palette.wall), [&](double x, double z) { return env.heightAt(x, z); }); while (u2 && out.uvs2.size() < out.vertexCount() * 2) { out.uvs2.push_back(c->baseY); out.uvs2.push_back(sd); } } }
        if (c->marin.kind && out.vertexCount() > v0) { const bool u2 = !out.uvs2.empty(); const double sd = u2 ? out.uvs2.back() - std::floor(out.uvs2.back()) : 0;   // the eaves and the deck
          if (c->marin.kind != marin::SHOPS) marin::eaves(out, c->ring, c->marin, c->baseY + c->plan.height), marin::rakes(out, c->ring, c->marin, c->baseY + c->plan.height); std::vector<stilts::Under> under; std::vector<through::Way> ways; nearOf(env, b, c->ring, c->baseY, under, ways); const FacesStreetFn& so = c->streetOf;
          marin::deck(out, c->ring, c->plan, c->marin, c->baseY, b.id, [&so](int i) { return so && so(i).has_value(); }, under, ways, [&](double x, double z) { return env.heightAt(x, z); });
          marin::shopfront(out, c->ring, c->plan, c->marin, c->baseY, b.id, [&so](int i) { return so && so(i).has_value(); }); marin::carport(out, c->ring, c->marin, b.id, [&so](int i) { return so && so(i).has_value(); }, under, ways, [&](double x, double z) { return env.heightAt(x, z); });
          marin::planting(out, c->ring, c->marin, b.id, [&so](int i) { return so && so(i).has_value(); }, under, ways, [&](double x, double z) { return env.heightAt(x, z); }, side0); while (u2 && out.uvs2.size() < out.vertexCount() * 2) { out.uvs2.push_back(c->baseY); out.uvs2.push_back(sd); } }
        if (thru && out.vertexCount() > v0) { const double sd = out.uvs2.back() - std::floor(out.uvs2.back()); through::build(out, *thru, c->baseY, rgb(c->plan.palette.wall), rgb(c->plan.palette.wall), [&](double x, double z) { return env.heightAt(x, z); }); while (out.uvs2.size() < out.vertexCount() * 2) { out.uvs2.push_back(c->baseY); out.uvs2.push_back(sd); } }
      }
    } catch (const std::exception& e) { recordWalls(nullptr); setWallGround(nullptr); ROOF_SAID = 0; if (!onError) throw; onError(*c, e); continue; }
    recordWalls(nullptr);
    setWallGround(nullptr);
    // a pump canopy's columns: a pair or a row down its long axis, from the ground to its underside (city.ts:6972)
    if (c->posted) {   // (port) posts along its edge, each from the ground under it
      std::vector<roof_posts::At> edge; for (const P2& q : c->ring) edge.push_back({q.x, q.z});
      const int tx = std::atoi(k.c_str()), tz = std::atoi(k.c_str() + k.find(',') + 1); std::vector<std::vector<roof_posts::At>> houses;
      for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        const auto in = city.buildingsIn.find(tileKeyStr(tx + dx, tz + dz)); if (in == city.buildingsIn.end()) continue;
        for (const PackedBuilding& o : in->second) {
          if (o.id == b.id || o.minHeight.value_or(0) >= roof_posts::LOWEST) continue;
          std::vector<roof_posts::At> h; bool near = false; for (const XZ& q : unpackPoints(o.ring)) { h.push_back({q.x, q.z}); near |= std::hypot(q.x - edge[0].x, q.z - edge[0].z) < 250; }
          if (near && h.size() > 2) houses.push_back(std::move(h));
        }
      }
      const auto stand = roof_posts::posts(edge, [&](double x, double z) { if (roof_posts::onWay(env.nearEdges, x, z)) return true; for (const auto& h : houses) if (roof_posts::inside(h, x, z)) return true; return false; });
      const double under = c->baseY + *c->minHeight, half = roof_posts::HALF; int kk = 0;
      Palette cp; cp.wall = "#d9d8d3"; cp.trim = "#bdbcb7"; cp.roof = "#9a9994"; cp.accent = "#9a9994"; const std::vector<Palette> cps{cp}; Look cl; cl.dress = special_detail::obj({{"blank", true}, {"cap", "plain"}});
      for (const auto& q : stand) {
        const double foot = env.heightAt(q.x, q.z), tall = under - foot; if (tall < 1) continue;
        Osm co; co.levels = 1; co.height = tall; co.stretch = true; RoofIn rf; rf.shape = "flat"; rf.height = 0; rf.colour = V3{0.6, 0.6, 0.58};
        buildBuilding(out, Ring{{q.x - half, q.z - half}, {q.x + half, q.z - half}, {q.x + half, q.z + half}, {q.x - half, q.z + half}}, planFacade("bauhaus", jsXor(b.id, 0xc01), co, &cps, &cl), city.atlas, jsXor(b.id, kk++), foot, rf);
      }
    } else if (c->special && c->special->part == "canopy" && c->minHeight && *c->minHeight > 1.5) {
      double cx = 0, cz = 0;
      for (const P2& q : c->ring) { cx += q.x; cz += q.z; }
      cx /= (double)c->ring.size(); cz /= (double)c->ring.size();
      // the long axis: the ring's longest edge
      double ax = 1, az = 0, lng = 0;
      for (size_t i = 0; i < c->ring.size(); i++) {
        const P2& a = c->ring[i]; const P2& e = c->ring[(i + 1) % c->ring.size()];
        const double l = jsHypot({e.x - a.x, e.z - a.z});
        if (l > lng) { lng = l; ax = (e.x - a.x) / l; az = (e.z - a.z) / l; }
      }
      const double n = jsMax(2, jsMin(4, jsRound(lng / 7)));
      Osm co; co.levels = 1; co.height = *c->minHeight; co.stretch = true;
      Palette cp; cp.wall = "#d9d8d3"; cp.trim = "#bdbcb7"; cp.roof = "#9a9994"; cp.accent = "#9a9994";
      const std::vector<Palette> cps{cp};
      Look cl; cl.dress = special_detail::obj({{"blank", true}, {"cap", "plain"}});
      const FacadePlan col = planFacade("bauhaus", jsXor(b.id, 0xc01), co, &cps, &cl);
      for (int kk = 0; kk < n; kk++) {
        const double t = ((double)kk / (n - 1) - 0.5) * jsMax(0, lng - 3);
        const double px = cx + ax * t, pz = cz + az * t, r = 0.24;
        RoofIn rf; rf.shape = "flat"; rf.height = 0; rf.colour = V3{0.6, 0.6, 0.58};
        buildBuilding(out, Ring{{px - r, pz - r}, {px + r, pz - r}, {px + r, pz + r}, {px - r, pz + r}}, col, city.atlas, jsXor(b.id, kk), c->baseY, rf);
      }
    }
    auto needRings = [&] {  // city.ts:6426 blockRings(): the 3x3 tiles' low buildings' rings, built on the first need
      if (blockRings) return;
      blockRings.emplace();
      const size_t comma = k.find(',');
      const double ktx = std::strtod(k.substr(0, comma).c_str(), nullptr), ktz = std::strtod(k.substr(comma + 1).c_str(), nullptr);
      for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        auto bi = city.buildingsIn.find(tileKeyStr(ktx + dx, ktz + dz));
        if (bi == city.buildingsIn.end()) continue;
        for (const PackedBuilding& nb : bi->second) if ((nb.minHeight ? *nb.minHeight : 0) < 3) {
          std::vector<CityPoint> r; for (const XZ& p : unpackPoints(nb.ring)) r.push_back({p.x, p.z});
          blockTops.push_back((nb.baseY ? *nb.baseY : env.heightAt(r[0].x, r[0].z)) + (nb.height ? *nb.height : (nb.levels ? *nb.levels : 2) * 3.2 + nb.roofHeight));
          blockRings->push_back(std::move(r));
        }
      }
    };
    if (env.muralOut && !c->special && c->streetOf && (c->minHeight ? *c->minHeight : 0) < 0.5 && !c->ring.empty() && !(env.ivyOut && ivy::hasIvy(b.id, c->styleId))) {
      const FacesStreetFn& so = c->streetOf; bool hot = false;
      if (city.proj) for (const auto& h : city.profile->places<places::MuralQuarters>().quarters) { const auto q = city.proj->toLocal(h.at); hot = hot || std::hypot(q.x - c->ring[0].x, q.z - c->ring[0].z) < h.radius; }
      murals::paint(*env.muralOut, b.id, c->ring, c->baseY, c->plan.height, hot, [&so](int i) { return so(i).has_value(); }, [&env](double x, double z) { return env.heightAt(x, z); },
                    [&](double x, double z) { needRings(); double t = -1e9; for (size_t q = 0; q < blockRings->size(); q++) if (blockTops[q] > t && insideRing((*blockRings)[q], x, z)) t = blockTops[q]; return t; });
    }
    // city.ts:6995 ivy over select buildings' walls (render/building-ivy.ts), in the cartoon foliage surface, at absolute heights
    if (env.ivyOut && !env.off.count("ivy") && !c->special && (c->minHeight ? *c->minHeight : 0) < 0.5 && ivy::hasIvy(b.id, c->styleId)) {
      needRings();
      const FacesStreetFn& so = c->streetOf;
      ivy::buildingIvy(*env.ivyOut, b.id, c->styleId, c->ring, c->baseY, c->plan.height, b.noShops, [&so](int i) { return so(i).has_value(); },
                       [&env](double x, double z) { return env.heightAt(x, z); },
                       [&blockRings](double x, double z) { for (const auto& r : *blockRings) if (insideRing(r, x, z)) return false; return true; });
    }
    // TODO city.ts:7005 look.sign: a label's sign mesh over the ground floor of its street walls (flatSignMesh, `fronts`)
  }
  if (door_side::SIDE) fence::settleFronts(city, k, env.nearEdges, [&env](double x, double z) { return env.heightAt(x, z); }, *door_side::SIDE);   // (port) front_fences.hpp
  if (env.galleries && !env.off.count("apart")) apart::houses(byStyle);   // (port) no two faces in one place (apart.hpp)
}

}  // namespace geo
