// lmT15: the termini's shared kit, landmarks/paris/stations/{front,shed}.ts, mansard (gare-de-lyon.ts:22) and rake (parts.ts:870),
// line-by-line in geo::stations_ts. Tags `// front.ts:N`, `// shed.ts:N`. The data tables are paris_stations_data.hpp (generated).
// `sign` (engraved) is a real sign() on out.signs (signage.hpp). out.grounds is kept.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "signage.hpp"
#include "paris_stations_data.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_tan.hpp"

namespace geo {
namespace stations_ts {

constexpr double FIXED = 0;
constexpr double INF = std::numeric_limits<double>::infinity();
inline const std::array<V2, 4> UV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// Math.min(...xs) / Math.max(...xs)
inline double minOf(const std::vector<double>& xs) { double m = INF; for (double v : xs) m = jsMin(m, v); return m; }
inline double maxOf(const std::vector<double>& xs) { double m = -INF; for (double v : xs) m = jsMax(m, v); return m; }

// parts.ts:870 rake (only what the kit uses: the walls and the cap; `edge` may be empty)
struct RakeOpts { std::optional<double> angle, lean; std::optional<Rgb> colour; std::string material; std::optional<Rgb> roof; };
inline Ring rake(MeshBuilder& out, const Ring& ring, const std::vector<int>& edge, double y0, double y1, const RakeOpts& opts = {}) {
  const int n = (int)ring.size();
  std::vector<int> edges;
  for (int i : edge) edges.push_back(((i % n) + n) % n);
  auto has = [&](int i) { return std::find(edges.begin(), edges.end(), i) != edges.end(); };
  const Rgb colour = opts.colour ? *opts.colour : Rgb{0.8, 0.78, 0.74};
  const double tag = surfaceTag(opts.material.empty() ? "concrete" : opts.material);
  const double d = opts.lean ? *opts.lean : jsTan(((opts.angle ? *opts.angle : 12) * M_PI) / 180) * (y1 - y0);
  struct Ln { double px, pz, tx, tz; };
  std::vector<Ln> lines;
  for (int i = 0; i < n; i++) {
    const EdgeAt e = edgeAt(ring, i);
    const double o = has(i) ? d : 0;
    lines.push_back({e.a.x + e.nx * o, e.a.z + e.nz * o, e.tx, e.tz});
  }
  Ring top;
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i];
    const Ln& l0 = lines[(i - 1 + n) % n];
    const Ln& l1 = lines[i];
    const double det = l0.tx * l1.tz - l0.tz * l1.tx;
    if (std::fabs(det) < 1e-6) { top.push_back({p.x + (has(i) ? l1.px - ring[i].x : 0), p.z}); continue; }
    const double s = ((l1.px - l0.px) * l1.tz - (l1.pz - l0.pz) * l1.tx) / det;
    top.push_back({l0.px + l0.tx * s, l0.pz + l0.tz * s});
  }
  for (int i = 0; i < n; i++) {
    const int j = (i + 1) % n;
    const P2 a = ring[i], b = ring[j], A = top[i], B = top[j];
    const double e1[3] = {b.x - a.x, 0, b.z - a.z};
    const double e2[3] = {A.x - a.x, y1 - y0, A.z - a.z};
    const double nx = e1[1] * e2[2] - e1[2] * e2[1];
    const double ny = e1[2] * e2[0] - e1[0] * e2[2];
    const double nz = e1[0] * e2[1] - e1[1] * e2[0];
    const double l = jsOr1(jsHypot({nx, ny, nz}));
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{B.x, y1, B.z}, V3{A.x, y1, A.z}}, {-nx / l, -ny / l, -nz / l}, UV, colour, tag);
  }
  if (opts.roof) capPolygon(out, top, y1, *opts.roof, tag);
  return top;
}

// ---------------------------------------------------------------- front.ts

