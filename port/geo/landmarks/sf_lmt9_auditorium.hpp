// lmT9: sf/civic/auditorium-symphony.ts (billGrahamAuditorium, daviesSymphonyHall). Line-by-line; `// auditorium-symphony.ts:N` tags.
#pragma once
#include <algorithm>
#include <set>
#include "sf_lmt9_common.hpp"
#include "../avatarkit/jsmath.hpp"

namespace geo {
namespace lmt9 {
namespace aud_ts {

using V3 = geo::V3;
inline double Tgr() { return surfaceTag("granite"); }
inline double Tst() { return surfaceTag("stucco"); }
inline double Tco() { return surfaceTag("concrete"); }
inline double Tgl() { return surfaceTag("glass"); }
inline double Tme() { return surfaceTag("metal"); }

// :30
inline Ring outline(const Fit& fit) {
  const Ring src = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  Ring r;
  for (const P2& p : src) {
    if (r.empty() || jsHypot({p.x - r.back().x, p.z - r.back().z}) > 0.3) r.push_back(p);
  }
  if (r.size() > 3 && jsHypot({r[0].x - r.back().x, r[0].z - r.back().z}) < 0.3) r.pop_back();
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i]; const P2 q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  if (a >= 0) return r;
  std::reverse(r.begin(), r.end());
  return r;
}
struct Edge { P2 a, b; double tx, tz, nx, nz, L; };
inline Edge edgeOf(const Ring& ring, int i) {  // :45
  const P2 a = ring[i];
  const P2 b = ring[(i + 1) % ring.size()];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return Edge{a, b, tx, tz, tz, -tx, L};
}
inline P2 on(const Edge& e, double u, double o) { return {e.a.x + e.tx * u + e.nx * o, e.a.z + e.tz * u + e.nz * o}; }  // :54
// :57
inline void face(MeshBuilder& out, const Edge& e, double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag = 0) {
  const P2 p = on(e, u0, o);
  const P2 q = on(e, u1, o);
  out.quad({{V3{p.x, y0, p.z}, V3{q.x, y0, q.z}, V3{q.x, y1, q.z}, V3{p.x, y1, p.z}}}, {e.nx, 0, e.nz}, UVQ, c, tag);
}
// :64
inline void slab(MeshBuilder& out, const Edge& e, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = 0) {
  face(out, e, u0, u1, y0, y1, o1, c, tag);
  const P2 A = on(e, u0, o0), B = on(e, u1, o0), C = on(e, u1, o1), D = on(e, u0, o1);
  out.quad({{V3{A.x, y1, A.z}, V3{B.x, y1, B.z}, V3{C.x, y1, C.z}, V3{D.x, y1, D.z}}}, {0, 1, 0}, UVQ, c, tag);
  out.quad({{V3{A.x, y0, A.z}, V3{B.x, y0, B.z}, V3{C.x, y0, C.z}, V3{D.x, y0, D.z}}}, {0, -1, 0}, UVQ, c, tag);
  out.quad({{V3{A.x, y0, A.z}, V3{D.x, y0, D.z}, V3{D.x, y1, D.z}, V3{A.x, y1, A.z}}}, {-e.tx, 0, -e.tz}, UVQ, c, tag);
  out.quad({{V3{B.x, y0, B.z}, V3{C.x, y0, C.z}, V3{C.x, y1, C.z}, V3{B.x, y1, B.z}}}, {e.tx, 0, e.tz}, UVQ, c, tag);
}
// :74
inline void blk(MeshBuilder& out, double x0, double x1, double y0, double y1, double z0, double z1, const Rgb& c, double tag = 0) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, tag);
}
// :78
inline void fq(MeshBuilder& out, double x0, double x1, double y0, double y1, double z, const Rgb& c, double tag = 0) {
  out.quad({{V3{x0, y0, z}, V3{x1, y0, z}, V3{x1, y1, z}, V3{x0, y1, z}}}, {0, 0, -1}, UVQ, c, tag);
}
// :83
inline void roundel(MeshBuilder& out, double x, double y, double z, double r, const Rgb& c, int n = 8) {
  for (int i = 0; i < n; i += 2) {
    auto p = [&](int k) -> V3 { return {x + jsCos(((double)k / n) * M_PI * 2) * r, y + jsSin(((double)k / n) * M_PI * 2) * r, z}; };
    out.quad({{V3{x, y, z}, p(i), p(i + 1), p(i + 2)}}, {0, 0, -1}, UVQ, c, 0);
  }
}
// :91
inline void archBand(MeshBuilder& out, double cx, double spring, double rIn, double rOut, double z, const Rgb& c, double tag = 0, int n = 10) {
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI;
    const double a1 = ((double)(i + 1) / n) * M_PI;
    auto P = [&](double a, double r) -> V3 { return {cx + jsCos(a) * r, spring + jsSin(a) * r, z}; };
    out.quad({{P(a0, rIn), P(a0, rOut), P(a1, rOut), P(a1, rIn)}}, {0, 0, -1}, UVQ, c, tag);
  }
}

inline const Rgb GRANITE{0.77, 0.765, 0.74}, GRANITE_DK{0.66, 0.655, 0.63}, GRANITE_LT{0.83, 0.825, 0.8}, JOINT{0.55, 0.55, 0.53}, BUFF{0.76, 0.68, 0.56};
inline const Rgb BUFF_DK{0.44, 0.4, 0.34}, BASE_GREY{0.52, 0.53, 0.54}, WIN{0.2, 0.22, 0.25}, MULLION{0.5, 0.52, 0.53}, ROOF{0.46, 0.47, 0.47}, DECK{0.5, 0.5, 0.49}, CANOPY{0.3, 0.3, 0.31};

