// city_ground.hpp — BUILDSTEPS-MAP job J1: City.buildSteps sections S0 (prologue lists), S1 (base plane), S2 (areas, sand, paged squares, water,
// formal-garden flats, paved grounds), S3 (revetment) and the finishing of the area / walk / sand / paged / water meshes (city.ts 3889-4239,
// 4683-4752 (the `areas|walks` loop, sand, paged squares), 4904-4912 (water)), plus the lid helpers lidLevel / lidUnder / liftOnLids (city.ts 2291-2366)
// the walks' finishing needs. Same names and order as the TS; yields dropped. Golden: golden/tiles-sections.mjs -> tests/city_ground_test.cpp.
// shore.ts is ported (shore.hpp): shoreIndex() (city.ts:3392), the sand's beach bands (city.ts:4079, 4136) and S3's revetment band (city.ts:4171) are here.
// TODO (garden.ts FLOWER_GARDENS): see garden_tiles.hpp.
#pragma once
#include <algorithm>
#include "bank_close.hpp"
#include "town.hpp"
#include "tune.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include "city_helpers.hpp"
#include "city_state.hpp"
#include "upper_ground.hpp"
#include "clip_mesh.hpp"
#include "land.hpp"
#include "polygon_clipping.hpp"
#include "refine_walls.hpp"
#include "setts.hpp"
#include "shore.hpp"
#include "tile_build.hpp"

