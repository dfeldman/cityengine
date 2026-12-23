// J5 kerbside furniture: city.ts buildSteps S10 (park lamps, stair mouths, flights, twins, the lamp/bench loop with its Paris pavement mix),
// S11 (tree pits, square benches, hydrants, fire-alarm boxes) up to `yield 'lanterns'` (4913-5276) and S13 (kerb barriers 5731, signals 5759-5811),
// plus lamp-rules.ts / city.ts lampRuleFor (2765) and traffic-islands.ts islandSpot. Everything writes into ONE furniture builder in source order;
// the J6/J7 sections that sit between S11 and S13 (lanterns, clutter, tourist strip, bollards, railings, garden) are NOT here, so S13 is compared on its own range.
#pragma once
#include "greens.hpp"
#include "tune.hpp"
#include "carriageways.hpp"
#include "lamp_glow.hpp"
#include "city_state.hpp"
#include "models.hpp"
#include "paris_furniture.hpp"
#include "sf_furniture.hpp"
#include "square_benches.hpp"
#include "tile_build.hpp"
#include "us_furniture.hpp"

namespace geo {

// ---- traffic-islands.ts:120-189 ----
namespace islands {
TUNE(double, SNAP_REACH, 3.5); TUNE(double, POST_INSET, 0.45); TUNE(double, CELL, 50);  // :120 :124 :127
struct Ring { std::vector<P2> pts; double x0, z0, x1, z1; };
inline std::map<std::string, std::vector<std::shared_ptr<Ring>>>& grid() { static std::map<std::string, std::vector<std::shared_ptr<Ring>>> g; return g; }
inline std::string gk(double a, double b) { return jsNumberToString(a) + "," + jsNumberToString(b); }
inline void setIslandRings(const std::vector<std::vector<double>>& islands) {  // :133
  grid().clear();
  for (const auto& flat : islands) {
    std::vector<P2> pts;
    for (size_t i = 0; i + 1 < flat.size(); i += 2) pts.push_back({flat[i], flat[i + 1]});
    if (pts.size() < 3) continue;
    double a = 0;
    for (size_t i = 0; i < pts.size(); i++) { const P2& p = pts[i]; const P2& q = pts[(i + 1) % pts.size()]; a += p.x * q.z - q.x * p.z; }
    if (!(a > 0)) std::reverse(pts.begin(), pts.end());
    auto ring = std::make_shared<Ring>();
    ring->pts = pts; ring->x0 = INFINITY; ring->z0 = INFINITY; ring->x1 = -INFINITY; ring->z1 = -INFINITY;
    for (const P2& p : pts) { ring->x0 = jsMin(ring->x0, p.x); ring->x1 = jsMax(ring->x1, p.x); ring->z0 = jsMin(ring->z0, p.z); ring->z1 = jsMax(ring->z1, p.z); }
    for (double gx = std::floor((ring->x0 - SNAP_REACH) / CELL); gx <= std::floor((ring->x1 + SNAP_REACH) / CELL); gx++)
      for (double gz = std::floor((ring->z0 - SNAP_REACH) / CELL); gz <= std::floor((ring->z1 + SNAP_REACH) / CELL); gz++) grid()[gk(gx, gz)].push_back(ring);
  }
}
inline std::optional<P2> islandSpot(double x, double z, double reach = SNAP_REACH) {  // :160
  auto it = grid().find(gk(std::floor(x / CELL), std::floor(z / CELL)));
  if (it == grid().end()) return std::nullopt;
  bool have = false; double bd = 0; P2 bq{}, bn{}; const Ring* br = nullptr;
  for (const auto& rp : it->second) {
    const Ring& r = *rp;
    if (x < r.x0 - reach || x > r.x1 + reach || z < r.z0 - reach || z > r.z1 + reach) continue;
    for (size_t i = 0; i < r.pts.size(); i++) {
      const P2 a = r.pts[i], b = r.pts[(i + 1) % r.pts.size()];
      const double dx = b.x - a.x, dz = b.z - a.z, L2 = jsOr1(dx * dx + dz * dz);
      const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / L2));
      const P2 q{a.x + dx * t, a.z + dz * t};
      const double d = jsHypot({x - q.x, z - q.z});
      const double L = std::sqrt(L2);
      if (!have || d < bd) { have = true; bd = d; bq = q; bn = {-dz / L, dx / L}; br = &r; }
    }
  }
  if (!have) return std::nullopt;
  auto inside = [](const std::vector<P2>& r, double px, double pz) {
    bool c = false;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) { const P2 a = r[i], b = r[j]; if ((a.z > pz) != (b.z > pz) && px < ((b.x - a.x) * (pz - a.z)) / (b.z - a.z) + a.x) c = !c; }
    return c;
  };
  const bool isIn = inside(br->pts, x, z);
  if (isIn && bd >= POST_INSET) return P2{x, z};
  if (!isIn && bd > reach) return std::nullopt;
  for (double k : {1.0, 0.5, 0.25}) {
    const P2 p{bq.x + bn.x * POST_INSET * k, bq.z + bn.z * POST_INSET * k};
    if (inside(br->pts, p.x, p.z)) return p;
  }
  return std::nullopt;
}
}  // namespace islands

