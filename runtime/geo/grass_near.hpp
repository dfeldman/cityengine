// grass_near.hpp — port of the geometry / placement side of src/render/grass-near.ts: the GN tunables, the shell patch (1 m grid, stacked L times by instance), the card mesh
// (three crossed quads), the thin-instance buffers (shells: layer index in matrix[0] and 1 in [15]; cards: cell i, j and clump s in [0..2]), the per-quality card layers and the
// uniform vectors `setRange` sets, and the blade texture's drawing list (drawBladeTexture: the canvas calls, as text, for a native rasteriser). The shaders are already
// translated (runtime/shaders); materials, textures and `update`'s per-frame uniforms (light, camera, mask origin, time) belong to the shell. `// grass-near.ts:<line>`.
#pragma once
#include "tune.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include "grass_mask.hpp"
#include "jsnum.hpp"

namespace geo {
namespace grassnear {

using V4 = std::array<double, 4>;

// grass-near.ts:39
struct Quality { int shells; double shellRadius, cardDensity, cardRange; };
namespace GN {
constexpr V4 cardH{0.045, 0.07, 0.16, 0.75}, shellH{0.04, 0.065, 0.07, 0.14};
constexpr V4 cardW{0.16, 0.2, 0.3, 0.6}, wind{0, 0.15, 0.35, 0.8}, straw{0, 0.02, 0.22, 0.4};
constexpr V4 aR0{1, 1, 14, 10}, aR1{1, 1, 20, 15}, aKeep{0, 0, 1, 0.31};
TUNE(double, bIn0, 10); TUNE(double, bIn1, 14); TUNE(double, bR0, 22); TUNE(double, bR1, 30); TUNE(double, bKeep, 0.85);
TUNE(double, shellRadius, 9);
TUNE(int, shells, 8);
constexpr V4 shellDens{180, 140, 90, 50};
constexpr Quality high{8, 9, 1, 1}, medium{4, 6, 0.5, 0.6};
TUNE(double, hmin, 0.35);
}  // namespace GN

struct Mesh { std::vector<double> positions, uvs; std::vector<uint32_t> indices; std::vector<float> instances; int matrixStride = 16; };

// grass-near.ts:219 cardMesh
inline Mesh cardMesh() {
  Mesh m;
  for (int p = 0; p < 3; p++) {
    const uint32_t b = p * 4;
    m.positions.insert(m.positions.end(), {-0.5, 0, (double)p, 0.5, 0, (double)p, -0.5, 1, (double)p, 0.5, 1, (double)p});
    m.uvs.insert(m.uvs.end(), {0, 0, 1, 0, 0, 1, 1, 1});
    m.indices.insert(m.indices.end(), {b, b + 1, b + 2, b + 1, b + 3, b + 2});
  }
  return m;
}

// grass-near.ts:233 instanceBuffer
inline std::vector<float> instanceBuffer(int n, int k) {
  std::vector<float> a((size_t)n * n * k * 16, 0.f);
  size_t o = 0;
  for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) for (int s = 0; s < k; s++) { a[o] = (float)i; a[o + 1] = (float)j; a[o + 2] = (float)s; a[o + 15] = 1; o += 16; }
  return a;
}

struct CardLayer { Mesh mesh; std::array<double, 4> layer; std::array<double, 2> inOut; V4 uCH, uCW, uCWind, uCStraw, uK0, uK1, uK2; };
struct Plan {
  Mesh shells;                       // 'grassShells' (the 1 m patch) with its L-layer instance buffer
  V4 uShell, uShH, uShCell, uStraw;  // the shell material's vectors
  std::vector<CardLayer> cards;      // layer A (cell 0.5 m), layer B (cell 1 m, meadow)
  double tris = 0, instances = 0;
};

// grass-near.ts:268 the constructor's geometry and setRange (grass-near.ts:376), for a quality
inline Plan plan(const Quality& q) {
  Plan P;
  {
    const int L = q.shells;
    const double R = q.shellRadius;
    const int n = 2 * (int)std::ceil(R) + 1;
    Mesh& m = P.shells;
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) m.positions.insert(m.positions.end(), {(double)(i - (int)std::ceil(R)), 0, (double)(j - (int)std::ceil(R))});
    for (int j = 0; j < n - 1; j++) for (int i = 0; i < n - 1; i++) { const uint32_t a = j * n + i; m.indices.insert(m.indices.end(), {a, a + n, a + 1, a + 1, a + n, a + n + 1}); }
    m.instances.assign((size_t)L * 16, 0.f);
    for (int i = 0; i < L; i++) { m.instances[(size_t)i * 16] = (float)((i + 1.0) / L); m.instances[(size_t)i * 16 + 15] = 1; }
    P.uShell = {R, 0, 0, 0}; P.uShH = GN::shellH; P.uShCell = GN::shellDens; P.uStraw = GN::straw;
    P.instances += L;
    P.tris += (double)m.indices.size() / 3 * L;
  }
  const double rg = q.cardRange;
  auto scaled = [&](const V4& a) { return V4{a[0] * rg, a[1] * rg, a[2] * rg, a[3] * rg}; };
  auto mkLayer = [&](double R, double cs, double kPer, bool isB) {
    CardLayer c;
    c.mesh = cardMesh();
    const int n = (int)std::ceil((2 * R) / cs);
    const int k = (int)jsMax(1, jsRound(kPer));
    c.mesh.instances = instanceBuffer(n, k);
    c.layer = {R, cs, isB ? 1.0 : 0.0, 0};
    c.inOut = {GN::bIn0 * rg, GN::bIn1 * rg};
    c.uCH = GN::cardH; c.uCW = GN::cardW; c.uCWind = GN::wind; c.uCStraw = GN::straw;
    if (isB) { c.uK0 = {0, 0, 0, GN::bKeep}; c.uK1 = {1, 1, 1, GN::bR0 * rg}; c.uK2 = {1, 1, 1, GN::bR1 * rg}; }
    else { c.uK0 = GN::aKeep; c.uK1 = scaled(GN::aR0); c.uK2 = scaled(GN::aR1); }
    P.instances += (double)n * n * k;
    P.tris += (double)n * n * k * 6;
    P.cards.push_back(std::move(c));
  };
  const double dens = q.cardDensity;
  mkLayer(GN::aR1[2] * rg, 0.5, 2 * dens, false);
  mkLayer(GN::bR1 * rg, 1.0, 3 * dens, true);
  return P;
}

