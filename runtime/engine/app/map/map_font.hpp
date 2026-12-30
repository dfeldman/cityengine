#pragma once
// map_font.hpp — the one atlas everything on the map is drawn with: glyphs (and their halos), a white pixel, a line profile, a disc.
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include "engine/gd.hpp"
#include "render.hpp"
namespace app::map {
constexpr int ATLAS = 1024;
// fixed places in the atlas, in pixels
constexpr float WHITE_U = 2.f / ATLAS, WHITE_V = 2.f / ATLAS;
constexpr int LINE_X = 8, LINE_H = 8, DISC_X = 20, DISC_R = 30;
struct Sprite { float u0 = 0, v0 = 0, u1 = 0, v1 = 0; float x = 0, y = 0, w = 0, h = 0, adv = 0; };   // x, y: from the pen on the baseline
class Atlas {
 public:
  const Sprite& glyph(uint32_t cp, int px, bool bold, int halo);   // halo: radius in px, 0 = the letter itself
  godot::Texture2D* texture();   // uploads what was added
  void release();
  void newFrame();   // a full atlas starts again here, before any quad of the frame holds its places
  int resets = 0;
  size_t bytes() const { return pix.size() * 2; }
 private:
  void init(); std::vector<uint8_t> pix; std::unordered_map<uint64_t, Sprite> map; godot::Ref<godot::ImageTexture> tex; int sx = 0, sy = 0, sh = 0; bool dirty = false, full = false;
};
std::string utf8(uint32_t cp);
uint32_t utf8Next(const std::string& s, size_t& i);
}
