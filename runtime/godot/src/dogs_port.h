// DogsPort — the dogs on leads beside the walkers (the Godot draw of geo/dogs.hpp DogWalks).
// Counterpart in the TS: render/dog-walks.ts (DogWalks): the nearest dogs (quality.h dogMax) round the rider, each a dogkit body skinned on a RenderingServer skeleton
// (driven from DogWalks' Skel absolute matrices), its lead a thin tube along DogWalks' lead curve. The breeds are meshed one after another on a worker thread
// (buildDogGeometry, the commonest first) and adopted one a frame. No Godot types leak out of the .cpp (dogs.hpp's Vector3 is avatarkit's).
// Skipped: fur shells (quality low is geometry only, as dog-walks.ts QUALITY), the PEOPLE light layer. where() feeds the rider's bump check (game/loop.hpp dogWhere, game.ts:4129).
// Env: GP_NODOGS=1 kills the layer; the log line RIDE-DOGS (live / drawn / breeds meshed) prints every 5 s in a test ride or with GP_DEBUG.
#pragma once
#include <memory>
#include <godot_cpp/classes/node3d.hpp>
#include "sim/crowd.hpp"

namespace cityport {

// test aid (GP_DOGCAM / GP_DOGPOS): the nearest drawn dog, TS frame
struct NearDog { bool ok = false; double x = 0, y = 0, z = 0, heading = 0; };
bool nearestDog(NearDog& o);

class DogsPort {
 public:
  struct Impl;
  DogsPort(godot::Node3D* parent, const std::map<std::string, double>& breeds);
  ~DogsPort();
  // a walker the crowd drew as a body this frame (CrowdFleet::draw): kept if it has a dog; `groundY` as CrowdFleet::draw's (the dog's feet are at the walker's)
  void add(const geo::sim::Walker& w, double groundY);
  // end of frame: dog-walks.ts update for the walkers added since the last call, then the Godot nodes follow; (rx, rz) the rider, TS frame
  void update(double dt, double rx, double rz);
  bool where(int id, double& x, double& z, double& heading, double hand[2]) const;   // dog-walks.ts:103
  int live() const;
  int drawn() const;
 private:
  std::unique_ptr<Impl> I;
};

}  // namespace cityport
