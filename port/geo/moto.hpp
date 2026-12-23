// moto.hpp -- the port's own motorcycle (an upright twin) and cruiser (a V-twin), in place of the tubes and boxes of two_wheelers.hpp, which keeps the TypeScript's shapes for its tests.
// +z ahead, the ground at y = 0, metres. Built round the same mount (seat, grips, pegs), so the riders fit. Drawn by shaders/moto.gdshader.
#pragma once
#include "moto_mesh.hpp"
#include "two_wheelers.hpp"

namespace geo {
namespace moto {

TUNE(double, MOTO_GRIP_X, 0.33); TUNE(double, CRUISER_GRIP_X, 0.37);   // half the distance between the hands
inline double gripX(int kind) { return kind == twowheel::MOTO_K ? (double)MOTO_GRIP_X : (double)CRUISER_GRIP_X; }


/** kind: twowheel::MOTO_K or CRUISER_K; grip and foot of the mount the machine is built round */
inline Mesh build(int kind, const twowheel::Mount& mt, int fine) {
  Mesh m; m.fine = fine; const bool big = kind == twowheel::CRUISER_K; const twowheel::CruiserC cc; const twowheel::MotoC mc;
  const double seat = big ? cc.seat : mc.seat, sz = big ? cc.seatZ : mc.seatZ, R = big ? cc.wheelR : mc.wheelR, rake = big ? cc.rake : mc.rake, gx = gripX(kind);
  const P3 grip{0, mt.grip.y, mt.grip.z}, head{0, grip.y - (big ? .20 : .13), grip.z + (big ? .25 : .20)}; const double front = head.z + (head.y - R) * std::tan(rake), rear = sz - (big ? cc.rearBehind : mc.rearBehind);
  const P3 down = unit(P3{0, R - head.y, front - head.z}); const double fork = std::sqrt((head.y - R) * (head.y - R) + (front - head.z) * (front - head.z)), eng = big ? -.05 : -.02, eY = big ? .34 : .37;
  // wheels
  m.wheel(R, front, R, big ? .085 : .062, big ? .062 : .05, true, .145, big ? 1 : 2); m.wheel(R, rear, R, big ? .10 : .072, big ? .085 : .064, !big, .13, 1);
  // fork: chrome stanchions into cast sliders, two clamps, the head
  const double fx = big ? .115 : .098;
  for (double s : {-1.0, 1.0}) {
    const P3 o{s * fx, 0, 0}; const P3 T = head + o - down * .07, A = P3{s * fx, R, front};
    m.rod(T, A - down * .25, big ? .027 : .021, 12, big ? BLACK : CHROME); m.pipe({A - down * .30, A - down * .28, A - down * .05, A + down * .03}, [&](double t) { return (big ? .035 : .029) * (t > .9 ? .8 : 1); }, 12, big ? CHROME : CAST);
    if (!big) for (int k = 0; k < (fine > 1 ? 7 : 0); k++) m.lathe(A - down * (.31 + k * .017), down, {{-.008, .024}, {0, .032}, {.008, .024}}, 12, RUBBER);
    m.body({{front - .045, R + .10, .016, .03, 4, s * .066 }, {front - .10, R + .115, .02, .045, 4, s * .066}, {front - .125, R + .11, .014, .03, 4, s * .066}}, 10, BLACK);   // the caliper
  }
  for (double k : {-.055, .115}) { const P3 c = head + down * k; m.body({{c.z - .035, c.y, fx + .012, .013, 5}, {c.z + .03, c.y, fx + .03, .013, 5}}, 14, big ? CHROME : CAST); }
  m.rod(head + P3{0, .0, -.045} - down * .06, head + P3{0, 0, -.045} + down * .13, .032, 12, BLACK);
  // bars, grips, levers, mirrors, dials
  const double rise = big ? .16 : .05; const P3 gR{gx + .065, grip.y, grip.z - .012}, gL{gx - .055, grip.y + .004, grip.z + .008};
  m.pipe(Mesh::curve({{-gR.x, gR.y, gR.z}, {-gL.x, gL.y, gL.z}, {-gx * .55, grip.y - rise * .1, grip.z + .05}, {-.07, grip.y - rise * .75, head.z + .0}, {.07, grip.y - rise * .75, head.z + .0}, {gx * .55, grip.y - rise * .1, grip.z + .05}, {gL.x, gL.y, gL.z}, {gR.x, gR.y, gR.z}}, fine > 1 ? 5 : 2), .0115, 10, CHROME);
  for (double s : {-1.0, 1.0}) {
    m.rod({s * gL.x, gL.y, gL.z}, {s * (gR.x + .004), gR.y, gR.z}, .0175, 12, RUBBER); m.disc({s * (gR.x + .004), gR.y, gR.z}, {s, 0, 0}, .02, .012, 10, CHROME); m.body({{gL.z - .02, gL.y - .002, .022, .02, 4, s * (gL.x - .03)}, {gL.z + .05, gL.y, .02, .016, 4, s * (gL.x - .03)}}, 10, BLACK);
    m.pipe(Mesh::curve({{s * (gL.x - .03), gL.y, gL.z + .04}, {s * (gL.x + .02), gL.y - .006, gL.z + .062}, {s * gR.x, gR.y - .012, gR.z + .048}}, 3), .0045, 6, CHROME);
    const P3 mm{s * (gx + (big ? .06 : .09)), grip.y + (big ? .15 : .2), grip.z + .02}; m.pipe(Mesh::curve({{s * (gL.x - .03), gL.y + .015, gL.z + .02}, {s * (gL.x + .01), grip.y + .1, grip.z + .05}, mm}, 4), .0045, 6, BLACK); m.lathe(mm, {0, .06, -1}, {{-.022, 0}, {-.018, .03}, {-.004, .055}, {.004, .057}, {.006, .05}}, 18, BLACK); m.lathe(mm, {0, .06, -1}, {{.0062, .052}, {.0062, 0}}, 18, CHROME);
    m.pipe({{s * .11, head.y - .015, head.z + .09}, {s * (big ? .19 : .165), head.y - .015, head.z + .09}}, .007, 6, BLACK); m.ball({s * (big ? .21 : .185), head.y - .015, head.z + .095}, .029, AMBER, 12, {.8, 1, 1.25});
  }
  const int dials = big ? 1 : 2; for (int k = 0; k < dials; k++) { const P3 c = head + P3{dials > 1 ? (k ? .05 : -.05) : 0, .055, .035}; m.lathe(c, {0, .85, -.5}, {{-.05, 0}, {-.05, .034}, {0, .042}, {.006, .043}, {.007, .037}}, 16, CHROME); m.lathe(c, {0, .85, -.5}, {{.004, .038}, {.004, 0}}, 16, BLACK); }
  // headlamp
  const P3 L = head + P3{0, -.035, big ? .135 : .115}; const double lr = big ? .098 : .085; m.lathe(L, {0, 0, 1}, {{-.1, 0}, {-.095, lr * .4}, {-.06, lr * .8}, {-.01, lr * .98}, {.02, lr}}, 24, big ? CHROME : BLACK); m.lathe(L, {0, 0, 1}, {{.018, lr * 1.03}, {.034, lr * 1.02}, {.034, lr * .9}}, 24, CHROME); m.lathe(L, {0, 0, 1}, {{.03, lr * .91}, {.042, lr * .6}, {.047, 0}}, 24, HEADLAMP);
  for (double s : {-1.0, 1.0}) m.rod(L + P3{s * (lr + .002), 0, -.01}, head + P3{s * fx, -.03, .0}, .009, 6, BLACK);
  if (big) for (double s : {-1.0, 1.0}) { const P3 q = L + P3{s * .19, -.05, 0}; m.lathe(q, {0, 0, 1}, {{-.06, 0}, {-.05, .03}, {0, .052}, {.012, .054}}, 16, CHROME); m.lathe(q, {0, 0, 1}, {{.01, .05}, {.02, .03}, {.022, 0}}, 16, HEADLAMP); m.rod(q + P3{0, 0, -.03}, head + down * .11 + P3{s * fx, 0, 0}, .008, 6, CHROME); }
  // mudguards
  if (big) { m.guard(R, front, R + .035, .098, .13, -.55, 2.75, PAINT); m.guard(R, rear, R + .05, .125, .19, .75, 3.35, PAINT); } else { m.guard(R, front, R + .022, .066, .035, .45, 2.45, PAINT); m.guard(R, rear, R + .035, .085, .05, 1.0, 2.9, PAINT); }
  for (double s : {-1.0, 1.0}) { m.rod({s * (big ? .1 : .068), R + .03, front - .01}, {s * (big ? .095 : .063), R + R * .9, front - .1}, .006, 6, CHROME); if (!big) m.rod({s * .1, R, rear}, {s * .083, R + R * .72, rear - R * .78}, .006, 6, CHROME); }
  // frame: backbone, front tubes, cradle, rear rails, swinging arm
  const double fr = big ? .019 : .016, bot = big ? .17 : .2; m.rod(head + down * .0 + P3{0, -.02, -.05}, {0, seat - .06, sz + .16}, fr * 1.5, 10, BLACK);
  for (double s : {-1.0, 1.0}) {
    m.pipe(Mesh::curve({head + down * .1 + P3{s * .02, 0, -.05}, {s * .1, .55, eng + .27}, {s * .12, bot + .05, eng + .21}, {s * .12, bot, eng + .08}, {s * .12, bot, eng - .16}, {s * .12, bot + .09, eng - .26}, {s * .11, seat - .12, sz + .02}}, fine > 1 ? 5 : 2), fr, 10, BLACK);
    m.pipe(Mesh::curve({{s * .03, seat - .07, sz + .16}, {s * .1, seat - .07, sz}, {s * .1, seat - .05, rear + (big ? .12 : .02)}}, 4), fr * .9, 8, BLACK); m.rod({s * .1, seat - .07, rear + .16}, {s * .115, bot + .12, eng - .25}, fr * .8, 8, BLACK);
    m.pipe({{s * .1, bot + .1, eng - .24}, {s * .105, R - .01, rear + .1}, {s * .105, R, rear - .035}}, [](double t) { return .023 - .006 * t; }, 10, big ? BLACK : CAST); m.disc({s * .105, R, rear}, {s, 0, 0}, .02, .016, 8, CHROME);
    // the spring units
    const P3 a{s * .125, R + .03, rear + .025}, b{s * .118, seat - .075, rear + (big ? .20 : .115)}; const P3 d = b - a; m.rod(a, a + d * .45, .02, 10, big ? CHROME : BLACK); m.rod(a, b, .009, 8, CHROME); m.rod(b - d * .12, b, .024, 10, CHROME);
    if (fine > 1) { std::vector<P3> h; const P3 u = unit(d), e = unit(cross(u, {1, 0, 0})), f = cross(u, e); const double l0 = .16, l1 = .88; for (int k = 0; k <= 72; k++) { const double t = k / 72.0, an = t * 2 * M_PI * 8; h.push_back(a + d * (l0 + (l1 - l0) * t) + (e * std::cos(an) + f * std::sin(an)) * .027); } m.pipe(h, .0045, 5, CHROME); } else m.rod(a + d * .16, a + d * .88, .028, 8, CHROME);
  }
  // engine
  m.body({{eng - .23, eY + .02, .085, .07, 4}, {eng - .16, eY, .125, .105, 4.5}, {eng + .05, eY - .01, .13, .115, 4.5}, {eng + .16, eY - .01, .11, .09, 4}, {eng + .2, eY - .01, .07, .06, 3}}, 22, CAST); m.body({{eng - .12, eY - .14, .07, .045, 4}, {eng + .1, eY - .14, .07, .045, 4}}, 14, CAST);
  for (double s : {-1.0, 1.0}) { m.lathe({s * .115, eY - .01, eng + .055}, {s, 0, 0}, {{0, .098}, {.03, .094}, {.045, .08}, {.05, .05}, {.051, 0}}, 26, CHROME); m.lathe({s * .11, eY + .02, eng - .125}, {s, 0, 0}, {{0, .075}, {.03, .07}, {.04, .05}, {.042, 0}}, 22, CHROME); for (int k = 0; k < (fine > 1 ? 6 : 0); k++) { const double a = 2 * M_PI * k / 6; m.disc({s * .148, eY - .01 + std::sin(a) * .085, eng + .055 + std::cos(a) * .085}, {s, 0, 0}, .006, .008, 6, CAST); } }
  std::vector<std::pair<P3, P3>> ports;   // where the exhausts leave
  if (big) {
    for (double s : {1.0, -1.0}) { const P3 d = unit(P3{0, 1, s * .42}), o{0, eY + .07, eng + s * .035}; m.barrel(o, d, .19, .088, 9, CAST); const P3 h = o + d * .19; m.barrel(h, d, .06, .094, 3, CAST); m.lathe(h + d * .055, d, {{0, .092}, {.025, .088}, {.045, .06}, {.05, 0}}, 20, CHROME); ports.push_back({h + d * .02 + P3{.07, 0, 0}, {.9, 0, .5}}); for (double x : {.05}) for (double q : {-.02, .02}) m.rod(o + P3{x + .045, .0, q}, h + P3{x + .03, 0, q}, .008, 6, CHROME); }
    m.lathe({.09, eY + .22, eng + .01}, {1, 0, 0}, {{0, .06}, {.03, .078}, {.075, .078}, {.09, .065}, {.093, 0}}, 24, CHROME);   // the round air cleaner
  } else {
    const P3 d = unit(P3{0, 1, .12}); m.body({{eng - .045, eY + .2, .12, .1, 5}, {eng + .125, eY + .2, .12, .1, 5}}, 18, BLACK);
    for (int k = 0; k < (fine > 1 ? 10 : 0); k++) { const double y = eY + .115 + k * .0185, z = eng + .04 + k * .0022; m.body({{z - .1, y, .125, .0035, 6}, {z - .085, y, .142, .0035, 6}, {z + .085, y, .142, .0035, 6}, {z + .1, y, .125, .0035, 6}}, 18, CAST); }
    m.body({{eng - .05, eY + .315, .1, .03, 4}, {eng - .02, eY + .325, .125, .038, 4}, {eng + .12, eY + .325, .125, .038, 4}, {eng + .15, eY + .315, .1, .03, 4}}, 18, CHROME);
    for (double s : {-1.0, 1.0}) { ports.push_back({{s * .065, eY + .27, eng + .14}, {s * .15, 0, 1}}); m.pipe({{s * .06, eY + .27, eng - .03}, {s * .06, eY + .275, eng - .13}, {s * .065, eY + .27, eng - .2}}, [](double t) { return .021 + .018 * (t > .4 ? 1 : 0); }, 12, CAST); } (void)d;
    for (double s : {-1.0, 1.0}) m.body({{sz - .14, seat - .18, .03, .06, 3, s * .1}, {sz - .05, seat - .19, .036, .095, 3.4, s * .105}, {sz + .05, seat - .2, .024, .085, 3, s * .1}}, 16, PAINT);
  }
  // exhausts: header pipes into a silencer (the twin one a side, the cruiser both on the right)
  for (size_t k = 0; k < ports.size(); k++) {
    const P3 p = ports[k].first, d = unit(ports[k].second); const double s = big ? 1 : (p.x > 0 ? 1 : -1), low = big ? (k ? .33 : .21) : .235, x = s * (big ? .19 : .165); const double e0 = eng - .30, e1 = rear - (big ? .3 : .12);
    const std::vector<P3> key = big ? std::vector<P3>{p, p + d * .09, {x, p.y - .15, p.z + .1 - .02 * (double)k}, {x, low + .03, eng + (k ? -.02 : .1)}, {x, low, eng - .14}, {x, low, e0}} : std::vector<P3>{p, p + d * .07, {s * .12, eY + .16, eng + .27}, {s * .14, low + .05, eng + .22}, {s * .155, low, eng + .1}, {x, low, eng - .12}, {x, low + .01, e0}};
    m.pipe(Mesh::curve(key, fine > 1 ? 6 : 2), big ? .024 : .0205, 12, CHROME); m.lathe(p, d, {{-.005, .034}, {.012, .036}, {.016, .026}}, 12, CAST, true);
    const P3 a{x, low + (big ? 0 : .01), e0 + .02}, b{x + s * .012, low + (big ? .02 : .085), e1}; const P3 u = b - a; const double sr = big ? .04 : .043; m.pipe({a, a + u * .1, a + u * .2, a + u * .86, a + u * .97, b}, [&](double t) { return t < .15 ? .024 : t < .3 ? sr * .85 : t < .7 ? sr : t < .9 ? sr * .9 : sr * .62; }, 16, CHROME); m.disc(b - unit(u) * .004, u, sr * .5, .01, 12, BLACK);
  }
  // chain or belt side
  { const double x = -.088, y0 = eY + .01, z0 = eng - .19; for (double q : {.045, -.045}) m.rod({x, y0 + q * .7, z0}, {x, R + q * 1.9, rear}, .006, 5, BLACK); m.ay = R; m.az = rear; m.lathe({x, R, rear}, {1, 0, 0}, {{-.004, .04}, {-.004, .092}, {.004, .092}, {.004, .04}}, 28, CAST, true); m.ay = m.az = 0; m.body({{rear + .06, R + .1, .012, .02, 4, x}, {z0 + .02, y0 + .055, .012, .018, 4, x}}, 8, BLACK); }
  // tank, saddle
  const double t0 = sz + .15, t1 = head.z - .055, ty = seat + (big ? .06 : .065);
  if (big) m.body({{t0 - .02, ty - .03, .05, .05, 2.4}, {t0 + .06, ty + .0, .115, .095, 2.5}, {(t0 + t1) / 2 + .02, ty + .035, .158, .118, 2.5}, {t1 - .05, ty + .055, .13, .1, 2.4}, {t1 + .02, ty + .05, .06, .06, 2.2}}, 28, PAINT);
  else m.body({{t0 - .01, ty - .045, .05, .045, 2.6}, {t0 + .05, ty - .02, .09, .08, 2.8}, {(t0 + t1) / 2, ty + .015, .132, .108, 3}, {t1 - .05, ty + .03, .128, .105, 2.8}, {t1 + .02, ty + .025, .075, .07, 2.4}}, 28, PAINT);
  m.lathe({0, ty + (big ? .147 : .118), (t0 + t1) / 2 + .02}, {0, 1, .05}, {{-.02, .034}, {.006, .034}, {.012, .026}, {.013, 0}}, 16, CHROME); if (!big) for (double s : {-1.0, 1.0}) m.body({{(t0 + t1) / 2 - .09, ty - .02, .006, .045, 2.6, s * (big ? .147 : .124)}, {(t0 + t1) / 2 + .0, ty - .015, .012, .06, 2.6, s * (big ? .15 : .127)}, {(t0 + t1) / 2 + .07, ty, .006, .045, 2.6, s * (big ? .145 : .124)}}, 12, big ? CHROME : RUBBER);
  if (big) { m.body({{sz - .20, seat + .03, .11, .05, 3}, {sz - .12, seat - .02, .165, .055, 3}, {sz + .02, seat - .045, .15, .05, 3}, {sz + .15, seat - .035, .08, .045, 2.8}, {sz + .22, seat - .01, .05, .035, 2.6}}, 22, LEATHER); m.body({{rear - .02, seat + .045, .09, .035, 3}, {rear + .1, seat + .06, .125, .05, 3}, {sz - .24, seat + .045, .115, .045, 3}}, 20, LEATHER); }
  else m.body({{sz - .43, seat - .005, .07, .03, 3}, {sz - .36, seat + .0, .105, .045, 3.4}, {sz - .12, seat - .02, .125, .05, 3.6}, {sz + .06, seat - .035, .115, .045, 3.4}, {sz + .20, seat - .03, .075, .04, 3}}, 22, LEATHER);
  // tail
  const double ty0 = big ? R + .16 : seat - .10, tz = big ? rear - R - .02 : rear - .27; m.lathe({0, ty0, tz}, {0, .1, -1}, {{-.05, .02}, {-.02, .044}, {.012, .046}}, 16, CHROME); m.lathe({0, ty0, tz}, {0, .1, -1}, {{.01, .043}, {.026, .03}, {.03, 0}}, 16, TAILLAMP);
  if (!big) m.pipe({{0, seat - .06, rear + .02}, {0, ty0 + .01, tz + .04}}, .02, 8, BLACK);
  m.body({{tz - .012, ty0 - .13, .09, .065, 9}, {tz - .008, ty0 - .13, .09, .065, 9}}, 16, PLATE);
  for (double s : {-1.0, 1.0}) { m.rod({s * .04, ty0 + .01, tz + .02}, {s * .12, ty0 + .01, tz + .02}, .006, 6, BLACK); m.ball({s * .14, ty0 + .01, tz + .015}, .026, AMBER, 12, {.8, 1, 1.25}); }
  // pegs or boards, the stand, the brake pedal
  const double fz = mt.foot.z, fy = std::max(.22, mt.foot.y - .04);
  for (double s : {-1.0, 1.0}) {
    if (big) { m.body({{fz - .08, fy + .0, .05, .008, 5, s * .245}, {fz + .24, fy + .01, .05, .008, 5, s * .245}}, 12, RUBBER); m.rod({s * .12, bot + .04, fz + .06}, {s * .22, fy - .005, fz + .06}, .01, 6, CHROME); }
    else { m.rod({s * .115, fy - .01, fz - .01}, {s * .15, fy, fz}, .011, 8, CHROME); m.rod({s * .15, fy, fz}, {s * .235, fy, fz}, .0145, 10, RUBBER); m.rod({s * .12, eY, fz + .05}, {s * .115, fy - .01, fz - .01}, .011, 6, CAST); }
    m.pipe(Mesh::curve({{s * .15, fy - .03, fz + .03}, {s * .17, fy - .035, fz + .1}, {s * .185, fy - .01, fz + .17}}, 3), .007, 6, CHROME);
  }
  m.pipe({{-.13, bot + .02, eng - .1}, {-.2, bot - .02, eng - .28}, {-.215, bot - .015, eng - .32}}, .009, 6, BLACK);
  // the cruiser's cases and backrest
  if (big) for (double s : {-1.0, 1.0}) { m.body({{rear - .27, .56, .06, .11, 4, s * .25}, {rear - .22, .56, .085, .145, 5, s * .25}, {rear + .18, .57, .085, .15, 5, s * .25}, {rear + .25, .57, .06, .115, 4, s * .25}}, 20, PAINT); m.body({{rear - .235, .665, .088, .007, 5, s * .251}, {rear + .2, .672, .088, .007, 5, s * .251}}, 14, CHROME); m.disc({s * .333, .62, rear - .02}, {s, 0, 0}, .014, .008, 10, CHROME); }
  if (big) { m.pipe(Mesh::curve({{-.1, seat - .02, rear + .1}, {-.1, seat + .2, rear + .02}, {-.06, seat + .3, rear - .01}, {.06, seat + .3, rear - .01}, {.1, seat + .2, rear + .02}, {.1, seat - .02, rear + .1}}, 4), .009, 8, CHROME); m.body({{rear - .012, seat + .22, .07, .06, 3}, {rear + .025, seat + .22, .08, .07, 3}}, 16, LEATHER); }
  return m;
}

}  // namespace moto
}  // namespace geo
