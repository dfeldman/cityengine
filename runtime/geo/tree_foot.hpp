// tree_foot.hpp — the foot of a generated tree (2026-12-23): treekit's trunk is one tube of six or seven sides whose flare is a straight cone, a wedge beside the eye. Its lowest metres are taken out
// and built again: round, with a curve into the ground and a few root ridges, turning into the tube's own sides where it meets them. After treekit (its geometry is golden-tested), before the mesh is
// handed over: godot/src/veg_gen.cpp. The frame is treekit's, z up; the trunk is the first tube of the bark.
#pragma once
#include <algorithm>
#include <cmath>
#include "treekit.hpp"
#include "tune.hpp"
namespace geo { namespace treefoot {
TUNE(double, FOOT_TOP, 2.2);      // rebuilt up to the first ring over this, m
TUNE(int, FOOT_SIDES, 22); TUNE(int, FOOT_RINGS, 12);
TUNE(double, FOOT_FLARE, 0.62);   // wider at the ground by this share
TUNE(double, FOOT_FLARE_H, 0.24); // ... over about this height, m
TUNE(double, FOOT_ROOTS, 0.20);   // root ridges
TUNE(double, FOOT_SINK, 1.2);     // goes on under the ground, m (a tree is set 0.16 m high, and then scaled: geo/veg/trees.hpp seat; and hills)
TUNE(double, FOOT_LOW, 0.30);     // the flare is full this far under the model's zero: where the ground is, for the same reason
inline void round(treekit::MeshData& m, uint64_t seed, double fine = 1) {
  using treekit::V3; const size_t nv = m.positions.size(); if (nv < 16) return; int n = 1; while (n < 40 && (size_t)n < nv && m.uvs[n][1] == m.uvs[0][1]) n++; if (n < 3 || n >= 40) return;
  const auto centre = [&](int r) { V3 c{0, 0, 0}; for (int j = 0; j < n; j++) c = c + m.positions[(size_t)r * n + j]; return c / (double)n; };
  int top = 0; const double z0 = centre(0).z; const auto ring = [&](int r) { const size_t a = (size_t)r * n; if (a + n >= nv) return false; for (int j = 1; j < n; j++) if (m.uvs[a + j][1] != m.uvs[a][1]) return false; return m.uvs[a][1] > m.uvs[(size_t)(r - 1) * n][1]; };
  while (top < 60 && ring(top + 1)) { top++; if (centre(top).z - z0 >= FOOT_TOP) break; } if (top < 1 || centre(top).z - z0 < 0.6) return;
  std::vector<V3> C; std::vector<double> R; for (int r = 0; r <= top; r++) { C.push_back(centre(r)); R.push_back(treekit::norm(m.positions[(size_t)r * n] - C.back())); }
  const V3 e0 = m.normals[(size_t)top * n], e1 = (m.normals[(size_t)top * n + 1] - e0 * std::cos(2 * M_PI / n)) / std::sin(2 * M_PI / n); const double H = C[top].z - z0, Rt = R[top], reps = std::max(1.0, m.uvs[(size_t)top * n + n - 1][0] * n / (n - 1.0)), v0 = m.uvs[0][1], v1 = m.uvs[(size_t)top * n][1];
  // the taper of the tube without its cone: from the top ring down, a little wider
  const double under = top >= 1 ? std::max(0.0, std::min(0.12, (R[top - 1] - Rt) / std::max(0.2, C[top].z - C[top - 1].z))) : 0.02, p1 = (seed % 628) / 100.0, p2 = (seed / 7 % 628) / 100.0; const int S = std::max(8, (int)(FOOT_SIDES * fine)), K = std::max(5, (int)(FOOT_RINGS * fine));
  std::vector<std::array<int64_t, 3>> keep; keep.reserve(m.indices.size()); const int64_t cut = (int64_t)(top + 1) * n; for (const auto& t : m.indices) if (!(t[0] < cut && t[1] < cut && t[2] < cut)) keep.push_back({t[0], t[1], t[2]});
  const auto col = m.colors[0]; const int64_t base = (int64_t)nv;
  const auto rad = [&](double h, double a) { const double t = std::min(1.0, std::max(0.0, h / H)), low = std::max(0.0, h + FOOT_LOW), g = std::exp(-low / FOOT_FLARE_H), w = 2 * M_PI / n, f = std::fmod(a, w) - w / 2, side = std::cos(w / 2) / std::cos(f), poly = t * t * t; return (Rt + under * (H - std::max(0.0, h))) * (1 + (side - 1) * poly) * (1 + (1 - poly) * (FOOT_FLARE * g + FOOT_ROOTS * std::exp(-low / (FOOT_FLARE_H * 1.8)) * (0.6 * std::sin(3 * a + p1) + 0.4 * std::sin(5 * a + p2)) + 0.025 * std::sin(4 * a + p2 + h * 1.3))); };
  for (int k = 0; k <= K; k++) { const double q = (double)(k - 1) / (K - 1), h = k == 0 ? -FOOT_SINK : k == K ? H : -FOOT_LOW + (H + FOOT_LOW) * std::pow(q, 1.8); const double t = std::max(0.0, h) + z0; int r = 0; while (r + 1 < top && C[r + 1].z < t) r++; const double f = std::min(1.0, std::max(0.0, (t - C[r].z) / std::max(1e-6, C[r + 1].z - C[r].z))); V3 c = C[r] + (C[r + 1] - C[r]) * f; if (h < 0) c = c + V3{0, 0, h}; if (k == K) c = C[top];
    for (int j = 0; j <= S; j++) { const double a = 2 * M_PI * (j % S) / S, d = 0.02, rr = rad(h, a), slope = (rad(h + d, a) - rad(h - d, a)) / (2 * d), turn = (rad(h, a + 0.05) - rad(h, a + 2 * M_PI - 0.05)) / 0.1 / rr; const V3 o = e0 * std::cos(a) + e1 * std::sin(a), s = e1 * std::cos(a) - e0 * std::sin(a); V3 nn = o - s * turn + V3{0, 0, -slope}; nn = nn / treekit::norm(nn);
      m.positions.push_back(c + o * rr); m.normals.push_back(nn); m.uvs.push_back({reps * j / S, v0 + (v1 - v0) * h / H}); m.colors.push_back(col); } }
  m.indices.clear(); for (const auto& t : keep) m.indices.push_back({t[0], t[1], t[2]});
  for (int k = 0; k < K; k++) for (int j = 0; j < S; j++) { const int64_t a = base + k * (S + 1) + j, b = a + 1, c = a + S + 1, d = c + 1; m.indices.push_back({a, c, b}); m.indices.push_back({b, c, d}); }
}
} }
