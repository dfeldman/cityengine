// lmT16: sf/lombard.ts (lombardGardens). Line-by-line; `// lombard.ts:N` tags. out.plants (the hydrangeas) fills MeshBuilder.plants (hash / floorAt / liftAt carried). Names live in geo::lmt16::lombard_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "../earcut.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmt16 {
namespace lombard_ts {

using P2a = std::array<double, 2>;
// lombard.ts:24
inline const std::vector<std::vector<P2a>> BEDS = {
{{3.9,-9.2},{3.6,-3.9},{4.5,-3.8},{2.8,-1.6},{2.4,-1.1},{2.0,-0.6},{1.5,-0.2},{1.1,0.2},{0.5,0.5},{-0.0,0.8},{-0.5,1.1},{-1.1,1.2},{-1.7,1.1},{-2.1,1.0},{-2.6,0.8},{-3.1,0.6},{-3.5,0.3},{-3.8,0.1},{-4.1,-0.3},{-4.2,-0.7},{-6.9,-8.1},{-7.4,-9.2},{-7.9,-10.2},{-8.5,-11.2},{-9.2,-12.2},{-7.2,-11.6},{-5.2,-11.0},{-3.3,-10.3},{-1.5,-9.9},{0.1,-9.6},{1.3,-9.4},{2.6,-9.3}},
   {{31.4,10.2},{32.3,9.7},{33.1,9.0},{33.8,8.4},{34.5,7.6},{40.3,0.5},{40.5,0.3},{40.9,0.2},{41.2,0.0},{41.7,-0.1},{42.0,-0.1},{42.5,-0.1},{42.9,-0.1},{43.4,0.0},{43.7,0.2},{44.1,0.3},{44.4,0.5},{44.7,0.8},{44.9,1.1},{45.1,1.4},{45.4,1.7},{45.6,2.0},{51.1,12.4},{38.1,10.3},{37.2,10.2},{36.2,10.2}},
   {{2.8,5.8},{2.6,5.6},{2.6,5.4},{2.6,5.2},{2.7,5.0},{3.2,4.8},{3.6,4.4},{4.3,3.9},{4.9,3.3},{5.9,2.1},{10.9,-3.7},{11.2,-3.9},{11.7,-4.1},{12.1,-4.3},{12.5,-4.4},{12.9,-4.4},{13.4,-4.5},{13.9,-4.5},{14.3,-4.3},{14.7,-4.2},{14.9,-3.9},{15.1,-3.6},{15.3,-3.2},{15.4,-2.9},{15.4,-2.5},{15.5,-2.1},{15.5,-1.8},{15.3,-1.4},{15.1,-1.1},{10.8,6.4},{8.5,5.9},{7.2,5.8},{5.9,5.8},{3.3,6.0},{3.1,5.9}},
   {{-57.5,-3.1},{-56.6,-3.4},{-55.7,-3.8},{-54.8,-4.2},{-54.0,-4.7},{-53.2,-5.3},{-52.5,-6.0},{-52.0,-6.8},{-51.4,-7.6},{-47.2,-12.8},{-46.8,-13.1},{-46.4,-13.4},{-45.9,-13.7},{-45.5,-13.8},{-45.0,-14.0},{-44.5,-14.0},{-44.0,-14.0},{-43.5,-14.0},{-43.0,-13.9},{-42.6,-13.7},{-42.2,-13.5},{-41.9,-13.3},{-41.5,-13.0},{-41.4,-12.6},{-41.1,-12.3},{-40.9,-11.9},{-38.4,-5.2},{-37.6,-3.4},{-37.0,-2.5},{-36.5,-1.7},{-35.9,-1.0},{-35.1,-0.4},{-34.4,0.3},{-33.5,0.8}},
   {{-23.4,-1.3},{-17.4,-8.6},{-16.9,-9.0},{-16.2,-9.3},{-15.5,-9.5},{-14.7,-9.5},{-14.0,-9.2},{-13.4,-8.8},{-12.8,-8.4},{-12.3,-7.9},{-11.9,-7.1},{-9.6,-0.8},{-9.3,-0.0},{-9.0,0.7},{-8.6,1.4},{-8.3,2.1},{-7.8,2.8},{-7.3,3.4},{-6.2,4.5},{-9.9,3.0},{-10.9,2.6},{-11.9,2.3},{-12.8,2.0},{-13.9,1.9},{-17.7,1.9},{-19.3,0.1},{-19.9,-0.3},{-20.7,-0.7},{-21.6,-0.9}},
   {{52.3,3.0},{51.9,2.4},{51.5,1.9},{51.0,1.1},{50.5,0.2},{50.0,-0.7},{49.4,-1.5},{48.6,-2.4},{47.7,-3.3},{46.8,-4.2},{45.8,-5.1},{53.6,-3.6}},
   {{-71.9,-5.5},{-71.2,-10.6},{-70.8,-10.4},{-70.6,-10.2},{-70.2,-10.0},{-70.0,-9.8},{-63.6,-4.4},{-63.6,-4.0}},
   {{-52.5,-19.1},{-52.4,-18.7},{-52.4,-18.4},{-52.4,-18.0},{-52.4,-17.8},{-52.4,-17.5},{-55.1,-15.2},{-55.7,-14.6},{-56.3,-13.9},{-56.8,-13.2},{-57.3,-12.4},{-59.3,-8.8},{-59.5,-8.6},{-59.6,-8.5},{-59.8,-8.3},{-60.1,-8.3},{-60.4,-8.3},{-60.6,-8.4},{-60.9,-8.6},{-61.1,-8.7},{-61.2,-8.9},{-68.7,-19.6},{-68.9,-19.9},{-68.9,-20.3},{-68.7,-20.7},{-68.5,-21.0},{-68.1,-21.2}},
   {{14.7,7.0},{15.2,5.5},{15.3,5.1},{15.5,4.7},{15.7,4.3},{15.9,4.0},{16.2,3.6},{16.4,3.3},{16.6,2.9},{17.0,2.6},{17.3,2.3},{17.7,2.1},{18.0,1.8},{18.4,1.6},{18.7,2.6},{19.1,3.5},{19.4,4.5},{19.8,5.4},{20.2,6.3},{20.7,7.2},{21.1,8.1},{21.5,8.9}},
   {{-32.2,-14.9},{-31.2,-9.5},{-31.1,-8.1},{-31.1,-7.3},{-31.1,-6.6},{-31.1,-5.9},{-31.2,-5.3},{-31.4,-4.6},{-31.7,-4.0},{-32.0,-4.2},{-32.4,-4.6},{-32.6,-4.9},{-32.8,-5.3},{-37.2,-16.5}},
   {{33.1,1.7},{32.9,1.9},{32.6,2.1},{32.3,2.2},{32.0,2.2},{31.0,1.6},{30.7,1.4},{30.4,1.2},{30.2,0.8},{30.1,0.3},{29.6,-5.7},{33.2,-5.2},{34.4,-5.1},{35.6,-5.2},{40.0,-5.8},{41.6,-5.6},{40.6,-5.4},{39.8,-5.1},{38.9,-4.8},{38.0,-4.4},{37.3,-3.9},{36.8,-3.4},{36.1,-2.9},{35.6,-2.4}},
   {{26.2,-6.4},{27.5,3.6},{27.5,4.1},{27.4,4.4},{27.3,4.7},{27.0,5.0},{26.6,5.2},{26.0,5.2},{25.6,5.0},{25.1,4.7},{24.8,4.2},{24.5,3.6},{24.3,3.0},{22.6,-2.4},{22.2,-3.2},{21.8,-4.0},{21.4,-4.9},{20.9,-5.7},{20.3,-6.6},{19.7,-7.4},{19.1,-8.2},{18.4,-8.9}}
};
// lombard.ts:37
inline const std::vector<std::vector<P2a>> HEDGE_RUNS = {
{{-28.1,-9.0},{-28.4,-14.0},{-26.8,-14.1}},
   {{-23.4,-12.1},{-23.1,-14.3},{-21.5,-14.2}},
   {{2.7,-8.5},{8.1,-8.4}}
};
// lombard.ts:51
inline const std::vector<std::vector<double>> BED_LIFT = {
{0.01,0.25,0.42,0.38,0.30,0.19,0.09,0.20,0.46,0.68,0.81,0.59,0.43,0.30,0.23,0.32,0.29,0.30,0.41,0.58,2.17,2.28,2.46,1.27,1.59,1.13,0.67,0.21,-0.08,-0.06,0.00,-0.05},
  {0.10,0.12,0.07,0.09,1.00,0.73,0.55,0.41,0.47,0.37,0.27,0.17,0.08,-0.04,-0.02,-0.04,-0.10,-0.19,-0.15,-0.16,-0.17,-0.19,0.07,0.07,0.02,0.04},
  {0.25,0.46,0.46,0.46,0.48,0.25,0.29,0.40,1.08,1.41,1.46,1.44,1.39,1.41,1.37,1.23,1.06,0.82,0.24,0.05,-0.19,-0.24,-0.27,-0.31,-0.35,-0.33,-0.36,-0.40,-0.44,0.36,0.18,0.08,0.34,0.31,0.33},
  {0.02,0.01,0.01,-0.00,-0.00,0.21,0.21,0.20,0.20,0.90,0.98,1.06,1.11,1.13,1.13,1.11,1.06,0.95,0.65,0.56,0.44,0.32,0.19,0.05,-0.09,-0.16,-0.20,-0.43,-0.46,-0.49,-0.22,-0.07,0.01,0.13},
  {2.01,0.96,0.91,0.87,1.10,1.39,1.33,1.30,1.11,1.11,0.70,-0.25,-0.30,-0.55,-0.65,0.02,-0.05,-0.10,-0.25,0.29,0.54,0.74,0.89,0.96,0.94,0.63,0.40,0.10,-0.23},
  {0.19,0.21,0.27,0.29,0.39,0.40,0.51,0.42,0.03,0.00,0.02,-0.02},
  {-0.00,0.13,0.11,0.12,0.11,0.09,0.05,0.06},
  {0.31,0.34,0.36,0.37,0.37,0.37,-0.09,-0.10,-0.10,-0.10,-0.10,0.01,0.01,0.00,0.02,0.01,0.01,0.02,0.03,0.04,0.05,0.36,0.33,0.32,0.27,0.25,0.22},
  {0.78,0.90,0.91,0.95,0.99,1.05,1.01,1.04,-0.24,-0.17,-0.09,0.00,0.08,0.15,0.19,0.23,0.27,0.20,0.17,0.94,0.89,0.83},
  {0.36,1.52,1.43,1.24,0.66,0.35,0.23,0.21,0.16,0.19,0.24,0.34,0.37,-0.26},
  {0.47,0.44,0.45,0.44,0.39,0.23,0.19,0.14,0.12,0.04,0.85,0.85,0.81,0.76,0.03,0.05,0.05,0.16,0.34,0.53,0.57,0.16,0.17,0.40},
  {0.29,-0.06,-0.06,-0.08,0.02,-0.04,0.08,0.23,0.43,0.65,0.85,1.16,1.24,1.15,1.08,1.00,0.93,0.88,-0.38,-0.29,-0.14,-0.16}
};
inline const std::vector<std::vector<double>> RUN_LIFT = {
{-0.63,0.31,0.14},
  {-0.03,0.06,0.29},
  {-0.02,0.14}
};

inline const Rgb HEDGE{0.07, 0.15, 0.06};  // lombard.ts:84
inline const Rgb MULCH{0.2, 0.15, 0.11};
inline const Rgb KERB{0.66, 0.64, 0.6};

// lombard.ts:98 hedge: a clipped hedge along a polyline (closed or not)
inline void hedge(MeshBuilder& out, const std::vector<P2a>& pts, bool closed, double w, double h, const Rgb& c, double tag, const std::vector<double>& lift) {
  const int n = (int)pts.size();
  if (n < 2) return;
  const std::vector<P2a> prof = {{-0.5, 0}, {-0.5, 0.55}, {-0.42, 0.82}, {-0.25, 0.96}, {0, 1}, {0.25, 0.96}, {0.42, 0.82}, {0.5, 0.55}, {0.5, 0}};
  const auto side = [&](int i) -> P2a {
    const P2a a = pts[closed ? (i - 1 + n) % n : (int)jsMax(0, i - 1)], b = pts[i], c2 = pts[closed ? (i + 1) % n : (int)jsMin(n - 1, i + 1)];
    double t1x = b[0] - a[0], t1z = b[1] - a[1], t2x = c2[0] - b[0], t2z = c2[1] - b[1];
    const double l1 = jsOr1(jsHypot({t1x, t1z})), l2 = jsOr1(jsHypot({t2x, t2z}));
    t1x /= l1; t1z /= l1; t2x /= l2; t2z /= l2;
    if (i == 0 && !closed) { t1x = t2x; t1z = t2z; }
    if (i == n - 1 && !closed) { t2x = t1x; t2z = t1z; }
    double mx = -(t1z + t2z), mz = t1x + t2x;
    const double ml = jsOr1(jsHypot({mx, mz}));
    mx /= ml; mz /= ml;
    const double cs = jsMax(0.5, mx * -t1z + mz * t1x);
    return {mx / cs, mz / cs};
  };
  std::vector<P2a> sides;
  for (int i = 0; i < n; i++) sides.push_back(side(i));
  const auto at = [&](int i, int k) -> V3 { return {pts[i][0] + sides[i][0] * prof[k][0] * w, lift[i] + prof[k][1] * h, pts[i][1] + sides[i][1] * prof[k][0] * w}; };
  const int segs = closed ? n : n - 1;
  for (int i = 0; i < segs; i++) {
    const int j = (i + 1) % n;
    for (int k = 0; k + 1 < (int)prof.size(); k++) {
      const double no = -(prof[k + 1][1] - prof[k][1]) * h, ny = (prof[k + 1][0] - prof[k][0]) * w;
      const double sx = (sides[i][0] + sides[j][0]) / 2, sz = (sides[i][1] + sides[j][1]) / 2;
      const double up = jsMax(0, ny) / jsOr1(jsHypot({no, ny}));
      const Rgb col{c[0] * (0.85 + 0.3 * up), c[1] * (0.85 + 0.3 * up), c[2] * (0.85 + 0.3 * up)};
      out.quad({{at(i, k), at(j, k), at(j, k + 1), at(i, k + 1)}}, {sx * no, ny, sz * no}, UVQ, col, tag);
    }
  }
  if (!closed) for (const auto& is : {std::array<int, 2>{0, -1}, std::array<int, 2>{n - 1, 1}}) {
    const int i = is[0]; const double s = is[1];
    for (int k = 1; k + 1 < (int)prof.size(); k++) {
      const double tx = s * (pts[(int)jsMin(n - 1, i + (s < 0 ? 1 : 0))][0] - pts[(int)jsMax(0, i - (s > 0 ? 1 : 0))][0]);
      const double tz = s * (pts[(int)jsMin(n - 1, i + (s < 0 ? 1 : 0))][1] - pts[(int)jsMax(0, i - (s > 0 ? 1 : 0))][1]);
      out.quad({{at(i, 0), at(i, k), at(i, k + 1), at(i, k + 1)}}, {s * tx, 0, s * tz}, UVQ, c, tag);
    }
  }
}

// lombard.ts:75
inline double hash(double x, double z, double k) { const double s = jsSin(x * 127.1 + z * 311.7 + k * 74.7) * 43758.5453; return s - std::floor(s); }
// lombard.ts:77
inline bool inside(const std::vector<P2a>& r, double x, double z) {
  bool o = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    if ((r[i][1] > z) != (r[j][1] > z) && x < ((r[j][0] - r[i][0]) * (z - r[i][1])) / (r[j][1] - r[i][1]) + r[i][0]) o = !o;
  }
  return o;
}
// lombard.ts:84
inline double edgeDist(const std::vector<P2a>& r, double x, double z) {
  double best = INFINITY;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
    const double ax = r[j][0], az = r[j][1], bx = r[i][0], bz = r[i][1], dx = bx - ax, dz = bz - az;
    const double dd = dx * dx + dz * dz;
    const double t = jsMax(0, jsMin(1, ((x - ax) * dx + (z - az) * dz) / (dd != 0 ? dd : 1)));
    best = jsMin(best, jsHypot({ax + dx * t - x, az + dz * t - z}));
  }
  return best;
}

