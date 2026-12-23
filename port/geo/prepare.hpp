// geo::tilePreparer — src/render/prepare.ts (a tile as the game draws it, from the tile as baked: the landmarks' buildings out, the restyles
// applied) with its dependencies: render/landmarks.ts (manifest, entryKind, packedIds, restyles, replacedIds, isReplaced, claims) and
// city/park-area.ts (parkMask, parkEdge, parkTile, gardenWalks, squareWalks). Line-by-line; `// file.ts:line` tags are against the TS.
// ParkMap (the rider's "am I in the park" registry) is not geometry and is not ported.
#pragma once
#include "tune.hpp"
#include "datafs.hpp"
#include <cstring>
#include <algorithm>
#include <memory>
#include <unordered_map>
#include <functional>
#include <map>
#include <regex>
#include <set>
#include <string>
#include <vector>
#include "city_buildings.hpp"
#include "city_helpers.hpp"
#include "facade.hpp"
#include "terrain_tweaks.hpp"
#include "tile.hpp"

namespace geo {

// ---- landmarks.ts: the manifest -------------------------------------------------------------------------------------------------------
/** landmarks.ts:478 landmarkManifest + city/manifest.ts expandIncludes, from disk: `<dir>/<city>.json`, else `<dir>/<region>.json`, includes expanded in order. */
inline void expandManifestIncludes(const std::string& dir, const Json& list, std::set<std::string>& seen, std::vector<Json>& out) {
  // (manifest.ts:10: every include of THIS list is marked seen first, synchronously; each one's own includes are expanded after its read)
  std::vector<std::pair<size_t, std::string>> todo;
  std::vector<std::vector<Json>> slots(list.a.size());
  for (size_t i = 0; i < list.a.size(); i++) {
    const Json& e = list.a[i];
    const Json* inc = e.find("include");
    if (!inc || inc->type != Json::Str) { slots[i].push_back(e); continue; }
    if (seen.count(inc->s)) continue;
    seen.insert(inc->s);
    todo.push_back({i, inc->s});
  }
  for (auto& t : todo) {
    std::string text;
    if (!datafs::read(dir + "/" + t.second, text)) continue;  // (a pack entry or the loose file: ASSETS.md)
    size_t p = text.find_first_not_of(" \t\r\n\xEF\xBB\xBF");
    if (p == std::string::npos || text[p] != '[') continue;
    const Json got = Json::parse(text);
    expandManifestIncludes(dir, got, seen, slots[t.first]);
  }
  for (auto& s : slots) for (Json& e : s) out.push_back(std::move(e));
}
/** letters of their own (models/signs/*.glb), made to hang on a building that has since got a model with its own lettering: the wall they hung on is gone, they would float.
    Known by the first word of the name ("Ripley's sign", "Ripley's Believe It or Not"). */
inline void dropLooseSigns(std::vector<Json>& all) {
  const auto str = [](const Json& e, const char* k) { const Json* q = e.find(k); return q && q->type == Json::Str ? q->s : std::string(); };
  const auto word = [&](const Json& e) { const std::string n = str(e, "name"); return n.substr(0, n.find(' ')); };
  std::set<std::string> built; for (const Json& e : all) if (!str(e, "procedural").empty() && e.find("osm")) built.insert(word(e));
  all.erase(std::remove_if(all.begin(), all.end(), [&](const Json& e) { return str(e, "file").rfind("models/signs/", 0) == 0 && built.count(word(e)); }), all.end());
}
inline std::vector<Json> landmarkManifest(const std::string& landmarksDir, const std::string& city, const std::string& region) {
  for (const std::string& name : region.empty() ? std::vector<std::string>{city} : std::vector<std::string>{city, region}) {
    std::string text;
    if (!datafs::read(landmarksDir + "/" + name + ".json", text)) continue;
    size_t p = text.find_first_not_of(" \t\r\n\xEF\xBB\xBF");
    if (p == std::string::npos || text[p] != '[') continue;
    std::set<std::string> seen;
    std::vector<Json> out;
    expandManifestIncludes(landmarksDir, Json::parse(text), seen, out);
    dropLooseSigns(out);
    return out;
  }
  return {};
}

// ---- landmarks.ts: entries -------------------------------------------------------------------------------------------------------------
namespace lm {
inline bool truthy(const Json* j) {
  if (!j) return false;
  switch (j->type) { case Json::Bool: return j->b; case Json::Num: return j->n != 0 && !std::isnan(j->n); case Json::Str: return !j->s.empty(); case Json::Arr: case Json::Obj: return true; default: return false; }
}
// landmarks.ts:501 packedIds
inline std::vector<double> packedIds(const Json& e) {
  std::vector<double> out;
  const Json* osm = e.find("osm");
  if (!truthy(osm)) return out;
  auto one = [&](const std::string& ref) {
    const size_t sl = ref.find('/');
    const std::string kind = ref.substr(0, sl), n = sl == std::string::npos ? "" : ref.substr(sl + 1);
    const double v = std::strtod(n.c_str(), nullptr);
    out.push_back(kind == "relation" ? v * 2 + 1 : v);
  };
  if (osm->type == Json::Arr) { for (const Json& r : osm->a) one(r.s); } else one(osm->s);
  return out;
}
// landmarks.ts:432 entryKind
inline std::string entryKind(const Json& e) {
  if (truthy(e.find("restyle"))) return "restyle";
  if (truthy(e.find("on"))) return "standalone";
  const bool built = truthy(e.find("procedural")) || truthy(e.find("file"));
  const Json* osm = e.find("osm");
  if (built && truthy(osm) && (osm->type == Json::Arr ? !osm->a.empty() : true)) return "replace";
  if (built) return "standalone";
  return "placeholder";
}
// landmarks.ts:652 replacedIds
inline std::set<double> replacedIds(const std::vector<Json>& entries) {
  std::set<double> s;
  for (const Json& e : entries) { const std::string k = entryKind(e); if (k == "replace" || k == "placeholder") for (double id : packedIds(e)) s.insert(id); }
  return s;
}
// landmarks.ts:674 claims / isReplaced
inline bool claimsB(const std::set<double>& ids, const PackedBuilding& b) { return ids.count(b.id) || (b.partOf && ids.count(*b.partOf)); }
inline bool claimsF(const std::set<double>& ids, const PackedFringe& b) { return ids.count(b.id) > 0; }

inline bool pointInRing(double x, double z, const std::vector<P2>& ring) {  // landmarks.ts pointInRing
  bool inside = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2& a = ring[i]; const P2& b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) inside = !inside;
  }
  return inside;
}
inline double distanceToRing(double x, double z, const std::vector<P2>& ring) {  // landmarks.ts distanceToRing
  double best = INFINITY;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2& a = ring[j]; const P2& b = ring[i];
    const double dx = b.x - a.x, dz = b.z - a.z;
    const double d2 = dx * dx + dz * dz;
    const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / (d2 != 0 ? d2 : 1)));
    best = jsMin(best, jsHypot({x - a.x - dx * t, z - a.z - dz * t}));
  }
  return best;
}

