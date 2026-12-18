// landmarks/sf/districts/market-west.ts — the hand-extended specs (specPlus: tower() then `extra`) and hand builders. Line-by-line; `// market-west.ts:N`.
// sign() calls (GOLDEN GATE blades, marquee letters/lines, WARFIELD) are signage.ts side channels: documented no-ops here.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_market_west_extra_ts {

constexpr double EMITL = 0.5;  // market-west.ts:29
inline double tg(const char* n) { return surfaceTag(n); }  // market-west.ts:31 T.*

struct Edge { P2 a, b; double tx, tz, nx, nz, L; int idx = -1; };  // market-west.ts:98 (idx stands for ring.indexOf(e.a))

// market-west.ts:104
inline Edge edgeOf(const Ring& ring, int i) {
  const P2 a = ring[i];
  const P2 b = ring[(i + 1) % ring.size()];
  const double L = std::hypot(b.x - a.x, b.z - a.z);
  const double Lz = L != 0 ? L : 1;
  const double tx = (b.x - a.x) / Lz;
  const double tz = (b.z - a.z) / Lz;
  Edge e{a, b, tx, tz, tz, -tx, Lz, i};
  return e;
}
// market-west.ts:120
inline Edge edgeNear(const Ring& ring, double len) {
  int best = 0;
  double score = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const Edge e = edgeOf(ring, (int)i);
    const double s = std::fabs(e.L - len) + ((e.a.z + e.b.z) / 2) * 0.01;
    if (s < score) { score = s; best = (int)i; }
  }
  return edgeOf(ring, best);
}
// market-west.ts:140
inline P2 at(const Edge& e, double u, double o) { return {e.a.x + e.tx * u + e.nx * o, e.a.z + e.tz * u + e.nz * o}; }
inline bool boxed(const Ring& ring) { return ring.size() == 4; }  // :142
// market-west.ts:145
inline Edge frontOfBox(const Ring& ring) {
  Edge best = edgeOf(ring, 0);
  for (size_t i = 1; i < ring.size(); i++) { const Edge e = edgeOf(ring, (int)i); if (e.nz < best.nz) best = e; }
  return best;
}
// market-west.ts:154
inline Edge partOf(const Edge& e, double u0, double u1) {
  const P2 a = at(e, u0, 0);
  const P2 b = at(e, u1, 0);
  Edge r{a, b, e.tx, e.tz, e.nx, e.nz, std::fabs(u1 - u0)};
  r.idx = -1;
  return r;
}
// market-west.ts:160
inline void quad(MeshBuilder& out, const std::array<V3, 4>& p, const V3& n, const Rgb& c, double tag = 0) { out.quad(p, n, UVQ, c, tag); }

