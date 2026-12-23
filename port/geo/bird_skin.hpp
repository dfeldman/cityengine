// bird_skin.hpp — the near look of birds.hpp's birds: body, neck, head, tail and the FOLDED wings as one closed skin with a painted picture (feather by feather), instead of birdkit's
// ball, tube and ball. Legs and the open wings stay birdkit's parts; poses and behaviour stay birds.hpp's. Shape and paint both come from the BirdSpec, so all 30 species get it;
// the pigeon and the gulls have their own numbers (Build). The skin is modelled as the bird STANDS (feet down, head level), metres, origin at the body's centre, +z forward.
// The shader (shaders/bird-skin.gdshaderinc) bends the neck: every vertex carries how much it follows the head. Looked at with tests/bird_view.cpp.
#pragma once
#include "birds.hpp"

namespace geo { namespace birds { namespace skin {
TUNE(int, SKIN_TEX, 512);            // the picture's side, pixels
TUNE(double, SKIN_HEAD, .9);         // birdkit's head balls against ours, all kinds without their own number
TUNE(double, SKIN_BOB, 1.7);         // the walking head's stroke against birdkit's
TUNE(double, PUFF_DOWN, .065); TUNE(double, PUFF_BACK, .008);   // a puffed-up bird draws its head in, x length
TUNE(double, FEATHER_DARK, .11); TUNE(double, FEATHER_RIM, .06);   // the shade under a feather's tip, and its paler edge
TUNE(double, PALE_WING, .86);          // the grey pigeon's wing in full sun came out white
TUNE(double, SKIN_PECK_DEEP, .02);   // the bill goes this far below a clean touch, x length

struct Build {   // what differs in shape, in lengths of the bird
  double head = SKIN_HEAD, up = 0, fwd = 0;   // head size against headR; where the head stands against headAt
  double neckLo = .92, neckHi = .80;          // neck half thickness: at its foot against the breast's, at its top against the head's
  double breast = 1.0, wingOut = 1.05, tailW = .6, headLong = 1.3, brow = 0;
  bool sheen = false, cere = false; int pattern = 0;   // 1 two bars, 2 chequers, 3 plain dark, 4 pale (pigeons)
};
inline Build buildOf(const BirdSpec& s) {
  Build b; const std::string& k = s.key;
  if (k.rfind("pigeon", 0) == 0) { b.head = .66; b.up = .135; b.fwd = -.035; b.neckLo = .86; b.neckHi = .92; b.tailW = .62; b.headLong = 1.36; b.sheen = b.cere = true; b.pattern = k == "pigeonChecker" ? 2 : k == "pigeonDark" ? 3 : k == "pigeonPale" ? 4 : 1; }
  else if (k == "woodPigeon" || k == "dove" || k == "mourningDove") { b.head = .7; b.up = .10; b.neckHi = .9; b.headLong = 1.36; b.sheen = k == "woodPigeon"; b.cere = true; }
  else if (k.rfind("gull", 0) == 0 || k.rfind("bhGull", 0) == 0) { b.head = .86; b.up = .055; b.fwd = .01; b.neckHi = .86; b.headLong = 1.42; b.tailW = .5; b.brow = .5; }
  else if (k == "crow" || k == "raven" || k == "jackdaw") { b.head = .8; b.up = .05; b.neckHi = .9; b.headLong = 1.35; b.sheen = false; }
  else if (k == "starling") b.sheen = true;
  return b;
}

struct Skin { std::vector<float> pos, nrm, uv, col; std::vector<uint32_t> idx; std::array<double, 3> headRest{}; };   // col: follows the head, is a folded wing, light from the sky, 1
// where the pieces lie in the picture: u0 v0 u1 v1
constexpr double UV_BODY[4] = {0, 0, 1, .46}, UV_WING[4] = {0, .47, 1, .80}, UV_HEAD[4] = {0, .81, .5, 1}, UV_TAIL[4] = {.51, .81, .78, 1}, UV_BILL[4] = {.79, .81, .88, 1}, UV_EYE[4] = {.89, .81, 1, .92}, UV_CERE[4] = {.89, .93, 1, 1};
inline double tableAt(const double (*T)[2], int n, double x) { if (x <= T[0][0]) return T[0][1]; for (int i = 1; i < n; i++) if (x <= T[i][0]) { const double t = (x - T[i - 1][0]) / (T[i][0] - T[i - 1][0]); return gm::mixc({T[i - 1][1], 0, 0}, {T[i][1], 0, 0}, t * t * (3 - 2 * t) * .5 + t * .5)[0]; } return T[n - 1][1]; }

/** the line through the bird, tail root to the top of the neck: where it is, how thick, which way across is "up" */
struct Line {
  Dims d; Build b; double L = 0, bl = 0, st = 0; std::array<double, 3> head{};
  explicit Line(const BirdSpec& s) : d(dims(s)), b(buildOf(s)) { L = s.length; bl = s.shape.bodyLen * L; st = s.shape.stance; head = {0, d.headAt[1] + b.up * L, d.headAt[2] + b.fwd * L}; }
  struct At { double z, y, nz, ny, h, w; };
  static constexpr double NECK = .66;   // from here on (0 tail .. 1 head) it is neck
  /** thickness of the trunk, a: -1 tail root .. 1 breast */
  double fat(double a) const { static const double T[][2] = {{-1, .20}, {-.86, .37}, {-.64, .60}, {-.36, .82}, {-.05, .96}, {.22, 1}, {.45, .95}, {.62, .82}}; return tableAt(T, 8, a); }
  At trunk(double a) const { const double c = std::cos(st), s = std::sin(st), x = a * bl * .56, sag = -.10 * d.bodyRy * (1 - a * a); return {x * c - sag * s, x * s + sag * c, -s, c, d.bodyRy * fat(a) * b.breast * .92, d.bodyRx * fat(a) * .96}; }
  At at(double t) const {
    if (t <= NECK) return trunk(-1 + 1.52 * t / NECK);
    const At f = trunk(.52); const double k = (t - NECK) / (1 - NECK), r = d.headR * b.head, tz = head[2] - r * .25, ty = head[1] - r * .25;
    const double c = std::cos(st), s = std::sin(st), len = std::hypot(tz - f.z, ty - f.y) * 1.05, o0z = c * len, o0y = s * len, o1z = .12 * len, o1y = len * .95;   // a curve: leaves along the back, arrives upright
    const double k2 = k * k, k3 = k2 * k, h00 = 2 * k3 - 3 * k2 + 1, h10 = k3 - 2 * k2 + k, h01 = -2 * k3 + 3 * k2, h11 = k3 - k2;
    At q; q.z = f.z * h00 + o0z * h10 + tz * h01 + o1z * h11; q.y = f.y * h00 + o0y * h10 + ty * h01 + o1y * h11;
    const double up = st + (1.15 - st) * gm::ss(0, 1, k); q.nz = -std::sin(up); q.ny = std::cos(up);
    const double e = std::pow(1 - k, 1.35); q.h = r * b.neckHi * (1 - e) + f.h * (k < .02 ? 1 : 1) * e; q.w = r * b.neckHi * .94 * (1 - e) + f.w * e; return q;
  }
};

namespace detail {
struct Mesh {
  std::vector<std::array<double, 3>> p; std::vector<std::array<double, 2>> uv; std::vector<std::array<double, 3>> c; std::vector<uint32_t> i;
  uint32_t v(double x, double y, double z, double u, double w, double head, double wing, double sky) { p.push_back({x, y, z}); uv.push_back({u, w}); c.push_back({head, wing, sky}); return (uint32_t)p.size() - 1; }
  void quad(uint32_t a, uint32_t b, uint32_t d, uint32_t e) { i.insert(i.end(), {a, b, d, a, d, e}); }
};
inline double U(const double* r, double u) { const double m = 1.5 / 512; return r[0] + m + (r[2] - r[0] - 2 * m) * u; }
inline double V(const double* r, double v) { const double m = 1.5 / 512; return r[1] + m + (r[3] - r[1] - 2 * m) * v; }
}

/** `fine` 1 near, .5 far */
inline Skin skinOf(const BirdSpec& s, double fine = 1) {
  using namespace detail; const Line ln(s); const Dims& d = ln.d; const Build& b = ln.b; const double L = ln.L; Mesh m;
  const int RN = std::max(9, (int)std::lround(26 * fine)), SG = 2 * std::max(4, (int)std::lround(10 * fine));
  { // trunk and neck: a ring's first vertex is the belly's line, half way round the back's; both sides share the picture
    std::vector<uint32_t> ring[2];
    for (int r = 0; r <= RN; r++) { const double t = (double)r / RN; const Line::At a = ln.at(t); ring[r & 1].clear();
      const double w = t < Line::NECK * .93 ? 0 : gm::ss(Line::NECK * .93, .97, t);
      for (int k = 0; k < SG; k++) { const double f = 2 * M_PI * k / SG, sv = k <= SG / 2 ? 2.0 * k / SG : 2 - 2.0 * k / SG, x = std::sin(f) * a.w, o = -std::cos(f) * a.h * (std::cos(f) > 0 ? 1.0 : .97);
        ring[r & 1].push_back(m.v(x, a.y + a.ny * o, a.z + a.nz * o, U(UV_BODY, t), V(UV_BODY, sv), w, 0, .5 + .5 * sv)); }
      if (r) for (int k = 0; k < SG; k++) m.quad(ring[(r + 1) & 1][(size_t)k], ring[r & 1][(size_t)k], ring[r & 1][(size_t)((k + 1) % SG)], ring[(r + 1) & 1][(size_t)((k + 1) % SG)]); } }
  const double r = d.headR * b.head; const auto& H = ln.head;
  { // the head: longer than high, flat brow, narrow toward the bill
    const int hr = std::max(6, (int)std::lround(12 * fine)), hs = 2 * std::max(4, (int)std::lround(8 * fine)); std::vector<uint32_t> q[2];
    for (int k = 0; k <= hr; k++) { const double th = M_PI * k / hr, uz = -std::cos(th), ur = std::sin(th); q[k & 1].clear();
      for (int j = 0; j < hs; j++) { const double f = 2 * M_PI * j / hs, sv = j <= hs / 2 ? 2.0 * j / hs : 2 - 2.0 * j / hs, ux = std::sin(f) * ur, uy = -std::cos(f) * ur, front = gm::ss(.15, 1, uz);
        const double x = ux * r * .88 * (1 - .28 * front), y = uy * r * (uy > 0 ? 1 - (.16 + .1 * b.brow) * front : 1 - .12 * front) - front * r * .10, z = uz * r * b.headLong * (uz > 0 ? .92 : .86);
        q[k & 1].push_back(m.v(x, H[1] + y, H[2] + z, U(UV_HEAD, (double)k / hr), V(UV_HEAD, sv), 1, 0, .6 + .4 * sv)); }
      if (k) for (int j = 0; j < hs; j++) m.quad(q[(k + 1) & 1][(size_t)j], q[k & 1][(size_t)j], q[k & 1][(size_t)((j + 1) % hs)], q[(k + 1) & 1][(size_t)((j + 1) % hs)]); }
    const double ez = r * b.headLong * .30, ey = r * .20, ex = r * .775, er = r * EYE_R * 1.02;   // eyes: low domes, a ring and a pupil painted on
    for (double sd : {1.0, -1.0}) { const int es = fine > .8 ? 10 : 6; const uint32_t c = m.v(sd * (ex + er * .42), H[1] + ey, H[2] + ez, (UV_EYE[0] + UV_EYE[2]) / 2, (UV_EYE[1] + UV_EYE[3]) / 2, 1, 0, 1); uint32_t first = 0, last = 0;
      for (int k = 0; k <= es; k++) { const double f = 2 * M_PI * k / es, cu = (UV_EYE[2] - UV_EYE[0]) * .46, cv = (UV_EYE[3] - UV_EYE[1]) * .46; const uint32_t v = k == es ? first : m.v(sd * (ex - er * .35 - std::fabs(std::cos(f)) * er * .1), H[1] + ey + std::sin(f) * er, H[2] + ez + std::cos(f) * er, (UV_EYE[0] + UV_EYE[2]) / 2 + std::cos(f) * cu, (UV_EYE[1] + UV_EYE[3]) / 2 + std::sin(f) * cv, 1, 0, 1); if (!k) first = v; else m.i.insert(m.i.end(), {c, last, v}); last = v; } }
    const double bl = s.shape.beakLen * L, bw = s.shape.beakW * L * (b.cere ? 1.0 : .95), hook = s.shape.beakHook, z0 = r * b.headLong * .74, y0 = -r * .16;   // the bill
    const double B[5][3] = {{0, 0, 1.15}, {.25, -.01, .92}, {.55, -.035, .72}, {.84, -.08 - hook * .12, .5}, {1.06, -.10 - hook * .42, .04}}; const int bs = 8; std::vector<uint32_t> g[2];
    for (int k = 0; k < 5; k++) { g[k & 1].clear(); for (int j = 0; j < bs; j++) { const double f = 2 * M_PI * j / bs; g[k & 1].push_back(m.v(std::sin(f) * bw * B[k][2] * .82, H[1] + y0 + B[k][1] * bl + std::cos(f) * bw * B[k][2] * 1.12, H[2] + z0 + B[k][0] * (bl + r * .12), U(UV_BILL, .5 + .5 * std::sin(f) * .9), V(UV_BILL, std::min(1.0, k / 4.0)), 1, 0, .9)); }
      if (k) for (int j = 0; j < bs; j++) m.quad(g[(k + 1) & 1][(size_t)j], g[k & 1][(size_t)j], g[k & 1][(size_t)((j + 1) % bs)], g[(k + 1) & 1][(size_t)((j + 1) % bs)]); }
    if (b.cere) for (double sd : {1.0, -1.0}) { const uint32_t base = (uint32_t)m.p.size(); for (int a = 0; a <= 3; a++) for (int k = 0; k <= 5; k++) { const double t = M_PI * a / 3, f = 2 * M_PI * k / 5; m.v(sd * bw * .42 + std::sin(t) * std::cos(f) * bw * .5, H[1] + y0 + bw * .95 + std::sin(t) * std::sin(f) * bw * .42, H[2] + z0 + bl * .14 + std::cos(t) * bw * .85, (UV_CERE[0] + UV_CERE[2]) / 2, (UV_CERE[1] + UV_CERE[3]) / 2, 1, 0, 1); }   // the white swelling over a pigeon's bill
      for (int a = 0; a < 3; a++) for (int k = 0; k < 5; k++) { const uint32_t o = base + (uint32_t)(a * 6 + k); m.quad(o, o + 6, o + 7, o + 1); } } }
  const double c = std::cos(ln.st), sn = std::sin(ln.st); const auto place = [&](double x, double a, double up) { return std::array<double, 3>{x, a * sn + up * c, a * c - up * sn}; };   // trunk's own axes: a along, up across
  const double root = -ln.bl * .50, tl = s.shape.tailLen * L, tw = s.shape.tailW * L * b.tailW;
  { // the folded tail: a flat closed fan, a little lower than the back
    const int ta = std::max(3, (int)std::lround(6 * fine)); const uint32_t base = (uint32_t)m.p.size();
    for (int side = 0; side < 2; side++) for (int k = 0; k <= 5; k++) for (int j = 0; j <= ta; j++) { const double f = k / 5.0, ac = 2.0 * j / ta - 1, w = (d.bodyRx * .50) * (1 - f) + tw * f, th = L * (.034 * (1 - f) + .006) * (1 - ac * ac * .8), dr = -L * .028 * f; const double e = f * (1 - s.shape.tailRound * .22 * ac * ac);
      const auto q = place(ac * w, root + L * .04 - (tl + L * .04) * e, (side ? -th : th) - d.bodyRy * .10 + dr - ac * ac * L * .012); m.v(q[0], q[1], q[2], U(UV_TAIL, .5 + .5 * ac), V(UV_TAIL, f), 0, 0, side ? .35 : 1); }
    for (int side = 0; side < 2; side++) for (int k = 0; k < 5; k++) for (int j = 0; j < ta; j++) { const uint32_t o = base + (uint32_t)(side * 6 * (ta + 1) + k * (ta + 1) + j), n = (uint32_t)ta + 1; if (side) m.quad(o, o + 1, o + n + 1, o + n); else m.quad(o, o + n, o + n + 1, o + 1); } }
  { // the folded wings: a shell over the flank from the shoulder to past the rump, its edges tucked into the body
    const double wl = std::min(1.0, s.shape.wingReach), a0 = .40, a1 = (root - tl * std::min(1.12, .30 + .62 * wl * (s.shape.wingReach > 1 ? s.shape.wingReach : 1)) ) / (ln.bl * .56);   // front and tip along the trunk
    const int wu = std::max(8, (int)std::lround(20 * fine)), wv = std::max(4, (int)std::lround(9 * fine));
    static const double TOP[][2] = {{0, .62}, {.12, .36}, {.3, .22}, {.55, .12}, {.75, .05}, {1, .02}}, BOT[][2] = {{0, 1.05}, {.10, 1.55}, {.25, 2.02}, {.42, 2.05}, {.6, 1.85}, {.75, 1.72}, {1, 1.62}};   // angle from the back's line, front to tip
    for (double sd : {1.0, -1.0}) { const uint32_t base = (uint32_t)m.p.size();
      for (int k = 0; k <= wu; k++) for (int j = 0; j <= wv; j++) { const double u = (double)k / wu, v = (double)j / wv, a = a0 + (a1 - a0) * u, x = a * ln.bl * .56, ph = tableAt(TOP, 6, u) + (tableAt(BOT, 7, u) - tableAt(TOP, 6, u)) * v;
        const double tip = gm::ss(.50, .92, u), fat = std::max(ln.fat(a), .02), hh = d.bodyRy * .92 * b.breast * fat * (1 - tip) + tip * L * (.052 - .034 * gm::ss(.75, 1, u)), ww = d.bodyRx * .96 * fat * (1 - tip) + tip * L * (.068 - .046 * gm::ss(.75, 1, u)), cy = -.10 * d.bodyRy * (1 - std::min(1.0, a * a)) - tip * d.bodyRy * .02;
        const double edge = std::min({v / .10, (1 - v) / .16, u / .10, 1.0}), out = (b.wingOut - .10) + .10 * std::sqrt(std::max(0.0, edge)) + (1 - tip) * .035 * std::sin(M_PI * v);
        const auto q = place(sd * std::sin(ph) * ww * out, x, cy + std::cos(ph) * hh * out + (edge < .5 && v > .5 ? -.0 : 0)); m.v(q[0], q[1], q[2], U(UV_WING, u), V(UV_WING, v), 0, 1, 1 - .35 * v * v); }
      for (int k = 0; k < wu; k++) for (int j = 0; j < wv; j++) { const uint32_t o = base + (uint32_t)(k * (wv + 1) + j), n = (uint32_t)wv + 1; if (sd > 0) m.quad(o, o + 1, o + n + 1, o + n); else m.quad(o, o + n, o + n + 1, o + 1); } } }
  Skin out; out.headRest = {H[0], H[1], H[2]}; std::vector<std::array<double, 3>> n(m.p.size(), {0, 0, 0});
  for (size_t t = 0; t < m.i.size(); t += 3) { const auto &A = m.p[m.i[t]], &B = m.p[m.i[t + 1]], &C = m.p[m.i[t + 2]]; const double e[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]}, f[3] = {C[0] - A[0], C[1] - A[1], C[2] - A[2]}, q[3] = {e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]}; for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) n[m.i[t + (size_t)k]][(size_t)j] += q[j]; }
  for (size_t v = 0; v < m.p.size(); v++) { const double l = std::max(1e-12, std::sqrt(n[v][0] * n[v][0] + n[v][1] * n[v][1] + n[v][2] * n[v][2])); for (int k = 0; k < 3; k++) { out.pos.push_back((float)m.p[v][(size_t)k]); out.nrm.push_back((float)(n[v][(size_t)k] / l)); out.col.push_back((float)m.c[v][(size_t)k]); } out.col.push_back(1); out.uv.push_back((float)m.uv[v][0]); out.uv.push_back((float)m.uv[v][1]); }
  out.idx = m.i; return out;
}

