// work_vans.hpp -- the port's own bodies for the working vehicles carkit (geo/carkit) used to draw as boxes: panel vans, France's police van and ambulance, the step van, the box truck, France's
// post van, the lorries. Length, wheelbase and wheel places are carkit's own layout for the spec each is made from. +z ahead, metres, the middle of the wheelbase at 0, +x the vehicle's right.
// Three levels: 2 near, 1 in the street, 0 far. Drawn by shaders/van.gdshader. Letters run mirrored here, right in the game's left-handed world (rail_cars.hpp write()).
#pragma once
#include "carkit/body.hpp"
#include "rail_cars.hpp"

namespace geo {
namespace vans {
using namespace moto; using moto::P3; using moto::Mat; using moto::Mesh; using railcars::Face; using railcars::Skin; using railcars::Sec; using railcars::angleAt;
enum Kind { VAN, VAN_TALL, POLICE_VAN, SAMU, STEPVAN, BOXTRUCK, POSTE, LORRY_US, LORRY_EU, KIT_TAXI, KIT_POLICE, KINDS };   // the last two stand on the roof of one of the packs' cars: a taxi's sign, a blue bar
/** which of them carkit's archetype and livery become, or -1 */
inline int kindOf(const std::string& arch, const std::string& livery, uint32_t h) {
  if (arch == "van") return livery == "police-fr" ? POLICE_VAN : livery == "ambulance-fr" ? SAMU : livery == "none" ? ((h >> 9) % 5 < 3 ? VAN : VAN_TALL) : -1;
  if (arch == "stepvan") return STEPVAN; if (arch == "boxtruck") return BOXTRUCK; if (arch == "postvan" && livery == "mail-fr") return POSTE; if (arch == "truckus") return LORRY_US; if (arch == "trucheu") return LORRY_EU; return -1;
}
inline carkit::CarSpec specOf(int kind) {   // (carkit's own numbers: one of its seeds for each)
  static const char* A[KIT_TAXI][2] = {{"van", "none"}, {"van", "none"}, {"van", "police-fr"}, {"van", "ambulance-fr"}, {"stepvan", "delivery"}, {"boxtruck", "delivery"}, {"postvan", "mail-fr"}, {"truckus", "delivery"}, {"trucheu", "delivery"}};
  carkit::CarSpec best; const bool low = kind == VAN || kind == POSTE; for (int s = 1; s <= 4; s++) { const auto q = carkit::sanitize(carkit::randomSpec(A[kind][0], s, A[kind][1])); if (s == 1 || (low ? q.height < best.height : q.height > best.height)) best = q; } return best;
}
// what the builders lay; van.gdshaderinc's materials: 1 the vehicle's paint 2 its second 3 gloss 4 dull 5 pane (red 1: a wall behind the seats) 6 tyre 7 rim 8 head 9 tail 10 amber 11 blue 12 reverse 13 trade letters 14 underneath 15 bright metal 16 a lit sign in the paint 17 a delivery's painted side (tools/truck-sides.py)
constexpr Mat P1 = (Mat)60, P2 = (Mat)61, CLAD = (Mat)62, PALE = (Mat)63, BLUE = (Mat)64, REDS = (Mat)65, FLUO = (Mat)66, LENS = (Mat)67, BEAM = (Mat)68, STOP = (Mat)69, TURN = (Mat)70, BLINK = (Mat)71, BACKUP = (Mat)72, TRADE = (Mat)73, UNDER = (Mat)74, METAL = (Mat)75, CABGLASS = (Mat)76, MILK = (Mat)77, SEAM = (Mat)78, POSTBLUE = (Mat)79, LITSIGN = (Mat)80, SIDEPIC = (Mat)81;
constexpr double SIDE_ASPECT = 608. / 256., SIDE_STRETCH = 1.12;   // a painted side's own shape, and how far it may be pulled to fill a wall
constexpr int SIDE_RUN = 8;   // Run::trade of a painted side
struct Look { int mat; std::array<double, 3> c; };
inline Look look(uint8_t m) {
  switch (m) { case 60: return {1, {0, 0, 1}}; case 61: return {2, {0, 0, 1}}; case 62: return {4, {.13, .13, .14}}; case 63: return {3, {.93, .93, .91}}; case 64: return {3, {.04, .15, .50}}; case 65: return {3, {.80, .07, .08}}; case 66: return {3, {.83, .90, .10}}; case 67: return {3, {.10, .10, .11}}; case 68: return {8, {0, 0, 1}}; case 69: return {9, {0, 0, 1}}; case 70: return {10, {0, 0, 1}}; case 71: return {11, {0, 0, 1}}; case 72: return {12, {0, 0, 1}}; case 73: return {13, {0, 0, 1}}; case 74: return {14, {0, 0, 1}}; case 75: return {15, {0, 0, 1}}; case 76: return {5, {1, 0, 1}}; case 77: return {3, {.74, .79, .82}}; case 78: return {4, {.05, .05, .055}}; case 79: return {3, {.05, .14, .42}}; case 80: return {16, {0, 0, 1}}; case 81: return {17, {0, 0, 1}};
    case railcars::GLASS: return {5, {0, 0, 1}}; case railcars::RUB: case BLACK: return {4, {.06, .06, .065}}; case RUBBER: return {6, {0, 0, 1}}; case CAST: return {7, {0, 0, 1}}; case CHROME: case railcars::ALU: return {15, {0, 0, 1}}; case HEADLAMP: return {8, {0, 0, 1}}; case TAILLAMP: return {9, {0, 0, 1}}; case AMBER: return {10, {0, 0, 1}}; } return {14, {0, 0, 1}};
}
/** a cab's or a van's measures: z of its nose and back, half width, heights of sill, cladding, bonnet edge, windscreen's foot and top, roof; bonnet and screen as they lie in z; the driver's door's back edge */
struct Dim { double zF, zB, w, yS, yC, yN, yB, yT, H, bonnet, rake, zD, e = 5, roofSq = .5; };

struct Van : railcars::Car {
  int lv = 2; carkit::CarLayout L; double headY = 1.6, headZ = .5, hub = .8, length = 0, width = 0, height = 0; struct Run { uint32_t from, to; int trade; int s = 0; double z0 = 0, z1 = 1, y0 = 0, y1 = 1; }; std::vector<Run> runs;   // runs: vertices drawn only for a vehicle of that trade (0-7)
  Skin k; double n0 = 1, kap = .87;
  double arch(double z) const { double y = -1; for (const auto& s : L.wheels) if (s.side > 0) { const double A = s.radius + (s.radius > .42 ? .085 : .065), d = z - s.z; if (std::fabs(d) < A) y = std::max(y, s.y + std::sqrt(A * A - d * d)); } return y; }
  std::vector<double> stops(double a, double b) const { std::vector<double> o{a, b}; const double step = lv > 1 ? .45 : lv ? .8 : 9; for (double z = a + step; z < b - step * .3; z += step) o.push_back(z); const int n = lv > 1 ? 12 : lv ? 6 : 3; for (const auto& s : L.wheels) if (s.side > 0) { const double A = s.radius + (s.radius > .42 ? .085 : .065); for (int q = -1; q <= n + 1; q++) { const double z = s.z + (q < 0 ? A + .001 : q > n ? -A - .001 : A * std::cos(M_PI * q / n) * .9999); if (z > a + .01 && z < b - .01) o.push_back(z); } } std::sort(o.begin(), o.end()); o.erase(std::unique(o.begin(), o.end(), [](double p, double q) { return q - p < .0005; }), o.end()); return o; }
  Face flank(int s) const { return {&k, 3 * s, n0}; }
  double noseEnd() const { return k.cf + kap * n0; }
  /** a strip of side wall from z a to b, cut by the wheels' openings */
  void row(int s, double a, double b, double y0, double y1, Mat m, double off = 0) {
    if (y1 - y0 < 1e-4) return; const Face f = flank(s); const auto Z = stops(a, b); const int nv = std::max(1, lv > 1 ? (int)std::ceil((y1 - y0) / .16) : lv ? (int)std::ceil((y1 - y0) / .5) : 1); std::vector<uint32_t> last;
    for (int r = 0; r <= nv; r++) { std::vector<uint32_t> R; for (double z : Z) { const double lo = std::min(y1, std::max(y0, arch(z))); R.push_back(on(f, -s * z, lo + (y1 - lo) * r / nv, off, m)); } if (r) strip(last, R, false); last = R; }
  }
  void nose(double y0, double y1, Mat m, int nv = 0, double off = 0, double a = M_PI / 4) { patch({&k, 2}, -a, a, y0, y1, lv > 1 ? 14 : lv ? 6 : 2, nv && lv > 1 ? nv : std::max(1, lv > 1 ? (int)std::ceil((y1 - y0) / .12) : lv ? (int)std::ceil((y1 - y0) / .3) : 1), m, off); }
  /** a shut line: a thin dark strip on the skin */
  void seam(const Face& f, double u0, double v0, double u1, double v1, double w = .011, Mat m = SEAM) { if (lv < 2) return; const int n = 4; std::vector<uint32_t> A, B; const bool up = std::fabs(v1 - v0) > std::fabs(u1 - u0); const double su = up ? 1 / std::max(.05, f.metres((u0 + u1) / 2, (v0 + v1) / 2)) : 0; for (int q = 0; q <= n; q++) { const double t = (double)q / n, u = u0 + (u1 - u0) * t, y = v0 + (v1 - v0) * t; A.push_back(on(f, u - (up ? w / 2 * su : 0), y - (up ? 0 : w / 2), .0018, m)); B.push_back(on(f, u + (up ? w / 2 * su : 0), y + (up ? 0 : w / 2), .0018, m)); } strip(A, B, false); }
  void pod(const Face& f, double u0, double u1, double y0, double y1, double r, Mat m, double off = .004, Mat trim = railcars::RUB) { if (lv < 2) { patch(f, u0, u1, y0, y1, lv ? 2 : 1, 1, m, .008); return; } const double e = .004 / f.metres(u0, y0); window(f, u0 - e, u1 + e, y0 - .004, y1 + .004, u0, u1, y0, y1, r, trim, m, .001, trim, off, std::fabs(u1 - u0) > .5 ? 4 : 2, 1); }
  void handle(const Face& f, double u, double y, Mat m = CLAD) { if (lv < 2) return; patch(f, u - .075, u + .075, y - .028, y + .028, 1, 1, SEAM, .003); const P3 a = f.at(u - .06, y + .006), b = f.at(u + .06, y + .006), n = f.normal(u, y) * .022; pipe({a, a + n, b + n, b}, .011, 5, m); }
  void letters(const Face& f, const std::string& s, double u, double y, double h, Mat m, double weight = .19) { if (!lv) return; const int was = fine; fine = 2; write(f, s, u, y, h, m, weight, .008); fine = was; }
  void trades(const Face& f, const char* const* t, double u, double y, double wide, double tall) { if (!lv || !t) return; for (int q = 0; q < 8; q++) { const std::string s = t[q]; const uint32_t a = (uint32_t)v.size(); letters(f, s, u, y, std::min(tall, wide / ((double)s.size() * .933)), TRADE, .2); runs.push_back({a, (uint32_t)v.size(), q}); } }
  /** a delivery's painted side between two z and two heights, as large as its shape allows; the picture's place on it: Van::sideAt */
  void side(const Face& f, int s, double z0, double z1, double y0, double y1, bool mayBe) {
    if (!mayBe) return; double L = z1 - z0, h = y1 - y0; const double a = L / h / SIDE_ASPECT; if (a > SIDE_STRETCH) L = h * SIDE_ASPECT * SIDE_STRETCH; else if (a < 1 / SIDE_STRETCH) h = L / SIDE_ASPECT * SIDE_STRETCH;
    const double zm = (z0 + z1) / 2, ym = (y0 + y1) / 2; const uint32_t from = (uint32_t)v.size(); patch(f, -s * zm - L / 2, -s * zm + L / 2, ym - h / 2, ym + h / 2, lv ? 4 : 1, lv ? 4 : 1, SIDEPIC, .0075); runs.push_back({from, (uint32_t)v.size(), SIDE_RUN, s, zm - L / 2, zm + L / 2, ym - h / 2, ym + h / 2});
  }
  void soft(P3 c, P3 h, Mat m, double sq = 6) { if (!lv) { box(c, h, m); return; } const double r = std::min(h.z * .4, .05); body({{c.z - h.z, c.y, h.x * .9, h.y * .85, sq, c.x}, {c.z - h.z + r, c.y, h.x, h.y, sq, c.x}, {c.z + h.z - r, c.y, h.x, h.y, sq, c.x}, {c.z + h.z, c.y, h.x * .9, h.y * .85, sq, c.x}}, lv > 1 ? 10 : 12, m); }

