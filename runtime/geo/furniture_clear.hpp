// furniture_clear.hpp — PORT-ONLY: a rule for every piece of furniture in furniture_marks.hpp: none stands inside a metro stairwell or a clipped tree. What does steps aside by the shortest way that is free
// (not onto the road), and what finds no place within CLEAR_FAR is left out. Pieces that carry a poster stay (their posters are laid with the street); so do cups and plates.
#pragma once
#include <algorithm>
#include <map>
#include <mutex>
#include "furniture_fine.hpp"
#include "tune.hpp"

namespace geo {
namespace fine {
TUNE(double, CLEAR_STEP, 0.3); TUNE(double, CLEAR_FAR, 3.6); TUNE(double, CLEAR_AIR, 0.15);   // m: how far a step aside is, the farthest one, the air left between
/** something solid on the ground: its middle, its heading (+z ahead at 0), half its width and half its length */
struct Block { double x, z, yaw, hx, hz; };
struct Foot { double x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9; };
inline const Foot& footOf(int kind) { static std::mutex mu; static std::map<int, Foot> q; std::lock_guard<std::mutex> l(mu); auto it = q.find(kind); if (it == q.end()) { Foot f; for (const auto& v : build(kind, false).v) { f.x0 = std::min(f.x0, (double)v.p[0]); f.x1 = std::max(f.x1, (double)v.p[0]); f.z0 = std::min(f.z0, (double)v.p[2]); f.z1 = std::max(f.z1, (double)v.p[2]); } it = q.emplace(kind, f).first; } return it->second; }
inline Block blockOf(const Mark& m) { const Foot& f = footOf(m.kind); const double c = std::cos(m.yaw), s = std::sin(m.yaw), mx = (f.x0 + f.x1) / 2 * m.wide, mz = (f.z0 + f.z1) / 2 * m.wide; return {m.x + mx * c + mz * s, m.z - mx * s + mz * c, m.yaw, (f.x1 - f.x0) / 2 * m.wide, (f.z1 - f.z0) / 2 * m.wide}; }
/** two turned rectangles meet, `air` between them wanted */
inline bool meet(const Block& a, const Block& b, double air) {
  for (int k = 0; k < 4; k++) { const Block& o = k < 2 ? a : b; const double c = std::cos(o.yaw), s = std::sin(o.yaw), nx = k & 1 ? s : c, nz = k & 1 ? c : -s; const auto half = [&](const Block& q) { const double C = std::cos(q.yaw), S = std::sin(q.yaw); return q.hx * std::fabs(C * nx - S * nz) + q.hz * std::fabs(S * nx + C * nz); }; if (std::fabs((a.x - b.x) * nx + (a.z - b.z) * nz) > half(a) + half(b) + air) return false; }
  return true;
}
inline bool carriesPoster(int k) { return k == NEWSSTAND || k == ROUND_STAND || k == ROUND_COLUMN || k == BOULEVARD_SHELTER || k == DOWNTOWN_SHELTER || k == TRIPLE_BIN || k == POSTER_BOARD || k == BILLBOARD || k == MORRIS || k == SUCETTE || k == SUCETTE_TALL || k == SENIOR || (k >= FRONT_DOOR && k < STEEL_BOLLARD); }   // (and what belongs to a wall, a junction or the road: doors, signals, covers)
/** how many stepped aside, and how many went */
inline std::pair<int, int> clear(std::vector<Mark>& marks, const std::vector<Block>& solid, const std::function<bool(double, double)>& road = nullptr) {
  int moved = 0, gone = 0; std::vector<Block> all = solid; for (const Mark& m : marks) if (m.kind == NEWSSTAND || m.kind == ROUND_STAND || m.kind == ROUND_COLUMN) all.push_back(blockOf(m)); if (all.empty()) return {0, 0}; /* (a kiosk keeps its place, loose things make way) */ const auto hit = [&](const Mark& m) { const Block b = blockOf(m); const double r = b.hx + b.hz + 4; for (const Block& s : all) if (std::fabs(s.x - b.x) < r + s.hx + s.hz && std::fabs(s.z - b.z) < r + s.hx + s.hz && meet(b, s, CLEAR_AIR)) return true; return false; };
  for (size_t i = 0; i < marks.size();) { Mark& m = marks[i]; if (carriesPoster(m.kind) || (m.kind >= DISH && m.kind < NEWS_LOW) || !hit(m)) { i++; continue; }
    const Mark was = m; bool ok = false; for (double d = CLEAR_STEP; d <= CLEAR_FAR && !ok; d += CLEAR_STEP) for (int k = 0; k < 4 && !ok; k++) { const double a = was.yaw + (k < 2 ? M_PI / 2 : 0) + (k & 1) * M_PI; m.x = was.x + std::sin(a) * d; m.z = was.z + std::cos(a) * d; if (hit(m) || (road && road(m.x, m.z))) continue; ok = true; const Block b = blockOf(m); for (size_t j = 0; j < marks.size() && ok; j++) if (j != i && std::hypot(marks[j].x - m.x, marks[j].z - m.z) < 5 && meet(b, blockOf(marks[j]), 0)) ok = false; }
    if (ok) { moved++; i++; } else { gone++; marks.erase(marks.begin() + (long)i); } }
  return {moved, gone};
}
}  // namespace fine
}  // namespace geo
