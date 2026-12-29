// signal_heads.hpp — PORT-ONLY (no TS twin): well modelled traffic lights in place of signal-models.ts's box ones. Paris: a slim grey-green pole at the stop line with the main head, the small
// repeater at a driver's eye level and the R12 pedestrian head; San Francisco: a tapered mast arm over wide streets or a side pole, black or yellow (a junction has one colour) housings with
// tunnel visors, a backplate, the 16-inch countdown head and the push button. One model per kind in the tile's furniture mesh (no draw call of its own); the lit lenses are lamps_port.h's.
// On with `fineSignals = true` (ride_port.cpp); off = the TS's models, which the goldens are made of. Included by downtown_furniture.hpp. Picture: tests/signal_sheet.cpp
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include "models.hpp"

namespace geo {
inline bool fineSignals = false;
namespace sgf {
// ---- tunables (m)
struct HeadSize { double lens, dy, hx, hz, chamfer, visor; };                    // lens radius, between lens middles, half width, half depth, the housing's rounding, the visor's length at the top
constexpr HeadSize US12{0.142, 0.352, 0.172, 0.105, 0.035, 0.27}, FR200{0.098, 0.255, 0.132, 0.085, 0.032, 0.17}, FR_SMALL{0.036, 0.094, 0.05, 0.036, 0.013, 0.05};
TUNE(int, LENS_SIDES, 12); TUNE(int, VISOR_SEGS, 8); TUNE(int, POLE_SIDES, 10);
TUNE(double, DOME, 0.16); TUNE(double, GAP, 0.004); TUNE(double, LAMP_OUT, 0.006); TUNE(double, QUAD_R, 0.105);     // the lens' bulge (of its radius); between the sections; the lit quad before the lens; lamps_port.h's LIGHT_R
constexpr double VISOR_OPEN = 128 * M_PI / 180;                                  // the tunnel visor goes this far down either side
TUNE(double, ARM_Y, 5.75); TUNE(double, ARM_RISE, 0.35); TUNE(double, ARM_FOOT, 5.05); TUNE(double, MAST_TOP, 5.6); TUNE(double, POST_TOP, 3.95); TUNE(double, DOWNTOWN_HEAD_POST_Y, 3.2); TUNE(double, DOWNTOWN_PED, 0.232); TUNE(double, DOWNTOWN_PED_AT, 2.42); TUNE(double, DOWNTOWN_BUTTON_Y, 1.07);
TUNE(double, FR_TOP, 3.12); TUNE(double, FR_HEAD, 2.6); TUNE(double, FR_EYE, 1.55); TUNE(double, FR_PED, 2.02); TUNE(double, FR_PED_D, 0.118); TUNE(double, FR_PED_LENS, 0.1);
inline const Rgb STEEL{0.42, 0.44, 0.45}, STEEL_DARK{0.27, 0.28, 0.29}, BLACK{0.045, 0.048, 0.05}, INSIDE{0.018, 0.018, 0.02}, YELLOW{0.66, 0.40, 0.035}, BORDER{0.9, 0.74, 0.12}, FR_POLE{0.115, 0.15, 0.135}, FR_HOUSING{0.04, 0.047, 0.045}, PLATE{0.82, 0.82, 0.8};
inline const Rgb UNLIT[3] = {{0.17, 0.022, 0.02}, {0.2, 0.115, 0.016}, {0.015, 0.115, 0.065}};

template <class Q> inline void face(Q& o, const V3& a, const V3& b, const V3& c, const V3& d, const V3& out, const Rgb& col) {   // `out`: roughly outward
  V3 u{c[0] - a[0], c[1] - a[1], c[2] - a[2]}, v{d[0] - b[0], d[1] - b[1], d[2] - b[2]}, n{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
  double L = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (L < 1e-12) return; if (n[0] * out[0] + n[1] * out[1] + n[2] * out[2] < 0) L = -L;
  o.quad({{a, b, c, d}}, {n[0] / L, n[1] / L, n[2] / L}, UVQ, col, FIXED);
}
/** an upright box with its four upright edges cut */
template <class Q> inline void block(Q& o, double x, double y0, double y1, double z, double hx, double hz, double ch, const Rgb& c) {
  const double px[8] = {hx - ch, hx, hx, hx - ch, -hx + ch, -hx, -hx, -hx + ch}, pz[8] = {hz, hz - ch, -hz + ch, -hz, -hz, -hz + ch, hz - ch, hz};
  for (int i = 0; i < 8; i++) { const int j = (i + 1) % 8; face(o, V3{x + px[i], y0, z + pz[i]}, V3{x + px[j], y0, z + pz[j]}, V3{x + px[j], y1, z + pz[j]}, V3{x + px[i], y1, z + pz[i]}, V3{px[i] + px[j], 0, pz[i] + pz[j]}, c); }
  for (int s = 0; s < 2; s++) { const double y = s ? y1 : y0; const V3 n{0, s ? 1. : -1., 0}; auto p = [&](int i) { return V3{x + px[i], y, z + pz[i]}; }; face(o, p(0), p(1), p(6), p(7), n, c); face(o, p(1), p(2), p(5), p(6), n, c); face(o, p(2), p(3), p(4), p(5), n, c); }
}
/** a bulging lens: facets of two shades, so an unlit one is glass too */
template <class Q> inline void lens(Q& o, double x, double y, double z, double r, const Rgb& c) {
  auto p = [&](int i, double k) { const double a = i * 2 * M_PI / LENS_SIDES; return V3{x + std::cos(a) * r * k, y + std::sin(a) * r * k, z + r * DOME * (1 - k * k)}; };
  for (int i = 0; i < LENS_SIDES; i++) { const double s = i % 2 ? 1.25 : 0.85; const Rgb a{c[0] * s, c[1] * s, c[2] * s}, b{c[0] * (2.1 - s) * 0.8, c[1] * (2.1 - s) * 0.8, c[2] * (2.1 - s) * 0.8}; face(o, p(i, 0.6), p(i, 1), p(i + 1, 1), p(i + 1, 0.6), V3{0, 0, 1}, a); if (i % 2 == 0) face(o, p(0, 0), p(i, 0.6), p(i + 1, 0.6), p(i + 2, 0.6), V3{0, 0, 1}, b); }
}
/** the tunnel visor round a lens, long above and short below */
template <class Q> inline void hood(Q& o, double x, double y, double z, double r, double depth, const Rgb& c) {
  auto p = [&](int i, double f) { const double a = -VISOR_OPEN + 2 * VISOR_OPEN * i / VISOR_SEGS, d = depth * (0.42 + 0.58 * std::pow(std::max(0.0, std::cos(a * 0.62)), 1.2)); return V3{x + std::sin(a) * r, y + std::cos(a) * r - f * d * 0.06, z + f * d}; };
  for (int i = 0; i < VISOR_SEGS; i++) { const double a = -VISOR_OPEN + 2 * VISOR_OPEN * (i + 0.5) / VISOR_SEGS; const V3 n{std::sin(a), std::cos(a), 0}, m{-n[0], -n[1], 0}; face(o, p(i, 0), p(i + 1, 0), p(i + 1, 1), p(i, 1), n, c); face(o, p(i, 0), p(i + 1, 0), p(i + 1, 1), p(i, 1), m, INSIDE); }
}
template <class Q> inline void head(Q& o, double x, double y, double z, const HeadSize& h, const Rgb& c, bool plate) {
  for (int i = 0; i < 3; i++) {
    const double ly = y + (1 - i) * h.dy, f = z + h.hz; block(o, x, ly - h.dy / 2 + GAP, ly + h.dy / 2 - GAP, z, h.hx, h.hz, h.chamfer, c);
    lens(o, x, ly, f + 0.003, h.lens, UNLIT[i]); hood(o, x, ly, f, h.lens * 1.1, h.visor, c);
  }
  block(o, x, y - 1.5 * h.dy, y + 1.5 * h.dy, z - h.hz * 0.3, h.hx * 0.8, h.hz * 0.5, h.chamfer * 0.4, BLACK);   // (seen in the gaps between the sections)
  if (!plate) return;
  const double X = h.hx + 0.13, Y = 1.5 * h.dy + 0.13, k = 0.07, zp = z - h.hz * 0.4, w = 0.045;
  auto ring = [&](double e, double zz, int i) { const double ax = X - e, ay = Y - e, q = k; const double px[8] = {ax, ax, ax - q, -ax + q, -ax, -ax, -ax + q, ax - q}, py[8] = {-ay + q, ay - q, ay, ay, ay - q, -ay + q, -ay, -ay}; return V3{x + px[i % 8], y + py[i % 8], zz}; };
  for (int s = 0; s < 2; s++) { const double zz = zp + (s ? 0.004 : -0.004); const V3 n{0, 0, s ? 1. : -1.}; auto p = [&](int i) { return ring(0, zz, i); }; face(o, p(0), p(1), p(4), p(5), n, BLACK); face(o, p(1), p(2), p(3), p(4), n, BLACK); face(o, p(5), p(6), p(7), p(0), n, BLACK); }
  for (int i = 0; i < 8; i++) face(o, ring(0, zp + 0.007, i), ring(0, zp + 0.007, i + 1), ring(w, zp + 0.007, i + 1), ring(w, zp + 0.007, i), V3{0, 0, 1}, BORDER);
}
}  // namespace sgf
}  // namespace geo
