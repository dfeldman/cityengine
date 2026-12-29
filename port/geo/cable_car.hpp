// cable_car.hpp -- the port's own San Francisco cable cars (the Powell single-ender, the California Street double-ender) in place of bart_trains.hpp's boxes, which stay for its tests and
// for the distance. +z ahead, metres, the rail at y = 0; the floor, benches, boards and poles stand where the TypeScript's do, so its passengers fit (people.hpp cable::seats).
#pragma once
#include <map>
#include <string>
#include "moto_mesh.hpp"

namespace geo {
namespace cablecar {
using namespace moto; using moto::P3; using moto::Mat; using moto::Mesh;
// materials after moto.hpp's own (shaders/moto.gdshaderinc)
constexpr Mat CREAM = (Mat)11, WOOD = (Mat)12, PALE = (Mat)13, BRASS = (Mat)14, BULB = (Mat)15, GOLD = (Mat)16, CANVAS = (Mat)17, ENAMEL = (Mat)19, PLANK = (Mat)20, IRON = (Mat)21, INK = (Mat)22;

struct Car : Mesh {
  static constexpr double FLOOR = .78, ROOF = 2.95;
  void quad(P3 a, P3 b, P3 c, P3 d, Mat m) { P3 n = moto::unit(moto::cross(b - a, d - a)); const uint32_t k = (uint32_t)v.size(); for (P3 p : {a, b, c, d}) v.push_back({{(float)p.x, (float)p.y, (float)p.z}, {(float)n.x, (float)n.y, (float)n.z}, {0, 0}, (uint8_t)m}); i.insert(i.end(), {k, k + 1, k + 2, k, k + 2, k + 3}); }
  void box(P3 c, P3 h, Mat m) { const auto p = [&](int x, int y, int z) { return P3{c.x + x * h.x, c.y + y * h.y, c.z + z * h.z}; }; for (int s : {-1, 1}) { quad(p(s, -1, -s), p(s, 1, -s), p(s, 1, s), p(s, -1, s), m); quad(p(-s, s, -1), p(-s, s, 1), p(s, s, 1), p(s, s, -1), m); quad(p(-s, -1, s), p(s, -1, s), p(s, 1, s), p(-s, 1, s), m); } }
  void pole(P3 a, P3 b, double r, Mat m, bool collars = true) { rod(a, b, r, 12, m); if (collars) for (double t : {.0, 1.0}) { const P3 c = a + (b - a) * t; disc(c + P3{0, t > .5 ? -.03 : 0, 0}, {0, 1, 0}, r * 1.7, .03, 12, BRASS); } }
  /** turns all laid since `from` end for end */
  void turn(size_t from) { for (size_t k = from; k < v.size(); k++) for (int a : {0, 2}) { v[k].p[a] = -v[k].p[a]; v[k].n[a] = -v[k].n[a]; } }

