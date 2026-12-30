// landmarks/sf/showpieces/russ-building.ts — russBuilding (lmT22). Line by line; `// russ-building.ts:N` tags (numbers are the TS file's).
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "models.hpp"
#include "fit.hpp"
#include "sf_lmt9_common.hpp"
#include "../mesh_builder.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace lmt22 {

/** JS Number.prototype.toFixed(digits) for |x| < 1e21: exact decimal expansion, ties to the larger magnitude, sign off -0 */
inline std::string jsToFixed(double x, int digits) {
  const bool neg = x < 0;
  const double ax = neg ? -x : x;
  char buf[512];
  std::snprintf(buf, sizeof buf, "%.200f", ax);
  std::string s(buf);
  const size_t dot = s.find('.');
  std::string intPart = s.substr(0, dot);
  std::string frac = s.substr(dot + 1, digits);
  const bool up = s[dot + 1 + digits] >= '5';
  std::string digs = intPart + frac;
  if (up) {
    int i = (int)digs.size() - 1;
    while (i >= 0) { if (digs[i] == '9') { digs[i] = '0'; i--; } else { digs[i]++; break; } }
    if (i < 0) digs = "1" + digs;
  }
  std::string r = digits > 0 ? digs.substr(0, digs.size() - digits) + "." + digs.substr(digs.size() - digits) : digs;
  return (neg ? "-" : "") + r;
}

namespace russ_ts {

constexpr double FIXED_ = 0;
inline double Tterra() { return surfaceTag("terracotta"); }
inline double Tgranite() { return surfaceTag("granite"); }
inline double Tmetal() { return surfaceTag("metal"); }
inline const Rgb TERRA{0.84, 0.78, 0.66};
inline const Rgb SPAN{0.7, 0.64, 0.54};
inline const Rgb TRIM{0.89, 0.84, 0.73};
inline const Rgb SHADE{0.42, 0.39, 0.34};
inline const Rgb GLASS{0.17, 0.19, 0.22};
inline const Rgb DOOR{0.12, 0.12, 0.13};
inline const Rgb GRANITE{0.64, 0.62, 0.58};
inline const Rgb ROOF{0.55, 0.52, 0.48};
inline double top(double k) { return 6 + 3.9 * (k - 1); }
inline const double PODIUM = top(2);
inline const double ENDS = top(22);
inline const double WING = top(24);
inline const double FLANK = top(26);
inline const double TOWER = top(31);
constexpr double CROWN = 127.4;
constexpr double SPIRE = 132.6;

struct Fr { double ox, oz, tx, tz, nx, nz, L; };
inline Fr frameOf(const P2& a, const P2& b) {
  double L = jsHypot({b.x - a.x, b.z - a.z});
  if (!(L != 0) || std::isnan(L)) L = 1;
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a.x, a.z, tx, tz, tz, -tx, L};
}
inline V3 P(const Fr& f, double u, double o, double y) { return {f.ox + f.tx * u + f.nx * o, y, f.oz + f.tz * u + f.nz * o}; }
inline P2 pt(const Fr& f, double u, double o) { return {f.ox + f.tx * u + f.nx * o, f.oz + f.tz * u + f.nz * o}; }
inline const std::array<V2, 4> UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

