// landmarks/church.ts — church(): a place of worship said in SLOTS. WHOLE FILE: the specs, every named part (planeBar, planeRing, archFill,
// archOutline, gableRoof, gableEnd, crossFinial, roseWindow, lancet, lancetRow, buttress, flyingButtress, portal, bellNiche, curvedGable, spire,
// churchTower, apse, pagodaRoof), churchOnGround/build/drawFront and the basement lift. Line-by-line; `// church.ts:N`.
// All of it lives in geo::church_ts (names like `portal`, `spire`, `lancet` are too short to share geo with the other headers); the types and
// church() are exported into geo. The lift moves the signs and decks too. A TS `null` slot is std::nullopt.
#pragma once
#include <stdexcept>
#include "facade.hpp"
#include "kit.hpp"
#include "parts.hpp"
#include "tower.hpp"

namespace geo {

// church.ts:66
struct Nave { double bays = 0, storeys = 0; std::string roof, pitch; };  // roof gable|hip|flat; pitch low|moderate|steep
struct Aisles { std::string roof; };                                      // lean-to | flat
struct Transept { std::string ends; };                                    // flush | projecting
struct Chancel { std::string kind; };                                     // apse | square
// church.ts:105 — the TS interface `Tower`
struct ChurchTowerSpec { std::string at; double stages = 0; std::string plan, top; };
// church.ts:124
struct Front { std::string kind, portal, window; double steps = 0; };
// church.ts:132
struct Walls { Material material; std::string openings, buttresses; std::optional<Rgb> colour; bool masonrySpires = false; };
struct CrossingDome { double drum = 0, r = 0; std::optional<Rgb> colour; };
// church.ts:147
struct ChurchSpec {
  Nave nave;
  std::optional<Aisles> aisles;
  std::optional<Transept> transept;
  std::optional<Chancel> chancel;
  std::optional<ChurchTowerSpec> tower;
  Front front;
  Walls walls;
  std::optional<CrossingDome> crossingDome;
};

namespace church_ts {

constexpr double TRANSEPT_OUT = 0.3;  // church.ts:145
inline const Rgb GLASS = {0.14, 0.16, 0.22};  // church.ts:52

// church.ts:170
inline void put(MeshBuilder& out, const MeshBuilder& part, const P2& at, double heading) { placed(out, part, heading, at.x, at.z); }

// church.ts:180 — A flat bar in the wall plane, its centre at (cx, cy), `a` radians from +x, standing `z` proud.
inline void planeBar(MeshBuilder& out, double cx, double cy, double z, double hl, double ht, double a, const Rgb& c) {
  const double ca = jsCos(a);
  const double sa = jsSin(a);
  auto p = [&](double u, double v) -> V3 { return {cx + u * ca - v * sa, cy + u * sa + v * ca, z}; };
  out.quad({{p(-hl, -ht), p(hl, -ht), p(hl, ht), p(-hl, ht)}}, {0, 0, 1}, UVQ, c, 0);
}

// church.ts:188 — A flat annulus in the wall plane between radii r0 and r1.
inline void planeRing(MeshBuilder& out, double cx, double cy, double z, double r0, double r1, double n, const Rgb& c) {
  for (int i = 0; i < n; i++) {
    const double a0 = (i / n) * M_PI * 2;
    const double a1 = ((i + 1) / n) * M_PI * 2;
    auto p = [&](double a, double r) -> V3 { return {cx + jsCos(a) * r, cy + jsSin(a) * r, z}; };
    out.quad({{p(a0, r0), p(a1, r0), p(a1, r1), p(a1, r1)}}, {0, 0, 1}, UVQ, c, 0);
    out.quad({{p(a0, r0), p(a1, r1), p(a0, r1), p(a0, r1)}}, {0, 0, 1}, UVQ, c, 0);
  }
}

// church.ts:202 — The filled silhouette of an opening: a rectangle under a pointed, round or square head.
inline void archFill(MeshBuilder& out, double cx, double cy, double z, double w, double h, const std::string& head, const Rgb& c) {
  const double spring = head == "square" ? h : jsMax(h * 0.45, h - (head == "pointed" ? w * 0.85 : w / 2));
  out.quad({{{cx - w / 2, cy, z}, {cx + w / 2, cy, z}, {cx + w / 2, cy + spring, z}, {cx - w / 2, cy + spring, z}}}, {0, 0, 1}, UVQ, c, 0);
  if (head == "pointed") {
    out.quad({{{cx - w / 2, cy + spring, z}, {cx + w / 2, cy + spring, z}, {cx, cy + h, z}, {cx, cy + h, z}}}, {0, 0, 1}, UVQ, c, 0);
  } else if (head == "round") {
    const int n = 8;
    const double ry = h - spring;
    for (int i = 0; i < n; i++) {
      const double a0 = ((double)i / n) * M_PI;
      const double a1 = ((double)(i + 1) / n) * M_PI;
      out.quad({{{cx, cy + spring, z}, {cx + jsCos(a1) * w / 2, cy + spring + jsSin(a1) * ry, z},
                 {cx + jsCos(a0) * w / 2, cy + spring + jsSin(a0) * ry, z}, {cx, cy + spring, z}}}, {0, 0, 1}, UVQ, c, 0);
    }
  }
}

// church.ts:223 — The MOULDED EDGE of that silhouette: jambs up to the springing, then bars following the head. Facing +z.
inline void archOutline(MeshBuilder& out, double cx, double cy, double z, double w, double h, const std::string& head, double t, const Rgb& c) {
  const double spring = head == "square" ? h : jsMax(h * 0.45, h - (head == "pointed" ? w * 0.85 : w / 2));
  for (double s : {-1.0, 1.0}) {
    out.quad({{{cx + s * (w / 2) - t / 2, cy, z}, {cx + s * (w / 2) + t / 2, cy, z},
               {cx + s * (w / 2) + t / 2, cy + spring, z}, {cx + s * (w / 2) - t / 2, cy + spring, z}}}, {0, 0, 1}, UVQ, c, 0);
  }
  if (head == "square") {
    planeBar(out, cx, cy + h, z, w / 2 + t, t / 2, 0, c);
    return;
  }
  if (head == "pointed") {
    const double L = jsHypot({w / 2, h - spring});
    for (double s : {-1.0, 1.0}) {
      const double a = jsAtan2(h - spring, -s * (w / 2));
      planeBar(out, cx + s * (w / 4), cy + (spring + h) / 2, z, L / 2, t / 2, a, c);
    }
    return;
  }
  const double ry = h - spring;
  const int n = 10;
  for (int i = 0; i < n; i++) {
    const double a = ((i + 0.5) / n) * M_PI;
    const double px = cx + jsCos(a) * (w / 2);
    const double py = cy + spring + jsSin(a) * ry;
    planeBar(out, px, py, z, (M_PI * (w / 2)) / n / 2 + t * 0.3, t / 2, a - M_PI / 2, c);
  }
}

// church.ts:257 — A pitched roof over the box (x0..x1) × (z0..z1), eaves at `y`, ridge `rise` above them running along z.
inline void gableRoof(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, double rise, const Rgb& colour,
                      const std::string& material = "tile", bool hip = false) {
  const double tag = surfaceTag(material);
  const double xm = (x0 + x1) / 2;
  const double hz = hip ? jsMin((z1 - z0) / 3, (x1 - x0) / 2) : 0;
  const V3 r0 = {xm, y + rise, z0 + hz};
  const V3 r1 = {xm, y + rise, z1 - hz};
  const double slope = jsMax(0.2, (x1 - x0) / 2);
  for (double s : {-1.0, 1.0}) {
    const double xe = s < 0 ? x0 : x1;
    out.quad({{{xe, y, z0}, {xe, y, z1}, {r1[0], r1[1], r1[2]}, {r0[0], r0[1], r0[2]}}},
             s < 0 ? V3{-rise, slope, 0} : V3{rise, slope, 0}, UVQ, colour, tag);
    if (s > 0) continue;
    out.quad({{{x1, y, z1}, {x1, y, z0}, {r0[0], r0[1], r0[2]}, {r1[0], r1[1], r1[2]}}}, {rise, slope, 0}, UVQ, colour, tag);
  }
  if (!hip) return;
  const struct { double ze; V3 rp; double n; } ends[2] = {{z0, r0, -1}, {z1, r1, 1}};
  for (const auto& en : ends) {
    const double ze = en.ze; const V3& rp = en.rp; const double n = en.n;
    out.quad(n < 0 ? std::array<V3, 4>{{{x0, y, ze}, {x1, y, ze}, {rp[0], rp[1], rp[2]}, {rp[0], rp[1], rp[2]}}}
                   : std::array<V3, 4>{{{x1, y, ze}, {x0, y, ze}, {rp[0], rp[1], rp[2]}, {rp[0], rp[1], rp[2]}}}, {0, slope, n * rise}, UVQ, colour, tag);
  }
}

// church.ts:285 — The triangular wall that closes a gable roof at one end, drawn facing +z and turned onto `heading`.
inline void gableEnd(MeshBuilder& out, const P2& at, double heading, double w, double y, double rise, const Rgb& colour,
                     const std::string& material = "ashlar", const std::optional<Rgb>& trim = std::nullopt) {
  MeshBuilder part;
  const double tag = surfaceTag(material);
  const double d = 0.35;
  const struct { double z, n; } zs[2] = {{d / 2, 1}, {-d / 2, -1}};
  for (const auto& zn : zs) {
    const double z = zn.z, n = zn.n;
    part.quad(n > 0 ? std::array<V3, 4>{{{-w, y, z}, {w, y, z}, {0, y + rise, z}, {0, y + rise, z}}}
                    : std::array<V3, 4>{{{w, y, z}, {-w, y, z}, {0, y + rise, z}, {0, y + rise, z}}}, {0, 0, n}, UVQ, colour, tag);
  }
  if (trim) {
    const double L = jsHypot({w, rise});
    for (double s : {-1.0, 1.0}) {
      part.quad({{{s * w, y, d / 2 + 0.02}, {0, y + rise, d / 2 + 0.02}, {0, y + rise + (w / L) * 0.5, d / 2 + 0.02},
                  {s * w, y + (w / L) * 0.5, d / 2 + 0.02}}}, {0, 0, 1}, UVQ, *trim, tag);
    }
  }
  put(out, part, at, heading);
}

// church.ts:305 — A cross on a ridge, a gable apex or a tower: two crossed slabs, so it reads from any side.
inline void crossFinial(MeshBuilder& out, const P2& at, double y, double h, const Rgb& colour) {
  const double t = jsMax(0.07, h * 0.075);
  const double arm = h * 0.3;
  box(out, at.x, y + h / 2, at.z, t, h / 2, t / 2, colour, 0);
  box(out, at.x, y + h / 2, at.z, t / 2, h / 2, t, colour, 0);
  box(out, at.x, y + h * 0.7, at.z, arm, t, t / 2, colour, 0);
  box(out, at.x, y + h * 0.7, at.z, t / 2, t, arm, colour, 0);
}

struct RoseOpts { std::optional<double> spokes; bool wheel = false, surround = false; std::optional<Rgb> glass; };
// church.ts:319 — A rose window: a dark round opening, a moulded rim, and `spokes` radial bars.
inline void roseWindow(MeshBuilder& out, const P2& at, double heading, double cy, double r, const Rgb& stone, const RoseOpts& opts = {}) {
  MeshBuilder part;
  const Rgb g = opts.glass ? *opts.glass : GLASS;
  const int n = 20;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI * 2;
    const double a1 = ((double)(i + 1) / n) * M_PI * 2;
    part.quad({{{0, cy, 0.02}, {jsCos(a0) * r, cy + jsSin(a0) * r, 0.02}, {jsCos(a1) * r, cy + jsSin(a1) * r, 0.02}, {0, cy, 0.02}}}, {0, 0, 1}, UVQ, g, 0);
  }
  const double t = r * 0.11;
  planeRing(part, 0, cy, 0.16, r, r + t, n, stone);
  const double spokes = jsMax(2, opts.spokes ? *opts.spokes : 8);
  for (int i = 0; i < spokes; i++) planeBar(part, 0, cy, 0.1, r, r * 0.045, (i / spokes) * M_PI, stone);
  planeRing(part, 0, cy, 0.12, 0, r * 0.13, 10, stone);
  if (opts.wheel) planeRing(part, 0, cy, 0.12, r * 0.5, r * 0.58, n, stone);
  if (opts.surround) {
    const double sq = r * 1.4;
    const double rows[4][4] = {{0, sq, sq, t}, {0, -sq, sq, t}, {-sq, 0, t, sq}, {sq, 0, t, sq}};
    for (const auto& rw : rows) box(part, rw[0], cy + rw[1], 0.1, rw[2], rw[3], 0.16, stone, 0);
  }
  put(out, part, at, heading);
}

// church.ts:351 — One window: a dark opening in a moulded surround, with a pointed (lancet), round or square head. Facing +z.
inline void lancet(MeshBuilder& out, const P2& at, double heading, double y0, double w, double h, const std::string& head, const Rgb& stone,
                   const Rgb& glass = GLASS) {
  MeshBuilder part;
  archFill(part, 0, y0, 0.02, w, h, head, glass);
  archOutline(part, 0, y0, 0.11, w, h, head, jsMax(0.16, w * 0.16), stone);
  box(part, 0, y0 - 0.07, 0.12, w / 2 + w * 0.2, 0.1, 0.2, stone, 0);
  put(out, part, at, heading);
}

// church.ts:362 — `n` evenly spaced lancets along the edge from a to b, one per bay, facing that edge's way out.
inline void lancetRow(MeshBuilder& out, const P2& a, const P2& b, double y0, double w, double h, double n, const std::string& head, const Rgb& stone,
                      const Rgb& glass = GLASS) {
  const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
  const double tx = (b.x - a.x) / L;
  const double tz = (b.z - a.z) / L;
  const double heading = jsAtan2(tz, -tx);
  for (int i = 0; i < n; i++) {
    const double u = ((i + 0.5) / n) * L;
    lancet(out, {a.x + tx * u + tz * 0.06, a.z + tz * u - tx * 0.06}, heading, y0, w, h, head, stone, glass);
  }
}

// church.ts:379 — A buttress against a wall: a pier `d` proud, `w` wide, from y0 up `h`, with a weathered cap; 'stepped' narrows it once.
inline void buttress(MeshBuilder& out, const P2& at, double heading, double y0, double h, double w, double d, const std::string& kind, const Rgb& colour,
                     const std::string& material = "ashlar") {
  MeshBuilder part;
  const double tag = surfaceTag(material);
  std::vector<std::array<double, 3>> stages;
  if (kind == "stepped") stages = {{y0, y0 + h * 0.62, d}, {y0 + h * 0.62, y0 + h, d * 0.6}};
  else stages = {{y0, y0 + h, d}};
  for (const auto& st : stages) {
    const double a = st[0], b = st[1], dd = st[2];
    box(part, 0, (a + b) / 2, dd / 2, w / 2, (b - a) / 2, dd / 2, colour, tag);
    const double cap = jsMin(0.8, dd * 0.6);
    part.quad({{{-w / 2, b, dd}, {w / 2, b, dd}, {w / 2, b + cap, 0}, {-w / 2, b + cap, 0}}}, {0, 0.8, 0.6}, UVQ, colour, tag);
    part.quad({{{w / 2, b, dd}, {w / 2, b, 0}, {w / 2, b + cap, 0}, {w / 2, b + cap, 0}}}, {1, 0, 0}, UVQ, colour, tag);
    part.quad({{{-w / 2, b, 0}, {-w / 2, b, dd}, {-w / 2, b + cap, 0}, {-w / 2, b + cap, 0}}}, {-1, 0, 0}, UVQ, colour, tag);
  }
  put(out, part, at, heading);
}

// church.ts:398 — A flying buttress: a pier out from the wall and a sloping arch bar from its head up to the nave wall.
inline void flyingButtress(MeshBuilder& out, const P2& at, double heading, double y0, double pierTop, double reach, double to, double w,
                           const Rgb& colour, const std::string& material = "ashlar") {
  MeshBuilder part;
  const double tag = surfaceTag(material);
  box(part, 0, (y0 + pierTop) / 2, reach, w / 2, (pierTop - y0) / 2, w / 2, colour, tag);
  prism(part, 0, reach, pierTop, pierTop + w * 2.2, w * 0.8, 4, colour, tag, 0.02);
  beam(part, {0, pierTop, reach}, {0, to, w * 0.4}, w * 0.42, colour, w * 0.42);
  put(out, part, at, heading);
}

struct PortalOpts { std::optional<double> orders, steps; };
// church.ts:412 — The way in: a recessed arch in a moulded surround, on steps. `orders` receding rings of moulding. Facing +z.
inline void portal(MeshBuilder& out, const P2& at, double heading, double w, double h, const std::string& kind, const Rgb& stone, const PortalOpts& opts = {}) {
  MeshBuilder part;
  const double orders = jsMax(1, opts.orders ? *opts.orders : 3);
  const Rgb dark = {0.09, 0.09, 0.11};
  const Rgb door = {0.2, 0.13, 0.09};
  archFill(part, 0, 0, 0.03, w * 0.86, h * 0.94, kind, dark);
  archFill(part, 0, 0, 0.05, w * 0.62, h * 0.66, kind, door);
  for (int k = 0; k < orders; k++) {
    const double f = 1 + k * 0.12;
    const Rgb c = {stone[0] * (1 - k * 0.04), stone[1] * (1 - k * 0.04), stone[2] * (1 - k * 0.04)};
    archOutline(part, 0, 0, 0.07 + k * 0.1, w * f, h * (1 + k * 0.05), kind, jsMax(0.2, w * 0.1), c);
  }
  box(part, 0, h * (1 + (orders - 1) * 0.05) + 0.34, 0.36, w * (1 + (orders - 1) * 0.12) / 2 + 0.3, 0.22, 0.34, stone, 0);
  put(out, part, at, heading);
  if (opts.steps && *opts.steps != 0) {
    const double steps = *opts.steps;
    const double nx = jsSin(heading);
    const double nz = jsCos(heading);
    for (int k = 0; k < steps; k++) {
      const double o = (steps - k) * 0.34;
      boxAlong(out, at.x + nx * (o - 0.17), (k + 0.5) * 0.08, at.z + nz * (o - 0.17),
               w / 2 + 0.6 + (steps - k) * 0.12, (k + 1) * 0.08, 0.17, heading, stone, 0);
    }
  }
}

// church.ts:449 — A bell niche: a round-headed recess with a bell in it, in a mission front's parapet. Facing +z.
inline void bellNiche(MeshBuilder& out, const P2& at, double heading, double cy, double w, double h, const Rgb& stone) {
  MeshBuilder part;
  archFill(part, 0, cy, 0.02, w, h, "round", {0.1, 0.1, 0.12});
  archOutline(part, 0, cy, 0.11, w, h, "round", jsMax(0.16, w * 0.14), stone);
  prism(part, 0, 0.14, cy + h * 0.32, cy + h * 0.66, w * 0.3, 8, {0.36, 0.3, 0.16}, 0, w * 0.15);
  put(out, part, at, heading);
}

// church.ts:462 — A curved, shouldered gable, built as a stack of flat courses whose width follows a cosine. Facing +z.
inline void curvedGable(MeshBuilder& out, const P2& at, double heading, double w, double y, double rise, const Rgb& colour,
                        const std::string& material = "stucco", bool shoulders = true) {
  MeshBuilder part;
  const double tag = surfaceTag(material);
  const int n = 9;
  for (int i = 0; i < n; i++) {
    const double t0i = (double)i / n;
    const double t1i = (double)(i + 1) / n;
    auto wid = [&](double t) { return w * (shoulders ? std::pow(jsCos(t * M_PI * 0.5), 0.7) : 1 - t); };
    const double y0 = y + rise * t0i;
    const double y1 = y + rise * t1i;
    const double w0 = wid(t0i);
    const double w1 = wid(t1i);
    const double zs[2][2] = {{0.18, 1}, {-0.18, -1}};
    for (const auto& zn : zs) {
      const double z = zn[0], nz = zn[1];
      part.quad(nz > 0 ? std::array<V3, 4>{{{-w0, y0, z}, {w0, y0, z}, {w1, y1, z}, {-w1, y1, z}}}
                       : std::array<V3, 4>{{{w0, y0, z}, {-w0, y0, z}, {-w1, y1, z}, {w1, y1, z}}}, {0, 0, nz}, UVQ, colour, tag);
    }
    for (double s : {-1.0, 1.0}) {
      part.quad({{{s * w0, y0, 0.2}, {s * w1, y1, 0.2}, {s * w1 + s * 0.45, y1, 0.2}, {s * w0 + s * 0.45, y0, 0.2}}}, {s, 0.3, 0}, UVQ, colour, tag);
      part.quad({{{s * w0 + s * 0.45, y0, 0.2}, {s * w1 + s * 0.45, y1, 0.2}, {s * w1 + s * 0.45, y1, -0.2}, {s * w0 + s * 0.45, y0, -0.2}}}, {s, 0, 0}, UVQ, colour, tag);
    }
  }
  put(out, part, at, heading);
}

// church.ts:495 — A tapering spire on a point, `sides` faces, with an optional ring of corner pinnacles at its foot.
inline void spire(MeshBuilder& out, const P2& at, double y0, double r, double h, int sides, const Rgb& colour, const std::string& material = "tile",
                  double pinnacles = 0, double phase = 0) {
  const double tag = surfaceTag(material);
  prism(out, at.x, at.z, y0, y0 + h, r, sides, colour, tag, 0.02, true, phase);
  for (int i = 0; i < pinnacles; i++) {
    const double a = ((i + 0.5) / pinnacles) * M_PI * 2;
    const double px = at.x + jsSin(a) * r * 0.95;
    const double pz = at.z + jsCos(a) * r * 0.95;
    box(out, px, y0 + h * 0.1, pz, r * 0.14, h * 0.1, r * 0.14, colour, tag);
    prism(out, px, pz, y0 + h * 0.2, y0 + h * 0.46, r * 0.18, 4, colour, tag, 0.02);
  }
}

struct TowerLook { Rgb wall; std::string material; Rgb roof; std::string roofMaterial; Rgb trim; };
// church.ts:515 — A tower standing on ONE point: `stages` storeys divided by string courses, an open belfry stage where asked, and the finish.
inline void churchTower(MeshBuilder& out, const P2& at, double y0, double r, double stages, double stageH, const std::string& top, const std::string& plan,
                        const TowerLook& o) {
  const int sides = plan == "octagon" ? 8 : 4;
  const double ph = M_PI / sides;
  auto ring = [&](double rr) { Ring q; for (int k = 0; k < sides; k++) { const double a = ((k + 0.5) / sides) * M_PI * 2; q.push_back({at.x + jsCos(a) * rr, at.z + jsSin(a) * rr}); } return q; };
  const double n = jsMax(2, jsRound(stages));
  const bool openTop = top == "belfry" || top == "steeple" || top == "lantern";
  const double shaft = n * stageH;
  const double walled = openTop ? n - 1 : n;
  const Ring wallRing = ring(r);
  auto blank = [&](const Rgb& wall, const std::string& mat) { TowerFace f; f.kind = FaceKind::blank; f.wall = wall; f.material = mat; return f; };
  faceBand(out, wallRing, y0, y0 + walled * stageH, blank(o.wall, o.material));
  for (int k = 1; k <= walled; k++) {
    const double y = y0 + k * stageH;
    faceBand(out, ring(r + 0.16), y - 0.35, y, blank(o.trim, o.material));
    if (k < 2) continue;
    for (int i = 0; i < sides; i++) {
      const EdgeAt e = edgeAt(wallRing, i);
      lancet(out, {e.mid.x + e.nx * 0.05, e.mid.z + e.nz * 0.05}, e.heading, y - stageH * 0.8,
             jsMin(e.L * 0.34, r * 0.5), stageH * 0.58, plan == "octagon" ? "round" : "pointed", o.trim);
    }
  }
  double y = y0 + walled * stageH;
  if (openTop) {
    const double pier = r * 0.3;
    for (int i = 0; i < sides; i++) {
      const double a = ((double)i / sides) * M_PI * 2 + ph;
      box(out, at.x + jsSin(a) * (r - pier * 0.5), y + stageH / 2, at.z + jsCos(a) * (r - pier * 0.5),
          pier, stageH / 2, pier, o.wall, surfaceTag(o.material));
    }
    faceBand(out, ring(r * 0.72), y, y + stageH, blank({0.1, 0.1, 0.12}, "concrete"));
    faceBand(out, ring(r + 0.22), y + stageH - 0.4, y + stageH, blank(o.trim, o.material));
    y += stageH;
  }
  if (top == "spire") {
    spire(out, at, y, r * 1.02, shaft * 0.9, sides, o.roof, o.roofMaterial, sides, ph);
    crossFinial(out, at, y + shaft * 0.9, r * 0.9, o.trim);
  } else if (top == "steeple") {
    spire(out, at, y, r * 0.98, shaft * 0.8, sides, o.roof, o.roofMaterial, sides, ph);
    crossFinial(out, at, y + shaft * 0.8, r * 0.9, o.trim);
  } else if (top == "belfry") {
    prism(out, at.x, at.z, y, y + r * 0.9, r * 1.06, sides, o.roof, surfaceTag(o.roofMaterial), 0.02, true, ph);
    crossFinial(out, at, y + r * 0.9, r * 0.7, o.trim);
  } else if (top == "pyramid") {
    prism(out, at.x, at.z, y, y + r * 2.2, r * 1.04, sides, o.roof, surfaceTag(o.roofMaterial), 0.02, true, ph);
  } else if (top == "dome") {
    dome(out, at.x, at.z, y, r * 1.05, r * 1.25, o.roof, 12);
    crossFinial(out, at, y + r * 1.25, r * 0.7, o.trim);
  } else if (top == "lantern") {
    CupolaOpts co; co.drum = r * 0.9; co.dome = r * 0.6; co.colour = o.wall; co.domeColour = o.roof; co.material = o.material; co.lantern = false;
    cupola(out, at, y, r * 0.62, co);
    crossFinial(out, at, y + r * 1.5, r * 0.8, o.trim);
  } else if (top == "parapet") {
    faceBand(out, ring(r + 0.2), y, y + r * 0.7, blank(o.wall, o.material));
    for (int i = 0; i < sides; i++) {
      const double a = ((i + 0.5) / sides) * M_PI * 2;
      const double px = at.x + jsCos(a) * r * 1.02;
      const double pz = at.z + jsSin(a) * r * 1.02;
      box(out, px, y + r * 0.45, pz, r * 0.16, r * 0.45, r * 0.16, o.wall, surfaceTag(o.material));
      prism(out, px, pz, y + r * 0.9, y + r * 1.5, r * 0.2, 4, o.wall, surfaceTag(o.material), 0.02);
    }
  }
}

// church.ts:603 — A half-octagon apse off the end of the nave: flat facets, a tall window in each, and a conical roof.
inline void apse(MeshBuilder& out, const P2& at, double heading, double r, double y0, double h, const Rgb& wall, const std::string& material,
                 const Rgb& roof, const std::string& roofMaterial, const std::string& openings) {
  const int facets = 5;
  Ring ring;
  for (int k = 0; k <= facets; k++) {
    const double a = -M_PI / 2 + ((double)k / facets) * M_PI;
    ring.push_back({jsCos(a) * r, jsSin(a) * r});
  }
  MeshBuilder part;
  Ring closed = ring;
  closed.push_back({ring.back().x, -0.2});
  closed.push_back({ring[0].x, -0.2});
  TowerFace bf; bf.kind = FaceKind::blank; bf.wall = wall; bf.material = material;
  faceBand(part, closed, y0, y0 + h, bf);
  if (openings != "blank") {
    const std::string head = openings == "square" ? "square" : openings == "round" ? "round" : "pointed";
    for (int i = 0; i < facets; i++) {
      const EdgeAt e = edgeAt(ring, i);
      lancet(part, {e.mid.x + e.nx * 0.05, e.mid.z + e.nz * 0.05}, e.heading, y0 + h * 0.22, jsMin(e.L * 0.45, r * 0.42), h * 0.55, head, wall);
    }
  }
  for (int i = 0; i < facets; i++) {
    const P2 a = ring[i];
    const P2 b = ring[i + 1];
    part.quad({{{a.x, y0 + h, a.z}, {b.x, y0 + h, b.z}, {0, y0 + h + r * 0.75, 0}, {0, y0 + h + r * 0.75, 0}}},
              {(a.x + b.x) / 2, r * 0.6, (a.z + b.z) / 2}, UVQ, roof, surfaceTag(roofMaterial));
  }
  put(out, part, at, heading);
}

// church.ts:642 — A tiered pagoda roof, for a Chinese temple (not part of church()).
inline void pagodaRoof(MeshBuilder& out, const Ring& ring, double y, double tiers, const Rgb& colour, const Rgb& wall, const std::string& material = "tile") {
  const double tag = surfaceTag(material);
  const double n = jsMax(1, jsRound(tiers));
  double yy = y;
  for (int k = 0; k < n; k++) {
    const double shrink = 1 - (k / n) * 0.42;
    const double eaveOut = 1.1 * shrink;
    const double rise = 1.5 * shrink;
    auto scaleRing = [&](double f, double o) { Ring q; for (const P2& p : ring) q.push_back({p.x * f + jsSign(p.x) * o, p.z * f + jsSign(p.z) * o}); return q; };
    const Ring lo = scaleRing(shrink, eaveOut);
    const Ring hi = scaleRing(shrink * 0.72, 0);
    for (size_t i = 0; i < lo.size(); i++) {
      const size_t j = (i + 1) % lo.size();
      out.quad({{{lo[i].x, yy, lo[i].z}, {lo[j].x, yy, lo[j].z}, {lo[j].x, yy - 0.35, lo[j].z}, {lo[i].x, yy - 0.35, lo[i].z}}}, {lo[i].x, -0.3, lo[i].z}, UVQ, colour, tag);
      out.quad({{{lo[i].x, yy, lo[i].z}, {lo[j].x, yy, lo[j].z}, {hi[j].x, yy + rise, hi[j].z}, {hi[i].x, yy + rise, hi[i].z}}}, {lo[i].x, 1, lo[i].z}, UVQ, colour, tag);
    }
    yy += rise;
    if (k < n - 1) {
      TowerFace bf; bf.kind = FaceKind::blank; bf.wall = wall; bf.material = "stucco";
      faceBand(out, scaleRing(shrink * 0.72, 0), yy, yy + 1.6, bf);
      yy += 1.6;
    }
  }
}

// church.ts:679
inline Ring boxRing(double x0, double x1, double z0, double z1) { return {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}; }

// church.ts:683 — the roof rise a pitch WORD means, as a multiple of the roofed span's half-width
inline double PITCH(const std::string& p) { return p == "low" ? 0.42 : p == "moderate" ? 0.8 : 1.25; }

// church.ts:686 — the flank wall a named opening set means
inline TowerFace wallFace(const std::string& openings, const Rgb& wall, const std::string& material, double storeyH) {
  TowerFace f;
  f.wall = wall; f.material = material;
  if (openings == "square") { f.kind = FaceKind::punched; f.glass = GLASS; f.floor = storeyH; f.pitch = 3.4; f.solid = 0.6; return f; }
  f.kind = FaceKind::blank;
  return f;
}

// church.ts:~885 — a flat roof slab over a box: what the walls close against where no pitched roof covers them
inline void capBox(MeshBuilder& out, double x0, double x1, double z0, double z1, double y, const Rgb& c, const std::string& m) {
  out.quad({{{x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0}}}, {0, 1, 0}, UVQ, c, surfaceTag(m));
}

// church.ts:~897 FrontCtx
struct FrontCtx {
  const Front* front; const Walls* walls; const Nave* nave;
  double naveHalf, aisleHalf, zFront, eaves, aisleEaves, rise;
  Rgb wall, trim; std::string surf; Rgb roofC;
  const ChurchTowerSpec* tower; std::vector<P2> towers; double towerR; bool aisles;
};

// church.ts:~1075 — kit.ts's pediment() drawn at the origin on its own −z face: the ONE −z call in this module
inline void pedimentAt(MeshBuilder& out, double half, double y, double h, const Rgb& colour) { pediment(out, -half, half, 0, y, h, 0.8, colour); }

// church.ts:~918 — The gable end that faces the street: its head, its window and its way in. Drawn facing +z, on heading π.
inline void drawFront(MeshBuilder& out, const FrontCtx& c) {
  const double H_FRONT = M_PI;
  const P2* centreTower = (c.tower && c.tower->at == "front-centre") ? &c.towers[0] : nullptr;
  const P2 wallAt = {0, c.zFront - 0.02};
  const P2 at = {0, (centreTower ? centreTower->z - c.towerR : c.zFront) - 0.02};
  const bool twin = c.tower && c.tower->at == "twin";
  const double screen = jsMax(c.naveHalf + 0.4, twin ? c.aisleHalf - c.towerR * 2 : c.aisleHalf);
  const double headHalf = (c.front->kind == "gable" || c.front->kind == "pediment") ? c.naveHalf + 0.35 : screen;
  const double gableRise = c.nave->roof == "flat" ? jsMax(1.2, c.eaves * 0.12) : c.rise;
  const std::string& kind = c.front->kind;

  if (kind == "gable") {
    gableEnd(out, wallAt, H_FRONT, headHalf, c.eaves, gableRise, c.wall, c.surf, c.trim);
    crossFinial(out, {0, wallAt.z}, c.eaves + gableRise, jsMax(1.2, c.eaves * 0.13), c.trim);
  } else if (kind == "pediment") {
    gableEnd(out, wallAt, H_FRONT, headHalf, c.eaves, gableRise, c.wall, c.surf, c.trim);
    MeshBuilder p;
    pedimentAt(p, headHalf, c.eaves - 0.4, gableRise * 0.62, c.trim);
    placed(out, p, H_FRONT + M_PI, wallAt.x, wallAt.z);
  } else if (kind == "baroque") {
    curvedGable(out, wallAt, H_FRONT, headHalf, c.eaves - 0.6, gableRise + jsMax(1.5, c.eaves * 0.18), c.wall, c.surf, true);
    crossFinial(out, {0, wallAt.z}, c.eaves + gableRise + jsMax(1.5, c.eaves * 0.18) - 0.6, jsMax(1.2, c.eaves * 0.12), c.trim);
  } else if (kind == "mission") {
    curvedGable(out, wallAt, H_FRONT, headHalf, c.eaves - 0.4, jsMax(2, c.eaves * 0.28), c.wall, c.surf, true);
    const double nw = jsMin(headHalf * 0.3, 1.8);
    for (double s : {-1.0, 1.0}) bellNiche(out, {s * headHalf * 0.42, wallAt.z - 0.04}, H_FRONT, c.eaves - 0.1, nw, nw * 1.5, c.trim);
    crossFinial(out, {0, wallAt.z}, c.eaves - 0.4 + jsMax(2, c.eaves * 0.28), jsMax(1, c.eaves * 0.1), c.trim);
  } else if (kind == "plain") {
    boxAlong(out, 0, c.eaves + jsMax(0.8, c.eaves * 0.07) / 2, wallAt.z + 0.22, headHalf, jsMax(0.8, c.eaves * 0.07) / 2, 0.4, H_FRONT, c.wall, surfaceTag(c.surf));
  }

  const double wy = c.eaves * (c.front->kind == "mission" || c.front->kind == "plain" ? 0.66 : 0.72);
  const double r = jsMin(headHalf * 0.46, c.eaves * 0.2);
  const std::string& win = c.front->window;
  if (win == "rose") { RoseOpts ro; ro.spokes = 8; roseWindow(out, at, H_FRONT, wy, r, c.trim, ro); }
  else if (win == "wheel") { RoseOpts ro; ro.spokes = 12; ro.wheel = true; roseWindow(out, at, H_FRONT, wy, r, c.trim, ro); }
  else if (win == "oculus") { RoseOpts ro; ro.spokes = 2; roseWindow(out, at, H_FRONT, wy, r * 0.8, c.trim, ro); }
  else if (win == "medallion") { RoseOpts ro; ro.spokes = 2; ro.surround = true; roseWindow(out, at, H_FRONT, wy, r * 0.8, c.trim, ro); }
  else if (win == "lancets") {
    const int n = 3;
    for (int i = 0; i < n; i++) {
      lancet(out, {(i - (n - 1) / 2.0) * r * 0.9, at.z - 0.02}, H_FRONT, wy - r * 0.8, r * 0.5,
             r * 1.7 * (i == (n - 1) / 2.0 ? 1.15 : 1), c.walls->openings == "round" ? "round" : "pointed", c.trim);
    }
  }

  const double pw = jsMin(headHalf * 0.6, c.eaves * 0.36);
  const double ph = pw * 1.7;
  const std::string head = c.walls->openings == "round" ? "round" : c.walls->openings == "square" ? "square" : "pointed";
  const double steps = c.front->steps;
  const std::string& pt = c.front->portal;
  if (pt == "single") {
    PortalOpts po; po.orders = 3; po.steps = steps;
    portal(out, {0, at.z}, H_FRONT, pw, ph, head, c.trim, po);
  } else if (pt == "triple") {
    PortalOpts po; po.orders = 3; po.steps = steps;
    portal(out, {0, at.z}, H_FRONT, pw, ph, head, c.trim, po);
    for (double s : {-1.0, 1.0}) {
      PortalOpts p2; p2.orders = 2; p2.steps = steps;
      portal(out, {s * (c.aisleHalf * 0.58), wallAt.z}, H_FRONT, pw * 0.6, ph * 0.72, head, c.trim, p2);
    }
  } else if (pt == "recessed") {
    PortalOpts po; po.orders = 5; po.steps = steps;
    portal(out, {0, at.z}, H_FRONT, pw, ph, head, c.trim, po);
  } else if (pt == "porch") {
    const double d = jsMax(1.6, pw * 0.8);
    MeshBuilder pr;
    TowerFace bf; bf.kind = FaceKind::blank; bf.wall = c.wall; bf.material = c.surf;
    faceBand(pr, boxRing(-pw * 0.8, pw * 0.8, -d, 0.2), 0, ph * 0.95, bf);
    gableRoof(pr, -pw * 0.9, pw * 0.9, -d - 0.3, 0.2, ph * 0.95, pw * 0.5, c.roofC, "tile");
    PortalOpts po; po.orders = 2;
    portal(pr, {0, -d - 0.04}, M_PI, pw * 0.9, ph * 0.8, head, c.trim, po);
    placed(out, pr, 0, 0, at.z + 0.02);
    if (steps > 0) {
      for (int k = 0; k < steps; k++) {
        const double o = (steps - k) * 0.34;
        boxAlong(out, 0, (k + 0.5) * 0.08, at.z + 0.02 - d - o + 0.17, pw + (steps - k) * 0.12, (k + 1) * 0.08, 0.17, H_FRONT, c.trim, 0);
      }
    }
  }
}

// church.ts:~776 — the canonical church: nave along z, front at z = −L/2, centred on the origin
inline void build(MeshBuilder& out, double L, double W, double H, const ChurchSpec& spec) {
  const Nave& nave = spec.nave;
  const bool hasAisles = spec.aisles.has_value();
  const Walls& walls = spec.walls;
  const Rgb wall = walls.colour ? *walls.colour : materialColour(walls.material);
  const std::string surf = materialSurface(walls.material);
  const Rgb trim = {jsMin(1, wall[0] * 1.1 + 0.05), jsMin(1, wall[1] * 1.1 + 0.05), jsMin(1, wall[2] * 1.1 + 0.05)};
  const Rgb roofC = walls.material == "stucco" ? Rgb{0.45, 0.28, 0.2} : Rgb{0.34, 0.36, 0.4};
  const std::string roofM = "tile";

  const double bodyScale = spec.transept && spec.transept->ends == "projecting" ? 1 / (1 + 2 * TRANSEPT_OUT) : 1;
  const double naveHalf = (hasAisles ? W * 0.29 : W * 0.5) * bodyScale;
  const double aisleHalf = W * 0.5 * bodyScale;
  const double chancelLen = spec.chancel ? jsMin(L * 0.2, W * 0.9) : 0;
  const double zFront = -L / 2;
  const double zBack = L / 2 - chancelLen;
  const double bodyLen = zBack - zFront;

  const double rise = nave.roof == "flat" ? 0 : naveHalf * PITCH(nave.pitch);
  const double eaves = jsMax(H * 0.5, H - rise);
  const double aisleEaves = jsMax(3, eaves * 0.52);
  const double storeyH = eaves / jsMax(1, nave.storeys);

  faceBand(out, boxRing(-naveHalf, naveHalf, zFront, zBack), 0, eaves, wallFace(walls.openings, wall, surf, storeyH));
  if (hasAisles) faceBand(out, boxRing(-aisleHalf, aisleHalf, zFront, zBack), 0, aisleEaves, wallFace(walls.openings, wall, surf, storeyH));

  if (nave.roof != "flat") {
    gableRoof(out, -naveHalf - 0.3, naveHalf + 0.3, zFront - 0.3, zBack + 0.3, eaves, rise, roofC, roofM, nave.roof == "hip");
  } else {
    TowerFace bf; bf.kind = FaceKind::blank; bf.wall = trim; bf.material = surf;
    faceBand(out, boxRing(-naveHalf - 0.3, naveHalf + 0.3, zFront, zBack), eaves, eaves + 0.9, bf);
  }
  capBox(out, -naveHalf, naveHalf, zFront, zBack, nave.roof == "flat" ? eaves + 0.9 : eaves, roofC, roofM);
  if (hasAisles) {
    if (spec.aisles->roof == "lean-to") {
      for (double s : {-1.0, 1.0}) {
        const double xi = s * naveHalf;
        const double xo = s * aisleHalf;
        out.quad(s > 0 ? std::array<V3, 4>{{{xo, aisleEaves, zFront}, {xo, aisleEaves, zBack}, {xi, aisleEaves + 1.6, zBack}, {xi, aisleEaves + 1.6, zFront}}}
                       : std::array<V3, 4>{{{xi, aisleEaves + 1.6, zFront}, {xi, aisleEaves + 1.6, zBack}, {xo, aisleEaves, zBack}, {xo, aisleEaves, zFront}}},
                 {s * 0.5, 0.86, 0}, UVQ, roofC, surfaceTag(roofM));
      }
    } else {
      for (double s : {-1.0, 1.0}) capBox(out, jsMin(s * naveHalf, s * aisleHalf), jsMax(s * naveHalf, s * aisleHalf), zFront, zBack, aisleEaves, roofC, roofM);
    }
  }

  const std::string head = walls.openings == "round" ? "round" : walls.openings == "square" ? "square" : "pointed";
  if (walls.openings != "blank" && walls.openings != "square") {
    const double outerHalf = hasAisles ? aisleHalf : naveHalf;
    const double low = hasAisles ? aisleEaves : eaves;
    const double ww = jsMin(jsMin((bodyLen / nave.bays) * 0.42, low * 0.34), walls.openings == "tracery" ? 99 : 2.4);
    for (double s : {-1.0, 1.0}) {
      const P2 a = {s * outerHalf, s > 0 ? zFront : zBack};
      const P2 b = {s * outerHalf, s > 0 ? zBack : zFront};
      lancetRow(out, a, b, low * 0.22, ww, low * 0.55, nave.bays, head, trim);
      if (nave.storeys > 1 || hasAisles) {
        const P2 ca = {s * naveHalf, s > 0 ? zFront : zBack};
        const P2 cb = {s * naveHalf, s > 0 ? zBack : zFront};
        const double cy = hasAisles ? aisleEaves + 2.4 : eaves * 0.58;
        lancetRow(out, ca, cb, cy, ww * 0.8, jsMax(1.4, (eaves - cy) * 0.6), nave.bays, head, trim);
      }
    }
  }

  if (walls.buttresses != "none") {
    const double outerHalf = hasAisles ? aisleHalf : naveHalf;
    const double low = hasAisles ? aisleEaves : eaves;
    const double bw = jsMin(1.5, W * 0.09);
    const double bd = jsMin(1.4, W * 0.08);
    for (double s : {-1.0, 1.0}) {
      const double heading = s > 0 ? M_PI / 2 : -M_PI / 2;
      for (int k = 1; k < nave.bays; k++) {
        const double z = zFront + (k / nave.bays) * bodyLen;
        const P2 at = {s * outerHalf, z};
        if (walls.buttresses == "flying" && hasAisles) flyingButtress(out, at, heading, 0, low * 0.95, bd * 1.4, eaves * 0.86, bw * 1.15, wall, surf);
        else buttress(out, at, heading, 0, low * 0.9, bw, bd, walls.buttresses == "stepped" ? "stepped" : "plain", wall, surf);
      }
    }
  }

  if (spec.transept) {
    const Transept& transept = *spec.transept;
    const double tHalf = transept.ends == "projecting" ? aisleHalf + W * TRANSEPT_OUT * bodyScale : aisleHalf;
    const double tz = zBack - bodyLen * 0.22;
    const double tLen = jsMin(bodyLen * 0.3, W * 0.7);
    const double tRise = nave.roof == "flat" ? 0 : (tLen / 2) * PITCH(nave.pitch);
    const double tEaves = jsMax(aisleEaves, eaves - tRise * 0.2);
    faceBand(out, boxRing(-tHalf, tHalf, tz - tLen / 2, tz + tLen / 2), 0, tEaves, wallFace(walls.openings, wall, surf, storeyH));
    MeshBuilder arm;
    gableRoof(arm, -tLen / 2 - 0.3, tLen / 2 + 0.3, -tHalf - 0.3, tHalf + 0.3, tEaves, tRise, roofC, roofM);
    placed(out, arm, M_PI / 2, 0, tz);
    capBox(out, -tHalf, tHalf, tz - tLen / 2, tz + tLen / 2, tEaves, roofC, roofM);
    for (double s : {-1.0, 1.0}) {
      const P2 at = {s * tHalf, tz};
      gableEnd(out, at, s > 0 ? M_PI / 2 : -M_PI / 2, tLen / 2 + 0.3, tEaves, tRise, wall, surf, trim);
      if (transept.ends == "projecting" && walls.openings != "blank") {
        RoseOpts ro; ro.spokes = 6;
        roseWindow(out, {s * (tHalf + 0.06), tz}, s > 0 ? M_PI / 2 : -M_PI / 2, tEaves * 0.68, jsMin(tLen * 0.2, tEaves * 0.2), trim, ro);
      }
    }
  }

  if (spec.chancel) {
    const double cHalf = naveHalf * 1.02;
    const double cEaves = jsMax(3.5, eaves * 0.86);
    if (spec.chancel->kind == "apse") {
      TowerFace bf; bf.kind = FaceKind::blank; bf.wall = wall; bf.material = surf;
      faceBand(out, boxRing(-cHalf, cHalf, zBack - 0.4, zBack + chancelLen * 0.35), 0, cEaves, bf);
      capBox(out, -cHalf, cHalf, zBack - 0.4, zBack + chancelLen * 0.35, cEaves, roofC, roofM);
      apse(out, {0, zBack + chancelLen * 0.35}, 0, cHalf, 0, cEaves, wall, surf, roofC, roofM, walls.openings);
    } else {
      faceBand(out, boxRing(-cHalf, cHalf, zBack - 0.4, zBack + chancelLen), 0, cEaves, wallFace(walls.openings, wall, surf, storeyH));
      if (nave.roof != "flat") {
        gableRoof(out, -cHalf - 0.3, cHalf + 0.3, zBack - 0.4, zBack + chancelLen + 0.3, cEaves, cHalf * PITCH(nave.pitch), roofC, roofM);
        gableEnd(out, {0, zBack + chancelLen + 0.3}, 0, cHalf + 0.3, cEaves, cHalf * PITCH(nave.pitch), wall, surf, trim);
      }
      capBox(out, -cHalf, cHalf, zBack - 0.4, zBack + chancelLen, cEaves, roofC, roofM);
    }
  } else if (nave.roof == "gable") {
    gableEnd(out, {0, zBack + 0.3}, 0, naveHalf + 0.3, eaves, rise, wall, surf, trim);
  }

  if (spec.crossingDome) {
    const CrossingDome& d = *spec.crossingDome;
    const double cz = spec.transept ? zBack - bodyLen * 0.22 : (zFront + zBack) / 2;
    const double r = naveHalf * d.r, y0 = eaves + rise * 0.6, top = y0 + d.drum;
    prism(out, 0, cz, y0, top, r, 16, wall);
    const double wy = y0 + d.drum * 0.55, wh = d.drum * 0.28, ww = r * 0.2;
    const Rgb dk = {0.17, 0.19, 0.21};
    box(out, r, wy, cz, 0.12, wh, ww, dk); box(out, -r, wy, cz, 0.12, wh, ww, dk);
    box(out, 0, wy, cz + r, ww, wh, 0.12, dk); box(out, 0, wy, cz - r, ww, wh, 0.12, dk);
    dome(out, 0, cz, top, r * 1.04, r * 0.95, d.colour ? *d.colour : Rgb{0.3, 0.33, 0.34}, 16, &trim);
    prism(out, 0, cz, top + r * 0.85, top + r * 1.35, r * 0.18, 8, trim);
  }

  std::vector<P2> towers;
  double towerR = 0;
  if (spec.tower) {
    const ChurchTowerSpec& tower = *spec.tower;
    const double r = tower.at == "twin" ? jsMin(W * 0.14, aisleHalf * 0.4)
      : tower.at == "front-centre" ? jsMin(W * 0.22, naveHalf * 0.7)
        : tower.at == "crossing" ? jsMin(W * 0.24, naveHalf * 0.85)
          : jsMin(W * 0.17, naveHalf * 0.55);
    towerR = jsMax(1.6, r);
    const double outerHalf = hasAisles ? aisleHalf : naveHalf;
    if (tower.at == "front-centre") towers.push_back({0, zFront + towerR * 0.6});
    else if (tower.at == "front-corner") towers.push_back({outerHalf - towerR * 0.85, zFront + towerR * 0.55});
    else if (tower.at == "twin") { towers.push_back({-(outerHalf - towerR * 0.9), zFront + towerR * 0.6}); towers.push_back({outerHalf - towerR * 0.9, zFront + towerR * 0.6}); }
    else if (tower.at == "crossing") towers.push_back({0, spec.transept ? zBack - bodyLen * 0.22 : (zFront + zBack) / 2});
    else if (tower.at == "detached") towers.push_back({outerHalf + towerR * 1.6, zFront + towerR});
    const double stageH = jsMax(jsMax(3.2, eaves * 0.52), (H * 1.32) / jsMax(2, jsRound(tower.stages)));
    for (const P2& at : towers) {
      TowerLook tl;
      tl.wall = wall; tl.material = surf; tl.roof = walls.masonrySpires ? trim : roofC; tl.roofMaterial = walls.masonrySpires ? surf : roofM; tl.trim = trim;
      churchTower(out, at, 0, towerR, tower.stages, stageH, tower.top, tower.plan, tl);
    }
  }

  FrontCtx fc;
  fc.front = &spec.front; fc.walls = &walls; fc.nave = &nave; fc.naveHalf = naveHalf; fc.aisleHalf = hasAisles ? aisleHalf : naveHalf;
  fc.zFront = zFront; fc.eaves = eaves; fc.aisleEaves = aisleEaves; fc.rise = rise; fc.wall = wall; fc.trim = trim; fc.surf = surf; fc.roofC = roofC;
  fc.tower = spec.tower ? &*spec.tower : nullptr; fc.towers = towers; fc.towerR = towerR; fc.aisles = hasAisles;
  drawFront(out, fc);
}

// church.ts:~740 churchOnGround
inline void churchOnGround(MeshBuilder& out, const Fit& fit, const ChurchSpec& spec) {
  if (!(spec.nave.bays >= 1)) throw std::runtime_error("church(): nave.bays must be at least 1 — count the window bays along one flank");
  const Ring ring = towerRing(fit);
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (const P2& p : ring) { x0 = jsMin(x0, p.x); x1 = jsMax(x1, p.x); z0 = jsMin(z0, p.z); z1 = jsMax(z1, p.z); }
  const double ex = x1 - x0;
  const double ez = z1 - z0;
  const bool alongZ = ez >= ex;
  const double L = jsMax(6, alongZ ? ez : ex);
  const double W = jsMax(5, alongZ ? ex : ez);
  const double cx = (x0 + x1) / 2;
  const double cz = (z0 + z1) / 2;
  MeshBuilder q;
  build(q, L, W, fit.height > 4 ? fit.height : 14, spec);
  placed(out, q, alongZ ? 0 : M_PI / 2, cx, cz);
}

}  // namespace church_ts

