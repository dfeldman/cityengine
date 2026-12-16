// paris/defense-famous/saintGobain.ts — TOUR SAINT-GOBAIN (La Defense), WHOLE FILE. Line-by-line; `// saintGobain.ts:N` tags.
// Uses tower.hpp towerRing, mesh_builder.hpp capPolygon, kit.hpp hex/shade, models.hpp surfaceTag, jsnum.hpp (jsHypot, jsMin, jsMax).
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "tower.hpp"

namespace geo {

namespace saint_gobain_ts {  // saintGobain.ts's file-local constants and helpers
// saintGobain.ts:17
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// saintGobain.ts:18
inline const double GLASS = surfaceTag("glass");
// saintGobain.ts:19
inline const double METAL = surfaceTag("metal");

// saintGobain.ts:22 tunables
inline const char* SG_GLASS = "#c6dbe9";   // shaft: pale sky-blue double skin
inline const char* SG_CAGE = "#eef4f7";    // crown cage: clear glass, nearly white against the sky
inline const char* SG_CORE = "#aab7be";    // floors/core seen through the cage
inline const char* SG_FIN = "#f4f6f6";     // white diagonal fins, beams, posts
inline const char* SG_SLOT = "#7d8f9a";    // the loggia slot's shadowed recess
inline const char* SG_LOBBY = "#6d808a";
inline const char* SG_ROOF = "#9aa3a8";
inline const double SG_LOBBY_H = 9;
inline const double SG_SHAFT_LO = 133;     // MNS: shaft roof, low and high ends
inline const double SG_SHAFT_HI = 140;
inline const double SG_SLOPE_DIR = 1;      // +1: roof rises toward local +x; -1 the reverse
inline const double SG_CAGE_H = 33;        // cage height above the shaft roof (MNS 173 at the high end)
inline const double SG_CAGE_OUT = 2.2;     // cage overhang
inline const double SG_CORE_H = 24;        // inner floors' height in the cage
inline const double SG_BEAM = 2.2;         // white beam under the cage
inline const double SG_FIN_GAP = 4.2;      // vertical spacing of the diagonal fins
inline const double SG_FIN_SLOPE = 0.32;   // rise per metre along the face
inline const double SG_FIN_W = 0.7;
inline const int SG_SLOT_FACE = 0;         // which face carries the loggia slot
inline const double SG_SLOT_T = 0.3;       // slot centre along that face (0..1)
inline const double SG_SLOT_W = 5;
inline const double SG_SLOT_STEP = 8.4;    // sawtooth loggia pitch
inline const int SG_POSTS = 6;             // cage mullion posts per face

// saintGobain.ts:33 a planar quad (or triangle given as three points), its normal pointing out of the tower
inline void quadN(MeshBuilder& out, const std::vector<V3>& v, const Rgb& base, double cx, double cz, double kind = GLASS) {
  const V3 a = v[0], b = v[1], c = v[2];
  const V3 u = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, w = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
  V3 n = {u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};  // saintGobain.ts:34
  double L = jsHypot({n[0], n[1], n[2]});
  if (L == 0) L = 1;  // `|| 1`
  n = {n[0] / L, n[1] / L, n[2] / L};
  const double mx = (a[0] + c[0]) / 2 - cx, mz = (a[2] + c[2]) / 2 - cz;  // saintGobain.ts:36
  if (std::fabs(n[1]) < 0.9 && n[0] * mx + n[2] * mz < 0) n = {-n[0], -n[1], -n[2]};  // saintGobain.ts:37
  if (std::fabs(n[1]) >= 0.9 && n[1] < 0) n = {-n[0], -n[1], -n[2]};  // saintGobain.ts:38
  const double tone = 0.86 + 0.12 * (n[0] * -0.6 + n[2] * 0.8) + 0.12 * n[1];  // saintGobain.ts:39
  if (v.size() == 3) out.quad({a, b, c, c}, n, UV, shade(base, tone), kind);  // saintGobain.ts:40
  else out.quad({v[0], v[1], v[2], v[3]}, n, UV, shade(base, tone), kind);
}
}  // namespace saint_gobain_ts

// saintGobain.ts:42 — export function saintGobain(out, fit)
inline void saintGobain(MeshBuilder& out, const Fit& fit) {
  using namespace saint_gobain_ts;
  const Ring r = towerRing(fit);  // saintGobain.ts:43
  double cx = 0, cz = 0;  // saintGobain.ts:44
  for (const P2& p : r) { cx += p.x / r.size(); cz += p.z / r.size(); }
  double minX = 1e9, maxX = -1e9;  // saintGobain.ts:45
  for (const P2& p : r) { minX = jsMin(minX, p.x); maxX = jsMax(maxX, p.x); }
  // saintGobain.ts:46
  auto roofAt = [&](const P2& p) -> double {
    double span = maxX - minX;
    if (span == 0) span = 1;  // `|| 1`
    const double s = (p.x - minX) / span;
    return SG_SHAFT_LO + (SG_SHAFT_HI - SG_SHAFT_LO) * (SG_SLOPE_DIR > 0 ? s : 1 - s);
  };
  // saintGobain.ts:50
  auto grow = [&](const Ring& ring, double k) -> Ring {
    Ring o;
    for (const P2& p : ring) {
      const double dx = p.x - cx, dz = p.z - cz;
      double d = jsHypot({dx, dz});
      if (d == 0) d = 1;  // `|| 1`
      o.push_back(P2{p.x + dx / d * k, p.z + dz / d * k});
    }
    return o;
  };
  const Rgb glass = hex(SG_GLASS), fin = hex(SG_FIN);  // saintGobain.ts:51

  // saintGobain.ts:53 lobby: inset darker glass under a white soffit
  const Ring lob = grow(r, -1.5);
  for (size_t i = 0; i < lob.size(); i++) {
    const P2 a = lob[i], b = lob[(i + 1) % lob.size()];
    quadN(out, {V3{a.x, 0, a.z}, V3{b.x, 0, b.z}, V3{b.x, SG_LOBBY_H, b.z}, V3{a.x, SG_LOBBY_H, a.z}}, hex(SG_LOBBY), cx, cz);  // saintGobain.ts:55
  }
  capPolygon(out, r, SG_LOBBY_H, fin, 0);  // saintGobain.ts:57

  // saintGobain.ts:59 shaft faces, fins, slot
  for (size_t i = 0; i < r.size(); i++) {
    const P2 a = r[i], b = r[(i + 1) % r.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});  // saintGobain.ts:60
    if (L < 0.5) continue;
    const double ta = roofAt(a), tb = roofAt(b);  // saintGobain.ts:61
    quadN(out, {V3{a.x, SG_LOBBY_H, a.z}, V3{b.x, SG_LOBBY_H, b.z}, V3{b.x, tb, b.z}, V3{a.x, ta, a.z}}, glass, cx, cz);  // saintGobain.ts:62
    const double nx = (b.z - a.z) / L, nz = -(b.x - a.x) / L;  // saintGobain.ts:63
    const double sgn = nx * ((a.x + b.x) / 2 - cx) + nz * ((a.z + b.z) / 2 - cz) > 0 ? 1 : -1;  // saintGobain.ts:64
    // saintGobain.ts:65
    auto at = [&](double t, double y, double off) -> V3 {
      return {a.x + (b.x - a.x) * t + nx * sgn * off, y, a.z + (b.z - a.z) * t + nz * sgn * off};
    };
    const double top = jsMin(ta, tb) - 1.5, rise = L * SG_FIN_SLOPE;  // saintGobain.ts:66
    // saintGobain.ts:67 diagonal fins: parallel strips climbing along the face, clipped to the shaft
    for (double y = SG_LOBBY_H - rise; y < top; y += SG_FIN_GAP) {
      double t0 = 0, t1 = 1;  // saintGobain.ts:68
      if (y < SG_LOBBY_H) t0 = (SG_LOBBY_H - y) / rise;  // saintGobain.ts:69
      if (y + rise > top) t1 = (top - y) / rise;  // saintGobain.ts:70
      if (t1 - t0 < 0.02) continue;  // saintGobain.ts:71
      const double y0 = y + rise * t0, y1 = y + rise * t1;  // saintGobain.ts:72
      quadN(out, {at(t0, y0, 0.15), at(t1, y1, 0.15), at(t1, y1 + SG_FIN_W, 0.15), at(t0, y0 + SG_FIN_W, 0.15)}, fin, cx, cz, METAL);  // saintGobain.ts:73
    }
    if ((int)i == SG_SLOT_FACE % (int)r.size()) {  // saintGobain.ts:75
      const double hw = SG_SLOT_W / 2 / L, s0 = SG_SLOT_T - hw, s1 = SG_SLOT_T + hw;  // saintGobain.ts:76
      quadN(out, {at(s0, SG_LOBBY_H + 20, 0.25), at(s1, SG_LOBBY_H + 20, 0.25), at(s1, top - 6, 0.25), at(s0, top - 6, 0.25)}, hex(SG_SLOT), cx, cz);  // saintGobain.ts:77
      for (double y = SG_LOBBY_H + 20; y < top - 6 - SG_SLOT_STEP; y += SG_SLOT_STEP) {  // saintGobain.ts:78
        // a white sawtooth ledge: wide at the slot's far side, tapering to a point
        quadN(out, {at(s0, y + SG_SLOT_STEP * 0.85, 0.35), at(s1, y, 0.35), at(s1, y + 0.6, 0.35)}, fin, cx, cz, METAL);  // saintGobain.ts:80
        quadN(out, {at(s0, y + SG_SLOT_STEP * 0.85, 0.35), at(s1, y + 0.6, 0.35), at(s0, y + SG_SLOT_STEP * 0.85 + 0.6, 0.35)}, fin, cx, cz, METAL);  // saintGobain.ts:81
      }
    }
  }

