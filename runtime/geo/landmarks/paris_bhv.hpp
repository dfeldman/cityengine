// landmarks/paris/palaces/bhv.ts — bhv (le BHV Marais: gridded street walls, the cut corner and the round rotunda with its dome).
// Line-by-line; `// bhv.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "parts.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace bhv_ts {

// bhv.ts:10-12
constexpr double HX = 51.4;
constexpr double HZ = 33.5;
constexpr double EAVES = 24;

// bhv.ts:14-16
inline Ring PLAN() {
  return palaces::pts({-50.6, -29, -47.9, -32.2, -44.8, -33.5, -38.4, -32, -37.7, -33.1, 45.8, -33.3, 51.3, -27.7, 51.4, 14.1, 50.3, 16.8, 47.8, 20.1, 43.1, 22, -31.4, 33.5, -36.4, 32.6, -41.1, 26.4, -49.9, -18.4, -48.9, -19.1, -51.3, -24});
}

// bhv.ts:18-20
constexpr double RX = -42.3;
constexpr double RZ = -24.6;
constexpr double RR = 9.3;

// bhv.ts:22
struct Tones { Rgb stone, trim, deep, dark, glass, red, lit; };

// bhv.ts:51 front
inline void front(const palaces::Wall& w, const Tones& t, double bay, bool banners) {
  // bhv.ts:52
  const palaces::Bays bays = palaces::baysOf(w.L, bay, 0.2);
  const std::vector<double>& mids = bays.mids;
  const double step = bays.step;
  // bhv.ts:53
  w.rect(0, w.L, 0, EAVES, t.stone, 0.1);
  // bhv.ts:54-76
  for (size_t i = 0; i < mids.size(); i++) {
    const double m = mids[i];
    // bhv.ts:56 the shop
    w.rect(m - step * 0.42, m + step * 0.42, 0.25, 4.4, i % 3 == 1 ? t.lit : t.glass, 0.15);
    w.rect(m - step * 0.42, m + step * 0.42, 4.4, 5.2, t.dark, 0.15);
    // bhv.ts:58-62 the three storeys of tall glass in one dark frame
    w.rect(m - step * 0.36, m + step * 0.36, 5.6, 19.4, t.dark, 0.14);
    w.rect(m - step * 0.32, m + step * 0.32, 5.9, 19.1, t.glass, 0.17);
    for (const double y : {10.4, 15.0}) w.rect(m - step * 0.36, m + step * 0.36, y - 0.22, y + 0.22, t.dark, 0.18);
    for (const double u : {-0.11, 0.11}) w.rect(m + u * step - 0.06, m + u * step + 0.06, 5.9, 19.1, t.dark, 0.19);
    // bhv.ts:63-66 the pier's capital and the attic window
    w.rect(m - step * 0.5, m - step * 0.5 + 0.1, 5.6, 20, t.deep, 0.13);
    w.rect(m - 1.05, m + 1.05, 21.5, 23.4, t.deep, 0.13);
    w.rect(m - 0.86, m + 0.86, 21.65, 23.25, t.glass, 0.16);
    // bhv.ts:67-70
    if (banners && i % 2 == 0 && i > 1) {
      const double u = m + step / 2;
      w.slab(u - 0.5, u + 0.5, 8.4, 18.6, 0.5, t.red, 0);
    }
  }
  // bhv.ts:77-79
  w.slab(0, w.L, 5.2, 5.6, 0.34, t.trim, 0);
  w.slab(0, w.L, 19.9, 21, 0.62, t.trim, 0);
  w.slab(0, w.L, EAVES - 0.45, EAVES, 0.42, t.trim, 0);
}

