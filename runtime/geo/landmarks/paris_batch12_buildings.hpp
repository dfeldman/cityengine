// landmarks/paris/batch12/buildings.ts — batch 12's buildings, line-by-line. `// batch12/buildings.ts:N` tags on every block.
// The 3 ready rows: perretFranklin, palatino, malakoffSlab. File-local names live in geo::batch12_buildings_ts.
// Side channels: none of these builders calls sign()/clocks/water, so there are no no-ops here.
// Not ported here: maisonCambodge (not a ready row; it is the only user of openSide).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {

namespace batch12_buildings_ts {  // buildings.ts file-local names
using P = std::array<double, 2>;  // TS: type P = [number, number]
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// buildings.ts:15 — wall(out, a, b, y0, y1, c, off = 0): a vertical quad a→b, facing right of travel
inline void wall(MeshBuilder& out, P a, P b, double y0, double y1, const Rgb& c, double off = 0) {
  const double dx = b[0] - a[0], dz = b[1] - a[1], l = jsHypot({dx, dz}) != 0 ? jsHypot({dx, dz}) : 1, nx = dz / l, nz = -dx / l;
  out.quad({{{a[0] + nx * off, y0, a[1] + nz * off}, {b[0] + nx * off, y0, b[1] + nz * off}, {b[0] + nx * off, y1, b[1] + nz * off}, {a[0] + nx * off, y1, a[1] + nz * off}}},
           {nx, 0, nz}, UV, c, 0);
}
// buildings.ts:20 — along(a, b, t): a part of the way from a to b, as a point
inline P along(P a, P b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t}; }
// buildings.ts:21 — flat(out, q, y, c): a horizontal quad over the points q (3 or 4 of them)
inline void flat(MeshBuilder& out, const std::vector<P>& q, double y, const Rgb& c) {
  std::array<V3, 4> pts{};
  for (size_t i = 0; i < 4; i++) pts[i] = {q[i][0], y, q[i][1]};
  out.quad(pts, {0, 1, 0}, UV, c, 0);
}
// buildings.ts:23 — blk(out, x0, x1, z0, z1, y0, y1, c): a box between the given limits
inline void blk(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, std::fabs(x1 - x0) / 2, (y1 - y0) / 2, std::fabs(z1 - z0) / 2, c);
}
// buildings.ts:226 — shadeC(c)
inline Rgb shadeC(const Rgb& c) { return {c[0] * 0.8, c[1] * 0.8, c[2] * 0.8}; }
}  // namespace batch12_buildings_ts

