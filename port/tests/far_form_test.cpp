// far_form_test.cpp: the thin bodies of geo/far_form.hpp from the real cars and people: triangles, the error, how much of the outline is another; a sheet of pictures (.ppm). args: assets dir, out.ppm, triangles a car, a person
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <zlib.h>
#include "../geo/cast.hpp"
#include "../geo/far_form.hpp"
struct M { std::vector<float> p, n, k; std::vector<uint32_t> i; };
struct Img { int w, h; std::vector<uint8_t> c; Img(int W, int H) : w(W), h(H), c((size_t)W * H * 3, 200) {} };
// from the side turned by yaw; s px a metre; returns the covered pixels
static std::vector<char> draw(const M& m, double yaw, double s, int W, int H, Img* im, int ox, int oy) {
  std::vector<float> z((size_t)W * H, -1e9f); std::vector<char> on((size_t)W * H, 0); const double c = std::cos(yaw), q = std::sin(yaw);
  for (size_t t = 0; t < m.i.size(); t += 3) { double X[3], Y[3], Z[3], nx = 0; const uint32_t a = m.i[t]; for (int j = 0; j < 3; j++) { const float* p = &m.p[m.i[t + j] * 3]; X[j] = W / 2. + (p[0] * c + p[2] * q) * s; Y[j] = H - 3 - p[1] * s; Z[j] = -p[0] * q + p[2] * c; }
    const double A = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]); if (std::fabs(A) < 1e-9) continue; { const float* n = &m.n[a * 3]; nx = std::fabs(-n[0] * q + n[2] * c) * .5 + .3 * std::max(0.f, n[1]) + .35; }
    for (int y = std::max(0, (int)std::floor(std::min({Y[0], Y[1], Y[2]}))); y <= std::min(H - 1, (int)std::max({Y[0], Y[1], Y[2]})); y++) for (int x = std::max(0, (int)std::floor(std::min({X[0], X[1], X[2]}))); x <= std::min(W - 1, (int)std::max({X[0], X[1], X[2]})); x++) {
      const double u = ((X[1] - x - .5) * (Y[2] - y - .5) - (X[2] - x - .5) * (Y[1] - y - .5)) / A, v = ((X[2] - x - .5) * (Y[0] - y - .5) - (X[0] - x - .5) * (Y[2] - y - .5)) / A, w = 1 - u - v; if (u < 0 || v < 0 || w < 0) continue; const float d = (float)(u * Z[0] + v * Z[1] + w * Z[2]); const size_t o = (size_t)y * W + x; if (d < z[o]) continue; z[o] = d; on[o] = 1;
      if (im) for (int j = 0; j < 3; j++) im->c[((size_t)(oy + y) * im->w + ox + x) * 3 + j] = (uint8_t)std::min(255., 255 * nx * m.k[a * 3 + j]); } }
  return on;
}
static M cut(const M& m, const std::vector<float>& kind, size_t kinds, float km, float nm, size_t want, float& e) { const auto o = geo::farform::thin(m.p.data(), m.n.data(), kind.data(), kinds, km, nm, m.p.size() / 3, m.i, want); M r; for (uint32_t v : o.keep) for (int j = 0; j < 3; j++) { r.p.push_back(m.p[v * 3 + j]); r.n.push_back(m.n[v * 3 + j]); r.k.push_back(m.k[v * 3 + j]); } r.i = o.index; e = o.error; return r; }
static double other(const M& a, const M& b, double s, int W, int H) { double worst = 0; for (double y : {0., .8, 1.57}) { auto p = draw(a, y, s, W, H, nullptr, 0, 0), q = draw(b, y, s, W, H, nullptr, 0, 0); int d = 0, n = 0; for (size_t i = 0; i < p.size(); i++) d += p[i] != q[i], n += p[i]; worst = std::max(worst, (double)d / n); } return worst; }
int main(int c, char** v) {
  const std::string dir = v[1]; const size_t wc = std::atoi(v[3]), wp = std::atoi(v[4]); Img im(1200, 900); auto rd = [](const std::string& f) { std::ifstream i(f, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); };
  std::string z = rd(dir + "/cars/cars.bin"); uint32_t raw; std::memcpy(&raw, z.data(), 4); std::string b(raw, 0); uLongf n = raw; uncompress((Bytef*)&b[0], &n, (const Bytef*)z.data() + 4, z.size() - 4); size_t at = 4;
  for (int k = 0; k < 20; k++) { at += 20; M l[3]; std::vector<float> kd, ax; std::vector<char> gl, wh; for (int j = 0; j < 3; j++) { uint32_t h[2]; std::memcpy(h, &b[at], 8); at += 8; kd.clear(); ax.clear(); gl.clear(); wh.clear(); for (uint32_t i = 0; i < h[0]; i++, at += 36) { float p[3]; std::memcpy(p, &b[at], 12); int8_t q[3]; std::memcpy(q, &b[at + 20], 3); const uint8_t* C = (const uint8_t*)&b[at + 24]; for (float x : p) l[j].p.push_back(x); for (int8_t x : q) l[j].n.push_back(x / 127.f); const bool g = C[0] < 20, w = C[2]; const float pt[3] = {.75f, .2f, .15f}; for (float x : pt) l[j].k.push_back(w ? .12f : g ? .22f : x); gl.push_back(g); wh.push_back(w); float A[2]; std::memcpy(A, &b[at + 28], 8); ax.push_back(A[0]); ax.push_back(A[1]); } l[j].i.resize(h[1]); std::memcpy(l[j].i.data(), &b[at], h[1] * 4); at += h[1] * 4; }
    const auto q = geo::farform::car(l[2].p.data(), l[2].n.data(), gl, wh, ax.data(), l[2].p.size() / 3, l[2].i, wc); const float e = q.error; M f; f.p = q.p; f.n = q.n; f.i = q.index; for (uint32_t v : q.keep) for (int j = 0; j < 3; j++) f.k.push_back(l[2].k[v * 3 + j]); std::printf("car %2d: %5zu %5zu -> %4zu triangles, %4zu corners, error %.3f m, other outline at 17 px/m %.1f %% (middle against simplest %.1f %%)\n", k, l[1].i.size() / 3, l[2].i.size() / 3, f.i.size() / 3, f.p.size() / 3, e, 100 * other(l[1], f, 17, 200, 90), 100 * other(l[1], l[2], 17, 200, 90));
    if (k < 10 && k != 1 && k != 4 && k != 7 && k != 3) { static int r = 0; draw(l[1], 1.57, 50, 300, 110, &im, 0, r * 110); draw(f, 1.57, 50, 300, 110, &im, 300, r * 110); draw(f, .8, 50, 260, 110, &im, 600, r * 110); draw(l[1], .8, 50, 260, 110, &im, 880, r * 110); r++; } }
  geo::cast::Cast C; if (!C.load(rd(dir + "/people/cast.bin"))) { std::puts("no cast"); return 1; } size_t t2 = 0, t3 = 0; double wo = 0; int r = 0;
  for (size_t k = 0; k < C.people.size(); k++) { M l[3]; std::vector<float> kd; for (int j = 0; j < 3; j++) { kd.clear(); for (auto& q : C.people[k].lod[j].v) { const int m = q.mat; for (int i = 0; i < 3; i++) { l[j].p.push_back(q.p[i]); l[j].n.push_back(q.n[i] / 127.f); l[j].k.push_back(.25f + .7f * std::fabs(std::sin(m * 2.1f + i * 1.3f))); } for (int i = 0; i < 4; i++) kd.push_back(((m * 7) >> i & 1) ? 1.f : 0.f); } l[j].i = C.people[k].lod[j].i; }
    float e; M f = cut(l[2], kd, 4, .15f, .05f, wp, e); t2 += l[2].i.size() / 3; t3 += f.i.size() / 3; const double o = 100 * other(l[1], f, 26, 60, 60); wo = std::max(wo, o); if (k % 8 == 0) std::printf("person %zu %s: %zu %zu -> %zu, error %.3f, other outline %.1f %%\n", k, C.people[k].name.c_str(), l[1].i.size() / 3, l[2].i.size() / 3, f.i.size() / 3, e, o);
    if (k % 6 == 0 && r < 7) { draw(l[1], 0, 110, 80, 215, &im, r * 170, 670); draw(f, 0, 110, 80, 215, &im, r * 170 + 82, 670); r++; } }
  std::printf("%zu people: simplest %zu, thin %zu triangles each; worst outline %.1f %%\n", C.people.size(), t2 / C.people.size(), t3 / C.people.size(), wo);
  std::ofstream o(v[2], std::ios::binary); o << "P6 " << im.w << " " << im.h << " 255\n"; o.write((char*)im.c.data(), (long)im.c.size());
}