// front.ts:21
inline Ring ringOf(const Fit& fit) {
  if (fit.ring && fit.ring->size() >= 3) return *fit.ring;
  return {{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
}

// front.ts:31
struct BodyOpts { std::optional<double> roofRise; bool plainFront = false; };
inline void body(MeshBuilder& out, const Ring& ring, double eaves, const TowerFace& face, const Rgb& roofC, const BodyOpts& opts = {}) {
  std::vector<int> front, rest;
  for (int i = 0; i < (int)ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    (opts.plainFront && (b.x - a.x) / L > 0.9 ? front : rest).push_back(i);
  }
  faceBand(out, ring, 0, eaves, face, &rest);
  if (!front.empty()) {
    TowerFace f; f.kind = FaceKind::blank; f.wall = face.wall; f.material = face.material.empty() ? "ashlar" : face.material;
    faceBand(out, ring, 0, eaves, f, &front);
  }
  capPolygon(out, ring, eaves, roofC, surfaceTag("metal"));
  if (opts.roofRise && *opts.roofRise != 0) {  // front.ts:44
    TowerFace f; f.kind = FaceKind::blank; f.wall = shade(face.wall, 0.9); f.material = "ashlar";
    faceBand(out, ring, eaves, eaves + *opts.roofRise, f);
    capPolygon(out, ring, eaves + *opts.roofRise, roofC, surfaceTag("metal"));
  }
}

// front.ts:52
inline double frontAt(const Ring& ring, double x) {
  double best = INF;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L < 0.5 || (b.x - a.x) / L < 0.8) continue;
    if (x < jsMin(a.x, b.x) - 0.01 || x > jsMax(a.x, b.x) + 0.01) continue;
    const double z = a.z + ((x - a.x) * (b.z - a.z)) / (b.x - a.x);
    best = jsMin(best, z);
  }
  return best;
}

// front.ts:66
inline void statue(MeshBuilder& out, double x, double y, double z, double h, const Rgb& c, bool pedestal = true) {
  const double ASHLAR = surfaceTag("ashlar");
  double y0 = y;
  if (pedestal) { box(out, x, y + h * 0.09, z, h * 0.17, h * 0.09, h * 0.17, shade(c, 0.92), FIXED); y0 += h * 0.18; }
  prism(out, x, z, y0, y0 + h * 0.6, h * 0.17, 8, c, ASHLAR, h * 0.12);
  prism(out, x, z, y0 + h * 0.6, y0 + h * 0.78, h * 0.13, 8, c, ASHLAR, h * 0.1);
  prism(out, x, z, y0 + h * 0.78, y0 + h * 0.8, h * 0.05, 6, c, ASHLAR, h * 0.05);
  prism(out, x, z, y0 + h * 0.8, y0 + h * 0.96, h * 0.075, 7, c, ASHLAR, h * 0.06);
  prism(out, x, z, y0 + h * 0.96, y0 + h, h * 0.065, 7, shade(c, 0.95), ASHLAR, h * 0.05);
  box(out, x + h * 0.17, y0 + h * 0.4, z - h * 0.06, h * 0.035, h * 0.16, h * 0.13, shade(c, 0.95), FIXED);
}

// front.ts:79
inline void archBand(MeshBuilder& out, double plane, double cx, double yc, double r0, double r1, const Rgb& c, int n = 16) {
  const double ASHLAR = surfaceTag("ashlar");
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI, a1 = ((double)(i + 1) / n) * M_PI;
    out.quad({V3{cx + jsCos(a0) * r0, yc + jsSin(a0) * r0, plane}, V3{cx + jsCos(a1) * r0, yc + jsSin(a1) * r0, plane},
              V3{cx + jsCos(a1) * r1, yc + jsSin(a1) * r1, plane}, V3{cx + jsCos(a0) * r1, yc + jsSin(a0) * r1, plane}},
             {0, 0, -1}, UV, c, ASHLAR);
  }
  box(out, cx, yc + (r0 + r1) / 2, plane - 0.15, (r1 - r0) * 0.35, (r1 - r0) * 0.6, 0.15, shade(c, 1.04), FIXED);
}

// front.ts:94
struct GlazedArchOpts { std::optional<double> pitch; std::optional<std::vector<double>> transoms; bool fan = false; };
inline void glazedArch(MeshBuilder& out, double plane, double cx, double y0, double w, double h, const Rgb& glass, const Rgb& bars,
                       const GlazedArchOpts& opts = {}) {
  archedPane(out, plane, cx, y0, w, h, glass);
  const double r = w / 2, yc = y0 + h - r;
  auto top = [&](double x) { return yc + std::sqrt(jsMax(0, r * r - std::pow(x - cx, 2))); };
  const double pitch = opts.pitch ? *opts.pitch : 2.4;
  const double n = jsMax(2, jsRound(w / pitch));
  if (opts.fan) {
    for (int k = 1; k < n; k++) {
      const double a = (k / n) * M_PI;
      beam(out, {cx, yc, plane - 0.1}, {cx + jsCos(a) * r, yc + jsSin(a) * r, plane - 0.1}, 0.09, bars);
    }
    if (yc - y0 > 0.5) for (int k = 1; k < n; k++) { const double x = cx - r + (w * k) / n; beam(out, {x, y0, plane - 0.1}, {x, yc, plane - 0.1}, 0.09, bars); }
  } else {
    for (int k = 1; k < n; k++) {
      const double x = cx - r + (w * k) / n;
      beam(out, {x, y0, plane - 0.1}, {x, top(x) - 0.1, plane - 0.1}, k % 2 ? 0.07 : 0.12, bars);
    }
  }
  const std::vector<double> ts = opts.transoms ? *opts.transoms : std::vector<double>{yc};
  for (double y : ts) {
    const double half = y <= yc ? r : std::sqrt(jsMax(0, r * r - std::pow(y - yc, 2)));
    beam(out, {cx - half, y, plane - 0.12}, {cx + half, y, plane - 0.12}, 0.11, bars);
  }
}

