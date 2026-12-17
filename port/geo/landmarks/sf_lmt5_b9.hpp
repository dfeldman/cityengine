// lmT5b batch 9: sf/galileo.ts (galileoHigh) with ec4-podium.ts's soffit(). `// file.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "../jsnum.hpp"
#include "sf_ec4_helpers.hpp"
#include "sf_lmt5_b8.hpp"

namespace geo {
namespace sf_lmt5_b9_ts {

using sf_ec4_ts::norm;
using sf_ec4_ts::outward;
using sf_ec4_ts::walls;
using sf_ec4_ts::orientedBox;
using sf_lmt5_b8_ts::inset;

// ec4-podium.ts:59 soffit
inline void soffit(MeshBuilder& out, const Ring& outer, const Ring& inner, double y, const Rgb& c, double tag) {
  for (size_t i = 0; i < outer.size(); i++) {
    const size_t j = (i + 1) % outer.size();
    const P2 a = {(outer[i].x + inner[i].x) / 2, (outer[i].z + inner[i].z) / 2}, b = {(outer[j].x + inner[j].x) / 2, (outer[j].z + inner[j].z) / 2};
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.3) continue;
    const double depth = jsHypot({outer[i].x - inner[i].x, outer[i].z - inner[i].z});
    const P2 u = norm(b.x - a.x, b.z - a.z);
    orientedBox(out, (a.x + b.x) / 2, y + 0.12, (a.z + b.z) / 2, L / 2 + depth / 2, 0.12, depth / 2 + 0.05, u.x, u.z, c, tag);
  }
}

namespace gl {
constexpr double Cx = -1070, Cz = 1203;
inline Ring rel(std::initializer_list<std::array<double, 2>> pts) { Ring r; for (const auto& p : pts) r.push_back({p[0] - Cx, p[1] - Cz}); return r; }
constexpr Rgb CREAM{0.93, 0.89, 0.8};
constexpr Rgb BASE{0.86, 0.73, 0.64};
constexpr Rgb BASE_LINE{0.74, 0.62, 0.54};
constexpr Rgb TRIM{0.83, 0.68, 0.58};
constexpr Rgb GLASS{0.17, 0.2, 0.23};
constexpr Rgb FRAME{0.97, 0.95, 0.9};
constexpr Rgb ROOF{0.45, 0.3, 0.24};
constexpr double BASE_TOP = 4.4, EAVES = 16.4;

// galileo.ts:42
inline void windowsAlong(MeshBuilder& out, const Ring& ring, double y0, double y1, double pitch, double w, const Rgb& frame, double tag) {
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double n = std::floor((L - 1) / pitch);
    if (n < 1) continue;
    const P2 o = outward(ring, (int)i), u = norm(b.x - a.x, b.z - a.z);
    for (int k = 0; k < n; k++) {
      const double t = (L - n * pitch) / 2 + (k + 0.5) * pitch;
      const double cx = a.x + u.x * t, cz = a.z + u.z * t;
      struct Pass { double off, ww, h0, h1; Rgb c; double tg; };
      const Pass passes[2] = {{0.03, w / 2 + 0.12, y0 - 0.12, y1 + 0.12, frame, 0}, {0.05, w / 2, y0, y1, GLASS, tag}};
      for (const Pass& ps : passes) {
        const double px = cx + o.x * ps.off, pz = cz + o.z * ps.off;
        out.quad({{V3{px - u.x * ps.ww, ps.h0, pz - u.z * ps.ww}, V3{px + u.x * ps.ww, ps.h0, pz + u.z * ps.ww}, V3{px + u.x * ps.ww, ps.h1, pz + u.z * ps.ww}, V3{px - u.x * ps.ww, ps.h1, pz - u.z * ps.ww}}}, {o.x, 0, o.z}, UVQ, ps.c, ps.tg);
      }
    }
  }
}
}  // namespace gl

