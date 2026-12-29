// shop_upright.hpp — THE place for signs written upright (words.writing.upright: Japanese). The signs along the fascia stay across;
// the blade that stands out from the wall becomes a tall board with the letters one below the other. shop_signs.hpp `blade` asks
// `board` for the outline and `rows` for where each letter goes; sign_scripts.hpp `stack` draws characters the letter sheets lack.
#pragma once
#include <algorithm>
#include <array>
#include <string>
#include <vector>
#include "shop_wish.hpp"
#include "tune.hpp"

namespace geo {
namespace shop_upright {
TUNE(double, UP_SHARE, 0.8);      // of the open shops without a deep awning: such a board (across: a third)
TUNE(double, UP_H, 1.7);          // m: its height at most
TUNE(double, UP_HALF, 0.21);      // m: half its width
TUNE(double, UP_FILL, 0.78);      // a letter's size of its row, or of the width
TUNE(double, UP_FOOT, 2.35);      // m: its lower end over the pavement
TUNE(double, UP_OVER, 0.5);       // m: so far it may reach over the fascia
TUNE(double, UP_OUT, 0.2);        // m: from the front to its near edge
constexpr size_t UP_MOST = 8;     // letters

/** the letters of a UTF-8 text one by one, at most UP_MOST */
inline std::vector<std::string> letters(const std::string& text) {
  std::vector<std::string> out;
  for (size_t i = 0; i < text.size() && out.size() < UP_MOST;) {
    const unsigned char c = (unsigned char)text[i];
    const size_t n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    if (c != ' ') out.push_back(text.substr(i, n));
    i += n;
  }
  return out;
}

/** where the board of a shop hangs: along the wall, its middle over the building's foot, half its height, its middle's way out of the wall */
struct Hang { double t = 0, y = 0, hh = 0, out = 0; };
inline Hang hang(const shop_wish::Span& s) {
  const double lo = s.floor + UP_FOOT, hi = std::min(s.band + UP_OVER, lo + UP_H);
  return {s.t1 - 0.17, (lo + hi) / 2, (hi - lo) / 2, s.out + UP_OUT + UP_HALF};
}

/** the board's outline about its middle, as wide as UP_HALF says and 2 hh high */
inline std::vector<std::array<double, 2>> board(double hh) { return {{-UP_HALF, -hh}, {UP_HALF, -hh}, {UP_HALF, hh}, {-UP_HALF, hh}}; }

struct Rows { double size = 0, first = 0, step = 0; };   // a letter's size; the first one's middle over the board's middle; down to the next
inline Rows rows(size_t n, double hh) {
  const double step = std::min(2 * hh * 0.92 / (double)std::max<size_t>(n, 1), 2.3 * UP_HALF);
  return {std::min(step, 2 * UP_HALF) * UP_FILL, step * ((double)n - 1) / 2, step};
}
}  // namespace shop_upright
}  // namespace geo