/** the picture: display colours, and in alpha how much the feathers shimmer (0 none .. 1 a pigeon's neck) */
inline std::vector<uint8_t> paintOf(const BirdSpec& s, int N = SKIN_TEX) {
  using namespace gm; const Plumage& C = s.colours; const Build b = buildOf(s); const auto H = [](const std::string& a, const std::string& o) { return hexRgb(a.empty() ? o : a); };
  const RGB head = hexRgb(C.head), neck = hexRgb(C.neck), back = hexRgb(C.back), breast = hexRgb(C.breast), belly = hexRgb(C.belly), wing = shade(hexRgb(C.wing), b.pattern == 1 ? PALE_WING : 1), prim = hexRgb(C.primaries), cheek = H(C.cheek, C.head), nape = H(C.nape, C.head), tail = hexRgb(C.tail), tip = H(C.tailTip, C.tail), bill = hexRgb(C.beak), spot = H(C.beakSpot, C.beak), eye = hexRgb(C.eye);
  const auto has = [](const std::string& q) { return !q.empty(); }; const RGB stripe = H(C.eyeStripe, C.head), collar = H(C.collar, C.neck), bib = H(C.bib, C.breast), streak = H(C.streak, C.back), bar = H(C.wingBar, C.wing), trail = H(C.trailing, C.wing), mirror = H(C.mirrors, C.wing), white{.93, .92, .90};
  // rows of feathers, each lying over the next: which feather, how far along it, how far from its shaft
  struct F { double along, off; int row, col; }; const auto feather = [](double a, double q) { int r = (int)std::floor(a); double fa = a - r, y = q + .5 * (r & 1); int c = (int)std::floor(y); double fy = y - c - .5; const double tipAt = 1 - 1.5 * fy * fy; if (fa > tipAt) { r++; y = q + .5 * (r & 1); c = (int)std::floor(y); fy = y - c - .5; return F{std::max(0.0, fa - .8) * .5, std::fabs(fy) * 2, r, c}; } return F{fa / tipAt, std::fabs(fy) * 2, r, c}; };
  const auto plume = [&](const RGB& c, const F& f, double k) { const double low = FEATHER_DARK * (1 - ss(0, .30, f.along)), rim = FEATHER_RIM * ss(.80, .97, f.along), one = .05 * hash3(f.row * .37, f.col * .73, 1.7); return shade(c, 1 + k * (rim - low + one)); };
  std::vector<uint8_t> px((size_t)N * (size_t)N * 4);
  const auto in = [](const double* r, double u, double v) { return u >= r[0] - .004 && u <= r[2] + .004 && v >= r[1] - .004 && v <= r[3] + .004; };
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { const double u = (x + .5) / N, v = (y + .5) / N; RGB c{.5, .5, .5}; double sheen = 0; const auto rel = [&](const double* r) { return std::array<double, 2>{std::max(0.0, std::min(1.0, (u - r[0]) / (r[2] - r[0]))), std::max(0.0, std::min(1.0, (v - r[1]) / (r[3] - r[1])))}; };
    const double grain = hash3(x * .131, y * .173, 3.1);
    if (in(UV_BODY, u, v)) { const auto q = rel(UV_BODY); const double t = q[0], k = q[1], up = -std::cos(M_PI * k), side = std::sin(M_PI * k); const bool isNeck = t > Line::NECK; const double nk = std::max(0.0, (t - Line::NECK) / (1 - Line::NECK));
      c = belly; c = mixc(c, breast, ss(.40, .58, t) * (1 - ss(.55, 1.05, up))); c = mixc(c, back, ss(.05, .45, up) * (1 - ss(.0, .5, nk) * .5)); if (b.pattern == 1 || b.pattern == 2) c = mixc(c, {.80, .82, .84}, ss(.36, .22, t) * ss(.05, .14, t) * ss(0, .4, up) * .45);   // a pigeon's pale rump
      c = mixc(c, neck, ss(.62, .74, t)); c = mixc(c, mixc(head, nape, ss(-.2, .4, up)), ss(.62, .90, nk));
      if (has(C.collar)) c = mixc(c, collar, (1 - ss(.10, .20, std::fabs(nk - .52))) * ss(-.1, .4, up)); if (has(C.bib)) c = mixc(c, bib, ss(.60, .70, t) * ss(.0, -.45, up));
      const double cells = isNeck ? 34 : 22; const F f = feather((1 - t) * cells, k * (isNeck ? 15 : 13)); if (has(C.streak)) c = mixc(c, streak, ss(0, .4, up) * (1 - ss(.25, .55, f.off)) * .75); c = plume(c, f, isNeck ? .55 : .75);
      if (b.sheen) sheen = ss(.58, .72, t) * (1 - ss(.60, .93, nk)) * (.8 + .2 * hash3(f.row * .31, f.col * .57, 9)); (void)side; }
    else if (in(UV_WING, u, v)) { const auto q = rel(UV_WING); const double t = q[0], k = q[1];   // t: shoulder to tip, k: back to flank
      const bool far = t > .60; const double grow = std::pow(t, 1.0 / 1.25); const F f = far ? feather((t - .60) * 5.0 + k * .8, k * 6.5) : feather(grow * 13, k * (9 - 3 * t)); c = mixc(wing, back, ss(.20, .02, k) * ss(.5, .3, t) * .8);
      const double pr = ss(.64, .72, t + (k - .5) * .10); const double slant = t + (k - .5) * .16;   // bars run from the back down and forward
      if (b.pattern == 1 || (b.pattern == 2) || (b.pattern == 0 && has(C.wingBar)) || b.pattern == 4) for (double at : {.40, .555}) c = mixc(c, bar, (1 - ss(.026, .040, std::fabs(slant - at - .004 * std::sin(k * 40)))) * ss(.08, .22, k));
      if (b.pattern == 2) c = mixc(c, bar, (t < .56 ? 1 : 0) * ss(.08, .16, t) * ss(.30, .42, f.along) * (1 - ss(.58, .74, f.off + .35 * (f.along - .5))) * (hash3(f.row * .7, f.col * 1.3, 5) > -.75 ? 1 : 0));   // chequers: a dark mark in each covert
      if (has(C.streak)) c = mixc(c, streak, (1 - ss(.3, .6, f.off)) * .7 * (1 - pr)); if (has(C.trailing)) c = mixc(c, trail, (1 - ss(.018, .034, std::fabs(slant - .63))) * ss(.0, .1, k));
      c = mixc(c, prim, pr); if (has(C.mirrors)) for (double at : {.80, .87, .94}) c = mixc(c, mirror, 1 - ss(.010, .018, std::hypot(t - at, (k - .45) * .35))); c = plume(c, f, far ? 1.25 : 1); if (!far) c = shade(c, 1 - .05 * (1 - ss(0, .10, f.off))); if (b.pattern == 3 && t < .6) sheen = .12; if (s.key == "starling") sheen = .25;
      c = shade(c, 1 - .28 * ss(.93, 1, k)); }
    else if (in(UV_HEAD, u, v)) { const auto q = rel(UV_HEAD); const double th = M_PI * q[0], f = M_PI * q[1], uz = -std::cos(th), uy = -std::cos(f) * std::sin(th), ux = std::sin(f) * std::sin(th); c = head; c = mixc(c, cheek, ss(.35, .75, ux) * (1 - ss(.05, .4, uy))); c = mixc(c, nape, ss(.1, -.55, uz) * ss(-.35, .15, uy)); if (has(C.eyeStripe)) c = mixc(c, stripe, (1 - ss(.08, .2, std::fabs(uy - .3 - uz * .1))) * ss(.45, -.1, uz) * ss(.4, .7, ux));
      if (has(C.bib)) c = mixc(c, bib, ss(-.25, -.6, uy) * ss(-.1, .35, uz)); c = shade(c, 1 + .05 * grain); const double er = std::hypot((uz - .33) * 1.25, (uy - .20)); c = shade(c, 1 - .30 * (1 - ss(.19, .30, er))); }   // darker round the eye
    else if (in(UV_TAIL, u, v)) { const auto q = rel(UV_TAIL); c = mixc(tail, tip, ss(.74, .80, q[1])); if (b.pattern) c = mixc(c, shade(tail, 1.12), ss(.965, .985, q[1])); const double fe = std::fabs(std::fmod(q[0] * 6 + .5, 1.0) - .5) * 2; c = shade(c, 1 - .22 * (1 - ss(0, .16, fe)) + .05 * grain); }
    else if (in(UV_BILL, u, v)) { const auto q = rel(UV_BILL); c = shade(mixc(bill, spot, has(C.beakSpot) ? ss(.60, .68, q[1]) * ss(.92, .86, q[1]) * ss(.55, .75, std::fabs(q[0] * 2 - 1)) : 0), 1 - .15 * ss(.6, 1, q[1])); }
    else if (in(UV_EYE, u, v)) { const auto q = rel(UV_EYE); const double r = std::hypot(q[0] - .5, q[1] - .5) * 2 / .92; c = mixc(mixc({.03, .03, .03}, eye, ss(.42, .52, r)), {.16, .14, .13}, ss(.80, .92, r)); const double g = std::hypot(q[0] - .60, q[1] - .64); c = mixc({1, 1, 1}, c, ss(.05, .09, g)); }
    else if (in(UV_CERE, u, v)) c = white;
    uint8_t* o = px.data() + ((size_t)y * (size_t)N + (size_t)x) * 4; for (int k = 0; k < 3; k++) o[k] = (uint8_t)std::lround(255 * std::max(0.0, std::min(1.0, c[(size_t)k] * (1 + .025 * grain)))); o[3] = (uint8_t)std::lround(255 * std::max(0.0, std::min(1.0, sheen))); }
  return px;
}

