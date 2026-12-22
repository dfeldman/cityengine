// ferris_port.h — render/sf/ferris.ts FerrisWheel (geo/ferris.hpp) on the Godot side: the SkyStar wheel at Fisherman's Wharf (San Francisco) or La Grande Roue de Paris
// at the Concorde (Paris), turning with its gondolas / cabins hung upright. Main thread: when the rider is within quality.h ferrisRange of the wheel and the wheel's tile
// is loaded, the meshes are built once (the turning rims and spokes; one gondola mesh shared by every gondola; the Roue's legs) and each frame the nodes are posed.
// Boarding: ride() is what the transit boards (geo/game/ferris_ride.hpp).
// Tunables: quality.h ferris / ferrisRange; env GP_NOFERRIS=1 kills it; GP_FERRISLOG prints when it is built.
#pragma once
#include <memory>

namespace godot { class Node3D; }
namespace geo { struct CityData; namespace game { class BoardRide; } }
namespace gp { struct GroundMats; }

namespace cityport {
class FerrisPort {
 public:
  FerrisPort(godot::Node3D* parent, gp::GroundMats* mats, geo::CityData& cd);
  ~FerrisPort();
  /** one frame: (x, z) the rider in the city's frame */
  void update(double dt, double x, double z);
  bool built() const;
  bool shown() const;
  long triangles() const;
  geo::game::BoardRide* ride();   // null: no wheel in this city
  /** where the wheel stands (the hub's x, z), for tests; false when this city has none */
  bool where(double& x, double& z) const;
 private:
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace cityport
