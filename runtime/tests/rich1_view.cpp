// rich1_view: the Hôtel de Ville and the Sacré-Cœur, plain and rich, as pictures (no game): sun with shadow, sky light darkened in corners, back faces left out as the game does.
// c++ -std=c++17 -O2 -w -Ibase -Igeo tests/rich1_view.cpp -o build/rich1_view && build/rich1_view OUT.ppm W H "who,x,y,z,yaw,pitch,fov" ...   who: h s p c o f a (load()'s table; capital: the rich one); x y z the eye in the model's frame; yaw 0 looks to +z, + to the right (+x); degrees
#include <cstdio>
#include "lm_level.hpp"
#include <cstring>
#include <thread>
#include "landmarks/paris_rich_1.hpp"
#include "landmarks/finish.hpp"
#include "landmarks/paris_pantheon.hpp"
#include "landmarks/sf_city_hall.hpp"
#include "landmarks/sf_rich_2.hpp"
#include "landmarks/paris_conciergerie.hpp"
#include "landmarks/sf_ferry_building.hpp"
#include "landmarks/sf_palace_of_fine_arts.hpp"
using namespace geo;
struct T3 { float p[3][3], n[3][3], c[3]; };
struct Shot { char who; double x, y, z, yaw, pit, fov; };
static std::vector<T3> tris[128]; static size_t total[128];
static void load(char w) {
  if (!tris[(int)w].empty()) return; MeshBuilder m; Fit f;
  struct Row { char who; const char* proc; double hx, hz, h; void (*plain)(MeshBuilder&, const Fit&); void (*rich)(MeshBuilder&, const Fit&); };
  static const Row R[] = {{'h', "hotelDeVille", 71.95, 44.55, 55, hotelDeVille, rich1::hotelDeVilleRich}, {'s', "sacreCoeurFull", 25.2, 48.1, 84, sacreCoeurFull, rich1::sacreCoeurRich},
    {'p', "pantheonFull", 42.5, 56.1, 83, pantheonFull, pantheonFull}, {'c', "cityHall", 62, 43.5, 94, cityHall, sfrich1::cityHallRich}, {'o', "conciergerie", 57.5, 9, 43, [](MeshBuilder& o, const Fit&) { conciergerie(o); }, nullptr},
    {'f', "ferryBuilding", 100, 25, 75, ferryBuilding, nullptr}, {'a', "palaceOfFineArts_3301_lyon", 23, 23, 48, palaceOfFineArts_3301_lyon, sfrich1::palaceOfFineArtsRich},
    {'y', "palacePeristyle", 120, 40, 21, palacePeristyle, palacePeristyle}, {'l', "palaceHall", 140, 80, 17, palaceHall, palaceHall}};
  const Row* r = R; for (const Row& q : R) if (q.who == std::tolower(w)) r = &q; f.hx = r->hx; f.hz = r->hz; f.height = r->h;
  if (const char* g = std::getenv("GROUND")) { const double y = std::atof(g); f.groundAt = [y](double, double) { return y; }; }   // GROUND=2: the ground that much over the model's foot
  LM_LEVEL = 0; if (const char* g = std::getenv("LEVEL")) LM_LEVEL = std::atoi(g);   // LEVEL=1, 2: the coarser models (lm_level.hpp)
  (std::isupper(w) ? r->rich : r->plain)(m, f);
  finishLandmark(r->proc, m); total[(int)w] = m.indices.size() / 3; int bad = 0; for (double v : m.positions) bad += !std::isfinite(v); for (double v : m.normals) bad += !std::isfinite(v);
  std::printf("%c %zu triangles, %zu vertices, %d bad numbers, %zu clocks\n", w, total[(int)w], m.vertexCount(), bad, m.clocks.size()); if (total[(int)w] > 250000) std::printf("OVER 250000\n");
  for (size_t i = 0; i + 2 < m.indices.size(); i += 3) { T3 t; for (int k = 0; k < 3; k++) { const uint32_t v = m.indices[i + (size_t)k]; for (int a = 0; a < 3; a++) { t.p[k][a] = (float)m.positions[v * 3 + (size_t)a]; t.n[k][a] = (float)m.normals[v * 3 + (size_t)a]; t.c[a] = (float)m.colors[v * 4 + (size_t)a]; } } tris[(int)w].push_back(t); }
}
int main(int c, char** v) { tune::apply({});   // (TUNE_... in the environment, as in the game)
 
  const int W = std::atoi(v[2]), H = std::atoi(v[3]); std::vector<Shot> S; for (int i = 4; i < c; i++) { Shot s; std::sscanf(v[i], "%c,%lf,%lf,%lf,%lf,%lf,%lf", &s.who, &s.x, &s.y, &s.z, &s.yaw, &s.pit, &s.fov); S.push_back(s); load(s.who); }
  const int n = (int)S.size(), per = std::min(n, n > 4 ? 3 : 2), rows = (n + per - 1) / per; std::vector<unsigned char> im((size_t)(W * per * H * rows * 3), 0); std::vector<std::thread> th;
  for (int s = 0; s < n; s++) th.emplace_back([&, s] {
    const Shot& q = S[(size_t)s]; const auto& T = tris[(int)q.who]; const bool hv = q.who == 'h' || q.who == 'H'; const float yw = (float)(q.yaw * M_PI / 180), pt = (float)(q.pit * M_PI / 180), F = (float)(H / 2 / std::tan(q.fov * M_PI / 360));
    // the sun's own depth picture
    float L[3] = {hv ? -.62f : -.45f, .62f, hv ? -.52f : -.66f}; { const float l = std::sqrt(L[0] * L[0] + L[1] * L[1] + L[2] * L[2]); for (float& a : L) a /= l; } float U[3] = {L[2], 0, -L[0]}; { const float l = std::hypot(U[0], U[2]); U[0] /= l; U[2] /= l; } const float V[3] = {L[1] * U[2], L[2] * U[0] - L[0] * U[2], -L[1] * U[0]};
    const int Z = 3000; const float k = Z / 190.f; std::vector<float> sh((size_t)Z * Z, -1e9f); auto sun = [&](const float* p, float* o) { o[0] = (p[0] * U[0] + p[2] * U[2]) * k + Z / 2; o[1] = (p[0] * V[0] + (p[1] - 30) * V[1] + p[2] * V[2]) * k + Z / 2; o[2] = p[0] * L[0] + p[1] * L[1] + p[2] * L[2]; };
    auto ras = [](const float a[3][3], int w, int h, auto&& fn) { const float A = (a[1][0] - a[0][0]) * (a[2][1] - a[0][1]) - (a[1][1] - a[0][1]) * (a[2][0] - a[0][0]); if (std::fabs(A) < 1e-9f) return; const int x0 = std::max(0, (int)std::floor(std::min({a[0][0], a[1][0], a[2][0]}))), x1 = std::min(w - 1, (int)std::ceil(std::max({a[0][0], a[1][0], a[2][0]}))), y0 = std::max(0, (int)std::floor(std::min({a[0][1], a[1][1], a[2][1]}))), y1 = std::min(h - 1, (int)std::ceil(std::max({a[0][1], a[1][1], a[2][1]})));
      for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { const float px = x + .5f, py = y + .5f, u = ((a[1][0] - px) * (a[2][1] - py) - (a[1][1] - py) * (a[2][0] - px)) / A, w_ = ((a[2][0] - px) * (a[0][1] - py) - (a[2][1] - py) * (a[0][0] - px)) / A, z = 1 - u - w_; if (u < 0 || w_ < 0 || z < 0) continue; fn(x, y, u, w_, z); } };
    for (const T3& t : T) { float a[3][3]; for (int i = 0; i < 3; i++) sun(t.p[i], a[i]); ras(a, Z, Z, [&](int x, int y, float u, float w, float z) { float& d = sh[(size_t)(y * Z + x)]; d = std::max(d, a[0][2] * u + a[1][2] * w + a[2][2] * z); }); }
    const int X = 2, w = W * X, h = H * X; std::vector<float> zb((size_t)w * h, 1e9f); std::vector<float> col((size_t)w * h * 3); const float f = F * X;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int a = 0; a < 3; a++) col[(size_t)((y * w + x) * 3 + a)] = a == 2 ? .75f : a == 1 ? .55f : .36f;
    for (const T3& t : T) {
      float g[3] = {(t.p[1][1] - t.p[0][1]) * (t.p[2][2] - t.p[0][2]) - (t.p[1][2] - t.p[0][2]) * (t.p[2][1] - t.p[0][1]), (t.p[1][2] - t.p[0][2]) * (t.p[2][0] - t.p[0][0]) - (t.p[1][0] - t.p[0][0]) * (t.p[2][2] - t.p[0][2]), (t.p[1][0] - t.p[0][0]) * (t.p[2][1] - t.p[0][1]) - (t.p[1][1] - t.p[0][1]) * (t.p[2][0] - t.p[0][0])};
      if (-(g[0] * ((float)q.x - t.p[0][0]) + g[1] * ((float)q.y - t.p[0][1]) + g[2] * ((float)q.z - t.p[0][2])) <= 0) continue;   // drawn where the cross product points away (mesh_builder.hpp quad)
      float a[3][3]; bool ok = true; for (int i = 0; i < 3; i++) { const float x = t.p[i][0] - (float)q.x, y = t.p[i][1] - (float)q.y, z = t.p[i][2] - (float)q.z, X1 = x * std::cos(yw) - z * std::sin(yw), Z1 = x * std::sin(yw) + z * std::cos(yw), Y2 = y * std::cos(pt) - Z1 * std::sin(pt), Z2 = Z1 * std::cos(pt) + y * std::sin(pt); if (Z2 < .3f) { ok = false; break; } a[i][0] = w / 2 + X1 / Z2 * f; a[i][1] = h / 2 - Y2 / Z2 * f; a[i][2] = 1 / Z2; } if (!ok) continue;
      ras(a, w, h, [&](int x, int y, float u, float w_, float z) { const float iz = a[0][2] * u + a[1][2] * w_ + a[2][2] * z, d = 1 / iz; const size_t o = (size_t)(y * w + x); if (d >= zb[o]) return; zb[o] = d; float p[3], nn[3]; for (int k2 = 0; k2 < 3; k2++) { p[k2] = (t.p[0][k2] * a[0][2] * u + t.p[1][k2] * a[1][2] * w_ + t.p[2][k2] * a[2][2] * z) * d; nn[k2] = t.n[0][k2] * u + t.n[1][k2] * w_ + t.n[2][k2] * z; } const float l = std::max(1e-6f, std::sqrt(nn[0] * nn[0] + nn[1] * nn[1] + nn[2] * nn[2])); for (float& e : nn) e /= l;
        float e[3], pb[3] = {p[0] + nn[0] * .1f, p[1] + nn[1] * .1f, p[2] + nn[2] * .1f}; sun(pb, e); float lit = 0; for (int j = 0; j < 4; j++) { const int sx = (int)(e[0] + (j & 1) - .5f), sy = (int)(e[1] + (j >> 1) - .5f); lit += sx < 0 || sy < 0 || sx >= Z || sy >= Z || sh[(size_t)(sy * Z + sx)] < e[2] + .08f ? .25f : 0.f; }
        const float nl = std::max(0.f, nn[0] * L[0] + nn[1] * L[1] + nn[2] * L[2]) * lit, up = .5f + .5f * nn[1]; const float sky[3] = {.20f, .24f, .31f}, sn[3] = {1.55f, 1.42f, 1.2f}, gr[3] = {.17f, .15f, .125f}; for (int j = 0; j < 3; j++) col[o * 3 + (size_t)j] = std::pow(t.c[j], 2.2f) * .87f * (sn[j] * nl + sky[j] * up + gr[j] * (1 - up)); });
    }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) for (int a = 0; a < 3; a++) { float e = 0; for (int j = 0; j < X * X; j++) e += col[(size_t)(((y * X + j / X) * w + x * X + j % X) * 3 + a)]; e /= X * X; im[(size_t)(((y + s / per * H) * W * per + x + s % per * W) * 3 + a)] = (unsigned char)std::min(255.f, 255 * std::pow(e, 1 / 2.2f)); }
  });
  for (auto& t : th) t.join(); FILE* o = std::fopen(v[1], "wb"); std::fprintf(o, "P6 %d %d 255\n", W * per, H * rows); std::fwrite(im.data(), 1, im.size(), o); std::fclose(o); for (char w = 'A'; w <= 'Z'; w++) if (total[(int)w] > 250000) return 1;
}
