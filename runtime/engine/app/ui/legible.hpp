#pragma once
// app/ui/legible.hpp — how large a letter is on the glass, and how large it must be. Arithmetic only: the display uses it, tests/hud_test.cpp measures with it.
// The rider is about 1 m from the screen, moving and sweating: a letter of 20 arc minutes is read in one look, at 1 m that is 6 mm.
#include <algorithm>
namespace app::ui {
constexpr float READ_MM = 6;            // the three things that matter: speed, what is left, the next turn
constexpr float CAPITAL = 0.714f;       // the height of a capital or a figure, of the font's size
constexpr float PHONE_POINT_MM = 25.4f * 3 / 460;   // a point on a 6.1 inch phone: 3 pixels of 460 to the inch
constexpr float DESK_POINT_MM = 25.4f * 2 / 254;    // on a 14 inch Mac: 2 of 254
constexpr float TAP_POINTS = 60;        // what a wet finger hits
constexpr float SHORT = 390, GROW = 1400, U_MIN = 0.8f, ROOM = 330;   // SHORT: the short side, in points, up to which one point is one; past it u() grows by 1 in GROW points. ROOM: made larger, the short side still holds that many points, or the cards would meet
constexpr float NARROW = 640;           // a screen less wide than this many u() has one column, as an upright one

/** u() in points: `side` the screen's short side, `own` the rider's own size of the display (1 = usual) */
inline float unit(float side, float own) {
  const float base = side <= SHORT ? side / SHORT : 1 + (side - SHORT) / GROW;
  return std::max(U_MIN, own > 1 ? std::min(base * own, std::max(base, side / ROOM)) : base * own);
}
inline float pointMm(bool phone) { return phone ? PHONE_POINT_MM : DESK_POINT_MM; }
/** a figure's height in mm, of a font of so many points */
inline float letterMm(float points, bool phone) { return points * CAPITAL * pointMm(phone); }
/** the font of the large figures, in points: `usual` u(), or more where that is under READ_MM */
inline float glancePoints(float u, bool phone, float usual = 40) { return std::max(usual * u, READ_MM / (CAPITAL * pointMm(phone))); }

// ---- the plates ----
constexpr unsigned char PLATE[3] = {18, 22, 30}; constexpr float PLATE_USUAL = 0.8f, PLATE_LEAST = 0.68f;   // PLATE_LEAST: behind the large figures, whatever the rider chose: white on it still reads before a white sky

// ---- room for a video ----
constexpr float VIDEO_WIDE = 0.40f, VIDEO_WIDE_UPRIGHT = 0.64f, VIDEO_EDGE = 12;   // the picture's share of the width; points round it
enum Corner { NO_VIDEO, TOP_LEFT, TOP_RIGHT, BOTTOM_LEFT, BOTTOM_RIGHT };
struct Span { float x, y, w, h; };
/** the corner of `s` that is kept free, a picture of 16 to 9 */
inline Span video(const Span& s, Corner c, float point) {
  if (c == NO_VIDEO) return {s.x, s.y, 0, 0};
  const float w = s.w * (s.h > s.w ? VIDEO_WIDE_UPRIGHT : VIDEO_WIDE) + VIDEO_EDGE * point, h = (w - VIDEO_EDGE * point) * 9 / 16 + VIDEO_EDGE * point;
  return {c == TOP_LEFT || c == BOTTOM_LEFT ? s.x : s.x + s.w - w, c == TOP_LEFT || c == TOP_RIGHT ? s.y : s.y + s.h - h, w, h};
}
/** what is left for the display: beside the video, on an upright screen under or over it */
inline Span beside(const Span& s, Corner c, float point) {
  const Span v = video(s, c, point); if (v.w <= 0) return s;
  if (s.h > s.w) return {s.x, c == TOP_LEFT || c == TOP_RIGHT ? s.y + v.h : s.y, s.w, s.h - v.h};
  return {c == TOP_LEFT || c == BOTTOM_LEFT ? s.x + v.w : s.x, s.y, s.w - v.w, s.h};
}
}  // namespace app::ui
