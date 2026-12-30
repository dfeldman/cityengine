#pragma once
// bank_close.hpp — PORT-ONLY: the bare ground's steep faces beside a raised street were taken out wherever a street lifts the ground (city_state.hpp underStone), trusting that a retaining wall stands there.
// Walls are drawn beside streets only: at the terrace by the Cliff House, a wide footpath, none is, and one looked through the ground at the sea (owner, 23 December). A face a drawn wall covers now lies at the wall's foot; every other one is back where it was. So the ground is whole.
#include <algorithm>
#include <array>
#include <cmath>
#include <unordered_map>
#include <vector>
#include "tile_build.hpp"
#include "terrain.hpp"
#include "bank_mend.hpp"
#include "tune.hpp"
namespace geo {
namespace bankclose {
TUNE(bool, ON, true);
inline bool here(City& c, double, double) { return ON && c.profile->surface.closeBanks; }
TUNE(double, REACH, 1.0);      // m a drawn wall's face may stand from the hole it covers
TUNE(double, COVERS, 0.6);     // share of the face's height it must cover
TUNE(double, QUAY, 1.7);       // m from a quay wall of the map: that wall is the city's own (quays.hpp), the ground behind it stays as it is
TUNE(bool, FOOT, true);        // a covered face is laid at the wall's foot instead of left out: nothing is open whatever the wall misses
TUNE(double, FOOT_SINK, 0.05); // m under the bare ground there
TUNE(bool, RIPRAP, false);     // shore.hpp's band of rubble along sea walls: its faces look down, so nobody ever saw it, but it lay over promenade and terrace and threw torn black shadows on them
struct Held { std::vector<std::array<uint32_t, 3>> faces; }; inline Held& held() { static thread_local Held h; return h; }      // finishRoads -> close, one tile on one thread
TUNE(bool, KEPT, true);        // the ground's upright faces that were never taken out get a wall too (they showed saw teeth: 37.8020,-122.4046)
TUNE(double, KEPT_NY, 0.64);   // upright: the normal's y under this (50 degrees)
TUNE(double, KEPT_RISE, 0.2);  // m a face must rise
TUNE(double, KEPT_HOUSE, 0.6); // m from a house's face there is none: the house stands before it
inline std::vector<std::array<uint32_t, 3>> upright(TileBuild& T, const std::string& mesh, City* c) {
  std::vector<std::array<uint32_t, 3>> out; if (!KEPT || !c || !c->profile->surface.closeBanks) return out; struct House { double x0, z0, x1, z1; const PackedBuilding* b; }; std::vector<House> houses; bool got = false;
  for (const TileMesh& m : T.meshes) if (m.name == mesh) { const auto& P = m.b.positions; const auto& I = m.b.indices; for (size_t t = 0; t + 2 < I.size(); t += 3) { const double *p = &P[I[t] * 3], *q = &P[I[t + 1] * 3], *o = &P[I[t + 2] * 3]; if (std::max({p[1], q[1], o[1]}) - std::min({p[1], q[1], o[1]}) < KEPT_RISE) continue;
    const double ux = q[0] - p[0], uy = q[1] - p[1], uz = q[2] - p[2], vx = o[0] - p[0], vy = o[1] - p[1], vz = o[2] - p[2], nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx; if (std::fabs(ny) >= KEPT_NY * std::sqrt(nx * nx + ny * ny + nz * nz)) continue; const double x = (p[0] + q[0] + o[0]) / 3, z = (p[2] + q[2] + o[2]) / 3; if (const auto& wild = c->profile->surface.wildCoast; wild && x < *wild) continue;
    if (!got) { got = true; for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (const auto* l = c->buildingsIn.find(City::key(T.tx + i, T.tz + j))) for (const PackedBuilding& b : *l) { House h{1e18, 1e18, -1e18, -1e18, &b}; for (size_t k = 0; k + 1 < b.ring.size(); k += 2) { h.x0 = std::min(h.x0, (double)b.ring[k]); h.x1 = std::max(h.x1, (double)b.ring[k]); h.z0 = std::min(h.z0, (double)b.ring[k + 1]); h.z1 = std::max(h.z1, (double)b.ring[k + 1]); } houses.push_back(h); } }
    bool at = false; for (const House& h : houses) { if (x < h.x0 - KEPT_HOUSE || x > h.x1 + KEPT_HOUSE || z < h.z0 - KEPT_HOUSE || z > h.z1 + KEPT_HOUSE) continue; const auto& R = h.b->ring; bool in = false; for (size_t k = 0, l = R.size() - 2; k + 1 < R.size(); l = k, k += 2) { const double ax = R[l], az = R[l + 1], ex = R[k] - ax, ez = R[k + 1] - az; if ((az > z) != (az + ez > z) && x < ax + ex * (z - az) / ez) in = !in; const double w = std::clamp(((x - ax) * ex + (z - az) * ez) / std::max(1e-9, ex * ex + ez * ez), 0., 1.); if (std::hypot(x - ax - ex * w, z - az - ez * w) < KEPT_HOUSE) { in = true; break; } } if (in) { at = true; break; } }
    if (!at) out.push_back({(uint32_t)I[t], (uint32_t)I[t + 1], (uint32_t)I[t + 2]}); } }
  return out;
}
/** after the retaining walls: what no wall covers goes back into the ground `mesh` */
inline size_t close(TileBuild& T, const std::string& mesh, Terrain& terrain, City* city = nullptr) {
  auto faces = std::move(held().faces); held().faces.clear(); const auto kept = upright(T, mesh, city); if (faces.empty() && kept.empty()) return 0;
  struct Seg { double ax, az, bx, bz, lo, hi; }; std::vector<Seg> segs; std::unordered_map<int64_t, std::vector<int>> at; const double C = 4; const auto key = [&](double x, double z) { return ((int64_t)std::floor(x / C) << 32) ^ (uint32_t)(int)std::floor(z / C); };
  for (const TileMesh& m : T.meshes) { if (m.name.rfind("retaining:", 0) != 0) continue; const auto& P = m.b.positions; const auto& I = m.b.indices;
    for (size_t t = 0; t + 2 < I.size(); t += 3) { const double *p[3] = {&P[I[t] * 3], &P[I[t + 1] * 3], &P[I[t + 2] * 3]}; Seg s{0, 0, 0, 0, std::min({p[0][1], p[1][1], p[2][1]}), std::max({p[0][1], p[1][1], p[2][1]})}; double L = -1;
      const double plan = std::fabs((p[1][0] - p[0][0]) * (p[2][2] - p[0][2]) - (p[1][2] - p[0][2]) * (p[2][0] - p[0][0])); if (s.hi - s.lo < .3) continue; for (int q = 0; q < 3; q++) { const double *a = p[q], *b = p[(q + 1) % 3], l = std::hypot(a[0] - b[0], a[2] - b[2]); if (l > L) { L = l; s.ax = a[0]; s.az = a[2]; s.bx = b[0]; s.bz = b[2]; } }
      if (L < .05 || plan / L > .3 * (s.hi - s.lo)) continue; const int k = (int)segs.size(); segs.push_back(s); const int n = std::max(1, (int)std::ceil(L / C * 2)); int64_t was = -1; for (int q = 0; q <= n; q++) if (const int64_t c = key(s.ax + (s.bx - s.ax) * q / n, s.az + (s.bz - s.az) * q / n); c != was) { at[c].push_back(k); was = c; } } }
  for (TileMesh& m : T.meshes) if (m.name == mesh) { size_t back = 0; auto& P = m.b.positions; std::vector<std::array<uint32_t, 3>> foot, bare; for (size_t n = 0; n < faces.size() + kept.size(); n++) { const bool there = n >= faces.size(); const auto& f = there ? kept[n - faces.size()] : faces[n]; double x = 0, z = 0, lo = 1e18, hi = -1e18; for (uint32_t v : f) { x += P[v * 3] / 3; z += P[v * 3 + 2] / 3; lo = std::min(lo, (double)P[v * 3 + 1]); hi = std::max(hi, (double)P[v * 3 + 1]); }
      if (city && city->nearQuayWall(x, z, QUAY)) continue;
      bool covered = false; for (int i = -1; i <= 1 && !covered; i++) for (int j = -1; j <= 1 && !covered; j++) if (auto it = at.find(key(x + i * C, z + j * C)); it != at.end()) for (int k : it->second) { const Seg& s = segs[(size_t)k]; const double ex = s.bx - s.ax, ez = s.bz - s.az, u = std::clamp(((x - s.ax) * ex + (z - s.az) * ez) / (ex * ex + ez * ez), 0., 1.);
        if (std::hypot(s.ax + ex * u - x, s.az + ez * u - z) <= REACH && std::min(s.hi, hi) - std::max(s.lo, lo) >= COVERS * (hi - lo)) { covered = true; break; } }
      if (there) { if (!covered) bare.push_back(f); } else if (!covered) { bare.push_back(f); for (uint32_t v : f) m.b.indices.push_back(v); back++; } else foot.push_back(f); }
    if (FOOT && !foot.empty()) { std::unordered_map<uint32_t, uint32_t> low; std::unordered_map<uint64_t, int> edges; auto& b = m.b; const bool uv = b.uvs.size() == P.size() / 3 * 2, col = b.colors.size() == P.size() / 3 * 4;      // each corner once more, at the bare ground's own height under the street
      const auto down = [&](uint32_t v) { if (auto it = low.find(v); it != low.end()) return it->second; const uint32_t n = (uint32_t)(P.size() / 3); const double x = P[v * 3], y = P[v * 3 + 1], z = P[v * 3 + 2]; P.insert(P.end(), {x, std::min(y, terrain.rawHeightAt(x, z) - FOOT_SINK), z}); const double nn[3] = {b.normals[v * 3], b.normals[v * 3 + 1], b.normals[v * 3 + 2]}; b.normals.insert(b.normals.end(), nn, nn + 3);
        if (uv) { const double u[2] = {b.uvs[v * 2], b.uvs[v * 2 + 1]}; b.uvs.insert(b.uvs.end(), u, u + 2); } if (col) { const double q[4] = {b.colors[v * 4], b.colors[v * 4 + 1], b.colors[v * 4 + 2], b.colors[v * 4 + 3]}; b.colors.insert(b.colors.end(), q, q + 4); } return low[v] = n; };
      const auto ek = [&](uint32_t p, uint32_t q) { const auto c = [&](uint32_t v) { return (uint64_t)((uint32_t)(int)std::lround(P[v * 3] * 64) * 73856093u ^ (uint32_t)(int)std::lround(P[v * 3 + 2] * 64) * 19349663u); }; return c(p) * 31 + c(q); };      // by place: neighbours do not share their corners
      for (const auto& f : foot) for (int q = 0; q < 3; q++) edges[ek(f[q], f[(q + 1) % 3])]++;
      for (const auto& f : foot) { const uint32_t l[3] = {down(f[0]), down(f[1]), down(f[2])}; b.indices.insert(b.indices.end(), l, l + 3);
        for (int q = 0; q < 3; q++) { const int r = (q + 1) % 3; if (edges.count(ek(f[r], f[q]))) continue; if (P[f[q] * 3 + 1] - P[l[q] * 3 + 1] < .06 && P[f[r] * 3 + 1] - P[l[r] * 3 + 1] < .06) continue; const uint32_t s[6] = {f[q], f[r], l[r], f[q], l[r], l[q]}; b.indices.insert(b.indices.end(), s, s + 6); } } }      // where the lowered ground ends, a skirt up to its neighbour
    { const std::vector<double> at = P; bankmend::walls(T, at, bare, city && city->profile->surface.bankStone == "limestone", terrain); } return back; }
  return 0;
}
}  // namespace bankclose
}  // namespace geo
