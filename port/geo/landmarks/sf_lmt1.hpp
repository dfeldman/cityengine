// lmT1: SF builders that call tower()/facade()/bankTemple() and then draw more (the hand cases the old generator of the tower rows lists as
// "draws more than its tower()"). Line-by-line; `// file.ts:N` tags. Sources: sf/districts/{bank-temples,market-mid,market-west,manual-1,
// tierA-1..4,model-opus,model-2,civic-1,parks,rebuild-e15,fidi-3}.ts, sf/oddities.ts, sf/experiments/{e9,e14}.ts, sf/batches/{b3,b4,b11}.ts.
// The signs side channel (sign()/signText) is a documented no-op.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "facade.hpp"
#include "sf_lmt2_common.hpp"
#include "signage.hpp"
#include "sf_temple_of_music.hpp"

namespace geo {
namespace lmt1 {

using lmt2::bladeSign;
using lmt2::BladeOpts;
using lmt2::edgeFacing;
using lmt2::turned;

// parts.ts signText: the signs side channel, a documented no-op
inline void lmt1SignNoop(MeshBuilder&, const std::string&, double, double, double, double, const Rgb&) {}

// ---- small constructors for the TS literals ----
struct TFB {
  TowerFace f;
  TFB(FaceKind k, const Rgb& wall) { f.kind = k; f.wall = wall; }
  TFB& glass(const Rgb& g) { f.glass = g; return *this; }
  TFB& pitch(double v) { f.pitch = v; return *this; }
  TFB& floor(double v) { f.floor = v; return *this; }
  TFB& solid(double v) { f.solid = v; return *this; }
  TFB& depth(double v) { f.depth = v; return *this; }
  TFB& mat(const char* m) { f.material = m; return *this; }
  TFB& arched() { f.arched = true; return *this; }
  TFB& glassIsWall() { f.glassIsWall = true; return *this; }
  operator TowerFace() const { return f; }
};
inline Tier mkTier(double to, const TowerFace& f) { Tier t; t.to = to; t.face = f; return t; }
inline Crown mkCrown(const char* kind, double h, std::optional<Rgb> col = std::nullopt, const char* mat = "") {
  Crown c; c.kind = kind; c.height = h; c.colour = col; c.material = mat; return c;
}
inline Fit withHeight(const Fit& fit, double h) { Fit f = fit; f.height = h; return f; }
inline Fit withRing(const Fit& fit, const Ring& r) { Fit f = fit; f.ring = r; return f; }
inline Bands mkBands(const char* a, const char* b, const char* t) { Bands bd; bd.aboveGround = a; bd.belowTop = b; bd.top = t; return bd; }
inline Entrance mkEntrance(const char* kind, double steps) { Entrance en; en.at = "centre"; en.kind = kind; en.steps = steps; return en; }
inline Ground mkGround(const char* kind, double storeys, const char* material) { Ground g; g.kind = kind; g.storeys = storeys; g.material = material; return g; }
inline Shaft mkShaft(double storeys, const char* windows, const char* material) { Shaft s; s.storeys = storeys; s.windows = windows; s.material = material; return s; }

// ---- parts.ts :191 marquee, :522 spireOn, :554 stripRoof (not in parts.hpp) ----
struct MarqueeOpts { std::optional<Rgb> body, band, letters, bulbs; std::optional<double> height, heading; };
// parts.ts:191
inline void marquee(MeshBuilder& out, double cx, double y, double z, double w, double out_, const std::string& name, const MarqueeOpts& opts = {}) {
  const Rgb body = opts.body ? *opts.body : Rgb{0.72, 0.16, 0.14};
  const Rgb band = opts.band ? *opts.band : Rgb{0.96, 0.95, 0.9};
  const Rgb letters = opts.letters ? *opts.letters : Rgb{0.1, 0.1, 0.12};
  const Rgb bulbs = opts.bulbs ? *opts.bulbs : Rgb{1, 0.92, 0.7};
  const double h = opts.height ? *opts.height : 2.2;
  const double a = opts.heading ? *opts.heading : 0;
  const double metal = surfaceTag("metal");
  auto put = [&](double u, double v, double o, double hu, double hv, double ho, const Rgb& c, double tag) {
    double x, zz;
    turned(cx, z, cx + u, z + o, a, x, zz);
    boxAlong(out, x, v, zz, hu, hv, ho, a, c, tag);
  };
  put(0, y, out_ / 2, w, h / 2, out_ / 2, body, metal);
  put(0, y - h / 2 - 0.02, out_ / 2, w * 0.95, 0.03, out_ * 0.45, Rgb{1, 0.94, 0.78}, EMIT);
  put(0, y, out_ + 0.02, w * 0.98, h * 0.34, 0.03, band, 0);
  { double sx, sz; turned(cx, z, cx, z + out_ + 0.06, a, sx, sz); signText(out, name, sx, y, sz, h * 0.26, letters, a); }
  for (const double sgn : {-1.0, 1.0}) put(sgn * (w + 0.02), y, out_ / 2, 0.03, h * 0.34, out_ * 0.45, band, 0);
  const double n = jsMax(6, jsRound((w * 2) / 0.6));
  for (int i = 0; i <= n; i++) {
    const double u = -w + (i * 2 * w) / n;
    put(u, y + h / 2 - 0.12, out_ + 0.04, 0.07, 0.07, 0.07, bulbs, EMIT);
    put(u, y - h / 2 + 0.12, out_ + 0.04, 0.07, 0.07, 0.07, bulbs, EMIT);
  }
}

struct SpireOpts { std::optional<Rgb> colour, spireColour; std::string material, spireMaterial; std::optional<int> sides; std::optional<bool> belfry; };
// parts.ts:522
inline void spireOn(MeshBuilder& out, const P2& at, double y0, double r, double shaft, double spire, const SpireOpts& opts = {}) {
  const Rgb c = opts.colour ? *opts.colour : Rgb{0.86, 0.84, 0.78};
  const Rgb sc = opts.spireColour ? *opts.spireColour : Rgb{0.35, 0.4, 0.42};
  const double stag = surfaceTag(!opts.spireMaterial.empty() ? opts.spireMaterial : "tile");
  const int sides = opts.sides ? *opts.sides : 4;
  auto ringAt = [&](double rr) {
    Ring R;
    for (int k = 0; k < sides; k++) {
      const double a = ((k + 0.5) / sides) * M_PI * 2;
      R.push_back({at.x + jsCos(a) * rr, at.z + jsSin(a) * rr});
    }
    return R;
  };
  const Ring shaftRing = ringAt(r);
  { TowerFace f; f.kind = FaceKind::blank; f.wall = c; f.material = !opts.material.empty() ? opts.material : "ashlar"; faceBand(out, shaftRing, y0, y0 + shaft, f); }
  if (!opts.belfry || *opts.belfry) {
    for (size_t i = 0; i < shaftRing.size(); i++) {
      const EdgeAt e = edgeAt(shaftRing, (int)i);
      boxAlong(out, e.mid.x + e.nx * 0.06, y0 + shaft - r * 1.1, e.mid.z + e.nz * 0.06, e.L * 0.28, r * 0.75, 0.06, e.heading, Rgb{0.12, 0.12, 0.14}, 0);
    }
  }
  const P2 top{at.x, at.z};
  for (size_t i = 0; i < shaftRing.size(); i++) {
    const size_t j = (i + 1) % shaftRing.size();
    const P2 a = shaftRing[i];
    const P2 b = shaftRing[j];
    out.quad({V3{a.x, y0 + shaft, a.z}, V3{b.x, y0 + shaft, b.z}, V3{top.x, y0 + shaft + spire, top.z}, V3{top.x, y0 + shaft + spire, top.z}},
             V3{(a.x + b.x) / 2 - at.x, spire / jsMax(1, r) * 0.2, (a.z + b.z) / 2 - at.z}, UVQ, sc, stag);
  }
  box(out, at.x, y0 + shaft + spire + r * 0.18, at.z, r * 0.05, r * 0.18, r * 0.05, sc, stag);
}

// parts.ts:554
inline void stripRoof(MeshBuilder& out, const Ring& ring, double y, double rise, const Rgb& colour, const char* material = "tile") {
  const Ring inner = insetRing(ring, jsMax(0.5, jsMin(6, rise)));
  const double tag = surfaceTag(material);
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    out.quad({V3{ring[i].x, y, ring[i].z}, V3{ring[j].x, y, ring[j].z}, V3{inner[j].x, y + rise, inner[j].z}, V3{inner[i].x, y + rise, inner[i].z}}, V3{0, 0.8, 0}, UVQ, colour, tag);
  }
  for (size_t i = 1; i + 1 < inner.size(); i++) {
    out.quad({V3{inner[0].x, y + rise, inner[0].z}, V3{inner[i].x, y + rise, inner[i].z}, V3{inner[i + 1].x, y + rise, inner[i + 1].z}, V3{inner[0].x, y + rise, inner[0].z}}, V3{0, 1, 0}, UVQ, colour, tag);
  }
}

// ---- market-mid.ts file-locals ----
struct RB { double cx, cz, w, d; };
// market-mid.ts:20
inline RB ringBox(const Ring& ring) {
  double x0 = ring[0].x, x1 = ring[0].x, z0 = ring[0].z, z1 = ring[0].z;
  for (const P2& p : ring) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
  return {(x0 + x1) / 2, (z0 + z1) / 2, x1 - x0, z1 - z0};
}
// market-mid.ts:16
inline double specHeight(const Fit& fit, double sHeight) { return fit.height > 0.6 * sHeight && fit.height < 1.6 * sHeight ? fit.height : sHeight; }
// market-mid.ts:27 — a dome of radius r and height h standing at y, in courses of 16 sides
inline void mmDome(MeshBuilder& out, double cx, double cz, double y, double r, double h, const Rgb& c, double tag, int courses = 6) {
  for (int k = 0; k < courses; k++) {
    const double a0 = ((double)k / courses) * (M_PI / 2);
    const double a1 = ((double)(k + 1) / courses) * (M_PI / 2);
    prism(out, cx, cz, y + h * jsSin(a0), y + h * jsSin(a1), r * jsCos(a0), 16, c, tag, jsMax(0.001, r * jsCos(a1)), false);
  }
}
struct RC { double x, z, nx, nz; };
// market-mid.ts:40
inline RC roundCorner(const Ring& ring) {
  const RB c = ringBox(ring);
  int bi = -1, bn = 0;
  const int N = (int)ring.size();
  for (int i = 0; i < N; i++) {
    int n = 0;
    while (n < N) {
      const P2 a = ring[(i + n) % N];
      const P2 b = ring[(i + n + 1) % N];
      if (jsHypot({b.x - a.x, b.z - a.z}) > 4.5) break;
      n++;
    }
    if (n > bn) { bi = i; bn = n; }
  }
  double x, z;
  if (bn >= 3) {
    const P2 a = ring[(bi + (int)std::floor(bn / 2.0)) % N];
    const P2 b = ring[(bi + (int)std::ceil(bn / 2.0)) % N];
    x = (a.x + b.x) / 2;
    z = (a.z + b.z) / 2;
  } else {
    x = c.cx + c.w / 2;
    z = c.cz - c.d / 2;
  }
  const double l = jsOr1(jsHypot({x - c.cx, z - c.cz}));
  return {x, z, (x - c.cx) / l, (z - c.cz) / l};
}
// market-mid.ts:68 — a cornice round a ring whose top is at y
inline void mmLedge(MeshBuilder& out, const Ring& ring, double y, double depth, double h, const Rgb& c, const char* material = "ashlar") {
  const Ring outer = insetRing(ring, -depth);
  TowerFace f; f.kind = FaceKind::blank; f.wall = c; f.material = material;
  faceBand(out, outer, y - h, y, f);
  capPolygon(out, outer, y, c, surfaceTag(material));
}
// market-mid.ts:77
inline bool inside(const Ring& ring, double x, double z) {
  bool c = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const P2 a = ring[i];
    const P2 b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) c = !c;
  }
  return c;
}
// market-mid.ts:110
inline double inRadius(const Ring& ring, double x, double z) {
  double best = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double dx = b.x - a.x;
    const double dz = b.z - a.z;
    const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / jsOr1(dx * dx + dz * dz)));
    best = jsMin(best, jsHypot({x - a.x - dx * t, z - a.z - dz * t}));
  }
  return best;
}
struct CS { double cx, cz, r; };
// market-mid.ts:91
inline CS crownSpot(const Ring& ring, double lean = 0) {
  const RB b = ringBox(ring);
  const double z0 = b.cz - b.d / 2;
  double bcx = b.cx, bcz = b.cz, br = 0, bscore = -INFINITY;
  const int n = 24;
  for (int i = 0; i <= n; i++) {
    for (int j = 0; j <= n; j++) {
      const double x = b.cx - b.w / 2 + (b.w * i) / n;
      const double z = z0 + (b.d * j) / n;
      if (!inside(ring, x, z)) continue;
      const double r = inRadius(ring, x, z);
      const double score = r - lean * (z - z0);
      if (score > bscore) { bcx = x; bcz = z; br = r; bscore = score; }
    }
  }
  return {bcx, bcz, br};
}

