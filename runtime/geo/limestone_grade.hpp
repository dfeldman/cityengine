// limestone_grade.hpp — src/render/paris-grade.ts: the Paris colour grade of walls, roofs and palettes.
// `// paris-grade.ts:<line>` marks where each piece starts in the TS.
#pragma once
#include "tune.hpp"
#include <array>
#include <cmath>
#include <string>
#include "facade.hpp"
#include "jsnum.hpp"

namespace geo {

using GradeRgb = std::array<double, 3>;

// paris-grade.ts:14 (GRADE)
/** walls of these hues (degrees) are the tan/ochre/yellow family pulled toward cream */
constexpr double GRADE_wallHues[2] = {22, 62};
/** lightness they are lifted toward, and how far (0 none, 1 all the way) */
TUNE(double, GRADE_wallL, 0.9); TUNE(double, GRADE_wallLift, 0.7);
/** saturation kept: cream with some life in it, not paper */
TUNE(double, GRADE_wallSat, 0.7); TUNE(double, GRADE_wallSatMax, 0.3);
/** slate/zinc: blue-grey roofs (these hues, saturation under satMax) lifted toward roofL */
constexpr double GRADE_roofHues[2] = {180, 250}, GRADE_roofSatMax = 0.3, GRADE_roofL = 0.62, GRADE_roofLift = 0.6;
/** pale beige/cream flat-ish roofs (hue range, above this lightness) pulled toward a light warm grey */
constexpr double GRADE_beigeHues[2] = {25, 65}, GRADE_beigeMinL = 0.55, GRADE_beigeGrey[3] = {0.7, 0.7, 0.68}, GRADE_beigePull = 0.55;
/** terracotta tile (hues under tileHueMax, saturation over tileMinSat): saturation kept */
TUNE(double, GRADE_tileHueMax, 25); TUNE(double, GRADE_tileMinSat, 0.35); TUNE(double, GRADE_tileSat, 0.85);

// paris-grade.ts:30
inline GradeRgb gradeToHsl(const GradeRgb& c) {
  const double r = c[0], g = c[1], b = c[2];
  const double mx = jsMax(jsMax(r, g), b), mn = jsMin(jsMin(r, g), b), l = (mx + mn) / 2, d = mx - mn;
  if (d < 1e-6) return {0, 0, l};
  const double s = d / (1 - std::fabs(2 * l - 1));
  const double h = mx == r ? std::fmod((g - b) / d + 6, 6) : mx == g ? (b - r) / d + 2 : (r - g) / d + 4;
  return {h * 60, s, l};
}
// paris-grade.ts:36
inline GradeRgb gradeFromHsl(double h, double s, double l) {
  const double c = (1 - std::fabs(2 * l - 1)) * s, x = c * (1 - std::fabs(std::fmod(h / 60, 2) - 1)), m = l - c / 2;
  double r, g, b;
  if (h < 60) { r = c; g = x; b = 0; }
  else if (h < 120) { r = x; g = c; b = 0; }
  else if (h < 180) { r = 0; g = c; b = x; }
  else if (h < 240) { r = 0; g = x; b = c; }
  else if (h < 300) { r = x; g = 0; b = c; }
  else { r = c; g = 0; b = x; }
  return {r + m, g + m, b + m};
}
// paris-grade.ts:41
inline bool gradeInHue(double h, const double (&r)[2]) { return h >= r[0] && h <= r[1]; }

// paris-grade.ts:43
inline GradeRgb gradeWall(const GradeRgb& c) {
  const GradeRgb hsl = gradeToHsl(c);
  const double h = hsl[0], s = hsl[1], l = hsl[2];
  if (s < 0.06 || !gradeInHue(h, GRADE_wallHues)) return c;
  const double L = l < GRADE_wallL ? l + (GRADE_wallL - l) * GRADE_wallLift : l;
  return gradeFromHsl(h, jsMin(GRADE_wallSatMax, s * GRADE_wallSat), L);
}

// paris-grade.ts:49
inline GradeRgb gradeRoof(const GradeRgb& c) {
  const GradeRgb hsl = gradeToHsl(c);
  const double h = hsl[0], s = hsl[1], l = hsl[2];
  if (gradeInHue(h, GRADE_roofHues) && s <= GRADE_roofSatMax && l < GRADE_roofL) return gradeFromHsl(h, s, l + (GRADE_roofL - l) * GRADE_roofLift);
  if (s < 0.08 && l < GRADE_roofL) return gradeFromHsl(h, s, l + (GRADE_roofL - l) * GRADE_roofLift);  // neutral dark greys too
  if (gradeInHue(h, GRADE_beigeHues) && l >= GRADE_beigeMinL) return {c[0] + (GRADE_beigeGrey[0] - c[0]) * GRADE_beigePull, c[1] + (GRADE_beigeGrey[1] - c[1]) * GRADE_beigePull, c[2] + (GRADE_beigeGrey[2] - c[2]) * GRADE_beigePull};
  if ((h <= GRADE_tileHueMax || h >= 345) && s >= GRADE_tileMinSat) return gradeFromHsl(h, s * GRADE_tileSat, l);
  return c;
}

namespace grade_detail {
// paris-grade.ts:57 hex
inline GradeRgb hex(const std::string& s) {
  GradeRgb o;
  for (int k = 0; k < 3; k++) o[(size_t)k] = (double)std::strtol(s.substr((size_t)(1 + 2 * k), 2).c_str(), nullptr, 16) / 255;
  return o;
}
// paris-grade.ts:58 toHex
inline std::string toHex(const GradeRgb& c) {
  static const char* D = "0123456789abcdef";
  std::string s = "#";
  for (double v : c) { const int n = (int)jsRound(jsMax(0, jsMin(1, v)) * 255); s += D[n >> 4]; s += D[n & 15]; }
  return s;
}
// /^#[0-9a-f]{6}$/i
inline bool ok(const std::string& s) {
  if (s.size() != 7 || s[0] != '#') return false;
  for (size_t i = 1; i < 7; i++) if (!std::isxdigit((unsigned char)s[i])) return false;
  return true;
}
}  // namespace grade_detail

// paris-grade.ts:61 a palette with its wall, ground storey and roof graded (hex colours in, hex out; anything else passes)
inline Palette gradePalette(const Palette& p) {
  using namespace grade_detail;
  using grade_detail::hex;
  Palette o = p;
  o.wall = ok(p.wall) ? toHex(gradeWall(hex(p.wall))) : p.wall;
  o.roof = ok(p.roof) ? toHex(gradeRoof(hex(p.roof))) : p.roof;
  if (p.ground && ok(*p.ground)) o.ground = toHex(gradeWall(hex(*p.ground)));
  return o;
}

// (port) dressed stone on a stone or rendered front is the wall's own colour, a little lighter: the palettes' own trims, never graded, stood out mustard on cream
TUNE(double, TRIM_LIGHTER, 1.05);
inline std::string stoneTrim(const std::string& wall) {
  using namespace grade_detail;
  using grade_detail::hex;
  if (!ok(wall)) return wall;
  GradeRgb c = hex(wall); for (auto& v : c) v = std::min(1.0, v * TRIM_LIGHTER);
  return toHex(c);
}

// paris-grade.ts:61 …the same on a bare `{wall, roof, ground?, …}` object, whatever else it carries (the call sites pass partial palettes)
inline Json gradePalette(const Json& p) {
  using namespace grade_detail;
  using grade_detail::hex;
  Json o = p;
  const auto wall = optStr(p, "wall"), roof = optStr(p, "roof"), ground = optStr(p, "ground");
  if (wall) o.set("wall", Json(ok(*wall) ? toHex(gradeWall(hex(*wall))) : *wall));
  if (roof) o.set("roof", Json(ok(*roof) ? toHex(gradeRoof(hex(*roof))) : *roof));
  if (ground && ok(*ground)) o.set("ground", Json(toHex(gradeWall(hex(*ground)))));
  return o;
}

}  // namespace geo
