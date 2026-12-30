// landmarks/paris/palaces/hotel-toulouse.ts — hotelToulouse (la Banque de France round the Hotel de Toulouse: the long street front, the door, the frontispiece).
// Line-by-line; `// hotel-toulouse.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace hotel_toulouse_ts {

// hotel-toulouse.ts:9-20
constexpr double HX = 125.25;
constexpr double HZ = 56.15;
constexpr double EAVES = 19.4;
constexpr double RISE = 3.8;
constexpr double WING_H = 3.6;
inline const std::array<std::array<double, 4>, 8> WINGS = {{
  {-100, -42, -42, -28}, {-100, -42, -8, 6}, {-100, -42, 14, 28},
  {-20, 36, -42, -29}, {-20, 10, -8, 6}, {-20, 10, 14, 28},
  {86, 106, 2, 14}, {72, 100, -22, -10},
}};

// hotel-toulouse.ts:23-35 The relation's outer ring (way 54046037) and its nine courts, in the model's frame.
inline Ring OUTER() {
  return palaces::pts({-121.8, 54.9, -125.3, 51.3, -124.6, -47.7, -118.9, -53.4, -20.4, -52.4, 49.8, -56.1, 125.3, 34.5, 121.7, 38, 110.6, 37.9, 102.6, 28, 91.2, 37.7, 86.3, 37.8, 83.6, 34, 97.5, 22, 81, 2.4, 38.6, 37.2, 32.6, 37.2, 32.3, 56.1});
}
inline std::vector<Ring> COURTS() {
  using palaces::pts;
  return {
    pts({-110.2, 24.3, -103.4, 24.4, -103.5, 10.5, -107.8, 10.5, -107.9, 12.7, -110.1, 12.7}),
    pts({-38.5, 39.5, -24, 39.6, -23.5, -17.6, -37.9, -17.6}),
    pts({-108.3, -11.5, -103, -13.8, -102.9, -25.5, -109.7, -25.4}),
    pts({13.7, 27.5, 25.9, 27.5, 44.8, 11.3, 39.6, 2.8, 40.7, 1.7, 28.9, -10.4, 14, -10.4}),
    pts({-37.8, -25.3, -23.4, -25.2, -23.4, -31.8, -37.8, -31.9}),
    pts({58.1, 1.7, 79.8, -16.3, 74.2, -20.2, 64.9, -33.5, 43.8, -15}),
    pts({44.3, -28, 55.9, -37.9, 49.4, -45.6, 41.1, -38.8, 41, -31.7}),
    pts({65.8, 35.9, 58.3, 26.3, 72.4, 15.2, 74, 17.3, 79.5, 13, 87.6, 23.4, 73.3, 34.6, 71, 31.8}),
  };
}

// hotel-toulouse.ts:93 A stretch of the long elevation. `gap`: the u of the door, whose bays are left clear on the ground floor.
// (the TS function is `long`, a C++ keyword)
inline void long_(const palaces::Wall& w, const palaces::Pal& p, const Rgb& iron, std::optional<double> gap) {
  const double d = 0.25;
  w.slab(0, w.L, 0, EAVES, d, p.stone, 0.05);
  for (double y = 0.7; y < 7; y += 0.7) w.rect(0, w.L, y - 0.05, y + 0.05, p.deep, d + 0.03);
  w.slab(-0.05, w.L + 0.05, 7, 7.5, 0.3 + d, p.trim, 0);
  const palaces::Bays bb = palaces::baysOf(w.L, 4.6, 0.8);
  // hotel-toulouse.ts:98-122
  for (size_t i = 0; i < bb.mids.size(); i++) {
    const double m = bb.mids[i];
    if (!gap || std::fabs(m - *gap) > 8) {
      w.rect(m - 1.1, m + 1.1, 0.9, 5.4, shade(p.stone, 1.05), d + 0.04);
      w.rect(m - 0.86, m + 0.86, 1, 5.2, p.glass, d + 0.06);
      w.rect(m - 0.86, m + 0.86, 1, 2, iron, d + 0.08);
      w.slab(m - 1.2, m + 1.2, 5.4, 5.8, d + 0.2, p.trim, 0);
    }
    w.rect(m - 1.05, m + 1.05, 8.1, 11.6, p.trim, d + 0.03);
    w.rect(m - 0.82, m + 0.82, 8.2, 11.4, p.glass, d + 0.06);
    w.rect(m - 0.04, m + 0.04, 8.2, 11.4, shade(p.stone, 0.85), d + 0.08);
    w.slab(m - 1.2, m + 1.2, 7.9, 8.12, d + 0.5, p.trim, 0);
    w.rect(m - 1.15, m + 1.15, 8.12, 8.95, iron, d + 0.48);
    w.slab(m - 1.3, m + 1.3, 11.6, 11.85, d + 0.25, p.trim, 0);
    if (i % 2 == 0) w.ped(m - 1.3, m + 1.3, 11.85, 0.62, d + 0.22, p.trim);
    w.rect(m - 0.98, m + 0.98, 12.8, 15.4, p.trim, d + 0.03);
    w.rect(m - 0.76, m + 0.76, 12.9, 15.3, p.glass, d + 0.06);
    w.slab(m - 1.1, m + 1.1, 15.4, 15.56, d + 0.14, p.trim, 0);
    w.rect(m - 0.9, m + 0.9, 16.3, 18, p.trim, d + 0.03);
    w.rect(m - 0.7, m + 0.7, 16.4, 17.9, p.glass, d + 0.06);
  }
  // hotel-toulouse.ts:123-126
  w.slab(0, w.L, 12.42, 12.6, d + 0.12, p.trim, 0);
  w.slab(-0.1, w.L + 0.1, EAVES - 1.2, EAVES - 0.75, d + 0.36, shade(p.trim, 0.96), 0);
  w.slab(-0.2, w.L + 0.2, EAVES - 0.75, EAVES, d + 0.82, p.trim, 0);
}

