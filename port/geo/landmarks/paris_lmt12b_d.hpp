// lmT12b d: paris/batch2/parks.ts couleeViaduct1..8 (COULEE_VIADUCT: couleeLength -> coulee). `// parks.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "paris_batch2_parks.hpp"
#include "paris_palaces_common.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace coulee_viaduct_ts {
using batch2_parks_ts::hash;
using batch2_parks_ts::groundOf;
using batch2_parks_ts::tb;
constexpr double COULEE_STREET[2] = {11, 17};
constexpr double C_hedge = 0.55, C_canopy = 0.18, C_path = 3, C_bed = 22, C_bedGap = 4, C_clump = 0.8, C_clumpH = 0.35, C_flowers = 0.3, C_lamp = 24;
inline const Rgb IRON = hex("#23272a");
using Pt2 = std::array<double, 2>;
inline const std::vector<std::vector<Pt2>> COULEE_LENGTHS = {{{-318, 253}, {-284, 228}}, {{-262, 211}, {-191, 158}}, {{-183, 153}, {-87, 82}}, {{-74, 73}, {-14, 30}}, {{26, 1}, {81, -40}, {117, -66}}, {{117, -66}, {205, -130}}, {{205, -130}, {294, -195}}, {{294, -195}, {382, -259}}};

