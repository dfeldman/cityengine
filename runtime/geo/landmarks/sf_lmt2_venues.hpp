// lmT2: sf/libraries.ts, sf/castro-theatre.ts, sf/chinatown-gate.ts, sf/pickwick.ts. Line-by-line; `// file.ts:N` tags.
#pragma once
#include <functional>
#include <optional>
#include <string>
#include "sf_lmt2_common.hpp"
#include "signage.hpp"

namespace geo {
namespace lmt2 {

inline TowerFace tface(FaceKind k, const Rgb& wall, const std::string& material) { TowerFace f; f.kind = k; f.wall = wall; f.material = material; return f; }
inline TowerFace pface(const Rgb& wall, const Rgb& glass, double pitch, double floor, double solid, const std::string& material, bool arched = false) {
  TowerFace f; f.kind = FaceKind::punched; f.wall = wall; f.glass = glass; f.pitch = pitch; f.floor = floor; f.solid = solid; f.material = material; f.arched = arched; return f;
}
inline Tier tier(double to, const TowerFace& f) { Tier t; t.to = to; t.face = f; return t; }

// ---- libraries.ts ----
struct Branch { Rgb wall, trim; std::string material; bool arched; double base, H; bool flat; };
inline const Rgb LIB_TILE = {0.42, 0.21, 0.16};  // libraries.ts:10

// libraries.ts:12
inline void carnegieBranch(MeshBuilder& out, const Fit& fit, const Branch& b) {
  const double H = b.H;
  TowerSpec sp;
  sp.height = H;
  { BaseSpec bs; bs.height = b.base; bs.face = pface(b.wall, Rgb{0.18, 0.18, 0.2}, 3.2, b.base, 0.7, b.material); sp.base = bs; }
  { Tier t = tier(H, pface(b.wall, Rgb{0.2, 0.22, 0.24}, 3.4, H - b.base, 0.42, b.material, b.arched)); t.cornice = TierCornice{0.6, 0.7, b.trim}; sp.tiers.push_back(t); }
  sp.roof = b.flat ? Rgb{0.4, 0.4, 0.38} : LIB_TILE;
  { Crown c;
    if (b.flat) { c.kind = "parapet"; c.height = 0.6; c.colour = Rgb{0.3, 0.32, 0.3}; }
    else { c.kind = "hip"; c.height = 3; c.inset = 0.3; c.colour = LIB_TILE; c.material = "tile"; }
    sp.crown = c; }
  tower(out, fit, sp);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring));
  auto at = [&](double u, double o, double& x, double& z) { x = e.mid.x + e.tx * u + e.nx * o; z = e.mid.z + e.tz * u + e.nz * o; };
  const double st = surfaceTag(b.material == "brick" ? "ashlar" : b.material);
  double x, z;
  at(0, 0.25, x, z);
  boxAlong(out, x, b.base + 1.6, z, 1.7, 1.9, 0.25, e.heading, b.trim, st);
  at(0, 0.52, x, z);
  boxAlong(out, x, b.base + 1.1, z, 0.95, 1.4, 0.04, e.heading, Rgb{0.28, 0.2, 0.14}, 0);
  for (int k = 0; k < 4; k++) {
    at(0, 0.5 + 0.45 * (4 - k), x, z);
    boxAlong(out, x, (b.base * (k + 1)) / 4 / 2, z, 2.2, (b.base * (k + 1)) / 4 / 2, 0.23, e.heading, b.trim, st);
  }
  for (int k = 0; k < 4; k++) {
    at(0, 0.3, x, z);
    boxAlong(out, x, b.base + 3.65 + k * 0.22, z, 1.9 - k * 0.45, 0.11, 0.3, e.heading, b.trim, st);
  }
}

