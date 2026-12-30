// landmarks/paris/kit/hotel.ts — the hôtel particulier: the noble town house of the Marais and the faubourgs, generic from its footprint.
// Seeded look(), the cour d'honneur (a closed court's ranges / a U's mouth shut with a wall / the plain street front), porte cochère,
// pavilion, dormers, roof, and the triangle-budget retry (built as drawn, then plainer). Line-by-line; `// hotel.ts:N`. Every knob is `HOTEL`.
#pragma once
#include <algorithm>
#include "paris_kit_civic.hpp"

namespace geo {

// hotel.ts:35 — knobs: metres, and odds in 0–1
namespace hotel_ts {
struct Hotel {
  double storey = 4.8, minStoreys = 2, maxStoreys = 3;
  double roofAllowance = 2.5;
  double wingStorey = 5.4, wingMaxDepth = 11;
  struct { double height = 1.8, inset = 1.6; } wingRoof;
  struct { double height = 3.4, inset = 1.5; } mansard;
  struct { double insetOfDepth = 0.4, maxInset = 4.5, rise = 1.15; } hip;
  struct { double pitch = 6.6, at = 0.42, hw = 0.55, hh = 0.8, depth = 0.55, maxEdges = 2, minEdge = 6; } dormer;
  struct { double w = 3.3, h = 4.2, surround = 0.45; } porte;
  struct { double height = 5.2, thick = 0.6; } wall;
  struct { double share = 0.3, maxWidth = 7.6, minFront = 13, proud = 0.55; } pavilion;
  struct { double w = 1.7, h = 3.1; } door;
  double minCourt = 40, minRange = 2.5, minArea = 14;
  double maxTriangles = 4500, windowBudget = 130;
  Windows sideWindows = "balanced";
  struct { double mansard = 0.6, pediment = 0.45, balcony = 0.7, filant = 0.25, rusticated = 0.4, quoins = 0.35, dormers = 0.9; } odds;
};
inline const Hotel HOTEL;
}  // namespace hotel_ts

// hotel.ts:72
struct HotelArgs { double p = 0; std::optional<double> seed; };

namespace hotel_ts {

inline const Rgb STONE = {0.86, 0.83, 0.75};  // hotel.ts:63
inline const Rgb SLATE = {0.3, 0.33, 0.37};
inline const Rgb WOOD = {0.15, 0.095, 0.06};
inline const Rgb WOOD_DARK = {0.07, 0.05, 0.04};
inline const Rgb IRON = {0.08, 0.08, 0.09};
inline const Rgb GLASS = {0.13, 0.15, 0.18};
inline const double ASHLAR = surfaceTag("ashlar");
constexpr std::array<V2, 4> UVx = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// hotel.ts:74
struct Look {
  std::string roof, windows, cornice, side;
  bool pediment, balcony, filant, rusticated, quoins, dormers;
  int hue;
  Stream r;
};

// hotel.ts:89
inline Look look(double seed) {
  Stream r = stream(seed + 77);
  static const char* wins[5] = {"dressed", "dressed", "pedimented", "segmental", "arched"};
  static const char* corn[3] = {"cornice", "dentil", "modillion"};
  Look L;
  L.roof = r() < HOTEL.odds.mansard ? "mansard" : "hip";
  L.pediment = r() < HOTEL.odds.pediment; L.balcony = r() < HOTEL.odds.balcony; L.filant = r() < HOTEL.odds.filant;
  L.rusticated = r() < HOTEL.odds.rusticated; L.quoins = r() < HOTEL.odds.quoins;
  L.windows = wins[(int)std::floor(r() * 5)];
  L.cornice = corn[(int)std::floor(r() * 3)];
  L.dormers = r() < HOTEL.odds.dormers;
  L.side = HOTEL.sideWindows;
  L.hue = (int)std::floor(r() * PALETTES("stone").size());
  L.r = r;
  return L;
}

// hotel.ts:105
inline double area(const Ring& ring) {
  double a = 0;
  for (size_t i = 0; i < ring.size(); i++) { const P2 p = ring[i], q = ring[(i + 1) % ring.size()]; a += p.x * q.z - q.x * p.z; }
  return a / 2;
}
inline double perimeter(const Ring& ring) {
  double s = 0;
  for (size_t i = 0; i < ring.size(); i++) s = s + jsHypot({ring[(i + 1) % ring.size()].x - ring[i].x, ring[(i + 1) % ring.size()].z - ring[i].z});
  return s;
}
struct BBox { double x0, x1, z0, z1; };
inline BBox bbox(const Ring& ring) {
  BBox b{INFINITY, -INFINITY, INFINITY, -INFINITY};
  for (const P2& p : ring) { b.x0 = jsMin(b.x0, p.x); b.x1 = jsMax(b.x1, p.x); b.z0 = jsMin(b.z0, p.z); b.z1 = jsMax(b.z1, p.z); }
  return b;
}
// hotel.ts:115 — the average depth of a range: twice its area over its perimeter, which is its thickness for a strip
inline double thickness(const Ring& ring) { return (2 * std::fabs(area(ring))) / jsMax(1, perimeter(ring)); }

// hotel.ts:118 — the ring cut by an axis-aligned line, keeping one side (Sutherland–Hodgman)
inline Ring clip(const Ring& ring, char axis, double v, bool keepLt) {
  Ring out;
  auto get = [&](const P2& p) { return axis == 'x' ? p.x : p.z; };
  auto inside = [&](const P2& p) { return keepLt ? get(p) <= v : get(p) >= v; };
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const bool ia = inside(a), ib = inside(b);
    if (ia) out.push_back(a);
    if (ia != ib) {
      const double t = (v - get(a)) / (get(b) - get(a));
      out.push_back({a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t});
    }
  }
  Ring f;
  for (size_t i = 0; i < out.size(); i++) if (jsHypot({out[i].x - out[(i + 1) % out.size()].x, out[i].z - out[(i + 1) % out.size()].z}) > 0.05) f.push_back(out[i]);
  return f;
}

// hotel.ts:135 — the part of `ring` outside a courtyard's box, as the ranges round it: back (low z), front (high z), left, right
struct Ranges { Ring back, front, left, right; };
inline Ranges ranges(const Ring& ring, const BBox& court) {
  const Ring mid = clip(clip(ring, 'z', court.z1, true), 'z', court.z0, false);
  return {clip(ring, 'z', court.z0, true), clip(ring, 'z', court.z1, false), clip(mid, 'x', court.x0, true), clip(mid, 'x', court.x1, false)};
}

// hotel.ts:144 — The convex hull's chords across a notch: [from, to] ring indices, the mouth's length and the notch's depth.
struct Mouth { int a, b; double L, depth, nx, nz; };
inline std::vector<Mouth> mouths(const Ring& ring) {
  std::vector<int> idx;
  for (size_t i = 0; i < ring.size(); i++) idx.push_back((int)i);
  std::stable_sort(idx.begin(), idx.end(), [&](int i, int j) {
    const double dx = ring[i].x - ring[j].x;
    const double d = dx != 0 ? dx : ring[i].z - ring[j].z;
    return d < 0;
  });
  auto cross = [&](int o, int a, int b) { return (ring[a].x - ring[o].x) * (ring[b].z - ring[o].z) - (ring[a].z - ring[o].z) * (ring[b].x - ring[o].x); };
  std::vector<int> lower, upper;
  for (int i : idx) { while (lower.size() >= 2 && cross(lower[lower.size() - 2], lower[lower.size() - 1], i) <= 0) lower.pop_back(); lower.push_back(i); }
  for (auto it = idx.rbegin(); it != idx.rend(); ++it) { const int i = *it; while (upper.size() >= 2 && cross(upper[upper.size() - 2], upper[upper.size() - 1], i) <= 0) upper.pop_back(); upper.push_back(i); }
  std::vector<int> hull(lower.begin(), lower.end() - 1);
  hull.insert(hull.end(), upper.begin(), upper.end() - 1);
  std::vector<Mouth> found;
  const int n = (int)ring.size();
  for (size_t k = 0; k < hull.size(); k++) {
    const int a = hull[k], b = hull[(k + 1) % hull.size()];
    if ((a + 1) % n == b) continue;
    const double L = jsHypot({ring[b].x - ring[a].x, ring[b].z - ring[a].z});
    const double tx = (ring[b].x - ring[a].x) / L, tz = (ring[b].z - ring[a].z) / L;
    double depth = 0;
    for (int i = (a + 1) % n; i != b; i = (i + 1) % n) depth = jsMax(depth, std::fabs((ring[i].x - ring[a].x) * tz - (ring[i].z - ring[a].z) * tx));
    found.push_back({a, b, L, depth, tz, -tx});
  }
  return found;
}

// hotel.ts:166 — a triangle fan face along +z: the door leaf's round head
inline void fan(MeshBuilder& q, double cx, double cy, double z, double r, const Rgb& c, double from = 0, double to = M_PI, int n = 8) {
  for (int k = 0; k < n; k++) {
    const double a0 = from + ((to - from) * k) / n, a1 = from + ((to - from) * (k + 1)) / n;
    const V3 p0 = {cx + r * jsCos(a0), cy + r * jsSin(a0), z};
    const V3 p1 = {cx + r * jsCos(a1), cy + r * jsSin(a1), z};
    q.quad({{{cx, cy, z}, p0, p1, p1}}, {0, 0, 1}, UVx, c, 0);
  }
}

// hotel.ts:176 — the porte cochère, at x in the frame of a part facing +z: stone surround, round head, keystone, the two dark leaves
inline void porte(MeshBuilder& q, double x, double y0, double w, double h, const Rgb& trim) {
  const double t = HOTEL.porte.surround, rr = w / 2, sp = y0 + h - rr;
  for (double s : {-1.0, 1.0}) box(q, x + s * (rr + t / 2), (y0 + sp) / 2, 0.1, t / 2, (sp - y0) / 2, 0.1, trim, ASHLAR);
  q.quad({{{x - rr, y0, 0.06}, {x + rr, y0, 0.06}, {x + rr, sp, 0.06}, {x - rr, sp, 0.06}}}, {0, 0, 1}, UVx, WOOD, 0);
  fan(q, x, sp, 0.06, rr, WOOD);
  const int N = 8;
  for (int k = 0; k < N; k++) {
    const double a0 = (M_PI * k) / N, a1 = (M_PI * (k + 1)) / N;
    auto P = [&](double a, double r) -> V3 { return {x + r * jsCos(a), sp + r * jsSin(a), 0.2}; };
    q.quad({{P(a0, rr), P(a0, rr + t), P(a1, rr + t), P(a1, rr)}}, {0, 0, 1}, UVx, trim, ASHLAR);
  }
  box(q, x, sp + rr + t, 0.26, t * 0.55, t * 0.8, 0.12, trim, ASHLAR);
  box(q, x, (y0 + sp) / 2, 0.075, 0.025, (sp - y0) / 2, 0.02, WOOD_DARK);
  box(q, x, sp, 0.075, rr, 0.05, 0.02, WOOD_DARK);
  box(q, x, y0 + 0.05, 0.25, rr + t, 0.05, 0.25, trim, ASHLAR);
}

// hotel.ts:196 — a dark window with a stone surround
inline void window(MeshBuilder& q, double x, double y, double z, double hw, double hh, const Rgb& trim) {
  box(q, x, y, z, hw + 0.2, hh + 0.2, 0.02, trim, ASHLAR);
  box(q, x, y, z + 0.03, hw, hh, 0.02, GLASS);
}

// hotel.ts:202 — an iron balcony on a slab, at y, centred at x, from the wall out
inline void balcony(MeshBuilder& q, double x, double y, double z, double hw, double posts) {
  box(q, x, y, z - 0.1, hw + 0.1, 0.07, 0.4, STONE, ASHLAR);
  const double zf = z + 0.28;
  box(q, x, y + 0.95, zf, hw + 0.1, 0.03, 0.025, IRON);
  box(q, x, y + 0.3, zf, hw + 0.1, 0.025, 0.025, IRON);
  for (int k = 0; k <= posts; k++) box(q, x - hw + (2 * hw * k) / posts, y + 0.6, zf, 0.02, 0.35, 0.02, IRON);
}

// hotel.ts:211 — a pediment over a width 2w at height y, depth d, rising h: stone face, slate slopes
inline void pediment(MeshBuilder& q, double w, double y, double h, double d) {
  const V3 a = {-w, y, d}, b = {w, y, d}, t = {0, y + h, d};
  const double l = jsHypot({h, w});
  q.quad({{a, b, t, t}}, {0, 0, 1}, {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, STONE, ASHLAR);
  q.quad({{b, {w, y, 0}, {0, y + h, 0}, t}}, {h / l, w / l, 0}, UVx, SLATE, 0);
  q.quad({{{-w, y, 0}, a, t, {0, y + h, 0}}}, {-h / l, w / l, 0}, UVx, SLATE, 0);
  box(q, 0, y - 0.15, d / 2, w + 0.15, 0.15, d / 2 + 0.05, STONE, ASHLAR);
}

// hotel.ts:224 — The avant-corps on an edge, in the frame of a part facing +z with its foot at x.
inline void pavilion(MeshBuilder& q, double x, double L, double H, double n, double grade, const Look& S, const std::string& how) {
  const double sh = H / n, proud = HOTEL.pavilion.proud;
  const double w = jsMin(L * HOTEL.pavilion.share, HOTEL.pavilion.maxWidth) / 2;
  box(q, x, H / 2, proud / 2, w, H / 2, proud / 2, STONE, ASHLAR);
  box(q, x, H + 0.2, proud / 2 + 0.12, w + 0.22, 0.2, proud / 2 + 0.2, STONE, ASHLAR);
  const double bays = jsMax(1, jsRound((2 * w) / 3.2));
  for (int f = 1; f < n; f++) {
    for (int k = 0; k < bays; k++) {
      const double wx = x - w + (2 * w * (k + 0.5)) / bays;
      window(q, wx, f * sh + sh * 0.5, proud + 0.01, 0.55, jsMin(1.6, sh * 0.32), STONE);
    }
  }
  if (S.balcony && n >= 2) balcony(q, x, sh + sh * 0.5 - 1.55, proud + 0.05, w - 0.3, jsMax(4, jsRound(w * 3)));
  if (S.pediment) pediment(q, w + 0.2, H + 0.45, jsMin(2.4, w * 0.42), proud + 0.25);
  if (how == "porte") {
    porte(q, x, grade, jsMin(HOTEL.porte.w, w * 1.5), HOTEL.porte.h, STONE);
  } else {
    const double dw = HOTEL.door.w / 2, dh = HOTEL.door.h;
    box(q, x, grade + (dh + 0.5) / 2, proud + 0.04, dw + 0.4, (dh + 0.5) / 2, 0.04, STONE, ASHLAR);
    box(q, x, grade + dh / 2, proud + 0.09, dw, dh / 2, 0.02, WOOD);
    box(q, x, grade + dh / 2, proud + 0.115, 0.02, dh / 2, 0.01, WOOD_DARK);
    for (int s = 0; s < 3; s++) box(q, x, grade + 0.09 + s * 0.17, proud + 0.5 - s * 0.16, dw + 0.5, 0.09, 0.4 - s * 0.16, STONE, ASHLAR);
  }
}

// hotel.ts:250 — dormers on the slope of a roof over the edge, every `pitch` metres, in the frame of that edge
inline void dormers(MeshBuilder& q, double L, double H, double rise, double inset) {
  const auto& d = HOTEL.dormer;
  const double k = jsMax(1, std::floor((L - 2) / d.pitch));
  for (int j = 0; j < k; j++) {
    const double x = -((k - 1) * d.pitch) / 2 + j * d.pitch;
    const double y = H + rise * d.at + d.hh * 0.6, z = -inset * d.at + d.depth * 0.45;
    box(q, x, y, z, d.hw, d.hh, d.depth, SLATE);
    box(q, x, y - 0.05, z + d.depth + 0.015, d.hw - 0.14, d.hh - 0.2, 0.015, GLASS);
    const double w = d.hw + 0.1, top = y + d.hh;
    const V3 a = {x - w, top, z + d.depth + 0.02}, b = {x + w, top, z + d.depth + 0.02}, t = {x, top + 0.5, z + d.depth + 0.02};
    q.quad({{a, b, t, t}}, {0, 0, 1}, {{{0, 0}, {1, 0}, {0.5, 1}, {0.5, 1}}}, STONE, ASHLAR);
    const double l = jsHypot({0.5, w});
    q.quad({{b, {x + w, top, z - d.depth}, {x, top + 0.5, z - d.depth}, t}}, {0.5 / l, w / l, 0}, UVx, SLATE, 0);
    q.quad({{{x - w, top, z - d.depth}, a, t, {x, top + 0.5, z - d.depth}}}, {-0.5 / l, w / l, 0}, UVx, SLATE, 0);
  }
}

// hotel.ts:269 — a roof of rise `rise`, its top drawn in by `inset` (a true offset), and the slate cap
inline void roof(MeshBuilder& out, const Ring& ring, double H, double rise, double inset) {
  const Ring top = offsetRing(ring, -inset);
  if (std::fabs(area(top)) < 1 || area(top) * area(ring) < 0) { capPolygon(out, ring, H + rise * 0.5, SLATE, 0); return; }
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    const P2 a = ring[i], b = ring[j], A = top[i], B = top[j];
    const P2 e = {b.x - a.x, b.z - a.z};
    const double L = jsOr1(jsHypot({e.x, e.z}));
    const double run = jsMax(0.2, std::fabs((A.x - a.x) * (e.z / L) - (A.z - a.z) * (e.x / L)));
    const double nl = jsHypot({rise / run, 1});
    out.quad({{{a.x, H, a.z}, {b.x, H, b.z}, {B.x, H + rise, B.z}, {A.x, H + rise, A.z}}},
             {(e.z / L) * (rise / run) / nl, 1 / nl, (-e.x / L) * (rise / run) / nl}, UVx, SLATE, 0);
  }
  capPolygon(out, top, H + rise, SLATE, 0);
}

// hotel.ts:284
struct Piece { Ring ring; double n; bool wing; };
struct RangeOut { double rise, inset, H; };

// hotel.ts:287 — one range of the house: its walls on facade(), its slate roof, its street-facing dormers
inline RangeOut range(MeshBuilder& out, const Fit& fit, const Piece& p, const Look& S, const Windows& win) {
  const double sh = p.wing ? HOTEL.wingStorey : HOTEL.storey;
  const double H = p.n * sh;
  const Ring& ring = p.ring;
  const BBox bb = bbox(ring);
  const Material mat = "limestone";
  FacadeSpec spec;
  if (!(p.n < 2)) { Ground g; g.kind = S.rusticated ? "rusticated" : "plain"; g.storeys = 1; g.material = mat; spec.ground = g; }
  Shaft sf; sf.storeys = jsMax(1, p.n - 1); sf.windows = p.wing ? "small" : S.side; sf.material = mat;
  if (!p.wing) sf.by = {{On{On::front, 0}, win, mat}};
  spec.shaft = sf;
  Bands b; b.aboveGround = p.n < 2 ? "" : "string"; b.top = S.cornice;
  spec.bands = b;
  if (S.quoins && !p.wing) {
    FacadeFrame fr; FrameVerticals v; v.kind = "quoins"; v.width = 0.7; v.at = "corners"; fr.verticals = v; fr.recess = 0; fr.material = mat;
    spec.frame = fr;
  }
  spec.material = mat;
  Fit ft; ft.hx = (bb.x1 - bb.x0) / 2; ft.hz = (bb.z1 - bb.z0) / 2; ft.height = H; ft.ring = ring; ft.grade = fit.grade; ft.groundAt = fit.groundAt;
  facade(out, ft, spec);
  const double t = thickness(ring);
  double rfRise, rfInset;
  if (p.wing) { rfRise = HOTEL.wingRoof.height; rfInset = jsMin(HOTEL.wingRoof.inset, t * 0.3); }
  else if (S.roof == "mansard") { rfRise = HOTEL.mansard.height; rfInset = jsMin(HOTEL.mansard.inset, t * 0.3); }
  else { const double inset = jsMax(1.2, jsMin(HOTEL.hip.maxInset, t * HOTEL.hip.insetOfDepth)); rfRise = inset * HOTEL.hip.rise; rfInset = inset; }
  roof(out, ring, H, rfRise, rfInset);
  if (S.dormers && !p.wing) {
    std::vector<int> idx;
    for (int i = 0; i < (int)ring.size(); i++) { const EdgeAt e = edgeAt(ring, i); if (e.nz > 0.5 && e.L >= HOTEL.dormer.minEdge) idx.push_back(i); }
    std::stable_sort(idx.begin(), idx.end(), [&](int a, int b2) { return edgeAt(ring, b2).L - edgeAt(ring, a).L < 0; });
    if (idx.size() > (size_t)HOTEL.dormer.maxEdges) idx.resize((size_t)HOTEL.dormer.maxEdges);
    for (int i : idx) {
      const EdgeAt e = edgeAt(ring, i);
      MeshBuilder q;
      dormers(q, e.L, H, rfRise, rfInset);
      placed(out, q, e.heading, e.mid.x, e.mid.z);
    }
  }
  return {rfRise, rfInset, H};
}

// hotel.ts:326 — a part built in the frame of edge `i` of `ring`, `u` metres along it from its middle, placed on the ring
template <class F>
inline void onEdge(MeshBuilder& out, const Ring& ring, int i, double u, F build) {
  const EdgeAt e = edgeAt(ring, i);
  MeshBuilder q;
  build(q, e.L);
  placed(out, q, e.heading, e.mid.x + e.tx * u, e.mid.z + e.tz * u);
}

// hotel.ts:334 — where along edge `i` of `ring` the point `at` falls, from the edge's middle, kept clear of its ends
inline double alongEdge(const Ring& ring, int i, const P2* at, double clear) {
  const EdgeAt e = edgeAt(ring, i);
  if (!at) return 0;
  const double u = (at->x - e.mid.x) * e.tx + (at->z - e.mid.z) * e.tz;
  const double room = jsMax(0, e.L / 2 - clear);
  return jsMax(-room, jsMin(room, u));
}

// hotel.ts:~375 build(out, fit, a, lean)
inline void build(MeshBuilder& out, const Fit& fit, const HotelArgs& a, int lean) {
  const size_t from = out.colors.size();
  Look S = look(a.seed ? *a.seed : 0);
  if (lean >= 1) { S.windows = "balanced"; S.cornice = "cornice"; }
  if (lean >= 2) { S.windows = "wide"; S.side = "wide"; S.dormers = false; S.balcony = false; S.filant = false; S.rusticated = false; S.pediment = false; }
  const double grade = fit.grade ? *fit.grade : 0;
  const double H0 = fit.height > 3 ? fit.height : 14;
  const double n = jsMax(HOTEL.minStoreys, jsMin(HOTEL.maxStoreys, jsRound((H0 - HOTEL.roofAllowance) / HOTEL.storey)));
  const Ring ring = towerRing(fit);
  const bool moulded = S.windows == "dressed" || S.windows == "pedimented" || S.windows == "segmental";
  double frontLen = 0;
  for (int i = 0; i < (int)ring.size(); i++) { const EdgeAt e = edgeAt(ring, i); frontLen = e.nz > 0.5 ? frontLen + e.L : frontLen; }
  const Windows win = moulded && (frontLen / 3.8) * n > HOTEL.windowBudget ? "wide" : S.windows;
  const double pw = HOTEL.porte.w + 2 * HOTEL.porte.surround + 0.8;

  std::vector<Ring> holes;
  if (fit.holes) for (const Ring& h : *fit.holes) if (h.size() >= 3 && std::fabs(area(h)) >= HOTEL.minCourt) holes.push_back(h);
  std::stable_sort(holes.begin(), holes.end(), [](const Ring& p, const Ring& q) { return std::fabs(area(q)) - std::fabs(area(p)) < 0; });
  const bool hasCourt = !holes.empty();
  const BBox court = hasCourt ? bbox(holes[0]) : BBox{0, 0, 0, 0};
  const P2 courtMid = {(court.x0 + court.x1) / 2, (court.z0 + court.z1) / 2};

  struct RP { std::string role; Ring ring; };
  std::vector<RP> pieces;
  if (hasCourt) {
    const Ranges rg = ranges(ring, court);
    const std::pair<const char*, const Ring*> es[4] = {{"back", &rg.back}, {"front", &rg.front}, {"left", &rg.left}, {"right", &rg.right}};
    for (const auto& e : es) if (e.second->size() >= 3 && area(*e.second) >= HOTEL.minArea) pieces.push_back({e.first, *e.second});
  }
  bool usable = false;
  if (hasCourt) for (const RP& p : pieces) if (p.role == "front" || p.role == "back") usable = true;

  if (hasCourt && usable) {
    for (RP& p : pieces) {
      const BBox bb = bbox(p.ring);
      const bool low = p.role == "front" && bb.z1 - bb.z0 <= HOTEL.wingMaxDepth;
      const bool side = p.role == "left" || p.role == "right";
      double pn;
      if (low) pn = 1;
      else if (side && n > 2 && S.r() < 0.5) pn = n - 1;
      else pn = n;
      const RangeOut r = range(out, fit, {p.ring, pn, low}, S, win);
      if (p.role == "front" || p.role == "back") {
        const int i = frontEdge(p.ring);
        const EdgeAt e = edgeAt(p.ring, i);
        if (p.role == "front") {
          if (e.L > pw) {
            const double u = alongEdge(p.ring, i, &courtMid, pw / 2);
            const bool full = !low && e.L >= HOTEL.pavilion.minFront;
            onEdge(out, p.ring, i, u, [&](MeshBuilder& q, double L) { if (full) pavilion(q, 0, L, r.H, n, grade, S, "porte"); else porte(q, 0, grade, HOTEL.porte.w, HOTEL.porte.h, STONE); });
          }
        } else if (e.L >= HOTEL.pavilion.minFront && e.nz > 0.6) {
          const double u = alongEdge(p.ring, i, &courtMid, HOTEL.pavilion.maxWidth / 2);
          onEdge(out, p.ring, i, u, [&](MeshBuilder& q, double L) { pavilion(q, 0, L, r.H, n, grade, S, "door"); });
        }
      }
    }
  } else {
    std::vector<Mouth> ms;
    for (const Mouth& c : mouths(ring)) if (c.L >= 5 && c.L <= 45 && c.depth >= 4 && c.nz > 0.3) ms.push_back(c);
    std::stable_sort(ms.begin(), ms.end(), [](const Mouth& p, const Mouth& q) { return q.depth * q.L - p.depth * p.L < 0; });
    const RangeOut r = range(out, fit, {ring, n, false}, S, win);
    if (!ms.empty()) {
      const Mouth& m = ms[0];
      const Ring chord = {ring[m.a], ring[m.b]};
      const EdgeAt e = edgeAt(chord, 0);
      MeshBuilder q;
      const double wh = HOTEL.wall.height, th = HOTEL.wall.thick;
      box(q, 0, wh / 2, -th / 2, e.L / 2, wh / 2, th / 2, STONE, ASHLAR);
      box(q, 0, wh + 0.12, -th / 2 + 0.05, e.L / 2 + 0.12, 0.12, th / 2 + 0.12, STONE, ASHLAR);
      for (double s : {-1.0, 1.0}) box(q, s * (e.L / 2 - 0.3), wh + 0.5, -th / 2, 0.45, 0.5, th / 2 + 0.1, STONE, ASHLAR);
      porte(q, 0, grade, HOTEL.porte.w, HOTEL.porte.h, STONE);
      placed(out, q, e.heading, e.mid.x, e.mid.z);
      int best = -1;
      double bl = 0;
      for (int i = (m.a + 1) % (int)ring.size(); i != m.b; i = (i + 1) % (int)ring.size()) {
        const EdgeAt ed = edgeAt(ring, i);
        if (ed.nx * m.nx + ed.nz * m.nz > 0.9 && ed.L > bl) { bl = ed.L; best = i; }
      }
      if (best >= 0 && bl >= HOTEL.pavilion.minFront) {
        const double u = alongEdge(ring, best, &e.mid, HOTEL.pavilion.maxWidth / 2);
        onEdge(out, ring, best, u, [&](MeshBuilder& qq, double L) { pavilion(qq, 0, L, r.H, n, grade, S, "door"); });
      }
    } else {
      const int i = frontEdge(ring);
      const EdgeAt e = edgeAt(ring, i);
      if (e.L >= 5) {
        onEdge(out, ring, i, 0, [&](MeshBuilder& qq, double L) { if (L >= HOTEL.pavilion.minFront) pavilion(qq, 0, L, r.H, n, grade, S, "porte"); else porte(qq, 0, grade, jsMin(HOTEL.porte.w, L * 0.5), HOTEL.porte.h, STONE); });
        if (S.filant && n >= 2 && e.L >= 8) onEdge(out, ring, i, 0, [&](MeshBuilder& qq, double L) { balcony(qq, 0, r.H / n + 1.0, 0.05, L / 2 - 0.4, jsRound(L * 1.2)); });
      }
    }
  }
  const Rgb hue = PALETTES("stone")[(size_t)S.hue];
  const double t = 0.95 + (double)toUint32((a.seed ? *a.seed : 0) * 2654435761.0) / 4294967296.0 * 0.1;
  for (size_t k = from; k < out.colors.size(); k += 4) {
    auto& c = out.colors;
    const bool dark = c[k] + c[k + 1] + c[k + 2] < 0.75;
    for (int j = 0; j < 3; j++) c[k + j] = jsMin(1, c[k + j] * t * (dark ? 1 : hue[j]));
  }
}

}  // namespace hotel_ts

// hotel.ts:~355 — The hôtel, within HOTEL.maxTriangles: built as the seed draws it, then, if that is too many, plainer (lean 1, then 2).
inline void hotel(MeshBuilder& out, const Fit& fit, const HotelArgs& a) {
  const size_t m0 = out.positions.size(), m1 = out.normals.size(), m2 = out.uvs.size(), m3 = out.colors.size(), m4 = out.indices.size();
  const size_t t0 = out.indices.size() / 3;
  for (int lean = 0; lean <= 2; lean++) {
    hotel_ts::build(out, fit, a, lean);
    if ((double)(out.indices.size() / 3 - t0) <= hotel_ts::HOTEL.maxTriangles || lean == 2) return;
    out.positions.resize(m0); out.normals.resize(m1); out.uvs.resize(m2); out.colors.resize(m3); out.indices.resize(m4);
  }
}

}  // namespace geo