// front.ts:121
inline void pilaster(MeshBuilder& out, double x, double z, double y0, double y1, double w, const Rgb& c) {
  block(out, x - w / 2, x + w / 2, z - 0.45, z, y0, y1, c);
  for (double f : {-0.28, 0.0, 0.28}) pane(out, Face::mz, z - 0.45, x + f * w, y0 + 1.2, w * 0.08, y1 - y0 - 2.6, shade(c, 0.86), 0.02);
  block(out, x - w / 2 - 0.25, x + w / 2 + 0.25, z - 0.65, z, y0, y0 + 0.9, shade(c, 0.95));
  block(out, x - w / 2 - 0.35, x + w / 2 + 0.35, z - 0.75, z, y1 - 1.1, y1, shade(c, 1.03));
  for (int s : {-1, 1}) prism(out, x + s * (w / 2 + 0.1), z - 0.8, y1 - 0.95, y1 - 0.25, 0.32, 8, shade(c, 0.98), FIXED);
}

// front.ts:131
inline void colonnade(MeshBuilder& out, double x0, double x1, double z, double y0, double y1, int n, const Rgb& c, const Rgb& glass, double r = 0.55) {
  for (int i = 0; i < n; i++) {
    const double x = x0 + ((x1 - x0) * (i + 0.5)) / n;
    column(out, x, z - 1.2, y0, y1, r, c);
    if (i < n - 1) {
      const double xm = x0 + ((x1 - x0) * (i + 1)) / n;
      pane(out, Face::mz, z, xm, y0, (x1 - x0) / n - r * 2.4, (y1 - y0) * 0.92, glass);
    }
  }
}

// front.ts:144 engraved: a sign() on out.signs (signage.hpp); `w` 0 = absent (TS `...(w ? { w } : {})`)
inline void engraved(MeshBuilder& out, const std::string& text, double x, double y, double z, double h, double w = 0, const Rgb& colour = Rgb{0.28, 0.25, 0.2}) {
  SignSpec sp; sp.type = "flat"; sp.text = text; sp.h = h; sp.face = "roman"; sp.colour = colour; sp.tracking = 0.22; sp.lit = "none";
  if (w != 0 && !std::isnan(w)) sp.w = w;
  sign(out, sp, signPoint(x, y, z, SIGN_PI));  // front.ts:145
}

// front.ts:149
inline void frustum(MeshBuilder& out, double cx, double cz, double y0, double y1, double w0, double w1, const Rgb& c, double tag = FIXED,
                    std::optional<double> d0o = std::nullopt, std::optional<double> d1o = std::nullopt) {
  const double d0 = d0o ? *d0o : w0, d1 = d1o ? *d1o : w1;
  const double lo[4][2] = {{-w0, -d0}, {w0, -d0}, {w0, d0}, {-w0, d0}};
  const double hi[4][2] = {{-w1, -d1}, {w1, -d1}, {w1, d1}, {-w1, d1}};
  for (int i = 0; i < 4; i++) {
    const int j = (i + 1) % 4;
    const double mx = (lo[i][0] + lo[j][0]) / 2, mz = (lo[i][1] + lo[j][1]) / 2, L = jsOr1(jsHypot({mx, mz}));
    const double lean = (w0 - w1) / jsMax(0.01, y1 - y0);
    out.quad({V3{cx + lo[i][0], y0, cz + lo[i][1]}, V3{cx + lo[j][0], y0, cz + lo[j][1]}, V3{cx + hi[j][0], y1, cz + hi[j][1]}, V3{cx + hi[i][0], y1, cz + hi[i][1]}},
             {mx / L, lean, mz / L}, UV, c, tag);
  }
  if (w1 > 0.01) out.quad({V3{cx - w1, y1, cz - d1}, V3{cx + w1, y1, cz - d1}, V3{cx + w1, y1, cz + d1}, V3{cx - w1, y1, cz + d1}}, {0, 1, 0}, UV, c, tag);
}

