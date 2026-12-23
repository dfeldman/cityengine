// green_places.hpp — pots before shops and cafés, weeds along the foot of the walls (2026-12-23): the small green of an ordinary street, from geo/greens.hpp's scans. Pots at house doors are furniture_fine3's.
// Called by the worker once a tile (godot/src/terraces_port.cpp); the marks stand in the world's own place.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>
#include "balcony_spots.hpp"
#include "greens.hpp"
#include "leaf_fall.hpp"
#include "tune.hpp"
namespace geo { namespace greens {
TUNE(double, SHOP_POTS, 0.42); TUNE(double, FOOD_POTS, 0.62);   // of the shops, of the cafés and restaurants: have something green by the front
TUNE(double, PAIR, 0.45);        // of those: one at either side
TUNE(double, WALL_WEEDS, 0.13); TUNE(double, WALL_BACK, 2.4);  // weeds a metre of wall foot
TUNE(double, POT_OUT, 0.34);     // a pot's middle from the wall, m
TUNE(double, BALCONY_GREEN, 0.05);   // of the balconies: have flower boxes or pots
struct Places { std::vector<fine::Mark> marks; int pots = 0, weeds = 0, boxes = 0; };
/** a pot or box with what grows in it, standing at x, y, z; yaw: its back to the wall. Returns how far it reaches along the wall, m */
inline double potted(std::vector<fine::Mark>& out, int look, double x, double y, double z, double yaw, leaffall::Rnd& r) {
  const double c = std::cos(yaw), s = std::sin(yaw); const auto put = [&](int g, double dx, double dy, double dz, double turn, double tall, double wide, fine::Tint t = {1, 1, 1}) { out.push_back({fine::GREEN + g, x + dx * c + dz * s, y + dy, z - dx * s + dz * c, yaw + turn, t, {1, 1, 1}, tall, wide}); };
  const double q = 0.9 + 0.2 * r(), any = r() * 6.2832; const fine::Tint POT[4] = {{1, 1, 1}, {0.82, 0.80, 0.80}, {0.50, 0.62, 0.72}, {1.25, 1.35, 1.40}}; const fine::Tint& pot = POT[(int)(r() * 3.99)];
  switch (look) {
    case 0: put(BUSH_POT, 0, 0, 0, any, q * 0.95, q * 0.85); return 0.36;
    case 1: put(PALM_POT, 0, 0, 0, any, q * 1.05, q * 0.95); return 0.36;
    case 2: { const double k = 1.75 * q; put(CLAY, 0, 0, 0, any, k, k, pot); for (int i = 0; i < 4; i++) { const double a = any + i * 1.7, d = i ? 0.085 * k : 0; put(i % 2 ? SHRUB_A : SHRUB_B, std::cos(a) * d, 0.165 * k, std::sin(a) * d, a, 1.5 + 0.5 * r(), 1.9); } return 0.30; }
    case 3: { const double k = 1.45 * q; put(CLAY, 0, 0, 0, any, k, k, pot); put(r() < 0.5 ? CALATHEA : ANTHURIUM, 0, 0.16 * k, 0, any, 1.15, 0.85); return 0.30; }
    case 4: { const double k = 1.35 * q; put(CLAY, 0, 0, 0, any, k, k, pot); put(FERN_B, 0, 0.165 * k, 0, any, 1.0, 0.65); return 0.30; }
    case 5: { put(BOX_A, 0, 0, 0, 0, 0.95, 0.95); for (int i = 0; i < 3; i++) put(SHRUB_D, -0.34 + 0.34 * i, 0.38, 0, any + i * 2.1, 0.40 + 0.10 * r(), 0.32); return 0.62; }
    case 6: { put(BOX_A, 0, 0, 0, 0, 0.85, 0.95); for (int i = 0; i < 10; i++) put(i % 3 == 2 ? EMPODIUM : i % 3 ? PERIWINKLE_B : PERIWINKLE, -0.46 + 0.102 * i, 0.34, (r() - 0.5) * 0.22, r() * 6.28, 1.25 + 0.4 * r(), 1.9); return 0.62; }
    default: { const double k = 1.1 * q; put(CLAY, -0.17, 0, 0.02, any, k, k, pot); put(EMPODIUM, -0.17, 0.165 * k, 0.02, any, 1.2, 1.3); put(EMPODIUM_B, -0.15, 0.165 * k, 0, any + 2, 1.2, 1.3); put(SUCCULENT_POT, 0.16, 0, 0.05, any, 1.25 * q, 1.25 * q); put(SUCCULENT_POT, 0.02, 0, 0.21, any + 1, q, q); return 0.36; }
  }
}
/** flower boxes behind the rails of some balconies: a run of them, or a pot at one end */
inline int onBalconies(std::vector<fine::Mark>& out, const std::vector<Balcony>& all) {
  int n = 0; for (const Balcony& b : all) { leaffall::Rnd r = leaffall::seeded(b.x0 * 91.7 + b.z1 * 377.3 + b.y * 1301); if (r() > BALCONY_GREEN) continue; const double L = std::hypot(b.x1 - b.x0, b.z1 - b.z0), ux = (b.x1 - b.x0) / std::max(L, 1e-6), uz = (b.z1 - b.z0) / std::max(L, 1e-6), yaw = std::atan2(b.nx, b.nz), in = std::min(0.16, b.depth * 0.5); if (L < 0.8) continue;
    const double from = L > 3 ? r() * (L - 2.4) : 0.1, len = std::min(L - 0.2, 0.9 + 2.6 * r()); const int look = (int)(r() * 3), k = std::max(1, (int)(len / 0.62));
    for (int i = 0; i < k; i++) { const double at = from + 0.35 + i * 0.62; if (at > L - 0.25) break; const double x = b.x0 + ux * at - b.nx * in, z = b.z0 + uz * at - b.nz * in; const auto put = [&](int g, double off, double y, double turn, double tall, double wide) { out.push_back({fine::GREEN + g, x + ux * off, b.y + y, z + uz * off, turn, {1, 1, 1}, {1, 1, 1}, tall, wide}); };
      put(BOX_A, 0, 0, yaw, 0.45, 0.47); for (int q = 0; q < 4; q++) { const double o = -0.21 + 0.14 * q; if (look == 0) put(q % 2 ? PERIWINKLE : PERIWINKLE_B, o, 0.17, r() * 6.28, 1.6 + 0.7 * r(), 2.4); else if (look == 1) put(q % 2 ? EMPODIUM : EMPODIUM_B, o, 0.17, r() * 6.28, 1.6 + 0.5 * r(), 1.6); else if (q < 2) put(q ? SHRUB_B : SHRUB_A, o * 1.2 + 0.05, 0.16, r() * 6.28, 1.5 + 0.8 * r(), 2.2); } n++; } }
  return n;
}
inline Places places(const TileData& td, const std::vector<const PackedEdge*>& edges, const std::function<double(double, double)>& h) {
  using leaffall::toSeg; Places out; if (!lib().ok) return out; std::vector<leaffall::Seg> S; leaffall::Index si;
  for (const PackedEdge* e : edges) { if (e->foot || e->bridge || e->tunnel || e->bore || e->passage) continue; const double half = e->width / 2, walk = std::max(0.0, e->walk); if (walk < 1.2) continue; for (size_t i = 3; i < e->points.size(); i += 2) { S.push_back({(float)e->points[i - 3], (float)e->points[i - 2], (float)e->points[i - 1], (float)e->points[i], (float)half, (float)walk, false}); const auto& s = S.back(); si.put((uint32_t)S.size() - 1, s.ax, s.az, s.bx, s.bz, half + walk + 1.5); } }
  const auto pavement = [&](double x, double z) { double w = -1; for (uint32_t i : si.of(x, z)) { const auto& s = S[i]; double t; const double d = toSeg(x, z, s.ax, s.az, s.bx, s.bz, t); if (d < s.half + 0.1) return -1.0; if (d < s.half + s.walk + WALL_BACK) w = std::max(w, d - s.half); } return w; };   // metres from the kerb; -1: no pavement
  struct W { double ax, az, bx, bz, nx, nz, L; }; std::vector<W> walls; leaffall::Index wi;
  for (const PackedBuilding& b : td.buildings) {
    const size_t n = b.ring.size() / 2; if (n < 3 || b.minHeight.value_or(0) > 1.5) continue; double A = 0; for (size_t i = 0, j = n - 1; i < n; j = i++) A += b.ring[2 * j] * b.ring[2 * i + 1] - b.ring[2 * i] * b.ring[2 * j + 1];
    for (size_t i = 0, j = n - 1; i < n; j = i++) { W w{b.ring[2 * j], b.ring[2 * j + 1], b.ring[2 * i], b.ring[2 * i + 1], 0, 0, 0}; w.L = std::hypot(w.bx - w.ax, w.bz - w.az); if (w.L < 2.5) continue; const double s = A > 0 ? 1 : -1; w.nx = s * (w.bz - w.az) / w.L; w.nz = -s * (w.bx - w.ax) / w.L; if (pavement((w.ax + w.bx) / 2 + w.nx * 0.4, (w.az + w.bz) / 2 + w.nz * 0.4) < 0) continue; walls.push_back(w); wi.put((uint32_t)walls.size() - 1, w.ax, w.az, w.bx, w.bz, 8); }
  }
  const auto up = [&](double x, double z) { return h(x, z) + 0.15; }; std::vector<std::array<double, 3>> taken;
  for (const PackedPoi& p : td.pois) {
    const bool food = p.kind == "food"; leaffall::Rnd r = leaffall::seeded(p.x * 57.3 + p.z * 811.9); if (r() > (food ? FOOD_POTS : SHOP_POTS)) continue; const W* w = nullptr; double bd = 8, t = 0; for (uint32_t i : wi.of(p.x, p.z)) { double u; const double d = toSeg(p.x, p.z, walls[i].ax, walls[i].az, walls[i].bx, walls[i].bz, u); if (d < bd) { bd = d; w = &walls[i]; t = u; } } if (!w) continue;
    const int look = food ? (const int[]){0, 1, 5, 6, 2, 3, 5, 1}[(int)(r() * 7.99)] : (const int[]){2, 4, 7, 0, 3, 6, 7, 2}[(int)(r() * 7.99)]; const double yaw = std::atan2(w->nx, w->nz), side = r() < 0.5 ? -1 : 1, off = 1.25 + 0.9 * r(); const bool two = r() < PAIR;
    for (int k = 0; k < (two ? 2 : 1); k++) { const double at = t * w->L + (k ? -side : side) * off, reach = look == 5 || look == 6 ? 0.62 : 0.36; if (at < reach || at > w->L - reach) continue; const double x = w->ax + (w->bx - w->ax) * at / w->L + w->nx * POT_OUT, z = w->az + (w->bz - w->az) * at / w->L + w->nz * POT_OUT; if (pavement(x + w->nx * 0.3, z + w->nz * 0.3) < 1.1) continue; bool hit = false; for (auto& q : taken) hit |= std::hypot(q[0] - x, q[1] - z) < q[2] + reach + 0.15; if (hit) continue; taken.push_back({x, z, reach}); potted(out.marks, look, x, up(x, z), z, yaw, r); out.pots++; }
  }
  for (const W& w : walls) { leaffall::Rnd r = leaffall::seeded(w.ax * 31.7 + w.bz * 477.1); const int n = (int)(w.L * WALL_WEEDS * (0.3 + 1.4 * r()) + r()); for (int k = 0; k < n; k++) { const double at = 0.1 + r() * (w.L - 0.2), o = 0.015 + 0.05 * r() * r(), x = w.ax + (w.bx - w.ax) * at / w.L + w.nx * o, z = w.az + (w.bz - w.az) * at / w.L + w.nz * o, u = r(), q = 0.55 + 0.7 * r(); const int g = u < 0.30 ? WEED : u < 0.55 ? WEED_B : u < 0.75 ? SORREL : u < 0.90 ? DANDELION : u < 0.96 ? NETTLE : FERN_B; const double f = g == FERN_B ? 0.4 : g == SORREL ? 3.4 : g == WEED ? 2.2 : g == WEED_B ? 2.6 : g == NETTLE ? 2.0 : 1.3; out.marks.push_back({fine::GREEN + g, x, up(x, z) + 0.01, z, r() * 6.2832, {1, 1, 1}, {1, 1, 1}, q * f, q * f}); out.weeds++; } }
  return out;
}
} }
