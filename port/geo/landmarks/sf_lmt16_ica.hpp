// lmT16: sf/ica-montgomery.ts (ica_345_montgomery). Line-by-line; `// ica-montgomery.ts:N` tags.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "../jsnum.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt16 {
namespace ica_ts {

inline const Rgb RED{0.33, 0.13, 0.1};  // ica-montgomery.ts:20
inline const Rgb RED_LIT{0.37, 0.15, 0.11};
inline const Rgb RED_DARK{0.17, 0.07, 0.06};
inline const Rgb GLASS{0.08, 0.09, 0.1};
inline const Rgb MULLION{0.13, 0.14, 0.15};
inline const Rgb DOORWAY{0.26, 0.22, 0.18};

// ica-montgomery.ts:36
inline P2 centroid(const Ring& ring) {
  double x = 0, z = 0;
  for (const P2& p : ring) { x += p.x; z += p.z; }
  return {x / ring.size(), z / ring.size()};
}

// ica-montgomery.ts:43
inline Ring principalCorners(const Ring& ring, double tol) {
  struct M { double x, z; int n; };
  std::vector<M> merged;
  for (const P2& p : ring) {
    if (!merged.empty() && jsHypot({p.x - merged.back().x / merged.back().n, p.z - merged.back().z / merged.back().n}) < tol) {
      M& last = merged.back();
      last.x += p.x; last.z += p.z; last.n++;
    } else merged.push_back({p.x, p.z, 1});
  }
  if (merged.size() > 1) {
    M& a = merged[0];
    const M b = merged.back();
    if (jsHypot({a.x / a.n - b.x / b.n, a.z / a.n - b.z / b.n}) < tol) {
      a.x += b.x; a.z += b.z; a.n += b.n;
      merged.pop_back();
    }
  }
  Ring pts;
  for (const M& m : merged) pts.push_back({m.x / m.n, m.z / m.n});
  const P2 c = centroid(ring);
  Ring far = pts;
  std::stable_sort(far.begin(), far.end(), [&](const P2& p, const P2& q) { return jsHypot({q.x - c.x, q.z - c.z}) - jsHypot({p.x - c.x, p.z - c.z}) < 0; });
  Ring top4(far.begin(), far.begin() + std::min<size_t>(4, far.size()));
  std::stable_sort(top4.begin(), top4.end(), [&](const P2& p, const P2& q) { return jsAtan2(p.z - c.z, p.x - c.x) - jsAtan2(q.z - c.z, q.x - c.x) < 0; });
  return top4;
}

// ica-montgomery.ts:66
inline void ica_345_montgomery(MeshBuilder& out, const Fit& fit) {
  const double T_RED = surfaceTag("metal"), T_GLASS = surfaceTag("glass");
  const V3 DOWN{0, -1, 0}, UP{0, 1, 0};
  const Ring ring = towerRing(fit);
  const double H = fit.height;
  const P2 c = centroid(ring);
  const double R = jsMin(fit.hx, fit.hz);

  const double roofT = H * 0.055;
  const double boxTop = H - roofT;
  const double colL = R * 0.44;
  const double colW = R * 0.14;
  const double embed = colL * 0.22;
  const double over = colL / 2 - embed;
  const Ring roofRing = insetRing(ring, -over);
  const Ring kerbRing = insetRing(ring, -colW * 0.08);

  int doorEdge = 0;
  for (int i = 0; i < (int)ring.size(); i++) if (edgeAt(ring, i).L > edgeAt(ring, doorEdge).L) doorEdge = i;
  const double dh = H * 0.2;
  const double dw = R * 0.14 * 1.3;
  const double back = R * 0.14 * 0.45;

  for (int i = 0; i < (int)ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, i);
    if (i == doorEdge) {
      const auto P = [&](double u, double y, double o = 0) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
      const V3 n{e.nx, 0, e.nz};
      const double d0 = e.L / 2 - dw;
      const double d1 = e.L / 2 + dw;
      out.quad({{P(0, 0), P(d0, 0), P(d0, boxTop), P(0, boxTop)}}, n, UVQ, GLASS, T_GLASS);
      out.quad({{P(d1, 0), P(e.L, 0), P(e.L, boxTop), P(d1, boxTop)}}, n, UVQ, GLASS, T_GLASS);
      out.quad({{P(d0, dh), P(d1, dh), P(d1, boxTop), P(d0, boxTop)}}, n, UVQ, GLASS, T_GLASS);
    } else {
      TowerFace f; f.kind = FaceKind::blank; f.wall = GLASS; f.material = "glass";
      faceOn(out, ring, i, 0, boxTop, f);
    }
    if (e.L < colW) continue;
    const auto member = [&](double u, double y, double o, double w, double h, double d, const Rgb& col) {
      boxAlong(out, e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o, w, h, d, e.heading, col, T_RED);
    };
    const double pitch = H * 0.055;
    const double d = colW * 0.035;
    for (int k = 1; k * pitch < e.L; k++) member(k * pitch, boxTop / 2, d, d * 0.55, boxTop / 2, d, MULLION);
    const double floors = jsMax(2, jsRound(boxTop / (H * 0.24)));
    for (int k = 1; k < floors; k++) member(e.L / 2, (k / floors) * boxTop, d * 0.7, e.L / 2, d * 0.7, d * 0.7, MULLION);
  }