// bhv.ts:82 rotunda
inline void rotunda(MeshBuilder& out, const Tones& t, const Rgb& slate) {
  using palaces::BandOpts;
  auto segs = [](double s) { BandOpts o; o.segs = s; return o; };
  // bhv.ts:83-85
  const double a0 = -M_PI;
  const double a1 = M_PI;
  palaces::bandRound(out, RX, RZ, RR, RR, a0, a1, 0, 21, t.stone, segs(28));
  // bhv.ts:86-90 the glass up three storeys, and the stone piers between, round the street side only: the rest is inside the store
  const double n = 9;
  const double from = -M_PI;
  const double span = M_PI * 1.5;
  // bhv.ts:91-100
  for (int i = 0; i < n; i++) {
    const double a = from + (span * (i + 0.5)) / n;
    const double hw = span / n * 0.36;
    palaces::bandRound(out, RX, RZ, RR + 0.06, RR + 0.06, a - hw - 0.03, a + hw + 0.03, 5.6, 19, t.dark, segs(3));
    palaces::bandRound(out, RX, RZ, RR + 0.1, RR + 0.1, a - hw, a + hw, 5.9, 18.7, t.glass, segs(3));
    for (const double y : {10.2, 14.6}) palaces::bandRound(out, RX, RZ, RR + 0.13, RR + 0.13, a - hw, a + hw, y - 0.2, y + 0.2, t.dark, segs(3));
    palaces::bandRound(out, RX, RZ, RR + 0.08, RR + 0.08, a - hw, a + hw, 0.2, 4.4, i % 2 ? t.lit : t.glass, segs(3));
    // bhv.ts:99 the windows of the attic, one over each bay
    palaces::bandRound(out, RX, RZ, RR - 0.9, RR - 0.9, a - hw * 0.7, a + hw * 0.7, 24.8, 27.2, t.glass, segs(2));
  }
  // bhv.ts:101-104 the fan of the marquise round its foot, and the fascia
  palaces::bandRound(out, RX, RZ, RR + 4, RR + 4, a0, a1, 4.6, 5.2, t.dark, segs(28));
  palaces::capRound(out, RX, RZ, RR + 4, RR + 4, a0, a1, 5.2, shade(t.dark, 1.5), true, 28);
  palaces::capRound(out, RX, RZ, RR + 4, RR + 4, a0, a1, 4.6, t.lit, false, 28);
  // bhv.ts:105-109 the stone band with the sign, the cornice
  palaces::bandRound(out, RX, RZ, RR + 0.16, RR + 0.16, a0, a1, 19, 21.8, t.trim, segs(28));
  palaces::lettersRound(out, RX, RZ, RR + 0.16, RR + 0.16, -M_PI * 0.25, 19.35, "BAZAR DE L'HOTEL DE VILLE", palaces::LetterOpts{0.7, hex("#2e2a26"), 0.55, 0.11, 0.14, std::nullopt, 0.04});
  palaces::lettersRound(out, RX, RZ, RR + 0.16, RR + 0.16, -M_PI * 0.25, 20.45, "LE BHV MARAIS", palaces::LetterOpts{1, hex("#2e2a26"), 0.6, 0.14, 0.2, std::nullopt, 0.04});
  palaces::bandRound(out, RX, RZ, RR + 0.8, RR + 0.8, a0, a1, 21.8, 22.5, t.trim, segs(28));
  palaces::capRound(out, RX, RZ, RR + 0.8, RR + 0.8, a0, a1, 22.5, t.deep, true, 28);
  // bhv.ts:110-113 the round attic, set in, its balustrade, its windows above
  palaces::bandRound(out, RX, RZ, RR - 1, RR - 1, a0, a1, 22.5, 28, t.stone, segs(28));
  palaces::bandRound(out, RX, RZ, RR - 0.6, RR - 0.6, a0, a1, 27.8, 28.6, t.trim, segs(28));
  palaces::capRound(out, RX, RZ, RR - 0.6, RR - 0.6, a0, a1, 28.6, t.deep, true, 28);
  // bhv.ts:114-117
  for (int i = 0; i < 28; i++) {
    const double a = (i / 28.0) * M_PI * 2;
    prism(out, RX + jsCos(a) * (RR - 0.1), RZ + jsSin(a) * (RR - 0.1), 22.5, 23.5, 0.1, 5, t.trim, 0);
  }
  // bhv.ts:118-119 the dome: black, ribbed, with its bull's-eyes, and the lantern
  const Rgb ribs = shade(slate, 1.55);
  dome(out, RX, RZ, 28.6, RR - 1.5, 10.4, slate, 16, &ribs);
  // bhv.ts:120-128
  for (int i = 0; i < 4; i++) {
    const double a = -M_PI * 0.75 + ((i - 1.5) * M_PI) / 2.6;
    const double r = RR - 2.2;
    const double x = RX + jsCos(a) * r;
    const double z = RZ + jsSin(a) * r;
    const double h = jsAtan2(jsCos(a), jsSin(a));
    boxAlong(out, x, 32.1, z, 0.85, 1.25, 0.9, h, t.trim);
    boxAlong(out, x + jsCos(a) * 0.04, 32, z + jsSin(a) * 0.04, 0.55, 0.85, 0.9, h, t.glass);
  }
  // bhv.ts:129-134
  prism(out, RX, RZ, 38.4, 41, 1.45, 8, shade(t.dark, 1.1), 0);
  for (int i = 0; i < 8; i++) {
    const double a = ((i + 0.5) / 8) * M_PI * 2;
    prism(out, RX + jsCos(a) * 1.5, RZ + jsSin(a) * 1.5, 38.4, 41, 0.14, 5, t.trim, 0);
  }
  // bhv.ts:135-136
  prism(out, RX, RZ, 41, 42.5, 1.6, 8, slate, 0, 0.3);
  prism(out, RX, RZ, 42.5, 47, 0.07, 5, t.dark, 0, 0.05);
}

