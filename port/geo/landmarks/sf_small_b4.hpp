// landmarks/sf/{shell-building,dogpatch-corner,womens-building,cal-academy,scratch-2,stevenson-place}.ts — six small SF files.
// Line-by-line; `// <file>.ts:N` tags. Signs: none in these files.
#pragma once
#include <array>
#include <optional>
#include <string>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "facade.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_small_b4_ts {

// ---------------------------------------------------------------- shell-building.ts
constexpr Rgb SHELL_BUFF{0.86, 0.8, 0.68}, SHELL_SHADE{0.76, 0.7, 0.58}, SHELL_GLASS{0.2, 0.22, 0.24};  // shell-building.ts:19-21

// shell-building.ts:23 piers
inline TowerFace shellPiers() {
  TowerFace f; f.kind = FaceKind::fins; f.wall = SHELL_BUFF; f.glass = SHELL_GLASS; f.pitch = 1.7; f.solid = 0.42; f.depth = 0.45; f.floor = 3.9; f.material = "terracotta";
  return f;
}
// shell-building.ts:25 base face
inline BaseSpec shellBase() {
  TowerFace bf; bf.kind = FaceKind::punched; bf.wall = SHELL_SHADE; bf.glass = SHELL_GLASS; bf.pitch = 3.4; bf.solid = 0.35; bf.floor = 8; bf.material = "ashlar";
  BaseSpec b; b.height = 8; b.face = bf;
  return b;
}

// shell-building.ts:25 shellBuildingTower
inline void shellBuildingTower(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 80 && fit.height < 140 ? fit.height : 115;  // :26
  const TowerFace piers = shellPiers();
  Tier t0; t0.to = H - 22; t0.face = piers;  // :30
  Tier t1; t1.to = H - 15; t1.face = piers; t1.inset = 1.6;  // :31
  Tier t2; t2.to = H - 9; t2.face = piers; t2.inset = 1.8;  // :32
  Tier t3; t3.to = H - 4; t3.face = piers; t3.inset = 2;  // :33
  Crown cr; cr.kind = "parapet"; cr.height = 1.2; cr.colour = SHELL_BUFF; cr.material = "terracotta";  // :36
  TowerSpec spec; spec.height = H; spec.base = shellBase(); spec.tiers = {t0, t1, t2, t3}; spec.roof = Rgb{0.6, 0.57, 0.5}; spec.crown = cr;
  tower(out, fit, spec);  // :27
  // the corner piers rising past each setback as fins, and the fluted crown over the last stage
  const double tc = surfaceTag("terracotta");  // :40
  const Ring ring = towerRing(fit);  // :41
  const double stages[4][2] = {{0, H - 22}, {1.6, H - 15}, {3.4, H - 9}, {5.4, H - 4}};  // :42
  for (const auto& st : stages) {  // :43
    const double inset = st[0], top = st[1];
    const Ring r = inset > 0 ? insetRing(ring, inset) : ring;  // :44
    for (const P2& p : r) box(out, p.x, top + 1.6, p.z, 0.55, 1.6, 0.55, SHELL_BUFF, tc);  // :45
  }
  const Ring top = insetRing(ring, 5.4);  // :47
  double cx = 0, cz = 0;  // :48
  for (const P2& p : top) { cx += p.x; cz += p.z; }  // :49
  cx /= top.size(); cz /= top.size();  // :50
  for (size_t i = 0; i < top.size(); i++) {  // :51
    const P2 a = top[i], b = top[(i + 1) % top.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z}), n = jsMax(2, jsRound(L / 1.7));  // :53
    for (int k = 1; k < n; k++) {  // :54
      const double t = k / n, x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;  // :55
      const double h = 2.2 + 1.6 * jsSin(M_PI * t);  // :56
      box(out, x, H + h / 2, z, 0.2, h / 2, 0.2, SHELL_BUFF, tc);  // :57
    }
  }
  box(out, cx, H + 2.4, cz, 1.2, 2.4, 1.2, SHELL_SHADE, tc);  // :60
}

// shell-building.ts:63 shellBuildingWing
inline void shellBuildingWing(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 25 && fit.height < 60 ? fit.height : 40;  // :64
  Tier t0; t0.to = H; t0.face = shellPiers(); t0.cornice = TierCornice{0.5, 1.0, SHELL_BUFF};  // :68
  Crown cr; cr.kind = "parapet"; cr.height = 1; cr.colour = SHELL_BUFF; cr.material = "terracotta";  // :70
  TowerSpec spec; spec.height = H; spec.base = shellBase(); spec.tiers = {t0}; spec.roof = Rgb{0.6, 0.57, 0.5}; spec.crown = cr;
  tower(out, fit, spec);  // :65
}