struct Within { std::vector<P2> ring; double x0, x1, z0, z1; };
struct Restyles {  // landmarks.ts:537 `restyles` for a manifest: ids, name matches and rings are read once per entry (withinMemo)
  const std::vector<Json>* entries = nullptr;
  std::vector<std::vector<double>> ids;
  std::vector<std::optional<Within>> within;
  std::vector<double> margins;
  std::vector<std::vector<double>> namedIds;  // landmark ids whose name an entry's `named` matches, in landmarks order (a regex_search per landmark per tile was the bulk of the load)
  std::unordered_map<double, std::vector<uint32_t>> byId, byNamed;  // building id -> the restyle entries (ascending) naming it by id / by name match
  std::vector<uint32_t> withinEntries;
  std::optional<Projection> proj;
  void init(const std::vector<Json>& es, const Projection& p, const Json& landmarks) {
    entries = &es; proj = p;
    ids.resize(es.size()); within.resize(es.size()); margins.assign(es.size(), 20); namedIds.resize(es.size());
    for (size_t i = 0; i < es.size(); i++) {
      ids[i] = packedIds(es[i]);
      if (!truthy(es[i].find("restyle"))) continue;
      for (double id : ids[i]) { auto& v = byId[id]; if (v.empty() || v.back() != i) v.push_back((uint32_t)i); }
      if (const Json* nm = es[i].find("named"); truthy(nm)) {
        const std::regex re(nm->s, std::regex::ECMAScript | std::regex::icase);
        for (const Json& l : landmarks.a) if (std::regex_search(l["name"].s, re)) {
          namedIds[i].push_back((double)l["id"].n);
          auto& v = byNamed[(double)l["id"].n]; if (v.empty() || v.back() != i) v.push_back((uint32_t)i);
        }
      }
      const Json* w = es[i].find("within");
      if (!truthy(w)) continue;
      Within ww; ww.x0 = INFINITY; ww.x1 = -INFINITY; ww.z0 = INFINITY; ww.z1 = -INFINITY;
      for (const Json& ll : w->a) { const auto q = proj->toLocal({ll.a[0].n, ll.a[1].n}); ww.ring.push_back({q.x, q.z}); }
      for (const P2& q : ww.ring) { ww.x0 = jsMin(ww.x0, q.x); ww.x1 = jsMax(ww.x1, q.x); ww.z0 = jsMin(ww.z0, q.z); ww.z1 = jsMax(ww.z1, q.z); }
      within[i] = std::move(ww);
      margins[i] = es[i].find("margin") && es[i]["margin"].type == Json::Num ? es[i]["margin"].n : 20;
      withinEntries.push_back((uint32_t)i);
    }
  }
  // building id -> entry index, for the ids of `buildings` (the only keys a caller reads). Only the entries that can touch one of those ids are walked,
  // in manifest order: an entry that names none of them and whose `within` box misses every building does nothing to them, so the result for the tile's buildings is unchanged.
  std::map<double, size_t> run(const std::vector<PackedBuilding>& buildings) const {
    std::map<double, size_t> out;
    std::vector<const PackedBuilding*> parted;
    for (const PackedBuilding& b : buildings) if (b.partOf) parted.push_back(&b);
    std::vector<uint32_t> rel;
    for (const PackedBuilding& b : buildings) {
      auto add = [&](const std::unordered_map<double, std::vector<uint32_t>>& m, double id) { auto it = m.find(id); if (it != m.end()) rel.insert(rel.end(), it->second.begin(), it->second.end()); };
      add(byId, b.id); add(byNamed, b.id);
      if (b.partOf) add(byId, *b.partOf);
    }
    if (!withinEntries.empty() && !buildings.empty()) {
      double tx0 = INFINITY, tx1 = -INFINITY, tz0 = INFINITY, tz1 = -INFINITY;
      for (const PackedBuilding& b : buildings) for (size_t i = 0; i < b.ring.size(); i += 2) { tx0 = jsMin(tx0, b.ring[i]); tx1 = jsMax(tx1, b.ring[i]); tz0 = jsMin(tz0, b.ring[i + 1]); tz1 = jsMax(tz1, b.ring[i + 1]); }
      for (uint32_t ei : withinEntries) {
        const Within& ww = *within[ei]; const double margin = margins[ei];
        if (tx0 > ww.x1 + margin || tx1 < ww.x0 - margin || tz0 > ww.z1 + margin || tz1 < ww.z0 - margin) continue;
        rel.push_back(ei);
      }
    }
    std::sort(rel.begin(), rel.end()); rel.erase(std::unique(rel.begin(), rel.end()), rel.end());
    for (uint32_t ei : rel) {
      const Json& e = (*entries)[ei];
      for (double id : ids[ei]) if (!out.count(id)) out[id] = ei;
      if (!parted.empty()) {
        const std::set<double> mine(ids[ei].begin(), ids[ei].end());
        for (const PackedBuilding* b : parted) if (!out.count(b->id) && claimsB(mine, *b)) out[b->id] = ei | STYLE_ONLY;  // (styleOnly: massing overrides dropped)
      }
      for (double id : namedIds[ei]) if (!out.count(id)) out[id] = ei;
      if (!within[ei]) continue;
      const Within& ww = *within[ei];
      const double margin = margins[ei];
      const bool takeInside = e["take"].type == Json::Str && e["take"].s == "inside";
      for (const PackedBuilding& b : buildings) {
        const Flat& r = b.ring;
        double bx0 = INFINITY, bx1 = -INFINITY, bz0 = INFINITY, bz1 = -INFINITY;
        for (size_t i = 0; i < r.size(); i += 2) { if (r[i] < bx0) bx0 = r[i]; if (r[i] > bx1) bx1 = r[i]; if (r[i + 1] < bz0) bz0 = r[i + 1]; if (r[i + 1] > bz1) bz1 = r[i + 1]; }
        if (bx0 > ww.x1 + margin || bx1 < ww.x0 - margin || bz0 > ww.z1 + margin || bz1 < ww.z0 - margin) continue;
        double x = 0, z = 0, near = INFINITY;
        for (size_t i = 0; i < r.size(); i += 2) { x += r[i]; z += r[i + 1]; near = jsMin(near, distanceToRing(r[i], r[i + 1], ww.ring)); }
        x /= r.size() / 2.0; z /= r.size() / 2.0;
        const bool inside = pointInRing(x, z, ww.ring);
        { auto it = out.find(b.id); if (it != out.end() && it->second != ei) continue; }  // (`out.get(b.id) !== e`: a styleOnly copy is another object, so it holds too)
        if (takeInside) { if (inside) out[b.id] = ei; continue; }
        if (inside) continue;
        if (near <= margin) out[b.id] = ei;
      }
    }
    return out;
  }
  static constexpr size_t STYLE_ONLY = (size_t)1 << (sizeof(size_t) * 8 - 1);  // flag on an entry index: this entry with height/eaves/levels/dropParts removed
};
}  // namespace lm

