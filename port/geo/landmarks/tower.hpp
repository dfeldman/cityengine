// landmarks/tower.ts — the tower grammar, WHOLE FILE: Face/Tier/Crown/TowerSpec, insetRing, faceBand (punched, bands, fins, bays, curtain,
// xbrace, blank, aedicule heads), cornice, frustum, crown (all 14 kinds), simplifyRing, towerRing, tower(). Line-by-line; `// tower.ts:N`.
// Naming: tower.ts exports `interface Face`, which kit.hpp already owns as an enum (a kit pane's wall), so it is `TowerFace` here.
// Optional TS fields are std::optional (null/undefined alike); a `material` of "" is undefined. Local frame: the fitted footprint's, +y up.
#pragma once
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "models.hpp"
#include "blank_wall.hpp"
#include "../tune.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {

enum class FaceKind { punched, bands, fins, curtain, xbrace, blank, bays };

// tower.ts:29
struct TowerFace {
  FaceKind kind = FaceKind::blank;
  Rgb wall{};
  std::optional<Rgb> glass;
  std::optional<double> floor, pitch, solid, depth;
  bool continuous = false;
  std::optional<double> brace;
  bool arched = false;
  bool glassIsWall = false;  // tower.ts:193 rect() tags by IDENTITY (c === glass): set when the TS spec passes the SAME array for wall and glass
  std::string head;  // '' | 'architrave' | 'pediment' | 'segmental'
  struct Bay { std::optional<double> depth; bool round = false; };
  std::optional<Bay> bay;
  std::string material;  // '' = undefined
};

// tower.ts:66
struct TierCornice { double depth = 0; std::optional<double> height; std::optional<Rgb> colour; };
struct FaceOverride { std::vector<int> edges; TowerFace face; };
struct Tier {
  double to = 0;
  TowerFace face;
  std::optional<double> inset;
  std::optional<TierCornice> cornice;
  std::vector<FaceOverride> faceOverrides;
};

// tower.ts:86 — the Crown union as one struct; `kind` picks the fields that matter.
struct Crown {
  std::string kind;  // flat parapet balustrade hip mansard pyramid spire dome lantern stepped mast sawtooth spires sliced
  double height = 0;
  std::optional<Rgb> colour;
  std::string material;
  std::optional<bool> pier;
  std::optional<double> inset, dormers, radius, drum, steps, width, pitch, n;
  std::optional<TowerFace> face;
  std::shared_ptr<Crown> cap;
};

// tower.ts:108
struct BaseSpec { double height = 0; TowerFace face; struct Canopy { double depth; Rgb colour; }; std::optional<Canopy> canopy; };
struct CornicePlace { double at = 0, depth = 0; std::optional<double> height; std::optional<Rgb> colour; };
struct TowerSpec {
  double height = 0;
  std::optional<BaseSpec> base;
  std::vector<Tier> tiers;
  std::vector<CornicePlace> cornices;
  std::optional<Rgb> roof;
  std::optional<Crown> crown;
  std::optional<double> penthouse;
};

namespace tower_ts {  // tower.ts's file-local names

inline const Rgb DARK_GLASS = {0.22, 0.25, 0.29};  // tower.ts:128

// tower.ts:146
inline P2 centroid(const Ring& ring) {
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x; cz += p.z; }
  return {cx / ring.size(), cz / ring.size()};
}

// tower.ts:153
inline void quadAt(MeshBuilder& out, const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag = 0, const std::array<V2, 4>& uv = UVQ) {
  out.quad(p, n, uv, c, tag);
}

inline const double GLASS = surfaceTag("glass");  // tower.ts:157
// tower.ts:159 — a face's wall surface: its own, or the default for its kind
inline double wallTag(const TowerFace& f) {
  return surfaceTag(!f.material.empty() ? f.material : f.kind == FaceKind::punched ? "ashlar" : (f.kind == FaceKind::curtain || f.kind == FaceKind::xbrace) ? "metal" : "concrete");
}

}  // namespace tower_ts

// tower.ts:131 — The ring drawn in by d metres toward its centroid (near enough for a tower's setbacks).
inline Ring insetRing(const Ring& ring, double d) {
  double cx = 0, cz = 0;
  for (const P2& p : ring) { cx += p.x; cz += p.z; }
  cx /= ring.size();
  cz /= ring.size();
  Ring o;
  o.reserve(ring.size());
  for (const P2& p : ring) {
    const double dx = p.x - cx;
    const double dz = p.z - cz;
    const double l = jsOr1(jsHypot({dx, dz}));
    const double k = jsMax(0.15, (l - d) / l);
    o.push_back({cx + dx * k, cz + dz * k});
  }
  return o;
}

using tower_ts::wallTag;

