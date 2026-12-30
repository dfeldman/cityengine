// ground_rules.hpp — all that shapes a terrain besides its posts, in ONE place: the streets' levels, squares made smooth, plazas, corrections
// by hand, quay walls, the shore, rivers. Each Terrain (what is drawn: City; what people, wheels and sims ask, what plants ask: CityData)
// has its own GroundRules, for its own thread, and all give the same height at the same place (tests/terrain_same_test.cpp).
// A new rule goes in here, never into one city alone. Tiles come and go: a rule may only ask the tiles that are held.
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "beach_surf.hpp"
#include "grade.hpp"
#include "json.hpp"
#include "package.hpp"
#include "paving.hpp"
#include "profile/profile.hpp"
#include "projection.hpp"
#include "ride/model_walks.hpp"
#include "shore_land.hpp"
#include "square_smooth.hpp"
#include "step_walls.hpp"
#include "surfaces/holes.hpp"
#include "surfaces/plaza.hpp"
#include "terrain.hpp"
#include "terrain_tweaks.hpp"
#include "upper_ground.hpp"
#include "wall_ground.hpp"
#include "water_levels.hpp"
namespace geo {

struct Retype { std::string from, to; std::optional<std::array<double, 3>> tint; std::vector<double> ring; };

inline std::vector<QuayWall> quayWallsOf(const Json& index) {
  std::vector<QuayWall> out;
  for (const Json& w : index["legacy"]["quayWalls"].a) {
    QuayWall q; q.ax = w["ax"].n; q.az = w["az"].n; q.bx = w["bx"].n; q.bz = w["bz"].n;
    q.top = w["top"].num(0); q.low = w["low"].num(0); q.cap = w["cap"].num(0);
    if (w["parapet"].type == Json::Num) q.parapet = w["parapet"].n;
    out.push_back(q);
  }
  out.shrink_to_fit();
  return out;
}

class GroundRules {
 public:
  std::unique_ptr<WallGround> walls, waterWalls;
  std::shared_ptr<const surfaces::File> surfaceFile;             // post/surfaces.bin, for whoever makes a list of one kind
  surfaces::Holes holes;                                         // where the ground is open; the terrain runs on over them
  Paving paving;
  std::vector<Retype> retypes;                                   // city.ts:2753
  std::map<std::string, std::vector<QuayWall>> stepWalls;        // the unmapped walls of each tile held (step_walls.hpp)

  /** sets every hook of `t`. `anyPath`: a path into the project with "/public/" in it; `v3`: the bake's v3 folder, or "" for none */
  void setup(Terrain& t, StreetGrade& grade, const Json& index, const Profile& profile, const std::optional<Projection>& proj, const std::string& v3) {
    terrain = &t; streets = &grade; StreetGrade* g = &grade; Terrain* T = &t;
    t.setGrade([g](double x, double z) { return g->at(x, z); });
    t.grass = [g](double x, double z, double raw) { return g->grassAt(x, z, raw); };
    t.setOpen([g](double x, double z, double raw) { return g->openAt(x, z, raw); });
    t.setCut([g](double x, double z) { return g->cutAt(x, z); });
    g->changed = [T](double x0, double z0, double x1, double z1) { T->changed(x0, z0, x1, z1); };
    if (!v3.empty()) t.setPlaza(surfaces::plazas(v3)), surfaceFile = surfaces::open(v3), holes = surfaces::Holes(surfaceFile);
    paving.tile = tile = index["tile"].num(200);
    if (squares::ON) {
      auto f = std::make_unique<squares::Field>();
      f->paved = [this](double x, double z) { return paving.at(x, z); };
      f->pavedIn = [this](double x0, double z0, double x1, double z1) { return paving.meets(x0, z0, x1, z1); };
      f->step = [T](double x, double z) { return T->stepAt(x, z); };
      f->look = [T](double x, double z, double& off, double& raw) { bool s = false; raw = T->rawHeightAt(x, z); off = T->heightBase(x, z, s) - raw; return s; };
      t.squares = std::move(f);
    }
    if (proj) {
      t.setTweaks(prepareTweaks(profile.ground.tweaks, *proj, [T](double x, double z) { return T->rawHeightAt(x, z); }));
      for (const profile::RetypeArea& r : profile.ground.retypes) {  // city.ts:2576
        Retype q; q.from = r.from; q.to = r.to; q.tint = r.tint;
        for (const LatLon& ll : r.ring) { const Point p = proj->toLocal(ll); q.ring.push_back(p.x); q.ring.push_back(p.z); }
        retypes.push_back(std::move(q));
      }
      modelLevel = ride::modelLevelAt(profile.ground.modelWalks, *proj);
    }
    const std::vector<QuayWall> quays = quayWallsOf(index);
    if (WG_ON) { walls = std::make_unique<WallGround>(quays); if (!quays.empty() || stepwall::on()) t.setWalls(walls.get()); }
    if (!quays.empty()) waterWalls = std::make_unique<WallGround>(quays, WATER_WALL_LAND);
    // the beach's face, the seabed under the sea, the dry land over it (game.ts:655, shore_land.hpp), and the street's level beside a lid
    if (auto ramp = upper::with(shoreland::fromIndex(index).all, v3, index["id"].type == Json::Str ? index["id"].s : "")) t.setShore(std::move(ramp));
    river(index, profile.water.riverDrop);
  }

