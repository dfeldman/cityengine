// lmT5b batch 3: sf/schools.ts (missionHighSchool, notreDameSchool), sf/millwright.ts (millwrightCottage), sf/st-marys.ts (stMarysCathedral).
// `// file.ts:N` tags.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include "kit.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "sf_lmt1.hpp"

namespace geo {
namespace sf_lmt5_b3_ts {

// ---- schools.ts
namespace sc {
constexpr Rgb WHITE{0.93, 0.92, 0.88};  // schools.ts:21
constexpr Rgb CARVED{0.72, 0.58, 0.44};
constexpr Rgb TILE{0.6, 0.3, 0.22};
constexpr Rgb GLASS{0.2, 0.22, 0.25};
}  // namespace sc

// schools.ts:27
inline void missionHighSchool(MeshBuilder& out, const Fit& fit) {
  using namespace sc;
  const double G = jsMax(0, fit.grade ? *fit.grade : 0);
  const double H = 15;
  {
    TowerSpec s;
    s.height = H;
    BaseSpec b; b.height = 4.5; b.face = lmt1::TFB(FaceKind::punched, WHITE).glass(GLASS).pitch(3.2).solid(0.5).floor(4.5).arched().mat("stucco");
    s.base = b;
    s.tiers = {lmt1::mkTier(H, lmt1::TFB(FaceKind::punched, WHITE).glass(GLASS).pitch(2.6).solid(0.45).floor(3.5).mat("stucco"))};
    s.roof = TILE;
    s.crown = lmt1::mkCrown("parapet", 0.6, WHITE, "stucco");
    tower(out, fit, s);
  }
  const double st = surfaceTag("stucco"), tc = surfaceTag("terracotta");
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 180));
  auto on = [&](double u, double y, double o, double w, double h, double d, const Rgb& c, double tag) {
    boxAlong(out, e.mid.x + e.tx * u + e.nx * o, y, e.mid.z + e.tz * u + e.nz * o, w / 2, h / 2, d / 2, e.heading, c, tag);
  };
  for (const double u : {-e.L * 0.38, -e.L * 0.14, e.L * 0.2, e.L * 0.42}) {  // :40
    for (int k = 0; k < 4; k++) on(u, G + H + 0.6 + k * 0.45, 0.1, 9 - k * 2, 0.45, 0.5, WHITE, st);
  }
  const double tu = -e.L * 0.05, T = 7.5;
  const double tx = e.mid.x + e.tx * tu + e.nx * 2, tz = e.mid.z + e.tz * tu + e.nz * 2;
  auto tw = [&](double y0, double y1, double half, const Rgb& c, double tag) {
    boxAlong(out, tx, (y0 + y1) / 2, tz, half, (y1 - y0) / 2, half, e.heading, c, tag);
  };
  tw(G, G + 27, T / 2, WHITE, st);
  tw(G + 27, G + 36, T / 2 + 0.3, CARVED, tc);
  for (int side = 0; side < 4; side++) {  // :52
    const double hd = e.heading + (side * M_PI) / 2;
    const double sx = jsSin(hd), cz = jsCos(hd), ax = jsCos(hd), az = -jsSin(hd);
    for (const double u : {-1.6, 1.6}) {
      const double x = tx + ax * u + sx * (T / 2 + 0.35), z = tz + az * u + cz * (T / 2 + 0.35);
      boxAlong(out, x, G + 31, z, 0.65, 2.6, 0.05, hd, GLASS, 0);
      boxAlong(out, x, G + 33.8, z, 0.45, 0.3, 0.05, hd, GLASS, 0);
    }
    const double rx = tx + sx * (T / 2 + 0.36), rz = tz + cz * (T / 2 + 0.36);
    boxAlong(out, rx, G + 28.3, rz, 1.4, 0.7, 0.06, hd, Rgb{0.6, 0.46, 0.34}, tc);
  }
  tw(G + 36, G + 37, T / 2 + 0.7, CARVED, tc);
  prism(out, tx, tz, G + 37, G + 41, T / 2 - 0.3, 8, CARVED, tc);
  prism(out, tx, tz, G + 41, G + 44.5, T / 2 - 0.1, 8, Rgb{0.62, 0.5, 0.4}, tc, 0.6);
  prism(out, tx, tz, G + 44.5, G + 46, 0.7, 8, CARVED, tc);
  prism(out, tx, tz, G + 46, G + 50, 0.12, 6, Rgb{0.4, 0.38, 0.35}, surfaceTag("metal"), 0.03);
}

