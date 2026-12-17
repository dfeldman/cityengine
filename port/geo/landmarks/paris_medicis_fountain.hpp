// landmarks/paris/palaces/medicis-fountain.ts — medicisFountain (la Fontaine Medicis in the Luxembourg garden: grotto front, basin kerb, the Leda fountain on its back).
// Line-by-line; `// medicis-fountain.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace medicis_fountain_ts {

// medicis-fountain.ts:6-8
constexpr double FIXED_ = 0;
constexpr double HX = 7;
constexpr double HZ = 30;

// medicis-fountain.ts:116 Tunable sizes of the Leda fountain.
struct LedaT { double hw, panelY0, panelY1, entabY1, pedH, domeH, basinW, basinD, reliefH; };
inline constexpr LedaT LEDA{1.75, 1.9, 4.3, 4.8, 0.95, 1.7, 1.9, 2.4, 0.07};

// medicis-fountain.ts:168 `part` appended to `out`, raised `y`.
inline void lifted(MeshBuilder& out, const MeshBuilder& part, double y) {
  const uint32_t b = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < part.positions.size(); i += 3) {
    out.positions.push_back(part.positions[i]);
    out.positions.push_back(part.positions[i + 1] + y);
    out.positions.push_back(part.positions[i + 2]);
  }
  for (double v : part.normals) out.normals.push_back(v);
  for (double v : part.uvs) out.uvs.push_back(v);
  for (double v : part.colors) out.colors.push_back(v);
  for (uint32_t i : part.indices) out.indices.push_back(b + i);
}

// medicis-fountain.ts:119 The Leda fountain on the back (+z) of the Medicis wall.
inline void ledaFountain(MeshBuilder& out, const palaces::Pal& p, double y, double z1) {
  using palaces::rectOn;
  using palaces::slabOn;
  using palaces::pedimentOn;
  const LedaT& L = LEDA;
  const double pl = z1;
  const Rgb mask{0.16, 0.2, 0.17};
  const Rgb dome{0.42, 0.45, 0.33};
  const Rgb marble{0.7, 0.68, 0.6};
  const Face PZ = Face::pz;
  MeshBuilder o;
  // medicis-fountain.ts:128-165
  slabOn(o, PZ, pl, -L.hw - 0.2, L.hw + 0.2, -0.5, 0.45, 1.15, p.deep);
  slabOn(o, PZ, pl, -L.hw, L.hw, 0.45, L.panelY0 - 0.2, 0.9, p.stone);
  for (const double x : {-1.1, 0.0, 1.1}) {
    rectOn(o, PZ, pl + 0.9, x - 0.3, x + 0.3, 0.85, 1.45, mask, 0.05);
    rectOn(o, PZ, pl + 0.9, x - 0.18, x + 0.18, 0.7, 0.85, p.dark, 0.05);
  }
  for (const double x : {-0.55, 0.55}) slabOn(o, PZ, pl, x - 0.1, x + 0.1, 0.45, L.panelY0 - 0.2, 1.0, p.trim);
  slabOn(o, PZ, pl, -L.hw - 0.1, L.hw + 0.1, L.panelY0 - 0.2, L.panelY0, 1.05, p.trim);
  slabOn(o, PZ, pl, -L.hw, L.hw, L.panelY0, L.panelY1 + 0.25, 0.7, p.stone);
  for (const double s : {-1.0, 1.0}) slabOn(o, PZ, pl, s * (L.hw - 0.12) - 0.1, s * (L.hw - 0.12) + 0.1, L.panelY0 + 0.2, L.panelY1, 0.8, p.trim);
  rectOn(o, PZ, pl + 0.7, -1.3, 1.3, L.panelY0 + 0.3, L.panelY1 - 0.1, p.deep, 0.02);
  slabOn(o, PZ, pl + 0.7, -0.2, 0.9, L.panelY0 + 0.5, L.panelY0 + 0.75, L.reliefH, marble);
  slabOn(o, PZ, pl + 0.7, 0.1, 0.5, L.panelY0 + 0.75, L.panelY0 + 1.5, L.reliefH, marble);
  slabOn(o, PZ, pl + 0.7, -0.75, -0.2, L.panelY0 + 0.5, L.panelY0 + 0.7, L.reliefH, p.trim);
  slabOn(o, PZ, pl + 0.7, -1.1, -0.9, L.panelY0 + 0.45, L.panelY0 + 1.3, L.reliefH, marble);
  slabOn(o, PZ, pl + 0.7, 1.0, 1.15, L.panelY0 + 0.4, L.panelY0 + 1.7, L.reliefH, p.trim);
  slabOn(o, PZ, pl, -L.hw - 0.15, L.hw + 0.15, L.panelY1 + 0.25, L.entabY1, 0.95, p.trim);
  pedimentOn(o, PZ, pl + 0.95, -L.hw - 0.2, L.hw + 0.2, L.entabY1, L.pedH, 0.4, p.trim);
  rectOn(o, PZ, pl + 0.95, -0.4, 0.4, L.entabY1 + 0.15, L.entabY1 + 0.6, Rgb{0.55, 0.52, 0.45}, 0.42);
  for (const double s : {-1.0, 1.0}) {
    slabOn(o, PZ, pl + 0.5, s * 1.15 - 0.4, s * 1.15 + 0.4, L.entabY1 + 0.35, L.entabY1 + 0.6, 0.5, marble);
    slabOn(o, PZ, pl + 0.5, s * 0.8 - 0.12, s * 0.8 + 0.12, L.entabY1 + 0.6, L.entabY1 + 1.0, 0.4, marble);
  }
  prism(o, 0, pl + 0.3, L.entabY1, L.entabY1 + L.domeH, 1.5, 12, dome, FIXED_, 0.1);
  prism(o, 0, pl + 0.3, L.entabY1 + L.domeH, L.entabY1 + L.domeH + 0.4, 0.14, 8, p.trim, FIXED_, 0.1);
  const double b0 = pl + 1.2, b1 = b0 + L.basinD;
  block(o, -L.basinW, L.basinW, b0, b1, -0.5, 0.45, p.trim);
  block(o, -L.basinW + 0.25, L.basinW - 0.25, b0 + 0.25, b1 - 0.25, 0.4, 0.47, Rgb{0.4, 0.55, 0.6});
  prism(o, 0, (b0 + b1) / 2, 0.45, 2.2, 0.03, 6, Rgb{0.85, 0.92, 0.95}, FIXED_, 0.015);
  lifted(out, o, y);
}