// ---- park-area.ts ----------------------------------------------------------------------------------------------------------------------
struct ParkStyle {
  double minPieceM2 = 10000, maxRoadWidth = 6.5, maxTrailWidth = 3; bool pavements = false; std::set<std::string> keepFurniture;
};
inline ParkStyle parkStyleOf(const Json& regions, const std::string& rid) {  // region.ts:282 `park: {...base.park, ...own.park}`
  ParkStyle p;
  for (const Json* src : {regions.find("default"), rid.empty() ? nullptr : regions.find(rid)}) {
    const Json* pk = src ? src->find("park") : nullptr;
    if (!pk || pk->type != Json::Obj) continue;
    if (const Json* v = pk->find("minPieceM2"); v && v->type == Json::Num) p.minPieceM2 = v->n;
    if (const Json* v = pk->find("maxRoadWidth"); v && v->type == Json::Num) p.maxRoadWidth = v->n;
    if (const Json* v = pk->find("maxTrailWidth"); v && v->type == Json::Num) p.maxTrailWidth = v->n;
    if (const Json* v = pk->find("pavements"); v && v->type == Json::Bool) p.pavements = v->b;
    if (const Json* v = pk->find("keepFurniture"); v && v->type == Json::Arr) { p.keepFurniture.clear(); for (const Json& k : v->a) p.keepFurniture.insert(k.s); }
  }
  return p;
}

