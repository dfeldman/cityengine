// landmarks/parts.ts — PARTIAL port: the ring helpers and box the ported landmarks and the placement need.
// Ported: edgeAt :35, longestEdge :53, roundRing :64, boxAlong :383, offsetRing :699, setbackTiers :729, clockFace :1597,
// 2026-12-13 (parisCivic): colonnade :260, friezeFor :311, entablature :326, dentilCourse :373, arcade :402, quoins :474, cupola :486,
// stair :1048 + slopedRail :1198 (a planted tread's deck goes to MeshBuilder::decks).
// NOT ported (TODO): sign/signText/bulbText/marquee/bladeSign (signage.ts is Babylon-textured), spireOn, stripRoof, faceOn, notch,
// vault, rake, deckCut, railing, arcStair, ramp, gunPit.
#pragma once
#include <functional>
#include <optional>
#include "models.hpp"
#include "column.hpp"
#include "tower.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {

struct EdgeAt { P2 a, b; double tx, tz, nx, nz, L, heading; P2 mid; };

// parts.ts:35
inline EdgeAt edgeAt(const Ring& ring, int i) {
  const P2 a = ring[i % ring.size()];
  const P2 b = ring[(i + 1) % ring.size()];
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  return {a, b, tx, tz, tz, -tx, L, std::atan2(tz, -tx), P2{(a.x + b.x) / 2, (a.z + b.z) / 2}};
}

// parts.ts:53
inline int longestEdge(const Ring& ring) {
  int best = 0;
  double L = 0;
  for (size_t i = 0; i < ring.size(); i++) { const EdgeAt e = edgeAt(ring, (int)i); if (e.L > L) { L = e.L; best = (int)i; } }
  return best;
}

// parts.ts:64
inline Ring roundRing(const Ring& ring, double r, int n = 4) {
  Ring out;
  const int N = (int)ring.size();
  for (int i = 0; i < N; i++) {
    const P2 p = ring[i], prev = ring[(i - 1 + N) % N], next = ring[(i + 1) % N];
    const double d0 = jsOr1(jsHypot({p.x - prev.x, p.z - prev.z}));
    const double d1 = jsOr1(jsHypot({next.x - p.x, next.z - p.z}));
    const double rr = std::min({r, d0 / 2, d1 / 2});
    const P2 a{p.x + ((prev.x - p.x) / d0) * rr, p.z + ((prev.z - p.z) / d0) * rr};
    const P2 b{p.x + ((next.x - p.x) / d1) * rr, p.z + ((next.z - p.z) / d1) * rr};
    for (int k = 0; k <= n; k++) {
      const double t = (double)k / n;
      const double u = 1 - t;
      out.push_back({u * u * a.x + 2 * u * t * p.x + t * t * b.x, u * u * a.z + 2 * u * t * p.z + t * t * b.z});
    }
  }
  return out;
}

// parts.ts:383 — A box turned to a heading (0 faces +z).
inline void boxAlong(MeshBuilder& out, double cx, double cy, double cz, double hx, double hy, double hz, double heading, const Rgb& c, double tag = 0) {
  const double s = std::sin(heading), co = std::cos(heading);
  auto P = [&](double dx, double dy, double dz) -> V3 { return {cx + dx * co + dz * s, cy + dy, cz - dx * s + dz * co}; };
  const std::array<std::array<V3, 4>, 6> corners = {{
    {{P(-hx, -hy, hz), P(hx, -hy, hz), P(hx, hy, hz), P(-hx, hy, hz)}},
    {{P(hx, -hy, -hz), P(-hx, -hy, -hz), P(-hx, hy, -hz), P(hx, hy, -hz)}},
    {{P(hx, -hy, hz), P(hx, -hy, -hz), P(hx, hy, -hz), P(hx, hy, hz)}},
    {{P(-hx, -hy, -hz), P(-hx, -hy, hz), P(-hx, hy, hz), P(-hx, hy, -hz)}},
    {{P(-hx, hy, hz), P(hx, hy, hz), P(hx, hy, -hz), P(-hx, hy, -hz)}},
    {{P(-hx, -hy, -hz), P(hx, -hy, -hz), P(hx, -hy, hz), P(-hx, -hy, hz)}},
  }};
  const std::array<V3, 6> normals = {{{s, 0, co}, {-s, 0, -co}, {co, 0, -s}, {-co, 0, s}, {0, 1, 0}, {0, -1, 0}}};
  for (int i = 0; i < 6; i++) out.quad(corners[i], normals[i], UVQ, c, tag);
}

