// front_fences.hpp — PORT-ONLY: after a tile's houses are built: the fences before San Francisco's fronts (door_side.hpp) lose what stands in a way, boards close the gaps between two houses,
// and low iron goes round the tree beds of some streets (called after green_feet.hpp has settled the beds). Marks only, no drawing.
#pragma once
#include <memory>
#include <vector>
#include "door_side.hpp"
#include "furniture_fine.hpp"      // (fence_parts.hpp comes at its end: BED_IRON, BED_ARCS)
#include "fences.hpp"
#include "tune.hpp"
namespace geo {
namespace fence {
TUNE(double, SIDE_SHARE, 0.8); TUNE(double, SIDE_BACK, 0.9); TUNE(double, SIDE_MIN, 0.7); TUNE(double, SIDE_MAX, 3.4);   // boards between two houses: share, m behind the front, the gap's breadth from, to
TUNE(double, BED_SHARE, 0.4); TUNE(double, BED_CELL, 110); TUNE(double, BED_SHARE_PARIS, 0.3);   // low iron round the open tree beds: share of the street stretches of BED_CELL m, San Francisco and Paris
inline bool isFence(int k) { return k >= fine::FENCE && k < fine::FENCE + 15; }
inline bool isPanel(int k) { const int p = k - fine::FENCE; return isFence(k) && p != 1 && p != 3 && p != 6 && p != 9 && p != 12 && p != 14; }
inline double halfOf(const fine::Mark& m) { return m.kind == fine::FENCE + 7 ? .44 : m.wide; }
/** a panel's two ends */
inline std::pair<Pt, Pt> endsOf(const fine::Mark& m) { const double h = halfOf(m), c = std::cos(m.yaw), s = std::sin(m.yaw); return {{m.x - c * h, m.z + s * h}, {m.x + c * h, m.z - s * h}}; }
/** m between a panel and the nearest way's edge */
inline double wayOff(const fine::Mark& m, const std::vector<Way>& ways) { const auto e = endsOf(m); double d = 1e9; for (const Way& w : ways) for (size_t q = 1; q < w.p.size(); q++) { const Pt &a = w.p[q - 1], &b = w.p[q]; if (std::fmin(a.x, b.x) - m.x > 20 || m.x - std::fmax(a.x, b.x) > 20 || std::fmin(a.z, b.z) - m.z > 20 || m.z - std::fmax(a.z, b.z) > 20) continue; d = std::fmin(d, apart(e.first, e.second, a, b) - w.half - w.walk); } return d; }
template <class Edges> std::vector<Way> waysOf(const Edges& es) { std::vector<Way> out; for (const auto& e : es) if (!e.tunnel && !e.bridge && !e.bore) { std::vector<Pt> q; for (const auto& o : unpackPoints(e.points)) q.push_back({o.x, o.z}); out.push_back({q, e.width / 2, e.foot ? 0. : (double)door_side::FRONT_FREE - .3}); } return out; }
inline bool within(const std::vector<Pt>& r, Pt p) { bool in = false; for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > p.z) != (r[j].z > p.z) && p.x < (r[j].x - r[i].x) * (p.z - r[i].z) / (r[j].z - r[i].z) + r[i].x) in = !in; return in; }
/** the boards of one front: across the gap to the next house along the wall */
template <class Ground> void boards(const door_side::Front& f, const std::vector<std::vector<Pt>>& houses, const Ground& ground, std::vector<fine::Mark>& out) {
  if (h01(f.seed + 11) >= FENCE_DENSITY * SIDE_SHARE) return; const Pt o{f.ax + f.ux * (f.len + .03) - f.nx * SIDE_BACK, f.az + f.uz * (f.len + .03) - f.nz * SIDE_BACK}; double best = 1e9;
  for (const auto& r : houses) { if (std::hypot(r[0].x - o.x, r[0].z - o.z) > 80) continue; if (within(r, o)) return; for (size_t i = 0; i < r.size(); i++) { const Pt a = r[i], b = r[(i + 1) % r.size()]; const double ex = b.x - a.x, ez = b.z - a.z, d = f.ux * ez - f.uz * ex; if (std::fabs(d) < 1e-9) continue; const double t = ((a.x - o.x) * ez - (a.z - o.z) * ex) / d, s = ((a.x - o.x) * f.uz - (a.z - o.z) * f.ux) / d; if (t > 0 && s >= 0 && s <= 1) best = std::fmin(best, t); } }
  if (best < SIDE_MIN || best > SIDE_MAX) return; const int k = std::max(1, (int)std::lround(best / 2)); const double w = best / k; fine::Tint c; paint(10, f.seed, c.data());
  for (int j = 0; j < k; j++) { const double t = (j + .5) * w, x = o.x + f.ux * t, z = o.z + f.uz * t; out.push_back({fine::FENCE + 10, x, std::fmin(ground(o.x + f.ux * j * w, o.z + f.uz * j * w), ground(o.x + f.ux * (j + 1) * w, o.z + f.uz * (j + 1) * w)) + .05, z, std::atan2(f.nx, f.nz), c, c, 1, w / 2}); }
}
/** before a tile's houses: how far the mapped ways (pavements drawn as paths too) are from a wall */
template <class Edges> void readyFronts(const Edges& near, door_side::Side& S) { if (S.paris) return; auto ways = std::make_shared<std::vector<Way>>(waysOf(near)); S.off = [ways](double x, double z) { fine::Mark m; m.x = x; m.z = z; m.wide = 0; return wayOff(m, *ways); }; }
/** does a panel stand in a house, or before a door, its steps or a garage of any house near (a neighbour's at a corner too)? */
inline bool shut(const fine::Mark& m, const std::vector<fine::Mark>& ms, const std::vector<std::vector<Pt>>& houses) {
  const auto e = endsOf(m); if (m.kind != fine::FENCE + 10) for (const auto& r : houses) if (std::hypot(r[0].x - m.x, r[0].z - m.z) < 80 && (within(r, {m.x, m.z}) || within(r, e.first) || within(r, e.second))) return true;
  if (m.kind == fine::FENCE + 7) return false;
  for (const auto& d : ms) { const bool ga = d.kind >= fine::GARAGE_DOOR && d.kind < fine::GARAGE_DOOR + 8; if (!ga && d.kind != fine::FRONT_DOOR && d.kind != fine::FRONT_DOOR_GLASS && d.kind != fine::DOOR_STEPS) continue; if (std::hypot(d.x - m.x, d.z - m.z) > 5) continue;
    const double s = std::sin(d.yaw), c = std::cos(d.yaw), hw = ga ? 1.2 : .55; Pt q[2] = {e.first, e.second}; double u[2], v[2]; for (int i = 0; i < 2; i++) { const double x = q[i].x - d.x, z = q[i].z - d.z; u[i] = x * c - z * s; v[i] = x * s + z * c; }
    for (int i = 0; i <= 8; i++) { const double f = i / 8., U = u[0] + (u[1] - u[0]) * f, V = v[0] + (v[1] - v[0]) * f; if (std::fabs(U) < hw && V > -.1 && V < 2.4) return true; } }
  return false;
}
/** at the end of a tile's houses. Returns how many panels a way took out */
template <class City, class Edges, class Ground> int settleFronts(City& city, const std::string& key, const Edges& near, const Ground& ground, door_side::Side& S) {
  if (S.paris || FENCE_DENSITY <= 0) return 0; const size_t comma = key.find(','); const double tx = std::strtod(key.substr(0, comma).c_str(), nullptr), tz = std::strtod(key.substr(comma + 1).c_str(), nullptr);
  std::vector<std::vector<Pt>> houses; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const auto it = city.buildingsIn.find(tileKeyStr(tx + i, tz + j)); if (it == city.buildingsIn.end()) continue; for (const auto& b : it->second) { if (b.ring.size() < 6 || b.minHeight.value_or(0) > 2) continue; std::vector<Pt> q; for (const auto& o : unpackPoints(b.ring)) q.push_back({o.x, o.z}); houses.push_back(std::move(q)); } }
  for (const auto& f : S.fronts) boards(f, houses, ground, S.marks);
  const auto ways = waysOf(near); std::vector<fine::Mark> keep; std::vector<Pt> ends; int out = 0;
  for (const auto& m : S.marks) if (isPanel(m.kind)) { if (wayOff(m, ways) < FENCE_WAY_CLEAR || shut(m, S.marks, houses)) { out++; continue; } const auto e = endsOf(m); ends.push_back(e.first); ends.push_back(e.second); keep.push_back(m); }
  for (const auto& m : S.marks) if (!isPanel(m.kind)) { if (isFence(m.kind)) { bool held = false; for (const Pt& e : ends) held |= std::hypot(e.x - m.x, e.z - m.z) < .12; if (!held) continue; } keep.push_back(m); }
  S.marks.swap(keep); return out;
}
/** low iron on all four sides of a street tree's bed; a whole stretch of street has it or not. The bed's mark: middle, yaw, wide (half .78 * wide) */
inline int beds(bool paris, std::vector<fine::Mark>& ms) {   // one piece round each open bed (fence_parts.hpp BED_IRON 15, BED_ARCS 16); never round a grating: that has none
  if (FENCE_DENSITY <= 0) return 0; const size_t n = ms.size(); int done = 0; ms.reserve(n + 64); const double share = paris ? BED_SHARE_PARIS + 0. : BED_SHARE + 0.; const fine::Tint c = paris ? fine::Tint{.040, .070, .052} : fine::Tint{.035, .036, .04};
  for (size_t i = 0; i < n; i++) { const fine::Mark m = ms[i]; if (m.kind != fine::BED_STEEL && m.kind != fine::BED_SETTS && m.kind != fine::BED_BRICK) continue;
    if (h01(std::floor(m.x / BED_CELL) * 7.13 + std::floor(m.z / BED_CELL) * 3.71) >= FENCE_DENSITY * share) continue; done++; ms.push_back({fine::FENCE + (paris ? 16 : 15), m.x, m.y, m.z, m.yaw, c, c, 1, m.wide}); }
  return done;
}
}  // namespace fence
}  // namespace geo
