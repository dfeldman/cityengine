// landmarks/sf/gg-commons.ts — ggCommonsHouse, ggCommonsGateway, ggCommonsPodiumDrumm, ggCommonsPodiumFront. `// gg-commons.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "sf_lmt1.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt5_gg_commons_ts {

constexpr Rgb BRICK{0.3, 0.14, 0.12};  // :20
constexpr Rgb BRICK_DARK{0.24, 0.11, 0.1};
constexpr Rgb GLASS{0.13, 0.13, 0.15};
constexpr Rgb AWNING{0.17, 0.17, 0.19};
constexpr Rgb SKYLIGHT{0.15, 0.17, 0.2};
constexpr Rgb ROOF{0.58, 0.46, 0.41};
constexpr double BASE = 6.4;

// gg-commons.ts:26
inline void ggCommonsHouse(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 6 && fit.height < 20 ? fit.height : 14;
  const Ring ring = towerRing(fit);
  const bool low = H < 11;
  {
    TowerSpec spec;
    spec.height = H;
    BaseSpec bs;
    bs.height = jsMin(BASE, H - 3);
    bs.face = lmt1::TFB(FaceKind::punched, BRICK_DARK).mat("brick").glass(GLASS).pitch(3.6).solid(0.38).floor(BASE).arched();
    spec.base = bs;
    auto cornice = [&]() { TierCornice c; c.depth = 0.25; c.height = 0.35; c.colour = BRICK_DARK; return c; };
    if (low) {
      Tier t = lmt1::mkTier(H, lmt1::TFB(FaceKind::punched, BRICK).mat("brick").glass(GLASS).pitch(3.2).solid(0.45).floor(3.1).arched());
      t.cornice = cornice();
      spec.tiers = {t};
    } else {
      Tier t0 = lmt1::mkTier(H - 3.3, lmt1::TFB(FaceKind::punched, BRICK).mat("brick").glass(GLASS).pitch(3.2).solid(0.42).floor(3.2));
      Tier t1 = lmt1::mkTier(H, lmt1::TFB(FaceKind::punched, BRICK).mat("brick").glass(GLASS).pitch(3.2).solid(0.5).floor(3.3).arched());
      t1.cornice = cornice();
      spec.tiers = {t0, t1};
    }
    spec.roof = ROOF;
    tower(out, fit, spec);  // :29
  }
  const double brick = surfaceTag("brick");
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x; cz += p.z; }
  cx /= ring.size(); cz /= ring.size();
  struct E { P2 a, b; double L, tx, tz, nx, nz; };
  std::vector<E> edges;  // :52
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;
    const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
    if ((mx - cx) * nx + (mz - cz) * nz < 0) { nx = -nx; nz = -nz; }
    edges.push_back({a, b, L, (b.x - a.x) / L, (b.z - a.z) / L, nx, nz});
  }
  if (!low) {  // :61
    for (const E& e : edges) {
      if (e.L < 4) continue;
      const double bays = jsMax(1, jsRound(e.L / 3.2));
      const double bw = e.L / bays;
      for (int k = 0; k < bays; k++) {
        if (k % 2) continue;
        const double u = (k + 0.5) * bw;
        for (double y : {BASE + 2.6, BASE + 5.8}) {
          if (y > H - 3.5) continue;
          auto P = [&](double du, double o, double dy) -> V3 { return {e.a.x + e.tx * (u + du) + e.nx * o, y + dy, e.a.z + e.tz * (u + du) + e.nz * o}; };
          const double w = bw * 0.36;
          out.quad({{P(-w, 0.75, -0.45), P(w, 0.75, -0.45), P(w, 0.05, 0.05), P(-w, 0.05, 0.05)}}, {e.nx * 0.6, 0.8, e.nz * 0.6}, UVQ, AWNING, 0);
        }
      }
    }
  }
  const E* lp = &edges[0];  // :75
  for (const E& e : edges) if (e.L > lp->L) lp = &e;
  const E& lg = *lp;
  if (lg.L > 6) {
    const double u0 = lg.L * 0.25, u1 = lg.L * 0.75;
    auto P = [&](double u, double o, double y) -> V3 { return {lg.a.x + lg.tx * u - lg.nx * o, y, lg.a.z + lg.tz * u - lg.nz * o}; };
    out.quad({{P(u0, 0.6, H), P(u1, 0.6, H), P(u1, 3.4, H + 2.3), P(u0, 3.4, H + 2.3)}}, {lg.nx * 0.6, 0.8, lg.nz * 0.6}, UVQ, SKYLIGHT, 0);
    out.quad({{P(u1, 3.4, H), P(u0, 3.4, H), P(u0, 3.4, H + 2.3), P(u1, 3.4, H + 2.3)}}, {-lg.nx, 0, -lg.nz}, UVQ, BRICK, brick);
    for (double u : {u0, u1}) {
      const double s = u == u0 ? -1 : 1;
      out.quad({{P(u, 0.6, H), P(u, 3.4, H), P(u, 3.4, H + 2.3), P(u, 3.4, H + 2.3)}}, {lg.tx * s, 0, lg.tz * s}, UVQ, BRICK, brick);
    }
  }
  for (size_t i : {(size_t)0, ring.size() / 2}) {  // :88
    const P2 p = ring[i];
    const double dx = cx - p.x, dz = cz - p.z, d = jsOr1(jsHypot({dx, dz}));
    const double x = p.x + (dx / d) * 1.2, z = p.z + (dz / d) * 1.2;
    box(out, x, H + 1.6, z, 0.45, 1.6, 0.45, BRICK, brick);
    box(out, x, H + 3.3, z, 0.55, 0.1, 0.55, AWNING, 0);
  }
}