// libraries.ts:50
inline void potreroBranchLibrary(MeshBuilder& out, const Fit& fit) {
  const double H = 10;
  const Rgb WHITE = {0.92, 0.92, 0.9}, WOOD = {0.52, 0.27, 0.17}, MULLION = {0.16, 0.17, 0.18}, GLASS = {0.34, 0.46, 0.5};
  TowerSpec sp;
  sp.height = H;
  sp.tiers.push_back(tier(H, tface(FaceKind::blank, WHITE, "stucco")));
  sp.roof = Rgb{0.6, 0.6, 0.6};
  { Crown c; c.kind = "parapet"; c.height = 0.6; c.colour = WHITE; c.material = "stucco"; sp.crown = c; }
  tower(out, fit, sp);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring, 180));
  auto on = [&](double u, double y, double o, double w, double h, double d, const Rgb& c, double tag) {
    boxAlong(out, e.mid.x + e.tx * u + e.nx * o, y, e.mid.z + e.tz * u + e.nz * o, w / 2, h / 2, d / 2, e.heading, c, tag);
  };
  const double glass = surfaceTag("glass"), metal = surfaceTag("metal"), wood = surfaceTag("clapboard");
  const double gw = e.L - 2.4;
  on(0, 4.6, 0.04, gw, 7.6, 0.06, GLASS, glass);
  for (int k = 0; k <= 6; k++) on(-gw / 2 + (k * gw) / 6, 4.6, 0.1, 0.12, 7.6, 0.1, MULLION, metal);
  for (const double y : {1.0, 3.3, 5.6, 8.3}) on(0, y, 0.1, gw, 0.12, 0.1, MULLION, metal);
  on(0, H - 0.6, 0.35, e.L, 1.2, 0.7, WHITE, surfaceTag("stucco"));
  for (const double s : {-1.0, 1.0}) on(s * (e.L / 2 - 0.6), H / 2, 0.35, 1.2, H, 0.7, WHITE, surfaceTag("stucco"));
  on(0, H - 0.05, 1.4, e.L + 0.6, 0.5, 2.8, WOOD, wood);
  on(e.L * 0.22, 3.6, 1.3, e.L * 0.42, 0.35, 2.6, WOOD, wood);
}

// ---- castro-theatre.ts ----
// castro-theatre.ts:11
inline void castroTheatre(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM = {0.88, 0.85, 0.77}, RED = {0.66, 0.13, 0.12};
  const double H = (fit.height > 15 && fit.height < 35) ? fit.height : 20;
  Fit f2 = fit; f2.height = H;
  TowerSpec sp;
  sp.height = H;
  { BaseSpec bs; bs.height = 5; TowerFace f; f.kind = FaceKind::curtain; f.material = "stucco"; f.wall = Rgb{0.42, 0.12, 0.13}; f.glass = Rgb{0.2, 0.15, 0.15}; f.pitch = 3; f.floor = 5; bs.face = f; sp.base = bs; }
  sp.tiers.push_back(tier(H, tface(FaceKind::blank, CREAM, "stucco")));
  sp.roof = Rgb{0.5, 0.48, 0.45};
  tower(out, f2, sp);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring));
  const double st = surfaceTag("stucco");
  auto on = [&](double u, double y, double o, double w, double h, double d, const Rgb& c, double tag) {
    boxAlong(out, e.mid.x + e.tx * u + e.nx * o, y, e.mid.z + e.tz * u + e.nz * o, w / 2, h / 2, d / 2, e.heading, c, tag);
  };
  const double W = jsMin(e.L * 0.6, 16);
  on(0, (5 + H) / 2, 0.4, W, H - 5, 0.8, CREAM, st);
  for (int k = 0; k < 6; k++) {
    const double t = k / 6.0;
    on(0, H + 0.6 + k * 0.9, 0.4, W * (1 - t * 0.75), 0.9, 0.8, CREAM, st);
  }
  on(0, H + 6.3, 0.45, 1.4, 1.2, 0.7, CREAM, st);
  on(0, 11.5, 0.85, W * 0.36, 11, 0.1, Rgb{0.32, 0.36, 0.4}, surfaceTag("glass"));
  for (int k = 0; k < 4; k++) on(0, 17 + k * 0.5, 0.86, W * 0.36 * (1 - (k + 1) * 0.2), 0.5, 0.12, CREAM, st);
  for (const double s : {-1.0, 1.0}) on(s * W * 0.22, 11.5, 0.9, 0.6, 12, 0.3, Rgb{0.8, 0.77, 0.68}, st);
  for (const double s : {-1.0, 1.0}) for (double y = 6; y < H; y += 1.6) on(s * W * 0.38, y, 0.85, 1.6, 0.6, 0.2, Rgb{0.8, 0.76, 0.66}, st);
  on(0, 5.8, 1.6, W * 0.85, 1.6, 2.4, RED, surfaceTag("metal"));
  on(0, 5.8, 2.82, W * 0.8, 1.1, 0.04, Rgb{0.95, 0.94, 0.9}, 0);
  const double bu = -W * 0.42;
  const double by = 15, bh = 13;
  const double bx = e.mid.x + e.tx * bu + e.nx * 2.4, bz = e.mid.z + e.tz * bu + e.nz * 2.4;
  boxAlong(out, bx, by, bz, 0.25, bh / 2, 1.6, e.heading, RED, surfaceTag("metal"));
  boxAlong(out, bx, by + bh / 2 + 0.6, bz, 0.22, 0.6, 1.0, e.heading, Rgb{0.1, 0.45, 0.6}, surfaceTag("metal"));
  for (double s : {-1.0, 1.0}) {  // castro-theatre.ts:59
    const double hd = e.heading + (s * M_PI) / 2;
    const double fx = bx + jsSin(hd) * 0.27, fz = bz + jsCos(hd) * 0.27;
    SignTextOpts o; o.lit = true; o.vertical = true; o.heading = hd;
    signText(out, "CASTRO", fx, by, fz, 1.55, Rgb{0.98, 0.95, 0.88}, o);
  }
}

