// landmarks/sf/first-harrison.ts — sailorsUnionPacific, oneRinconSouth, oneRinconNorth, oneRinconPodium, moderaRinconHill, harrison511.
// Line-by-line; `// first-harrison.ts:N` tags. The sign() call is a documented no-op (signage side channel, as signage.hpp).
// File-local names in geo::sf_first_harrison_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "fit.hpp"
#include "sf_ec4_helpers.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "signage.hpp"

namespace geo {
namespace sf_first_harrison_ts {

using sf_ec4_ts::orientedBox;
using sf_ec4_ts::outward;
using sf_ec4_ts::walls;
using W = std::vector<std::array<double, 2>>;

// first-harrison.ts:33 area / :34 ccw / :35 local
inline double area(const Ring& r) { double a = 0; for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; } return a / 2; }
inline Ring ccw(const Ring& r) { if (area(r) > 0) return r; Ring o = r; std::reverse(o.begin(), o.end()); return o; }
inline Ring local(const W& w, double cx, double cz) { Ring r; for (const auto& p : w) r.push_back({p[0] - cx, p[1] - cz}); return ccw(r); }
// :37 facing — the ring's edges whose outward normal lies within ~45 degrees of (nx, nz)
inline std::vector<int> facing(const Ring& r, double nx, double nz) {
  std::vector<int> o;
  for (size_t i = 0; i < r.size(); i++) { const P2 q = outward(r, (int)i); if (q.x * nx + q.z * nz > 0.7) o.push_back((int)i); }
  return o;
}
// :38 others
inline std::vector<int> others(const Ring& r, const std::vector<int>& no) {
  std::vector<int> o;
  for (size_t i = 0; i < r.size(); i++) if (std::find(no.begin(), no.end(), (int)i) == no.end()) o.push_back((int)i);
  return o;
}
inline double edgeLen(const Ring& r, int i) { const P2 a = r[i], b = r[(i + 1) % r.size()]; return jsHypot({b.x - a.x, b.z - a.z}); }  // :113

// a TowerFace spec with NAN for the fields the TS literal leaves out
inline TowerFace fc(FaceKind kind, const char* material, const Rgb& wall, double pitch, double floor, double solid, double depth, const Rgb* glass) {
  TowerFace f; f.kind = kind; f.material = material; f.wall = wall;
  if (glass) f.glass = *glass;
  if (!std::isnan(pitch)) f.pitch = pitch;
  if (!std::isnan(floor)) f.floor = floor;
  if (!std::isnan(solid)) f.solid = solid;
  if (!std::isnan(depth)) f.depth = depth;
  return f;
}
constexpr double NA = NAN;

constexpr double S2 = 0.7071067811865476;  // Math.SQRT1_2
constexpr double SE0 = S2, SE1 = -S2, NE0 = S2, NE1 = S2;  // :43

constexpr double SU_CX = 1670, SU_CZ = -717;  // :48
inline W su_w() {  // :49
  W w = {{1640.7, -718.1}, {1667.2, -745}, {1670.8, -741.5}, {1671.8, -742.6}, {1676.1, -738.4}, {1676.5, -738.9}, {1678.1, -738.3},
         {1680.7, -736.4}, {1683.1, -734.2}, {1685.1, -731.9}, {1687.4, -728.3}, {1687.5, -727.2}, {1692, -722.7}, {1693.9, -724.6}, {1700.1, -718.5},
         {1694.5, -712.8}, {1695.1, -712.2}, {1690.2, -707.2}, {1693.8, -703.6}, {1681.1, -690.8}, {1676.9, -695}, {1670.7, -688.6}};
  for (int i : {0, 1}) w[i] = {w[i][0] + 2.5 * NE0, w[i][1] + 2.5 * NE1};  // :53
  return w;
}

// first-harrison.ts:60 sailorsUnionPacific
inline void sailorsUnionPacific(MeshBuilder& out, const Fit& fit) {
  const double conc = surfaceTag("concrete");
  const Rgb CREAM{0.9, 0.87, 0.8}, CREAM_SHADE{0.8, 0.77, 0.7}, STEEL_GLASS{0.2, 0.23, 0.26};
  const Ring ring = local(su_w(), SU_CX, SU_CZ);
  const std::vector<int> front = facing(ring, SE0, SE1);
  const std::vector<int> rest = others(ring, front);
  const double G = 4.2, TOP = 15.8, FRONT_TOP = 17.6;
  faceBand(out, ring, 0, G, fc(FaceKind::punched, "concrete", CREAM, 3.4, G, 0.6, NA, &STEEL_GLASS), &rest);  // :68
  faceBand(out, ring, G, TOP, fc(FaceKind::bands, "concrete", CREAM, NA, 3.86, 0.5, NA, &STEEL_GLASS), &rest);  // :69
  walls(out, ring, TOP, TOP + 1, CREAM, conc);
  walls(out, insetRing(ring, -0.08), G - 0.3, G, CREAM_SHADE, conc);
  faceBand(out, ring, 0, FRONT_TOP, fc(FaceKind::fins, "concrete", CREAM, 2.2, FRONT_TOP, 0.45, 0.9, &STEEL_GLASS), &front);  // :73
  for (int i : front) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = outward(ring, i);
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    orientedBox(out, (a.x + b.x) / 2 + o.x * 0.5, FRONT_TOP + 0.4, (a.z + b.z) / 2 + o.z * 0.5, L / 2 + 0.3, 0.4, 0.55, (b.x - a.x) / L, (b.z - a.z) / L, CREAM, conc);
  }
  capPolygonWithHoles(out, {ring}, TOP + 1, {0.62, 0.61, 0.58}, 0);  // :78
  int e = front[0];  // :80
  for (int i : front) e = edgeLen(ring, i) > edgeLen(ring, e) ? i : e;
  const P2 a = ring[e], b = ring[(e + 1) % ring.size()], o = outward(ring, e);
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L, mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2;
  const double g = fit.groundAt ? jsMax(0, fit.groundAt(mx + o.x * 4, mz + o.z * 4)) : 0;
  for (int k = 0; k < 4; k++) orientedBox(out, mx + o.x * (1.2 + (3 - k) * 0.45), g + (k + 0.5) * 0.17, mz + o.z * (1.2 + (3 - k) * 0.45), 3.4, (k + 0.5) * 0.17, 0.23, ux, uz, CREAM_SHADE, conc);  // :85
  orientedBox(out, mx + o.x * 0.95, g + 0.7 + 1.5, mz + o.z * 0.95, 1.6, 1.5, 0.05, ux, uz, {0.16, 0.14, 0.12}, 0);
  {  // :82
    SignSpec ss; ss.type = "flat"; ss.text = "SAILORS' UNION OF THE PACIFIC"; ss.h = 0.55; ss.face = "grotesque"; ss.colour = Rgb{0.25, 0.27, 0.32}; ss.lit = "none";
    sign(out, ss, signPoint(mx + o.x * 1.0, g + 5.2, mz + o.z * 1.0, jsAtan2(o.x, o.z)));
  }
}

