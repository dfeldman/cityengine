// landmarks/paris/palaces/observatoire-fountain.ts — the Fontaine de l'Observatoire (Davioud, 1874): the kerb round OSM's basin,
// the rock and pedestal, the four turning women holding the armillary sphere, the eight rearing sea-horses. The group is built
// in its own builder and lifted onto the ground at the basin's middle. Line-by-line; `// observatoire-fountain.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_fountains_fine.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace observatoire_fountain_ts {

// observatoire-fountain.ts:5-6
constexpr double FIXED = 0;
constexpr double HX = 12;
constexpr double HZ = 12;

// observatoire-fountain.ts:9-10 — OSM's basin (relation 1004052's outer ring) round the node, in this frame, simplified
inline const Ring& BASIN() {
  static const Ring basin = palaces::pts({-10.1, 0.1, -9.1, 0.0, -9.1, -1.2, -8.8, -3.0, -8.0, -5.0, -6.9, -6.6, -5.3, -8.1, -3.4, -9.1, -1.0, -9.7, 1.4, -9.7,
                                          4.1, -8.9, 6.3, -7.4, 7.9, -5.4, 8.9, -3.2, 9.2, -0.6, 10.2, -0.6, 10.7, 7.3, 5.3, 7.8, 5.9, 12.0, -4.3, 12.0, -4.7, 7.8, -9.9, 7.9});
  return basin;
}