// :120
inline P2 groveNormal(const Ring& ring) {
  Edge best = edgeOf(ring, 0);
  for (int i = 1; i < (int)ring.size(); i++) { const Edge e = edgeOf(ring, i); if (e.L > best.L) best = e; }
  const P2 cands[2] = {{best.nx, best.nz}, {-best.nx, -best.nz}};
  auto score = [&](const P2& n) -> double {
    std::vector<double> vs;
    for (const P2& p : ring) vs.push_back(p.x * n.x + p.z * n.z);
    double ext = -INFINITY;
    for (const double v : vs) ext = jsMax(ext, v);
    std::vector<double> near;
    for (const double v : vs) if (v > ext - 5) near.push_back(v);
    std::sort(near.begin(), near.end());
    const double med = near[(size_t)std::floor(near.size() / 2.0)];
    int c = 0;
    for (const double v : vs) if (v - med > 1.5 && v - med < 4) c++;
    return c;
  };
  const double s0 = score(cands[0]), s1 = score(cands[1]);
  if (s0 != s1) return s0 > s1 ? cands[0] : cands[1];
  return cands[0].z < cands[1].z ? cands[0] : cands[1];
}

// :137
inline void segmentalHood(MeshBuilder& out, double w, double y0, double rise, double d, const Rgb& c) {
  const int n = 6;
  const double R = (w * w + rise * rise) / (2 * rise);
  const double cy = y0 + rise - R;
  const double a0 = avatarkit::jsAsin(w / R);
  auto P = [&](int k) -> std::pair<double, double> { const double a = -a0 + (2 * a0 * k) / n; return {jsSin(a) * R, cy + jsCos(a) * R}; };
  for (int k = 0; k < n; k++) {
    const auto p0 = P(k);
    const auto p1 = P(k + 1);
    const double x0 = p0.first, y0a = p0.second, x1 = p1.first, y1a = p1.second;
    out.quad({{V3{x0, y0, -d}, V3{x1, y0, -d}, V3{x1, y1a, -d}, V3{x0, y0a, -d}}}, {0, 0, -1}, UVQ, c, 0);
    const double nx = (x0 + x1) / 2 / R;
    out.quad({{V3{x0, y0a, -d}, V3{x1, y1a, -d}, V3{x1, y1a, 0}, V3{x0, y0a, 0}}}, {nx, std::sqrt(jsMax(0, 1 - nx * nx)), 0}, UVQ, c, 0);
  }
}

// :157
inline MeshBuilder bayTemplate(bool door, bool seg = false) {
  MeshBuilder q;
  if (door) {
    fq(q, -1.75, 1.75, 0.6, 4.6, -0.1, GRANITE_LT);
    fq(q, -1.3, 1.3, 0.6, 3.9, -0.14, WIN, Tgl());
    archBand(q, 0, 3.9, 0, 1.3, -0.14, WIN, Tgl(), 6);
    archBand(q, 0, 3.9, 1.3, 1.85, -0.12, GRANITE_LT, 0, 6);
  } else {
    fq(q, -1.1, 1.1, 1.3, 4.3, -0.1, GRANITE_LT);
    fq(q, -0.85, 0.85, 1.5, 4.1, -0.14, WIN, Tgl());
  }
  fq(q, -1.35, 1.35, 8.4, 13.0, -0.1, GRANITE_LT);
  fq(q, -1.0, 1.0, 8.6, 12.7, -0.14, WIN, Tgl());
  blk(q, -1.6, 1.6, 13.0, 13.3, -0.45, 0, GRANITE_LT);
  if (!seg) pediment(q, -1.6, 1.6, -0.45, 13.3, 0.85, 0.45, GRANITE_LT);
  else segmentalHood(q, 1.6, 13.3, 0.6, 0.45, GRANITE_LT);
  blk(q, -1.6, 1.6, 8.0, 8.4, -0.85, 0, GRANITE_LT);
  blk(q, -1.5, 1.5, 8.4, 9.25, -0.8, -0.6, GRANITE_LT);
  for (const double s : {-1.0, 1.0}) blk(q, s * 1.2 - 0.18, s * 1.2 + 0.18, 7.3, 8.0, -0.6, 0, GRANITE_LT);
  fq(q, -0.95, 0.95, 15.4, 17.6, -0.1, GRANITE_LT);
  fq(q, -0.75, 0.75, 15.6, 17.4, -0.14, WIN, Tgl());
  return q;
}

// :184
inline void grille(MeshBuilder& out, const Edge& e, double u, double w, double y0, double y1) {
  face(out, e, u - w / 2, u + w / 2, y0, y1, 0.05, BUFF_DK, Tst());
  const double nv = jsMax(2, jsRound(w / 1.6));
  const double nh = jsMax(2, jsRound((y1 - y0) / 1.6));
  for (int i = 1; i < nv; i++) {
    const double x = u - w / 2 + (w * i) / nv;
    face(out, e, x - 0.14, x + 0.14, y0, y1, 0.08, BUFF, Tst());
  }
  for (int j = 1; j < nh; j++) {
    const double y = y0 + ((y1 - y0) * j) / nh;
    face(out, e, u - w / 2, u + w / 2, y - 0.14, y + 0.14, 0.08, BUFF, Tst());
  }
}

