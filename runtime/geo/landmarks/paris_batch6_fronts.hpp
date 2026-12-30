// landmarks/paris/batch6/fronts.ts — the Quai d'Orsay, the Conseil constitutionnel door, the Salle Pleyel and the boulevard theatres,
// line-by-line. `// fronts.ts:N` tags on every block. Names: geo::batch6_fronts (public), geo::batch6_fronts_ts (file-local).
// Side channels: none (no sign(), clocks or water). Math.* goes through js_trig.hpp (jsCos, jsSin) and kPi.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "paris_palaces_showfront.hpp"
#include "../js_trig.hpp"

namespace geo {

namespace batch6_fronts_ts {  // fronts.ts file-local names
using namespace palaces;  // palette, Pal, range, RangeOpts, Storey, balustrade, SideOpts, hipRoof, pavilionRoof, PavOpts, fitted, statue, mansard (common.ts), lettersOn, litOn, EMIT (showfront.ts)

// Math.PI, the same double as V8's
inline constexpr double kPi = 3.141592653589793;
// fronts.ts:12
inline const Rgb GOLD_LETTER = {0.62, 0.48, 0.2}, RED_NEON = hex("#d83a2b"), WARM = hex("#c98f4e");
// the quads' unit square of UVs
inline const std::array<V2, 4> QUV = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// SideOpts from a face list and a height (balustrade's { sides, h })
inline SideOpts sideOpts(const std::vector<Face>& sides, double h) {
  SideOpts o;
  o.sides = sides;
  o.h = h;
  return o;
}

// fronts.ts:9 — the Republic's flag on its staff, `h` up from y
inline void tricolore(MeshBuilder& out, double x, double z, double y, double h, double w = 1.5) {
  prism(out, x, z, y, y + h, 0.04, 5, hex("#2a2a2a"));
  const double t = y + h - 0.1, H = w * 0.66;
  // fronts.ts:18 — the three bands, blue, white, red
  const std::array<Rgb, 3> cols = {{hex("#1a3a78"), hex("#d8d8d2"), hex("#a82a2a")}};
  for (int a = 0; a < 3; a++) {
    const double x0 = x + 0.04 + (a * w) / 3, x1 = x0 + w / 3;
    block(out, x0, x1, z - 0.012, z + 0.012, t - H, t, cols[a]);
  }
}

// fronts.ts:38 — interface Bill
struct Bill {
  // half-width of the front itself, the outline's face or less
  double W = 0;
  // the front's top: over it a plain body follows the outline
  double E = 0;
  std::optional<std::string> stone;
  int arches = 0;
  double archFrom = 0;
  double archH = 0;
  // a name on the frieze, or null
  std::optional<std::string> name;
  // a neon sign above the marquee
  std::optional<std::string> neon;
  // a marquee and lit doors
  int doors = 0;
  bool pediment = false;
  std::optional<double> mansard;
  std::optional<double> body;
  bool columns = false;
  bool statues = false;
};

// fronts.ts:65 — a theatre's front on -z and a plain stone body back along its outline
inline void bill(MeshBuilder& out, const Fit& fit, const Bill& b) {
  const Pal p = palette(b.stone.value_or("#dcd1b9"), "#4d5458");
  const double y = fit.grade.value_or(0), HX = fit.hx, HZ = fit.hz, z = -HZ, W = std::min(b.W, HX);
  MeshBuilder q;
  // the body, to its height, set behind the front
  const double body = b.body.value_or(b.E);
  block(q, -HX, HX, z + 1.2, HZ, 0, body, shade(p.stone, 0.92));
  block(q, -HX - 0.1, HX + 0.1, z + 1.1, HZ + 0.1, body - 0.4, body, p.trim);
  block(q, -W, W, z, z + 1.3, 0, b.E, p.stone);
  // the base, rusticated, its doors
  for (double t = 0.6; t < b.archFrom - 0.6; t += 0.6) rectOn(q, Face::mz, z, -W, W, t - 0.05, t + 0.05, p.deep, 0.03);
  const int n = b.doors;
  const double step = (2 * W) / n;
  for (int i = 0; i < n; i++) {
    const double t = -W + step * (i + 0.5);
    archOn(q, Face::mz, z, t, 0, std::min(step - 0.9, 3.0), 3.6, hex("#201a14"), 0.08);
    litOn(q, Face::mz, z, t - std::min(step - 1.1, 2.8) / 2, t + std::min(step - 1.1, 2.8) / 2, 2.1, 2.9, WARM, 0.1);
  }
  // the marquee
  block(q, -W * 0.92, W * 0.92, z - 2.4, z, 3.9, 4.25, hex("#2d2c2a"));
  rectOn(q, Face::mz, z - 2.4, -W * 0.92, W * 0.92, 3.9, 4.25, shade(WARM, 1.1), 0.02);
  if (b.neon) lettersOn(q, Face::mz, z - 2.4, 0, 4.3, *b.neon, LetterOpts{std::min(1.3, (W * 1.5) / (double)b.neon->size()), RED_NEON, 0.6, 0.14, 0.14, EMIT, 0.02});
  // the foyer's great windows, columns between them if it has any
  const double ast = (2 * W) / b.arches;
  for (int i = 0; i < b.arches; i++) {
    const double t = -W + ast * (i + 0.5), w = std::min(ast - 1.3, 4.2);
    archOn(q, Face::mz, z, t, b.archFrom - 0.25, w + 0.5, b.archH + 0.5, p.trim, 0.05);
    archOn(q, Face::mz, z, t, b.archFrom, w, b.archH, p.glass, 0.09);
    rectOn(q, Face::mz, z, t - 0.05, t + 0.05, b.archFrom, b.archFrom + b.archH - 0.2, p.trim, 0.11);
    rectOn(q, Face::mz, z, t - w / 2, t + w / 2, b.archFrom + b.archH * 0.55, b.archFrom + b.archH * 0.55 + 0.1, p.trim, 0.11);
  }
  if (b.columns) {
    for (int i = 0; i <= b.arches; i++) pairOn(q, Face::mz, z, -W + ast * i, b.archFrom - 0.3, b.archFrom + b.archH + 0.4, 0.26, p.trim, 0.7);
  }
  // the string course over the base and the frieze
  block(q, -W - 0.15, W + 0.15, z - 0.28, z + 0.2, b.archFrom - 0.75, b.archFrom - 0.35, p.trim);
  const double fr = b.archFrom + b.archH + 0.55;
  block(q, -W - 0.2, W + 0.2, z - 0.28, z + 0.2, fr, b.E, p.trim);
  block(q, -W - 0.4, W + 0.4, z - 0.5, z + 0.2, b.E - 0.3, b.E, shade(p.trim, 1.03));
  if (b.name) lettersOn(q, Face::mz, z - 0.28, 0, fr + 0.28, *b.name, LetterOpts{std::min(1.1, b.E - fr - 0.7), GOLD_LETTER, 0.6, 0.13, 0.14, std::nullopt, 0.04});
  if (b.pediment) {
    pedimentOn(q, Face::mz, z, -W, W, b.E, std::min(3.5, W * 0.35), 0.5, p.trim);
    block(q, -W + 0.4, W - 0.4, z + 0.1, z + 1.4, b.E, b.E + std::min(3.1, W * 0.3), p.stone);
  }
  if (b.mansard) mansard(q, -W, W, z + 0.1, z + 8, b.E, *b.mansard, 0.7, p.slate, 1.3);
  if (b.statues) {
    for (int s : {-1, 1}) {
      prism(q, s * (W - 0.7), z + 0.5, b.E, b.E + 0.5, 0.42, 8, shade(p.stone, 0.82));
      prism(q, s * (W - 0.7), z + 0.5, b.E + 0.5, b.E + 1.5, 0.5, 8, shade(p.stone, 0.82), 0, 0.2);
      box(q, s * (W - 0.7), b.E + 1.6, z + 0.5, 0.14, 0.14, 0.14, shade(p.stone, 0.82));
    }
  }
  // the body's roof
  hipRoof(q, -HX + 0.6, HX - 0.6, z + 2, HZ - 0.6, body, 2.2, p.slate, 0);
  placed(out, q, 0, 0, 0);
  // (the whole drawn from y = 0: lifted to the street's grade)
  if (y != 0) {
    const size_t n0 = out.positions.size() - q.positions.size();
    for (size_t i = n0 + 1; i < out.positions.size(); i += 3) out.positions[i] += y;
  }
}

}  // namespace batch6_fronts_ts

namespace batch6_fronts {
using namespace batch6_fronts_ts;

// fronts.ts:29 — THE HÔTEL DU MINISTRE DES AFFAIRES ÉTRANGÈRES, "le Quai d'Orsay" (Jacques Lacornée, 1845–55)
inline void quaiOrsay(MeshBuilder& out, const Fit& fit) {
  // fronts.ts:30
  const double HX = 38.8, HZ = 19.4;
  fitted(out, fit, HX, HZ, [&](MeshBuilder& q) {
    // fronts.ts:32
    const Pal p = palette("#d9cdb4", "#4b5257");
    // ---- tunable (Commons: "Ministère français des Affaires Etrangères … Quai d'Orsay Paris", from the quay; x runs west, so the tall pavilion is on the right of the photograph)
    // fronts.ts:34 — eaves of the run, of the west pavilion, of the east pavilion
    const double E = 17.6, EP = 20.6, EE = 18.8;
    // fronts.ts:35 — the run's limits; the west pavilion's body ends at XP and a lower return follows to HX
    const double XE = -27, XW = 14, XP = 30.5;
    // fronts.ts:36 — the run's roof is a low zinc one, paler than the pavilions' slate (IGN ortho)
    const double PROUD = 1.0, OCULUS = 0.78, RUN_PITCH = 1.8;
    const Rgb RUN_ZINC = {0.5, 0.53, 0.55};
    // fronts.ts:37
    const std::vector<Storey> st = {{0.5, 3.7, true, 0.6}, {6.6, 5.2, false, 0.5}};
    // fronts.ts:38 — the run: a rusticated ground floor, the tall first-floor windows between free columns, the frieze of round windows, the balustraded roof line
    RangeOpts ro1;
    ro1.eaves = E;
    ro1.storeys = st;
    ro1.bay = 3.6;
    ro1.win = 1.6;
    ro1.rustic = 0.62;
    ro1.rusticTo = 5.9;
    ro1.cornice = 0.5;
    ro1.frames = true;
    ro1.faces = std::vector<Face>{Face::mz, Face::pz};
    range(q, XE, XW, -HZ, HZ, p, ro1);
    // fronts.ts:40
    const int n = 11;
    const double step = (XW - XE - 1.2) / n, z = -HZ - 0.45;
    // fronts.ts:41
    for (int i = 0; i <= n; i++) {
      const double t = XE + 0.6 + step * i;
      prism(q, t, z, 6.3, 13.4, 0.3, 8, p.trim);
      box(q, t, 6.1, z, 0.42, 0.2, 0.42, p.trim, 0);
      box(q, t, 13.5, z, 0.44, 0.2, 0.44, p.trim, 0);
    }
    // fronts.ts:47
    slabOn(q, Face::mz, -HZ, XE, XW, 13.7, 14.4, 0.85, p.trim);
    // fronts.ts:48 — the frieze of round windows
    for (int i = 0; i < n; i++) {
      const double t = XE + 0.6 + step * (i + 0.5);
      const double zz = -HZ - 0.06;
      for (int k = 0; k < 10; k++) {
        const double a0 = (k / 10.0) * kPi * 2, a1 = ((k + 1) / 10.0) * kPi * 2;
        q.quad({{{t, 15.5, zz}, {t + jsCos(a0) * OCULUS, 15.5 + jsSin(a0) * OCULUS, zz}, {t + jsCos(a1) * OCULUS, 15.5 + jsSin(a1) * OCULUS, zz}, {t, 15.5, zz}}},
               V3{0, 0, -1}, QUV, p.glass, 0);
        q.quad({{{t + jsCos(a0) * OCULUS, 15.5 + jsSin(a0) * OCULUS, zz - 0.02},
                 {t + jsCos(a0) * (OCULUS + 0.22), 15.5 + jsSin(a0) * (OCULUS + 0.22), zz - 0.02},
                 {t + jsCos(a1) * (OCULUS + 0.22), 15.5 + jsSin(a1) * (OCULUS + 0.22), zz - 0.02},
                 {t + jsCos(a1) * OCULUS, 15.5 + jsSin(a1) * OCULUS, zz - 0.02}}},
               V3{0, 0, -1}, QUV, p.trim, 0);
      }
    }
    // fronts.ts:57 — the first-floor balcony rail along the run
    slabOn(q, Face::mz, -HZ, XE, XW, 5.9, 6.2, 0.55, p.trim);
    rectOn(q, Face::mz, -HZ - 0.5, XE, XW, 6.2, 7.0, p.deep, 0.02);
    balustrade(q, XE, XW, -HZ, HZ, E, p, sideOpts({Face::mz, Face::pz}, 0.95));
    hipRoof(q, XE + 0.4, XW - 0.4, -HZ + 1.2, HZ - 1.2, E, RUN_PITCH, RUN_ZINC, 0);
    for (double x : {-20.0, -9.0, 3.0})
      for (double zc : {-4.0, 5.0}) block(q, x - 0.7, x + 0.7, zc - 0.5, zc + 0.5, E + 1, E + 4.6, p.deep);
    // fronts.ts:63 — the west pavilion: proud of the run, the columned balcony, the great arched window, statues in their niches, a roof of its own
    RangeOpts ro2;
    ro2.eaves = EP;
    ro2.storeys = {{0.5, 3.7, true, 0.6}, {6.6, 4.4, false, 0.5}, {13.4, 4.2, false, 0.5}};
    ro2.bay = 3.4;
    ro2.win = 1.5;
    ro2.rustic = 0.62;
    ro2.rusticTo = 5.9;
    ro2.cornice = 0.7;
    ro2.quoins = true;
    ro2.frames = true;
    ro2.faces = std::vector<Face>{Face::mz, Face::pz, Face::px};
    range(q, XW, XP, -HZ - PROUD, HZ, p, ro2);
    // fronts.ts:65
    const double zp = -HZ - PROUD;
    const double cw = (XW + XP) / 2;
    archOn(q, Face::mz, zp, cw, 7.4, 3.0, 7.6, p.glass, 0.1);
    archOn(q, Face::mz, zp, cw, 7.1, 3.8, 8.6, p.deep, 0.07);
    // fronts.ts:69
    for (int s : {-1, 1}) {
      archOn(q, Face::mz, zp, cw + s * 4.4, 8.2, 1.1, 2.9, p.deep, 0.1);
      statue(q, cw + s * 4.4, zp - 0.25, 8.0, 2.0, p.trim);
    }
    // fronts.ts:70
    pairOn(q, Face::mz, zp, XW + 1.3, 6.3, 17.2, 0.3, p.trim, 0.9);
    pairOn(q, Face::mz, zp, XP - 1.3, 6.3, 17.2, 0.3, p.trim, 0.9);
    // fronts.ts:72
    block(q, XW - 0.4, XP + 0.4, zp - 1.1, zp, 5.9, 6.2, p.trim);
    for (double t = XW; t <= XP + 0.01; t += 0.55) block(q, t - 0.05, t + 0.05, zp - 1.05, zp - 0.95, 6.2, 7, p.deep);
    // fronts.ts:74
    block(q, XW - 0.4, XP + 0.4, zp - 1.1, zp - 0.9, 7, 7.15, p.trim);
    balustrade(q, XW, XP, zp, HZ, EP, p, sideOpts({Face::mz, Face::px}, 0.95));
    PavOpts pv1;
    pv1.top = 4;
    pavilionRoof(q, XW + 0.8, XP - 0.8, zp + 0.6, HZ - 3, EP, 5.2, p, pv1);
    // fronts.ts:77 — the lower return beyond it
    RangeOpts ro3;
    ro3.eaves = E + 0.4;
    ro3.storeys = st;
    ro3.bay = 3.4;
    ro3.win = 1.5;
    ro3.rustic = 0.62;
    ro3.rusticTo = 5.9;
    ro3.cornice = 0.6;
    ro3.frames = true;
    range(q, XP, HX, -HZ, HZ, p, ro3);
    balustrade(q, XP, HX, -HZ, HZ, E + 0.4, p, sideOpts({Face::mz, Face::px}, 0.95));
    hipRoof(q, XP + 0.4, HX - 0.4, -HZ + 1.2, HZ - 1.2, E + 0.4, 3.0, p.slate, 0);
    // fronts.ts:81 — the east pavilion: smaller, a little proud, its own steep roof
    RangeOpts ro4;
    ro4.eaves = EE;
    ro4.storeys = {{0.5, 3.7, true, 0.6}, {6.6, 5.2, false, 0.5}};
    ro4.bay = 3.3;
    ro4.win = 1.5;
    ro4.rustic = 0.62;
    ro4.rusticTo = 5.9;
    ro4.cornice = 0.7;
    ro4.quoins = true;
    ro4.frames = true;
    ro4.faces = std::vector<Face>{Face::mz, Face::pz, Face::mx};
    range(q, -HX, XE, -HZ - 0.6, HZ, p, ro4);
    archOn(q, Face::mz, -HZ - 0.6, -HX + 4.3, 12.2, 1.2, 3.4, p.deep, 0.09);
    balustrade(q, -HX, XE, -HZ - 0.6, HZ, EE, p, sideOpts({Face::mz, Face::mx}, 0.95));
    PavOpts pv2;
    pv2.top = 3;
    pavilionRoof(q, -HX + 0.8, XE - 0.8, -HZ - 0.2, HZ - 3, EE, 4.6, p, pv2);
    tricolore(q, 6, -HZ + 8, E + 3.2, 5, 1.9);
    // fronts.ts:87 — the garden's bow, three storeys of it, on the south
    const double R = 8.5, Z = HZ + 0.5;
    prism(q, 0, Z, 0, E, R, 18, p.stone);
    prism(q, 0, Z, E - 0.7, E, R + 0.55, 18, p.trim);
    prism(q, 0, Z, E, E + 3.2, R, 18, p.slate, 0, 2.5);
    // fronts.ts:92
    for (int k = 1; k < 9; k++) {
      const double a = (k / 9.0) * kPi, x = -jsCos(a) * R, zz = Z + jsSin(a) * R, cx = -jsCos(a), cz = jsSin(a);
      const std::array<std::array<double, 3>, 3> storeysBow = {{{1, 5, 1.5}, {6.8, 12.3, 1.6}, {14, 16.5, 1.2}}};
      for (const auto& sb : storeysBow) {
        const double y0 = sb[0], y1 = sb[1], w = sb[2];
        const double ex = cz * w / 2, ez = -(-cx) * w / 2;
        q.quad({{{x - ex + cx * 0.08, y0, zz + ez * -1 + cz * 0.08},
                 {x + ex + cx * 0.08, y0, zz + ez + cz * 0.08},
                 {x + ex + cx * 0.08, y1, zz + ez + cz * 0.08},
                 {x - ex + cx * 0.08, y1, zz + ez * -1 + cz * 0.08}}},
               V3{cx, 0, cz}, QUV, p.glass, 0);
      }
    }
  });
}

// fronts.ts:104 — LE CONSEIL CONSTITUTIONNEL, 2 rue de Montpensier: the door on the Rue de Montpensier, its stone frame, its plaque, and the flag over it
inline void conseilDoor(MeshBuilder& out, const Fit& fit) {
  // fronts.ts:106
  const Pal p = palette("#dcd1b9", "#4b5257");
  const double y = fit.grade.value_or(0), z = -fit.hz;
  block(out, -3.4, 3.4, z, fit.hz, y, y + 6.4, p.stone);
  slabOn(out, Face::mz, z, -2.5, 2.5, y, y + 5.4, 0.25, p.trim);
  // fronts.ts:109
  const double zz = z - 0.25;
  archOn(out, Face::mz, zz, 0, y, 3.1, 4.5, hex("#2f3b36"), 0.09);
  rectOn(out, Face::mz, zz, -0.04, 0.04, y, y + 3, hex("#222"), 0.12);
  block(out, -2.9, 2.9, zz - 0.25, zz + 0.2, y + 5.3, y + 5.75, p.trim);
  rectOn(out, Face::mz, zz, 1.72, 2.36, y + 1.9, y + 2.6, hex("#b9a874"), 0.08);
  tricolore(out, -0.9, zz - 0.5, y + 5.75, 2.8, 1.7);
}

// fronts.ts:117 — LA SALLE PLEYEL (Gustave Lyon, Jean-Marcel Auburtin and André Granet, 1927)
// OSM's block is far from the 83 × 38 m box, and the hall filled the box into the street (owner, 2026-11-05)
inline constexpr double PLEYEL_ACROSS = 0.8, PLEYEL_ALONG = 1;
// the box's front corner stood 4-8 m into the Faubourg (owner #231, 2026-11-16): the front is set back, the marquee kept short
inline constexpr double PLEYEL_SETBACK = 4.5, PLEYEL_MARQUEE = 1.4;
inline void sallePleyel(MeshBuilder& out, const Fit& fit) {
  const double HX = 19, HZ = 41.4;
  Fit f2 = fit;
  f2.hx = fit.hx * PLEYEL_ACROSS;
  f2.hz = fit.hz * PLEYEL_ALONG;
  fitted(out, f2, HX, HZ, [&](MeshBuilder& q) {
    // fronts.ts:122
    const Pal p = palette("#d9cfb8", "#50565a");
    const double z = -HZ + PLEYEL_SETBACK, E = 30;
    block(q, -HX, HX, z, HZ, 0, E, p.stone);
    // the dark base, the doors with their warm light, the marquee
    rectOn(q, Face::mz, z, -HX, HX, 0, 5.4, hex("#1e1f20"), 0.08);
    for (int i = 0; i < 7; i++) {
      const double t = -10.5 + i * 3.5;
      litOn(q, Face::mz, z, t - 1.4, t + 1.4, 0.2, 3.5, WARM, 0.12);
      rectOn(q, Face::mz, z, t - 0.05, t + 0.05, 0.2, 3.5, hex("#2b2118"), 0.15);
    }
    block(q, -13.5, 13.5, z - PLEYEL_MARQUEE + 0.2, z, 3.8, 4.25, hex("#38332b"));
    block(q, -13.7, 13.7, z - PLEYEL_MARQUEE, z - PLEYEL_MARQUEE + 0.4, 3.75, 4.95, hex("#1b1b1c"));
    lettersOn(q, Face::mz, z - PLEYEL_MARQUEE, 0, 3.95, "SALLE PLEYEL", LetterOpts{0.8, hex("#e9d6a8"), 0.6, 0.12, 0.16, EMIT, 0.03});
    // the piers and the strips, each three bays a group, the name of the house cut in the frieze
    const int bays = 11;
    const double step = (2 * HX) / bays;
    for (int i = 0; i < bays; i++) {
      const double t = -HX + step * (i + 0.5), w = step - 1.05;
      rectOn(q, Face::mz, z, t - w / 2, t + w / 2, 6.1, 25.2, hex("#2a2e30"), 0.07);
      for (double y = 8.65; y < 25; y += 2.65) rectOn(q, Face::mz, z, t - w / 2, t + w / 2, y - 0.18, y + 0.18, shade(p.stone, 0.92), 0.1);
      slabOn(q, Face::mz, z, t + step / 2 - 0.3, t + step / 2 + 0.3, 5.4, 26, 0.4, p.trim);
    }
    block(q, -HX, HX, z - 0.5, z + 0.5, 5.2, 6.1, p.trim);
    block(q, -HX - 0.1, HX + 0.1, z - 0.55, z + 0.5, 25.2, 26.8, p.trim);
    block(q, -HX - 0.3, HX + 0.3, z - 0.7, z + 0.5, 29.5, 30, p.trim);
    for (int s : {-1, 1}) block(q, s * HX - 0.7, s * HX + 0.7, z - 0.5, z + 0.5, 5.4, 30, p.trim);
    lettersOn(q, Face::mz, z - 0.55, 0, 27.3, "PLEYEL", LetterOpts{1.6, shade(p.stone, 0.55), 0.62, 0.24, 0.5, std::nullopt, 0.05});
    // the flanks' plain windows, set back floors and roof
    for (Face f : {Face::mx, Face::px}) {
      const double plane = f == Face::mx ? -HX : HX;
      for (double t = z + 5; t < HZ - 4; t += 4)
        for (double y = 6.5; y < 28; y += 3.2) rectOn(q, f, plane, t - 0.8, t + 0.8, y, y + 1.9, p.glass, 0.07);
    }
    block(q, -HX + 2.6, HX - 2.6, z + 2.6, HZ - 1, 30, 33, shade(p.stone, 0.92));
    for (double t = -HX + 4; t < HX - 3; t += 3.2) rectOn(q, Face::mz, z + 2.6, t - 0.8, t + 0.8, 30.7, 32.5, p.glass, 0.06);
    block(q, -HX + 2.3, HX - 2.3, z + 2.3, HZ - 0.7, 33, 33.35, p.trim);
    hipRoof(q, -HX + 3.5, HX - 3.5, z + 3.5, HZ - 2, 33.35, 2.2, p.slate, 0);
  });
}

// fronts.ts:166 — the boulevard theatres
// fronts.ts:197 — LE CASINO DE PARIS, 16 rue de Clichy
inline void casinoParis(MeshBuilder& out, const Fit& fit) {
  Bill b;
  b.W = 8.2;
  b.E = 15.5;
  b.arches = 3;
  b.archFrom = 5.6;
  b.archH = 6.4;
  b.name = std::string("CASINO DE PARIS");
  b.neon = std::string("CASINO");
  b.doors = 4;
  b.body = 18;
  b.statues = true;
  bill(out, fit, b);
}

// fronts.ts:200 — LE THÉÂTRE MOGADOR, 25 rue de Mogador
inline void mogador(MeshBuilder& out, const Fit& fit) {
  Bill b;
  b.W = 12;
  b.E = 20;
  b.arches = 3;
  b.archFrom = 6;
  b.archH = 9.5;
  b.name = std::string("THEATRE MOGADOR");
  b.neon = std::string("MOGADOR");
  b.doors = 5;
  b.columns = true;
  b.mansard = 3.2;
  b.body = 24;
  bill(out, fit, b);
}

// fronts.ts:203 — LE TRIANON, 80 boulevard de Rochechouart
inline void trianonRochechouart(MeshBuilder& out, const Fit& fit) {
  Bill b;
  b.W = 12.6;
  b.E = 18;
  b.stone = std::string("#d8caac");
  b.arches = 5;
  b.archFrom = 6;
  b.archH = 7;
  b.name = std::string("LE TRIANON");
  b.doors = 5;
  b.statues = true;
  b.body = 20;
  bill(out, fit, b);
}

// fronts.ts:206 — LE GYMNASE MARIE-BELL, 38 boulevard de Bonne-Nouvelle
inline void gymnase(MeshBuilder& out, const Fit& fit) {
  Bill b;
  b.W = std::min(fit.hx, 11.0);
  b.E = 17;
  b.arches = 5;
  b.archFrom = 5.8;
  b.archH = 7;
  b.name = std::string("GYMNASE");
  b.doors = 5;
  b.columns = true;
  b.pediment = false;
  b.mansard = 2.8;
  b.body = 19;
  bill(out, fit, b);
}

// fronts.ts:261 — LE THÉÂTRE DES VARIÉTÉS, 7 boulevard Montmartre
inline void varietes(MeshBuilder& out, const Fit& fit) {
  // fronts.ts:262
  const double y = fit.grade.value_or(0), W = fit.hx, z = -fit.hz, E = 15.4;
  const Pal p = palette("#dcd1b9", "#4d5458");
  block(out, -W, W, z, fit.hz, y, y + E, p.stone);
  for (double t = 0.6; t < 5; t += 0.6) rectOn(out, Face::mz, z, -W, W, y + t - 0.05, y + t + 0.05, p.deep, 0.03);
  const int n = 5;
  const double step = (2 * W) / n;
  for (int i = 0; i < n; i++) {
    const double t = -W + step * (i + 0.5);
    archOn(out, Face::mz, z, t, y, 2.2, 3.8, hex("#201a14"), 0.08);
    litOn(out, Face::mz, z, t - 0.95, t + 0.95, y + 2.2, y + 3, WARM, 0.1);
    rectOn(out, Face::mz, z, t - 1.05, t + 1.05, y + 6, y + 10, p.glass, 0.08);
    rectOn(out, Face::mz, z, t - 0.9, t + 0.9, y + 11, y + 13.4, p.glass, 0.08);
  }
  block(out, -W - 0.15, W + 0.15, z - 0.4, z, y + 4.9, y + 5.5, p.trim);
  block(out, -W - 0.15, W + 0.15, z - 0.4, z, y + 10.3, y + 10.8, p.trim);
  for (int i = 0; i <= n; i++) {
    const double off = i == 0 ? 0.4 : i == n ? -0.4 : 0;
    pairOn(out, Face::mz, z, -W + step * i + off, y + 5.5, y + 10.3, 0.3, p.trim, 0.72);
    pairOn(out, Face::mz, z, -W + step * i + off, y + 10.8, y + 14.5, 0.25, p.trim, 0.66);
  }
  block(out, -W - 0.25, W + 0.25, z - 0.5, z, y + 14.5, y + E, p.trim);
  pedimentOn(out, Face::mz, z, -W, W, y + E, 2.8, 0.45, p.trim);
  block(out, -W + 0.4, W - 0.4, z + 0.2, fit.hz, y + E, y + E + 2.5, p.stone);
  lettersOn(out, Face::mz, z - 0.4, 0, y + 5.0, "THEATRE DES VARIETES", LetterOpts{0.4, GOLD_LETTER, 0.6, 0.07, 0.07, std::nullopt, 0.03});
}

// fronts.ts:275 — LE THÉÂTRE MARIGNY (Charles Garnier, 1883): Garnier's round building, an octagon of stone with tall windows
inline void marigny(MeshBuilder& out, const Fit& fit) {
  // fronts.ts:276
  const double y = fit.grade.value_or(0), R = std::min(fit.hx, fit.hz), E = 12.5;
  const Pal p = palette("#dcd1b9", "#4b5257");
  prism(out, 0, 0, y, y + E, R, 8, p.stone);
  prism(out, 0, 0, y + E - 0.5, y + E, R + 0.5, 8, p.trim);
  // fronts.ts:280
  const double a = R * jsCos(kPi / 8), side = 2 * R * jsSin(kPi / 8);
  for (int k = 0; k < 8; k++) {
    MeshBuilder q;
    for (double t : {-side * 0.28, 0.0, side * 0.28}) {
      archOn(q, Face::mz, -a - 0.02, t, y + 6, 1.9, 5, p.glass, 0.08);
      rectOn(q, Face::mz, -a - 0.02, t - 0.9, t + 0.9, y + 1.1, y + 4.4, k == 0 ? hex("#1f1a15") : p.glass, 0.08);
    }
    slabOn(q, Face::mz, -a - 0.02, -side / 2, side / 2, y + 4.8, y + 5.2, 0.15, p.trim);
    placed(out, q, (k * kPi) / 4, 0, 0);
  }
  // the drum and its dome
  prism(out, 0, 0, y + E, y + E + 3.4, R * 0.62, 16, shade(p.stone, 0.95));
  prism(out, 0, 0, y + E + 3.4, y + E + 3.8, R * 0.65, 16, p.trim);
  dome(out, 0, 0, y + E + 3.8, R * 0.62, R * 0.28, hex("#57615f"), 16);
  prism(out, 0, 0, y + E + 3.8 + R * 0.28 - 0.1, y + E + 3.8 + R * 0.28 + 1.6, 0.9, 8, hex("#57615f"), 0, 0.25);
  // the porch to the garden, four columns under an entablature
  const double z = -a;
  block(out, -6.6, 6.6, z - 4.4, z, y, y + 0.5, shade(p.stone, 0.88));
  for (double t : {-5.5, -1.85, 1.85, 5.5}) prism(out, t, z - 3.6, y + 0.5, y + 7.2, 0.46, 10, p.trim);
  block(out, -6.4, 6.4, z - 4.3, z, y + 7.2, y + 8.4, p.trim);
  block(out, -6.6, 6.6, z - 4.5, z, y + 8.4, y + 8.75, shade(p.trim, 1.03));
  lettersOn(out, Face::mz, z - 4.3, 0, y + 7.48, "THEATRE MARIGNY", LetterOpts{0.6, GOLD_LETTER, 0.6, 0.09, 0.1, std::nullopt, 0.03});
}

}  // namespace batch6_fronts
}  // namespace geo