// schools.ts:78
inline void notreDameSchool(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM{0.88, 0.85, 0.75}, SLATE{0.42, 0.44, 0.47}, DARK{0.18, 0.2, 0.22};
  const double G = jsMax(0, fit.grade ? *fit.grade : 0);
  const double H = G + 12;
  {
    TowerSpec s;
    s.height = H;
    BaseSpec b; b.height = G + 2.6; b.face = lmt1::TFB(FaceKind::punched, Rgb{0.62, 0.6, 0.55}).glass(DARK).pitch(3.4).solid(0.6).floor(2.6).mat("ashlar");
    s.base = b;
    Tier t = lmt1::mkTier(H, lmt1::TFB(FaceKind::punched, CREAM).glass(DARK).pitch(3.4).solid(0.55).floor(4.6).mat("stucco"));
    TierCornice c; c.depth = 0.7; c.height = 0.6; c.colour = Rgb{0.94, 0.92, 0.86};
    t.cornice = c;
    s.tiers = {t};
    s.roof = SLATE;
    Crown cr = lmt1::mkCrown("mansard", 4.2, SLATE, "tile"); cr.inset = 1.6; cr.dormers = 3;
    s.crown = cr;
    tower(out, fit, s);
  }
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 180));
  const double nxx = e.mid.x + e.tx * (e.L / 2 - 6) - e.nx * 4, nzz = e.mid.z + e.tz * (e.L / 2 - 6) - e.nz * 4;
  const double st = surfaceTag("stucco");
  prism(out, nxx, nzz, H + 2, H + 4.5, 2.6, 8, CREAM, st);
  for (int k = 0; k < 8; k++) {  // :99
    const double a = ((double)k / 8) * M_PI * 2;
    prism(out, nxx + jsSin(a) * 2.3, nzz + jsCos(a) * 2.3, H + 4.5, H + 7.5, 0.18, 8, Rgb{0.95, 0.94, 0.9}, st);
  }
  prism(out, nxx, nzz, H + 7.5, H + 8, 2.7, 8, CREAM, st);
  prism(out, nxx, nzz, H + 8, H + 9.4, 2.4, 12, SLATE, surfaceTag("metal"), 1.4);
  prism(out, nxx, nzz, H + 9.4, H + 10.2, 1.4, 12, SLATE, surfaceTag("metal"), 0.2);
}

