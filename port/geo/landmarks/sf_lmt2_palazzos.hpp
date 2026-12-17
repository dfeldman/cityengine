// lmT2: sf/civic/palazzos.ts (newConservatoryTheatre, californiaHall, tharpSchool). Line-by-line; `// palazzos.ts:N` tags.
#pragma once
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include "sf_lmt2_common.hpp"

namespace geo {
namespace lmt2 {
namespace palazzos_ts {

struct Edge { P2 a, b; double tx, tz, nx, nz, L; };  // palazzos.ts:8
inline double T_stucco() { return surfaceTag("stucco"); }
inline double T_ashlar() { return surfaceTag("ashlar"); }
inline double T_brick() { return surfaceTag("brick"); }
inline double T_granite() { return surfaceTag("granite"); }
inline double T_concrete() { return surfaceTag("concrete"); }
inline double T_metal() { return surfaceTag("metal"); }
inline double T_tile() { return surfaceTag("tile"); }
inline double T_glass() { return surfaceTag("glass"); }

// palazzos.ts:35
inline Edge edgeOf(const Ring& ring, int i) {
  const int n = (int)ring.size();
  const P2 a = ring[((i % n) + n) % n];
  const P2 b = ring[(((i + 1) % n) + n) % n];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return Edge{a, b, tx, tz, tz, -tx, L};
}
// palazzos.ts:44
inline double area2(const Ring& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2 a = r[i]; const P2 b = r[(i + 1) % r.size()]; s += a.x * b.z - b.x * a.z; }
  return s;
}
// palazzos.ts:50
inline Ring rawRing(const Fit& fit) {
  Ring r;
  if (fit.ring && fit.ring->size() >= 3) r = *fit.ring;
  else r = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  if ((area2)(r) >= 0) return r;
  std::reverse(r.begin(), r.end());
  return r;
}
// palazzos.ts:56
inline Ring wallRing(const Ring& raw) {
  Ring r = simplifyRing(raw, 1.5, 0.06);
  if ((area2)(r) >= 0) return r;
  std::reverse(r.begin(), r.end());
  return r;
}
// palazzos.ts:62
inline int matchEdge(const Ring& ring, const Edge& e) {
  int best = 0;
  double score = INFINITY;
  const P2 m = {(e.a.x + e.b.x) / 2, (e.a.z + e.b.z) / 2};
  for (size_t j = 0; j < ring.size(); j++) {
    const Edge f = edgeOf(ring, (int)j);
    const double off = std::fabs((m.x - f.a.x) * f.nx + (m.z - f.a.z) * f.nz);
    const double s = off + (1 - (e.nx * f.nx + e.nz * f.nz)) * 40;
    if (s < score) { score = s; best = (int)j; }
  }
  return best;
}
// palazzos.ts:74
inline int towardMinusZ(const Ring& ring) {
  int best = 0;
  double score = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const Edge e = edgeOf(ring, (int)i);
    const double s = e.nz - e.L * 0.002;
    if (s < score) { score = s; best = (int)i; }
  }
  return best;
}
inline V3 P3(const Edge& e, double u, double o, double y) { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; }  // :85
inline const std::array<V2, 4> QUV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};
inline void quad(MeshBuilder& out, const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag) { out.quad(p, n, QUV, c, tag); }  // :87

