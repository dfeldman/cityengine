// underpass.hpp: where a street runs beneath a deck, and the lamps that burn there day and night (port only). `Spot`: one stretch of a street under one roof. From the streets' own levels alone, so a hand-built bridge
// (which is a model, not a deck of ours) counts as well. The lamps' light goes to the lamp book, always lit; their glass is a small mesh of its own.
#pragma once
#include "tune.hpp"
#include "city_roads.hpp"
#include "lamp_glow.hpp"

namespace geo {
namespace underpass {
TUNE(bool, ON, true); TUNE(double, CLEAR, 2.9); TUNE(double, HIGH, 16); TUNE(double, LEAST_RUN, 5); TUNE(double, EVERY, 6.5); TUNE(double, SLAB, 1.35);   // metres: head room of a passage, the highest deck that still makes one, its shortest length, a lamp every, the lamp's glass under the deck's surface
TUNE(double, LAMP_HANG_MOST, 6.2); TUNE(double, LAMP_R, 0.11); TUNE(float, POWER, 1.0f); TUNE(double, WALK_LEAST, 2.0);
inline const std::array<V2, 4> UVQ_ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
struct Spot { double x, z, y, top, len, ux, uz, half; std::string over, under; bool foot; };
struct Deck { std::vector<XZ> p; std::vector<double> h; double half, x0, z0, x1, z1; const PackedEdge* e; };
inline std::vector<Deck> decksRound(City& c, int tx, int tz) {
  std::vector<Deck> out; for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto* l = c.edgesIn.find(City::key(tx + dx, tz + dz))) for (const PackedEdge& e : *l) { if (!e.heights || !(e.bridge || c.raisedIds.has(e.id)) || (e.foot && e.width < WALK_LEAST)) continue;
    Deck d; d.p = unpackPoints(e.points); d.h = *e.heights; d.half = e.width / 2 + (e.foot ? 0 : jsMax(0.6, e.walk)); d.e = &e; d.x0 = d.z0 = 1e18; d.x1 = d.z1 = -1e18; for (auto& q : d.p) { d.x0 = std::min(d.x0, q.x - d.half); d.x1 = std::max(d.x1, q.x + d.half); d.z0 = std::min(d.z0, q.z - d.half); d.z1 = std::max(d.z1, q.z + d.half); } out.push_back(std::move(d)); }
  return out;
}
/** the lowest deck over a place, NAN: open sky */
inline double roofAt(const std::vector<Deck>& ds, double x, double z, double y, const PackedEdge* self, const PackedEdge** which = nullptr) {
  double best = NAN; for (auto& d : ds) { if (d.e == self || x < d.x0 || x > d.x1 || z < d.z0 || z > d.z1) continue; for (size_t i = 1; i < d.p.size(); i++) { const double dx = d.p[i].x - d.p[i - 1].x, dz = d.p[i].z - d.p[i - 1].z, l2 = dx * dx + dz * dz; if (l2 <= 0) continue; const double t = ((x - d.p[i - 1].x) * dx + (z - d.p[i - 1].z) * dz) / l2; if (t < 0 || t > 1 || std::hypot(x - d.p[i - 1].x - dx * t, z - d.p[i - 1].z - dz * t) > d.half) continue; const double h = d.h[i - 1] + (d.h[i] - d.h[i - 1]) * t; if (h - y < CLEAR + 0.9 || h - y > HIGH) continue; if (!(h >= best)) { best = h; if (which) *which = d.e; } } }
  return best;
}
/** the tile's own passages: a street is the tile's that holds its first point, as everywhere */
inline std::vector<Spot> spots(City& c, int tx, int tz) {
  std::vector<Spot> out; const auto* own = c.edgesIn.find(City::key(tx, tz)); if (!own) return out; const auto ds = decksRound(c, tx, tz); if (ds.empty()) return out;
  for (const PackedEdge& e : *own) { if (!e.heights || e.kind == "steps" || (e.foot && e.width < WALK_LEAST) || e.crossing) continue; const auto pts = pts2(e.points); std::vector<ProfPt> pp; double len = 0; for (size_t i = 0; i < pts.size(); i++) { pp.push_back({pts[i].x, pts[i].z}); if (i) len += std::hypot(pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z); }
    double from = -1, top = 1e9; const PackedEdge* w = nullptr; const auto close = [&](double to) { if (from >= 0 && to - from >= LEAST_RUN) { const LinePoint m = alongLine(pts, (from + to) / 2); out.push_back({m.x, m.z, profileAt(pp, &*e.heights, (from + to) / 2).y, top, to - from, m.ux, m.uz, e.width / 2, w && w->name ? *w->name : "-", e.name ? *e.name : e.kind, e.foot}); } from = -1; top = 1e9; };
    for (double s = 0; s <= len; s += 1) { const LinePoint m = alongLine(pts, s); const double r = roofAt(ds, m.x, m.z, profileAt(pp, &*e.heights, s).y, &e, &w); if (std::isnan(r)) close(s); else { if (from < 0) from = s; top = std::min(top, r); } } close(len); }
  return out;
}
/** the tile's lamps: into the book of lights, and their glass and iron as a mesh (normals up in the glass: shaders/under-lamp-port.gdshaderinc tells them by the colour) */
inline MeshBuilder lamps(City& c, int tx, int tz, const std::string& key) {
  MeshBuilder b; std::vector<LampAt> at; if (!ON) return b; const auto ds = decksRound(c, tx, tz); std::vector<XZ> hung;
  for (const Spot& s : spots(c, tx, tz)) { const int n = std::max(1, (int)std::lround(s.len / EVERY)); const double y = std::min(s.top - SLAB, s.y + LAMP_HANG_MOST);
    for (int i = 0; i < n; i++) { const double u = ((i + 0.5) / n - 0.5) * s.len, x = s.x + s.ux * u, z = s.z + s.uz * u; bool near = false; for (auto& q : hung) near = near || std::hypot(q.x - x, q.z - z) < EVERY * 0.75; if (near) continue; hung.push_back({x, z}); at.push_back({(float)x, (float)(y - 0.25), (float)z, 0, POWER, true});
      const double R = LAMP_R; const Rgb G{1, 0.93, 0.76}, I{0.09, 0.09, 0.1}; const int N = 8; const auto ring = [&](double h, double r, int k) { const double a = 2 * M_PI * k / N; return V3{x + std::cos(a) * r, y + h, z + std::sin(a) * r}; };
      const double H[5] = {0.02, -0.05, -0.12, -0.18, -0.21}, W[5] = {R * 1.25, R * 1.25, R, R * 0.72, R * 0.2}; for (int k = 0; k < N; k++) for (int j = 0; j < 4; j++) { const double a = 2 * M_PI * (k + 0.5) / N; b.quad({{ring(H[j + 1], W[j + 1], k), ring(H[j], W[j], k), ring(H[j], W[j], k + 1), ring(H[j + 1], W[j + 1], k + 1)}}, V3{std::cos(a), 0, std::sin(a)}, UVQ_, j ? G : I, 0); }
      if (s.top - 0.9 - y > 0.12) for (int k = 0; k < 4; k++) { const double a0 = M_PI / 2 * k, a1 = a0 + M_PI / 2, r = 0.025; b.quad({{V3{x + std::cos(a0) * r, y, z + std::sin(a0) * r}, V3{x + std::cos(a0) * r, s.top - 0.85, z + std::sin(a0) * r}, V3{x + std::cos(a1) * r, s.top - 0.85, z + std::sin(a1) * r}, V3{x + std::cos(a1) * r, y, z + std::sin(a1) * r}}}, V3{std::cos(a0 + .8), 0, std::sin(a0 + .8)}, UVQ_, I, 0); } } }
  LampBook& B = lampBook(); std::lock_guard<std::mutex> g(B.mu); auto& v = B.tiles["under:" + key]; if (!at.empty() || !v.empty()) { v = std::move(at); B.version++; } return b;
}
}  // namespace underpass
}  // namespace geo