const Rgb SEA{0.32, 0.56, 0.56};  // :96
const Rgb SEA_DEEP{0.24, 0.44, 0.46};
const Rgb WHITE{0.93, 0.93, 0.91};

// first-harrison.ts:99 balconies
inline TowerFace balconies(const Rgb& glass) { return fc(FaceKind::bands, "metal", {0.82, 0.86, 0.86}, NA, 3.2, 0.14, NA, &glass); }

constexpr double ORH_S_CX = 1746, ORH_S_CZ = -807;  // :101
inline W orh_s_w() {
  return {{1731.1, -806.9}, {1733.6, -809.3}, {1737.1, -812.6}, {1740.9, -816.3}, {1744.3, -819.5}, {1746.5, -820.5}, {1749.1, -821.6},
          {1751.1, -822}, {1762.2, -810.6}, {1758.3, -803.2}, {1752.8, -796.7}, {1748.2, -793.4}, {1743.2, -791.3}, {1739.2, -791.2}, {1735.8, -791.8},
          {1733.6, -794}, {1732.2, -797}, {1731.9, -801}, {1733.7, -804.8}};
}
constexpr double ORH_N_CX = 1754, ORH_N_CZ = -731;  // :106
inline W orh_n_w() {
  return {{1737.6, -727.2}, {1740.1, -731.8}, {1743.3, -736.2}, {1746, -739.1}, {1750.9, -743.4}, {1754.8, -744.8}, {1757.9, -745.7},
          {1762.4, -745.7}, {1765.6, -744.5}, {1767.5, -741.7}, {1768.2, -739.1}, {1767.6, -733.9}, {1767.5, -731.8}, {1769.8, -728.9}, {1767.4, -726.4},
          {1763.5, -722.6}, {1754.4, -717.8}, {1749.6, -715.2}};
}