// parts.ts:699 — a ring moved along each edge's own normal by d (correct on a concave ring)
inline Ring offsetRing(const Ring& ring, double d) {
  const int n = (int)ring.size();
  struct L { double px, pz, tx, tz; };
  std::vector<L> lines;
  for (int i = 0; i < n; i++) { const EdgeAt e = edgeAt(ring, i); lines.push_back({e.a.x + e.nx * d, e.a.z + e.nz * d, e.tx, e.tz}); }
  Ring out;
  for (int i = 0; i < n; i++) {
    const P2 p = ring[i];
    const L& l0 = lines[(i - 1 + n) % n];
    const L& l1 = lines[i];
    const double det = l0.tx * l1.tz - l0.tz * l1.tx;
    if (std::fabs(det) < 1e-6) { out.push_back({l1.px, l1.pz}); continue; }
    const double s = ((l1.px - l0.px) * l1.tz - (l1.pz - l0.pz) * l1.tx) / det;
    const P2 q{l0.px + l0.tx * s, l0.pz + l0.tz * s};
    out.push_back(jsHypot({q.x - p.x, q.z - p.z}) > std::fabs(d) * 6 + 1 ? p : q);
  }
  return out;
}

// parts.ts:729 — a ziggurat's tiers; face(ring, y0, y1, i) dresses each. Returns the last tier's ring and the height reached.
struct SetbackTier { double height; double inset = 0; };
struct SetbackResult { Ring ring; double y; };
inline SetbackResult setbackTiers(const Ring& ring, double y0, const std::vector<SetbackTier>& tiers,
                                  const std::function<void(const Ring&, double, double, int)>& face) {
  Ring cur = ring;
  double y = y0;
  for (size_t i = 0; i < tiers.size(); i++) {
    const SetbackTier& t = tiers[i];
    if (t.inset != 0) cur = offsetRing(cur, -t.inset);
    const double y1 = y + t.height;
    face(cur, y, y1, (int)i);
    y = y1;
  }
  return {cur, y};
}

// parts.ts:1597 — a clock face on a wall: rim disc, dial disc, hour marks. The TS also pushes the clock's request for its HANDS onto
// MeshBuilder.clocks (render/clocks.ts draws them live): a side channel with no geometry, not modelled here (nothing in geo:: reads it).
struct ClockOpts { std::optional<Rgb> dial, rim, marks, hands; std::optional<double> out; };
inline void clockFace(MeshBuilder& out, double x, double y, double z, double nx, double nz, double r, const ClockOpts& o = {}) {
  const double L = jsOr1(jsHypot({nx, nz}));
  nx /= L; nz /= L;
  const double tx = -nz, tz = nx;
  const double off = o.out ? *o.out : 0.03;
  auto P = [&](double a, double rr, double d) -> V3 { return {x + nx * d + tx * jsSin(a) * rr, y + jsCos(a) * rr, z + nz * d + tz * jsSin(a) * rr}; };
  auto discAt = [&](double rr, const Rgb& c, double d) {
    const int n = 24;
    for (int i = 0; i < n; i++) {
      const double a0 = ((double)i / n) * M_PI * 2, a1 = ((double)(i + 1) / n) * M_PI * 2;
      (void)a0;
      out.quad({{P(a1, rr, d), P(a0, rr, d), P(0, 0, d), P(0, 0, d)}}, {nx, 0, nz}, UVQ, c, 0);
    }
  };
  discAt(r * 1.1, o.rim ? *o.rim : Rgb{0.12, 0.12, 0.12}, off);
  discAt(r, o.dial ? *o.dial : Rgb{0.93, 0.92, 0.86}, off + 0.02);
  const Rgb mark = o.marks ? *o.marks : Rgb{0.1, 0.1, 0.1};
  for (int h = 0; h < 12; h++) {
    const double a = ((double)h / 12) * M_PI * 2;
    const double l = h % 3 == 0 ? 0.18 : 0.1, w = h % 3 == 0 ? 0.05 : 0.03;
    const double c[2] = {jsSin(a), jsCos(a)}, s[2] = {jsCos(a), -jsSin(a)};
    auto q = [&](double u, double v) -> V3 {
      const double px = c[0] * u * r + s[0] * v * r, py = c[1] * u * r + s[1] * v * r;
      return {x + nx * (off + 0.04) + tx * px, y + py, z + nz * (off + 0.04) + tz * px};
    };
    out.quad({{q(0.92 - l, -w), q(0.92, -w), q(0.92, w), q(0.92 - l, w)}}, {nx, 0, nz}, UVQ, mark, 0);
  }
  {  // parts.ts:1626 the request for its HANDS (render/clocks.ts; geo/clocks.hpp raise): the dial's centre a hair proud, its outward normal and radius
    ClockReq k; k.x = x + nx * (off + 0.06); k.y = y; k.z = z + nz * (off + 0.06); k.nx = nx; k.nz = nz; k.r = r;
    if (o.hands) { k.hasHands = true; k.hands = *o.hands; }
    out.clocks.push_back(k);
  }
}