// ---------------------------------------------------------------- dogpatch-corner.ts
constexpr Rgb DP_GREY{0.7, 0.71, 0.7}, DP_COPPER{0.72, 0.38, 0.22}, DP_DARK{0.15, 0.16, 0.17};  // dogpatch-corner.ts:13-15

struct DpSpec { double height; bool pilotis, boxes; };  // dogpatch-corner.ts:17

// dogpatch-corner.ts:19 dogpatch
inline void dogpatch(MeshBuilder& out, const Fit& fit, const DpSpec& sp) {
  TowerFace WALL; WALL.kind = FaceKind::punched; WALL.wall = DP_GREY; WALL.glass = Rgb{0.2, 0.24, 0.27}; WALL.floor = 3.1; WALL.pitch = 2.6; WALL.solid = 0.42; WALL.material = "concrete";  // :20
  BaseSpec base;  // :23
  if (sp.pilotis) {
    TowerFace bf; bf.kind = FaceKind::fins; bf.wall = Rgb{0.78, 0.78, 0.76}; bf.glass = Rgb{0.18, 0.2, 0.22}; bf.pitch = 5; bf.solid = 0.18; bf.depth = 0.9; bf.material = "concrete";
    base.height = 4.5; base.face = bf;
  } else {
    TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = DP_DARK; bf.glass = Rgb{0.18, 0.2, 0.22}; bf.pitch = 2.4;
    base.height = 4; base.face = bf;
  }
  Tier t0; t0.to = 1; t0.face = WALL;  // :26
  Crown cr; cr.kind = "parapet"; cr.height = 1; cr.colour = DP_GREY;  // :27
  TowerSpec spec; spec.height = sp.height; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
  Fit f = fit; f.height = sp.height;  // :21
  tower(out, f, spec);  // :21
  if (!sp.boxes) return;  // :29
  // the copper boxes: on every edge long enough, a column of boxes up the storeys, every other bay
  const Ring ring = towerRing(fit);  // :31
  const double metal = surfaceTag("metal");
  for (size_t i = 0; i < ring.size(); i++) {  // :32
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});  // :33
    if (L < 12) continue;  // :34
    const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L, nx = uz, nz = -ux;  // :35
    const int n = (int)std::floor(L / 7);  // :36
    for (int k = 0; k < n; k++) {  // :37
      const double t = (k + 0.5) / n;  // :38
      const double cx = a.x + (b.x - a.x) * t + nx * 0.6, cz = a.z + (b.z - a.z) * t + nz * 0.6;  // :39
      for (double y = (sp.pilotis ? 4.5 : 4) + 0.2; y + 2.9 < sp.height - 1; y += 3.1 * (k % 2 ? 2 : 1)) {  // :40
        const double hw = 1.6;  // :41
        // the box: copper cheeks and top, a dark window in its face
        box(out, cx, y + 1.45, cz, std::fabs(ux) * hw + std::fabs(nx) * 0.6 + 0.02, 1.45, std::fabs(uz) * hw + std::fabs(nz) * 0.6 + 0.02, DP_COPPER, metal);  // :43
        box(out, cx + nx * 0.62, y + 1.5, cz + nz * 0.62, std::fabs(ux) * (hw - 0.35) + 0.02, 1.0, std::fabs(uz) * (hw - 0.35) + 0.02, DP_DARK, surfaceTag("glass"));  // :44
      }
    }
  }
}

// dogpatch-corner.ts:56 parkingGarage
inline void parkingGarage(MeshBuilder& out, const Fit& fit) {
  // its levels from its height (the UCSF garage's 25 m is 8; the Wharf Garage's 11 m is 3, 2026-10-17)
  const double F = 3.1, levels = jsMax(2, jsRound((fit.height > 0 ? fit.height : 25) / F)), H = levels * F;  // :58
  TowerFace bf; bf.kind = FaceKind::fins; bf.wall = Rgb{0.74, 0.74, 0.72}; bf.glass = Rgb{0.12, 0.13, 0.14}; bf.pitch = 9; bf.solid = 0.12; bf.depth = 0.5; bf.material = "concrete";  // :62
  BaseSpec base; base.height = F; base.face = bf;
  TowerFace tf; tf.kind = FaceKind::bands; tf.wall = Rgb{0.78, 0.78, 0.76}; tf.glass = Rgb{0.14, 0.15, 0.16}; tf.floor = F; tf.solid = 0.38; tf.material = "concrete";  // :63
  Tier t0; t0.to = 1; t0.face = tf;
  Crown cr; cr.kind = "parapet"; cr.height = 1.1; cr.colour = Rgb{0.78, 0.78, 0.76};  // :64
  TowerSpec spec; spec.height = H; spec.base = base; spec.tiers = {t0}; spec.crown = cr;
  Fit f = fit; f.height = H;  // :59
  tower(out, f, spec);  // :59
  const Ring ring = towerRing(fit); const P2 c = ring[0];  // :66
  double sx = 0, sz = 0;
  for (const P2& p : ring) sx += p.x;  // :67
  for (const P2& p : ring) sz += p.z;
  const double cx = sx / ring.size(), cz = sz / ring.size();
  const double k = 0.88, tx = cx + (c.x - cx) * k, tz = cz + (c.z - cz) * k;  // :68
  box(out, tx, (H + 3.5) / 2, tz, 2.6, (H + 3.5) / 2, 2.6, Rgb{0.3, 0.42, 0.48}, surfaceTag("glass"));  // :69
  box(out, tx, H + 3.7, tz, 2.8, 0.2, 2.8, Rgb{0.78, 0.78, 0.76}, surfaceTag("concrete"));  // :70
}