// first-harrison.ts:117 rinconTower — lobby, balconied shaft, two setbacks, the white blade, a crown
inline void rinconTower(MeshBuilder& out, const Ring& ring, double H, bool drum) {
  const double metal = surfaceTag("metal"), conc = surfaceTag("concrete");
  const double LOBBY = 8, S1 = H * 0.84, S2v = H * 0.93;
  faceBand(out, ring, 0, LOBBY, fc(FaceKind::curtain, "metal", WHITE, 2.2, LOBBY / 2, NA, NA, &SEA_DEEP));
  faceBand(out, ring, LOBBY, S1, balconies(SEA));
  capPolygonWithHoles(out, {ring}, S1, {0.5, 0.52, 0.52}, 0);
  const Ring r2 = insetRing(ring, 1.6), r3 = insetRing(ring, 3.2);
  faceBand(out, r2, S1, S2v, balconies(SEA));
  capPolygonWithHoles(out, {r2}, S2v, {0.5, 0.52, 0.52}, 0);
  faceBand(out, r3, S2v, H, balconies(SEA_DEEP));
  capPolygonWithHoles(out, {r3}, H, {0.45, 0.47, 0.48}, 0);
  int e = 0;  // :129
  for (size_t i = 1; i < ring.size(); i++) if (edgeLen(ring, (int)i) > edgeLen(ring, e)) e = (int)i;
  {
    const P2 a = ring[e], b = ring[(e + 1) % ring.size()], o = outward(ring, e);
    const double L = edgeLen(ring, e);
    orientedBox(out, (a.x + b.x) / 2 + o.x * 0.35, (H + 12) / 2, (a.z + b.z) / 2 + o.z * 0.35, jsMin(2.4, L * 0.15), (H + 12) / 2, 0.45, (b.x - a.x) / L, (b.z - a.z) / L, WHITE, conc);
  }
  for (size_t i = 0; i < ring.size(); i++) {  // :133
    const P2 p = ring[i];
    const double turn = outward(ring, (int)i).x * outward(ring, (int)((i + ring.size() - 1) % ring.size())).x + outward(ring, (int)i).z * outward(ring, (int)((i + ring.size() - 1) % ring.size())).z;
    if (turn < 0.5) box(out, p.x, S1 / 2, p.z, 0.35, S1 / 2, 0.35, WHITE, conc);
  }
  double cx = 0, cz = 0;
  for (const P2& p : r3) { cx += p.x; cz += p.z; }
  cx /= r3.size(); cz /= r3.size();
  double rad = INFINITY;
  for (const P2& p : r3) rad = jsMin(rad, jsHypot({p.x - cx, p.z - cz}));
  if (drum) {  // :140
    prism(out, cx, cz, H, H + 7, rad * 0.8, 24, SEA_DEEP, surfaceTag("glass"));
    prism(out, cx, cz, H + 7, H + 7.6, rad * 0.8 + 0.25, 24, WHITE, metal);
  } else {
    faceBand(out, insetRing(r3, 0.3), H, H + 6, fc(FaceKind::fins, "metal", WHITE, 1.6, 6, 0.35, 0.4, &SEA_DEEP));
  }
}

// first-harrison.ts:150 oneRinconSouth / :151 oneRinconNorth
inline void oneRinconSouth(MeshBuilder& out, const Fit&) { rinconTower(out, local(orh_s_w(), ORH_S_CX, ORH_S_CZ), 195, true); }
inline void oneRinconNorth(MeshBuilder& out, const Fit&) { rinconTower(out, local(orh_n_w(), ORH_N_CX, ORH_N_CZ), 165, false); }