// medicis-fountain.ts:34 draw
inline void draw(MeshBuilder& base, const std::function<double(double, double)>& g) {
  using palaces::rectOn;
  using palaces::slabOn;
  using palaces::archOn;
  using palaces::pedimentOn;
  const Face MZ = Face::mz;
  MeshBuilder out;
  const palaces::Pal p = palaces::palette("#cfc5ad");
  const Rgb rock{0.55, 0.52, 0.46};
  const Rgb marble{0.93, 0.92, 0.88};
  const Rgb bronze{0.2, 0.24, 0.2};
  const double z0 = 26.4;
  const double z1 = 29.8;
  const double w = 5.6;
  // medicis-fountain.ts:46-48 the body and its vermiculated rustication
  block(out, -w, w, z0, z1, 0, 8.6, p.stone);
  for (double y = 0.6; y < 8; y += 0.62) rectOn(out, MZ, z0, -w, w, y - 0.08, y + 0.08, p.deep, 0.03);
  // medicis-fountain.ts:50-55 the four banded columns
  for (const double x : {-4.6, -2.0, 2.0, 4.6}) {
    box(out, x, 0.7, z0 - 0.55, 0.7, 0.7, 0.55, p.trim, FIXED_);
    prism(out, x, z0 - 0.55, 1.4, 6.9, 0.48, 10, p.stone, FIXED_);
    for (double y = 1.8; y < 6.8; y += 0.7) prism(out, x, z0 - 0.55, y, y + 0.32, 0.6, 10, p.deep, FIXED_, 0.56);
    box(out, x, 7.05, z0 - 0.55, 0.62, 0.15, 0.62, p.trim, FIXED_);
  }
  // medicis-fountain.ts:57-65 the central niche
  archOn(out, MZ, z0, 0, 1.0, 3.0, 5.6, p.dark, 0.04);
  block(out, -1.4, 1.4, z0 - 0.4, z0 + 0.2, 0.6, 2.2, rock);
  block(out, -1.0, 1.0, z0 - 0.2, z0 + 0.2, 2.2, 3.4, rock);
  prism(out, 0.2, z0 - 0.15, 3.4, 5.2, 0.75, 8, bronze, FIXED_, 0.55);
  box(out, 0.55, 5.35, z0 - 0.35, 0.42, 0.38, 0.38, bronze, FIXED_);
  box(out, -0.5, 4.6, z0 - 0.5, 0.7, 0.18, 0.18, bronze, FIXED_);
  box(out, 0, 2.55, z0 - 0.65, 0.9, 0.22, 0.32, marble, FIXED_);
  box(out, -0.45, 2.85, z0 - 0.6, 0.26, 0.26, 0.26, marble, FIXED_);
  // medicis-fountain.ts:67-71 the two side niches and their statues
  for (const double x : {-3.3, 3.3}) {
    archOn(out, MZ, z0, x, 2.0, 1.2, 3.4, p.dark, 0.04);
    prism(out, x, z0 - 0.25, 2.0, 4.9, 0.32, 8, marble, FIXED_, 0.22);
    prism(out, x, z0 - 0.25, 4.9, 5.3, 0.17, 8, marble, FIXED_, 0.13);
  }
  // medicis-fountain.ts:73-75 a small upper basin
  block(out, -1.6, 1.6, z0 - 1.6, z0, 0.9, 1.2, p.trim);
  rectOn(out, MZ, z0 - 1.6, -1.2, 1.2, 0.3, 0.9, Rgb{0.55, 0.68, 0.72}, 0.02);
  // medicis-fountain.ts:76-92 the entablature and attic
  slabOn(out, MZ, z0, -w - 0.4, w + 0.4, 7.2, 8.0, 1.0, p.trim);
  block(out, -w - 0.5, w + 0.5, z0 - 1.25, z1 + 0.3, 8.0, 8.4, p.trim);
  block(out, -3.0, 3.0, z0 - 0.2, z1, 8.4, 9.8, p.stone);
  pedimentOn(out, MZ, z0 - 0.2, -3.4, 3.4, 9.8, 1.5, 0.5, p.trim);
  block(out, -0.9, 0.9, z0 - 0.45, z0 - 0.2, 8.6, 10.4, p.trim);
  box(out, 0, 9.7, z0 - 0.5, 0.45, 0.45, 0.05, Rgb{0.78, 0.66, 0.36}, FIXED_);
  for (const double s : {-1.0, 1.0}) {
    box(out, s * 2.0, 9.0, z0 - 0.5, 1.2, 0.3, 0.35, marble, FIXED_);
    box(out, s * 1.3, 9.45, z0 - 0.5, 0.3, 0.35, 0.3, marble, FIXED_);
    prism(out, s * (w - 0.2), z0 - 0.3, 8.4, 8.7, 0.25, 8, p.trim, FIXED_, 0.42);
    prism(out, s * (w - 0.2), z0 - 0.3, 8.7, 9.4, 0.42, 8, p.trim, FIXED_, 0.28);
    prism(out, s * (w - 0.2), z0 - 0.3, 9.4, 9.8, 0.12, 6, p.trim, FIXED_, 0.02);
  }
  lifted(base, out, g(0, 28));
  ledaFountain(base, p, g(0, z1 + 1.5), z1);
  // medicis-fountain.ts:95-114 the basin's kerb in lengths that each stand on their own ground, and the urns down its sides
  const double bz0 = -29.8;
  const double bz1 = z0 - 1.6;
  const double bw = 6.0;
  const Rgb kerb = p.trim;
  const int n = 14;
  for (int i = 0; i < n; i++) {
    const double za = bz0 - 0.5 + ((bz1 - bz0 + 0.5) * i) / n;
    const double zb = bz0 - 0.5 + ((bz1 - bz0 + 0.5) * (i + 1)) / n;
    for (const double s : {-1.0, 1.0}) {
      const double y = g(s * (bw + 0.25), (za + zb) / 2);
      block(base, s < 0 ? -bw - 0.5 : bw, s < 0 ? -bw : bw + 0.5, za, zb, y - 0.4, y + 0.55, kerb);
    }
  }
  for (const double z : {bz0, bz1}) { const double y = g(0, z); block(base, -bw, bw, z - 0.5, z, y - 0.4, y + 0.55, kerb); }
  for (double z = bz0 + 3; z < bz1 - 2; z += 7.2) {
    for (const double s : {-1.0, 1.0}) {
      const double x = s * (bw + 0.25);
      const double y = g(x, z);
      box(base, x, y + 0.95, z, 0.3, 0.4, 0.3, kerb, FIXED_);
      prism(base, x, z, y + 1.35, y + 1.55, 0.18, 8, kerb, FIXED_, 0.38);
      prism(base, x, z, y + 1.55, y + 2.15, 0.38, 8, kerb, FIXED_, 0.24);
    }
  }
}

}  // namespace medicis_fountain_ts

// medicis-fountain.ts:24 medicisFountain
inline void medicisFountain(MeshBuilder& out, const Fit& fit) {
  using namespace medicis_fountain_ts;
  const double sx = fit.hx / HX;
  const double sz = fit.hz / HZ;
  const std::function<double(double, double)> g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x * sx, z * sz) : 0.0; };
  palaces::fitted(out, fit, HX, HZ, [&](MeshBuilder& q) { medicis_fountain_ts::draw(q, g); });
}

}  // namespace geo
