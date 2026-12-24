// boat_fleet5.hpp — PORT-ONLY: the aircraft carrier of San Francisco's Fleet Week (OWNER-LIST D2), a Nimitz-class ship of 333 m, in place of the box carrier of ships.hpp. +z the bow, +x starboard, metres,
// y = 0 the water. Drawn like the other boats (boats_own.h); NAVY and NONSKID are its two surfaces in shaders/boat.gdshaderinc.
#pragma once
#include "boat_fleet.hpp"
namespace geo {
namespace boatfleet {
namespace cvn {
constexpr double TOP = 19, HALF = 160;   // the flight deck over the water; the hull's half length at the deck
constexpr double SLOPE = .158;           // the angled deck: 9 degrees to port
inline double lane(double z) { return 8 - (z + 163) * SLOPE; }   // its centre line
using Edge = std::vector<std::array<double, 2>>;
inline const Edge& edgeOf(int s) {   // the deck's outline: z, metres from the centre line
  static const Edge STAR = {{-163, 20}, {-136, 22}, {-104, 27}, {-94, 33}, {60, 33}, {92, 33}, {104, 27}, {120, 20}, {150, 16.5}, {165, 13}}, PORT = {{-163, 20}, {-150, 22}, {-120, 33}, {-104, 41}, {-60, 41}, {20, 41}, {52, 40.5}, {58, 25}, {76, 19.5}, {120, 18}, {150, 16}, {165, 13}};
  return s > 0 ? STAR : PORT;
}
inline double at(const Edge& e, double z) { for (size_t k = 1; k < e.size(); k++) if (z <= e[k][0]) { const double t = std::clamp((z - e[k - 1][0]) / (e[k][0] - e[k - 1][0]), 0.0, 1.0); return e[k - 1][1] + (e[k][1] - e[k - 1][1]) * t; } return e.back()[1]; }
struct Lift { int s; double z0, z1; bool low; };
inline const std::array<Lift, 4>& lifts() { static const std::array<Lift, 4> L = {{{1, 64, 85, false}, {1, 20, 41, true}, {1, -90, -69, false}, {-1, -100, -79, false}}}; return L; }

struct Ship {
  Boat& b; Ship3 S; Mat navy, skid, dark, steel, white, yellow, red, haze, plane, plane2, glass, warm;
  explicit Ship(Boat& q) : b(q), S(q), navy(q.c(NAVY, .29, .33, .36)), skid(q.c(NONSKID, .080, .083, .088)), dark(q.c(DULL, .035, .037, .04)), steel(q.c(DULL, .19, .20, .21)), white(q.c(DECK, .66, .66, .63)), yellow(q.c(DECK, .66, .47, .07)), red(q.c(DECK, .50, .06, .05)), haze(q.c(DULL, .29, .33, .36)), plane(q.c(DULL, .36, .39, .42)), plane2(q.c(DULL, .27, .30, .33)), glass(q.c(PANE, .35, 0, 0)), warm(q.c(WARMLT)) {}
  /** what was built since vertex a: turned by yaw, then set at o */
  void set(size_t a, P3 o, double yaw = 0) { const double C = std::cos(yaw), D = std::sin(yaw); for (size_t k = a; k < b.v.size(); k++) { auto& q = b.v[k]; const double x = q.p[0], z = q.p[2], nx = q.n[0], nz = q.n[2]; q.p[0] = (float)(o.x + x * C + z * D); q.p[1] += (float)o.y; q.p[2] = (float)(o.z + z * C - x * D); q.n[0] = (float)(nx * C + nz * D); q.n[2] = (float)(nz * C - nx * D); } }
  /** a painted stripe on the deck */
  void mark(double x0, double z0, double x1, double z1, double w, Mat m, double up = .05) { const double l = std::hypot(x1 - x0, z1 - z0), ux = (z1 - z0) / l * w / 2, uz = -(x1 - x0) / l * w / 2; b.quad({x0 - ux, TOP + up, z0 - uz}, {x1 - ux, TOP + up, z1 - uz}, {x1 + ux, TOP + up, z1 + uz}, {x0 + ux, TOP + up, z0 + uz}, m); }
  void dashes(double x0, double z0, double x1, double z1, double w, double on, double off, Mat m) { const double l = std::hypot(x1 - x0, z1 - z0); for (double t = 0; t + on <= l; t += on + off) { const double a = t / l, e = (t + on) / l; mark(x0 + (x1 - x0) * a, z0 + (z1 - z0) * a, x0 + (x1 - x0) * e, z0 + (z1 - z0) * e, w, m); } }
  /** a body of rounded sections: z, half width, half height, the middle's height; e: how square */
  void body(const std::vector<std::array<double, 4>>& r, int seg, Mat m, double e = 1, double x = 0) { std::vector<P3> g; for (auto& q : r) for (int k = 0; k < seg; k++) { const double t = 2 * M_PI * k / seg, C = std::cos(t), D = std::sin(t); g.push_back({x + std::copysign(std::pow(std::fabs(C), e), C) * q[1], q[3] + std::copysign(std::pow(std::fabs(D), e), D) * q[2], q[0]}); } b.sheet(g, (int)r.size(), seg, true, m); }
  void fin(P3 a, P3 c, P3 d, P3 e, double t, Mat m) { const P3 n = unit(cross(c - a, e - a)) * (t / 2); b.quad(a + n, c + n, d + n, e + n, m); if (b.lv > 1) b.quad(e - n, d - n, c - n, a - n, m); }