// hotel-toulouse.ts:129 The shallow frontispiece and the pediment on the long front.
inline void pediment(const palaces::Wall& w, double c, const palaces::Pal& p) {
  const double hw = 8.4;
  w.slab(c - hw, c + hw, 7.5, EAVES + 0.1, 0.75, shade(p.stone, 1.02), 0);
  for (const double s : {-1.0, 1.0}) for (const double u : {hw - 0.8, hw - 3}) w.slab(c + s * u - 0.42, c + s * u + 0.42, 7.5, EAVES - 1.2, 1.05, p.trim, 0);
  for (const double u : {-3.1, 0.0, 3.1}) {
    w.rect(c + u - 1, c + u + 1, 8.2, 12, p.trim, 0.8);
    w.rect(c + u - 0.8, c + u + 0.8, 8.3, 11.8, p.glass, 0.84);
    w.rect(c + u - 0.9, c + u + 0.9, 13, 16, p.trim, 0.8);
    w.rect(c + u - 0.7, c + u + 0.7, 13.1, 15.9, p.glass, 0.84);
  }
  w.slab(c - hw - 0.3, c + hw + 0.3, EAVES - 0.1, EAVES + 0.5, 1.2, p.trim, 0);
  w.ped(c - hw - 0.3, c + hw + 0.3, EAVES + 0.5, 3.6, 1.2, p.trim);
  w.ped(c - hw + 1.2, c + hw - 1.2, EAVES + 0.75, 2.7, 1.24, shade(p.stone, 0.92));
}

// hotel-toulouse.ts:144 door
inline void door(MeshBuilder& out, const palaces::Wall& w, double c, const palaces::Pal& p) {
  const double d = 0.3;
  const Rgb green = hex("#26423a");
  w.slab(c - 8.4, c + 8.4, 0, 7.6, d + 0.3, shade(p.stone, 1.02), 0);
  for (double y = 0.7; y < 7; y += 0.7) w.rect(c - 8.4, c + 8.4, y - 0.05, y + 0.05, p.deep, d + 0.33);
  // hotel-toulouse.ts:148-152 the great arched door and its surround, the two lesser doors
  w.arch(c, 0, 5.2, 6.6, p.trim, d + 0.34);
  w.arch(c, 0, 4.4, 6.2, green, d + 0.36);
  w.rect(c - 0.05, c + 0.05, 0, 4, shade(green, 1.7), d + 0.38);
  w.rect(c - 2.2, c + 2.2, 3.9, 4.04, shade(green, 1.7), d + 0.38);
  for (const double s : {-1.0, 1.0}) {
    w.rect(c + s * 5.2 - 1.15, c + s * 5.2 + 1.15, 0, 4.5, p.trim, d + 0.34);
    w.rect(c + s * 5.2 - 0.9, c + s * 5.2 + 0.9, 0, 4.3, green, d + 0.36);
    w.rect(c + s * 5 - 1.1, c + s * 5 + 1.1, 4.9, 6.9, shade(p.stone, 0.88), d + 0.35);
  }
  // hotel-toulouse.ts:160-164 the balcony and the tablet with the name
  w.slab(c - 6.2, c + 6.2, 7.6, 7.9, d + 1.05, p.trim, 0);
  w.rect(c - 6.1, c + 6.1, 7.9, 8.9, shade(p.stone, 0.95), d + 1);
  w.rect(c - 3.6, c + 3.6, 7.98, 8.82, hex("#3c3a33"), d + 1.03);
  palaces::lettersAlong(out, w.at(0, d + 1.05), w.at(w.L, d + 1.05), c, 8.15, "BANQUE DE FRANCE", palaces::LetterOpts{0.48, hex("#d7c384"), 0.62, 0.07, 0.09, std::nullopt, 0.02});
  // hotel-toulouse.ts:165-167 the flags
  auto flag = [&](double u, const std::array<const char*, 3>& cols) {
    for (int i = 0; i < 3; i++) w.slab(c + u + i * 0.5, c + u + (i + 1) * 0.5, 9, 11, d + 1.05, hex(cols[i]), -(d + 1));
  };
  flag(0.4, {"#23408e", "#f2f2f2", "#d0232b"});
  flag(-2, {"#2a4f9d", "#2a4f9d", "#2a4f9d"});
}