namespace batch12_buildings {
using namespace batch12_buildings_ts;

// buildings.ts:27 — perretFranklin (25 bis rue Franklin, Perret, 1903)
inline void perretFranklin(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx, hz = fit.hz, H = fit.height, s = hx / 7.9;
  const Rgb tile = hex("#c2bca6"), frame = hex("#eeeadc"), panel = hex("#a8a288"), glass = hex("#2f3c44"), shutter = hex("#f0ecdf"), rail = hex("#34383a");
  const double F0 = 4.6, FH = 3.05, N = 8, top = F0 + FH * N, xI = hx * 0.37, zF = -hz;
  blk(out, -hx, hx, zF, hz, 0, F0, frame);                                                    // the ground floor, full width
  wall(out, {-xI, zF}, {xI, zF}, 0.5, F0 - 0.5, hex("#2c3338"), 0.03);                        // its shop
  for (double x : {-hx * 0.86, hx * 0.86}) wall(out, {x - 1, zF}, {x + 1, zF}, 0.3, F0 - 0.7, hex("#3a4347"), 0.03);
  blk(out, -hx, hx, zF - 0.25, zF + 3.6, F0 - 0.25, F0, frame);                               // the first-floor slab, running across the U
  wall(out, {-xI, zF - 0.25}, {xI, zF - 0.25}, F0, F0 + 1, rail, 0);
  blk(out, -hx, hx, zF + 3.6, hz, F0, top, tile);                                             // the block behind: no court
  const double stripX = -hx + 2.2 * s;
  blk(out, -hx, stripX, zF + 0.8, zF + 3.6, F0, top, frame);                                  // the narrow glazed strip set back beside one flank
  auto flank = [&](double x0, double x1) {
    blk(out, x0, x1, zF, zF + 3.6, F0, top, tile);
    const P a{x0, zF}, b{x1, zF};
    for (int k = 0; k < N; k++) {
      const double y = F0 + FH * k;
      wall(out, along(a, b, 0.1), along(a, b, 0.9), y + 0.3, y + FH - 0.3, panel, 0.02);      // the tiled panel
      wall(out, along(a, b, 0.24), along(a, b, 0.76), y + 0.55, y + FH - 0.55, k % 2 ? shutter : glass, 0.05);
      wall(out, along(a, b, 0.24), along(a, b, 0.76), y + 0.5, y + 1.15, rail, 0.09);
      blk(out, x0, x1, zF - 0.12, zF + 0.05, y - 0.13, y + 0.13, frame);                       // the frame's beam
    }
    for (double x : {x0 + 0.13, x1 - 0.13}) blk(out, x - 0.16, x + 0.16, zF - 0.14, zF + 0.05, F0, top, frame);  // its posts
  };
  flank(stripX, -xI);
  flank(xI, hx);
  for (int k = 0; k < N; k++) wall(out, {stripX - 2 * s, zF + 0.8}, {stripX - 0.2 * s, zF + 0.8}, F0 + FH * k + 0.3, F0 + FH * k + FH - 0.3, glass, 0.04);
  // the U, left to right: the angled bay, the central bow, the angled bay
  const std::vector<P> u = {{-xI, zF + 0.7}, {-1.45 * s, zF + 3.6}, {-0.95 * s, zF + 2.5}, {0.95 * s, zF + 2.5}, {1.45 * s, zF + 3.6}, {xI, zF + 0.7}};
  for (int k = 0; k < N; k++) {
    const double y = F0 + FH * k;
    for (size_t i = 0; i + 1 < u.size(); i++) {
      const P a = u[i], b = u[i + 1];
      const bool bay = i != 1 && i != 3;
      wall(out, a, b, y, y + FH, frame);
      wall(out, along(a, b, 0.08), along(a, b, 0.92), y + 0.25, y + FH - 0.3, glass, 0.03);
      const double lip = bay ? 0.45 : 0.1;
      wall(out, a, b, y - 0.1, y + 0.12, frame, lip);                                         // the slab's edge, each floor's balcony
      const double dx = b[0] - a[0], dz = b[1] - a[1], l = jsHypot({dx, dz}), nx = dz / l * lip, nz = -dx / l * lip;
      flat(out, {a, b, {b[0] + nx, b[1] + nz}, {a[0] + nx, a[1] + nz}}, y + 0.12, frame);
      if (bay) wall(out, a, b, y + 0.12, y + 1.05, rail, lip);
    }
  }
  flat(out, {{-xI, zF + 0.7}, {xI, zF + 0.7}, {xI, zF + 3.7}, {-xI, zF + 3.7}}, top, frame);  // the U's head closed off above the top storey
  wall(out, {-xI, zF + 0.7}, {xI, zF + 0.7}, top - 0.5, top, frame, 0);
  // the terraced top: an attic behind the U, a lantern stepping back on each flank, the roof garden between them
  blk(out, -xI, xI, zF + 5.2, hz, top, top + 3.2, frame);
  wall(out, {-xI * 0.8, zF + 5.2}, {xI * 0.8, zF + 5.2}, top + 0.5, top + 2.6, glass, 0.03);
  blk(out, -xI, xI, zF + 5.2, hz, top + 3.2, top + 3.9, hex("#4f6b3c"));                       // the garden
  for (double x : {-1.3 * s, 1.3 * s}) prism(out, x, zF + 8, top + 3.9, std::max(H, top + 5.6), 0.9, 6, hex("#3f5d45"), 0, 0.15);
  for (const P& xs : std::vector<P>{{-xI, stripX}, {xI, hx}}) {
    const double x0 = xs[0], x1 = xs[1];
    const double lo = std::min(x0, x1), hi = std::max(x0, x1), m = (lo + hi) / 2, w = (hi - lo) / 2;
    blk(out, lo + 0.25, hi - 0.25, zF + 0.4, zF + 4.4, top, top + 2.7, tile);
    wall(out, {m - w * 0.5, zF + 0.4}, {m + w * 0.5, zF + 0.4}, top + 0.3, top + 2.3, glass, 0.03);
    wall(out, {lo, zF}, {hi, zF}, top, top + 0.9, rail, -0.05);
    blk(out, m - w * 0.65, m + w * 0.65, zF + 1, zF + 3.6, top + 2.7, H - 0.5, frame);
    wall(out, {m - w * 0.35, zF + 1}, {m + w * 0.35, zF + 1}, top + 3, H - 1, glass, 0.03);
    blk(out, m - 0.5, m + 0.5, zF + 1.6, zF + 2.8, H - 0.5, H + 0.7, hex("#8b8c88"));          // the chimney
  }
  for (int k = 0; k < N; k++) for (double x : {-hx * 0.6, 0.0, hx * 0.6}) wall(out, {x + 0.8, hz}, {x - 0.8, hz}, F0 + FH * k + 0.5, F0 + FH * k + 2.3, glass, 0.03);
}

// buildings.ts:165 — palatino
inline void palatino(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx, hz = fit.hz, H = fit.height, inset = std::min(3.2, hz * 0.35), P0 = 15, C = 4.6, T = P0 + C;
  const Rgb white = hex("#f1f1ec"), lip = hex("#fbfbf7"), glass = hex("#3e5361"), conc = hex("#c7c5bb"), dark = hex("#555a5c"), slate = hex("#7b8387");
  // the podium's plan: a stadium, its long sides bowed, anticlockwise
  const double pz = hz - inset, rr = pz;
  std::vector<P> plan;
  auto bow = [&](double x) { return 1.6 * (1 - std::pow(x / (hx - rr), 2)); };
  const double hxP = hx - 1.2;
  const int NS = 16;
  for (int i = 0; i <= NS; i++) { const double x = -(hxP - rr) + (2 * (hxP - rr) * i) / NS; plan.push_back({x, -pz - bow(x * (hx - rr) / (hxP - rr)) + 1.6}); }
  for (int i = 1; i < 6; i++) { const double a = -M_PI / 2 + (M_PI * i) / 6; plan.push_back({hxP - rr + jsCos(a) * rr, jsSin(a) * (rr - 0.8)}); }
  for (int i = 0; i <= NS; i++) { const double x = hxP - rr - (2 * (hxP - rr) * i) / NS; plan.push_back({x, pz - 1.6 + bow(x * (hx - rr) / (hxP - rr))}); }
  for (int i = 1; i < 6; i++) { const double a = M_PI / 2 + (M_PI * i) / 6; plan.push_back({-(hxP - rr) + jsCos(a) * rr, jsSin(a) * (rr - 0.8)}); }
  const int floors = 4;
  const double fh = P0 / floors;
  for (size_t i = 0; i < plan.size(); i++) {
    const P a = plan[i], b = plan[(i + 1) % plan.size()];
    wall(out, a, b, 0, P0, white);
    wall(out, a, b, 0, 2.8, hex("#39454c"), 0.03);
    const double dx = b[0] - a[0], dz = b[1] - a[1], l = jsHypot({dx, dz}) != 0 ? jsHypot({dx, dz}) : 1, nx = dz / l * 0.45, nz = -dx / l * 0.45;
    for (int k = 1; k <= floors; k++) {
      const double y = fh * k;
      wall(out, a, b, y - 1.0, y - 0.1, lip, 0.45);                                           // the white band, rounding the curve
      if (k < floors) flat(out, {a, b, {b[0] + nx, b[1] + nz}, {a[0] + nx, a[1] + nz}}, y - 0.1, lip);
      if (k > 0) wall(out, a, b, y - fh + 0.1, y - 1.0, glass, 0.04);                         // the ribbon window
    }
  }
  // the shadow behind the brackets, then the brackets: wedges standing out from the podium to carry the tower's soffit
  blk(out, -hxP + 2, hxP - 2, -pz + 0.3, pz - 0.3, P0, T, dark);
  auto wedge = [&](double x, double z0, double z1, double w) {
    const Rgb c = shadeC(conc);
    wall(out, {x - w, z1}, {x + w, z1}, T - 0.6, T, conc);
    out.quad({{{x - w, P0, z0}, {x + w, P0, z0}, {x + w, T - 0.6, z1}, {x - w, T - 0.6, z1}}}, {0, -0.55, jsSign(z1 - z0) * 0.83}, UV, c, 0);
    for (double sx : {-1.0, 1.0}) out.quad({{{x + sx * w, P0, z0}, {x + sx * w, P0, z0}, {x + sx * w, T - 0.6, z1}, {x + sx * w, T, z1}}}, {sx, 0, 0}, UV, c, 0);
    for (double sx : {-1.0, 1.0}) out.quad({{{x + sx * w, P0, z0}, {x + sx * w, T, z1}, {x + sx * w, T, z0}, {x + sx * w, P0, z0}}}, {sx, 0, 0}, UV, c, 0);
    blk(out, x - w, x + w, std::min(z0, z1), std::max(z0, z1), T - 0.01, T, conc);
  };
  const int bays = (int)jsRound((2 * hx) / 6.2);
  for (int i = 0; i < bays; i++) {
    const double x = -hx + (2 * hx * (i + 0.5)) / bays;
    wedge(x, -pz + 1.0, -hz, 1.0);
    wedge(x, pz - 1.0, hz, 1.0);
  }
  blk(out, -hx, hx, -hz, hz, T - 0.5, T, conc);                                               // the soffit beam the brackets carry
  // the tower: white piers, tall windows, slate panels, a floor line heavier every second storey
  blk(out, -hx, hx, -hz, hz, T, H - 2.8, white);
  const int nF = (int)std::floor((H - 2.8 - T) / 3);
  const double bw = 2 * hx / jsRound((2 * hx) / 3.1);
  const int nB = (int)jsRound((2 * hx) / bw);
  for (double sd : {-1.0, 1.0}) {
    const double z = sd * hz;
    const P a = sd < 0 ? P{-hx, z} : P{hx, z}, b = sd < 0 ? P{hx, z} : P{-hx, z};
    for (int i = 0; i < nB; i++) for (int k = 0; k < nF; k++) {
      const double y = T + 3 * k, t0 = (double)i / nB, t1 = (double)(i + 1) / nB;
      const P pa = along(a, b, t0 + (t1 - t0) * 0.2), pb = along(a, b, t0 + (t1 - t0) * 0.8);
      if ((i + (k >> 1)) % 3 == 2) wall(out, pa, pb, y + 1.3, y + 2.7, slate, 0.03);
      else wall(out, pa, pb, y + 0.5, y + 2.7, glass, 0.03);
    }
    for (int i = 0; i <= nB; i += 2) { const P p = along(a, b, (double)i / nB); blk(out, p[0] - 0.22, p[0] + 0.22, z - 0.3, z + 0.3, T, H - 2.8, lip); }
  }
  for (double sx : {-1.0, 1.0}) {
    const P a = sx < 0 ? P{-hx, hz} : P{hx, -hz}, b = sx < 0 ? P{-hx, -hz} : P{hx, hz};
    for (int k = 0; k < nF; k++) for (int i = 0; i < 4; i++) wall(out, along(a, b, (i + 0.2) / 4), along(a, b, (i + 0.8) / 4), T + 3 * k + 0.5, T + 3 * k + 2.7, glass, 0.03);
  }
  blk(out, -hx + 1.6, hx - 1.6, -hz + 1.4, hz - 1.4, H - 2.8, H, hex("#e4e4de"));              // the set-back top storey
  blk(out, -hx, hx, -hz, hz, H - 3.1, H - 2.8, lip);
}

// buildings.ts:232 — SLAB: the Malakoff slab's plan (traced from way/83794703), across the axis from the SW end to the NE
inline const std::vector<P> SLAB = {{-6.2, -3}, {-14.5, -0.3}, {-14.3, 2.9}, {-11.1, 6.6}, {-8.8, 8.3}, {-7.5, 7.9}, {-7.1, 8.2}, {-7.7, 9.1}, {-9.1, 7.8}, {-11.5, 6.2}, {-14.9, 2.5}, {-12.4, 1.1}, {-5.6, -3}};
// buildings.ts:234 — STEPS: metres along the plan (0-1) where each step starts, and its height
inline const std::vector<P> STEPS = {{0, 51}, {0.18, 57}, {0.35, 63}, {0.47, 69}, {0.66, 75}};

// buildings.ts:238 — across(f): the slab's cross-section at fraction f along the plan (SLAB, interpolated)
inline P acrossSlab(double f) {
  const double t = std::min(0.999, std::max(0.0, (f - 0.02) / 0.96)) * (double)(SLAB.size() - 1);
  const size_t i = (size_t)std::floor(t);
  const double q = t - (double)i;
  return {SLAB[i][0] * (1 - q) + SLAB[i + 1][0] * q, SLAB[i][1] * (1 - q) + SLAB[i + 1][1] * q};
}
// buildings.ts:240 — placeBy(sg) (a lambda in malakoffSlab): the frame's U (along the ring) and V (across it); `miss` is how far the ring sits outside the plan
struct Placed { P U, V; double u0, u1, vc, vMid, miss; };
// buildings.ts:244 — to(f, v): a point of the frame, at fraction f along and v across
inline P placedTo(const Placed& pl, double f, double v) {
  const double u = pl.u0 + (pl.u1 - pl.u0) * f, w = v - pl.vMid + pl.vc;
  return {pl.U[0] * u + pl.V[0] * w, pl.U[1] * u + pl.V[1] * w};
}
// buildings.ts:237 — malakoffSlab (rue Savier; parts of way/83794703). One long curved wall, stepping up along its length.
inline void malakoffSlab(MeshBuilder& out, const Fit& fit) {
  std::vector<P2> r;
  if (fit.ring) r = *fit.ring;
  else r = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const double n = (double)r.size();
  double sx = 0, sz = 0;
  for (const P2& p : r) { sx += p.x; sz += p.z; }
  const double mx = sx / n, mz = sz / n;
  double xx = 0, zz = 0, xz = 0;
  for (const P2& p : r) { xx += (p.x - mx) * (p.x - mx); zz += (p.z - mz) * (p.z - mz); xz += (p.x - mx) * (p.z - mz); }
  const double th = 0.5 * jsAtan2(2 * xz, xx - zz);
  double vmin = 1e300, vmax = -1e300;
  for (const P& p : SLAB) for (double v : p) { vmin = std::min(vmin, v); vmax = std::max(vmax, v); }
  const double vMid = (vmin + vmax) / 2;
  auto placeBy = [&](double sg) {
    Placed pl;
    pl.U = {jsCos(th) * sg, jsSin(th) * sg};
    pl.V = {-pl.U[1], pl.U[0]};
    std::vector<double> us, vr;
    for (const P2& p : r) { us.push_back(p.x * pl.U[0] + p.z * pl.U[1]); vr.push_back(p.x * pl.V[0] + p.z * pl.V[1]); }
    pl.u0 = *std::min_element(us.begin(), us.end());
    pl.u1 = *std::max_element(us.begin(), us.end());
    pl.vc = (*std::min_element(vr.begin(), vr.end()) + *std::max_element(vr.begin(), vr.end())) / 2;
    pl.vMid = vMid;
    pl.miss = 0;
    for (size_t i = 0; i < r.size(); i++) {
      const double f = (us[i] - pl.u0) / (pl.u1 - pl.u0);
      const P ab = acrossSlab(f);
      const double w = vr[i] - pl.vc + vMid;
      const double m = std::max(0.0, std::max(ab[0] - w, w - ab[1]));
      pl.miss += m * m;
    }
    return pl;
  };
  const Placed A = placeBy(1), B = placeBy(-1);
  const Placed pl = A.miss <= B.miss ? A : B;
  const Rgb cream = hex("#e7dfc8"), glass = hex("#59646b"), shadow = hex("#a89f88"), roofC = hex("#8a8880"), parapet = hex("#d9d1b8");
  const int NS = 26;
  const double FH = 3.05;
  auto hAt = [&](double f) { double h = STEPS[0][1]; for (const P& g : STEPS) if (f >= g[0]) h = g[1]; return h; };
  for (int i = 0; i < NS; i++) {
    const double f0 = (double)i / NS, f1 = (double)(i + 1) / NS, h = hAt((f0 + f1) / 2);
    const P ab0 = acrossSlab(f0), ab1 = acrossSlab(f1);
    const P lo0 = placedTo(pl, f0, ab0[0]), lo1 = placedTo(pl, f1, ab1[0]), hi0 = placedTo(pl, f0, ab0[1]), hi1 = placedTo(pl, f1, ab1[1]);
    for (const auto& pq : std::vector<std::pair<P, P>>{{lo0, lo1}, {hi1, hi0}}) {
      const P p = pq.first, q = pq.second;
      wall(out, p, q, 0, h, cream);
      const int floors = (int)std::floor((h - 5.5) / FH);
      wall(out, p, q, 0, 4.6, hex("#55524c"), 0.03);  // the dark foot
      for (int k = 0; k < floors; k++) {
        const double y = 5.5 + FH * k;
        if (i % 5 == 2) { wall(out, p, q, y - 0.1, y + FH + 0.1, shadow, 0.02); continue; }  // the recessed column of loggias breaking the wall into towers
        wall(out, p, q, y + 0.9, y + 2.5, glass, 0.04);  // the ribbon
      }
      wall(out, p, q, h - 1.1, h + 0.7, parapet, 0.05);
    }
    flat(out, {lo0, lo1, hi1, hi0}, h + 0.4, roofC);
    if (i == 0) wall(out, hi0, lo0, 0, h + 0.7, cream);
    if (i == NS - 1) wall(out, lo1, hi1, 0, h + 0.7, cream);
    const double nxt = i < NS - 1 ? hAt((f1 + f1 + 1.0 / NS) / 2) : h;
    if (nxt != h) {
      const P lp = nxt < h ? lo1 : hi1, hp = nxt < h ? hi1 : lo1;
      wall(out, lp, hp, std::min(h, nxt), std::max(h, nxt) + 0.7, cream);  // the riser where it steps
      const int steps = (int)std::floor(std::fabs(h - nxt) / FH);
      for (int k = 0; k < steps; k++) wall(out, along(lp, hp, 0.2), along(lp, hp, 0.8), std::min(h, nxt) + FH * k + 1, std::min(h, nxt) + FH * k + 2.5, glass, 0.04);
    }
  }
}

}  // namespace batch12_buildings

}  // namespace geo