// (port) what the shader is told of a glass wall in the whole numbers of its uv (shaders/landmark-surface.gdshaderinc lmTower): how light its frames are, in sixteenths, and their tone; whether it is a lobby's
TUNE(bool, TOWER_SHEETS, true);   // curtain walls are one sheet, their frames drawn by shaders/glass.gdshaderinc; false: frames of flat strips, as the TS has them
inline V2 glassCode(const Rgb& frame, bool lobby, bool shutters = false) {   // shutters: wooden panels stand behind many panes
  const double hi = std::max({frame[0], frame[1], frame[2]}), g = std::clamp(std::floor(hi * 15 + 0.5), 0.0, 15.0), warm = frame[0] / std::max(frame[2], 0.02); return {128 * (1 + g), 128.0 * ((shutters ? 3 : warm > 1.12 ? 1 : warm < 0.93 ? 2 : 0) + (lobby ? 4 : 0))};
}

// tower.ts:166 — One face between y0 and y1 on every edge of the ring, or (given `edges`) only the named ones.
inline void faceBand(MeshBuilder& out, const Ring& ring, double y0, double y1, const TowerFace& f, const std::vector<int>* edges = nullptr, bool lobby = false) {
  using tower_ts::quadAt;
  const Rgb glass = f.glass ? *f.glass : tower_ts::DARK_GLASS;
  const double floorH = f.floor ? *f.floor : 3.6;
  const double pitch = f.pitch ? *f.pitch : 3;
  const double depth = f.depth ? *f.depth : 0.3;
  std::vector<int> idxs;
  if (edges) idxs = *edges;
  else if (ring.size() == 2) idxs = {0};
  else for (size_t i = 0; i < ring.size(); i++) idxs.push_back((int)i);
  const double W = wallTag(f);
  const double GL = tower_ts::GLASS;
  for (int i : idxs) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.2) continue;
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double nx = tz;
    const double nz = -tx;
    const V3 n = {nx, 0, nz};
    const double floors = jsMax(1, jsRound((y1 - y0) / floorH));
    const double fh = (y1 - y0) / floors;
    const double bays = jsMax(1, jsRound(L / pitch));
    const double bw = L / bays;
    // tower.ts:187 — a rectangle on this face: along u0..u1 metres, up ya..yb, `o` metres out
    auto R = [&](double u, double y) -> V2 { return {u / bw, (y - y0) / fh}; };
    auto rect = [&](double u0, double u1, double ya, double yb, const Rgb& c, double o, double tag) {
      auto P = [&](double u, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
      quadAt(out, {{P(u0, ya), P(u1, ya), P(u1, yb), P(u0, yb)}}, n, c, tag, {{R(u0, ya), R(u1, ya), R(u1, yb), R(u0, yb)}});
    };
    // tower.ts:193 — a block proud of the face by `o`: its front and two cheeks (and a top ledge when `top`)
    auto proud = [&](double u0, double u1, double ya, double yb, const Rgb& c, double o, bool top = false) {
      rect(u0, u1, ya, yb, c, o, W);
      const double us[2] = {u0, u1}, ss[2] = {-1, 1};
      for (int k = 0; k < 2; k++) {
        const double u = us[k], s = ss[k];
        const double x = a.x + tx * u;
        const double z = a.z + tz * u;
        quadAt(out, {{{x, ya, z}, {x + nx * o, ya, z + nz * o}, {x + nx * o, yb, z + nz * o}, {x, yb, z}}}, {tx * s, 0, tz * s}, c, W);
      }
      if (top) {
        auto P = [&](double u, double oo) -> V3 { return {a.x + tx * u + nx * oo, yb, a.z + tz * u + nz * oo}; };
        quadAt(out, {{P(u0, 0), P(u1, 0), P(u1, o), P(u0, o)}}, {0, 1, 0}, c, W);
      }
    };
    // tower.ts:213 — One window's AEDICULE: architrave up the jambs, a cornice slab over the head on two brackets, and a gable.
    auto aedicule = [&](double u0, double ww, double ya, double yb, double fhh) {
      const double t = jsMin(0.34, ww * 0.16);
      const double d = jsMin(0.18, ww * 0.1);
      const double uc = u0 + ww / 2;
      const Rgb c = f.wall;
      proud(u0 - t, u0, ya - t * 0.6, yb + t, c, d);
      proud(u0 + ww, u0 + ww + t, ya - t * 0.6, yb + t, c, d);
      proud(u0 - t * 1.4, u0 + ww + t * 1.4, ya - t * 1.1, ya - t * 0.4, c, d * 1.3, true);
      const double cy = yb + t;
      proud(u0 - t * 0.4, u0 + t * 0.6, cy - t * 0.9, cy, c, d * 1.5);
      proud(u0 + ww - t * 0.6, u0 + ww + t * 0.4, cy - t * 0.9, cy, c, d * 1.5);
      const double ch = jsMin(0.3, fhh * 0.05);
      proud(u0 - t * 1.6, u0 + ww + t * 1.6, cy, cy + ch, c, d * 1.7, true);
      if (f.head == "architrave") return;
      const double hw = ww / 2 + t * 1.6;
      const double rise = f.head == "pediment" ? hw * 0.5 : hw * 0.3;
      const double o = d * 1.7;
      const double y0g = cy + ch;
      auto P = [&](double u, double y, double oo) -> V3 { return {a.x + tx * u + nx * oo, y, a.z + tz * u + nz * oo}; };
      const V3 up = {n[0] * 0.45, 0.89, n[2] * 0.45};
      if (f.head == "pediment") {
        quadAt(out, {{P(uc - hw, y0g, o), P(uc + hw, y0g, o), P(uc, y0g + rise, o), P(uc, y0g + rise, o)}}, n, c, W);
        quadAt(out, {{P(uc - hw, y0g, o), P(uc - hw, y0g, 0), P(uc, y0g + rise, 0), P(uc, y0g + rise, o)}}, up, c, W);
        quadAt(out, {{P(uc, y0g + rise, o), P(uc, y0g + rise, 0), P(uc + hw, y0g, 0), P(uc + hw, y0g, o)}}, up, c, W);
      } else {
        const int seg = 5;
        for (int k = 0; k < seg; k++) {
          const double a0 = M_PI * ((double)k / seg);
          const double a1 = M_PI * ((double)(k + 1) / seg);
          const double u0s = uc - hw * jsCos(a0);
          const double u1s = uc - hw * jsCos(a1);
          const double y0s = y0g + rise * jsSin(a0);
          const double y1s = y0g + rise * jsSin(a1);
          quadAt(out, {{P(u0s, y0g, o), P(u1s, y0g, o), P(u1s, y1s, o), P(u0s, y0s, o)}}, n, c, W);
          quadAt(out, {{P(u0s, y0s, o), P(u0s, y0s, 0), P(u1s, y1s, 0), P(u1s, y1s, o)}}, up, c, W);
        }
      }
    };
    switch (f.kind) {
      case FaceKind::blank:  // tower.ts:277
        if (const int k = f.glassIsWall ? -1 : blank_wall::byRule(L, y0, y1, W); k >= 0) { blank_wall::wall(out, a, b, nx, nz, y0, y1, f.wall, k, y0 < .3 && k != blank_wall::RENDER, k != blank_wall::RENDER); break; }   // (port) a big one: cladding, coping, doors, vents, pipes
        rect(0, L, y0, y1, f.wall, 0, f.glassIsWall ? GL : W);
        break;
      case FaceKind::punched: {  // tower.ts:280
        rect(0, L, y0, y1, f.wall, 0, f.glassIsWall ? GL : W);
        const double solid = f.solid ? *f.solid : 0.45;
        const double ww = bw * (1 - solid);
        for (int fl = 0; fl < floors; fl++) {
          const double ya = y0 + fl * fh + fh * 0.22;
          const double yb = y0 + fl * fh + fh * 0.84;
          for (int k = 0; k < bays; k++) {
            const double u0 = k * bw + (bw - ww) / 2;
            rect(u0, u0 + ww, ya, yb, glass, 0.03, GL);
            if (f.arched && f.head.empty()) rect(u0 + ww * 0.15, u0 + ww * 0.85, yb, yb + fh * 0.08, glass, 0.03, GL);
            if (!f.head.empty() && ww > 0.9 && fh > 2.2) aedicule(u0, ww, ya, yb, fh);
          }
        }
        break;
      }
      case FaceKind::bands: {  // tower.ts:297
        const double solid = f.solid ? *f.solid : 0.45;
        for (int fl = 0; fl < floors; fl++) {
          const double ya = y0 + fl * fh;
          const double ys = ya + fh * solid;
          proud(0, L, ya, ys, f.wall, 0.12, true);
          rect(0, L, ys, ya + fh, glass, 0, GL);
        }
        break;
      }
      case FaceKind::fins: {  // tower.ts:307
        const double solid = f.solid ? *f.solid : 0.35;
        rect(0, L, y0, y1, glass, 0, GL);
        for (int k = 0; k <= bays; k++) {
          const double u = k * bw;
          const double w = bw * solid / 2;
          proud(jsMax(0, u - w), jsMin(L, u + w), y0, y1, f.wall, depth);
        }
        if (!f.continuous) for (int fl = 1; fl < floors; fl++) rect(0, L, y0 + fl * fh - 0.35, y0 + fl * fh + 0.35, f.wall, 0.02, f.glassIsWall ? GL : W);
        break;
      }
      case FaceKind::bays: {  // tower.ts:319
        rect(0, L, y0, y1, f.wall, 0, f.glassIsWall ? GL : W);
        const double d = (f.bay && f.bay->depth) ? *f.bay->depth : 0.8;
        const bool rnd = f.bay && f.bay->round;
        const int faces = rnd ? 5 : 3;
        for (int k = 0; k < bays; k++) {
          const double u0 = k * bw + bw * 0.12;
          const double u1 = (k + 1) * bw - bw * 0.12;
          std::vector<std::array<double, 2>> pts;
          for (int i = 0; i <= faces; i++) {
            const double t = (double)i / faces;
            pts.push_back({u0 + (u1 - u0) * t, d * (rnd ? jsSin(M_PI * t) : jsMin(1, jsMin(t, 1 - t) * (faces / 1.2)))});
          }
          for (int i = 0; i < faces; i++) {
            const double ua = pts[i][0], oa = pts[i][1];
            const double ub = pts[i + 1][0], ob = pts[i + 1][1];
            auto P = [&](double u, double o, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
            const V3 nn = {nx * 0.85 + tx * (ob - oa) * 0.15, 0, nz * 0.85 + tz * (ob - oa) * 0.15};
            const double nl = jsOr1(jsHypot({nn[0], nn[2]}));
            auto lift = [&](const V3& q) -> V3 { return {q[0] + (nn[0] / nl) * 0.03, q[1], q[2] + (nn[2] / nl) * 0.03}; };
            auto L2 = [&](double t) -> V2 { return {ua + (ub - ua) * t, oa + (ob - oa) * t}; };
            for (int fl = 0; fl < floors; fl++) {
              const double ya = y0 + fl * fh;
              quadAt(out, {{P(ua, oa, ya), P(ub, ob, ya), P(ub, ob, ya + fh), P(ua, oa, ya + fh)}}, nn, f.wall, W);
              const V2 q1 = L2(0.14), q2 = L2(0.86);
              const double u1a = q1[0], o1a = q1[1], u1b = q2[0], o1b = q2[1];
              quadAt(out, {{lift(P(u1a, o1a, ya + fh * 0.24)), lift(P(u1b, o1b, ya + fh * 0.24)), lift(P(u1b, o1b, ya + fh * 0.84)), lift(P(u1a, o1a, ya + fh * 0.84))}}, nn, glass, GL);
            }
          }
          auto P = [&](double u, double o, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
          const double us[2] = {u0, u1}, sg[2] = {-1, 1};
          for (int e = 0; e < 2; e++) {
            const double u = us[e], o = 0, sgn = sg[e];
            quadAt(out, {{P(u, o, y0), P(u, d * 0.0, y0), P(u, 0, y1), P(u, o, y1)}}, {tx * sgn, 0, tz * sgn}, f.wall, W);
          }
          quadAt(out, {{P(u0, 0, y1), P(u1, 0, y1), P(u1, d, y1), P(u0, d, y1)}}, {0, 1, 0}, f.wall, W);
        }
        break;
      }
      case FaceKind::curtain:
      case FaceKind::xbrace: {  // tower.ts:358
        const Rgb m = f.wall; const bool sheet = TOWER_SHEETS && !f.glassIsWall && bays < 127 && floors < 127;
        if (sheet) {
          const V2 k = glassCode(m, lobby); auto P = [&](double u, double y) -> V3 { return {a.x + tx * u, y, a.z + tz * u}; };
          quadAt(out, {{P(0, y0), P(L, y0), P(L, y1), P(0, y1)}}, n, glass, GL, {{{k[0], k[1]}, {k[0] + bays, k[1]}, {k[0] + bays, k[1] + floors}, {k[0], k[1] + floors}}});
        } else rect(0, L, y0, y1, glass, 0, GL);
        if (!sheet) for (int k = 1; k < bays; k++) rect(k * bw - 0.06, k * bw + 0.06, y0, y1, m, 0.04, f.glassIsWall ? GL : W);
        if (!sheet) for (int fl = 1; fl < floors; fl++) rect(0, L, y0 + fl * fh - 0.1, y0 + fl * fh + 0.1, m, 0.04, f.glassIsWall ? GL : W);
        if (f.kind == FaceKind::xbrace) {
          const double span = (f.brace ? *f.brace : 6) * fh;
          const double w = jsMax(bw * 1.5, span * 0.9);
          const double nb = jsMax(1, jsRound(L / w));
          const double bwid = L / nb;
          for (double yb = y0; yb + span <= y1 + 0.01; yb += span) {
            for (int k = 0; k < nb; k++) {
              const double u0 = k * bwid;
              const double u1 = u0 + bwid;
              const double pairs[2][2] = {{u0, u1}, {u1, u0}};
              for (const auto& pr : pairs) {
                const double ua = pr[0], ub = pr[1];
                auto P = [&](double u, double y, double o) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
                const double t = 0.45;
                const double dy = span;
                const double du = ub - ua;
                const double l = jsHypot({du, dy});
                const double ox = (-dy / l) * t;
                const double oy = (du / l) * t;
                quadAt(out, {{P(ua + ox, yb + oy, 0.35), P(ub + ox, yb + dy + oy, 0.35), P(ub - ox, yb + dy - oy, 0.35), P(ua - ox, yb - oy, 0.35)}}, n, f.wall, W);
              }
            }
          }
        }
        break;
      }
    }
  }
}

namespace tower_ts {

// tower.ts:389 — A cornice round the ring at y: a projecting slab `depth` out, `h` tall.
inline void cornice(MeshBuilder& out, const Ring& ring, double y, double depth, double h, const Rgb& c) {
  const Ring outer = insetRing(ring, -depth);
  TowerFace bf; bf.kind = FaceKind::blank; bf.wall = c;
  faceBand(out, outer, y - h, y, bf);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const P2 A = outer[i];
    const P2 B = outer[(i + 1) % ring.size()];
    quadAt(out, {{{a.x, y, a.z}, {b.x, y, b.z}, {B.x, y, B.z}, {A.x, y, A.z}}}, {0, 1, 0}, c);
    quadAt(out, {{{A.x, y - h, A.z}, {B.x, y - h, B.z}, {b.x, y - h, b.z}, {a.x, y - h, a.z}}}, {0, -1, 0}, c);
  }
}

// tower.ts:404 — A frustum from ring r0 at y0 to ring r1 at y1 (hip and mansard roofs, domes' courses, spires).
inline void frustum(MeshBuilder& out, const Ring& r0, double y0, const Ring& r1, double y1, const Rgb& c, double tag = 0) {
  for (size_t i = 0; i < r0.size(); i++) {
    const size_t j = (i + 1) % r0.size();
    const P2 a = r0[i];
    const P2 b = r0[j];
    const P2 e = {b.x - a.x, b.z - a.z};
    const double L = jsOr1(jsHypot({e.x, e.z}));
    const double up = jsMax(0.2, (y1 - y0) / jsMax(0.5, jsHypot({r1[i].x - a.x, r1[i].z - a.z})));
    const V3 n = {e.z / L, 1 / up, -e.x / L};
    const double nl = jsHypot({n[0], n[1], n[2]});
    quadAt(out, {{{a.x, y0, a.z}, {b.x, y0, b.z}, {r1[j].x, y1, r1[j].z}, {r1[i].x, y1, r1[i].z}}}, {n[0] / nl, n[1] / nl, n[2] / nl}, c, tag);
  }
}

// farthest pair of ring points (tower.ts:559/574): the first strictly farther pair wins
struct Far { P2 a, b; double d; };
inline Far farPair(const Ring& ring) {
  Far far{ring[0], ring[0], 0};
  for (const P2& p : ring) for (const P2& q : ring) { const double d = jsHypot({p.x - q.x, p.z - q.z}); if (d > far.d) far = {p, q, d}; }
  return far;
}

// tower.ts:418
inline void crown(MeshBuilder& out, const Ring& ring, double H, const Crown& c, const Rgb& roof) {
  const P2 ctr = centroid(ring);
  const double tag = !c.material.empty() ? surfaceTag(c.material) : 0;
  const std::string& k = c.kind;
  if (k == "flat") return;
  if (k == "parapet") {  // tower.ts:425
    const Ring inner = insetRing(ring, 0.35);
    const Rgb col = c.colour ? *c.colour : roof;
    TowerFace bf; bf.kind = FaceKind::blank; bf.wall = col; bf.material = c.material;
    faceBand(out, ring, H, H + c.height, bf);
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 a = ring[i];
      const P2 b = ring[(i + 1) % ring.size()];
      const P2 A = inner[i];
      const P2 B = inner[(i + 1) % ring.size()];
      quadAt(out, {{{a.x, H + c.height, a.z}, {b.x, H + c.height, b.z}, {B.x, H + c.height, B.z}, {A.x, H + c.height, A.z}}}, {0, 1, 0}, col, tag);
    }
    return;
  }
  if (k == "balustrade") {  // tower.ts:437 — a plinth, a row of posts, a rail
    const Rgb col = c.colour ? *c.colour : roof;
    const double h = c.height;
    const double plinth = h * 0.18;
    const double rail = h * 0.16;
    TowerFace bf; bf.kind = FaceKind::blank; bf.wall = col; bf.material = c.material;
    faceBand(out, ring, H, H + plinth, bf);
    faceBand(out, ring, H + h - rail, H + h, bf);
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 A = ring[i];
      const P2 B = ring[(i + 1) % ring.size()];
      const double L = jsHypot({B.x - A.x, B.z - A.z});
      if (L < 0.4) continue;
      const double n = jsMax(1, jsRound(L / jsMax(0.5, h * 0.62)));
      const double r = jsMin(h * 0.17, (L / n) * 0.3);
      const double y0 = H + plinth;
      const double y1 = H + h - rail;
      for (int kk = 0; kk < n; kk++) {
        const double t = (kk + 0.5) / n;
        const double x = A.x + (B.x - A.x) * t;
        const double z = A.z + (B.z - A.z) * t;
        box(out, x, y0 + (y1 - y0) * 0.27, z, r, (y1 - y0) * 0.27, r, col, tag);
        box(out, x, y0 + (y1 - y0) * 0.78, z, r * 0.66, (y1 - y0) * 0.22, r * 0.66, col, tag);
      }
      if (!(c.pier && !*c.pier)) box(out, A.x, (y0 + y1) / 2, A.z, r * 1.5, (y1 - y0) / 2, r * 1.5, col, tag);
    }
    return;
  }
  if (k == "hip" || k == "mansard") {  // tower.ts:471
    const Rgb col = c.colour ? *c.colour : Rgb{0, 0, 0};
    const Ring top = insetRing(ring, *c.inset);
    frustum(out, ring, H, top, H + c.height, col, tag);
    capPolygon(out, top, H + c.height, col, tag);
    const double nd = c.dormers ? *c.dormers : 0;
    for (int d = 0; d < nd; d++) {
      P2 ba = ring[0], bb = ring[1];
      double bL = 0;
      for (size_t i = 0; i < ring.size(); i++) {
        const P2 a = ring[i];
        const P2 b = ring[(i + 1) % ring.size()];
        const double L = jsHypot({b.x - a.x, b.z - a.z});
        if (L > bL) { ba = a; bb = b; bL = L; }
      }
      const double t = (d + 0.5) / (c.dormers ? *c.dormers : 1);
      const double px = ba.x + (bb.x - ba.x) * t;
      const double pz = ba.z + (bb.z - ba.z) * t;
      const double nx = (bb.z - ba.z) / bL;
      const double nz = -(bb.x - ba.x) / bL;
      box(out, px + nx * 0.25, H + c.height * 0.45, pz + nz * 0.25, 0.7, 0.9, 0.7, col, tag);
      box(out, px + nx * 0.4, H + c.height * 0.45, pz + nz * 0.4, 0.45, 0.6, 0.06, {0.2, 0.22, 0.24}, GLASS);
    }
    return;
  }
  if (k == "pyramid" || k == "spire") {  // tower.ts:495
    const bool hasInset = c.inset && *c.inset != 0;
    const Ring base = hasInset ? insetRing(ring, *c.inset) : ring;
    const Rgb col = c.colour ? *c.colour : Rgb{0, 0, 0};
    if (hasInset) capPolygon(out, ring, H, roof, 0);
    frustum(out, base, H, Ring(base.size(), ctr), H + c.height, col, tag);
    return;
  }
  if (k == "dome") {  // tower.ts:502
    const Rgb col = c.colour ? *c.colour : Rgb{0, 0, 0};
    double r;
    if (c.radius) r = *c.radius;
    else { double m = INFINITY; for (const P2& p : ring) m = jsMin(m, jsHypot({p.x - ctr.x, p.z - ctr.z})); r = m * 0.8; }
    const double drum = c.drum ? *c.drum : 0;
    const int seg = 16;
    auto circle = [&](double rr) { Ring o; for (int kk = 0; kk < seg; kk++) o.push_back({ctr.x + jsCos(((double)kk / seg) * M_PI * 2) * rr, ctr.z + jsSin(((double)kk / seg) * M_PI * 2) * rr}); return o; };
    if (drum > 0) { TowerFace bf; bf.kind = FaceKind::blank; bf.wall = col; bf.material = c.material; faceBand(out, circle(r), H, H + drum, bf); }
    const int courses = 6;
    for (int kk = 0; kk < courses; kk++) {
      const double a0 = ((double)kk / courses) * (M_PI / 2);
      const double a1 = ((double)(kk + 1) / courses) * (M_PI / 2);
      frustum(out, circle(r * jsCos(a0) + 0.001), H + drum + c.height * jsSin(a0), circle(r * jsCos(a1) + 0.001), H + drum + c.height * jsSin(a1), col, tag);
    }
    return;
  }
  if (k == "lantern") {  // tower.ts:516
    const Ring r = insetRing(ring, *c.inset);
    faceBand(out, r, H, H + c.height, *c.face);
    capPolygon(out, r, H + c.height, roof, 0);
    if (c.cap) crown(out, r, H + c.height, *c.cap, roof);
    return;
  }
  if (k == "stepped") {  // tower.ts:523
    Ring r = ring;
    double y = H;
    const double each = c.height / *c.steps;
    for (int kk = 0; kk < *c.steps; kk++) {
      r = insetRing(r, *c.inset);
      TowerFace bf; bf.kind = FaceKind::blank; bf.wall = roof;
      faceBand(out, r, y, y + each, c.face ? *c.face : bf);
      y += each;
      capPolygon(out, r, y, roof, 0);
    }
    return;
  }
  const Rgb col = c.colour ? *c.colour : Rgb{0, 0, 0};
  if (k == "sawtooth") {  // tower.ts:535 — a row of points along every edge, each a little pyramid of two faces
    const double pitch = c.pitch ? *c.pitch : 2.4;
    for (size_t i = 0; i < ring.size(); i++) {
      const P2 a = ring[i];
      const P2 b = ring[(i + 1) % ring.size()];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      const double n = jsMax(1, jsRound(L / pitch));
      for (int kk = 0; kk < n; kk++) {
        const double t0 = kk / n;
        const double t1 = (kk + 1) / n;
        const double tm = (t0 + t1) / 2;
        auto P = [&](double t, double y) -> V3 { return {a.x + (b.x - a.x) * t, y, a.z + (b.z - a.z) * t}; };
        const double nx = (b.z - a.z) / jsOr1(L);
        const double nz = -(b.x - a.x) / jsOr1(L);
        quadAt(out, {{P(t0, H), P(tm, H + c.height), P(tm, H + c.height), P(t0, H)}}, {nx, 0.4, nz}, col, tag);
        quadAt(out, {{P(tm, H + c.height), P(t1, H), P(t1, H), P(tm, H + c.height)}}, {nx, 0.4, nz}, col, tag);
        quadAt(out, {{P(t0, H), P(t1, H), P(tm, H + c.height), P(tm, H + c.height)}}, {0, 1, 0}, col, tag);
      }
    }
    return;
  }
  if (k == "spires") {  // tower.ts:557 — tapered needles standing off the roof
    const double n = c.n ? *c.n : 2;
    const double r = c.radius ? *c.radius : 1.6;
    const Far far = farPair(ring);
    for (int i = 0; i < n; i++) {
      const double t = n == 1 ? 0.5 : 0.3 + (0.4 * i) / (n - 1);
      const double px = far.a.x + (far.b.x - far.a.x) * t;
      const double pz = far.a.z + (far.b.z - far.a.z) * t;
      Ring base;
      for (int kk = 0; kk < 6; kk++) base.push_back({px + jsCos(((double)kk / 6) * M_PI * 2) * r, pz + jsSin(((double)kk / 6) * M_PI * 2) * r});
      frustum(out, base, H, Ring(base.size(), P2{px, pz}), H + c.height, col, tag);
    }
    return;
  }
  if (k == "sliced") {  // tower.ts:572 — the roof cut on a diagonal: one edge stays, the opposite rises
    const Far far = farPair(ring);
    const P2 axis = {(far.b.x - far.a.x) / jsOr1(far.d), (far.b.z - far.a.z) / jsOr1(far.d)};
    struct TP { P2 p; double y; };
    std::vector<TP> top;
    for (const P2& p : ring) {
      const double at = ((p.x - far.a.x) * axis.x + (p.z - far.a.z) * axis.z) / jsOr1(far.d);
      top.push_back({p, H + c.height * at});
    }
    for (size_t i = 0; i < ring.size(); i++) {
      const size_t j = (i + 1) % ring.size();
      const TP a = top[i];
      const TP b = top[j];
      quadAt(out, {{{a.p.x, H, a.p.z}, {b.p.x, H, b.p.z}, {b.p.x, b.y, b.p.z}, {a.p.x, a.y, a.p.z}}}, {(b.p.z - a.p.z), 0, -(b.p.x - a.p.x)}, col, tag);
    }
    for (size_t i = 1; i + 1 < top.size(); i++) {
      quadAt(out, {{{top[0].p.x, top[0].y, top[0].p.z}, {top[i].p.x, top[i].y, top[i].p.z}, {top[i + 1].p.x, top[i + 1].y, top[i + 1].p.z}, {top[0].p.x, top[0].y, top[0].p.z}}}, {0, 1, 0}, col, tag);
    }
    return;
  }
  if (k == "mast") {  // tower.ts:592
    const double w = c.width ? *c.width : 1;
    box(out, ctr.x, H + c.height / 2, ctr.z, w / 2, c.height / 2, w / 2, c.colour ? *c.colour : Rgb{0.6, 0.6, 0.62}, tag);
    return;
  }
}

}  // namespace tower_ts