inline void coulee(MeshBuilder& out, const Fit& fit, const std::vector<std::vector<Pt2>>& VIADUCT) {  // parks.ts:392
  auto g0 = [&](double x, double z) { return groundOf(fit, x, z); };
  auto g = [&](double x, double z) {
    double m = g0(x, z);
    for (double r : COULEE_STREET) for (int k = 0; k < 8; k++) m = jsMin(m, g0(x + r * jsCos(k * M_PI / 4), z + r * jsSin(k * M_PI / 4)));
    return m;
  };
  const double H = 8.5, W = 3.2;
  const Rgb P = hex("#7f7869"), LEAF = hex("#2f4426"), ROSE = hex("#b2546a");
  const double tag = surfaceTag("clipped");
  const Rgb FLOWERS[5] = {hex("#b04a6e"), hex("#d9c25a"), hex("#8a6fb8"), hex("#e3e0d6"), hex("#c8613f")};
  const Rgb VS = hex("#a58b74"), VB = hex("#7a4c3a");
  const double HW = 6.1, ash = surfaceTag("ashlar");
  for (const auto& run : VIADUCT) for (size_t i = 0; i + 1 < run.size(); i++) {
    const double ax = run[i][0], az = run[i][1], bx = run[i + 1][0], bz = run[i + 1][1], L = jsHypot({bx - ax, bz - az});
    if (L < 1) continue;
    const double ux = (bx - ax) / L, uz = (bz - az) / L, a = jsAtan2(-uz, ux), m = jsMax(1, jsRound(L / 9.7)), B = L / m;
    for (int k = 0; k < m; k++) {
      const double u = (k + 0.5) * B, cx = ax + ux * u, cz = az + uz * u, y = g(cx, cz), nX = -uz, nZ = ux;
      const double foot = jsMin(jsMin(jsMin(jsMin(y, g(cx + nX * 11, cz + nZ * 11)), g(cx - nX * 11, cz - nZ * 11)), g(cx + nX * 17, cz + nZ * 17)), g(cx - nX * 17, cz - nZ * 17)) - 0.5;
      const double crown = y + 6.4, R = (B - 2) / 2;
      MeshBuilder q;
      palaces::arcade(q, -HW, -B / 2, B / 2, foot, y + 8.1, {0}, B - 2, crown - foot, 0.8, VS, shade(VB, 0.85), hex("#57707a"), 4);
      palaces::archRing(q, -HW, 0, crown - R, R, R + 0.55, 0.06, VB, shade(VS, 1.15), 4);
      tb(q, -B / 2, B / 2, -HW - 0.2, -HW, y + 7.5, y + 7.95, shade(VS, 1.12), ash);
      tb(q, -0.05, 0.05, -HW + 0.72, -HW + 0.8, foot, crown - 0.5, IRON);
      tb(q, -R, R, -HW + 0.72, -HW + 0.8, foot + 4, foot + 4.1, IRON);
      placed(out, q, a, cx, cz);
      placed(out, q, a + M_PI, cx, cz);
      strut(out, {cx - ux * B / 2, y + 8.1, cz - uz * B / 2}, {cx + ux * B / 2, y + 8.1, cz + uz * B / 2}, HW * 2 + 0.5, 0.35, shade(VS, 0.9), ash);
    }
    if (i == 0) { const double y = g(ax, az); strut(out, {ax, y + 3.8, az}, {ax + ux * 0.5, y + 3.8, az + uz * 0.5}, HW * 2, 8.6, VS, ash); }
    if (i == run.size() - 2) { const double y = g(bx, bz); strut(out, {bx - ux * 0.5, y + 3.8, bz - uz * 0.5}, {bx, y + 3.8, bz}, HW * 2, 8.6, VS, ash); }
  }
  for (const auto& run : VIADUCT) for (size_t i = 0; i + 1 < run.size(); i++) {
    const double ax = run[i][0], az = run[i][1], bx = run[i + 1][0], bz = run[i + 1][1], L = jsHypot({bx - ax, bz - az}), ux = (bx - ax) / L, uz = (bz - az) / L, nx = -uz, nz = ux;
    if (L < 12) continue;
    auto y = [&](double t, double s) { return g(ax + ux * t + nx * s, az + uz * t + nz * s) + H; };
    const double STEP = 9;
    for (double t = 0; t + STEP <= L; t += STEP) {
      const double j = hash(double(i), t);
      const bool gap = (std::floor(t / STEP) - 7 * std::floor(std::floor(t / STEP) / 7)) == 3;
      for (int s : {-1, 1}) {
        if (gap && s > 0) continue;
        const double y0 = y(t, 0), y1 = y(t + STEP, 0);
        strut(out, {ax + ux * t + nx * s * W, y0 + 0.28, az + uz * t + nz * s * W}, {ax + ux * (t + STEP) + nx * s * W, y1 + 0.28, az + uz * (t + STEP) + nz * s * W}, 1.2, 0.55, P, surfaceTag("ashlar"));
        strut(out, {ax + ux * t + nx * s * W, y0 + 0.55 + C_hedge / 2, az + uz * t + nz * s * W}, {ax + ux * (t + STEP) + nx * s * W, y1 + 0.55 + C_hedge / 2, az + uz * (t + STEP) + nz * s * W}, 0.9, C_hedge + j * 0.25, shade(LEAF, 1.05 + j * 0.35), tag);
      }
    }
    for (double t = 2; t + C_bed + 2 <= L; t += C_bed + C_bedGap) {
      const double t1 = t + C_bed, ya = y(t, 0), yb = y(t1, 0), hp = C_path / 2, o = W - 0.6;
      for (int s : {-1, 1}) {
        auto at = [&](double u, double d, double h) -> V3 { return {ax + ux * u + nx * s * d, h, az + uz * u + nz * s * d}; };
        strut(out, at(t, hp + 0.1, ya + 0.12), at(t1, hp + 0.1, yb + 0.12), 0.2, 0.24, hex("#9c958a"), surfaceTag("ashlar"));
        strut(out, at(t, (hp + 0.2 + o) / 2, ya + 0.2), at(t1, (hp + 0.2 + o) / 2, yb + 0.2), o - hp - 0.2, 0.3, hex("#3b2f25"));
        for (double u = t + 0.8; u < t1 - 0.6; u += C_clump) {
          const double j = hash(jsRound(u * 7), s + 9), d = hp + 0.5 + j * (o - hp - 0.9), h = 0.35 + j * C_clumpH, yy = y(u, 0) + 0.3;
          const bool flower = j > 1 - C_flowers;
          const Rgb col = flower ? FLOWERS[int(std::floor(j * 97)) % 5] : shade(LEAF, 0.9 + j * 0.6);
          strut(out, at(u, d, yy + h / 2), at(u + 0.5 + j * 0.4, d, yy + h / 2), 0.45 + j * 0.3, h, col, surfaceTag(flower ? "blossom" : "foliage"));
        }
      }
    }
    {
      int k = 0;
      for (double t = 6; t < L - 2; t += C_lamp, k++) {
        const int s = (k % 2) ? 1 : -1;
        const double d = C_path / 2 + 0.25, cx = ax + ux * t + nx * s * d, cz = az + uz * t + nz * s * d, yy = y(t, 0);
        tb(out, cx - 0.09, cx + 0.09, cz - 0.09, cz + 0.09, yy, yy + 0.5, IRON);
        tb(out, cx - 0.05, cx + 0.05, cz - 0.05, cz + 0.05, yy + 0.5, yy + 3.3, IRON);
        tb(out, cx - 0.2, cx + 0.2, cz - 0.2, cz + 0.2, yy + 3.3, yy + 3.85, hex("#f3e2b0"), surfaceTag("glass"));
        tb(out, cx - 0.26, cx + 0.26, cz - 0.26, cz + 0.26, yy + 3.85, yy + 3.97, IRON);
      }
    }
    {
      int k = 0;
      for (double t = 2 + C_bed; t + C_bedGap < L; t += C_bed + C_bedGap, k++) {
        const int s = (k % 2) ? 1 : -1;
        const double d = C_path / 2 + 0.75, u = t + C_bedGap / 2, yy = y(u, 0);
        auto at = [&](double v, double e, double h) -> V3 { return {ax + ux * v + nx * s * e, h, az + uz * v + nz * s * e}; };
        strut(out, at(u - 0.9, d, yy + 0.45), at(u + 0.9, d, yy + 0.45), 0.45, 0.06, hex("#6b4a2e"));
        strut(out, at(u - 0.9, d + 0.22, yy + 0.7), at(u + 0.9, d + 0.22, yy + 0.7), 0.05, 0.45, hex("#6b4a2e"));
        for (double v : {-0.8, 0.8}) strut(out, at(u + v, d, yy + 0.22), at(u + v + 0.05, d, yy + 0.22), 0.45, 0.44, IRON);
      }
    }
    for (double t = 30; t + 30 < L; t += 180) {
      for (int k = 0; k < 8; k++) {
        const double u = t + k * 4, cx = ax + ux * u, cz = az + uz * u, yy = y(u, 0);
        for (int s : {-1, 1}) tb(out, cx + nx * s * 2.3 - 0.05, cx + nx * s * 2.3 + 0.05, cz + nz * s * 2.3 - 0.05, cz + nz * s * 2.3 + 0.05, yy, yy + 2.8, IRON);
        strut(out, {cx - nx * 2.3, yy + 2.8, cz - nz * 2.3}, {cx, yy + 3.5, cz}, 0.1, 0.1, IRON);
        strut(out, {cx + nx * 2.3, yy + 2.8, cz + nz * 2.3}, {cx, yy + 3.5, cz}, 0.1, 0.1, IRON);
        if (k < 7) for (int s : {-1, 0, 1}) {
          const double q = hash(k, s + 4);
          strut(out, {cx + nx * s * 1.3, yy + 3.1 + (s ? 0 : 0.35), cz + nz * s * 1.3}, {cx + ux * 4 + nx * s * 1.3, yy + 3.1 + (s ? 0 : 0.35), cz + uz * 4 + nz * s * 1.3}, 0.9, C_canopy, q < 0.55 ? ROSE : shade(LEAF, 1.1), surfaceTag(q < 0.55 ? "blossom" : "foliage"));
        }
      }
    }
    // parks.ts:512 the limes and hazels that stand over the hedges on both sides
    for (int s : {-1, 1}) {
      auto q = [&](double t, double d) -> P2 { return {ax + ux * t + nx * s * d, az + uz * t + nz * s * d}; };
      DeckReq dk; dk.ring = {q(4, 4.4), q(L - 4, 4.4), q(L - 4, 6.5), q(4, 6.5)}; dk.y = y(L / 2, 0);
      dk.hasKeepOff = true; dk.keepOff = 0; dk.hasSpacing = true; dk.spacing = 11; dk.hasForm = true; dk.form = "plane"; dk.formH[0] = 6; dk.formH[1] = 9;
      out.decks.push_back(dk);
    }
  }
}