// ---- lamp-rules.ts ----
struct LampRule {
  std::string label; std::vector<std::string> streets; double box[4]; const Model* model; double pitch; std::string at;
  std::optional<double> inset; bool paired = false, noPoles = false;
};
inline const std::vector<LampRule>& LAMP_RULES() {
  static const std::vector<LampRule> r = {
    {"dragon-lamps", {"Grant Avenue"}, {37.7900, -122.4090, 37.7985, -122.4050}, &dragonLampM, 30, "walk", std::nullopt, true, true},
    {"champs-elysees", {"Avenue des Champs-\xC3\x89lys\xC3\xA9""es"}, {48.8650, 2.2940, 48.8745, 2.3110}, &champsElyseesMastM, 30, "kerb", 3.0, true, false},
    {"marechaux", {"Boulevard Lefebvre", "Boulevard Brune", "Boulevard Jourdan", "Boulevard Kellermann", "Boulevard Mass\xC3\xA9na", "Boulevard Poniatowski", "Boulevard Soult",
      "Boulevard Davout", "Boulevard Mortier", "Boulevard S\xC3\xA9rurier", "Boulevard Macdonald", "Boulevard Ney", "Boulevard Bessi\xC3\xA8res", "Boulevard Berthier",
      "Boulevard Gouvion-Saint-Cyr", "Boulevard Lannes", "Boulevard Victor"}, {48.815, 2.25, 48.905, 2.42}, &marechauxMastM, 28, "kerb", std::nullopt, false, false},
  };
  return r;
}
// city.ts:2765 lampRuleFor
inline const LampRule* lampRuleFor(City& c, const PackedEdge& e, const std::vector<XZ>& pts) {
  if (!e.name || !c.proj || pts.empty()) return nullptr;
  struct Loc { const LampRule* rule; double x0, z0, x1, z1; };
  static std::map<const City*, std::vector<Loc>> cache;
  auto& loc = cache[&c];
  if (loc.empty()) {
    for (const LampRule& rule : LAMP_RULES()) {
      const Point a = c.proj->toLocal({rule.box[0], rule.box[1]}), b = c.proj->toLocal({rule.box[2], rule.box[3]});
      loc.push_back({&rule, jsMin(a.x, b.x), jsMin(a.z, b.z), jsMax(a.x, b.x), jsMax(a.z, b.z)});
    }
  }
  const XZ m = pts[pts.size() >> 1];
  for (const Loc& r : loc)
    if (std::find(r.rule->streets.begin(), r.rule->streets.end(), *e.name) != r.rule->streets.end() && m.x >= r.x0 && m.x <= r.x1 && m.z >= r.z0 && m.z <= r.z1) return r.rule;
  return nullptr;
}

inline double jsMod(double a, double b) { return std::fmod(a, b); }  // JS `%`
inline bool truthy(const Json& j) { return j.type == Json::Bool ? j.b : j.type == Json::Num ? (j.n != 0 && !std::isnan(j.n)) : j.type == Json::Str ? !j.s.empty() : (j.type == Json::Arr || j.type == Json::Obj); }
inline std::string fkey(double a, double b) { return jsNumberToString(a) + "," + jsNumberToString(b); }
TUNE(double, BED_IN_ROAD, 2.6); TUNE(double, BED_PARK, 4.0); TUNE(double, BED_ROAD_Y, 0.04); TUNE(double, TURF_PUSH, 5.0); TUNE(double, TURF_Y, 0.06); TUNE(int, TURF_MOST, 3000);   // m into the carriageway a bed may stand; its height there; lawn borders: pushed back off the paving at most, height, pieces a tile
inline bool plantOld() { static const bool o = std::getenv("GP_PLANTOLD") != nullptr; return o; }   // (A/B)
TUNE(double, BED_REACH, 3.2); TUNE(double, PIT_LIFT, 0.02);   // (port) m behind the mapped pavement where a street tree still has its bed
TUNE(double, SEPARATE_WALK, 2.4); TUNE(double, SF_ARTERIAL_WIDTH, 13);  // city.ts:575 :587 :591
inline double poleHash(double a, double b) { return (double)((uint32_t)imul(toInt32(a) ^ imul(b, 0x27d4eb2d), 0x9e3779b1) % 1000) / 1000; }  // city.ts:583
inline bool streetHasPoles(const PackedEdge& e, double total) { return e.kind == "residential" && total > 40 && poleHash(e.id, 11) < 0.7; }

/** a placement of a per-call closure (TS: a fresh function each time, so placeModel's memo never hits): build it, place it, forget its memo entry */
inline void placeClosure(MeshBuilder& out, const std::string& name, std::function<void(MeshBuilder&)> fn, double x, double y, double z, double heading) {
  const Model m{name, std::move(fn), false, {}};
  placeModel(out, m, x, y, z, heading);
  auto it = MODEL_MEMO.find(&m);
  if (it != MODEL_MEMO.end()) { AFFICHES.erase(&it->second); fine::MEMO.erase(&it->second); MODEL_MEMO.erase(it); }
}

struct FSeg { XZ a, b; double clear; };
struct FTwin { double id; std::vector<XZ> pts; };
struct SignalHeadOut { double nodeId = 0, edgeId = 0, facing = 0, scale = 1; std::vector<V3> at; std::string ped; };
struct BenchAt { std::string model; double x, z, heading; };      // people: where the benches stand, for those who sit on them (cast_sitting.hpp)
struct FurnitureOut {
  MeshBuilder furniture;
  std::vector<BenchAt> benches;
  size_t lanternsNv = 0, lanternsNi = 0;  // after S10+S11 (`yield 'lanterns'`)
  size_t padsNv = 0, padsNi = 0;          // before S13's signals (`yield 'pads'`), after the kerb barriers
  size_t endNv = 0, endNi = 0;            // after S13
  std::vector<SignalHeadOut> heads;
  std::vector<PackedEdge> kerbEdges;      // owned copy for Carriageways
  std::map<std::string, std::vector<FTwin>> twins;  // S10's same-name ways round the tile (insideTwin)
  std::vector<FSeg> deckSegs;             // viaduct-top walks (S10)
  std::unique_ptr<Carriageways> signalKerb;
};

