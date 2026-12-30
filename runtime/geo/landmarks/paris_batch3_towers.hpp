// landmarks/paris/batch3/towers.ts — batch 3's towers, line-by-line. `// batch3/towers.ts:N` tags on every block.
// The 14 ready rows: orguesBloc, tourTotem, superItalie, fdsRibbed/fdsBanded/fdsBalcon/fdsBronze/fdsCristal (Front de Seine),
// olympiadesBar, tripode, maineMontparnasse, fdsChimney, fdsHachette, fdsParisien. File-local names live in geo::batch3_towers_ts.
// Side channels: none of these builders calls sign()/clocks/water, so there are no no-ops here.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "paris_palaces_showfront.hpp"
#include "../js_trig.hpp"

namespace geo {

namespace batch3_towers_ts {  // towers.ts file-local names
// towers.ts:15
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
// towers.ts:16
inline double hash(double a, double b) {
  const double v = jsSin(a * 12.9898 + b * 78.233) * 43758.5453;
  return v - std::floor(v);
}
// towers.ts:146 — band(wall, glass, solid = 0.5, floor = 3.05)
inline TowerFace band(const std::string& wall, const std::string& glass, double solid = 0.5, double floor = 3.05) {
  TowerFace f;
  f.kind = FaceKind::bands; f.wall = hex(wall); f.glass = hex(glass); f.solid = solid; f.floor = floor; f.material = "concrete";
  return f;
}
// towers.ts:147 — fins(wall, glass, pitch = 2.7, solid = 0.42, depth = 0.45, floor = 2.9)
inline TowerFace fins(const std::string& wall, const std::string& glass, double pitch = 2.7, double solid = 0.42, double depth = 0.45, double floor = 2.9) {
  TowerFace f;
  f.kind = FaceKind::fins; f.wall = hex(wall); f.glass = hex(glass); f.pitch = pitch; f.solid = solid; f.depth = depth; f.floor = floor; f.material = "concrete";
  return f;
}
// towers.ts:148 — raised(spec) = (out, fit) => tower(out, fit, spec)
inline void raised(MeshBuilder& out, const Fit& fit, const TowerSpec& spec) { tower(out, fit, spec); }
// a one-tier spec's tier list (tiers: [{ to: 1, face }])
inline std::vector<Tier> tier1(const TowerFace& f) {
  Tier t; t.to = 1; t.face = f;
  return {t};
}
// the parapet crown of towers.ts (kind 'parapet', height, colour; no material)
inline Crown parapet(double height, const std::string& colour) {
  Crown c; c.kind = "parapet"; c.height = height; c.colour = hex(colour);
  return c;
}
}  // namespace batch3_towers_ts

namespace batch3_towers {
using namespace batch3_towers_ts;

// tunables (towers.ts:26-27)
inline const std::string ORGUES_TOWER_COLOUR = "#e6e0d2", ORGUES_BLOC_COLOUR = "#d6cfbf";
inline constexpr double ORGUES_PIPE_W = 3.6;
inline const std::string ORGUES_BEIGE = "#cdb898";
inline constexpr double ORGUES_BEIGE_SHARE = 0.25;

struct OrgansOpts { double steps = 0; std::optional<double> floor; bool low = false; std::optional<std::string> colour; };

// towers.ts:28 — organ(out, fit, o)
inline void organ(MeshBuilder& out, const Fit& fit, const OrgansOpts& o) {
  const Ring ring = towerRing(fit);
  const double H = fit.height;
  const double floor = o.floor ? *o.floor : 3.05;
  const Rgb C = hex(o.colour ? *o.colour : ORGUES_BLOC_COLOUR);
  const Rgb GLASS = hex("#232a30");
  const Rgb DK = shade(C, 0.72);
  const Ring core = insetRing(ring, 1.2);
  const double coreTop = H - (o.low ? 1.5 : 3) * floor;
  TowerFace dark; dark.kind = FaceKind::blank; dark.wall = DK; dark.material = "concrete";
  faceBand(out, core, 0, coreTop, dark);
  capPolygon(out, core, coreTop, shade(C, 0.62), 0);
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x / ring.size(); cz += p.z / ring.size(); }
  double R = 0;
  for (const P2& p : ring) R = std::max(R, std::hypot(p.x - cx, p.z - cz));
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 1.2) continue;
    const double nD = std::floor(e.L / ORGUES_PIPE_W + 0.5);
    const int n = (int)std::max(1.0, nD);
    const double w = e.L / n;
    for (int k = 0; k < n; k++) {
      const double u = (k + 0.5) * w;
      const double x = e.a.x + e.tx * u, z = e.a.z + e.tz * u;
      // (far from the middle stops soonest: the crown stairs in; and a little at random, as the flats do)
      const double far = std::hypot(x - cx, z - cz) / R;
      const double drop = std::floor(hash(x, z) * (o.steps * 0.5) + far * far * o.steps * 0.75 + 0.5);
      const double top = H - drop * floor;
      const double d = 0.8 + hash(z, x) * 1.3;
      const double tone = 0.9 + hash(x + 3, z) * 0.2;
      const bool beige = hash(x + 7, z + 5) < ORGUES_BEIGE_SHARE;
      const double hx = w / 2 - 0.12, hy = top / 2, hz = (d + 1.2) / 2;
      boxAlong(out, x + e.nx * (d - 1.2) / 2, hy, z + e.nz * (d - 1.2) / 2, hx, hy, hz, e.heading, shade(beige ? hex(ORGUES_BEIGE) : C, tone));
      // a window to a floor on the pipe's face, and a slit on its side every other: what makes a pipe a pipe at riding distance
      auto P = [&](double t, double y, double dd) -> V3 { return {x + e.tx * t + e.nx * dd, y, z + e.tz * t + e.nz * dd}; };
      const V3 nn = {e.nx, 0, e.nz};
      for (double y = 3.2; y < top - 1.8; y += floor) {
        const double ww = std::min(hx - 0.25, 1.15 + hash(k, y) * 0.35);
        out.quad({P(-ww, y, d + 0.05), P(ww, y, d + 0.05), P(ww, y + 1.9, d + 0.05), P(-ww, y + 1.9, d + 0.05)}, nn, UV, GLASS, 0);
      }
    }
  }
}