// church.ts:700 — A church on a hillside stands on its basement: the whole church is lifted to the front's grade onto a plain stone plinth.
inline void church(MeshBuilder& out, const Fit& fit, const ChurchSpec& spec) {
  const double lift = jsMax(0, (fit.grade ? *fit.grade : 0) - 0.5);
  if (lift < 0.8) { church_ts::churchOnGround(out, fit, spec); return; }
  const size_t p0 = out.positions.size(), s0 = out.signs.size(), d0 = out.decks.size();  // church.ts:703
  church_ts::churchOnGround(out, fit, spec);
  for (size_t i = p0 + 1; i < out.positions.size(); i += 3) out.positions[i] += lift;
  for (size_t i = s0; i < out.signs.size(); i++) out.signs[i].y += lift;  // :706
  for (size_t i = d0; i < out.decks.size(); i++) out.decks[i].y += lift;  // :707
  const Ring ring = towerRing(fit);
  const double stone = surfaceTag("ashlar");
  const Rgb grey = {0.52, 0.51, 0.49};
  TowerFace bf; bf.kind = FaceKind::blank; bf.wall = grey; bf.material = "ashlar";
  faceBand(out, ring, 0, lift, bf);
  capPolygon(out, ring, lift, grey, stone);
}

}  // namespace geo
