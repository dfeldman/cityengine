// furniture_view: the pieces of furniture_fine.hpp as a picture, near above and far below (no game): c++ -std=c++17 -O2 -Ibase -Igeo tests/furniture_view.cpp -o build/furniture_view && build/furniture_view out.ppm [first last]
#include <cstdio>
#include <cstdlib>
#include "furniture_fine.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const int a = argc > 2 ? std::atoi(argv[2]) : 0, b = argc > 3 ? std::atoi(argv[3]) : fine::KINDS - 1, cols = std::min(6, b - a + 1), rows = (b - a) / cols + 1, W = 260, H = 260, S = 2, w = cols * W * S, h = rows * 2 * H * S;
  std::vector<unsigned char> im((size_t)w * h * 3, 200); std::vector<float> z((size_t)w * h, 1e9f); bool ok = true; const double yaw = argc > 4 ? std::atof(argv[4]) : .65, pit = .28;
  for (int k = a; k <= b; k++) { for (int f = 0; f < 2; f++) {
    const auto m = fine::build(k, !f); const size_t n = m.i.size() / 3; const bool chair = k <= fine::RECLINER || (k >= fine::BISTRO_CHAIR && k <= fine::METAL_CHAIR); if (f ? n > 300 : n > (chair ? 3000u : 6000u)) ok = false; std::printf("%s%s %zu%s", f ? " far" : fine::nameOf(k), f ? "" : ":", n, f ? "\n" : "");
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f}; for (auto& q : m.v) for (int j = 0; j < 3; j++) { if (!(std::fabs(q.p[j]) < 20) || !(std::fabs(q.n[j]) < 1.01f)) ok = false, std::printf(" BAD"); lo[j] = std::min(lo[j], q.p[j]); hi[j] = std::max(hi[j], q.p[j]); } if (!f) std::printf(" [%.2f %.2f, %.2f %.2f, %.2f %.2f]", lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]);
    const double size = std::max({(double)hi[1] - lo[1], (hi[0] - lo[0]) * .8 + (hi[2] - lo[2]) * .5}), sc = W * S * .82 / size; const int ox = ((k - a) % cols) * W * S, oy = (((k - a) / cols) * 2 + f) * H * S;
    const auto cam = [&](double x, double y, double q) { x -= (lo[0] + hi[0]) / 2; y -= (lo[1] + hi[1]) / 2; q -= (lo[2] + hi[2]) / 2; const double X = x * std::cos(yaw) - q * std::sin(yaw), Z = -(x * std::sin(yaw) + q * std::cos(yaw)); return moto::P3{X, y * std::cos(pit) + Z * std::sin(pit), Z * std::cos(pit) - y * std::sin(pit)}; };
    for (size_t t = 0; t + 2 < m.i.size(); t += 3) { moto::P3 c[3], nn[3]; for (int j = 0; j < 3; j++) { const auto& q = m.v[m.i[t + (size_t)j]]; c[j] = cam(q.p[0], q.p[1], q.p[2]); c[j].x = c[j].x * sc + W * S / 2; c[j].y = H * S / 2 - c[j].y * sc; nn[j] = {q.n[0], q.n[1], q.n[2]}; }
      const double A = (c[1].x - c[0].x) * (c[2].y - c[0].y) - (c[1].y - c[0].y) * (c[2].x - c[0].x); if (std::fabs(A) < 1e-9) continue; const auto& lk = m.looks[m.v[m.i[t]].mat]; float col[3] = {lk.r, lk.g, lk.b}; if (lk.surface == fine::TINT || lk.surface == fine::TINT_IRON) { col[0] = .14f; col[1] = .36f; col[2] = .24f; } if (lk.surface == fine::TINT2) { col[0] = .8f; col[1] = .75f; col[2] = .5f; } if (lk.surface == fine::CANE) { col[0] = .6f; col[1] = .4f; col[2] = .2f; }
      for (int y = std::max(0, (int)std::min({c[0].y, c[1].y, c[2].y})); y <= std::min(H * S - 1, (int)std::max({c[0].y, c[1].y, c[2].y}) + 1); y++) for (int x = std::max(0, (int)std::min({c[0].x, c[1].x, c[2].x})); x <= std::min(W * S - 1, (int)std::max({c[0].x, c[1].x, c[2].x}) + 1); x++) {
        if (lk.surface == fine::CLEAR && ((x | y) & 1)) continue; const double u = ((c[1].x - x) * (c[2].y - y) - (c[1].y - y) * (c[2].x - x)) / A, v = ((c[2].x - x) * (c[0].y - y) - (c[2].y - y) * (c[0].x - x)) / A, q = 1 - u - v; if (u < -.001 || v < -.001 || q < -.001) continue;
        const float d = (float)(c[0].z * u + c[1].z * v + c[2].z * q); const size_t o = (size_t)(y + oy) * w + x + ox; if (d >= z[o]) continue; z[o] = d; moto::P3 N = moto::unit(nn[0] * u + nn[1] * v + nn[2] * q); const moto::P3 vz = cam(lo[0] / 2. + hi[0] / 2. + N.x, lo[1] / 2. + hi[1] / 2. + N.y, lo[2] / 2. + hi[2] / 2. + N.z); if (vz.z > 0) N = N * -1; const double l = .28 + .22 * std::max(0., N.y) + .6 * std::max(0., N.x * .5 + N.y * .6 + N.z * .62);
        for (int j = 0; j < 3; j++) im[o * 3 + (size_t)j] = (unsigned char)std::min(255., 255 * std::pow(col[j] * l * 1.25 + .01, .75)); } }
  } }
  FILE* o = std::fopen(argc > 1 ? argv[1] : "furniture.ppm", "wb"); std::fprintf(o, "P6 %d %d 255\n", w, h); std::fwrite(im.data(), 1, im.size(), o); std::fclose(o); std::printf(ok ? "all within their limits\n" : "SOMETHING IS OVER ITS LIMIT\n"); return ok ? 0 : 1;
}
