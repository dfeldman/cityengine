// landmarks/paris/monuments/saint-augustin.ts — Saint-Augustin (Baltard, 1860-71), the iron-framed church under its great dome. Line-by-line;
// `// saint-augustin.ts:N`. File-local names live in geo::saint_augustin_ts. Uses gothic.hpp + paris_gothic.hpp, churches.ts church, monuments
// common (walls, band, domeOf, drumArches). Math.asin is std::asin, as common.hpp's quarter has it; `**` is std::pow.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace saint_augustin_ts {
using namespace gothic;
using palaces::Pal;
using monuments::church;
using monuments::domeOf;
using monuments::DomeOpts;
using monuments_churches_ts::tr;
using monuments_churches_ts::fl;
using monuments_churches_ts::chev;
using monuments_churches_ts::portal;
using monuments_churches_ts::relief;
using monuments_churches_ts::dome;

constexpr double HX = 19.4;   // :16
constexpr double HZ = 47.55;

inline const Ring& PLAN() {   // :19
  static const Ring r = monuments::ring({
    -10.8, -47.6, 10.8, -47.6, 10.8, -36.8, 12.2, -34.8, 12.1, -31.0, 9.2, -29.7, 16.1, -2.5, 15.9, 4.1, 18.4, 6.7, 18.4, 10.1,
    15.8, 12.5, 15.8, 16.4, 19.4, 19.9, 19.4, 25.1, 15.9, 28.6, 15.8, 32.5, 18.3, 34.9, 18.2, 38.3, 15.7, 40.7, 12.3, 40.7,
    10.0, 38.2, 6.7, 38.2, -6.7, 38.2, -10.0, 38.2, -12.5, 40.7, -15.8, 40.7, -18.3, 38.2, -18.3, 34.9, -15.9, 32.4, -15.9, 28.5,
    -19.4, 25.0, -19.3, 19.9, -15.8, 16.5, -15.8, 12.5, -18.2, 10.0, -18.2, 6.6, -15.9, 4.2, -16.0, -2.4, -9.1, -29.7, -12.1, -31.1,
    -12.1, -34.9, -10.8, -36.8,
  });
  return r;
}

