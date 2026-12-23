#pragma once
// extra_courts.hpp — the courts the TS game never had: boules grounds, table tennis tables, skate parks and baseball diamonds (rows of extra_courts_data.hpp, off OpenStreetMap). PORT-ONLY.
// add() hands a tile its rows as PackedCourts; draw() is asked by sports::court; the games on them are in sim/extra_games.hpp.
#include "extra_courts_data.hpp"
#include "sports.hpp"
namespace geo::extra_courts {
TUNE(double, BOARD_H, 0.14); TUNE(double, SKATE_RAMP_H, 1.25); TUNE(double, BACKSTOP_H, 4.2);
inline const char* const NAME[4] = {"boules", "table_tennis", "skate", "baseball"};
inline bool ours(const std::string& s) { for (const char* n : NAME) if (s == n) return true; return false; }
/** the tile's rows; toLocal: lat, lon to metres */
template <class F> int add(TileData& t, double tile, bool paris, const F& toLocal) {
  const auto cut = t.key.find(',') != std::string::npos ? t.key.find(',') : t.key.find('_'); if (cut == std::string::npos) return 0; const double x0 = std::atof(t.key.c_str()) * tile, z0 = std::atof(t.key.c_str() + cut + 1) * tile; int n = 0;
  auto each = [&](const Row& r) { const auto p = toLocal(r.lat, r.lon); if (p.x < x0 || p.x >= x0 + tile || p.z < z0 || p.z >= z0 + tile) return; for (const PackedCourt& q : t.courts) if (jsHypot({q.x - p.x, q.z - p.z}) < (q.wid + (r.what == 3 ? 20 : r.wid)) * 0.4) return;
    PackedCourt c; c.sport = NAME[r.what]; c.x = p.x; c.z = p.z; c.heading = r.heading; c.len = r.len; c.wid = r.wid; t.courts.push_back(c); n++; };
  if (paris) for (const Row& r : PARIS) each(r); else for (const Row& r : BAY) each(r); return n;
}
using sports::Frame;
/** a box standing in the court's frame: middle, half sizes */
inline void slab(MeshBuilder& o, const Frame& to, double x, double y, double z, double a, double h, double b, const Rgb& c) {
  const V3 O = to(0, 0, 0), X = to(1, 0, 0), Z = to(0, 0, 1); const V3 u{X[0] - O[0], 0, X[2] - O[2]}, w{Z[0] - O[0], 0, Z[2] - O[2]};
  auto p = [&](double i, double j, double k) { return to(x + i * a, y + j * h, z + k * b); }; auto q = [&](V3 A, V3 B, V3 C, V3 D, V3 n) { o.quad({{A, B, C, D}}, n, UVQ, c, FIXED); };
  q(p(-1, 1, -1), p(1, 1, -1), p(1, 1, 1), p(-1, 1, 1), {0, 1, 0}); q(p(1, -1, -1), p(1, -1, 1), p(1, 1, 1), p(1, 1, -1), u); q(p(-1, -1, 1), p(-1, -1, -1), p(-1, 1, -1), p(-1, 1, 1), {-u[0], 0, -u[2]});
  q(p(1, -1, 1), p(-1, -1, 1), p(-1, 1, 1), p(1, 1, 1), w); q(p(-1, -1, -1), p(1, -1, -1), p(1, 1, -1), p(-1, 1, -1), {-w[0], 0, -w[2]}); q(p(-1, -1, 1), p(1, -1, 1), p(1, -1, -1), p(-1, -1, -1), {0, -1, 0});
}
/** a piece of ring round (cx, cz), flat */
inline void fan(MeshBuilder& o, const Frame& to, double cx, double cz, double r0, double r1, double a0, double a1, double y, const Rgb& c) {
  const int n = (int)jsMax(2, std::ceil(std::fabs(a1 - a0) * r1 / 1.6)), m = (int)jsMax(1, std::ceil((r1 - r0) / 1.6));
  for (int i = 0; i < n; i++) for (int j = 0; j < m; j++) { const double p = a0 + (a1 - a0) * i / n, q = a0 + (a1 - a0) * (i + 1) / n, s = r0 + (r1 - r0) * j / m, t = r0 + (r1 - r0) * (j + 1) / m; auto at = [&](double a, double r) { return to(cx + r * std::cos(a), y, cz + r * std::sin(a)); };
    o.quad({{at(p, s), at(p, t), at(q, t), at(q, s)}}, {0, 1, 0}, UVQ, c, FIXED); }
}
inline void boules(MeshBuilder& o, const PackedCourt& f, const Frame& to, double hl, double hw) {
  sports::quadLocal(o, to, -hl, -hw, hl, hw, sports::SURFACE_Y, {0.56, 0.48, 0.37}); const Rgb wood{0.27, 0.19, 0.12};
  auto run = [&](double x0, double z0, double x1, double z1) { const double L = jsHypot({x1 - x0, z1 - z0}); const int n = (int)jsMax(1, std::ceil(L / 2.4)); for (int i = 0; i < n; i++) { const double t = (i + .5) / n; slab(o, to, x0 + (x1 - x0) * t, BOARD_H / 2, z0 + (z1 - z0) * t, std::fabs(x1 - x0) / n / 2 + .035, BOARD_H / 2 + .05, std::fabs(z1 - z0) / n / 2 + .035, wood); } };
  run(-hl, -hw, hl, -hw); run(-hl, hw, hl, hw); run(-hl, -hw, -hl, hw); run(hl, -hw, hl, hw);
  const int lanes = (int)std::floor(2 * hw / 4); for (int i = 1; i < lanes; i++) sports::stripe(o, to, -hl + .3, -hw + 2 * hw * i / lanes, hl - .3, -hw + 2 * hw * i / lanes, 0.03); (void)f;
}
inline void table(MeshBuilder& o, const PackedCourt& f, const Frame& to) {   // the concrete table of the parks, a steel net
  const bool blue = (long)jsRound(f.x + f.z) % 3 == 0; const Rgb top = blue ? Rgb{0.10, 0.20, 0.36} : Rgb{0.09, 0.24, 0.17}, grey{0.44, 0.43, 0.41}, line = sports::LINE; const double L = 1.37, W = 0.7625, Y = 0.76;
  sports::quadLocal(o, to, -3.1, -1.7, 3.1, 1.7, sports::SURFACE_Y, {0.42, 0.41, 0.39}); slab(o, to, 0, Y - .045, 0, L, .045, W, grey); for (double s : {-1., 1.}) slab(o, to, s * .85, (Y - .09) / 2, 0, .09, (Y - .09) / 2, .48, grey);
  auto flat = [&](double x0, double z0, double x1, double z1, double y, const Rgb& c) { o.quad({{to(x0, y, z0), to(x1, y, z0), to(x1, y, z1), to(x0, y, z1)}}, {0, 1, 0}, UVQ, c, FIXED); };
  flat(-L, -W, L, W, Y + .003, top); for (double s : {-1., 1.}) { flat(-L, s * W - .012 - s * .012, L, s * W + .012 - s * .012, Y + .006, line); flat(s * L - .012 - s * .012, -W, s * L + .012 - s * .012, W, Y + .006, line); } flat(-L, -.004, L, .004, Y + .006, line);
  slab(o, to, 0, Y + .076, 0, .006, .072, W + .02, {0.52, 0.53, 0.54});
}
inline void skate(MeshBuilder& o, const PackedCourt& f, const Frame& to, double hl, double hw) {
  const Rgb con{0.47, 0.46, 0.44}, lip{0.62, 0.63, 0.65}; sports::quadLocal(o, to, -hl, -hw, hl, hw, sports::SURFACE_Y, con); const double H = SKATE_RAMP_H, R = 2.1; const int N = 8; const double run = std::sqrt(R * R - (R - H) * (R - H));
  for (double s : {-1., 1.}) {   // a quarter pipe at each end, its deck behind the lip
    const double x1 = s * (hl - 1.2), w = hw * .82; for (int i = 0; i < N; i++) { auto y = [&](double t) { const double d = run * (1 - t); return R - std::sqrt(R * R - (run - d) * (run - d)); }; const double t0 = (double)i / N, t1 = (double)(i + 1) / N, xa = x1 - s * run * (1 - t0), xb = x1 - s * run * (1 - t1), ya = y(t0) + .06, yb = y(t1) + .06; const V3 O = to(0, 0, 0), X = to(1, 0, 0); const double l = jsHypot({xb - xa, yb - ya}), nx = -s * (yb - ya) / l, ny = std::fabs(xb - xa) / l;
      const V3 n{(X[0] - O[0]) * nx, ny, (X[2] - O[2]) * nx}; o.quad({{to(xa, ya, -w), to(xb, yb, -w), to(xb, yb, w), to(xa, ya, w)}}, n, UVQ, con, FIXED);
      for (double q : {-1., 1.}) { const V3 a = to(0, 0, q); o.quad({{to(xa, 0, q * w), to(xb, 0, q * w), to(xb, yb, q * w), to(xa, ya, q * w)}}, {a[0] - O[0], 0, a[2] - O[2]}, UVQ, {0.38, 0.37, 0.36}, FIXED); } }
    slab(o, to, x1 + s * .6, H / 2, 0, .6, H / 2 + .06, w, con); slab(o, to, x1, H + .05, 0, .03, .03, w, lip); }
  const double b = jsMin(2.2, hl * .18); slab(o, to, 0, .2, 0, b, .22, .55, con); for (double q : {-1., 1.}) slab(o, to, 0, .41, q * .55, b, .025, .025, lip);   // the ledge in the middle
  if (hw > 4.5) { slab(o, to, 0, .42, hw * .62, 1.8, .025, .025, lip); for (double q : {-1.5, 0., 1.5}) slab(o, to, q, .2, hw * .62, .025, .2, .025, lip); } (void)f;
}
/** baseball: home plate at -len/2 on the long axis, second base ahead; wid is the base path */
struct Diamond { double home, b, d; explicit Diamond(const PackedCourt& c) : home(-c.len / 2 + 1.5), b(c.wid), d(c.wid * std::sqrt(.5)) {} };
inline void baseball(MeshBuilder& o, const PackedCourt& f, const Frame& to) {
  const Diamond D(f); const Rgb dirt{0.42, 0.26, 0.16}, white{0.9, 0.9, 0.88}; const double q = M_PI / 4, y = sports::SURFACE_Y, r = D.b * .16, mound = D.b * .672, k = f.wid / 27.4;
  fan(o, to, D.home, 0, 0, 3.96 * jsMax(.7, k), 0, 2 * M_PI, y, dirt); fan(o, to, D.home + mound, 0, 0, 2.74 * jsMax(.7, k), 0, 2 * M_PI, y, dirt);
  // the base paths and the infield's dirt beyond the grass square
  const int N = 14; for (int i = 0; i < N; i++) { const double a0 = -q + 2 * q * i / N, a1 = -q + 2 * q * (i + 1) / N; auto in = [&](double a) { return (D.b * 2 * std::sqrt(.5) - r * 1.9) / (std::cos(a) + std::fabs(std::sin(a))) / 1.0; }; const double out = D.b * 1.28 + 1.5; const int M = 5;
    for (int j = 0; j < M; j++) { auto p = [&](double a, double t) { const double R = in(a) + (out - in(a)) * t; return to(D.home + R * std::cos(a), y, R * std::sin(a)); }; o.quad({{p(a0, (double)j / M), p(a0, (j + 1.) / M), p(a1, (j + 1.) / M), p(a1, (double)j / M)}}, {0, 1, 0}, UVQ, dirt, FIXED); } }
  for (double s : {-1., 1.}) { const double ux = std::cos(q), uz = s * std::sin(q), nx = -uz, nz = ux; const int M = (int)std::ceil(D.b / 2); for (int i = 0; i < M; i++) { const double a = D.b * i / M, b = D.b * (i + 1) / M, w = .9; o.quad({{to(D.home + ux * a - nx * w, y, uz * a - nz * w), to(D.home + ux * b - nx * w, y, uz * b - nz * w), to(D.home + ux * b + nx * w, y, uz * b + nz * w), to(D.home + ux * a + nx * w, y, uz * a + nz * w)}}, {0, 1, 0}, UVQ, dirt, FIXED); }
    sports::stripe(o, to, D.home + ux * 1.2, uz * 1.2, D.home + ux * f.len * .92, uz * f.len * .92, .08); slab(o, to, D.home + D.d, .09, s * D.d, .19, .05, .19, white); }
  slab(o, to, D.home + 2 * D.d, .09, 0, .19, .05, .19, white); slab(o, to, D.home, .07, 0, .22, .025, .22, white); slab(o, to, D.home + mound, .10, 0, .08, .04, .30, white);
  // the backstop: three panels of chain link
  const Rgb steel{0.40, 0.42, 0.44}, wire{0.35, 0.37, 0.39}; const double B = 5.2; V3 last{}; for (int i = 0; i <= 3; i++) { const double a = M_PI - q * 1.5 + q * i, H = BACKSTOP_H; const double x = D.home + B * std::cos(a), z = B * std::sin(a); slab(o, to, x, H / 2, z, .04, H / 2, .04, steel); const V3 P = to(x, 0, z);
    if (i) { const double dx = P[0] - last[0], dz = P[2] - last[2], l = jsHypot({dx, dz}); for (double s : {-1., 1.}) o.quad({{V3{last[0], .05, last[2]}, V3{P[0], .05, P[2]}, V3{P[0], H, P[2]}, V3{last[0], H, last[2]}}}, {-dz / l * s, 0, dx / l * s}, UVQ, wire, sports::netTag()); } last = P; }
}
inline bool draw(MeshBuilder& o, const PackedCourt& f) {
  if (!ours(f.sport)) return false; const Frame to(f); const double hl = f.len / 2, hw = f.wid / 2; if (f.sport == "boules") boules(o, f, to, hl, hw); else if (f.sport == "table_tennis") table(o, f, to); else if (f.sport == "skate") skate(o, f, to, hl, hw); else baseball(o, f, to); return true;
}
}  // namespace geo::extra_courts
namespace geo::extra_courts { inline const bool HOOKED = (sports::EXTRA = &draw, true); }   // sports::court asks draw() first
