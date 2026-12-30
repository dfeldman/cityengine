// landmarks/paris/batch9/photo-towers.ts — four towers the owner photographed, line-by-line. `// batch9/photo-towers.ts:N` tags.
// The 4 ready rows: superMontparnasse, hautMesnil, tourMirabeau, tourMattei. File-local names live in geo::batch9_photo_towers_ts.
// Side channels: tourMattei's lettering goes through sign(), which is a documented no-op (signage.hpp: no sign channel in MeshBuilder).
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "mesh_builder.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {

namespace batch9_photo_towers_ts {  // photo-towers.ts file-local names
// photo-towers.ts:31 — localDir(fit, bearing): a world bearing (degrees) as a unit vector in the model's frame
inline P2 localDir(const Fit& fit, double bearing) {
  const double b = (bearing * M_PI) / 180;
  const double ex = jsSin(b), nz = jsCos(b);
  if (!fit.toLocal) return {ex, nz};
  const P2 o = fit.toLocal(0, 0), p = fit.toLocal(ex * 100, nz * 100);
  const double dx = p.x - o.x, dz = p.z - o.z;
  double L = jsHypot({dx, dz});
  if (L == 0) L = 1;
  return {dx / L, dz / L};
}

// photo-towers.ts:39 — edgesFacing(ring, d, cosMin): edges of an anticlockwise ring whose outward normal is within acos(cosMin) of d
inline std::vector<int> edgesFacing(const std::vector<P2>& ring, P2 d, double cosMin) {
  std::vector<int> out;
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L == 0) L = 1;
    if (((b.z - a.z) * d.x - (b.x - a.x) * d.z) / L >= cosMin) out.push_back(i);
  }
  return out;
}

// photo-towers.ts:47 — frontEdge(ring, d, cosMin = 0.5): the longest edge facing within acos(cosMin) of d (or the longest edge at all)
inline int frontEdge(const std::vector<P2>& ring, P2 d, double cosMin = 0.5) {
  const int n = (int)ring.size();
  auto len = [&](int i) { const P2 a = ring[i], b = ring[(i + 1) % n]; return jsHypot({b.x - a.x, b.z - a.z}); };
  std::vector<int> c = edgesFacing(ring, d, cosMin);
  std::vector<int> pool;
  if (!c.empty()) pool = c;
  else for (int i = 0; i < n; i++) pool.push_back(i);
  int m = pool[0];
  for (int i : pool) if (len(i) > len(m)) m = i;
  return m;
}

// photo-towers.ts:54 — clipHalf(ring, d, cut): the ring clipped to the half-plane p·d <= cut (Sutherland–Hodgman)
inline std::vector<P2> clipHalf(const std::vector<P2>& ring, P2 d, double cut) {
  auto s = [&](P2 p) { return cut - (p.x * d.x + p.z * d.z); };
  std::vector<P2> out;
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], b = ring[(i + 1) % n];
    const double sa = s(a), sb = s(b);
    if (sa >= 0) out.push_back(a);
    if ((sa >= 0) != (sb >= 0)) {
      const double t = sa / (sa - sb);
      out.push_back({a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t});
    }
  }
  return out;
}

// photo-towers.ts:62 — F(kind, wall, glass, pitch, solid, floorH, depth, material)
inline TowerFace F(FaceKind kind, const std::string& wall, const std::string& glass, double pitch, double solid, double floorH, double depth,
                   const std::string& material) {
  TowerFace f;
  f.kind = kind; f.wall = hex(wall); f.glass = hex(glass); f.pitch = pitch; f.solid = solid; f.floor = floorH; f.depth = depth; f.material = material;
  return f;
}
// a flat blank face of colour `wall` (material 'stucco' or 'concrete' etc., as the TS literal gives)
inline TowerFace blankFace(const std::string& wall, const std::string& material) {
  TowerFace f; f.kind = FaceKind::blank; f.wall = hex(wall); f.material = material;
  return f;
}
}  // namespace batch9_photo_towers_ts

