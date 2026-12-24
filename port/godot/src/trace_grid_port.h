// trace_grid_port.h — the finished CPU meshes of a tile or a ring landmark into geo/trace_grid.hpp (worker threads), before they are packed for the GPU and let go.
// The grid itself, its GPU layout and the riding questions are in geo/trace_grid.hpp. GP_TRACEGRID=0 turns it off. GP_TRACEGRID_LOG=1 prints what it costs.
#pragma once
#include <cstdlib>
#include <cstring>
#include "ground_port.h"
#include "trace_grid.hpp"
#include "trace_grid_png.hpp"
#include "veg_port.h"

namespace tgp {
namespace tr = geo::trace;
constexpr double POST = 4;            // m between the terrain heights kept for a tile's raster (it runs after the builder moved on; the terrain's caches are the builder's)
constexpr double CROWN_WIDE = 0.88;   // of the leaves' box: twigs at the edge let the light by
constexpr int CROWN_DENSITY = 10, SHRUB_DENSITY = 8;   // of 15
constexpr double SHRUB_MIN = 0.9;     // lower plants are left out (m)

inline bool wanted() { static const bool v = [] { const char* e = std::getenv("GP_TRACEGRID"); return !(e && *e == '0'); }(); return v; }
inline bool logOn() { static const bool v = std::getenv("GP_TRACEGRID_LOG") != nullptr; return v; }

/** a tile's terrain, taken by the builder for the raster that runs later on another thread */
struct Posts {
  double x0 = 0, z0 = 0; int n = 0; std::vector<float> y;
  template <class F> void take(double x, double z, double size, F&& h) { x0 = x; z0 = z; n = (int)(size / POST) + 1; y.resize((size_t)n * n); for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) y[(size_t)j * n + i] = (float)h(x + i * POST, z + j * POST); }
  double at(double x, double z, const tr::FarField& far) const {
    const double u = (x - x0) / POST, v = (z - z0) / POST; if (!n || u < 0 || v < 0 || u >= n - 1 || v >= n - 1) return far.ground(x, z);
    const int i = (int)u, j = (int)v; const double a = u - i, b = v - j; const float* p = &y[(size_t)j * n + i]; return (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[n] * (1 - a) + p[n + 1] * a) * b;
  }
};

