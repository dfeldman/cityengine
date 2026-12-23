// shop_goods_mesh.hpp — what stands on the pavement before a shop, piece by piece: stepped fruit stands, slatted crates with the fruit heaped round in them, price cards, flower steps and pails, book
// boxes, a postcard spinner, a rail of clothes, bread and wine. Near: every fruit a round shape of its own (at most 2,600 triangles a crate); far: a crate with a heaped lid (under 130).
// Frame: the foot at the origin, the wall behind (-z), the street ahead (+z), x along the wall. A crate leans to the street by LEAN. Placed by geo/shop_goods.hpp, drawn by godot/src/goods_port.h with
// shaders/goods.gdshaderinc. The two colours of an instance (TINT, TINT2) are the fruit's, the paint's or the petals'.
#pragma once
#include "furniture_fine.hpp"

namespace geo {
namespace goods {
using moto::P3; using moto::Mat; using fine::Piece;
enum Kind : int { FIRST = 1000, STAND = FIRST, STAND_WOOD, SHELF, SHELF_WOOD, CRATE_ROUND, CRATE_BIG, CRATE_SMALL, CRATE_LONG, CRATE_FAT, CRATE_BANANA, CRATE_LEAF, CRATE_LOAF, CRATE_WINE, CRATE_EMPTY, CARD, SLATE, STEPS, PAIL_ROUND, PAIL_TULIP, PAIL_SUN, PAIL_SPRAY,
  BOOKS, SPINNER, RAIL, BAGUETTES, LAST };
inline bool is(int k) { return k >= FIRST && k < LAST; }
/** what a surface is (goods.gdshaderinc). A look with r < 0 carries two numbers of its own a vertex in place of a colour: its piece's chance, and where on it this is */
enum Surface : uint8_t { G_WOOD = 0, G_PAINT = 1, G_FRUIT = 2, G_LEAF = 3, G_CARD = 4, G_SLATE = 5, G_CLOTH = 6, G_METAL = 7, G_PETAL = 8, G_SPINE = 10, G_PAIL = 11, G_CRUST = 12, G_GLASS = 13, G_VIEW = 14, G_HEAP = 15, G_PLAIN = 16, G_PUNNET = 17 };
TUNE(double, LEAN, 0.30);                                             // a crate's lean to the street, radians
TUNE(double, CR_X, 0.245); TUNE(double, CR_Z, 0.165); TUNE(double, CR_H, 0.105);   // half its length and depth, its height
constexpr double PITCH = 1.04;                                        // one stand: two crates side by side
constexpr double LOW_Y = 0.40, LOW_Z = 0.60, HIGH_Y = 0.66, HIGH_Z = 0.235, DEEP = 0.80, SHELF_DEEP = 0.42;   // where the two rows of crates sit (their middle), how far each kind of stand reaches from the wall
struct Rnd { uint32_t h; double operator()() { h = h * 1664525u + 1013904223u; uint32_t q = h ^ (h >> 15); q *= 0x2c1b3c6du; q ^= q >> 13; return (double)(q & 0xffffff) / 16777216.0; } };

struct Maker {
  Piece& m; Rnd r; Mat wood, paint, metal;
  Maker(Piece& p, int kind) : m(p), r{(uint32_t)kind * 7919u + 13u} { wood = look(G_WOOD, .58, .45, .29); paint = look(G_PAINT); metal = look(G_METAL, .55, .56, .57); }
  Mat look(uint8_t s, double a = 1, double b = 1, double c = 1) { m.looks.push_back({s, (float)a, (float)b, (float)c}); return (Mat)(m.looks.size() - 1); }
  Mat mine(uint8_t s, double shade = 1) { return look(s, -1, 0, shade); }   // (its two numbers come from the vertices)
  void put(P3 p, P3 n, Mat k, double a, double b) { m.v.push_back({{(float)p.x, (float)p.y, (float)p.z}, {(float)n.x, (float)n.y, (float)n.z}, {(float)a, (float)b}, (uint8_t)k}); }
  void tri(uint32_t a, uint32_t b, uint32_t c) { m.i.insert(m.i.end(), {a, b, c}); }
  /** the frame a leaning crate's things stand in: x along it, y out of its bed, z down its lean */
  static P3 lean(P3 p) { const double c = std::cos(LEAN), s = std::sin(LEAN); return {p.x, p.y * c - p.z * s, p.y * s + p.z * c}; }
  static P3 as(P3 p, bool leaned) { return leaned ? lean(p) : p; }

