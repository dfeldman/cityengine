// bake_cars rawdir outdir: vehicles unpacked by cars_unpack.py -> outdir/cars.bin (three levels of detail each) and outdir/skin.webp's pages skin_00.png … (one a layer: rgb the skin with the
// paint as a grey shade, a: over .5 = paint, under = roughness x .5). Layers 0-19 the bodies, 20-22 wheels (four a page), 23 the lamps. Comrade1280's packs, CC BY 4.0.
// clang++ -std=c++17 -O2 -I$HOME/sokol-tools/stb tools/cars/bake_cars.cpp -o build/cars/bake_cars   (then: pack.py turns the pages into webp)
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <queue>
#include <string>
#include <vector>
constexpr int NCARS = 20, NPASS = 10, S = 768, LAYERS = 24, TARGET[2] = {2600, 950}; constexpr float LONG = 4.8f, MORE = 1.6f, BEAR[2] = {.028f, .105f}, SPARE = 1.7f;   // triangles of the middle and the far body, for a car LONG metres long; a longer one gets more, at most x MORE; and up to x SPARE rather than a look off by more than BEAR metres
 constexpr int CARGLASS = 17, CARSKIN = 27, CARLAMP = 28; constexpr float SHARP = .6f;
struct V { float p[3], n[3], uv[2]; uint8_t c[4]; float ax[2]; }; using T = std::array<int, 3>; struct Mesh { std::vector<V> v; std::vector<T> t; };
static float keep(const V& v) { return v.c[2] ? .9f : v.c[0] == CARLAMP ? 1.2f : 1; }
static void cross(const float* a, const float* b, const float* c, double* n) { double u[3], w[3]; for (int k = 0; k < 3; k++) u[k] = b[k] - a[k], w[k] = c[k] - a[k]; n[0] = u[1] * w[2] - u[2] * w[1]; n[1] = u[2] * w[0] - u[0] * w[2]; n[2] = u[0] * w[1] - u[1] * w[0]; }
#include "simplify.hpp"
struct Img { int w = 0, h = 0; std::vector<uint8_t> d; bool load(const std::string& f) { int c; uint8_t* p = stbi_load(f.c_str(), &w, &h, &c, 3); if (!p) return false; d.assign(p, p + w * h * 3); stbi_image_free(p); return true; }
  void at(float u, float v, int n, float* o) const { int f = std::max(1, w / n), x0 = (int)(u * w), y0 = (int)(v * h); float s[3] = {0}; for (int y = 0; y < f; y++) for (int x = 0; x < f; x++) for (int k = 0; k < 3; k++) s[k] += d[(std::min(h - 1, y0 + y) * w + std::min(w - 1, x0 + x)) * 3 + k]; for (int k = 0; k < 3; k++) o[k] = s[k] / (f * f); } };
