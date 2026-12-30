// RidePort — the playable hands-off ride over runtime/geo: the ported ride graph + Navigator + Ride + RiderFrame (runtime/geo/ride/frame.hpp, the game.ts rider loop
// and chase camera), a GPS driver that always has somewhere to go (the exercise-bike case: no input, ever), and city tiles streamed around the rider.
// Counterpart in the TS: game.ts (frame loop) + render/city.ts (VIEW ring: built within VIEW tiles, dropped beyond VIEW + 1).
//
// Threads: the rider (main thread) and the tile builder (one worker) each own a CityData, so Terrain's / StreetGrade's mutable height caches are never
// shared. The worker turns a tile into packed arrays (no RenderingServer calls); the main thread makes the ArrayMeshes, a few ms per frame at most.
#pragma once
namespace geo { struct Profile; }
#include <functional>
#include <atomic>
#include <cmath>
#include <memory>
#include <string>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include <vector>
namespace snd { struct World; }
namespace geo { struct Profile; namespace trace { class TraceGrid; } namespace game { class TransitLoop; struct DeliveryEvent; } namespace sim { struct Energy; } }
namespace godot {
class RidePort : public Node3D {
  GDCLASS(RidePort, Node3D)
 public:
  std::string townCensus(double r);   // "who TOWN 60": what moves, stands and is painted within r m of the rider (geo/town.hpp)
  struct Impl;
  RidePort();
  ~RidePort();
  void set_repo_root(const String& v) { repo_root = v; }
  String get_repo_root() const { return repo_root; }
  void set_city(const String& v) { city = v; }
  String get_city() const { return city; }
  void set_view_ring(int v) { view_ring = v; }
  int get_view_ring() const { return view_ring; }
  void set_power(double v) { power = v; }
  double get_power() const { return power; }
  void set_fixed_dt(double v) { fixed_dt = v; }
  double get_fixed_dt() const { return fixed_dt; }
  void set_paused(bool v) { paused = v; if (v) { barsHeld = 0; brake(0); hop(false); } }   // (free rider: no key stays held behind a menu)
  bool get_paused() const { return paused; }
  void set_seed(int v) { seed = v; }
  int get_seed() const { return seed; }
  void set_lod(bool v) { lod = v; }
  bool get_lod() const { return lod; }
  void set_lod_threshold(double v) { lod_threshold = v; }
  double get_lod_threshold() const { return lod_threshold; }
  void set_lod_min_tris(int v) { lod_min_tris = v; }
  int get_lod_min_tris() const { return lod_min_tris; }
  void set_traffic_level(int v) { traffic_level = v; }
  int get_traffic_level() const { return traffic_level; }
  void set_crowd_level(int v) { crowd_level = v; }
  int get_crowd_level() const { return crowd_level; }
  void set_simple_ground(bool v) { simple_ground = v; }
  bool get_simple_ground() const { return simple_ground; }
  /** loads the city + ride graph and starts the tile worker; `ready` is emitted on the main thread when the rider is on the road */
  void start();
  bool is_ready() const { return ready; }
  double loading() const;                                 // 0..1 of what the loading screen waits for (the ride made, then the tiles round the rider drawn); 1: nothing to wait for
  bool loadingScreen = false;                             // the shell's screen is up: tiles are taken in as fast as they come, the frame rate does not matter
  bool has_failed() const { return failed; }   // the start failed (unknown city, unreadable data): main.gd quits with code 1
  bool failed = false;
  double get_sim_time() const;
  /** the height grid the light is traced through and a free rider rides on (geo/trace_grid.hpp: GPU layout, dirty rectangles, ground / solid / normal); brought up to date each
   *  _process round the rider. In the meshes' frame (this node's z is flipped: grid z = -world z). Null until the ride is made, or with GP_TRACEGRID=0. Main thread. */
  geo::trace::TraceGrid* trace_grid() const;
  /** nothing left to build or adopt inside the view ring */
  bool streaming_idle() const;
  Dictionary get_stats() const;
  // ---- the player's hand and the development tools: called from C++ alone (runtime/engine/app). x, z are the TS frame's metres.
  struct Place { bool ok = false; double x = 0, y = 0, z = 0, heading = 0, lat = 0, lon = 0; std::string street; };
  Place place() const;                                    // the rider
  bool to_xz(double lat, double lon, double& x, double& z) const;
  bool to_ll(double x, double z, double& lat, double& lon) const;
  /** the transit (geo/game/transit_loop.hpp: aboard, prompt, action, escape); null before the ride is ready */
  geo::game::TransitLoop* transit() const;
  /** looking from a viewpoint (app/viewpoints.cpp): the rider is held, the world runs, the city streams round (x, z). air: the thin air of a top */
  void observe(bool on, double x = 0, double z = 0, bool air = false); bool observing() const { return obsOn; }
  void observeAhead(double x, double z) { leadX = x; leadZ = z; }   // flying: the streets are asked for round here, further on in the flight's direction (observe() puts it back)
  void banner(const std::string& title, const std::string& sub, double ms = 0);   // hud.banner; ms 0 = the usual time
  double ground(double x, double z) const; std::string region() const; const geo::Profile& profile() const;
  std::function<void(const std::string&)> onNote;         // hud.note: the shell shows it
  bool go_to_xz(double x, double z, double face = NAN);   // game.ts __jump: the street nearest that point; the delivery under way is forfeit. face: a heading, the nearer of the street's two ways. False: no street
  void clear_route();
  bool ride_to_xz(double x, double z);   // game.ts minimap.onPick: the destination, and the way there ridden hands off; false: no route
  void tour_route(bool on, double x = 0, double z = 0);   // a tour's stop as the GPS's destination, tunnels avoided, its arrival left to the guide (app/tours.cpp); false: no tour, no route
  double route_left() const; bool route_end(double& x, double& z) const;   // the GPS's route: metres (-1: none), and its end on the street
  void steer(int dir);                                    // game.ts:3614: -1 left, 1 right (a turn when the junction is near, else a step across the lane), 0 straight on, 2 turn round
  std::vector<std::pair<double, double>> route_line() const; bool destination(double& x, double& z) const;
  struct PathLine { std::vector<Vector3> at; bool foot = false, noBike = false, route = false; int turn = 0; bool chosen = false; };   // (turn and chosen: turn_lines only)
  std::vector<PathLine> path_lines(double radius) const;  // the ride graph round the rider
  std::vector<PathLine> turn_lines(double within, double length, std::string& key) const;   // pathmap.ts update(): the ways out of the next junction, once it is `within` metres; the one to be taken is `chosen`. key changes when they do
  void hold(int dir);                                     // game.ts:3604 fast input: the arrow that is down, -1 0 1
  // modes.ts, before the ride is ready: couch (the keyboard: x2 over the ground, offers wait for an answer) or trainer (x1.25, offers and turns are taken); "" the tests' own (x1, offers taken)
  void set_play(const std::string& mode, bool deliveries); void set_deliveries(bool on); bool deliveries_on() const { return jobs; }
  bool accept(); bool decline(); bool eat();              // Y; X: an offer refused, or the job under way given up; E
  /** what the display draws each frame (engine/app/hud.cpp); the texts are UTF-8 */
  struct HudExit { double edge = 0, angle = 0; std::string name; };   // angle: from straight ahead, right positive, radians
  struct Hud {
    bool ok = false, held = false, aboard = false; double speed = 0, dist = 0, sim = 0, x = 0, z = 0, heading = 0; std::string region;
    bool picking = false, committed = false, deadEnd = false, junction = false; int offered = 0, want = 0; double ahead = 0, picked = 0; std::vector<HudExit> exits;   // slow input: offered bits 1 left 2 straight 4 right; want -1 0 1
    int phase = 0, level = 1; bool hasItem = false, fragile = false, hasSource = false, autoTake = false, late = false, hasTarget = false; std::string emoji, item, blurb, from, fromBlurb, to; double metres = 0, jobS = 0, offerLasts = 0, targetX = 0, targetZ = 0;   // phase as get_stats' job_phase
    bool energyOn = false, bonked = false; double energy = 1; double bumpSeq = 0, bumpMs = 0; std::string bumpTitle, bumpSub;
  };
  Hud hud() const;
  struct HudTurn { bool ok = false, round = false; double ahead = 0, angle = 0, node = 0; std::string street; };
  HudTurn next_turn(double within) const;   // geo/ride/next_turn.hpp: the next turn of his way, looked for so many metres ahead
  std::string sound_city() const; bool sound_world(snd::World& w, bool full);   // app/sound.cpp: what can be heard round the rider (geo/sound_scene.hpp); full: the cars, birds and places too. False: paused
  struct Sight { std::string name; double x, z; };
  /** a picture's camera (tools/look.py): looking at the point (x, z), `aim` over its ground, from `dist` away on the compass side `bearing` (degrees from north: 90 = seen from the east), `up` over the ground there */
  struct Look { bool on = false; double car = 0, x = 0, z = 0, aim = 5, dist = 30, bearing = 180, up = 6, fov = 50, turn = 0, y = std::nan(""); };   // (y: a thing in the air or on the water, the heights are over it then)
  Look lookCam;
  std::string dataRoot() const;
  std::vector<Sight> landmarkPlaces() const;               // the landmarks placed so far
  void take_exit(double edge);                            // hud.ts onExit: one of hud().exits
  std::function<void(const geo::game::DeliveryEvent&)> onJob;   // the shell's cards and money
  void set_delivered(int n);                              // this city's count, kept by the shell: the level comes from it
  void set_mode(const std::string& mode);                 // modes.ts, also in the middle of a ride: couch or trainer
  void set_units(int asked);                              // the console of the bike: -1 as the city has it, 0 km/h, 1 mph; at once
  void set_steering(int how);                             // 0 the mode's own, 1 held, 2 picked at junctions
  void set_energy(bool on); void refill();                // couch mode's bar (geo/sim/energy.hpp): off unless the shell asks
  double speedup() const;
  struct Timing { double step = 0, draw = 0, events = 0, adopt = 0; }; Timing timing() const { return times; }   // of the last frame, ms
  bool freeCamera = false;                                // the shell holds the camera
  // free rider: a bike with a body of its own (geo/ride/free_rider.hpp) or, off, the ride on rails; set_view: 0 the rider's eyes, 1 close behind, 2 far behind
  void set_free(bool on); bool get_free() const { return freeOn; } void set_view(int v); int get_view() const { return viewWanted; }
  void bars(double x); void brake(double x); void hop(bool down); void back(bool down); bool standing() const; bool picking() const; std::string freeState() const;   // held values: -1..1, 0..1, down or up
  bool firstPerson = false;                               // game.ts:3170 H: the camera at the rider's eyes, once the body is there to look out of
  void _process(double dt) override;
  void _job();