// towers.ts:65
inline void orguesBloc(MeshBuilder& out, const Fit& fit) {
  OrgansOpts o; o.steps = 7; o.low = true; o.floor = 3;
  organ(out, fit, o);
}

// towers.ts:73 — tourTotem
inline void tourTotem(MeshBuilder& out, const Fit& fit) {
  const double H = std::min(fit.height != 0 ? fit.height : 96, 100.0);
  const Rgb C = hex("#a29a8a"), CD = shade(C, 0.78), G = hex("#544f46"), F = hex("#b7b0a0");
  const double y0 = 9;
  // the trunk: four columns and the core between them, to the top and past it
  const double cols[4][2] = {{-4.2, -4.2}, {4.2, -4.2}, {4.2, 4.2}, {-4.2, 4.2}};
  for (const auto& c : cols) block(out, c[0] - 1.3, c[0] + 1.3, c[1] - 1.3, c[1] + 1.3, 0, H + 3, C);
  block(out, -3, 3, -3, 3, 0, H - 2, CD);
  // the bundles, stack by stack; quadrants rise out of step, so no two heights meet and the top is broken
  const int tiers = 6;
  const double tierH = (H - y0) / tiers;
  for (int q = 0; q < 4; q++) {
    const double a = (q * M_PI) / 2;
    MeshBuilder local;
    for (int t = 0; t < tiers; t++) {
      const double base = y0 + t * tierH + (q % 2) * tierH * 0.42 + (q == 3 ? tierH * 0.2 : 0);
      const double top = std::min(base + tierH - 0.5, H + ((q % 2) ? 1.5 : 0));
      if (top - base < 6) continue;
      // alternately a box square to the trunk and pushed out along one arm or the other
      const bool far = t % 2 == 0;
      const double x0 = far ? 2 : 6, x1 = far ? 19.5 : 15;
      const double z0 = far ? 3.5 : 1, z1 = far ? 13 : 19.5;
      block(local, x0, x1, z0, z1, base, top, G);
      // the concrete tray under it and the beam back to the trunk
      block(local, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, base - 0.9, base, F);
      block(local, 2, x1, (z0 + z1) / 2 - 0.8, (z0 + z1) / 2 + 0.8, base - 1.4, base - 0.1, C);
      block(local, x0 - 0.2, x1 + 0.2, z0 - 0.2, z1 + 0.2, top, top + 0.45, F);
      // floors and mullions in pale on its outer faces
      const int floors = (int)std::floor((top - base) / 3.05 + 0.5);
      for (int f = 1; f < floors; f++) {
        const double y = base + ((top - base) * f) / floors;
        // [nx, nz, a0, b0, a1, b1]
        const double faces[4][6] = {{1, 0, x1, z0, x1, z1}, {0, 1, x1, z1, x0, z1}, {-1, 0, x0, z1, x0, z0}, {0, -1, x0, z0, x1, z0}};
        for (const auto& fc : faces) {
          const double nx = fc[0], nz = fc[1], a0 = fc[2], b0 = fc[3], a1 = fc[4], b1 = fc[5];
          local.quad({V3{a0 + nx * 0.05, y - 0.16, b0 + nz * 0.05}, V3{a1 + nx * 0.05, y - 0.16, b1 + nz * 0.05},
                      V3{a1 + nx * 0.05, y + 0.16, b1 + nz * 0.05}, V3{a0 + nx * 0.05, y + 0.16, b0 + nz * 0.05}},
                     V3{nx, 0, nz}, UV, F, 0);
        }
      }
      for (int k = 1; k <= 3; k++) {
        const double x = x0 + ((x1 - x0) * k) / 4, z = z0 + ((z1 - z0) * k) / 4;
        // [[px, pz], [nx, nz]]
        const double marks[4][4] = {{x, z1 + 0.06, 0, 1}, {x, z0 - 0.06, 0, -1}, {x1 + 0.06, z, 1, 0}, {x0 - 0.06, z, -1, 0}};
        for (const auto& m : marks) {
          const double px = m[0], pz = m[1], nx = m[2], nz = m[3];
          const double sx = nz != 0 ? 0.13 : 0, sz = nx != 0 ? 0.13 : 0;
          local.quad({V3{px - sx, base, pz - sz}, V3{px + sx, base, pz + sz}, V3{px + sx, top, pz + sz}, V3{px - sx, top, pz - sz}},
                     V3{nx, 0, nz}, UV, F, 0);
        }
      }
    }
    placed(out, local, a, 0, 0);
  }
}

