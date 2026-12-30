// landmarks/sf/art-institute.ts — sfaiMain, sfaiAddition. `// art-institute.ts:N`. signText is a documented no-op.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "sf_lmt1.hpp"
#include "sf_lmt2_common.hpp"
#include "fit.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt5_art_institute_ts {

constexpr Rgb CONCRETE{0.63, 0.62, 0.58};  // :30
constexpr Rgb CARVED{0.8, 0.75, 0.65};
constexpr Rgb TILE{0.56, 0.29, 0.21};
constexpr Rgb RED{0.55, 0.14, 0.12};
constexpr Rgb GLASS{0.2, 0.23, 0.26};
constexpr Rgb DARK{0.12, 0.11, 0.1};

// art-institute.ts:38 wall(ring, i): a wall of the ring and a box ON it
struct Wall {
  EdgeAt e;
  void on(MeshBuilder& out, double u, double y, double o, double w, double h, double d, const Rgb& c, double tag) const {
    boxAlong(out, e.mid.x + e.tx * u + e.nx * o, y, e.mid.z + e.tz * u + e.nz * o, w / 2, h / 2, d / 2, e.heading, c, tag);
  }
  void on(MeshBuilder& out, double u, double y, double o, double w, double h, double d, const Rgb& c) const { on(out, u, y, o, w, h, d, c, surfaceTag("concrete")); }
};
inline Wall wall(const Ring& ring, int i) { return Wall{edgeAt(ring, i)}; }

// art-institute.ts:47 archOn
inline void archOn(MeshBuilder& out, const Wall& on, double u, double y0, double w, double h, double o, const Rgb& c, double tag = 0) {
  const double r = w / 2, shaft = h - r;
  on.on(out, u, y0 + shaft / 2, o, w, shaft, 0.08, c, tag);
  const int n = 6;
  for (int k = 0; k < n; k++) {
    const double a = ((k + 0.5) / n) * (M_PI / 2);
    on.on(out, u, y0 + shaft + (r * k) / n + r / n / 2, o, 2 * r * jsCos(a), r / n, 0.08, c, tag);
  }
}