// ---- market-west.ts file-locals ----
// market-west.ts:747
inline double longestEdgeLen(const Ring& ring) { return edgeAt(ring, longestEdge(ring)).L; }
// market-west.ts:752
inline int sharpestCorner(const Ring& ring) {
  int best = 0;
  double bestDot = 2;
  const int N = (int)ring.size();
  for (int i = 0; i < N; i++) {
    const P2 p = ring[i];
    const P2 prev = ring[(i - 1 + N) % N];
    const P2 next = ring[(i + 1) % N];
    const double ax = p.x - prev.x, az = p.z - prev.z;
    const double bx = next.x - p.x, bz = next.z - p.z;
    const double al = jsOr1(jsHypot({ax, az})), bl = jsOr1(jsHypot({bx, bz}));
    const double dot = (ax * bx + az * bz) / (al * bl);
    if (dot < bestDot) { bestDot = dot; best = i; }
  }
  return best;
}
// market-west.ts:769
inline Ring roundOneCorner(const Ring& ring, int i, double r, int n = 8) {
  const int N = (int)ring.size();
  const P2 p = ring[i];
  const P2 prev = ring[(i - 1 + N) % N];
  const P2 next = ring[(i + 1) % N];
  const double d0 = jsOr1(jsHypot({p.x - prev.x, p.z - prev.z}));
  const double d1 = jsOr1(jsHypot({next.x - p.x, next.z - p.z}));
  const double rr = std::min({r, d0 / 2, d1 / 2});
  const P2 a{p.x + ((prev.x - p.x) / d0) * rr, p.z + ((prev.z - p.z) / d0) * rr};
  const P2 b{p.x + ((next.x - p.x) / d1) * rr, p.z + ((next.z - p.z) / d1) * rr};
  Ring arc;
  for (int k = 0; k <= n; k++) {
    const double t = (double)k / n;
    const double u = 1 - t;
    arc.push_back({u * u * a.x + 2 * u * t * p.x + t * t * b.x, u * u * a.z + 2 * u * t * p.z + t * t * b.z});
  }
  Ring o;
  for (int k = 0; k < N; k++) {
    if (k == i) { o.insert(o.end(), arc.begin(), arc.end()); continue; }
    o.push_back(ring[k]);
  }
  return o;
}

// ---- b11.ts file-locals ----
// b11.ts:131 — a vertical wall band at y0/y1 (a straight drum), outward-facing
inline void wallBand(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& colour, double tag) {
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    const P2 a = ring[i];
    const P2 b = ring[j];
    const double ex = b.x - a.x, ez = b.z - a.z;
    const double L = jsOr1(jsHypot({ex, ez}));
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}, V3{ez / L, 0, -ex / L}, UVQ, colour, tag);
  }
}
// b11.ts:121
inline Ring circleRing(double cx, double cz, double r, int n = 10) {
  Ring o;
  for (int i = 0; i < n; i++) {
    const double a = ((double)i / n) * M_PI * 2;
    o.push_back({cx + jsCos(a) * r, cz + jsSin(a) * r});
  }
  return o;
}

inline P2 centroidOf(const Ring& ring) {
  double sx = 0, sz = 0;
  for (const P2& p : ring) sx += p.x;
  for (const P2& p : ring) sz += p.z;
  return {sx / ring.size(), sz / ring.size()};
}
inline TowerFace blankFace(const Rgb& wall, const char* material) { TowerFace f; f.kind = FaceKind::blank; f.wall = wall; f.material = material; return f; }
inline Crown facadeCrown(const char* kind, double h = 0, std::optional<Rgb> col = std::nullopt, const char* mat = "") { return mkCrown(kind, h, col, mat); }

// ======================================================================================== bank-temples.ts
// bank-temples.ts:115
inline void academyOfArtLiberalArts_332374374(MeshBuilder& out, const Fit& fit) {
  BankTempleSpec s;
  s.columns = 6; s.order = ColumnOrder::corinthian; s.storeys = 4; s.windows = "balanced";
  s.engaged = false; s.flanks = false; s.pediment = true; s.material = "limestone";
  s.bands = mkBands("", "", "cornice");
  s.on = On{On::street, 0};
  bankTemple(out, fit, s);
}
// bank-temples.ts:67
inline void b4_bank_32947510(MeshBuilder& out, const Fit& fit) {
  const double groundStoreys = 4;
  BankTempleSpec s;
  s.columns = 8; s.order = ColumnOrder::ionic; s.storeys = groundStoreys; s.windows = "balanced";
  s.engaged = false; s.flanks = false; s.pediment = false; s.material = "limestone";
  s.bands = mkBands("", "", "cornice");
  s.on = On{On::street, 0};
  bankTemple(out, fit, s);
  const Ring behind = insetRing(towerRing(fit), 4);
  TowerSpec t;
  t.height = fit.height;
  t.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.3, 0.3, 0.32}).glass(Rgb{0.06, 0.06, 0.07}).floor(3.4).pitch(2.2).solid(0.72).mat("granite")));
  tower(out, withRing(fit, behind), t);
}
// bank-temples.ts:88
inline void b5_civic_32863779(MeshBuilder& out, const Fit& fit) {
  BankTempleSpec s;
  s.columns = 6; s.order = ColumnOrder::doric; s.storeys = 2; s.windows = "dressed";
  s.engaged = false; s.flanks = true; s.pediment = true; s.material = "sandstone";
  { Top t; t.kind = "attic"; t.storeys = 1; t.material = "sandstone"; s.top = t; }
  s.bands = mkBands("", "string", "cornice");
  s.on = On{On::street, 0};
  bankTemple(out, fit, s);
}
// bank-temples.ts:99
inline void savingsUnionBank_32946683(MeshBuilder& out, const Fit& fit) {
  BankTempleSpec s;
  s.columns = 6; s.order = ColumnOrder::ionic; s.storeys = 1; s.windows = "dressed";
  s.engaged = false; s.flanks = false; s.pediment = true; s.material = "granite";
  s.bands = mkBands("", "", "cornice");
  { DomeSpec d; d.height = 8; d.radius = jsMin(fit.hx, fit.hz) * 0.7; d.colour = Rgb{0.5, 0.5, 0.52}; d.drum = 2; s.dome = d; }
  s.on = On{On::street, 0};
  bankTemple(out, fit, s);
}

// ======================================================================================== oddities.ts / e14 / rebuild-e15 (facade rows with extras)
// oddities.ts:343
inline void cliffHouse_168942988(MeshBuilder& out, const Fit& fit) {
  FacadeSpec s;
  s.ground = mkGround("rusticated", 1, "limestone");
  s.shaft = mkShaft(1, "wide", "stucco");
  s.bands = mkBands("string", "", "cornice");
  s.crown = mkCrown("balustrade", 0.9, std::nullopt, "ashlar");
  s.entrance = mkEntrance("door", 2);
  s.entrance->at = "centre";
  s.material = "stucco";
  facade(out, fit, s);
  const Ring ring = towerRing(fit);
  double best = 0;
  int bi = 0;
  for (int i = 0; i < (int)ring.size(); i++) { const EdgeAt e = edgeAt(ring, i); const double score = -e.nx * e.L; if (score > best) { best = score; bi = i; } }
  const EdgeAt e = edgeAt(ring, bi);
  const double cx = e.a.x + e.tx * e.L * 0.5, cz = e.a.z + e.tz * e.L * 0.5;
  boxAlong(out, cx + e.nx * 3, 5, cz + e.nz * 3, e.L * 0.42, 3.6, 3, e.heading, Rgb{0.32, 0.42, 0.46}, surfaceTag("glass"));
  boxAlong(out, cx + e.nx * 3, 8.75, cz + e.nz * 3, e.L * 0.44, 0.15, 3.2, e.heading, Rgb{0.9, 0.9, 0.88}, surfaceTag("metal"));
  {  // (port) the dining room's glass wing stood on nothing: a concrete base down into the rock, a floor, posts and rails before the glass
    constexpr double BASE = -9, SILL = 1.4, HEAD = 8.6, OUT = 3, POST = 0.09, PITCH = 2.4; const double hw = e.L * 0.42;
    const Rgb frame{0.86, 0.86, 0.84}, base{0.62, 0.6, 0.56};
    auto put = [&](double t, double y, double n, double hx, double hy, double hz, const Rgb& c, const char* m) { boxAlong(out, cx + e.tx * t + e.nx * n, y, cz + e.tz * t + e.nz * n, hx, hy, hz, e.heading, c, surfaceTag(m)); };
    put(0, (BASE + SILL) / 2, OUT, hw + 0.12, (SILL - BASE) / 2, OUT + 0.12, base, "concrete");
    for (const double y : {SILL + 0.1, 5.0, HEAD - 0.1}) put(0, y, OUT, hw + 0.08, 0.12, OUT + 0.08, frame, "metal");
    const int n = std::max(2, (int)std::lround(2 * hw / PITCH)), m = 3;
    for (int k = 0; k <= n; k++) put(-hw + 2 * hw * k / n, (SILL + HEAD) / 2, 2 * OUT + 0.04, POST, (HEAD - SILL) / 2, POST, frame, "metal");
    for (int k = 0; k < m; k++) for (const double q : {-1.0, 1.0}) put(q * (hw + 0.04), (SILL + HEAD) / 2, 2 * OUT * k / m, POST, (HEAD - SILL) / 2, POST, frame, "metal");
  }
  double fbest = -1;
  int fi = 0;
  for (int i = 0; i < (int)ring.size(); i++) { const EdgeAt f = edgeAt(ring, i); const double score = f.nx * f.L; if (score > fbest) { fbest = score; fi = i; } }  // oddities.ts:364
  {  // oddities.ts:365
    SignSpec ss; ss.type = "flat"; ss.text = "CLIFF HOUSE"; ss.h = 0.9; ss.face = "roman"; ss.colour = Rgb{0.2, 0.22, 0.26}; ss.lit = "front";
    SignPlace w; w.ring = ring; w.edge = fi; w.y = 6.4;
    sign(out, ss, w);
  }
}
// e14.ts:50
inline void e14_ribbonTower_260318176(MeshBuilder& out, const Fit& fit) {
  FacadeSpec s;
  s.ground = mkGround("plain", 2, "");
  s.shaft = mkShaft(jsMax(1, jsRound((fit.height - 7.2) / 3.2)), "continuous", "");
  s.bands = mkBands("", "", "");
  s.crown = mkCrown("flat", 0);
  s.entrance = mkEntrance("door", 1);
  s.material = "glass";
  facade(out, fit, s);
}
// rebuild-e15.ts:49
inline void rinconAnnex(MeshBuilder& out, const Fit& fit) {
  FacadeSpec s;
  s.ground = mkGround("plain", 1, "dark-stone");
  s.shaft = mkShaft(3, "vertical", "stucco");
  s.bands = mkBands("string", "", "cornice");
  s.crown = mkCrown("parapet", 0.8, std::nullopt, "stucco");
  { FacadeFrame fr; FrameVerticals v; v.kind = "pilaster"; v.width = 0.9; v.at = "bays"; v.count = 9; fr.verticals = v; fr.recess = 0; fr.material = "stucco"; s.frame = fr; }
  s.entrance = mkEntrance("portal", 3);
  s.material = "stucco";
  facade(out, fit, s);
  const double H = fit.height, L = fit.hx * 0.62, W = jsMin(fit.hz * 0.42, 14);
  const Rgb FRAME = {0.22, 0.24, 0.26}, PANE = {0.32, 0.42, 0.5};
  box(out, 0, H + 0.25, 0, L + 0.4, 0.25, W + 0.4, FRAME, 0);
  const double nx = jsMax(4, jsRound(L / 3.2)), nz = jsMax(2, jsRound(W / 3.2));
  for (int i = 0; i < nx; i++) {
    for (int j = 0; j < nz; j++) {
      const double x = -L + (2 * L * (i + 0.5)) / nx, z = -W + (2 * W * (j + 0.5)) / nz;
      const double lift = 0.9 * (1 - std::fabs(z) / W);
      box(out, x, H + 0.55 + lift, z, L / nx - 0.22, 0.06, W / nz - 0.22, PANE, surfaceTag("glass"));
    }
  }
}
// rebuild-e15.ts:21
inline void strandTheatre(MeshBuilder& out, const Fit& fit) {
  const Rgb RED = {0.62, 0.14, 0.11};
  const Rgb DARK = {0.08, 0.08, 0.09};
  FacadeSpec s;
  { Ground g = mkGround("shopfronts", 1, ""); g.bays = 5; s.ground = g; }
  s.shaft = mkShaft(3, "balanced", "");
  s.bands = mkBands("cornice", "", "cornice");
  s.crown = mkCrown("parapet", 0.6, RED);
  s.entrance = mkEntrance("recessed", 1);
  s.material = "brick";
  facade(out, fit, s);
  const Ring ring = towerRing(fit);
  const int e = edgeFacing(ring, 0);
  const P2 mid = edgeAt(ring, e).mid;
  { MarqueeOpts o; o.body = DARK; o.band = RED; marquee(out, mid.x, 4.2, mid.z, 5, 1.8, "A.C.T.", o); }
  { BladeOpts o; o.width = 1.1; o.body = DARK; bladeSign(out, ring[e].x, fit.height * 0.7, ring[e].z, 4, "STRAND", o); }
}