inline const Ring BLOCK_941869555 = {{-32.6, -40.81}, {-30.04, -40.41}, {-12.45, -37.67}, {-6.07, -36.68}, {-0.31, -35.78}, {4.25, -35.06}, {6.51, -34.72}, {10.55, -34.08}, {13.25, -33.66}, {16.84, -33.1}, {19.82, -32.65}, {23.94, -32.0}, {27.76, -31.4}, {31.18, -30.88}, {51.08, -27.77}, {50.94, -26.86}, {47.42, -4.32}, {47.11, -2.34}, {45.39, 8.74}, {43.19, 8.4}, {41.34, 20.23}, {41.08, 21.92}, {39.32, 33.2}, {35.98, 32.67}, {33.24, 50.21}, {28.94, 52.78}, {26.99, 52.47}, {25.23, 52.2}, {5.37, 49.1}, {-19.42, 45.24}, {-25.06, 44.36}, {-39.65, 42.09}, {-45.38, 41.2}, {-44.88, 38.0}, {-44.3, 34.29}, {-43.4, 28.54}, {-42.33, 21.7}, {-41.23, 14.62}, {-38.63, -2.09}, {-38.13, -5.34}, {-37.44, -9.72}, {-36.71, -14.4}, {-35.61, -21.49}, {-34.82, -26.58}, {-34.35, -29.63}, {-33.9, -32.5}};  // :113
inline const Ring BLOCK_941869556 = {{-53.73, 41.13}, {-53.52, 39.82}, {-48.39, 8.42}, {-48.07, 6.12}, {-47.2, 3.92}, {-46.02, -3.48}, {-45.7, -5.62}, {-44.05, -16.61}, {-42.87, -24.26}, {-40.6, -39.26}, {-40.32, -41.09}, {-20.32, -38.06}, {-12.71, -36.9}, {-5.07, -35.74}, {0.58, -34.89}, {7.05, -33.91}, {9.1, -33.6}, {9.72, -32.64}, {14.87, -31.79}, {22.51, -30.55}, {36.45, -28.29}, {40.94, -27.55}, {39.65, -19.61}, {39.26, -17.21}, {38.35, -11.65}, {36.66, -1.22}, {35.93, 3.18}, {35.2, 7.73}, {34.6, 11.37}, {31.95, 27.62}, {30.74, 35.0}, {28.14, 50.98}, {27.59, 54.39}, {22.05, 53.49}, {17.02, 52.67}, {15.05, 52.35}, {2.95, 50.37}, {-27.8, 45.36}};  // :115

