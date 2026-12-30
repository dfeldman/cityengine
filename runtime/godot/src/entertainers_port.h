// entertainers_port.h — render/street-entertainers.ts (geo/street_entertainers.hpp, geo/street_entertainers_clips.hpp) in the ride.
//   worker thread:  EntertainersBuilder::init(cityData, city) once; tile(key, tx, tz, out) per tile -> the tile's acts in `out.entSpots` (the TS layer's build: hotspots + big paved squares).
//   main thread:    entSetTile / entDropTile as a tile is adopted / released; entTick(simRoot, ...) once a frame (bakes the seven bodies on a worker, adopts one a frame, lays out and draws the acts near the eye).
// All three main-thread calls take the ride's `simRoot` (TS frame under it): a new root (a restarted ride) resets everything. Skipped: the CPU clear-ground check (clear/TriGrid rays the scene's meshes): spots are
// placed by the layer's own fits() (buildings, roads, water, green, ground height) and drawn as placed.
// Tunables: quality.h `entertainers` (--q.entertainers=0), `entertainerRange`; env GP_NOENTERTAINERS=1 kills it (GP_NOEXTRAS=1 too).
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace geo { struct CityData; class City; }
namespace godot { class Node3D; }

namespace gp {
struct TileGround;

/** street-entertainers.ts:149 Spot, plain: x, y, z, yaw, act (street_entertainers::Act), hot = a hotspot's (the TS `at`) */
struct EntSpot { double x = 0, y = 0, z = 0, yaw = 0; int act = 0; bool hot = false; };

struct EntertainersBuilder {
  EntertainersBuilder();
  ~EntertainersBuilder();
  void init(const geo::CityData& cd, geo::City& city);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  long placed() const;   // spots found over the tiles built so far
  struct Impl;
  std::unique_ptr<Impl> I;
};

void entSetTile(godot::Node3D* root, long tileKey, const std::vector<EntSpot>& spots);
void entDropTile(godot::Node3D* root, long tileKey);
void entTick(godot::Node3D* root, double dt, double eyeX, double eyeZ, const std::function<double(double, double, double)>& heightAt);
}  // namespace gp
