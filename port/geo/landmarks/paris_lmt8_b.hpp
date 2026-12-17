// landmarks/paris/monuments/minor/: fontaine-joyeuse, fontaine-labyrinthe, fontaine-lions-jardin-plantes, fontaine-moliere, fontaine-octave-greard.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "column.hpp"

namespace geo {

// ---- fontaine-joyeuse.ts
namespace fontaine_joyeuse_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.7, HZ = 1.0;
constexpr double BACK_Z = 0.45, WALL_FRONT = -0.35, NICHE_BACK = 0.30, PIL_PROUD = 0.2, PIL_X = 1.2, PIL_W = 0.55, PED_H = 1.1, PED_W = 0.9;
constexpr double SHAFT_TOP = 3.7, CAP_H = 0.3, ENT_Y = 4.0, ARCH_H = 0.2, FRIEZE_H = 0.35, CORN_H = 0.3, CORN_OUT = 0.14, NICHE_A = 0.78, SPRING = 2.9;
constexpr double ARCHIVOLT = 0.16, GRILLE_H = 1.1, BAR_PITCH = 0.1, TAZZA_Y = 1.85, TAZZA_R = 0.4;
inline void draw(MeshBuilder& q) {  // fontaine-joyeuse.ts:51
  const Rgb STONE = hex("#cbbb98"), PALE = hex("#d8caa8"), DARK = hex("#a39878"), NICHE = hex("#b69f84"), DOME = hex("#c4b494"), WATER = hex("#6d93a0"), FALL = hex("#c4d8dc"), IRON = hex("#2e2f2d");
  auto y = [](double v) { return G + v; };
  const double fz = WALL_FRONT - PIL_PROUD;
  block(q, -HX, HX, fz - 0.12, BACK_Z, y(-0.2), y(0.1), DARK);
  const double A = NICHE_A;
  block(q, -1.5, -A, WALL_FRONT, BACK_Z, y(0.1), y(ENT_Y), STONE);
  block(q, A, 1.5, WALL_FRONT, BACK_Z, y(0.1), y(ENT_Y), STONE);
  const int N = 14;
  for (int i = 0; i < N; i++) {
    const double x0 = -A + (double(i) / N) * 2 * A, x1 = x0 + (2 * A) / N, xc = (x0 + x1) / 2;
    const double h = SPRING + std::sqrt(jsMax(0.0, A * A - xc * xc)) * 0.82;
    block(q, x0, x1, WALL_FRONT, BACK_Z, y(h), y(ENT_Y), STONE);
  }
  block(q, -A, A, NICHE_BACK, BACK_Z, y(0.1), y(SPRING), NICHE);
  for (int i = 0; i < N; i++) {
    const double x0 = -A + (double(i) / N) * 2 * A, x1 = x0 + (2 * A) / N, xc = (x0 + x1) / 2;
    const double h = SPRING + std::sqrt(jsMax(0.0, A * A - xc * xc)) * 0.82;
    block(q, x0, x1, NICHE_BACK, BACK_Z, y(SPRING), y(h), DOME);
  }
  const int R = 8;
  for (int k = 0; k < R; k++) {
    const double f = 1 - double(k) / R;
    const double a = A * f;
    const double z1 = WALL_FRONT + 0.02 + k * ((NICHE_BACK - WALL_FRONT - 0.04) / R);
    const double z0 = z1 + (NICHE_BACK - WALL_FRONT - 0.04) / R;
    for (int i = 0; i < 10; i++) {
      const double x0 = -a + (double(i) / 10) * 2 * a, x1 = x0 + (2 * a) / 10, xc = (x0 + x1) / 2;
      const double h = SPRING - 0.02 + std::sqrt(jsMax(0.0, a * a - xc * xc)) * 0.82;
      block(q, x0, x1, z1, z0, y(SPRING - 0.05), y(h), shade(DOME, 0.95 + 0.05 * f));
    }
  }
  const int M = 20;
  const double rr = A + ARCHIVOLT / 2;
  for (int i = 0; i < M; i++) {
    const double a0 = (double(i) / M) * PI, a1 = (double(i + 1) / M) * PI;
    auto p = [&](double a) -> V3 { return {jsCos(a) * rr, y(SPRING + jsSin(a) * rr * 0.82), WALL_FRONT - 0.05}; };
    beam(q, p(a0), p(a1), ARCHIVOLT / 2, PALE);
  }
  for (int s : {-1, 1}) block(q, jsMin(s * A, s * (A + 0.2)), jsMax(s * A, s * (A + 0.2)), WALL_FRONT - 0.07, WALL_FRONT, y(SPRING - 0.12), y(SPRING + 0.08), PALE);
  for (int s : {-1, 1}) {
    const double cx = s * PIL_X;
    block(q, cx - PED_W / 2, cx + PED_W / 2, fz - 0.07, BACK_Z, y(0.1), y(PED_H), shade(STONE, 0.97));
    block(q, cx - PED_W / 2 - 0.05, cx + PED_W / 2 + 0.05, fz - 0.1, BACK_Z, y(PED_H - 0.12), y(PED_H), PALE);
    block(q, cx - PIL_W / 2 - 0.04, cx + PIL_W / 2 + 0.04, fz, WALL_FRONT, y(PED_H), y(PED_H + 0.12), PALE);
    block(q, cx - PIL_W / 2, cx + PIL_W / 2, fz, WALL_FRONT, y(PED_H + 0.12), y(SHAFT_TOP), shade(STONE, 1.02));
    for (int i = 0; i < 5; i++) {
      const double fx = cx - PIL_W / 2 + PIL_W * (i + 0.5) / 5;
      block(q, fx - 0.012, fx + 0.012, fz - 0.015, fz + 0.02, y(PED_H + 0.4), y(SHAFT_TOP - 0.3), shade(DARK, 0.9));
    }
    block(q, cx - PIL_W / 2 - 0.08, cx + PIL_W / 2 + 0.08, fz - 0.06, WALL_FRONT, y(SHAFT_TOP), y(SHAFT_TOP + CAP_H), PALE);
    for (int v : {-1, 1}) column_ts::lathe(q, cx + v * (PIL_W / 2 + 0.02), fz - 0.04, {{0.05, y(SHAFT_TOP + 0.06)}, {0.05, y(SHAFT_TOP + CAP_H - 0.04)}}, 8, DARK);
  }
  const double eo = fz - 0.04;
  block(q, -1.62, 1.62, eo, BACK_Z, y(ENT_Y), y(ENT_Y + ARCH_H), PALE);
  block(q, -1.62, 1.62, eo + 0.03, BACK_Z, y(ENT_Y + ARCH_H), y(ENT_Y + ARCH_H + FRIEZE_H), shade(STONE, 1.0));
  block(q, -1.62 - CORN_OUT, 1.62 + CORN_OUT, eo - CORN_OUT, BACK_Z, y(ENT_Y + ARCH_H + FRIEZE_H), y(ENT_Y + ARCH_H + FRIEZE_H + CORN_H), PALE);
  block(q, -1.62 - CORN_OUT - 0.04, 1.62 + CORN_OUT + 0.04, eo - CORN_OUT - 0.05, BACK_Z, y(ENT_Y + ARCH_H + FRIEZE_H + CORN_H), y(ENT_Y + ARCH_H + FRIEZE_H + CORN_H + 0.07), shade(PALE, 0.96));
  const double ay = ENT_Y + ARCH_H;
  block(q, -0.22, 0.22, eo - 0.02, eo + 0.05, y(ay + 0.03), y(ay + FRIEZE_H + 0.12), shade(PALE, 1.04));
  block(q, -0.14, 0.14, eo - 0.045, eo - 0.02, y(ay + 0.08), y(ay + FRIEZE_H + 0.07), shade(DARK, 0.85));
  for (int s : {-1, 1}) beam(q, {s * 0.28, y(ay + 0.12), eo - 0.03}, {s * 0.6, y(ay + 0.24), eo - 0.03}, 0.03, PALE);
  const double gz = WALL_FRONT + 0.06;
  block(q, -A, A, gz - 0.02, gz + 0.02, y(GRILLE_H - 0.04), y(GRILLE_H), IRON);
  block(q, -A, A, gz - 0.02, gz + 0.02, y(0.14), y(0.2), IRON);
  for (double x = -A + BAR_PITCH / 2; x < A; x += BAR_PITCH) block(q, x - 0.01, x + 0.01, gz - 0.01, gz + 0.01, y(0.14), y(GRILLE_H), IRON);
  const double bz = NICHE_BACK, br = 0.6;
  const int sides = 16;
  for (int i = 0; i < sides; i++) {
    const double a0 = PI + (double(i) / sides) * PI, a1 = PI + (double(i + 1) / sides) * PI;
    const double p0[2] = {jsCos(a0) * br, bz + jsSin(a0) * br}, p1[2] = {jsCos(a1) * br, bz + jsSin(a1) * br};
    beam(q, {p0[0], y(0.5), p0[1]}, {p1[0], y(0.5), p1[1]}, 0.07, shade(STONE, 1.03));
    beam(q, {p0[0] * 0.98, y(0.25), p0[1]}, {p1[0] * 0.98, y(0.25), p1[1]}, 0.1, shade(STONE, 0.95));
  }
  block(q, -br + 0.07, br - 0.07, bz - br + 0.07, bz, y(0.12), y(0.42), WATER);
  column_ts::lathe(q, 0, -0.02, {{0.08, y(0.3)}, {0.1, y(0.7)}, {0.09, y(1.05)}, {0.16, y(1.25)}, {0.3, y(1.5)}, {TAZZA_R * 0.95, y(1.75)}, {TAZZA_R, y(TAZZA_Y - 0.06)}, {TAZZA_R * 0.9, y(TAZZA_Y)}}, 18, shade(STONE, 1.04));
  beam(q, {0.03, y(TAZZA_Y + 0.45), -0.12}, {0.1, y(TAZZA_Y), -0.14}, 0.012, FALL);
  for (int i = 0; i < 8; i++) {
    const double a = PI + 0.3 + (double(i) / 7) * (PI - 0.6);
    beam(q, {jsCos(a) * TAZZA_R, y(TAZZA_Y - 0.08), -0.02 + jsSin(a) * TAZZA_R}, {jsCos(a) * (TAZZA_R + 0.04), y(0.6), -0.02 + jsSin(a) * (TAZZA_R + 0.06)}, 0.01, FALL);
  }
}
}  // namespace
inline void fontaineJoyeuse(MeshBuilder& out, const Fit& fit) { using namespace fontaine_joyeuse_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-labyrinthe.ts
namespace fontaine_labyrinthe_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double R = 10.8;
constexpr double RINGS[5][4] = {{10.2, 0, 200, 0}, {8.3, 0.5, 20, 50}, {6.5, 1.0, 200, 55}, {4.8, 1.5, 20, 60}, {3.2, 2.0, 200, 70}};
constexpr double WALL_T = 0.55, WALL_H = 0.55, FLOOR_H = 0.1;
inline Ring arc(double cx, double cz, double r, double a0, double a1, int n) {  // fontaine-labyrinthe.ts:30
  Ring pts;
  for (int i = 0; i <= n; i++) {
    const double a = a0 + ((a1 - a0) * i) / n;
    pts.push_back({cx + jsSin(a) * r, cz + jsCos(a) * r});
  }
  return pts;
}
inline void draw(MeshBuilder& q) {  // fontaine-labyrinthe.ts:38
  const Rgb GRANITE = hex("#8e9193"), COBBLE = hex("#a39b8c");
  Ring disc = arc(0, 0, RINGS[0][0] - 0.1, 0, PI * 2, 40);
  disc.pop_back();
  capPolygonWithHoles(q, {ccw(disc)}, G + FLOOR_H, COBBLE, FIXED);
  for (int k = 0; k < 5; k++) {
    const double r = RINGS[k][0], oz = RINGS[k][1], gapDeg = RINGS[k][2], gapW = RINGS[k][3];
    const Rgb c = shade(GRANITE, 1 - 0.03 * k);
    auto rad = [](double d) { return (d * PI) / 180; };
    const double a0 = rad(gapDeg + gapW / 2);
    const double a1 = rad(gapDeg - gapW / 2) + PI * 2;
    const double sweep = gapW == 0 ? PI * 2 : a1 - a0;
    const int n = int(jsMax(8.0, jsRound(sweep * 6)));
    const Ring outer = arc(0, oz, r, a0, a0 + sweep, n);
    const Ring inner = arc(0, oz, r - WALL_T, a0, a0 + sweep, n);
    if (gapW == 0) {
      Ring o = outer; o.pop_back();
      Ring i = inner; i.pop_back();
      walls(q, o, G, G + WALL_H, c);
      walls(q, Ring(i.rbegin(), i.rend()), G, G + WALL_H, c);
      Ring ci = ccw(i);
      const Rgb lid = shade(c, 1.06);
      capPolygonWithHoles(q, {ccw(o), Ring(ci.rbegin(), ci.rend())}, G + WALL_H, lid, FIXED);
    } else {
      Ring plan = outer;
      for (auto it = inner.rbegin(); it != inner.rend(); ++it) plan.push_back(*it);
      const Rgb lid = shade(c, 1.06);
      walls(q, plan, G, G + WALL_H, c, &lid);
    }
  }
}
}  // namespace
inline void fontaineLabyrinthe(MeshBuilder& out, const Fit& fit) { using namespace fontaine_labyrinthe_ts; fitted(out, fit, R, R, draw); }