  /** a round fruit: open below, where nobody sees it. squash: its height to its breadth; its second number runs from one pole of an axis of its own to the other (stalk, blush) */
  void fruit(P3 c, double rad, double squash, Mat k, int seg, int rings, double down = 1.9, bool leaned = true) {
    const double a = r(), th = r() * 6.2832, up = r() * 1.6 - .3; const P3 ax = moto::unit({std::cos(th), up, std::sin(th)}); const uint32_t b = (uint32_t)m.v.size();
    put(as(c + P3{0, rad * squash, 0}, leaned), as({0, 1, 0}, leaned), k, a, .5 + .5 * ax.y);
    for (int j = 1; j <= rings; j++) { const double t = down * j / rings, s = std::sin(t), y = std::cos(t); for (int q = 0; q < seg; q++) { const double f = 6.2832 * (q + .5 * (j & 1)) / seg; const P3 n{s * std::cos(f), y, s * std::sin(f)}; put(as(c + P3{n.x * rad, y * rad * squash, n.z * rad}, leaned), as(moto::unit({n.x, n.y / squash, n.z}), leaned), k, a, .5 + .5 * moto::dot(n, ax)); } }
    for (int q = 0; q < seg; q++) tri(b, b + 1 + (uint32_t)((q + 1) % seg), b + 1 + (uint32_t)q);
    for (int j = 1; j < rings; j++) for (int q = 0; q < seg; q++) { const uint32_t A = b + 1 + (uint32_t)((j - 1) * seg + q), B = b + 1 + (uint32_t)((j - 1) * seg + (q + 1) % seg), C = A + (uint32_t)seg, D = B + (uint32_t)seg; if (j & 1) { tri(A, B, D); tri(A, D, C); } else { tri(A, B, C); tri(B, D, C); } }
  }
  /** a long fruit: a bent tube, its radius by the share of its length; the second number runs along it */
  void pod(const std::vector<P3>& path, const std::vector<double>& rad, Mat k, int seg, bool leaned = true) {
    const int n = (int)path.size(); const double a = r(); const uint32_t b = (uint32_t)m.v.size(); P3 A = moto::unit(moto::cross({0, 1, .01}, path[(size_t)n - 1] - path[0]));
    for (int j = 0; j < n; j++) { const P3 d = moto::unit(path[(size_t)std::min(j + 1, n - 1)] - path[(size_t)std::max(j - 1, 0)]); A = moto::unit(A - d * moto::dot(A, d)); const P3 B = moto::cross(d, A); const double dr = rad[(size_t)std::min(j + 1, n - 1)] - rad[(size_t)std::max(j - 1, 0)];
      for (int s = 0; s < seg; s++) { const double f = 6.2832 * s / seg; const P3 o = A * std::cos(f) + B * std::sin(f); put(as(path[(size_t)j] + o * rad[(size_t)j], leaned), as(moto::unit(o - d * (dr * 12)), leaned), k, a, (double)j / (n - 1)); } }
    for (int j = 0; j + 1 < n; j++) for (int s = 0; s < seg; s++) { const uint32_t p = b + (uint32_t)(j * seg + s), q = b + (uint32_t)(j * seg + (s + 1) % seg); tri(p, q, p + (uint32_t)seg); tri(q, q + (uint32_t)seg, p + (uint32_t)seg); }
  }
  /** a leaf or petal: a cupped strip from its foot outward. The second number runs from foot to edge */
  void blade(P3 o, P3 d, P3 up, double len, double wide, double cup, Mat k, int n, bool leaned) {
    const P3 side = moto::unit(moto::cross(up, d)); const double a = r(); const uint32_t b = (uint32_t)m.v.size();
    for (int j = 0; j <= n; j++) { const double t = (double)j / n, w = wide * std::sin(.35 + 2.3 * t) * .5; const P3 c = o + d * (len * t) + up * (len * cup * t * t), nn = moto::unit(up - d * (2 * cup * t)); for (int s = -1; s <= 1; s++) put(as(c + side * (w * s) + up * (s ? w * .35 : 0), leaned), as(moto::unit(nn - side * (.45 * s)), leaned), k, a, t); }
    for (int j = 0; j < n; j++) for (uint32_t s = 0; s < 2; s++) { const uint32_t p = b + (uint32_t)j * 3 + s; tri(p, p + 1, p + 3); tri(p + 1, p + 4, p + 3); }
  }
  void box(P3 c, double hx, double hy, double hz, Mat k, bool leaned = false, double ch = 0) { if (leaned) m.block(lean(c), {1, 0, 0}, lean({0, 1, 0}), hx, hy, hz, ch, k); else m.block(c, hx, hy, hz, ch, k); }