// ======================================================================================== batches/b11, b3, b4
// b11.ts:152
inline void b11_mileRocksLighthouse_847856761(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = fit.height != 0 ? fit.height : 15;
  const Rgb white = {0.92, 0.91, 0.88};
  const Rgb dark = {0.15, 0.15, 0.16};
  const double wallTag = surfaceTag("concrete");
  const Ring r = roundRing(ring, jsMax(fit.hx, fit.hz), 10);
  wallBand(out, r, 0, H, white, wallTag);
  const Ring deck = roundRing(ring, jsMax(fit.hx, fit.hz) * 1.05, 10);
  wallBand(out, deck, H, H + 0.3, dark, wallTag);
  capPolygon(out, deck, H + 0.3, dark, wallTag);
}
// b11.ts:207
inline void b11_nobHillTheatre_256733821(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = fit.height != 0 ? fit.height : 7;
  FacadeSpec s;
  s.ground = mkGround("plain", 1, "dark-stone");
  s.bands = mkBands("", "", "");
  s.crown = mkCrown("flat", 0);
  s.entrance = mkEntrance("door", 1);
  s.material = "dark-stone";
  facade(out, fit, s);
  const EdgeAt corner = edgeAt(ring, edgeFacing(ring, 0));
  BladeOpts o; o.heading = corner.heading; o.width = 1; o.out = 0.8;
  bladeSign(out, corner.a.x, H * 1.5, corner.a.z, H * 0.9, "NOB HILL", o);
}
// b11.ts:255
inline void b11_powerhouse_27996721(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = fit.height != 0 ? fit.height : 10;
  FacadeSpec s;
  s.ground = mkGround("plain", 1, "concrete");
  s.shaft = mkShaft(2, "wide", "concrete");
  s.bands = mkBands("", "", "");
  s.crown = mkCrown("flat", 0);
  s.entrance = mkEntrance("door", 1);
  s.material = "concrete";
  facade(out, fit, s);
  const EdgeAt corner = edgeAt(ring, 0);
  const double cx = corner.a.x + (corner.b.x - corner.a.x) * 0.15;
  const double cz = corner.a.z + (corner.b.z - corner.a.z) * 0.15;
  const double stackH = H * 1.3;
  const double stackR = jsMax(1.1, jsMin(fit.hx, fit.hz) * 0.22);
  const Rgb white = {0.88, 0.87, 0.84};
  const double stackTag = surfaceTag("concrete");
  const Ring base = circleRing(cx, cz, stackR, 10);
  wallBand(out, base, H, H + stackH, white, stackTag);
  capPolygon(out, base, H + stackH, Rgb{0.2, 0.2, 0.2}, stackTag);
}
// b3.ts:133
inline void b3_substation_192883977(MeshBuilder& out, const Fit& fit) {
  const Rgb BEIGE = {0.74, 0.69, 0.6};
  const double H = fit.height > 30 ? fit.height : 51;
  TowerSpec s;
  s.height = H;
  { BaseSpec b; b.height = 4; b.face = TFB(FaceKind::blank, Rgb{0.62, 0.58, 0.51}).mat("concrete"); s.base = b; }
  s.tiers.push_back(mkTier(H, TFB(FaceKind::fins, BEIGE).glass(Rgb{0.64, 0.6, 0.52}).pitch(1.4).solid(0.55).depth(0.35).floor(H).mat("concrete")));
  s.roof = Rgb{0.55, 0.53, 0.5};
  s.crown = mkCrown("parapet", 0.8, BEIGE);
  tower(out, withHeight(fit, H), s);
}
// b4.ts:150
inline void b4_residential_172886856(MeshBuilder& out, const Fit& fit) {
  const Rgb BUFF = {0.6, 0.47, 0.34}, TRIM = {0.86, 0.82, 0.72};
  const double H = 24;
  TowerSpec s;
  s.height = H;
  { BaseSpec b; b.height = 3.6; b.face = TFB(FaceKind::punched, TRIM).glass(Rgb{0.2, 0.22, 0.25}).pitch(3).solid(0.5).floor(3.6).mat("ashlar"); s.base = b; }
  { Tier t = mkTier(H, TFB(FaceKind::punched, BUFF).glass(Rgb{0.2, 0.22, 0.25}).pitch(2.4).solid(0.5).floor(2.9).mat("brick")); t.cornice = TierCornice{0.6, 0.6, TRIM}; s.tiers.push_back(t); }
  s.roof = Rgb{0.52, 0.26, 0.18};
  { Crown c = mkCrown("hip", 4.5, Rgb{0.52, 0.26, 0.18}, "tile"); c.inset = 5; s.crown = c; }
  tower(out, withHeight(fit, H), s);
}

