// city_roads.hpp — BUILDSTEPS-MAP job J2: City.buildSteps S4 ('ground edges': carriageways, pavements, kerbs, zebras, brick pavements, trails, the corridor),
// S5 ('pads': junction hulls, Paris damiers), S6 ('ground edges 2': markings), S7 (quay-wall foot paving, lid tops, corridor, trails finishing) and the
// road finishing of S8/S9 (markings mesh, road surfaces: refine, drape, drop steep, occluder drops, the depth-only road copies), city.ts 3889-4912.
// Same names and order as the TS; yields dropped. Depends on city_ground.hpp (J1: prologue, base, areas, lid helpers). Golden: tests/city_roads_test.cpp.
// (stallsIn + parking.hpp are here for the stall lines of S8; the stall CACHE and parkedNear are not.)
// TODO: lid tops (lidtop:*) have no golden in cite-mini (no lids) and their material name is a guess; trails likewise (no trails in cite-mini).
#pragma once
#include <atomic>
#include <functional>
#include <map>
#include "sea_rim.hpp"
#include "bank_close.hpp"
#include "ribbon.hpp"
#include "tune.hpp"
#include <regex>
#include "city_ground.hpp"
#include "parking.hpp"
#include "town.hpp"

namespace geo {

// ---- constants ----
inline const V3c PAVEMENT_{0.52, 0.51, 0.485};                       // city.ts:475
TUNE(double, BUMPS_DEEP, 0.60);                               // m: the bumped slabs at a crossing
inline const V3c YELLOW{0.72, 0.52, 0.10};                           // city.ts:432
TUNE(double, WALL_FOOT_PAVE, 2.5);                               // city.ts:7436
TUNE(bool, WT_OCCLUDE, true); constexpr double WT_OCC_SINK = 0.05, WT_OCC_GRADE = 1.0;  // city.ts:7365
TUNE(bool, WT_OCC_BANKS, true); TUNE(bool, WT_WALL_FACE_HIDE, true);        // city.ts:7362
TUNE(double, CLIFF_GRADE_FROM, 0.8); TUNE(double, CLIFF_GRADE_TO, 1.4); TUNE(double, CLIFF_GRADE_RUN, 0.8);  // road-material.ts:79
inline bool CLIFF_SURFACES(const std::string& s) { return s == "grass" || s == "dirt" || s == "sand"; }
TUNE(int, ROAD_DETAIL, 2);                                       // road-material.ts:123
inline double trailPad(const std::string& page) { return ROAD_DETAIL > 0 ? (page == "dirt" ? 0.18 : page == "gravel" ? 0.13 : page == "sand" ? 0.05 : 0.0) : 0.0; }  // :171 TRAIL_LOOK pad
inline bool trailDetail() { return ROAD_DETAIL > 0; }
TUNE(bool, BEACH_PATHS, true);
TUNE(double, BEACH_LEAST, 1500);   // m2: smaller sand is a playground's or a bunker, its paths keep their surface
inline std::string TRAIL_PAGE(const std::string& s) {                // city.ts:490
  static const std::map<std::string, std::string> T = {{"asphalt", "asphalt"}, {"concrete", "asphalt"}, {"dirt", "dirt"}, {"ground", "dirt"}, {"earth", "dirt"},
    {"compacted", "dirt"}, {"grass", "dirt"}, {"gravel", "gravel"}, {"fine_gravel", "gravel"}, {"pebblestone", "gravel"}, {"sand", "sand"}, {"wood", "wood"},
    {"woodchips", "dirt"}, {"unpaved", "dirt"}, {"paved", "asphalt"}, {"paving_stones", "cobblestone"}, {"sett", "cobblestone"}, {"cobblestone", "cobblestone"}, {"brick", "brick"}};
  auto it = T.find(s);
  return it == T.end() ? "asphalt" : it->second;
}

inline std::vector<CityPoint> pts2(const Flat& f) { return ringOf(f); }

// ---- City methods the sections read ----
// city.ts:3440 does the middle of this line lie on water (and not on an island in it)?
inline bool overWater(City& c, const std::vector<CityPoint>& pts) {
  if (!c.waterRingsSet) {
    for (const WaterBody& a : c.water) {
      City::WaterRingBox w;
      w.ring = unpackPoints(a.ring);
      w.x0 = INFINITY; w.x1 = -INFINITY; w.z0 = INFINITY; w.z1 = -INFINITY;
      for (const XZ& q : w.ring) { w.x0 = jsMin(w.x0, q.x); w.x1 = jsMax(w.x1, q.x); w.z0 = jsMin(w.z0, q.z); w.z1 = jsMax(w.z1, q.z); }
      for (const Flat& h : a.holes) w.holes.push_back(unpackPoints(h));
      c.waterRings.push_back(std::move(w));
    }
    c.waterRingsSet = true;
  }
  const CityPoint m = pointOn(pts, lengthOf(pts) / 2);
  for (const auto& w : c.waterRings) {
    if (!(m.x >= w.x0 && m.x <= w.x1 && m.z >= w.z0 && m.z <= w.z1 && insideEO(w.ring, m.x, m.z))) continue;
    bool inHole = false;
    for (const auto& h : w.holes) if (insideEO(h, m.x, m.z)) { inHole = true; break; }
    if (!inHole) return true;
  }
  return false;
}

// city.ts:3454 the nearest carriageway to a crossing
inline Carriageway widestNear(City& c, const std::vector<CityPoint>& pts) {
  const CityPoint mid = pts[pts.size() / 2];
  const auto [cx, cz] = City::tileOf(mid.x, mid.z);
  double best = 0;
  Carriageway r;
  auto meets = [&](const CityPoint& a, const CityPoint& b) -> bool {
    for (size_t j = 1; j < pts.size(); j++) {
      const CityPoint p = pts[j - 1], q = pts[j];
      if (pointToSegment(p, a, b) < 0.6 || pointToSegment(q, a, b) < 0.6 || pointToSegment(a, p, q) < 0.6 || pointToSegment(b, p, q) < 0.6) return true;
      const double d1 = (b.x - a.x) * (p.z - a.z) - (b.z - a.z) * (p.x - a.x), d2 = (b.x - a.x) * (q.z - a.z) - (b.z - a.z) * (q.x - a.x);
      const double d3 = (q.x - p.x) * (a.z - p.z) - (q.z - p.z) * (a.x - p.x), d4 = (q.x - p.x) * (b.z - p.z) - (q.z - p.z) * (b.x - p.x);
      if (d1 * d2 < 0 && d3 * d4 < 0) return true;
    }
    return false;
  };
  for (int pass = 0; pass < 2; pass++) {
    for (int dz = -1; dz <= 1; dz++)
      for (int dx = -1; dx <= 1; dx++) {
        const auto* l = c.edgesIn.find(City::key(cx + dx, cz + dz));
        if (!l) continue;
        for (const PackedEdge& e : *l) {
          if (e.foot) continue;
          const auto line = pts2(e.points);
          for (size_t i = 1; i < line.size(); i++) {
            if (pass == 0) { if (e.width > best && meets(line[i - 1], line[i])) { best = e.width; r.hasOn = true; r.a = line[i - 1]; r.b = line[i]; } }
            else if (pointToSegment(mid, line[i - 1], line[i]) < e.width * 0.75 + 2 && e.width > best) { best = e.width; r.hasOn = true; r.a = line[i - 1]; r.b = line[i]; }
          }
        }
      }
    if (pass == 0 && r.hasOn) { r.span = best + 0.4; return r; }
  }
  r.span = best > 0 ? best + 0.4 : 5.5;
  return r;
}

struct KerbRoad { double id; std::vector<CityPoint> pts; double h, x0, x1, z0, z1; };
// city.ts:3595 kerbTest (the near carriageways are made once per tile build, `roads`)
inline std::function<bool(double, double, double, double, double)> kerbTest(City& c, const std::vector<KerbRoad>& roads, const PackedEdge& e, const std::vector<CityPoint>& pts) {
  if (e.walk <= 0 || e.park || e.inSquare) return nullptr;
  double L = 0;
  for (size_t i = 1; i < pts.size(); i++) L += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
  const double s0 = c.cutback(e.a), s1 = L - c.cutback(e.b), h = e.width / 2, eid = e.id;
  return [&roads, s0, s1, h, eid](double x, double z, double ox, double oz, double s) -> bool {
    if (s < s0 || s > s1) return false;
    const CityPoint q{x + ox * (h + KERB_PROBE), z + oz * (h + KERB_PROBE)};
    for (const KerbRoad& r : roads) {
      if (r.id == eid || q.x < r.x0 || q.x > r.x1 || q.z < r.z0 || q.z > r.z1) continue;
      for (size_t i = 1; i < r.pts.size(); i++) if (pointToSegment(q, r.pts[i - 1], r.pts[i]) < r.h - KERB_INSIDE) return false;
    }
    return true;
  };
}

TUNE(bool, BAYS_BY_PIECE, true); TUNE(double, CROSS_LEAST, 12);   // m beyond the mouth an arm must have to get a crosswalk and a stop line of ours
struct KerbBay { double side; double s; std::vector<CityPoint> pts; };
// city.ts:2157 PARIS'S KERB BAYS
inline std::vector<KerbBay> kerbBays(City& c, const PackedEdge& e) {
  // BAYS_BY_PIECE false: the pieces of a street cut at tile edges all got the bays of whichever was built first, and their cars stood at the height of the other pieces' nearest end: a flat row in the air where the street dips (Quai de Bercy)
  // (the TS caches by e.id, empty results too, set BEFORE the early returns: a long way's later pieces get the first built piece's bays)
  auto& slot = c.bayCache[e.id][BAYS_BY_PIECE && e.points.size() > 1 ? std::array<double, 3>{e.points[0], e.points[1], (double)e.points.size()} : std::array<double, 3>{}];
  if (slot) return *std::static_pointer_cast<std::vector<KerbBay>>(slot);
  slot = std::make_shared<std::vector<KerbBay>>();
  auto& out = *std::static_pointer_cast<std::vector<KerbBay>>(slot);
  const bool downtown = c.profile->traits.downtownGrid; const int bayEdges = downtown && !e.foot && !e.bridge && !e.park && !e.tunnel ? town::bays(e.width, e.walk, e.oneway, e.kind, e.name ? *e.name : "", e.busSide, e.paint, c.profile->traffic.side) : 0;   // (port) San Francisco: town.hpp
  if ((c.profile->roads.paint != "fr" && !bayEdges) || e.foot || e.bridge || e.park || e.walk < 0.5) return out;
  static const std::set<std::string> KINDS{"residential", "tertiary", "secondary", "primary", "unclassified", "living_street"};
  if (!KINDS.count(e.kind)) return out;
  std::vector<double> sides = e.oneway ? (e.width >= 5.6 ? std::vector<double>{1} : std::vector<double>{}) : e.width >= 11.6 ? std::vector<double>{-1, 1} : std::vector<double>{};
  if (downtown) { sides.clear(); if (bayEdges & 1) sides.push_back(-1); if (bayEdges & 2) sides.push_back(1); }
  if (sides.empty()) return out;
  const auto pts = slice(pts2(e.points), c.cutback(e.a) + 6, c.cutback(e.b) + 6);
  if (pts.size() < 2) return out;
  const double total = lengthOf(pts);
  if (total < 10) return out;
  struct Near { double x, z, r; };
  std::vector<Near> near;
  const auto [tx, tz] = City::tileOf(pts[0].x, pts[0].z);
  for (int dz = -1; dz <= 1; dz++)
    for (int dx = -1; dx <= 1; dx++)
      if (const auto* l = c.pointsIn.find(City::key(tx + dx, tz + dz)))
        for (const PackedFurniture& f : *l) {
          const double r = f.kind == "busstop" ? (downtown ? (double)town::BAY_STOP : 12) : downtown && f.kind == "hydrant" ? (double)town::BAY_HYDRANT : f.kind == "bikeshare" ? 16 : f.kind == "motoparking" || f.kind == "bikeparking" ? 6 : 0;
          if (r != 0) near.push_back({f.x, f.z, r});
        }
  for (double side : sides) {
    if (e.busSide && (e.busSide & (side < 0 ? 1 : 2))) continue;
    for (double s = 0; s + 5 <= total; s += 5) {
      const LinePoint m = alongLine(pts, s + 2.5);
      const double off = side * (e.width / 2 - 1);
      const double x = m.x - m.uz * off, z = m.z + m.ux * off;
      bool hit = false;
      for (const Near& q : near) if (jsHypot({q.x - x, q.z - z}) < q.r) { hit = true; break; }
      if (hit) continue;
      out.push_back({side, s, pts});
    }
  }
  return out;
}


// ---- city.ts:2195 stallsIn: the stalls of the car parks (PackedArea `parking`) in one tile, and the kerb bays' cars ----
TUNE(double, COURT_STALL_CLEAR, 1.6); TUNE(double, PATH_STALL_CLEAR, 3.4); TUNE(double, BAY_JUNCTION_CLEAR, 2.5);  // city.ts:458-462
inline std::vector<Stall> stallsIn(City& c, const std::string& k) {
  std::vector<Stall> stalls;
  std::vector<const AreaIn*> lots;
  if (const auto* a = c.areasIn.find(k)) for (const AreaIn& q : *a) if (q.parking) lots.push_back(&q);
  const auto [tx, tz] = keyTile(k);
  if (!lots.empty()) {
    std::vector<const Flat*> near;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto* l = c.buildingsIn.find(City::key(tx + dx, tz + dz))) for (const PackedBuilding& b : *l) near.push_back(&b.ring);
    struct Way { bool foot; std::vector<CityPoint> pts; double half; };
    std::vector<Way> ways;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto* l = c.edgesIn.find(City::key(tx + dx, tz + dz)))
      for (const PackedEdge& e : *l) ways.push_back({e.foot, pts2(e.points), e.width / 2 + (e.foot ? PATH_STALL_CLEAR : jsMax(e.walk, 0.6))});
    auto onWay = [&](double x, double z) -> bool {
      for (const Way& w : ways)
        for (size_t i = 1; i < w.pts.size(); i++) {
          const CityPoint a = w.pts[i - 1], b = w.pts[i];
          const double dx = b.x - a.x, dz = b.z - a.z;
          const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1Eps(dx * dx + dz * dz)));
          if (jsHypot({a.x + dx * t - x, a.z + dz * t - z}) < w.half) return true;
        }
      return false;
    };
    std::vector<const PackedCourt*> courts;   // PORT-ONLY: nobody parks on a sports court (school yards are often both)
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto* l = c.courtsIn.find(City::key(tx + dx, tz + dz))) for (const PackedCourt& q : *l) courts.push_back(&q);
    auto onCourt = [&](double x, double z) -> bool { for (const PackedCourt* q : courts) { const double h = q->heading, dx = x - q->x, dz = z - q->z; if (std::fabs(dx * jsCos(h) + dz * jsSin(h)) < q->len / 2 + COURT_STALL_CLEAR && std::fabs(-dx * jsSin(h) + dz * jsCos(h)) < q->wid / 2 + COURT_STALL_CLEAR) return true; } return false; };
    auto blocked = [&](double x, double z) -> bool {
      if (COURT_STALL_CLEAR > 0 && onCourt(x, z)) return true;
      for (const Flat* r : near) if (pointInFlatRing(*r, x, z)) return true;
      return onWay(x, z);
    };
    const bool planted = c.profile->traits.gardenWalks;
    auto pathed = [&](const Flat& flat) -> bool {
      if (!planted) return false;
      for (const Way& w : ways) if (w.half > 0 && w.foot) for (const CityPoint& q : w.pts) if (pointInFlatRing(flat, q.x, q.z)) return true;
      return false;
    };
    for (const AreaIn* a : lots) {
      if (pathed(a->ring)) continue;
      auto st = layoutLot(ringOf(a->ring), blocked); for (Stall& s : st) share(s, c.profile->traffic.parked);
      stalls.insert(stalls.end(), st.begin(), st.end());
    }
  }
  struct Road { double id; std::vector<CityPoint> pts; double half; };
  std::vector<Road> roads;
  if (c.edgesIn.has(k)) for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto* l = c.edgesIn.find(City::key(tx + dx, tz + dz)))
    for (const PackedEdge& o : *l) if (!o.foot) roads.push_back({o.id, pts2(o.points), o.width / 2 + BAY_JUNCTION_CLEAR});
  auto inOther = [&](double id, double x, double z) -> bool {
    for (const Road& w : roads) {
      if (w.id == id) continue;
      for (size_t i = 1; i < w.pts.size(); i++) {
        const CityPoint a = w.pts[i - 1], cc = w.pts[i];
        const double dx = cc.x - a.x, dz = cc.z - a.z;
        const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1Eps(dx * dx + dz * dz)));
        if (jsHypot({a.x + dx * t - x, a.z + dz * t - z}) < w.half) return true;
      }
    }
    return false;
  };
  if (const auto* l = c.edgesIn.find(k))
    for (const PackedEdge& e : *l)
      for (const KerbBay& b : kerbBays(c, e)) {
        const LinePoint m = alongLine(b.pts, b.s + 2.5);
        const double off = b.side * (e.width / 2 - 1.05);
        const double id = (double)(uint32_t)(imul(e.id, 2654435761.0) ^ imul(jsRound(b.s) + (b.side > 0 ? 7919 : 0), 40503));
        const bool ahead = e.oneway || b.side * c.profile->traffic.side < 0;
        const double x = m.x - m.uz * off, z = m.z + m.ux * off;
        if (inOther(e.id, x, z)) continue;
        Stall st; st.x = x; st.z = z; st.heading = std::atan2(m.ux, m.uz) + (ahead ? 0 : JS_PI); st.ux = m.ux; st.uz = m.uz;
        st.occupied = std::fmod(id, 5) != 0; st.id = id; share(st, c.profile->traffic.parked); st.kerb = true; st.side = b.side; st.spare = e.width - (e.oneway ? 5.6 : 11.6);
        if (e.heights) {
          const auto y0 = heightOnEdge(e, m.x - m.ux * 2.5, m.z - m.uz * 2.5), y1 = heightOnEdge(e, m.x + m.ux * 2.5, m.z + m.uz * 2.5);
          if (y0 && y1) { st.y = (*y0 + *y1) / 2; st.grade = (*y1 - *y0) / 5; }
        }
        stalls.push_back(st);
      }
  return stalls;
}

