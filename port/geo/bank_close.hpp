#pragma once
// bank_close.hpp — PORT-ONLY, not Paris: the bare ground's steep faces beside a raised street were taken out wherever a street lifts the ground (city_state.hpp underStone), trusting that a retaining wall stands there.
// Walls are drawn beside streets only: at the terrace by the Cliff House, a wide footpath, none is, and one looked through the ground at the sea (owner, 23 December). A face now stays out only where a drawn wall covers it.
#include <algorithm>
#include <array>
#include <cmath>
#include <unordered_map>
#include <vector>
#include "tile_build.hpp"
#include "tune.hpp"
namespace geo {
namespace bankclose {
TUNE(bool, ON, true);
TUNE(double, REACH, 1.0);      // m a drawn wall's face may stand from the hole it covers
TUNE(double, COVERS, 0.6);     // share of the face's height it must cover
TUNE(bool, RIPRAP, false);     // shore.hpp's band of rubble along sea walls: its faces look down, so nobody ever saw it, but it lay over promenade and terrace and threw torn black shadows on them
struct Held { std::vector<std::array<uint32_t, 3>> faces; }; inline Held& held() { static thread_local Held h; return h; }      // finishRoads -> close, one tile on one thread
/** after the retaining walls: what no wall covers goes back into the ground `mesh` */
inline size_t close(TileBuild& T, const std::string& mesh) {
  auto faces = std::move(held().faces); held().faces.clear(); if (faces.empty()) return 0;
  struct Seg { double ax, az, bx, bz, lo, hi; }; std::vector<Seg> segs; std::unordered_map<int64_t, std::vector<int>> at; const double C = 4; const auto key = [&](double x, double z) { return ((int64_t)std::floor(x / C) << 32) ^ (uint32_t)(int)std::floor(z / C); };
  for (const TileMesh& m : T.meshes) { if (m.name.rfind("retaining:", 0) != 0) continue; const auto& P = m.b.positions; const auto& I = m.b.indices;
    for (size_t t = 0; t + 2 < I.size(); t += 3) { const double *p[3] = {&P[I[t] * 3], &P[I[t + 1] * 3], &P[I[t + 2] * 3]}; Seg s{0, 0, 0, 0, std::min({p[0][1], p[1][1], p[2][1]}), std::max({p[0][1], p[1][1], p[2][1]})}; double L = -1;
      const double plan = std::fabs((p[1][0] - p[0][0]) * (p[2][2] - p[0][2]) - (p[1][2] - p[0][2]) * (p[2][0] - p[0][0])); if (s.hi - s.lo < .3) continue; for (int q = 0; q < 3; q++) { const double *a = p[q], *b = p[(q + 1) % 3], l = std::hypot(a[0] - b[0], a[2] - b[2]); if (l > L) { L = l; s.ax = a[0]; s.az = a[2]; s.bx = b[0]; s.bz = b[2]; } }
      if (L < .05 || plan / L > .3 * (s.hi - s.lo)) continue; const int k = (int)segs.size(); segs.push_back(s); const int n = std::max(1, (int)std::ceil(L / C * 2)); int64_t was = -1; for (int q = 0; q <= n; q++) if (const int64_t c = key(s.ax + (s.bx - s.ax) * q / n, s.az + (s.bz - s.az) * q / n); c != was) { at[c].push_back(k); was = c; } } }
  for (TileMesh& m : T.meshes) if (m.name == mesh) { size_t back = 0; const auto& P = m.b.positions; for (const auto& f : faces) { double x = 0, z = 0, lo = 1e18, hi = -1e18; for (uint32_t v : f) { x += P[v * 3] / 3; z += P[v * 3 + 2] / 3; lo = std::min(lo, (double)P[v * 3 + 1]); hi = std::max(hi, (double)P[v * 3 + 1]); }
      bool covered = false; for (int i = -1; i <= 1 && !covered; i++) for (int j = -1; j <= 1 && !covered; j++) if (auto it = at.find(key(x + i * C, z + j * C)); it != at.end()) for (int k : it->second) { const Seg& s = segs[(size_t)k]; const double ex = s.bx - s.ax, ez = s.bz - s.az, u = std::clamp(((x - s.ax) * ex + (z - s.az) * ez) / (ex * ex + ez * ez), 0., 1.);
        if (std::hypot(s.ax + ex * u - x, s.az + ez * u - z) <= REACH && std::min(s.hi, hi) - std::max(s.lo, lo) >= COVERS * (hi - lo)) { covered = true; break; } }
      if (!covered) { for (uint32_t v : f) m.b.indices.push_back(v); back++; } } return back; }
  return 0;
}
}  // namespace bankclose
}  // namespace geo