// ---- 2026-12-13: the pieces facade.ts / church.ts / civic.ts call ------------------------------------------------------------------

using Frieze = std::string;  // parts.ts:308 'plain' | 'dentil' | 'triglyph' | 'modillion'

// parts.ts:311 — The frieze an order wears when the caller does not say: the canonical pairing.
inline Frieze friezeFor(const std::optional<ColumnOrder>& order) {
  return order && *order == ColumnOrder::doric ? "triglyph" : order && *order == ColumnOrder::ionic ? "dentil" : order && *order == ColumnOrder::corinthian ? "modillion" : "plain";
}

struct EntablatureOpts { std::optional<Rgb> colour; std::optional<double> tag; std::optional<Frieze> frieze; };
// parts.ts:326 — The ORNAMENT on an entablature already drawn as a plain band from a to b. Draws FACING +z.
inline void entablature(MeshBuilder& out, const P2& a, const P2& b, double y0, double height, double front, double bays, const EntablatureOpts& opts = {}) {
  const Frieze f = opts.frieze ? *opts.frieze : "plain";
  if (f == "plain") return;
  const Rgb c = opts.colour ? *opts.colour : Rgb{0.86, 0.84, 0.78};
  const double tag = opts.tag ? *opts.tag : 0;
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 0.5 || height < 0.35) return;
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  const double ang = jsAtan2(nx, nz);
  auto put = [&](double u, double y, double hx, double hy, double hz) {
    boxAlong(out, a.x + tx * u + nx * front, y, a.z + tz * u + nz * front, hx, hy, hz, ang, c, tag);
  };
  if (f == "dentil") {  // parts.ts:343
    const double w = jsMin(0.26, height * 0.22);
    const double n = jsMax(2, jsRound(L / (w * 3)));
    const double y = y0 + height * 0.74;
    for (int k = 0; k < n; k++) put(((k + 0.5) / n) * L, y, w / 2, height * 0.1, w * 0.55);
    return;
  }
  if (f == "modillion") {  // parts.ts:351
    const double n = jsMax(2, jsRound(L / jsMax(1.1, height * 1.5)));
    const double y = y0 + height * 0.7;
    for (int k = 0; k < n; k++) put(((k + 0.5) / n) * L, y, jsMin(0.22, height * 0.2), height * 0.18, jsMin(0.45, height * 0.35));
    return;
  }
  const double n = jsMax(2, bays > 0 ? bays * 2 : jsRound(L / jsMax(1, height * 1.1)));  // parts.ts:358
  const double w = jsMin(height * 0.2, (L / n) * 0.34);
  const double y = y0 + height * 0.52;
  for (int k = 0; k <= n; k++) {
    const double u = (k / n) * L;
    put(u, y, w, height * 0.26, 0.1);
    for (double s : {-1.0, 1.0}) put(u + s * w * 0.42, y, w * 0.13, height * 0.26, 0.17);
  }
}

struct ColonnadeOpts {
  std::optional<double> radius, out, entablature;
  std::optional<Rgb> colour, trim;
  std::string material;  // '' = 'ashlar'
  std::optional<ColumnOrder> order;
  std::optional<ColumnTier> tier;
  bool flutes = false;
  std::optional<Frieze> frieze;
};