// :198
inline void billGrahamAuditorium(MeshBuilder& out, const Fit& fit) {
  const Ring src = outline(fit);
  const double H = fit.height > 30 && fit.height < 45 ? fit.height : 37;
  const P2 n = groveNormal(src);
  const P2 w{-n.x, -n.z};
  const P2 u{w.z, -w.x};
  std::vector<double> X0, Z0;
  for (const P2& p : src) { X0.push_back(p.x * u.x + p.z * u.z); Z0.push_back(p.x * w.x + p.z * w.z); }
  auto mx = [](const std::vector<double>& v) { double m = -INFINITY; for (const double x : v) m = jsMax(m, x); return m; };
  auto mn = [](const std::vector<double>& v) { double m = INFINITY; for (const double x : v) m = jsMin(m, x); return m; };
  const double xc = (mx(X0) + mn(X0)) / 2;
  const double zc = (mx(Z0) + mn(Z0)) / 2;
  Ring ring;
  for (size_t i = 0; i < src.size(); i++) ring.push_back({X0[i] - xc, Z0[i] - zc});
  const P2 O{u.x * xc + w.x * zc, u.z * xc + w.z * zc};
  MeshBuilder q;

  double zMin = INFINITY, zMax = -INFINITY;
  for (const P2& p : ring) { zMin = jsMin(zMin, p.z); zMax = jsMax(zMax, p.z); }
  std::vector<double> fronts;
  for (const P2& p : ring) if (p.z < zMin + 5) fronts.push_back(p.z);
  std::sort(fronts.begin(), fronts.end());
  const double F = fronts[(size_t)std::floor(fronts.size() / 2.0)];
  double W = -INFINITY;
  for (const P2& p : ring) if (p.z < F + 3) W = jsMax(W, std::fabs(p.x));
  Ring proud;
  for (const P2& p : ring) if (p.z < F - 1.2) proud.push_back(p);
  auto span = [&](double s) -> std::pair<double, double> {
    std::vector<double> xs;
    for (const P2& p : proud) if (p.x * s > 0) xs.push_back(std::fabs(p.x));
    if (xs.size() >= 2) { double lo = INFINITY, hi = -INFINITY; for (const double x : xs) { lo = jsMin(lo, x); hi = jsMax(hi, x); } return {lo, hi}; }
    return {W * 0.46, W * 0.67};
  };
  const auto pavL = span(-1);
  const auto pavR = span(1);
  double Fp = F - 2.5;
  if (!proud.empty()) { Fp = INFINITY; for (const P2& p : proud) Fp = jsMin(Fp, p.z); }
  const double ci = jsMin(pavL.first, pavR.first);

  const double EAVES = 22.8;
  auto isCentre = [&](const Edge& e) { return e.nz < -0.7 && (e.a.z + e.b.z) / 2 < F + 1 && std::fabs((e.a.x + e.b.x) / 2) < ci - 0.5; };
  auto isGranite = [&](const Edge& e) {
    const double mz = (e.a.z + e.b.z) / 2;
    return (e.nz < -0.7 && mz < F + 4) || (std::fabs(e.nx) > 0.7 && mz < F + 13 && (e.L > 3 || mz < F + 1))
           || (e.nz < -0.7 && mz < F + 14 && std::fabs((e.a.x + e.b.x) / 2) > W - 4);
  };
  const MeshBuilder tmplWin = bayTemplate(false);
  const MeshBuilder tmplSide = bayTemplate(false, true);
  const MeshBuilder tmplDoor = bayTemplate(true);

  for (int i = 0; i < (int)ring.size(); i++) {
    const Edge e = edgeOf(ring, i);
    if (e.L < 0.2) continue;
    const bool g = isGranite(e);
    face(q, e, 0, e.L, 0, EAVES, 0, g ? GRANITE : BUFF, g ? Tgr() : Tst());
    if (g) {
      slab(q, e, -0.25, e.L + 0.25, 0, 0.3, 0, 0.7, GRANITE_DK, Tgr());
      for (double y = 1.7; y < 6; y += 1.05) face(q, e, 0, e.L, y, y + 0.09, 0.03, JOINT, Tgr());
      slab(q, e, -0.35, e.L + 0.35, 0, 0.4, 6.0, 6.7, GRANITE_LT, Tgr());
      slab(q, e, -0.25, e.L + 0.25, 0, 0.25, 20.4, 21.9, GRANITE, Tgr());
      slab(q, e, -1.1, e.L + 1.1, 0, 1.1, 21.9, 22.8, GRANITE_LT, Tgr());
      const double nb = std::floor((e.L - 0.4) / 1.7);
      for (int k = 0; k < nb; k++) {
        const double uu = (e.L - (nb - 1) * 1.7) / 2 + k * 1.7;
        slab(q, e, uu - 0.17, uu + 0.17, 0.25, 0.95, 21.35, 21.9, GRANITE_LT, Tgr());
      }
      if (isCentre(e)) continue;
      if (e.L > 5) {
        const bool pav = e.nz < -0.7 && (e.a.z + e.b.z) / 2 < F - 1;
        const double bays = pav ? 1 : jsMax(1, jsRound(e.L / 6.6));
        const double bw = e.L / bays;
        for (int k = 0; k <= bays; k++) {
          const double uu = jsMin(e.L - 0.7, jsMax(0.7, k * bw));
          slab(q, e, uu - (pav ? 0.75 : 0.5), uu + (pav ? 0.75 : 0.5), 0, 0.3, 6.7, 20.4, GRANITE, Tgr());
        }
        for (int k = 0; k < bays; k++) {
          const P2 c = on(e, (k + 0.5) * bw, 0);
          placed(q, pav ? tmplDoor : std::fabs(e.nx) > 0.7 ? tmplSide : tmplWin, jsAtan2(-e.nx, -e.nz), c.x, c.z);
        }
      }
    } else {
      face(q, e, 0, e.L, 0, 2.4, 0.04, BASE_GREY, Tco());
      slab(q, e, -0.2, e.L + 0.2, 0, 0.35, EAVES - 0.6, EAVES, BUFF, Tst());
      if (e.L > 7.5) {
        const double k = std::floor(e.L / 9);
        const double pitch = e.L / jsMax(1, k);
        for (int j = 0; j < jsMax(1, k); j++) {
          const double uu = (j + 0.5) * pitch;
          const double gw = jsMin(6.4, pitch - 2);
          grille(q, e, uu, gw, 3.4, 7.6);
          grille(q, e, uu, gw, 9.6, 19.4);
        }
      }
    }
  }
  capPolygon(q, ring, EAVES, DECK, Tco());

  const double pitch = (2 * ci) / 3.6;
  const double aw = pitch * 0.47;
  const double crown = 17.2;
  const double spring = crown - aw / 2;
  for (const double k : {-1.0, 0.0, 1.0}) {
    const double cx = k * pitch;
    fq(q, cx - aw / 2, cx + aw / 2, 6.7, spring, F - 0.05, WIN, Tgl());
    archBand(q, cx, spring, 0, aw / 2, F - 0.05, WIN, Tgl());
    archBand(q, cx, spring, aw / 2, aw / 2 + 0.75, F - 0.12, GRANITE_LT, Tgr());
    for (const double s : {-1.0, 1.0}) fq(q, cx + s * aw / 2 - (s > 0 ? 0 : 0.75), cx + s * aw / 2 + (s > 0 ? 0.75 : 0), 6.7, spring, F - 0.12, GRANITE_LT, Tgr());
    blk(q, cx - 0.5, cx + 0.5, crown - 0.3, crown + 1.2, F - 0.4, F, GRANITE_LT, Tgr());
    for (const double f : {-0.3, -0.1, 0.1, 0.3}) {
      const double x = cx + f * aw;
      const double top = spring + std::sqrt(jsMax(0, std::pow(aw / 2, 2) - std::pow(x - cx, 2)));
      fq(q, x - 0.09, x + 0.09, 6.7, top, F - 0.08, MULLION);
    }
    for (const double y : {9.4, 12.0, spring, spring + aw * 0.3}) {
      const double half = y <= spring ? aw / 2 : std::sqrt(jsMax(0, std::pow(aw / 2, 2) - std::pow(y - spring, 2)));
      fq(q, cx - half, cx + half, y - 0.09, y + 0.09, F - 0.08, MULLION);
    }
    for (const double d : {-2.4, 0.0, 2.4}) fq(q, cx + d - 0.9, cx + d + 0.9, 0.7, 3.9, F - 0.05, WIN, Tgl());
  }
  for (const double k : {-1.5, -0.5, 0.5, 1.5}) {
    const double cx = k * pitch;
    blk(q, cx - 2.0, cx + 2.0, 6.7, 20.4, F - 0.2, F, GRANITE, Tgr());
    blk(q, cx - 2.1, cx + 2.1, 6.0, 7.3, F - 0.9, F, GRANITE_LT, Tgr());
    for (const double s : {-1.0, 1.0}) {
      ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = ColumnTier::mid; co.heading = M_PI; co.tag = Tgr();
      classicalColumn(q, cx + s * 1.1, F - 0.6, 7.3, 20.4, 0.7, GRANITE_LT, co);
    }
    blk(q, cx - 2.0, cx + 2.0, 0.7, 6.0, F - 0.15, F, GRANITE, Tgr());
  }
  fq(q, -pitch * 1.1, pitch * 1.1, 20.65, 21.7, F - 0.27, GRANITE_DK, Tgr());
  blk(q, -ci + 1.2, ci - 1.2, 4.7, 5.1, F - 3.6, F, CANOPY, Tme());
  blk(q, -ci + 1.2, ci - 1.2, 4.62, 4.7, F - 3.5, F, GRANITE_LT);
  blk(q, -ci + 0.5, ci - 0.5, 0, 0.16, F - 2.4, F, GRANITE_DK, Tgr());
  blk(q, -ci + 0.5, ci - 0.5, 0.16, 0.32, F - 1.4, F, GRANITE_DK, Tgr());
  blk(q, -ci, ci, EAVES, 25.2, F + 0.3, F + 6, GRANITE, Tgr());
  blk(q, -ci - 0.2, ci + 0.2, 25.2, 25.6, F + 0.05, F + 6.2, GRANITE_LT, Tgr());
  const Rgb flags[4] = {{0.75, 0.15, 0.15}, {0.15, 0.25, 0.55}, {0.85, 0.7, 0.2}, {0.2, 0.5, 0.3}};
  {
    const double ks[4] = {-1.5, -0.5, 0.5, 1.5};
    for (int i = 0; i < 4; i++) {
      const double cx = ks[i] * pitch;
      roundel(q, cx, 24.0, F + 0.24, 1.0, GRANITE_LT);
      roundel(q, cx, 24.0, F + 0.2, 0.6, GRANITE_DK);
      prism(q, cx, F + 1.5, 25.6, 34.5, 0.08, 6, Rgb{0.88, 0.88, 0.86}, 0);
      blk(q, cx + 0.1, cx + 1.9, 33.2, 34.3, F + 1.49, F + 1.51, flags[i]);
    }
  }
  for (const double k : {-1.0, 0.0, 1.0}) blk(q, k * pitch - 2.6, k * pitch + 2.6, 22.9, 24.9, F + 0.22, F + 0.3, GRANITE_DK, Tgr());

  for (int si = 0; si < 2; si++) {
    const double s = si == 0 ? -1 : 1;
    const auto& pp = si == 0 ? pavL : pavR;
    const double p0 = pp.first, p1 = pp.second;
    const double x0 = jsMin(s * p0, s * p1);
    const double x1 = jsMax(s * p0, s * p1);
    const double xm = (x0 + x1) / 2;
    blk(q, x0, x1, EAVES, 26.0, Fp + 0.2, Fp + 9, GRANITE, Tgr());
    blk(q, x0 - 0.25, x1 + 0.25, 26.0, 26.5, Fp, Fp + 9.2, GRANITE_LT, Tgr());
    roundel(q, xm, 24.4, Fp + 0.14, 1.4, GRANITE_LT, 10);
    roundel(q, xm, 24.4, Fp + 0.1, 0.8, GRANITE_DK, 10);
    blk(q, xm - 3, xm + 3, 26.5, 27.3, Fp + 1, Fp + 4, GRANITE, Tgr());
    prism(q, xm, Fp + 2.5, 27.3, 30.6, 0.75, 6, GRANITE_DK, Tgr(), 0.45);
    prism(q, xm, Fp + 2.5, 30.6, 31.3, 0.42, 6, GRANITE_DK, Tgr(), 0.2);
    for (const double d : {-1.0, 1.0}) {
      prism(q, xm + d * 1.9, Fp + 2.5, 27.3, 29.0, 0.85, 6, GRANITE_DK, Tgr(), 0.5);
      prism(q, xm + d * 1.9, Fp + 2.5, 29.0, 29.6, 0.38, 6, GRANITE_DK, Tgr(), 0.15);
    }
    prism(q, xm, Fp + 6, 26.5, 34.5, 0.08, 6, Rgb{0.88, 0.88, 0.86}, 0);
    blk(q, xm + 0.1, xm + 1.9, 33.2, 34.3, Fp + 5.99, Fp + 6.01, s < 0 ? Rgb{0.85, 0.2, 0.5} : Rgb{0.2, 0.35, 0.7});
  }

  const double hz0 = jsMax(F + 12, zMin + 14);
  const double hz1 = jsMin(zMax - 8, hz0 + 52);
  const double hx = jsMin(30, W * 0.48);
  const double R0 = EAVES + 3.4;
  blk(q, -hx, hx, EAVES, R0, hz0, hz1, BUFF, Tst());
  const double rise = H - 3 - R0;
  roof(q, -hx - 0.6, hx + 0.6, hz0 - 0.6, hz1 + 0.6, R0, rise, hx * 0.72, (hz1 - hz0) * 0.36, ROOF);
  const double lz = (hz0 + hz1) / 2;
  const double lx = jsMax(4, hx * 0.32);
  const double ld = jsMax(4, (hz1 - hz0) * 0.15);
  blk(q, -lx, lx, R0 + rise, H - 0.8, lz - ld, lz + ld, Rgb{0.4, 0.41, 0.42}, Tme());
  for (double x = -lx + 1.2; x < lx - 0.6; x += 1.4) fq(q, x - 0.4, x + 0.4, R0 + rise + 0.4, H - 1.2, lz - ld - 0.02, Rgb{0.24, 0.25, 0.27});
  roof(q, -lx - 0.4, lx + 0.4, lz - ld - 0.4, lz + ld + 0.4, H - 0.8, 0.8, lx * 0.9, ld * 0.9, ROOF);

  placed(out, q, jsAtan2(w.x, w.z), O.x, O.z);
}