// lombard.ts:142
inline void lombardGardens(MeshBuilder& out, const Fit&) {
  const double leaf = surfaceTag("foliage");
  for (size_t bi = 0; bi < BEDS.size(); bi++) {
    const std::vector<P2a>& bed = BEDS[bi];
    std::vector<double> lift;
    for (double v : BED_LIFT[bi]) lift.push_back(jsMax(0, v));
    for (int pass = 0; pass < 40; pass++) {
      bool moved = false;
      for (size_t i = 0; i < bed.size(); i++) for (size_t j = i + 1; j < bed.size(); j++) {
        const double lim = 0.4 * jsHypot({bed[i][0] - bed[j][0], bed[i][1] - bed[j][1]}), d = lift[i] - lift[j];
        if (std::fabs(d) > lim + 1e-3) { const double e = (std::fabs(d) - lim) / 2 * jsSign(d); lift[i] -= e; lift[j] += e; moved = true; }
      }
      if (!moved) break;
    }
    std::vector<double> flat;
    for (const auto& p : bed) { flat.push_back(p[0]); flat.push_back(p[1]); }
    const std::vector<uint32_t> tri = earcut(flat, {});
    for (size_t t = 0; t < tri.size(); t += 3) {
      const uint32_t ks[3] = {tri[t], tri[t + 1], tri[t + 2]};
      V3 pp[3];
      for (int q = 0; q < 3; q++) pp[q] = {bed[ks[q]][0], lift[ks[q]] + 0.06, bed[ks[q]][1]};
      out.quad({{pp[0], pp[1], pp[2], pp[2]}}, {0, 1, 0}, UVQ, MULCH, 0);
    }
    for (size_t i = 0; i < bed.size(); i++) {
      const size_t j = (i + 1) % bed.size();
      const P2a a = bed[i], b = bed[j];
      out.quad({{{a[0], lift[i] - 5, a[1]}, {b[0], lift[j] - 5, b[1]}, {b[0], lift[j] + 0.06, b[1]}, {a[0], lift[i] + 0.06, a[1]}}},
        {b[1] - a[1], 0, -(b[0] - a[0])}, UVQ, KERB, surfaceTag("concrete"));
    }
    double area = 0;
    for (size_t i = 0; i < bed.size(); i++) { const P2a a = bed[i], b = bed[(i + 1) % bed.size()]; area += a[0] * b[1] - b[0] * a[1]; }
    std::vector<P2a> ring = bed;
    std::vector<double> ringLift = lift;
    if (!(area > 0)) { std::reverse(ring.begin(), ring.end()); std::reverse(ringLift.begin(), ringLift.end()); }
    std::vector<P2a> inset;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2a p = ring[i];
      const P2a a = ring[(i + ring.size() - 1) % ring.size()], c = ring[(i + 1) % ring.size()];
      double nx = (c[1] - a[1]), nz = -(c[0] - a[0]);
      const double l = jsOr1(jsHypot({nx, nz}));
      nx /= l; nz /= l;
      inset.push_back({p[0] - nx * 0.3, p[1] - nz * 0.3});
    }
    hedge(out, inset, true, 0.6, 0.62, HEDGE, leaf, ringLift);
    // lombard.ts:163 the lift at any point of the bed: inverse-square from its outline's own
    const auto liftAt = [&](double x, double z) -> double {
      double w = 0, t = 0;
      for (size_t i = 0; i < bed.size(); i++) { const double k = 1 / (std::pow(bed[i][0] - x, 2) + std::pow(bed[i][1] - z, 2) + 0.5); w += k; t += k * lift[i]; }
      return t / w;
    };
    // lombard.ts:171 the floor's height at a point: on the triangle it falls in
    const auto floorAt = [&](double x, double z) -> double {
      for (size_t t = 0; t < tri.size(); t += 3) {
        const P2a A = bed[tri[t]], B = bed[tri[t + 1]], C = bed[tri[t + 2]];
        const size_t i = tri[t], j = tri[t + 1], k = tri[t + 2];
        const double d = (B[1] - C[1]) * (A[0] - C[0]) + (C[0] - B[0]) * (A[1] - C[1]);
        if (std::fabs(d) < 1e-9) continue;
        const double u = ((B[1] - C[1]) * (x - C[0]) + (C[0] - B[0]) * (z - C[1])) / d;
        const double v = ((C[1] - A[1]) * (x - C[0]) + (A[0] - C[0]) * (z - C[1])) / d;
        if (u >= -1e-6 && v >= -1e-6 && u + v <= 1 + 1e-6) return u * lift[i] + v * lift[j] + (1 - u - v) * lift[k];
      }
      return liftAt(x, z);
    };
    // lombard.ts:204 the hydrangeas, edge to edge: a jittered lattice inside the hedge
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const auto& q : bed) { x0 = jsMin(x0, q[0]); x1 = jsMax(x1, q[0]); z0 = jsMin(z0, q[1]); z1 = jsMax(z1, q[1]); }
    const double STEP = 1.05;
    for (double x = std::ceil(x0 / STEP) * STEP; x < x1; x += STEP) {
      for (double z = std::ceil(z0 / STEP) * STEP; z < z1; z += STEP) {
        const double jx = x + (hash(x, z, 1) - 0.5) * 0.5, jz = z + (hash(x, z, 2) - 0.5) * 0.5;
        if (!inside(bed, jx, jz) || edgeDist(bed, jx, jz) < 0.75) continue;
        PlantReq q; q.x = jx; q.z = jz; q.species = "hydrangea"; q.h = 0.95 + hash(x, z, 3) * 0.4; q.spin = hash(x, z, 4) * M_PI * 2; q.hasDy = true; q.dy = floorAt(jx, jz) + 0.06;
        out.plants.push_back(q);
      }
    }
  }
  for (size_t i = 0; i < HEDGE_RUNS.size(); i++) hedge(out, HEDGE_RUNS[i], false, 0.6, 0.9, HEDGE, leaf, RUN_LIFT[i]);
}

}  // namespace lombard_ts

inline bool hasLombard(const std::string& k) { return k == "lombardGardens"; }
inline bool buildLombard(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "lombardGardens") lombard_ts::lombardGardens(out, fit);
  else return false;
  return true;
}

}  // namespace lmt16
}  // namespace geo