// hotel-toulouse.ts:50 draw
inline void draw(MeshBuilder& out) {
  const palaces::Pal p = palaces::palette("#d6cdb6", "#4d5358");
  // hotel-toulouse.ts:51-53
  std::vector<Ring> rings{OUTER()};
  for (const Ring& c : COURTS()) rings.push_back(c);
  palaces::ExtrudeOpts eo;
  eo.eaves = EAVES;
  eo.bay = 4.6;
  eo.win = 1.6;
  eo.rise = 3.8;
  eo.inset = 2;
  eo.dormers = true;
  eo.storeys = {{0.6, 3.2}, {8, 3}, {12.4, 2.6}, {16, 1.8}};
  palaces::extrude(out, rings, p, eo);
  const Rgb iron{0.12, 0.12, 0.12};
  // hotel-toulouse.ts:55-60 the interior
  for (const auto& wg : WINGS) {
    const double x0 = wg[0], x1 = wg[1], z0 = wg[2], z1 = wg[3];
    palaces::hipRoof(out, x0, x1, z0, z1, EAVES + RISE, WING_H, shade(p.slate, 0.95), 0.3);
    const double mx = (x0 + x1) / 2;
    for (const double dx : {-0.25, 0.25}) block(out, mx + dx * (x1 - x0) - 1.4, mx + dx * (x1 - x0) + 1.4, (z0 + z1) / 2 - 0.6, (z0 + z1) / 2 + 0.6, EAVES + RISE + WING_H - 0.2, EAVES + RISE + WING_H + 0.7, shade(p.stone, 0.85));
  }
  for (const auto& xz : {std::array<double, 2>{-70, -17}, std::array<double, 2>{20, -18}, std::array<double, 2>{60, 20}, std::array<double, 2>{-5, -18}}) {
    const double x = xz[0], z = xz[1];
    block(out, x - 7, x + 7, z - 3, z + 3, EAVES + RISE, EAVES + RISE + 0.9, Rgb{0.3, 0.38, 0.42});
  }
  // hotel-toulouse.ts:62-72 the long street front
  const palaces::Wall a = palaces::wallOn(out, P2{-118.9, -53.4}, P2{-20.4, -52.4});
  const palaces::Wall b = palaces::wallOn(out, P2{-20.4, -52.4}, P2{49.8, -56.1});
  long_(a, p, iron, std::nullopt);
  long_(b, p, iron, 13.0);
  const palaces::Wall c = palaces::wallOn(out, P2{49.8, -56.1}, P2{125.3, 34.5});
  long_(c, p, iron, std::nullopt);
  pediment(a, a.L * 0.42, p);
  door(out, b, 13, p);
  // hotel-toulouse.ts:73-82 the tall stacks along the mansard
  const Rgb stack = shade(p.stone, 0.85);
  struct WN { const palaces::Wall* w; int n; };
  for (const WN& wn : {WN{&a, 5}, WN{&b, 4}}) {
    const palaces::Wall& w = *wn.w;
    for (int i = 0; i < wn.n; i++) {
      const P2 q = w.at(((i + 0.5) * w.L) / wn.n, -3.4);
      block(out, q.x - 2.2, q.x + 2.2, q.z - 0.5, q.z + 0.5, EAVES + 2, EAVES + 6, stack);
      block(out, q.x - 2.35, q.x + 2.35, q.z - 0.62, q.z + 0.62, EAVES + 5.8, EAVES + 6.1, p.trim);
    }
  }
}

}  // namespace hotel_toulouse_ts

// hotel-toulouse.ts:48 hotelToulouse
inline void hotelToulouse(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, hotel_toulouse_ts::HX, hotel_toulouse_ts::HZ, [](MeshBuilder& q) { hotel_toulouse_ts::draw(q); });
}

}  // namespace geo
