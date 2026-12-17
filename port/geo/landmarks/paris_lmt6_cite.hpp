// lmT6: paris/batch2/cite.ts (fondationSuisse, maisonBresil) and paris/batch4/saint-martin.ts (saintMartinChevet). `// file.ts:N` tags. Names in geo::lmt6.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_lmt3_common.hpp"
#include "paris_palaces_common.hpp"

namespace geo {
namespace lmt6 {

// cite.ts:9
inline void fondationSuisse(MeshBuilder& out, const Fit& fit) {
  using lmt3::tblock;
  const Rgb CONC = hex("#b5b1a4"), CONC_DK = hex("#85827a"), RUBBLE = hex("#8b806c"), GLASS = hex("#8fa9b3"), DARK = hex("#2d3236");  // cite.ts:7
  const double conc = surfaceTag("concrete");
  const double y = fit.grade ? *fit.grade : 0, HX = 21, HZ = 5.2, Y0 = y + 4, Y1 = Y0 + 12.6, Y2 = Y1 + 3.6;  // cite.ts:11
  for (double v : {-14.0, -7.0, 0.0, 7.0, 14.0, 20.0}) {  // cite.ts:13
    const double x = v - 3;
    for (double z : {-2.2, 2.2}) {
      prism(out, x, z, y, Y0 - 0.35, 0.9, 10, CONC_DK, conc, 0.6);
      tblock(out, x - 0.9, x + 0.9, z - 0.65, z + 0.65, Y0 - 0.4, Y0, CONC_DK, conc);
    }
  }
  tblock(out, -HX, HX, -HZ, HZ, Y0, Y2, CONC, conc);  // cite.ts:20
  const double rooms = 15, BAY = (2 * HX) / rooms, FL = 3.15;  // cite.ts:22
  for (int f = 0; f < 4; f++) {
    const double ya = Y0 + f * FL;
    palaces::rectOn(out, Face::mz, -HZ, -HX, HX, ya, ya + FL, shade(GLASS, 1.05), 0.03);
    for (int i = 0; i <= (int)rooms; i++) tblock(out, -HX + i * BAY - 0.05, -HX + i * BAY + 0.05, -HZ - 0.15, -HZ, ya, ya + FL, hex("#eaeae4"));
    tblock(out, -HX, HX, -HZ - 0.18, -HZ, ya + 2.05, ya + 2.14, hex("#eaeae4"));
    tblock(out, -HX, HX, -HZ - 0.2, -HZ, ya - 0.1, ya + 0.12, CONC, conc);
  }
  for (int i = 0; i < 12; i++) {  // cite.ts:30
    const double x = -HX + 2 + i * 3.5;
    palaces::rectOn(out, Face::mz, -HZ, x, x + 1.8, Y1 + 1.2, Y1 + 2.6, DARK, 0.04);
  }
  for (int f = 0; f < 5; f++) {  // cite.ts:35
    const double ya = Y0 + f * FL;
    for (int i = 0; i < (int)rooms; i++) palaces::rectOn(out, Face::pz, HZ, -HX + i * BAY + 0.9, -HX + i * BAY + BAY - 0.9, ya + 1.2, ya + 2.3, DARK, 0.04);
    palaces::rectOn(out, Face::pz, HZ, -HX, HX, ya, ya + 0.08, shade(CONC, 0.86), 0.03);
  }
  prism(out, 2, HZ + 3.4, y, Y2 + 0.2, 3.4, 12, CONC, conc);  // cite.ts:41
  tblock(out, -0.4, 4.4, HZ - 0.4, HZ + 1.2, y, Y2, CONC, conc);
  const int n = 12; const double R = 11;  // cite.ts:44
  for (int k = 0; k < n; k++) {
    const double a0 = M_PI * (0.05 + (double(k) / n) * 0.72), a1 = M_PI * (0.05 + (double(k + 1) / n) * 0.72);
    auto P = [&](double a) -> std::array<double, 2> { return {-8 + jsCos(a) * R, HZ + 0.5 + jsSin(a) * R * 0.75}; };
    const auto A = P(a0), B = P(a1);
    strut(out, {A[0], y, A[1]}, {B[0], y, B[1]}, 0.5, 3.8, RUBBLE, surfaceTag("rock"));
    strut(out, {A[0], y + 3.85, A[1]}, {B[0], y + 3.85, B[1]}, 0.65, 0.2, CONC, conc);
  }
  tblock(out, -17, 2.5, HZ, HZ + 7, y, y + 3.6, shade(CONC, 0.84), conc);  // cite.ts:52
  tblock(out, -18, 3, HZ - 0.2, HZ + 7.8, y + 3.6, y + 3.9, CONC, conc);
}

// cite.ts:56
inline void maisonBresil(MeshBuilder& out, const Fit& fit) {
  using lmt3::tblock;
  const Rgb CONC = hex("#b5b1a4"), CONC_DK = hex("#85827a"), RUBBLE = hex("#8b806c"), GLASS = hex("#8fa9b3"), DARK = hex("#2d3236");
  const double conc = surfaceTag("concrete");
  const double y = fit.grade ? *fit.grade : 0, HX = jsMin(29, fit.hx), HZ = 7, Y0 = y + 5.6, FL = 3, N = 7;  // cite.ts:57
  const double Y1 = Y0 + N * FL;
  for (double x : {-22.0, -11.0, 0.0, 11.0, 22.0}) {  // cite.ts:60
    for (double s : {-1.0, 1.0}) {
      prism(out, x, s * 3.2, y, Y0, 1.55, 6, CONC_DK, conc, 0.8);
      tblock(out, x - 1.1, x + 1.1, s * 3.2 - 1.4, s * 3.2 + 1.4, Y0 - 0.5, Y0, CONC_DK, conc);
    }
    tblock(out, x - 0.5, x + 0.5, -3.2, 3.2, Y0 - 1, Y0, CONC_DK, conc);
  }
  tblock(out, -HX, HX, -HZ + 1.6, HZ, Y0, Y1, CONC, conc);  // cite.ts:68
  tblock(out, -HX, HX, -HZ, HZ, Y0, Y0 + 0.3, CONC_DK, conc);
  const double BAYS = 30, B = (2 * HX) / BAYS;
  const std::array<Rgb, 6> COL = {hex("#c43a2d"), hex("#e8b93b"), hex("#2f62a6"), hex("#4a8a56"), hex("#e7e2d6"), hex("#e7e2d6")};
  auto pick = [&](double i, double f) -> Rgb { return COL[(size_t)(std::fabs(std::floor(jsSin(i * 12.9898 + f * 78.233) * 43758.5453)) - 6 * std::floor(std::fabs(std::floor(jsSin(i * 12.9898 + f * 78.233) * 43758.5453)) / 6))]; };
  for (int f = 0; f < (int)N; f++) {  // cite.ts:72
    const double ya = Y0 + f * FL;
    palaces::rectOn(out, Face::mz, -HZ + 1.6, -HX, HX, ya + 0.3, ya + FL, shade(GLASS, 0.9), 0.03);
    for (int i = 0; i < (int)BAYS; i++) {
      const double x0 = -HX + i * B;
      tblock(out, x0 - 0.06, x0 + 0.06, -HZ, -HZ + 1.6, ya, ya + FL, pick(i, f), conc);
      if (i % 2 == 0) palaces::rectOn(out, Face::mz, -HZ + 1.6, x0 + 0.2, x0 + B - 0.2, ya + 0.3, ya + FL - 0.2, pick(i + 3, f + 2), 0.05);
      tblock(out, x0, x0 + B, -HZ, -HZ + 0.1, ya, ya + 1.05, CONC, conc);
    }
    tblock(out, -HX, HX, -HZ, -HZ + 1.6, ya + FL - 0.16, ya + FL, CONC, conc);
    palaces::rectOn(out, Face::pz, HZ, -HX + 1, HX - 1, ya + 1.3, ya + 2.3, DARK, 0.04);
  }
  tblock(out, HX - 0.05, HX + 0.05, -HZ, HZ, Y0, Y1, CONC, conc);  // cite.ts:87
  tblock(out, -HX - 0.05, -HX + 0.05, -HZ, HZ, Y0, Y1, CONC, conc);
  tblock(out, -8, 0, -3, 3, Y1 + 0.5, Y1 + 3, CONC_DK, conc);
  auto seg = [&](double ax, double az, double bx, double bz) {  // cite.ts:91
    strut(out, {ax, y, az}, {bx, y, bz}, 0.5, 3.2, RUBBLE, surfaceTag("rock"));
    strut(out, {ax, y + 3.25, az}, {bx, y + 3.25, bz}, 0.65, 0.22, CONC, conc);
  };
  const double line[8][2] = {{-24, 2}, {-20, 8}, {-12, 12}, {-3, 11}, {4, 7}, {9, 8}, {16, 13}, {24, 11}};
  for (int k = 0; k + 1 < 8; k++) seg(line[k][0], line[k][1], line[k + 1][0], line[k + 1][1]);
  tblock(out, -24, 24, 1.5, 7, y, y + 3.2, shade(CONC, 0.8), conc);
  tblock(out, -25, 25, 1, 8.5, y + 3.2, y + 3.5, CONC, conc);
  tblock(out, -24.5, -14, 2, 2.1, y, y + 3.1, RUBBLE, surfaceTag("rock"));
}

namespace smartin_ts {
// saint-martin.ts:12
inline void around(MeshBuilder& out, double cx, double cz, double r, double a0, double a1, int n, const std::function<void(MeshBuilder&, double)>& draw) {
  for (int i = 0; i < n; i++) {
    const double a = a0 + ((a1 - a0) * (i + 0.5)) / n;
    MeshBuilder q;
    const double w = 2 * r * jsSin(std::fabs(a1 - a0) / n / 2);
    draw(q, w);
    placed(out, q, a + M_PI, cx + jsSin(a) * r, cz + jsCos(a) * r);
  }
}
}  // namespace smartin_ts

// saint-martin.ts:23
inline void saintMartinChevet(MeshBuilder& out, const Fit& fit) {
  using namespace palaces;
  using lmt3::tblock;
  const Rgb S = hex("#a89e88"), T = hex("#b9b09c"), BAND = hex("#8a8373"), SLATE = hex("#454c52"), GLASS = {0.13, 0.15, 0.18}, DOOR = hex("#2a2520"), TILE = hex("#57431f");  // saint-martin.ts:9
  const double tag = surfaceTag("ashlar"), metal = surfaceTag("metal");
  const double y = fit.grade ? *fit.grade : 0;
  const double NX = 7.4, Z0 = -22.7, Z1 = 21.5, E = y + 15.5, R = 8.4, RA = 14.2, CZ = 33.6;  // saint-martin.ts:25
  tblock(out, -NX, NX, Z0, Z1, y, E, S, tag);  // saint-martin.ts:27
  roof(out, -NX - 0.3, NX + 0.3, Z0 - 0.1, Z1 + 0.4, E, 9, NX + 0.3, 0, SLATE);
  for (double s : {-1.0, 1.0}) {
    const Face f = s < 0 ? Face::mx : Face::px;
    const double X = s * NX;
    for (double z = Z0 + 3.2; z < Z1 - 1; z += 6.2) {
      slabOn(out, f, X, z + 3.1 - 0.55, z + 3.1 + 0.55, y, E - 2.4, 1.1, T);
      slabOn(out, f, X, z + 3.1 - 0.55, z + 3.1 + 0.55, y, y + 5, 1.7, S);
      for (double d : {-1.2, 1.2}) rectOn(out, f, X, z + d - 0.55, z + d + 0.55, y + 7, y + 13.4, GLASS, 0.06);
      archOn(out, f, X, z, y + 1.4, 1.9, 3.6, GLASS, 0.06);
    }
    slabOn(out, f, X, Z0, Z1, E - 0.5, E, 0.3, T);
    slabOn(out, f, X, Z0, Z1, y + 6.1, y + 6.3, 0.12, T);
  }
  const double wz = Z0;  // saint-martin.ts:42
  rectOn(out, Face::mz, wz, -NX, NX, y, E, shade(S, 0.98), 0.02);
  pedimentOn(out, Face::mz, wz, -NX, NX, E, 9, 0.1, S);
  MeshBuilder bf;
  pointedPane(bf, wz - 0.08, 0, y, 3.4, 6, DOOR);
  for (double t : {-2.6, 0.0, 2.6}) pointedPane(bf, wz - 0.08, t, y + 9, 1.3, 7, GLASS);
  for (int k : {0, 1, 2}) rectOn(bf, Face::mz, wz, -2.5 - k * 0.3, 2.5 + k * 0.3, y, y + 0.3, T, 0.05);
  {  // saint-martin.ts:49 the part merged in without a transform
    const uint32_t base = (uint32_t)(out.positions.size() / 3);
    out.positions.insert(out.positions.end(), bf.positions.begin(), bf.positions.end());
    out.normals.insert(out.normals.end(), bf.normals.begin(), bf.normals.end());
    out.uvs.insert(out.uvs.end(), bf.uvs.begin(), bf.uvs.end());
    out.colors.insert(out.colors.end(), bf.colors.begin(), bf.colors.end());
    for (uint32_t i : bf.indices) out.indices.push_back(base + i);
  }
  for (double s : {-1.0, 1.0}) {  // saint-martin.ts:51
    prism(out, s * (NX + 0.4), wz + 0.4, y, y + 21, 1.5, 10, S, tag);
    prism(out, s * (NX + 0.4), wz + 0.4, y + 21, y + 21.4, 1.7, 10, T, tag);
    prism(out, s * (NX + 0.4), wz + 0.4, y + 21.4, y + 25, 1.6, 10, SLATE, metal, 0.08);
  }
  const double CY = E + 1.2;  // saint-martin.ts:57
  tblock(out, -NX, NX, Z1, CZ, y, CY, S, tag);
  roof(out, -NX - 0.2, NX + 0.2, Z1 - 0.2, CZ, CY, 7.8, NX + 0.2, 0, SLATE);
  prism(out, 0, CZ, y, CY, R, 16, S, tag);
  prism(out, 0, CZ, CY - 0.4, CY, R + 0.3, 16, T, tag);
  prism(out, 0, CZ, CY, CY + 7.8, R + 0.3, 16, SLATE, metal, 0.2);
  smartin_ts::around(out, 0, CZ, R, -M_PI * 0.72, M_PI * 0.72, 9, [&](MeshBuilder& q, double w) {
    archOn(q, Face::mz, -0.02, 0, y + 10.5, jsMin(1.9, w * 0.5), 4, GLASS, 0.08);
    tblock(q, -w / 2 - 0.1, -w / 2 + 0.25, -0.5, 0, y + 8.2, CY - 0.6, T, tag);
  });
  prism(out, 0, CZ, y, y + 8, RA, 18, S, tag);  // saint-martin.ts:70
  prism(out, 0, CZ, y + 7.7, y + 8, RA + 0.3, 18, T, tag);
  prism(out, 0, CZ, y + 8, y + 10.8, RA + 0.3, 18, SLATE, metal, R + 0.1);
  smartin_ts::around(out, 0, CZ, RA, -M_PI * 0.62, M_PI * 0.62, 10, [&](MeshBuilder& q, double w) {
    archOn(q, Face::mz, -0.02, 0, y + 2.6, 1.4, 3.2, GLASS, 0.08);
    rectOn(q, Face::mz, -0.02, -w / 2, w / 2, y + 2, y + 2.2, BAND, 0.05);
  });
  const int CH = 5;  // saint-martin.ts:78
  for (int k = 0; k < CH; k++) {
    const double a = -M_PI * 0.52 + (double(k) / (CH - 1)) * M_PI * 1.04, cx = jsSin(a) * (RA + 1.3), cz = CZ + jsCos(a) * (RA + 1.3), r = 3.7;
    prism(out, cx, cz, y, y + 6.6, r, 12, S, tag);
    prism(out, cx, cz, y + 6.4, y + 6.7, r + 0.2, 12, T, tag);
    prism(out, cx, cz, y + 6.7, y + 9.6, r + 0.25, 12, SLATE, metal, 0.5);
    smartin_ts::around(out, cx, cz, r, a - 1.25, a + 1.25, 4, [&](MeshBuilder& q, double w) {
      archOn(q, Face::mz, -0.02, 0, y + 1.9, jsMin(1.1, w * 0.46), 2.9, GLASS, 0.08);
      tblock(q, -w / 2 - 0.1, -w / 2 + 0.12, -0.24, 0, y, y + 6.4, T, tag);
    });
  }
  const double TX = 14.2, TZ = 21.9, HW = 4.3, TOP = y + 31;  // saint-martin.ts:91
  tblock(out, TX - HW, TX + HW, TZ - HW, TZ + HW, y, TOP, S, tag);
  tblock(out, TX - HW - 0.2, TX + HW + 0.2, TZ - HW - 0.2, TZ + HW + 0.2, TOP - 0.4, TOP + 0.1, T, tag);
  for (double a : {0.0, M_PI / 2, M_PI, -M_PI / 2}) {
    MeshBuilder q;
    const double F = -HW;
    struct Tier { double y0, h; int n; const Rgb* c; };
    const Tier tiers[3] = {{y + 11.5, 3.4, 4, &BAND}, {y + 16.5, 5, 3, &BAND}, {y + 23, 6.4, 2, &DOOR}};
    for (const Tier& ti : tiers) {
      slabOn(q, Face::mz, F, -HW - 0.1, HW + 0.1, ti.y0 - 0.5, ti.y0 - 0.2, 0.16, T);
      for (int i = 0; i < ti.n; i++) {
        const double t = -HW + ((i + 0.5) * 2 * HW) / ti.n;
        archOn(q, Face::mz, F, t, ti.y0, (2 * HW / ti.n) * 0.62, ti.h, *ti.c, 0.05);
      }
    }
    for (double t : {-HW + 0.3, HW - 0.3}) slabOn(q, Face::mz, F, t - 0.3, t + 0.3, y, y + 11.2, 0.25, T);
    placed(out, q, a, TX, TZ);
  }
  roof(out, TX - HW - 0.5, TX + HW + 0.5, TZ - HW - 0.5, TZ + HW + 0.5, TOP + 0.1, 7.5, HW + 0.5, HW + 0.5, TILE);  // saint-martin.ts:106
  prism(out, TX, TZ, TOP + 7.2, TOP + 9.2, 0.1, 5, hex("#23272a"), metal, 0.02);
}

inline bool citeHas(const std::string& k) { return k == "fondationSuisse" || k == "maisonBresil" || k == "saintMartinChevet"; }
inline bool citeBuild(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "fondationSuisse") fondationSuisse(out, fit); else if (k == "maisonBresil") maisonBresil(out, fit); else if (k == "saintMartinChevet") saintMartinChevet(out, fit);
  else return false;
  return true;
}
}  // namespace lmt6
}  // namespace geo