namespace park {
using Mask = std::function<bool(double, double)>;  // empty = null
inline double ringArea(const Flat& r) {
  double a = 0;
  if (r.size() < 2) return 0;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) a += r[j] * r[i + 1] - r[i] * r[j + 1];
  return std::fabs(a) / 2;
}
inline bool inRing(const Flat& r, double x, double z) {
  bool o = false;
  if (r.size() < 2) return false;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2)
    if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
  return o;
}
TUNE(int, BUILT_UP, 8);
inline Mask maskOfRings(std::vector<Flat> rings) {  // park-area.ts:155
  struct Box { double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY; };
  std::vector<Box> boxes;
  for (const Flat& r : rings) { Box b; for (size_t i = 0; i < r.size(); i += 2) { if (r[i] < b.x0) b.x0 = r[i]; if (r[i] > b.x1) b.x1 = r[i]; if (r[i + 1] < b.z0) b.z0 = r[i + 1]; if (r[i + 1] > b.z1) b.z1 = r[i + 1]; } boxes.push_back(b); }
  return [rings = std::move(rings), boxes = std::move(boxes)](double x, double z) {
    for (size_t i = 0; i < rings.size(); i++) {
      const Box& b = boxes[i];
      if (x < b.x0 || x > b.x1 || z < b.z0 || z > b.z1) continue;
      if (inRing(rings[i], x, z)) return true;
    }
    return false;
  };
}
inline Mask parkMask(const std::vector<TileArea>& areas, double minPieceM2, size_t buildings) {  // park-area.ts:81
  std::vector<Flat> rings;
  double total = 0, water = 0;
  const bool open = buildings < (size_t)BUILT_UP;
  for (const TileArea& a : areas) {
    if (open && a.kind == "water") water += ringArea(a.ring);
    const bool wild = a.kind == "park" || a.kind == "wood", bare = a.kind == "grass" || a.kind == "sand" || a.kind == "dirt";
    if (!wild && !(open && bare)) continue;
    rings.push_back(a.ring);
    total += ringArea(a.ring);
  }
  if (rings.empty() || total + water < minPieceM2) return {};
  return maskOfRings(std::move(rings));
}
inline std::string norm(const std::string& s) {  // park-area.ts:262
  std::string t;
  for (char c : s) { if (c == '.') continue; t += (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }
  std::string o; bool sp = false;
  for (char c : t) { if (c == ' ' || c == '\t' || c == '\n' || c == '\r') { sp = true; continue; } if (sp && !o.empty()) o += ' '; sp = false; o += c; }
  return o;
}
struct RoadFix { std::string match; std::optional<std::string> kind; std::optional<double> width; };
inline std::map<std::string, std::vector<RoadFix>>& FIXES() { static std::map<std::string, std::vector<RoadFix>> m; return m; }
/** park-roads.json (src/city/park-roads.json), indexed by normalised name (park-area.ts:268) */
inline void loadParkRoads(const std::string& json) {
  FIXES().clear();
  const Json all = Json::parse(json);   // (kept: the loop below would read it after it was freed)
  for (const Json& r : all["roads"].a) {
    RoadFix f; f.match = r["match"].s; f.kind = optStr(r, "kind"); f.width = optNum(r, "width");
    FIXES()[norm(f.match)].push_back(f);
  }
}
inline const RoadFix* roadFix(const PackedEdge& e) {  // park-area.ts:283
  if (!e.name || e.name->empty()) return nullptr;
  auto it = FIXES().find(norm(*e.name));
  if (it == FIXES().end()) return nullptr;
  for (const RoadFix& r : it->second) if (r.kind && *r.kind == e.kind) return &r;
  for (const RoadFix& r : it->second) if (!r.kind) return &r;
  return nullptr;
}
inline PackedEdge parkEdge(const PackedEdge& e, const ParkStyle& style) {  // park-area.ts:310
  static const std::set<std::string> THROUGH{"motorway", "motorway_link", "trunk", "trunk_link", "primary", "primary_link", "secondary", "secondary_link"};
  static const std::set<std::string> CLOSED_ROAD{"pedestrian", "living_street"};
  const RoadFix* fix = roadFix(e);
  const bool trail = e.foot && !CLOSED_ROAD.count(e.kind);
  const bool carriageway = (fix && fix->kind) || (!e.foot && e.kind != "cycleway");
  const double width = fix && fix->width && carriageway ? *fix->width : THROUGH.count(e.kind) ? e.width : trail ? jsMin(e.width, style.maxTrailWidth) : jsMin(e.width, style.maxRoadWidth);
  const double walk = style.pavements ? e.walk : 0;
  PackedEdge o = e;
  o.width = width; o.walk = walk; if (e.surface == "concrete") o.surface = "asphalt"; o.park = true;
  return o;
}
using Bounds = std::array<double, 4>;  // x0 z0 x1 z1
inline std::pair<double, double> midOf(const Flat& p) { const size_t n = p.size() / 2; const size_t i = (n >> 1) * 2; return {p[i], p[i + 1]}; }
inline std::pair<double, double> midWithin(const Flat& p, const Bounds& b) {  // park-area.ts:213
  std::vector<std::pair<double, double>> inside;
  for (size_t i = 2; i < p.size(); i += 2) {
    const double ax = p[i - 2], az = p[i - 1], bx = p[i], bz = p[i + 1];
    const double n = jsMax(1, std::ceil(jsHypot({bx - ax, bz - az}) / 2));
    for (double k = 0; k < n; k++) {
      const double x = ax + ((bx - ax) * k) / n, z = az + ((bz - az) * k) / n;
      if (x >= b[0] && x < b[2] && z >= b[1] && z < b[3]) inside.push_back({x, z});
    }
  }
  return !inside.empty() ? inside[inside.size() >> 1] : midOf(p);
}
inline TileData parkTile(TileData t, const ParkStyle& style, const Bounds& bounds) {  // park-area.ts:338
  const Mask mask = parkMask(t.areas, style.minPieceM2, t.buildings.size());
  if (!mask) return t;
  for (PackedEdge& e : t.edges) { const auto [x, z] = midWithin(e.points, bounds); if (mask(x, z)) e = parkEdge(e, style); }
  std::vector<PackedFurniture> keep;
  for (PackedFurniture& f : t.furniture) if (style.keepFurniture.count(f.kind) || !mask(f.x, f.z)) keep.push_back(std::move(f));
  t.furniture = std::move(keep);
  return t;
}
inline TileData gardenWalks(TileData t, const ParkStyle& style, const Bounds& bounds, const std::vector<Flat>& planRings) {  // park-area.ts:362
  std::vector<const Flat*> rings;
  for (const TileArea& a : t.areas) if (a.kind == "park") rings.push_back(&a.ring);
  for (const Flat& r : planRings) rings.push_back(&r);
  if (rings.empty()) return t;
  for (PackedEdge& e : t.edges) {
    if (e.park || !e.foot || (e.kind != "footway" && e.kind != "path")) continue;
    const auto [x, z] = midWithin(e.points, bounds);
    for (const Flat* r : rings) if (inRing(*r, x, z)) { e = parkEdge(e, style); break; }
  }
  return t;
}
inline TileData squareWalks(TileData t, const Bounds& bounds) {  // park-area.ts:388
  std::vector<const Flat*> rings;
  for (const TileArea& a : t.areas) if (a.kind == "paved") rings.push_back(&a.ring);
  if (rings.empty()) return t;
  for (PackedEdge& e : t.edges) {
    if (e.park || !e.foot || (e.kind != "footway" && e.kind != "path") || e.crossing || e.bridge || e.tunnel || e.passage) continue;
    const auto [x, z] = midWithin(e.points, bounds);
    for (const Flat* r : rings) if (inRing(*r, x, z)) { e.inSquare = true; break; }
  }
  return t;
}
}  // namespace park

