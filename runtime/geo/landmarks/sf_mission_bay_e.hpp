// landmarks/sf/mission-bay.ts:1022-1094 — hooperBridge, uiwShop. Line-by-line. (agent sfB7)
#pragma once
#include "sf_mission_bay_a.hpp"

namespace geo {
namespace sf_mission_bay_e_ts {
using namespace sf_mission_bay_ts;

inline void hooperBridge(MeshBuilder& out, const Fit& fit) {  // :1022
  const double G = 6, TOP = G + 3 * 4.5;
  box(out, 0, (G + TOP) / 2, 0, fit.hx, (TOP - G) / 2, fit.hz, Rgb{0.12, 0.14, 0.17}, surfaceTag("glass"));
  for (int k = 0; k < 3; k++) box(out, 0, G + k * 4.5 + 0.3, 0, fit.hx + 0.02, 0.3, fit.hz + 0.05, Rgb{0.82, 0.81, 0.78}, surfaceTag("concrete"));
  box(out, 0, TOP + 0.4, 0, fit.hx + 0.02, 0.4, fit.hz + 0.05, Rgb{0.38, 0.29, 0.22}, surfaceTag("metal"));
}

inline void uiwShop(MeshBuilder& out, const Fit& fit) {  // :1038
  const Rgb BRICK{0.44, 0.22, 0.17}, RUST{0.42, 0.3, 0.23}, ROOFC{0.3, 0.28, 0.26}, DARKG{0.14, 0.15, 0.16};
  const double WALL = 10;
  TowerSpec s; s.height = WALL;
  BaseSpec b; b.height = 5; b.face = F(FaceKind::punched, "brick", BRICK, DARKG, 3, 0.5, NA, 5); b.face.arched = true; s.base = b;
  TowerFace tf = F(FaceKind::punched, "brick", BRICK, DARKG, 3, 0.55, NA, 5); tf.arched = true;
  s.tiers = {Tc(WALL, tf, 0.3, 0.5, Rgb{0.4, 0.2, 0.15})};
  s.roof = ROOFC;
  Crown cr; cr.kind = "flat"; s.crown = cr;
  tower(out, withHeight(fit, WALL), s);
  const double brick = surfaceTag("brick"), metal = surfaceTag("metal"), glass = surfaceTag("glass");
  const Ring ring = towerRing(fit);
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 8) continue;
    const double n = std::round(e.L / 6);
    for (int k = 0; k <= n; k++) {
      const double u = -e.L / 2 + (k * e.L) / n;
      boxAlong(out, e.mid.x + e.tx * u + e.nx * 0.2, WALL / 2, e.mid.z + e.tz * u + e.nz * 0.2, 0.45, WALL / 2, 0.25, e.heading, BRICK, brick);
    }
  }
  const bool along = fit.hx >= fit.hz;
  const double L = (along ? fit.hx : fit.hz) - 0.4, Wn = (along ? fit.hz : fit.hx) * 0.55;
  auto P = [&](double u, double y, double v) { return along ? V3{u, y, v} : V3{v, y, u}; };
  const double C = WALL + 3.5, R = C + Wn * 0.55;
  for (double s2 : {-1.0, 1.0}) {
    const V3 p0 = P(0, 0, s2 * Wn);
    box(out, p0[0], (WALL + C) / 2, p0[2], along ? L : 0.15, (C - WALL) / 2, along ? 0.15 : L, RUST, metal);
    const V3 n = along ? V3{0, 1, s2 * 0.6} : V3{s2 * 0.6, 1, 0};
    const V3 q[4] = {P(-L, C, s2 * (Wn + 0.4)), P(L, C, s2 * (Wn + 0.4)), P(L, R, 0), P(-L, R, 0)};
    out.quad(s2 > 0 ? std::array<V3, 4>{q[0], q[1], q[2], q[3]} : std::array<V3, 4>{q[1], q[0], q[3], q[2]}, n, UVQ, ROOFC, metal);
    for (double u = -L + 3; u < L - 2; u += 6) {
      const V3 w = P(u, 0, s2 * (Wn + 0.1));
      box(out, w[0], WALL + 1.75, w[2], along ? 1 : 0.05, 1.2, along ? 0.05 : 1, DARKG, glass);
    }
  }
  for (double e : {-1.0, 1.0}) {
    const V3 fc[4] = {P(e * L, WALL, -Wn), P(e * L, WALL, Wn), P(e * L, R, 0), P(e * L, R, 0)};
    const V3 fn = along ? V3{e, 0, 0} : V3{0, 0, e};
    out.quad(e > 0 ? std::array<V3, 4>{fc[0], fc[1], fc[2], fc[3]} : std::array<V3, 4>{fc[1], fc[0], fc[3], fc[2]}, fn, UVQ, RUST, metal);
    const int fan = 5;
    for (int k = 0; k < fan; k++) {
      const double v = (-1 + (2 * (k + 0.5)) / fan) * Wn * 0.8;
      const double top = R - std::fabs(v) * ((R - WALL) / Wn) - 1.2;
      const double h = jsMax(1.5, top - (WALL + 0.8));
      const V3 w = P(e * (L + 0.06), 0, v);
      box(out, w[0], WALL + 0.8 + h / 2, w[2], along ? 0.05 : Wn * 0.11, h / 2, along ? Wn * 0.11 : 0.05, DARKG, glass);
      const V3 a = P(e * (L + 0.06), 0, v);
      box(out, a[0], WALL + 0.8 + h + 0.25, a[2], along ? 0.05 : Wn * 0.07, 0.25, along ? Wn * 0.07 : 0.05, DARKG, glass);
    }
  }
}

inline bool has(const std::string& key) { return key == "hooperBridge" || key == "uiwShop"; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "hooperBridge") { hooperBridge(out, fit); return true; }
  if (key == "uiwShop") { uiwShop(out, fit); return true; }
  return false;
}

}  // namespace sf_mission_bay_e_ts
}  // namespace geo