// front.ts:164
inline Ring clipBox(const Ring& ring, double x0, double x1, double z0, double z1) {
  Ring r = ring;
  for (int side = 0; side < 4; side++) {
    auto inside = [&](const P2& p) { return side == 0 ? p.x >= x0 : side == 1 ? p.x <= x1 : side == 2 ? p.z >= z0 : p.z <= z1; };
    auto cut = [&](const P2& a, const P2& b) -> P2 {
      if (side == 0) return {x0, a.z + ((x0 - a.x) * (b.z - a.z)) / (b.x - a.x)};
      if (side == 1) return {x1, a.z + ((x1 - a.x) * (b.z - a.z)) / (b.x - a.x)};
      if (side == 2) return {a.x + ((z0 - a.z) * (b.x - a.x)) / (b.z - a.z), z0};
      return {a.x + ((z1 - a.z) * (b.x - a.x)) / (b.z - a.z), z1};
    };
    Ring o;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 a = r[i], b = r[(i + 1) % r.size()];
      if (inside(b)) { if (!inside(a)) o.push_back(cut(a, b)); o.push_back(b); } else if (inside(a)) o.push_back(cut(a, b));
    }
    r = o;
    if (r.size() < 3) return {};
  }
  Ring f;
  for (size_t i = 0; i < r.size(); i++) { const P2 p = r[i], q = r[(i + 1) % r.size()]; if (jsHypot({p.x - q.x, p.z - q.z}) > 0.05) f.push_back(p); }
  return f;
}

using ZAt = std::function<double(double)>;

// front.ts:191
struct RangeOpts { Rgb stone, glass; std::optional<double> pitch, arcade, eaves; bool dormers = false; std::optional<bool> paired; };
inline void range(MeshBuilder& out, double x0, double x1, const ZAt& zAt, const RangeOpts& o) {
  const Rgb stone = o.stone, glass = o.glass;
  const Rgb deep = shade(stone, 0.85), pale = shade(stone, 1.04);
  const double eaves = o.eaves ? *o.eaves : 20.5;
  const double arc = o.arcade ? *o.arcade : 9.6;
  const double bays = jsMax(2, jsRound((x1 - x0) / (o.pitch ? *o.pitch : 9.8)));
  const double bw = (x1 - x0) / bays;
  const bool unpaired = o.paired && !*o.paired;
  for (int i = 0; i < bays; i++) {
    const double xa = x0 + bw * i, xb = xa + bw, xm = (xa + xb) / 2;
    const double zf = zAt(xm);
    block(out, xa, xa + 1.4, zf - 0.6, zf, 0, arc, shade(stone, 0.96));
    block(out, xb - 1.4, xb, zf - 0.6, zf, 0, arc, shade(stone, 0.96));
    const double aw = jsMin(bw - 3.2, arc * 0.75);
    archedPane(out, zf - 0.05, xm, 0.4, aw, arc - 1, glass);
    archBand(out, zf - 0.08, xm, arc - 0.6 - aw / 2, aw / 2, aw / 2 + 0.6, pale, 12);
    block(out, xa, xb, zf - 0.9, zf, arc, arc + 1, deep);
    const double storeys = jsMax(1, std::floor((eaves - arc - 4.5) / 5));
    for (int s = 0; s < storeys; s++) {
      const double y = arc + 1.6 + s * 5.2;
      const std::vector<double> fs = unpaired ? std::vector<double>{0} : std::vector<double>{-0.22, 0.22};
      for (double f : fs) {
        const double w = unpaired ? bw * 0.42 : 1.7;
        if (s == 0) archedPane(out, zf - 0.06, xm + f * bw, y, w, 4.4, glass);
        else pane(out, Face::mz, zf - 0.06, xm + f * bw, y, w, 3.6, glass);
        block(out, xm + f * bw - w / 2 - 0.3, xm + f * bw + w / 2 + 0.3, zf - 0.5, zf, y - 0.4, y + 0.2, pale);
      }
    }
    pane(out, Face::mz, zf - 0.06, xm, eaves - 3.2, 1.3, 1.3, glass);
    block(out, xa, xb, zf - 1.2, zf, eaves - 1.3, eaves, deep);
    block(out, xa, xb, zf - 0.7, zf + 0.2, eaves, eaves + 1.1, pale);
    if (o.dormers) {
      const double zr = zf + 1.2;
      block(out, xm - 1.4, xm + 1.4, zr - 0.4, zr + 2.2, eaves, eaves + 3.9, stone);
      archedPane(out, zr - 0.43, xm, eaves + 0.5, 1.6, 2.6, glass);
      prism(out, xm, zr + 0.9, eaves + 3.9, eaves + 4.9, 1.6, 4, deep, FIXED, 0.2);
    }
  }
}

