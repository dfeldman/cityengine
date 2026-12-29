// Port of src/city/terrain-tweaks.ts. The tweaks themselves come from the profile (profile/ground.hpp).
// Runtime changes to the ground, applied to each tile's fine block as it streams in (Terrain::addTile).
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>
#include "json.hpp"
#include "jsnum.hpp"
#include "profile/ground.hpp"
#include "projection.hpp"

namespace geo {

// Int16Array store: ToInt16 (ToInt32 then wrap to 16 bits)
inline int16_t toInt16(double x) { return (int16_t)(uint16_t)toUint32(x); }

// terrain-tweaks.ts:49 A tweak in local metres, ready to apply: `ring` flat [x, z, …], `y` the floor in metres.
struct TerrainTweak {
  std::string name;
  std::string kind;
  std::vector<double> ring;
  /** local x, z pairs, as `ring`: posts inside are left alone */
  std::vector<std::vector<double>> holes;
  double x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  double y = 0;
  double fade = 0;
  /** a sloped level: local start, direction over length², and the rise to its end */
  struct Slope { double x, z, dx, dz, l2, rise; };
  std::optional<Slope> slope;
};

// terrain-tweaks.ts:62
inline double distToRing(const std::vector<double>& r, double x, double z) {
  double d = std::numeric_limits<double>::infinity();
  for (size_t i = 0; i < r.size(); i += 2) {
    const size_t j = (i + 2) % r.size();
    const double dx = r[j] - r[i], dz = r[j + 1] - r[i + 1];
    const double t = jsMax(0, jsMin(1, ((x - r[i]) * dx + (z - r[i + 1]) * dz) / jsOr1(dx * dx + dz * dz)));
    d = jsMin(d, jsHypot({r[i] + dx * t - x, r[i + 1] + dz * t - z}));
  }
  return d;
}

// terrain-tweaks.ts:71
inline bool inRing(const std::vector<double>& r, double x, double z) {
  bool inside = false;
  if (r.empty()) return inside;
  for (size_t i = 0, j = r.size() - 2; i < r.size(); j = i, i += 2) {
    if ((r[i + 1] > z) != (r[j + 1] > z) && x < ((r[j] - r[i]) * (z - r[i + 1])) / (r[j + 1] - r[i + 1]) + r[i]) inside = !inside;
  }
  return inside;
}

// terrain-tweaks.ts:80 Project the specs into local metres; `ground` is the coarse ground (heights before any tile has landed).
template <class Ground>
inline std::vector<TerrainTweak> prepareTweaks(const std::vector<TerrainTweakSpec>& specs, const Projection& proj, Ground ground) {
  std::vector<TerrainTweak> out;
  for (const TerrainTweakSpec& s : specs) {
    std::vector<double> ring;
    for (auto& ll : s.ring) { Point q = proj.toLocal({ll[0], ll[1]}); ring.push_back(q.x); ring.push_back(q.z); }
    const double INF = std::numeric_limits<double>::infinity();
    double x0 = INF, x1 = -INF, z0 = INF, z1 = -INF, cx = 0, cz = 0;
    for (size_t i = 0; i < ring.size(); i += 2) {
      x0 = jsMin(x0, ring[i]); x1 = jsMax(x1, ring[i]); z0 = jsMin(z0, ring[i + 1]); z1 = jsMax(z1, ring[i + 1]);
      cx += ring[i]; cz += ring[i + 1];
    }
    const double n = (double)ring.size() / 2;
    const double fade = s.kind == "level" ? s.fade.value_or(8) : 0;
    const double y = s.y ? *s.y : ground(cx / n, cz / n) - s.depth.value_or(0);
    std::vector<std::vector<double>> holes;
    for (auto& h : s.holes) {
      std::vector<double> r;
      for (auto& ll : h) { Point q = proj.toLocal({ll[0], ll[1]}); r.push_back(q.x); r.push_back(q.z); }
      holes.push_back(std::move(r));
    }
    std::optional<TerrainTweak::Slope> slope;
    if (s.kind == "level" && s.slope) {
      const Point a = proj.toLocal({s.slope->from[0], s.slope->from[1]}), b = proj.toLocal({s.slope->to[0], s.slope->to[1]});
      const double dx = b.x - a.x, dz = b.z - a.z;
      slope = TerrainTweak::Slope{a.x, a.z, dx, dz, jsOr1(dx * dx + dz * dz), s.slope->y1 - y};
    }
    TerrainTweak t;
    t.name = s.name; t.kind = s.kind; t.ring = std::move(ring); t.holes = std::move(holes);
    t.x0 = x0 - fade; t.x1 = x1 + fade; t.z0 = z0 - fade; t.z1 = z1 + fade; t.y = y; t.fade = fade; t.slope = slope;
    out.push_back(std::move(t));
  }
  return out;
}

// terrain-tweaks.ts:106 Apply the tweaks to one tile's block in place: `dm` decimetres, row-major, post (r, c) at (ox + c·step, oz + r·step).
inline double applyTweaks(const std::vector<TerrainTweak>& tweaks, std::vector<int16_t>& dm, double cols, double step, double ox, double oz) {
  double n = 0;
  for (const TerrainTweak& t : tweaks) {
    if (t.x1 < ox || t.x0 > ox + (cols - 1) * step || t.z1 < oz || t.z0 > oz + (cols - 1) * step) continue;
    const double v = jsRound(t.y * 10);
    for (double r = jsMax(0, std::floor((t.z0 - oz) / step)); r <= jsMin(cols - 1, std::ceil((t.z1 - oz) / step)); r++) {
      for (double c = jsMax(0, std::floor((t.x0 - ox) / step)); c <= jsMin(cols - 1, std::ceil((t.x1 - ox) / step)); c++) {
        const double x = ox + c * step, z = oz + r * step;
        const size_t i = (size_t)(r * cols + c);
        if (t.kind == "pit") {
          if (!inRing(t.ring, x, z)) continue;
          dm[i] = toInt16(jsMin(dm[i], v));
        } else {
          bool inHole = false;
          for (auto& h : t.holes) if (inRing(h, x, z)) { inHole = true; break; }
          if (inHole) continue;
          const double k = inRing(t.ring, x, z) ? 1 : t.fade > 0 ? 1 - distToRing(t.ring, x, z) / t.fade : 0;
          if (k <= 0) continue;
          const auto& sl = t.slope;
          const double vv = sl ? jsRound((t.y + sl->rise * jsMax(0, jsMin(1, ((x - sl->x) * sl->dx + (z - sl->z) * sl->dz) / sl->l2))) * 10) : v;
          dm[i] = toInt16(jsRound(dm[i] + (vv - dm[i]) * k));
        }
        n++;
      }
    }
  }
  return n;
}

}  // namespace geo
