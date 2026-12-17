// landmarks/paris/citeu/maison-tunisie.ts (+ its exports onWall, cap, edges, P, V), pavillon-bourguiba.ts, fondation-monaco.ts. `// file.ts:N` tags.
// Names live in geo::citeu_tunisie_ts.
#pragma once
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../earcut.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"

namespace geo {
namespace citeu_tunisie_ts {

using V = V3;
using P = P2;

// maison-tunisie.ts:11-19
inline const Rgb STONE = hex("#ddd6c6"), COPE = hex("#c9c1ae"), GLASS = hex("#353c45"), FRAME = hex("#9a958a");
inline const Rgb ROOF = hex("#55544f"), STAIR = hex("#2c333b"), MULLION = hex("#6d6a63");
inline const double stoneTag = surfaceTag("ashlar"), glassTag = surfaceTag("glass");
constexpr double STOREYS = 7, GF = 3.6, FL = 2.95;
constexpr double PARAPET = 0.7, COPE_H = 0.35, COPE_OUT = 0.1;
constexpr double BAY = 3.1, WIN_W = 1.6, WIN_H = 1.55, SILL = 0.8, FRAME_D = 0.12, GLASS_D = 0.06;
constexpr double BLANK_UNDER = 15;
constexpr double STAIR_W = 3.2, STAIR_AT = 6.5, STAIR_OUT = 0.35;
constexpr double GF_GLASS_H = 2.7;

// maison-tunisie.ts:27
inline void onWall(MeshBuilder& out, const P& a, const P& b, const V& n, double t0, double t1, double y0, double y1, const Rgb& c, double d, double tag = FIXED) {
  const double L = jsHypot({b.x - a.x, b.z - a.z}), ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
  auto p = [&](double t, double y) -> V { return {a.x + ux * t + n[0] * d, y, a.z + uz * t + n[2] * d}; };
  out.quad({{p(t0, y0), p(t1, y0), p(t1, y1), p(t0, y1)}}, n, {{{0, 0}, {t1 - t0, 0}, {t1 - t0, y1 - y0}, {0, y1 - y0}}}, c, tag);
}

// maison-tunisie.ts:33
inline void cap(MeshBuilder& out, const std::vector<P>& ring, double y, const Rgb& c) {
  std::vector<double> flat;
  for (const P& p : ring) { flat.push_back(p.x); flat.push_back(p.z); }
  const std::vector<uint32_t> ix = earcut(flat, {});
  for (size_t i = 0; i < ix.size(); i += 3) {
    const P p = ring[ix[i]], q = ring[ix[i + 1]], r = ring[ix[i + 2]];
    out.quad({{{p.x, y, p.z}, {q.x, y, q.z}, {r.x, y, r.z}, {r.x, y, r.z}}}, {0, 1, 0}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, FIXED);
  }
}

struct Edges { std::vector<P> ring; std::vector<double> len; std::vector<V> nrm; };
// maison-tunisie.ts:42 the ring, its edge lengths and outward normals
inline Edges edges(const Fit& fit) {
  Edges e;
  if (fit.ring && fit.ring->size() >= 3) e.ring = *fit.ring;
  else e.ring = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const size_t N = e.ring.size();
  double area = 0;
  for (size_t i = 0; i < N; i++) { const P a = e.ring[i], b = e.ring[(i + 1) % N]; area += a.x * b.z - b.x * a.z; }
  for (size_t i = 0; i < N; i++) { const P a = e.ring[i], b = e.ring[(i + 1) % N]; e.len.push_back(jsHypot({b.x - a.x, b.z - a.z})); }
  for (size_t i = 0; i < N; i++) {
    const P a = e.ring[i], b = e.ring[(i + 1) % N];
    const double L = jsOr1(e.len[i]), dx = (b.x - a.x) / L, dz = (b.z - a.z) / L;
    e.nrm.push_back(area > 0 ? V{dz, 0, -dx} : V{-dz, 0, dx});
  }
  return e;
}

// maison-tunisie.ts:56
inline void maisonTunisie(MeshBuilder& out, const Fit& fit) {
  const Edges E = edges(fit);
  const auto& ring = E.ring; const auto& len = E.len; const auto& nrm = E.nrm;
  const int N = (int)ring.size();
  const double eave = GF + (STOREYS - 1) * FL, top = eave + PARAPET;
  // the front: the long edge whose normal looks most nearly along -z
  int front = 0;
  for (int i = 0; i < N; i++) if (len[i] > BLANK_UNDER && -nrm[i][2] > -nrm[front][2]) front = i;
  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N]; const double L = len[i]; const V n = nrm[i];
    if (L < 0.2) continue;
    onWall(out, a, b, n, 0, L, -0.3, top, STONE, 0, stoneTag);
    onWall(out, a, b, n, 0, L, top - COPE_H, top, COPE, COPE_OUT);
    if (L < BLANK_UNDER) continue;
    if (i == front) onWall(out, a, b, n, 0.6, L - 0.6, 0.3, 0.3 + GF_GLASS_H, GLASS, GLASS_D, glassTag);
    // the stair bay sits at the end of the front nearest the other wing
    const double corner = i == front ? (len[(i + 1) % N] > BLANK_UNDER ? L - STAIR_AT : STAIR_AT) : -99;
    const double cols = jsMax(1, jsRound(L / BAY)), step = L / cols;
    for (int s = i == front ? 1 : 0; s < STOREYS; s++) {
      const double wy = (s == 0 ? 0 : GF + (s - 1) * FL) + SILL;
      for (int k = 0; k < cols; k++) {
        const double t = (k + 0.5) * step;
        if (std::fabs(t - corner) < STAIR_W / 2 + 0.5) continue;
        onWall(out, a, b, n, t - WIN_W / 2 - 0.1, t + WIN_W / 2 + 0.1, wy - 0.1, wy + WIN_H + 0.1, FRAME, FRAME_D);
        onWall(out, a, b, n, t - WIN_W / 2, t + WIN_W / 2, wy, wy + WIN_H, GLASS, FRAME_D + GLASS_D, glassTag);
      }
    }
    if (corner > 0) {  // dark glazed stair bay, full height, proud of the face, with mullion bands
      onWall(out, a, b, n, corner - STAIR_W / 2, corner + STAIR_W / 2, GF, top + 0.4, STAIR, STAIR_OUT, glassTag);
      for (int s = 1; s < STOREYS; s++) {
        const double y = GF + (s - 1) * FL;
        onWall(out, a, b, n, corner - STAIR_W / 2, corner + STAIR_W / 2, y - 0.1, y + 0.1, MULLION, STAIR_OUT + 0.03);
      }
    }
  }
  cap(out, ring, eave, ROOF);  // roof deck sunk below the parapet
}