  /** a slatted crate, its bed's middle at the origin */
  void crate(bool leaned = true, double h = CR_H) {
    const double x = CR_X, z = CR_Z;
    if (!m.near()) { for (double s : {-1., 1.}) { box({0, h / 2, s * z}, x, h / 2, .006, wood, leaned); box({s * x, h / 2, 0}, .006, h / 2, z, wood, leaned); } return; }
    for (int k = -1; k <= 1; k++) box({0, .004, k * z * .66}, x, .004, z * .29, wood, leaned);
    for (double s : {-1., 1.}) { for (int k = 0; k < 2; k++) box({0, h * (.26 + .5 * k), s * z}, x + .004, h * .2, .004, wood, leaned, .0015); box({s * x, h * .5, 0}, .006, h * .5, z, wood, leaned, .002); for (double q : {-1., 1.}) box({s * (x - .012), h * .55, q * (z - .012)}, .011, h * .55, .011, wood, leaned); }
  }
  /** from afar: the heap as one cushion, in the fruit's colours */
  void lid(double top, Mat k) {
    const int nx = 6, nz = 4; const uint32_t b = (uint32_t)m.v.size(); const auto y = [&](int i, int j) { const double u = 2. * i / nx - 1, w = 2. * j / nz - 1; return CR_H * .92 + top * (1 - u * u * u * u) * (1 - w * w * w * w) * (.8 + .2 * std::sin(i * 2.4 + j * 3.9)); };
    for (int j = 0; j <= nz; j++) for (int i = 0; i <= nx; i++) { const P3 n = moto::unit({y(std::max(i - 1, 0), j) - y(std::min(i + 1, nx), j), .16, y(i, std::max(j - 1, 0)) - y(i, std::min(j + 1, nz))}); put(lean({(2. * i / nx - 1) * (CR_X - .008), y(i, j), (2. * j / nz - 1) * (CR_Z - .008)}), lean(n), k, std::fmod(i * .37 + j * .71, 1.), std::fmod(i * .53 + j * .29, 1.)); }
    for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { const uint32_t p = b + (uint32_t)(j * (nx + 1) + i); tri(p, p + (uint32_t)nx + 1, p + 1); tri(p + 1, p + (uint32_t)nx + 1, p + (uint32_t)nx + 2); }
  }
  /** layer on layer, each half over the gaps of the one below and smaller by a row */
  void heap(double rad, double squash, int seg, int rings, int layers) {
    const double y0 = CR_H * .78; for (int l = 0; l < layers; l++) { const Mat k = mine(G_FRUIT, l == 0 && layers > 1 ? .5 : l == 1 && layers > 2 ? .82 : 1); const double hx = CR_X - .012 - rad - l * rad * .9, hz = CR_Z - .012 - rad - l * rad * .8; if (hx < 0 || hz < 0) break; const int nx = std::max(1, (int)(2 * hx / (rad * 1.93)) + 1), nz = std::max(1, (int)(2 * hz / (rad * 1.8)) + 1);
      for (int j = 0; j < nz; j++) { const bool odd = (j & 1) && nx > 2; for (int i = 0; i < nx - (odd ? 1 : 0); i++) { const double x = nx > 1 ? -hx + 2 * hx * i / (nx - 1) + (odd ? rad * .96 : 0) : 0, z = nz > 1 ? -hz + 2 * hz * j / (nz - 1) : 0, q = rad * (.92 + .14 * r()); fruit({x + (r() - .5) * rad * .3, y0 + l * rad * 1.35 + (r() - .5) * rad * .35, z + (r() - .5) * rad * .3}, q, squash * (.94 + .1 * r()), k, seg, rings); } } }
  }
  /** boards one over the other up a stand's front, each a little apart */
  void boards(double y0, double y1, double z, Mat k) { if (!m.near()) { box({0, (y0 + y1) / 2, z}, PITCH / 2, (y1 - y0) / 2, .01, k); return; } const int n = std::max(1, (int)std::lround((y1 - y0) / .125)); const double h = (y1 - y0) / n; for (int i = 0; i < n; i++) box({0, y0 + h * (i + .5), z}, PITCH / 2 - .002, h / 2 - .003, .01, k, false, .003); }
  /** a painted step for one row of crates: its bed leans; the middle of the row's bed at (y, z) */
  void step(double y, double z, Mat k) {
    const double c = std::cos(LEAN), s = std::sin(LEAN), f = z + (CR_Z + .02) * c, yf = y - (CR_Z + .02) * s, yb = y + (CR_Z + .02) * s, b = z - (CR_Z + .02) * c;
    m.block({0, y - .012, z}, {1, 0, 0}, lean({0, 1, 0}), PITCH / 2, .01, CR_Z + .02, 0, k); boards(.05, yf - .02, f - .012, k); box({0, yf + .012, f + .004}, PITCH / 2, .03, .009, k, false, m.near() ? .003 : 0);
    for (double q : {-1., 1.}) { const double x = q * (PITCH / 2 - .012); const uint32_t v = (uint32_t)m.v.size(); const P3 n{q, 0, 0}; m.put({x, .05, b}, n, k); m.put({x, .05, f - .02}, n, k); m.put({x, yf - .02, f - .02}, n, k); m.put({x, yb - .02, b}, n, k); tri(v, v + 1, v + 2); tri(v, v + 2, v + 3); for (double e : {b + .03, f - .05}) if (m.near()) box({x - q * .02, .025, e}, .02, .025, .02, k); }
  }
  /** the same out of upturned crates: slats with the dark between them */
  void crates(double y, double z) {
    const Mat in = look(G_PLAIN, .05, .04, .03); const double c = std::cos(LEAN), s = std::sin(LEAN), yf = y - CR_Z * s - .015, f = z + CR_Z * c, b = z - CR_Z * c; m.block({0, y - .008, z}, {1, 0, 0}, lean({0, 1, 0}), PITCH / 2, .007, CR_Z + .012, 0, wood);
    box({0, yf / 2, (f + b) / 2 - .012}, PITCH / 2 - .02, yf / 2 - .004, (f - b) / 2 - .02, in);
    if (!m.near()) { box({0, yf / 2, f - .02}, PITCH / 2 - .01, yf / 2, .005, wood); return; }
    const int tiers = std::max(1, (int)std::lround(yf / .3)); const double H = yf / tiers; for (int t = 0; t < tiers; t++) for (double q : {-1., 1.}) { const double cx = q * PITCH / 4, hx = PITCH / 4 - .008; for (int k = 0; k < 3; k++) { const double yy = H * (t + (.17 + .33 * k)); box({cx, yy, f - .018}, hx, H * .125, .004, wood, false, .0015); box({q * (PITCH / 2 - .012), yy, (f + b) / 2}, .004, H * .125, (f - b) / 2 - .018, wood); } for (double e : {-1., 1.}) box({cx + e * (hx - .014), H * (t + .5), f - .03}, .013, H * .48, .012, wood); }
  }