// market-west.ts:168 — a block in an edge's frame
inline void slab(MeshBuilder& out, const Edge& e, double u0, double u1, double o0, double o1, double y0, double y1, const Rgb& c, double tag = 0) {
  auto P = [&](double u, double o, double y) { return V3{e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
  quad(out, {P(u0, o1, y0), P(u1, o1, y0), P(u1, o1, y1), P(u0, o1, y1)}, {e.nx, 0, e.nz}, c, tag);
  quad(out, {P(u1, o0, y0), P(u0, o0, y0), P(u0, o0, y1), P(u1, o0, y1)}, {-e.nx, 0, -e.nz}, c, tag);
  quad(out, {P(u0, o0, y0), P(u0, o1, y0), P(u0, o1, y1), P(u0, o0, y1)}, {-e.tx, 0, -e.tz}, c, tag);
  quad(out, {P(u1, o1, y0), P(u1, o0, y0), P(u1, o0, y1), P(u1, o1, y1)}, {e.tx, 0, e.tz}, c, tag);
  quad(out, {P(u0, o0, y1), P(u0, o1, y1), P(u1, o1, y1), P(u1, o0, y1)}, {0, 1, 0}, c, tag);
  quad(out, {P(u0, o1, y0), P(u0, o0, y0), P(u1, o0, y0), P(u1, o1, y0)}, {0, -1, 0}, c, tag);
}
// market-west.ts:181
inline void panel(MeshBuilder& out, const Edge& e, double u0, double u1, double o, double y0, double y1, const Rgb& c, double tag = 0) {
  auto P = [&](double u, double y) { return V3{e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
  quad(out, {P(u0, y0), P(u1, y0), P(u1, y1), P(u0, y1)}, {e.nx, 0, e.nz}, c, tag);
}

struct MqOpt {  // market-west.ts:193 marquee options
  Rgb frame{}, board{};
  std::optional<Rgb> name;
  std::optional<double> nameShare;
  std::optional<Rgb> nameBack;
  std::optional<double> letters;
  std::optional<Rgb> bulb;
  std::optional<Rgb> soffit;
  std::vector<std::string> lines;
  std::string nameText;
};

// market-west.ts:193
inline void marquee(MeshBuilder& out, const Edge& e, double u, double w, double y0, double h, double depth, const MqOpt& o) {
  const double u0 = u - w / 2;
  const double u1 = u + w / 2;
  slab(out, e, u0, u1, 0, depth, y0, y0 + h, o.frame, tg("metal"));
  const Rgb bulb = o.bulb ? *o.bulb : Rgb{1, 0.86, 0.5};
  for (double uu = u0 + 0.3; uu < u1 - 0.2; uu += 0.6) {
    for (double yy : {y0 + 0.12, y0 + h - 0.12}) panel(out, e, uu - 0.1, uu + 0.1, depth + 0.06, yy - 0.1, yy + 0.1, bulb, EMITL);
  }
  const double share = o.name ? (o.nameShare ? *o.nameShare : 0.35) : 0;
  const double yb = y0 + h * 0.1;
  const double yt = y0 + h * (0.92 - share);
  panel(out, e, u0 + 0.25, u1 - 0.25, depth + 0.03, yb, yt, o.board, EMITL);
  auto cheek = [&](double uu, double s) {
    auto P = [&](double oo, double y) { return V3{e.a.x + e.tx * (uu + s * 0.03) + e.nx * oo, y, e.a.z + e.tz * (uu + s * 0.03) + e.nz * oo}; };
    quad(out, {P(depth - 0.2, yb), P(0.4, yb), P(0.4, yt), P(depth - 0.2, yt)}, {e.tx * s, 0, e.tz * s}, o.board, EMITL);
  };
  cheek(u0, -1);
  cheek(u1, 1);
  if (!o.lines.empty()) {  // market-west.ts:202
    const double n = (double)o.lines.size(), row = (yt - yb) / n, cu = u, heading = jsAtan2(e.nx, e.nz);
    for (size_t k = 0; k < o.lines.size(); k++) {
      const std::string& t = o.lines[k];
      const double y = yt - row * ((double)k + 0.5);
      SignSpec ss; ss.type = "flat"; ss.text = t; ss.h = jsMin(0.55, row * 0.62); ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.1, 0.1, 0.12}; ss.lit = "back"; ss.w = jsMin(w - 0.9, (double)t.size() * row * 0.62);
      sign(out, ss, signPoint(e.a.x + e.tx * cu + e.nx * (depth + 0.05), y, e.a.z + e.tz * cu + e.nz * (depth + 0.05), heading));
    }
  }
  if (o.name) {
    const double ya = yt + h * 0.05;
    const double yz = y0 + h * 0.9;
    panel(out, e, u0 + 0.4, u1 - 0.4, depth + 0.05, ya, yz, o.nameBack ? *o.nameBack : o.frame, tg("metal"));
    const double n = !o.nameText.empty() ? -1 : (o.letters ? *o.letters : 0);
    if (!o.nameText.empty()) {  // market-west.ts:216
      SignSpec ss; ss.type = "flat"; ss.text = o.nameText; ss.h = (yz - ya) * 0.62; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = *o.name; ss.lit = "self"; ss.w = jsMin(w - 1.8, (double)o.nameText.size() * (yz - ya) * 0.7);
      sign(out, ss, signPoint(e.a.x + e.tx * u + e.nx * (depth + 0.08), (ya + yz) / 2, e.a.z + e.tz * u + e.nz * (depth + 0.08), jsAtan2(e.nx, e.nz)));
    }
    if (n == 0) panel(out, e, u0 + 0.8, u1 - 0.8, depth + 0.08, ya + (yz - ya) * 0.18, yz - (yz - ya) * 0.18, *o.name, EMITL);
    const double span = (u1 - u0 - 1.6) / jsMax(1, n);
    for (int k = 0; k < n; k++) {
      const double c = u0 + 0.8 + span * (k + 0.5);
      panel(out, e, c - span * 0.32, c + span * 0.32, depth + 0.08, ya + (yz - ya) * 0.14, yz - (yz - ya) * 0.14, *o.name, EMITL);
    }
  }
  // market-west.ts:226 the soffit, lit
  auto PP = [&](double uu, double oo) { return V3{e.a.x + e.tx * uu + e.nx * oo, y0 - 0.02, e.a.z + e.tz * uu + e.nz * oo}; };
  quad(out, {PP(u0 + 0.2, depth - 0.2), PP(u0 + 0.2, 0.1), PP(u1 - 0.2, 0.1), PP(u1 - 0.2, depth - 0.2)}, {0, -1, 0}, o.soffit ? *o.soffit : Rgb{1, 0.92, 0.7}, EMITL);
}

// market-west.ts:230 blade — the sign() letters are a no-op
inline void blade(MeshBuilder& out, const Edge& e, double u, double y0, double y1, double depth, double t, const Rgb& body, const Rgb& lit) {
  slab(out, e, u - t / 2, u + t / 2, 0.3, 0.3 + depth, y0, y1, body, tg("metal"));
  for (double s : {-1.0, 1.0}) {
    const double uu = u + s * (t / 2 + 0.02);
    auto P = [&](double oo, double y) { return V3{e.a.x + e.tx * uu + e.nx * oo, y, e.a.z + e.tz * uu + e.nz * oo}; };
    quad(out, {P(0.3 + depth * 0.8, y0 + 0.6), P(0.3 + depth * 0.2, y0 + 0.6), P(0.3 + depth * 0.2, y1 - 0.6), P(0.3 + depth * 0.8, y1 - 0.6)}, {e.tx * s, 0, e.tz * s}, lit, EMITL);
  }
}

// market-west.ts:246
inline Ring nudge(const Ring& r, double d) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const size_t j = (i + 1) % r.size(); a += r[i].x * r[j].z - r[j].x * r[i].z; }
  return offsetRing(r, a > 0 ? d : -d);
}

// market-west.ts:272
struct RC { P2 c, toward; };
inline RC roundCorner(const Ring& ring, double max) {
  double x = 0, z = 0, n = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const Edge e = edgeOf(ring, (int)i);
    if (e.L > max) continue;
    x += (e.a.x + e.b.x) / 2;
    z += (e.a.z + e.b.z) / 2;
    n++;
  }
  const P2 c{x / jsMax(1, n), z / jsMax(1, n)};
  double mx = 0, mz = 0;
  for (const P2& p : ring) { mx += p.x; mz += p.z; }
  mx /= ring.size();
  mz /= ring.size();
  double l = std::hypot(mx - c.x, mz - c.z);
  if (l == 0) l = 1;
  return {c, P2{(mx - c.x) / l, (mz - c.z) / l}};
}