// gg-commons.ts:117 podium(outline)
inline void podium(MeshBuilder& out, const Ring& outline) {
  double sx = 0, sz = 0;
  for (const P2& p : outline) { sx += p.x; sz += p.z; }
  const double cx = sx / outline.size(), cz = sz / outline.size();
  Ring block;
  for (const P2& p : outline) { const double d = jsOr1(jsHypot({p.x - cx, p.z - cz})); block.push_back({p.x - ((p.x - cx) / d) * 0.4, p.z - ((p.z - cz) / d) * 0.4}); }
  Fit f; f.hx = 1; f.hz = 1; f.height = BASE; f.ring = block;
  TowerSpec spec;
  spec.height = BASE;
  Tier t = lmt1::mkTier(BASE, lmt1::TFB(FaceKind::punched, BRICK_DARK).mat("brick").glass(GLASS).pitch(3.6).solid(0.38).floor(BASE).arched());
  TierCornice c; c.depth = 0.3; c.height = 0.4; c.colour = BRICK; t.cornice = c;
  spec.tiers = {t};
  spec.roof = Rgb{0.3, 0.38, 0.22};
  tower(out, f, spec);
}
inline void ggCommonsPodiumDrumm(MeshBuilder& out, const Fit&) { podium(out, BLOCK_941869555); }
inline void ggCommonsPodiumFront(MeshBuilder& out, const Fit&) { podium(out, BLOCK_941869556); }

// gg-commons.ts:129
inline void ggCommonsGateway(MeshBuilder& out, const Fit&) {
  const double brick = surfaceTag("brick"), glass = surfaceTag("glass");
  const double TOP = 16.5, R = 3.6, SPRING = 10.5;
  for (double s : {-1.0, 1.0}) box(out, s * (R + 0.9), TOP / 2, -0.6, 0.9, TOP / 2, 0.8, BRICK, brick);
  box(out, 0, TOP - 1, -0.6, R + 1.8, 1, 0.8, BRICK, brick);
  const int n = 12;
  for (int i = 0; i < n; i++) {  // :138
    const double a = ((i + 0.5) / n) * M_PI;
    const double x = jsCos(a) * (R + 0.45), y = SPRING + jsSin(a) * (R + 0.45);
    box(out, x, (y + TOP - 2) / 2 + 0.2, -0.6, (M_PI * (R + 0.45)) / n / 2 + 0.05, jsMax(0.3, (TOP - 2 - y) / 2 + 0.25), 0.8, i % 3 ? BRICK : BRICK_DARK, brick);
  }
  box(out, 0, (BASE + SPRING) / 2, -1.2, R, (SPRING - BASE) / 2, 0.08, GLASS, glass);
  const double LAND = 3.2;
  const int steps = 10;
  for (int k = 0; k < steps; k++) {
    const double y = BASE - ((k + 1) * (BASE - LAND)) / steps;
    box(out, 0, y / 2, 0.25 + k * 0.4, 1.6, y / 2 + 0.01, 0.2, k % 2 ? BRICK_DARK : BRICK, brick);
  }
  box(out, 0, LAND / 2, 5.6, 4.2, LAND / 2, 1.4, BRICK, brick);
  box(out, 0, LAND + 0.5, 6.9, 4.2, 0.5, 0.12, BRICK_DARK, brick);
  for (double s : {-1.0, 1.0}) box(out, s * 1.75, (BASE + LAND) / 2 + 0.3, 2.2, 0.12, (BASE - LAND) / 2 + 0.6, 2.1, BRICK_DARK, brick);
  for (double s : {-1.0, 1.0}) {  // :159
    const int m = 9;
    for (int k = 0; k < m; k++) {
      const double y = LAND - ((k + 1) * LAND) / m;
      const double x = s * (4.2 + 0.4 + k * 0.42);
      box(out, x, jsMax(0.05, y / 2), 5.6, 0.21, jsMax(0.05, y / 2 + 0.01), 1.1, k % 2 ? BRICK_DARK : BRICK, brick);
      box(out, x, y + 0.55, 6.85, 0.22, 0.55 + LAND / m / 2, 0.12, BRICK_DARK, brick);
    }
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "ggCommonsHouse") ggCommonsHouse(out, f);
  else if (k == "ggCommonsGateway") ggCommonsGateway(out, f);
  else if (k == "ggCommonsPodiumDrumm") ggCommonsPodiumDrumm(out, f);
  else if (k == "ggCommonsPodiumFront") ggCommonsPodiumFront(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "ggCommonsHouse" || k == "ggCommonsGateway" || k == "ggCommonsPodiumDrumm" || k == "ggCommonsPodiumFront"; }

}  // namespace sf_lmt5_gg_commons_ts
}  // namespace geo