// palazzos.ts:90
inline void slab(MeshBuilder& out, const Edge& e, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag, bool under = false) {
  quad(out, {{P3(e, u0, o1, y0), P3(e, u1, o1, y0), P3(e, u1, o1, y1), P3(e, u0, o1, y1)}}, {e.nx, 0, e.nz}, c, tag);
  quad(out, {{P3(e, u0, o0, y1), P3(e, u0, o1, y1), P3(e, u1, o1, y1), P3(e, u1, o0, y1)}}, {0, 1, 0}, c, tag);
  quad(out, {{P3(e, u0, o0, y0), P3(e, u0, o1, y0), P3(e, u0, o1, y1), P3(e, u0, o0, y1)}}, {-e.tx, 0, -e.tz}, c, tag);
  quad(out, {{P3(e, u1, o1, y0), P3(e, u1, o0, y0), P3(e, u1, o0, y1), P3(e, u1, o1, y1)}}, {e.tx, 0, e.tz}, c, tag);
  if (under) quad(out, {{P3(e, u0, o1, y0), P3(e, u0, o0, y0), P3(e, u1, o0, y0), P3(e, u1, o1, y0)}}, {0, -1, 0}, c, tag);
}
// palazzos.ts:98
inline void panel(MeshBuilder& out, const Edge& e, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag) {
  quad(out, {{P3(e, u0, o, y0), P3(e, u1, o, y0), P3(e, u1, o, y1), P3(e, u0, o, y1)}}, {e.nx, 0, e.nz}, c, tag);
}
// palazzos.ts:102
inline void course(MeshBuilder& out, const Edge& e, double y0, double y1, double o, const Rgb& c, double tag, bool under = false) {
  slab(out, e, -o, e.L + o, 0, o, y0, y1, c, tag, under);
}
// palazzos.ts:106
inline void archOpening(MeshBuilder& out, const Edge& e, double uc, double w, double y0, double spring, double o, const Rgb& c, double tag = 0, int seg = 6) {
  const double r = w / 2;
  panel(out, e, uc - r, uc + r, o, y0, spring, c, tag);
  for (int k = 0; k < seg; k++) {
    const double a0 = M_PI * ((double)k / seg);
    const double a1 = M_PI * ((double)(k + 1) / seg);
    const double u0 = uc - r * jsCos(a0);
    const double u1 = uc - r * jsCos(a1);
    quad(out, {{P3(e, u0, o, spring), P3(e, u1, o, spring), P3(e, u1, o, spring + r * jsSin(a1)), P3(e, u0, o, spring + r * jsSin(a0))}}, {e.nx, 0, e.nz}, c, tag);
  }
}
// palazzos.ts:118
inline void archivolt(MeshBuilder& out, const Edge& e, double uc, double r0, double r1, double spring, double o, const Rgb& c, double tag, int seg = 6) {
  for (int k = 0; k < seg; k++) {
    const double a0 = M_PI * ((double)k / seg);
    const double a1 = M_PI * ((double)(k + 1) / seg);
    auto p = [&](double r, double a) -> V3 { return P3(e, uc - r * jsCos(a), o, spring + r * jsSin(a)); };
    quad(out, {{p(r0, a0), p(r1, a0), p(r1, a1), p(r0, a1)}}, {e.nx, 0, e.nz}, c, tag);
  }
}
// palazzos.ts:127
inline void gableFace(MeshBuilder& out, const Edge& e, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag) {
  const double um = (u0 + u1) / 2;
  quad(out, {{P3(e, u0, o, y0), P3(e, u1, o, y0), P3(e, um, o, y1), P3(e, um, o, y1)}}, {e.nx, 0, e.nz}, c, tag);
}
// palazzos.ts:132
inline void gableRoof(MeshBuilder& out, const Edge& e, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag) {
  const double um = (u0 + u1) / 2;
  quad(out, {{P3(e, u0, o1, y0), P3(e, u0, o0, y0), P3(e, um, o0, y1), P3(e, um, o1, y1)}}, {-e.tx * 0.6, 0.8, -e.tz * 0.6}, c, tag);
  quad(out, {{P3(e, um, o1, y1), P3(e, um, o0, y1), P3(e, u1, o0, y0), P3(e, u1, o1, y0)}}, {e.tx * 0.6, 0.8, e.tz * 0.6}, c, tag);
}
// palazzos.ts:138
inline std::vector<double> bays(double L, double cp, double pitch) {
  const double span = L - 2 * cp;
  if (span < pitch * 0.7) return {L / 2};
  const double n = jsMax(1, jsRound(span / pitch));
  const double p = span / n;
  std::vector<double> r;
  for (int i = 0; i < n; i++) r.push_back(cp + p * (i + 0.5));
  return r;
}
// palazzos.ts:146
inline void walls(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, double tag) {
  for (size_t i = 0; i < ring.size(); i++) {
    const Edge e = edgeOf(ring, (int)i);
    panel(out, e, 0, e.L, 0, y0, y1, c, tag);
  }
}

inline const Rgb N_WALL = {0.89, 0.88, 0.84}, N_BASE = {0.85, 0.84, 0.8}, N_TRIM = {0.93, 0.92, 0.88}, N_GROOVE = {0.66, 0.65, 0.62};
inline const Rgb N_SHADE = {0.55, 0.55, 0.53}, N_CARVED = {0.78, 0.76, 0.7}, N_GLASS = {0.13, 0.15, 0.18}, N_PLINTH = {0.6, 0.6, 0.58}, N_ROOF = {0.52, 0.52, 0.5};