// ======================================================================================== manual-1 / model-opus / model-2 / tierA / civic-1 / e9 / fidi-3 / oddities
// manual-1.ts:211
inline void bimbos365Club(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = fit.height != 0 ? fit.height : 6;
  const Rgb cream = {0.86, 0.84, 0.78};
  const Rgb dark = {0.14, 0.14, 0.15};
  TowerSpec s;
  s.height = H;
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, cream).glass(dark).pitch(1.1).floor(H * 0.9).solid(0.72).mat("concrete")));
  s.crown = mkCrown("parapet", H * 0.15, cream, "concrete");
  tower(out, fit, s);
  const EdgeAt corner = edgeAt(ring, edgeFacing(ring, 0));
  { BladeOpts o; o.heading = corner.heading; o.width = 1.4; o.out = 1; bladeSign(out, corner.a.x, H * 1.9, corner.a.z, H * 1.1, "BIMBO'S", o); }
  { MarqueeOpts o; o.heading = corner.heading; marquee(out, corner.mid.x, H * 0.55, corner.mid.z, 2.6, 1.1, "365", o); }
}
// model-opus.ts:58
inline void buchanan745(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 10;
  { BaseSpec b; b.height = 2.4; b.face = TFB(FaceKind::blank, Rgb{0.72, 0.73, 0.69}).mat("brick"); s.base = b; }
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.74, 0.75, 0.71}).glass(Rgb{0.2, 0.22, 0.22}).pitch(4.2).solid(0.62).floor(7.6).arched().mat("brick")));
  s.roof = Rgb{0.5, 0.5, 0.48};
  s.crown = mkCrown("parapet", 0.7, Rgb{0.74, 0.75, 0.71}, "brick");
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring, 0));
  boxAlong(out, e.mid.x + e.nx * 0.45, 2.7, e.mid.z + e.nz * 0.45, 2, 2.7, 0.55, e.heading, Rgb{0.63, 0.64, 0.6}, surfaceTag("brick"));
  boxAlong(out, e.mid.x + e.nx * 0.35, 5.6, e.mid.z + e.nz * 0.35, 1.2, 0.5, 0.45, e.heading, Rgb{0.63, 0.64, 0.6}, surfaceTag("brick"));
  boxAlong(out, e.mid.x + e.nx * 0.65, 1.8, e.mid.z + e.nz * 0.65, 1.05, 1.8, 0.2, e.heading, Rgb{0.3, 0.2, 0.15}, surfaceTag("clapboard"));
  SpireOpts o; o.colour = Rgb{0.74, 0.75, 0.71}; o.spireColour = Rgb{0.52, 0.53, 0.5}; o.material = "brick"; o.spireMaterial = "tile";
  spireOn(out, P2{e.mid.x - e.nx * 2.5, e.mid.z - e.nz * 2.5}, 10.2, 0.9, 2.6, 3.4, o);
}
// model-opus.ts:20
inline void esplanadeMainStage(MeshBuilder& out, const Fit& fit) {
  const Rgb STONE = {0.76, 0.74, 0.69};
  const Ring ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring : towerRing(fit);
  faceBand(out, ring, 0, 0.45, blankFace(STONE, "ashlar"));
  capPolygon(out, ring, 0.45, STONE, surfaceTag("ashlar"));
  capPolygon(out, insetRing(ring, 0.7), 0.5, Rgb{0.34, 0.31, 0.29}, surfaceTag("concrete"));
}
// tierA-3.ts:13
inline void buddhistChurchOfSanFrancisco(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 12;
  { BaseSpec b; b.height = 4; b.face = TFB(FaceKind::curtain, Rgb{0.3, 0.28, 0.24}).glass(Rgb{0.2, 0.22, 0.24}).pitch(3).floor(4); s.base = b; }
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.86, 0.82, 0.72}).glass(Rgb{0.24, 0.26, 0.28}).pitch(2.6).solid(0.5).floor(3.6).mat("terracotta")));
  s.roof = Rgb{0.5, 0.46, 0.4};
  s.crown = mkCrown("parapet", 0.8);
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const P2 c = centroidOf(ring);
  CupolaOpts o; o.drum = 1.4; o.dome = 2.6; o.colour = Rgb{0.86, 0.82, 0.72}; o.domeColour = Rgb{0.75, 0.62, 0.22}; o.domeMaterial = "copper";
  cupola(out, P2{c.x, c.z}, 12, 1.8, o);
}
// fidi-3.ts:58
inline void ccsfChinatownNorthBeach(MeshBuilder& out, const Fit& fit) {
  const double H = fit.height != 0 ? fit.height : 65;
  const double storeys = 14;
  const int groups = 7;
  const Rgb paleWall = {0.74, 0.68, 0.56};
  const Rgb paleGlass = {0.2, 0.21, 0.22};
  const Rgb darkWall = {0.4, 0.37, 0.34};
  const Rgb darkGlass = {0.16, 0.17, 0.19};
  TowerSpec s;
  s.height = H;
  { BaseSpec b; b.height = H / storeys; b.face = TFB(FaceKind::punched, darkWall).glass(darkGlass).pitch(4).floor(H / storeys).solid(0.3).mat("concrete"); s.base = b; }
  for (int g = 0; g < groups; g++) {
    const double to = (double)(g + 1) / groups;
    const bool pale = g % 2 == 0;
    s.tiers.push_back(mkTier(to, pale ? TFB(FaceKind::punched, paleWall).glass(paleGlass).pitch(3.4).floor(H / storeys).solid(0.42).mat("stucco").f
                                       : TFB(FaceKind::bands, darkWall).glass(darkGlass).pitch(3.4).floor(H / storeys).solid(0.3).depth(0.35).mat("concrete").f));
  }
  s.roof = darkWall;
  s.crown = mkCrown("sliced", H * 0.03, darkWall);
  tower(out, fit, s);
}
// market-west.ts:703
inline void ccsfCivicCenter(MeshBuilder& out, const Fit& fit) {
  const Ring raw = towerRing(fit);
  const Ring ring = roundOneCorner(raw, sharpestCorner(raw), jsMin(7, longestEdgeLen(raw) * 0.3), 8);
  const double H = fit.height != 0 ? fit.height : 22;
  const double storeys = 6;
  const double floorH = H / storeys;
  const Rgb wall = {0.78, 0.77, 0.72};
  const Rgb glass = {0.15, 0.17, 0.19};
  const Rgb dark = {0.13, 0.13, 0.14};
  const double groundH = floorH * 1.15;
  const double loggiaH = floorH * 0.9;
  faceBand(out, ring, groundH, H - loggiaH, TFB(FaceKind::punched, wall).glass(glass).pitch(3.2).floor(floorH).solid(0.44).mat("concrete").arched());
  faceBand(out, insetRing(ring, 0.35), 0, groundH, TFB(FaceKind::punched, dark).glass(dark).glassIsWall().pitch(4.5).floor(groundH).solid(0.15).mat("concrete").arched());
  const Ring loggiaRing = insetRing(ring, 1.1);
  faceBand(out, loggiaRing, H - loggiaH, H, blankFace(dark, "concrete"));
  for (size_t i = 0; i < loggiaRing.size(); i++) {
    const EdgeAt e = edgeAt(loggiaRing, (int)i);
    if (e.L < 1.5) continue;
    const double n = jsMax(1, jsRound(e.L / 3.2));
    for (int k = 0; k < n; k++) {
      const double u = (k + 0.5) / n;
      const double x = e.a.x + e.tx * (e.L * u) + e.nx * 0.15;
      const double z = e.a.z + e.tz * (e.L * u) + e.nz * 0.15;
      column(out, x, z, H - loggiaH, H, 0.28, wall);
    }
  }
  capPolygon(out, ring, H, wall, 0);
}
// model-2.ts:75
inline void clockTowerBuilding(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  TowerSpec s;
  s.height = 24;
  { BaseSpec b; b.height = 6; b.face = TFB(FaceKind::blank, Rgb{0.42, 0.43, 0.46}).mat("concrete"); s.base = b; }
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.56, 0.59, 0.63}).glass(Rgb{0.22, 0.26, 0.3}).pitch(3.4).solid(0.35).arched().floor(4.2).mat("concrete")));
  s.roof = Rgb{0.5, 0.5, 0.5};
  s.crown = mkCrown("parapet", 0.6);
  tower(out, fit, s);
  SpireOpts o; o.colour = Rgb{0.85, 0.82, 0.74}; o.spireColour = Rgb{0.75, 0.6, 0.3}; o.material = "concrete"; o.spireMaterial = "tile";
  spireOn(out, ring[0], 24, 3, 24, 27, o);
}
// tierA-2.ts:16
inline void clubFugazi(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 16;
  { BaseSpec b; b.height = 5; b.face = TFB(FaceKind::blank, Rgb{0.1, 0.1, 0.1}).mat("metal"); s.base = b; }
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.88, 0.85, 0.78}).glass(Rgb{0.2, 0.22, 0.24}).pitch(3).solid(0.55).floor(4).mat("ashlar")));
  s.roof = Rgb{0.7, 0.68, 0.62};
  s.crown = mkCrown("parapet", 1);
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const int e = edgeFacing(ring, 0);
  const size_t n = ring.size();
  BladeOpts o; o.width = 1.2;
  bladeSign(out, (ring[e].x + ring[(e + 1) % n].x) / 2, 8, (ring[e].z + ring[(e + 1) % n].z) / 2, 3, "CLUB FUGAZI", o);
}
// oddities.ts:64
inline void columbarium_273493901(MeshBuilder& out, const Fit& fit) {
  const double r = jsMin(fit.hx, fit.hz);
  const double drumH = jsMax(8, fit.height * 0.6);
  const Rgb cream = {0.87, 0.85, 0.78};
  TowerSpec s;
  s.height = drumH;
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, cream).glass(Rgb{0.3, 0.4, 0.42}).pitch(r * 0.9).floor(drumH).solid(0.55).mat("terracotta")));
  { CornicePlace c; c.at = drumH * 0.92; c.depth = 0.6; c.height = 0.5; c.colour = cream; s.cornices.push_back(c); }
  s.crown = mkCrown("flat", 0);
  tower(out, fit, s);
  const Rgb ribs = {0.28, 0.45, 0.4};
  geo::dome(out, 0, 0, drumH, r * 0.78, r * 0.95, Rgb{0.35, 0.55, 0.48}, 16, &ribs);
}
// market-mid.ts:527
inline void contemporaryJewishMuseum(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 14;
  { Tier t = mkTier(1, TFB(FaceKind::punched, Rgb{0.6, 0.35, 0.28}).mat("brick").glass(Rgb{0.2, 0.2, 0.22}).pitch(4.2).solid(0.45).arched().floor(7)); t.cornice = TierCornice{0.5, 0.6, Rgb{0.55, 0.32, 0.26}}; s.tiers.push_back(t); }
  s.roof = Rgb{0.4, 0.38, 0.36};
  tower(out, fit, s);
  const RB b = ringBox(towerRing(fit));
  const Rgb blue = {0.16, 0.24, 0.4};
  const double steel = surfaceTag("metal");
  strut(out, V3{b.cx + 3, 0, b.cz - b.d * 0.05}, V3{b.cx - 3, 23, b.cz + b.d * 0.05}, 13, 13, blue, steel);
  strut(out, V3{b.cx - b.w * 0.16, 0, b.cz - b.d * 0.05}, V3{b.cx - b.w * 0.2, 12, b.cz + b.d * 0.05}, 8, 8, blue, steel);
}
// e9.ts:109
inline void e9_ATT_430Bush(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 32;
  { BaseSpec b; b.height = 6; b.face = TFB(FaceKind::curtain, Rgb{0.4, 0.42, 0.44}).glass(Rgb{0.34, 0.44, 0.5}).pitch(3).floor(4.5); s.base = b; }
  s.tiers.push_back(mkTier(1, TFB(FaceKind::curtain, Rgb{0.62, 0.66, 0.7}).glass(Rgb{0.36, 0.47, 0.57}).pitch(1.6).solid(0.12).floor(3.3).mat("metal")));
  s.crown = mkCrown("parapet", 1);
  s.roof = Rgb{0.4, 0.42, 0.44};
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const int front = longestEdge(ring);
  const EdgeAt e = edgeAt(ring, front);
  ColonnadeOpts o; o.colour = Rgb{0.86, 0.84, 0.78}; o.material = "ashlar"; o.out = 0.8;
  colonnade(out, e.a, e.b, 0, 4.5, 3, o);
}
// e9.ts:99
inline void e9_WellsFargo(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 48;
  { BaseSpec b; b.height = 6; b.face = TFB(FaceKind::curtain, Rgb{0.3, 0.3, 0.32}).glass(Rgb{0.26, 0.3, 0.34}).pitch(3.5).floor(4.5); s.base = b; }
  { Tier t = mkTier(1, TFB(FaceKind::punched, Rgb{0.86, 0.84, 0.78}).glass(Rgb{0.26, 0.28, 0.3}).pitch(3.2).solid(0.42).floor(3.8).mat("ashlar")); t.cornice = TierCornice{0.9, 0.9, std::nullopt}; s.tiers.push_back(t); }
  s.crown = mkCrown("parapet", 0.8);
  s.roof = Rgb{0.5, 0.48, 0.45};
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring, 180));
  ColonnadeOpts o; o.colour = Rgb{0.86, 0.84, 0.78}; o.material = "ashlar"; o.out = 1.5; o.order = ColumnOrder::corinthian;
  colonnade(out, e.a, e.b, 0, 9, 6, o);
}
// market-mid.ts:383
inline void eightyEightKearny(MeshBuilder& out, const Fit& fit) {
  const Rgb KEARNY_WHITE = {0.88, 0.87, 0.84};
  TowerSpec s;
  s.height = 94;
  { BaseSpec b; b.height = 8; b.face = TFB(FaceKind::punched, Rgb{0.55, 0.55, 0.55}).mat("granite").glass(Rgb{0.2, 0.22, 0.25}).pitch(4).solid(0.35).floor(8); s.base = b; }
  s.tiers.push_back(mkTier(0.96, TFB(FaceKind::punched, KEARNY_WHITE).mat("concrete").glass(Rgb{0.36, 0.43, 0.5}).pitch(3).solid(0.42).floor(3.9)));
  s.tiers.push_back(mkTier(1, TFB(FaceKind::blank, KEARNY_WHITE).mat("concrete")));
  s.roof = Rgb{0.55, 0.55, 0.55};
  tower(out, fit, s);
  const double H = specHeight(fit, s.height);
  const RC k = roundCorner(towerRing(fit));
  const double r = 5.5;
  const double cx = k.x - k.nx * (r - 0.6);
  const double cz = k.z - k.nz * (r - 0.6);
  Ring round;
  for (int i = 0; i < 16; i++) round.push_back({cx + jsCos(((double)i / 16) * M_PI * 2) * r, cz + jsSin(((double)i / 16) * M_PI * 2) * r});
  faceBand(out, round, 8, H + 4, TFB(FaceKind::bands, KEARNY_WHITE).mat("concrete").glass(Rgb{0.3, 0.37, 0.45}).solid(0.35).floor(3.9));
  capPolygon(out, round, H + 4, KEARNY_WHITE, surfaceTag("concrete"));
  mmLedge(out, round, 8.4, 0.9, 0.5, Rgb{0.55, 0.55, 0.55}, "granite");
  for (int i = 0; i < 4; i++) {
    const double a = ((double)i / 4) * M_PI * 2 + M_PI / 4;
    strut(out, V3{cx + jsCos(a) * (r - 0.3), H + 4, cz + jsSin(a) * (r - 0.3)}, V3{cx + jsCos(a) * (r - 0.3), H + 7, cz + jsSin(a) * (r - 0.3)}, 0.25, 0.25, KEARNY_WHITE, surfaceTag("concrete"));
  }
  for (int i = 0; i < 16; i++) {
    const double a0 = ((double)i / 16) * M_PI * 2;
    const double a1 = ((double)(i + 1) / 16) * M_PI * 2;
    strut(out, V3{cx + jsCos(a0) * (r + 0.4), H + 7, cz + jsSin(a0) * (r + 0.4)}, V3{cx + jsCos(a1) * (r + 0.4), H + 7, cz + jsSin(a1) * (r + 0.4)}, 0.5, 0.35, KEARNY_WHITE, surfaceTag("concrete"));
  }
}
// market-mid.ts:238
inline void emporiumWestfield(MeshBuilder& out, const Fit& fit) {
  const Rgb EMPORIUM_CREAM = {0.88, 0.86, 0.8};
  TowerSpec s;
  s.height = 62;
  { BaseSpec b; b.height = 9; b.face = TFB(FaceKind::punched, EMPORIUM_CREAM).mat("terracotta").glass(Rgb{0.2, 0.22, 0.25}).pitch(6.4).solid(0.22).arched().floor(9); s.base = b; }
  { Tier t = mkTier(16.5, TFB(FaceKind::punched, EMPORIUM_CREAM).mat("terracotta").glass(Rgb{0.3, 0.32, 0.35}).pitch(3.2).solid(0.5).floor(3.7)); t.cornice = TierCornice{0.7, 0.7, std::nullopt}; s.tiers.push_back(t); }
  { Tier t = mkTier(27, TFB(FaceKind::fins, Rgb{0.94, 0.93, 0.9}).mat("terracotta").glass(Rgb{0.3, 0.32, 0.35}).pitch(6.4).solid(0.3).depth(0.6).floor(5.2)); t.cornice = TierCornice{0.5, 0.6, std::nullopt}; s.tiers.push_back(t); }
  { Tier t = mkTier(31, TFB(FaceKind::punched, EMPORIUM_CREAM).mat("terracotta").glass(Rgb{0.3, 0.32, 0.35}).pitch(3.2).solid(0.55).floor(4)); t.cornice = TierCornice{1.3, 1.2, std::nullopt}; s.tiers.push_back(t); }
  s.tiers.push_back(mkTier(32.4, TFB(FaceKind::punched, EMPORIUM_CREAM).mat("terracotta").glass(Rgb{0.55, 0.55, 0.53}).pitch(1.2).solid(0.5).floor(1.4)));
  { Tier t = mkTier(1, TFB(FaceKind::blank, Rgb{0.8, 0.78, 0.73}).mat("concrete")); t.inset = 9; t.cornice = TierCornice{0.3, 0.5, std::nullopt}; s.tiers.push_back(t); }
  s.roof = Rgb{0.52, 0.52, 0.52};
  tower(out, fit, s);
  const double H = specHeight(fit, s.height);
  const Ring ring = insetRing(towerRing(fit), 9);
  const CS c = crownSpot(ring, 0.25);
  const double r = jsMin(15, c.r * 0.8);
  prism(out, c.cx, c.cz, H - 0.3, H + 3, r, 20, Rgb{0.9, 0.9, 0.88}, surfaceTag("terracotta"));
  for (int k = 0; k < 20; k++) {
    const double a = ((k + 0.5) / 20) * M_PI * 2;
    box(out, c.cx + jsSin(a) * r, H + 3.4, c.cz + jsCos(a) * r, 0.9, 0.5, 0.9, Rgb{0.9, 0.9, 0.88}, surfaceTag("terracotta"));
  }
  mmDome(out, c.cx, c.cz, H + 3, r * 0.96, r * 0.42, Rgb{0.62, 0.7, 0.74}, surfaceTag("glass"));
}
// manual-1.ts:21
inline void ghirardelliClockTower(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const Rgb BRICK = {0.72, 0.42, 0.32};
  const Rgb STONE = {0.93, 0.92, 0.87};
  const double H = 18;
  TowerSpec s;
  s.height = H;
  { BaseSpec b; b.height = 4.5; b.face = TFB(FaceKind::punched, BRICK).glass(Rgb{0.22, 0.24, 0.25}).pitch(3.4).floor(4.5).solid(0.62).mat("brick"); s.base = b; }
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, BRICK).glass(Rgb{0.24, 0.26, 0.27}).pitch(3.4).floor(4.3).solid(0.6).mat("brick")));
  { CornicePlace c; c.at = H; c.depth = 0.8; c.height = 1.1; c.colour = STONE; s.cornices.push_back(c); }
  s.crown = mkCrown("parapet", 0.9, STONE, "ashlar");
  tower(out, fit, s);
  const P2 corner = edgeAt(ring, edgeFacing(ring, 0)).a;
  { SpireOpts o; o.colour = BRICK; o.spireColour = Rgb{0.46, 0.48, 0.5}; o.material = "brick"; o.spireMaterial = "tile"; o.sides = 4; o.belfry = true;
    spireOn(out, corner, 0, 4.4, 30, 11, o); }
  for (const double y : {26.5}) boxAlong(out, corner.x, y, corner.z, 4.9, 1.9, 4.9, 0, STONE, surfaceTag("ashlar"));
  const double flat = 4.4 * jsCos(M_PI / 4);
  for (int k = 0; k < 4; k++) {
    const double a = (k * M_PI) / 2;
    const double ox = jsSin(a);
    const double oz = jsCos(a);
    const double fx = corner.x + ox * flat;
    const double fz = corner.z + oz * flat;
    boxAlong(out, fx, 21.5, fz, 1.9, 1.9, 0.1, a, Rgb{0.95, 0.94, 0.9}, surfaceTag("ashlar"));
    ClockOpts co; co.rim = Rgb{0.2, 0.2, 0.22}; co.out = 0.02;
    clockFace(out, fx + ox * 0.1, 21.5, fz + oz * 0.1, ox, oz, 1.6, co);
  }
}
// tierA-2.ts:67
inline void gladTidingsChurch(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 11;
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.85, 0.82, 0.74}).glass(Rgb{0.2, 0.22, 0.24}).pitch(3).solid(0.5).floor(6).arched().mat("stucco")));
  s.roof = Rgb{0.5, 0.48, 0.44};
  { Crown c = mkCrown("hip", 2, Rgb{0.85, 0.82, 0.74}); c.inset = 1.5; s.crown = c; }
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const int e = edgeFacing(ring, 0);
  BladeOpts o; o.width = 1.2; o.body = Rgb{0.15, 0.14, 0.14};
  bladeSign(out, ring[e].x, 10, ring[e].z, 6, "GLAD TIDINGS", o);
}
// tierA-2.ts:33
inline void greatStarTheater(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 9;
  { BaseSpec b; b.height = 3; b.face = TFB(FaceKind::blank, Rgb{0.35, 0.55, 0.58}).mat("brick"); s.base = b; }
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.92, 0.9, 0.84}).glass(Rgb{0.2, 0.22, 0.24}).pitch(2.6).solid(0.4).floor(5.5).mat("stucco")));
  s.roof = Rgb{0.3, 0.45, 0.4};
  { Crown c = mkCrown("hip", 2.5, Rgb{0.3, 0.45, 0.4}, "tile"); c.inset = 1.5; s.crown = c; }
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const int e = edgeFacing(ring, 0);
  const size_t n = ring.size();
  { MarqueeOpts o; o.body = Rgb{0.75, 0.15, 0.13}; marquee(out, (ring[e].x + ring[(e + 1) % n].x) / 2, 4.5, (ring[e].z + ring[(e + 1) % n].z) / 2, 4.5, 2, "GREAT STAR THEATER", o); }
  { BladeOpts o; o.width = 1.3; bladeSign(out, ring[e].x, 9.5, ring[e].z, 5, "GREAT STAR", o); }
}
// tierA-1.ts:42
inline void hamiltonSquareBaptistChurch(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 14;
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.88, 0.84, 0.74}).glass(Rgb{0.2, 0.22, 0.24}).pitch(2.6).solid(0.5).floor(3.5).mat("stucco")));
  s.roof = Rgb{0.88, 0.84, 0.74};
  s.crown = mkCrown("flat", 0);
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const P2 c = centroidOf(ring);
  const double cx = c.x, cz = c.z;
  const double tw = 1.6;
  const Ring towerRingPts = {{cx - tw, cz - tw}, {cx + tw, cz - tw}, {cx + tw, cz + tw}, {cx - tw, cz + tw}};
  TowerSpec t;
  t.height = 20;
  t.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.88, 0.84, 0.74}).glass(Rgb{0.2, 0.22, 0.24}).pitch(1.6).solid(0.5).floor(4).mat("stucco")));
  t.roof = Rgb{0.88, 0.84, 0.74};
  t.crown = mkCrown("spire", 16, Rgb{0.88, 0.84, 0.74});
  Fit f2 = fit; f2.ring = towerRingPts; f2.height = 20;
  tower(out, f2, t);
}
// tierA-1.ts:23
inline void holyTrinityOrthodoxCathedral(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 12;
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.88, 0.85, 0.78}).glass(Rgb{0.2, 0.22, 0.24}).pitch(3).solid(0.5).floor(4).mat("ashlar")));
  s.roof = Rgb{0.55, 0.55, 0.56};
  s.crown = mkCrown("flat", 0);
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const P2 c = centroidOf(ring);
  { CupolaOpts o; o.drum = 3; o.dome = 4; o.colour = Rgb{0.88, 0.85, 0.78}; o.domeColour = Rgb{0.7, 0.6, 0.2}; o.domeMaterial = "copper"; cupola(out, P2{c.x, c.z}, 12, 3.2, o); }
  { CupolaOpts o; o.drum = 5; o.dome = 2.5; o.colour = Rgb{0.88, 0.85, 0.78}; o.domeColour = Rgb{0.7, 0.6, 0.2}; o.domeMaterial = "copper"; cupola(out, P2{c.x + 4, c.z - 3}, 8, 1.4, o); }
}
// market-mid.ts:179
inline void humboldtBankBuilding(MeshBuilder& out, const Fit& fit) {
  const Rgb HUMBOLDT_GREY = {0.74, 0.74, 0.72};
  TowerSpec s;
  s.height = 58;
  { BaseSpec b; b.height = 9; b.face = TFB(FaceKind::punched, HUMBOLDT_GREY).mat("granite").glass(Rgb{0.18, 0.2, 0.22}).pitch(4.2).solid(0.3).arched().floor(9); s.base = b; }
  { Tier t = mkTier(10, TFB(FaceKind::blank, HUMBOLDT_GREY).mat("granite")); t.cornice = TierCornice{0.4, 0.6, std::nullopt}; s.tiers.push_back(t); }
  s.tiers.push_back(mkTier(0.86, TFB(FaceKind::punched, HUMBOLDT_GREY).mat("ashlar").glass(Rgb{0.28, 0.3, 0.33}).pitch(2.2).solid(0.45).floor(3.2)));
  { Tier t = mkTier(1, TFB(FaceKind::punched, Rgb{0.82, 0.82, 0.8}).mat("ashlar").glass(Rgb{0.28, 0.3, 0.33}).pitch(3.2).solid(0.5).floor(3.9)); t.cornice = TierCornice{1.1, 1, std::nullopt}; s.tiers.push_back(t); }
  s.roof = Rgb{0.55, 0.55, 0.55};
  { Crown c = mkCrown("lantern", 7); c.inset = 2.2; c.face = TFB(FaceKind::punched, Rgb{0.84, 0.84, 0.82}).mat("ashlar").glass(Rgb{0.26, 0.28, 0.3}).pitch(2.8).solid(0.5).floor(3.5).f; s.crown = c; }
  tower(out, fit, s);
  const double H = specHeight(fit, s.height) + 7;
  const Ring ring = towerRing(fit);
  const CS b = crownSpot(insetRing(ring, 2.2), 0.3);
  const double r = jsMin(7, b.r * 1.0);
  prism(out, b.cx, b.cz, H - 0.2, H + 1.4, r, 16, HUMBOLDT_GREY, surfaceTag("ashlar"));
  mmDome(out, b.cx, b.cz, H + 1.4, r, r * 1.05, Rgb{0.52, 0.27, 0.22}, surfaceTag("copper"));
  for (int k = 0; k < 4; k++) {
    const double a = ((double)k / 4) * M_PI * 2 + M_PI / 4;
    box(out, b.cx + jsCos(a) * r * 0.92, H + 2.6, b.cz + jsSin(a) * r * 0.92, 0.9, 1.3, 0.9, HUMBOLDT_GREY, surfaceTag("ashlar"));
  }
  prism(out, b.cx, b.cz, H + 1.4 + r * 1.05 - 0.3, H + 2.4 + r * 1.05, r * 0.18, 8, HUMBOLDT_GREY, surfaceTag("ashlar"));
  strut(out, V3{b.cx, H + 2.4 + r * 1.05, b.cz}, V3{b.cx, H + 10 + r * 1.05, b.cz}, 0.14, 0.14, Rgb{0.85, 0.85, 0.85}, surfaceTag("metal"));
}
// civic-1.ts:34
inline void mountZionBaptistChurch(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 10;
  { BaseSpec b; b.height = 1.2; b.face = TFB(FaceKind::blank, Rgb{0.62, 0.56, 0.5}).mat("clapboard"); s.base = b; }
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.7, 0.64, 0.58}).glass(Rgb{0.2, 0.22, 0.24}).pitch(3.6).solid(0.6).floor(8.8).arched().mat("clapboard")));
  s.roof = Rgb{0.35, 0.3, 0.26};
  s.crown = mkCrown("parapet", 0.5, Rgb{0.7, 0.64, 0.58}, "clapboard");
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring, 0));
  SpireOpts o; o.colour = Rgb{0.7, 0.64, 0.58}; o.spireColour = Rgb{0.35, 0.3, 0.26}; o.material = "clapboard"; o.spireMaterial = "tile";
  spireOn(out, P2{e.mid.x - e.tx * e.L * 0.3, e.mid.z - e.tz * e.L * 0.3}, 10, 1, 2.4, 3.2, o);
}
// market-mid.ts:307
inline void oneMontgomeryStreet(MeshBuilder& out, const Fit& fit) {
  const Rgb CROCKER_WHITE = {0.9, 0.89, 0.86};
  TowerSpec s;
  s.height = 15;
  { BaseSpec b; b.height = 1.4; b.face = TFB(FaceKind::blank, Rgb{0.78, 0.78, 0.76}).mat("granite"); s.base = b; }
  { Tier t = mkTier(10.5, TFB(FaceKind::punched, CROCKER_WHITE).mat("granite").glass(Rgb{0.22, 0.24, 0.26}).pitch(4.4).solid(0.5).arched().floor(9.1)); t.cornice = TierCornice{0.4, 0.7, std::nullopt}; s.tiers.push_back(t); }
  { Tier t = mkTier(13.6, TFB(FaceKind::punched, CROCKER_WHITE).mat("granite").glass(Rgb{0.3, 0.32, 0.34}).pitch(4.4).solid(0.72).floor(3.1)); t.cornice = TierCornice{0.9, 0.8, std::nullopt}; s.tiers.push_back(t); }
  s.roof = Rgb{0.4, 0.47, 0.36};
  s.crown = mkCrown("parapet", 1.1, CROCKER_WHITE);
  tower(out, fit, s);
  const double H = specHeight(fit, s.height);
  const RC k = roundCorner(towerRing(fit));
  const double r = 7;
  const double cx = k.x - k.nx * r;
  const double cz = k.z - k.nz * r;
  for (int i = 0; i < 4; i++) {
    const double a = jsAtan2(k.nx, k.nz) + ((i - 1.5) / 1.5) * 0.62;
    prism(out, cx + jsSin(a) * (r + 1.2), cz + jsCos(a) * (r + 1.2), 1.4, 10.4, 0.55, 8, CROCKER_WHITE, surfaceTag("granite"));
  }
  prism(out, cx, cz, H - 0.5, H + 3.2, r, 18, CROCKER_WHITE, surfaceTag("granite"));
  prism(out, cx, cz, H + 3.2, H + 3.8, r + 0.4, 18, CROCKER_WHITE, surfaceTag("granite"));
  for (int i = 0; i <= 8; i++) {
    const double a = jsAtan2(k.nx, k.nz) + ((i - 4) / 4.0) * 1.3;
    const double x = cx + jsSin(a) * (r - 1);
    const double z = cz + jsCos(a) * (r - 1);
    strut(out, V3{x, H + 3.8, z}, V3{x, H + 7.5, z}, 0.3, 0.3, Rgb{0.85, 0.85, 0.83}, surfaceTag("concrete"));
    if (i < 8) {
      const double b = jsAtan2(k.nx, k.nz) + ((i - 3) / 4.0) * 1.3;
      strut(out, V3{x, H + 7.5, z}, V3{cx + jsSin(b) * (r - 1), H + 7.5, cz + jsCos(b) * (r - 1)}, 0.3, 0.3, Rgb{0.85, 0.85, 0.83}, surfaceTag("concrete"));
    }
  }
}
// manual-1.ts:121
inline void operaPlazaCourtyard(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx;
  const double hz = fit.hz;
  const double deck = 5.0;
  const Ring slab = {{-hx, -hz}, {hx, -hz}, {hx, hz}, {-hx, hz}};
  faceBand(out, slab, deck - 1.2, deck, blankFace(Rgb{0.62, 0.6, 0.57}, "concrete"));
  capPolygon(out, slab, deck, Rgb{0.74, 0.72, 0.68}, 0);
  faceBand(out, slab, deck, deck + 1.0, blankFace(Rgb{0.66, 0.64, 0.6}, "concrete"));
  boxAlong(out, hx * 0.45, deck + 0.08, 0, hx * 0.3, 0.1, hz * 0.34, 0, Rgb{0.29, 0.62, 0.72}, 0);
  boxAlong(out, -hx * 0.2, deck + 1.8, hz * 0.4, 5.0, 1.8, 3.2, 0, Rgb{0.72, 0.78, 0.76}, 0);
  for (int i = 0; i < 10; i++) {
    const double t = (i + 0.5) / 10;
    boxAlong(out, -hx + 2 * hx * t, deck + 0.35, -hz * 0.55 + (i % 2) * hz * 0.15, 1.1, 0.35, 1.1, 0, Rgb{0.6, 0.58, 0.55}, 0);
  }
}
// parks.ts:244
inline void presidioOfficersClub(MeshBuilder& out, const Fit& fit) {
  const Rgb WHITE = {0.93, 0.92, 0.88};
  const Ring ring = towerRing(fit);
  TowerSpec s;
  s.height = 7;
  s.tiers.push_back(mkTier(1, TFB(FaceKind::blank, WHITE).mat("stucco")));
  s.roof = Rgb{0.5, 0.3, 0.24};
  { Crown c = mkCrown("hip", 2.6, Rgb{0.55, 0.32, 0.24}, "tile"); c.inset = 1; s.crown = c; }
  tower(out, fit, s);
  const int front = edgeFacing(ring, 0);
  const EdgeAt e = edgeAt(ring, front);
  ArcadeOpts o; o.colour = WHITE; o.material = "stucco"; o.depth = 0.5;
  arcade(out, e.a, e.b, 0.2, 3.2, jsMax(3, jsRound(e.L / 3.5)), o);
}
// oddities.ts:303
inline void randallMuseum_705309578(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const double H = 4.6;
  const Rgb BRICK = {0.62, 0.3, 0.22};
  const Rgb RED = {0.6, 0.16, 0.12};
  const Rgb GREEN = {0.34, 0.45, 0.36};
  TowerSpec s;
  s.height = H;
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.88, 0.85, 0.74}).glass(Rgb{0.22, 0.26, 0.28}).floor(H).pitch(2.4).solid(0.45).mat("stucco")));
  s.crown = mkCrown("parapet", 0.35, Rgb{0.82, 0.8, 0.72}, "stucco");
  tower(out, withRing(fit, ring), s);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring));
  auto at = [&](double u, double o, double& x, double& z) { x = e.mid.x + e.tx * u + e.nx * o; z = e.mid.z + e.tz * u + e.nz * o; };
  double x, z;
  for (const double u : {-4.2, 4.2}) { at(u, 0.3, x, z); boxAlong(out, x, 1.9, z, 0.9, 1.9, 0.45, e.heading, BRICK, surfaceTag("brick")); }
  { at(0, 0.06, x, z); boxAlong(out, x, 1.45, z, 3.3, 1.45, 0.05, e.heading, Rgb{0.16, 0.2, 0.22}, surfaceTag("glass")); }
  for (int k = 0; k <= 8; k++) { at(-3.3 + k * 0.825, 0.12, x, z); boxAlong(out, x, 1.45, z, 0.04, 1.45, 0.05, e.heading, RED, 0); }
  for (const double y : {0.1, 2.15, 2.85}) { at(0, 0.12, x, z); boxAlong(out, x, y, z, 3.3, 0.05, 0.05, e.heading, RED, 0); }
  { at(0, 1.6, x, z); boxAlong(out, x, 3.25, z, 5.4, 0.08, 1.6, e.heading, GREEN, surfaceTag("metal")); }
  for (const double u : {-2.6, 2.6}) { at(u, 3.0, x, z); boxAlong(out, x, 1.6, z, 0.05, 1.6, 0.05, e.heading, Rgb{0.85, 0.85, 0.82}, surfaceTag("metal")); }
  { at(-6.6, 0.12, x, z); boxAlong(out, x, 1.7, z, 1.2, 1.1, 0.04, e.heading, Rgb{0.16, 0.17, 0.2}, 0); }
  {  // oddities.ts:327
    SignSpec ss; ss.type = "flat"; ss.text = "RANDALL MUSEUM"; ss.h = 0.17; ss.face = "grotesque"; ss.colour = Rgb{0.9, 0.88, 0.82}; ss.tracking = 0.1; ss.lit = "none"; ss.w = 2.0;
    SignPlace w; w.ring = ring; w.edge = edgeFacing(ring); w.y = 1.25; w.along = 0.5 - 6.6 / jsMax(1, e.L);
    sign(out, ss, w);
  }
  for (int k = 0; k < 5; k++) {
    at(-6 + k * 3, 0.4, x, z);
    boxAlong(out, x, H + 1.3, z, 0.025, 1.0, 0.025, e.heading, Rgb{0.85, 0.85, 0.82}, surfaceTag("metal"));
    boxAlong(out, x + e.tx * 0.32, H + 1.95, z + e.tz * 0.32, 0.3, 0.22, 0.01, e.heading, (k % 2) ? Rgb{0.25, 0.35, 0.7} : Rgb{0.75, 0.2, 0.3}, 0);
  }
}
// parks.ts:195
inline void spreckelsTempleOfMusic(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const EdgeAt e = edgeAt(ring, edgeFacing(ring));
  const double st = surfaceTag("ashlar");
  auto at = [&](double u, double o, double& x, double& z) { x = e.mid.x + e.tx * u + e.nx * o; z = e.mid.z + e.tz * u + e.nz * o; };
  const Rgb SHADE = {0.22, 0.2, 0.18};
  const Rgb SAND = {0.8, 0.7, 0.55};
  const double pw = 9, pd = 5, ph = 21;
  double x, z;
  at(0, -8, x, z);
  boxAlong(out, x, ph / 2, z, pw, ph / 2, pd, e.heading, SAND, st);
  at(0, -8 + pd + 0.05, x, z);
  boxAlong(out, x, 6.5, z, 5.6, 6.5, 0.05, e.heading, SHADE, 0);
  for (int k = 0; k < 8; k++) {
    const double t = (k + 0.5) / 8, w = 5.6 * std::sqrt(1 - t * t);
    boxAlong(out, x, 13 + t * 5.6, z, w, 5.6 / 16, 0.05, e.heading, SHADE, 0);
  }
  at(0, -8 + pd + 0.3, x, z);
  boxAlong(out, x, ph - 0.8, z, pw + 0.4, 0.8, 0.3, e.heading, Rgb{0.84, 0.81, 0.74}, st);
  for (int k = 0; k < 4; k++) {
    at(0, -8, x, z);
    boxAlong(out, x, ph + 0.4 + k * 0.7, z, pw - k * 1.8, 0.35, pd - 0.5, e.heading, SAND, st);
  }
  at(0, -4, x, z);
  prism(out, x, z, ph + 3, ph + 5.2, 0.8, 8, Rgb{0.8, 0.77, 0.7}, st, 0.4);
  at(0, -4, x, z);
  boxAlong(out, x, 0.6, z, pw - 0.5, 0.6, 3, e.heading, SAND, st);
  for (const double s : {-1.0, 1.0}) {
    std::vector<std::pair<double, double>> pts;
    for (int k = 0; k <= 6; k++) {
      const double a = ((double)k / 6) * (M_PI / 2.6);
      double px, pz;
      at(s * (pw + 1 + jsSin(a) * 12), -8 + jsCos(a) * 0 + (1 - jsCos(a)) * 10, px, pz);
      pts.push_back({px, pz});
    }
    for (size_t k = 0; k < pts.size(); k++) prism(out, pts[k].first, pts[k].second, 0, 7.5, 0.42, 10, SAND, st, 0.36);
    for (size_t k = 1; k < pts.size(); k++) {
      const double ax = pts[k - 1].first, az = pts[k - 1].second, bx = pts[k].first, bz = pts[k].second;
      boxAlong(out, (ax + bx) / 2, 8.1, (az + bz) / 2, 0.6, 0.6, jsHypot({bx - ax, bz - az}) / 2 + 0.4, jsAtan2(bx - ax, bz - az), SAND, st);
    }
    const double ex = pts.back().first, ez = pts.back().second;
    box(out, ex, 5, ez, 2.2, 5, 2.2, SAND, st);
    prism(out, ex, ez, 10, 11.4, 0.7, 10, Rgb{0.8, 0.77, 0.7}, st, 0.35);
  }
}
// PORT-ONLY: the true shape (sf_temple_of_music.hpp) in place of the one above: the outermost wall that faces the way of the front is the pavilion's
inline void templeOfMusic(MeshBuilder& out, const Fit& fit) {
  Ring ring = fit.ring && fit.ring->size() >= 4 ? *fit.ring : towerRing(fit); double ar = 0; for (size_t i = 0; i < ring.size(); i++) { const P2 a = ring[i], b = ring[(i + 1) % ring.size()]; ar += a.x * b.z - b.x * a.z; } const Ring old = towerRing(fit); double ao = 0; for (size_t i = 0; i < old.size(); i++) { const P2 a = old[i], b = old[(i + 1) % old.size()]; ao += a.x * b.z - b.x * a.z; } if (ar * ao < 0) std::reverse(ring.begin(), ring.end());
  EdgeAt e = edgeAt(ring, edgeFacing(ring)); double far = e.mid.x * e.nx + e.mid.z * e.nz; const double nx = e.nx, nz = e.nz;
  for (size_t i = 0; i < ring.size(); i++) { const EdgeAt q = edgeAt(ring, (int)i); const double d = q.mid.x * nx + q.mid.z * nz; if (q.nx * nx + q.nz * nz > .97 && q.L > 8 && d > far + .3) { far = d; e = q; } }
  sf_temple_music::build(out, fit, e.mid, e.tx, e.tz, e.nx, e.nz);
}
// manual-1.ts:181
inline void stJohnColtraneChurch(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const Rgb ochre = {0.9, 0.72, 0.28};
  const Rgb sage = {0.66, 0.74, 0.5};
  TowerSpec s;
  s.height = 10.5;
  { BaseSpec b; b.height = 3.2; b.face = TFB(FaceKind::punched, ochre).glass(Rgb{0.16, 0.17, 0.19}).pitch(3.0).floor(3.2).solid(0.82).mat("clapboard"); s.base = b; }
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, sage).glass(Rgb{0.16, 0.17, 0.19}).pitch(3.0).floor(7.3).solid(0.84).mat("clapboard")));
  s.crown = mkCrown("flat", 0);
  tower(out, fit, s);
  stripRoof(out, ring, 10.5, 4.2, Rgb{0.44, 0.35, 0.27}, "tile");
  const P2 corner = edgeAt(ring, edgeFacing(ring, 0)).a;
  SpireOpts o; o.colour = sage; o.spireColour = Rgb{0.42, 0.24, 0.16}; o.material = "clapboard"; o.spireMaterial = "metal"; o.sides = 4;
  spireOn(out, corner, 0, 2.6, 15.5, 7.5, o);
}
// tierA-2.ts:54
inline void theIndependent(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 7;
  s.tiers.push_back(mkTier(1, TFB(FaceKind::blank, Rgb{0.82, 0.8, 0.76}).mat("stucco")));
  s.roof = Rgb{0.4, 0.4, 0.4};
  s.crown = mkCrown("parapet", 0.8);
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const int e = edgeFacing(ring, 0);
  const size_t n = ring.size();
  MarqueeOpts o; o.body = Rgb{0.08, 0.08, 0.09};
  marquee(out, (ring[e].x + ring[(e + 1) % n].x) / 2, 3.6, (ring[e].z + ring[(e + 1) % n].z) / 2, 3.6, 1.6, "THE INDEPENDENT", o);
}
// civic-1.ts:291
inline void transbayTransitionStructure(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 16;
  s.tiers.push_back(mkTier(16, TFB(FaceKind::bands, Rgb{0.62, 0.61, 0.58}).glass(Rgb{0.32, 0.33, 0.33}).floor(5.3).solid(0.82).mat("concrete")));
  s.roof = Rgb{0.5, 0.5, 0.48};
  s.crown = mkCrown("parapet", 0.8, Rgb{0.62, 0.61, 0.58}, "concrete");
  tower(out, withHeight(fit, 16), s);
}
// tierA-4.ts:13
inline void ukrainianOrthodoxStMichael(MeshBuilder& out, const Fit& fit) {
  TowerSpec s;
  s.height = 12;
  s.tiers.push_back(mkTier(1, TFB(FaceKind::punched, Rgb{0.86, 0.82, 0.74}).glass(Rgb{0.2, 0.22, 0.24}).pitch(2.8).solid(0.5).floor(3.8).mat("stucco")));
  s.roof = Rgb{0.86, 0.82, 0.74};
  s.crown = mkCrown("flat", 0);
  tower(out, fit, s);
  const Ring ring = towerRing(fit);
  const P2 c = centroidOf(ring);
  CupolaOpts o; o.drum = 2.6; o.dome = 3; o.colour = Rgb{0.86, 0.82, 0.74}; o.domeColour = Rgb{0.22, 0.32, 0.5}; o.domeMaterial = "tile";
  cupola(out, P2{c.x, c.z}, 12, 2.2, o);
}
// manual-1.ts:68
inline void ussPampanito(MeshBuilder& out, const Fit& fit) {
  const Ring hull = towerRing(fit);
  const Ring deck = insetRing(hull, 1.1);
  const Rgb BLACK = {0.13, 0.14, 0.15};
  const Rgb GREY = {0.42, 0.44, 0.45};
  faceBand(out, hull, 0, 2.6, blankFace(BLACK, "metal"));
  capPolygon(out, hull, 2.6, Rgb{0.17, 0.18, 0.19}, 0);
  faceBand(out, deck, 2.6, 3.1, blankFace(Rgb{0.2, 0.21, 0.22}, "metal"));
  capPolygon(out, deck, 3.1, Rgb{0.22, 0.23, 0.24}, 0);
  const EdgeAt e = edgeAt(hull, longestEdge(hull));
  const double along = e.heading;
  const double ax = e.tx;
  const double az = e.tz;
  const P2 mid{0, 0};
  const double metal = surfaceTag("metal");
  boxAlong(out, mid.x, 3.1 + 2.9, mid.z, 8.0, 2.9, 1.6, along, GREY, metal);
  boxAlong(out, mid.x, 3.1 + 6.2, mid.z, 3.0, 0.5, 1.2, along, GREY, metal);
  for (const double f : {-0.35, 0.0, 0.35}) {
    boxAlong(out, mid.x + ax * f * 6, 3.1 + 8.6, mid.z + az * f * 6, 0.1, 2.2, 0.1, along, Rgb{0.3, 0.31, 0.32}, metal);
  }
  const double gx = ax * 22;
  const double gz = az * 22;
  boxAlong(out, gx, 3.4, gz, 1.6, 0.3, 1.6, along, GREY, metal);
  boxAlong(out, gx, 4.1, gz, 0.5, 0.5, 0.5, along, GREY, metal);
  boxAlong(out, gx + ax * 2.2, 4.4, gz + az * 2.2, 2.4, 0.12, 0.12, along, Rgb{0.28, 0.29, 0.3}, metal);
}