namespace batch9_photo_towers {
using namespace batch9_photo_towers_ts;

// ---------------------------------------------------------------- Super-Montparnasse (photo-towers.ts:68)
namespace supermont_ts {  // SUPERMONT
inline constexpr double top = 88, wing = 76, base = 4;
inline constexpr double wingBearing = 45, wingCut = 2;  // the tall part is the half of the cross away from this bearing
inline constexpr double navyBearing = 225;              // the navy panel's face (a guess, tune)
inline constexpr double floorH = 2.95, slot = 4.6, slotSolid = 0.3, slotDepth = 1.3;
inline const std::string white = "#f3f2ee", slotDark = "#262a2e", navy = "#1c2740", navyGlass = "#24324f";
inline constexpr double lipDepth = 1.2, lipHeight = 1.1;
}  // namespace supermont_ts

// photo-towers.ts:81 — superMontparnasse
inline void superMontparnasse(MeshBuilder& out, const Fit& fit) {
  using namespace supermont_ts;
  const std::vector<P2> ring = towerRing(fit);
  const TowerFace wall = F(FaceKind::punched, white, slotDark, slot, slotSolid, floorH, slotDepth, "stucco");
  const TowerFace navyF = F(FaceKind::curtain, navy, navyGlass, 1.6, 0.2, floorH, 0.1, "metal");
  const P2 wd = localDir(fit, wingBearing);
  // the whole cross to the wing's height, then the tall half above it
  Fit f1 = fit; f1.ring = ring; f1.height = wing;
  TowerSpec s;
  s.height = wing; s.roof = hex("#9a978f");
  BaseSpec b; b.height = base; b.face = blankFace("#8b877d", "concrete");
  s.base = b;
  Tier t; t.to = wing; t.face = wall; s.tiers = {t};
  CornicePlace cp; cp.at = wing; cp.depth = lipDepth * 0.6; cp.height = lipHeight; cp.colour = hex(white);
  s.cornices = {cp};
  Crown c; c.kind = "flat"; s.crown = c;
  tower(out, f1, s);
  const std::vector<P2> hi = clipHalf(ring, wd, wingCut);
  if (hi.size() < 3) return;
  const std::vector<int> navyEdges = edgesFacing(hi, localDir(fit, navyBearing), 0.6);
  // the high part from the wing's roof up, drawn band by band so nothing doubles the wing's own walls
  std::vector<int> front;
  if (!navyEdges.empty()) front.push_back(frontEdge(hi, localDir(fit, navyBearing), 0.6));
  std::vector<int> rest;
  for (int i = 0; i < (int)hi.size(); i++) {
    bool inFront = false;
    for (int f : front) if (f == i) inFront = true;
    if (!inFront) rest.push_back(i);
  }
  faceBand(out, hi, wing, top, wall, &rest);
  if (!front.empty()) faceBand(out, hi, wing, top, navyF, &front);
  // the navy panel runs down the wing's face too, where the tall half's front edge lies on the wing's outline
  const int low = frontEdge(ring, localDir(fit, navyBearing), 0.6);
  const std::vector<int> lowV = {low};
  faceBand(out, insetRing(ring, -0.06), base, wing, navyF, &lowV);
  const Ring lip = insetRing(hi, -lipDepth);
  faceBand(out, lip, top - lipHeight, top, blankFace(white, "stucco"), nullptr);
  capPolygon(out, lip, top, hex("#9a978f"), 0);
  faceBand(out, hi, top, top + 1.0, blankFace(white, "stucco"), nullptr);
  P2 cc{0, 0};
  for (const P2& p : hi) { cc.x += p.x / hi.size(); cc.z += p.z / hi.size(); }
  box(out, cc.x, top + 1.5, cc.z, 3, 1.5, 3, hex("#9b9a96"), 0);
}

// ---------------------------------------------------------------- Haut Mesnil (photo-towers.ts:126)
namespace mesnil_ts {  // MESNIL
inline constexpr double height = 58, floorH = 2.85, mullion = 3.3, band = 0.58, podium = 3;
inline const std::string cream = "#efe6cf", glass = "#5a5f62";
inline constexpr double pergolaHeight = 3, pergolaPost = 0.6, pergolaEvery = 4.5, pergolaBeam = 0.6;
inline const std::string pergolaColour = "#d8cfb8";
inline constexpr double panelShare = 0.05, panelH = 1.1;
inline const std::vector<std::string> panelColours = {"#c8562c", "#b23a2a", "#d9772f"};
}  // namespace mesnil_ts

// photo-towers.ts:137 — hautMesnil
inline void hautMesnil(MeshBuilder& out, const Fit& fit) {
  using namespace mesnil_ts;
  const Ring ring = towerRing(fit);
  const double H = (fit.height > 0.6 * height && fit.height < 1.6 * height) ? fit.height : height;
  TowerSpec s;
  s.height = height; s.roof = hex("#8a877f");
  BaseSpec b; b.height = podium; b.face = blankFace("#77746c", "concrete"); s.base = b;
  Tier t; t.to = 1; t.face = F(FaceKind::bands, cream, glass, mullion, band, floorH, 0.35, "concrete"); s.tiers = {t};
  Crown c; c.kind = "flat"; s.crown = c;
  tower(out, fit, s);
  // pergola: posts round the roof edge and a beam ring over them, set in from the edge
  const double top = H + pergolaHeight;
  const Rgb col = hex(pergolaColour);
  const int n = (int)ring.size();
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], bb = ring[(i + 1) % n];
    const double L = jsHypot({bb.x - a.x, bb.z - a.z});
    if (L < 2) continue;
    const double tx = (bb.x - a.x) / L, tz = (bb.z - a.z) / L, nx = tz, nz = -tx, inset = 0.6;
    const double nn = std::max(1.0, jsRound(L / pergolaEvery));
    for (int k = 0; k <= (int)nn; k++) {
      const double u = (k / nn) * L;
      box(out, a.x + tx * u - nx * inset, H + pergolaHeight / 2, a.z + tz * u - nz * inset, pergolaPost / 2, pergolaHeight / 2, pergolaPost / 2, col, 0);
    }
    const double mx = (a.x + bb.x) / 2 - nx * inset, mz = (a.z + bb.z) / 2 - nz * inset;
    boxAlong(out, mx, top - pergolaBeam / 2, mz, L / 2, pergolaBeam / 2, pergolaBeam / 2, jsAtan2(-tz, tx), col, 0);
  }
  // a few coloured panels on balcony fronts, seeded by the outline so each slab keeps its own scatter
  double sum = 0;
  for (const P2& p : ring) sum += p.x * 7.1 + p.z * 3.3;
  double seed = std::fabs(jsRound(sum * 100)) + 1;
  auto rnd = [&]() { seed = std::fmod(seed * 16807, 2147483647.0); return seed / 2147483647.0; };
  for (int i = 0; i < n; i++) {
    const P2 a = ring[i], bb = ring[(i + 1) % n];
    const double L = jsHypot({bb.x - a.x, bb.z - a.z});
    if (L < 8) continue;
    const double tx = (bb.x - a.x) / L, tz = (bb.z - a.z) / L, nx = tz, nz = -tx;
    const int bays = (int)std::floor(L / mullion), floors = (int)std::floor((H - podium) / floorH);
    for (int f = 1; f < floors; f++) for (int k = 0; k < bays; k++) {
      if (rnd() > panelShare) continue;
      const double u = (k + 0.5) * (L / bays), y = podium + f * floorH + panelH / 2;
      const std::string pc = panelColours[(size_t)std::floor(rnd() * panelColours.size())];
      boxAlong(out, a.x + tx * u + nx * 0.4, y, a.z + tz * u + nz * 0.4, (L / bays) * 0.45, panelH / 2, 0.1, jsAtan2(-tz, tx), hex(pc), 0);
    }
  }
}

