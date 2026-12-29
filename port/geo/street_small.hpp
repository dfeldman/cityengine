// street_small.hpp — PORT-ONLY: gullies in the gutter and the cabinets of the street's wires, by rule (the map has neither). Marks for furniture_fine3.hpp gully, utilityBox.
#pragma once
#include "carriageways.hpp"
#include "furniture_marks.hpp"
#include "profile/furniture_set.hpp"
#include "tune.hpp"

namespace geo {
namespace street_small {
TUNE(double, GULLY_EVERY, 27); TUNE(double, GULLY_IN, 0.24); TUNE(double, GULLY_Y, 0.004); TUNE(double, CAB_EVERY, 95); TUNE(double, CAB_WALK, 1.7); TUNE(double, CAB_KERB, 0.57); TUNE(double, CAB_SHARE, 0.4); TUNE(double, SMALL_END, 8);   // m apart, m in from the kerb, m over the road; the same for cabinets, the pavement they need, how many of the places have one
template <class City, class Tile> inline void lay(City& c, const Tile& T, MeshBuilder& out, const profile::FurnitureSet& set, const Carriageways& road) {
  const auto thing = [&](double x, double z) { const double tx = std::floor(x / City::TILE), tz = std::floor(z / City::TILE); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (const auto* l = c.pointsIn.find(City::key(tx + i, tz + j))) for (const PackedFurniture& f : *l) if (std::hypot(f.x - x, f.z - z) < (f.kind == "busstop" ? 6 : 1.8)) return true;
    for (int j = -1; j <= 1; j++) for (int i0 = -1; i0 <= 1; i0++) if (const auto* pl = c.plantingsIn.find(City::key(tx + i0, tz + j))) for (size_t i = 0; i + 1 < pl->size(); i += 5) if (std::hypot((*pl)[i] - x, (*pl)[i + 1] - z) < 1.5) return true; return false; };   // (nor in a tree)
  int T_[3] = {0, 0, 0}; const bool single = set.cabinet == "single";
  for (const PackedEdge* ep : T.groundEdges) { const PackedEdge& e = *ep; if (e.foot || e.tunnel || e.bridge || e.walk < 0.8 || e.width < 4) continue; const auto p = unpackPoints(e.points); double total = 0; for (size_t i = 1; i < p.size(); i++) total += std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z);
    const auto along = [&](double s, double off, double& x, double& z, double& yaw) { size_t i = 1; double at = 0, l = 0; for (; i < p.size(); i++) { l = std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z); if (at + l >= s || i + 1 == p.size()) break; at += l; } if (l < 1e-3) return false; const double dx = (p[i].x - p[i - 1].x) / l, dz = (p[i].z - p[i - 1].z) / l; x = p[i - 1].x + dx * (s - at) - dz * off; z = p[i - 1].z + dz * (s - at) + dx * off; yaw = std::atan2(dx, dz) + M_PI / 2; return true; };
    for (int side = -1; side <= 1; side += 2) { double x, z, yaw; const uint32_t h = (uint32_t)imul(e.id * 53 + (side > 0), 2654435761.0) >> 8;
      for (double s = SMALL_END + h % 9; s < total - SMALL_END; s += GULLY_EVERY) if (along(s, (e.width / 2 + CAB_KERB) * side, x, z, yaw) && road.onPavement(x, z) && along(s, (e.width / 2 - GULLY_IN) * side, x, z, yaw)) fine::mark(out, fine::GULLY, x, GULLY_Y, z, yaw);
      if (e.walk < CAB_WALK) continue; int k = 0; for (double s = SMALL_END + 2 + (h >> 4) % 14; s < total - SMALL_END; s += CAB_EVERY, k++) { if (((h >> 7) + k * 7) % 10 >= CAB_SHARE * 10 || !along(s, (e.width / 2 + set.cabinetKerb) * side, x, z, yaw)) continue; T_[0]++; if (!road.onPavement(x, z)) { T_[1]++; continue; } if (thing(x, z)) { T_[2]++; continue; } fine::mark(out, single ? fine::CABINET_SINGLE : fine::CABINET_DOUBLE, x, 0.15, z, yaw + (side > 0 ? 0 : M_PI), single ? fine::Tint{.34, .39, .34} : (h & 1) ? fine::Tint{.38, .39, .38} : fine::Tint{.20, .25, .21}); } } }
  static const bool log = std::getenv("GP_FURNLOG") != nullptr; if (log && T_[0]) std::fprintf(stderr, "CABINETS %d places, %d off the pavement, %d beside a thing\n", T_[0], T_[1], T_[2]);
}
}  // namespace street_small
}  // namespace geo