  void wheels(bool steelies) {
    hub = std::fabs(L.wheels[0].x); for (const auto& s : L.wheels) { const double R = s.radius, h = s.width / 2; ay = s.y; az = s.z; const P3 o{s.x, s.y, s.z}, X{(double)s.side, 0, 0};
      if (!lv) { lathe(o, X, {{-h, R * .9}, {h * .8, R}, {h, R * .62}}, 14, RUBBER); lathe(o, X, {{h * .9, R * .62}, {h * .5, .01}}, 14, CAST); ay = az = 0; continue; }
      lathe(o, X, {{-h, R * .60}, {-h, R * .88}, {-h * .82, R * .985}, {-h * .4, R}, {h * .4, R}, {h * .82, R * .985}, {h, R * .88}, {h * .97, R * .72}, {h * .90, R * .64}}, lv > 1 ? 20 : 24, RUBBER);
      const bool deep = !s.steers && R > .42; const double in = deep ? -.35 : .45; lathe(o, X, {{h * .92, R * .645}, {h * .84, R * .60}, {h * in, R * .56}, {h * (in - .05), R * .36}, {h * (in + .22), R * .27}, {h * (in + .3), R * .16}, {h * (in + .55), R * .13}, {h * (in + .55), 0}}, 16, CAST);
      if (lv > 1) for (int q = 0, nq = R > .42 ? 6 : 8; q < nq; q++) { const double a = 2 * M_PI * (q + .5) / nq; lathe(o + P3{s.side * h * (in - .02), std::sin(a) * R * .46, std::cos(a) * R * .46}, X, {{.006, R * .062}, {.006, 0}}, 8, steelies ? UNDER : CLAD); if (R > .42) lathe(o + P3{s.side * h * (in + .2), std::sin(a) * R * .215, std::cos(a) * R * .215}, X, {{0, .016}, {.02, .012}, {.02, 0}}, 5, METAL); }
      ay = az = 0; }
    if (lv) for (const auto& s : L.wheels) { const double A = s.radius + (s.radius > .42 ? .085 : .065), xo = std::fabs(s.x) + s.width / 2 + .02, xi = xo - s.width - .12; std::vector<P3> g; const int n = lv > 1 ? 12 : 6; for (double x : {xi, xo}) for (int q = 0; q <= n; q++) { const double a = M_PI * q / n; g.push_back({s.side * x, s.y + A * std::sin(a), s.z + A * std::cos(a)}); } sheet(g, 2, n + 1, false, UNDER); std::vector<uint32_t> R; for (int q = 0; q <= n; q++) R.push_back(put(g[(size_t)q], {(double)s.side, 0, 0}, UNDER)); const uint32_t c = put({s.side * xi, s.y, s.z}, {(double)s.side, 0, 0}, UNDER); for (int q = 0; q < n; q++) i.insert(i.end(), {R[(size_t)q], R[(size_t)q + 1], c}); }   // the wheel's house
  }

