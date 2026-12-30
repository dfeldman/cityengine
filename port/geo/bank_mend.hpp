#pragma once
// bank_mend.hpp — PORT-ONLY (24 December). Two cures for ground that steps:
// ramp(): paving over a small step (up to STEP_MOST: a quay's lip, two heights in the grid) got one corner up and one down, a dark triangle; the low side is lifted into a short even ramp, its open edges closed down to the ground.
// walls(): a high step no retaining wall stands at showed the bare ground's own triangles, saw teeth on top, streaks of grass in the face: a concrete wall with a coping is laid over it, along the step's smoothed middle line, its top one line.
#include <algorithm>
#include <array>
#include <cmath>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "tile_build.hpp"
#include "city_state.hpp"
#include "city_helpers.hpp"
#include "terrain.hpp"
#include "tune.hpp"
namespace geo {
namespace bankmend {
inline bool here(City& c, double, double) { return c.profile->surface.mendBanks; }
TUNE(bool, RAMP, true); TUNE(bool, WALLS, true);
TUNE(double, STEP_MOST, 0.65);   // m: a higher step is a wall
TUNE(double, STEP_GRADE, 0.55);  // an edge of the paving steeper than this is on a step
TUNE(double, RAMP_GRADE, 0.35);  // how fast the lift runs out
TUNE(double, WALL_LEAST, 0.8);   // m of step that gets a wall
TUNE(double, WALL_ENDS, 0.3);     // m: where the step runs out the wall runs on, sinking with it, down to this height (Mount Sutro: it stopped, and the last of the step showed dark gaps)
TUNE(double, SEAM_LEAST, 0.4);   // m: a step that comes in over a tile's border goes on from the wall there
TUNE(double, ALONG, 0.35); TUNE(double, ALONG_OFF, 0.2);   // a way that runs along the step (sine of the angle between them), the step in its outer half: that is its side, not a crossing
TUNE(double, WALL_WIDE, 1.5);    // m in plan the face may take: a wider one is a bank
TUNE(double, REACH, 1.0);        // m round a corner in which the step's top and foot are looked for
TUNE(double, PIECE, 0.75); TUNE(double, RUN_LEAST, 2.0);
TUNE(double, COPING, 0.06);      // m the coping stands over the ground
TUNE(double, COPING_THICK, 0.14); TUNE(double, OVERHANG, 0.06);
inline thread_local size_t RAMPED = 0; inline thread_local double WALLED = 0;   // (tests) steps blended in the last tile; metres of wall
inline int64_t cellOf(double x, double z, double C) { return ((int64_t)std::floor(x / C) << 32) ^ (uint32_t)(int)std::floor(z / C); }
/** the step at (x, z) across the direction (ux, uz), the slope on both sides taken off */
inline double stepHere(Terrain& t, double x, double z, double ux, double uz) { const auto h = [&](double d) { return t.heightAt(x + ux * d, z + uz * d); }; const double a = h(-1.6), b = h(-.8), c = h(.8), d = h(1.6); return std::fabs(c - b) - std::fabs((d - c) + (b - a)); }
inline size_t ramp(MeshBuilder& m, Terrain& t) {
  RAMPED = 0; if (!RAMP) return 0; auto& P = m.positions; auto& I = m.indices; const size_t V = P.size() / 3; if (!V) return 0;
  std::vector<uint32_t> one(V); std::unordered_map<int64_t, uint32_t> at; for (uint32_t v = 0; v < V; v++) one[v] = at.emplace(((int64_t)std::llround(P[v * 3] * 64) << 32) ^ (uint32_t)(int)std::llround(P[v * 3 + 2] * 64), v).first->second;   // corners at one place move together
  std::unordered_map<uint32_t, double> lift; std::priority_queue<std::pair<double, uint32_t>> q; std::unordered_map<int64_t, char> places;
  for (size_t i = 0; i < I.size(); i++) { uint32_t a = one[I[i]], b = one[I[i % 3 == 2 ? i - 2 : i + 1]]; if (P[a * 3 + 1] < P[b * 3 + 1]) std::swap(a, b); const double ex = P[b * 3] - P[a * 3], ez = P[b * 3 + 2] - P[a * 3 + 2], l = std::hypot(ex, ez), dy = P[a * 3 + 1] - P[b * 3 + 1];
    if (l < 1e-3 || dy < .12 || dy < STEP_GRADE * l || dy > STEP_MOST + .5 * l) continue; const double s = std::max({stepHere(t, P[a * 3] + ex / 2, P[a * 3 + 2] + ez / 2, ex / l, ez / l), stepHere(t, P[a * 3] + ex / 2, P[a * 3 + 2] + ez / 2, 1, 0), stepHere(t, P[a * 3] + ex / 2, P[a * 3 + 2] + ez / 2, 0, 1)});
    if (s > STEP_MOST || s < .1) continue; const double up = dy - RAMP_GRADE * l; if (up < .03) continue; places[cellOf(P[a * 3], P[a * 3 + 2], 4)] = 1; auto& L = lift[b]; if (up > L) { L = up; q.push({up, b}); } }
  if (lift.empty()) return 0;
  std::unordered_map<uint32_t, std::vector<uint32_t>> next; for (size_t i = 0; i < I.size(); i++) { const uint32_t a = one[I[i]], b = one[I[i % 3 == 2 ? i - 2 : i + 1]]; if (a != b) { next[a].push_back(b); next[b].push_back(a); } }
  while (!q.empty()) { const auto [L, v] = q.top(); q.pop(); if (L < lift[v] - 1e-9) continue;
    for (uint32_t n : next[v]) { const double l = std::hypot(P[n * 3] - P[v * 3], P[n * 3 + 2] - P[v * 3 + 2]), up = std::min({L - RAMP_GRADE * l, P[v * 3 + 1] + L - P[n * 3 + 1], STEP_MOST}); if (up < .02) continue; auto& w = lift[n]; if (up > w + 1e-6) { w = up; q.push({up, n}); } } }
  std::unordered_map<uint64_t, int> edges; const auto ek = [&](uint32_t a, uint32_t b) { return (uint64_t)one[a] << 32 | one[b]; }; for (size_t i = 0; i < I.size(); i++) edges[ek(I[i], I[i % 3 == 2 ? i - 2 : i + 1])]++;
  const auto L = [&](uint32_t v) { auto it = lift.find(one[v]); return it == lift.end() ? 0. : it->second; }; const size_t n0 = I.size(); std::vector<std::array<uint32_t, 2>> open;
  for (size_t i = 0; i < n0; i++) { const uint32_t a = I[i], b = I[i % 3 == 2 ? i - 2 : i + 1]; if (!edges.count(ek(b, a)) && std::max(L(a), L(b)) > .03) open.push_back({a, b}); }
  std::vector<double> up(V); for (uint32_t v = 0; v < V; v++) up[v] = L(v); for (uint32_t v = 0; v < V; v++) P[v * 3 + 1] += up[v];
  for (auto [a, b] : open) { uint32_t s[2]; int k = 0; for (uint32_t v : {a, b}) { s[k++] = (uint32_t)(P.size() / 3); const double p[3] = {P[v * 3], P[v * 3 + 1] - up[v] - .1, P[v * 3 + 2]}, n[3] = {m.normals[v * 3], m.normals[v * 3 + 1], m.normals[v * 3 + 2]}, u[2] = {m.uvs[v * 2], m.uvs[v * 2 + 1]}, c[4] = {m.colors[v * 4], m.colors[v * 4 + 1], m.colors[v * 4 + 2], m.colors[v * 4 + 3]};
      P.insert(P.end(), p, p + 3); m.normals.insert(m.normals.end(), n, n + 3); m.uvs.insert(m.uvs.end(), u, u + 2); m.colors.insert(m.colors.end(), c, c + 4); }
    I.insert(I.end(), {b, a, s[0], b, s[0], s[1]}); }
  return RAMPED = places.size();
}
/** the concrete that fills the ground between street and houses lay on steep banks as slanted slabs (Coit Tower, the phone, 24 December): away from every way it ends where the bank gets steep, on a smooth line, its edge closed; the ground's own scrub shows there */
TUNE(bool, BANKS, true); TUNE(double, BANK_FROM, 0.45);   // the ground's grade over 1.5 m from which a bank is no place for paving (streets climb .4 at most)
TUNE(double, BANK_KEEP, 0.5);    // m beside a way that stay paved whatever the grade
TUNE(double, BANK_LIP, 0.3);     // m the cut edge goes down
TUNE(bool, BANK_LIES, true);
inline thread_local double BARED = 0;   // (tests) m2 taken off
inline void banks(TileBuild& T, MeshBuilder& m, Terrain& t) {
  BARED = 0; if (!BANKS) return; auto& P = m.positions; const std::vector<uint32_t> I = m.indices; const size_t V = P.size() / 3; struct Way { double ax, az, bx, bz, half; }; std::vector<Way> ways;
  for (const PackedEdge* e : T.aroundEdges) { if (e->tunnel || e->bridge || e->width <= 0) continue; const double half = e->foot ? e->width / 2 : e->width / 2 + std::max(e->walk, 0.); for (size_t i = 2; i + 1 < e->points.size(); i += 2) ways.push_back({e->points[i - 2], e->points[i - 1], e->points[i], e->points[i + 1], half}); }
  std::unordered_map<int64_t, double> F; const auto field = [&](double x, double z) { auto [it, fresh] = F.emplace(((int64_t)std::llround(x * 64) << 32) ^ (uint32_t)(int)std::llround(z * 64), 0.); if (!fresh) return it->second;
    double g = 0; for (int k = 0; k < 4; k++) { const double a = k * M_PI / 4, c = std::cos(a) * .75, d = std::sin(a) * .75; g = std::max(g, std::fabs(t.heightAt(x + c, z + d) - t.heightAt(x - c, z - d)) / 1.5); } double f = (BANK_FROM - g) * 4; if (f > 0) return it->second = f;
    double far = 1e9; for (const Way& w : ways) { const double ex = w.bx - w.ax, ez = w.bz - w.az, u = std::clamp(((x - w.ax) * ex + (z - w.az) * ez) / std::max(1e-9, ex * ex + ez * ez), 0., 1.); far = std::min(far, std::hypot(x - w.ax - ex * u, z - w.az - ez * u) - w.half); } return it->second = std::max(f, BANK_KEEP - far); };
  std::vector<double> f(V, 1); for (uint32_t v : I) f[v] = field(P[v * 3], P[v * 3 + 2]); bool any = false; for (uint32_t v : I) any |= f[v] < 0; if (!any) return; m.indices.clear();
  const auto mix = [&](uint32_t a, uint32_t b, double u, double down) { const uint32_t n = (uint32_t)(P.size() / 3); const auto put = [&](std::vector<double>& q, int K) { for (int k = 0; k < K; k++) { const double x = q[a * K + k] + (q[b * K + k] - q[a * K + k]) * u; q.push_back(x); } }; put(P, 3); put(m.normals, 3); put(m.uvs, 2); put(m.colors, 4);
    if (BANK_LIES) { const auto off = [&](uint32_t v) { return P[v * 3 + 1] - t.heightAt(P[v * 3], P[v * 3 + 2]); }; const double oa = off(a), ob = off(b); if (std::max(std::fabs(oa), std::fabs(ob)) < 1) P[n * 3 + 1] = t.heightAt(P[n * 3], P[n * 3 + 2]) + oa + (ob - oa) * u; }   // the new corner lies on the ground as its two ends do: left on their straight line it hung up to 1 m over a dip, and ground_conform.hpp keeps whatever a corner is off
    P[n * 3 + 1] -= down; return n; };
  for (size_t i = 0; i + 2 < I.size(); i += 3) { const uint32_t v[3] = {I[i], I[i + 1], I[i + 2]}; const int n = (f[v[0]] < 0) + (f[v[1]] < 0) + (f[v[2]] < 0); const auto area = [&]() { return std::fabs((P[v[1] * 3] - P[v[0] * 3]) * (P[v[2] * 3 + 2] - P[v[0] * 3 + 2]) - (P[v[1] * 3 + 2] - P[v[0] * 3 + 2]) * (P[v[2] * 3] - P[v[0] * 3])) / 2; };
    if (!n) { m.indices.insert(m.indices.end(), v, v + 3); continue; } BARED += area() * n / 3; if (n == 3) continue;
    std::vector<uint32_t> poly; uint32_t out = 0, in = 0, outL = 0, inL = 0; for (int q = 0; q < 3; q++) { const uint32_t a = v[q], b = v[(q + 1) % 3]; if (f[a] >= 0) poly.push_back(a); if ((f[a] < 0) != (f[b] < 0)) { const double u = f[a] / (f[a] - f[b]); const uint32_t c = mix(a, b, u, 0), l = mix(a, b, u, BANK_LIP); poly.push_back(c); if (f[a] >= 0) { out = c; outL = l; } else { in = c; inL = l; } } }
    for (size_t k = 1; k + 1 < poly.size(); k++) m.indices.insert(m.indices.end(), {poly[0], poly[k], poly[k + 1]}); m.indices.insert(m.indices.end(), {in, out, outL, in, outL, inL}); }
}
/** Paving that reaches under a wall went up the wall with the ground, a row of torn teeth along its foot (Rue Fresnel, Paris). A corner that lies a wall's height over the nearest way
 *  stays at the way's level: the paving runs on flat behind the wall, and the wall's own line is its edge. */
TUNE(double, FEET_NEAR, 3.0);   // m from a face that climbs in which corners are asked
TUNE(double, FEET_GRADE, 0.4);  // so much a corner may lie higher per metre from the way's middle, besides STEP_MOST
inline void feet(TileBuild& T, MeshBuilder& m, Terrain& t) {
  auto& P = m.positions; const auto& I = m.indices; std::unordered_map<int64_t, std::vector<std::array<double, 2>>> at; std::unordered_set<int64_t> seen;   // (each place once: a face has many edges at a corner)
  for (size_t i = 0; i < I.size(); i++) { const uint32_t a = I[i], b = I[i % 3 == 2 ? i - 2 : i + 1]; if (std::fabs(P[a * 3 + 1] - P[b * 3 + 1]) <= STEP_MOST) continue; const double l = std::hypot(P[b * 3] - P[a * 3], P[b * 3 + 2] - P[a * 3 + 2]); if (std::fabs(P[a * 3 + 1] - P[b * 3 + 1]) > STEP_MOST + .5 * l && seen.insert(((int64_t)std::llround(P[a * 3] * 1024) << 32) ^ (uint32_t)(int)std::llround(P[a * 3 + 2] * 1024)).second) at[cellOf(P[a * 3], P[a * 3 + 2], FEET_NEAR)].push_back({P[a * 3], P[a * 3 + 2]}); }
  if (at.empty()) return; struct Way { double ax, az, bx, bz, half; }; std::vector<Way> ways;
  for (const PackedEdge* e : T.aroundEdges) { if (e->tunnel || e->bridge || e->width <= 0) continue; for (size_t i = 2; i + 1 < e->points.size(); i += 2) ways.push_back({e->points[i - 2], e->points[i - 1], e->points[i], e->points[i + 1], e->foot ? e->width / 2 : e->width / 2 + std::max(e->walk, 0.)}); }
  std::unordered_map<int64_t, std::vector<int>> by; constexpr double C = 8;   // the ways by place: only one within FEET_NEAR of its side counts
  for (int k = 0; k < (int)ways.size(); k++) { const Way& w = ways[k]; const double r = w.half + FEET_NEAR; for (double x = std::floor((std::min(w.ax, w.bx) - r) / C); x <= std::floor((std::max(w.ax, w.bx) + r) / C); x++) for (double z = std::floor((std::min(w.az, w.bz) - r) / C); z <= std::floor((std::max(w.az, w.bz) + r) / C); z++) by[cellOf((x + .5) * C, (z + .5) * C, C)].push_back(k); }
  for (size_t v = 0; v < P.size() / 3; v++) { const double x = P[v * 3], z = P[v * 3 + 2]; bool near = false;
    for (int i = -1; i <= 1 && !near; i++) for (int j = -1; j <= 1 && !near; j++) if (auto it = at.find(cellOf(x + i * FEET_NEAR, z + j * FEET_NEAR, FEET_NEAR)); it != at.end()) for (const auto& q : it->second) if (std::hypot(q[0] - x, q[1] - z) <= FEET_NEAR) { near = true; break; }
    if (!near) continue; double far = 1e9, off = 0, wx = 0, wz = 0;
    const auto here_ = by.find(cellOf(x, z, C)); if (here_ == by.end()) continue;
    for (int k : here_->second) { const Way& w = ways[k]; const double ex = w.bx - w.ax, ez = w.bz - w.az, u = std::clamp(((x - w.ax) * ex + (z - w.az) * ez) / std::max(1e-9, ex * ex + ez * ez), 0., 1.), px = w.ax + ex * u, pz = w.az + ez * u, d = std::hypot(x - px, z - pz); if (d - w.half < far) { far = d - w.half; off = d; wx = px; wz = pz; } }
    if (far > FEET_NEAR) continue; const double h = t.heightAt(x, z), low = t.heightAt(wx, wz); if (h - low < STEP_MOST + FEET_GRADE * off) continue;
    P[v * 3 + 1] += low - h; }
}
/** The painted layers are drawn a little nearer than they lie, over whatever stands within some .2 m + 2 % of the distance: paving that ran on under a wall showed through its foot.
 *  It is cut along the wall's face, where the ground lies a wall's height over it: a path that runs low on the other side of a narrow wall stays.
 *  A piece: the plan of a stretch of wall and of BEHIND m of ground behind it, and the wall's height there. */
TUNE(double, BEHIND, 3.0);
struct Piece { double p[4][2], lo, hi; };
inline void cutBehind(TileBuild& T, const std::vector<Piece>& pieces, Terrain& ground) {
  const auto buried = [&](const std::vector<double>& P, const std::vector<uint32_t>& q) { double x = 0, y = 0, z = 0; for (uint32_t v : q) { x += P[v * 3]; y += P[v * 3 + 1]; z += P[v * 3 + 2]; } const double n = (double)q.size(); return ground.heightAt(x / n, z / n) - y / n > STEP_MOST; };
  // a way's own width is never cut: only the paving beside it (two foot paths low between walls had gone, San Francisco -6250,39)
  struct Seg { double ax, az, bx, bz, half; }; std::vector<Seg> ways; std::unordered_map<int64_t, std::vector<int>> wayAt; constexpr double WC = 8;
  for (const PackedEdge* e : T.aroundEdges) { if (e->tunnel || e->bridge || e->width <= 0) continue; for (size_t i = 2; i + 1 < e->points.size(); i += 2) ways.push_back({e->points[i - 2], e->points[i - 1], e->points[i], e->points[i + 1], e->width / 2}); }
  if (!pieces.empty()) for (int k = 0; k < (int)ways.size(); k++) { const Seg& w = ways[k]; for (double x = std::floor((std::min(w.ax, w.bx) - w.half) / WC); x <= std::floor((std::max(w.ax, w.bx) + w.half) / WC); x++) for (double z = std::floor((std::min(w.az, w.bz) - w.half) / WC); z <= std::floor((std::max(w.az, w.bz) + w.half) / WC); z++) wayAt[cellOf((x + .5) * WC, (z + .5) * WC, WC)].push_back(k); }
  const auto onWay = [&](const std::vector<double>& P, const std::vector<uint32_t>& q) { double x = 0, z = 0; for (uint32_t v : q) { x += P[v * 3] / (double)q.size(); z += P[v * 3 + 2] / (double)q.size(); } const auto it = wayAt.find(cellOf(x, z, WC)); if (it == wayAt.end()) return false;
    for (int k : it->second) { const Seg& w = ways[k]; const double ex = w.bx - w.ax, ez = w.bz - w.az, u = std::clamp(((x - w.ax) * ex + (z - w.az) * ez) / std::max(1e-9, ex * ex + ez * ez), 0., 1.); if (std::hypot(x - w.ax - ex * u, z - w.az - ez * u) <= w.half) return true; } return false; };
  if (pieces.empty()) return; constexpr double C = 4; std::unordered_map<int64_t, std::vector<int>> at;
  for (int k = 0; k < (int)pieces.size(); k++) { double b[4] = {1e18, 1e18, -1e18, -1e18}; for (const auto& q : pieces[k].p) { b[0] = std::min(b[0], q[0]); b[1] = std::min(b[1], q[1]); b[2] = std::max(b[2], q[0]); b[3] = std::max(b[3], q[1]); } for (double x = std::floor(b[0] / C) * C; x <= b[2]; x += C) for (double z = std::floor(b[1] / C) * C; z <= b[3]; z += C) at[cellOf(x + C / 2, z + C / 2, C)].push_back(k); }
  using Poly = std::vector<uint32_t>;
  for (TileMesh& mesh : T.meshes) { if (mesh.mat.find(":layer:") == std::string::npos) continue; MeshBuilder& m = mesh.b; auto& P = m.positions; const std::vector<uint32_t> I = m.indices; std::vector<uint32_t> out; bool any = false; const size_t V0 = P.size() / 3;
    const auto mix = [&](uint32_t a, uint32_t b, double u) { const auto put = [&](auto& q) { const size_t K = q.size() / (P.size() / 3); for (size_t k = 0; k < K; k++) { const double v = q[a * K + k] + (q[b * K + k] - q[a * K + k]) * u; q.push_back(v); } }; const uint32_t n = (uint32_t)(P.size() / 3); put(m.normals); put(m.uvs); put(m.uvs2); put(m.colors); put(P); return n; };
    std::vector<int> near; for (size_t t = 0; t + 2 < I.size(); t += 3) { double b[4] = {1e18, 1e18, -1e18, -1e18}, y = 0; for (int q = 0; q < 3; q++) { const double* p = &P[I[t + q] * 3]; b[0] = std::min(b[0], p[0]); b[1] = std::min(b[1], p[2]); b[2] = std::max(b[2], p[0]); b[3] = std::max(b[3], p[2]); y += p[1] / 3; }
      near.clear(); for (double x = std::floor(b[0] / C) * C; x <= b[2]; x += C) for (double z = std::floor(b[1] / C) * C; z <= b[3]; z += C) if (auto it = at.find(cellOf(x + C / 2, z + C / 2, C)); it != at.end()) near.insert(near.end(), it->second.begin(), it->second.end()); if (near.empty()) { out.insert(out.end(), {I[t], I[t + 1], I[t + 2]}); continue; } std::sort(near.begin(), near.end()); near.erase(std::unique(near.begin(), near.end()), near.end()); bool cut = false; std::vector<Poly> left{{I[t], I[t + 1], I[t + 2]}};
      for (int k : near) { const Piece& w = pieces[k]; if (y > (w.lo + w.hi) / 2) continue; double turn = 0; for (int q = 0; q < 4; q++) { const auto &a = w.p[q], &c = w.p[(q + 1) % 4]; turn += a[0] * c[1] - a[1] * c[0]; } std::vector<Poly> rest;
        for (Poly& poly : left) { std::vector<Poly> outside; Poly in = poly; for (int q = 0; q < 4 && in.size() > 2; q++) { const auto &a = w.p[q], &c = w.p[(q + 1) % 4]; const auto side = [&](uint32_t v) { const double d = (c[0] - a[0]) * (P[v * 3 + 2] - a[1]) - (c[1] - a[1]) * (P[v * 3] - a[0]); return turn > 0 ? d : -d; };
            Poly i, o; for (size_t n = 0; n < in.size(); n++) { const uint32_t v = in[n], u = in[(n + 1) % in.size()]; const double dv = side(v), du = side(u); (dv >= 0 ? i : o).push_back(v); if ((dv >= 0) != (du >= 0)) { const uint32_t c2 = mix(v, u, dv / (dv - du)); i.push_back(c2); o.push_back(c2); } } if (o.size() > 2) outside.push_back(o); in = i; }
          if (in.size() > 2 && buried(P, in) && !onWay(P, in)) { cut = true; rest.insert(rest.end(), outside.begin(), outside.end()); } else rest.push_back(poly); }
        left = std::move(rest); }
      any |= cut; for (const Poly& q : left) for (size_t n = 1; n + 1 < q.size(); n++) out.insert(out.end(), {q[0], q[n], q[n + 1]}); }
    if (any) m.indices = std::move(out);
    // the corners of pieces cut away stay behind: taken out, the rest in their order. A mesh that was not cut is as it was, byte for byte
    const size_t V = P.size() / 3; if (V == V0) continue; std::vector<uint32_t> to(V, 0); size_t kept = 0;
    if (any) { for (uint32_t v : m.indices) to[v] = 1; for (size_t v = 0; v < V; v++) to[v] = to[v] ? (uint32_t)kept++ : UINT32_MAX; for (uint32_t& v : m.indices) v = to[v]; } else { kept = V0; for (size_t v = 0; v < V; v++) to[v] = v < V0 ? (uint32_t)v : UINT32_MAX; }
    for (auto* q : {&P, &m.normals, &m.uvs, &m.uvs2, &m.colors}) { const size_t K = q->size() / V; if (!K) continue; for (size_t v = 0; v < V; v++) if (to[v] != UINT32_MAX && to[v] != v) std::copy_n(q->data() + v * K, K, q->data() + to[v] * K); q->resize(kept * K); } }
}
/** `faces`: the ground's steep triangles that no drawn wall covers, corners in P; PALE: walls of limestone, not concrete */
inline void walls(TileBuild& T, const std::vector<double>& P, const std::vector<std::array<uint32_t, 3>>& faces, bool PALE, Terrain& ground) {
  const double ENDS = PALE ? (double)WALL_LEAST : std::min<double>(WALL_LEAST, WALL_ENDS); WALLED = 0; if (!WALLS || faces.empty()) return; std::unordered_map<int64_t, std::vector<uint32_t>> cells; std::unordered_map<uint32_t, std::array<double, 2>> ends;
  for (const auto& f : faces) for (uint32_t v : f) if (ends.emplace(v, std::array<double, 2>{0, 0}).second) cells[cellOf(P[v * 3], P[v * 3 + 2], REACH)].push_back(v);
  const auto round = [&](double x, double z, auto&& fn) { for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (auto it = cells.find(cellOf(x + i * REACH, z + j * REACH, REACH)); it != cells.end()) for (uint32_t w : it->second) if (std::hypot(P[w * 3] - x, P[w * 3 + 2] - z) <= REACH) fn(w); };
  for (auto& [v, e] : ends) { double lo = 1e18, hi = -1e18; round(P[v * 3], P[v * 3 + 2], [&](uint32_t w) { lo = std::min(lo, P[w * 3 + 1]); hi = std::max(hi, P[w * 3 + 1]); }); e = {lo, hi}; }
  struct Pt { double x, z, lo, hi, nx, nz, up, down; std::vector<int> to; bool used = false; }; std::vector<Pt> pts; std::unordered_map<int64_t, int> at;
  const auto point = [&](double x, double z, double lo, double hi) { const int64_t k = ((int64_t)std::llround(x * 64) << 32) ^ (uint32_t)(int)std::llround(z * 64); auto [it, fresh] = at.emplace(k, (int)pts.size()); if (fresh) pts.push_back({x, z, lo, hi, 0, 0, 0, 0, {}}); return it->second; };
  for (const auto& f : faces) { int e[2], n = 0; for (int q = 0; q < 3 && n < 2; q++) { const uint32_t a = std::min(f[q], f[(q + 1) % 3]), b = std::max(f[q], f[(q + 1) % 3]); const auto &A = ends[a], &B = ends[b]; if (A[1] - A[0] < ENDS || B[1] - B[0] < ENDS) continue; const double fa = (P[a * 3 + 1] - A[0]) / (A[1] - A[0]) - .5, fb = (P[b * 3 + 1] - B[0]) / (B[1] - B[0]) - .5; if ((fa < 0) == (fb < 0)) continue;
      const double u = fa / (fa - fb); e[n++] = point(P[a * 3] + (P[b * 3] - P[a * 3]) * u, P[a * 3 + 2] + (P[b * 3 + 2] - P[a * 3 + 2]) * u, A[0] + (B[0] - A[0]) * u, A[1] + (B[1] - A[1]) * u); }
    if (n == 2 && e[0] != e[1]) { pts[e[0]].to.push_back(e[1]); pts[e[1]].to.push_back(e[0]); } }
  std::vector<Piece> pieces; MeshBuilder w; const double STONE = surfaceTag(PALE ? "ashlar" : "concrete"); const V3 body = PALE ? V3{0.68, 0.63, 0.54} : V3{0.5, 0.485, 0.45}, cap = PALE ? V3{0.72, 0.67, 0.58} : V3{0.56, 0.545, 0.51}; const std::array<V2, 4> SIDE{V2{380, 0}, V2{380, 0}, V2{380, 3}, V2{380, 3}}, TOP{V2{320, 1}, V2{320, 1}, V2{320, 1}, V2{320, 1}};
  const auto crossed = [&](double x, double z, double nx, double nz) { for (const PackedEdge* e : T.aroundEdges) { if (e->tunnel || e->bridge || e->width <= 0) continue; const double near = e->width / 2; for (size_t i = 3; i < e->points.size(); i += 2) { const double ax = e->points[i - 3], az = e->points[i - 2], bx = e->points[i - 1], bz = e->points[i]; if (std::min(ax, bx) - near > x || std::max(ax, bx) + near < x || std::min(az, bz) - near > z || std::max(az, bz) + near < z) continue; const double ex = bx - ax, ez = bz - az, u = std::clamp(((x - ax) * ex + (z - az) * ez) / std::max(1e-9, ex * ex + ez * ez), 0., 1.); const double off = std::hypot(x - ax - ex * u, z - az - ez * u); if (off < e->width / 2 - .15 && !(!PALE && off > e->width * ALONG_OFF && std::fabs(ex * nx + ez * nz) < ALONG * std::hypot(ex, ez))) return true; } } return false; };
  const auto run = [&](int s) { std::vector<Pt> l; int v = s; while (v >= 0) { pts[v].used = true; l.push_back(pts[v]); int n = -1; for (int k : pts[v].to) if (!pts[k].used) { n = k; break; } v = n; }
    std::vector<Pt> r; double gone = PIECE; for (size_t i = 0; i < l.size(); i++) { if (i) gone += std::hypot(l[i].x - l[i - 1].x, l[i].z - l[i - 1].z); if (gone >= PIECE || i + 1 == l.size()) { if (i + 1 == l.size() && r.size() > 1 && gone < PIECE / 2) r.pop_back(); r.push_back(l[i]); gone = 0; } } const int N = (int)r.size(); if (N < 3) return;
    for (int k = 0; k < 4; k++) { auto o = r; for (int i = 1; i + 1 < N; i++) { r[i].x = (o[i - 1].x + 2 * o[i].x + o[i + 1].x) / 4; r[i].z = (o[i - 1].z + 2 * o[i].z + o[i + 1].z) / 4; } }
    double most = 0; for (const Pt& a : l) most = std::max(most, a.hi - a.lo); const auto seam = [](const Pt& a) { return std::min(std::fabs(std::remainder(a.x, City::TILE)), std::fabs(std::remainder(a.z, City::TILE))) < .1; }; if (most < (!PALE && (seam(l.front()) || seam(l.back())) ? std::min<double>(WALL_LEAST, SEAM_LEAST) : (double)WALL_LEAST)) return; std::vector<char> ok(N, 1); for (int i = 0; i < N; i++) { auto& a = r[i]; const auto &p = r[std::max(0, i - 1)], &q = r[std::min(N - 1, i + 1)]; const double dx = q.x - p.x, dz = q.z - p.z, L = std::max(1e-6, std::hypot(dx, dz)); a.nx = -dz / L; a.nz = dx / L; double g = 0; round(a.x, a.z, [&](uint32_t c) { g += ((P[c * 3] - a.x) * a.nx + (P[c * 3 + 2] - a.z) * a.nz) * (P[c * 3 + 1] - (a.lo + a.hi) / 2); }); if (g > 0) a.nx = -a.nx, a.nz = -a.nz;      // n: downhill
      round(a.x, a.z, [&](uint32_t c) { const double x = P[c * 3] - a.x, z = P[c * 3 + 2] - a.z, d = x * a.nx + z * a.nz; if (std::fabs(-x * a.nz + z * a.nx) > .5) return; a.down = std::max(a.down, d); a.up = std::max(a.up, -d); }); if (a.up + a.down > WALL_WIDE || a.hi - a.lo < ENDS || crossed(a.x, a.z, a.nx, a.nz)) ok[i] = 0; }
    { auto o = r; const auto over = [&](int i, int R, auto&& f) { double m = -1e18; for (int j = std::max(0, i - R); j <= std::min(N - 1, i + R); j++) m = std::max(m, f(o[j])); return m; }; for (int i = 0; i < N; i++) { r[i].hi = over(i, 2, [](const Pt& p) { return p.hi; }); r[i].lo = -over(i, 1, [](const Pt& p) { return -p.lo; }); r[i].up = over(i, 1, [](const Pt& p) { return p.up; }); r[i].down = over(i, 1, [](const Pt& p) { return p.down; }); }
      o = r; for (int i = 0; i < N; i++) { double s[3] = {0, 0, 0}, n = 0; for (int j = std::max(0, i - 2); j <= std::min(N - 1, i + 2); j++) { s[0] += o[j].hi; s[1] += std::min(o[j].up, .6); s[2] += o[j].down; n++; } r[i].hi = s[0] / n; r[i].up = s[1] / n; r[i].down = s[2] / n; } }
    for (int i = 0; i < N;) { if (!ok[i]) { i++; continue; } int e = i; double len = 0; while (e + 1 < N && ok[e + 1] && std::hypot(r[e + 1].x - r[e].x, r[e + 1].z - r[e].z) < 3 * PIECE) { len += std::hypot(r[e + 1].x - r[e].x, r[e + 1].z - r[e].z); e++; } if (len < RUN_LEAST) { i = e + 1; continue; }
      const auto at = [&](const Pt& a, double d, double y) { return V3{a.x + a.nx * d, y, a.z + a.nz * d}; }; const auto D = [&](const Pt& a) { return a.down + .05; }; WALLED += len;
      for (int k = i; k < e; k++) { const Pt &a = r[k], &b = r[k + 1]; const double ya = a.hi + COPING, yb = b.hi + COPING, ca = ya - COPING_THICK, cb = yb - COPING_THICK; const V3 n{a.nx, 0, a.nz}, m{-a.nx, 0, -a.nz};
        { const V3 q[4] = {at(a, D(a), 0), at(b, D(b), 0), at(b, -BEHIND, 0), at(a, -BEHIND, 0)}; Piece c; for (int j = 0; j < 4; j++) { c.p[j][0] = q[j][0]; c.p[j][1] = q[j][2]; } c.lo = std::min(a.lo, b.lo); c.hi = std::max(a.hi, b.hi); pieces.push_back(c); }
        w.quad({at(a, D(a), a.lo - .5), at(b, D(b), b.lo - .5), at(b, D(b), cb), at(a, D(a), ca)}, n, PALE ? std::array<V2, 4>{V2{200, -.5}, V2{200, -.5}, V2{200, cb - b.lo}, V2{200, ca - a.lo}} : SIDE, body, STONE); w.quad({at(a, D(a) + OVERHANG, ca), at(b, D(b) + OVERHANG, cb), at(b, D(b) + OVERHANG, yb), at(a, D(a) + OVERHANG, ya)}, n, PALE ? TOP : SIDE, cap, STONE);
        w.quad({at(a, D(a), ca), at(b, D(b), cb), at(b, D(b) + OVERHANG, cb), at(a, D(a) + OVERHANG, ca)}, {0, -1, 0}, TOP, body, STONE); w.quad({at(a, -a.up - .08, ya), at(b, -b.up - .08, yb), at(b, D(b) + OVERHANG, yb), at(a, D(a) + OVERHANG, ya)}, {0, 1, 0}, TOP, cap, STONE);
        w.quad({at(b, -b.up - .08, cb - .2), at(a, -a.up - .08, ca - .2), at(a, -a.up - .08, ya), at(b, -b.up - .08, yb)}, m, PALE ? TOP : SIDE, cap, STONE); }
      for (int s : {0, 1}) { const Pt &a = r[s ? e : i], &o = r[s ? e - 1 : i + 1]; const double x = a.x - o.x, z = a.z - o.z, L = std::max(1e-6, std::hypot(x, z)), y = a.hi + COPING; w.quad({at(a, -a.up - .08, a.lo - .5), at(a, D(a), a.lo - .5), at(a, D(a), y), at(a, -a.up - .08, y)}, {x / L, 0, z / L}, PALE ? std::array<V2, 4>{V2{200, -.5}, V2{200, -.5}, V2{200, y - a.lo}, V2{200, y - a.lo}} : SIDE, body, STONE); w.quad({at(a, D(a), y - COPING_THICK), at(a, D(a) + OVERHANG, y - COPING_THICK), at(a, D(a) + OVERHANG, y), at(a, D(a), y)}, {x / L, 0, z / L}, PALE ? TOP : SIDE, cap, STONE); }
      i = e + 1; } };
  for (int i = 0; i < (int)pts.size(); i++) if (!pts[i].used && pts[i].to.size() == 1) run(i);
  for (int i = 0; i < (int)pts.size(); i++) if (!pts[i].used && !pts[i].to.empty()) run(i);
  cutBehind(T, pieces, ground);
  if (!w.indices.empty()) T.push("bankwall:" + T.k, GROUP::base, "cartoonLandmark", std::move(w));
}
}  // namespace bankmend
}  // namespace geo