// ---- millwright.ts
namespace mw {
constexpr Rgb BRICK{0.56, 0.27, 0.19};  // millwright.ts:20
constexpr Rgb TRIM{0.92, 0.91, 0.87};
constexpr Rgb SLATE{0.38, 0.40, 0.43};
constexpr Rgb GLASS{0.16, 0.19, 0.21};
constexpr Rgb PLINTH{0.62, 0.60, 0.56};
constexpr double EAVES = 3.9, RISE = 3.7, OVER = 0.35;
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// millwright.ts:78
inline void sash(MeshBuilder& out, double x, double z, double nx, double nz, double glass) {
  const double tx = -nz, tz = nx, w = 0.5, y0 = 1.35, y1 = 2.95;
  auto Q = [&](double u, double y, double d) -> V3 { return {x + tx * u + nx * d, y, z + tz * u + nz * d}; };
  const V3 n = {nx, 0, nz};
  out.quad({{Q(-w - 0.1, y0 - 0.12, 0.03), Q(w + 0.1, y0 - 0.12, 0.03), Q(w + 0.1, y1 + 0.12, 0.03), Q(-w - 0.1, y1 + 0.12, 0.03)}}, n, UV, TRIM, 0);
  out.quad({{Q(-w, y0, 0.05), Q(w, y0, 0.05), Q(w, y1, 0.05), Q(-w, y1, 0.05)}}, n, UV, GLASS, glass);
  auto bar = [&](double u0, double ya, double u1, double yb) {
    out.quad({{Q(u0, ya, 0.07), Q(u1, ya, 0.07), Q(u1, yb, 0.07), Q(u0, yb, 0.07)}}, n, UV, TRIM, 0);
  };
  const double mid = (y0 + y1) / 2;
  bar(-w, mid - 0.04, w, mid + 0.04);
  for (const double u : {-w / 3, w / 3}) bar(u - 0.02, y0, u + 0.02, y1);
  for (const double y : {(y0 + mid) / 2, (mid + y1) / 2}) bar(-w, y - 0.02, w, y + 0.02);
  out.quad({{Q(-w - 0.14, y0 - 0.14, 0.12), Q(w + 0.14, y0 - 0.14, 0.12), Q(w + 0.14, y0 - 0.14, 0), Q(-w - 0.14, y0 - 0.14, 0)}}, {0, 1, 0}, UV, TRIM, 0);
}

// millwright.ts:97
inline void dormer(MeshBuilder& out, double x, double side, double ez, double tile, double glass) {
  const double hw = 0.7, y0 = EAVES + 0.5, y1 = y0 + 1.25, peak = y1 + 0.6;
  const double zf = side * (ez - (ez * (y0 - EAVES)) / RISE);
  const double zb = side * (ez - (ez * (peak - EAVES)) / RISE) - side * 0.05;
  const V3 n = {0, 0, side};
  out.quad({{V3{x - hw, y0, zf}, V3{x + hw, y0, zf}, V3{x + hw, y1, zf}, V3{x - hw, y1, zf}}}, n, UV, TRIM, 0);
  out.quad({{V3{x - hw, y1, zf}, V3{x + hw, y1, zf}, V3{x, peak, zf}, V3{x, peak, zf}}}, n, UV, TRIM, 0);
  out.quad({{V3{x - 0.42, y0 + 0.18, zf + side * 0.03}, V3{x + 0.42, y0 + 0.18, zf + side * 0.03}, V3{x + 0.42, y1 - 0.12, zf + side * 0.03}, V3{x - 0.42, y1 - 0.12, zf + side * 0.03}}}, n, UV, GLASS, glass);
  out.quad({{V3{x - 0.42, (y0 + y1) / 2 - 0.03, zf + side * 0.05}, V3{x + 0.42, (y0 + y1) / 2 - 0.03, zf + side * 0.05}, V3{x + 0.42, (y0 + y1) / 2 + 0.03, zf + side * 0.05}, V3{x - 0.42, (y0 + y1) / 2 + 0.03, zf + side * 0.05}}}, n, UV, TRIM, 0);
  for (const double s : {-1.0, 1.0}) out.quad({{V3{x + s * hw, y0, zf}, V3{x + s * hw, y0, zb}, V3{x + s * hw, y1, zb}, V3{x + s * hw, y1, zf}}}, {s, 0, 0}, UV, TRIM, 0);
  const double zo = zf + side * 0.15;
  for (const double s : {-1.0, 1.0}) {
    const double l = jsHypot({0.6, hw + 0.1});
    out.quad({{V3{x + s * (hw + 0.1), y1 - 0.05, zo}, V3{x, peak + 0.05, zo}, V3{x, peak + 0.05, zb}, V3{x + s * (hw + 0.1), y1 - 0.05, zb}}}, {s * 0.6 / l, (hw + 0.1) / l, 0}, UV, SLATE, tile);
  }
}
}  // namespace mw