inline const Rgb PRECAST{0.79, 0.78, 0.75}, PRECAST_DK{0.66, 0.66, 0.64}, D_GLASS{0.19, 0.26, 0.28}, RAIL{0.45, 0.6, 0.62}, FIN{0.88, 0.88, 0.86};
inline const Rgb D_ROOF{0.66, 0.63, 0.56}, D_ROOF2{0.6, 0.57, 0.5}, BRONZE{0.3, 0.24, 0.16};

// :398
inline std::vector<int> curveRun(const Ring& ring) {
  const int N = (int)ring.size();
  auto ok = [&](int i) { const double L = edgeOf(ring, i).L; return L >= 3.8 && L <= 18; };
  auto turn = [&](int i) {
    const Edge a = edgeOf(ring, i);
    const Edge b = edgeOf(ring, (i + 1) % N);
    return jsAtan2(a.tx * b.tz - a.tz * b.tx, a.tx * b.tx + a.tz * b.tz);
  };
  std::vector<int> best;
  double bestLen = 0;
  for (int s = 0; s < N; s++) {
    if (!ok(s)) continue;
    const int prev = (s - 1 + N) % N;
    if (ok(prev) && turn(prev) > 0.03 && turn(prev) < 0.7) continue;
    std::vector<int> run{s};
    int i = s;
    while ((int)run.size() < N) {
      const double t = turn(i);
      const int nx = (i + 1) % N;
      if (!(t > 0.03 && t < 0.7) || !ok(nx) || nx == s) break;
      run.push_back(nx);
      i = nx;
    }
    double len = 0;
    for (const int k : run) len += edgeOf(ring, k).L;
    if (run.size() >= 3 && len > bestLen) { best = run; bestLen = len; }
  }
  return best;
}

