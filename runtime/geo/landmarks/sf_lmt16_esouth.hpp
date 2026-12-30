// lmT16: sf/embarcadero-south.ts oneSteuartLane, towersAtRincon, steuartGravelGardens. Line-by-line; names live in geo::lmt16::esouth_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt16 {
namespace esouth_ts {

using PtList = std::vector<std::array<double, 2>>;
// embarcadero-south.ts:107 rp
inline Ring rp(const PtList& pts) {
  Ring r;
  for (const auto& p : pts) r.push_back({p[0] - 1720.0, p[1] - (-113.0)});
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  if (!(a > 0)) std::reverse(r.begin(), r.end());
  return r;
}
inline TowerFace face(FaceKind k, const Rgb& wall, const std::optional<Rgb>& glass, const char* mat) { TowerFace f; f.kind = k; f.wall = wall; f.glass = glass; f.material = mat ? mat : ""; return f; }
inline void capPoly(MeshBuilder& out, const Ring& r, double y, const Rgb& c, double tag) { capPolygon(out, r, y, c, tag); }

inline const std::vector<Ring>& RINCON_PODIUM() { static const std::vector<Ring> v = {
  rp({{1709, -81}, {1725, -65}, {1744, -83}, {1732, -95}, {1737, -101}, {1737, -115}, {1733, -119}, {1746, -131}, {1736, -141}, {1722, -128}, {1715, -134}, {1703, -134}, {1697, -128}, {1684, -141}, {1667, -123}, {1682, -107}, {1706, -131}, {1715, -124}, {1713, -122}, {1718, -116}, {1723, -111}, {1733, -110}, {1733, -105}}),
  rp({{1695, -152}, {1724, -153}, {1727, -155}, {1712, -169}}),
  rp({{1755, -94}, {1771, -111}, {1760, -122}, {1758, -120}, {1758, -103}})}; return v; }
inline const std::vector<Ring>& RINCON_TOWERS() { static const std::vector<Ring> v = {
  rp({{1684, -141}, {1697, -128}, {1703, -134}, {1715, -134}, {1722, -128}, {1736, -141}, {1724, -153}, {1712, -154}, {1704, -154}, {1695, -152}}),
  rp({{1746, -131}, {1733, -119}, {1737, -115}, {1737, -101}, {1732, -95}, {1744, -83}, {1755, -94}, {1758, -103}, {1758, -120}})}; return v; }
inline const std::vector<Ring>& RINCON_COURT() { static const std::vector<Ring> v = {
  rp({{1723, -111}, {1733, -105}, {1709, -81}, {1707, -83}, {1709, -93}, {1715, -97}, {1717, -104}}),
  rp({{1713, -122}, {1706, -115}, {1698, -113}, {1694, -108}, {1682, -107}, {1706, -131}, {1711, -132}, {1715, -124}})}; return v; }

inline const std::vector<PtList>& GRAVEL_BEDS() { static const std::vector<PtList> v = {
  {{1809.9, -196.7}, {1825.3, -181.0}, {1828.0, -183.6}, {1822.4, -189.2}, {1824.8, -191.5}, {1821.0, -195.4}, {1814.9, -201.6}},
  {{1839.5, -185.0}, {1829.5, -175.3}, {1826.0, -178.9}, {1832.1, -184.7}, {1806.0, -211.7}, {1812.6, -218.1}, {1822.9, -207.5}, {1828.3, -199.3}, {1835.8, -190.1}}}; return v; }

// embarcadero-south.ts:49
inline void oneSteuartLane(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = fit.height > 30 && fit.height < 120 ? fit.height : 67;
  TowerFace GLASS = face(FaceKind::fins, {0.9, 0.9, 0.88}, Rgb{0.42, 0.55, 0.6}, "metal"); GLASS.floor = 3.3; GLASS.pitch = 1.6; GLASS.solid = 0.12; GLASS.depth = 0.25;
  TowerFace BASE = face(FaceKind::curtain, {0.8, 0.8, 0.78}, Rgb{0.18, 0.22, 0.25}, nullptr); BASE.pitch = 3;
  faceBand(out, ring, 0, 6, BASE);
  capPoly(out, ring, 6, {0.8, 0.8, 0.78}, 0);
  const double blocks = jsMax(3, jsRound((H - 6) / 11));
  const double step = (H - 6) / blocks;
  for (int k = 0; k < blocks; k++) {
    const double dx = (k % 2 ? 1 : -1) * 1.1 * (k % 3 == 2 ? 0.4 : 1), dz = (k % 2 ? -0.6 : 0.6);
    Ring r, r2;
    for (const P2& p : ring) r.push_back({p.x * 0.97 + dx, p.z * 0.97 + dz});
    const double y0 = 6 + k * step, y1 = y0 + step;
    faceBand(out, r, y0, y1 - 0.35, GLASS);
    for (const P2& p : r) r2.push_back({p.x * 1.01, p.z * 1.01});
    { TowerFace f = face(FaceKind::blank, {0.92, 0.92, 0.9}, std::nullopt, "concrete"); faceBand(out, r2, y1 - 0.35, y1, f); }
    capPoly(out, r2, y1, {0.88, 0.88, 0.86}, 0);
  }
}

// embarcadero-south.ts:96
inline void towersAtRincon(MeshBuilder& out, const Fit&) {
  const Rgb GRANITE{0.8, 0.79, 0.76}, PALE{0.86, 0.86, 0.84};
  const double conc = surfaceTag("concrete");
  const double PODIUM_H = 22;
  for (const Ring& ring : RINCON_PODIUM()) {
    { TowerFace f = face(FaceKind::fins, GRANITE, Rgb{0.18, 0.2, 0.22}, "concrete"); f.pitch = 6; f.solid = 0.3; f.depth = 0.6; faceBand(out, ring, 0, 6, f); }
    { TowerFace f = face(FaceKind::bands, GRANITE, Rgb{0.3, 0.36, 0.42}, "concrete"); f.floor = 4; f.solid = 0.6; faceBand(out, ring, 6, PODIUM_H, f); }
    capPoly(out, ring, PODIUM_H, {0.6, 0.6, 0.58}, 0);
  }
  for (const Ring& ring : RINCON_COURT()) {
    { TowerFace f = face(FaceKind::curtain, {0.8, 0.8, 0.78}, Rgb{0.3, 0.38, 0.42}, nullptr); f.pitch = 2; faceBand(out, ring, 0, 3.5, f); }
    capPoly(out, ring, 3.5, {0.62, 0.6, 0.57}, 0);
  }
  const auto shrink = [&](const Ring& ring, double d) {
    double cx = 0, cz = 0;
    for (const P2& p : ring) cx += p.x;
    for (const P2& p : ring) cz += p.z;
    cx /= ring.size(); cz /= ring.size();
    Ring o;
    for (const P2& p : ring) { const double L = jsOr1(jsHypot({p.x - cx, p.z - cz})); const double k = jsMax(0.2, (L - d) / L); o.push_back({cx + (p.x - cx) * k, cz + (p.z - cz) * k}); }
    return o;
  };
  TowerFace BAND = face(FaceKind::bands, PALE, Rgb{0.42, 0.47, 0.52}, "concrete"); BAND.floor = 3; BAND.solid = 0.6;
  for (const Ring& ring : RINCON_TOWERS()) {
    faceBand(out, ring, PODIUM_H, 76, BAND);
    for (double y = PODIUM_H + 3; y < 76; y += 3) {
      const Ring lip = shrink(ring, -1.1);
      TowerFace f = face(FaceKind::blank, PALE, std::nullopt, "concrete");
      faceBand(out, lip, y, y + 0.22, f);
    }
    const Ring t1 = shrink(ring, 3), t2 = shrink(ring, 6);
    capPoly(out, ring, 76, PALE, 0);
    faceBand(out, t1, 76, 84, BAND);
    capPoly(out, t1, 84, PALE, 0);
    { TowerFace f = face(FaceKind::curtain, PALE, Rgb{0.32, 0.4, 0.45}, nullptr); f.pitch = 1.6; faceBand(out, t2, 84, 90, f); }
    capPoly(out, t2, 90, {0.7, 0.7, 0.68}, 0);
    double cx = 0, cz = 0;
    for (const P2& p : ring) cx += p.x;
    for (const P2& p : ring) cz += p.z;
    cx /= ring.size(); cz /= ring.size();
    prism(out, cx, cz, 90, 93, 4, 20, {0.3, 0.36, 0.4}, surfaceTag("glass"));
    prism(out, cx, cz, 93, 93.6, 4.4, 20, PALE, conc);
    prism(out, cx, cz, 93.6, 101, 0.25, 8, {0.6, 0.6, 0.6}, surfaceTag("metal"), 0.05);
  }
}

// embarcadero-south.ts:160
inline void steuartGravelGardens(MeshBuilder& out, const Fit& fit) {
  const size_t v0 = out.positions.size();
  const double Cx = 1822, Cz = -195;
  const Rgb BLACK{0.13, 0.13, 0.14}, CAP{0.24, 0.23, 0.22}, GRAVEL{0.48, 0.47, 0.44};
  const double granite = surfaceTag("granite");
  for (const PtList& bed : GRAVEL_BEDS()) {
    Ring ring;
    for (const auto& p : bed) ring.push_back({p[0] - Cx, p[1] - Cz});
    double a = 0;
    for (size_t i = 0; i < ring.size(); i++) { const P2 p = ring[i], q = ring[(i + 1) % ring.size()]; a += p.x * q.z - q.x * p.z; }
    Ring ccw = ring;
    if (!(a > 0)) std::reverse(ccw.begin(), ccw.end());
    capPoly(out, ccw, 0.08, GRAVEL, surfaceTag("rock"));
    for (size_t i = 0; i < ccw.size(); i++) {
      const P2 p = ccw[i], q = ccw[(i + 1) % ccw.size()];
      const double L = jsHypot({q.x - p.x, q.z - p.z});
      if (L < 2.5 || i % 3 == 2) continue;
      const double ux = (q.x - p.x) / L, uz = (q.z - p.z) / L, mx = (p.x + q.x) / 2, mz = (p.z + q.z) / 2;
      const double ang = jsAtan2(uz, ux);
      const auto part = [&](double h, double y, double w, const Rgb& c) {
        const double hx = L / 2 - 0.3, hz = w;
        const double cs = jsCos(ang), sn = jsSin(ang);
        const auto P = [&](double sx, double sy, double sz) -> V3 { return {mx + cs * hx * sx - sn * hz * sz, y + h * (sy + 1) / 2, mz + sn * hx * sx + cs * hz * sz}; };
        out.quad({{P(-1, 1, -1), P(1, 1, -1), P(1, 1, 1), P(-1, 1, 1)}}, {0, 1, 0}, UVQ, c, granite);
        out.quad({{P(-1, -1, 1), P(1, -1, 1), P(1, 1, 1), P(-1, 1, 1)}}, {-sn, 0, cs}, UVQ, c, granite);
        out.quad({{P(1, -1, -1), P(-1, -1, -1), P(-1, 1, -1), P(1, 1, -1)}}, {sn, 0, -cs}, UVQ, c, granite);
        out.quad({{P(1, -1, 1), P(1, -1, -1), P(1, 1, -1), P(1, 1, 1)}}, {cs, 0, sn}, UVQ, c, granite);
        out.quad({{P(-1, -1, -1), P(-1, -1, 1), P(-1, 1, 1), P(-1, 1, -1)}}, {-cs, 0, -sn}, UVQ, c, granite);
      };
      part(0.42, 0, 0.22, BLACK);
      part(0.06, 0.42, 0.28, CAP);
    }
  }
  const double lamps[4][2] = {{1818, -186}, {1830, -192}, {1811, -207}, {1826, -176}};
  for (const auto& l : lamps) {
    const double lx = l[0] - Cx, lz = l[1] - Cz;
    prism(out, lx, lz, 0, 4.2, 0.07, 8, BLACK, surfaceTag("metal"));
    prism(out, lx, lz, 4.2, 4.9, 0.12, 12, BLACK, surfaceTag("metal"), 0.45);
    prism(out, lx, lz, 4.9, 4.95, 0.45, 12, {0.95, 0.93, 0.85}, 0);
    box(out, lx, 0.1, lz, 0.25, 0.1, 0.25, BLACK, 0);
  }
  // embarcadero-plaza.ts:75 drapeOn
  if (fit.groundAt) for (size_t i = v0; i < out.positions.size(); i += 3) out.positions[i + 1] += fit.groundAt(out.positions[i], out.positions[i + 2]);
}

}  // namespace esouth_ts

inline bool hasEsouth(const std::string& k) { return k == "oneSteuartLane" || k == "towersAtRincon" || k == "steuartGravelGardens"; }
inline bool buildEsouth(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "oneSteuartLane") esouth_ts::oneSteuartLane(out, fit);
  else if (k == "towersAtRincon") esouth_ts::towersAtRincon(out, fit);
  else if (k == "steuartGravelGardens") esouth_ts::steuartGravelGardens(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
