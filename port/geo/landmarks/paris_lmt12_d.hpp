// lmT12 d: paris/monuments/minor/ equilibre-hogommat, mur-des-federes, monument-twisted-lamppost-star, obelisque-pyramide-vincennes, pavillon-reunion, regard-maussins.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "column.hpp"
#include "../models.hpp"

namespace geo {

// ---- equilibre-hogommat.ts
namespace equilibre_hogommat_ts {
using namespace mk_ts;
using palaces::fitted;
using plaza_common_ts::blob;
constexpr double HX = 1.7, HZ = 1.7;
constexpr double FIG_H = 2.9, PED_H = 2.0, PED_W = 0.72, CAP = 0.06, BED = 1.7, BED_H = 0.42, KERB = 0.18, SPREAD = 0.13, BODY_R = 0.15, LEG_R = 0.115, ARM_R = 0.065, CORE = 0.55;
constexpr int STRIPS = 7;
constexpr double BAR = 0.014, TWIST = 0.05, HOOP_PITCH = 0.22;
using JP = std::array<double, 2>;
constexpr JP FOOT{207, 485};
constexpr double TOP_PX = 28;
// the joints in the photo's pixels (equilibre-hogommat.ts:47)
constexpr JP toe{212, 484}, ankle{204, 456}, knee{150, 366}, hip{180, 302}, hip2{196, 296}, knee2{180, 345}, ankle2{232, 302}, toe2{247, 312};
constexpr JP pelvis{190, 292}, waist{182, 245}, chest{162, 190}, neck{128, 145}, head{104, 133};
constexpr JP sh1{146, 133}, el1{200, 86}, wr1{252, 44}, tip1{268, 30}, sh2{166, 160}, el2{214, 206}, wr2{262, 250}, tip2{272, 262};
inline void cage(MeshBuilder& q, const std::vector<V3>& pts, const std::function<double(double)>& r) {  // equilibre-hogommat.ts:98
  const Rgb STEEL = hex("#6b4a30");
  std::vector<V3> path;
  for (size_t i = 0; i + 1 < pts.size(); i++) {
    const V3& a = pts[i];
    const V3& b = pts[i + 1];
    const double n = jsMax(1, std::ceil(jsHypot({b[0] - a[0], b[1] - a[1], b[2] - a[2]}) / 0.08));
    for (int k = 0; k < n; k++) path.push_back({a[0] + (b[0] - a[0]) * k / n, a[1] + (b[1] - a[1]) * k / n, a[2] + (b[2] - a[2]) * k / n});
  }
  path.push_back(pts[pts.size() - 1]);
  const int N = int(path.size()) - 1;
  auto tan = [&](int i) -> V3 {
    const V3& a = path[std::max(0, i - 1)];
    const V3& b = path[std::min(N, i + 1)];
    const double l = jsOr1(jsHypot({b[0] - a[0], b[1] - a[1], b[2] - a[2]}));
    return {(b[0] - a[0]) / l, (b[1] - a[1]) / l, (b[2] - a[2]) / l};
  };
  auto frame = [&](const V3& t) -> std::array<V3, 2> {
    const V3 ref = std::fabs(t[0]) > 0.9 ? V3{0, 1, 0} : V3{1, 0, 0};
    V3 n{t[1] * ref[2] - t[2] * ref[1], t[2] * ref[0] - t[0] * ref[2], t[0] * ref[1] - t[1] * ref[0]};
    const double nl = jsOr1(jsHypot({n[0], n[1], n[2]}));
    n = {n[0] / nl, n[1] / nl, n[2] / nl};
    return {n, V3{t[1] * n[2] - t[2] * n[1], t[2] * n[0] - t[0] * n[2], t[0] * n[1] - t[1] * n[0]}};
  };
  for (int k = 0; k < STRIPS; k++) {
    const double th = (double(k) / STRIPS) * PI * 2 + 0.3 * k;
    std::vector<V3> strip;
    for (size_t ii = 0; ii < path.size(); ii++) {
      const int i = int(ii);
      const V3& p = path[ii];
      const auto nb = frame(tan(i));
      const V3& n = nb[0];
      const V3& b = nb[1];
      const double rr = r(double(i) / N) * (1 + 0.12 * jsSin(i * 0.9 + k));
      const double tw = th + i * TWIST;
      strip.push_back({p[0] + (n[0] * jsCos(tw) + b[0] * jsSin(tw)) * rr, p[1] + (n[1] * jsCos(tw) + b[1] * jsSin(tw)) * rr, p[2] + (n[2] * jsCos(tw) + b[2] * jsSin(tw)) * rr});
    }
    sweptTube(q, strip, BAR, 4, k % 2 ? STEEL : shade(STEEL, 1.15), false);
  }
  double run = 0;
  for (int i = 1; i <= N; i++) {
    const V3& a = path[i - 1];
    const V3& b = path[i];
    run += jsHypot({b[0] - a[0], b[1] - a[1], b[2] - a[2]});
    if (run >= HOOP_PITCH) { run = 0; hoop(q, b, tan(i), r(double(i) / N), BAR, STEEL, 8); }
  }
}
inline void draw(MeshBuilder& q) {  // :71
  const Rgb STEEL = hex("#6b4a30"), PED = hex("#3b3936"), KERB_C = hex("#b9b5ac"), SOIL = hex("#4b3c2d");
  for (double s : {-1.0, 1.0}) {
    box(q, 0, G + BED_H / 2, s * (BED - KERB / 2), BED, BED_H / 2, KERB / 2, KERB_C, FIXED);
    box(q, s * (BED - KERB / 2), G + BED_H / 2, 0, KERB / 2, BED_H / 2, BED - KERB, KERB_C, FIXED);
  }
  box(q, 0, G + BED_H - 0.08, 0, BED - KERB, 0.04, BED - KERB, SOIL, FIXED);
  box(q, 0, G + PED_H / 2, 0, PED_W / 2, PED_H / 2, PED_W / 2, PED, FIXED);
  box(q, 0, G + PED_H - CAP / 2, 0, PED_W / 2 + 0.03, CAP / 2, PED_W / 2 + 0.03, shade(PED, 1.08), FIXED);
  const double s = FIG_H / (FOOT[1] - TOP_PX);
  const double y0 = G + PED_H;
  auto P = [&](const JP& k, double side = 0) -> V3 { return {side * SPREAD, y0 + (FOOT[1] - k[1]) * s, (k[0] - FOOT[0]) * s}; };
  auto part = [&](const std::vector<V3>& pts, const std::function<double(double)>& r) {
    sweptTube(q, pts, [&](double t) { return r(t) * CORE; }, 6, shade(STEEL, 0.8), true);
    cage(q, pts, r);
  };
  auto limbL = [&](const std::vector<JP>& ks, double side, double r0, double r1) {
    std::vector<V3> pts;
    for (const JP& k : ks) pts.push_back(P(k, side));
    part(pts, [r0, r1](double t) { return r0 + (r1 - r0) * t; });
  };
  part({P(pelvis), P(waist), P(chest), P(neck)}, [](double t) { return BODY_R * (1 + 0.25 * jsSin(t * PI)) - 0.09 * jsMax(0, t - 0.75) * 4; });
  const V3 h = P(head);
  blob(q, h[0], h[1], h[2], 0.1 * CORE, 0.12 * CORE, 0.12 * CORE, shade(STEEL, 0.8), 6, 4);
  for (const V3& ax : {V3{1, 0, 0}, V3{0, 1, 0}, V3{0, 0.4, 1}}) hoop(q, h, ax, 0.115, BAR, STEEL, 10);
  limbL({hip, knee, ankle, toe}, 0.6, LEG_R, LEG_R * 0.35);
  limbL({hip2, knee2, ankle2, toe2}, -0.6, LEG_R * 0.95, LEG_R * 0.32);
  limbL({sh1, el1, wr1, tip1}, -1, ARM_R, ARM_R * 0.4);
  limbL({sh2, el2, wr2, tip2}, 1, ARM_R, ARM_R * 0.4);
  part({P(sh2, 1), P(sh1, -1)}, [](double) { return ARM_R * 1.2; });
  part({P(hip, 0.6), P(pelvis), P(hip2, -0.6)}, [](double) { return BODY_R * 1.05; });
}
}  // namespace
inline void equilibreHogommat(MeshBuilder& out, const Fit& fit) { using namespace equilibre_hogommat_ts; fitted(out, fit, HX, HZ, draw); }

// ---- mur-des-federes.ts
namespace mur_des_federes_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 24, HZ = 7;
constexpr double WALL_H = 2.9, WALL_T = 0.6, PLAQUE_W = 2.3, PLAQUE_H = 1.45, PLAQUE_Y = 0.85, COURT_W = 4.3, COURT_D = 5.5, BED_D = 2.4, IVY_FROM = -4.2;
inline void draw(MeshBuilder& out, double g) {  // mur-des-federes.ts:44
  const Rgb STONE = hex("#8a857b"), COPING = hex("#a2503a"), MARBLE = hex("#9aa0a5"), GILT = hex("#c9a64a"), SETT = hex("#8c8b86"), DRAIN = hex("#2e3033"), KERB = hex("#a39f94"),
            SOIL = hex("#4a3a2c"), IVY = hex("#3e6a32");
  const std::vector<Rgb> GREENS{hex("#4f7d3a"), hex("#678c40"), hex("#3b6a35"), hex("#7a9a4a")};
  const std::vector<Rgb> FLOWERS{hex("#c8503c"), hex("#d9a53a"), hex("#b45a8c"), hex("#e0e0d0")};
  const double h = WALL_T / 2;
  block(out, -HX, HX, -HZ, 0, 0, g - 0.02, shade(SETT, 0.9));
  { WallRunO o; o.x0 = -HX; o.x1 = HX; o.y0 = 0; o.y1 = g + WALL_H; o.t = WALL_T; o.stone = STONE; o.course = 0.28; o.coping = COPING; o.cope = 0.2; o.over = 0.07; wallRun(out, o); }
  { PlaqueO p; p.x = 0; p.z = -h - 0.02; p.y0 = g + PLAQUE_Y; p.w = PLAQUE_W; p.h = PLAQUE_H; p.panel = MARBLE; p.frame = shade(MARBLE, 0.8); p.letters = GILT; p.lines = {0.45, 0, 0.85, 0.7, 0, 0.5}; plaque(out, p); }
  block(out, -HX, IVY_FROM, -h - 0.16, -h, g, g + WALL_H - 0.1, IVY);
  pavedPatch(out, -COURT_W, COURT_W, -COURT_D, -h, g - 0.02, g, SETT, 0.45);
  block(out, -COURT_W, COURT_W, -3.6, -3.45, g, g + 0.005, DRAIN);
  auto flank = [&](double x0, double x1, double seed) {
    KerbedBedO o; o.x0 = x0; o.x1 = x1; o.z0 = -h - BED_D; o.z1 = -h; o.y = g - 0.02; o.kerb = KERB; o.soil = SOIL; o.plants = GREENS; o.n = 26; o.seed = seed; o.top = 0.7;
    kerbedBed(out, o);
  };
  flank(-HX + 2, -COURT_W - 0.1, 3);
  flank(COURT_W + 0.1, HX - 2, 11);
  { KerbedBedO o; o.x0 = -1.9; o.x1 = 1.9; o.z0 = -h - 0.45; o.z1 = -h; o.y = g - 0.02; o.kerb = KERB; o.kw = 0.08; o.kh = 0.1; o.soil = SOIL; o.plants = FLOWERS; o.n = 14; o.seed = 5; o.top = 0.45; kerbedBed(out, o); }
}
}  // namespace
inline void murDesFederes(MeshBuilder& out, const Fit& fit) {
  using namespace mur_des_federes_ts;
  fitted(out, fit, HX, HZ, [&](MeshBuilder& q) { draw(q, fit.groundAt ? fit.groundAt(0, -4) : G); });  // mur-des-federes.ts:40
}

