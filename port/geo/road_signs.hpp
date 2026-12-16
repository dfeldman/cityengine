// road_signs.hpp — src/render/road-signs.ts (RoadSigns.build): the regulatory and warning plates on their posts, placed by what the street is (stop / give-way at
// the junctions the traffic sim stops at, one-way entry / along / no-entry, a hill warning, a dead end, and a weighted midblock pool), faces chosen from the region's
// signkit catalogue. Line-by-line port, `// road-signs.ts:<line>` tags, TS names kept. The catalogue (faces, uses, sizes, the atlas uv rects) is data baked from
// signkit by port/tools/road-signs-atlas.mjs (port/assets/roadsigns/<id>.json + .png): the canvas painting is not ported, the atlas is loaded.
// The TS layer's Babylon tail (new Mesh, the atlas ShaderMaterial, renderingGroupId 3) is the caller's: build() returns the MeshBuilder, the counts and the posts.
// The junction control is geo::sim::Signals (sim/signals.ts) over `graph`, handed in as `control(nodeId)` (null = lights not decided yet).
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>
#include "carriageways.hpp"
#include "city_data.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "mesh_builder.hpp"
#include "package.hpp"
#include "ride/graph.hpp"
#include "sim/signals.hpp"
#include "tile.hpp"

namespace geo {
namespace roadsigns {

// ---- tunables ---- (road-signs.ts:46)
/** a block shorter than this gets no midblock sign; longer than MID_LONG may get MID_MAX */
constexpr double MID_MIN = 35;
constexpr double MID_LONG = 140;
constexpr int MID_MAX = 2;
/** the chance each midblock slot is filled */
constexpr double MID_CHANCE = 0.7;
/** grade (rise over run, end to end) from which a block gets its hill warning */
constexpr double HILL_GRADE = 0.1;
/** how far past the junction's box a junction sign stands, metres */
constexpr double JUNCTION_BACK = 1.6;
/** how far in from the kerb line a post stands, metres */
constexpr double KERB_IN = 0.45;
/** no two posts closer than this */
constexpr double POST_GAP = 6;
/** no sign of ours within this of a mapped stop sign's junction */
constexpr double MAPPED_STOP_REACH = 14;
/** the narrowest carriageway that counts as a street for signs */
constexpr double MIN_WIDTH = 2.8;
/** the post's foot over the ground */
constexpr double FOOT = 0.15;

// ---- the catalogue (signkit spec.ts SignCatalogue / SignFace, as baked) ----
struct UV { double u0 = 0, v0 = 0, u1 = 0, v1 = 0; };
struct Face {
  std::string id;
  double w = 0, h = 0;
  std::vector<std::string> use;
  double weight = 1;
  bool parking = false;
  bool hasPlaque = false; std::string plaqueId; double plaqueChance = 0;
  std::string mount = "facing";  // 'facing' | 'parallel'
  std::string mirror;            // '' = none
  UV front, back;                // the atlas cells (front: the painted face; back: the plain plate)
  bool usedFor(const std::string& u) const { return std::find(use.begin(), use.end(), u) != use.end(); }
};
struct Catalogue {
  std::string id;
  double poleRadius = 0, bottom = 0, gap = 0;
  UV pole;
  std::vector<Face> faces;
  const Face* find(const std::string& fid) const { for (const Face& f : faces) if (f.id == fid) return &f; return nullptr; }
};

inline UV uvOf(const Json& a) { return {a[0].n, a[1].n, a[2].n, a[3].n}; }
/** port/assets/roadsigns/<id>.json (port/tools/road-signs-atlas.mjs) */
inline Catalogue loadCatalogue(const Json& j) {
  Catalogue c;
  c.id = j["id"].s; c.poleRadius = j["pole"]["radius"].n; c.bottom = j["bottom"].n; c.gap = j["gap"].n;
  c.pole = {j["poleUV"][0].n, j["poleUV"][1].n, j["poleUV"][0].n, j["poleUV"][1].n};
  for (const Json& f : j["faces"].a) {
    Face q;
    q.id = f["id"].s; q.w = f["w"].n; q.h = f["h"].n; q.weight = f["weight"].num(1); q.parking = f["parking"].b;
    for (const Json& u : f["use"].a) q.use.push_back(u.s);
    if (f["plaque"].type == Json::Obj) { q.hasPlaque = true; q.plaqueId = f["plaque"]["id"].s; q.plaqueChance = f["plaque"]["chance"].n; }
    if (f["mount"].type == Json::Str) q.mount = f["mount"].s;
    if (f["mirror"].type == Json::Str) q.mirror = f["mirror"].s;
    q.front = uvOf(f["front"]); q.back = uvOf(f["back"]);
    c.faces.push_back(std::move(q));
  }
  return c;
}

/** the region's `roadSigns` (region.ts:289 own ?? base): the catalogue id and whether the city has kerb parking; false = the region has none */
struct RegionSigns { bool on = false; std::string catalogue; bool parking = false; };
inline RegionSigns regionSigns(const Json& regions, const std::string& rid) {
  RegionSigns r;
  const Json* v = regions.find("default");
  const Json* own = rid.empty() ? nullptr : regions.find(rid);
  const Json* rs = v ? v->find("roadSigns") : nullptr;
  if (own && own->find("roadSigns")) rs = own->find("roadSigns");
  if (rs && rs->type == Json::Obj) { r.on = true; r.catalogue = (*rs)["catalogue"].s; r.parking = (*rs)["parking"].b; }
  return r;
}

/** spec.ts facesFor: the faces for a situation; for `midblock`, `parking` ones only where `parking` is true */
inline std::vector<const Face*> facesFor(const Catalogue& cat, const std::string& use, bool parking = true) {
  std::vector<const Face*> out;
  for (const Face& f : cat.faces) if (f.usedFor(use) && (parking || !f.parking)) out.push_back(&f);
  return out;
}
/** spec.ts pickWeighted: a weighted pick from `list` by a number in [0, 1) */
inline const Face* pickWeighted(const std::vector<const Face*>& list, double r) {
  if (list.empty()) return nullptr;
  double total = 0;
  for (const Face* f : list) total += f->weight;
  double x = r * total;
  for (const Face* f : list) { x -= f->weight; if (x < 0) return f; }
  return list.back();
}

// road-signs.ts:~190 quadUV
inline std::array<V2, 4> quadUV(const UV& c) { return {V2{c.u0, c.v1}, V2{c.u1, c.v1}, V2{c.u1, c.v0}, V2{c.u0, c.v0}}; }

// road-signs.ts:~195 hash
inline double hash(double a, double b) {
  int32_t h = imul((double)(toInt32(a) ^ imul(b, 0x27d4eb2d)), 0x9e3779b1);
  h ^= (int32_t)((uint32_t)h >> 15);
  h = imul(h, 0x85ebca6b);
  return (double)((uint32_t)(h ^ (int32_t)((uint32_t)h >> 13))) / 4294967296.0;
}

/** road-signs.ts:~203 walker: a polyline walked by distance: the point `s` metres along and the direction there */
struct Walker {
  std::vector<XZ> pts; std::vector<double> cum; double length = 0;
  struct At { double x, z, ux, uz; };
  explicit Walker(std::vector<XZ> p) : pts(std::move(p)) {
    cum.push_back(0);
    for (size_t i = 1; i < pts.size(); i++) cum.push_back(cum[i - 1] + jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z}));
    length = cum.back();
  }
  At at(double s) const {
    size_t i = 1;
    while (i < pts.size() - 1 && cum[i] < s) i++;
    double seg = cum[i] - cum[i - 1];
    if (seg == 0 || std::isnan(seg)) seg = 1;
    const double t = jsMax(0, jsMin(1, (s - cum[i - 1]) / seg));
    const double ux = (pts[i].x - pts[i - 1].x) / seg, uz = (pts[i].z - pts[i - 1].z) / seg;
    return {pts[i - 1].x + (pts[i].x - pts[i - 1].x) * t, pts[i - 1].z + (pts[i].z - pts[i - 1].z) * t, ux, uz};
  }
};