  void hornet(P3 o, double yaw, int no) {   // F/A-18: 18.3 m, its wings folded up
    const size_t a = b.v.size(); const Mat m = no % 3 ? plane : plane2; if (!b.lv) { body({{-8, .7, .5, 1.9}, {-2, 1.4, .7, 2}, {5, .6, .6, 2.1}, {9, .05, .05, 1.8}}, 4, m); for (int s : {-1, 1}) { fin({s * 1.2, 2.1, 2}, {s * 4.2, 2.1, -1.6}, {s * 4.2, 2.1, -4}, {s * 1.2, 2.1, -4}, .1, m); fin({s * 1.1, 2.5, -4}, {s * 1.9, 4.9, -6.2}, {s * 1.9, 4.9, -7.6}, {s * 1.1, 2.5, -7}, .1, m); } set(a, o, yaw); return; }
    const int n = b.N(12, 8, 4); body({{-7.6, .95, .42, 1.95}, {-5.5, 1.25, .62, 1.95}, {-1.5, 1.35, .72, 1.95}, {1.5, 1.0, .74, 2.0}, {3.6, .62, .72, 2.1}, {6.2, .48, .55, 2.05}, {8.2, .26, .30, 1.9}, {9.4, .02, .02, 1.8}}, n, m, .8); body({{1.0, .1, .1, 2.6}, {2.2, .40, .45, 2.65}, {3.8, .42, .55, 2.62}, {5.4, .28, .30, 2.45}, {6.1, .03, .03, 2.35}}, b.N(10, 6, 4), glass);
    for (int s : {-1, 1}) { if (b.lv > 1) { body({{-4, .45, .5, 1.75}, {1.2, .42, .48, 1.75}}, 8, m, .5, s * 1.15); body({{1.21, .40, .46, 1.75}, {1.22, .01, .01, 1.75}}, 8, dark, .5, s * 1.15); } body({{-8.7, .36, .36, 1.95}, {-7.5, .48, .46, 1.95}}, b.N(10, 6, 4), dark, 1, s * .52);
      fin({s * .5, 2.35, 5.6}, {s * 1.5, 2.3, 1.6}, {s * 1.5, 2.3, -1.5}, {s * .5, 2.35, -1.5}, .08, m); fin({s * 1.2, 2.25, 1.7}, {s * 4.1, 2.2, .1}, {s * 4.1, 2.2, -2.7}, {s * 1.2, 2.25, -3.2}, .16, m); fin({s * 4.1, 2.2, .1}, {s * 4.45, 4.5, -.8}, {s * 4.45, 4.5, -2.4}, {s * 4.1, 2.2, -2.7}, .12, m);
      fin({s * .95, 2.4, -3.2}, {s * 1.85, 5.0, -5.4}, {s * 1.85, 5.0, -6.8}, {s * .95, 2.4, -6.0}, .1, m); fin({s * 1.0, 1.95, -5.8}, {s * 3.4, 1.9, -8.0}, {s * 3.4, 1.9, -9.0}, {s * 1.0, 1.95, -8.0}, .1, m); if (b.lv > 1) { b.line({s * 1.2, 1.6, -1.6}, {s * 1.5, .4, -1.9}, .09, steel, 5); b.lathe({s * 1.4, .4, -1.9}, {(double)s, 0, 0}, {{0, .01}, {0, .4}, {.25, .4}, {.25, .01}}, 10, dark, true); } }
    if (b.lv > 1) { b.line({0, 1.6, 5}, {0, .3, 5.2}, .08, steel, 5); b.lathe({-.14, .3, 5.2}, {1, 0, 0}, {{0, .01}, {0, .3}, {.28, .3}, {.28, .01}}, 10, dark, true); } set(a, o, yaw);
  }
  void hawkeye(P3 o, double yaw) {   // E-2: 17.6 m, the disc on its back
    const size_t a = b.v.size(); const int n = b.N(12, 8, 5); const Mat pale = b.c(DULL, .50, .52, .53); body({{-8, .3, .3, 2.7}, {-4, .85, .9, 2.4}, {3, 1.05, 1.15, 2.3}, {6, 1.0, 1.05, 2.25}, {7.8, .5, .5, 2.0}, {8.3, .05, .05, 1.9}}, n, pale); b.lathe({0, 5.0, -1}, {0, 1, 0}, {{-.38, .4}, {-.12, 3.5}, {.12, 3.5}, {.38, .4}, {.40, .01}}, b.N(24, 14, 8), pale); b.box({0, 4.0, -1}, {.12, .8, .8}, pale);
    for (int s : {-1, 1}) { fin({s * .8, 3.1, 2.4}, {s * 4.2, 3.2, 2.2}, {s * 4.2, 3.2, -.4}, {s * .8, 3.1, -.6}, .3, pale); fin({s * 4.2, 3.2, 1.8}, {s * 4.4, 3.4, -7}, {s * 4.4, 5.3, -7}, {s * 4.2, 5.2, 1.0}, .25, pale); body({{-1.5, .3, .35, 2.7}, {2.5, .55, .6, 2.75}, {4.2, .35, .4, 2.8}}, b.N(8, 6, 4), pale, 1, s * 3.2); fin({s * .1, 3, -6.8}, {s * 3.6, 3.4, -7}, {s * 3.6, 3.4, -8.2}, {s * .1, 3, -8.4}, .15, pale); for (double x : {1.7, 3.6}) fin({s * x, 2.4, -6.9}, {s * x, 4.8, -7.2}, {s * x, 4.8, -8.3}, {s * x, 2.4, -8.3}, .1, pale);
      if (b.lv) { for (int k = 0; k < 4; k++) { const double t = k * M_PI / 2 + .5; b.line({s * 3.2, 2.8, 4.3}, {s * 3.2 + std::cos(t) * 2, 2.8 + std::sin(t) * 2, 4.3}, .1, dark, 4); } b.line({s * 3.0, 2.2, 1}, {s * 3.0, 0, .8}, .12, steel, 5); } } if (b.lv) { b.line({0, 1.4, 6}, {0, 0, 6}, .1, steel, 5); b.quad({-.8, 2.6, 7.2}, {.8, 2.6, 7.2}, {.7, 3.1, 6.3}, {-.7, 3.1, 6.3}, glass); } set(a, o, yaw);
  }
  void seahawk(P3 o, double yaw) {   // MH-60
    const size_t a = b.v.size(); body({{-9, .18, .25, 2.4}, {-3.4, .5, .6, 2.1}, {-2.2, 1.1, .95, 1.6}, {3, 1.15, 1.0, 1.55}, {5, .8, .75, 1.4}, {6, .2, .25, 1.2}}, b.N(12, 8, 5), plane2, .75); body({{-2.4, .7, .4, 2.7}, {1.8, .8, .45, 2.75}, {2.6, .3, .2, 2.7}}, b.N(8, 6, 4), plane2); if (b.lv) for (int s : {-1, 1}) { b.quad({s * 1.17, 1.5, 3.9}, {s * 1.17, 1.5, 2.6}, {s * 1.1, 2.2, 2.6}, {s * .9, 2.2, 3.7}, glass); b.line({s * 1.3, .4, 2}, {s * 1.0, 1.0, 2}, .1, steel, 5); b.lathe({s * 1.3, .4, 2}, {1, 0, 0}, {{0, .01}, {0, .38}, {.22, .38}, {.22, .01}}, 10, dark, true); } b.quad({-.7, 1.7, 5.1}, {.7, 1.7, 5.1}, {.6, 2.35, 4.1}, {-.6, 2.35, 4.1}, glass);
    fin({0, 2.3, -7.6}, {0, 4.4, -9.4}, {0, 4.4, -10.3}, {0, 2.3, -9.2}, .2, plane2); fin({-2.1, 2.3, -8.4}, {2.1, 2.3, -8.4}, {2.1, 2.3, -9.3}, {-2.1, 2.3, -9.3}, .1, plane2); b.box({0, 3.5, 0}, {.25, .35, .25}, dark); for (int k = 0; k < 4; k++) { const double t = M_PI + (k - 1.5) * .09; fin({std::sin(t) * .3 - .25, 3.75, 0}, {std::sin(t) * .3 + .25, 3.75, 0}, {std::sin(t) * 8 + .25, 3.4, std::cos(t) * 8}, {std::sin(t) * 8 - .25, 3.4, std::cos(t) * 8}, .05, dark); } set(a, o, yaw);
  }
  void tractor(P3 o, double yaw) { if (!b.lv) return; const size_t a = b.v.size(); b.box({0, .62, 0}, {.85, .32, 1.6}, yellow); b.box({0, 1.0, -.6}, {.6, .12, .5}, dark); if (b.lv > 1) { b.box({0, 1.0, .9}, {.7, .1, .6}, yellow); for (int s : {-1, 1}) for (double z : {-1.0, 1.0}) b.lathe({s * .7, .38, z}, {(double)s, 0, 0}, {{0, .01}, {0, .38}, {.22, .38}, {.22, .01}}, 10, dark, true); } set(a, o, yaw); }