// observatoire-fountain.ts:33 draw — `base` is the model's builder, `g` the ground under a point of its frame
inline void draw(MeshBuilder& base, const std::function<double(double, double)>& g) {
  // observatoire-fountain.ts:34
  MeshBuilder out;
  // observatoire-fountain.ts:35-36
  const palaces::Pal p = palaces::palette("#d6ccb5");
  const Rgb bronze = {0.27, 0.4, 0.34};
  const Rgb dark = shade(bronze, 0.75);
  // observatoire-fountain.ts:37-42 the kerb round OSM's basin, open toward the channel at the north end (the garden's water carries on)
  const Ring& B = BASIN();
  for (int i = 0; i < (int)B.size(); i++) {
    const EdgeAt e = edgeAt(B, i);
    if (e.mid.z > 11.5) continue;
    boxAlong(base, e.mid.x, g(e.mid.x, e.mid.z) + 0.3, e.mid.z, e.L / 2 + 0.25, 0.5, 0.3, e.heading, p.stone);
  }
  // observatoire-fountain.ts:44-47 the rock and the pedestal
  const size_t w0 = out.water.size(); if (fkit::on()) fine_fountains::observatoire(out, p.stone); else {   // (port)
  const Rgb rock = {0.42, 0.42, 0.38};
  prism(out, 0, 0, -0.2, 1.4, 3.9, 12, rock, FIXED, 3.2);
  prism(out, 0, 0, 1.4, 4.2, 1.9, 12, p.stone, FIXED, 1.6);
  prism(out, 0, 0, 4.2, 4.6, 2.2, 12, p.trim, FIXED);
  // observatoire-fountain.ts:49-62 the four women, back to back, turning; their raised arms up to the sphere
  for (int k = 0; k < 4; k++) {
    const double a = ((double)k / 4) * M_PI * 2 + M_PI / 4;
    const double x = jsSin(a) * 0.95;
    const double z = jsCos(a) * 0.95;
    prism(out, x, z, 4.6, 6.4, 0.55, 8, bronze, FIXED, 0.42);   // skirts
    prism(out, x, z, 6.4, 7.6, 0.4, 8, bronze, FIXED, 0.33);    // bodies
    box(out, x * 1.04, 7.85, z * 1.04, 0.2, 0.22, 0.2, bronze, FIXED);   // heads
    // the arms, reaching up and in to the band
    for (const double s : {-1.0, 1.0}) {
      const double b = a + s * 0.55;
      box(out, jsSin(b) * 0.85, 8.35, jsCos(b) * 0.85, 0.09, 0.7, 0.09, bronze, FIXED);
    }
  }
  // observatoire-fountain.ts:64-79 the armillary sphere: the meridian rings and the zodiac band, the globe inside
  const double cy = 9.9;
  const double cr = 1.25;
  const int n = 16;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    // the band, tilted
    auto P = [&](double a, double rr) -> std::array<double, 3> { return {jsCos(a) * rr, cy + jsSin(a) * rr * 0.4, jsSin(a) * rr}; };
    const auto p0 = P(a0, cr);
    const auto p1 = P(a1, cr);
    box(out, (p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2, (p0[2] + p1[2]) / 2, 0.16, 0.14, 0.16, bronze, FIXED);
    // two meridians
    for (const double t : {0.0, M_PI / 2}) {
      auto m = [&](double a) -> std::array<double, 3> { return {jsCos(t) * jsCos(a) * cr, cy + jsSin(a) * cr, jsSin(t) * jsCos(a) * cr}; };
      const auto q0 = m(a0);
      const auto q1 = m(a1);
      box(out, (q0[0] + q1[0]) / 2, (q0[1] + q1[1]) / 2, (q0[2] + q1[2]) / 2, 0.07, 0.07, 0.07, dark, FIXED);
    }
  }
  prism(out, 0, 0, cy - 0.55, cy + 0.55, 0.55, 10, dark, FIXED, 0.55);
  prism(out, 0, 0, cy + 1.25, cy + 1.7, 0.06, 6, bronze, FIXED);
  // observatoire-fountain.ts:81-95 the eight sea-horses rearing round the rock, the turtles between them
  for (int k = 0; k < 8; k++) {
    const double a = ((double)k / 8) * M_PI * 2;
    const double r = 6.2;
    const double x = jsSin(a) * r;
    const double z = jsCos(a) * r;
    const double h = jsAtan2(-x, -z);
    // the body leaning up toward the group, the forelegs pawing, the fish's tail curling back in the water
    boxAlong(out, x * 0.93, 1.3, z * 0.93, 0.45, 0.55, 1.1, h, bronze);
    boxAlong(out, x * 0.86, 2.2, z * 0.86, 0.3, 0.5, 0.35, h, bronze);     // neck and head
    boxAlong(out, x * 0.84, 2.75, z * 0.84, 0.22, 0.22, 0.4, h, bronze);
    boxAlong(out, x * 0.85, 1.35, z * 0.85, 0.42, 0.1, 0.12, h, dark);     // forelegs
    boxAlong(out, x * 1.08, 0.45, z * 1.08, 0.3, 0.35, 0.8, h, dark);      // the tail
    const double t = a + M_PI / 8;
    block(out, jsSin(t) * 4.6 - 0.45, jsSin(t) * 4.6 + 0.45, jsCos(t) * 4.6 - 0.45, jsCos(t) * 4.6 + 0.45, 0, 0.45, dark);
  }
  }
  // observatoire-fountain.ts:97-103 the group, lifted onto the ground at the middle of the basin
  const double y = g(0, 0);
  const size_t b0 = base.vertexCount(); water::liftFrom(out.water, w0, y); for (size_t i = w0; i < out.water.size(); i++) { if (out.water[i].hasLand) out.water[i].land += y; base.water.push_back(out.water[i]); }   // (port)
  for (size_t i = 0; i < out.positions.size(); i += 3) {
    base.positions.push_back(out.positions[i]);
    base.positions.push_back(out.positions[i + 1] + y);
    base.positions.push_back(out.positions[i + 2]);
  }
  for (const double v : out.normals) base.normals.push_back(v);
  for (const double v : out.uvs) base.uvs.push_back(v);
  for (const double v : out.colors) base.colors.push_back(v);
  for (const uint32_t v : out.indices) base.indices.push_back((uint32_t)(b0 + v));
}

}  // namespace observatoire_fountain_ts

// observatoire-fountain.ts:20 observatoireFountain — the garden falls toward the Observatoire: the kerb follows the ground
// under it, the group stands on the ground at the middle, not on the footprint's lowest point
inline void observatoireFountain(MeshBuilder& out, const Fit& fit) {
  // observatoire-fountain.ts:21-24
  const double sx = fit.hx / observatoire_fountain_ts::HX;
  const double sz = fit.hz / observatoire_fountain_ts::HZ;
  const std::function<double(double, double)> g = [&fit, sx, sz](double x, double z) -> double {
    return fit.groundAt ? fit.groundAt(x * sx, z * sz) : 0.0;
  };
  // observatoire-fountain.ts:25
  palaces::fitted(out, fit, observatoire_fountain_ts::HX, observatoire_fountain_ts::HZ,
                  [&g](MeshBuilder& q) { observatoire_fountain_ts::draw(q, g); });
}

}  // namespace geo
