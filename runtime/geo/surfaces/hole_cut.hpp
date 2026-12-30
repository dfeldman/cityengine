// surfaces/hole_cut.hpp — holes in the drawn ground. Every layer of the ground loses what lies inside a hole's ring, with a clean edge along
// it; from that edge a wall goes down to the floor, and the floor itself is laid by the tile that holds each part of it, so nobody sees
// under the city. The ring is cut in triangles, and each triangle of the ground has them taken away one by one: exact for any ring.
// Run last (ground_conform.hpp), after the lids of backing.hpp, which would close a small hole again.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include "tune.hpp"
#include "holes.hpp"

namespace geo {
namespace holecut {
TUNE(double, OUT, 0.04);        // m outside the ring that ground and wall stand: a landmark's own wall on the ring lies before them
TUNE(double, LEAST, 1e-6);      // m2: smaller pieces are dropped
TUNE(double, DEEPER, 0.05);     // m the wall goes under the floor

using P2d = std::array<double, 2>;
struct Side { P2d a, b; bool rim; };                       // the inside is on its left; rim: a side of the ring, not a cut across it
struct Piece { std::array<Side, 3> s; double x0, z0, x1, z1; };
struct Cut { std::vector<Piece> pieces; std::vector<P2d> ring; std::shared_ptr<const surfaces::Surface> of; double x0, z0, x1, z1; };

inline double cross(const P2d& a, const P2d& b, const P2d& c) { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); }

/** the ring, counter-clockwise and moved out by OUT (corners by at most three times that) */
inline std::vector<P2d> ringOf(const surfaces::Surface& s, const std::vector<float>& r, double out) {
  std::vector<P2d> p; double area = 0;
  for (size_t i = 0; i + 1 < r.size(); i += 2) {
    const P2d q{s.x + r[i], s.z + r[i + 1]};
    if (p.empty() || std::hypot(q[0] - p.back()[0], q[1] - p.back()[1]) > 1e-3) p.push_back(q);
  }
  while (p.size() > 1 && std::hypot(p[0][0] - p.back()[0], p[0][1] - p.back()[1]) <= 1e-3) p.pop_back();
  const size_t n = p.size(); if (n < 3) return {};
  for (size_t i = 0, j = n - 1; i < n; j = i++) area += p[j][0] * p[i][1] - p[i][0] * p[j][1];
  if (area < 0) std::reverse(p.begin(), p.end());
  std::vector<P2d> q(n);
  for (size_t i = 0; i < n; i++) {
    const P2d &a = p[(i + n - 1) % n], &b = p[i], &c = p[(i + 1) % n];
    const double l = std::hypot(b[0] - a[0], b[1] - a[1]), m = std::hypot(c[0] - b[0], c[1] - b[1]);
    const double ux = (b[1] - a[1]) / l, uz = -(b[0] - a[0]) / l, vx = (c[1] - b[1]) / m, vz = -(c[0] - b[0]) / m;
    const double k = out / std::max(1. / 3, 1 + ux * vx + uz * vz);
    q[i] = {b[0] + (ux + vx) * k, b[1] + (uz + vz) * k};
  }
  return q;
}

/** a ring in triangles (ears) */
inline std::vector<Piece> piecesOf(const std::vector<P2d>& ring) {
  std::vector<Piece> out; std::vector<size_t> left; for (size_t i = 0; i < ring.size(); i++) left.push_back(i);
  const size_t N = ring.size(); const auto rim = [&](size_t a, size_t b) { return (a + 1) % N == b; };
  while (left.size() >= 3) {
    const size_t n = left.size(); size_t ear = n;
    for (size_t i = 0; i < n && ear == n; i++) {
      const P2d &a = ring[left[(i + n - 1) % n]], &b = ring[left[i]], &c = ring[left[(i + 1) % n]];
      if (cross(a, b, c) <= 1e-9) continue;
      bool clear = true;
      for (size_t k = 0; k < n && clear; k++) {
        if (k == i || k == (i + 1) % n || k == (i + n - 1) % n) continue;
        const P2d& p = ring[left[k]]; clear = !(cross(a, b, p) >= 0 && cross(b, c, p) >= 0 && cross(c, a, p) >= 0);
      }
      if (clear) ear = i;
    }
    if (ear == n) break;   // (a ring that crosses itself: the rest stays shut)
    const size_t ia = left[(ear + n - 1) % n], ib = left[ear], ic = left[(ear + 1) % n]; const P2d &a = ring[ia], &b = ring[ib], &c = ring[ic];
    Piece p; p.s = {Side{a, b, rim(ia, ib)}, Side{b, c, rim(ib, ic)}, Side{c, a, rim(ic, ia)}};
    p.x0 = std::min({a[0], b[0], c[0]}); p.x1 = std::max({a[0], b[0], c[0]}); p.z0 = std::min({a[1], b[1], c[1]}); p.z1 = std::max({a[1], b[1], c[1]});
    out.push_back(p); left.erase(left.begin() + (long)ear);
  }
  return out;
}

inline std::vector<Cut> cutsIn(const surfaces::Holes& h, double x0, double z0, double x1, double z1) {
  std::vector<Cut> out;
  for (const auto& s : h.in(x0, z0, x1, z1)) for (const auto& r : s->rings) {
    Cut c; c.of = s; c.ring = ringOf(*s, r, OUT); c.pieces = piecesOf(c.ring); if (c.pieces.empty()) continue;
    c.x0 = c.z0 = 1e18; c.x1 = c.z1 = -1e18;
    for (const auto& p : c.pieces) { c.x0 = std::min(c.x0, p.x0); c.x1 = std::max(c.x1, p.x1); c.z0 = std::min(c.z0, p.z0); c.z1 = std::max(c.z1, p.z1); }
    out.push_back(std::move(c));
  }
  return out;
}

/** this place is over one of them: nothing is put there */
inline bool over(const std::vector<Cut>& cuts, double x, double z) {
  double floor;
  for (const Cut& c : cuts) if (c.of->covers(x, z, floor)) return true;
  return false;
}
/** drops the triangles whose middle lies over a hole (walls and loose things, which are not laid on the ground) */
inline void drop(MeshBuilder& b, const std::vector<Cut>& cuts) {
  if (cuts.empty()) return;
  size_t to = 0;
  for (size_t i = 0; i + 2 < b.indices.size(); i += 3) {
    double x = 0, z = 0;
    for (int k = 0; k < 3; k++) x += b.positions[b.indices[i + k] * 3] / 3, z += b.positions[b.indices[i + k] * 3 + 2] / 3;
    if (over(cuts, x, z)) continue;
    for (int k = 0; k < 3; k++) b.indices[to++] = b.indices[i + k];
  }
  b.indices.resize(to);
}

struct Rim { std::array<double, 3> a, b; double fa, fb; };     // an edge the cut left, the hole on its left; fa, fb: the floor under its ends

/** takes the holes out of a mesh; rims: the edges made. @return the triangles that were cut or dropped */
template <class Mesh> size_t mesh(Mesh& m, const std::vector<Cut>& cuts, std::vector<Rim>* rims) {
  const size_t nv = m.positions.size() / 3; std::vector<uint32_t> out; size_t cut = 0;
  const bool nor = m.normals.size() == nv * 3, uv = m.uvs.size() == nv * 2, col = m.colors.size() == nv * 4, uv2 = m.uvs2.size() == nv * 2 && nv;
  const auto X = [&](uint32_t v) { return P2d{m.positions[v * 3], m.positions[v * 3 + 2]}; };
  const auto between = [&](uint32_t a, uint32_t b, double t) {
    const uint32_t n = (uint32_t)(m.positions.size() / 3);
    const auto mix = [&](std::vector<double>& v, size_t k) { for (size_t i = 0; i < k; i++) { const double q = v[a * k + i] + (v[b * k + i] - v[a * k + i]) * t; v.push_back(q); } };
    mix(m.positions, 3); if (nor) mix(m.normals, 3); if (uv) mix(m.uvs, 2); if (col) mix(m.colors, 4); if (uv2) mix(m.uvs2, 2);
    return n;
  };
  using Poly = std::vector<uint32_t>;
  const auto size = [&](const Poly& p) { double a = 0; for (size_t i = 1; i + 1 < p.size(); i++) a += cross(X(p[0]), X(p[i]), X(p[i + 1])); return std::fabs(a) / 2; };
  for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
    const Poly tri{(uint32_t)m.indices[i], (uint32_t)m.indices[i + 1], (uint32_t)m.indices[i + 2]};
    const P2d a = X(tri[0]), b = X(tri[1]), c = X(tri[2]);
    const double x0 = std::min({a[0], b[0], c[0]}), x1 = std::max({a[0], b[0], c[0]}), z0 = std::min({a[1], b[1], c[1]}), z1 = std::max({a[1], b[1], c[1]});
    std::vector<Poly> parts{tri}; bool any = false;
    for (const Cut& C : cuts) {
      if (x0 >= C.x1 || x1 <= C.x0 || z0 >= C.z1 || z1 <= C.z0) continue;
      for (const Piece& P : C.pieces) {
        if (x0 >= P.x1 || x1 <= P.x0 || z0 >= P.z1 || z1 <= P.z0) continue;
        std::vector<Poly> next;
        for (const Poly& whole : parts) {
          Poly in = whole; std::vector<Poly> outside;
          for (const Side& s : P.s) {
            Poly l, r; const size_t n = in.size(); const double L = std::hypot(s.b[0] - s.a[0], s.b[1] - s.a[1]);
            for (size_t k = 0; k < n; k++) {
              const uint32_t u = in[k], v = in[(k + 1) % n]; double du = cross(s.a, s.b, X(u)) / L, dv = cross(s.a, s.b, X(v)) / L;
              if (std::fabs(du) < 1e-7) du = 0; if (std::fabs(dv) < 1e-7) dv = 0;
              if (du >= 0) l.push_back(u); if (du <= 0) r.push_back(u);
              if (du * dv < 0) { const uint32_t w = between(u, v, du / (du - dv)); l.push_back(w); r.push_back(w); }
            }
            if (r.size() >= 3 && size(r) > LEAST) outside.push_back(std::move(r));
            in = std::move(l); if (in.size() < 3 || size(in) <= LEAST) { in.clear(); break; }
          }
          if (in.empty()) { next.push_back(whole); continue; }
          any = true; for (auto& q : outside) next.push_back(std::move(q));
          if (!rims) continue;
          for (size_t k = 0; k < in.size(); k++) {      // what was taken out ends at the rim here: there the wall stands
            const uint32_t u = in[k], v = in[(k + 1) % in.size()];
            for (const Side& s : P.s) {
              if (!s.rim) continue; const double L = std::hypot(s.b[0] - s.a[0], s.b[1] - s.a[1]);
              if (std::fabs(cross(s.a, s.b, X(u))) > 1e-5 * L || std::fabs(cross(s.a, s.b, X(v))) > 1e-5 * L) continue;
              const auto p = [&](uint32_t q) { return std::array<double, 3>{m.positions[q * 3], m.positions[q * 3 + 1], m.positions[q * 3 + 2]}; };
              Rim e{p(u), p(v), 0, 0}; if (std::hypot(e.b[0] - e.a[0], e.b[2] - e.a[2]) < 1e-6) continue;
              if ((e.b[0] - e.a[0]) * (s.b[0] - s.a[0]) + (e.b[2] - e.a[2]) * (s.b[1] - s.a[1]) < 0) std::swap(e.a, e.b);
              e.fa = C.of->plane(e.a[0], e.a[2]); e.fb = C.of->plane(e.b[0], e.b[2]); rims->push_back(e);
            }
          }
        }
        parts = std::move(next);
      }
    }
    if (!any) { out.insert(out.end(), tri.begin(), tri.end()); continue; }
    cut++; for (const Poly& p : parts) for (size_t k = 1; k + 1 < p.size(); k++) out.insert(out.end(), {p[0], p[k], p[k + 1]});
  }
  if (cut) m.indices.assign(out.begin(), out.end());
  return cut;
}