struct Post { double x, z; std::string why, face; };
struct Result {
  MeshBuilder mesh;
  std::map<std::string, double> count;  // road-signs.ts counts for the tile: why -> posts, `x:<why>` refused, `e:<why>` blocks
  std::vector<Post> posts;               // [x, z, why, face], x and z rounded to 0.1 (RoadSigns.posts)
};

using Id = ride::Id;
/** the junction control at a node: null where its lights are not decided yet (game.ts:1303 `city.litDecided(id) ? signals.control(id) : null`) */
using ControlFn = std::function<std::shared_ptr<const sim::Control>(Id)>;
using HeightAt = std::function<double(double, double)>;
using InPark = std::function<bool(double, double)>;
struct Rect { double x0, z0, x1, z1; };

/**
 * road-signs.ts:~232 RoadSigns.build. `own` the tile (near.tile), `aroundEdges` / `aroundFurniture` the 3x3 tiles' (near.around), `graph` the map graph (this.graph).
 */
inline Result build(const Catalogue& cat, bool parking, const TileData& own, const std::vector<const PackedEdge*>& aroundEdges,
                    const std::vector<const PackedFurniture*>& aroundFurniture, const ride::RideGraph& graph, const ControlFn& control,
                    const HeightAt& heightAt, const InPark& inPark, const Rect& rect) {
  Result R;
  MeshBuilder& out = R.mesh;
  std::map<std::string, double>& count = R.count;
  std::vector<PackedEdge> surface;
  for (const PackedEdge* e : aroundEdges) if (onSurface(*e) && !e->foot) surface.push_back(*e);
  const Carriageways roads(surface);
  auto inTile = [&](double x, double z) { return x >= rect.x0 && x < rect.x1 && z >= rect.z0 && z < rect.z1; };
  std::vector<XZ> posts;
  std::vector<const PackedFurniture*> mappedStops;
  for (const PackedFurniture* f : aroundFurniture) if (f->kind == "stop") mappedStops.push_back(f);
  std::unordered_map<double, const PackedEdge*> byId;
  for (const PackedEdge* e : aroundEdges) byId[e->id] = e;
  const V3 NO_TINT{1, 1, 1};
  auto streets = [&](Id nodeId) -> int {
    const ride::Node* n = graph.findNode(nodeId);
    int c = 0;
    if (n) for (Id id : n->edges) { const ride::RideEdge* e = graph.findEdge(id); if (e && !e->foot && e->width >= MIN_WIDTH && e->a != e->b) c++; }
    return c;
  };

  /**
   * One post at (x, z), its faces (top to bottom) facing (nx, nz). `parallel`: the plate runs along the kerb, and
   * `travel` (the street's one-way direction) picks between a face and its mirror so the arrow points the right way.
   */
  auto post = [&](const std::string& why, double x, double z, double nx, double nz, const std::vector<const Face*>& stack, const XZ* travel = nullptr) -> bool {
    if (!inTile(x, z) || stack.empty()) return false;
    const char* no = roads.whyNoFurniture(x, z);
    std::string noS;
    if (no) noS = no;
    else if (inPark(x, z)) noS = "park";
    else { for (const XZ& p : posts) if (jsHypot({p.x - x, p.z - z}) < POST_GAP) { noS = "gap"; break; } }
    if (!noS.empty()) { count["x:" + noS] += 1; return false; }
    posts.push_back({x, z});
    const double g = heightAt(x, z) + FOOT;
    const double r = cat.poleRadius;
    // the viewer's right, looking at the face (from +n)
    const double ax = -nz, az = nx;
    double top = g + cat.bottom;
    { double t = 0; for (size_t i = 0; i < stack.size(); i++) t = t + stack[i]->h + (i ? cat.gap : 0); top = g + cat.bottom + t; }
    const double poleTop = top - stack[0]->h * 0.2;
    for (const Face* f : stack) {
      const double y0 = top - f->h;
      const double hw = f->w / 2;
      const Face* front = f; const Face* back = nullptr;
      if (f->mount == "parallel" && !f->mirror.empty() && travel) {
        // a plate along the kerb shows its arrow on both sides: the face whose arrow points the way traffic goes
        const Face* m = cat.find(f->mirror); if (!m) m = f;
        const bool right = travel->x * ax + travel->z * az > 0;
        const bool fPointsRight = f->id.size() >= 2 && f->id.compare(f->id.size() - 2, 2, "-r") == 0;
        front = right == fPointsRight ? f : m;
        back = front == f ? m : f;
      }
      const double cx = x + nx * (r + 0.012), cz = z + nz * (r + 0.012);
      out.quad({V3{cx - ax * hw, y0, cz - az * hw}, V3{cx + ax * hw, y0, cz + az * hw}, V3{cx + ax * hw, top, cz + az * hw}, V3{cx - ax * hw, top, cz - az * hw}},
               {nx, 0, nz}, quadUV(front->front), NO_TINT, 0);
      const double bx = cx - nx * 0.008, bz = cz - nz * 0.008;
      // the back: the other arrow of a plate along the kerb, else the plain plate
      const UV& buv = back ? back->front : f->back;
      out.quad({V3{bx + ax * hw, y0, bz + az * hw}, V3{bx - ax * hw, y0, bz - az * hw}, V3{bx - ax * hw, top, bz - az * hw}, V3{bx + ax * hw, top, bz + az * hw}},
               {-nx, 0, -nz}, quadUV(buv), NO_TINT, 0);
      top = y0 - cat.gap;
    }
    // the post: four sides
    const auto puv = quadUV(cat.pole);
    const int sides[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    for (const auto& sd : sides) {
      const double sx = sd[0], sz = sd[1];
      const double tx = -sz * r, tz = sx * r;
      const double ox = x + sx * r, oz = z + sz * r;
      out.quad({V3{ox - tx, g - 0.1, oz - tz}, V3{ox + tx, g - 0.1, oz + tz}, V3{ox + tx, poleTop, oz + tz}, V3{ox - tx, poleTop, oz - tz}}, {sx, 0, sz}, puv, NO_TINT, 0);
    }
    count[why] += 1;
    R.posts.push_back({jsRound(x * 10) / 10, jsRound(z * 10) / 10, why, stack[0]->id});
    return true;
  };
  auto withPlaque = [&](const Face* f, double h) -> std::vector<const Face*> {
    if (!f) return {};
    const Face* pl = f->hasPlaque && h < f->plaqueChance ? cat.find(f->plaqueId) : nullptr;
    return pl ? std::vector<const Face*>{f, pl} : std::vector<const Face*>{f};
  };
  auto first = [&](const std::string& use) -> const Face* { const auto l = facesFor(cat, use, parking); return l.empty() ? nullptr : l[0]; };

  // ---- junctions the traffic stops at ---- (road-signs.ts:~262)
  const Face* stop = first("stop"); const Face* allWay = first("all-way"); const Face* giveWay = first("give-way");
  std::vector<double> nodeIds;
  { std::set<double> seen; for (const PackedEdge& e : own.edges) for (double id : {e.a, e.b}) if (seen.insert(id).second) nodeIds.push_back(id); }
  for (double id : nodeIds) {
    const ride::Node* node = graph.findNode((Id)id);
    if (!node || !inTile(node->at.x, node->at.z)) continue;
    const std::shared_ptr<const sim::Control> c = control(node->id);
    if (!c || (c->kind != sim::ControlKind::Stop4 && c->kind != sim::ControlKind::Stop2)) continue;
    const bool stop4 = c->kind == sim::ControlKind::Stop4;
    if (stop4 && !allWay) continue;
    bool mapped = false;
    for (const PackedFurniture* f : mappedStops) if (jsHypot({f->x - node->at.x, f->z - node->at.z}) < c->radius + MAPPED_STOP_REACH) { mapped = true; break; }
    if (mapped) continue;
    for (const sim::Arm& arm : c->arms) {
      if (!stop4 && c->major.count(arm.edgeId)) continue;
      const ride::RideEdge* e = graph.findEdge(arm.edgeId);
      // no traffic arrives along a one-way street that leaves here
      const auto pe = byId.find((double)arm.edgeId);
      if (pe != byId.end() && pe->second->oneway && e && e->a == node->id) continue;
      if (e && e->length < c->radius + 4) continue;
      const Face* face = stop4 ? stop : (giveWay ? giveWay : stop);
      std::vector<const Face*> stack;
      if (stop4 && face == stop) { if (stop) stack = {stop, allWay}; } else if (face) stack = {face};
      const double ux = jsSin(arm.bearing), uz = jsCos(arm.bearing);
      // arriving traffic moves along −u; its right is (−uz, ux)
      const double s = c->radius + JUNCTION_BACK, off = arm.width / 2 + KERB_IN;
      post(stop4 ? "stop4" : "stop2", node->at.x + ux * s - uz * off, node->at.z + uz * s + ux * off, ux, uz, stack);
    }
  }

  // ---- along the blocks ---- (road-signs.ts:~292)
  const Face* oneEntry = first("oneway-entry"); const Face* oneAlong = first("oneway-along"); const Face* oneExit = first("oneway-exit");
  const Face* hill = first("hill"); const Face* deadEnd = first("dead-end");
  const std::vector<const Face*> pool = facesFor(cat, "midblock", parking);
  for (const PackedEdge& e : own.edges) {
    const char* skip = e.foot ? "foot" : e.crossing ? "crossing" : e.park ? "park" : (e.service && !e.service->empty()) ? "service" : e.width < MIN_WIDTH ? "narrow" : !onSurface(e) ? "surface" : e.kind == "cycleway" ? "cycleway" : nullptr;
    if (skip) { count[std::string("e:") + skip] += 1; continue; }
    const Walker w(unpackPoints(e.points));
    const double L = w.length;
    if (L < 20) { count["e:short"] += 1; continue; }
    count["e:ok"] += 1;
    if (e.oneway) count["e:oneway"] += 1;
    const double off = e.width / 2 + KERB_IN;
    const double endA = jsMax(6, e.width / 2 + 4) + 3;
    const double endB = L - endA;
    if (endB <= endA) continue;
    /** a post `s` along, on the right of traffic going `dir` (+1 a→b, −1 b→a), facing that traffic */
    auto facing = [&](const std::string& why, double s, int dir, const std::vector<const Face*>& stack) -> bool {
      const Walker::At p = w.at(s);
      const double tx = p.ux * dir, tz = p.uz * dir;
      return post(why, p.x + tz * off, p.z - tx * off, -tx, -tz, stack);
    };
    const int degA = streets((Id)e.a), degB = streets((Id)e.b);
    if (e.oneway) {
      if (oneEntry && degA >= 3) facing("oneway", endA, 1, withPlaque(oneEntry, hash(e.id, 3)));
      else if (oneAlong && degA >= 3) {
        // along the kerb on the right, its face to the road
        const Walker::At p = w.at(endA);
        const XZ travel{p.ux, p.uz};
        post("oneway", p.x + p.uz * off, p.z - p.ux * off, -p.uz, p.ux, {oneAlong}, &travel);
      }
      if (oneExit && degB >= 3) facing("noentry", endB, -1, withPlaque(oneExit, hash(e.id, 5)));
    }
    if (deadEnd && L > 40) {
      if (degB == 1 && degA >= 3) facing("deadend", endA, 1, {deadEnd});
      else if (degA == 1 && degB >= 3 && !e.oneway) facing("deadend", endB, -1, {deadEnd});
    }
    if (hill && e.heights && e.heights->size() >= 2 && L > 30) {
      const double dh = e.heights->back() - e.heights->front();
      if (std::fabs(dh) / L >= HILL_GRADE) {
        // at the top, for the traffic about to go down
        if (dh < 0) facing("hill", endA + 4, 1, {hill});
        else if (!e.oneway) facing("hill", endB - 4, -1, {hill});
      }
    }
    if (!pool.empty() && L >= MID_MIN) {
      const int n = L >= MID_LONG ? MID_MAX : 1;
      for (int k = 0; k < n; k++) {
        if (hash(e.id, 11 + k) >= MID_CHANCE) continue;
        const double s = endA + ((endB - endA) * (k + 0.3 + 0.4 * hash(e.id, 17 + k))) / n;
        const int dir = e.oneway || hash(e.id, 23 + k) < 0.5 ? 1 : -1;
        facing("midblock", s, dir, withPlaque(pickWeighted(pool, hash(e.id, 29 + k)), hash(e.id, 31 + k)));
      }
    }
  }
  return R;
}

}  // namespace roadsigns
}  // namespace geo
