// placed_models.h — the landmarks stood in the city so far (landmarks.ts `placed`): name, where, and how high they reach. Written by the tile workers as each is built
// (ground_port.h buildLandmark), read by the viewpoints (app/viewpoints.cpp): a tower's roof, the Camera Obscura, Three Gems.
#pragma once
#include <cmath>
#include <mutex>
#include <string>
#include <vector>
namespace gp {
struct Placed { std::string name; double x = 0, y = 0, z = 0, height = 0; };   // y: the ground it stands on; height: over that
class PlacedModels {
  std::mutex mu; std::vector<Placed> v;
 public:
  void add(const Placed& p) { std::lock_guard<std::mutex> l(mu); for (auto& q : v) if (q.name == p.name && std::hypot(q.x - p.x, q.z - p.z) < 1) { q = p; return; } v.push_back(p); }
  std::vector<Placed> within(double x, double z, double r) { std::lock_guard<std::mutex> l(mu); std::vector<Placed> o; for (auto& q : v) if (std::hypot(q.x - x, q.z - z) < r) o.push_back(q); return o; }
  void clear() { std::lock_guard<std::mutex> l(mu); v.clear(); }
};
inline PlacedModels& placedModels() { static PlacedModels* p = new PlacedModels(); return *p; }   // (never destroyed: a worker may still be placing as the game ends)
}  // namespace gp
