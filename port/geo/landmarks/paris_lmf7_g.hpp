// lmF7 (g): paris/monuments/mosquee.ts (grandeMosquee). Line-by-line; `// mosquee.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "gothic.hpp"
#include "paris_palaces_common.hpp"
#include "paris_monuments_common.hpp"

namespace geo {
namespace lmf4 {
namespace mosquee_ts {
using gothic::Frame;
using gothic::faceFrame;
using gothic::bar;
using gothic::boxOn;
using monuments::archesOn;
using monuments::band;
using monuments::ccw;
using monuments::domeOf;
using monuments::graded;
using monuments::quarter;
using monuments::ring;
constexpr double FIXED_ = 0;
constexpr double HX = 63.95;  // :19
constexpr double HZ = 52.25;
inline const Rgb WHITE = hex("#bdb9ad");  // :22
inline const Rgb TILE = hex("#1b5a43");
inline const Rgb GOLD = {0.7, 0.52, 0.18};
inline const Rgb DARK = {0.05, 0.05, 0.055};
inline const Rgb CARVED = hex("#8f8a7b");

// :34
inline void horseshoe(const Frame& fr, double u, double y0, double w, double h, bool alfiz = true) {
  const Rgb dark = DARK;
  const double r = (w / 2) * 1.12;
  const double cy = y0 + h - r;
  const int k = 10;
  const double a0 = -0.42;
  const double a1 = M_PI + 0.42;
  std::vector<std::array<double, 2>> pts;
  for (int i = 0; i <= k; i++) {
    const double a = a0 + ((a1 - a0) * i) / k;
    pts.push_back({u + jsCos(a) * r, cy + jsSin(a) * r});
  }
  gothic::rect(fr, u - w / 2, u + w / 2, y0, cy - jsSin(0.42) * r, 0.05, dark);
  for (int i = 0; i < k; i++) fr.out->quad({{fr.P(u, cy, 0.05), fr.P(pts[i][0], pts[i][1], 0.05), fr.P(pts[i + 1][0], pts[i + 1][1], 0.05), fr.P(u, cy, 0.05)}}, fr.n, UVQ, dark, FIXED_);
  for (int i = 0; i < k; i++) bar(fr, {u + (pts[i][0] - u) * 1.13, cy + (pts[i][1] - cy) * 1.13}, {u + (pts[i + 1][0] - u) * 1.13, cy + (pts[i + 1][1] - cy) * 1.13}, r * 0.2, 0.12, CARVED);
  for (const double s : {-1.0, 1.0}) bar(fr, {u + s * (w / 2 + r * 0.1), y0}, {u + s * (w / 2 + r * 0.1), cy - jsSin(0.42) * r}, r * 0.2, 0.12, CARVED);
  if (alfiz) {
    const double top = y0 + h + r * 0.3;
    const double hw = r * 1.32;
    bar(fr, {u - hw, top}, {u + hw, top}, 0.14, 0.14, CARVED);
    for (const double s : {-1.0, 1.0}) bar(fr, {u + s * hw, cy - r * 0.2}, {u + s * hw, top}, 0.14, 0.14, CARVED);
    boxOn(fr, u - hw - 0.2, u + hw + 0.2, top + 0.1, top + 0.36, 0, 0.2, TILE);
  }
}

inline Ring ENCLOSURE() {  // :61
  return ring({
  -60.0, -2.9, -48.8, -8.8, -48.1, -7.3, -39.6, -10.9, -40.2, -12.4, -37.0, -14.9, -23.3, -21.0, -20.2, -12.4, -16.9, -13.8,
  -14.9, -11.6, -13.5, -5.4, 11.7, -15.9, 13.2, -12.3, 18.1, -16.0, 20.2, -15.2, 25.0, -27.3, 25.3, -44.8, 40.3, -52.2,
  45.1, -50.4, 64.0, -0.1, 56.6, 2.9, 55.2, 6.4, 58.4, 13.6, 48.7, 17.5, 42.3, 7.6, 36.1, 4.5, 21.6, 7.1, -3.7, 17.7,
  -0.3, 22.9, -0.1, 26.2, -3.3, 27.6, 0.4, 35.9, -14.3, 41.6, -16.8, 34.8, -31.1, 40.7, -28.6, 47.1, -39.9, 52.2, -64.0, -1.2});
}
inline Ring INSTITUTE() {  // :68
  return ring({-63.8, -1.1, -48.9, -8.6, -48.2, -7.2, -39.5, -10.9, -36.7, -13.8, -34.9, -9.7, -50.6, -3.1,
  -50.0, 2.8, -56.7, 5.6, -42.7, 40.9, -35.7, 38.0, -31.9, 39.0, -28.8, 47.1, -39.8, 52.1});
}
inline Ring HALL2() { return ring({-53.4, 13.4, -47.5, 11.0, -39.9, 30.6, -45.7, 32.9}); }  // :70
inline Ring PRAYER() { return ring({18.6, -11.8, 24.0, -24.3, 44.1, -15.7, 36.0, 4.3, 23.9, -0.4, 18.3, 1.7, 13.6, -9.8}); }  // :72
inline Ring ENTRANCE() {  // :73
  return ring({37.1, -33.5, 29.6, -34.6, 25.4, -44.8, 32.7, -48.4, 36.9, -39.4, 47.5, -43.6, 54.4, -25.2,
  52.3, -24.5, 54.6, -18.2, 52.3, -17.3, 51.1, -20.2, 47.6, -18.9, 44.4, -20.1, 38.6, -34.1});
}
inline Ring GATE() { return ring({32.95, -52.15, 47.45, -52.15, 47.45, -42.45, 32.95, -42.45}); }  // :75

// :84
inline void range(MeshBuilder& out, const Ring& plan, double h, double skirt = 1.6) {
  const Rgb w66 = shade(WHITE, 0.66);
  monuments::walls(out, plan, 0, h, WHITE, &w66);
  band(out, plan, h - 0.5, 0.5, 0.25, shade(TILE, 0.9));
  const Ring r = ccw(plan);
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    if (e.L < 0.5) continue;
    const double o = 0.5;
    const V3 a = {e.a.x + e.nx * o - e.tx * o, h, e.a.z + e.nz * o - e.tz * o};
    const V3 b = {e.b.x + e.nx * o + e.tx * o, h, e.b.z + e.nz * o + e.tz * o};
    const V3 c = {e.b.x - e.nx * skirt + e.tx * 0.2, h + skirt * 0.7, e.b.z - e.nz * skirt + e.tz * 0.2};
    const V3 d = {e.a.x - e.nx * skirt - e.tx * 0.2, h + skirt * 0.7, e.a.z - e.nz * skirt - e.tz * 0.2};
    out.quad({{a, b, c, d}}, {e.nx, 0.8, e.nz}, UVQ, TILE, FIXED_);
  }
}

// :101
inline void mosquee(MeshBuilder& out) {
  const Ring er = ccw(ENCLOSURE());
  for (size_t i = 0; i < er.size(); i++) {
    const EdgeAt e = edgeAt(er, (int)i);
    if (e.L < 0.3) continue;
    boxAlong(out, e.mid.x - e.nx * 0.3, 2.75, e.mid.z - e.nz * 0.3, e.L / 2 + 0.3, 2.75, 0.3, e.heading, WHITE);
    boxAlong(out, e.mid.x - e.nx * 0.3, 5.65, e.mid.z - e.nz * 0.3, e.L / 2 + 0.45, 0.15, 0.55, e.heading, TILE);
  }
  range(out, INSTITUTE(), 9.5);
  archesOn(out, INSTITUTE(), 3.5, 1.3, 2.6, 4.0, DARK, 6);
  range(out, HALL2(), 8.0, 2.2);
  range(out, ENTRANCE(), 8.0);
  archesOn(out, ENTRANCE(), 4.0, 1.0, 2.0, 4.5, DARK, 5);
  range(out, GATE(), 9.0, 2.6);
  roof(out, 33.4, 47.0, -51.7, -42.9, 9.0, 3.0, 4.0, 4.0, TILE);
  horseshoe(faceFrame(out, Face::mz, -52.15), 40.2, 0.2, 3.4, 6);

  range(out, PRAYER(), 10.0);
  archesOn(out, PRAYER(), 5.0, 0.9, 2.0, 3.2, DARK, 4);
  const double px = 30.55;
  const double pz = -8.65;
  block(out, px - 4.65, px + 4.65, pz - 4.65, pz + 4.65, 10, 15.2, WHITE);
  for (const Face f : {Face::mz, Face::pz, Face::mx, Face::px}) {
    const double plane = f == Face::mz ? pz - 4.65 : f == Face::pz ? pz + 4.65 : f == Face::mx ? px - 4.65 : px + 4.65;
    const double t = (f == Face::mz || f == Face::pz) ? px : pz;
    for (const double d : {-2.4, -0.8, 0.8, 2.4}) horseshoe(faceFrame(out, f, plane), t + d, 12, 0.72, 2, false);
  }
  block(out, px - 5.1, px + 5.1, pz - 5.1, pz + 5.1, 15.2, 15.7, shade(TILE, 0.85));
  roof(out, px - 5.2, px + 5.2, pz - 5.2, pz + 5.2, 15.7, 5.6, 5.2, 5.2, TILE);
  for (const std::array<double, 2>& yr : {std::array<double, 2>{21.6, 0.32}, std::array<double, 2>{22.3, 0.26}, std::array<double, 2>{22.9, 0.2}}) prism(out, px, pz, yr[0] - 0.25, yr[0] + 0.25, yr[1], 8, GOLD, FIXED_);
  box(out, px, 21.4, pz, 0.05, 0.6, 0.05, GOLD, FIXED_);

  const double c0x = 48.1;
  const double c1x = 62.4;
  const double c0z = -18.7;
  const double c1z = -0.1;
  for (const std::array<double, 4>& s4 : {std::array<double, 4>{c0x, c0z, c1x, c0z}, std::array<double, 4>{c1x, c0z, c1x, c1z}, std::array<double, 4>{c1x, c1z, c0x, c1z}, std::array<double, 4>{c0x, c1z, c0x, c0z}}) {
    const double ax = s4[0], az = s4[1], bx = s4[2], bz = s4[3];
    const double L = jsHypot({bx - ax, bz - az});
    const double hd = jsAtan2(bx - ax, bz - az) + M_PI / 2;
    boxAlong(out, (ax + bx) / 2, 3.5, (az + bz) / 2, L / 2, 3.5, 1.2, hd, WHITE);
    boxAlong(out, (ax + bx) / 2, 7.2, (az + bz) / 2, L / 2 + 0.6, 0.2, 1.9, hd, TILE);
  }
  for (double x = c0x + 2; x < c1x - 1; x += 2.4) {
    horseshoe(faceFrame(out, Face::mz, c0z - 1.2), x, 0, 1.5, 4.5, false);
    horseshoe(faceFrame(out, Face::pz, c1z + 1.2), x, 0, 1.5, 4.5, false);
  }
  for (const std::array<double, 2>& xz : {std::array<double, 2>{c0x + 1.3, c0z + 1.3}, std::array<double, 2>{c1x - 1.3, c0z + 1.3}, std::array<double, 2>{c0x + 1.3, c1z - 1.3}, std::array<double, 2>{c1x - 1.3, c1z - 1.3}}) {
    const double x = xz[0], z = xz[1];
    block(out, x - 1.9, x + 1.9, z - 1.9, z + 1.9, 0, 10.5, WHITE);
    roof(out, x - 2.2, x + 2.2, z - 2.2, z + 2.2, 10.5, 2.6, 2.2, 2.2, TILE);
  }
  prism(out, 54.85, -8.65, 0, 2.8, 3.0, 12, WHITE, FIXED_);
  {
    monuments::DomeOpts o; o.sides = 16; o.steps = 5;
    domeOf(out, 54.85, -8.65, 2.8, 3.0, 2.6, WHITE, quarter, o);
  }
  prism(out, 46.95, -27.95, 8, 14.5, 2.5, 12, WHITE, FIXED_);
  {
    monuments::DomeOpts o; o.sides = 14; o.steps = 5;
    domeOf(out, 46.95, -27.95, 14.5, 2.5, 2.4, WHITE, quarter, o);
  }

  const double mx = -33.2;
  const double mz = -13.45;
  const double w = 3.35;
  block(out, mx - w, mx + w, mz - w, mz + w, 0, 25.6, WHITE);
  for (const Face f : {Face::mz, Face::pz, Face::mx, Face::px}) {
    const double plane = f == Face::mz ? mz - w : f == Face::pz ? mz + w : f == Face::mx ? mx - w : mx + w;
    const double t = (f == Face::mz || f == Face::pz) ? mx : mz;
    auto P = [&](double u, double y, double d) -> V3 {
      return f == Face::mz ? V3{t + u, y, plane - d} : f == Face::pz ? V3{t - u, y, plane + d} : f == Face::mx ? V3{plane - d, y, t - u} : V3{plane + d, y, t + u};
    };
    const V3 n = f == Face::mz ? V3{0, 0, -1} : f == Face::pz ? V3{0, 0, 1} : f == Face::mx ? V3{-1, 0, 0} : V3{1, 0, 0};
    out.quad({{P(-2.5, 15.0, 0.06), P(2.5, 15.0, 0.06), P(2.5, 23.5, 0.06), P(-2.5, 23.5, 0.06)}}, n, UVQ, hex("#a29d8e"), FIXED_);
    for (int k = -2; k <= 2; k++) out.quad({{P(k - 0.06, 15.0, 0.09), P(k + 0.06, 15.0, 0.09), P(k + 0.06, 23.5, 0.09), P(k - 0.06, 23.5, 0.09)}}, n, UVQ, WHITE, FIXED_);
    for (const double y : {14.4, 24.0}) out.quad({{P(-3.0, y, 0.07), P(3.0, y, 0.07), P(3.0, y + 0.45, 0.07), P(-3.0, y + 0.45, 0.07)}}, n, UVQ, TILE, FIXED_);
    horseshoe(faceFrame(out, f, plane), t, 9, 1.1, 2.6, false);
    if (f == Face::mz || f == Face::mx) horseshoe(faceFrame(out, f, plane), t, 0.2, 1.7, 3.6);
  }
  block(out, mx - w - 0.35, mx + w + 0.35, mz - w - 0.35, mz + w + 0.35, 25.6, 26.4, WHITE);
  for (int i = 0; i < 6; i++) {
    const double u = -w + (i + 0.5) * (2 * w) / 6;
    for (const std::array<double, 2>& xz : {std::array<double, 2>{mx + u, mz - w - 0.2}, std::array<double, 2>{mx + u, mz + w + 0.2}, std::array<double, 2>{mx - w - 0.2, mz + u}, std::array<double, 2>{mx + w + 0.2, mz + u}}) {
      const double x = xz[0], z = xz[1];
      box(out, x, 27.0, z, 0.32, 0.6, 0.32, WHITE, FIXED_);
      box(out, x, 27.8, z, 0.22, 0.22, 0.22, TILE, FIXED_);
    }
  }
  block(out, mx - 1.9, mx + 1.9, mz - 1.9, mz + 1.9, 26.4, 31.0, WHITE);
  for (const Face f : {Face::mz, Face::pz, Face::mx, Face::px}) {
    const double plane = f == Face::mz ? mz - 1.9 : f == Face::pz ? mz + 1.9 : f == Face::mx ? mx - 1.9 : mx + 1.9;
    horseshoe(faceFrame(out, f, plane), (f == Face::mz || f == Face::pz) ? mx : mz, 27.4, 1.2, 2.8, false);
  }
  block(out, mx - 2.2, mx + 2.2, mz - 2.2, mz + 2.2, 31.0, 31.4, TILE);
  roof(out, mx - 2.2, mx + 2.2, mz - 2.2, mz + 2.2, 31.4, 2.2, 2.2, 2.2, TILE);
  box(out, mx, 34.0, mz, 0.05, 0.6, 0.05, GOLD, FIXED_);
  for (const std::array<double, 2>& yr : {std::array<double, 2>{33.9, 0.26}, std::array<double, 2>{34.5, 0.21}, std::array<double, 2>{35.0, 0.16}}) prism(out, mx, mz, yr[0] - 0.2, yr[0] + 0.2, yr[1], 8, GOLD, FIXED_);
}

// :78
inline void grandeMosquee(MeshBuilder& out, const Fit& fit) {
  graded(out, fit, HX, HZ, [](MeshBuilder& q) { mosquee(q); });
}
}  // namespace mosquee_ts
}  // namespace lmf4
}  // namespace geo
