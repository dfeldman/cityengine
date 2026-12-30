// CrowdFleet — real avatarkit bodies for the pedestrians (replaces the person boxes of ride_port.cpp drawSims) and, when it works out, the rider's body.
// Counterpart in the TS: render/crowd-baked.ts (BakedCrowd) — baked vertex animation: a handful of low-quality kit bodies, one stride each baked into a bone-matrix
// texture, one merged mesh + one MultiMesh per variant, per-instance colours / phase / pace, and the vertex shader that skins from the texture (CrowdTint +
// Babylon's bakedVertexAnimation include). The avatarkit half (specs, bake, merge) is crowd_bake.cpp (no Godot types: avatarkit's Vector3 clashes with godot::Vector3).
// The rider's bike (crowd_bake.cpp BikeModel) is the kit's own, one Node3D per moving part; crowd cyclists are baked with their bike merged in. Wheelchair users, pram pushers and skaters: quality.h crowdExtras. Skipped: the per-part NEAR / SHOES ranges (the
// merged path draws every part out to RANGE), the PEOPLE light layer (the scene's own light), peopleLights.
#pragma once
#include "profile/profile.hpp"
#include <memory>
#include <godot_cpp/classes/node3d.hpp>
#include "sim/crowd.hpp"
#include "terraces_port.h"
#include "two_wheelers.hpp"

namespace cityport {

// the crowd's skinning/tint shader source (crowd-baked.ts CrowdTint + the baked vertex animation include): shared with entertainers_port.cpp
const char* crowdShaderCode();

class DogsPort;  // dogs_port.h

// which rider (game.ts:1801 picks one at random each load): 0..RIDERS-1, the same bodies in every city's wardrobe, so the packs need only their textures. Call before the ride starts; 0 for tests
constexpr int RIDERS = 8;
void setRider(int k);
int riderPicked();

class CrowdFleet {
 public:
  struct Impl;
  // `riderNode`: the placeholder rider (its child 1 is the capsule body, hidden once the real body is ready); null = no rider body
  // `dinerBodies`: the café diners (cafe-diners.ts): that many seated bodies are baked after the street crowd (0 = none); seats come from the terraces (setDinerSeats)
  // `rideBodies`: the two-wheelers' riders (two-wheelers.ts VARIANTS): that many bodies per ride pose (stand, seat, moto) are baked first, after the rider's own (0 = none)
  CrowdFleet(godot::Node3D* parent, geo::ProfilePtr place, godot::Node3D* riderNode = nullptr, int dinerBodies = 0, int rideBodies = 0);
  ~CrowdFleet();
  // one frame: dt accumulates the baked-animation clock (crowd-baked.ts update `time += dt`); `rx, rz` = the rider (TS frame) the draw range is measured from.
  // Builds the next variant of the plan, one per call (the TS yields a frame between steps).
  void begin(double dt, double rx, double rz);
  // true: drawn here (the caller skips its box). false: out of range, or no body of that gait yet
  bool draw(const geo::sim::Walker& w, double groundY);
  void dog(const geo::sim::Walker& w, double groundY);   // people: the dog of a walker drawn elsewhere (cast_port.cpp)
  void castUp();   // people: cast_port.cpp and cast_riders.cpp draw everybody now: the bodies not baked yet are left out
  static void showBike(godot::Node3D* on, const geo::Profile& place, double size, double crank, double steer);      // the player's bicycle by itself (the studio)
  void riderElsewhere(double bikeSize, const double eye[3]);   // people: the player's body is drawn by cast_riders.cpp; his bike stays here, built to his size
  void end();
  // the rider's body (game.ts rider avatar): crank 0..2pi picks the baked pedalling frame; `speed` m/s
  void units(int asked);   // what the bike's console shows: -1 as the city has it, 0 km/h, 1 mph; at once
  void rider(double crank, double speed, bool coasting, double steer = 0);
  void order(const std::string& repo, const std::string& item, const std::string& emoji, bool carried);      // food_port.h: what he fetches ("" for nothing), and whether it lies in the basket; before rider()
  // first person (rider.ts setFirstPerson): the arms and the bike alone, posed for a camera at the eyes; `faceSeen` (applyFace): the camera is where it can see the face
  void riderView(bool firstPerson, bool faceSeen);
  void riderArms(bool on, const float T[12], const float look[9], const float skin[3], const float cloth[3], double steer);      // first person: his own hands and sleeves (geo/fpv_arms.hpp); T: the bicycle, look: the camera's axes (columns), colours linear
  void bikeLights(float lit);    // the lamps on his bike: 0 off, 1 on
  void riderStanding(bool on);   // rider.ts setStanding: on his feet, the bike put away (aboard a cable car)
  bool riderEye(double crank, double out[3]) const;   // the eyes in the rider's own frame; false until the body is built
  bool riderReady() const;
  // cafe-diners.ts setTile / dropTile: a tile's taken chairs (TS frame) while the tile stands; the diners within quality.h cafeDinerRange of the eye are drawn, re-picked as the eye moves
  void setDinerSeats(long tileKey, const std::vector<gp::DinerSeat>& seats);
  void dropDinerSeats(long tileKey);
  void dinersElsewhere();   // people: cast_port.cpp seats them now
  int dinersPlaced() const;
  int dinersDrawn() const;
  int dinerVariants() const;
  // two-wheelers.ts update: the rider of a machine of type `kind` (geo::twowheel::Kind), seated / standing at the machine's mount: `at` its origin (TS frame), `heading`, `pitch` its pose, `id` the vehicle's
  // (hash01(id, 9) picks one of the pose's bodies, the colours come from the id). True if drawn (a body of the pose is built and the machine is in range), else the caller keeps its stand-in.
  bool drawRide(int kind, long id, double x, double y, double z, double heading, double pitch, double roll = 0);
  // the measured fit of the first body of `kind`'s pose (two-wheelers.ts:153 `variants.find(pose).fit`); false until that body is built
  bool rideFit(int kind, geo::twowheel::Fit& out) const;
  int rideBodiesBuilt() const;
  int ridersDrawn() const;      // this frame
  int ridersDrawnMax() const;
  // stats
  int built() const;        // variants built so far
  int planned() const;
  int drawnNow() const;
  int drawnMax() const;
  double bakeMs() const;    // total main-thread ms spent building variants
  long tris() const;        // triangles of every built variant (one each)
  // the dogs on leads drawn beside the walkers (game.ts:4129 `dogs?.where(w.id)` for the rider's bump); null before the first begin()
  const DogsPort* dogs() const;
 private:
  std::unique_ptr<Impl> I;
};

}  // namespace cityport