/** S10 + S11 (city.ts:4913-5275) */
inline void furnitureS10S11(City& c, TileBuild& T, FurnitureOut& F) {
  MeshBuilder& furniture = F.furniture;
  AFFICHES.erase(&furniture); LAMP_SINK.erase(&furniture); RIGID[&furniture] = {};
  if (glowWanted() || LAMP_PLACES) LAMP_SINK[&furniture] = {};  // city.ts:4918 `if (glowWanted()) LAMP_SINK.set(furniture, [])` (lamp_glow.hpp; NIGHT is 0 unless the caller sets LAMP_NIGHT)
  const Json& R = c.region;
  const Json& RF = R["furniture"];
  const Json& PF = R["pointFurniture"];
  const double ktx = T.tx, ktz = T.tz;
  const bool offFurniture = c.off.count("furniture") > 0;
  for (const PackedEdge* e : T.aroundEdges) if (!c.raisedIds.has(e->id)) F.kerbEdges.push_back(*e);
  const Carriageways kerbside(F.kerbEdges);
  F.signalKerb.reset(new Carriageways(F.kerbEdges));
  auto skippedIf = [](const char* why) { return why != nullptr; };
  // park lamps (4935)
  for (const PackedEdge* ep : T.groundEdges) {
    const PackedEdge& e = *ep;
    if (!e.park || e.foot || offFurniture) continue;
    if (!truthy(RF["lampPosts"])) continue;
    const auto pts = unpackPoints(e.points);
    const double side = jsMod(e.id, 2) == 0 ? 1 : -1;
    const double off = e.width / 2 + 1.4;
    double acc = 20 + jsMod(e.id, 31);
    double n = 0;
    for (size_t i = 1; i < pts.size(); i++) {
      const double dx = pts[i].x - pts[i - 1].x, dz = pts[i].z - pts[i - 1].z, seg = jsHypot({dx, dz});
      while (acc < seg) {
        const double t = acc / seg;
        const double px = pts[i - 1].x + dx * t + (-dz / seg) * off * side;
        const double pz = pts[i - 1].z + dz * t + (dx / seg) * off * side;
        if (!skippedIf(kerbside.whyNoFurniture(px, pz))) placeModel(furniture, lampPostM, px, 0.15, pz, std::atan2(dx, dz) + (side > 0 ? M_PI : 0));
        acc += 70 + jsMod(e.id + n, 23);
        n++;
      }
      acc -= seg;
    }
  }
  // stair mouths (4966)
  std::vector<XZ> stairMouths;
  for (const PackedEdge* ep : T.groundEdges) {
    if (ep->kind != "steps") continue;
    const auto q = unpackPoints(ep->points);
    if (!q.empty()) { stairMouths.push_back(q.front()); stairMouths.push_back(q.back()); }
  }
  // flights and viaduct-top walks (4979)
  using Seg = FSeg;
  std::vector<Seg> flights;
  std::vector<Seg>& deckSegs = F.deckSegs;
  std::set<std::string> elevated;
  if (R["elevatedWalks"].type == Json::Arr) for (const Json& w : R["elevatedWalks"].a) if (w["name"].type == Json::Str) elevated.insert(w["name"].s);
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const auto* l = c.edgesIn.find(fkey(ktx + dx, ktz + dz));
    if (!l) continue;
    for (const PackedEdge& e : *l) {
      const bool raised = e.name && elevated.count(*e.name);
      if (e.kind != "steps" && !raised) continue;
      const auto q = unpackPoints(e.points);
      for (size_t i = 1; i < q.size(); i++) (raised ? deckSegs : flights).push_back({q[i - 1], q[i], raised ? VIADUCT_CLEAR : jsOr1(e.width) / 2 + 1});
    }
  }
  auto nearSeg = [](const std::vector<Seg>& v, double x, double z) {
    for (const Seg& s : v) {
      const double dx = s.b.x - s.a.x, dz = s.b.z - s.a.z;
      const double t = jsMax(0, jsMin(1, ((x - s.a.x) * dx + (z - s.a.z) * dz) / jsOr1(dx * dx + dz * dz)));
      if (jsHypot({s.a.x + dx * t - x, s.a.z + dz * t - z}) < s.clear) return true;
    }
    return false;
  };
  if (!deckSegs.empty()) { auto ds = std::make_shared<std::vector<Seg>>(deckSegs); offDeck = [ds, nearSeg](double x, double z) { return nearSeg(*ds, x, z); }; }
  else offDeck = nullptr;
  auto nearStairMouth = [&](double x, double z) {
    for (const XZ& m : stairMouths) if (std::fabs(m.x - x) < 6 && std::fabs(m.z - z) < 6) return true;
    return nearSeg(flights, x, z);
  };
  // twins (5013)
  using Twin = FTwin;
  auto& twins = F.twins;
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    const auto* l = c.edgesIn.find(fkey(ktx + dx, ktz + dz));
    if (!l) continue;
    for (const PackedEdge& o : *l) {
      if (o.foot || !o.name || o.name->empty() || o.kind == "cycleway") continue;
      twins[*o.name].push_back({o.id, unpackPoints(o.points)});
    }
  }
  auto segDist = [](const std::vector<XZ>& pts, double x, double z) {
    double d = INFINITY;
    for (size_t i = 1; i < pts.size(); i++) {
      const XZ a = pts[i - 1]; const double dx = pts[i].x - a.x, dz = pts[i].z - a.z;
      const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz == 0 ? 1e-9 : dx * dx + dz * dz)));
      d = jsMin(d, jsHypot({a.x + dx * t - x, a.z + dz * t - z}));
    }
    return d;
  };
  auto insideTwin = [&](const PackedEdge& e, const std::vector<XZ>& own, double x, double z) {
    if (!e.name || e.name->empty()) return false;
    const double mine = segDist(own, x, z);
    auto it = twins.find(*e.name);
    if (it == twins.end()) return false;
    for (const Twin& o : it->second) if (o.id != e.id && segDist(o.pts, x, z) < mine + 1) return true;
    return false;
  };
  // the lamp/bench loop (5041)
  const bool parisSeats = R["roadPaint"].type == Json::Str && R["roadPaint"].s == "paris";
  const bool sfLights = truthy(RF["clutter"]);
  for (const PackedEdge* ep : T.groundEdges) {
    const PackedEdge& e = *ep;
    if (e.foot) continue;
    const bool separate = truthy(RF["boulevardLamps"]) && e.walk > 0.5 && e.walk < 0.7 && e.width >= 7;
    if (e.walk < 1.2 && !separate) continue;
    const double walk = separate ? SEPARATE_WALK : e.walk;
    const auto pts = unpackPoints(e.points);
    const LampRule* rule = lampRuleFor(c, e, pts);
    const double off = rule && rule->inset ? e.width / 2 + *rule->inset : rule && rule->at == "kerb" ? e.width / 2 + 0.45 : e.width / 2 + walk * 0.55;
    double plen = 0;
    for (size_t i = 1; i < pts.size(); i++) plen += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
    const bool market = truthy(PF["american"]) && e.name && *e.name == "Market Street";
    const bool poled = sfLights && onSurface(e) && streetHasPoles(e, plen) && !(rule && rule->noPoles);
    const Model& sfLight = e.width >= SF_ARTERIAL_WIDTH ? sfSteelLightM : sfConcreteLightM;
    double acc = 8 + jsMod(e.id, 11);
    double n = 0;
    for (size_t i = 1; i < pts.size(); i++) {
      const double dx = pts[i].x - pts[i - 1].x, dz = pts[i].z - pts[i - 1].z, seg = jsHypot({dx, dz});
      while (acc < seg) {
        const double t = acc / seg;
        const double side = jsMod(n, 2) == 0 ? 1 : -1;
        double px = pts[i - 1].x + dx * t + (-dz / seg) * off * side;
        double pz = pts[i - 1].z + dz * t + (dx / seg) * off * side;
        const double heading = std::atan2(dx, dz) + (side > 0 ? M_PI : 0);
        const auto isle = islands::islandSpot(px, pz);
        if (isle) { px = isle->x; pz = isle->z; }
        if (!isle && (skippedIf(kerbside.whyNoFurniture(px, pz, market ? 7 : 4)) || (!rule && insideTwin(e, pts, px, pz)))) {
          acc += rule ? rule->pitch : market ? 15 : 22 + jsMod(e.id + n, 9); n++; continue;
        }
        if (jsMod(e.id + n, parisSeats ? 10 : 14) == 0 && walk >= 2.5) {
          if (truthy(RF["benches"]) && !nearStairMouth(px, pz)) { const double h = std::atan2(dz * side, -dx * side); placeModel(furniture, parisSeats ? parisBenchM : benchM, px, 0.15, pz, h); F.benches.push_back({parisSeats ? "parisBench" : "bench", px, pz, h}); }   // people
        } else if (rule && (truthy(RF["lampPosts"]) || truthy(RF["boulevardLamps"])) && !nearStairMouth(px, pz)) {
          placeModel(furniture, *rule->model, px, 0.15, pz, heading);
          const double ox = pts[i - 1].x + dx * t + (dz / seg) * off * side, oz = pts[i - 1].z + dz * t - (dx / seg) * off * side;
          if (rule->paired && !skippedIf(kerbside.whyNoFurniture(ox, oz))) placeModel(furniture, *rule->model, ox, 0.15, oz, heading + M_PI);
        } else if (truthy(RF["lampPosts"]) && !nearStairMouth(px, pz)) {
          if (market) placeModel(furniture, pathOfGoldM, px, 0.15, pz, heading);
          else if (!sfLights) placeModel(furniture, lampPostM, px, 0.15, pz, heading);
          else if (!poled) {
            const double kx = pts[i - 1].x + dx * t + (-dz / seg) * (e.width / 2 + 0.45) * side;
            const double kz = pts[i - 1].z + dz * t + (dx / seg) * (e.width / 2 + 0.45) * side;
            placeModel(furniture, sfLight, kx, 0.15, kz, heading);
          }
        } else if (truthy(RF["boulevardLamps"]) && walk >= 1.8 && !nearStairMouth(px, pz)) {
          placeModel(furniture, e.width >= 10 && walk >= 3.5 && jsMod(e.id, 2) == 0 ? parisLampConsoleM : jsMod(e.id + n, (double)TAPED.every) == 1 ? parisLampTapedM : parisLampM, px, 0.15, pz, heading);
        }
        const double pitch = rule ? rule->pitch : market ? 15 : 22 + jsMod(e.id + n, 9);
        if (truthy(RF["boulevardLamps"]) && acc + pitch / 2 < seg) {
          const double tm = (acc + pitch / 2) / seg;
          const double mx = pts[i - 1].x + dx * tm + (-dz / seg) * off * side;
          const double mz = pts[i - 1].z + dz * tm + (dx / seg) * off * side;
          const double h = (double)((uint32_t)imul(toInt32(e.id * 31 + n) ^ toInt32(0x9e3779b9), 0x85ebca6b) % 1000) / 1000;
          int which = h < 0.3 && e.width >= 5 && walk >= 1.8 ? 1 : h < 0.42 && walk >= 2.8 ? 2 : h < 0.54 && walk >= 3.2 ? 3 : 0;
          if (which && !skippedIf(kerbside.whyNoFurniture(mx, mz, 4)) && !insideTwin(e, pts, mx, mz) && !nearStairMouth(mx, mz)) {
            if (which == 1) placeModel(furniture, horodateurM, mx, 0.15, mz, heading);
            else if (which == 2) { const double sd = e.id * 7 + n; placeClosure(furniture, "sucette", [sd](MeshBuilder& o) { sucette(o, sd); }, mx, 0.15, mz, heading); }
            else { const double sd = e.id * 13 + n; placeClosure(furniture, "jardiniere", [sd](MeshBuilder& o) { jardiniere(o, sd); }, mx, 0.15, mz, heading); }
          }
        }
        acc += pitch;
        n++;
      }
      acc -= seg;
    }
  }
  // tree pits (5142)
  const auto PIT_Y = [] { return fine::collecting ? 0.15 + PIT_LIFT : 0.15; };   // (port: the drawn pavement may stand a few cm off)
  if (!offFurniture) {
    const bool paris = truthy(PF["parisStreet"]); const auto* pl = c.plantingsIn.find(T.k);
    if (pl) for (size_t i = 0; i + 4 < pl->size(); i += 5) {
      if ((*pl)[i + 4] != 0) continue;
      const double x = (*pl)[i], z = (*pl)[i + 1]; bool inRoad = false;
      if (!kerbside.onPavement(x, z)) {   // (port) a boulevard's planes stand behind the mapped 1.8 m: a bed or grille there too, unless the tree is on grass
        static const bool wide = std::getenv("GP_NOGREENS") == nullptr; bool ok = false; if (!wide || !fine::collecting) continue;
        if (!plantOld()) { ok = !kerbside.inside(x, z, -BED_IN_ROAD); inRoad = kerbside.inside(x, z, 0.0); }   // every tree on hard ground: squares, wide paving, San Francisco's setbacks, trees in the parking lane; none in the driven middle
        else if (!paris || kerbside.inside(x, z, 0.9)) continue;
        for (const CwNear& n : kerbside.near(x, z)) if (n.s->walk >= 1.2 && n.d <= n.s->half + n.s->walk + BED_REACH) ok = true;
        if (const auto* l = c.areasIn.find(T.k); ok && l) for (const auto& a : *l) if ((a.kind == "grass" || (a.kind == "park" && (plantOld() || !kerbside.onPaving(x, z, BED_PARK))) || a.kind == "wood" || a.kind == "garden" || a.kind == "sand") && pointInFlatRing(a.ring, x, z)) { ok = false; break; }
        if (!ok) continue; }
      const double h = (double)((uint32_t)imul(toInt32(jsRound(x * 7 + z * 13)) ^ toInt32(0x9e3779b9), 0x85ebca6b) % 1000) / 1000;
      // (port) a third have the cast grille, some with its guard; the rest an open bed, planted here and there. San Francisco has beds only
      const double h2 = (double)((uint32_t)imul(toInt32(jsRound(x * 31 + z * 5)), 0x85ebca6b) % 1000) / 1000; static const bool old = std::getenv("GP_NOGREENS") != nullptr; const bool grille = paris && h < 0.40 && !inRoad;
      if (grille || old || !fine::collecting) { if (paris) placeModel(furniture, treePit(h < (old ? 0.33 : 0.16)), x, PIT_Y(), z, c.streetBearing(x, z)); continue; }
      placeClosure(furniture, "treeBed", [=](MeshBuilder& o) {
        fine::mark(o, inRoad ? (paris ? fine::BED_SETTS : fine::BED_BRICK) : paris ? (h < 0.75 ? fine::BED_STEEL : fine::BED_SETTS) : h < 0.65 ? fine::BED_BRICK : fine::BED_STEEL); const int n = h2 < 0.34 ? 5 + (int)(h2 * 20) : (int)(h2 * 3.4);
        for (int k = 0; k < n; k++) { const double a = h * 40 + k * 2.4, d = 0.34 + 0.16 * std::fmod(h2 * 7 + k * 0.37, 1.0), q = std::fmod(h * 13 + k * 0.61, 1.0); const int g = h2 < 0.34 ? (const int[]){greens::PERIWINKLE, greens::FERN_B, greens::SHRUB_C, greens::PERIWINKLE_B, greens::GAZANIA}[(k + (int)(h * 50)) % 5] : (const int[]){greens::WEED, greens::DANDELION, greens::SORREL, greens::WEED_B}[(int)(q * 3.99)]; const double s = g == greens::FERN_B ? 0.6 : g == greens::GAZANIA ? 2.0 : g == greens::SHRUB_C ? 0.8 : 1.3; greens::put(o, g, std::cos(a) * d, 0.035, std::sin(a) * d, a * 3, s * (0.8 + 0.5 * q), s * (0.8 + 0.5 * q)); }
      }, x, inRoad ? BED_ROAD_Y : PIT_Y(), z, c.streetBearing(x, z));
    }
  }
  // (port) the lawns' borders near the rider: a metre of ragged turf at a time (furniture_fine2.hpp turfEdge)
  if (const auto* l = c.areasIn.find(T.k); l && fine::collecting && !offFurniture && !plantOld()) {
    const double tile = c.index["tile"].n; int made = 0; const auto lawn = [](const AreaIn& a) { return (a.kind == "grass" || a.kind == "garden") && !(a.surface && !a.surface->empty()) && !a.brick; };   // (a park's ring is often drawn as paving: no turf along it)
    const auto seam = [&](double a, double b) { return std::fabs(a - b) < 0.02 && std::fabs(a - std::round(a / tile) * tile) < 0.05; };   // the cut between two tiles is no border
    for (const AreaIn& a : *l) { if (!lawn(a)) continue; const auto r = unpackPoints(a.ring);
      for (size_t i = 0; i < r.size() && made < TURF_MOST; i++) { const auto &p = r[i], &q = r[(i + 1) % r.size()]; const double dx = q.x - p.x, dz = q.z - p.z, len = std::hypot(dx, dz); if (len < 0.4 || seam(p.x, q.x) || seam(p.z, q.z)) continue;
        const int n = (int)jsMax(1, std::round(len)); double nx = -dz / len, nz = dx / len; if (!pointInFlatRing(a.ring, p.x + dx / 2 + nx * 0.2, p.z + dz / 2 + nz * 0.2)) { nx = -nx; nz = -nz; }
        for (int k = 0; k < n && made < TURF_MOST; k++) { double x = p.x + dx * (k + 0.5) / n, z = p.z + dz * (k + 0.5) / n; double in = 0; bool paved = kerbside.onPaving(x - nx * 0.3, z - nz * 0.3, 0.0); while (in < TURF_PUSH && kerbside.onPaving(x + nx * in, z + nz * in, 0.0)) { in += 0.15; paved = true; }
          if (in >= TURF_PUSH) continue; x += nx * in; z += nz * in; if (!pointInFlatRing(a.ring, x + nx * 0.25, z + nz * 0.25)) continue;
          bool twice = false; for (const AreaIn& b : *l) if (&b != &a && lawn(b) && pointInFlatRing(b.ring, x - nx * 0.4, z - nz * 0.4)) { twice = true; break; } if (twice) continue;   // green on both sides
          const int kind = made++ & 1 ? fine::TURF_EDGE_B : fine::TURF_EDGE; placeClosure(furniture, "turfEdge", [=](MeshBuilder& o) { fine::mark(o, kind); }, x, paved ? PIT_Y() : TURF_Y, z, std::atan2(nx, nz)); } } }
    if (made && std::getenv("GP_TERDEBUG")) std::fprintf(stderr, "TURF %s: %d m\n", T.k.c_str(), made);
  }
  // the squares' benches (5156)
  if (truthy(PF["parisStreet"]) && !offFurniture && c.proj) {
    std::vector<std::vector<P2>> houses;
    if (const auto* bl = c.buildingsIn.find(T.k)) for (const PackedBuilding& b : *bl) { std::vector<P2> r; for (const XZ& p : unpackPoints(b.ring)) r.push_back({p.x, p.z}); houses.push_back(std::move(r)); }
    static const std::vector<double> none;
    const auto* trp = c.plantingsIn.find(T.k);
    const std::vector<double>& trees = trp ? *trp : none;
    auto onTree = [&](double x, double z) { for (size_t i = 0; i + 4 < trees.size(); i += 5) if (std::fabs(trees[i] - x) < 1.6 && std::fabs(trees[i + 1] - z) < 1.6) return true; return false; };
    std::vector<SquareArea> paved; std::vector<std::vector<P2>> holes;
    if (const auto* al = c.areasIn.find(T.k)) for (const AreaIn& a : *al) if (a.kind == "paved") {
      SquareArea sa; for (const XZ& p : unpackPoints(a.ring)) sa.ring.push_back({p.x, p.z});
      paved.push_back(std::move(sa));
      for (const Flat& h : a.holes) { std::vector<P2> r; for (const XZ& p : unpackPoints(h)) r.push_back({p.x, p.z}); holes.push_back(std::move(r)); }
    }
    squareBenches(paved, c.proj->origin, [&](double x, double z) {
      if (kerbside.inside(x, z, 1)) return false;
      for (auto& r : houses) if (insideRing(r, x, z)) return false;
      for (auto& r : holes) if (insideRing(r, x, z)) return false;
      return !onTree(x, z);
    }, [&](const Model& m, double x, double z, double heading) { placeModel(furniture, m, x, 0.15, z, heading); F.benches.push_back({m.name, x, z, heading}); });   // people
  }
  // hydrants (5173)
  if (truthy(R["hydrants"])) {
    const Carriageways roads(F.kerbEdges);
    const Json& paint = R["hydrantPaint"];
    std::optional<Rgb> body; std::vector<std::pair<Rgb, double>> tops; double weight = 0;
    if (paint.type == Json::Obj) {
      body = hexRgb(paint["body"].s);
      for (const Json& t : paint["tops"].a) { tops.push_back({hexRgb(t.a[0].s), t.a[1].n}); weight += t.a[1].n; }
    }
    for (const PackedEdge* ep : T.groundEdges) {
      const PackedEdge& e = *ep;
      if (e.foot || e.walk < 1.5) continue;
      const auto pts = unpackPoints(e.points);
      const double off = e.width / 2 + 0.3;
      double total = 0;
      for (size_t i = 1; i < pts.size(); i++) total += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
      double acc = 20 + jsMod(e.id, 23), run = 0, n = 0;
      for (size_t i = 1; i < pts.size(); i++) {
        const double dx = pts[i].x - pts[i - 1].x, dz = pts[i].z - pts[i - 1].z, seg = jsHypot({dx, dz});
        while (acc < seg) {
          if (run + acc > total - 12) break;
          const double t = acc / seg;
          const double side = jsMod(e.id + n, 2) == 0 ? 1 : -1;
          const double hx = pts[i - 1].x + dx * t + (-dz / seg) * off * side;
          const double hz = pts[i - 1].z + dz * t + (dx / seg) * off * side;
          if (!skippedIf(roads.whyNoFurniture(hx, hz))) {
            const double k = e.id * 7 + n;
            placeClosure(furniture, "paintHydrant", [=](MeshBuilder& b) {
              if (!body) { hydrant(b); return; }
              double r = ((double)(uint32_t)imul(toInt32(k) ^ toInt32(0x9e3779b9), 0x85ebca6b) / 4294967296.0) * weight;
              Rgb top = tops.empty() ? *body : tops[0].first;
              for (const auto& cw : tops) { if (r < cw.second) { top = cw.first; break; } r -= cw.second; }
              hydrant(b, *body, top);
            }, hx, 0.15, hz, std::atan2(dx, dz));
          }
          acc += 60; n++;
        }
        acc -= seg; run += seg;
      }
    }
  }
  // fire alarm boxes OSM has not mapped (5225)
  const double fill = truthy(PF["callBox"]) ? (PF["callBoxFill"].type == Json::Num ? PF["callBoxFill"].n : 0) : 0;
  if (fill > 0) {
    const Model& boxModel = PF["callBox"].type == Json::Str && PF["callBox"].s == "nyc" ? nycFireAlarmBoxM : sfFireAlarmBoxM;
    const Carriageways roads(F.kerbEdges);
    std::vector<XZ> mapped;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++)
      if (const auto* l = c.pointsIn.find(fkey(ktx + dx, ktz + dz))) for (const PackedFurniture& f : *l) if (f.kind == "callbox") mapped.push_back({f.x, f.z});
    auto hash = [](double a, double b) { return (double)((uint32_t)imul(toInt32(a) ^ imul(b, 0x27d4eb2d), 0x9e3779b1) % 10000) / 10000; };
    auto pick = [&](const Junction& j) -> std::optional<double> {
      int drv = 0; for (const Arm& a : j.arms) if (!a.foot && !a.raised) drv++;
      if (j.park || drv < 3) return std::nullopt;
      const double h = hash(jsRound(j.at.x), jsRound(j.at.z));
      return h < fill ? std::optional<double>(h) : std::nullopt;
    };
    struct Picked { double x, z, h; };
    std::vector<Picked> picked;
    for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++)
      if (const auto* l = c.nodesIn.find(fkey(ktx + dx, ktz + dz))) for (double id : *l) { const Junction& j = c.nodes.at(id); const auto h = pick(j); if (h) picked.push_back({j.at.x, j.at.z, *h}); }
    if (const auto* l = c.nodesIn.find(T.k)) for (double id : *l) {
      const Junction& j = c.nodes.at(id);
      const auto hp = pick(j);
      if (!hp) continue;
      const double h = *hp;
      bool skip = false;
      for (const Picked& q : picked) if (q.h < h && jsHypot({q.x - j.at.x, q.z - j.at.z}) < 50) { skip = true; break; }
      if (skip) continue;
      for (const XZ& m : mapped) if (jsHypot({m.x - j.at.x, m.z - j.at.z}) < 60) { skip = true; break; }
      if (skip) continue;
      std::vector<const Arm*> streets;
      for (const Arm& a : j.arms) if (!a.foot && !a.raised) streets.push_back(&a);
      std::stable_sort(streets.begin(), streets.end(), [](const Arm* a, const Arm* b) { return a->edgeId < b->edgeId; });
      const double hx = jsRound(j.at.x), hz = jsRound(j.at.z);
      const double h2 = hash(hz + 7, hx - 3);
      for (double t = 0; t < (double)streets.size() * 2; t++) {
        const Arm& arm = *streets[(size_t)jsMod(std::floor(h2 * (double)streets.size() * 2) + t, (double)streets.size())];
        const double side = jsMod(std::floor(h2 * 1000) + t, 2) != 0 ? 1 : -1;
        const PackedEdge* e = nullptr;
        for (const PackedEdge& q : F.kerbEdges) if (q.id == arm.edgeId) { e = &q; break; }
        if (!e || e->foot || e->walk < 1.5) continue;
        const double s = j.radius + 2.5, off = arm.half + 0.45;
        const double px = j.at.x + arm.ux * s - arm.uz * off * side;
        const double pz = j.at.z + arm.uz * s + arm.ux * off * side;
        if (roads.whyNoFurniture(px, pz) != nullptr || insideTwin(*e, unpackPoints(e->points), px, pz) || nearStairMouth(px, pz)) continue;
        placeModel(furniture, boxModel, px, 0.15, pz, std::atan2(arm.uz * side, -arm.ux * side));
        break;
      }
    }
  }
  F.lanternsNv = furniture.positions.size() / 3; F.lanternsNi = furniture.indices.size();
}