  // ---- lettering: strokes on a 4 x 6 grid
  static const std::vector<std::vector<std::array<double, 2>>>& strokes(char c) {
    using S = std::vector<std::vector<std::array<double, 2>>>; static const std::map<char, S> F = {
      {'A', {{{0, 0}, {2, 6}, {4, 0}}, {{.8, 2.2}, {3.2, 2.2}}}}, {'B', {{{0, 0}, {0, 6}, {2.8, 6}, {3.6, 5.2}, {3.6, 4}, {2.8, 3.2}, {0, 3.2}}, {{2.8, 3.2}, {4, 2.3}, {4, .9}, {3, 0}, {0, 0}}}}, {'C', {{{4, 5}, {3, 6}, {1, 6}, {0, 5}, {0, 1}, {1, 0}, {3, 0}, {4, 1}}}}, {'D', {{{0, 0}, {0, 6}, {2.6, 6}, {4, 4.6}, {4, 1.4}, {2.6, 0}, {0, 0}}}},
      {'E', {{{4, 0}, {0, 0}, {0, 6}, {4, 6}}, {{0, 3.1}, {3, 3.1}}}}, {'F', {{{0, 0}, {0, 6}, {4, 6}}, {{0, 3.1}, {3, 3.1}}}}, {'G', {{{4, 5}, {3, 6}, {1, 6}, {0, 5}, {0, 1}, {1, 0}, {3, 0}, {4, 1}, {4, 2.8}, {2.4, 2.8}}}}, {'H', {{{0, 0}, {0, 6}}, {{4, 0}, {4, 6}}, {{0, 3.1}, {4, 3.1}}}}, {'I', {{{2, 0}, {2, 6}}}}, {'K', {{{0, 0}, {0, 6}}, {{4, 6}, {0, 2.4}}, {{1.4, 3.6}, {4, 0}}}},
      {'L', {{{0, 6}, {0, 0}, {4, 0}}}}, {'M', {{{0, 0}, {0, 6}, {2, 2.6}, {4, 6}, {4, 0}}}}, {'N', {{{0, 0}, {0, 6}, {4, 0}, {4, 6}}}}, {'O', {{{1, 0}, {0, 1}, {0, 5}, {1, 6}, {3, 6}, {4, 5}, {4, 1}, {3, 0}, {1, 0}}}}, {'P', {{{0, 0}, {0, 6}, {3, 6}, {4, 5.2}, {4, 3.6}, {3, 2.8}, {0, 2.8}}}}, {'R', {{{0, 0}, {0, 6}, {3, 6}, {4, 5.2}, {4, 3.7}, {3, 2.9}, {0, 2.9}}, {{2.2, 2.9}, {4, 0}}}},
      {'S', {{{4, 5.1}, {3, 6}, {1, 6}, {0, 5.1}, {0, 4}, {1, 3.2}, {3, 2.8}, {4, 2}, {4, .9}, {3, 0}, {1, 0}, {0, .9}}}}, {'T', {{{0, 6}, {4, 6}}, {{2, 6}, {2, 0}}}}, {'U', {{{0, 6}, {0, 1}, {1, 0}, {3, 0}, {4, 1}, {4, 6}}}}, {'V', {{{0, 6}, {2, 0}, {4, 6}}}}, {'W', {{{0, 6}, {1, 0}, {2, 4}, {3, 0}, {4, 6}}}}, {'Y', {{{0, 6}, {2, 3}, {4, 6}}, {{2, 3}, {2, 0}}}},
      {'&', {{{4, 0}, {.8, 4.4}, {.8, 5.4}, {1.6, 6}, {2.4, 5.4}, {2.4, 4.6}, {0, 2}, {0, .8}, {1, 0}, {2.2, 0}, {4, 2.4}}}}, {'1', {{{1, 5}, {2, 6}, {2, 0}}}}, {'2', {{{0, 5}, {1, 6}, {3, 6}, {4, 5}, {4, 4}, {0, 0}, {4, 0}}}}, {'5', {{{4, 6}, {0, 6}, {0, 3.4}, {3, 3.4}, {4, 2.6}, {4, .9}, {3, 0}, {0, 0}}}}, {'6', {{{4, 5.2}, {3, 6}, {1, 6}, {0, 5}, {0, 1}, {1, 0}, {3, 0}, {4, 1}, {4, 2.5}, {3, 3.4}, {0, 3.2}}}}, {'.', {{{1.8, 0}, {2.2, 0}}}}, {' ', {}}};
    static const S none; const auto it = F.find(c); return it == F.end() ? none : it->second;
  }
  /** flat letters h high with their middle at `at`, reading along `right` as a picture of the bare mesh shows it; the game's world is mirrored, so they are laid the other way round */
  void text(const std::string& s, P3 at, P3 right, double h, Mat m, double weight = .16) {
    if (fine < 2) return; const double u = h / 6, adv = u * 5.6; right = moto::unit(right) * -1; const P3 up{0, 1, 0}, o = at - right * ((double)s.size() * adv / 2 - u * .8) - up * (h / 2);
    for (size_t k = 0; k < s.size(); k++) for (auto& l : strokes(s[k])) for (size_t q = 0; q + 1 < l.size(); q++) { const P3 a = o + right * (adv * (double)k + l[q][0] * u) + up * (l[q][1] * u), b = o + right * (adv * (double)k + l[q + 1][0] * u) + up * (l[q + 1][1] * u), d = moto::unit(b - a), w = moto::cross(moto::cross(right, up), d) * (h * weight / 2), e = d * (h * weight / 2); quad(a - w - e, b - w + e, b + w + e, a + w - e, m); }
  }
  /** a thin gold line round a rectangle on a side wall */
  void lining(double x, double y0, double y1, double z0, double z1, double w = .012) { if (fine < 2) return; const double s = x > 0 ? 1 : -1, X = x + s * .003; for (double y : {y0, y1}) quad({X, y - w / 2, z0}, {X, y + w / 2, z0}, {X, y + w / 2, z1}, {X, y - w / 2, z1}, GOLD); for (double z : {z0, z1}) quad({X, y0, z - w / 2}, {X, y1, z - w / 2}, {X, y1, z + w / 2}, {X, y0, z + w / 2}, GOLD); }
  /** a wall pierced by an arched opening. The wall runs along `d` from o, y0 to y1; the opening from a to b along it, from ys to yt at its crown, `rise` of that the arch */
  void arched(P3 o, P3 d, double len, double y0, double y1, double a, double b, double ys, double yt, double rise, double thick, Mat m) {
    const P3 n = moto::cross(d, {0, 1, 0}) * (thick / 2); const auto at = [&](double t, double y, int s) { P3 p = o + d * t + n * (double)s; p.y = y; return p; }; const int K = fine > 1 ? 10 : 4; const double c = (a + b) / 2, r = (b - a) / 2; const auto top = [&](double t) { const double u = std::clamp((t - c) / r, -1.0, 1.0); return yt - rise + rise * std::sqrt(std::max(0.0, 1 - u * u)); };
    for (int s : {-1, 1}) { quad(at(0, y0, s), at(a, y0, s), at(a, y1, s), at(0, y1, s), m); quad(at(b, y0, s), at(len, y0, s), at(len, y1, s), at(b, y1, s), m); if (ys > y0 + .001) quad(at(a, y0, s), at(b, y0, s), at(b, ys, s), at(a, ys, s), m); for (int k = 0; k < K; k++) { const double t0 = c - r * std::cos(M_PI * k / K), t1 = c - r * std::cos(M_PI * (k + 1) / K); quad(at(t0, top(t0), s), at(t1, top(t1), s), at(t1, y1, s), at(t0, y1, s), m); } }
    quad(at(a, ys, -1), at(a, ys, 1), at(b, ys, 1), at(b, ys, -1), m); for (double t : {a, b}) quad(at(t, ys, -1), at(t, ys, 1), at(t, yt - rise, 1), at(t, yt - rise, -1), m); for (int k = 0; k < K; k++) { const double t0 = c - r * std::cos(M_PI * k / K), t1 = c - r * std::cos(M_PI * (k + 1) / K); quad(at(t0, top(t0), -1), at(t0, top(t0), 1), at(t1, top(t1), 1), at(t1, top(t1), -1), m); }
    // the varnished sash in it: a slim frame, and a bar across the drop light
    if (fine > 1) { const P3 w = moto::unit(n) * .0; std::vector<P3> f; f.push_back(at(a + .018, ys, 0) + w); f.push_back(at(a + .018, yt - rise, 0)); for (int k = 1; k < K; k++) { const double t = c - (r - .018) * std::cos(M_PI * k / K); f.push_back(at(t, top(c + (t - c) * r / (r - .018)) - .018, 0)); } f.push_back(at(b - .018, yt - rise, 0)); f.push_back(at(b - .018, ys, 0)); pipe(f, .02, 6, WOOD); rod(at(a, ys + .02, 0), at(b, ys + .02, 0), .02, 6, WOOD); }
  }