// tower.ts:604 — An outline fit to build from: points closer than `min` merged, a point dropped when it barely bends the line.
inline Ring simplifyRing(const Ring& ring, double min = 1.5, double bend = 0.06) {
  Ring out;
  for (const P2& p : ring) {
    if (!out.empty() && jsHypot({p.x - out.back().x, p.z - out.back().z}) < min) continue;
    out.push_back(p);
  }
  if (out.size() > 3 && jsHypot({out[0].x - out.back().x, out[0].z - out.back().z}) < min) out.pop_back();
  if (out.size() < 4) return out.size() >= 3 ? out : ring;
  Ring kept;
  const size_t N = out.size();
  for (size_t i = 0; i < N; i++) {
    const P2 a = out[(i + N - 1) % N];
    const P2 b = out[i];
    const P2 c = out[(i + 1) % N];
    const double a1 = jsAtan2(b.z - a.z, b.x - a.x);
    const double a2 = jsAtan2(c.z - b.z, c.x - b.x);
    double d = std::fabs(a2 - a1);
    if (d > M_PI) d = M_PI * 2 - d;
    if (d > bend) kept.push_back(b);
  }
  return kept.size() >= 3 ? kept : out;
}

// tower.ts:627 — The footprint, anticlockwise in (x, z) so each edge's (dz, −dx) is its outward normal.
inline Ring towerRing(const Fit& fit) {
  Ring given;
  if (fit.ring && fit.ring->size() >= 3) given = simplifyRing(*fit.ring, 1.5, 0.06);
  else given = {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  double area = 0;
  for (size_t i = 0; i < given.size(); i++) { const P2 a = given[i]; const P2 b = given[(i + 1) % given.size()]; area += a.x * b.z - b.x * a.z; }
  if (area >= 0) return given;
  return Ring(given.rbegin(), given.rend());
}

// tower.ts:636
// (port) on a hill the street floor reaches up to a shop's height over the highest pavement beside it, or its windows would lie in the ground (Macy's stands 5 m deep on Geary Street)
TUNE(double, BASE_CLEAR, 4.2);   // m of street floor over the highest pavement
TUNE(double, BASE_SUNK, 0.6);    // ... where that pavement stands more than this over the model's foot
inline thread_local std::function<double(double, double)> TOWER_GROUND;   // the ground at a point of the model, over its foot (landmarks_port.cpp sets it for the builder's run)
inline double baseOver(const Ring& ring, double h, double H) {
  if (!TOWER_GROUND || ring.size() < 3) return h; double top = 0;
  for (size_t i = 0; i < ring.size(); i++) { const auto &a = ring[i], &b = ring[(i + 1) % ring.size()]; const int n = std::max(1, (int)std::ceil(std::hypot(b.x - a.x, b.z - a.z) / 4)); for (int k = 0; k < n; k++) top = std::max(top, TOWER_GROUND(a.x + (b.x - a.x) * k / n, a.z + (b.z - a.z) * k / n)); }
  return top > BASE_SUNK ? std::max(h, std::min(top + BASE_CLEAR, std::max(h, H * 0.45))) : h;
}
inline void tower(MeshBuilder& out, const Fit& fit, const TowerSpec& spec) {
  using namespace tower_ts;
  const Ring ring0 = towerRing(fit);
  const double H = (fit.height > 0.6 * spec.height && fit.height < 1.6 * spec.height) ? fit.height : spec.height;
  const Rgb roof = spec.roof ? *spec.roof : Rgb{0.42, 0.42, 0.44};
  double y = 0;
  Ring ring = ring0;
  struct Band { double from, to; Ring ring; };
  std::vector<Band> bands;
  if (spec.base) {
    const double baseH = baseOver(ring, spec.base->height, H);
    faceBand(out, ring, 0, baseH, spec.base->face, nullptr, true);
    if (spec.base->canopy) cornice(out, ring, baseH - 0.4, spec.base->canopy->depth, 0.3, spec.base->canopy->colour);
    bands.push_back({0, baseH, ring});
    y = baseH;
  }
  for (const Tier& t : spec.tiers) {
    const double top = t.to <= 1.5 ? t.to * H : t.to;
    if (t.inset && *t.inset != 0) {
      const Ring next = insetRing(ring, *t.inset);
      capPolygon(out, ring, y, roof, 0);
      ring = next;
    }
    if (top > y) {
      if (!t.faceOverrides.empty()) {
        std::vector<char> covered(ring.size() + 64, 0);
        std::vector<int> extra;
        for (const FaceOverride& ov : t.faceOverrides) for (int e : ov.edges) { if (e >= 0 && (size_t)e < covered.size()) covered[e] = 1; }
        std::vector<int> rest;
        for (size_t i = 0; i < ring.size(); i++) if (!covered[i]) rest.push_back((int)i);
        if (!rest.empty()) faceBand(out, ring, y, top, t.face, &rest);
        for (const FaceOverride& ov : t.faceOverrides) if (!ov.edges.empty()) faceBand(out, ring, y, top, ov.face, &ov.edges);
      } else {
        faceBand(out, ring, y, top, t.face);
      }
    }
    if (t.cornice) cornice(out, ring, top, t.cornice->depth, t.cornice->height ? *t.cornice->height : 0.8, t.cornice->colour ? *t.cornice->colour : t.face.wall);
    if (top > y) bands.push_back({y, top, ring});
    y = jsMax(y, top);
  }
  for (const CornicePlace& c : spec.cornices) {
    const double at = c.at <= 1.5 ? c.at * H : c.at;
    const Band* band = nullptr;
    for (const Band& b : bands) if (at >= b.from && at <= b.to) { band = &b; break; }
    if (!band && !bands.empty()) band = &bands.back();
    cornice(out, band ? band->ring : ring, at, c.depth, c.height ? *c.height : 0.8, c.colour ? *c.colour : roof);
  }
  capPolygon(out, ring, y, roof, 0);
  for (int k = 0; k < (spec.penthouse ? *spec.penthouse : 0); k++) {
    const P2 c = centroid(ring);
    double acc = 0;
    for (size_t i = 0; i < ring.size(); i++) { const P2 p = ring[i]; const P2 q = ring[(i + 1) % ring.size()]; acc = acc + p.x * q.z - q.x * p.z; }
    const double s = std::sqrt(std::fabs(acc) / 2) * 0.22;
    box(out, c.x + (k - (*spec.penthouse - 1) / 2) * s * 1.3, y + 2, c.z, s / 2, 2, s / 2, {0.55, 0.55, 0.56}, 0);
  }
  if (spec.crown) crown(out, ring, y, *spec.crown, roof);
}

}  // namespace geo
