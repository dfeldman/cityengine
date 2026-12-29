#pragma once
// engine/height_windows.hpp — the height grid as the renderer takes it: two square pictures of the world from above, FINE and COARSE cells, addressed by
// cell & (GRID_N - 1). Who fills them is no business of the engine's: it reads the arrays through these pointers and keeps the textures (src/grid_upload.inl).
//   H  RGBA16UI  ground | solid top | deck top | deck underside       V  RGBA8UI  crown bottom | crown top | density, kind | cover
//   C  RG16UI    colour of the ground | of the solid, RGB 5-6-5       M  R16UI    GRID_LEVELS levels from GRID_N / 2 down: the highest of a block
#include <cstdint>
#include <vector>
namespace eng {
constexpr int GRID_N = 1024, GRID_LEVELS = 10;
struct GridRect { int x0 = 0, z0 = 0, x1 = 0, z1 = 0; bool empty() const { return x1 <= x0 || z1 <= z0; } };
struct GridWindowView {
  const uint16_t *H = nullptr, *C = nullptr; const uint8_t* V = nullptr; const uint16_t* mip[GRID_LEVELS] = {};   // they stay where they are as long as the grid lives
  GridRect valid;                  // world cells the arrays hold
  std::vector<GridRect> dirty;     // texel rectangles written since the last call (mip level l: the same, >> (l + 1))
  bool mipDirty = false;           // levels 5 and up changed: they go up whole
};
struct GridView { GridWindowView fine, coarse; };
/** main thread, after each change of the arrays; `owner` tells one grid from the next (a new one goes up whole); null: the grid is gone */
void traceGrid(const void* owner, const GridView& g);
inline void traceGridGone() { traceGrid(nullptr, {}); }
}
