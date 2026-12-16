// landmarks/paris/versailles/road.ts — the roads to Versailles: the Grand
// Reservoir (cloudReservoir), the Lanterne foundations (cloudRond), the Pavillon de Breteuil (breteuil), the Fronton du
// Palais de l'Industrie pedestal (cloudFronton), a park gate (cloudGate), the Fontaine du Roi (avrayFontaine) and the civic
// kit buildings (sevresMusee, sevresMairie, chavilleMairie, avrayMairie; the TS civicOf factory is split per building).
// `// road.ts:N` tags (cloudStatues is escalated: see the claims file). File-local constants and helpers live in geo::road_ts; the builders are re-exported into geo.
#pragma once
#include <cmath>
#include <functional>
#include <string>
#include <vector>

#include <array>
#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_kit_civic.hpp"
#include "tower.hpp"

namespace geo {

namespace road_ts {

// road.ts:21-23 surface tags and colours
inline const double ash = surfaceTag("ashlar"), metal = surfaceTag("metal"), clipped = surfaceTag("clipped"), setts = surfaceTag("setts");
inline const Rgb STONE = hex("#c9bfa8"), STONE_DK = shade(STONE, 0.8), IRON = hex("#1d2224"), GILT = {0.74, 0.58, 0.22};
inline const Rgb YEW = hex("#2c4526"), SETT = hex("#6c675e"), SETT_WALK = hex("#827c70"), SLATE = hex("#4a5157"), DEEP = hex("#1c1d1f");

// road.ts:24 groundOf: the ground under (x, z), the model's grade where it has no ground function
inline double groundAt(const Fit& fit, double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : fit.grade.value_or(0); }
// road.ts:25
inline const std::array<V2, 4> UV = {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}};

// road.ts:28 sheet: a floor on the ground, x0..x1 by z0..z1 in cells of `cell` metres, each corner on the terrain, `lift` above it
template <class G>
inline void sheet(MeshBuilder& out, const G& g, double x0, double x1, double z0, double z1, double lift, const Rgb& tint, double tag,
                  double cell = 4) {
  const int nx = (int)jsMax(1, std::ceil((x1 - x0) / cell)), nz = (int)jsMax(1, std::ceil((z1 - z0) / cell));
  for (int i = 0; i < nx; i++) {
    for (int j = 0; j < nz; j++) {
      const double a = x0 + ((x1 - x0) * i) / nx, b = x0 + ((x1 - x0) * (i + 1)) / nx;
      const double c = z0 + ((z1 - z0) * j) / nz, d = z0 + ((z1 - z0) * (j + 1)) / nz;
      out.quad({V3{a, g(a, c) + lift, c}, V3{b, g(b, c) + lift, c}, V3{b, g(b, d) + lift, d}, V3{a, g(a, d) + lift, d}}, V3{0, 1, 0}, UV,
               tint, tag);
    }
  }
}

// road.ts:72 RESERVOIR
struct ReservoirK {
  double hx = 88, hz = 38, coping = 0.9, copingH = 0.45, railSet = 1.6, railH = 1.05, postStep = 2.6;
};
inline const ReservoirK RESERVOIR{};

// road.ts:74 cloudReservoir
inline void cloudReservoir(MeshBuilder& out, const Fit& fit) {
  auto g = [&](double x, double z) { return groundAt(fit, x, z); };
  const ReservoirK& R = RESERVOIR;
  auto corners = [&](double o) {
    return std::array<std::array<double, 2>, 4>{std::array<double, 2>{-R.hx - o, -R.hz - o}, std::array<double, 2>{R.hx + o, -R.hz - o},
                                               std::array<double, 2>{R.hx + o, R.hz + o}, std::array<double, 2>{-R.hx - o, R.hz + o}};
  };
  const auto c = corners(R.coping / 2), r = corners(R.coping + R.railSet);
  for (int i = 0; i < 4; i++) {
    const auto a = c[i], b = c[(i + 1) % 4];
    // the coping in 8 m lengths, so it follows the ground
    const int n = (int)std::ceil(std::hypot(b[0] - a[0], b[1] - a[1]) / 8);
    for (int k = 0; k < n; k++) {
      const double p0 = a[0] + ((b[0] - a[0]) * k) / n, p1 = a[1] + ((b[1] - a[1]) * k) / n;
      const double q0 = a[0] + ((b[0] - a[0]) * (k + 1)) / n, q1 = a[1] + ((b[1] - a[1]) * (k + 1)) / n;
      strut(out, V3{p0, g(p0, p1) + R.copingH / 2 - 0.1, p1}, V3{q0, g(q0, q1) + R.copingH / 2 - 0.1, q1}, R.coping, R.copingH, STONE, ash);
    }
    const auto ra = r[i], rb = r[(i + 1) % 4];
    const int m = (int)std::ceil(std::hypot(rb[0] - ra[0], rb[1] - ra[1]) / R.postStep);
    for (int k = 0; k < m; k++) {
      const double p0 = ra[0] + ((rb[0] - ra[0]) * k) / m, p1 = ra[1] + ((rb[1] - ra[1]) * k) / m;
      const double q0 = ra[0] + ((rb[0] - ra[0]) * (k + 1)) / m, q1 = ra[1] + ((rb[1] - ra[1]) * (k + 1)) / m;
      const double y = g(p0, p1), y1 = g(q0, q1);
      box(out, p0, y + R.railH / 2, p1, 0.04, R.railH / 2, 0.04, IRON, metal);
      strut(out, V3{p0, y + R.railH, p1}, V3{q0, y1 + R.railH, q1}, 0.05, 0.05, IRON, metal, false);
      strut(out, V3{p0, y + 0.25, p1}, V3{q0, y1 + 0.25, q1}, 0.04, 0.04, IRON, metal, false);
    }
  }
}

// road.ts:104 LANTERNE
struct LanterneFrame {
  double cx = -10, cz = 0, hx = 12, hz = 10.5, band = 2;
};
struct LanterneStones {
  double cx = -7.3, cz = -2.7, hx = 6, hz = 4.75, w = 0.7, h = 0.35;
};
struct LanterneK {
  LanterneFrame frame;
  LanterneStones stones;
};
inline const LanterneK LANTERNE{};

// road.ts:109 cloudRond
inline void cloudRond(MeshBuilder& out, const Fit& fit) {
  auto g = [&](double x, double z) { return groundAt(fit, x, z); };
  const LanterneFrame& F = LANTERNE.frame;
  const LanterneStones& T = LANTERNE.stones;
  const Rgb GRAVEL = hex("#b8ad97");
  // the gravel band: four strips
  const double x0 = F.cx - F.hx, x1 = F.cx + F.hx, z0 = F.cz - F.hz, z1 = F.cz + F.hz, b = F.band;
  sheet(out, g, x0, x1, z0, z0 + b, 0.05, GRAVEL, 0, 3);
  sheet(out, g, x0, x1, z1 - b, z1, 0.05, GRAVEL, 0, 3);
  sheet(out, g, x0, x0 + b, z0 + b, z1 - b, 0.05, GRAVEL, 0, 3);
  sheet(out, g, x1 - b, x1, z0 + b, z1 - b, 0.05, GRAVEL, 0, 3);
  // the foundation stones: the rectangle's four sides and the cross, in 1.5 m blocks so they follow the ground
  auto run = [&](double ax, double az, double bx, double bz) {
    const int n = (int)jsMax(1, std::floor(std::hypot(bx - ax, bz - az) / 1.5 + 0.5));
    for (int k = 0; k < n; k++) {
      const double px = ax + ((bx - ax) * (k + 0.5)) / n, pz = az + ((bz - az) * (k + 0.5)) / n;
      const double hx = ax == bx ? T.w / 2 : std::fabs(bx - ax) / n / 2 - 0.04;
      const double hz = ax == bx ? std::fabs(bz - az) / n / 2 - 0.04 : T.w / 2;
      box(out, px, g(px, pz) + T.h / 2 - 0.05, pz, hx, T.h / 2, hz, STONE_DK, ash);
    }
  };
  const double sx0 = T.cx - T.hx, sx1 = T.cx + T.hx, sz0 = T.cz - T.hz, sz1 = T.cz + T.hz;
  run(sx0, sz0, sx1, sz0);
  run(sx0, sz1, sx1, sz1);
  run(sx0, sz0, sx0, sz1);
  run(sx1, sz0, sx1, sz1);
  run(sx0, T.cz, sx1, T.cz);
  run(T.cx, sz0, T.cx, sz1);
}

// road.ts:135 BRETEUIL
struct BreteuilK {
  std::array<double, 2> attic = {5, 4};
  double atticTop = 12.4, atticRoof = 1.6;
};
inline const BreteuilK BRETEUIL{};

// road.ts:137 breteuil
inline void breteuil(MeshBuilder& out, const Fit& fit) {
  CivicSpec s;
  s.wall = "render";
  s.windows = "dressed";
  s.roof = "slate";
  s.centre = "frontispiece";
  s.storey = 3.9;
  s.seed = 11;
  civic(out, fit, s);
  const Ring ring = fit.ring ? *fit.ring : Ring{};
  const double n = jsMax(1, (double)ring.size());
  double sx = 0, sz = 0;
  for (const P2& p : ring) sx += p.x;
  for (const P2& p : ring) sz += p.z;
  const double cx = sx / n, cz = sz / n;
  const double ax = BRETEUIL.attic[0], az = BRETEUIL.attic[1];
  const double y0 = fit.grade.value_or(0) + fit.height, y1 = fit.grade.value_or(0) + BRETEUIL.atticTop;
  box(out, cx, (y0 + y1) / 2, cz, ax, (y1 - y0) / 2, az, hex("#d9d2c2"), surfaceTag("stucco"));
  box(out, cx, y1 + 0.15, cz, ax + 0.25, 0.15, az + 0.25, hex("#c9c0ad"), ash);
  // its low hip to a short ridge
  const double e = 0.25, X = ax + e, Z = az + e;
  roof(out, cx - X, cx + X, cz - Z, cz + Z, y1 + 0.3, BRETEUIL.atticRoof, jsMin(X, Z) - 0.1, jsMin(X, Z) - 0.1, SLATE);
}

// road.ts:155 FRONTON
struct FrontonK {
  double w = 11.4, d = 7, plinth = 0.45, dado = 2.3, cornice = 0.5;
  std::array<double, 2> panel = {3.4, 1.0};
};
inline const FrontonK FRONTON{};

// road.ts:157 cloudFronton
inline void cloudFronton(MeshBuilder& out, const Fit& fit) {
  const FrontonK& F = FRONTON;
  const double y = fit.grade.value_or(0), W = F.w / 2, D = F.d / 2;
  box(out, 0, y + F.plinth / 2, 0, W + 0.3, F.plinth / 2, D + 0.3, STONE_DK, ash);
  box(out, 0, y + (F.plinth + F.dado) / 2, 0, W, (F.dado - F.plinth) / 2, D, STONE, ash);
  box(out, 0, y + F.dado + F.cornice * 0.3, 0, W + 0.15, F.cornice * 0.3, D + 0.15, STONE, ash);
  box(out, 0, y + F.dado + F.cornice * 0.8, 0, W + 0.4, F.cornice * 0.2, D + 0.4, STONE, ash);
  // the inscribed panel on the front
  const double pw = F.panel[0], ph = F.panel[1];
  box(out, 0, y + F.plinth + (F.dado - F.plinth) * 0.55, -D - 0.03, pw / 2, ph / 2, 0.04, shade(STONE, 0.9), ash);
  box(out, 0, y + F.plinth + (F.dado - F.plinth) * 0.55, -D - 0.075, pw / 2 - 0.15, ph / 2 - 0.15, 0.01, shade(STONE, 0.72), 0);
}

// road.ts:172 GATE
struct GateK {
  double w = 8, pierW = 1.25, pierH = 3.8, gateH = 3.2, bar = 0.16, wing = 9, wingH = 2.2, smallPier = 0.7;
};
inline const GateK GATE{};

// road.ts:174 cloudGate
inline void cloudGate(MeshBuilder& out, const Fit& fit) {
  auto g = [&](double x, double z) { return groundAt(fit, x, z); };
  const GateK& G = GATE;
  const double y = g(0, 0);
  std::function<void(double, double, double)> pier;
  pier = [&](double x, double w, double h) {
    box(out, x, y + h / 2, 0, w / 2, h / 2, w / 2, STONE, ash);
    box(out, x, y + h + 0.12, 0, w / 2 + 0.1, 0.12, w / 2 + 0.1, STONE_DK, ash);
    // the vase on top
    prism(out, x, 0, y + h + 0.24, y + h + 0.5, w * 0.18, 10, STONE, ash, w * 0.28);
    prism(out, x, 0, y + h + 0.5, y + h + 0.95, w * 0.28, 10, STONE, ash, w * 0.16);
    dome(out, x, 0, y + h + 0.95, w * 0.16, 0.25, STONE, 10);
  };
  const double ex = G.w / 2 + G.pierW / 2;
  pier(-ex, G.pierW, G.pierH);
  pier(ex, G.pierW, G.pierH);
  // the two leaves: bars with spear tips, two rails, the top swept up to the middle
  const int n = (int)std::floor(G.w / G.bar + 0.5);
  for (int k = 0; k <= n; k++) {
    const double x = -G.w / 2 + (k * G.w) / n, top = G.gateH + 0.6 * (1 - std::fabs(x) / (G.w / 2));
    box(out, x, y + top / 2, 0, 0.022, top / 2, 0.022, IRON, metal);
    prism(out, x, 0, y + top, y + top + 0.18, 0.04, 4, GILT, metal, 0.005);
  }
  for (double h : {0.35, 1.2, G.gateH - 0.3}) strut(out, V3{-G.w / 2, y + h, 0}, V3{G.w / 2, y + h, 0}, 0.05, 0.07, IRON, metal, false);
  box(out, 0, y + (G.gateH + 0.6) / 2, 0, 0.05, (G.gateH + 0.6) / 2, 0.05, IRON, metal);
  // the wings of railing on a low wall, and the small piers that end them
  for (double s : {-1.0, 1.0}) {
    const double x0 = s * (ex + G.pierW / 2), x1 = s * (ex + G.pierW / 2 + G.wing);
    strut(out, V3{x0, y + 0.3, 0}, V3{x1, g(x1, 0) + 0.3, 0}, 0.5, 0.6, STONE, ash);
    const int m = (int)std::floor(G.wing / G.bar + 0.5);
    for (int k = 0; k <= m; k++) {
      const double x = x0 + ((x1 - x0) * k) / m, yy = g(x, 0);
      box(out, x, yy + 0.6 + G.wingH / 2, 0, 0.018, G.wingH / 2, 0.018, IRON, metal);
    }
    strut(out, V3{x0, y + 0.6 + G.wingH - 0.15, 0}, V3{x1, g(x1, 0) + 0.6 + G.wingH - 0.15, 0}, 0.04, 0.05, IRON, metal, false);
    pier(x1 + s * G.smallPier / 2, G.smallPier, 3.0);
  }
}

// road.ts:212 belfry: a square stage behind the middle of the front, the clock on all four faces, a dome
inline void belfry(MeshBuilder& out, const Fit& fit, const std::string& roofKind, double w, double h0, double set) {
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, frontEdge(ring));
  const double H = fit.height > 3 ? fit.height : 12;
  // (the stage rises through the kit's roof, so that h0 of it stands clear)
  const double h = h0 + (roofKind == "mansard" ? 3.2 : roofKind == "slate" ? jsMin(4.5, 2 + fit.hz * 0.2) : 0);
  MeshBuilder q;
  box(q, 0, H + h / 2, -set, w / 2, h / 2, w / 2, STONE, ash);
  box(q, 0, H + h + 0.15, -set, w / 2 + 0.2, 0.15, w / 2 + 0.2, STONE_DK, ash);
  const std::array<std::array<double, 4>, 4> faces = {{{0, w / 2, 0, 1}, {0, -w / 2, 0, -1}, {w / 2, 0, 1, 0}, {-w / 2, 0, -1, 0}}};
  for (const auto& f : faces) {
    const double dx = f[0], dz = f[1], nx = f[2], nz = f[3];
    const double cx = dx + nx * 0.03, cz = -set + dz + nz * 0.03, cy = H + h - h0 * 0.45, r = w * 0.32;
    box(q, cx, cy, cz, nz ? r : 0.03, r, nx ? r : 0.03, hex("#ece6d6"), 0);
    box(q, cx + nx * 0.02, cy + r * 0.3, cz + nz * 0.02, nz ? 0.04 : 0.03, r * 0.45, nx ? 0.04 : 0.03, DEEP, 0);
  }
  dome(q, 0, -set, H + h + 0.3, w * 0.48, w * 0.6, SLATE, 12);
  prism(q, 0, -set, H + h + 0.3 + w * 0.6, H + h + 0.3 + w * 0.6 + 1.2, 0.05, 4, IRON, metal);
  placed(out, q, e.heading, e.mid.x, e.mid.z);
}

