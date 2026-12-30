// lmT28: paris/venues/seine-musicale.ts, palais-congres.ts (over lmT25's shapes/shell kits, paris_lmt25_shapes.hpp).
// Line-by-line; `// file.ts:N` tags. Kit calls are namespace-qualified (S::, bowl_ts::) so no ADL collisions.
// palais-congres.ts signText is a documented no-op (out.signs side channel).
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "paris_lmt28_museums.hpp"
#include "paris_lmt25_shapes.hpp"
#include "paris_venues_bowl.hpp"
#include "signage.hpp"
#include "models.hpp"
#include "kit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace lmt28 {
namespace venues_ts {
namespace S = ::geo::lmt25::shapes_ts;
namespace B = ::geo::bowl_ts;
using museums_ts::XZ;
constexpr double PI = 3.141592653589793;

// ================================================================ seine-musicale.ts
namespace sm {
constexpr double HX = 169;
constexpr double HZ = 50.9;
inline const std::vector<XZ>& OUTLINE() { static const std::vector<XZ> v = {{169, 11}, {88, 28}, {3, 41}, {-55, 47}, {-120, 51}, {-169, 51}, {-160, 18}, {-135, 24}, {-125, -19}, {-122, -31}, {-157, -40}, {-153, -51}, {66, -1}, {165, -3}}; return v; }
inline const std::vector<XZ>& MASS() { static const std::vector<XZ> v = {{10, -8}, {-5, -18}, {-30, -29}, {-122, -29}, {-122, 22}, {-108, 49}, {-45, 46}, {3, 40}, {8, 18}}; return v; }
inline const Rgb WHITE = {0.93, 0.93, 0.91};
inline const Rgb WHITE_DK = {0.76, 0.76, 0.74};
inline const Rgb GLASS = {0.14, 0.2, 0.25};
inline const Rgb LAWN = {0.3, 0.5, 0.2};
inline const Rgb LAWN2 = {0.34, 0.54, 0.22};
inline const Rgb TIMBER = {0.72, 0.53, 0.3};
inline const Rgb EGG = {0.25, 0.42, 0.5};
inline const Rgb EGG2 = {0.2, 0.36, 0.45};
inline const Rgb PV = {0.24, 0.5, 0.46};
inline const Rgb PV2 = {0.33, 0.6, 0.52};
inline const Rgb STEEL = {0.74, 0.76, 0.78};
inline const Rgb SCREEN = {0.05, 0.06, 0.08};
inline double clampUnit(double v) { return jsMin(jsMax(v, -1), 1); }
}  // namespace sm

// seine-musicale.ts:40
inline void seineMusicale(MeshBuilder& out, const Fit& fit) {
  using namespace sm;
  const double conc = surfaceTag("concrete");
  const double glass = surfaceTag("glass");
  const double metal = surfaceTag("metal");
  const double planks = surfaceTag("planks");
  const double g = B::groundMid(fit);
  const double sx = fit.hx / HX;
  const double sz = fit.hz / HZ;
  const double k = jsMin(sx, sz);
  // :50
  const Ring ring = S::l25_ccw(museums_ts::l28_plan(OUTLINE(), sx, sz));
  const double pH = g + 9;
  S::l25_walls(out, ring, g - 0.5, pH, WHITE, conc);
  capPolygon(out, ring, pH, WHITE_DK, conc);
  for (const S::Edge& e : S::l25_edgesOf(ring)) {
    if (e.L < 8) continue;
    S::sheetE(out, e, 1, e.L - 1, g + 3.2, g + 7.2, 0.06, GLASS, glass);
    S::row(out, e, g + 3.2, 4, 5.5, 0.35, 0.12, WHITE, conc, 1);
    S::sheetE(out, e, 0, e.L, pH - 0.6, pH + 0.4, 0.2, WHITE, conc);
  }
  // :61
  const Ring mass = S::l25_ccw(museums_ts::l28_plan(MASS(), sx, sz));
  const double mH = g + 24;
  S::l25_walls(out, mass, pH, mH, WHITE, conc);
  for (const S::Edge& e : S::l25_edgesOf(mass)) {
    if (e.L < 6) continue;
    S::sheetE(out, e, 1, e.L - 1, g + 12, g + 15, 0.06, GLASS, glass);
    S::sheetE(out, e, 0, e.L, mH - 0.8, mH + 0.2, 0.25, WHITE, conc);
  }
  capPolygon(out, mass, mH, WHITE_DK, conc);
  // :72 the green hill over the auditorium
  const double hx = -67 * sx;
  const double hz = 11 * sz;
  const double a0 = 42 * sx;
  const double b0 = 36 * sz;
  const int n = 48;
  using YF = std::function<double(double)>;
  auto part = [&](double sA, double sB, const YF& Y0, double s2A, double s2B, const YF& Y1, const std::function<Rgb(int)>& c, bool faceOut, double tag) {
    for (int i = 0; i < n; i++) {
      const double t0 = ((double)i / n) * PI * 2;
      const double t1 = ((double)(i + 1) / n) * PI * 2;
      auto P = [&](double A, double Bb, double t, double yy) -> V3 { return {hx + jsCos(t) * A, yy, hz + jsSin(t) * Bb}; };
      const double m = (t0 + t1) / 2;
      B::quadN(out, {P(sA, sB, t0, Y0(t0)), P(sA, sB, t1, Y0(t1)), P(s2A, s2B, t1, Y1(t1)), P(s2A, s2B, t0, Y1(t0))},
               faceOut ? V3{jsCos(m), 0, jsSin(m)} : V3{jsCos(m) * 0.2, 1, jsSin(m) * 0.2}, c(i), tag);
    }
  };
  auto tilt = [](double t) { return 3.2 * jsSin(t); };
  auto cst = [](double y) -> YF { return [y](double) { return y; }; };
  part(a0 + 2, b0 + 2, cst(mH), a0 + 2, b0 + 2, [&](double t) { return mH + 4 + tilt(t) * 0.5; }, [](int) { return WHITE; }, true, conc);
  part(a0 + 2, b0 + 2, [&](double t) { return mH + 4 + tilt(t) * 0.5; }, a0, b0, [&](double t) { return mH + 4.1 + tilt(t) * 0.5; }, [](int) { return WHITE; }, false, conc);
  const double levels[5][2] = {{1, 4.1}, {0.8, 7}, {0.58, 9.6}, {0.36, 11.4}, {0.14, 12.6}};
  for (int l = 0; l + 1 < 5; l++) {
    const double f0 = levels[l][0], y0 = levels[l][1];
    const double f1 = levels[l + 1][0], y1 = levels[l + 1][1];
    part(a0 * f0, b0 * f0, [&](double t) { return mH + y0 + tilt(t) * 0.5 * f0; }, a0 * f1, b0 * f1, [&](double t) { return mH + y1 + tilt(t) * 0.5 * f1; },
         [&](int i) { return ((i + l) % 2) ? LAWN : LAWN2; }, false, 0);
  }
  part(a0 * 0.14, b0 * 0.14, [&](double t) { return mH + 12.6 + tilt(t) * 0.07; }, 0.01, 0.01, cst(mH + 13), [](int) { return LAWN2; }, false, 0);
  // :97
  const double sxw = -122.2 * sx;
  B::quadN(out, {V3{sxw, g + 10, -18 * sz}, V3{sxw, g + 10, 16 * sz}, V3{sxw, g + 22.5, 16 * sz}, V3{sxw, g + 22.5, -18 * sz}}, {-1, 0, 0}, SCREEN, glass);
  // :101 the egg
  const double ex = 23.5 * sx;
  const double ez = 14.5 * sz;
  const double ea = 36 * sx;
  const double eb = 25 * sz;
  const double ec = pH + 12 * jsMax(k, 0.4);
  const double eh = 23;
  auto E = [&](double lat, double lon, double d) -> V3 {
    return {ex + jsCos(lat) * jsCos(lon) * (ea + d), ec + jsSin(lat) * (eh + d), ez + jsCos(lat) * jsSin(lon) * (eb + d)};
  };
  const int rows = 11;
  const int cols = 22;
  auto lat = [&](int i) { return -0.55 + ((PI / 2 + 0.55) * i) / rows; };
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < cols; j++) {
      const double l0 = ((double)j / cols) * PI * 2;
      const double l1 = ((double)(j + 1) / cols) * PI * 2;
      const V3 m = {jsCos(lat(i)) * jsCos(l0), jsSin(lat(i)), jsCos(lat(i)) * jsSin(l0)};
      B::quadN(out, {E(lat(i), l0, 0), E(lat(i), l1, 0), E(lat(i + 1), l1, 0), E(lat(i + 1), l0, 0)}, m, ((i + j) % 2) ? EGG : EGG2, glass);
      const double w = 0.42;
      if (i < rows - 1) {
        strut(out, E(lat(i), l0, 0.25), E(lat(i + 1), l1, 0.25), w, w, TIMBER, planks, false);
        strut(out, E(lat(i), l1, 0.25), E(lat(i + 1), l0, 0.25), w, w, TIMBER, planks, false);
      }
      if (i % 2 == 0) strut(out, E(lat(i), l0, 0.25), E(lat(i), l1, 0.25), w, w, TIMBER, planks, false);
    }
  }
  // :127 the solar sail
  const double face = PI * 0.72;
  const double off = 5;
  const int srows = 16;
  const double sailFoot = pH + 1.4;
  const double peak = g + 50;
  auto Sl = [&](double f, double u) -> V3 {
    const double y = sailFoot + (peak - sailFoot) * f;
    const double q = clampUnit((y - ec) / eh);
    const double rad = std::sqrt(1 - q * q);
    const double half = 0.86 * std::pow(1 - f, 0.6) + 0.005;
    const double lo = face + u * half;
    return {ex + jsCos(lo) * (ea * rad + off), y, ez + jsSin(lo) * (eb * rad + off)};
  };
  for (int r = 0; r < srows; r++) {
    const double f0 = (double)r / srows;
    const double f1 = (double)(r + 1) / srows;
    const double cells = jsMax(1, jsRound(12 * (1 - f0)));
    for (int c = 0; c < (int)cells; c++) {
      const double u0 = -1 + (2 * c) / cells;
      const double u1 = -1 + (2 * (c + 1)) / cells;
      const double mid = face + ((u0 + u1) / 2) * 0.86 * std::pow(1 - f0, 0.6);
      const V3 want = {jsCos(mid), 0.25, jsSin(mid)};
      const std::array<V3, 4> p = {Sl(f0, u0), Sl(f0, u1), Sl(f1, u1), Sl(f1, u0)};
      B::quadN(out, p, want, ((r + c) % 2) ? PV : PV2, glass);
      B::quadN(out, p, {-want[0], -want[1], -want[2]}, STEEL, metal);
    }
    strut(out, Sl(f0, -1), Sl(f1, -1), 0.34, 0.34, STEEL, metal, false);
    strut(out, Sl(f0, 1), Sl(f1, 1), 0.34, 0.34, STEEL, metal, false);
    for (int c = 1; c < (int)cells; c++) strut(out, Sl(f0, -1 + (2 * c) / cells), Sl(f1, -1 + (2 * c) / cells), 0.2, 0.2, STEEL, metal, false);
    for (int c = 0; c < (int)cells; c++) strut(out, Sl(f0, -1 + (2 * c) / cells), Sl(f0, -1 + (2 * (c + 1)) / cells), 0.2, 0.2, STEEL, metal, false);
  }
  auto rail = [&](double t) -> V3 { return {ex + jsCos(t) * (ea + off + 0.5), pH + 1, ez + jsSin(t) * (eb + off + 0.5)}; };
  for (int i = 0; i < 40; i++) strut(out, rail(((double)i / 40) * PI * 2), rail(((double)(i + 1) / 40) * PI * 2), 0.5, 0.6, STEEL, metal, false);
}