// parts.ts:260 — A colonnade along one side of the ring: n columns between a and b, standing out proud, under an entablature.
inline void colonnade(MeshBuilder& out, const P2& a, const P2& b, double y0, double height, double n, const ColonnadeOpts& opts = {}) {
  const double r = opts.radius ? *opts.radius : 0.55;
  const double o = opts.out ? *opts.out : 1.2;
  const Rgb c = opts.colour ? *opts.colour : Rgb{0.86, 0.84, 0.78};
  const double tag = surfaceTag(!opts.material.empty() ? opts.material : "ashlar");
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  const double ent = opts.entablature ? *opts.entablature : 1.4;
  const double ang = jsAtan2(nx, nz);
  for (int i = 0; i < n; i++) {
    const double u = ((i + 0.5) / n) * L;
    const double x = a.x + tx * u + nx * o;
    const double z = a.z + tz * u + nz * o;
    ColumnOpts co; co.order = opts.order; co.tier = opts.tier; co.tag = tag; co.heading = ang; co.flutes = opts.flutes; co.trim = opts.trim;
    classicalColumn(out, x, z, y0, y0 + height + 0.24, r, c, co);
  }
  const double mx = a.x + tx * (L / 2) + nx * o;
  const double mz = a.z + tz * (L / 2) + nz * o;
  boxAlong(out, mx, y0 + height + ent / 2 + 0.2, mz, L / 2, ent / 2, o * 0.8, ang, c, tag);
  const Frieze frieze = opts.frieze ? *opts.frieze : (opts.tier && *opts.tier == ColumnTier::far ? Frieze("plain") : friezeFor(opts.order));
  EntablatureOpts eo; eo.colour = c; eo.tag = tag; eo.frieze = frieze;
  entablature(out, a, b, y0 + height + 0.2, ent, o * 1.8, n, eo);
}

// parts.ts:373 — A DENTIL (or modillion) course round a whole ring, for a cornice that has no colonnade under it. Faces +z per edge.
inline void dentilCourse(MeshBuilder& out, const Ring& ring, double y, double height, double front, const Rgb& colour,
                         const std::string& material = "ashlar", const Frieze& frieze = "dentil") {
  const double tag = surfaceTag(material);
  for (size_t i = 0; i < ring.size(); i++) {
    const EdgeAt e = edgeAt(ring, (int)i);
    EntablatureOpts eo; eo.colour = colour; eo.tag = tag; eo.frieze = frieze;
    entablature(out, e.a, e.b, y, height, front, 0, eo);
  }
}

struct ArcadeOpts {
  std::optional<double> depth;
  std::optional<Rgb> colour, shade, trim;
  std::string material;
  bool piers = false;
  std::optional<ColumnOrder> order;
  std::optional<ColumnTier> tier;
};

// parts.ts:402 — An arcade along an edge: piers or columns, the opening to the springing, an arch head filled, an archivolt.
inline void arcade(MeshBuilder& out, const P2& a, const P2& b, double y0, double height, double n, const ArcadeOpts& opts = {}) {
  const Rgb c = opts.colour ? *opts.colour : Rgb{0.85, 0.83, 0.77};
  const double tag = surfaceTag(!opts.material.empty() ? opts.material : "ashlar");
  const Rgb shade = opts.shade ? *opts.shade : Rgb{0.12, 0.12, 0.13};
  const double d = opts.depth ? *opts.depth : 0.4;
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  const double ang = jsAtan2(nx, nz);
  const double bay = L / n;
  const double spring = y0 + height * 0.72;
  for (int i = 0; i <= n; i++) {
    const double u = i * bay;
    const double px = a.x + tx * u + nx * d / 2;
    const double pz = a.z + tz * u + nz * d / 2;
    if (opts.piers) {
      boxAlong(out, px, y0 + height / 2, pz, bay * 0.14, height / 2, d / 2, ang, c, tag);
      continue;
    }
    ColumnOpts co; co.order = opts.order; co.tier = opts.tier; co.tag = tag; co.heading = ang; co.trim = opts.trim;
    classicalColumn(out, px, pz, y0, spring, bay * 0.13, c, co);
    boxAlong(out, px, (spring + y0 + height) / 2, pz, bay * 0.14, (y0 + height - spring) / 2, d / 2, ang, c, tag);
  }
  for (int i = 0; i < n; i++) {
    const double u = (i + 0.5) * bay;
    const double x = a.x + tx * u;
    const double z = a.z + tz * u;
    const double halfW = bay * 0.35;
    boxAlong(out, x + nx * d * 0.2, y0 + (spring - y0) / 2, z + nz * d * 0.2, halfW, (spring - y0) / 2, d * 0.2, ang, shade, 0);
    const double rise = jsMin(halfW, (y0 + height - spring) * 0.92);
    const int seg = 8;
    auto P = [&](double uu, double y, double o) -> V3 { return {x + tx * uu + nx * o, y, z + tz * uu + nz * o}; };
    const double o0 = d * 0.2;
    for (int k = 0; k < seg; k++) {
      const double a0 = M_PI * ((double)k / seg);
      const double a1 = M_PI * ((double)(k + 1) / seg);
      out.quad({{P(-halfW * jsCos(a0), spring, o0), P(-halfW * jsCos(a1), spring, o0),
                 P(-halfW * jsCos(a1), spring + rise * jsSin(a1), o0), P(-halfW * jsCos(a0), spring + rise * jsSin(a0), o0)}},
               {nx, 0, nz}, UVQ, shade, 0);
    }
    for (int k = 0; k < seg; k++) {
      const double am = M_PI * ((k + 0.5) / seg);
      const double uu = -halfW * jsCos(am);
      const double yv = spring + rise * jsSin(am);
      boxAlong(out, x + tx * uu + nx * d * 0.5, yv, z + tz * uu + nz * d * 0.5,
               jsMax(0.12, (M_PI * halfW) / (seg * 2.1)), jsMax(0.12, rise * 0.1), d / 2, ang, c, tag);
    }
  }
}