// ---- fontaine-lions-jardin-plantes.ts
namespace fontaine_lions_jardin_plantes_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.2, HZ = 2.6;
constexpr double W = 8.3, H = 3.0, T = 2.2, RA = 1.85, SPRING = 0.75, RING = 0.5, PLINTH = 0.5, CORN_H = 0.3, CORN_OUT = 0.14, BASIN_R = 2.3, COURSE = 0.55;
constexpr double LION_PAD[2] = {1.45, 0.9};
constexpr double LION_X = W / 2 - 0.95;
inline void quadN(MeshBuilder& q, const std::array<V3, 4>& p, const V3& n, const Rgb& c) {  // fontaine-lions-jardin-plantes.ts:50
  const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
  const double vx = p[3][0] - p[0][0], vy = p[3][1] - p[0][1], vz = p[3][2] - p[0][2];
  const double d = (uy * vz - uz * vy) * n[0] + (uz * vx - ux * vz) * n[1] + (ux * vy - uy * vx) * n[2];
  if (d >= 0) q.quad(p, n, UVQ, c, FIXED);
  else q.quad({{p[3], p[2], p[1], p[0]}}, n, UVQ, c, FIXED);
}
inline void draw(MeshBuilder& q) {  // fontaine-lions-jardin-plantes.ts:56
  const Rgb STONE = hex("#cdc6b2"), MOSS = hex("#9d9c86"), JOINT = hex("#9a9482"), BRICK = hex("#7d5c3e"), WATER = hex("#6f8f94"), DARK = hex("#3a3a36");
  const double y0 = G;
  const double yt = y0 + H;
  const double cy = y0 + SPRING;
  auto top = [&](double x) { return cy + std::sqrt(jsMax(0.0, RA * RA - x * x)); };
  block(q, -W / 2, -RA, 0, T, y0, yt, STONE);
  block(q, RA, W / 2, 0, T, y0, yt, STONE);
  const int N = 24;
  for (int i = 0; i < N; i++) {
    const double xa = -RA + (2 * RA * i) / N;
    const double xb = -RA + (2 * RA * (i + 1)) / N;
    block(q, xa, xb, 0, T, top((xa + xb) / 2), yt, STONE);
  }
  block(q, -W / 2 - 0.04, -RA, -0.05, T, y0, y0 + PLINTH, MOSS);
  block(q, RA, W / 2 + 0.04, -0.05, T, y0, y0 + PLINTH, MOSS);
  const double jr = RA + RING + 0.02;
  for (double y = y0 + PLINTH + COURSE; y < yt - 0.1; y += COURSE) {
    block(q, -W / 2, -jr, -0.012, 0, y, y + 0.02, JOINT);
    block(q, jr, W / 2, -0.012, 0, y, y + 0.02, JOINT);
    if (y > cy + RA + RING + 0.05) block(q, -jr, jr, -0.012, 0, y, y + 0.02, JOINT);
  }
  const int M = 22;
  for (int i = 0; i < M; i++) {
    const double a0 = (double(i) / M) * PI;
    const double a1 = (double(i + 1) / M) * PI;
    auto P = [&](double r, double a) -> V3 { return {jsCos(a) * r, cy + jsSin(a) * r, -0.07}; };
    quadN(q, {{P(RA, a0), P(RA + RING, a0), P(RA + RING, a1), P(RA, a1)}}, {0, 0, -1}, i % 2 ? shade(STONE, 1.05) : shade(STONE, 0.95));
  }
  block(q, -W / 2 - CORN_OUT, W / 2 + CORN_OUT, -CORN_OUT, T + 0.1, yt, yt + CORN_H, shade(STONE, 1.04));
  block(q, -W / 2 - CORN_OUT * 0.6, W / 2 + CORN_OUT * 0.6, -CORN_OUT * 0.6, T + 0.1, yt - 0.12, yt, shade(STONE, 0.97));
  const int K = 14;
  for (int i = 0; i < K; i++) {
    const double a0 = (double(i) / K) * PI;
    const double a1 = (double(i + 1) / K) * PI;
    const double am = (a0 + a1) / 2;
    const Rgb c = i % 2 ? shade(BRICK, 1.06) : BRICK;
    auto P = [&](double a, double y) -> V3 { return {jsCos(a) * RA, y, jsSin(a) * RA}; };
    quadN(q, {{P(a0, y0 + 0.3), P(a1, y0 + 0.3), P(a1, cy), P(a0, cy)}}, {-jsCos(am), 0, -jsSin(am)}, c);
    for (int j = 0; j < 6; j++) {
      const double f0 = (double(j) / 6) * (PI / 2);
      const double f1 = (double(j + 1) / 6) * (PI / 2);
      auto D = [&](double f, double a) -> V3 { return {RA * jsCos(f) * jsCos(a), cy + RA * jsCos(f) * jsSin(a), RA * jsSin(f)}; };
      const V3 dm = D((f0 + f1) / 2, am);
      quadN(q, {{D(f0, a0), D(f0, a1), D(f1, a1), D(f1, a0)}}, {-(dm[0]), -(dm[1] - cy), -dm[2]}, shade(BRICK, 0.92 + 0.1 * ((i + j) % 2)));
    }
  }
  const double dado = y0 + 0.9;
  for (int i = 0; i < K; i++) {
    const double a0 = (double(i) / K) * PI;
    const double a1 = (double(i + 1) / K) * PI;
    const double am = (a0 + a1) / 2;
    const double r = RA - 0.04;
    auto P = [&](double a, double y) -> V3 { return {jsCos(a) * r, y, jsSin(a) * r}; };
    quadN(q, {{P(a0, y0 + 0.3), P(a1, y0 + 0.3), P(a1, dado), P(a0, dado)}}, {-jsCos(am), 0, -jsSin(am)}, MOSS);
  }
  block(q, -0.27, 0.27, RA - 0.2, RA - 0.04, y0 + 0.35, dado + 0.35, shade(STONE, 0.95));
  block(q, -0.1, 0.1, RA - 0.24, RA - 0.2, dado + 0.0, dado + 0.2, DARK);
  block(q, -0.03, 0.03, RA - 0.24, RA - 0.2, y0 + 0.45, dado, WATER);
  { RoundBasinO o; o.rim = 0.42; o.depth = G + 0.4; o.lip = 0.08; o.stone = shade(STONE, 0.93); o.water = WATER; o.sides = 36; roundBasin(q, 0, 0, 0, BASIN_R, o); }
  for (int s : {-1, 1}) block(q, s * LION_X - LION_PAD[0] / 2, s * LION_X + LION_PAD[0] / 2, T / 2 - 0.1 - LION_PAD[1] / 2, T / 2 - 0.1 + LION_PAD[1] / 2, yt + CORN_H, yt + CORN_H + 0.2, shade(STONE, 0.9));
}
}  // namespace
inline void fontaineLionsJardinPlantes(MeshBuilder& out, const Fit& fit) { using namespace fontaine_lions_jardin_plantes_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-moliere.ts
namespace fontaine_moliere_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 4.2, HZ = 4.5;
constexpr double WALL_Z = 2.9, NICHE_W = 1.5, NICHE_Y = 5.2, SPRING = 7.0, CROWN = 8.4;
constexpr double COL_X[2] = {1.65, 2.45};
constexpr double COL_Z = WALL_Z - 0.45, COL_R = 0.33, DRUM_Y = 1.25, CAP_Y = 9.2, ENT_H = 1.0, PED_X = 1.35, PLATFORM = 2.2, WING = 1.25;
inline void draw(MeshBuilder& q) {  // fontaine-moliere.ts:37
  const Rgb STONE = hex("#c9bfa5"), PALE = hex("#d6cdb6"), DARK = hex("#b0a58c"), WATER = hex("#6d93a0"), FALL = hex("#c4d8dc"), LION = hex("#9a8f78");
  const double fx = COL_X[1] + COL_R + WING;
  block(q, -fx - 0.7, fx + 0.7, -4.5, WALL_Z - 0.2, 0, 0.3, shade(STONE, 0.95));
  block(q, -fx - 0.2, fx + 0.2, -3.9, WALL_Z - 0.2, 0.3, 0.75, shade(STONE, 0.98));
  block(q, -fx, fx, -3.5, WALL_Z - 0.2, 0.75, 1.15, STONE);
  block(q, -fx + 0.35, fx - 0.35, -3.2, -1.95, 1.1, 1.13, WATER);
  block(q, -fx - 0.05, fx + 0.05, -3.55, -3.4, 1.15, 1.3, PALE);
  block(q, -fx + 0.2, fx - 0.2, -1.9, WALL_Z - 0.2, 1.15, PLATFORM, STONE);
  block(q, -fx + 0.1, fx - 0.1, -2.0, WALL_Z - 0.2, PLATFORM - 0.14, PLATFORM, PALE);
  for (int sx : {-1, 1}) {
    const double x = sx * 1.75;
    prism(q, x, -1.96, 1.4, 1.75, 0.2, 7, LION, FIXED, 0.2, true);
    spout(q, {x, 1.45, -2.1}, {x, 1.12, -2.9}, 0.12, 0.05, FALL);
  }
  block(q, -PED_X - 0.2, PED_X + 0.2, -0.3, WALL_Z - 0.2, PLATFORM, PLATFORM + 0.4, DARK);
  block(q, -PED_X, PED_X, -0.1, WALL_Z - 0.2, PLATFORM + 0.4, NICHE_Y - 0.35, STONE);
  block(q, -PED_X - 0.25, PED_X + 0.25, -0.35, WALL_Z - 0.2, NICHE_Y - 0.35, NICHE_Y, DARK);
  { PlaqueO p; p.x = 0; p.z = -0.1; p.y0 = PLATFORM + 0.85; p.w = 1.45; p.h = 1.55; p.panel = PALE; p.frame = DARK; p.fw = 0.1; p.letters = shade(STONE, 0.6); p.lines = {0.1, 0.7, 0.9, 0.9, 0.9, 0.7, 0.4}; plaque(q, p); }
  const double top = CAP_Y + ENT_H;
  block(q, -fx, fx, WALL_Z, WALL_Z + 0.9, PLATFORM, top + 0.4, STONE);
  block(q, -NICHE_W - 0.35, NICHE_W + 0.35, WALL_Z - 0.12, WALL_Z, NICHE_Y, SPRING, PALE);
  block(q, -NICHE_W, NICHE_W, WALL_Z - 0.02, WALL_Z + 0.02, NICHE_Y, SPRING, shade(STONE, 0.7));
  const double cy = SPRING, rr = NICHE_W;
  for (int i = 0; i <= 12; i++) {
    const double a = (double(i) / 12) * PI;
    const double x = jsCos(a) * rr;
    const double y = cy + jsSin(a) * (CROWN - SPRING);
    prism(q, x, WALL_Z - 0.03, y - 0.08, y + 0.08, 0.07, 4, shade(PALE, 0.9), FIXED, 0.07, true);
  }
  for (int i = 0; i <= 18; i++) {
    const double a = (double(i) / 18) * PI;
    const double x = jsCos(a) * (rr + 0.2), y = cy + jsSin(a) * (CROWN - SPRING + 0.2);
    block(q, x - 0.11, x + 0.11, WALL_Z - 0.2, WALL_Z - 0.02, y - 0.11, y + 0.11, PALE);
  }
  for (int sx : {-1, 1}) for (double cx : COL_X) {
    const double x = sx * cx;
    block(q, x - COL_R - 0.1, x + COL_R + 0.1, COL_Z - COL_R - 0.1, COL_Z + COL_R + 0.1, NICHE_Y - 0.35, NICHE_Y + DRUM_Y, shade(STONE, 0.93));
    block(q, x - COL_R - 0.16, x + COL_R + 0.16, COL_Z - COL_R - 0.16, COL_Z + COL_R + 0.16, NICHE_Y + DRUM_Y, NICHE_Y + DRUM_Y + 0.12, DARK);
    column(q, x, COL_Z, NICHE_Y + DRUM_Y + 0.12, CAP_Y - 0.5, COL_R, PALE);
    block(q, x - COL_R - 0.12, x + COL_R + 0.12, COL_Z - COL_R - 0.12, COL_Z + COL_R + 0.12, CAP_Y - 0.5, CAP_Y, shade(PALE, 1.05));
  }
  const double w = COL_X[1] + COL_R + 0.2;
  block(q, -w, w, COL_Z - 0.55, WALL_Z + 0.3, CAP_Y, CAP_Y + ENT_H * 0.7, shade(STONE, 1.02));
  block(q, -w - 0.2, w + 0.2, COL_Z - 0.7, WALL_Z + 0.45, CAP_Y + ENT_H * 0.7, top, PALE);
  { PlaqueO p; p.x = 0; p.z = COL_Z - 0.55; p.y0 = CAP_Y + 0.12; p.w = 1.5; p.h = 0.5; p.panel = shade(PALE, 1.04); p.frame = DARK; p.fw = 0.05; p.letters = shade(STONE, 0.6); p.lines = {0.9}; plaque(q, p); }
  const double pr = w - 0.15;
  for (int i = 0; i < 24; i++) {
    const double a0 = (double(i) / 24) * PI, a1 = (double(i + 1) / 24) * PI;
    const double x0 = jsCos(a0) * pr, x1 = jsCos(a1) * pr;
    const double y0 = top + jsSin(a0) * 1.65, y1 = top + jsSin(a1) * 1.65;
    block(q, jsMin(x0, x1), jsMax(x0, x1), WALL_Z - 0.05, WALL_Z + 0.15, top, jsMax(y0, y1) - 0.12, shade(STONE, 0.94));
    block(q, jsMin(x0, x1) - 0.05, jsMax(x0, x1) + 0.05, WALL_Z - 0.3, WALL_Z + 0.25, jsMin(y0, y1) - 0.12, jsMax(y0, y1) + 0.1, PALE);
  }
  block(q, -0.25, 0.25, WALL_Z - 0.12, WALL_Z - 0.05, top + 0.4, top + 1.1, shade(DARK, 0.95));
  for (int sx : {-1, 1}) block(q, sx * 0.55 - 0.3, sx * 0.55 + 0.3, WALL_Z - 0.1, WALL_Z - 0.05, top + 0.3, top + 0.7, shade(DARK, 0.97));
}
}  // namespace
inline void fontaineMoliere(MeshBuilder& out, const Fit& fit) { using namespace fontaine_moliere_ts; fitted(out, fit, HX, HZ, draw); }