// ---- prepare.ts ------------------------------------------------------------------------------------------------------------------------
TUNE(double, PARK_PAVILION_M2, 2500); TUNE(double, PARK_PAVILION_LEVELS, 2); TUNE(double, PARK_PAVILION_H, 8);  // prepare.ts:20
inline const std::regex& VAULT_BUILDERS() { static const std::regex r("^d3"); return r; }  // prepare.ts:15

// (hexRgb: city_helpers.hpp)
inline bool insideFlat(const Flat& r, double x, double z) {  // prepare.ts:25
  bool o = false;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2)
    if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) o = !o;
  return o;
}

struct TilePreparer {
  const std::vector<Json>* entries = nullptr;
  std::string regionId;
  double TILE = 200;
  ParkStyle parkStyle;
  std::set<double> replaced, vaulted;
  std::vector<Flat> planRings; std::vector<std::array<double, 4>> planBoxes;
  std::map<double, std::string> allKinds;
  Json landmarks;  // index.landmarks (id, name, kind)
  lm::Restyles rs;

  /** `entries` must outlive the preparer. index = the v3 index.json; regions = src/city/regions.json. */
  void init(const std::vector<Json>& es, const Json& index, const Json& regions, double tile) {
    entries = &es; TILE = tile;
    regionId = index["region"].type == Json::Str ? index["region"].s : "";
    parkStyle = parkStyleOf(regions, regionId);
    replaced = lm::replacedIds(es);
    for (const Json& e : es) {
      const Json* v = e.find("vault");
      const bool vault = v && v->type != Json::Null ? lm::truthy(v) : std::regex_search(e["procedural"].type == Json::Str ? e["procedural"].s : std::string(), VAULT_BUILDERS());
      if (vault) for (double id : lm::packedIds(e)) vaulted.insert(id);
    }
    landmarks = index["legacy"]["landmarks"];
    for (const Json& l : landmarks.a) allKinds[l["id"].n] = l["kind"].s;
    const Json& flats = index["legacy"]["garden"]["flats"];
    if (flats.type == Json::Arr) for (const Json& f : flats.a) {
      if (f["kind"].s != "gravel") continue;
      Flat r; for (const Json& v : f["ring"].a) r.push_back(v.n);
      double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
      for (size_t i = 0; i < r.size(); i += 2) { x0 = jsMin(x0, r[i]); x1 = jsMax(x1, r[i]); z0 = jsMin(z0, r[i + 1]); z1 = jsMax(z1, r[i + 1]); }
      planRings.push_back(std::move(r)); planBoxes.push_back({x0, x1, z0, z1});
    }
    rs.init(es, Projection({index["origin"]["lat"].n, index["origin"]["lon"].n}), landmarks);
  }