// pavillon-bourguiba.ts:7-14
namespace bourguiba {
inline const Rgb SKIN = hex("#4c4f53"), TILE = hex("#d9d9d4"), TILE2 = hex("#b8bab8"), ROOF = hex("#56565a");
inline const Rgb GLASS = hex("#2f363e");
constexpr double HEIGHT = 23.5, BASE_GLASS = 3.2, TILE_L = 1.15, TILE_W = 0.38, TILE_OUT = 0.14, TILE_DENSITY = 0.55, SEED = 7;
}  // namespace bourguiba

// pavillon-bourguiba.ts:16
inline void pavillonBourguiba(MeshBuilder& out, const Fit& fit) {
  using namespace bourguiba;
  const Edges E = edges(fit);
  const auto& ring = E.ring; const auto& len = E.len; const auto& nrm = E.nrm;
  const int N = (int)ring.size();
  double r = SEED;
  auto rnd = [&]() -> double { r = std::fmod(r * 16807, 2147483647); return r / 2147483647; };
  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N]; const double L = len[i]; const V n = nrm[i];
    if (L < 0.2) continue;
    onWall(out, a, b, n, 0, L, -0.3, HEIGHT, SKIN, 0);
    onWall(out, a, b, n, 0, L, 0.2, BASE_GLASS, bourguiba::GLASS, 0.05, glassTag);
    const double ux = (b.x - a.x) / L, uz = (b.z - a.z) / L;
    const double count = jsRound(L * (HEIGHT - BASE_GLASS - 0.6) * TILE_DENSITY);
    for (int k = 0; k < count; k++) {
      const double t = rnd() * L;
      const double y = BASE_GLASS + 0.3 + rnd() * (HEIGHT - BASE_GLASS - 0.9);
      const double th = (rnd() - 0.5) * M_PI;
      const double cx = jsCos(th) * TILE_L / 2, cy = jsSin(th) * TILE_L / 2, wx = -jsSin(th) * TILE_W / 2, wy = jsCos(th) * TILE_W / 2;
      auto pt = [&](double dt, double dy) -> V { return {a.x + ux * (t + dt) + n[0] * TILE_OUT, y + dy, a.z + uz * (t + dt) + n[2] * TILE_OUT}; };
      const std::array<V, 4> q = {{pt(-cx - wx, -cy - wy), pt(cx - wx, cy - wy), pt(cx + wx, cy + wy), pt(-cx + wx, -cy + wy)}};
      const Rgb col = rnd() < 0.7 ? TILE : TILE2;
      out.quad(q, n, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, col, 0);
    }
  }
  cap(out, ring, HEIGHT - 0.4, bourguiba::ROOF);
}

