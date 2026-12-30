// landmarks/paris/monuments/gates.ts — the triumphal gates: the Carrousel's arch, the Porte Saint-Denis and the Porte Saint-Martin.
// Line-by-line; `// gates.ts:N`. The inscriptions are `signText` (no geometry here). The Carrousel's quadriga and soldiers are the Modly models
// of the statue pool (CARROUSEL_MODLY_* true), so the procedural stand-ins (horseman/figure) are dead branches, kept as the TS has them.
#pragma once
#include "paris_monuments_common.hpp"

namespace geo {
namespace gates_ts {
using monuments::figure;
using monuments::horseman;
using monuments::rustication;
using monuments::vault;
using monuments::colOpts;

// :17 Signs (the inscriptions) are not carried through `fitted`, so they go on `out` at the fitted scale.
inline void inscription(MeshBuilder& out, const Fit& fit, double hx, double hz, const std::string& text, double x, double y, double z, double h, const Rgb& c, double heading) {
  const double sx = fit.hx > 0 ? fit.hx / hx : 1;
  const double sz = fit.hz > 0 ? fit.hz / hz : 1;
  signText(out, text, x * sx, y, z * sz, h, c, heading);
}

constexpr double CX = 9.2;    // :35
constexpr double CZ = 5.15;
constexpr bool CARROUSEL_MODLY_QUADRIGA = true;   // :39
constexpr bool CARROUSEL_MODLY_SOLDIERS = true;
constexpr double FRIEZE_Y0 = 10.85;   // :46 the entablature's red marble frieze band, m above the pavement
constexpr double FRIEZE_Y1 = 11.3;

// :48
inline void carrousel(MeshBuilder& out) {
  // (Commons 'Arc de triomphe du carrousel in Paris France.jpg': warm honey limestone)
  const Rgb stone = hex("#d6c4a2");
  const Rgb relief = shade(stone, 0.8);
  const Rgb marble{0.74, 0.47, 0.45};
  const Rgb bronze{0.36, 0.3, 0.2};
  const Rgb frieze = shade(marble, 1.08);
  const Rgb gilt{0.84, 0.67, 0.3};
  const double bz = 3.3;
  // the piers: outer (6.9...8.8), inner (2.1...4.3), each through the depth
  for (double s : {-1.0, 1.0}) {                                                     // :58
    block(out, s > 0 ? 6.9 : -8.8, s > 0 ? 8.8 : -6.9, -bz, bz, 0, 10.5, stone);
    block(out, s > 0 ? 2.1 : -4.3, s > 0 ? 4.3 : -2.1, -bz, bz, 0, 10.5, stone);
    // the side arch between them (2.6 m, to 5 m) and the wall over it, with a relief panel either face
    vault(out, s * 5.6, 1.3, -bz, bz, 3.7, 10.5, stone, 8);
    for (double f : {-1.0, 1.0}) block(out, s * 5.6 - 1.15, s * 5.6 + 1.15, f * bz - 0.06, f * bz + 0.06, 6.0, 9.6, relief);
  }
  // the middle arch (4.2 m, to 9 m) and its keystone
  vault(out, 0, 2.1, -bz, bz, 6.9, 10.5, stone, 14);                                 // :66
  for (double f : {-1.0, 1.0}) block(out, -0.4, 0.4, f * bz - 0.12, f * bz + 0.12, 8.6, 10.0, shade(stone, 1.05));
  // the columns, their pedestals, and the entablature breaking forward over them
  for (double x : {-7.85, -3.3, 3.3, 7.85}) {                                        // :69
    for (double f : {-1.0, 1.0}) {
      const double z = f * 4.2;
      block(out, x - 0.75, x + 0.75, z - 0.85, z + 0.85, 0, 2.0, stone);
      block(out, x - 0.85, x + 0.85, z - 0.95, z + 0.95, 1.8, 2.1, shade(stone, 1.04));
      classicalColumn(out, x, z, 2.1, 10.5, 0.42, marble, colOpts(ColumnOrder::corinthian, ColumnTier::mid, f > 0 ? 0.0 : M_PI, std::nullopt, bronze));
      block(out, x - 0.8, x + 0.8, f > 0 ? bz : z - 0.9, f > 0 ? z + 0.9 : -bz, 10.5, 12.0, stone);
      block(out, x - 0.82, x + 0.82, f > 0 ? bz : z - 0.92, f > 0 ? z + 0.92 : -bz, FRIEZE_Y0, FRIEZE_Y1, frieze);
      // a soldier of the Grande Armee on the break, in marble (Modly models in the statue pool stand on the block)
      block(out, x - 0.45, x + 0.45, z - 0.45, z + 0.45, 12.0, 12.5, stone);
      if (!CARROUSEL_MODLY_SOLDIERS) figure(out, x, 12.5, z, 2.5, shade(stone, 0.95));
    }
  }
  // the entablature, the attic and its reliefs, the plinth for the quadriga
  block(out, -9.0, 9.0, -bz - 0.3, bz + 0.3, 10.5, 11.5, stone);                     // :83
  // the frieze's band of red marble, the length of both faces (the photograph)
  block(out, -9.02, 9.02, -bz - 0.32, bz + 0.32, FRIEZE_Y0, FRIEZE_Y1, frieze);
  block(out, -9.2, 9.2, -bz - 0.5, bz + 0.5, 11.5, 12.0, shade(stone, 1.04));
  block(out, -8.8, 8.8, -bz, bz, 12.0, 16.0, stone);
  for (double f : {-1.0, 1.0}) for (double x : {-5.6, 0.0, 5.6}) block(out, x - 1.6, x + 1.6, f * bz - 0.06, f * bz + 0.06, 12.8, 15.2, relief);
  block(out, -9.0, 9.0, -bz - 0.2, bz + 0.2, 15.6, 16.0, shade(stone, 1.04));
  block(out, -4.2, 4.2, -bz, bz, 16.0, 17.5, stone);
  // the quadriga: four bronze horses abreast, the chariot, Peace standing in it, a gilded Victory each side
  if (!CARROUSEL_MODLY_QUADRIGA) {                                                   // :94
    for (double x : {-1.5, -0.5, 0.5, 1.5}) horseman(out, x, 17.5, -1.2, M_PI, gilt, 0.95, false);
    block(out, -1.1, 1.1, 0.4, 2.2, 17.5, 19.0, gilt);
    figure(out, 0, 19.0, 1.3, 2.6, gilt);
    for (double s : {-1.0, 1.0}) figure(out, s * 3.1, 17.5, -1.0, 2.4, gilt);
  }
  (void)bronze;
}

constexpr double DX = 11.9;   // :111
constexpr double DZ = 3.6;

// :118
inline void saintDenis(MeshBuilder& out) {
  const Rgb stone = hex("#ddcfb3");
  const Rgb relief = shade(stone, 0.88);
  const Rgb deep = shade(stone, 0.62);
  const double hz = DZ;
  const double aw = 4.0;          // half the arch's width
  const double spring = 11.6;     // to a crown at 15.6
  // the two masses either side of the arch, the end buttresses, the arch's vault
  for (double s : {-1.0, 1.0}) {
    block(out, s > 0 ? aw : -10.9, s > 0 ? 10.9 : -aw, -hz, hz, 0, 20.4, stone);
    block(out, s > 0 ? 10.9 : -11.9, s > 0 ? 11.9 : -10.9, -2.0, 2.0, 0, 20.4, stone);
  }
  vault(out, 0, aw, -hz, hz, spring, 20.4, stone, 16);
  for (double f : {-1.0, 1.0}) {                                                     // :131
    const double z = f * hz;
    auto d = [&](double v) -> std::array<double, 2> { return f < 0 ? std::array<double, 2>{z - v, z} : std::array<double, 2>{z, z + v}; };
    // the archivolt round the arch, and its keystone
    for (int i = 0; i <= 12; i++) {
      const double a = ((double)i / 12) * M_PI;
      const auto zz = d(0.15);
      block(out, jsCos(a) * (aw + 0.35) - 0.3, jsCos(a) * (aw + 0.35) + 0.3, zz[0], zz[1], spring + jsSin(a) * (aw + 0.35) - 0.3, spring + jsSin(a) * (aw + 0.35) + 0.3, shade(stone, 1.04));
    }
    // the relief over the arch, filling the spandrel to the cornice
    {
      const auto zz = d(0.1);
      block(out, -5.6, 5.6, zz[0], zz[1], 16.4, 19.6, relief);
    }
    for (double s : {-1.0, 1.0}) {
      const double xc = s * 7.45;
      // the pedestal with its doorway, then the obelisk in relief tapering up to the cornice
      const auto pab = d(0.35);
      block(out, xc - 2.4, xc + 2.4, pab[0], pab[1], 0, 5.4, shade(stone, 1.03));
      const auto dab = d(0.37);
      block(out, xc - 0.85, xc + 0.85, dab[0], dab[1], 0, 2.9, deep);
      for (int k = 0; k < 10; k++) {
        const double y0 = 5.4 + k * 1.45;
        const double w = 1.75 - k * 0.12;
        const auto oab = d(0.28);
        block(out, xc - w, xc + w, oab[0], oab[1], y0, y0 + 1.45, relief);
      }
      // the trophies of arms piled on the obelisk, and the lion couchant at its foot
      for (double y : {7.2, 10.0, 12.8}) {
        const auto tab = d(0.55);
        block(out, xc - 1.0, xc + 1.0, tab[0], tab[1], y, y + 1.6, shade(stone, 0.95));
      }
      const auto lab = d(0.9);
      block(out, xc - 1.6, xc + 1.6, lab[0], lab[1], 5.4, 6.3, shade(stone, 0.95));
    }
  }
  // the cornice, the attic, its own cornice
  block(out, -11.4, 11.4, -hz - 0.45, hz + 0.45, 20.4, 21.4, shade(stone, 1.05));    // :168
  block(out, -10.6, 10.6, -hz + 0.1, hz - 0.1, 21.4, 24.0, stone);
  block(out, -10.9, 10.9, -hz - 0.15, hz + 0.15, 24.0, 24.65, shade(stone, 1.05));
}

constexpr double MX = 9.0;   // :180
constexpr double MZ = 2.4;

// :187
inline void saintMartin(MeshBuilder& out) {
  const Rgb stone = hex("#d8c9ab");
  const Rgb groove = shade(stone, 0.72);
  const Rgb relief = shade(stone, 0.9);
  const double hz = MZ;
  // the piers between the three arches, each through the depth
  const std::array<std::array<double, 2>, 4> piers = {{{-9.0, -5.7}, {-3.5, -2.55}, {2.55, 3.5}, {5.7, 9.0}}};
  for (const auto& pr : piers) block(out, pr[0], pr[1], -hz, hz, 0, 14.4, stone);
  // the middle arch, 5.1 m wide to 10.9, and the two side ones, 2.2 m to 6.2
  vault(out, 0, 2.55, -hz, hz, 8.35, 14.4, stone, 14);
  for (double s : {-1.0, 1.0}) vault(out, s * 4.6, 1.1, -hz, hz, 5.1, 14.4, stone, 8);
  for (double f : {-1.0, 1.0}) {                                                     // :198
    const double plane = f * hz;
    // the vermiculated bands over every face below the cornice: on the piers, and over each arch from its crown
    for (const auto& pr : piers) rustication(out, pr[0], pr[1], plane, f, 0, 14.0, 0.75, groove);
    rustication(out, -2.55, 2.55, plane, f, 10.5, 14.0, 0.75, groove);
    for (double s : {-1.0, 1.0}) rustication(out, s * 4.6 - 1.1, s * 4.6 + 1.1, plane, f, 6.0, 14.0, 0.75, groove);
    // the four reliefs: over each side arch, and the two in the spandrels of the middle one
    for (double s : {-1.0, 1.0}) {
      const std::array<double, 2> zz = f < 0 ? std::array<double, 2>{plane - 0.12, plane} : std::array<double, 2>{plane, plane + 0.12};
      block(out, s * 4.6 - 1.6, s * 4.6 + 1.6, zz[0], zz[1], 7.4, 12.6, relief);
      block(out, s * 1.6 - 0.9, s * 1.6 + 0.9, zz[0], zz[1], 11.6, 13.8, relief);
    }
  }
  // the cornice, the attic, its coping
  block(out, -9.4, 9.4, -hz - 0.4, hz + 0.4, 14.4, 15.3, shade(stone, 1.05));
  block(out, -8.6, 8.6, -hz + 0.1, hz - 0.1, 15.3, 17.4, stone);
  block(out, -8.9, 8.9, -hz - 0.15, hz + 0.15, 17.4, 18.0, shade(stone, 1.05));
}

}  // namespace gates_ts

// gates.ts:41
inline void carrouselArch(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, gates_ts::CX, gates_ts::CZ, [](MeshBuilder& q) { gates_ts::carrousel(q); });
}

// gates.ts:113
inline void porteSaintDenis(MeshBuilder& out, const Fit& fit) {
  using namespace gates_ts;
  palaces::fitted(out, fit, DX, DZ, [](MeshBuilder& q) { saintDenis(q); });
  for (double f : {-1.0, 1.0}) inscription(out, fit, DX, DZ, "LUDOVICO MAGNO", 0, 22.7, f * (DZ + 0.05), 1.0, {0.82, 0.66, 0.3}, f < 0 ? M_PI : 0);
}

// gates.ts:182
inline void porteSaintMartin(MeshBuilder& out, const Fit& fit) {
  using namespace gates_ts;
  palaces::fitted(out, fit, MX, MZ, [](MeshBuilder& q) { saintMartin(q); });
  for (double f : {-1.0, 1.0}) inscription(out, fit, MX, MZ, "LUDOVICO MAGNO", 0, 16.0, f * (MZ + 0.05), 0.85, {0.78, 0.62, 0.28}, f < 0 ? M_PI : 0);
}

}  // namespace geo
