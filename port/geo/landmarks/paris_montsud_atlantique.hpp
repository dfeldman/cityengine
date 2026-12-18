// landmarks/paris/montsud/atlantique.ts — the ring round the Jardin Atlantique and Bofill's Place de Catalogne, line-by-line.
// `// atlantique.ts:N` tags. Public: geo::montsud_atlantique; file-local helpers are static members of montsud_atlantique_ts::A
// (a class scope stops ADL finding geo::offsetRing/colonnade). Side channels omitted: signText (signs) and logPassage (window.__passages).
#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <vector>
#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "paris_batch11_buildings.hpp"
#include "signage.hpp"

namespace geo {
namespace montsud_atlantique_ts {

inline constexpr double kPi = 3.141592653589793;
inline constexpr double INF = std::numeric_limits<double>::infinity();

// atlantique.ts:49
struct Strip { P2 a, u, v; double len, w, h; bool capped = false; };
// atlantique.ts:217
struct Passage { double bearing, along, w, h; std::optional<double> maxDepth; };
struct Corner { double bearing, size, up; };
struct Twin {
  double height, base, floor, solid, recess, colR, colPitch;
  std::vector<double> steps;
  std::string wall, glass, granite, block, shop, roof;
  std::optional<Corner> corner;
  std::optional<Passage> passage;
};
// atlantique.ts:222
inline Twin TWIN_E() {
  return {38, 5.2, 3.25, 0.5, 2.6, 0.55, 7.5, {2.5, 2.5}, "#b4b7b6", "#4a78a6", "#8a3a32", "#d9d5cc", "#2c3238", "#8b8c8a", std::nullopt, Passage{235, 0.5, 4.5, 11.7, 24}};
}
// atlantique.ts:225
inline Twin TWIN_W() {
  Twin t = TWIN_E();
  t.height = 37; t.passage = Passage{55, 0.5, 4.5, 11.7, std::nullopt}; t.corner = Corner{200, 18, 3.3};
  return t;
}
// atlantique.ts:275
struct SncfK { double height = 58, foot = 4.5, recessTop = 12.5, recess = 2.4, pierPitch = 8.4, pierR = 0.7, floor = 3.2, solid = 0.42;
  const char *stone = "#d8d2c4", *concrete = "#7c8084", *glass = "#3f78b8", *band = "#b9bec2", *roof = "#86888a", *red = "#d0202a";
  double signH = 3.2, signBearing = 135; };
// atlantique.ts:299
struct MercureK { double height = 27, foot = 4.4, recess = 2.2, pierPitch = 6, pierR = 0.45, band = 2.4, finPitch = 2.4, finSolid = 0.3, floor = 3.1;
  const char *white = "#eeeeea", *glass = "#5d7590", *dark = "#2a2e33", *roof = "#8d8e8c";
  double signH = 1.5, signBearing = 225; };
// atlantique.ts:317
struct AmundiK { double len = 30, bearing = 225, height = 60, foot = 7;
  const char *stone = "#ddd6c8", *glass = "#4f8086", *glassMid = "#6f9aa0";
  double floor = 3.3, boxes = 3, boxH = 6.6, boxOut = 1.6, boxFrom = 0.72, signH = 2.6;
  const char* roof = "#8a8a86"; };
// atlantique.ts:367
inline constexpr double PLACE_CATALOGNE[2] = {-980, -2588};
// atlantique.ts:368
struct Portal { double bearing, w; bool hasPlace; };
struct Bofill {
  double height, base, attic, atticBack, floor, pitch, solid, colPitch, colR, cornice;
  std::string stone, glass, roof;
  bool glazed;
  std::optional<Portal> portal;
};
// atlantique.ts:371
inline Bofill BOFILL() { return {24, 3.6, 3.4, 1.6, 2.95, 2.2, 0.45, 6.4, 0.62, 0.9, "#e2d7bf", "#3c4651", "#8e8a82", false, Portal{78, 7, true}}; }
// atlantique.ts:373
inline Bofill BOFILL_SOUTH() { Bofill b = BOFILL(); b.portal = Portal{11, 7, true}; return b; }
// atlantique.ts:374
inline Bofill BOFILL_GLAZED() { Bofill b = BOFILL(); b.solid = 0.22; b.pitch = 3.2; b.glass = "#46607a"; b.glazed = true; b.portal = std::nullopt; return b; }

struct Outer { Ring outer; std::vector<Ring> holes; };
struct St { double s, t; };
struct BlockOpt { double h; Rgb c; };

struct A {
  // atlantique.ts:50 the strip through the mass, set for the length of one build
  static inline std::optional<Strip> CUT;

