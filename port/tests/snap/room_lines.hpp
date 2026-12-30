// snap/room_lines.hpp — what the whole game draws in a box: every part of the tiles and landmarks, placed ones by their models. For "who stands here?".
#pragma once
#include <cstdio>
#include <cmath>
#include <map>
#include <string>

namespace snap {

/** the box: from x, z on `len` metres along (dx, dz), `half` to each side, y0 .. y1 */
struct InRoom {
  double x, z, dx, dz, len, half, y0, y1;
  struct Seen { long n = 0; double a0 = 1e9, a1 = -1e9, o0 = 1e9, o1 = -1e9, h0 = 1e9, h1 = -1e9; };
  std::map<std::string, Seen> seen;

  bool point(Seen& s, double px, double py, double pz) const {
    const double a = (px - x) * dx + (pz - z) * dz, o = -(px - x) * dz + (pz - z) * dx;
    if (a < 0 || a > len || std::fabs(o) > half || py < y0 || py > y1) return false;
    s.a0 = std::fmin(s.a0, a); s.a1 = std::fmax(s.a1, a); s.o0 = std::fmin(s.o0, o); s.o1 = std::fmax(s.o1, o); s.h0 = std::fmin(s.h0, py); s.h1 = std::fmax(s.h1, py);
    return true;
  }
  /** a triangle, looked at every 0.3 m */
  void tri(const std::string& what, const double (&v)[3][3]) {
    const double r = len + half, cx = x + dx * len / 2, cz = z + dz * len / 2;
    if (std::fmin(v[0][0], std::fmin(v[1][0], v[2][0])) > cx + r || std::fmax(v[0][0], std::fmax(v[1][0], v[2][0])) < cx - r || std::fmin(v[0][2], std::fmin(v[1][2], v[2][2])) > cz + r || std::fmax(v[0][2], std::fmax(v[1][2], v[2][2])) < cz - r) return;
    double most = 0;
    for (int q = 0; q < 3; q++) most = std::fmax(most, std::hypot(v[q][0] - v[(q + 1) % 3][0], v[q][1] - v[(q + 1) % 3][1], v[q][2] - v[(q + 1) % 3][2]));
    const int n = std::min(200, 1 + (int)(most / 0.3)); bool hit = false; Seen s;
    for (int a = 0; a <= n; a++) for (int b = 0; a + b <= n; b++) { const double u = (double)a / n, w = (double)b / n; double p[3]; for (int e = 0; e < 3; e++) p[e] = v[0][e] * (1 - u - w) + v[1][e] * u + v[2][e] * w; hit |= point(s, p[0], p[1], p[2]); }
    if (!hit) return;
    Seen& q = seen[what]; q.n++; q.a0 = std::fmin(q.a0, s.a0); q.a1 = std::fmax(q.a1, s.a1); q.o0 = std::fmin(q.o0, s.o0); q.o1 = std::fmax(q.o1, s.o1); q.h0 = std::fmin(q.h0, s.h0); q.h1 = std::fmax(q.h1, s.h1);
  }
  void mesh(const std::string& name, const gp::PackedMesh& d, const float* m) {
    const float* P = (const float*)d.P.ptr();
    for (int64_t i = 0; i + 2 < d.I.size(); i += 3) {
      double v[3][3];
      for (int k = 0; k < 3; k++) { const float* p = P + (size_t)d.I.ptr()[i + k] * 3; for (int e = 0; e < 3; e++) v[k][e] = m ? m[e * 4] * p[0] + m[e * 4 + 1] * p[1] + m[e * 4 + 2] * p[2] + m[e * 4 + 3] : p[e]; }
      tri(name, v);
    }
  }
  void part(const std::string& kind, const gp::Part& p) {
    const std::string name = kind + p.name + "|" + p.mat;
    if (!p.mm.is_valid()) { mesh(name, p.d, nullptr); return; }
    const int stride = p.mm->stride();
    for (int i = 0; i < p.mm->count; i++) { const float* m = p.mm->buf.ptr() + (size_t)i * stride; if (std::hypot(m[3] - x, m[11] - z) < len + half + 60) mesh(name + "|placed", p.d, m); }
  }
  void tile(const TileOut& o) {
    for (const gp::Part& p : o.extra.parts) part("", p);
    for (const MeshData& d : o.meshes) {
      const float* P = (const float*)d.P.ptr();
      for (int64_t i = 0; i + 2 < d.I.size(); i += 3) { double v[3][3]; for (int k = 0; k < 3; k++) for (int e = 0; e < 3; e++) v[k][e] = P[(size_t)d.I.ptr()[i + k] * 3 + e]; tri("house:" + d.style, v); }
    }
  }
  void print() const {
    for (const auto& [k, q] : seen) if (q.n) std::printf("  %-60s %6ld  along %.1f .. %.1f, across %.1f .. %.1f, up %.2f .. %.2f\n", k.c_str(), q.n, q.a0, q.a1, q.o0, q.o1, q.h0, q.h1);
  }
};

}  // namespace snap
