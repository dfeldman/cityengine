#pragma once
// free_world.hpp — what the free rider (free_rider.hpp) and its camera ask of the city, and the port's own answer to it from the prepared tiles:
// streets with their decks and tunnels, the terrain, building rings, tree trunks and crowns, street furniture, water. `FreeWorld` is the whole
// interface: anything else that knows the ground and the walls (geo/trace_grid.hpp) can stand behind it instead.
// Frame: x east, z north, y up, metres. Not thread safe (the terrain's height cache is not); makeFreeTile is pure and may run on a worker.
#include <algorithm>
#include "land.hpp"
#include "tune.hpp"
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "../tile.hpp"
#include "../step_walls.hpp"
#include "../surfaces/holes.hpp"
#include "../surfaces/surfaces.hpp"
#include "../low_walls.hpp"
#include "../tunnels.hpp"
#include "../veg/trees.hpp"

namespace geo {
namespace ride {

enum class Footing : uint8_t { Asphalt, Cobbles, Gravel, Grass, Dirt, Sand };
struct FreeGround { double y = 0; bool ok = false, deck = false, street = false; Footing footing = Footing::Asphalt; };   // ok false: nothing to stand on near that height (a wall, a drop)
struct FreeContact { double nx = 0, nz = 0, depth = 0; bool low = false; };                                                   // the way out, and how far
/** past a street's end its round cap goes on at its grade: held level, the cap of a steep one stood over the ground beyond like a ramp, and a bike coming down climbed it, 2 m up in the air (Crescent Avenue, 23 %). Only downwards: going on uphill, the cap of a ramp stood over the level street it runs into, and the bike's nose stuck on it over a drop (Macalla Road at the Bay Bridge, La Defense) */
inline double pastEnd(double ax, double az, double bx, double bz, double ya, double yb, double x, double z) {
  const double dx = bx - ax, dz = bz - az, L = std::hypot(dx, dz); if (L < 0.5) return 0; const double t = ((x - ax) * dx + (z - az) * dz) / L; return std::min(0.0, (t < 0 ? t : t > L ? t - L : 0) * std::clamp((yb - ya) / L, -0.5, 0.5));
}
/** a lift's line: it carries whoever stands still at it, no wheel rests on it (Salesforce Park's: a hand on the bars rode down the shaft, 20 m) */
inline bool isShaft(double ya, double yb, double len) { return std::fabs(yb - ya) > 4 && std::fabs(yb - ya) > 2 * len; }
struct FreeWorld {
  virtual ~FreeWorld() = default;
  std::function<bool(double x, double z, double most, double& y)> level;   // the decks and tunnels of the rider's own streets, as high as `most`: the map may not have them
  std::function<bool(double x, double z, double y, double shrink, double widest)> open;   // the rider's own streets (the ride graph has lines the map's streets do not: two carriageways as one), open like any street
  std::function<bool(double x, double z, double y)> covered;   // y is inside a real tunnel or passage of the ride graph
  virtual FreeGround ground(double x, double z, double nearY) = 0;             // the surface a wheel at nearY rests on
  virtual bool solid(double x, double z, double y) = 0;                        // inside a wall (or in the water) at this height
  virtual bool contact(double x, double z, double y, double r, FreeContact& c) = 0;   // the deepest thing standing in this circle
  virtual bool steep(double, double, double) { return false; }                 // (x, z, y) ground off the streets so steep that it stands for a wall: a retaining wall smeared over the terrain's cells
  virtual bool barred(double, double, double, double, double) { return false; }   // (x0, z0, x1, z1, y) a retaining or quay wall's line runs between the two
  virtual double floorAt(double, double, double) { return -1e9; }              // (x, y, z) the lowest a camera at y may be here: the ground, or the floor of the tunnel it is in
  virtual bool hard(double x, double y, double z) { return blocks(x, y, z); }   // the same without the leaves: ground, walls, decks
  virtual double drawnOver(double, double, double) { return 0; }             // (x, z, y) how much the drawn street that hides things lies over a wheel that stands at y: for what is drawn, never for the ride
  virtual bool buried(double, double, double) { return false; }              // (x, z, y) the drawn ground lies over a wheel that stands at y: beside the line of a street that runs under another one's bank (upper Market Street's two carriageways)
  virtual bool post(double, double, double, double, double) { return false; }  // (x0, z0, x1, z1, y) a trunk or a post that reaches y stands on this line
  virtual bool veil(double, double, double) { return false; }                  // (x, y, z) in the leaves of a crown as drawn, or in a market stall's cloth
  virtual bool blocks(double x, double y, double z) = 0;                       // the camera's question: is this point inside a wall, a crown, a deck or the ground
};

// ---- the port's tiles behind it
constexpr double FREE_CELL = 16;   // metres: the index
TUNE(double, GROUND_STEP, 0.6);   // a surface this much over the asked height still counts as the one there
TUNE(double, STEP_STREET, 1.1); TUNE(double, STEP_RAISED, 2.2);   // the same on a street: where two streets' levels cross, the ground jumps up to this much in one pace
TUNE(double, WATER_HIGH, 30); TUNE(double, LEVEL_OVER, 0.8);
TUNE(double, FLAT_OVER, 0.11);   // a flat carriageway is drawn this much over the ground (city_retaining.hpp .04 + ground_port.h LIFT_FLATROAD .07)
TUNE(double, BURIED, 0.5);   // the ground this much over a wheel buries it: no line is ridden there
TUNE(double, TUBE_REACH, 2.2);   // a wheel this near a tunnel tube's floor is in the tube
TUNE(double, TUBE_SAME, 0.3);   // a tunnel's ribbon this near the way's own height is its floor
TUNE(double, DECK_GAP, 1.5);   // a street this far off the terrain is a deck or a tunnel floor (as frame.hpp's own rule)
constexpr double TUNNEL_HIGH = 4.2;   // m over a tunnel's floor that count as inside it, at most
constexpr double SLAB_HOUSE = 5.2;   // m a house on a roof park is high
TUNE(double, DECK_SAME, 0.3);   // a way this near a deck's height lies on it
TUNE(double, DECK_THICK, 0.5);   // metres of structure under a deck's top, for the camera
TUNE(bool, LOW_WALLS, true); TUNE(double, LOW_HALF, 0.14);   // the low walls along drops stop the bike sideways; half their thickness
TUNE(double, WALL_FROM, 0.4); TUNE(double, WALL_TO, 1.7);   // the heights over the ground that a bike and its rider fill
TUNE(double, WALK_USED, 1.0);   // how much of the pavement beside a street belongs to its surface, at least
TUNE(double, POST_R, 0.12); TUNE(double, TRUNK_R, 0.22); TUNE(double, STALL_R, 0.8);
TUNE(double, CROWN_FROM, 0.38); TUNE(double, CROWN_R, 0.24); TUNE(double, CROWN_LEAST, 2.3);   // a crown's underside and radius, of the tree's height (drawn trees differ by model: this is their middle)
TUNE(double, POST_CLEAR, 0.1); TUNE(double, POST_NARROW, 1.6);   // a post or a trunk inside a street this narrow (half its width) does not stand in the rider's way; in a wider one it is ridden round

TUNE(double, HOUSE_R, 0.8); TUNE(double, LINE_R, 0.55);   // how far each of the bike's three circles stays from a house's outline (what is drawn stands up to 0.35 m proud of it: plinths, shopfronts, steps; the wheel's tip is 0.3 m before the front circle's middle) and from a retaining wall's line; less where two walls stand close
TUNE(double, PASSAGE_CORE, 0.9);   // a street's middle this wide is open even along a house that the map draws over it
TUNE(double, STEEP, 0.6);   // rise over run: off the streets ground steeper than this is a wall (99: off; the steepest streets of San Francisco have 0.41)
TUNE(double, STEEP_R, 1.2); TUNE(double, STEEP_SHARE, 0.12); TUNE(double, STEEP_EDGE, 0.4); TUNE(double, STEEP_LEVEL, 0.8); TUNE(double, RAILINGS, 0.9);   // measured this far to both sides; at least this share of the rise on either side of the point (or it is beside a sheer wall, not on it); a street is let this much wider
TUNE(double, WALL_LINES, 1);   // 0: the drawn retaining and quay walls are not in the way
TUNE(double, RIM_LEAST, 0.6); TUNE(double, RIM_PROBE, 1); TUNE(double, RIM_OVER, 1.2);   // a wall counts from this height; its two sides are read this far off its line; nobody hops over its parapet
TUNE(double, RIM_BANK, 3); constexpr double RIM_OUT = 0.6;   // a park's street has a grass bank instead up to this height (city_retaining.hpp parkBank)

struct FreeTile {
  struct Edge { float ax, az, bx, bz, ya, yb, half, walk; bool deck, heights; Footing foot; bool tube = false; float rim = 0; bool park = false; float high = TUNNEL_HIGH; };   // rim: how far from its middle the retaining wall of a street above the ground is drawn (0: none; city_retaining.hpp)
  struct Ring { Flat pts; std::vector<Flat> holes; double base = NAN, low = 0, high = 12; bool water = false; Footing foot = Footing::Asphalt; float x0, x1, z0, z1; };
  struct Post { float x, z, r, h; double y; };
  struct Crown { float x, z, r, lo, hi; double y; };
  struct Veil { float x, z, r, lo, hi; double y; bool flat = false; };   // for the camera alone: a crown as wide and low as its model's leaves, flat: a stall's cloth
  std::string key;
  std::vector<Ring> laid;   // squares laid in setts (openSquares)
  std::vector<Ring> soils;  // off the streets: what the ground is there (openSoils); elsewhere grass
  std::vector<Edge> edges; std::vector<Ring> rings, paved; std::vector<Post> posts; std::vector<Crown> crowns; std::vector<Veil> veils;
  std::vector<QuayWall> steps;   // the unmapped walls (step_walls.hpp)
};

inline Footing footingOf(const std::string& s) {
  if (s == "cobbles" || s == "cobblestone" || s == "sett" || s == "unhewn_cobblestone") return Footing::Cobbles;
  if (s == "gravel" || s == "fine_gravel" || s == "unpaved") return Footing::Gravel;
  if (s == "dirt" || s == "ground" || s == "earth") return Footing::Dirt;
  if (s == "sand") return Footing::Sand;
  if (s == "grass") return Footing::Grass;
  return Footing::Asphalt;
}

/** the ground off the streets by the drawn areas: paving, sand, earth, sports floors */
inline void openSoils(FreeTile& f, const TileData& t) {
  for (const TileArea& a : t.areas) {
    const Footing k = a.kind == "sand" ? Footing::Sand : a.kind == "dirt" ? Footing::Dirt : a.kind == "paved" || a.kind == "lot" || a.kind == "pitch" ? (a.surface ? footingOf(*a.surface) : a.kind == "pitch" ? Footing::Grass : Footing::Asphalt) : Footing::Grass;
    if (k == Footing::Grass || a.ring.size() < 6) continue;
    FreeTile::Ring r; r.pts = a.ring; r.holes = a.holes; r.foot = k; r.x0 = r.z0 = 1e9f; r.x1 = r.z1 = -1e9f; for (size_t i = 0; i + 1 < a.ring.size(); i += 2) { r.x0 = std::min(r.x0, (float)a.ring[i]); r.x1 = std::max(r.x1, (float)a.ring[i]); r.z0 = std::min(r.z0, (float)a.ring[i + 1]); r.z1 = std::max(r.z1, (float)a.ring[i + 1]); }
    f.soils.push_back(std::move(r));
  }
}

/** a tree's leaves as its model has them (measured, 24 December): radius and underside as shares of its height */
inline void leavesOf(int form, double& r, double& lo) {
  struct L { const char* form; double r, lo; };
  static const L T[] = {{"plane", .30, .36}, {"laurel", .27, .32}, {"ficus", .33, .55}, {"myrtle", .46, .36}, {"olive", .38, .36}, {"bottlebrush", .37, .30}, {"plum", .28, .37}, {"blossom", .27, .36}, {"pear", .26, .45}, {"eucalyptus", .31, .51}, {"pine", .20, .55}, {"cypress", .33, .29},
    {"ficusGiant", .35, .59}, {"columnar", .08, .15}, {"weeping", .5, .30}, {"canary", .3, .75}, {"fan", .12, .85}, {"queen", .15, .8}, {"spiky", .15, .7}, {"windmill", .12, .75}};
  r = .32; lo = .35; const std::string& f = veg::formOf(form); if (!f.empty()) for (const L& t : T) if (f == t.form) { r = t.r; lo = t.lo; }
}

inline std::unique_ptr<FreeTile> makeFreeTile(const TileData& t) {
  auto out = std::make_unique<FreeTile>(); out->key = t.key; FreeTile& f = *out;
  openSoils(f, t); f.steps = stepwall::find(t);
  for (const PackedEdge& e : t.edges) {
    const size_t n = e.points.size() / 2; const bool h = e.heights && e.heights->size() == n, deck = e.bridge || e.tunnel || e.bore || e.ramp;
    for (size_t i = 1; i < n; i++) f.edges.push_back({(float)e.points[2 * i - 2], (float)e.points[2 * i - 1], (float)e.points[2 * i], (float)e.points[2 * i + 1],
      h ? (float)(*e.heights)[i - 1] : 0.f, h ? (float)(*e.heights)[i] : 0.f, (float)(std::max(1.2, e.width) / 2), (float)(deck ? e.walk : std::max(WALK_USED, e.walk)), deck, h, footingOf(e.surface), e.bore && !e.foot, (float)(e.foot || deck || !h ? 0 : e.width / 2 + std::max(e.walk, 0.6) + 0.3), e.park, (float)std::min(TUNNEL_HIGH, tunnels::leastClear(e) - 0.2)});
  }
  auto ring = [&](const Flat& pts, const std::vector<Flat>& holes, double base, double low, double high, bool water, bool paved = false) {
    if (pts.size() < 6) return; FreeTile::Ring r; r.pts = pts; r.holes = holes; r.base = base; r.low = low; r.high = high; r.water = water; r.x0 = r.z0 = 1e9f; r.x1 = r.z1 = -1e9f;
    for (size_t i = 0; i + 1 < pts.size(); i += 2) { r.x0 = std::min(r.x0, (float)pts[i]); r.x1 = std::max(r.x1, (float)pts[i]); r.z0 = std::min(r.z0, (float)pts[i + 1]); r.z1 = std::max(r.z1, (float)pts[i + 1]); }
    (paved ? f.paved : f.rings).push_back(std::move(r));
  };
  for (const auto* bs : {&t.buildings, &t.claimedBuildings}) for (const PackedBuilding& b : *bs) ring(b.ring, b.holes, b.baseY.value_or(NAN), b.minHeight.value_or(0), b.height.value_or(b.levels.value_or(4) * 3.2), false);
  for (const TileArea& a : t.areas) if (a.kind == "water") ring(a.ring, a.holes, NAN, 0, 0, true); else if (a.kind == "paved") ring(a.ring, a.holes, NAN, 0, 0, false, true);
  auto tree = [&](double x, double z, double h, double y, int form) { { double r, lo; leavesOf(form, r, lo); f.veils.push_back({(float)x, (float)z, (float)(r * h), (float)(lo * h), (float)h, y}); } f.posts.push_back({(float)x, (float)z, (float)TRUNK_R, 3, y}); f.crowns.push_back({(float)x, (float)z, (float)std::max(1.0, h * CROWN_R), (float)std::max(CROWN_LEAST, h * CROWN_FROM), (float)std::max(CROWN_LEAST + 0.5, h), y}); };
  for (const veg::Planting& p : veg::offPaths(veg::unpackPlantings(t.plantings, t.plantingY ? &*t.plantingY : nullptr), t.edges)) tree(p.x, p.z, p.height, p.y ? *p.y : p.ground.value_or(NAN), p.form);
  land::solids(t.key, [&](const Flat& r, double high) { ring(r, {}, NAN, 0, high, false); });   // (port) containers and masts
  if (t.key == "-17,1") for (const PackedEdge& e : t.edges) if (e.name && e.name->find("Trocad") != std::string::npos) {   // (port) Foch's stone, place du Trocadéro: the bike goes round it
    const double cx = -3273.2, cz = 263.4, ux = 0.676, uz = -0.737; Flat r;   // its middle and long axis (landmarks/paris_foch.hpp)
    for (auto& q : {std::pair<double, double>{3.6, -2.3}, {3.6, 2.3}, {-3.7, 2.3}, {-3.7, -2.3}}) { r.push_back(cx + q.first * ux - q.second * uz); r.push_back(cz + q.first * uz + q.second * ux); }
    ring(r, {}, NAN, 0, 4, false); break;
  }
  for (const PackedFurniture& q : t.furniture) {
    const bool big = q.kind == "kiosk" || q.kind == "sanisette" || q.kind == "statue" || q.kind == "fountain" || q.kind == "column" || q.kind == "recycling" || q.shelter;
    if (q.kind == "metro" || q.kind == "tramstop" || q.kind == "stop" || q.kind == "bikeparking" || q.kind == "motoparking" || q.kind == "market") continue;   // (open ground, or a thing of many parts)
    f.posts.push_back({(float)q.x, (float)q.z, (float)(big ? STALL_R : POST_R), 2.2f, q.y.value_or(NAN)});
  }
  return out;
}

/** squares of setts, as the ground is drawn (setts.hpp underWheels): laid(area) says which */
template <class F> void openSquares(FreeTile& f, const TileData& t, F&& laid) {
  for (const TileArea& a : t.areas) if (a.kind == "paved" && a.ring.size() >= 6 && laid(a)) {
    FreeTile::Ring r; r.pts = a.ring; r.holes = a.holes; r.x0 = r.z0 = 1e9f; r.x1 = r.z1 = -1e9f; for (size_t i = 0; i + 1 < a.ring.size(); i += 2) { r.x0 = std::min(r.x0, (float)a.ring[i]); r.x1 = std::max(r.x1, (float)a.ring[i]); r.z0 = std::min(r.z0, (float)a.ring[i + 1]); r.z1 = std::max(r.z1, (float)a.ring[i + 1]); }
    f.laid.push_back(std::move(r));
  }
}

class CityFreeWorld : public FreeWorld {
 public:
  std::function<double(double, double)> height;   // the terrain
  explicit CityFreeWorld(std::function<double(double, double)> h) : height(std::move(h)) {}

