// boats_port.h — render/boats.ts + render/river-traffic.ts (geo/boats.hpp, geo/river_traffic.hpp, geo/ships.hpp) on the Godot side.
//   BoatsBuilder  worker thread, per tile (like arcades_port): the moored boats of the tile's water -> one gp::Part, mat "cartoonBoat" (cartoon shader, marine look), group 3.
//   BoatFleet     main thread: the boats going to and fro along the Seine (river.json) or the Bay's routes (sf/boats.ts SF_ROUTES). The bodies are built on a worker thread
//                 (pure C++) and adopted when ready; each frame update() steps every path (geo::rivertraffic::Traffic) and sets the node poses. Every path ping-pongs
//                 and clamps at its ends, so it runs forever with no input. Water levels come from the loaded tiles' water rings (tileIn / tileOut, copied on the worker).
// Tunables: quality.h boats / riverTraffic / boatCap / boatRange; env GP_NOBOATS=1 turns both off, GP_DEBUG prints a line per tile with boats.
#pragma once
#include <atomic>
#include <memory>
#include <string>
#include <vector>

namespace godot { class Node3D; }
namespace geo { struct CityData; class City; struct TileData; }

namespace gp {
struct TileGround;
struct GroundMats;

struct BoatsBuilder {
  BoatsBuilder();
  ~BoatsBuilder();
  void init(const geo::CityData& cd, geo::City& city);
  void tile(const std::string& key, int tx, int tz, TileGround& out);
  long boatsBuilt() const;
  long tilesBuilt() const;
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace gp

namespace cityport {
/** a water area's outline (flat x, z) and level, copied off a tile on the worker */
struct WaterRing { std::vector<double> ring; double level = 0; std::vector<std::vector<double>> holes; };
std::vector<WaterRing> waterOf(const geo::TileData& t);

class BoatFleet {
 public:
  BoatFleet(godot::Node3D* parent, gp::GroundMats* mats, const geo::CityData& cd);
  ~BoatFleet();
  void tileIn(long key, int tx, int tz, std::vector<WaterRing> water);
  void tileOut(long key);
  /** one frame: steps every path by dt and poses the boats; (x, z) is the rider */
  void update(double dt, double x, double z, double fx = 0, double fz = 0);   // fx, fz: where the camera looks, if known
  std::string tally() const;   // the port's own boats, by level
  int moving() const;      // boats built
  int drawnNow() const;    // boats on show this frame
  int drawnMax() const;
  int paths() const;
  double updateMsMax() const;
  double adoptMsMax() const;   // the worst frame spent uploading boats
 private:
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace cityport