// ---- monument-twisted-lamppost-star.ts
namespace monument_twisted_lamppost_star_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double POST_H = 6.0, STAR_R = 3.3, STAR_TILT = -14, TUBE = 0.11;
constexpr double HX = 4.4, HZ = 1.2;
inline void draw(MeshBuilder& q) {  // monument-twisted-lamppost-star.ts:29
  const Rgb MAGENTA = hex("#cf2f78");
  const double ARM[5][2] = {{0, 0}, {-0.3, 0.8}, {-0.1, 1.5}, {0.4, 1.9}, {1.0, 2.0}};
  { LatheOpts o; o.capTop = true; lathe(q, 0, 0, {{0.3, G - 0.3}, {0.3, G + 0.6}, {0.16, G + 0.9}}, 12, shade(MAGENTA, 0.85), FIXED, o); }
  const double tilt = (STAR_TILT * PI) / 180;
  auto tip = [&](int k) -> std::array<double, 2> {
    const double a = -PI / 2 + tilt + (k * 2 * PI) / 5;
    return {STAR_R * jsCos(a), STAR_R * jsSin(a)};
  };
  const auto b0 = tip(0);
  const double bx = b0[0], by = b0[1];
  const double cx = -bx, cy = G + POST_H - by;
  std::vector<V3> path{{0, G + 0.6, 0}, {0, G + POST_H * 0.5, 0}};
  for (int i = 0; i <= 5; i++) {
    const auto xy = tip((i * 2) % 5);
    path.push_back({cx + xy[0], cy + xy[1], 0});
  }
  sweptTube(q, std::vector<V3>(path.begin(), path.begin() + 3), TUBE + 0.03, 10, MAGENTA);
  for (size_t i = 2; i + 1 < path.size(); i++) sweptTube(q, {path[i], path[i + 1]}, TUBE, 10, MAGENTA);
  int best = 0;
  for (int k = 1; k < 5; k++) if (tip(k)[1] - 0.3 * tip(k)[0] > tip(best)[1] - 0.3 * tip(best)[0]) best = k;
  const auto at = tip(best);
  const double ax = at[0], ay = at[1];
  std::vector<V3> arm;
  for (const auto& d : ARM) arm.push_back({cx + ax + d[0], cy + ay + d[1], 0});
  sweptTube(q, arm, TUBE * 0.85, 8, MAGENTA);
  const double hx = arm[arm.size() - 1][0], hy = arm[arm.size() - 1][1];
  block(q, hx - 0.15, hx + 0.85, -0.2, 0.2, hy - 0.2, hy + 0.05, MAGENTA);
  block(q, hx, hx + 0.75, -0.16, 0.16, hy - 0.24, hy - 0.2, hex("#f2efe2"));
}
}  // namespace
inline void twistedLamppostStar(MeshBuilder& out, const Fit& fit) { using namespace monument_twisted_lamppost_star_ts; fitted(out, fit, HX, HZ, draw); }