// :429
inline Ring smoothCurve(const Ring& pts, double step) {
  Ring p = pts;
  for (int it = 0; it < 2; it++) {
    Ring q{p[0]};
    for (size_t i = 0; i + 1 < p.size(); i++) {
      const P2 a = p[i], b = p[i + 1];
      q.push_back({a.x * 0.75 + b.x * 0.25, a.z * 0.75 + b.z * 0.25});
      q.push_back({a.x * 0.25 + b.x * 0.75, a.z * 0.25 + b.z * 0.75});
    }
    q.push_back(p.back());
    p = q;
  }
  std::vector<double> cum{0};
  for (size_t i = 1; i < p.size(); i++) cum.push_back(cum[i - 1] + jsHypot({p[i].x - p[i - 1].x, p[i].z - p[i - 1].z}));
  const double total = cum.back();
  const double n = jsMax(2, jsRound(total / step));
  Ring out;
  size_t j = 0;
  for (int k = 0; k <= n; k++) {
    const double s = (total * k) / n;
    while ((double)j < (double)p.size() - 2 && cum[j + 1] < s) j++;
    const double t = (s - cum[j]) / jsMax(1e-6, cum[j + 1] - cum[j]);
    out.push_back({p[j].x + (p[j + 1].x - p[j].x) * t, p[j].z + (p[j + 1].z - p[j].z) * t});
  }
  return out;
}

