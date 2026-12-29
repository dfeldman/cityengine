// Port of src/city/parking.ts (whole file): the layout of a surface car park's stalls, anchored to the world grid.
#pragma once
#include "tune.hpp"
#include <cmath>
#include <functional>
#include <vector>
#include "jsnum.hpp"
#include "mesh_builder.hpp"

namespace geo {

// parking.ts:17 Stall
struct Stall {
  double x = 0, z = 0, heading = 0, ux = 0, uz = 0;
  bool occupied = false;
  double id = 0;
  std::optional<double> y, grade;
  bool kerb = false;
  double side = 0, run = 0, spare = 9, lift = 0; int works = 0;   // (port) a kerb bay's side of its street; road works stand in it: geo/works.hpp
};

constexpr double PK_W = 2.6, PK_D = 5.2, PK_A = 6.6, PK_P = 2 * PK_D + PK_A;  // parking.ts:41-44
TUNE(double, PK_TILE, 200);                                              // tiles.ts TILE

/** more or fewer parked cars than usual (profile traffic.parked); 1 leaves every stall as it is */
inline void share(Stall& s, double times) {
  if (times == 1) return;
  const double u = std::fmod(std::floor(std::fabs(s.id)) * 0.6180339887498949, 1.0);
  s.occupied = s.occupied ? u < times : u < (times - 1) * 2;
}
inline bool pkInside(const std::vector<P2>& ring, double x, double z) {
  bool c = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2& a = ring[i]; const P2& b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) c = !c;
  }
  return c;
}
inline bool pkOnBorder(double v) { return std::fabs(v / PK_TILE - jsRound(v / PK_TILE)) * PK_TILE < 0.05; }

// parking.ts:61
inline std::vector<Stall> layoutLot(const std::vector<P2>& ring, const std::function<bool(double, double)>& blocked) {
  std::vector<Stall> out;
  if (ring.size() < 3) return out;
  double best = -1, ux = 1, uz = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2& a = ring[i]; const P2& b = ring[(i + 1) % ring.size()];
    if ((pkOnBorder(a.x) && pkOnBorder(b.x) && std::fabs(a.x - b.x) < 0.05) || (pkOnBorder(a.z) && pkOnBorder(b.z) && std::fabs(a.z - b.z) < 0.05)) continue;
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L > best) { best = L; ux = (b.x - a.x) / L; uz = (b.z - a.z) / L; }
  }
  if (ux < 0 || (ux == 0 && uz < 0)) { ux = -ux; uz = -uz; }
  const double vx = -uz, vz = ux;
  double s0 = INFINITY, s1 = -INFINITY, t0 = INFINITY, t1 = -INFINITY;
  for (const P2& p : ring) {
    const double s = p.x * ux + p.z * uz, t = p.x * vx + p.z * vz;
    s0 = jsMin(s0, s); s1 = jsMax(s1, s); t0 = jsMin(t0, t); t1 = jsMax(t1, t);
  }
  auto at = [&](double s, double t) { return P2{ux * s + vx * t, uz * s + vz * t}; };
  auto ok = [&](double s, double t) -> bool {
    static const double D2[5][2] = {{-PK_W / 2, -PK_D / 2}, {PK_W / 2, -PK_D / 2}, {PK_W / 2, PK_D / 2}, {-PK_W / 2, PK_D / 2}, {0, 0}};
    for (const auto& d : D2) {
      const P2 p = at(s + d[0] * 0.9, t + d[1] * 0.9);
      if (!pkInside(ring, p.x, p.z) || (blocked && blocked(p.x, p.z))) return false;
    }
    return true;
  };
  for (double k = std::floor(t0 / PK_P); k * PK_P < t1; k++) {
    const double rows[2][2] = {{k * PK_P + PK_D / 2, -1}, {k * PK_P + PK_D + PK_A + PK_D / 2, 1}};
    for (const auto& row : rows) {
      const double tc = row[0], dir = row[1];
      for (double j = std::floor(s0 / PK_W); j * PK_W < s1; j++) {
        const double sc = j * PK_W + PK_W / 2;
        if (!ok(sc, tc)) continue;
        const P2 ai = at(sc, tc - dir * (PK_D / 2 + PK_A / 2));
        if (!pkInside(ring, ai.x, ai.z)) continue;
        const P2 p = at(sc, tc);
        const double fx = vx * dir, fz = vz * dir;
        const uint32_t h = (uint32_t)imul((int32_t)(toInt32(j * 73856093) ^ toInt32((2 * k + (dir > 0 ? 1 : 0)) * 19349663)), (int32_t)0x9e3779b1u);
        Stall s; s.x = p.x; s.z = p.z; s.heading = std::atan2(fx, fz); s.ux = ux; s.uz = uz; s.occupied = std::fmod((double)h, 100) < 72; s.id = (double)h;
        out.push_back(s);
      }
    }
  }
  return out;
}

}  // namespace geo