// bhv.ts:28 draw
inline void draw(MeshBuilder& out) {
  // bhv.ts:29-30
  const palaces::Pal p = palaces::palette("#dcd3bf", "#3f4549");
  const Tones t{p.stone, p.trim, p.deep, hex("#2f3a38"), Rgb{0.24, 0.3, 0.33}, hex("#a22a2a"), hex("#94856a")};
  // bhv.ts:31
  palaces::ExtrudeOpts eo;
  eo.eaves = EAVES;
  eo.bay = 4;
  eo.rise = 3.6;
  eo.inset = 2.6;
  eo.dormers = false;
  palaces::extrude(out, std::vector<Ring>{PLAN()}, p, eo);
  // bhv.ts:33-37 the street walls, in ring order
  front(palaces::wallOn(out, P2{-33, -33.2}, P2{45.8, -33.3}), t, 6.4, true);
  front(palaces::wallOn(out, P2{51.3, -27.7}, P2{51.4, 14.1}), t, 6.4, false);
  front(palaces::wallOn(out, P2{43.1, 22}, P2{-31.4, 33.5}), t, 6.4, false);
  front(palaces::wallOn(out, P2{-41.1, 26.4}, P2{-49.2, -14}), t, 6.4, false);
  // bhv.ts:38-41 the cut corner on the Rue des Archives
  const palaces::Wall cut = palaces::wallOn(out, P2{45.8, -33.3}, P2{51.3, -27.7});
  cut.rect(0, cut.L, 0, EAVES, t.stone, 0.1);
  cut.rect(0.8, cut.L - 0.8, 5.4, 19.4, t.glass, 0.14);
  // bhv.ts:42-43 the marquise along the shops on Rivoli
  block(out, -33, 45.8, -35.6, -33.2, 4.6, 4.9, t.dark);
  // bhv.ts:44-45 the rotunda
  rotunda(out, t, p.slate);
}

}  // namespace bhv_ts

// bhv.ts:24 bhv
inline void bhv(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, bhv_ts::HX, bhv_ts::HZ, [](MeshBuilder& q) { bhv_ts::draw(q); });
}

}  // namespace geo