// market-west.ts:293
inline void faceOn(MeshBuilder& out, const Edge& e, double u0, double u1, double y0, double y1, const TowerFace& f, double o = 0.02) {
  const Ring r{at(e, u0, o), at(e, u1, o), at(e, u1, o - 1), at(e, u0, o - 1)};
  faceBand(out, r, y0, y1, f);
}
// market-west.ts:298
inline std::vector<Edge> longWalls(const Ring& ring, double min) {
  Edge L = edgeOf(ring, 0);
  for (size_t i = 1; i < ring.size(); i++) if (edgeOf(ring, (int)i).L > L.L) L = edgeOf(ring, (int)i);
  std::vector<Edge> res;
  for (size_t i = 0; i < ring.size(); i++) { const Edge e = edgeOf(ring, (int)i); if (e.L >= min && std::fabs(e.tx * L.tx + e.tz * L.tz) > 0.95) res.push_back(e); }
  return res;
}
// market-west.ts:310
inline std::vector<Edge> endWalls(const Ring& ring, double min) {
  Edge L = edgeOf(ring, 0);
  for (size_t i = 1; i < ring.size(); i++) if (edgeOf(ring, (int)i).L > L.L) L = edgeOf(ring, (int)i);
  std::vector<Edge> res;
  for (size_t i = 0; i < ring.size(); i++) { const Edge e = edgeOf(ring, (int)i); if (e.L >= min && std::fabs(e.tx * L.tx + e.tz * L.tz) < 0.3) res.push_back(e); }
  return res;
}
// market-west.ts:323
inline Ring strip(const Edge& e, double u0, double u1, double d) { return {at(e, u0, 0), at(e, u1, 0), at(e, u1, -d), at(e, u0, -d)}; }