// fondation-monaco.ts:8-18
namespace monaco {
inline const Rgb STONE = hex("#cdc6b6"), RUST = hex("#b9b09e"), CORNICE = hex("#e6dcc6");
inline const Rgb TILE = hex("#a65a40"), GLASS = hex("#2e3439"), FRAME = hex("#ece6d8");
constexpr double GF = 4.2, FL = 3.2, STOREYS = 5, EAVE = GF + (STOREYS - 1) * FL;
constexpr double TOWER_UP = 2 * FL + 0.6, TOWER = 12;
constexpr double ROOF_RISE = 1.6, ROOF_OUT = 0.9;
constexpr double BAY = 3.3, WIN_W = 1.25, WIN_H = 1.9;
constexpr double RUST_OUT = 0.12, COURSE_OUT = 0.18, CORN_OUT = 0.5, WIN_OUT = 0.04, FRAME_OUT = 0.07;

// fondation-monaco.ts:20
inline void storeyWindows(MeshBuilder& out, const P& a, const P& b, const V& n, double L, double y0, double floors, double firstH) {
  const double bays = jsMax(1, std::floor(L / BAY)), step = L / bays;
  for (int k = 0; k < bays; k++) {
    const double t = (k + 0.5) * step;
    for (int f = 0; f < floors; f++) {
      const double y = f == 0 ? y0 + 1.0 : y0 + firstH + (f - 1) * FL + 0.75;
      const double h = f == 0 && firstH > FL ? WIN_H + 0.5 : WIN_H;
      onWall(out, a, b, n, t - WIN_W / 2 - 0.15, t + WIN_W / 2 + 0.15, y - 0.15, y + h + 0.3, FRAME, FRAME_OUT, stoneTag);
      onWall(out, a, b, n, t - WIN_W / 2, t + WIN_W / 2, y, y + h, GLASS, FRAME_OUT + WIN_OUT, glassTag);
    }
  }
}

// fondation-monaco.ts:50 a low hip read from the street
inline void roof(MeshBuilder& out, const std::vector<P>& ring, const std::vector<V>& nrm, double y) {
  const int N = (int)ring.size();
  double sx = 0, sz = 0;
  for (const P& p : ring) sx += p.x;
  for (const P& p : ring) sz += p.z;
  const double cx = sx / N, cz = sz / N;
  const double inset = 2.2;
  auto shrink = [&](const P& p) -> P { const double dx = cx - p.x, dz = cz - p.z, d = jsOr1(jsHypot({dx, dz})), k = jsMin(inset, d * 0.5) / d; return {p.x + dx * k, p.z + dz * k}; };
  auto grow = [&](const P& p, int i) -> P {
    const V n0 = nrm[(i + N - 1) % N], n1 = nrm[i];
    return {p.x + (n0[0] + n1[0]) * 0.5 * ROOF_OUT, p.z + (n0[2] + n1[2]) * 0.5 * ROOF_OUT};
  };
  std::vector<P> outer, inner;
  for (int i = 0; i < N; i++) outer.push_back(grow(ring[i], i));
  for (int i = 0; i < N; i++) inner.push_back(shrink(ring[i]));
  for (int i = 0; i < N; i++) {
    const int j = (i + 1) % N; const V n = nrm[i];
    out.quad({{{outer[i].x, y, outer[i].z}, {outer[j].x, y, outer[j].z}, {inner[j].x, y + ROOF_RISE, inner[j].z}, {inner[i].x, y + ROOF_RISE, inner[i].z}}},
             {n[0] * 0.6, 0.8, n[2] * 0.6}, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, TILE, 0);
  }
  cap(out, inner, y + ROOF_RISE, TILE);
}

// fondation-monaco.ts:34
inline void block(MeshBuilder& out, const std::vector<P>& ring, const std::vector<double>& len, const std::vector<V>& nrm, double base, double top, bool rusticated) {
  const int N = (int)ring.size();
  for (int i = 0; i < N; i++) {
    const P a = ring[i], b = ring[(i + 1) % N]; const double L = len[i]; const V n = nrm[i];
    if (L < 0.3) continue;
    onWall(out, a, b, n, 0, L, base - 0.2, top, STONE, 0, stoneTag);
    if (rusticated) {
      onWall(out, a, b, n, 0, L, base - 0.2, base + GF - 0.3, RUST, RUST_OUT, stoneTag);
      onWall(out, a, b, n, -COURSE_OUT, L + COURSE_OUT, base + GF - 0.3, base + GF, CORNICE, COURSE_OUT, stoneTag);
      onWall(out, a, b, n, -COURSE_OUT, L + COURSE_OUT, base + GF + 2 * FL - 0.2, base + GF + 2 * FL, CORNICE, COURSE_OUT, stoneTag);
    }
    onWall(out, a, b, n, -CORN_OUT, L + CORN_OUT, top - 0.7, top, CORNICE, CORN_OUT, stoneTag);
    if (L > 2.5) storeyWindows(out, a, b, n, L, base, jsRound((top - base - (rusticated ? GF : 0)) / FL) + (rusticated ? 1 : 0), rusticated ? GF : FL);
  }
  roof(out, ring, nrm, top);
}
}  // namespace monaco

