// garage_doors.hpp — PORT-ONLY: eight garage doors, 2.4 x 2.2, in their casings (furniture_fine3.hpp's frame: origin on the wall at the foot, +z out); TINT the leaf, TINT2 the casing. Laid by door_side.hpp.
#pragma once
namespace geo {
namespace fine {
inline void garageDoor(Piece& m, int kind) {
  const Mat d = m.look(DOOR_PAINT), c = m.look(TINT2), gl = m.look(PANE, .055, .065, .075), ir = m.look(IRON, .06, .06, .06), dk = m.look(PLASTIC, .03, .03, .03), th = m.look(STONE, .42, .41, .39);
  m.block({0, 1.1, .030}, 1.2, 1.1, .020, 0, d); for (double s : {-1.0, 1.0}) m.block({s * 1.25, 1.12, .055}, .065, 1.12, .055, .010, c); m.block({0, 2.265, .06}, 1.36, .065, .065, .012, c); m.block({0, .012, .09}, 1.22, .016, .09, .005, th);
  const auto pane = [&](double x, double y, double hx, double hy) { m.block({x, y, .053}, hx, hy, .003, 0, gl); for (double s : {-1.0, 1.0}) { m.block({x + s * hx, y, .057}, .016, hy + .016, .008, .004, d); m.block({x, y + s * hy, .057}, hx, .016, .008, .004, d); } };
  const auto line = [&](double y) { m.block({0, y, .0505}, 1.19, .007, .001, 0, dk); }; const auto post = [&](double x) { m.block({x, 1.1, .0505}, .008, 1.09, .001, 0, dk); };
  const bool glazed = kind == 1 || kind == 6;
  if (kind <= 1) { for (int r = 0; r < 4; r++) for (int k = 0; k < 4; k++) { const double x = -.885 + k * .59, y = .275 + r * .55; if (glazed && r == 3) pane(x, y, .22, .15); else doorPanel(m, x, y, .235, .19, .05, d); } for (int r = 1; r < 4; r++) line(r * .55); }   // sectional, plain or with a glazed top row
  else if (kind <= 3) { post(0); for (double s : {-1.0, 1.0}) { const double x = s * .60; for (double e : {-1.0, 1.0}) m.block({x + e * .53, 1.1, .058}, .055, 1.08, .010, .005, d); for (double y : {.09, 1.32, 2.11}) m.block({x, y, .058}, .48, .065, .010, .005, d);      // two carriage leaves: crossed braces, or boards; panes above, strap hinges
      for (double q : {-.24, .24}) pane(x + q, 1.72, .20, .27); if (kind == 2) { m.bar({{x - .46, .16, .060}, {x + .46, 1.25, .060}}, {0, 0, 1}, .012, .09, d, 1); m.bar({{x + .46, .16, .060}, {x - .46, 1.25, .060}}, {0, 0, 1}, .012, .09, d, 1); } else for (int k = 1; k < 6; k++) m.block({x - .48 + k * .16, .70, .0505}, .005, .54, .001, 0, dk);
      for (double y : {.30, 1.95}) m.block({s * .93, y, .071}, .25, .022, .004, .002, ir); m.block({s * .09, 1.02, .078}, .012, .10, .010, .004, ir); } }
  else if (kind == 4) { const int n = m.near() ? 18 : 9; for (int k = 0; k < n; k++) m.block({0, 2.2 * (k + .5) / n, .054}, 1.19, 2.2 / n * .40, .006, .002, d); m.block({0, 2.11, .085}, 1.2, .09, .045, .012, c); m.block({0, .16, .064}, .10, .018, .012, .004, ir); }        // roll-up
  else if (kind == 5) { const int n = m.near() ? 16 : 8; for (int k = 1; k < n; k++) m.block({-1.2 + 2.4 * k / n, 1.1, .0505}, .006, 1.09, .001, 0, dk); m.block({0, .95, .066}, .09, .016, .014, .004, ir); }                                                                // one tilting leaf of upright boards
  else if (kind == 6) { for (int r = 0; r < 4; r++) for (int k = 0; k < 3; k++) pane(-.79 + k * .79, .275 + r * .55, .36, .235); for (int r = 1; r < 4; r++) line(r * .55); }                                                                                              // glass and aluminium
  else { for (int r = 1; r < 5; r++) line(r * .44); for (double x : {-.80, 0., .80}) pane(x, 1.98, .28, .11); m.block({0, 1.10, .066}, .09, .016, .014, .004, ir); }                                                                                                          // flat boards across, three small lights
}
/** two steps up to a house door, their top .32 over the foot, TINT2 the risers' stone; they run on down into a slope */
inline void doorSteps(Piece& m) {
  const Mat c = m.look(TINT2), s = m.look(STONE, .50, .485, .46);
  for (int k = 0; k < 2; k++) { const double top = .16 * (k + 1), z = k ? .46 : .78, w = k ? .80 : .95; m.block({0, (top - .035 - .5) / 2, z / 2 - .012}, w - .012, (top - .035 + .5) / 2, z / 2 - .012, .006, c); m.block({0, top - .0175, z / 2}, w, .0175, z / 2, .008, s); }
}
}  // namespace fine
}  // namespace geo