/** S13 (city.ts:5731-5811): Paris's kerb barriers, then the traffic signals. `padsNv` marks where the signals begin. */
inline void furnitureS13(City& c, TileBuild& T, FurnitureOut& F) {
  MeshBuilder& furniture = F.furniture;
  const Json& R = c.region;
  const Carriageways& signalKerb = *F.signalKerb;
  const auto lights = c.lightsIn(T.k);
  std::set<double> lit(lights.items.begin(), lights.items.end());
  if (truthy(R["furniture"]["bollards"]) && R["roadPaint"].type == Json::Str && R["roadPaint"].s == "paris") {
    for (double id : T.pads) {
      const Junction* n = c.nodes.find(id);
      if (!n) continue;
      std::vector<const Arm*> drive;
      for (const Arm& a : n->arms) if (!a.foot && a.half >= 3) drive.push_back(&a);
      if (drive.size() < 3 || (!lit.count(id) && toUint32(id * 2654435761.0) % 10 >= 4) || n->walk < 2) continue;
      for (const Arm* a : drive) for (double side : {-1.0, 1.0}) {
        const double kerb = (a->half + 0.4) * side;
        for (int i = 0; i < 7; i++) {
          const double s0 = n->radius + 4.8 + i * 1.27;
          const double px = n->at.x + a->ux * s0 - a->uz * kerb, pz = n->at.z + a->uz * s0 + a->ux * kerb;
          if (signalKerb.whyNoFurniture(px, pz, 0.6) != nullptr) break;
          placeModel(furniture, parisBarrierM, px, 0.15, pz, std::atan2(a->ux, a->uz));
        }
      }
    }
  }
  F.padsNv = furniture.positions.size() / 3; F.padsNi = furniture.indices.size();
  const Json& sg = R["signals"];
  const std::optional<std::string> style = sg.type == Json::Str ? std::optional<std::string>(sg.s) : std::nullopt;
  for (double id : T.pads) {
    const Junction* np = c.nodes.find(id);
    if (!np) continue;
    const Junction& n = *np;
    std::vector<const Arm*> drive;
    for (const Arm& a : n.arms) if (!a.foot && a.half >= 3) drive.push_back(&a);
    if (!lit.count(id)) continue;
    if (fineSignals && style && (*style == "paris" || *style == "mastArm")) {
      // PORT-ONLY (signal_heads.hpp): a light looks at the drivers it stops. Paris: on their right at the stop line, nothing beyond; San Francisco: beyond the junction on their right, the arm
      // out over their lanes (at the line instead where a post cannot stand there). An arm nobody arrives by has none. The pedestrian head looks across the arm its pole stands on.
      const bool us = *style == "mastArm";
      for (const Arm* ap : drive) {
        const Arm& a = *ap; if (!a.arrives) continue;
        const Arm* over = nullptr; if (us) for (const Arm* o : drive) if (o != ap && o->ux * a.ux + o->uz * a.uz < -0.85) over = o;
        for (int at = us ? 0 : 1; at < 2; at++) {   // 0 beyond, 1 at the line
          const double set = (at == 0 ? -1 : 1) * (n.radius + (us ? 1.4 : 1.2)), half = at == 0 && over ? over->half : a.half, kerb = half + n.walk * 0.55;
          double px = n.at.x + a.ux * set - a.uz * kerb, pz = n.at.z + a.uz * set + a.ux * kerb;
          if (at == 1) if (const auto isle = islands::islandSpot(px, pz)) { px = isle->x; pz = isle->z; }
          if (signalKerb.whyNoFurniture(px, pz, at == 0 ? 0.6 : 0.3) != nullptr) continue;
          const double reach = a.half * 1.1 + n.walk * 0.55, facing = std::atan2(a.ux, a.uz), cs = std::cos(facing), sn = std::sin(facing), g = c.terrain->heightAt(px, pz);
          const Arm* cross = at == 0 ? over : ap; const auto sf = signalFor(style, a.half, reach); if (!sf) break; placeModel(furniture, *sf->model, px, 0.15, pz, facing);
          for (const SignalLamp& l : signalLamps(style, a.half, reach)) {
            if (!l.ped.empty() && !cross) continue;
            SignalHeadOut h; h.nodeId = id; h.edgeId = l.ped.empty() ? a.edgeId : cross->edgeId; h.facing = facing + l.facing; h.scale = l.scale; h.ped = l.ped;
            for (const V3& q : l.at) h.at.push_back({px + q[0] * cs + q[2] * sn, g + 0.15 + q[1], pz - q[0] * sn + q[2] * cs}); F.heads.push_back(std::move(h));
          }
          break;
        }
      }
      continue;
    }
    for (const Arm* ap : drive) {
      const Arm& a = *ap;
      const double set = n.radius + 1.4;
      const double kerb = a.half + n.walk * 0.55;
      double px = n.at.x + a.ux * set - a.uz * kerb;
      double pz = n.at.z + a.uz * set + a.ux * kerb;
      const auto isle = islands::islandSpot(px, pz);
      if (isle) { px = isle->x; pz = isle->z; }
      if (!isle && signalKerb.whyNoFurniture(px, pz, 1.2) != nullptr) continue;
      const double reach = a.half * 1.1 + n.walk * 0.55;
      const auto sf = signalFor(style, a.half, reach);
      const Model& signal = sf && sf->model ? *sf->model : trafficLightM;
      const double facing = std::atan2(-a.ux, -a.uz);
      placeModel(furniture, signal, px, 0.15, pz, facing);
      {
        const auto lamps = signalLamps(style, a.half, reach);
        const double cs = std::cos(facing), sn = std::sin(facing);
        for (const SignalLamp& l : lamps) {
          const double g = c.terrain->heightAt(px, pz);
          SignalHeadOut h; h.nodeId = id; h.edgeId = a.edgeId; h.facing = facing + l.facing; h.scale = l.scale; h.ped = l.ped;
          for (const V3& q : l.at) h.at.push_back({px + q[0] * cs + q[2] * sn, g + 0.15 + q[1], pz - q[0] * sn + q[2] * cs});
          F.heads.push_back(std::move(h));
        }
      }
    }
  }
  F.endNv = furniture.positions.size() / 3; F.endNi = furniture.indices.size();
}

}  // namespace geo