  // prepare.ts:50 — the returned closure
  TileData operator()(const TileData& t0) {
    const double ktx = std::strtod(t0.key.c_str(), nullptr);
    const double ktz = std::strtod(t0.key.c_str() + t0.key.find(',') + 1, nullptr);
    const park::Bounds B{ktx * TILE, ktz * TILE, (ktx + 1) * TILE, (ktz + 1) * TILE};
    const bool paris = regionId == "paris";
    TileData parked = park::parkTile(t0, parkStyle, B);
    TileData t = parked;
    if (paris) {
      std::vector<Flat> near;
      for (size_t i = 0; i < planRings.size(); i++) { const auto& b = planBoxes[i]; if (b[1] >= B[0] && b[0] <= B[2] && b[3] >= B[1] && b[2] <= B[3]) near.push_back(planRings[i]); }
      t = park::squareWalks(park::gardenWalks(std::move(parked), parkStyle, B, near), B);
    }
    // restyles (landmarks.ts:537)
    const auto restyled = rs.run(t.buildings);
    auto entryOf = [&](double id) -> const Json* { auto it = restyled.find(id); return it == restyled.end() ? nullptr : &(*entries)[it->second & ~lm::Restyles::STYLE_ONLY]; };
    auto styleOnly = [&](double id) { auto it = restyled.find(id); return it != restyled.end() && (it->second & lm::Restyles::STYLE_ONLY); };
    std::vector<const Flat*> groundRings;
    for (const PackedBuilding& b : t.buildings) if (b.minHeight.value_or(0) <= 0.5) groundRings.push_back(&b.ring);
    auto centre = [](const Flat& ring) { double x = 0, z = 0; for (size_t i = 0; i < ring.size(); i += 2) { x += ring[i]; z += ring[i + 1]; } return std::make_pair(x / (ring.size() / 2.0), z / (ring.size() / 2.0)); };
    auto overGround = [&](const PackedBuilding& b) { const auto [x, z] = centre(b.ring); for (const Flat* r : groundRings) if (insideFlat(*r, x, z)) return true; return false; };
    Flat passagePts;
    for (const PackedEdge& e : t.edges) if (e.passage) passagePts.insert(passagePts.end(), e.points.begin(), e.points.end());
    auto overPassage = [&](const PackedBuilding& b) { for (size_t k = 0; k < passagePts.size(); k += 2) if (insideFlat(b.ring, passagePts[k], passagePts[k + 1])) return true; return false; };
    std::map<double, std::string> byKind;
    for (const PackedLandmark& l : t.landmarks) byKind[l.id] = l.kind;
    std::vector<const Flat*> parks;
    for (const TileArea& a : t.areas) if (a.kind == "park" || a.kind == "grass" || a.kind == "wood" || a.kind == "paved") parks.push_back(&a.ring);
    auto inPark = [&](const PackedBuilding& b) { const auto [x, z] = centre(b.ring); for (const Flat* r : parks) if (insideFlat(*r, x, z)) return true; return false; };
    auto footprint = [](const Flat& r) { double a = 0; for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) a += r[j] * r[i + 1] - r[i] * r[j + 1]; return std::fabs(a / 2); };
    static const std::map<std::string, std::string> HISTORIC{{"paris", "marais"}, {"san-francisco", "victorian"}, {"new-york", "brownstone"}, {"chicago", "brick"}};
    std::map<std::string, std::string> QUICK{{"civic", "classical"}, {"museum", "classical"}, {"school", "brick"}, {"church", "classical"}};
    { auto h = HISTORIC.find(regionId); QUICK["historic"] = h != HISTORIC.end() ? h->second : "classical"; }
    std::vector<const Flat*> churchRings;
    for (const PackedBuilding& b : t.buildings) { auto it = byKind.find(b.id); if (it != byKind.end() && it->second == "church") churchRings.push_back(&b.ring); }
    auto inChurch = [&](const PackedBuilding& b) { const auto [x, z] = centre(b.ring); for (const Flat* r : churchRings) if (r != &b.ring && insideFlat(*r, x, z)) return true; return false; };