  void stand(bool woods, bool both) { const auto one = [&](double y, double z) { if (woods) crates(y, z); else step(y, z, paint); }; one(HIGH_Y, HIGH_Z); if (both) one(LOW_Y, LOW_Z); }
  void rounds(double rad, double squash, int seg, int rings, int layers) { crate(); if (m.near()) heap(rad, squash, seg, rings, layers); else lid(rad * layers * .95, mine(G_HEAP)); }
  void smalls() {   // eight punnets of berries
    crate(); if (!m.near()) { lid(.03, mine(G_HEAP)); return; } const Mat pn = look(G_PUNNET), k = mine(G_FRUIT);
    for (int i = 0; i < 4; i++) for (int j = 0; j < 2; j++) { const double cx = -CR_X + .064 + i * .121, cz = (j ? 1 : -1) * CR_Z * .49; for (double s : {-1., 1.}) { box({cx, .085, cz + s * .068}, .052, .034, .0015, pn, true); box({cx + s * .053, .085, cz}, .0015, .034, .068, pn, true); }
      for (int a = 0; a < 3; a++) for (int b = 0; b < 4; b++) fruit({cx + (a - 1) * .034 + (r() - .5) * .012, .112 + r() * .016 - std::fabs(a - 1.) * .006, cz + (b - 1.5) * .034 + (r() - .5) * .012}, .0185 + r() * .004, 1.08, k, 6, 2); }
  }
  void longs(bool fat) {   // courgettes, cucumbers, carrots; fat: aubergines
    crate(); if (!m.near()) { lid(fat ? .07 : .055, mine(G_HEAP)); return; } const Mat k = mine(G_FRUIT), low = mine(G_FRUIT, .55);
    const double R = fat ? .037 : .019; const int layers = fat ? 2 : 3, seg = fat ? 8 : 6; const std::vector<double> shape = fat ? std::vector<double>{.12, .3, .42, .8, 1, .95, .55, .05} : std::vector<double>{.1, .72, .95, 1, 1, .85, .1};
    for (int l = 0; l < layers; l++) { const int n = (int)((CR_X * 2 - .03 - l * R * 1.6) / (R * 2.08)); for (int i = 0; i < n; i++) { const double x = (i - (n - 1) / 2.) * R * 2.08 + (r() - .5) * .006, y = CR_H * .74 + l * R * 1.6 + (r() - .5) * .008, L = (fat ? .115 : .135) * (.9 + .2 * r()), turn = (r() - .5) * .12, bend = (r() - .5) * .03; const bool flip = r() < .5; std::vector<P3> p; std::vector<double> w;
        for (size_t j = 0; j < shape.size(); j++) { const double t = 2. * j / (shape.size() - 1) - 1, zz = (flip ? -t : t) * L; p.push_back({x + zz * turn + bend * (1 - t * t), y, zz}); w.push_back(R * shape[j] * (.95 + .1 * r())); } pod(p, w, l || layers < 2 ? k : low, seg); } }
  }
  void bananas() {
    crate(); if (!m.near()) { lid(.08, mine(G_HEAP)); return; } const Mat k = mine(G_FRUIT); const double sh[6] = {.3, .8, 1, 1, .8, .2};
    for (int h = 0; h < 7; h++) { const double cx = -CR_X + .06 + (h % 4) * .12 + (h > 3 ? .06 : 0), cz = h > 3 ? .055 : -.06, y = CR_H * .78 + (h > 3 ? .03 : 0); for (int f = 0; f < 5; f++) { const double a = (f - 2) * .3 + (r() - .5) * .1; std::vector<P3> p; std::vector<double> w; for (int j = 0; j < 6; j++) { const double t = j / 5., q = 2.1 * (t - .5); p.push_back({cx + std::sin(a) * (.02 + .1 * t), y + .055 * std::cos(q) - .01 * std::fabs(f - 2.), cz + .085 * std::sin(q)}); w.push_back(.0165 * sh[j]); } pod(p, w, k, 6); } }
  }
  void leaves() {   // six heads of salad
    crate(); if (!m.near()) { lid(.09, mine(G_HEAP)); return; } const Mat k = mine(G_PETAL), low = mine(G_PETAL, .6);
    for (int h = 0; h < 6; h++) { const P3 c{-CR_X + .085 + (h % 3) * .16 + (r() - .5) * .01, CR_H * .72, h > 2 ? .075 : -.075}; for (int ring = 0; ring < 3; ring++) { const int n = ring == 2 ? 4 : 7; for (int i = 0; i < n; i++) { const double a = 6.2832 * (i + .5 * ring + r() * .3) / n, el = .35 + .42 * ring; const P3 d{std::cos(a) * std::cos(el), std::sin(el), std::sin(a) * std::cos(el)}, up{-std::cos(a) * std::sin(el), std::cos(el), -std::sin(a) * std::sin(el)}; blade(c + P3{0, .012 * ring, 0}, d, up, .088 * (.9 + .25 * r()), .085, .3, ring ? k : low, 3, true); } } }
  }
  void loaves() {
    crate(); if (!m.near()) { lid(.07, mine(G_HEAP)); return; } const Mat k = mine(G_CRUST), low = mine(G_CRUST, .6);
    for (int l = 0; l < 2; l++) for (int i = 0; i < 5 - l; i++) { const double x = (i - (4 - l) / 2.) * .094, y = CR_H * .8 + l * .055; std::vector<P3> p; std::vector<double> w; for (int j = 0; j < 7; j++) { const double t = j / 3. - 1; p.push_back({x + (r() - .5) * .004, y - .01 * t * t, t * .13}); w.push_back(.046 * std::sqrt(std::max(.02, 1 - t * t))); } pod(p, w, l ? k : low, 8); }
  }
  void wine() {   // three flat wooden cases, the top one open with six bottles lying
    for (int c = 0; c < 3; c++) { const double y = .19 * c; const size_t k0 = m.v.size(); if (c < 2) box({0, y + .092, .19}, .25, .09, .165, wood, false, .004); else { for (double s : {-1., 1.}) { box({0, y + .06, .19 + s * .16}, .25, .06, .006, wood, false, .002); box({s * .244, y + .06, .19}, .006, .06, .16, wood); } box({0, y + .006, .19}, .24, .006, .16, wood); } m.turn(k0, (c - 1) * .05); }
    const Mat g = look(G_GLASS, .05, .085, .035), cap = mine(G_FRUIT); for (int i = 0; i < 6; i++) { const double x = -.2 + i * .08; m.lathe({x, .44, .04}, {0, .12, 1}, {{0, 0}, {.003, .034}, {.17, .037}, {.2, .03}, {.225, .015}, {.27, .0145}}, m.near() ? 9 : 5, g, true); pod({{x, .4718, .305}, {x, .4766, .345}}, {.017, .0165}, cap, m.near() ? 7 : 4, false); }
  }
  void card(bool slate) {   // a stick in the crate's front edge, the card leaning back; its two numbers run over its face
    const double w = slate ? .075 : .062, h = slate ? .055 : .043, y0 = .15; const Mat k = mine(slate ? G_SLATE : G_CARD), back = look(G_PLAIN, .8, .78, .7); if (m.near()) m.rod({0, 0, 0}, {0, y0, -.02}, .0035, 4, wood);
    const P3 X{1, 0, 0}, Y = moto::unit({0, 1, -.22}), c{0, y0 + h * .6, -.024}; m.block(c, X, Y, w, h, slate ? .005 : .0012, 0, slate ? wood : back); const P3 n = moto::cross(X, Y), o = c + n * (slate ? .0056 : .0018); const double iw = slate ? w - .009 : w, ih = slate ? h - .009 : h; const uint32_t b = (uint32_t)m.v.size();
    for (int i = 0; i < 4; i++) { const double u = i == 1 || i == 2 ? 1 : -1, v = i > 1 ? 1 : -1; put(o + X * (u * iw) + Y * (v * ih), n, k, .5 - .5 * u, .5 + .5 * v); } tri(b, b + 1, b + 2); tri(b, b + 2, b + 3);   // (whoever reads it from the street has x running to the left)
  }
  void steps() { for (int t = 0; t < 3; t++) { const double y = .16 + .24 * (2 - t), z = .15 + t * .26; if (m.near()) for (int b = 0; b < 3; b++) box({0, y - .012, z + (b - 1) * .084}, PITCH / 2 - .01, .01, .039, wood, false, .002); else box({0, y - .012, z}, PITCH / 2 - .01, .01, .125, wood); for (double q : {-1., 1.}) box({q * (PITCH / 2 - .05), (y - .02) / 2, z}, .014, (y - .02) / 2, .1, wood); if (m.near()) box({0, y - .05, z + .118}, PITCH / 2 - .02, .024, .008, wood, false, .002); } }
  void pail(int k) {
    const Mat z = look(G_PAIL), dark = look(G_PLAIN, .02, .03, .02), st = look(G_LEAF, .2, .36, .13), pe = mine(G_PETAL), lo = mine(G_PETAL, .7), heart = look(G_PLAIN, .12, .07, .03); const bool n = m.near();
    m.lathe({0, 0, 0}, {0, 1, 0}, {{0, .001}, {0, .088}, {.02, .09}, {.25, .118}, {.258, .124}, {.262, .118}, {.245, .112}}, n ? 14 : 7, z); m.lathe({0, .235, 0}, {0, 1, 0}, {{0, .114}, {.001, .001}}, n ? 10 : 5, dark);
    if (!n) { const uint32_t b = (uint32_t)m.v.size(); const Mat q = k == PAIL_SPRAY ? look(G_LEAF, .3, .42, .24) : mine(G_HEAP); const double R[4] = {.1, .17, .16, .04}, Y[4] = {.27, .38, .47, .52}; for (int j = 0; j < 4; j++) for (int s = 0; s < 7; s++) { const double a = 6.2832 * s / 7; put({std::cos(a) * R[j], Y[j], std::sin(a) * R[j]}, moto::unit({std::cos(a), j - .8, std::sin(a)}), j ? q : st, std::fmod(s * .37 + j * .71, 1.), std::fmod(s * .53 + j * .29, 1.)); }
      for (int j = 0; j < 3; j++) for (int s = 0; s < 7; s++) { const uint32_t p = b + (uint32_t)(j * 7 + s), e = b + (uint32_t)(j * 7 + (s + 1) % 7); tri(p, p + 7, e); tri(e, p + 7, e + 7); } return; }
    const int heads = k == PAIL_SUN ? 9 : k == PAIL_TULIP ? 22 : k == PAIL_SPRAY ? 26 : 24;
    for (int i = 0; i < heads; i++) { const double q = std::sqrt((i + .5) / heads), a = i * 2.39996, R = .155 * q, y = .49 - .12 * q * q + (r() - .5) * .05; const P3 h{std::cos(a) * R, y, std::sin(a) * R}, f{std::cos(a) * R * .45, .24, std::sin(a) * R * .45}, d = moto::unit(h - f + P3{h.x * .8, 0, h.z * .8}), u = moto::unit(moto::cross(d, {.3, 0, 1})), w = moto::cross(d, u); m.tube({f, h}, .0028, st, 3);
      const auto round = [&](double b) { return u * std::cos(b) + w * std::sin(b); };
      for (int l = 0; l < (k == PAIL_SPRAY ? 5 : 2); l++) { const double t = .35 + .5 * r(), b = r() * 6.2832; blade(f + (h - f) * t, moto::unit({std::cos(b), .7, std::sin(b)}), moto::unit({-std::cos(b) * .6, 1, -std::sin(b) * .6}), k == PAIL_TULIP ? .13 : .07, k == PAIL_TULIP ? .03 : .036, -.3, st, 2, false); }
      if (k == PAIL_SUN) { for (int p = 0; p < 14; p++) { const P3 e = round(6.2832 * p / 14); blade(h + e * .02, moto::unit(e + d * .25), d, .055, .025, .1, pe, 2, false); } m.lathe(h, d, {{.002, .03}, {.012, .024}, {.014, .001}}, 9, heart); }
      else if (k == PAIL_TULIP) for (int p = 0; p < 6; p++) { const P3 e = round(6.2832 * p / 6 + i); blade(h + e * .006, moto::unit(d + e * (p & 1 ? .32 : .42)), moto::unit(e * -1 + d * .3), .058, .042, .12, p & 1 ? lo : pe, 3, false); }
      else if (k == PAIL_ROUND) { for (int ring = 0; ring < 3; ring++) for (int p = 0; p < 6 - ring; p++) { const P3 e = round(6.2832 * (p + ring * .4) / (6 - ring)); blade(h + e * .004, moto::unit(d * (.25 + .5 * ring) + e), moto::unit(d - e * (.3 + .3 * ring)), .042 - .006 * ring, .038, .55, ring ? pe : lo, 2, false); } }
      else for (int p = 0; p < 7; p++) fruit(h + P3{(r() - .5) * .07, (r() - .3) * .06, (r() - .5) * .07}, .0065, 1, pe, 4, 1, 1.9, false); }
  }
  void books() {   // a trestle table, two open boxes, their books on end
    const double y = .68; for (double q : {-1., 1.}) for (double e : {-1., 1.}) { if (m.near()) m.rod({q * .4 - .06, 0, .25 + e * .17}, {q * .4 + .04, y - .03, .25 + e * .12}, .014, 5, wood); else box({q * .4, y / 2, .25 + e * .15}, .013, y / 2, .013, wood); } box({0, y - .015, .25}, .49, .014, .22, wood, false, .003);
    const Mat sp = mine(G_SPINE), pg = look(G_PLAIN, .72, .67, .55);
    for (double q : {-1., 1.}) { const double cx = q * .245; for (double s : {-1., 1.}) { box({cx, y + .055, .25 + s * .2}, .225, .055, .006, wood, false, .002); box({cx + s * .222, y + .055, .25}, .006, .055, .2, wood); }
      if (!m.near()) { for (double z : {-.1, .1}) { const uint32_t b = (uint32_t)m.v.size(); for (int i = 0; i < 8; i++) for (int j = 0; j < 2; j++) put({cx - .21 + .06 * i, y + .15 + .02 * std::sin(i * 2.), .25 + z + (j - .5) * .14}, {0, 1, 0}, sp, std::fmod(i * .37 + z * 9 + q + 2, 1.), .8); for (uint32_t i = 0; i < 7; i++) { tri(b + i * 2, b + i * 2 + 1, b + i * 2 + 2); tri(b + i * 2 + 2, b + i * 2 + 1, b + i * 2 + 3); } } continue; }
      for (double z : {-.1, .1}) for (double x = cx - .212; x < cx + .2;) { const double t = .006 + .012 * r() * (1 + r()), h = .075 + .045 * r(), a = r(), dz = .066 + .016 * r(); const size_t v0 = m.v.size(); m.block({x + t, y + h, .25 + z}, moto::unit({1, (r() - .5) * .12, 0}), {0, 1, 0}, t, h, dz, 0, sp); for (size_t v = v0; v < m.v.size(); v++) { m.v[v].axle[0] = (float)a; m.v[v].axle[1] = (float)((m.v[v].p[1] - y) / (2 * h)); if (m.v[v].n[1] > .9f) m.v[v].mat = pg; } x += 2 * t + .001; } }
  }
  void spinner() {   // four faces of picture cards about a pole; a card's first number: which picture (64ths) and, inside that, where across it
    m.lathe({0, 0, .28}, {0, 1, 0}, {{0, .001}, {0, .2}, {.012, .2}, {.02, .05}, {.03, .014}}, m.near() ? 14 : 6, metal); m.rod({0, 0, .28}, {0, 1.72, .28}, .014, m.near() ? 8 : 4, metal); const Mat v = mine(G_VIEW);
    for (int f = 0; f < 4; f++) { const double a = f * M_PI / 2 + .5, c = std::cos(a), s = std::sin(a); const auto w = [&](double x, double y, double z) { return P3{x * c + z * s, y, .28 - x * s + z * c}; }; const P3 n{s * .97, .24, c * .97};
      const auto one = [&](double cx, double y, double hw, double h, int id) { const uint32_t b = (uint32_t)m.v.size(); for (int i = 0; i < 4; i++) { const double u = i == 1 || i == 2 ? 1 : 0, q = i > 1 ? 1 : 0; put(w(cx + (u * 2 - 1) * hw, y + q * h, .148 - q * .02), n, v, (id * 4 + .4 + u * 3) / 255., q); } tri(b, b + 1, b + 2); tri(b, b + 2, b + 3); };
      for (int row = 0; row < (m.near() ? 8 : 4); row++) { if (!m.near()) { one(0, .48 + row * .3, .125, .27, f * 7 + row); continue; } const double y = .48 + row * .15; m.rod(w(-.14, y - .006, .15), w(.14, y - .006, .15), .0025, 3, metal); for (int k = 0; k < 2; k++) if (r() > .06) one((k - .5) * .13, y, .059, .112, (int)(r() * 60)); } }
  }
  void rail() {   // tubes, and clothes hung side on
    const double L = .62, H = 1.42, z = .3; if (m.near()) { const Mat tyre = look(G_PLAIN, .06, .06, .06); for (double q : {-1., 1.}) { m.tube({{q * L, 0.05, z}, {q * L, H - .06, z}, {q * (L - .02), H, z}, {q * (L - .08), H + .01, z}}, .013, metal, 7); m.rod({q * L, .06, z - .2}, {q * L, .06, z + .2}, .012, 6, metal); for (double e : {-1., 1.}) m.ball({q * L, .028, z + e * .19}, .027, tyre, 7); } m.rod({-L + .05, H + .01, z}, {L - .05, H + .01, z}, .013, 7, metal); }
    else { for (double q : {-1., 1.}) box({q * L, H / 2, z}, .012, H / 2, .012, metal); box({0, H, z}, L, .012, .012, metal); }
    const Mat c = mine(G_CLOTH); const int n = m.near() ? 17 : 7, R = m.near() ? 6 : 3, S = m.near() ? 10 : 4;
    for (int g = 0; g < n; g++) { const double x = -L + .1 + (2 * L - .2) * g / (n - 1) + (r() - .5) * .02, len = .62 + .38 * r(), a = r(), wide = .2 + .03 * r(), th = (m.near() ? .017 : .05) + .008 * r(), tw = (r() - .5) * .25; const bool dress = len > .85; const uint32_t b = (uint32_t)m.v.size();
      for (int j = 0; j < R; j++) { const double t = (double)j / (R - 1), w = j == 0 ? .05 : wide * (dress ? .72 + .5 * t : .95 + .05 * t), y = H - .055 - (j == 0 ? 0 : j == 1 && R > 3 ? .07 : len * t); for (int s = 0; s < S; s++) { const double f = 6.2832 * s / S, cs = std::cos(f), sn = std::sin(f), fold = 1 + .5 * t * std::sin(s * 2.1 + g * 1.7); put({x + sn * th * fold + cs * w * tw * .4, y, z + cs * w}, moto::unit({sn, .15, cs * .25}), c, a, t); } }
      for (int j = 0; j + 1 < R; j++) for (int s = 0; s < S; s++) { const uint32_t p = b + (uint32_t)(j * S + s), q = b + (uint32_t)(j * S + (s + 1) % S); tri(p, p + (uint32_t)S, q); tri(q, p + (uint32_t)S, q + (uint32_t)S); }
      if (m.near()) m.tube({{x, H - .055, z}, {x, H - .01, z}, {x + .004, H + .03, z}, {x, H + .026, z + .014}}, .0022, metal, 3, 2); }
  }
  void baguettes() {   // a tall basket of long loaves
    const Mat wk = look(G_WOOD, .5, .36, .2), k = mine(G_CRUST), dark = look(G_PLAIN, .03, .02, .015); m.lathe({0, 0, .24}, {0, 1, 0}, {{0, .001}, {0, .15}, {.05, .16}, {.5, .19}, {.52, .2}, {.535, .195}, {.5, .175}}, m.near() ? 14 : 7, wk); m.lathe({0, .46, .24}, {0, 1, 0}, {{0, .175}, {.001, .001}}, 7, dark);
    const int n = m.near() ? 17 : 6; const double sh[6] = {1, 1, 1, .96, .7, .1}; for (int i = 0; i < n; i++) { const double q = std::sqrt((i + .5) / n), a = i * 2.39996, R = .13 * q; const P3 f{std::cos(a) * R * .7, .4, .24 + std::sin(a) * R * .7}, t{std::cos(a) * R * 1.35, .86 + r() * .08, .24 + std::sin(a) * R * 1.35}; std::vector<P3> p; std::vector<double> w; for (int j = 0; j < 6; j++) { p.push_back(f + (t - f) * (j / 5.)); w.push_back(.03 * sh[j] * (m.near() ? 1 : 1.5)); } pod(p, w, k, m.near() ? 7 : 4, false); }
  }
};

inline Piece build(int kind, bool near) {
  Piece m(near); Maker k(m, kind);
  switch (kind) {
    case STAND: k.stand(false, true); break; case STAND_WOOD: k.stand(true, true); break; case SHELF: k.stand(false, false); break; case SHELF_WOOD: k.stand(true, false); break;
    case CRATE_ROUND: k.rounds(.0365, .93, 8, 3, 3); break; case CRATE_BIG: k.rounds(.058, .95, 10, 4, 2); break; case CRATE_SMALL: k.smalls(); break; case CRATE_LONG: k.longs(false); break; case CRATE_FAT: k.longs(true); break; case CRATE_BANANA: k.bananas(); break;
    case CRATE_LEAF: k.leaves(); break; case CRATE_LOAF: k.loaves(); break; case CRATE_WINE: k.wine(); break; case CRATE_EMPTY: k.crate(false, .2); break; case CARD: k.card(false); break; case SLATE: k.card(true); break; case STEPS: k.steps(); break;
    case PAIL_ROUND: case PAIL_TULIP: case PAIL_SUN: case PAIL_SPRAY: k.pail(kind); break; case BOOKS: k.books(); break; case SPINNER: k.spinner(); break; case RAIL: k.rail(); break; case BAGUETTES: k.baguettes(); break;
    default: break;
  }
  return m;
}
}  // namespace goods
}  // namespace geo