// ---------------------------------------------------------------- womens-building.ts
constexpr Rgb WB_SKY[4] = {{0.3, 0.45, 0.8}, {0.45, 0.35, 0.75}, {0.25, 0.6, 0.75}, {0.55, 0.4, 0.8}};  // womens-building.ts:19
constexpr Rgb WB_HILLS[5] = {{0.95, 0.55, 0.15}, {0.9, 0.25, 0.35}, {0.95, 0.8, 0.2}, {0.2, 0.65, 0.55}, {0.6, 0.25, 0.6}};  // :20
constexpr Rgb WB_ROBES[6] = {{0.85, 0.2, 0.25}, {0.2, 0.55, 0.7}, {0.95, 0.65, 0.15}, {0.5, 0.2, 0.55}, {0.15, 0.6, 0.4}, {0.95, 0.45, 0.6}};  // :21
constexpr Rgb WB_SKIN[4] = {{0.55, 0.36, 0.25}, {0.78, 0.58, 0.42}, {0.42, 0.27, 0.19}, {0.7, 0.5, 0.35}};  // :22

// womens-building.ts:24 hash
inline double wbHash(double a, double b) {
  const int32_t t1 = imul((double)(toInt32(std::floor(a * 97)) ^ toInt32(2654435769.0)), 2246822507.0);
  const int32_t t2 = imul(std::floor(b * 31), 3266489909.0);
  const uint32_t h = (uint32_t)imul((double)(t1 ^ t2), 668265261.0);  // 0x27d4eb2d >>> 0
  return h / 4294967296.0;
}