  // ---- the parts
  void truck(double z) {
    for (double dz : {-.45, .45}) { ay = .28; az = z + dz; for (int s : {-1, 1}) { const P3 o{s * .72, .28, z + dz}, X{(double)s, 0, 0}; lathe(o, X, {{-.06, .30}, {-.03, .305}, {-.028, .28}, {.055, .272}, {.06, .235}, {.02, .23}, {.015, .1}, {.06, .085}, {.065, 0}}, 26, IRON, true); if (fine > 1) for (int k = 0; k < 6; k++) { const double a = M_PI * k / 3; rod(o + P3{s * .03, std::sin(a) * .08, std::cos(a) * .08}, o + P3{s * .03, std::sin(a) * .235, std::cos(a) * .235}, .02, 6, IRON); } } rod({-.72, .28, z + dz}, {.72, .28, z + dz}, .045, 10, IRON); ay = az = 0; }
    for (int s : {-1, 1}) { box({s * .86, .30, z}, {.03, .05, .72}, IRON); box({s * .86, .44, z}, {.025, .03, .55}, IRON); for (double dz : {-.45, .45}) { box({s * .885, .28, z + dz}, {.045, .075, .075}, IRON); disc({s * .925, .28, z + dz}, {(double)s, 0, 0}, .05, .02, 12, BRASS); } for (double dz : {-.18, .18}) for (int k = 0; k < (fine > 1 ? 5 : 1); k++) lathe({s * .86, .345 + k * .018, z + dz}, {0, 1, 0}, {{0, .045}, {.008, .056}, {.016, .045}}, 12, IRON); box({s * .72, .22, z}, {.05, .05, .1}, PLANK); rod({s * .86, .33, z - .7}, {s * .86, .33, z + .7}, .012, 6, IRON); }
    box({0, .42, z}, {.8, .05, .16}, IRON);
  }
  void slats(double x0, double x1, double y, double z0, double z1, int n, Mat m, double t = .012) { if (fine < 2) { box({(x0 + x1) / 2, y, (z0 + z1) / 2}, {std::fabs(x1 - x0) / 2, t, (z1 - z0) / 2}, m); return; } const double w = (x1 - x0) / n; for (int k = 0; k < n; k++) box({x0 + w * (k + .5), y, (z0 + z1) / 2}, {std::fabs(w) * .43, t, (z1 - z0) / 2}, m); }
  /** the side panels' shape: they swell from the step to the belt. How far in from `half` at height y */
  static double tuck(double y) { const double t = std::clamp((FLOOR + .25 - y) / .55, 0.0, 1.0); return .2 * t * t; }
  void sidePanel(int s, double half, double z0, double z1, double y0, double y1, Mat m) { const int n = fine > 1 ? 9 : 4; std::vector<P3> g; for (int k = 0; k <= n; k++) { const double y = y0 + (y1 - y0) * k / n; for (double z : {z0, z1}) g.push_back({s * (half - tuck(y)), y, z}); } sheet(g, n + 1, 2, false, m); }
  /** a bowed dash across an end at z, facing +z */
  void dash(double half, double z, double y0, double y1, double bow, Mat m, double off = 0) { const int c = fine > 1 ? 14 : 6, r = 3; for (double back : {0.0, -.035}) { std::vector<P3> g; for (int k = 0; k <= r; k++) for (int q = 0; q <= c; q++) { const double u = -1 + 2.0 * q / c; const double y = y0 + (y1 - y0) * k / r; g.push_back({u * half, y, z + bow * (1 - u * u) + off + back - .06 * tuck(y) / .2}); } sheet(g, r + 1, c + 1, false, back < 0 ? PLANK : m); if (off > 0) break; } }