// saint-augustin.ts:31
inline void augustin(MeshBuilder& out) {
  const Pal p = church("#a59c88", "#3d484f");
  const Rgb lead = {0.27, 0.31, 0.35};
  const Rgb red = {0.42, 0.18, 0.12};
  const Rgb door = {0.12, 0.08, 0.055};
  // the chapels and aisles all round to 21 m under a low lead roof; the cornice
  monuments::walls(out, PLAN(), 0, 21, p.stone, &p.lead);
  monuments::band(out, PLAN(), 20.2, 0.9, 0.35, p.trim);
  // the nave's clerestory, eaves at 33 and its roof ridge at 40; the windows down both sides
  block(out, -7.3, 7.3, -38, 8, 21, 33, p.stone);
  roof(out, -7.7, 7.7, -38, 8, 33, 6.5, 7.7, 0.01, p.slate);
  for (double s : {-1.0, 1.0}) {
    FlankOpts o = fl(p.stone, p.glass, 23.5, 6.8, Head::round, 2);
    o.share = 0.54; o.cornice = 33;
    flank(faceFrame(out, s < 0 ? Face::mx : Face::px, s * 7.3), -35.3, 7, 9, o);
  }
  // the chapels' round windows along the widening sides: on the wedge's own walls
  for (double s : {-1.0, 1.0}) {
    const P2 a{s * 9.1, -29.7};
    const P2 b{s * 16.1, -2.5};
    const EdgeFrame e = edgeFrame(out, a, b, P2{0, -15});
    FlankOpts o = fl(p.stone, p.glass, 6.6, 9.4, Head::round, 3);
    o.share = 0.56; o.far = false; o.plinth = 1.2; o.string = true;
    o.buttress = FlankOpts::Butt{19, 0.5, 0.8, 0, 2};
    flank(e, 0.6, e.L - 0.6, 5, o);
  }

  // the crossing under the dome: a square block to 33, the four turrets at its corners with their little domes
  const double dz = 22.4;
  block(out, -15.6, 15.6, dz - 15.6, dz + 15.6, 21, 33, p.stone);
  monuments::band(out, monuments::ring({-15.6, dz - 15.6, 15.6, dz - 15.6, 15.6, dz + 15.6, -15.6, dz + 15.6}), 32.4, 1.0, 0.4, p.trim);
  for (const auto& xz : std::vector<std::array<double, 2>>{{-14.1, 8.3}, {14.1, 8.3}, {-14.1, 36.6}, {14.1, 36.6}}) {
    const double x = xz[0], z = xz[1];
    block(out, x - 3.2, x + 3.2, z - 3.2, z + 3.2, 21, 30, p.stone);
    prism(out, x, z, 30, 37.5, 2.9, 8, p.stone, FIXED);
    for (int i = 0; i < 8; i++) {
      const double a0 = ((double)i / 8) * M_PI * 2;
      const double a1 = ((double)(i + 1) / 8) * M_PI * 2;
      const EdgeFrame e = edgeFrame(out, P2{x + jsSin(a0) * 2.9, z + jsCos(a0) * 2.9}, P2{x + jsSin(a1) * 2.9, z + jsCos(a1) * 2.9}, P2{x, z});
      traceryWindow(e, e.L / 2, 31.2, e.L * 0.56, 4.8, tr(p.trim, p.dark, Head::round, 1, true));
    }
    prism(out, x, z, 37.5, 38.3, 3.2, 8, p.trim, FIXED);
    domeOf(out, x, z, 38.3, 2.9, 4.2, lead, [](double t) { return std::pow(jsCos(std::asin(std::min(1.0, t))), 0.8); }, dome(12, 5));
    prism(out, x, z, 42.4, 44.6, 0.35, 6, lead, FIXED, 0.08);
  }
  // the drum: a plinth, the ring of tall arched windows between pilasters, the cornice
  prism(out, 0, dz, 33, 37, 14.2, 28, p.stone, FIXED);
  prism(out, 0, dz, 37, 50.5, 12.8, 28, p.stone, FIXED);
  for (int i = 0; i < 28; i++) {
    const double a0 = ((double)i / 28) * M_PI * 2;
    const double a1 = ((double)(i + 1) / 28) * M_PI * 2;
    if (i % 2) {
      box(out, jsSin((a0 + a1) / 2) * 12.9, 44.6, dz + jsCos((a0 + a1) / 2) * 12.9, 0.4, 5.9, 0.4, p.trim, FIXED);
      continue;
    }
    const EdgeFrame e = edgeFrame(out, P2{jsSin(a0) * 12.82, dz + jsCos(a0) * 12.82}, P2{jsSin(a1) * 12.82, dz + jsCos(a1) * 12.82}, P2{0, dz});
    traceryWindow(e, e.L / 2, 39.5, 2.1, 8.8, tr(p.trim, p.glass, Head::round, 2, true));
  }
  prism(out, 0, dz, 50.5, 52.2, 13.6, 28, p.trim, FIXED);
  prism(out, 0, dz, 52.2, 53.6, 12.9, 28, p.stone, FIXED);
  // the ribbed cap, a little flattened, the oculi round its foot
  {
    DomeOpts d = dome(28, 10, 16);
    d.rib = Rgb{0.36, 0.38, 0.38};
    domeOf(out, 0, dz, 53.6, 12.9, 17.2, lead, [](double t) { return std::pow(jsCos(std::asin(std::min(1.0, t * 0.98))), 0.9); }, d);
  }
  // the red iron lantern: its ring of posts, the cornice, the spire and the cross
  const double ly = 70.4;
  prism(out, 0, dz, ly, ly + 0.8, 3.2, 12, red, FIXED);
  for (int i = 0; i < 12; i++) {
    const double a = ((double)i / 12) * M_PI * 2;
    box(out, jsSin(a) * 2.7, ly + 4.6, dz + jsCos(a) * 2.7, 0.18, 3.8, 0.18, red, FIXED);
  }
  prism(out, 0, dz, ly + 1, ly + 8, 2.0, 12, p.dark, FIXED);
  prism(out, 0, dz, ly + 8.2, ly + 9.2, 3.1, 12, red, FIXED);
  prism(out, 0, dz, ly + 9.2, ly + 13.0, 2.2, 12, red, FIXED, 0.15);
  box(out, 0, ly + 14.0, dz, 0.07, 1.0, 0.07, p.gold, FIXED);
  box(out, 0, ly + 14.4, dz, 0.45, 0.07, 0.07, p.gold, FIXED);

  // the chevet: the apse beyond the crossing, half-round, and its roof
  {
    ChevetOpts c = chev(7, 9, 11, Head::round, 2);
    c.butt = 1;
    chevet(out, 0, 38.2, 9.8, 0, 26, 30, p.stone, p.lead, p.glass, c);
  }

  // the front on the place: the porch with its three arches, the frieze of the apostles, the great arch with the rose, the gable, the piers
  const double zf = -47.6;
  block(out, -10.8, 10.8, zf, -36.8, 0, 27.5, p.stone);
  const Frame fr = faceFrame(out, Face::mz, zf);
  for (int k = 0; k < 4; k++) block(out, -10.4 + k * 0.4, 10.4 - k * 0.4, zf - 2.2 + k * 0.5, zf, 0, 0.6 - k * 0.15, p.trim);
  // the porch's three round arches between Corinthian shafts
  for (double x : {-5.6, 0.0, 5.6}) gothicPortal(fr, x, 0.8, 4.4, 8.6, portal(p.trim, p.dark, door, 0.85, 3, Head::round));
  for (double x : {-8.3, -2.8, 2.8, 8.3}) engaged(fr, x, 0.6, 9.6, 0.4, p.trim, gothic::Order::corinthian);
  entablature(fr, -10.9, 10.9, 9.6, 1, 0.6, p.trim);
  // the frieze of Christ and the Apostles, each under a little arch, and the gallery's rail over
  {
    gothic::ArcadeOpts ao;
    ao.d = 0.2;
    blindArcade(fr, -8.4, 8.4, 10.9, 2.8, 13, p.trim, p.dark, ao);
  }
  for (int i = 0; i < 13; i++) statue(out, -8.4 + (16.8 * (i + 0.5)) / 13, 10.95, zf - 0.07, 2.1, shade(p.stone, 1.12));
  boxOn(fr, -10.9, 10.9, 13.8, 14.5, 0, 0.5, p.trim, true);
  // the great arch with the rose
  gothicPortal(fr, 0, 14.8, 15.4, 11.8, portal(p.stone, p.stone, p.stone, 0.5, 2, Head::round));
  {
    Rose ro;
    ro.stone = p.trim; ro.glass = p.glass; ro.spokes = 16; ro.d = 0.3;
    roseWindow(frameAt(fr, 0.14), 0, 20.4, 4, ro);
  }
  boxOn(fr, -11.2, 11.2, 26.9, 28, 0, 0.7, p.trim, true);
  pedimentFront(fr, -11.2, 11.2, 28, 7.2, 0.7, p.trim, relief(3));
  box(out, 0, 36.6, zf + 0.4, 0.55, 1.4, 0.45, p.stone, FIXED);
  box(out, 0, 39.2, zf + 0.4, 0.14, 1.3, 0.14, p.stone, FIXED);
  box(out, 0, 39.6, zf + 0.4, 0.7, 0.14, 0.14, p.stone, FIXED);
  // the façade's gable roof running back to the nave
  roof(out, -11.0, 11.0, -47.2, -36.8, 27.5, 7.0, 11.0, 0.01, p.slate);
  for (double s : {-1.0, 1.0}) {
    const double x = s * 11.0;
    block(out, x - 1.2, x + 1.2, zf - 0.3, zf + 2.2, 0, 29.5, p.stone);
    const Frame pier = faceFrame(out, Face::mz, zf - 0.3);
    niche(pier, x, 10.8, 1.2, 3.4, 0.04, p.stone, p.dark);
    niche(pier, x, 3, 1.2, 3.4, 0.04, p.stone, p.dark);
    gothic::pinnacle(out, x, zf + 1.0, 29.5, 3.6, 0.8, p.trim, 2);
    // the two small domed turrets behind the front, where the nave meets it
    const double tz = -38.0;
    prism(out, s * 8.6, tz, 27.5, 34.0, 1.75, 8, p.stone, FIXED);
    monuments::drumArches(out, s * 8.6, tz, 1.75, 29.0, 6, 0.6, 2.8, p.dark, &p.trim);
    domeOf(out, s * 8.6, tz, 34.0, 1.9, 2.4, lead, [](double t) { return jsCos(std::asin(std::min(1.0, t))); }, dome(10, 4));
    prism(out, s * 8.6, tz, 36.4, 37.6, 0.2, 6, p.gold, FIXED, 0.05);
  }
}

}  // namespace saint_augustin_ts

// saint-augustin.ts:27
inline void saintAugustin(MeshBuilder& out, const Fit& fit) {
  monuments::graded(out, fit, saint_augustin_ts::HX, saint_augustin_ts::HZ, [](MeshBuilder& q) { saint_augustin_ts::augustin(q); });
}

}  // namespace geo