// womens-building.ts:29 womensBuilding
inline void womensBuilding(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 10 && fit.height < 25 ? fit.height : 17;  // :30
  TowerFace f0; f0.kind = FaceKind::punched; f0.material = "stucco"; f0.wall = Rgb{0.8, 0.72, 0.6}; f0.glass = Rgb{0.18, 0.2, 0.24}; f0.pitch = 4.2; f0.solid = 0.62; f0.floor = 5.2; f0.arched = true;  // :33
  Tier t0; t0.to = H - 1; t0.face = f0; t0.cornice = TierCornice{0.6, 0.8, Rgb{0.9, 0.82, 0.55}};
  TowerSpec spec; spec.height = H; spec.tiers = {t0}; spec.roof = Rgb{0.45, 0.43, 0.4};
  Fit f = fit; f.height = H;  // :31
  tower(out, f, spec);  // :31
  const Ring ring = towerRing(fit);  // :37
  for (size_t i = 0; i < ring.size(); i++) {  // :38
    const EdgeAt e = edgeAt(ring, (int)i);  // :39
    if (e.L < 8) continue;  // :40
    // a shape on this wall: u along it from its middle, y up, `o` metres out, as a polygon of (u, y) points
    auto paint = [&](const std::vector<std::array<double, 2>>& pts, double o, const Rgb& c) {  // :42
      auto P = [&](double u, double y) -> V3 { return V3{e.mid.x + e.tx * u + e.nx * o, y, e.mid.z + e.tz * u + e.nz * o}; };  // :43
      for (size_t k = 1; k + 1 < pts.size(); k++) {  // :44
        out.quad({P(pts[0][0], pts[0][1]), P(pts[k][0], pts[k][1]), P(pts[k + 1][0], pts[k + 1][1]), P(pts[k + 1][0], pts[k + 1][1])}, V3{e.nx, 0, e.nz}, UVQ, c, 0);  // :45
      }
    };
    const double half = e.L / 2 - 0.3;  // :48
    const double top = H - 1.2;  // :49
    // 1. the sky, in bands
    for (int b = 0; b < 4; b++) {  // :51
      const double y0 = top * (0.45 + b * 0.1375), y1 = top * (0.45 + (b + 1) * 0.1375);  // :52
      paint({{-half, y0}, {half, y0}, {half, y1}, {-half, y1}}, 0.04, WB_SKY[(b + i) % 4]);  // :53
    }
    // 2. the hills of colour, rolling along the lower half
    const int n = (int)jsMax(3, jsRound(e.L / 6));  // :56
    for (int k = 0; k < n; k++) {  // :57
      const double u0 = -half + (k * 2 * half) / n, u1 = -half + ((k + 1) * 2 * half) / n;  // :58
      const double peak = top * (0.45 + 0.2 * wbHash((double)(i + k), 3));  // :59
      paint({{u0, 0.3}, {u1, 0.3}, {u1, top * 0.42}, {(u0 + u1) / 2, peak}, {u0, top * 0.42}}, 0.08, WB_HILLS[(k + i * 2) % 5]);  // :60
    }
    // 3. the figures: tall robes and heads, three or four to a wall, one giant face on the long front
    const int figs = (int)jsMax(2, jsRound(e.L / 9));  // :63
    for (int k = 0; k < figs; k++) {  // :64
      const double u = -half + ((k + 0.5) * 2 * half) / figs;  // :65
      const double w = 1.6 + wbHash((double)i, k) * 1.4, h = top * (0.55 + wbHash(k, (double)i) * 0.3);  // :66
      const Rgb c = WB_ROBES[(k * 3 + i) % 6];  // :67
      paint({{u - w, 0.3}, {u + w, 0.3}, {u + w * 0.55, h}, {u - w * 0.55, h}}, 0.12, c);  // :68
      // the head
      const double r = w * 0.5, hy = h + r * 1.1;  // :70
      std::vector<std::array<double, 2>> head;  // :71
      for (int a = 0; a < 10; a++) head.push_back({u + jsCos((a / 10.0) * M_PI * 2) * r, hy + jsSin((a / 10.0) * M_PI * 2) * r * 1.2});  // :72
      paint(head, 0.16, WB_SKIN[(k + i) % 4]);  // :73
      // the hair, a darker cap
      std::vector<std::array<double, 2>> hair;  // :75
      for (int a = 0; a <= 6; a++) hair.push_back({u + jsCos((a / 6.0) * M_PI) * r * 1.15, hy + r * 0.25 + jsSin((a / 6.0) * M_PI) * r * 1.2});  // :76
      paint(hair, 0.2, Rgb{0.12, 0.08, 0.08});  // :77
    }
    if (e.L > 20) {  // :79
      // the giant face high on the front
      const double u = half * 0.35, hy = top * 0.72, r = top * 0.18;  // :81
      std::vector<std::array<double, 2>> face;  // :82
      for (int a = 0; a < 14; a++) face.push_back({u + jsCos((a / 14.0) * M_PI * 2) * r, hy + jsSin((a / 14.0) * M_PI * 2) * r * 1.25});  // :83
      paint(face, 0.24, Rgb{0.62, 0.42, 0.3});  // :84
      for (const double s : {-1.0, 1.0}) paint({{u + s * r * 0.35 - 0.3, hy + r * 0.2}, {u + s * r * 0.35 + 0.3, hy + r * 0.2}, {u + s * r * 0.35 + 0.3, hy + r * 0.38}, {u + s * r * 0.35 - 0.3, hy + r * 0.38}}, 0.28, Rgb{0.1, 0.07, 0.06});  // :85
      paint({{u - r * 0.3, hy - r * 0.5}, {u + r * 0.3, hy - r * 0.5}, {u + r * 0.25, hy - r * 0.38}, {u - r * 0.25, hy - r * 0.38}}, 0.28, Rgb{0.75, 0.15, 0.2});  // :86
    }
  }
}

// ---------------------------------------------------------------- cal-academy.ts
constexpr Rgb CA_LIVING{0.3, 0.37, 0.21}, CA_PORTHOLE{0.24, 0.3, 0.34}, CA_PIAZZA{0.42, 0.5, 0.54}, CA_CANOPY{0.4, 0.45, 0.5}, CA_COLUMN{0.78, 0.79, 0.78};  // cal-academy.ts:19-23

struct CaHill { double x, z, r, a; };

