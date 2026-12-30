// snap/hole_lines.hpp — what the game puts inside the holes of a city (geo/surfaces/holes.hpp): every part, plant and list entry of the
// tiles over a ring, how deep the landmarks go there, and whether the trace grid is open.
#pragma once
#include <cstdio>
#include <map>
#include <string>
#include "../../geo/surfaces/hole_cut.hpp"

namespace snap {

struct InHole {
  const geo::surfaces::Surface& s;
  double rim;                                  // the ground's height at the middle
  static constexpr double SKIN = 0.12;         // m inside the ring that counts: the cut stands .04 outside it
  struct Seen { long n = 0; double lo = 1e9, hi = -1e9, x = 0, z = 0; };
  std::map<std::string, Seen> seen;

  bool in(double x, double z) const {
    double y;
    for (double dx : {-SKIN, SKIN}) for (double dz : {-SKIN, SKIN}) if (!s.covers(x + dx, z + dz, y)) return false;
    return true;
  }
  void at(const std::string& what, double x, double y, double z) {
    if (!in(x, z)) return;
    Seen& q = seen[what]; q.n++; q.lo = std::min(q.lo, y); q.hi = std::max(q.hi, y); q.x += x; q.z += z;
  }
  /** a mesh by the middles of its triangles; an instanced one by its places */
  void part(const std::string& kind, const gp::Part& p) {
    const std::string name = kind + p.name + "|" + p.mat;
    const float* P = (const float*)p.d.P.ptr();
    for (int64_t i = 0; i + 2 < p.d.I.size(); i += 3) {
      double c[3] = {0, 0, 0};
      for (int k = 0; k < 3; k++) for (int a = 0; a < 3; a++) c[a] += P[(size_t)p.d.I.ptr()[i + k] * 3 + a] / 3.0;
      at(name, c[0], c[1], c[2]);
    }
    if (!p.mm.is_valid()) return;
    const int stride = p.mm->stride();
    for (int i = 0; i < p.mm->count; i++) { const float* m = p.mm->buf.ptr() + (size_t)i * stride; at(name + "|placed", m[3], m[7], m[11]); }
  }
  void tile(const TileOut& o) {
    const gp::TileGround& g = o.extra;
    for (const gp::Part& p : g.parts) part("", p);
    for (const MeshData& d : o.meshes) {
      const float* P = (const float*)d.P.ptr();
      for (int64_t i = 0; i < d.P.size(); i++) at("house:" + d.style, P[i * 3], P[i * 3 + 1], P[i * 3 + 2]);
    }
    for (const vp::Group& v : o.veg.groups)
      for (int i = 0; i < v.n; i++) { const float* m = v.buf.ptr() + (size_t)i * 12; at("veg:" + v.name, v.ox + m[3], m[7], v.oz + m[11]); }
    for (const auto& q : o.stalls) at("list:parked-cars", q.x, rim, q.z);
    for (const auto& q : o.twos) at("list:two-wheelers", q.x, rim, q.z);
    for (const auto& q : g.seats) at("list:cafe-seats", q.x, q.y, q.z);
    for (const auto& q : g.benches) at("list:benches", q.x, rim, q.z);
    for (const auto& q : g.posts) at("list:posts", q[0], rim, q[1]);
    for (const auto& q : g.entSpots) at("list:entertainers", q.x, q.y, q.z);
    for (const auto& [n, q] : g.boulders) at("list:boulders", q.x, q.y, q.z);
  }
  void print() const {
    for (const auto& [k, q] : seen) std::printf("  %-60s %6ld  %.2f .. %.2f (rim %+.2f) about %.1f,%.1f\n", k.c_str(), q.n, q.lo, q.hi, q.hi - rim, q.x / q.n, q.z / q.n);
  }
};

/** the trace grid over a hole: how much of it is open, and what stands in it */
inline void gridLines(geo::trace::TraceGrid& g, const InHole& h) {
  for (int i = 0; i < 20000 && !(g.idle() && i > 50); i++) g.update(h.s.x, h.s.z, 50);
  long n = 0, open = 0, coarse = 0, roofed = 0, filled = 0; double lo = 1e9, hi = -1e9;
  for (double x = h.s.x0; x <= h.s.x1; x += .5) for (double z = h.s.z0; z <= h.s.z1; z += .5) {
    if (!h.in(x, z)) continue;
    const auto c = g.at(x, z);
    n++; coarse += !c.fine; open += c.ground < h.rim - 2; lo = std::min(lo, c.ground); hi = std::max(hi, c.ground);
    roofed += c.deckTop > h.rim - 1; filled += c.solid > h.rim - 1;
  }
  std::printf("  trace grid: %ld cells (%ld coarse), ground open in %ld (%.2f .. %.2f), a solid up to the rim in %ld, a deck over it in %ld\n", n, coarse, open, lo, hi, filled, roofed);
}

}  // namespace snap