constexpr double ORH_P_CX = 1738, ORH_P_CZ = -770;  // :154
inline W orh_p_w() {
  return {{1694.4, -771}, {1702, -778.6}, {1704.5, -776.2}, {1715.1, -786.8}, {1715.9, -786}, {1718.7, -788.8}, {1724.1, -794.2}, {1724.8, -793.5},
          {1727.8, -796.5}, {1725.7, -798.6}, {1729, -801.9}, {1727.9, -803}, {1728.3, -804.2}, {1731.1, -806.9}, {1733.6, -809.3}, {1737.1, -812.6},
          {1740.9, -816.3}, {1744.3, -819.5}, {1746.5, -820.5}, {1749.1, -821.6}, {1751.1, -822}, {1755.4, -826.4}, {1781.6, -800.5}, {1751.5, -771.2},
          {1761.9, -760.9}, {1755.9, -755.1}, {1757.4, -753.6}, {1759.5, -755.5}, {1776.6, -738.1}, {1773.4, -734.9}, {1774.6, -733.6}, {1769.8, -728.9},
          {1767.4, -726.4}, {1763.5, -722.6}, {1754.4, -717.8}, {1749.6, -715.2}, {1737.6, -727.2}, {1730.9, -733.8}, {1732.9, -735.2}, {1717.5, -750.4},
          {1703.6, -764.2}, {1702.4, -763}};
}

// first-harrison.ts:164 oneRinconPodium
inline void oneRinconPodium(MeshBuilder& out, const Fit&) {
  const Rgb STONE{0.84, 0.82, 0.77};
  const Ring ring = local(orh_p_w(), ORH_P_CX, ORH_P_CZ);
  Ring tower;
  for (const auto& p : orh_s_w()) tower.push_back({p[0] - ORH_P_CX, p[1] - ORH_P_CZ});
  for (const auto& p : orh_n_w()) tower.push_back({p[0] - ORH_P_CX, p[1] - ORH_P_CZ});
  auto on = [&](const P2& p) -> bool { for (const P2& q : tower) if (jsHypot({q.x - p.x, q.z - p.z}) < 0.3) return true; return false; };  // :168
  std::vector<int> edges;
  for (size_t i = 0; i < ring.size(); i++) if (!(on(ring[i]) && on(ring[(i + 1) % ring.size()]))) edges.push_back((int)i);
  const double H = 11;
  const Rgb g1{0.22, 0.3, 0.32};
  faceBand(out, ring, 0, 4.4, fc(FaceKind::curtain, "granite", STONE, 2.4, 4.4, NA, NA, &SEA_DEEP), &edges);  // :171
  faceBand(out, ring, 4.4, H, fc(FaceKind::punched, "granite", STONE, 2.6, 3.3, 0.45, NA, &g1), &edges);
  for (int i : edges) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = outward(ring, i);
    const double L = edgeLen(ring, i);
    if (L < 1) continue;
    orientedBox(out, (a.x + b.x) / 2 + o.x * 0.25, 4.5, (a.z + b.z) / 2 + o.z * 0.25, L / 2, 0.12, 0.3, (b.x - a.x) / L, (b.z - a.z) / L, WHITE, surfaceTag("concrete"));
    orientedBox(out, (a.x + b.x) / 2 + o.x * 0.1, H + 0.5, (a.z + b.z) / 2 + o.z * 0.1, L / 2, 0.5, 0.15, (b.x - a.x) / L, (b.z - a.z) / L, STONE, surfaceTag("granite"));
  }
  capPolygonWithHoles(out, {ring}, H, {0.34, 0.44, 0.3}, 0);  // :182
}

constexpr double MOD_CX = 1628, MOD_CZ = -768.5;  // :186