// ---- obelisque-pyramide-vincennes.ts
namespace obelisque_pyramide_vincennes_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 6, HZ = 6;
constexpr double PED_HW = 1.9, PED_H = 4.6, PLINTH_OUT = 0.14, PLINTH_H = 0.55, CORNICE_OUT = 0.22, CORNICE_H = 0.45, BAND_H = 0.2, BAND_OUT = 0.06;
constexpr double OBE_H = 8.2, OBE_W0 = 2.1, OBE_W1 = 0.85, OBE_TIP = 0.7, CART_W = 1.0, CART_H = 1.5, CART_Y = 0.9, CART_T = 0.12, BALL_R = 0.38, SPIKE_H = 1.6, SPIKE_R = 0.05;
inline void draw(MeshBuilder& q) {  // obelisque-pyramide-vincennes.ts:32
  const Rgb STONE = hex("#9a9889"), GILT = hex("#c9a640");
  const std::vector<std::array<double, 2>> STEPS{{5.2, 0.32}, {4.6, 0.32}, {4.0, 0.32}};
  const double BAND_YS[3] = {1.5, 2.55, 3.6};
  const double top = steppedBase(q, 0, 0, G, STEPS, STONE, true);
  block(q, -PED_HW - PLINTH_OUT, PED_HW + PLINTH_OUT, -PED_HW - PLINTH_OUT, PED_HW + PLINTH_OUT, top, top + PLINTH_H, shade(STONE, 0.9));
  const double p0 = top + PLINTH_H, p1 = top + PED_H;
  block(q, -PED_HW, PED_HW, -PED_HW, PED_HW, p0, p1, STONE);
  for (double by : BAND_YS) {
    const double y = top + by;
    block(q, -PED_HW - BAND_OUT, PED_HW + BAND_OUT, -PED_HW - BAND_OUT, PED_HW + BAND_OUT, y, y + BAND_H, shade(STONE, 0.86));
  }
  const double py = top + (BAND_YS[0] + BAND_H + 0.1), ph = BAND_YS[1] - BAND_YS[0] - BAND_H - 0.2;
  for (double s : {-1.0, 1.0}) {
    block(q, -0.7, 0.7, s * (PED_HW + 0.03) - 0.03, s * (PED_HW + 0.03) + 0.03, py, py + ph, shade(STONE, 1.07));
    block(q, s * (PED_HW + 0.03) - 0.03, s * (PED_HW + 0.03) + 0.03, -0.7, 0.7, py, py + ph, shade(STONE, 1.07));
  }
  block(q, -PED_HW - CORNICE_OUT, PED_HW + CORNICE_OUT, -PED_HW - CORNICE_OUT, PED_HW + CORNICE_OUT, p1, p1 + CORNICE_H, shade(STONE, 1.05));
  const double s0 = p1 + CORNICE_H;
  block(q, -OBE_W0 / 2 - 0.12, OBE_W0 / 2 + 0.12, -OBE_W0 / 2 - 0.12, OBE_W0 / 2 + 0.12, s0, s0 + 0.35, shade(STONE, 0.93));
  const double o0 = s0 + 0.35;
  { ObeliskO o; o.w0 = OBE_W0; o.w1 = OBE_W1; o.c = STONE; o.tip = OBE_TIP; o.tipC = shade(STONE, 1.04); obelisk(q, 0, 0, o0, o0 + OBE_H, o); }
  auto half = [](double t) { return (OBE_W0 + (OBE_W1 - OBE_W0) * t) / 2; };
  const double cy = o0 + CART_Y, tMid = (CART_Y + CART_H / 2) / OBE_H, hw = half(tMid);
  for (double s : {-1.0, 1.0}) {
    const double a = s * (hw + CART_T / 2 - 0.02);
    block(q, -CART_W / 2 - 0.12, CART_W / 2 + 0.12, a - CART_T / 2, a + CART_T / 2, cy - 0.12, cy + CART_H + 0.12, shade(STONE, 0.84));
    block(q, -CART_W / 2, CART_W / 2, a - CART_T / 2 - 0.03 * s, a + CART_T / 2 + 0.03 * s, cy, cy + CART_H, shade(STONE, 1.1));
    block(q, a - CART_T / 2, a + CART_T / 2, -CART_W / 2 - 0.12, CART_W / 2 + 0.12, cy - 0.12, cy + CART_H + 0.12, shade(STONE, 0.84));
    block(q, a - CART_T / 2 - 0.03 * s, a + CART_T / 2 + 0.03 * s, -CART_W / 2, CART_W / 2, cy, cy + CART_H, shade(STONE, 1.1));
  }
  const double yt = o0 + OBE_H + OBE_TIP;
  column_ts::lathe(q, 0, 0, {{0.01, yt}, {BALL_R * 0.9, yt + BALL_R * 0.4}, {BALL_R, yt + BALL_R}, {BALL_R * 0.9, yt + BALL_R * 1.6}, {0.01, yt + BALL_R * 2}}, 14, shade(STONE, 0.95));
  column_ts::lathe(q, 0, 0, {{SPIKE_R, yt + BALL_R * 2 - 0.05}, {SPIKE_R * 0.8, yt + BALL_R * 2 + SPIKE_H}, {0.01, yt + BALL_R * 2 + SPIKE_H + 0.1}}, 8, GILT);
}
}  // namespace
inline void obelisquePyramideVincennes(MeshBuilder& out, const Fit& fit) { using namespace obelisque_pyramide_vincennes_ts; fitted(out, fit, HX, HZ, draw); }