/** birdkit's leg is a peg: this one has a feathered thigh, a scaled shank and toes with claws. Same frame: the hip at 0, the foot at -Dims::leg */
TUNE(double, SHANK, .0085); TUNE(double, THIGH, .030);
inline PartGeometry legOf(const BirdSpec& s) {
  gm::Builder b; const Dims d = dims(s); const double L = s.length, foot = -d.leg, toe = TOE * L * .95, r = std::max(.0011, SHANK * L * (s.shape.legLen > .2 ? .8 : 1)), thigh = std::min(.62 * d.leg, d.bodyRy * .62 + .015 * L); const RGB legs = hexRgb(s.colours.legs), fluff = hexRgb(s.colours.belly), claw = gm::shade(legs, .35);
  b.ellipsoid(0, -thigh * .45, 0, THIGH * L, thigh * .62, THIGH * L * 1.25, 8, 5, [&](double, double, double) { return fluff; }); b.rod({0, -thigh * .8, 0}, {0, foot + r, 0}, r, legs);
  for (double a : {-.55, 0.0, .55}) { const double x = std::sin(a), z = std::cos(a), l = a == 0 ? toe * 1.12 : toe; b.rod({0, foot + r * 1.1, 0}, {x * l * .8, foot + r * .6, z * l * .8}, r * .8, legs); b.rod({x * l * .8, foot + r * .6, z * l * .8}, {x * l, foot + r * .2, z * l}, r * .4, claw); }
  b.rod({0, foot + r * 1.1, 0}, {0, foot + r * .5, -toe * .5}, r * .7, legs); return b.done();
}

