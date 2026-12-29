#pragma once
// kiosk_racks.hpp — what a Paris news kiosk sells: covers in overlapping rows, papers on the counter, postcards, the gilt signs. One textured mesh a tile (affiches_port.h), page public/affiches/kiosk.webp
// (made by build/live/kiosk/covers.py: 10 x 9 cells). The shell is boulevardKiosk() in furniture_fine2.hpp: the sizes in namespace newskiosk are shared by both.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "mesh_builder.hpp"
#include "tune.hpp"

namespace geo::newskiosk {
constexpr double HALF = 1.15, LONG = .68, CUT = 1.294, SHORT = .332;   // an octagon: its four great faces stand HALF from the middle and are LONG to each side, the four narrow ones CUT and SHORT
constexpr double OPEN = .62, SILL = .82, HEAD = 2.20, BACK = .42, WING = .62, WING_A = .56;   // the open bay toward +z, its back wall, the two wings and how far they swing forward, rad
constexpr int COLS = 10, ROWS = 9, MAGS = 75, PAPER0 = 75, PAPERS = 8, LAMP = 83, SIGNS = 84, CARDS = 85, EDGE = 87;
TUNE(double, TILT, .035); TUNE(double, CURL, .010);   // rad; m a cover bows out in its middle
constexpr double POST_X = -.80, POST_Z = HALF + .62;   // the turning stand of postcards
constexpr double INSET = .012;   // of a cell, so that the neighbour never shows

namespace roundhut {   // San Francisco's round kiosk (furniture_fine2.hpp roundKiosk): its radius, the half angle of its opening, the doors and their swing, the posters' half width; the page kiosk-sf.webp
constexpr double R = .825, OA = 1.05, HX = .716, HZ = .410, SILL = .84, HEAD = 2.24, BACK = -.30, WA = .50, DOOR = .74, PW = .50; constexpr int MAGS = 60, FLOWERS = 60, SNACKS = 64, COFFEE = 66, GIFTS = 68, MAPS = 71;
}
struct Racks {
  MeshBuilder& o; double x, y, z, c, s; uint32_t r; int faces = 0, mags = MAGS;
  Racks(MeshBuilder& out, double x_, double y_, double z_, double nx, double nz, double seed) : o(out), x(x_), y(y_), z(z_), c(nz), s(nx), r((uint32_t)(int64_t)std::fabs(seed) * 2654435761u + 77u) { for (int k = 0; k < 4; k++) dice(); }
  double dice() { r = r * 1664525u + 1013904223u; return (r >> 8) / 16777216.0; }
  V3 out(V3 p) const { return {x + p[0] * c + p[2] * s, y + p[1], z + p[2] * c - p[0] * s}; }
  V3 dir(V3 p) const { return {p[0] * c + p[2] * s, p[1], p[2] * c - p[0] * s}; }
  /** a board: o its middle, a which way it faces (0: +z), lean: how far it lies back, rad. at(u, v, n): u to the reader's right, v up it, n off it */
  struct Board { double x, y, z, a, lean; V3 n() const { return {std::sin(a) * std::cos(lean), std::sin(lean), std::cos(a) * std::cos(lean)}; }
    V3 at(double u, double v, double d) const { const double f = -v * std::sin(lean) + d * std::cos(lean), h = v * std::cos(lean) + d * std::sin(lean); return {x - u * std::cos(a) + f * std::sin(a), y + h, z + u * std::sin(a) + f * std::cos(a)}; } };
  /** a sheet w x h round (u, v), showing the part v0..v1 (0 the foot) and u0..u1 of a cell; bow: in two halves, its middle standing out */
  void sheet(const Board& b, double u, double v, double d, double w, double h, int cell, double tilt = 0, double v0 = 0, double v1 = 1, double bow = 0, double u0 = 0, double u1 = 1) {
    const double cs = std::cos(tilt), sn = std::sin(tilt); const auto P = [&](double a, double e, double k) { const double q = a * w / 2, t = e * h / 2; return out(b.at(u + q * cs - t * sn, v + q * sn + t * cs, d + k)); };
    const auto U = [&](double a) { return (cell % COLS + INSET + (u0 + (u1 - u0) * a) * (1 - 2 * INSET)) / COLS; }; const auto W = [&](double e) { return 1 - (cell / COLS + 1 - INSET - (v0 + (v1 - v0) * e) * (1 - 2 * INSET)) / ROWS; }; const V3 n = dir(b.n());
    const int m = bow != 0 ? 2 : 1; for (int k = 0; k < m; k++) { const double a = (double)k / m, e = (k + 1.0) / m, ka = m == 2 && k == 1 ? bow : 0, ke = m == 2 && k == 0 ? bow : 0;
      o.quad({P(a * 2 - 1, -1, ka), P(e * 2 - 1, -1, ke), P(e * 2 - 1, 1, ke), P(a * 2 - 1, 1, ka)}, n, {{{U(a), W(0)}, {U(e), W(0)}, {U(e), W(1)}, {U(a), W(1)}}}, {1, 1, 1}, 0); }
    faces += m;
  }
  /** rows of covers: only what shows of each is drawn; the lowest `whole` rows are seen entire. The covers go by subject along a row (their order on the page), some lie there twice */
  void rack(const Board& b, double wide, int cols, int rows, double step, double h, int whole) {
    const double w = h * .753, du = cols > 1 ? (wide - w) / (cols - 1) : 0; double v = 0; int cell = (int)(dice() * mags);
    for (int j = 0; j < rows; j++) { const bool all = j < whole; const double show = all ? 1 : std::min(1.0, step / h + .16), hh = h * show; if (j % 2 == 0) cell = (int)(dice() * mags);
      for (int i = 0; i < cols; i++) { if (dice() > .16) cell = (cell + 1) % mags; if (dice() < .035) continue;
        sheet(b, -wide / 2 + w / 2 + du * i + (dice() - .5) * .012, v + h - hh / 2 + (dice() - .5) * .016, .012 + (rows - j) * .011 + (i % 3) * .003, w, hh, cell, (dice() - .5) * 2 * TILT, 1 - show, 1, CURL * (.3 + dice())); }
      v += all && j + 1 < whole ? h + .02 : step; }
  }
  void pile(double px, double pz, double turn, double tall, int cell) {   // folded papers: the upper half of the front page, the cut edges all round
    const double w = .33, d = .25; const double top = SILL + .03 + tall; const Board b{px, top, pz, turn, M_PI / 2}; sheet(b, 0, 0, 0, w, d, cell, 0, .46, 1);
    for (int k = 0; k < 4; k++) { const double a = turn + k * M_PI / 2, f = k % 2 ? w / 2 : d / 2; sheet({px + std::sin(a) * f, top - tall / 2, pz + std::cos(a) * f, a, 0}, 0, 0, 0, k % 2 ? d : w, tall, EDGE, 0, 0, std::min(1.0, tall * 5)); }
  }
  void sign(const Board& b, double w, double h, int k) { sheet(b, 0, 0, 0, w, h, SIGNS, 0, 1 - (k + 1) / 6.0, 1 - k / 6.0); }
  int all() {
    const double A = M_PI / 4; rack({0, .98, BACK + .10, 0, .05}, 1.26, 7, 8, .130, .28, 0);
    sheet({0, HEAD - .03, .78, 0, -M_PI / 2}, 0, 0, 0, .80, .16, LAMP);   // the light under the ceiling
    for (int k : {-1, 1}) {   // the wings: hinged at the corners, their inner sides full
      const double hx = k * (LONG + .05), hz = HALF + .05, mx = hx + k * std::cos(WING_A) * WING / 2 - k * std::sin(WING_A) * .05, mz = hz + std::sin(WING_A) * WING / 2 + std::cos(WING_A) * .05, a = -k * WING_A; rack({mx, .42, mz, a, .02}, WING - .06, 3, 9, .155, .28, 2);
    }
    rack({0, .20, HALF + .30, 0, .42}, 1.30, 6, 2, .30, .28, 2);   // the sloping stand under the counter, covers whole
    for (int k = 0; k < 4; k++) pile(-.50 + k * .345, HALF + .06 + dice() * .02, (dice() - .5) * .14, .025 + .10 * dice(), PAPER0 + (int)(dice() * PAPERS));
    const double sx = POST_X, tw = dice() * M_PI; for (int k = 0; k < 4; k++) { const double a = tw + k * M_PI / 2; sheet({sx + .115 * std::sin(a), 1.22, POST_Z + .115 * std::cos(a), a, 0}, 0, 0, 0, .225, .62, CARDS + (k & 1)); }   // postcards on their turning stand

    for (int k : {1, 3, 5, 7}) { const double a = k * A, q = CUT + .030; rack({q * std::sin(a), .80, q * std::cos(a), a, 0}, .54, 2, 4, .33, .30, 4); }   // behind glass on the narrow faces
    for (int k = 0; k < 8; k++) { const double a = k * A, q = (k % 2 ? CUT : HALF) + .062; sign({q * std::sin(a), 2.385, q * std::cos(a), a, 0}, k % 2 ? .56 : 1.0, k % 2 ? .125 : .19, k == 0 ? 0 : k % 2 ? 1 + 2 * (int)(dice() * 2) : (int)(dice() * 6)); }
    return faces;
  }
  /** a shelf front of goods: cells side by side from `first`, `count` kinds */
  void goods(const Board& b, double wide, double h, int n, int rows, int first, int count) { for (int j = 0; j < rows; j++) for (int i = 0; i < n; i++) sheet(b, -wide / 2 + wide * (i + .5) / n, h * (j + .5) / rows, .014, wide / n - .01, h / rows - .02, first + (int)(dice() * count) % count); }
  /** San Francisco: more than half sell papers; the others flowers, coffee, or snacks and souvenirs, as the rolled kind says */
  int allRacks() {
    using namespace roundhut; mags = roundhut::MAGS; const double what = dice(); const int k = what < .58 ? 0 : what < .74 ? 1 : what < .87 ? 2 : 3; const Board back{0, roundhut::SILL + .08, roundhut::BACK + .02, 0, .04}; const double DH = 1.80;
    const auto door = [&](int s) { const double c = std::cos(WA), n = std::sin(WA), mx = s * HX + s * c * DOOR / 2 - s * n * .022, mz = HZ + n * DOOR / 2 + c * .022; return Board{mx, .32, mz, -s * WA, .02}; };
    if (k == 0) { rack(back, 1.30, 7, 8, .140, .28, 0); for (int s : {-1, 1}) rack(door(s), DOOR - .06, 3, 10, .160, .28, 2); for (int j = 0; j < 3; j++) pile(-.42 + j * .42, .33, (dice() - .5) * .12, .03 + .09 * dice(), PAPER0 + (int)(dice() * PAPERS)); }
    else if (k == 1) { goods(back, 1.34, 1.28, 3, 2, FLOWERS, 4); for (int s : {-1, 1}) goods(door(s), DOOR - .06, DH, 2, 4, FLOWERS, 4); goods({0, roundhut::SILL + .02, .46, 0, .9}, 1.30, .42, 4, 1, FLOWERS, 4); }
    else if (k == 2) { goods(back, 1.34, 1.28, 2, 1, COFFEE, 2); goods(door(-1), DOOR - .06, DH, 1, 2, COFFEE, 2); rack(door(1), DOOR - .06, 3, 10, .160, .28, 2); }
    else { goods(back, 1.34, 1.28, 3, 2, GIFTS, 3); goods(door(-1), DOOR - .06, DH, 1, 2, SNACKS, 2); goods(door(1), DOOR - .06, DH, 2, 4, MAPS, 4); }
    sheet({0, roundhut::HEAD - .02, .10, 0, -M_PI / 2}, 0, 0, 0, .80, .16, LAMP);
    for (int j = 0; j < 5; j++) { const double a = (j - 2) * .33, q = .16; const Board b{std::sin(a) * (R + .012), 2.72, std::cos(a) * (R + .012), a, 0}; const int strip = k == 0 ? 0 : k; sheet(b, 0, 0, 0, 2 * (R + .012) * std::tan(q + .005), .30, SIGNS, 0, 1 - (strip + 1) / 6.0, 1 - strip / 6.0, 0, (4 - j) / 5., (5 - j) / 5.); }   // the sign bends round the drum
    return faces;
  }

};
/** x, z, the ground's height, where the open side looks */
inline int racks(MeshBuilder& out, double x, double ground, double z, double nx, double nz, double seed) { return Racks(out, x, ground, z, nx, nz, seed).all(); }
inline int racksRound(MeshBuilder& out, double x, double ground, double z, double nx, double nz, double seed) { return Racks(out, x, ground, z, nx, nz, seed).allRacks(); }
}  // namespace geo::kiosk
