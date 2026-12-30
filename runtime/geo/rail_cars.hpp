// rail_cars.hpp -- the port's own streetcars, light rail and metro in place of the boxes of bart_trains.hpp and rer_trains.hpp (which stay for their tests): San Francisco's PCC in its six
// liveries, Milan's Peter Witt, the Muni light-rail car; Paris's MP 73 and the T3's low-floor tram. +z ahead, metres, the rail at y = 0; lengths, doors, trucks and lamps where the TypeScript has them.
// A car is a skin: a wall whose section changes with height, pierced by windows and doors whose panes sit in it. Drawn by shaders/moto.gdshader, which looks into the panes (railCabin).
#pragma once
#include "cable_car.hpp"
#include "words/thing_words.hpp"

namespace geo {
namespace railcars {
using namespace moto; using moto::P3; using moto::Mat; using moto::Mesh;
using cablecar::IRON;
// shaders/moto.gdshaderinc's materials from 30 on; COLOR.gba carries the colour (of a pane: half width / 2, floor / 4, ceiling / 4)
constexpr int GLOSS = 30, DULL = 31, PANE = 32, LIT = 33, STEEL = 34, BELLOWS = 35, CABPANE = 36, REARPANE = 37;
// what the builders lay: slots, looked up in Car::slot
constexpr Mat LOWER = (Mat)40, BELT = (Mat)41, UPPER = (Mat)42, ROOFC = (Mat)43, MASK = (Mat)44, ACCENT = (Mat)45, GLASS = (Mat)46, FRONT = (Mat)47, REAR = (Mat)48, SIGN = (Mat)49, LETTER = (Mat)50, NUMBER = (Mat)51, ALU = (Mat)52, RUB = (Mat)53, GREY = (Mat)54;
struct Slot { int mat = 0; std::array<double, 3> c{0, 0, 1}; };

/** how wide the wall is at a height and how far its two ends reach past the straight part */
struct Sec { double y, w, nf, nb; };
struct Skin {
  std::vector<Sec> t; double cf = 0, cb = 0, e = 2.4, eb = 0;   // cf, cb: where the straight part stops; e: how square the ends are
  bool dome = false; double rise = 0, rakeF = 0, rakeB = 0, sq = 1;
  Sec at(double v) const {
    if (dome) { const double a = std::clamp(v, 0.0, 1.0) * M_PI / 2, c = std::pow(std::max(0.0, std::cos(a)), sq), s = std::pow(std::sin(a), sq); return {t[0].y + rise * s, t[0].w * c, std::max(.02, t[0].nf - rakeF * (1 - c)), std::max(.02, t[0].nb - rakeB * (1 - c))}; }
    const int n = (int)t.size(); if (v <= t[0].y) return t[0]; if (v >= t.back().y) return t.back(); int k = 0; while (k + 2 < n && v > t[(size_t)k + 1].y) k++;
    const Sec &a = t[(size_t)k], &b = t[(size_t)k + 1], &p = t[(size_t)std::max(0, k - 1)], &q = t[(size_t)std::min(n - 1, k + 2)]; const double h = b.y - a.y, x = (v - a.y) / h, x2 = x * x, x3 = x2 * x;
    const auto f = [&](double Sec::*m) { const double sl = (b.*m - a.*m) / h; double ta = k ? (sl + (a.*m - p.*m) / (a.y - p.y)) / 2 : sl, tb = k + 2 < n ? (sl + (q.*m - b.*m) / (q.y - b.y)) / 2 : sl; if (sl == 0) ta = tb = 0; return (2 * x3 - 3 * x2 + 1) * (a.*m) + (x3 - 2 * x2 + x) * h * ta + (3 * x2 - 2 * x3) * (b.*m) + (x3 - x2) * h * tb; };
    return {v, f(&Sec::w), std::max(.02, f(&Sec::nf)), std::max(.02, f(&Sec::nb))};
  }
};
/** a place on the wall: u runs to the right as one faces it from outside, v up. part 1 the right side (+x), -1 the left, 2 the front, -2 the back */
struct Face {
  const Skin* k; int part; double n0 = 1;   // part 3, -3 (work_vans.hpp): a side carried round onto the nose; -part's sign x u is z as at a height whose nose is n0 long, and leans back with it
  P3 at(double u, double v) const {
    const Sec q = k->at(v); if (part == 1 || part == -1) return {part * q.w, q.y, -part * u};
    if (part == 3 || part == -3) { const double g = part > 0 ? 1 : -1, z = -g * u; if (z <= k->cf) return {g * q.w, q.y, z}; const double t = std::min((z - k->cf) / n0, 1.0); return {g * q.w * std::pow(std::max(0.0, 1 - std::pow(t, k->e)), 1 / k->e), q.y, k->cf + t * q.nf}; }
    const double E = part < 0 && k->eb > 0 ? k->eb : k->e, c = std::cos(u), s = std::sin(u), r = std::pow(std::pow(std::fabs(c), E) + std::pow(std::fabs(s), E), -1 / E); return part > 0 ? P3{q.w * r * s, q.y, k->cf + q.nf * r * c} : P3{-q.w * r * s, q.y, k->cb - q.nb * r * c};
  }
  P3 normal(double u, double v) const { const double e = .004; const P3 n = moto::cross(at(u + e, v) - at(u - e, v), at(u, v + e) - at(u, v - e)); return moto::dot(n, n) < 1e-18 ? P3{0, 1, 0} : moto::unit(n); }
  double metres(double u, double v) const { const P3 d = at(u + .01, v) - at(u - .01, v); return std::sqrt(moto::dot(d, d)) / .02; }
};
/** the angle round an end at which its wall is x (part of the half width) from the middle */
inline double angleAt(double x, double e) { const double X = std::min(std::fabs(x), .9999), z = std::pow(1 - std::pow(X, e), 1 / e); return std::copysign(std::atan2(X, z), x); }

struct Band { double y0, y1; Mat m; };
struct Door { double z, half; int leaves = 2; };
struct Flank {   // a side's rows, bottom up: painted bands, then the windows' row, then perhaps small lights over it, then the wall to `top`
  std::vector<Band> bands; double wy0 = 0, wy1 = 0, sill = 0, head = 0, r = .06, pitch = 1, post = .04, depth = .02; Mat wall = UPPER;
  double sy1 = 0, ssill = 0, shead = 0; double top = 0; Mat topMat = UPPER;
  double dy0 = 0, dy1 = 0, dsill = 0, dhead = 0; Mat leaf = LOWER; std::function<double(double)> low; Mat trim = RUB;
};

struct Car : cablecar::Car {
  std::array<Slot, 16> slot{}; double wheelR = .33; bool open = false;   // open: at a stop, the doors on the kerb side (+x) slid aside
  Slot of(uint8_t m) const { return m >= 40 && m < 56 ? slot[(size_t)(m - 40)] : Slot{m, {0, 0, 1}}; }
  void paint(Mat m, int mat, std::array<double, 3> c) { slot[(size_t)(m - 40)] = {mat, c}; }
  bool near() const { return fine > 1; }
  // ---- the skin's pieces
  uint32_t put(P3 p, P3 n, Mat m) { v.push_back({{(float)p.x, (float)p.y, (float)p.z}, {(float)n.x, (float)n.y, (float)n.z}, {(float)ay, (float)az}, (uint8_t)m}); return (uint32_t)v.size() - 1; }
  uint32_t on(const Face& f, double u, double y, double off, Mat m) { const P3 n = f.normal(u, y); return put(f.at(u, y) + n * off, n, m); }
  void strip(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b, bool shut = true) { const size_t n = a.size(); for (size_t k = 0; k + (shut ? 0 : 1) < n; k++) { const size_t q = (k + 1) % n; i.insert(i.end(), {a[k], a[q], b[q], a[k], b[q], b[k]}); } }
  void patch(const Face& f, double u0, double u1, double y0, double y1, int nu, int nv, Mat m, double off = 0, const std::function<double(double)>& low = nullptr) {
    std::vector<uint32_t> last; for (int r = 0; r <= nv; r++) { std::vector<uint32_t> row; for (int c = 0; c <= nu; c++) { const double u = u0 + (u1 - u0) * c / nu, b = low ? low(u) : y0; row.push_back(on(f, u, b + (y1 - b) * r / nv, off, m)); } if (r) strip(last, row, false); last = row; }
  }
  struct Lp { double u, v, U, V; };
  std::vector<Lp> loop(double u0, double u1, double v0, double v1, double a0, double a1, double b0, double b1, double r, double su, int nu, int nv) const {
    const double ru = std::min(r / su, (a1 - a0) * .49), rv = std::min(r, (b1 - b0) * .49); const int C = near() ? 4 : 1; std::vector<Lp> o;
    const auto corner = [&](double cu, double cv, double from, double U, double V) { for (int k = 1; k < C; k++) { const double a = from + M_PI / 2 * k / C; o.push_back({cu + ru * std::cos(a), cv + rv * std::sin(a), U, V}); } };
    for (int k = 0; k <= nu; k++) { const double t = (double)k / nu; o.push_back({a0 + ru + (a1 - a0 - 2 * ru) * t, b0, u0 + (u1 - u0) * t, v0}); } corner(a1 - ru, b0 + rv, -M_PI / 2, u1, v0);
    for (int k = 0; k <= nv; k++) { const double t = (double)k / nv; o.push_back({a1, b0 + rv + (b1 - b0 - 2 * rv) * t, u1, v0 + (v1 - v0) * t}); } corner(a1 - ru, b1 - rv, 0, u1, v1);
    for (int k = 0; k <= nu; k++) { const double t = 1 - (double)k / nu; o.push_back({a0 + ru + (a1 - a0 - 2 * ru) * t, b1, u0 + (u1 - u0) * t, v1}); } corner(a0 + ru, b1 - rv, M_PI / 2, u0, v1);
    for (int k = 0; k <= nv; k++) { const double t = 1 - (double)k / nv; o.push_back({a0, b0 + rv + (b1 - b0 - 2 * rv) * t, u0, v0 + (v1 - v0) * t}); } corner(a0 + ru, b0 + rv, M_PI, u0, v0);
    return o;
  }
  /** a cell of wall [u0,u1] x [v0,v1] with a round-cornered opening, its gasket, and a pane set in by `depth` */
  void window(const Face& f, double u0, double u1, double v0, double v1, double a0, double a1, double b0, double b1, double r, Mat wall, Mat pane, double depth, Mat trim = RUB, double base = 0, int nu = 1, int nv = 1) {
    const double su = f.metres((a0 + a1) / 2, (b0 + b1) / 2), mu = (a0 + a1) / 2, mv = (b0 + b1) / 2; if (!near()) { nu = std::min(nu, 3); nv = 1; } const auto L = loop(u0, u1, v0, v1, a0, a1, b0, b1, r, su, nu, nv); std::vector<uint32_t> A, B;
    for (auto& q : L) { A.push_back(on(f, q.U, q.V, base, wall)); B.push_back(on(f, q.u, q.v, base, wall)); } strip(A, B);
    const auto ring = [&](double grow, double off, Mat m, bool in) { std::vector<uint32_t> R; for (auto& q : L) { const double u = q.u + std::copysign(grow / su, q.u - mu), y = q.v + std::copysign(grow, q.v - mv); P3 n = f.normal(u, y); const P3 p = f.at(u, y) + n * (base + off); if (in) { const P3 d = f.at(mu, mv) - p; n = moto::unit(d - n * moto::dot(d, n)); } R.push_back(put(p, n, m)); } return R; };
    if (near()) { strip(ring(.014, .006, trim, false), ring(-.006, .006, trim, false)); strip(ring(-.006, .006, trim, true), ring(-.006, -depth, trim, true)); }
    const int rings = nu > 2 ? (near() ? 3 : 2) : 1; std::vector<uint32_t> last; for (int k = 0; k < rings; k++) { const double t = 1 - (double)k / rings; std::vector<uint32_t> R; for (auto& q : L) R.push_back(on(f, mu + (q.u - mu) * t, mv + (q.v - mv) * t, base - (near() ? depth : 0), pane)); if (k) strip(last, R); last = R; }
    const uint32_t mid = on(f, mu, mv, base - (near() ? depth : 0), pane); for (size_t k = 0; k < last.size(); k++) i.insert(i.end(), {last[k], last[(k + 1) % last.size()], mid});
  }
  void doors(const Face& f, double u0, double u1, const Flank& w, int leaves) {
    if (open && f.part == 1) {   // the leaves lie outside on the wall on both sides (one leaf: on one), the saloon seen through the doorway
      const double L = (u1 - u0) / leaves; for (int k = 0; k < leaves; k++) { const double a = leaves == 1 || k < leaves / 2 ? u0 - L * (k + 1) : u1 + L * (leaves - 1 - k); window(f, a, a + L, w.dy0, w.dy1, a + std::min(.1, L * .16), a + L - std::min(.1, L * .16), w.dsill, w.dhead, .07, w.leaf, GLASS, .012, w.trim, .05, 1, 2); }
      patch(f, u0, u1, w.dy0, w.dy1, 1, 6, GLASS, -.06); patch(f, u0, u1, w.dy0 - .035, w.dy0, 1, 1, ALU, .02); return;
    }
    const double d = near() ? .035 : 0, s = (u1 - u0) / leaves; const Mat pane = GLASS;
    for (int k = 0; k < leaves; k++) window(f, u0 + s * k, u0 + s * (k + 1), w.dy0, w.dy1, u0 + s * k + std::min(.1, s * .16), u0 + s * (k + 1) - std::min(.1, s * .16), w.dsill, w.dhead, .07, w.leaf, pane, .012, w.trim, -d, 1, 2);
    if (!near()) return; const auto edge = [&](double ua, double va, double ub, double vb) { const int n = 6; std::vector<uint32_t> A, B; const P3 mid = f.at((u0 + u1) / 2, (w.dy0 + w.dy1) / 2); for (int k = 0; k <= n; k++) { const double t = (double)k / n, u = ua + (ub - ua) * t, y = va + (vb - va) * t; const P3 n0 = f.normal(u, y), p = f.at(u, y), dd = mid - p, n1 = moto::unit(dd - n0 * moto::dot(dd, n0)); A.push_back(put(p + n0 * .004, n1, RUB)); B.push_back(put(p - n0 * d, n1, RUB)); } strip(A, B, false); };
    edge(u0, w.dy0, u0, w.dy1); edge(u1, w.dy0, u1, w.dy1); edge(u0, w.dy1, u1, w.dy1); edge(u0, w.dy0, u1, w.dy0); for (int k = 1; k < leaves; k++) patch(f, u0 + s * k - .014, u0 + s * k + .014, w.dy0, w.dy1, 1, 6, RUB, -d + .006);
    patch(f, u0, u1, w.dy0 - .035, w.dy0, 1, 1, ALU, .02);   // the step's edge
  }
  void side(const Skin& k, int s, double z0, double z1, const Flank& w, std::vector<Door> ds) {
    const Face f{&k, s}; std::sort(ds.begin(), ds.end(), [](const Door& a, const Door& b) { return a.z < b.z; }); const auto U = [&](double z) { return -s * z; }; const auto lowU = [&w, s](double u) { return w.low(-s * u); };
    const auto P = [&](double a, double b, double y0, double y1, Mat m) { if (y1 - y0 > 1e-4) patch(f, std::min(U(a), U(b)), std::max(U(a), U(b)), y0, y1, 1, near() ? std::max(1, (int)std::ceil((y1 - y0) / .22)) : (y1 - y0 > .5 ? 2 : 1), m); };
    patch(f, std::min(U(z0), U(z1)), std::max(U(z0), U(z1)), 0, w.bands[0].y1, near() ? (int)std::ceil((z1 - z0) / .2) : 24, near() ? 3 : 1, w.bands[0].m, 0, w.low ? std::function<double(double)>(lowU) : std::function<double(double)>([&w](double) { return w.bands[0].y0; }));   // the skirt runs right through
    const auto run = [&](double a, double b) { if (b - a < .02) return; for (size_t q = 1; q < w.bands.size(); q++) P(a, b, w.bands[q].y0, w.bands[q].y1, w.bands[q].m);
      const int n = b - a < .45 ? 0 : std::max(1, (int)std::lround((b - a) / w.pitch)); if (!n) { P(a, b, w.wy0, w.sy1 > 0 ? w.sy1 : w.wy1, w.wall); } const double c = n ? (b - a) / n : 0;
      for (int q = 0; q < n; q++) { const double lo = std::min(U(a + c * q), U(a + c * (q + 1))); window(f, lo, lo + c, w.wy0, w.wy1, lo + w.post, lo + c - w.post, w.sill, w.head, w.r, w.wall, GLASS, w.depth, w.trim, 0, 1, 1); if (w.sy1 > 0) window(f, lo, lo + c, w.wy1, w.sy1, lo + w.post + .02, lo + c - w.post - .02, w.ssill, w.shead, .05, w.wall, GLASS, w.depth, w.trim, 0, 1, 1); }
      P(a, b, w.sy1 > 0 ? w.sy1 : w.wy1, w.top, w.topMat); };
    double at = z0; for (auto& d : ds) { run(at, d.z - d.half); const double a = std::min(U(d.z - d.half), U(d.z + d.half)); doors(f, a, a + 2 * d.half, w, d.leaves); if (w.dy0 > w.bands[0].y1 + .001) P(d.z - d.half, d.z + d.half, w.bands[0].y1, w.dy0, w.bands[0].m); P(d.z - d.half, d.z + d.half, w.dy1, w.top, w.topMat); at = d.z + d.half; } run(at, z1);
  }
  /** an end: bands all round it, then a row of panes between the angles in `cuts` (pairs) */
  void end(const Skin& k, int part, const std::vector<Band>& bands, double wy0, double wy1, double sill, double head, const std::vector<std::array<double, 2>>& cuts, Mat wall, Mat pane, double r = .07) {
    const Face f{&k, part}; const int nu = near() ? 28 : 10; for (auto& b : bands) patch(f, -M_PI / 2, M_PI / 2, b.y0, b.y1, nu, near() ? std::max(1, (int)std::ceil((b.y1 - b.y0) / .2)) : (b.y1 - b.y0 > .4 ? 2 : 1), b.m);
    double at = -M_PI / 2; for (size_t q = 0; q <= cuts.size(); q++) { const double to = q < cuts.size() ? cuts[q][0] - .02 : M_PI / 2; if (to - at > 1e-3) patch(f, at, to, wy0, wy1, std::max(1, (int)std::ceil((to - at) * nu / M_PI)), near() ? 4 : 1, wall); if (q == cuts.size()) break; const double b = cuts[q][1] + .02; window(f, to, b, wy0, wy1, cuts[q][0], cuts[q][1], sill, head, r, wall, pane, .015, RUB, 0, std::max(1, (int)std::ceil((b - to) * 12 / M_PI * 2)), 6); at = b; }
  }
  /** the roof over a wall's top edge: domed across and down over the ends */
  void roof(const Skin& w, double rise, double rakeF, double rakeB, double sq, Mat m) { Skin d = w; d.t = {w.t.back()}; d.dome = true; d.rise = rise; d.rakeF = rakeF; d.rakeB = rakeB; d.sq = sq; const int n = near() ? 10 : 5; for (int s : {-1, 1}) patch({&d, s}, s > 0 ? -d.cf : d.cb, s > 0 ? -d.cb : d.cf, 0, 1, 1, n, m); for (int p : {-2, 2}) patch({&d, p}, -M_PI / 2, M_PI / 2, 0, 1, near() ? 28 : 10, n, m); }
  /** a moulding along the wall */
  void moulding(const Face& f, double u0, double u1, double y, double r, Mat m, double off = 0, int n = 1) { if (!near() && r < .03) return; std::vector<P3> p; for (int k = 0; k <= n; k++) { const double u = u0 + (u1 - u0) * k / n; p.push_back(f.at(u, y) + f.normal(u, y) * off); } pipe(p, r, 6, m); }
  void allRound(const Skin& k, double y, double r, Mat m, double off = 0) { for (int s : {-1, 1}) moulding({&k, s}, s > 0 ? -k.cf : k.cb, s > 0 ? -k.cb : k.cf, y, r, m, off); for (int p : {-2, 2}) moulding({&k, p}, -M_PI / 2, M_PI / 2, y, r, m, off, near() ? 24 : 8); }
  // ---- lettering laid on the wall. The game's world is left-handed (ride_port.cpp's root flip): seen from outside, a line of letters runs towards -u
  static const std::vector<std::vector<std::array<double, 2>>>& glyph(char c) {
    using S = std::vector<std::vector<std::array<double, 2>>>; static const std::map<char, S> F = {{'J', {{{4, 6}, {4, 1}, {3, 0}, {1, 0}, {0, 1}}}}, {'Z', {{{0, 6}, {4, 6}, {0, 0}, {4, 0}}}}, {'0', {{{1, 0}, {0, 1}, {0, 5}, {1, 6}, {3, 6}, {4, 5}, {4, 1}, {3, 0}, {1, 0}}}}, {'3', {{{0, 5}, {1, 6}, {3, 6}, {4, 5}, {4, 4}, {3, 3.2}, {1.6, 3.2}}, {{3, 3.2}, {4, 2.3}, {4, 1}, {3, 0}, {1, 0}, {0, 1}}}}, {'4', {{{3, 0}, {3, 6}, {0, 2}, {4, 2}}}}, {'7', {{{0, 6}, {4, 6}, {1.4, 0}}}},
      {'8', {{{1, 3.2}, {0, 4.1}, {0, 5.2}, {1, 6}, {3, 6}, {4, 5.2}, {4, 4.1}, {3, 3.2}, {1, 3.2}, {0, 2.3}, {0, .9}, {1, 0}, {3, 0}, {4, .9}, {4, 2.3}, {3, 3.2}}}}, {'9', {{{0, .8}, {1, 0}, {3, 0}, {4, 1}, {4, 5}, {3, 6}, {1, 6}, {0, 5}, {0, 3.6}, {1, 2.8}, {4, 3}}}}};
    const auto it = F.find(c); return it == F.end() ? strokes(c) : it->second;
  }
  void write(const Face& f, const std::string& s, double u, double y, double h, Mat m, double weight = .17, double off = .006) {
    if (!near()) return; const double q = h / 6, adv = q * 5.6, su = f.metres(u, y), hw = h * weight / 2, x0 = -(double)s.size() * adv / 2 + q * .8; const P3 up = f.at(u, y + .005) - f.at(u, y - .005); const double sv = .01 / std::max(.01, std::sqrt(moto::dot(up, up)));   // (sv: up a leaning wall a letter keeps its height)
    const auto P = [&](double x, double t) { return on(f, u - x / su, y + (t - h / 2) * sv, off, m); };
    for (size_t k = 0; k < s.size(); k++) for (auto& l : glyph(s[k])) for (size_t j = 0; j + 1 < l.size(); j++) { const double ax = x0 + adv * (double)k + l[j][0] * q, ay_ = l[j][1] * q, bx = x0 + adv * (double)k + l[j + 1][0] * q, by = l[j + 1][1] * q, L = std::max(1e-6, std::hypot(bx - ax, by - ay_)), dx = (bx - ax) / L * hw, dy = (by - ay_) / L * hw; const uint32_t a = P(ax - dx + dy, ay_ - dy - dx), b = P(bx + dx + dy, by + dy - dx), c = P(bx + dx - dy, by + dy + dx), d = P(ax - dx - dy, ay_ - dy + dx); i.insert(i.end(), {a, b, c, a, c, d}); }
  }
  void board(const Face& f, double u, double y, double w, double h, const std::string& s, double letter, const std::string& other = "", Mat plate = SIGN, Mat ink = LETTER) {   // other: what every second car says there (moto.gdshaderinc hides one of the two: an axle height of -1 or -2)
    const double su = f.metres(u, y), a = w / 2 / su; if (near()) window(f, u - a - .03 / su, u + a + .03 / su, y - h / 2 - .03, y + h / 2 + .03, u - a, u + a, y - h / 2, y + h / 2, .02, RUB, plate, .001, RUB, .004, 6, 1); else patch(f, u - a, u + a, y - h / 2, y + h / 2, 4, 1, plate, .012); if (!other.empty()) ay = -1; write(f, s, u, y, letter, ink, .18, .008); if (!other.empty()) { ay = -2; write(f, other, u, y, letter, ink, .18, .008); ay = 0; } }
  // ---- lamps, trucks, what stands on the roof
  void lamp(const Face& f, double u, double y, double r, Mat glass, Mat rim = CHROME) { const P3 n = f.normal(u, y), o = f.at(u, y); if (!near()) { if (r > .04) disc(o, n, r, .02, 12, glass); return; } if (r < .05) { lathe(o, n, {{0, r * 1.2}, {.012, r * 1.1}, {.016, 0}}, 12, glass); return; } lathe(o, n, {{-.05, r * 1.18}, {.012, r * 1.2}, {.026, r * 1.12}, {.022, r}}, 18, rim); lathe(o, n, {{.018, r * 1.02}, {.03, r * .7}, {.034, 0}}, 16, glass); }
  void truck(double z, double wb, double R, double gauge = .72, double frame = .98, bool inside = false, bool covered = false) {   // covered: behind a skirt, without its springs and motors
    for (double dz : {-wb / 2, wb / 2}) { ay = R; az = z + dz; for (int s : {-1, 1}) { const P3 o{s * gauge, R, z + dz}, X{(double)s, 0, 0}; if (!near()) { lathe(o, X, {{-.05, R + .02}, {.05, R - .01}, {.06, 0}}, 16, IRON); continue; } lathe(o, X, {{-.055, R + .025}, {-.03, R + .028}, {-.024, R}, {.05, R - .01}, {.055, R - .06}, {.02, R - .07}, {.03, .12}, {.07, .1}, {.075, 0}}, covered ? 18 : 24, IRON, true); if (!covered) lathe(o, X, {{.0505, R - .045}, {.056, R - .03}, {.0505, R - .012}}, 24, STEEL_); } rod({-gauge, R, z + dz}, {gauge, R, z + dz}, .06, 10, IRON); ay = az = 0; }
    const double L = wb / 2; for (int s : {-1, 1}) { const double x = s * (inside ? gauge - .2 : frame);
      pipe(Mesh::curve({{x, R + .06, z - L - .26}, {x, R + .12, z - L}, {x, R + .06, z - L * .5}, {x, R - .02, z}, {x, R + .06, z + L * .5}, {x, R + .12, z + L}, {x, R + .06, z + L + .26}}, near() ? 2 : 1), .055, 8, IRON); if (near()) for (double dz : {-L, L}) { box({x, R, z + dz}, {.05, .09, .1}, IRON); disc({x + s * .05, R, z + dz}, {(double)s, 0, 0}, .07, .03, 14, STEEL_); }
      if (near() && !covered) for (double dz : {-.16, .16}) for (int k = 0; k < 4; k++) lathe({x, R + .05 + k * .05, z + dz}, {0, 1, 0}, {{0, .05}, {.018, .066}, {.036, .05}}, 8, IRON); rod({x, R + .26, z - .26}, {x, R + .26, z + .26}, .03, 8, IRON); box({s * gauge, .13, z}, {.035, .035, wb * .22}, IRON); }
    box({0, R + .14, z}, {frame - .04, .07, .18}, IRON); if (near() && !covered) for (double dz : {-L * .5, L * .5}) lathe({-.4, R + .03, z + dz}, {1, 0, 0}, {{0, .12}, {.04, .17}, {.76, .17}, {.8, .12}}, 14, IRON);
  }
  static constexpr Mat STEEL_ = CAST;
  /** a trolley pole: its turntable and springs, the pole trailing back to the wire, the wheel, the rope down to its catcher */
  void trolley(double y, double z, P3 tip, P3 catcher) { box({0, y, z}, {.3, .025, .55}, IRON); lathe({0, y + .02, z}, {0, 1, 0}, {{0, .16}, {.06, .15}, {.08, .08}, {.16, .07}, {.17, 0}}, 18, IRON); const P3 a{0, y + .2, z}, d = moto::unit(tip - a); for (int s : {-1, 1}) { rod({s * .1, y + .12, z + .32}, P3{s * .05, y + .2, z} + d * .7, near() ? .022 : .012, 8, IRON); box({s * .07, y + .14, z + .05}, {.02, .1, .22}, IRON); }
    pipe({a - d * .3, a, a + d * 2, tip}, [](double t) { return .034 - .014 * t; }, 8, IRON); lathe(tip + P3{-.025, .03, 0}, {1, 0, 0}, {{0, .03}, {0, .06}, {.018, .045}, {.032, .045}, {.05, .06}, {.05, .03}}, 12, cablecar::BRASS); box(tip - d * .06, {.035, .03, .08}, IRON); if (near()) pipe(Mesh::curve({tip - d * .4, tip * .5 + catcher * .5 + P3{0, -.35, 0}, catcher}, 5), .005, 4, IRON); }
  /** a single-arm pantograph up to the wire: its knee ahead (dir 1) of its foot */
  void pantograph(double y, double z, double top, int dir) {
    for (double x : {-.42, .42}) { rod({x, y + .14, z - .55}, {x, y + .14, z + .55}, .022, 8, IRON); for (double dz : {-.45, .45}) { lathe({x, y, z + dz}, {0, 1, 0}, {{0, .035}, {.02, .055}, {.04, .035}, {.06, .055}, {.08, .035}, {.1, .055}, {.13, .03}}, 12, GREY); } } for (double dz : {-.5, .5}) rod({-.42, y + .14, z + dz}, {.42, y + .14, z + dz}, .022, 8, IRON);
    const double f = z - dir * .42, h = top - y - .2, kz = z + dir * .95, ky = y + .16 + h * .42; const P3 foot{0, y + .18, f}, knee{0, ky, kz}, hd{0, top - .07, z - dir * .1}; pipe({foot, knee}, [](double t) { return .05 - .015 * t; }, 10, IRON); rod({.09, y + .18, f + dir * .22}, {.05, ky - .05, kz + dir * .05}, .014, 6, IRON); rod({-.18, y + .18, f}, {.18, y + .18, f}, .045, 10, IRON); rod({-.12, ky, kz}, {.12, ky, kz}, .035, 8, IRON); for (int s : {-1, 1}) rod({s * .1, ky, kz}, {s * .32, hd.y, hd.z}, .02, 8, IRON); rod({0, ky - .02, kz}, {0, hd.y - .04, hd.z}, .008, 4, IRON); rod({-.36, hd.y, hd.z}, {.36, hd.y, hd.z}, .018, 8, IRON);
    for (double dz : {-.17, .17}) { pipe(Mesh::curve({{-.86, top - .2, hd.z + dz}, {-.72, top - .03, hd.z + dz}, {-.5, top, hd.z + dz}, {.5, top, hd.z + dz}, {.72, top - .03, hd.z + dz}, {.86, top - .2, hd.z + dz}}, near() ? 4 : 1), .018, 6, IRON); box({0, top + .012, hd.z + dz}, {.5, .012, .022}, CAST); } for (int s : {-1, 1}) rod({s * .36, hd.y, hd.z - .17}, {s * .36, hd.y, hd.z + .17}, .014, 6, IRON);
  }
  /** a gangway's folded rubber from z0 to z1 */
  void bellows(double z0, double z1, double w, double y0, double y1, int folds) { const int R = near() ? folds * 2 : 1, C = near() ? 32 : 12; std::vector<P3> g; for (int r = 0; r <= R; r++) { const double in = near() && r % 2 ? .045 : 0; for (int c = 0; c < C; c++) { const double a = 2 * M_PI * c / C, p = 2 / 7.0; g.push_back({(w - in) * std::copysign(std::pow(std::fabs(std::cos(a)), p), std::cos(a)), (y0 + y1) / 2 + ((y1 - y0) / 2 - in) * std::copysign(std::pow(std::fabs(std::sin(a)), p), std::sin(a)), z0 + (z1 - z0) * r / R}); } } sheet(g, R + 1, C, true, RUB); }
  /** a low rounded casing on the roof */
  void casing(double z0, double z1, double y0, double h, double w, Mat m, bool grilles = true) { const double r = std::min(.25, (z1 - z0) / 4), y = y0; body({{z0, y, w * .9, h * .72, 5}, {z0 + r, y, w, h, 6}, {z1 - r, y, w, h, 6}, {z1, y, w * .9, h * .72, 5}}, near() ? 14 : 10, m); if (grilles && near()) for (int s : {-1, 1}) for (int k = 0; k < 5; k++) box({s * w * .985, y + h * (.18 + k * .12), (z0 + z1) / 2}, {.02, h * .03, (z1 - z0) * .32}, RUB); }
  void wiper(const Face& f, double u, double y0, double y1, double lean) { if (!near()) return; const P3 a = f.at(u, y0) + f.normal(u, y0) * .03, b = f.at(u + lean, y1) + f.normal(u + lean, y1) * .02; rod(a, a * .4 + b * .6, .008, 5, RUB); rod(a * .7 + b * .3, b, .006, 5, RUB); disc(a - f.normal(u, y0) * .02, f.normal(u, y0), .025, .03, 8, RUB); }
  void mirror(P3 at, P3 arm, int s) { (void)s; if (!near()) return; pipe({arm, arm * .5 + at * .5 + P3{0, .04, 0}, at}, .012, 6, RUB); body({{at.z - .03, at.y, .06, .12, 4, at.x}, {at.z + .04, at.y, .07, .13, 4, at.x}}, 12, RUB); }
  /** end for end, wheels and all */
  void about(size_t from = 0) { for (size_t k = from; k < v.size(); k++) v[k].axle[1] = -v[k].axle[1]; turn(from); }
  void floorPan(double w, double y, double z0, double z1) { box({0, y, (z0 + z1) / 2}, {w, .03, (z1 - z0) / 2}, IRON); }
};

inline std::function<double(double)> arches(std::vector<double> zs, double y, double up, double half) { return [=](double z) { double h = 0; for (double c : zs) { const double t = std::fabs(z - c) / half; if (t < 1) h = std::max(h, std::pow(1 - std::pow(t, 5), .5)); } return y + up * h; }; }
constexpr double TOP_WIRE = 5.62;   // under overhead.hpp's wire at 5.8 where it sags

// ---- San Francisco
struct PccDress { std::array<double, 3> lower, belt, upper, roof; const char* number; };
inline const std::array<PccDress, 6>& pccDresses() {   // bart_trains.hpp PCC_LIVERIES, and the number of the car that wears each
  static const std::array<PccDress, 6> d = {{{{.14, .32, .22}, {.84, .3, .14}, {.9, .86, .72}, {.88, .88, .84}, "1077"}, {{.22, .4, .3}, {.72, .15, .14}, {.9, .87, .74}, {.62, .64, .6}, "1040"}, {{.9, .72, .18}, {.2, .35, .22}, {.9, .72, .18}, {.3, .34, .3}, "1080"},
    {{.2, .36, .3}, {.9, .86, .74}, {.9, .86, .74}, {.72, .72, .68}, "1055"}, {{.66, .16, .14}, {.9, .84, .66}, {.9, .84, .66}, {.56, .3, .26}, "1056"}, {{.3, .44, .3}, {.94, .6, .2}, {.92, .9, .8}, {.62, .64, .6}, "1058"}}}; return d;
}
inline Car pcc(int livery, int fine, bool open = false) {
  const PccDress& D = pccDresses()[(size_t)std::clamp(livery, 0, 5)]; Car c; c.fine = fine; c.open = open; c.wheelR = .33; c.paint(LOWER, GLOSS, D.lower); c.paint(BELT, GLOSS, D.belt); c.paint(UPPER, GLOSS, D.upper); c.paint(ROOFC, DULL, D.roof); c.paint(GLASS, PANE, {.635, .22, .66}); c.paint(FRONT, CABPANE, {.635, .22, .66}); c.paint(REAR, REARPANE, {.635, .22, .66}); c.paint(SIGN, LIT, {.96, .92, .78}); c.paint(LETTER, GLOSS, {.05, .05, .06}); c.paint(NUMBER, GLOSS, livery == 2 ? std::array<double, 3>{.2, .35, .22} : D.upper); c.paint(ALU, STEEL, {0, 0, 0}); c.paint(RUB, BELLOWS, {0, 0, 0}); c.paint(GREY, DULL, {.4, .38, .35});
  const double L = 7.1, N = 1.55, C = L - N, W = 1.32; Skin k; k.cf = C; k.cb = -C; k.e = 2.4;
  k.t = {{.42, W - .10, N - .12, N - .12}, {.62, W - .035, N - .03, N - .03}, {.9, W, N, N}, {1.5, W, N, N}, {1.62, W, N - .02, N - .02}, {2.0, W - .015, N - .17, N - .1}, {2.4, W - .05, N - .36, N - .2}, {2.66, W - .085, N - .46, N - .28}};
  Flank f; f.bands = {{.42, .82, LOWER}, {.82, 1.42, LOWER}, {1.42, 1.58, BELT}}; f.wy0 = 1.58; f.wy1 = 2.36; f.sill = 1.67; f.head = 2.32; f.r = .07; f.pitch = .735; f.post = .045; f.wall = UPPER; f.sy1 = 2.6; f.ssill = 2.40; f.shead = 2.55; f.top = 2.66; f.dy0 = .82; f.dy1 = 2.52; f.dsill = 1.12; f.dhead = 2.42; f.leaf = LOWER; f.low = arches({-4.8, 4.8}, .42, .17, 1.32);
  c.side(k, 1, -C, C, f, {{4.93, .56}, {-.79, .6}}); c.side(k, -1, -C, C, f, {});
  const auto A = [&](double x) { return angleAt(x / W, 2.4); };
  c.end(k, 2, {{.42, 1.42, LOWER}, {1.42, 1.58, BELT}, {2.42, 2.66, UPPER}}, 1.58, 2.42, 1.67, 2.36, {{-1.42, -.86}, {-.80, -.035}, {.035, .80}, {.86, 1.42}}, UPPER, FRONT, .08); c.end(k, -2, {{.42, 1.42, LOWER}, {1.42, 1.58, BELT}, {2.42, 2.66, UPPER}}, 1.58, 2.42, 1.67, 2.32, {{-1.42, -.75}, {-.66, .66}, {.75, 1.42}}, UPPER, REAR, .08);
  c.roof(k, .23, .75, .75, .9, ROOFC); for (double y : {1.42, 1.58}) { for (int p : {-2, 2}) c.moulding({&k, p}, -M_PI / 2, M_PI / 2, y, .010, ALU, 0, 20); c.moulding({&k, -1}, -C, C, y, .010, ALU); c.moulding({&k, 1}, 1.39, C, y, .010, ALU); c.moulding({&k, 1}, -4.37, .19, y, .010, ALU); } c.allRound(k, 2.66, .014, UPPER, .006);
  const Face F{&k, 2}, B{&k, -2}; c.board(F, 0, 2.535, 1.12, .15, geo::words::thing("rail.front"), .066, geo::words::thing("rail.back")); c.board({&k, 1}, -3.95, 2.0, .60, .13, geo::words::thing("rail.line"), .085); c.board(B, 0, 2.53, .5, .14, geo::words::thing("rail.line"), .085);
  // the front: the lamp in its chrome, wings beside it, the bumper, wipers, mirrors
  c.lamp(F, 0, 1.12, .115, HEADLAMP); for (int s : {-1, 1}) { if (c.near()) for (int q = 0; q < 3; q++) c.moulding(F, s * .2, s * (.62 - q * .13), 1.17 - q * .05, .009, livery == 1 ? BELT : ALU, .002, 8); c.lamp(F, s * A(.86), 1.12, .045, AMBER); c.lamp(B, s * A(.78), 1.02, .07, TAILLAMP); c.lamp(B, s * A(.78), 1.22, .045, AMBER); c.wiper(F, s * .12, 1.69, 2.25, s * .2); const Face S{&k, s}; const P3 q = S.at(-s * 5.4, 2.05); c.mirror(q + P3{s * .2, 0, .32}, q + P3{0, .1, 0}, s); }
  for (int p : {-2, 2}) { const Face E{&k, p}; for (int q = 0; q < 3; q++) c.moulding(E, -A(.86), A(.86), .56 + q * .06, .032, ALU, .045, 14); c.write(E, D.number, 0, .86, .13, NUMBER, .2); if (p < 0) { c.lamp(E, 0, 2.31 + .11, .035, TAILLAMP); } }
  for (int s : {-1, 1}) { c.write({&k, s}, D.number, s * (s > 0 ? -3.95 : 4.6), 1.18, .13, NUMBER, .2); c.write({&k, s}, geo::words::thing("rail.owner"), s * 2.4, 1.18, .10, NUMBER, .16); }
  // roof: the long ventilator hood, the pole with its catcher
  c.body({{-3.6, 2.86, .2, .03, 3}, {-3.1, 2.90, .42, .11, 4}, {-.6, 2.90, .44, .12, 4}, {1.6, 2.88, .36, .08, 4}, {2.4, 2.85, .15, .03, 3}}, 28, ROOFC); if (c.near()) for (int s : {-1, 1}) for (int q = 0; q < 7; q++) c.box({s * .435, 2.92, -3 + q * .42}, {.012, .03, .14}, RUB);
  c.trolley(2.90, -L + 1.6, {0, 5.7, -L - 5.6}, {0, 1.4, -L - .1}); c.lathe({0, 1.32, -L - .02}, {0, 0, -1}, {{0, .1}, {.03, .12}, {.09, .12}, {.11, .08}, {.11, 0}}, 18, RUB);
  c.floorPan(W - .12, .45, -C - .9, C + .9); for (double z : {-4.8, 4.8}) c.truck(z, 1.8, .33, .72, .96); c.casing(-2.2, 1.4, .36, .13, .8, IRON, false); return c;
}
inline Car witt(int fine, bool open = false) {
  Car c; c.fine = fine; c.open = open; c.wheelR = .36; const std::array<double, 3> cab{.57, .27, .66}; c.paint(LOWER, GLOSS, {.86, .42, .06}); c.paint(BELT, GLOSS, {.92, .86, .68}); c.paint(UPPER, GLOSS, {.86, .42, .06}); c.paint(ROOFC, DULL, {.34, .27, .22}); c.paint(ACCENT, GLOSS, {.05, .05, .05}); c.paint(GLASS, PANE, cab); c.paint(FRONT, CABPANE, cab); c.paint(REAR, REARPANE, cab); c.paint(SIGN, LIT, {.96, .92, .78}); c.paint(LETTER, GLOSS, {.05, .05, .06}); c.paint(NUMBER, GLOSS, {.05, .05, .05}); c.paint(ALU, STEEL, {0, 0, 0}); c.paint(RUB, BELLOWS, {0, 0, 0}); c.paint(GREY, DULL, {.4, .38, .35});
  const double L = 6.9, N = .62, C = L - N, W = 1.2; Skin k; k.cf = C; k.cb = -C; k.e = 2.6; k.t = {{.66, W - .06, N - .05, N - .05}, {.95, W, N, N}, {1.8, W, N, N}, {2.72, W, N - .03, N - .03}};
  Flank f; f.bands = {{.66, .96, LOWER}, {.96, 1.72, LOWER}, {1.72, 1.80, BELT}}; f.wy0 = 1.80; f.wy1 = 2.50; f.sill = 1.87; f.head = 2.46; f.r = .03; f.pitch = .80; f.post = .065; f.depth = .035; f.wall = UPPER; f.sy1 = 2.70; f.ssill = 2.53; f.shead = 2.66; f.top = 2.72; f.dy0 = .96; f.dy1 = 2.5; f.dsill = 1.5; f.dhead = 2.42; f.trim = cablecar::WOOD; f.leaf = UPPER;
  c.side(k, 1, -C, C, f, {{5.72, .5, 2}, {.05, .84, 4}}); c.side(k, -1, -C, C, f, {});
  for (int p : {-2, 2}) c.end(k, p, {{.66, 1.72, LOWER}, {1.72, 1.80, BELT}, {2.52, 2.72, UPPER}}, 1.80, 2.52, 1.87, 2.47, {{-1.40, -.62}, {-.52, .52}, {.62, 1.40}}, UPPER, p > 0 ? FRONT : REAR, .03);
  // the panels' black lining, the letter board, rails and a guard under the doors
  for (int s : {-1, 1}) { const Face S{&k, s}; const auto U = [&](double z) { return -s * z; }; for (auto r : std::vector<std::array<double, 2>>{{-6.15, -.95}, {1.05, 5.1}}) { for (double y : {1.06, 1.62}) c.moulding(S, U(r[0]), U(r[1]), y, .006, ACCENT, .001); if (c.near()) for (double z : r) c.rod(S.at(U(z), 1.06), S.at(U(z), 1.62), .006, 5, ACCENT); } c.write(S, "1814", U(3.1), 1.34, .20, NUMBER, .2); c.write(S, "SERVIZIO TRANVIARIO MILANO", U(-3.5), 1.34, .11, NUMBER, .16); }
  c.allRound(k, .70, .022, ACCENT, .004); c.allRound(k, 2.72, .035, ROOFC, .03);
  c.roof(k, .22, .35, .35, 1.0, ROOFC); c.body({{-5.6, 2.96, .35, .03, 5}, {-5.3, 3.0, .52, .13, 8}, {5.3, 3.0, .52, .13, 8}, {5.6, 2.96, .35, .03, 5}}, 32, ROOFC); if (c.near()) for (int s : {-1, 1}) for (int q = 0; q < 12; q++) { c.box({s * .522, 3.02, -4.9 + q * .89}, {.006, .045, .3}, GLASS); c.box({s * .526, 2.965, -4.9 + q * .89}, {.01, .008, .32}, UPPER); }
  if (c.near()) for (int s : {-1, 1}) { c.box({s * .74, 2.93, 0}, {.10, .012, 5.2}, cablecar::PLANK); }
  const Face F{&k, 2}, B{&k, -2}; c.board(F, 0, 2.62, .92, .15, geo::words::thing("rail.frontShort"), .10, geo::words::thing("rail.back")); c.board(B, 0, 2.62, .92, .15, "MILANO", .10); c.write(F, "1814", 0, 1.60, .13, NUMBER, .2); c.write(B, "1814", 0, 1.60, .13, NUMBER, .2);
  { const P3 o = F.at(0, 1.35); c.lathe(o, {0, 0, 1}, {{-.02, .08}, {.05, .16}, {.12, .175}, {.14, .165}}, 26, CHROME); c.lathe(o, {0, 0, 1}, {{.125, .16}, {.15, .1}, {.155, 0}}, 24, HEADLAMP); } c.lamp(B, 0, 1.35, .08, TAILLAMP); for (int s : {-1, 1}) { c.lamp(B, s * .7, 1.15, .05, TAILLAMP); c.lamp(F, s * .8, 1.15, .04, AMBER); }
  c.wiper(F, .12, 1.88, 2.36, -.22);
  for (int e : {-1, 1}) { c.box({0, .74, e * (L + .05)}, {.7, .06, .07}, IRON); c.box({0, .60, e * (L + .10)}, {.08, .06, .16}, IRON); for (int q = 0; q < (c.near() ? 11 : 1); q++) c.box({c.near() ? -.85 + q * .17 : 0, .24, e * (L - .35)}, {c.near() ? .05 : .85, .10, .02}, cablecar::PLANK); for (int s : {-1, 1}) c.rod({s * .75, .7, e * (L - .4)}, {s * .75, .3, e * (L - .36)}, .014, 6, IRON); }
  for (auto d : std::vector<std::array<double, 2>>{{5.72, .5}, {.05, .84}}) { c.box({W + .02, .44, d[0]}, {.16, .02, d[1]}, cablecar::PLANK); for (double q : {-1.0, 1.0}) { c.rod({W + .02, .44, d[0] + q * d[1]}, {W - .05, .70, d[0] + q * d[1]}, .014, 6, IRON); c.rod({W + .035, 1.1, d[0] + q * (d[1] + .05)}, {W + .035, 1.95, d[0] + q * (d[1] + .05)}, .013, 8, cablecar::BRASS); } }
  c.trolley(3.14, -L + 2.4, {0, 5.7, -L - 4.6}, {0, 1.6, -L - .06}); c.floorPan(W - .1, .70, -L + .4, L - .4); for (int e : {-1, 1}) c.truck(e * (L - 2), 1.6, .36, .72, .94); for (int s : {-1, 1}) c.box({s * .85, .52, -.3}, {.14, .14, 1.1}, IRON); c.lathe({-.5, .5, 1.3}, {1, 0, 0}, {{0, .1}, {.04, .16}, {.96, .16}, {1, .1}}, 14, IRON); return c;
}
inline Car lrv(int fine, bool open = false) {
  Car c; c.fine = fine; c.open = open; c.wheelR = .33; const std::array<double, 3> cab{.645, .23, .68}; c.paint(LOWER, GLOSS, {.78, .10, .13}); c.paint(BELT, GLOSS, {.32, .33, .35}); c.paint(UPPER, GLOSS, {.80, .81, .83}); c.paint(ROOFC, DULL, {.72, .73, .75}); c.paint(MASK, GLOSS, {.035, .037, .042}); c.paint(ACCENT, GLOSS, {.60, .62, .65}); c.paint(GLASS, PANE, cab); c.paint(FRONT, CABPANE, cab); c.paint(REAR, REARPANE, cab); c.paint(SIGN, GLOSS, {.02, .02, .02}); c.paint(LETTER, LIT, {1, .60, .10}); c.paint(NUMBER, GLOSS, {.12, .12, .13}); c.paint(ALU, STEEL, {0, 0, 0}); c.paint(RUB, BELLOWS, {0, 0, 0}); c.paint(GREY, DULL, {.66, .67, .69});
  const double L = 11.5, N = 1.25, C = L - N, W = 1.33, J = .27; const size_t from = c.v.size(); (void)from;
  for (int h : {-1, 1}) {   // two halves on the joint: the leading one faces +z, the other is the same turned about
    const size_t at = c.v.size(); Skin k; k.cf = C; k.cb = J; k.e = 3.0; k.eb = 5; k.t = {{.40, W - .10, N - .16, .03}, {.72, W, N, .03}, {1.0, W, N, .03}, {1.42, W, N - .12, .03}, {1.95, W - .015, N - .42, .03}, {2.42, W - .05, N - .74, .03}, {2.66, W - .08, N - .86, .03}}; k.cb = J + .03;
    Flank f; f.bands = {{.40, .72, BELT}, {.72, .93, LOWER}, {.93, 1.40, UPPER}}; f.wy0 = 1.40; f.wy1 = 2.46; f.sill = 1.47; f.head = 2.36; f.r = .06; f.pitch = 1.4; f.post = .035; f.depth = .006; f.wall = MASK; f.top = 2.66; f.topMat = UPPER; f.dy0 = .80; f.dy1 = 2.56; f.dsill = 1.12; f.dhead = 2.42; f.leaf = ACCENT; f.low = arches({0, 8.9}, .40, .20, 1.35);
    for (int s : {-1, 1}) { c.side(k, s, k.cb, C, f, {{3.0, .68}, {8.2, .68}}); const Face S{&k, s}; c.moulding(S, s > 0 ? -C : k.cb, s > 0 ? -k.cb : C, .93, .006, MASK); c.write(S, "2042", -s * 9.6, 1.17, .16, NUMBER, .2); c.write(S, geo::words::thing("rail.city"), -s * 5.6, 1.17, .13, NUMBER, .16); c.board(S, -s * 5.6, 2.40, .9, .13, geo::words::thing("lightRail.line"), .085); for (double d : {3.0, 8.2}) c.lamp(S, -s * d, 2.61, .025, AMBER); }
    c.end(k, 2, {{.40, .72, BELT}, {.72, .93, LOWER}, {.93, 1.30, UPPER}, {2.44, 2.66, MASK}}, 1.30, 2.44, 1.38, 2.40, {{-1.36, -.93}, {-.84, .84}, {.93, 1.36}}, MASK, h > 0 ? FRONT : REAR, .10); c.patch({&k, -2}, -M_PI / 2, M_PI / 2, .40, 2.655, 12, 2, MASK); c.end(k, -2, {}, 2.655, 2.66, 2.656, 2.658, {}, MASK, GLASS);
    c.roof(k, .30, .22, 0, .55, ROOFC); const Face F{&k, 2}; const auto A = [&](double x) { return angleAt(x / W, 3.0); }; c.board(F, 0, 2.545, 1.15, .16, h > 0 ? geo::words::thing("lightRail.front") : geo::words::thing("lightRail.line"), .10, h > 0 ? geo::words::thing("lightRail.back") : "");
    for (int s : {-1, 1}) { const double u = s * A(.86); c.window(F, u - .16, u + .16, .98, 1.22, u - .13, u + .13, 1.01, 1.19, .06, MASK, MASK, .02, RUB, .003, 3, 1); c.lamp(F, u - s * .05, 1.10, .055, h > 0 ? HEADLAMP : TAILLAMP); c.lamp(F, u + s * .07, 1.10, .035, AMBER); c.wiper(F, s * .22, 1.36, 2.1, s * .22); const P3 q = Face{&k, s}.at(-s * (C - .1), 2.25); c.mirror(q + P3{s * .22, -.05, .35}, q, s); }
    c.write(F, "2042", 0, 1.12, .13, NUMBER, .2); c.box({0, .62, L + .02}, {.16, .10, .20}, IRON); c.lathe({0, .62, L + .2}, {0, 0, 1}, {{0, .15}, {.05, .16}, {.07, .06}, {.09, 0}}, 16, IRON); c.moulding(F, -A(1.1), A(1.1), .46, .035, RUB, .02, 14);
    c.casing(4.3, 8.7, 2.98, .20, .74, GREY); c.casing(1.0, 1.9, 2.97, .12, .55, GREY); if (c.near()) for (double z : {5.4, 7.4}) c.lathe({0, 3.17, z}, {0, 1, 0}, {{0, .3}, {.02, .3}, {.025, .27}, {.012, .25}, {.012, 0}}, 24, RUB);
    c.floorPan(W - .14, .43, k.cb, C + .7); c.truck(8.9, 1.7, .33, .72, .98, false, true); c.casing(2.2, 6.6, .42, .14, .95, IRON, false); if (h < 0) c.about(at);
  }
  c.bellows(-J - .02, J + .02, W - .07, .5, 2.88, 7); c.truck(0, 1.7, .33, .72, .98, false, true); c.pantograph(2.98, 2.9, TOP_WIRE, 1); return c;
}

// ---- Paris. role 0 a middle car, 1 the head, 2 the tail
inline Car mp73(int role, int fine, bool open = false) {
  Car c; c.fine = fine; c.open = open; c.wheelR = .49; const std::array<double, 3> cab{.58, .28, .80}, jade{.10, .56, .47}; c.paint(LOWER, GLOSS, jade); c.paint(BELT, GLOSS, {.20, .21, .22}); c.paint(ROOFC, DULL, {.66, .67, .68}); c.paint(MASK, GLOSS, {.05, .055, .06}); c.paint(ACCENT, GLOSS, {.90, .91, .91}); c.paint(GLASS, PANE, cab); c.paint(FRONT, CABPANE, cab); c.paint(REAR, REARPANE, cab); c.paint(SIGN, LIT, {.93, .94, .90}); c.paint(LETTER, GLOSS, {.05, .07, .16}); c.paint(NUMBER, GLOSS, jade); c.paint(ALU, STEEL, {0, 0, 0}); c.paint(RUB, BELLOWS, {0, 0, 0}); c.paint(GREY, DULL, {.4, .4, .4});
  const double L = 7.46, N = .34, C = L - N, W = 1.2; const bool front = role == 1; const auto shape = [&](double n) { return std::vector<Sec>{{.86, W - .09, .30, n - .04}, {1.05, W - .02, .32, n}, {1.4, W, .32, n}, {1.95, W, .32, n - .02}, {2.6, W - .025, .32, n - .10}, {2.98, W - .10, .30, n - .17}}; };
  Skin k; k.cf = 7.12; k.cb = -7.12; k.e = 7; k.t = shape(.32); (void)C; (void)N; if (role) { k.t.clear(); for (auto s : shape(.34)) { k.t.push_back({s.y, s.w, s.nb, s.nf}); } k.e = 4.2; k.eb = 7; }   // built with its cab, if any, ahead; a tail is turned about at the end
  Flank f; f.bands = {{.86, 1.02, LOWER}, {1.02, 1.12, LOWER}, {1.12, 1.80, PAINT}}; f.wy0 = 1.80; f.wy1 = 2.74; f.sill = 1.90; f.head = 2.68; f.r = .09; f.pitch = 1.15; f.post = .06; f.wall = PAINT; f.top = 2.98; f.topMat = PAINT; f.dy0 = 1.02; f.dy1 = 2.90; f.dsill = 1.72; f.dhead = 2.70; f.leaf = PAINT; f.depth = .015;
  for (int s : {-1, 1}) { std::vector<Door> d = {{-5.4, .66}, {-1.8, .66}, {1.8, .66}, {5.4, .66}}; c.side(k, s, k.cb, k.cf, f, d); const Face S{&k, s}; c.moulding(S, s > 0 ? -k.cf : k.cb, s > 0 ? -k.cb : k.cf, 2.955, .014, LOWER); for (auto& q : d) c.lamp(S, -s * q.z, 2.935, .022, AMBER); c.write(S, role ? "3512" : "4506", -s * 3.6, 1.46, .11, NUMBER, .18); }
  const std::vector<Band> eb = {{.86, 1.12, LOWER}, {1.12, 1.62, PAINT}, {2.72, 2.98, PAINT}};
  if (role) {   // the cab: two large screens beside the middle door, the lamps low in a dark strip, the terminus over it
    const auto A = [&](double x) { return angleAt(x / W, 4.2); }; const Face F{&k, 2}; c.end(k, 2, eb, 1.62, 2.72, 1.76, 2.66, {{-A(1.13), -A(.40)}, {-A(.27), A(.27)}, {A(.40), A(1.13)}}, MASK, front ? FRONT : REAR, .07); for (int s : {-1, 1}) { const double u = s * A(.80); c.window(F, u - .20, u + .20, 1.18, 1.42, u - .19, u + .19, 1.19, 1.41, .10, MASK, MASK, .002, RUB, .004, 3, 1); c.lamp(F, u - .08, 1.30, .06, front ? HEADLAMP : TAILLAMP); c.lamp(F, u + .09, 1.30, .06, front ? HEADLAMP : TAILLAMP); c.moulding(F, s * A(.335), s * A(.336), 1.1, .002, RUB); if (c.near()) { c.rod(F.at(s * A(.335), 1.12) + P3{0, 0, .003}, F.at(s * A(.335), 2.70) + P3{0, 0, .003}, .008, 5, RUB); c.rod(F.at(s * A(.45), 1.2) + P3{0, 0, .05}, F.at(s * A(.45), 1.62) + P3{0, 0, .05}, .013, 7, ALU); } c.wiper(F, s * A(.75), 1.74, 2.4, s * -.16); }
    c.board(F, 0, 2.83, .9, .15, geo::words::thing("metro.front"), .10, geo::words::thing("metro.back")); c.write(F, "3512", 0, 1.35, .10, NUMBER, .18); c.box({0, .78, L + .04}, {.2, .09, .08}, IRON); c.lathe({0, .78, L + .02}, {0, 0, 1}, {{0, .12}, {.08, .13}, {.10, 0}}, 16, IRON); for (int s : {-1, 1}) c.box({s * .7, .80, L - .10}, {.22, .04, .10}, IRON);
  }
  for (int p : {-2, 2}) if (!role || p < 0) { const Face E{&k, p}; const auto A = [&](double x) { return angleAt(x / W, 7); }; c.end(k, p, eb, 1.62, 2.72, 1.70, 2.62, {{-A(1.0), -A(.45)}, {-A(.32), A(.32)}, {A(.45), A(1.0)}}, PAINT, REAR, .06); if (c.near()) { for (int s : {-1, 1}) c.rod(E.at(s * A(.38), 1.0) + P3{0, 0, p > 0 ? .004 : -.004}, E.at(s * A(.38), 2.85) + P3{0, 0, p > 0 ? .004 : -.004}, .010, 5, RUB); } c.box({0, .74, (p > 0 ? 1 : -1) * (L + .05)}, {.07, .07, .09}, IRON); for (int s : {-1, 1}) c.pipe(Mesh::curve({E.at(s * A(.7), 1.0), {s * .72, .72, (p > 0 ? 1 : -1) * (L + .10)}, {s * .74, .66, (p > 0 ? 1 : -1) * (L + .14)}}, 3), .02, 6, RUB); }
  c.roof(k, .46, .12, .12, .62, ROOFC); c.allRound(k, 2.98, .016, ALU, .004); if (c.near()) for (int q = 0; q < 6; q++) c.casing(-6.2 + q * 2.28, -5.2 + q * 2.28, 3.42, .07, .42, ROOFC, false);
  // the running gear: rubber tyres outside, steel safety wheels behind them, the small guide wheels lying flat at the corners, the shoes; boxes of gear between
  for (double z : {-4.9, 4.9}) { for (double dz : {-1.0, 1.0}) { c.ay = .49; c.az = z + dz; for (int s : {-1, 1}) { const P3 o{s * .99, .49, z + dz}, X{(double)s, 0, 0}; c.lathe(o, X, {{-.13, .30}, {-.14, .42}, {-.10, .48}, {0, .49}, {.10, .48}, {.14, .42}, {.13, .30}}, 30, RUBBER); c.lathe(o, X, {{.12, .30}, {.08, .27}, {.02, .14}, {.09, .12}, {.10, 0}}, 20, CAST, true); if (c.near()) for (int q = 0; q < 8; q++) { const double a = M_PI * q / 4; c.disc(o + P3{s * .05, std::sin(a) * .2, std::cos(a) * .2}, X, .022, .03, 6, IRON); } if (c.near()) c.lathe({s * .72, .49, z + dz}, X, {{-.05, .47}, {-.03, .45}, {.05, .44}, {.05, .1}}, 20, IRON, true); } c.rod({-.99, .49, z + dz}, {.99, .49, z + dz}, .07, 10, IRON); c.ay = c.az = 0; }
    for (double dz : {-1.62, 1.62}) for (int s : {-1, 1}) { c.lathe({s * 1.06, .30, z + dz}, {0, 1, 0}, {{0, .10}, {.02, .17}, {.09, .17}, {.11, .10}, {.12, 0}}, 20, RUBBER); c.rod({s * 1.06, .28, z + dz}, {s * 1.06, .66, z + dz}, .035, 8, IRON); c.box({s * .95, .64, z + dz * .92}, {.12, .05, .16}, IRON); } for (int s : {-1, 1}) { c.box({s * .8, .66, z}, {.06, .10, 1.6}, IRON); c.box({s * 1.12, .26, z}, {.06, .03, .28}, cablecar::PLANK); for (double dz : {-.2, .2}) if (c.near()) for (int q = 0; q < 5; q++) c.lathe({s * .9, .62 + q * .04, z + dz}, {0, 1, 0}, {{0, .06}, {.014, .08}, {.028, .06}}, 10, IRON); } c.box({0, .62, z}, {.8, .10, .3}, IRON); }
  c.floorPan(W - .12, .88, -7.1, 7.1); for (int s : {-1, 1}) for (auto q : std::vector<std::array<double, 3>>{{-1.7, .8, .17}, {.1, .7, .21}, {1.75, .6, .16}}) { c.box({s * .82, .86 - q[2], q[0]}, {.24, q[2], q[1]}, IRON); if (c.near()) c.box({s * 1.065, .86 - q[2], q[0]}, {.006, q[2] * .7, q[1] * .8}, BELT); } if (role == 2) c.about(); return c;
}
inline Car citadis(int role, int fine, bool open = false) {
  Car c; c.fine = fine; c.open = open; c.wheelR = .30; const std::array<double, 3> cab{.64, .09, .66}; c.paint(LOWER, GLOSS, {.35, .60, .45}); c.paint(BELT, GLOSS, {.24, .25, .27}); c.paint(ROOFC, DULL, {.70, .72, .74}); c.paint(MASK, GLOSS, {.035, .038, .042}); c.paint(GLASS, PANE, cab); c.paint(FRONT, CABPANE, cab); c.paint(REAR, REARPANE, cab); c.paint(SIGN, GLOSS, {.02, .02, .02}); c.paint(LETTER, LIT, {1, .62, .12}); c.paint(NUMBER, GLOSS, {.35, .37, .39}); c.paint(ALU, STEEL, {0, 0, 0}); c.paint(RUB, BELLOWS, {0, 0, 0}); c.paint(GREY, DULL, {.80, .82, .83}); c.paint(ACCENT, GLOSS, {.35, .60, .45});
  const double W = 1.325; const bool head = role > 0; Skin k; k.cb = -4.03; k.cf = head ? 3.05 : 4.03; k.e = head ? 2.5 : 5; k.eb = 5; const double N = head ? 1.82 : .04;
  if (head) k.t = {{.16, W - .10, N - .22, .04}, {.45, W, N - .03, .04}, {.75, W, N, .04}, {1.1, W, N - .06, .04}, {1.45, W, N - .24, .04}, {2.0, W - .01, N - .66, .04}, {2.56, W - .035, N - 1.12, .04}, {2.90, W - .07, N - 1.32, .04}}; else k.t = {{.16, W - .10, N, .04}, {.45, W, N, .04}, {.75, W, N, .04}, {1.45, W, N, .04}, {2.0, W - .01, N, .04}, {2.56, W - .035, N, .04}, {2.90, W - .07, N, .04}};
  Flank f; f.bands = {{.16, .50, BELT}, {.50, .60, ACCENT}, {.60, 1.22, PAINT}}; f.wy0 = 1.22; f.wy1 = 2.60; f.sill = 1.29; f.head = 2.48; f.r = .06; f.pitch = 1.3; f.post = .035; f.depth = .006; f.wall = MASK; f.top = 2.90; f.topMat = PAINT; f.dy0 = .38; f.dy1 = 2.60; f.dsill = .62; f.dhead = 2.46; f.leaf = MASK; f.low = arches({head ? 1.35 : 0.0}, .16, .26, 1.15); f.bands[0].y1 = .38; f.bands.insert(f.bands.begin() + 1, Band{.38, .50, BELT});
  std::vector<Door> d; for (double z : head ? std::vector<double>{-1.2} : std::vector<double>{-1.9, 1.9}) d.push_back({z, .65}); for (int s : {-1, 1}) { c.side(k, s, k.cb, k.cf, f, d); const Face S{&k, s}; for (auto& q : d) { c.lamp(S, -s * q.z, 2.66, .022, AMBER); if (c.near()) c.disc(S.at(-s * (q.z + .74), 1.12), {(double)s, 0, 0}, .035, .02, 14, ACCENT); } c.write(S, head ? "301" : geo::words::thing("tram.owner"), -s * (head ? .35 : 0), .92, .12, NUMBER, .17); }
  if (head) {   // the cab: one deep screen running back over the nose, dark quarter lights, lamps in a slanting pod
    const Face F{&k, 2}; const auto A = [&](double x) { return angleAt(x / W, 2.5); }; const bool lead = role == 1; c.end(k, 2, {{.16, .50, BELT}, {.50, .60, ACCENT}, {.60, 1.12, PAINT}, {2.62, 2.90, PAINT}}, 1.12, 2.62, 1.24, 2.46, {{-1.46, -.98}, {-.90, .90}, {.98, 1.46}}, MASK, lead ? FRONT : REAR, .16);
    for (int s : {-1, 1}) { const double u = s * A(.92); c.window(F, u - .17, u + .17, .76, 1.00, u - .16, u + .16, .77, .99, .10, MASK, MASK, .004, RUB, .004, 4, 1); c.lamp(F, u - s * .06, .885, .06, lead ? HEADLAMP : TAILLAMP); c.lamp(F, u + s * .08, .885, .04, AMBER); c.wiper(F, s * .10, 1.20, 2.05, s * .45); const P3 q = Face{&k, s}.at(-s * (k.cf - .05), 2.3); c.mirror(q + P3{s * .2, -.12, .45}, q + P3{0, .15, 0}, s); }
    c.board(F, 0, 2.545, 1.40, .13, lead ? geo::words::thing("tram.front") : geo::words::thing("tram.line"), .075, lead ? geo::words::thing("tram.back") : ""); c.write(F, "301", 0, .84, .12, NUMBER, .18); c.moulding(F, -A(1.15), A(1.15), .32, .05, RUB, .0, 16); c.lamp(F, 0, 2.76, .035, lead ? HEADLAMP : TAILLAMP);
  } else c.patch({&k, 2}, -M_PI / 2, M_PI / 2, .16, 2.895, 12, 2, MASK); c.end(k, 2, {}, 2.895, 2.90, 2.896, 2.898, {}, MASK, GLASS);
  c.patch({&k, -2}, -M_PI / 2, M_PI / 2, .16, 2.895, 12, 2, MASK); c.end(k, -2, {}, 2.895, 2.90, 2.896, 2.898, {}, MASK, GLASS); c.bellows(-4.17, -4.04, W - .12, .34, 3.02, 2); if (!head) c.bellows(4.04, 4.17, W - .12, .34, 3.02, 2);
  c.roof(k, .22, head ? .30 : 0, 0, .55, ROOFC); if (head) { c.casing(-3.6, .2, 3.14, .22, .92, GREY); c.casing(.6, 2.5, 3.12, .16, .86, GREY); } else { for (int e : {-1, 1}) c.casing(e > 0 ? 1.75 : -3.7, e > 0 ? 3.7 : -1.75, 3.14, .20, .92, GREY); c.pantograph(3.10, 0, TOP_WIRE, 1); }
  c.floorPan(W - .14, .22, k.cb, head ? 4.3 : 4.0); c.truck(head ? 1.35 : 0, 1.6, .30, .72, .98, true); if (role == 2) c.about(); return c;
}

}  // namespace railcars
}  // namespace geo
