// landmarks/sf churches: districts/churches-1.ts, churches-2.ts, churches-3.ts, churches-4.ts. Line-by-line; `// churches-N.ts:L` tags.
// The kit-only rows are church() specs (rows generated mechanically from the TS specs); churchForFellowshipOfAllPeople is hand-built.
#pragma once
#include <optional>
#include <string>
#include <limits>
#include "church.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "js_trig.hpp"

namespace geo {
namespace sf_churches_misc_ts {

// churches-2.ts:25
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline void put(MeshBuilder& out, const MeshBuilder& part, const P2& at, double heading) { placed(out, part, heading, at.x, at.z); }  // :26
// churches-2.ts:28
inline Ring sqRing(double r, double cx, double cz) { return {{cx - r, cz - r}, {cx + r, cz - r}, {cx + r, cz + r}, {cx - r, cz + r}}; }
// churches-2.ts:31
inline Ring octRing(double r, double cx, double cz) {
  Ring o;
  for (int k = 0; k < 8; k++) {
    const double a = ((k + 0.5) / 8) * M_PI * 2;
    o.push_back({cx + jsCos(a) * r, cz + jsSin(a) * r});
  }
  return o;
}
// churches-2.ts:38
inline void louvreSlot(MeshBuilder& out, const P2& at, double heading, double y0, double w, double h, const Rgb& dark, const Rgb& bar) {
  MeshBuilder part;
  part.quad({{{-w / 2, y0, 0.06}, {w / 2, y0, 0.06}, {w / 2, y0 + h, 0.06}, {-w / 2, y0 + h, 0.06}}}, {0, 0, 1}, UV, dark, 0);
  const int n = 5;
  for (int i = 0; i < n; i++) {
    const double yy = y0 + ((i + 0.5) / n) * h;
    part.quad({{{-w / 2 - 0.03, yy - 0.05, 0.1}, {w / 2 + 0.03, yy - 0.05, 0.1}, {w / 2 + 0.03, yy + 0.05, 0.1}, {-w / 2 - 0.03, yy + 0.05, 0.1}}},
              {0, 0, 1}, UV, bar, 0);
  }
  put(out, part, at, heading);
}

// churches-2.ts:81
inline void churchForFellowshipOfAllPeople(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  double x0 = std::numeric_limits<double>::infinity(), x1 = -std::numeric_limits<double>::infinity();
  double z0 = std::numeric_limits<double>::infinity(), z1 = -std::numeric_limits<double>::infinity();
  for (const auto& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const double W = jsMax(8, x1 - x0);
  const Rgb cream = {0.87, 0.85, 0.78};
  const Rgb dark = {0.14, 0.14, 0.15};
  const Rgb bar = {0.3, 0.3, 0.3};
  const double naveH = fit.height > 4 ? fit.height : 13;
  const double FRONT_HEADING = 0;  // :109

  // churches-2.ts:112 the nave
  const double hipRise = naveH * 0.32;
  const double ridgeY = naveH + hipRise;
  const double hipInset = jsMin(3, W * 0.12);
  TowerFace face; face.kind = FaceKind::blank; face.wall = cream; face.material = "stucco";
  faceBand(out, ring, 0, naveH, face);
  {
    double cx = 0, cz = 0;
    for (const auto& q : ring) cx += q.x;
    cx /= ring.size();
    for (const auto& q : ring) cz += q.z;
    cz /= ring.size();
    Ring insetR;
    for (const auto& p : ring) {
      const double dx = p.x - cx, dz = p.z - cz;
      const double l = jsOr1(jsHypot({dx, dz}));
      const double k = jsMax(0.2, (l - hipInset) / l);
      insetR.push_back({cx + dx * k, cz + dz * k});
    }
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
      const P2 ta = insetR[i], tb = insetR[(i + 1) % ring.size()];
      out.quad({{{a.x, naveH, a.z}, {b.x, naveH, b.z}, {tb.x, ridgeY, tb.z}, {ta.x, ridgeY, ta.z}}},
               {(a.x + b.x) / 2, hipRise, (a.z + b.z) / 2}, UV, dark, 0);
    }
  }

  // churches-2.ts:137 the tower
  const double tR = jsMax(0.7, W / 16);
  const P2 towerC = {x0 + tR, z1 - tR};
  const double towerH = naveH * 2.2;
  const double domeH = tR * 1.3;
  const double belfryH = towerH * 0.16;
  const double shaftH = towerH - belfryH - domeH;
  const double octR = tR * 1.28;

  faceBand(out, sqRing(tR, towerC.x, towerC.z), 0, shaftH, face);
  const P2 towerFace = {towerC.x, towerC.z + tR};  // :152
  {
    MeshBuilder strip;
    strip.quad({{{-tR * 0.22, 1, 0.03}, {tR * 0.22, 1, 0.03}, {tR * 0.22, shaftH - 1, 0.03}, {-tR * 0.22, shaftH - 1, 0.03}}},
               {0, 0, 1}, UV, Rgb{cream[0] * 0.8, cream[1] * 0.8, cream[2] * 0.8}, 0);
    put(out, strip, towerFace, FRONT_HEADING);
  }
  for (const double yy : {shaftH * 0.3, shaftH * 0.6}) {
    church_ts::lancet(out, towerFace, FRONT_HEADING, yy, tR * 0.34, tR * 0.6, "square", cream);
  }

  const Ring belfryRing = octRing(octR, towerC.x, towerC.z);  // :163
  faceBand(out, belfryRing, shaftH, shaftH + belfryH, face);
  for (int i = 0; i < 8; i++) {
    const EdgeAt e = edgeAt(belfryRing, i);
    const double slotW = jsMin(e.L * 0.24, tR * 0.42);
    for (const double s : {-1.0, 1.0}) {
      const P2 at = {e.mid.x + e.tx * s * slotW * 0.85 + e.nx * 0.05, e.mid.z + e.tz * s * slotW * 0.85 + e.nz * 0.05};
      louvreSlot(out, at, e.heading, shaftH + belfryH * 0.16, slotW, belfryH * 0.66, dark, bar);
    }
  }
  const double bandY = shaftH + belfryH;  // :174
  TowerFace rim; rim.kind = FaceKind::blank; rim.wall = dark; rim.material = "concrete";
  faceBand(out, octRing(octR + 0.15, towerC.x, towerC.z), bandY, bandY + 0.5, rim);
  dome(out, towerC.x, towerC.z, bandY + 0.5, octR * 0.98, domeH, cream, 8);

  // churches-2.ts:179 the front
  const double clear = x0 + tR * 2.2;
  const double groupCx = (clear + x1) / 2;
  const double runL = (x1 - clear) * 0.86;
  const double pw = jsMin(1.6, runL * 0.22);
  const double ph = pw * 2.1;
  const double spacing = runL * 0.32;
  for (const double s : {-1.0, 0.0, 1.0}) {
    church_ts::PortalOpts po; po.orders = 2; po.steps = 2;
    church_ts::portal(out, P2{groupCx + s * spacing, z1}, FRONT_HEADING, pw, ph, "pointed", Rgb{0.9, 0.88, 0.82}, po);
  }
  church_ts::lancet(out, P2{groupCx, z1 + 0.02}, FRONT_HEADING, naveH * 0.62, pw * 0.7, naveH * 0.42, "pointed", Rgb{0.9, 0.88, 0.82});

  // churches-2.ts:192 the raked coping
  {
    const double stepH = naveH * 0.14;
    out.quad({{{x1, naveH, z1}, {x0 + tR * 2, naveH + stepH, z1}, {x0 + tR * 2, naveH + stepH, z1 + 0.5}, {x1, naveH, z1 + 0.5}}},
             {0, 0.3, 1}, UV, cream, 0);
  }
}

// Builds one row by its key; false when the key is not one of the rows here.
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "churchForFellowshipOfAllPeople") { churchForFellowshipOfAllPeople(out, fit); return true; }
  if (key == "saintsPeterAndPaul") {  // churches-1.ts:29 saintsPeterAndPaul
    ChurchSpec s;
    s.nave = Nave{6, 2, "gable", "low"};
    s.aisles = Aisles{"lean-to"};
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"twin", 5, "square", "spire"};
    s.front = Front{"gable", "triple", "rose", 5};
    s.walls = Walls{"limestone", "lancet", "plain", Rgb{0.88, 0.88, 0.86}, true};
    church(out, fit, s);
    return true;
  }
  if (key == "oldSaintMarysCathedral") {  // churches-1.ts:53 oldSaintMarysCathedral
    ChurchSpec s;
    s.nave = Nave{5, 1, "gable", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-centre", 5, "square", "parapet"};
    s.front = Front{"gable", "single", "none", 6};
    s.walls = Walls{"brick", "lancet", "stepped", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "saintPatrickChurch") {  // churches-1.ts:97 saintPatrickChurch
    ChurchSpec s;
    s.nave = Nave{6, 2, "gable", "steep"};
    s.aisles = Aisles{"lean-to"};
    s.transept = std::nullopt;
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"front-centre", 2, "square", "parapet"};
    s.front = Front{"gable", "single", "lancets", 5};
    s.walls = Walls{"brick", "lancet", "stepped", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "stMaryTheVirginEpiscopalChurch") {  // churches-2.ts:214 stMaryTheVirginEpiscopalChurch
    ChurchSpec s;
    s.nave = Nave{3, 1, "gable", "steep"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = std::nullopt;
    s.tower = ChurchTowerSpec{"front-corner", 2, "square", "pyramid"};
    s.front = Front{"gable", "single", "lancets", 2};
    s.walls = Walls{"dark-brick", "lancet", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "saintJosephsArtsSociety") {  // churches-3.ts:62 saintJosephsArtsSociety
    ChurchSpec s;
    s.nave = Nave{4, 1, "hip", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = std::nullopt;
    s.tower = ChurchTowerSpec{"front-centre", 2, "octagon", "dome"};
    s.front = Front{"pediment", "single", "oculus", 2};
    s.walls = Walls{"stucco", "round", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "saintJohnsPresbyterian") {  // churches-4.ts:27 saintJohnsPresbyterian
    ChurchSpec s;
    s.nave = Nave{5, 1, "gable", "moderate"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 3, "square", "pyramid"};
    s.front = Front{"gable", "single", "wheel", 2};
    s.walls = Walls{"brick", "lancet", "plain", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "starOfTheSea") {  // churches-4.ts:64 starOfTheSea
    ChurchSpec s;
    s.nave = Nave{6, 1, "gable", "moderate"};
    s.aisles = Aisles{"lean-to"};
    s.transept = Transept{"projecting"};
    s.chancel = Chancel{"apse"};
    s.tower = ChurchTowerSpec{"front-corner", 3, "octagon", "spire"};
    s.front = Front{"gable", "triple", "rose", 3};
    s.walls = Walls{"limestone", "round", "plain", std::nullopt, false};
    Fit f2 = fit; f2.height = jsMax(fit.height, 14);
    church(out, f2, s);
    return true;
  }
  if (key == "way223211125Church") {  // churches-4.ts:81 way223211125Church
    ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "moderate"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-centre", 2, "square", "belfry"};
    s.front = Front{"gable", "single", "oculus", 2};
    s.walls = Walls{"brick", "round", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "way277035386Church") {  // churches-4.ts:98 way277035386Church
    ChurchSpec s;
    s.nave = Nave{4, 1, "gable", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 2, "square", "pyramid"};
    s.front = Front{"plain", "single", "none", 1};
    s.walls = Walls{"stucco", "square", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "way286297924Church") {  // churches-4.ts:115 way286297924Church
    ChurchSpec s;
    s.nave = Nave{7, 1, "gable", "low"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = ChurchTowerSpec{"front-corner", 2, "square", "flat"};
    s.front = Front{"plain", "single", "oculus", 1};
    s.walls = Walls{"brick", "round", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  if (key == "way260152155Church") {  // churches-4.ts:133 way260152155Church
    ChurchSpec s;
    s.nave = Nave{3, 1, "gable", "moderate"};
    s.aisles = std::nullopt;
    s.transept = std::nullopt;
    s.chancel = Chancel{"square"};
    s.tower = std::nullopt;
    s.front = Front{"gable", "single", "oculus", 1};
    s.walls = Walls{"stucco", "square", "none", std::nullopt, false};
    church(out, fit, s);
    return true;
  }
  return false;
}
inline bool has(const std::string& key) {
  static const char* K[] = {"churchForFellowshipOfAllPeople", "saintsPeterAndPaul", "oldSaintMarysCathedral", "saintPatrickChurch", "stMaryTheVirginEpiscopalChurch", "saintJosephsArtsSociety", "saintJohnsPresbyterian", "starOfTheSea", "way223211125Church", "way277035386Church", "way286297924Church", "way260152155Church"};
  for (const char* k : K) if (key == k) return true;
  return false;
}

}  // namespace sf_churches_misc_ts
}  // namespace geo