// front.ts:235
inline ZAt frontOr(const Ring& ring, double fallback) {
  return [ring, fallback](double x) { const double z = frontAt(ring, x); return std::isfinite(z) ? z : fallback; };
}

// ---------------------------------------------------------------- gare-de-lyon.ts:22 mansard (shared by four termini)
inline void mansard(MeshBuilder& out, const Ring& ring, double eaves, double top, const TowerFace& face, const Rgb& slate, double inset = 2.6,
                    const std::vector<int>& plain = {}) {
  const double METAL = surfaceTag("metal");
  std::vector<int> rest;
  for (int i = 0; i < (int)ring.size(); i++) if (std::find(plain.begin(), plain.end(), i) == plain.end()) rest.push_back(i);
  faceBand(out, ring, 0, eaves, face, &rest);
  if (!plain.empty()) { TowerFace f; f.kind = FaceKind::blank; f.wall = face.wall; f.material = "ashlar"; faceBand(out, ring, 0, eaves, f, &plain); }
  const Ring cor = offsetRing(ring, 0.6);
  if (cor.size() == ring.size()) {
    TowerFace f; f.kind = FaceKind::blank; f.wall = shade(face.wall, 0.9); f.material = "ashlar";
    faceBand(out, cor, eaves - 1.0, eaves - 0.12, f);
    capPolygon(out, cor, eaves - 0.12, shade(face.wall, 0.9), surfaceTag("ashlar"));
  }
  if (top <= eaves + 0.5) { capPolygon(out, ring, eaves, slate, METAL); return; }
  const Ring up = offsetRing(ring, -inset);
  if (up.size() != ring.size()) {
    capPolygon(out, ring, top, slate, METAL);
    TowerFace f; f.kind = FaceKind::blank; f.wall = slate; f.material = "metal";
    faceBand(out, ring, eaves, top, f);
    return;
  }
  for (size_t i = 0; i < ring.size(); i++) {
    const size_t j = (i + 1) % ring.size();
    const P2 a = ring[i], b = ring[j], c = up[j], d = up[i];
    const double ex = b.x - a.x, ez = b.z - a.z, L = jsOr1(jsHypot({ex, ez}));
    out.quad({V3{a.x, eaves, a.z}, V3{b.x, eaves, b.z}, V3{c.x, top, c.z}, V3{d.x, top, d.z}}, {ez / L * 0.9, 0.45, -ex / L * 0.9}, UV, slate, METAL);
  }
  capPolygon(out, up, top, shade(slate, 0.92), METAL);
}

// ---------------------------------------------------------------- shed.ts

// shed.ts:31
struct Span { double a = 0, b = 0; std::string kind; double eaves = 0, rise = 0; char high = 0; std::optional<double> z0, z1; };
struct ShedEnds { std::optional<bool> head, throat; };
// shed.ts:46
struct ShedSpec {
  std::vector<Span> spans;
  std::optional<Rgb> roof, glass, iron;
  std::optional<double> bay, glazed;
  std::optional<ShedEnds> ends;
  std::optional<double> snap;
  std::optional<Rgb> platform;
  bool fit = false;
};

// shed.ts:67
inline bool inside(const std::vector<Ring>& rings, double x, double z) {
  for (const Ring& r : rings) {
    int n = 0;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
      const P2 a = r[i], b = r[j];
      if ((a.z > z) != (b.z > z) && x < a.x + ((z - a.z) * (b.x - a.x)) / (b.z - a.z)) n++;
    }
    if (n % 2 == 1) return true;
  }
  return false;
}

constexpr double FIT_STEP = 1;
constexpr double FIT_IN = 0.4;
// shed.ts:81
inline std::optional<std::array<double, 2>> fitZ(const std::vector<Ring>& rings, double a, double b, double z0, double z1) {
  const double xs[3] = {a + FIT_IN, (a + b) / 2, b - FIT_IN};
  std::optional<std::array<double, 2>> best;
  std::optional<double> run;
  for (double z = z0; z <= z1 + 1e-6; z += FIT_STEP) {
    bool ok = true;
    for (double x : xs) if (!inside(rings, x, jsMin(z, z1))) { ok = false; break; }
    if (ok && !run) run = z;
    if ((!ok || z + FIT_STEP > z1 + 1e-6) && run) {
      const double end = ok ? jsMin(z, z1) : z - FIT_STEP;
      if (!best || end - *run > (*best)[1] - (*best)[0]) best = std::array<double, 2>{*run, end};
      run.reset();
    }
  }
  return best;
}