// ---------------------------------------------------------------- Tour Mirabeau (photo-towers.ts:173)
namespace mirabeau_ts {  // MIRABEAU
inline constexpr double wings = 66, core = 74, coreInset = 6, floorH = 3.3, band = 0.36, mullion = 1.6;
inline const std::string spandrel = "#c9ccce", glass = "#4d5f6c";
}  // namespace mirabeau_ts

// photo-towers.ts:177 — tourMirabeau
inline void tourMirabeau(MeshBuilder& out, const Fit& fit) {
  using namespace mirabeau_ts;
  std::optional<Ring> ring;
  if (fit.ring) ring = simplifyRing(*fit.ring, 1.2, 0.04);
  const TowerFace face = F(FaceKind::bands, spandrel, glass, mullion, band, floorH, 0.3, "metal");
  Fit f2 = fit; f2.ring = ring;
  TowerSpec s;
  s.height = wings; s.roof = hex("#7d7f80");
  BaseSpec b; b.height = 4.5; b.face = F(FaceKind::curtain, "#5d6266", "#2d3439", 2, 0.15, 4.5, 0.1, "metal"); s.base = b;
  Tier t1; t1.to = wings; t1.face = face;
  Tier t2; t2.to = core; t2.inset = coreInset; t2.face = blankFace("#b9bcbe", "metal");
  s.tiers = {t1, t2};
  Crown c; c.kind = "parapet"; c.height = 1.0; c.colour = hex("#d4d6d8"); c.material = "metal";
  s.crown = c;
  tower(out, f2, s);
}

