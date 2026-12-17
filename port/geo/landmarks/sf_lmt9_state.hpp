// lmT9: sf/civic/state.ts (earlWarrenBuilding, hiramJohnsonBuilding, stateOfCaliforniaBuilding, sfCivicCenterCourthouse_108389188, sfpucHq).
// Line-by-line; `// state.ts:N` tags. Where the TS passes a Set or spread to faceBand, the iteration order is kept (faceBand walks `edges` in order).
#pragma once
#include <algorithm>
#include "sf_lmt9_common.hpp"

namespace geo {
namespace lmt9 {
namespace state_ts {

using V3 = geo::V3;
inline double TG() { return surfaceTag("granite"); }
inline double TConc() { return surfaceTag("concrete"); }
inline double TGlass() { return surfaceTag("glass"); }
inline double TMetal() { return surfaceTag("metal"); }

// state.ts:43
struct Edge { P2 a, b; double tx, tz, nx, nz, L; int i; };
inline Edge edgeOf(const Ring& ring, int i) {
  const P2 a = ring[i];
  const P2 b = ring[(i + 1) % ring.size()];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return Edge{a, b, tx, tz, tz, -tx, L, i};
}
inline double area2(const Ring& r) {  // :54
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); s += r[i].x * r[j].z - r[j].x * r[i].z; }
  return s;
}
// :61
inline Ring walls(const Fit& fit, double bend = 0.05) {
  Ring r = towerRing(fit);
  if ((area2)(r) < 0) std::reverse(r.begin(), r.end());
  const int n0 = 3;
  for (int pass = 0; pass < n0; pass++) {
    Ring keep;
    const int n = (int)r.size();
    for (int i = 0; i < n; i++) {
      const P2 p = r[(i - 1 + n) % n];
      const P2 c = r[i];
      const P2 nn = r[(i + 1) % n];
      if (jsHypot({c.x - p.x, c.z - p.z}) < 0.4) continue;
      const double a1 = jsAtan2(c.z - p.z, c.x - p.x);
      const double a2 = jsAtan2(nn.z - c.z, nn.x - c.x);
      double d = std::fabs(a2 - a1);
      if (d > M_PI) d = 2 * M_PI - d;
      if (d > bend) keep.push_back(c);
    }
    if (keep.size() == r.size() || keep.size() < 3) break;
    r = keep;
  }
  return r;
}
// :84
inline Ring rawRing(const Fit& fit) {
  Ring r = (fit.ring && fit.ring->size() >= 3) ? *fit.ring : towerRing(fit);
  if ((area2)(r) < 0) std::reverse(r.begin(), r.end());
  return r;
}

// :91 Drawing on one wall, in its own frame.
struct Wall {
  MeshBuilder& out;
  Edge e;
  Wall(MeshBuilder& o, const Edge& ee) : out(o), e(ee) {}
  P2 pt(double u, double o) const { return {e.a.x + e.tx * u + e.nx * o, e.a.z + e.tz * u + e.nz * o}; }
  V3 P(double u, double y, double o) const { const P2 p = pt(u, o); return {p.x, y, p.z}; }
  // :102
  void slab(double u0, double u1, double y0, double y1, double o0, double o1, const Rgb& c, double tag) const {
    const P2 c0 = pt((u0 + u1) / 2, (o0 + o1) / 2);
    const double hx = std::fabs(u1 - u0) / 2;
    const double hz = std::fabs(o1 - o0) / 2;
    const double hy = std::fabs(y1 - y0) / 2;
    const double h = jsAtan2(-e.tz, e.tx);
    const double s = jsSin(h);
    const double co = jsCos(h);
    const double cy = (y0 + y1) / 2;
    auto Q = [&](double dx, double dy, double dz) -> V3 { return {c0.x + dx * co + dz * s, cy + dy, c0.z - dx * s + dz * co}; };
    out.quad({{Q(-hx, -hy, hz), Q(hx, -hy, hz), Q(hx, hy, hz), Q(-hx, hy, hz)}}, {s, 0, co}, UVQ, c, tag);
    out.quad({{Q(hx, -hy, -hz), Q(-hx, -hy, -hz), Q(-hx, hy, -hz), Q(hx, hy, -hz)}}, {-s, 0, -co}, UVQ, c, tag);
    out.quad({{Q(hx, -hy, hz), Q(hx, -hy, -hz), Q(hx, hy, -hz), Q(hx, hy, hz)}}, {co, 0, -s}, UVQ, c, tag);
    out.quad({{Q(-hx, -hy, -hz), Q(-hx, -hy, hz), Q(-hx, hy, hz), Q(-hx, hy, -hz)}}, {-co, 0, s}, UVQ, c, tag);
    out.quad({{Q(-hx, hy, hz), Q(hx, hy, hz), Q(hx, hy, -hz), Q(-hx, hy, -hz)}}, {0, 1, 0}, UVQ, c, tag);
    out.quad({{Q(-hx, -hy, -hz), Q(hx, -hy, -hz), Q(hx, -hy, hz), Q(-hx, -hy, hz)}}, {0, -1, 0}, UVQ, c, tag);
  }
  void slab(double u0, double u1, double y0, double y1, double o0, double o1, const Rgb& c) const { slab(u0, u1, y0, y1, o0, o1, c, TG()); }
  // :125
  void face(double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag = 0) const {
    out.quad({{P(u0, y0, o), P(u1, y0, o), P(u1, y1, o), P(u0, y1, o)}}, {e.nx, 0, e.nz}, UVQ, c, tag);
  }
  // :130
  void arch(double uc, double w, double y0, double h, double o, const Rgb& c, double tag = 0, int seg = 6) const {
    const double r = w / 2;
    const double spring = y0 + h - r;
    if (spring > y0 + 0.01) face(uc - r, uc + r, y0, spring, o, c, tag);
    for (int k = 0; k < seg; k++) {
      const double a0 = ((double)k / seg) * M_PI;
      const double a1 = ((double)(k + 1) / seg) * M_PI;
      const V3 C = P(uc, spring, o);
      out.quad({{C, P(uc + jsCos(a0) * r, spring + jsSin(a0) * r, o), P(uc + jsCos(a1) * r, spring + jsSin(a1) * r, o), C}}, {e.nx, 0, e.nz}, UVQ, c, tag);
    }
  }
  // :144
  void gable(double uc, double w, double y0, double h, double o0, double o1, const Rgb& c, double tag) const {
    const V3 L = P(uc - w / 2, y0, o1), R = P(uc + w / 2, y0, o1), T = P(uc, y0 + h, o1);
    out.quad({{L, R, T, T}}, {e.nx, 0, e.nz}, UVQ, c, tag);
    const V3 Lb = P(uc - w / 2, y0, o0), Rb = P(uc + w / 2, y0, o0), Tb = P(uc, y0 + h, o0);
    out.quad({{Lb, L, T, Tb}}, {-e.tx * 0.6, 0.8, -e.tz * 0.6}, UVQ, c, tag);
    out.quad({{R, Rb, Tb, T}}, {e.tx * 0.6, 0.8, e.tz * 0.6}, UVQ, c, tag);
  }
  void gable(double uc, double w, double y0, double h, double o0, double o1, const Rgb& c) const { gable(uc, w, y0, h, o0, o1, c, TG()); }
};

// :155
inline void band(MeshBuilder& out, const Ring& ring, double y0, double y1, double d, const Rgb& c) {
  const Ring r = offsetRing(ring, d);
  faceBand(out, r, y0, y1, tface(FaceKind::blank, c, "granite"));
  const double tag = TG();
  for (size_t i = 0; i < r.size(); i++) {
    const size_t j = (i + 1) % r.size();
    const P2 a = ring[i], b = ring[j], A = r[i], B = r[j];
    out.quad({{V3{A.x, y1, A.z}, V3{B.x, y1, B.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}}, {0, 1, 0}, UVQ, c, tag);
    out.quad({{V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{B.x, y0, B.z}, V3{A.x, y0, A.z}}}, {0, -1, 0}, UVQ, c, tag);
  }
}
// :168 Edges of at least `min` metres, longest first (JS sort is stable).
inline std::vector<Edge> longEdges(const Ring& ring, double min) {
  std::vector<Edge> r;
  for (size_t i = 0; i < ring.size(); i++) { const Edge e = edgeOf(ring, (int)i); if (e.L >= min) r.push_back(e); }
  std::stable_sort(r.begin(), r.end(), [](const Edge& p, const Edge& q) { return q.L < p.L; });
  return r;
}
// :172
inline void flag(MeshBuilder& out, const P2& at, double y0, double y1, const P2& t, bool us) {
  prism(out, at.x, at.z, y0, y1, 0.07, 6, Rgb{0.82, 0.82, 0.8}, TMetal(), 0.05);
  const double w = 2.4, h = 1.4;
  struct Part { double s0, s1, ya, yb; Rgb c; };
  std::vector<Part> parts;
  if (us) parts = {{0, w, y1 - h - 0.2, y1 - 0.2, {0.72, 0.16, 0.18}}, {0, w, y1 - h * 0.62, y1 - h * 0.48, {0.92, 0.92, 0.9}}, {0, w, y1 - h * 0.34, y1 - h * 0.2 - 0.02, {0.92, 0.92, 0.9}},
                   {0, w * 0.42, y1 - h * 0.55 - 0.2, y1 - 0.2, {0.16, 0.2, 0.42}}};
  else parts = {{0, w, y1 - h - 0.2, y1 - 0.2, {0.93, 0.92, 0.88}}, {0, w, y1 - h - 0.2, y1 - h * 0.84 - 0.2, {0.72, 0.16, 0.18}}, {w * 0.3, w * 0.62, y1 - h * 0.7, y1 - h * 0.4, {0.45, 0.3, 0.2}}};
  for (size_t k = 0; k < parts.size(); k++) {
    const Part& p = parts[k];
    const V3 A{at.x + t.x * p.s0, p.ya, at.z + t.z * p.s0}, B{at.x + t.x * p.s1, p.ya, at.z + t.z * p.s1};
    const V3 C{B[0], p.yb, B[2]}, D{A[0], p.yb, A[2]};
    const double d = 0.01 * (k == 0 ? 0 : 1);
    auto off = [&](const V3& q, double s) -> V3 { return {q[0] - t.z * d * s, q[1], q[2] + t.x * d * s}; };
    out.quad({{off(A, 1), off(B, 1), off(C, 1), off(D, 1)}}, {-t.z, 0, t.x}, UVQ, p.c, 0);
    out.quad({{off(B, -1), off(A, -1), off(D, -1), off(C, -1)}}, {t.z, 0, -t.x}, UVQ, p.c, 0);
  }
}
// :190
inline void lampStandard(MeshBuilder& out, const P2& at, double y0, double h) {
  const Rgb IRON{0.12, 0.14, 0.13};
  prism(out, at.x, at.z, y0, y0 + 0.5, 0.22, 8, IRON, TMetal(), 0.16);
  prism(out, at.x, at.z, y0 + 0.5, y0 + h - 0.9, 0.08, 6, IRON, TMetal(), 0.06);
  prism(out, at.x, at.z, y0 + h - 0.9, y0 + h - 0.2, 0.18, 6, Rgb{1.0, 0.9, 0.62}, 0.5, 0.26);
  prism(out, at.x, at.z, y0 + h - 0.2, y0 + h, 0.28, 6, IRON, TMetal(), 0.04);
}

inline const Rgb EW_GRANITE{0.73, 0.72, 0.69}, EW_RUSTIC{0.67, 0.66, 0.63}, EW_TRIM{0.78, 0.77, 0.74}, EW_JOINT{0.46, 0.46, 0.45}, EW_DARK{0.17, 0.19, 0.21}, EW_BRONZE{0.2, 0.18, 0.13}, EW_ROOF{0.5, 0.5, 0.49};

inline TowerFace gface(FaceKind k, const Rgb& wall) { return tface(k, wall, "granite"); }
inline TowerFace gpunched(const Rgb& wall, const Rgb& glass, double pitch, double floor, double solid, bool arched = false) {
  TowerFace f = pface(wall, glass, pitch, floor, solid, "granite"); f.arched = arched; return f;
}

// :220
inline void earlWarrenBuilding(MeshBuilder& out, const Fit& fit) {
  const Ring ring = walls(fit);
  const double Yplinth = 0.9, Ybase = 8.0, Ysill = 8.7, Ypn = 17.6, Yfrieze = 20.2, Ycornice = 21.4, Yattic = 24.8, Ytop = 25.4;
  const auto longs = longEdges(ring, 0);
  const Edge front = longs[0];
  const int n = (int)ring.size();
  std::vector<Edge> ends;
  for (const int k : {(front.i - 1 + n) % n, (front.i + 1) % n}) { const Edge e = edgeOf(ring, k); if (e.L >= 12) ends.push_back(e); }
  std::vector<int> handDrawn{front.i};
  for (const Edge& e : ends) if (std::find(handDrawn.begin(), handDrawn.end(), e.i) == handDrawn.end()) handDrawn.push_back(e.i);
  std::vector<int> others;
  for (int i = 0; i < n; i++) if (std::find(handDrawn.begin(), handDrawn.end(), i) == handDrawn.end()) others.push_back(i);
  faceBand(out, ring, 0, Yplinth, gface(FaceKind::blank, EW_RUSTIC));
  faceBand(out, ring, Yplinth, Ybase, gpunched(EW_RUSTIC, EW_DARK, 3.8, 3.55, 0.72), &others);
  faceBand(out, ring, Ysill, Ypn, gpunched(EW_GRANITE, EW_DARK, 5.4, 8.9, 0.6, true), &others);
  faceBand(out, ring, Ypn, Yfrieze, gpunched(EW_GRANITE, EW_DARK, 5.4, 2.6, 0.78), &others);
  faceBand(out, ring, Ycornice, Yattic, gpunched(EW_GRANITE, EW_DARK, 5.4, 3.4, 0.8), &others);
  faceBand(out, ring, Yplinth, Yattic, gface(FaceKind::blank, EW_GRANITE), &handDrawn);
  band(out, ring, Ybase, Ysill, 0.35, EW_TRIM);
  band(out, ring, Yfrieze, Yfrieze + 0.5, 0.45, EW_TRIM);
  band(out, ring, Yfrieze + 0.5, Ycornice, 1.15, EW_TRIM);
  band(out, ring, Yattic, Ytop, 0.5, EW_TRIM);
  capPolygon(out, ring, Ytop, EW_ROOF, TConc());

  const Wall w(out, front);
  const double L = front.L;
  const double mid = L / 2;
  for (double y = Yplinth + 1.15; y < Ybase - 0.3; y += 1.15) w.face(0, L, y, y + 0.09, 0.02, EW_JOINT);
  const double PW = jsMin(15, L * 0.13);
  const double PO = 0.5;
  const double BAYS = jsMax(7, (double)(toInt32(jsRound((L - 2 * PW) / 5.7)) | 1));
  const double bw = (L - 2 * PW) / BAYS;
  const int b2 = (int)std::floor(BAYS / 2);
  const std::vector<int> entrance{b2 - 1, b2, b2 + 1};
  auto isEntrance = [&](int i) { return i == entrance[0] || i == entrance[1] || i == entrance[2]; };
  for (int i = 0; i <= BAYS; i++) {
    const double u = PW + i * bw;
    w.slab(u - 0.45, u + 0.45, Ysill, Yfrieze, 0, 0.3, EW_GRANITE);
    w.slab(u - 0.55, u + 0.55, Ypn - 0.5, Ypn, 0, 0.4, EW_TRIM);
  }
  for (int i = 0; i < BAYS; i++) {
    const double u = PW + (i + 0.5) * bw;
    w.slab(u - 1.55, u + 1.55, Ysill + 0.5, Ysill + 7.7, 0, 0.12, EW_TRIM);
    w.arch(u, 2.4, Ysill + 0.8, 6.7, 0.13, EW_DARK, TGlass());
    w.slab(u - 0.28, u + 0.28, Ysill + 7.0, Ysill + 7.9, 0.1, 0.32, EW_TRIM);
    w.slab(u - 1.5, u + 1.5, Ysill, Ysill + 0.85, 0.1, 0.42, EW_TRIM);
    w.face(u - 1.25, u + 1.25, Ysill + 0.15, Ysill + 0.68, 0.43, Rgb{0.42, 0.42, 0.41});
    w.face(u - 0.55, u + 0.55, Ypn + 0.6, Ypn + 1.75, 0.02, EW_DARK, TGlass());
    w.face(u - 0.5, u + 0.5, Ycornice + 0.9, Ycornice + 2.2, 0.02, EW_DARK, TGlass());
    if (isEntrance(i)) {
      w.slab(u - 2.35, u + 2.35, Yplinth, Ybase, 0, 0.3, EW_TRIM);
      w.arch(u, 3.3, Yplinth + 0.3, 6.5, 0.31, EW_DARK, 0, 8);
      w.face(u - 1.1, u + 1.1, Yplinth + 0.3, Yplinth + 3.6, 0.32, EW_BRONZE, TMetal());
      w.slab(u - 0.32, u + 0.32, Ybase - 0.9, Ybase, 0.25, 0.5, EW_TRIM);
    } else {
      for (const auto& yy : {std::pair<double, double>{Yplinth + 0.9, Yplinth + 2.9}, std::pair<double, double>{Yplinth + 4.2, Yplinth + 5.8}}) {
        w.face(u - 0.85, u + 0.85, yy.first - 0.15, yy.second + 0.15, 0.02, EW_TRIM);
        w.face(u - 0.7, u + 0.7, yy.first, yy.second, 0.03, EW_DARK, TGlass());
      }
    }
  }
  {
    std::vector<int> lan = entrance;
    lan.push_back(*std::max_element(entrance.begin(), entrance.end()) + 1);
    for (const int i : lan) {
      const double u = PW + i * bw;
      w.slab(u - 0.18, u + 0.18, Yplinth + 3.7, Yplinth + 4.7, 0.3, 0.75, EW_BRONZE, TMetal());
      w.slab(u - 0.12, u + 0.12, Yplinth + 3.9, Yplinth + 4.5, 0.75, 0.78, Rgb{1.0, 0.86, 0.55}, 0.5);
    }
  }
  auto pavilion = [&](const Wall& w, double u0, double u1, double PO) {
    if (PO > 0) w.slab(u0, u1, Yplinth, Yattic, -0.1, PO, EW_GRANITE);
    for (double y = Yplinth + 1.15; y < Ybase - 0.3; y += 1.15) w.face(u0, u1, y, y + 0.09, PO + 0.02, EW_JOINT);
    w.slab(u0 - 0.05, u1 + 0.05, Ybase, Ysill, PO, PO + 0.35, EW_TRIM);
    const double side = (u1 - u0 - 6) / 2;
    const double cols[4] = {u0, u0 + side, u1 - side, u1};
    for (const double u : cols) {
      const double a = jsMax(u0, u - 0.5), b = jsMin(u1, u + 0.5);
      w.slab(a, b, Ysill, Yfrieze, PO, PO + 0.3, EW_GRANITE);
      w.slab(a - 0.1, b + 0.1, Ypn - 0.5, Ypn, PO, PO + 0.4, EW_TRIM);
    }
    const double uc = (u0 + u1) / 2;
    w.slab(uc - 2.3, uc + 2.3, Ysill + 0.9, Ysill + 8.6, PO, PO + 0.14, EW_TRIM);
    w.arch(uc, 3.4, Ysill + 1.2, 7.3, PO + 0.15, EW_DARK, TGlass(), 8);
    w.slab(uc - 0.35, uc + 0.35, Ysill + 7.7, Ysill + 8.8, PO + 0.1, PO + 0.38, EW_TRIM);
    w.slab(uc - 2.6, uc + 2.6, Ysill, Ysill + 0.25, PO, PO + 1.0, EW_TRIM);
    w.slab(uc - 2.6, uc + 2.6, Ysill + 0.25, Ysill + 1.2, PO + 0.75, PO + 1.0, EW_TRIM);
    w.face(uc - 2.3, uc + 2.3, Ysill + 0.35, Ysill + 1.05, PO + 1.01, Rgb{0.42, 0.42, 0.41});
    for (const double s : {-1.9, 1.9}) w.slab(uc + s - 0.2, uc + s + 0.2, Ysill - 0.9, Ysill, PO, PO + 0.9, EW_TRIM);
    for (const double uf : {u0 + side / 2, u1 - side / 2}) {
      w.slab(uf - 1.0, uf + 1.0, Ysill + 1.5, Ysill + 4.6, PO, PO + 0.12, EW_TRIM);
      w.face(uf - 0.75, uf + 0.75, Ysill + 1.7, Ysill + 4.4, PO + 0.13, EW_DARK, TGlass());
      w.slab(uf - 1.15, uf + 1.15, Ysill + 4.6, Ysill + 4.85, PO, PO + 0.35, EW_TRIM);
      w.gable(uf, 2.3, Ysill + 4.85, 0.6, PO, PO + 0.35, EW_TRIM);
      w.face(uf - 0.6, uf + 0.6, Ysill + 6.0, Ysill + 7.3, PO + 0.02, EW_DARK, TGlass());
      w.slab(uf - 0.6, uf + 0.6, Ysill + 1.2, Ysill + 1.5, PO, PO + 0.25, EW_TRIM);
    }
    for (const double uf : {u0 + side / 2, uc, u1 - side / 2}) {
      for (const auto& yy : {std::pair<double, double>{Yplinth + 0.9, Yplinth + 2.9}, std::pair<double, double>{Yplinth + 4.2, Yplinth + 5.8}}) {
        w.face(uf - 0.85, uf + 0.85, yy.first - 0.15, yy.second + 0.15, PO + 0.02, EW_TRIM);
        w.face(uf - 0.7, uf + 0.7, yy.first, yy.second, PO + 0.03, EW_DARK, TGlass());
      }
      w.face(uf - 0.55, uf + 0.55, Ypn + 0.6, Ypn + 1.75, PO + 0.02, EW_DARK, TGlass());
      w.face(uf - 0.5, uf + 0.5, Ycornice + 0.9, Ycornice + 2.2, 0.02, EW_DARK, TGlass());
    }
    w.slab(u0 - 0.1, u1 + 0.1, Yfrieze, Yfrieze + 0.5, PO, PO + 0.45, EW_TRIM);
    w.slab(u0 - 0.1, u1 + 0.1, Yfrieze + 0.5, Ycornice, PO, PO + 1.15, EW_TRIM);
  };
  pavilion(w, 0, PW, PO);
  pavilion(w, L - PW, L, PO);
  for (const Edge& e : ends) {
    const Wall we(out, e);
    const double pw = jsMin(15, e.L);
    const bool atStart = e.i == (front.i + 1) % n;
    const double u0 = atStart ? 0 : e.L - pw;
    const double u1 = atStart ? pw : e.L;
    for (double y = Yplinth + 1.15; y < Ybase - 0.3; y += 1.15) we.face(0, e.L, y, y + 0.09, 0.02, EW_JOINT);
    pavilion(we, u0, u1, 0);
    const double r0 = atStart ? pw : 0, r1 = atStart ? e.L : e.L - pw;
    for (double u = r0 + 2.7; u < r1 - 1; u += 5.4) {
      we.arch(u, 2.2, Ysill + 0.8, 6.4, 0.03, EW_DARK, TGlass());
      for (const double y : {Yplinth + 0.9, Yplinth + 4.2}) we.face(u - 0.7, u + 0.7, y, y + 1.8, 0.03, EW_DARK, TGlass());
      we.face(u - 0.55, u + 0.55, Ypn + 0.6, Ypn + 1.75, 0.02, EW_DARK, TGlass());
      we.face(u - 0.5, u + 0.5, Ycornice + 0.9, Ycornice + 2.2, 0.02, EW_DARK, TGlass());
    }
    for (double u = 0.7; u < e.L - 0.4; u += 1.4) we.face(u - 0.22, u + 0.22, Ytop, Ytop + 0.55, 0.42, EW_TRIM, TG());
  }
  for (double u = 0.6; u < L - 0.4; u += 1.25) {
    const double o = u < PW || u > L - PW ? PO : 0;
    w.slab(u - 0.14, u + 0.14, Yfrieze + 0.5 - 0.35, Yfrieze + 0.5, o + 0.45, o + 1.05, EW_TRIM);
  }
  for (double u = 0.7; u < L - 0.4; u += 1.4) w.face(u - 0.22, u + 0.22, Ytop, Ytop + 0.55, 0.42, EW_TRIM, TG());

  const double span = 1.5 * bw + 2.6;
  const double tY = Yplinth + 0.3;
  w.slab(mid - span, mid + span, 0, tY, 0, 2.2, EW_TRIM);
  { StairOpts so; so.anchor = "top"; so.riser = 0.15; so.run = 2.6; so.colour = EW_TRIM; so.material = "granite";
    stair(out, w.pt(mid - span + 0.6, 2.2), w.pt(mid + span - 0.6, 2.2), 0, tY, so); }
  for (const double s : {-1.0, 1.0}) {
    const double u = mid + s * (span - 0.3);
    w.slab(u - 0.6, u + 0.6, 0, tY + 0.9, 0, 4.9, EW_GRANITE);
    lampStandard(out, w.pt(u, 4.2), tY + 0.9, 3.4);
  }
  for (const auto& uu : {std::pair<double, double>{1.2, mid - span - 0.9}, std::pair<double, double>{mid + span + 0.9, L - 1.2}}) w.slab(uu.first, uu.second, 0, 1.0, 3.2, 3.6, EW_RUSTIC);
}

inline const Rgb CT_GRANITE{0.62, 0.63, 0.64}, CT_BASE{0.52, 0.53, 0.54}, CT_TRIM{0.68, 0.69, 0.7}, CT_JOINT{0.4, 0.41, 0.42}, CT_GLASS{0.18, 0.21, 0.24};

// :391
inline void sfCivicCenterCourthouse_108389188(MeshBuilder& out, const Fit& fit) {
  const Ring ring = walls(fit, 0.08);
  const int n = (int)ring.size();
  const double Ybase = 7.0, Yband = 7.6, Ycornice = 19.2, Yattic = 23.0, Ytop = 24.4;
  std::vector<Edge> all;
  for (int i = 0; i < n; i++) all.push_back(edgeOf(ring, i));
  int ci = -1;
  for (const Edge& e : all) {
    if (e.L < 3 || e.L > 14) continue;
    const Edge& p = all[(e.i - 1 + n) % n];
    const Edge& nn = all[(e.i + 1) % n];
    if (p.L < 20 || nn.L < 20) continue;
    if (ci < 0 || std::fabs(e.L - 6) < std::fabs(all[ci].L - 6)) ci = e.i;
  }
  std::vector<int> dressed;
  auto addSet = [](std::vector<int>& s, int v) { if (std::find(s.begin(), s.end(), v) == s.end()) s.push_back(v); };
  if (ci >= 0) {
    addSet(dressed, all[(ci - 1 + n) % n].i);
    addSet(dressed, all[(ci + 1) % n].i);
  }
  std::vector<int> plain;
  for (const Edge& e : all) if (std::find(dressed.begin(), dressed.end(), e.i) == dressed.end() && e.i != ci) plain.push_back(e.i);
  faceBand(out, ring, 0, Ybase, gpunched(CT_BASE, CT_GLASS, 4.4, 3.5, 0.7), &plain);
  { std::vector<int> d2 = dressed; if (ci >= 0) d2.push_back(ci); faceBand(out, ring, 0, Ybase, gface(FaceKind::blank, CT_BASE), &d2); }
  band(out, ring, Ybase, Yband, 0.3, CT_TRIM);
  faceBand(out, ring, Yband, Ycornice, gpunched(CT_GRANITE, CT_GLASS, 3.6, 3.9, 0.62), &plain);
  faceBand(out, ring, Yband, Ycornice, gface(FaceKind::blank, CT_GRANITE), &dressed);
  faceBand(out, ring, Ycornice + 0.9, Yattic, gpunched(CT_GRANITE, CT_GLASS, 2.4, Yattic - Ycornice - 0.9, 0.6));
  band(out, ring, Ycornice, Ycornice + 0.9, 0.9, CT_TRIM);
  band(out, ring, Yattic, Yattic + 0.5, 0.45, CT_TRIM);
  faceBand(out, ring, Yattic + 0.5, Ytop, gface(FaceKind::blank, CT_GRANITE));
  capPolygon(out, ring, Ytop, Rgb{0.52, 0.53, 0.54}, TConc());

  for (const Edge& e : all) {
    const Wall w(out, e);
    for (double y = 1.4; y < Ybase - 0.2; y += 1.4) w.face(0, e.L, y, y + 0.08, 0.02, CT_JOINT);
  }
  const double CORNER = 10;
  for (const int i : dressed) {
    const Edge e = all[i];
    const Wall w(out, e);
    const bool atEnd = (e.i + 1) % n == ci;
    const double u0 = atEnd ? 0 : CORNER;
    const double u1 = atEnd ? e.L - CORNER : e.L;
    const double nb = jsMax(1, jsRound((u1 - u0) / 10.5));
    const double bw = (u1 - u0) / nb;
    for (int k = 0; k < nb; k++) {
      const double u = u0 + (k + 0.5) * bw;
      w.slab(u - 2.9, u + 2.9, Yband, Ycornice - 0.6, 0, 0.18, CT_TRIM);
      w.face(u - 2.4, u + 2.4, Yband + 0.2, Ycornice - 0.9, 0.19, Rgb{0.56, 0.57, 0.58}, TG());
      for (const auto& yy : {std::pair<double, double>{Yband + 1.0, Yband + 3.3}, std::pair<double, double>{Yband + 4.6, Yband + 6.9}}) {
        w.face(u - 1.9, u - 0.15, yy.first, yy.second, 0.2, CT_GLASS, TGlass());
        w.face(u + 0.15, u + 1.9, yy.first, yy.second, 0.2, CT_GLASS, TGlass());
      }
      w.arch(u, 4.2, Yband + 7.6, 3.4, 0.2, CT_GLASS, TGlass(), 8);
      w.slab(u - 0.12, u + 0.12, Yband + 7.6, Yband + 10.6, 0.19, 0.24, Rgb{0.4, 0.42, 0.44}, TMetal());
      for (const double s : {-1.0, 1.0}) {
        const double v = u + s * bw / 2;
        if (v < u0 + 0.5 || v > u1 - 0.5) continue;
        for (int f = 0; f < 3; f++) w.face(v - 0.55, v + 0.55, Yband + 1.0 + f * 3.6, Yband + 3.2 + f * 3.6, 0.02, CT_GLASS, TGlass());
      }
      for (const double s : {-1.2, 1.2}) for (const double y : {1.2, 4.6}) w.face(u + s - 0.6, u + s + 0.6, y, y + 1.5, 0.03, CT_GLASS, TGlass());
    }
  }
  if (ci < 0) return;
  const Edge ch = all[ci];
  const Edge pe = all[(ci - 1 + n) % n];
  const Edge ne = all[(ci + 1) % n];
  auto Pp = [](const Edge& e, double u) -> P2 { return {e.a.x + e.tx * u, e.a.z + e.tz * u}; };
  const Ring poly0{Pp(pe, pe.L - CORNER), ch.a, ch.b, Pp(ne, CORNER)};
  const P2 inner{poly0[0].x + (poly0[3].x - ch.b.x), poly0[0].z + (poly0[3].z - ch.b.z)};
  const P2 inner2{poly0[3].x - (ch.a.x - poly0[0].x), poly0[3].z - (ch.a.z - poly0[0].z)};
  Ring poly{poly0[0], ch.a, ch.b, poly0[3], {(inner.x + inner2.x) / 2, (inner.z + inner2.z) / 2}};
  if ((area2)(poly) < 0) std::reverse(poly.begin(), poly.end());
  const Ring pav = offsetRing(poly, 0.7);
  const double PH = Ytop + 0.4;
  faceBand(out, pav, 0, Ybase, gface(FaceKind::blank, CT_BASE));
  faceBand(out, pav, Yband, Ycornice, gpunched(CT_GRANITE, CT_GLASS, 3.4, 3.9, 0.55));
  band(out, pav, Ybase, Yband, 0.3, CT_TRIM);
  band(out, pav, Ycornice, Ycornice + 0.9, 0.9, CT_TRIM);
  faceBand(out, pav, Ycornice + 0.9, PH, gface(FaceKind::blank, CT_GRANITE));
  band(out, pav, PH, PH + 0.5, 0.45, CT_TRIM);
  capPolygon(out, pav, PH + 0.5, Rgb{0.55, 0.56, 0.57}, TConc());
  const Ring pr = offsetRing(poly, 0.7);
  int flags = 0;
  for (int i = 0; i < (int)pr.size(); i++) {
    const Edge e = edgeOf(pr, i);
    if (e.L < 3) continue;
    const Wall w(out, e);
    for (double y = 1.4; y < Ybase - 0.2; y += 1.4) w.face(0, e.L, y, y + 0.08, 0.02, CT_JOINT);
    const bool isCh = std::fabs(e.L - ch.L) < 2.5 && std::fabs(e.tx * ch.tx + e.tz * ch.tz) > 0.95;
    if (isCh) {
      w.slab(e.L / 2 - 2.2, e.L / 2 + 2.2, 0.6, Ybase + 0.4, 0, 0.4, CT_TRIM);
      w.face(e.L / 2 - 1.7, e.L / 2 + 1.7, 0.6, Ybase - 0.3, 0.41, CT_GLASS, TGlass());
      { StairOpts so; so.anchor = "top"; so.riser = 0.15; so.colour = CT_TRIM; so.material = "granite"; so.splay = 0.3;
        stair(out, w.pt(0.3, 0), w.pt(e.L - 0.3, 0), 0, 0.6, so); }
      w.arch(e.L / 2, 1.4, Ycornice + 1.6, 1.4, 0.02, CT_GLASS, TGlass(), 6);
    } else if (e.L > 5) {
      const P2 mid = w.pt(e.L / 2, 0.1);
      const P2 tip = w.pt(e.L / 2, 2.4);
      beam(out, V3{mid.x, Yband + 2.4, mid.z}, V3{tip.x, Yband + 4.2, tip.z}, 0.04, Rgb{0.8, 0.8, 0.78});
      const P2 t{e.nx, e.nz};
      flag(out, w.pt(e.L / 2, 2.4), Yband + 4.1, Yband + 4.2, t, flags++ == 0);
    }
  }
  const P2 cm{(ch.a.x + ch.b.x) / 2 - ch.nx * 6.2, (ch.a.z + ch.b.z) / 2 - ch.nz * 6.2};
  const double dy = PH + 0.5;
  prism(out, cm.x, cm.z, dy, dy + 0.6, 5.6, 16, CT_TRIM, TG());
  prism(out, cm.x, cm.z, dy + 0.6, dy + 3.6, 5.2, 16, CT_GRANITE, TG());
  prism(out, cm.x, cm.z, dy + 3.6, dy + 4.1, 5.5, 16, CT_TRIM, TG());
  for (int k = 0; k < 8; k++) {
    const double a = (((double)k + 0.5) / 8) * M_PI * 2;
    const double nx = jsSin(a), nz = jsCos(a);
    const double r0 = 5.22, R = 0.75, cy = dy + 2.1;
    const V3 C{cm.x + nx * r0, cy, cm.z + nz * r0};
    for (int j = 0; j < 8; j++) {
      const double b0 = ((double)j / 8) * M_PI * 2, b1 = ((double)(j + 1) / 8) * M_PI * 2;
      auto P = [&](double b) -> V3 { return {C[0] + nz * jsCos(b) * R, cy + jsSin(b) * R, C[2] - nx * jsCos(b) * R}; };
      out.quad({{C, P(b1), P(b0), C}}, {nx, 0, nz}, UVQ, CT_GLASS, TGlass());
    }
  }
  dome(out, cm.x, cm.z, dy + 4.1, 5.0, 3.6, Rgb{0.84, 0.84, 0.82}, 16);
  prism(out, cm.x, cm.z, dy + 7.6, dy + 8.4, 0.9, 8, CT_TRIM, TG(), 0.6);
}

inline const Rgb SC_CREAM{0.83, 0.81, 0.76}, SC_TRIM{0.9, 0.88, 0.82}, SC_GLASS{0.17, 0.3, 0.32}, SC_DEEP{0.74, 0.72, 0.67};

// :545
inline void stateOfCaliforniaBuilding(MeshBuilder& out, const Fit& fit) {
  const Ring raw = rawRing(fit);
  const Ring ring = walls(fit, 0.02);
  const double Ypodium = 4.2, Ytop = 22.4, Yroof = 25.6;
  std::vector<Edge> es;
  for (int i = 0; i < (int)raw.size(); i++) es.push_back(edgeOf(raw, i));
  const int ne = (int)es.size();
  std::vector<int> best, run;
  auto turn = [&](int i) { const Edge& a = es[i]; const Edge& b = es[(i + 1) % ne]; return a.tx * b.tz - a.tz * b.tx; };
  for (int k = 0; k < ne * 2; k++) {
    const int i = k % ne;
    const bool ok = es[i].L < 14 && es[i].L > 0.8 && turn(i) > -0.03 && turn(i) < 0.6;
    if (ok) {
      run.push_back(i);
      if (run.size() > best.size() && (int)run.size() <= ne) best = run;
    } else run.clear();
  }
  std::vector<int> curveIdx;
  auto addSet = [](std::vector<int>& s, int v) { if (std::find(s.begin(), s.end(), v) == s.end()) s.push_back(v); };
  for (const int i : best) addSet(curveIdx, i);
  if (!best.empty()) addSet(curveIdx, (best.back() + 1) % ne);
  const TowerFace punched = [] { TowerFace f = pface(SC_CREAM, SC_GLASS, 4.0, 3.64, 0.36, "concrete"); return f; }();
  TowerFace ribbon; ribbon.kind = FaceKind::bands; ribbon.wall = SC_CREAM; ribbon.glass = SC_GLASS; ribbon.floor = 3.64; ribbon.solid = 0.42; ribbon.material = "concrete";
  std::vector<int> rest;
  for (const Edge& e : es) if (std::find(curveIdx.begin(), curveIdx.end(), e.i) == curveIdx.end()) rest.push_back(e.i);
  faceBand(out, raw, 0, Ypodium, pface(SC_DEEP, Rgb{0.3, 0.32, 0.33}, 8, Ypodium, 0.88, "concrete"));
  band(out, raw, Ypodium, Ypodium + 0.5, 0.25, SC_TRIM);
  faceBand(out, raw, Ypodium + 0.5, Ytop, punched, &curveIdx);
  faceBand(out, raw, Ypodium + 0.5, Ytop, ribbon, &rest);
  band(out, raw, Ytop, Ytop + 0.7, 0.5, SC_TRIM);
  const Ring back = offsetRing(ring, -1.6);
  { TowerFace f; f.kind = FaceKind::bands; f.wall = SC_TRIM; f.glass = Rgb{0.2, 0.32, 0.36}; f.floor = Yroof - Ytop - 0.7; f.solid = 0.3; f.material = "concrete";
    faceBand(out, back, Ytop + 0.7, Yroof, f); }
  capPolygon(out, ring, Ytop + 0.7, Rgb{0.6, 0.6, 0.58}, TConc());
  band(out, back, Yroof, Yroof + 0.45, 1.4, SC_TRIM);
  capPolygon(out, back, Yroof + 0.45, Rgb{0.62, 0.62, 0.6}, TConc());
  if (best.empty()) return;

  double total = 0;
  for (const int i : best) total += es[i].L;
  double acc = 0;
  Edge me = es[best[0]];
  double mu = 0;
  for (const int i : best) {
    if (acc + es[i].L >= total / 2) { me = es[i]; mu = total / 2 - acc; break; }
    acc += es[i].L;
  }
  const P2 M{me.a.x + me.tx * mu, me.a.z + me.tz * mu};
  const Edge fe{{M.x - me.tx * 12, M.z - me.tz * 12}, {M.x + me.tx * 12, M.z + me.tz * 12}, me.tx, me.tz, me.nx, me.nz, 24, -1};
  const Wall w(out, fe);
  const double c = 12;
  w.slab(c - 6.2, c + 6.2, Ypodium, Ytop + 0.7, -1.5, 0.6, SC_TRIM, TConc());
  w.face(c - 5.2, c + 5.2, Ypodium + 0.5, Ytop - 0.4, 0.62, Rgb{0.8, 0.78, 0.72}, TConc());
  for (double y = Ypodium + 1.4; y < Ytop - 0.6; y += 1.15) w.slab(c - 5.2, c + 5.2, y, y + 0.22, 0.6, 0.95, SC_TRIM, TConc());
  auto seal = [&](double r, const Rgb& col, double o, int n = 20) {
    const V3 C = w.P(c, 13.2, o);
    for (int k = 0; k < n; k++) {
      const double a0 = ((double)k / n) * M_PI * 2, a1 = ((double)(k + 1) / n) * M_PI * 2;
      out.quad({{C, w.P(c + jsCos(a0) * r, 13.2 + jsSin(a0) * r, o), w.P(c + jsCos(a1) * r, 13.2 + jsSin(a1) * r, o), C}}, {fe.nx, 0, fe.nz}, UVQ, col, 0);
    }
  };
  seal(3.1, Rgb{0.78, 0.64, 0.3}, 1.0);
  seal(2.65, Rgb{0.36, 0.56, 0.74}, 1.02);
  seal(1.7, Rgb{0.72, 0.76, 0.7}, 1.04, 12);
  seal(0.8, Rgb{0.62, 0.48, 0.3}, 1.06, 8);
  for (const double s : {-1.0, 1.0}) {
    const P2 p = w.pt(c + s * 7.6, 0.4);
    prism(out, p.x, p.z, Ypodium, Ytop + 0.7, 2.3, 14, SC_TRIM, TConc());
    prism(out, p.x, p.z, Ytop + 0.7, Ytop + 1.3, 2.5, 14, SC_TRIM, TConc());
    for (double y = Ypodium + 3.64; y < Ytop; y += 3.64) prism(out, p.x, p.z, y, y + 0.12, 2.36, 14, SC_DEEP, TConc(), 2.36, false);
  }
  w.face(c - 4.5, c + 4.5, 2.4, Ypodium + 0.1, 0.63, Rgb{0.2, 0.22, 0.23}, TGlass());
  const double T = 2.4;
  const double land = 3.2;
  w.slab(c - 9.5, c + 9.5, 0, T, 0, land, SC_TRIM, TConc());
  const double runL = 4.6;
  { StairOpts so; so.anchor = "top"; so.riser = 0.16; so.run = runL; so.splay = 0.35; so.colour = SC_TRIM; so.material = "concrete";
    stair(out, w.pt(c - 8.6, land), w.pt(c + 8.6, land), 0, T, so); }
  for (const double s : {-1.0, 1.0}) {
    w.slab(c + s * 9.5 - 0.9, c + s * 9.5 + 0.9, 0, T + 0.9, -0.2, land + 0.4, SC_TRIM, TConc());
    w.slab(c + s * (9.5 + 1.5) - 0.6, c + s * (9.5 + 1.5) + 0.6, 0, T * 0.55, land + 0.4, land + runL, SC_TRIM, TConc());
    const P2 fp = w.pt(c + s * 5.2, land - 1.0);
    flag(out, fp, T, 15.5, P2{fe.tx * -s, fe.tz * -s}, s < 0);
  }
  for (const double u : {c - 4.2, c, c + 4.2}) {
    const P2 a = w.pt(u * 1 + (u - c) * 0, land), b = w.pt(u + (u - c) * 0.35, land + runL);
    beam(out, V3{a.x, T + 0.9, a.z}, V3{b.x, 0.9, b.z}, 0.035, Rgb{0.72, 0.73, 0.74});
    for (const double f : {0.08, 0.5, 0.92}) {
      const double x = a.x + (b.x - a.x) * f, z = a.z + (b.z - a.z) * f, y = T + (0 - T) * f;
      beam(out, V3{x, y, z}, V3{x, y + 0.9, z}, 0.03, Rgb{0.72, 0.73, 0.74});
    }
  }
}

inline const Rgb HJ_WALL{0.83, 0.84, 0.83}, HJ_TRIM{0.92, 0.92, 0.9}, HJ_GLASS{0.2, 0.38, 0.4}, HJ_BAND_GLASS{0.3, 0.48, 0.48};

// :662
inline void hiramJohnsonBuilding(MeshBuilder& out, const Fit& fit) {
  const Ring ring0 = walls(fit);
  const double H = 51.6;
  const auto longs = longEdges(ring0, 30);
  Edge S = longs[0];
  {
    bool have = false;
    for (const Edge& e : longs) {
      if (!(e.L > longs[0].L * 0.6)) continue;
      if (!have || e.nz < S.nz) { S = e; have = true; }
    }
  }
  const double sag = jsMin(6, S.L * 0.05);
  const int N = 14;
  Ring bow;
  for (int k = 0; k <= N; k++) {
    const double t = (double)k / N;
    const double d = sag * std::pow(2 * t - 1, 2);
    bow.push_back({S.a.x + (S.b.x - S.a.x) * t - S.nx * d, S.a.z + (S.b.z - S.a.z) * t - S.nz * d});
  }
  Ring ring;
  int start = -1;
  for (int i = 0; i < (int)ring0.size(); i++) {
    if (i == S.i) { start = (int)ring.size(); ring.insert(ring.end(), bow.begin(), bow.end()); } else ring.push_back(ring0[i]);
  }
  std::vector<int> arc;
  for (int k = 0; k < N; k++) arc.push_back(start + k);
  std::vector<int> rest;
  for (int i = 0; i < (int)ring.size(); i++) if (std::find(arc.begin(), arc.end(), i) == arc.end()) rest.push_back(i);
  std::vector<int> shortOnes, plain;
  for (const int i : rest) { if (edgeOf(ring, i).L < 12) shortOnes.push_back(i); }
  for (const int i : rest) { if (edgeOf(ring, i).L >= 12) plain.push_back(i); }
  auto grid = [&]() { return pface(HJ_WALL, HJ_GLASS, 3.2, 3.6, 0.5, "concrete"); };
  { TowerFace f; f.kind = FaceKind::fins; f.wall = Rgb{0.78, 0.78, 0.76}; f.glass = Rgb{0.18, 0.22, 0.24}; f.pitch = 4.8; f.solid = 0.25; f.depth = 0.4; f.floor = 6; f.material = "concrete";
    faceBand(out, ring, 0, 6.0, f); }
  band(out, ring, 6.0, 6.6, 0.4, HJ_TRIM);
  const double bandsAt = H - 3 * 3.6;
  std::vector<int> ap = arc; ap.insert(ap.end(), plain.begin(), plain.end());
  faceBand(out, ring, 6.6, bandsAt, grid(), &ap);
  { TowerFace f = grid(); f.kind = FaceKind::curtain; f.wall = Rgb{0.62, 0.66, 0.68}; f.glass = Rgb{0.16, 0.22, 0.26}; f.pitch = 1.6; faceBand(out, ring, 6.6, H, f, &shortOnes); }
  faceBand(out, ring, bandsAt, H, grid(), &plain);
  { TowerFace f; f.kind = FaceKind::bands; f.wall = HJ_TRIM; f.glass = HJ_BAND_GLASS; f.floor = 3.6; f.solid = 0.3; f.material = "concrete"; faceBand(out, ring, bandsAt, H, f, &arc); }
  for (double y = 6.6 + 4 * 3.6; y < bandsAt - 1; y += 4 * 3.6) band(out, ring, y - 0.1, y + 0.15, 0.12, HJ_TRIM);
  band(out, ring, bandsAt - 0.3, bandsAt, 0.25, HJ_TRIM);
  band(out, ring, H, H + 0.6, 0.7, HJ_TRIM);
  faceBand(out, ring, H + 0.6, H + 1.5, tface(FaceKind::blank, HJ_WALL, "concrete"));
  capPolygon(out, ring, H + 1.5, Rgb{0.6, 0.6, 0.6}, TConc());
  const Ring core = offsetRing(ring0, -10);
  if (std::fabs((area2)(core)) > 100 && (area2)(core) > 0) {
    double cx = 0, cz = 0;
    for (const P2& p : core) { cx += p.x; cz += p.z; }
    cx /= core.size(); cz /= core.size();
    Edge e = edgeOf(ring0, S.i);
    e.a = {cx - e.tx * 12, cz - e.tz * 12};
    e.L = 24;
    const Wall w(out, e);
    w.slab(0, 24, H + 1.5, H + 4.2, -5, 2, Rgb{0.8, 0.8, 0.79}, TMetal());
    for (const double u : {3.0, 21.0}) { const P2 p = w.pt(u, 0); prism(out, p.x, p.z, H + 4.2, H + 9, 0.08, 6, Rgb{0.6, 0.6, 0.6}, TMetal(), 0.04); }
  }
}

inline const Rgb PUC_STONE{0.8, 0.76, 0.7}, PUC_TRIM{0.84, 0.8, 0.74}, PUC_GLASS{0.24, 0.41, 0.54}, PUC_CURTAIN{0.28, 0.42, 0.5}, PUC_DARK{0.24, 0.25, 0.27};

// :738
inline void sfpucHq(MeshBuilder& out, const Fit& fit) {
  const Ring ring = walls(fit);
  const int n = (int)ring.size();
  const double H = 53;
  const auto longs = longEdges(ring, 20);
  Edge F = longs[0];
  {
    bool have = false;
    for (const Edge& e : longs) {
      if (!(e.L > longs[0].L * 0.8)) continue;
      if (!have || e.nz < F.nz) { F = e; have = true; }
    }
  }
  std::vector<Edge> all;
  for (int i = 0; i < n; i++) all.push_back(edgeOf(ring, i));
  const Edge westEnd = all[(F.i + 1) % n];
  const double base = 12.6;
  auto stone = [&](double pitch = 2.3, double floor = 3.7, double solid = 0.42) { return pface(PUC_STONE, PUC_GLASS, pitch, floor, solid, "granite"); };
  std::vector<int> others;
  for (const Edge& e : all) if (e.i != westEnd.i && e.i != F.i) others.push_back(e.i);
  faceBand(out, ring, 0, base, stone(6.9, 4.2, 0.22), &others);
  faceBand(out, ring, base, H, stone(), &others);
  { const std::vector<int> we{westEnd.i}; faceBand(out, ring, 0, H, tface(FaceKind::blank, Rgb{0.58, 0.59, 0.6}, "concrete"), &we); }
  const double glassW = jsMin(18, F.L * 0.3);
  const Wall w(out, F);
  auto sub = [&](double u0, double u1) { return Ring{w.pt(u0, 0), w.pt(u1, 0)}; };
  faceBand(out, sub(0, F.L - glassW), base, H, stone());
  faceBand(out, sub(0, F.L - glassW), 0, base, stone(6.9, 4.2, 0.22));
  faceBand(out, sub(F.L - glassW, F.L), base, H, cface(PUC_DARK, PUC_CURTAIN, 1.5, 3.7, "glass"));
  faceBand(out, sub(F.L - glassW, F.L), 0, base, cface(PUC_DARK, Rgb{0.2, 0.26, 0.3}, 3, 4.2, "glass"));
  band(out, ring, H, H + 0.8, 0.3, PUC_TRIM);
  capPolygon(out, ring, H + 0.8, Rgb{0.5, 0.5, 0.5}, TConc());
  const double sy = base + 0.6;
  const double s0 = 1.0, s1 = F.L - glassW - 0.6;
  const V3 A = w.P(s0, sy, 0.1), B = w.P(s1, sy, 0.1), C = w.P(s1, sy - 1.5, 3.2), D = w.P(s0, sy - 1.5, 3.2);
  out.quad({{D, C, B, A}}, {F.nx * 0.4, 0.9, F.nz * 0.4}, UVQ, Rgb{0.3, 0.31, 0.33}, TMetal());
  out.quad({{A, B, C, D}}, {-F.nx * 0.4, -0.9, -F.nz * 0.4}, UVQ, Rgb{0.22, 0.23, 0.25}, TMetal());
  for (double u = s0 + 1; u < s1; u += 7) {
    const P2 p = w.pt(u, 0.1), q = w.pt(u, 3.0);
    beam(out, V3{p.x, sy + 1.6, p.z}, V3{q.x, sy - 1.4, q.z}, 0.06, Rgb{0.7, 0.71, 0.72});
  }
  for (double u = 0; u <= F.L - glassW + 0.1; u += (F.L - glassW) / jsRound((F.L - glassW) / 6.9)) w.slab(u - 0.5, u + 0.5, 0, base, 0, 0.35, PUC_STONE);
  w.slab(3, 9, 4.0, 4.3, 0, 2.8, Rgb{0.88, 0.88, 0.86}, TMetal());
  const double mu = F.L - 1.2;
  const double mo = 4.2;
  w.slab(mu - 0.35, mu + 0.35, 0, H + 7, mo - 0.6, mo + 0.6, Rgb{0.74, 0.75, 0.76}, TMetal());
  for (double y = base + 3.7; y < H; y += 3.7) {
    w.slab(F.L - 6.5, mu, y - 0.12, y + 0.12, 0, mo, Rgb{0.85, 0.86, 0.86}, TMetal());
    w.face(F.L - 6.3, mu - 0.4, y - 3.4, y - 0.15, mo - 0.2, Rgb{0.42, 0.56, 0.62}, TGlass());
  }
  const Ring core = offsetRing(ring, -5);
  faceBand(out, core, H + 0.8, H + 4.0, cface(PUC_DARK, Rgb{0.3, 0.38, 0.44}, 2, 3.2, "glass"));
  capPolygon(out, core, H + 4.0, Rgb{0.42, 0.43, 0.45}, TMetal());
  const Ring pv = offsetRing(ring, -3);
  capPolygon(out, pv, H + 4.6, Rgb{0.13, 0.15, 0.2}, TGlass());
  { Ring pr = pv; std::reverse(pr.begin(), pr.end()); capPolygon(out, pr, H + 4.45, Rgb{0.3, 0.3, 0.3}, TMetal()); }
  for (const P2& p : pv) prism(out, p.x, p.z, H + 0.8, H + 4.45, 0.12, 6, Rgb{0.6, 0.6, 0.6}, TMetal());
}

}  // namespace state_ts

inline bool hasState(const std::string& k) { return k == "earlWarrenBuilding" || k == "hiramJohnsonBuilding" || k == "stateOfCaliforniaBuilding" || k == "sfCivicCenterCourthouse_108389188" || k == "sfpucHq"; }
inline bool buildState(const std::string& k, MeshBuilder& out, const Fit& fit) {
  if (k == "earlWarrenBuilding") { state_ts::earlWarrenBuilding(out, fit); return true; }
  if (k == "hiramJohnsonBuilding") { state_ts::hiramJohnsonBuilding(out, fit); return true; }
  if (k == "stateOfCaliforniaBuilding") { state_ts::stateOfCaliforniaBuilding(out, fit); return true; }
  if (k == "sfCivicCenterCourthouse_108389188") { state_ts::sfCivicCenterCourthouse_108389188(out, fit); return true; }
  if (k == "sfpucHq") { state_ts::sfpucHq(out, fit); return true; }
  return false;
}

}  // namespace lmt9
}  // namespace geo
