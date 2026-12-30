#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <cstdio>
#include <fstream>
#include <sstream>
#include "mend.hpp"
#include "same_view.hpp"
using namespace geo; using namespace geo::cast;
// same OUT what CAST@DIR[@HIDDEN] …   one row a cast, DIR = its folder of p*.jpg, HIDDEN paints what is hidden red (half hidden magenta, normals looking inward green); what = person:pose:viewLEVEL,… (view a..h, steps of 45 degrees). CROP=y0,scale
int main(int c, char** v) { std::vector<std::array<std::string, 3>> list; std::stringstream w(v[2]); std::string t; while (std::getline(w, t, ',')) { std::array<std::string, 3> q; std::stringstream z(t); for (auto& x : q) std::getline(z, x, ':'); list.push_back(q); }
  const int CW = getenv("CW") ? atoi(getenv("CW")) : 175, CH = getenv("CH") ? atoi(getenv("CH")) : 400, rows = c - 3; const float SC = getenv("SC") ? atof(getenv("SC")) : 205, CY = getenv("CY") ? atof(getenv("CY")) : .93f; const size_t N = list.size(); std::vector<uint8_t> sheet((size_t)CW * N * CH * rows * 3);
  for (int r = 0; r < rows; r++) { std::stringstream a(v[3 + r]); std::string f, dir, hf; std::getline(a, f, '@'); std::getline(a, dir, '@'); std::getline(a, hf, '@'); Cast C; std::ifstream i(f, std::ios::binary); std::stringstream s; s << i.rdbuf(); if (!C.load(s.str())) return 1; std::vector<std::array<std::vector<uint8_t>, LODS>> hid((size_t)C.kids);
    if (!hf.empty()) { std::ifstream h(hf, std::ios::binary); for (auto& p : hid) for (auto& l : p) { uint32_t n = 0; h.read((char*)&n, 4); l.resize(n); h.read((char*)l.data(), n); } }
    for (size_t n = 0; n < N; n++) { const int k = atoi(list[n][0].c_str()); const Person& P = C.people[k]; const int l = atoi(list[n][2].c_str() + 1); for (auto& q : poses(C, k)) if (q.name == list[n][1]) { View V(CW, CH, dir); V.scale = SC; V.cy = CY; V.yaw = (list[n][2][0] - 'a') * .7854f; V.pitch = .12f; V.cz = q.j.p[HIPS].z; V.cx = q.j.p[HIPS].x; if (!hf.empty()) gPaint = &hid[k][l]; V.body(P, q.p, q.j, 0, 0, 0, 0, 1, 1, dress(P, 7u + (unsigned)k), l); gPaint = nullptr; for (int y = 0; y < CH; y++) std::memcpy(&sheet[((size_t)(r * CH + y) * CW * N + n * CW) * 3], &V.px[(size_t)y * CW * 3], CW * 3); } } }
  stbi_write_jpg(v[1], CW * (int)N, CH * rows, 3, sheet.data(), 88); return 0; }