  void add(std::unique_ptr<FreeTile> t) {
    if (!t) return; forget(t->key); FreeTile* p = t.get();
    auto over = [&](double x0, double z0, double x1, double z1, auto fn) { for (int a = cell(x0); a <= cell(x1); a++) for (int b = cell(z0); b <= cell(z1); b++) { Cell& c = cells[key(a, b)]; fn(c); if (c.lastIn != p) { c.lastIn = p; in[p].push_back(key(a, b)); } } };
    auto line = [&](double ax, double az, double bx, double bz, double pad, auto fn) {   // (the cells along it, not its whole box)
      const int n = std::max(1, (int)std::ceil(std::hypot(bx - ax, bz - az) / FREE_CELL)); for (int i = 0; i < n; i++) { const double x = ax + (bx - ax) * i / n, z = az + (bz - az) * i / n, u = ax + (bx - ax) * (i + 1) / n, w = az + (bz - az) * (i + 1) / n; over(std::min(x, u) - pad, std::min(z, w) - pad, std::max(x, u) + pad, std::max(z, w) + pad, fn); } };
    for (auto& e : p->edges) line(e.ax, e.az, e.bx, e.bz, std::max(e.half + e.walk, e.rim > 0 ? e.rim + 1 : 0.f), [&](Cell& c) { put(c.edges, p, &e); });
    for (auto& r : p->rings) {
      over(r.x0, r.z0, r.x1, r.z1, [&](Cell& c) { put(c.rings, p, &r); });
      auto walls = [&](const Flat& f) { const size_t n = f.size() / 2; for (size_t i = 0, j = n - 1; i < n; j = i++) line(f[2 * j], f[2 * j + 1], f[2 * i], f[2 * i + 1], 1.5, [&](Cell& c) { if (c.walls.empty() || c.walls.back().second.x1 != (float)f[2 * i] || c.walls.back().second.z1 != (float)f[2 * i + 1] || c.walls.back().second.ring != &r) c.walls.push_back({p, {(float)f[2 * j], (float)f[2 * j + 1], (float)f[2 * i], (float)f[2 * i + 1], &r}}); }); };
      walls(r.pts); for (auto& h : r.holes) if (h.size() >= 6) walls(h);
    }
    for (auto& r : p->laid) over(r.x0, r.z0, r.x1, r.z1, [&](Cell& c) { put(c.laid, p, &r); });
    for (auto& r : p->soils) over(r.x0, r.z0, r.x1, r.z1, [&](Cell& c) { put(c.soils, p, &r); });
    for (auto& q : p->steps) over(std::min(q.ax, q.bx) - 1.5, std::min(q.az, q.bz) - 1.5, std::max(q.ax, q.bx) + 1.5, std::max(q.az, q.bz) + 1.5, [&](Cell& c) { put(c.steps, p, &q); });
    for (auto& q : p->posts) over(q.x - 1, q.z - 1, q.x + 1, q.z + 1, [&](Cell& c) { put(c.posts, p, &q); });
    for (auto& q : p->crowns) over(q.x - q.r, q.z - q.r, q.x + q.r, q.z + q.r, [&](Cell& c) { put(c.crowns, p, &q); });
    for (auto& q : p->veils) over(q.x - q.r, q.z - q.r, q.x + q.r, q.z + q.r, [&](Cell& c) { put(c.veils, p, &q); });
    tiles[t->key] = std::move(t);
  }
  void forget(const std::string& k) {
    auto it = tiles.find(k); if (it == tiles.end()) return; FreeTile* p = it->second.get();
    for (int64_t id : in[p]) { auto c = cells.find(id); if (c == cells.end()) continue; auto drop = [&](auto& v) { v.erase(std::remove_if(v.begin(), v.end(), [&](auto& q) { return q.first == p; }), v.end()); };
      drop(c->second.edges); drop(c->second.rings); drop(c->second.walls); drop(c->second.posts); drop(c->second.crowns); drop(c->second.veils); drop(c->second.laid); drop(c->second.soils); drop(c->second.steps); c->second.lastIn = nullptr; if (c->second.edges.empty() && c->second.rings.empty() && c->second.walls.empty() && c->second.posts.empty() && c->second.crowns.empty() && c->second.veils.empty() && c->second.laid.empty()) cells.erase(c); }
    in.erase(p); tiles.erase(it);
  }
  size_t held() const { return tiles.size(); }