// castro-theatre.ts:56
inline void vogueTheatre(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM = {0.86, 0.83, 0.74}, BROWN = {0.36, 0.25, 0.2};
  TowerSpec sp;
  sp.height = 9;
  sp.tiers.push_back(tier(9, tface(FaceKind::blank, CREAM, "stucco")));
  sp.roof = Rgb{0.5, 0.48, 0.45};
  tower(out, fit, sp);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring));
  const double st = surfaceTag("stucco");
  auto on = [&](double u, double y, double o, double w, double h, double d, const Rgb& c, double tag) {
    boxAlong(out, e.mid.x + e.tx * u + e.nx * o, y, e.mid.z + e.tz * u + e.nz * o, w / 2, h / 2, d / 2, e.heading, c, tag);
  };
  const double piers[4][2] = {{-4.5, 11}, {-1.5, 12.5}, {1.5, 12.5}, {4.5, 11}};
  for (const auto& p : piers) on(p[0], p[1] / 2, 0.3, 1.2, p[1], 0.6, CREAM, st);
  on(0, 1.6, 0.05, 6, 3.2, 0.1, Rgb{0.18, 0.17, 0.17}, 0);
  on(0, 3.9, 1.6, 8, 0.6, 3.2, Rgb{0.6, 0.55, 0.48}, st);
  on(0, 5.4, 0.7, 6, 1.6, 0.4, Rgb{0.92, 0.9, 0.84}, surfaceTag("metal"));
  const double bx = e.mid.x + e.nx * 1.4, bz = e.mid.z + e.nz * 1.4;
  boxAlong(out, bx, 10, bz, 0.25, 4, 1.0, e.heading, BROWN, surfaceTag("metal"));
  for (double s : {-1.0, 1.0}) {
    const double hd = e.heading + (s * M_PI) / 2;
    SignTextOpts o; o.lit = true; o.vertical = true; o.heading = hd;
    signText(out, "VOGUE", bx + jsSin(hd) * 0.27, 10, bz + jsCos(hd) * 0.27, 1.3, Rgb{0.95, 0.9, 0.75}, o);
  }
}

