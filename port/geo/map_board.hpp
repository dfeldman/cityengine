// map_board.hpp — PORT-ONLY: the plan of the quarter on a bus shelter, a hire bike terminal, a wayfinding post: the city's own streets, water and greens round that very spot (north up), a red point where
// one stands. Built as flat coloured shapes a hair's breadth over each other, in the city's frame, so it stays sharp at arm's length; drawn as furniture (surface PRINT). No names, no signs of any company.
#pragma once
#include <map>
#include "earcut.hpp"
#include "furniture_fine.hpp"
#include "tile.hpp"
#include "tune.hpp"

namespace geo {
namespace map_board {
TUNE(double, MB_LIFT, 0.0009);   // m between two layers
/** a pane that shows the plan: its middle and the way it looks (0 +z, 1 +x, 2 -z, 3 -x) in the piece's frame, half its width and height, metres of city across its width */
struct Pane { double x, y, z; int look; double hx, hy, across; };
inline std::vector<Pane> panesOf(int kind) {
  switch (kind) { case fine::BOULEVARD_SHELTER: return {{-1.7455, 1.4, -.15, 1, .40, .50, 620}, {-1.8080, 1.38, -.15, 3, .52, .74, 900}}; case fine::DOWNTOWN_SHELTER: return {{-.9, 1.6, -.7590, 0, .275, .395, 700}}; case fine::VELIB_TERMINAL: return {{.0930, 1.50, 0, 1, .195, .270, 420}}; case fine::MAP_KIOSK: return {{0, 1.30, .1185, 0, .385, .68, 700}, {0, 1.30, -.1185, 2, .385, .68, 700}}; default: return {}; }
}
using Poly = std::vector<std::array<double, 2>>;
/** the part of a ring inside a rectangle about the origin */
inline Poly clip(Poly p, double hx, double hy) { for (int e = 0; e < 4 && !p.empty(); e++) { const int k = e & 1; const double lim = k ? hy : hx, s = e < 2 ? 1 : -1; Poly q; for (size_t i = 0; i < p.size(); i++) { const auto &a = p[i], &b = p[(i + 1) % p.size()]; const double da = lim - s * a[k], db = lim - s * b[k]; if (da >= 0) q.push_back(a); if ((da >= 0) != (db >= 0)) { const double t = da / (da - db); q.push_back({a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t}); } } p = std::move(q); } return p; }
/** the plans of these pieces, in the city's frame. (what of the city is loaded round about) */
template <class City> inline fine::Piece build(const std::vector<fine::Mark>& marks, const City& c0) {
  fine::Piece m(true); using fine::Mat; using fine::P3; const auto ink = [&](double r, double g, double b) { return m.look(fine::PRINT, r, g, b); };
  const Mat paper = ink(.86, .83, .76), green = ink(.62, .77, .52), water = ink(.55, .73, .86), small = ink(.97, .97, .95), big = ink(.96, .85, .52), walk = ink(.78, .75, .68), rail = ink(.45, .45, .47), here = ink(.80, .10, .08), white = ink(.98, .98, .97);
  for (const fine::Mark& q : marks) for (const Pane& w : panesOf(q.kind)) {
    const double c = std::cos(q.yaw), s = std::sin(q.yaw), px = q.x + w.x * q.wide * c + w.z * q.wide * s, pz = q.z - w.x * q.wide * s + w.z * q.wide * c, py = q.y + w.y * q.tall, lx = w.look == 1 ? 1 : w.look == 3 ? -1 : 0, lz = w.look == 0 ? 1 : w.look == 2 ? -1 : 0; const P3 N{lx * c + lz * s, 0, -lx * s + lz * c}, R{-N.z, 0, N.x};   // (x east, z north: seen from in front the right hand is N x up)
    const double S = 2 * w.hx / w.across, HX = w.across / 2, HY = w.hy / S; const auto at = [&](double u, double v, int layer) { return P3{px + R.x * u * S + N.x * MB_LIFT * layer, py + v * S, pz + R.z * u * S + N.z * MB_LIFT * layer}; };
    const auto lay = [&](Poly p, int layer, Mat ink_) { p = clip(std::move(p), HX, HY); if (p.size() < 3) return; std::vector<double> f; for (const auto& a : p) { f.push_back(a[0]); f.push_back(a[1]); } const auto t = p.size() == 4 ? std::vector<uint32_t>{0, 1, 2, 0, 2, 3} : earcut(f, {}); const uint32_t o = (uint32_t)m.v.size(); for (const auto& a : p) m.put(at(a[0], a[1], layer), N, ink_); for (uint32_t i : t) m.i.push_back(o + i); };
    const auto line = [&](const Flat& p, double half, int layer, Mat ink_) { for (size_t i = 0; i + 3 < p.size(); i += 2) { const double ax = p[i] - q.x, az = p[i + 1] - q.z, bx = p[i + 2] - q.x, bz = p[i + 3] - q.z, l = std::hypot(bx - ax, bz - az); if (l < .1 || std::min(ax, bx) > HX + half || std::max(ax, bx) < -HX - half || std::min(az, bz) > HY + half || std::max(az, bz) < -HY - half) continue; const double ex = (bx - ax) / l * half, ez = (bz - az) / l * half; lay({{ax - ex * .6 - ez, az - ez * .6 + ex}, {bx + ex * .6 - ez, bz + ez * .6 + ex}, {bx + ex * .6 + ez, bz + ez * .6 - ex}, {ax - ex * .6 + ez, az - ez * .6 - ex}}, layer, ink_); } };
    lay({{-HX, -HY}, {HX, -HY}, {HX, HY}, {-HX, HY}}, 0, paper);
    for (double tx = std::floor((q.x - HX) / City::TILE) - 1; tx <= std::floor((q.x + HX) / City::TILE) + 1; tx++) for (double tz = std::floor((q.z - HY) / City::TILE) - 1; tz <= std::floor((q.z + HY) / City::TILE) + 1; tz++) { const std::string key = City::key(tx, tz);
      if (const auto* l = c0.areasIn.find(key)) for (const TileArea& a : *l) { const bool wet = a.kind == "water", grn = a.kind == "park" || a.kind == "grass" || a.kind == "wood" || a.kind == "lawn"; if (!wet && !grn) continue; Poly p; for (size_t i = 0; i + 1 < a.ring.size(); i += 2) p.push_back({a.ring[i] - q.x, a.ring[i + 1] - q.z}); lay(std::move(p), wet ? 2 : 1, wet ? water : green); }
      if (const auto* l = c0.railsIn.find(key)) for (const PackedRail& r : *l) if (!r.disused && !(r.layer && *r.layer < 0)) line(r.points, 1.6, 3, rail);
      if (const auto* l = c0.edgesIn.find(key)) for (const PackedEdge& e : *l) { if (e.tunnel) continue; if (e.foot) line(e.points, 1.3, 3, walk); else line(e.points, std::max(3.6, e.width / 2 + 1), e.width >= 11 ? 5 : 4, e.width >= 11 ? big : small); } }
    const auto disc = [&](double r, int layer, Mat i) { Poly p; for (int k = 0; k < 20; k++) p.push_back({r * std::cos(k * M_PI / 10), r * std::sin(k * M_PI / 10)}); lay(std::move(p), layer, i); }; const double r = w.hx * .055 / S; disc(r * 1.45, 6, white); disc(r, 7, here); disc(r * .35, 8, white);
  }
  return m;
}
}  // namespace map_board
}  // namespace geo