  double drawnOver(double x, double z, double y) override { return FLAT_OVER * flatways::on(x, z, y); }
  surfaces::Holes holes;   // set by roofSlabs
  /** the terrain, or a hole's floor for whoever is down there */
  double field(double x, double z, double y) const { return holes.ground(x, z, y, height(x, z)); }
  bool buried(double x, double z, double y) override { return field(x, z, y) > y + BURIED && !(covered && covered(x, z, y)); }
  FreeGround ground(double x, double z, double nearY) override {
    const double T = field(x, z, nearY); FreeGround g; bool have = false; double low = 1e9; const FreeTile::Edge* under = nullptr;
    const surfaces::Stand on = floors.at(x, z, nearY, NAN, STEP_STREET);   // the deck underfoot, of whatever kind
    const Cell* const c = at(x, z);
    if (c) for (auto& q : c->edges) if (const FreeTile::Edge& e = *q.second; e.tube && e.heights) {   // in a tube its floor, whatever the hill's surface or a street beside the mouth does there: the drawn ground is open too (bore_cut.hpp)
      double u, lat; along(e, x, z, u, lat); double y = e.ya + (e.yb - e.ya) * u; if (lat > e.half + std::min(1.8f, e.walk) || (u <= 0 || u >= 1) && lat > 0.6 || std::fabs(y - nearY) > TUBE_REACH) continue;
      if (const surfaces::Stand s = tubes.at(x, z, y, NAN, TUBE_SAME); s.ok && std::fabs(s.y - y) < TUBE_SAME) y = s.y;   // the tunnel's own floor; a ribbon at another level (a catwalk, a tube beside) is not this one
      if (!g.ok || std::fabs(y - nearY) < std::fabs(g.y - nearY)) { g.y = y; g.ok = g.street = g.deck = true; g.footing = e.foot; } }
    if (g.ok) return g;
    if (c) for (auto& q : c->edges) {
      const FreeTile::Edge& e = *q.second; double u, lat; along(e, x, z, u, lat); if (lat > e.half + e.walk) continue;
      const double off = lat - e.half; if (off < low) { low = off; under = &e; }
      if (e.heights && (u <= 0 || u >= 1)) {   // (port) past its end, where the way's next piece holds the place: that one speaks (else a slope or a crest rode up to .15 m over the deck)
        const auto& all = q.first->edges; const FreeTile::Edge* o = u >= 1 ? &e + 1 : &e - 1; if (!all.empty() && o >= all.data() && o < all.data() + all.size() && o->heights && (u >= 1 ? o->ax == e.bx && o->az == e.bz : o->bx == e.ax && o->bz == e.az)) { double v, l2; along(*o, x, z, v, l2); if (u >= 1 ? v > 0 : v < 1) continue; } }
      if (!e.heights || isShaft(e.ya, e.yb, std::hypot(e.bx - e.ax, e.bz - e.az))) continue; double y = e.ya + (e.yb - e.ya) * u + pastEnd(e.ax, e.az, e.bx, e.bz, e.ya, e.yb, x, z); if (y > nearY + GROUND_STEP + DECK_GAP) continue;
      bool deck = false;
      const bool flagged = e.deck || (on.ok && on.what->ribbon && std::fabs(on.y - y) < DECK_SAME);   // the way lies on a deck of the list: its own height is the truth there
      if (flagged || std::fabs(y - T) > DECK_GAP) { const double Tc = height(e.ax + (e.bx - e.ax) * u, e.az + (e.bz - e.az) * u); deck = std::fabs(y - Tc) > DECK_GAP || (flagged && std::fabs(y - Tc) > 0.3); if (!deck && std::fabs(T - Tc) < 0.5) y += T - Tc; else if (!deck && T < y && lat > e.half) y = T; }   // a street on the ground follows it across its width (frame.hpp groundY)
      else y = T;
      if (!deck && T > y && T - y < DECK_GAP) y = T;
      if (y > nearY + STEP_STREET) continue;
      if (!have || y > g.y) { g.y = y; g.ok = g.street = have = true; g.deck = deck; g.footing = e.foot; }
    }
    if (T <= nearY + (under && low <= 0 ? STEP_STREET : GROUND_STEP) && (!have || (T > g.y && !(g.deck && g.y > nearY - GROUND_STEP && T - g.y < DECK_GAP)))) { g.y = T; g.ok = true; g.deck = false; g.street = under && low <= 0; g.footing = under ? under->foot : Footing::Grass; if (under && low > 0) g.footing = Footing::Asphalt; }
    if (!g.ok && T <= nearY + STEP_RAISED && street(x, z, nearY)) { g.y = T; g.ok = g.street = true; g.footing = Footing::Asphalt; }
    if (!g.street || !g.deck) {
      if (on.wall) { g.ok = false; return g; }
      const bool ribbon = on.ok && on.what->ribbon;   // a ribbon is a street's: at its ends it lies on the ground, and there the ground speaks
      if (on.ok && (!g.ok || on.y > g.y + (ribbon ? 0.3 : -0.3))) { g.y = on.y; g.ok = g.deck = true; g.street = ribbon; g.footing = (Footing)on.tag; }
    }
    { double yb; if (level && level(x, z, nearY + STEP_STREET, yb) && (!g.ok || yb > g.y + (g.deck && !g.street ? -1.0 : +LEVEL_OVER))) { g.y = yb; g.ok = g.street = g.deck = true; g.footing = Footing::Asphalt; } }
    if (g.ok && !g.deck && !g.street && g.footing == Footing::Grass) if (c) for (auto& q : c->soils) {
      const FreeTile::Ring& r = *q.second; if (x < r.x0 || x > r.x1 || z < r.z0 || z > r.z1 || !inside(r.pts, x, z)) continue;
      bool hole = false; for (auto& h : r.holes) hole = hole || inside(h, x, z); if (!hole) { g.footing = r.foot; if (r.foot == Footing::Sand) break; } }
    if (g.ok && !g.deck && g.footing != Footing::Cobbles && g.footing != Footing::Gravel) if (c) for (auto& q : c->laid) {   // a square of setts shakes the bike as a cobbled street does; a tarred street through it does not
      const FreeTile::Ring& r = *q.second; if (g.street && under && low <= 0) break; if (x < r.x0 || x > r.x1 || z < r.z0 || z > r.z1 || !inside(r.pts, x, z)) continue;
      bool hole = false; for (auto& h : r.holes) hole = hole || inside(h, x, z); if (!hole) { g.footing = Footing::Cobbles; break; } }
    return g;
  }
  /** the decks of post/surfaces.bin */
  void decks(std::shared_ptr<const surfaces::File> f) { tubes.read(surfaces::Surfaces(f, surfaces::Kind::Tunnel)); floors.read(surfaces::Surfaces(std::move(f), surfaces::Kind::Deck)); }
  /** floors of landmarks, and the levels a model draws over sunk terrain (roof_slabs.hpp), once at the start */
  void slabs(std::vector<surfaces::Surface> v) { for (auto& s : v) floors.add(std::move(s)); }
  /** the highest floor a wheel at nearY meets here: 1 and its height, 0 none, -1 inside a house that stands on one */
  int slabAt(double x, double z, double nearY, double& y, Footing& f) const {
    const surfaces::Stand s = floors.at(x, z, nearY, NAN, STEP_STREET); if (s.wall) return -1;
    int got = 0; if (s.ok) { y = s.y; f = (Footing)s.tag; got = 1; }
    return got;
  }
  /** where feet, wheels that are parked, or a shadow at nearY stand: the ground or the deck there, whichever is the highest within a step.
   *  The heights of streets are not asked: whoever goes along one has its height already */
  double standAt(double x, double z, double nearY) const {
    const double T = field(x, z, nearY); const surfaces::Stand s = floors.at(x, z, nearY, T);
    return s.ok ? s.y : T;
  }
  /** a street's own width at this height: always open, whatever stands over it (0.4 to 0.7 % of the ride graph's metres run inside a building's ring) */
  bool street(double x, double z, double y, double shrink = 0, double widest = 1e9, double level = 2) {
    if (open && open(x, z, y, shrink, widest)) return true; const Cell* c = at(x, z); if (!c) return false;
    for (auto& q : c->edges) { const FreeTile::Edge& e = *q.second; double u, lat; along(e, x, z, u, lat); if (lat > e.half - shrink || e.half > widest) continue; if (!e.heights) return true; if (std::fabs(e.ya + (e.yb - e.ya) * u - y) < level) return true; }
    return false;
  }
  bool solid(double x, double z, double y) override { const FreeTile::Ring* r = ringAt(x, z, y + WALL_FROM, y + WALL_TO); return r && !street(x, z, y); }
  bool contact(double x, double z, double y, double r, FreeContact& best) override {
    static const Cell none; const Cell* c = at(x, z); if (!c) c = &none; bool any = false; best.depth = 0;
    auto take = [&](double nx, double nz, double depth) { if (depth > best.depth) { best = {nx, nz, depth}; any = true; } };
    // houses: the nearest wall, and the nearest one facing it; between two close ones the middle is free (a passage, a gate)
    { const double R = std::max(r, HOUSE_R); double d1 = 1e9, d2 = 1e9, nx1 = 0, nz1 = 0; struct Hit { double d, nx, nz; }; static thread_local std::vector<Hit> hits; hits.clear();
      for (auto& q : c->walls) {
        const Wall& w = q.second; const double dx = w.x1 - w.x0, dz = w.z1 - w.z0, L2 = dx * dx + dz * dz, u = L2 > 0 ? std::clamp(((x - w.x0) * dx + (z - w.z0) * dz) / L2, 0.0, 1.0) : 0, px = w.x0 + dx * u, pz = w.z0 + dz * u, d = std::hypot(x - px, z - pz);
        if (d >= 2 * R || L2 <= 0 || !fills(*w.ring, x, z, y + WALL_FROM, y + WALL_TO) || passes(*c, w, px, pz, y)) continue; const double L = std::sqrt(L2); const Hit h = d > 1e-4 ? Hit{d, (x - px) / d, (z - pz) / d} : Hit{d, dz / L, -dx / L}; hits.push_back(h); if (d < d1) { d1 = d; nx1 = h.nx; nz1 = h.nz; } }
      for (auto& h : hits) if (h.nx * nx1 + h.nz * nz1 < -0.5) d2 = std::min(d2, h.d);
      if (d1 < 1e8) { const double keep = std::max(std::min(r, 0.28), std::min(R, (d1 + d2) / 2 - 0.02)); if (d1 < keep) take(nx1, nz1, keep - d1); } }
    { FreeContact w; w.depth = best.depth; bool hit = false; const double R = std::max(r, LINE_R); rims(x, z, R, y, [&](double ax, double az, double bx, double bz, double px, double pz, double d) { if (R - d <= w.depth) return; const double L = std::hypot(bx - ax, bz - az); w = d > 1e-4 ? FreeContact{(x - px) / d, (z - pz) / d, R - d} : FreeContact{(bz - az) / L, -(bx - ax) / L, R}; hit = true; }); if (hit && !street(x, z, y)) { best = w; any = true; } }
    // low walls and rails along drops (bank_edge.hpp): one slides along them; between two close ones the middle is free
    if (LOW_WALLS) { takeLow(); if (auto it = lowCells.find(key(cell(x), cell(z))); it != lowCells.end()) { const double R = r + LOW_HALF; double d1 = 1e9, d2 = 1e9, nx1 = 0, nz1 = 0; struct Hit { double d, nx, nz; }; static thread_local std::vector<Hit> near; near.clear();
      for (uint32_t i : it->second) { const auto& w = low[i]; if (y > w[5] - .1 || y < w[4] - .3) continue; const double dx = w[2] - w[0], dz = w[3] - w[1], u = std::clamp(((x - w[0]) * dx + (z - w[1]) * dz) / std::max(1e-9, dx * dx + dz * dz), 0.0, 1.0), px = x - w[0] - dx * u, pz = z - w[1] - dz * u, d = std::hypot(px, pz); if (d >= 2 * R || d < 1e-4) continue; near.push_back({d, px / d, pz / d}); if (d < d1) { d1 = d; nx1 = px / d; nz1 = pz / d; } }
      for (auto& h : near) if (h.nx * nx1 + h.nz * nz1 < -0.5) d2 = std::min(d2, h.d);
      if (d1 < 1e8) { const double keep = std::max(std::min(R, LOW_HALF + 0.05), std::min(R, (d1 + d2) / 2 - 0.02)); if (d1 < keep && keep - d1 > best.depth) { take(nx1, nz1, keep - d1); best.low = true; } } } }
    bool post = false; FreeContact b; for (auto& q : c->posts) { const FreeTile::Post& p = *q.second; const double d = std::hypot(x - p.x, z - p.z), R = r + p.r; if (d >= R || R - d <= b.depth) continue; const double y0 = std::isfinite(p.y) ? p.y : height(p.x, p.z); if (y > y0 + p.h || y < y0 - 2) continue; b = d > 1e-4 ? FreeContact{(x - p.x) / d, (z - p.z) / d, R - d} : FreeContact{1, 0, R}; post = true; }
    if (post && b.depth > best.depth && !street(x - b.nx * r, z - b.nz * r, y, POST_CLEAR, POST_NARROW)) { best = b; any = true; }
    return any;
  }
  /** on a slope that only a wall can have: the terrain across the point, off every street's own width; beside a street only the fall across it counts, not its own grade */
  bool steep(double x, double z, double y) override {
    if (STEEP > 50) return false; const double h0 = height(x, z), R = STEEP_R, need = STEEP * 2 * R; if (std::fabs(h0 - y) > 0.5) return false;
    auto over = [&](double dx, double dz) { const double a = height(x - dx * R, z - dz * R), b = height(x + dx * R, z + dz * R), rise = std::fabs(b - a); return rise >= need && std::min(std::fabs(h0 - a), std::fabs(b - h0)) >= STEEP_SHARE * rise && (b - h0) * (h0 - a) > 0; };
    constexpr double D = 0.70710678; if (!over(1, 0) && !over(0, 1) && !over(D, D) && !over(D, -D)) return false; if (street(x, z, y, -STEEP_EDGE, 1e9, STEEP_LEVEL)) return false;
    if (const Cell* c = at(x, z)) for (auto& q : c->edges) { const FreeTile::Edge& e = *q.second; double u, lat; along(e, x, z, u, lat); const double L = std::hypot(e.bx - e.ax, e.bz - e.az); if (lat > e.half + e.walk || L < 0.5 || (e.heights && std::fabs(e.ya + (e.yb - e.ya) * u - y) > 2)) continue; if (!over((e.bz - e.az) / L, -(e.bx - e.ax) / L)) return false; }
    return true;
  }
  /** the drawn walls that no terrain tells of: the city's quay and retaining walls (CityData), once at the start */
  template <class C> void walls(const C& city) {
    lines.clear(); lineCells.clear(); auto put1 = [&](Line l) { const uint32_t i = (uint32_t)lines.size(); lines.push_back(l); for (int a = cell(std::min(l.ax, l.bx) - 1.5); a <= cell(std::max(l.ax, l.bx) + 1.5); a++) for (int b = cell(std::min(l.az, l.bz) - 1.5); b <= cell(std::max(l.az, l.bz) + 1.5); b++) lineCells[key(a, b)].push_back(i); };
    for (const auto& q : city.quays) if (q.top - q.low >= RIM_LEAST) put1({(float)q.ax, (float)q.az, (float)q.bx, (float)q.bz, (float)q.low, (float)q.top, true});
    for (const auto& w : city.wallLines) { const double L = std::hypot(w.bx - w.ax, w.bz - w.az); const int n = std::max(1, (int)std::ceil(L / 12)); for (int i = 0; i < n; i++) { auto m = [&](float a, float b, int k) { return a + (b - a) * k / n; }; put1({m(w.ax, w.bx, i), m(w.az, w.bz, i), m(w.ax, w.bx, i + 1), m(w.az, w.bz, i + 1), 0, w.height, false}); } }
    if (RAILINGS > 0) if (const auto& ws = city.index["legacy"]["walls"]; ws.type == ws.Arr) for (const auto& w : ws.a) {   // the drawn railings and garden walls (city_clutter.hpp railingsOf): no drop beside them
      const auto& rl = w["railing"]; if (rl.type != rl.Str || (rl.s != "bars" && rl.s != "wall")) continue; std::vector<double> flat; for (const auto& v : w["points"].a) flat.push_back(v.n); const auto pts = unpackPoints(flat);
      for (size_t i = 1; i < pts.size(); i++) { const double L = std::hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z); const int n = std::max(1, (int)std::ceil(L / 12)); const auto m = [&](double a, double b, int k) { return (float)(a + (b - a) * k / n); }; for (int k = 0; k < n; k++) put1({m(pts[i - 1].x, pts[i].x, k), m(pts[i - 1].z, pts[i].z, k), m(pts[i - 1].x, pts[i].x, k + 1), m(pts[i - 1].z, pts[i].z, k + 1), 0, 0, false, (float)RAILINGS}); } } }
  // for the tests: a wall's place near a point with its way out, the distance to the nearest standing wall that no street passes, and a ring whatever street runs through it
  struct WallSpot { bool ok = false; double x = 0, z = 0, nx = 0, nz = 0; };
  WallSpot wallNear(double x, double z, double R) const { WallSpot s; double best = R; if (const Cell* c = at(x, z)) for (auto& q : c->walls) { const Wall& w = q.second; if (w.ring->water) continue; const double dx = w.x1 - w.x0, dz = w.z1 - w.z0, L2 = dx * dx + dz * dz; if (L2 < 4) continue; const double u = std::clamp(((x - w.x0) * dx + (z - w.z0) * dz) / L2, 0.1, 0.9), px = w.x0 + dx * u, pz = w.z0 + dz * u, d = std::hypot(x - px, z - pz), L = std::sqrt(L2); if (d >= best) continue; double nx = dz / L, nz = -dx / L; if (inside(w.ring->pts, px + nx * 0.2, pz + nz * 0.2)) { nx = -nx; nz = -nz; } best = d; s = {true, px, pz, nx, nz}; } return s; }
  double wallDist(double x, double z, double y) const { double best = 9; if (const Cell* c = at(x, z)) for (auto& q : c->walls) { const Wall& w = q.second; const double dx = w.x1 - w.x0, dz = w.z1 - w.z0, L2 = dx * dx + dz * dz; if (L2 <= 0) continue; const double u = std::clamp(((x - w.x0) * dx + (z - w.z0) * dz) / L2, 0.0, 1.0), px = w.x0 + dx * u, pz = w.z0 + dz * u, d = std::hypot(x - px, z - pz); if (d >= best || w.ring->water || !fills(*w.ring, x, z, y + WALL_FROM, y + WALL_TO) || passes(*c, w, px, pz, y)) continue; best = d; } return best < 9 && ringAt(x, z, y + WALL_FROM, y + WALL_TO) ? -best : best; }
  bool solidRing(double x, double z, double y) const { return ringAt(x, z, y + WALL_FROM, y + WALL_TO) != nullptr; }
  // the drawn low walls of the tiles so far (low_walls.hpp), taken in when new ones lie there
  std::vector<std::array<double, 6>> low; std::unordered_map<int64_t, std::vector<uint32_t>> lowCells; std::unordered_map<std::string, char> lowTiles; uint32_t lowSeen = 0;
  void takeLow() { if (lowwalls::COUNT == lowSeen) return; std::lock_guard<std::mutex> g(lowwalls::LOCK); if (lowwalls::ALL.size() < lowSeen) { low.clear(); lowCells.clear(); lowTiles.clear(); lowSeen = 0; }
    for (; lowSeen < lowwalls::ALL.size(); lowSeen++) { const auto& l = lowwalls::ALL[lowSeen]; if (!lowTiles.emplace(l.tile, 1).second) continue; for (const auto& w : l.pieces) { const uint32_t i = (uint32_t)low.size(); low.push_back(w); for (int a = cell(std::min(w[0], w[2]) - 1.8); a <= cell(std::max(w[0], w[2]) + 1.8); a++) for (int b = cell(std::min(w[1], w[3]) - 1.8); b <= cell(std::max(w[1], w[3]) + 1.8); b++) lowCells[key(a, b)].push_back(i); } } }
  size_t wallCount() const { return lines.size(); }
  bool atWall(double x, double z, double y, double r) { bool hit = false; rims(x, z, r, y, [&](double, double, double, double, double, double, double) { hit = true; }); return hit && !street(x, z, y); }
  bool barred(double x0, double z0, double x1, double z1, double y) override {
    const double mx = (x0 + x1) / 2, mz = (z0 + z1) / 2, R = std::hypot(x1 - x0, z1 - z0) / 2 + 0.05; bool cut = false;
    rims(mx, mz, R, y, [&](double ax, double az, double bx, double bz, double, double, double) { if (cut) return; auto side = [](double ax, double az, double bx, double bz, double x, double z) { return (bx - ax) * (z - az) - (bz - az) * (x - ax); }; const double s0 = side(ax, az, bx, bz, x0, z0), s1 = side(ax, az, bx, bz, x1, z1); if (s0 * s1 > 0 || side(x0, z0, x1, z1, ax, az) * side(x0, z0, x1, z1, bx, bz) > 0) return; const double u = s0 == s1 ? 0.5 : s0 / (s0 - s1); cut = !street(x0 + (x1 - x0) * u, z0 + (z1 - z0) * u, y); });
    return cut;
  }
  double floorAt(double x, double y, double z) override {
    const double T = field(x, z, y); { double ys; Footing f; if (!floors.empty() && slabAt(x, z, y + DECK_THICK - STEP_STREET, ys, f) > 0 && ys > T) return ys; } if (y >= T) return T; const Cell* c = at(x, z);
    if (c) for (auto& q : c->edges) { const FreeTile::Edge& e = *q.second; if (!e.deck || !e.heights) continue; double u, lat; along(e, x, z, u, lat); if (lat > e.half + e.walk + 0.5) continue; const double Y = e.ya + (e.yb - e.ya) * u; if (Y < T - 2 && y > Y - 1 && y < Y + TUNNEL_HIGH + 2) return Y; }
    return covered && covered(x, z, y) ? y - 1 : T;
  }
  bool hard(double x, double y, double z) override {
    if (floors.solid(x, y, z, 0.1, false)) return true;   // (bridges: below, with room for a rider's head)
    const double T = field(x, z, y); const Cell* c = at(x, z); bool shut = false, under = false;
    if (c) for (auto& q : c->edges) { const FreeTile::Edge& e = *q.second; if (!e.heights) continue; double u, lat; along(e, x, z, u, lat); if (lat > e.half + (e.deck ? e.walk : 0)) continue; const double Y = e.ya + (e.yb - e.ya) * u; if (Y - T >= DECK_GAP && y < Y + 0.1 && y > (Y - T < RAMP_LOW ? T : Y - DECK_THICK)) shut = true; if (Y < T - 0.2 && y > Y && y < Y + (e.tube ? e.high : TUNNEL_HIGH)) under = true; }   // (inside a tunnel the ground overhead is not in the way, its roof is)
    if (shut || (y < T + 0.1 && !under)) { const FreeGround g = ground(x, z, y - HEAD); if (!(g.ok && g.street && g.y < y - 0.3 && g.y > y - HEAD - 0.7)) return true; }   // (where a bike can stand its rider's head has room, whatever is drawn through it)
    if (!c) return false;
    return ringAt(x, z, y, y) != nullptr && !street(x, z, y - 1.6);   // (a passage: open as wide as its street, and as high as street() counts)
  }
  bool blocks(double x, double y, double z) override {
    if (hard(x, y, z)) return true; const Cell* c = at(x, z); const double T = height(x, z); if (!c) return false;
    if (y > T + CROWN_LEAST) for (auto& q : c->crowns) { const FreeTile::Crown& w = *q.second; const double dx = x - w.x, dz = z - w.z; if (dx * dx + dz * dz > w.r * w.r) continue; const double y0 = std::isfinite(w.y) ? w.y : height(w.x, w.z), mid = y0 + (w.lo + w.hi) / 2, half = (w.hi - w.lo) / 2, k = (y - mid) / half; if ((dx * dx + dz * dz) / (w.r * w.r) + k * k < 1) return true; }
    return false;
  }
  bool post(double x0, double z0, double x1, double z1, double y) override {
    const double dx = x1 - x0, dz = z1 - z0, L2 = std::max(1e-6, dx * dx + dz * dz); const int n = std::max(1, (int)std::ceil(std::sqrt(L2) / 1.5));
    for (int i = 0; i <= n; i++) if (const Cell* c = at(x0 + dx * i / n, z0 + dz * i / n)) for (auto& q : c->posts) { const FreeTile::Post& p = *q.second; const double u = std::clamp(((p.x - x0) * dx + (p.z - z0) * dz) / L2, 0.0, 1.0); if (std::hypot(p.x - x0 - dx * u, p.z - z0 - dz * u) < p.r + 0.12 && y < (std::isfinite(p.y) ? p.y : height(p.x, p.z)) + p.h) return true; }
    return false;
  }
  bool veil(double x, double y, double z) override {
    if (const Cell* c = at(x, z)) for (auto& q : c->veils) { const FreeTile::Veil& w = *q.second; const double d2 = (x - w.x) * (x - w.x) + (z - w.z) * (z - w.z); if (d2 > w.r * w.r) continue; const double y0 = std::isfinite(w.y) ? w.y : height(w.x, w.z), k = (y - y0 - (w.lo + w.hi) / 2) / ((w.hi - w.lo) / 2); if (w.flat ? std::fabs(k) < 1 : d2 / (w.r * w.r) + k * k < 1) return true; }
    return false;
  }
  static constexpr double RAMP_LOW = 2.4, HEAD = 1.5;

