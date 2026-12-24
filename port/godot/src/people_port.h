// people_port.h — people who are placed rather than walk, in the ride: render/beach-crowd.ts (loungers, towels, umbrellas), buskers.ts, cable-riders.ts (all in geo/people.hpp) and
// sim/players.ts (geo/sim/players.hpp: the games on the sports courts; their bodies are the street crowd's).
//   worker thread:  PeopleBuilder::init(cityData, city) once; tile(key, tx, tz, out) after the tile's other parts -> out.people (what stands in it).
//   main thread:    peopleSetTile / peopleDropTile as a tile is adopted / released; peopleTick once a frame after the trains moved; courtPlayersTick between the crowd's begin and end.
// The bodies are baked on one worker, a kind at a time, when the first tile (or cable car) that needs them comes near; at most one is adopted a frame.
// Tunables: quality.h beachCrowd, buskers, cableRiders, courtPlayers and their ranges. GP_NOPEOPLE=1 kills it; GP_PEOPLEDEBUG=1 prints where people are (to aim shots).
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace geo { struct CityData; class City; namespace sim { struct Walker; } }
namespace godot { class Node3D; }
namespace snd { struct Mover; struct BirdsNear; }

namespace gp {
struct TileGround;
struct PeopleTile;   // people_port.cpp
struct CableCar { double x, y, z, heading, pitch, len, seed; int kind; };

struct PeopleBuilder {
  PeopleBuilder(); ~PeopleBuilder();
  void init(const geo::CityData& cd, geo::City& city);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  struct Impl; std::unique_ptr<Impl> I;
};

using HeightAt = std::function<double(double, double)>;
void peopleSetTile(godot::Node3D* root, long tileKey, const std::shared_ptr<PeopleTile>& t);
void peopleDropTile(godot::Node3D* root, long tileKey);
void peopleTick(godot::Node3D* root, double dt, double x, double z, const std::vector<CableCar>& cars, const HeightAt& heightAt);
void courtPlayersTick(godot::Node3D* root, double dt, double x, double z, const std::function<void(const geo::sim::Walker&)>& draw, const HeightAt& heightAt);
void busksNear(godot::Node3D* root, double x, double z, double r, std::vector<snd::Mover>& out);   // sound: who plays here
}  // namespace gp
