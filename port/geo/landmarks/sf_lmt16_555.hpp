// lmT16: sf/five-five-five-california.ts (fiveFiveFiveCalifornia). Line-by-line; `// five-five-five-california.ts:N` tags.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmt16 {
namespace f555_ts {

inline const Rgb STONE{0.25, 0.12, 0.1};  // five-five-five-california.ts:11
inline const Rgb SHADE{0.16, 0.08, 0.065};
inline const Rgb GLASS_C{0.13, 0.115, 0.12};
inline const Rgb ROOF_C{0.3, 0.29, 0.29};
inline double G() { return surfaceTag("granite"); }
inline double W() { return surfaceTag("glass"); }
inline constexpr double BAY = 3.7;
inline constexpr double FLOOR = 4.1;
inline constexpr double DEEP = 0.62;
inline constexpr double TIP = 0.17;

struct Profile { Ring pts; std::vector<bool> stone; double bay = 0; };  // five-five-five-california.ts:26

// five-five-five-california.ts:32
inline Profile serrate(const Ring& ring) {
  Profile pr;
  double bayUsed = BAY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.2) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double nx = tz;
    const double nz = -tx;
    const auto at = [&](double u, double o) -> P2 { return {a.x + tx * u + nx * o, a.z + tz * u + nz * o}; };
    if (L < BAY) { pr.pts.push_back(at(0, 0)); pr.stone.push_back(true); continue; }
    const double n = jsMax(1, jsRound(L / BAY));
    const double bw = L / n;
    bayUsed = bw;
    const double q = bw * TIP;
    const double d = bw * DEEP;
    pr.pts.push_back(at(0, 0)); pr.stone.push_back(true);
    for (int k = 0; k < n; k++) {
      const double u0 = k * bw;
      const double mid = u0 + bw / 2;
      const double t0 = u0 + q;
      const double t1 = u0 + bw - q;
      pr.pts.push_back(at(t0, 0)); pr.stone.push_back(true);
      pr.pts.push_back(at(t0 + (mid - t0) * 0.5, -d * 0.5)); pr.stone.push_back(false);
      pr.pts.push_back(at(mid, -d)); pr.stone.push_back(false);
      pr.pts.push_back(at(mid + (t1 - mid) * 0.5, -d * 0.5)); pr.stone.push_back(true);
      pr.pts.push_back(at(t1, 0)); pr.stone.push_back(true);
    }
  }
  pr.bay = bayUsed;
  return pr;
}

// five-five-five-california.ts:68
inline void shaft(MeshBuilder& out, const Profile& p, double y0, double y1, const Rgb& glass, const Rgb& wall, bool allStone = false) {
  const double floors = jsMax(1, jsRound((y1 - y0) / FLOOR));
  for (size_t i = 0; i < p.pts.size(); i++) {
    const P2 a = p.pts[i];
    const P2 b = p.pts[(i + 1) % p.pts.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const V3 n{(b.z - a.z) / L, 0, -(b.x - a.x) / L};
    const bool isStone = allStone || p.stone[i];
    const Rgb& c = isStone ? wall : glass;
    const double u1 = L / (p.bay * 0.5);
    const double v1 = floors;
    out.quad({{{a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}}}, n, {{{0, 0}, {u1, 0}, {u1, v1}, {0, v1}}}, c, isStone ? G() : W());
  }
}

// five-five-five-california.ts:84
inline void crenellations(MeshBuilder& out, const Profile& p, double y, double h) {
  for (size_t i = 0; i < p.pts.size(); i++) {
    if (!p.stone[i]) continue;
    const P2 a = p.pts[i];
    const P2 b = p.pts[(i + 1) % p.pts.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.05) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const V3 n{tz, 0, -tx};
    out.quad({{{a.x, y, a.z}, {b.x, y, b.z}, {b.x, y + h, b.z}, {a.x, y + h, a.z}}}, n, UVQ, STONE, G());
    const double ix = -tz * (p.bay * DEEP * 0.5);
    const double iz = tx * (p.bay * DEEP * 0.5);
    out.quad({{{a.x, y, a.z}, {a.x + ix, y, a.z + iz}, {a.x + ix, y + h, a.z + iz}, {a.x, y + h, a.z}}}, {-tx, 0, -tz}, UVQ, SHADE, G());
    out.quad({{{b.x + ix, y, b.z + iz}, {b.x, y, b.z}, {b.x, y + h, b.z}, {b.x + ix, y + h, b.z + iz}}}, {tx, 0, tz}, UVQ, SHADE, G());
    out.quad({{{a.x, y + h, a.z}, {b.x, y + h, b.z}, {b.x + ix, y + h, b.z + iz}, {a.x + ix, y + h, a.z + iz}}}, {0, 1, 0}, UVQ, STONE, G());
  }
}

// five-five-five-california.ts:107
inline void podium(MeshBuilder& out, const Ring& ring, double y0, double y1) {
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.2) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const V3 n{tz, 0, -tx};
    const auto P = [&](double u, double y, double o) -> V3 { return {a.x + tx * u - tz * o, y, a.z + tz * u + tx * o}; };
    out.quad({{P(0, y0, 0), P(L, y0, 0), P(L, y1, 0), P(0, y1, 0)}}, n, {{{0, 0}, {L / 3, 0}, {L / 3, 2}, {0, 2}}}, STONE, G());
    if (L < BAY) continue;
    const double n2 = jsMax(1, jsRound(L / (BAY * 2)));
    const double bw = L / n2;
    const double o = -0.08;
    for (int k = 0; k < n2; k++) {
      const double u0 = k * bw + bw * 0.22;
      const double u1 = (k + 1) * bw - bw * 0.22;
      out.quad({{P(u0, y0, o), P(u1, y0, o), P(u1, y1 - (y1 - y0) * 0.18, o), P(u0, y1 - (y1 - y0) * 0.18, o)}}, n,
        {{{0, 0}, {2, 0}, {2, 1}, {0, 1}}}, GLASS_C, W());
      for (const auto& us : {std::array<double, 2>{u0, -1}, std::array<double, 2>{u1, 1}}) {
        const double u = us[0], s = us[1];
        out.quad({{P(u, y0, 0), P(u, y0, o), P(u, y1, o), P(u, y1, 0)}}, {tx * s, 0, tz * s}, UVQ, SHADE, G());
      }
    }
  }
}

// five-five-five-california.ts:138
inline void fiveFiveFiveCalifornia(MeshBuilder& out, const Fit& fit) {
  const Ring hull = towerRing(fit);
  const double H = fit.height > 40 ? fit.height : 226;
  const Profile p = serrate(hull);
  const double base = FLOOR * 2.4;
  const double top = H - FLOOR * 0.9;
  podium(out, hull, 0, base);
  capPolygon(out, hull, base, STONE, G());
  shaft(out, p, base, top, GLASS_C, STONE);
  shaft(out, p, top, H, SHADE, SHADE, true);
  crenellations(out, p, H, FLOOR * 0.55);
  capPolygon(out, p.pts, H, ROOF_C, 0);
  P2 c{0, 0};
  for (const P2& q : hull) c = {c.x + q.x / hull.size(), c.z + q.z / hull.size()};
  box(out, c.x, H + FLOOR * 0.7, c.z, fit.hx * 0.24, FLOOR * 0.7, fit.hz * 0.4, SHADE, G());
}

}  // namespace f555_ts

inline bool has555(const std::string& k) { return k == "fiveFiveFiveCalifornia"; }
inline bool build555(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "fiveFiveFiveCalifornia") f555_ts::fiveFiveFiveCalifornia(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