/** what the shader needs a bird, a frame: the matrix of the trunk, and where the head goes against how it rests */
struct Bend { M4 at; float dy = 0, dz = 0, pitch = 0, yaw = 0, puff = 0; bool open = false; };
inline Bend bendOf(const Line& ln, const Pose& p, double stance) {
  Bend o; const Dims& d = ln.d; const M4 root = chain({scaleM(p.size, p.size, p.size), rotY(p.heading), translate(p.x, p.y, p.z)});
  const double tilt = stance * p.open * .7 + p.pitch + p.peck * PECK_BODY, Y = d.bodyY + p.lift; o.at = chain({rotX(tilt), translate(0, Y, 0), root});   // (the skin stands with its stance already in it)
  const double r = d.headR * ln.b.head, low = d.beak * jsSin(PECK_PITCH) + r * .55 - SKIN_PECK_DEEP * ln.L, back = ln.b.up * ln.L * p.open;   // in the air the neck is stretched forward, not up
  const double hy = lerp(ln.head[1] + Y - back - p.puff * PUFF_DOWN * ln.L, low, p.peck), hz = lerp(ln.head[2] + p.bob * SKIN_BOB + back * .8 - p.puff * PUFF_BACK * ln.L, ln.head[2] + d.bodyRz * PECK_FWD * 1.2, p.peck);
  const double c = std::cos(tilt), s = std::sin(tilt), y = hy - Y; o.dy = (float)(y * c + hz * s - ln.head[1]); o.dz = (float)(-y * s + hz * c - ln.head[2]);   // into the tilted trunk's axes
  o.pitch = (float)(p.peck * PECK_PITCH - tilt); o.yaw = (float)p.look; o.puff = (float)p.puff; o.open = p.open > .05; return o;
}
}}}
