// scooters_view: the motor scooters and the kick scooter as a picture (no game): c++ -std=c++17 -O2 -Ibase -Igeo tests/scooters_view.cpp -o build/scooters_view && build/scooters_view out.ppm [1: dots where the rider sits, holds and stands] [fine]
#include <cstdio>
#include <cstdlib>
#include "scooters.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const twowheel::Fit f[2] = {{-.0271, {.005, .8312, -.0904}, {.1649, 1.0619, .3561}, {.1095, .0444, -.1026}}, {-.0349, {.0029, .5492, -.3255}, {.1645, .8441, .0111}, {.1892, .062, .0723}}};   // cast_riders.cpp fit(0), fit(1)
  const int W = 560, H = 470; std::vector<unsigned char> im((size_t)W * 3 * H * 2 * 3, 205); std::vector<float> z((size_t)W * 3 * H * 2, 1e9f); const bool dots = argc > 2 && atoi(argv[2]); const int fine = argc > 3 ? atoi(argv[3]) : 2; bool ok = true;
  static float col[32][3] = {{.07f, .07f, .07f}, {.16f, .1f, .07f}, {.5f, .5f, .52f}, {.82f, .83f, .86f}, {.36f, .62f, .52f}, {1, .97f, .8f}, {.8f, .05f, .05f}, {1, .55f, .1f}, {.12f, .12f, .13f}, {.9f, .9f, .9f}}; const float more[3][3] = {{.55f, .36f, .2f}, {.75f, .85f, .9f}, {.17f, .17f, .18f}}; for (int k = 0; k < 3; k++) for (int q = 0; q < 3; q++) col[23 + k][q] = more[k][q]; col[31][0] = 1; col[31][2] = 1;
  for (int kind = 0; kind < 2; kind++) for (int look = 0; look < (kind ? scooters::LOOKS : 1); look++) { const auto mt = twowheel::mountFor((twowheel::Kind)kind, &f[kind]); const size_t a = scooters::build(kind, mt, 2, look).i.size() / 3, b = scooters::build(kind, mt, 1, look).i.size() / 3; const bool in = a <= (kind ? 25000 : 12500) && b <= (kind ? 6000 : 3000); ok = ok && in; std::printf("%s %d: %zu triangles, far %zu%s\n", kind ? "scooter" : "kick", look, a, b, in ? "" : "  TOO MANY"); }
  const int cells[6][3] = {{1, scooters::CLASSIC, 0}, {1, scooters::MODERN, 0}, {0, 0, 0}, {1, scooters::CLASSIC_BOX, 1}, {1, scooters::MODERN_SCREEN, 1}, {0, 0, 2}};
  for (int e = 0; e < 6; e++) {
    const int kind = cells[e][0], view = cells[e][2]; const auto mt = twowheel::mountFor((twowheel::Kind)kind, &f[kind]); auto m = scooters::build(kind, mt, fine, cells[e][1]);
    if (dots) for (double s : {-1.0, 1.0}) { m.ball({s * mt.grip.x, mt.grip.y, mt.grip.z}, .03, (moto::Mat)31); if (kind) { const twowheel::VespaC v; m.ball({s * .095, v.floor, (v.seatZ + .25 + mt.grip.z + v.shieldAhead - .12) / 2 + .02}, .025, (moto::Mat)31); m.ball({s * .13, v.seat, v.seatZ}, .02, (moto::Mat)31); } else m.ball({0, .13, s > 0 ? .07 : -.17}, .02, (moto::Mat)31); }
    const double yaw = view == 1 ? .75 : view == 2 ? .75 : -M_PI / 2, pit = view ? .22 : .04, sc = 290; const auto cam = [&](const float* p) { double x = p[0], y = p[1] - .68, q = p[2] + (kind ? .08 : 0); const double X = x * std::cos(yaw) - q * std::sin(yaw), Z = x * std::sin(yaw) + q * std::cos(yaw); return moto::P3{X, y * std::cos(pit) - Z * std::sin(pit), -(Z * std::cos(pit) + y * std::sin(pit))}; };
    for (size_t t = 0; t + 2 < m.i.size(); t += 3) { moto::P3 c[3], n[3]; const int mat = m.v[m.i[t]].mat; for (int j = 0; j < 3; j++) { const auto& v = m.v[m.i[t + (size_t)j]]; c[j] = cam(v.p); float q[3] = {v.n[0], v.n[1] + .68f, v.n[2] - (kind ? .08f : 0)}; n[j] = cam(q); c[j].x = c[j].x * sc + W / 2; c[j].y = H / 2 - c[j].y * sc; }
      const double A = (c[1].x - c[0].x) * (c[2].y - c[0].y) - (c[1].y - c[0].y) * (c[2].x - c[0].x); if (std::fabs(A) < 1e-9) continue;
      for (int y = std::max(0, (int)std::min({c[0].y, c[1].y, c[2].y})); y <= std::min(H - 1, (int)std::max({c[0].y, c[1].y, c[2].y}) + 1); y++) for (int x = std::max(0, (int)std::min({c[0].x, c[1].x, c[2].x})); x <= std::min(W - 1, (int)std::max({c[0].x, c[1].x, c[2].x}) + 1); x++) {
        if (mat == 24 && ((x & 1) || (y & 1))) continue;   // (as the shader draws a clear screen)
        const double u = ((c[1].x - x) * (c[2].y - y) - (c[1].y - y) * (c[2].x - x)) / A, v = ((c[2].x - x) * (c[0].y - y) - (c[2].y - y) * (c[0].x - x)) / A, w = 1 - u - v; if (u < -.001 || v < -.001 || w < -.001) continue;
        const float d = (float)(c[0].z * u + c[1].z * v + c[2].z * w) - (mat == 31 ? 5 : 0); const size_t o = (size_t)((y + e / 3 * H) * W * 3 + x + e % 3 * W); if (d >= z[o]) continue; z[o] = d; moto::P3 nn = moto::unit(n[0] * u + n[1] * v + n[2] * w); if (nn.z > 0) nn = nn * -1; const double l = .35 + .65 * std::max(0.0, moto::dot(nn, moto::unit({.4, .8, -.5}))) + .5 * std::pow(std::max(0.0, moto::dot(nn, moto::unit({.2, .5, -.85}))), 30);
        for (int q = 0; q < 3; q++) im[o * 3 + (size_t)q] = (unsigned char)std::min(255.0, 255 * std::pow(col[mat][q] * l, .8)); } }
  }
  FILE* o = std::fopen(argc > 1 ? argv[1] : "scooters.ppm", "wb"); std::fprintf(o, "P6 %d %d 255\n", W * 3, H * 2); std::fwrite(im.data(), 1, im.size(), o); std::fclose(o); return ok ? 0 : 1;
}
