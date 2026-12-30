// sdf.hpp — assetkit/dogkit/src/sdf.ts: soft primitives and their blended field (round cones, tapered boxes, lenses; exponential smooth-min). Bones are resolved to BONES() indices at construction.
#pragma once
#include <optional>
#include <unordered_map>
#include "dkmath.hpp"
namespace geo { namespace dogs {
using avatarkit::jsExp; using avatarkit::jsLog;
enum Region { R_back, R_chest, R_belly, R_neck, R_head, R_muzzle, R_nose, R_jaw, R_lip, R_brow, R_cheek, R_frontleg, R_hindleg, R_paw, R_tail, R_rump, R_ear, R_feather, R_mouth, R_nostril, R_lid, NREG };
inline int boneIndexOf(const std::string& n) {
  static const std::unordered_map<std::string, int> M = [] { std::unordered_map<std::string, int> m; const auto& b = BONES(); for (size_t i = 0; i < b.size(); i++) m[b[i]] = (int)i; return m; }();
  return M.at(n);
}
enum class Kind { cone, box, lens };
using Opt = std::optional<double>;
struct PrimSpec {   // sdf.ts:25
  V3 a{}, b{}; double ra = 0, rb = 0;
  Opt sx, sy, sz; std::optional<V3> up; double k = 0;
  int bone = 0, bone2 = -1; int region = R_back;
  Opt fur; bool unit = false; Kind kind = Kind::cone;
  Opt bx0, by0, bx1, by1, round; Opt lw, lu, ll; bool sub = false;
};
struct Prim : PrimSpec {
  V3 ox{}, oy{}, oz{}; double isx = 1, isy = 1, isz = 1, minScale = 1, l = 0;
  double cu = 0, Ru = 0, cl = 0, Rl = 0; double box[6] = {};
};
inline Prim makePrim(const PrimSpec& ps) {   // sdf.ts:65
  const double sx = ps.sx.value_or(1), sy = ps.sy.value_or(1), sz = ps.sz.value_or(1);
  const V3 ab = sub(ps.b, ps.a);
  const double L = len(ab);
  const V3 oz = L > 1e-9 ? norm(ab) : V3{0, 0, 1};
  V3 up = ps.up.value_or(V3{0, 1, 0});
  if (std::fabs(dot(up, oz)) > 0.98) up = {0, 0, 1};
  const V3 ox = norm(cross(up, oz));
  const V3 oy = cross(oz, ox);
  double rmax;
  if (ps.kind == Kind::box) rmax = jsHypot({jsMax(ps.bx0.value_or(0), ps.bx1.value_or(0)), jsMax(ps.by0.value_or(0), ps.by1.value_or(0))}) * jsMax(sx, sy);
  else if (ps.kind == Kind::lens) rmax = jsHypot({ps.lw.value_or(0), jsMax(ps.lu.value_or(0), ps.ll.value_or(0))});
  else rmax = jsMax(ps.ra, ps.rb) * jsMax(jsMax(sx, sy), sz);
  const double pad = rmax + 5 * ps.k;
  Prim q; static_cast<PrimSpec&>(q) = ps;
  for (int a = 0; a < 3; a++) { q.box[a] = std::min(ps.a[a], ps.b[a]) - pad; q.box[a + 3] = std::max(ps.a[a], ps.b[a]) + pad; }
  q.ox = ox; q.oy = oy; q.oz = oz; q.isx = 1 / sx; q.isy = 1 / sy; q.isz = 1 / sz; q.minScale = jsMin(jsMin(sx, sy), sz); q.l = L / sz;
  if (ps.kind == Kind::lens) {
    const double w = ps.lw.value_or(1), u = ps.lu.value_or(0.5), lo = ps.ll.value_or(0.4);
    q.cu = (u * u - w * w) / (2 * u); q.Ru = u - q.cu;
    q.cl = (w * w - lo * lo) / (2 * lo); q.Rl = lo + q.cl;
  }
  return q;
}
inline double taperBox(double x, double y, double z, const Prim& q) {   // sdf.ts:117
  const double t = q.l > 1e-9 ? jsMin(1, jsMax(0, z / q.l)) : 0;
  const double r = q.round.value_or(0);
  const double hx = q.bx0.value_or(0) + (q.bx1.value_or(0) - q.bx0.value_or(0)) * t;
  const double hy = q.by0.value_or(0) + (q.by1.value_or(0) - q.by0.value_or(0)) * t;
  const double hz = q.l / 2;
  const double dx = std::fabs(x) - hx + r, dy = std::fabs(y) - hy + r, dz = std::fabs(z - hz) - hz + r;
  const double ox = jsMax(dx, 0), oy = jsMax(dy, 0), oz = jsMax(dz, 0);
  return jsHypot({ox, oy, oz}) + jsMin(jsMax(jsMax(dx, dy), dz), 0) - r;
}
inline double smax(double a, double b, double k) {   // sdf.ts:131
  const double h = jsMin(1, jsMax(0, 0.5 - 0.5 * (b - a) / k));
  return b + (a - b) * h + k * h * (1 - h);
}
inline double roundCone(double x, double y, double z, double l, double r1, double r2) {   // sdf.ts:137
  if (l < 1e-9) return jsHypot({x, y, z}) - jsMax(r1, r2);
  const double rr = r1 - r2;
  const double l2 = l * l;
  const double a2 = l2 - rr * rr;
  if (a2 <= 0) return jsHypot({x, y, z - (r1 > r2 ? 0 : l)}) - jsMax(r1, r2);
  const double il2 = 1 / l2;
  const double yy = z * l;
  const double zz = yy - l2;
  const double qx = x * l2, qy = y * l2, qz = z * l2 - l * yy;
  const double x2 = qx * qx + qy * qy + qz * qz;
  const double y2 = yy * yy * l2;
  const double z2 = zz * zz * l2;
  const double k = jsSign(rr) * rr * rr * x2;
  if (jsSign(zz) * a2 * z2 > k) return std::sqrt(x2 + z2) * il2 - r2;
  if (jsSign(yy) * a2 * y2 < k) return std::sqrt(x2 + y2) * il2 - r1;
  return (std::sqrt(x2 * a2 * il2) + yy * rr) * il2 - r1;
}
inline double primDist(const Prim& q, double x, double y, double z) {   // sdf.ts:101
  const double px = x - q.a[0], py = y - q.a[1], pz = z - q.a[2];
  const double lx = (px * q.ox[0] + py * q.ox[1] + pz * q.ox[2]) * q.isx;
  const double ly = (px * q.oy[0] + py * q.oy[1] + pz * q.oy[2]) * q.isy;
  const double lz = (px * q.oz[0] + py * q.oz[1] + pz * q.oz[2]) * q.isz;
  if (q.kind == Kind::box) return taperBox(lx, ly, lz, q) * q.minScale;
  if (q.kind == Kind::lens) {
    const double d2 = jsMax(jsHypot({lx, ly - q.cu}) - q.Ru, jsHypot({lx, ly - q.cl}) - q.Rl);
    const double dz = std::fabs(lz - q.l / 2) - q.l / 2;
    return jsMax(d2, dz) * q.minScale;
  }
  return roundCone(lx, ly, lz, q.l, q.ra, q.rb) * q.minScale;
}
inline double primT(const Prim& q, double x, double y, double z) {   // sdf.ts:162
  const V3 ab = sub(q.b, q.a);
  const double l2 = dot(ab, ab);
  if (l2 < 1e-12) return 0;
  const double t = ((x - q.a[0]) * ab[0] + (y - q.a[1]) * ab[1] + (z - q.a[2]) * ab[2]) / l2;
  return t < 0 ? 0 : t > 1 ? 1 : t;
}
/** A coarse uniform grid of primitive lists (sdf.ts:178). Owns copies of the prims; cells hold indices in prim order. */
struct PrimIndex {
  std::vector<Prim> prims; std::vector<std::vector<int>> cells; int n = 16; double lo[3], inv[3];
  PrimIndex() = default;
  explicit PrimIndex(std::vector<Prim> ps, int n_ = 16) : prims(std::move(ps)), n(n_) {
    double hi[3] = {-INFINITY, -INFINITY, -INFINITY}; lo[0] = lo[1] = lo[2] = INFINITY;
    for (const Prim& q : prims) for (int a = 0; a < 3; a++) { lo[a] = std::min(lo[a], q.box[a]); hi[a] = std::max(hi[a], q.box[a + 3]); }
    for (int a = 0; a < 3; a++) inv[a] = n / jsMax(1e-6, hi[a] - lo[a]);
    cells.assign((size_t)n * n * n, {});
    for (size_t i = 0; i < prims.size(); i++) {
      const Prim& q = prims[i];
      int r[3][2]; for (int a = 0; a < 3; a++) { r[a][0] = c(q.box[a], a); r[a][1] = c(q.box[a + 3], a); }
      for (int z = r[2][0]; z <= r[2][1]; z++) for (int y = r[1][0]; y <= r[1][1]; y++) for (int x = r[0][0]; x <= r[0][1]; x++) cells[x + n * (y + n * z)].push_back((int)i);
    }
  }
  int c(double v, int a) const { return (int)std::min((double)(n - 1), std::max(0.0, std::floor((v - lo[a]) * inv[a]))); }
  const std::vector<int>& at(double x, double y, double z) const { return cells[c(x, 0) + n * (c(y, 1) + n * c(z, 2))]; }
};
inline double carve(const std::vector<Prim>& subs, double g, double x, double y, double z) {   // sdf.ts:225
  for (const Prim& q : subs) {
    const double* b = q.box;
    if (x < b[0] || y < b[1] || z < b[2] || x > b[3] || y > b[4] || z > b[5]) continue;
    g = smax(g, -primDist(q, x, y, z), q.k);
  }
  return g;
}
inline double fieldAt(const PrimIndex& idx, double kRef, double x, double y, double z, const std::vector<Prim>* subs = nullptr) {   // sdf.ts:208
  double F = 0;
  for (int i : idx.at(x, y, z)) {
    const Prim& q = idx.prims[i]; const double* b = q.box;
    if (x < b[0] || y < b[1] || z < b[2] || x > b[3] || y > b[4] || z > b[5]) continue;
    F += jsExp(-primDist(q, x, y, z) / q.k);
  }
  double g = F > 0 ? -kRef * jsLog(F) : 10 * kRef;
  if (subs) g = carve(*subs, g, x, y, z);
  return g;
}
inline const Prim* onSub(const std::vector<Prim>& subs, double x, double y, double z, double tol) {   // sdf.ts:236
  const Prim* best = nullptr; double bd = tol;
  for (const Prim& q : subs) {
    const double* b = q.box;
    if (x < b[0] || y < b[1] || z < b[2] || x > b[3] || y > b[4] || z > b[5]) continue;
    const double d = std::fabs(primDist(q, x, y, z));
    if (d < bd) { bd = d; best = &q; }
  }
  return best;
}
}}
