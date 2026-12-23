// landmarks/sf/marina.ts — marina, mooringField, plazaDeck (+ the boat() helper). `// marina.ts:N`.
#pragma once
#include <array>
#include <cmath>
#include <string>
#include "kit.hpp"
#include "fit.hpp"
#include "../moored.hpp"
#include "../harbour.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_lmt5_marina_ts {

constexpr Rgb DOCK{0.56, 0.52, 0.46};  // :20

// marina.ts:22
inline double hash(double a, double b) { const double h = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return h - std::floor(h); }

constexpr double MARINA_SAIL = 0.7, MARINA_MOTOR = 0.9;  // :63
constexpr double MARINA_LEN0 = 7, MARINA_LEN1 = 14;

// marina.ts:73 boat
inline void boat(MeshBuilder& out, double bx, double bz, double angle, double seed) {
  const double h = hash(bz, bx);
  const double L = MARINA_LEN0 + h * (MARINA_LEN1 - MARINA_LEN0);
  const double k = hash(bx + 7, bz);
  MeshBuilder part;
  if (k < MARINA_SAIL) sfmoored::sailboat(part, L, L * 0.32, seed);
  else if (k < MARINA_MOTOR) sfmoored::motorYacht(part, L, L * 0.34, seed);
  else sfmoored::speedboat(part, jsMin(L, 8), 2.3, seed);
  const double metal = surfaceTag("metal");
  const double c = jsCos(angle), s = jsSin(angle);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < part.positions.size(); i += 3) {
    const double x = part.positions[i], z = part.positions[i + 2];
    out.positions.push_back(bx + x * c + z * s); out.positions.push_back(part.positions[i + 1]); out.positions.push_back(bz - x * s + z * c);
    const double nx = part.normals[i], nz = part.normals[i + 2];
    out.normals.push_back(nx * c + nz * s); out.normals.push_back(part.normals[i + 1]); out.normals.push_back(-nx * s + nz * c);
  }
  for (size_t i = 0; i < part.colors.size(); i += 4) {
    out.colors.push_back(part.colors[i]); out.colors.push_back(part.colors[i + 1]); out.colors.push_back(part.colors[i + 2]);
    out.colors.push_back(part.colors[i + 3] == 0 ? metal : part.colors[i + 3]);
  }
  for (double v : part.uvs) out.uvs.push_back(v);
  for (uint32_t i : part.indices) out.indices.push_back(base + i);
}
inline void boat(MeshBuilder& out, double bx, double bz, double angle) { boat(out, bx, bz, angle, std::floor(hash(bx, bz) * 1e6)); }

/** a berth of a harbour: handed over (harbour.hpp) or, with nobody there to take it, built */
inline void berth(MeshBuilder& out, double bx, double bz, double angle) {
  if (!harbour::SINK) return boat(out, bx, bz, angle);
  const double k = hash(bx + 7, bz), L = MARINA_LEN0 + hash(bz, bx) * (MARINA_LEN1 - MARINA_LEN0); harbour::SINK->push_back({k < MARINA_SAIL ? 0 : k < MARINA_MOTOR ? 1 : 2, k < MARINA_MOTOR ? L : jsMin(L, 8), bx, bz, angle, std::floor(hash(bx, bz) * 1e6)});
}

// marina.ts:30
inline void marina(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(30, fit.hx) * 0.88;
  const double hz = jsMax(30, fit.hz) * 0.88;
  const double wood = surfaceTag("concrete");
  const double ROW = 34, SLIP = 5.2;
  const double rows = jsMax(1, std::floor((2 * hz) / ROW));
  const double budget = 450;
  const double slipsPerRow = std::floor((2 * hx) / SLIP);
  const double take = jsMin(0.78, budget / jsMax(1, rows * slipsPerRow * 2));
  for (int r = 0; r < rows; r++) {
    const double z = -hz + ROW / 2 + r * ROW;
    box(out, 0, 0.45, z, hx, 0.15, 1.2, DOCK, wood);
    for (int k = 0; k <= slipsPerRow; k++) {
      const double x = -hx + k * SLIP;
      box(out, x, 0.42, z, 0.45, 0.12, 12, DOCK, wood);
      for (double side : {-1.0, 1.0}) {
        const double h = hash(x + side * 0.37, z);
        if (h > take) continue;
        berth(out, x + SLIP / 2, z + side * 7.5, side > 0 ? 0 : M_PI);
      }
    }
    for (double e : {-1.0, 1.0}) box(out, e * hx, 0.8, z, 0.3, 1.6, 0.3, {0.36, 0.32, 0.28}, wood);
  }
}

// marina.ts:96
inline void mooringField(MeshBuilder& out, const Fit& fit) {
  const double hx = jsMax(40, fit.hx);
  const double hz = jsMax(40, fit.hz);
  const double n = jsMin(90, jsRound((hx * hz * 4) / 2600));
  for (int i = 0; i < n; i++) {
    const double x = (hash(i, 1.7) * 2 - 1) * hx;
    const double z = (hash(i, 5.3) * 2 - 1) * hz;
    berth(out, x, z, hash(i, 9.1) * M_PI * 2);
  }
}

// marina.ts:116
inline void plazaDeck(MeshBuilder& out, const Fit& fit) {
  const double hx = fit.hx, hz = fit.hz;
  const double concrete = surfaceTag("concrete");
  const double BAND = 4;
  {
    int k = 0;
    for (double x = -hx; x < hx - 0.01; x += BAND, k++) {
      const double x1 = jsMin(hx, x + BAND);
      box(out, (x + x1) / 2, -0.25, 0, (x1 - x) / 2, 0.25, hz, k % 2 ? Rgb{0.47, 0.46, 0.44} : Rgb{0.41, 0.4, 0.39}, concrete);
    }
  }
  {
    const double es[4][4] = {{0, hz - 0.3, hx, 0.3}, {0, -hz + 0.3, hx, 0.3}, {hx - 0.3, 0, 0.3, hz}, {-hx + 0.3, 0, 0.3, hz}};
    for (const auto& e : es) box(out, e[0], -0.9, e[1], e[2], 0.4, e[3], {0.34, 0.33, 0.32}, concrete);
  }
  const double P = 6;
  for (double x = -hx + 1.5; x <= hx - 1.5; x += P) {
    for (double z = -hz + 1.5; z <= hz - 1.5; z += P) prism(out, x, z, -9, -0.5, 0.3, 6, {0.22, 0.21, 0.2}, concrete);
  }
  {
    const double es[4][4] = {{0, hz, hx, 0.04}, {0, -hz, hx, 0.04}, {hx, 0, 0.04, hz}, {-hx, 0, 0.04, hz}};
    for (const auto& e : es) box(out, e[0], 1.0, e[1], e[2], 0.04, e[3], {0.3, 0.32, 0.33}, surfaceTag("metal"));
  }
}

inline bool build(const std::string& k, MeshBuilder& out, const Fit& f) {
  if (k == "marina") marina(out, f);
  else if (k == "mooringField") mooringField(out, f);
  else if (k == "plazaDeck") plazaDeck(out, f);
  else return false;
  return true;
}
inline bool has(const std::string& k) { return k == "marina" || k == "mooringField" || k == "plazaDeck"; }

}  // namespace sf_lmt5_marina_ts
}  // namespace geo
