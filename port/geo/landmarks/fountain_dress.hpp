// fountain_dress.hpp — PORT-ONLY: the rule for fountains nobody drew finely. Once a builder's painted water has become pools (painted_water::toPools), every basin of a plain fountain gets a rounded lip on its
// kerb with a wet, green line at the water, and if nothing plays in it yet, jets of one of four kinds, by a seed from its size (gush in the middle, arcs from the rim, both, low bubblers). In the model's own frame.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "fountain_kit.hpp"
namespace geo {
namespace fountain_dress {
TUNE(double, LIP, 0.05);          // how far the lip rises over the kerb, m
TUNE(double, LIP_W, 0.2);         // and how wide it lies
TUNE(double, LEAST, 1.2);         // m2: smaller water is a cup, left alone
TUNE(double, PLAY, 0.3);          // a jet's height, of the basin's radius
constexpr size_t PLAIN = 1500;    // triangles: above that somebody has drawn it
inline const std::set<std::string>& played() {   // their water comes from public/landmarks/*fountains.json
  static const std::set<std::string> s{"versaillesFontaineEnfantsOiseaux", "versaillesFontaineEnfantsPoissons"}; return s;
}
inline bool has(const std::string& p, std::initializer_list<const char*> w) { for (const char* q : w) if (p.find(q) != std::string::npos) return true; return false; }
/** the outlines of the last `made` pools (triangles that touch are one basin) */
inline std::vector<std::pair<Ring, double>> outlines(const MeshBuilder& o, size_t made) {
  using K = std::pair<long, std::pair<long, long>>; std::map<K, std::pair<P2, double>> at; std::map<std::pair<K, K>, int> edge;
  for (size_t i = o.water.size() - made; i < o.water.size(); i++) { const auto& f = o.water[i]; K k[3]; if (f.ring.size() != 3) continue;
    for (int j = 0; j < 3; j++) { const auto& q = f.ring[j]; k[j] = {std::lround(f.y * 20), {std::lround(q.x * 200), std::lround(q.z * 200)}}; at[k[j]] = {P2{q.x, q.z}, f.y + q.dy}; }
    for (int j = 0; j < 3; j++) { K a = k[j], b = k[(j + 1) % 3]; if (a == b) continue; if (b < a) std::swap(a, b); edge[{a, b}]++; } }
  std::map<K, std::vector<K>> next; for (auto& [e, n] : edge) if (n == 1) { next[e.first].push_back(e.second); next[e.second].push_back(e.first); }
  std::set<K> seen; std::vector<std::pair<Ring, double>> out;
  for (auto& [s, _] : next) { if (seen.count(s)) continue; Ring r; double y = 0; K c = s; for (;;) { seen.insert(c); r.push_back(at[c].first); y += at[c].second; bool on = false; for (const K& n : next[c]) if (!seen.count(n)) { c = n; on = true; break; } if (!on) break; }
    if (r.size() >= 4) out.push_back({r, y / r.size()}); }
  return out;
}
inline void dress(MeshBuilder& o, const std::string& proc, size_t made) {
  if (!made || o.indices.size() / 3 > PLAIN || !has(proc, {"ontaine", "ountain", "bassin", "Bassin", "basin", "Basin"})) return;
  bool play = has(proc, {"ontaine", "ountain"}) && !played().count(proc); for (const auto& f : o.water) if (f.kind == water::Feature::Jet) play = false;
  const std::vector<double> P = o.positions, C = o.colors;
  for (const auto& [r, y] : outlines(o, made)) {
    double cx = 0, cz = 0, A = 0, R = 1e9; const size_t n = r.size(); for (const P2& p : r) { cx += p.x / n; cz += p.z / n; } bool star = true; double turn = 0;
    for (size_t i = 0; i < n; i++) { const P2 a = r[i], b = r[(i + 1) % n]; const double c = (a.x - cx) * (b.z - cz) - (a.z - cz) * (b.x - cx), L = std::hypot(b.x - a.x, b.z - a.z); A += c / 2; if (std::abs(c) > 1e-6) { if (turn == 0) turn = c; else if (c * turn < 0) star = false; } if (L > 1e-4) R = std::min(R, std::abs(c) / L); }
    if (std::abs(A) < LEAST || !star) continue;
    double kerb = y, mid = y; Rgb stone{0.72, 0.68, 0.6};   // the kerb beside the water, and what stands in its middle
    for (size_t k = 0; k + 2 < P.size(); k += 3) { const double py = P[k + 1]; if (std::hypot(P[k] - cx, P[k + 2] - cz) < R * 0.3) mid = std::max(mid, py); if (py <= kerb + 1e-4 || py > y + 0.45) continue; for (const P2& p : r) if (std::hypot(P[k] - p.x, P[k + 2] - p.z) < 0.14) { kerb = py; stone = {C[k / 3 * 4], C[k / 3 * 4 + 1], C[k / 3 * 4 + 2]}; break; } }
    if (kerb > y + 0.01) {
      const double w = std::min(LIP_W, R * 0.2), t = kerb + LIP, in = -0.03; const Rgb wet = shade(stone, 0.55), green{0.16, 0.2, 0.1};
      fkit::band(o, r, in, y + 0.03, in, kerb, wet, 0, true); fkit::band(o, r, in, y - 0.03, in, y + 0.03, green, 0, true);
      const double q[][2] = {{in, kerb - 0.005}, {in, kerb + LIP * 0.5}, {in + w * 0.12, kerb + LIP * 0.87}, {in + w * 0.3, t}, {in + w * 0.7, t}, {in + w * 0.88, kerb + LIP * 0.87}, {in + w, kerb + LIP * 0.5}, {in + w, kerb - 0.005}};
      for (int i = 0; i < 7; i++) fkit::band(o, r, q[i][0], q[i][1], q[i + 1][0], q[i + 1][1], shade(stone, 1.03), 0);
    }
    if (!play || R < 0.5) continue;
    const bool full = mid > y + 0.3; const int seed = (int)(std::lround(std::abs(A) * 13 + n) % 4), kind = full ? 1 : seed; const double h = std::clamp(R * PLAY * 1.6, 0.35, 3.0);
    if (kind == 0 || kind == 2) fkit::gush(o, cx, y, cz, h, 0.025 + 0.006 * R, y, std::min(R * 0.5, 1.6));
    if (kind == 1 || kind == 2) { const int m = std::clamp((int)std::lround(R * 4), 6, 20); for (int i = 0; i < m; i++) { const double a = turned::TAU * i / m, s = std::sin(a), c = std::cos(a), e = full ? 0.52 : 0.25; fkit::spray(o, {cx + s * R * 0.88, y + 0.02, cz + c * R * 0.88}, {cx + s * R * e, y, cz + c * R * e}, h * 0.55, 0.016); o.water.push_back(water::splashF({cx + s * R * e, y + 0.012, cz + c * R * e}, 0.16 + 0.05 * R)); } }
    if (kind == 3) for (int i = 0; i < 5; i++) { const double a = turned::TAU * i / 5, d = i ? R * 0.5 : 0; fkit::gush(o, cx + std::sin(a) * d, y, cz + std::cos(a) * d, h * 0.35, 0.035, y, 0.3 + 0.1 * R); }
  }
}
}  // namespace fountain_dress
}  // namespace geo
