// lmT16: sf/hallidie-plaza.ts (hallidiePlaza). Line-by-line; `// hallidie-plaza.ts:N` tags. signText() is a documented no-op.
// Names live in geo::lmt16::hallidie_ts.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt16 {
namespace hallidie_ts {

using P = std::array<double, 2>;
inline const Rgb BRICK{0.6, 0.3, 0.24};  // hallidie-plaza.ts:10
inline const Rgb BRICK_LOW{0.47, 0.23, 0.19};
inline const Rgb GRANITE{0.74, 0.72, 0.68};
inline const Rgb RAIL{0.24, 0.2, 0.16};
inline const Rgb PLANT{0.26, 0.42, 0.22};
inline const Rgb VOID_C{0.06, 0.06, 0.07};
inline const Rgb TREAD{0.66, 0.65, 0.62};
inline const Rgb STEEL{0.71, 0.70, 0.66};
inline const Rgb PERF{0.6, 0.61, 0.6};
inline const Rgb GLASS{0.3, 0.38, 0.42};
inline const Rgb BART_BLUE{0.1, 0.36, 0.7};
inline const Rgb MUNI_RED{0.78, 0.15, 0.15};

inline const std::vector<P> EAST_ALL = {{3.5, 6}, {11, -1}, {13.8, -3.8}, {49.6, 32}, {49, 36}, {45, 39}, {26, 36.5}, {10, 33.5}, {-4, 31},
  {-5, 26}, {-4.5, 20}, {-3.5, 14}, {0, 9}};
inline const std::vector<P> EAST_LOW = {{3.5, 6}, {11, -1}, {13.8, -3.8}, {36.6, 19}, {36, 25}, {36, 27}, {35, 28}, {15, 25}, {8, 18}, {9, 11}, {6, 8}};
inline const std::vector<P> WEST_ALL = {{-27, 0}, {-15, -11}, {-6, -18}, {-1, -24}, {-9, -32}, {-19, -42}, {-24, -38}, {-29, -2}};
inline const std::vector<P> WEST_LOW = {{-3, -15}, {-7, -12}, {-10, -8}, {-14, -12}, {-18, -16}, {-17, -26}, {-16, -27}, {-3, -27}, {-1, -24}, {-6, -18}};

struct Rim { std::vector<P> line; double side; double reach; double T = 0.4; double curb = 0.6; };  // hallidie-plaza.ts:31 (T, curb default as rim()'s parameters)
inline const std::vector<Rim> RIMS = {
  {{{11, -1}, {13.8, -3.8}, {49.6, 32}}, -1, 8, 1.3, 1.0},
  {{{-2, 24}, {7, 29}, {36, 33.6}}, 1, 3},
  {{{4, 7}, {-5, 16}, {-6, 23}}, 1, 4},
  {{{-26, 1}, {-23, -2}, {-14, -11}}, 1, 4},
  {{{-7, -18}, {-1, -24}, {-9, -32}, {-19, -42}}, 1, 4},
  {{{-26.5, -4.5}, {-21, -32}, {-22, -34}}, -1, 3},
};
inline const std::vector<std::vector<P>> PLANTERS = {{{0, 16}, {10, 25}, {34, 29.6}}, {{-18, -31}, {-22, -11}}};  // hallidie-plaza.ts:39
struct Flight { P top, foot; double w; };
inline const std::vector<Flight> FLIGHTS = {  // hallidie-plaza.ts:43
  {{-2, 16}, {6, 8}, 3.5}, {{-4, 24}, {-4, 19}, 3}, {{42, 33}, {35, 27}, 4},
  {{-27, 0}, {-24, -3}, 3}, {{-21, -6}, {-14, -12}, 3}, {{-18, -34}, {-13, -29}, 3}, {{-22, -37}, {-19, -35}, 2.5},
};
inline const std::vector<std::array<P, 2>> ESCALATORS = {{{{49, 35.5}, {37, 23.5}}}, {{{-20.5, -40.5}, {-10.5, -30.5}}}};  // hallidie-plaza.ts:47

// hallidie-plaza.ts:49
inline std::vector<std::array<P, 2>> pieces(const std::vector<P>& line, double step = 2) {
  std::vector<std::array<P, 2>> out;
  for (size_t i = 1; i < line.size(); i++) {
    const P a = line[i - 1], b = line[i];
    const int n = (int)jsMax(1, std::ceil(jsHypot({b[0] - a[0], b[1] - a[1]}) / step));
    for (int k = 0; k < n; k++) {
      const double t0 = (double)k / n, t1 = (double)(k + 1) / n;
      out.push_back({{{a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0}, {a[0] + (b[0] - a[0]) * t1, a[1] + (b[1] - a[1]) * t1}}});
    }
  }
  return out;
}

// hallidie-plaza.ts:60
inline Ring ringOf(const std::vector<P>& r) { Ring o; for (const P& p : r) o.push_back({p[0], p[1]}); return o; }
// hallidie-plaza.ts:62
inline double ground(const Fit& fit, double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : 0; }

// hallidie-plaza.ts:64
inline void upright(MeshBuilder& out, const Fit& fit, double cx, double cz, const std::function<void()>& draw) {
  const size_t i0 = out.positions.size();
  draw();
  if (!fit.groundAt) return;
  const double g0 = ground(fit, cx, cz);
  for (size_t i = i0; i < out.positions.size(); i += 3) out.positions[i + 1] += g0 - ground(fit, out.positions[i], out.positions[i + 2]);
}

// hallidie-plaza.ts:72
inline void band(MeshBuilder& out, const P& a, const P& b, double a0, double a1, double b0, double b1, const V3& n, const Rgb& c, double tag) {
  out.quad({{{a[0], a0, a[1]}, {b[0], b0, b[1]}, {b[0], b1, b[1]}, {a[0], a1, a[1]}}}, n, UVQ, c, tag);
}

// hallidie-plaza.ts:100
inline void anchor(MeshBuilder& out, const Fit& fit, size_t i0, double ox, double oz) {
  if (!fit.groundAt) return;
  for (size_t i = i0; i < out.positions.size(); i += 3) {
    const double x = out.positions[i], z = out.positions[i + 2];
    out.positions[i + 1] += ground(fit, x + ox, z + oz) - ground(fit, x, z);
  }
}

// hallidie-plaza.ts:76
inline void rim(MeshBuilder& out, const Fit& fit, const std::vector<P>& line, double side, double reach, double T = 0.4, double CURB = 0.6) {
  const double granite = surfaceTag("granite");
  const double IN = 4, RAIL_UP = CURB > 0.8 ? 0.35 : 0.5;
  for (const auto& ab : pieces(line)) {
    const P a = ab[0], b = ab[1];
    const double dx = b[0] - a[0], dz = b[1] - a[1], L = jsHypot({dx, dz});
    const double nx = (-dz / L) * side, nz = (dx / L) * side;
    const auto top = [&](const P& p) -> double { return jsMax(0, ground(fit, p[0] + nx * reach, p[1] + nz * reach) - ground(fit, p[0] - nx * IN, p[1] - nz * IN)); };
    const double ta = top(a), tb = top(b);
    const P ao{a[0] + nx * T, a[1] + nz * T}, bo{b[0] + nx * T, b[1] + nz * T};
    const V3 inward{-nx, 0, -nz}, outward{nx, 0, nz};
    const size_t i0 = out.positions.size();
    band(out, a, b, 0, ta + CURB, 0, tb + CURB, inward, GRANITE, granite);
    band(out, ao, bo, ta, ta + CURB, tb, tb + CURB, outward, GRANITE, granite);
    out.quad({{{a[0], ta + CURB, a[1]}, {b[0], tb + CURB, b[1]}, {bo[0], tb + CURB, bo[1]}, {ao[0], ta + CURB, ao[1]}}}, {0, 1, 0}, UVQ, GRANITE, granite);
    const P m{a[0] + nx * 0.2, a[1] + nz * 0.2}, mb{b[0] + nx * 0.2, b[1] + nz * 0.2};
    strut(out, {m[0], ta + CURB + RAIL_UP, m[1]}, {mb[0], tb + CURB + RAIL_UP, mb[1]}, 0.07, 0.06, RAIL);
    strut(out, {m[0], ta + CURB + RAIL_UP * 0.55, m[1]}, {mb[0], tb + CURB + RAIL_UP * 0.55, mb[1]}, 0.04, 0.04, RAIL);
    box(out, m[0], ta + CURB + RAIL_UP / 2, m[1], 0.03, RAIL_UP / 2, 0.03, RAIL, FIXED);
    anchor(out, fit, i0, -nx * IN, -nz * IN);
  }
}

// hallidie-plaza.ts:108
inline double streetOver(const Fit& fit, const P& p, const P& n, double reach = 6) {
  return jsMax(0, ground(fit, p[0] + n[0] * reach, p[1] + n[1] * reach) - ground(fit, p[0] - n[0] * 4, p[1] - n[1] * 4));
}

// hallidie-plaza.ts:112
inline void planter(MeshBuilder& out, const std::vector<P>& line) {
  const double conc = surfaceTag("concrete"), leaf = surfaceTag("foliage");
  for (const auto& ab : pieces(line)) {
    const P a = ab[0], b = ab[1];
    const double dx = b[0] - a[0], dz = b[1] - a[1], L = jsHypot({dx, dz});
    const double nx = -dz / L, nz = dx / L;
    strut(out, {a[0], 0.35, a[1]}, {b[0], 0.35, b[1]}, 0.3, 0.7, GRANITE, conc);
    strut(out, {a[0] + nx * 0.9, 0.75, a[1] + nz * 0.9}, {b[0] + nx * 0.9, 0.75, b[1] + nz * 0.9}, 1.4, 0.5, PLANT, leaf);
  }
}

// hallidie-plaza.ts:122
inline void flight(MeshBuilder& out, const P& top, const P& foot, double w) {
  const double dx = foot[0] - top[0], dz = foot[1] - top[1], L = jsHypot({dx, dz});
  const double ux = dx / L, uz = dz / L, nx = -uz, nz = ux;
  const double conc = surfaceTag("concrete");
  strut(out, {top[0], 0.24, top[1]}, {foot[0], 0.24, foot[1]}, w, 0.04, {0.5, 0.49, 0.47}, conc);
  const double n = jsMax(3, jsRound(L / 0.34));
  for (int k = 0; k < n; k++) {
    const double t = (k + 0.5) / n;
    const double cx = top[0] + dx * t, cz = top[1] + dz * t;
    strut(out, {cx - nx * (w / 2 - 0.1), 0.33, cz - nz * (w / 2 - 0.1)}, {cx + nx * (w / 2 - 0.1), 0.33, cz + nz * (w / 2 - 0.1)}, 0.1, 0.05, TREAD, conc);
  }
  for (double s : {-1.0, 1.0}) {
    const double ox = nx * s * (w / 2), oz = nz * s * (w / 2);
    strut(out, {top[0] + ox, 1.05, top[1] + oz}, {foot[0] + ox, 1.05, foot[1] + oz}, 0.05, 0.05, RAIL);
    for (double t : {0.0, 0.5, 1.0}) box(out, top[0] + ox + dx * t, 0.65, top[1] + oz + dz * t, 0.025, 0.4, 0.025, RAIL, FIXED);
  }
}

// hallidie-plaza.ts:137
inline void escalators(MeshBuilder& out, const P& street, const P& floor) {
  const double dx = floor[0] - street[0], dz = floor[1] - street[1], L = jsHypot({dx, dz});
  const double nx = -dz / L, nz = dx / L;
  const double granite = surfaceTag("granite"), metal = surfaceTag("metal");
  strut(out, {street[0], 0.45, street[1]}, {floor[0], 0.45, floor[1]}, 3.6, 0.04, VOID_C, FIXED);
  for (double s : {-0.85, 0.85}) {
    const double ox = nx * s, oz = nz * s;
    strut(out, {street[0] + ox, 0.53, street[1] + oz}, {floor[0] + ox, 0.53, floor[1] + oz}, 1.0, 0.06, {0.42, 0.43, 0.44}, metal);
    for (double e : {-0.6, 0.6}) {
      const double bx = nx * (s + e), bz = nz * (s + e);
      strut(out, {street[0] + bx, 0.62, street[1] + bz}, {floor[0] + bx, 0.62, floor[1] + bz}, 0.12, 0.56, STEEL, metal);
      strut(out, {street[0] + bx, 0.95, street[1] + bz}, {floor[0] + bx, 0.95, floor[1] + bz}, 0.09, 0.08, {0.08, 0.08, 0.09}, FIXED);
    }
  }
  for (double s : {-1.0, 1.0}) {
    const double ox = nx * s * 2.0, oz = nz * s * 2.0;
    for (const auto& ab : pieces({{street[0] + ox, street[1] + oz}, {floor[0] + ox, floor[1] + oz}}, 2.5)) {
      const P a = ab[0], b = ab[1];
      strut(out, {a[0], 0.45, a[1]}, {b[0], 0.45, b[1]}, 0.35, 0.9, GRANITE, granite);
      strut(out, {a[0], 1.12, a[1]}, {b[0], 1.12, b[1]}, 0.07, 0.06, RAIL);
    }
  }
}

// hallidie-plaza.ts:158 pylon: the 'BART' / name sign texts are documented no-ops
inline void pylon(MeshBuilder& out, const Fit& fit, double x, double z, double heading, const char* name) {
  const double metal = surfaceTag("metal");
  const double fx = jsSin(heading), fz = jsCos(heading);
  const double g = ground(fit, x, z);
  const Rgb WHITE{0.95, 0.95, 0.93};  // hallidie-plaza.ts:49
  upright(out, fit, x, z, [&]() {
    prism(out, x, z, 0, 4.2, 0.32, 4, STEEL, metal);
    for (double s : {1.0, -1.0}) {
      box(out, x + fx * 0.25 * s, 3.55, z + fz * 0.25 * s, 0.24, 0.32, 0.24, BART_BLUE, EMIT);
      box(out, x + fx * 0.25 * s, 3.05, z + fz * 0.25 * s, 0.24, 0.1, 0.24, MUNI_RED, EMIT);
    }
  });
  for (double s : {1.0, -1.0}) {  // hallidie-plaza.ts:243 (signs are not draped with the mesh: the ground goes into their height)
    const double px = x + fx * 0.5 * s, pz = z + fz * 0.5 * s, h = s > 0 ? heading : heading + M_PI;
    { SignTextOpts o; o.lit = true; o.heading = h; signText(out, "BART", px, g + 3.55, pz, 0.2, WHITE, o); }
    signText(out, name, px, g + 2.3, pz, 0.22, Rgb{0.15, 0.16, 0.17}, h);
  }
}

// hallidie-plaza.ts:174 concourseDoors (POWELL ST STATION signText: no-op)
inline void concourseDoors(MeshBuilder& out, const Fit& fit, double x, double z, double heading, double w) {
  const double granite = surfaceTag("granite"), glass = surfaceTag("glass"), metal = surfaceTag("metal");
  const double fx = jsSin(heading), fz = jsCos(heading), tx = fz, tz = -fx;
  const auto at = [&](double u, double y, double f) -> V3 { return {x + tx * u + fx * f, y, z + tz * u + fz * f}; };
  const double H = jsMax(2.8, streetOver(fit, {x, z}, {-fx, -fz}) + 1.0);
  const double g = ground(fit, x + fx * 0.6, z + fz * 0.6);  // :259
  const Rgb WHITE{0.95, 0.95, 0.93};  // hallidie-plaza.ts:49
  upright(out, fit, x + fx * 0.6, z + fz * 0.6, [&]() {
    for (double s : {-1.0, 1.0}) strut(out, at(s * (w / 2 + 0.3), 0, 0.2), at(s * (w / 2 + 0.3), H, 0.2), 0.6, 0.4, GRANITE, granite);
    strut(out, at(-w / 2 - 0.6, (2.3 + H) / 2, 0.2), at(w / 2 + 0.6, (2.3 + H) / 2, 0.2), 0.4, H - 2.3, GRANITE, granite);
    strut(out, at(-w / 2, 1.15, 0.03), at(w / 2, 1.15, 0.03), 0.06, 2.3, VOID_C, FIXED);
    strut(out, at(-w / 2, 1.1, 0.12), at(w / 2, 1.1, 0.12), 0.03, 2.2, GLASS, glass);
    const double n = jsMax(2, jsRound(w / 1.2));
    for (int k = 0; k <= n; k++) strut(out, at(-w / 2 + (k * w) / n, 0, 0.15), at(-w / 2 + (k * w) / n, 2.2, 0.15), 0.06, 0.06, STEEL, metal);
    strut(out, at(-w / 2, 2.22, 0.15), at(w / 2, 2.22, 0.15), 0.06, 0.08, STEEL, metal);
    const V3 bq = at(w / 2 - 0.1, 0, 0.42);
    box(out, bq[0], (2.3 + H) / 2, bq[2], 0.2, 0.2, 0.02, BART_BLUE, EMIT);
  });
  const V3 sq = at(-0.4, 0, 0.42);  // :273 the station's name on the lintel, lit
  { SignTextOpts o; o.lit = true; o.heading = heading; signText(out, "POWELL ST STATION", sq[0], g + (2.3 + H) / 2, sq[2], 0.26, WHITE, o); }
}

// hallidie-plaza.ts:205
inline void lift(MeshBuilder& out, const Fit& fit, double x, double z, double heading, double wall) {
  const double metal = surfaceTag("metal"), glass = surfaceTag("glass");
  const double r = 1.35;
  const double fx = jsSin(heading), fz = jsCos(heading), tx = fz, tz = -fx;
  const auto at = [&](double u, double f) -> P { return {x + tx * u + fx * f, z + tz * u + fz * f}; };
  const double deck = streetOver(fit, {x, z}, {-fx, -fz}, 9);
  const double span = (wall - (x - z)) / M_SQRT2 - r + 0.4;
  const double H = jsMax(5.2, deck + 3.2);
  upright(out, fit, x, z, [&]() {
    for (const auto& uf : {P{-r, -r}, P{r, -r}, P{r, r}, P{-r, r}}) {
      const P pq = at(uf[0], uf[1]);
      box(out, pq[0], H / 2, pq[1], 0.09, H / 2, 0.09, STEEL, metal);
    }
    const std::array<std::array<P, 2>, 3> sides = {{{{{-r, -r}, {r, -r}}}, {{{r, -r}, {r, r}}}, {{{-r, r}, {-r, -r}}}}};
    const double bands = jsRound(H / 1.25);
    for (const auto& ab : sides) {
      const P A = at(ab[0][0], ab[0][1]), B = at(ab[1][0], ab[1][1]);
      for (int k = 0; k < bands; k++) {
        const double y0 = 0.1 + (k * (H - 0.1)) / bands, hh = (H - 0.1) / bands;
        strut(out, {A[0], y0 + hh / 2, A[1]}, {B[0], y0 + hh / 2, B[1]}, 0.05, hh - 0.1, PERF, metal);
        strut(out, {A[0], y0 + hh, A[1]}, {B[0], y0 + hh, B[1]}, 0.08, 0.1, STEEL, metal);
      }
    }
    const P l0 = at(-r, r), l1 = at(r, r);
    strut(out, {l0[0], 1.2, l0[1]}, {l1[0], 1.2, l1[1]}, 0.04, 2.2, GLASS, glass);
    strut(out, {l0[0], (2.4 + H) / 2, l0[1]}, {l1[0], (2.4 + H) / 2, l1[1]}, 0.05, H - 2.4, PERF, metal);
    strut(out, {l0[0], 2.35, l0[1]}, {l1[0], 2.35, l1[1]}, 0.08, 0.1, STEEL, metal);
    box(out, x, H + 0.08, z, r + 0.15, 0.08, r + 0.15, STEEL, metal);
    const P sq = at(0, r + 0.06);
    box(out, sq[0], 2.75, sq[1], 0.28, 0.28, 0.03, BART_BLUE, EMIT);
    if (deck > 0.5) {
      const P f0 = at(0, -r), f1 = at(0, -r - span);
      strut(out, {f0[0], deck - 0.12, f0[1]}, {f1[0], deck - 0.12, f1[1]}, 1.6, 0.24, GRANITE, surfaceTag("concrete"));
      for (double s : {-1.0, 1.0}) {
        const double ox = tx * s * 0.8, oz = tz * s * 0.8;
        strut(out, {f0[0] + ox, deck + 0.95, f0[1] + oz}, {f1[0] + ox, deck + 0.95, f1[1] + oz}, 0.06, 0.06, RAIL);
        for (double t : {0.0, 0.5, 1.0}) box(out, f0[0] + ox + (f1[0] - f0[0]) * t, deck + 0.5, f0[1] + oz + (f1[1] - f0[1]) * t, 0.03, 0.45, 0.03, RAIL, FIXED);
      }
    }
  });
}

// hallidie-plaza.ts:249
inline void kiosk(MeshBuilder& out, const Fit& fit) {
  const double stucco = surfaceTag("stucco");
  const P c{19, 23.6};
  const double hx = 3.9, hz = 1.35, rot = jsAtan2(2, 8);
  const double ux = jsCos(rot), uz = jsSin(rot), nx = -uz, nz = ux;
  const auto at = [&](double u, double v) -> P { return {c[0] + ux * u + nx * v, c[1] + uz * u + nz * v}; };
  upright(out, fit, c[0], c[1], [&]() {
    const P a0 = at(-hx, 0), a1 = at(hx, 0);
    strut(out, {a0[0], 1.4, a0[1]}, {a1[0], 1.4, a1[1]}, hz * 2, 2.8, {0.36, 0.5, 0.68}, stucco);
    strut(out, {a0[0] - ux * 0.2, 2.88, a0[1] - uz * 0.2}, {a1[0] + ux * 0.2, 2.88, a1[1] + uz * 0.2}, hz * 2 + 0.4, 0.16, {0.2, 0.2, 0.22}, FIXED);
    const Rgb MURAL[6] = {{0.95, 0.6, 0.18}, {0.9, 0.3, 0.45}, {0.25, 0.7, 0.62}, {0.98, 0.85, 0.3}, {0.55, 0.38, 0.8}, {0.35, 0.78, 0.35}};
    for (double s : {-1.0, 1.0}) {
      for (int k = 0; k < 6; k++) {
        const double u0 = -hx + 0.2 + k * ((2 * hx - 0.4) / 6);
        const P p0 = at(u0, s * (hz + 0.02)), p1 = at(u0 + (2 * hx - 0.4) / 6, s * (hz + 0.02));
        strut(out, {p0[0], 0.4 + (k % 2) * 0.3 + 0.9, p0[1]}, {p1[0], 0.4 + (k % 2) * 0.3 + 0.9, p1[1]}, 0.02, 1.5 + (k % 3) * 0.3, MURAL[(k + (s > 0 ? 0 : 3)) % 6], EMIT);
      }
    }
    const P h0 = at(-1.2, -hz - 0.04), h1 = at(1.2, -hz - 0.04);
    strut(out, {h0[0], 1.5, h0[1]}, {h1[0], 1.5, h1[1]}, 0.02, 0.9, VOID_C, FIXED);
  });
}

// hallidie-plaza.ts:273
inline void hallidiePlaza(MeshBuilder& out, const Fit& fit) {
  const double brick = surfaceTag("brick");
  capPolygonWithHoles(out, {ringOf(EAST_ALL)}, 0.08, BRICK, brick, 2.4, 2.5);
  capPolygonWithHoles(out, {ringOf(WEST_ALL)}, 0.08, BRICK, brick, 2.4, 2.5);
  capPolygonWithHoles(out, {ringOf(EAST_LOW)}, 0.16, BRICK_LOW, brick, 2.4, 2.5);
  capPolygonWithHoles(out, {ringOf(WEST_LOW)}, 0.16, BRICK_LOW, brick, 2.4, 2.5);
  for (const Rim& r : RIMS) rim(out, fit, r.line, r.side, r.reach, r.T, r.curb);
  for (const auto& p : PLANTERS) planter(out, p);
  for (const Flight& f : FLIGHTS) flight(out, f.top, f.foot, f.w);
  for (const auto& sf : ESCALATORS) escalators(out, sf[0], sf[1]);
  const double NW = -M_PI / 4;
  concourseDoors(out, fit, 24.8, 7.2, NW, 4.2);
  concourseDoors(out, fit, 35.8, 18.2, NW, 4.2);
  lift(out, fit, 27.2, 13.4, NW, 17.6);
  kiosk(out, fit);
  pylon(out, fit, 16.5, -4.8, (3 * M_PI) / 4, "POWELL");
  pylon(out, fit, 51.5, 30.5, (3 * M_PI) / 4, "POWELL");
}

}  // namespace hallidie_ts

inline bool hasHallidie(const std::string& k) { return k == "hallidiePlaza"; }
inline bool buildHallidie(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "hallidiePlaza") hallidie_ts::hallidiePlaza(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