// towers.ts:124 — superItalie
inline void superItalie(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height > 80 ? fit.height : 112;
  const double rx = std::max(10.0, fit.hx), rz = std::max(10.0, fit.hz);
  const Rgb SP = hex("#a59a86"), DK = hex("#3a3a39");
  const double a0 = -M_PI, a1 = M_PI, segs = 28;
  palaces::bandRound(out, 0, 0, rx - 0.8, rz - 0.8, a0, a1, 0, H, DK, palaces::BandOpts{segs});
  const double floor = H / 38;
  for (int k = 0; k < 38; k++) {
    const double y = k * floor;
    palaces::bandRound(out, 0, 0, rx, rz, a0, a1, y + floor - 1.05, y + floor, SP, palaces::BandOpts{segs});
    palaces::capRound(out, 0, 0, rx, rz, a0, a1, y + floor, SP, true, 2 + (k == 37 ? segs : 0));
  }
  // the ground floor glazed behind its columns
  palaces::bandRound(out, 0, 0, rx - 0.5, rz - 0.5, a0, a1, 0, 5.2, hex("#505b60"), palaces::BandOpts{segs});
  palaces::capRound(out, 0, 0, rx, rz, a0, a1, H, SP, true, segs);
  // the roof's lift house and its parapet
  block(out, -rx * 0.55, rx * 0.55, -rz * 0.45, rz * 0.45, H, H + 4.5, hex("#8d8676"));
  block(out, -rx * 0.2, rx * 0.2, -rz * 0.2, rz * 0.2, H + 4.5, H + 7, hex("#8d8676"));
  palaces::bandRound(out, 0, 0, rx + 0.1, rz + 0.1, a0, a1, H, H + 1.2, shade(SP, 1.1), palaces::BandOpts{segs});
}