// first-harrison.ts:195 moderaRinconHill
inline void moderaRinconHill(MeshBuilder& out, const Fit&) {
  const Rgb PANEL{0.82, 0.82, 0.8}, BRONZE{0.17, 0.16, 0.15}, DARK_STONE{0.24, 0.24, 0.25};
  const W mod = {{1598.7, -766.4}, {1630, -798}, {1657, -769.9}, {1625.6, -739.3}};
  const Ring ring = local(mod, MOD_CX, MOD_CZ);
  const double G = 4.6, H = G + 7 * 3.1;
  const double panel = surfaceTag("concrete");
  const Rgb g1{0.2, 0.28, 0.3};
  faceBand(out, ring, 0, G, fc(FaceKind::curtain, "granite", DARK_STONE, 3.2, G, NA, NA, &g1));
  faceBand(out, ring, G, H, fc(FaceKind::punched, "concrete", PANEL, 2.1, 3.1, 0.42, NA, &BRONZE));
  walls(out, insetRing(ring, -0.2), H, H + 0.9, PANEL, panel);
  capPolygonWithHoles(out, {insetRing(ring, -0.2)}, H + 0.9, {0.55, 0.55, 0.54}, 0);
  for (size_t i = 0; i < ring.size(); i++) {  // :206
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = outward(ring, (int)i);
    const double L = edgeLen(ring, (int)i), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
    for (double t : {0.2, 0.5, 0.8}) {
      const double x = a.x + ux * L * t + o.x * 0.45, z = a.z + uz * L * t + o.z * 0.45;
      orientedBox(out, x, (G + 0.4 + H) / 2, z, 1.5, (H - G - 0.4) / 2, 0.45, ux, uz, PANEL, panel);
      for (int f = 0; f < 7; f++) orientedBox(out, x + o.x * 0.47, G + 0.4 + f * 3.1 + 1.45, z + o.z * 0.47, 1.05, 1.1, 0.02, ux, uz, BRONZE, surfaceTag("glass"));
    }
  }
  P2 c = ring[0];  // :214
  for (const P2& p : ring) c = (p.x - p.z > c.x - c.z) ? p : c;
  box(out, c.x, G / 2, c.z, 1.2, G / 2, 1.2, DARK_STONE, surfaceTag("granite"));
}

constexpr double H511_CX = 1672, H511_CZ = -827.5;  // :203

// first-harrison.ts:208 harrison511
inline void harrison511(MeshBuilder& out, const Fit&) {
  const Rgb LOFT_WHITE{0.93, 0.93, 0.9};
  const W h511 = {{1646.4, -817.5}, {1654.5, -825.6}, {1654.3, -825.8}, {1678.9, -850.2}, {1680.6, -848.4}, {1684.1, -851.9}, {1695.5, -840.5},
                  {1695.1, -840}, {1697.7, -837.4}, {1694.9, -834.6}, {1692.3, -837.2}, {1659.4, -804.5}};
  const Ring ring = local(h511, H511_CX, H511_CZ);
  const double H = 11.4, conc = surfaceTag("concrete");
  const Rgb g1{0.26, 0.3, 0.32};
  faceBand(out, ring, 0, H, fc(FaceKind::punched, "concrete", LOFT_WHITE, 4.4, 3.8, 0.28, NA, &g1));
  for (size_t i = 0; i < ring.size(); i++) {  // :214
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()], o = outward(ring, (int)i);
    const double L = edgeLen(ring, (int)i), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
    if (L < 5) continue;
    for (int f = 0; f < 3; f++) for (double dy : {0.33, 0.66}) {
      const double y = f * 3.8 + 3.8 * (0.14 + 0.72 * dy);
      orientedBox(out, (a.x + b.x) / 2 + o.x * 0.06, y, (a.z + b.z) / 2 + o.z * 0.06, L / 2 - 0.5, 0.03, 0.03, ux, uz, LOFT_WHITE, 0);
    }
  }
  walls(out, insetRing(ring, -0.15), H, H + 0.8, LOFT_WHITE, conc);
  capPolygonWithHoles(out, {insetRing(ring, -0.15)}, H + 0.8, {0.6, 0.6, 0.58}, 0);
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "sailorsUnionPacific") sailorsUnionPacific(out, f);
  else if (k == "oneRinconSouth") oneRinconSouth(out, f);
  else if (k == "oneRinconNorth") oneRinconNorth(out, f);
  else if (k == "oneRinconPodium") oneRinconPodium(out, f);
  else if (k == "moderaRinconHill") moderaRinconHill(out, f);
  else if (k == "harrison511") harrison511(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) {
  return k == "sailorsUnionPacific" || k == "oneRinconSouth" || k == "oneRinconNorth" || k == "oneRinconPodium" || k == "moderaRinconHill" || k == "harrison511";
}

}  // namespace sf_first_harrison_ts
}  // namespace geo