  { TowerFace f; f.kind = FaceKind::blank; f.wall = RED; f.material = "metal"; faceBand(out, roofRing, boxTop, H, f); }
  capPolygon(out, roofRing, H, RED_LIT, T_RED);
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    const P2 a = ring[i];
    const P2 b = ring[j];
    const P2 A = roofRing[i];
    const P2 B = roofRing[j];
    out.quad({{{A.x, boxTop, A.z}, {B.x, boxTop, B.z}, {b.x, boxTop, b.z}, {a.x, boxTop, a.z}}}, DOWN, UVQ, RED_DARK, T_RED);
  }

  for (const P2& p : principalCorners(ring, R * 0.3)) {
    const double dx = p.x - c.x;
    const double dz = p.z - c.z;
    const double l = jsOr1(jsHypot({dx, dz}));
    const double ux = dx / l;
    const double uz = dz / l;
    const double heading = jsAtan2(ux, uz);
    const double mx = p.x + ux * (colL / 2 - embed);
    const double mz = p.z + uz * (colL / 2 - embed);
    const double top = H - roofT * 0.03;
    boxAlong(out, mx, top / 2, mz, colW / 2, top / 2, colL / 2, heading, RED, T_RED);
    boxAlong(out, p.x + ux * (colL - embed), H / 2, p.z + uz * (colL - embed), colW * 0.17, H / 2, colW * 0.05, heading, RED_DARK, T_RED);
  }

  {
    const EdgeAt e = edgeAt(ring, doorEdge);
    const auto P = [&](double u, double y, double o) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
    const double u0 = e.L / 2 - dw;
    const double u1 = e.L / 2 + dw;
    out.quad({{P(u0, 0, -back), P(u1, 0, -back), P(u1, dh, -back), P(u0, dh, -back)}}, {e.nx, 0, e.nz}, UVQ, DOORWAY, T_GLASS);
    for (const auto& us : {std::array<double, 2>{u0, -1}, std::array<double, 2>{u1, 1}}) {
      const double u = us[0], sgn = us[1];
      out.quad({{P(u, 0, -back), P(u, 0, 0), P(u, dh, 0), P(u, dh, -back)}}, {e.tx * sgn, 0, e.tz * sgn}, UVQ, GLASS, T_GLASS);
    }
    out.quad({{P(u0, dh, -back), P(u1, dh, -back), P(u1, dh, 0), P(u0, dh, 0)}}, DOWN, UVQ, RED_DARK, T_RED);
    const V3 q = P(e.L / 2, dh * 1.04, back * 0.7);
    boxAlong(out, q[0], q[1], q[2], dw * 1.25, H * 0.007, back * 1.5, e.heading, RED, T_RED);
  }

  { TowerFace f; f.kind = FaceKind::blank; f.wall = RED; f.material = "metal"; faceBand(out, kerbRing, 0, H * 0.022, f); }
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    const P2 a = ring[i];
    const P2 b = ring[j];
    const P2 A = kerbRing[i];
    const P2 B = kerbRing[j];
    out.quad({{{a.x, H * 0.022, a.z}, {b.x, H * 0.022, b.z}, {B.x, H * 0.022, B.z}, {A.x, H * 0.022, A.z}}}, UP, UVQ, RED, T_RED);
  }
}

}  // namespace ica_ts

inline bool hasIca(const std::string& k) { return k == "ica_345_montgomery"; }
inline bool buildIca(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "ica_345_montgomery") ica_ts::ica_345_montgomery(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