struct Bump { P2 c; double r; };
// :456
inline std::vector<Bump> bumps(const Ring& ring) {
  const int N = (int)ring.size();
  std::vector<Bump> res;
  std::set<int> seen;
  for (int i = 0; i < N; i++) {
    if (seen.count(i) || edgeOf(ring, i).L >= 3.5) continue;
    std::vector<int> run{i};
    int k = i;
    while ((int)run.size() < N) {
      const int nx = (k + 1) % N;
      const Edge a = edgeOf(ring, k);
      const Edge b = edgeOf(ring, nx);
      const double t = jsAtan2(a.tx * b.tz - a.tz * b.tx, a.tx * b.tx + a.tz * b.tz);
      if (b.L >= 3.5 || t < 0.05 || seen.count(nx)) break;
      run.push_back(nx); k = nx;
    }
    for (const int r : run) seen.insert(r);
    if (run.size() < 3) continue;
    Ring pts;
    for (const int r : run) pts.push_back(ring[r]);
    pts.push_back(ring[(k + 1) % N]);
    double sx = 0, sz = 0;
    for (const P2& p : pts) sx += p.x;
    for (const P2& p : pts) sz += p.z;
    const P2 c{sx / pts.size(), sz / pts.size()};
    double sr = 0;
    for (const P2& p : pts) sr += jsHypot({p.x - c.x, p.z - c.z});
    res.push_back({c, sr / pts.size()});
  }
  return res;
}

