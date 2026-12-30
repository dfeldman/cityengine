// bore_cut.hpp: the mouths of the street tunnels (tunnels.hpp) as holes in the ground. The hill's surface runs through a tube's first metres between its floor and its vault, a sheet of grass across the way; the old renderer
// painted the tube over it (depth-cleared groups), the traced one draws what is there. What of the ground lies inside the tube is taken out, cut to `CELL` along the tube's outline. Run after the layers are fitted (ground_conform.hpp).
#pragma once
#include <functional>
#include "tune.hpp"
#include "city_roads.hpp"
#include "tile_build.hpp"
#include "tunnels.hpp"
#include "tunnel_portals.hpp"

namespace geo {
namespace borecut {
TUNE(bool, ON, true); TUNE(double, CELL, 0.3); TUNE(double, OUT, 0.4); TUNE(double, BELOW, 0.12); TUNE(double, OVER, 0.1);   // (metres: how fine the edge, how far before the mouth, from how far under the floor, how far into the vault)
struct Bore { std::vector<tunnels::Pt> line; std::vector<double> cum, ys; tunnels::Section s; double least = 0; double x0, z0, x1, z1; bool mouth[2] = {true, true}; };
/** the tubes round a tile. Those that fork have none (Tunnels::rebuild), nor a hole */
inline std::vector<Bore> around(const std::map<double, PackedEdge>& bores, double tx, double tz, double T, const Profile& of) {
  std::vector<const PackedEdge*> edges; for (auto& q : bores) edges.push_back(&q.second); if (edges.empty()) return {};
  const auto styles = portals::stylesOf(of.places<places::TunnelStyles>()); std::map<double, int> ends; std::set<double> seen; std::vector<Bore> out;
  for (const PackedEdge* e : edges) if (e->bore && !e->foot && seen.insert(e->id).second) { ends[e->a]++; ends[e->b]++; } seen.clear();
  // the tube of a chain of edges is as wide and as high as its widest and highest piece (Tunnels::rebuild): the hole is the same
  std::map<double, double> up; const std::function<double(double)> root = [&](double n) { auto q = up.find(n); if (q == up.end() || q->second == n) return n; return q->second = root(q->second); };
  for (const PackedEdge* e : edges) if (e->bore && !e->foot) { up.emplace(e->a, e->a); up.emplace(e->b, e->b); up[root(e->a)] = root(e->b); }
  struct Wide { double width = 0, walk = 0, least = 0; }; std::map<double, Wide> wide; for (const PackedEdge* e : edges) if (e->bore && !e->foot) { Wide& w = wide[root(e->a)]; w.width = std::max(w.width, e->width); w.walk = std::max(w.walk, e->walk); w.least = std::max(w.least, tunnels::leastClear(*e)); }
  for (const PackedEdge* e : edges) { if (!e->bore || e->foot || !e->heights || !seen.insert(e->id).second || ends[e->a] > 2 || ends[e->b] > 2) continue; Bore b; b.line = unpackPoints(e->points); b.ys = *e->heights; if (b.line.size() < 2 || b.ys.size() != b.line.size()) continue;
    const std::string name = e->name ? *e->name : ""; tunnels::TunnelStyle st; if (auto s = styles.find(name + "#" + jsNumberToString(e->layer.value_or(0))); s != styles.end()) st = s->second; else if (auto s2 = styles.find(name); s2 != styles.end()) st = s2->second;
    const Wide& all = wide[root(e->a)]; b.s = tunnels::sectionFor(st, all.width / 2, std::min(1.8, all.walk)); b.least = all.least;
    for (int w = 0; w < 2; w++) { const size_t i = w ? b.line.size() - 1 : 0, j = w ? i - 1 : 1; if (ends[w ? e->b : e->a] > 1) { b.mouth[w] = false; continue; } const double L = std::hypot(b.line[i].x - b.line[j].x, b.line[i].z - b.line[j].z); if (L > 0) { b.line[i].x += (b.line[i].x - b.line[j].x) / L * OUT; b.line[i].z += (b.line[i].z - b.line[j].z) / L * OUT; } }
    b.cum = {0}; b.x0 = b.z0 = 1e9; b.x1 = b.z1 = -1e9; for (size_t i = 0; i < b.line.size(); i++) { const auto& p = b.line[i]; if (i) b.cum.push_back(b.cum.back() + std::hypot(p.x - b.line[i - 1].x, p.z - b.line[i - 1].z)); b.x0 = std::min(b.x0, p.x - b.s.half); b.x1 = std::max(b.x1, p.x + b.s.half); b.z0 = std::min(b.z0, p.z - b.s.half); b.z1 = std::max(b.z1, p.z + b.s.half); }
    if (b.x1 > tx - 40 && b.x0 < tx + T + 40 && b.z1 > tz - 40 && b.z0 < tz + T + 40) out.push_back(std::move(b)); }   // (a tile's streets and squares reach over its edge)
  return out;
}
/** in the tube: `low` = from how far over its floor */
inline bool inside(const Bore& b, double x, double y, double z, double low) {
  const auto n = tunnels::nearest(b.line, b.cum, {x, z}); if (n.off > b.s.half) return false; const size_t last = b.line.size() - 1; for (int w = 0; w < 2; w++) { if (!b.mouth[w]) continue; const auto &p = b.line[w ? last : 0], &q = b.line[w ? last - 1 : 1]; if ((x - p.x) * (p.x - q.x) + (z - p.z) * (p.z - q.z) > 0) return false; }   // (past its end)
  const double h = y - tunnels::interp(b.cum, b.ys, n.along); if (h < low) return false; double top = 0; for (double o : {n.off, -n.off}) if (auto t = b.s.top(o)) top = std::max(top, *t); if (top == 0) top = b.s.crown;
  // further in than the mouth the vault keeps under its lid (tunnels.hpp room): only ground too low to be a lid is in the way, and the street above stays whole
  const double L = b.cum.back(); if (!(b.mouth[0] && n.along < tunnels::MOUTH_LEN) && !(b.mouth[1] && n.along > L - tunnels::MOUTH_LEN)) top = std::min(top, b.least - OVER);
  return h < top + OVER;
}
/** @return triangles taken out or cut */
inline size_t mesh(MeshBuilder& m, const std::vector<Bore>& bores, double low) {
  const size_t nv = m.positions.size() / 3; const bool uv = m.uvs.size() == nv * 2, col = m.colors.size() == nv * 4, uv2 = !m.uvs2.empty(), nor = m.normals.size() == nv * 3; std::vector<uint32_t> out; size_t cut = 0; out.reserve(m.indices.size());
  const auto P = [&](uint32_t v, int k) { return m.positions[v * 3 + k]; };
  const auto half = [&](uint32_t a, uint32_t b) { const uint32_t n = (uint32_t)(m.positions.size() / 3); const auto mid = [&](std::vector<double>& v, int k) { for (int i = 0; i < k; i++) { const double q = (v[a * k + i] + v[b * k + i]) / 2; v.push_back(q); } }; mid(m.positions, 3); if (nor) mid(m.normals, 3); if (uv) mid(m.uvs, 2); if (col) mid(m.colors, 4); if (uv2) mid(m.uvs2, 2); return n; };
  struct T3 { uint32_t a, b, c; };
  for (size_t i = 0; i + 2 < m.indices.size(); i += 3) { std::vector<T3> todo{{(uint32_t)m.indices[i], (uint32_t)m.indices[i + 1], (uint32_t)m.indices[i + 2]}}; const T3 t0 = todo[0]; double x0 = std::min({P(t0.a, 0), P(t0.b, 0), P(t0.c, 0)}), x1 = std::max({P(t0.a, 0), P(t0.b, 0), P(t0.c, 0)}), z0 = std::min({P(t0.a, 2), P(t0.b, 2), P(t0.c, 2)}), z1 = std::max({P(t0.a, 2), P(t0.b, 2), P(t0.c, 2)});
    std::vector<const Bore*> by; for (auto& b : bores) if (x0 < b.x1 && x1 > b.x0 && z0 < b.z1 && z1 > b.z0) by.push_back(&b); if (by.empty()) { out.insert(out.end(), {t0.a, t0.b, t0.c}); continue; }
    std::vector<uint32_t> kept; bool any = false; const auto in = [&](double x, double y, double z) { for (auto* b : by) if (inside(*b, x, y, z, low)) return true; return false; };
    while (!todo.empty()) { const T3 t = todo.back(); todo.pop_back(); const auto far = [&](uint32_t u, uint32_t v) { return std::hypot(P(u, 0) - P(v, 0), P(u, 1) - P(v, 1), P(u, 2) - P(v, 2)); }; const double l[3] = {far(t.a, t.b), far(t.b, t.c), far(t.c, t.a)};   // (with the height: a wall cut only along its foot leaves slats)
      const int k = l[0] >= l[1] && l[0] >= l[2] ? 0 : l[1] >= l[2] ? 1 : 2; const double most = l[k];
      double cx = (P(t.a, 0) + P(t.b, 0) + P(t.c, 0)) / 3, cy = (P(t.a, 1) + P(t.b, 1) + P(t.c, 1)) / 3, cz = (P(t.a, 2) + P(t.b, 2) + P(t.c, 2)) / 3; if (most <= CELL) { if (in(cx, cy, cz)) any = true; else kept.insert(kept.end(), {t.a, t.b, t.c}); continue; }
      bool near = false; for (auto* b : by) near |= tunnels::nearest(b->line, b->cum, {cx, cz}).off < b->s.half + most; if (!near) { kept.insert(kept.end(), {t.a, t.b, t.c}); continue; }
      const int pts = 1 + (int)in(P(t.a, 0), P(t.a, 1), P(t.a, 2)) + (int)in(P(t.b, 0), P(t.b, 1), P(t.b, 2)) + (int)in(P(t.c, 0), P(t.c, 1), P(t.c, 2)) + (int)in(cx, cy, cz) - 1; if (most < 2 && (pts == 0 || pts == 4)) { if (pts) any = true; else kept.insert(kept.end(), {t.a, t.b, t.c}); continue; }
      if (k == 0) { const uint32_t n = half(t.a, t.b); todo.push_back({t.a, n, t.c}); todo.push_back({n, t.b, t.c}); } else if (k == 1) { const uint32_t n = half(t.b, t.c); todo.push_back({t.a, t.b, n}); todo.push_back({t.a, n, t.c}); } else { const uint32_t n = half(t.c, t.a); todo.push_back({t.a, t.b, n}); todo.push_back({n, t.b, t.c}); } }
    if (!any) out.insert(out.end(), {t0.a, t0.b, t0.c}); else { out.insert(out.end(), kept.begin(), kept.end()); cut++; } }
  if (cut) m.indices.assign(out.begin(), out.end()); return cut;
}
/** the same for a mesh that belongs to no tile (a landmark): the tubes round its own box. @return triangles taken out or cut */
inline size_t model(MeshBuilder& m, const std::map<double, PackedEdge>& seen, const Profile& of) {
  if (!ON || seen.empty() || m.indices.empty()) return 0; double x0 = 1e18, z0 = 1e18, x1 = -1e18, z1 = -1e18;
  for (size_t i = 0; i + 2 < m.positions.size(); i += 3) { x0 = std::min(x0, m.positions[i]); x1 = std::max(x1, m.positions[i]); z0 = std::min(z0, m.positions[i + 2]); z1 = std::max(z1, m.positions[i + 2]); }
  const auto bores = around(seen, x0, z0, std::max(x1 - x0, z1 - z0), of); return bores.empty() ? 0 : mesh(m, bores, -BELOW);
}
}  // namespace borecut
}  // namespace geo
