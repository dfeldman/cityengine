// lmF4 (l): paris/bugs/stravinsky-square.ts. Line-by-line; `// stravinsky-square.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "kit.hpp"
#include "fit.hpp"
#include "models.hpp"

namespace geo {
namespace lmf4 {
namespace stravinsky_ts {
inline const Rgb WHITE = {0.92, 0.92, 0.9};  // :9

// stravinsky-square.ts:11
inline void pipe(MeshBuilder& out, double x, double z, double h, double r, double deg, double y0 = 0) {
  const double metal = surfaceTag("metal");
  const double dx = jsSin((deg * M_PI) / 180), dz = jsCos((deg * M_PI) / 180);
  prism(out, x, z, y0, y0 + 0.25, r * 1.25, 14, {0.7, 0.7, 0.68}, surfaceTag("concrete"));
  prism(out, x, z, y0 + 0.25, y0 + h, r, 14, WHITE, metal, r, false);
  const double R = r * 1.3;
  V3 prev = {x, y0 + h, z};
  const int n = 6;
  for (int i = 1; i <= n; i++) {
    const double a = ((double)i / n) * (M_PI / 2);
    const V3 q = {x + dx * R * (1 - jsCos(a)), y0 + h + R * jsSin(a), z + dz * R * (1 - jsCos(a))};
    beam(out, prev, q, r, WHITE);
    prev = q;
  }
  const double mx = prev[0], my = prev[1], mz = prev[2];
  const double ux = -dz, uz = dx;
  const int ring = 16;
  for (int i = 0; i < ring; i++) {
    const double a0 = ((double)i / ring) * M_PI * 2, a1 = ((double)(i + 1) / ring) * M_PI * 2;
    auto P = [&](double a, double rr, double out_) -> V3 { return {mx + ux * jsCos(a) * rr + dx * out_, my + jsSin(a) * rr, mz + uz * jsCos(a) * rr + dz * out_}; };
    beam(out, P(a0, r * 1.18, 0.12), P(a1, r * 1.18, 0.12), 0.06, WHITE);
    out.quad({{P(a0, 0, 0.05), P(a0, r * 1.12, 0.1), P(a1, r * 1.12, 0.1), P(a1, 0, 0.05)}}, {dx, 0, dz}, UVQ, {0.32, 0.33, 0.34}, metal);
  }
}

// stravinsky-square.ts:39
inline void rail(MeshBuilder& out, const V3& a, const V3& b) {
  const Rgb grey = {0.42, 0.44, 0.46};
  const double L = jsHypot({b[0] - a[0], b[2] - a[2]});
  const double n = std::max(1.0, jsRound(L / 1.5));
  for (int i = 0; i <= (int)n; i++) {
    const double t = i / n;
    const double x = a[0] + (b[0] - a[0]) * t, z = a[2] + (b[2] - a[2]) * t, y = a[1] + (b[1] - a[1]) * t;
    beam(out, {x, y, z}, {x, y + 1.1, z}, 0.025, grey);
  }
  beam(out, {a[0], a[1] + 1.1, a[2]}, {b[0], b[1] + 1.1, b[2]}, 0.03, grey);
  beam(out, {a[0], a[1] + 0.55, a[2]}, {b[0], b[1] + 0.55, b[2]}, 0.02, grey);
}

// stravinsky-square.ts:52
inline void glassRoof(MeshBuilder& out, const std::function<double(double, double)>& g) {
  const V3 W0 = {-16.6, g(-16.6, -10.0) + 0.9, -10.0}, W1 = {16.9, g(16.9, 47.9) + 0.9, 47.9};
  const V3 E0 = {-9.2, g(-9.2, -14.3) + 0.3, -14.3}, E1 = {22.4, g(22.4, 45.2) + 0.3, 45.2};
  const double glass = surfaceTag("glass");
  const Rgb steel = {0.5, 0.52, 0.55};
  auto L = [&](const V3& p, const V3& q, double t) -> V3 { return {p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t, p[2] + (q[2] - p[2]) * t}; };
  const int n = 34, m = 4;
  for (int i = 0; i < n; i++) {
    const V3 a0 = L(W0, W1, (double)i / n), a1 = L(W0, W1, (double)(i + 1) / n), b0 = L(E0, E1, (double)i / n), b1 = L(E0, E1, (double)(i + 1) / n);
    for (int j = 0; j < m; j++) {
      const V3 p = L(a0, b0, (double)j / m), q = L(a1, b1, (double)j / m), r = L(a1, b1, (double)(j + 1) / m), s = L(a0, b0, (double)(j + 1) / m);
      out.quad({{p, q, r, s}}, {0.06, 0.99, -0.03}, UVQ, {0.24, 0.3, 0.34}, glass);
      out.quad({{s, r, q, p}}, {0.06, 0.99, -0.03}, UVQ, {0.24, 0.3, 0.34}, glass);
    }
    beam(out, a0, b0, 0.05, steel);
  }
  for (int j = 0; j <= m; j++) beam(out, L(W0, E0, (double)j / m), L(W1, E1, (double)j / m), 0.05, steel);
  const V3 pq[2][2] = {{W0, W1}, {E0, E1}};
  for (const auto& pr : pq) {
    const V3& p = pr[0];
    const V3& q = pr[1];
    const double dirx = q[0] - p[0], dirz = q[2] - p[2], l = jsHypot({dirx, dirz});
    out.quad({{{p[0], 0, p[2]}, {q[0], 0, q[2]}, {q[0], q[1], q[2]}, {p[0], p[1], p[2]}}}, {dirz / l, 0, -dirx / l}, UVQ, {0.6, 0.6, 0.58}, surfaceTag("concrete"));
  }
  rail(out, W0, W1);
  rail(out, E0, E1);
  rail(out, W0, E0);
  rail(out, W1, E1);
}

using Pal = std::map<char, Rgb>;
// stravinsky-square.ts:91
inline void mural(MeshBuilder& out, const std::array<double, 2>& a, const std::array<double, 2>& b, double y0, double y1, const std::vector<std::string>& rows, const Pal& pal, double lift = 0) {
  y0 += lift;
  y1 += lift;
  const double tag = surfaceTag("stucco");
  const double dx = b[0] - a[0], dz = b[1] - a[1], L = jsHypot({dx, dz});
  const double nx = dz / L, nz = -dx / L;
  const int H = (int)rows.size();
  int Wd = 0;
  for (const std::string& r : rows) Wd = std::max(Wd, (int)r.size());
  for (int j = 0; j < H; j++) for (int i = 0; i < Wd; i++) {
    if (i >= (int)rows[j].size()) continue;
    const char ch = rows[j][i];
    const auto it = pal.find(ch);
    if (it == pal.end()) continue;
    const Rgb c = it->second;
    const double t0 = (double)i / Wd, t1 = (double)(i + 1) / Wd;
    const double yb = y1 - ((double)(j + 1) / H) * (y1 - y0), yt = y1 - ((double)j / H) * (y1 - y0);
    auto P = [&](double t, double y) -> V3 { return {a[0] + dx * t + nx * 0.06, y, a[1] + dz * t + nz * 0.06}; };
    out.quad({{P(t0, yb), P(t1, yb), P(t1, yt), P(t0, yt)}}, {nx, 0, nz}, UVQ, c, tag);
  }
}

inline const std::vector<std::string> CHUT = {  // :117
  "wwwwwwwwwwww", "wwwwkkkkwwww", "wwwkggggkwww", "wwkgggggkkww", "wwkgwwkggkww", "wwkgwkkgggkw", "wwkgggggggkw", "wrkggggkggkw", "wrrkgggkggkw",
  "wrwkggggggkw", "wwwkggkkkgkw", "wwwwkgkwkgkw", "wwwwkgkwkkww", "wwwwkkkwkgww", "wwwwwkgkkgww", "wwwwwkgkggww", "wwwwwwkgggww", "wwwwwwwkkwww"};
inline const std::vector<std::string> FAIREY = {  // :138
  "BBBBBBBBBBBBBB", "BbbbbbbbbbbbbB", "BbBBBppppBBBbB", "BbBBppPPppBBbB", "BbBppPccPppBbB", "BbBppPccPppBbB", "BbBBpPPPPpBBbB", "BbBppPPPPppBbB",
  "BbBpPPPPPPpBbB", "BbBpPPPPPPpBbB", "BbBpPwwwwPpBbB", "BbBpPwkkwPpBbB", "BbBpPwwwwPpBbB", "BbBpPPPPPPpBbB", "BbBppPPPPppBbB", "BbBBBppppBBBbB",
  "BbbbbbbbbbbbbB", "BBwwwwwwwwwwBB", "BBBBBBBBBBBBBB"};
inline const std::vector<std::string> INVADER = {  // :160
  "..ww.....ww..", "...ww...ww...", "..wwwwwwwww..", ".wwrwwwwgwww.", "wwwwwwwwwwwww", "w.wwwwwwwww.w", "w.w.......w.w", "...gg...gg..."};

// stravinsky-square.ts:172
inline void stravinskySquare(MeshBuilder& out, const Fit& fit) {
  auto g = [&](double x, double z) -> double { return fit.groundAt ? fit.groundAt(x, z) : 0.0; };
  auto gw = [&](const std::array<double, 2>& a, const std::array<double, 2>& b) { return std::min(g(a[0] + 0.8, a[1]), g(b[0] + 0.8, b[1])); };
  const double face = 118;
  const double p1[4][2] = {{-1.1, 15.8}, {-0.4, 17.3}, {0.4, 18.9}, {1.3, 20.3}};
  for (const auto& q : p1) pipe(out, q[0], q[1], 8.5, 0.7, face, g(q[0], q[1]));
  const double p2[3][2] = {{9.5, 35.7}, {10.2, 37.2}, {11.0, 38.7}};
  for (const auto& q : p2) pipe(out, q[0], q[1], 3.2, 0.6, face, g(q[0], q[1]));
  pipe(out, -8.3, 2.5, 3.0, 0.65, face, g(-8.3, 2.5));
  for (int i = 0; i < 5; i++) prism(out, -10.5 + i * 0.35, 4.5 + i * 0.6, g(-10, 5), g(-10, 5) + 3.2, 0.09, 8, WHITE, surfaceTag("metal"));

  glassRoof(out, g);

  const Rgb grey = {0.55, 0.55, 0.55}, k = {0.13, 0.13, 0.14}, w = {0.88, 0.87, 0.84}, r = {0.75, 0.15, 0.13};
  mural(out, {-21.0, -15.3}, {-16.5, -7.7}, 2, 19, CHUT, {{'w', w}, {'k', k}, {'g', grey}, {'r', r}}, gw({-21.0, -15.3}, {-16.5, -7.7}));
  const Rgb B = {0.27, 0.42, 0.6}, b = {0.48, 0.62, 0.74}, p = {0.72, 0.8, 0.84}, P = {0.36, 0.5, 0.66}, c = {0.92, 0.88, 0.76};
  mural(out, {-13.4, -2.6}, {-10.4, 2.8}, 4, 22, FAIREY, {{'B', B}, {'b', b}, {'p', p}, {'P', P}, {'c', c}, {'w', {0.93, 0.9, 0.82}}, {'k', {0.2, 0.25, 0.32}}}, gw({-13.4, -2.6}, {-10.4, 2.8}));
  mural(out, {-10.4, 2.8}, {-7.4, 8.1}, 12, 20, INVADER, {{'w', {0.94, 0.94, 0.92}}, {'g', {0.45, 0.46, 0.48}}, {'r', r}}, gw({-10.4, 2.8}, {-7.4, 8.1}));
  const Rgb tags[6] = {{0.82, 0.3, 0.55}, {0.18, 0.18, 0.2}, {0.3, 0.42, 0.75}, {0.9, 0.86, 0.8}, {0.7, 0.2, 0.2}, {0.2, 0.55, 0.45}};
  const std::array<double, 2> segs[3][2] = {{{-21.0, -15.3}, {-16.5, -7.7}}, {{-13.4, -2.6}, {-10.4, 2.8}}, {{-10.4, 2.8}, {-7.4, 8.1}}};
  for (int si = 0; si < 3; si++) {
    const auto& a = segs[si][0];
    const auto& bb = segs[si][1];
    std::string row;
    for (int i = 0; i < 10; i++) row += "abcdef"[(i * 7 + si * 3) % 6];
    const std::string rev(row.rbegin(), row.rend());
    mural(out, a, bb, 0.3, 3.8, {row, rev}, {{'a', tags[0]}, {'b', tags[1]}, {'c', tags[2]}, {'d', tags[3]}, {'e', tags[4]}, {'f', tags[5]}}, gw(a, bb));
  }
}
}  // namespace stravinsky_ts
}  // namespace lmf4
}  // namespace geo
