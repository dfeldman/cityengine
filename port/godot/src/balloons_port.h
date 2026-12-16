// balloons_port.h — render/paris/balloons.ts on the Godot side: Paris's two tethered balloons (the Ballon de Paris over the Parc Andre-Citroen, the Vasque Paris 2024 over the Tuileries) going
// up and down on their cables every few minutes (geo/balloons.hpp: the cycle, the sway matrices, citroenBallonFloat / vasqueFloat). Main thread: when the rider is within quality.h balloonRange
// and the balloon's tile is loaded, the float and cable meshes are built once and each frame the nodes are posed. Boarding (the transit ride) is not ported: the game is hands-off.
// Tunables: quality.h balloons / balloonRange; env GP_NOBALLOONS=1 kills it; GP_BALLOONLOG prints when one is built; GP_BALLOONFORCE=1 builds without the tile / range gate.
#pragma once
#include <memory>

namespace godot { class Node3D; }
namespace geo { struct CityData; }
namespace gp { struct GroundMats; }

namespace cityport {
class BalloonPort {
 public:
  BalloonPort(godot::Node3D* parent, gp::GroundMats* mats, geo::CityData& cd);
  ~BalloonPort();
  /** one frame: (x, z) the rider in the city's frame */
  void update(double dt, double x, double z);
  int count() const;      // the balloons this city has (2 in Paris, else 0)
  int built() const;
  long triangles() const;
  /** the height over its moored place of balloon i now (0 when not built), for the stats */
  double height(int i) const;
 private:
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace cityport
