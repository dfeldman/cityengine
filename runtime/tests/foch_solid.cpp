// foch_solid.cpp — Foch's stone at the Trocadéro is a wall to the free rider: the ring is there and no street's own width opens it.  (repo root)
#include "kiosk_racks.hpp"
#include "tile_full.hpp"
#include "compare.hpp"
#include "ride/free_world.hpp"
#include <fstream>
using namespace geo; using namespace geo::ride;
int main() {
  const std::string dir = "public/cities/paris-centre/v3/";
  const Json index = Json::parse(readFile(dir + "index.json"));
  const MapIndexLite idx{index["zFloor"].n, index["tile"].n, index["dict"]};
  const TileData td = adaptTile(Json::parse(readFile(dir + "-17_1.json")), idx);
  const auto f = makeFreeTile(td);
  int rings = 0; const double cx = -3273.2, cz = 263.4;
  for (const auto& r : f->rings) if (cx > r.x0 && cx < r.x1 && cz > r.z0 && cz < r.z1 && r.high == 4) rings++;
  double near = 1e9;
  for (const auto& e : f->edges) { const double dx = e.bx - e.ax, dz = e.bz - e.az, t = std::max(0.0, std::min(1.0, ((cx - e.ax) * dx + (cz - e.az) * dz) / std::max(1e-6, dx * dx + dz * dz))); near = std::min(near, std::hypot(cx - e.ax - t * dx, cz - e.az - t * dz) - e.half); }
  printf("foch rings %d, nearest way edge %.1f m from the middle (stone reaches 2.3-3.7)\n", rings, near);
}