inline void panel(MeshBuilder& out, const Fr& f, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = FIXED_) {
  out.quad({P(f, u0, o, y0), P(f, u1, o, y0), P(f, u1, o, y1), P(f, u0, o, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
}
inline void slab(MeshBuilder& out, const Fr& f, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c,
                 double tag = FIXED_, bool lid = true, bool back = false, bool under = false) {
  auto Q = [&](double u, double o, double y) { return P(f, u, o, y); };
  out.quad({Q(u0, o1, y0), Q(u1, o1, y0), Q(u1, o1, y1), Q(u0, o1, y1)}, V3{f.nx, 0, f.nz}, UV, c, tag);
  out.quad({Q(u0, o0, y0), Q(u0, o1, y0), Q(u0, o1, y1), Q(u0, o0, y1)}, V3{-f.tx, 0, -f.tz}, UV, c, tag);
  out.quad({Q(u1, o1, y0), Q(u1, o0, y0), Q(u1, o0, y1), Q(u1, o1, y1)}, V3{f.tx, 0, f.tz}, UV, c, tag);
  if (lid) out.quad({Q(u0, o0, y1), Q(u0, o1, y1), Q(u1, o1, y1), Q(u1, o0, y1)}, V3{0, 1, 0}, UV, c, tag);
  if (back) out.quad({Q(u1, o0, y0), Q(u0, o0, y0), Q(u0, o0, y1), Q(u1, o0, y1)}, V3{-f.nx, 0, -f.nz}, UV, c, tag);
  if (under) out.quad({Q(u0, o1, y0), Q(u0, o0, y0), Q(u1, o0, y0), Q(u1, o1, y0)}, V3{0, -1, 0}, UV, c, tag);
}
inline std::vector<std::array<double, 2>> archHalf(double u0, double u1, double spring, double rise, int seg) {
  const double w = u1 - u0;
  const double th = jsAcos(0.5);
  const double k = rise / (w * jsSin(th));
  std::vector<std::array<double, 2>> pts;
  for (int i = 0; i <= seg; i++) {
    const double a = ((double)i / seg) * th;
    pts.push_back({u0 + w - w * jsCos(a), spring + w * jsSin(a) * k});
  }
  return pts;
}
inline void archHead(MeshBuilder& out, const Fr& f, double u0, double u1, double spring, double rise, double yTop, double o, const Rgb& c, int seg = 3) {
  const auto L = archHalf(u0, u1, spring, rise, seg);
  const double m = (u0 + u1) / 2;
  for (double side : {1.0, -1.0}) {
    for (int i = 0; i < seg; i++) {
      const double ua = L[i][0], ya = L[i][1];
      const double ub = L[i + 1][0], yb = L[i + 1][1];
      const double A = side > 0 ? ua : 2 * m - ua;
      const double B = side > 0 ? ub : 2 * m - ub;
      out.quad({P(f, A, o, ya), P(f, B, o, yb), P(f, B, o, yTop), P(f, A, o, yTop)}, V3{f.nx, 0, f.nz}, UV, c, FIXED_);
    }
  }
}
inline void pointedPanel(MeshBuilder& out, const Fr& f, double u0, double u1, double y0, double spring, double rise, double o, const Rgb& c, int seg = 3) {
  if (spring > y0) panel(out, f, u0, u1, o, y0, spring, c);
  const auto L = archHalf(u0, u1, spring, rise, seg);
  const double m = (u0 + u1) / 2;
  for (double side : {1.0, -1.0}) {
    for (int i = 0; i < seg; i++) {
      const double ua = L[i][0], ya = L[i][1];
      const double ub = L[i + 1][0], yb = L[i + 1][1];
      const double A = side > 0 ? ua : 2 * m - ua;
      const double B = side > 0 ? ub : 2 * m - ub;
      out.quad({P(f, A, o, ya), P(f, B, o, yb), P(f, m, o, yb), P(f, m, o, spring)}, V3{f.nx, 0, f.nz}, UV, c, FIXED_);
    }
  }
}
inline void pinnacle(MeshBuilder& out, const P2& at, double y0, double h, double w, const Rgb& c) {
  const double r = w * 0.7071;
  prism(out, at.x, at.z, y0, y0 + h * 0.4, r, 4, c, Tterra(), r, false);
  prism(out, at.x, at.z, y0 + h * 0.4, y0 + h, r * 1.15, 4, c, Tterra(), 0, false);
}
struct Wall { Fr f; double y0, y1; bool front; };
inline double baysOf(double L) { return std::max(1.0, jsRound(L / 4.3)); }

inline void parapet(MeshBuilder& out, const Fr& f, double u0, double u1, double y, double h) {
  slab(out, f, u0, u1, -0.45, 0.05, y, y + h, TERRA, Tterra(), false, true);
  slab(out, f, u0 - 0.1, u1 + 0.1, -0.55, 0.15, y + h, y + h + 0.2, TRIM, Tterra(), true, false, true);
}
inline void crownParapet(MeshBuilder& out, const Fr& f, double n, double b, double pw) {
  const double L = f.L;
  const double h = CROWN - TOWER;
  slab(out, f, 0, L, -0.45, 0.05, TOWER, CROWN, TERRA, Tterra(), false, true);
  slab(out, f, -0.1, L + 0.1, -0.55, 0.15, CROWN, CROWN + 0.25, TRIM, Tterra(), true, false, true);
  for (int i = 0; i < n; i++) {
    const double u0 = i * b + pw / 2 + 0.25;
    const double u1 = (i + 1) * b - pw / 2 - 0.25;
    pointedPanel(out, f, u0, u1, TOWER + 0.7, TOWER + h * 0.45, std::min(1.8, (u1 - u0) * 0.8), 0.07, SHADE, 2);
  }
  for (int i = 1; i < n; i++) pinnacle(out, pt(f, i * b, -0.05), CROWN + 0.25, SPIRE - CROWN - 0.25, 0.75, TRIM);
  const P2 c = pt(f, 0.5, -0.5);
  prism(out, c.x, c.z, TOWER, CROWN + 1.6, 1.1, 8, TERRA, Tterra(), 1.1, false);
  prism(out, c.x, c.z, CROWN + 1.6, CROWN + 1.9, 1.3, 8, TRIM, Tterra(), 1.3, true);
  prism(out, c.x, c.z, CROWN + 1.9, SPIRE + 1.2, 1.05, 8, TRIM, Tterra(), 0, false);
}
inline void dress(MeshBuilder& out, const Wall& w, double drop) {
  const Fr& f = w.f;
  const double y1 = w.y1;
  const double L = f.L;
  const bool street = w.y0 <= 0.01;
  const double y0 = street ? -drop : w.y0;
  const bool crown = y1 >= TOWER - 0.1;
  const double R = 0.45;
  if (L < 2.5) { panel(out, f, 0, L, 0, y0, y1, TERRA, Tterra()); parapet(out, f, 0, L, y1, 1.3); return; }
  panel(out, f, 0, L, -R, y0, y1, GLASS);
  if (!street) slab(out, f, 0, L, -R, 0, y0, y0 + 0.35, SPAN, Tterra(), true, false);
  const double n = baysOf(L);
  const double b = L / n;
  const double pw = std::min(1.15, b * 0.27);
  const double headTop = y1;
  const double rise = crown ? std::min(2.6, (b - pw) * 0.75) : std::min(1.4, (b - pw) * 0.45);
  const double spring = crown ? y1 - 0.7 - rise : y1 - 0.4 - rise;
  for (int k = 1; k <= 31; k++) {
    const double y = top(k);
    if (y <= y0 + 0.5 || y >= y1 - 0.5) continue;
    if (crown && y > y1 - 3.9 * 2 - 0.1) continue;
    panel(out, f, 0, L, -0.28, y - 0.25, y + 1.45, SPAN, Tterra());
  }
  for (int i = 0; i < n; i++) {
    const double u0 = i * b + pw / 2;
    const double u1 = (i + 1) * b - pw / 2;
    const double m = (u0 + u1) / 2;
    panel(out, f, m - 0.3, m + 0.3, -0.18, street ? 6 : y0, spring + rise * 0.9, TERRA, Tterra());
    archHead(out, f, u0, u1, spring, rise, headTop, -0.2, TRIM, crown ? 3 : 2);
  }
  for (int i = 0; i <= n; i++) {
    const bool end = i == 0 || i == n;
    const double half = end ? pw * 0.75 : pw / 2;
    const double u0 = std::max(0.0, i * b - half);
    const double u1 = std::min(L, i * b + half);
    slab(out, f, u0, u1, -R, 0, y0, y1, TERRA, Tterra(), false);
  }
  if (street) {
    slab(out, f, 0, L, -R, 0.15, -drop, 0.9, GRANITE, Tgranite(), true);
    slab(out, f, -0.1, L + 0.1, -R, 0.25, PODIUM, PODIUM + 0.55, TRIM, Tterra(), true, false, true);
  }
  slab(out, f, -0.1, L + 0.1, -R, 0.22, y1 - 0.45, y1, TRIM, Tterra(), false, false, true);
  if (crown) {
    crownParapet(out, f, n, b, pw);
  } else {
    parapet(out, f, 0, L, y1, 1.3);
    for (int i = 0; i < n; i += 2) pinnacle(out, pt(f, i * b + (i == 0 ? 0.3 : 0), -0.1), y1 + 1.3, 3.2, 0.7, TRIM);
  }
}
inline bool inside(const std::vector<P2>& ring, const P2& p) {
  bool c = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2& a = ring[i];
    const P2& b = ring[j];
    if ((a.z > p.z) != (b.z > p.z) && p.x < ((b.x - a.x) * (p.z - a.z)) / (b.z - a.z) + a.x) c = !c;
  }
  return c;
}
inline std::vector<double> uniq(std::vector<double> s) {
  std::sort(s.begin(), s.end());
  std::vector<double> r;
  for (double x : s) if (r.empty() || x - r.back() > 0.4) r.push_back(x);
  return r;
}

// russ-building.ts russBuilding
inline void russBuilding(MeshBuilder& out, const Fit& fit) {
  const std::vector<P2> raw = fit.ring && fit.ring->size() >= 3 ? *fit.ring
    : std::vector<P2>{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < raw.size(); i++) { const P2& a = raw[i]; const P2& b = raw[(i + 1) % raw.size()]; area += a.x * b.z - b.x * a.z; }
  std::vector<P2> rv = raw;
  if (!(area >= 0)) std::reverse(rv.begin(), rv.end());
  const std::vector<P2> ring = lmt9::simplifyRing(rv, 0.5);
  size_t fi = 0;
  double best = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const double L = frameOf(ring[i], ring[(i + 1) % ring.size()]).L;
    if (L > best) { best = L; fi = i; }
  }
  const Fr F = frameOf(ring[fi], ring[(fi + 1) % ring.size()]);
  const double W = F.L;
  const double um = W / 2;
  auto at = [&](double u, double d) { return pt(F, u, -d); };
  double dMax = 0;
  std::vector<double> us, ds;
  for (const P2& p : ring) {
    const double u = (p.x - F.ox) * F.tx + (p.z - F.oz) * F.tz;
    const double d = -((p.x - F.ox) * F.nx + (p.z - F.oz) * F.nz);
    us.push_back(u);
    ds.push_back(d);
    dMax = jsMax(dMax, d);
  }
  const double tw = std::max(10.0, std::min(16.0, 0.18 * W));
  const double fw = tw + std::min(7.0, 0.09 * W);
  const double cw = std::min(9.5, 0.11 * W);
  const double cc = std::min(23.5, 0.28 * W);
  const double barD = std::min(20.0, 0.44 * dMax);
  const double towerD = std::min(27.0, 0.6 * dMax);
  const double flankD = towerD - 2.5;
  auto heightAt = [&](double u, double d) -> double {
    const double a = std::abs(u - um);
    if (a <= tw && d <= towerD) return TOWER;
    if (a <= fw && d <= flankD) return FLANK;
    if (d <= barD) return ENDS;
    if (a <= cw) return WING;
    if (a >= cc) return ENDS;
    return PODIUM;
  };
  std::vector<double> uIn = us;
  for (double x : {tw, fw, cw, cc}) { uIn.push_back(um - x); uIn.push_back(um + x); }
  const std::vector<double> ub = uniq(uIn);
  std::vector<double> dIn = ds;
  dIn.push_back(barD); dIn.push_back(towerD); dIn.push_back(flankD);
  const std::vector<double> db = uniq(dIn);
  const int nu = (int)ub.size() - 1;
  const int nd = (int)db.size() - 1;
  std::vector<std::vector<double>> H;
  for (int i = 0; i < nu; i++) {
    H.emplace_back();
    for (int j = 0; j < nd; j++) {
      const double u = (ub[i] + ub[i + 1]) / 2;
      const double d = (db[j] + db[j + 1]) / 2;
      H[i].push_back(inside(ring, at(u, d)) ? heightAt(u, d) : 0);
    }
  }
  auto h = [&](int i, int j) -> double { return (i < 0 || j < 0 || i >= nu || j >= nd ? 0 : H[i][j]); };
  const P2 door = at(um, -2);
  const double drop = fit.groundAt ? std::max(0.0, std::min(6.0, fit.groundAt(door.x, door.z))) : 0;
  const size_t v0 = out.positions.size();
  struct Seg { std::string key; double a, b, y0, y1; int dir; double line; };
  std::vector<Seg> segs;
  for (int i = 0; i < nu; i++) {
    for (int j = 0; j < nd; j++) {
      const double y1 = H[i][j];
      if (y1 <= 0) continue;
      const double nb[4][4] = {{(double)i, (double)j - 1, 0, db[j]}, {(double)i, (double)j + 1, 1, db[j + 1]}, {(double)i - 1, (double)j, 2, ub[i]}, {(double)i + 1, (double)j, 3, ub[i + 1]}};
      for (const auto& e : nb) {
        const int ni = (int)e[0], nj = (int)e[1], dir = (int)e[2];
        const double line = e[3];
        const double y0 = h(ni, nj);
        if (y0 >= y1) continue;
        const double alA = dir < 2 ? ub[i] : db[j];
        const double alB = dir < 2 ? ub[i + 1] : db[j + 1];
        segs.push_back({std::to_string(dir) + ":" + jsToFixed(line, 2) + ":" + jsNumberToString(y0) + ":" + jsNumberToString(y1), alA, alB, y0, y1, dir, line});
      }
    }
  }
  std::stable_sort(segs.begin(), segs.end(), [](const Seg& p, const Seg& q) { return p.key < q.key || (p.key == q.key && p.a < q.a); });
  std::vector<Seg> walls;
  for (const Seg& s : segs) {
    if (!walls.empty() && walls.back().key == s.key && std::abs(walls.back().b - s.a) < 0.05) walls.back().b = s.b;
    else walls.push_back(s);
  }
  for (const Seg& s : walls) {
    P2 A, B;
    if (s.dir == 0) { A = at(s.a, s.line); B = at(s.b, s.line); }
    else if (s.dir == 1) { A = at(s.b, s.line); B = at(s.a, s.line); }
    else if (s.dir == 2) { A = at(s.line, s.b); B = at(s.line, s.a); }
    else { A = at(s.line, s.a); B = at(s.line, s.b); }
    Fr f = frameOf(A, B);
    const double want0 = s.dir == 0 ? F.nx : s.dir == 1 ? -F.nx : s.dir == 2 ? -F.tx : F.tx;
    const double want1 = s.dir == 0 ? F.nz : s.dir == 1 ? -F.nz : s.dir == 2 ? -F.tz : F.tz;
    if (f.nx * want0 + f.nz * want1 < 0) f = frameOf(B, A);
    dress(out, {f, s.y0, s.y1, s.dir == 0 && s.line < 0.5}, drop);
  }
  for (int i = 0; i < nu; i++) {
    for (int j = 0; j < nd; j++) {
      const double y = H[i][j];
      if (y <= 0) continue;
      const P2 q[4] = {at(ub[i], db[j]), at(ub[i + 1], db[j]), at(ub[i + 1], db[j + 1]), at(ub[i], db[j + 1])};
      out.quad({V3{q[0].x, y, q[0].z}, V3{q[1].x, y, q[1].z}, V3{q[2].x, y, q[2].z}, V3{q[3].x, y, q[3].z}}, V3{0, 1, 0}, UV, ROOF, Tterra());
    }
  }
  const double E = 7.6;
  slab(out, F, um - E, um + E, -0.2, 0.55, -drop, PODIUM + 0.9, TERRA, Tterra(), true);
  slab(out, F, um - E - 0.1, um + E + 0.1, -0.2, 0.75, PODIUM + 0.9, PODIUM + 1.4, TRIM, Tterra(), true, false, true);
  slab(out, F, um - E - 0.05, um + E + 0.05, -0.2, 0.7, -drop, 0.9, GRANITE, Tgranite(), true);
  const double arches[3][3] = {{um - 4.9, 2.6, 5.4}, {um, 4.4, 6.6}, {um + 4.9, 2.6, 5.4}};
  for (const auto& ar : arches) {
    const double m = ar[0], w = ar[1], spring = ar[2];
    const double rise = w * 0.8;
    pointedPanel(out, F, m - w / 2 - 0.35, m + w / 2 + 0.35, 0, spring, rise + 0.45, 0.57, TRIM, 3);
    pointedPanel(out, F, m - w / 2, m + w / 2, 0, spring, rise, 0.59, DOOR, 3);
    panel(out, F, m - w / 2, m + w / 2, 0.6, spring - 1.1, spring - 0.9, TRIM);
    panel(out, F, m - 0.07, m + 0.07, 0.6, spring - 0.9, spring + rise * 0.85, TRIM);
  }
  for (double m : {um - E, um - 2.45, um + 2.45, um + E}) {
    pinnacle(out, pt(F, std::min(um + E - 0.35, std::max(um - E + 0.35, m)), 0.25), PODIUM + 1.4, 3.4, 0.7, TRIM);
  }
  const P2 fp = at(um, towerD / 2);
  prism(out, fp.x, fp.z, TOWER, SPIRE + 7, 0.09, 6, {0.86, 0.86, 0.84}, Tmetal(), 0.05);
  if (drop > 0) for (size_t k = v0 + 1; k < out.positions.size(); k += 3) out.positions[k] += drop;
}

}  // namespace russ_ts

inline bool hasRuss(const std::string& k) { return k == "russBuilding"; }
inline bool buildRuss(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "russBuilding") russ_ts::russBuilding(out, f);
  else return false;
  return true;
}

}  // namespace lmt22
}  // namespace geo
