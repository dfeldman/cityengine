// landmarks/sf/ccsf-mission.ts — ccsfMissionBartlett, ccsfMissionValencia. `// ccsf-mission.ts:N`. signText is a documented no-op.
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
namespace sf_lmt5_ccsf_mission_ts {

constexpr Rgb BLUE{0.16, 0.2, 0.62};  // :21
constexpr Rgb PALE{0.8, 0.79, 0.75};
constexpr Rgb FRET{0.6, 0.6, 0.58};
constexpr Rgb GLASS{0.32, 0.44, 0.52};
constexpr Rgb STEEL{0.78, 0.8, 0.82};
constexpr double BASE = 5;

// ccsf-mission.ts:28
inline void skin(MeshBuilder& out, const Fit& fit, double H) {
  {
    Fit f2 = fit; f2.height = H;
    TowerSpec s;
    s.height = H;
    BaseSpec b; b.height = BASE; b.face = lmt1::TFB(FaceKind::punched, BLUE).glass(Rgb{0.22, 0.26, 0.3}).pitch(6).solid(0.55).floor(BASE).mat("tile");
    s.base = b;
    s.tiers = {lmt1::mkTier(H, lmt1::TFB(FaceKind::punched, PALE).glass(GLASS).pitch(3.6).solid(0.55).floor(3.7).mat("stucco"))};
    s.roof = Rgb{0.55, 0.55, 0.55};
    s.crown = lmt1::mkCrown("parapet", 0.8, PALE, "stucco");
    tower(out, f2, s);
  }
  const Ring ring = towerRing(fit);
  const double st = surfaceTag("stucco");
  for (size_t i = 0; i < ring.size(); i++) {  // :40
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 6) continue;
    for (double y = BASE + 3.7; y < H - 1; y += 3.7) {
      for (double u = -e.L / 2 + 0.8; u < e.L / 2 - 0.8; u += 1.6) {
        const double x = e.mid.x + e.tx * u + e.nx * 0.08, z = e.mid.z + e.tz * u + e.nz * 0.08;
        boxAlong(out, x, y - 0.35, z, 0.6, 0.08, 0.06, e.heading, FRET, st);
        boxAlong(out, x + e.tx * 0.5, y - 0.2, z + e.tz * 0.5, 0.08, 0.22, 0.06, e.heading, FRET, st);
        boxAlong(out, x + e.tx * 0.25, y - 0.02, z + e.tz * 0.25, 0.32, 0.06, 0.06, e.heading, FRET, st);
      }
    }
  }
}

// ccsf-mission.ts:56 disc
inline void discOn(MeshBuilder& out, double cx, double cy, double cz, double tx, double tz, double nx, double nz, double r) {
  const std::array<std::pair<double, Rgb>, 5> rings = {{{1, Rgb{0.78, 0.46, 0.34}}, {0.82, Rgb{0.88, 0.8, 0.64}}, {0.66, Rgb{0.3, 0.5, 0.66}}, {0.46, Rgb{0.86, 0.62, 0.3}}, {0.24, Rgb{0.62, 0.34, 0.3}}}};
  const int n = 28;
  for (int k = 0; k < 5; k++) {
    const double f = rings[k].first;
    const Rgb c = rings[k].second;
    const double rr = r * f, o = 0.04 * k;
    for (int i = 0; i < n; i++) {
      const double a0 = (i / (double)n) * M_PI * 2, a1 = ((i + 1) / (double)n) * M_PI * 2;
      auto P = [&](double a, double q) -> V3 { return {cx + tx * jsCos(a) * q + nx * o, cy + jsSin(a) * q, cz + tz * jsCos(a) * q + nz * o}; };
      const V3 C{cx + nx * o, cy, cz + nz * o};
      out.quad({{C, P(a0, rr), P(a1, rr), C}}, {nx, 0, nz}, UVQ, c, 0);
    }
  }
}

// ccsf-mission.ts:70
inline void ccsfMissionBartlett(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 8 && fit.height < 20 ? fit.height : 12;
  skin(out, fit, H);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 180));
  const double G = jsMax(0, fit.grade.value_or(0));
  auto W = [&](double u, double o) -> std::array<double, 2> { return {e.mid.x + e.tx * u + e.nx * o, e.mid.z + e.tz * u + e.nz * o}; };
  const double eu = -e.L * 0.18;
  const auto a = W(eu, 1.2);
  boxAlong(out, a[0], G + H / 2, a[1], 6, H / 2, 1.2, e.heading, GLASS, surfaceTag("glass"));
  const double metal = surfaceTag("metal");
  for (int k = -3; k <= 3; k++) {
    const auto p = W(eu + k * 2, 2.45);
    boxAlong(out, p[0], G + H / 2, p[1], 0.08, H / 2, 0.08, e.heading, STEEL, metal);
  }
  for (double s : {-1.0, 1.0}) {
    const auto a0 = W(eu + s * 5.5, 2.5), a1 = W(eu, 2.5);
    strut(out, {a0[0], G + H - 0.5, a0[1]}, {a1[0], G + BASE + 1.5, a1[1]}, 0.12, 0.12, STEEL, metal);
  }
  const auto d2 = W(eu, 2.58);  // :88
  const auto d = W(eu, 2.6);
  discOn(out, d[0], G + BASE + 3.9, d[1], e.tx, e.tz, e.nx, e.nz, 3.2);
  signText(out, "CCSF", d2[0], G + BASE - 0.1, d2[1], 1, Rgb{0.66, 0.38, 0.32}, e.heading);  // ccsf-mission.ts:89
  const auto c = W(eu, 3.2);
  boxAlong(out, c[0], G + 3.6, c[1], 6.5, 0.25, 2, e.heading, {0.55, 0.57, 0.6}, metal);
  { const auto t = W(eu, 5.22); signText(out, "MISSION CAMPUS", t[0], G + 3.6, t[1], 0.35, Rgb{0.9, 0.88, 0.84}, e.heading); }  // :93
  const auto b = W(eu + 9, 0.4);
  boxAlong(out, b[0], G + (H + 3) / 2, b[1], 2.6, (H + 3) / 2, 0.8, e.heading, BLUE, surfaceTag("tile"));
}

// ccsf-mission.ts:98
inline void ccsfMissionValencia(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 10 && fit.height < 24 ? fit.height : 16;
  skin(out, fit, H);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, lmt2::edgeFacing(ring, 180));
  const double G = jsMax(0, fit.grade.value_or(0));
  const double bx = e.mid.x + e.tx * e.L * 0.25 + e.nx * 0.4, bz = e.mid.z + e.tz * e.L * 0.25 + e.nz * 0.4;
  boxAlong(out, bx, G + (H + 2) / 2, bz, 2.6, (H + 2) / 2, 0.8, e.heading, BLUE, surfaceTag("tile"));
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "ccsfMissionBartlett") ccsfMissionBartlett(out, f);
  else if (k == "ccsfMissionValencia") ccsfMissionValencia(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "ccsfMissionBartlett" || k == "ccsfMissionValencia"; }

}  // namespace sf_lmt5_ccsf_mission_ts
}  // namespace geo
