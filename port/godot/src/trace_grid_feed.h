#pragma once
// trace_grid_feed.h — geo's height grid (geo/trace_grid.hpp) handed to the renderer in the renderer's own terms (engine/height_windows.hpp). Main thread, after each TraceGrid::update.
#include "engine/height_windows.hpp"
#include "trace_grid.hpp"
namespace tgp {
static_assert(eng::GRID_N == geo::trace::N && eng::GRID_LEVELS == std::tuple_size<decltype(geo::trace::GridWindow::mip)>::value, "the grid's arrays are laid out as the textures are");
inline eng::GridRect feedRect(const geo::trace::Rect& r) { return {r.x0, r.z0, r.x1, r.z1}; }
inline void feedWindow(const geo::trace::GridWindow& w, eng::GridWindowView& v) {
  v.H = w.H.data(); v.C = w.C.data(); v.V = w.V.data();
  for (int l = 0; l < eng::GRID_LEVELS; l++) v.mip[l] = w.mip[(size_t)l].data();
  v.valid = feedRect(w.valid); v.mipDirty = w.mipDirty;
  v.dirty.clear(); for (const auto& r : w.dirty) v.dirty.push_back(feedRect(r));
}
inline void feed(const geo::trace::TraceGrid& g) {
  static eng::GridView v;   // (kept for its lists' memory)
  feedWindow(g.fine, v.fine); feedWindow(g.coarse, v.coarse); eng::traceGrid(&g, v);
}
}