// ======================================================================================== batteries.ts
// parts.ts:1553 — a sunken gun pit for a coastal battery
inline void gunPit(MeshBuilder& out, double cx, double cz, double rx, double rz, double floorY, double lipY, double parapetHeight,
                   const Rgb& colour = Rgb{0.65, 0.64, 0.61}, const Rgb& lipColour = Rgb{0.55, 0.54, 0.51}, const Rgb& darkColour = Rgb{0.48, 0.47, 0.44}) {
  const double tag = surfaceTag("concrete");
  const double innerTag = 0;
  const int n = 24;
  Ring outerRing, innerRing;
  for (int i = 0; i < n; i++) {
    const double th = (2 * M_PI * i) / n;
    const double ox = jsCos(th);
    const double oz = jsSin(th);
    outerRing.push_back({cx + ox * rx, cz + oz * rz});
    innerRing.push_back({cx + ox * (rx * 0.7), cz + oz * (rz * 0.7)});
  }
  faceBand(out, outerRing, floorY, lipY, blankFace(colour, "concrete"));
  { Ring rev(innerRing.rbegin(), innerRing.rend()); faceBand(out, rev, floorY, lipY, blankFace(darkColour, "concrete")); }
  capPolygonWithHoles(out, std::vector<Ring>{outerRing, innerRing}, floorY, darkColour, innerTag);
  Ring lipRing;
  for (int i = 0; i < n; i++) {
    const double th = (2 * M_PI * i) / n;
    const double ox = jsCos(th);
    const double oz = jsSin(th);
    lipRing.push_back({cx + ox * (rx * 0.85), cz + oz * (rz * 0.85)});
  }
  faceBand(out, lipRing, lipY, parapetHeight * 0.85, blankFace(lipColour, "concrete"));
  capPolygon(out, lipRing, parapetHeight * 0.85, lipColour, tag);
}