 private:
  surfaces::Surfaces tubes;    // the floors of the tunnels in post/surfaces.bin
  surfaces::Surfaces floors;   // every deck: the bake's bridges, those drawn by hand, what landmarks lay out over the ground
  struct Line { float ax, az, bx, bz, lo, hi; bool fixed; float rail = 0; };   // fixed: its heights are known; else they are the ground's on its two sides, hi its own height if it has one
  std::vector<Line> lines; std::unordered_map<int64_t, std::vector<uint32_t>> lineCells;
  /** every wall's line within R that stands at the height of a bike at y: fn(its two ends, its nearest point, how far that is) */
  template <class F> void rims(double x, double z, double R, double y, F fn) {
    if (WALL_LINES < 0.5) return; auto stands = [&](double lo, double hi) { return y < hi + RIM_OVER && y + WALL_TO > lo; };
    const auto one = [&](const Line& l) { const double dx = l.bx - l.ax, dz = l.bz - l.az, L = std::hypot(dx, dz); if (L < 0.05) return; const double u = std::clamp(((x - l.ax) * dx + (z - l.az) * dz) / (L * L), 0.0, 1.0), px = l.ax + dx * u, pz = l.az + dz * u, d = std::hypot(x - px, z - pz); if (d > R) return; double lo = l.lo, hi = l.hi;
      if (l.rail > 0) { lo = height(px, pz); hi = lo + l.rail - RIM_OVER; }
      else if (!l.fixed) { const double nx = dz / L * RIM_PROBE, nz = -dx / L * RIM_PROBE, a = height(px + nx, pz + nz), b = height(px - nx, pz - nz), drop = std::fabs(a - b); lo = std::min(a, b); hi = l.hi > 0 && drop < l.hi * 0.5 ? lo + l.hi : std::max(a, b); if (hi - lo < RIM_LEAST) return; }
      else { const double nx = dz / L * 3, nz = -dx / L * 3, a = height(px + nx, pz + nz), b = height(px - nx, pz - nz); if (std::fabs(a - b) < 0.5 && hi - std::max(a, b) > 2) return; }   // (a stray one, not drawn: quays.hpp QW_STRAY_*)
      if (stands(lo, hi)) fn((double)l.ax, (double)l.az, (double)l.bx, (double)l.bz, px, pz, d); };
    if (const auto it = lineCells.find(key(cell(x), cell(z))); it != lineCells.end()) for (uint32_t i : it->second) one(lines[i]);
    // a hole's rim, from its floor to a rail over the ground; a mapped street through it at this height is the way in (street())
    holes.rims(x, z, R, [&](double ax, double az, double bx, double bz, double px, double pz, double d, double floor) {
      if (stands(floor, height(px, pz) + surfaces::HOLE_RAIL - RIM_OVER)) fn(ax, az, bx, bz, px, pz, d); });
    if (const Cell* c = at(x, z)) for (auto& q : c->steps) { const QuayWall& w = *q.second; one({(float)w.ax, (float)w.az, (float)w.bx, (float)w.bz, (float)w.low, (float)w.top, true}); }
    if (const Cell* c = at(x, z)) for (auto& q : c->edges) {   // a street above the ground beside it: its wall stands past its pavement
      const FreeTile::Edge& e = *q.second; if (!(e.rim > 0)) continue; double u, lat; along(e, x, z, u, lat); if (std::fabs(lat - e.rim) > R || lat < 0.1 || u <= 0 || u >= 1) continue; const double qx = e.ax + (e.bx - e.ax) * u, qz = e.az + (e.bz - e.az) * u, nx = (x - qx) / lat, nz = (z - qz) / lat, ox = qx + nx * (e.rim + RIM_OUT), oz = qz + nz * (e.rim + RIM_OUT), H = e.ya + (e.yb - e.ya) * u, g = height(ox, oz);
      if (H - g < RIM_LEAST || (e.park && H - g <= RIM_BANK) || !stands(g, H)) continue; bool on = false; for (auto& o : c->edges) { double v, w; along(*o.second, ox, oz, v, w); if (w <= o.second->half + o.second->walk) { on = true; break; } } if (!on) for (auto& r : q.first->paved) if (ox > r.x0 && ox < r.x1 && oz > r.z0 && oz < r.z1 && inside(r.pts, ox, oz)) { on = true; break; } if (on) continue;
      const double rx = nx * e.rim, rz = nz * e.rim; fn(e.ax + rx, e.az + rz, e.bx + rx, e.bz + rz, qx + rx, qz + rz, std::fabs(lat - e.rim)); }
  }
  /** is this wall open at p: a street of this level runs through it there (a passage, an arcade), as wide as it is; a street that only grazes a house is not a hole in it */
  template <class C, class W> bool passes(const C& c, const W& w, double px, double pz, double y) const {
    bool in = false; for (auto& q : c.edges) { const FreeTile::Edge& e = *q.second; double u, lat; along(e, px, pz, u, lat); if (lat > e.half || (e.heights && std::fabs(e.ya + (e.yb - e.ya) * u - y) >= 2)) continue; in = true; if (lat <= PASSAGE_CORE) return true;
      const double L = std::hypot(e.bx - e.ax, e.bz - e.az); if (L < 0.01) continue; const double ex = (e.bx - e.ax) / L, ez = (e.bz - e.az) / L, ax = e.ax - ex, az = e.az - ez, bx = e.bx + ex, bz = e.bz + ez; auto s = [](double ax, double az, double bx, double bz, double x, double z) { return (bx - ax) * (z - az) - (bz - az) * (x - ax); };
      if (s(ax, az, bx, bz, w.x0, w.z0) * s(ax, az, bx, bz, w.x1, w.z1) <= 0 && s(w.x0, w.z0, w.x1, w.z1, ax, az) * s(w.x0, w.z0, w.x1, w.z1, bx, bz) <= 0) return true; }
    return !in && open && open(px, pz, y, 0, 1e9);
  }
  struct Wall { float x0, z0, x1, z1; const FreeTile::Ring* ring; };
  struct Cell { std::vector<std::pair<FreeTile*, const FreeTile::Edge*>> edges; std::vector<std::pair<FreeTile*, const FreeTile::Ring*>> rings; std::vector<std::pair<FreeTile*, Wall>> walls; std::vector<std::pair<FreeTile*, const FreeTile::Post*>> posts; std::vector<std::pair<FreeTile*, const FreeTile::Crown*>> crowns; std::vector<std::pair<FreeTile*, const FreeTile::Veil*>> veils; std::vector<std::pair<FreeTile*, const FreeTile::Ring*>> laid, soils; std::vector<std::pair<FreeTile*, const QuayWall*>> steps; FreeTile* lastIn = nullptr; };
  std::unordered_map<int64_t, Cell> cells; std::unordered_map<std::string, std::unique_ptr<FreeTile>> tiles; std::unordered_map<FreeTile*, std::vector<int64_t>> in;
  static int cell(double v) { return (int)std::floor(v / FREE_CELL); }
  static int64_t key(int a, int b) { return ((int64_t)a << 32) ^ (uint32_t)b; }
  const Cell* at(double x, double z) const { auto it = cells.find(key(cell(x), cell(z))); return it == cells.end() ? nullptr : &it->second; }
  template <class V, class P> static void put(V& v, FreeTile* t, P p) { if (v.empty() || v.back().second != p) v.push_back({t, p}); }
  static void along(const FreeTile::Edge& e, double x, double z, double& u, double& lat) { const double dx = e.bx - e.ax, dz = e.bz - e.az, L2 = dx * dx + dz * dz; u = L2 > 0 ? std::clamp(((x - e.ax) * dx + (z - e.az) * dz) / L2, 0.0, 1.0) : 0; lat = std::hypot(x - e.ax - dx * u, z - e.az - dz * u); }
  static bool inside(const Flat& r, double x, double z) { bool o = false; const size_t n = r.size() / 2; for (size_t i = 0, j = n - 1; i < n; j = i++) if ((r[2 * i + 1] > z) != (r[2 * j + 1] > z) && x < (r[2 * j] - r[2 * i]) * (z - r[2 * i + 1]) / (r[2 * j + 1] - r[2 * i + 1]) + r[2 * i]) o = !o; return o; }
  /** does this ring's thing stand between y0 and y1 here */
  bool fills(const FreeTile::Ring& r, double x, double z, double y0, double y1) const { const double T = height(x, z); if (r.water) return y0 - WALL_FROM < T + WATER_HIGH;   // (from a quay too: nobody hops into the river; a bridge's own width is open)
    const double b = std::isfinite(r.base) ? std::min(r.base, T) : T, top = (std::isfinite(r.base) ? r.base : T) + r.high; return y1 > (r.low > 0 ? b + r.low : b - 3) && y0 < top; }
  const FreeTile::Ring* ringAt(double x, double z, double y0, double y1) const {
    const Cell* c = at(x, z); if (!c) return nullptr;
    for (auto& q : c->rings) { const FreeTile::Ring& r = *q.second; if (x < r.x0 || x > r.x1 || z < r.z0 || z > r.z1 || (r.water && y0 == y1) || !inside(r.pts, x, z)) continue; bool hole = false; for (auto& h : r.holes) hole = hole || inside(h, x, z); if (!hole && fills(r, x, z, y0, y1)) return &r; }
    return nullptr;
  }
};

}  // namespace ride
}  // namespace geo