// palazzos.ts:177
inline void newConservatoryTheatre(MeshBuilder& out, const Fit& fit) {
  const Ring ring = wallRing(rawRing(fit));
  int main = -1;
  double best = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const Edge e = edgeOf(ring, (int)i);
    if (e.L < 22 || e.L > 48) continue;
    const double s = jsMin(edgeOf(ring, (int)i - 1).L, edgeOf(ring, (int)i + 1).L);
    if (s > best) { best = s; main = (int)i; }
  }
  if (main < 0 || best < 30) main = towardMinusZ(ring);

  const double baseTop = 12.3;
  const double roof = 35.2;
  const double spring = 8.4;
  walls(out, ring, 0, baseTop, N_BASE, T_ashlar());
  walls(out, ring, baseTop, roof, N_WALL, T_stucco());
  capPolygon(out, ring, roof, N_ROOF, T_concrete());

  for (size_t i = 0; i < ring.size(); i++) {
    const Edge e = edgeOf(ring, (int)i);
    const bool isMain = (int)i == main;
    const bool dressed = isMain || e.L >= 30;
    course(out, e, 0, 0.9, 0.1, N_PLINTH, T_granite());
    course(out, e, baseTop - 0.2, baseTop + 0.7, 0.32, N_TRIM, T_stucco(), true);
    course(out, e, 18.7, 19.0, 0.18, N_TRIM, T_stucco());
    if (e.L < 6) continue;
    const std::vector<double> cs = dressed ? bays(e.L, 3.4, 6.3) : bays(e.L, 2.5, 6.3);
    const int mid = (int)std::floor(cs.size() / 2.0);
    if (dressed) {
      for (double y = 1.6; y < baseTop - 0.6; y += 0.85) panel(out, e, 0, e.L, 0.015, y, y + 0.08, N_GROOVE, T_ashlar());
      std::vector<std::array<double, 2>> edges;
      double prev = 0;
      for (size_t k = 0; k < cs.size(); k++) {
        const double u = cs[k];
        const double w = (isMain && (int)k == mid && cs.size() % 2 == 1) ? 7.6 : 4.3;
        edges.push_back({prev, u - w / 2});
        prev = u + w / 2;
      }
      edges.push_back({prev, e.L});
      for (const auto& ed : edges) if (ed[1] - ed[0] > 0.3) slab(out, e, ed[0], ed[1], 0, 0.16, spring - 0.45, spring, N_TRIM, T_stucco());
    }
    for (size_t k = 0; k < cs.size(); k++) {
      const double u = cs[k];
      const bool entrance = isMain && (int)k == mid && cs.size() % 2 == 1;
      if (dressed && entrance) {
        const double w = 5.6;
        const double sp = 8.0;
        archOpening(out, e, u, w, 0.35, sp, 0.04, N_CARVED, T_ashlar(), 8);
        panel(out, e, u - 1.7, u + 1.7, 0.06, 0.35, 4.9, N_GLASS, T_glass());
        panel(out, e, u - 2.3, u + 2.3, 0.07, 5.0, 6.1, N_TRIM, T_stucco());
        panel(out, e, u - 2.3, u + 2.3, 0.06, 6.2, sp, N_GLASS, T_glass());
        archivolt(out, e, u, 2.8, 3.5, sp, 0.22, N_CARVED, T_ashlar(), 8);
        archivolt(out, e, u, 3.5, 3.75, sp, 0.3, N_TRIM, T_stucco(), 8);
        for (const double s : {-1.0, 1.0}) {
          slab(out, e, u + s * 2.8 - 0.4, u + s * 2.8 + 0.4, 0, 0.3, 0.35, sp, N_CARVED, T_ashlar());
          slab(out, e, u + s * 3.35 - 0.25, u + s * 3.35 + 0.25, 0, 0.2, 0.9, sp + 0.3, N_TRIM, T_stucco());
        }
        slab(out, e, u - 0.6, u + 0.6, 0, 0.45, sp + 2.7, sp + 3.9, N_CARVED, T_ashlar());
        for (int s = 0; s < 3; s++) slab(out, e, u - 3.2 + s * 0.3, u + 3.2 - s * 0.3, 0, 1.4 - s * 0.45, 0, 0.17 * (s + 1), N_PLINTH, T_granite());
        for (const double d : {-1.25, 0.0, 1.25}) panel(out, e, u + d - 0.42, u + d + 0.42, 0.05, 14.8, 16.2, N_GLASS, T_glass());
      } else if (dressed) {
        const double w = 4.2;
        archOpening(out, e, u, w, 0.35, spring, 0.04, N_GLASS, T_glass());
        panel(out, e, u - w / 2, u + w / 2, 0.06, 6.1, 6.3, N_BASE, T_stucco());
        archivolt(out, e, u, w / 2, w / 2 + 0.5, spring, 0.1, N_TRIM, T_stucco());
        slab(out, e, u - 0.32, u + 0.32, 0, 0.24, spring + w / 2 - 0.2, spring + w / 2 + 0.75, N_TRIM, T_stucco());
        panel(out, e, u - 1.85, u + 1.85, 0.03, 14.0, 17.1, N_TRIM, T_stucco());
        panel(out, e, u - 1.65, u + 1.65, 0.05, 14.2, 16.9, N_GLASS, T_glass());
        for (const double d : {-0.55, 0.55}) panel(out, e, u + d - 0.07, u + d + 0.07, 0.07, 14.2, 16.9, N_TRIM, T_stucco());
        slab(out, e, u - 1.95, u + 1.95, 0, 0.22, 13.75, 14.0, N_TRIM, T_stucco());
      } else {
        panel(out, e, u - 1.2, u + 1.2, 0.04, 3.0, 6.5, N_GLASS, T_glass());
        panel(out, e, u - 1.2, u + 1.2, 0.04, 14.2, 16.9, N_GLASS, T_glass());
        panel(out, e, u - 1.2, u + 1.2, 0.04, 19.6, 23.4, N_GLASS, T_glass());
        continue;
      }
      const double ww = 3.0;
      const double ws = 22.9;
      archOpening(out, e, u, ww, 19.3, ws, 0.05, N_GLASS, T_glass());
      panel(out, e, u - 0.07, u + 0.07, 0.07, 19.3, ws + 1.1, N_TRIM, T_stucco());
      panel(out, e, u - ww / 2, u + ww / 2, 0.07, ws - 0.12, ws, N_TRIM, T_stucco());
      archivolt(out, e, u, ww / 2, ww / 2 + 0.32, ws, 0.1, N_TRIM, T_stucco());
      slab(out, e, u - 1.85, u + 1.85, 0, 0.25, 19.0, 19.3, N_TRIM, T_stucco());
    }
    const double nAttic = jsMax(1, jsRound((e.L - 2) / 3.9));
    for (int k = 0; k < nAttic; k++) {
      const double u = 1 + ((e.L - 2) * (k + 0.5)) / nAttic;
      panel(out, e, u - 0.42, u + 0.42, 0.04, 26.9, 27.75, N_GLASS, T_glass());
    }
    course(out, e, 28.6, 28.95, 0.16, N_TRIM, T_stucco());
    panel(out, e, -0.02, e.L + 0.02, 0.02, 29.4, 32.5, N_SHADE, T_stucco());
    const double nb = jsMax(2, jsRound(e.L / 1.05));
    for (int k = 0; k <= nb; k++) {
      const double u = 0.3 + ((e.L - 0.6) * k) / nb;
      slab(out, e, u - 0.2, u + 0.2, 0, 0.45, 29.5, 31.0, N_WALL, T_stucco(), true);
      slab(out, e, u - 0.2, u + 0.2, 0, 1.15, 31.0, 32.5, N_WALL, T_stucco(), true);
    }
    slab(out, e, -1.3, e.L + 1.3, 0, 1.3, 32.5, 33.8, N_TRIM, T_stucco());
    quad(out, {{P3(e, -1.3, 1.3, 32.5), P3(e, -1.3, 0, 32.5), P3(e, e.L + 1.3, 0, 32.5), P3(e, e.L + 1.3, 1.3, 32.5)}}, {0, -1, 0}, N_SHADE, T_stucco());  // soffit :172
    course(out, e, 33.8, 34.4, 1.5, N_WALL, T_stucco(), true);
    course(out, e, roof - 0.15, roof + 0.05, 0.12, N_TRIM, T_stucco());
  }

  {
    const Edge e = edgeOf(ring, main);
    const Edge p = edgeOf(ring, main - 1);
    double dx = e.nx + p.nx;
    double dz = e.nz + p.nz;
    const double dl = jsOr1(jsHypot({dx, dz}));
    dx /= dl;
    dz /= dl;
    const double cx = e.a.x + dx * 0.9;
    const double cz = e.a.z + dz * 0.9;
    prism(out, cx, cz, 12.9, 14.4, 0.45, 8, N_CARVED, T_ashlar(), 1.15);
    prism(out, cx, cz, 14.4, 15.4, 1.05, 8, N_CARVED, T_ashlar(), 0.9);
    prism(out, cx, cz, 15.4, 19.6, 0.85, 8, N_CARVED, T_ashlar(), 0.6);
    prism(out, cx, cz, 19.6, 20.2, 0.5, 8, N_CARVED, T_ashlar(), 0.3);
    prism(out, cx, cz, 20.2, 21.0, 0.55, 8, N_TRIM, T_stucco(), 1.0);
  }
}

