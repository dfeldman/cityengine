#pragma once
// map_build.hpp — one view of the city turned into triangles and placed labels, on the map's worker thread.
#include <memory>
#include <string>
#include <vector>
#include "render.hpp"
#include "map_data.hpp"
namespace app::map {
struct View { double cx = 0, cz = 0, s = 0.1; int w = 0, h = 0; float dpi = 1; };   // centre in city metres, s = framebuffer px per metre
struct Glyph { uint32_t cp; float x, y, c, s; };   // pen origin on the baseline, px from the label's anchor; (c, s) its rotation
struct Label { float x, y; uint32_t rgb, halo; float px; bool bold, dot; uint32_t first, n; };
struct Scene {
  View v; std::vector<eng::Vert2D> verts;   // positions: px from the centre at v.s, y down
  std::vector<Label> labels; std::vector<Glyph> glyphs; bool complete = true; double ms = 0;
};
struct BuildIn { const Base& base; TileCache& tiles; const std::vector<Place>& places; View v; };
/** `missing` gets the tiles the view wants that are not loaded yet, nearest first */
std::shared_ptr<Scene> build(const BuildIn& in, std::vector<std::pair<int, int>>& missing);
void stroke(std::vector<eng::Vert2D>& out, const float* xy, size_t n, float width, const uint8_t rgba[4], bool caps);   // a polyline in px, antialiased
void fill(std::vector<eng::Vert2D>& out, const float* xy, const std::vector<uint32_t>& tri, const uint8_t rgba[4]);
void disc(std::vector<eng::Vert2D>& out, float x, float y, float r, const uint8_t rgba[4]);
}
