// scooters.hpp -- the port's own motor scooters (a pressed steel classic and a modern city scooter, each plain, with a top box or with a windscreen) and electric kick scooter, in place of
// the shapes of two_wheelers.hpp, which keeps the TypeScript's for its tests. +z ahead, the ground at y = 0, metres. Seat, grips and floor or deck are the mount's, so the riders fit. Drawn by shaders/moto.gdshader.
#pragma once
#include "moto_mesh.hpp"
#include "two_wheelers.hpp"

namespace geo {
namespace scooters {
using moto::P3; using moto::Mat;
struct Mesh : moto::Mesh {   // further off: coarser bodies, and no wire thinner than HAIR
  static constexpr double HAIR = .0047;
  void body(const std::vector<Station>& st, int seg, Mat m) { moto::Mesh::body(st, fine > 1 ? std::max(8, seg * 3 / 4) : seg * 6 / 10, m); }
  void pipe(const std::vector<P3>& path, const std::function<double(double)>& r, int seg, Mat m) { if (fine > 1 || r(.5) > HAIR) moto::Mesh::pipe(path, r, seg, m); }
  void pipe(const std::vector<P3>& path, double r, int seg, Mat m) { if (fine > 1 || r > HAIR) moto::Mesh::pipe(path, r, seg, m); }
  void rod(P3 a, P3 b, double r, int seg, Mat m) { if (fine > 1 || r > HAIR) moto::Mesh::rod(a, b, r, seg, m); }
};
constexpr Mat TAN = (Mat)23, GLASS = (Mat)24, GREY = (Mat)25;   // (moto.gdshaderinc: the seat's second colour, a clear screen, unpainted plastic)
enum Look { CLASSIC = 0, CLASSIC_BOX, CLASSIC_SCREEN, MODERN, MODERN_BOX, MODERN_SCREEN, LOOKS };
TUNE(double, SCOOTER_GRIP_X, 0); TUNE(double, KICK_GRIP_X, 0);   // half the distance between the hands; 0: where the mount has them (wider needs saddleOf in cast_riders.cpp to follow)
TUNE(double, MODERN_SHARE, .55); TUNE(double, BOX_SHARE, .28); TUNE(double, SCREEN_SHARE, .14);
TUNE(double, CLASSIC_R, .205); TUNE(double, MODERN_R, .265); TUNE(double, KICK_R, .108);   // the wheels
TUNE(double, CLASSIC_FRONT, .515); TUNE(double, CLASSIC_REAR, -.665); TUNE(double, MODERN_FRONT, .60); TUNE(double, MODERN_REAR, -.70);   // the axles
inline double gripX(int kind, const twowheel::Mount& mt) { const double w = kind == twowheel::KICK_K ? (double)KICK_GRIP_X : (double)SCOOTER_GRIP_X; return w > 0 ? w : std::fabs(mt.grip.x); }
inline int lookOf(double id) { const double b = twowheel::hash01(id, 22); return (twowheel::hash01(id, 21) < MODERN_SHARE ? MODERN : CLASSIC) + (b < BOX_SHARE ? 1 : b < BOX_SHARE + SCREEN_SHARE ? 2 : 0); }
inline double wheelR(int kind, int look) { return kind == twowheel::KICK_K ? KICK_R : look >= MODERN ? MODERN_R : CLASSIC_R; }
inline const double PAINT_MODERN[7][3] = {{.90, .90, .88}, {.10, .10, .11}, {.36, .37, .39}, {.62, .63, .65}, {.12, .19, .36}, {.55, .07, .08}, {.20, .27, .25}};
inline const double* paintOf(int look, double id) { return look >= MODERN ? twowheel::pick(PAINT_MODERN, twowheel::hash01(id, 5)) : twowheel::paintOf(twowheel::VESPA_K, id); }

/** a small wheel: tyre, rim, `spokes` bars or (0) a pressed disc with five nuts and slots; brake: radius of a disc on the left, 0 none */
inline void wheel(Mesh& m, double z, double R, double tyre, double hw, int spokes, double brake, Mat rimM) {
  m.ay = R; m.az = z; const P3 o{0, R, z}, X{1, 0, 0}; const double rim = R - tyre, w = hw * .74, hub = std::min(.05, R * .3); std::vector<std::pair<double, double>> t; const int n = m.sides(8);
  for (int k = 0; k <= n; k++) { const double a = M_PI * (-.1 + 1.2 * k / n), s = std::sin(a); t.push_back({-hw * std::cos(a), rim + tyre * (s > 0 ? .72 * s + .28 * std::sqrt(s) : s * .3)}); } m.lathe(o, X, t, 32, moto::RUBBER);
  if (m.fine > 1) for (double x : {-.4, .4}) m.lathe(o, X, {{x * hw - .002, R * .985}, {x * hw + .002, R * .985}}, 32, moto::BLACK);
  const double d = tyre * .22; if (m.fine < 2) m.lathe(o, X, {{-w, rim + d}, {-w * .5, rim - d * 1.8}, {w * .5, rim - d * 1.8}, {w, rim + d}}, 32, spokes ? rimM : moto::CHROME); else m.lathe(o, X, {{-w, rim + d}, {-w - .003, rim}, {-w * .8, rim - d}, {-w * .3, rim - d * 1.8}, {w * .3, rim - d * 1.8}, {w * .8, rim - d}, {w + .003, rim}, {w, rim + d}}, 32, spokes ? rimM : moto::CHROME);
  m.lathe(o, X, {{-hw * .95, 0}, {-hw * .95, hub * .55}, {-hw * .5, hub}, {hw * .5, hub}, {hw * .95, hub * .55}, {hw * .95, 0}}, 14, moto::CAST, m.fine > 1); if (m.fine > 1) m.lathe(o, X, {{-hw * 1.25, 0}, {-hw * 1.25, .01}, {hw * 1.25, .01}, {hw * 1.25, 0}}, 8, moto::CHROME, true);
  if (spokes) for (int k = 0; k < spokes; k++) { const double a = 2 * M_PI * k / spokes, b = a + .22; m.pipe({o + P3{0, std::sin(a) * hub * .8, std::cos(a) * hub * .8}, o + P3{0, std::sin(b) * (rim - d), std::cos(b) * (rim - d)}}, [&](double q) { return R * (.075 - .022 * q); }, 8, rimM); }
  else { m.lathe(o, X, {{-w * .5, hub * .9}, {-w * .72, rim * .62}, {-w * .45, rim * .8}, {-w * .5, rim - d}}, 28, rimM); m.lathe(o, X, {{w * .5, hub * .9}, {w * .72, rim * .62}, {w * .45, rim * .8}, {w * .5, rim - d}}, 28, rimM);
    for (int k = 0; k < 5; k++) for (double s : {-1.0, 1.0}) { const double a = 2 * M_PI * k / 5; if (m.fine > 1) m.lathe(o + P3{s * w * .62, std::sin(a) * rim * .48, std::cos(a) * rim * .48}, {s, 0, 0}, {{0, .009}, {.009, .008}, {.01, 0}}, 6, moto::CHROME); m.lathe(o + P3{s * w * .5, std::sin(a + .63) * rim * .8, std::cos(a + .63) * rim * .8}, {s, 0, 0}, {{0, rim * .1}, {.004, rim * .09}, {.0045, 0}}, 8, moto::BLACK); } }
  if (brake > 0) { const P3 q = o + P3{-hw * 1.05, 0, 0}; m.lathe(q, X, {{-.002, brake * .62}, {-.002, brake}, {.002, brake}, {.002, brake * .62}, {-.002, brake * .62}}, 28, moto::CHROME, true); m.lathe(q, X, {{-.003, hub * .5}, {-.003, brake * .66}, {.003, brake * .66}, {.003, hub * .5}}, 10, moto::BLACK, true); }
  if (m.fine > 1) m.rod(o + P3{w * .5, rim - d, 0}, o + P3{w * .9, rim - d * 2.4, 0}, .004, 5, moto::BLACK);   // the valve
  m.ay = m.az = 0;
}
/** a bent panel: at each station a place on the middle line, half its width, how far its edges sweep back (along -z) and how round the sweep is; thick t. rim: also its edge trim */
struct Rib { double y, z, w, back, pow = 2.2; };
inline std::vector<Rib> ribs(const Mesh& m, const std::vector<Rib>& k) { std::vector<P3> a, b; for (auto& q : k) { a.push_back({q.w, q.y, q.z}); b.push_back({q.back, q.pow, 0}); } const int per = m.fine > 1 ? 4 : 1; const auto A = Mesh::curve(a, per), B = Mesh::curve(b, per); std::vector<Rib> o; for (size_t i = 0; i < A.size(); i++) o.push_back({A[i].y, A[i].z, std::max(.002, A[i].x), B[i].x, B[i].y}); return o; }
inline P3 onRib(const Rib& q, double u) { return {q.w * u, q.y, q.z - q.back * std::pow(std::fabs(u), q.pow)}; }
inline void panel(Mesh& m, const std::vector<Rib>& k, double t, Mat mat) {
  const auto r = ribs(m, k); const int c = m.fine > 1 ? 11 : 5, rows = (int)r.size(); std::vector<P3> n((size_t)(rows * c)), g; const auto at = [&](int i, int j) { return onRib(r[(size_t)std::clamp(i, 0, rows - 1)], -1 + 2.0 * std::clamp(j, 0, c - 1) / (c - 1)); };
  for (int i = 0; i < rows; i++) for (int j = 0; j < c; j++) n[(size_t)(i * c + j)] = moto::unit(cross(at(i, j + 1) - at(i, j - 1), at(i + 1, j) - at(i - 1, j)));
  for (double s : {-.5, .5}) { g.clear(); for (int i = 0; i < rows; i++) for (int j = 0; j < c; j++) g.push_back(at(i, j) + n[(size_t)(i * c + j)] * (s * t)); m.sheet(g, rows, c, false, mat); }
  g.clear(); std::vector<std::pair<int, int>> e; for (int i = 0; i < rows; i++) e.push_back({i, 0}); for (int j = 1; j < c; j++) e.push_back({rows - 1, j}); for (int i = rows - 2; i >= 0; i--) e.push_back({i, c - 1}); for (int j = c - 2; j >= 1; j--) e.push_back({0, j});
  for (double s : {-.5, .5}) for (auto& q : e) g.push_back(at(q.first, q.second) + n[(size_t)(q.first * c + q.second)] * (s * t)); m.sheet(g, 2, (int)e.size(), true, mat);
}
inline void rim(Mesh& m, const std::vector<Rib>& k, double r, Mat mat) { const auto q = ribs(m, k); std::vector<P3> p; for (auto& a : q) p.push_back(onRib(a, 1)); for (double u : {.6, .2, -.2, -.6}) p.push_back(onRib(q.back(), u)); for (size_t i = q.size(); i-- > 0;) p.push_back(onRib(q[i], -1)); m.pipe(p, r, 5, mat); }
/** both sides of a thing built for the right one */
template <class F> inline void both(F f) { f(1.0); f(-1.0); }

inline void bars(Mesh& m, double gx, const P3& g, double lx, double r, Mat arm, const P3& hub) {   // the grips with their levers, switches and bar ends; the arms from the headset at hub
  const double in = std::max(.095, gx - .055), out = gx + .06;
  both([&](double s) {
    m.pipe({{s * lx, hub.y, hub.z}, {s * (lx + in) / 2, (hub.y + g.y) / 2, (hub.z + g.z) / 2}, {s * in, g.y, g.z}}, [r](double t) { return r * (1 - .3 * t); }, 12, arm);
    m.rod({s * in, g.y, g.z}, {s * out, g.y, g.z}, .0168, 12, moto::RUBBER); m.disc({s * out, g.y, g.z}, {s, 0, 0}, .019, .012, 10, moto::CHROME); if (m.fine > 1) for (int k = 1; k < 4; k++) m.lathe({s * (in + (out - in) * k / 4), g.y, g.z}, {1, 0, 0}, {{-.004, .0165}, {0, .0182}, {.004, .0165}}, 10, moto::RUBBER);
    m.pipe(Mesh::curve({{s * (in - .012), g.y - .004, g.z + .024}, {s * (in + .03), g.y - .008, g.z + .05}, {s * (out + .004), g.y - .014, g.z + .044}}, m.fine > 1 ? 4 : 2), .0045, 6, moto::CHROME);
  });
}
inline void mirrors(Mesh& m, const P3& from, const P3& to, double rx, double ry, Mat stem, Mat shell) {
  both([&](double s) { const P3 a{s * from.x, from.y, from.z}, c{s * to.x, to.y, to.z}; m.pipe(Mesh::curve({a, a + P3{s * .012, (to.y - from.y) * .45, .035}, c + P3{0, -.03, .02}, c + P3{0, 0, .012}}, m.fine > 1 ? 4 : 2), .005, 6, stem);
    m.ball(c + P3{0, 0, .008}, 1, shell, 14, {rx, ry, .016}); std::vector<P3> g; const int n = m.sides(18); for (double k : {1e-3, .9}) for (int q = 0; q < n; q++) { const double t = 2 * M_PI * q / n; g.push_back(c + P3{std::cos(t) * rx * k, std::sin(t) * ry * k, -.0125 + .004 * k}); } m.sheet(g, 2, n, true, moto::CHROME); });
}
inline void lamp(Mesh& m, P3 o, P3 d, double r, Mat glass, Mat ring = moto::CHROME) { d = moto::unit(d); m.lathe(o, d, {{-.02, r * .96}, {.0, r * 1.07}, {.012, r * 1.06}, {.012, r * .95}}, 22, ring); m.lathe(o, d, {{.008, r * .97}, {.018, r * .7}, {.024, r * .3}, {.025, 0}}, 22, glass); }
inline void box(Mesh& m, double x, double y, double z, double w, double h, double l, double sq, Mat mat, int seg = 12) { const double e = std::min({w, h, l}) * .35; m.body({{z - l, y, w - e, h - e, sq, x}, {z - l + e, y, w, h, sq, x}, {z + l - e, y, w, h, sq, x}, {z + l, y, w - e, h - e, sq, x}}, seg, mat); }
inline void spring(Mesh& m, P3 a, P3 b, double r, int turns, Mat mat) { const P3 d = b - a; m.rod(a, b, r * .38, 8, moto::CHROME); if (m.fine < 2) { m.rod(a + d * .15, a + d * .85, r * .95, 7, mat); return; } const P3 u = moto::unit(d), e = moto::unit(cross(u, {1, 0, 0})), f = cross(u, e); std::vector<P3> h; for (int k = 0; k <= turns * 7; k++) { const double t = (double)k / (turns * 7), an = 2 * M_PI * k / 7; h.push_back(a + d * (.12 + .76 * t) + (e * std::cos(an) + f * std::sin(an)) * r); } m.pipe(h, r * .17, 4, mat); }
inline void topBox(Mesh& m, double y, double z, Mat lid) {   // the case on the luggage rack, y its floor
  m.body({{z - .165, y + .075, .15, .06, 6}, {z - .14, y + .075, .19, .075, 6}, {z + .12, y + .075, .19, .075, 6}, {z + .15, y + .075, .16, .06, 6}}, 20, moto::BLACK); m.body({{z - .165, y + .20, .13, .05, 4}, {z - .13, y + .205, .19, .085, 4}, {z + .10, y + .215, .185, .095, 4}, {z + .15, y + .20, .14, .06, 4}}, 20, lid);
  m.body({{z - .175, y + .15, .11, .017, 6}, {z - .16, y + .15, .13, .02, 6}}, 14, moto::TAILLAMP); if (m.fine > 1) box(m, 0, y + .085, z - .17, .025, .02, .008, 5, moto::CHROME, 8);
}
inline void screen(Mesh& m, double y, double z, double h, double w, double lean) {   // a clear sheet on two stays, its edge bright
  const std::vector<Rib> k{{y, z, w * .72, .05}, {y + h * .25, z - lean * .2, w, .07}, {y + h * .7, z - lean * .65, w * .97, .075}, {y + h * .93, z - lean * .92, w * .72, .05}, {y + h, z - lean, w * .4, .015}}; panel(m, k, .003, GLASS); rim(m, k, .0028, GREY);
  both([&](double s) { m.pipe({{s * .075, y - .05, z - .06}, {s * .085, y + .02, z - .015}, {s * .09, y + h * .3, z - lean * .25 - .012}}, .0045, 6, moto::BLACK); m.disc({s * .09, y + h * .3, z - lean * .25 - .012}, {0, 0, 1}, .013, .022, 8, moto::CHROME); });
}

inline void classic(Mesh& m, const twowheel::Mount& mt, int extra) {
  using namespace moto; const twowheel::VespaC v; const double seat = v.seat, sz = v.seatZ, fl = v.floor, R = CLASSIC_R, F = CLASSIC_FRONT, B = CLASSIC_REAR, gx = gripX(twowheel::VESPA_K, mt); const P3 g{0, mt.grip.y, mt.grip.z}; const bool near = m.fine > 1;
  wheel(m, F, R, .062, .048, 0, 0, CAST); wheel(m, B, R, .062, .05, 0, 0, CAST);
  // the shell: the middle under the seat falling to the floor, a cowl each side, its chrome strip and the slots of the engine's side
  m.body({{B - .275, .53, .035, .05, 2.2}, {B - .245, .54, .10, .10, 2.4}, {B - .10, .565, .135, .135, 2.8}, {sz - .10, .58, .135, .14, 3.2}, {sz + .14, .565, .125, .145, 3.4}, {sz + .20, .50, .12, .17, 3.4}, {sz + .235, .40, .12, .095, 3.6}, {sz + .28, .325, .13, .035, 4}}, 28, PAINT);
  both([&](double s) {
    m.body({{B - .245, .53, .008, .012, 2, s * .10}, {B - .225, .52, .034, .052, 2, s * .115}, {B - .17, .495, .062, .10, 2.05, s * .13}, {B - .05, .455, .090, .155, 2.15, s * .145}, {B + .10, .44, .097, .168, 2.2, s * .147}, {B + .27, .445, .086, .148, 2.15, s * .14}, {sz + .05, .455, .058, .10, 2.05, s * .125}, {sz + .125, .465, .030, .05, 2, s * .11}, {sz + .15, .47, .008, .012, 2, s * .10}}, 26, PAINT);
    m.pipe(Mesh::curve({{s * .188, .487, B - .17}, {s * .2365, .458, B - .05}, {s * .2455, .445, B + .10}, {s * .2275, .447, B + .27}, {s * .184, .456, sz + .05}}, near ? 5 : 2), .0048, 6, CHROME);
    m.ball({s * .15, .535, B - .213}, .024, AMBER, 12, {1.1, .9, .8});
    m.pipe({{s * .12, fl - .02, sz + .24}, {s * .13, .25, sz + .1}, {s * .11, .24, B + .12}}, .012, 6, BLACK);
  });
  if (near) for (int k = 0; k < 6; k++) { const double z = B + .015 + k * .032; m.body({{z - .006, .535, .004, .030, 3, .2245 - std::fabs(k - 2.8) * .002}, {z + .006, .535, .004, .030, 3, .2245 - std::fabs(k - 2.8) * .002}}, 8, BLACK); }
  // the floor bent up into the front shield, its bright edge, rubber strips
  const std::vector<Rib> sh{{fl - .012, sz + .06, .145, 0}, {fl - .010, sz + .17, .185, 0}, {fl - .010, .10, .195, 0}, {fl + .006, .19, .20, .004}, {fl + .07, .275, .205, .02}, {fl + .20, .322, .215, .05}, {fl + .38, .318, .222, .072}, {fl + .56, .284, .212, .074}, {fl + .69, .250, .175, .056}, {fl + .755, .228, .10, .02}}; panel(m, sh, .010, PAINT); rim(m, sh, .0065, CHROME);
  for (double x : {-.15, -.10, -.05, 0.0, .05, .10, .15}) if (near || std::fabs(x) == .10) { m.pipe({{x, fl - .002, sz + .20}, {x, fl - .002, .10}, {x, fl + .010, .165}}, .0052, 5, RUBBER); }
  m.body({{sz + .10, fl - .05, .07, .035, 4}, {.18, fl - .045, .06, .035, 4}, {.24, fl - .01, .03, .02, 3}}, 12, BLACK);   // the spine under the floor
  // the nose over the steering column, badge, horn grille, a glove box with its lock
  m.pipe(Mesh::curve({{0, fl + .74, .222}, {0, fl + .62, .262}, {0, fl + .42, .328}, {0, fl + .24, .382}, {0, fl + .10, .418}}, near ? 5 : 2), [](double t) { return .026 + .015 * std::sin(std::min(1.0, t * 1.25) * M_PI * .5); }, 16, PAINT); m.lathe({0, fl + .565, .312}, {0, .3, 1}, {{0, .022}, {.008, .021}, {.011, 0}}, 14, CHROME);
  if (near) for (int k = 0; k < 5; k++) box(m, 0, fl + .44 - k * .015, .361 + k * .0045, .019, .0036, .006, 4, k % 2 ? BLACK : CHROME, 6);
  box(m, 0, fl + .43, .258, .12, .115, .055, 5, PAINT, 18); m.disc({0, fl + .50, .200}, {0, 0, -1}, .011, .008, 10, CHROME); m.pipe({{-.02, fl + .60, .23}, {-.02, fl + .60, .175}, {.02, fl + .60, .175}, {.02, fl + .60, .23}}, .004, 5, CHROME);
  // column, one-sided link, drum, spring, the front mudguard with its crest
  const P3 top{0, g.y - .04, .175}, low{0, .44, F - .08}; m.rod({0, .60, .355}, low, .026, 10, BLACK); const P3 lk{.076, .33, F - .085}; m.pipe(Mesh::curve({low, {.045, .39, F - .078}, lk, {.076, .23, F - .055}}, near ? 4 : 2), .02, 10, CAST); m.pipe({{.076, .225, F - .06}, {.076, R, F}}, .017, 8, CAST); m.disc({.05, R, F}, {1, 0, 0}, .05, .035, 16, CAST); spring(m, {.088, .235, F - .005}, {.066, .40, F - .06}, .019, 6, CHROME);
  m.guard(R, F, R + .042, .083, .135, -.08, 2.85, PAINT); m.pipe({{0, R * 2 + .046, F + .045}, {0, R * 2 + .062, F - .02}, {0, R * 2 + .040, F - .11}}, [](double t) { return .007 + .003 * std::sin(t * M_PI); }, 8, CHROME);
  // headset with the lamp in it, speedometer, grips, mirrors
  m.pipe({{0, 1.0, .225}, top}, [](double t) { return .040 - .006 * t; }, 14, PAINT); m.body({{g.z - .045, g.y - .008, .05, .022, 2.6}, {g.z - .02, g.y - .004, .085, .036, 2.6}, {g.z + .035, g.y + .002, .092, .050, 2.5}, {g.z + .085, g.y - .004, .076, .064, 2.2}, {g.z + .115, g.y - .006, .069, .067, 2}}, 24, PAINT);
  lamp(m, {0, g.y - .006, g.z + .112}, {0, -.04, 1}, .062, HEADLAMP); m.lathe({0, g.y + .044, g.z + .015}, {0, .86, -.5}, {{-.02, .036}, {.008, .036}, {.011, .031}}, 18, CHROME); m.lathe({0, g.y + .044, g.z + .015}, {0, .86, -.5}, {{.009, .032}, {.0095, 0}}, 18, BLACK);
  bars(m, gx, g, .075, .024, PAINT, {0, g.y, g.z + .01}); mirrors(m, {std::max(.09, gx - .075), g.y + .01, g.z + .015}, {gx + .075, g.y + .20, g.z + .02}, .052, .052, CHROME, CHROME); both([&](double s) { m.ball({s * .172, fl + .57, .222}, .021, AMBER, 12, {1.1, 1, .9}); });
  // the seat: a tan band under a dark cushion, piping between, the strap
  m.body({{sz - .345, seat - .062, .08, .026, 3}, {sz - .30, seat - .062, .118, .034, 3.4}, {sz - .02, seat - .066, .122, .034, 3.6}, {sz + .15, seat - .072, .095, .032, 3.2}, {sz + .205, seat - .075, .05, .024, 2.6}}, 24, TAN); m.body({{sz - .35, seat - .022, .08, .026, 2.8}, {sz - .30, seat - .012, .117, .036, 3}, {sz - .08, seat - .024, .124, .034, 3}, {sz + .06, seat - .028, .114, .034, 3}, {sz + .16, seat - .036, .086, .030, 2.8}, {sz + .212, seat - .048, .045, .022, 2.4}}, 26, LEATHER);
  both([&](double s) { m.pipe(Mesh::curve({{0, seat - .038, sz - .352}, {s * .09, seat - .038, sz - .342}, {s * .121, seat - .037, sz - .28}, {s * .126, seat - .046, sz - .02}, {s * .097, seat - .054, sz + .15}, {s * .046, seat - .058, sz + .212}, {0, seat - .058, sz + .222}}, near ? 4 : 1), .0045, 5, CHROME); }); m.body({{sz - .115, seat - .02, .127, .036, 3}, {sz - .08, seat - .022, .127, .036, 3}}, 16, TAN);
  // tail lamp, plate, rack
  const double tz = B - .262; box(m, 0, .585, tz + .012, .040, .034, .026, 4, CHROME, 14); m.body({{tz - .030, .585, .022, .018, 3}, {tz - .018, .585, .034, .027, 4}, {tz - .008, .585, .035, .028, 4}}, 14, TAILLAMP); box(m, 0, .455, tz + .01, .085, .062, .004, 9, PLATE, 16); m.pipe({{0, .53, tz + .03}, {0, .455, tz + .016}}, .008, 6, BLACK);
  const double ry = seat - .045, r0 = sz - .36, r1 = B - .30; both([&](double s) { m.pipe(Mesh::curve({{s * .085, .665, B - .02}, {s * .098, ry - .02, r0 + .01}, {s * .10, ry, r0 - .04}, {s * .10, ry, r1 + .04}, {s * .07, ry, r1}, {0, ry, r1 - .006}}, near ? 4 : 2), .0062, 7, CHROME); m.rod({s * .05, .63, B - .19}, {s * .06, ry, r1 + .10}, .0055, 6, CHROME); }); for (int k = 0; k < (near ? 5 : 3); k++) { const double x = (k / (near ? 4.0 : 2.0) - .5) * .15; m.rod({x, ry + .003, r0 - .03}, {x, ry + .003, r1 + .006}, .0045, 6, CHROME); }
  // engine and arm, silencer, stand, kick lever
  m.body({{B - .06, R + .005, .035, .06, 3, .085}, {B + .06, R + .02, .045, .085, 3.4, .09}, {B + .20, .25, .045, .065, 3.4, .075}, {B + .30, .27, .03, .04, 3, .05}}, 18, CAST); m.body({{B - .19, .145, .045, .035, 3, .06}, {B - .14, .15, .075, .05, 3.6, .05}, {B + .17, .165, .075, .05, 3.6, .04}, {B + .22, .175, .05, .035, 3, .04}}, 16, BLACK); m.rod({.085, .145, B - .18}, {.09, .135, B - .27}, .0125, 8, CHROME);
  m.pipe(Mesh::curve({{.12, .27, B + .20}, {.15, .275, B + .22}, {.158, .34, B + .30}, {.175, .345, B + .31}}, near ? 3 : 1), .007, 6, CHROME); both([&](double s) { m.pipe(Mesh::curve({{s * .06, .245, sz + .13}, {s * .11, .20, sz + .02}, {s * .135, .155, sz - .10}, {s * .165, .15, sz - .13}}, near ? 3 : 1), .0085, 6, CHROME); });
  if (extra == 1) topBox(m, ry + .008, r0 - .175, PAINT); if (extra == 2) screen(m, g.y + .07, g.z + .13, .44, .235, .17);
}

inline void modern(Mesh& m, const twowheel::Mount& mt, int extra) {
  using namespace moto; const twowheel::VespaC v; const double seat = v.seat, sz = v.seatZ, fl = v.floor, R = MODERN_R, F = MODERN_FRONT, B = MODERN_REAR, gx = gripX(twowheel::VESPA_K, mt); const P3 g{0, mt.grip.y, mt.grip.z}; const bool near = m.fine > 1;
  wheel(m, F, R, .066, .046, 5, .115, BLACK); wheel(m, B, R, .068, .055, 5, 0, BLACK);
  // tail: painted sides over a dark belly, rising to the rear, the seat in two steps
  m.body({{B - .235, .745, .05, .025, 3}, {B - .17, .735, .105, .05, 3.2}, {B + .02, .69, .15, .088, 3.2}, {sz - .10, .655, .165, .105, 3}, {sz + .12, .61, .15, .135, 3}, {sz + .20, .56, .13, .135, 3}, {sz + .235, .49, .12, .11, 3}}, 28, PAINT); m.body({{B + .10, .56, .10, .06, 3.4}, {B + .20, .50, .135, .13, 3.6}, {sz + .04, .46, .145, .16, 3.8}, {sz + .20, .40, .14, .12, 3.8}, {sz + .28, .325, .13, .045, 4}}, 22, GREY);
  both([&](double s) { m.pipe(Mesh::curve({{s * .11, .735, B - .15}, {s * .155, .70, B + .02}, {s * .168, .655, sz - .10}, {s * .152, .60, sz + .12}, {s * .125, .52, sz + .22}}, near ? 5 : 2), .0042, 6, BLACK); if (near) for (int k = 0; k < 4; k++) m.body({{sz - .10 + k * .042, .47, .004, .035, 4, s * .143}, {sz - .082 + k * .042, .48, .004, .035, 4, s * .143}}, 8, BLACK); });
  m.body({{sz - .40, seat + .028, .07, .03, 3}, {sz - .34, seat + .03, .118, .042, 3.2}, {sz - .20, seat + .012, .13, .05, 3.2}, {sz - .145, seat - .032, .135, .045, 3.2}, {sz + .04, seat - .04, .125, .045, 3.2}, {sz + .16, seat - .055, .085, .04, 2.8}, {sz + .22, seat - .075, .045, .028, 2.4}}, 28, LEATHER);
  if (near) both([&](double s) { m.pipe(Mesh::curve({{s * .118, seat + .036, sz - .33}, {s * .131, seat + .016, sz - .20}, {s * .1365, seat - .026, sz - .14}, {s * .1265, seat - .032, sz + .04}, {s * .085, seat - .046, sz + .16}}, 4), .0032, 5, TAN); });
  // floor and knee shield in grey, the painted front over it, sharp down the middle
  const std::vector<Rib> in{{fl - .015, sz + .10, .15, 0}, {fl - .010, sz + .19, .20, 0}, {fl - .010, .10, .205, 0}, {fl + .004, .19, .205, 0}, {fl + .08, .255, .20, -.01}, {fl + .30, .268, .20, .0}, {fl + .55, .245, .185, .01}, {fl + .73, .222, .13, .01}}; panel(m, in, .018, GREY); both([&](double s) { m.body({{sz + .12, fl - .05, .02, .03, 3, s * .15}, {.02, fl - .045, .026, .034, 3.4, s * .178}, {.20, fl - .025, .02, .04, 3, s * .178}, {.27, fl + .02, .01, .03, 3, s * .16}}, 12, PAINT); });
  if (near) both([&](double s) { for (int k = 0; k < 5; k++) m.rod({s * .04, fl + .001, -.01 + k * .035}, {s * .16, fl + .001, -.01 + k * .035}, .0045, 5, RUBBER); });
  panel(m, {{fl + .16, .375, .06, .04, 1.3}, {fl + .24, .425, .13, .10, 1.3}, {fl + .36, .448, .20, .15, 1.4}, {fl + .52, .415, .225, .155, 1.5}, {fl + .68, .335, .19, .105, 1.6}, {fl + .775, .268, .12, .05, 1.8}}, .012, PAINT);
  m.body({{.23, fl + .40, .165, .28, 3}, {.285, fl + .41, .14, .25, 2.6}, {.36, fl + .39, .08, .15, 2.2}}, 18, GREY); m.body({{.24, fl + .10, .14, .09, 3}, {.285, fl + .12, .10, .07, 3}}, 14, GREY);
  // lamps in the front: two eyes, indicators under them, a grille
  both([&](double s) { m.body({{.300, fl + .515, .046, .026, 2.2, s * .125}, {.375, fl + .498, .066, .042, 2.2, s * .096}, {.420, fl + .484, .026, .018, 2.1, s * .060}}, 18, HEADLAMP); m.pipe(Mesh::curve({{s * .030, fl + .445, .430}, {s * .10, fl + .450, .388}, {s * .185, fl + .515, .302}}, near ? 4 : 2), .0065, 6, BLACK); m.pipe(Mesh::curve({{s * .196, fl + .42, .312}, {s * .212, fl + .49, .283}, {s * .207, fl + .57, .262}}, 3), [](double t) { return .012 - .006 * t; }, 8, AMBER); });
  for (int k = 0; k < (near ? 4 : 2); k++) box(m, 0, fl + .385 - k * .026, .446 - k * .003, .050 - k * .006, .005, .008, 5, BLACK, 8); m.lathe({0, fl + .455, .434}, {0, .2, 1}, {{0, .02}, {.006, .019}, {.008, 0}}, 14, CHROME);
  // fork, caliper, mudguard
  const P3 hd{0, .60, F - .20}, ax{0, R, F}; const P3 dn = unit(ax - hd); both([&](double s) { const P3 o{s * .068, 0, 0}; m.rod(hd + o, ax + o - dn * .20, .016, 10, CHROME); m.pipe({ax + o - dn * .23, ax + o - dn * .21, ax + o - dn * .03, ax + o + dn * .02}, [](double t) { return t > .9 ? .017 : .0225; }, 10, BLACK); m.pipe({ax + o - dn * .12, {s * .06, R + .19, F - .055}, {s * .045, R + R + .03, F - .03}}, .008, 6, BLACK); }); box(m, -.066, R + .075, F - .075, .018, .032, .026, 4, CAST, 10); m.rod(hd - dn * .16, hd + dn * .03, .03, 10, BLACK); box(m, 0, hd.y - .015, hd.z + .005, .09, .02, .035, 4, BLACK, 12);
  m.guard(R, F, R + .025, .062, .045, .35, 2.75, PAINT); m.guard(R, B, R + .03, .072, .05, 1.1, 2.55, GREY);
  // handlebar: a cowl with the dash, switches, mirrors
  m.pipe({{0, fl + .70, .225}, {0, g.y - .02, g.z + .02}}, .034, 12, GREY); m.body({{g.z - .055, g.y + .006, .06, .018, 3}, {g.z - .02, g.y + .006, .098, .036, 3}, {g.z + .05, g.y + .008, .10, .046, 2.8}, {g.z + .10, g.y + .0, .07, .034, 2.4}, {g.z + .125, g.y - .006, .03, .014, 2}}, 24, PAINT); box(m, 0, g.y + .036, g.z - .012, .062, .012, .032, 4, BLACK, 14); bars(m, gx, g, .08, .022, BLACK, {0, g.y, g.z + .01}); both([&](double s) { box(m, s * std::max(.095, gx - .065), g.y, g.z, .014, .022, .024, 4, BLACK, 10); });
  mirrors(m, {std::max(.095, gx - .068), g.y + .015, g.z + .01}, {gx + .10, g.y + .185, g.z + .03}, .070, .042, BLACK, BLACK);
  // tail lamp, indicators, plate on its arm, grab rail
  const double tz = B - .235; m.body({{tz - .022, .748, .045, .014, 3}, {tz - .008, .748, .078, .022, 3}, {tz + .035, .745, .092, .027, 3}}, 16, TAILLAMP); both([&](double s) { m.ball({s * .105, .74, tz + .042}, .02, AMBER, 10, {1.1, .8, 1.3}); m.pipe(Mesh::curve({{s * .125, .765, sz - .24}, {s * .15, .80, sz - .32}, {s * .14, .825, B - .12}, {s * .08, .83, B - .22}, {0, .83, B - .235}}, near ? 4 : 2), .0105, 8, GREY); });
  m.pipe(Mesh::curve({{0, .70, B - .12}, {0, .64, B - .22}, {0, .53, B - .29}}, 3), [](double t) { return .03 - .012 * t; }, 8, BLACK); box(m, 0, .515, B - .30, .085, .062, .004, 9, PLATE, 16); if (near) m.disc({0, .435, B - .296}, {0, 0, -1}, .02, .006, 10, TAILLAMP);
  // belt case on the left, the brake drum, silencer on the right, springs, stand
  m.body({{B - .10, R + .0, .035, .085, 2.6, -.105}, {B - .02, R + .005, .046, .108, 3, -.11}, {B + .20, R + .03, .046, .085, 3.4, -.11}, {B + .36, R + .05, .04, .10, 3, -.105}, {B + .43, R + .05, .025, .07, 2.6, -.10}}, 22, CAST); m.lathe({-.154, R + .035, B + .30}, {-1, 0, 0}, {{0, .062}, {.01, .058}, {.014, .04}, {.015, 0}}, 18, BLACK); m.body({{B + .16, .31, .08, .07, 3.4}, {B + .36, .33, .09, .09, 3.4}, {B + .44, .33, .06, .06, 3}}, 14, CAST);
  m.pipe(Mesh::curve({{.05, .26, B + .40}, {.10, .20, B + .34}, {.125, .22, B + .22}, {.135, .255, B + .12}}, near ? 4 : 2), .015, 10, CHROME); { const P3 a{.137, .25, B + .16}, b{.155, .40, B - .22}, u = b - a; m.pipe({a, a + u * .06, a + u * .2, a + u * .85, a + u * .96, b}, [](double t) { return t < .1 ? .02 : t < .3 ? .045 : t < .7 ? .055 : t < .9 ? .052 : .034; }, 16, BLACK); m.pipe({a + u * .3 + P3{.012, .006, 0}, a + u * .8 + P3{.012, .006, 0}}, .049, 12, CAST); m.disc(b - unit(u) * .004, u, .022, .01, 10, CHROME); }
  both([&](double s) { spring(m, {s * .112, R + .03, B - .03}, {s * .105, .60, B + .055}, .024, 7, near ? CHROME : BLACK); m.pipe(Mesh::curve({{s * .06, .25, B + .40}, {s * .11, .20, B + .30}, {s * .14, .15, B + .20}, {s * .175, .145, B + .17}}, near ? 3 : 1), .009, 6, BLACK); });
  m.pipe({{.06, R, B}, {.09, R + .005, B + .02}, {.08, R + .05, B + .22}}, .018, 8, CAST);
  if (extra) { const double y = .845; box(m, 0, y, B - .10, .085, .012, .11, 5, BLACK, 14); m.rod({0, .77, B - .10}, {0, y, B - .10}, .03, 8, BLACK); if (extra == 1) topBox(m, y + .012, B - .105, PAINT); else screen(m, g.y + .05, g.z + .16, .50, .25, .20); }
}

inline void kick(Mesh& m, const twowheel::Mount& mt) {
  using namespace moto; const twowheel::KickC c; const double d = c.deck, R = KICK_R, A = c.axle + .02, gx = gripX(twowheel::KICK_K, mt); const P3 g{0, mt.grip.y, mt.grip.z}, ax{0, R, A}, u = unit(P3{0, g.y - .36, g.z - (A - .02)}); const bool near = m.fine > 1; const P3 neck{0, .36, A - .02}, hd = neck + u * .06;
  wheel(m, A, R, .034, .026, 5, 0, CAST); wheel(m, -A, R, .034, .026, 5, .055, CAST);
  // deck: a painted tray with the battery under it, grip on top, bright side rails
  m.body({{-.33, d - .032, .055, .018, 5}, {-.29, d - .030, .076, .026, 7}, {.19, d - .030, .076, .026, 7}, {.235, d - .026, .055, .022, 5}}, 20, PAINT); m.body({{-.25, d - .060, .05, .012, 5}, {-.22, d - .062, .062, .016, 6}, {.13, d - .062, .062, .016, 6}, {.16, d - .060, .05, .012, 5}}, near ? 14 : 10, BLACK); m.body({{-.30, d - .005, .050, .004, 7}, {-.27, d - .004, .068, .004, 9}, {.18, d - .004, .068, .004, 9}, {.215, d - .005, .050, .004, 7}}, near ? 16 : 12, RUBBER);
  if (near) for (int k = 0; k < 9; k++) m.rod({-.05, d - .001, -.24 + k * .05}, {.05, d - .001, -.215 + k * .05}, .0016, 4, RUBBER);
  both([&](double s) { m.pipe({{s * .0775, d - .026, -.27}, {s * .0775, d - .026, .17}}, .0055, 6, CAST); if (near) box(m, s * .079, d - .030, -.10, .002, .006, .035, 5, AMBER, 8);
    m.pipe({{s * .042, d - .035, -.28}, {s * .042, R + .004, -A + .04}, {s * .040, R, -A - .012}}, [](double t) { return .0125 - .003 * t; }, 8, BLACK); if (near) m.disc({s * .046, R, -A}, {s, 0, 0}, .011, .008, 6, CHROME); });
  // neck: from the deck up to the head tube, the folding joint with its lever and catch
  m.pipe(Mesh::curve({{0, d - .035, .20}, {0, d + .005, .27}, {0, .25, A - .085}, neck + u * -.01 + P3{0, 0, -.012}}, near ? 5 : 2), [](double t) { return .030 - .004 * t; }, 12, PAINT); m.rod(neck - u * .055, neck + u * .055, .0265, 14, BLACK); if (near) m.lathe(neck - u * .055, u, {{-.004, .02}, {.0, .031}, {.012, .031}, {.016, .026}}, 14, CHROME);
  box(m, 0, hd.y + .03, hd.z - .004, .034, .040, .030, 4, BLACK, 14); if (near) m.rod({-.042, hd.y + .015, hd.z + .002}, {.042, hd.y + .015, hd.z + .002}, .008, 8, CHROME); m.pipe(Mesh::curve({{.040, hd.y + .015, hd.z - .004}, {.043, hd.y + .06, hd.z - .034}, {.036, hd.y + .115, hd.z - .036}}, near ? 4 : 2), [](double t) { return .0065 + .002 * std::sin(t * 3.1); }, 7, CHROME);
  // fork legs, front mudguard
  both([&](double s) { m.pipe({neck - u * .05 + P3{s * .018, 0, 0}, {s * .040, .245, A - .004}, {s * .041, R - .004, A}}, [](double t) { return .014 - .003 * t; }, 9, BLACK); if (near) m.disc({s * .046, R, A}, {s, 0, 0}, .011, .008, 6, CHROME); if (near) box(m, s * .054, R + .045, A, .002, .018, .008, 4, AMBER, 6); }); box(m, 0, .255, A - .008, .044, .014, .022, 4, BLACK, 10);
  m.guard(R, A, R + .017, .037, .012, .55, 2.55, BLACK); m.guard(R, -A, R + .017, .038, .012, .75, 2.95, BLACK); m.pipe({{0, d - .015, -.29}, {0, R + R * .75, -A + R * .78}}, .012, near ? 8 : 6, BLACK);
  // stem with its plate and wire, lamp, bar, dash, brake lever, bell
  const double L = std::sqrt(dot(g - hd, g - hd)); m.pipe({hd + u * .03, hd + u * .1, g - u * .10, g}, [](double t) { return .0235 - .0035 * t; }, 14, PAINT); if (near) m.lathe(hd + u * (L * .97 - .03), u, {{0, .021}, {.002, .027}, {.028, .027}, {.03, .021}}, 12, BLACK);
  const P3 q = hd + u * (L * .55); box(m, 0, q.y, q.z - .022, .026, .045, .004, 6, PLATE, 12); if (near) { box(m, 0, q.y + .006, q.z - .0265, .017, .017, .0012, 9, BLACK, 8); m.pipe(Mesh::curve({{-.07, g.y - .01, g.z + .02}, {-.045, g.y - .07, g.z + .055}, {-.02, g.y - .20, g.z + .045}, {-.026, q.y - .1, q.z + .02}, {-.028, .42, A - .002}, {-.05, .26, A + .01}, {-.045, R + .03, A}}, 5), .0032, 5, BLACK); }
  const P3 lp = hd + u * (L * .90) + P3{0, 0, .024}; box(m, 0, lp.y, lp.z + .004, .025, .023, .026, 3, BLACK, 14); lamp(m, {0, lp.y, lp.z + .030}, {0, -.08, 1}, .019, HEADLAMP, BLACK);
  m.pipe(Mesh::curve({{-gx - .05, g.y, g.z}, {-gx * .4, g.y + .002, g.z + .004}, {gx * .4, g.y + .002, g.z + .004}, {gx + .05, g.y, g.z}}, 3), .0112, 10, BLACK); box(m, 0, g.y + .010, g.z + .002, .030, .014, .034, 4, BLACK, 14); if (near) box(m, 0, g.y + .0245, g.z - .003, .021, .0014, .020, 5, GREY, 10);
  both([&](double s) { m.rod({s * (gx - .052), g.y, g.z}, {s * (gx + .058), g.y, g.z}, .0162, 12, RUBBER); m.disc({s * (gx + .058), g.y, g.z}, {s, 0, 0}, .0165, .006, 10, near ? CAST : BLACK); if (near) for (int k = 1; k < 5; k++) m.lathe({s * (gx - .052 + .11 * k / 5), g.y, g.z}, {1, 0, 0}, {{-.003, .016}, {0, .0175}, {.003, .016}}, 10, RUBBER); });
  if (near) box(m, -(gx - .07), g.y, g.z + .008, .012, .014, .018, 4, BLACK, 8); m.pipe(Mesh::curve({{-(gx - .07), g.y - .002, g.z + .024}, {-(gx - .03), g.y - .010, g.z + .046}, {-(gx + .045), g.y - .018, g.z + .038}}, near ? 4 : 2), .0042, 6, CAST); if (near) m.pipe({{gx - .07, g.y - .004, g.z - .012}, {gx - .064, g.y - .016, g.z - .030}}, .0075, 7, BLACK); if (near) m.ball({gx - .085, g.y + .02, g.z + .006}, .015, CHROME, 12, {1, .8, 1});
  // tail light, stand
  const double a = 2.45; m.body({{-A + std::cos(a) * (R + .02) - .016, R + std::sin(a) * (R + .02), .017, .012, 3}, {-A + std::cos(a) * (R + .02) + .004, R + std::sin(a) * (R + .02) + .004, .021, .015, 3}}, 12, TAILLAMP); if (near) m.pipe(Mesh::curve({{-.05, d - .06, -.10}, {-.075, d - .072, -.15}, {-.082, d - .068, -.235}}, 3), .006, 6, CAST);
}

/** kind: twowheel::KICK_K or VESPA_K; fine 2 near, 1 further off; look: Look, of a motor scooter */
inline moto::Mesh build(int kind, const twowheel::Mount& mt, int fine, int look = CLASSIC) { Mesh m; m.fine = fine; if (kind == twowheel::KICK_K) kick(m, mt); else if (look >= MODERN) modern(m, mt, look - MODERN); else classic(m, mt, look); return m; }

// ---- parked: a row of machines side by side (city_clutter.hpp's motoparking), in place of models.hpp motoParkingBuild; the same way of standing: heads along the row's own +x
TUNE(double, ROW_SCOOTERS, .72); TUNE(double, ROW_GAP, .12); TUNE(double, STAND_LEAN, .13);   // the share of scooters, of empty places; a motorcycle on its side stand
struct Row { double x = 0, z = 0, heading = 0, n = 0, seed = 0; };
struct Parked { double x, z, yaw, roll; int kind, look; const double* paint; double y = NAN; };   // y: the deck it stands on (beside_level.hpp); NAN: the ground
inline std::vector<Parked> parkedIn(const Row& q) {
  std::vector<Parked> o; const double c = std::cos(q.heading), s = std::sin(q.heading), L = q.n - 1; for (int i = 0; i < q.n; i++) {
    const double id = std::fmod(std::fabs(q.seed) * 11 + i, 4096), h = twowheel::hash01(id, 31); if (twowheel::hash01(id, 30) < ROW_GAP) continue; const int kind = h < ROW_SCOOTERS ? twowheel::VESPA_K : h < 1 - (1 - ROW_SCOOTERS) * .25 ? twowheel::MOTO_K : twowheel::CRUISER_K, look = lookOf(id);
    const double u = .98 + (twowheel::hash01(id, 32) - .5) * .16, w = i - L / 2 + (twowheel::hash01(id, 33) - .5) * .14; o.push_back({q.x + u * c + w * s, q.z - u * s + w * c, q.heading + M_PI / 2 + (twowheel::hash01(id, 34) - .5) * .16, kind == twowheel::VESPA_K ? 0 : (double)STAND_LEAN, kind, look, kind == twowheel::VESPA_K ? paintOf(look, id) : twowheel::paintOf((twowheel::Kind)kind, id)}); }
  return o;
}

}  // namespace scooters
}  // namespace geo