// cal-academy.ts:25 calAcademy
inline void calAcademy(MeshBuilder& out, const Fit& fit) {
  const double H = 10.7;  // :26
  const Ring ring = towerRing(fit);  // :27
  TowerFace f0; f0.kind = FaceKind::curtain; f0.wall = Rgb{0.62, 0.64, 0.62}; f0.glass = Rgb{0.42, 0.5, 0.5}; f0.pitch = 3; f0.floor = 5.4; f0.solid = 0.12; f0.material = "metal";  // :30
  Tier t0; t0.to = 1; t0.face = f0;
  Crown cr; cr.kind = "flat";  // :33
  TowerSpec spec; spec.height = H; spec.tiers = {t0}; spec.roof = CA_LIVING; spec.crown = cr;
  tower(out, fit, spec);  // :28
  const double hx = fit.hx, hz = fit.hz;  // :35
  // the hills: the two domes' mounds (rainforest +x, planetarium -x), and five low ones round them
  const std::vector<CaHill> hills = {  // :37
    {hx * 0.45, 0, 25, 10}, {-hx * 0.45, 0, 25, 10},
    {0, hz * 0.62, 15, 3.2}, {hx * 0.8, hz * 0.6, 13, 2.6}, {-hx * 0.8, -hz * 0.58, 13, 2.8},
    {hx * 0.82, -hz * 0.62, 12, 2.4}, {-hx * 0.8, hz * 0.6, 12, 2.6},
  };
  auto lift = [&](double x, double z) -> double {  // :42
    double h = 0;  // :43
    for (const CaHill& m : hills) {  // :44
      const double d = jsHypot({x - m.x, z - m.z}) / m.r;  // :45
      if (d < 1) h = jsMax(h, m.a * (0.5 + 0.5 * jsCos(M_PI * d)));  // :46
    }
    return h;  // :48
  };
  // the roof's rolling surface over the flat roof: a 2 m grid, only where it rises off it (a cell flush with the
  // roof would fight it)
  const double S = 2;  // :53
  const double tag = 0;  // :54
  for (double x = -hx + S; x < hx - S; x += S) {  // :55
    for (double z = -hz + S; z < hz - S; z += S) {  // :56
      const double c[4][2] = {{x, z}, {x + S, z}, {x + S, z + S}, {x, z + S}};  // :57
      double ys[4];  // :58
      for (int i = 0; i < 4; i++) ys[i] = lift(c[i][0], c[i][1]);
      if (jsMax(jsMax(ys[0], ys[1]), jsMax(ys[2], ys[3])) < 0.2) continue;  // :59
      std::array<V3, 4> p;  // :60
      for (int i = 0; i < 4; i++) p[i] = V3{c[i][0], H + 0.12 + ys[i], c[i][1]};
      // the face's own normal (its two diagonals' cross product), up
      const double ax = p[2][0] - p[0][0], ay = p[2][1] - p[0][1], az = p[2][2] - p[0][2];  // :62
      const double bx = p[3][0] - p[1][0], by = p[3][1] - p[1][1], bz = p[3][2] - p[1][2];  // :63
      double nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;  // :64
      const double L = jsOr1(jsHypot({nx, ny, nz}));  // :65
      nx /= L; ny /= L; nz /= L;  // :66
      if (ny < 0) { nx = -nx; ny = -ny; nz = -nz; }  // :67
      out.quad(p, V3{nx, ny, nz}, UVQ, CA_LIVING, tag);  // :68
    }
  }
  // the porthole skylights on the two big mounds: dark glass discs lying on the slope, a hand proud of it
  for (int mi = 0; mi < 2; mi++) {  // :73
    const CaHill& m = hills[mi];
    for (int ring2 = 1; ring2 <= 5; ring2++) {  // :74
      const double rr = (ring2 / 6.0) * m.r * 0.92;  // :75
      const int n = (int)jsRound((2 * M_PI * rr) / 3.6);  // :76
      for (int k = 0; k < n; k++) {  // :77
        const double t = (k + (ring2 % 2) * 0.5) / n * M_PI * 2;  // :78
        const double px = m.x + jsCos(t) * rr, pz = m.z + jsSin(t) * rr;  // :79
        const double e = 0.3;  // :80
        const double gx = (lift(px + e, pz) - lift(px - e, pz)) / (2 * e), gz = (lift(px, pz + e) - lift(px, pz - e)) / (2 * e);  // :81
        double nx = -gx, ny = 1, nz = -gz;  // :82
        const double L = jsHypot({nx, ny, nz}); nx /= L; ny /= L; nz /= L;  // :83
        // two tangents on the slope
        double ux = ny, uy = -nx, uz = 0;  // :85
        const double UL = jsOr1(jsHypot({ux, uy, uz})); ux /= UL; uy /= UL; uz /= UL;  // :86
        const double vx = ny * uz - nz * uy, vy = nz * ux - nx * uz, vz = nx * uy - ny * ux;  // :87
        const double y0 = H + 0.12 + lift(px, pz);  // :88
        const double cx = px + nx * 0.08, cy = y0 + ny * 0.08, cz = pz + nz * 0.08;  // :89
        const double R = 0.75; const int seg = 8;  // :90
        for (int s = 0; s < seg; s++) {  // :91
          const double a0 = ((double)s / seg) * M_PI * 2, a1 = ((double)(s + 1) / seg) * M_PI * 2;  // :92
          auto q = [&](double a) -> V3 { return V3{cx + (ux * jsCos(a) + vx * jsSin(a)) * R, cy + (uy * jsCos(a) + vy * jsSin(a)) * R, cz + (uz * jsCos(a) + vz * jsSin(a)) * R}; };  // :93
          out.quad({V3{cx, cy, cz}, q(a0), q(a1), V3{cx, cy, cz}}, V3{nx, ny, nz}, UVQ, CA_PORTHOLE, surfaceTag("glass"));  // :94
        }
      }
    }
  }
  // the piazza's glass roof between the domes, and its mullions
  const double px0 = -hx * 0.14, px1 = hx * 0.14, pz0 = -hz * 0.42, pz1 = hz * 0.3;  // :100
  const double gy = H + 0.35;  // :101
  out.quad({V3{px0, gy, pz0}, V3{px1, gy, pz0}, V3{px1, gy, pz1}, V3{px0, gy, pz1}}, V3{0, 1, 0}, UVQ, CA_PIAZZA, surfaceTag("glass"));  // :102
  for (double x = px0; x <= px1 + 0.01; x += (px1 - px0) / 6) strut(out, V3{x, gy + 0.08, pz0}, V3{x, gy + 0.08, pz1}, 0.12, 0.12, CA_COLUMN);  // :103
  // the canopy: a wide glass-and-photovoltaic band all round, its edge on slender columns
  // (a BAND from the wall out, not a lid: the living roof is seen through the middle)
  const Ring wide = insetRing(ring, -3.5);  // :106
  const double cy = H + 0.6;  // :107
  if (wide.size() == ring.size()) {  // :108
    for (size_t i = 0; i < ring.size(); i++) {  // :109
      const size_t j = (i + 1) % ring.size();  // :110
      out.quad({V3{ring[i].x, cy, ring[i].z}, V3{wide[i].x, cy, wide[i].z}, V3{wide[j].x, cy, wide[j].z}, V3{ring[j].x, cy, ring[j].z}}, V3{0, 1, 0}, UVQ, CA_CANOPY, surfaceTag("glass"));  // :111
    }
  }
  for (size_t i = 0; i < wide.size(); i++) {  // :114
    const P2 a = wide[i], b = wide[(i + 1) % wide.size()];  // :115
    const double L = jsHypot({b.x - a.x, b.z - a.z});  // :116
    const int n = (int)jsMax(1, jsRound(L / 9));  // :117
    for (int k = 0; k < n; k++) {  // :118
      const double t = (k + 0.5) / n;  // :119
      const double x = a.x + (b.x - a.x) * t, z = a.z + (b.z - a.z) * t;  // :120
      strut(out, V3{x, 0, z}, V3{x, H + 0.55, z}, 0.25, 0.25, CA_COLUMN);  // :121
    }
  }
}

