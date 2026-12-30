// landmarks/paris/monuments/churches.ts — La Trinité, Saint-Roch, Saint-Germain-l'Auxerrois, Saint-Germain-des-Prés, and the file's shared helpers
// (STAINED :26, church :27, pointedOn :30, roseOn :41, pinnacle :58; pal :15 is in paris_monuments_churches.hpp). Line-by-line; `// churches.ts:N`.
// Shared helpers live in geo::monuments; the builders' file-local names in geo::monuments_churches_ts. Uses gothic.hpp + paris_gothic.hpp.
#pragma once
#include <array>
#include <vector>
#include "paris_gothic.hpp"
#include "paris_monuments_churches.hpp"

namespace geo {
namespace monuments {

// churches.ts:26 Batch 5's palette: glass that reads as stained, dark blue from outside.
inline const Rgb STAINED = {0.035, 0.05, 0.1};
// churches.ts:27
inline palaces::Pal church(const std::string& stone = "#a39a88", const std::string& slate = "#3d4549") {
  palaces::Pal p = pal(stone, slate);
  p.glass = STAINED;
  p.dark = {0.055, 0.05, 0.05};
  p.lead = {0.25, 0.28, 0.29};
  return p;
}

// churches.ts:30 A pointed (Gothic) opening on a face: a rectangle under a steep triangle meeting at a point, `h` to the point.
inline void pointedOn(MeshBuilder& out, Face f, double plane, double t, double y0, double w, double h, const Rgb& c, double d = 0.08) {
  const double r = w / 2;
  const double spring = y0 + std::max(0.3, h - w * 0.86);
  palaces::rectOn(out, f, plane, t - r, t + r, y0, spring, c, d);
  const V3 n = f == Face::mz ? V3{0, 0, -1} : f == Face::pz ? V3{0, 0, 1} : f == Face::mx ? V3{-1, 0, 0} : V3{1, 0, 0};
  const double off = f == Face::mz || f == Face::mx ? -d : d;
  auto P = [&](double u, double y) -> V3 { return f == Face::mz || f == Face::pz ? V3{t + u, y, plane + off} : V3{plane + off, y, t + u}; };
  out.quad({{P(-r, spring), P(r, spring), P(0, y0 + h), P(0, y0 + h)}}, n, UVQ, c, FIXED);
}

// churches.ts:41 A rose window: a round disc of glass flat on a face, `r` across, with a lighter ring round it.
inline void roseOn(MeshBuilder& out, Face f, double plane, double t, double y, double r, const Rgb& c, const Rgb& ring) {
  const V3 n = f == Face::mz ? V3{0, 0, -1} : f == Face::pz ? V3{0, 0, 1} : f == Face::mx ? V3{-1, 0, 0} : V3{1, 0, 0};
  auto P = [&](double u, double v, double d) -> V3 {
    const double off = f == Face::mz || f == Face::mx ? -d : d;
    return f == Face::mz || f == Face::pz ? V3{t + u, y + v, plane + off} : V3{plane + off, y + v, t + u};
  };
  const int k = 16;
  for (int i = 0; i < k; i++) {
    const double a0 = ((double)i / k) * M_PI * 2;
    const double a1 = ((double)(i + 1) / k) * M_PI * 2;
    out.quad({{P(0, 0, 0.1), P(jsCos(a0) * r, jsSin(a0) * r, 0.1), P(jsCos(a1) * r, jsSin(a1) * r, 0.1), P(0, 0, 0.1)}}, n, UVQ, c, FIXED);
    out.quad({{P(jsCos(a0) * r, jsSin(a0) * r, 0.08), P(jsCos(a0) * (r + 0.5), jsSin(a0) * (r + 0.5), 0.08),
               P(jsCos(a1) * (r + 0.5), jsSin(a1) * (r + 0.5), 0.08), P(jsCos(a1) * r, jsSin(a1) * r, 0.08)}}, n, UVQ, ring, FIXED);
  }
}

// churches.ts:58 A pinnacle: a slim square shaft and a pointed cap. (monuments::pinnacle; gothic::pinnacle is the stacked one.)
inline void pinnacle(MeshBuilder& out, double x, double z, double y0, double h, double w, const Rgb& c) {
  block(out, x - w / 2, x + w / 2, z - w / 2, z + w / 2, y0, y0 + h * 0.55, c);
  prism(out, x, z, y0 + h * 0.55, y0 + h, w * 0.7, 4, c, FIXED, 0.03);
}

}  // namespace monuments

namespace monuments_churches_ts {
using namespace gothic;
using palaces::Pal;
using monuments::church;
using monuments::domeOf;
using monuments::DomeOpts;
using monuments::quarter;

// (C++ convenience: the TS object literals)
inline Tracery tr(const Rgb& stone, const Rgb& glass, Head head, int lights, bool far = false) {
  Tracery t;
  t.stone = stone; t.glass = glass; t.head = head; t.lights = lights; t.far = far;
  return t;
}
inline BalustradeOpts bal(const Rgb& stone, double d, double pitch) {
  BalustradeOpts b;
  b.stone = stone; b.d = d; b.pitch = pitch;
  return b;
}
inline FlankOpts fl(const Rgb& stone, const Rgb& glass, double y0, double h, Head head, int lights) {
  FlankOpts o;
  o.stone = stone; o.glass = glass; o.y0 = y0; o.h = h; o.head = head; o.lights = lights;
  return o;
}
inline ChevetOpts chev(int n, double wy0, double wh, Head head, int lights) {
  ChevetOpts o;
  o.n = n;
  ChevetOpts::Win w;
  w.y0 = wy0; w.h = wh; w.head = head; w.lights = lights;
  o.win = w;
  return o;
}
inline DomeOpts dome(int sides, int steps, int ribs = 0) {
  DomeOpts d;
  d.sides = sides; d.steps = steps; d.ribs = ribs;
  return d;
}
inline PortalOpts portal(const Rgb& stone, const Rgb& dark, const Rgb& door, double depth, int orders, Head head) {
  PortalOpts o;
  o.stone = stone; o.dark = dark; o.door = door; o.depth = depth; o.orders = orders; o.head = head;
  return o;
}
inline LouvredOpts lv(Head head, int lights, std::optional<int> slats = std::nullopt) {
  LouvredOpts o;
  o.head = head; o.lights = lights; o.slats = slats;
  return o;
}
inline PedOpts relief(double n) {
  PedOpts o;
  o.relief = n;
  return o;
}
inline GableOpts gab(std::optional<double> d, std::optional<double> finial, int crockets = 0) {
  GableOpts o;
  o.d = d; o.finial = finial; o.crockets = crockets;
  return o;
}

// ---------------------------------------------------------------------------------------------------------------
// churches.ts:64 LA TRINITÉ (Ballu, 1861-67): the many-storeyed front, the tower in stages to 65 m. OSM way 49872150; -z south.
constexpr double TX = 17.35;   // :70
constexpr double TZ = 46.0;

// churches.ts:76
inline void trinite(MeshBuilder& out) {
  const Pal p = church("#a89f8c", "#3e464b");
  const Rgb door = {0.12, 0.08, 0.055};
  // the body: aisles, nave, its roof, the apse
  block(out, -17.3, 17.3, -30, 34, 0, 14, p.stone);
  roof(out, -17.6, 17.6, -30.2, 34.2, 14, 2.5, 4, 1, p.slate);
  block(out, -9.5, 9.5, -30, 34, 14, 25, p.stone);
  roof(out, -9.9, 9.9, -30, 34, 25, 7, 9.9, 0.01, p.slate);
  block(out, -0.08, 0.08, -30, 34, 31.95, 32.3, p.lead);
  {
    ChevetOpts c = chev(9, 4, 7, Head::round, 2);
    c.lean = true;
    c.butt = 0.9;
    chevet(out, 0, 33.5, 12, 0, 14, 16.5, p.stone, p.slate, p.glass, c);
  }
  chevet(out, 0, 34, 9.5, 14, 25, 32, p.stone, p.slate, p.glass, chev(7, 16, 6.5, Head::round, 2));
  for (double s : {-1.0, 1.0}) {   // :87
    const Face f = s < 0 ? Face::mx : Face::px;
    const Frame aisle = faceFrame(out, f, s * 17.3);
    const Frame nave = faceFrame(out, f, s * 9.5);
    {
      FlankOpts o = fl(p.stone, p.glass, 16, 6.8, Head::round, 2);
      o.share = 0.52; o.cornice = 25;
      flank(nave, -29, 33, 11, o);
    }
    {
      FlankOpts o = fl(p.stone, p.glass, 4, 7, Head::round, 2);
      o.share = 0.56; o.far = false; o.plinth = 1.2; o.string = true; o.cornice = 14;
      flank(aisle, -29, 33, 11, o);
    }
    for (int i = 0; i <= 11; i++) {
      const double u = -29 + (62.0 * i) / 11;
      pilaster(aisle, u, 1.2, 12.8, 0.72, 0.36, p.stone);
      // the scroll over the aisle's roof that takes the place of a flyer, at every other pier, with its urn
      if (i % 2 == 0 && i > 0 && i < 11) {
        volute(faceFrame(out, Face::mz, u), s * 16.6, 14.6, s * 9.8, 21.5, 0.3, p.trim);
        prism(out, s * 16.8, u, 14, 15.5, 0.42, 8, p.trim, FIXED, 0.16, false);
      }
    }
    gothicBalustrade(aisle, -29, 33, 14, 0.75, bal(p.trim, 0.26, 1.2));
    gothicBalustrade(nave, -29, 33, 25, 0.8, bal(p.trim, 0.3, 1.3));
  }
  // the front: the porch of three arches, the storey of the rose, the gable, the corner turrets
  const double zf = -46;
  block(out, -14, 14, zf + 4, -30, 0, 30, p.stone);
  block(out, -13.9, 13.9, zf + 4.1, -30, 30, 30.06, p.lead);
  block(out, -11, 11, zf, zf + 4, 0, 11, p.stone);
  block(out, -10.9, 10.9, zf + 0.1, zf + 4, 11, 11.06, p.lead);
  const Frame porch = faceFrame(out, Face::mz, zf);
  const Frame wall = faceFrame(out, Face::mz, zf + 4);
  for (int k = 0; k < 3; k++) block(out, -11.6 + k * 0.2, 11.6 - k * 0.2, zf - 1.2 + k * 0.4, zf, 0, 0.17 * (k + 1), p.trim);
  for (double x : {-7.0, 0.0, 7.0}) gothicPortal(porch, x, 0.5, 6, 9.2, portal(p.trim, p.dark, door, 0.8, 3, Head::round));
  for (double x : {-10.5, -3.5, 3.5, 10.5}) pilaster(porch, x, 0.5, 9.8, 0.85, 0.4, p.trim);
  entablature(porch, -11, 11, 9.8, 1.2, 0.5, p.trim);
  gothicBalustrade(porch, -11, 11, 11, 1, bal(p.trim, 0.4, 0.72));
  // the four Virtues on the porch's terrace
  for (double x : {-10.5, -3.5, 3.5, 10.5}) { block(out, x - 0.4, x + 0.4, zf + 0.1, zf + 0.9, 11, 12.4, p.trim); statue(out, x, 12.4, zf + 0.5, 2.5, shade(p.stone, 1.12)); }
  // the rose in its panel between the pairs of tall windows, the order that frames it
  {
    Rose ro;
    ro.stone = p.trim; ro.glass = p.glass; ro.spokes = 12; ro.d = 0.34; ro.panel = 4.2;
    roseWindow(wall, 0, 17.6, 3.5, ro);
  }
  for (double x : {-8.6, 8.6}) traceryWindow(wall, x, 13, 3, 8.6, tr(p.trim, p.glass, Head::round, 2));
  for (double x : {-12.6, -4.5, 4.5, 12.6}) engaged(wall, x, 12, 23, 0.5, p.trim, gothic::Order::corinthian);
  entablature(wall, -14, 14, 23, 1.5, 0.6, p.trim);
  pedimentFront(wall, -9.2, 9.2, 24.5, 4.4, 0.75, p.trim, relief(7));
  for (double s : {-1.0, 1.0}) {   // :126
    // the corner turrets, square and pilastered, under their little ribbed domes
    block(out, s * 12.5 - 1.6, s * 12.5 + 1.6, zf + 3, zf + 6.2, 24.5, 33, p.stone);
    for (const BoxFace& bf : boxFaces(out, s * 12.5 - 1.6, s * 12.5 + 1.6, zf + 3, zf + 6.2, {Face::mz, s < 0 ? Face::mx : Face::px})) {
      traceryWindow(bf.fr, bf.m, 26, 1.3, 4.6, tr(p.trim, p.dark, Head::round, 1, true));
    }
    block(out, s * 12.5 - 1.85, s * 12.5 + 1.85, zf + 2.75, zf + 6.45, 32.6, 33.2, p.trim);
    domeOf(out, s * 12.5, zf + 4.6, 33.2, 1.7, 3.2, p.lead, quarter, dome(12, 5, 6));
    prism(out, s * 12.5, zf + 4.6, 36.2, 37.6, 0.2, 6, p.gold, FIXED, 0.03, false);
  }
  // the tower over the front, in stages: the square belfry, the open lantern, the dome, the cross at 65 m
  const double tz = -35;
  block(out, -6.5, 6.5, tz - 6.5, tz + 6.5, 24, 40, p.stone);
  for (const BoxFace& bf : boxFaces(out, -6.5, 6.5, tz - 6.5, tz + 6.5, {Face::mz, Face::pz, Face::mx, Face::px})) {
    for (double d : {-2.5, 2.5}) louvred(bf.fr, bf.m + d, 30.4, 2.3, 7.8, p.trim, p.dark, lv(Head::round, 1, 6));
    for (double u : {bf.u0 + 0.3, bf.m, bf.u1 - 0.3}) pilaster(bf.fr, u, 29.6, 39, 0.7, 0.3, p.trim);
    pedimentFront(bf.fr, bf.u0, bf.u1, 40, 2.8, 0.42, p.trim, relief(3));
  }
  block(out, -6.9, 6.9, tz - 6.9, tz + 6.9, 39.4, 40.4, p.trim);
  for (const auto& xz : std::vector<std::array<double, 2>>{{-6, tz - 6}, {6, tz - 6}, {-6, tz + 6}, {6, tz + 6}}) gothic::pinnacle(out, xz[0], xz[1], 40.4, 4.5, 0.62, p.trim, 2);
  block(out, -4.5, 4.5, tz - 4.5, tz + 4.5, 40.4, 49, p.stone);
  for (const BoxFace& bf : boxFaces(out, -4.5, 4.5, tz - 4.5, tz + 4.5)) {
    louvred(bf.fr, bf.m, 41.2, 3, 6.8, p.trim, p.dark, lv(Head::round, 2, 5));
    for (double u : {bf.u0 + 0.28, bf.u1 - 0.28}) pilaster(bf.fr, u, 40.6, 48.4, 0.5, 0.22, p.trim);
    boxOn(bf.fr, bf.u0 - 0.15, bf.u1 + 0.15, 48.4, 49.05, 0, 0.42, p.trim, true);
  }
  prism(out, 0, tz, 49, 54, 3.4, 12, p.stone, FIXED);
  monuments::drumArches(out, 0, tz, 3.4, 49.6, 8, 1.2, 3.8, p.dark, &p.trim);
  prism(out, 0, tz, 53.8, 54.6, 3.8, 12, p.trim, FIXED);
  domeOf(out, 0, tz, 54.6, 3.4, 5.2, p.lead, quarter, dome(12, 6, 8));
  prism(out, 0, tz, 59.8, 62.2, 0.8, 8, p.lead, FIXED);
  domeOf(out, 0, tz, 62.2, 0.9, 1.2, p.lead, quarter, dome(8, 4));
  box(out, 0, 64.2, tz, 0.08, 0.8, 0.08, p.gold, FIXED);
  box(out, 0, 64.5, tz, 0.4, 0.07, 0.08, p.gold, FIXED);
}

// ---------------------------------------------------------------------------------------------------------------
// churches.ts:163 SAINT-ROCH (Lemercier 1653; front de Cotte 1736): the Baroque front on its steps. OSM way 42722202; long axis x, front -x.
constexpr double RX = 63.4;   // :170
constexpr double RZ = 19.55;

// churches.ts:181
inline void rochFrontZ(MeshBuilder& out) {
  const Pal p = church("#a89f8c", "#3f464b");
  const Rgb door = {0.12, 0.08, 0.055};
  // the body: aisles and chapels, the nave and its roof, the domed Lady Chapel and the Calvary chapel beyond
  block(out, -19.5, 19.5, -53, 40, 0, 14, p.stone);
  roof(out, -19.8, 19.8, -53, 40, 14, 2.5, 4, 1, p.slate);
  block(out, -8, 8, -53, 20, 14, 26, p.stone);
  roof(out, -8.4, 8.4, -53, 20, 26, 7, 8.4, 0.01, p.slate);
  block(out, -0.08, 0.08, -53, 20, 32.95, 33.3, p.lead);
  // the short transept
  block(out, -15, 15, -14, 0, 14, 26, p.stone);
  roof(out, -15.2, 15.2, -14.2, 0.2, 26, 6, 0.01, 7, p.slate);
  for (double s : {-1.0, 1.0}) {   // :193
    const Face f = s < 0 ? Face::mx : Face::px;
    const Frame nave = faceFrame(out, f, s * 8);
    {
      FlankOpts o = fl(p.stone, p.glass, 16.4, 7, Head::round, 2);
      o.share = 0.5; o.cornice = 26;
      flank(nave, -52.5, -14, 7, o);
      flank(nave, 0, 20, 4, o);
    }
    const Frame aisle = faceFrame(out, f, s * 19.5);
    {
      FlankOpts o = fl(p.stone, p.glass, 3.5, 8, Head::round, 2);
      o.share = 0.54; o.plinth = 1; o.cornice = 14;
      FlankOpts::Butt b{13, 0.55, 0.85, 0, 1};
      o.buttress = b;
      flank(aisle, -52.5, 40, 16, o);
    }
    const Frame trf = faceFrame(out, f, s * 15);
    traceryWindow(trf, -7, 15.5, 5, 9, tr(p.trim, p.glass, Head::round, 3, true));
    pedimentFront(trf, -14, 0, 26, 5.6, 0.45, p.trim);
    gable(trf, -7, 26, 13.4, 5.4, p.stone, gab(0.02, 0.0));
    // the scroll on each bay between the transept and the front, over the aisle's roof
    for (double z = -46; z < -18; z += 11) volute(faceFrame(out, Face::mz, z), s * 18.8, 14.5, s * 8.3, 21.5, 0.3, p.trim);
  }
  // the Lady Chapel's drum and dome, its lantern
  prism(out, 0, 28, 14, 24, 7.5, 20, p.stone, FIXED);
  for (int i = 0; i < 8; i++) {
    const double a0 = ((double)i / 8) * M_PI * 2;
    const double a1 = ((double)(i + 1) / 8) * M_PI * 2;
    const EdgeFrame e = edgeFrame(out, P2{jsSin(a0) * 7.5, 28 + jsCos(a0) * 7.5}, P2{jsSin(a1) * 7.5, 28 + jsCos(a1) * 7.5}, P2{0, 28});
    traceryWindow(e, e.L / 2, 16, e.L * 0.5, 6, tr(p.trim, p.glass, Head::round, 1, true));
  }
  prism(out, 0, 28, 23.6, 24.4, 7.9, 20, p.trim, FIXED);
  domeOf(out, 0, 28, 24.4, 7.3, 6.5, p.lead, quarter, dome(20, 7, 10));
  prism(out, 0, 28, 30.8, 33, 1, 8, p.trim, FIXED);
  domeOf(out, 0, 28, 33, 1.1, 1.1, p.lead, quarter, dome(8, 3));
  block(out, -12, 12, 40, 63.4, 0, 15, p.stone);
  roof(out, -12.2, 12.2, 40, 63.4, 15, 3, 6, 3, p.slate);
  for (double s : {-1.0, 1.0}) {
    FlankOpts o = fl(p.stone, p.glass, 5, 8, Head::round, 2);
    o.cornice = 15;
    flank(faceFrame(out, s < 0 ? Face::mx : Face::px, s * 12), 40, 63, 4, o);
  }
  // THE FRONT on the Rue Saint-Honoré: the steps, two storeys of paired columns, the scrolls, the pediment
  const double zf = -63.4;
  for (int k = 0; k < 6; k++) block(out, -10 - (5 - k) * 0.15, 10 + (5 - k) * 0.15, zf + k * 0.55, -53, 0, 0.3 * (k + 1), k % 2 ? p.stone : p.trim);
  block(out, -12, 12, -57.5, -53, 0, 17, p.stone);
  block(out, -7.5, 7.5, -57.5, -53, 17, 29, p.stone);
  block(out, -11.9, 11.9, -56.5, -53, 17, 17.06, p.lead);
  block(out, -7.4, 7.4, -56.5, -53, 29, 29.06, p.lead);
  const Frame w = faceFrame(out, Face::mz, -57.5);
  // the lower storey: its Doric pairs, the three portals; the entablature broken forward over the pairs
  for (double x : {-9.6, -8.2, -2.4, -1.0, 1.0, 2.4, 8.2, 9.6}) engaged(w, x, 1.8, 14.8, 0.56, p.trim, gothic::Order::doric);
  entablature(w, -12.3, 12.3, 14.8, 2.2, 0.72, p.trim);
  {
    DoorOpts d;
    d.round = false; d.pediment = true;
    classicalDoor(w, 0, 1.8, 2.9, 7.4, p.trim, door, d);
  }
  for (double s : {-1.0, 1.0}) {
    classicalDoor(w, s * 5.3, 1.8, 2.2, 5.4, p.trim, door, DoorOpts{});
    traceryWindow(w, s * 5.3, 9.1, 2.2, 4.4, tr(p.trim, p.glass, Head::round, 1, true));
    block(out, s * 11.6 - 0.45, s * 11.6 + 0.45, -57.9, -57, 17, 17.5, p.trim);
    prism(out, s * 11.6, -57.45, 17.5, 19, 0.46, 8, p.trim, FIXED, 0.22);
  }
  traceryWindow(w, 0, 10.4, 3.2, 3.6, tr(p.trim, p.glass, Head::round, 2, true));
  // the upper storey: its Corinthian pairs, the window, a niche either side, and the scrolls joining it to the lower
  for (double x : {-6.9, -5.6, -1.9, 1.9, 5.6, 6.9}) engaged(w, x, 17, 26.5, 0.44, p.trim, gothic::Order::corinthian);
  entablature(w, -7.8, 7.8, 26.5, 1.7, 0.62, p.trim);
  {
    Tracery t = tr(p.trim, p.glass, Head::round, 2);
    t.screen = Tracery::Screen{-1.4, 1.4, 17.2, 26.3, 0.2};
    traceryWindow(w, 0, 18, 2.9, 7, t);
  }
  for (double s : {-1.0, 1.0}) {
    niche(w, s * 3.75, 18.4, 1.2, 4, 0.05, p.stone, p.dark);
    volute(w, s * 11.4, 17, s * 7.6, 23, 0.42, p.trim);
  }
  pedimentFront(w, -8, 8, 28.2, 3.7, 0.85, p.trim, relief(5));
  prism(out, 0, -57, 31.8, 33.4, 0.1, 4, p.gold, FIXED, 0.1);
  box(out, 0, 32.9, -57, 0.45, 0.06, 0.06, p.gold, FIXED);
}

// churches.ts:176
inline void roch(MeshBuilder& out) {
  // (drawn long along z with its front at -z, and turned to the first attempt's frame)
  gothic::turned(out, [](MeshBuilder& q) { rochFrontZ(q); });
}

// ---------------------------------------------------------------------------------------------------------------
// churches.ts:255 SAINT-GERMAIN-L'AUXERROIS: the flamboyant porch, rose and gable, the Romanesque tower, and Ballu's belfry on the place.
constexpr double GX = 39.15;   // :263
constexpr double GZ = 20.3;
constexpr double SGA_APSE_X = 26;   // :268 where the straight body ends and the apse begins
constexpr double SGA_APSE_DEPTH = 12.6;   // :269 how far the apse reaches past it

// churches.ts:274
inline void auxerrois(MeshBuilder& out) {
  const Pal p = church("#a59c89", "#3f4649");
  // the body: chapels, aisles, the high nave and choir, the apse
  const double AX = SGA_APSE_X;
  block(out, -33, AX, -20.3, 20.3, 0, 11, p.stone);
  roof(out, -33, AX, -20.6, 20.6, 11, 2.5, 1, 4, p.slate);
  block(out, -33, AX, -7.5, 7.5, 11, 21, p.stone);
  roof(out, -33.2, AX, -7.9, 7.9, 21, 9, 0.01, 7.9, p.slate);
  // the windows, one to a bay, and at each division a flyer from a pier on the aisles to the nave's wall
  for (int side = 0; side < 2; side++) {   // :283
    const double sd = side == 0 ? -1 : 1;
    const Face f = side == 0 ? Face::mz : Face::pz;
    const Frame nave = faceFrame(out, f, sd * 7.5);
    const Frame aisle = faceFrame(out, f, sd * 20.3);
    for (double x = -28; x < AX - 2.5; x += 5.6) {
      traceryWindow(nave, x, 12.8, 3, 7.2, tr(p.stone, p.glass, Head::pointed, 2, true));
      traceryWindow(aisle, x, 2.2, 3.4, 7.6, tr(p.trim, p.glass, Head::pointed, 3));
      const double xd = x + 2.8;
      if (xd > AX - 3) continue;
      const double py = sd * 13.5;
      block(out, xd - 0.5, xd + 0.5, py - 0.6, py + 0.6, 11, 17.5, p.stone);
      gothic::pinnacle(out, xd, py, 17.5, 5, 0.75, p.trim);
      FlyerOpts fo;
      fo.drop = 2.8;
      flyingButtress(out, {xd, 17.2, py - sd * 0.6}, {xd, 20.4, sd * 7.55}, 0.55, shade(p.stone, 0.97), fo);
    }
    gothicBalustrade(aisle, -33, AX, 11, 0.9, bal(p.trim, 0.3, 1.2));
  }
  // the apse at +x, its chapels' ring and the high choir, drawn long along z and turned to the frame
  const size_t v0 = out.positions.size();
  gothic::turned(out, [&](MeshBuilder& q) {
    ChevetOpts c1 = chev(11, 2.2, 7.6, Head::pointed, 3);
    c1.lean = true;
    c1.butt = 0.9;
    chevet(q, 0, AX, 20.3, 0, 11, 13.6, p.stone, p.slate, p.glass, c1);
    ChevetOpts c2 = chev(7, 12.8, 7.2, Head::pointed, 2);
    c2.rad = ChevetOpts::Rad{6, 11, 17.5, 20.4};
    chevet(q, 0, AX, 7.5, 11, 21, 30, p.stone, p.slate, p.glass, c2);
  });
  // squash it along x into OSM's flat chevet (normals by the inverse scale)
  const double sx = SGA_APSE_DEPTH / 20.3;
  for (size_t i = v0; i < out.positions.size(); i += 3) {
    out.positions[i] = AX + (out.positions[i] - AX) * sx;
    const double nx = out.normals[i] / sx, ny = out.normals[i + 1], nz = out.normals[i + 2];
    const double l = jsOr1(jsHypot({nx, ny, nz}));
    out.normals[i] = nx / l; out.normals[i + 1] = ny / l; out.normals[i + 2] = nz / l;
  }
  // the Romanesque tower by the south transept, its pyramid roof; twin round-headed openings in its belfry stage
  block(out, 4, 10, 7.5, 13.5, 11, 32, p.stone);
  for (const BoxFace& bf : boxFaces(out, 4, 10, 7.5, 13.5, {Face::pz, Face::mx, Face::px})) {
    for (double d : {-1.25, 1.25}) louvred(bf.fr, bf.m + d, 24.6, 1.6, 5.4, p.trim, p.dark, lv(Head::round, 1, 5));
    blindArcade(bf.fr, bf.u0 + 0.3, bf.u1 - 0.3, 20, 3.4, 4, p.trim, shade(p.stone, 0.62));
    boxOn(bf.fr, bf.u0 - 0.1, bf.u1 + 0.1, 31.6, 32.05, 0, 0.36, p.trim, true);
  }
  roof(out, 3.8, 10.2, 7.3, 13.7, 32, 6, 3.2, 3.2, p.slate);
  // the front: the gable with its rose, and the porch across it
  const double xf = -33;
  const Frame fw = faceFrame(out, Face::mx, xf);
  gable(fw, 0, 21, 15, 9, p.stone, gab(0.02, 1.8, 4));
  {
    Rose ro;
    ro.stone = p.trim; ro.glass = p.glass; ro.spokes = 12; ro.d = 0.3;
    roseWindow(fw, 0, 16.2, 3.4, ro);
  }
  gothicBalustrade(fw, -7.5, 7.5, 21, 0.85, bal(p.trim, 0.34, 0.9));
  traceryWindow(fw, 0, 24.2, 2.3, 3.2, tr(p.trim, p.glass, Head::pointed, 2, true));
  for (double s : {-1.0, 1.0}) {
    block(out, xf - 0.9, xf + 0.2, s * 7.8 - 0.6, s * 7.8 + 0.6, 0, 22, p.stone);
    gothic::pinnacle(out, xf - 0.4, s * 7.8, 22, 6, 0.6, p.trim, 2);
    traceryWindow(fw, s * 13.5, 10.8, 4.2, 8.4, tr(p.trim, p.glass, Head::pointed, 3, true));
  }
  block(out, -39.15, xf, -13, 13, 0, 9.5, p.stone);
  block(out, -39.1, xf, -12.9, 12.9, 9.5, 9.56, p.lead);
  const Frame porch = faceFrame(out, Face::mx, -39.15);
  for (int i = 0; i < 5; i++) {
    const double z = -10.4 + i * 5.2;
    gothicPortal(porch, z, 0, 4.2, 7.9, portal(p.stone, p.dark, {0.22, 0.16, 0.12}, 0.75, 2, Head::pointed));
    gothic::pinnacle(out, -39.3, z - 2.6, 9.5, 4.5, 0.8, p.trim);
  }
  gothic::pinnacle(out, -39.3, 13, 9.5, 4.5, 0.8, p.trim);
  gothicBalustrade(porch, -13, 13, 9.5, 0.95, bal(p.trim, 0.3, 0.8));
  // the belfry on the place (Ballu, 1860): four storeys of Gothic openings in depth, the corner pinnacles, the spire
  const double bx = -34;
  const double bz = 29;
  block(out, bx - 4.75, bx + 4.75, bz - 5.75, bz + 5.75, 0, 36, p.stone);
  for (const BoxFace& bf : boxFaces(out, bx - 4.75, bx + 4.75, bz - 5.75, bz + 5.75)) {
    gothicPortal(bf.fr, bf.m, 0, 3.8, 7, portal(p.trim, p.dark, {0.12, 0.08, 0.055}, 0.65, 2, Head::pointed));
    traceryWindow(bf.fr, bf.m, 10, 2.2, 6.4, tr(p.trim, p.glass, Head::pointed, 2, true));
    traceryWindow(bf.fr, bf.m, 19, 2.8, 6.8, tr(p.trim, p.glass, Head::pointed, 2, true));
    louvred(bf.fr, bf.m, 27.4, 4, 7.8, p.trim, p.dark, lv(Head::pointed, 2, 6));
    for (double y : {8.6, 17.4, 26.0}) boxOn(bf.fr, bf.u0 - 0.1, bf.u1 + 0.1, y, y + 0.34, 0, 0.3, p.trim, true);
    for (double u : {bf.u0 + 0.05, bf.u1 - 0.05}) buttress(bf.fr, u, 0, 34, 0.95, 0.95, p.stone, 4);
    gothicBalustrade(bf.fr, bf.u0, bf.u1, 36, 0.9, bal(p.trim, 0.34, 1));
    gable(bf.fr, bf.m, 35.6, 5, 3, p.stone, gab(0.1, 0.8));
  }
  for (const auto& xz : std::vector<std::array<double, 2>>{{-4.75, -5.75}, {4.75, -5.75}, {-4.75, 5.75}, {4.75, 5.75}}) gothic::pinnacle(out, bx + xz[0], bz + xz[1], 36, 6, 0.7, p.trim, 2);
  {
    SpireOpts so;
    so.rib = p.lead; so.lucarnes = 4; so.lucarneAt = 0.1; so.lucarneW = 0.7; so.cross = p.gold; so.dark = p.dark;
    spire(out, bx, bz, 36, 14, 4.6, p.slate, so);
  }
}

// ---------------------------------------------------------------------------------------------------------------
// churches.ts:362 SAINT-GERMAIN-DES-PRÉS: the Romanesque tower and spire, the nave, the Gothic choir with its early flyers. -z west.
constexpr double SGX = 19.05;   // :375
constexpr double SGZ = 52.1;

// churches.ts:381
inline void sgdp(MeshBuilder& out) {
  const Pal p = church("#a39a88", "#3b4347");
  const double ax = -0.5;
  struct { double x, eaves, ridge; } N{5.6, 18.5, 26};
  struct { double x, eaves; } A{13.4, 10};
  // the nave: aisles and chapels under their lean-to, the high walls, the long roof with its lead crest
  block(out, ax - A.x, ax + A.x, -35, 0, 0, A.eaves, p.stone);
  block(out, ax - N.x, ax + N.x, -35, 0, A.eaves, N.eaves, p.stone);
  roof(out, ax - N.x - 0.4, ax + N.x + 0.4, -35, 0.2, N.eaves, N.ridge - N.eaves, N.x + 0.4, 0.01, p.slate);
  block(out, ax - 0.08, ax + 0.08, -35, 0, N.ridge - 0.05, N.ridge + 0.25, p.lead);
  // the choir: a metre and a half taller
  struct { double x, eaves, ridge; } C{5.8, 20, 27.5};
  block(out, ax - A.x, ax + A.x, 0, 37, 0, 11, p.stone);
  block(out, ax - C.x, ax + C.x, 0, 37, 11, C.eaves, p.stone);
  roof(out, ax - C.x - 0.4, ax + C.x + 0.4, -0.2, 37, C.eaves, C.ridge - C.eaves, C.x + 0.4, 0.01, p.slate);
  for (double s : {-1.0, 1.0}) {   // :396
    const Face f = s < 0 ? Face::mx : Face::px;
    // the lean-tos, up to the high wall
    auto sl = [&](double z0, double z1, double e0, double e1, double up, double xn) {
      (void)e1;
      out.quad({{V3{ax + s * (A.x + 0.35), e0, z0}, V3{ax + s * (A.x + 0.35), e0, z1}, V3{ax + s * xn, up, z1}, V3{ax + s * xn, up, z0}}}, {s * 0.34, 0.94, 0}, UVQ, p.slate, FIXED);
    };
    sl(-35, 0, A.eaves, A.eaves, A.eaves + 3.6, N.x);
    sl(0, 37, 11, 11, 15, C.x);
    const Frame nave = faceFrame(out, f, ax + s * N.x);
    const Frame aisle = faceFrame(out, f, ax + s * A.x);
    const Frame choir = faceFrame(out, f, ax + s * C.x);
    // the nave's round-headed clerestory, and the aisle windows between their shallow buttresses
    {
      FlankOpts o = fl(p.stone, p.glass, 12.4, 4.6, Head::round, 1);
      o.share = 0.42; o.cornice = N.eaves;
      flank(nave, -34.5, -0.5, 7, o);
    }
    {
      FlankOpts o = fl(p.trim, p.glass, 2.9, 5.4, Head::round, 1);
      o.share = 0.46; o.far = false; o.plinth = 1.1; o.string = true; o.cornice = A.eaves;
      o.buttress = FlankOpts::Butt{8.8, 0.85, 1.0, 0, 2};
      flank(aisle, -34.5, -0.5, 7, o);
    }
    // the choir's lancets over its aisles, and its flyers: the earliest in Paris, plain and steep
    {
      FlankOpts o = fl(p.stone, p.glass, 14.6, 4.6, Head::pointed, 1);
      o.share = 0.42; o.cornice = C.eaves;
      flank(choir, 1, 36.5, 6, o);
    }
    {
      FlankOpts o = fl(p.trim, p.glass, 3, 5.8, Head::round, 2);
      o.far = false; o.plinth = 1.1; o.string = true; o.cornice = 11;
      o.buttress = FlankOpts::Butt{9.8, 0.9, 1.0, 0, 2};
      flank(aisle, 8, 36.5, 5, o);
    }
    {
      FlyersOpts fo;
      fo.w = 1; fo.pin = 2.6;
      flyers(out, {3.8, 9.7, 15.6, 21.5, 27.4, 33.3}, ax + s * 11.8, 11, 17, ax + s * C.x, 19.4, p.stone, fo);
    }
    // the transept's arm, its gable and a big round head
    const Frame trf = faceFrame(out, f, ax + s * A.x);
    rect(trf, -1.2, 7.4, 0, 19, 0.5, p.stone);
    boxOn(trf, -1.2, 7.4, 0, 1.2, 0.5, 0.75, shade(p.stone, 0.92));
    traceryWindow(frameAt(trf, 0.5), 3.1, 7.2, 3.6, 8.2, tr(p.trim, p.glass, Head::round, 2));
    gable(frameAt(trf, 0.5), 3.1, 19, 8.6, 5.5, p.stone, gab(std::nullopt, 1.2));
    block(out, std::min(ax + s * A.x, ax + s * 5), std::max(ax + s * A.x, ax + s * 5), -1.2, 7.4, 11, 19, p.stone);
    roof(out, std::min(ax + s * (A.x + 0.5), ax + s * 5.4), std::max(ax + s * (A.x + 0.5), ax + s * 5.4), -1.5, 7.7, 19, 5.5, 0.01, 4.6, p.slate);
    // the stump of the choir's tower, by the transept, under its slate cap
    block(out, ax + s * 8.9 - 2.6, ax + s * 8.9 + 2.6, 8.4, 13.6, 11, 25, p.stone);
    roof(out, ax + s * 8.9 - 2.9, ax + s * 8.9 + 2.9, 8.1, 13.9, 25, 3.8, 2.9, 2.9, p.slate);
    for (const BoxFace& bf : boxFaces(out, ax + s * 8.9 - 2.6, ax + s * 8.9 + 2.6, 8.4, 13.6, {s < 0 ? Face::mx : Face::px, Face::pz})) {
      louvred(bf.fr, bf.m, 19, 2, 4.6, p.stone, p.dark, lv(Head::round, 1));
      blindArcade(bf.fr, bf.m - 2.2, bf.m + 2.2, 14.2, 3.2, 4, p.trim, shade(p.stone, 0.62));
      boxOn(bf.fr, bf.m - 2.65, bf.m + 2.65, 24.7, 25.05, 0, 0.3, p.trim);
    }
  }
  // the chevet: the ambulatory's radiating chapels, each with its window, under their lean-to; the apse over them
  {
    ChevetOpts c1 = chev(9, 3, 5.8, Head::round, 1);
    c1.lean = true;
    c1.butt = 1;
    chevet(out, ax, 37, 13.4, 0, 11, 14.4, p.stone, p.slate, p.glass, c1);
    ChevetOpts c2 = chev(7, 13.4, 5.4, Head::pointed, 1);
    c2.rad = ChevetOpts::Rad{6, 11, 17, 19.4};
    chevet(out, ax, 37, C.x, 11, C.eaves, C.ridge, p.stone, p.slate, p.glass, c2);
  }

  // THE WEST TOWER: the porch and lower storeys to 34.7, the corner pinnacles, the belfry to 42.8, the spire to 60
  const double tx = -2.0;
  const double tz = -41.6;
  block(out, -7.0, 4.8, -46.3, -35.5, 0, 34.7, p.stone);
  block(out, -7.05, 4.85, -46.35, -35.45, 0, 1.4, shade(p.stone, 0.88));
  for (const BoxFace& bf : boxFaces(out, -7.0, 4.8, -46.3, -35.5, {Face::mz, Face::mx, Face::px})) {   // :439
    for (double y : {10.5, 20.5, 28.0}) boxOn(bf.fr, bf.u0 - 0.05, bf.u1 + 0.05, y, y + 0.42, 0, 0.3, p.trim, true);
    for (double u : {bf.u0 + 0.5, bf.u1 - 0.5}) buttress(bf.fr, u, 0, 28, 1.2, 1.1, p.stone, 3);
    const double mm = bf.f == Face::mz ? tx + 0.1 : bf.m;
    if (bf.f != Face::mz) traceryWindow(bf.fr, mm, 5, 1.9, 4.2, tr(p.trim, p.dark, Head::round, 1));
    traceryWindow(bf.fr, mm, 13, 1.9, 5.8, tr(p.trim, p.glass, Head::round, 1, true));
    for (double d : {-1.7, 1.7}) louvred(bf.fr, mm + d, 21.6, 1.5, 5.2, p.trim, p.dark, lv(Head::round, 1));
    blindArcade(bf.fr, bf.u0 + 1.2, bf.u1 - 1.2, 29.2, 4.6, 6, p.trim, shade(p.stone, 0.6));
    boxOn(bf.fr, bf.u0 - 0.15, bf.u1 + 0.15, 34.3, 34.85, 0, 0.42, p.trim, true);
  }
  // the door of 1607: a Doric porch of a pair of columns, a pediment; the Romanesque portal's jambs behind it
  const Frame west = faceFrame(out, Face::mz, -46.3);
  rect(west, -6, 2, 0, 9.5, 0.14, shade(p.stone, 0.96));
  {
    DoorOpts d;
    d.round = true;
    classicalDoor(west, tx + 0.1, 0, 2.7, 5.3, p.trim, {0.11, 0.08, 0.06}, d);
  }
  for (double s : {-1.0, 1.0}) {
    engaged(west, tx + 0.1 + s * 2.35, 0.2, 7, 0.34, p.trim, gothic::Order::doric);
    engaged(west, tx + 0.1 + s * 3.25, 0.2, 7, 0.34, p.trim, gothic::Order::doric);
  }
  entablature(west, tx + 0.1 - 3.8, tx + 0.1 + 3.8, 7, 1.2, 0.5, p.trim);
  pedimentFront(west, tx + 0.1 - 3.9, tx + 0.1 + 3.9, 8.2, 1.7, 0.75, p.trim, relief(3));
  for (int k = 0; k < 2; k++) block(out, tx - 3.6 + k * 0.3, tx + 3.8 - k * 0.3, -47.6 + k * 0.5, -46.3, 0, 0.17 * (k + 1), p.trim);
  // the stones the corners end in: small pyramids, on the wide stage
  for (const auto& xz : std::vector<std::array<double, 2>>{{-6.4, -45.7}, {4.2, -45.7}, {-6.4, -36.1}, {4.2, -36.1}}) gothic::pinnacle(out, xz[0], xz[1], 34.7, 3.4, 0.62, p.stone);
  // the belfry's twin arches on each face, its corbel table, and the ribbed spire with its lucarnes
  block(out, tx - 4.25, tx + 4.25, tz - 4.05, tz + 4.05, 34.7, 42.8, p.stone);
  for (const BoxFace& bf : boxFaces(out, tx - 4.25, tx + 4.25, tz - 4.05, tz + 4.05)) {
    for (double d : {-1.85, 1.85}) louvred(bf.fr, bf.m + d, 36, 2.3, 5.6, p.trim, p.dark, lv(Head::round, 2, 5));
    for (double u : {bf.u0 + 0.15, bf.u1 - 0.15}) rect(bf.fr, u - 0.14, u + 0.14, 34.8, 42, 0.14, p.trim);
    for (double u = bf.u0 + 0.35; u < bf.u1 - 0.1; u += 0.9) boxOn(bf.fr, u - 0.14, u + 0.14, 41.9, 42.3, 0, 0.28, p.trim);
    boxOn(bf.fr, bf.u0 - 0.2, bf.u1 + 0.2, 42.3, 42.82, 0, 0.42, p.trim, true);
  }
  {
    SpireOpts so;
    so.rib = p.lead; so.lucarnes = 4; so.lucarneAt = 0.16; so.lucarneW = 0.5; so.cross = p.gold; so.dark = p.dark;
    spire(out, tx, tz, 42.8, 17.2, 4.4, p.slate, so);
  }
  for (double s : {-1.0, 1.0}) {
    for (double t : {-1.0, 1.0}) {
      prism(out, tx + s * 4.15, tz + t * 3.95, 42.8, 43.9, 0.62, 8, p.stone, FIXED, 0.62, false);
      prism(out, tx + s * 4.15, tz + t * 3.95, 43.9, 45.3, 0.68, 8, p.slate, FIXED, 0.03, false);
    }
  }
}

}  // namespace monuments_churches_ts

// churches.ts:72
inline void laTrinite(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, monuments_churches_ts::TX, monuments_churches_ts::TZ, [](MeshBuilder& q) { monuments_churches_ts::trinite(q); });
}
// churches.ts:172
inline void saintRoch(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, monuments_churches_ts::RX, monuments_churches_ts::RZ, [](MeshBuilder& q) { monuments_churches_ts::roch(q); });
}
// churches.ts:270
inline void saintGermainAuxerrois(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, monuments_churches_ts::GX, monuments_churches_ts::GZ, [](MeshBuilder& q) { monuments_churches_ts::auxerrois(q); });
}
// churches.ts:377
inline void saintGermainDesPres(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, monuments_churches_ts::SGX, monuments_churches_ts::SGZ, [](MeshBuilder& q) { monuments_churches_ts::sgdp(q); });
}

}  // namespace geo
