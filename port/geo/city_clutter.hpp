// J6/J7: city.ts buildSteps S12 (5276-5759 minus S13: lantern strings, SF clutter, tourist strip, bollards, park railings, garden planting) and
// S16/S17 (6404-6815: the OSM point furniture, markets, wall lamps, wild posting, the `street:k` mesh). They write the SAME builder as S10/S11/S13
// (city_furniture.hpp), in source order: furnitureS10S11 -> furnitureS12 -> gardenSection (garden_plant.hpp) -> furnitureS13 -> furnitureS16S17.
// State the game wires into City (touristRings, lanternStretches, figureFree, guimardAt, ediculeAt, railGapAt) lives in `j6(c)`: empty in the golden.
#pragma once
#include "fences.hpp"
#include "furniture_marks.hpp"
#include "tune.hpp"
#include <map>
#include <set>
#include "city_furniture.hpp"
#include "street_extras.hpp"
#include "frontage.hpp"
#include "steel_rows.hpp"
#include "street_small.hpp"
#include "wires.hpp"
#include "fountain_turned.hpp"

namespace geo {

struct LanternStretch { std::string street; P2 a, b; Rgb colour{0.78, 0.1, 0.08}; };
struct FigureFree { std::vector<XZ> ring; bool hasRing = false; double x = 0, z = 0, r = 0; };
struct RailPiece { P2 a, b; bool wall = false; std::optional<double> retaining; };
struct J6State {
  std::vector<std::vector<P2>> touristRings;                                   // city.ts:2273 (set by the game)
  std::vector<LanternStretch> lanternStretches;                                // :2281
  std::vector<FigureFree> figureFree;                                          // :3070
  std::function<bool(double, double)> guimardAt, ediculeAt, railGapAt, canopyAt;         // :2103 ... (null in a bare City)
  std::optional<std::map<std::string, std::vector<RailPiece>>> railingIn;      // :3333
  std::map<std::string, std::array<double, 3>> metroSpot;                      // :2105
  std::optional<P2> redWallace;                                                // :2107
  std::vector<std::array<double, 5>> wallaces;                                 // (x, y, z, heading, red) the WallaceFountains layer is handed (:6581)
  std::optional<std::vector<std::array<double, 5>>> motoRows;                  // (port) set: rows of parked motorcycles are only listed, x, z, heading, count, seed; the caller draws them (scooters.hpp)
  std::vector<std::array<double, 4>> stallPeople;                              // marketPeople.setTile(k, ...): x, y, z, yaw
};
inline J6State& j6(City& c) { static std::map<const City*, J6State> m; return m[&c]; }

constexpr double FIGURE_PAD = 6, WALL_LAMP_Y = 5.0, WALL_LAMP_PITCH = 22, METRO_STAIR_SNAP = 6;  // city.ts:21 :588 :589 :605
TUNE(double, RETAIN_PROBE, 2.2); TUNE(double, RETAIN_PARAPET, 0.9); TUNE(double, RETAIN_HALF, 0.3); TUNE(double, RETAIN_QUAY_SKIP, 3);
inline const Rgb RETAIN_RUBBLE{0.66, 0.6, 0.5}, RETAIN_COPING{0.8, 0.77, 0.7};

// city.ts:3333 railingsOf
inline const std::vector<RailPiece>& railingsOf(City& c, const std::string& k) {
  J6State& S = j6(c);
  if (!S.railingIn) {
    S.railingIn.emplace();
    const Json& walls = c.index["legacy"]["walls"];
    if (walls.type == Json::Arr) for (const Json& w : walls.a) {
      const Json& rl = w["railing"];
      if (rl.type != Json::Str || rl.s.empty()) continue;
      std::vector<double> flat; for (const Json& v : w["points"].a) flat.push_back(v.n);
      const auto pts = unpackPoints(flat);
      for (size_t i = 1; i < pts.size(); i++) {
        const std::string at = City::keyAt(pts[i - 1].x, pts[i - 1].z);
        RailPiece p; p.a = {pts[i - 1].x, pts[i - 1].z}; p.b = {pts[i].x, pts[i].z}; p.wall = rl.s == "wall";
        if (rl.s == "retaining") p.retaining = w["height"].type == Json::Num ? w["height"].n : 0;
        (*S.railingIn)[at].push_back(p);
      }
    }
  }
  static const std::vector<RailPiece> none;
  auto it = S.railingIn->find(k);
  return it == S.railingIn->end() ? none : it->second;
}

// city.ts:3080
inline bool figureTaken(City& c, double x, double z) {
  for (const FigureFree& a : j6(c).figureFree)
    if (jsHypot({x - a.x, z - a.z}) <= a.r && (!a.hasRing || inOutline(a.ring, x, z, FIGURE_PAD))) return true;
  return false;
}

struct MetroStair { double x, z, heading; std::string key; };
// city.ts:7156
inline std::optional<MetroStair> metroStair(City& c, double x, double z) {
  if (!(METRO_STAIR_SNAP > 0)) return std::nullopt;
  const auto [tx, tz] = City::tileOf(x, z);
  const double R = METRO_STAIR_SNAP + 4;
  bool well = false;
  for (int dx = -1; dx <= 1 && !well; dx++) for (int dz = -1; dz <= 1 && !well; dz++) {
    for (const RailPiece& w : railingsOf(c, City::key(tx + dx, tz + dz))) {
      if (!w.retaining) continue;
      const double sx = w.b.x - w.a.x, sz = w.b.z - w.a.z;
      const double t = jsMax(0, jsMin(1, ((x - w.a.x) * sx + (z - w.a.z) * sz) / jsOr1(sx * sx + sz * sz)));
      if (jsHypot({w.a.x + sx * t - x, w.a.z + sz * t - z}) < R) { well = true; break; }
    }
  }
  if (!well) return std::nullopt;
  std::optional<MetroStair> best;
  double bd = METRO_STAIR_SNAP;
  for (int dx = -1; dx <= 1; dx++) for (int dz = -1; dz <= 1; dz++) {
    const auto* l = c.edgesIn.find(City::key(tx + dx, tz + dz));
    if (!l) continue;
    for (const PackedEdge& e : *l) {
      if (e.kind != "steps") continue;
      for (size_t i = 2; i < e.points.size(); i += 2) {
        const double ax = e.points[i - 2], az = e.points[i - 1], bx = e.points[i], bz = e.points[i + 1];
        const double sx = bx - ax, sz = bz - az, l2 = sx * sx + sz * sz;
        if (l2 < 2.5 * 2.5 || l2 > 12 * 12) continue;
        const double t = jsMax(0, jsMin(1, ((x - ax) * sx + (z - az) * sz) / l2));
        const double d = jsHypot({ax + sx * t - x, az + sz * t - z});
        if (d >= bd) continue;
        bd = d;
        const bool toA = jsHypot({ax - x, az - z}) < jsHypot({bx - x, bz - z});
        best = MetroStair{(ax + bx) / 2, (az + bz) / 2, toA ? std::atan2(-sx, -sz) : std::atan2(sx, sz),
                          jsNumberToString(ax) + "," + jsNumberToString(az) + "," + jsNumberToString(bx) + "," + jsNumberToString(bz)};
      }
    }
  }
  return best;
}

inline double clutterHash(double a, double b) { return (double)((uint32_t)imul(toInt32(a) ^ imul(b, 0x27d4eb2d), 0x9e3779b1) % 1000) / 1000; }  // city.ts:5412 / 5471 `hash`

// whether a stable Model or a per-call closure (the TS passes a function either way; placeModel's memo hits only the former)
struct PlaceFn {
  const Model* stable = nullptr; std::function<void(MeshBuilder&)> fn;
  PlaceFn() {}
  PlaceFn(const Model& m) : stable(&m) {}
  PlaceFn(std::function<void(MeshBuilder&)> f) : fn(std::move(f)) {}
};
inline void placeAny(MeshBuilder& out, const PlaceFn& m, double x, double y, double z, double heading) {
  if (m.stable) placeModel(out, *m.stable, x, y, z, heading);
  else placeClosure(out, "closure", m.fn, x, y, z, heading);
}

inline const std::set<std::string> MAIN_STREET_KINDS = {"primary", "secondary", "tertiary"};  // city.ts:321

inline void gardenSection(City& c, TileBuild& T, FurnitureOut& F);  // garden_plant.hpp: this.gardenTiles()?.plant ... squarePlanting (city.ts:5667-5726)

/** S12 (city.ts:5276-5666): lanterns, clutter, tourist strip, bollards, park railings */
inline void furnitureS12(City& c, TileBuild& T, FurnitureOut& F) {
  MeshBuilder& furniture = F.furniture;
  const Json& R = c.region;
  const std::vector<PackedEdge>& kerbEdges = F.kerbEdges;
  J6State& S = j6(c);
  auto insideTwin = [&](const PackedEdge& e, const std::vector<XZ>& own, double x, double z) {
    if (!e.name || e.name->empty()) return false;
    auto segDist = [](const std::vector<XZ>& pts, double x, double z) {
      double d = INFINITY;
      for (size_t i = 1; i < pts.size(); i++) {
        const XZ a = pts[i - 1]; const double dx = pts[i].x - a.x, dz = pts[i].z - a.z;
        const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz == 0 ? 1e-9 : dx * dx + dz * dz)));
        d = jsMin(d, jsHypot({a.x + dx * t - x, a.z + dz * t - z}));
      }
      return d;
    };
    const double mine = segDist(own, x, z);
    auto it = F.twins.find(*e.name);
    if (it == F.twins.end()) return false;
    for (const FTwin& o : it->second) if (o.id != e.id && segDist(o.pts, x, z) < mine + 1) return true;
    return false;
  };
  const auto onSurfaceE = [](const PackedEdge& e) { return onSurface(e); };
  // ---- lantern strings (5287)
  for (const LanternStretch& ls : S.lanternStretches) {
    const double dx = ls.b.x - ls.a.x, dz = ls.b.z - ls.a.z, LL = jsOr1(jsHypot({dx, dz}));
    for (const PackedEdge* ep : T.groundEdges) {
      const PackedEdge& e = *ep;
      if (e.foot || !e.name || *e.name != ls.street) continue;
      const auto pts = unpackPoints(e.points);
      double acc = 0;
      for (size_t i = 1; i < pts.size(); i++) {
        const XZ p0 = pts[i - 1], p1 = pts[i];
        const double L = jsHypot({p1.x - p0.x, p1.z - p0.z});
        if (L < 0.1) continue;
        const double ux = (p1.x - p0.x) / L, uz = (p1.z - p0.z) / L;
        for (double s = std::fmod(9 - std::fmod(acc, 9), 9); s < L; s += 9) {
          const double x = p0.x + ux * s, z = p0.z + uz * s;
          const double t = ((x - ls.a.x) * dx + (z - ls.a.z) * dz) / (LL * LL);
          const double off = std::fabs((x - ls.a.x) * dz - (z - ls.a.z) * dx) / LL;
          if (t < 0 || t > 1 || off > 40) continue;
          const double half = e.width / 2 + e.walk;
          const double nx = -uz, nz = ux;
          const double y = 7;
          strut(furniture, {x - nx * half, y, z - nz * half}, {x + nx * half, y, z + nz * half}, 0.02, 0.02, {0.1, 0.1, 0.1}, 0, false);
          const double n = jsMax(3, jsRound((half * 2) / 1.6));
          for (double k = 1; k < n; k++) {
            const double f = k / n - 0.5, sag = 0.5 * (1 - 4 * f * f);
            const double lx = x + nx * f * half * 2, lz = z + nz * f * half * 2;
            prism(furniture, lx, lz, y - sag - 0.78, y - sag - 0.66, 0.13, 10, ls.colour, 0, 0.23);
            prism(furniture, lx, lz, y - sag - 0.66, y - sag - 0.46, 0.23, 10, ls.colour, 0, 0.23);
            prism(furniture, lx, lz, y - sag - 0.46, y - sag - 0.35, 0.23, 10, ls.colour, 0, 0.13);
            prism(furniture, lx, lz, y - sag - 0.35, y - sag - 0.3, 0.12, 8, {0.85, 0.7, 0.2}, 0, 0.12);
          }
        }
        acc += L;
      }
    }
  }
  // ---- the busy American pavement (5313)
  if (truthy(R["furniture"]["clutter"])) {
    const Carriageways carriage(kerbEdges);
    std::vector<std::string> brickNames;
    if (R["brickStreets"].type == Json::Obj && R["brickStreets"]["names"].type == Json::Arr) for (const Json& n : R["brickStreets"]["names"].a) brickNames.push_back(n.s);
    for (const PackedEdge* ep : T.groundEdges) {
      const PackedEdge& e = *ep;
      if (e.foot || e.walk < 1.2 || !onSurfaceE(e)) continue;
      const auto pts = unpackPoints(e.points);
      double total = 0;
      for (size_t i = 1; i < pts.size(); i++) total += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
      struct At { double x, z, tx, tz; };
      auto at = [&](double s) -> At {
        double acc = 0;
        for (size_t i = 1; i < pts.size(); i++) {
          const double dx = pts[i].x - pts[i - 1].x, dz = pts[i].z - pts[i - 1].z;
          const double L = jsHypot({dx, dz});
          if (acc + L >= s || i == pts.size() - 1) {
            const double t = L > 0 ? jsMin(1, (s - acc) / L) : 0;
            return {pts[i - 1].x + dx * t, pts[i - 1].z + dz * t, dx / jsOr1(L), dz / jsOr1(L)};
          }
          acc += L;
        }
        return {pts[0].x, pts[0].z, 1, 0};
      };
      auto put = [&](double s, double side, double off, const PlaceFn& model, double turn = 0) -> std::optional<P2> {
        const At p = at(s);
        const double x = p.x - p.tz * off * side;
        const double z = p.z + p.tx * off * side;
        if (carriage.whyNoFurniture(x, z) != nullptr || insideTwin(e, pts, x, z)) return std::nullopt;
        placeAny(furniture, model, x, 0.15, z, std::atan2(p.tx, p.tz) + (side > 0 ? M_PI : 0) + turn);
        return P2{x, z};
      };
      const bool main = MAIN_STREET_KINDS.count(e.kind) > 0;
      const bool brick = e.name && std::find(brickNames.begin(), brickNames.end(), *e.name) != brickNames.end();
      if (main && total > 30 && e.walk >= 1.8) {
        for (double end : {0.0, 1.0}) {
          const double s = end == 0 ? 9 : total - 9;
          const double h = clutterHash(e.id, end + 7);
          const double side = h < 0.5 ? 1 : -1;
          if (h < 0.35 || (h > 0.5 && h < 0.8)) { const double sd = e.id * 3 + end; put(s, side, e.width / 2 + e.walk - 0.45, PlaceFn([sd](MeshBuilder& o) { newsRacks(o, sd); }), M_PI / 2); }
          else put(s + 2, -side, e.width / 2 + 0.55, PlaceFn(sfTrashCanM));
        }
      }
      auto shopsAlong = [&]() -> double {
        const auto [tx0, tz0] = City::tileOf(pts[0].x, pts[0].z);
        double n = 0;
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
          const auto* l = c.shopsIn.find(City::key(tx0 + dx, tz0 + dz));
          if (!l) continue;
          for (const XZ& q : *l) {
            for (size_t i = 1; i < pts.size(); i++) {
              const XZ a = pts[i - 1], b = pts[i];
              const double vx = b.x - a.x, vz = b.z - a.z, L2 = jsOr1(vx * vx + vz * vz);
              const double t = jsMax(0, jsMin(1, ((q.x - a.x) * vx + (q.z - a.z) * vz) / L2));
              if (jsHypot({a.x + vx * t - q.x, a.z + vz * t - q.z}) < 20) { n++; break; }
            }
          }
        }
        return n;
      };
      if (main && !brick && total > 30 && shopsAlong() >= jsMax(3, total / 40)) {
        for (double side : {-1.0, 1.0}) {
          if (clutterHash(e.id, side + 3) < 0.35) continue;
          for (double s = 12; s < total - 12; s += 6.5) put(s, side, e.width / 2 + 0.35, PlaceFn(parkingMeterM));
        }
      }
      const LampRule* lr = lampRuleFor(c, e, pts);
      if (streetHasPoles(e, total) && !(lr && lr->noPoles)) {
        const double side = clutterHash(e.id, 12) < 0.5 ? 1 : -1;
        std::optional<P2> last;
        for (double s = 10; s < total - 6; s += 34) {
          const double sd = e.id + jsRound(s);
          const auto here = put(s, side, e.width / 2 + 0.4, PlaceFn([sd](MeshBuilder& o) { utilityPole(o, sd); cobraHeadArm(o); }));
          auto sink = LAMP_SINK.find(&furniture);
          if (here && sink != LAMP_SINK.end()) {
            const At p = at(s);
            const double reach = -COBRA_ON_POLE_LIGHT[0];
            sink->second.push_back({here->x + p.tz * reach * side, here->z - p.tx * reach * side, 0.15 + COBRA_ON_POLE_LIGHT[1], std::nullopt, std::nullopt});
          }
          if (here && wires::WIRES_ON) {   // (port) strips, and lines to the houses: wires.hpp
            const auto g = [&](double x, double z) { return c.terrain->heightAt(x, z); }; const double y = g(here->x, here->z) + 0.15;
            if (last) { const double span = jsOr1(jsHypot({here->x - last->x, here->z - last->z})); wires::span(wires::STREET, last->x, g(last->x, last->z) + 0.15, last->z, here->x, y, here->z, -(here->z - last->z) / span, (here->x - last->x) / span, sd); }
            std::vector<const PackedBuilding*> near; const auto [bx, bz] = City::tileOf(here->x, here->z); for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto* bl = c.buildingsIn.find(City::key(bx + dx, bz + dz))) for (const PackedBuilding& b : *bl) if (b.ring.size() > 5 && jsHypot({b.ring[0] - here->x, b.ring[1] - here->z}) < 70) near.push_back(&b);
            wires::drops(wires::STREET, here->x, y, here->z, sd, near, g);
          } else if (here && last) {
            const double ga = c.terrain->heightAt(last->x, last->z);
            const double gb = c.terrain->heightAt(here->x, here->z);
            const double span = jsOr1(jsHypot({here->x - last->x, here->z - last->z}));
            const double ox = -(here->z - last->z) / span, oz = (here->x - last->x) / span;
            for (double k : {-1.05, 0.4, 1.05}) {
              const V3 a3{last->x + ox * k, ga + 10.4 + 0.15, last->z + oz * k};
              const V3 b3{here->x + ox * k, gb + 10.4 + 0.15, here->z + oz * k};
              const int seg = 4;
              for (int q = 0; q < seg; q++) {
                const double u0 = (double)q / seg, u1 = (double)(q + 1) / seg;
                auto P = [&](double u) -> V3 { return {a3[0] + (b3[0] - a3[0]) * u, a3[1] + (b3[1] - a3[1]) * u - 0.35 * jsSin(M_PI * u), a3[2] + (b3[2] - a3[2]) * u}; };
                strut(furniture, P(u0), P(u1), 0.012, 0.012, {0.08, 0.08, 0.08}, FIXED, false);
              }
            }
          }
          if (here) last = here;
        }
      }
      if (brick && total > 20) {
        for (double side : {-1.0, 1.0}) {
          std::optional<P2> prev;
          for (double s = 10; s < total - 10; s += 2.6) {
            const auto here = put(s, side, e.width / 2 + 0.3, PlaceFn(chainBollardM));
            if (here && prev) {
              const double g0 = c.terrain->heightAt(prev->x, prev->z) + 0.15;
              const double g1 = c.terrain->heightAt(here->x, here->z) + 0.15;
              const V3 mid{(prev->x + here->x) / 2, (g0 + g1) / 2 + 0.55, (prev->z + here->z) / 2};
              strut(furniture, {prev->x, g0 + 0.72, prev->z}, mid, 0.015, 0.015, {0.1, 0.1, 0.1}, FIXED, false);
              strut(furniture, mid, {here->x, g1 + 0.72, here->z}, 0.015, 0.015, {0.1, 0.1, 0.1}, FIXED, false);
            }
            prev = here;
          }
          for (double s = 20; s < total - 10; s += 40) { const double sd = e.id + jsRound(s); put(s + (side > 0 ? 0 : 20), side, e.width / 2 + 0.8, PlaceFn([sd](MeshBuilder& o) { streetBanners(o, sd); }), M_PI / 2); }
        }
      }
    }
  }
  // ---- the tourist strip (5453)
  if (!S.touristRings.empty()) {
    const Carriageways strip(kerbEdges);
    auto inside = [&](double x, double z) {
      for (const auto& r : S.touristRings) {
        bool k = false;
        for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) k = !k;
        if (k) return true;
      }
      return false;
    };
    std::vector<const Flat*> near9;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++)
      if (const auto* bl = c.buildingsIn.find(City::key(T.tx + dx, T.tz + dz))) for (const PackedBuilding& b : *bl) near9.push_back(&b.ring);
    auto walled = [&](double x, double z) {
      for (const Flat* r : near9) for (const auto& o : {std::pair<double, double>{0, 0}, {0.9, 0}, {-0.9, 0}, {0, 0.9}, {0, -0.9}}) if (pointInFlatRing(*r, x + o.first, z + o.second)) return true;
      return false;
    };
    for (const PackedEdge* ep : T.groundEdges) {
      const PackedEdge& e = *ep;
      if (e.foot || e.walk < 1.8 || !onSurfaceE(e)) continue;
      const auto pts = unpackPoints(e.points);
      double total = 0;
      for (size_t i = 1; i < pts.size(); i++) total += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
      if (total < 12) continue;
      double acc = 0, n = 0;
      for (size_t i = 1; i < pts.size(); i++) {
        const double dx = pts[i].x - pts[i - 1].x, dz = pts[i].z - pts[i - 1].z, seg = jsHypot({dx, dz});
        if (seg < 0.1) continue;
        const double ux = dx / seg, uz = dz / seg;
        for (double s = std::fmod(3.5 - std::fmod(acc, 3.5), 3.5); s < seg; s += 3.5, n++) {
          const double along = acc + s;
          if (along < 5 || along > total - 5) continue;
          const double cx = pts[i - 1].x + ux * s, cz = pts[i - 1].z + uz * s;
          if (!inside(cx, cz)) continue;
          for (double side : {-1.0, 1.0}) {
            std::vector<bool> lines{false};
            if (e.walk >= 3 && std::fmod(n + (side > 0 ? 1 : 0), 2) == 0) lines.push_back(true);
            for (bool shopSide : lines) {
              const double h = clutterHash(e.id * 31 + n, side + 5 + (shopSide ? 17 : 0));
              if (h < 0.12) continue;
              const double off = shopSide ? e.width / 2 + e.walk - 0.9 : e.width / 2 + 0.7;
              const double x = cx - uz * off * side, z = cz + ux * off * side;
              if (strip.whyNoFurniture(x, z) != nullptr || walled(x, z)) continue;
              const double rot = std::atan2(ux, uz) + (side > 0 ? M_PI : 0) + M_PI / 2;
              const double seed = e.id * 7 + n * 13 + (side > 0 ? 1 : 0) + (shopSide ? 5 : 0);
              PlaceFn model;
              if (shopSide) model = h < 0.75 ? PlaceFn([seed](MeshBuilder& o) { cafeSet(o, seed); }) : PlaceFn([seed](MeshBuilder& o) { planterBox(o, seed); });
              else model = h < 0.55 ? PlaceFn([seed](MeshBuilder& o) { bikeRack(o, seed); }) : h < 0.7 ? PlaceFn([seed](MeshBuilder& o) { tripleBin(o, seed); })
                         : h < 0.82 ? PlaceFn([seed](MeshBuilder& o) { posterBoard(o, seed); }) : h < 0.9 ? PlaceFn(mapKioskM) : PlaceFn([seed](MeshBuilder& o) { planterBox(o, seed); });
              placeAny(furniture, model, x, 0.15, z, rot);
            }
          }
        }
        acc += seg;
      }
    }
  }
  // ---- (port) rows of steel posts on the broad pavements
  if (fine::collecting) { const Carriageways road(kerbEdges); steel::rows(c, T, !truthy(R["furniture"]["bollards"]), road, [&](double x, double z, double yaw) { fine::mark(furniture, fine::STEEL_BOLLARD, x, 0.15, z, yaw); }); street_small::lay(c, T, furniture, !truthy(R["furniture"]["bollards"]), road); }
  // ---- bollards (5516)
  const Json& bol = R["furniture"]["bollards"];
  if (truthy(bol)) {
    const Model& post = bollard(hexRgb(bol["colour"].s), bol["height"].n);
    const double BROAD_PAVEMENT = 7, CORNER_RUN = 9, STRETCH = 28, MEDIAN_REACH = 8, CONTRE_ALLEE = 18;
    auto clear = [&](double x, double z) {
      const double tx = std::floor(x / City::TILE), tz = std::floor(z / City::TILE);
      for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
        const auto* l = c.pointsIn.find(City::key(tx + dx, tz + dz));
        if (!l) continue;
        for (const PackedFurniture& f : *l) if (jsHypot({f.x - x, f.z - z}) < (f.kind == "busstop" ? 5 : 1.4)) return false;
      }
      return true;
    };
    const Carriageways strip(kerbEdges);
    auto contreAllee = [&](const PackedEdge& e) {
      if (!e.name) return false;
      const auto p = unpackPoints(e.points);
      const size_t i = p.size() >> 1;
      const XZ a = p[i - 1], b = p[i];
      const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
      const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
      for (const PackedEdge* op : T.aroundEdges) {
        const PackedEdge& o = *op;
        if (o.id == e.id || o.foot || !o.name || *o.name != *e.name || o.kind == e.kind || o.tunnel) continue;
        const auto q = unpackPoints(o.points);
        for (size_t j = 1; j < q.size(); j++) {
          const double dx = q[j].x - q[j - 1].x, dz = q[j].z - q[j - 1].z, l2 = dx * dx + dz * dz;
          if (l2 < 1e-4) continue;
          const double t = ((mx - q[j - 1].x) * dx + (mz - q[j - 1].z) * dz) / l2;
          if (t < 0 || t > 1) continue;
          if (jsHypot({mx - q[j - 1].x - dx * t, mz - q[j - 1].z - dz * t}) < CONTRE_ALLEE && std::fabs(((b.x - a.x) * dx + (b.z - a.z) * dz) / (L * std::sqrt(l2))) > 0.9) return true;
        }
      }
      return false;
    };
    for (const PackedEdge* ep : T.groundEdges) {
      const PackedEdge& e = *ep;
      if (e.foot || e.walk < 0.5 || e.walk > BROAD_PAVEMENT || contreAllee(e)) continue;
      const bool narrow = e.walk <= bol["maxPavement"].n;
      const auto pts = unpackPoints(e.points);
      double total = 0;
      for (size_t i = 1; i < pts.size(); i++) total += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
      const double off = e.width / 2 + 0.28;
      auto wanted = [&](double s, double side) {
        if (narrow || s < 7 + CORNER_RUN || s > total - 7 - CORNER_RUN) return true;
        const double k = std::floor(s / STRETCH);
        if (s - k * STRETCH > STRETCH * 0.55) return false;
        return (uint32_t)imul(e.id * 31 + k * 2 + (side > 0 ? 1 : 0), 2654435761.0) % 3 == 0;
      };
      double travelled = 0, acc = 7;
      for (size_t i = 1; i < pts.size(); i++) {
        const double dx = pts[i].x - pts[i - 1].x, dz = pts[i].z - pts[i - 1].z, seg = jsHypot({dx, dz});
        while (acc < seg) {
          if (travelled + acc > total - 7) break;
          const double t = acc / seg;
          for (double side : {-1.0, 1.0}) {
            if (!wanted(travelled + acc, side)) continue;
            const double px = pts[i - 1].x + dx * t + (-dz / seg) * off * side;
            const double pz = pts[i - 1].z + dz * t + (dx / seg) * off * side;
            if (!clear(px, pz) || strip.whyNoFurniture(px, pz, MEDIAN_REACH) != nullptr) continue;
            placeModel(furniture, post, px, 0.15, pz, 0);
          }
          acc += bol["spacing"].n;
        }
        acc -= seg;
        travelled += seg;
      }
    }
  }
  if (fine::collecting && fence::FENCE_DENSITY > 0) {   // (port) fences.hpp: mapped railings, greens, courts
    const bool paris = c.region["id"].s.find("san-francisco") == std::string::npos; std::vector<fence::Way> ways; std::vector<std::vector<fence::Pt>> houses; std::vector<fence::Line> lines; std::vector<std::pair<fence::Pt, fence::Pt>> rails; const double size = c.index["tile"].n;
    for (const PackedEdge* e : T.aroundEdges) if (!e->tunnel && !e->bridge && !e->bore) { std::vector<fence::Pt> q; for (const auto& o : unpackPoints(e->points)) q.push_back({o.x, o.z}); ways.push_back({q, e->width / 2, e->foot ? 0 : e->walk}); }
    for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (const auto* it = c.buildingsIn.find(City::key(T.tx + i, T.tz + j))) for (const auto& b : *it) { std::vector<fence::Pt> q; for (size_t n = 0; n + 1 < b.ring.size(); n += 2) q.push_back({b.ring[n], b.ring[n + 1]}); houses.push_back(q); }
    for (const RailPiece& r : railingsOf(c, T.k)) if (!r.wall && !r.retaining) rails.push_back({{r.a.x, r.a.z}, {r.b.x, r.b.z}});
    fence::joined(paris, rails, lines); if (const auto* it = c.areasIn.find(T.k)) fence::greens(paris, *it, lines); if (const auto* it = c.courtsIn.find(T.k)) fence::courts(*it, lines);
    fence::lay(lines, ways, houses, [](double, double) { return .15; }, [&](double x, double z) { return City::keyAt(x, z) == T.k; }, size, [&](const fence::Put& p) { if (S.railGapAt && S.railGapAt(p.x, p.z)) return; fine::Tint a; fence::paint(p.part, p.seed, a.data()); fine::mark(furniture, fine::FENCE + p.part, p.x, p.y, p.z, p.yaw, a, a, 1, p.wide); });
  }
  // ---- Paris's park railings (5610)
  {
    const auto& list = railingsOf(c, T.k);
    if (!list.empty()) {
      std::vector<std::vector<XZ>> ways;
      for (const PackedEdge* ep : T.aroundEdges) ways.push_back(unpackPoints(ep->points));
      auto side = [](double ax, double az, double bx, double bz, double x, double z) { return (bx - ax) * (z - az) - (bz - az) * (x - ax); };
      auto crossed = [&](double x0, double z0, double x1, double z1) {
        for (const auto& w : ways) for (size_t i = 1; i < w.size(); i++) {
          const XZ a = w[i - 1], b = w[i];
          if (jsMax(a.x, b.x) < jsMin(x0, x1) || jsMin(a.x, b.x) > jsMax(x0, x1) || jsMax(a.z, b.z) < jsMin(z0, z1) || jsMin(a.z, b.z) > jsMax(z0, z1)) continue;
          if (side(x0, z0, x1, z1, a.x, a.z) * side(x0, z0, x1, z1, b.x, b.z) <= 0 && side(a.x, a.z, b.x, b.z, x0, z0) * side(a.x, a.z, b.x, b.z, x1, z1) <= 0) return true;
        }
        return false;
      };
      const Rgb iron{0.07, 0.08, 0.09}, gilt{0.78, 0.62, 0.26}, stone{0.7, 0.67, 0.6};
      Terrain& terrain = *c.terrain;
      for (const RailPiece& rp : list) {
        const P2 a = rp.a, b = rp.b;
        const double L = jsHypot({b.x - a.x, b.z - a.z});
        if (L < 0.2) continue;
        const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
        const double heading = std::atan2(ux, uz);
        const double n = jsMax(1, std::ceil(L / 3)), step = L / n;
        for (double p = 0; p < n; p++) {
          const double mx = a.x + ux * step * (p + 0.5), mz = a.z + uz * step * (p + 0.5);
          if (crossed(a.x + ux * step * p, a.z + uz * step * p, a.x + ux * step * (p + 1), a.z + uz * step * (p + 1))) continue;
          if (!rp.retaining && S.railGapAt && S.railGapAt(mx, mz)) continue;
          if (rp.retaining) {
            if (RETAIN_QUAY_SKIP > 0 && c.nearQuayWall(mx, mz, RETAIN_QUAY_SKIP)) continue;
            const double nx = -uz, nz = ux, g0 = terrain.heightAt(mx, mz);
            const double ga = terrain.heightAt(mx + nx * RETAIN_PROBE, mz + nz * RETAIN_PROBE), gb = terrain.heightAt(mx - nx * RETAIN_PROBE, mz - nz * RETAIN_PROBE);
            const double lo = jsMin(ga, gb), drop = std::fabs(ga - gb);
            const double ret = *rp.retaining;
            const double top = (ret > 0 && drop < ret * 0.5 ? lo + ret : jsMax(ga, gb) + RETAIN_PARAPET) - g0;
            const double bot = lo - g0 - 0.4;
            if (top - bot < 0.8) continue;
            const double ash = surfaceTag("ashlar");
            placeClosure(furniture, "retainWall", [=](MeshBuilder& o) {
              box(o, 0, (top + bot) / 2, 0, RETAIN_HALF, (top - bot) / 2, step / 2 + 0.02, RETAIN_RUBBLE, ash);
              box(o, 0, top + 0.06, 0, RETAIN_HALF + 0.06, 0.06, step / 2 + 0.03, RETAIN_COPING, ash);
            }, mx, 0, mz, heading);
            continue;
          }
          const bool wall = rp.wall; if (!wall && fine::collecting && fence::FENCE_DENSITY > 0) continue;   // (port) drawn above
          const double pp = p;
          placeClosure(furniture, "railing", [=](MeshBuilder& o) {
            if (wall) { box(o, 0, 1.3, 0, 0.18, 1.3, step / 2 + 0.02, stone, 0); box(o, 0, 2.65, 0, 0.24, 0.06, step / 2 + 0.02, {0.63, 0.6, 0.54}, 0); return; }
            box(o, 0, 0.25, 0, 0.16, 0.25, step / 2 + 0.02, stone, 0);
            box(o, 0, 0.72, 0, 0.025, 0.03, step / 2, iron, 0);
            box(o, 0, 2.3, 0, 0.025, 0.03, step / 2, iron, 0);
            if (std::fmod(pp, 2) == 0) box(o, 0, 1.5, -step / 2 + 0.05, 0.05, 1.1, 0.05, iron, 0);
            const double bars = jsMax(2, jsRound(step / 0.4));
            for (double q = 0; q < bars; q++) {
              const double z = -step / 2 + (q + 0.5) * (step / bars);
              o.quad({{{0, 0.5, z - 0.015}, {0, 0.5, z + 0.015}, {0, 2.55, z + 0.015}, {0, 2.55, z - 0.015}}}, {1, 0, 0}, UVQ, iron, 0);
              o.quad({{{0, 0.5, z + 0.015}, {0, 0.5, z - 0.015}, {0, 2.55, z - 0.015}, {0, 2.55, z + 0.015}}}, {-1, 0, 0}, UVQ, iron, 0);
              o.quad({{{0, 2.55, z - 0.03}, {0, 2.55, z + 0.03}, {0, 2.72, z}, {0, 2.72, z}}}, {1, 0, 0}, UVQ, gilt, 0);
              o.quad({{{0, 2.55, z + 0.03}, {0, 2.55, z - 0.03}, {0, 2.72, z}, {0, 2.72, z}}}, {-1, 0, 0}, UVQ, gilt, 0);
            }
          }, mx, 0.15, mz, heading);
        }
      }
    }
  }
  gardenSection(c, T, F);
}

