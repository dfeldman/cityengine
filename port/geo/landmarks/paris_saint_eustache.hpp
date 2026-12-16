// landmarks/paris/monuments/saint-eustache.ts — Saint-Eustache, Les Halles: a Gothic body in Renaissance dress. Line-by-line; `// saint-eustache.ts:N`.
// File-local TS names live in geo::saint_eustache_ts. Uses gothic.hpp (roseWindow, gothicBalustrade, pinnacle, flyingButtress, gothicPortal, ...),
// paris_monuments_churches.hpp (pal, cappedTurret) and palaces::{fitted, slab}.
#pragma once
#include <array>
#include <vector>
#include "gothic.hpp"
#include "paris_monuments_churches.hpp"

namespace geo {
namespace saint_eustache_ts {
using namespace gothic;
using monuments::pal;
using monuments::cappedTurret;
using palaces::Pal;

constexpr double EX = 24.7;   // :36
constexpr double EZ = 54.3;

// :40-:59 the nave's walls, its eaves and ridge; the aisles' outer walls and their head; where the chapels' wall stops; the transept; OSM's cross-walls
struct NvT { double x0, x1, z0, z1, eaves, ridge; };
inline constexpr NvT NV{-5.2, 7.7, -45.4, 25.2, 31, 40};
inline const double NCX = (NV.x0 + NV.x1) / 2;
struct AisleT { double x0, x1, z0, z1, h; };
inline constexpr AisleT AISLE{-16.6, 19.9, -41, 19.6, 18};
constexpr double CHAPEL_H = 10;
struct TrT { double z0, z1, zm, south, north; };
inline constexpr TrT TR{-11.5, 2.1, -4.7, 23.4, -20.5};
inline const std::array<double, 7> FLYERS{{-34.3, -28.4, -22.85, -16.75, 7.5, 13.2, 19.1}};
// :48 the flyers' piers on each side: the outer on the aisle wall, the inner between the two aisles
struct PierT { double outer, inner, wall; };
inline constexpr PierT PIER_SOUTH{19.4, 13.9, NV.x1};
inline constexpr PierT PIER_NORTH{-16.1, -10.6, NV.x0};

inline P2 pt(double x, double z) { return {x, z}; }   // :52
inline const P2 INSIDE = pt(1, 0);

// :56 The chapels' outline, off way 53762963, cut back between the transept's piers so its fronts can stand clear.
inline const Ring CHAPELS{
  pt(19.8, -40.4), pt(24.2, -14.3), pt(22.9, -13.4), pt(22.9, 2.1), pt(23.5, 2.1), pt(22.8, 20.3), pt(22.3, 26.2), pt(19.5, 32.1), pt(17.2, 39.9),
  pt(14.3, 50.3), pt(13.9, 52.6), pt(10.4, 54.3), pt(2.2, 49.5), pt(-4.1, 45.6), pt(-18.6, 36.2), pt(-24.7, 31.8), pt(-20.8, 24.8), pt(-19.6, 19.2),
  pt(-20, 5.5), pt(-20.4, 3.6), pt(-20.4, -12.6), pt(-20.5, -12.8), pt(-21.1, -41.1)};
// :62 The aisles' ring round the choir (way 273063681 past the last flyer)
inline const Ring AMBULATORY{
  pt(19.9, 19.6), pt(18.7, 24.4), pt(16.2, 29.3), pt(12.3, 33.7), pt(7.7, 36.6), pt(-4.8, 36.3), pt(-9.9, 32.8), pt(-13, 29.3), pt(-14.9, 25.7), pt(-16.5, 19.6)};
// :66 The Lady Chapel's plan (way 273063680), east of the ambulatory
inline const Ring LADY{
  pt(2.8, 30), pt(7.2, 36.8), pt(7.9, 38.7), pt(8.2, 40.9), pt(7.9, 42.7), pt(6.9, 45.2), pt(5.4, 46.3), pt(3.5, 47.3), pt(1.4, 47.4), pt(-0.8, 47.1),
  pt(-2.7, 46.1), pt(-4.3, 44.6), pt(-5.3, 42.3), pt(-5.6, 40.6), pt(-5.2, 38.7), pt(-4.4, 36.4), pt(-0.3, 30)};

// :88 The solids, roofs and leads: everything the dress stands on.
inline void mass(MeshBuilder& out, const Pal& p) {
  palaces::slab(out, CHAPELS, 0, CHAPEL_H, p.lead, p.stone);
  // the chapels' walls in stone (the slab's are the lead's colour: only its top is meant to be seen)
  for (size_t i = 0; i < CHAPELS.size(); i++) {
    const P2 a = CHAPELS[i];
    const P2 b = CHAPELS[(i + 1) % CHAPELS.size()];
    rect(edgeFrame(out, a, b, INSIDE), 0, jsHypot({b.x - a.x, b.z - a.z}), 0, CHAPEL_H, 0.04, p.stone);
  }
  // the aisles, the nave, the transept, standing on them
  block(out, AISLE.x0, AISLE.x1, AISLE.z0, AISLE.z1, CHAPEL_H - 0.1, AISLE.h, p.stone);
  block(out, NV.x0, NV.x1, NV.z0, NV.z1, AISLE.h - 0.1, NV.eaves, p.stone);
  block(out, -19.6, TR.south, TR.z0, TR.z1, 0, NV.eaves, p.stone);
  // the aisles' low slate roofs, up to the nave's wall, and the chapels' lean-to up to the aisles' wall
  auto sl = [&](const V3& a, const V3& b, const V3& c, const V3& d, double nx, double ny) { out.quad({{a, b, c, d}}, {nx, ny, 0}, UVQ, p.slate, FIXED); };
  sl({AISLE.x1 + 0.3, AISLE.h, AISLE.z0}, {AISLE.x1 + 0.3, AISLE.h, AISLE.z1}, {NV.x1, AISLE.h + 4.4, AISLE.z1}, {NV.x1, AISLE.h + 4.4, AISLE.z0}, 0.34, 0.94);
  sl({AISLE.x0 - 0.3, AISLE.h, AISLE.z0}, {AISLE.x0 - 0.3, AISLE.h, AISLE.z1}, {NV.x0, AISLE.h + 4.4, AISLE.z1}, {NV.x0, AISLE.h + 4.4, AISLE.z0}, -0.34, 0.94);
  const double lean = CHAPEL_H + 2.2;
  sl({19.8, CHAPEL_H + 0.1, -40.4}, {24.2, CHAPEL_H + 0.1, -14.3}, {AISLE.x1, lean, -14.3}, {AISLE.x1, lean, -40.4}, 0.34, 0.94);
  sl({23.5, CHAPEL_H + 0.1, 2.1}, {22.8, CHAPEL_H + 0.1, 20.3}, {AISLE.x1, lean, 20.3}, {AISLE.x1, lean, 2.1}, 0.34, 0.94);
  sl({-21.1, CHAPEL_H + 0.1, -41.1}, {-20.5, CHAPEL_H + 0.1, -12.8}, {AISLE.x0, lean, -12.8}, {AISLE.x0, lean, -41.1}, -0.34, 0.94);
  sl({-20, CHAPEL_H + 0.1, 3.6}, {-19.6, CHAPEL_H + 0.1, 19.2}, {AISLE.x0, lean, 19.2}, {AISLE.x0, lean, 3.6}, -0.34, 0.94);
  // the high roofs: the nave's ridge over its whole length, the transept's across it
  const double half = (NV.x1 - NV.x0) / 2;
  roof(out, NV.x0 - 0.4, NV.x1 + 0.4, NV.z0 - 0.1, NV.z1, NV.eaves, NV.ridge - NV.eaves, half + 0.4, 0.01, p.slate);
  const double tHalf = (TR.z1 - TR.z0) / 2;
  roof(out, -19.9, TR.south, TR.z0 - 0.4, TR.z1 + 0.4, NV.eaves, NV.ridge - NV.eaves, 0.01, tHalf + 0.4, p.slate);
  // the lead crest along the ridges, which draws the roof's line against the sky
  block(out, NV.x0 + half - 0.1, NV.x0 + half + 0.1, NV.z0, NV.z1, NV.ridge - 0.05, NV.ridge + 0.35, p.lead);
  block(out, -19.6, TR.south - 1, TR.zm - 0.1, TR.zm + 0.1, NV.ridge - 0.05, NV.ridge + 0.35, p.lead);
  // the crossing's slender lantern: OSM's 40 m base, 46 m pyramid, 50 m ball, in lead
  prism(out, NCX + 0.5, TR.zm, NV.ridge - 1.2, NV.ridge + 2, 2.9, 8, p.lead, FIXED, 2.5, false);
  prism(out, NCX + 0.5, TR.zm, NV.ridge + 2, NV.ridge + 5.5, 2.5, 8, shade(p.lead, 1.1), FIXED, 1.1, false);
  prism(out, NCX + 0.5, TR.zm, NV.ridge + 5.5, NV.ridge + 7.4, 1.1, 8, p.dark, FIXED, 1.0, false);
  prism(out, NCX + 0.5, TR.zm, NV.ridge + 7.4, NV.ridge + 11.5, 1.2, 8, p.lead, FIXED, 0.03, false);
}

// :115 The ground storey along a wall: `n` bays of round-arched tracery windows through a stone screen, pilasters between them, an entablature
// and a heavy balustrade over.
inline void chapelRun(const Frame& fr, double L, int n, const Pal& p, int lights = 3) {
  const double bay = L / n;
  const double top = CHAPEL_H - 0.7;
  const double w = std::min(4.2, bay * 0.66);
  // the plinth under it all
  boxOn(fr, 0, L, 0, 1.1, 0, 0.5, shade(p.stone, 0.92));
  for (int i = 0; i < n; i++) {
    const double u = bay * (i + 0.5);
    Tracery t;
    t.stone = p.stone; t.glass = p.glass; t.head = Head::round; t.lights = lights;
    t.screen = Tracery::Screen{u - bay / 2, u + bay / 2, 1.1, top, 0.34};
    traceryWindow(fr, u, 2.1, w, top - 2.1 - 0.35, t);
  }
  for (int i = 0; i <= n; i++) pilaster(fr, bay * i, 1.1, top, 0.85, 0.58, p.stone);
  // the entablature and the balustrade
  boxOn(fr, -0.1, L + 0.1, top, CHAPEL_H - 0.18, 0, 0.5, p.trim);
  boxOn(fr, -0.2, L + 0.2, CHAPEL_H - 0.18, CHAPEL_H + 0.1, 0, 0.72, shade(p.trim, 1.03), true);
  BalustradeOpts bo;
  bo.stone = p.trim; bo.d = 0.5; bo.pitch = 0.8;
  gothicBalustrade(fr, 0, L, CHAPEL_H + 0.1, 1.15, bo);
}

// a tracery window with the options the builder uses (C++ convenience for the TS object literals)
inline Tracery tw(const Pal& p, Head head, int lights, bool far = false, const Rgb* stone = nullptr, const Rgb* glass = nullptr) {
  Tracery t;
  t.stone = stone ? *stone : p.stone;
  t.glass = glass ? *glass : p.glass;
  t.head = head; t.lights = lights; t.far = far;
  return t;
}

// :137
inline void groundStorey(MeshBuilder& out, const Pal& p) {
  auto run = [&](const P2& a, const P2& b, int n, int lights = 3) {
    const EdgeFrame fr = edgeFrame(out, a, b, INSIDE);
    chapelRun(fr, fr.L, n, p, lights);
  };
  run(pt(19.8, -40.4), pt(24.2, -14.3), 4);
  run(pt(23.5, 2.1), pt(22.8, 20.3), 3);
  run(pt(-20.5, -12.8), pt(-21.1, -41.1), 4);
  run(pt(-20, 3.6), pt(-19.6, 19.2), 2);
  // the choir's chapels: the same round-headed windows, fewer lights, with no order between them
  const std::array<std::array<P2, 2>, 8> chapels{{{pt(22.8, 20.3), pt(22.3, 26.2)}, {pt(22.3, 26.2), pt(19.5, 32.1)}, {pt(19.5, 32.1), pt(17.2, 39.9)}, {pt(17.2, 39.9), pt(14.3, 50.3)},
    {pt(2.2, 49.5), pt(-4.1, 45.6)}, {pt(-4.1, 45.6), pt(-18.6, 36.2)}, {pt(-18.6, 36.2), pt(-24.7, 31.8)}, {pt(-20.8, 24.8), pt(-19.6, 19.2)}}};
  for (const auto& ab : chapels) {
    const EdgeFrame fr = edgeFrame(out, ab[0], ab[1], pt(1, 32));
    const double n = std::max(1.0, jsRound(fr.L / 7));
    const double bay = fr.L / n;
    for (int i = 0; i < n; i++) traceryWindow(fr, bay * (i + 0.5), 2.2, std::min(3.0, bay * 0.56), 6, tw(p, Head::round, 2, true));
    boxOn(fr, 0, fr.L, CHAPEL_H - 0.5, CHAPEL_H, 0, 0.4, p.trim);
  }
}

// :157 The bays between one flyer's plane and the next, as z's: `[from, to]`, skipping the transept.
inline const std::array<std::array<double, 2>, 9> CLERE{{{-40, -34.3}, {-34.3, -28.4}, {-28.4, -22.85}, {-22.85, -16.75}, {-16.75, TR.z0}, {TR.z1, 7.5}, {7.5, 13.2}, {13.2, 19.1}, {19.1, NV.z1}}};

// :160 The clerestory over the flyers' feet and the aisles' upper windows over the chapels' roofs.
inline void upperWindows(MeshBuilder& out, const Pal& p) {
  struct Side { Face f; double wallX, aisleX; };
  for (const Side& sd : {Side{Face::px, NV.x1, AISLE.x1}, Side{Face::mx, NV.x0, AISLE.x0}}) {
    const bool near = sd.f == Face::px;
    const Frame nave = faceFrame(out, sd.f, sd.wallX);
    const Frame aisle = faceFrame(out, sd.f, sd.aisleX);
    for (const auto& zz : CLERE) {
      const double z0 = zz[0], z1 = zz[1];
      const double m = (z0 + z1) / 2;
      const double w = std::min(3.6, (z1 - z0) * 0.68);
      traceryWindow(nave, m, 23.4, w, 6.9, tw(p, Head::pointed, 3, !near));
      if (z1 <= AISLE.z1 && (z1 < TR.z0 + 0.1 || z0 > TR.z1 - 0.1)) {
        traceryWindow(aisle, m, CHAPEL_H + 2.8, w * 0.9, AISLE.h - CHAPEL_H - 3.4, tw(p, Head::round, 2, true));
      }
    }
    // the nave's cornice, and a balustrade on it from the transept west, where the owner's view has it
    boxOn(nave, NV.z0, NV.z1, NV.eaves - 0.5, NV.eaves + 0.08, 0, 0.45, p.trim, true);
    boxOn(aisle, AISLE.z0, AISLE.z1, AISLE.h - 0.42, AISLE.h + 0.08, 0, 0.4, p.trim, true);
    if (near) {
      BalustradeOpts bo;
      bo.stone = p.trim; bo.d = 0.4; bo.pitch = 1.3;
      gothicBalustrade(nave, -40, NV.z1, NV.eaves + 0.08, 0.95, bo);
    }
  }
  // the transept's long walls over the aisles: a great window each side of each arm
  struct Arm { Face f; double z; };
  for (const Arm& a : {Arm{Face::mz, TR.z0}, Arm{Face::pz, TR.z1}}) {
    const Frame fr = faceFrame(out, a.f, a.z);
    for (double x : {13.8, -11.0}) traceryWindow(fr, x, 21, 6, 9, tw(p, Head::pointed, 4, true));
    boxOn(fr, -19.6, TR.south, NV.eaves - 0.5, NV.eaves + 0.08, 0, 0.45, p.trim, true);
  }
}

// :200 A pier for a flyer: square, broken by a course, with its stacked pinnacle.
inline void flyerPier(MeshBuilder& out, double x, double z, double y0, double y1, double w, double top, const Pal& p) {
  const Rgb c = p.stone;
  prism(out, x, z, y0, y1, w * 0.72, 4, c, FIXED, w * 0.72, false);
  prism(out, x, z, y1 - 0.5, y1, w * 0.86, 4, p.trim, FIXED, w * 0.86, false);
  gothic::pinnacle(out, x, z, y1, top - y1, w * 0.72, p.trim, 2);
}

// :213 The flyers: at each of OSM's cross-walls, each side, an outer pier on the aisle wall and an inner one between the aisles, each carrying its
// stacked pinnacle, and two tiers of arches, outer pier to inner and inner to the nave's wall.
inline void flyers(MeshBuilder& out, const Pal& p) {
  const Rgb stone = shade(p.stone, 0.97);
  for (const PierT& side : {PIER_SOUTH, PIER_NORTH}) {
    for (double z : FLYERS) {
      flyerPier(out, side.outer, z, CHAPEL_H + 2, 26.6, 1.15, 34.2, p);
      flyerPier(out, side.inner, z, AISLE.h + 1, 31.4, 1.1, 38.2, p);
      const double seat = side.wall + jsSign(side.outer - side.wall) * 0.05;
      const double sgn = jsSign(side.outer - side.wall);
      const double ip = side.inner - sgn * 0.5;
      const double op = side.outer - sgn * 0.55;
      FlyerOpts f1; f1.drop = 2.8;
      FlyerOpts f2; f2.drop = 3.0;
      FlyerOpts f3; f3.drop = 2.6;
      FlyerOpts f4; f4.drop = 2.8;
      flyingButtress(out, {ip, 29.6, z}, {seat, 30.9, z}, 0.62, stone, f1);
      flyingButtress(out, {ip, 25.3, z}, {seat, 26.4, z}, 0.62, stone, f2);
      flyingButtress(out, {op, 26.2, z}, {side.inner + sgn * 0.5, 27.8, z}, 0.6, stone, f3);
      flyingButtress(out, {op, 22.2, z}, {side.inner + sgn * 0.5, 23.6, z}, 0.6, stone, f4);
    }
  }
}

// :243 The same frame moved `d` out: for what stands on a pier's face.
inline Frame faceAt(const Frame& fr, double d) {
  Frame f;
  f.out = fr.out; f.n = fr.n; f.t = fr.t;
  f.P = [fr, d](double u, double y, double dd) { return fr.P(u, y, d + dd); };
  return f;
}

// :251 A TRANSEPT FRONT on `fr` (u is z): the owner's whole composition, from the ground up. `s` which way out in x, `pierD` how far the piers
// stand out of the plane.
inline void transeptFront(MeshBuilder& out, const Frame& fr, double s, double pierD, const Pal& p) {
  const double m = TR.zm;
  const double hw = 7.6;
  const Rgb glass = p.glass;
  // north, the wall itself: the transept's block runs only to −19.6
  if (s < 0) block(out, TR.north, -19.5, TR.z0, TR.z1, 0, NV.eaves, p.stone);
  // the wall between the piers, a little proud of the block
  rect(fr, m - hw, m + hw, 0, NV.eaves, 0.02, p.stone);
  // the portal, its plinth, its steps
  PortalOpts po;
  po.stone = p.stone; po.dark = p.glass; po.door = {0.24, 0.17, 0.12}; po.depth = 1.05; po.orders = 3; po.head = Head::round;
  gothicPortal(fr, m, 0.45, 8, 10.4, po);
  for (int i = 0; i < 2; i++) boxOn(fr, m - 5 + i * 0.3, m + 5 - i * 0.3, i * 0.2, (i + 1) * 0.22, 0, 1.9 - i * 0.4, shade(p.stone, 0.86));
  // over the portal: a string course, and the two rows of round-headed lancets
  boxOn(fr, m - hw, m + hw, 11, 11.45, 0, 0.42, p.trim, true);
  for (double y0 : {11.85, 15.25}) {
    const int n = 6;
    const double sp = 11.0 / n;
    for (int i = 0; i < n; i++) traceryWindow(fr, m - 5.5 + sp * (i + 0.5), y0, sp * 0.62, 2.95, tw(p, Head::round, 1, true, nullptr, &glass));
  }
  // the gallery under the rose
  boxOn(fr, m - hw, m + hw, 18.55, 19, 0, 0.62, p.trim, true);
  BalustradeOpts bo;
  bo.stone = p.trim; bo.d = 0.58; bo.pitch = 0.62; bo.every = 5;
  gothicBalustrade(fr, m - hw + 0.4, m + hw - 0.4, 19, 1.2, bo);
  // the great rose, cut through its sheet of stone
  Rose r1;
  r1.stone = p.stone; r1.glass = glass; r1.spokes = 12; r1.d = 0.34; r1.panel = 5.7;
  roseWindow(fr, m, 25.1, 4.7, r1);
  // the cornice, and over it the gable
  boxOn(fr, m - hw, m + hw, 30.6, NV.eaves + 0.2, 0, 0.6, p.trim, true);
  const double gw = hw - 0.8;
  const double gy = NV.eaves + 0.2;
  const double gt = NV.ridge + 0.8;
  fr.out->quad({{fr.P(m - gw, gy, 0.06), fr.P(m + gw, gy, 0.06), fr.P(m, gt, 0.06), fr.P(m, gt, 0.06)}}, fr.n, UVQ, p.stone, FIXED);
  for (double d : {-1.0, 1.0}) {
    // the coping up each rake, and a pale band inside it
    const UP a{m + d * (gw + 0.35), gy - 0.1};
    const UP b{m, gt + 0.35};
    bar(fr, a, b, 0.55, 0.3, p.trim);
    const double L = jsHypot({b[0] - a[0], b[1] - a[1]});
    fr.out->quad({{fr.P(a[0], a[1] + 0.28, 0.3), fr.P(b[0], b[1] + 0.28, 0.3), fr.P(b[0], b[1] + 0.28, -0.6), fr.P(a[0], a[1] + 0.28, -0.6)}},
                 {fr.t[0] * d * 0.65, (gw / L), fr.t[2] * d * 0.65}, UVQ, shade(p.trim, 1.05), FIXED);
  }
  Rose r2;
  r2.stone = p.stone; r2.glass = glass; r2.spokes = 8; r2.d = 0.2; r2.far = true;
  roseWindow(fr, m, gy + 3.3, 1.35, r2);
  traceryWindow(fr, m, gy + 0.3, 3.2, 1.05, tw(p, Head::round, 2, true, nullptr, &glass));
  // a finial on the apex
  const V3 fp = fr.P(m, 0, 0.1);
  prism(out, fp[0], fp[2], gt + 0.1, gt + 2, 0.3, 4, p.trim, FIXED, 0.03, false);
  // the two sculpted piers either side, and the round turrets on them
  for (double d : {-1.0, 1.0}) {
    const double u = m + d * hw;
    const double w = 1.2;
    boxOn(fr, u - w - 0.1, u + w + 0.1, 0, 1.5, 0, pierD + 0.2, shade(p.stone, 0.92));
    boxOn(fr, u - w, u + w, 1.5, 28, 0, pierD, p.stone);
    // its courses, and a stage of niches over each
    for (double y : {8.4, 14.6, 21.0}) boxOn(fr, u - w - 0.08, u + w + 0.08, y, y + 0.3, 0, pierD + 0.1, p.trim);
    for (double y : {3.0, 9.6, 15.9}) niche(faceAt(fr, pierD), u, y, 1.05, 3.6, 0.02, p.stone, shade(p.glass, 1.1));
    const V3 tp = fr.P(u, 0, pierD * 0.55);
    cappedTurret(out, tp[0], tp[2], 28.4, 36.4, 1.28, p.stone, p.lead);
    // the buttress's stacked pinnacles on its outer corners, the owner's "stacked"
    gothic::pinnacle(out, tp[0] + s * pierD * 0.3, tp[2] + d * 0.9, 28, 7, 0.46, p.trim, 2);
  }
}

// :294 The choir: the apse's clerestory over the ambulatory, its radiating flyers, the Lady Chapel.
inline void chevet(MeshBuilder& out, const Pal& p) {
  const double cz = NV.z1;
  const double r = (NV.x1 - NV.x0) / 2;
  const int facets = 7;
  auto P = [&](int i, double rr) -> P2 {
    const double a = -M_PI / 2 + (double(i) / facets) * M_PI;
    return {NCX + jsSin(a) * rr, cz + jsCos(a) * rr};
  };
  // the ambulatory's walls up to the aisles' height, its roof, with a window in each long facet
  const P2 inner = pt(NCX, cz);
  for (size_t i = 0; i + 1 < AMBULATORY.size(); i++) {
    const EdgeFrame fr = edgeFrame(out, AMBULATORY[i], AMBULATORY[i + 1], inner);
    rect(fr, 0, fr.L, CHAPEL_H - 0.1, AISLE.h, 0, p.stone);
    boxOn(fr, 0, fr.L, AISLE.h - 0.4, AISLE.h + 0.08, 0, 0.35, p.trim);
    if (fr.L > 3.5) traceryWindow(fr, fr.L / 2, CHAPEL_H + 2.8, std::min(3.0, fr.L * 0.5), AISLE.h - CHAPEL_H - 3.4, tw(p, Head::round, 2, true));
    // its slate, up to the apse's wall
    const P2 a = AMBULATORY[i];
    const P2 b = AMBULATORY[i + 1];
    auto toward = [&](const P2& q) -> V3 {
      const double l = jsOr1(jsHypot({q.x - NCX, q.z - cz}));
      return {NCX + ((q.x - NCX) / l) * r, AISLE.h + 4.4, cz + ((q.z - cz) / l) * r};
    };
    out.quad({{{a.x, AISLE.h, a.z}, {b.x, AISLE.h, b.z}, toward(b), toward(a)}}, {fr.n[0] * 0.4, 0.9, fr.n[2] * 0.4}, UVQ, p.slate, FIXED);
  }
  // the apse: its facets up to the eaves, the cone of its roof, a window and a flyer at each
  for (int i = 0; i < facets; i++) {
    const P2 a = P(i, r);
    const P2 b = P(i + 1, r);
    const EdgeFrame fr = edgeFrame(out, a, b, inner);
    rect(fr, 0, fr.L, AISLE.h - 0.1, NV.eaves, 0, p.stone);
    traceryWindow(fr, fr.L / 2, 23.4, fr.L * 0.6, 6.9, tw(p, Head::pointed, 2, true));
    boxOn(fr, 0, fr.L, NV.eaves - 0.5, NV.eaves + 0.08, 0, 0.4, p.trim, true);
    const P2 m{(a.x + b.x) / 2, (a.z + b.z) / 2};
    const double nn = jsOr1(jsHypot({m.x - NCX, m.z - cz}));
    const P2 a2 = P(i, r + 0.45);
    const P2 b2 = P(i + 1, r + 0.45);
    out.quad({{{a2.x, NV.eaves, a2.z}, {b2.x, NV.eaves, b2.z}, {NCX, NV.ridge, cz}, {NCX, NV.ridge, cz}}}, {(m.x - NCX) / nn, 0.72, (m.z - cz) / nn}, UVQ, p.slate, FIXED);
  }
  // the radiating flyers, on the apse's corners
  for (int i = 1; i < facets; i++) {
    const P2 a = P(i, r);
    const double ux = (a.x - NCX) / r;
    const double uz = (a.z - cz) / r;
    const double px = a.x + ux * 7.2;
    const double pz = a.z + uz * 7.2;
    flyerPier(out, px, pz, AISLE.h - 1, 27, 1.1, 34.4, p);
    FlyerOpts f1; f1.drop = 3.4;
    FlyerOpts f2; f2.drop = 3.2;
    flyingButtress(out, {px - ux * 0.5, 26.3, pz - uz * 0.5}, {a.x + ux * 0.05, 30.6, a.z + uz * 0.05}, 0.6, shade(p.stone, 0.97), f1);
    flyingButtress(out, {px - ux * 0.5, 24, pz - uz * 0.5}, {a.x + ux * 0.05, 26, a.z + uz * 0.05}, 0.6, shade(p.stone, 0.97), f2);
  }
  // the Lady Chapel: its walls to 18 m, a window in each facet, its own hipped roof to 25
  const P2 lc = pt(1.3, 40);
  for (size_t i = 0; i < LADY.size(); i++) {
    const P2 a = LADY[i];
    const P2 b = LADY[(i + 1) % LADY.size()];
    const EdgeFrame fr = edgeFrame(out, a, b, lc);
    rect(fr, 0, fr.L, 0, 18, 0, p.stone);
    boxOn(fr, 0, fr.L, 17.5, 18.05, 0, 0.35, p.trim);
    if (fr.L > 1.6 && a.z > 36) traceryWindow(fr, fr.L / 2, 11.5, fr.L * 0.62, 5.2, tw(p, Head::round, 1, true));
    if (a.z > 30 || b.z > 30) out.quad({{{a.x, 18, a.z}, {b.x, 18, b.z}, {lc.x, 25, lc.z}, {lc.x, 25, lc.z}}}, {fr.n[0], 0.7, fr.n[2]}, UVQ, p.slate, FIXED);
  }
}

// :344 The classical WEST FRONT: the porch, two storeys of columns and the pediment, the north tower finished to 38 m and the south a stump at 24.
inline void westFront(MeshBuilder& out, const Pal& p) {
  const double zf = -54.3;
  const double cx = 1.15;
  block(out, cx - 6.55, cx + 6.55, zf + 1.5, -40, 0, 30, p.stone);
  for (double x : {-4.35, -1.35, 1.65, 4.65}) {
    classicalColumn(out, cx + x - 0.15, zf + 0.9, 0.5, 13.5, 0.55, p.stone, monuments::colOpts(ColumnOrder::doric, ColumnTier::mid, M_PI));
    classicalColumn(out, cx + x - 0.15, zf + 0.9, 15.0, 25.5, 0.45, p.stone, monuments::colOpts(ColumnOrder::ionic, ColumnTier::mid, M_PI));
  }
  block(out, cx - 6.8, cx + 6.8, zf, zf + 1.6, 13.5, 15.0, p.trim);
  block(out, cx - 6.8, cx + 6.8, zf, zf + 1.6, 25.5, 27.0, p.trim);
  const Frame west = faceFrame(out, Face::mz, zf + 1.5);
  // the pediment, its raking tops, and the doors and the window behind the columns
  const Frame face = faceFrame(out, Face::mz, zf);
  face.out->quad({{face.P(cx - 6.8, 27, 0), face.P(cx + 6.8, 27, 0), face.P(cx, 31, 0), face.P(cx, 31, 0)}}, {0, 0, -1}, UVQ, p.trim, FIXED);
  for (double d : {-1.0, 1.0}) {
    const double L = jsHypot({6.8, 4});
    face.out->quad({{face.P(cx + d * 6.8, 27, 0), face.P(cx, 31, 0), face.P(cx, 31, -1.4), face.P(cx + d * 6.8, 27, -1.4)}}, {(d * 4) / L, 6.8 / L, 0}, UVQ, shade(p.trim, 1.04), FIXED);
  }
  PortalOpts po;
  po.stone = p.stone; po.dark = p.dark; po.door = {0.24, 0.17, 0.12}; po.depth = 0.6; po.orders = 2;
  gothicPortal(west, cx, 0, 5.2, 9.6, po);
  traceryWindow(west, cx, 16, 3.2, 7.5, tw(p, Head::round, 2, true, &p.trim));
  // the north tower: its two storeys, the belfry, the balustrade at 38; the south, the stump
  struct Tw { double x0, x1, z0, z1; };
  const Tw NT{-17.8, -5.1, -52.5, -40.5};
  const Tw ST{7.6, 20.8, -53.3, -40.4};
  block(out, NT.x0, NT.x1, NT.z0, NT.z1, 0, 30, p.stone);
  block(out, NT.x0 + 1.2, NT.x1 - 1.2, NT.z0 + 1.2, NT.z1 - 1.2, 30, 36.5, p.stone);
  block(out, NT.x0 + 0.7, NT.x1 - 0.7, NT.z0 + 0.7, NT.z1 - 0.7, 36.5, 37.6, p.trim);
  struct Rail { Face f; double plane, t0, t1; };
  for (const Rail& rl : {Rail{Face::mz, NT.z0 + 0.9, NT.x0 + 0.9, NT.x1 - 0.9}, Rail{Face::pz, NT.z1 - 0.9, NT.x0 + 0.9, NT.x1 - 0.9},
                         Rail{Face::mx, NT.x0 + 0.9, NT.z0 + 0.9, NT.z1 - 0.9}, Rail{Face::px, NT.x1 - 0.9, NT.z0 + 0.9, NT.z1 - 0.9}}) {
    BalustradeOpts bo;
    bo.stone = p.trim; bo.d = 0.2; bo.pitch = 0.9;
    gothicBalustrade(faceFrame(out, rl.f, rl.plane), rl.t0, rl.t1, 37.6, 0.9, bo);
  }
  block(out, ST.x0, ST.x1, ST.z0, ST.z1, 0, 24, p.stone);
  block(out, ST.x0 - 0.3, ST.x1 + 0.3, ST.z0 - 0.3, ST.z1 + 0.3, 23.2, 24.2, p.trim);
  box(out, (ST.x0 + ST.x1) / 2, 24.3, (ST.z0 + ST.z1) / 2, 6, 0.1, 5.8, p.lead, FIXED);
  // the towers' faces: tall round-headed openings in moulded frames, courses, pilasters at the corners
  for (const Tw& T : {NT, ST}) {
    const double u = (T.x0 + T.x1) / 2;
    const Frame f = faceFrame(out, Face::mz, T.z0);
    const Frame s = faceFrame(out, T.x0 < 0 ? Face::mx : Face::px, T.x0 < 0 ? T.x0 : T.x1);
    const double v = (T.z0 + T.z1) / 2;
    for (int k = 0; k < 2; k++) {
      const Frame& fr = k == 0 ? f : s;
      const double c = k == 0 ? u : v;
      traceryWindow(fr, c, 2.5, 3.4, 8.2, tw(p, Head::round, 1, true, &p.trim, &p.dark));
      boxOn(fr, (k == 0 ? T.x0 : T.z0) - 0.05, (k == 0 ? T.x1 : T.z1) + 0.05, 12.4, 13, 0, 0.32, p.trim);
      traceryWindow(fr, c, 14.2, 3, 7.4, tw(p, Head::round, 1, true, &p.trim));
    }
  }
  // the belfry's openings, north tower
  struct Bel { Face f; double plane, t; };
  for (const Bel& b : {Bel{Face::mz, NT.z0 + 1.2, (NT.x0 + NT.x1) / 2}, Bel{Face::mx, NT.x0 + 1.2, (NT.z0 + NT.z1) / 2},
                       Bel{Face::px, NT.x1 - 1.2, (NT.z0 + NT.z1) / 2}, Bel{Face::pz, NT.z1 - 1.2, (NT.x0 + NT.x1) / 2}}) {
    traceryWindow(faceFrame(out, b.f, b.plane), b.t, 30.8, 2.8, 5, tw(p, Head::round, 1, true, &p.trim, &p.dark));
  }
}

// :74 eustache
inline void eustache(MeshBuilder& out) {
  const Pal p = pal("#d3c9b4");
  mass(out, p);
  groundStorey(out, p);
  upperWindows(out, p);
  flyers(out, p);
  transeptFront(out, faceFrame(out, Face::px, TR.south), 1, 1.2, p);
  transeptFront(out, faceFrame(out, Face::mx, TR.north), -1, 2.9, p);
  chevet(out, p);
  westFront(out, p);
}

}  // namespace saint_eustache_ts

// saint-eustache.ts:36
inline void saintEustache(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, saint_eustache_ts::EX, saint_eustache_ts::EZ, [](MeshBuilder& q) { saint_eustache_ts::eustache(q); });
}

}  // namespace geo
