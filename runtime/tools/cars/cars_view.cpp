// cars_view.cpp: cars.bin (zlib-packed or raw) with its skins as a picture, as shaders/car-real.gdshaderinc colours it (paint where alpha > .5), back faces left out as the game does. No game.
// g++ -std=c++17 -O2 tools/cars/cars_view.cpp -lz -o cars_view && cars_view cars.bin skinsdir(skin_NN.rgba, 768 x 768) out.ppm W H SCALE views "17:F2A900 3:C8CCD0" [levels 012]     views: letters f r s b t (front quarter, rear quarter, side, bottom-ish low, top)
// Each body is a row a view; columns are the levels. Magenta: a back face seen where nothing lies in front of it (a hole). GREY=1: the shape alone.
#include <zlib.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <sstream>
#include <string>
#include <vector>
struct In { float p[3], uv[2]; int8_t n[4]; uint8_t c[4]; float ax[2]; }; struct Lod { std::vector<In> v; std::vector<uint32_t> i; };
static std::string slurp(const std::string& f) { std::string s; if (FILE* o = fopen(f.c_str(), "rb")) { char b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, o)) > 0) s.append(b, n); fclose(o); } return s; }
static float lin(float c) { return std::pow(c, 2.2f); }
int main(int argc, char** a) {
  if (argc < 9) return 1; std::string b = slurp(a[1]), B; uint32_t raw; memcpy(&raw, b.data(), 4); if (raw != 20) { B.resize(raw); uLongf n = raw; if (uncompress((Bytef*)&B[0], &n, (const Bytef*)b.data() + 4, b.size() - 4) != Z_OK) return 2; b.swap(B); }
  std::vector<Lod> L(60); size_t at = 4; auto get = [&](void* o, size_t n) { memcpy(o, b.data() + at, n); at += n; }; for (int c = 0; c < 20; c++) { float e[5]; get(e, 20); for (int l = 0; l < 3; l++) { uint32_t h[2]; get(h, 8); L[c * 3 + l].v.resize(h[0]); L[c * 3 + l].i.resize(h[1]); get(L[c * 3 + l].v.data(), h[0] * 36ul); get(L[c * 3 + l].i.data(), h[1] * 4ul); } }
  std::map<int, std::string> skin; auto page = [&](int l) -> const std::string& { auto r = skin.emplace(l, ""); if (r.second) { char f[32]; snprintf(f, 32, "/skin_%02d.rgba", l); r.first->second = slurp(a[2] + std::string(f)); r.first->second.resize(768 * 768 * 4); } return r.first->second; };
  const int W = atoi(a[4]), H = atoi(a[5]); const float SC = (float)atof(a[6]); std::string views = a[7], lv = argc > 9 ? a[9] : "012"; std::vector<std::pair<int, uint32_t>> cars; { std::stringstream s(a[8]); std::string t; while (s >> t) cars.push_back({atoi(t.c_str()), (uint32_t)strtoul(t.c_str() + t.find(':') + 1, 0, 16)}); }
  const bool grey = getenv("GREY") != nullptr; const int CW = W * (int)lv.size(), CH = H * (int)(cars.size() * views.size()); std::vector<uint8_t> im((size_t)CW * CH * 3, 150); std::vector<float> z((size_t)CW * CH, 1e9f);
  for (size_t c = 0; c < cars.size(); c++) for (size_t w = 0; w < views.size(); w++) for (size_t l = 0; l < lv.size(); l++) { const Lod& m = L[cars[c].first * 3 + (lv[l] - '0')]; const int X0 = (int)l * W, Y0 = (int)(c * views.size() + w) * H; float mx[3] = {0, 0, 0}; for (auto& v : L[cars[c].first * 3].v) for (int k = 0; k < 3; k++) mx[k] = std::max(mx[k], std::fabs(v.p[k]));
    const float yaw = views[w] == 'f' ? .75f : views[w] == 'r' ? 2.5f : views[w] == 's' ? 1.5708f : views[w] == 't' ? .5f : -.8f, pit = views[w] == 't' ? .9f : views[w] == 's' ? .03f : views[w] == 'b' ? .05f : .25f, sc = SC * 2.5f / mx[2] * W;   // the eye stands at yaw from the nose
    // (x runs to the right with the nose at +z: left-handed)
    float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pit), sp = std::sin(pit); float R[3] = {cy, 0, -sy}, E[3] = {sy * cp, sp, cy * cp}, U[3] = {-sy * sp, cp, -cy * sp}; auto dot = [](const float* p, const float* q) { return p[0] * q[0] + p[1] * q[1] + p[2] * q[2]; };
    float paint[3]; for (int k = 0; k < 3; k++) paint[k] = lin(((cars[c].second >> (16 - 8 * k)) & 255) / 255.f);
    for (size_t t = 0; t + 2 < m.i.size(); t += 3) { const In* v[3]; float s[3][3]; for (int j = 0; j < 3; j++) { v[j] = &m.v[m.i[t + j]]; float p[3] = {v[j]->p[0], v[j]->p[1] - mx[1] / 2, v[j]->p[2]}; s[j][0] = W / 2 - dot(p, R) * sc; s[j][1] = H / 2 - dot(p, U) * sc; s[j][2] = -dot(p, E); }
      float g[3], e1[3], e2[3]; for (int k = 0; k < 3; k++) e1[k] = v[1]->p[k] - v[0]->p[k], e2[k] = v[2]->p[k] - v[0]->p[k]; g[0] = e1[1] * e2[2] - e1[2] * e2[1]; g[1] = e1[2] * e2[0] - e1[0] * e2[2]; g[2] = e1[0] * e2[1] - e1[1] * e2[0]; const bool back = dot(g, E) < 0;
      const float A = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[1][1] - s[0][1]) * (s[2][0] - s[0][0]); if (std::fabs(A) < 1e-6f) continue; const std::string* tx = v[0]->c[0] == 17 ? nullptr : &page(v[0]->c[1]);
      float duv = std::fabs((v[1]->uv[0] - v[0]->uv[0]) * (v[2]->uv[1] - v[0]->uv[1]) - (v[1]->uv[1] - v[0]->uv[1]) * (v[2]->uv[0] - v[0]->uv[0])) * 768 * 768 / std::fabs(A); int box = std::clamp((int)std::lround(std::sqrt(duv)), 1, 6);
      int x0 = std::max(0, (int)std::min({s[0][0], s[1][0], s[2][0]})), x1 = std::min(W - 1, (int)std::max({s[0][0], s[1][0], s[2][0]}) + 1), y0 = std::max(0, (int)std::min({s[0][1], s[1][1], s[2][1]})), y1 = std::min(H - 1, (int)std::max({s[0][1], s[1][1], s[2][1]}) + 1);
      for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float u = ((s[1][0] - x) * (s[2][1] - y) - (s[1][1] - y) * (s[2][0] - x)) / A, q = ((s[2][0] - x) * (s[0][1] - y) - (s[2][1] - y) * (s[0][0] - x)) / A, r = 1 - u - q; if (u < 0 || q < 0 || r < 0) continue; float d = s[0][2] * u + s[1][2] * q + s[2][2] * r + (back ? 1000 : 0); size_t o = (size_t)(Y0 + y) * CW + X0 + x; if (d >= z[o]) continue; z[o] = d; uint8_t* O = &im[o * 3];
        if (back) { O[0] = 230; O[1] = 0; O[2] = 230; continue; } float n[3]; for (int k = 0; k < 3; k++) n[k] = v[0]->n[k] * u + v[1]->n[k] * q + v[2]->n[k] * r; float nl = std::sqrt(dot(n, n)) + 1e-6f; for (float& k : n) k /= nl;
        float col[3] = {.02f, .03f, .035f}, shine = .5f; if (grey) { for (float& k : col) k = .5f; } else if (tx) { float U0 = (v[0]->uv[0] * u + v[1]->uv[0] * q + v[2]->uv[0] * r) * 768, V0 = (v[0]->uv[1] * u + v[1]->uv[1] * q + v[2]->uv[1] * r) * 768, S[4] = {0, 0, 0, 0}; for (int j = 0; j < box; j++) for (int i = 0; i < box; i++) { int X = ((int)std::floor(U0 + i - box * .5f + .5f) % 768 + 768) % 768, Y = ((int)std::floor(V0 + j - box * .5f + .5f) % 768 + 768) % 768; for (int k = 0; k < 4; k++) S[k] += (uint8_t)(*tx)[(Y * 768 + X) * 4 + k] / 255.f / (box * box); }
          float P = std::clamp((S[3] - .5f) / .2f, 0.f, 1.f); P = P * P * (3 - 2 * P); float sh = lin(std::min(S[0] * 1.13f, 1.f)); for (int k = 0; k < 3; k++) col[k] = lin(S[k]) * (1 - P) + paint[k] * sh * P; shine = .1f + .3f * P; }
        const float sun[3] = {.45f, .8f, .4f}, half[3] = {sun[0] + E[0], sun[1] + E[1], sun[2] + E[2]}; float hl = std::sqrt(dot(half, half)), l1 = .35f + .25f * n[1] + .85f * std::max(0.f, dot(n, sun)), h1 = std::pow(std::max(0.f, dot(n, half) / hl), 40.f) * shine; for (int k = 0; k < 3; k++) O[k] = (uint8_t)std::min(255.f, 255 * std::pow(col[k] * l1 + h1, 1 / 2.2f)); } } }
  FILE* o = fopen(a[3], "wb"); fprintf(o, "P6 %d %d 255\n", CW, CH); fwrite(im.data(), 1, im.size(), o); fclose(o);
}
