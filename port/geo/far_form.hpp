// far_form.hpp — PORT-ONLY: the thin body of a car or a person for afar, made from its own simplest model when that is loaded: the same corners (so the same shader, paint, glass band, wheels, bones), far fewer
// triangles. Shape counts first, then what a face is made of (glass, wheel, cloth: `kind`), then its normal a little; seams of the skin count nothing at that distance.
// (meshoptimizer; plain arrays only, so tests/far_form_test.cpp can look at the shapes)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>
#include "meshoptimizer.h"
namespace geo { namespace farform {
struct Out { std::vector<uint32_t> keep, index; float error = 0; };   // keep: which of the old corners are left, in their new order; error: m
/** pos, nor: 3 floats a corner; kind: `kinds` floats a corner, 1 = a border worth keeping to within kindM metres; want: triangles */
inline Out thin(const float* pos, const float* nor, const float* kind, size_t kinds, float kindM, float norM, size_t nv, const std::vector<uint32_t>& ix, size_t want, const unsigned char* lock = nullptr) {
  Out o; const float scale = std::max(1e-6f, meshopt_simplifyScale(pos, nv, 12)); const size_t na = 3 + kinds; std::vector<float> at(nv * na), w(na, kindM / scale); w[0] = w[1] = w[2] = norM / scale;
  for (size_t v = 0; v < nv; v++) { for (size_t k = 0; k < 3; k++) at[v * na + k] = nor[v * 3 + k]; for (size_t k = 0; k < kinds; k++) at[v * na + 3 + k] = kind[v * kinds + k]; }
  std::vector<uint32_t> ii(ix.size()); float e = 0; size_t n = meshopt_simplifyWithAttributes(ii.data(), ix.data(), ix.size(), pos, nv, 12, at.data(), na * 4, w.data(), na, lock, want * 3, 1.f, meshopt_SimplifyPermissive | meshopt_SimplifyPrune, &e);
  if (n > want * 3 * 3 / 2) { std::vector<uint32_t> jj(ix.size()); float f = 0; const size_t k = meshopt_simplifySloppy(jj.data(), ii.data(), n, pos, nv, 12, nullptr, want * 3, 1.f, &f); if (k >= 36) { ii.swap(jj); n = k; e = std::max(e, f); } }   // (loose parts that will not join: by cells)
  ii.resize(n); std::vector<uint32_t> to(nv, ~0u); for (uint32_t& i : ii) { if (to[i] == ~0u) { to[i] = (uint32_t)o.keep.size(); o.keep.push_back(i); } i = to[i]; } o.index.swap(ii); o.error = e * scale; return o;
}
/** a car: body and glass thinned apart from the wheels, which become plain drums of SIDES corners where they were. glass, wheel: per corner; axle: y, z of a wheel corner's axle.
 *  p, n: the new corners' own place and normal (corners of a fold under FOLD share one); keep: the old corner whose paint, skin and axle each takes */
struct Car { std::vector<uint32_t> keep, index; std::vector<float> p, n; float error = 0; };
inline Car car(const float* pos, const float* nor, const std::vector<char>& glass, const std::vector<char>& wheel, const float* axle, size_t nv, const std::vector<uint32_t>& ix, size_t want) {
  constexpr int SIDES = 8; constexpr float FOLD = .72f, GLASS_M = 4.f, NORMAL_M = .12f; Car o; std::vector<uint32_t> body; for (size_t t = 0; t + 2 < ix.size(); t += 3) if (!wheel[ix[t]]) body.insert(body.end(), {ix[t], ix[t + 1], ix[t + 2]});
  std::vector<float> kd(nv); for (size_t v = 0; v < nv; v++) kd[v] = glass[v]; 
  std::map<std::array<int, 3>, int> both; const auto cell = [&](size_t v) { return std::array<int, 3>{(int)std::lround(pos[v * 3] * 200), (int)std::lround(pos[v * 3 + 1] * 200), (int)std::lround(pos[v * 3 + 2] * 200)}; }; for (uint32_t v : body) both[cell(v)] |= glass[v] ? 1 : 2; std::vector<unsigned char> edge(nv, 0); for (uint32_t v : body) if (both[cell(v)] == 3) edge[v] = meshopt_SimplifyVertex_Protect;   // (a window's rim stays a rim)
  const Out b = thin(pos, nor, kd.data(), 1, GLASS_M, NORMAL_M, nv, body, want - 4 * 3 * SIDES, edge.data()); o.error = b.error;
  int back = 0; std::vector<std::array<float, 3>> fn; std::map<std::array<int, 3>, std::vector<size_t>> at; const auto key = [&](uint32_t v) { return std::array<int, 3>{(int)std::lround(pos[v * 3] * 500), (int)std::lround(pos[v * 3 + 1] * 500), (int)std::lround(pos[v * 3 + 2] * 500)}; };
  for (size_t t = 0; t < b.index.size(); t += 3) { const float *A = pos + b.keep[b.index[t]] * 3, *B = pos + b.keep[b.index[t + 1]] * 3, *C = pos + b.keep[b.index[t + 2]] * 3; const float u[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]}, v[3] = {C[0] - A[0], C[1] - A[1], C[2] - A[2]}; std::array<float, 3> n{u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]};
    float s = 0; for (int k = 0; k < 3; k++) { const float* q = nor + b.keep[b.index[t + (size_t)k]] * 3; s += q[0] * n[0] + q[1] * n[1] + q[2] * n[2]; } if (s < 0) { back++; for (float& x : n) x = -x; } fn.push_back(n); for (int k = 0; k < 3; k++) at[key(b.keep[b.index[t + (size_t)k]])].push_back(t / 3); }
  const auto unit = [](std::array<float, 3> a) { const float l = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); if (l > 1e-9f) for (float& x : a) x /= l; return a; }; const auto put = [&](uint32_t from, const float* p, const std::array<float, 3>& n) { o.keep.push_back(from); o.p.insert(o.p.end(), p, p + 3); o.n.insert(o.n.end(), n.begin(), n.end()); return (uint32_t)o.keep.size() - 1; };
  for (size_t t = 0; t < fn.size(); t++) for (int k = 0; k < 3; k++) { const uint32_t v = b.keep[b.index[t * 3 + (size_t)k]]; const auto me = unit(fn[t]); std::array<float, 3> n{0, 0, 0}; for (size_t f : at[key(v)]) { const auto g = unit(fn[f]); if (g[0] * me[0] + g[1] * me[1] + g[2] * me[2] > FOLD) for (int j = 0; j < 3; j++) n[(size_t)j] += fn[f][(size_t)j]; } o.index.push_back(put(v, pos + v * 3, unit(n))); }
  std::map<std::pair<int, int>, std::array<float, 6>> hub; for (size_t v = 0; v < nv; v++) if (wheel[v]) { auto& w = hub.try_emplace({(int)std::lround(axle[v * 2 + 1] * 10), pos[v * 3] < 0 ? -1 : 1}, std::array<float, 6>{axle[v * 2], axle[v * 2 + 1], 0, 9, 0, 0}).first->second; w[2] = std::max(w[2], std::fabs(pos[v * 3 + 1] - w[0])); w[3] = std::min(w[3], std::fabs(pos[v * 3])); w[4] = std::max(w[4], std::fabs(pos[v * 3])); }
  for (const auto& [k, w] : hub) { const float sd = (float)k.second, X = w[4] * sd, x = std::max(w[3], w[4] - .3f) * sd; const auto near = [&](float a, float y, float z) { uint32_t q = 0; float d = 1e9f; for (size_t v = 0; v < nv; v++) if (wheel[v]) { const float e = std::hypot(pos[v * 3] - a, std::hypot(pos[v * 3 + 1] - y, pos[v * 3 + 2] - z)); if (e < d) d = e, q = (uint32_t)v; } return q; };
    const float m[3] = {X, w[0], w[1]}; const uint32_t c = put(near(X, w[0] + w[2] * .4f, w[1]), m, {sd, 0, 0}); std::vector<uint32_t> r[3]; for (int s = 0; s < SIDES; s++) { const float a = (float)(6.2831853 * s / SIDES), y = std::cos(a), z = std::sin(a), P[3] = {X, w[0] + y * w[2], w[1] + z * w[2]}, Q[3] = {x, P[1], P[2]}; const uint32_t f = near(X, P[1], P[2]); r[0].push_back(put(f, P, {sd, 0, 0})); r[1].push_back(put(f, P, {0, y, z})); r[2].push_back(put(f, Q, {0, y, z})); }
    for (size_t s = 0; s < SIDES; s++) { const size_t e = (s + 1) % SIDES; const std::array<uint32_t, 9> T{c, r[0][s], r[0][e], r[1][s], r[2][s], r[2][e], r[1][s], r[2][e], r[1][e]}; for (size_t t = 0; t < 9; t += 3) if ((sd > 0) == (back * 2 < (int)fn.size())) o.index.insert(o.index.end(), {T[t], T[t + 1], T[t + 2]}); else o.index.insert(o.index.end(), {T[t], T[t + 2], T[t + 1]}); } }
  return o;
}
}}  // namespace geo::farform
