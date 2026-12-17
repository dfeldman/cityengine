// landmarks/paris/saint-paul.ts — Saint-Paul-Saint-Louis, the Jesuit church of the Marais: the three-tier front and the dome. Line-by-line;
// `// saint-paul.ts:N`. Drawn straight in the fit's frame. Uses gothic.hpp + paris_gothic.hpp, churches.ts church, kit dome.
#pragma once
#include <array>
#include <vector>
#include "paris_monuments_churches_builders.hpp"

namespace geo {

// saint-paul.ts:13
inline void saintPaul(MeshBuilder& out, const Fit& fit) {
  using namespace gothic;
  using monuments_churches_ts::tr;
  using monuments_churches_ts::fl;
  using monuments_churches_ts::chev;
  using monuments_churches_ts::gab;
  using monuments_churches_ts::relief;
  const palaces::Pal p = monuments::church("#a89f8c", "#3f464b");
  const Rgb lead = p.lead;
  const Rgb door = {0.12, 0.08, 0.055};
  const double front = -fit.hz;
  const double back = fit.hz;
  const double W = std::min(2 * fit.hx, 30.0);
  const double naveW = std::min(W * 0.62, 16.0);
  // the nave and its aisles behind the facade
  block(out, -naveW / 2, naveW / 2, front + 1.5, back - 2, 0, 22, p.stone);
  roof(out, -naveW / 2 - 0.4, naveW / 2 + 0.4, front + 1.5, back - 2, 22, 7, naveW / 2 + 0.4, 0, p.slate);
  block(out, -0.07, 0.07, front + 1.5, back - 2, 28.95, 29.3, lead);
  for (double s : {-1.0, 1.0}) {
    const Face f = s < 0 ? Face::mx : Face::px;
    const double x0 = s < 0 ? -W / 2 : naveW / 2;
    const double x1 = s < 0 ? -naveW / 2 : W / 2;
    block(out, x0, x1, front + 1.5, back - 4, 0, 13, p.stone);
    out.quad({{V3{s * (W / 2 + 0.3), 13, front + 1.5}, V3{s * (W / 2 + 0.3), 13, back - 4}, V3{s * naveW / 2, 16, back - 4}, V3{s * naveW / 2, 16, front + 1.5}}}, {s * 0.3, 0.95, 0}, UVQ, p.slate, 0);
    {
      FlankOpts o = fl(p.stone, p.glass, 4.6, 6.4, Head::round, 1);
      o.share = 0.34; o.far = false; o.plinth = 1; o.cornice = 13;
      o.buttress = FlankOpts::Butt{12.4, 0.5, 0.8, 0, 1};
      flank(faceFrame(out, f, s * W / 2), front + 6, back - 6, 5, o);
    }
    {
      FlankOpts o = fl(p.stone, p.glass, 16.6, 4.6, Head::round, 2);
      o.share = 0.42; o.cornice = 22;
      flank(faceFrame(out, f, s * naveW / 2), front + 6, back - 6, 5, o);
    }
  }
  chevet(out, 0, back - 5.6, naveW / 2, 0, 22, 29, p.stone, p.slate, p.glass, chev(5, 13, 7, Head::round, 1));

  // the frontispiece: three tiers, each set back a little and narrower
  struct Tier { double y0, y1, w, setBack; gothic::Order order; };
  const std::array<Tier, 3> tiers = {{{0, 16, W, 0, gothic::Order::corinthian}, {17.1, 30, W * 0.72, 0.4, gothic::Order::corinthian}, {31.1, 40, W * 0.46, 0.8, gothic::Order::corinthian}}};
  // (the step up to it, the width of the first tier's columns)
  for (int k = 0; k < 3; k++) block(out, -W / 2 + 1 + k * 0.25, W / 2 - 1 - k * 0.25, front - 1.9 + k * 0.6, front, 0, 0.17 * (k + 1), p.trim);
  for (int t = 0; t < 3; t++) {   // :44
    const double y0 = tiers[t].y0, y1 = tiers[t].y1, w = tiers[t].w, setBack = tiers[t].setBack;
    const gothic::Order order = tiers[t].order;
    const double z = front + setBack;
    block(out, -w / 2, w / 2, z, z + 3, y0, y1 + 1.1, p.stone);
    block(out, -w / 2 + 0.1, w / 2 - 0.1, z + 1, z + 3, y1 + 1.1, y1 + 1.16, p.lead);
    const Frame fr = faceFrame(out, Face::mz, z);
    const double r = t == 0 ? 0.56 : t == 1 ? 0.46 : 0.36;
    // paired columns either side of the central bay, and at the ends; a statue in a niche in the bays between
    const double inner = w * 0.14;
    for (double s : {-1.0, 1.0}) {
      for (double u : {inner, inner + r * 3.1, w / 2 - r * 3.6, w / 2 - r * 1.3}) {
        if (t == 2 && u > w / 2 - r * 2) continue;
        engaged(fr, s * u, y0 + (t ? 0 : 0.5), y1, r, p.trim, order);
      }
      const double nu = (inner + r * 3.1 + w / 2 - r * 3.6) / 2;
      if (t < 2) {
        niche(fr, s * nu, y0 + 2.4, t ? 1.3 : 1.7, t ? 4.2 : 5.4, 0.06, p.stone, p.dark);
        statue(out, s * nu, y0 + 2.5, z - 0.1, t ? 3.2 : 4, shade(p.stone, 1.12));
        boxOn(fr, s * nu - 1.4, s * nu + 1.4, y1 - 3, y1 - 2.7, 0, 0.14, p.trim);
      } else {
        statue(out, s * (w / 2 - 0.2), y1 + 1.15, z + 0.2, 2.5, shade(p.stone, 1.12));
      }
    }
    entablature(fr, -w / 2, w / 2, y1, 1.1, 0.7, p.trim);
    // the central opening: the great door on the ground tier, a tall window above
    if (t == 0) {
      DoorOpts dr;
      dr.round = true;
      classicalDoor(fr, 0, 0.5, 4.2, 9.4, p.trim, door, dr);
      PedOpts po;
      po.curved = true;
      pedimentFront(fr, -3.3, 3.3, 11.1, 1.3, 0.5, p.trim, po);
      traceryWindow(fr, 0, 12.7, 2.4, 2.6, tr(p.trim, p.dark, Head::round, 1, true));
      DoorOpts ds;
      ds.pediment = true;
      for (double s : {-1.0, 1.0}) classicalDoor(fr, s * w * 0.33, 0.5, 2.2, 5.6, p.trim, door, ds);
    } else {
      traceryWindow(fr, 0, y0 + 1.6, 3.2, (y1 - y0) * 0.72, tr(p.trim, p.glass, Head::round, 2, t == 2));
    }
    // the scrolls that step each upper tier down to the one below
    if (t > 0) for (double s : {-1.0, 1.0}) volute(fr, s * (tiers[t - 1].w / 2 - 0.6), y0, s * (w / 2 + 0.2), y0 + (t == 1 ? 6.4 : 4.6), 0.4, p.trim);
  }
  const Frame top = faceFrame(out, Face::mz, front + 0.8);
  pedimentFront(top, -W * 0.25, W * 0.25, 41.1, 3.8, 0.75, p.trim, relief(5));
  gable(faceFrame(out, Face::mz, front + 3.6), 0, 30.5, naveW + 1, 0.2, p.stone, gab(std::nullopt, 0.0));
  prism(out, 0, front + 1.3, 44.9, 47.2, 0.1, 4, p.gold, 0, 0.1);
  box(out, 0, 46.4, front + 1.3, 0.55, 0.07, 0.07, p.gold, 0);

  // the dome over the crossing, well back from the street, rising behind the facade: a drum of windows between paired pilasters
  const double cz = front + 1.5 + (back - front) * 0.58;
  block(out, -9.8, 9.8, cz - 9.8, cz + 9.8, 22, 23.4, p.stone);
  prism(out, 0, cz, 22, 32, 9, 16, p.stone);
  for (int i = 0; i < 16; i++) {
    const double a0 = ((double)i / 16) * M_PI * 2;
    const double a1 = ((double)(i + 1) / 16) * M_PI * 2;
    if (i % 2 == 0) {
      const EdgeFrame e = edgeFrame(out, P2{jsSin(a0) * 9, cz + jsCos(a0) * 9}, P2{jsSin(a1) * 9, cz + jsCos(a1) * 9}, P2{0, cz});
      traceryWindow(e, e.L / 2, 24.6, 2.3, 5.6, tr(p.trim, p.glass, Head::round, 1, true));
    } else {
      box(out, jsSin((a0 + a1) / 2) * 8.95, 27.3, cz + jsCos((a0 + a1) / 2) * 8.95, 0.42, 4.5, 0.42, shade(p.stone, 1.05), 0);
    }
  }
  prism(out, 0, cz, 32, 32.6, 9.7, 16, shade(p.stone, 1.03), 0);
  {
    const Rgb ribs = shade(lead, 1.25);
    dome(out, 0, cz, 32.6, 9.2, 15, lead, 16, &ribs);
  }
  prism(out, 0, cz, 47, 51.5, 1.8, 8, p.stone);
  for (int i = 0; i < 8; i++) {
    const double a = (((double)i + 0.5) / 8) * M_PI * 2;
    box(out, jsSin(a) * 1.76, 49.1, cz + jsCos(a) * 1.76, 0.42, 1.5, 0.42, p.dark, 0);
  }
  dome(out, 0, cz, 51.5, 1.9, 1.6, lead, 8);
  prism(out, 0, cz, 53, 55.5, 0.1, 4, p.gold, 0, 0.1);
  box(out, 0, 54.6, cz, 0.6, 0.08, 0.08, p.gold, 0);
}

}  // namespace geo