// parts.ts:474 — Quoins up a corner of the ring: alternating long and short blocks, as a stone building's corners are.
inline void quoins(MeshBuilder& out, const P2& at, double heading, double y0, double y1, const Rgb& colour, const std::string& material = "ashlar") {
  const double tag = surfaceTag(material);
  int i = 0;
  for (double y = y0; y < y1; y += 0.65, i++) {
    const double w = i % 2 == 0 ? 0.85 : 0.5;
    boxAlong(out, at.x, y + 0.3, at.z, w, 0.3, 0.55, heading, colour, tag);
  }
}

struct CupolaOpts {
  std::optional<double> drum, dome;
  std::optional<Rgb> colour, domeColour;
  std::string material, domeMaterial;  // '' = 'ashlar' / 'copper'
  std::optional<bool> lantern;
};
// parts.ts:486 — A cupola or dome on a point: an octagonal drum with its windows, and a dome or a spire on top.
inline void cupola(MeshBuilder& out, const P2& at, double y0, double r, const CupolaOpts& opts = {}) {
  const Rgb c = opts.colour ? *opts.colour : Rgb{0.86, 0.84, 0.78};
  const Rgb dc = opts.domeColour ? *opts.domeColour : Rgb{0.35, 0.55, 0.48};
  const double dtag = surfaceTag(!opts.domeMaterial.empty() ? opts.domeMaterial : "copper");
  const double drum = opts.drum ? *opts.drum : r * 1.6;
  const double dome = opts.dome ? *opts.dome : r * 1.1;
  const int sides = 8;
  const std::string mat = !opts.material.empty() ? opts.material : "ashlar";
  auto ring = [&](double rr) { Ring o; for (int k = 0; k < sides; k++) o.push_back({at.x + jsCos(((double)k / sides) * M_PI * 2) * rr, at.z + jsSin(((double)k / sides) * M_PI * 2) * rr}); return o; };
  TowerFace pf; pf.kind = FaceKind::punched; pf.wall = c; pf.glass = Rgb{0.2, 0.22, 0.24}; pf.pitch = r * 0.8; pf.floor = drum; pf.solid = 0.55; pf.material = mat;
  faceBand(out, ring(r), y0, y0 + drum, pf);
  const int courses = 5;
  for (int k = 0; k < courses; k++) {
    const double a0 = ((double)k / courses) * (M_PI / 2);
    const double a1 = ((double)(k + 1) / courses) * (M_PI / 2);
    const Ring r0 = ring(r * jsCos(a0) + 0.01);
    const Ring r1 = ring(r * jsCos(a1) + 0.01);
    const double y0d = y0 + drum + dome * jsSin(a0);
    const double y1d = y0 + drum + dome * jsSin(a1);
    for (int i = 0; i < sides; i++) {
      const int j = (i + 1) % sides;
      out.quad({{{r0[i].x, y0d, r0[i].z}, {r0[j].x, y0d, r0[j].z}, {r1[j].x, y1d, r1[j].z}, {r1[i].x, y1d, r1[i].z}}},
               {jsCos(((i + 0.5) / sides) * M_PI * 2), 0.4, jsSin(((i + 0.5) / sides) * M_PI * 2)}, UVQ, dc, dtag);
    }
  }
  if (!opts.lantern || *opts.lantern) {
    TowerFace bf; bf.kind = FaceKind::blank; bf.wall = c; bf.material = mat;
    faceBand(out, ring(r * 0.28), y0 + drum + dome, y0 + drum + dome + r * 0.5, bf);
    box(out, at.x, y0 + drum + dome + r * 0.72, at.z, r * 0.06, r * 0.22, r * 0.06, dc, dtag);
  }
}

