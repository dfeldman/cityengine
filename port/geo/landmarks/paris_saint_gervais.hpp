// landmarks/paris/saint-gervais.ts — Saint-Gervais-Saint-Protais: the Gothic body and the classical front of three orders. Line-by-line;
// `// saint-gervais.ts:N`. Drawn straight in the fit's frame (no fitted/graded). Uses gothic.hpp + paris_gothic.hpp, churches.ts church.
#pragma once
#include <array>
#include <vector>
#include "paris_monuments_churches_builders.hpp"

namespace geo {
namespace saint_gervais_ts {
using namespace gothic;
using palaces::Pal;
using monuments::church;
using monuments_churches_ts::tr;
using monuments_churches_ts::bal;
using monuments_churches_ts::fl;
using monuments_churches_ts::chev;
using monuments_churches_ts::lv;
using monuments_churches_ts::gab;
using monuments_churches_ts::relief;

struct OrderRow { double w, y0, y1, r; gothic::Order o; double d; std::vector<double> col; };

}  // namespace saint_gervais_ts

// saint-gervais.ts:14
inline void saintGervais(MeshBuilder& out, const Fit& fit) {
  using namespace saint_gervais_ts;
  const Pal p = church("#a59c89", "#3b4348");
  const double zf = -fit.hz;
  const double back = fit.hz - 4;
  const Rgb door = {0.12, 0.08, 0.055};
  // the nave, high and narrow, under a steep roof; the aisles either side; a polygonal apse at the east end
  const double z0 = zf + 5;
  const double z1 = back - 8;
  block(out, -7, 7, z0, z1, 0, 25, p.stone);
  roof(out, -7.3, 7.3, z0, z1, 25, 10, 7.3, 0, p.slate);
  block(out, -0.07, 0.07, z0, z1, 34.95, 35.3, p.lead);
  std::vector<double> zs;
  const double bays = jsRound((z1 - z0 - 6) / 5.6);
  const double bay = (z1 - z0 - 6) / bays;
  for (int i = 1; i < bays; i++) zs.push_back(z0 + 6 + bay * i);
  for (double s : {-1.0, 1.0}) {
    const Face f = s < 0 ? Face::mx : Face::px;
    // the aisles and chapels, under their lean-to
    const double ao = s * 14;
    block(out, std::min(s * 7, ao), std::max(s * 7, ao), z0 + 2, z1, 0, 13, p.stone);
    out.quad({{V3{ao + s * 0.3, 13, z0 + 2}, V3{ao + s * 0.3, 13, z1}, V3{s * 7, 16.5, z1}, V3{s * 7, 16.5, z0 + 2}}}, {s * 0.3, 0.95, 0}, UVQ, p.slate, FIXED);
    {
      FlankOpts o = fl(p.stone, p.glass, 3.2, 7.8, Head::pointed, 3);
      o.far = false; o.plinth = 1.1; o.string = true; o.cornice = 13;
      o.buttress = FlankOpts::Butt{12, 1, 0.9, 3.2, 3};
      flank(faceFrame(out, f, ao), z0 + 6, z1, (int)bays, o);
    }
    {
      FlankOpts o = fl(p.stone, p.glass, 16.8, 7, Head::pointed, 3);
      o.share = 0.68; o.cornice = 25;
      flank(faceFrame(out, f, s * 7), z0 + 6, z1, (int)bays, o);
    }
    gothicBalustrade(faceFrame(out, f, s * 7), z0, z1, 25, 0.85, bal(p.trim, 0.34, 1.2));
    {
      FlyersOpts fo;
      fo.w = 1; fo.pin = 4;
      flyers(out, zs, s * 13.2, 13, 21, s * 7, 24.4, p.stone, fo);
    }
    {
      FlyersOpts fo;
      fo.w = 0.5; fo.pin = 0.01; fo.drop = 1.6;
      flyers(out, zs, s * 10.6, 16, 18.2, s * 7, 20.4, p.stone, fo);
    }
  }
  {
    ChevetOpts c = chev(7, 15.5, 8.2, Head::pointed, 2);
    c.rad = ChevetOpts::Rad{6.5, 13, 21, 24.2};
    chevet(out, 0, z1, 7, 13, 25, 33, p.stone, p.slate, p.glass, c);
    ChevetOpts c2 = chev(9, 3.2, 7.8, Head::pointed, 2);
    c2.lean = true;
    c2.butt = 0.9;
    chevet(out, 0, z1, 14, 0, 13, 16.2, p.stone, p.slate, p.glass, c2);
  }
  // the bell tower on the south side: Flamboyant, square, its belfry and balustrade, a small pyramid and a slender flèche
  struct { double x0, x1, z0, z1; } T{8, 16, zf + 12, zf + 20};
  block(out, T.x0, T.x1, T.z0, T.z1, 0, 38, p.stone);
  for (const BoxFace& bf : boxFaces(out, T.x0, T.x1, T.z0, T.z1, {Face::mz, Face::px, Face::pz, Face::mx})) {
    louvred(bf.fr, bf.m, 27.2, 3.6, 9, p.trim, p.dark, lv(Head::pointed, 2, 6));
    for (double y : {15.0, 26.5}) boxOn(bf.fr, bf.u0 - 0.05, bf.u1 + 0.05, y, y + 0.35, 0, 0.3, p.trim, true);
    for (double u : {bf.u0 + 0.45, bf.u1 - 0.45}) boxOn(bf.fr, u - 0.45, u + 0.45, 0, 37, 0, 0.55, p.stone);
    gothicBalustrade(bf.fr, bf.u0, bf.u1, 38.2, 0.85, bal(p.trim, 0.34, 1.1));
  }
  block(out, T.x0 - 0.4, T.x1 + 0.4, T.z0 - 0.4, T.z1 + 0.4, 37, 38.2, p.trim);
  roof(out, T.x0, T.x1, T.z0, T.z1, 38.2, 3.6, 4, 4, p.slate);
  {
    SpireOpts so;
    so.sides = 6; so.cross = p.gold;
    spire(out, 12, (T.z0 + T.z1) / 2, 41, 3.6, 0.5, p.lead, so);
  }
  for (const auto& xz : std::vector<std::array<double, 2>>{{T.x0, T.z0}, {T.x1, T.z0}, {T.x0, T.z1}, {T.x1, T.z1}}) gothic::pinnacle(out, xz[0], xz[1], 38.2, 4, 0.5, p.trim);
  // THE FRONT: three orders, each narrower, each with a bay of doors or window and a niche with its figure between the pairs
  const std::vector<OrderRow> orders = {
    {11, 0, 13, 0.56, gothic::Order::doric, -1.1, {10, 8.3, 3.9, 2.2}},
    {8, 13.9, 22.5, 0.45, gothic::Order::ionic, -0.75, {7.2, 5.7, 2.7}},
    {5.5, 23.5, 30.5, 0.38, gothic::Order::corinthian, -0.45, {4.8, 3.6}},
  };
  const double steps = 0.5;
  block(out, -12, 12, zf - 4, zf - 0.6, 0, steps, shade(p.stone, 0.92));
  block(out, -11, 11, zf - 2.6, zf - 0.6, steps, steps * 2, shade(p.stone, 0.96));
  for (size_t k = 0; k < orders.size(); k++) {   // :70
    const OrderRow& q = orders[k];
    block(out, -q.w, q.w, zf + 0.6 + q.d, zf + 5, q.y0, q.y1 + 0.9, p.stone);
    block(out, -q.w + 0.1, q.w - 0.1, zf + 1.7 + q.d, zf + 5, q.y1 + 0.9, q.y1 + 0.96, p.lead);
    const Frame fr = faceFrame(out, Face::mz, zf + 0.6 + q.d);
    for (double u : q.col) for (double s : {-1.0, 1.0}) engaged(fr, s * u, q.y0 + (k ? 0 : steps * 2), q.y1, q.r, p.trim, q.o);
    entablature(fr, -q.w, q.w, q.y1, 0.9, 0.82, p.trim);
    // the order's bay either side of the middle
    for (double s : {-1.0, 1.0}) {
      if (k == 0) {
        niche(fr, s * 6.1, 2.6, 1.3, 4.8, 0.08, p.stone, p.dark);
        traceryWindow(fr, s * 6.1, 8.6, 1.5, 3.2, tr(p.trim, p.dark, Head::round, 1, true));
      } else if (k == 1) {
        niche(fr, s * 4.4, q.y0 + 1.2, 1.05, 3.9, 0.08, p.stone, p.dark);
      } else {
        statue(out, s * 6.2, q.y0 - 0.55 + 0.1, zf + 0.25, 2.2, p.trim);
      }
    }
    // the scrolls off the order below's ends (the statues stand between)
    if (k == 1) for (double s : {-1.0, 1.0}) volute(fr, s * 10.8, 13.95, s * 8.1, 18, 0.34, p.trim);
    if (k == 2) for (double s : {-1.0, 1.0}) volute(fr, s * 7.8, 23.45, s * 5.7, 27.2, 0.3, p.trim);
  }
  const Frame f0 = faceFrame(out, Face::mz, zf + 0.6 + orders[0].d);
  const Frame f1 = faceFrame(out, Face::mz, zf + 0.6 + orders[1].d);
  const Frame f2 = faceFrame(out, Face::mz, zf + 0.6 + orders[2].d);
  {
    DoorOpts d;
    d.round = true;
    classicalDoor(f0, 0, steps * 2, 3.3, 8.6, p.trim, door, d);
  }
  {
    Tracery t = tr(p.trim, p.glass, Head::round, 3);
    t.screen = Tracery::Screen{-2.2, 2.2, 14.4, 22.4, 0.34};
    traceryWindow(f1, 0, 15, 3, 6.4, t);
  }
  traceryWindow(f2, 0, 24.3, 2.3, 5.2, tr(p.trim, p.glass, Head::round, 2, true));
  {
    PedOpts po = relief(3);
    po.curved = true;
    pedimentFront(f2, -5.8, 5.8, 31.4, 3.1, 1, p.trim, po);
  }
  gable(faceFrame(out, Face::mz, z0), 0, 25, 13.6, 9.8, p.stone, gab(0.02, 0.0));
  prism(out, 0, zf + 0.2, 34.5, 36.2, 0.16, 6, p.trim, FIXED, 0.04, false);
}

}  // namespace geo
