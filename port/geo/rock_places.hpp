#pragma once
// rock_places.hpp — PORT-ONLY (owner's G9): where San Francisco has bare rock or a stone bank that no map layer gives: the red chert of the hill tops, the rubble along the sea's edge.
// Stones made in code (tools/stones.py): thin red beds on the hills, broken granite blocks in a band along the shore, half sunk; drawn with the parks' props (godot/src/veg_port.h). Not in Paris, not on LOW.
#include <algorithm>
#include <functional>
#include "props.hpp"
namespace geo {
namespace rockplaces {
TUNE(int, PLACES, 1); TUNE(int, BANKS, 1);
TUNE(double, CROP_STEP, 3.4); TUNE(double, CROP_SHARE, 0.3); TUNE(double, CROP_STEEP, 0.24);   // hill tops: one try a so many metres, how many take a stone, from which slope on
TUNE(double, CROP_SINK, 0.45);
TUNE(double, FOOT_STEEP, 0.17); TUNE(double, RIP_LINE, 0.1); TUNE(double, RIP_UP, 4.0); TUNE(double, RIP_DOWN, 2.5); TUNE(double, RIP_STEP, 0.95); TUNE(double, RIP_SINK, 0.45); TUNE(double, RIP_PILE, 0.35);   // the sea's stone bank: the edge's height over the sea, metres up and down the shore from it, one stone a so many metres, the part of a stone in the ground, how many carry a second one
/** granite by the height of its top over the sea: black weed, wet, dry in two greys */
inline const char* tint(double y, double u) { return y < 0.55 ? "~0.36,0.92,1,0.62" : y < 0.95 ? "~0.58,0.96,1,0.88" : u < 0.5 ? "" : "~0.84,1.02,1,0.95"; }
struct Hill { double lat, lon, r; }; struct Bank { double lat0, lon0, lat1, lon1, half; bool foot = false; double high = 2.6; };   // foot: the stones lie at the bluff's foot behind a beach, not at the water; high: up to this height over the sea

inline const std::vector<Hill>& hills() { static const std::vector<Hill> H{{37.76515, -122.43865, 75}, {37.7683, -122.4415, 60}, {37.7405, -122.4420, 130}, {37.7544, -122.4477, 90}, {37.7517, -122.4476, 70}, {37.8256, -122.4996, 110}, {37.8290, -122.4860, 90}}; return H; }   // Corona Heights, Buena Vista, Glen Canyon, Twin Peaks
inline const std::vector<Bank>& banks() { static const std::vector<Bank> B{{37.8089, -122.4715, 37.8107, -122.4766, 30}, {37.7352, -122.5075, 37.7285, -122.5062, 110, true, 9.0}, {37.8078, -122.4700, 37.8089, -122.4715, 14}, {37.8061, -122.4515, 37.8073, -122.4462, 45}, {37.8075, -122.4434, 37.8086, -122.4398, 22}}; return B; }   // Marine Drive to Fort Point, Ocean Beach south of Sloat, the wharf, Crissy Field's east end, the Marina breakwater
inline double X(double lon) { return (lon + 122.412) * 111320 * std::cos(37.793 * M_PI / 180); }
inline double Z(double lat) { return (lat - 37.793) * 111320; }   // z runs NORTH here (24 Dec: it was mirrored, every place lay out at sea or in the wrong hills)
/** One tile's stones. `blocked(x, z, r)`: a path, a plant, water of a pond or a house there */
inline void tile(props::Out& o, double x0, double z0, double x1, double z1, double sea, const std::function<double(double, double)>& h, const std::function<bool(double, double, double)>& blocked) {
  using boulders::hash; std::vector<const props::Model*> beds, blocks; for (const auto& m : props::lib().all) if (m.kind == props::BED) beds.push_back(&m); else if (m.kind == props::RIPRAP) blocks.push_back(&m);   // tools/stones.py
  const auto low = [&](double x, double z, double r) { double y = h(x, z); for (int k = 0; k < 6; k++) y = std::min(y, h(x + r * std::cos(k * 1.0472), z + r * std::sin(k * 1.0472))); return y; };
  const auto put = [&](const props::Model& m, const char* tint, double x, double y, double z, double k, double yaw) { boulders::Placed b; b.x = x; b.y = y; b.z = z; b.sx = b.sy = k; b.yaw = yaw; o.push_back({m.file + tint, b}); };
  if (!beds.empty()) for (const Hill& q : hills()) { const double cx = X(q.lon), cz = Z(q.lat); if (cx + q.r < x0 || cx - q.r > x1 || cz + q.r < z0 || cz - q.r > z1) continue;
    const double strike = 6.2832 * hash(q.lat * 100, q.lon * 100, 3);   // one hill, one fold: all its beds dip the same way, nearly
    for (double x = x0; x < x1; x += CROP_STEP) for (double z = z0; z < z1; z += CROP_STEP) { const double px = x + CROP_STEP * hash(x, z, 61), pz = z + CROP_STEP * hash(x, z, 62), d = std::hypot(px - cx, pz - cz); if (d > q.r) continue;
      const double slope = std::hypot(h(px + 2, pz) - h(px - 2, pz), h(px, pz + 2) - h(px, pz - 2)) / 4, crowd = cliffs::patch(px + 700, pz + 700, 11);   // in groups, more on steep ground and round the top
      if (hash(px, pz, 63) > CROP_SHARE || crowd + std::min(0.3, slope * 0.6) + (d < 18 ? 0.12 : 0) < 0.72 || (slope < CROP_STEEP && d > 25)) continue;
      const props::Model& m = *beds[(size_t)(hash(px, pz, 65) * beds.size()) % beds.size()]; const double k = (0.5 + 1.7 * std::pow(hash(px, pz, 64), 1.8)) / m.radius; if (blocked(px, pz, m.radius * k)) continue;
      put(m, hash(px, pz, 67) < 0.5 ? "" : "~0.82,1,0.95,0.92", px, low(px, pz, m.radius * k * 0.6) - CROP_SINK * m.top * k, pz, k, strike + 0.5 * (hash(px, pz, 66) - 0.5)); } }
  if (!BANKS || blocks.empty()) return;
  struct Laid { double x, z, r, top; }; std::vector<Laid> base; int hung = 0, upper = 0;
  for (const Bank& q : banks()) { const double ax = X(q.lon0), az = Z(q.lat0), dx = X(q.lon1) - ax, dz = Z(q.lat1) - az, LL = dx * dx + dz * dz;
    if (std::min(ax, ax + dx) - q.half > x1 || std::max(ax, ax + dx) + q.half < x0 || std::min(az, az + dz) - q.half > z1 || std::max(az, az + dz) + q.half < z0) continue;
    if (q.foot && std::getenv("GP_PROPSLOG")) for (double u = -q.half; u <= q.half; u += 8) { const double L = std::sqrt(LL), px = ax + dx / 2 - dz / L * u, pz = az + dz / 2 + dx / L * u; if (px >= x0 && px < x1 && pz >= z0 && pz < z1) std::fprintf(stderr, "BLUFF %.0f m: %.1f %.1f over the sea %.1f\n", u, px, pz, h(px, pz) - sea); }
    for (double x = x0; x < x1; x += RIP_STEP) for (double z = z0; z < z1; z += RIP_STEP) { const double px = x + RIP_STEP * hash(x, z, 71), pz = z + RIP_STEP * hash(x, z, 72), t = ((px - ax) * dx + (pz - az) * dz) / LL; if (t < 0 || t > 1 || std::hypot(px - ax - t * dx, pz - az - t * dz) > q.half) continue;
      const double y = h(px, pz) - sea; if (y < -1.5 || y > q.high) continue; const double gx = (h(px + 1.5, pz) - h(px - 1.5, pz)) / 3, gz = (h(px, pz + 1.5) - h(px, pz - 1.5)) / 3, g = std::hypot(gx, gz); if (g < 0.02) continue;
      if (q.foot) { const double u = -gx / g, w = -gz / g, on = (h(px + 1.5 * u, pz + 1.5 * w) - h(px + 5 * u, pz + 5 * w)) / 3.5; if (y < 0.4 || g < FOOT_STEEP || on > FOOT_STEEP * 0.75) continue; }
      const double out = (y - RIP_LINE) / g; if (!q.foot && (out > RIP_UP + 1.2 * (hash(px, pz, 75) - 0.5) || out < -RIP_DOWN)) continue;   // metres from the water's edge, up the bank: a band along the shore, however flat the beach
      const props::Model& m = *blocks[(size_t)(hash(px, pz, 74) * blocks.size()) % blocks.size()]; const double wide = 0.6 + 1.2 * std::pow(hash(px, pz, 73), 1.5), r = m.radius * wide; if (blocked(px, pz, r)) continue;
      const double foot = low(px, pz, r * 0.9); if (h(px, pz) - foot > m.top * wide * 0.7) continue;   // a wall's edge: it would hang there
      const double by = foot - RIP_SINK * m.top * wide, top = by + m.top * wide; put(m, tint(top - sea, hash(px, pz, 76)), px, by, pz, wide, 6.2832 * hash(px, pz, 77)); base.push_back({px, pz, r, top}); } }
  const size_t n = base.size(); for (size_t i = 0; i < n; i++) { const Laid& a = base[i]; if (hash(a.x, a.z, 81) > RIP_PILE) continue; int near = 0; double y = 1e9, sx = 0, sz = 0;   // the second course: over three stones that touch, bedded between their tops
    for (size_t j = 0; j < n; j++) { const double d = std::hypot(base[j].x - a.x, base[j].z - a.z); if (d < 0.95) { near++; y = std::min(y, base[j].top); sx += base[j].x; sz += base[j].z; } }
    if (near < 3) { hung++; continue; } const props::Model& m = *blocks[(size_t)(hash(a.x, a.z, 82) * blocks.size()) % blocks.size()]; const double k = 0.6 + 0.5 * hash(a.x, a.z, 83), by = y - 0.45 * m.top * k; upper++; put(m, tint(by + m.top * k - sea, hash(a.x, a.z, 84)), sx / near, by, sz / near, k, 6.2832 * hash(a.x, a.z, 85)); }
  if (n && std::getenv("GP_PROPSLOG")) std::fprintf(stderr, "RIPRAP %.0f %.0f: %zu bedded, %d on top, %d not laid for want of three below\n", x0, z0, n, upper, hung);
}
}  // namespace rockplaces
}  // namespace geo