// parts.ts:1198 — The sloped handrail up one side of a flight: posts and a swept square section, following `line` (the nosings, foot first).
inline void slopedRail(MeshBuilder& out, const std::vector<V3>& line, const std::string& kind, double sx, double sz) {
  if (line.size() < 2) return;
  const Rgb DARKRAIL = {0.17, 0.18, 0.21};
  const double h = 1.05;
  const double r = 0.035;
  const double mtag = surfaceTag("metal");
  double L = 0;
  for (size_t i = 1; i < line.size(); i++) L += jsHypot({line[i][0] - line[i - 1][0], line[i][2] - line[i - 1][2]});
  const double n = jsMax(1, jsRound(L / 1.6));
  const double heading = jsAtan2(sz, -sx);
  if (kind != "solid") {
    for (int j = 0; j <= n; j++) {
      const V3& p = line[(size_t)jsRound((j * (double)(line.size() - 1)) / n)];
      boxAlong(out, p[0], p[1] + h / 2, p[2], 0.035, h / 2, 0.035, heading, DARKRAIL, mtag);
    }
  }
  auto off = [&](const V3& p, double du, double dy) -> V3 { return {p[0] + sx * du, p[1] + dy, p[2] + sz * du}; };
  for (size_t i = 1; i < line.size(); i++) {
    const V3 A = {line[i - 1][0], line[i - 1][1] + h, line[i - 1][2]};
    const V3 B = {line[i][0], line[i][1] + h, line[i][2]};
    const double D[4][4] = {{-r, r, r, r}, {r, r, r, -r}, {r, -r, -r, -r}, {-r, -r, -r, r}};
    for (const auto& dd : D) {
      const double d00 = dd[0], d01 = dd[1], d10 = dd[2], d11 = dd[3];
      const std::array<V3, 4> q = {{off(A, d00, d01), off(B, d00, d01), off(B, d10, d11), off(A, d10, d11)}};
      const V3 e1 = {q[1][0] - q[0][0], q[1][1] - q[0][1], q[1][2] - q[0][2]};
      const V3 e2 = {q[3][0] - q[0][0], q[3][1] - q[0][1], q[3][2] - q[0][2]};
      const V3 nm = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
      const double l = jsOr1(jsHypot({nm[0], nm[1], nm[2]}));
      out.quad(q, {nm[0] / l, nm[1] / l, nm[2] / l}, UVQ, DARKRAIL, mtag);
    }
    if (kind == "solid" || kind == "glass") {
      const Rgb c = kind == "glass" ? Rgb{0.56, 0.66, 0.7} : Rgb{0.74, 0.73, 0.7};
      const double itag = surfaceTag(kind == "glass" ? "glass" : "concrete");
      const std::array<V3, 4> q = {{{line[i - 1][0], line[i - 1][1] + 0.05, line[i - 1][2]}, {line[i][0], line[i][1] + 0.05, line[i][2]},
                                    {B[0], B[1] - r, B[2]}, {A[0], A[1] - r, A[2]}}};
      for (double sg : {-1.0, 1.0}) out.quad(q, {sg * sx, 0, sg * sz}, UVQ, c, itag);
    }
  }
}

struct StairResult { Ring bottom, top; double run, steps, riser, tread; };  // parts.ts:998
using StairRail = std::string;  // 'none' | 'left' | 'right' | 'both'
struct StairOpts {
  std::optional<double> riser, run, from, to, splay, landing;
  std::string tread;       // '' = by preset: 'paving' | 'grass' | 'planted' | 'alternate'
  StairRail rail;          // '' = 'none'
  std::string railKind;    // '' = 'posts'
  std::string anchor;      // '' = 'bottom' | 'top'
  std::string preset;      // '' | 'esplanade' | 'terrace'
  std::optional<Rgb> colour, treadColour, grass;
  std::string material;    // '' = 'concrete'
};