// ---- the seams (city.ts:3917-3938) ----
struct SeamIds { std::set<double> side[4]; std::map<double, std::vector<const PackedEdge*>> of[4]; };
/** port only: metres of street the seams' clip would have left undrawn (tests/ground_scan.cpp) */
inline std::atomic<long> SEAM_HOLES{0};
/** port only: does the neighbour really draw what this piece has over the seam? A winding street comes back over the same seam somewhere else, and its piece here was cut off for that one (Dellbrook Avenue: 24 m of bare grass) */
inline bool seamCovered(const std::vector<const PackedEdge*>& there, const std::vector<CityPoint>& pts, const std::function<double(double, double)>& over) {
  double hole = 0; const double len = lengthOf(pts); for (double s = 1; s < len; s += 2) { const CityPoint m = pointOn(pts, s); if (over(m.x, m.z) < 1) continue; bool near = false; for (const PackedEdge* o : there) for (size_t i = 2; i + 1 < o->points.size() && !near; i += 2) { const double ax = o->points[i - 2], az = o->points[i - 1], ex = o->points[i] - ax, ez = o->points[i + 1] - az, L = ex * ex + ez * ez, t = L > 0 ? jsMax(0, jsMin(1, ((m.x - ax) * ex + (m.z - az) * ez) / L)) : 0; near = std::hypot(ax + ex * t - m.x, az + ez * t - m.z) < 1.5; } if (!near) hole += 2; }
  if (hole >= 4) SEAM_HOLES += (long)hole; return hole < 4;
}
inline SeamIds seamIdsOf(City& c, const TileBuild& T) {
  SeamIds S;
  static const int sides[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
  const double TILE = City::TILE;
  const double seamLine[4] = {T.tx * TILE, (T.tx + 1) * TILE, T.tz * TILE, (T.tz + 1) * TILE};
  for (int side = 0; side < 4; side++) {
    const int dx = sides[side][0], dz = sides[side][1];
    const double at = seamLine[side], sign = dx + dz;
    const bool onX = dx != 0;
    const auto* l = c.edgesIn.find(City::key(T.tx + dx, T.tz + dz));
    if (!l) continue;
    for (const PackedEdge& o : *l)
      for (size_t i = onX ? 0 : 1; i < o.points.size(); i += 2) if ((o.points[i] - at) * sign <= 0) { S.side[side].insert(o.id); S.of[side][o.id].push_back(&o); break; }
  }
  return S;
}
inline void seamClip(const TileBuild& T, const SeamIds& S, MeshBuilder& b, size_t from, double id, const std::vector<CityPoint>& pts) {
  if (!TILE_CLIP || b.indices.size() <= from) return;
  const double TILE = City::TILE, I = INFINITY; bool on[4]; const double line[4] = {T.tx * TILE, (T.tx + 1) * TILE, T.tz * TILE, (T.tz + 1) * TILE};
  for (int q = 0; q < 4; q++) { on[q] = S.side[q].count(id) > 0; if (on[q]) on[q] = seamCovered(S.of[q].at(id), pts, [&](double x, double z) { return ((q < 2 ? x : z) - line[q]) * (q & 1 ? 1 : -1); }); }
  const bool w = on[0], e2 = on[1], s = on[2], n = on[3]; if (!w && !e2 && !s && !n) return;
  clipMeshToRect(b, w ? T.tx * TILE : -I, s ? T.tz * TILE : -I, e2 ? (T.tx + 1) * TILE : I, n ? (T.tz + 1) * TILE : I, from);
}

// the section-wide state S4-S6 share (city.ts:4189-4239)
struct RoadCtx {
  std::set<double> lights;
  bool frenchMarks = false;
  std::vector<PackedFurniture> busStops;
  std::vector<KerbRoad> kerbRoads;
  SeamIds seams;
  struct Zebra { double x, z; CityPoint a, b; };
  std::vector<Zebra> zebras;
  struct Busway { std::optional<std::string> name; std::vector<CityPoint> pts; };
  std::vector<Busway> busways;
  struct Red { double id; std::optional<std::string> name; double width; std::vector<CityPoint> pts; };
  std::vector<Red> reds;
};

inline bool redUnderWider(const RoadCtx& X, const PackedEdge& e, const std::vector<CityPoint>& pts) {
  const CityPoint m = pts[pts.size() / 2];
  for (const auto& r : X.reds) {
    if (r.id == e.id || r.name != e.name || r.width < e.width) continue;
    if (r.width == e.width && r.id < e.id) continue;
    for (size_t i = 1; i < r.pts.size(); i++) {
      const CityPoint a = r.pts[i - 1], b = r.pts[i];
      const double dx = b.x - a.x, dz = b.z - a.z, l2 = dx * dx + dz * dz == 0 ? 1e-9 : dx * dx + dz * dz;
      const double t = jsMax(0, jsMin(1, ((m.x - a.x) * dx + (m.z - a.z) * dz) / l2));
      if (jsHypot({a.x + dx * t - m.x, a.z + dz * t - m.z}) < r.width / 2) return true;
    }
  }
  return false;
}
inline bool buswayBeside(const RoadCtx& X, const PackedEdge& e, const std::vector<CityPoint>& pts) {
  if (X.busways.empty()) return false;
  const CityPoint m = pts[pts.size() / 2];
  for (const auto& b : X.busways) {
    if (b.name != e.name) continue;
    for (const CityPoint& q : b.pts) if (jsHypot({q.x - m.x, q.z - m.z}) < e.width / 2 + 12) return true;
  }
  return false;
}

// ---- S4 (city.ts:4240-4407) ----
inline void buildGroundEdges(City& c, TileBuild& T, RoadCtx& X) {
  const std::string& k = T.k;
  const double TILE = City::TILE;
  const std::optional<profile::BrickStreets>& brick = c.profile->roads.brick;
  auto ground = [&](double x, double z) { return c.terrain->heightAt(x, z); };
  auto rawG = [&](double x, double z) { return c.terrain->rawHeightAt(x, z); };
  const std::string& crossings = c.profile->roads.crossings;
  for (const PackedEdge* ep : T.groundEdges) {
    const PackedEdge& e = *ep;
    const auto pts = pts2(e.points);
    if (pts.size() < 2) continue;
    bool beach = false;   // (port) a narrow foot way over a beach is trodden sand, whatever the map calls it: no asphalt line across the dunes
    if (BEACH_PATHS && e.foot && (e.kind == "footway" || e.kind == "path" || e.kind == "track") && e.surface != "wood") if (const auto* al = c.areasIn.find(k)) { const auto m = pointOn(pts, lengthOf(pts) / 2); for (const AreaIn& a : *al) if (a.kind == "sand" && ringArea(a.ring) > BEACH_LEAST && pointInFlatRing(a.ring, m.x, m.z)) { beach = true; break; } }
    if (!e.park && !e.inSquare && !beach) {  // (a foot way across a paved square is the square's own stone: park-area.ts squareWalks)
      const size_t i0 = T.corridor.indices.size();
      const V3c ped = e.foot ? setts::walk(c, e.surface, pointOn(pts, lengthOf(pts) / 2), PAVEMENT_) : PAVEMENT_;   // a cobbled lane without cars
      if (ribbon::ON) ribbon::strip(T.corridor, pts, e.width + 2 * e.walk + (e.foot ? 1 : 4.5), 0.15, ped, false, e.foot ? 0 : e.width / 2); else   // (port: ribbon.hpp)
      quadStrip(T.corridor, pts, e.width + 2 * e.walk + (e.foot ? 1 : 4.5), 0.15, ped, ground, false, e.foot ? 0 : e.width / 2);
      seamClip(T, X.seams, T.corridor, i0, e.id, pts);
    } else if (e.foot && e.kind != "steps" && !e.inSquare) {
      const bool stabilise = c.profile->surface.stabilisedPaths && (e.kind == "footway" || e.kind == "path" || e.kind == "pedestrian") && (e.surface == "gravel" || e.surface == "asphalt" || e.surface == "concrete");
      const std::string page = stabilise || beach ? "sand" : TRAIL_PAGE(e.surface);
      MeshBuilder& out = T.trails.getOrAdd(page);
      const double w = e.kind == "footway" || e.kind == "path" ? jsMin(e.width, 2.2) : e.width;
      const V3c tint = page == "asphalt" && w < e.width + 0.01 && e.kind != "pedestrian" ? V3c{0.68, 0.68, 0.66} : V3c{0.5, 0.5, 0.5};
      quadStrip(out, pts, w + 2 * trailPad(page), 0.15, tint, rawG, trailDetail());
    }
    // a brick street's pavements
    if (brick && !e.foot && e.walk > 0) {
      bool pick = false;
      const std::string nm = e.name ? *e.name : "";
      for (const std::string& n : brick->names) if (n == nm) { pick = true; break; }
      if (!pick && e.name && brick->share != 0 && std::fmod(hashName(*e.name), 100) < brick->share * 100) pick = true;
      if (pick) {
        const size_t i0 = T.corridor.indices.size();
        const auto& col = brick->colour;
        quadStrip(T.corridor, pts, e.width + 2 * e.walk + 1.5, 0.1505, V3c{col[0], col[1], col[2]});
        seamClip(T, X.seams, T.corridor, i0, e.id, pts);
      }
    }
    if (e.foot) {
      if (overWater(c, pts)) quadStrip(T.walks, pts, e.width, 0.15, PAVEMENT_);
      if (e.crossing) {
        if (crossings == "none") continue;
        const Carriageway road = widestNear(c, pts);
        const auto inner = onCarriageway(pts, road);
        if (inner.size() >= 2) {
          const CityPoint cm{(inner[0].x + inner.back().x) / 2, (inner[0].z + inner.back().z) / 2};
          if (City::key(std::floor(cm.x / TILE), std::floor(cm.z / TILE)) != k) continue;
          const CityPoint a0 = inner[0], a1 = inner.back();
          auto segD = [](const CityPoint& p, const CityPoint& s0, const CityPoint& s1) {
            const double dx = s1.x - s0.x, dz = s1.z - s0.z;
            const double d2 = dx * dx + dz * dz;
            const double t = jsMax(0, jsMin(1, ((p.x - s0.x) * dx + (p.z - s0.z) * dz) / (d2 == 0 ? 1e-9 : d2)));
            return jsHypot({s0.x + dx * t - p.x, s0.z + dz * t - p.z});
          };
          auto same = [&](const RoadCtx::Zebra& q) -> bool {
            if (jsHypot({q.x - cm.x, q.z - cm.z}) < 3.5) return true;
            const double ux = a1.x - a0.x, uz = a1.z - a0.z, vx = q.b.x - q.a.x, vz = q.b.z - q.a.z;
            const double den = jsHypot({ux, uz}) * jsHypot({vx, vz});
            const double cos = std::fabs(ux * vx + uz * vz) / (den == 0 ? 1 : den);
            return cos > 0.7 && jsMin(jsMin(segD(a0, q.a, q.b), segD(a1, q.a, q.b)), jsMin(segD(cm, q.a, q.b), segD({q.x, q.z}, a0, a1))) < 2;
          };
          bool dup = false;
          for (const auto& q : X.zebras) if (same(q)) { dup = true; break; }
          if (dup) continue;
          X.zebras.push_back({cm.x, cm.z, a0, a1});
          if (setts::ON) {   // bumps for the blind where the crossing meets the pavement, both ends
            const double L = jsOr1(jsHypot({a1.x - a0.x, a1.z - a0.z})), ux = (a1.x - a0.x) / L, uz = (a1.z - a0.z) / L, half = jsMax(0.8, jsMin(3.2, e.width) / 2); const V3c dots = X.frenchMarks ? V3c{0.70, 0.69, 0.66} : V3c{0.72, 0.56, 0.12};
            for (int s : {-1, 1}) { const CityPoint p = s < 0 ? a0 : a1; const double d0 = s * 0.12, d1 = s * (0.12 + BUMPS_DEEP); const auto at = [&](double d, double o) { return V3{p.x + ux * d - uz * o, 0.064, p.z + uz * d + ux * o}; };
              const bool turn = s < 0; const V3 A = at(d0, -half), B = at(d1, -half), C = at(d1, half), D = at(d0, half); const V2 a{-half, 0}, b{-half, BUMPS_DEEP}, cc_{half, BUMPS_DEEP}, d{half, 0};
              if (turn) T.markings.quad({A, D, C, B}, {0, 1, 0}, {a, d, cc_, b}, dots, 20); else T.markings.quad({A, B, C, D}, {0, 1, 0}, {a, b, cc_, d}, dots, 20); }
          }
        }
        if (inner.size() >= 2) {
          const CityPoint mid = inner[inner.size() / 2];
          bool rainbow = false;
          for (const auto& r : c.rainbowSpots) if (jsHypot({mid.x - r.x, mid.z - r.z}) < r.radius) { rainbow = true; break; }
          if (rainbow) {
            const double W = jsMax(3, jsMin(4.5, e.width));
            const auto& R = RAINBOW();
            for (size_t q = 0; q < R.size(); q++) dashedLine(T.markings, inner, ((double)q - 2.5) * (W / 6), 0.064, W / 6 + 0.01, 1, 1, R[q]);
            continue;
          }
          town::note(town::CROSS, inner);
          if (crossings == "bands") zebra(T.markings, inner, jsMax(3, jsMin(5, e.width + 1)), 0.5, 0.8);
          else if (crossings == "continental") zebra(T.markings, inner, jsMax(3, jsMin(4.5, e.width)), 0.6, 0.6);
          else zebra(T.markings, inner, jsMax(2.2, jsMin(4, e.width)));
        }
      }
      continue;
    }
    // a striped street
    const RoadCtx::Zebra* unused = nullptr; (void)unused;
    const City::StripedStretch* stripe = nullptr;
    for (const auto& ls : c.stripedStretches) {
      if (!e.name || *e.name != ls.street) continue;
      const CityPoint m = pts[pts.size() / 2];
      const double dx = ls.b.x - ls.a.x, dz = ls.b.z - ls.a.z, LL = jsOr1(jsHypot({dx, dz}));
      const double t = ((m.x - ls.a.x) * dx + (m.z - ls.a.z) * dz) / (LL * LL);
      if (t >= 0 && t <= 1 && std::fabs((m.x - ls.a.x) * dz - (m.z - ls.a.z) * dx) / LL < 15) { stripe = &ls; break; }
    }
    const std::string drawn = stripe ? "cobblestone" : drawnSurface(e);
    MeshBuilder& out = T.roads.getOrAdd(drawn);
    const size_t i0 = out.indices.size();
    V3c grey{0.5, 0.5, 0.5}; if (drawn == "cobblestone" && setts::ON) { const CityPoint m = pointOn(pts, lengthOf(pts) / 2); grey[2] = setts::code(setts::street(c, m.x, m.z)); }
    if (ribbon::ON) ribbon::strip(out, pts, e.width, 0.05, grey, true, std::nullopt, kerbTest(c, X.kerbRoads, e, pts)); else
    quadStrip(out, pts, e.width, 0.05, grey, nullptr, true, std::nullopt, kerbTest(c, X.kerbRoads, e, pts));
    seamClip(T, X.seams, out, i0, e.id, pts);
    if (stripe && e.width > stripe->cobbles + 2) {
      const double side = (e.width - stripe->cobbles) / 2, off = stripe->cobbles / 2 + side / 2;
      for (double o : {-off, off}) {
        dashedLine(T.markings, pts, o, 0.056, side, 1, 1, V3c{0.33, 0.325, 0.31});
        dashedLine(T.markings, pts, o, 0.057, side, 1.5, 3, V3c{0.23, 0.225, 0.215});
      }
    }
    // the kerb, cut back from each junction
    if (e.walk > 0) {
      const auto trimmed = slice(pts, c.cutback(e.a), c.cutback(e.b));
      if (trimmed.size() >= 2) kerbStrip(T.walks, trimmed, e.width, 0.05, 0.15);
    }
  }
}

// ---- S5 (city.ts:4408-4463) ----
inline void buildPads(City& c, TileBuild& T, RoadCtx& X) {
  for (double id : T.pads) {
    const Junction* np = c.nodes.find(id);
    if (!np || np->arms.size() < 2) continue;
    const Junction& n = *np;
    std::vector<const Arm*> driving;
    for (const Arm& a : n.arms) if (!a.foot && a.half >= 3) driving.push_back(&a);
    if (X.frenchMarks && X.lights.count(id) && driving.size() >= 4) {
      const Arm* main = driving[0];
      for (size_t i = 1; i < driving.size(); i++) if (driving[i]->half > main->half) main = driving[i];
      double mn = INFINITY;
      for (const Arm* a : driving) mn = jsMin(mn, a->half);
      const double R = jsMax(2.5, jsMin(6, mn * 0.9));
      const double ux = main->ux, uz = main->uz, vx = -uz, vz = ux;
      const int N = (int)std::floor(R);
      for (int i = -N; i < N; i++)
        for (int j = -N; j < N; j++) {
          if ((i + j) % 2 != 0) continue;
          auto cc = [&](double a, double b) { return V3{n.at.x + ux * a + vx * b, 0.064, n.at.z + uz * a + vz * b}; };
          T.markings.quad({cc(i, j), cc(i + 1, j), cc(i + 1, j + 1), cc(i, j + 1)}, {0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, V3c{0.86, 0.85, 0.79}, 0);
        }
    }
    auto toJ = [](const std::vector<const Arm*>& v) { std::vector<JunctionArm> o; for (const Arm* a : v) o.push_back({a->ux, a->uz, a->half, a->foot, a->surface, a->raised, a->edgeId}); return o; };
    std::vector<const Arm*> all, drive;
    for (const Arm& a : n.arms) { all.push_back(&a); if (!a.foot) drive.push_back(&a); }
    if (!n.park) {
      int laid = 0; for (const Arm* a : all) if (a->foot && a->surface == "cobblestone") laid++;   // where cobbled lanes meet, the stones go on
      capPolygon(T.corridor, junctionHull(toJ(all), {n.at.x, n.at.z}, n.walk + 3), 0.15, drive.size() < 2 && laid * 2 > (int)(all.size() - drive.size()) ? setts::walk(c, "cobblestone", {n.at.x, n.at.z}, PAVEMENT_) : PAVEMENT_, -0.75, 2.4);
    }
    if (drive.size() < 2) continue;
    if (drive.size() == 2 && n.edges <= 2) {
      const double dot = drive[0]->ux * -drive[1]->ux + drive[0]->uz * -drive[1]->uz;
      if (dot > 0.9) continue;
    }
    std::vector<std::pair<std::string, int>> tally;
    for (const Arm* a : drive) {
      const std::string sf = a->surface == "concrete" ? "asphalt" : a->surface;
      bool f = false;
      for (auto& kv : tally) if (kv.first == sf) { kv.second++; f = true; }
      if (!f) tally.push_back({sf, 1});
    }
    std::stable_sort(tally.begin(), tally.end(), [](const auto& x, const auto& y) { return y.second < x.second; });
    MeshBuilder& out = T.roads.getOrAdd(tally[0].first);
    capPolygon(out, junctionHull(toJ(drive), {n.at.x, n.at.z}, 0), 0.05, V3c{0.5, 0.5, tally[0].first == "cobblestone" && setts::ON ? setts::code(setts::street(c, n.at.x, n.at.z)) : 0.5}, 0, 1);
  }
}

// paint knows the street under it (shaders/road-paint.gdshaderinc): each mark gets the street's own metres across and along as its uv, and as its alpha 1 + the kind of setts, or on tar less the street's half-width (wheels wear it
// in their tracks). Narrow lines on tar keep theirs: 0 .. 1 from edge to edge. An alpha of 20: the bumped slabs for the blind.
inline void paintOnSetts(City& c, TileBuild& T) {
  if (!setts::ON) return; MeshBuilder& m = T.markings; const size_t quads = m.positions.size() / 12; if (m.positions.size() % 12 != 0) return;
  for (const PackedEdge* ep : T.groundEdges) {
    const PackedEdge& e = *ep; if (e.foot) continue; const bool stones = drawnSurface(e) == "cobblestone";
    const auto pts = pts2(e.points); if (pts.size() < 2) continue; const double h = e.width / 2; double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9; for (const CityPoint& p : pts) { x0 = jsMin(x0, p.x - h); x1 = jsMax(x1, p.x + h); z0 = jsMin(z0, p.z - h); z1 = jsMax(z1, p.z + h); }
    const CityPoint mid = pointOn(pts, lengthOf(pts) / 2); const double kind = stones ? 1 + setts::street(c, mid.x, mid.z) : -h;
    for (size_t q = 0; q < quads; q++) {
      const double mx = (m.positions[q * 12] + m.positions[q * 12 + 6]) / 2, mz = (m.positions[q * 12 + 2] + m.positions[q * 12 + 8]) / 2; if (mx < x0 || mx > x1 || mz < z0 || mz > z1 || std::fabs(m.colors[q * 16 + 3]) > 0.2) continue;   // (marked already; San Francisco's lanes, words and stop lines keep their own marks: as a wide mark on tar they wore off in big flakes)
      if (!stones) { const double w0 = std::hypot(m.positions[q * 12] - m.positions[q * 12 + 3], m.positions[q * 12 + 2] - m.positions[q * 12 + 5]), w1 = std::hypot(m.positions[q * 12 + 3] - m.positions[q * 12 + 6], m.positions[q * 12 + 5] - m.positions[q * 12 + 8]); if (jsMin(w0, w1) < 0.38) continue; }
      double run = 0, best = h, at = 0; size_t seg = 0; for (size_t i = 1; i < pts.size(); i++) { const double dx = pts[i].x - pts[i - 1].x, dz = pts[i].z - pts[i - 1].z, L = std::hypot(dx, dz); if (L < 1e-6) continue; const double t = std::clamp(((mx - pts[i - 1].x) * dx + (mz - pts[i - 1].z) * dz) / (L * L), 0.0, 1.0), d = std::hypot(mx - pts[i - 1].x - dx * t, mz - pts[i - 1].z - dz * t); if (d < best) { best = d; seg = i; at = run; } run += L; }
      if (seg == 0) continue; const CityPoint a = pts[seg - 1], b = pts[seg]; const double L = std::hypot(b.x - a.x, b.z - a.z), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
      for (int k = 0; k < 4; k++) { const size_t v = q * 4 + (size_t)k; const double px = m.positions[v * 3] - a.x, pz = m.positions[v * 3 + 2] - a.z; m.uvs[v * 2] = -px * uz + pz * ux; m.uvs[v * 2 + 1] = at + px * ux + pz * uz; m.colors[v * 4 + 3] = kind; }
    }
  }
}

// ---- PORT-ONLY: San Francisco's lines (town.hpp): lane lines where the traffic's lanes meet (sim/traffic.hpp slotsOf: the same numbers), marks between the parked cars, at the lights a stop line and, where the map has none, a crosswalk ----
inline void offsetNote(int k, const std::vector<CityPoint>& pts, double off) { if (!town::counting()) return; std::vector<CityPoint> q; for (size_t i = 0; i < pts.size(); i++) { const CityPoint a = pts[i ? i - 1 : 0], b = pts[i ? i : 1]; const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z})); q.push_back({pts[i].x - (b.z - a.z) / L * off, pts[i].z + (b.x - a.x) / L * off}); } town::note(k, q); }
inline void townLines(City& c, TileBuild& T, const PackedEdge& e, const std::vector<CityPoint>& pts, int bays) {
  const double D = c.profile->traffic.side;   // traffic/side.hpp; lines are laid at metres to the LEFT: the own lane is at -LANE * D
  const int FAR_BAY = D > 0 ? 2 : 1;          // the kerb across from the one kept to
  const double w = e.width, LANE = jsMin(2.6, w * 0.24), WIDE = 3.3;   // traffic.hpp laneOf, free_watch.hpp SLOT_WIDE
  if (e.oneway && w >= 8.5) { const int n = (int)std::floor((LANE + w / 2 - 2.1 - (bays & FAR_BAY ? (double)town::BAY_DEEP : 0)) / WIDE); for (int i = 0; i < n; i++) { const double off = D * (-LANE + WIDE / 2 + WIDE * i); dashedLine(T.markings, pts, off, 0.063, town::LINE_W, town::LANE_ON, town::LANE_EVERY); offsetNote(town::LANE, pts, off); }
    const double off = -LANE + WIDE / 2; if (n <= 0 && w / 2 - (bays & FAR_BAY ? (double)town::BAY_DEEP : 0) - off >= town::LANE_LEAST) { dashedLine(T.markings, pts, D * off, 0.063, town::LINE_W, town::LANE_ON, town::LANE_EVERY); offsetNote(town::LANE, pts, off); } }   // 9 m with cars at the left kerb: two lanes, the left one narrow (the traffic keeps to the right one)
  for (const KerbBay& b : kerbBays(c, e)) {
    const double in = b.side * (w / 2 - town::BAY_DEEP); town::note(town::PARK, std::vector<CityPoint>{{alongLine(b.pts, b.s).x, alongLine(b.pts, b.s).z}, {alongLine(b.pts, b.s + 2).x, alongLine(b.pts, b.s + 2).z}});
    const auto bar = [&](double s0, double s1, double o0, double o1) { const LinePoint m = alongLine(b.pts, s0), n = alongLine(b.pts, s1); const double a = jsMin(o0, o1), z = jsMax(o0, o1); const auto at = [&](const LinePoint& q, double o) { return V3{q.x - q.uz * o, 0.064, q.z + q.ux * o}; }; T.markings.quad({at(m, a), at(n, a), at(n, z), at(m, z)}, {0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, V3c{0.86, 0.85, 0.79}, 0); };
    for (double s : {b.s, b.s + town::BAY_LONG - 0.1}) { bar(s, s + 0.1, in, in + b.side * 0.9); bar(jsMax(0, s - 0.35), s + 0.45, in, in - b.side * 0.1); }   // the T between two meters
  }
}
// The map cuts a street in two at every crosswalk, driveway and split: an arm is followed through such nodes to the next true junction, and only there do the lines stop.
struct TownNet { std::unordered_map<double, std::vector<const PackedEdge*>> at; std::vector<const PackedEdge*> cross; };
inline bool townDrives(const PackedEdge& e) { return !e.foot && e.width >= 5.4 && e.kind != "service" && e.kind != "track"; }
inline TownNet townNet(const TileBuild& T) { TownNet n; for (const PackedEdge* e : T.aroundEdges) { if (e->crossing) n.cross.push_back(e); n.at[e->a].push_back(e); if (e->b != e->a) n.at[e->b].push_back(e); } return n; }
inline std::vector<const PackedEdge*> townArms(const TownNet& N, double id) { std::vector<const PackedEdge*> v; if (const auto i = N.at.find(id); i != N.at.end()) for (const PackedEdge* e : i->second) if (townDrives(*e)) v.push_back(e); return v; }
struct TownArm { std::vector<CityPoint> pts; double half = 0, cross = 0, wide = 0, stop = 0; bool mapped = false, room = false; };   // pts: from the junction outwards; m along it: the crosswalk's middle, where the stop line begins
inline TownArm townArm(City& c, const TownNet& N, double id, const PackedEdge& first) {
  TownArm A; A.half = first.width / 2; const double R = c.cutback(id); const PackedEdge* e = &first; double node = id, len = 0;
  for (int hop = 0; hop < 12; hop++) {
    auto q = pts2(e->points); if (e->a != node) std::reverse(q.begin(), q.end()); if (q.size() < 2) break; if (!A.pts.empty()) q.erase(q.begin()); A.pts.insert(A.pts.end(), q.begin(), q.end()); len = lengthOf(A.pts);
    node = e->a == node ? e->b : e->a; if (len > R + town::ARM_FAR) break; const auto next = townArms(N, node); if (next.size() != 2) break; e = next[0] == e ? next[1] : next[0];
  }
  double best = INFINITY, run = 0; for (size_t i = 1; i < A.pts.size() && run < R + town::CROSS_SEEK; i++) { const CityPoint a = A.pts[i - 1], b = A.pts[i]; const double L = std::hypot(b.x - a.x, b.z - a.z); if (L < 1e-6) continue; const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
    for (const PackedEdge* x : N.cross) { const auto& p = x->points; for (size_t k = 2; k + 1 < p.size(); k += 2) {   // where a mapped crossing cuts the arm's middle, or ends on it
      const double ax = p[k - 2] - a.x, az = p[k - 1] - a.z, bx = p[k] - a.x, bz = p[k + 1] - a.z, sa = -ax * uz + az * ux, sb = -bx * uz + bz * ux; if ((sa > 0.3 && sb > 0.3) || (sa < -0.3 && sb < -0.3) || std::fabs(sa - sb) < 0.5) continue;
      const double t = std::clamp(sa / (sa - sb), 0.0, 1.0), d = (ax + (bx - ax) * t) * ux + (az + (bz - az) * t) * uz; if (d > -0.3 && d < L + 0.3 && run + d > 0.5 && run + d < R + town::CROSS_SEEK) best = jsMin(best, run + d); } }
    run += L; }
  A.mapped = best < INFINITY; A.wide = A.mapped ? 3.0 : (double)town::CROSS_WIDE; A.cross = A.mapped ? best : R + town::CROSS_OUT + town::CROSS_WIDE / 2; A.stop = A.cross + A.wide / 2 + town::STOP_GAP; A.room = len >= R + CROSS_LEAST && A.stop + town::STOP_W < len - 3; return A;
}
/** 1 lights, 2 stop signs on every arm, 3 stop signs on the lesser arms (city_state.hpp lightsIn, sim/signals.hpp control: the same rules, the same for each tile that looks), 0 neither */
inline int townControl(City& c, const TownNet& N, const RoadCtx& X, double id) {
  if (X.lights.count(id)) return 1; const Junction* n = c.nodes.find(id); if (!n || n->park) return 0; int three = 0; for (const Arm& a : n->arms) if (!a.foot && a.half >= 3) three++; if (three >= 3 && n->walk >= 1.2) return 1;
  const auto v = townArms(N, id); if (v.size() < 3) return 0; for (double l : X.lights) if (const Junction* o = c.nodes.find(l)) if (std::hypot(o->at.x - n->at.x, o->at.z - n->at.z) < town::LIT_NEAR) return 0; std::vector<double> w; for (const PackedEdge* e : v) w.push_back(e->width); std::sort(w.rbegin(), w.rend()); return w[1] >= w[2] * 1.35 ? 3 : 2;
}
/** how far from its end a street's lines stop: at the stop line; nowhere where the map only cut the street in two */
inline double townCut(City& c, const TownNet& N, const RoadCtx& X, double id, const PackedEdge& e) {
  const auto v = townArms(N, id); if (v.size() == 2) { for (const PackedEdge* x : N.at.at(id)) if (x->crossing) return 1.5 + town::STOP_GAP + town::STOP_W; return 0; }
  const double plain = c.cutback(id) + 2.5; if (v.size() < 3 || !townDrives(e)) return plain; const int k = townControl(c, N, X, id); if (!k) return plain; const TownArm A = townArm(c, N, id, e); return A.room && (A.mapped || X.lights.count(id)) ? jsMax(plain, A.stop + town::STOP_W) : plain;
}
/** a red or green lane; San Francisco's knows its measures: uv = metres from its left edge and along, vertex alpha = 0.30 + its width / 100 (shaders/road-paint: even, faded, darker under the wheels). Elsewhere as it was */
inline void townLane(TileBuild& T, const std::vector<CityPoint>& pts, double offset, double y, double width, const V3c& colour, bool slots) {
  MeshBuilder& m = T.markings; const size_t n0 = m.positions.size() / 3; dashedLine(m, pts, offset, y, width, 1, 1, colour); if (!slots || pts.empty()) return;
  const size_t strips = (size_t)jsMax(1, std::ceil(width / 1.2)); double along = std::fmod(std::fabs(pts[0].x * 7.3 + pts[0].z * 3.1), 400), len = 0;
  for (size_t v = n0, q = 0; v + 3 < m.positions.size() / 3; v += 4, q++) { const size_t k = q % strips; if (k == 0) { along += len; len = std::hypot(m.positions[(v + 2) * 3] - m.positions[(v + 1) * 3], m.positions[(v + 2) * 3 + 2] - m.positions[(v + 1) * 3 + 2]); }
    for (int i = 0; i < 4; i++) { m.uvs[(v + i) * 2] = width * (double)(k + (i == 0 || i == 3 ? 1 : 0)) / (double)strips; m.uvs[(v + i) * 2 + 1] = along + (i >= 2 ? len : 0); m.colors[(v + i) * 4 + 3] = 0.30 + jsMin(width, 9) / 100; } }
}
inline void townStopWord(TileBuild& T, const std::vector<CityPoint>& pts, double s, double left) {   // STOP, read by who drives towards the junction: its foot is the far end, its right the arm's left
  static const double G[4][5][4] = {{{0, 0, 1, .14}, {.72, .14, 1, .43}, {0, .43, 1, .57}, {0, .57, .28, .86}, {0, .86, 1, 1}}, {{.36, 0, .64, .86}, {0, .86, 1, 1}, {}, {}, {}}, {{0, 0, 1, .14}, {0, .14, .28, .86}, {.72, .14, 1, .86}, {0, .86, 1, 1}, {}}, {{0, 0, .28, 1}, {.28, .43, 1, .57}, {.72, .57, 1, .86}, {.28, .86, 1, 1}, {}}};
  if (town::counting()) { const LinePoint p = alongLine(pts, s + town::WORD_H); std::fprintf(stderr, "STOPWORD %s %.1f,%.1f from %.2f,%.2f left %.1f\n", T.k.c_str(), p.x, p.z, p.ux, p.uz, left); }
  const double W = town::WORD_W, H = town::WORD_H, lw = W / 4 * 0.74; const auto at = [&](double x, double y) { const LinePoint p = alongLine(pts, s + H * (1 - y)); const double l = left - W / 2 + x; return V3{p.x - p.uz * l, 0.064, p.z + p.ux * l}; };
  for (int i = 0; i < 4; i++) for (const auto& r : G[i]) if (r[2] > 0) { const double x0 = i * W / 4 + r[0] * lw, x1 = i * W / 4 + r[2] * lw; T.markings.quad({at(x0, r[3]), at(x0, r[1]), at(x1, r[1]), at(x1, r[3])}, {0, 1, 0}, {V2{0, 0}, V2{0, 1}, V2{1, 1}, V2{1, 0}}, V3c{0.88, 0.87, 0.82}, 0.28); }
}
inline void townJunctions(City& c, TileBuild& T, RoadCtx& X, const TownNet& N, const std::string& crossings) {
  const auto* ids = c.nodesIn.find(T.k); if (!ids) return;
  for (double id : *ids) {
    const Junction* n = c.nodes.find(id); if (!n || n->park) continue; const auto arms = townArms(N, id); const bool lit = X.lights.count(id) > 0; if (arms.size() < (lit ? 2 : 3)) continue; const int kind = townControl(c, N, X, id); if (!kind) continue;
    std::vector<double> ws; for (const PackedEdge* e : arms) ws.push_back(e->width); std::sort(ws.rbegin(), ws.rend());
    for (const PackedEdge* me : arms) {
      if (me->bridge || me->tunnel || me->a == me->b || c.raisedIds.has(me->id)) continue; const TownArm A = townArm(c, N, id, *me); if (!A.room) continue;
      const auto at = [&](double along, double left) { const LinePoint p = alongLine(A.pts, along); return CityPoint{p.x - p.uz * left, p.z + p.ux * left}; };
      if (lit && !A.mapped && crossings != "none" && n->walk >= 0.5) { const std::vector<CityPoint> q{at(A.cross, -A.half + 0.3), at(A.cross, A.half - 0.3)}; zebra(T.markings, q, town::CROSS_WIDE, 0.6, 0.6); town::note(town::CROSS, q); }
      if ((me->oneway && me->b != id) || (kind == 3 && me->width >= ws[1])) continue;
      const double s0 = A.mapped || lit ? A.stop : c.cutback(id) + town::STOP_GAP, s1 = s0 + town::STOP_W, D = c.profile->traffic.side; double l0 = me->oneway ? -A.half + 0.4 : 0.25, l1 = A.half - 0.4;   // who comes in keeps right: seen from the junction that is the left of the arm (D < 0: mirrored)
      const auto v = [&](double al, double le) { const CityPoint q = at(al, le); return V3{q.x, 0.064, q.z}; }; if (D < 0) std::swap(l0, l1), l0 = -l0, l1 = -l1; T.markings.quad({v(s0, l0), v(s1, l0), v(s1, l1), v(s0, l1)}, {0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, V3c{0.88, 0.87, 0.82}, 0.28);
      town::note(town::STOP, std::vector<CityPoint>{at(s0, (l0 + l1) / 2)});
      if (kind >= 2 && lengthOf(A.pts) > s1 + town::WORD_GAP + town::WORD_H + 2) townStopWord(T, A.pts, s1 + town::WORD_GAP, D * (me->oneway ? (me->width >= 8.5 ? jsMin(2.6, me->width * 0.24) : 0) : jsMin((A.half - 0.4) / 2 + 0.12, 1.7)));   // (one-way with a lane line: in the right lane, not across the line)
    }
  }
}
// ---- S6 (city.ts:4464-4573) ----
inline void buildMarkings(City& c, TileBuild& T, RoadCtx& X) {
  const std::string& centreLine = c.profile->roads.centreLine; const bool town_ = c.profile->traits.downtownGrid && town::on();
  const TownNet net = town_ ? townNet(T) : TownNet{}; if (town_) townJunctions(c, T, X, net, c.profile->roads.crossings);
  for (const PackedEdge* ep : T.groundEdges) {
    const PackedEdge& e = *ep;
    if (e.foot || (e.width < 5.4 && !(e.paint && e.kind == "busway"))) continue;
    const auto full = pts2(e.points);
    const auto pts = town_ ? slice(full, townCut(c, net, X, e.a, e), townCut(c, net, X, e.b, e)) : slice(full, c.cutback(e.a) + 2.5, c.cutback(e.b) + 2.5);
    const auto paintPts = e.paint ? slice(full, 3, 3) : std::vector<CityPoint>{};
    if (e.paint && (e.paint & 1) && e.kind == "busway" && paintPts.size() >= 2) townLane(T, paintPts, 0, 0.058, e.width + 0.2, BUS_RED, town_);
    if (e.paint && e.width >= 5 && paintPts.size() >= 2) {
      if ((e.paint & 1) && !buswayBeside(X, e, paintPts) && !redUnderWider(X, e, paintPts)) {
        const double W = jsMin(3.4, e.width / 2 - 0.5);
        if (e.oneway) townLane(T, paintPts, c.profile->traffic.side * (e.width / 2 - 0.4 - W / 2), 0.058, W, BUS_RED, town_);
        else townLane(T, paintPts, 0, 0.058, jsMin(6.6, e.width - 4), BUS_RED, town_);
      }
      if (e.paint & 2) {
        const double W = 1.7;
        for (double side : e.oneway ? std::vector<double>{-c.profile->traffic.side} : std::vector<double>{-1, 1}) townLane(T, paintPts, side * (e.width / 2 - 0.3 - W / 2), 0.0585, W, BIKE_GREEN, town_);
      }
    }
    if (e.width < 5.4) continue;
    if (pts.size() < 2 || lengthOf(pts) < (town_ ? 2 : 6)) continue;
    const bool parkLane = e.park && e.width < 9;
    if (!parkLane) {
      if (centreLine == "doubleYellow") {
        const bool trackStreet = e.name && (*e.name == "Market Street" || *e.name == "The Embarcadero");
        const bool centre = !e.oneway && !trackStreet && (!town_ || town::centred(e.kind, e.width, e.paint, pts[0].x, pts[0].z));
        if (centre) for (double side : {-1.0, 1.0}) dashedLine(T.markings, pts, side * 0.1, 0.063, 0.1, 1, 1, YELLOW);
        if (centre) town::note(town::CENTRE, pts);
      } else {
        dashedLine(T.markings, pts, 0, 0.063, 0.12, 3, 9);
      }
      const int bays_ = town_ && !e.bridge && !e.tunnel ? town::bays(e.width, e.walk, e.oneway, e.kind, e.name ? *e.name : "", e.busSide, e.paint, c.profile->traffic.side) : 0;
      if (!X.frenchMarks) for (double side : {-1.0, 1.0}) if (!(bays_ & (side < 0 ? 1 : 2))) { dashedLine(T.markings, pts, side * (e.width / 2 - 0.5), 0.063, 0.10, 1, 1); offsetNote(town::EDGE, pts, side * (e.width / 2 - 0.5)); }
      if (town_) townLines(c, T, e, pts, bays_);
    }
    if (X.frenchMarks) {
      for (const PackedFurniture& f : X.busStops) {
        double bd = INFINITY, bs = 0, bside = 1, run = 0;
        for (size_t i = 1; i < pts.size(); i++) {
          const CityPoint a = pts[i - 1], b = pts[i];
          const double dx = b.x - a.x, dz = b.z - a.z, L2r = dx * dx + dz * dz, L2 = L2r == 0 ? 1e-6 : L2r, L = std::sqrt(L2);
          const double t = jsMax(0, jsMin(1, ((f.x - a.x) * dx + (f.z - a.z) * dz) / L2));
          const double d = jsHypot({f.x - a.x - dx * t, f.z - a.z - dz * t});
          if (d < bd) { bd = d; bs = run + t * L; bside = (dx * (f.z - a.z) - dz * (f.x - a.x)) >= 0 ? 1 : -1; }
          run += L;
        }
        if (bd > e.width / 2 + e.walk + 5) continue;
        const double total = lengthOf(pts);
        zigzag(T.markings, pts, jsMax(0.5, bs - 9), jsMin(total - 0.5, bs + 9), bside * (e.width / 2 - 0.55), 0.064, 0.32, 1.1, YELLOW);
      }
      for (const KerbBay& b : kerbBays(c, e)) {
        const double inner = b.side * (e.width / 2 - 2);
        const auto run = slice(b.pts, b.s, jsMax(0, lengthOf(b.pts) - b.s - 5));
        if (run.size() >= 2) dashedLine(T.markings, run, inner, 0.064, 0.1, 0.5, 1);
        for (double at : {b.s + 0.05, b.s + 4.95}) {
          const LinePoint m = alongLine(b.pts, at);
          const double w = 0.05;
          const CityPoint p0{m.x - m.uz * inner, m.z + m.ux * inner};
          const CityPoint p1{m.x - m.uz * (inner + b.side * 0.7), m.z + m.ux * (inner + b.side * 0.7)};
          const V3 q[4] = {{p0.x - m.ux * w, 0.064, p0.z - m.uz * w}, {p0.x + m.ux * w, 0.064, p0.z + m.uz * w}, {p1.x + m.ux * w, 0.064, p1.z + m.uz * w}, {p1.x - m.ux * w, 0.064, p1.z - m.uz * w}};
          T.markings.quad(b.side > 0 ? std::array<V3, 4>{q[0], q[1], q[2], q[3]} : std::array<V3, 4>{q[3], q[2], q[1], q[0]}, {0, 1, 0}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, V3c{0.86, 0.85, 0.79}, 0);
        }
      }
    }
    if (e.busSide && e.width >= 7) {
      const double W = jsMin(3.3, e.width / 2 - 0.8);
      for (int q = 0; q < 2; q++) {
        const int bit = q == 0 ? 1 : 2;
        const double side = q == 0 ? -1 : 1;
        if (!(e.busSide & bit)) continue;
        if (!X.frenchMarks) { townLane(T, pts, side * (e.width / 2 - 0.55 - W / 2), 0.058, W, BUS_RED, town_); continue; }
        dashedLine(T.markings, pts, side * (e.width / 2 - 0.55 - W), 0.064, 0.15, 1, 1);
        const double total = lengthOf(pts);
        const bool ahead = side < 0 || e.oneway;
        for (double s = jsMin(10, total / 2); s + 1.3 < total && total > 6; s += 45) busWord(T.markings, pts, s, side * (e.width / 2 - 0.55 - W / 2), ahead);
      }
    }
  }
}

// ---- S7 (city.ts:4569-4682): quay-wall foot paving, lid tops, the corridor, the trails ----
inline void buildCorridorEtc(City& c, TileBuild& T) {
  const std::string& k = T.k;
  const double TILE = City::TILE;
  if (WALL_FOOT_PAVE > 0 && !c.quayWalls.empty()) {
    if (const auto* l = c.quayWallsByTile().find(k))
      for (const QuayWall& w : *l) {
        const double dx = w.bx - w.ax, dz = w.bz - w.az, L = jsHypot({dx, dz});
        if (L < 0.2 || w.top - w.low < 1) continue;
        const double nx = -dz / L * WALL_FOOT_PAVE / 2, nz = dx / L * WALL_FOOT_PAVE / 2;
        quadStrip(T.corridor, {{w.ax + nx, w.az + nz}, {w.bx + nx, w.bz + nz}}, WALL_FOOT_PAVE, 0.15, PAVEMENT_, nullptr, false, 0);
      }
  }
  // the lids' tops, as ground (LID_TOP_GROUND)
  if (LID_TOP_GROUND && !c.lidList.empty() && !c.off.count("walks")) {
    OMap<std::string, MeshBuilder> topsBy;
    for (LidOutline& o : c.lidList) {
      double cx = 0, cz = 0;
      for (const XZ& q : o.ring) { cx += q.x; cz += q.z; }
      cx /= o.ring.size(); cz /= o.ring.size();
      if (std::floor(cx / TILE) != T.tx || std::floor(cz / TILE) != T.tz) continue;
      lidLevel(c, o, cx, cz);
      MeshBuilder& tops = topsBy.getOrAdd(o.surface ? *o.surface : "concrete");
      const size_t i0 = tops.positions.size(), t0 = tops.indices.size();
      capPolygon(tops, LID_GROW > 0 ? growRing(ringOfXZ_(o.ring), LID_GROW, LID_GROW_EDGE) : ringOfXZ_(o.ring), 0, PAVEMENT_, 0);
      subdivideSteps(tops, LID_TOP_EDGE);
      for (size_t i = i0; i < tops.positions.size(); i += 3) tops.positions[i + 1] = lidLevel(c, o, tops.positions[i], tops.positions[i + 2]) - LID_TOP_SINK;
      if (LID_GROW > 0) {
        const auto& P = tops.positions;
        std::vector<uint32_t> keep;
        for (size_t t = t0; t < tops.indices.size(); t += 3) {
          const uint32_t a = tops.indices[t], b2 = tops.indices[t + 1], c2 = tops.indices[t + 2];
          const double mx = (P[a * 3] + P[b2 * 3] + P[c2 * 3]) / 3, mz = (P[a * 3 + 2] + P[b2 * 3 + 2] + P[c2 * 3 + 2]) / 3;
          bool low = true;
          for (uint32_t v : {a, b2, c2}) if (!(c.terrain->heightAt(P[v * 3], P[v * 3 + 2]) < P[v * 3 + 1] - LID_GROW_DH)) { low = false; break; }
          if (inOutline(o.ring, mx, mz, 0) || low) keep.insert(keep.end(), {a, b2, c2});
        }
        tops.indices.resize(t0);
        tops.indices.insert(tops.indices.end(), keep.begin(), keep.end());
      }
    }
    for (auto& kv : topsBy) {
      if (kv.second.indices.size() / 3 == 0) continue;
      T.push("lidtop:" + kv.first + ":" + k, GROUP::base, "road:" + kv.first + ":lidtop:" + kv.first, kv.second);
      for (int g : {GROUP::areas, GROUP::road, GROUP::building}) T.push("ground:occluder:lidtop:" + std::to_string(g) + ":" + kv.first + ":" + k, g, "occluder", kv.second);
    }
  }
  if (T.corridor.indices.size() / 3 > 0 && !c.off.count("walks")) {
    if (T.stepK < AREA_FINE_BELOW) subdivideSteps(T.corridor, AREA_FINE_EDGE);
    refineAtWalls(T.corridor, *c.terrain);
    { auto d = c.terrain->drapeSteps(T.corridor.positions); while (d.step()) {} }
    liftOnLids(c, T.corridor.positions);
    if (bankclose::here(c, T.tx, T.tz)) bankmend::feet(T, T.corridor, *c.terrain);
    if (bankmend::here(c, T.tx, T.tz)) { bankmend::ramp(T.corridor, *c.terrain); bankmend::banks(T, T.corridor, *c.terrain); if (c.profile->traits.seaWall) searim::clip(T.corridor, *c.terrain); }      // (port: bank_mend.hpp, paving over a small step in the ground)
    dropSteep(T.corridor, STREET_LAYER_MAX_GRADE);
    T.push("corridor:" + k, GROUP::corridor, "road:concrete:layer:corridor", std::move(T.corridor));
  }
  for (auto& kv : T.trails) {
    if (kv.second.indices.size() / 3 == 0 || c.off.count("walks")) continue;
    refineAtWalls(kv.second, *c.terrain);
    { auto d = c.terrain->drapeSteps(kv.second.positions, true); while (d.step()) {} }
    liftTrailsOnSlopes(kv.second.positions, *c.terrain);
    liftOnLids(c, kv.second.positions);
    T.push("trail:" + kv.first + ":" + k, GROUP::corridor, "road:" + kv.first + ":layer:trail", std::move(kv.second));
  }
}

// ---- S8 markings mesh + S9 road surfaces (city.ts:4792-4903) ----
inline void finishMarkings(City& c, TileBuild& T) {
  // a car park's stall lines: white, down each side of every stall (city/parking.ts)
  for (const Stall& st : stallsIn(c, T.k)) {
    if (st.kerb) continue;
    const double vx = -st.uz, vz = st.ux;
    for (double side : {-1.3, 1.3}) {
      const double cx = st.x + st.ux * side, cz = st.z + st.uz * side;
      dashedLine(T.markings, {{cx - vx * 2.4, cz - vz * 2.4}, {cx + vx * 2.4, cz + vz * 2.4}}, 0, 0.058, 0.1, 1, 1, V3c{0.78, 0.78, 0.74});
    }
  }
  if (T.markings.indices.size() / 3 > 0 && !c.off.count("roads")) {
    paintOnSetts(c, T);
    if (c.profile->traits.downtownGrid && town::on()) for (size_t i = 3; i < T.markings.colors.size(); i += 4) { auto& a = T.markings.colors[i]; if (a == 0) a = 0.25; else if (a < -0.5) a -= 100; }   // PORT-ONLY: kept paint, worn little and evenly (shaders/road-paint)
    { auto d = c.terrain->drapeSteps(T.markings.positions); while (d.step()) {} }
    T.push("markings:" + T.k, GROUP::road, "cartoonStatic", std::move(T.markings));  // (m.position.y = 0.06: a transform, not in the vertex data)
  }
}

inline void finishRoads(City& c, TileBuild& T) {
  const std::string& k = T.k;
  const std::string ground = pkgGround(c);
  for (auto& kv : T.roads) {
    if (c.off.count("roads")) break;
    const std::string& surface = kv.first;
    MeshBuilder& out = kv.second;
    if (T.stepK < AREA_FINE_BELOW) subdivideSteps(out, AREA_FINE_EDGE);
    const bool isGround = surface == ground;
    std::vector<double> marked;
    std::vector<double>* markedp = isGround && WT_OCCLUDE ? &marked : nullptr;
    refineAtWalls(out, *c.terrain, markedp);
    { auto d = c.terrain->drapeSteps(out.positions); while (d.step()) {} }
    if (!isGround) dropSteep(out, ROAD_MAX_GRADE);
    if (isGround && CLIFF_SURFACES(surface) && c.profile->surface.cliffFaces) {
      std::vector<double>& P = out.positions; std::vector<double>& C = out.colors;
      const double d = CLIFF_GRADE_RUN;
      Terrain& t = *c.terrain;
      for (size_t v = 0; v * 3 < P.size(); v++) {
        const double x = P[v * 3], z = P[v * 3 + 2];
        const double gx = (t.heightAt(x + d, z) - t.heightAt(x - d, z)) / (2 * d), gz = (t.heightAt(x, z + d) - t.heightAt(x, z - d)) / (2 * d);
        C[v * 4 + 3] = -1 - jsMax(0, jsMin(1, (jsHypot({gx, gz}) - CLIFF_GRADE_FROM) / (CLIFF_GRADE_TO - CLIFF_GRADE_FROM)));
      }
    }
    std::set<double> wallSteep;
    if (!marked.empty()) {
      MeshBuilder occ;
      for (double t : marked) {
        const size_t ti = (size_t)t;
        std::array<std::array<double, 3>, 3> v;
        for (int q = 0; q < 3; q++) { const uint32_t i = out.indices[ti + q]; v[q] = {out.positions[i * 3], out.positions[i * 3 + 1] - WT_OCC_SINK, out.positions[i * 3 + 2]}; }
        bool steep = false;
        for (int q = 0; q < 3 && !steep; q++) {
          const auto& a0 = v[q]; const auto& b0 = v[(q + 1) % 3];
          const double l = orEps6(jsHypot({a0[0] - b0[0], a0[2] - b0[2]}));
          if (std::fabs(a0[1] - b0[1]) > WT_OCC_GRADE * l) steep = true;
        }
        if (steep) {
          bool near = !WT_OCC_BANKS;
          if (!near) { for (const auto& q : v) if (c.nearWallOrCut(q[0], q[2])) { near = true; break; } }
          if (!near) near = c.nearWallOrCut((v[0][0] + v[1][0] + v[2][0]) / 3, (v[0][2] + v[1][2] + v[2][2]) / 3);
          if (near) { if (c.underStone(v)) wallSteep.insert(t); continue; }
        }
        const uint32_t b0 = (uint32_t)(occ.positions.size() / 3);
        for (const auto& q : v) {
          occ.positions.insert(occ.positions.end(), {q[0], jsMin(q[1], c.terrain->grassHeightAt(q[0], q[2]) - WT_OCC_SINK), q[2]});
          occ.normals.insert(occ.normals.end(), {0, 1, 0}); occ.uvs.insert(occ.uvs.end(), {0, 0}); occ.colors.insert(occ.colors.end(), {0.5, 0.5, 0.5, 0});
        }
        occ.indices.insert(occ.indices.end(), {b0, b0 + 1, b0 + 2});
      }
      if (!occ.indices.empty()) {
        T.push("ground:occluder:drop:" + k, GROUP::building, "occluder", occ);
        for (int g : {GROUP::areas, GROUP::road}) T.push("ground:occluder:drop:" + std::to_string(g) + ":" + k, g, "occluder", occ);
      }
    }
    if (WT_WALL_FACE_HIDE && isGround && !wallSteep.empty()) {
      std::vector<uint32_t> keep;
      for (size_t t = 0; t < out.indices.size(); t += 3) if (!wallSteep.count((double)t)) keep.insert(keep.end(), {out.indices[t], out.indices[t + 1], out.indices[t + 2]});
      if (bankclose::here(c, T.tx, T.tz)) { auto& h = bankclose::held().faces; h.clear(); for (double t : wallSteep) h.push_back({(uint32_t)out.indices[(size_t)t], (uint32_t)out.indices[(size_t)t + 1], (uint32_t)out.indices[(size_t)t + 2]}); }      // (port: bank_close.hpp gives back what no wall covers)
      out.indices = std::move(keep);
    }
    if (!isGround) {
      T.push("road:" + surface + ":" + k, GROUP::road, "road:" + surface + ":layer:carriage", out);
      // the carriageway again as DEPTH ONLY, first in the buildings' group (a clone: the same vertex data, y offset -0.12 is a transform)
      T.push("ground:occluder:road:" + k, GROUP::building, "occluder", out);
    } else {
      T.push("road:" + surface + ":" + k, GROUP::base, "road:" + surface, out);
    }
  }
}

inline void buildRetaining(City& c, TileBuild& T);  // city_retaining.hpp (S14)
inline void buildCourts(City& c, TileBuild& T);     // city_retaining.hpp (S8 courts)
inline void buildBridges(City& c, TileBuild& T);    // city_bridges.hpp (S15)
// ---- the whole tile (every section this port covers), city.ts:3889-4912 in source order ----
inline TileBuild buildTile(City& c, const std::string& k) {
  TileBuild T;
  groundPrologue(c, T, k);
  RoadCtx X;
  X.lights = {};
  for (double id : c.lightsIn(k)) { X.lights.insert(id); c.lit.add(id); }
  c.litTiles.add(k);
  X.frenchMarks = c.profile->roads.paint == "fr";
  if (X.frenchMarks) if (const auto* l = c.pointsIn.find(k)) for (const PackedFurniture& f : *l) if (f.kind == "busstop") X.busStops.push_back(f);
  X.seams = seamIdsOf(c, T);
  for (const PackedEdge* n : T.aroundEdges) {
    if (n->foot || c.raisedIds.has(n->id)) continue;
    KerbRoad r; r.id = n->id; r.pts = pts2(n->points); r.h = n->width / 2;
    r.x0 = INFINITY; r.x1 = -INFINITY; r.z0 = INFINITY; r.z1 = -INFINITY;
    for (const CityPoint& q : r.pts) { r.x0 = jsMin(r.x0, q.x); r.x1 = jsMax(r.x1, q.x); r.z0 = jsMin(r.z0, q.z); r.z1 = jsMax(r.z1, q.z); }
    r.x0 -= r.h; r.x1 += r.h; r.z0 -= r.h; r.z1 += r.h;
    X.kerbRoads.push_back(std::move(r));
  }
  for (const PackedEdge* o : T.groundEdges) {
    if (o->kind == "busway" && o->paint && (o->paint & 1)) X.busways.push_back({o->name, pts2(o->points)});
    if (o->paint && (o->paint & 1) && o->width >= 5 && !o->foot) X.reds.push_back({o->id, o->name, o->width, pts2(o->points)});
  }
  buildBase(c, T);
  buildAreas(c, T);
  buildGroundEdges(c, T, X);
  buildPads(c, T, X);
  buildMarkings(c, T, X);
  buildCorridorEtc(c, T);
  finishAreaMeshes(c, T);
  buildCourts(c, T);
  finishMarkings(c, T);
  finishRoads(c, T);
  finishWater(c, T);
  buildRetaining(c, T);
  if (bankclose::here(c, T.tx, T.tz)) { bankclose::close(T, "road:" + pkgGround(c) + ":" + T.k, *c.terrain, &c); if (c.profile->traits.seaWall) searim::smooth(T, "road:" + pkgGround(c) + ":" + T.k, *c.terrain); }
#ifndef NO_BRIDGES
  buildBridges(c, T);
#endif
  return T;
}

}  // namespace geo

#include "city_retaining.hpp"
#include "city_bridges.hpp"