inline void couleeLength(MeshBuilder& out, const Fit& fit, const std::vector<Pt2>& pts) {  // parks.ts:386
  const double ax0 = pts.front()[0], an0 = pts.front()[1], bx0 = pts.back()[0], bn0 = pts.back()[1], cE = (ax0 + bx0) / 2, cN = (an0 + bn0) / 2;
  const double B = jsAtan2(bx0 - ax0, bn0 - an0), th = B - M_PI / 2, c = jsCos(th), si = jsSin(th);
  std::vector<Pt2> q;
  for (const auto& p : pts) q.push_back({(p[0] - cE) * c - (p[1] - cN) * si, (p[0] - cE) * si + (p[1] - cN) * c});
  coulee(out, fit, {q});
}
}  // namespace coulee_viaduct_ts
inline void couleeViaduct1(MeshBuilder& o, const Fit& f) { coulee_viaduct_ts::couleeLength(o, f, coulee_viaduct_ts::COULEE_LENGTHS[0]); }
inline void couleeViaduct2(MeshBuilder& o, const Fit& f) { coulee_viaduct_ts::couleeLength(o, f, coulee_viaduct_ts::COULEE_LENGTHS[1]); }
inline void couleeViaduct3(MeshBuilder& o, const Fit& f) { coulee_viaduct_ts::couleeLength(o, f, coulee_viaduct_ts::COULEE_LENGTHS[2]); }
inline void couleeViaduct4(MeshBuilder& o, const Fit& f) { coulee_viaduct_ts::couleeLength(o, f, coulee_viaduct_ts::COULEE_LENGTHS[3]); }
inline void couleeViaduct5(MeshBuilder& o, const Fit& f) { coulee_viaduct_ts::couleeLength(o, f, coulee_viaduct_ts::COULEE_LENGTHS[4]); }
inline void couleeViaduct6(MeshBuilder& o, const Fit& f) { coulee_viaduct_ts::couleeLength(o, f, coulee_viaduct_ts::COULEE_LENGTHS[5]); }
inline void couleeViaduct7(MeshBuilder& o, const Fit& f) { coulee_viaduct_ts::couleeLength(o, f, coulee_viaduct_ts::COULEE_LENGTHS[6]); }
inline void couleeViaduct8(MeshBuilder& o, const Fit& f) { coulee_viaduct_ts::couleeLength(o, f, coulee_viaduct_ts::COULEE_LENGTHS[7]); }
}  // namespace geo
