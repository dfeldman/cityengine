// lmT23: sf/tea-garden-landscape.ts (teaGardenLandscape). Line-by-line; `// tea-garden-landscape.ts:N`. Names in geo::lmt23_tea_landscape_ts.
// MeshBuilder.plants (every `rock(...)` and `out.plants.push`) and MeshBuilder.water (sheet/splash) are documented no-ops in C++:
// only the geometry stays (lumps, hedges, ledge water quads, terrace, long bridge, stream, lily pads). The plant-only layout tables are not generated.
#pragma once
#include <functional>
#include <map>
#include <string>
#include "sf_lmt23_tea_kit.hpp"
#include "sf_lmt23_tea_layout.hpp"

namespace geo {
namespace lmt23_tea_landscape_ts {
using namespace lmt23_tea_layout_ts;
using lmt23_tea_layout_ts::Pt;  // hides geo::Pt from headers included earlier (Godot include order)

using LP = std::array<double, 2>;
inline const double MIDX = -5110, MIDZ = -2530;  // :44
inline LP L(double x, double z) { return {x - MIDX, z - MIDZ}; }

// :47
inline double h1(double a, double b) { const double v = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return v - std::floor(v); }
inline Rgb shade(const Rgb& c, double k) { return {c[0] * k, c[1] * k, c[2] * k}; }

inline const Rgb CLIPPED{0.17, 0.27, 0.1}, FUJI_GREEN{0.12, 0.19, 0.06}, DRAGON_GREEN{0.15, 0.26, 0.1};  // :51
inline const Rgb MOSS{0.13, 0.23, 0.07}, PAD{0.07, 0.16, 0.05}, WATER{0.13, 0.2, 0.22};
inline const Rgb ROCKS[4] = {{0.26, 0.25, 0.23}, {0.22, 0.22, 0.2}, {0.29, 0.28, 0.25}, {0.2, 0.22, 0.18}};  // :60

inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }  // :63
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }

// :70 a lump: an ellipsoid (or its upper half) with its radius jittered per vertex
inline void lump(MeshBuilder& out, double cx, double cy, double cz, double rx, double ry, double rz, double seed,
                 const Rgb& c, double tag, double noise, int segs = 8, int rings = 4, bool half = false, double squash = 0) {
  std::vector<std::vector<V3>> v;
  for (int i = 0; i <= rings; i++) {
    const double lat = half ? ((double)i / rings) * (M_PI / 2) : -M_PI / 2 + ((double)i / rings) * M_PI;
    std::vector<V3> row;
    for (int j = 0; j < segs; j++) {
      const double lon = ((double)j / segs) * M_PI * 2;
      const bool pole = i == rings || (!half && i == 0);
      const double k = pole ? 1 : 1 + noise * (h1(seed + i * 13.1, j * 7.7) - 0.5) * 2;
      const double sy = jsSin(lat) > 0 ? jsSin(lat) * (1 - squash) + squash * std::pow(jsSin(lat), 0.4) : jsSin(lat);
      const double ck = pole ? 1 : 1 + noise * 0.5 * (h1(seed + j, i) - 0.5);
      row.push_back({cx + jsCos(lat) * jsCos(lon) * rx * k, cy + sy * ry * ck, cz + jsCos(lat) * jsSin(lon) * rz * k});
    }
    v.push_back(row);
  }
  for (int i = 0; i < rings; i++) {
    for (int j = 0; j < segs; j++) {
      const V3 a = v[i][j], b = v[i][(j + 1) % segs], d = v[i + 1][j], e = v[i + 1][(j + 1) % segs];
      V3 n = cross(sub(e, a), sub(d, b));
      const V3 m{(a[0] + e[0]) / 2 - cx, (a[1] + e[1]) / 2 - cy, (a[2] + e[2]) / 2 - cz};
      if (n[0] * m[0] + n[1] * m[1] + n[2] * m[2] < 0) n = {-n[0], -n[1], -n[2]};
      double len = jsHypot({n[0], n[1], n[2]});
      if (len == 0) len = 1;
      const double k = 0.82 + 0.3 * ((double)i / rings) + 0.08 * (h1(seed, i * segs + j) - 0.5);
      out.quad({a, b, e, d}, {n[0] / len, n[1] / len, n[2] / len}, UVQ, shade(c, k), tag);
    }
  }
}

struct Waterfall { std::function<LP(double, double)> at; std::vector<double> level; };

