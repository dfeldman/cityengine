// ground_thin.hpp — flat runs of the drawn ground merged: a corner whose neighbours say the same (height, colour, page, light) goes, its triangles taken over by one of them. The surfaces come out of the bake's
// rules cut at every elevation post and every 4 to 8 m, flat or not, and triangles are what the traced picture pays for. Judged against the ground itself along every new edge, so errors do not add up.
// A corner on the tile's border, at a quay wall, on a steep face or where two pages meet stays; one on a straight free edge may slide along it.
#pragma once
#include <algorithm>
#include <array>
#include <functional>
#include <map>
#include <string>
#include <cmath>
#include <unordered_map>
#include <vector>
#include "mesh_builder.hpp"
#include "tune.hpp"

namespace geo {
namespace thin {
TUNE(bool, ON, true);
TUNE(double, FLAT, 0.5);        // the merged surface may leave the old one by this share of what the layer may leave the ground
TUNE(double, SAME, 0.012);      // the same for colours (0..1) and the ground's steepness
TUNE(double, PAGE, 0.004);      // and the page's place
TUNE(double, LONGEST, 24);      // no edge longer than this
TUNE(int, SWEEPS, 6);
struct Rules { std::function<double(double, double)> ground; std::function<double(double, double)> tol; std::function<bool(double, double)> keep; double tile = 0; };

/** returns the triangles left */
inline size_t mesh(MeshBuilder& b, const Rules& R) {
  const size_t nv = b.positions.size() / 3, nt = b.indices.size() / 3; if (!ON || nt < 4) return nt; const bool uv = b.uvs.size() == nv * 2, co = b.colors.size() == nv * 4, no = b.normals.size() == nv * 3, u2 = b.uvs2.size() == nv * 2;
  // equal corners are one; corners at one place that differ are a seam: neither moves
  struct Key { int64_t x, y, z; bool operator==(const Key& o) const { return x == o.x && y == o.y && z == o.z; } }; struct H { size_t operator()(const Key& k) const { return (size_t)(k.x * 73856093 ^ k.y * 19349663 ^ k.z * 83492791); } };
  std::unordered_map<Key, uint32_t, H> first; first.reserve(nv); std::vector<uint32_t> same(nv), nextAt(nv, UINT32_MAX); std::vector<char> lock(nv, 0); const auto& P = b.positions;
  const auto diff = [&](const std::vector<double>& v, size_t k, uint32_t i, uint32_t j) { double d = 0; for (size_t q = 0; q < k; q++) d = std::max(d, std::fabs(v[i * k + q] - v[j * k + q])); return d; };
  for (uint32_t i = 0; i < nv; i++) { const Key k{std::llround(P[i * 3] * 1000), std::llround(P[i * 3 + 1] * 1000), std::llround(P[i * 3 + 2] * 1000)}; auto [it, fresh] = first.insert({k, i}); same[i] = i; if (fresh) continue; uint32_t j = it->second; bool hit = false; for (; j != UINT32_MAX; j = nextAt[j]) if ((!uv || diff(b.uvs, 2, i, j) < 1e-5) && (!co || diff(b.colors, 4, i, j) < 1e-4) && (!no || diff(b.normals, 3, i, j) < 1e-2) && (!u2 || diff(b.uvs2, 2, i, j) < 1e-5)) { same[i] = j; hit = true; break; }
    if (!hit) { nextAt[i] = nextAt[it->second]; nextAt[it->second] = i; lock[i] = 1; lock[it->second] = 1; } }
  std::vector<std::array<uint32_t, 3>> T; T.reserve(nt); for (size_t q = 0; q < nt; q++) { const std::array<uint32_t, 3> t{same[b.indices[q * 3]], same[b.indices[q * 3 + 1]], same[b.indices[q * 3 + 2]]}; if (t[0] != t[1] && t[1] != t[2] && t[2] != t[0]) T.push_back(t); }
  std::vector<std::vector<uint32_t>> at(nv); for (uint32_t q = 0; q < T.size(); q++) for (uint32_t v : T[q]) at[v].push_back(q);
  std::vector<char> dead(T.size(), 0); const auto X = [&](uint32_t v) { return P[v * 3]; }; const auto Y = [&](uint32_t v) { return P[v * 3 + 1]; }; const auto Z = [&](uint32_t v) { return P[v * 3 + 2]; };
  const auto cross = [&](uint32_t a, uint32_t c, uint32_t d) { return (X(c) - X(a)) * (Z(d) - Z(a)) - (Z(c) - Z(a)) * (X(d) - X(a)); };
  std::vector<double> off(nv); std::vector<char> isUsed(nv, 0); for (auto& t : T) for (uint32_t v : t) isUsed[v] = 1;
  for (uint32_t v = 0; v < nv; v++) { if (!isUsed[v]) continue; off[v] = Y(v) - R.ground(X(v), Z(v)); if (std::fabs(off[v]) > 1 || R.keep(X(v), Z(v))) lock[v] = 1;
    if (R.tile > 0) { const double fx = X(v) / R.tile, fz = Z(v) / R.tile; if (std::fabs(fx - std::round(fx)) * R.tile < 0.02 || std::fabs(fz - std::round(fz)) * R.tile < 0.02) lock[v] = 1; } }
  for (auto& t : T) { const double a = std::fabs(cross(t[0], t[1], t[2])), up = std::max({Y(t[0]), Y(t[1]), Y(t[2])}) - std::min({Y(t[0]), Y(t[1]), Y(t[2])}); const double run = std::max({std::hypot(X(t[0]) - X(t[1]), Z(t[0]) - Z(t[1])), std::hypot(X(t[1]) - X(t[2]), Z(t[1]) - Z(t[2])), std::hypot(X(t[2]) - X(t[0]), Z(t[2]) - Z(t[0]))}); if (a < 1e-6 || up > run * 0.8) for (uint32_t v : t) lock[v] = 1; }   // (a face, not ground)
  if (static const bool say = std::getenv("THIN_LOG"); say && nt > 2000) { size_t used = 0, seam = 0, face = 0, wall = 0, pts = 0; std::unordered_map<uint64_t, int> E; double area = 0; for (auto& t : T) { area += std::fabs(cross(t[0], t[1], t[2])) / 2; for (int k = 0; k < 3; k++) { const uint32_t a = std::min(t[k], t[(k + 1) % 3]), c = std::max(t[k], t[(k + 1) % 3]); E[(uint64_t)a << 32 | c]++; } } size_t e1 = 0, e3 = 0; for (auto& q : E) { e1 += q.second == 1; e3 += q.second > 2; }
    for (uint32_t v = 0; v < nv; v++) if (isUsed[v]) { used++; seam += lock[v] != 0; wall += R.keep(X(v), Z(v)); face += std::fabs(off[v]) > 1; const Key k{std::llround(P[v * 3] * 1000), std::llround(P[v * 3 + 1] * 1000), std::llround(P[v * 3 + 2] * 1000)}; pts += first.at(k) == v; }
    std::fprintf(stderr, "[thin] %zu triangles (%zu left whole) %zu corners at %zu places, %zu locked (%zu by walls, %zu off), %zu edges %zu free %zu shared by more, %.0f m2\n", nt, T.size(), used, pts, seam, wall, face, E.size(), e1, e3, area); }
  std::vector<uint32_t> ring; std::vector<int> times; bool more = true;
  const auto holds = [&](uint32_t v, uint32_t a, uint32_t c, uint32_t d, double wa, double wc, double wd) {   // what v carried, read off the triangle that takes its place
    if (std::fabs(Y(a) * wa + Y(c) * wc + Y(d) * wd - Y(v)) > FLAT * R.tol(X(v), Z(v))) return false; const auto near = [&](const std::vector<double>& q, size_t k, double lim) { for (size_t i = 0; i < k; i++) if (std::fabs(q[a * k + i] * wa + q[c * k + i] * wc + q[d * k + i] * wd - q[v * k + i]) > lim) return false; return true; };
    return (!uv || near(b.uvs, 2, PAGE)) && (!u2 || near(b.uvs2, 2, PAGE)) && (!co || near(b.colors, 4, SAME)) && (!no || near(b.normals, 3, 0.03)); };
  const auto edgeOk = [&](uint32_t a, uint32_t c) { const double L = std::hypot(X(c) - X(a), Z(c) - Z(a)); if (L > LONGEST) return false; const int m = std::max(2, (int)std::ceil(L / 1.0)); for (int q = 1; q < m; q++) { const double u = (double)q / m, x = X(a) + (X(c) - X(a)) * u, z = Z(a) + (Z(c) - Z(a)) * u; if (std::fabs(R.ground(x, z) + off[a] + (off[c] - off[a]) * u - (Y(a) + (Y(c) - Y(a)) * u)) > R.tol(x, z)) return false; } return true; };
  static const bool why = std::getenv("THIN_LOG"); std::map<std::string, long> W; const auto no_ = [&](const char* w) { if (why) W[w]++; };
  std::vector<char> look(nv, 1);   // (only what has a changed neighbour is looked at again)
  for (int sweep = 0; sweep < SWEEPS && more; sweep++) { more = false;
    for (uint32_t v = 0; v < nv; v++) {
      if (why && sweep == SWEEPS - 1 && v == 0) W.clear();
      if (lock[v] || !isUsed[v] || !look[v]) continue; look[v] = 0; auto& mine = at[v]; mine.erase(std::remove_if(mine.begin(), mine.end(), [&](uint32_t q) { return dead[q]; }), mine.end()); if (mine.empty()) continue;
      ring.clear(); times.clear(); for (uint32_t q : mine) for (uint32_t w : T[q]) if (w != v) { const auto it = std::find(ring.begin(), ring.end(), w); if (it == ring.end()) { ring.push_back(w); times.push_back(1); } else times[it - ring.begin()]++; }
      std::vector<uint32_t> ends; bool odd = false; for (size_t i = 0; i < ring.size(); i++) { if (times[i] == 1) ends.push_back(ring[i]); else if (times[i] != 2) odd = true; } if (odd || (ends.size() != 0 && ends.size() != 2)) { lock[v] = 1; no_("knot"); continue; }
      if (ends.size() == 2) { const double dx = X(ends[1]) - X(ends[0]), dz = Z(ends[1]) - Z(ends[0]), L = std::hypot(dx, dz); if (L < 1e-6 || std::fabs(cross(ends[0], ends[1], v)) / L > 0.004) { no_("bent border"); continue; } const double u = ((X(v) - X(ends[0])) * dx + (Z(v) - Z(ends[0])) * dz) / (L * L); if (u <= 0 || u >= 1) { no_("border fold"); continue; } if (!holds(v, ends[0], ends[1], ends[1], 1 - u, u, 0)) { no_("border differs"); continue; } }
      const auto& to = ends.size() == 2 ? ends : ring; int bestQ = -1; double bestS = 0;
      for (size_t k = 0; k < to.size(); k++) { const uint32_t u = to[k]; bool ok = true, inside = ends.size() == 2; double worst = 1e9;
        for (uint32_t q : mine) { auto t = T[q]; if (t[0] == u || t[1] == u || t[2] == u) continue; const double was = cross(t[0], t[1], t[2]); for (uint32_t& w : t) if (w == v) w = u; const double is = cross(t[0], t[1], t[2]); if (is * was <= 0 || std::fabs(is) < 1e-3) { ok = false; no_("u: flips"); break; }
          const double e = std::max({std::hypot(X(t[0]) - X(t[1]), Z(t[0]) - Z(t[1])), std::hypot(X(t[1]) - X(t[2]), Z(t[1]) - Z(t[2])), std::hypot(X(t[2]) - X(t[0]), Z(t[2]) - Z(t[0]))}), thin = std::fabs(is) / (e * e); if (e > LONGEST || thin < 0.04) { ok = false; no_(e > LONGEST ? "u: long" : "u: sliver"); break; } worst = std::min(worst, thin);
          if (!inside) { const double wa = cross(v, t[1], t[2]) / is, wc = cross(t[0], v, t[2]) / is, wd = 1 - wa - wc; if (wa > -1e-6 && wc > -1e-6 && wd > -1e-6) { if (!holds(v, t[0], t[1], t[2], wa, wc, wd)) { ok = false; if (why) no_(std::fabs(Y(t[0]) * wa + Y(t[1]) * wc + Y(t[2]) * wd - Y(v)) > FLAT * R.tol(X(v), Z(v)) ? "u: height" : co && std::fabs(b.colors[t[0] * 4 + 3] * wa + b.colors[t[1] * 4 + 3] * wc + b.colors[t[2] * 4 + 3] * wd - b.colors[v * 4 + 3]) > SAME ? "u: alpha" : "u: page or colour"); break; } inside = true; } } }
        if (!ok || !inside || worst <= bestS) continue;
        for (uint32_t w : ring) if (w != u && !edgeOk(u, w)) { bool drawn = false; for (uint32_t q : mine) { const auto& t = T[q]; if ((t[0] == u || t[1] == u || t[2] == u) && (t[0] == w || t[1] == w || t[2] == w)) drawn = true; } if (!drawn) { ok = false; no_("u: off the ground"); break; } }
        if (!ok) continue;
        { size_t shared = 0; for (uint32_t w : ring) if (w != u) for (uint32_t q : at[u]) if (!dead[q] && (T[q][0] == w || T[q][1] == w || T[q][2] == w)) { bool own = false; for (uint32_t m2 : mine) own |= m2 == q; if (!own) { bool n = false; for (uint32_t m2 : mine) { const auto& t = T[m2]; if ((t[0] == u || t[1] == u || t[2] == u) && (t[0] == w || t[1] == w || t[2] == w)) n = true; } if (!n) shared++; } } if (shared) { no_("u: shared"); continue; } }   // (never two sheets on one edge)
        bestQ = (int)k; bestS = worst; }
      if (bestQ < 0) { no_("NONE"); continue; } const uint32_t u = to[bestQ]; for (uint32_t q : mine) { auto& t = T[q]; if (t[0] == u || t[1] == u || t[2] == u) { dead[q] = 1; continue; } for (uint32_t& w : t) if (w == v) w = u; at[u].push_back(q); } for (uint32_t w : ring) look[w] = 1; mine.clear(); isUsed[v] = 0; more = true;
    }
  }
  if (why && nt > 2000) { std::string l; for (auto& q : W) l += " " + q.first + " " + std::to_string(q.second) + ","; size_t left = 0; for (char d : dead) left += !d; std::fprintf(stderr, "[thin] -> %zu:%s\n", left, l.c_str()); }
  // what is left, packed
  std::vector<uint32_t> to(nv, UINT32_MAX); MeshBuilder o; uint32_t n = 0; std::vector<uint32_t> idx; for (uint32_t q = 0; q < T.size(); q++) if (!dead[q]) for (uint32_t v : T[q]) { if (to[v] == UINT32_MAX) { to[v] = n++; const auto put = [&](std::vector<double>& d, const std::vector<double>& s, size_t k) { d.insert(d.end(), s.begin() + v * k, s.begin() + (v + 1) * k); }; put(o.positions, b.positions, 3); if (no) put(o.normals, b.normals, 3); if (uv) put(o.uvs, b.uvs, 2); if (co) put(o.colors, b.colors, 4); if (u2) put(o.uvs2, b.uvs2, 2); } idx.push_back(to[v]); }
  if (uv && no) { b.positions.swap(o.positions); b.normals.swap(o.normals); b.uvs.swap(o.uvs); if (co) b.colors.swap(o.colors); if (u2) b.uvs2.swap(o.uvs2); b.indices.assign(idx.begin(), idx.end()); }
  return b.indices.size() / 3;
}
}  // namespace thin
}  // namespace geo