  /** the open section, from `inner` to `end` ahead: benches back to back facing out, poles, the grip or not, the end's dash and windows */
  void open(double half, double inner, double end, const std::string& number, const std::string& line, bool grip) {
    const double gz = (inner + end) / 2, z0 = inner + .22, z1 = end - 1.12, F = FLOOR;
    // the benches: slats on iron ends, a curved slatted back
    for (int s : {-1, 1}) {
      slats(s * .13, s * .74, F + .455, z0, z1, 7, WOOD); for (int k = 0; k < (fine > 1 ? 6 : 1); k++) { const double t = fine > 1 ? k / 5.0 : .5; box({s * (.105 - .05 * t * t), F + .54 + .45 * t, (z0 + z1) / 2}, {.011, fine > 1 ? .035 : .24, (z1 - z0) / 2}, WOOD); }
      box({s * .70, F + .24, (z0 + z1) / 2}, {.012, .2, (z1 - z0) / 2 - .02}, PAINT); lining(s * .712, F + .1, F + .37, z0 + .08, z1 - .08);
      for (double z : {z0, (z0 + z1) / 2, z1}) { pipe(Mesh::curve({{s * .72, F, z}, {s * .72, F + .43, z}, {s * .74, F + .64, z}, {s * .5, F + .68, z}, {s * .1, F + .66, z}}, fine > 1 ? 4 : 1), .014, 8, z == (z0 + z1) / 2 ? BLACK : BRASS); box({s * .4, F + .43, z}, {.33, .02, .02}, BLACK); }
    }
    box({0, F + 1.02, (z0 + z1) / 2}, {.075, .018, (z1 - z0) / 2 + .02}, WOOD); slats(-half + .06, half - .06, F + .005, inner, end - .06, 16, PLANK, .008);
    // running boards on iron brackets, their brass edge
    for (int s : {-1, 1}) { slats(s * (half - .0), s * (half + .38), F - .235, inner, end - .15, 4, PLANK, .016); box({s * (half + .385), F - .235, gz - .08}, {.008, .02, (end - inner) / 2 - .08}, BRASS); for (int k = 0; k < 4; k++) { const double z = inner + .2 + (end - inner - .6) * k / 3; pipe({{s * (half - .1), F - .1, z}, {s * (half + .06), F - .26, z}, {s * (half + .36), F - .26, z}}, .014, 6, IRON); }
      box({s * (half - .02), F - .09, gz}, {.03, .085, (end - inner) / 2}, PAINT); lining(s * (half + .012), F - .145, F - .035, inner + .06, end - .1, .008);
      // poles and the rail over them
      for (double z : {end - .16, end - 1.0, (z0 + z1) / 2, inner + .14}) { pole({s * (half - .04), F, z}, {s * (half - .04), ROOF - .02, z}, .019, ENAMEL); disc({s * (half - .04), F + 1.1, z}, {0, 1, 0}, .026, .07, 12, BRASS); }
      rod({s * (half - .04), ROOF - .33, inner + .05}, {s * (half - .04), ROOF - .33, end - .16}, .015, 10, BRASS); box({s * (half - .02), ROOF - .1, gz}, {.028, .1, (end - inner) / 2}, CREAM); lining(s * (half + .009), ROOF - .17, ROOF - .03, inner + .05, end - .06, .008);
    }
    // the dash: livery below, cream above, lined; the lamp in the middle, the car's number under it
    dash(half - .02, end - .1, F - .28, F + .56, .13, PAINT); dash(half - .02, end - .1, F + .56, F + 1.08, .13, CREAM); dash(half - .02, end - .09, F + .545, F + .575, .13, GOLD, .006);
    { std::vector<P3> g; for (int q = 0; q <= 12; q++) { const double u = -1 + q / 6.0; g.push_back({u * half, F + 1.09, end - .1 + .13 * (1 - u * u)}); } pipe(g, .026, 8, WOOD); }
    text(number, {0, F + .2, end + .05}, {1, 0, 0}, .2, GOLD, .2);
    const P3 L{0, F + .8, end + .03}; lathe(L, {0, 0, 1}, {{-.02, .1}, {.03, .165}, {.10, .185}, {.13, .185}, {.135, .16}}, 28, BRASS); lathe(L, {0, 0, 1}, {{.125, .165}, {.145, .1}, {.15, 0}}, 28, HEADLAMP); lathe(L, {0, 0, 1}, {{.13, .19}, {.145, .185}, {.145, .165}}, 28, CHROME);
    for (int s : {-1, 1}) { const double zz = end - .1 + .13 * (1 - .36) + .012; const auto Z = [&](double x) { return end - .1 + .13 * (1 - (x / half) * (x / half)) + .022; }; (void)zz; quad({s * .34, F + .64, Z(.34)}, {s * .98, F + .64, Z(.98)}, {s * .98, F + 1.0, Z(.98)}, {s * .34, F + 1.0, Z(.34)}, s > 0 ? PAINT : INK); text(s > 0 ? "SAN FRANCISCO" : "CABLE CARS", {s * .66, F + .82, Z(.66) + .022}, {1, 0, -.13 * 2 * .66 * s / half}, s > 0 ? .065 : .085, s > 0 ? GOLD : CREAM, .17); }
    // the front windows: varnished posts, three lights, open; the board over them
    for (double x : {-half + .05, -.42, .42, half - .05}) box({x, (F + 1.1 + ROOF - .28) / 2, end - .1 + .1 * (1 - (x / half) * (x / half))}, {.032, (ROOF - .28 - F - 1.1) / 2, .03}, WOOD); box({0, ROOF - .28, end - .03}, {half - .02, .035, .045}, WOOD);
    box({0, ROOF - .12, end + .02}, {half - .1, .125, .03}, INK); quad({-half + .16, ROOF - .22, end + .055}, {half - .16, ROOF - .22, end + .055}, {half - .16, ROOF - .02, end + .055}, {-half + .16, ROOF - .02, end + .055}, PALE); text(line, {0, ROOF - .12, end + .062}, {1, 0, 0}, .115, INK, .18);
    // bumper, coupling, the wooden lifeguard over the rails
    box({0, F - .32, end + .02}, {.95, .05, .05}, IRON); box({0, F - .33, end + .1}, {.09, .045, .08}, IRON); for (int k = 0; k < (fine > 1 ? 9 : 1); k++) { const double x = fine > 1 ? -.8 + k * .2 : 0; box({x, .24, end - .12}, {fine > 1 ? .055 : .8, .11, .02}, PLANK); } for (int s : {-1, 1}) rod({s * .7, F - .3, end - .2}, {s * .7, .28, end - .13}, .014, 6, IRON);
    // the gripman's stand
    if (grip) {
      box({.0, F + .03, end - .72}, {.22, .03, .3}, IRON); for (double x : {-.05, .05}) { pipe({{x, F, end - .82}, {x, F + .55, end - .80}, {x, F + 1.38, end - .70 - (x > 0 ? .05 : 0)}}, .017, 10, x > 0 ? BRASS : IRON); rod({x - .035, F + 1.38, end - .70 - (x > 0 ? .05 : 0)}, {x + .035, F + 1.38, end - .70 - (x > 0 ? .05 : 0)}, .018, 10, BRASS); }
      { std::vector<P3> q; for (int k = 0; k <= 8; k++) { const double a = -.9 + 1.3 * k / 8; q.push_back({.09, F + .15 + .42 * std::cos(a), end - .8 + .42 * std::sin(a)}); } pipe(q, .012, 6, BRASS); }
      for (double x : {-.42, .42}) { pipe({{x, F, end - .55}, {x, F + .5, end - .57}, {x, F + 1.12, end - .5}}, .014, 8, IRON); ball({x, F + 1.14, end - .5}, .028, WOOD, 10); } box({-.2, F + .06, end - .45}, {.05, .015, .09}, BRASS);
    }
    for (double z : {end - .7, z1 - .2, z0 + .3}) { ball({0, ROOF + .13, z}, .05, BULB, 12); disc({0, ROOF + .17, z}, {0, 1, 0}, .07, .025, 14, BRASS); }
  }
  /** the closed saloon: panelled sides that swell to the belt, five arched windows a side, benches and straps within, an end wall with a door at each end */
  void saloon(double half, double z0, double z1, int n, const std::string& number, const std::string& owner) {
    const double F = FLOOR, belt = F + .93, zm = (z0 + z1) / 2, top = ROOF - .02;
    for (int s : {-1, 1}) {
      sidePanel(s, half, z0, z1, F - .3, belt, PAINT); quad({s * (half - .05), F, z0}, {s * (half - .05), F, z1}, {s * (half - .05), belt, z1}, {s * (half - .05), belt, z0}, WOOD);
      box({s * (half + .008), belt, zm}, {.028, .026, (z1 - z0) / 2 + .01}, WOOD); box({s * (half + .004), F + .36, zm}, {.012, .014, (z1 - z0) / 2}, GOLD);
      lining(s * (half + .001), F + .44, belt - .09, z0 + .1, z1 - .1); text(number, {s * (half + .006), F + .64, zm}, {0, 0, s > 0 ? -1.0 : 1.0}, .24, GOLD, .2); for (double z : {(z0 + zm) / 2 - .1, (z1 + zm) / 2 + .1}) for (double k : {.13, .10}) { std::vector<P3> r; for (int q = 0; q <= (fine > 1 ? 20 : 8); q++) { const double a = 2 * M_PI * q / (fine > 1 ? 20 : 8); r.push_back({s * (half + .004), F + .64 + std::sin(a) * k, z + std::cos(a) * k * 1.5}); } pipe(r, .004, 4, GOLD); }
      const double w = (z1 - z0) / n; for (int k = 0; k < n; k++) arched({(double)s * (half - .025), 0, z0 + w * k}, {0, 0, 1}, w, belt + .02, top - .2, .075, w - .075, belt + .05, top - .27, .16, .05, CREAM);
      box({s * (half - .02), top - .1, zm}, {.032, .1, (z1 - z0) / 2}, PAINT); lining(s * (half + .013), top - .175, top - .025, z0 + .05, z1 - .05, .008); text(owner, {s * (half + .024), top - .1, zm}, {0, 0, s > 0 ? -1.0 : 1.0}, .085, GOLD, .17);
      slats(s * (half - .07), s * (half - .52), F + .45, z0 + .08, z1 - .08, 6, WOOD); box({s * (half - .5), F + .22, zm}, {.012, .22, (z1 - z0) / 2 - .08}, WOOD);
      rod({s * .5, ROOF - .12, z0 + .1}, {s * .5, ROOF - .12, z1 - .1}, .013, 8, BRASS); for (int k = 0; k < (fine > 1 ? 9 : 0); k++) { const double z = z0 + .3 + (z1 - z0 - .6) * k / 8; box({s * .5, ROOF - .22, z}, {.004, .1, .014}, LEATHER); pipe({{s * .5, ROOF - .32, z}, {s * .5, ROOF - .39, z - .05}, {s * .5, ROOF - .41, z}, {s * .5, ROOF - .39, z + .05}, {s * .5, ROOF - .32, z}}, .007, 5, BRASS); }
    }
    slats(-half + .06, half - .06, F + .005, z0, z1, 16, PLANK, .008);
    for (double z : {z0 + .02, z1 - .02}) {   // ends: a doorway between two windows
      arched({-half + .05, 0, z}, {1, 0, 0}, half - .05 - .36, F, ROOF, .16, half - .05 - .36 - .1, belt + .05, top - .27, .14, .05, CREAM); arched({.36, 0, z}, {1, 0, 0}, half - .05 - .36, F, ROOF, .1, half - .05 - .36 - .16, belt + .05, top - .27, .14, .05, CREAM); arched({-.36, 0, z}, {1, 0, 0}, .72, F, ROOF, .05, .67, F, top - .2, .12, .055, WOOD);
      for (int s : {-1, 1}) box({s * (half + .36 - .05) / 2 , F + .46, z}, {(half - .05 - .36) / 2, .44, .032}, PAINT);
    }
    for (double z : {z0 + .7, zm, z1 - .7}) { ball({0, ROOF + .13, z}, .05, BULB, 12); disc({0, ROOF + .17, z}, {0, 1, 0}, .07, .025, 14, BRASS); }
  }
  /** the roof: a canvas arch falling away at the ends, a boarded ceiling, eaves, and the raised deck with its little lights and the line's boards */
  void roof(double half, double z0, double z1, double c0, double c1, const std::string& line) {
    const double w = half + .13, y0 = ROOF, rise = .30; const int C = fine > 1 ? 16 : 6, R = fine > 1 ? 16 : 5; const auto f = [&](double z) { const double e = std::min(z - z0, z1 - z), t = std::clamp(e / .75, 0.0, 1.0); return .35 + .65 * std::sqrt(1 - (1 - t) * (1 - t)); };
    for (int in = 0; in < 2; in++) { std::vector<P3> g; for (int r = 0; r <= R; r++) { const double u = (double)r / R, z = z0 + (z1 - z0) * (u < .5 ? 2 * u * u : 1 - 2 * (1 - u) * (1 - u)); for (int c = 0; c <= C; c++) { const double x = -1 + 2.0 * c / C; g.push_back({x * (w - in * .02), y0 + (rise * f(z)) * (1 - std::pow(std::fabs(x), 2.3)) - in * .03, z}); } } sheet(g, R + 1, C + 1, false, in ? WOOD : CANVAS); }
    for (double z : {z0, z1}) { std::vector<P3> g; for (int r = 0; r < 2; r++) for (int c = 0; c <= C; c++) { const double x = -1 + 2.0 * c / C; g.push_back({x * w, r ? y0 + rise * .35 * (1 - std::pow(std::fabs(x), 2.3)) : y0 - .03, z}); } sheet(g, 2, C + 1, false, PAINT); }
    for (int s : {-1, 1}) { box({s * (w + .005), y0 - .015, (z0 + z1) / 2}, {.02, .035, (z1 - z0) / 2}, WOOD); }
    const double dw = .56, dy = y0 + rise - .04, dh = .20; for (int s : {-1, 1}) { box({s * dw, dy + dh / 2, (c0 + c1) / 2}, {.02, dh / 2 + .02, (c1 - c0) / 2}, PAINT); const int n = (int)std::lround((c1 - c0) / .55); for (int k = 0; k < n; k++) { const double z = c0 + (c1 - c0) * (k + .5) / n, h = (c1 - c0) / n * .36; box({s * (dw + .018), dy + dh * .55, z}, {.006, dh * .3, h}, BLACK); box({s * (dw + .022), dy + dh * .22, z}, {.01, .008, h + .02}, CREAM); }
      const double lz = (c0 + c1) / 2, lw = 1.45; box({s * (dw + .10), dy + dh * .5, lz}, {.014, .125, lw}, INK); const double X = s * (dw + .118); quad({X, dy + dh * .5 - .105, lz - lw + .03}, {X, dy + dh * .5 + .105, lz - lw + .03}, {X, dy + dh * .5 + .105, lz + lw - .03}, {X, dy + dh * .5 - .105, lz + lw - .03}, PALE); text(line, {X + s * .004, dy + dh * .5, lz}, {0, 0, s > 0 ? -1.0 : 1.0}, .13, INK, .18); for (double z : {lz - 1.1, lz + 1.1}) rod({s * dw, dy + dh * .5, z}, {s * (dw + .1), dy + dh * .5, z}, .01, 6, IRON); }
    { std::vector<P3> g; const int rr = 8; for (int r = 0; r <= rr; r++) { const double u = (double)r / rr, z = c0 - .06 + (c1 - c0 + .12) * u, e = std::min(u, 1 - u) * 2, h = .4 + .6 * std::min(1.0, e * 4); for (int c = 0; c <= 8; c++) { const double x = -1 + c / 4.0; g.push_back({x * (dw + .05), dy + dh + .02 + .09 * h * (1 - x * x), z}); } } sheet(g, rr + 1, 9, false, CANVAS); }
    for (double z : {c0, c1}) box({0, dy + dh / 2, z}, {dw, dh / 2 + .03, .015}, PAINT);
  }
  void bell(double z) { const P3 o{.0, ROOF + .36, z}; for (int s : {-1, 1}) rod({s * .13, ROOF + .2, z}, {s * .13, ROOF + .54, z}, .012, 8, IRON); rod({-.13, ROOF + .54, z}, {.13, ROOF + .54, z}, .012, 8, IRON); lathe(o, {0, 1, 0}, {{-.02, .115}, {0, .118}, {.03, .095}, {.09, .078}, {.13, .06}, {.155, .03}, {.17, 0}}, 22, BRASS); lathe(o, {0, 1, 0}, {{-.02, .108}, {.12, .045}}, 16, BRASS); }
  void under(double z0, double z1, double half) { box({0, .52, (z0 + z1) / 2}, {.62, .06, (z1 - z0) / 2 - .3}, IRON); for (int s : {-1, 1}) box({s * (half - .3), .62, (z0 + z1) / 2}, {.06, .09, (z1 - z0) / 2 - .15}, PLANK); box({0, FLOOR - .05, (z0 + z1) / 2}, {half - .1, .035, (z1 - z0) / 2 - .05}, PLANK); for (int s : {-1, 1}) pipe({{s * .55, .6, z0 + 1.2}, {s * .55, .36, (z0 + z1) / 2 - .5}, {s * .55, .36, (z0 + z1) / 2 + .5}, {s * .55, .6, z1 - 1.2}}, .014, 6, IRON); box({0, .4, (z0 + z1) / 2 + .2}, {.16, .16, .35}, IRON); }
};

/** variant 0 the Powell car, 1 the California Street car; fine 2 near, 1 further off */
inline Car build(int variant, int fine) {
  Car c; c.fine = fine; const double F = Car::FLOOR, R = Car::ROOF;
  if (variant == 0) {
    const double half = 1.2, front = 4.1, split = .6, wall = -3.1, back = -3.75; c.under(back, front, half); c.truck(front - 1.3); c.truck(back + 1.25);
    c.open(half, split, front, "26", "POWELL & HYDE", true); c.saloon(half, wall, split, 5, "26", "MUNICIPAL RAILWAY"); c.roof(half, back - .2, front + .3, -2.9, 1.9, "POWELL & MARKET"); c.bell(front - .45);
    // the back platform: its bowed dash, steps, rails, the brakeman's wheel
    const size_t at = c.v.size(); c.dash(half - .35, -back - .1, F - .28, F + .56, .1, PAINT); c.dash(half - .35, -back - .1, F + .56, F + .98, .1, CREAM); c.text("26", {0, F + .22, -back + .02}, {1, 0, 0}, .19, GOLD, .2); c.lathe({0, F + .78, -back + .01}, {0, 0, 1}, {{0, .05}, {.03, .055}, {.035, .045}}, 16, BRASS); c.lathe({0, F + .78, -back + .01}, {0, 0, 1}, {{.03, .046}, {.045, .02}, {.047, 0}}, 16, TAILLAMP); for (int s : {-1, 1}) c.pole({s * (half - .36), F - .02, -back - .1}, {s * (half - .36), R, -back - .1}, .019, ENAMEL); c.turn(at);
    c.slats(-half + .06, half - .06, F + .005, back + .08, wall, 16, PLANK, .008); for (int s : {-1, 1}) { c.pole({s * (half - .05), F - .2, back + .12}, {s * (half - .05), R - .02, back + .12}, .019, ENAMEL); c.slats(s * (half - .28), s * (half + .2), F - .235, back + .1, wall - .02, 4, PLANK, .016); c.box({s * (half + .205), F - .235, (back + wall) / 2 + .04}, {.008, .02, .27}, BRASS); c.rod({s * (half - .05), F + 1.0, back + .12}, {s * (half - .05), F + 1.0, wall}, .014, 8, BRASS); c.box({s * (half - .02), R - .1, (back + wall) / 2}, {.028, .1, (wall - back) / 2}, CREAM); }
    c.box({0, R - .1, back + .0}, {half, .1, .025}, CREAM); c.pole({.45, F, back + .25}, {.45, F + 1.05, back + .25}, .018, IRON, false); { std::vector<P3> r; for (int q = 0; q <= 18; q++) { const double a = 2 * M_PI * q / 18; r.push_back({.45 + std::cos(a) * .17, F + 1.07, back + .25 + std::sin(a) * .17}); } c.pipe(r, .014, 6, BRASS); c.rod({.28, F + 1.07, back + .25}, {.62, F + 1.07, back + .25}, .01, 6, BRASS); }
  } else {
    const double half = 1.22, end = 4.6, inner = 1.7; c.under(-end, end, half); c.truck(end - 1.4); c.truck(-end + 1.4); c.saloon(half, -inner, inner, 5, "56", "CALIFORNIA ST. CABLE RAILROAD"); for (int e = 0; e < 2; e++) { const size_t at = c.v.size(); c.open(half, inner, end, "56", "CALIFORNIA ST.", true); c.bell(end - .5); if (e) c.turn(at); }
    c.roof(half, -end - .3, end + .3, -2.6, 2.6, "VAN NESS & MARKET");
  }
  return c;
}

}  // namespace cablecar
}  // namespace geo
