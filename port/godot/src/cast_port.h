// cast_port.h: the people on foot, drawn: the dressed bodies of assets/people (geo/cast.hpp), moved by geo/sim/strollers.hpp, posed here each frame into one float texture that shaders/people-traced.gdshaderinc skins by.
// CrowdFleet (crowd_port.h) still draws everyone who rides, sits, pushes or plays; it also stands in for the walkers until the cast is loaded.
#pragma once
#include "cast_sitting.hpp"
#include "cast_riding.hpp"
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "sim/strollers.hpp"
namespace godot { class Node3D; }
namespace cityport {
class CastFleet {
 public:
  using Ground = std::function<double(double, double)>;
  CastFleet(godot::Node3D* parent, const std::string& root, const geo::ride::RideGraph& map);      // loads on a thread of its own
  ~CastFleet();
  /** a frame: the rider is walked round or bumped into, the cars are waited for; cam: where the eye is (ranges and levels are measured from it) */
  void begin(double dt, double camX, double camZ, geo::sim::Crowd& crowd, const std::vector<geo::sim::StrollCar>& cars, const geo::sim::StrollRider& rider);
  /** this walker's body, or null: not one of ours (or not loaded), use CrowdFleet. x, z of what comes back: where the body really stands */
  const geo::sim::Stroller* draw(const geo::sim::Walker& w, double groundY, const Ground& ground);
  /** where people sit in a tile (TS frame): the taken cafe chairs and benches (cast_sitting.hpp); an empty list clears them */
  using Seat = geo::cast::Place;
  void setDinerSeats(long tileKey, const std::vector<Seat>& seats);
  void setPosts(long tileKey, const std::vector<geo::sim::StrollPost>& posts);      // bollards, posts and tables people walk round
  /** a shop dummy: a dressed, still figure without a face, hair or colour of its own, for behind a clothes shop's glass. seed picks body, clothes, colours and stance; y: the floor under its feet. Stands until dropped */
  int mannequin(double x, double y, double z, double heading, uint32_t seed);
  void dropMannequins(const std::vector<int>& ids);
  /** anybody else, posed by the caller (cast_riders.cpp), between begin() and end(). basis: the rows of the turn (and size) from the figure's own frame; hairCut > 0: a helmet, no hair above that height; < 0: the arms alone (first person) */
  void figure(int person, const geo::cast::Figure& f, const geo::cast::Dress& d, const double at[3], const float basis[9], float seed, float head = 1, float hairCut = 0);
  const geo::cast::Cast* cast() const;      // null until everything is loaded
  struct Head { geo::cast::Vec mid, half; };      // the bare head at rest: its middle and half its size
  const Head& head(int person) const;
  double away(double x, double z) const;      // from the eye
  const geo::sim::Stroller* walk(const geo::sim::Walker& w, double groundY, const Ground& ground);      // as draw(), for people who push something: posed, not drawn
  void livesIn(const geo::profile::People& folk);      // what they wear and carry; school bags on weekdays (GP_SCHOOLDAY=0/1 says otherwise)
  static CastFleet* now();      // the one that is up, or null
  void lineup(const Ground& ground);      // (test) GP_LINEUP's rows, before the riders' end
  void end(const Ground& ground);
  bool ready() const;
  std::function<void(const geo::sim::Shove&)> onShove;      // the rider touched someone (hit), or someone jumped out of the way
  struct Stats { int people = 0, drawn = 0, dummies = 0, diners = 0; long tris = 0; double ms = 0, msMean = 0, msMost = 0; long shoves = 0, dodges = 0; double textureMB = 0, meshMB = 0; };
  Stats stats() const;
 private:
  struct Impl; std::unique_ptr<Impl> I;
};
}  // namespace cityport