  // saintGobain.ts:86 crown: white sloping beam, glass cage overhanging the shaft, the inner floors seen through it
  const Ring cg = grow(r, SG_CAGE_OUT);
  const Rgb cage = hex(SG_CAGE);  // saintGobain.ts:87
  for (size_t i = 0; i < cg.size(); i++) {
    const P2 a = cg[i], b = cg[(i + 1) % cg.size()];
    const double ra = roofAt(r[i]), rb = roofAt(r[(i + 1) % r.size()]);  // saintGobain.ts:89
    quadN(out, {V3{a.x, ra - SG_BEAM, a.z}, V3{b.x, rb - SG_BEAM, b.z}, V3{b.x, rb, b.z}, V3{a.x, ra, a.z}}, fin, cx, cz, METAL);  // saintGobain.ts:90
    quadN(out, {V3{a.x, ra, a.z}, V3{b.x, rb, b.z}, V3{b.x, rb + SG_CAGE_H, b.z}, V3{a.x, ra + SG_CAGE_H, a.z}}, cage, cx, cz);  // saintGobain.ts:91
    for (int k = 0; k <= SG_POSTS; k++) {  // saintGobain.ts:92
      const double t = (double)k / SG_POSTS, px = a.x + (b.x - a.x) * t, pz = a.z + (b.z - a.z) * t, y = ra + (rb - ra) * t;  // saintGobain.ts:93
      const double dx = (b.x - a.x), dz = (b.z - a.z);  // saintGobain.ts:94
      double L = jsHypot({dx, dz});
      if (L == 0) L = 1;  // `|| 1`
      const double w = (k == 0 || k == SG_POSTS ? 0.6 : 0.25) / L;
      const double ox = (px - cx) * 0.004, oz = (pz - cz) * 0.004;  // saintGobain.ts:95
      quadN(out, {V3{px - dx * w + ox, y, pz - dz * w + oz}, V3{px + dx * w + ox, y, pz + dz * w + oz}, V3{px + dx * w + ox, y + SG_CAGE_H, pz + dz * w + oz}, V3{px - dx * w + ox, y + SG_CAGE_H, pz - dz * w + oz}}, fin, cx, cz, METAL);  // saintGobain.ts:96
    }
    // saintGobain.ts:98 a white transom band mid-cage
    const double m = SG_CAGE_H * 0.42;
    quadN(out, {V3{a.x, ra + m, a.z}, V3{b.x, rb + m, b.z}, V3{b.x, rb + m + 1.2, b.z}, V3{a.x, ra + m + 1.2, a.z}}, fin, cx, cz, METAL);  // saintGobain.ts:99
  }
  const Ring core = grow(r, -2.5);  // saintGobain.ts:102
  for (size_t i = 0; i < core.size(); i++) {
    const P2 a = core[i], b = core[(i + 1) % core.size()];
    const double ra = roofAt(a), rb = roofAt(b);  // saintGobain.ts:104
    quadN(out, {V3{a.x, ra, a.z}, V3{b.x, rb, b.z}, V3{b.x, rb + SG_CORE_H, b.z}, V3{a.x, ra + SG_CORE_H, a.z}}, hex(SG_CORE), cx, cz);  // saintGobain.ts:105
  }
  // saintGobain.ts:107 sloped cage roof: a fan from the centre
  const double yc = (SG_SHAFT_LO + SG_SHAFT_HI) / 2 + SG_CAGE_H;  // saintGobain.ts:108
  for (size_t i = 0; i < cg.size(); i++) {  // saintGobain.ts:109
    const P2 a = cg[i], b = cg[(i + 1) % cg.size()];
    quadN(out, {V3{a.x, roofAt(r[i]) + SG_CAGE_H, a.z}, V3{b.x, roofAt(r[(i + 1) % r.size()]) + SG_CAGE_H, b.z}, V3{cx, yc, cz}}, hex(SG_ROOF), cx, cz, METAL);  // saintGobain.ts:110
  }
}

}  // namespace geo