// millwright.ts:34
inline void millwrightCottage(MeshBuilder& out, const Fit& fit) {
  using namespace mw;
  const double brick = surfaceTag("brick"), tile = surfaceTag("tile"), glass = surfaceTag("glass");
  const double hx = fit.hx, hz = fit.hz;
  box(out, 0, 0.3, 0, hx + 0.05, 0.3, hz + 0.05, PLINTH, surfaceTag("concrete"));
  box(out, 0, (0.6 + EAVES) / 2, 0, hx, (EAVES - 0.6) / 2, hz, BRICK, brick);
  box(out, 0, EAVES - 0.15, 0, hx + 0.06, 0.15, hz + 0.06, TRIM, 0);
  const double ex = hx + OVER, ez = hz + OVER, rx = jsMax(0.5, ex - ez), top = EAVES + RISE;
  auto P = [](double x, double y, double z) -> V3 { return {x, y, z}; };
  auto slopeN = [](double nx, double nz) -> V3 { const double l = jsHypot({nx, RISE, nz}); return {nx / l, (std::fabs(nx) + std::fabs(nz)) / l, nz / l}; };
  out.quad({{P(-ex, EAVES, -ez), P(ex, EAVES, -ez), P(rx, top, 0), P(-rx, top, 0)}}, slopeN(0, -ez), UV, SLATE, tile);
  out.quad({{P(ex, EAVES, ez), P(-ex, EAVES, ez), P(-rx, top, 0), P(rx, top, 0)}}, slopeN(0, ez), UV, SLATE, tile);
  out.quad({{P(ex, EAVES, -ez), P(ex, EAVES, ez), P(rx, top, 0), P(rx, top, 0)}}, slopeN(ex - rx, 0), UV, SLATE, tile);
  out.quad({{P(-ex, EAVES, ez), P(-ex, EAVES, -ez), P(-rx, top, 0), P(-rx, top, 0)}}, slopeN(-(ex - rx), 0), UV, SLATE, tile);
  out.quad({{P(-ex, EAVES, -ez), P(ex, EAVES, -ez), P(ex, EAVES, ez), P(-ex, EAVES, ez)}}, {0, -1, 0}, UV, TRIM, 0);
  for (const double side : {-1.0, 1.0}) for (const double dx : {-hx * 0.42, hx * 0.42}) dormer(out, dx, side, ez, tile, glass);
  box(out, hx * 0.3, top - 0.2, 0.3, 0.38, 1.1, 0.3, BRICK, brick);
  box(out, hx * 0.3, top + 0.95, 0.3, 0.44, 0.06, 0.36, PLINTH, 0);
  const double xs[4] = {-0.72 * hx, -0.36 * hx, 0.36 * hx, 0.72 * hx};
  for (const double x : xs) { sash(out, x, -hz, 0, -1, glass); sash(out, x, hz, 0, 1, glass); }
  for (const double f : {-0.45, 0.45}) { const double z = f * hz; sash(out, -hx, z, -1, 0, glass); sash(out, hx, z, 1, 0, glass); }
  box(out, 0, 1.75, -hz - 0.04, 0.6, 1.15, 0.04, TRIM, 0);
  box(out, 0, 1.55, -hz - 0.07, 0.46, 0.95, 0.03, Rgb{0.80, 0.78, 0.72}, 0);
  box(out, 0, 2.75, -hz - 0.07, 0.46, 0.12, 0.03, GLASS, glass);
  box(out, 0, 0.32, -hz - 0.6, 0.9, 0.32, 0.55, PLINTH, surfaceTag("concrete"));
}

// ---- st-marys.ts
namespace sm {
constexpr Rgb SHELL{0.86, 0.85, 0.81};  // st-marys.ts:14
constexpr Rgb GLASS{0.22, 0.27, 0.34};
constexpr Rgb RIDGE{0.30, 0.36, 0.52};
constexpr Rgb PLINTH{0.70, 0.68, 0.63};
constexpr Rgb GOLD{0.78, 0.62, 0.28};
constexpr double BASE = 13.5, H = 44.5;
constexpr Rgb TRAVERTINE{0.8, 0.77, 0.7};
constexpr Rgb DARK_GLASS{0.12, 0.14, 0.17};
inline V3 lerp3(const V3& a, const V3& b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; }
}  // namespace sm

