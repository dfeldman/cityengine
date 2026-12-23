#pragma once
// boulders.hpp — src/render/boulders.ts: the kit's boulders on the shore and the steep ground of the zones with props.cliffs; where each stands (the models are the rock library's).
// Port-only: MODELS of them, evenly picked, not all hundred: each is a draw call a tile.
#include "tune.hpp"
#include "cliffs.hpp"
namespace geo {
namespace boulders {
TUNE(double, STEP, 5); TUNE(double, STEEP, 0.5); constexpr size_t MODELS = 20;
struct Rock { std::string file; double radius = 0, bottom = 0; };
struct Placed { int rock = 0; double x = 0, y = 0, z = 0, sx = 1, sy = 1, yaw = 0; };
inline double hash(double a, double b, double k) { const double v = jsSin(a * 127.1 + b * 311.7 + k * 74.7) * 43758.5453; return v - std::floor(v); }
inline std::vector<Rock> pick(const Json& index) {
  std::vector<Rock> all, out; for (const Json& r : index["rocks"].a) all.push_back({r["file"].s, r["bounds"]["radius"].num(1), r["bounds"]["bottom"].num(0)});
  for (size_t i = 0; i < MODELS && i < all.size(); i++) out.push_back(all[i * all.size() / std::min(MODELS, all.size())]);
  return out;
}
inline std::vector<Placed> tile(const std::vector<Rock>& rocks, const std::vector<cliffs::Zone>& zones, Terrain& terrain, std::optional<double> sea, double x0, double z0, double x1, double z1, const std::vector<cliffs::WaterPoly>& water, const std::vector<cliffs::Way>& ways) {
  std::vector<Placed> out; if (rocks.empty()) return out; const cliffs::WaterMask wet(water, x0 - 28, z0 - 28, x1 + 28, z1 + 28); const cliffs::WayIndex onWay(ways);
  for (double x = x0; x < x1; x += STEP) for (double z = z0; z < z1; z += STEP) {
    const double cx = x + STEP * hash(x, z, 1), cz = z + STEP * hash(x, z, 2); bool in = false; for (const cliffs::Zone& q : zones) if (cx >= q.bbox[0] && cx <= q.bbox[2] && cz >= q.bbox[1] && cz <= q.bbox[3] && cliffs::inRingF(q.ring, cx, cz)) { in = true; break; } if (!in || wet(cx, cz)) continue;
    const double g = terrain.rawHeightAt(cx, cz); if (sea && g < *sea + 0.3) continue;
    const double gx = (terrain.rawHeightAt(cx + 1, cz) - terrain.rawHeightAt(cx - 1, cz)) / 2, gz = (terrain.rawHeightAt(cx, cz + 1) - terrain.rawHeightAt(cx, cz - 1)) / 2, slope = std::hypot(gx, gz);
    bool shore = false; if (!water.empty()) for (const double d : {4.0, 8.0}) if (wet(cx + d, cz) || wet(cx - d, cz) || wet(cx, cz + d) || wet(cx, cz - d)) { shore = true; break; }
    if (hash(cx, cz, 3) > (shore ? 0.55 : slope > STEEP ? 0.22 : 0)) continue;
    Placed p; p.rock = (int)std::floor(hash(cx, cz, 4) * rocks.size()) % (int)rocks.size(); const Rock& r = rocks[(size_t)p.rock]; const double s = (0.6 + hash(cx, cz, 5) * 1.1) * (shore ? 1.2 : 1); if (onWay(cx, cz, r.radius * s + 0.5)) continue;
    p.x = cx; p.z = cz; p.y = g - r.bottom * s - 0.15 - slope * 0.3 * r.radius * s; p.sx = s; p.sy = s * (0.8 + hash(cx, cz, 6) * 0.4); p.yaw = hash(cx, cz, 7) * 6.283185307179586; out.push_back(p);
  }
  return out;
}
}  // namespace boulders
}  // namespace geo