inline const Rgb C_BRICK = {0.6, 0.52, 0.42}, C_STONE = {0.8, 0.74, 0.62}, C_STONE_D = {0.68, 0.63, 0.53}, C_JOINT = {0.5, 0.47, 0.41};
inline const Rgb C_GLASS = {0.14, 0.15, 0.17}, C_IRON = {0.12, 0.14, 0.13}, C_ROOF = {0.36, 0.34, 0.33}, C_SHADE = {0.45, 0.42, 0.37};

// palazzos.ts:~330 californiaHall
inline void californiaHall(MeshBuilder& out, const Fit& fit) {
  const Ring raw = rawRing(fit);
  const Ring ring = wallRing(raw);
  int li = 0;
  for (size_t i = 1; i < raw.size(); i++) if (edgeOf(raw, (int)i).L > edgeOf(raw, li).L) li = (int)i;
  const Edge next = edgeOf(raw, li + 1);
  const int main = next.L > 25 ? matchEdge(ring, next) : towardMinusZ(ring);
  const int side = (main - 1 + (int)ring.size()) % (int)ring.size();

  const double ground = 5.8;
  const double eaves = 20.4;
  const double top = 22.0;
  walls(out, ring, 0, ground, C_STONE_D, T_ashlar());
  walls(out, ring, ground, top, C_BRICK, T_brick());

  {
    Ring inset;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 p = ring[i];
      const Edge e0 = edgeOf(ring, (int)i - 1);
      const Edge e1 = edgeOf(ring, (int)i);
      const double bx = e0.nx + e1.nx;
      const double bz = e0.nz + e1.nz;
      const double dot = jsMax(0.3, (bx * e1.nx + bz * e1.nz));
      inset.push_back({p.x - (bx / dot) * 2.8, p.z - (bz / dot) * 2.8});
    }
    for (size_t i = 0; i < ring.size(); i++) {
      const Edge e = edgeOf(ring, (int)i);
      const P2 a = ring[i];
      const P2 b = ring[(i + 1) % ring.size()];
      const P2 ia = inset[i];
      const P2 ib = inset[(i + 1) % ring.size()];
      quad(out, {{{a.x, top, a.z}, {b.x, top, b.z}, {ib.x, 25.2, ib.z}, {ia.x, 25.2, ia.z}}}, {e.nx * 0.75, 0.66, e.nz * 0.75}, C_ROOF, T_tile());
    }
    capPolygon(out, inset, 25.2, C_ROOF, T_tile());
  }

  for (size_t ii = 0; ii < ring.size(); ii++) {
    const int i = (int)ii;
    const Edge e = edgeOf(ring, i);
    const bool street = i == main || i == side;
    course(out, e, 0, 0.6, 0.12, C_SHADE, T_granite());
    course(out, e, ground - 0.1, ground + 0.55, 0.3, C_STONE, T_ashlar(), true);
    course(out, e, 9.75, 9.95, 0.1, C_STONE, T_ashlar());
    course(out, e, eaves - 0.6, eaves, 0.18, C_STONE, T_ashlar());
    course(out, e, eaves + 0.65, eaves + 1.05, 0.95, C_STONE, T_ashlar(), true);
    course(out, e, top - 0.2, top + 0.1, 0.2, C_STONE, T_ashlar());
    if (street) {
      const double nm = jsRound(e.L / 0.9);
      for (int k = 0; k <= nm; k++) {
        const double u = 0.2 + ((e.L - 0.4) * k) / nm;
        slab(out, e, u - 0.13, u + 0.13, 0, 0.75, eaves + 0.15, eaves + 0.65, C_STONE, T_ashlar(), true);
      }
      panel(out, e, -0.02, e.L + 0.02, 0.02, eaves, eaves + 0.65, C_SHADE, T_ashlar());
    }
    if (e.L < 6) continue;
    const std::vector<double> cs = bays(e.L, 2.6, 4.2);
    if (street) for (double y = 1.2; y < ground - 0.3; y += 0.75) panel(out, e, 0, e.L, 0.015, y, y + 0.07, C_JOINT, T_ashlar());
    const double gableC = e.L * 0.3;
    for (const double u : cs) {
      const bool underCanopy = i == main && std::fabs(u - gableC) < 6.2;
      const bool door = i == main && u < 5;
      if (door) {
        archOpening(out, e, u, 2.6, 0.6, 3.7, 0.04, C_GLASS, T_glass());
        archivolt(out, e, u, 1.3, 1.85, 3.7, 0.12, C_STONE, T_ashlar());
      } else if (underCanopy) {
        panel(out, e, u - 1.5, u + 1.5, 0.04, 0.6, 4.3, C_GLASS, T_glass());
      } else if (street) {
        panel(out, e, u - 0.95, u + 0.95, 0.04, 1.2, 4.6, C_GLASS, T_glass());
        slab(out, e, u - 1.2, u + 1.2, 0, 0.2, 4.6, 5.0, C_STONE, T_ashlar());
      }
      const double rows[4][3] = {{6.7, 2.4, 2}, {10.3, 2.3, 1}, {13.8, 2.2, 1}, {17.2, 2.0, 0}};
      for (const auto& rw : rows) {
        const double y0 = rw[0], h = rw[1], head = rw[2];
        if (!street) { panel(out, e, u - 0.8, u + 0.8, 0.04, y0, y0 + h, C_GLASS, T_glass()); continue; }
        panel(out, e, u - 1.2, u + 1.2, 0.03, y0 - 0.25, y0 + h + 0.2, C_STONE, T_ashlar());
        panel(out, e, u - 0.95, u + 0.95, 0.05, y0, y0 + h, C_GLASS, T_glass());
        panel(out, e, u - 0.06, u + 0.06, 0.07, y0, y0 + h, C_STONE, T_ashlar());
        slab(out, e, u - 1.25, u + 1.25, 0, 0.2, y0 - 0.35, y0 - 0.15, C_STONE, T_ashlar());
        if (head != 0) slab(out, e, u - 1.4, u + 1.4, 0, 0.18 + head * 0.08, y0 + h + 0.2, y0 + h + 0.2 + head * 0.25, C_STONE, T_ashlar(), true);
      }
    }
    if (!street) continue;
    const double ends[2] = {0, e.L};
    for (const double u : ends) {
      const double s = u == 0 ? 1 : -1;
      int k = 0;
      for (double y = ground + 0.55; y < eaves - 0.7; y += 0.8, k++) {
        const double w = k % 2 == 0 ? 1.1 : 0.65;
        slab(out, e, s > 0 ? 0 : e.L - w, s > 0 ? w : e.L, 0, 0.1, y, y + 0.7, C_STONE, T_ashlar());
      }
    }
    const std::vector<double> dormers = i == main ? std::vector<double>{e.L * 0.85} : std::vector<double>{e.L * 0.2, e.L * 0.5, e.L * 0.8};
    for (const double u : dormers) {
      slab(out, e, u - 1.25, u + 1.25, -3.2, -1.2, top, 24.4, C_STONE, T_ashlar());
      panel(out, e, u - 0.6, u + 0.6, -1.17, top + 0.3, 23.9, C_GLASS, T_glass());
      gableFace(out, e, u - 1.4, u + 1.4, -1.15, 24.4, 25.6, C_STONE, T_ashlar());
      gableRoof(out, e, u - 1.45, u + 1.45, -3.2, -1.1, 24.4, 25.65, C_ROOF, T_tile());
    }
  }

  {
    const Edge e = edgeOf(ring, main);
    const double c = e.L * 0.3;
    slab(out, e, c - 6, c + 6, 0, 3.4, 4.5, 4.75, C_IRON, T_metal(), true);
    slab(out, e, c - 6, c + 6, 3.25, 3.45, 3.75, 4.85, C_IRON, T_metal(), true);
    slab(out, e, c - 2.2, c + 2.2, 0, 0.7, 6.35, 6.55, C_STONE, T_ashlar(), true);
    panel(out, e, c - 2.2, c + 2.2, 0.68, 6.55, 7.4, C_IRON, T_metal());
    for (const double s : {-1.0, 1.0}) {
      int k = 0;
      for (double y = ground + 0.55; y < eaves - 0.7; y += 0.8, k++) {
        const double w = k % 2 == 0 ? 1.0 : 0.6;
        slab(out, e, c + s * 5.7 - w / 2, c + s * 5.7 + w / 2, 0, 0.12, y, y + 0.7, C_STONE, T_ashlar());
      }
    }
    const double tiers[3][3] = {{5.6, top, 24.6}, {3.8, 24.6, 26.9}, {2.1, 26.9, 28.7}};
    for (int t = 0; t < 3; t++) {
      const double hw = tiers[t][0], y0 = tiers[t][1], y1 = tiers[t][2];
      slab(out, e, c - hw, c + hw, -0.7, 0.05, y0, y1, C_BRICK, T_brick());
      slab(out, e, c - hw - 0.1, c + hw + 0.1, -0.75, 0.2, y1 - 0.25, y1, C_STONE, T_ashlar());
      panel(out, e, c - hw, c + hw, 0.07, y0, y0 + 0.3, C_STONE, T_ashlar());
      if (t > 0) {
        const double lo = tiers[t - 1][0];
        for (const double s : {-1.0, 1.0}) {
          const int seg = 3;
          for (int k = 0; k < seg; k++) {
            const double a0 = (M_PI / 2) * ((double)k / seg);
            const double a1 = (M_PI / 2) * ((double)(k + 1) / seg);
            const double r = lo - hw;
            auto p = [&](double a, double o) -> V3 { return P3(e, c + s * (hw + r * jsCos(a)), o, y0 + r * jsSin(a)); };
            quad(out, {{P3(e, c + s * hw, 0.05, y0), p(a0, 0.05), p(a1, 0.05), P3(e, c + s * hw, 0.05, y0)}}, {e.nx, 0, e.nz}, C_STONE, T_ashlar());
          }
          prism(out, P3(e, c + s * lo * 0.94, 0, 0)[0], P3(e, c + s * lo * 0.94, 0, 0)[2], y0, y0 + 1.3, 0.22, 4, C_STONE, T_ashlar(), 0.04);
        }
      }
      const double nw = 3 - t;
      for (int k = 0; k < nw; k++) {
        const double u = c + (k - (nw - 1) / 2) * (hw * 2 / jsMax(nw, 1.6)) * 0.85;
        if (t == 2) archOpening(out, e, u, 1.0, y0 + 0.4, y0 + 1.1, 0.07, C_GLASS, T_glass());
        else {
          panel(out, e, u - 0.75, u + 0.75, 0.06, y0 + 0.45, y1 - 0.55, C_STONE, T_ashlar());
          panel(out, e, u - 0.55, u + 0.55, 0.08, y0 + 0.6, y1 - 0.7, C_GLASS, T_glass());
        }
      }
    }
    gableFace(out, e, c - 2.4, c + 2.4, 0.2, 28.7, 30.0, C_STONE, T_ashlar());
    gableRoof(out, e, c - 2.4, c + 2.4, -0.75, 0.2, 28.7, 30.0, C_STONE, T_ashlar());
    const V3 f = P3(e, c, -0.2, 0);
    prism(out, f[0], f[2], 30.0, 31.0, 0.18, 4, C_STONE, T_ashlar(), 0.03);
    for (const double s : {-1.0, 1.0}) {
      const V3 q = P3(e, c + s * 5.6, -0.2, 0);
      prism(out, q[0], q[2], 24.6, 26.2, 0.24, 4, C_STONE, T_ashlar(), 0.04);
    }
  }
}