// ---- fontaine-octave-greard.ts
namespace fontaine_octave_greard_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 2.6, HZ = 1.15;
constexpr double BASE_HW = 2.45, BASE_HD = 0.95, BASE_H = 1.0, STEP_H = 0.3, STEP_OUT = 0.12;
constexpr double PIER_IN = 0.72, PIER_OUT = 1.3, PIER_FOOT = 1.75, PIER_D = 0.5, BATTER_TOP = 2.35, PIER_TOP = 3.9, SPRING = 2.95, ARCH_D = 0.4;
constexpr double WALL_Y1 = 2.4, WALL_Z0 = -0.15, WALL_Z1 = 0.25, BUST_PLINTH_Y1 = 2.75, PED_TOP = 4.85;
constexpr int SLICES = 28;
using Q4 = std::array<V3, 4>;
inline void solid(MeshBuilder& q, const Q4& b, const Q4& t, const Rgb& c) {  // fontaine-octave-greard.ts:42
  V3 all[8];
  for (int i = 0; i < 4; i++) { all[i] = b[i]; all[4 + i] = t[i]; }
  V3 cen = {0, 0, 0};
  for (int i = 0; i < 8; i++) cen = {cen[0] + all[i][0] / 8, cen[1] + all[i][1] / 8, cen[2] + all[i][2] / 8};
  auto face = [&](const Q4& p) {
    const V3 u = {p[1][0] - p[0][0], p[1][1] - p[0][1], p[1][2] - p[0][2]}, v = {p[2][0] - p[0][0], p[2][1] - p[0][1], p[2][2] - p[0][2]};
    V3 n = {u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
    n = {n[0] / l, n[1] / l, n[2] / l};
    V3 m = {0, 0, 0};
    for (int i = 0; i < 4; i++) m = {m[0] + p[i][0] / 4, m[1] + p[i][1] / 4, m[2] + p[i][2] / 4};
    if ((m[0] - cen[0]) * n[0] + (m[1] - cen[1]) * n[1] + (m[2] - cen[2]) * n[2] < 0) n = {-n[0], -n[1], -n[2]};
    q.quad({{p[0], p[1], p[2], p[3]}}, {n[0], n[1], n[2]}, UVQ, c, FIXED);
  };
  face(b);
  face(t);
  for (int i = 0; i < 4; i++) { const int j = (i + 1) % 4; face({{b[i], b[j], t[j], t[i]}}); }
}
inline void profileSlab(MeshBuilder& q, double x0, double x1, double z0, double z1, const std::function<double(double)>& lo, const std::function<double(double)>& hi, const Rgb& c, const Rgb& soffit) {  // :65
  for (int i = 0; i < SLICES; i++) {
    const double xa = x0 + ((x1 - x0) * i) / SLICES, xb = x0 + ((x1 - x0) * (i + 1)) / SLICES;
    const double la = lo(xa), lb = lo(xb), ha = hi(xa), hb = hi(xb);
    q.quad({{{xa, la, z0}, {xb, lb, z0}, {xb, hb, z0}, {xa, ha, z0}}}, {0, 0, -1}, UVQ, c, FIXED);
    q.quad({{{xb, lb, z1}, {xa, la, z1}, {xa, ha, z1}, {xb, hb, z1}}}, {0, 0, 1}, UVQ, c, FIXED);
    const double sl = jsAtan2(hb - ha, xb - xa);
    q.quad({{{xa, ha, z0}, {xb, hb, z0}, {xb, hb, z1}, {xa, ha, z1}}}, {-jsSin(sl), jsCos(sl), 0}, UVQ, shade(c, 1.05), FIXED);
    if (lb > la + 1e-4 || la > lb + 1e-4 || lo(xa) > 0) {
      const double sb = jsAtan2(lb - la, xb - xa);
      q.quad({{{xb, lb, z0}, {xa, la, z0}, {xa, la, z1}, {xb, lb, z1}}}, {jsSin(sb), -jsCos(sb), 0}, UVQ, soffit, FIXED);
    }
  }
}
inline void draw(MeshBuilder& q) {  // fontaine-octave-greard.ts:81
  const Rgb STONE = hex("#bfb9a8"), MOSS = hex("#8e957a");
  auto y = [](double v) { return G + v; };
  block(q, -BASE_HW - STEP_OUT, BASE_HW + STEP_OUT, -BASE_HD - STEP_OUT, BASE_HD + STEP_OUT, y(0), y(STEP_H), shade(STONE, 0.86));
  block(q, -BASE_HW, BASE_HW, -BASE_HD, BASE_HD, y(STEP_H), y(BASE_H - 0.1), shade(STONE, 0.94));
  block(q, -BASE_HW - 0.06, BASE_HW + 0.06, -BASE_HD - 0.06, BASE_HD + 0.06, y(BASE_H - 0.1), y(BASE_H), STONE);
  { PlaqueO p; p.x = 0; p.z = -BASE_HD - 0.001; p.y0 = y(STEP_H + 0.12); p.w = 3.4; p.h = 0.32; p.panel = shade(STONE, 0.9); p.letters = shade(STONE, 0.55); p.lines = {0.9}; plaque(q, p); }
  for (int sx : {-1, 1}) block(q, sx * 1.95, sx * 2.4, -0.8, 0.8, y(BASE_H), y(BASE_H + 0.42), shade(MOSS, 0.95));
  for (int s : {-1, 1}) {
    auto P = [&](double x, double yy, double z) -> V3 { return {s * x, y(yy), z}; };
    solid(q, {{P(PIER_IN, BASE_H, -PIER_D), P(PIER_FOOT, BASE_H, -PIER_D), P(PIER_FOOT, BASE_H, PIER_D), P(PIER_IN, BASE_H, PIER_D)}},
      {{P(PIER_IN, BATTER_TOP, -PIER_D), P(PIER_OUT, BATTER_TOP, -PIER_D), P(PIER_OUT, BATTER_TOP, PIER_D), P(PIER_IN, BATTER_TOP, PIER_D)}}, STONE);
    block(q, s > 0 ? PIER_IN : -PIER_OUT, s > 0 ? PIER_OUT : -PIER_IN, -PIER_D, PIER_D, y(BATTER_TOP), y(PIER_TOP - 0.2), STONE);
    const double px = s * (PIER_IN + PIER_OUT) / 2;
    block(q, px - 0.14, px + 0.14, -PIER_D - 0.025, -PIER_D, y(1.7), y(3.4), shade(STONE, 0.88));
    block(q, s > 0 ? PIER_IN - 0.08 : -PIER_OUT - 0.1, s > 0 ? PIER_OUT + 0.1 : -PIER_IN + 0.08, -PIER_D - 0.1, PIER_D + 0.1, y(PIER_TOP - 0.2), y(PIER_TOP), shade(STONE, 1.06));
    column_ts::lathe(q, s * 1.0, 0, {{0.15, y(PIER_TOP)}, {0.2, y(PIER_TOP + 0.08)}, {0.27, y(PIER_TOP + 0.26)}, {0.2, y(PIER_TOP + 0.45)}, {0.1, y(PIER_TOP + 0.5)}}, 10, shade(MOSS, 1.0));
  }
  const double r = PIER_IN;
  auto lo = [&](double x) { return y(SPRING + std::sqrt(jsMax(0.0, r * r - x * x))); };
  profileSlab(q, -PIER_IN, PIER_IN, -ARCH_D, ARCH_D, lo, [&](double) { return y(PIER_TOP - 0.2); }, shade(STONE, 0.97), shade(STONE, 0.72));
  auto crown = [&](double x) { return y(PED_TOP - 0.25 * (x * x) / (0.7 * 0.7)); };
  profileSlab(q, -0.7, 0.7, -0.3, 0.3, [&](double) { return y(PIER_TOP - 0.2); }, crown, shade(STONE, 1.02), shade(STONE, 0.8));
  { PlaqueO p; p.x = 0; p.z = -0.3 - 0.001; p.y0 = y(4.2); p.w = 0.9; p.h = 0.34; p.panel = shade(STONE, 1.05); p.letters = shade(STONE, 0.5); p.lines = {0.9}; plaque(q, p); }
  block(q, -0.14, 0.14, -0.38, -0.3, y(3.74), y(3.96), shade(STONE, 0.9));
  block(q, -PIER_IN, PIER_IN, WALL_Z0, WALL_Z1, y(BASE_H), y(WALL_Y1), STONE);
  block(q, -PIER_IN, PIER_IN, WALL_Z0 - 0.12, WALL_Z1, y(WALL_Y1 - 0.12), y(WALL_Y1), shade(STONE, 1.06));
  block(q, -0.6, 0.6, WALL_Z0 - 0.02, WALL_Z0, y(1.12), y(2.2), shade(STONE, 1.03));
  block(q, -0.2, 0.2, -0.25, 0.15, y(WALL_Y1), y(BUST_PLINTH_Y1), shade(STONE, 0.95));
  const double zr = WALL_Z0 - 0.02;
  block(q, -0.5, -0.1, zr - 0.07, zr, y(1.15), y(1.5), shade(STONE, 0.97));
  block(q, -0.43, -0.2, zr - 0.09, zr, y(1.5), y(1.88), shade(STONE, 1.0));
  prism(q, -0.33, zr - 0.05, y(1.9), y(2.04), 0.075, 8, shade(STONE, 1.02), 0, 0.075, true);
  block(q, 0.18, 0.4, zr - 0.07, zr, y(1.2), y(1.45), shade(STONE, 0.97));
  block(q, 0.22, 0.38, zr - 0.08, zr, y(1.45), y(1.8), shade(STONE, 1.0));
  prism(q, 0.3, zr - 0.05, y(1.8), y(1.93), 0.06, 8, shade(STONE, 1.02), 0, 0.06, true);
  block(q, 0.04, 0.14, zr - 0.04, zr, y(1.92), y(2.02), shade(STONE, 0.85));
  block(q, -BASE_HW, BASE_HW, -BASE_HD - 0.02, BASE_HD + 0.02, y(STEP_H), y(STEP_H + 0.06), shade(MOSS, 0.9));
}
}  // namespace
inline void fontaineOctaveGreard(MeshBuilder& out, const Fit& fit) { using namespace fontaine_octave_greard_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