// road.ts:230 CIVIC: what a building is, its kit spec and, if it has one, its belfry (width, height, set back from the front)
struct CivicEntry {
  CivicSpec spec;
  bool hasBelfry = false;
  double bw = 0, bh = 0, bset = 0;
};

inline CivicEntry civicEntry(const char* wall, const char* windows, const char* roof, const char* centre, const char* word, int flag,
                             double storey, double seed) {
  CivicEntry e;
  e.spec.wall = wall;
  e.spec.windows = windows;
  e.spec.roof = roof;
  e.spec.centre = centre;
  e.spec.word = word;
  e.spec.flag = flag;
  e.spec.storey = storey;
  e.spec.seed = seed;
  return e;
}

// road.ts:231-235 sevresMusee: Laudin, 1876: three levels, a pedimented middle pavilion (Monumentum). Brick and stone is a guess.
inline CivicEntry sevresMuseeEntry() {
  return civicEntry("brickStone", "arched", "slate", "pediment", "MANUFACTURE NATIONALE DE S\xC3\x88VRES", 0, 5.2, 3);
}
// road.ts:236 sevresMairie: 54 Grande Rue, the kit's grand mairie with a lantern clock
inline CivicEntry sevresMairieEntry() {
  CivicEntry e = civicEntry("stone", "dressed", "mansard", "pavilions", "H\xC3\x94TEL DE VILLE", 2, 4.8, 5);
  e.hasBelfry = true;
  e.bw = 2.6;
  e.bh = 3.4;
  e.bset = 4;
  return e;
}
// road.ts:238 chavilleMairie: inaugurated 4 July 1909, in its park
inline CivicEntry chavilleMairieEntry() {
  CivicEntry e = civicEntry("brickStone", "segmental", "slate", "frontispiece", "MAIRIE", 2, 4.6, 7);
  e.hasBelfry = true;
  e.bw = 3;
  e.bh = 4.4;
  e.bset = 2;
  return e;
}
// road.ts:239 avrayMairie
inline CivicEntry avrayMairieEntry() { return civicEntry("stone", "dressed", "slate", "frontispiece", "MAIRIE", 2, 4.4, 9); }