// ================================================================ palais-congres.ts
namespace pc {
constexpr double HX = 86.8;
constexpr double HZ = 90.6;
inline const std::vector<XZ>& BLOCK() { static const std::vector<XZ> v = {{-51, -41}, {17, -36}, {53, -41}, {55, -11}, {49, 24}, {39, 53}, {27, 73}, {33, 78}, {25, 90}, {20, 87}, {-1, 82}, {-12, 84}, {-23, 90}, {-31, 78}, {-25, 74}, {-41, 42}, {-51, 7}}; return v; }
inline const std::vector<XZ>& FRONT() { static const std::vector<XZ> v = {{-87, -90}, {-42, -90}, {-42, -85}, {50, -86}, {50, -90}, {87, -90}, {76, -58}, {-76, -58}}; return v; }
inline const Rgb CONC = {0.74, 0.73, 0.69};
inline const Rgb CONC_DK = {0.56, 0.56, 0.54};
inline const Rgb GLASS = {0.15, 0.2, 0.25};
inline const Rgb GLASS2 = {0.22, 0.29, 0.34};
inline const Rgb PANEL = {0.74, 0.75, 0.75};
inline const Rgb PANEL2 = {0.68, 0.69, 0.7};
inline const Rgb ROOF = {0.48, 0.48, 0.47};
inline const Rgb STEEL = {0.36, 0.38, 0.4};
inline double clampY(double y, double lo, double hi) { return jsMin(jsMax(y, lo), hi); }
}  // namespace pc

