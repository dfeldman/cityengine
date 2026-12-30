// letters3d.hpp — letters with depth in a real typeface, set at run time from baked outlines (geo/letters3d_data.hpp, tools/letters-bake.py): front, sides, a back where it
// can be seen, a neon line round the edge. A line of text is laid on any surface by `map` (u along the line, v up from its foot, d toward the reader).
// Vertex colour alpha is the caller's (landmarks: EMIT / FIXED; the letters-port shader: a code, letter_signs.hpp). Heavy header: only letters_port.cpp and tests include it.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include "letters3d_file.hpp"
#include "mesh_builder.hpp"
#include "tune.hpp"

namespace geo { namespace letters3d {

TUNE(double, NEON_WIDE, 0.045);    // a neon line round a letter: its width, its inset from the edge and its lift, shares of the cap height
TUNE(double, NEON_IN, 0.05);
TUNE(double, NEON_LIFT, 0.03);
TUNE(double, SPACE_VERT, 1.3);     // one letter over the other: the step, in cap heights

struct Glyph { double adv = 0; const short *loops = nullptr, *xy = nullptr, *tri = nullptr; int nl = 0, nv = 0, nt = 0; double x0 = 0, x1 = 0; };
struct Font { std::unordered_map<uint32_t, Glyph> g; };
inline const std::unordered_map<std::string, Font>& fonts() {
  static const std::unordered_map<std::string, Font> F = [] {
    std::unordered_map<std::string, Font> f;
    const Outlines& O = outlines();
    for (const auto& ix : O.index) {
      const short* p = O.numbers.data() + ix[2]; Glyph q; q.adv = *p++ / 1000.0; q.nl = *p++; q.loops = p; p += q.nl; q.nv = *p++; q.xy = p; p += q.nv * 2; q.nt = *p++; q.tri = p;
      if (q.nv) { q.x0 = 1e9; q.x1 = -1e9; for (int i = 0; i < q.nv; i++) { q.x0 = std::min(q.x0, q.xy[i * 2] / 1000.0); q.x1 = std::max(q.x1, q.xy[i * 2] / 1000.0); } }
      f[O.styles[(size_t)ix[0]]].g[(uint32_t)ix[1]] = q;
    }
    return f;
  }();
  return F;
}
inline const Font& font(const std::string& n) { const auto& F = fonts(); auto it = F.find(n); return it != F.end() ? it->second : F.at("grotesque"); }
inline std::vector<uint32_t> cps(const std::string& s) {
  std::vector<uint32_t> o;
  for (size_t i = 0; i < s.size();) { const unsigned char c = (unsigned char)s[i]; const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; uint32_t v = n == 1 ? c : n == 2 ? c & 0x1f : n == 3 ? c & 0x0f : c & 7; for (int k = 1; k < n && i + k < s.size(); k++) v = v << 6 | ((unsigned char)s[i + k] & 0x3f); o.push_back(v); i += n; }
  return o;
}
inline bool has(const Font& f, const std::vector<uint32_t>& t) { for (uint32_t c : t) if (!f.g.count(c)) return false; return !t.empty(); }
/** the line's length in cap heights; `track` extra between letters */
inline double length(const Font& f, const std::vector<uint32_t>& t, double track = 0) { double w = 0; for (uint32_t c : t) { auto i = f.g.find(c); w += (i == f.g.end() ? 0.5 : i->second.adv) + track; } return w - (t.empty() ? 0 : track); }

struct Look {
  Rgb face{0.9, 0.9, 0.9}, side{0.5, 0.5, 0.5}, neon{1, 1, 1};
  double kFace = 0, kSide = 0, kNeon = 0;     // vertex alpha of the front, the sides, the neon line
  double d0 = 0, d1 = 0.2;                    // back and front of the letters, metres toward the reader
  bool back = false, line = false;            // back: the letters are seen from behind too; line: a neon line round every edge
  double slant = 0, u0 = 0, u1 = 0, v0 = 0, v1 = 0;   // slant; the two UV pairs every vertex gets
  double faceU = 0;
};
using Map = std::function<V3(double, double, double)>;
inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline double dot(const V3& a, const V3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline V3 unit(const V3& a) { const double l = std::sqrt(dot(a, a)); return l > 0 ? V3{a[0] / l, a[1] / l, a[2] / l} : V3{0, 1, 0}; }
/** a triangle fan-free list wound by MeshBuilder::quad's rule (cross . n <= 0) */
inline void tri(MeshBuilder& o, uint32_t a, uint32_t b, uint32_t c, const V3& n) {
  auto P = [&](uint32_t i) { return V3{o.positions[i * 3], o.positions[i * 3 + 1], o.positions[i * 3 + 2]}; };
  if (dot(cross(sub(P(b), P(a)), sub(P(c), P(a))), n) > 0) std::swap(b, c);
  o.indices.insert(o.indices.end(), {a, b, c});
}
inline void vert(MeshBuilder& o, const V3& p, const V3& n, const Rgb& c, double k, double u, double v) {
  o.positions.insert(o.positions.end(), {p[0], p[1], p[2]}); o.normals.insert(o.normals.end(), {n[0], n[1], n[2]}); o.uvs.insert(o.uvs.end(), {u, v}); o.colors.insert(o.colors.end(), {c[0], c[1], c[2], k});
}
inline void face(MeshBuilder& o, const std::array<V3, 4>& p, const V3& n, const Rgb& c, double k, double u, double v) { o.quad(p, n, {V2{u, v}, V2{u, v}, V2{u, v}, V2{u, v}}, c, k); }

/** one letter with its pen at (u, v), `h` high, `sx` stretched sideways */
inline void letter(MeshBuilder& o, const Glyph& g, double u, double v, double h, double sx, const Look& k, const Map& map) {
  if (!g.nv) return;
  auto X = [&](int i, double inX = 0, double inY = 0) { const double y = g.xy[i * 2 + 1] / 1000.0 * h + inY; return std::array<double, 2>{u + g.xy[i * 2] / 1000.0 * h * sx + inX + k.slant * y, v + y}; };
  const auto c0 = X(0); const double e = h * 0.05;
  const V3 at = map(c0[0], c0[1], k.d1), n = unit(sub(map(c0[0], c0[1], k.d1 + e), at));   // toward the reader (one direction a letter: the surfaces bend gently)
  for (int side = 0; side < (k.back ? 2 : 1); side++) {
    const V3 m = side ? V3{-n[0], -n[1], -n[2]} : n; const uint32_t b = (uint32_t)o.vertexCount();
    for (int i = 0; i < g.nv; i++) { const auto q = X(i); vert(o, map(q[0], q[1], side ? k.d0 : k.d1), m, side ? k.side : k.face, side ? k.kSide : k.kFace, k.faceU, k.v0); }
    for (int t = 0; t < g.nt; t++) tri(o, b + g.tri[t * 3], b + g.tri[t * 3 + 1], b + g.tri[t * 3 + 2], m);
  }
  int s = 0;
  for (int l = 0; l < g.nl; l++) {
    const int c = g.loops[l]; std::vector<std::array<double, 2>> in((size_t)c);   // the edge's outward direction at every corner (the letter lies left of its loops)
    for (int i = 0; i < c; i++) {
      const auto a = X(s + (i + c - 1) % c), b = X(s + i), d = X(s + (i + 1) % c);
      double ax = b[1] - a[1], ay = -(b[0] - a[0]), bx = d[1] - b[1], by = -(d[0] - b[0]); const double la = std::hypot(ax, ay), lb = std::hypot(bx, by); if (la > 0) ax /= la, ay /= la; if (lb > 0) bx /= lb, by /= lb;
      double mx = ax + bx, my = ay + by; const double f = 1 / std::max(0.5, (mx * mx + my * my) / 2); in[(size_t)i] = {mx * f, my * f};
    }
    for (int i = 0; i < c; i++) {
      const int j = (i + 1) % c; const auto a = X(s + i), b = X(s + j);
      if (k.d1 - k.d0 > 1e-3) {
        const V3 p0 = map(a[0], a[1], k.d0), p1 = map(b[0], b[1], k.d0), p2 = map(b[0], b[1], k.d1), p3 = map(a[0], a[1], k.d1);
        const V3 out = unit(sub(map(a[0] + (b[1] - a[1]), a[1] - (b[0] - a[0]), k.d0), p0)); face(o, {p0, p1, p2, p3}, out, k.side, k.kSide, k.u0, k.v0);
      }
      if (k.line) {
        const double i0 = h * NEON_IN, i1 = h * (NEON_IN + NEON_WIDE), d = k.d1 + h * NEON_LIFT; const auto &p = in[(size_t)i], &q = in[(size_t)j];
        face(o, {map(a[0] - p[0] * i1, a[1] - p[1] * i1, d), map(b[0] - q[0] * i1, b[1] - q[1] * i1, d), map(b[0] - q[0] * i0, b[1] - q[1] * i0, d), map(a[0] - p[0] * i0, a[1] - p[1] * i0, d)}, n, k.neon, k.kNeon, k.u1, k.v1);
      }
    }
    s += c;
  }
}
/** a line centred on u = 0, its foot at v = 0; `width` > 0: squeezed or stretched to that length. Returns the length drawn */
inline double line(MeshBuilder& o, const Font& f, const std::vector<uint32_t>& t, double h, double track, double width, const Look& k, const Map& map) {
  const double nat = length(f, t, track) * h, sx = width > 0 && nat > 0 ? width / nat : 1; double u = -nat * sx / 2;
  for (uint32_t c : t) { auto i = f.g.find(c); if (i == f.g.end()) continue; letter(o, i->second, u, 0, h, sx, k, map); u += (i->second.adv + track) * h * sx; }
  return nat * sx;
}
/** one letter over the other, centred on u = 0 and v = 0. Returns the height drawn */
inline double column(MeshBuilder& o, const Font& f, const std::vector<uint32_t>& t, double h, double step, const Look& k, const Map& map) {
  const auto small = [](uint32_t c) { return c == '\'' || c == 0x2019; };   // (an apostrophe hangs beside the letter over it: BIG AL'S)
  double H = -(step - 1) * h; for (uint32_t c : t) H += (c == ' ' ? 0.6 : small(c) ? 0 : 1) * step * h;
  double v = H / 2 - h, w = 0;
  for (uint32_t c : t) { if (c == ' ') { v -= 0.6 * step * h; continue; }
    if (small(c)) { auto i = f.g.find(c); if (i != f.g.end()) letter(o, i->second, w + 0.06 * h - i->second.x0 * h, v + step * h, h, 1, k, map); continue; }
    if (auto q = f.g.find(c); q != f.g.end()) w = (q->second.x1 - q->second.x0) / 2 * h;
    auto i = f.g.find(c); if (i != f.g.end()) letter(o, i->second, -(i->second.x0 + i->second.x1) / 2 * h, v, h, 1, k, map); v -= step * h; }
  return H;
}

}}  // namespace geo::letters3d
