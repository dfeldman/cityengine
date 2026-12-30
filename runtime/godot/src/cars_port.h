// CarFleet — real carkit bodies for the traffic cars and buses (replaces the box placeholders of ride_port.cpp drawSims).
// Counterpart in the TS: render/street-fleet.ts (StreetFleet) + render/paris/cars.ts (PARIS_CARS) over assetkit/carkit's render/fleet.ts (Fleet).
// One ArrayMesh per carkit shapeKey (built once, on first need), one MultiMesh per shape with the paint colours as per-instance custom data,
// one shared wheel MultiMesh. Cars beyond FAR_M are not drawn here: draw() returns false and the caller draws its box stand-in (as the TS's `far` draw).
// Skipped: two-wheelers (still boxes).
#pragma once
#include "profile/profile.hpp"
#include <memory>
#include <godot_cpp/classes/node3d.hpp>
#include "carkit.hpp"
#include <vector>
#include "sim/traffic.hpp"
#include "parking.hpp"

namespace bp { class Pool; }

namespace cityport {

class CarFleet {
 public:
  struct Impl;
  CarFleet(godot::Node3D* parent, geo::ProfilePtr place);
  ~CarFleet();
  // one frame: `cam` is the camera in the TS frame (x, y, z); `have` false puts every car near
  void begin(double dt, double camX, double camZ, bool have);
  // true: drawn here. false: the caller draws its stand-in; tall()/paint() say which and in what colour
  bool draw(geo::sim::Vehicle& v, const geo::carkit::HeightFn& groundAt);
  bool tall() const;                  // taller than street-fleet.ts BOX_HEIGHT: the stand-in is the bus box
  const float* paint() const;         // the car's colour, rgb
  void end();
  // parked cars (street-fleet.ts park): a tile's occupied stalls come with the tile (main thread), go with it; static, placed once on first sight, drawn within gq parkedRange
  void parkTile(long tile, const std::vector<geo::Stall>& stalls);
  void unparkTile(long tile);
  void drawParked(const geo::carkit::HeightFn& groundAt, double focusX, double focusZ);   // after begin(), before end(); the focus (the rider) is what the parked cars' blob shadows are measured from (life.ts:510)
  void setBlobs(bp::Pool* p);         // the moving things' blob pool (blobs_port.h): street-fleet.ts:381 the carkit's own spec-sized blob under each car, life.ts:510 under each parked one
  std::vector<geo::Stall> parkedNear(double x, double z, double r) const;   // city.parkedNear (city.ts:2260): the occupied stalls of the loaded tiles within r of (x, z), for traffic.setParked
  // test aid (GP_CARCAM): the carkit car drawn this frame nearest the camera (one with lettering preferred); false when none
  bool nearestCar(double& x, double& y, double& z, double& heading) const;
  int parkedNow() const;
  int parkedTotal() const;
  // stats
  int shapes() const;                 // distinct meshes built
  int nearNow() const;                // cars drawn here this frame
  int nearMax() const;
  long capHits() const;  // near cars not drawn for a full pool (per-shape or wheels)
  int wheelsMax() const;
  int wheelsNow() const;
 private:
  std::unique_ptr<Impl> I;
};

}  // namespace cityport
