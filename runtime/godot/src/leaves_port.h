#pragma once
// leaves_port.h — draws geo/leaf_fall.hpp's fallen leaves round the rider (shaders/leaf-ground.gdshaderinc): one MultiMesh, filled again when the eye has moved, drawn twice (the leaves, their shade on the ground),
// and a few in the air: thrown up by the wheels, driven on by gusts, coming down from the crowns. A leaf that lands stays where it fell.
#include <cmath>
#include <functional>
#include <map>
#include <utility>
#include <vector>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include "../../geo/leaf_fall.hpp"
#include "look_port.h"
#include "litter_port.h"
#include "quality.h"
#include "tune.hpp"
namespace gp {
TUNE(double, LEAVES_FAR, 30); TUNE(double, LEAVES_MOVE, 2.0); TUNE(int, LEAVES_MOST, 9000); TUNE(int, LEAVES_PHONE, 1500);
TUNE(double, LEAF_SCALE, 1.12);     // a little over life: they read at 10 m
TUNE(double, KICK_NEAR, 0.38); TUNE(double, KICK_UP, 1.5); TUNE(double, KICK_SHARE, 0.55);   // of the leaves under the wheels: fly up
TUNE(double, LEAF_SINK, 0.85);      // how fast one comes down through still air, m/s
TUNE(double, GUST_LEAVES, 9);       // set moving a second, in a full gust
TUNE(double, CROWN_LEAVES, 0.7);    // falling from the crowns round the rider, a second
class Leaves {
  static constexpr int AIR = 72;
  struct Shown { float x, z; geo::leaffall::Leaf* l; }; struct Fly { geo::leaffall::Leaf l; geo::leaffall::Leaf* home = nullptr; int slot = -1; double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0, a = 0, b = 0, wa = 0, wb = 0, age = 0; bool on = false; };
  using Key = std::pair<int, int>; std::map<Key, geo::leaffall::Tile> tiles; std::map<Key, std::vector<LeafFall>> trees; std::vector<Shown> shown; Fly fly[AIR]; bool dirty = false; double ax = 1e18, az = 1e18, t = 0, due = 0, dueC = 0; uint32_t rs = 77;
  godot::Ref<godot::MultiMesh> mm, airM; godot::Ref<godot::ShaderMaterial> mat, dark;
  double r() { rs = rs * 1664525u + 1013904223u; return (rs >> 8) / 16777216.0; }
  static void write(float* q, const geo::leaffall::Leaf& l, double x, double y, double z, const godot::Basis& b);
  static double sizeOf(const geo::leaffall::Leaf& l); static godot::Basis lying(const geo::leaffall::Leaf& l);
  void build(godot::Node3D* root); void gather(double x, double z); void launch(size_t i, double up, double vx, double vz); void land(Fly& f, const std::function<double(double, double)>& ground);
 public:
  long drawn = 0;
  void put(int tx, int tz, geo::leaffall::Tile v, const std::vector<LeafFall>& fall) { if (v.leaves.empty() && fall.empty()) return; tiles[{tx, tz}] = std::move(v); trees[{tx, tz}] = fall; settle(); dirty = true; }
  void drop(int tx, int tz) { trees.erase({tx, tz}); if (tiles.count({tx, tz})) { settle(); shown.clear(); tiles.erase({tx, tz}); dirty = true; } }
  void settle() { for (Fly& f : fly) { f.home = nullptr; f.slot = -1; } }
  /** x, z the eye; bx, bz, hx, hz, speed the bike's place, heading and speed (TS frame); ground: heightAt */
  void step(godot::Node3D* root, double dt, double x, double z, bool bike, double bx, double bz, double hx, double hz, double speed, const std::function<double(double, double)>& ground);
};
}  // namespace gp