// :481
inline void daviesSymphonyHall(MeshBuilder& out, const Fit& fit) {
  const Ring ring = outline(fit);
  const double H = fit.height > 22 && fit.height < 40 ? fit.height : 30;
  const int N = (int)ring.size();
  std::vector<int> run = curveRun(ring);
  Ring curve;
  if (!run.empty()) {
    for (const int i : run) curve.push_back(ring[i]);
    curve.push_back(ring[(run.back() + 1) % N]);
  } else {
    int f = 0;
    for (int i = 1; i < N; i++) if (edgeOf(ring, i).nz < edgeOf(ring, f).nz) f = i;
    run = {f};
    const Edge e = edgeOf(ring, f);
    curve = {e.a, on(e, e.L * 0.5, 0), e.b};
  }
  const Ring Q = smoothCurve(curve, 2.4);
  const int M = (int)Q.size();
  std::vector<P2> segN;
  for (int i = 0; i + 1 < M; i++) {
    const P2 a = Q[i], b = Q[i + 1];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    segN.push_back({(b.z - a.z) / L, -(b.x - a.x) / L});
  }
  std::vector<P2> ptN;
  for (int i = 0; i < M; i++) {
    const P2 a = segN[std::max(0, i - 1)]; const P2 b = segN[std::min(M - 2, i)];
    const double l = jsOr1(jsHypot({a.x + b.x, a.z + b.z}));
    ptN.push_back({(a.x + b.x) / l, (a.z + b.z) / l});
  }
  auto off = [&](int i, double o) -> P2 { return {Q[i].x + ptN[i].x * o, Q[i].z + ptN[i].z * o}; };
  auto band = [&](double o, double y0, double y1, const Rgb& c, double tag = 0, int i0 = 0, int i1 = -1) {
    if (i1 < 0) i1 = M - 1;
    for (int i = i0; i < i1; i++) {
      const P2 a = off(i, o); const P2 b = off(i + 1, o);
      out.quad({{V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}}, {segN[i].x, 0, segN[i].z}, UVQ, c, tag);
    }
  };
  auto ledge = [&](double o0, double o1, double y, const Rgb& c, bool up = true, double tag = 0) {
    for (int i = 0; i < M - 1; i++) {
      const P2 a = off(i, o0); const P2 b = off(i + 1, o0); const P2 cc = off(i + 1, o1); const P2 d = off(i, o1);
      out.quad({{V3{a.x, y, a.z}, V3{b.x, y, b.z}, V3{cc.x, y, cc.z}, V3{d.x, y, d.z}}}, {0, up ? 1.0 : -1.0, 0}, UVQ, c, tag);
    }
  };
  auto slabBand = [&](double o0, double o1, double y0, double y1, const Rgb& c, double tag = 0) {
    band(o1, y0, y1, c, tag);
    ledge(o0, o1, y1, c, true, tag);
    ledge(o0, o1, y0, c, false, tag);
  };
  const double TOP = H - 2.6;
  const double FASCIA0 = TOP - 7.6;

  std::vector<int> rest;
  for (int i = 0; i < N; i++) if (std::find(run.begin(), run.end(), i) == run.end()) rest.push_back(i);
  { TowerFace f; f.kind = FaceKind::bands; f.material = "concrete"; f.wall = PRECAST; f.glass = D_GLASS; f.solid = 0.9; f.floor = 6.5; faceBand(out, ring, 0, TOP, f, &rest); }
  for (const int i : rest) {
    const Edge e = edgeOf(ring, i);
    if (e.L < 1) continue;
    slab(out, e, -0.2, e.L + 0.2, 0, 0.45, TOP - 0.6, TOP, PRECAST_DK, Tco());
  }
  capPolygon(out, ring, TOP - 0.05, Rgb{0.55, 0.55, 0.54}, Tco());

  slabBand(-0.4, 0.4, 0, 0.8, PRECAST_DK, Tco());
  band(-1.6, 0.8, 7.0, D_GLASS, Tgl());
  slabBand(-1.6, 2.6, 7.0, 8.0, PRECAST, Tco());
  band(-1.0, 8.0, 11.0, D_GLASS, Tgl());
  slabBand(-1.0, 0.7, 11.0, 12.1, PRECAST, Tco());
  band(0.66, 12.1, 13.1, RAIL, Tgl());
  band(-1.0, 12.1, FASCIA0, D_GLASS, Tgl());
  for (int i = 1; i < M - 1; i += 3) {
    const P2 p = off(i, -0.3);
    prism(out, p.x, p.z, 0.8, 7.0, 0.42, 8, PRECAST, Tco());
  }
  for (int i = 0; i < M - 1; i++) {
    const P2 a = off(i, 2.6); const P2 b = off(i + 1, 2.6);
    out.quad({{V3{a.x, 7.0, a.z}, V3{b.x, 7.0, b.z}, V3{b.x + segN[i].x * 0.35, 7.5, b.z + segN[i].z * 0.35}, V3{a.x + ptN[i].x * 0.35, 7.5, a.z + ptN[i].z * 0.35}}},
             {segN[i].x, -0.5, segN[i].z}, UVQ, FIN, Tme());
    out.quad({{V3{a.x + ptN[i].x * 0.35, 7.5, a.z + ptN[i].z * 0.35}, V3{b.x + segN[i].x * 0.35, 7.5, b.z + segN[i].z * 0.35}, V3{b.x, 8.0, b.z}, V3{a.x, 8.0, a.z}}},
             {segN[i].x, 0.5, segN[i].z}, UVQ, FIN, Tme());
  }
  for (int i = 1; i < M - 1; i++) {
    const P2 t{-ptN[i].z, ptN[i].x};
    auto P = [&](double s, double o) -> P2 { return {Q[i].x + t.x * s + ptN[i].x * o, Q[i].z + t.z * s + ptN[i].z * o}; };
    const P2 a = P(-0.14, 0.25), b = P(0.14, 0.25), c = P(0.14, -1.0), d = P(-0.14, -1.0);
    const double y0 = 12.1;
    const double y1 = FASCIA0;
    out.quad({{V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}}, {ptN[i].x, 0, ptN[i].z}, UVQ, FIN, Tco());
    out.quad({{V3{b.x, y0, b.z}, V3{c.x, y0, c.z}, V3{c.x, y1, c.z}, V3{b.x, y1, b.z}}}, {t.x, 0, t.z}, UVQ, FIN, Tco());
    out.quad({{V3{d.x, y0, d.z}, V3{a.x, y0, a.z}, V3{a.x, y1, a.z}, V3{d.x, y1, d.z}}}, {-t.x, 0, -t.z}, UVQ, FIN, Tco());
  }
  slabBand(-1.0, 1.2, FASCIA0, TOP - 0.6, PRECAST, Tco());
  slabBand(-0.2, 1.45, TOP - 0.6, TOP, PRECAST_DK, Tco());
  const int mid = (int)std::floor(M / 2.0);
  const double slots = jsMax(1, jsRound(M * 0.13));
  for (int i = mid - (int)slots; i < mid + slots; i++) {
    if (i < 0 || i >= M - 1) continue;
    for (const double f : {0.25, 0.75}) {
      const P2 a{Q[i].x + (Q[i + 1].x - Q[i].x) * f, Q[i].z + (Q[i + 1].z - Q[i].z) * f};
      const P2 nn = segN[i];
      const P2 t{-nn.z, nn.x};
      const P2 p{a.x + nn.x * 1.23 - t.x * 0.28, a.z + nn.z * 1.23 - t.z * 0.28};
      const P2 r{a.x + nn.x * 1.23 + t.x * 0.28, a.z + nn.z * 1.23 + t.z * 0.28};
      out.quad({{V3{p.x, FASCIA0 + 2.2, p.z}, V3{r.x, FASCIA0 + 2.2, r.z}, V3{r.x, FASCIA0 + 5.4, r.z}, V3{p.x, FASCIA0 + 5.4, p.z}}}, {nn.x, 0, nn.z}, UVQ, D_GLASS, Tgl());
    }
  }
  for (int i = (int)jsMax(0, mid - jsRound(slots * 0.8)); i < jsMin(M - 1, mid + jsRound(slots * 0.8)); i++) {
    const P2 a = off(i, 1.23); const P2 b = off(i + 1, 1.23);
    const P2 p{a.x + (b.x - a.x) * 0.2, a.z + (b.z - a.z) * 0.2};
    const P2 r{a.x + (b.x - a.x) * 0.8, a.z + (b.z - a.z) * 0.8};
    out.quad({{V3{p.x, TOP - 1.45, p.z}, V3{r.x, TOP - 1.45, r.z}, V3{r.x, TOP - 0.75, r.z}, V3{p.x, TOP - 0.75, p.z}}}, {segN[i].x, 0, segN[i].z}, UVQ, Rgb{0.5, 0.47, 0.42}, Tme());
  }

  const P2 a0 = Q[0]; const P2 am = Q[mid]; const P2 a1 = Q[M - 1];
  P2 circ;
  {
    const double d = 2 * (a0.x * (am.z - a1.z) + am.x * (a1.z - a0.z) + a1.x * (a0.z - am.z));
    if (std::fabs(d) < 1e-6) circ = {am.x - ptN[mid].x * 30, am.z - ptN[mid].z * 30};
    else {
      const double s0 = std::pow(a0.x, 2) + std::pow(a0.z, 2); const double sm = std::pow(am.x, 2) + std::pow(am.z, 2); const double s1 = std::pow(a1.x, 2) + std::pow(a1.z, 2);
      circ = {(s0 * (am.z - a1.z) + sm * (a1.z - a0.z) + s1 * (a0.z - am.z)) / d, (s0 * (a1.x - am.x) + sm * (a0.x - a1.x) + s1 * (am.x - a0.x)) / d};
    }
  }
  const double toC = jsHypot({circ.x - am.x, circ.z - am.z});
  const P2 C = toC > 40 ? P2{am.x + (circ.x - am.x) * (40 / toC), am.z + (circ.z - am.z) * (40 / toC)} : circ;
  const double RIDGE = H + 3;
  auto inner = [&](int i) -> P2 {
    const P2 p = off(i, 1.45);
    return {C.x + (p.x - C.x) * 0.3, C.z + (p.z - C.z) * 0.3};
  };
  for (int i = 0; i < M - 1; i++) {
    const P2 a = off(i, 1.45); const P2 b = off(i + 1, 1.45); const P2 c = inner(i + 1); const P2 d = inner(i);
    const Rgb& c2 = i % 2 ? D_ROOF : D_ROOF2;
    out.quad({{V3{a.x, TOP, a.z}, V3{b.x, TOP, b.z}, V3{c.x, RIDGE - 0.6, c.z}, V3{d.x, RIDGE - 0.6, d.z}}}, {segN[i].x, 2.2, segN[i].z}, UVQ, c2, Tme());
    out.quad({{V3{d.x, RIDGE - 0.6, d.z}, V3{c.x, RIDGE - 0.6, c.z}, V3{C.x, RIDGE, C.z}, V3{C.x, RIDGE, C.z}}}, {0, 1, 0}, UVQ, c2, Tme());
  }
  const P2 m = ptN[mid];
  MeshBuilder hall;
  const double toEnd = jsMax(jsHypot({a0.x - C.x, a0.z - C.z}), jsHypot({a1.x - C.x, a1.z - C.z}));
  const double hw = jsMin(24, toEnd * 0.5);
  const double hd = jsMin(26, toEnd * 0.55);
  blk(hall, -hw, hw, TOP - 0.1, RIDGE + 1.2, -3, hd, PRECAST, Tco());
  for (double y = TOP + 1.8; y < RIDGE + 1; y += 2.2) blk(hall, -hw - 0.05, hw + 0.05, y, y + 0.12, -3.05, hd + 0.05, PRECAST_DK, Tco());
  roof(hall, -hw - 0.3, hw + 0.3, -3.3, hd + 0.3, RIDGE + 1.2, 2.2, hw * 0.8, hd * 0.4, D_ROOF2);
  placed(out, hall, jsAtan2(-m.x, -m.z), C.x, C.z);

  const auto found = bumps(ring);
  for (int ei = 0; ei < 2; ei++) {
    const P2 end = ei == 0 ? Q[0] : Q[M - 1];
    const P2 tan = ei == 0 ? P2{Q[0].x - Q[1].x, Q[0].z - Q[1].z} : P2{Q[M - 1].x - Q[M - 2].x, Q[M - 1].z - Q[M - 2].z};
    const Bump* near = nullptr;
    for (const Bump& b : found) if (jsHypot({b.c.x - end.x, b.c.z - end.z}) < 14) { near = &b; break; }
    const double tl = jsOr1(jsHypot({tan.x, tan.z}));
    const P2 c = near ? near->c : P2{end.x + (tan.x / tl) * 4, end.z + (tan.z / tl) * 4};
    const double r = near ? jsMax(2, jsMin(4, near->r)) : 3;
    prism(out, c.x, c.z, 14.4, 15.4, r + 1.2, 16, PRECAST, Tco(), r + 2.8);
    prism(out, c.x, c.z, 15.4, 16.4, r + 2.65, 16, RAIL, Tgl(), r + 2.65, false);
  }

  const P2 sc{am.x + m.x * 5.5, am.z + m.z * 5.5};
  const P2 tg{-m.z, m.x};
  box(out, sc.x, 0.25, sc.z, 3.2, 0.25, 3.2, PRECAST_DK, Tco());
  struct Fig { double s, h, r; };
  for (const Fig& g : {Fig{-2.2, 1.3, 1.0}, Fig{-0.7, 1.9, 0.8}, Fig{0.8, 1.1, 1.1}, Fig{2.2, 1.6, 0.7}}) {
    const double x = sc.x + tg.x * g.s;
    const double z = sc.z + tg.z * g.s;
    prism(out, x, z, 0.5, 0.5 + g.h * 0.6, g.r, 6, BRONZE, Tme(), g.r * 0.9);
    prism(out, x, z, 0.5 + g.h * 0.6, 0.5 + g.h, g.r * 0.9, 6, BRONZE, Tme(), g.r * 0.35);
  }
}

}  // namespace aud_ts

inline bool hasAud(const std::string& k) { return k == "billGrahamAuditorium" || k == "daviesSymphonyHall"; }
inline bool buildAud(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "billGrahamAuditorium") { aud_ts::billGrahamAuditorium(out, fit); return true; }
  if (k == "daviesSymphonyHall") { aud_ts::daviesSymphonyHall(out, fit); return true; }
  return false;
}

}  // namespace lmt9
}  // namespace geo