// road.ts:242 civicOf: the kit's building, and its belfry if it has one
inline void civicOf(MeshBuilder& out, const Fit& fit, const CivicEntry& c) {
  civic(out, fit, c.spec);
  if (c.hasBelfry) belfry(out, fit, c.spec.roof, c.bw, c.bh, c.bset);
}

// road.ts:251 FONTAINE
struct FontaineK {
  double hx = 2, hz = 1.5, h = 2.8, niche = 0.75;
};
inline const FontaineK FONTAINE{};

// road.ts:253 avrayFontaine
inline void avrayFontaine(MeshBuilder& out, const Fit& fit) {
  const FontaineK& F = FONTAINE;
  const double y = fit.grade.value_or(0);
  box(out, 0, y + F.h / 2, 0, F.hx, F.h / 2, F.hz, STONE, ash);
  box(out, 0, y + F.h + 0.12, 0, F.hx + 0.12, 0.12, F.hz + 0.12, STONE_DK, ash);
  // the pediment, stepped
  for (int k = 0; k < 4; k++) box(out, 0, y + F.h + 0.3 + k * 0.16, F.hz - 0.1, F.hx * (1 - k * 0.24), 0.08, 0.12, STONE, ash);
  box(out, 0, y + 1.2, F.hz + 0.01, F.niche, 0.8, 0.02, DEEP, 0);
  dome(out, 0, F.hz + 0.02, y + 2.0, F.niche, 0.4, DEEP, 10);
  box(out, 0, y + 0.3, F.hz + 0.45, F.niche + 0.3, 0.3, 0.42, STONE_DK, ash);
  box(out, 0, y + 0.56, F.hz + 0.45, F.niche + 0.15, 0.03, 0.3, hex("#304a4c"), 0);
}

}  // namespace road_ts