// art-institute.ts:57
inline void sfaiMain(MeshBuilder& out, const Fit& fit) {
  const double G = jsMax(0, fit.grade.value_or(0));
  const double H = G + 9;
  {
    TowerSpec s;
    s.height = H;
    s.tiers = {lmt1::mkTier(H, lmt1::TFB(FaceKind::blank, CONCRETE).mat("concrete"))};
    s.roof = TILE;
    s.crown = lmt1::mkCrown("parapet", 0.45, TILE, "tile");
    tower(out, fit, s);
  }
  const Ring ring = towerRing(fit);
  const Wall front = wall(ring, lmt2::edgeFacing(ring, 180));
  const EdgeAt& e = front.e;
  const double east = e.tx >= 0 ? 1 : -1;
  const double L = e.L;
  auto at = [&](double u) -> double { return u * east; };
  const double ash = surfaceTag("ashlar"), conc = surfaceTag("concrete");
  {  // art-institute.ts:68
    const double lx = e.mid.x + e.tx * at(L * 0.12) + e.nx * 0.06, lz = e.mid.z + e.tz * at(L * 0.12) + e.nz * 0.06;
    signText(out, "SAN FRANCISCO ART INSTITUTE", lx, G + 4.2, lz, 0.75, Rgb{0.2, 0.19, 0.17}, e.heading);
    const double nx = e.mid.x + e.tx * at(L * 0.02) + e.nx * 0.06, nz = e.mid.z + e.tz * at(L * 0.02) + e.nz * 0.06;
    signText(out, "800 CHESTNUT", nx, G + 3, nz, 0.45, Rgb{0.2, 0.19, 0.17}, e.heading);
  }
  const double pu = at(-L / 2 + 6);
  front.on(out, pu, G + 5.5, 0.6, 7, 11, 1.2, CARVED, ash);
  for (double s : {-1.0, 1.0}) front.on(out, pu + s * 2.6, G + 4, 1.4, 1, 8, 0.6, CARVED, ash);
  front.on(out, pu, G + 8.6, 1.5, 7.6, 0.6, 0.8, CARVED, ash);
  for (double s : {-1.0, 1.0}) {
    front.on(out, pu + s * 2.4, G + 10, 1.25, 2.6, 0.7, 0.6, CARVED, ash);
    front.on(out, pu + s * 1.6, G + 10.6, 1.25, 1, 1.2, 0.6, CARVED, ash);
  }
  archOn(out, front, pu, G, 3.2, 6.2, 1.25, RED, surfaceTag("clapboard"));
  const double tu = pu + at(7), back = 7, T = 6, top = G + 26;  // :88
  const double tx = e.mid.x + e.tx * tu - e.nx * back, tz = e.mid.z + e.tz * tu - e.nz * back;
  boxAlong(out, tx, (top - 4.5) / 2, tz, T / 2, (top - 4.5) / 2, T / 2, e.heading, CONCRETE, conc);
  for (int side = 0; side < 4; side++) {  // :92
    const double hd = e.heading + (side * M_PI) / 2;
    const double sx = jsSin(hd), cz = jsCos(hd);
    auto P = [&](double u, double o) -> std::array<double, 2> { return {tx + jsCos(hd) * u + sx * o, tz - jsSin(hd) * u + cz * o}; };
    const auto o0 = P(0, T / 2 - 0.4);
    boxAlong(out, o0[0], top - 2.4, o0[1], T / 2 - 0.6, 2, 0.1, hd, DARK, 0);
    for (double u : {-T / 2 + 0.35, 0.0, T / 2 - 0.35}) {
      const auto p = P(u, T / 2 - 0.35);
      boxAlong(out, p[0], top - 2.6, p[1], u == 0 ? 0.25 : 0.35, 1.9, 0.35, hd, CONCRETE, conc);
    }
    for (double u : {-T / 4, T / 4}) {
      const auto p = P(u, T / 2 - 0.35);
      for (int k = 0; k < 3; k++) boxAlong(out, p[0], top - 0.75 + k * 0.25, p[1], (T / 4 - 0.25) * (1 - k * 0.3), 0.13, 0.35, hd, CONCRETE, conc);
      const auto r = P(u, T / 2 - 0.1);
      boxAlong(out, r[0], top - 4.1, r[1], T / 4 - 0.4, 0.4, 0.04, hd, RED, surfaceTag("metal"));
    }
    const auto w = P(0, T / 2 + 0.02);
    for (double y : {G + 11, G + 15, G + 18.5}) boxAlong(out, w[0], y, w[1], 0.3, 0.6, 0.03, hd, DARK, 0);
  }
  boxAlong(out, tx, top + 0.15, tz, T / 2 + 0.3, 0.15, T / 2 + 0.3, e.heading, CONCRETE, conc);  // :113
  const double R = T / 2 + 0.4;
  roof(out, tx - R, tx + R, tz - R, tz + R, top + 0.3, 1.6, R, R, TILE);
  const Wall sd = wall(ring, lmt2::edgeFacing(ring, 90));  // :118
  const double S = sd.e.L;
  for (double k : {-1.0, 1.0}) {
    const double gu = k * S * 0.24, gw = jsMin(14, S * 0.42);
    const EdgeAt& E = sd.e;
    const double rise = 5, D = 12;
    auto W = [&](double u, double y, double o) -> V3 { return {E.mid.x + E.tx * u + E.nx * o, y, E.mid.z + E.tz * u + E.nz * o}; };
    const V3 a = W(gu - gw / 2, H, 0.05), b = W(gu + gw / 2, H, 0.05), t = W(gu, H + rise, 0.05);
    const std::array<V2, 4> uvT = {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}};
    out.quad({{a, b, t, t}}, {E.nx, 0, E.nz}, uvT, CONCRETE, conc);
    out.quad({{t, b, a, a}}, {-E.nx, 0, -E.nz}, uvT, CONCRETE, conc);
    for (double sgn : {-1.0, 1.0}) {
      const V3 e0 = W(gu + sgn * (gw / 2 + 0.3), H - 0.15, 0.4), e1 = W(gu + sgn * (gw / 2 + 0.3), H - 0.15, -D);
      const V3 r0 = W(gu, H + rise + 0.2, 0.4), r1 = W(gu, H + rise + 0.2, -D);
      const std::array<V3, 4> q = sgn > 0 ? std::array<V3, 4>{{e0, e1, r1, r0}} : std::array<V3, 4>{{e1, e0, r0, r1}};
      out.quad(q, {0, 1, 0}, UVQ, TILE, surfaceTag("tile"));
      const std::array<V3, 4> rq = {{q[3], q[2], q[1], q[0]}};
      out.quad(rq, {0, -1, 0}, UVQ, TILE, surfaceTag("tile"));
    }
    archOn(out, sd, gu, H - 4.5, gw * 0.5, 7.5, 0.3, GLASS, surfaceTag("glass"));
    for (int m = -2; m <= 2; m++) sd.on(out, gu + (m * gw * 0.5) / 5, H - 1.6, 0.34, 0.08, 6, 0.06, RED, surfaceTag("metal"));
    sd.on(out, gu, H - 4.6, 0.8, gw * 0.55, 0.15, 1.2, CONCRETE);
    sd.on(out, gu, H - 4.1, 1.35, gw * 0.55, 0.9, 0.06, RED, surfaceTag("metal"));
  }
}

// art-institute.ts:148
inline void sfaiAddition(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 6 && fit.height < 20 ? fit.height : 11;
  {
    TowerSpec s;
    s.height = H;
    s.tiers = {lmt1::mkTier(H, lmt1::TFB(FaceKind::bands, CONCRETE).glass(GLASS).floor(4.2).solid(0.7).mat("concrete"))};
    s.roof = Rgb{0.66, 0.64, 0.6};
    s.crown = lmt1::mkCrown("parapet", 1.1, CONCRETE, "concrete");
    tower(out, fit, s);
  }
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 0));
  const double n = jsMax(2, jsMin(5, std::floor(e.L / 9)));
  for (int k = 0; k < n; k++) {
    const double u = -e.L / 2 + ((k + 0.5) * e.L) / n;
    const double x = e.mid.x + e.tx * u - e.nx * (jsMin(fit.hx, fit.hz) * 0.5), z = e.mid.z + e.tz * u - e.nz * (jsMin(fit.hx, fit.hz) * 0.5);
    prism(out, x, z, H, H + 3.2, 2.4, 16, CONCRETE, surfaceTag("concrete"), 1.5);
    prism(out, x, z, H + 3.2, H + 3.3, 1.45, 16, GLASS, surfaceTag("glass"), 1.45);
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "sfaiMain") sfaiMain(out, f);
  else if (k == "sfaiAddition") sfaiAddition(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "sfaiMain" || k == "sfaiAddition"; }

}  // namespace sf_lmt5_art_institute_ts
}  // namespace geo