// (the engine's own scene keeps a mesh's bytes until they are uploaded; Godot's does not show them: there only the merged meshes go in)
#if __has_include("engine/gd.hpp")
#define TGP_ENGINE 1
#endif
inline void addPart(tr::TileRaster& r, const gp::Part& p) {
  const tr::Info in = tr::partInfo(p.name, p.mat); if (in.cls == tr::SKIP) return;
  if (p.d.I.size() > 0) { r.add(in, (const float*)p.d.P.ptr(), (size_t)p.d.P.size(), p.d.C.size() == p.d.P.size() * 4 ? p.d.C.ptr() : (const float*)nullptr, p.d.I.ptr(), (size_t)p.d.I.size()); return; }
#ifdef TGP_ENGINE
  if (p.mat == "furniture" && (p.pri == geo::fine::GOAL || p.pri == geo::fine::HANDBALL || p.pri == geo::fine::BASKET)) return;   // (a net is no wall)
  if (!p.mm.is_valid() || !p.mesh.is_valid()) return;   // repeated street furniture (ground_port.h splitInstances): one mesh, many places
  const int stride = p.mm->stride();
  for (const godot::Surface& s0 : p.mesh->surfaces) {
    if (p.mat == "furniture" && &s0 != &p.mesh->surfaces[0]) break;   // (clear glass lets the light by)
    godot::Surface opened; if (s0.vbSize) { opened = s0; opened.unpark(); } const auto& s = s0.vbSize ? opened : s0;   // (a parked mesh holds packed bytes: read as corners they made a grid of gigabytes)
    if (s.vb.empty() || s.ib.empty()) continue;
    std::vector<float> P((size_t)s.nv * 3), C; std::vector<uint32_t> I((size_t)s.ni); const int co = s.off[godot::Surface::COL]; if (co >= 0) C.resize((size_t)s.nv * 4);
    for (int64_t i = 0; i < s.nv; i++) { std::memcpy(&P[(size_t)i * 3], &s.vb[(size_t)(i * s.stride)], 12); if (co >= 0) for (int k = 0; k < 4; k++) C[(size_t)i * 4 + k] = s.vb[(size_t)(i * s.stride + co + k)] / 255.f; }
    for (int64_t i = 0; i < s.ni; i++) { if (s.wide) std::memcpy(&I[(size_t)i], &s.ib[(size_t)i * 4], 4); else { uint16_t q; std::memcpy(&q, &s.ib[(size_t)i * 2], 2); I[(size_t)i] = q; } }
    for (int n = 0; n < p.mm->count; n++) { const float* m = p.mm->buf.ptr() + (size_t)n * stride; const float t[16] = {m[0], m[4], m[8], 0, m[1], m[5], m[9], 0, m[2], m[6], m[10], 0, m[3], m[7], m[11], 1}; r.add(in, P.data(), (size_t)s.nv, C.empty() ? (const float*)nullptr : C.data(), I.data(), (size_t)s.ni, t); }
  }
#endif
}
/** the trees and palms (their middle distance model: every tree has one) and the taller shrubs, from the models' boxes */
inline void addVeg(tr::TileRaster& r, const vp::VegTile& v) {
#ifdef TGP_ENGINE
  for (const vp::Group& g : v.groups) {
    const bool tree = (g.kind == 0 || g.kind == 1) && g.tier == 1, shrub = g.kind == 2; if (!(tree || shrub) || !g.mesh.is_valid() || !g.n) continue;
    float lo = 0, hi = 0, wide = 0, half = 0; bool any = false; for (const godot::Surface& s : g.mesh->surfaces) if (s.nv) { const float w = std::max(s.box.size.x, s.box.size.z); wide = std::max(wide, w); hi = std::max(hi, s.box.position.y + s.box.size.y); }
    for (const godot::Surface& s : g.mesh->surfaces) if (s.nv && std::max(s.box.size.x, s.box.size.z) > 0.6f * wide && (!any || s.box.position.y > lo)) { lo = s.box.position.y; half = (s.box.size.x + s.box.size.z) / 4; any = true; }   // the leaves: the wide surface that starts highest
    if (!any) continue; if (tree) lo = std::max(lo, hi * 0.15f); else lo = 0;
    const uint16_t col = g.kind == 1 ? tr::rgb565(0.33f, 0.40f, 0.20f) : tr::rgb565(0.24f, 0.34f, 0.16f);
    for (int i = 0; i < g.n; i++) { const float* m = g.buf.ptr() + (size_t)i * 12; const double sy = std::sqrt(m[1] * m[1] + m[5] * m[5] + m[9] * m[9]), sx = std::sqrt(m[0] * m[0] + m[4] * m[4] + m[8] * m[8]); if (shrub && hi * sy < SHRUB_MIN) continue; r.crown(m[3] + g.ox, m[11] + g.oz, m[7] + lo * sy, m[7] + hi * sy, half * sx * CROWN_WIDE, tree ? CROWN_DENSITY : SHRUB_DENSITY, col, tree); }
  }
#endif
}
/** the city's rough ground (the terrain's own posts, shared) and roofs */
inline std::shared_ptr<const tr::FarField> farField(const geo::Terrain& t, const std::string& massing) {
  auto f = std::make_shared<tr::FarField>(); if (const geo::PackedTerrain* p = t.coarse()) { f->x0 = p->x0; f->z0 = p->z0; f->step = p->step; f->cols = (long)p->cols; f->rows = (long)p->rows; if (!p->heights.empty()) f->posts(p->heights.data(), t.coarseShared()); }
  std::string b; if (geo::datafs::read(massing, b)) f->massing(b); return f;
}
inline void put(tr::TraceGrid& g, const std::string& id, tr::TileRaster& r) {
  tr::Patch p = r.finish(); if (logOn()) std::fprintf(stderr, "[tracegrid] %s raster %.0f ms, %zu tris, %zu blocks, %zu KB\n", id.c_str(), p.rasterMs, p.tris, p.fine.size(), p.bytes / 1024); g.put(id, std::move(p));
}
/** GP_TRACEGRID_LOG=1: a line every 600 frames; GP_TRACEGRID_PNG=<file>: the windows from above, written over at the same pace */
inline void look(tr::TraceGrid& g, double x, double z) {
  static const char* png = std::getenv("GP_TRACEGRID_PNG"); if ((!png && !logOn()) || g.stats.frames % 600) return;
  const auto& s = g.stats; if (logOn()) std::fprintf(stderr, "[tracegrid] at %.0f,%.0f: %ld frames, main %.3f ms avg %.2f worst (%ld over 2), %ld patches, raster %.0f ms each (worst %.0f), compose %.1f, kept %.1f MB, fine %d wide\n", x, z, s.frames, s.sumMs / s.frames, s.maxMs, s.over2, s.patches.load(), s.rasterMs / std::max(1L, s.patches.load()), s.maxRasterMs.load(), s.composeMs / std::max(1L, s.patches.load()), s.storeBytes / 1e6, g.fine.valid.x1 - g.fine.valid.x0);
  if (const char* e = logOn() ? std::getenv("GP_TRACEGRID_AT") : nullptr) {   // x0,z0,x1,z1: sixteen cells along a line
    double q[4] = {0, 0, 0, 0}; std::sscanf(e, "%lf,%lf,%lf,%lf", q, q + 1, q + 2, q + 3); for (int i = 0; i < 16; i++) { const double X = q[0] + (q[2] - q[0]) * i / 15, Z = q[1] + (q[3] - q[1]) * i / 15; const auto c = g.at(X, Z); std::fprintf(stderr, "[tracegrid] %.0f,%.0f ground %.1f kind %d solid %.1f (%d) deck %.1f..%.1f (%d)\n", X, Z, c.ground, c.kind, std::max(-999.0, c.solid), c.solidCover, std::max(-999.0, c.deckUnder), std::max(-999.0, c.deckTop), c.deckCover); }
  }
  if (png) tr::picture(g, png, x, z);
}
}  // namespace tgp