inline const Rgb CONCRETE = {0.65, 0.64, 0.61};
inline const Rgb CONCRETE_DARK = {0.48, 0.47, 0.44};
inline const Rgb CONCRETE_DARKER = {0.42, 0.41, 0.38};
inline const Rgb EARTH = {0.45, 0.42, 0.38};
inline const Rgb EARTH_DARK = {0.38, 0.35, 0.31};

// batteries.ts:33
inline void magazineDoor(MeshBuilder& out, double cx, double cz, double width, double height, double depth, double heading, double doorY) {
  const double doorTag = 0;
  const double concreteTag = surfaceTag("concrete");
  boxAlong(out, cx, doorY + height / 2, cz, width, height / 2, depth, heading, Rgb{0.1, 0.1, 0.1}, doorTag);
  boxAlong(out, cx, doorY + height + 0.1, cz, width + 0.2, 0.15, depth, heading, CONCRETE_DARK, concreteTag);
}

// the seaward frame of a battery: a + t*u - n*d (what the TS writes out longhand)
struct Sea {
  EdgeAt s;
  P2 at(double u, double d) const { return {s.a.x + s.tx * u - s.nx * d, s.a.z + s.tz * u - s.nz * d}; }
  P2 atF(double f, double d) const { return {s.a.x + s.tx * f * s.L - s.nx * d, s.a.z + s.tz * f * s.L - s.nz * d}; }
  P2 aBack(double d) const { return {s.a.x - s.nx * d, s.a.z - s.nz * d}; }
  P2 bBack(double d) const { return {s.b.x - s.nx * d, s.b.z - s.nz * d}; }
};
inline void deckSlab(MeshBuilder& out, const Sea& S, double d0, double d1, double y, const Rgb& c) {
  capPolygon(out, Ring{S.aBack(d0), S.bBack(d0), S.bBack(d1), S.aBack(d1)}, y, c, 0);
}
inline void stairOn(MeshBuilder& out, const P2& a, const P2& b, double y0, double y1, double riser) {
  StairOpts o; o.material = "concrete"; o.colour = CONCRETE; o.riser = riser; o.railKind = "solid";
  stair(out, a, b, y0, y1, o);
}
inline void bermQuad(MeshBuilder& out, const V3& p0, const V3& p1, const V3& p2, const V3& p3, const V3& n) {
  out.quad({p0, p1, p2, p3}, n, UVQ, EARTH, 0);
}

