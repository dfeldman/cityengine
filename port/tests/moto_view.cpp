// moto_view: the motorcycle and the cruiser as a picture (no game): c++ -std=c++17 -O2 -Ibase -Igeo tests/moto_view.cpp -o build/moto_view && build/moto_view out.ppm
#include <cstdio>
#include "moto.hpp"
using namespace geo;
int main(int argc, char** argv) {
  const twowheel::Fit f[2] = {{-.0324, {.0024, .4716, -.2824}, {.1486, .6462, .0519}, {.1863, .0341, -.1307}}, {-.0349, {.0029, .5492, -.3255}, {.1645, .8441, .0111}, {.1892, .062, .0723}}};
  const int W = 700, H = 460; std::vector<unsigned char> im((size_t)W * 2 * H * 2 * 3, 205); std::vector<float> z((size_t)W * 2 * H * 2, 1e9f);
  const float col[10][3] = {{.07f, .07f, .07f}, {.16f, .1f, .07f}, {.5f, .5f, .52f}, {.82f, .83f, .86f}, {.6f, .08f, .08f}, {1, .97f, .8f}, {.8f, .05f, .05f}, {1, .55f, .1f}, {.12f, .12f, .13f}, {.9f, .9f, .9f}};
  for (int k = 0; k < 2; k++) for (int view = 0; view < 2; view++) {
    const int kind = k ? twowheel::CRUISER_K : twowheel::MOTO_K; const auto m = moto::build(kind, twowheel::mountFor((twowheel::Kind)kind, &f[k]), 2); if (!view) std::printf("%s %zu triangles, far %zu\n", k ? "cruiser" : "motorcycle", m.i.size() / 3, moto::build(kind, twowheel::mountFor((twowheel::Kind)kind, &f[k]), 1).i.size() / 3);
    const double yaw = view ? .75 : -M_PI / 2 , pit = view ? .22 : .04; const auto cam = [&](const float* p) { double x = p[0], y = p[1] - .55, q = p[2] + .15; const double X = x * std::cos(yaw) - q * std::sin(yaw), Z = x * std::sin(yaw) + q * std::cos(yaw); return moto::P3{X, y * std::cos(pit) - Z * std::sin(pit), -(Z * std::cos(pit) + y * std::sin(pit))}; };
    for (size_t t = 0; t + 2 < m.i.size(); t += 3) { moto::P3 c[3], n[3]; for (int j = 0; j < 3; j++) { const auto& v = m.v[m.i[t + (size_t)j]]; c[j] = cam(v.p); float q[3] = {v.n[0], v.n[1] + .55f, v.n[2] - .15f}; n[j] = cam(q); c[j].x = c[j].x * 300 + W / 2; c[j].y = H / 2 - c[j].y * 300; }
      const double A = (c[1].x - c[0].x) * (c[2].y - c[0].y) - (c[1].y - c[0].y) * (c[2].x - c[0].x); if (std::fabs(A) < 1e-9) continue; const auto& mat = col[m.v[m.i[t]].mat];
      for (int y = std::max(0, (int)std::min({c[0].y, c[1].y, c[2].y})); y <= std::min(H - 1, (int)std::max({c[0].y, c[1].y, c[2].y}) + 1); y++) for (int x = std::max(0, (int)std::min({c[0].x, c[1].x, c[2].x})); x <= std::min(W - 1, (int)std::max({c[0].x, c[1].x, c[2].x}) + 1); x++) {
        const double u = ((c[1].x - x) * (c[2].y - y) - (c[1].y - y) * (c[2].x - x)) / A, v = ((c[2].x - x) * (c[0].y - y) - (c[2].y - y) * (c[0].x - x)) / A, w = 1 - u - v; if (u < -.001 || v < -.001 || w < -.001) continue;
        const float d = (float)(c[0].z * u + c[1].z * v + c[2].z * w); const size_t o = (size_t)((y + view * H) * W * 2 + x + k * W); if (d >= z[o]) continue; z[o] = d; moto::P3 nn = moto::unit(n[0] * u + n[1] * v + n[2] * w); if (nn.z > 0) nn = nn * -1; const double l = .35 + .65 * std::max(0.0, moto::dot(nn, moto::unit({.4, .8, -.5}))) + .5 * std::pow(std::max(0.0, moto::dot(nn, moto::unit({.2, .5, -.85}))), 30);
        for (int q = 0; q < 3; q++) im[o * 3 + (size_t)q] = (unsigned char)std::min(255.0, 255 * std::pow(mat[q] * l, .8)); } }
  }
  FILE* o = std::fopen(argc > 1 ? argv[1] : "moto.ppm", "wb"); std::fprintf(o, "P6 %d %d 255\n", W * 2, H * 2); std::fwrite(im.data(), 1, im.size(), o); std::fclose(o);
}