// palais-congres.ts:41
inline void palaisCongres(MeshBuilder& out, const Fit& fit) {
  using namespace pc;
  const double conc = surfaceTag("concrete");
  const double glass = surfaceTag("glass");
  const double metal = surfaceTag("metal");
  const double g = B::groundMid(fit);
  const double sx = fit.hx / HX;
  const double sz = fit.hz / HZ;
  const double H = g + 40;
  // :50
  const Ring blk = S::l25_ccw(museums_ts::l28_plan(BLOCK(), sx, sz));
  S::l25_walls(out, blk, g - 0.5, H, CONC, conc);
  capPolygon(out, blk, H, ROOF, conc);
  for (const S::Edge& e : S::l25_edgesOf(blk)) {
    if (e.L < 6) continue;
    for (int f = 0; f < 7; f++) {
      const double y = g + 6 + f * 4.8;
      S::sheetE(out, e, 0.8, e.L - 0.8, y, y + 2.4, 0.06, GLASS, glass);
      S::row(out, e, y, 2.4, 3.6, 0.3, 0.12, CONC_DK, conc, 0.8);
    }
  }
  box(out, 0, H + 1.6, 10 * sz, 22 * sx, 1.6, 16 * sz, CONC_DK, conc);
  // :64
  const Ring front = S::l25_ccw(museums_ts::l28_plan(FRONT(), sx, sz));
  const double fH = g + 5;
  S::l25_walls(out, front, g - 0.5, fH, CONC, conc);
  capPolygon(out, front, fH, CONC_DK, conc);
  for (const S::Edge& e : S::l25_edgesOf(front)) {
    if (e.L < 8) continue;
    S::sheetE(out, e, 1, e.L - 1, g + 0.2, g + 3.8, 0.06, GLASS, glass);
    S::row(out, e, g + 0.2, 3.6, 4.8, 0.4, 0.14, PANEL, conc, 1);
  }
  // :75 the tilted glass plane
  const double xs = 66 * sx;
  const double footY = g + 9;
  const double topZ = -41 * sz;
  const int nx = 22;
  const int nr = 9;
  auto P = [&](int i, int r, double off) -> V3 {
    const double x = -xs + (2 * xs * i) / nx;
    const double f = (double)r / nr;
    const double z0 = -66 * sz - 6 * sz * std::pow(x / xs, 2);
    return {x, footY + (H - footY) * f + off, z0 + (topZ - z0) * f - off};
  };
  const V3 want = {0, 0.7, -0.7};
  for (int r = 0; r < nr; r++) {
    for (int i = 0; i < nx; i++) {
      const Rgb c = (i + r) % 3 == 0 ? GLASS2 : GLASS;
      B::quadN(out, {P(i, r, 0), P(i + 1, r, 0), P(i + 1, r + 1, 0), P(i, r + 1, 0)}, want, c, glass);
      B::quadN(out, {P(i, r, -0.5), P(i + 1, r, -0.5), P(i + 1, r + 1, -0.5), P(i, r + 1, -0.5)}, {0, -0.7, 0.7}, PANEL, metal);
    }
  }
  for (int i = 0; i <= nx; i++) strut(out, P(i, 0, 0.12), P(i, nr, 0.12), 0.34, 0.34, STEEL, metal, false);
  for (int r = 0; r <= nr; r++) strut(out, P(0, r, 0.12), P(nx, r, 0.12), 0.26, 0.26, STEEL, metal, false);
  const int ends[2][2] = {{0, -1}, {nx, 1}};
  for (const auto& is : ends) {
    const V3 a = P(is[0], 0, 0);
    const V3 b = P(is[0], nr, 0);
    B::quadN(out, {a, b, V3{b[0], H, 18 * sz}, V3{a[0], footY, 18 * sz}}, {(double)is[1], 0, 0}, CONC, conc);
  }
  box(out, 0, H + 0.4, topZ - 0.2, xs + 0.8, 0.8, 1.6, CONC, conc);
  signText(out, "PALAIS DES CONGRES", 0, H - 3.8, topZ - 4, 3.2, Rgb{0.96, 0.96, 0.94}, M_PI);  // palais-congres.ts:106
  for (int i = 2; i <= nx - 2; i += 3) {
    const V3 a = P(i, 0, -0.5);
    strut(out, {a[0], g, a[2]}, a, 0.9, 0.9, CONC, conc);
  }
  // :112 the cone
  const double cx = -24 * sx;
  const double cz = -50 * sz;
  const double y0 = g + 3;
  const double flare = 0.5;
  auto planeZ = [&](double x, double yy) -> double {
    const double z0p = -66 * sz - 6 * sz * std::pow(x / xs, 2);
    return z0p + (topZ - z0p) * ((yy - footY) / (H - footY));
  };
  auto seam = [&](double a) -> double {
    double lo = y0;
    double hi = H - 2;
    for (int it = 0; it < 18; it++) {
      const double y = (lo + hi) / 2;
      const double r = 2 + (y - y0) * flare;
      if (cz + jsSin(a) * r > planeZ(cx + jsCos(a) * r, y)) lo = y;
      else hi = y;
    }
    return lo;
  };
  auto C = [&](double a, double f) -> V3 {
    const double y = y0 + (seam(a) - y0) * f;
    const double r = 2 + (y - y0) * flare;
    return {cx + jsCos(a) * r, y, cz + jsSin(a) * r};
  };
  const int ns = 28;
  for (int i = 0; i < ns; i++) {
    const double a0 = ((double)i / ns) * PI * 2;
    const double a1 = ((double)(i + 1) / ns) * PI * 2;
    const double m = (a0 + a1) / 2;
    for (int k = 0; k < 4; k++) {
      B::quadN(out, {C(a0, k / 4.0), C(a1, k / 4.0), C(a1, (k + 1) / 4.0), C(a0, (k + 1) / 4.0)}, {jsCos(m), -0.12, jsSin(m)}, ((i + k) % 2) ? PANEL : PANEL2, metal);
    }
    const double proud = 0.18;
    auto R = [&](double a, double f) -> V3 {
      const double y = y0 + (seam(a) - y0) * f;
      const double r = 2 + (y - y0) * flare;
      const double x = cx + jsCos(a) * r * 1.02;
      const double yy = clampY(y, footY, g + 27);
      return {x, yy + proud, planeZ(x, yy) - proud};
    };
    B::quadN(out, {V3{cx, g + 18, planeZ(cx, g + 18) - proud}, R(a0, 1), R(a1, 1), R(a1, 1)}, want, (i % 2) ? PANEL : PANEL2, metal);
    strut(out, R(a0, 1), R(a1, 1), 0.3, 0.3, STEEL, metal, false);
  }
  prism(out, cx, cz, y0 - 0.2, y0, 0.01, 12, STEEL, metal, 2);
  // :160 the stair
  const double sx0 = 22 * sx;
  const double z0 = -90 * sz;
  const double zT = z0 - 11;
  for (int s = 0; s < 14; s++) {
    const double f = (double)s / 14;
    box(out, sx0, g + f * 5 + 0.1, zT + (z0 - zT) * f, 3, 0.1, 0.42, {0.62, 0.62, 0.6}, metal);
  }
  for (double d : {-3.1, 3.1}) {
    strut(out, {sx0 + d, g + 1, zT}, {sx0 + d, fH + 1, z0}, 0.14, 0.14, STEEL, metal, false);
    strut(out, {sx0 + d, g, zT}, {sx0 + d, fH, z0}, 0.3, 0.5, STEEL, metal, false);
  }
}

}  // namespace venues_ts
}  // namespace lmt28
}  // namespace geo