// towers.ts:150 — FDS: the Front de Seine's common spec
inline const std::string FDS_WALL = "#c4c0b6", FDS_GLASS = "#7a868e", FDS_PALE = "#d6d3cb", FDS_BLUE = "#7d93a3", FDS_RED = "#8e4636";
inline TowerSpec FDS_spec() {
  TowerSpec s;
  s.height = 98; s.roof = hex("#9a978e");
  BaseSpec b; b.height = 7;
  b.face.kind = FaceKind::curtain; b.face.wall = hex("#6b6c6c"); b.face.glass = hex("#46525a"); b.face.pitch = 2.4; b.face.floor = 3.5;
  s.base = b;
  s.tiers = tier1(band(FDS_WALL, FDS_GLASS, 0.62));
  s.crown = parapet(1.1, "#cfcbc0");
  s.penthouse = 2;
  return s;
}
// towers.ts:164
inline void fdsRibbed(MeshBuilder& out, const Fit& fit) { TowerSpec s = FDS_spec(); s.tiers = tier1(fins(FDS_WALL, FDS_GLASS, 2.5, 0.6, 0.5)); raised(out, fit, s); }
// towers.ts:165
inline void fdsBanded(MeshBuilder& out, const Fit& fit) { raised(out, fit, FDS_spec()); }
// towers.ts:166
inline void fdsBalcon(MeshBuilder& out, const Fit& fit) {
  TowerSpec s = FDS_spec(); s.tiers = tier1(band(FDS_PALE, "#7d878e", 0.55)); s.crown = parapet(1.4, "#dedbd3"); raised(out, fit, s);
}
// towers.ts:167
inline void fdsBronze(MeshBuilder& out, const Fit& fit) {
  TowerSpec s = FDS_spec(); s.tiers = tier1(band(FDS_RED, "#3e3a38", 0.55)); s.roof = hex("#6e5148"); raised(out, fit, s);
}
// towers.ts:168
inline void fdsCristal(MeshBuilder& out, const Fit& fit) {
  TowerSpec s = FDS_spec();
  s.roof = hex("#7c8a91");
  TowerFace cur; cur.kind = FaceKind::curtain; cur.wall = hex("#b9c4ca"); cur.glass = hex(FDS_BLUE); cur.pitch = 2.4; cur.floor = 3.4;
  s.tiers = tier1(cur);
  s.crown = parapet(2, "#b3bec2");
  raised(out, fit, s);
}

// towers.ts:173 — OLY
inline TowerSpec OLY_spec() {
  TowerSpec s;
  s.height = 104; s.roof = hex("#7f7a6f");
  s.tiers = tier1(fins("#726d60", "#2b2e30", 3, 0.5, 0.55, 2.9));
  s.crown = parapet(1.2, "#a09a8a");
  s.penthouse = 2;
  return s;
}
// towers.ts:184
inline const std::string RUST_HEX = "#b4643c";
inline constexpr double RUST_SHARE = 0.22, BAR_BAY = 3, BAR_FLOOR = 2.9;

// towers.ts:185 — olympiadesBar
inline void olympiadesBar(MeshBuilder& out, const Fit& fit) {
  TowerSpec BAR = OLY_spec();
  BAR.height = 52;
  BAR.tiers = tier1(band("#b3ab9c", "#3a3d3e", 0.42, 2.9));
  BAR.crown = parapet(1.2, "#bdb6a8");
  BAR.penthouse = 0;
  tower(out, fit, BAR);
  const Ring ring = towerRing(fit);
  const double H = fit.height != 0 ? fit.height : 52;
  const Rgb RUST = hex(RUST_HEX);
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    if (e.L < 8) continue;
    const int n = (int)std::floor(e.L / BAR_BAY);
    for (int k = 0; k < n; k++)
      for (int f = 1; f * BAR_FLOOR < H - 3; f++) {
        if (hash(i * 131 + k, f) > RUST_SHARE) continue;
        const double t0 = (k + 0.1) * BAR_BAY, t1 = (k + 0.9) * BAR_BAY, y0 = f * BAR_FLOOR + 0.1, y1 = y0 + BAR_FLOOR * 0.55;
        auto p = [&](double t, double y) -> V3 { return {e.a.x + e.tx * t + e.nx * 0.08, y, e.a.z + e.tz * t + e.nz * 0.08}; };
        out.quad({p(t0, y0), p(t1, y0), p(t1, y1), p(t0, y1)}, V3{e.nx, 0, e.nz}, UV, shade(RUST, 0.9 + hash(k, f) * 0.2), surfaceTag("panel"));
      }
  }
}

