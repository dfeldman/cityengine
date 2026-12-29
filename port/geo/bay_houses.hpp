// bay_houses.hpp — PORT-ONLY: San Francisco's ordinary houses by rule (OWNER-LIST C1): what stands at the foot of the street front (one garage, always a door), which garage door, and a pitched roof where the style has one.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "tune.hpp"

namespace geo {
namespace bay_houses {
TUNE(double, SFH_GARAGE_VICTORIAN, 0.40); TUNE(double, SFH_GARAGE_EDWARDIAN, 0.75); TUNE(double, SFH_GARAGE_OTHER, 0.92);   // the share of fronts with a garage
TUNE(double, SFH_GARAGE_EVERY, 5);        // bays a garage in a front wider than a house's
TUNE(double, SFH_STOOP_PAVE, 3.3); TUNE(double, SFH_STOOP_STOREY, 3.85);   // m: the pavement and the ground storey a flight of steps needs (door_side.hpp DS_STOOP)
TUNE(double, SFH_ROOFS, 0);               // 1: pitched roofs on (not looked at yet: build/live/notes/odds.md PLAN)
TUNE(double, SFH_SEAT, 1); TUNE(double, SFH_SEAT_TOL, 0.55); TUNE(double, SFH_SEAT_MIN, 3.4);   // a house on a slope stands at its street front's ground (0: at its lowest corner); m: what the ground may climb over that height along the front; the least wall left over it
TUNE(double, SFH_LOW, 6.0); TUNE(double, SFH_LOW_AREA, 65);   // m: a garage house lower than this gets its second storey; m2: smaller ones are sheds
TUNE(double, SFH_PIECE, 5.2);              // m: a front piece shorter than this leaves the garage to the next piece
TUNE(double, SFH_PITCH, 0.36);            // rise of a pitched roof over the house's breadth
TUNE(double, SFH_ROOF_VICTORIAN, 0.65); TUNE(double, SFH_ROOF_EDWARDIAN, 0.22); TUNE(double, SFH_ROOF_STUCCO, 0.18);   // the share with one
inline double hash01(double seed, uint32_t salt) { uint32_t h = (uint32_t)(int64_t)std::fmod(std::fabs(seed), 4294967296.0) ^ salt; h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16; return h / 4294967296.0; }
/** "garage", "door", "stoop", "recessed" or "window" a bay. foot: 1 the one wall with the door and the garage, 2 with the door only, 3 the garage only (the two pieces of one front), 0 windows only. street: it looks on a real one, no alley (a garage only there, so two never face each other across a gap) */
inline std::vector<std::string> groundOf(int up, int bays, const std::string& style, const std::string& ground, double seed, int foot, bool street, double bayW, bool stoopFits) {
  std::vector<std::string> out((size_t)std::max(0, bays), "window"); if (!foot || bays < 1) return out;
  const bool left = up ? up < 0 : hash01(seed, 0x51f1) < .5;   // (up: the end the pavement climbs to, where the garage's floor meets it)
  const auto at = [&](int k) -> std::string& { return out[(size_t)(left ? k : bays - 1 - k)]; };
  const std::string door = ground == "stoop" ? (stoopFits ? "stoop" : "door") : ground == "recessed" ? "recessed" : "door";
  const double share = ground == "recessed" ? 0 : ground == "stoop" ? (bays >= 3 ? SFH_GARAGE_VICTORIAN : 0) : style == "edwardian" ? SFH_GARAGE_EDWARDIAN : SFH_GARAGE_OTHER;
  int n = street && bays >= 2 && bayW > 1.75 && hash01(seed, 0x51f2) < share ? std::max(1, (int)std::floor(bays / SFH_GARAGE_EVERY)) : 0;
  if (foot == 3) { if (street && bayW > 1.75 && hash01(seed, 0x51f2) < share) at(0) = "garage"; return out; } if (foot == 2) n = 0;
  if (!n) { out[(size_t)(bays <= 3 ? (left ? 0 : bays - 1) : bays / 2)] = door; return out; }
  if (bays * bayW < 10) n = 1;
  at(0) = "garage"; at(bays >= 3 && hash01(seed, 0x51f3) < .45 ? bays - 1 : 1) = door;      // the door beside the garage, or at the other end
  for (int k = 2; k < bays && n > 1; k += 2) if (at(k) == "window") { at(k) = "garage"; n--; }
  return out;
}
/** "gabled", "hipped" or "" (stays flat); height: its rise */
template <class R> inline std::string roofOf(const std::string& style, const R& ring, double wallHeight, double seed, double& height) {
  if (SFH_ROOFS < .5 || wallHeight > 13.5 || ring.size() < 4 || ring.size() > 8) return "";
  double best = 0, ux = 1, uz = 0; for (size_t i = 0; i < ring.size(); i++) { const auto &a = ring[i], &b = ring[(i + 1) % ring.size()]; const double l = std::hypot(b.x - a.x, b.z - a.z); if (l > best) { best = l; ux = (b.x - a.x) / l; uz = (b.z - a.z) / l; } }
  double u0 = 1e18, u1 = -1e18, v0 = 1e18, v1 = -1e18, area = 0; for (size_t i = 0; i < ring.size(); i++) { const auto &p = ring[i], &q = ring[(i + 1) % ring.size()]; const double u = p.x * ux + p.z * uz, v = -p.x * uz + p.z * ux; u0 = std::min(u0, u); u1 = std::max(u1, u); v0 = std::min(v0, v); v1 = std::max(v1, v); area += (p.x * q.z - q.x * p.z) / 2; }
  const double wide = v1 - v0, deep = u1 - u0; if (wide < 4.5 || wide > 11 || deep > 30 || std::fabs(area) < .80 * wide * deep) return "";
  const double share = style == "victorian" ? SFH_ROOF_VICTORIAN : style == "edwardian" ? SFH_ROOF_EDWARDIAN : style == "stucco" || style == "flatsstucco" ? SFH_ROOF_STUCCO : style == "capecod" ? 1.0 : 0; if (hash01(seed, 0x51f4) >= share) return "";
  height = std::min(3.6, wide * SFH_PITCH); return hash01(seed, 0x51f5) < (style == "stucco" || style == "flatsstucco" ? .25 : .72) ? "gabled" : "hipped";
}
}  // namespace bay_houses
}  // namespace geo