// batteries.ts:94
inline void batteryChamberlin(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const Sea S{edgeAt(ring, longestEdge(ring))};
  const EdgeAt& seaward = S.s;
  const double parapetHeight = 3.5;
  const double deckHeight = 0.3;
  const double magHeight = 2.8;
  const double parapeDepth = 2.4;
  const P2 pit = S.at(seaward.L / 2, 0.7);
  const double pitRx = 2.5;
  gunPit(out, pit.x, pit.z, pitRx, 2.0, 0.0, 2.0, parapetHeight, CONCRETE, CONCRETE_DARK, CONCRETE_DARKER);
  const double parapeWidth = seaward.L;
  const double segmentWidth = (parapeWidth - pitRx * 2.8) / 2;
  const P2 left = S.at(segmentWidth / 2, parapeDepth / 2);
  boxAlong(out, left.x, parapetHeight / 2, left.z, segmentWidth * 0.95, parapetHeight / 2, parapeDepth, seaward.heading, CONCRETE, surfaceTag("concrete"));
  const P2 right = S.at(parapeWidth - segmentWidth / 2, parapeDepth / 2);
  boxAlong(out, right.x, parapetHeight / 2, right.z, segmentWidth * 0.95, parapetHeight / 2, parapeDepth, seaward.heading, CONCRETE, surfaceTag("concrete"));
  const double deckDepth = 4.5;
  deckSlab(out, S, parapeDepth, parapeDepth + deckDepth, deckHeight, CONCRETE_DARK);
  const double magDepth = 3.2;
  const P2 mag = S.at(seaward.L / 2, parapeDepth + deckDepth + magDepth / 2);
  boxAlong(out, mag.x, (deckHeight + magHeight) / 2, mag.z, seaward.L * 0.85, (magHeight - deckHeight) / 2, magDepth, seaward.heading, CONCRETE_DARKER, surfaceTag("concrete"));
  deckSlab(out, S, parapeDepth + deckDepth, parapeDepth + deckDepth + magDepth, magHeight, CONCRETE_DARK);
  for (int i = 1; i < 5; i++) {
    const double u = ((double)i / 5) * seaward.L;
    const P2 d = S.at(u, parapeDepth + deckDepth + 0.15);
    magazineDoor(out, d.x, d.z, 0.8, 1.2, 0.3, seaward.heading, deckHeight);
  }
  for (int i = 1; i < 4; i++) {
    const double u = ((double)i / 4) * seaward.L;
    const P2 d = S.at(u, parapeDepth + deckDepth + magDepth - 0.1);
    magazineDoor(out, d.x, d.z, 0.7, 0.9, 0.3, seaward.heading, deckHeight + 0.3);
  }
  for (int j = 1; j < 3; j++) {
    const P2 p = S.at(seaward.L / 3, parapeDepth + deckDepth + magDepth * ((double)j / 3));
    boxAlong(out, p.x, (deckHeight + magHeight) / 2, p.z, seaward.L * 0.7, (magHeight - deckHeight) / 2, 0.25, seaward.heading + M_PI / 2, CONCRETE_DARKER, 0);
  }
  stairOn(out, S.atF(0.3, parapeDepth + 1.0), S.atF(0.3, parapeDepth + deckDepth + magDepth - 0.5), deckHeight, magHeight, 0.18);
  for (int i = 0; i < 3; i++) {
    const P2 h = S.atF((i + 0.5) / 3, parapeDepth + deckDepth + magDepth / 2);
    boxAlong(out, h.x, (deckHeight + magHeight) / 2, h.z, 0.4, (magHeight - deckHeight) / 2, 0.4, seaward.heading, CONCRETE_DARKER, surfaceTag("concrete"));
  }
  for (int k = 0; k < 2; k++) {
    for (int i = 1; i < 5; i++) {
      const double u = ((double)i / 5) * seaward.L;
      const P2 c = S.at(u, parapeDepth + deckDepth + magDepth * 0.25 + k * 0.6);
      boxAlong(out, c.x, deckHeight + 0.3 + k * 0.5, c.z, 0.5, 0.3, 0.4, seaward.heading + M_PI / 2, CONCRETE_DARKER, 0);
    }
  }
  for (int i = 0; i < 5; i++) {
    const P2 r = S.atF((i + 0.5) / 5, parapeDepth + deckDepth + magDepth * 0.5);
    boxAlong(out, r.x, deckHeight + magHeight * 0.3, r.z, 0.25, magHeight * 0.3, 0.35, seaward.heading + M_PI / 2, Rgb{0.35, 0.35, 0.32}, 0);
  }
  const double bermMid = magHeight;
  const double bermEnd = 0;
  const P2 bermFront = S.atF(0.5, parapeDepth + deckDepth);
  const P2 bermBack = S.atF(0.5, parapeDepth + deckDepth + magDepth + 1.5);
  const P2 bermL0 = S.aBack(parapeDepth + deckDepth);
  const P2 bermL1 = S.aBack(parapeDepth + deckDepth + magDepth + 1.5);
  const double dx = bermL1.x - bermL0.x;
  const double dz = bermL1.z - bermL0.z;
  const double slope = jsOr1(jsHypot({dx, dz}));
  const double slopeNx = -dz / slope;
  const double slopeNz = dx / slope;
  bermQuad(out, V3{bermL0.x, bermMid, bermL0.z}, V3{bermFront.x, bermMid, bermFront.z}, V3{bermBack.x, bermEnd, bermBack.z}, V3{bermL1.x, bermEnd, bermL1.z}, V3{slopeNx, 0.5, slopeNz});
  capPolygon(out, Ring{bermL0, bermFront, bermBack, bermL1}, bermMid, EARTH_DARK, 0);
}

