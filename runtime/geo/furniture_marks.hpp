// furniture_marks.hpp — PORT-ONLY: the places of the well modelled street and park furniture (furniture_fine.hpp). While somebody collects (Collect), the builders of boulevard_furniture.hpp,
// us_furniture.hpp, street_extras.hpp, models.hpp, terraces.hpp and paris_venues_gardens.hpp leave a mark (kind, place, colours) beside their builder instead of laying boxes; placeModel carries the marks
// from a model to the street's mesh, and godot/src/furniture_port.h draws them, near and far. Nobody collecting (the goldens, previews): the TS's own shapes, unchanged.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace geo {
struct MeshBuilder;
namespace fine {
enum Kind : int { CHAIR = 0, ARMCHAIR, RECLINER, BOULEVARD_BENCH, DOWNTOWN_BENCH, PLANK_BENCH, STEEL_BENCH, STEEL_BACK_BENCH, STONE_BENCH, BISTRO_CHAIR, BISTRO_TABLE, METAL_CHAIR, PLANTER, FLOWER_BOX = PLANTER + 4, CAGE_BIN = FLOWER_BOX + 4, HOOP_BIN, DOWNTOWN_BIN,
  POSTE_BOX, USPS_BOX, HORODATEUR, METER, BOULEVARD_SHELTER, DOWNTOWN_SHELTER, POTELET, HYDRANT, CANNON, DISH, NEWS_LOW = DISH + 5, NEWS_TALL, HOOP, BIKE, BIKE_STEP, BIKE_BASKET, BIKE_STEP_BASKET, DOCK, TERMINAL, VELIB_TERMINAL, PICNIC, PARASOL, TRIPLE_BIN, POSTER_BOARD, MAP_KIOSK, BILLBOARD, HUT, NEWSSTAND, MORRIS, SUCETTE, SUCETTE_TALL, SENIOR,
  CAFE_SLATE, CAFE_PAINTED, TAP, SANISETTE, TREE_PIT, TREE_GUARD, GLASS_BELL, PLAY_TOWER, SWINGS, SWINGS3, SWINGS4, CLIMB_NET, SPRING_RIDER, GOAL, HANDBALL, RUGBY, GRIDIRON, BASKET, NET_POST, BED_STEEL, BED_SETTS, BED_BRICK,
  FRONT_DOOR, FRONT_DOOR_GLASS, PORTE, DOOR_STEP, STOOP_IRON, STOOP_WOOD, LETTER_BOX, METER_BOX, METER_HATCH, DOOR_PHONE, NUMBER_ENAMEL, NUMBER_BRASS, SCRAPER, GUARD_IRON, GUARD_STONE, DOWNPIPE, CELLAR, CELLAR_GLASS, DOOR_LAMP, DOOR_POT, DOOR_BUSH,
  LAMP_COLUMN, LANTERN, CABINET_DOUBLE, CABINET_SINGLE, COVER_CROSSED, COVER_RINGED, TURF_EDGE, TURF_EDGE_B, GULLY, SIGNAL_SLIM, SIGNAL_US, SIGNAL_US_MAST, SIGNAL_ARM, SIGNAL_HEAD, STEEL_BOLLARD, TERRACE_SCREEN, CONTAINER, CONTAINER20, YARD_MAST, BIG_BELLY, GREEN, GARAGE_DOOR = GREEN + 32, DOOR_STEPS = GARAGE_DOOR + 8, POT, PLANT = POT + 16, FENCE = PLANT + 24, WORKS = FENCE + 17, KERB = WORKS + 16, ROUND_STAND = KERB + 16, ROUND_COLUMN, SIGNAL_SLIM_L, SIGNAL_US_L, SIGNAL_US_MAST_L, KINDS };   // (the news kiosk of San Francisco, open and shut)   // WORKS + k: works_fine.hpp   // KERB + k: kerb_fine.hpp   // FENCE + part: fence_parts.hpp   // POT + k, PLANT + k: pots_fine.hpp   // GARAGE_DOOR + k: garage_doors.hpp;   // GREEN + k: the scanned pots and plants, geo/greens.hpp
       // (DISH: coffee, wine, beer, a salad, a steak with chips: at the origin on a table top .735 up)
using Tint = std::array<double, 3>;
/** a piece at x, y, z facing yaw (+z ahead at 0); a, b: its two colours, where its kind takes them; tall, wide: its height and its breadth, of its own */
struct Mark { int kind = 0; double x = 0, y = 0, z = 0, yaw = 0; Tint a{1, 1, 1}, b{1, 1, 1}; double tall = 1, wide = 1, upX = 0, upZ = 0; };   // upX, upZ: rise of the ground along its own x and z, m a metre
inline thread_local bool collecting = false;
inline thread_local std::unordered_map<const MeshBuilder*, std::vector<Mark>> MARKS;
inline std::unordered_map<const MeshBuilder*, std::vector<Mark>> MEMO;      // what placeModel's memoised models noted when they were built (it lives and is guarded as MODEL_MEMO is)
struct Collect { bool was; explicit Collect(bool on) : was(collecting) { collecting = on; MARKS.clear(); } ~Collect() { static const bool log = std::getenv("GP_FURNLOG") != nullptr; if (log && collecting) for (const auto& q : MARKS) for (const Mark& m : q.second) if (std::fabs(m.x) + std::fabs(m.z) > .001 || m.kind < 9 || m.kind > 15) std::fprintf(stderr, "FURNLOST %d %.2f %.2f %.2f\n", m.kind, m.x, m.y, m.z);   // (the terraces' loose patterns stand at 0, 0)
    collecting = was; MARKS.clear(); } };
/** true: the piece is noted, the caller lays nothing */
inline bool mark(const MeshBuilder& out, int kind, double x = 0, double y = 0, double z = 0, double yaw = 0, Tint a = {1, 1, 1}, Tint b = {1, 1, 1}, double tall = 1, double wide = 1) { if (!collecting) return false; MARKS[&out].push_back({kind, x, y, z, yaw, a, b, tall, wide}); return true; }
/** a table with a chair at either side along its own x (d out), a parasol over it when `cloth` is given: false when nobody collects */
inline bool cafe(const MeshBuilder& out, double x, double y, double z, double yaw, double d, Tint top, Tint chair, const Tint* cloth, int chairKind = METAL_CHAIR) { if (!collecting) return false; mark(out, BISTRO_TABLE, x, y, z, yaw, top); const double c = std::cos(yaw), s = std::sin(yaw);
  if (d > 0) for (double q : {-d, d}) mark(out, chairKind, x + q * c, y, z - q * s, yaw + (q > 0 ? -M_PI / 2 : M_PI / 2), chair, chair); if (cloth) mark(out, PARASOL, x, y, z, yaw + .3, *cloth, {(*cloth)[0] * .9 + .06, (*cloth)[1] * .9 + .06, (*cloth)[2] * .9 + .06}); return true; }
/** placeModel: a model has just been built into its memo */
inline void built(const MeshBuilder& memo) { const auto it = MARKS.find(&memo); if (it == MARKS.end()) MEMO.erase(&memo); else { MEMO[&memo] = std::move(it->second); MARKS.erase(it); } }
inline void place(std::vector<Mark> q, const MeshBuilder& to, double x, double y, double z, double heading) { const double c = std::cos(heading), s = std::sin(heading); auto& o = MARKS[&to]; for (Mark& m : q) { const double px = m.x, pz = m.z; m.x = x + px * c + pz * s; m.y += y; m.z = z - px * s + pz * c; m.yaw += heading; o.push_back(m); } }
/** placeModel: what the model noted, placed with it into `to` */
inline void carry(const MeshBuilder& memo, const MeshBuilder& to, double x, double y, double z, double heading) { if (!collecting) return; const auto it = MEMO.find(&memo); if (it != MEMO.end()) place(it->second, to, x, y, z, heading); }
/** the same for a loose part (terraces.hpp stamp) */
inline void along(const MeshBuilder& part, const MeshBuilder& to, double x, double y, double z, double heading, double sx = 1, double sz = 1) { if (!collecting) return; const auto it = MARKS.find(&part); if (it == MARKS.end()) return; std::vector<Mark> q = it->second; for (Mark& m : q) { m.x *= sx; m.z *= sz; } place(std::move(q), to, x, y, z, heading); }
/** a builder that may stand where an earlier one stood in memory */
inline void fresh(const MeshBuilder& b) { MARKS.erase(&b); }
/** (the courts' builder is broken up before the caller sees it: its marks wait here for the tile's) */
inline thread_local std::vector<Mark> COURTS;
inline std::vector<Mark> take(const MeshBuilder& of) { const auto it = MARKS.find(&of); if (it == MARKS.end()) return {}; std::vector<Mark> q = std::move(it->second); MARKS.erase(it); return q; }
/** a whole number from a seed, 0 .. n - 1 */
inline int pick(double seed, int n) { uint32_t h = (uint32_t)(int64_t)std::floor(seed * 16) * 2654435761u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; return (int)(h % (uint32_t)n); }
}  // namespace fine
}  // namespace geo