// castro-theatre.ts:84
inline void curranTheatre(MeshBuilder& out, const Fit& fit) {
  const Rgb BUFF = {0.78, 0.66, 0.5}, STONE = {0.88, 0.84, 0.75};
  TowerSpec sp;
  sp.height = 21;
  { BaseSpec bs; bs.height = 5; bs.face = pface(STONE, Rgb{0.15, 0.14, 0.14}, 4, 5, 0.5, "ashlar"); sp.base = bs; }
  { Tier t = tier(21, pface(BUFF, Rgb{0.2, 0.2, 0.22}, 5.5, 13, 0.6, "brick", true)); t.cornice = TierCornice{0.8, 0.8, STONE}; sp.tiers.push_back(t); }
  sp.roof = Rgb{0.5, 0.48, 0.45};
  tower(out, fit, sp);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring));
  auto on = [&](double u, double y, double o, double w, double h, double d, const Rgb& c, double tag) {
    boxAlong(out, e.mid.x + e.tx * u + e.nx * o, y, e.mid.z + e.tz * u + e.nz * o, w / 2, h / 2, d / 2, e.heading, c, tag);
  };
  on(0, 4.6, 1.4, e.L * 0.7, 1.2, 2.8, Rgb{0.15, 0.14, 0.14}, surfaceTag("metal"));
  const double u = e.L * 0.3, bx = e.mid.x + e.tx * u + e.nx * 1.3, bz = e.mid.z + e.tz * u + e.nz * 1.3;
  boxAlong(out, bx, 13, bz, 0.25, 5.5, 1.0, e.heading, Rgb{0.9, 0.72, 0.74}, surfaceTag("metal"));
  for (double s : {-1.0, 1.0}) {
    const double hd = e.heading + (s * M_PI) / 2;
    SignTextOpts o; o.lit = false; o.vertical = true; o.heading = hd;
    signText(out, "CURRAN", bx + jsSin(hd) * 0.27, 13, bz + jsCos(hd) * 0.27, 1.5, Rgb{0.38, 0.18, 0.25}, o);
  }
}

// ---- chinatown-gate.ts ----
inline const Rgb CG_STONE = {0.78, 0.76, 0.72}, CG_TILE = {0.18, 0.46, 0.32}, CG_TILE_DARK = {0.12, 0.34, 0.24};
inline const Rgb CG_RED = {0.62, 0.12, 0.1}, CG_GOLD = {0.86, 0.68, 0.24}, CG_BLUE = {0.16, 0.3, 0.52};
inline const std::array<V2, 4> CG_UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// chinatown-gate.ts:14
inline void hipRoof(MeshBuilder& out, double cx, double y, double cz, double hx, double hz, double rise, double tag) {
  const double rx = jsMax(0.3, hx - hz * 0.9);
  const double top = y + rise;
  for (const double s : {-1.0, 1.0}) {
    out.quad(s > 0 ? std::array<V3, 4>{{{cx + hx, y, cz + hz}, {cx - hx, y, cz + hz}, {cx - rx, top, cz}, {cx + rx, top, cz}}}
                   : std::array<V3, 4>{{{cx - hx, y, cz - hz}, {cx + hx, y, cz - hz}, {cx + rx, top, cz}, {cx - rx, top, cz}}},
             {0, hz, s * rise}, CG_UV, CG_TILE, tag);
    out.quad(s > 0 ? std::array<V3, 4>{{{cx + hx, y, cz - hz}, {cx + hx, y, cz + hz}, {cx + rx, top, cz}, {cx + rx, top, cz}}}
                   : std::array<V3, 4>{{{cx - hx, y, cz + hz}, {cx - hx, y, cz - hz}, {cx - rx, top, cz}, {cx - rx, top, cz}}},
             {s * rise, hx - rx, 0}, CG_UV, CG_TILE, tag);
    out.quad({{{cx - hx, y - 0.02, cz + s * hz}, {cx + hx, y - 0.02, cz + s * hz}, {cx + hx * 0.85, y - 0.02, cz + s * hz * 0.5}, {cx - hx * 0.85, y - 0.02, cz + s * hz * 0.5}}},
             {0, -1, 0}, CG_UV, CG_TILE_DARK, tag);
  }
  box(out, cx, top + 0.15, cz, rx + 0.2, 0.15, 0.18, CG_TILE_DARK, tag);
  for (const double s : {-1.0, 1.0}) {
    box(out, cx + s * (rx + 0.1), top + 0.55, cz, 0.18, 0.45, 0.14, CG_GOLD, 0);
    box(out, cx + s * (rx * 0.55), top + 0.38, cz, rx * 0.4, 0.12, 0.1, CG_TILE, 0);
  }
  box(out, cx, top + 0.5, cz, 0.22, 0.22, 0.22, CG_GOLD, 0);
  for (const double sx : {-1.0, 1.0}) for (const double sz : {-1.0, 1.0}) box(out, cx + sx * (hx + 0.1), y + 0.25, cz + sz * (hz + 0.1), 0.25, 0.2, 0.25, CG_TILE, tag);
}

