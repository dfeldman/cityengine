// cast_riders.h: the dressed people of cast_port.h on bicycles, scooters and motorcycles, in wheelchairs, on skateboards, behind prams, and those who take over a baked motion (entertainers, sunbathers, passengers).
// geo/cast_riding.hpp and geo/cast_follow.hpp pose them; the machines without anybody on them come from crowd_bake.h and are drawn here, one MultiMesh a part. Until the cast is loaded everybody is drawn by CrowdFleet as before.
#pragma once
#include <functional>
#include <memory>
#include "cast_follow.hpp"
#include "cast_port.h"
#include "crowd_bake.h"
#include "two_wheelers.hpp"
namespace cityport {
class CastRiders {
 public:
  using Ground = CastFleet::Ground;
  CastRiders(godot::Node3D* parent, double helmets /* share of cyclists with one */, int riderPick);
  ~CastRiders();
  bool ready() const;                                  // the cast and the machines are there
  void begin(double dt);
  /** a cyclist, a wheelchair user, somebody with a pram or on a skateboard; false: not one of ours. x, z, yaw: where he really is */
  bool walker(const geo::sim::Walker& w, double groundY, bool onOwn, const Ground& ground, double out[3]);
  void note(int kind, double x, double z, double heading);      // (the same test)
  static bool takes(const geo::sim::Walker& w) { return w.kind == geo::sim::WalkerKind::Cycle || w.chair || w.pram || w.skate; }
  /** who drives a scooter or motorcycle (geo::twowheel::Kind); the machine itself is drawn by the caller. roll comes back leaned to the left when he has a foot down */
  double leanOf(int kind, long id, double speed, double roll, double dt);
  void drive(int kind, long id, double x, double y, double z, double heading, double pitch, double roll);
  static geo::twowheel::Fit fit(int kind);             // the machines are built round these
  /** the player. T: his frame's transform (12: three rows of turn and place) */
  struct Player { double crank = 0, speed = 0, steer = 0, slope = 0; bool first = false, standing = false, hidden = false, aimed = false; float T[12], look[9]; };      // look, if aimed: the camera's axes (right, up, ahead: columns), for the arms in first person
  bool sleeves(float skin[3], float cloth[3]) const;      // the player's own colours, linear: what first person dresses its arms in
  void player(const Player& p); double playerBike() const; bool eye(double out[3]) const;
  void end();
  static CastRiders* now();
  /** baked motions: what is a place in the picture, not a walker. kind: a name of one's own for it, given once with its bake */
  int track(const char* name, const CrowdBody& b);
  /** M: the figure's frame (16, Babylon's order, the bake's lift already in it); who picks the person, look his colours; same who, same person */
  struct Act { int track = -1, holds = 0; double phase = 0; uint32_t who = 0; const char* suits = "any"; const double* tint = nullptr; bool metal = false; float curl = 0; int person = -1; const geo::cast::Dress* dress = nullptr; };      // person, dress: settled by the caller
  bool act(const Act& a, const double M[16], double lift, double dist = -1);
  /** one already posed (geo/beach_life.hpp), standing at x, y, z */
  /** what a walker carries (geo/cast_carry.hpp), on the body as it is posed and placed this frame; away: m from the eye */
  void carry(int person, int what, uint32_t id, const geo::cast::Pose& p, const geo::cast::Placed& j, double x, double y, double z, float yaw, float size, double away);
  void mark(int kind, double x, double z, double yaw);      // where somebody of a kind is, for nearest() (22: a child in the street)
  void posed(int kind, int person, const geo::cast::Figure& f, const geo::cast::Dress& d, double x, double y, double z, double yaw, uint32_t id, float size = 1, float head = 1);
  struct Stats { int cyclists = 0, drivers = 0, rolling = 0, acts = 0, helmets = 0; double ms = 0, msMost = 0; };
  Stats stats() const;
  /** (test: live.py car=11 a cyclist, 12 a driver, 13 a wheelchair, 14 a skater, 15 a pram, 16 an entertainer or onlooker, 17 on the beach, 18 on a cable car's bench, 19 a dog walker, 20 a tram, 21 a cable car, 22 and 23 the same standing at a stop: trams_port.h) the one of a kind nearest a point, last frame */
  bool nearest(int kind, double& x, double& z, double& heading) const;
 private:
  struct Impl; std::unique_ptr<Impl> I;
};
}  // namespace cityport