int main(int, char** a) {
  std::string R = a[1]; std::vector<std::vector<uint8_t>> col(LAYERS, std::vector<uint8_t>(S * S * 3, 20)), nrm(LAYERS, std::vector<uint8_t>(S * S * 3));
  auto lay = [&](int l, int x0, int y0, int n, const Img& c, const Img* r, bool paint) {            // paint: the strongest colour in the skin becomes grey shade and a mask
    float top = 1; std::vector<float> tmp(n * n * 3); std::vector<int> hist(256); for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { float* p = &tmp[(y * n + x) * 3]; c.at(x / (float)n, y / (float)n, n, p); float hi = std::max({p[0], p[1], p[2]}), lo = std::min({p[0], p[1], p[2]}); if (hi - lo > 40) hist[(int)hi]++; }
    int all = 0, run = 0; for (int h : hist) all += h; for (int k = 255; k > 0; k--) { run += hist[k]; if (run > all * .3f) { top = (float)k; break; } }
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { float *p = &tmp[(y * n + x) * 3], q[3] = {150, 0, 0}, mask = 0; if (r) { r->at(x / (float)n, y / (float)n, n, q); float g = q[1]; q[1] = q[2]; q[0] = g; } else q[0] = 60, q[1] = 0; if (paint && all > n * n / 20) { float hi = std::max({p[0], p[1], p[2]}), lo = std::min({p[0], p[1], p[2]}), sat = (hi - lo) / (hi + 1); mask = std::max(0.f, std::min(1.f, (sat - .3f) / .15f)) * std::min(1.f, hi / 25); float g = std::min(255.f, hi / top * 225); for (int k = 0; k < 3; k++) p[k] += (g - p[k]) * mask; } int o = ((y0 + y) * S + x0 + x) * 3; for (int k = 0; k < 3; k++) col[l][o + k] = (uint8_t)p[k]; nrm[l][o] = (uint8_t)q[0]; nrm[l][o + 1] = (uint8_t)q[1]; nrm[l][o + 2] = (uint8_t)(mask * 255); } };
  for (int c = 0; c < NCARS; c++) { Img i, r; std::string f = R + "/car" + std::to_string(c); if (i.load(f + "_0c.img")) { bool k = r.load(f + "_0r.img"); lay(c, 0, 0, S, i, k ? &r : nullptr, c < NPASS); } if (c < NPASS && i.load(f + "_1c.img")) { bool k = r.load(f + "_1r.img"); lay(NCARS + c / 4, c % 2 * S / 2, c / 2 % 2 * S / 2, S / 2, i, k ? &r : nullptr, false); } if ((c == 0 || c == NPASS) && i.load(f + "_3c.img")) lay(23, c ? S / 2 : 0, 0, S / 2, i, nullptr, false); }
  for (int l = 0; l < LAYERS; l++) { std::vector<uint8_t> px(S * S * 4); for (int k = 0; k < S * S; k++) { for (int e = 0; e < 3; e++) px[k * 4 + e] = col[l][k * 3 + e]; int m = nrm[l][k * 3 + 2]; px[k * 4 + 3] = (uint8_t)std::max(1, m > 127 ? 255 : nrm[l][k * 3] / 2); } char f[32]; snprintf(f, 32, "/skin_%02d.png", l); stbi_write_png((std::string(a[2]) + f).c_str(), S, S, 4, px.data(), S * 4); }
  FILE* o = fopen((std::string(a[2]) + "/cars.bin").c_str(), "wb"); uint32_t nc = NCARS; fwrite(&nc, 4, 1, o);
  for (int c = 0; c < NCARS; c++) { FILE* f = fopen((R + "/car" + std::to_string(c) + ".raw").c_str(), "rb"); uint32_t n; fread(&n, 4, 1, f); struct Raw { uint32_t k; float v[3][8]; }; std::vector<Raw> raw(n); fread(raw.data(), sizeof(Raw), n, f); fclose(f);
    { float X = 0, Z = 0; for (auto& t : raw) for (auto& v : t.v) X = std::max(X, std::fabs(v[0])), Z = std::max(Z, std::fabs(v[2])); if (X > Z) for (auto& t : raw) for (auto& v : t.v) for (int j : {0, 3}) { float x = v[j]; v[j] = v[j + 2]; v[j + 2] = -x; } }   // (one model lies across)
    // loose pieces: a round one standing on the ground is a wheel, and what sits inside it goes with it
    std::map<std::array<int, 3>, int> id; std::vector<int> up; auto find = [&](int x) { while (up[x] != x) x = up[x] = up[up[x]]; return x; }; std::vector<int> piece(n); for (uint32_t t = 0; t < n; t++) { int first = -1; for (int e = 0; e < 3; e++) { std::array<int, 3> k; for (int j = 0; j < 3; j++) k[j] = (int)std::lround(raw[t].v[e][j] * 5000); auto r = id.emplace(k, (int)up.size()); if (r.second) up.push_back(r.first->second); int g = find(r.first->second); if (first < 0) first = g; else up[g] = find(first); } piece[t] = first; }
    std::map<int, std::array<float, 6>> box; for (uint32_t t = 0; t < n; t++) { int g = find(piece[t]); auto& b = box.emplace(g, std::array<float, 6>{1e9f, 1e9f, 1e9f, -1e9f, -1e9f, -1e9f}).first->second; for (auto& v : raw[t].v) for (int j = 0; j < 3; j++) b[j] = std::min(b[j], v[j]), b[3 + j] = std::max(b[3 + j], v[j]); }
    struct Wheel { float x, y, z, r; }; std::vector<Wheel> wh; for (auto& [g, b] : box) { float hy = b[4] - b[1], hz = b[5] - b[2]; if (hy > .48f && hy < 1.25f && std::fabs(hy - hz) < .05f && b[1] < .08f && b[3] - b[0] < 2.7f) wh.push_back({(b[0] + b[3]) / 2, (b[1] + b[4]) / 2, (b[2] + b[5]) / 2, hy / 2}); }
    Mesh m; std::map<std::array<int, 9>, int> seen; float mn[3] = {9, 9, 9}, mx[3] = {-9, -9, -9}; int turned = 0;
    for (uint32_t t = 0; t < n; t++) { auto& b = box[find(piece[t])]; const Wheel* w = nullptr; for (auto& q : wh) if (std::hypot((b[1] + b[4]) / 2 - q.y, (b[2] + b[5]) / 2 - q.z) < .06f && b[4] - b[1] < 2.1f * q.r && std::fabs((b[0] + b[3]) / 2 - q.x) < .3f) w = &q; turned += w != nullptr; int kind = raw[t].k & 15; T tr; for (int e = 0; e < 3; e++) { float* v = raw[t].v[e]; V q; for (int j = 0; j < 3; j++) q.p[j] = v[j], q.n[j] = v[3 + j], mn[j] = std::min(mn[j], v[j]), mx[j] = std::max(mx[j], v[j]); q.uv[0] = v[6]; q.uv[1] = v[7]; q.c[0] = kind == 2 ? CARGLASS : kind == 3 ? CARLAMP : CARSKIN; q.c[1] = (uint8_t)c; q.c[2] = q.c[3] = 0;
        if (kind == 1) { q.c[1] = NCARS + c / 4; q.uv[0] = (c % 2 + v[6]) / 2; q.uv[1] = (c / 2 % 2 + v[7]) / 2; } if (kind == 3) { q.c[1] = 23; q.uv[0] = ((c >= NPASS) + v[6]) / 2; q.uv[1] = v[7] / 2; } q.ax[0] = w ? w->y : 0; q.ax[1] = w ? w->z : 0; q.c[2] = w ? 255 : 0; q.c[3] = w ? (uint8_t)std::min(255.f, std::fabs(w->x) * 120) : 0;
        std::array<int, 9> k = {(int)std::lround(q.p[0] * 5000), (int)std::lround(q.p[1] * 5000), (int)std::lround(q.p[2] * 5000), (int)std::lround(q.uv[0] * 4096), (int)std::lround(q.uv[1] * 4096), (int)std::lround(q.n[0] * 20), (int)std::lround(q.n[1] * 20), (int)std::lround(q.n[2] * 20), q.c[0]}; auto r = seen.emplace(k, (int)m.v.size()); if (r.second) m.v.push_back(q); tr[e] = r.first->second; } m.t.push_back(tr); }
    int wrong = 0; for (auto& t : m.t) { double g[3]; cross(m.v[t[0]].p, m.v[t[1]].p, m.v[t[2]].p, g); double d = 0; for (int j = 0; j < 3; j++) d += g[j] * (m.v[t[0]].n[j] + m.v[t[1]].n[j] + m.v[t[2]].n[j]); wrong += d < 0; }
    float nose = -9, tail = 9; for (auto& v : m.v) if (std::fabs(v.p[0]) < .3f && v.p[1] > .4f && v.p[1] < .58f) nose = std::max(nose, v.p[2]), tail = std::min(tail, v.p[2]); float ext[5] = {mn[2], mx[2], mx[0], nose, tail}; fwrite(ext, 4, 5, o); printf("car %d: %zu wheels, %d of %u triangles turn, %d face inwards, plates %.2f %.2f, levels", c, wh.size(), turned, n, wrong, nose, tail);
    const float more = std::min(MORE, std::max(1.f, (mx[2] - mn[2]) / LONG)); std::vector<float> off, vis = sight(m); size_t hid = std::count(vis.begin(), vis.end(), 0.f); auto lv = simplify(m, {(int)(TARGET[0] * more), (int)(TARGET[1] * more)}, vis, {BEAR[0], BEAR[1]}, SPARE, &off); lv.insert(lv.begin(), m); printf(" (%zu never seen, off by %.0f and %.0f mm)", hid, off[0] * 1000, off[1] * 1000);
    for (Mesh& s : lv) { printf(" %zu", s.t.size()); uint32_t h[2] = {(uint32_t)s.v.size(), (uint32_t)s.t.size() * 3}; fwrite(h, 4, 2, o); for (auto& v : s.v) { fwrite(v.p, 4, 3, o); fwrite(v.uv, 4, 2, o); int8_t k[4] = {(int8_t)std::lround(v.n[0] * 127), (int8_t)std::lround(v.n[1] * 127), (int8_t)std::lround(v.n[2] * 127), 0}; fwrite(k, 1, 4, o); fwrite(v.c, 1, 4, o); fwrite(v.ax, 4, 2, o); } fwrite(s.t.data(), 12, s.t.size(), o); } puts(""); }
  fclose(o);
}