// ---- pavillon-reunion.ts
namespace pavillon_reunion_ts {
using namespace mk_ts;
constexpr double PLINTH_H = 0.35, PLINTH_OUT = 0.1, WALL_IN = 0.25, G_TOP = 3.1, SKIRT_OUT = 0.7, SKIRT_H = 0.75, UP_IN = 1.05, UP_H = 1.9, TOP_OUT = 0.65, TOP_H = 1.5, FINIAL_H = 0.5;
inline void windowRow(MeshBuilder& q, char sign, char axis, double plane, double t0, double t1, double y0, double y1, int n) {  // pavillon-reunion.ts:26
  const Rgb FRAME = hex("#d8d0be"), GLASS = hex("#566064");
  const double w = (t1 - t0) / n;
  for (int i = 0; i < n; i++) {
    const double a = t0 + i * w + w * 0.12, b = t0 + (i + 1) * w - w * 0.12;
    const double s = sign == '-' ? -1 : 1;
    const double d = 0.03 * s;
    if (axis == 'z') {
      block(q, a - 0.04, b + 0.04, plane + d - 0.02, plane + d + 0.02, y0 - 0.04, y1 + 0.04, FRAME);
      block(q, a, b, plane + d * 1.6 - 0.015, plane + d * 1.6 + 0.015, y0, y1, GLASS);
    } else {
      block(q, plane + d - 0.02, plane + d + 0.02, a - 0.04, b + 0.04, y0 - 0.04, y1 + 0.04, FRAME);
      block(q, plane + d * 1.6 - 0.015, plane + d * 1.6 + 0.015, a, b, y0, y1, GLASS);
    }
  }
}
}  // namespace
inline void pavillonReunion(MeshBuilder& out, const Fit& fit) {  // pavillon-reunion.ts:44
  using namespace pavillon_reunion_ts;
  const Rgb BOARDS = hex("#3b2d24"), ROOF = hex("#5f5a52"), STONE = hex("#9a9484");
  const double g = fit.grade ? *fit.grade : 0;
  const double hx = fit.hx, hz = fit.hz;
  block(out, -hx - PLINTH_OUT, hx + PLINTH_OUT, -hz - PLINTH_OUT, hz + PLINTH_OUT, g, g + PLINTH_H, STONE);
  const double gx = hx - WALL_IN, gz = hz - WALL_IN, y0 = g + PLINTH_H;
  block(out, -gx, gx, -gz, gz, y0, g + G_TOP, BOARDS);
  windowRow(out, '-', 'z', -gz, -gx + 0.3, gx - 0.3, y0 + 0.5, g + G_TOP - 0.45, 3);
  windowRow(out, '+', 'z', gz, -gx + 0.3, gx - 0.3, y0 + 0.5, g + G_TOP - 0.45, 3);
  windowRow(out, '-', 'x', -gx, -gz + 0.3, gz - 0.3, y0 + 0.5, g + G_TOP - 0.45, 2);
  windowRow(out, '+', 'x', gx, -gz + 0.3, gz - 0.3, y0 + 0.5, g + G_TOP - 0.45, 2);
  const double sx = gx + SKIRT_OUT, sz = gz + SKIRT_OUT;
  block(out, -sx, sx, -sz, sz, g + G_TOP, g + G_TOP + 0.08, shade(ROOF, 0.8));
  roof(out, -sx, sx, -sz, sz, g + G_TOP + 0.08, SKIRT_H, sx - (hx - UP_IN) - 0.1, sz - (hz - UP_IN) - 0.1, ROOF);
  const double ux = hx - UP_IN, uz = hz - UP_IN, uy0 = g + G_TOP + 0.08 + SKIRT_H;
  block(out, -ux, ux, -uz, uz, uy0, uy0 + UP_H, shade(BOARDS, 1.08));
  windowRow(out, '-', 'z', -uz, -ux + 0.2, ux - 0.2, uy0 + 0.5, uy0 + UP_H - 0.4, 3);
  windowRow(out, '+', 'z', uz, -ux + 0.2, ux - 0.2, uy0 + 0.5, uy0 + UP_H - 0.4, 3);
  windowRow(out, '-', 'x', -ux, -uz + 0.2, uz - 0.2, uy0 + 0.5, uy0 + UP_H - 0.4, 2);
  windowRow(out, '+', 'x', ux, -uz + 0.2, uz - 0.2, uy0 + 0.5, uy0 + UP_H - 0.4, 2);
  const double ty = uy0 + UP_H, tx = ux + TOP_OUT, tz = uz + TOP_OUT;
  block(out, -tx, tx, -tz, tz, ty, ty + 0.08, shade(ROOF, 0.8));
  roof(out, -tx, tx, -tz, tz, ty + 0.08, TOP_H, jsMin(tx * 0.6, tx - 0.4), tz - 0.05, shade(ROOF, 1.05));
  block(out, -0.04, 0.04, -0.04, 0.04, ty + 0.08 + TOP_H, ty + 0.08 + TOP_H + FINIAL_H, BOARDS);
}

