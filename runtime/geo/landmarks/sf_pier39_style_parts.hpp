// landmarks/sf/pier39-style.ts — the 17 style buildings (pier39A..Q, AtmBooth, FogHarbor: pier39Building + drawBuilding and its
// helpers) and the three pier39Galleries* parts (galleries, stairs, furniture, the cycle lane). Line-by-line; `// pier39-style.ts:N`.
// sign() is a documented no-op (signage.hpp): every sign() call, the shop-name boards (pois, words) and the sign lift are left as
// comments. The data tables are generated (sf_pier39_style_data.hpp, runtime/tools/gen-pier39-style-data.ts). (agent sfP21)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "tower.hpp"
#include "signage.hpp"
#include "sf_wharf_kit.hpp"
#include "sf_pier39_style_data.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "../js_tan.hpp"
#include "../js_atrig.hpp"

namespace geo {
namespace sf_pier39_style_ts {

using sf_wharf_kit::tube;
namespace P39 = ::geo::sf_pier39_style_ts;

// pier39-style.ts:43
inline double WT() { return surfaceTag("clapboard"); }
inline double GT() { return surfaceTag("glass"); }
inline double MT() { return surfaceTag("metal"); }
inline double TT() { return surfaceTag("tile"); }
inline double ST() { return surfaceTag("stucco"); }
// pier39-style.ts:44
inline double p39hash(double a, double b) { const double h = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return h - std::floor(h); }

constexpr double P39_G = 4.2;  // :47
constexpr double U = 3.4;      // :48

// pier39-style.ts:51-57
constexpr Rgb WHITE{0.93, 0.92, 0.88}, CREAM{0.9, 0.86, 0.72}, INK{0.13, 0.13, 0.15};
constexpr Rgb BROWN_D{0.33, 0.25, 0.19}, BROWN{0.45, 0.35, 0.26}, TAN{0.7, 0.58, 0.43}, SILVER{0.56, 0.53, 0.48};
constexpr Rgb GREY{0.66, 0.66, 0.65}, PALEBLUE{0.6, 0.72, 0.82}, GREYBLUE{0.47, 0.55, 0.62}, REDBROWN{0.5, 0.24, 0.17};
constexpr Rgb BUTTER{0.9, 0.82, 0.52}, NAVY{0.12, 0.17, 0.33}, BLUE{0.13, 0.36, 0.68}, RED{0.74, 0.15, 0.13};
constexpr Rgb GREEN{0.13, 0.4, 0.26}, TEAL{0.1, 0.52, 0.55}, YELLOW{0.93, 0.74, 0.14}, PINK{0.92, 0.62, 0.72};
constexpr Rgb LAVENDER{0.66, 0.56, 0.8}, PURPLE{0.42, 0.24, 0.52}, GOLD{0.86, 0.68, 0.26}, SHINGLE{0.35, 0.36, 0.38};
constexpr Rgb GLASS{0.24, 0.27, 0.29}, SHOPGLASS{0.5, 0.48, 0.4};

// pier39-style.ts:264
struct Poi { std::string name; double t; int lvl; };
struct Ed {
  int i; P2 a, b; double L, tx, tz, nx, nz;
  char kind;        // 's' | 'w' | 'h'
  std::string gal;  // '' | 'g' | 't'
  std::vector<Poi> pois;
};
// pier39-style.ts:296 the `^(.*)@([\d.]+)\^(\d)$` match of a poi string: name@t^lvl, else { name: s, t: 0.5, lvl: 0 }
inline Poi parsePoi(const std::string& s) {
  const size_t n = s.size();
  if (n >= 4 && s[n - 2] == '^' && s[n - 1] >= '0' && s[n - 1] <= '9') {
    for (size_t at0 = n - 2; at0-- > 0;) {
      if (s[at0] != '@') continue;
      bool ok = at0 + 1 < n - 2;
      for (size_t k = at0 + 1; k < n - 2 && ok; k++) if (!((s[k] >= '0' && s[k] <= '9') || s[k] == '.')) ok = false;
      if (ok) return {s.substr(0, at0), std::strtod(s.substr(at0 + 1, n - 2 - (at0 + 1)).c_str(), nullptr), s[n - 1] - '0'};
    }
  }
  return {s, 0.5, 0};
}
// JS String.length: UTF-16 code units of a UTF-8 string
inline double p39len16(const std::string& s) {
  double n = 0;
  for (const unsigned char ch : s) { if ((ch & 0xC0) != 0x80) n += ch >= 0xF0 ? 2 : 1; }
  return n;
}
struct EdgesOf { Ring ring; std::vector<Ed> eds; };

// pier39-style.ts:273
inline EdgesOf edgesOf(const Fit& fit, long long id) {
  const Ring ring = fit.ring ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};
  const size_t N = ring.size();
  double area = 0;
  for (size_t i = 0; i < N; i++) { const P2 p = ring[i], q = ring[(i + 1) % N]; area += p.x * q.z - q.x * p.z; }
  const double sgn = area >= 0 ? 1 : -1;
  const auto it = P39_EDGES().find(id);
  const EdgeTable* data = it == P39_EDGES().end() ? nullptr : &it->second;
  bool ok = data && data->n == (int)N;
  if (ok) for (size_t i = 0; i < data->e.size(); i++) {
    const P2 p = ring[i], q = ring[(i + 1) % N];
    if (!(std::fabs(jsHypot({q.x - p.x, q.z - p.z}) - data->e[i].L) < 0.6)) { ok = false; break; }
  }
  // :283 console.warn when the outline no longer matches P39_EDGES: not carried
  std::vector<Ed> eds;
  for (size_t i = 0; i < N; i++) {  // :284
    const P2 a = ring[i], b = ring[(i + 1) % N];
    const double L = jsHypot({b.x - a.x, b.z - a.z}) == 0 || std::isnan(jsHypot({b.x - a.x, b.z - a.z})) ? 1e-6 : jsHypot({b.x - a.x, b.z - a.z});
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    const double nx = tz * sgn, nz = -tx * sgn;
    const EdgeRow* row = ok ? &data->e[i] : nullptr;
    char kind = row && row->k.size() > 0 ? row->k[0] : 's';
    const std::string gal = row && row->k.size() > 1 ? row->k.substr(1, 1) : "";
    if (fit.bare) for (const P2& v : *fit.bare) if (nx * v.x + nz * v.z > 0.85) { kind = 'h'; break; }  // :292
    eds.push_back({(int)i, a, b, L, tx, tz, nx, nz, kind, gal, {}});
    if (row) for (const std::string& ps : row->pois) eds.back().pois.push_back(parsePoi(ps));  // :296
  }
  return {ring, eds};
}

// pier39-style.ts:302
inline V3 at(const Ed& e, double u, double y, double o) { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; }

// pier39-style.ts:305 a square timber from p0 to p1, half-width r: four faces, no end caps
inline void beam(MeshBuilder& out, const V3& p0, const V3& p1, double r, const Rgb& c, double tag) {
  const V3 d{p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]};
  const double l = jsOr1(jsHypot({d[0], d[1], d[2]}));
  const V3 u{d[0] / l, d[1] / l, d[2] / l};
  const V3 ref = std::fabs(u[1]) > 0.9 ? V3{1, 0, 0} : V3{0, 1, 0};
  V3 a{u[1] * ref[2] - u[2] * ref[1], u[2] * ref[0] - u[0] * ref[2], u[0] * ref[1] - u[1] * ref[0]};
  const double al = jsOr1(jsHypot({a[0], a[1], a[2]}));
  a = {a[0] / al, a[1] / al, a[2] / al};
  const V3 b{u[1] * a[2] - u[2] * a[1], u[2] * a[0] - u[0] * a[2], u[0] * a[1] - u[1] * a[0]};
  auto P = [&](const V3& p, double s1, double s2) -> V3 { return {p[0] + (a[0] * s1 + b[0] * s2) * r, p[1] + (a[1] * s1 + b[1] * s2) * r, p[2] + (a[2] * s1 + b[2] * s2) * r}; };
  const double corners[4][2] = {{1, 1}, {-1, 1}, {-1, -1}, {1, -1}};
  for (int k = 0; k < 4; k++) {
    const double s1 = corners[k][0], s2 = corners[k][1], t1 = corners[(k + 1) % 4][0], t2 = corners[(k + 1) % 4][1];
    const V3 n{a[0] * (s1 + t1) + b[0] * (s2 + t2), a[1] * (s1 + t1) + b[1] * (s2 + t2), a[2] * (s1 + t1) + b[2] * (s2 + t2)};
    out.quad({P(p0, s1, s2), P(p0, t1, t2), P(p1, t1, t2), P(p1, s1, s2)}, n, UVQ, c, tag);
  }
}

// pier39-style.ts:324 a flat rectangle on the face of edge e
inline void panel(MeshBuilder& out, const Ed& e, double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag = WT()) {
  out.quad({at(e, u0, y0, o), at(e, u1, y0, o), at(e, u1, y1, o), at(e, u0, y1, o)}, {e.nx, 0, e.nz}, UVQ, c, tag);
}
// pier39-style.ts:328 a slab standing off the face: front, top, ends
inline void slab(MeshBuilder& out, const Ed& e, double u0, double u1, double y0, double y1, double o0, double o1, const Rgb& c, double tag = WT()) {
  panel(out, e, u0, u1, y0, y1, o1, c, tag);
  out.quad({at(e, u0, y1, o0), at(e, u1, y1, o0), at(e, u1, y1, o1), at(e, u0, y1, o1)}, {0, 1, 0}, UVQ, c, tag);
  out.quad({at(e, u0, y0, o0), at(e, u1, y0, o0), at(e, u1, y0, o1), at(e, u0, y0, o1)}, {0, -1, 0}, UVQ, c, tag);
  const double us[2][2] = {{u0, -1}, {u1, 1}};
  for (const auto& us_ : us) {
    const double u = us_[0], s = us_[1];
    out.quad({at(e, u, y0, o0), at(e, u, y0, o1), at(e, u, y1, o1), at(e, u, y1, o0)}, {e.tx * s, 0, e.tz * s}, UVQ, c, tag);
  }
}

// pier39-style.ts:338
constexpr double AWN_TOP = P39_G - 1.0, AWN_LOW = P39_G - 1.75, AWN_OUT = 1.25;

