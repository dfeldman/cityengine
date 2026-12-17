// landmarks/paris/palaces/grands-moulins.ts — grandsMoulins (the Grands Moulins de Pantin / Paris: long gridded mill block and its brick tower).
// Line-by-line; `// grands-moulins.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "paris_palaces_wall.hpp"

namespace geo {
namespace grands_moulins_ts {

// grands-moulins.ts:10-12
constexpr double HX = 57.7;
constexpr double HZ = 31;
constexpr double EAVES = 25;

// grands-moulins.ts:14-17
inline Ring OUTER() {
  return palaces::pts({-44.6, 10.3, -53.2, -11.1, -57.6, -11, -57.7, -24.8, -51.1, -24.8, -51.1, -29.9, 26.5, -29.7, 26.5, -23.9, 34.8, -23.8, 34.8, -31, 57.7, -30.4, 57.6, -26, 52.2, -26,
                       51.7, 29.4, 34.3, 29.3, 34.4, 23.7, 23.9, 23.6, 23.9, 27.4, -26.4, 27.6, -26.5, 31, -29.7, 31});
}
// grands-moulins.ts:18
inline Ring COUR() { return palaces::pts({-25.5, 10.7, 23.9, 11.2, 23.8, 15, 34.4, 15.1, 34.7, -15.5, 26.4, -15.5, 26.4, -9.1, -25.3, -9.2}); }

// grands-moulins.ts:20-23
constexpr double TX0 = -57.7;
constexpr double TX1 = -51.1;
constexpr double TZ0 = -24.8;
constexpr double TZ1 = -11;

// grands-moulins.ts:50 grid
inline void grid(const palaces::Wall& w, const palaces::Pal& p, const Rgb& frame) {
  // grands-moulins.ts:51
  const double d = 0.15;
  // grands-moulins.ts:52-53
  const palaces::Bays bays = palaces::baysOf(w.L, 4.9, 0.3);
  const std::vector<double>& mids = bays.mids;
  const double step = bays.step;
  // grands-moulins.ts:54
  const std::array<double, 6> rows = {1, 5, 8.6, 12.2, 15.8, 19.2};
  // grands-moulins.ts:55
  w.rect(0, w.L, 0, EAVES, shade(p.stone, 0.96), d);
  // grands-moulins.ts:56-63
  for (const double m : mids) {
    for (int i = 0; i < 6; i++) {
      const double y = rows[i];
      const double h = i == 0 ? 3.2 : 2.7;
      w.rect(m - step * 0.36, m + step * 0.36, y, y + h, frame, d + 0.03);
      for (const double u : {-0.24, -0.12, 0.0, 0.12, 0.24}) w.rect(m + u * step - 0.03, m + u * step + 0.03, y, y + h, shade(p.stone, 0.72), d + 0.05);
      w.rect(m - step * 0.36, m + step * 0.36, y + h * 0.5 - 0.03, y + h * 0.5 + 0.03, shade(p.stone, 0.72), d + 0.05);
    }
  }
  // grands-moulins.ts:65-68 the piers, standing out, and the floor bands
  for (size_t i = 0; i <= mids.size(); i++) {
    const double u = 0.3 + step * (double)i;
    w.slab(u - 0.5, u + 0.5, 0, EAVES - 3.8, d + 0.3, p.stone, 0);
  }
  // grands-moulins.ts:69
  w.slab(0, w.L, EAVES - 3.8, EAVES - 3.4, d + 0.5, p.trim, 0);
  // grands-moulins.ts:71-72 the band over the top row, and the cornice
  w.rect(0, w.L, EAVES - 3.4, EAVES - 0.6, p.stone, d + 0.28);
  w.slab(-0.1, w.L + 0.1, EAVES - 0.5, EAVES, d + 0.95, p.trim, 0);
}

// grands-moulins.ts:75 tower
inline void tower(MeshBuilder& out, const palaces::Pal& p, const Rgb& frame) {
  // grands-moulins.ts:76-77
  const double top = 32.5;
  block(out, TX0, TX1, TZ0, TZ1, 0, top, shade(p.stone, 0.98));
  // grands-moulins.ts:78-79
  const double cx = (TX0 + TX1) / 2;
  const double cz = (TZ0 + TZ1) / 2;
  // grands-moulins.ts:81-96 the single windows up each face, and the corner piers
  auto facing = [&](const P2& a, const P2& b) {
    const palaces::Wall w = palaces::wallOn(out, a, b);
    const double n = std::max(1.0, jsRound(w.L / 6.5));
    for (int k = 0; k < n; k++) {
      const double u = ((k + 0.5) * w.L) / n;
      for (double y = 2; y < 27; y += 4.2) {
        w.rect(u - 1.05, u + 1.05, y, y + 2.9, frame, 0.05);
        w.rect(u - 0.03, u + 0.03, y, y + 2.9, shade(p.stone, 0.72), 0.07);
      }
    }
    w.slab(-0.05, 0.75, 0, top - 2, 0.2, p.stone, 0);
    w.slab(w.L - 0.75, w.L + 0.05, 0, top - 2, 0.2, p.stone, 0);
    w.slab(-0.3, w.L + 0.3, top - 1, top, 1, p.trim, 0);
    w.slab(-0.1, w.L + 0.1, top - 2.2, top - 1, 0.35, p.stone, 0);
  };
  // grands-moulins.ts:97-100
  facing(P2{TX0, TZ0}, P2{TX1, TZ0});
  facing(P2{TX1, TZ1}, P2{TX0, TZ1});
  facing(P2{TX0, TZ1}, P2{TX0, TZ0});
  facing(P2{TX1, TZ0}, P2{TX1, TZ1});
  // grands-moulins.ts:101-107 the set-back top storey, its round-headed window, and the slate dome with its bull's-eye
  const double hw = 3.1;
  const double hz = 5.6;
  block(out, cx - hw, cx + hw, cz - hz, cz + hz, top, top + 3.6, p.stone);
  const std::array<std::array<P2, 2>, 2> sides = {{{P2{cx - hw, cz - hz}, P2{cx + hw, cz - hz}}, {P2{cx + hw, cz + hz}, P2{cx - hw, cz + hz}}}};
  for (const auto& ab : sides) {
    const palaces::Wall w = palaces::wallOn(out, ab[0], ab[1]);
    w.arch(w.L / 2, top + 0.5, 2, 2.6, frame, 0.05);
  }
  // grands-moulins.ts:108-109
  block(out, cx - hw - 0.35, cx + hw + 0.35, cz - hz - 0.35, cz + hz + 0.35, top + 3.6, top + 4.05, p.trim);
  palaces::squareDome(out, cx, cz, top + 4.05, hw + 0.2, 4.2, p.slate, 5, hz + 0.2);
  // grands-moulins.ts:110-115
  for (const std::array<double, 2> zs : {std::array<double, 2>{cz - hz + 1.5, -1}, std::array<double, 2>{cz + hz - 1.5, 1}}) {
    const double z = zs[0];
    const double s = zs[1];
    block(out, cx - 1, cx + 1, z - 0.9, z + 0.9, top + 4.2, top + 6, p.trim);
    palaces::wallOn(out, s < 0 ? P2{cx - 1, z - 0.9} : P2{cx + 1, z + 0.9}, s < 0 ? P2{cx + 1, z - 0.9} : P2{cx - 1, z + 0.9}).disc(1, top + 5.1, 0.55, frame, 0.04);
    roof(out, cx - 1.1, cx + 1.1, z - 1, z + 1, top + 6, 0.5, 1.1, 0, p.slate);
  }
}

// grands-moulins.ts:30 draw
inline void draw(MeshBuilder& out) {
  // grands-moulins.ts:31-32
  const palaces::Pal p = palaces::palette("#c9c6bc", "#4b5054");
  const Rgb frame{0.15, 0.13, 0.12};
  // grands-moulins.ts:33
  const Ring outer = OUTER();
  palaces::ExtrudeOpts eo;
  eo.eaves = EAVES;
  eo.bay = 5;
  eo.rise = 2.8;
  eo.inset = 2.4;
  eo.dormers = false;
  palaces::extrude(out, std::vector<Ring>{outer, COUR()}, p, eo);
  // grands-moulins.ts:35-41 every outer wall of any length, its grid; the ring is anticlockwise so each faces out
  for (size_t i = 0; i < outer.size(); i++) {
    const P2& a = outer[i];
    const P2& b = outer[(i + 1) % outer.size()];
    if (jsHypot({b.x - a.x, b.z - a.z}) < 8) continue;
    if (a.x < -51 && b.x < -51) continue;
    grid(palaces::wallOn(out, a, b), p, frame);
  }
  // grands-moulins.ts:43 the mill's name round the corner, in the band
  palaces::lettersAlong(out, outer[0], outer[1], 11.6, EAVES - 2.05, "GRANDS MOULINS", palaces::LetterOpts{1.5, shade(p.stone, 0.62), 0.62, 0.19, 0.2, std::nullopt, 0.5});
  // grands-moulins.ts:44
  tower(out, p, frame);
}

}  // namespace grands_moulins_ts

// grands-moulins.ts:26 grandsMoulins
inline void grandsMoulins(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, grands_moulins_ts::HX, grands_moulins_ts::HZ, [](MeshBuilder& q) { grands_moulins_ts::draw(q); });
}

}  // namespace geo