// grass-near.ts:187 drawBladeTexture: the 2D-canvas calls, one string each (`name(args)` / `name=value`), in order. The arguments print as JS prints numbers.
inline std::vector<std::string> bladeOps(int size = 256) {
  std::vector<std::string> ops;
  int64_t seed = 12345;
  auto rnd = [&]() { seed = (seed * 16807) % 2147483647; return (double)seed / 2147483647.0; };
  auto S = [](double v) { return jsNumberToString(v); };
  for (int i = 0; i < 26; i++) {
    const double x0 = size * (0.12 + 0.76 * rnd());
    const double hgt = size * (0.55 + 0.43 * rnd());
    const double lean = (rnd() - 0.5) * size * 0.45 + (x0 - size / 2.0) * 0.25;
    const double wd = size * (0.014 + 0.016 * rnd());
    const double shade = 90 + std::floor(120 * rnd());
    ops.push_back("fillStyle=rgb(" + S(shade) + "," + S(shade) + "," + S(shade) + ")");
    ops.push_back("beginPath()");
    ops.push_back("moveTo(" + S(x0 - wd) + "," + S(size) + ")");
    ops.push_back("quadraticCurveTo(" + S(x0 - wd * 0.6 + lean * 0.1) + "," + S(size - hgt * 0.55) + "," + S(x0 + lean) + "," + S(size - hgt) + ")");
    ops.push_back("quadraticCurveTo(" + S(x0 + wd * 0.6 + lean * 0.1) + "," + S(size - hgt * 0.55) + "," + S(x0 + wd) + "," + S(size) + ")");
    ops.push_back("closePath()");
    ops.push_back("fill()");
  }
  return ops;
}

}  // namespace grassnear
}  // namespace geo
