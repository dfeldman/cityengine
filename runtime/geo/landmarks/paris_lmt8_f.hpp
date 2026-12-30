// landmarks/paris/monuments/minor/: memorial-vel-d-hiv (jardin + monument), monument-bancs-pyramide-noire, monument-barye, monument-bazar-charite,
// monument-campagne-tunisie.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "column.hpp"
#include "avatarkit/jsmath.hpp"

namespace geo {

// ---- memorial-vel-d-hiv.ts
namespace memorial_vel_d_hiv_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double GARDEN_HX = 9.8, GARDEN_HZ = 9.1, SPITZER_HX = 4.3, SPITZER_HZ = 6.0;
constexpr double ORG_X = -1.015, ORG_Z = -5.94;
constexpr double PLAN[5][2] = {{8.75, 1.88}, {7.66, -7.97}, {6.88, -15.0}, {-10.78, -13.75}, {-8.91, 3.12}};
constexpr double WALL_R = 15.3, WALL_HALF = 6.4, WALL_T = 0.4, WALL_H = 2.3;
constexpr int WALL_SEGS = 10;
constexpr double NAME_ROWS[2] = {0.45, 2.05}, NAME_PITCH = 0.1, BAND_R[3] = {6.4, 9.4, 12.4}, BAND_PHI = 0.55, BAND_W = 0.3;
constexpr double SCREEN_H = 1.9, GATE_AT = 0.5, GATE_W = 1.6, TRELLIS_H = 2.5, POST_PITCH = 2.0, BED_H = 0.25;
constexpr int PHOTOS = 20, STONES = 7;
inline double rnd(double i) { const double s = jsSin(i * 127.1 + 311.7) * 43758.5453; return s - std::floor(s); }
inline P2 sh(const P2& p) { return {p.x - ORG_X, p.z - ORG_Z}; }
inline void drawGarden(MeshBuilder& q) {  // memorial-vel-d-hiv.ts:32
  const Rgb LIME = hex("#d9cfba"), LIME_DARK = hex("#c4b9a1"), GRAVEL = hex("#cdbd9c"), BAND = hex("#8a8780");
  const Rgb STEEL = hex("#2b2d2e"), LEAF_A = hex("#5d7a45"), LEAF_B = hex("#7a9658"), LEAF_C = hex("#4a6a3a"), BEDC = hex("#6f5f4a");
  Ring raw;
  for (int i = 0; i < 5; i++) raw.push_back(sh({PLAN[i][0], PLAN[i][1]}));
  const Ring plan = ccw(raw);
  capPolygonWithHoles(q, {plan}, G + 0.03, GRAVEL, 0);
  walls(q, plan, G, G + 0.03, shade(GRAVEL, 0.85));
  for (int i = 0; i < int(plan.size()); i++) {
    const EdgeAt e = edgeAt(plan, i);
    boxAlong(q, e.mid.x - e.nx * 0.08, G + 0.07, e.mid.z - e.nz * 0.08, e.L / 2, 0.07, 0.08, e.heading, shade(LIME, 0.8));
  }
  const double cz = -WALL_R - ORG_Z, cx = -ORG_X;
  const double phi0 = avatarkit::jsAsin(WALL_HALF / WALL_R);
  for (int s = 0; s < WALL_SEGS; s++) {
    const double f = (s + 0.5) / WALL_SEGS;
    const double ph = -phi0 + 2 * phi0 * f;
    const double segL = (2 * phi0 * WALL_R) / WALL_SEGS;
    const double rm = WALL_R + WALL_T / 2;
    const double x = cx + rm * jsSin(ph), z = cz + rm * jsCos(ph);
    const double heading = jsAtan2(-jsSin(ph), -jsCos(ph));
    boxAlong(q, x, G + WALL_H / 2, z, segL / 2 + 0.01, WALL_H / 2, WALL_T / 2, heading, s % 2 ? LIME : shade(LIME, 0.97));
    boxAlong(q, x, G + WALL_H + 0.04, z, segL / 2 + 0.03, 0.04, WALL_T / 2 + 0.04, heading, LIME_DARK);
    const double rf = WALL_R - 0.012;
    const double xf = cx + rf * jsSin(ph), zf = cz + rf * jsCos(ph);
    int k = 0;
    for (double y = NAME_ROWS[0]; y < NAME_ROWS[1]; y += NAME_PITCH, k++) {
      const double len = segL * (0.8 - 0.1 * rnd(s * 41 + k));
      boxAlong(q, xf, G + y, zf, len / 2, 0.012, 0.012, heading, shade(LIME, 0.55));
    }
    const double pj = -phi0 + 2 * phi0 * (double(s) / WALL_SEGS);
    boxAlong(q, cx + rf * jsSin(pj), G + WALL_H / 2, cz + rf * jsCos(pj), 0.012, WALL_H / 2, 0.012, heading, shade(LIME, 0.7));
  }
  for (int s = 0; s < WALL_SEGS; s++) {
    const double ph = -phi0 + 2 * phi0 * ((s + 0.5) / WALL_SEGS);
    const double rf = WALL_R - 0.015;
    boxAlong(q, cx + rf * jsSin(ph), G + WALL_H - 0.15, cz + rf * jsCos(ph), (2 * phi0 * WALL_R) / WALL_SEGS * 0.4, 0.04, 0.012,
      jsAtan2(-jsSin(ph), -jsCos(ph)), shade(LIME, 0.45));
  }
  for (int bi = 0; bi < 3; bi++) {
    const double r = BAND_R[bi];
    const int n = 14;
    for (int i = 0; i < n; i++) {
      if (rnd(bi * 31 + i) < 0.18) continue;
      const double ph = -BAND_PHI + (2 * BAND_PHI * (i + 0.5)) / n;
      const double rr = WALL_R - r;
      boxAlong(q, cx + rr * jsSin(ph), G + 0.045, cz + rr * jsCos(ph), (BAND_PHI * rr) / n, 0.02, BAND_W / 2,
        jsAtan2(-jsSin(ph), -jsCos(ph)), shade(BAND, 0.9 + 0.2 * rnd(bi * 7 + i)));
    }
  }
  const P2 street[3] = {sh({PLAN[0][0], PLAN[0][1]}), sh({PLAN[1][0], PLAN[1][1]}), sh({PLAN[2][0], PLAN[2][1]})};
  for (int i = 0; i < 2; i++) {
    const P2 a = street[i], b = street[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    const double hd = jsAtan2(tz, -tx);
    const double gap[2] = {i == 1 ? L * GATE_AT - GATE_W / 2 : L + 1, i == 1 ? L * GATE_AT + GATE_W / 2 : L + 1};
    const double segs[2][2] = {{0, jsMin(gap[0], L)}, {jsMin(gap[1], L), L}};
    for (const auto& sg : segs) {
      const double t0 = sg[0], t1 = sg[1];
      if (t1 - t0 < 0.05) continue;
      const double m = (t0 + t1) / 2;
      boxAlong(q, a.x + tx * m, G + SCREEN_H / 2, a.z + tz * m, (t1 - t0) / 2, SCREEN_H / 2, 0.03, hd, STEEL);
    }
    if (i == 1) for (double t : gap) boxAlong(q, a.x + tx * t, G + SCREEN_H / 2 + 0.1, a.z + tz * t, 0.07, SCREEN_H / 2 + 0.1, 0.07, hd, shade(STEEL, 1.2));
  }
  const P2 tr[3] = {sh({PLAN[2][0], PLAN[2][1]}), sh({PLAN[3][0], PLAN[3][1]}), sh({PLAN[4][0], PLAN[4][1]})};
  int pc = 0;
  for (int i = 0; i < 2; i++) {
    const P2 a = tr[i], b = tr[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    const double nx = -tz, nz = tx;
    const double inward = ((-ORG_X - a.x) * nx + (-ORG_Z - a.z) * nz) > 0 ? 1 : -1;
    const double hd = jsAtan2(tz, -tx);
    boxAlong(q, a.x + tx * L / 2, G + BED_H / 2, a.z + tz * L / 2, L / 2, BED_H / 2, 0.35, hd, BEDC);
    boxAlong(q, a.x + tx * L / 2, G + TRELLIS_H, a.z + tz * L / 2, L / 2, 0.03, 0.04, hd, STEEL);
    boxAlong(q, a.x + tx * L / 2, G + TRELLIS_H * 0.55, a.z + tz * L / 2, L / 2, 0.015, 0.03, hd, STEEL);
    for (double t = 0; t <= L + 0.01; t += POST_PITCH) boxAlong(q, a.x + tx * t, G + TRELLIS_H / 2, a.z + tz * t, 0.04, TRELLIS_H / 2, 0.04, hd, STEEL);
    { int k = 0;
    for (double t = 0.5; t < L - 0.4; t += 0.75 + 0.5 * rnd(i * 9 + k), k++) {
      const double w = 0.7 + 0.5 * rnd(k + i * 17), hgt = 1.1 + 1.1 * rnd(k * 3 + i);
      const Rgb LEAVES[3] = {LEAF_A, LEAF_B, LEAF_C};
      const Rgb c = LEAVES[int(std::floor(rnd(k * 5 + i) * 3))];
      boxAlong(q, a.x + tx * t, G + BED_H + hgt / 2, a.z + tz * t, w / 2, hgt / 2, 0.22, hd, c);
      if (rnd(k * 11 + i) > 0.55) boxAlong(q, a.x + tx * t + 0.1, G + BED_H + hgt + 0.1, a.z + tz * t, w * 0.28, 0.14, 0.12, hd, Rgb{0.93, 0.94, 0.9});
    } }
    for (int k = 0; k < PHOTOS / 2 && pc < PHOTOS; k++, pc++) {
      const double t = 0.8 + (L - 1.6) * ((k + 0.5 * rnd(k)) / (PHOTOS / 2)), hy = 1.2 + 0.9 * rnd(k * 13 + i);
      const double tone = 0.62 + 0.3 * rnd(k * 19 + i);
      boxAlong(q, a.x + tx * t - nx * inward * 0.2, G + hy, a.z + tz * t - nz * inward * 0.2, 0.15, 0.2, 0.012, hd, Rgb{tone, tone * 0.97, tone * 0.9});
    }
  }
  for (int i = 0; i < STONES; i++) {
    const double x = -7.6 - ORG_X + 0.12 * (rnd(i) - 0.5), z = -3.0 - 1.45 * i - ORG_Z;
    const double w = 0.5 + 0.2 * rnd(i + 3), h = 0.32 + 0.22 * rnd(i + 9);
    boxAlong(q, x, G + h / 2, z, w / 2, h / 2, w / 2 * 0.9, 0.3 * (rnd(i + 5) - 0.5), shade(LIME, 1.04 - 0.06 * rnd(i + 2)));
  }
  static const double scat[6][3] = {{1.0, -9.5, 0.26}, {3.5, -11.0, 0.2}, {-2.0, -12.2, 0.24}, {-5.0, -9.0, 0.18}, {4.5, -5.0, 0.22}, {-3.0, -6.0, 0.2}};
  for (int i = 0; i < 6; i++) {
    const double x = scat[i][0], z = scat[i][1], r = scat[i][2];
    boxAlong(q, x - ORG_X, G + r * 0.55, z - ORG_Z, r, r * 0.55, r * 0.8, rnd(i) * 3, shade(LIME, 0.95));
  }
}
struct Step { double hx, z0, z1, h; };
constexpr Step STEP_A = {4.2, -6.0, -4.9, 0.15}, STEP_B = {3.7, -4.9, -3.9, 0.15};
struct Walk { double hx0, hx1, z0, z1, h; };
constexpr Walk WALK = {2.7, 1.5, -3.9, -0.9, 0.14};
constexpr double PED_HX = 1.15, PED_HZ = 0.55, PED_H = 1.15;
constexpr double BOWL_HX = 2.15, BOWL_HZ = 0.8, BOWL_T = 0.17, BOWL_WING = 0.95, BOWL_MID = 0.4;
inline void drawSpitzer(MeshBuilder& q) {  // :140
  const Rgb GRANITE = hex("#9b8d84"), RED = hex("#7b5f55"), SLAB = hex("#b0a38d");
  auto y = [](double v) { return G + v; };
  double h = 0;
  block(q, -STEP_A.hx, STEP_A.hx, STEP_A.z0, STEP_A.z1, y(h), y(h + STEP_A.h), shade(GRANITE, 0.94)); h += STEP_A.h;
  block(q, -STEP_B.hx, STEP_B.hx, STEP_B.z0, STEP_B.z1, y(h - 0.0), y(h + STEP_B.h), GRANITE); h += STEP_B.h;
  { const Rgb lid = shade(GRANITE, 1.08);
    walls(q, Ring{{-WALK.hx0, WALK.z0}, {WALK.hx0, WALK.z0}, {WALK.hx1, WALK.z1}, {-WALK.hx1, WALK.z1}}, y(h - 0.1), y(h + WALK.h), shade(GRANITE, 1.04), &lid); }
  h += WALK.h;
  for (double z = WALK.z0 + 0.6; z < WALK.z1 - 0.1; z += 0.6) {
    const double t = (z - WALK.z0) / (WALK.z1 - WALK.z0), hx = WALK.hx0 + (WALK.hx1 - WALK.hx0) * t;
    block(q, -hx, hx, z - 0.012, z + 0.012, y(h), y(h + 0.004), shade(GRANITE, 0.7));
  }
  block(q, -PED_HX, PED_HX, -PED_HZ, PED_HZ, y(h), y(h + PED_H), RED);
  { PlaqueO p; p.x = 0; p.z = -PED_HZ - 0.001; p.y0 = y(h + 0.28); p.w = 1.7; p.h = 0.72; p.panel = shade(RED, 1.1); p.letters = shade(RED, 0.5); p.lines = {0.8, 0.9, 0.7, 0.9, 0.6, 0.8}; plaque(q, p); }
  h += PED_H;
  block(q, -BOWL_HX, BOWL_HX, -BOWL_HZ, BOWL_HZ, y(h), y(h + BOWL_T), SLAB);
  block(q, -BOWL_HX - 0.05, BOWL_HX + 0.05, -BOWL_HZ - 0.06, -BOWL_HZ, y(h), y(h + BOWL_T), shade(SLAB, 0.9));
  const int n = 12;
  for (int i = 0; i < n; i++) {
    const double x0 = -BOWL_HX + (2 * BOWL_HX * i) / n, x1 = x0 + (2 * BOWL_HX) / n;
    const double xm = (x0 + x1) / 2, u = xm / BOWL_HX;
    const double hh = BOWL_MID + (BOWL_WING - BOWL_MID) * u * u;
    block(q, x0, x1, BOWL_HZ - 0.2, BOWL_HZ - 0.2 + 0.2, y(h + BOWL_T), y(h + BOWL_T + hh), shade(SLAB, 0.96 + 0.06 * std::fabs(u)));
  }
}
}  // namespace
inline void jardinMemorialVelDHiv(MeshBuilder& out, const Fit& fit) { using namespace memorial_vel_d_hiv_ts; fitted(out, fit, GARDEN_HX, GARDEN_HZ, drawGarden); }
inline void monumentVelDHiv(MeshBuilder& out, const Fit& fit) { using namespace memorial_vel_d_hiv_ts; fitted(out, fit, SPITZER_HX, SPITZER_HZ, drawSpitzer); }

// ---- monument-bancs-pyramide-noire.ts
namespace monument_bancs_pyramide_noire_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 9, HZ = 7;
constexpr int STEPS = 5;
constexpr double RISE = 0.27, TREAD = 0.55, BENCH_L = 6.5, BENCH_W = 0.5, BENCH_H = 0.42;
constexpr double BENCH_ROWS[2] = {-2.2, 1.6};
inline void draw(MeshBuilder& q) {  // :17
  const Rgb BLACK = hex("#2b2c2e"), SEAT = hex("#4a4540");
  for (int i = 0; i < STEPS; i++) {
    const double o = i * TREAD;
    block(q, -HX + o, HX - o, -HZ + o, HZ - o, G + i * RISE, G + (i + 1) * RISE, shade(BLACK, 1 + i * 0.05));
  }
  const double top = G + STEPS * RISE;
  for (double z : BENCH_ROWS) {
    block(q, -BENCH_L / 2, BENCH_L / 2, z - BENCH_W / 2, z + BENCH_W / 2, top + BENCH_H - 0.08, top + BENCH_H, SEAT);
    for (double x : {-BENCH_L / 2 + 0.3, BENCH_L / 2 - 0.3}) block(q, x - 0.1, x + 0.1, z - BENCH_W / 2 + 0.05, z + BENCH_W / 2 - 0.05, top, top + BENCH_H - 0.08, BLACK);
  }
}
}  // namespace
inline void monumentBancsPyramideNoire(MeshBuilder& out, const Fit& fit) { using namespace monument_bancs_pyramide_noire_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-barye.ts
namespace monument_barye_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.8, HZ = 2.9;
struct Box { double hx, hz, h; };
constexpr Box STEP1 = {3.7, 1.9, 0.2}, STEP2 = {3.5, 1.7, 0.3}, PLINTH = {1.35, 1.05, 0.55}, SHAFT = {1.05, 0.8, 3.3}, CORNICE = {1.3, 1.05, 0.3}, CAP = {1.15, 0.9, 0.2};
constexpr double MEDAL_Y = 2.9, MEDAL_R = 0.38, MEDAL_RIM = 0.07;
struct Area { double x0, x1, z0, z1, h; };
constexpr Area ROCK = {1.1, 3.3, -1.9, -0.35, 0.65}, LEDGE = {-3.4, -1.3, -1.8, -0.5, 0.2};
inline void draw(MeshBuilder& q) {  // :22
  const Rgb STONE = hex("#cfc8b6"), DARK = hex("#9b9484"), BRONZE = hex("#4a5a4a");
  auto b = [&](double hx, double hz, double y0, double y1, const Rgb& c, double cx = 0, double cz = 0) { block(q, cx - hx, cx + hx, cz - hz, cz + hz, G + y0, G + y1, c); };
  double y = 0;
  b(STEP1.hx, STEP1.hz, y, y + STEP1.h, shade(STONE, 0.88)); y += STEP1.h;
  b(STEP2.hx, STEP2.hz, y, y + STEP2.h, shade(STONE, 0.94)); y += STEP2.h;
  b(PLINTH.hx, PLINTH.hz, y, y + PLINTH.h, STONE); y += PLINTH.h;
  b(PLINTH.hx + 0.05, PLINTH.hz + 0.05, y - 0.08, y, shade(STONE, 0.9));
  const double yShaft = y;
  b(SHAFT.hx, SHAFT.hz, y, y + SHAFT.h, STONE); y += SHAFT.h;
  b(SHAFT.hx + 0.02, SHAFT.hz + 0.02, y - 0.35, y - 0.12, DARK);
  b(SHAFT.hx + 0.03, SHAFT.hz + 0.03, yShaft, yShaft + 0.15, shade(STONE, 0.9));
  b(CORNICE.hx, CORNICE.hz, y, y + CORNICE.h, shade(STONE, 1.03)); y += CORNICE.h;
  b(CAP.hx, CAP.hz, y, y + CAP.h, shade(STONE, 0.96)); y += CAP.h;
  const double zf = -SHAFT.hz;
  const int rows = 9;
  struct RDC { double r, d; Rgb c; };
  const RDC rdc[2] = {{MEDAL_R + MEDAL_RIM, 0.04, shade(STONE, 0.85)}, {MEDAL_R, 0.08, BRONZE}};
  for (const auto& e : rdc) {
    const double r = e.r, d = e.d;
    for (int i = 0; i < rows; i++) {
      const double t0 = -1 + (2.0 * i) / rows, t1 = -1 + (2.0 * (i + 1)) / rows, tm = (t0 + t1) / 2;
      const double w = r * std::sqrt(jsMax(0.0, 1 - tm * tm));
      block(q, -w, w, zf - d, zf, G + yShaft + MEDAL_Y + r * t0, G + yShaft + MEDAL_Y + r * t1, e.c);
    }
  }
  { PlaqueO p; p.x = 0; p.z = zf; p.y0 = yShaft + 0.5; p.w = 0.9; p.h = 0.5; p.panel = shade(STONE, 1.04); p.letters = shade(STONE, 0.5); p.lines = {0.8, 0.5}; plaque(q, p); }
  const double rx = (ROCK.x0 + ROCK.x1) / 2, rz = (ROCK.z0 + ROCK.z1) / 2, rhx = (ROCK.x1 - ROCK.x0) / 2, rhz = (ROCK.z1 - ROCK.z0) / 2;
  const double y0 = STEP1.h + STEP2.h;
  b(rhx, rhz, y0, y0 + ROCK.h * 0.6, shade(STONE, 0.9), rx, rz);
  b(rhx - 0.2, rhz - 0.15, y0 + ROCK.h * 0.6, y0 + ROCK.h, shade(STONE, 0.84), rx + 0.05, rz);
  const double lx = (LEDGE.x0 + LEDGE.x1) / 2, lz = (LEDGE.z0 + LEDGE.z1) / 2;
  b((LEDGE.x1 - LEDGE.x0) / 2, (LEDGE.z1 - LEDGE.z0) / 2, y0, y0 + LEDGE.h, shade(STONE, 0.9), lx, lz);
}
}  // namespace
inline void monumentBarye(MeshBuilder& out, const Fit& fit) { using namespace monument_barye_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-bazar-charite.ts
namespace monument_bazar_charite_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 1.3, HZ = 1.2;
constexpr double STEP1_HW = 0.98, STEP1_HD = 0.88, STEP_H = 0.16, STEP2_HW = 0.8, STEP2_HD = 0.7, PL_HW = 0.6, PL_HD = 0.52, PL_H = 0.3, FOOT_R = 0.46, FOOT_H = 0.16;
constexpr double SHAFT_R = 0.36, SHAFT_H = 0.78, COLLAR_R = 0.5, COLLAR_H = 0.14, ABAC_HW = 0.62, ABAC_HD = 0.5, ABAC_H = 0.1, DIE_HW = 0.5, DIE_HD = 0.4, DIE_H = 0.62, GABLE_H = 0.5;
inline void draw(MeshBuilder& q) {  // :19
  const Rgb STONE = hex("#9e9a90"), GRANITE = hex("#4a4a4a"), PANEL = hex("#aaa699");
  auto y = [](double v) { return G + v; };
  double h = 0;
  block(q, -STEP1_HW, STEP1_HW, -STEP1_HD, STEP1_HD, y(h), y(h + STEP_H), GRANITE); h += STEP_H;
  block(q, -STEP2_HW, STEP2_HW, -STEP2_HD, STEP2_HD, y(h), y(h + STEP_H), shade(GRANITE, 1.08)); h += STEP_H;
  block(q, -PL_HW, PL_HW, -PL_HD, PL_HD, y(h), y(h + PL_H), shade(STONE, 0.95)); h += PL_H;
  prism(q, 0, 0, y(h), y(h + FOOT_H), FOOT_R, 16, shade(STONE, 0.92), FIXED, SHAFT_R * 1.04, true); h += FOOT_H;
  prism(q, 0, 0, y(h), y(h + SHAFT_H), SHAFT_R, 16, STONE, FIXED, SHAFT_R * 0.97, true); h += SHAFT_H;
  prism(q, 0, 0, y(h), y(h + COLLAR_H), SHAFT_R * 0.97, 16, shade(STONE, 1.05), FIXED, COLLAR_R, true); h += COLLAR_H;
  block(q, -ABAC_HW, ABAC_HW, -ABAC_HD, ABAC_HD, y(h), y(h + ABAC_H), shade(STONE, 0.9)); h += ABAC_H;
  block(q, -DIE_HW, DIE_HW, -DIE_HD, DIE_HD, y(h), y(h + DIE_H), STONE);
  { PlaqueO p; p.x = 0; p.z = -DIE_HD - 0.001; p.y0 = y(h + 0.06); p.w = DIE_HW * 1.5; p.h = 0.14; p.panel = shade(STONE, 1.0); p.letters = shade(STONE, 0.5); p.lines = {0.8}; plaque(q, p); }
  h += DIE_H;
  roof(q, -DIE_HW, DIE_HW, -DIE_HD, DIE_HD, y(h), GABLE_H, DIE_HW, 0, shade(STONE, 0.9));
  { PlaqueO p; p.x = 0; p.z = -DIE_HD - 0.001; p.y0 = y(h + 0.02); p.w = 0.34; p.h = 0.22; p.panel = PANEL; p.letters = shade(STONE, 0.45); p.lines = {0.5, 0.8, 0.7, 0.6, 0.5}; plaque(q, p); }
}
}  // namespace
inline void monumentBazarCharite(MeshBuilder& out, const Fit& fit) { using namespace monument_bazar_charite_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-campagne-tunisie.ts
namespace monument_campagne_tunisie_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.1, HZ = 1.5;
constexpr double X_W = -2.8, X_JOIN = -0.3, X_E = 2.8, Z_S = -1.1, Z_N = 1.1, TIER_H = 0.32, TIER2_X1 = -0.9, TIER2_Z0 = -0.7, TIER3_X1 = -1.5, TIER3_Z0 = -0.3;
constexpr double TABLE_H = 0.42, PLINTH_H = 0.12, PLINTH_OUT = 0.12, RAIL_H = 0.85, RAIL_W = 0.04, POST_STEP = 1.4, MED_R = 0.2, MED_X = -2.15, MED_Z = 0.55;
inline void draw(MeshBuilder& q) {  // :19
  const Rgb PINK = hex("#9a6a5e"), GREEN = hex("#5f8a72"), BRONZE = hex("#4a4a38"), IRON = hex("#2f5a4a"), LETTER = hex("#ece6d6");
  auto y = [](double v) { return G + v; };
  block(q, X_W - PLINTH_OUT, X_E + PLINTH_OUT, Z_S - PLINTH_OUT, Z_N + PLINTH_OUT, y(0), y(PLINTH_H), shade(PINK, 0.8));
  auto slab = [&](double x1, double z0, double h0) {
    block(q, X_W, x1, z0, Z_N, y(h0), y(h0 + TIER_H), shade(PINK, 0.85));
    block(q, X_W - 0.02, x1 + 0.02, z0 - 0.02, Z_N + 0.02, y(h0 + TIER_H - 0.07), y(h0 + TIER_H), PINK);
  };
  slab(X_JOIN, Z_S, PLINTH_H);
  slab(TIER2_X1, TIER2_Z0, PLINTH_H + TIER_H);
  slab(TIER3_X1, TIER3_Z0, PLINTH_H + 2 * TIER_H);
  const double th = TABLE_H;
  block(q, X_JOIN, X_E, Z_S, Z_N, y(PLINTH_H), y(th), shade(PINK, 0.85));
  block(q, X_JOIN + 0.12, X_E - 0.12, Z_S + 0.12, Z_N - 0.12, y(th), y(th + 0.03), GREEN);
  const double t2 = PLINTH_H + 2 * TIER_H;
  block(q, X_W + 0.3, TIER2_X1 - 0.2, TIER2_Z0 + 0.25, TIER2_Z0 + 0.4, y(t2), y(t2 + 0.005), LETTER);
  block(q, X_W + 0.3, TIER2_X1 - 0.6, TIER2_Z0 + 0.55, TIER2_Z0 + 0.65, y(t2), y(t2 + 0.005), LETTER);
  const double t3 = PLINTH_H + 3 * TIER_H;
  const double mx = MED_X, mz = MED_Z;
  block(q, mx - MED_R, mx + MED_R, mz - MED_R, mz + MED_R, y(t3), y(t3 + 0.04), BRONZE);
  block(q, mx - MED_R * 0.6, mx + MED_R * 0.6, mz - MED_R * 0.7, mz + MED_R * 0.7, y(t3 + 0.04), y(t3 + 0.075), shade(BRONZE, 1.2));
  const double rz = Z_S - PLINTH_OUT - 0.12;
  const double re = X_E + PLINTH_OUT + 0.12;
  auto rail = [&](double x0, double x1, double z0, double z1) {
    block(q, x0, x1, z0, z1, y(RAIL_H - RAIL_W), y(RAIL_H), IRON);
    block(q, x0, x1, z0, z1, y(0.25), y(0.25 + RAIL_W), IRON);
  };
  rail(X_W - PLINTH_OUT, re, rz, rz + RAIL_W);
  rail(re - RAIL_W, re, rz, Z_N + PLINTH_OUT);
  for (double x = X_W - PLINTH_OUT; x <= re + 0.01; x += POST_STEP) block(q, x, x + RAIL_W, rz, rz + RAIL_W, y(0), y(RAIL_H), IRON);
  for (double z = rz; z <= Z_N + PLINTH_OUT; z += POST_STEP) block(q, re - RAIL_W, re, z, z + RAIL_W, y(0), y(RAIL_H), IRON);
}
}  // namespace
inline void monumentCampagneTunisie(MeshBuilder& out, const Fit& fit) { using namespace monument_campagne_tunisie_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
