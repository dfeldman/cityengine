// terraces_port.h — render/terraces.ts (geo/terraces.hpp) wired as a per-tile layer, the way arcades_port.h adds its own.
//   worker thread:  TerracesBuilder::init(cityData, city) once; tile(key, tx, tz, out) per tile -> one gp::Part in the tile's TileGround:
//                     mat "cartoonStatic" tag "solid"   the tables, chairs, pots, boards, planters and dishes (terraces.ts: cartoonMaterial 'cartoonTerrace', the non-stone static one)
//                   and the tile's taken chairs in `out.seats` (cafe-diners.ts Seat), which the ride adopts into the CrowdFleet's diners (crowd_port.h) with the tile.
// Ground: the TS picks the highest DRAWN ground triangle near the kerb (groundSampler); here the chairs stand on terrain.heightAt + 0.15, the TS's fallback where no drawn ground answers.
// Tunables: quality.h `terraces` (--q.terraces=0), `cafeDiners`; env GP_NOTERRACES=1 off (GP_NODINERS=1: terraces without anyone sitting, which also drops the dishes, as the TS does).
//           Region gate: the profile's furniture.terraces (Paris), as game.ts:1013.
#pragma once
#include <atomic>
#include <memory>
#include <string>

namespace geo { struct CityData; class City; }

namespace gp {
struct TileGround;

/** cafe-diners.ts:30 Seat: a taken chair's foot point (TS frame, y absolute) and the way it faces */
struct DinerSeat { double x = 0, y = 0, z = 0, yaw = 0, tx = 0, ty = 0, tz = 0; };   // people: and the foot of its table

struct TerracesBuilder {
  TerracesBuilder();
  ~TerracesBuilder();
  void init(const geo::CityData& cd, geo::City& city);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  bool wantsDiners() const;
  long builtTerraces() const;  // totals over the tiles built so far (the smoke line)
  long builtSeats() const;
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp
