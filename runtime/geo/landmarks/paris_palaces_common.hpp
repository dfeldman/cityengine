// landmarks/paris/palaces/common.ts — the palace kit: ranges, roofs, pediments, `fitted()`, openings, extrude. Complete line-by-line port;
// `// common.ts:N`. Names live in geo::palaces (statue/arcade/range collide with other headers' names). A sign and a clock's hands
// (MeshBuilder.signs / .clocks) are copied by `fitted`.
#pragma once
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "../furniture_marks.hpp"
#include "kit.hpp"
#include "parts.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace palaces {

using F = Face;  // common.ts:28 '-z' | '+z' | '-x' | '+x'
inline const std::array<F, 4> ALL = {{Face::mz, Face::pz, Face::mx, Face::px}};  // :29

struct Pal { Rgb stone, trim, deep, glass, slate, lead, gold, dark, bronze; };  // :31

// :34 A palette: pale limestone, Paris slate, dark glazing, gilding.
inline Pal palette(const std::string& stone = "#e4d9c2", const std::string& slate = "#4f565b") {
  const Rgb s = hex(stone);
  return {s, shade(s, 1.05), shade(s, 0.86), {0.17, 0.19, 0.21}, hex(slate), {0.3, 0.33, 0.34}, {0.86, 0.68, 0.27}, {0.12, 0.12, 0.13}, {0.25, 0.33, 0.29}};
}

// :41 The drawing `draw` makes at its design size (hx x hz), fitted into `out` at the footprint the loader gave: x and z scaled, heights kept.
inline void fitted(MeshBuilder& out, const Fit& fit, double hx, double hz, const std::function<void(MeshBuilder&)>& draw) {
  MeshBuilder q; fine::fresh(q);
  draw(q);
  const double sx = fit.hx > 0 ? fit.hx / hx : 1;
  const double sz = fit.hz > 0 ? fit.hz / hz : 1;
  fine::along(q, out, 0, 0, 0, 0, sx, sz); fine::fresh(q);   // (port) furniture_marks.hpp
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < q.positions.size(); i += 3) {
    out.positions.push_back(q.positions[i] * sx);
    out.positions.push_back(q.positions[i + 1]);
    out.positions.push_back(q.positions[i + 2] * sz);
    double nx = q.normals[i] / sx;
    const double ny = q.normals[i + 1];
    double nz = q.normals[i + 2] / sz;
    const double l = jsOr1(jsHypot({nx, ny, nz}));
    nx /= l;
    nz /= l;
    out.normals.push_back(nx);
    out.normals.push_back(ny / l);
    out.normals.push_back(nz);
  }
  for (double u : q.uvs) out.uvs.push_back(u);
  for (double c : q.colors) out.colors.push_back(c);
  for (uint32_t i : q.indices) out.indices.push_back(base + i);
  for (water::Feature f : q.water) {   // (port) its water with it
    for (water::V3w* v : {&f.at, &f.v, &f.a, &f.b}) { (*v)[0] *= sx; (*v)[2] *= sz; } for (water::XZp& c : f.ring) { c.x *= sx; c.z *= sz; } out.water.push_back(std::move(f)); }
  for (const PlacedSign& n : q.signs) { PlacedSign k = n; k.x = n.x * sx; k.z = n.z * sz; out.signs.push_back(k); }  // :62
  for (const ClockReq& c : q.clocks) { ClockReq k = c; k.x = c.x * sx; k.z = c.z * sz; out.clocks.push_back(k); }  // :63 (a clock's hands are not geometry: they go with it)
}

// :67 The point at `t` along a face, `y` up, `d` out from its plane.
inline V3 at(F f, double plane, double t, double y, double d) {
  switch (f) {
    case Face::mz: return {t, y, plane - d};
    case Face::pz: return {t, y, plane + d};
    case Face::mx: return {plane - d, y, t};
    default: return {plane + d, y, t};
  }
}
// :75
inline V3 NORMAL(F f) {
  switch (f) {
    case Face::mz: return {0, 0, -1};
    case Face::pz: return {0, 0, 1};
    case Face::mx: return {-1, 0, 0};
    default: return {1, 0, 0};
  }
}

// :79 A flat rectangle on a face, t0..t1 along it, y0..y1, `d` proud of it.
inline void rectOn(MeshBuilder& out, F f, double plane, double t0, double t1, double y0, double y1, const Rgb& c, double d = 0.06) {
  out.quad({{at(f, plane, t0, y0, d), at(f, plane, t1, y0, d), at(f, plane, t1, y1, d), at(f, plane, t0, y1, d)}}, NORMAL(f), UVQ, c, FIXED);
}

// :84 A round-headed opening on a face: a rectangle under a half-disc, `h` to the crown.
inline void archOn(MeshBuilder& out, F f, double plane, double t, double y0, double w, double h, const Rgb& c, double d = 0.07) {
  const double r = w / 2;
  const double spring = y0 + std::max(0.0, h - r);
  rectOn(out, f, plane, t - r, t + r, y0, spring, c, d);
  const int n = 6;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI;
    const double a1 = ((double)(i + 1) / n) * M_PI;
    out.quad({{at(f, plane, t, spring, d), at(f, plane, t + jsCos(a0) * r, spring + jsSin(a0) * r, d),
               at(f, plane, t + jsCos(a1) * r, spring + jsSin(a1) * r, d), at(f, plane, t, spring, d)}}, NORMAL(f), UVQ, c, FIXED);
  }
}

// :98 A segmental pediment on a face: a shallow arc `rise` high over t +- w/2 from y0, as a flat fan, `d` proud.
inline void segmentOn(MeshBuilder& out, F f, double plane, double t, double y0, double w, double rise, const Rgb& c, double d = 0.2) {
  const int n = 8;
  for (int i = 0; i < n; i++) {
    const double u0 = ((double)i / n) * 2 - 1;
    const double u1 = ((double)(i + 1) / n) * 2 - 1;
    out.quad({{at(f, plane, t, y0, d), at(f, plane, t + u0 * w / 2, y0 + rise * (1 - u0 * u0), d),
               at(f, plane, t + u1 * w / 2, y0 + rise * (1 - u1 * u1), d), at(f, plane, t, y0, d)}}, NORMAL(f), UVQ, c, FIXED);
  }
}

// :109 A box standing out of a face: `t0..t1` along it, `y0..y1`, from the plane out to `d`.
inline void slabOn(MeshBuilder& out, F f, double plane, double t0, double t1, double y0, double y1, double d, const Rgb& c, double back = 0) {
  const V3 a = at(f, plane, t0, 0, -back);
  const V3 b = at(f, plane, t1, 0, d);
  block(out, std::min(a[0], b[0]), std::max(a[0], b[0]), std::min(a[2], b[2]), std::max(a[2], b[2]), y0, y1, c);
}

// :116 A triangular pediment standing on a face's plane, t0..t1 wide, rising `h` from y0, `d` deep out of it.
inline void pedimentOn(MeshBuilder& out, F f, double plane, double t0, double t1, double y0, double h, double d, const Rgb& c) {
  const double tm = (t0 + t1) / 2;
  const V3 n = NORMAL(f);
  out.quad({{at(f, plane, t0, y0, d), at(f, plane, t1, y0, d), at(f, plane, tm, y0 + h, d), at(f, plane, tm, y0 + h, d)}}, n, UVQ, c, FIXED);
  // the two raking tops, from the face back to the plane
  const double run = jsOr1(jsHypot({(t1 - t0) / 2, h}));
  for (const auto& tt : {std::array<double, 2>{t0, tm}, std::array<double, 2>{t1, tm}}) {
    const double ta = tt[0], tb = tt[1];
    const double ya = y0;
    const double yb = y0 + h;
    const double dir = jsSign(tb - ta);
    // the slope's outward normal: up, and away from the middle along the face
    const V3 along = at(f, 0, -dir * h / run, 0, 0);
    const V3 nn{along[0], ((t1 - t0) / 2) / run, along[2]};
    out.quad({{at(f, plane, ta, ya, d), at(f, plane, tb, yb, d), at(f, plane, tb, yb, 0), at(f, plane, ta, ya, 0)}}, nn, UVQ, shade(c, 1.04), FIXED);
  }
}

struct Storey { double y = 0, h = 0; bool arched = false; std::optional<double> sill; };  // :133

struct Gate { double x, w, h; };  // :161
// :135 (rustic = 0 is "none": the TS tests it for truthiness; cap likewise; frames/courses default true)
struct RangeOpts {
  double eaves = 0;
  std::vector<Storey> storeys;
  double bay = 0;
  std::optional<double> win;
  std::optional<std::vector<F>> faces;
  double rustic = 0;
  std::optional<double> rusticTo;
  std::optional<bool> courses;
  bool quoins = false;
  std::optional<double> cornice;
  bool pediments = false;
  std::optional<bool> frames;
  std::optional<Gate> gate;
};

// :169 A RANGE: a stone block x0..x1 x z0..z1 up to its eaves, with windows in each storey on its faces, string courses, a cornice.
inline void range(MeshBuilder& out, double x0, double x1, double z0, double z1, const Pal& p, const RangeOpts& o) {
  const std::optional<Gate>& g = o.gate;
  const double win = o.win ? *o.win : std::min(1.7, o.bay * 0.45);
  if (g) {
    const double a = g->x - g->w / 2, b = g->x + g->w / 2, spring = g->h - g->w / 2;
    block(out, x0, a, z0, z1, 0, o.eaves, p.stone);
    block(out, b, x1, z0, z1, 0, o.eaves, p.stone);
    block(out, a, b, z0, z1, spring, o.eaves, p.stone);
    for (const auto& fp : {std::pair<F, double>{Face::mz, z0}, std::pair<F, double>{Face::pz, z1}})
      archOn(out, fp.first, fp.second, g->x, spring, g->w, g->w / 2, shade(p.stone, 0.35), 0.1);
  } else block(out, x0, x1, z0, z1, 0, o.eaves, p.stone);
  // a window on a z face that would sit over the gate's opening
  auto overGate = [&](F f, double t, double y) -> bool {
    return g && (f == Face::mz || f == Face::pz) && y < g->h + 0.5 && std::fabs(t - g->x) < g->w / 2 + win / 2 + 0.4;
  };
  const std::vector<F> faces = o.faces ? *o.faces : std::vector<F>(ALL.begin(), ALL.end());
  for (F f : faces) {
    const double plane = f == Face::mz ? z0 : f == Face::pz ? z1 : f == Face::mx ? x0 : x1;
    const double t0 = f == Face::mz || f == Face::pz ? x0 : z0;
    const double t1 = f == Face::mz || f == Face::pz ? x1 : z1;
    const double len = t1 - t0;
    if (len < 2) continue;
    const double n = std::max(1.0, jsRound((len - 1.2) / o.bay));
    const double step = (len - 1.2) / n;
    for (size_t si = 0; si < o.storeys.size(); si++) {
      const Storey& s = o.storeys[si];
      const double sill = s.y + (s.sill ? *s.sill : 0.9);
      for (int i = 0; i < n; i++) {
        const double t = t0 + 0.6 + step * (i + 0.5);
        if (overGate(f, t, sill)) continue;
        if (!o.frames || *o.frames) rectOn(out, f, plane, t - win / 2 - 0.22, t + win / 2 + 0.22, sill - 0.2, sill + s.h + 0.18, p.trim, 0.05);
        if (s.arched) archOn(out, f, plane, t, sill, win, s.h, p.glass, 0.09);
        else rectOn(out, f, plane, t - win / 2, t + win / 2, sill, sill + s.h, p.glass, 0.09);
        if (o.pediments && si == 1 && i % 2 == 0) pedimentOn(out, f, plane, t - win / 2 - 0.4, t + win / 2 + 0.4, sill + s.h + 0.25, 0.7, 0.3, p.trim);
      }
    }
    if (!o.courses || *o.courses) {
      for (const Storey& s : o.storeys) if (s.y > 0.5) slabOn(out, f, plane, t0 - 0.12, t1 + 0.12, s.y - 0.12, s.y + 0.12, 0.12, p.trim);
    }
    if (o.rustic != 0) {
      for (double y = o.rustic; y < (o.rusticTo ? *o.rusticTo : o.eaves) - 0.3; y += o.rustic) rectOn(out, f, plane, t0, t1, y - 0.07, y + 0.07, p.deep, 0.035);
    }
  }
  if (o.quoins) {
    for (const auto& c : {std::array<double, 2>{x0, z0}, std::array<double, 2>{x1, z0}, std::array<double, 2>{x0, z1}, std::array<double, 2>{x1, z1}}) {
      block(out, c[0] - 0.25, c[0] + 0.25, c[1] - 0.25, c[1] + 0.25, 0, o.eaves - 0.4, p.trim);
    }
  }
  const double c = o.cornice ? *o.cornice : 0.6;
  block(out, x0 - c, x1 + c, z0 - c, z1 + c, o.eaves - 0.75, o.eaves, p.trim);
}

// :219 A hipped slate roof over a rectangle: the ridge along its longer side.
inline void hipRoof(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double h, const Rgb& slate, double eave = 0.4) {
  const double w = x1 - x0 + 2 * eave;
  const double d = z1 - z0 + 2 * eave;
  const double i = std::min(w, d) / 2;
  roof(out, x0 - eave, x1 + eave, z0 - eave, z1 + eave, y, h, w >= d ? i : i - 0.001, w >= d ? i - 0.001 : i, slate);
}

struct HipRidge { bool alongX; double c, t0, t1; };
// :230 The ridge of `hipRoof(x0,x1,z0,z1,..,eave)`.
inline HipRidge hipRidge(double x0, double x1, double z0, double z1, double eave = 0.4, double trim = 0) {
  const double w = x1 - x0 + 2 * eave, d = z1 - z0 + 2 * eave;
  const bool alongX = w >= d;
  const double half = std::fabs(w - d) / 2;
  const double m = alongX ? (x0 + x1) / 2 : (z0 + z1) / 2;
  const double h = std::max(half - trim, 0.0);
  return {alongX, alongX ? (z0 + z1) / 2 : (x0 + x1) / 2, m - h, m + h};
}

struct PavOpts { std::optional<double> top; double cap = 0; bool crest = true; };  // :244 (cap 0 = none)
// :243 A steep French pavilion roof: four steep slopes to a small flat top `top` across, crested; `cap` a small pyramid on it and a finial.
inline void pavilionRoof(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double h, const Pal& p, const PavOpts& o = {}) {
  const double w = x1 - x0;
  const double d = z1 - z0;
  const double top = o.top ? *o.top : std::min(w, d) * 0.3;
  roof(out, x0 - 0.35, x1 + 0.35, z0 - 0.35, z1 + 0.35, y, h, (w - top) / 2 + 0.35, (d - top) / 2 + 0.35, p.slate);
  const double cx = (x0 + x1) / 2;
  const double cz = (z0 + z1) / 2;
  if (o.crest) {
    // the lead crest round the flat
    for (double s : {-1.0, 1.0}) {
      box(out, cx, y + h + 0.3, cz + s * top / 2, top / 2, 0.3, 0.06, p.lead, FIXED);
      box(out, cx + s * top / 2, y + h + 0.3, cz, 0.06, 0.3, top / 2, p.lead, FIXED);
    }
  }
  if (o.cap != 0) {
    roof(out, cx - top / 2, cx + top / 2, cz - top / 2, cz + top / 2, y + h, o.cap, top / 2, top / 2, p.slate);
    prism(out, cx, cz, y + h + o.cap - 0.2, y + h + o.cap + 1.6, 0.12, 6, p.gold, FIXED, 0.03);
  }
}

struct SideOpts { std::optional<std::vector<F>> sides; std::optional<double> h; };  // :271

// :277 A balustrade round a rectangle (or along the sides named): a plinth, a rail, and pedestals every few metres.
inline void balustrade(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, const Pal& p, const SideOpts& o = {}) {
  const double h = o.h ? *o.h : 1.1;
  const std::vector<F> sides = o.sides ? *o.sides : std::vector<F>(ALL.begin(), ALL.end());
  for (F f : sides) {
    const bool along = f == Face::mz || f == Face::pz;
    const double t0 = along ? x0 : z0;
    const double t1 = along ? x1 : z1;
    const double plane = f == Face::mz ? z0 : f == Face::pz ? z1 : f == Face::mx ? x0 : x1;
    auto seg = [&](double a, double b, double ya, double yb, double d) {
      if (along) block(out, a, b, plane - d, plane + d, ya, yb, p.trim);
      else block(out, plane - d, plane + d, a, b, ya, yb, p.trim);
    };
    seg(t0, t1, y, y + 0.22, 0.28);
    seg(t0, t1, y + h - 0.18, y + h, 0.3);
    // the balusters as a row of thin shafts, close enough to read as a balustrade from the street
    const int n = (int)std::max(2.0, jsRound((t1 - t0) / 0.55));
    for (int i = 0; i <= n; i++) {
      const double t = t0 + ((t1 - t0) * i) / n;
      if (i % 6 == 0) seg(t - 0.25, t + 0.25, y + 0.22, y + h - 0.18, 0.27);
      else seg(t - 0.08, t + 0.08, y + 0.22, y + h - 0.18, 0.1);
    }
  }
}

// :271 A flat roof behind a balustrade: the leads, the balustrade's plinth, posts and rail round the edge.
inline void terrace(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, const Pal& p, const SideOpts& o = {}) {
  block(out, x0, x1, z0, z1, y - 0.05, y, p.lead);
  balustrade(out, x0, x1, z0, z1, y, p, o);
}

// :264 A mansard: a steep lower slope `h1` up to a break, a low hipped top `h2` over it.
inline void mansard(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double h1, double h2, const Rgb& slate, double inset = 1.6) {
  roof(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, y, h1, inset + 0.3, inset + 0.3, slate);
  hipRoof(out, x0 + inset, x1 - inset, z0 + inset, z1 - inset, y + h1, h2, shade(slate, 0.92), 0);
}

struct DormOpts { std::optional<double> w, h; bool round = false; std::optional<int> every; std::optional<double> set; };  // :303
// :302 Dormers along a roof's face: stone lucarnes (a window with a pediment, or round-headed) standing on the eaves.
inline void dormers(MeshBuilder& out, F f, double plane, double t0, double t1, double y, double bay, const Pal& p, const DormOpts& o = {}) {
  const double w = o.w ? *o.w : 1.5;
  const double h = o.h ? *o.h : 2.3;
  const double set = o.set ? *o.set : 0.5;
  const double len = t1 - t0;
  const double n = std::max(1.0, jsRound((len - 1.2) / bay));
  const double step = (len - 1.2) / n;
  for (int i = 0; i < n; i += (o.every ? *o.every : 1)) {
    const double t = t0 + 0.6 + step * (i + 0.5);
    // the dormer's face, set back `set` into the roof from the wall below, and its cheeks back into the slope
    const double pl = plane + (f == Face::mz || f == Face::mx ? set : -set);
    slabOn(out, f, pl, t - w / 2 - 0.25, t + w / 2 + 0.25, y, y + h, 0, p.trim, 1.8);
    rectOn(out, f, pl, t - w / 2, t + w / 2, y + 0.3, y + h - 0.3, p.glass, 0.04);
    if (o.round) archOn(out, f, pl, t, y + h - 0.6, w + 0.5, 0.9, p.trim, 0.05);
    else pedimentOn(out, f, pl, t - w / 2 - 0.35, t + w / 2 + 0.35, y + h, 0.75, 0.05, p.trim);
  }
}

// :322 Paired columns (or pilasters) on a face at t, from y0 to y1: two slim shafts with a plinth and capital.
inline void pairOn(MeshBuilder& out, F f, double plane, double t, double y0, double y1, double r, const Rgb& c, double gap = 1.1) {
  for (double s : {-1.0, 1.0}) {
    const V3 xz = at(f, plane, t + s * gap / 2, 0, r + 0.05);
    const double x = xz[0], z = xz[2];
    prism(out, x, z, y0 + 0.4, y1 - 0.4, r, 8, c, FIXED);
    box(out, x, y0 + 0.2, z, r + 0.12, 0.2, r + 0.12, c, FIXED);
    box(out, x, y1 - 0.2, z, r + 0.14, 0.2, r + 0.14, c, FIXED);
  }
}

// :332 A clock face on a face: a gilt-ringed dial.
inline void clockOn(MeshBuilder& out, F f, double plane, double t, double y, double r, const Pal& p) {
  const int n = 12;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    out.quad({{at(f, plane, t, y, 0.12), at(f, plane, t + jsCos(a0) * r, y + jsSin(a0) * r, 0.12),
               at(f, plane, t + jsCos(a1) * r, y + jsSin(a1) * r, 0.12), at(f, plane, t, y, 0.12)}}, NORMAL(f), UVQ, {0.92, 0.9, 0.84}, FIXED);
    out.quad({{at(f, plane, t + jsCos(a0) * r, y + jsSin(a0) * r, 0.13), at(f, plane, t + jsCos(a0) * (r + 0.25), y + jsSin(a0) * (r + 0.25), 0.13),
               at(f, plane, t + jsCos(a1) * (r + 0.25), y + jsSin(a1) * (r + 0.25), 0.13), at(f, plane, t + jsCos(a1) * r, y + jsSin(a1) * r, 0.13)}}, NORMAL(f), UVQ, p.gold, FIXED);
  }
  rectOn(out, f, plane, t - 0.05, t + 0.05, y, y + r * 0.8, p.dark, 0.15);
  rectOn(out, f, plane, t - 0.05, t + r * 0.55, y - 0.05, y + 0.05, p.dark, 0.15);
}

// :347 A statue on a pedestal: a pale figure as a slim mass, for the skyline of a balustrade.
inline void statue(MeshBuilder& out, double x, double z, double y, double h, const Rgb& c) {
  box(out, x, y + 0.35, z, 0.45, 0.35, 0.45, c, FIXED);
  prism(out, x, z, y + 0.7, y + 0.7 + h * 0.72, 0.32, 6, c, FIXED, 0.24);
  prism(out, x, z, y + 0.7 + h * 0.72, y + 0.7 + h, 0.17, 6, c, FIXED, 0.12);
}

// :357 A curved dome over a square plan (a dome a l'imperiale): its slopes stepped in a quarter-round, each band a truncated hip.
inline void squareDome(MeshBuilder& out, double cx, double cz, double y0, double hw, double h, const Rgb& c, int bands = 6, double hz = NAN) {
  if (std::isnan(hz)) hz = hw;
  for (int k = 0; k < bands; k++) {
    const double a0 = ((double)k / bands) * M_PI / 2;
    const double a1 = ((double)(k + 1) / bands) * M_PI / 2;
    const double w0 = jsCos(a0);
    const double w1 = std::max(0.06, jsCos(a1));
    const double ya = y0 + jsSin(a0) * h;
    const double yb = y0 + jsSin(a1) * h;
    roof(out, cx - hw * w0, cx + hw * w0, cz - hz * w0, cz + hz * w0, ya, yb - ya, hw * (w0 - w1), hz * (w0 - w1), c);
  }
}

// :372 [x, z, x, z, ...] as points.
inline Ring pts(const std::vector<double>& a) {
  Ring r;
  for (size_t i = 0; i < a.size() / 2; i++) r.push_back({a[2 * i], a[2 * i + 1]});
  return r;
}

// :374
inline double signedArea(const Ring& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const P2& p = r[i]; const P2& q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  return a / 2;
}

// :387 A PASSAGE through a plan: its centreline a->b from one face to the other, its half-width and the crown of its arch.
struct Opening { P2 a, b; double half, top; };

// :390 tunables for the openings
struct OpeningTune { double band, proud, clear, spring, vaultShade; };
inline constexpr OpeningTune OPENING{0.4, 0.08, 0.4, 0.7, 0.55};

struct Span { double u0, u1, uc, hs, top; };
// :393 Where the openings cross the wall a->b: each as its span along the wall.
inline std::vector<Span> openingSpans(const P2& a, const P2& b, const std::vector<Opening>& ops) {
  const double L = jsHypot({b.x - a.x, b.z - a.z});
  if (L < 1e-6) return {};
  const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
  std::vector<Span> out;
  for (const Opening& op : ops) {
    const double len = jsHypot({op.b.x - op.a.x, op.b.z - op.a.z});
    const double dx = (op.b.x - op.a.x) / len, dz = (op.b.z - op.a.z) / len;
    const double den = dx * tz - dz * tx;
    if (std::fabs(den) < 0.2) continue;  // the way runs along this wall, not through it
    // the passage line op.a + d*s + m*k meets the wall line a + t*u: u for the centre and each side
    auto hit = [&](double k) -> std::pair<double, double> {
      const double px = op.a.x - dz * k - a.x, pz = op.a.z + dx * k - a.z;
      return {(px * tz - pz * tx) / -den, (px * dz - pz * dx) / -den};
    };
    const auto c = hit(0);
    if (c.first < -1 || c.first > len + 1) continue;
    const double s0 = hit(-op.half).second, s1 = hit(op.half).second;
    const double uc = (s0 + s1) / 2, hs = std::fabs(s1 - s0) / 2;
    if (c.second < -hs || c.second > L + hs) continue;
    const double u0 = std::max(0.0, uc - hs), u1 = std::min(L, uc + hs);
    if (u1 - u0 > 0.01) out.push_back({u0, u1, uc, hs, op.top});
  }
  std::stable_sort(out.begin(), out.end(), [](const Span& p, const Span& q) { return p.u0 < q.u0; });
  return out;
}

// :420 A wall `L` long and `eaves` high with arched openings cut through it, a stone surround round each.
inline void archedWall(MeshBuilder& out, const std::function<V3(double, double, double)>& P, const V3& n, double L, double eaves,
                       const std::vector<Span>& spans, const Pal& p) {
  auto solid = [&](double u0, double u1, double y0, double d, const Rgb& c, double y1) {
    if (u1 - u0 > 0.005) out.quad({{P(u0, y0, d), P(u1, y0, d), P(u1, y1, d), P(u0, y1, d)}}, n, UVQ, c, FIXED);
  };
  double u = 0;
  for (const Span& sp : spans) {
    solid(u, sp.u0, 0, 0, p.stone, eaves);
    const double spring = sp.top * OPENING.spring;
    auto yAt = [&](double v) -> double { const double s = std::min(1.0, std::fabs(v - sp.uc) / sp.hs); return spring + std::sqrt(1 - s * s) * (sp.top - spring); };
    const int k = 12;
    for (int i = 0; i < k; i++) {
      const double v0 = sp.u0 + ((sp.u1 - sp.u0) * i) / k, v1 = sp.u0 + ((sp.u1 - sp.u0) * (i + 1)) / k;
      out.quad({{P(v0, yAt(v0), 0), P(v1, yAt(v1), 0), P(v1, eaves, 0), P(v0, eaves, 0)}}, n, UVQ, p.stone, FIXED);
      // the surround's arch band, just proud of the face
      out.quad({{P(v0, yAt(v0), OPENING.proud), P(v1, yAt(v1), OPENING.proud), P(v1, yAt(v1) + OPENING.band, OPENING.proud), P(v0, yAt(v0) + OPENING.band, OPENING.proud)}}, n, UVQ, p.trim, FIXED);
    }
    // the jambs, where the span's side lies on this wall
    if (sp.uc - sp.hs >= 0) solid(std::max(0.0, sp.uc - sp.hs - OPENING.band), sp.uc - sp.hs, 0, OPENING.proud, p.trim, spring);
    if (sp.uc + sp.hs <= L) solid(sp.uc + sp.hs, std::min(L, sp.uc + sp.hs + OPENING.band), 0, OPENING.proud, p.trim, spring);
    u = sp.u1;
  }
  solid(u, L, 0, 0, p.stone, eaves);
}

// :447 The lining of a passage between its two faces: side walls to the springing and a barrel over, facing in, in shadow.
inline void passageVault(MeshBuilder& out, const Opening& op, const Pal& p) {
  const double len = jsHypot({op.b.x - op.a.x, op.b.z - op.a.z});
  const double dx = (op.b.x - op.a.x) / len, dz = (op.b.z - op.a.z) / len;
  const double mx = -dz, mz = dx;
  const Rgb dark = shade(p.stone, OPENING.vaultShade);
  const double spring = op.top * OPENING.spring;
  auto at_ = [&](double s, double o, double y) -> V3 { return {op.a.x + dx * s + mx * o, y, op.a.z + dz * s + mz * o}; };
  // (carried 0.3 m past each end: OSM's nodes sit on the outline, and the walls there are cut obliquely)
  const double s0 = -0.3, s1 = len + 0.3;
  for (double side : {-1.0, 1.0}) out.quad({{at_(s0, side * op.half, 0), at_(s1, side * op.half, 0), at_(s1, side * op.half, spring), at_(s0, side * op.half, spring)}}, {-mx * side, 0, -mz * side}, UVQ, dark, FIXED);
  const int seg = 8;
  for (int i = 0; i < seg; i++) {
    const double a0 = M_PI * ((double)i / seg), a1 = M_PI * ((double)(i + 1) / seg);
    const double o0 = -jsCos(a0) * op.half, o1 = -jsCos(a1) * op.half;
    const double y0 = spring + jsSin(a0) * (op.top - spring), y1 = spring + jsSin(a1) * (op.top - spring);
    out.quad({{at_(s0, o0, y0), at_(s0, o1, y1), at_(s1, o1, y1), at_(s1, o0, y0)}}, {0, -1, 0}, UVQ, dark, FIXED);
  }
}

// :474 (frames/dormers default true)
struct ExtrudeOpts {
  double eaves = 0;
  std::vector<Storey> storeys;
  double bay = 0;
  std::optional<double> win, rise, inset;
  std::optional<bool> frames, dormers;
  std::vector<Opening> openings;
};
// :474 A plan EXTRUDED: an outline and its courtyards, walls up to `eaves` with windows in each storey, a cornice, and a mansard.
inline void extrude(MeshBuilder& out, const std::vector<Ring>& rings, const Pal& p, const ExtrudeOpts& o) {
  std::vector<Ring> fixed;
  for (size_t i = 0; i < rings.size(); i++) {
    const Ring& r = rings[i];
    if ((signedArea(r) > 0) == (i == 0)) fixed.push_back(r);
    else fixed.push_back(Ring(r.rbegin(), r.rend()));
  }
  const double rise = o.rise ? *o.rise : 3.2;
  const double inset = o.inset ? *o.inset : 1.3;
  const double win = o.win ? *o.win : 1.5;
  std::vector<Ring> inner;
  for (const Ring& r : fixed) inner.push_back(offsetRing(r, -inset));
  for (size_t k = 0; k < fixed.size(); k++) {
    const Ring& r = fixed[k];
    for (size_t i = 0; i < r.size(); i++) {
      const EdgeAt e = edgeAt(r, (int)i);
      auto P = [&](double u, double y, double d) -> V3 { return {e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
      const V3 n{e.nx, 0, e.nz};
      const std::vector<Span> spans = openingSpans(e.a, e.b, o.openings);
      if (spans.empty()) out.quad({{P(0, 0, 0), P(e.L, 0, 0), P(e.L, o.eaves, 0), P(0, o.eaves, 0)}}, n, UVQ, p.stone, FIXED);
      else archedWall(out, P, n, e.L, o.eaves, spans, p);
      // the cornice, and the mansard's skirt from the wall's head to the offset line
      boxAlong(out, e.mid.x + e.nx * 0.15, o.eaves - 0.35, e.mid.z + e.nz * 0.15, e.L / 2 + 0.2, 0.35, 0.45, e.heading, p.trim);
      const P2 ia = inner[k][i];
      const P2 ib = inner[k][(i + 1) % r.size()];
      out.quad({{{e.a.x, o.eaves, e.a.z}, {e.b.x, o.eaves, e.b.z}, {ib.x, o.eaves + rise, ib.z}, {ia.x, o.eaves + rise, ia.z}}},
               {e.nx * 0.9, inset / jsHypot({inset, rise}), e.nz * 0.9}, UVQ, p.slate, FIXED);
      if (e.L < 3) continue;
      const double nb = std::max(1.0, jsRound((e.L - 1.2) / o.bay));
      const double step = (e.L - 1.2) / nb;
      auto q = [&](double u0, double u1, double y0, double y1, double d, const Rgb& c) {
        out.quad({{P(u0, y0, d), P(u1, y0, d), P(u1, y1, d), P(u0, y1, d)}}, n, UVQ, c, FIXED);
      };
      for (int j = 0; j < nb; j++) {
        const double u = 0.6 + step * (j + 0.5);
        for (const Storey& s : o.storeys) {
          const double sill = s.y + (s.sill ? *s.sill : 0.9);
          bool skip = false;
          for (const Span& sp : spans) if (sill < sp.top + OPENING.clear && u + win / 2 + 0.2 > sp.u0 - OPENING.band && u - win / 2 - 0.2 < sp.u1 + OPENING.band) { skip = true; break; }
          if (skip) continue;
          if (!o.frames || *o.frames) q(u - win / 2 - 0.2, u + win / 2 + 0.2, sill - 0.18, sill + s.h + 0.16, 0.05, p.trim);
          q(u - win / 2, u + win / 2, sill, sill + s.h, 0.09, p.glass);
        }
        // a dormer in every other bay
        if ((!o.dormers || *o.dormers) && j % 2 == 0 && step > 2.2) {
          const double yd = o.eaves + rise * 0.15;
          const double dz = inset * 0.15;
          boxAlong(out, e.a.x + e.tx * u - e.nx * (0.7 - dz), yd + 0.9, e.a.z + e.tz * u - e.nz * (0.7 - dz), 0.65, 0.9, 0.7, e.heading, p.trim);
          q(u - 0.4, u + 0.4, yd + 0.25, yd + 1.5, dz + 0.03, p.glass);
        }
      }
    }
  }
  capPolygonWithHoles(out, inner, o.eaves + rise, shade(p.slate, 0.9), FIXED);
}

// :526 A SLAB over any outline (a portico's roof, a terrace, an attic band): the top and the soffit capped, the edges walled.
inline void slab(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, std::optional<Rgb> soffitOpt = std::nullopt) {
  const Rgb soffit = soffitOpt ? *soffitOpt : shade(c, 0.72);
  capPolygonWithHoles(out, {ring}, y1, c, FIXED);
  capPolygonWithHoles(out, {ring}, y0, soffit, FIXED);
  const Ring r = signedArea(ring) > 0 ? ring : Ring(ring.rbegin(), ring.rend());
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    out.quad({{{e.a.x, y0, e.a.z}, {e.b.x, y0, e.b.z}, {e.b.x, y1, e.b.z}, {e.a.x, y1, e.a.z}}}, {e.nx, 0, e.nz}, UVQ, c, FIXED);
  }
}

// :542 A WALL WITH REAL OPENINGS: the plane z = `z` facing -z, x0..x1 x y0..top, with round-headed openings at `centres`, each `w` wide
// and `h` from y0 to its crown, cut back `depth` to a dark panel. `back` empty leaves it open, for a passage that goes through.
inline void arcade(MeshBuilder& out, double z, double x0, double x1, double y0, double top, const std::vector<double>& centres, double w, double h,
                   double depth, const Rgb& c, const Rgb& soffit, const std::optional<Rgb>& back, int n = 8) {
  const V3 N{0, 0, -1};
  auto quad = [&](const V3& a, const V3& b, const V3& cc, const V3& d, const V3& nn, const Rgb& col) {
    out.quad({{a, b, cc, d}}, nn, UVQ, col, FIXED);
  };
  const double r = w / 2;
  const double spring = y0 + h - r;
  double px = x0;
  std::vector<double> sorted = centres;
  std::sort(sorted.begin(), sorted.end());
  for (double cx : sorted) {
    if (cx - r > px) quad({px, y0, z}, {cx - r, y0, z}, {cx - r, top, z}, {px, top, z}, N, c);
    // the jambs
    quad({cx - r, y0, z}, {cx - r, y0, z + depth}, {cx - r, spring, z + depth}, {cx - r, spring, z}, {1, 0, 0}, soffit);
    quad({cx + r, y0, z + depth}, {cx + r, y0, z}, {cx + r, spring, z}, {cx + r, spring, z + depth}, {-1, 0, 0}, soffit);
    if (back) quad({cx - r, y0, z + depth}, {cx + r, y0, z + depth}, {cx + r, spring, z + depth}, {cx - r, spring, z + depth}, N, *back);
    for (int i = 0; i < n; i++) {
      const double a0 = M_PI - ((double)i / n) * M_PI, a1 = M_PI - ((double)(i + 1) / n) * M_PI;
      const double x_0 = cx + jsCos(a0) * r, x_1 = cx + jsCos(a1) * r;
      const double y_0 = spring + jsSin(a0) * r, y_1 = spring + jsSin(a1) * r;
      // what stands over the arch, up to the top of the wall
      quad({x_0, y_0, z}, {x_1, y_1, z}, {x_1, top, z}, {x_0, top, z}, N, c);
      // the soffit, and the panel behind
      const double am = (a0 + a1) / 2;
      quad({x_1, y_1, z}, {x_0, y_0, z}, {x_0, y_0, z + depth}, {x_1, y_1, z + depth}, {-jsCos(am), -jsSin(am), 0}, soffit);
      if (back) quad({x_0, y_0, z + depth}, {x_1, y_1, z + depth}, {cx, spring, z + depth}, {cx, spring, z + depth}, N, *back);
    }
    px = cx + r;
  }
  if (x1 > px) quad({px, y0, z}, {x1, y0, z}, {x1, top, z}, {px, top, z}, N, c);
}

// :574 The moulded band round an arch on a -z face: between radii r0 and r1 about (cx, yc), `d` proud, a keystone at its head.
inline void archRing(MeshBuilder& out, double z, double cx, double yc, double r0, double r1, double d, const Rgb& c, std::optional<Rgb> keyOpt = std::nullopt, int n = 10) {
  const Rgb key = keyOpt ? *keyOpt : c;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI, a1 = ((double)(i + 1) / n) * M_PI;
    auto P = [&](double a, double r, double zz) -> V3 { return {cx + jsCos(a) * r, yc + jsSin(a) * r, zz}; };
    out.quad({{P(a0, r0, z - d), P(a1, r0, z - d), P(a1, r1, z - d), P(a0, r1, z - d)}}, {0, 0, -1}, UVQ, c, FIXED);
    const double am = (a0 + a1) / 2;
    out.quad({{P(a0, r1, z - d), P(a1, r1, z - d), P(a1, r1, z), P(a0, r1, z)}}, {jsCos(am), jsSin(am), 0}, UVQ, shade(c, 1.02), FIXED);
  }
  block(out, cx - (r1 - r0) * 0.45, cx + (r1 - r0) * 0.45, z - d - 0.12, z, yc + r0 - 0.1, yc + r1 + 0.2, key);
}

}  // namespace palaces
}  // namespace geo