// st-marys.ts:30
inline void stMarysCathedral(MeshBuilder& out, const Fit& fit) {
  using namespace sm;
  const double P = jsMax(24, jsMin(jsMin(fit.hx, fit.hz), 48));
  const double a = P * 0.6;
  const double shell = surfaceTag("concrete");
  const double glass = surfaceTag("glass");
  const double stone = surfaceTag("ashlar");
  box(out, 0, 0.4, 0, P + 2, 0.4, P + 2, PLINTH, stone);
  box(out, 0, BASE / 2, 0, P - 1.2, BASE / 2, P - 1.2, DARK_GLASS, glass);
  const double dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& d : dirs) {
    const double nx = d[0], nz = d[1];
    const double tx = -nz, tz = nx;
    const int piers = 6;
    for (int k = 0; k < piers; k++) {
      const double u = -P * 0.62 + (k + 0.5) * ((P * 1.24) / piers);
      const double cx = nx * (P - 0.6) + tx * u, cz = nz * (P - 0.6) + tz * u;
      const double half = (P * 1.24) / piers / 2 - 0.35;
      box(out, cx, BASE / 2, cz, std::fabs(tx) * half + std::fabs(nx) * 0.7, BASE / 2 - 0.6, std::fabs(tz) * half + std::fabs(nz) * 0.7, TRAVERTINE, stone);
    }
  }
  box(out, 0, BASE - 0.5, 0, P + 3.5, 0.6, P + 3.5, TRAVERTINE, stone);
  const double top = BASE + H;
  const V3 C = {0, top, 0};
  const int N = 24;
  const double quarters[4][2] = {{1, 1}, {1, -1}, {-1, -1}, {-1, 1}};
  for (const auto& q : quarters) {  // :60
    const double sx = q[0], sz = q[1];
    const V3 X = {sx * a, top, 0};
    const V3 Z = {0, top, sz * a};
    const V3 K = {sx * a, BASE, sz * a};
    auto at = [&](double u, double v) -> V3 { return lerp3(lerp3(C, X, u), lerp3(Z, K, u), v); };
    for (int i = 0; i < N; i++) {
      for (int j = 0; j < N; j++) {
        const V3 p00 = at((double)i / N, (double)j / N), p10 = at((double)(i + 1) / N, (double)j / N), p11 = at((double)(i + 1) / N, (double)(j + 1) / N), p01 = at((double)i / N, (double)(j + 1) / N);
        const double e1[3] = {p10[0] - p00[0], p10[1] - p00[1], p10[2] - p00[2]};
        const double e2[3] = {p01[0] - p00[0], p01[1] - p00[1], p01[2] - p00[2]};
        V3 n = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
        if (n[0] * sx + n[2] * sz + n[1] * 0.6 < 0) n = {-n[0], -n[1], -n[2]};
        double L = jsHypot({n[0], n[1], n[2]});
        if (L == 0) L = 1;
        n = {n[0] / L, n[1] / L, n[2] / L};
        const Rgb c = j == 0 ? RIDGE : SHELL;
        out.quad({{p00, p10, p11, p01}}, n, UVQ, c, j == 0 ? glass : shell);
      }
    }
  }
  for (const auto& d : dirs) {  // :84
    const double nx = d[0], nz = d[1];
    const double tx = -nz, tz = nx;
    const V3 apex = {nx * a, top, nz * a};
    const V3 left = {nx * a + tx * a, BASE, nz * a + tz * a};
    const V3 right = {nx * a - tx * a, BASE, nz * a - tz * a};
    auto inset = [&](const V3& p) -> V3 { return {p[0] - nx * 0.4, p[1], p[2] - nz * 0.4}; };
    const std::array<V2, 4> UVT = {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}};
    out.quad({{inset(left), inset(right), inset(apex), inset(apex)}}, {nx, 0, nz}, UVT, SHELL, shell);
    const double w = 1.6;
    auto slot = [&](double u, double y) -> V3 { return {nx * (a - 0.25) + tx * u, y, nz * (a - 0.25) + tz * u}; };
    out.quad({{slot(-w, BASE + 0.6), slot(w, BASE + 0.6), slot(w, top), slot(-w, top)}}, {nx, 0, nz}, UVQ, GLASS, glass);
  }
  box(out, 0, top + 8, 0, 0.35, 8, 0.35, GOLD, surfaceTag("metal"));
  box(out, 0, top + 11.5, 0, 2.6, 0.3, 0.3, GOLD, surfaceTag("metal"));
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "missionHighSchool") missionHighSchool(out, f);
  else if (k == "notreDameSchool") notreDameSchool(out, f);
  else if (k == "millwrightCottage") millwrightCottage(out, f);
  else if (k == "stMarysCathedral") stMarysCathedral(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "missionHighSchool" || k == "notreDameSchool" || k == "millwrightCottage" || k == "stMarysCathedral"; }

}  // namespace sf_lmt5_b3_ts
}  // namespace geo