// :106
inline void teaGardenLandscape(MeshBuilder& out, const Fit& fit) {
  const auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.0; };
  const double ROCK = surfaceTag("rock");
  // :116 rock(...) is a MeshBuilder.plants push: a no-op here
  const auto standing = [&](double x, double z, double hh, double bearing, double seed) {
    const double y = g(x, z);
    const double tilt = 0.12 * hh;
    lump(out, x + jsSin(bearing) * tilt * 0.5, y + hh * 0.3, z + jsCos(bearing) * tilt * 0.5, hh * 0.32, hh * 0.62, hh * 0.22, seed, ROCKS[((long long)seed + 1) % 4], ROCK, 0.3, 6, 3);
  };
  const auto rockGroup = [&](double x, double z, double bearingDeg, double scale, double seed) {
    const double b = (bearingDeg * M_PI) / 180;
    standing(x, z, 1.35 * scale, b, seed);
  };
  // :143 a pond's water level
  std::map<std::string, double> levels;
  for (const auto& pr : PONDS) {
    double lv = 0;
    bool first = true;
    for (const auto& p : pr.second) { const LP l = L(p[0], p[1]); const double gv = g(l[0], l[1]); lv = first ? gv : jsMin(lv, gv); first = false; }
    levels[pr.first] = lv;
  }
  const auto pondAt = [&](double cx, double cz) -> std::string {
    std::string best = "main";
    double bd = INFINITY;
    for (const auto& pr : PONDS) {
      double sx = 0, sz = 0;
      for (const auto& p : pr.second) { sx += p[0]; sz += p[1]; }
      const double d = jsHypot({sx / pr.second.size() - cx, sz / pr.second.size() - cz});
      if (d < bd) { bd = d; best = pr.first; }
    }
    return best;
  };

  // :217 clipped azalea domes: the green ones are modelled
  for (const auto& d : DOMES) {
    const LP xz = L(d.cx, d.cz);
    const double x = xz[0], z = xz[1];
    if (std::string(d.c) != "green") continue;
    lump(out, x, g(x, z) - 0.12, z, d.r, d.hh, d.r * (0.85 + 0.25 * h1(d.cx, d.cz)), jsRound(d.cx * 7 + d.cz), CLIPPED, 0, 0.05, 8, 3, true, 0.2);
  }
  for (const auto& rg : ROCK_GROUPS) { const LP xz = L(rg.cx, rg.cz); rockGroup(xz[0], xz[1], rg.bearing, rg.scale, (double)((long long)jsRound(rg.cx + rg.cz * 3) & 0xffff)); }

  // :226 the islands
  for (const auto& is : ISLANDS) {
    const LP xz = L(is.cx, is.cz);
    const double x = xz[0], z = xz[1];
    const double r = is.r;
    const double lv = levels[pondAt(is.cx, is.cz)];
    const double seed = (double)((long long)jsRound(is.cx * 3 + is.cz) & 0xffff);
    const bool tortoise = std::string(is.kind) == "tortoise";
    const double rise = tortoise ? 0.4 : 0.55;
    lump(out, x, lv - 0.25, z, r, rise + 0.25, r * (tortoise ? 0.7 : 0.9), seed, MOSS, 0, 0.08, 10, 3, true, 0.3);
    if (tortoise) {
      standing(x + r * 1.05, z, 0.55, M_PI / 2, seed + 50);
    } else {
      lump(out, x - r * 0.4, lv + rise - 0.1, z + r * 0.35, 0.7, 0.45, 0.6, seed + 70, CLIPPED, 0, 0.06, 7, 2, true, 0.3);
    }
  }
  // :249 lily pads
  for (const auto& pd : PADS) {
    const LP xz = L(pd.cx, pd.cz);
    const double x = xz[0], z = xz[1];
    const double y = levels[pondAt(pd.cx, pd.cz)] + 0.04;
    const double a = h1(pd.cx, pd.cz) * M_PI * 2, c = jsCos(a) * pd.r, s = jsSin(a) * pd.r;
    const double k = 0.9 + 0.2 * h1(pd.cz, pd.cx);
    out.quad({V3{x + c, y, z + s}, V3{x - s * 0.9, y, z + c * 0.9}, V3{x - c, y, z - s}, V3{x + s * 0.9, y, z - c * 0.9}}, {0, 1, 0}, UVQ, shade(PAD, k), 0);
  }
  // :259 the Mt Fuji hedge
  {
    const LP xz = L(FUJI[0], FUJI[1]);
    const double x = xz[0], z = xz[1];
    const double y = g(x, z) - 0.35;
    prism(out, x, z, y, y + 2.55, 2.9, 18, FUJI_GREEN, 0, 1.05);
    prism(out, x, z, y + 2.55, y + 2.95, 1.05, 18, shade(FUJI_GREEN, 1.12), 0, 0.6);
  }
  // :265 the dragon hedges
  const auto dragon = [&](const Pt& from, const Pt& to, double winds, double seed) {
    const LP a = L(from[0], from[1]), b = L(to[0], to[1]);
    const double ax = a[0], az = a[1], bx = b[0], bz = b[1];
    const double len = jsHypot({bx - ax, bz - az}), nx = -(bz - az) / len, nz = (bx - ax) / len;
    const int n = (int)jsRound(len / 0.6);
    for (int i = 0; i <= n; i++) {
      const double t = (double)i / n;
      const double w = jsSin(t * M_PI * 2 * winds) * 0.8;
      const double x = ax + (bx - ax) * t + nx * w, z = az + (bz - az) * t + nz * w;
      const double hh = 0.85 + 0.45 * std::fabs(jsSin(t * M_PI * (winds + 1))) + (t > 0.88 ? (t - 0.88) * 7 : 0);
      lump(out, x, g(x, z) - 0.1, z, 0.64, hh, 0.64, seed + i * 17, DRAGON_GREEN, 0, 0.04, 8, 3, true, 0.2);
    }
  };
  dragon(DRAGON[0], DRAGON[1], 2, 0);
  dragon(DRAGON2[0], DRAGON2[1], 1, 500);

  // :290 a waterfall
  const auto waterfall = [&](const Pt& top, const Pt& foot, const std::string& pond, const std::vector<double>& cuts, double seed, bool grand) -> Waterfall {
    (void)grand;
    const LP tp = L(top[0], top[1]), fp = L(foot[0], foot[1]);
    const double tx = tp[0], tz = tp[1], fx = fp[0], fz = fp[1];
    const double len = jsHypot({fx - tx, fz - tz}), ux = (fx - tx) / len, uz = (fz - tz) / len, nx = -uz, nz = ux;
    const auto at = [=](double t, double side) -> LP { return {tx + ux * len * t + nx * side, tz + uz * len * t + nz * side}; };
    const double W = 0.55;
    std::vector<double> level;
    for (size_t k = 0; k < cuts.size(); k++) { const LP a = at(cuts[k], 0); level.push_back(k == cuts.size() - 1 ? levels[pond] : g(a[0], a[1]) + 0.08); }
    for (size_t k = 1; k < level.size(); k++) level[k] = jsMin(level[k], level[k - 1] - 0.05);
    for (size_t k = 0; k + 1 < cuts.size(); k++) {
      const double t0 = cuts[k], t1 = cuts[k + 1], y = level[k + 1];
      if (k == cuts.size() - 2) continue;  // :301 sheet and splash: out.water, a no-op
      const LP p0 = at(t0, -W), p1 = at(t1, -W), p2 = at(t1, W), p3 = at(t0, W);
      out.quad({V3{p0[0], y, p0[1]}, V3{p1[0], y, p1[1]}, V3{p2[0], y, p2[1]}, V3{p3[0], y, p3[1]}}, {0, 1, 0}, UVQ, WATER, 0);
    }
    // :346 the spring: the standing stone (the rocks are plants)
    const LP s = at(-0.2, 0.3);
    standing(s[0], s[1], 1.5, jsAtan2(ux, uz), seed + 460);
    return {at, level};
  };
  const auto hill = waterfall(FALL.top, FALL.foot, "main", {0, 0.32, 0.62, 0.86, 1}, 0, true);
  waterfall(FALL2.top, FALL2.foot, "teahouse", {0, 0.45, 0.8, 1}, 1000, false);
  // :357 the stepping stones
  {
    const double dx = -0.555, dz = -0.832;
    const LP c = hill.at(0.67, 0);
    const double cx = c[0], cz = c[1], y = hill.level[3] + 0.1;
    for (int k = -2; k <= 2; k++) {
      const double x = cx + dx * k * 0.75, z = cz + dz * k * 0.75;
      lump(out, x, y, z, 0.42, 0.09, 0.36, 700 + k, ROCKS[(k + 2) % 4], ROCK, 0.15, 6, 2);
    }
  }
  // :369 the brick terrace
  {
    const LP xz = L(TERRACE.x, TERRACE.z);
    const double x = xz[0], z = xz[1];
    const double b = (TERRACE.bearing * M_PI) / 180, ux = jsSin(b), uz = jsCos(b), nx = uz, nz = -ux;
    const double y = jsMax(jsMax(g(x, z), g(x + ux * 3, z + uz * 3)), g(x - ux * 3, z - uz * 3)) + 0.12;
    const Rgb BRICK{0.42, 0.26, 0.2}, BRICK_DK{0.36, 0.22, 0.17};
    const auto c = [&](double a, double s) -> V3 { return {x + ux * a + nx * s, y, z + uz * a + nz * s}; };
    out.quad({c(-3, -5.5), c(3.2, -5.5), c(3.2, 5.5), c(-3, 5.5)}, {0, 1, 0}, UVQ, BRICK, surfaceTag("brick"));
    const double fx = x + ux * 3.2, fz = z + uz * 3.2;
    const double yf = jsMin(jsMin(g(fx - nx * 5.5, fz - nz * 5.5), g(fx + nx * 5.5, fz + nz * 5.5)), g(fx, fz)) - 0.3;
    out.quad({V3{fx - nx * 5.5, yf, fz - nz * 5.5}, V3{fx + nx * 5.5, yf, fz + nz * 5.5}, V3{fx + nx * 5.5, y, fz + nz * 5.5}, V3{fx - nx * 5.5, y, fz - nz * 5.5}}, {ux, 0, uz}, UVQ, BRICK_DK, surfaceTag("brick"));
    for (const double sd : {-1.0, 1.0}) strut(out, {fx - nx * 5.5 * sd, y + 0.4, fz - nz * 5.5 * sd}, {fx - nx * 2.4 * sd, y + 0.4, fz - nz * 2.4 * sd}, 0.25, 0.4, BRICK_DK);
    for (const double sd : {-1.0, 1.0}) box(out, fx + nx * 2.4 * sd, y + 0.35, fz + nz * 2.4 * sd, 0.25, 0.35, 0.25, BRICK_DK, 0);
  }
  // :385 the Long Bridge
  {
    const LP A = L(-5109.4, -2525.4), Bp = L(-5122.2, -2540.0);
    const double ax = A[0], az = A[1], bx = Bp[0], bz = Bp[1];
    const double dx = bx - ax, dz = bz - az, len = jsHypot({dx, dz}), nx = -dz / len, nz = dx / len, w = 0.9;
    const double y0 = jsMax(g(ax, az), g(bx, bz)) + 0.5;
    const Rgb HINOKI{0.62, 0.48, 0.32}, DARKWOOD{0.3, 0.22, 0.15};
    const int N = 8;
    const auto P = [&](double t, double s, double up) -> V3 { return {ax + dx * t + nx * s, y0 + up + 0.35 * jsSin(M_PI * t), az + dz * t + nz * s}; };
    for (int i = 0; i < N; i++) {
      const double t0 = (double)i / N, t1 = (double)(i + 1) / N;
      out.quad({P(t0, -w, 0), P(t1, -w, 0), P(t1, w, 0), P(t0, w, 0)}, {0, 1, 0}, UVQ, HINOKI, surfaceTag("clapboard"));
      for (const double s : {-1.0, 1.0}) {
        strut(out, P(t0, w * s, 0.9), P(t1, w * s, 0.9), 0.06, 0.06, DARKWOOD);
        strut(out, P(t0, w * s, 0.45), P(t1, w * s, 0.45), 0.04, 0.04, DARKWOOD);
        const V3 q = P(t0, w * s, 0.45);
        box(out, q[0], q[1], q[2], 0.06, 0.45, 0.06, DARKWOOD, 0);
      }
    }
    for (int i = 1; i < N; i += 2) for (const double s : {-1.0, 1.0}) {
      const V3 p = P((double)i / N, w * 0.8 * s, 0);
      strut(out, {p[0], p[1], p[2]}, {p[0], g(p[0], p[2]) - 0.5, p[2]}, 0.1, 0.1, DARKWOOD);
    }
  }
  // :411 the stream
  {
    const LP A = L(STREAM[0][0], STREAM[0][1]), Bp = L(STREAM[1][0], STREAM[1][1]);
    const double ax = A[0], az = A[1], bx = Bp[0], bz = Bp[1];
    const double len = jsHypot({bx - ax, bz - az}), nx = -(bz - az) / len, nz = (bx - ax) / len;
    const int n = (int)jsMax(2, jsRound(len / 0.8));
    double prev = INFINITY;
    struct S { double x, z, y; };
    std::vector<S> pts;
    for (int i = 0; i <= n; i++) {
      const double t = (double)i / n, x = ax + (bx - ax) * t, z = az + (bz - az) * t;
      const double y = jsMin(prev, g(x, z) + 0.06);
      prev = y;
      pts.push_back({x, z, y});
    }
    const double W = 0.7;
    for (int i = 0; i < n; i++) {
      const S a = pts[i], b = pts[i + 1];
      out.quad({V3{a.x - nx * W, a.y, a.z - nz * W}, V3{b.x - nx * W, b.y, b.z - nz * W}, V3{b.x + nx * W, b.y, b.z + nz * W}, V3{a.x + nx * W, a.y, a.z + nz * W}}, {0, 1, 0}, UVQ, WATER, 0);
    }
  }
}

}  // namespace lmt23_tea_landscape_ts
}  // namespace geo