// shed.ts:96
inline std::optional<std::array<double, 2>> stripZ(const std::vector<Ring>& rings, double a, double b) {
  double z0 = INF, z1 = -INF;
  for (const Ring& r : rings) {
    for (size_t i = 0; i < r.size(); i++) {
      const P2 p = r[i], q = r[(i + 1) % r.size()];
      if (p.x >= a && p.x <= b) { z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
      for (double x : {a, b}) {
        if ((p.x - x) * (q.x - x) < 0) {
          const double z = p.z + ((x - p.x) * (q.z - p.z)) / (q.x - p.x);
          z0 = jsMin(z0, z); z1 = jsMax(z1, z);
        }
      }
    }
  }
  if (z1 > z0) return std::array<double, 2>{z0, z1};
  return std::nullopt;
}

// shed.ts:115
inline std::vector<std::array<double, 2>> platformsAt(const std::vector<Ring>& plats, double z) {
  std::vector<std::array<double, 2>> out;
  for (const Ring& r : plats) {
    std::vector<double> xs;
    for (size_t i = 0; i < r.size(); i++) {
      const P2 p = r[i], q = r[(i + 1) % r.size()];
      if ((p.z - z) * (q.z - z) < 0 || (p.z == z && q.z != z)) xs.push_back(p.x + ((z - p.z) * (q.x - p.x)) / jsOr1(q.z - p.z));
    }
    std::sort(xs.begin(), xs.end());
    for (size_t i = 0; i + 1 < xs.size(); i += 2) out.push_back({xs[i], xs[i + 1]});
  }
  return out;
}

// shed.ts:132
inline void platforms(MeshBuilder& out, const ShedData& data, const Rgb& colour = Rgb{0.7, 0.69, 0.66}) {
  for (const Ring& ring : data.platforms) {
    RakeOpts o; o.colour = Rgb{colour[0] * 0.8, colour[1] * 0.8, colour[2] * 0.8}; o.material = "concrete"; o.roof = colour;
    rake(out, ring, {}, 0, 0.76, o);
  }
}

// shed.ts:140
inline double profile(const Span& s, double x) {
  const double w = s.b - s.a;
  const double t = (x - s.a) / w;
  if (s.kind == "gable") return s.eaves + s.rise * (1 - std::fabs(2 * t - 1));
  if (s.kind == "arch") return s.eaves + s.rise * std::sqrt(jsMax(0, 1 - std::pow(2 * t - 1, 2)));
  if (s.kind == "lean") return s.eaves + s.rise * (s.high == 'a' ? 1 - t : t);
  return s.eaves + s.rise;
}

struct SecPt { double x, y; bool glass; };
// shed.ts:152
inline std::vector<SecPt> section(const Span& s, double glazed) {
  std::vector<SecPt> pts;
  const double w = s.b - s.a;
  auto at = [&](double t, bool glass) { pts.push_back({s.a + w * t, profile(s, s.a + w * t), glass}); };
  const double m = (1 - glazed) / 2;
  if (s.kind == "gable") {
    const double g0 = 0.5 * m, g1 = 0.5 - 0.5 * m * 0.6;
    at(0, false); at(g0, false); at(g1, true); at(0.5, false);
    at(1 - g1, false); at(1 - g0, true); at(1, false);
  } else if (s.kind == "arch") {
    const int n = 14;
    for (int k = 0; k <= n; k++) {
      const double t = (double)k / n;
      at(t, k > 0 && std::fabs(t - 1.0 / n / 2 - 0.5) < glazed / 2);
    }
  } else {
    at(0, false); at(m, false); at(1 - m, true); at(1, false);
  }
  return pts;
}

// shed.ts:180
inline void trainShed(MeshBuilder& out, const ShedData& data, const ShedSpec& spec) {
  const double METAL = surfaceTag("metal"), GLASS = surfaceTag("glass");
  const std::vector<Ring>& rings = data.sheds;
  const std::vector<Ring>& plats = data.platforms;
  for (const Ring& r : rings) out.grounds.push_back(r);  // shed.ts:184
  const Rgb roofC = spec.roof ? *spec.roof : Rgb{0.4, 0.43, 0.45};
  const Rgb glassC = spec.glass ? *spec.glass : Rgb{0.46, 0.56, 0.6};
  const Rgb iron = spec.iron ? *spec.iron : Rgb{0.2, 0.24, 0.25};
  const double bay = spec.bay ? *spec.bay : 9;
  const double glazed = spec.glazed ? *spec.glazed : 0.55;
  const ShedEnds ends = spec.ends ? *spec.ends : ShedEnds{false, true};
  const double snapW = spec.snap ? *spec.snap : 9;
  const double zMid = 0;
  auto snap = [&](double x, bool edge) {
    if (edge) return x;
    double best = x, d = snapW;
    for (double z : {zMid - data.hz * 0.3, zMid, zMid + data.hz * 0.3}) {
      for (const auto& iv : platformsAt(plats, z)) {
        const double c = (iv[0] + iv[1]) / 2;
        if (std::fabs(c - x) < d) { d = std::fabs(c - x); best = c; }
      }
    }
    return best;
  };
  std::vector<double> flat;
  for (const Span& s : spec.spans) { flat.push_back(s.a); flat.push_back(s.b); }
  const double lo = minOf(flat), hi = maxOf(flat);
  std::vector<Span> spans;
  for (const Span& s0 : spec.spans) { Span s = s0; s.a = snap(s0.a, s0.a <= lo + 0.5); s.b = snap(s0.b, s0.b >= hi - 0.5); spans.push_back(s); }

  for (const Span& s : spans) {
    const auto got = stripZ(rings, s.a, s.b);
    if (!got) continue;
    double z0 = jsMax((*got)[0], s.z0 ? *s.z0 : -INF), z1 = jsMin((*got)[1], s.z1 ? *s.z1 : INF);
    if (spec.fit) {
      const auto f = fitZ(rings, s.a, s.b, z0, z1);
      if (!f) continue;
      z0 = (*f)[0]; z1 = (*f)[1];
    }
    if (z1 - z0 < 4) continue;
    const std::vector<SecPt> sec = section(s, glazed);
    const double chunk = bay * 4;
    for (double za = z0; za < z1 - 0.01; za += chunk) {
      const double zb = jsMin(z1, za + chunk);
      for (size_t k = 0; k + 1 < sec.size(); k++) {
        const SecPt p = sec[k], q = sec[k + 1];
        const double nx = -(q.y - p.y), ny = q.x - p.x;
        const double L = jsOr1(jsHypot({nx, ny}));
        const bool g = q.glass;
        out.quad({V3{p.x, p.y, za}, V3{q.x, q.y, za}, V3{q.x, q.y, zb}, V3{p.x, p.y, zb}}, {nx / L, std::fabs(ny / L), 0}, UV, g ? glassC : roofC, g ? GLASS : METAL);
      }
    }
    if (s.kind == "gable") {  // shed.ts:234
      const double m = (s.a + s.b) / 2, y = s.eaves + s.rise, w = jsMin(2.4, (s.b - s.a) * 0.06);
      box(out, m, y + 0.55, (z0 + z1) / 2, w, 0.55, (z1 - z0) / 2 - 0.5, Rgb{0.16, 0.18, 0.19}, FIXED);
      box(out, m, y + 1.15, (z0 + z1) / 2, w + 0.5, 0.06, (z1 - z0) / 2 - 0.4, roofC, METAL);
    }
    const double n = jsMax(2, jsRound((z1 - z0) / bay));  // shed.ts:240
    for (int i = 0; i <= n; i++) {
      const double z = z0 + ((z1 - z0) * i) / n;
      for (size_t k = 0; k + 1 < sec.size(); k++) beam(out, {sec[k].x, sec[k].y - 0.35, z}, {sec[k + 1].x, sec[k + 1].y - 0.35, z}, 0.16, iron);
      if (s.kind != "flat") beam(out, {s.a, s.eaves - 0.2, z}, {s.b, s.eaves - 0.2, z}, 0.06, iron);
      if (s.kind == "gable" || s.kind == "arch") {
        const double m = (s.a + s.b) / 2;
        beam(out, {m, s.eaves - 0.2, z}, {m, s.eaves + s.rise - 0.4, z}, 0.06, iron);
        for (double f : {0.25, 0.75}) beam(out, {s.a + (s.b - s.a) * f, s.eaves - 0.2, z}, {s.a + (s.b - s.a) * f, profile(s, s.a + (s.b - s.a) * f) - 0.4, z}, 0.05, iron);
      }
    }
    for (double x : {s.a, s.b}) {  // shed.ts:255
      const double y = profile(s, x);
      box(out, x, y - 0.6, (z0 + z1) / 2, 0.25, 0.6, (z1 - z0) / 2, iron, METAL);
    }
    auto screen = [&](double z) {  // shed.ts:260
      const double yb = jsMax(6.5, s.eaves - jsMin(6, s.rise * 0.6));
      for (size_t k = 0; k + 1 < sec.size(); k++) {
        const SecPt p = sec[k], q = sec[k + 1];
        out.quad({V3{p.x, yb, z}, V3{q.x, yb, z}, V3{q.x, q.y, z}, V3{p.x, p.y, z}}, {0, 0, z > 0 ? 1.0 : -1.0}, UV, glassC, GLASS);
      }
      const double nm = jsMax(2, jsRound((s.b - s.a) / 3.2));
      for (int k = 1; k < nm; k++) {
        const double x = s.a + ((s.b - s.a) * k) / nm;
        beam(out, {x, yb, z}, {x, profile(s, x) - 0.1, z}, 0.07, iron);
      }
      box(out, (s.a + s.b) / 2, yb - 0.6, z, (s.b - s.a) / 2, 0.6, 0.12, Rgb{0.82, 0.8, 0.76}, FIXED);
      const double y = yb + (profile(s, (s.a + s.b) / 2) - yb) * 0.45;
      beam(out, {s.a, y, z}, {s.b, y, z}, 0.06, iron);
    };
    if (!(ends.throat && !*ends.throat)) screen(z1);
    if (ends.head && *ends.head) screen(z0);
    const std::array<std::pair<double, bool>, 2> sides = {{{s.a, s.a <= lo + 0.5}, {s.b, s.b >= hi - 0.5}}};  // shed.ts:277
    for (const auto& [x, edge] : sides) {
      for (int i = 0; i <= n; i += 2) {
        const double z = z0 + ((z1 - z0) * i) / n;
        double cx = x;
        double base = 0;
        if (!edge) {
          const auto ivs = platformsAt(plats, z);
          const std::array<double, 2>* on = nullptr;
          for (const auto& iv : ivs) if (x >= iv[0] - 1 && x <= iv[1] + 1) { on = &iv; break; }
          if (!on) continue;
          cx = jsMin(jsMax(x, (*on)[0] + 0.8), (*on)[1] - 0.8);
          base = 0.76;
        }
        prism(out, cx, z, base, profile(s, x) - 1.1, 0.28, 8, iron, METAL);
        box(out, cx, profile(s, x) - 1.15, z, 0.45, 0.1, 0.45, iron, METAL);
      }
    }
  }
  if (spec.platform) platforms(out, data, *spec.platform); else platforms(out, data);
}

// shed.ts:301
struct CanopyOpts { std::optional<double> height; std::optional<Rgb> colour, iron; std::optional<double> step; };
inline void canopies(MeshBuilder& out, const ShedData& data, double z0, double z1, const CanopyOpts& o = {}) {
  const double METAL = surfaceTag("metal");
  const std::vector<Ring>& plats = data.platforms;
  const double y = o.height ? *o.height : 5.4;
  const Rgb c = o.colour ? *o.colour : Rgb{0.36, 0.4, 0.39};
  const Rgb iron = o.iron ? *o.iron : Rgb{0.22, 0.25, 0.25};
  const double step = o.step ? *o.step : 9;
  for (const Ring& r : plats) {
    std::vector<double> zs;
    for (const P2& p : r) zs.push_back(p.z);
    const double za = jsMax(z0, minOf(zs) + 1), zb = jsMin(z1, maxOf(zs) - 1);
    if (zb - za < 8) continue;
    const double n = jsMax(1, jsRound((zb - za) / step));
    std::optional<std::array<double, 3>> prev;
    for (int k = 0; k <= n; k++) {
      const double z = za + ((zb - za) * k) / n;
      const auto ivs = platformsAt({r}, z);
      if (ivs.empty()) { prev.reset(); continue; }
      const auto iv = ivs[0];
      const double a = iv[0] - 0.7, b = iv[1] + 0.7, m = (iv[0] + iv[1]) / 2;
      if (prev) {
        const double pa = (*prev)[0], pb = (*prev)[1], pz = (*prev)[2], pm = (pa + pb) / 2;
        out.quad({V3{pa, y + 0.45, pz}, V3{pm, y, pz}, V3{m, y, z}, V3{a, y + 0.45, z}}, {0.1, 1, 0}, UV, c, METAL);
        out.quad({V3{pm, y, pz}, V3{pb, y + 0.45, pz}, V3{b, y + 0.45, z}, V3{m, y, z}}, {-0.1, 1, 0}, UV, c, METAL);
        const double pr[2][2] = {{pa, a}, {pb, b}};
        for (const auto& pp : pr) {
          const double p0 = pp[0], p1 = pp[1];
          out.quad({V3{p0, y + 0.05, pz}, V3{p1, y + 0.05, z}, V3{p1, y + 0.6, z}, V3{p0, y + 0.6, pz}}, {p0 == pa ? -1.0 : 1.0, 0, 0}, UV, iron, METAL);
        }
      }
      if (k % 2 == 0) prism(out, m, z, 0.76, y, 0.16, 5, iron, METAL);
      prev = std::array<double, 3>{a, b, z};
    }
  }
}

}  // namespace stations_ts
}  // namespace geo