// market-west.ts:326
inline void mansardOn(MeshBuilder& out, const Ring& ring, double y, double h, double inset, const Rgb& c, double tag, const Ring* given = nullptr) {
  const Ring top = given ? *given : insetRing(ring, inset);
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    const Edge e = edgeOf(ring, (int)i);
    double n = std::hypot(h, inset);
    if (n == 0) n = 1;
    quad(out, {V3{ring[i].x, y, ring[i].z}, V3{ring[j].x, y, ring[j].z}, V3{top[j].x, y + h, top[j].z}, V3{top[i].x, y + h, top[i].z}}, {e.nx * h / n, inset / n, e.nz * h / n}, c, tag);
  }
  capPolygon(out, top, y + h, c, tag);
}
// market-west.ts:338
inline void stripRoof(MeshBuilder& out, const Edge& e, double u0, double u1, double d, double y, double h, double inset, const Rgb& c, double tag) {
  const double i = jsMin(inset, d / 2 - 0.2);
  const Ring giv{at(e, u0 + i, -i), at(e, u1 - i, -i), at(e, u1 - i, -(d - i)), at(e, u0 + i, -(d - i))};
  mansardOn(out, strip(e, u0, u1, d), y, h, inset, c, tag, &giv);
}
// market-west.ts:344
inline void raise(MeshBuilder& out, const Ring& ring, double height, const TowerSpec& s) {
  Fit f; f.hx = 0; f.hz = 0; f.height = height; f.ring = ring;
  tower(out, f, s);
}
// market-west.ts:36
inline void domeMW(MeshBuilder& out, double cx, double cz, double y0, double r, double h, const Rgb& colour, int sides = 16, double tag = -1) {
  if (tag < 0) tag = tg("copper");
  const int rings = 6;
  for (int k = 0; k < rings; k++) {
    const double a0 = ((double)k / rings) * (M_PI / 2);
    const double a1 = ((double)(k + 1) / rings) * (M_PI / 2);
    prism(out, cx, cz, y0 + jsSin(a0) * h, y0 + jsSin(a1) * h, jsCos(a0) * r, sides, colour, tag, jsMax(0.01, jsCos(a1) * r), k == rings - 1);
  }
}

// a TowerFace in one line (NAN = field absent)
inline TowerFace tf(FaceKind kind, const char* material, Rgb wall, std::optional<Rgb> glass, double pitch, double solid, double depth, double floor, bool arched = false) {
  TowerFace f; f.kind = kind; f.material = material ? material : ""; f.wall = wall; f.glass = glass;
  if (!std::isnan(pitch)) f.pitch = pitch;
  if (!std::isnan(solid)) f.solid = solid;
  if (!std::isnan(depth)) f.depth = depth;
  if (!std::isnan(floor)) f.floor = floor;
  f.arched = arched;
  return f;
}
constexpr double NA = NAN;
inline Tier tier(double to, const TowerFace& f, std::optional<TierCornice> c = std::nullopt) { Tier t; t.to = to; t.face = f; t.cornice = c; return t; }

// market-west.ts:349-351
const Rgb CREAM_TERRACOTTA{0.88, 0.86, 0.8};
const Rgb WARM_GLASS{0.24, 0.26, 0.28};

// market-west.ts:259 specPlus: tower() then `extra` on a ring 3 cm out
template <class F>
inline void specPlus(MeshBuilder& out, const Fit& fit, const TowerSpec& s, F extra) {
  tower(out, fit, s);
  const double H = (fit.height > 0.6 * s.height && fit.height < 1.6 * s.height) ? fit.height : s.height;
  extra(out, nudge(towerRing(fit), 0.03), H);
}

inline bool has(const std::string& key) {
  static const char* const K[] = {"warfieldBuilding", "warfieldAuditorium", "goldenGateTheatre", "hiberniaBank", "hotelWhitcomb", "vanNess100", "market1455", "market1145"};
  for (const char* k : K) if (key == k) return true;
  return false;
}

inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  const double metal = tg("metal"), terracotta = tg("terracotta"), granite = tg("granite"), glassT = tg("glass");
  if (key == "warfieldBuilding") {  // market-west.ts:358
    TowerSpec s; s.height = 40;
    BaseSpec b; b.height = 8.5; b.face = tf(FaceKind::punched, "terracotta", CREAM_TERRACOTTA, Rgb{0.18, 0.2, 0.22}, 5.6, 0.22, NA, 8.5, true); s.base = b;
    s.tiers = {tier(16.5, tf(FaceKind::fins, "terracotta", CREAM_TERRACOTTA, WARM_GLASS, 5.2, 0.3, 0.35, 4), TierCornice{0.7, 1.1, std::nullopt}),
               tier(35, tf(FaceKind::fins, "terracotta", CREAM_TERRACOTTA, WARM_GLASS, 5.2, 0.3, 0.25, 3.7)),
               tier(1, tf(FaceKind::punched, "terracotta", CREAM_TERRACOTTA, WARM_GLASS, 2.6, 0.42, NA, 5, true), TierCornice{1.3, 1.5, std::nullopt})};
    s.roof = Rgb{0.55, 0.53, 0.5};
    Crown cr; cr.kind = "mast"; cr.height = 9; cr.width = 0.14; cr.colour = Rgb{0.85, 0.85, 0.85}; s.crown = cr;
    specPlus(out, fit, s, [&](MeshBuilder& o, const Ring& ring, double) {
      faceBand(o, ring, 16.5, 35, tf(FaceKind::fins, "terracotta", CREAM_TERRACOTTA, WARM_GLASS, 2.6, 0.07, 0.12, 3.7));
      const Edge e = edgeNear(ring, 46.7);
      MqOpt q; q.frame = Rgb{0.36, 0.17, 0.17}; q.board = Rgb{0.95, 0.94, 0.9}; q.name = Rgb{0.98, 0.6, 0.16}; q.nameShare = 0.4; q.nameBack = Rgb{0.42, 0.3, 0.26}; q.nameText = "THE WARFIELD"; q.lines = {"LIVE MUSIC", "TONIGHT"};
      marquee(o, e, e.L * 0.68, 13, 4.6, 5.2, 3.2, q);
    });
    return true;
  }
  if (key == "warfieldAuditorium") {  // market-west.ts:~290 (the 2026-09-22 rebuild)
    const Ring ring = towerRing(fit);
    const Rgb BRICK{0.66, 0.53, 0.44}, TRIM{0.74, 0.71, 0.64};
    const double H = 22;
    TowerFace blank; blank.kind = FaceKind::blank; blank.wall = Rgb{0.42, 0.4, 0.38}; blank.material = "brick";
    faceBand(out, ring, 0, 3.2, blank);
    TowerFace bb; bb.kind = FaceKind::blank; bb.wall = BRICK; bb.material = "brick";
    faceBand(out, ring, 3.2, H, bb);
    TowerFace bt; bt.kind = FaceKind::blank; bt.wall = TRIM; bt.material = "ashlar";
    faceBand(out, ring, H, H + 1.0, bt);
    capPolygon(out, ring, H + 1.0, Rgb{0.46, 0.45, 0.43}, 0);
    for (size_t i = 0; i < ring.size(); i++) {
      const EdgeAt e = edgeAt(ring, (int)i);
      const double n = jsMax(2, std::round(e.L / 6));
      for (int k = 1; k < n; k++) {
        const double t = k / n;
        boxAlong(out, e.a.x + e.tx * e.L * t + e.nx * 0.2, (3.2 + H) / 2, e.a.z + e.tz * e.L * t + e.nz * 0.2, 0.5, (H - 3.2) / 2, 0.2, e.heading, Rgb{0.6, 0.48, 0.4}, tg("brick"));
      }
    }
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
    x0 += 1.5; x1 -= 1.5; z0 += 1.5; z1 -= 1.5;
    const bool deep = (x1 - x0) > (z1 - z0);
    const Ring fly = deep
      ? Ring{{x0, z0}, {x0 + (x1 - x0) * 0.45, z0}, {x0 + (x1 - x0) * 0.45, z1}, {x0, z1}}
      : Ring{{x0, z0}, {x1, z0}, {x1, z0 + (z1 - z0) * 0.45}, {x0, z0 + (z1 - z0) * 0.45}};
    faceBand(out, fly, H, H + 7, bb);
    TowerFace bt2 = bt;
    faceBand(out, fly, H + 7, H + 7.8, bt2);
    capPolygon(out, fly, H + 7.8, Rgb{0.44, 0.43, 0.41}, 0);
    const EdgeAt e0 = edgeAt(ring, longestEdge(ring));
    for (double f : {-0.2, 0.15}) {
      boxAlong(out, e0.mid.x + e0.tx * e0.L * f, H + 1.9, e0.mid.z + e0.tz * e0.L * f, 1.6, 0.9, 1.2, e0.heading, Rgb{0.5, 0.5, 0.5}, metal);
    }
    for (int k = 0; k < 5; k++) {
      const double y = 5.5 + k * 3.4;
      boxAlong(out, e0.mid.x + e0.nx * 1.1, y, e0.mid.z + e0.nz * 1.1, 2.4, 0.09, 1.1, e0.heading, Rgb{0.22, 0.22, 0.24}, metal);
      boxAlong(out, e0.mid.x + e0.nx * 1.1, y + 0.55, e0.mid.z + e0.nz * 1.1, 2.4, 0.5, 0.06, e0.heading, Rgb{0.22, 0.22, 0.24}, metal);
    }
    for (double sgn : {-1.0, 1.0}) {
      boxAlong(out, e0.mid.x + e0.tx * sgn * 2.3 + e0.nx * 1.1, 11.5, e0.mid.z + e0.tz * sgn * 2.3 + e0.nz * 1.1, 0.08, 8.5, 0.08, e0.heading, Rgb{0.22, 0.22, 0.24}, metal);
    }
    return true;
  }
  if (key == "goldenGateTheatre") {  // market-west.ts:448
    TowerSpec s; s.height = 31;
    BaseSpec b; b.height = 8.5; b.face = tf(FaceKind::punched, "terracotta", Rgb{0.86, 0.8, 0.68}, Rgb{0.2, 0.2, 0.21}, 5, 0.26, NA, 8.5, true); s.base = b;
    s.tiers = {tier(26.5, tf(FaceKind::punched, "brick", Rgb{0.5, 0.36, 0.25}, Rgb{0.2, 0.21, 0.23}, 2.4, 0.5, NA, 3.6)),
               tier(1, tf(FaceKind::punched, "brick", Rgb{0.5, 0.36, 0.25}, Rgb{0.2, 0.21, 0.23}, 2.1, 0.45, NA, 4.5, true), TierCornice{0.9, 1.1, Rgb{0.84, 0.78, 0.66}})};
    s.roof = Rgb{0.45, 0.42, 0.4};
    specPlus(out, fit, s, [&](MeshBuilder& o, const Ring& ring, double H) {
      const Rgb cream{0.87, 0.82, 0.7};
      Edge corner;
      if (boxed(ring)) { const Edge f = frontOfBox(ring); corner = partOf(f, f.L - 8, f.L - 1.5); }
      else corner = edgeNear(ring, 6.1);
      const P2 c = at(corner, corner.L / 2, -4.2);
      prism(o, c.x, c.z, H - 2, H + 3.5, 4.6, 8, cream, terracotta);
      prism(o, c.x, c.z, H + 3.5, H + 4.3, 5.1, 8, cream, terracotta);
      prism(o, c.x, c.z, H + 4.3, H + 8.5, 3.8, 8, Rgb{0.84, 0.79, 0.68}, terracotta);
      for (int k = 0; k < 8; k++) {
        const double a = ((k + 0.5) / 8) * M_PI * 2;
        const double r = 3.8 * jsCos(M_PI / 8) + 0.03;
        prism(o, c.x + jsSin(a) * r, c.z + jsCos(a) * r, H + 5.6, H + 7.4, 0.55, 6, Rgb{0.25, 0.25, 0.26}, glassT);
      }
      domeMW(o, c.x, c.z, H + 8.5, 4, 2.6, Rgb{0.8, 0.76, 0.66}, 8, terracotta);
      prism(o, c.x, c.z, H + 11, H + 14, 0.14, 4, Rgb{0.6, 0.58, 0.5}, metal);
      const int i0 = corner.idx;
      std::vector<Edge> sides;
      if (boxed(ring) || i0 < 0) sides = {partOf(corner, -9, -2.5), partOf(corner, corner.L + 2.5, corner.L + 9)};
      else sides = {edgeOf(ring, (i0 + (int)ring.size() - 1) % (int)ring.size()), edgeOf(ring, (i0 + 1) % (int)ring.size())};
      const Rgb body{0.3, 0.29, 0.28};
      const Rgb lit{0.93, 0.88, 0.72};  // :480
      const double us[2][2] = {{-2.1, -0.2}, {corner.L + 0.2, corner.L + 2.1}};
      for (const auto& uu : us) {  // :482
        slab(o, corner, uu[0], uu[1], 0.1, 0.7, 9.5, H - 1, body, metal);  // :483
        const double um = (uu[0] + uu[1]) / 2;
        SignSpec ss; ss.type = "flat"; ss.text = "GOLDEN GATE"; ss.h = 1.05; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = lit; ss.vertical = true; ss.lit = "self";
        sign(o, ss, signPoint(corner.a.x + corner.tx * um + corner.nx * 0.72, (9.5 + H - 1) / 2, corner.a.z + corner.tz * um + corner.nz * 0.72, jsAtan2(corner.nx, corner.nz)));
      }
      MqOpt q; q.frame = Rgb{0.13, 0.13, 0.14}; q.board = Rgb{0.94, 0.95, 0.97};
      q.lines = {"GOLDEN GATE", "THEATRE"};
      marquee(o, corner, corner.L / 2, corner.L + 0.4, 4.4, 2.4, 2.6, q);
      q.lines = {"BROADWAY SF", "NOW PLAYING"};
      marquee(o, sides[0], sides[0].L - 4, 7.6, 4.4, 2.4, 2.6, q);
      q.lines = {"BROADWAY SF", "TICKETS"};
      marquee(o, sides[1], 4, 7.6, 4.4, 2.4, 2.6, q);
    });
    return true;
  }
  if (key == "hiberniaBank") {  // market-west.ts:502
    TowerSpec s; s.height = 14;
    BaseSpec b; b.height = 1.4; TowerFace bf; bf.kind = FaceKind::blank; bf.material = "granite"; bf.wall = Rgb{0.78, 0.77, 0.74}; b.face = bf; s.base = b;
    s.tiers = {tier(1, tf(FaceKind::fins, "granite", Rgb{0.9, 0.89, 0.86}, Rgb{0.3, 0.32, 0.33}, 4.6, 0.42, 0.45, 12.6), TierCornice{0.8, 1.4, std::nullopt})};
    s.roof = Rgb{0.55, 0.55, 0.55};
    Crown cr; cr.kind = "parapet"; cr.height = 1.3; cr.colour = Rgb{0.88, 0.87, 0.84}; s.crown = cr;
    specPlus(out, fit, s, [&](MeshBuilder& o, const Ring& ring, double H) {
      const Rgb stone{0.91, 0.9, 0.87}, copper{0.44, 0.63, 0.56};
      const double cu = tg("copper");
      P2 corner, toward;
      if (boxed(ring)) { const Edge f = frontOfBox(ring); corner = at(f, f.L - 9, 0); toward = P2{-f.nx, -f.nz}; }
      else { const RC rc = roundCorner(ring, 5); corner = rc.c; toward = rc.toward; }
      const double d = 7.5;
      const P2 c{corner.x + toward.x * d, corner.z + toward.z * d};
      const double face = jsAtan2(-toward.x, -toward.z);
      for (int k = 0; k < 4; k++) {
        const double a = face + (k - 1.5) * 0.36;
        const double r = d + 1.6;
        const double x = c.x + jsSin(a) * r;
        const double z = c.z + jsCos(a) * r;
        prism(o, x, z, 1.4, 2.3, 0.85, 8, stone, granite);
        prism(o, x, z, 2.3, 11.6, 0.6, 10, stone, granite, 0.52);
        prism(o, x, z, 11.6, 12.6, 0.62, 8, stone, granite, 0.85);
      }
      prism(o, c.x, c.z, 12.6, H + 1.3, d + 2.2, 16, stone, granite);
      const double R = 6.4;
      prism(o, c.x, c.z, H + 1.3, H + 6.5, R, 16, stone, granite);
      prism(o, c.x, c.z, H + 6.5, H + 7.3, R + 0.5, 16, stone, granite);
      for (int k = 0; k < 8; k++) {
        const double a = ((double)k / 8) * M_PI * 2;
        const double x = c.x + jsSin(a) * (R + 0.02);
        const double z = c.z + jsCos(a) * (R + 0.02);
        prism(o, x, z, H + 2.8, H + 5.4, 0.7, 4, Rgb{0.25, 0.27, 0.28}, glassT);
      }
      domeMW(o, c.x, c.z, H + 7.3, R, 6.2, copper);
      prism(o, c.x, c.z, H + 13.3, H + 15.5, 1.3, 8, copper, cu);
      domeMW(o, c.x, c.z, H + 15.5, 1.5, 1.2, copper, 8);
      prism(o, c.x, c.z, H + 16.5, H + 19.5, 0.08, 4, Rgb{0.5, 0.5, 0.5}, metal);
    });
    return true;
  }
  if (key == "hotelWhitcomb") {  // market-west.ts:555
    TowerSpec s; s.height = 37;
    BaseSpec b; b.height = 8.5; b.face = tf(FaceKind::fins, "terracotta", Rgb{0.9, 0.9, 0.88}, Rgb{0.22, 0.23, 0.25}, 5.2, 0.26, 0.4, 4.25); b.canopy = BaseSpec::Canopy{0.6, Rgb{0.72, 0.62, 0.42}}; s.base = b;
    s.tiers = {tier(32.5, tf(FaceKind::punched, "terracotta", Rgb{0.86, 0.87, 0.87}, Rgb{0.23, 0.25, 0.27}, 3.3, 0.55, NA, 3.4)),
               tier(1, tf(FaceKind::punched, "terracotta", Rgb{0.88, 0.88, 0.86}, Rgb{0.23, 0.25, 0.27}, 3.3, 0.55, NA, 4.5, true), TierCornice{1.4, 1.4, Rgb{0.82, 0.82, 0.8}})};
    s.roof = Rgb{0.5, 0.5, 0.5};
    specPlus(out, fit, s, [&](MeshBuilder& o, const Ring& ring, double H) {
      const Edge e = edgeNear(ring, 64.9);
      stripRoof(o, e, 3.5, e.L - 3.5, 14, H, 3.6, 1.8, Rgb{0.56, 0.62, 0.64}, metal);
      blade(o, e, e.L * 0.72, 9.5, 27, 1.3, 0.35, Rgb{0.42, 0.14, 0.18}, Rgb{0.92, 0.78, 0.5});
    });
    return true;
  }
  if (key == "vanNess100") {  // market-west.ts:576
    TowerSpec s; s.height = 122;
    BaseSpec b; b.height = 8; b.face = tf(FaceKind::fins, "metal", Rgb{0.88, 0.89, 0.9}, Rgb{0.2, 0.25, 0.28}, 7, 0.12, 0.6, 8); s.base = b;
    s.tiers = {tier(24, tf(FaceKind::curtain, nullptr, Rgb{0.8, 0.83, 0.84}, Rgb{0.2, 0.42, 0.5}, 1.6, NA, NA, 4)),
               tier(1, tf(FaceKind::curtain, nullptr, Rgb{0.85, 0.88, 0.89}, Rgb{0.18, 0.44, 0.54}, 1.5, NA, NA, 3.4))};
    s.roof = Rgb{0.5, 0.52, 0.53};
    Crown cr; cr.kind = "parapet"; cr.height = 2.5; cr.colour = Rgb{0.3, 0.45, 0.5}; s.crown = cr;
    specPlus(out, fit, s, [&](MeshBuilder& o, const Ring& ring, double H) {
      const Rgb white{0.9, 0.91, 0.92};
      for (const Edge& e : endWalls(ring, 20)) faceOn(o, e, 0.3, e.L - 0.3, 24, H - 3, tf(FaceKind::bands, "metal", white, Rgb{0.24, 0.42, 0.48}, NA, 0.3, NA, 3.4), 0.03);
      for (const Edge& e : longWalls(ring, 20)) {
        slab(o, e, e.L * 0.72, e.L * 0.72 + 3.2, 0, 0.35, 26, H - 6, white, metal);
        slab(o, e, 0, e.L, 0, 0.4, H + 5, H + 6.2, white, metal);
        slab(o, e, 0, 0.9, 0, 0.4, H - 1, H + 6.2, white, metal);
        slab(o, e, e.L - 0.9, e.L, 0, 0.4, H - 1, H + 6.2, white, metal);
      }
    });
    return true;
  }
  if (key == "market1455") {  // market-west.ts:621
    const Ring ring = towerRing(fit);
    const double H = (fit.height > 70 && fit.height < 140) ? fit.height : 100;
    const Rgb cream{0.86, 0.84, 0.78};
    TowerSpec s; s.height = H;
    TowerFace bl; bl.kind = FaceKind::blank; bl.material = "concrete"; bl.wall = cream;
    s.tiers = {tier(1, bl, TierCornice{0.3, 0.5, std::nullopt})};
    s.roof = Rgb{0.55, 0.55, 0.55}; s.penthouse = 2;
    raise(out, ring, H, s);
    for (size_t i = 0; i < ring.size(); i++) {
      const Edge e = edgeOf(ring, (int)i);
      if (e.L < 22) continue;
      faceOn(out, e, 1.5, e.L - 1.5, 14, H - 9, tf(FaceKind::punched, "concrete", cream, Rgb{0.18, 0.2, 0.23}, e.L / 3.2, 0.14, NA, 4.4));
      faceOn(out, e, 1.5, e.L - 1.5, H - 9, H - 1, tf(FaceKind::punched, "concrete", cream, Rgb{0.28, 0.28, 0.28}, e.L / 3.2, 0.14, NA, 4));
      faceOn(out, e, 1.5, e.L - 1.5, 0, 14, tf(FaceKind::fins, "concrete", cream, Rgb{0.2, 0.22, 0.24}, 6, 0.2, 0.4, 4.6));
    }
    return true;
  }
  if (key == "market1145") {  // market-west.ts:655
    const Ring ring = towerRing(fit);
    const Rgb white{0.9, 0.89, 0.86};
    const double H = 42;
    TowerSpec s; s.height = H;
    BaseSpec b; b.height = 6; b.face = tf(FaceKind::curtain, "granite", Rgb{0.2, 0.2, 0.2}, Rgb{0.26, 0.3, 0.32}, 2.6, NA, NA, 6); s.base = b;
    TowerFace bl; bl.kind = FaceKind::blank; bl.material = "terracotta"; bl.wall = white;
    s.tiers = {tier(0.98, tf(FaceKind::fins, "terracotta", white, Rgb{0.46, 0.53, 0.55}, 6.4, 0.34, 0.5, 3.9)), tier(1, bl, TierCornice{0.5, 0.6, std::nullopt})};
    s.roof = Rgb{0.55, 0.55, 0.54};
    raise(out, ring, H, s);
    faceBand(out, nudge(ring, 0.03), 6, H * 0.98, tf(FaceKind::fins, "terracotta", white, Rgb{0.46, 0.53, 0.55}, 2.1, 0.12, 0.14, 3.9));
    Ring r = ring;
    double y = H;
    for (double step : {3.4, 3.4, 3.4}) {
      faceBand(out, r, y, y + step, tf(FaceKind::curtain, "metal", Rgb{0.8, 0.82, 0.83}, Rgb{0.5, 0.58, 0.6}, 1.8, NA, NA, step));
      capPolygon(out, r, y + step, Rgb{0.6, 0.6, 0.6}, metal);
      y += step;
      r = insetRing(r, 3);
    }
    return true;
  }
  return false;
}

}  // namespace sf_market_west_extra_ts
}  // namespace geo