  // ---- a tile comes in or goes ----
  /** its posts and unmapped walls */
  void land(double tx, double tz, const TileData& t) { terrain->addTile(tx, tz, t.terrain); fileStepWalls(t.key, stepwall::find(t)); }
  /** may this street raise or cut the ground? Not a walk on a level that a landmark's model has */
  bool levels(const PackedEdge& e) { return onSurface(e) && !onModelLevel(e); }
  void lay(double tx, double tz, std::shared_ptr<const PavedTile> p) { paving.set(tx, tz, std::move(p)); terrain->changedTile(tx, tz); }
  void lift(double tx, double tz) { if (paving.drop(tx, tz)) terrain->changedTile(tx, tz); }

  /** the paving of a tile as read; asks nothing that changes, so any thread may */
  std::shared_ptr<const PavedTile> paved(const TileData& t, double tx, double tz) const {
    auto p = std::make_shared<PavedTile>(tx, tz, tile);
    for (const TileArea& a : t.areas) { const Retype* r = retypeOf(a); const std::string& kind = r ? r->to : a.kind; if (kind == "paved" || kind == "lot") p->add(a); }
    return p;
  }
  /** an area the profile gives another kind (retypeAreas), by its middle; null: none */
  const Retype* retypeOf(const TileArea& a) const {
    const Retype* got = nullptr; std::string kind = a.kind;
    for (const Retype& r : retypes) {
      if (kind != r.from || a.ring.empty()) continue;
      double x = 0, z = 0; const size_t n = a.ring.size() / 2; for (size_t i = 0; i < n; i++) x += a.ring[2 * i], z += a.ring[2 * i + 1];
      if (inRing(r.ring, x / n, z / n)) got = &r, kind = r.to;
    }
    return got;
  }

  // city.ts:2113 onModelLevel
  bool onModelLevel(const PackedEdge& e) {
    if (!e.foot || !modelLevel) return false;
    if (const auto i = modelSeen.find(e.id); i != modelSeen.end()) return i->second;
    size_t n = 0; const size_t all = e.points.size() / 2;
    for (size_t i = 0; i < all; i++) if (modelLevel(e.points[2 * i], e.points[2 * i + 1])) n++;
    return modelSeen[e.id] = n * 2 >= all;
  }
  template <class F> void forgetStreets(F gone) { for (auto i = modelSeen.begin(); i != modelSeen.end();) i = gone(i->first) ? modelSeen.erase(i) : std::next(i); }

  void fileStepWalls(const std::string& k, std::vector<QuayWall> w) {
    if (!WG_ON) return; const auto it = stepWalls.find(k); if (w.empty() && it == stepWalls.end()) return;
    if (w.empty()) stepWalls.erase(it); else stepWalls[k] = std::move(w);
    std::vector<QuayWall> all; for (auto& q : stepWalls) all.insert(all.end(), q.second.begin(), q.second.end());
    auto g = std::make_unique<WallGround>(all); walls->more = all.empty() ? nullptr : g.get(); stepGround = std::move(g); terrain->invalidateHeights();
  }
  /** memory: at the end of a ride (the terrain has gone first) */
  void clear() { walls.reset(); waterWalls.reset(); stepGround.reset(); stepWalls.clear(); paving.clear(); modelSeen.clear(); }

 private:
  Terrain* terrain = nullptr; StreetGrade* streets = nullptr; double tile = 200;
  std::unique_ptr<WallGround> stepGround;
  ride::LevelAt modelLevel; std::unordered_map<double, bool> modelSeen;

  /** RIVER_CLAMP (city.ts:2592): inside a river's outline the ground is held RIVER_CLAMP under the sheet, except on a quay wall's land side */
  void river(const Json& index, double drop) {
    const std::vector<WaterBody> water = waterBodies(index); Terrain* T = terrain;
    if (std::none_of(water.begin(), water.end(), [](const WaterBody& w) { return w.river; })) return;
    const auto lv = waterLevels(water, [T](double x, double z) { return T->heightAt(x, z); }, drop);
    std::vector<WetBody> bodies;
    for (size_t i = 0; i < water.size(); i++) {
      const WaterBody& a = water[i]; if (!a.river) continue;
      WetBody b; b.ring = unpackPoints(a.ring); b.x0 = b.z0 = INFINITY; b.x1 = b.z1 = -INFINITY;
      for (const XZ& q : b.ring) { b.x0 = std::min(b.x0, q.x); b.x1 = std::max(b.x1, q.x); b.z0 = std::min(b.z0, q.z); b.z1 = std::max(b.z1, q.z); }
      for (const Flat& h : a.holes) b.holes.push_back(unpackPoints(h));
      b.level = (a.level ? *a.level : lv[i]) + 0.03 + RIVER_LIFT - RIVER_CLAMP;
      bodies.push_back(std::move(b));
    }
    const auto look = waterLookup(std::move(bodies)); WallGround* W = waterWalls.get();
    terrain->setRiver([look, W](double x, double z, double h) {
      const auto top = look(x, z);
      if (!top || h <= *top) return h;
      if (W && W->signed_(x, z, WATER_WALL_STEP).value_or(-1) > 0) return h;
      return *top;
    });
  }
};

}  // namespace geo