  // atlantique.ts:25
  static double area(const Ring& r) {
    double a = 0;
    for (size_t i = 0; i < r.size(); i++) { const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()]; a = a + (p.x * q.z - q.x * p.z); }
    return a / 2;
  }
  // atlantique.ts:26
  static Ring ccw(const Ring& r) { return area(r) >= 0 ? r : Ring(r.rbegin(), r.rend()); }
  // atlantique.ts:39
  static P2 norm(double x, double z) { const double l = jsOr1(jsHypot({x, z})); return {x / l, z / l}; }
  // atlantique.ts:28 A true mitred offset (d > 0 inward for an anticlockwise ring)
  static Ring offsetRing(const Ring& r, double d) {
    Ring o;
    const int n = (int)r.size();
    for (int i = 0; i < n; i++) {
      const P2& p = r[i];
      const P2& a = r[(i - 1 + n) % n];
      const P2& b = r[(i + 1) % n];
      const P2 n1 = norm(-(p.z - a.z), p.x - a.x), n2 = norm(-(b.z - p.z), b.x - p.x);
      double mx = n1.x + n2.x, mz = n1.z + n2.z;
      const double ml = jsOr1(jsHypot({mx, mz}));
      mx /= ml; mz /= ml;
      const double cs = std::max(0.35, mx * n1.x + mz * n1.z);
      o.push_back({p.x + (mx * d) / cs, p.z + (mz * d) / cs});
    }
    return o;
  }
  // atlantique.ts:41 The rings to draw: the outline anticlockwise, courts clockwise
  static Outer rings(const Fit& fit) {
    Outer r;
    r.outer = towerRing(fit);
    if (fit.holes) for (const Ring& h : *fit.holes) {
      if (!(h.size() >= 3 && std::abs(area(h)) > 40)) continue;
      Fit f2 = fit;
      f2.ring = h;
      const Ring c = ccw(towerRing(f2));
      r.holes.push_back(Ring(c.rbegin(), c.rend()));
    }
    return r;
  }
  // atlantique.ts:51
  static St st(const Strip& S, const P2& p) { return {(p.x - S.a.x) * S.u.x + (p.z - S.a.z) * S.u.z, (p.x - S.a.x) * S.v.x + (p.z - S.a.z) * S.v.z}; }
  // atlantique.ts:52
  static bool inStrip(const Strip& S, const P2& p, double pad = 0) { const St q = st(S, p); return std::abs(q.t) < S.w + pad && q.s > -3 && q.s < S.len + 3; }
  // atlantique.ts:54 The strip from edge i's point at `along`, straight in to the first wall it meets
  static Strip stripFrom(const Ring& r, const std::vector<Ring>& hs, int i, double along, double w, double h, double maxDepth = INF) {
    const P2 A_ = r[i], B = r[(i + 1) % r.size()];
    const double L = jsHypot({B.x - A_.x, B.z - A_.z}), tx = (B.x - A_.x) / L, tz = (B.z - A_.z) / L;
    const P2 a = {A_.x + tx * L * along, A_.z + tz * L * along}, u = {-tz, tx};
    double len = INF;
    std::vector<const Ring*> all{&r};
    for (const Ring& x : hs) all.push_back(&x);
    for (const Ring* Rp : all) for (size_t k = 0; k < Rp->size(); k++) {
      const P2 p = (*Rp)[k], q = (*Rp)[(k + 1) % Rp->size()];
      const double ex = q.x - p.x, ez = q.z - p.z;
      const double den = u.x * ez - u.z * ex;
      if (std::abs(den) < 1e-9) continue;
      const double s = ((p.x - a.x) * ez - (p.z - a.z) * ex) / den, e = ((p.x - a.x) * u.z - (p.z - a.z) * u.x) / den;
      if (s > 1 && e >= 0 && e <= 1) len = std::min(len, s);
    }
    len = std::isfinite(len) ? len : 20;
    return {a, u, {u.z, -u.x}, std::min(len, maxDepth), w, h, len > maxDepth};
  }
  // atlantique.ts:70 Ray hits (distance along d from o) on every edge of the rings.
  static std::vector<double> hits(const P2& o, const P2& d, const std::vector<const Ring*>& rs) {
    std::vector<double> out;
    for (const Ring* Rp : rs) for (size_t k = 0; k < Rp->size(); k++) {
      const P2 p = (*Rp)[k], q = (*Rp)[(k + 1) % Rp->size()];
      const double ex = q.x - p.x, ez = q.z - p.z;
      const double den = d.x * ez - d.z * ex;
      if (std::abs(den) < 1e-9) continue;
      const double s = ((p.x - o.x) * ez - (p.z - o.z) * ex) / den, e = ((p.x - o.x) * d.z - (p.z - o.z) * d.x) / den;
      if (s > 0 && e >= 0 && e <= 1) out.push_back(s);
    }
    std::sort(out.begin(), out.end());
    return out;
  }
  // atlantique.ts:85 The strip aimed from a world point at the footprint's centroid.
  static std::optional<Strip> stripAim(const Fit& fit, const Ring& r, const std::vector<Ring>& hs, double wx, double wz, double w, double h, double maxDepth = INF) {
    if (!fit.toLocal) return std::nullopt;
    const P2 o = fit.toLocal(wx, wz);
    P2 c = {0, 0};
    for (const P2& p : r) c = {c.x + p.x / r.size(), c.z + p.z / r.size()};
    const P2 d = norm(c.x - o.x, c.z - o.z);
    std::vector<const Ring*> all{&r};
    for (const Ring& x : hs) all.push_back(&x);
    const std::vector<double> t = hits(o, d, all);
    if (t.size() < 2) return std::nullopt;
    const P2 a = {o.x + d.x * t[0], o.z + d.z * t[0]};
    const double len = t[1] - t[0];
    return Strip{a, d, {d.z, -d.x}, std::min(len, maxDepth), w, h, len > maxDepth};
  }
  // atlantique.ts:96 The ring with points added where it crosses the strip's sides, and which of its edges lie inside the strip.
  static void splitRing(const Ring& r, const Strip& S, Ring& ring, std::vector<bool>& gap) {
    for (size_t i = 0; i < r.size(); i++) {
      const P2 p = r[i], q = r[(i + 1) % r.size()];
      const double tp = st(S, p).t, tq = st(S, q).t;
      ring.push_back(p);
      std::vector<double> ts;
      for (double T : {-S.w, S.w}) { const double k = (T - tp) / (tq - tp); if (k > 1e-4 && k < 1 - 1e-4) ts.push_back(k); }
      std::sort(ts.begin(), ts.end());
      for (double k : ts) ring.push_back({p.x + (q.x - p.x) * k, p.z + (q.z - p.z) * k});
    }
    for (size_t i = 0; i < ring.size(); i++) {
      const P2& p = ring[i]; const P2& q = ring[(i + 1) % ring.size()];
      gap.push_back(inStrip(S, {(p.x + q.x) / 2, (p.z + q.z) / 2}));
    }
  }
  // atlantique.ts:108 faceBand, with the strip's walls left open below its height.
  static void band(MeshBuilder& out, const Ring& r, double y0, double y1, const TowerFace& f) {
    if (!CUT || y0 >= CUT->h) { faceBand(out, r, y0, y1, f); return; }
    Ring ring;
    std::vector<bool> gap;
    splitRing(r, *CUT, ring, gap);
    std::vector<int> solid, open;
    for (size_t i = 0; i < ring.size(); i++) { if (!gap[i]) solid.push_back((int)i); }
    for (size_t i = 0; i < ring.size(); i++) { if (gap[i]) open.push_back((int)i); }
    if (!solid.empty()) faceBand(out, ring, y0, y1, f, &solid);
    if (!open.empty() && y1 > CUT->h) faceBand(out, ring, CUT->h, y1, f, &open);
  }
  // atlantique.ts:131 The passage itself: its two cheeks and the soffit over it. (logPassage, a window.__passages log, is not modelled.)
  static void passage(MeshBuilder& out, const Strip& S, const TowerFace& f, const Rgb& soffit) {
    auto P = [&](double s, double t) -> P2 { return {S.a.x + S.u.x * s + S.v.x * t, S.a.z + S.u.z * s + S.v.z * t}; };
    faceBand(out, {P(-0.3, -S.w), P(S.len + 0.3, -S.w)}, 0, S.h, f);
    faceBand(out, {P(S.len + 0.3, S.w), P(-0.3, S.w)}, 0, S.h, f);
    capPolygonWithHoles(out, {ccw({P(-0.3, -S.w), P(S.len + 0.3, -S.w), P(S.len + 0.3, S.w), P(-0.3, S.w)})}, S.h, soffit, 0);
    if (S.capped) faceBand(out, {P(S.len, S.w), P(S.len, -S.w)}, 0, S.h, f);
  }
  // atlantique.ts:139 Sutherland-Hodgman against one side of the strip
  static Ring clipSide(const Ring& r, const Strip& S, int side) {
    auto keep = [&](const P2& p) { return side * st(S, p).t >= S.w; };
    Ring o;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 a = r[i], b = r[(i + 1) % r.size()];
      if (keep(a)) o.push_back(a);
      if (keep(a) != keep(b)) { const double ta = st(S, a).t, tb = st(S, b).t, k = (side * S.w - ta) / (tb - ta); o.push_back({a.x + (b.x - a.x) * k, a.z + (b.z - a.z) * k}); }
    }
    return o;
  }
  // atlantique.ts:150 Every wall of outer + courts between y0 and y1, the outer drawn in by `inset` (courts out by it).
  static void walls(MeshBuilder& out, const Ring& o, const std::vector<Ring>& hs, double y0, double y1, const TowerFace& f, double inset = 0) {
    band(out, inset != 0 ? offsetRing(o, inset) : o, y0, y1, f);
    for (const Ring& h : hs) band(out, inset != 0 ? offsetRing(h, inset) : h, y0, y1, f);
  }
  // atlantique.ts:154
  static void cap0(MeshBuilder& out, const Ring& o, const std::vector<Ring>& hs, double y, const Rgb& c) {
    std::vector<Ring> rs{o};
    for (const Ring& h : hs) rs.push_back(Ring(h.rbegin(), h.rend()));
    capPolygonWithHoles(out, rs, y, c, 0);
  }
  // atlantique.ts:157 A roof or soffit; below the passage's head it is two pieces, one each side of it.
  static void cap(MeshBuilder& out, const Ring& o, const std::vector<Ring>& hs, double y, const Rgb& c) {
    if (!CUT || y >= CUT->h) { cap0(out, o, hs, y, c); return; }
    for (int side : {1, -1}) {
      const Ring r = clipSide(o, *CUT, side);
      if (r.size() >= 3 && std::abs(area(r)) > 1) {
        std::vector<Ring> kept;
        for (const Ring& h : hs) {
          bool every = true;
          for (const P2& p : h) if (!(side * st(*CUT, p).t >= CUT->w)) { every = false; break; }
          if (every) kept.push_back(h);
        }
        cap0(out, ccw(r), kept, y, c);
      }
    }
  }
  // atlantique.ts:165 A ledge `d` proud, `h` deep, its top at y.
  static void ledge(MeshBuilder& out, const Ring& o, const std::vector<Ring>& hs, double y, double d, double h, const Rgb& c) {
    const Ring O = offsetRing(o, -d);
    std::vector<Ring> H;
    for (const Ring& r : hs) H.push_back(offsetRing(r, -d));
    TowerFace bf; bf.kind = FaceKind::blank; bf.wall = c;
    walls(out, O, H, y - h, y, bf);
    cap(out, O, H, y, c); cap(out, O, H, y - h, c);
  }
  // atlantique.ts:171 Round (or square, sides 4) columns under the outline's edges, `pitch` apart, set `back` in from the face.
  static void colonnade(MeshBuilder& out, const Ring& r, double y0, double y1, double rad, double pitch, const Rgb& c, int sides = 12, double back = 0, const std::optional<BlockOpt>& block = std::nullopt) {
    for (size_t i = 0; i < r.size(); i++) {
      const P2 a = r[i], b = r[(i + 1) % r.size()];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < pitch * 0.6) continue;
      const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
      const double n = std::max(1.0, jsRound(L / pitch));
      for (int k = 0; k < n; k++) {
        const double u = (k + 0.5) * (L / n);
        const double x = a.x + tx * u - tz * (rad + back), z = a.z + tz * u + tx * (rad + back);
        if (CUT && y0 < CUT->h && inStrip(*CUT, {x, z}, rad + 0.3)) continue;
        prism(out, x, z, y0, y1, rad, sides, c, FIXED, rad, true, sides == 4 ? jsAtan2(tx, tz) + kPi / 4 : 0);
        if (block) box(out, x, y1 - block->h / 2, z, rad * 1.25, block->h / 2, rad * 1.25, block->c);
      }
    }
  }
  // atlantique.ts:188 The edge whose outward normal best faces world bearing `deg`, weighted to long edges.
  static int edgeToward(const Fit& fit, const Ring& r, double deg) {
    const double b = (deg * kPi) / 180;
    double dx = jsSin(b), dz = jsCos(b);
    if (fit.toLocal) {
      const P2 o = fit.toLocal(0, 0), p = fit.toLocal(dx, dz);
      dx = p.x - o.x; dz = p.z - o.z;
    }
    int best = 0;
    double score = -INF;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 a = r[i], c = r[(i + 1) % r.size()];
      const double L = jsHypot({c.x - a.x, c.z - a.z});
      const double s = (((c.z - a.z) / L) * dx - ((c.x - a.x) / L) * dz) * std::min(1.0, L / 12);
      if (s > score) { score = s; best = (int)i; }
    }
    return best;
  }
  // atlantique.ts:205 A sign centred on edge i. signText is the MeshBuilder.signs side channel: no geometry here.
  static void signOn(MeshBuilder& out, const Ring& r, int i, const char* text, double y, double h, const Rgb& c, double proud = 0.15) {
    const P2 a = r[(size_t)i], b = r[(size_t)(i + 1) % r.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z}), tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    const double mx = (a.x + b.x) / 2 + tz * proud, mz = (a.z + b.z) / 2 - tx * proud;
    SignTextOpts o; o.heading = jsAtan2(tz, -tx); o.lit = true;
    signText(out, text, mx, y, mz, h, c, o);
  }
  // atlantique.ts:212
  static TowerFace face(FaceKind kind, const char* wall, const char* glass, double floor, double pitch, double solid, const char* material, double depth = 0.25, bool continuous = false) {
    TowerFace f;
    f.kind = kind; f.wall = hex(wall); f.glass = hex(glass); f.floor = floor; f.pitch = pitch; f.solid = solid; f.depth = depth; f.material = material; f.continuous = continuous;
    return f;
  }
  // atlantique.ts:214
  static double H(const Fit& fit, double d) { return fit.height > 0.6 * d && fit.height < 1.6 * d ? fit.height : d; }

  // atlantique.ts:226 twin
  static void twin(const Twin& P, MeshBuilder& out, const Fit& fit) {
    const double h = H(fit, P.height);
    const Outer rg = rings(fit);
    const Ring& outer = rg.outer;
    const std::vector<Ring>& holes = rg.holes;
    const TowerFace bands = face(FaceKind::bands, P.wall.c_str(), P.glass.c_str(), P.floor, 3, P.solid, "panel");
    if (P.passage) {  // atlantique.ts:230
      CUT = stripFrom(outer, holes, edgeToward(fit, outer, P.passage->bearing), P.passage->along, P.passage->w, P.passage->h, P.passage->maxDepth ? *P.passage->maxDepth : INF);
      passage(out, *CUT, face(FaceKind::curtain, P.shop.c_str(), "#33414c", P.base, 2.4, 0.15, "metal"), hex(P.wall));  // atlantique.ts:232
      for (double s : {0.9, CUT->len - 0.9}) for (double t : {-1.0, 1.0}) {  // atlantique.ts:234
        const double x = CUT->a.x + CUT->u.x * s + CUT->v.x * t * (CUT->w - 0.9), z = CUT->a.z + CUT->u.z * s + CUT->v.z * t * (CUT->w - 0.9);
        prism(out, x, z, 0, CUT->h, P.colR, 14, hex(P.granite));
        box(out, x, CUT->h - 0.45, z, P.colR * 1.25, 0.45, P.colR * 1.25, hex(P.block));
      }
    }
    walls(out, outer, {}, 0, P.base, face(FaceKind::curtain, P.shop.c_str(), "#33414c", P.base, 2.4, 0.15, "metal"), P.recess);  // atlantique.ts:240
    for (const Ring& r : holes) band(out, r, 0, P.base, bands);  // atlantique.ts:241
    colonnade(out, outer, 0, P.base, P.colR, P.colPitch, hex(P.granite), 14, 0.15, BlockOpt{0.9, hex(P.block)});  // atlantique.ts:242
    cap(out, outer, holes, P.base, hex(P.wall));  // atlantique.ts:243
    double y = P.base;
    Ring ring = outer;
    const double top = h - P.steps.size() * P.floor;  // atlantique.ts:245
    walls(out, ring, holes, y, top, bands);
    y = top;
    for (double s : P.steps) {  // atlantique.ts:248
      cap(out, ring, holes, y, hex(P.roof));
      ring = offsetRing(ring, s);
      walls(out, ring, {}, y, y + P.floor, bands);
      y += P.floor;
    }
    cap(out, ring, holes, y, hex(P.roof));  // atlantique.ts:254
    if (P.corner) {  // atlantique.ts:255
      const double b = (P.corner->bearing * kPi) / 180;
      double dx = jsSin(b), dz = jsCos(b);
      if (fit.toLocal) { const P2 o = fit.toLocal(0, 0), p = fit.toLocal(dx, dz); dx = p.x - o.x; dz = p.z - o.z; }
      P2 v = outer[0];
      for (const P2& p : outer) if (p.x * dx + p.z * dz > v.x * dx + v.z * dz) v = p;
      const double s = P.corner->size / 2, cx = v.x - dx * s * 1.05, cz = v.z - dz * s * 1.05;
      const double t = jsAtan2(dz, dx);
      Ring sq;
      for (const std::array<double, 2>& uw : {std::array<double, 2>{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) {
        const double u = uw[0], w = uw[1];
        sq.push_back({cx + (u * jsCos(t) - w * jsSin(t)) * s, cz + (u * jsSin(t) + w * jsCos(t)) * s});
      }
      faceBand(out, ccw(sq), top - P.floor, h + P.corner->up, bands);
      capPolygonWithHoles(out, {ccw(sq)}, h + P.corner->up, hex(P.roof), 0);
    }
    CUT = std::nullopt;
  }

  // atlantique.ts:277 sncf
  static void sncf(bool sign, MeshBuilder& out, const Fit& fit) {
    const SncfK S;
    const double h = H(fit, sign ? S.height : 34);
    const Outer rg = rings(fit);
    const Ring& outer = rg.outer;
    const std::vector<Ring>& holes = rg.holes;
    const TowerFace blue = face(FaceKind::bands, S.band, S.glass, S.floor, 3, S.solid, "metal");
    walls(out, outer, {}, 0, S.foot, face(FaceKind::punched, S.stone, "#3a4048", S.foot, 4.2, 0.35, "ashlar"), S.recess);  // atlantique.ts:281
    walls(out, outer, {}, S.foot, S.recessTop, face(FaceKind::bands, S.concrete, "#2e3338", S.floor, 3, 0.55, "concrete"), S.recess);
    colonnade(out, outer, 0, S.recessTop, S.pierR, S.pierPitch, hex(S.concrete), 4, 0.1);
    for (const Ring& r : holes) faceBand(out, r, 0, h, blue);  // atlantique.ts:284
    cap(out, outer, holes, S.recessTop, hex(S.concrete));
    walls(out, outer, {}, S.recessTop, h, blue);
    ledge(out, outer, {}, h + 0.9, 0.05, 0.9, hex(S.band));
    cap(out, outer, holes, h, hex(S.roof));
    if (sign) {  // atlantique.ts:289 three SNCF signs: signText side channel, not modelled
      signOn(out, outer, edgeToward(fit, outer, S.signBearing), "SNCF", h - 2.2, S.signH, hex(S.red));
      signOn(out, outer, edgeToward(fit, outer, S.signBearing - 180), "SNCF", h - 2.2, S.signH, hex(S.red));
      signOn(out, outer, edgeToward(fit, outer, S.signBearing), "SNCF", S.foot - 1.2, 0.9, hex(S.red), 2.6);
    }
  }

  // atlantique.ts:301 mercureDrum
  static void mercureDrum(MeshBuilder& out, const Fit& fit) {
    const MercureK M;
    const double h = H(fit, M.height);
    const Outer rg = rings(fit);
    const Ring& outer = rg.outer;
    const std::vector<Ring>& holes = rg.holes;
    walls(out, outer, {}, 0, M.foot, face(FaceKind::curtain, M.dark, "#28323b", M.foot, 2, 0.12, "metal"), M.recess);  // atlantique.ts:304
    colonnade(out, outer, 0, M.foot, M.pierR, M.pierPitch, hex(M.dark), 10, 0.1);
    cap(out, outer, holes, M.foot, hex(M.white));
    const double y1 = M.foot + M.band;
    TowerFace blank; blank.kind = FaceKind::blank; blank.wall = hex(M.white); blank.material = "stucco";
    walls(out, outer, holes, M.foot, y1, blank);  // atlantique.ts:308
    walls(out, outer, holes, y1, h - 1.2, face(FaceKind::fins, M.white, M.glass, M.floor, M.finPitch, M.finSolid, "concrete", 0.45, true));
    walls(out, outer, holes, h - 1.2, h, blank);
    cap(out, outer, holes, h, hex(M.roof));
    signOn(out, outer, edgeToward(fit, outer, M.signBearing), "MERCURE", M.foot + M.band / 2, M.signH, hex("#1d2a44"), 0.06);  // atlantique.ts:312 signs not modelled
    signOn(out, outer, edgeToward(fit, outer, M.signBearing - 90), "MERCURE", M.foot + M.band / 2, M.signH, hex("#1d2a44"), 0.06);
  }

  // atlantique.ts:320 Sutherland-Hodgman: the part of a ring with s*x beyond c.
  static Ring clipX(const Ring& r, double c, int s) {
    auto inside = [&](const P2& p) { return s * p.x >= s * c; };
    Ring o;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 a = r[i], b = r[(i + 1) % r.size()];
      if (inside(a)) o.push_back(a);
      if (inside(a) != inside(b)) { const double t = (c - a.x) / (b.x - a.x); o.push_back({c, a.z + (b.z - a.z) * t}); }
    }
    return o;
  }
  // atlantique.ts:330 amundiVaugirard
  static void amundiVaugirard(MeshBuilder& out, const Fit& fit) {
    const AmundiK AM;
    const Ring ring = towerRing(fit);
    const double b = (AM.bearing * kPi) / 180;
    double dx = jsSin(b);
    if (fit.toLocal) { const P2 o = fit.toLocal(0, 0), p = fit.toLocal(jsSin(b), jsCos(b)); dx = p.x - o.x; }
    const int s = dx < 0 ? -1 : 1;
    double end = s > 0 ? -INF : INF;
    for (const P2& p : ring) end = s > 0 ? std::max(end, p.x) : std::min(end, p.x);
    const double cut = end - s * AM.len;
    Fit f2 = fit;
    f2.ring = clipX(ring, cut, -s);
    batch11_buildings::vaugirardSlab(out, f2);  // atlantique.ts:339
    const Ring am = ccw(clipX(ring, cut, s));
    if (am.size() < 3) return;
    const double h = std::max(fit.height, AM.height);
    const TowerFace frame = face(FaceKind::fins, AM.stone, AM.glass, AM.floor, 3.6, 0.22, "ashlar", 0.4);
    faceBand(out, am, 0, AM.foot, face(FaceKind::curtain, AM.stone, "#3d4c52", AM.foot, 3.6, 0.3, "ashlar"));  // atlantique.ts:343
    faceBand(out, am, AM.foot, h * 0.45, frame);
    faceBand(out, am, h * 0.45, h * AM.boxFrom, face(FaceKind::curtain, AM.stone, AM.glassMid, AM.floor, 1.8, 0.12, "glass"));
    faceBand(out, am, h * AM.boxFrom, h, frame);
    capPolygonWithHoles(out, {am}, h, hex(AM.roof), 0);
    const int i = edgeToward(fit, am, AM.bearing);  // atlantique.ts:349
    const P2 a = am[i], c = am[(i + 1) % am.size()];
    const double L = jsHypot({c.x - a.x, c.z - a.z}), tx = (c.x - a.x) / L, tz = (c.z - a.z) / L;
    for (int k = 0; k < AM.boxes; k++) {
      const double y0 = h * AM.boxFrom + k * AM.boxH, out1 = AM.boxOut * (k + 1);
      const double u0 = L * (0.15 + 0.12 * k), u1 = L * (0.75 + 0.05 * k);
      Ring sq;
      for (const std::array<double, 2>& uw : {std::array<double, 2>{u0, 0}, {u1, 0}, {u1, out1}, {u0, out1}}) {
        const double u = uw[0], w = uw[1];
        sq.push_back({a.x + tx * u + tz * w, a.z + tz * u - tx * w});
      }
      faceBand(out, ccw(sq), y0, std::min(h, y0 + AM.boxH - 0.4), face(FaceKind::curtain, "#c9d2d2", AM.glass, AM.floor, 1.6, 0.1, "glass"));  // atlantique.ts:356
      capPolygonWithHoles(out, {ccw(sq)}, std::min(h, y0 + AM.boxH - 0.4), hex("#c9d2d2"), 0);
      capPolygonWithHoles(out, {ccw(sq)}, y0, hex("#c9d2d2"), 0);
    }
    signOn(out, am, i, "Amundi", h - 1.8, AM.signH, hex("#f4f4f2"), 0.2);  // atlantique.ts:362 sign not modelled
  }

  // atlantique.ts:375 bofill
  static void bofill(const Bofill& P, MeshBuilder& out, const Fit& fit) {
    const double h = H(fit, P.height);
    const Outer rg = rings(fit);
    const Ring& outer = rg.outer;
    const std::vector<Ring>& holes = rg.holes;
    const Rgb stone = hex(P.stone);
    const double top = h - P.attic;
    if (P.portal) {  // atlantique.ts:380
      std::optional<Strip> aimed;
      if (P.portal->hasPlace) aimed = stripAim(fit, outer, holes, PLACE_CATALOGNE[0], PLACE_CATALOGNE[1], P.portal->w / 2, top - P.cornice);
      CUT = aimed ? *aimed : stripFrom(outer, holes, edgeToward(fit, outer, P.portal->bearing), 0.5, P.portal->w / 2, top - P.cornice);
      passage(out, *CUT, face(FaceKind::punched, P.stone.c_str(), P.glass.c_str(), P.floor, P.pitch, 0.7, "ashlar"), shade(stone, 0.9));  // atlantique.ts:385
      for (double s : {1.2, CUT->len - 1.2}) for (double t : {-1.0 / 3, 1.0 / 3}) {  // atlantique.ts:387
        prism(out, CUT->a.x + CUT->u.x * s + CUT->v.x * t * CUT->w * 2, CUT->a.z + CUT->u.z * s + CUT->v.z * t * CUT->w * 2, 0, CUT->h, P.colR, 14, shade(stone, 1.04));
      }
      for (double s : {0.0, CUT->len}) {  // atlantique.ts:390
        const P2 P0 = {CUT->a.x + CUT->u.x * s, CUT->a.z + CUT->u.z * s};
        box(out, P0.x, CUT->h - 0.5, P0.z, std::abs(CUT->v.x) * CUT->w + std::abs(CUT->u.x) * 0.5 + 0.1, 0.5, std::abs(CUT->v.z) * CUT->w + std::abs(CUT->u.z) * 0.5 + 0.1, shade(stone, 0.95));
      }
    }
    walls(out, outer, holes, 0, P.base, face(FaceKind::punched, P.stone.c_str(), "#2c3036", P.base, P.colPitch / 2, 0.45, "ashlar"));  // atlantique.ts:395
    ledge(out, outer, holes, P.base + 0.4, 0.25, 0.4, shade(stone, 0.95));
    walls(out, outer, holes, P.base, top, P.glazed
      ? face(FaceKind::curtain, P.stone.c_str(), P.glass.c_str(), P.floor, P.pitch, P.solid, "ashlar")
      : face(FaceKind::punched, P.stone.c_str(), P.glass.c_str(), P.floor, P.pitch, P.solid, "ashlar"));  // atlantique.ts:397
    std::vector<const Ring*> all{&outer};
    for (const Ring& x : holes) all.push_back(&x);
    for (const Ring* r : all) colonnade(out, *r, P.base + 0.4, top - P.cornice, P.colR, P.colPitch, shade(stone, 1.04), P.glazed ? 4 : 14, -P.colR * 0.45, BlockOpt{0.7, stone});  // atlantique.ts:401
    ledge(out, outer, holes, top, P.cornice, P.cornice, shade(stone, 0.92));  // atlantique.ts:402
    cap(out, outer, holes, top, hex(P.roof));
    const Ring ao = offsetRing(outer, P.atticBack);  // atlantique.ts:404
    std::vector<Ring> ah;
    for (const Ring& r : holes) ah.push_back(offsetRing(r, P.atticBack));
    walls(out, ao, ah, top, h, face(FaceKind::punched, P.stone.c_str(), P.glass.c_str(), P.attic, P.pitch, 0.55, "ashlar"));
    cap(out, ao, ah, h, hex(P.roof));
    CUT = std::nullopt;
  }
};

}  // namespace montsud_atlantique_ts

namespace montsud_atlantique {
using montsud_atlantique_ts::A;
namespace T = montsud_atlantique_ts;
// atlantique.ts:271
inline void atlantiqueTwinEast(MeshBuilder& out, const Fit& fit) { A::twin(T::TWIN_E(), out, fit); }
// atlantique.ts:272
inline void atlantiqueTwinWest(MeshBuilder& out, const Fit& fit) { A::twin(T::TWIN_W(), out, fit); }
// atlantique.ts:295
inline void sncfCampus(MeshBuilder& out, const Fit& fit) { A::sncf(true, out, fit); }
// atlantique.ts:296
inline void sncfCampusCourt(MeshBuilder& out, const Fit& fit) { A::sncf(false, out, fit); }
// atlantique.ts:301
inline void mercureDrum(MeshBuilder& out, const Fit& fit) { A::mercureDrum(out, fit); }
// atlantique.ts:330
inline void amundiVaugirard(MeshBuilder& out, const Fit& fit) { A::amundiVaugirard(out, fit); }
// atlantique.ts:409
inline void bofillCatalogne(MeshBuilder& out, const Fit& fit) { A::bofill(T::BOFILL(), out, fit); }
// atlantique.ts:410
inline void bofillCatalogneSouth(MeshBuilder& out, const Fit& fit) { A::bofill(T::BOFILL_SOUTH(), out, fit); }
// atlantique.ts:411
inline void bofillCatalogneGlazed(MeshBuilder& out, const Fit& fit) { A::bofill(T::BOFILL_GLAZED(), out, fit); }

}  // namespace montsud_atlantique
}  // namespace geo