inline const Rgb H_BRICK = {0.8, 0.66, 0.43}, H_BRICK_D = {0.68, 0.55, 0.36}, H_STONE = {0.82, 0.76, 0.62}, H_SHADE = {0.5, 0.44, 0.34};
inline const Rgb H_GLASS = {0.15, 0.15, 0.16}, H_BOARD = {0.3, 0.25, 0.2}, H_ROOF = {0.45, 0.44, 0.42};

// palazzos.ts:~440 tharpSchool
inline void tharpSchool(MeshBuilder& out, const Fit& fit) {
  const Ring raw = rawRing(fit);
  const Ring ring = wallRing(raw);
  int ri = -1;
  double best = 0;
  for (size_t i = 0; i < raw.size(); i++) {
    const Edge e = edgeOf(raw, (int)i);
    if (e.L < 15) continue;
    const double s = jsMin(edgeOf(raw, (int)i - 1).L, edgeOf(raw, (int)i + 1).L);
    if (s > best) { best = s; ri = (int)i; }
  }
  const int main = (ri >= 0 && best > 20) ? matchEdge(ring, edgeOf(raw, ri)) : towardMinusZ(ring);
  const int side = (main + 1) % (int)ring.size();

  const double base = 3.3;
  const double top = 16.9;
  walls(out, ring, 0, top, H_BRICK, T_brick());
  capPolygon(out, ring, top, H_ROOF, T_concrete());
  for (size_t ii = 0; ii < ring.size(); ii++) {
    const int i = (int)ii;
    const Edge e = edgeOf(ring, i);
    const bool front = i == main;
    course(out, e, base, base + 0.4, 0.15, H_STONE, T_ashlar());
    course(out, e, 15.1, 15.5, 0.12, H_STONE, T_ashlar());
    course(out, e, 15.9, 16.5, 0.85, H_STONE, T_ashlar(), true);
    course(out, e, top - 0.15, top + 0.05, 0.1, H_STONE, T_ashlar());
    if (front || i == side) course(out, e, 8.6, 9.0, 0.14, H_STONE, T_ashlar());
    if (front) {
      panel(out, e, -0.02, e.L + 0.02, 0.02, 15.5, 15.9, H_SHADE, T_ashlar());
      const double nm = jsRound(e.L / 0.8);
      for (int k = 0; k <= nm; k++) {
        const double u = 0.2 + ((e.L - 0.4) * k) / nm;
        slab(out, e, u - 0.11, u + 0.11, 0, 0.7, 15.5, 15.9, H_STONE, T_ashlar(), true);
      }
    }
    if (e.L < 6) continue;
    if (!front) {
      const std::vector<double> cs = bays(e.L, 2, 4.5);
      for (size_t k = 0; k < cs.size(); k++) {
        const double u = cs[k];
        if (i != side && k % 2 == 1) continue;
        if (i == side && u > 10) continue;
        const double rows[3][2] = {{4.6, 7.4}, {9.7, 11.8}, {12.6, 14.6}};
        for (const auto& rw : rows) panel(out, e, u - 0.6, u + 0.6, 0.04, rw[0], rw[1], H_GLASS, T_glass());
      }
      continue;
    }
    const double span0 = 1.3;
    const double span1 = e.L - 4.3;
    const double n = jsMax(1, jsRound((span1 - span0) / 3.75));
    const double p = (span1 - span0) / n;
    for (int k = 0; k < n; k++) {
      const double u = span0 + p * (k + 0.5);
      panel(out, e, u - 0.95, u + 0.95, 0.04, 0.9, 2.6, H_BOARD, T_metal());
      const double w = 2.5;
      const double sp = 6.9;
      archOpening(out, e, u, w, 4.1, sp, 0.04, H_GLASS, T_glass());
      archivolt(out, e, u, w / 2, w / 2 + 0.38, sp, 0.07, H_BRICK_D, T_brick());
      slab(out, e, u - 0.22, u + 0.22, 0, 0.18, sp + w / 2 - 0.1, sp + w / 2 + 0.5, H_STONE, T_ashlar());
      slab(out, e, u - 1.45, u + 1.45, 0, 0.16, 3.85, 4.1, H_STONE, T_ashlar());
      const double rows[2][2] = {{9.7, 11.9}, {12.6, 14.7}};
      for (const auto& rw : rows) {
        panel(out, e, u - 0.85, u + 0.85, 0.04, rw[0], rw[1], H_GLASS, T_glass());
        panel(out, e, u - 1.0, u + 1.0, 0.05, rw[0] - 0.15, rw[0], H_STONE, T_ashlar());
      }
      panel(out, e, u - 0.9, u + 0.9, 0.035, 11.9, 12.6, H_BRICK_D, T_brick());
    }
    for (int k = 0; k <= n; k++) {
      const double u = span0 + p * k;
      slab(out, e, u - 0.45, u + 0.45, 0, 0.18, 9.0, 15.1, H_BRICK, T_brick());
    }
    const double ue = e.L - 2.15;
    panel(out, e, ue - 0.9, ue + 0.9, 0.04, 0.3, 2.9, H_BOARD, T_metal());
    slab(out, e, ue - 1.2, ue + 1.2, 0, 0.5, 2.9, 3.2, H_STONE, T_ashlar(), true);
    gableFace(out, e, ue - 1.25, ue + 1.25, 0.5, 3.2, 3.9, H_STONE, T_ashlar());
    gableRoof(out, e, ue - 1.25, ue + 1.25, 0, 0.5, 3.2, 3.9, H_STONE, T_ashlar());
    const double rows[3][2] = {{5.0, 6.8}, {9.9, 11.5}, {12.8, 14.4}};
    for (const auto& rw : rows) panel(out, e, ue - 0.5, ue + 0.5, 0.04, rw[0], rw[1], H_GLASS, T_glass());
  }
}

}  // namespace palazzos_ts

inline bool buildPalazzos(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "newConservatoryTheatre") { palazzos_ts::newConservatoryTheatre(out, fit); return true; }
  if (key == "californiaHall") { palazzos_ts::californiaHall(out, fit); return true; }
  if (key == "tharpSchool") { palazzos_ts::tharpSchool(out, fit); return true; }
  return false;
}
inline bool hasPalazzos(const std::string& key) { return key == "newConservatoryTheatre" || key == "californiaHall" || key == "tharpSchool"; }

}  // namespace lmt2
}  // namespace geo
