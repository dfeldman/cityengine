// models.ts — the three primitives the landmark kit draws with: box, disc, prism (and the BODY/FIXED/EMIT tags, Rgb).
// Line-by-line port of src/render/models.ts:15-26 (consts), box :29, prism :849, disc :1411. Everything else in models.ts
// (car, bus, lathe, tube, wheel, street furniture ...) is not ported yet. docs/archive/NATIVE-PORT-PLAN.md workstream A.
#pragma once
#include "../mesh_builder.hpp"

namespace geo {

using Rgb = V3;
constexpr double BODY = 1;     // models.ts:17 recoloured per copy
constexpr double FIXED = 0;    // models.ts:18 keeps its built colour
constexpr double EMIT = 0.5;   // models.ts:26

/** the unit-quad uvs every kit primitive passes: [[0,0],[1,0],[1,1],[0,1]] */
inline const std::array<V2, 4> UVQ = {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// models.ts:29 — An axis-aligned box from its centre and half-extents. Six quads.
inline void box(MeshBuilder& out, double cx, double cy, double cz, double hx, double hy, double hz, const Rgb& colour, double tag = BODY) {
  struct F { double c[4][3]; V3 n; };
  static const F faces[6] = {
    {{{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}}, {0, 0, 1}},
    {{{1, -1, -1}, {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}}, {0, 0, -1}},
    {{{1, -1, 1}, {1, -1, -1}, {1, 1, -1}, {1, 1, 1}}, {1, 0, 0}},
    {{{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}}, {-1, 0, 0}},
    {{{-1, 1, 1}, {1, 1, 1}, {1, 1, -1}, {-1, 1, -1}}, {0, 1, 0}},
    {{{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}}, {0, -1, 0}},
  };
  for (const F& f : faces) {
    std::array<V3, 4> p;
    for (int i = 0; i < 4; i++) p[i] = {cx + f.c[i][0] * hx, cy + f.c[i][1] * hy, cz + f.c[i][2] * hz};
    out.quad(p, f.n, UVQ, colour, tag);
  }
}

// models.ts:849 — An upright n-sided prism about the y axis, from y0 to y1, radius r (optionally narrowing to r1 at the top).
// r1 < 0 stands for "r1 = r" (the TS default argument); phase turns the first vertex off +z.
inline void prism(MeshBuilder& out, double cx, double cz, double y0, double y1, double r, int sides, const Rgb& colour,
                  double tag = FIXED, double r1 = -1, bool cap = true, double phase = 0) {
  if (r1 < 0) r1 = r;
  for (int i = 0; i < sides; i++) {
    const double a0 = ((double)i / sides) * M_PI * 2 + phase;
    const double a1 = ((double)(i + 1) / sides) * M_PI * 2 + phase;
    const double am = (a0 + a1) / 2;
    out.quad({{{cx + std::sin(a0) * r, y0, cz + std::cos(a0) * r}, {cx + std::sin(a1) * r, y0, cz + std::cos(a1) * r},
               {cx + std::sin(a1) * r1, y1, cz + std::cos(a1) * r1}, {cx + std::sin(a0) * r1, y1, cz + std::cos(a0) * r1}}},
             {std::sin(am), (r - r1) / std::max(0.01, y1 - y0), std::cos(am)}, UVQ, colour, tag);
  }
  if (!cap || r1 <= 0.001) return;
  for (int i = 0; i < sides; i += 2) {
    auto p = [&](int k) -> V3 {
      const double a = ((double)k / sides) * M_PI * 2 + phase;
      return {cx + std::sin(a) * r1, y1, cz + std::cos(a) * r1};
    };
    out.quad({{p(i), p(i + 1), p(i + 2), {cx, y1, cz}}}, {0, 1, 0}, UVQ, colour, tag);
  }
}

// models.ts:1411 — A disc facing +z, for lamp lenses and clock faces.
inline void disc(MeshBuilder& out, double cx, double cy, double cz, double r, const Rgb& colour, double tag = FIXED, int n = 10) {
  for (int i = 0; i < n; i += 2) {
    auto p = [&](int k) -> V3 {
      const double a = ((double)k / n) * M_PI * 2;
      return {cx + std::cos(a) * r, cy + std::sin(a) * r, cz};
    };
    out.quad({{{cx, cy, cz}, p(i + 2), p(i + 1), p(i)}}, {0, 0, 1}, UVQ, colour, tag);
  }
}

// models.ts:147 — A straight member of rectangular section from a to b: `w` across it horizontally, `h` in the vertical plane through it.
inline void strut(MeshBuilder& out, const V3& a, const V3& b, double w, double h, const Rgb& colour, double tag = FIXED, bool caps = true) {
  const double d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  const double L = jsHypot({d[0], d[1], d[2]});
  if (L < 1e-4) return;
  const double t[3] = {d[0] / L, d[1] / L, d[2] / L};
  double sv[3] = {1, 0, 0};
  if (!(std::fabs(t[1]) > 0.98)) { sv[0] = t[2]; sv[1] = 0; sv[2] = -t[0]; }
  const double sl = jsHypot({sv[0], sv[1], sv[2]});
  sv[0] /= sl; sv[1] /= sl; sv[2] /= sl;
  const double u[3] = {t[1] * sv[2] - t[2] * sv[1], t[2] * sv[0] - t[0] * sv[2], t[0] * sv[1] - t[1] * sv[0]};
  auto P = [&](const V3& p, double i, double j) -> V3 {
    return {p[0] + sv[0] * i * w / 2 + u[0] * j * h / 2, p[1] + sv[1] * i * w / 2 + u[1] * j * h / 2, p[2] + sv[2] * i * w / 2 + u[2] * j * h / 2};
  };
  static const double faces[4][4] = {{-1, -1, 1, -1}, {1, -1, 1, 1}, {1, 1, -1, 1}, {-1, 1, -1, -1}};
  for (const auto& f : faces) {
    const double i0 = f[0], j0 = f[1], i1 = f[2], j1 = f[3];
    const V3 n{sv[0] * (i0 + i1) / 2 + u[0] * (j0 + j1) / 2, sv[1] * (i0 + i1) / 2 + u[1] * (j0 + j1) / 2, sv[2] * (i0 + i1) / 2 + u[2] * (j0 + j1) / 2};
    out.quad({{P(a, i0, j0), P(a, i1, j1), P(b, i1, j1), P(b, i0, j0)}}, n, UVQ, colour, tag);
  }
  if (!caps) return;
  out.quad({{P(a, -1, -1), P(a, -1, 1), P(a, 1, 1), P(a, 1, -1)}}, {-t[0], -t[1], -t[2]}, UVQ, colour, tag);
  out.quad({{P(b, -1, -1), P(b, 1, -1), P(b, 1, 1), P(b, -1, 1)}}, {t[0], t[1], t[2]}, UVQ, colour, tag);
}

// cartoon-material.ts:870-877 — the landmark surface library: surfaceTag('metal') = 7/64 ...
inline double surfaceTag(const std::string& s) {
  static const std::pair<const char*, int> T[] = {{"ashlar", 1}, {"brick", 2}, {"granite", 3}, {"terracotta", 4}, {"concrete", 5}, {"glass", 6},
    {"metal", 7}, {"stucco", 8}, {"copper", 9}, {"tile", 10}, {"clapboard", 11}, {"rock", 12}, {"foliage", 13}, {"planks", 14}, {"panel", 15},
    {"clipped", 16}, {"blossom", 17}, {"mirror", 18}, {"moucharabieh", 19}, {"tessera", 20}, {"locks", 21}, {"setts", 22}, {"net", 23}, {"hide", 24}};
  for (auto& t : T) if (s == t.first) return t.second / 64.0;
  return 0;
}

}  // namespace geo