// fondation-monaco.ts:74
inline void fondationMonaco(MeshBuilder& out, const Fit& fit) {
  using namespace monaco;
  const Edges E = edges(fit);
  monaco::block(out, E.ring, E.len, E.nrm, 0, EAVE, true);
  // the corner tower on the street front: the ring's front-most vertex, a square pavilion stepped back inside it
  P c = E.ring[0];
  for (const P& p : E.ring) if (p.z + std::fabs(p.x) * 0.15 < c.z + std::fabs(c.x) * 0.15) c = p;
  const double sx = c.x > 0 ? -1 : 1, x0 = c.x + sx * 1.5, z0 = c.z + 1.5;
  std::vector<P> sq;
  if (sx > 0) sq = {{x0, z0}, {x0, z0 + TOWER}, {x0 + TOWER, z0 + TOWER}, {x0 + TOWER, z0}};
  else sq = {{x0, z0}, {x0 - TOWER, z0}, {x0 - TOWER, z0 + TOWER}, {x0, z0 + TOWER}};
  Fit f2 = fit; f2.ring = sq;
  const Edges t = edges(f2);
  monaco::block(out, t.ring, t.len, t.nrm, EAVE + ROOF_RISE * 0.3, EAVE + TOWER_UP, false);
}

}  // namespace citeu_tunisie_ts

inline void maisonTunisie(MeshBuilder& out, const Fit& fit) { citeu_tunisie_ts::maisonTunisie(out, fit); }
inline void pavillonBourguiba(MeshBuilder& out, const Fit& fit) { citeu_tunisie_ts::pavillonBourguiba(out, fit); }
inline void fondationMonaco(MeshBuilder& out, const Fit& fit) { citeu_tunisie_ts::fondationMonaco(out, fit); }

}  // namespace geo