// towers.ts:202 — tripode
inline void tripode(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 60; s.roof = hex("#6b6456");
  TowerFace f; f.kind = FaceKind::bands; f.wall = hex("#9a8d72"); f.glass = hex("#3a3734"); f.solid = 0.5; f.floor = 3;
  s.tiers = tier1(f);
  s.crown = parapet(1.1, "#a89b80");
  s.penthouse = 1;
  raised(out, fit, s);
}

// towers.ts:207 — maineMontparnasse (the base of the Tour, with the canopy over the shops)
inline void maineMontparnasse(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 24; s.roof = hex("#5d5a52");
  BaseSpec b; b.height = 5.5;
  b.face.kind = FaceKind::curtain; b.face.wall = hex("#45433e"); b.face.glass = hex("#3e4a50"); b.face.pitch = 3; b.face.floor = 5.5;
  b.canopy = BaseSpec::Canopy{2.4, hex("#2d2c2a")};
  s.base = b;
  TowerFace f; f.kind = FaceKind::bands; f.wall = hex("#55524a"); f.glass = hex("#2a2926"); f.solid = 0.42; f.floor = 4.5;
  s.tiers = tier1(f);
  s.crown = parapet(1, "#68655c");
  raised(out, fit, s);
}

// towers.ts:215 — fdsChimney
inline void fdsChimney(MeshBuilder& out, const Fit& fit) {
  const double H = std::max(fit.height != 0 ? fit.height : 130.0, 100.0);
  const Rgb C = hex("#94907f");
  const double r = 4.2;
  prism(out, 0, 0, 0, H * 0.9, r, 12, C, 0, 2.6, false);
  prism(out, 0, 0, H * 0.9, H, 2.6, 12, shade(C, 0.7), 0, 2.3, false);
  for (double y : {H * 0.45, H * 0.72, H * 0.97}) prism(out, 0, 0, y, y + 1, r - ((y / H) * 1.6) + 0.7, 12, shade(C, 1.08), 0);
  prism(out, 0, 0, H - 0.1, H, 2.3, 12, hex("#26282a"), 0);
}

// towers.ts:229 — fdsHachette (HACHETTE LIVRE: bowed glass slab on dark pilotis)
inline void fdsHachette(MeshBuilder& out, const Fit& fit) {
  const double FDS2_PILOTIS = 8;
  TowerSpec s;
  s.height = 44; s.roof = hex("#8a8478");
  BaseSpec b; b.height = FDS2_PILOTIS;
  b.face.kind = FaceKind::curtain; b.face.wall = hex("#3c3b39"); b.face.glass = hex("#2f3a40"); b.face.pitch = 3; b.face.floor = FDS2_PILOTIS / 2;
  s.base = b;
  TowerFace f; f.kind = FaceKind::curtain; f.wall = hex("#9c8a70"); f.glass = hex("#5d7286"); f.pitch = 2.7; f.floor = 3.1;
  s.tiers = tier1(f);
  s.cornices = {CornicePlace{FDS2_PILOTIS, 0.6, 0.8, hex("#cfcabe")}};
  s.crown = parapet(1.2, "#cfcabe");
  raised(out, fit, s);
}

// towers.ts:237 — fdsParisien (GROUPE LE PARISIEN / LES ECHOS: pale office block, dark ribbon windows)
inline void fdsParisien(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 56; s.roof = hex("#94918a");
  BaseSpec b; b.height = 5;
  b.face.kind = FaceKind::curtain; b.face.wall = hex("#55585a"); b.face.glass = hex("#3a4448"); b.face.pitch = 3; b.face.floor = 5;
  s.base = b;
  s.tiers = tier1(band("#dcdad3", "#3f474d", 0.5, 3.2));
  s.crown = parapet(1.2, "#e0ded8");
  s.penthouse = 1;
  raised(out, fit, s);
}

}  // namespace batch3_towers
}  // namespace geo
