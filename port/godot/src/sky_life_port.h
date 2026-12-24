// sky_life_port.h — render/aircraft.ts (geo/aircraft.hpp) and render/birds.ts + birdkit (geo/birds.hpp) on the Godot side: the sky's life, drawn.
//   Aircraft  the sim is geo::aircraft::Aircraft (golden-checked against the TS): every pool's instances (matrix + livery) land in one MultiMesh per pool, a child of
//             the sim root (the TS frame). Airliners, balloons, the airship and light planes are placed camera-relative inside 470 m (aircraft.ts farCompose), so a plain
//             depth test draws them; helicopters, float planes and the wing-flapping bird flocks sit at their real positions. Every craft is an event with a `left`: it comes
//             in, crosses and is dropped, so a ride that runs for hours never accumulates anything.
//   Birds     the scenery ground birds (pigeons, crows, gulls ... on pavements, lawns, shores): geo::birds::Birds decides flocks cell by cell round the rider
//             from the loaded tiles' snapshots (SkyTile, copied on the worker), each bird a birdkit state machine; ten part MultiMeshes per species.
//   Critters  render/critters.ts + assetkit/critterkit (geo/critters.hpp): squirrels, rabbits, foxes, coyotes and the cemetery cats, decided cell by cell from the same tile snapshots as the birds
//             (so SkyTile keeps the bird data while either layer is on); twenty part MultiMeshes per coat. quality.h critters / critterCap / critterDraw; GP_NOCRITTERS=1 kills it, GP_CRITTERSDENSE=1 is ?critters=1.
//             A RIDE-CRITTERS line with the counts prints at teardown.
// Tunables: quality.h aircraft / aircraftScale / birds / birdCap / birdDraw; env GP_NOAIRCRAFT=1, GP_NOBIRDS=1, GP_NOEXTRAS=1 kill them; GP_SKYBUSY=N is ?aircraft=N,
// GP_BIRDSDENSE=1 is ?birds=1; GP_SKYSEED pins the sky's random seed (a fresh sky each ride otherwise). A RIDE-SKYLIFE line with the counts prints at teardown.
#pragma once
#include <memory>
#include <vector>

namespace geo { namespace fowl { struct Tile; } }
namespace godot { class Node3D; }
namespace geo { struct CityData; struct TileData; }

namespace snd { struct BirdsNear; }
namespace cityport {

/** a water area's outline (flat x, z) and level, copied off a tile on the worker (the float planes and hot-air balloons fly over the water's surface) */
struct SkyWater { std::vector<double> ring; double level = 0; };
struct SkyRoof { double x = 0, z = 0, baseY = 0, top = 0; bool hasBase = false; };   // game.ts:1117 roofAt: a building's first vertex, its base, its height
struct SkyBirdData;   // birds.ts's view of a tile: its streets, buildings, trees and areas (sky_life_port.cpp)

/** what the sky life keeps of a tile, built on the worker (skyOf) and moved to the main thread when the tile is adopted */
struct SkyTile {
  std::vector<SkyWater> waters;
  std::vector<SkyRoof> roofs;
  std::shared_ptr<SkyBirdData> bird;
  std::shared_ptr<geo::fowl::Tile> fowl;   // its ponds and their banks (geo/waterfowl.hpp)
  struct Low { double x, y, z; bool perch; };   // benches' backs to sit on and taken cafe chairs to look for crumbs under (ride_port.cpp fills it when the tile comes in)
  std::vector<Low> low;
  void bench(const std::string& model, double x, double z, double heading);
};
/** copies the tile's sky data; `wantBirds` false leaves the (bigger) bird data out */
SkyTile skyOf(const geo::TileData& t, bool wantBirds);

/** the camera in the TS frame (x east, z north; the root node's z flip undone) */
struct SkyCam { bool have = false; double x = 0, y = 2, z = 0, fx = 0, fy = 0, fz = 1; };

class SkyLife {
 public:
  SkyLife(godot::Node3D* parent, geo::CityData* cd);
  ~SkyLife();
  bool aircraftOn() const;
  bool birdsOn() const;
  void soundBirds(double x, double z, double r, std::vector<snd::BirdsNear>& out) const;   // sound: the flocks here, and how many of each are in the air
  bool crittersOn() const;
  void tileIn(long key, int tx, int tz, SkyTile t);
  void tileOut(long key);
  /** one frame: (x, z) is the rider, `cam` the camera; steps the traffic and the birds and writes the instance buffers */
  void update(double dt, double x, double z, const SkyCam& cam);
  // stats (the RIDE-SKYLIFE line)
  int craftShown() const;        // aircraft instances on view last frame (parts included)
  int craftMax() const;
  int birdsShown() const;
  int birdsMax() const;
  int flocksLive() const;
  int crittersShown() const;     // critters.ts: small mammals drawn last frame
  int crittersMax() const;
  int critterGroupsLive() const;
  double updateMsMax() const;    // the worst frame spent in update()
  double adoptMsMax() const;
 private:
  struct Impl;
  std::unique_ptr<Impl> I;
};
}  // namespace cityport