namespace geo {

// ---- constants (city.ts:455-490, garden.ts:34, plaza-glsl.ts:15, bridge-structures.ts:441, city.ts:7375-7383) ----
TUNE(double, SAND_MAX_EDGE, 4);                                   // city.ts:463
/** how much ground may lie over an inland water that is still shown. The terrain is too coarse for a stream or a narrow arm, its lawn lies over the water: there, and where a deck crosses, up to
 *  WATER_THIN_RISE; else WATER_LAWN_RISE (a wide lake's green margins stay lawn). By the whole water, not its piece in a tile, so tiles agree */
inline std::function<double(double, double)> waterRise(const City& c, const MeshBuilder& o, size_t i0, double y, const std::vector<const PackedEdge*>& around) {
  if (i0 + 2 >= o.indices.size()) return nullptr;
  const auto in = [](const Flat& r, double x, double z) { bool k = false; for (size_t i = 0, n = r.size() / 2, j = n - 1; i < n; j = i++) if ((r[2 * i + 1] > z) != (r[2 * j + 1] > z) && x < (r[2 * j] - r[2 * i]) * (z - r[2 * i + 1]) / (r[2 * j + 1] - r[2 * i + 1]) + r[2 * i]) k = !k; return k; };
  double px = 0, pz = 0; for (int k = 0; k < 3; k++) { px += o.positions[3 * o.indices[i0 + k]] / 3; pz += o.positions[3 * o.indices[i0 + k] + 2] / 3; }
  double free = 1; for (const auto& w : c.water) { if (w.ring.size() < 6 || !in(w.ring, px, pz)) continue;
    double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9; for (size_t i = 0; i + 1 < w.ring.size(); i += 2) { x0 = std::min(x0, w.ring[i]); x1 = std::max(x1, w.ring[i]); z0 = std::min(z0, w.ring[i + 1]); z1 = std::max(z1, w.ring[i + 1]); }
    int n = 0, wet = 0; const int N = 40; for (int i = 0; i < N; i++) for (int j = 0; j < N; j++) { const double x = x0 + (x1 - x0) * (i + 0.5) / N, z = z0 + (z1 - z0) * (j + 0.5) / N; if (!in(w.ring, x, z)) continue; bool hole = false; for (const auto& h : w.holes) hole = hole || in(h, x, z); if (hole) continue; n++; if (c.terrain->heightAt(x, z) < y + WATER_LAWN_RISE) wet++; }
    if (n) free = (double)wet / n; break; }
  if (free < WATER_THIN) return [](double, double) { return WATER_THIN_RISE; };
  std::vector<std::array<double, 4>> deck; for (const PackedEdge* e : around) if (e->bridge) for (size_t i = 2; i + 1 < e->points.size(); i += 2) deck.push_back({e->points[i - 2], e->points[i - 1], e->points[i], e->points[i + 1]});
  if (deck.empty()) return nullptr;
  return [deck](double x, double z) { double d = 1e9; for (const auto& s : deck) { const double dx = s[2] - s[0], dz = s[3] - s[1], t = std::clamp(((x - s[0]) * dx + (z - s[1]) * dz) / std::max(1e-6, dx * dx + dz * dz), 0., 1.); d = std::min(d, std::hypot(s[0] + dx * t - x, s[1] + dz * t - z)); }
    return WATER_LAWN_RISE + (WATER_THIN_RISE - WATER_LAWN_RISE) * std::clamp((WATER_DECK_FAR - d) / (WATER_DECK_FAR - WATER_DECK_NEAR), 0., 1.); };
}
inline const V3c BEDS{0.47, 0.44, 0.37};                              // city.ts:469
inline const V3c MOSS{0.27, 0.36, 0.18};                              // city.ts:471
inline const V3c WET_ROCK{0.22, 0.21, 0.2};                           // city.ts:473
inline const V3c STONE_SQUARE{0.545, 0.53, 0.495};                    // city.ts:476
inline const V3c SAND_ON_PAGE{0.64, 0.65, 0.72};                      // city.ts:479
inline V3c SURFACE_ON_PAGE(const std::string& s) { return s == "wood" ? V3c{0.6, 0.76, 1.0} : s == "cobblestone" ? V3c{0.82, 0.8, 0.78} : V3c{0.5, 0.72, 0.88}; }  // city.ts:483
inline V3c GARDEN_TINT(const std::string& k) { return k == "gravel" ? V3c{0.72, 0.67, 0.55} : k == "lawn" ? V3c{0.3, 0.45, 0.2} : V3c{0.2, 0.17, 0.11}; }  // garden.ts:34
TUNE(double, PLAZA_CODE_BASE, 0.8); TUNE(double, PLAZA_CODE_STEP, 0.05);       // plaza-glsl.ts:15
inline double plazaCode(double type) { return PLAZA_CODE_BASE + PLAZA_CODE_STEP * type; }
TUNE(double, WATER_SHORE_MAX_EDGE, 16);                           // city.ts:4037
TUNE(bool, LID_TOP_GROUND, true);                                 // bridge-structures.ts:443
TUNE(double, LID_TOP_SINK, 0.06);                                 // bridge-structures.ts:441
TUNE(double, LID_LAYER_LIFT, 0.03); TUNE(double, LID_OCC_SINK, 0.05);          // city.ts:7375
TUNE(double, LID_STREET_DH, 4); TUNE(double, LID_ON_SHARE, 0.8);               // city.ts:7381-7383
TUNE(double, LID_ROAD_LIFT, 0.005);   // (as DECK_ROAD_LIFT: all that stands on a raised way stands on the edge's height, so what is drawn over it sinks it)
TUNE(double, LID_TOP_EDGE, 2);
TUNE(bool, TILE_CLIP, true);                                      // city.ts:7434
inline const double& AREA_FINE_BELOW_ = AREA_FINE_BELOW;

inline Ring ringOf(const Flat& f) { Ring r; for (size_t i = 0; i + 1 < f.size(); i += 2) r.push_back({f[i], f[i + 1]}); return r; }
inline std::vector<XZ> xzOf(const Ring& r) { std::vector<XZ> o; for (const P2& p : r) o.push_back({p.x, p.z}); return o; }
inline Ring ringOfXZ_(const std::vector<XZ>& r) { Ring o; for (const XZ& p : r) o.push_back({p.x, p.z}); return o; }

// ---- lids (city.ts:2291-2366) ----
// the street level on a lid at (x, z): the nearest street on it (its own profile), else the slab's
inline double lidLevel(City& c, LidOutline& o, double x, double z) {
  if (o.segs.empty()) {
    std::vector<LidSeg> segs;
    std::set<double> seen;
    std::vector<std::pair<std::string, double>> surf;  // Map insertion order
    for (double tx = std::floor(o.x0 / City::TILE); tx <= std::floor(o.x1 / City::TILE); tx++)
      for (double tz = std::floor(o.z0 / City::TILE); tz <= std::floor(o.z1 / City::TILE); tz++) {
        const auto* list = c.edgesIn.find(City::key(tx, tz));
        if (!list) continue;
        for (const PackedEdge& e : *list) {
          if (seen.count(e.id) || (!e.heights && !upper::lids()) || e.tunnel || e.trench || e.cut || steeperThanWall(e)) continue;
          seen.insert(e.id);
          const auto p = unpackPoints(e.points);
          for (size_t i = 1; i < p.size(); i++) {
            const double mx = (p[i - 1].x + p[i].x) / 2, mz = (p[i - 1].z + p[i].z) / 2;
            // (port) the streets beside the lid count too, so that its rim runs down to them instead of ending in a step
            if (upper::lids() && (!e.heights || !inOutline(o.ring, mx, mz, 0.5))) { if (mx < o.x0 - upper::LID_ROUND || mx > o.x1 + upper::LID_ROUND || mz < o.z0 - upper::LID_ROUND || mz > o.z1 + upper::LID_ROUND) continue;
              const double ha = e.heights ? (*e.heights)[i - 1] : c.terrain->heightAt(p[i - 1].x, p[i - 1].z), hb = e.heights ? (*e.heights)[i] : c.terrain->heightAt(p[i].x, p[i].z);
              if (std::max(std::fabs(ha - o.y), std::fabs(hb - o.y)) <= LID_STREET_DH) segs.push_back({p[i - 1].x, p[i - 1].z, p[i].x, p[i].z, ha, hb}); continue; }
            if (!inOutline(o.ring, mx, mz, 0.5)) continue;
            if (std::fabs(((*e.heights)[i - 1] + (*e.heights)[i]) / 2 - o.y) > LID_STREET_DH) continue;
            segs.push_back({p[i - 1].x, p[i - 1].z, p[i].x, p[i].z, (*e.heights)[i - 1], (*e.heights)[i]});
            if (!e.foot) {
              const std::string sf = drawnSurface(e);
              const double l = jsHypot({p[i].x - p[i - 1].x, p[i].z - p[i - 1].z});
              bool f = false;
              for (auto& kv : surf) if (kv.first == sf) { kv.second += l; f = true; }
              if (!f) surf.push_back({sf, l});
            }
          }
        }
      }
    o.segs = std::move(segs);
    // (its top in the surface most of its streets are laid in: sort by length descending, stable)
    std::stable_sort(surf.begin(), surf.end(), [](const auto& a, const auto& b) { return b.second < a.second; });
    if (!surf.empty()) o.surface = surf[0].first; else o.surface.reset();
  }
  if (upper::lids()) return jsMax(o.y, upper::among(o.segs, x, z, o.y));      // (port) between two streets a slope; the nearest one alone made steps of up to .9 m across the square
  double best = INFINITY, h = o.y;
  for (const LidSeg& s : o.segs) {
    const double dx = s.bx - s.ax, dz = s.bz - s.az, t = jsMax(0, jsMin(1, ((x - s.ax) * dx + (z - s.az) * dz) / jsOr1Eps(dx * dx + dz * dz)));
    const double d = jsHypot({s.ax + dx * t - x, s.az + dz * t - z});
    if (d < best) { best = d; h = s.ha + (s.hb - s.ha) * t; }
  }
  return jsMax(o.y, h);
}

// city.ts:2328 the lid a way lies on (LID_ON_SHARE of its length inside the outline), or null
inline LidOutline* lidUnder(City& c, const PackedEdge& e) {
  if (c.lidList.empty()) return nullptr;
  const auto p = unpackPoints(e.points);
  for (LidOutline& o : c.lidList) {
    double L = 0, inL = 0;
    for (size_t i = 1; i < p.size(); i++) {
      const double l = jsHypot({p[i].x - p[i - 1].x, p[i].z - p[i - 1].z}), mx = (p[i - 1].x + p[i].x) / 2, mz = (p[i - 1].z + p[i].z) / 2;
      L += l;
      if (mx >= o.x0 && mx <= o.x1 && mz >= o.z0 && mz <= o.z1 && inOutline(o.ring, mx, mz, 1)) inL += l;
    }
    if (L > 0 && inL / L >= LID_ON_SHARE) return &o;
  }
  return nullptr;
}

// city.ts:2352 every vertex of a layer inside a lid's outline (or in the band the top reaches past it) stands at least LID_LAYER_LIFT over the top
inline void liftOnLids(City& c, std::vector<double>& P) {
  if (!LID_TOP_GROUND || c.lidList.empty()) return;
  for (size_t i = 0; i < P.size(); i += 3) {
    const double x = P[i], z = P[i + 2];
    for (LidOutline& o : c.lidList) {
      if (x < o.x0 - LID_GROW || x > o.x1 + LID_GROW || z < o.z0 - LID_GROW || z > o.z1 + LID_GROW) continue;
      const bool inside = inOutline(o.ring, x, z, 0);
      if (!inside) {
        if (!o.grownSet) { o.grown = xzOf(growRing(ringOfXZ_(o.ring), LID_GROW, LID_GROW_EDGE)); o.grownSet = true; }
        if (!(LID_GROW > 0 && inOutline(o.grown, x, z, 0))) continue;
      }
      const double top = lidLevel(c, o, x, z) - LID_TOP_SINK + LID_LAYER_LIFT;
      if (inside ? P[i + 1] < top : P[i + 1] < top - LID_GROW_DH) P[i + 1] = top;
      break;
    }
  }
}

// ---- S0 prologue, the parts every section reads (city.ts:3889-3982) ----
inline void groundPrologue(City& c, TileBuild& T, const std::string& k) {
  T.k = k;
  const auto kt = keyTile(k);
  T.tx = kt.first; T.tz = kt.second;
  // (coverEdges / decksNear: landmark covers, J10; lightsIn / lit: the fx record, not geometry here)
  if (const auto* np = c.nodesIn.find(k)) {
    for (double id : *np) {
      const Junction& n = c.nodes.at(id);
      bool anyGround = false;
      for (const auto& a : n.arms) if (!a.raised) { anyGround = true; break; }
      if (n.edges >= 2 && n.arms.size() >= 2 && anyGround) T.pads.push_back(id);
    }
  }
  for (double dz = -1; dz <= 1; dz++)
    for (double dx = -1; dx <= 1; dx++)
      if (const auto* l = c.edgesIn.find(City::key(T.tx + dx, T.tz + dz))) for (const PackedEdge& e : *l) T.aroundEdges.push_back(&e);
  if (const auto* l = c.edgesIn.find(k)) for (const PackedEdge& e : *l) if (!c.raisedIds.has(e.id) && !c.onModelLevel(e)) T.groundEdges.push_back(&e);
  // the base ground's builder is the first road surface (city.ts:3982)
  T.roads.getOrAdd(c.index["ground"].type == Json::Str ? c.index["ground"].s : std::string("grass"));
}
inline std::string pkgGround(City& c) { return c.index["ground"].type == Json::Str ? c.index["ground"].s : std::string("grass"); }

// Port-only (no TS line): Babylon clears depth before the areas group (city.ts:1206), so the base plane's 50 m chords never show
// through a park or a plaza draped finely over a dip; here the layers are depth-tested against it (ground_port.h LAYER_PULL), and a
// chord standing 0.7 m over a sunken plaza (Embarcadero Plaza round the Vaillancourt Fountain, err ~0.7 < 0.8) drew the lawn over
// the brick and hid the fountain's basin. A cell whose raw error passes baseSubErr() is cut BASE_SUB_FINE ways a side.
// Off here (the TS's 1 / 4 / 8, which the goldens test); the Godot shell turns it on (ground_port.h GroundBuilder::init:
// BASE_SUB_ERR_ON = BASE_SUB_ERR). Tunable: GP_BASE_SUB_ERR=metres (a big number turns it off).
TUNE(double, BASE_SUB_ERR, 0.2); TUNE(double, BASE_SUB_FINE, 4);
inline bool BASE_SUB_ERR_ON = false;
inline double baseSubErr() {
  static const double env = [] { const char* e = std::getenv("GP_BASE_SUB_ERR"); return e && *e ? std::atof(e) : -1.0; }();
  return env >= 0 ? env : BASE_SUB_ERR_ON ? BASE_SUB_ERR : INFINITY;
}
// ---- S1 (city.ts:3984-4046): a base plane under the whole tile ----
inline void buildBase(City& c, TileBuild& T) {
  MeshBuilder& base = T.roads.getOrAdd(pkgGround(c));
  const double TILE = City::TILE;
  auto h = [](double, double) { return 0.0; };
  const int N = 4;
  auto raw = [&](double x, double z) { return c.terrain->rawHeightAt(x, z); };
  static const double UV[9][2] = {{0.5, 0.5}, {0.25, 0.25}, {0.75, 0.25}, {0.25, 0.75}, {0.75, 0.75}, {0.5, 0}, {0, 0.5}, {1, 0.5}, {0.5, 1}};
  for (int r = 0; r < N; r++)
    for (int cc = 0; cc < N; cc++) {
      const double x0 = T.tx * TILE + (cc * TILE) / N, z0 = T.tz * TILE + (r * TILE) / N, W = TILE / N;
      const double c00 = raw(x0, z0), c10 = raw(x0 + W, z0), c01 = raw(x0, z0 + W), c11 = raw(x0 + W, z0 + W);
      double err = 0;
      for (const auto& uv : UV) {
        const double u = uv[0], v = uv[1];
        const double lin = c00 * (1 - u) * (1 - v) + c10 * u * (1 - v) + c01 * (1 - u) * v + c11 * u * v;
        err = jsMax(err, std::fabs(raw(x0 + u * W, z0 + v * W) - lin));
      }
      const double sub = err > 2.5 ? 8 : err > 0.8 ? 4 : err > baseSubErr() ? BASE_SUB_FINE : 1;
      const double w = W / sub;
      for (double j = 0; j < sub; j++)
        for (double i = 0; i < sub; i++) {
          const double x = x0 + i * w, z = z0 + j * w;
          base.quad({{{x, h(x, z), z}, {x + w, h(x + w, z), z}, {x + w, h(x + w, z + w), z + w}, {x, h(x, z + w), z + w}}}, {0, 1, 0},
                    {{{x - x0, z - z0}, {x - x0 + w, z - z0}, {x - x0 + w, z - z0 + w}, {x - x0, z - z0 + w}}}, {0.5, 0.5, 0.5}, 0);
          if (!c.dryZones.empty() && base.colors.size() >= 16) for (size_t q = 0; q < 4; q++) { const double *p = &base.positions[base.positions.size() - 12 + q * 3];   // alpha -0.3: dry ground (dry_ground.hpp; road-material GRASS_GROUND)
            for (const auto& d : c.dryZones) if (p[0] >= d.bbox[0] && p[0] <= d.bbox[2] && p[2] >= d.bbox[1] && p[2] <= d.bbox[3] && pointInFlatRing(d.ring, p[0], p[2])) { base.colors[base.colors.size() - 16 + q * 4 + 3] = -0.3; break; } }
        }
    }
}

// ---- city.ts:3316-3402 the coastline index and the revetments, made once per City (first asking) ----
struct ShoreState { bool built = false; std::optional<shore::ShoreIndex> index; std::optional<shore::RevetmentMap> revetments; };
inline ShoreState& shoreState(City& c) { static std::map<const City*, ShoreState> m; return m[&c]; }
inline const shore::ShoreIndex* shoreIndex(City& c) {  // city.ts:3392 (nullptr = this city has no sea)
  ShoreState& S = shoreState(c);
  if (!S.built) {
    S.built = true;
    std::vector<std::vector<shore::ShorePoint>> rings;
    auto ringOf2 = [](const Flat& f) { std::vector<shore::ShorePoint> r; for (size_t i = 0; i + 1 < f.size(); i += 2) r.push_back({f[i], f[i + 1]}); return r; };
    for (const WaterBody& a : c.water) {
      if (!a.sea) continue;
      rings.push_back(ringOf2(a.ring));
      for (const Flat& h : a.holes) rings.push_back(ringOf2(h));
    }
    if (!rings.empty()) {
      const Json& b = c.index["box"];
      if (b.type == Json::Obj) { const shore::ShoreBox box{b["x0"].n, b["x1"].n, b["z0"].n, b["z1"].n}; S.index = shore::buildShore(rings, &box); }
      else S.index = shore::buildShore(rings);
    }
  }
  return S.index ? &*S.index : nullptr;
}
inline const std::vector<std::vector<shore::ShorePoint>>& revetments(City& c, const std::string& k) {  // city.ts:3354
  ShoreState& S = shoreState(c);
  if (!S.revetments) {
    std::vector<shore::ShoreWall> walls;
    const Json& ws = c.index["legacy"]["walls"];
    if (ws.type == Json::Arr) for (const Json& w : ws.a) {
      shore::ShoreWall sw; for (const Json& v : w["points"].a) sw.points.push_back(v.n);
      sw.sea = w["sea"].type == Json::Bool && w["sea"].b; sw.railing = w["railing"].type == Json::Str && !w["railing"].s.empty();
      walls.push_back(std::move(sw));
    }
    shoreIndex(c);
    S.revetments = shore::revetmentFiling(S.index, walls, [](double x, double z) { return City::keyAt(x, z); });
  }
  static const std::vector<std::vector<shore::ShorePoint>> none;
  auto it = S.revetments->find(k);
  return it == S.revetments->end() ? none : it->second;
}

// ---- S2 + S3 (city.ts:4047-4239) ----
inline void buildAreas(City& c, TileBuild& T) {
  const std::string& k = T.k;
  const double TILE = City::TILE, ktx = T.tx, ktz = T.tz;
  const bool stoneSquares = c.profile->surface.stoneSquares, setts = c.profile->surface.setts;
  auto rank = [](const AreaIn& a) -> double {
    return a.top ? 1.2 : a.kind == "paved" || a.kind == "lot" ? 0 : a.kind == "sand" || a.kind == "dirt" ? 2 : a.beds ? 1.5 : a.kind == "grass" ? 1.6 : a.kind == "pitch" ? 1.7 : 1;
  };
  static const std::vector<AreaIn> none;
  const auto* ap = c.areasIn.find(k);
  const std::vector<AreaIn>& areasHere = ap ? *ap : none;
  std::vector<const AreaIn*> ordered;
  for (const AreaIn& a : areasHere) ordered.push_back(&a);
  AreaIn bare; if (c.profile->traits.downtownGrid && town::paved((int)T.tx, (int)T.tz) && std::none_of(areasHere.begin(), areasHere.end(), [](const AreaIn& a) { return a.kind == "water"; })) {   // (port) town.hpp: what the map leaves open downtown is paved, not lawn
    const double x0 = T.tx * TILE, z0 = T.tz * TILE; bare.kind = "paved"; bare.ring = {x0, z0, x0 + TILE, z0, x0 + TILE, z0 + TILE, x0, z0 + TILE}; bare.tint = std::array<double, 3>{0.50, 0.49, 0.47}; ordered.insert(ordered.begin(), &bare); }
  std::stable_sort(ordered.begin(), ordered.end(), [&](const AreaIn* p, const AreaIn* q) { return rank(*p) - rank(*q) < 0; });
  bool isShoreTile = false;
  if (const auto* b = c.buildingsIn.find(k)) isShoreTile = !b->empty();
  if (!T.groundEdges.empty()) isShoreTile = true;
  for (const AreaIn& a : areasHere) if (a.kind != "water") isShoreTile = true;
  const double stepK = c.terrain->stepIn(k).value_or(20);
  T.stepK = stepK;
  const double AREA_MAX_EDGE = stepK < AREA_FINE_BELOW ? AREA_FINE_EDGE : jsMax(8, stepK * 2);
  T.AREA_MAX_EDGE = AREA_MAX_EDGE;
  // the sea level: pkg.sea ?? pkg.seaLevel
  std::optional<double> seaLevel;
  if (c.index["sea"].type == Json::Num) seaLevel = c.index["sea"].n; else if (c.index["seaLevel"].type == Json::Num) seaLevel = c.index["seaLevel"].n;

  for (const AreaIn* ap2 : ordered) {
    const AreaIn& a = *ap2;
    if (a.kind == "water") {
      const size_t i0 = T.water.indices.size();
      const double y = 0.03 + (a.level ? *a.level : 0);  // (a.river: never in a tile's areas)
      std::vector<Ring> rings{ringOf(a.ring)};
      for (const Flat& h : a.holes) rings.push_back(ringOf(h));
      capPolygonWithHoles(T.water, rings, y, {0, 0, 0}, 0, 2.4, isShoreTile ? WATER_SHORE_MAX_EDGE : 0);
      if (isShoreTile) {
        const bool inland = a.level && !(seaLevel && *a.level < *seaLevel + 0.5);
        WallGround* WW = c.rules.waterWalls.get();
        dropDryWater(T.water, i0, y, [&](double x, double z) { return c.terrain->heightAt(x, z); },
                     WW ? std::function<std::optional<double>(double, double)>([&, WW](double x, double z) { return WW->signed_(x, z, jsMax(WATER_WALL_STEP, c.terrain->stepAt(x, z))); }) : nullptr,
                     inland ? WATER_LAWN_RISE : WATER_DRY_RISE, inland ? waterRise(c, T.water, i0, y, T.aroundEdges) : nullptr);
      }
      continue;
    }
    // A BEACH IS BANDS (city.ts:4079): sand is capped finely, then retinted by its distance from the coastline below
    const shore::ShoreIndex* beach = a.kind == "sand" ? shoreIndex(c) : nullptr;
    const bool hasSurface = a.surface && !a.surface->empty();
    MeshBuilder* into = a.kind == "sand" ? &T.sandOut : hasSurface ? &T.pagedOut.getOrAdd(*a.surface) : &T.areas;
    const size_t base = into->positions.size() / 3;
    const Ring aring = ringOf(a.ring);
    bool wet = false;
    if (a.kind == "dirt" && seaLevel) {
      double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
      for (const P2& p : aring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
      if (!(x1 - x0 > 60 || z1 - z0 > 60)) {
        double cx = 0, cz = 0;
        for (const P2& p : aring) { cx += p.x / aring.size(); cz += p.z / aring.size(); }
        wet = c.terrain->heightAt(cx, cz) <= *seaLevel + 0.5;
      }
    }
    bool walkInGarden = false;
    if (a.kind == "paved" && !hasSurface && !a.brick && stoneSquares) {
      std::vector<Ring> ps;
      for (const AreaIn& p : areasHere) if (p.kind == "park") ps.push_back(ringOf(p.ring));
      int in = 0;
      for (const P2& q : aring) {
        bool any = false;
        for (const Ring& p : ps) if (insideEO(xzOf(p), q.x, q.z)) { any = true; break; }
        if (any) in++;
      }
      walkInGarden = in * 2 >= (int)aring.size();
    }
    // the tint, and which branch it came from (grassKind compares by identity with AREA_TINT[kind])
    V3c tint{}; const V3c* tintId = nullptr;
    if (a.tint) tint = *a.tint;
    else if (walkInGarden) tint = GARDEN_TINT("gravel");
    else if (a.kind == "paved" && !hasSurface && !a.brick && stoneSquares) tint = STONE_SQUARE;
    else if (hasSurface) tint = SURFACE_ON_PAGE(*a.surface);
    else if (a.kind == "sand") tint = SAND_ON_PAGE;
    else if (a.brick && c.profile->roads.brick) { const auto& col = c.profile->roads.brick->colour; tint = {col[0], col[1], col[2]}; }
    else if (a.beds) tint = a.moss ? MOSS : BEDS;
    else if (wet) tint = WET_ROCK;
    else { tintId = AREA_TINT(a.kind); tint = *tintId; }
    // (port) a wood inside a park: the map gives both, two sheets at one height that came through each other in brown and green shards; the wood takes the park's ground
    bool parkWood = false; if (BASE_SUB_ERR_ON && a.kind == "wood" && tintId && a.ring.size() > 5) { size_t in = 0; const size_t n = a.ring.size() / 2; for (size_t i = 0; i < n; i++) { const size_t k2 = (i + n / 3) % n; const double x = (a.ring[i * 2] * 0.98 + a.ring[k2 * 2] * 0.02), z = (a.ring[i * 2 + 1] * 0.98 + a.ring[k2 * 2 + 1] * 0.02); for (const AreaIn& p : areasHere) if ((p.kind == "park" || p.kind == "grass") && pointInFlatRing(p.ring, x, z)) { in++; break; } } parkWood = in * 2 > n; }
    if (parkWood) { tintId = AREA_TINT("park"); tint = *tintId; }
    double pz = 0;
    const int laid = a.kind == "paved" && !hasSurface && !a.brick ? setts::square(c, aring) : -1;   // setts, as OpenStreetMap has them (setts.hpp)
    if (laid >= 0) { pz = PLAZA_TYPE_setts; tint = STONE_SQUARE; tint[2] = setts::code(laid); }
    else if (setts::ON && FACADE_DETAIL != 0 && a.kind == "paved" && a.brick && !hasSurface) { pz = PLAZA_TYPE_setts; tint[2] = setts::code(6); }
    else if (a.kind == "paved" && !hasSurface && !a.brick && !walkInGarden) pz = a.tint && FACADE_DETAIL != 0 ? PLAZA_TYPE_slabs : plazaType(setts, aring);
    else if (a.kind == "lot" && land::on() && setts::ON && FACADE_DETAIL != 0) { pz = PLAZA_TYPE_setts; tint[2] = setts::code(a.parking ? land::CARPARK : land::BALLAST); }   // land.hpp
    GrassArea ga; ga.kind = parkWood ? "park" : a.kind; ga.beds = a.beds; ga.brick = a.brick; ga.surface = a.surface;
    double kind = grassKind(ga, tintId);
    if (kind == 0) kind = pz != 0 ? plazaCode(pz) : 0;
    std::vector<Ring> rings{aring};
    for (const Flat& h : a.holes) rings.push_back(ringOf(h));
    capPolygonWithHoles(*into, rings, 0.02, tint, kind, a.kind == "sand" || hasSurface ? 1 : a.kind == "paved" && stoneSquares ? 24 : 2.4,
                        a.kind == "sand" ? jsMin(AREA_MAX_EDGE, SAND_MAX_EDGE) : AREA_MAX_EDGE);
    if (pz == PLAZA_TYPE_setts && laid < 0 && !a.brick && setts::ON) { const int k = std::fmod(std::fabs(aring[0].x * 0.37 + aring[0].z * 0.73), 1.0) < setts::ARC_SHARE ? 2 : 3; for (size_t v = base; v < into->positions.size() / 3; v++) into->colors[v * 4 + 2] = setts::code(k); }
    if (hasSurface && *a.surface == "cobblestone" && setts::ON) { layPlazaUvs(*into, base, aring); for (size_t v = base; v < into->positions.size() / 3; v++) into->colors[v * 4 + 2] = setts::code(setts::street(c, aring[0].x, aring[0].z)); }
    if (hasSurface && *a.surface == "brick" && setts::ON) layPlazaUvs(*into, base, aring);
    if (pz != 0) layPlazaUvs(*into, base, aring);
    if (pz == PLAZA_TYPE_setts && setts::ON) setts::nearUvs(*into, base);
    // DRY GROUND (city.ts:4117): dryZones are set by the game
    if ((a.kind == "grass" || a.kind == "park" || a.kind == "wood") && !c.dryZones.empty()) {
      const size_t n = into->positions.size() / 3;
      for (size_t v = base; v < n; v++) {
        const double x = into->positions[v * 3], z = into->positions[v * 3 + 2];
        bool in = false;
        for (const auto& d : c.dryZones) if (x >= d.bbox[0] && x <= d.bbox[2] && z >= d.bbox[1] && z <= d.bbox[3] && pointInFlatRing(d.ring, x, z)) { in = true; break; }
        if (!in) continue;
        const double t = 0.5 + 0.5 * std::sin(x * 0.013 + std::sin(z * 0.009) * 2.1) * std::cos(z * 0.011 - x * 0.004);
        V3c col = t < 0.5 ? V3c{0.42 + 0.1 * t, 0.45 + 0.02 * t, 0.27 + 0.04 * t} : V3c{0.47 + 0.16 * (t - 0.5), 0.46 + 0.06 * (t - 0.5), 0.29 + 0.02 * (t - 0.5)};
        into->colors[v * 4] = col[0]; into->colors[v * 4 + 1] = col[1]; into->colors[v * 4 + 2] = col[2];
        if (a.kind != "wood" && GRASS_DETAIL > 0) into->colors[v * 4 + 3] = grassCode(GRASS_TYPE_meadow);
      }
    }
    if (beach) {  // city.ts:4136
      const size_t n = into->positions.size() / 3;
      for (size_t v = base; v < n; v++) {
        const double x = into->positions[v * 3], z = into->positions[v * 3 + 2];
        const shore::C3 t = shore::beachTint({SAND_ON_PAGE[0], SAND_ON_PAGE[1], SAND_ON_PAGE[2]}, shore::shoreDistance(*beach, x, z), x, z);
        into->colors[v * 4] = t[0]; into->colors[v * 4 + 1] = t[1]; into->colors[v * 4 + 2] = t[2];
      }
    }
  }
  // a formal garden's gravel, lawns and beds (garden.ts), over the park they lie in and under what a landmark paves
  {
    const double bx0 = ktx * TILE, bz0 = ktz * TILE;
    if (GardenTiles* g = c.gardenTiles()) {
      // (port) the park's own green runs on under all of it, a centimetre lower, and came through the gravel in triangles: what of it the garden covers is taken out, cut finer along the garden's edge only
      const auto laid = g->flatsIn(ktx, ktz);
      if (!laid.empty() && !T.areas.indices.empty()) {
        static const double RIM = 1.5, OPEN = 4;   // m: the longest edge of a triangle on the garden's edge, and of one beside it
        std::vector<std::array<double, 4>> box; for (const GardenFlat& f : laid) { std::array<double, 4> b{INFINITY, INFINITY, -INFINITY, -INFINITY}; for (const auto& q : f.ring) b = {std::min(b[0], (double)q.x), std::min(b[1], (double)q.z), std::max(b[2], (double)q.x), std::max(b[3], (double)q.z)}; box.push_back(b); }
        const auto covered = [&](double x, double z) { for (size_t n = 0; n < laid.size(); n++) { if (x < box[n][0] || z < box[n][1] || x > box[n][2] || z > box[n][3]) continue; const Ring& q = laid[n].ring; bool in = false; for (size_t i = 0, j = q.size() - 1; i < q.size(); j = i++) if ((q[i].z > z) != (q[j].z > z) && x < (q[j].x - q[i].x) * (z - q[i].z) / (q[j].z - q[i].z) + q[i].x) in = !in; if (in) return true; } return false; };
        auto& m = T.areas; std::vector<uint32_t> todo(m.indices.begin(), m.indices.end()), next, keep; std::map<std::pair<uint32_t, uint32_t>, uint32_t> mids;
        const auto mid = [&](uint32_t i, uint32_t j) { const auto k = std::minmax(i, j); if (auto it = mids.find(k); it != mids.end()) return it->second; const uint32_t at = (uint32_t)(m.positions.size() / 3); const auto mean = [&](auto& v, size_t w) { if (v.size() < at * w) return; for (size_t q = 0; q < w; q++) { const auto e = (v[i * w + q] + v[j * w + q]) / 2; v.push_back(e); } }; const bool two = !m.uvs2.empty(); mean(m.positions, 3); mean(m.normals, 3); mean(m.uvs, 2); mean(m.colors, 4); if (two) mean(m.uvs2, 2); mids[k] = at; return at; };
        for (int pass = 0; pass < 8 && !todo.empty(); pass++, todo.swap(next)) { next.clear(); for (size_t t = 0; t + 2 < todo.size(); t += 3) {
          const uint32_t A = todo[t], B = todo[t + 1], C = todo[t + 2]; const auto X = [&](uint32_t v) { return m.positions[v * 3]; }; const auto Z = [&](uint32_t v) { return m.positions[v * 3 + 2]; };
          const double x0 = std::min({X(A), X(B), X(C)}), x1 = std::max({X(A), X(B), X(C)}), z0 = std::min({Z(A), Z(B), Z(C)}), z1 = std::max({Z(A), Z(B), Z(C)}); bool near = false; for (const auto& b : box) if (b[0] < x1 && b[2] > x0 && b[1] < z1 && b[3] > z0) { near = true; break; }
          if (!near) { keep.insert(keep.end(), {A, B, C}); continue; }
          const double L = std::max({std::hypot(X(A) - X(B), Z(A) - Z(B)), std::hypot(X(B) - X(C), Z(B) - Z(C)), std::hypot(X(C) - X(A), Z(C) - Z(A))}); const int in = covered(X(A), Z(A)) + covered(X(B), Z(B)) + covered(X(C), Z(C)) + covered((X(A) + X(B) + X(C)) / 3, (Z(A) + Z(B) + Z(C)) / 3);
          if (L <= (in == 0 ? OPEN : RIM) || pass == 7) { if (in < 3) keep.insert(keep.end(), {A, B, C}); continue; }
          if (in == 4 && L <= OPEN) continue;
          const uint32_t ab = mid(A, B), bc = mid(B, C), ca = mid(C, A); next.insert(next.end(), {A, ab, ca, ab, B, bc, ca, bc, C, ab, bc, ca}); } }
        m.indices.assign(keep.begin(), keep.end());
      }
      // (port) gravel, lawn and bed lie 1.5 cm apart and each may leave the ground by 5 (ground_conform.hpp NEAR): laid over one another the gravel stood through the lawns in triangles. Each is cut out of what lies under it.
      struct Laid { Ring ring; int level; std::array<double, 4> box; }; std::vector<Laid> cutters;
      const auto levelOf = [](const GardenFlat& f) { return f.kind == "gravel" ? 0 : f.kind == "lawn" ? 1 : 2; };
      for (const GardenFlat& f : laid) if (Laid k{clipToBox(f.ring, bx0, bz0, bx0 + TILE, bz0 + TILE), levelOf(f), {INFINITY, INFINITY, -INFINITY, -INFINITY}}; k.ring.size() >= 3) { for (const auto& q : k.ring) k.box = {std::min(k.box[0], (double)q.x), std::min(k.box[1], (double)q.z), std::max(k.box[2], (double)q.x), std::max(k.box[3], (double)q.z)}; cutters.push_back(std::move(k)); }
      const auto closed = [](const Ring& r) { pc::Ring o; for (const auto& q : r) o.push_back({q.x, q.z}); o.push_back(o[0]); return o; };
      const auto visible = [&](const Laid& k) {   // -> outlines with their holes
        std::vector<pc::MultiPolygon> over; for (const Laid& o : cutters) if (o.level > k.level && o.box[0] < k.box[2] && o.box[2] > k.box[0] && o.box[1] < k.box[3] && o.box[3] > k.box[1]) over.push_back({{closed(o.ring)}});
        std::vector<std::vector<Ring>> out; if (over.empty()) { out.push_back({k.ring}); return out; }
        try { for (const pc::Polygon& poly : pc::difference(pc::MultiPolygon{{closed(k.ring)}}, over)) { std::vector<Ring> rs; for (const pc::Ring& r : poly) { Ring q; for (size_t i = 0; i + 1 < r.size(); i++) q.push_back({r[i][0], r[i][1]}); if (q.size() >= 3) rs.push_back(std::move(q)); } if (!rs.empty()) out.push_back(std::move(rs)); } }
        catch (const std::exception&) { out.assign(1, {k.ring}); }   // (a ring the cutter cannot take: laid whole, as before)
        return out;
      };
      for (const Laid& k : cutters) for (const auto& rings : visible(k))
        capPolygonWithHoles(T.areas, rings, k.level == 0 ? 0.03 : k.level == 1 ? 0.045 : 0.06, GARDEN_TINT(k.level == 0 ? "gravel" : k.level == 1 ? "lawn" : "bed"),
                            k.level == 1 && GRASS_DETAIL > 0 ? grassCode(GRASS_TYPE_manicured) : 0, 30, AREA_MAX_EDGE);
    }
  }
  // the paving landmarks asked for (`paveGround`), clipped to this tile, over every area
  for (const auto& g : c.pavedGrounds) {
    const double bx0 = ktx * TILE, bz0 = ktz * TILE;
    if (g.x1 < bx0 || g.x0 > bx0 + TILE || g.z1 < bz0 || g.z0 > bz0 + TILE) continue;
    const Ring gr = ringOfXZ_(g.ring);
    const Ring piece = clipToBox(gr, bx0, bz0, bx0 + TILE, bz0 + TILE);
    if (piece.size() < 3) continue;
    const size_t pb = T.areas.positions.size() / 3;
    double pz = plazaType(setts, gr);
    const int laid = pz != 0 ? setts::square(c, piece) : -1;
    if (laid >= 0) pz = PLAZA_TYPE_setts;
    capPolygonWithHoles(T.areas, {piece}, 0.035, *AREA_TINT("paved"), pz != 0 ? plazaCode(pz) : 0, 2.4, AREA_MAX_EDGE);
    if (pz != 0) layPlazaUvs(T.areas, pb, gr);
    if (pz == PLAZA_TYPE_setts && setts::ON) { for (size_t v = pb; v < T.areas.positions.size() / 3; v++) T.areas.colors[v * 4 + 2] = setts::code(laid >= 0 ? laid : 2); setts::nearUvs(T.areas, pb); }
  }
  // S3 (city.ts:4171): BAND 1, the rip-rap revetment along a mapped seawall, only in a tile that has SAND in it
  {
    bool armoured = false;
    for (const AreaIn& a : areasHere) if (a.kind == "sand") { armoured = true; break; }
    if (armoured && bankclose::RIPRAP) for (const auto& wall : revetments(c, k)) {
      shore::revetmentBand(wall, 0.025,
        [&](double x, double y, double z, const shore::C3& col) {
          const int i = (int)(T.areas.positions.size() / 3);
          T.areas.positions.push_back(x); T.areas.positions.push_back(y); T.areas.positions.push_back(z);
          T.areas.normals.push_back(0); T.areas.normals.push_back(1); T.areas.normals.push_back(0);
          T.areas.uvs.push_back(x / 2.4); T.areas.uvs.push_back(z / 2.4);
          T.areas.colors.push_back(col[0]); T.areas.colors.push_back(col[1]); T.areas.colors.push_back(col[2]); T.areas.colors.push_back(0);
          return i;
        },
        [&](int a, int b, int cc) { T.areas.indices.push_back(a); T.areas.indices.push_back(b); T.areas.indices.push_back(cc); });
    }
  }
}

// ---- finishing: the `areas | walks` loop, sand, paged squares (city.ts:4683-4746) ----
inline void finishAreaMeshes(City& c, TileBuild& T) {
  const std::string& k = T.k;
  for (int pass = 0; pass < 2; pass++) {
    MeshBuilder& builder = pass == 0 ? T.areas : T.walks;
    const char* name = pass == 0 ? "areas" : "walks";
    if (builder.indices.size() / 3 == 0 || c.off.count(name)) continue;
    refineAtWalls(builder, *c.terrain);
    { auto d = c.terrain->drapeSteps(builder.positions, pass == 0); while (d.step()) {} }
    liftOnLids(c, builder.positions);
    dropSteep(builder, pass == 1 ? STREET_LAYER_MAX_GRADE : OVERLAY_MAX_GRADE);
    T.push(std::string(name) + ":" + k, pass == 0 ? GROUP::areas : GROUP::walk, pass == 0 ? "facade:brutalist:ground" : "facade:brutalist:pavement", std::move(builder));
  }
  if (T.sandOut.indices.size() / 3 > 0 && !c.off.count("areas")) {
    refineAtWalls(T.sandOut, *c.terrain);
    { auto d = c.terrain->drapeSteps(T.sandOut.positions, true); while (d.step()) {} }
    dropSteep(T.sandOut);
    T.push("areas:sand:" + k, GROUP::areas, "road:sand:layer:beach", std::move(T.sandOut));
  }
  for (auto& kv : T.pagedOut) {
    MeshBuilder& b = kv.second;
    if (b.indices.size() / 3 == 0 || c.off.count("areas")) continue;
    refineAtWalls(b, *c.terrain);
    { auto d = c.terrain->drapeSteps(b.positions, true); while (d.step()) {} }
    dropSteep(b);
    T.push("areas:" + kv.first + ":" + k, GROUP::areas, "road:" + kv.first + ":layer:square-" + kv.first, std::move(b));
  }
}

// ---- water (city.ts:4904) ----
inline void finishWater(City& c, TileBuild& T) {
  if (T.water.indices.size() / 3 > 0 && !c.off.count("water")) T.push("water:" + T.k, GROUP::areas, "water", std::move(T.water));  // (not draped)
}

}  // namespace geo