  void hull(const Form& f) {
    b.skin(f, [&](double z) { return f.keel(z); }, lvl(0), b.N(2, 1, 1), navy); b.skin(f, lvl(0), lvl(TOP - 1.2), b.N(9, 5, 2), navy);
    if (b.lv) for (double y : {10.6, 13.6}) b.skin(f, lvl(y), lvl(y + .16), 1, haze, .10, -150, 120);   // knuckles
    if (b.lv) for (int s : {-1, 1}) { const P3 a = f.at(143, 12.6, s); for (int e : {0}) { (void)e; b.line(a + P3{s * .5, 1.4, 0}, a + P3{s * .5, -2.0, -.4}, .35, dark, 6); b.line(a + P3{s * .6, -1.8, -2.0}, a + P3{s * .5, -1.8, 1.4}, .32, dark, 6); } b.ball(a + P3{0, 1.4, 0}, 1, steel, 8, {.6, 1.0, 1.0}); }
  }
  /** the deck's side: a dark edge, the gallery's wall, and the sponson sloping in to the hull; at a lift the hull stands open under the platform */
  void side(const Form& f, int s) {
    const Edge& E = edgeOf(s); std::vector<double> Z; for (auto& e : E) Z.push_back(e[0]); for (auto& l : lifts()) if (l.s == s) { Z.push_back(l.z0); Z.push_back(l.z1); } for (double z = -160; z < 165; z += b.N(8, 16, 60)) Z.push_back(z); std::sort(Z.begin(), Z.end()); Z.erase(std::unique(Z.begin(), Z.end(), [](double a, double c) { return c - a < .6; }), Z.end());
    const auto hx = [&](double z, double y) { P3 p = f.at(std::clamp(z * HALF / 165, -HALF + .1, HALF - .1), y, s); return p; };
    const auto prof = [&](double z, int k) { const double x = at(E, z), d = z > 118 ? .5 : 0; switch (k) { case 0: return P3{s * x, TOP, z}; case 1: return P3{s * x, TOP - 1.1, z}; case 2: return P3{s * (x - .5), TOP - 1.1, z}; case 3: return P3{s * std::max(std::fabs(hx(z, 15.4).x), x - .9 - d * 3), TOP - 3.9, z}; default: { const double y = z > 118 ? 12.5 : 9.2; const P3 h = hx(z, y); return P3{h.x, y, h.z}; } } };
    const auto liftAt = [&](double z) -> const Lift* { for (auto& l : lifts()) if (l.s == s && z > l.z0 && z < l.z1) return &l; return nullptr; };
    for (int band = 0; band < 4; band++) { if (band == 1 && b.lv < 2) continue; std::vector<P3> g; int n = 0; const auto flush = [&] { if (n > 1) { std::vector<P3> t; for (int r = 0; r < 2; r++) for (int k = 0; k < n; k++) t.push_back(g[(size_t)(k * 2 + r)]); b.sheet(t, 2, n, false, band == 0 ? dark : band == 1 ? steel : navy); } g.clear(); n = 0; };
      for (size_t k = 0; k < Z.size(); k++) { const bool open = band > 0 && k + 1 < Z.size() && liftAt((Z[k] + Z[k + 1]) / 2); g.push_back(prof(Z[k], band)); g.push_back(prof(Z[k], band + 1)); n++; if (open) { flush(); } } flush(); }
    for (auto& l : lifts()) if (l.s == s) {   // the opening in the hull with the hangar behind it, the platform and its rails
      const double X = 20.55, y0 = 7.8, y1 = 15.6, zm = (l.z0 + l.z1) / 2; const auto Q = [&](double z0, double z1, double a, double c, double x, Mat m) { b.quad({s * x, a, z0}, {s * x, a, z1}, {s * x, c, z1}, {s * x, c, z0}, m); };
      for (double z : {l.z0, l.z1}) { b.quad(prof(z, 2), prof(z, 3), prof(z, 4), {s * 20.3, TOP - 1.1, z}, navy); }   // the sponsons' ends
      b.quad({s * 20.3, TOP - 1.15, l.z0}, {s * 20.3, TOP - 1.15, l.z1}, {s * at(E, l.z1), TOP - 1.15, l.z1}, {s * at(E, l.z0), TOP - 1.15, l.z0}, steel);
      Q(l.z0 + 1.5, l.z1 - 1.5, y0, y1, X, b.c(DULL, .014, .015, .017)); if (b.lv) { Q(l.z0 + 1.0, l.z1 - 1.0, y0 - .35, y0, X + .03, steel); Q(l.z0 + 1.0, l.z1 - 1.0, y1, y1 + .35, X + .03, steel); for (double z : {l.z0 + 1.2, l.z1 - 1.2}) Q(z - .2, z + .2, y0, y1, X + .03, steel); Q(l.z0 + 1.5, l.z0 + 6.5, y0, y1, X + .04, haze); for (double z = l.z0 + 8; z < l.z1 - 2; z += 3) b.box({s * (X + .04), y1 - .7, z}, {.03, .1, .5}, warm); }
      const double py = l.low ? y0 - .2 : TOP - .02, x0 = l.low ? 21 : at(E, zm) - 1, x1 = x0 + (l.low ? 14 : 3.2); if (l.low) { b.box({s * (x0 + x1) / 2, py - .5, zm}, {(x1 - x0) / 2, .5, (l.z1 - l.z0) / 2 - .4}, navy); b.quad({s * x0, py + .03, l.z0 + .5}, {s * x0, py + .03, l.z1 - .5}, {s * x1, py + .03, l.z1 - .5}, {s * x1, py + .03, l.z0 + .5}, skid); hornet({s * 27.5, py, zm}, s * 1.4, 1); }
      if (b.lv) for (double z : {l.z0 + 1.0, zm, l.z1 - 1.0}) b.box({s * 20.9, 12.5, z}, {.25, 5.2, .22}, steel);
      if (!l.low) for (double z : {l.z0 + .2, l.z1 - .2}) mark(s * 20.5, z, s * at(E, z), z, .35, yellow); if (!l.low) mark(s * 20.5, l.z0, s * 20.5, l.z1, .35, yellow);
    }
    // the catwalk outside the edge, its rail, rafts in white canisters, boats under the sponson
    if (b.lv) { for (size_t k = 1; k < Z.size(); k++) { const double z0 = Z[k - 1], z1 = Z[k]; if (liftAt((z0 + z1) / 2) || z1 > 150) continue; const double a = at(E, z0), c = at(E, z1); b.quad({s * a, TOP - 1.5, z0}, {s * (a + 1.3), TOP - 1.5, z0}, {s * (c + 1.3), TOP - 1.5, z1}, {s * c, TOP - 1.5, z1}, steel); if (b.lv > 1 && z1 - z0 > 1) b.rails({{s * (a + 1.25), TOP - 1.5, z0}, {s * (c + 1.25), TOP - 1.5, z1}}, 1.05, haze, 2, 4, .035); }
      for (double z0 : {-146.0, -58.0, -40.0, 98.0, 112.0}) for (int k = 0; k < b.N(5, 3, 0); k++) { const double z = z0 + k * 1.9; if (liftAt(z)) continue; b.lathe({s * (at(E, z) + 1.5), TOP - 2.4, z - .7}, {0, 0, 1}, {{0, .01}, {0, .36}, {1.4, .36}, {1.4, .01}}, b.N(9, 6, 4), S.canvas); }
      for (double z : {-128.0, -116.0}) { S.lifeboat({s * (at(E, z) - 1.2), 12.9, z}, 9, haze); } }
    // a gun or missile tub at each quarter and on the bow
    for (double z : {-148.0, 108.0}) { const double x = s * (at(E, z) + 2.0); b.lathe({x, 0, z}, {0, 1, 0}, {{11.2, .4}, {14.4, 3.0}, {15.6, 3.0}, {15.6, 2.8}, {14.6, 2.8}, {14.6, .01}}, b.N(18, 10, 6), haze); if (b.lv) { b.lathe({x, 14.6, z}, {0, 1, 0}, {{0, .9}, {1.4, .8}, {1.5, .55}, {2.7, .55}, {3.1, .3}, {3.2, .01}}, b.N(14, 8, 5), white); b.line({x, 15.9, z}, {x + s * 1.9, 16.2, z}, .12, dark, 6); } }
  }
  void deck() {
    std::vector<double> Z; for (int s : {-1, 1}) for (auto& e : edgeOf(s)) Z.push_back(e[0]); std::sort(Z.begin(), Z.end()); Z.erase(std::unique(Z.begin(), Z.end()), Z.end()); std::vector<P3> g; for (double z : Z) { const double l = -at(edgeOf(-1), z), r = at(edgeOf(1), z); for (int k = 0; k <= 4; k++) g.push_back({l + (r - l) * k / 4, TOP, z}); } b.sheet(g, (int)Z.size(), 5, false, skid);
    for (int e : {-1, 1}) { const double z = e * 165 + (e < 0 ? 2 : 0), w = 13 + (e < 0 ? 7 : 0); b.quad({-w, TOP, z}, {w, TOP, z}, {w, TOP - 1.1, z}, {-w, TOP - 1.1, z}, dark); b.quad({-w, TOP - 1.1, z}, {w, TOP - 1.1, z}, {e > 0 ? .4 : 14.5, 12.5, e * 159.5}, {e > 0 ? -.4 : -14.5, 12.5, e * 159.5}, navy); }
    if (b.lv) { b.quad({-11, 8, -161.4}, {11, 8, -161.4}, {11, 12, -162}, {-11, 12, -162}, dark); for (int k = -2; k < 3; k++) b.box({k * 4.0, 10, -161.8}, {.2, 2, .15}, haze); }   // the fantail's openings
    const double z0 = -161, z1 = 56; const auto L = [&](double off, double w, Mat m) { mark(lane(z0) + off, z0, lane(z1) + off, z1, w, m); };
    L(-12.5, .9, white); L(12.5, .9, white); if (b.lv) dashes(lane(z0), z0, lane(z1), z1, .8, 9, 6, yellow); else L(0, .7, yellow); mark(lane(z0) - 12, z0 + .3, lane(z0) + 11, z0 + .3, 1.0, white); if (b.lv) { dashes(lane(z0) + 14, z0 + 24, lane(z1) + 14, z1, .5, 2, 1.5, red); for (int k = 0; k < 8; k++) mark(lane(-157) - 10.5 + k * 3, -158, lane(-150) - 10.5 + k * 3, -150, 1.1, white); }
    // four catapults: a steel trough with its slot, the blast fence behind, one of them raised
    const std::array<std::array<double, 4>, 4> C = {{{11.5, 66, 6.5, 161}, {-9.5, 72, -7, 161}, {-19, -28, -30.5, 53}, {-29.5, -28, -37.5, 50}}}; for (int k = 0; k < 4; k++) { const auto& c = C[(size_t)k]; mark(c[0], c[1], c[2], c[3], 1.5, steel, .05); mark(c[0], c[1], c[2], c[3], .22, dark, .08); const double l = std::hypot(c[2] - c[0], c[3] - c[1]), ux = (c[2] - c[0]) / l, uz = (c[3] - c[1]) / l; if (b.lv) for (int s : {-1, 1}) mark(c[0] + uz * s * 1.6, c[1] - ux * s * 1.6, c[2] + uz * s * 1.6, c[3] - ux * s * 1.6, .16, white);
      const P3 o{c[0] - ux * 14, TOP, c[1] - uz * 14}, r{uz * 5.2, 0, -ux * 5.2}, up = k == 1 ? P3{ux * -2.6, 3.4, uz * -2.6} : P3{-ux * 4.2, .06, -uz * 4.2}; b.quad(o - r + P3{0, .06, 0}, o + r + P3{0, .06, 0}, o + r + up, o - r + up, steel); if (b.lv > 1 && k == 1) for (int s : {-1, 0, 1}) b.line(o + r * (s * .7) + up * .9, o + r * (s * .7) + P3{-ux * 4.6, 0, -uz * 4.6}, .12, dark, 5); }
    if (b.lv) for (int k = 0; k < 4; k++) { const double z = -112 + k * 12, x = lane(z); b.line({x - 14, TOP + .07, z - 14 * SLOPE}, {x + 14, TOP + .07, z + 14 * SLOPE}, .06, dark, 4); for (int s : {-1, 1}) b.box({x + s * 14.4, TOP + .14, z + s * 14.4 * SLOPE}, {.6, .14, .4}, yellow); }
    // 70 across the bow, read from ahead of the island
    const auto bar = [&](double x0, double z0_, double x1, double z1_) { mark(x0, z0_, x1, z1_, 1.3, white, .11); }; bar(-5.6, 150, -.6, 150); bar(-.9, 150, -4.2, 137); bar(1.2, 150, 6.0, 150); bar(1.2, 137.6, 6.0, 137.6); bar(1.8, 150, 1.8, 137.6); bar(5.4, 150, 5.4, 137.6);
    if (b.lv) { const double y = TOP - .5, x = lane(-60) - 34; (void)x; b.box({-42.6, y + .9, -118}, {1.0, 1.4, 1.5}, dark); for (int s : {-1, 1}) b.box({-42.6, y + .8, -118 + s * 3.2}, {.12, .12, 1.8}, b.c(GREENLT)); b.box({-42.2, y + .9, -118}, {.5, .5, .5}, warm); }   // the landing lights to port
  }
  void island() {
    const size_t a = b.v.size(); const Mat top = b.c(DULL, .15, .16, .17), trim = haze; const double Y = TOP;
    S.house(-15, 15, 4.2, Y, 5.6, navy, top, trim, 5.0, .5, .5, true, 3.6, .1); S.house(-13.5, 14, 3.9, Y + 5.7, 4.4, navy, top, trim, 4.0, .5, .5, true, 2.4, .8); S.house(-9, 14.6, 4.6, Y + 10.2, 2.9, navy, top, dark, 1.45, 1.2, 1.0, false, 1.75, .5); S.house(-7, 13.2, 4.2, Y + 13.2, 2.9, navy, top, dark, 1.35, 1.15, 1.05, false, 1.75, .5); S.house(-4, 8, 3.0, Y + 16.2, 2.2, navy, top, trim, 3.0, .5, .5, true, 1.4, .2);
    { const size_t q = b.v.size(); S.house(-3.2, 3.2, 2.2, Y + 13.4, 2.6, navy, top, dark, 1.3, 1.1, 1.1, false, 1.6, .3); set(q, {-4.2, 0, -8}); }   // flight control, hung out over the deck
    if (b.lv) { for (double y : {5.7, 10.2, 13.2, 16.2}) { const double w = y < 6 ? 5.0 : y < 11 ? 5.6 : 5.2, z0 = y > 13 ? -9 : -14.2, z1 = 15.4; b.rails({{-w, Y + y + .1, z0}, {-w, Y + y + .1, z1}, {w, Y + y + .1, z1}, {w, Y + y + .1, z0}, {-w, Y + y + .1, z0}}, 1.05, haze, 2, 2.2, .03); if (y > 6) b.box({0, Y + y, (z0 + z1) / 2}, {w, .06, (z1 - z0) / 2}, top); }
      for (double z : {-10.0, 2.0, 11.0}) { b.box({-4.24, Y + 1.15, z}, {.05, 1.0, .5}, dark); if (b.lv > 1) b.box({-4.6, Y + 2.7, z}, {.3, .08, .8}, haze); } for (double z : {-5.0, 6.0}) S.ladder({-4.5, Y, z}, {-4.5, Y + 5.7, z}, .3, haze); for (int k = 0; k < b.N(9, 4, 0); k++) b.box({4.25, Y + 1 + (k % 3) * 2.4, -12 + k * 3.0}, {.2, .5, .6}, haze); }
    // the mast: a stout pole with platforms, yards, aerials and turning radars
    const double M = Y + 18.4; S.taper({0, M - 2, 1}, {0, M + 10, 1}, {0, M + 23, 1}, 1.25, .8, .3, haze); for (int s : {-1, 1}) S.taper({s * 2.2, M, -3}, {s * 1.4, M + 5, -1}, {s * .4, M + 10.5, .8}, .28, .24, .2, haze);
    for (auto q : {std::array<double, 3>{4, 2.6, 0}, {10, 3.4, 0}, {15, 2.0, 0}, {19, 1.2, 0}}) { b.box({0, M + q[0], 1}, {q[1], .1, q[1] * .7}, haze); if (b.lv > 1) b.rails({{-q[1], M + q[0], 1 - q[1] * .7}, {-q[1], M + q[0], 1 + q[1] * .7}, {q[1], M + q[0], 1 + q[1] * .7}, {q[1], M + q[0], 1 - q[1] * .7}, {-q[1], M + q[0], 1 - q[1] * .7}}, 1, haze, 2, 1.6, .025); }
    for (double y : {12.5, 17.0}) { const double w = y < 13 ? 7.5 : 4.5; b.box({0, M + y, 1}, {w, .13, .13}, haze); if (b.lv) for (int k = -3; k <= 3; k++) if (k) b.line({k * w / 3.1, M + y, 1}, {k * w / 3.1, M + y + 2.2 - (k & 1), 1}, .05, haze, 4); }
    { const size_t q = b.v.size(); const double t = .28; b.quad({-2.8, -1.9, 0}, {2.8, -1.9, 0}, {2.8, 1.9, -t * 4}, {-2.8, 1.9, -t * 4}, dark); if (b.lv) for (int k = -4; k <= 4; k++) b.line({-2.8, k * .45, .05 - t * (k + 4) * .5}, {2.8, k * .45, .05 - t * (k + 4) * .5}, .06, haze, 4); b.box({0, -2.2, -.5}, {.5, .6, .5}, haze); set(q, {0, Y + 21.2, 8.5}, .5); }   // the square search radar over the bridge
    { const size_t q = b.v.size(); std::vector<P3> g; for (int r = 0; r < 4; r++) for (int k = 0; k <= 8; k++) { const double u = k / 4.0 - 1, w = r / 1.5 - 1; g.push_back({u * 3.7, w * 1.3 * std::sqrt(1.05 - .6 * u * u), (u * u + w * w * .3) * .9}); } b.sheet(g, 4, 9, false, steel); b.line({0, -.8, .1}, {0, -1.0, 2.2}, .1, haze, 5); set(q, {0, M + 24.0, 1}, -.8); }   // the curved one at the truck
    for (auto q : {std::array<double, 4>{-3.1, 17.4, -6.5, 1.3}, {3.1, 17.4, -6.5, 1.3}, {3.0, 20.0, 5, 1.0}, {-3.0, 20.0, 5, 1.0}, {2.4, 29.4, 1, .8}, {-2.4, 29.4, 1, .8}}) { b.ball({q[0], Y + q[1] + q[3] * .6, q[2]}, q[3], white, b.N(14, 8, 5)); if (b.lv) b.box({q[0], Y + q[1] - .5, q[2]}, {q[3] * .5, .6, q[3] * .5}, haze); }
    if (b.lv) { b.stars({0, M + 13, -1.5}, 3.6, 3.4, 1.9); for (int s : {-1, 1}) {   // 70 on both flanks, white with a black shade
        const auto bar = [&](double u0, double y0, double u1, double y1, double skew) { for (int k : {0, 1}) { const double d = k ? 0 : .22, x = s * (3.98 + .05 * k), z = -4.0; const auto P = [&](double u, double y) { return P3{x, Y + 6.15 + y - d, z + s * (u + d)}; }; b.quad(P(u0, y0), P(u1, y0), P(u1 + skew, y1), P(u0 + skew, y1), k ? white : dark); } };
        bar(-3.2, 3.1, -.4, 3.7, 0); bar(-2.5, 0, -1.8, 3.1, 1.3); bar(.4, 0, 1.05, 3.7, 0); bar(2.55, 0, 3.2, 3.7, 0); bar(1.05, 0, 2.55, .6, 0); bar(1.05, 3.1, 2.55, 3.7, 0); } }
    set(a, {27.5, 0, -30});
    { const size_t q = b.v.size(); S.taper({0, Y, 0}, {0, Y + 9, 0}, {0, Y + 18, 0}, 1.5, 1.2, .8, navy); b.box({0, Y + 18, 0}, {2.2, .1, 2.2}, haze); b.box({0, Y + 20, 0}, {2.6, 1.5, .35}, steel); if (b.lv > 1) b.rails({{-2.1, Y + 18, -2.1}, {-2.1, Y + 18, 2.1}, {2.1, Y + 18, 2.1}, {2.1, Y + 18, -2.1}, {-2.1, Y + 18, -2.1}}, 1, haze, 2, 1.5, .025); b.box({0, Y + 1.6, 0}, {2.4, 1.6, 3}, navy); set(q, {28.5, 0, -56}); }   // the after radar tower
    if (b.lv) { const size_t q = b.v.size(); b.box({0, Y + 1.6, 0}, {1.5, .9, 3.4}, yellow); b.line({0, Y + 2.4, -1.5}, {0, Y + 9.5, 6.5}, .3, yellow, 6); b.line({0, Y + 9.3, 6.3}, {0, Y + 3, 6.3}, .05, dark, 3); for (int s : {-1, 1}) for (double z : {-2.0, 2.0}) b.box({s * 1.5, Y + .8, z}, {.35, .8, .8}, dark); set(q, {20.5, 0, -57}, .1); }   // the deck crane
  }
  void airwing() {
    int n = 0; for (double z : {128.0, 116.0, 104.0, 92.0}) hornet({14.6 + (z < 120 ? 5 : 0) + (z < 100 ? 4 : 0), TOP, z}, -2.2, n++);
    for (double z : {54.0, 44.0, 12.0, 0.0}) hornet({25.5, TOP, z}, -1.9, n++); for (double z : {-104.0, -116.0, -128.0}) hornet({19.5 - (z < -120 ? 2.5 : 0), TOP, z}, -.9, n++); hornet({-8.6, TOP, 82}, .02, n++);   // the last on its catapult
    hawkeye({24.5, TOP, -79}, -1.2); seahawk({12.5, TOP, -42}, .2); seahawk({15.5, TOP, 24}, .5); tractor({15, TOP, -20}, .3); tractor({18, TOP, 64}, 1.2); tractor({11, TOP, 34}, 2.2); tractor({13, TOP, -92}, 0);
    if (b.lv > 1) for (auto q : {std::array<double, 3>{-4, 78, 1.5}, {-13.5, 86, -1.4}, {-5, 90, 2.2}, {16.5, 60, .4}, {19, -14, 2}, {20.5, -16, -1}, {14, -34, .5}, {17, 30, 3}, {12.5, 38, 1}, {18, -88, 0}}) b.person({q[0], TOP, q[1]}, q[2], false);
  }
};
}  // namespace cvn

inline Boat carrier(int lv) {
  Boat b; b.lv = lv; b.fine = lv > 1 ? 2 : 1; b.seed = 70u; const Form f{2 * cvn::HALF, 40.8, 95, 1.9, 1.5, 48, 2.2, 1.8, .74, 5, cvn::TOP - 1.2, 0, 0, 2, 9, 3, 8, 2.2, .50}; b.done(f); cvn::Ship q(b);
  q.hull(f); for (int s : {-1, 1}) q.side(f, s); q.deck(); q.island(); q.airwing(); b.deckY = cvn::TOP; b.top = 24;
  if (lv) b.navlights({34, 25, -20}, {27.5, 62, -29}, {0, 17, -163.5}); return b;
}
}  // namespace boatfleet
}  // namespace geo