// ---------------------------------------------------------------- scratch-2.ts
// scratch-2.ts:35 oppositeEdge — the longest edge whose heading points roughly opposite front's
inline int oppositeEdge(const Ring& ring, int front) {
  const double frontHeading = edgeAt(ring, front).heading;  // :36
  int best = front;  // :37
  double bestScore = -INFINITY;  // :38
  for (int i = 0; i < (int)ring.size(); i++) {  // :39
    if (i == front) continue;  // :40
    const EdgeAt e = edgeAt(ring, i);  // :41
    double d = std::fabs(e.heading - (frontHeading + M_PI));  // :42
    while (d > M_PI) d -= M_PI * 2;  // :43
    d = std::fabs(d);  // :44
    // a longer edge closer to dead-opposite wins; length matters more than a few degrees of baked-ring noise
    const double score = e.L - d * 20;  // :46
    if (score > bestScore) { bestScore = score; best = i; }  // :47
  }
  return best;  // :49
}

// scratch-2.ts:52 waltDisneyFamilyMuseum
inline void waltDisneyFamilyMuseum(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);  // :53
  const int front = longestEdge(ring);  // :54
  const int rear = oppositeEdge(ring, front);  // :55
  FacadeSpec spec;  // :57
  Shaft sh; sh.storeys = 2; sh.windows = "arched"; sh.material = "brick";  // :59
  sh.by = {ShaftBy{On{On::num, rear}, "continuous", "glass"}};  // :63
  spec.shaft = sh;
  Bands b; b.top = "cornice";  // :68
  spec.bands = b;
  Crown cr; cr.kind = "parapet"; cr.height = 0.5;  // :69
  spec.crown = cr;
  Entrance en; en.at = "centre"; en.kind = "door"; en.steps = 2;  // :71
  spec.entrance = en;
  spec.material = "brick";  // :72
  facade(out, fit, spec);  // :57
}