// chinatown-gate.ts:41
inline void brackets(MeshBuilder& out, double cx, double y, double cz, double hx, double hz) {
  box(out, cx, y - 0.25, cz, hx, 0.25, hz, CG_RED, 0);
  box(out, cx, y - 0.62, cz, hx * 0.96, 0.12, hz + 0.02, CG_BLUE, 0);
  for (int k = -4; k <= 4; k++) box(out, cx + (k / 4.0) * hx * 0.9, y - 0.62, cz, 0.12, 0.13, hz + 0.05, CG_GOLD, 0);
}

// chinatown-gate.ts:47
inline void dragonGate(MeshBuilder& out, const Fit&) {
  const double stone = surfaceTag("ashlar");
  const double tile = surfaceTag("tile");
  const double D = 1.3;
  const double piers[4] = {-8.2, -4.4, 4.4, 8.2};
  for (const double x : piers) {
    const double w = std::fabs(x) < 5 ? 0.75 : 0.6;
    box(out, x, 3.4, 0, w, 3.4, D, CG_STONE, stone);
    box(out, x, 0.3, 0, w + 0.15, 0.3, D + 0.15, CG_STONE, stone);
  }
  for (const double s : {-1.0, 1.0}) {
    const double cx = s * 6.3;
    box(out, cx, 5.0, 0, 2.1, 0.3, D * 0.7, CG_RED, 0);
    brackets(out, cx, 6.0, 0, 2.1, D * 0.8);
    box(out, cx, 6.1, 0, 2.2, 0.12, D * 0.85, CG_RED, 0);
    hipRoof(out, cx, 6.2, 0, 2.7, 1.9, 1.3, tile);
  }
  box(out, 0, 6.2, 0, 4.6, 0.35, D * 0.75, CG_RED, 0);
  box(out, 0, 7.2, 0, 1.8, 0.6, D * 0.8, CG_BLUE, 0);
  box(out, 0, 7.2, 0, 1.95, 0.7, D * 0.75, CG_GOLD, 0);
  brackets(out, 0, 8.3, 0, 4.6, D * 0.85);
  box(out, 0, 8.4, 0, 4.7, 0.12, D * 0.9, CG_RED, 0);
  hipRoof(out, 0, 8.5, 0, 5.6, 2.3, 1.0, tile);
  box(out, 0, 9.9, 0, 3.4, 0.5, D * 0.55, CG_RED, 0);
  brackets(out, 0, 10.6, 0, 3.4, D * 0.6);
  hipRoof(out, 0, 10.65, 0, 4.4, 2.0, 1.4, tile);
}

// chinatown-gate.ts:78
inline void hydeTurnaround(MeshBuilder& out, const Fit& fit) {
  const double R = jsMin(fit.hx, fit.hz);
  const Rgb PAVE = {0.56, 0.38, 0.3}, KERB = {0.66, 0.64, 0.6}, STEEL = {0.24, 0.26, 0.24};
  const int N = 28;
  for (int i = 0; i < N; i++) {
    const double a0 = ((double)i / N) * M_PI * 2, a1 = ((double)(i + 1) / N) * M_PI * 2;
    auto p = [&](double a, double r, double y) -> V3 { return {jsSin(a) * r, y, jsCos(a) * r}; };
    out.quad({{p(a0, 0, 0.06), p(a1, 0, 0.06), p(a1, R, 0.06), p(a0, R, 0.06)}}, {0, 1, 0}, CG_UV, PAVE, surfaceTag("brick"));
    out.quad({{p(a0, R, 0.06), p(a1, R, 0.06), p(a1, R + 0.3, 0.12), p(a0, R + 0.3, 0.12)}}, {0, 1, 0}, CG_UV, KERB, 0);
  }
  for (int k = 0; k <= 8; k++) box(out, -R + 1.2, 0.5, -R * 0.6 + (k * R * 1.2) / 8, 0.04, 0.5, 0.04, STEEL, 0);
  box(out, -R + 1.2, 1.0, 0, 0.04, 0.03, R * 0.6, STEEL, 0);
  for (const double z : {-R * 0.45, R * 0.45}) {
    box(out, R - 1.3, 0.45, z, 0.25, 0.04, 0.9, Rgb{0.36, 0.28, 0.2}, 0);
    box(out, R - 1.05, 0.75, z, 0.04, 0.3, 0.9, Rgb{0.36, 0.28, 0.2}, 0);
  }
}