 protected:
  static void _bind_methods();

 private:
  bool freeOn = true, fastWanted = false; int viewWanted = 2; double barsHeld = 0, barsS = 0;   // free rider
  void fastFrom() { fastWanted = steering ? steering == 1 : play == "couch"; }
  Timing times; bool obsOn = false, obsAir = false; double obsX = 0, obsZ = 0, leadX = 0, leadZ = 0;
  String repo_root = "/Users/dfeldman/cityengine", city;
  int view_ring = 3;        // render/city.ts:163 VIEW
  double power = 180;       // controls.ts LocalControls `watts` (the default with no input)
  double fixed_dt = 0;      // > 0: one sim step of this length per frame (tests); 0: real time in steps of SIM_DT
  bool paused = false;
  int seed = 1;
  std::string play; bool jobs = true; int steering = 0, delivered0 = 0, unitsAsked = -1; std::shared_ptr<geo::sim::Energy> energy;
  bool lod = true;           // generate mesh LODs on the worker (gp::lodCfg) and set Viewport.mesh_lod_threshold
  double lod_threshold = 4;  // pixels of simplification error tolerated (Godot's default is 1)
  int lod_min_tris = 4000;
  int traffic_level = 3;    // 0 none, 1 some, 2 busy, 3 dense (game.ts:1321: dense with cars on)
  int crowd_level = 1;      // 0 none, 1 some (game.ts:1644: the ride's level, 'some' by default), 2 busy, 3 crowded
  bool ready = false;
  bool simple_ground = false;  // fallback: the plain per-tile grid instead of the ported ground sections
  std::atomic<bool> loaded{false};
  int64_t task = -1;
  std::unique_ptr<Impl> I;
};
}  // namespace godot