// ---------------------------------------------------------------- stevenson-place.ts
constexpr Rgb SP_STONE{0.83, 0.79, 0.68}, SP_STONE_DARK{0.62, 0.58, 0.48}, SP_ROOF_DARK{0.28, 0.27, 0.26};  // stevenson-place.ts:37-39

// stevenson-place.ts:46 crenellate
inline void crenellate(MeshBuilder& out, const Ring& ring, double y0, double h, double proud, const Rgb& colour) {
  const double T_STONE = surfaceTag("terracotta");  // :40
  for (size_t i = 0; i < ring.size(); i++) {  // :47
    const P2 a = ring[i];  // :48
    const P2 b = ring[(i + 1) % ring.size()];  // :49
    const double dx = b.x - a.x;  // :50
    const double dz = b.z - a.z;  // :51
    const double L = jsHypot({dx, dz});  // :52
    if (L < 2) continue;  // :53
    const bool alongX = std::fabs(dx) >= std::fabs(dz);  // :54
    const int n = (int)jsMax(2, jsRound(L / 3.4));  // :55
    const double bw = L / n;  // :56
    // the outward normal, ccw ring: (dz, -dx)/L — merlons stand proud along it
    const double nx = dz / L;  // :58
    const double nz = -dx / L;  // :59
    for (int k = 0; k < n; k += 2) {  // :60
      const double u = (k + 0.5) * bw;  // :61
      const double cx = a.x + (dx / L) * u + nx * proud * 0.5;  // :62
      const double cz = a.z + (dz / L) * u + nz * proud * 0.5;  // :63
      if (alongX) box(out, cx, y0 + h / 2, cz, (bw * 0.62) / 2, h / 2, proud / 2, colour, T_STONE);  // :64
      else box(out, cx, y0 + h / 2, cz, proud / 2, h / 2, (bw * 0.62) / 2, colour, T_STONE);  // :65
    }
  }
}

// stevenson-place.ts:78 gableEnd
inline void gableEnd(MeshBuilder& out, double x, double z0, double z1, double y0, double h, double depth, double dirX, const Rgb& colour) {
  const double T_STONE = surfaceTag("terracotta");
  const double zm = (z0 + z1) / 2;  // :80
  out.quad({V3{x, y0, z1}, V3{x, y0, z0}, V3{x, y0 + h, zm}, V3{x, y0 + h, zm}}, V3{dirX, 0, 0}, UVQ, colour, T_STONE);  // :81
  out.quad({V3{x, y0, z0}, V3{x + dirX * depth, y0, z0}, V3{x + dirX * depth, y0 + h, zm}, V3{x, y0 + h, zm}}, V3{0, 0.75, -dirX * 0.5}, UVQ, colour, T_STONE);  // :82
  out.quad({V3{x, y0 + h, zm}, V3{x + dirX * depth, y0 + h, zm}, V3{x + dirX * depth, y0, z1}, V3{x, y0, z1}}, V3{0, 0.75, dirX * 0.5}, UVQ, colour, T_STONE);  // :83
}

// stevenson-place.ts:92 gabledRoof
inline void gabledRoof(MeshBuilder& out, const Fit& fit, double y0) {
  const double T_STONE = surfaceTag("terracotta");
  const double rx = fit.hx * 0.86;  // :93
  const double hz = fit.hz * 0.9;  // :94
  const double rise = hz * 0.62;  // :95
  const double ridgeY = y0 + rise;  // :96
  auto slope = [&](double z0, double nz) {  // :97
    out.quad({V3{-rx, y0, z0}, V3{rx, y0, z0}, V3{rx, ridgeY, 0}, V3{-rx, ridgeY, 0}}, V3{0, 0.7, nz * 0.7}, UVQ, SP_ROOF_DARK, T_STONE);  // :98
  };
  slope(-hz, -1);  // :100
  slope(hz, 1);  // :101
  gableEnd(out, -rx, -hz, hz, y0, rise, rx * 0.22, -1, SP_STONE_DARK);  // :102
  gableEnd(out, rx, -hz, hz, y0, rise, rx * 0.22, 1, SP_STONE_DARK);  // :103
  // a squat ridge cap, so the two slopes read as met rather than as a knife edge
  box(out, 0, ridgeY, 0, rx, 0.35, 0.35, SP_STONE_DARK, T_STONE);  // :105
}

