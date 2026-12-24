#pragma once
// surf_pack.hpp — the scanned surfaces in the shape a graphics card takes: blocks, sizes, the key of the sources. Used by materials.inl (packing on the machine itself) and tools/surf-pack.cpp (once, at build time, for the web).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "astcenc.h"
#include "sokol_gfx.h"
#include "stb_dxt.h"
namespace eng {
constexpr int SURF_VERSION = 1, SURF_TAIL_PX = 64;   // files in texweb/<astc|bc>/: surf64c.tex (64 pixels and every level below), surf128c … surf1024c (that level alone), the same with n; 8 bytes of key first
/** what the files were made from: the list's length and the size of every picture (sizes[k][c]; 0: not there) */
inline uint64_t surfKey(const std::vector<std::array<int64_t, 3>>& sizes) { uint64_t k = 1469598103934665603ull; auto mix = [&](const std::string& s) { for (unsigned char c : s) k = (k ^ c) * 1099511628211ull; }; mix(std::to_string(SURF_VERSION) + " " + std::to_string(sizes.size())); for (const auto& s : sizes) for (int64_t x : s) mix(" " + std::to_string(x)); return k; }
inline std::string surfName(int w, int c) { return "surf" + std::to_string(w) + (c ? "nnnnn.tex" : "ccccc.tex"); }   // (serve.mjs takes names of 8 to 20 letters)
inline int matBlock(sg_pixel_format f) { return f == SG_PIXELFORMAT_ASTC_6x6_RGBA ? 6 : f == SG_PIXELFORMAT_RGBA8 ? 1 : 4; }
inline size_t matBytes(sg_pixel_format f, int w) { const int d = matBlock(f), q = (w + d - 1) / d; return (size_t)q * q * (f == SG_PIXELFORMAT_RGBA8 ? 4 : f == SG_PIXELFORMAT_BC1_RGBA ? 8 : 16); }
/** one block of BC7 in mode 6: one line through the 16 colours, 16 steps on it */
inline void bc7Block(const uint8_t* px, uint8_t* out) {
  static const int W[16] = {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64}; float mean[4] = {}, cov[4][4] = {}; for (int i = 0; i < 16; i++) for (int c = 0; c < 4; c++) mean[c] += px[i * 4 + c] / 16.f;
  for (int i = 0; i < 16; i++) for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++) cov[a][b] += (px[i * 4 + a] - mean[a]) * (px[i * 4 + b] - mean[b]);
  float v[4] = {1, 1, 1, 0.5f}; for (int k = 0; k < 4; k++) { float q[4] = {}, l = 0; for (int a = 0; a < 4; a++) { for (int b = 0; b < 4; b++) q[a] += cov[a][b] * v[b]; l += q[a] * q[a]; } if (l < 1e-6f) break; l = 1 / std::sqrt(l); for (int a = 0; a < 4; a++) v[a] = q[a] * l; }
  float l2 = 0; for (float q : v) l2 += q * q; float lo = 1e9f, hi = -1e9f; for (int i = 0; i < 16; i++) { float d = 0; for (int c = 0; c < 4; c++) d += (px[i * 4 + c] - mean[c]) * v[c]; d /= l2; lo = std::min(lo, d); hi = std::max(hi, d); }
  int e[2][4], p[2]; for (int s = 0; s < 2; s++) { float best = 1e9f; for (int pb = 0; pb < 2; pb++) { float er = 0; int t[4]; for (int c = 0; c < 4; c++) { const float want = std::clamp(mean[c] + (s ? hi : lo) * v[c], 0.f, 255.f); t[c] = std::clamp((int)std::lround((want - pb) / 2), 0, 127); er += std::fabs(t[c] * 2 + pb - want); } if (er < best) { best = er; p[s] = pb; std::memcpy(e[s], t, sizeof t); } } }
  int E[2][4], ix[16]; for (int s = 0; s < 2; s++) for (int c = 0; c < 4; c++) E[s][c] = e[s][c] * 2 + p[s]; float d[4], dd = 0; for (int c = 0; c < 4; c++) { d[c] = (float)(E[1][c] - E[0][c]); dd += d[c] * d[c]; }
  for (int i = 0; i < 16; i++) { float t = 0; for (int c = 0; c < 4; c++) t += (px[i * 4 + c] - E[0][c]) * d[c]; ix[i] = dd > 0 ? std::clamp((int)std::lround(t / dd * 15), 0, 15) : 0; } (void)W;
  if (ix[0] > 7) { std::swap(p[0], p[1]); for (int c = 0; c < 4; c++) std::swap(e[0][c], e[1][c]); for (int& i : ix) i = 15 - i; }
  uint64_t w[2] = {}; int at = 0; auto put = [&](uint64_t x, int n) { for (int i = 0; i < n; i++, at++) w[at >> 6] |= ((x >> i) & 1) << (at & 63); }; put(64, 7); for (int c = 0; c < 4; c++) { put((uint64_t)e[0][c], 7); put((uint64_t)e[1][c], 7); } put((uint64_t)p[0], 1); put((uint64_t)p[1], 1); put((uint64_t)ix[0], 3); for (int i = 1; i < 16; i++) put((uint64_t)ix[i], 4); std::memcpy(out, w, 16);
}
inline void matPack(sg_pixel_format f, const uint8_t* s, int w, uint8_t* o, astcenc_context* ctx) {
  if (f == SG_PIXELFORMAT_RGBA8) { std::memcpy(o, s, (size_t)w * w * 4); return; }
  if (ctx) { void* sl = (void*)s; astcenc_image im; im.dim_x = im.dim_y = (unsigned)w; im.dim_z = 1; im.data_type = ASTCENC_TYPE_U8; im.data = &sl; const astcenc_swizzle sw{ASTCENC_SWZ_R, ASTCENC_SWZ_G, ASTCENC_SWZ_B, ASTCENC_SWZ_A}; astcenc_compress_image(ctx, &im, &sw, o, matBytes(f, w), 0); astcenc_compress_reset(ctx); return; }
  for (int y = 0; y < w; y += 4) for (int x = 0; x < w; x += 4) { uint8_t b[64]; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) std::memcpy(b + (j * 4 + i) * 4, s + ((size_t)std::min(w - 1, y + j) * w + std::min(w - 1, x + i)) * 4, 4); if (f == SG_PIXELFORMAT_BC7_RGBA) { bc7Block(b, o); o += 16; } else { stb_compress_dxt_block(o, b, 0, STB_DXT_NORMAL); o += 8; } }
}
}  // namespace eng