// ---------------------------------------------------------------- Tour Mattei (photo-towers.ts:191)
namespace mattei_ts {  // MATTEI
inline constexpr double height = 59, podium = 7.5, floorH = 3.2;
inline const std::string black = "#121417", glass = "#0d1114", stone = "#d8d2c2";
inline constexpr double frontBearing = 225;  // the lettered front faces this world bearing (Rue de Bercy, south-west)
inline constexpr double signH = 2.6, signBelow = 3.6, signAlong = 0.22;
inline const std::string signText = "MATTEI";
}  // namespace mattei_ts

// photo-towers.ts:201 — tourMattei
inline void tourMattei(MeshBuilder& out, const Fit& fit) {
  using namespace mattei_ts;
  const Ring ring = towerRing(fit);
  const double H = (fit.height > 0.6 * height && fit.height < 1.6 * height) ? fit.height : height;
  Fit f2 = fit; f2.ring = ring;
  TowerSpec s;
  s.height = height; s.roof = hex("#4d4f52");
  BaseSpec b; b.height = podium; b.face = F(FaceKind::bands, stone, "#2a2f33", 2.4, 0.55, podium / 2, 0.2, "concrete"); s.base = b;
  Tier t; t.to = 1; t.face = F(FaceKind::curtain, black, glass, 1.5, 0.1, floorH, 0.08, "metal"); s.tiers = {t};
  CornicePlace cp; cp.at = podium; cp.depth = 0.4; cp.height = 0.6; cp.colour = hex(stone); s.cornices = {cp};
  Crown c; c.kind = "parapet"; c.height = 1.2; c.colour = hex(black); c.material = "metal"; s.crown = c;
  tower(out, f2, s);
  const int e = frontEdge(ring, localDir(fit, frontBearing));
  SignSpec sp;
  sp.type = "flat"; sp.text = signText; sp.h = signH; sp.face = "grotesque"; sp.weight = "bold"; sp.lit = "self";
  sp.colour = Rgb{0.96, 0.96, 0.95}; sp.tracking = 0.08;
  SignPlace where; where.ring = ring; where.edge = e; where.y = H - signBelow; where.along = signAlong;
  sign(out, sp, where);
}

}  // namespace batch9_photo_towers

}  // namespace geo