// ---- regard-maussins.ts
namespace regard_maussins_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double HX = 3.45, HZ = 2.8;
constexpr double OVER = 0.25, WALL_H = 2.4, PLINTH_H = 0.3, PLINTH_OUT = 0.05, BAND_H = 0.22, BAND_OUT = 0.1;
constexpr int COURSES = 9;
constexpr double COURSE_H = 0.28, TOP_HX = 1.4, TOP_HZ = 0.35, SLAB_LIP = 0.05, BLOCK_H = 0.42, DOOR_W = 0.85, DOOR_H = 1.85, SURROUND = 0.28, SURR_OUT = 0.1, GABLET_W = 1.7, GABLET_H = 0.6;
inline void draw(MeshBuilder& q) {  // regard-maussins.ts:41
  const Rgb STONE = hex("#c9bc98"), PALE = hex("#d3c8a8"), DARKER = hex("#a69a78"), ROOFSTONE = hex("#9a9272"), MOSS = hex("#85865f"), WOOD = hex("#5a3a28"), IRON = hex("#2f2f2d");
  auto y = [](double v) { return G + v; };
  const double bx = HX - OVER;
  const double bz = HZ - OVER;
  block(q, -bx - PLINTH_OUT, bx + PLINTH_OUT, -bz - PLINTH_OUT, bz + PLINTH_OUT, y(0), y(PLINTH_H), DARKER);
  block(q, -bx, bx, -bz, bz, y(PLINTH_H), y(WALL_H), STONE);
  for (double h = PLINTH_H + BLOCK_H; h < WALL_H - 0.1; h += BLOCK_H) {
    block(q, -bx - 0.015, bx + 0.015, -bz - 0.015, bz + 0.015, y(h), y(h) + 0.03, shade(STONE, 0.88));
  }
  block(q, -bx - BAND_OUT, bx + BAND_OUT, -bz - BAND_OUT, bz + BAND_OUT, y(WALL_H), y(WALL_H + BAND_H), shade(PALE, 1.03));
  const double dz = -bz;
  block(q, -DOOR_W / 2 - SURROUND, DOOR_W / 2 + SURROUND, dz - SURR_OUT, dz, y(PLINTH_H), y(PLINTH_H + DOOR_H + 0.2), PALE);
  pane(q, Face::mz, dz - SURR_OUT - 0.005, 0, y(PLINTH_H), DOOR_W, DOOR_H, WOOD, 0);
  block(q, -0.1, 0.1, dz - SURR_OUT - 0.03, dz - SURR_OUT, y(PLINTH_H + DOOR_H * 0.75), y(PLINTH_H + DOOR_H * 0.75) + 0.1, IRON);
  const double r0x = HX, r0z = HZ;
  for (int i = 0; i < COURSES; i++) {
    const double f = double(i) / (COURSES - 1);
    const double hx = r0x + SLAB_LIP - (r0x - TOP_HX) * f;
    const double hz = r0z + SLAB_LIP - (r0z - TOP_HZ) * f;
    const double y0 = y(WALL_H + BAND_H + i * COURSE_H);
    block(q, -hx, hx, -hz, hz, y0, y0 + COURSE_H, i % 2 ? ROOFSTONE : shade(ROOFSTONE, 1.06));
    if (i == 3) block(q, -hx, hx, -hz, hz, y0 + COURSE_H - 0.03, y0 + COURSE_H, MOSS);
  }
  const double gz = -r0z - SLAB_LIP;
  archedPane(q, gz - 0.01, 0, y(WALL_H + BAND_H), GABLET_W, GABLET_H, shade(ROOFSTONE, 1.1));
}
}  // namespace
inline void regardMaussins(MeshBuilder& out, const Fit& fit) { using namespace regard_maussins_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
