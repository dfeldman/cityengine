// landmarks/paris/worship.ts — synagogueNeuilly (:931). Line-by-line; `// worship.ts:N`.
#pragma once
#include "paris_worship_helpers.hpp"

namespace geo {
namespace worship_more_ts {
// worship.ts:1068-1088 constants (SNY_*)
constexpr double SNY_H = 10.6, SNY_ATTIC_H = 1.3, SNY_ATTIC_W = 5.0, SNY_BELT_Y = 5.7, SNY_TOWER_R = 2.5, SNY_TOWER_UP = 0.9, SNY_DOOR_W = 2.1,
                 SNY_DOOR_H = 4.1, SNY_SIDE_WIN_DX = 2.7, SNY_SIDE_WIN_W = 0.95, SNY_SIDE_WIN_H = 2.9, SNY_FLANK_PITCH = 3.1, SNY_FLANK_W = 1.05,
                 SNY_FLANK_H = 3.6, SNY_FLANK_Y = 1.4, SNY_MIN_EDGE = 1.7, SNY_STRAIGHT = 0.25, SNY_CHAMFER = 7, SNY_FENCE_OUT = 0.7,
                 SNY_FENCE_H = 1.1, SNY_FENCE_POST = 1.4;

struct NeuillyFrame {  // the object `frame()` returns (worship.ts:1018-1050)
  double L = 0, ux = 0, uz = 0, nx = 0, nz = 0;
  V3 O{};
  std::function<V3(double, double, double)> P;
  std::function<void(double, double, double, double, double, const Rgb&, double)> F;
  std::function<void(double, double, double, double, double, const Rgb&, double)> arch;
  std::function<void(double, double)> fence;
};
}  // namespace worship_more_ts

// worship.ts:931 synagogueNeuilly
inline void synagogueNeuilly(MeshBuilder& out, const Fit& fit) {
  using namespace worship_more_ts;
  const Rgb wall = hex("#d8cdb2"), trim = hex("#e7dfca"), door = hex("#6e2630"), glass = hex("#34414c"), iron = hex("#26262a"),
            capc = hex("#8b8a85"), belt = hex("#c6b996");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring ring0 = fit.ring ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};  // worship.ts:935
  double area = 0;
  for (size_t i = 0; i < ring0.size(); i++) { const P2& p = ring0[i]; const P2& q = ring0[(i + 1) % ring0.size()]; area += p.x * q.z - q.x * p.z; }
  const Ring ring = area < 0 ? Ring(ring0.rbegin(), ring0.rend()) : ring0;
  const int n = (int)ring.size();
  double cx = 0, cz = 0;
  for (const P2& r : ring) { cx += r.x / n; cz += r.z / n; }
  auto quad = [&](const std::array<V, 4>& p, const V& o, const Rgb& col, double tag) {  // worship.ts:942
    const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
    const double vx = p[2][0] - p[0][0], vy = p[2][1] - p[0][1], vz = p[2][2] - p[0][2];
    const V c = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
    const std::array<V, 4> pts = c[0] * o[0] + c[1] * o[1] + c[2] * o[2] > 0 ? std::array<V, 4>{p[3], p[2], p[1], p[0]} : p;
    out.quad(pts, o, UVQ, col, tag);
  };
  for (int i = 0; i < n; i++) {  // worship.ts:950
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
    const double L = jsHypot({q.x - p.x, q.z - p.z});
    if (L < 0.05) continue;
    const V o = {(q.z - p.z) / L, 0, -(q.x - p.x) / L};
    quad({{{p.x, 0, p.z}, {q.x, 0, q.z}, {q.x, SNY_H, q.z}, {p.x, SNY_H, p.z}}}, o, wall, STU);
    const double k = 0.14;
    quad({{{p.x + o[0] * k, SNY_H - 0.35, p.z + o[2] * k}, {q.x + o[0] * k, SNY_H - 0.35, q.z + o[2] * k}, {q.x + o[0] * k, SNY_H + 0.1, q.z + o[2] * k}, {p.x + o[0] * k, SNY_H + 0.1, p.z + o[2] * k}}}, o, trim, STU);
    quad({{{p.x, SNY_H, p.z}, {q.x, SNY_H, q.z}, {q.x, SNY_H + 0.5, q.z}, {p.x, SNY_H + 0.5, p.z}}}, o, wall, STU);
  }
  capPolygon(out, ring, SNY_H + 0.5, capc, MET);  // worship.ts:960
  Ring sr = ring;  // worship.ts:962
  for (int guard = 0; guard < 60; guard++) {
    const int m = (int)sr.size();
    if (m <= 4) break;
    int hit = -1;
    for (int i = 0; i < m && hit < 0; i++) if (jsHypot({sr[(i + 1) % m].x - sr[i].x, sr[(i + 1) % m].z - sr[i].z}) < SNY_MIN_EDGE) hit = (i + 1) % m;
    for (int i = 0; i < m && hit < 0; i++) {
      const P2 A = sr[(i + m - 1) % m], B = sr[i], C = sr[(i + 1) % m];
      const double t = std::fabs(jsAtan2((B.x - A.x) * (C.z - B.z) - (B.z - A.z) * (C.x - B.x), (B.x - A.x) * (C.x - B.x) + (B.z - A.z) * (C.z - B.z)));
      if (t < SNY_STRAIGHT) hit = i;
    }
    if (hit < 0) break;
    sr.erase(sr.begin() + hit);
  }
  const int sn = (int)sr.size();
  auto el = [&](int i) -> double { return jsHypot({sr[(i + 1) % sn].x - sr[i].x, sr[(i + 1) % sn].z - sr[i].z}); };  // worship.ts:981
  int bi = 0;
  for (int i = 0; i < sn; i++) if (el(i) > el(bi)) bi = i;
  const int nextI = (bi + 1) % sn, prevI = (bi + sn - 1) % sn;
  const bool useNext = el(nextI) <= el(prevI);
  const P2 flankFar = useNext ? sr[bi] : sr[(bi + 1) % sn];
  const P2 corner = useNext ? sr[(bi + 1) % sn] : sr[bi];
  const int nbI = useNext ? nextI : prevI;
  const bool chamfer = el(nbI) < SNY_CHAMFER;
  P2 cornerP = corner, portalFar = useNext ? sr[(bi + 2) % sn] : sr[(bi + sn - 1) % sn];
  if (chamfer) {
    cornerP = useNext ? sr[(bi + 2) % sn] : sr[(bi + sn - 1) % sn];
    portalFar = useNext ? sr[(bi + 3) % sn] : sr[(bi + sn - 2 + sn) % sn];
  }
  auto frame = [&](const P2& org, const P2& far) -> NeuillyFrame {  // worship.ts:1006
    NeuillyFrame fr;
    const double L = jsHypot({far.x - org.x, far.z - org.z}), ux = (far.x - org.x) / L, uz = (far.z - org.z) / L;
    double nx = -uz, nz = ux;
    if ((org.x - cx) * nx + (org.z - cz) * nz < 0) { nx = -nx; nz = -nz; }
    auto P = [=](double s, double y, double d) -> V { return {org.x + ux * s + nx * d, y, org.z + uz * s + nz * d}; };
    const V O = {nx, 0, nz};
    auto F = [=](double s0, double s1, double y0, double y1, double d, const Rgb& col, double tag) {
      quad({P(s0, y0, d), P(s1, y0, d), P(s1, y1, d), P(s0, y1, d)}, O, col, tag);
    };
    auto arch = [=](double sc, double y0, double w, double h, double d, const Rgb& col, double tag) {  // worship.ts:1017
      const double r = w / 2, yb = y0 + h - r;
      F(sc - r, sc + r, y0, yb, d, col, tag);
      const int m = 6;
      for (int i = 0; i < m; i++) {
        const double x0 = -r + (2 * r * i) / m, x1 = -r + (2 * r * (i + 1)) / m, xm = std::fabs((x0 + x1) / 2);
        F(sc + x0, sc + x1, yb, yb + std::sqrt(jsMax(r * r - xm * xm, 0)), d, col, tag);
      }
    };
    auto fence = [=](double s0, double s1) {  // worship.ts:1027
      for (const double y : {0.3, SNY_FENCE_H - 0.1}) F(s0, s1, y, y + 0.06, SNY_FENCE_OUT, iron, MET);
      for (double s = s0; s <= s1 + 0.01; s += SNY_FENCE_POST) F(jsMin(s, s1) - 0.03, jsMin(s, s1) + 0.03, 0, SNY_FENCE_H, SNY_FENCE_OUT, iron, MET);
    };
    fr.L = L; fr.ux = ux; fr.uz = uz; fr.nx = nx; fr.nz = nz; fr.O = O; fr.P = P; fr.F = F; fr.arch = arch; fr.fence = fence;
    return fr;
  };
  const NeuillyFrame T = frame(cornerP, portalFar), Fl = frame(corner, flankFar);  // worship.ts:1034
  const double TR = chamfer ? jsMax(2.2, jsHypot({cornerP.x - corner.x, cornerP.z - corner.z}) / 2) : SNY_TOWER_R;
  const double t0 = chamfer ? 0.9 : TR + 0.35;
  const double mid = (t0 + T.L - 0.3) / 2;
  T.arch(mid, 0, SNY_DOOR_W + 1.0, SNY_DOOR_H + 0.7, 0.05, trim, STU);  // worship.ts:1039
  T.arch(mid, 0, SNY_DOOR_W, SNY_DOOR_H, 0.09, door, 0);
  for (const double sgn : {-1.0, 1.0}) {
    T.arch(mid + sgn * SNY_SIDE_WIN_DX, 1.3, SNY_SIDE_WIN_W + 0.4, SNY_SIDE_WIN_H + 0.3, 0.05, trim, STU);
    T.arch(mid + sgn * SNY_SIDE_WIN_DX, 1.4, SNY_SIDE_WIN_W, SNY_SIDE_WIN_H, 0.09, glass, 0);
  }
  T.F(t0 - 0.2, T.L - 0.1, SNY_BELT_Y, SNY_BELT_Y + 0.22, 0.08, belt, STU);  // worship.ts:1046
  for (const double sgn : {-1.0, 0.0, 1.0}) { T.arch(mid + sgn * 1.2, 7.1, 0.9, 1.9, 0.06, trim, STU); T.arch(mid + sgn * 1.2, 7.2, 0.62, 1.65, 0.1, glass, 0); }
  {  // worship.ts:1048 star roundel
    const double r = 0.6, cy = 9.5; const int m = 10;
    for (int i = 0; i < m; i++) {
      const double a0 = ((double)i / m) * M_PI * 2, a1 = ((double)(i + 1) / m) * M_PI * 2;
      quad({T.P(mid, cy, 0.1), T.P(mid + jsCos(a0) * r, cy + jsSin(a0) * r, 0.1), T.P(mid + jsCos(a1) * r, cy + jsSin(a1) * r, 0.1), T.P(mid, cy, 0.1)}, T.O, i % 2 ? trim : glass, 0);
    }
  }
  T.F(mid - SNY_ATTIC_W / 2, mid + SNY_ATTIC_W / 2, SNY_H + 0.5, SNY_H + 0.5 + SNY_ATTIC_H, 0.0, wall, STU);  // worship.ts:1054
  T.F(mid - SNY_ATTIC_W / 2 - 0.1, mid + SNY_ATTIC_W / 2 + 0.1, SNY_H + 0.5 + SNY_ATTIC_H, SNY_H + 0.5 + SNY_ATTIC_H + 0.18, 0.1, trim, STU);
  quad({T.P(mid - SNY_ATTIC_W / 2 - 0.1, SNY_H + 0.5 + SNY_ATTIC_H + 0.18, 0.1), T.P(mid + SNY_ATTIC_W / 2 + 0.1, SNY_H + 0.5 + SNY_ATTIC_H + 0.18, 0.1),
        T.P(mid + SNY_ATTIC_W / 2 + 0.1, SNY_H + 0.5 + SNY_ATTIC_H + 0.18, -0.6), T.P(mid - SNY_ATTIC_W / 2 - 0.1, SNY_H + 0.5 + SNY_ATTIC_H + 0.18, -0.6)}, {0, 1, 0}, capc, MET);
  T.fence(t0, T.L - 0.3);
  Fl.F(t0 - 0.2, Fl.L - 0.2, SNY_BELT_Y, SNY_BELT_Y + 0.22, 0.08, belt, STU);  // worship.ts:1060
  for (double s = t0 + 0.8 + SNY_FLANK_W / 2; s + SNY_FLANK_W / 2 < Fl.L - 0.8; s += SNY_FLANK_PITCH) {
    Fl.arch(s, SNY_FLANK_Y, SNY_FLANK_W + 0.36, SNY_FLANK_H + 0.3, 0.05, trim, STU);
    Fl.arch(s, SNY_FLANK_Y + 0.05, SNY_FLANK_W, SNY_FLANK_H, 0.09, glass, 0);
    Fl.arch(s, 7.0, 0.8, 1.6, 0.08, glass, 0);
  }
  Fl.fence(t0, Fl.L - 0.3);
  {  // worship.ts:1070 the corner rotunda
    double bx = -(T.nx + Fl.nx), bz = -(T.nz + Fl.nz);
    const double bl2 = jsOr1(jsHypot({bx, bz})); bx /= bl2; bz /= bl2;
    const double R = TR, ccx = (corner.x + cornerP.x) / 2 + bx * R * 0.45, ccz = (corner.z + cornerP.z) / 2 + bz * R * 0.45, top = SNY_H + SNY_TOWER_UP;
    prism(out, ccx, ccz, 0, top, R, 14, wall, STU);
    prism(out, ccx, ccz, top, top + 0.35, R * 1.08, 14, trim, STU, R * 1.08, false);
    prism(out, ccx, ccz, top + 0.35, top + 0.6, R * 1.0, 14, capc, MET, R * 0.9);
    prism(out, ccx, ccz, SNY_BELT_Y, SNY_BELT_Y + 0.22, R * 1.03, 14, belt, STU, R * 1.03, false);
    const double ox = -bx, oz = -bz;
    for (const double a : {-0.45, 0.0, 0.45}) {
      const double c = jsCos(a), s = jsSin(a), dx = ox * c - oz * s, dz = ox * s + oz * c;
      const double px = ccx + dx * (R + 0.06), pz = ccz + dz * (R + 0.06), tx = -dz, tz = dx, w = 0.5;
      const double yb = SNY_BELT_Y + 1.2, hh = 3.4;
      quad({{{px - tx * w, yb, pz - tz * w}, {px + tx * w, yb, pz + tz * w}, {px + tx * w, yb + hh, pz + tz * w}, {px - tx * w, yb + hh, pz - tz * w}}}, {dx, 0, dz}, glass, 0);
      quad({{{px - tx * (w + 0.15), yb + hh, pz - tz * (w + 0.15)}, {px + tx * (w + 0.15), yb + hh, pz + tz * (w + 0.15)}, {px + tx * (w + 0.15), yb + hh + 0.2, pz + tz * (w + 0.15)}, {px - tx * (w + 0.15), yb + hh + 0.2, pz - tz * (w + 0.15)}}}, {dx, 0, dz}, trim, STU);
      const double lw = 0.32, ly = 1.6;
      quad({{{px - tx * lw, ly, pz - tz * lw}, {px + tx * lw, ly, pz + tz * lw}, {px + tx * lw, ly + 1.6, pz + tz * lw}, {px - tx * lw, ly + 1.6, pz - tz * lw}}}, {dx, 0, dz}, glass, 0);
    }
  }
}

}  // namespace geo