// parts.ts:1048 — A STEPPED FLIGHT BETWEEN TWO LEVELS, drawn as ONE SOLID (see the TS comment for the derivation of every size).
// A planted tread deeper than 1.2 m is recorded in out.decks (parts.ts:1135).
inline StairResult stair(MeshBuilder& out, const P2& a, const P2& b, double y0, double y1, const StairOpts& opts = {}) {
  const std::string& pre = opts.preset;
  const double riser = jsMax(0.04, opts.riser ? *opts.riser : (pre == "esplanade" ? 0.2 : pre == "terrace" ? 0.45 : 0.15));
  const std::string treadKind = !opts.tread.empty() ? opts.tread : (pre == "esplanade" ? "alternate" : pre == "terrace" ? "planted" : "paving");
  const std::string anchor = !opts.anchor.empty() ? opts.anchor : "bottom";
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double nx = tz;
  const double nz = -tx;
  const double from = jsMax(0, jsMin(1, opts.from ? *opts.from : 0));
  const double to = jsMax(from + 0.02, jsMin(1, opts.to ? *opts.to : 1));
  const double u0 = from * L;
  const double u1 = to * L;
  const double rise = jsMax(0.05, y1 - y0);
  const double count = jsMax(1, jsRound(rise / riser));
  const double rA = rise / count;
  const double deriveTread = pre == "terrace" ? jsMax(1.8, rA * 4)
    : pre == "esplanade" ? jsMax(1.2, rA * 2.5)
    : jsMax(jsMax(0.26, 0.63 - 2 * rA), rA * 2.5);
  const double td = opts.run ? jsMax(0.1, *opts.run / count) : deriveTread;
  const double runTotal = td * count;
  const double landing = anchor == "top" ? 0 : jsMax(0, opts.landing ? *opts.landing : 0);
  const double dir = anchor == "bottom" ? 1 : -1;
  const double v00 = anchor == "bottom" ? 0 : runTotal + landing;
  const double vTop = v00 + dir * runTotal;
  const double vBack = vTop + dir * landing;
  const Rgb colour = opts.colour ? *opts.colour : Rgb{0.76, 0.75, 0.72};
  const double tag = surfaceTag(!opts.material.empty() ? opts.material : "concrete");
  const Rgb paving = opts.treadColour ? *opts.treadColour : colour;
  const Rgb grass = opts.grass ? *opts.grass : Rgb{0.42, 0.55, 0.3};
  const double gtag = 0;
  const double splay = jsMax(0, opts.splay ? *opts.splay : 0);
  const double ex = (splay * (u1 - u0)) / 2;

  auto P = [&](double u, double v, double h) -> V3 { return {a.x + tx * u + nx * v, h, a.z + tz * u + nz * v}; };
  auto uL = [&](double f) { return u0 - ex * (1 - f); };
  auto uR = [&](double f) { return u1 + ex * (1 - f); };
  auto treadColourAt = [&](int k) -> std::pair<Rgb, double> {
    return (treadKind == "grass" || (treadKind == "alternate" && k % 2 == 0)) ? std::make_pair(grass, gtag) : std::make_pair(paving, tag);
  };

  for (int k = 0; k < count; k++) {
    const double f0 = k / count;
    const double f1 = (k + 1) / count;
    const double vA = v00 + dir * (k * td);
    const double vB = vA + dir * td;
    const double yb = y0 + k * rA;
    const double yt = y0 + (k + 1) * rA;
    out.quad({{P(uL(f0), vA, yb), P(uR(f0), vA, yb), P(uR(f0), vA, yt), P(uL(f0), vA, yt)}}, {-dir * nx, 0, -dir * nz}, UVQ, colour, tag);
    const auto tcp = treadColourAt(k);
    const Rgb tc = tcp.first;
    const double ttag = tcp.second;
    const double nose = jsMin(0.07, td * 0.25);
    const double vN = vA + dir * nose;
    out.quad({{P(uL(f0), vA, yt), P(uR(f0), vA, yt), P(uR(f0), vN, yt), P(uL(f0), vN, yt)}}, {0, 1, 0}, UVQ, colour, tag);
    out.quad({{P(uL(f0), vN, yt), P(uR(f0), vN, yt), P(uR(f1), vB, yt), P(uL(f1), vB, yt)}}, {0, 1, 0}, UVQ, tc, ttag);
    if (treadKind == "planted" && td > 1.2) {  // parts.ts:1135 a tread deep enough to be a planter is a DECK (MeshBuilder::decks)
      const std::array<V3, 4> q = {P(uL(f0), vA, yt), P(uR(f0), vA, yt), P(uR(f1), vB, yt), P(uL(f1), vB, yt)};
      DeckReq d; for (const V3& pp : q) d.ring.push_back({pp[0], pp[2]}); d.y = yt; out.decks.push_back(d);
    }
    for (double sgn : {-1.0, 1.0}) {
      const double ua = sgn < 0 ? uL(f0) : uR(f0);
      const double ub = sgn < 0 ? uL(f1) : uR(f1);
      const double dx = tx * (ub - ua) + nx * (vB - vA);
      const double dz = tz * (ub - ua) + nz * (vB - vA);
      double ex2 = -dz;
      double ez2 = dx;
      if ((ex2 * tx + ez2 * tz) * sgn < 0) { ex2 = -ex2; ez2 = -ez2; }
      const double el = jsOr1(jsHypot({ex2, ez2}));
      out.quad({{P(ua, vA, y0), P(ub, vB, y0), P(ub, vB, yt), P(ua, vA, yt)}}, {ex2 / el, 0, ez2 / el}, UVQ, colour, tag);
    }
  }
  if (landing > 0) {
    out.quad({{P(uL(1), vTop, y1), P(uR(1), vTop, y1), P(uR(1), vBack, y1), P(uL(1), vBack, y1)}}, {0, 1, 0}, UVQ, paving, tag);
    for (double sgn : {-1.0, 1.0}) {
      const double u = sgn < 0 ? uL(1) : uR(1);
      out.quad({{P(u, vTop, y0), P(u, vBack, y0), P(u, vBack, y1), P(u, vTop, y1)}}, {sgn * tx, 0, sgn * tz}, UVQ, colour, tag);
    }
  }
  out.quad({{P(uL(0), v00, y0), P(uR(0), v00, y0), P(uR(1), vBack, y0), P(uL(1), vBack, y0)}}, {0, -1, 0}, UVQ, colour, tag);
  out.quad({{P(uL(1), vBack, y0), P(uR(1), vBack, y0), P(uR(1), vBack, y1), P(uL(1), vBack, y1)}}, {dir * nx, 0, dir * nz}, UVQ, colour, tag);

  const V3 f0a = P(uL(0), v00, y0), f0b = P(uR(0), v00, y0), h0a = P(uL(1), vBack, y1), h0b = P(uR(1), vBack, y1);
  const Ring foot = {{f0a[0], f0a[2]}, {f0b[0], f0b[2]}};
  const Ring head = {{h0a[0], h0a[2]}, {h0b[0], h0b[2]}};

  const std::string rail = !opts.rail.empty() ? opts.rail : "none";
  if (rail != "none") {
    for (double sgn : {-1.0, 1.0}) {
      if (rail == "left" && sgn > 0) continue;
      if (rail == "right" && sgn < 0) continue;
      std::vector<V3> line;
      for (int k = 0; k <= count; k++) {
        const double f = k / count;
        line.push_back(P(sgn < 0 ? uL(f) : uR(f), v00 + dir * (k * td), y0 + k * rA));
      }
      slopedRail(out, line, !opts.railKind.empty() ? opts.railKind : "posts", tx * sgn, tz * sgn);
    }
  }
  return {foot, head, runTotal + landing, count, rA, td};
}

// parts.ts:569 A face on one edge of a ring: a faceBand pushed `offset` out along the edge's normal (added for columbus)
inline void faceOn(MeshBuilder& out, const Ring& ring, int edge, double y0, double y1, const TowerFace& f, double offset = 0) {
  const P2 a = ring[edge % ring.size()];
  const P2 b = ring[(edge + 1) % ring.size()];
  double L = jsHypot({b.x - a.x, b.z - a.z});
  if (!L) L = 1;
  const double nx = (b.z - a.z) / L;
  const double nz = -(b.x - a.x) / L;
  faceBand(out, Ring{P2{a.x + nx * offset, a.z + nz * offset}, P2{b.x + nx * offset, b.z + nz * offset},
                     P2{b.x + nx * (offset - 0.01), b.z + nz * (offset - 0.01)}, P2{a.x + nx * (offset - 0.01), a.z + nz * (offset - 0.01)}},
           y0, y1, f);
}

}  // namespace geo