// chinatown-gate.ts:101
inline void hydeApproach(MeshBuilder& out, const Fit& fit) {
  const double L = fit.hx, W = jsMin(fit.hz, 4.5);
  const int N = (int)jsMax(4, jsRound(L / 3));
  for (int i = 0; i < N; i++) {
    const double x0 = -L + (i * 2 * L) / N, x1 = -L + ((i + 1) * 2 * L) / N;
    out.quad({{{x0, 0.06, W}, {x1, 0.06, W}, {x1, 0.06, -W}, {x0, 0.06, -W}}}, {0, 1, 0}, CG_UV, Rgb{0.56, 0.38, 0.3}, surfaceTag("brick"));
    for (const double s : {-1.0, 1.0}) out.quad({{{x0, 0.06, s * W}, {x1, 0.06, s * W}, {x1, 0.14, s * (W + 0.35)}, {x0, 0.14, s * (W + 0.35)}}}, {0, 1, 0}, CG_UV, Rgb{0.66, 0.64, 0.6}, 0);
  }
}

// ---- pickwick.ts ----
inline const Rgb PW_BRICK = {0.42, 0.2, 0.15}, PW_STONE = {0.72, 0.6, 0.45}, PW_GLASS = {0.18, 0.2, 0.22};
// pickwick.ts:11
inline void pwBody(MeshBuilder& out, const Fit& fit, double H) {
  TowerSpec sp;
  sp.height = H;
  { BaseSpec bs; bs.height = 5.5; bs.face = pface(PW_STONE, PW_GLASS, 3.6, 5.5, 0.35, "ashlar", true); sp.base = bs; }
  { Tier t = tier(H, pface(PW_BRICK, PW_GLASS, 2.2, 3.4, 0.5, "brick")); t.cornice = TierCornice{0.4, 0.8, PW_STONE}; sp.tiers.push_back(t); }
  sp.roof = Rgb{0.4, 0.38, 0.36};
  { Crown c; c.kind = "parapet"; c.height = 0.9; c.colour = PW_BRICK; c.material = "brick"; sp.crown = c; }
  tower(out, fit, sp);
}
// pickwick.ts:23
inline void pickwickHotel(MeshBuilder& out, const Fit& fit) {
  const double H = (fit.height > 30 && fit.height < 50) ? fit.height : 40;
  pwBody(out, fit, H);
  const Ring ring = towerRing(fit);
  size_t best = 0;
  for (size_t i = 1; i < ring.size(); i++) if (ring[i].x - ring[i].z > ring[best].x - ring[best].z) best = i;
  const EdgeAt e = edgeAt(ring, (int)((best + ring.size() - 1) % ring.size()));
  const P2 c = ring[best];
  boxAlong(out, c.x, H - 9, c.z, 0.2, 9, 0.2, e.heading, Rgb{0.3, 0.3, 0.3}, surfaceTag("metal"));
  BladeOpts bo; bo.body = Rgb{0.95, 0.93, 0.88}; bo.letters = Rgb{0.85, 0.12, 0.1}; bo.width = 1.8; bo.out = 1.6; bo.heading = e.heading + M_PI / 4;
  bladeSign(out, c.x, H - 2, c.z, 22, "PICKWICK HOTEL", bo);
}
// pickwick.ts:36
inline void pickwickCourt(MeshBuilder& out, const Fit& fit) { pwBody(out, fit, (fit.height > 30 && fit.height < 50) ? fit.height : 40); }
// pickwick.ts:40
inline void japantownYagura(MeshBuilder& out, const Fit&) {
  const Rgb WOOD = {0.3, 0.22, 0.16}, BOX = {0.48, 0.24, 0.18}, ROOF = {0.24, 0.22, 0.2};
  const double wood = surfaceTag("clapboard");
  const double L = 1.5, H = 9;
  const double corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (const auto& c : corners) box(out, c[0] * L, H / 2, c[1] * L, 0.16, H / 2, 0.16, WOOD, wood);
  const double sides[4][4] = {{-1, -1, 1, -1}, {1, -1, 1, 1}, {1, 1, -1, 1}, {-1, 1, -1, -1}};
  for (const auto& s : sides) {
    const double ax = s[0], az = s[1], bx = s[2], bz = s[3];
    for (const double y : {2.0, 5.5}) {
      strut(out, V3{ax * L, y, az * L}, V3{bx * L, y + 3, bz * L}, 0.08, 0.08, WOOD, wood);
      strut(out, V3{bx * L, y, bz * L}, V3{ax * L, y + 3, az * L}, 0.08, 0.08, WOOD, wood);
    }
    for (const double y : {2.0, 5.5, H}) strut(out, V3{ax * L, y, az * L}, V3{bx * L, y, bz * L}, 0.1, 0.1, WOOD, wood);
  }
  const double B = 1.6;
  box(out, 0, H + 1.4, 0, B, 1.4, B, BOX, wood);
  roof(out, -B - 0.5, B + 0.5, -B - 0.5, B + 0.5, H + 2.8, 1.2, B + 0.5, B + 0.5, ROOF);
  const double faces[4][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};
  for (const auto& f : faces) {
    ClockOpts co; co.dial = Rgb{0.95, 0.94, 0.9}; co.rim = Rgb{0.2, 0.18, 0.16};
    clockFace(out, f[0] * (B + 0.02), H + 1.4, f[1] * (B + 0.02), f[0], f[1], 1.05, co);
  }
}