// road.ts:50-242 the builders, re-exported into geo
inline void cloudReservoir(MeshBuilder& out, const Fit& fit) { road_ts::cloudReservoir(out, fit); }
inline void cloudRond(MeshBuilder& out, const Fit& fit) { road_ts::cloudRond(out, fit); }
inline void breteuil(MeshBuilder& out, const Fit& fit) { road_ts::breteuil(out, fit); }
inline void cloudFronton(MeshBuilder& out, const Fit& fit) { road_ts::cloudFronton(out, fit); }
inline void cloudGate(MeshBuilder& out, const Fit& fit) { road_ts::cloudGate(out, fit); }
inline void avrayFontaine(MeshBuilder& out, const Fit& fit) { road_ts::avrayFontaine(out, fit); }
inline void sevresMusee(MeshBuilder& out, const Fit& fit) { road_ts::civicOf(out, fit, road_ts::sevresMuseeEntry()); }
inline void sevresMairie(MeshBuilder& out, const Fit& fit) { road_ts::civicOf(out, fit, road_ts::sevresMairieEntry()); }
inline void chavilleMairie(MeshBuilder& out, const Fit& fit) { road_ts::civicOf(out, fit, road_ts::chavilleMairieEntry()); }
inline void avrayMairie(MeshBuilder& out, const Fit& fit) { road_ts::civicOf(out, fit, road_ts::avrayMairieEntry()); }

}  // namespace geo
