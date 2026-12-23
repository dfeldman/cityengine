// ribbon.hpp — a street as one joined ribbon (port only). city.ts quadStrip lays a box per 4 m of street, each run on past its ends by half the street's width so that bends close: on a street 20 m wide with its
// pavements every spot was painted three or four times, no two boxes shared a corner, and nothing could be merged. Here neighbours meet in a mitre and share it; only where a street turns too sharply for its
// width the ribbon ends and starts anew, the old way. `hollow`: the pavement's ribbon has no middle where the carriageway of the same street lies over it.
#pragma once
#include "city_helpers.hpp"

namespace geo {
namespace ribbon {
TUNE(bool, ON, true);
TUNE(double, STEP, 12);       // metres of pavement ribbon at most between two cross lines (ground_conform.hpp cuts finer where the ground asks for it)
TUNE(double, TURN, 0.75);     // radians: a sharper bend is not mitred
TUNE(double, UNDER, 0.35);    // metres the pavement goes on under the carriageway's edge
inline void strip(MeshBuilder& out, const std::vector<CityPoint>& pts0, double width, double y, const V3c& tint, bool carriage, std::optional<double> pave, const std::function<bool(double, double, double, double, double)>& kerb = nullptr) {
  std::vector<CityPoint> pts; for (const CityPoint& p : densify(pts0, kerb ? 4 : (double)STEP)) if (pts.empty() || std::hypot(p.x - pts.back().x, p.z - pts.back().z) >= 0.05) pts.push_back(p);
  const size_t n = pts.size(); if (n < 2) return; const double h = width / 2, kind = carriage ? h : pave ? -1 - *pave : 0, ext = h * 0.55; std::vector<double> at(n, 0); std::vector<CityPoint> dir(n); for (size_t i = 1; i < n; i++) { const double dx = pts[i].x - pts[i - 1].x, dz = pts[i].z - pts[i - 1].z, L = std::hypot(dx, dz); at[i] = at[i - 1] + L; dir[i] = {dx / L, dz / L}; }
  std::vector<std::pair<double, double>> bands; const double in = pave ? *pave - UNDER : 0; if (pave && *pave > 1 && in < h - 0.3) bands = {{h, in}, {-in, -h}}; else bands = {{h, -h}};
  struct Cross { double x, z, nx, nz, s; };   // a cross line: its middle, the way across for one metre of width, the metres along
  const auto joined = [&](size_t i) { if (i == 0 || i + 1 >= n) return false; const CityPoint a = dir[i], b = dir[i + 1]; const double c = a.x * b.x + a.z * b.z, turn = std::acos(std::clamp(c, -1.0, 1.0)); return turn < TURN && h * std::tan(turn / 2) < 0.7 * std::min(at[i] - at[i - 1], at[i + 1] - at[i]); };
  const auto square = [&](size_t i, const CityPoint& d, double out_) { return Cross{pts[i].x + d.x * out_, pts[i].z + d.z * out_, -d.z, d.x, at[i] + out_}; };
  const auto corners = [&](const Cross& c) { const uint32_t v = (uint32_t)(out.positions.size() / 3); for (auto& b : bands) for (double q : {b.first, b.second}) { out.positions.insert(out.positions.end(), {c.x + c.nx * q, y, c.z + c.nz * q}); out.normals.insert(out.normals.end(), {0, 1, 0}); out.uvs.insert(out.uvs.end(), {q, c.s}); double g = tint[1]; if (kerb && bands.size() == 1) { const double L = std::hypot(c.nx, c.nz), w = q > 0 ? 1 : -1; if (kerb(c.x, c.z, c.nx / L * w, c.nz / L * w, c.s)) g = tint[0] + KERB_FLAG; } out.colors.insert(out.colors.end(), {tint[0], g, tint[2], kind}); } return v; };
  uint32_t last = 0; for (size_t i = 1; i < n; i++) {
    if (i == 1 || !joined(i - 1)) last = corners(square(i - 1, dir[i], -ext)); Cross c; if (joined(i)) { const double mx = -dir[i].z - dir[i + 1].z, mz = dir[i].x + dir[i + 1].x, m = std::hypot(mx, mz), k = 1 / std::max(0.5, (mx * -dir[i].z + mz * dir[i].x) / m); c = {pts[i].x, pts[i].z, mx / m * k, mz / m * k, at[i]}; } else c = square(i, dir[i], ext);
    const uint32_t now = corners(c); for (size_t b = 0; b < bands.size(); b++) { const uint32_t p = last + 2 * (uint32_t)b, q = now + 2 * (uint32_t)b; for (uint32_t v : {p, p + 1, q + 1, p, q + 1, q}) out.indices.push_back(v); } last = now; }
}
}  // namespace ribbon
}  // namespace geo