  /** the driver's end of any of them: nose, bonnet, windscreen, doors, roof, back to d.zB. sideRow: what fills the windows' row behind the doors */
  void shell(const Dim& d, Mat clad, Mat bodyM, const std::function<void(int, double, double, double, double)>& sideRow = nullptr, Mat glass = CABGLASS) {
    const double far_ = d.bonnet + d.rake; k = Skin(); k.e = d.e; k.eb = 7; k.cf = d.zF - far_ - .12; k.cb = d.zB + .07; kap = std::pow(2.0, -1 / d.e); const double N = d.zF - k.cf, tw = d.H > 2.5 ? .03 : .055, up = d.yB - d.yN; n0 = N;
    const auto P = [&](double y, double back, double w) { k.t.push_back({y, d.w - w, N - back, .07}); };
    P(d.yS, .09, .05); P(d.yS + .10, .02, .012); P(d.yC, 0, .004); P(d.yN - .16, .025, 0); P(d.yN - .04, .055 + d.bonnet * .03, 0); P(d.yN + up * .10, .10 + d.bonnet * .10, .002); P(d.yN + up * .5, d.bonnet * .56, .006); P(d.yN + up * .88, d.bonnet * .93, .01); P(d.yB, d.bonnet, .012); P(d.yB + (d.yT - d.yB) * .12, d.bonnet + d.rake * .14, .016); P(d.yB + (d.yT - d.yB) * .55, d.bonnet + d.rake * .60, .016 + tw * .5); P(d.yT, far_, .016 + tw);
    const double g0 = d.yB + .035, g1 = d.yT, F0 = noseEnd();
    for (int s : {-1, 1}) { const Face f = flank(s); row(s, k.cb, F0, d.yS, d.yC, clad); row(s, k.cb, F0, d.yC, g0, bodyM); if (d.zD > k.cb + .02) { if (sideRow) sideRow(s, k.cb, d.zD, g0, g1); else row(s, k.cb, d.zD, g0, g1, bodyM); }
      const double fr = k.cf + kap * n0 * .74, ua = -s * d.zD, ub = -s * F0, oa = -s * (d.zD + .09), ob = -s * fr; window(f, std::min(ua, ub), std::max(ua, ub), g0, g1, std::min(oa, ob), std::max(oa, ob), g0 + .025, g1 - .05, .05, bodyM, glass, .012, railcars::RUB, 0, 4, 3);
      if (lv > 1) { const double zc = k.cf + n0 * .30; const auto U = [&](double z) { return -s * z; }; seam(f, U(d.zD), d.yC - .12, U(d.zD), d.yT + .0); seam(f, U(zc), std::max(d.yC - .12, arch(zc) + .02), U(zc), g0); seam(f, U(d.zD), std::max(d.yC - .12, arch(d.zD) + .01), U(std::min(zc, d.zD + .5)), std::max(d.yC - .12, arch(d.zD) + .01)); handle(f, U(d.zD + .14), d.yB - .13); }
      // the mirror on its arm
      const double zm = k.cf + n0 * .62; const P3 at_ = f.at(-s * zm, d.yB + .10); if (lv) { const P3 c = at_ + P3{s * .19, .10, .02}; if (lv > 1) pipe({at_, at_ + P3{s * .10, .0, .01}, c}, .022, 8, CLAD); const double mh = d.H > 2.5 ? .20 : .13; body({{c.z - .035, c.y, .085, mh * .94, 5, c.x}, {c.z + .02, c.y, .095, mh, 4, c.x}, {c.z + .07, c.y, .06, mh * .7, 3, c.x}}, 10, CLAD); if (lv > 1) box(c + P3{0, .01, -.037}, {.072, mh * .82, .003}, METAL); }
    }
    nose(d.yS, d.yC, clad); nose(d.yC, d.yN - .16, bodyM); nose(d.yN - .16, d.yB, bodyM, 8);
    { const Face F{&k, 2}; const double q = M_PI / 4, a = .69; window(F, -q, q, d.yB, d.yT, -a, a, d.yB + .055, d.yT - .035, .07, bodyM, glass, .008, railcars::RUB, 0, 10, 4); patch(F, -.66, .66, d.yB - .015, d.yB + .05, lv > 1 ? 10 : 2, 1, CLAD, .006); wiper(F, -.45, d.yB + .05, d.yB + (d.yT - d.yB) * .62, .42); wiper(F, .10, d.yB + .05, d.yB + (d.yT - d.yB) * .62, .42);
      for (int s : {-1, 1}) seam(F, s * .66, d.yN - .05, s * .60, d.yB - .03); seam(F, -.66, d.yN - .05, .66, d.yN - .05); }
    { Skin r = k; r.t = {k.t.back()}; r.dome = true; r.rise = d.H - d.yT; r.rakeF = std::min(.35, N * .3); r.rakeB = .02; r.sq = d.roofSq; const int n = lv > 1 ? 7 : lv ? 3 : 2; for (int s : {-1, 1}) patch({&r, s}, s > 0 ? -r.cf : r.cb, s > 0 ? -r.cb : r.cf, 0, 1, 1, n, bodyM); for (int p : {-2, 2}) patch({&r, p}, -M_PI / 2, M_PI / 2, 0, 1, lv > 1 ? 18 : lv ? 8 : 5, n, bodyM); }
    { const Face B{&k, -2}; const int nu = lv > 1 ? 14 : lv ? 8 : 6; patch(B, -M_PI / 2, M_PI / 2, d.yS, d.yT, nu, lv > 1 ? 5 : 1, bodyM); }
    if (lv) floorPan(d.w - .16, d.yS + .03, d.zB + .1, d.zF - .25);
  }
  /** lamps, grille, plate and bumper for a nose laid by shell() */
  void face(const Dim& d, int style) {   // style 0 a van, 1 a lorry, 2 an upright step van
    const Face F{&k, 2}; const double y1 = d.yN - .05, y0 = y1 - (style ? .21 : .20), g1 = style == 1 ? d.yN - .06 : d.yN - .10, g0 = style == 1 ? d.yC + .06 : d.yN - .30;
    pod(F, -.40, .40, g0, g1, .05, LENS); if (lv > 1) { const int n = style == 1 ? 5 : 4; for (int q = 0; q < n; q++) moulding(F, -.37, .37, g0 + (g1 - g0) * (q + .5) / n, .011, style == 1 ? METAL : CLAD, .012, 5); }
    for (int s : {-1, 1}) { const double a = s * .50, b = s * .755; if (lv > 1) { pod(F, std::min(a, b), std::max(a, b), y0, y1, .055, LENS); lamp(F, s * .60, (y0 + y1) / 2 + .01, .068, BEAM); lamp(F, s * .705, (y0 + y1) / 2 + .015, .044, TURN); moulding(F, s * .53, s * .73, y0 + .022, .007, BEAM, .007, 5); } else patch(F, std::min(a, b), std::max(a, b), y0, y1, 1, 1, BEAM, .010);
      if (lv > 1 && !style) lamp(F, s * .62, d.yS + .15, .045, BEAM); }
    if (lv > 1) { pod(F, -.44, .44, d.yS + .07, d.yS + .19, .04, SEAM); pod(F, -.215, .215, d.yC - .10, d.yC + .015, .01, PALE, .012); }
    if (style) { soft({0, d.yS + .16, d.zF + .015}, {d.w - .05, .13, .055}, style == 1 ? METAL : CLAD); }
  }
  void tail(const Dim& d, bool panes, Mat clad) {   // a van's back: two doors, tall lamps on the corners
    const Face B{&k, -2}; const auto X = [&](double x) { return angleAt(x / d.w, 7); }; const double g0 = d.yB + .06, g1 = d.yT - .09;
    for (int s : {-1, 1}) { const double a = s * X(d.w * .845), b = s * X(d.w * .985); const double lo = std::min(a, b), hi = std::max(a, b); patch(B, lo, hi, d.yB - .30, d.yB - .02, lv ? 3 : 1, 1, STOP, .010); if (lv) { patch(B, lo, hi, d.yB - .02, d.yB + .11, 3, 1, TURN, .010); patch(B, lo, hi, d.yB + .11, d.yB + .22, 3, 1, BACKUP, .010); }
      if (panes) pod(B, std::min(s * X(.07), s * X(d.w * .74)), std::max(s * X(.07), s * X(d.w * .74)), g0, g1, .05, railcars::GLASS); if (lv > 1) { for (double y : {d.yC + .10, d.yB + .02, d.yT - .12}) box(B.at(s * X(d.w * .82), y) + P3{0, 0, -.010}, {.035, .028, .012}, clad); seam(B, s * X(d.w * .80), d.yC + .02, s * X(d.w * .80), d.yT - .02); } }
    seam(B, 0, d.yC + .02, 0, d.yT - .02, .014); seam(B, -X(d.w * .8), d.yC + .02, X(d.w * .8), d.yC + .02); handle(B, X(.12), d.yB - .16, clad); if (lv > 1) { pod(B, X(-.62), X(-.18), d.yC + .16, d.yC + .28, .01, PALE); pod(B, -X(.16), X(.16), d.yT + .0 - .055, d.yT - .025, .01, STOP); }
    soft({0, d.yS + .15, d.zB - .02}, {d.w - .02, .11, .075}, clad);
  }
  void beacons(double y, double z, double w, bool bar) { if (bar) { soft({0, y + .03, z}, {w, .035, .12}, CLAD); for (int s : {-1, 1}) soft({s * w * .62, y + .085, z}, {w * .36, .055, .11}, BLINK, 5); if (lv > 1) soft({0, y + .08, z}, {w * .22, .045, .10}, PALE, 5); } else for (int s : {-1, 1}) { if (!lv) { box({s * w, y + .05, z}, {.06, .05, .06}, BLINK); continue; } lathe({s * w, y - .01, z}, {0, 1, 0}, {{0, .085}, {.03, .08}}, 14, CLAD); lathe({s * w, y + .02, z}, {0, 1, 0}, {{0, .07}, {.07, .066}, {.11, .04}, {.12, 0}}, 14, BLINK); } }
  void stripe(double y0, double y1, Mat m, double z0, double z1) { for (int s : {-1, 1}) row(s, z0, z1, y0, y1, m, .005); }

