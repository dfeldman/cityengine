// furniture_fine.hpp — PORT-ONLY: well modelled street and park furniture in place of the TS's boxes (boulevard_furniture.hpp, us_furniture.hpp, street_extras.hpp, models.hpp, terraces.hpp): bent tubes,
// curved slats, cast iron, rounded cabinets. Same seats, sizes and places as the pieces they stand in for (cast_sitting.hpp's benchKind). Two levels each: near (at most 3,000 triangles for a chair,
// 6,000 for larger things) and far (300 or fewer). Frame: the foot at the origin, +z ahead, x across. Drawn by godot/src/furniture_port.h with shaders/furniture.gdshaderinc. Picture: tests/furniture_view.cpp
#pragma once
#include <algorithm>
#include "words/thing_words.hpp"
#include "furniture_marks.hpp"
#include "moto_mesh.hpp"

namespace geo {
namespace fine {
using moto::P3; using moto::Mat;
/** what a surface is (furniture.gdshaderinc). TINT, TINT2: the instance's own colours, as painted */
enum Surface : uint8_t { PAINTED = 0, TINT = 1, TINT2 = 2, WOOD = 3, STEEL = 4, IRON = 5, STONE = 6, PANE = 7, SOIL = 8, LEAF = 9, PLASTIC = 10, SACK = 11, CANE = 12, CLEAR = 13, TINT_IRON = 14, PETAL = 15, NET = 16, ENAMEL = 17, BRASS_NO = 18, GLOW = 19, CAST = 20, LENS = 21, GALV = 22, LINEMAP = 23, BRUSHED = 24, BOARD = 25, DOOR_PAINT = 26, PRINT = 27, STUCK = 28, SOME = 29, FENCE_FIELD = 30, OLD_IRON = 32, TINT_BOARD = 33 };   // OLD_IRON: TINT that flakes and rusts (all other paint is sound); TINT_BOARD: boards in the TINT. 31 is the shader's own.   // STUCK: TINT paint that people put stickers on

struct Look { uint8_t surface; float r, g, b; };

struct Piece : moto::Mesh {
  std::vector<Look> looks;
  explicit Piece(bool near) { fine = near ? 2 : 1; }
  bool close = false;   // seen from a few metres: street_details.hpp
  bool near() const { return fine > 1; }
  double farSmall = 0;   // a block whose middle half extent is below this is left out from far
  int farSeg = 99;   // the most sides a round part has from far; below 99 its profile is thinned too
  void lathe(P3 o, P3 d, const std::vector<std::pair<double, double>>& prof, int seg, Mat m, bool hard = false) {
    if (near() || farSeg == 99) { moto::Mesh::lathe(o, d, prof, seg, m, hard); return; } double big = 0; for (const auto& e : prof) big = std::max(big, e.second); if (big < .04 && prof.size() > 2) return;
    std::vector<std::pair<double, double>> q; for (size_t i = 0; i < prof.size(); i++) if (!i || i + 1 == prof.size() || std::hypot(prof[i].first - q.back().first, prof[i].second - q.back().second) > .22 * big + .02) q.push_back(prof[i]); moto::Mesh::lathe(o, d, q, std::min(seg, farSeg), m, hard); }
  Mat look(Surface s, double r = 1, double g = 1, double b = 1) { looks.push_back({(uint8_t)s, (float)r, (float)g, (float)b}); return (Mat)(looks.size() - 1); }
  using Path = std::vector<P3>;
  void put(P3 p, P3 n, Mat m) { v.push_back({{(float)p.x, (float)p.y, (float)p.z}, {(float)n.x, (float)n.y, (float)n.z}, {0, 0}, (uint8_t)m}); }
  void face(P3 a, P3 b, P3 c, P3 d, P3 n, Mat m) { const uint32_t k = (uint32_t)v.size(); put(a, n, m); put(b, n, m); put(c, n, m); put(d, n, m); i.insert(i.end(), {k, k + 1, k + 2, k, k + 2, k + 3}); }
  static P3 mirror(P3 p) { return {-p.x, p.y, p.z}; }
  static Path mirror(Path p) { for (auto& q : p) q.x = -q.x; return p; }
  Path bend(const Path& k, int per) const { return near() ? curve(k, per) : k; }
  template <class T> static std::vector<T> some(const std::vector<T>& k, int most) { const int n = (int)k.size(); if (n <= most) return k; std::vector<T> o; for (int j = 0; j < most; j++) o.push_back(k[(size_t)std::lround((double)j * (n - 1) / (most - 1))]); return o; }   // (far off: a few of the points)
  /** a bent tube through the points; far off three-sided and straight between them */
  void tube(const Path& path, double r, Mat m, int seg = 8, int per = 4) {
    const Path k = near() ? path : some(path, 5);
    if (near()) { pipe(k.size() > 2 ? curve(k, per) : k, r, seg, m); return; }
    P3 a = unit(cross(std::fabs(unit(k[1] - k[0]).y) > .9 ? P3{1, 0, 0} : P3{0, 1, 0}, k[1] - k[0])); Path g; const int n = (int)k.size(); for (int j = 0; j < n; j++) { const P3 d = unit(k[(size_t)std::min(j + 1, n - 1)] - k[(size_t)std::max(j - 1, 0)]); a = unit(a - d * dot(a, d)); const P3 b = cross(d, a); for (int s = 0; s < 3; s++) { const double t = 2 * M_PI * s / 3; g.push_back(k[(size_t)j] + (a * std::cos(t) + b * std::sin(t)) * (r * 1.15)); } } sheet(g, n, 3, true, m);
  }
  /** a flat bar w wide along `side`, t thick, through the points; far off a ribbon */
  void bar(const Path& k, P3 side, double w, double t, Mat m, int per = 4) {
    const Path p = !near() ? some(k, 4) : k.size() > 2 ? bend(k, per) : k; side = unit(side); const int n = (int)p.size(); std::vector<P3> up((size_t)n); for (int j = 0; j < n; j++) up[(size_t)j] = unit(cross(p[(size_t)std::min(j + 1, n - 1)] - p[(size_t)std::max(j - 1, 0)], side));
    const auto run = [&](double x0, double y0, double x1, double y1, int nk) { const uint32_t b = (uint32_t)v.size(); for (int j = 0; j < n; j++) { const P3 u = up[(size_t)j], nn = nk == 0 ? u : nk == 1 ? side : nk == 2 ? u * -1 : side * -1; put(p[(size_t)j] + side * (x0 * w / 2) + u * (y0 * t / 2), nn, m); put(p[(size_t)j] + side * (x1 * w / 2) + u * (y1 * t / 2), nn, m); } for (int j = 0; j + 1 < n; j++) { const uint32_t a = b + (uint32_t)j * 2; i.insert(i.end(), {a, a + 1, a + 2, a + 1, a + 3, a + 2}); } };
    if (!near() && t < .025) { run(-1, 0, 1, 0, 0); return; } run(-1, 1, 1, 1, 0); run(1, 1, 1, -1, 1); run(1, -1, -1, -1, 2); run(-1, -1, -1, 1, 3);
    if (near()) for (int e = 0; e < 2; e++) { const size_t j = e ? (size_t)n - 1 : 0; const P3 d = unit(cross(side, up[j])) * (e ? 1 : -1), a = side * (w / 2), b = up[j] * (t / 2); face(p[j] - a - b, p[j] + a - b, p[j] + a + b, p[j] - a + b, d, m); }
  }
  /** a sawn board or a block, its edges broken: c its middle, ex ey its half sizes along the axes X, Y (Z = X x Y) */
  void block(P3 c, P3 X, P3 Y, double hx, double hy, double hz, double ch, Mat m) {
    if (!near() && farSmall > 0) { double e[3] = {hx, hy, hz}; std::sort(e, e + 3); if (e[1] < farSmall) return; }
    X = unit(X); Y = unit(Y); const P3 Z = cross(X, Y); if (!near()) ch = 0; const P3 A[3] = {X, Y, Z}; const double h[3] = {hx, hy, hz}, big = std::max({hx, hy, hz}); int thin = 0; for (double q : h) thin += q < big / 4; const auto at = [&](double a, double b, double d) { return c + X * a + Y * b + Z * d; };
    for (int k = 0; k < 3; k++) for (double s : {-1.0, 1.0}) { if (!near() && thin > 1 && h[k] == big) continue; const int u = (k + 1) % 3, w = (k + 2) % 3; const auto q = [&](double a, double b) { double e[3]; e[k] = s * h[k]; e[u] = a * (h[u] - ch); e[w] = b * (h[w] - ch); return at(e[0], e[1], e[2]); }; face(q(-1, -1), q(1, -1), q(1, 1), q(-1, 1), A[k] * s, m); }
    if (ch <= 0) return;
    for (int k = 0; k < 3; k++) for (double s : {-1.0, 1.0}) for (double t : {-1.0, 1.0}) { const int u = (k + 1) % 3, w = (k + 2) % 3; const auto q = [&](double l, bool first) { double e[3]; e[k] = l * (h[k] - ch); e[u] = s * (h[u] - (first ? 0 : ch)); e[w] = t * (h[w] - (first ? ch : 0)); return at(e[0], e[1], e[2]); }; face(q(-1, true), q(1, true), q(1, false), q(-1, false), unit(A[u] * s + A[w] * t), m); }
    for (double a : {-1.0, 1.0}) for (double b : {-1.0, 1.0}) for (double d : {-1.0, 1.0}) { const uint32_t k = (uint32_t)v.size(); const P3 n = unit(X * a + Y * b + Z * d); put(at(a * hx, b * (hy - ch), d * (hz - ch)), n, m); put(at(a * (hx - ch), b * hy, d * (hz - ch)), n, m); put(at(a * (hx - ch), b * (hy - ch), d * hz), n, m); i.insert(i.end(), {k, k + 1, k + 2}); }
  }
  void block(P3 c, double hx, double hy, double hz, double ch, Mat m) { block(c, {1, 0, 0}, {0, 1, 0}, hx, hy, hz, ch, m); }
  /** a standing body with rounded corners: rings of (height, how far drawn in), round a rectangle hx x hz with corners of radius r. Closed on top (and below, if asked) */
  void cabinet(P3 o, double hx, double hz, double r, const std::vector<std::pair<double, double>>& all, Mat m, bool top = true, int arc = 4) {
    const auto rings = near() ? all : some(all, 4); if (!near()) arc = 1; struct E { double x, z, nx, nz; }; std::vector<E> e; const double sx[4] = {1, -1, -1, 1}, sz[4] = {1, 1, -1, -1};
    for (int q = 0; q < 4; q++) for (int k = 0; k <= arc; k++) { const double a = M_PI / 2 * (q + (double)k / arc); e.push_back({sx[q], sz[q], std::cos(a), std::sin(a)}); }
    const int n = (int)e.size(); const auto pt = [&](const E& q, double y, double in) { const double c = std::max(r - in, .003); return o + P3{q.x * (hx - in - c) + q.nx * c, y, q.z * (hz - in - c) + q.nz * c}; };
    for (size_t j = 0; j + 1 < rings.size(); j++) { const double dy = rings[j + 1].first - rings[j].first, di = rings[j + 1].second - rings[j].second, l = std::max(1e-6, std::hypot(dy, di)); const uint32_t b = (uint32_t)v.size(); for (int s = 0; s <= n; s++) { const E& q = e[(size_t)(s % n)]; const P3 nn{q.nx * dy / l, di / l, q.nz * dy / l}; put(pt(q, rings[j].first, rings[j].second), nn, m); put(pt(q, rings[j + 1].first, rings[j + 1].second), nn, m); } for (int s = 0; s < n; s++) { const uint32_t a = b + (uint32_t)s * 2; i.insert(i.end(), {a, a + 2, a + 1, a + 1, a + 2, a + 3}); } }
    if (top) { const uint32_t b = (uint32_t)v.size(); const auto& t = rings.back(); put(o + P3{0, t.first, 0}, {0, 1, 0}, m); for (int s = 0; s <= n; s++) put(pt(e[(size_t)(s % n)], t.first, t.second), {0, 1, 0}, m); for (int s = 0; s < n; s++) i.insert(i.end(), {b, b + 1 + (uint32_t)s, b + 2 + (uint32_t)s}); }
  }
  /** an outline in the z y plane (round about it, any sense), from x0 to x1: rounded where neighbouring edges turn less than 40 degrees. Its flanks are fans about `heart` */
  void slice(const Path& ring, double x0, double x1, P3 heart, Mat m, Mat flank, bool closed = true) {
    const int n = (int)ring.size(); const auto en = [&](int k) { const P3 a = ring[(size_t)((k + n) % n)], b = ring[(size_t)((k + 1 + n) % n)]; P3 q = unit(P3{0, b.z - a.z, a.y - b.y}); const P3 mid = (a + b) * .5 - heart; return dot(q, mid) < 0 ? q * -1 : q; };
    for (int k = 0; k < n; k++) { const P3 a = ring[(size_t)k], b = ring[(size_t)((k + 1) % n)], q = en(k), p = en(k - 1), t = en(k + 1), na = dot(p, q) > .76 ? unit(p + q) : q, nb = dot(t, q) > .76 ? unit(t + q) : q; const uint32_t o = (uint32_t)v.size(); put({x0, a.y, a.z}, na, m); put({x0, b.y, b.z}, nb, m); put({x1, b.y, b.z}, nb, m); put({x1, a.y, a.z}, na, m); i.insert(i.end(), {o, o + 1, o + 2, o, o + 2, o + 3}); }
    if (closed) for (double s : {-1.0, 1.0}) { const double x = s < 0 ? std::min(x0, x1) : std::max(x0, x1); const uint32_t o = (uint32_t)v.size(); put({x, heart.y, heart.z}, {s, 0, 0}, flank); for (auto& q : ring) put({x, q.y, q.z}, {s, 0, 0}, flank); for (int k = 0; k < n; k++) i.insert(i.end(), {o, o + 1 + (uint32_t)k, o + 1 + (uint32_t)((k + 1) % n)}); }
  }
  /** everything from vertex k0 on turned about y */
  void turn(size_t k0, double yaw) { const float c = (float)std::cos(yaw), s = (float)std::sin(yaw); for (size_t k = k0; k < v.size(); k++) for (float* p : {v[k].p, v[k].n}) { const float x = p[0], z = p[2]; p[0] = x * c + z * s; p[2] = -x * s + z * c; } }
  void move(size_t k0, P3 d) { for (size_t k = k0; k < v.size(); k++) { v[k].p[0] += (float)d.x; v[k].p[1] += (float)d.y; v[k].p[2] += (float)d.z; } }
  /** turned about the upright through o; far off fewer sides */
  void turned(P3 o, const std::vector<std::pair<double, double>>& prof, int seg, Mat m, bool hard = false) { lathe(o, {0, 1, 0}, prof, near() ? seg : std::max(6, seg), m, hard); }
};

// ---- the green chairs of the Tuileries and the Luxembourg: one bent tube a side is the back's post, the seat's rail and the front leg; flat slats that roll over the front edge -------------------
TUNE(double, CHAIR_TUBE, .0115); TUNE(double, CHAIR_SLAT, .036); TUNE(double, CHAIR_SLAT_T, .004); TUNE(double, CHAIR_BOW, .035);       // m: the tubes' radius; a slat's width and thickness; how far the back is hollowed
struct ChairShape { double hx, seat, front, rear, topY, topZ, footF, footR, arm; };   // half width; the seat's height, front and rear edge; the back's top; the feet; the arms' height (0: none)
constexpr ChairShape SENAT{.215, .45, .21, -.20, .87, -.31, .225, -.29, 0}, SENAT_ARMS{.245, .45, .21, -.20, .86, -.32, .235, -.30, .665}, SENAT_LOW{.255, .305, .27, -.25, .86, -.66, .285, -.52, .50};
inline void parkChair(Piece& m, const ChairShape& c) {
  const Mat g = m.look(TINT), feet = m.look(PLASTIC, .03, .03, .03); const double r = CHAIR_TUBE, X = c.hx; const bool low = c.seat < .4; const double dz = c.topZ - c.rear, dy = c.topY - c.seat;
  for (double s : {-1.0, 1.0}) {
    if (!m.near()) m.tube({{s * X, c.topY, c.topZ}, {s * X, c.seat + .01, c.rear + .01}, {s * X, c.seat - .022, c.front - .05}, {s * X, c.seat - .06, c.front}, {s * X, 0, c.footF}}, r, g); else m.tube({{s * X, c.topY, c.topZ}, {s * X, c.seat + dy * .45, c.rear + dz * .42}, {s * X, c.seat + .045, c.rear + dz * .03}, {s * X, c.seat - .012, c.rear + .055}, {s * X, c.seat - .022, c.front - .09}, {s * X, c.seat - .045, c.front - .02}, {s * X, c.seat * .5, c.front + (c.footF - c.front) * .6}, {s * X, 0, c.footF}}, r, g, c.arm > 0 ? 7 : 8, c.arm > 0 ? 3 : 4);
    m.tube({{s * X, c.seat - .018, low ? -.02 : .03}, {s * X, c.seat * .5, (c.footR + .02) * .52}, {s * X, 0, c.footR}}, r, g, 8, 3);
    if (m.near()) for (double z : {c.footF, c.footR}) m.lathe({s * X, 0, z}, {0, 1, 0}, {{0, 0}, {0, r * 1.35}, {.02, r * 1.3}, {.024, r}}, 8, feet, true);
    if (c.arm > 0) {   // a flat arm, a little hollow, from the back's post to the front leg
      const double az = c.rear + dz * (c.arm - c.seat) / dy; m.bar({{s * (X + .004), c.arm + .012, az}, {s * (X + .012), c.arm + .004, az * .5 + .06}, {s * (X + .008), c.arm + .010, c.front - .05}, {s * X, c.arm - .02, c.front + .012}, {s * X, c.arm - .10, c.front + .022}, {s * X, c.seat - .10, c.front + .012}}, {1, 0, 0}, .042, .007, g, 3);
    }
  }
  const auto across = [&](double y, double z, double bow, double rr) { m.tube({{-X, y, z}, {-X * .5, y, z - bow * .75}, {0, y, z - bow}, {X * .5, y, z - bow * .75}, {X, y, z}}, rr, g, 8, 2); };
  across(c.topY, c.topZ, CHAIR_BOW, r); const double lowY = c.seat + .085, lowZ = c.rear + dz * .10; across(lowY, lowZ, CHAIR_BOW, r * .8);
  m.tube({{-X, c.seat - .03, c.front - .045}, {X, c.seat - .03, c.front - .045}}, r * .8, g, 6); m.tube({{-X, c.seat - .02, c.rear + .05}, {X, c.seat - .02, c.rear + .05}}, r * .8, g, 6); m.tube({{-X, c.seat * .38, c.footR * .72}, {X, c.seat * .38, c.footR * .72}}, r * .7, g, 6);
  const int n = low ? 9 : 8; for (int k = 0; k < n; k++) {   // the seat, front to back; the back, bottom to top
    const double u = (k + .5) / n * 2 - 1, x = u * (X - .012), hollow = (1 - u * u);
    m.bar({{x, c.seat + .002, c.rear + .035}, {x, c.seat - .004 - hollow * .010, c.rear + .16}, {x, c.seat - .002 - hollow * .010, c.front - .13}, {x, c.seat + .004 - hollow * .004, c.front - .045}, {x, c.seat - .010, c.front - .002}, {x, c.seat - .035, c.front + .006}}, {1, 0, 0}, CHAIR_SLAT * (X / .215), CHAIR_SLAT_T, g, low ? 1 : 2);
    const double b = CHAIR_BOW * hollow, t1 = (lowY - c.seat) / dy; const auto on = [&](double t) { const double bulge = std::sin(M_PI * t) * .012; return P3{x, c.seat + dy * t, c.rear + dz * (t < .45 ? t * .933 : .42 + (t - .45) * 1.0545) - b + bulge + .006}; };
    m.bar({on(t1), on(t1 + (1 - t1) * .35), on(t1 + (1 - t1) * .7), on(.995)}, {1, 0, 0}, CHAIR_SLAT * (X / .215), CHAIR_SLAT_T, g, 2);
  }
}

// ---- benches ---------------------------------------------------------------------------------------------------------------------------------------------------
/** the Paris double bench: two seats of slats back to back on cast iron, one broad board and a rail for a back between them. The seat ahead is where the TS's is: top .470, front .245, back -.165 */
inline void boulevardBench(Piece& m) {
  const Mat iron = m.look(IRON, .075, .10, .085), arms = m.look(IRON, .17, .25, .20); const double L = .98, mid = -.222; const P3 X{1, 0, 0};
  const Mat w[3] = {m.look(BOARD, .13, .27, .19), m.look(BOARD, .12, .25, .18), m.look(BOARD, .14, .285, .20)};
  for (double s : {1.0, -1.0}) { const double at[4] = {.425, .330, .235, .150}; for (int k = 0; k < 4; k++) m.block({0, .458 - (k == 3 ? .004 : k == 0 ? .003 : 0), mid + s * at[k]}, X, {0, 1, 0}, L, .0125, k == 3 ? .030 : .041, .005, w[k % 3]); }
  m.block({0, .845, mid}, X, {0, 1, 0}, L, .085, .016, .007, w[0]); m.block({0, .650, mid}, X, {0, 1, 0}, L, .040, .014, .006, w[1]);
  for (double x : {-.80, .80}) {
    for (double s : {1.0, -1.0}) {
      const auto P = [&](double z, double y) { return P3{x, y, mid + s * z}; };
      m.bar({P(.02, .30), P(.13, .30), P(.235, .235), P(.275, .12), P(.335, .035), P(.43, .012)}, X, .046, .032, iron, 2);        // the leg, an S
      m.bar({P(.0, .432), P(.18, .436), P(.36, .432), P(.455, .438), P(.475, .455)}, X, .046, .024, iron, 1);                       // the seat's bearer
      if (m.near()) { std::vector<P3> scroll; for (int k = 0; k <= 11; k++) { const double t = k / 11.0, a = -2.0 + t * 7.4, r = .062 * (1 - .78 * t); scroll.push_back(P(.31 + std::cos(a) * r, .345 + std::sin(a) * r)); } m.bar(scroll, X, .030, .014, iron, 1); m.bar({P(.235, .235), P(.262, .30), P(.29, .287)}, X, .030, .014, iron, 1);
        m.lathe(P(.43, .0), {0, 1, 0}, {{0, 0}, {0, .038}, {.012, .036}, {.018, .018}}, 10, iron, true); for (double z : {.425, .330, .235}) m.lathe(P(z, .4695), {0, 1, 0}, {{0, .008}, {.003, .006}, {.004, 0}}, 8, iron, true); }
    }
    if (m.near()) for (double s : {-1.0, 1.0}) {   // the city's arms on a boss: a shield with its ship under a crown of towers
      const P3 o{x + s * .024, .372, mid}; m.lathe(o, {s, 0, 0}, {{-.006, .070}, {.004, .070}, {.008, .064}, {.005, 0}}, 10, iron); const auto q = [&](double z, double y, double l) { return o + P3{s * l, y, z}; }; const P3 N{s, 0, 0};
      m.face(q(-.030, -.008, .010), q(.030, -.008, .010), q(.030, .026, .010), q(-.030, .026, .010), N, arms); m.face(q(-.030, -.008, .010), q(0, -.044, .010), q(0, -.044, .010), q(.030, -.008, .010), N, arms); m.face(q(-.020, -.012, .012), q(.020, -.012, .012), q(.026, -.002, .012), q(-.026, -.002, .012), N, iron); m.face(q(-.002, -.002, .012), q(.016, .002, .012), q(.002, .022, .012), q(-.002, .022, .012), N, iron); for (int k = -1; k < 2; k++) m.face(q(k * .020 - .007, .030, .010), q(k * .020 + .007, .030, .010), q(k * .020 + .007, .042 + (k ? 0 : .006), .010), q(k * .020 - .007, .042 + (k ? 0 : .006), .010), N, arms); }
    m.block({x, .515, mid}, .024, .215, .020, .006, iron); m.block({x, .86, mid}, .022, .13, .021, .005, iron); if (m.near()) m.turned({x, .985, mid}, {{0, .020}, {.008, .026}, {.02, .014}, {.034, .022}, {.052, .018}, {.064, 0}}, 10, iron);
  }
  m.tube({{-.80, .30, mid}, {.80, .30, mid}}, .010, iron, 6);
}
/** San Francisco's sidewalk bench: one curve of hardwood slats from the knees to the shoulders on three cast frames. Seat .450, front .25, back -.215 */
inline void downtownBench(Piece& m) {
  const Mat iron = m.look(IRON, .05, .055, .06); const Mat w[5] = {m.look(WOOD, .44, .31, .19), m.look(WOOD, .40, .28, .17), m.look(WOOD, .47, .34, .21), m.look(WOOD, .42, .30, .185), m.look(WOOD, .45, .31, .18)};
  const Piece::Path k = {{0, .425, .262}, {0, .443, .235}, {0, .434, .12}, {0, .422, -.02}, {0, .428, -.13}, {0, .458, -.20}, {0, .52, -.245}, {0, .60, -.272}, {0, .69, -.292}, {0, .78, -.308}, {0, .87, -.322}}, c = moto::Mesh::curve(k, 6); std::vector<double> at{0}; for (size_t j = 1; j < c.size(); j++) { const P3 d = c[j] - c[j - 1]; at.push_back(at.back() + std::sqrt(moto::dot(d, d))); }
  const auto on = [&](double s, P3& d) { size_t j = 1; while (j + 1 < c.size() && at[j] < s) j++; const double u = (s - at[j - 1]) / (at[j] - at[j - 1]); d = moto::unit(c[j] - c[j - 1]); return c[j - 1] + (c[j] - c[j - 1]) * u; };
  const int n = m.near() ? 14 : 11; const double pitch = at.back() / n; for (int s = 0; s < n; s++) { P3 d; const P3 p = on((s + .5) * pitch, d), up = moto::unit(moto::cross(d, {1, 0, 0})) * -1; const P3 q = up.y + up.z * .3 < 0 ? up * -1 : up; m.block(p + q * .008, {1, 0, 0}, q, .915, .0135, pitch / 2 - .006, .005, w[s % 5]); }
  Piece::Path f; for (size_t j = 0; j < k.size(); j++) { P3 d = moto::unit(k[std::min(j + 1, k.size() - 1)] - k[j ? j - 1 : 0]); P3 up = moto::cross(d, {1, 0, 0}); if (up.y + up.z * .3 < 0) up = up * -1; f.push_back(k[j] - up * .024); }
  for (double x : {-.8, 0.0, .8}) { const auto P = [&](double z, double y) { return P3{x, y, z}; }; Piece::Path g = f; for (auto& q : g) q.x = x; const double t = x ? .046 : .036; if (m.near()) m.bar(g, {1, 0, 0}, t, .030, iron, 3);
    m.bar({P(.215, .405), P(.262, .31), P(.232, .17), P(.262, .07), P(.325, .014)}, {1, 0, 0}, t, .034, iron, 4); m.bar({P(-.105, .400), P(-.150, .28), P(-.215, .17), P(-.245, .07), P(-.335, .014)}, {1, 0, 0}, t, .034, iron, 4); m.bar({P(.246, .22), P(.06, .275), P(-.182, .22)}, {1, 0, 0}, t * .7, .018, iron, 5);
    if (x) m.bar({P(-.282, .64), P(-.14, .668), P(.06, .660), P(.20, .640), P(.262, .600), P(.262, .555), P(.225, .545), P(.216, .580), P(.238, .592)}, {1, 0, 0}, .052, .020, iron, 4), m.bar({P(.255, .55), P(.238, .50), P(.244, .425)}, {1, 0, 0}, .034, .022, iron, 3);
    if (m.near()) for (double z : {.325, -.335}) m.lathe(P(z, 0), {0, 1, 0}, {{0, 0}, {0, .040}, {.010, .038}, {.018, .016}}, 10, iron, true); }
}
/** five planks on two cast concrete feet: the top .460 */
inline void plankBench(Piece& m) {
  const Mat c = m.look(STONE, .60, .59, .56), st = m.look(STEEL, .35, .36, .37); const double tone[5][3] = {{.55, .38, .22}, {.50, .34, .20}, {.58, .41, .25}, {.52, .36, .21}, {.56, .39, .23}};
  for (int k = 0; k < 5; k++) { const Mat w = m.look(WOOD, tone[k][0], tone[k][1], tone[k][2]); m.block({0, .4375, -.2 + k * .1}, {1, 0, 0}, {0, 1, 0}, 1.0, .0225, .043, .006, w); if (m.near()) for (double x : {-.72, .72}) for (double d : {-.07, .07}) m.lathe({x + d, .4598, -.2 + k * .1}, {0, 1, 0}, {{0, .009}, {.002, .008}, {.0025, 0}}, 8, st, true); }
  for (double x : {-.72, .72}) { m.cabinet({x, 0, 0}, .13, .235, .035, {{0, .012}, {.015, 0}, {.10, .004}, {.30, .030}, {.36, .020}, {.405, 0}, {.415, .006}}, c, true, 3); }
}
/** flat steel slats on bent tube frames: the top .452 */
inline void steelBench(Piece& m, bool back) {
  const Mat a = m.look(PAINTED, .34, .36, .37), f = m.look(PAINTED, .20, .215, .225), rub = m.look(PLASTIC, .03, .03, .03); const P3 X{1, 0, 0};
  for (int k = 0; k < 7; k++) { const double z = -.2 + k * .065, dip = -.006 * std::sin(M_PI * k / 6.); m.bar({{-.95, .446 + dip, z}, {.95, .446 + dip, z}}, {0, 0, 1}, .050, .010, a, 1); }
  if (back) for (int k = 0; k < 4; k++) m.bar({{-.95, .56 + k * .1, -.255 - k * .03}, {.95, .56 + k * .1, -.255 - k * .03}}, {0, .957, -.29}, .062, .008, a, 1);
  for (double x : {-.78, .78}) { m.tube({{x, 0, .245}, {x, .20, .232}, {x, .385, .222}, {x, .425, .185}, {x, .427, 0}, {x, .427, -.15}, {x, .40, -.205}, {x, .2, -.222}, {x, 0, -.235}}, .017, f, 8, 4); if (back) m.tube({{x, .415, -.17}, {x, .47, -.222}, {x, .68, -.285}, {x, .90, -.350}}, .015, f, 8, 4); if (m.near()) for (double z : {.245, -.235}) m.lathe({x, 0, z}, {0, 1, 0}, {{0, 0}, {0, .034}, {.007, .034}, {.010, .018}}, 10, rub, true); }
  m.tube({{-.78, .405, 0}, {.78, .405, 0}}, .013, f, 6);
}
/** four granite slabs on turned-in blocks: the top .475 */
inline void stoneBench(Piece& m) {
  const Mat leg = m.look(STONE, .44, .44, .43); const double t[4] = {.50, .47, .52, .48}; for (int k = 0; k < 4; k++) { const Mat s = m.look(STONE, t[k], t[k] * .995, t[k] * .97); m.block({-1.65 + k * 1.1, .4, 0}, {1, 0, 0}, {0, 1, 0}, .5465, .075, .22, .014, s); }
  for (double x : {-1.9, -.65, .65, 1.9}) m.cabinet({x, 0, 0}, .13, .15, .012, {{0, 0}, {.05, 0}, {.065, .018}, {.25, .030}, {.285, .010}, {.33, .004}}, leg, false, 2);
}

// ---- the café: bentwood and woven cane, marble on cast iron --------------------------------------------------------------------------------------------------------
/** the bistro chair: seat .51, as terraces.hpp SEAT_Y + .02; TINT its weave, TINT2 the pattern in it */
inline void bistroChair(Piece& m) {
  const Mat cane = m.look(WOOD, .50, .31, .14), weave = m.look(CANE), rim = m.look(TINT2); const double y = .505;
  for (double s : {-1.0, 1.0}) { m.tube({{s * .175, 0, .195}, {s * .172, .25, .182}, {s * .165, y - .012, .165}}, .0125, cane, 7, 2); m.tube({{s * .175, 0, -.235}, {s * .170, .25, -.200}, {s * .168, y, -.180}, {s * .172, .70, -.205}, {s * .150, .84, -.232}, {s * .085, .895, -.243}, {0, .905, -.246}}, .0125, cane, 7, 3); m.tube({{s * .172, .20, .185}, {s * .172, .20, -.205}}, .008, cane, 6); m.tube({{s * .165, .33, .180}, {s * .10, .455, .172}, {0, .478, .172}}, .007, cane, 6, 3); }
  m.tube({{-.172, .27, .182}, {.172, .27, .182}}, .008, cane, 6); m.tube({{-.170, .27, -.200}, {.170, .27, -.200}}, .008, cane, 6);
  m.cabinet({0, 0, -.008}, .200, .195, .085, {{y - .022, .012}, {y - .010, 0}, {y + .002, .002}, {y + .006, .014}}, rim, false, 5); { const int n = m.near() ? 8 : 2; std::vector<P3> g; for (int r = 0; r <= n; r++) for (int c = 0; c <= n; c++) { const double u = 2. * c / n - 1, w = 2. * r / n - 1, k = 1 - .20 * u * u * w * w; g.push_back({u * .190 * k, y + .006 - .010 * (1 - u * u) * (1 - w * w), -.008 + w * .185 * k}); } m.sheet(g, n + 1, n + 1, false, weave); }
  { const int R = m.near() ? 7 : 1, C = m.near() ? 8 : 2; std::vector<P3> g; for (int r = 0; r <= R; r++) for (int c = 0; c <= C; c++) { const double t = (double)r / R, u = 2. * c / C - 1, h = .605 + t * (.292 - .055 * std::pow(std::fabs(u), 3.)); g.push_back({u * (.166 - .010 * t), h, -.193 - (h - .60) * .165 - .018 * (1 - u * u)}); } m.sheet(g, R + 1, C + 1, false, weave); }
  m.tube({{-.170, .600, -.192}, {0, .600, -.212}, {.170, .600, -.192}}, .008, cane, 6, 3);
}
inline void bistroTable(Piece& m) {
  const Mat iron = m.look(IRON, .05, .05, .055), top = m.look(TINT), rim = m.look(STEEL, .62, .55, .38);
  m.turned({0, 0, 0}, {{.710, .0}, {.710, .285}, {.714, .296}}, m.near() ? 28 : 20, iron); m.turned({0, 0, 0}, {{.712, .298}, {.716, .301}, {.732, .301}, {.7345, .297}}, m.near() ? 28 : 20, rim); m.turned({0, 0, 0}, {{.735, .298}, {.7352, 0}}, m.near() ? 28 : 20, top, true);
  m.turned({0, 0, 0}, {{.07, .045}, {.10, .040}, {.125, .024}, {.16, .030}, {.18, .021}, {.40, .018}, {.60, .021}, {.635, .032}, {.66, .024}, {.70, .060}, {.712, .11}}, 12, iron); for (int k = 0; k < 4; k++) { const double a = M_PI / 4 + k * M_PI / 2, c = std::cos(a), s = std::sin(a); m.bar({{c * .02, .105, s * .02}, {c * .10, .098, s * .10}, {c * .18, .050, s * .18}, {c * .235, .014, s * .235}, {c * .262, .008, s * .262}}, {-s, 0, c}, .036, .018, iron, 3); }
}
/** San Francisco's pavement tables: a stacking chair of steel tube, seat and back pressed sheet (seat .47) */
inline void metalChair(Piece& m) {
  const Mat f = m.look(PAINTED, .15, .15, .16), s = m.look(PAINTED, .20, .205, .215); for (double x : {-.18, .18}) { m.tube({{x, 0, .20}, {x, .25, .19}, {x, .435, .180}, {x, .455, .14}, {x, .455, -.12}, {x, .50, -.178}, {x, .75, -.205}, {x * .94, .92, -.230}, {x * .55, .955, -.238}, {0, .960, -.240}}, .0105, f, 7, 3); m.tube({{x, .452, -.05}, {x, .22, -.15}, {x, 0, -.225}}, .0105, f, 7, 3); }
  for (int k = 0; k < 8; k++) { const double x = -.154 + k * .044; m.bar({{x, .458, -.165}, {x, .463, -.05}, {x, .463, .10}, {x, .465, .17}, {x, .445, .198}}, {1, 0, 0}, .034, .004, s, 2); } for (double y : {.62, .72, .82}) m.bar({{-.176, y, -.188 - (y - .62) * .12}, {0, y, -.212 - (y - .62) * .12}, {.176, y, -.188 - (y - .62) * .12}}, {0, 1, 0}, .055, .004, s, 4);
}

/** what stands before a guest at a cafe table, he sits toward -z: 0 coffee, 1 a glass of wine, 2 a beer, 3 a salad, 4 a steak with chips; the plates with fork, knife, napkin and a glass of water or wine */
inline void dish(Piece& m, int what) {
  const double y = .7355; const int s = m.near() ? 24 : 8; const Mat china = m.look(PAINTED, .86, .85, .82), steel = m.look(STEEL, .62, .62, .61), glass = m.look(CLEAR, .80, .84, .84), wine = m.look(PAINTED, .16, .012, .022), water = m.look(CLEAR, .70, .78, .80), beer = m.look(PAINTED, .62, .30, .035), foam = m.look(PAINTED, .86, .82, .72), coffee = m.look(PAINTED, .055, .026, .012);
  const auto stem = [&](double x, double z) { m.turned({x, y, z}, {{0, .031}, {.002, .031}, {.006, .005}, {.075, .0035}, {.082, .010}, {.100, .030}, {.125, .036}, {.150, .033}, {.172, .029}}, s, glass); m.turned({x, y, z}, {{.084, .009}, {.100, .028}, {.120, .0335}, {.1205, 0}}, s, wine); };
  if (what == 0) { m.turned({0, y, 0}, {{0, .035}, {.003, .045}, {.010, .070}, {.012, .071}, {.0125, .069}, {.006, .042}, {.006, 0}}, s, china); m.turned({0, y + .006, 0}, {{0, .022}, {.004, .024}, {.020, .034}, {.045, .040}, {.058, .041}, {.0585, .039}, {.048, .037}}, s, china); m.turned({0, y + .006, 0}, {{.048, .0375}, {.0482, 0}}, s, coffee);
    if (m.near()) { m.tube({{.038, y + .052, 0}, {.056, y + .050, 0}, {.058, y + .034, 0}, {.036, y + .026, 0}}, .0035, china, 7, 4); m.bar({{-.055, y + .014, -.035}, {-.050, y + .014, .01}, {-.046, y + .015, .045}}, {1, 0, 0}, .007, .0015, steel, 3); m.block({.045, y + .016, -.030}, .013, .004, .009, .002, china); } }
  else if (what == 1) stem(0, 0);
  else if (what == 2) { m.turned({0, y, 0}, {{0, .030}, {.003, .031}, {.020, .030}, {.090, .036}, {.150, .038}, {.151, .0365}}, s, glass); m.turned({0, y, 0}, {{.008, .028}, {.020, .0285}, {.090, .0345}, {.125, .0358}}, s, beer); m.turned({0, y, 0}, {{.125, .0358}, {.143, .0363}, {.147, .025}, {.148, 0}}, s, foam); m.turned({0, y, 0}, {{0, .045}, {.0015, .045}, {.0016, 0}}, s, china); }
  else {
    m.turned({0, y, 0}, {{0, .060}, {.004, .075}, {.015, .118}, {.017, .121}, {.0175, .118}, {.009, .080}, {.006, .070}, {.006, 0}}, m.near() ? 32 : 10, china); uint32_t seed = what == 3 ? 0x51ed270bu : 0x2c1b3c6du; const auto d = [&] { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed / 4294967296.0; }; for (int k = 0; k < 6; k++) d();
    if (what == 3) { const Mat g[3] = {m.look(LEAF, .16, .30, .06), m.look(LEAF, .26, .40, .10), m.look(LEAF, .10, .20, .04)}, red = m.look(PAINTED, .55, .045, .02), egg = m.look(PAINTED, .84, .80, .68); const int n = m.near() ? 34 : 6;
      for (int k = 0; k < n; k++) { const double a = d() * 6.283, r = std::sqrt(d()) * .062, h = y + .012 + (1 - r / .062) * .026 + d() * .008, b = d() * 6.283, w = m.near() ? .016 + d() * .012 : .034; const P3 c{std::cos(a) * r, h, std::sin(a) * r}, u{std::cos(b) * w, (d() - .4) * .012, std::sin(b) * w}, v{-std::sin(b) * w * .7, (d() - .4) * .012, std::cos(b) * w * .7}; m.face(c - u - v, c + u - v, c + u + v, c - u + v, {(d() - .5) * .7, .85, (d() - .5) * .7}, g[k % 3]); }
      if (m.near()) for (int k = 0; k < 5; k++) { const double a = k * 1.257 + .4, r = .048; m.turned({std::cos(a) * r, y + .014, std::sin(a) * r}, {{0, .008}, {.007, .0125}, {.016, .010}, {.021, 0}}, 10, k % 2 ? egg : red); } }
    else { const Mat meat = m.look(PAINTED, .13, .052, .024), chip = m.look(PAINTED, .74, .46, .13), sauce = m.look(PAINTED, .10, .035, .012); m.block({-.030, y + .016, .012}, {.92, 0, .39}, {0, 1, 0}, .048, .009, .030, .008, meat); m.turned({-.020, y + .0066, -.025}, {{0, .040}, {.0008, .036}, {.001, 0}}, 14, sauce);
      const int n = m.near() ? 26 : 5; for (int k = 0; k < n; k++) { const double a = d() * 6.283, h = y + .012 + d() * .020; const P3 c{.042 + (d() - .5) * .050, h, (d() - .5) * .085}; m.block(c, {std::cos(a), (d() - .5) * .5, std::sin(a)}, {0, 1, 0}, m.near() ? .024 : .036, .0035, .0035, 0, chip); } }
    if (m.near()) { const Mat paper = m.look(PAINTED, .80, .79, .76); m.block({-.150, y + .002, 0}, .022, .0018, .062, .001, paper); m.bar({{-.150, y + .0055, -.085}, {-.150, y + .008, .02}, {-.150, y + .007, .045}}, {1, 0, 0}, .008, .0018, steel, 3); for (int k = -1; k < 3; k++) m.bar({{-.1535 + k * .004 - .0015, y + .007, .044}, {-.1535 + k * .004 - .0015, y + .010, .080}}, {1, 0, 0}, .0018, .0014, steel, 2);
      m.bar({{.145, y + .003, -.085}, {.145, y + .004, .005}}, {1, 0, 0}, .009, .004, steel, 2); m.bar({{.145, y + .003, .005}, {.146, y + .003, .060}, {.142, y + .003, .098}}, {1, 0, 0}, .014, .0012, steel, 3); }
    if (what == 4) stem(.105, .125); else { m.turned({.105, y, .125}, {{0, .026}, {.003, .027}, {.095, .034}, {.096, .0325}}, s, glass); m.turned({.105, y, .125}, {{.004, .025}, {.070, .031}, {.0702, 0}}, s, water); }
  }
}

// ---- planters --------------------------------------------------------------------------------------------------------------------------------------------------
struct Dice { uint32_t h; double operator()() { h ^= h << 13; h ^= h >> 17; h ^= h << 5; return h / 4294967296.0; } };
/** a bush of single leaves on a round body; petals: the share of them that are flowers */
inline void bush(Piece& m, Dice& d, P3 c, double r, double h, int leaves, Mat body, Mat leaf, Mat petal, double petals) {
  const int R = m.near() ? 6 : 3, C = m.near() ? 10 : 5; std::vector<P3> g; for (int k = 0; k <= R; k++) for (int s = 0; s < C; s++) { const double t = M_PI * (.12 + .88 * k / R), a = 2 * M_PI * s / C, q = (m.near() ? .74 : 1.0) * (1 + .14 * std::sin(a * 3 + c.z * 9 + k)); g.push_back(c + P3{std::sin(t) * std::cos(a) * r * q, h * (.5 - .5 * std::cos(t)) * q, std::sin(t) * std::sin(a) * r * q}); } m.sheet(g, R + 1, C, true, body); if (!m.near()) leaves = 0;
  for (int k = 0; k < leaves; k++) { const double a = d() * 2 * M_PI, u = d() * 1.75 - .75, s = std::sqrt(std::max(0., 1 - u * u)); const double in = .70 + .30 * std::sqrt(d()); const P3 n{s * std::cos(a), u, s * std::sin(a)}, p = c + P3{n.x * r * in, h * (.5 + .5 * u * in), n.z * r * in}; const bool f = d() < petals; const double l = f ? .030 + d() * .015 : .045 + d() * .035, w = f ? l * .9 : l * .52;
    P3 along = moto::unit(P3{n.x * .7 + (d() - .5) * 1.1, .35 + d() * .6, n.z * .7 + (d() - .5) * 1.1}), sd = moto::unit(moto::cross(along, n + P3{0, .02, .01})), nn = moto::unit(n + P3{0, .5, 0}); const Mat q = f ? petal : leaf; m.face(p, p + along * (l * .5) + sd * (w / 2), p + along * l, p + along * (l * .5) - sd * (w / 2), nn, q); }
}
/** the jardinière of the Paris pavements, 1.24 x .52 m and .62 high; TINT its body, TINT2 its rim */
inline void planter(Piece& m, int look) {
  const Mat body = m.look(TINT), rim = m.look(TINT2), soil = m.look(SOIL, .13, .09, .06); Dice d{0x9e37u + (uint32_t)look * 7919u};
  m.cabinet({0, 0, 0}, .255, .615, .030, {{.03, .012}, {.05, 0}, {.08, 0}, {.09, .010}, {.545, .010}, {.555, 0}, {.575, 0}}, body, false, 3); m.cabinet({0, 0, 0}, .282, .642, .040, {{.572, .022}, {.580, 0}, {.606, 0}, {.620, .012}}, rim, false, 3); m.cabinet({0, 0, 0}, .27, .63, .034, {{.620, 0}, {.618, .045}, {.585, .050}}, rim, false, 3); m.block({0, .585, 0}, .225, .004, .585, 0, soil);
  if (m.near()) { for (double s : {-1.0, 1.0}) { for (int k = 0; k < 3; k++) { const double z = -.39 + k * .39; for (double e : {-.155, .155}) m.block({s * .249, .32, z + e}, .009, .19, .012, .004, body); for (double y : {.14, .50}) m.block({s * .249, y, z}, .009, .012, .167, .004, body); m.lathe({s * .245, .32, z}, {s, 0, 0}, {{0, .045}, {.010, .042}, {.012, .028}, {.018, .018}, {.020, 0}}, 14, body); } m.block({0, .32, s * .609}, .17, .16, .006, .004, body); } }
  for (double x : {-.19, .19}) for (double z : {-.53, .53}) m.block({x, .018, z}, .035, .018, .035, 0, rim);
  const double G[4][3] = {{.20, .36, .17}, {.26, .42, .20}, {.36, .43, .27}, {.16, .30, .16}}, F[4][3] = {{.85, .16, .16}, {.93, .90, .88}, {.60, .36, .72}, {.95, .55, .62}}; const double* f = F[look % 4]; const Mat pt = m.look(PETAL, f[0], f[1], f[2]);
  for (int k = 0; k < 3; k++) { const double* g = G[(look + k * (1 + look)) % 4]; const Mat in = m.look(LEAF, g[0] * .55, g[1] * .55, g[2] * .55), lf = m.look(LEAF, g[0], g[1], g[2]); const double r = .20 + .05 * d(), h = .34 + .14 * d(); bush(m, d, {(d() - .5) * .05, .57, -.41 + k * .41}, r, h, 550, in, lf, pt, look == 3 && k == 1 ? 0 : .10 + .25 * d()); }
}
/** San Francisco's flower box of redwood boards, 1.2 x .6 m */
inline void flowerBox(Piece& m, int look) {
  Dice d{0x51edu + (uint32_t)look * 104729u}; const Mat soil = m.look(SOIL, .12, .085, .06), post = m.look(WOOD, .30, .19, .11); const int n = m.near() ? 4 : 1; for (int k = 0; k < n; k++) { const double y = n > 1 ? .08 + k * .135 : .285, tall = n > 1 ? .062 : .265; const Mat w = m.look(WOOD, .42 + .04 * d(), .27 + .03 * d(), .16 + .02 * d()); for (double s : {-1.0, 1.0}) { m.block({0, y + .035, s * .283}, {1, 0, 0}, {0, 1, 0}, .575, tall, .013, .005, w); m.block({s * .578, y + .035, 0}, {0, 0, 1}, {0, 1, 0}, .27, tall, .013, .005, w); } }
  for (double x : {-.572, .572}) for (double z : {-.277, .277}) m.block({x, .30, z}, .032, .30, .032, .006, post); for (double s : {-1.0, 1.0}) { m.block({0, .605, s * .272}, {1, 0, 0}, {0, 1, 0}, .612, .012, .040, .005, post); m.block({s * .572, .606, 0}, {0, 0, 1}, {0, 1, 0}, .235, .011, .040, .005, post); } m.block({0, .56, 0}, .555, .004, .265, 0, soil);
  const double F[4][3] = {{.90, .22, .20}, {.95, .72, .14}, {.78, .36, .74}, {.95, .94, .92}}; for (int k = 0; k < 4; k++) { const double* f = F[(look + k * (look % 2 ? 1 : 2)) % 4]; const Mat pt = m.look(PETAL, f[0], f[1], f[2]), in = m.look(LEAF, .09, .19, .07), lf = m.look(LEAF, .19, .39, .15); bush(m, d, {-.41 + k * .273 + (d() - .5) * .04, .55, (d() - .5) * .08}, .17 + .04 * d(), .22 + .08 * d(), 480, in, lf, pt, .38); }
}

// ---- bins -------------------------------------------------------------------------------------------------------------------------------------------------------
/** a clear sack: hung from a ring at y1, radius r1, to y0; its folds gather upward, the slack hangs over the ring */
inline void sack(Piece& m, double y0, double y1, double r0, double r1, Mat q, double folds) {
  const int C = m.near() ? 36 : 6, R = m.near() ? 12 : 2; std::vector<P3> g; for (int k = 0; k <= R; k++) { const double t = (double)k / R; for (int s = 0; s < C; s++) { const double a = 2 * M_PI * s / C, f = m.near() ? folds * (.35 + .65 * t) * (std::sin(a * 9 + t * 1.3) * .6 + std::sin(a * 5 + 2 + t * 2.1) * .4) : 0, r = (t < .12 ? r0 * std::sqrt(t / .12) : r0 + (r1 - r0) * std::pow((t - .12) / .88, 1.4)) * (1 + f) + (m.near() ? .008 * std::sin(a * 3 + t * 7) : 0) * std::sin(M_PI * t); g.push_back({r * std::cos(a), y0 + (y1 - y0) * t, r * std::sin(a)}); } } m.sheet(g, R + 1, C, true, q);
  if (m.near()) { std::vector<P3> o; for (int k = 0; k <= 5; k++) { const double t = k / 5.; for (int s = 0; s < C; s++) { const double a = 2 * M_PI * s / C, w = std::sin(a * 9) * .6 + std::sin(a * 5 + 2) * .4, r = r1 + .018 * std::sin(M_PI * std::min(1., t * 1.6) * .5) + .010 * t * w, y = y1 + .012 * std::sin(M_PI * t) - (.075 + .025 * std::sin(a * 4)) * t * t; o.push_back({r * std::cos(a), y, r * std::sin(a)}); } } m.sheet(o, 6, C, true, q); }
}
/** the bin of bent wire (the "Bagatelle"), .54 across and .95 high */
inline void cageBin(Piece& m) {
  const Mat st = m.look(STEEL, .62, .63, .62), q = m.look(SACK, .80, .84, .82); const int n = m.near() ? 20 : 8; const auto hoop = [&](double y, double r, double t) { std::vector<P3> p; const int c = m.near() ? 28 : 8; for (int k = 0; k <= c; k++) { const double a = 2 * M_PI * k / c; p.push_back({std::cos(a) * r, y, std::sin(a) * r}); } if (m.near()) m.pipe(p, t, 6, st); else m.bar(p, {0, 1, 0}, t * 2.6, .004, st, 1); };
  for (int k = 0; k < n; k++) { const double a = 2 * M_PI * k / n, c = std::cos(a), s = std::sin(a); const auto P = [&](double r, double y) { return P3{c * r, y, s * r}; }; if (m.near()) m.pipe(moto::Mesh::curve({P(.165, .035), P(.205, .16), P(.262, .40), P(.262, .60), P(.242, .80), P(.262, .92)}, 2), .0042, 5, st); else m.bar({P(.17, .03), P(.265, .45), P(.255, .92)}, {-s, 0, c}, .012, .004, st, 1); }
  hoop(.035, .165, .006); hoop(.42, .266, .005); hoop(.92, .264, .009); if (m.near()) { hoop(.66, .258, .004); m.turned({0, 0, 0}, {{0, .10}, {.012, .10}, {.02, .06}, {.035, .05}}, 14, st, true); } sack(m, .07, .925, .175, .245, q, .06);
}
/** the ring on a post that holds a sack: .45 across, .95 high */
inline void hoopBin(Piece& m) {
  const Mat st = m.look(PAINTED, .20, .28, .24), q = m.look(SACK, .70, .77, .68); m.tube({{0, 0, -.265}, {0, .5, -.265}, {0, .97, -.265}}, .021, st, 10, 1); m.turned({0, .97, -.265}, {{0, .021}, {.012, .017}, {.018, 0}}, 10, st); m.turned({0, 0, -.265}, {{0, .06}, {.01, .058}, {.014, .024}}, 12, st, true);
  std::vector<P3> p; const int c = m.near() ? 32 : 8; for (int k = 0; k <= c; k++) { const double a = 2 * M_PI * k / c; p.push_back({std::cos(a) * .222, .935, std::sin(a) * .222}); } if (m.near()) m.pipe(p, .009, 7, st); else m.bar(p, {0, 1, 0}, .025, .004, st, 1); for (double s : {-1.0, 1.0}) m.tube({{s * .06, .935, -.213}, {s * .015, .90, -.255}}, .007, st, 6); m.block({0, 1.03, -.262}, .11, .055, .006, .004, st); sack(m, .30, .938, .150, .210, q, .07);
}
/** San Francisco's green litter can: ribbed, a domed lid with a mouth on either side; .62 across, 1.21 high */
inline void downtownBin(Piece& m) {
  const Mat g = m.look(STUCK), dk = m.look(PLASTIC, .02, .03, .025), pl = m.look(PAINTED, .80, .82, .78); m.cabinet({0, 0, 0}, .300, .300, .075, {{.0, .025}, {.03, .012}, {.07, .012}, {.08, .024}, {.86, .024}, {.87, .008}, {.955, .008}, {.965, .02}}, g, true, 4);
  if (m.near()) for (int f = 0; f < 4; f++) { const size_t k0 = m.v.size(); for (int k = 0; k < 7; k++) m.block({-.195 + k * .065, .47, .280}, .021, .375, .010, .006, g); m.turn(k0, f * M_PI / 2); }
  m.cabinet({0, 0, 0}, .315, .315, .085, {{.955, .03}, {.965, 0}, {.995, 0}, {1.005, .010}, {1.06, .035}, {1.14, .085}, {1.185, .15}, {1.205, .235}}, g, true, 4); for (double s : {-1.0, 1.0}) { const size_t k0 = m.v.size(); m.block({0, .905, .300}, .175, .048, .006, .004, dk); m.bar({{-.19, .845, .302}, {-.19, .962, .302}}, {0, 0, 1}, .018, .012, g, 1); m.bar({{.19, .845, .302}, {.19, .962, .302}}, {0, 0, 1}, .018, .012, g, 1); m.block({0, .56, .293}, .09, .06, .003, .002, pl); m.turn(k0, s < 0 ? M_PI : 0); }
}

/** San Francisco's bin that presses its litter: a steel box .66 wide, .68 deep and 1.27 high, the drawer's handle and the door toward +z, a solar pane on its sloping lid; TINT */
inline void bigBelly(Piece& m) {
  const Mat c = m.look(STUCK), dk = m.look(PLASTIC, .022, .024, .024), st = m.look(STEEL, .56, .57, .57), pv = m.look(PANE, .015, .025, .055), w = m.look(PAINTED, .80, .81, .77), f = m.look(PAINTED, .05, .052, .055); const double hx = .33, hz = .32;
  m.cabinet({0, 0, 0}, hx - .02, hz - .02, .03, {{0, 0}, {.09, 0}}, f, true, 3); m.cabinet({0, 0, 0}, hx, hz, .035, {{.07, .012}, {.082, 0}, {1.10, 0}, {1.115, .012}}, c, true, 4);
  m.slice({{0, 1.10, -hz}, {0, 1.10, hz + .015}, {0, 1.135, hz + .022}, {0, 1.265, -hz + .10}, {0, 1.265, -hz + .02}, {0, 1.24, -hz}}, -hx - .006, hx + .006, {0, 1.16, 0}, c, c);
  { const P3 a{0, 1.135, hz + .022}, b{0, 1.265, -hz + .10}, Y = unit(b - a), n = unit(cross(P3{1, 0, 0}, Y)), up = n.y < 0 ? n * -1.0 : n; m.block((a + b) * .5 + up * .004, {1, 0, 0}, Y, .255, .20, .005, .003, pv); }
  m.block({0, .955, hz + .008}, .285, .105, .009, .006, c); m.block({0, .955, hz + .018}, .225, .052, .002, 0, dk); m.block({0, .925, hz + .034}, .20, .013, .018, .006, st);
  m.block({0, .47, hz + .008}, .285, .355, .009, .006, c); m.block({.235, .60, hz + .019}, .014, .045, .004, .003, st); m.block({0, .70, hz + .0185}, .11, .055, .0012, 0, w);
  if (m.near()) { for (double y : {.20, .47, .74}) m.lathe({-.292, y, hz + .012}, {0, 1, 0}, {{0, .009}, {.07, .009}}, 8, c, true); m.lathe({.235, .515, hz + .017}, {0, 0, 1}, {{0, .014}, {.006, .013}, {.007, 0}}, 12, st, true); for (int k = 0; k < 3; k++) m.block({0, .73 - k * .026, hz + .0202}, .085 - .02 * k, .0055, .0005, 0, dk);
    for (double s : {-1.0, 1.0}) { m.block({s * (hx + .002), .60, 0}, .003, .36, .24, .002, c); for (int k = 0; k < 6; k++) m.block({s * (hx + .006), .155 + k * .022, 0}, .003, .006, .13, .002, dk); } }
}

// ---- boxes and machines -------------------------------------------------------------------------------------------------------------------------------------------
/** La Poste's yellow box on its post; it faces +x, as the TS's */
inline void posteBox(Piece& m) {
  const Mat y = m.look(STUCK), dk = m.look(PLASTIC, .03, .03, .035), blue = m.look(PAINTED, .07, .17, .45), white = m.look(PAINTED, .88, .88, .86), st = m.look(PAINTED, .30, .31, .32); m.turned({0, 0, 0}, {{0, .13}, {.012, .13}, {.022, .06}}, 18, st, true); m.turned({0, 0, 0}, {{.02, .045}, {.80, .045}}, 14, st);
  m.cabinet({0, 0, 0}, .24, .19, .045, {{.795, .03}, {.805, .008}, {.825, 0}, {1.205, 0}, {1.215, .004}}, y, false, 5); m.cabinet({0, 0, 0}, .252, .202, .055, {{1.205, .012}, {1.215, 0}, {1.240, 0}, {1.262, .012}, {1.292, .045}, {1.312, .090}, {1.320, .14}}, y, true, 5);
  m.block({0, 1.145, .190}, .165, .020, .003, .002, dk); if (m.near()) { m.bar({{-.18, 1.182, .188}, {-.18, 1.176, .222}, {-.18, 1.158, .236}}, {1, 0, 0}, .004, .004, y, 3); m.bar({{0, 1.184, .188}, {0, 1.178, .220}, {0, 1.160, .238}}, {1, 0, 0}, .36, .005, y, 3); m.block({0, 1.01, .1905}, .205, .165, .002, .0015, y); m.block({.17, .90, .194}, .012, .018, .004, .002, st); }
  m.block({0, .96, .1935}, .13, .080, .002, .001, blue); { const Mat w = y; const auto bird = [&](double x0, double y0, double x1, double y1, double t) { m.face({x0, y0, .1965}, {x1, y1, .1965}, {x1 + .012, y1 + t, .1965}, {x0 + .012, y0 + t, .1965}, {0, 0, 1}, w); }; bird(-.065, .925, .055, .975, .022); bird(-.030, .905, .060, .940, .014); } m.block({0, .848, .1925}, .13, .013, .002, .001, white); m.turn(0, M_PI / 2);
}
/** the USPS collection box: round shouldered, a pull-down door, four legs; it faces +z */
inline void uspsBox(Piece& m) {
  const Mat b = m.look(STUCK), w = m.look(PAINTED, .86, .87, .88), dk = m.look(PLASTIC, .03, .04, .06), st = m.look(STEEL, .60, .61, .62), red = m.look(PAINTED, .62, .08, .09); const int A = m.near() ? 14 : 5; std::vector<P3> r{{0, .20, -.26}, {0, .20, .26}, {0, 1.10, .26}}; for (int k = 1; k < A; k++) { const double a = M_PI * k / A; r.push_back({0, 1.10 + std::sin(a) * .26, std::cos(a) * .26}); } r.push_back({0, 1.10, -.26});
  m.slice(r, -.285, .285, {0, .75, 0}, b, b); for (double s : {-1.0, 1.0}) { std::vector<P3> e = r; e.push_back(r[0]); for (auto& q : e) q.x = s * .285; if (m.near()) m.pipe(e, .012, 6, b); }
  for (double x : {-.235, .235}) for (double z : {-.21, .21}) { m.bar({{x, .22, z}, {x, .02, z}}, {1, 0, 0}, .055, .045, b, 1); m.block({x, .008, z}, .045, .008, .040, .003, b); }
  { const double a = .52; const P3 c{0, 1.10 + std::sin(a) * .262, std::cos(a) * .262}, n{0, std::sin(a), std::cos(a)}; m.block(c, {1, 0, 0}, n, .235, .008, .085, .005, b); m.block({0, 1.105, .262}, .235, .010, .004, .002, dk); if (m.near()) m.tube({{-.10, 1.150, .262}, {-.09, 1.140, .298}, {.09, 1.140, .298}, {.10, 1.150, .262}}, .008, st, 7, 3); }
  m.block({0, .92, .262}, .20, .075, .003, .002, w); m.block({0, .62, .262}, .235, .205, .003, .003, b); m.block({.17, .62, .268}, .018, .028, .006, .003, st); for (double s : {-1.0, 1.0}) { m.block({s * .287, .80, 0}, .002, .11, .17, .001, w); m.block({s * .2895, .80 - .055, 0}, .001, .012, .15, 0, red); m.block({s * .2895, .83, .02}, .001, .035, .10, 0, b); }
}
/** the Paris pay and display machine: a slim round-shouldered post, its face leaning back, the P above; it faces +x, as the TS's */
inline void horodateur(Piece& m) {
  const Mat b = m.look(PAINTED, .23, .24, .25), dk = m.look(PLASTIC, .06, .065, .07), scr = m.look(PANE, .10, .16, .15), st = m.look(STEEL, .60, .61, .60), gr = m.look(PAINTED, .06, .40, .20), blue = m.look(PAINTED, .06, .19, .52), w = m.look(PAINTED, .90, .90, .88), sun = m.look(PANE, .015, .02, .05);
  m.cabinet({0, 0, 0}, .155, .125, .035, {{0, 0}, {.07, 0}, {.08, .012}, {.085, .018}}, dk, false, 4); m.cabinet({0, 0, 0}, .135, .102, .038, {{.08, 0}, {1.42, 0}, {1.44, .004}}, b, true, 5);
  std::vector<P3> r{{0, 1.42, -.115}, {0, 1.42, .105}, {0, 1.50, .135}, {0, 1.53, .137}, {0, 1.82, .060}, {0, 1.865, .025}, {0, 1.875, -.02}, {0, 1.865, -.085}, {0, 1.83, -.112}}; m.slice(r, -.150, .150, {0, 1.62, 0}, b, b); const P3 n = moto::unit({0, .077, .29}), up = moto::unit({0, .29, -.077}); const auto on = [&](double x, double t, double o) { return P3{x, 1.53, .137} + P3{0, .29, -.077} * t + n * o; };
  m.block(on(-.025, .70, .003), {1, 0, 0}, n, .085, .004, .058, .002, dk); m.block(on(-.025, .70, .007), {1, 0, 0}, n, .072, .002, .045, .001, scr); (void)up; m.block(on(.095, .66, .004), {1, 0, 0}, n, .024, .004, .036, .002, st); if (m.near()) { for (int k = 0; k < 12; k++) m.block(on(-.085 + (k % 4) * .032, .36 - (k / 4) * .105, .004), {1, 0, 0}, n, .012, .004, .011, .003, st); m.lathe(on(.095, .28, .001), n, {{0, .022}, {.006, .020}, {.008, 0}}, 14, gr, true); }
  m.block({0, 1.33, .104}, .070, .030, .004, .003, dk); m.block({0, 1.12, .1035}, .080, .10, .003, .002, w); m.block({0, 1.165, .1055}, .080, .030, .002, .001, gr); if (m.near()) { m.block({0, .55, .1025}, .112, .36, .003, .003, b); m.lathe({.09, .60, .105}, {0, 0, 1}, {{0, .010}, {.006, .010}, {.007, 0}}, 10, st, true); }
  m.block({0, 1.885, -.03}, {1, 0, 0}, moto::unit({0, 1, .25}), .115, .006, .075, .003, sun); m.tube({{0, 1.86, -.06}, {0, 2.09, -.06}}, .012, b, 8); m.block({0, 2.18, -.06}, .11, .11, .008, .004, blue);
  for (double s : {1.0, -1.0}) { const size_t k0 = m.v.size(); m.block({-.028, 2.18, .0095}, .011, .070, .001, 0, w); std::vector<P3> p; for (int k = 0; k <= (m.near() ? 10 : 4); k++) { const double a = M_PI / 2 - M_PI * k / (m.near() ? 10 : 4); p.push_back({.008 + std::cos(a) * .032, 2.212 + std::sin(a) * .030, .0095}); } p.insert(p.begin(), {-.02, 2.242, .0095}); p.push_back({-.02, 2.182, .0095}); m.bar(p, {0, 0, 1}, .002, .021, w, 1); m.turn(k0, s < 0 ? M_PI : 0); m.move(k0, {0, 0, -.06}); }
  m.turn(0, M_PI / 2);
}
/** San Francisco's parking meter: a grey steel pole, a round-headed housing with a glass; it faces +z */
inline void meter(Piece& m) {
  const Mat p = m.look(STEEL, .36, .37, .38), h = m.look(PAINTED, .33, .345, .36), g = m.look(PANE, .10, .13, .12), dk = m.look(PLASTIC, .05, .05, .055), y = m.look(PAINTED, .85, .62, .08); m.turned({0, 0, 0}, {{0, .055}, {.01, .053}, {.016, .031}}, 14, p, true); m.turned({0, 0, 0}, {{.01, .030}, {1.10, .030}}, 12, p); m.turned({0, 0, 0}, {{1.09, .030}, {1.10, .046}, {1.135, .048}, {1.15, .060}, {1.17, .066}}, 14, h);
  std::vector<P3> r; const int A = m.near() ? 14 : 5; const auto dome = [&](double q) { std::vector<P3> o{{-.060 * q, 1.165, 0}, {.060 * q, 1.165, 0}, {.092 * q, 1.215, 0}, {.095 * q, 1.345, 0}}; for (int k = 1; k < A; k++) { const double a = M_PI * k / A; o.push_back({std::cos(a) * .095 * q, 1.345 + std::sin(a) * .095 * q, 0}); } o.push_back({-.095 * q, 1.345, 0}); o.push_back({-.092 * q, 1.215, 0}); return o; };
  const size_t k0 = m.v.size(); r = dome(1); for (auto& q : r) q = {0, q.y, q.x}; m.slice(r, -.050, .050, {0, 1.29, 0}, h, h); if (m.near()) for (double x : {-.050, .050}) { std::vector<P3> e = r; e.push_back(r[0]); for (auto& q : e) q.x = x; m.pipe(e, .012, 6, h); } m.turn(k0, -M_PI / 2);
  for (double s : {1.0, -1.0}) { const size_t k1 = m.v.size(); std::vector<P3> w; for (int k = 0; k <= (m.near() ? 12 : 4); k++) { const double a = M_PI * k / (m.near() ? 12 : 4); w.push_back({std::cos(a) * .066, 1.352 + std::sin(a) * .062, .0635}); } const uint32_t o = (uint32_t)m.v.size(); m.put({0, 1.355, .0635}, {0, 0, 1}, g); for (auto& q : w) m.put(q, {0, 0, 1}, g); for (uint32_t k = 0; k + 1 < w.size(); k++) m.i.insert(m.i.end(), {o, o + 1 + k, o + 2 + k}); m.block({0, 1.318, .063}, .066, .020, .002, .001, g); m.block({0, 1.262, .062}, .050, .018, .003, .002, dk); if (m.near()) { m.lathe({.045, 1.215, .058}, {0, 0, 1}, {{0, .016}, {.010, .015}, {.012, 0}}, 12, y, true); m.block({-.03, 1.215, .061}, .022, .010, .003, .002, dk); } m.turn(k1, s < 0 ? M_PI : 0); }
}

// ---- shelters: the posters on them are the TS's (affiches), at the same places --------------------------------------------------------------------------------------------
/** the RATP's shelter by JCDecaux, 3.7 x 1.7 m, open toward +z: round posts, a thin bowed roof, panes on clips, a bench of steel tube */
inline void boulevardShelter(Piece& m) {
  const Mat a = m.look(PAINTED, .16, .17, .18), gl = m.look(CLEAR, .42, .50, .52), w = m.look(PAINTED, .90, .90, .88), ye = m.look(PAINTED, .93, .74, .06), st = m.look(STEEL, .55, .56, .56), mapq = m.look(LINEMAP), un = m.look(PAINTED, .72, .73, .72);
  std::vector<P3> r; const int A = m.near() ? 10 : 3; for (int k = 0; k <= A; k++) { const double t = (double)k / A; r.push_back({0, 2.515 + .075 * std::sin(M_PI * (.10 + .75 * t)), -.98 + 1.72 * t}); } for (int k = A; k >= 0; k--) { const double t = (double)k / A; r.push_back({0, r[(size_t)k].y - .012 - .030 * std::sin(M_PI * t), -.98 + 1.72 * t}); } m.slice(r, -1.85, 1.85, {0, 2.53, -.12}, a, a); m.block({0, 2.488, -.12}, 1.76, .004, .70, 0, un);
  m.block({0, 2.655, .715}, 1.40, .115, .020, .008, a); m.block({-.3, 2.68, .737}, .65, .045, .003, 0, w); m.block({.9, 2.66, .737}, .14, .08, .003, 0, ye); for (double x : {-1.78, 0.0, 1.78}) m.tube({{x, 0, -.9}, {x, 2.50, -.9}}, .038, a, 12); for (double x : {-1.78, 1.78}) m.tube({{x, 0, .60}, {x, 2.50, .60}}, .034, a, 12); for (double x : {-1.78, 0.0, 1.78}) if (m.near()) { m.lathe({x, 0, -.9}, {0, 1, 0}, {{0, .075}, {.012, .073}, {.018, .04}}, 14, a, true); m.tube({{x, 2.42, -.88}, {x, 2.50, -.62}}, .014, a, 7); }
  for (double x : {-.89, .89}) { m.block({x, 1.4, -.93}, .845, 1.0, .005, 0, gl); if (m.near()) { for (double dx : {-.82, .82}) for (double y : {.62, 1.4, 2.18}) m.lathe({x + dx, y, -.922}, {0, 0, 1}, {{-.02, .024}, {.008, .024}, {.012, .016}, {.012, 0}}, 10, st, true); } }
  m.block({-1.78, 1.3, -.15}, .026, .95, .68, .012, a); m.block({-1.752, 1.4, -.15}, .003, .70, .55, 0, w); m.block({-1.748, 1.4, -.15}, .002, .50, .40, 0, mapq); m.block({1.78, 1.45, -.15}, .048, .95, .68, .016, a); m.block({1.78, .30, -.15}, .035, .22, .60, .012, a);
  for (int k = 0; k < (m.near() ? 5 : 2); k++) { const double z = m.near() ? -.785 + k * .062 : -.74 + k * .16; m.tube({{-1.0, .478, z}, {1.2, .478, z}}, m.near() ? .017 : .04, st, 8); } for (double x : {-.7, .9}) { m.tube({{x, 0, -.86}, {x, .38, -.86}, {x, .447, -.79}, {x, .450, -.52}}, .020, a, 8, 4); }
}
/** San Francisco's shelter, 3.8 x 1.6 m, open toward +z: the wavy red roof of 2009 on steel posts */
inline void downtownShelter(Piece& m) {
  const Mat d = m.look(PAINTED, .20, .21, .22), red = m.look(PAINTED, .62, .13, .06), gl = m.look(CLEAR, .42, .50, .52), st = m.look(STEEL, .55, .56, .57), w = m.look(PAINTED, .88, .88, .86); const int A = m.near() ? 24 : 6; const auto y = [](double t) { return 2.52 + .075 * std::sin(t * M_PI * 3 + .5); }; for (int e = 0; e < 2; e++) { const uint32_t o = (uint32_t)m.v.size(); for (int k = 0; k <= A; k++) { const double t = (double)k / A, s = .075 * M_PI * 3 * std::cos(t * M_PI * 3 + .5) / 3.9; const P3 n = moto::unit({-s, 1, 0}) * (e ? -1 : 1); for (double z : {-.80, .80}) m.put({-1.95 + 3.9 * t, y(t) + (e ? -.014 : .014), z}, n, red); } for (uint32_t k = 0; k < (uint32_t)A; k++) { const uint32_t q = o + k * 2; m.i.insert(m.i.end(), {q, q + 1, q + 2, q + 1, q + 3, q + 2}); } } for (double z : {-.80, .80}) { std::vector<P3> p; for (int k = 0; k <= A; k++) p.push_back({-1.95 + 3.9 * k / A, y((double)k / A), z}); m.bar(p, {0, 0, 1}, .022, .046, d, 1); }
  for (double x : {-1.85, 1.85}) { const double t = (x + 1.95) / 3.9; m.tube({{x, 0, -.75}, {x, y(t), -.75}}, .036, d, 12); m.tube({{x, y(t) - .03, -.78}, {x, y(t) - .03, .78}}, .024, d, 8); if (m.near()) m.lathe({x, 0, -.75}, {0, 1, 0}, {{0, .075}, {.012, .073}, {.018, .04}}, 14, d, true); } m.tube({{0, 0, -.75}, {0, y(.5), -.75}}, .030, d, 12);
  for (double x : {-.92, .92}) { m.block({x, 1.3, -.78}, .86, .95, .006, 0, gl); if (m.near()) for (double yy : {.42, 2.18}) for (double dx : {-.82, .82}) m.lathe({x + dx, yy, -.77}, {0, 0, 1}, {{-.02, .022}, {.008, .022}, {.012, 0}}, 10, st, true); } m.block({-1.85, 1.3, -.1}, .006, .95, .60, 0, gl); m.block({1.85, 1.3, -.1}, .055, .95, .60, .018, d); m.block({1.85, .19, -.1}, .035, .19, .45, .01, d); m.block({-.9, 1.6, -.765}, .30, .42, .004, .002, w); m.block({-.9, 1.6, -.7605}, .275, .395, .001, 0, m.look(LINEMAP));
  for (int k = 0; k < 4; k++) m.block({-1.05 + k * .70, .455 , -.55}, .325, .016, .18, .010, st); m.tube({{-1.4, .425, -.55}, {1.4, .425, -.55}}, .022, d, 8); for (double x : {-1.2, 0.0, 1.2}) m.tube({{x, 0, -.60}, {x, .42, -.56}}, .020, d, 8);
}

// ---- posts and pumps -----------------------------------------------------------------------------------------------------------------------------------------------
/** the Paris potelet: a turned post, 1 m high (an instance stretches it), with its collar and round head; TINT */
inline void potelet(Piece& m) { const Mat p = m.look(OLD_IRON); if (m.near()) m.turned({0, 0, 0}, {{0, .062}, {.015, .062}, {.025, .050}, {.06, .047}, {.10, .043}, {.12, .0385}, {.80, .034}, {.82, .042}, {.835, .046}, {.85, .042}, {.862, .034}, {.88, .033}, {.895, .046}, {.92, .057}, {.95, .058}, {.975, .046}, {.992, .024}, {1.0, 0}}, 18, p); else m.lathe({0, 0, 0}, {0, 1, 0}, {{0, .05}, {.80, .037}, {.90, .045}, {.95, .058}, {1.0, .012}}, 12, p); }
/** a hydrant: TINT its barrel, TINT2 its bonnet; .78 high */
inline void hydrant(Piece& m) {
  const Mat b = m.look(TINT_IRON), t = m.look(TINT2), st = m.look(STEEL, .55, .55, .53); const int s = 20; if (!m.near()) { m.lathe({0, 0, 0}, {0, 1, 0}, {{0, .17}, {.08, .165}, {.09, .115}, {.6, .115}}, 14, b, true); m.lathe({0, 0, 0}, {0, 1, 0}, {{.6, .15}, {.66, .15}, {.74, .09}, {.78, .02}}, 14, t); for (double x : {-1.0, 1.0}) m.lathe({x * .10, .45, 0}, {x, 0, 0}, {{0, .05}, {.10, .05}, {.10, 0}}, 12, b, true); m.lathe({0, .42, .10}, {0, 0, 1}, {{0, .07}, {.09, .07}, {.09, 0}}, 12, b, true); return; }
  m.turned({0, 0, 0}, {{0, .160}, {.022, .160}, {.026, .155}, {.032, .115}, {.05, .112}}, s, b, true); m.turned({0, 0, 0}, {{.05, .112}, {.065, .150}, {.090, .150}, {.10, .118}, {.14, .110}, {.36, .108}, {.40, .120}, {.50, .120}, {.545, .112}, {.575, .120}}, s, b); m.turned({0, 0, 0}, {{.575, .148}, {.598, .148}, {.602, .148}, {.626, .148}}, s, b, true); m.turned({0, 0, 0}, {{.626, .148}, {.640, .132}, {.68, .118}, {.715, .088}, {.738, .050}, {.745, .030}}, s, t); m.turned({0, 0, 0}, {{.742, .026}, {.780, .022}, {.782, 0}}, 5, t, true);
  for (int k = 0; k < 8; k++) { const double a = (k + .5) * M_PI / 4; for (double y : {.004, .562}) m.lathe({std::cos(a) * .132, y + .018, std::sin(a) * .132}, {0, 1, 0}, {{-.004, .011}, {.016, .011}, {.016, 0}}, 6, st, true); } const auto cap = [&](P3 o, P3 d, double r) { m.lathe(o, d, {{-.03, r * .92}, {.030, r * .92}, {.032, r * 1.12}, {.046, r * 1.12}}, 16, b, true); m.lathe(o, d, {{.046, r * 1.02}, {.080, r}, {.092, r * .75}, {.094, r * .32}}, 16, t); m.lathe(o, d, {{.090, r * .32}, {.120, r * .30}, {.121, 0}}, 5, t, true); }; cap({0, .44, .105}, {0, 0, 1}, .068); for (double x : {-1.0, 1.0}) cap({x * .098, .455, 0}, {x, 0, 0}, .046);
  m.tube({{.04, .455, .20}, {.075, .40, .19}, {.10, .39, .15}, {.112, .43, .09}}, .004, st, 5, 3);
}

/** a bronze gun of the Batterie triomphale before the Invalides on its field carriage: the muzzle toward +z, 1.6 ahead and 1 m up */
inline void cannon(Piece& m) {
  const Mat z = m.look(STEEL, .36, .37, .27), dark = m.look(PLASTIC, .015, .015, .015), w = m.look(PAINTED, .20, .25, .19), iron = m.look(IRON, .06, .06, .06); const P3 d = moto::unit({0, .05, 2.9}), o{0, .985, -1.05}; const auto at = [&](double t) { return o + d * t; }; const int seg = m.near() ? 28 : 14; const std::vector<std::pair<double, double>> gun = {{-.255, 0}, {-.25, .035}, {-.215, .058}, {-.17, .052}, {-.135, .030}, {-.10, .034}, {-.075, .10}, {-.03, .165}, {0, .195}, {.02, .205}, {.05, .205}, {.06, .190}, {.52, .182}, {.55, .195}, {.60, .195}, {.62, .172}, {1.25, .158}, {1.28, .170}, {1.33, .170}, {1.35, .148}, {2.30, .118}, {2.36, .122}, {2.44, .152}, {2.52, .160}, {2.60, .158}, {2.62, .145}, {2.62, .072}}, few = {{-.25, .04}, {-.10, .034}, {.03, .205}, {1.35, .155}, {2.36, .122}, {2.55, .160}, {2.62, .072}}; m.lathe(at(0), d, m.near() ? gun : few, seg, z); m.lathe(at(2.60), d, {{.0, .072}, {.005, 0}}, seg, dark, true);
  if (m.near()) m.tube({{-.36, .985, .02}, {.36, .985, .02}}, .058, z, 12); if (m.near()) for (double s : {-1.0, 1.0}) m.tube({{s * .05, 1.165, -.10}, {s * .05, 1.225, -.06}, {s * .05, 1.235, .02}, {s * .05, 1.225, .10}, {s * .05, 1.155, .14}}, .018, z, 8, 3);   // the trunnions; the dolphins it is lifted by
  for (double s : {-1.0, 1.0}) { m.block({s * .275, .72, -.35}, moto::unit({0, .33, 1}), {1, 0, 0}, .92, .045, .17, .012, w); m.bar(!m.near() ? Piece::Path{{s * .275, .50, -1.05}, {s * .20, .06, -2.12}} : Piece::Path{{s * .275, .50, -1.05}, {s * .24, .28, -1.55}, {s * .20, .10, -1.95}, {s * .20, .06, -2.12}}, {1, 0, 0}, .09, .20, w, 3); if (m.near()) for (double q : {-.75, -.1, .35}) m.bar({{s * .323, .72 + q * .33 - .17, -.35 + q}, {s * .323, .72 + q * .33 + .17, -.35 + q}}, {0, 0, 1}, .05, .008, iron, 1); }
  for (double q : {-1.8, -1.2, -.35}) if (m.near() || q < -1.5) m.block({0, q < -1.5 ? .14 : q < -1 ? .42 : .62, q}, .23, .045, .05, .008, w); m.tube({{-.80, .655, .05}, {.80, .655, .05}}, .045, iron, 10);
  for (double s : {-1.0, 1.0}) { const P3 c{s * .62, .655, .05}, X{s, 0, 0}; const int n = m.near() ? 40 : 24; if (m.near()) m.lathe(c, X, {{-.045, .585}, {-.045, .645}, {.045, .645}, {.045, .585}, {-.045, .585}}, n, w, true); else m.lathe(c, X, {{0, .585}, {0, .650}}, n, w, true); m.lathe(c, X, {{-.038, .655}, {.038, .655}}, n, iron); if (!m.near()) m.lathe(c, X, {{.05, .095}, {.16, 0}}, 10, w); else m.lathe(c, X, {{-.10, .075}, {-.05, .095}, {.05, .095}, {.13, .065}, {.16, .05}, {.16, 0}}, 14, w); for (int k = 0; k < (m.near() ? 12 : 8); k++) { const double a = 2 * M_PI * (k + .5) / (m.near() ? 12 : 8); const P3 r{0, std::cos(a), std::sin(a)}; m.bar({c + r * .08, c + r * .59}, {0, -r.z, r.y}, .055, m.near() ? .036 : .02, w, 1); } }
}

}  // namespace fine
}  // namespace geo
#include "street_details.hpp"
#include "furniture_fine2.hpp"
#include "furniture_fine4.hpp"
#include "furniture_fine3.hpp"
#include "pots_fine.hpp"
#include "garage_doors.hpp"
#include "furniture_signals.hpp"
#include "land_shapes.hpp"
#include "fence_parts.hpp"
#include "works_fine.hpp"
#include "kerb_fine.hpp"
namespace geo {
namespace fine {
inline Piece build(int kind, bool near, bool close = false) {
  if (kind >= FENCE && kind < WORKS) return fence::build(kind - FENCE, near);
  Piece m(near); if (kind >= WORKS && kind < WORKS + works::N) { works::build(m, kind - WORKS); return m; } if (kind >= KERB && kind < KERB + kerb::N) { kerb::build(m, kind - KERB); return m; } m.close = near && close; if (kind >= NEWS_LOW) m.farSeg = 8; if (kind == TRIPLE_BIN || kind == BILLBOARD || kind == NEWSSTAND || kind == SANISETTE || kind == PLAY_TOWER) m.farSmall = kind == BILLBOARD ? .13 : .075; switch (kind) {
    case CHAIR: parkChair(m, SENAT); break; case ARMCHAIR: parkChair(m, SENAT_ARMS); break; case RECLINER: parkChair(m, SENAT_LOW); break; case BOULEVARD_BENCH: boulevardBench(m); break; case DOWNTOWN_BENCH: downtownBench(m); break; case PLANK_BENCH: plankBench(m); break;
    case STEEL_BENCH: steelBench(m, false); break; case STEEL_BACK_BENCH: steelBench(m, true); break; case STONE_BENCH: stoneBench(m); break; case BISTRO_CHAIR: bistroChair(m); break; case BISTRO_TABLE: bistroTable(m); break; case METAL_CHAIR: metalChair(m); break;
    case CAGE_BIN: cageBin(m); break; case HOOP_BIN: hoopBin(m); streetDetails(m, kind); break; case DOWNTOWN_BIN: downtownBin(m); streetDetails(m, kind); break; case POSTE_BOX: posteBox(m); streetDetails(m, kind); break; case USPS_BOX: uspsBox(m); streetDetails(m, kind); break; case HORODATEUR: horodateur(m); break; case METER: meter(m); break;
    case BOULEVARD_SHELTER: boulevardShelter(m); break; case DOWNTOWN_SHELTER: downtownShelter(m); break; case POTELET: potelet(m); break; case HYDRANT: hydrant(m); break; case CANNON: cannon(m); break;
    case NEWS_LOW: newsBox(m, false); streetDetails(m, kind); break; case NEWS_TALL: newsBox(m, true); streetDetails(m, kind); break; case HOOP: bikeHoop(m); break; case BIKE: bicycle(m, false, false); break; case BIKE_STEP: bicycle(m, true, false); break; case BIKE_BASKET: bicycle(m, false, true); break; case BIKE_STEP_BASKET: bicycle(m, true, true); break;
    case DOCK: bikeDock(m); break; case TERMINAL: bikeTerminal(m, false); break; case VELIB_TERMINAL: bikeTerminal(m, true); break; case PICNIC: picnicTable(m); break; case PARASOL: parasol(m); break; case TRIPLE_BIN: tripleBin(m); break; case POSTER_BOARD: posterBoard(m); break; case MAP_KIOSK: mapKiosk(m); break;
    case BILLBOARD: billboard(m); break; case HUT: kiosk(m); break; case NEWSSTAND: boulevardKiosk(m); break; case MORRIS: morris(m); break; case ROUND_STAND: roundKiosk(m, true); break; case ROUND_COLUMN: roundKiosk(m, false); break; case SUCETTE: sucette(m, false); break; case SUCETTE_TALL: sucette(m, true); break; case SENIOR: senior(m); break; case CAFE_SLATE: cafeBoard(m, true); break; case CAFE_PAINTED: cafeBoard(m, false); break;
    case TAP: tap(m); break; case SANISETTE: sanisette(m); break; case TREE_PIT: treePit(m, false); break; case TREE_GUARD: treePit(m, true); break; case BED_STEEL: treeBed(m, 0, .72); break; case BED_SETTS: treeBed(m, 1, .62); break; case BED_BRICK: treeBed(m, 2, .58); break; case TURF_EDGE: turfEdge(m, 0); break; case TURF_EDGE_B: turfEdge(m, 1); break; case GLASS_BELL: glassBell(m); break; case PLAY_TOWER: playTower(m); break; case SWINGS: swings(m, 2); break; case SWINGS3: swings(m, 3); break; case SWINGS4: swings(m, 4); break;
    case CLIMB_NET: climbNet(m); break; case SPRING_RIDER: springRider(m); break; case GOAL: goal(m, 3.66, 2.44, false); break; case HANDBALL: goal(m, 1.5, 2.0, true); break; case RUGBY: rugbyPosts(m); break; case GRIDIRON: gridiron(m); break; case BASKET: basket(m); break; case NET_POST: netPost(m); break;
    case GARAGE_DOOR: case GARAGE_DOOR + 1: case GARAGE_DOOR + 2: case GARAGE_DOOR + 3: case GARAGE_DOOR + 4: case GARAGE_DOOR + 5: case GARAGE_DOOR + 6: case GARAGE_DOOR + 7: garageDoor(m, kind - GARAGE_DOOR); break;
    case DOOR_STEPS: doorSteps(m); break;
    case FRONT_DOOR: frontDoor(m, false); break; case FRONT_DOOR_GLASS: frontDoor(m, true); break; case PORTE: porte(m); break; case DOOR_STEP: doorStep(m); break; case STOOP_IRON: stoop(m, false); break; case STOOP_WOOD: stoop(m, true); break; case LETTER_BOX: letterBox(m); break; case METER_BOX: meterBox(m); break;
    case METER_HATCH: meterHatch(m); break; case DOOR_PHONE: doorPhone(m); break; case NUMBER_ENAMEL: number(m, true); break; case NUMBER_BRASS: number(m, false); break; case SCRAPER: scraper(m); break; case GUARD_IRON: guardStone(m, true); break; case GUARD_STONE: guardStone(m, false); break; case DOWNPIPE: downpipe(m); break;
    case CELLAR: cellar(m, false); break; case CELLAR_GLASS: cellar(m, true); break; case DOOR_LAMP: doorLamp(m); break; case DOOR_POT: doorPot(m, true); break; case DOOR_BUSH: doorPot(m, false); break; case LAMP_COLUMN: lampColumn(m); break; case LANTERN: boulevardLantern(m); break;
    case CABINET_DOUBLE: utilityBox(m, false); break; case CABINET_SINGLE: utilityBox(m, true); break; case TERRACE_SCREEN: terraceScreen(m); break; case COVER_CROSSED: cover(m, false); break; case COVER_RINGED: cover(m, true); break; case GULLY: gully(m); break; case SIGNAL_SLIM: signalBoulevard(m); break; case SIGNAL_US: signalUs(m, false); break; case SIGNAL_US_MAST: signalUs(m, true); break;
    case SIGNAL_SLIM_L: signalBoulevard(m); mirrorX(m); break; case SIGNAL_US_L: signalUs(m, false); mirrorX(m); break; case SIGNAL_US_MAST_L: signalUs(m, true); mirrorX(m); break;   // (where one keeps left)
   
    case CONTAINER: land::container(m, land::CONT_L40); break; case CONTAINER20: land::container(m, land::CONT_L20); break; case YARD_MAST: land::mast(m); break;   // land.hpp
    case SIGNAL_ARM: signalArm(m); break; case SIGNAL_HEAD: signalHeadHung(m); break; case STEEL_BOLLARD: steelBollard(m); break; case BIG_BELLY: bigBelly(m); streetDetails(m, kind); break;
    default: if (kind >= PLANT) pot::plant(m, kind - PLANT); else if (kind >= POT) pot::pot(m, kind - POT); else if (kind >= DISH) dish(m, kind - DISH); else if (kind >= PLANTER && kind < FLOWER_BOX) planter(m, kind - PLANTER); else if (kind >= FLOWER_BOX && kind < CAGE_BIN) flowerBox(m, kind - FLOWER_BOX);
  }
  return m;
}
inline const char* nameOf(int kind) {
  if (kind >= FENCE && kind < WORKS) return fence::partName(kind - FENCE);
  if (kind >= WORKS && kind < WORKS + works::N) return works::NAME[kind - WORKS]; if (kind >= KERB && kind < KERB + kerb::N) return kerb::NAME[kind - KERB];
  static const char* N[KINDS] = {"chair", "armchair", "recliner", "double bench", "park bench", "plank bench", "steel bench", "steel bench, back", "stone bench", "bistro chair", "bistro table", "metal chair", "planter 0", "planter 1", "planter 2", "planter 3", "flower box 0", "flower box 1", "flower box 2", "flower box 3", "cage bin", "hoop bin", "park bin", "la poste", "usps", "horodateur", "meter", "glass shelter", "wave shelter", "potelet", "hydrant", "cannon", "coffee", "wine", "beer", "salad", "steak", "news low", "news tall", "hoop", "bike", "bike step", "bike basket", "bike step basket", "dock", "terminal", "velib terminal", "picnic", "parasol", "triple bin", "poster board", "map kiosk", "billboard", "hut", "newsstand", "morris", "sucette", "sucette tall", "senior", "cafe slate", "cafe painted", "tap", "sanisette", "tree pit", "tree guard", "glass bell", "play tower", "swings 2", "swings 3", "swings 4", "climb net", "spring rider", "goal", "handball", "rugby", "gridiron", "basket", "net post", "bed steel", "bed setts", "bed brick", "front door", "front door glass", "porte", "door step", "stoop iron", "stoop wood", "letter box", "meter box", "meter hatch", "door phone", "number enamel", "number plain", "scraper", "guard iron", "guard stone", "downpipe", "cellar", "cellar glass", "door lamp", "door pot", "door bush", "lamp column", "lantern", "cabinet green", "cabinet steel", "cover crossed", "cover ringed", "turf edge", "turf edge b", "gully", "signal slim", "signal us", "signal us mast", "signal arm", "signal head", "steel bollard", "terrace screen", "container", "container 20", "yard mast", "big belly"}; if (kind >= PLANT) return kind - PLANT < pot::PLANTS_N ? pot::PLANT_NAME[kind - PLANT] : "plant"; if (kind >= POT) return pot::SHAPE[kind - POT].name; return kind >= GARAGE_DOOR ? (kind == DOOR_STEPS ? "door steps" : "garage door") : N[kind] ? N[kind] : "green";
}
}  // namespace fine
}  // namespace geo