// ====================================================================== S16 / S17
struct HandMarketL { double x, z; std::optional<double> bearing; double n; ms::Style style; };

/** S16 + S17 and the `street:k` mesh (city.ts:6404-6815). Call after furnitureS13. Pushes `street:k` onto T.meshes. */
inline void furnitureS16S17(City& c, TileBuild& T, FurnitureOut& F) {
  MeshBuilder& furniture = F.furniture;
  const Json& R = c.region;
  const Json& pf = R["pointFurniture"];
  J6State& S = j6(c);
  const std::string& k = T.k;
  const bool offFurniture = c.off.count("furniture") > 0;
  const std::vector<PackedEdge>& around = F.kerbEdges;  // (raised ones filtered out below as TS does)
  const Carriageways pointKerb(around);
  std::vector<PackedEdge> signEdges = around;
  for (PackedEdge& e : signEdges) if (e.foot && e.kind == "pedestrian") e.foot = false;
  const Carriageways signKerb(signEdges);
  static const std::set<std::string> kerbOnly = {"column", "kiosk", "billboard", "postbox", "hydrant", "callbox", "bikeshare", "bikeparking", "motoparking", "fountain", "litter", "recycling", "sanisette", "crepes", "glaces", "souvenirs"};
  std::vector<P2> boards;
  struct StandRow { std::string kind; double x, z; };
  std::vector<StandRow> standRows;
  std::vector<P2> tramShelters;
  std::set<std::string> metroStairs;
  std::optional<std::vector<std::vector<CityPoint>>> metroRings;
  auto blockRings = [&]() -> const std::vector<std::vector<CityPoint>>& {
    if (!metroRings) {
      metroRings.emplace();
      for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++)
        if (const auto* bl = c.buildingsIn.find(City::key(T.tx + dx, T.tz + dz))) for (const PackedBuilding& b : *bl) if ((b.minHeight ? *b.minHeight : 0) < 3) {
          std::vector<CityPoint> r; for (const XZ& p : unpackPoints(b.ring)) r.push_back({p.x, p.z});
          metroRings->push_back(std::move(r));
        }
    }
    return *metroRings;
  };
  auto inBlock0 = [&](double x, double z) { for (const auto& r : blockRings()) if (insideRing(r, x, z)) return true; return false; };
  auto sanisettesNear = [&](double x, double z) {
    const auto [tx, tz] = City::tileOf(x, z);
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++)
      if (const auto* l = c.pointsIn.find(City::key(tx + dx, tz + dz))) for (const PackedFurniture& q : *l) if (q.kind == "sanisette" && jsHypot({q.x - x, q.z - z}) < 4) return true;
    return false;
  };
  // ---- markets
  std::vector<std::array<double, 4>>& stallPeople = S.stallPeople;
  stallPeople.clear();
  auto stallFree = [&](double x, double z) { return !pointKerb.inside(x, z, 0.4) && !inBlock0(x, z); };
  auto layStalls = [&](double cx, double cz, double h, double n, ms::Style style, double seed) {
    const double ax = jsSin(h), az = jsCos(h);
    for (double i = 0; i < n; i++) for (double side : {0.0, 1.0}) {
      const double d = (i - (n - 1) / 2) * ms::ROW_PITCH;
      const double off = (side - 0.5) * ms::ROW_GAP;
      const double x = cx + ax * d + az * off, z = cz + az * d - ax * off;
      if (!stallFree(x, z) || !stallFree(x + ax * 1.5, z + az * 1.5) || !stallFree(x - ax * 1.5, z - az * 1.5) || !ms::stallClear(around, x, z)) continue;
      const double sh = side == 0 ? h : h + M_PI;
      const double st = seed + i * 7 + side;
      placeClosure(furniture, "marketStall", ms::marketStall(st, style), x, 0.15, z, sh);
      const double fx = jsCos(sh), fz = -jsSin(sh), lx = jsSin(sh), lz = jsCos(sh);
      auto at = [&](double px0, double pz0, double yaw) {
        const double px = x + fx * px0 + lx * pz0, pz = z + fz * px0 + lz * pz0;
        stallPeople.push_back({px, c.terrain->heightAt(px, pz) + 0.15, pz, yaw});
      };
      const double face = std::atan2(fx, fz);
      at(ms::SELLER_X, ms::SELLER_Z, face + ms::SELLER_YAW);
      for (int j = 0; j < 3; j++) if (std::fmod(st * 31 + j * 17, 100) / 100 < ms::CUSTOMER_CHANCE) at(ms::CUSTOMERS[j][0], ms::CUSTOMERS[j][1], face + M_PI + ms::SELLER_YAW + ((j - 1) * 0.3));
    }
  };
  {
    const Json& rid = R["id"];
    const auto& hm = ms::handMarketsOf(rid.type == Json::Str ? rid.s : std::string());
    for (const auto& m : hm) {
      const Point p = c.proj->toLocal({m.lat, m.lon});
      if (City::keyAt(p.x, p.z) != k) continue;
      layStalls(p.x, p.z, m.bearing ? *m.bearing : c.streetBearing(p.x, p.z), m.n, m.style, std::fabs(jsRound(p.x * 13 + p.z * 29)));
    }
  }
  // ---- OSM points
  if (const auto* pl = c.pointsIn.find(k)) {
    const std::vector<PackedFurniture> points = *pl;
    const bool parisStreet = truthy(pf["parisStreet"]), american = truthy(pf["american"]);
    const Model& bikes = bikeDocks(hexRgb(pf["bikeColour"].type == Json::Str ? pf["bikeColour"].s : std::string()));
    for (const PackedFurniture& f : points) {
      if (f.kind == "market") {
        layStalls(f.x, f.z, c.streetBearing(f.x, f.z), 8 + std::fmod(std::fabs(jsRound(f.x * 13 + f.z * 29)), 9), parisStreet ? ms::Style::Paris : ms::Style::Sf, std::fabs(jsRound(f.x * 13 + f.z * 29)));
        continue;
      }
      if (parisStreet && ps::PARIS_STREET.count(f.kind)) {
        const double seed = std::fabs(jsRound(f.x * 13 + f.z * 29));
        if (!(!pointKerb.inside(f.x, f.z, 0.4) && !inBlock0(f.x, f.z))) continue;
        if ((f.kind == "statue" || f.kind == "bust" || f.kind == "sculpture") && figureTaken(c, f.x, f.z)) continue;
        const ps::StreetModel model = ps::parisStreetModel(f.kind, seed);
        double bearing = c.streetBearing(f.x, f.z);
        if (f.kind == "sanisette") {
          auto nrs = pointKerb.near(f.x, f.z);
          std::stable_sort(nrs.begin(), nrs.end(), [](const CwNear& a, const CwNear& b) { return a.d < b.d; });
          if (!nrs.empty() && nrs[0].d < 25) {
            const CwSeg& s = *nrs[0].s;
            const double sx = s.bx - s.ax, sz = s.bz - s.az;
            const double t = jsMax(0, jsMin(1, ((f.x - s.ax) * sx + (f.z - s.az) * sz) / jsOr1(sx * sx + sz * sz)));
            const double ux = f.x - (s.ax + sx * t), uz = f.z - (s.az + sz * t);
            if (jsHypot({ux, uz}) > 0.1) bearing = std::atan2(-uz, ux);
          }
        }
        if (model) { if (model.stable) placeModel(furniture, *model.stable, f.x, 0.15, f.z, bearing); else placeClosure(furniture, "parisStreet", model.fn, f.x, 0.15, f.z, bearing); }
        continue;
      }
      if (f.kind == "tramstop") {
        const Json& bs = pf["busStop"];
        const Model* shelter = nullptr;
        if (bs.type == Json::Str && bs.s == "paris") shelter = &parisTramShelterM;
        else if ((bs.type == Json::Str && bs.s == "muni") || american) shelter = &sfTramShelterM;
        if (!shelter || !sp::TRAM_ON || offFurniture) continue;
        const auto [tx, tz] = City::tileOf(f.x, f.z);
        std::vector<TramSegS> segs;
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++)
          if (const auto* l = c.tramsIn.find(City::key(tx + dx, tz + dz))) for (const TramSeg& q : *l) segs.push_back({q.ax, q.az, q.bx, q.bz, q.cable});
        auto free = [&](double x, double z) { return !pointKerb.inside(x, z, sp::KERB) && !inBlock0(x, z); };
        const auto spots = tramShelterSpots(f.x, f.z, segs, free);
        for (const auto& sp3 : spots) {
          bool apart = false;
          for (const P2& q : tramShelters) if (jsHypot({q.x - sp3[0], q.z - sp3[1]}) < sp::APART) { apart = true; break; }
          if (apart) continue;
          tramShelters.push_back({sp3[0], sp3[1]});
          placeModel(furniture, *shelter, sp3[0], 0.15, sp3[1], sp3[2]);
        }
        continue;
      }
      if (kerbOnly.count(f.kind) && !(american && fine::collecting && c.regionId == "san-francisco" && (f.kind == "kiosk" || f.kind == "column")) && pointKerb.whyNoFurniture(f.x, f.z) != nullptr) continue;
      if (f.kind == "billboard") {
        bool near = false;
        for (const P2& q : boards) if (jsHypot({q.x - f.x, q.z - f.z}) < 16) { near = true; break; }
        if (near) continue;
        boards.push_back({f.x, f.z});
      }
      if (f.kind == "metro" && c.inCover && c.inCover(f.x, f.z)) continue;  // city.ts:6536 (inCover is empty without landmark covers)
      const double heading = c.streetBearing(f.x, f.z, f.kind == "bikeshare" || f.kind == "bikeparking" || f.kind == "motoparking" || f.kind == "column");
      auto rowOf = [&](double n, double pitch, double least) -> double {
        const double ax = jsSin(heading), az = jsCos(heading);
        auto fits = [&](double m) {
          for (double s : {1.0, -1.0}) {
            const double half = ((m - 1) * pitch) / 2 + 1;
            if (pointKerb.whyNoFurniture(f.x + s * ax * half, f.z + s * az * half) != nullptr) return false;
          }
          return true;
        };
        for (double m = n; m >= least; m--) if (fits(m)) return m;
        return 0;
      };
      const Json& bikeShare = pf["bikeShare"];
      const bool velib = bikeShare.type == Json::Str && bikeShare.s == "velib";
      double row = 1;
      if (f.kind == "bikeparking") row = rowOf(5 + std::fmod(std::fabs(jsRound(f.x * 11 + f.z * 7)), 6), 0.9, 2);
      else if (f.kind == "motoparking") row = rowOf(4 + std::fmod(std::fabs(jsRound(f.x * 17 + f.z * 5)), 7), 1, 2);
      else if (f.kind == "bikeshare" && velib) row = rowOf(18 + std::fmod(std::fabs(jsRound(f.x * 7 + f.z * 13)), 13), 0.8, 6);
      if (row == 0) continue;
      if (f.kind == "bikeparking" || f.kind == "motoparking") {
        const double gap = f.kind == "bikeparking" ? STAND_GAP_BIKE : STAND_GAP_MOTO;
        bool near = false;
        for (const StandRow& q : standRows) if (q.kind == f.kind && jsHypot({q.x - f.x, q.z - f.z}) < gap) { near = true; break; }
        if (near) continue;
        standRows.push_back({f.kind, f.x, f.z});
      }
      if (f.kind == "fountain" && parisStreet) {
        if (inBlock0(f.x, f.z)) continue;
        if (!f.wallace && sanisettesNear(f.x, f.z)) continue;
      }
      if (f.kind == "fountain" && f.wallace && pf["fountain"].type == Json::Str && pf["fountain"].s == "wallace" && !offFurniture) {
        bool red = S.redWallace && jsHypot({S.redWallace->x - f.x, S.redWallace->z - f.z}) < 6;
        S.wallaces.push_back({f.x, c.terrain->heightAt(f.x, f.z) + 0.15, f.z, heading, red ? 1.0 : 0.0});
        if (!fine::collecting) continue;   // (port) nobody drew them: fountain_turned.hpp wallace goes into the street's mesh below
      }
      // the model: a stable Model, or a per-call closure
      PlaceFn model; bool isGuimardEntrance = false, isPanel = false;
      const Json& metro = pf["metro"];
      const std::string metroS = metro.type == Json::Str ? metro.s : std::string();
      if (f.kind == "metro") {
        if (metroS == "guimard" && S.guimardAt && !S.guimardAt(f.x, f.z) && !(S.canopyAt && S.canopyAt(f.x, f.z))) { model = hasStationPanel(f.x, f.z, sp::EVERY_PARIS) ? PlaceFn(parisEntrancePanelM) : PlaceFn(parisEntranceM); isPanel = hasStationPanel(f.x, f.z, sp::EVERY_PARIS); }
        else if (metroS == "bart" && hasStationPanel(f.x, f.z, sp::EVERY_SF)) { model = PlaceFn(bartEntrancePanelM); isPanel = true; }
        else if (metroS == "guimard") { model = PlaceFn(guimardEntranceM); isGuimardEntrance = true; }
        else if (metroS == "nyc") model = PlaceFn(nycSubwayEntranceM);
        else if (metroS == "cta") model = PlaceFn(ctaEntranceM);
        else if (metroS == "generic") model = PlaceFn(genericEntranceM);
        else if (metroS == "bart") model = PlaceFn(bartEntranceM);
      } else if (f.kind == "fountain" && f.wallace && fine::collecting && parisStreet) { const bool red = S.redWallace && jsHypot({S.redWallace->x - f.x, S.redWallace->z - f.z}) < 6;
        model = PlaceFn([red](MeshBuilder& o) { turned::wallace(o, red ? turned::V{0.62, 0.07, 0.06} : turned::V{0.075, 0.15, 0.105}); });
      } else if (f.kind == "fountain") model = PlaceFn(drinkingTapM);
      else if (american && c.regionId == "san-francisco" && fine::collecting && (f.kind == "column" || f.kind == "kiosk")) { const double sd = jsRound(f.x * 7 + f.z * 11); const bool open = f.kind == "kiosk" || kiosk_spots::newsAt(c, f.x, f.z);   // (port) the round green kiosks: geo/kiosk_spots.hpp
        model = PlaceFn([sd, open](MeshBuilder& o) { if (open) { sfStand(o); afficheFace(o, "kiosk-sf", 0, 0, 0, 0, 1, 1, 1, sd); } else sfColumn(o); for (int k = open ? 1 : 0; k < 3; k++) for (int r = 0; r < 2; r++) { const double a = k * 2.0944, d = newskiosk::sf::R * .866 + .094; afficheFace(o, "portrait", std::sin(a) * d, r ? 2.54 : 1.06, std::cos(a) * d, std::sin(a), std::cos(a), .49, .72, sd + k * 5 + r * 3); } }); }
      else if (f.kind == "column" && fine::collecting) { const double sd = jsRound(f.x * 7 + f.z * 11); model = PlaceFn([sd](MeshBuilder& o) { morrisColumn(o); for (int k = 0; k < 6; k++) for (int r = 0; r < 2; r++) { const double a = (k + .5) * M_PI / 3, d = .5196 + US_AFFICHE_LIFT; afficheFace(o, "portrait", std::sin(a) * d, r ? 2.10 : 1.03, std::cos(a) * d, std::sin(a), std::cos(a), .285, .42, sd + k * 5 + r * 3); } }); }   // (port) its posters
      else if (f.kind == "column") model = PlaceFn(morrisColumnM);
      else if (f.kind == "kiosk" && fine::collecting && pf["kiosk"].type == Json::Str && pf["kiosk"].s == "paris") { const double sd = jsRound(f.x * 7 + f.z * 11); model = PlaceFn([sd](MeshBuilder& o) { parisNewsstand(o); afficheFace(o, "kiosk", 0, 0, 0, 0, 1, 1, 1, sd);   // (its racks: kiosk_racks.hpp)
        for (int k = 1; k < 4; k++) { const double a = k * M_PI / 2, d = newskiosk::HALF + .012; afficheFace(o, "portrait", std::sin(a) * d, 1.42, std::cos(a) * d, std::sin(a), std::cos(a), .47, .69, sd + k * 5); } }); }
      else if (f.kind == "kiosk") model = PlaceFn(pf["kiosk"].type == Json::Str && pf["kiosk"].s == "paris" ? parisNewsstandM : kioskM);
      else if (f.kind == "bikeparking") { if (truthy(pf["bikeParking"])) model = PlaceFn(bikeParking(row, jsRound(f.x * 13 + f.z * 29))); }
      else if (f.kind == "motoparking") { if (truthy(pf["motoParking"]) && S.motoRows) { if (!(offDeck && offDeck(f.x, f.z))) S.motoRows->push_back({f.x, f.z, heading, row, jsRound(f.x * 19 + f.z * 23)}); } else if (truthy(pf["motoParking"])) model = PlaceFn(motoParking(row, jsRound(f.x * 19 + f.z * 23))); }
      else if (f.kind == "bikeshare") model = velib ? PlaceFn(velibStation(row, jsRound(f.x * 31 + f.z * 17))) : PlaceFn(bikes);
      else if (american && f.kind == "stop") model = PlaceFn(stopSignM);
      else if (american && f.kind == "postbox") model = PlaceFn(uspsBoxM);
      else if (f.kind == "callbox" && truthy(pf["callBox"])) model = PlaceFn(pf["callBox"].type == Json::Str && pf["callBox"].s == "nyc" ? nycFireAlarmBoxM : sfFireAlarmBoxM);
      else if (american && f.kind == "billboard") { const double sd = jsRound(f.x * 7 + f.z * 13); model = PlaceFn([sd](MeshBuilder& o) { billboard(o, sd); }); }
      else if (parisStreet && f.kind == "postbox") model = PlaceFn(laPosteBoxM);
      else if (parisStreet && f.kind == "billboard") { const double sd = jsRound(f.x * 7 + f.z * 13); model = PlaceFn([sd](MeshBuilder& o) { parisPanel(o, sd); }); }
      else if (f.kind == "busstop" && truthy(pf["busStop"])) {
        const std::string bs = pf["busStop"].type == Json::Str ? pf["busStop"].s : std::string();
        if (bs == "muni") model = PlaceFn(muniStopM);
        else if (bs == "paris") { const bool sh = f.shelter; const double sd = jsRound(f.x * 7 + f.z * 13); model = PlaceFn([sh, sd](MeshBuilder& o) { parisBusStop(o, sh, sd); }); }
        else model = PlaceFn(plainStopM);
      }
      if (f.kind == "clock") {
        placeModel(furniture, streetClockPostM, f.x, 0.15, f.z, heading);
        for (int q = 0; q < 4; q++) {
          const double a = heading + (q * M_PI) / 2;
          ClockOpts co; co.rim = Rgb{0.12, 0.16, 0.13}; co.out = 0.01;
          clockFace(furniture, f.x + jsSin(a) * 0.42, 0.15 + 4.1, f.z + jsCos(a) * 0.42, jsSin(a), jsCos(a), 0.36, co);
        }
        continue;
      }
      if (!model.stable && !model.fn) continue;
      const double kerb = f.kind == "stop" || f.kind == "busstop" ? 5 : 0;
      double px = f.x, pz = f.z;
      if (kerb) {
        if (signKerb.inside(px, pz, 0.3)) { px += jsCos(heading) * kerb; pz -= jsSin(heading) * kerb; }
        const CwPoint rs = signKerb.toRoadside(px, pz);
        px = rs.x; pz = rs.z;
      }
      double turn = f.kind == "billboard" ? (std::fmod(jsRound(f.x * 7 + f.z * 13), 2) != 0 ? 1 : -1) * 0.61 : 0;
      if (fine::collecting && kiosk_spots::SETTLE && (f.kind == "kiosk" || (f.kind == "column" && c.regionId == "san-francisco"))) {   // (port) its bay to the pavement, clear of everything
        const bool sfo = c.regionId == "san-francisco"; const auto p = kiosk_spots::settle(c, pointKerb, inBlock0, px, pz, sfo ? kiosk_spots::Size{1.38, .92, .80} : kiosk_spots::Size{1.35, 1.25, 1.85}, sfo); if (!p.ok && sfo && (f.kind == "kiosk" || pointKerb.whyNoFurniture(px, pz) != nullptr)) continue; if (p.ok) { px = p.x; pz = p.z; } turn = p.yaw - heading;
      }
      if (f.kind == "postbox" && parisStreet) {
        auto nrs = pointKerb.near(px, pz);
        std::stable_sort(nrs.begin(), nrs.end(), [](const CwNear& a, const CwNear& b) { return a.d < b.d; });
        if (!nrs.empty() && nrs[0].d < 25) {
          const CwSeg& s = *nrs[0].s;
          const double sx = s.bx - s.ax, sz = s.bz - s.az;
          const double t = jsMax(0, jsMin(1, ((px - s.ax) * sx + (pz - s.az) * sz) / jsOr1(sx * sx + sz * sz)));
          const double ux = px - (s.ax + sx * t), uz = pz - (s.az + sz * t);
          if (jsHypot({ux, uz}) > 0.1) turn = std::atan2(-uz, ux) - heading;
        }
      }
      if (f.kind == "busstop" && pf["busStop"].type == Json::Str && pf["busStop"].s == "paris" && f.shelter) {
        auto nrs = pointKerb.near(px, pz);
        std::stable_sort(nrs.begin(), nrs.end(), [](const CwNear& a, const CwNear& b) { return a.d < b.d; });
        if (!nrs.empty()) {
          const CwSeg& s = *nrs[0].s;
          const double sx = s.bx - s.ax, sz = s.bz - s.az;
          const double t = jsMax(0, jsMin(1, ((px - s.ax) * sx + (pz - s.az) * sz) / jsOr1(sx * sx + sz * sz)));
          turn = std::atan2(s.ax + sx * t - px, s.az + sz * t - pz) - heading;
        } else turn = M_PI / 2;
      }
      std::optional<MetroStair> stair = f.kind == "metro" && metroS == "guimard" ? metroStair(c, f.x, f.z) : std::nullopt;
      if (stair && inBlock0(stair->x, stair->z)) stair.reset();
      if (stair) {
        if (metroStairs.count(stair->key)) continue;
        metroStairs.insert(stair->key);
        px = stair->x; pz = stair->z;
        turn = stair->heading - heading;
      } else if (f.kind == "metro") {
        const P2 along{jsSin(heading), jsCos(heading)}, across{jsCos(heading), -jsSin(heading)};
        auto corners = [&](double cx, double cz) {
          std::vector<P2> out;
          for (double a : {-1.0, 1.0}) for (double cc : {-1.0, 1.0}) out.push_back({cx + along.x * a * 6.9 + across.x * cc * 2.3, cz + along.z * a * 6.9 + across.z * cc * 2.3});
          return out;
        };
        auto inLane = [&](double cx, double cz) { for (const P2& q : corners(cx, cz)) if (pointKerb.inside(q.x, q.z, 0.2)) return true; return false; };
        if (inLane(px, pz)) {
          auto nrs = pointKerb.near(px, pz);
          std::stable_sort(nrs.begin(), nrs.end(), [](const CwNear& a, const CwNear& b) { return a.d < b.d; });
          double sgn = 1;
          if (!nrs.empty()) { sgn = jsSign((px - nrs[0].s->ax) * across.x + (pz - nrs[0].s->az) * across.z); if (sgn == 0 || std::isnan(sgn)) sgn = 1; }
          bool moved = false;
          for (double kk = 1; kk <= 20 && !moved; kk++) {
            const double cx = px + across.x * sgn * 0.5 * kk, cz = pz + across.z * sgn * 0.5 * kk;
            if (!inLane(cx, cz)) { px = cx; pz = cz; moved = true; }
          }
          if (!moved) continue;  // skippedIf('road', ...) is true: the TS `continue`s here
        }
        auto inBlock = [&](double cx, double cz) {
          if (inBlock0(cx, cz)) return true;
          for (const P2& q : corners(cx, cz)) if (inBlock0(q.x, q.z)) return true;
          return false;
        };
        if (inBlock0(f.x, f.z)) continue;
        if (inBlock(px, pz)) {
          bool found = false;
          for (double kk = 1; kk <= 24 && !found; kk++) {
            for (double sg : {1.0, -1.0}) {
              const double cx = px + along.x * sg * 0.5 * kk, cz = pz + along.z * sg * 0.5 * kk;
              if (!inBlock(cx, cz) && !inLane(cx, cz)) { px = cx; pz = cz; found = true; break; }
            }
          }
          if (!found) continue;
        }
      }
      if (isGuimardEntrance && S.ediculeAt && S.ediculeAt(px, pz)) continue;   // (a landmark stands there, its name on it)
      if (f.kind == "metro") S.metroSpot[jsNumberToString(f.x) + "," + jsNumberToString(f.z)] = {px, pz, heading + turn};   // (port: after the line above; before it, the sign hung over Porte Dauphine by itself)
      if (isGuimardEntrance && S.canopyAt && S.canopyAt(f.x, f.z)) model = PlaceFn(guimardOpenEdiculeM);
      placeAny(furniture, model, px, 0.15, pz, heading + turn);
      if (f.kind == "metro" && fine::collecting && !isPanel) {   // (port) the plan of the quarter beside the stairs, on whichever side has pavement: map_board.hpp
        const double h = heading + turn, sn = jsSin(h), cs = jsCos(h); bool done = false;
        for (double al : {4.2, -4.2, 0.0}) for (double ac : {3.1, -3.1}) { if (done) continue; const double mx = px + sn * al + cs * ac, mz = pz + cs * al - sn * ac; if (pointKerb.inside(mx, mz, 0.5) || inBlock0(mx, mz)) continue; fine::mark(furniture, fine::MAP_KIOSK, mx, 0.15, mz, h + M_PI / 2); done = true; }
      }
      if (f.kind == "metro" && metroS == "guimard" && !(S.guimardAt && S.guimardAt(f.x, f.z)) && !(S.canopyAt && S.canopyAt(f.x, f.z))) {
        const double th = stair ? heading + turn + M_PI : heading, tr = stair ? 3.4 : 2.5;
        const double tx = px + jsSin(th) * tr, tz = pz + jsCos(th) * tr;
        if (!pointKerb.inside(tx, tz, 0.3)) placeModel(furniture, metroTotemM, tx, 0.15, tz, heading + M_PI / 2);
      }
      (void)isPanel;
    }
  }
  // ---- wall lamps (6733)
  std::vector<PackedEdge> aroundAll;
  for (const PackedEdge* e : T.aroundEdges) aroundAll.push_back(*e);
  const StreetIndex streets = streetIndex(aroundAll);
  const bool parisPaint = R["roadPaint"].type == Json::Str && R["roadPaint"].s == "paris";
  if (truthy(R["furniture"]["wallLamps"])) {
    if (const auto* bl = c.buildingsIn.find(k)) for (const PackedBuilding& b : *bl) {
      if ((b.minHeight ? *b.minHeight : 0) > 2) continue;
      const double top = b.height ? *b.height : (b.levels ? *b.levels * 3.3 : 12);
      if (top < 5.2) continue;
      const double lampY = jsMin(WALL_LAMP_Y, top - 1.6);
      const auto ring = unpackPoints(b.ring);
      for (size_t i = 0; i < ring.size(); i++) {
        const XZ a = ring[i], cc = ring[(i + 1) % ring.size()];
        const double ex = cc.x - a.x, ez = cc.z - a.z;
        const double len = jsHypot({ex, ez});
        if (len < 8) continue;
        const double nx = ez / len, nz = -ex / len;
        if (!facesStreet(streets, (a.x + cc.x) / 2, (a.z + cc.z) / 2, nx, nz)) continue;
        const double n = jsMax(1, std::floor(len / WALL_LAMP_PITCH));
        for (double j = 0; j < n; j++) {
          const double t = (j + 0.5) / n;
          placeModel(furniture, parisPaint ? parisWallLampM : wallLampM, a.x + ex * t + nx * 0.02, lampY, a.z + ez * t + nz * 0.02, std::atan2(nx, nz));
        }
      }
    }
  }
  // ---- wild posting (6772)
  if ((parisPaint || truthy(R["furniture"]["clutter"])) && !offFurniture) {
    const auto& WM = wp::WILD_MODELS();
    if (const auto* bl = c.buildingsIn.find(k)) for (const PackedBuilding& b : *bl) {
      if ((b.minHeight ? *b.minHeight : 0) > 0.5 || b.partOf || !wp::WILD_STYLES.count(b.style)) continue;
      if ((b.height ? *b.height : (b.levels ? *b.levels * 3.3 : 12)) < 3) continue;
      const auto ring = unpackPoints(b.ring);
      for (size_t i = 0; i < ring.size(); i++) {
        const XZ a = ring[i], cc = ring[(i + 1) % ring.size()];
        const double ex = cc.x - a.x, ez = cc.z - a.z;
        const double len = jsHypot({ex, ez});
        if (len < wp::MIN_WALL) continue;
        const double r = (double)((uint32_t)imul((double)(toInt32(b.id * 131 + (double)i) ^ 0x5bd1e995), 0x85ebca6b) % 10007) / 10007;
        if (r >= (b.noShops ? wp::RATE_BLANK : wp::RATE) * (parisPaint ? 1 : wp::SF_BOOST)) continue;
        const double nx = ez / len, nz = -ex / len;
        const double t = wp::MARGIN + std::fmod(r * 7919, 1) * (1 - 2 * wp::MARGIN);
        const double px = a.x + ex * t, pz = a.z + ez * t;
        if (!facesStreet(streets, px, pz, nx, nz)) continue;
        placeModel(furniture, WM[(size_t)std::fmod(b.id + (double)i, (double)WM.size())], px, 0, pz, std::atan2(nx, nz));
      }
    }
  }
  offDeck = nullptr;
  // ---- the street mesh (6793)
  if (furniture.indices.size() / 3 > 0 && !offFurniture) {
    drapeRigid(furniture, *c.terrain);
    for (size_t i = 0; i + 2 < furniture.normals.size(); i += 3) { auto& N = furniture.normals; const double l = std::hypot(N[i], N[i + 1], N[i + 2]); if (l > 1e-9 && std::fabs(l - 1) > 0.05) for (int j = 0; j < 3; j++) N[i + j] /= l; }   // some placed pieces keep their scale in the normal (1.2 to 3.2 long)
    T.push("street:" + k, GROUP::building, "cartoonStatic", furniture);
    if (!wires::STREET.indices.empty()) T.push("wires:" + k, GROUP::building, "wires", std::move(wires::STREET));
    wires::STREET = MeshBuilder();
    lampGlowTile(c, T, furniture);  // city.ts:6802 the lamps' pools of light and halos, after dark (lamp_glow.hpp)
  }
}

}  // namespace geo