// galileo.ts:58
inline void galileoHigh(MeshBuilder& out, const Fit&) {
  using namespace gl;
  using namespace sf_lmt5_b8_ts;
  const Ring FOOT = rel({{-1134.0, 1233.2}, {-1121.4, 1152.8}, {-1104.1, 1155.5}, {-1105.0, 1161.1}, {-1101.5, 1161.7}, {-1101.8, 1163.7},
    {-1076.9, 1167.6}, {-1075.8, 1160.6}, {-1063.2, 1162.6}, {-1064.5, 1170.5}, {-1052.7, 1172.3}, {-1051.5, 1164.5}, {-1008.5, 1171.2},
    {-1012.6, 1197.6}, {-1011.4, 1197.8}, {-1015.7, 1225.3}, {-1016.9, 1225.1}, {-1021.0, 1251.1}, {-1064.6, 1244.3}, {-1064.4, 1243.2},
    {-1067.6, 1242.7}, {-1066.5, 1235.9}, {-1073.8, 1234.8}, {-1075.0, 1242.6}, {-1088.3, 1240.5}, {-1087.5, 1235.9}, {-1093.6, 1234.9},
    {-1093.0, 1231.4}, {-1111.7, 1228.5}, {-1112.1, 1231.0}, {-1116.8, 1230.2}, {-1117.6, 1235.8}});
  Ring COURT = rel({{-1073.1, 1229.0}, {-1070.0, 1208.8}, {-1059.8, 1210.3}, {-1057.9, 1197.6}, {-1068.2, 1195.9}, {-1066.1, 1182.4},
    {-1062.6, 1183.0}, {-1061.5, 1176.0}, {-1053.5, 1177.2}, {-1053.7, 1178.1}, {-1031.9, 1181.5}, {-1040.0, 1234.2}});
  COURT = Ring(COURT.rbegin(), COURT.rend());
  const double stucco = surfaceTag("stucco"), glass = surfaceTag("glass");
  for (const Ring* rp : std::initializer_list<const Ring*>{&FOOT, &COURT}) {
    const Ring& ring = *rp;
    walls(out, ring, 0, BASE_TOP, BASE, stucco);
    for (double y = 0.7; y < BASE_TOP - 0.2; y += 0.7) walls(out, inset(ring, -0.02), y, y + 0.06, BASE_LINE, 0);
    walls(out, inset(ring, -0.12), BASE_TOP - 0.25, BASE_TOP + 0.1, TRIM, stucco);
    soffit(out, inset(ring, -0.12), ring, BASE_TOP - 0.25, TRIM, stucco);
    walls(out, ring, BASE_TOP, EAVES, CREAM, stucco);
    walls(out, inset(ring, -0.05), 12.4, 12.6, TRIM, stucco);
    windowsAlong(out, ring, 1.0, 3.4, 2.8, 0.8, FRAME, glass);
    const double wy[3][2] = {{5.3, 8.0}, {8.9, 11.6}, {13.0, 15.4}};
    for (const auto& w : wy) windowsAlong(out, ring, w[0], w[1], 2.4, 1.3, FRAME, glass);
    const Ring lip = inset(ring, -0.6);
    walls(out, lip, EAVES, EAVES + 0.45, CREAM, stucco);
    soffit(out, lip, ring, EAVES, TRIM, stucco);
  }
  {
    const Ring lip = inset(FOOT, -0.6), top = inset(FOOT, 3);
    for (size_t i = 0; i < lip.size(); i++) {
      const size_t j = (i + 1) % lip.size();
      const P2 o = outward(FOOT, (int)i);
      out.quad({{V3{lip[i].x, EAVES + 0.45, lip[i].z}, V3{lip[j].x, EAVES + 0.45, lip[j].z}, V3{top[j].x, EAVES + 1.5, top[j].z}, V3{top[i].x, EAVES + 1.5, top[i].z}}},
        {o.x * 0.35, 1, o.z * 0.35}, UVQ, ROOF, surfaceTag("tile"));
    }
    capPolygonWithHoles(out, {top, inset(COURT, 3)}, EAVES + 1.5, Rgb{0.55, 0.53, 0.5}, 0);
    const Ring clip = inset(COURT, -0.6), ctop = inset(COURT, 3);
    for (size_t i = 0; i < clip.size(); i++) {
      const size_t j = (i + 1) % clip.size();
      const P2 o = outward(COURT, (int)i);
      out.quad({{V3{clip[i].x, EAVES + 0.45, clip[i].z}, V3{clip[j].x, EAVES + 0.45, clip[j].z}, V3{ctop[j].x, EAVES + 1.5, ctop[j].z}, V3{ctop[i].x, EAVES + 1.5, ctop[i].z}}},
        {o.x * 0.35, 1, o.z * 0.35}, UVQ, ROOF, surfaceTag("tile"));
    }
  }
  {
    const P2 at = {-1013.9 - Cx, 1211.5 - Cz};
    const P2 u = norm(-4.3, 27.5), o = {u.z, -u.x};
    const double W = 4.6;
    auto P3 = [&](double s, double y, double d0) -> V3 { const double d = d0 + 1.5; return {at.x + u.x * s + o.x * d, y, at.z + u.z * s + o.z * d}; };
    out.quad({{P3(-W, BASE_TOP, -0.85), P3(W, BASE_TOP, -0.85), P3(W, EAVES + 0.4, -0.85), P3(-W, EAVES + 0.4, -0.85)}}, {o.x, 0, o.z}, UVQ, Rgb{0.32, 0.3, 0.28}, 0);
    for (const double s0 : {-W - 0.35, W + 0.35}) out.quad({{P3(s0, 0, -1), P3(s0, 0, 0.7), P3(s0, EAVES + 0.45, 0.7), P3(s0, EAVES + 0.45, -1)}}, s0 < 0 ? V3{-u.x, 0, -u.z} : V3{u.x, 0, u.z}, UVQ, CREAM, stucco);
    const double sty[3][2] = {{BASE_TOP + 0.6, 8.6}, {9.4, 12.6}, {13.4, EAVES}};
    for (const auto& st : sty) {
      const double y0 = st[0], y1 = st[1];
      for (const double s : {-W, 0.0, W}) { const V3 p = P3(s, 0, 0.35); orientedBox(out, p[0], (y0 + y1) / 2, p[2], 0.35, (y1 - y0) / 2, 0.35, u.x, u.z, CREAM, stucco); }
      for (const double c : {-W / 2, W / 2}) {
        for (int k = 0; k < 5; k++) {
          const double a0 = ((double)k / 5) * M_PI, a1 = ((double)(k + 1) / 5) * M_PI, R = W / 2 - 0.35;
          const double s0 = c + jsCos(a0) * R, s1 = c + jsCos(a1) * R;
          const double yA = y1 - 1.1 + jsSin((a0 + a1) / 2) * 0.9;
          const V3 m = P3((s0 + s1) / 2, 0, 0.35);
          orientedBox(out, m[0], (yA + y1) / 2, m[2], std::fabs(s1 - s0) / 2 + 0.05, (y1 - yA) / 2, 0.3, u.x, u.z, CREAM, stucco);
        }
        const V3 r = P3(c, 0, 0.55);
        orientedBox(out, r[0], y0 + 0.5, r[2], W / 2 - 0.4, 0.5, 0.04, u.x, u.z, Rgb{0.18, 0.18, 0.18}, surfaceTag("metal"));
      }
      { const V3 p = P3(0, 0, 0.35); orientedBox(out, p[0], y1 + 0.2, p[2], W + 0.35, 0.2, 0.4, u.x, u.z, TRIM, stucco); }
    }
    const double yP = EAVES + 1.5;
    const double deckY = EAVES + 0.45;
    { const V3 m = P3(0, 0, -1.15); orientedBox(out, m[0], deckY - 0.2, m[2], W + 0.35, 0.2, 2.05, u.x, u.z, CREAM, stucco); }
    for (const double s : {-W, -W / 3, W / 3, W}) for (const double d : {-2.5, 0.2}) {
      const V3 p = P3(s, 0, d); box(out, p[0], (deckY + yP + 2.4) / 2, p[2], 0.15, (yP + 2.4 - deckY) / 2, 0.15, FRAME, stucco);
    }
    for (const double d : {-2.5, -1.2, 0.2}) { const V3 p = P3(0, 0, d); orientedBox(out, p[0], yP + 2.45, p[2], W + 0.4, 0.1, 0.08, u.x, u.z, FRAME, stucco); }
    for (double s = -W; s <= W + 0.01; s += 0.9) { const V3 p = P3(s, 0, -1.15); orientedBox(out, p[0], yP + 2.6, p[2], 0.06, 0.07, 1.6, u.x, u.z, FRAME, stucco); }
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "galileoHigh") galileoHigh(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "galileoHigh"; }

}  // namespace sf_lmt5_b9_ts
}  // namespace geo
