// surf-pack.cpp — the scanned surfaces packed once, at build time, for the web (src/surf_pack.hpp, materials.inl matStream): surf-pack REPO OUT writes OUT/astc and OUT/bc. Run by tools/surf-pack.sh.
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_DXT_IMPLEMENTATION
#include "surf_pack.hpp"
using namespace eng; namespace fs = std::filesystem;
constexpr int TOP = 512, THREADS = 6;
static std::vector<uint8_t> load(const std::string& f) { int w, h, n; uint8_t* p = stbi_load(f.c_str(), &w, &h, &n, 4); if (!p) return {}; std::vector<uint8_t> o((size_t)TOP * TOP * 4); const int s = std::max(1, w / TOP); for (int y = 0; y < TOP; y++) for (int x = 0; x < TOP; x++) for (int e = 0; e < 4; e++) { int v = s * s / 2; for (int j = 0; j < s; j++) for (int i = 0; i < s; i++) v += p[((size_t)std::min(h - 1, y * h / TOP + j) * w + std::min(w - 1, x * w / TOP + i)) * 4 + e]; o[((size_t)y * TOP + x) * 4 + e] = (uint8_t)(v / (s * s)); } stbi_image_free(p); return o; }
int main(int argc, char** argv) {
  if (argc < 3) return 2; const std::string repo = argv[1], out = argv[2], d = repo + "/public/traced/"; std::ifstream list(d + "lib/layers.txt"); std::string l; int n = 0; while (std::getline(list, l)) if (!l.empty()) n++; if (n < 2) { std::fprintf(stderr, "no list of surfaces\n"); return 1; }
  auto file = [&](int k, const char* c) { const std::string f = "m" + std::to_string(k) + c + ".jpg"; return fs::exists(d + "lib/" + f) ? d + "lib/" + f : d + f; };   // as matFile()
  std::vector<std::array<int64_t, 3>> sz((size_t)n); for (int k = 0; k < n; k++) for (int c = 0; c < 3; c++) { const std::string f = file(k, c == 0 ? "_c" : c == 1 ? "_n" : "_a"); sz[(size_t)k][(size_t)c] = fs::exists(f) ? (int64_t)fs::file_size(f) : 0; } const uint64_t key = surfKey(sz);
  for (int kind = 0; kind < 2; kind++) { const sg_pixel_format F[2] = {kind ? SG_PIXELFORMAT_BC1_RGBA : SG_PIXELFORMAT_ASTC_6x6_RGBA, kind ? SG_PIXELFORMAT_BC7_RGBA : SG_PIXELFORMAT_ASTC_4x4_RGBA}; const std::string to = out + (kind ? "/bc/" : "/astc/"); fs::create_directories(to);
    std::vector<int> ws; for (int w = TOP; w; w >>= 1) ws.push_back(w); std::vector<std::vector<uint8_t>> lv[2]; for (int c = 0; c < 2; c++) for (int w : ws) lv[c].emplace_back(matBytes(F[c], w) * (size_t)n);
    std::atomic<int> next{0}; auto work = [&] { astcenc_context* ctx[2] = {}; if (!kind) for (int c = 0; c < 2; c++) { astcenc_config cfg; const unsigned b = (unsigned)matBlock(F[c]); astcenc_config_init(ASTCENC_PRF_LDR, b, b, 1, ASTCENC_PRE_MEDIUM, 0, &cfg); astcenc_context_alloc(&cfg, 1, &ctx[c]); }
      for (int k; (k = next++) < n;) for (int c = 0; c < 2; c++) { std::vector<uint8_t> a = load(file(k, c ? "_n" : "_c")), h, q; if (a.empty()) { std::fprintf(stderr, "no material %d\n", k); a.assign((size_t)TOP * TOP * 4, 128); } if (c) q = load(file(k, "_a")); for (size_t i = 3; i < a.size(); i += 4) a[i] = c ? (q.empty() ? 0 : q[i - 3]) : 255;
        for (size_t i = 0; i < ws.size(); i++) { const int w = ws[i]; matPack(F[c], a.data(), w, &lv[c][i][matBytes(F[c], w) * (size_t)k], ctx[c]); if (w > 1) { const int g = w / 2; h.resize((size_t)g * g * 4); for (int y = 0; y < g; y++) for (int x = 0; x < g; x++) for (int e = 0; e < 4; e++) { const uint8_t* s = &a[((size_t)y * 2 * w + x * 2) * 4 + e]; h[((size_t)y * g + x) * 4 + e] = (uint8_t)((s[0] + s[4] + s[(size_t)w * 4] + s[(size_t)w * 4 + 4] + 2) / 4); } a.swap(h); } } }
      for (auto* q : ctx) if (q) astcenc_context_free(q); };
    std::vector<std::thread> t; for (int i = 1; i < THREADS; i++) t.emplace_back(work); work(); for (auto& x : t) x.join(); size_t sum = 0;
    for (int c = 0; c < 2; c++) { std::ofstream f; for (size_t i = 0; i < ws.size(); i++) { if (ws[i] >= SURF_TAIL_PX) { f.close(); f.open(to + surfName(ws[i], c), std::ios::binary | std::ios::trunc); f.write((const char*)&key, 8); } f.write((const char*)lv[c][i].data(), (std::streamsize)lv[c][i].size()); sum += lv[c][i].size(); } if (!f) return 1; }
    std::printf("%s: %d surfaces, %.0f MB with %d pixels\n", kind ? "bc" : "astc", n, sum / 1e6, TOP); }
}
