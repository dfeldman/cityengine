#pragma once
// bank_edge.hpp — PORT-ONLY, not Paris: a low wall where a paved way runs along a drop, with a rail on it where the drop is deep. Before, the paving ended there in saw teeth (dropSteep takes whole triangles) over a bare bank.
// Runs along the way's own line, not along the torn mesh: the edge is where the ground first falls away beside it. Never where something drawn (wall, railing, house) stands already, nor across another way.
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <vector>
#include "city_state.hpp"
#include "low_walls.hpp"
#include "city_helpers.hpp"
#include "tile_build.hpp"
#include "tune.hpp"
namespace geo {
namespace bankedge {
TUNE(bool, ON, true); TUNE(bool, PARIS, false);
TUNE(double, MIN_DROP, 1.0);   // m the ground must fall within OVER of the edge
TUNE(double, OVER, 1.5);
TUNE(double, LIP, 0.3);        // m below the way's middle where its edge is taken to be
TUNE(double, PIECE, 1.5);      // m of wall drawn at a time
TUNE(double, HIGH, 0.45);      // m of wall over the paving
TUNE(double, THICK, 0.28);
TUNE(double, RAIL_DROP, 2.0);  // m of drop from which a rail stands on the wall
TUNE(double, RAIL, 1.05);      // m over the paving
TUNE(double, CLEAR, 0.7);      // m from anything drawn already
TUNE(int, FEWEST, 3);          // pieces in a run: no lone stumps
// gaps: no piece through what somebody rides, crosses or comes out of
TUNE(bool, GAPS, true);
TUNE(double, GAP_WAY, 0.05);   // m beside a street's carriageway
TUNE(double, GAP_CROSS, 0.6);  // m beside a crosswalk
TUNE(double, GAP_STEPS, 0.4);  // m beside stairs
TUNE(double, LANDING, 2.0);    // m a crosswalk or stairs run on past their ends (kerb cut, landing)
TUNE(double, HOUSE_GAP, 1.5); // m from a building's face: its door or shop front is not walled off, and the house guards the drop itself (doors are made later, with the fronts: unknown here)
TUNE(double, PIER, 0.4); TUNE(double, PIER_UP, 0.1);   // m: the pier at each end of a run
inline thread_local std::vector<std::array<double, 6>> PIECES;   // the same with foot and top, for the bike (low_walls.hpp)
inline thread_local std::vector<std::array<double, 5>> DRAWN;   // the last tile's pieces: middle line, drop (tests/bank_block.cpp)
/** m between two stretches in plan; 0 when they cross */
inline double between(double ax, double az, double bx, double bz, double cx, double cz, double dx, double dz) {
  const auto side = [](double px, double pz, double qx, double qz, double x, double z) { return (qx - px) * (z - pz) - (qz - pz) * (x - px); };
  if (side(ax, az, bx, bz, cx, cz) * side(ax, az, bx, bz, dx, dz) < 0 && side(cx, cz, dx, dz, ax, az) * side(cx, cz, dx, dz, bx, bz) < 0) return 0;
  const auto pt = [](double x, double z, double px, double pz, double qx, double qz) { const double ex = qx - px, ez = qz - pz, u = std::clamp(((x - px) * ex + (z - pz) * ez) / std::max(1e-9, ex * ex + ez * ez), 0., 1.); return std::hypot(px + ex * u - x, pz + ez * u - z); };
  return std::min({pt(ax, az, cx, cz, dx, dz), pt(bx, bz, cx, cz, dx, dz), pt(cx, cz, ax, az, bx, bz), pt(dx, dz, ax, az, bx, bz)});
}
struct At { double x, z, nx, nz, top, out, drop; bool ok; };
struct Lines { std::vector<CityPoint> p; double half; double id; };
inline double away(const std::vector<CityPoint>& p, double x, double z) { double m = 1e18; for (size_t i = 1; i < p.size(); i++) { const double ex = p[i].x - p[i - 1].x, ez = p[i].z - p[i - 1].z, u = std::clamp(((x - p[i - 1].x) * ex + (z - p[i - 1].z) * ez) / std::max(1e-9, ex * ex + ez * ez), 0., 1.); m = std::min(m, std::hypot(p[i - 1].x + ex * u - x, p[i - 1].z + ez * u - z)); } return m; }
inline size_t tile(City& c, TileBuild& T) {
  PIECES.clear(); if (!ON || (!PARIS && profile::isParisLook(*c.profile))) return 0; Terrain& t = *c.terrain; const auto H = [&](double x, double z) { return t.heightAt(x, z); };
  const auto paved = [](const std::string& s) { return s == "asphalt" || s == "concrete" || s == "paving_stones" || s == "paving" || s == "sett" || s == "setts" || s == "brick" || s == "cobblestone"; };
  std::vector<Lines> ways; for (const PackedEdge* e : T.aroundEdges) if (!e->tunnel) ways.push_back({pts2(e->points), e->foot ? e->width / 2 : e->width / 2 + std::max(e->walk, 0.), e->id});
  std::vector<std::vector<At>> runs;
  // one line, one side: `half` the way's half width, `from` where the search starts
  const auto side = [&](const std::vector<CityPoint>& p, double sd, double half, double from, double id, bool inTile) { std::vector<At> run; const auto flush = [&]() { if ((int)run.size() > FEWEST) runs.push_back(run); run.clear(); };
    for (size_t i = 1; i < p.size(); i++) { const double dx = p[i].x - p[i - 1].x, dz = p[i].z - p[i - 1].z, l = std::hypot(dx, dz); if (l < .05) continue; const double nx = -dz / l * sd, nz = dx / l * sd; const int n = std::max(1, (int)std::ceil(l / PIECE));
      for (int j = run.empty() ? 0 : 1; j <= n; j++) { const double x = p[i - 1].x + dx * j / n, z = p[i - 1].z + dz * j / n, h = H(x, z); At a{0, 0, nx, nz, h, 0, 0, false};
        if (!inTile || (std::floor(x / c.TILE) == T.tx && std::floor(z / c.TILE) == T.tz)) for (double d = from; d <= half + .6; d += .15) if (h - H(x + nx * d, z + nz * d) > LIP) { const double e = std::max(from, d - .15), far = H(x + nx * (e + OVER), z + nz * (e + OVER)); a.x = x + nx * e; a.z = z + nz * e; a.top = H(a.x, a.z); a.drop = a.top - far; a.ok = a.drop >= MIN_DROP; break; }
        if (a.ok) for (const Lines& w : ways) if (w.id != id && away(w.p, a.x + nx * .3, a.z + nz * .3) < w.half - .2) { a.ok = false; break; }
        if (a.ok) { a.out = std::min(H(a.x + nx * THICK, a.z + nz * THICK), H(a.x + nx * (THICK + .5), a.z + nz * (THICK + .5))); if (!run.empty() && std::hypot(run.back().x - a.x, run.back().z - a.z) > 2.2 * PIECE) flush(); run.push_back(a); } else flush(); } }
    flush(); };
  for (const PackedEdge* e : T.groundEdges) { if (e->tunnel || e->bridge || e->trench || e->kind == "steps" || e->width <= 0 || !paved(e->surface)) continue; const double half = e->foot ? e->width / 2 : e->width / 2 + std::max(e->walk, .3); for (double sd : {-1., 1.}) side(pts2(e->points), sd, half, e->foot ? half - THICK / 2 : half - .3, e->id, false); }
  if (const auto* l = c.areasIn.find(T.k)) for (const AreaIn& a : *l) { if (a.kind != "paved" || a.ring.size() < 6) continue; double A = 0; std::vector<CityPoint> r; for (size_t i = 0; i < a.ring.size(); i += 2) { const size_t j = (i + 2) % a.ring.size(); A += a.ring[i] * a.ring[j + 1] - a.ring[j] * a.ring[i + 1]; r.push_back({a.ring[i], a.ring[i + 1]}); } r.push_back(r[0]); const double sd = A > 0 ? -1 : 1;      // outward
    std::vector<CityPoint> in; for (size_t i = 1; i < r.size(); i++) { const double dx = r[i].x - r[i - 1].x, dz = r[i].z - r[i - 1].z, L = std::hypot(dx, dz); if (L < .05) continue; const double nx = -dz / L * sd, nz = dx / L * sd; side({{r[i - 1].x - nx, r[i - 1].z - nz}, {r[i].x - nx, r[i].z - nz}}, sd, 1.4, .3, -1, true); } }
  DRAWN.clear(); PIECES.clear(); if (runs.empty()) return 0;
  const auto cell = [](double x, double z) { return ((int64_t)std::floor(x) << 32) ^ (uint32_t)(int)std::floor(z); }; std::unordered_map<int64_t, std::vector<std::array<float, 3>>> stands; for (auto& r : runs) for (auto& a : r) for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) stands[cell(a.x + i, a.z + j)];      // only the places asked about
  for (const TileMesh& m : T.meshes) { if (m.mat == "occluder" || m.mat.find("road:") == 0 || m.name.find("areas") == 0 || m.name.find("markings") == 0 || m.mat.find("water") != std::string::npos) continue; const auto& P = m.b.positions; const auto& I = m.b.indices;
    for (size_t q = 0; q < I.size(); q++) { const uint32_t v = I[q], w = I[q % 3 == 2 ? q - 2 : q + 1]; const double ax = P[v * 3], ay = P[v * 3 + 1], az = P[v * 3 + 2], bx = P[w * 3] - ax, by = P[w * 3 + 1] - ay, bz = P[w * 3 + 2] - az; const int n = std::max(1, (int)std::ceil(std::hypot(bx, bz) / .7)); for (int k = 0; k < n; k++) { const double u = (double)k / n, x = ax + bx * u, z = az + bz * u; if (auto it = stands.find(cell(x, z)); it != stands.end()) it->second.push_back({(float)x, (float)(ay + by * u), (float)z}); } } }
  const auto free = [&](const At& a) { for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (auto it = stands.find(cell(a.x + i, a.z + j)); it != stands.end()) for (auto& s : it->second) if (s[1] > a.top + .1 && s[1] < a.top + 3 && std::hypot(s[0] - a.x, s[2] - a.z) < CLEAR) return false; return true; };
  MeshBuilder w; const double STONE = surfaceTag("concrete"), METAL = surfaceTag("metal"); const V3 body{0.5, 0.485, 0.45}, cap{0.56, 0.545, 0.51}, iron{0.16, 0.17, 0.18}; const std::array<V2, 4> SIDE{V2{380, 0}, V2{380, 0}, V2{380, 3}, V2{380, 3}}, TOP{V2{320, 1}, V2{320, 1}, V2{320, 1}, V2{320, 1}}, UV{V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}; size_t made = 0;
  const auto bar = [&](const At& a, const At& b, double y, double r) { const double k = THICK / 2; const V3 p{a.x + a.nx * k, a.top + y, a.z + a.nz * k}, q{b.x + b.nx * k, b.top + y, b.z + b.nz * k}; const V3 n{a.nx, 0, a.nz}, m{-a.nx, 0, -a.nz}; const auto o = [&](const V3& v, double s, double h) { return V3{v[0] + a.nx * s * r, v[1] + h * r, v[2] + a.nz * s * r}; };
    w.quad({o(p, 1, -1), o(q, 1, -1), o(q, 1, 1), o(p, 1, 1)}, n, UV, iron, METAL); w.quad({o(q, -1, -1), o(p, -1, -1), o(p, -1, 1), o(q, -1, 1)}, m, UV, iron, METAL); w.quad({o(p, -1, 1), o(p, 1, 1), o(q, 1, 1), o(q, -1, 1)}, {0, 1, 0}, UV, iron, METAL); };
  const auto post = [&](const At& a, double ux, double uz) { const double k2 = THICK / 2; for (double s : {-1., 1.}) { const double nx = a.nx * s, nz = a.nz * s, X = a.x + a.nx * k2 + nx * .025, Z = a.z + a.nz * k2 + nz * .025; w.quad({V3{X - ux * s, (a.top + HIGH), Z - uz * s}, V3{X + ux * s, (a.top + HIGH), Z + uz * s}, V3{X + ux * s, a.top + RAIL, Z + uz * s}, V3{X - ux * s, a.top + RAIL, Z - uz * s}}, {nx, 0, nz}, UV, iron, METAL);
            const double wx = ux / .025 * s, wz = uz / .025 * s, Y = a.x + a.nx * k2 + ux * s, W = a.z + a.nz * k2 + uz * s; w.quad({V3{Y + a.nx * .025 * s, (a.top + HIGH), W + a.nz * .025 * s}, V3{Y - a.nx * .025 * s, (a.top + HIGH), W - a.nz * .025 * s}, V3{Y - a.nx * .025 * s, a.top + RAIL, W - a.nz * .025 * s}, V3{Y + a.nx * .025 * s, a.top + RAIL, W + a.nz * .025 * s}}, {wx, 0, wz}, UV, iron, METAL); } };
  // the end of a run: a pier a little wider and higher than the wall, so that neither wall nor rail is cut raw
  const auto pier = [&](const At& a, double dx, double dz) { const double k = THICK / 2, x = a.x + a.nx * k - dx * PIER / 2 + dx * .04, z = a.z + a.nz * k - dz * PIER / 2 + dz * .04, h = PIER / 2, y0 = std::min(a.out, a.top) - .5, y1 = a.top + HIGH + PIER_UP; const auto c = [&](double u, double v, double y) { return V3{x + dx * h * u + a.nx * h * v, y, z + dz * h * u + a.nz * h * v}; };
    for (double q : {-1., 1.}) { w.quad({c(q, -1, y0), c(q, 1, y0), c(q, 1, y1), c(q, -1, y1)}, {dx * q, 0, dz * q}, SIDE, body, STONE); w.quad({c(-1, q, y0), c(1, q, y0), c(1, q, y1), c(-1, q, y1)}, {a.nx * q, 0, a.nz * q}, SIDE, body, STONE); } w.quad({c(-1, -1, y1), c(1, -1, y1), c(1, 1, y1), c(-1, 1, y1)}, {0, 1, 0}, TOP, cap, STONE); };
  struct Keep { std::vector<CityPoint> p; double half; }; std::vector<Keep> keep;
  if (GAPS) for (const PackedEdge* e : T.aroundEdges) { if (e->tunnel || e->bridge || e->width <= 0) continue; auto p = pts2(e->points); if (p.size() < 2) continue; const bool stairs = e->kind == "steps", across = e->crossing;
    if (stairs || across) { const auto on = [](CityPoint a, const CityPoint& b) { const double l = std::max(1e-6, std::hypot(a.x - b.x, a.z - b.z)); return CityPoint{a.x + (a.x - b.x) / l * LANDING, a.z + (a.z - b.z) / l * LANDING}; }; const CityPoint first = on(p[0], p[1]), last = on(p.back(), p[p.size() - 2]); p.insert(p.begin(), first); p.push_back(last); }
    keep.push_back({std::move(p), e->width / 2 + (stairs ? GAP_STEPS : across ? GAP_CROSS : e->foot ? -.03 : GAP_WAY)}); }
  std::vector<std::array<double, 4>> faces;      // building faces of the 3x3 tiles
  if (GAPS) { for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) if (const auto* l = c.buildingsIn.find(City::key(T.tx + i, T.tz + j))) for (const PackedBuilding& b : *l) for (size_t q = 0; q < b.ring.size(); q += 2) { const size_t n = (q + 2) % b.ring.size(); faces.push_back({b.ring[q], b.ring[q + 1], b.ring[n], b.ring[n + 1]}); } }
  const auto shut = [&](const At& a, const At& b) { if (!GAPS) return false; const double k = THICK / 2, ax = a.x + a.nx * k, az = a.z + a.nz * k, bx = b.x + b.nx * k, bz = b.z + b.nz * k;
    for (const Keep& w : keep) for (size_t i = 1; i < w.p.size(); i++) if (between(ax, az, bx, bz, w.p[i - 1].x, w.p[i - 1].z, w.p[i].x, w.p[i].z) < w.half) return true;
    for (const auto& f : faces) if (between(ax, az, bx, bz, f[0], f[1], f[2], f[3]) < HOUSE_GAP) return true;
    return false; };
  for (auto& r : runs) { std::vector<char> ok(r.size()); for (size_t i = 0; i < r.size(); i++) ok[i] = free(r[i]); { std::vector<At> s = r; for (size_t i = 1; i + 1 < r.size(); i++) { s[i].x = (r[i - 1].x + r[i].x * 2 + r[i + 1].x) / 4; s[i].z = (r[i - 1].z + r[i].z * 2 + r[i + 1].z) / 4; } r = s; }
    std::vector<char> go(r.size(), 0); for (size_t i = 0; i + 1 < r.size(); i++) go[i] = ok[i] && ok[i + 1] && !shut(r[i], r[i + 1]);
    for (size_t i = 0; i < r.size();) { if (!go[i]) { i++; continue; } size_t e = i; while (e < r.size() - 1 && go[e]) e++; if ((int)(e - i) < FEWEST) { i = e + 1; continue; }
      const auto end = [&](const At& a, double s, const At& o) { const double x1 = a.x + a.nx * THICK, z1 = a.z + a.nz * THICK, dx = a.x - o.x, dz = a.z - o.z, l = std::max(1e-6, std::hypot(dx, dz)); w.quad({V3{s > 0 ? a.x : x1, a.out - .5, s > 0 ? a.z : z1}, V3{s > 0 ? x1 : a.x, a.out - .5, s > 0 ? z1 : a.z}, V3{s > 0 ? x1 : a.x, a.top + HIGH, s > 0 ? z1 : a.z}, V3{s > 0 ? a.x : x1, a.top + HIGH, s > 0 ? a.z : z1}}, {dx / l, 0, dz / l}, SIDE, body, STONE); };
      end(r[i], 1, r[i + 1]); end(r[e], -1, r[e - 1]); if (PIER > 0) for (int q : {0, 1}) { const At &a = r[q ? e : i], &o = r[q ? e - 1 : i + 1]; const double x = a.x - o.x, z = a.z - o.z, l = std::max(1e-6, std::hypot(x, z)); pier(a, x / l, z / l); }
      for (size_t k = i; k < e; k++) { const At &a = r[k], &b = r[k + 1]; DRAWN.push_back({a.x + a.nx * THICK / 2, a.z + a.nz * THICK / 2, b.x + b.nx * THICK / 2, b.z + b.nz * THICK / 2, std::max(a.drop, b.drop)}); { const auto& d = DRAWN.back(); PIECES.push_back({d[0], d[1], d[2], d[3], std::min(a.out, b.out), std::max(a.top, b.top) + (d[4] >= RAIL_DROP ? RAIL : HIGH)}); } const double ax = a.x + a.nx * THICK, az = a.z + a.nz * THICK, bx = b.x + b.nx * THICK, bz = b.z + b.nz * THICK, ya = a.top + HIGH, yb = b.top + HIGH; made++;
        w.quad({V3{ax, a.out - .5, az}, V3{bx, b.out - .5, bz}, V3{bx, yb, bz}, V3{ax, ya, az}}, {a.nx, 0, a.nz}, SIDE, body, STONE); w.quad({V3{b.x, b.top - .5, b.z}, V3{a.x, a.top - .5, a.z}, V3{a.x, ya, a.z}, V3{b.x, yb, b.z}}, {-a.nx, 0, -a.nz}, SIDE, body, STONE);
        w.quad({V3{a.x, ya, a.z}, V3{ax, ya, az}, V3{bx, yb, bz}, V3{b.x, yb, b.z}}, {0, 1, 0}, TOP, cap, STONE);
        if (std::max(a.drop, b.drop) >= RAIL_DROP) { bar(a, b, RAIL, .025); bar(a, b, (RAIL + HIGH) / 2, .015); At p = a, q = a; const double l = std::max(1e-6, std::hypot(b.x - a.x, b.z - a.z)), ux = (b.x - a.x) / l * .025, uz = (b.z - a.z) / l * .025; p.x -= ux; p.z -= uz; q.x += ux; q.z += uz; bar(p, q, (RAIL + HIGH) / 2, (RAIL - HIGH) / 2 > .1 ? .025 : .02);
          post(a, ux, uz); if (k + 1 == e || std::max(b.drop, r[k + 2].drop) < RAIL_DROP) post(b, ux, uz); } }
      i = e + 1; } }
  if (made) T.push("bankedge:" + T.k, GROUP::base, "cartoonLandmark", std::move(w)); return made;
}
}  // namespace bankedge
}  // namespace geo