/** the wall under a cut edge, seen from within the hole */
template <class Mesh> void walls(Mesh& w, const std::vector<Rim>& rims, const std::array<double, 3>& tint, double kind) {
  for (const Rim& e : rims) {
    const double dx = e.b[0] - e.a[0], dz = e.b[2] - e.a[2], L = std::hypot(dx, dz), nx = -dz / L, nz = dx / L;
    const double fa = std::min(e.fa - DEEPER, e.a[1]), fb = std::min(e.fb - DEEPER, e.b[1]);
    const double ua = e.a[0] * dx / L + e.a[2] * dz / L, ub = ua + L;     // (metres along the wall: neighbours fit together)
    w.quad({{{e.a[0], fa, e.a[2]}, {e.b[0], fb, e.b[2]}, {e.b[0], e.b[1], e.b[2]}, {e.a[0], e.a[1], e.a[2]}}}, {nx, 0, nz},
           {{{ua, fa}, {ub, fb}, {ub, e.b[1]}, {ua, e.a[1]}}}, tint, kind);
  }
}

/** the floor of a hole inside the box of one tile */
template <class Mesh> void floors(Mesh& f, const std::vector<Cut>& cuts, double x0, double z0, double x1, double z1, const std::array<double, 3>& tint, double kind) {
  for (const Cut& c : cuts) for (const Piece& p : c.pieces) {
    std::vector<P2d> q{p.s[0].a, p.s[1].a, p.s[2].a};
    for (int side = 0; side < 4; side++) {
      std::vector<P2d> r; const int k = side & 1; const double at = side == 0 ? x0 : side == 1 ? z0 : side == 2 ? x1 : z1, way = side < 2 ? 1 : -1;
      for (size_t i = 0; i < q.size(); i++) {
        const P2d &a = q[i], &b = q[(i + 1) % q.size()]; const double da = (a[k] - at) * way, db = (b[k] - at) * way;
        if (da >= 0) r.push_back(a);
        if (da * db < 0) { const double t = da / (da - db); r.push_back({a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t}); }
      }
      q = std::move(r);
    }
    for (size_t i = 1; i + 1 < q.size(); i++) {
      const auto v = [&](const P2d& a) { return std::array<double, 3>{a[0], c.of->plane(a[0], a[1]), a[1]}; };
      f.quad({{v(q[0]), v(q[i]), v(q[i + 1]), v(q[i + 1])}}, {0, 1, 0}, {{q[0], q[i], q[i + 1], q[i + 1]}}, tint, kind);
    }
  }
}
}  // namespace holecut
}  // namespace geo