// ---- dispatch ----
inline bool buildVenues(const std::string& key, MeshBuilder& out, const Fit& fit) {
  // libraries.ts:62
  if (key == "potreroBranchLibrary") { potreroBranchLibrary(out, fit); return true; }
  if (key == "missionBranchLibrary") { carnegieBranch(out, fit, {{0.78, 0.68, 0.62}, {0.82, 0.74, 0.66}, "terracotta", true, 4.2, 13, false}); return true; }
  if (key == "noeValleyBranchLibrary") { carnegieBranch(out, fit, {{0.78, 0.7, 0.56}, {0.82, 0.77, 0.66}, "brick", false, 3.4, 10, false}); return true; }
  if (key == "parkBranchLibrary") { carnegieBranch(out, fit, {{0.66, 0.54, 0.4}, {0.86, 0.82, 0.72}, "brick", false, 3.2, 11, true}); return true; }
  if (key == "sunsetBranchLibrary") { carnegieBranch(out, fit, {{0.56, 0.28, 0.22}, {0.82, 0.78, 0.7}, "brick", true, 2.4, 11, false}); return true; }
  if (key == "castroTheatre") { castroTheatre(out, fit); return true; }
  if (key == "vogueTheatre") { vogueTheatre(out, fit); return true; }
  if (key == "curranTheatre") { curranTheatre(out, fit); return true; }
  if (key == "dragonGate") { dragonGate(out, fit); return true; }
  if (key == "hydeTurnaround") { hydeTurnaround(out, fit); return true; }
  if (key == "hydeApproach") { hydeApproach(out, fit); return true; }
  if (key == "pickwickHotel") { pickwickHotel(out, fit); return true; }
  if (key == "pickwickCourt") { pickwickCourt(out, fit); return true; }
  if (key == "japantownYagura") { japantownYagura(out, fit); return true; }
  return false;
}
inline bool hasVenues(const std::string& key) {
  static const char* K[] = {"potreroBranchLibrary", "missionBranchLibrary", "noeValleyBranchLibrary", "parkBranchLibrary", "sunsetBranchLibrary", "castroTheatre", "vogueTheatre", "curranTheatre", "dragonGate", "hydeTurnaround", "hydeApproach", "pickwickHotel", "pickwickCourt", "japantownYagura"};
  for (const char* k : K) if (key == k) return true;
  return false;
}

}  // namespace lmt2
}  // namespace geo