    TileData out = t;
    out.buildings.clear();
    for (const PackedBuilding& b : t.buildings) {
      if (lm::claimsB(replaced, b)) continue;
      const bool tall = (b.height ? *b.height : INFINITY) - b.minHeight.value_or(0) > 0.5;
      const Special* sp = specialFor(b.id);
      if (!(tall || (sp && sp->part == "canopy"))) continue;
      const Json* e = entryOf(b.id);
      if (e && !styleOnly(b.id) && lm::truthy(e->find("dropParts")) && b.minHeight.value_or(0) > 2.5 && overGround(b) && !overPassage(b)) continue;
      // (a styleOnly entry has dropParts removed: lm::Restyles flags it, and dropParts is not honoured for it)
      PackedBuilding r = b;
      if (!e && b.levelsInferred && b.minHeight.value_or(0) < 1 && inPark(b)) {
        const double f = footprint(b.ring);
        if (f < 300) { r.levels = 1; r.height = 4.5; r.roof = "hipped"; r.roofHeight = 2; out.buildings.push_back(std::move(r)); continue; }
        if (f < PARK_PAVILION_M2) { r.levels = PARK_PAVILION_LEVELS; r.height = PARK_PAVILION_H; r.roof = "hipped"; r.roofHeight = 3; out.buildings.push_back(std::move(r)); continue; }
      }
      if (!e) {
        std::string kind;
        bool have = false;
        if (auto it = byKind.find(b.id); it != byKind.end()) { kind = it->second; have = true; }
        if (!have && b.partOf) if (auto it = allKinds.find(*b.partOf); it != allKinds.end()) { kind = it->second; have = true; }
        if (!have) kind = !churchRings.empty() && inChurch(b) ? "church" : "";
        auto q = QUICK.find(kind);
        if (q == QUICK.end()) { out.buildings.push_back(std::move(r)); continue; }
        if (kind == "church") {
          const double h = b.height ? *b.height : 15;
          r.style = q->second; r.levels = jsMax(1, jsRound((h - b.minHeight.value_or(0)) / 10)); r.stretch = true;
          out.buildings.push_back(std::move(r)); continue;
        }
        if (b.minHeight.value_or(0) < 1) { r.style = q->second; if (kind == "school") r.noShops = true; }
        out.buildings.push_back(std::move(r)); continue;
      }
      // a restyle entry
      const std::string aloft = e->find("restyleAloft") && (*e)["restyleAloft"].type == Json::Str ? (*e)["restyleAloft"].s : "";
      const std::string st = b.minHeight.value_or(0) > 2.5 && !aloft.empty() ? aloft : (*e)["restyle"].s;
      const Palette& pal = style(st).palettes[0];
      const bool so = styleOnly(b.id);  // landmarks.ts:526 styleOnly: height, eaves, levels (and dropParts) are the whole building's, not a part's
      const auto eNum = [&](const char* k) -> std::optional<double> { if (so && (!std::strcmp(k, "height") || !std::strcmp(k, "eaves") || !std::strcmp(k, "levels"))) return std::nullopt; return optNum(*e, k); };
      const auto eStr = [&](const char* k) { return optStr(*e, k); };
      const std::optional<std::string> eRoof = eStr("roof");
      if (eRoof && *eRoof == "flat") { r.roof = "flat"; r.roofHeight = 0; }
      else if (eNum("roofHeight")) { r.roof = eRoof ? *eRoof : "hipped"; r.roofHeight = *eNum("roofHeight"); }
      const double minH = b.minHeight.value_or(0);
      bool keyed = true;  // `'levels' in height`: set by all three branches (a branch 1/2 `levels: e.levels` may be undefined)
      if (eNum("height") && minH < 1) { r.height = *eNum("height"); r.levels = eNum("levels"); }
      else if (eNum("eaves") && b.height && *b.height > *eNum("eaves") && minH < *eNum("eaves")) { r.height = *eNum("eaves"); r.levels = eNum("levels"); }
      else if (eNum("levels") && b.levelsInferred && minH < 1) { r.levels = eNum("levels"); r.height = *eNum("levels") * 3.4; }
      else keyed = false;
      const double per = keyed && r.levels && *r.levels != 0 ? (*r.height - minH) / *r.levels : 0;
      if (per >= 2.6 && per <= 5.5) r.stretch = true;
      const std::optional<std::string> wall = eStr("wall"), trim = eStr("trim"), accent = eStr("accent"), groundWall = eStr("groundWall"), roofColour = eStr("roofColour");
      auto ne = [](const std::optional<std::string>& s) { return s && !s->empty(); };
      r.style = st;
      if (ne(wall) || ne(trim) || ne(accent) || ne(groundWall)) {
        Json p = Json::object();
        p.set("wall", Json(ne(wall) ? *wall : pal.wall)); p.set("trim", Json(ne(trim) ? *trim : pal.trim));
        p.set("roof", Json(roofColour ? *roofColour : pal.roof)); p.set("accent", Json(ne(accent) ? *accent : pal.accent));
        if (ne(groundWall)) p.set("ground", Json(*groundWall));
        r.palette = std::move(p);
      }
      if (lm::truthy(e->find("noShops"))) r.noShops = true;
      r.roofColour = hexRgb(roofColour ? *roofColour : pal.roof);
      if (eNum("base") && minH < *eNum("base")) {
        const double own = eNum("height") ? *eNum("height") : (r.height ? *r.height : 10) - minH;
        r.minHeight = *eNum("base"); r.height = *eNum("base") + own;
      }
      out.buildings.push_back(std::move(r));
    }
    out.claimedBuildings.clear();
    for (const PackedBuilding& b : t.buildings) if (lm::claimsB(replaced, b)) { PackedBuilding c = b; if (lm::claimsB(vaulted, b)) c.vault = true; out.claimedBuildings.push_back(std::move(c)); }
    out.fringe.clear();
    for (const PackedFringe& f : t.fringe) if (!lm::claimsF(replaced, f)) out.fringe.push_back(f);
    return out;
  }
};

}  // namespace geo