  /** a load box behind a cab, on its frame: posts, roller door, lamps, bars; the trade on its sides */
  void cargo(double z0, double z1, double y0, double y1, double w, const char* const* tr, bool guards) {
    Skin c; c.e = c.eb = 14; c.cf = z1 - .02; c.cb = z0 + .02; c.t = {{y0, w, .02, .02}, {y1, w, .02, .02}}; for (int s : {-1, 1}) patch({&c, s}, s > 0 ? -z1 : z0, s > 0 ? -z0 : z1, y0, y1, 1, 1, P2); quad({-w, y1, z0}, {w, y1, z0}, {w, y1, z1}, {-w, y1, z1}, PALE); quad({-w, y0, z0}, {w, y0, z0}, {w, y0, z1}, {-w, y0, z1}, UNDER); for (double z : {z0, z1}) quad({-w, y0, z}, {w, y0, z}, {w, y1, z}, {-w, y1, z}, z == z0 ? PALE : P2);
    const double t = .045, e = .006, zm = (z0 + z1) / 2, hz = (z1 - z0) / 2; for (int s : {-1, 1}) { box({s * (w - t + e), y1 - t + e, zm}, {t, t, hz + e}, METAL); box({s * (w - t + e), y0 + t * .8, zm}, {t, t * 1.2, hz + e}, METAL); if (lv) for (double z : {z0 + t - e, z1 - t + e}) box({s * (w - t + e), (y0 + y1) / 2, z}, {t, (y1 - y0) / 2, t}, METAL); }
    if (lv) for (double z : {z0 + t - e, z1 - t + e}) box({0, y1 - t + e, z}, {w, t, t}, METAL); box({0, y0 + .02, z0 + .02}, {w, .09, .04}, METAL);
    if (lv > 1) { for (int s : {-1, 1}) { const int n = (int)std::lround((z1 - z0) / .62); for (int q = 1; q < n; q++) { const double z = z0 + (z1 - z0) * q / n; for (double y : {y0 + .13, y1 - .12}) lathe({s * w, y, z}, {(double)s, 0, 0}, {{.004, .013}, {.005, 0}}, 6, METAL); seam({&c, s}, -s * z, y0 + .10, -s * z, y1 - .09, .006, UNDER); } for (int q = 0; q < 3; q++) lamp({&c, s}, -s * (z0 + (z1 - z0) * (.04 + .46 * q)), y0 + .05, .022, q ? TURN : STOP); }
      for (int q = 1; q < 9; q++) seam({&c, -2}, -angleAt(.90, 14), y0 + (y1 - y0) * q / 9, angleAt(.90, 14), y0 + (y1 - y0) * q / 9, .010); box({0, y0 + .22, z0 - .018}, {.10, .03, .018}, METAL); for (double x : {-.42, 0., .42}) { lamp({&c, -2}, angleAt(x * .3 / w, 14), y1 - .04, .020, STOP); lamp({&c, 2}, angleAt(x * 1.8 / w, 14), y1 - .04, .020, TURN); } }
    for (int s : {-1, 1}) side({&c, s}, s, z0 + .10, z1 - .10, y0 + .12, y1 - .10, tr != nullptr);
    for (int s : {-1, 1}) trades({&c, s}, tr, -s * zm, y0 + (y1 - y0) * .56, (z1 - z0) * .78, (y1 - y0) * .30);
    // the frame, the bar across the back with its lamps, flaps, tanks, side guards
    const double fy = y0 - .13; for (int s : {-1, 1}) box({s * .42, fy, (z0 + L.max[2] - 1.0) / 2}, {.045, .10, (L.max[2] - 1.0 - z0) / 2}, UNDER); if (lv) { box({0, fy - .02, zm}, {w - .15, .05, .06}, UNDER); lathe({-w + .25, L.wheels[0].radius, L.rearAxleZ}, {1, 0, 0}, {{0, .07}, {w - .45, .08}, {w - .40, .19}, {w - .10, .19}, {w - .05, .08}, {2 * w - .5, .07}}, 14, UNDER); }
    const double by = L.wheels[0].radius + .06; box({0, by, z0 + .05}, {w - .06, .055, .035}, UNDER); for (int s : {-1, 1}) { box({s * .5, (by + fy) / 2, z0 + .10}, {.03, std::fabs(fy - by) / 2 + .04, .03}, UNDER); box({s * (w - .26), by, z0 + .005}, {.13, .05, .02}, STOP); if (lv) { box({s * (w - .44), by, z0 + .005}, {.045, .05, .02}, TURN); box({s * (w - .52), by, z0 + .005}, {.03, .05, .02}, BACKUP); } if (lv > 1) { box({s * (w - .20), L.wheels[0].radius * .85, L.rearAxleZ - L.wheels[0].radius - .16}, {.17, L.wheels[0].radius * .55, .008}, SEAM); } }
    if (lv > 1) box({0, by, z0 + .003}, {.22, .05, .02}, PALE); const double ga = L.rearAxleZ + L.wheels[0].radius + .25, gb = L.frontAxleZ - L.wheels[0].radius - .35; if (lv && gb - ga > .5) { soft({w - .30, fy - .16, gb - .45}, {.22, .20, .42}, METAL, 3); soft({-w + .28, fy - .15, gb - .30}, {.18, .17, .26}, UNDER, 8); if (guards) for (int s : {-1, 1}) for (double y : {by - .02, by + .24}) box({s * (w - .05), y, (ga + gb) / 2 - (lv ? .25 : 0)}, {.015, .045, (gb - ga) / 2 - .25}, METAL); }
  }
};

/** what stands on a car's roof (y 0), facing +z */
inline Van roofKit(int kind, int lv) {
  Van c; c.lv = lv; c.fine = lv > 1 ? 2 : 1; if (kind == KIT_POLICE) { c.beacons(0, 0, .50, true); return c; }
  c.soft({0, .012, 0}, {.24, .016, .09}, CLAD); c.body({{-.075, .085, .17, .062, 6}, {-.05, .085, .19, .068, 6}, {.05, .085, .19, .068, 6}, {.075, .085, .17, .062, 6}}, lv > 1 ? 16 : lv ? 10 : 6, LITSIGN);
  if (lv) for (int s : {-1, 1}) { const double h = .062, q = h / 6, adv = q * 5.6; const char* const sign = geo::words::thing("taxi.roof"); for (int n = 0; n < 4 && sign[n] && sign[n] != ' '; n++) for (auto& l : railcars::Car::glyph(sign[n])) for (size_t j = 0; j + 1 < l.size(); j++) { const auto P = [&](const std::array<double, 2>& a) { return P3{-s * (-2 * adv + q * .8 + adv * n + a[0] * q), .085 - h / 2 + a[1] * q, s * .077}; }; c.rod(P(l[j]), P(l[j + 1]), .0065, 4, SEAM); } }
  return c;
}
inline Van build(int kind, int lv, const char* const* trades = nullptr, double kerb = 1) {   // kerb: the side of its sliding door, 1 right, -1 left
  if (kind >= KIT_TAXI) return roofKit(kind, lv);
  Van c; c.lv = lv; c.fine = lv > 1 ? 2 : 1; const carkit::CarSpec s = specOf(kind); c.L = carkit::buildBody(s).layout; const double R = s.wheelRadius, zF = s.wheelbase / 2 + s.frontOverhang, zB = zF - s.length, w = s.width / 2, H = s.height; Dim d; d.zF = zF; d.zB = zB; d.w = w; d.H = H; d.yS = s.clearance; d.bonnet = s.hoodLength; d.rake = s.windscreenRake; d.yN = s.noseHeight; d.yB = s.beltHeight; d.yC = d.yS + .32; d.yT = H - .16;
  c.length = s.length; c.width = s.width; c.height = H; const double top = std::max(R * 2 + .10, 0.0);
  if (kind == VAN || kind == VAN_TALL || kind == POLICE_VAN || kind == SAMU || kind == POSTE) {
    const bool small = kind == POSTE; if (small) { d.yT = H - .13; } d.rake = std::max(d.rake, .74); d.zD = zF - d.bonnet - d.rake * .5 - .98; const bool dressed = kind == POLICE_VAN || kind == SAMU || kind == POSTE; const Mat clad = CLAD;
    std::function<void(int, double, double, double, double)> panes; if (kind == POLICE_VAN) panes = [&](int q, double a, double b, double y0, double y1) { const double m = (a + b) / 2; for (int n = 0; n < 2; n++) { const double z0 = n ? m : a, z1 = n ? b : m, lo = std::min(-q * z0, -q * z1), hi = std::max(-q * z0, -q * z1); c.window(c.flank(q), lo, hi, y0, y1, lo + .10, hi - .10, y0 + .06, y1 - .07, .08, P1, railcars::GLASS, .008, railcars::RUB, 0, 1, 2); } };
    if (kind == SAMU) panes = [&](int q, double a, double b, double y0, double y1) { const double m = b - (b - a) * .42, lo = std::min(-q * m, -q * b), hi = std::max(-q * m, -q * b); c.window(c.flank(q), lo, hi, y0, y1, lo + .10, hi - .10, y0 + (y1 - y0) * .34, y1 - .07, .06, P1, MILK, .006, railcars::RUB, 0, 1, 1); c.row(q, a, m, y0, y1, P1); };
    c.shell(d, clad, P1, panes, kind == POLICE_VAN ? railcars::GLASS : CABGLASS); c.face(d, 0); c.tail(d, kind == POLICE_VAN || kind == VAN || kind == POSTE, clad);
    for (int q : {-1, 1}) { const Face f = c.flank(q); const auto U = [&](double z) { return -q * z; }; const double lo = d.yC - .10, zs = d.zD - (small ? .95 : 1.15), rail = d.yB - .03;   // the sliding door at the kerb, a panel pressed into the left; its rail; a rubbing strip; the filler flap
      c.seam(f, U(zs), std::max(lo, c.arch(zs) + .02), U(zs), d.yT); if (q * kerb > 0) { c.seam(f, U(zs), lo, U(d.zD), lo); if (lv > 1) { c.moulding(f, U(zB + .30), U(zs + .04), rail, .012, SEAM, .001); c.handle(f, U(zs + .16), d.yB - .13); } } else c.seam(f, U(zB + .25), rail, U(d.zD - .04), rail);
      if (lv > 1) { const double zf = d.zD + .06; (void)zf; if (q * kerb < 0) c.pod(f, U(d.zD - .10) - .09, U(d.zD - .10) + .09, d.yB - .30, d.yB - .12, .03, P1, .002, SEAM); if (!dressed) c.moulding(f, U(c.L.rearAxleZ + R + .14), U(c.L.frontAxleZ - R - .14), d.yC + .17, .022, CLAD, .006); c.lamp(f, U(c.L.frontAxleZ - R - .16), d.yB - .22, .022, TURN);
        c.moulding(f, U(zB + .12), U(c.k.cf), d.yT + .008, .010, SEAM, -.002); } }
    const double text = (d.zD + zB) / 2;
    if (kind == POLICE_VAN) { const double y = d.yB - .26; c.stripe(y, y + .16, BLUE, c.k.cb, c.k.cf + c.n0 * .52); if (lv) { c.stripe(y - .035, y - .008, REDS, c.k.cb, c.k.cf + c.n0 * .52); } for (int q : {-1, 1}) { c.letters(c.flank(q), geo::words::thing("van.police"), -q * (text), y + .08, .125, PALE, .2); } c.letters({&c.k, 2}, geo::words::thing("van.police"), 0, d.yN + (d.yB - d.yN) * .42, .15, BLUE, .2); c.letters({&c.k, -2}, geo::words::thing("van.police"), 0, d.yB - .05, .12, BLUE, .2); c.beacons(H, d.zF - d.bonnet - d.rake - .35, w * .72, true); }
    if (kind == SAMU) { const double y = d.yB - .24; c.stripe(y, y + .13, FLUO, c.k.cb, c.k.cf + c.n0 * .52); c.stripe(y + .13, y + .165, BLUE, c.k.cb, c.k.cf + c.n0 * .52); for (int q : {-1, 1}) { c.letters(c.flank(q), geo::words::thing("van.rescue"), -q * (zB + (d.zD - zB) * .30), d.yB + (d.yT - d.yB) * .50, .30, BLUE, .2); c.letters(c.flank(q), geo::words::thing("van.ambulance"), -q * text, y + .065, .095, BLUE, .19); } c.letters({&c.k, 2}, geo::words::thing("van.ambulance"), 0, d.yN + (d.yB - d.yN) * .42, .125, REDS, .2); c.letters({&c.k, -2}, geo::words::thing("van.ambulance"), 0, d.yB + (d.yT - d.yB) * .62, .14, BLUE, .19); c.beacons(H, d.zF - d.bonnet - d.rake - .35, w * .72, true); c.beacons(H - .01, zB + .28, w * .66, false); if (lv > 1) c.soft({0, H + .03, (zB + d.zD) / 2}, {.32, .06, .34}, PALE); }
    if (kind == POSTE) { c.stripe(d.yB - .22, d.yB - .15, POSTBLUE, c.k.cb, d.zD - .02); for (int q : {-1, 1}) c.letters(c.flank(q), geo::words::thing("van.mail"), -q * text, d.yB + (d.yT - d.yB) * .50, .21, POSTBLUE, .2); c.letters({&c.k, 2}, geo::words::thing("van.mail"), 0, d.yN + (d.yB - d.yN) * .42, .10, POSTBLUE, .2); c.letters({&c.k, -2}, geo::words::thing("van.mail"), angleAt(.45, 7) * 0, d.yC + .40, .09, POSTBLUE, .2); }
    if (kind == VAN_TALL && lv > 1) for (double x : {-.62, .62}) { c.rod({x * w, H + .05, zB + .35}, {x * w, H + .05, d.zD - .1}, .018, 8, METAL); for (int q = 0; q < 4; q++) c.box({x * w, H + .02, zB + .4 + q * (d.zD - zB - .6) / 3}, {.02, .04, .03}, METAL); }
    if (kind == VAN_TALL && lv > 1) for (int q = 0; q < 3; q++) c.rod({-.66 * w, H + .06, zB + .5 + q * (d.zD - zB - .8) / 2}, {.66 * w, H + .06, zB + .5 + q * (d.zD - zB - .8) / 2}, .016, 8, METAL);
    c.wheels(!dressed || small);
  } else if (kind == STEPVAN) {
    d.e = 9; d.yC = d.yS + .26; d.yN = std::max(d.yN, 1.10); d.yB = std::max(d.yB, d.yN + .22); d.yT = H - .38; d.roofSq = .35; d.bonnet = std::max(.42, d.bonnet * .8); d.rake = .20; d.zD = zF - d.bonnet - d.rake * .5 - .95; c.shell(d, METAL, P1); c.face(d, 2);
    const Face F{&c.k, 2}, B{&c.k, -2}; c.seam(F, 0, d.yB + .05, 0, d.yT - .03, .035, P1); for (int q = 0; q < 5; q++) if (lv > 1) c.lamp({&c.k, 2}, -.5 + q * .25, d.yT + .0 - .015, .022, TURN);
    for (int q : {-1, 1}) { const Face f = c.flank(q); const auto U = [&](double z) { return -q * z; }; for (double y : {d.yC + .02, d.yB - .02, d.yT - .02}) c.moulding(f, U(zB + .10), U(d.zD - .03), y, .018, METAL, .002); if (lv > 1) for (int n = 1; n < 8; n++) { const double z = zB + (d.zD - zB) * n / 8; c.seam(f, U(z), std::max(d.yC + .04, c.arch(z) + .02), U(z), d.yT - .04, .006, UNDER); } if (lv > 1) { c.rod(f.at(U(d.zD + .05), 1.0) + P3{q * .05, 0, 0}, f.at(U(d.zD + .05), 1.75) + P3{q * .05, 0, 0}, .013, 8, METAL); c.box({q * (w - .06), d.yS + .02, d.zD + .5}, {.10, .02, .32}, METAL); }
      c.side(f, q, zB + .14, d.zD - .08, d.yB + .01, d.yT - .05, trades != nullptr);
      c.trades(f, trades, U((zB + d.zD) / 2), d.yB + (d.yT - d.yB) * .52, (d.zD - zB) * .76, .52); }
    if (lv > 1) { const auto X = [&](double x) { return angleAt(x, 7); }; c.pod(B, -X(.72), X(.72), d.yC + .12, d.yT - .10, .02, PALE); for (int n = 1; n < 9; n++) c.seam(B, -X(.72), d.yC + .12 + (d.yT - d.yC - .22) * n / 9, X(.72), d.yC + .12 + (d.yT - d.yC - .22) * n / 9, .009); c.handle(B, 0, d.yC + .42, METAL); }
    for (int q : {-1, 1}) { const auto X = [&](double x) { return angleAt(x, 7); }; const double a = q * X(.80), b = q * X(.95); c.patch(B, std::min(a, b), std::max(a, b), d.yC + .10, d.yC + .30, 1, 1, STOP, .012); if (lv) { c.patch(B, std::min(a, b), std::max(a, b), d.yC + .30, d.yC + .42, 1, 1, TURN, .012); c.patch(B, std::min(a, b), std::max(a, b), d.yC + .42, d.yC + .52, 1, 1, BACKUP, .012); } }
    c.soft({0, d.yS + .13, zB - .03}, {w, .10, .10}, METAL); c.wheels(true);
  } else {
    const bool eu = kind == LORRY_EU, big = kind != BOXTRUCK; d.w = w - .025; d.e = eu ? 8 : 6; d.H = eu ? 2.95 : kind == LORRY_US ? 2.80 : 2.42; d.yT = d.H - .20; d.roofSq = .45; d.yC = d.yS + .36; d.bonnet = eu ? .18 : s.hoodLength; d.rake = eu ? .22 : std::max(.42, s.windscreenRake); d.yN = std::max(s.noseHeight, R * 2 + .20); d.yB = eu ? d.yN + .28 : std::max(d.yN + .22, s.beltHeight - (big ? .10 : 0)); const double len = eu ? 1.85 : big ? 1.35 : 1.15; const double back = zF - d.bonnet - d.rake - len + (eu ? .25 : 0); d.zB = back; d.zD = back + (eu ? .42 : .12); (void)top;
    c.shell(d, big && !eu ? P1 : CLAD, P1); c.face(d, 1); const double floor = std::max(R * 2 + .10, 1.0); c.cargo(zB, back - .14, floor, H, w, trades, eu || kind == BOXTRUCK);
    if (lv && big) { const double z = back - .05; if (eu) { c.soft({0, d.H + .14, back + .75}, {w * .72, .15, .55}, P1, 4); } else c.pipe({{-w + .10, .9, z}, {-w + .10, 3.0, z}, {-w + .10, 3.18, z - .10}}, .055, 10, METAL); }   // a deflector on the European cab, a stack behind the American
    if (lv) for (int q : {-1, 1}) { c.soft({q * (w - .16), d.yS + .08, d.zD + .42}, {.14, .035, .26}, METAL); if (lv > 1) { c.box({q * (w - .14), d.yS + .30, d.zD + .42}, {.10, .02, .22}, METAL); const Face f = c.flank(q); c.rod(f.at(-q * (d.zD + .03), d.yB - .35) + P3{q * .045, 0, 0}, f.at(-q * (d.zD + .03), d.yB + .45) + P3{q * .045, 0, 0}, .014, 8, METAL); } }
    if (lv > 1 && !eu) for (int q = 0; q < 5; q++) c.lamp({&c.k, 2}, -.44 + q * .22, d.yT + .0 - .012, .022, TURN); c.wheels(true);
  }
  c.headY = std::min(d.yT - .20, d.yB + (kind == BOXTRUCK || kind >= LORRY_US || kind == STEPVAN ? .60 : .50)); c.headZ = zF - d.bonnet - (kind == LORRY_EU ? .92 : kind == STEPVAN ? .80 : .88); return c;
}

}  // namespace vans
}  // namespace geo