// pier39-style.ts:340
inline void awning(MeshBuilder& out, const Ed& e, double u0, double u1, const Awn& w, const std::optional<std::string>& text = std::nullopt, const std::optional<Rgb>& letters = std::nullopt) {
  const int n = w.b ? (int)jsMax(2, jsRound((u1 - u0) / 0.45)) : 1;
  for (int k = 0; k < n; k++) {
    const double a0 = u0 + ((u1 - u0) * k) / n, a1 = u0 + ((u1 - u0) * (k + 1)) / n;
    const Rgb c = w.b && k % 2 ? *w.b : w.a;
    out.quad({at(e, a0, AWN_TOP, 0.04), at(e, a1, AWN_TOP, 0.04), at(e, a1, AWN_LOW, AWN_OUT), at(e, a0, AWN_LOW, AWN_OUT)}, {e.nx * 0.6, 0.8, e.nz * 0.6}, UVQ, c, WT());
    out.quad({at(e, a0, AWN_TOP, 0.02), at(e, a1, AWN_TOP, 0.02), at(e, a1, AWN_LOW, AWN_OUT - 0.02), at(e, a0, AWN_LOW, AWN_OUT - 0.02)}, {-e.nx * 0.6, -0.8, -e.nz * 0.6}, UVQ, c, WT());
  }
  // :348 the valance: straight, or scalloped
  const Rgb vc = w.a;
  if (w.scallop) {
    const int m = (int)jsMax(2, jsRound((u1 - u0) / 0.55));
    const double d = (u1 - u0) / m;
    panel(out, e, u0, u1, AWN_LOW - 0.16, AWN_LOW, AWN_OUT, vc);
    for (int k = 0; k < m; k++) {
      const double c0 = u0 + k * d;
      for (int s = 0; s < 4; s++) {
        const double p0 = c0 + (d * s) / 4, p1 = c0 + (d * (s + 1)) / 4;
        auto dip = [](double s2) { return 0.18 * jsSin((M_PI * s2) / 4); };
        out.quad({at(e, p0, AWN_LOW - 0.16, AWN_OUT), at(e, p1, AWN_LOW - 0.16, AWN_OUT), at(e, p1, AWN_LOW - 0.16 - dip(s + 1), AWN_OUT), at(e, p0, AWN_LOW - 0.16 - dip(s), AWN_OUT)},
                 {e.nx, 0, e.nz}, UVQ, vc, WT());
      }
    }
  } else {
    for (int k = 0; k < n; k++) {
      const double a0 = u0 + ((u1 - u0) * k) / n, a1 = u0 + ((u1 - u0) * (k + 1)) / n;
      panel(out, e, a0, a1, AWN_LOW - 0.26, AWN_LOW, AWN_OUT, w.b && k % 2 ? *w.b : w.a);
    }
  }
  for (double u : {u0, u1}) {
    out.quad({at(e, u, AWN_TOP, 0.04), at(e, u, AWN_LOW, AWN_OUT), at(e, u, AWN_LOW - 0.2, AWN_OUT), at(e, u, AWN_LOW - 0.2, 0.04)}, {e.tx, 0, e.tz}, UVQ, w.a, WT());
  }
  if (text && !text->empty()) {  // :371
    const V3 c = at(e, (u0 + u1) / 2, AWN_LOW - 0.1, AWN_OUT + 0.04);
    SignSpec ss; ss.type = "flat"; ss.text = *text; ss.h = 0.17; ss.w = (u1 - u0) * 0.9; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = letters ? *letters : WHITE; ss.lit = "none";
    sign(out, ss, signPoint(c[0], c[1], c[2], jsAtan2(e.nx, e.nz)));
  }
}

// pier39-style.ts:378 the windows upstairs
inline void sashes(MeshBuilder& out, const Ed& e, double y0, const Rgb& trim) {
  const double from = 0.6, to = e.L - 0.6;
  const double span = to - from;
  if (span < 1.2) return;
  const int n = (int)jsMax(1, jsRound(span / 2.5));
  const double d = span / n;
  for (int k = 0; k < n; k++) {
    const double c = from + d * (k + 0.5), hw = jsMin(0.55, d * 0.3);
    const double wy0 = y0 + 0.95, wy1 = y0 + 2.55;
    panel(out, e, c - hw - 0.09, c + hw + 0.09, wy0 - 0.09, wy1 + 0.12, 0.03, trim);
    panel(out, e, c - hw, c + hw, wy0, wy1, 0.05, GLASS, GT());
    panel(out, e, c - hw, c + hw, (wy0 + wy1) / 2 - 0.03, (wy0 + wy1) / 2 + 0.03, 0.07, trim);
    panel(out, e, c - 0.025, c + 0.025, wy0, wy1, 0.07, trim);
    slab(out, e, c - hw - 0.14, c + hw + 0.14, wy0 - 0.15, wy0 - 0.06, 0, 0.12, trim);
  }
}

// pier39-style.ts:394 battens every 0.7 m
inline void battens(MeshBuilder& out, const Ed& e, double y0, double y1, const Rgb& c) {
  const int n = (int)std::floor(e.L / 0.7);
  const Rgb dark{c[0] * 0.82, c[1] * 0.82, c[2] * 0.82};
  for (int k = 1; k < n; k++) panel(out, e, k * 0.7 - 0.04, k * 0.7 + 0.04, y0, y1, 0.025, dark);
}

