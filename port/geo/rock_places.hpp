#pragma once
// rock_places.hpp — PORT-ONLY (owner's G9): where San Francisco has bare rock or a stone bank that no map layer gives: the red chert of the hill tops, the rubble along the sea's edge.
// Library boulders (public/props) in groups, half sunk; drawn with the parks' props (godot/src/veg_port.h). Not in Paris, not on LOW.
#include <algorithm>
#include <functional>
#include "props.hpp"
namespace geo {
namespace rockplaces {
TUNE(int, PLACES, 1); TUNE(int, BANKS, 0);   // BANKS off: the places are right, but every stone of the library is a smooth loaf there (build/live/rocks3.jpg): wants a broken quarry stone

TUNE(double, CROP_STEP, 3.4); TUNE(double, CROP_SHARE, 0.3); TUNE(double, CROP_STEEP, 0.24);   // hill tops: one try a so many metres, how many take a stone, from which slope on
TUNE(double, RIP_FLAT, 0.7); TUNE(double, RIP_STEP, 2.0); TUNE(double, RIP_LOW, -0.6);          // the sea's stone bank: one stone a so many metres, from and to this height over the sea
struct Hill { double lat, lon, r; }; struct Bank { double lat0, lon0, lat1, lon1, half, steep = 0.13, high = 2.6; };   // steep: from which slope on above the wash; high: up to this height over the sea

inline const std::vector<Hill>& hills() { static const std::vector<Hill> H{{37.76515, -122.43865, 75}, {37.7683, -122.4415, 60}, {37.7405, -122.4420, 130}, {37.7544, -122.4477, 90}, {37.7517, -122.4476, 70}, {37.8256, -122.4996, 110}, {37.8290, -122.4860, 90}}; return H; }   // Corona Heights, Buena Vista, Glen Canyon, Twin Peaks
inline const std::vector<Bank>& banks() { static const std::vector<Bank> B{{37.8089, -122.4715, 37.8107, -122.4766, 16}, {37.7352, -122.5075, 37.7285, -122.5062, 30, 0.04, 5.0}, {37.8078, -122.4700, 37.8089, -122.4715, 14}, {37.8064, -122.4640, 37.8078, -122.4700, 14}, {37.8075, -122.4434, 37.8086, -122.4398, 10}}; return B; }   // Marine Drive to Fort Point, Ocean Beach south of Sloat
inline double X(double lon) { return (lon + 122.412) * 111320 * std::cos(37.793 * M_PI / 180); }
inline double Z(double lat) { return (lat - 37.793) * 111320; }   // z runs NORTH here (24 Dec: it was mirrored, every place lay out at sea or in the wrong hills)
/** One tile's stones. `blocked(x, z, r)`: a path, a plant, water of a pond or a house there */
inline void tile(props::Out& o, double x0, double z0, double x1, double z1, double sea, const std::function<double(double, double)>& h, const std::function<bool(double, double, double)>& blocked) {
  const auto lay = [&](double x, double z, double wide, double sink, double seed, bool bank = false) {
    auto v = props::stones(x, z); { const char* only = bank ? "meuliere" : "chert"; v.erase(std::remove_if(v.begin(), v.end(), [&](const auto& q) { return q.first->file.find(only) == std::string::npos; }), v.end()); if (!bank) for (auto& q : v) q.second = q.second.empty() ? "~0.95,2.0,1.75,1.6" : "~0.95,1.6,1.35,1.25";   // the scan is nearly black out in the sun
      if (bank && !v.empty()) v.push_back({v[0].first, "~0.95,1,0.98,0.94"}); }   // hill tops: their chert alone; the bank: broken quarry stone in two greys (the smooth sandstone looked like potatoes)
    if (v.empty()) return; const auto& p = v[(size_t)(boulders::hash(x, z, seed) * v.size()) % v.size()]; const double k = std::min(2.8, wide / p.first->radius); if (blocked(x, z, p.first->radius * k)) return;
    boulders::Placed b; b.x = x; b.z = z; b.sx = b.sy = k; b.yaw = 6.2832 * boulders::hash(x, z, seed + 1); const double r = p.first->radius * k * 0.6; b.y = std::min({h(x, z), h(x + r, z), h(x - r, z), h(x, z + r), h(x, z - r)}) - sink * p.first->top * k; o.push_back({p.first->file + p.second, b}); };
  for (const Hill& q : hills()) { const double cx = X(q.lon), cz = Z(q.lat); if (cx + q.r < x0 || cx - q.r > x1 || cz + q.r < z0 || cz - q.r > z1) continue;
    for (double x = x0; x < x1; x += CROP_STEP) for (double z = z0; z < z1; z += CROP_STEP) { const double px = x + CROP_STEP * boulders::hash(x, z, 61), pz = z + CROP_STEP * boulders::hash(x, z, 62), d = std::hypot(px - cx, pz - cz); if (d > q.r) continue;
      const double slope = std::hypot(h(px + 2, pz) - h(px - 2, pz), h(px, pz + 2) - h(px, pz - 2)) / 4, crowd = cliffs::patch(px + 700, pz + 700, 11);   // in groups, more on steep ground and round the top
      if (boulders::hash(px, pz, 63) > CROP_SHARE || crowd + std::min(0.3, slope * 0.6) + (d < 18 ? 0.12 : 0) < 0.72 || (slope < CROP_STEEP && d > 25)) continue; lay(px, pz, 0.5 + 2.2 * std::pow(boulders::hash(px, pz, 64), 1.8), 0.4, 65); } }
  if (BANKS) for (const Bank& q : banks()) { const double ax = X(q.lon0), az = Z(q.lat0), dx = X(q.lon1) - ax, dz = Z(q.lat1) - az, LL = dx * dx + dz * dz;
    if (std::min(ax, ax + dx) - q.half > x1 || std::max(ax, ax + dx) + q.half < x0 || std::min(az, az + dz) - q.half > z1 || std::max(az, az + dz) + q.half < z0) continue;
    for (double x = x0; x < x1; x += RIP_STEP) for (double z = z0; z < z1; z += RIP_STEP) { const double px = x + RIP_STEP * boulders::hash(x, z, 71), pz = z + RIP_STEP * boulders::hash(x, z, 72), t = ((px - ax) * dx + (pz - az) * dz) / LL; if (t < 0 || t > 1 || std::hypot(px - ax - t * dx, pz - az - t * dz) > q.half) continue;
      const double y = h(px, pz) - sea; if (y < RIP_LOW || y > q.high) continue; if (y > RIP_FLAT && std::hypot(h(px + 2, pz) - h(px - 2, pz), h(px, pz + 2) - h(px, pz - 2)) / 4 < q.steep) continue;   // the level promenade stays free
      lay(px, pz, 0.6 + 0.6 * boulders::hash(px, pz, 73), 0.28, 74, true); } }
}
}  // namespace rockplaces
}  // namespace geo
