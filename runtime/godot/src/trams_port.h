// TramFleet — the streetcars, cable cars, light rail (and, on a desktop, the metro viaduct's and the main line's trains) of render/life.ts, drawn.
// The sim is geo::sim::Trains (runtime/geo/sim/trains.hpp, golden-checked against the real Life); this class feeds it the rails of the tiles as they are adopted
// (tile-streamed: tileIn / tileOut, a line with no tile left is tombstoned), steps it once a frame, and draws each car in range as one instance of a
// shared MultiMesh (worker-built body, tinted per copy, scaled to the stock's shadow dimensions).
// Skipped: the region's detailed models (render/sf/trains.ts, paris/trains.ts: the PCC, cable car, Muni LRV, Citadis ...) — every kind wears carriage() stretched to its
// stock's length and width, in the stock's livery; the gondola's hang level.
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include <godot_cpp/classes/node3d.hpp>
#include "sim/trains.hpp"
#include "tile.hpp"

namespace bp { class Pool; }

namespace cityport {

class TramFleet {
 public:
  struct Impl;
  TramFleet(godot::Node3D* parent, const std::string& stock);
  ~TramFleet();
  geo::sim::Trains& sim();
  // a tile arrived / went (main thread): its rails and tram stops
  void tileIn(long key, const std::vector<geo::sim::TrainRailIn>& rails, const std::vector<geo::Point>& stops);
  void tileOut(long key);
  // one render frame: steps the trains by dt and draws the cars within range of `focus`
  void update(double dt, const std::vector<geo::sim::Obst>& vehicles, const std::vector<geo::sim::Obst>& walkers, geo::Point at, geo::Point focus,
              const std::function<double(double, double)>& groundAt);
  void setEye(double x, double z);   // the camera: how much of a car is drawn goes by it, not by the rider
  void setBlobs(bp::Pool* p);   // life.ts:742 the blob under each car drawn (blobs_port.h)
  int nearNow() const;
  int nearMax() const;
  long capHits() const;
  int railsLive() const;
  int trainsLive() const;
  double updateMsMax() const;
  // test aid (GP_TRAMCAM): the street car nearest the rider this frame, x, y, z, heading; false when none
  bool nearestCar(double& x, double& y, double& z, double& heading) const;
  /** (test: live.py car=20 a tram or streetcar, 21 a cable car, 22 a tram standing with its doors open, 23 a cable car standing) the one nearest a point, which moves to it: the camera goes along. Says which, every 2 s */
  bool lookCar(int what, double& x, double& z, double& heading) const;
 private:
  std::unique_ptr<Impl> I;
};

}  // namespace cityport