// pier39-style.ts:405 the roofs: rectangles in the outline's grain, a gable (or hip) over each
inline void roofs(MeshBuilder& out, const Ring& ring, double y, const Rgb& col, const Rgb& ends, bool hip) {
  double best = 0, ang = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L > best) { best = L; ang = jsAtan2(b.z - a.z, b.x - a.x); }
  }
  const double c = jsCos(ang), s = jsSin(ang);
  auto toG = [&](const P2& p) -> P2 { return {p.x * c + p.z * s, -p.x * s + p.z * c}; };
  auto fromG = [&](double x, double z) -> P2 { return {x * c - z * s, x * s + z * c}; };
  std::vector<P2> r;
  for (const P2& p : ring) r.push_back(toG(p));
  auto uniq = [](std::vector<double> v) {
    std::vector<double> o;
    std::stable_sort(v.begin(), v.end(), [](double p, double q) { return p - q < 0; });
    for (double x : v) if (o.empty() || x - o.back() > 0.8) o.push_back(x);
    return o;
  };
  std::vector<double> rx, rz;
  for (const P2& p : r) { rx.push_back(p.x); rz.push_back(p.z); }
  const std::vector<double> xs = uniq(rx), zs = uniq(rz);
  auto inside = [&](double x, double z) {
    bool k = false;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) {
      const P2 A = r[i], B = r[j];
      if ((A.z > z) != (B.z > z) && x < ((B.x - A.x) * (z - A.z)) / (B.z - A.z) + A.x) k = !k;
    }
    return k;
  };
  const int nx = (int)xs.size() - 1, nz = (int)zs.size() - 1;
  if (nx < 1 || nz < 1) return;
  std::vector<std::vector<bool>> cell(nx, std::vector<bool>(nz));
  for (int i = 0; i < nx; i++) for (int j = 0; j < nz; j++) cell[i][j] = inside((xs[i] + xs[i + 1]) / 2, (zs[j] + zs[j + 1]) / 2);
  std::vector<std::vector<bool>> used(nx, std::vector<bool>(nz, false));
  std::vector<std::array<double, 4>> rects;
  for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) {
    if (!cell[i][j] || used[i][j]) continue;
    int i1 = i;
    while (i1 + 1 < nx && cell[i1 + 1][j] && !used[i1 + 1][j]) i1++;
    int j1 = j;
    auto rowFree = [&](int jj) { for (int k = i; k <= i1; k++) if (!cell[k][jj] || used[k][jj]) return false; return true; };
    while (j1 + 1 < nz && rowFree(j1 + 1)) j1++;
    for (int a = i; a <= i1; a++) for (int b = j; b <= j1; b++) used[a][b] = true;
    rects.push_back({xs[i], xs[i1 + 1], zs[j], zs[j1 + 1]});
  }
  std::stable_sort(rects.begin(), rects.end(), [](const std::array<double, 4>& p, const std::array<double, 4>& q) { return (q[1] - q[0]) * (q[3] - q[2]) - (p[1] - p[0]) * (p[3] - p[2]) < 0; });
  auto P = [&](double x, double yy, double z) -> V3 { const P2 g = fromG(x, z); return {g.x, yy, g.z}; };
  auto nrm = [](const V3& a, const V3& b, const V3& d) -> V3 {
    const V3 u{b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v{d[0] - a[0], d[1] - a[1], d[2] - a[2]};
    const V3 n{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    const double l = jsOr1(jsHypot({n[0], n[1], n[2]}));
    return n[1] < 0 ? V3{-n[0] / l, -n[1] / l, -n[2] / l} : V3{n[0] / l, n[1] / l, n[2] / l};
  };
  const size_t nr = std::min<size_t>(rects.size(), 14);
  for (size_t ri = 0; ri < nr; ri++) {
    const double x0r = rects[ri][0], x1r = rects[ri][1], z0r = rects[ri][2], z1r = rects[ri][3];
    if (x1r - x0r < 2.4 || z1r - z0r < 2.4) continue;
    const double o = 0.35;
    const double x0 = x0r - o, x1 = x1r + o, z0 = z0r - o, z1 = z1r + o;
    const bool alongX = x1 - x0 >= z1 - z0;  // :459
    const double half = (alongX ? z1 - z0 : x1 - x0) / 2;
    const double rise = jsMin(4.2, half * jsTan((36 * M_PI) / 180));
    auto Q = [&](double a, double b, double yy) -> V3 { return alongX ? P(a, yy, b) : P(b, yy, a); };
    const double a0 = alongX ? x0 : z0, a1 = alongX ? x1 : z1, b0 = alongX ? z0 : x0, b1 = alongX ? z1 : x1, bm = (b0 + b1) / 2;
    const double inset = hip ? jsMin(rise / jsTan((40 * M_PI) / 180), (a1 - a0) / 2 - 0.2) : 0;
    const double r0 = a0 + inset, r1 = a1 - inset, yt = y + rise;
    const double bes[2][2] = {{b0, -1}, {b1, 1}};
    for (const auto& bs : bes) {  // :466
      const double be = bs[0], sg = bs[1];
      const std::array<V3, 4> q = {Q(a0, be, y), Q(a1, be, y), Q(r1, bm, yt), Q(r0, bm, yt)};
      const V3 n = nrm(q[0], q[1], q[3]);
      out.quad(q, n, UVQ, col, TT());
      out.quad({Q(a0, be, y - 0.02), Q(a1, be, y - 0.02), Q(a1, be + (o + 0.1) * -sg, y - 0.02), Q(a0, be + (o + 0.1) * -sg, y - 0.02)}, {0, -1, 0}, UVQ, Rgb{0.3, 0.28, 0.26}, WT());
      V3 fn;
      if (alongX) { const P2 g = fromG(0, sg); fn = {g.x, 0, g.z}; } else { const P2 g = fromG(sg, 0); fn = {g.x, 0, g.z}; }
      out.quad({Q(a0, be, y - 0.22), Q(a1, be, y - 0.22), Q(a1, be, y), Q(a0, be, y)}, fn, UVQ, ends, WT());
    }
    const double aes[2][3] = {{a0, r0, -1}, {a1, r1, 1}};
    for (const auto& as : aes) {  // :475
      const double ae = as[0], re = as[1], sg = as[2];
      const P2 dir = alongX ? fromG(sg, 0) : fromG(0, sg);
      if (hip) {
        const std::array<V3, 4> q = {Q(ae, b0, y), Q(ae, b1, y), Q(re, bm, yt), Q(re, bm, yt)};
        out.quad(q, nrm(q[0], q[1], q[2]), UVQ, col, TT());
      } else {
        const double w = ae - sg * o;
        out.quad({Q(w, b0 + o, y), Q(w, b1 - o, y), Q(w, bm, yt - o * jsTan((36 * M_PI) / 180)), Q(w, bm, yt - o * jsTan((36 * M_PI) / 180))}, {dir.x, 0, dir.z}, UVQ, ends, WT());
        for (double be : {b0, b1}) {
          const V3 p0 = Q(ae, be, y - 0.05), p1 = Q(ae, bm, yt - 0.05);
          tube(out, p0, p1, 0.07, 4, Rgb{0.92, 0.91, 0.87}, WT());
        }
      }
    }
  }
}

// pier39-style.ts:514 a square frustum, its four sloping faces
inline void frustum(MeshBuilder& out, const P2& p, double y0, double y1, double h0, double h1) {
  const double dd[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
  for (const auto& dv : dd) {
    const double dx = dv[0], dz = dv[1];
    const double tx = -dz, tz = dx;
    const std::array<V3, 4> q = {
        V3{p.x + dx * h0 - tx * h0, y0, p.z + dz * h0 - tz * h0}, V3{p.x + dx * h0 + tx * h0, y0, p.z + dz * h0 + tz * h0},
        V3{p.x + dx * h1 + tx * h1, y1, p.z + dz * h1 + tz * h1}, V3{p.x + dx * h1 - tx * h1, y1, p.z + dz * h1 - tz * h1},
    };
    const double slope = (h0 - h1) / jsMax(0.01, y1 - y0);
    const double l = jsHypot({1, slope});
    out.quad(q, {dx / l, slope / l, dz / l}, UVQ, SHINGLE, TT());
  }
}

// pier39-style.ts:495 Le Beastro's tower
inline void towerAt(MeshBuilder& out, const P2& p, double base, const Rgb& colour, const std::string& text, const Ed& e) {
  const double s = 1.9, top = base + 13.5;
  box(out, p.x, (base + top) / 2, p.z, s, (top - base) / 2, s, colour, WT());
  const double cs[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (const auto& d : cs) box(out, p.x + d[0] * s, (base + top) / 2, p.z + d[1] * s, 0.12, (top - base) / 2, 0.12, CREAM, WT());
  box(out, p.x, top + 0.15, p.z, s + 0.25, 0.15, s + 0.25, CREAM, WT());
  const double ns[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (const auto& d : ns) {
    const double nx = d[0], nz = d[1];
    box(out, p.x + nx * (s + 0.01), top - 2.2, p.z + nz * (s + 0.01), nz != 0 ? 0.7 : 0.02, 1.1, nx != 0 ? 0.7 : 0.02, GLASS, GT());
  }
  frustum(out, p, top + 0.3, top + 2.6, s + 0.2, s * 0.6);
  frustum(out, p, top + 2.6, top + 3.6, s * 0.6, 0.05);
  tube(out, V3{p.x, top + 3.6, p.z}, V3{p.x, top + 5.0, p.z}, 0.05, 5, GOLD, MT());
  const V3 c{p.x + e.nx * (s + 0.1), top - 4.3, p.z + e.nz * (s + 0.1)};  // :509
  SignSpec ss; ss.type = "flat"; ss.text = text; ss.h = 0.42; ss.w = 3.4; ss.face = "didone"; ss.weight = "bold"; ss.colour = CREAM; ss.panel = Rgb{0.2, 0.15, 0.12}; ss.lit = "front";  // :510
  sign(out, ss, signPoint(c[0], c[1], c[2], jsAtan2(e.nx, e.nz)));
}

// pier39-style.ts:528 a twisted barber-pole column
inline void barberPole(MeshBuilder& out, double x, double z, double y0, double y1, const Rgb& a, const Rgb& b) {
  const int n = 8;
  for (int k = 0; k < n; k++) tube(out, V3{x, y0 + ((y1 - y0) * k) / n, z}, V3{x, y0 + ((y1 - y0) * (k + 1)) / n, z}, 0.13, 6, k % 2 ? a : b, WT());
  box(out, x, y1 + 0.08, z, 0.2, 0.08, 0.2, GOLD, WT());
  box(out, x, y0 + 0.1, z, 0.2, 0.1, 0.2, GOLD, WT());
}

// pier39-style.ts:536 a little gabled chalet stall on the walk
inline void chalet(MeshBuilder& out, const Ed& e, double u, double w, const Rgb& c, const std::string& text) {
  const double d = 1.9, o0 = 0.6, H = 2.5;
  const V3 ctr = at(e, u, 0, o0 + d / 2);
  boxAlong(out, ctr[0], H / 2, ctr[2], w / 2, H / 2, d / 2, jsAtan2(-e.tz, e.tx), c, WT());
  panel(out, e, u - w / 2 + 0.25, u + w / 2 - 0.25, 0.95, 1.95, o0 + d + 0.01, Rgb{0.25, 0.2, 0.18});
  slab(out, e, u - w / 2 + 0.2, u + w / 2 - 0.2, 0.9, 1.0, o0 + d, o0 + d + 0.35, WHITE);
  const double ridge = H + 1.3;
  for (double s : {-1.0, 1.0}) {
    const std::array<V3, 4> q = {at(e, u + s * (w / 2 + 0.2), H, o0 - 0.1), at(e, u + s * (w / 2 + 0.2), H, o0 + d + 0.3), at(e, u, ridge, o0 + d + 0.3), at(e, u, ridge, o0 - 0.1)};
    out.quad(q, {e.tx * s * 0.7, 0.7, e.tz * s * 0.7}, UVQ, s < 0 ? Rgb{0.72, 0.3, 0.38} : Rgb{0.68, 0.27, 0.35}, TT());
  }
  out.quad({at(e, u - w / 2, H, o0 + d + 0.01), at(e, u + w / 2, H, o0 + d + 0.01), at(e, u, ridge - 0.1, o0 + d + 0.01), at(e, u, ridge - 0.1, o0 + d + 0.01)}, {e.nx, 0, e.nz}, UVQ, WHITE, WT());
  const V3 sp = at(e, u, H + 0.42, o0 + d + 0.04);  // :550
  SignSpec ss; ss.type = "flat"; ss.text = text; ss.h = 0.16; ss.w = w * 0.8; ss.face = "script"; ss.colour = Rgb{0.6, 0.15, 0.3}; ss.lit = "none";  // :551
  sign(out, ss, signPoint(sp[0], sp[1], sp[2], jsAtan2(e.nx, e.nz)));
}

// pier39-style.ts:918
constexpr Rgb DECK{0.5, 0.44, 0.36}, BEAM{0.34, 0.27, 0.21}, RAIL{0.44, 0.36, 0.28}, STEP{0.52, 0.45, 0.36};
constexpr Rgb RAILBLUE{0.12, 0.33, 0.68};

// pier39-style.ts:558 a gallery along one walk face, where OSM has none
inline void attachedGallery(MeshBuilder& out, const Ed& e, double G, bool stair, double seed) {
  const double D = 1.8, u0 = 0.1, u1 = e.L - 0.1;
  out.quad({at(e, u0, G, 0), at(e, u1, G, 0), at(e, u1, G, D), at(e, u0, G, D)}, {0, 1, 0}, UVQ, DECK, WT());
  out.quad({at(e, u0, G - 0.32, D), at(e, u1, G - 0.32, D), at(e, u1, G + 0.05, D), at(e, u0, G + 0.05, D)}, {e.nx, 0, e.nz}, UVQ, BEAM, WT());
  out.quad({at(e, u0, G - 0.32, 0), at(e, u1, G - 0.32, 0), at(e, u1, G - 0.32, D), at(e, u0, G - 0.32, D)}, {0, -1, 0}, UVQ, Rgb{0.28, 0.23, 0.18}, WT());
  const int np = (int)jsMax(1, jsRound((u1 - u0) / 3));
  for (int k = 0; k <= np; k++) {
    const double u = u0 + 0.12 + ((u1 - u0 - 0.24) * k) / np;
    P39::beam(out, at(e, u, 0, D - 0.15), at(e, u, G - 0.3, D - 0.15), 0.11, BEAM, WT());
    if (k < np) P39::beam(out, at(e, u, G - 1.2, D - 0.15), at(e, u + 0.9, G - 0.32, D - 0.15), 0.05, BEAM, WT());
    if (k > 0) P39::beam(out, at(e, u, G - 1.2, D - 0.15), at(e, u - 0.9, G - 0.32, D - 0.15), 0.05, BEAM, WT());
  }
  // :571 the stair: which end, and the gap it leaves in the rail
  const double end = seed > 0.5 ? 1 : -1, run = jsMin(6.2, e.L - 1.2);
  const double uTop = end > 0 ? u1 - 0.3 : u0 + 0.3, uFoot = uTop - end * run;
  const double gap0 = stair ? jsMin(uTop, uTop - end * 1.5) : 0, gap1 = stair ? jsMax(uTop, uTop - end * 1.5) : 0;
  auto railRun = [&](double a0, double a1) {
    if (a1 - a0 < 0.3) return;
    const double o = D - 0.05;
    P39::beam(out, at(e, a0, G + 1.05, o), at(e, a1, G + 1.05, o), 0.06, RAIL, WT());
    P39::beam(out, at(e, a0, G + 0.15, o), at(e, a1, G + 0.15, o), 0.04, RAIL, WT());
    for (double u : {a0, a1}) P39::beam(out, at(e, u, G, o), at(e, u, G + 1.12, o), 0.06, RAIL, WT());
    const int n = (int)std::floor((a1 - a0) / 0.3);
    for (int k = 1; k < n; k++) {
      const double u = a0 + k * 0.3;
      for (double sg : {1.0, -1.0}) out.quad({at(e, u - 0.03, G + 0.15, o), at(e, u + 0.03, G + 0.15, o), at(e, u + 0.03, G + 1.02, o), at(e, u - 0.03, G + 1.02, o)}, {e.nx * sg, 0, e.nz * sg}, UVQ, RAIL, WT());
    }
  };
  if (stair && run > 3.5) { railRun(u0, gap0); railRun(gap1, u1); } else railRun(u0, u1);
  if (!stair || run <= 3.5) return;
  // :589 the flight
  const double w = 1.3, oc = D + w / 2 + 0.05;
  const int n = (int)jsMax(2, jsRound(G / 0.19));
  for (int k = 0; k < n; k++) {
    const double u = uFoot + (end * run * (k + 0.5)) / n, y = (G * (k + 1)) / n;
    const V3 c = at(e, u, y - 0.03, oc);
    boxAlong(out, c[0], c[1], c[2], (run / n) * 0.55, 0.035, w / 2, jsAtan2(-e.tz, e.tx), STEP, WT());
  }
  for (double o : {oc - w / 2 - 0.05, oc + w / 2 + 0.05}) {
    P39::beam(out, at(e, uFoot, -0.1, o), at(e, uTop, G - 0.1, o), 0.1, BEAM, WT());
    tube(out, at(e, uFoot, 0.92, o), at(e, uTop, G + 0.92, o), 0.035, 6, RAILBLUE, MT());
    for (int k = 0; k <= 3; k++) {
      const double u = uFoot + (end * run * k) / 3, y = (G * k) / 3;
      tube(out, at(e, u, y, o), at(e, u, y + 0.92, o), 0.025, 5, RAILBLUE, MT());
    }
  }
  P39::beam(out, at(e, uTop - end * 0.4, 0, oc), at(e, uTop - end * 0.4, G - 0.3, oc), 0.1, BEAM, WT());
}

// pier39-style.ts:642
inline void drawBuilding(MeshBuilder& out, const Fit& fit, long long id, const P39Style& st) {
  const EdgesOf E = edgesOf(fit, id);
  const Ring& ring = E.ring;
  const std::vector<Ed>& eds = E.eds;
  const std::optional<double> low = st.low;
  const bool two = !(low && *low != 0) && (fit.height == 0 || std::isnan(fit.height) ? 9 : fit.height) >= 6.5;
  const double G = low ? *low : P39_G, H = two ? G + U : G;
  const std::vector<Feature>& feats = st.features;
  struct Paint { Rgb wall, upper, trim; };
  auto paintOf = [&](int i) -> Paint {
    for (const Feature& f : feats) if (f.kind == "paint" && std::find(f.edges.begin(), f.edges.end(), i) != f.edges.end())
      return {f.wall ? *f.wall : st.wall, f.upper ? *f.upper : st.upper, f.trim ? *f.trim : st.trim};
    return {st.wall, st.upper, st.trim};
  };
  auto glazed = [&](int i) { for (const Feature& f : feats) if (f.kind == "glazing" && f.e == i) return true; return false; };
  bool parapets = false;
  for (const Feature& f : feats) if (f.kind == "parapet") parapets = true;
  const std::vector<std::string> words = st.hasWords ? st.words : std::vector<std::string>{"GIFTS", "SOUVENIRS", "T-SHIRTS", "CANDY", "SAN FRANCISCO"};  // :654
  long long wordN = (long long)std::floor(p39hash(fit.hx, fit.hz) * (double)words.size());  // :655

  for (const Ed& e : eds) {  // :657
    const Paint pc = paintOf(e.i);
    const bool walk = e.kind == 's';
    const std::vector<int> only{e.i};
    if (walk && e.L >= 2.2) {
      TowerFace cf; cf.kind = FaceKind::curtain; cf.wall = pc.trim; cf.glass = st.glass ? *st.glass : SHOPGLASS; cf.pitch = 2.8; cf.floor = G; cf.material = "glass";
      faceBand(out, ring, 0, G, cf, &only);
      panel(out, e, 0, e.L, 0, 0.5, 0.06, pc.wall);
      panel(out, e, 0, e.L, G - 0.75, G, 0.06, pc.wall);
      const int nb = (int)jsMax(1, jsRound(e.L / 3.2));
      for (int k = 0; k <= nb; k++) slab(out, e, jsMax(0, (e.L * k) / nb - 0.14), jsMin(e.L, (e.L * k) / nb + 0.14), 0, G - 0.75, 0.04, 0.18, pc.wall);
      for (int k = 0; k < nb; k++) {   // (port) the glass between the posts: a photographed room, by the name of the shop mapped nearest on this wall
        const double u0 = (e.L * k) / nb + 0.14, u1 = (e.L * (k + 1)) / nb - 0.14; if (u1 - u0 < 0.5) continue; const Poi* who = nullptr;
        for (const Poi& q : e.pois) if (q.lvl < 1 && (!who || std::fabs(q.t * e.L - (u0 + u1) / 2) < std::fabs(who->t * e.L - (u0 + u1) / 2))) who = &q;
        const V3 a = at(e, u0, 0.5, 0.075), b = at(e, u1, 0.5, 0.075); ShopPane p; p.ax = a[0]; p.az = a[2]; p.bx = b[0]; p.bz = b[2]; p.y = a[1]; p.h = G - 1.25; p.nx = e.nx; p.nz = e.nz; p.foot = a[1] - 0.5; p.kind = "gifts"; p.name = who ? who->name : "";
        p.seed = std::floor(p39hash(fit.hx + (who ? who->t : k / 2) * 7, fit.hz + e.i) * 1000); out.shopPanes.push_back(p);
      }
    } else {
      TowerFace bf;
      if (e.kind == 'h') { bf.kind = FaceKind::blank; bf.wall = pc.wall; bf.material = "clapboard"; }
      else { bf.kind = FaceKind::punched; bf.wall = pc.wall; bf.glass = GLASS; bf.pitch = 3.2; bf.floor = G; bf.solid = 0.72; bf.material = "clapboard"; }
      faceBand(out, ring, 0, G, bf, &only);
    }
    if (st.batten && e.kind != 'h' && !walk) battens(out, e, 0, G, pc.wall);
    if (two) {  // :674
      if (glazed(e.i)) {
        TowerFace gf; gf.kind = FaceKind::curtain; gf.wall = pc.trim; gf.glass = Rgb{0.3, 0.4, 0.46}; gf.pitch = 1.6; gf.floor = U; gf.material = "glass";
        faceBand(out, ring, G, H, gf, &only);
      } else {
        TowerFace uf; uf.kind = FaceKind::blank; uf.wall = pc.upper; uf.material = "clapboard";
        faceBand(out, ring, G, H, uf, &only);
        if (st.batten && e.kind != 'h') battens(out, e, G, H, pc.upper);
        if (e.kind != 'h') sashes(out, e, G, pc.trim);
      }
      panel(out, e, 0, e.L, H - 0.3, H, 0.04, pc.trim);
      if (walk && !e.gal.empty() && e.L >= 4) attachedGallery(out, e, G, e.gal == "t", p39hash(e.a.z, e.a.x));
    }
    if (e.kind == 'h') continue;
    panel(out, e, 0, 0.16, 0, H, 0.05, pc.trim);
    if (!walk || e.L < 2.2) continue;  // :689
    bool awned = false;
    for (const Feature& f : feats) if (f.hasE && f.e == e.i && (f.kind == "awning" || f.kind == "moorish" || f.kind == "open" || f.kind == "cone")) awned = true;
    if (st.awn && e.L >= 3 && !awned) {
      const int nb = (int)jsMax(1, jsRound(e.L / 3.2));
      const double bw = e.L / nb;
      for (int k = 0; k < nb; k++) if (p39hash(e.a.x + k, e.a.z - k) > 0.22) awning(out, e, k * bw + 0.25, (k + 1) * bw - 0.25, *st.awn);
    }
    std::vector<Poi> boards;  // :696
    if (!e.pois.empty()) boards = e.pois;
    else if (e.L >= 6) { boards.push_back({words[(size_t)(wordN % (long long)words.size())], 0.5, 0}); wordN++; }
    const auto alpha = [](const std::string& s) { std::string r; for (const unsigned char ch : s) { const char lc = (ch >= 'A' && ch <= 'Z') ? (char)(ch + 32) : (char)ch; if (lc >= 'a' && lc <= 'z') r += lc; } return r; };
    for (const Poi& pp : boards) {
      bool skip = false;
      for (const Feature& f : feats) if (f.hasE && f.e == e.i && f.kind == "board" && std::fabs(f.t - pp.t) < 0.15) skip = true;
      if (skip) continue;
      for (const Feature& f : feats) if (f.hasE && f.e == e.i && f.hasText && alpha(f.text).find(alpha(pp.name)) != std::string::npos) skip = true;
      if (skip) continue;
      const bool up = pp.lvl >= 1 && two;
      const double u = jsMax(1, jsMin(e.L - 1, pp.t * e.L));
      const double w = jsMin(e.L - 0.4, jsMax(2.2, jsMin(6, p39len16(pp.name) * 0.26)));
      const double y = up ? G + 2.95 : G - 0.37;
      const V3 c = at(e, jsMax(w / 2 + 0.1, jsMin(e.L - w / 2 - 0.1, u)), y, up ? 0.12 : 0.1);
      SignSpec ss; ss.type = "flat"; ss.text = pp.name; ss.h = up ? 0.3 : 0.28; ss.w = w; ss.weight = "bold";
      ss.face = !st.boardFace.empty() ? st.boardFace : (p39hash(u, (double)e.i) > 0.5 ? "slab" : "didone");
      ss.colour = st.boardInk ? *st.boardInk : WHITE; ss.panel = st.boardPanel ? *st.boardPanel : (st.awn ? st.awn->a : NAVY); ss.lit = "front";
      sign(out, ss, signPoint(c[0], c[1], c[2], jsAtan2(e.nx, e.nz)));
    }
  }

  // :711 THE ROOFS
  capPolygon(out, ring, H, V3{0.27, 0.28, 0.3}, 0);
  if (!parapets || !two) roofs(out, ring, H, SHINGLE, paintOf(eds.size() ? eds[0].i : 0).upper, st.hip || (low && *low != 0));
  else roofs(out, ring, H, SHINGLE, st.upper, true);

  // :716 THE BUILDING'S OWN PIECES
  for (const Feature& f : feats) {
    if (!f.hasE) continue;
    if (f.e < 0 || f.e >= (int)eds.size()) continue;
    const Ed& e = eds[f.e];
    if (f.kind == "awning") awning(out, e, f.t0 * e.L, f.t1 * e.L, *f.awn, f.hasText ? std::optional<std::string>(f.text) : std::nullopt, f.letters);  // :721
    else if (f.kind == "board") {  // :722
      const double y = f.y ? *f.y : G - 0.37;
      const double w = f.w ? *f.w : jsMin(e.L - 0.4, 6);
      const V3 c = at(e, f.t * e.L, y, 0.13);
      SignSpec ss; ss.type = "flat"; ss.text = f.text; ss.h = f.h ? *f.h : 0.3; ss.w = w; ss.face = f.face; ss.weight = "bold"; ss.colour = f.colour; ss.panel = f.panel; ss.lit = "front";
      sign(out, ss, signPoint(c[0], c[1], c[2], jsAtan2(e.nx, e.nz)));
    }
    else if (f.kind == "parapet") {  // :730
      const double steps[7] = {0, 0.18, 0.36, 0.5, 0.64, 0.82, 1}, hts[7] = {0.6, 1.1, 1.7, 2.3, 1.7, 1.1, 0.6};
      for (int k = 0; k + 1 < 7; k++) {
        const double hh = hts[k] > hts[k + 1] ? hts[k] : hts[k + 1];
        slab(out, e, steps[k] * e.L, steps[k + 1] * e.L, H - 0.3, H + jsMin(hh, k == 2 || k == 3 ? 2.3 : hh), 0.0, 0.3, WHITE, ST());
        slab(out, e, steps[k] * e.L - 0.05, steps[k + 1] * e.L + 0.05, H + jsMin(hh, k == 2 || k == 3 ? 2.3 : hh), H + jsMin(hh, k == 2 || k == 3 ? 2.3 : hh) + 0.12, -0.05, 0.38, Rgb{0.8, 0.5, 0.36}, TT());
      }
      const V3 c = at(e, e.L / 2, H + 0.75, 0.33);  // :736
      SignSpec ss; ss.type = "flat"; ss.text = f.text; ss.h = 0.55; ss.w = e.L * 0.82; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = RED; ss.lit = "front";  // :737
      sign(out, ss, signPoint(c[0], c[1], c[2], jsAtan2(e.nx, e.nz)));
    } else if (f.kind == "tower") {  // :742
      const P2 p = f.t < 0.5 ? e.a : e.b;
      const P2 q{p.x - e.nx * 1.4 + e.tx * (f.t < 0.5 ? 1.4 : -1.4), p.z - e.nz * 1.4 + e.tz * (f.t < 0.5 ? 1.4 : -1.4)};
      towerAt(out, q, 0, *f.colour, f.text, e);
    } else if (f.kind == "moorish") {  // :748
      const double u0 = f.t0 * e.L, u1 = f.t1 * e.L;
      const int n = (int)jsMax(2, jsRound((u1 - u0) / 2.6));
      const double d = (u1 - u0) / n;
      const double o = 1.4, top = G + 0.9;
      for (int k = 0; k <= n; k++) {
        const V3 p = at(e, u0 + k * d, 0, o);
        barberPole(out, p[0], p[2], 0, 2.9, PINK, WHITE);
      }
      for (int k = 0; k < n; k++) {
        const double a0 = u0 + k * d, a1 = a0 + d;
        for (int s = 0; s < 6; s++) {
          const double p0 = a0 + (d * s) / 6, p1 = a0 + (d * (s + 1)) / 6;
          auto arch = [&](double pp) { return 2.9 + 0.75 * std::sqrt(jsMax(0, 1 - std::pow((pp - (a0 + a1) / 2) / (d / 2), 2))); };
          out.quad({at(e, p0, arch(p0), o + 0.15), at(e, p1, arch(p1), o + 0.15), at(e, p1, top, o + 0.15), at(e, p0, top, o + 0.15)}, {e.nx, 0, e.nz}, UVQ, k % 2 ? LAVENDER : PINK, ST());
        }
      }
      slab(out, e, u0 - 0.2, u1 + 0.2, top, top + 0.9, -0.05, o + 0.3, LAVENDER, ST());
      out.quad({at(e, u0 - 0.2, top + 0.9, 0), at(e, u1 + 0.2, top + 0.9, 0), at(e, u1 + 0.2, top + 0.9, o + 0.3), at(e, u0 - 0.2, top + 0.9, o + 0.3)}, {0, 1, 0}, UVQ, PURPLE, ST());
      for (int k = 0; k <= n; k++) {
        const V3 p = at(e, u0 + k * d, top + 0.9, o + 0.15);
        prism(out, p[0], p[2], top + 0.9, top + 1.25, 0.18, 8, GOLD, MT());
        tube(out, V3{p[0], top + 1.25, p[2]}, V3{p[0], top + 1.6, p[2]}, 0.12, 6, GOLD, MT(), 0.01);
      }
      const V3 c = at(e, (u0 + u1) / 2, top + 0.45, o + 0.34);  // :774
      SignSpec ss; ss.type = "flat"; ss.text = f.text; ss.h = 0.52; ss.w = (u1 - u0) * 0.9; ss.face = "brush"; ss.weight = "bold"; ss.colour = Rgb{0.95, 0.85, 0.2}; ss.halo = PURPLE; ss.lit = "front";  // :775
      sign(out, ss, signPoint(c[0], c[1], c[2], jsAtan2(e.nx, e.nz)));
    } else if (f.kind == "chalets") {  // :778
      const double u0 = f.t0 * e.L, u1 = f.t1 * e.L;
      const int n = (int)jsMax(1, jsRound((u1 - u0) / 2.4));
      const double d = (u1 - u0) / n;
      for (int k = 0; k < n; k++) chalet(out, e, u0 + d * (k + 0.5), jsMin(2.0, d - 0.3), f.colours[k % f.colours.size()], f.text);
    } else if (f.kind == "cone") {  // :783
      const Awn& aw = *f.awn;
      const double u = jsMax(1.4, jsMin(e.L - 1.4, f.t * e.L)), w = jsMin(3.2, e.L - 0.4), d = 2.7;
      slab(out, e, u - w / 2, u + w / 2, 0, 1.05, 0, d, WHITE);
      slab(out, e, u - w / 2, u + w / 2, 2.75, 3.1, 0, d, aw.a);
      for (double s : {-1.0, 1.0}) { const V3 p = at(e, u + s * (w / 2 - 0.08), 0, d - 0.08); box(out, p[0], 1.4, p[2], 0.07, 1.4, 0.07, WHITE, WT()); }
      Ed ee = e; ee.a = {e.a.x + e.nx * d, e.a.z + e.nz * d};
      awning(out, ee, u - w / 2, u + w / 2, aw);
      const double b0 = u - w / 2 + 0.1, b1 = jsMax(b0 + 0.9, u + w / 2 - 1.15);
      slab(out, e, b0, b1, 3.1, 4.15, d - 0.16, d - 0.06, WHITE);
      slab(out, e, b0 - 0.04, b1 + 0.04, 4.15, 4.22, d - 0.18, d - 0.04, aw.a);
      const double bm = (b0 + b1) / 2;  // :796
      const V3 cs = at(e, bm, 3.56, d - 0.02);  // :799
      {
        SignSpec ss; ss.type = "flat"; ss.text = f.text; ss.h = 0.26; ss.w = (b1 - b0) * 0.92; ss.face = "slab"; ss.weight = "bold"; ss.colour = RED; ss.lit = "front";  // :800
        sign(out, ss, signPoint(cs[0], cs[1], cs[2], jsAtan2(e.nx, e.nz)));
        if (!f.sub.empty()) {  // :801
          SignSpec s2; s2.type = "flat"; s2.text = f.sub; s2.h = 0.2; s2.w = (b1 - b0) * 0.7; s2.face = "script"; s2.colour = RED; s2.lit = "front";
          sign(out, s2, signPoint(cs[0], cs[1] + 0.36, cs[2], jsAtan2(e.nx, e.nz)));
        }
      }
      const V3 cp = at(e, u + w / 2 - 0.55, 0, d - 0.45);
      tube(out, V3{cp[0], 3.15, cp[2]}, V3{cp[0], 4.9, cp[2]}, 0.02, 10, Rgb{0.82, 0.6, 0.3}, WT(), 0.5);
      const Rgb scoops[3] = {{0.96, 0.9, 0.8}, {0.9, 0.55, 0.62}, {0.45, 0.28, 0.18}};
      for (int k = 0; k < 3; k++) prism(out, cp[0], cp[2], 4.85 + k * 0.42, 5.3 + k * 0.42, 0.5 - k * 0.08, 12, scoops[k], WT());
      prism(out, cp[0], cp[2], 6.1, 6.3, 0.1, 8, RED, WT());
    } else if (f.kind == "cutout") {  // :810
      const double u = f.t * e.L, o = 0.35, y0 = G + 0.2;
      auto pt = [&](double du, double dy) { return at(e, u + du, y0 + dy, o); };
      auto q = [&](const double (&ps)[4][2], const Rgb& c) { out.quad({pt(ps[0][0], ps[0][1]), pt(ps[1][0], ps[1][1]), pt(ps[2][0], ps[2][1]), pt(ps[3][0], ps[3][1])}, {e.nx, 0, e.nz}, UVQ, c, WT()); };
      { const double ps[4][2] = {{-0.5, 0}, {0.5, 0}, {0.45, 1.6}, {-0.45, 1.6}}; q(ps, WHITE); }
      { const double ps[4][2] = {{-0.42, 1.6}, {0.42, 1.6}, {0.3, 2.1}, {-0.3, 2.1}}; q(ps, WHITE); }
      { const double ps[4][2] = {{-0.22, 2.1}, {0.22, 2.1}, {0.24, 2.55}, {-0.24, 2.55}}; q(ps, Rgb{0.92, 0.72, 0.58}); }
      { const double ps[4][2] = {{-0.3, 2.55}, {0.3, 2.55}, {0.36, 3.05}, {-0.36, 3.05}}; q(ps, WHITE); }
      { const double ps[4][2] = {{-1.25, 1.25}, {0.9, 1.45}, {1.0, 1.75}, {-1.2, 1.6}}; q(ps, Rgb{0.45, 0.6, 0.66}); }
      { const double ps[4][2] = {{0.9, 1.45}, {1.4, 1.2}, {1.45, 2.0}, {1.0, 1.75}}; q(ps, Rgb{0.4, 0.55, 0.6}); }
      { const double ps[4][2] = {{-0.15, 2.3}, {-0.05, 2.3}, {-0.05, 2.38}, {-0.15, 2.38}}; q(ps, INK); }
      { const double ps[4][2] = {{0.05, 2.3}, {0.15, 2.3}, {0.15, 2.38}, {0.05, 2.38}}; q(ps, INK); }
    } else if (f.kind == "produce") {  // :825
      const Awn& aw = *f.awn;
      const double u = f.t * e.L, o0 = 1.6, w = 2.6, d = 1.8;
      const double pd[4][2] = {{-1, 0}, {1, 0}, {-1, 1}, {1, 1}};
      for (const auto& pp : pd) {
        const V3 p = at(e, u + (pp[0] * w) / 2, 0, o0 + pp[1] * d);
        tube(out, V3{p[0], 0, p[2]}, V3{p[0], 2.4, p[2]}, 0.04, 5, Rgb{0.85, 0.85, 0.82}, MT());
      }
      Ed ee = e; ee.a = {e.a.x + e.nx * o0, e.a.z + e.nz * o0};
      const int n = 8;
      for (int k = 0; k < n; k++) {
        const double a0 = u - w / 2 + (w * k) / n, a1 = a0 + w / n;
        const Rgb c = k % 2 ? (aw.b ? *aw.b : WHITE) : aw.a;
        out.quad({at(ee, a0, 2.55, 0), at(ee, a1, 2.55, 0), at(ee, a1, 2.3, d), at(ee, a0, 2.3, d)}, {0, 1, 0}, UVQ, c, WT());
        out.quad({at(ee, a0, 2.55, 0), at(ee, a1, 2.55, 0), at(ee, a1, 2.3, d), at(ee, a0, 2.3, d)}, {0, -1, 0}, UVQ, c, WT());
      }
      slab(out, ee, u - w / 2 + 0.15, u + w / 2 - 0.15, 0, 0.85, 0.2, d - 0.2, Rgb{0.55, 0.42, 0.28});
      const Rgb fruit[4] = {{0.9, 0.5, 0.1}, {0.8, 0.12, 0.1}, {0.95, 0.85, 0.2}, {0.35, 0.6, 0.18}};
      for (int k = 0; k < 4; k++) slab(out, ee, u - w / 2 + 0.25 + k * 0.6, u - w / 2 + 0.75 + k * 0.6, 0.85, 1.0, 0.35, d - 0.35, fruit[k]);
    } else if (f.kind == "billboard") {  // :844
      const double u = f.t * e.L, w = jsMin(7, e.L), y0 = H, y1 = H + 3.4;
      for (double s : {-1.0, 1.0}) {
        const V3 p = at(e, u + (s * w) / 2, 0, -0.4);
        tube(out, V3{p[0], y0 - 0.5, p[2]}, V3{p[0], y1, p[2]}, 0.08, 4, GREEN, MT());
      }
      for (int k = 0; k < 4; k++) {
        const V3 a = at(e, u - w / 2 + (w * k) / 4, y0, -0.4), b = at(e, u - w / 2 + (w * (k + 1)) / 4, y0 + 1.2, -0.4);
        tube(out, a, b, 0.04, 4, GREEN, MT());
      }
      for (size_t k = 0; k < f.bands.size(); k++) slab(out, e, u - w / 2, u + w / 2, y0 + 1.2 + k * 0.72, y0 + 1.2 + (k + 1) * 0.72, -0.35, -0.25, f.bands[k], MT());
      const V3 cc = at(e, u, y0 + 1.2 + 1.08, -0.22);  // :856
      SignSpec ss; ss.type = "flat"; ss.text = f.text; ss.h = 0.55; ss.w = w * 0.9; ss.face = "block"; ss.weight = "bold"; ss.colour = WHITE; ss.halo = INK; ss.lit = "front";  // :857
      sign(out, ss, signPoint(cc[0], cc[1], cc[2], jsAtan2(e.nx, e.nz)));
    } else if (f.kind == "portal") {  // :860
      const double u = f.t * e.L, w = jsMin(3.4, e.L - 0.4);
      for (double s : {-1.0, 1.0}) slab(out, e, u + s * w / 2 - 0.25, u + s * w / 2 + 0.25, 0, G - 0.2, 0, 0.35, *f.colour, ST());
      slab(out, e, u - w / 2 - 0.35, u + w / 2 + 0.35, G - 1.1, G + 0.4, 0, 0.4, *f.colour, ST());
      const V3 c = at(e, u, G - 0.35, 0.43);  // :863
      SignSpec ss; ss.type = "flat"; ss.text = f.text; ss.h = 0.4; ss.w = w + 0.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = *f.letters; ss.lit = "front";  // :865
      sign(out, ss, signPoint(c[0], c[1], c[2], jsAtan2(e.nx, e.nz)));
    } else if (f.kind == "open") {  // :868
      const double u0 = f.t0 * e.L, u1 = f.t1 * e.L;
      panel(out, e, u0, u1, 0.02, G - 0.8, 0.07, Rgb{0.2, 0.18, 0.17});
      const int n = (int)jsMax(1, jsRound((u1 - u0) / 2));
      for (int k = 0; k <= n; k++) slab(out, e, u0 + ((u1 - u0) * k) / n - 0.1, u0 + ((u1 - u0) * k) / n + 0.1, 0, G - 0.75, 0.05, 0.25, *f.posts);
      awning(out, e, u0, u1, *f.awn);
    } else if (f.kind == "marlin") {  // :877
      const double u = f.t * e.L, o = 0.14, y0 = G - 0.42;
      auto pt = [&](double du, double dy) { return at(e, u + du, y0 + dy, o); };
      auto q = [&](const double (&ps)[4][2]) { out.quad({pt(ps[0][0], ps[0][1]), pt(ps[1][0], ps[1][1]), pt(ps[2][0], ps[2][1]), pt(ps[3][0], ps[3][1])}, {e.nx, 0, e.nz}, UVQ, WHITE, WT()); };
      { const double ps[4][2] = {{-0.8, -0.05}, {0.6, -0.12}, {0.7, 0.14}, {-0.7, 0.18}}; q(ps); }
      { const double ps[4][2] = {{0.6, -0.04}, {1.5, 0.06}, {1.5, 0.09}, {0.65, 0.08}}; q(ps); }
      { const double ps[4][2] = {{-0.5, 0.16}, {0.35, 0.1}, {0.1, 0.62}, {-0.45, 0.55}}; q(ps); }
      { const double ps[4][2] = {{-0.8, -0.05}, {-1.25, -0.42}, {-1.0, 0.05}, {-1.25, 0.5}}; q(ps); }
    } else if (f.kind == "crab") {  // :888
      const double u = f.t * e.L, y = two ? G + 1.8 : G - 0.4;
      const V3 c = at(e, u - 1.6, y, 0.14);
      for (int k = 0; k < 10; k++) {
        const double a0 = ((double)k / 10) * M_PI * 2, a1 = (((double)k + 1) / 10) * M_PI * 2;
        auto P = [&](double a) -> V3 { return {c[0] + e.tx * jsCos(a) * 0.75, c[1] + jsSin(a) * 0.5, c[2] + e.tz * jsCos(a) * 0.75}; };
        out.quad({c, P(a0), P(a1), P(a1)}, {e.nx, 0, e.nz}, UVQ, RED, WT());
      }
      for (double s : {-1.0, 1.0}) for (int k = 0; k < 4; k++) {
        const V3 p0{c[0] + e.tx * s * 0.6, c[1] - 0.1 - k * 0.08, c[2] + e.tz * s * 0.6};
        const V3 p1{c[0] + e.tx * s * (1.15 + k * 0.05), c[1] - 0.45 - k * 0.12, c[2] + e.tz * s * (1.15 + k * 0.05)};
        tube(out, p0, p1, 0.05, 4, RED, WT());
      }
      for (double s : {-1.0, 1.0}) {
        const V3 p0{c[0] + e.tx * s * 0.5, c[1] + 0.35, c[2] + e.tz * s * 0.5};
        const V3 p1{c[0] + e.tx * s * 0.95, c[1] + 0.9, c[2] + e.tz * s * 0.95};
        tube(out, p0, p1, 0.08, 5, RED, WT());
        prism(out, p1[0], p1[2], p1[1] - 0.05, p1[1] + 0.3, 0.17, 6, RED, WT());
      }
      const V3 t = at(e, u + 1.0, y, 0.16);  // :908
      SignSpec ss; ss.type = "flat"; ss.text = f.text; ss.h = 0.42; ss.w = jsMin(4, e.L * 0.6); ss.face = "slab"; ss.weight = "bold"; ss.colour = WHITE; ss.panel = RED; ss.lit = "front";  // :909
      sign(out, ss, signPoint(t[0], t[1], t[2], jsAtan2(e.nx, e.nz)));
    }
  }
}

// pier39-style.ts:613 one Pier 39 building in its style
inline void pier39Building(long long id, MeshBuilder& out, const Fit& fit) {
  const P39Style& st = P39_STYLES().at(id);
  std::vector<double> walkMids;
  for (const Ed& e : edgesOf(fit, id).eds) if (e.kind == 's' && e.L >= 2 && fit.groundAt) walkMids.push_back(fit.groundAt((e.a.x + e.b.x) / 2 + e.nx * 1.5, (e.a.z + e.b.z) / 2 + e.nz * 1.5));
  double mn = INFINITY;
  for (double v : walkMids) mn = jsMin(mn, v);
  const double lift = jsMax(0, walkMids.size() ? mn : (fit.groundAt ? fit.groundAt(0, 0) : (fit.grade ? *fit.grade : 0)));
  const size_t v0 = out.positions.size() / 3, s0 = out.signs.size();  // :621
  drawBuilding(out, fit, id, st);
  if (lift > 0.05) {
    for (size_t i = v0; i < out.positions.size() / 3; i++) out.positions[i * 3 + 1] += lift;
    for (size_t i = s0; i < out.signs.size(); i++) out.signs[i].y = out.signs[i].y + lift;  // :625
  }
  // :633 the skirt of dark piles
  const Ring ring = edgesOf(fit, id).ring;
  double low = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 q = ring[i], r = ring[(i + 1) % ring.size()];
    low = jsMin(low, fit.groundAt ? fit.groundAt(q.x, q.z) : 0);
    low = jsMin(low, fit.groundAt ? fit.groundAt((q.x + r.x) / 2, (q.z + r.z) / 2) : 0);
  }
  if (lift > 0.05 || low < -0.05) { TowerFace sk; sk.kind = FaceKind::blank; sk.wall = Rgb{0.32, 0.28, 0.24}; sk.material = "clapboard"; faceBand(out, ring, low, lift + 0.05, sk); }
}

// ---- the galleries ---------------------------------------------------------------------------------------------------
constexpr double P39_DECK_NORTH = 95;                       // :1123
constexpr double LANE_HALF = 0.9, LANE_CLEAR = 1.6;         // :1127
constexpr double LANE_SOUTH = -146.6;                       // :1133
constexpr Rgb LANE{0.2, 0.56, 0.3}, LANE_PAINT{0.94, 0.94, 0.9};  // :1134

// pier39-style.ts:1136 how far (x, z) is from the middle of the nearest of the bikeway's ways
inline double laneOff(double x, double z) {
  double best = INFINITY;
  for (const auto& p : PIER39_ROUTE()) {
    for (size_t i = 1; i < p.size(); i++) {
      const P2 a = p[i - 1], b = p[i];
      const double dx = b.x - a.x, dz = b.z - a.z;
      const double dd = dx * dx + dz * dz;
      const double t = jsMax(0, jsMin(1, ((x - a.x) * dx + (z - a.z) * dz) / (dd == 0 || std::isnan(dd) ? 1e-9 : dd)));
      best = jsMin(best, jsHypot({a.x + dx * t - x, a.z + dz * t - z}));
    }
  }
  return best;
}

using GroundFn = std::function<double(double, double)>;

// pier39-style.ts:1187 a lane marking's bicycle
inline void bicycle(MeshBuilder& out, double cx, double cz, double fx, double fz, const GroundFn& gr) {
  auto W = [&](double u, double v) -> V3 { const double x = cx + fx * u - fz * v, z = cz + fz * u + fx * v; return {x, gr(x, z) + 0.085, z}; };
  auto stroke = [&](double u0, double v0, double u1, double v1, double w = 0.06) {
    const double L = jsOr1(jsHypot({u1 - u0, v1 - v0})), nu = (-(v1 - v0) / L) * w, nv = ((u1 - u0) / L) * w;
    out.quad({W(u0 - nu, v0 - nv), W(u1 - nu, v1 - nv), W(u1 + nu, v1 + nv), W(u0 + nu, v0 + nv)}, {0, 1, 0}, UVQ, LANE_PAINT, TT());
  };
  for (double v : {-0.48, 0.48}) {
    for (int k = 0; k < 12; k++) {
      const double a0 = ((double)k / 12) * M_PI * 2, a1 = (((double)k + 1) / 12) * M_PI * 2;
      stroke(jsSin(a0) * 0.3, v + jsCos(a0) * 0.3, jsSin(a1) * 0.3, v + jsCos(a1) * 0.3, 0.035);
    }
  }
  stroke(0, -0.48, 0.42, -0.12);
  stroke(0.42, -0.12, 0, 0);
  stroke(0, -0.48, 0, 0);
  stroke(0, 0, 0.42, 0.28);
  stroke(0.42, -0.12, 0.42, 0.28);
  stroke(0.42, 0.28, 0, 0.48);
  stroke(0.42, 0.28, 0.58, 0.22);
  stroke(0.48, -0.22, 0.48, -0.02, 0.07);
}

// pier39-style.ts:1154 a green cycle lane along one of the bikeway's ways
inline void cycleLane(MeshBuilder& out, const std::vector<P2>& pts, const GroundFn& gr, const std::function<bool(double)>& mine) {
  const int N = (int)pts.size();
  std::vector<P2> side;
  for (int i = 0; i < N; i++) {
    const P2 a = pts[std::max(0, i - 1)], b = pts[std::min(N - 1, i + 1)];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    side.push_back({-(b.z - a.z) / L, (b.x - a.x) / L});
  }
  auto P = [&](int i, double o, double dy) -> V3 { const double x = pts[i].x + side[i].x * o, z = pts[i].z + side[i].z * o; return {x, gr(x, z) + dy, z}; };
  for (int i = 1; i < N; i++) {
    if (!mine((pts[i - 1].z + pts[i].z) / 2) || (pts[i - 1].z + pts[i].z) / 2 < LANE_SOUTH) continue;
    out.quad({P(i - 1, LANE_HALF, 0.06), P(i, LANE_HALF, 0.06), P(i, -LANE_HALF, 0.06), P(i - 1, -LANE_HALF, 0.06)}, {0, 1, 0}, UVQ, LANE, TT());
    for (double o : {LANE_HALF - 0.04, -(LANE_HALF - 0.04)}) {
      out.quad({P(i - 1, o + 0.05, 0.075), P(i, o + 0.05, 0.075), P(i, o - 0.05, 0.075), P(i - 1, o - 0.05, 0.075)}, {0, 1, 0}, UVQ, LANE_PAINT, TT());
    }
  }
  double run = 0, next = 9, flip = 1;  // :1173 the bicycles
  for (int i = 1; i < N; i++) {
    const P2 a = pts[i - 1], b = pts[i];
    const double L = jsHypot({b.x - a.x, b.z - a.z});
    while (next <= run + L) {
      const double f = (next - run) / L, cx = a.x + (b.x - a.x) * f, cz = a.z + (b.z - a.z) * f;
      if (mine(cz) && cz > LANE_SOUTH) bicycle(out, cx, cz, ((b.x - a.x) / L) * flip, ((b.z - a.z) / L) * flip, gr);
      next += 24;
      flip = -flip;
    }
    run += L;
  }
}

// pier39-style.ts:932 the upper galleries, their stairs, the main walk's furniture, the cycle lane; part 0/1/2 south/middle/north
inline void pier39Galleries(MeshBuilder& out, const Fit& fit, int part = -1) {
  auto partOf = [](double z) { return z < -60 ? 0 : z < 35 ? 1 : 2; };
  const std::function<bool(double)> mine = [&](double z) { return part < 0 || partOf(z) == part; };
  const GroundFn gr = [&](double x, double z) { return fit.groundAt ? fit.groundAt(x, z) : 0.0; };
  auto floorGr = [&](double x, double z) { return z > P39_DECK_NORTH ? jsMax(gr(x, z), 0) : gr(x, z); };
  const double W = 1.35;
  struct P3 { double x, z, y; };
  for (const GalleryRow& g : P39_GALLERY()) {  // :945
    double acc = 0;
    for (const auto& q : g.p) acc = acc + q[1];
    if (!mine(acc / g.p.size())) continue;
    std::vector<P3> p;
    for (const auto& q : g.p) p.push_back({q[0], q[1], floorGr(q[0], q[1]) + P39_G});
    for (size_t i = 0; i + 1 < p.size(); i++) {
      const P3 a = p[i], b = p[i + 1];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.05) continue;
      const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = -tz, nz = tx;
      auto Q = [&](double u, double o, double dy) -> V3 { const double y = a.y + ((b.y - a.y) * u) / L; return {a.x + tx * u + nx * o, y + dy, a.z + tz * u + nz * o}; };
      out.quad({Q(0, -W, 0), Q(L, -W, 0), Q(L, W, 0), Q(0, W, 0)}, {0, 1, 0}, UVQ, DECK, WT());
      const double deep = g.b != 0 ? 0.75 : 0.32;
      for (double o : {-W, W}) out.quad({Q(0, o, -deep), Q(L, o, -deep), Q(L, o, 0.06), Q(0, o, 0.06)}, {nx * jsSign(o), 0, nz * jsSign(o)}, UVQ, BEAM, WT());
      out.quad({Q(0, -W, -deep), Q(L, -W, -deep), Q(L, W, -deep), Q(0, W, -deep)}, {0, -1, 0}, UVQ, Rgb{0.28, 0.23, 0.18}, WT());
      const double left = i < g.r.size() ? g.r[i][0] : 1, right = i < g.r.size() ? g.r[i][1] : 1;
      const double cut0 = i == 0 && g.j[0] != 0 ? 1.5 : 0, cut1 = i == p.size() - 2 && g.j[1] != 0 ? 1.5 : 0;
      const double sides[2][2] = {{-1, left}, {1, right}};
      for (const auto& so : sides) {
        const double side = so[0], open = so[1];
        if (open == 0) continue;
        const double o = side * (W - 0.06);
        const double u0 = cut0, u1 = L - cut1;
        const int np = (int)jsMax(1, jsRound(L / 3));
        for (int k = 0; k <= np; k++) {
          const double u = jsMin(L - 0.1, jsMax(0.1, (L * k) / np));
          const V3 top = Q(u, side * (W - 0.12), -deep);
          const V3 foot{top[0], gr(top[0], top[2]), top[2]};
          if (laneOff(top[0], top[2]) >= LANE_CLEAR) P39::beam(out, foot, top, 0.12, BEAM, WT());
          if (k < np) P39::beam(out, Q(u, side * (W - 0.12), -deep - 0.95), Q(jsMin(L, u + 0.95), side * (W - 0.12), -deep), 0.06, BEAM, WT());
          if (k > 0) P39::beam(out, Q(u, side * (W - 0.12), -deep - 0.95), Q(jsMax(0, u - 0.95), side * (W - 0.12), -deep), 0.06, BEAM, WT());
        }
        if (u1 - u0 < 0.3) continue;
        P39::beam(out, Q(u0, o, 1.05), Q(u1, o, 1.05), 0.06, RAIL, WT());
        P39::beam(out, Q(u0, o, 0.15), Q(u1, o, 0.15), 0.04, RAIL, WT());
        const int posts = (int)jsMax(1, jsRound((u1 - u0) / 2.2));
        for (int k = 0; k <= posts; k++) { const double u = u0 + ((u1 - u0) * k) / posts; P39::beam(out, Q(u, o, 0), Q(u, o, 1.12), 0.06, RAIL, WT()); }
        if (g.b != 0) {
          for (int k = 0; k < posts; k++) {
            const double ua = u0 + ((u1 - u0) * k) / posts, ub = u0 + ((u1 - u0) * (k + 1)) / posts;
            P39::beam(out, Q(ua, o, 0.15), Q(ub, o, 1.0), 0.035, RAIL, WT());
            P39::beam(out, Q(ub, o, 0.15), Q(ua, o, 1.0), 0.035, RAIL, WT());
          }
        } else {
          const int n = (int)std::floor((u1 - u0) / 0.4);
          for (int k = 1; k < n; k++) {
            const double u = u0 + k * 0.4;
            const V3 lo = Q(u, o, 0.15), hi = Q(u, o, 1.02);
            const std::array<V3, 4> qq = {V3{lo[0] - tx * 0.03, lo[1], lo[2] - tz * 0.03}, V3{lo[0] + tx * 0.03, lo[1], lo[2] + tz * 0.03}, V3{hi[0] + tx * 0.03, hi[1], hi[2] + tz * 0.03}, V3{hi[0] - tx * 0.03, hi[1], hi[2] - tz * 0.03}};
            out.quad(qq, {nx * side, 0, nz * side}, UVQ, RAIL, WT());
            out.quad(qq, {-nx * side, 0, -nz * side}, UVQ, RAIL, WT());
          }
        }
      }
    }
    for (size_t i = 1; i + 1 < p.size(); i++) {  // :1005 the corners
      const P3 c = p[i];
      out.quad({V3{c.x - W, c.y - 0.005, c.z - W}, V3{c.x + W, c.y - 0.005, c.z - W}, V3{c.x + W, c.y - 0.005, c.z + W}, V3{c.x - W, c.y - 0.005, c.z + W}}, {0, 1, 0}, UVQ, DECK, WT());
    }
    for (size_t k : {(size_t)0, p.size() - 1}) if (g.j[k ? 1 : 0] != 0) {
      const P3 c = p[k];
      out.quad({V3{c.x - W, c.y - 0.008, c.z - W}, V3{c.x + W, c.y - 0.008, c.z - W}, V3{c.x + W, c.y - 0.008, c.z + W}, V3{c.x - W, c.y - 0.008, c.z + W}}, {0, 1, 0}, UVQ, DECK, WT());
    }
  }

  // :1016 THE STAIRS
  const auto& STAIRS = P39_STAIRS();
  for (size_t si = 0; si < STAIRS.size(); si++) {
    const StairRow& s = STAIRS[si];
    if (!mine(s.top[1])) continue;
    std::vector<P2> pts;
    pts.push_back({s.foot[0], s.foot[1]});
    for (const auto& m : s.mid) pts.push_back({m[0], m[1]});
    pts.push_back({s.top[0], s.top[1]});
    const double y0 = gr(pts[0].x, pts[0].z), y1 = floorGr(pts.back().x, pts.back().z) + P39_G;
    double total = 0;
    for (size_t i = 1; i < pts.size(); i++) total += jsHypot({pts[i].x - pts[i - 1].x, pts[i].z - pts[i - 1].z});
    if (total < 0.5) continue;
    if (total < 4.5) {  // :1024
      const P2 a = pts[0], b = pts.back();
      const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
      pts = {P2{b.x - ((b.x - a.x) / L) * 6, b.z - ((b.z - a.z) / L) * 6}, b};
      total = 6;
    }
    const double width = si == 8 ? 2.6 : 1.5;
    if (pts.size() == 2 && total > 7) {  // :1032
      const P2 a = pts[0], b = pts[1];
      pts.insert(pts.begin() + 1, P2{(a.x + b.x) / 2, (a.z + b.z) / 2});
    }
    double run = 0;
    for (size_t i = 0; i + 1 < pts.size(); i++) {
      const P2 a = pts[i], b = pts[i + 1];
      const double L = jsHypot({b.x - a.x, b.z - a.z});
      if (L < 0.05) continue;
      const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = -tz, nz = tx;
      const double landing = i > 0 ? 0.6 : 0, landingEnd = i + 2 < pts.size() ? 0.6 : 0;
      const double ya = y0 + ((y1 - y0) * run) / total, yb = y0 + ((y1 - y0) * (run + L)) / total;
      run += L;
      const double fa = landing, fb = L - landingEnd;
      const int n = (int)jsMax(2, jsRound((yb - ya) / 0.19));
      auto Pt = [&](double u, double o, double y) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
      for (int k = 0; k < n; k++) {
        const double u = fa + ((fb - fa) * (k + 0.5)) / n, y = ya + ((yb - ya) * (k + 1)) / n;
        const V3 c = Pt(u, 0, y - 0.03);
        boxAlong(out, c[0], c[1], c[2], ((fb - fa) / n) * 0.55, 0.035, width / 2, jsAtan2(-tz, tx), STEP, WT());
      }
      const double lands[2][3] = {{0, fa, ya}, {fb, L, yb}};
      for (const auto& ld : lands) {  // :1054
        const double u0 = ld[0], u1 = ld[1], y = ld[2];
        if (u1 - u0 < 0.05) continue;
        const V3 c = Pt((u0 + u1) / 2, 0, y - 0.04);
        boxAlong(out, c[0], c[1], c[2], (u1 - u0) / 2 + width / 2, 0.05, width / 2 + 0.05, jsAtan2(-tz, tx), STEP, WT());
        const V3 foot = Pt((u0 + u1) / 2, 0, 0);
        for (double o : {-1.0, 1.0}) P39::beam(out, V3{foot[0] + nx * o * width / 2, gr(foot[0], foot[2]), foot[2] + nz * o * width / 2}, V3{foot[0] + nx * o * width / 2, y - 0.08, foot[2] + nz * o * width / 2}, 0.09, BEAM, WT());
      }
      for (double o : {-1.0, 1.0}) {  // :1062
        const V3 s0 = Pt(fa, o * (width / 2 + 0.05), ya - 0.3), s1 = Pt(fb, o * (width / 2 + 0.05), yb - 0.05);
        P39::beam(out, s0, s1, 0.11, BEAM, WT());
        const V3 h0 = Pt(fa, o * (width / 2 + 0.02), ya + 0.92), h1 = Pt(fb, o * (width / 2 + 0.02), yb + 0.92);
        tube(out, h0, h1, 0.035, 6, RAILBLUE, MT());
        const int nb = (int)jsMax(1, jsRound((fb - fa) / 1.6));
        for (int k = 0; k <= nb; k++) {
          const double u = fa + ((fb - fa) * k) / nb, y = ya + ((yb - ya) * k) / nb;
          tube(out, Pt(u, o * (width / 2 + 0.02), y), Pt(u, o * (width / 2 + 0.02), y + 0.92), 0.025, 5, RAILBLUE, MT());
        }
      }
      if (yb - gr(Pt(fb, 0, 0)[0], Pt(fb, 0, 0)[2]) > 1.6) {  // :1074
        const V3 m = Pt(fb - 0.3, 0, 0);
        P39::beam(out, V3{m[0], gr(m[0], m[2]), m[2]}, V3{m[0], yb - 0.25, m[2]}, 0.1, BEAM, WT());
      }
    }
  }

  // :1082 THE MAIN WALK'S FURNITURE
  for (const FurnitureRow& f : P39_FURNITURE()) {
    const double x = f.p[0], z = f.p[1], g = gr(x, z);
    if (!mine(z)) continue;
    const double tx = jsSin(f.h), tz = jsCos(f.h);
    if (f.kind == "l") {
      prism(out, x, z, g, g + 0.5, 0.16, 8, BLUE, MT());
      tube(out, V3{x, g + 0.5, z}, V3{x, g + 4.4, z}, 0.06, 8, BLUE, MT());
      prism(out, x, z, g + 4.4, g + 4.9, 0.2, 8, Rgb{0.95, 0.95, 0.9}, GT());
      prism(out, x, z, g + 4.9, g + 5.05, 0.24, 8, BLUE, MT());
      for (double s : {-1.0, 1.0}) {
        const double ax = x + tz * s * 0.08, az = z - tx * s * 0.08;
        tube(out, V3{ax, g + 3.9, az}, V3{ax + tz * s * 0.55, g + 3.9, az - tx * s * 0.55}, 0.02, 4, BLUE, MT());
        const V3 b0{ax + tz * s * 0.1, g + 2.6, az - tx * s * 0.1}, b1{ax + tz * s * 0.55, g + 2.6, az - tx * s * 0.55};
        for (double sg : {-1.0, 1.0}) out.quad({b0, b1, V3{b1[0], g + 3.85, b1[2]}, V3{b0[0], g + 3.85, b0[2]}}, {tx * sg, 0, tz * sg}, UVQ, BLUE, WT());
        const V3 mid{(b0[0] + b1[0]) / 2, g + 3.2, (b0[2] + b1[2]) / 2};  // :1097
        for (double sg : {-1.0, 1.0}) {  // :1098
          SignSpec ss; ss.type = "flat"; ss.text = "39"; ss.h = 0.22; ss.w = 0.4; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = WHITE; ss.lit = "none"; ss.standoff = 0.01;
          sign(out, ss, signPoint(mid[0] + tx * sg * 0.01, mid[1], mid[2] + tz * sg * 0.01, jsAtan2(tx * sg, tz * sg)));
        }
      }
    } else {
      const double hd = jsAtan2(-tz, tx);
      boxAlong(out, x, g + 0.45, z, 1.0, 0.04, 0.22, hd, Rgb{0.55, 0.42, 0.3}, WT());
      boxAlong(out, x - tx * 0.2, g + 0.75, z - tz * 0.2, 1.0, 0.12, 0.03, hd, Rgb{0.55, 0.42, 0.3}, WT());
      for (double s : {-1.0, 1.0}) {
        const double lx = x + tx * s * 0.85, lz = z + tz * s * 0.85;
        boxAlong(out, lx, g + 0.22, lz, 0.05, 0.22, 0.2, hd, Rgb{0.25, 0.25, 0.27}, MT());
        const double bx = x + tx * s * 1.6, bz = z + tz * s * 1.6;
        prism(out, bx, bz, g, g + 0.75, 0.38, 10, Rgb{0.45, 0.3, 0.2}, WT());
        prism(out, bx, bz, g + 0.2, g + 0.26, 0.4, 10, Rgb{0.25, 0.25, 0.27}, MT());
        prism(out, bx, bz, g + 0.6, g + 0.66, 0.4, 10, Rgb{0.25, 0.25, 0.27}, MT());
        prism(out, bx, bz, g + 0.75, g + 1.05, 0.34, 8, p39hash(bx, bz) > 0.5 ? Rgb{0.85, 0.25, 0.3} : Rgb{0.95, 0.75, 0.2}, surfaceTag("foliage"));
      }
    }
  }

  // :1119 THE PIER 39 BIKEWAY's lane
  for (const auto& w : PIER39_ROUTE()) cycleLane(out, w, gr, mine);
}

// pier39-style.ts:1242 PIER39_STYLE (all but pier39FlyerKiosk, which is in sf_pier39_style.hpp)
inline long long styleId(const std::string& key) {
  static const std::map<std::string, long long> M = {
      {"pier39A", 466623895LL}, {"pier39AtmBooth", 466623896LL}, {"pier39FogHarbor", 128240149LL}, {"pier39B", 128240115LL},
      {"pier39C", 128240130LL}, {"pier39D", 128240133LL}, {"pier39E", 128240139LL}, {"pier39F", 128240107LL},
      {"pier39G", 128240116LL}, {"pier39H", 128240142LL}, {"pier39I", 128240126LL}, {"pier39J", 128240148LL},
      {"pier39K", 128240134LL}, {"pier39L", 128240131LL}, {"pier39M", 128240119LL}, {"pier39N", 128240135LL},
      {"pier39O", 128240136LL}, {"pier39P", 128240146LL}, {"pier39Q", 288396171LL},
  };
  const auto it = M.find(key);
  return it == M.end() ? 0 : it->second;
}
inline int galleriesPart(const std::string& key) {
  return key == "pier39GalleriesSouth" ? 0 : key == "pier39GalleriesMiddle" ? 1 : key == "pier39GalleriesNorth" ? 2 : -1;
}
inline bool partsHas(const std::string& key) { return styleId(key) != 0 || galleriesPart(key) >= 0; }
inline bool partsBuild(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (const long long id = styleId(key)) { pier39Building(id, out, fit); return true; }
  if (const int part = galleriesPart(key); part >= 0) { pier39Galleries(out, fit, part); return true; }
  return false;
}

}  // namespace sf_pier39_style_ts
}  // namespace geo
