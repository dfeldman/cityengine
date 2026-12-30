#pragma once
// sea_rim.hpp — PORT-ONLY, San Francisco (24 December). The seaward edge of the promenade, one line from Lincoln Way to the Cliff House: O'Shaughnessy's seawall with its stairs along Ocean Beach, a low wall over the cliff north of it.
// The paving used to run past that edge and hang down the bank (up to 3 m in 3), so its rim was torn. clip(): paving ends at the line and is level up to it. wall(): one wall from the line down into the sand, stairs in the bays the map has every 45 m.
// smooth(): the bare ground's normals follow the slope where it is steep, so that the shader's bank has no triangles in it (road-material.gdshaderinc, cliff > 1.5).
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "tile_build.hpp"
#include "city_state.hpp"
#include "city_helpers.hpp"
#include "terrain.hpp"
#include "tune.hpp"
namespace geo {
namespace searim {
TUNE(bool, ON, true); TUNE(bool, SMOOTH, true);
TUNE(double, REACH, 16);       // m seaward of the line in which paving is taken away
TUNE(double, LIFT, 0.12);      // m the paving is raised at most: the wheel stands on the ground below it
TUNE(double, LEVEL, 2.5);      // m inland of it that are held level
TUNE(double, THICK, 0.5); TUNE(double, HIGH, 0.5);   // the parapet: a wall to sit on
TUNE(double, STEP, 4); TUNE(double, RAMP_L, 9);   // m a piece of wall; m a ramp goes out over the sand
TUNE(double, STAIR_W, 4.0); TUNE(double, TREAD, 0.42); TUNE(double, RISE, 0.17);
TUNE(double, COAST_X, -8690); TUNE(double, COAST_Z0, -3150); TUNE(double, COAST_Z1, -300); TUNE(double, COAST_D, 4);   // the cliffs of the ocean side: the slope is read over 8 m, so sand, scrub and rock do not change at every facet
TUNE(double, BANK_A, 0.35); TUNE(double, BANK_B, 0.60);   // the grade over which the normals come in
// z, x of the paving's edge (tests/rim_rows.cpp, every 5 m, the bays and landings left out), north along the coast
inline constexpr double LINE[][2] = {{-3163, -8679.8}, {-2793, -8716.1}, {-2573, -8737.4}, {-2523, -8738.6}, {-2483, -8732.1}, {-2403, -8738.6}, {-2223, -8756.1}, {-1918, -8785.6}, {-1863, -8791.6}, {-1843, -8796.2}, {-1833, -8800.1}, {-1818, -8809.5}, {-1803, -8821.6}, {-1773, -8849.2}, {-1733, -8879.5}, {-1708, -8904.6}, {-1683, -8927.4}, {-1658, -8959.0}, {-1643, -8971.9}};
inline constexpr int N = sizeof(LINE) / sizeof(LINE[0]);
// the stairwells as the map has them (tests/rim_gaps.cpp), z
inline constexpr double STAIRS[] = {-3095, -3050, -3005, -2960, -2912, -2867, -2821, -2776, -2730, -2685, -2639, -2594, -2546, -2456, -2358, -2312, -2266, -2215, -2175, -2136, -2090, -2045, -1999, -1908, -1874};
// openings one rides through: z, half the width, 1 with a ramp of concrete down to the sand: Lincoln Way, the Esplanade's loop on the beach (twice), Fulton St, Balboa St; then the dirt trail by the Cliff House (twice)
struct Opening { double z, half; bool ramp; }; inline constexpr Opening OPEN[] = {{-3135, 3, true}, {-2557, 3.5, true}, {-2527, 3, true}, {-2409, 3, true}, {-1953, 3, true}, {-1694, 2.5, false}, {-1670, 2.5, false}};
inline constexpr double KEEP[][2] = {{-2561.5, -2523}, {-1698, -1666}};   // z, where a path's own paving goes on seaward of the line
inline bool ridden(double z, double more = 0) { for (const Opening& o : OPEN) if (std::fabs(z - o.z) < o.half + more) return true; return false; }
inline bool kept(double z) { for (auto& k : KEEP) if (z > k[0] && z < k[1]) return true; return false; }
inline bool near(double x0, double z0, double x1, double z1) { return ON && x0 < -8660 && z0 < LINE[N - 1][0] && z1 > LINE[0][0] && x1 > -9000; }
struct At { double x, nx, nz; };   // the line at z, and which way the sea is
inline At at(double z) { int i = 0; while (i < N - 2 && z > LINE[i + 1][0]) i++; const double dz = LINE[i + 1][0] - LINE[i][0], dx = LINE[i + 1][1] - LINE[i][1], l = std::hypot(dx, dz); return {LINE[i][1] + dx * (z - LINE[i][0]) / dz + .6, -dz / l, dx / l}; }
inline bool along(double z) { return z > LINE[0][0] && z < LINE[N - 1][0]; }
inline double inland(double x, double z) { const At a = at(z); return (a.x - x) * a.nx; }   // m from the line, inland positive
inline double height(Terrain& t, double z) { std::array<double, 7> h; for (int k = 0; k < 7; k++) { const double w = z + (k - 3) * 2.; const At a = at(w); h[k] = std::max(t.heightAt(a.x - a.nx * 1.6, w - a.nz * 1.6), t.heightAt(a.x - a.nx * 2.6, w - a.nz * 2.6)); } std::sort(h.begin(), h.end()); return (h[2] + h[3] + h[4]) / 3; }
/** paving ends at the line, level behind it */
inline void clip(MeshBuilder& m, Terrain& t) {
  if (!ON) return; auto& P = m.positions; const size_t V = P.size() / 3; std::vector<double> d(V, 1e9); bool any = false;
  for (size_t v = 0; v < V; v++) { const double x = P[v * 3], z = P[v * 3 + 2]; if (!along(z) || x > -8660 || x < -9000) continue; const double q = inland(x, z); if (q < -REACH || (q < 0 && kept(z))) continue; d[v] = q; any |= q < LEVEL; } if (!any) return;
  const std::vector<uint32_t> I = m.indices; m.indices.clear();
  const auto mix = [&](uint32_t a, uint32_t b) { const double u = d[a] / (d[a] - d[b]); const uint32_t n = (uint32_t)(P.size() / 3); const auto put = [&](std::vector<double>& q, int K) { for (int k = 0; k < K; k++) { const double x = q[a * K + k] + (q[b * K + k] - q[a * K + k]) * u; q.push_back(x); } }; put(P, 3); put(m.normals, 3); put(m.uvs, 2); put(m.colors, 4); d.push_back(0); return n; };
  for (size_t i = 0; i + 2 < I.size(); i += 3) { const uint32_t v[3] = {I[i], I[i + 1], I[i + 2]}; const int n = (d[v[0]] < 0) + (d[v[1]] < 0) + (d[v[2]] < 0); if (!n) { m.indices.insert(m.indices.end(), v, v + 3); continue; } if (n == 3) continue; bool far = false; for (uint32_t w : v) far |= d[w] > 1e8; if (far) continue;
    std::vector<uint32_t> p; for (int q = 0; q < 3; q++) { const uint32_t a = v[q], b = v[(q + 1) % 3]; if (d[a] >= 0) p.push_back(a); if ((d[a] < 0) != (d[b] < 0)) p.push_back(mix(a, b)); } for (size_t k = 1; k + 1 < p.size(); k++) m.indices.insert(m.indices.end(), {p[0], p[k], p[k + 1]}); }
  for (size_t v = 0; v < P.size() / 3; v++) if (d[v] >= 0 && d[v] < LEVEL) { const double h = height(t, P[v * 3 + 2]) + .03; if (h - P[v * 3 + 1] < 3) P[v * 3 + 1] = std::max(P[v * 3 + 1], std::min(h, P[v * 3 + 1] + LIFT)); }
}
/** the bike's pieces of the older low walls (bank_edge.hpp) near the line go too: their meshes are gone, and nothing unseen may hold him */
inline void loosen(std::vector<std::array<double, 6>>& pieces) { if (ON) pieces.erase(std::remove_if(pieces.begin(), pieces.end(), [](const std::array<double, 6>& p) { const double x = (p[0] + p[2]) / 2, z = (p[1] + p[3]) / 2; return x < -8660 && x > -9000 && along(z) && std::fabs(inland(x, z)) < 8; }), pieces.end()); }
/** the wall and its stairs; the older low walls and bank walls near the line go */
inline void wall(TileBuild& T, Terrain& t, double TILE) {
  const double x0 = T.tx * TILE, z0 = T.tz * TILE; if (!near(x0, z0, x0 + TILE, z0 + TILE)) return;
  for (auto& m : T.meshes) if (m.name.rfind("bankedge:", 0) == 0 || m.name.rfind("bankwall:", 0) == 0) { const std::vector<uint32_t> I = m.b.indices; m.b.indices.clear(); for (size_t i = 0; i + 2 < I.size(); i += 3) { double x = 0, z = 0; for (int q = 0; q < 3; q++) { x += m.b.positions[I[i + q] * 3] / 3; z += m.b.positions[I[i + q] * 3 + 2] / 3; } const double d = along(z) ? inland(x, z) : 99; if (d < -14 || d > 4) m.b.indices.insert(m.b.indices.end(), &I[i], &I[i] + 3); } }
  MeshBuilder w; const double STONE = surfaceTag("concrete"); const V3 body{.5, .485, .45}, cap{.56, .545, .51}; const std::array<V2, 4> SIDE{V2{380, 0}, V2{380, 0}, V2{380, 3}, V2{380, 3}}, TOP{V2{320, 1}, V2{320, 1}, V2{320, 1}, V2{320, 1}};
  const auto pt = [&](double z, double out, double y) { const At a = at(z); return V3{a.x + a.nx * out, y, z + a.nz * out}; };
  const auto run = [&](double a, double b, double o0, double o1, double ya, double yb, double la, double lb, const V3& tint, bool lid = true, bool endA = true, bool endB = true) {   // a stretch from z a to b, from o0 to o1 m seaward, its top ya..yb, its foot la..lb
    const At q = at((a + b) / 2); const V3 sea{q.nx, 0, q.nz}, land{-q.nx, 0, -q.nz}, up{0, 1, 0}, s{q.nz, 0, -q.nx}, r{-q.nz, 0, q.nx};
    w.quad({pt(a, o1, la), pt(b, o1, lb), pt(b, o1, yb), pt(a, o1, ya)}, sea, SIDE, tint, STONE); w.quad({pt(b, o0, lb), pt(a, o0, la), pt(a, o0, ya), pt(b, o0, yb)}, land, SIDE, tint, STONE); if (lid) w.quad({pt(a, o1, ya), pt(b, o1, yb), pt(b, o0, yb), pt(a, o0, ya)}, up, TOP, tint, STONE);
    const V3 e = s[2] < 0 ? s : r, f = s[2] < 0 ? r : s; if (endA) w.quad({pt(a, o0, la), pt(a, o1, la), pt(a, o1, ya), pt(a, o0, ya)}, e, SIDE, tint, STONE); if (endB) w.quad({pt(b, o1, lb), pt(b, o0, lb), pt(b, o0, yb), pt(b, o1, yb)}, f, SIDE, tint, STONE); };
  std::vector<double> cut; const double from = std::max(z0, LINE[0][0]), to = std::min(z0 + TILE, LINE[N - 1][0]); for (double z = from; z < to - .01; z = std::min(to, (std::floor(z / STEP + 1e-6) + 1) * STEP)) cut.push_back(z); cut.push_back(to);
  for (double s : STAIRS) for (double k : {-1., 1.}) { const double z = s + k * STAIR_W / 2; if (z > from && z < to) cut.push_back(z); } for (const Opening& o : OPEN) for (double k : {-1., 1.}) { const double z = o.z + k * o.half; if (z > from && z < to) cut.push_back(z); }
  const auto mine = [&](double z) { return std::floor(at(z).x / TILE) == T.tx; };   // one tile draws a piece, not both columns the line touches
  const auto gap = [&](double z) { bool g = ridden(z) || !along(z); for (double s : STAIRS) g |= std::fabs(z - s) < STAIR_W / 2; return g; }; std::sort(cut.begin(), cut.end());
  const auto foot = [&](double z) { double lo = 1e9; for (double o : {0., 1., 2.}) { const V3 p = pt(z, THICK + o, 0); lo = std::min(lo, t.heightAt(p[0], p[2])); } return lo - .8; };
  for (size_t i = 0; i + 1 < cut.size(); i++) { const double a = cut[i], b = cut[i + 1]; if (b - a < .02) continue; if (!mine((a + b) / 2) || ridden((a + b) / 2)) continue; bool open = false; for (double s : STAIRS) open |= std::fabs((a + b) / 2 - s) < STAIR_W / 2; const double ha = height(t, a), hb = height(t, b); if (open) { run(a, b, 0, THICK, ha + .03, hb + .03, foot(a), foot(b), body); continue; }
    run(a, b, 0, THICK, ha + HIGH - .12, hb + HIGH - .12, foot(a), foot(b), body, false, gap(a - .05), gap(b + .05)); run(a, b, -.06, THICK + .06, ha + HIGH, hb + HIGH, ha + HIGH - .12, hb + HIGH - .12, cap, true, gap(a - .05), gap(b + .05)); }
  for (double s : STAIRS) { if (s < z0 || s >= z0 + TILE || !mine(s)) continue; const double a = s - STAIR_W / 2, b = s + STAIR_W / 2, h = height(t, s) + .03; int k = 1; for (; k < 30; k++) { const V3 p = pt(s, THICK + k * TREAD, 0); const double y = h - k * RISE; if (y < t.heightAt(p[0], p[2]) - .1) break; run(a, b, THICK + (k - 1) * TREAD, THICK + k * TREAD, y, y, y - 2.5, y - 2.5, body); }
    const double y1 = h - (k - 1) * RISE, L = THICK + (k - 1) * TREAD; if (k > 1) for (double c : {a - .3, b}) run(c, c + .3, THICK, L, h - RISE * .5, h - RISE * .5, y1 - 1.5, y1 - 1.5, cap); }
  for (const Opening& o : OPEN) { if (!o.ramp || o.z < z0 || o.z >= z0 + TILE || !mine(o.z)) continue; const double a = o.z - o.half, b = o.z + o.half; constexpr int C = 4;   // the ramp lies on the ground the wheel rolls on, from the pavement's height
    const auto y = [&](double z, double out) { const V3 p = pt(z, out, 0); const double g = t.heightAt(p[0], p[2]) + .05, u = std::clamp(out / 2.5, 0., 1.), v = std::clamp((out - RAMP_L + 1.5) / 1.5, 0., 1.); return g + std::max(0., height(t, z) + .03 - g) * (1 - u * u * (3 - 2 * u)) - .12 * v; };
    const auto q3 = [&](double z, double out) { return pt(z, out, y(z, out)); }; const auto low = [](V3 p) { p[1] -= .6; return p; }; const At q = at(o.z); const V3 s{q.nz, 0, -q.nx}, r{-q.nz, 0, q.nx};
    for (double u = -.3; u < RAMP_L - .01; u += 1.0) { const double v = std::min(RAMP_L, u + 1.0); for (int k = 0; k < C; k++) { const double m = a + (b - a) * k / C, n = a + (b - a) * (k + 1) / C; w.quad({q3(m, v), q3(n, v), q3(n, u), q3(m, u)}, V3{0, 1, 0}, TOP, cap, STONE); }
      w.quad({low(q3(a, u)), low(q3(a, v)), q3(a, v), q3(a, u)}, s[2] < 0 ? s : r, SIDE, cap, STONE); w.quad({low(q3(b, v)), low(q3(b, u)), q3(b, u), q3(b, v)}, s[2] < 0 ? r : s, SIDE, cap, STONE); } }
  if (!w.indices.empty()) T.push("searim:" + T.k, GROUP::base, "cartoonLandmark", std::move(w));
}
/** the bare ground's normals where it is steep */
inline void smooth(TileBuild& T, const std::string& name, Terrain& t) {
  if (!SMOOTH) return; for (auto& m : T.meshes) if (m.name == name) for (size_t v = 0; v * 3 + 2 < m.b.positions.size() && v * 3 + 2 < m.b.normals.size(); v++) { const double x = m.b.positions[v * 3], z = m.b.positions[v * 3 + 2], D = x < COAST_X && z > COAST_Z0 && z < COAST_Z1 ? COAST_D : 1.6, gx = (t.heightAt(x + D, z) - t.heightAt(x - D, z)) / (2 * D), gz = (t.heightAt(x, z + D) - t.heightAt(x, z - D)) / (2 * D), g = std::hypot(gx, gz); double u = D > 1.6 ? 1. : std::clamp((g - BANK_A) / (BANK_B - BANK_A), 0., 1.); if (u <= 0) continue; u = u * u * (3 - 2 * u); const double nx = -gx * u, nz = -gz * u, l = std::sqrt(1 + nx * nx + nz * nz); m.b.normals[v * 3] = nx / l; m.b.normals[v * 3 + 1] = 1 / l; m.b.normals[v * 3 + 2] = nz / l; }
}
}  // namespace searim
}  // namespace geo
