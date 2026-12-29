// land_shapes.hpp — the shapes of land.hpp's things: a shipping container, a lamp mast. Included by furniture_fine.hpp only, after Piece.
#pragma once
#include "land.hpp"
namespace geo { namespace land {
/** the shapes; long along x */
inline void container(fine::Piece& m, double L) {
  const double hx = L / 2, H = CONT_H, hz = CONT_W / 2; const auto t = m.look(fine::Surface::TINT), d = m.look(fine::Surface::STEEL, .16, .16, .16);
  const auto wh = m.look(fine::Surface::PRINT, .84, .84, .80), k_ = m.look(fine::Surface::PRINT, .10, .10, .11); const char* line = geo::words::thing("container.lines", L > 8 ? 0 : 1);   // (invented lines)
  if (!m.near()) { m.block({0, H / 2, 0}, hx - .02, H / 2, hz - .06, 0, t); const int n = L > 8 ? 16 : 9; const double p = (L - .1) / n; for (double s : {-1., 1.}) { const fine::Face f{{0, 0, s * (hz - .05)}, {0, 0, s}}; for (int i = 0; i < n; i++) { const double x = -hx + .05 + i * p; m.face({x, .12, s * (hz - .05)}, {x + p * .5, .12, s * hz}, {x + p * .5, H - .1, s * hz}, {x, H - .1, s * (hz - .05)}, fine::unit(fine::P3{-.35, 0, s}), t); m.face({x + p * .5, .12, s * hz}, {x + p, .12, s * (hz - .05)}, {x + p, H - .1, s * (hz - .05)}, {x + p * .5, H - .1, s * hz}, fine::unit(fine::P3{.35, 0, s}), t); } fine::quadOn(m, f, -L * .17, 1.35, L * .17, 1.72, .056, wh); }
    const fine::Face e{{hx - .02, 0, 0}, {1, 0, 0}}; for (double q : {-.84, -.24, .24, .84}) fine::quadOn(m, e, q - .025, .12, q + .025, H - .12, .012, d); fine::quadOn(m, e, .30, 1.7, .78, 2.1, .010, wh); return; }
  for (double s : {-1., 1.}) { const fine::Face f{{0, 0, s * (hz - .015)}, {0, 0, s}}; fine::wordOn(m, f, 0, 1.55, L > 8 ? .62 : .44, line, .003, wh); fine::wordOn(m, f, hx - 1.05, 2.30, .11, geo::words::thing("container.owner"), .003, wh); }
  { const fine::Face e{{hx - .034, 0, 0}, {1, 0, 0}}; fine::wordOn(m, e, .54, 2.25, .10, geo::words::thing("container.owner"), .002, wh); for (int j = 0; j < 5; j++) fine::quadOn(m, e, .33, 2.08 - j * .075, j % 2 ? .62 : .74, 2.11 - j * .075, .002, wh); fine::quadOn(m, e, -.74, 1.62, -.44, 1.92, .002, wh); fine::quadOn(m, e, -.70, 1.66, -.48, 1.88, .003, k_); for (double q : {-.54, .54}) for (int j = 0; j < 4; j++) fine::quadOn(m, e, q - .5, .45 + j * .55, q + .5, .47 + j * .55, .001, d); }
  for (double x : {-hx + .08, hx - .08}) for (double z : {-hz + .08, hz - .08}) m.block({x, H / 2, z}, .08, H / 2, .08, 0, t);   // posts and rails
  for (double z : {-hz + .05, hz - .05}) for (double y : {.08, H - .06}) m.block({0, y, z}, hx - .1, y < 1 ? .08 : .06, .05, 0, t);
  for (double x : {-hx + .05, hx - .05}) for (double y : {.08, H - .08}) m.block({x, y, 0}, .05, .08, hz - .1, 0, t);
  m.block({0, H - .05, 0}, hx - .06, .025, hz - .06, 0, t); m.block({0, .1, 0}, hx - .06, .03, hz - .06, 0, d);
  const int n = (int)std::lround((L - .32) / .28); const double w = (L - .32) / n, y0 = .16, y1 = H - .12;   // the sides: pressed sheet, 28 cm a wave, 36 mm deep
  for (double s : {-1., 1.}) for (int i = 0; i < n; i++) { const double x = -hx + .16 + i * w, zo = s * (hz - .015), zi = s * (hz - .051); const double X[5] = {x, x + w * .25, x + w * .5, x + w * .75, x + w}, Z[5] = {zo, zo, zi, zi, zo};
    for (int k = 0; k < 4; k++) { const double dx = X[k + 1] - X[k], dz = Z[k + 1] - Z[k], l = std::hypot(dx, dz); const int p = s > 0 ? k : k + 1, q = s > 0 ? k + 1 : k; m.face({X[p], y0, Z[p]}, {X[q], y0, Z[q]}, {X[q], y1, Z[q]}, {X[p], y1, Z[p]}, {-dz / l * s * (dx > 0 ? 1 : -1), 0, dx / l * s}, t); } }
  m.block({-hx + .07, H / 2, 0}, .02, H / 2 - .16, hz - .16, 0, t);   // the blind end; the doors at the other, four locking bars
  for (double s : {-1., 1.}) { m.block({hx - .06, H / 2, s * .54}, .025, H / 2 - .18, .52, 0, t); for (double q : {.24, .84}) { m.block({hx - .02, H / 2, s * q}, .018, H / 2 - .14, .018, 0, d); m.block({hx - .012, 1.05, s * q - s * .12}, .012, .02, .14, 0, d); } }
}
inline void mast(fine::Piece& m) {
  const auto g = m.look(fine::Surface::GALV, .5, .51, .52), l = m.look(fine::Surface::STEEL, .1, .1, .1); m.lathe({0, 0, 0}, {0, 1, 0}, {{0, .24}, {.4, .22}, {MAST_H, .09}}, 10, g); m.block({0, .12, 0}, .45, .12, .45, 0, g);
  for (double s : {-1., 1.}) { m.block({0, MAST_H - .1, s * .5}, .05, .05, .55, 0, g); for (double q : {-.35, .35}) m.block({q, MAST_H + .1, s * .8}, .28, .16, .09, 0, l); }
}
} }  // namespace geo::land