// batteries.ts:276
inline void batteryCrosby(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const Sea S{edgeAt(ring, longestEdge(ring))};
  const EdgeAt& seaward = S.s;
  const double parapetHeight = 3.0;
  const double deckHeight = 0.25;
  const double magHeight = 2.2;
  const double parapeDepth = 1.8;
  const double pitRx = 1.9;
  for (int pit = 0; pit < 2; pit++) {
    const P2 p = S.atF((pit + 0.5) / 2, 0.6);
    gunPit(out, p.x, p.z, pitRx, 1.6, 0.0, 1.8, parapetHeight, CONCRETE, CONCRETE_DARK, CONCRETE_DARKER);
  }
  const double parapeWidth = seaward.L;
  const double segment1Width = (parapeWidth * 0.35 - pitRx * 1.2) * 0.9;
  const double segment2Width = (parapeWidth * 0.30 - pitRx * 1.2) * 0.9;
  const double segment3Width = (parapeWidth * 0.35 - pitRx * 1.2) * 0.9;
  { const P2 p = S.at(segment1Width / 2, parapeDepth / 2);
    boxAlong(out, p.x, parapetHeight / 2, p.z, segment1Width, parapetHeight / 2, parapeDepth, seaward.heading, CONCRETE, surfaceTag("concrete")); }
  { const P2 p = S.at(parapeWidth / 2, parapeDepth / 2);
    boxAlong(out, p.x, parapetHeight / 2, p.z, segment2Width, parapetHeight / 2, parapeDepth, seaward.heading, CONCRETE, surfaceTag("concrete")); }
  { const P2 p = S.at(parapeWidth - segment3Width / 2, parapeDepth / 2);
    boxAlong(out, p.x, parapetHeight / 2, p.z, segment3Width, parapetHeight / 2, parapeDepth, seaward.heading, CONCRETE, surfaceTag("concrete")); }
  const double deckDepth = 3.5;
  deckSlab(out, S, parapeDepth, parapeDepth + deckDepth, deckHeight, CONCRETE_DARK);
  const double magDepth = 2.5;
  { const P2 p = S.at(seaward.L / 2, parapeDepth + deckDepth + magDepth / 2);
    boxAlong(out, p.x, (deckHeight + magHeight) / 2, p.z, seaward.L * 0.8, (magHeight - deckHeight) / 2, magDepth, seaward.heading, CONCRETE_DARKER, surfaceTag("concrete")); }
  deckSlab(out, S, parapeDepth + deckDepth, parapeDepth + deckDepth + magDepth, magHeight, CONCRETE_DARK);
  for (int i = 1; i < 5; i++) {
    const double u = ((double)i / 5) * seaward.L;
    const P2 d = S.at(u, parapeDepth + deckDepth + 0.15);
    magazineDoor(out, d.x, d.z, 0.75, 1.1, 0.3, seaward.heading, deckHeight);
  }
  for (int i = 1; i < 4; i++) {
    const double u = ((double)i / 4) * seaward.L;
    const P2 d = S.at(u, parapeDepth + deckDepth + magDepth - 0.1);
    magazineDoor(out, d.x, d.z, 0.65, 0.85, 0.3, seaward.heading, deckHeight + 0.2);
  }
  { const P2 p = S.at(seaward.L / 2, parapeDepth + deckDepth + magDepth / 2);
    boxAlong(out, p.x, (deckHeight + magHeight) / 2, p.z, seaward.L * 0.7, (magHeight - deckHeight) / 2, 0.2, seaward.heading + M_PI / 2, CONCRETE_DARKER, 0); }
  stairOn(out, S.atF(0.25, parapeDepth + 1.0), S.atF(0.25, parapeDepth + deckDepth + magDepth - 0.5), deckHeight, magHeight, 0.16);
  for (int i = 0; i < 2; i++) {
    const P2 h = S.atF((i + 0.5) / 2, parapeDepth + deckDepth + magDepth / 2);
    boxAlong(out, h.x, (deckHeight + magHeight) / 2, h.z, 0.35, (magHeight - deckHeight) / 2, 0.35, seaward.heading, CONCRETE_DARKER, surfaceTag("concrete"));
  }
  for (int k = 0; k < 2; k++) {
    for (int i = 0; i < 5; i++) {
      const double u = ((double)i / 5) * seaward.L;
      const P2 r = S.at(u, parapeDepth + deckDepth + magDepth * 0.4 + k * 0.5);
      boxAlong(out, r.x, deckHeight + k * 0.6, r.z, 0.2, 0.25, 0.3, seaward.heading + M_PI / 2, Rgb{0.35, 0.35, 0.32}, 0);
    }
  }
  const P2 bermL0 = S.aBack(parapeDepth + deckDepth);
  const P2 bermL1 = S.aBack(parapeDepth + deckDepth + magDepth + 1.2);
  const P2 bermR0 = S.bBack(parapeDepth + deckDepth);
  const P2 bermR1 = S.bBack(parapeDepth + deckDepth + magDepth + 1.2);
  bermQuad(out, V3{bermL0.x, magHeight, bermL0.z}, V3{bermR0.x, magHeight, bermR0.z}, V3{bermR1.x, 0, bermR1.z}, V3{bermL1.x, 0, bermL1.z}, V3{0, 0.6, 0});
  capPolygon(out, Ring{bermL0, bermR0, bermR1, bermL1}, magHeight, EARTH_DARK, 0);
}

// batteries.ts:417
inline void batteryGodfrey(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);
  const Sea S{edgeAt(ring, longestEdge(ring))};
  const EdgeAt& seaward = S.s;
  const double parapetHeight = 3.2;
  const double deckHeight = 0.3;
  const double magHeight = 2.5;
  const double parapeDepth = 2.0;
  const double pitRx = 2.1;
  for (int pit = 0; pit < 3; pit++) {
    const P2 p = S.atF((pit + 0.5) / 3, 0.65);
    gunPit(out, p.x, p.z, pitRx, 1.8, 0.0, 1.9, parapetHeight, CONCRETE, CONCRETE_DARK, CONCRETE_DARKER);
  }
  const double parapeWidth = seaward.L;
  const double segmentWidth = (parapeWidth - pitRx * 3.6) / 4;
  for (int seg = 0; seg < 4; seg++) {
    const P2 p = S.at(segmentWidth * (seg + 0.5), parapeDepth / 2);
    boxAlong(out, p.x, parapetHeight / 2, p.z, segmentWidth * 0.95, parapetHeight / 2, parapeDepth, seaward.heading, CONCRETE, surfaceTag("concrete"));
  }
  const double deckDepth = 3.8;
  deckSlab(out, S, parapeDepth, parapeDepth + deckDepth, deckHeight, CONCRETE_DARK);
  const double magDepth = 2.8;
  { const P2 p = S.at(seaward.L / 2, parapeDepth + deckDepth + magDepth / 2);
    boxAlong(out, p.x, (deckHeight + magHeight) / 2, p.z, seaward.L * 0.85, (magHeight - deckHeight) / 2, magDepth, seaward.heading, CONCRETE_DARKER, surfaceTag("concrete")); }
  deckSlab(out, S, parapeDepth + deckDepth, parapeDepth + deckDepth + magDepth, magHeight, CONCRETE_DARK);
  for (int i = 1; i < 6; i++) {
    const double u = ((double)i / 6) * seaward.L;
    const P2 d = S.at(u, parapeDepth + deckDepth + 0.15);
    magazineDoor(out, d.x, d.z, 0.8, 1.15, 0.3, seaward.heading, deckHeight);
  }
  for (int i = 1; i < 5; i++) {
    const double u = ((double)i / 5) * seaward.L;
    const P2 d = S.at(u, parapeDepth + deckDepth + magDepth - 0.1);
    magazineDoor(out, d.x, d.z, 0.7, 0.95, 0.3, seaward.heading, deckHeight + 0.4);
  }
  for (int j = 1; j < 3; j++) {
    const P2 p = S.at(seaward.L / 3, parapeDepth + deckDepth + magDepth * ((double)j / 3));
    boxAlong(out, p.x, (deckHeight + magHeight) / 2, p.z, seaward.L * 0.75, (magHeight - deckHeight) / 2, 0.22, seaward.heading + M_PI / 2, CONCRETE_DARKER, 0);
  }
  stairOn(out, S.atF(0.3, parapeDepth + 1.2), S.atF(0.3, parapeDepth + deckDepth + magDepth - 0.5), deckHeight, magHeight, 0.17);
  for (int i = 0; i < 4; i++) {
    const P2 h = S.atF((i + 0.5) / 4, parapeDepth + deckDepth + magDepth / 2);
    boxAlong(out, h.x, (deckHeight + magHeight) / 2, h.z, 0.42, (magHeight - deckHeight) / 2, 0.42, seaward.heading, CONCRETE_DARKER, surfaceTag("concrete"));
  }
  for (int k = 0; k < 3; k++) {
    for (int i = 1; i < 5; i++) {
      const double u = ((double)i / 5) * seaward.L;
      const P2 c = S.at(u, parapeDepth + deckDepth + magDepth * 0.2 + k * 0.7);
      boxAlong(out, c.x, deckHeight + 0.4 + k * 0.5, c.z, 0.55, 0.3, 0.45, seaward.heading + M_PI / 2, CONCRETE_DARKER, 0);
    }
  }
  for (int i = 0; i < 6; i++) {
    const P2 r = S.atF((i + 0.5) / 6, parapeDepth + deckDepth + magDepth * 0.6);
    boxAlong(out, r.x, deckHeight + magHeight * 0.4, r.z, 0.3, magHeight * 0.35, 0.4, seaward.heading + M_PI / 2, Rgb{0.35, 0.35, 0.32}, 0);
  }
  for (const int side : {-1, 1}) {
    const double edgeX = (side < 0 ? seaward.a.x : seaward.b.x) + seaward.nx * 0.5;
    const double edgeZ = (side < 0 ? seaward.a.z : seaward.b.z) + seaward.nz * 0.5;
    const double flankX = edgeX - seaward.nx * (parapeDepth + deckDepth + magDepth / 2);
    const double flankZ = edgeZ - seaward.nz * (parapeDepth + deckDepth + magDepth / 2);
    boxAlong(out, flankX, (deckHeight + magHeight) / 2, flankZ, 0.5, (magHeight - deckHeight) / 2, magDepth, seaward.heading + M_PI / 2, CONCRETE_DARKER, surfaceTag("concrete"));
  }
  for (int k = 0; k < 2; k++) {
    for (int i = 0; i < 8; i++) {
      const double u = ((double)i / 8) * seaward.L;
      const P2 s = S.at(u, parapeDepth + deckDepth + magDepth * 0.8 + k * 0.6);
      boxAlong(out, s.x, deckHeight + k * 0.7, s.z, 0.25, 0.25, 0.35, seaward.heading, Rgb{0.40, 0.40, 0.37}, 0);
    }
  }
  const P2 bermL0 = S.aBack(parapeDepth + deckDepth);
  const P2 bermL1 = S.aBack(parapeDepth + deckDepth + magDepth + 1.4);
  const P2 bermR0 = S.bBack(parapeDepth + deckDepth);
  const P2 bermR1 = S.bBack(parapeDepth + deckDepth + magDepth + 1.4);
  bermQuad(out, V3{bermL0.x, magHeight, bermL0.z}, V3{bermR0.x, magHeight, bermR0.z}, V3{bermR1.x, 0, bermR1.z}, V3{bermL1.x, 0, bermL1.z}, V3{0, 0.65, 0});
  capPolygon(out, Ring{bermL0, bermR0, bermR1, bermL1}, magHeight, EARTH_DARK, 0);
}

// ---- dispatch (lmT1) ----
using Fn = void (*)(MeshBuilder&, const Fit&);
inline const std::vector<std::pair<const char*, Fn>>& table() {
  static const std::vector<std::pair<const char*, Fn>> T = {
  {"academyOfArtLiberalArts_332374374", academyOfArtLiberalArts_332374374},
  {"b4_bank_32947510", b4_bank_32947510},
  {"b5_civic_32863779", b5_civic_32863779},
  {"savingsUnionBank_32946683", savingsUnionBank_32946683},
  {"cliffHouse_168942988", cliffHouse_168942988},
  {"e14_ribbonTower_260318176", e14_ribbonTower_260318176},
  {"rinconAnnex", rinconAnnex},
  {"strandTheatre", strandTheatre},
  {"b11_mileRocksLighthouse_847856761", b11_mileRocksLighthouse_847856761},
  {"b11_nobHillTheatre_256733821", b11_nobHillTheatre_256733821},
  {"b11_powerhouse_27996721", b11_powerhouse_27996721},
  {"b3_substation_192883977", b3_substation_192883977},
  {"b4_residential_172886856", b4_residential_172886856},
  {"bimbos365Club", bimbos365Club},
  {"buchanan745", buchanan745},
  {"esplanadeMainStage", esplanadeMainStage},
  {"buddhistChurchOfSanFrancisco", buddhistChurchOfSanFrancisco},
  {"ccsfChinatownNorthBeach", ccsfChinatownNorthBeach},
  {"ccsfCivicCenter", ccsfCivicCenter},
  {"clockTowerBuilding", clockTowerBuilding},
  {"clubFugazi", clubFugazi},
  {"columbarium_273493901", columbarium_273493901},
  {"contemporaryJewishMuseum", contemporaryJewishMuseum},
  {"e9_ATT_430Bush", e9_ATT_430Bush},
  {"e9_WellsFargo", e9_WellsFargo},
  {"eightyEightKearny", eightyEightKearny},
  {"emporiumWestfield", emporiumWestfield},
  {"ghirardelliClockTower", ghirardelliClockTower},
  {"gladTidingsChurch", gladTidingsChurch},
  {"greatStarTheater", greatStarTheater},
  {"hamiltonSquareBaptistChurch", hamiltonSquareBaptistChurch},
  {"holyTrinityOrthodoxCathedral", holyTrinityOrthodoxCathedral},
  {"humboldtBankBuilding", humboldtBankBuilding},
  {"mountZionBaptistChurch", mountZionBaptistChurch},
  {"oneMontgomeryStreet", oneMontgomeryStreet},
  {"operaPlazaCourtyard", operaPlazaCourtyard},
  {"presidioOfficersClub", presidioOfficersClub},
  {"randallMuseum_705309578", randallMuseum_705309578},
  {"spreckelsTempleOfMusic", templeOfMusic},
  {"stJohnColtraneChurch", stJohnColtraneChurch},
  {"theIndependent", theIndependent},
  {"transbayTransitionStructure", transbayTransitionStructure},
  {"ukrainianOrthodoxStMichael", ukrainianOrthodoxStMichael},
  {"ussPampanito", ussPampanito},
  {"batteryChamberlin", batteryChamberlin},
  {"batteryCrosby", batteryCrosby},
  {"batteryGodfrey", batteryGodfrey},
  };
  return T;
}
inline bool has(const std::string& key) { for (const auto& r : table()) if (key == r.first) return true; return false; }
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  for (const auto& r : table()) if (key == r.first) { r.second(out, fit); return true; }
  return false;
}

}  // namespace lmt1
}  // namespace geo
