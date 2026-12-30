// zoo_port.h — render/zoo.ts in the ride: zoo animals, the bison, swans, geese, deer, rabbits and peacocks in their paddocks (geo/zoo.hpp), with their fences.
//   zooInit once, on the main thread, with the city's whole water; zooTick once a frame. A species' model is read and its clips baked to a bone texture on a worker when the rider comes within zoo.ts LOAD of a
//   herd; one is adopted a frame. The herds are data, not tiles', so nothing is dropped with a tile: a herd past quality.h zooRange is neither moved nor drawn (its fence is hidden).
// Tunables: quality.h zoo, zooRange; ZOO_FPS below. GP_NOZOO=1 kills it; GP_ZOODEBUG=1 prints where the herds stand.
#pragma once
#include <string>
#include <vector>
#include "places/zoo_herds.hpp"
#include "../../geo/surfaces/holes.hpp"
namespace geo { class Projection; struct WaterBody; class Terrain; }
namespace godot { class Node3D; }
namespace gp {
void zooInit(godot::Node3D* root, const std::string& repo, const geo::Projection& proj, const geo::places::ZooHerds& herds, const std::vector<geo::WaterBody>& water, geo::Terrain& terrain, double riverDrop, const geo::surfaces::Holes& holes);
bool zooHas(godot::Node3D* root);   // zooInit has run for this ride
void zooTick(godot::Node3D* root, double dt, double x, double z, double fwdX, double fwdZ);
}  // namespace gp