// stevenson-place.ts:116 frontPediment
inline void frontPediment(MeshBuilder& out, const Ring& ring, double y0) {
  const double T_STONE = surfaceTag("terracotta");
  const int i = longestEdge(ring);  // :117
  const P2 a = ring[i];  // :118
  const P2 b = ring[(i + 1) % ring.size()];  // :119
  const double L = jsHypot({b.x - a.x, b.z - a.z});  // :120
  const double tx = (b.x - a.x) / L;  // :121
  const double tz = (b.z - a.z) / L;  // :122
  const double nx = tz;  // :123
  const double nz = -tx;  // :124
  const double w = L * 0.11;  // :125
  const double depth = w * 0.55;  // :126
  const double rise = w * 0.55;  // :127
  const double um = L / 2;  // :128
  auto P = [&](double u, double y, double o) -> V3 { return V3{a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };  // :129
  out.quad({P(um - w, y0, depth), P(um + w, y0, depth), P(um, y0 + rise, depth), P(um, y0 + rise, depth)}, V3{nx, 0, nz}, UVQ, SP_STONE, T_STONE);  // :130
  out.quad({P(um - w, y0, 0), P(um - w, y0, depth), P(um, y0 + rise, depth), P(um, y0 + rise, 0)}, V3{nx * 0.5, 0.85, nz * 0.5}, UVQ, SP_STONE, T_STONE);  // :131
  out.quad({P(um, y0 + rise, 0), P(um, y0 + rise, depth), P(um + w, y0, depth), P(um + w, y0, 0)}, V3{nx * 0.5, 0.85, nz * 0.5}, UVQ, SP_STONE, T_STONE);  // :132
}

// stevenson-place.ts:135 e12_stevensonPlace_149840694
inline void e12_stevensonPlace_149840694(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 60 && fit.height < 150 ? fit.height : 103;  // :136
  FacadeSpec spec;  // :137
  Ground g; g.kind = "plain"; g.storeys = 1; g.material = "limestone"; spec.ground = g;  // :138
  Shaft sh; sh.storeys = 24; sh.windows = "small"; sh.material = "limestone"; spec.shaft = sh;  // :139
  Top tp; tp.kind = "attic"; tp.storeys = 2; tp.material = "limestone"; spec.top = tp;  // :140
  Bands b; b.aboveGround = "string"; b.belowTop = "cornice"; spec.bands = b;  // :141
  Crown cr; cr.kind = "flat"; spec.crown = cr;  // :142
  Entrance en; en.at = "centre"; en.kind = "door"; en.steps = 1; spec.entrance = en;  // :144
  spec.material = "limestone";  // :145
  facade(out, fit, spec);  // :137
  const Ring ring = towerRing(fit);  // :147
  crenellate(out, ring, H, fit.hx * 0.09, fit.hx * 0.045, SP_STONE_DARK);  // :148
  // the pediment sits a storey below the parapet, on the plain wall, so the crenellation above it does not
  // swallow it into the same silhouette
  frontPediment(out, ring, H - fit.hx * 0.16);  // :151
  gabledRoof(out, fit, H + fit.hx * 0.09);  // :152
}

// Builds one row by its key; false when the key is not one of the rows here.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "shellBuildingTower") { shellBuildingTower(out, fit); return true; }  // shell-building.ts:74
  if (key == "shellBuildingWing") { shellBuildingWing(out, fit); return true; }
  if (key == "parkingGarage") { parkingGarage(out, fit); return true; }  // dogpatch-corner.ts:73
  if (key == "dogpatchCopperColumns") { dogpatch(out, fit, DpSpec{20, true, true}); return true; }  // :75
  if (key == "dogpatchCopperBoxes") { dogpatch(out, fit, DpSpec{17, false, true}); return true; }  // :76
  if (key == "dogpatchGrey") { dogpatch(out, fit, DpSpec{14, false, false}); return true; }  // :77
  if (key == "womensBuilding") { womensBuilding(out, fit); return true; }
  if (key == "californiaAcademyOfSciences") { calAcademy(out, fit); return true; }  // parks.ts:160
  if (key == "waltDisneyFamilyMuseum") { waltDisneyFamilyMuseum(out, fit); return true; }
  if (key == "e12_stevensonPlace_149840694") { e12_stevensonPlace_149840694(out, fit); return true; }
  return false;
}

inline bool has(const std::string& key) {
  for (const char* k : {"shellBuildingTower", "shellBuildingWing", "parkingGarage", "dogpatchCopperColumns", "dogpatchCopperBoxes", "dogpatchGrey", "womensBuilding", "californiaAcademyOfSciences", "waltDisneyFamilyMuseum", "e12_stevensonPlace_149840694"}) if (key == k) return true;
  return false;
}

}  // namespace sf_small_b4_ts
}  // namespace geo
