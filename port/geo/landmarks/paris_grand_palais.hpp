// landmarks/paris/grand-palais.ts — the Grand Palais (glass nave and dome, colonnade front, pylons with groups, quadrigas). Line-by-line;
// `// grand-palais.ts:N`.
#pragma once
#include "paris_palaces_common.hpp"
#include "paris_minor_sculpt.hpp"

namespace geo {

// grand-palais.ts:27
inline void grandPalais(MeshBuilder& out, const Fit& fit) {
  using minor_sculpt::Pose;
  using minor_sculpt::Relief;
  using minor_sculpt::V;
  using AV = std::array<V, 2>;
  const Rgb stone = hex("#c9bfa8");
  const Rgb deep = shade(stone, 0.84);
  const Rgb glass{0.3, 0.37, 0.39};
  const Rgb iron{0.24, 0.39, 0.32};
  const Rgb bronze{0.27, 0.43, 0.36};
  const double hx = std::min(std::max(fit.hx, 90.0), 103.0);
  const double hz = std::min(std::max(fit.hz, 50.0), 80.0);
  const double front = -hz;
  const double naveW = 52;
  const double nz0 = front + 4;
  const double nz1 = nz0 + naveW;
  const double wall = 20;

  // ---- the stone body of the nave, and the Palais de la Decouverte behind it
  block(out, -hx, hx, nz0, nz1, 0, wall, stone);
  block(out, -hx - 0.4, hx + 0.4, nz0 - 0.6, nz1 + 0.6, wall, wall + 1.4, deep);
  // the Palais de la Decouverte fills the whole west side, round two light courts either side of the transept
  block(out, -hx, hx, nz1, hz, 0, wall - 2, stone);
  block(out, -hx - 0.4, hx + 0.4, nz1, hz + 0.6, wall - 2, wall - 0.8, deep);
  for (double sx : {-1.0, 1.0}) block(out, sx * hx * 0.55 - 22, sx * hx * 0.55 + 22, nz1 + 14, hz - 14, wall - 0.8, wall - 0.7, {0.34, 0.36, 0.36});

  // ---- the colonnade along the front: a raised base, paired columns, the entablature and balustrade
  const double cz = front + 1.6;
  block(out, -hx + 18, hx - 18, front - 1, nz0, 0, 2.2, shade(stone, 0.93));
  for (double x = -hx + 22; x <= hx - 22 + 0.01; x += 6) {
    for (double dx : {-0.9, 0.9}) {
      ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = ColumnTier::mid; co.heading = M_PI;
      classicalColumn(out, x + dx, cz, 2.2, wall - 1.6, 0.55, shade(stone, 1.08), co);
    }
  }
  block(out, -hx + 18, hx - 18, front, nz0, wall - 1.6, wall, shade(stone, 1.02));
  // the wall behind the colonnade, in shadow, with its tall windows
  for (double x = -hx + 25; x <= hx - 25; x += 6) {
    if (std::fabs(x) < 36) continue;
    block(out, x - 1.1, x + 1.1, nz0 - 0.05, nz0, 3, wall - 3, {0.2, 0.23, 0.25});
    // the balustrade's statues, one every other bay
    if (((long long)jsRound((x + hx) / 6)) % 2 == 0) {
      block(out, x - 0.5, x + 0.5, front + 0.6, front + 1.6, wall, wall + 1.5, stone);
      prism(out, x, front + 1.1, wall + 1.5, wall + 3.4, 0.42, 6, shade(stone, 1.05), FIXED, 0.28);
      prism(out, x, front + 1.1, wall + 3.4, wall + 4, 0.2, 6, shade(stone, 1.05), FIXED, 0.16);
    }
  }
  block(out, -hx + 18, hx - 18, front + 0.3, front + 1.9, wall, wall + 1.1, shade(stone, 1.03));

  // ---- the central entrance: two great pylons, x +-21...+-34, the deep porch of tall columns between them
  const Rgb dark{0.16, 0.18, 0.2};
  block(out, -21, 21, front - 3, nz0 + 2, 0, 2.2, shade(stone, 0.93));
  for (int i = 0; i < 7; i++) block(out, -21, 21, front - 3 - (7 - i) * 0.6, front - 3 - (6 - i) * 0.6, 0, 0.32 * (i + 1), shade(stone, 0.9));
  block(out, -21, 21, nz0, nz0 + 2, 0, wall + 3, stone);
  for (double ax : {-12.0, 0.0, 12.0}) {
    block(out, ax - 3.4, ax + 3.4, nz0 - 0.08, nz0, 2.2, 11, dark);
    prism(out, ax, nz0 - 0.04, 11, 14.2, 3.4, 12, dark, FIXED, 0.1, false);
    for (double x = ax - 3; x <= ax + 3; x += 1.5) box(out, x, 7, nz0 - 0.12, 0.05, 4.6, 0.05, bronze, FIXED);
  }
  for (double x : {-16.2, -9.8, -3.3, 3.3, 9.8, 16.2}) {
    ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = ColumnTier::near; co.heading = M_PI;
    classicalColumn(out, x, front - 1.6, 2.2, wall, 0.86, shade(stone, 1.08), co);
  }
  block(out, -21, 21, front - 2.6, nz0 + 2, wall, wall + 2.4, shade(stone, 1.03));
  for (double sx : {-1.0, 1.0}) {
    const double x0 = sx > 0 ? 21 : -34;
    const double x1 = sx > 0 ? 34 : -21;
    const double cx = (x0 + x1) / 2;
    block(out, x0, x1, front - 4, nz0 + 4, 0, wall + 8.5, stone);
    block(out, x0 - 0.5, x1 + 0.5, front - 4.5, nz0 + 4.2, wall + 1, wall + 2.4, shade(stone, 1.05));
    // the paired columns on its front and the tall window between
    for (double dx : {-5.2, -3.6, 3.6, 5.2}) {
      ColumnOpts co; co.order = ColumnOrder::ionic; co.tier = ColumnTier::near; co.heading = M_PI;
      classicalColumn(out, cx + dx, front - 4.5, 2.4, wall + 1, 0.72, shade(stone, 1.08), co);
    }
    block(out, cx - 1.7, cx + 1.7, front - 4.05, front - 4, 7, wall - 1, dark);
    block(out, cx - 1.7, cx + 1.7, front - 4.05, front - 4, 1.5, 5, dark);
    // the group at its foot, the attic's garland and the great group on top
    Relief foot(out, cx, 0, front - 5.6, shade(stone, 1.05), 0.9);
    block(out, cx - 2.2, cx + 2.2, front - 7, front - 4, 0, 2.2, shade(stone, 0.93));
    {
      Pose p; p.hip = {0, 3.9, 0.3}; p.chest = {0, 5.2, 0.32}; p.head = {0, 6.3, 0.35}; p.k = 0.72;
      p.armL = AV{V{-1, 5.2, 0.35}, V{-1.2, 6.2, 0.35}}; p.armR = AV{V{1, 5, 0.35}, V{1, 4, 0.35}};
      p.legL = AV{V{-0.45, 3, 0.4}, V{-0.6, 2.25, 0.5}}; p.legR = AV{V{0.45, 3, 0.4}, V{0.6, 2.25, 0.5}};
      minor_sculpt::figure(foot, p);
    }
    block(out, x0 + 1.5, x1 - 1.5, front - 2.5, front + 9, wall + 8.5, wall + 10.3, stone);
    prism(out, cx, front + 3, wall + 10.3, wall + 15.2, 3, 8, stone, FIXED, 1.2);
    Relief top(out, cx, wall + 10.3, front + 1.5, shade(stone, 1.06), 1);
    {
      Pose p; p.hip = {0, 6.2, 0.4}; p.chest = {0.15, 7.6, 0.45}; p.head = {0.3, 8.8, 0.5}; p.k = 0.72;
      p.armL = AV{V{-0.95, 8.6, 0.5}, V{-0.8, 10.1, 0.5}}; p.armR = AV{V{1.1, 7.6, 0.5}, V{1.5, 6.5, 0.5}};
      p.skirt = minor_sculpt::Skirt{{0, 2.2, 0.4}, 1.3};
      minor_sculpt::figure(top, p);
    }
    for (double s : {-1.0, 1.0}) {
      Pose p; p.hip = {s * 1.9, 1.4, 0.6}; p.chest = {s * 1.8, 2.6, 0.6}; p.head = {s * 1.75, 3.45, 0.6}; p.k = 0.55;
      p.armL = AV{V{s * 1.2, 2.5, 0.65}, V{s * 0.8, 3.1, 0.7}};
      p.legL = AV{V{s * 1.4, 0.7, 0.7}, V{s * 1.5, 0.03, 0.7}}; p.legR = AV{V{s * 2.3, 0.7, 0.7}, V{s * 2.4, 0.03, 0.7}};
      minor_sculpt::figure(top, p);
    }
  }

  // ---- the end pavilions, with the bronze quadrigas rearing on top
  for (double sx : {-1.0, 1.0}) {
    const double x0 = sx * (hx - 18);
    const double xl = std::min(x0, sx * hx);
    const double xr = std::max(x0, sx * hx);
    block(out, xl, xr, front - 2, nz0 + 8, 0, wall + 6, stone);
    block(out, xl - 0.4, xr + 0.4, front - 2.5, nz0 + 8.4, wall + 6, wall + 7.2, deep);
    const double qx = sx * (hx - 9);
    block(out, qx - 3.2, qx + 3.2, front + 1, front + 7, wall + 7.2, wall + 9, shade(stone, 0.95));
    // Recipon's quadriga: four horses abreast, rearing over the corner, the winged figure in her chariot behind them
    Relief Rl(out, qx, wall + 9, front + 2.4, bronze, 1);
    for (double dx : {-2.2, -0.75, 0.75, 2.2}) {
      minor_sculpt::BeastOpts b;
      b.rump = {dx, 2.2, 0.1}; b.chest = {dx, 3.8, 1.1}; b.poll = {dx, 5.6, 1.3}; b.muzzle = {dx, 5.5, 1.9};
      b.legs = {{V{dx - 0.3, 1.9, 0}, V{dx - 0.3, 1, 0}, V{dx - 0.3, 0.05, 0}}, {V{dx + 0.3, 1.9, 0}, V{dx + 0.3, 1, 0}, V{dx + 0.3, 0.05, 0}},
                {V{dx - 0.3, 3.5, 1.3}, V{dx - 0.35, 3.1, 1.9}, V{dx - 0.3, 2.5, 2.1}}, {V{dx + 0.3, 3.5, 1.3}, V{dx + 0.35, 3.4, 1.9}, V{dx + 0.3, 2.9, 2.2}}};
      b.tail = {V{dx, 2.4, -0.2}, V{dx, 1.5, -0.4}};
      b.girth = 0.55;
      minor_sculpt::beast(Rl, b);
    }
    box(out, qx, wall + 11, front + 5, 2.4, 2, 1.2, bronze, FIXED);
    prism(out, qx, front + 5, wall + 13, wall + 17.6, 0.75, 6, bronze, FIXED, 0.4);
    prism(out, qx, front + 5, wall + 17.6, wall + 18.4, 0.3, 6, bronze, FIXED, 0.22);
    for (double s : {-1.0, 1.0}) beam(out, {qx + s * 0.5, wall + 16.2, front + 5}, {qx + s * 3, wall + 18.6, front + 5.6}, 0.28, bronze, 0.08);
    beam(out, {qx, wall + 17, front + 5}, {qx + 1, wall + 19.4, front + 4.6}, 0.1, bronze);
  }

  // ---- the glass nave: a barrel vault on iron ribs, springing from the cornice
  const double vz = (nz0 + nz1) / 2;
  const double R = naveW / 2 - 1;
  const double rise = 16;
  const int seg = 12;
  auto arc = [&](int k) -> std::array<double, 2> {
    const double a = M_PI * ((double)k / seg);
    return {vz - jsCos(a) * R, wall + 1.4 + jsSin(a) * rise};
  };
  const double vx0 = -hx + 4;
  const double vx1 = hx - 4;
  for (int k = 0; k < seg; k++) {
    const auto a0 = arc(k), a1 = arc(k + 1);
    const double z0 = a0[0], y0 = a0[1], z1 = a1[0], y1 = a1[1];
    const double nz = -(y1 - y0);
    const double ny = z1 - z0;
    const double l = jsOr1(jsHypot({nz, ny}));
    out.quad({{{vx0, y0, z0}, {vx1, y0, z0}, {vx1, y1, z1}, {vx0, y1, z1}}}, {0, ny / l, nz / l}, UVQ, glass, FIXED);
  }
  for (double x = vx0; x <= vx1 + 0.01; x += 7.5) {
    for (int k = 0; k < seg; k++) {
      const auto a0 = arc(k), a1 = arc(k + 1);
      beam(out, {x, a0[1] + 0.1, a0[0]}, {x, a1[1] + 0.1, a1[0]}, 0.22, iron);
    }
  }
  // the vault's two ends: the glass gable walls — a fan of glazing from the crown's foot down to the springing, with iron mullions
  for (int e = 0; e < 2; e++) {
    const double vx = e == 0 ? vx0 : vx1;
    const double sgn = e == 0 ? -1 : 1;
    const V3 hub{vx, wall + 1.4 + rise * 0.5, vz};
    for (int k = 0; k < seg; k++) {
      const auto a0 = arc(k), a1 = arc(k + 1);
      const double z0 = a0[0], y0 = a0[1], z1 = a1[0], y1 = a1[1];
      if (sgn > 0) out.quad({{hub, {vx, y0, z0}, {vx, y1, z1}, {vx, y1, z1}}}, {sgn, 0, 0}, UVQ, glass, FIXED);
      else out.quad({{hub, {vx, y1, z1}, {vx, y0, z0}, {vx, y0, z0}}}, {sgn, 0, 0}, UVQ, glass, FIXED);
      beam(out, hub, {vx, y0, z0}, 0.12, iron);
    }
    block(out, vx - 0.1, vx + 0.1, vz - R, vz + R, wall + 1.2, wall + 1.5, iron);
  }
  // the vault's ridge and its two eaves, in iron
  beam(out, {vx0, wall + 1.4 + rise + 0.2, vz}, {vx1, wall + 1.4 + rise + 0.2, vz}, 0.3, iron);

  // ---- the transept vault back over the Palais de la Decouverte's hall
  const double tw = 20;
  for (int k = 0; k < seg; k++) {
    const double a0 = M_PI * ((double)k / seg);
    const double a1 = M_PI * (((double)k + 1) / seg);
    const double x0 = -jsCos(a0) * tw;
    const double x1 = -jsCos(a1) * tw;
    const double y0 = wall - 0.8 + jsSin(a0) * 11;
    const double y1 = wall - 0.8 + jsSin(a1) * 11;
    out.quad({{{x0, y0, vz}, {x0, y0, hz - 6}, {x1, y1, hz - 6}, {x1, y1, vz}}}, {x0 + x1 == 0 ? 0 : (x0 + x1) / (2 * tw), 0.9, 0}, UVQ, glass, FIXED);
  }

  // ---- the dome over the middle: a drum, the ribbed glass dome, the lantern and the flag
  const double dr = 17;
  prism(out, 0, vz, wall + 1.4, wall + 6, dr, 16, deep, FIXED);
  const int bands = 6;
  for (int b = 0; b < bands; b++) {
    const double t0 = (double)b / bands;
    const double t1 = ((double)b + 1) / bands;
    const double r0 = dr * jsCos((t0 * M_PI) / 2);
    const double r1 = dr * jsCos((t1 * M_PI) / 2);
    const double y0 = wall + 6 + jsSin((t0 * M_PI) / 2) * 20;
    const double y1 = wall + 6 + jsSin((t1 * M_PI) / 2) * 20;
    prism(out, 0, vz, y0, y1, std::max(r0, 0.8), 16, glass, FIXED, std::max(r1, 0.8));
  }
  for (int i = 0; i < 16; i++) {
    const double a = ((double)i / 16) * M_PI * 2;
    bool have = false;
    V3 prev{};
    for (int b = 0; b <= bands; b++) {
      const double t = (double)b / bands;
      const double r = std::max(0.8, dr * jsCos((t * M_PI) / 2)) + 0.12;
      const V3 p{jsSin(a) * r, wall + 6 + jsSin((t * M_PI) / 2) * 20, vz + jsCos(a) * r};
      if (have) beam(out, prev, p, 0.18, iron);
      prev = p;
      have = true;
    }
  }
  // the lunette over the porch: the dome's green rim, its fan of glazing, seen head-on over the attic
  const double lz = nz0 + 7;
  const double ly = wall + 3;
  const double lr = 18.5;
  for (int i = 0; i < 16; i++) {
    const double a0 = ((double)i / 16) * M_PI, a1 = (((double)i + 1) / 16) * M_PI;
    auto P = [&](double a, double r) -> V3 { return {jsCos(a) * r, ly + jsSin(a) * r * 0.86, lz}; };
    out.quad({{P(a0, 0), P(a0, lr), P(a1, lr), P(a1, 0)}}, {0, 0, -1}, UVQ, glass, FIXED);
    beam(out, P(a0, lr + 0.5), P(a1, lr + 0.5), 0.75, iron);
    beam(out, P(a0, 2), P(a0, lr), 0.12, iron);
    beam(out, P(a0, lr * 0.55), P(a1, lr * 0.55), 0.1, iron);
  }
  beam(out, {-lr - 0.5, ly, lz}, {lr + 0.5, ly, lz}, 0.4, iron);
  block(out, -lr, lr, lz, vz, ly - 2, ly, shade(stone, 0.9));
  prism(out, 0, vz, wall + 26, wall + 30, 1.4, 8, iron, FIXED, 1.0);
  prism(out, 0, vz, wall + 30, wall + 31, 1.3, 8, iron, FIXED, 0.1);
  box(out, 0, wall + 34, vz, 0.06, 3, 0.06, iron, FIXED);
  // the tricolour, three upright bands
  box(out, 0.35, wall + 36, vz, 0.3, 0.7, 0.02, {0.18, 0.28, 0.62}, FIXED);
  box(out, 0.95, wall + 36, vz, 0.3, 0.7, 0.02, {0.95, 0.95, 0.95}, FIXED);
  box(out, 1.55, wall + 36, vz, 0.3, 0.7, 0.02, {0.8, 0.15, 0.18}, FIXED);
}

}  // namespace geo
