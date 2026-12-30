// engine/image.cpp — decode (stb, libwebp), mipmaps, resize, block compression (astcenc / stb_dxt), PNG save
#include <cstring>
#include "astcenc.h"
#include "engine/gd.hpp"
#include "datafs.hpp"
#include "render.hpp"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_NO_HDR
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define STB_DXT_IMPLEMENTATION
#include "stb_dxt.h"
#include "webp/decode.h"

namespace godot {
static int px(Image::Format f) { switch (f) { case Image::FORMAT_L8: case Image::FORMAT_R8: return 1; case Image::FORMAT_LA8: case Image::FORMAT_RG8: return 2; case Image::FORMAT_RGB8: return 3; case Image::FORMAT_RGBA8: case Image::FORMAT_RF: return 4; case Image::FORMAT_RGBAF: return 16; default: return 0; } }
int64_t Image::levelBytes(Format f, int w, int h) {
  switch (f) {
    case FORMAT_DXT1: case FORMAT_ETC2_RGB8: return (int64_t)((w + 3) / 4) * ((h + 3) / 4) * 8;
    case FORMAT_DXT5: case FORMAT_ETC2_RGBA8: case FORMAT_ASTC_4x4: return (int64_t)((w + 3) / 4) * ((h + 3) / 4) * 16;
    case FORMAT_ASTC_8x8: return (int64_t)((w + 7) / 8) * ((h + 7) / 8) * 16;
    default: return (int64_t)w * h * px(f);
  }
}
static int64_t total(Image::Format f, int w, int h, bool mips) { int64_t n = 0; const int L = mips ? Image::levels(w, h) : 1; for (int i = 0; i < L; i++) n += Image::levelBytes(f, std::max(1, w >> i), std::max(1, h >> i)); return n; }
Ref<Image> Image::create(int w, int h, bool mips, Format f) { Ref<Image> i; i.instantiate(); i->w = w; i->h = h; i->mips = mips; i->fmt = f; i->data.resize(total(f, w, h, mips)); return i; }
Ref<Image> Image::create_from_data(int w, int h, bool mips, Format f, const PackedByteArray& d) {
  const int64_t need = total(f, w, h, mips); if (d.size() < need) { std::fprintf(stderr, "engine: image data %lld of %lld bytes (%dx%d fmt %d)\n", (long long)d.size(), (long long)need, w, h, (int)f); return Ref<Image>(); }
  Ref<Image> i; i.instantiate(); i->w = w; i->h = h; i->mips = mips; i->fmt = f; i->data = d; return i;
}
Ref<Image> Image::load_from_file(const String& p) {
  std::string b; if (!geo::datafs::read(p.s, b)) return Ref<Image>();
  PackedByteArray a; a.resize((int64_t)b.size()); std::memcpy(a.ptrw(), b.data(), b.size());
  Ref<Image> i; i.instantiate(); return i->load_any(a) == OK ? i : Ref<Image>();
}
Error Image::load_any(const PackedByteArray& b) {
  if (b.size() > 12 && !std::memcmp(b.ptr(), "RIFF", 4) && !std::memcmp(b.ptr() + 8, "WEBP", 4)) return load_webp_from_buffer(b);
  int W, H, n; if (!stbi_info_from_memory(b.ptr(), (int)b.size(), &W, &H, &n)) return ERR_FILE_CORRUPT;
  stbi_uc* q = stbi_load_from_memory(b.ptr(), (int)b.size(), &W, &H, &n, n); if (!q) return ERR_FILE_CORRUPT;
  w = W; h = H; mips = false; fmt = n == 1 ? FORMAT_L8 : n == 2 ? FORMAT_LA8 : n == 3 ? FORMAT_RGB8 : FORMAT_RGBA8;
  data = PackedByteArray(); data.resize((int64_t)W * H * n); std::memcpy(data.ptrw(), q, (size_t)data.size()); stbi_image_free(q); return OK;
}
Error Image::load_webp_from_buffer(const PackedByteArray& b) {
  int W, H; if (!WebPGetInfo(b.ptr(), (size_t)b.size(), &W, &H)) return ERR_FILE_CORRUPT;
  w = W; h = H; mips = false; fmt = FORMAT_RGBA8; data = PackedByteArray(); data.resize((int64_t)W * H * 4);
  return WebPDecodeRGBAInto(b.ptr(), (size_t)b.size(), data.ptrw(), (size_t)data.size(), W * 4) ? OK : ERR_FILE_CORRUPT;
}
void Image::flip_y() { if (mips) clear_mipmaps(); const size_t row = (size_t)w * px(fmt); std::vector<uint8_t> t(row); uint8_t* d = data.ptrw(); for (int y = 0; y < h / 2; y++) { uint8_t *a = d + (size_t)y * row, *b = d + (size_t)(h - 1 - y) * row; std::memcpy(t.data(), a, row); std::memcpy(a, b, row); std::memcpy(b, t.data(), row); } }
void Image::clear_mipmaps() { if (!mips) return; mips = false; data.resize(levelBytes(fmt, w, h)); }
Color Image::get_pixel(int x, int y) const {
  const uint8_t* p = data.ptr() + ((int64_t)y * w + x) * px(fmt); constexpr float k = 1 / 255.0f;
  switch (fmt) { case FORMAT_L8: return {p[0] * k, p[0] * k, p[0] * k, 1}; case FORMAT_R8: return {p[0] * k, 0, 0, 1}; case FORMAT_LA8: return {p[0] * k, p[0] * k, p[0] * k, p[1] * k}; case FORMAT_RG8: return {p[0] * k, p[1] * k, 0, 1}; case FORMAT_RGB8: return {p[0] * k, p[1] * k, p[2] * k, 1}; case FORMAT_RGBA8: return {p[0] * k, p[1] * k, p[2] * k, p[3] * k}; case FORMAT_RF: return {((const float*)p)[0], 0, 0, 1}; case FORMAT_RGBAF: { const float* q = (const float*)p; return {q[0], q[1], q[2], q[3]}; } default: return {}; }
}
static uint8_t b8(float v) { return (uint8_t)std::lround(std::max(0.f, std::min(1.f, v)) * 255); }
void Image::set_pixel(int x, int y, const Color& c) {
  uint8_t* p = data.ptrw() + ((int64_t)y * w + x) * px(fmt);
  switch (fmt) { case FORMAT_L8: case FORMAT_R8: p[0] = b8(c.r); break; case FORMAT_LA8: p[0] = b8(c.r); p[1] = b8(c.a); break; case FORMAT_RG8: p[0] = b8(c.r); p[1] = b8(c.g); break; case FORMAT_RGBA8: p[3] = b8(c.a); [[fallthrough]]; case FORMAT_RGB8: p[0] = b8(c.r); p[1] = b8(c.g); p[2] = b8(c.b); break; case FORMAT_RF: *(float*)p = c.r; break; case FORMAT_RGBAF: std::memcpy(p, &c, 16); break; default: break; }
}
void Image::fill(const Color& c) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) set_pixel(x, y, c); }
void Image::convert(Format f) {
  if (f == fmt) return; clear_mipmaps();
  Ref<Image> o = create(w, h, false, f);
  if (f == FORMAT_RGBA8 && fmt == FORMAT_RGB8) { const uint8_t* s = data.ptr(); uint8_t* d = o->data.ptrw(); for (int64_t i = 0, n = (int64_t)w * h; i < n; i++, s += 3, d += 4) { d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = 255; } }
  else { uint8_t* keep = o->data.ptrw(); (void)keep; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) o->set_pixel(x, y, get_pixel(x, y)); }
  data = o->data; fmt = f;
}
/** area average down, bilinear up: the mips and the mobile half sizes want the first */
void Image::resize(int nw, int nh, Interpolation) {
  if (nw == w && nh == h) return; clear_mipmaps(); const int n = px(fmt); if (fmt == FORMAT_RF || fmt == FORMAT_RGBAF || !n) return;
  PackedByteArray o; o.resize((int64_t)nw * nh * n); uint8_t* d = o.ptrw(); const uint8_t* s = data.ptr();
  for (int y = 0; y < nh; y++) {
    const float y0 = (float)y * h / nh, y1 = (float)(y + 1) * h / nh;
    for (int x = 0; x < nw; x++) {
      const float x0 = (float)x * w / nw, x1 = (float)(x + 1) * w / nw; float acc[4] = {0, 0, 0, 0}, wt = 0;
      if (nw <= w && nh <= h) for (int j = (int)y0; j < std::min(h, (int)std::ceil(y1)); j++) { const float wy = std::min(y1, j + 1.f) - std::max(y0, (float)j); for (int i = (int)x0; i < std::min(w, (int)std::ceil(x1)); i++) { const float q = wy * (std::min(x1, i + 1.f) - std::max(x0, (float)i)); wt += q; for (int c = 0; c < n; c++) acc[c] += q * s[((int64_t)j * w + i) * n + c]; } }
      else { const float fx = std::max(0.f, (x + 0.5f) * w / nw - 0.5f), fy = std::max(0.f, (y + 0.5f) * h / nh - 0.5f); const int i0 = (int)fx, j0 = (int)fy; for (int b = 0; b < 2; b++) for (int a = 0; a < 2; a++) { const float q = (a ? fx - i0 : 1 - fx + i0) * (b ? fy - j0 : 1 - fy + j0); wt += q; for (int c = 0; c < n; c++) acc[c] += q * s[((int64_t)std::min(h - 1, j0 + b) * w + std::min(w - 1, i0 + a)) * n + c]; } }
      for (int c = 0; c < n; c++) d[((int64_t)y * nw + x) * n + c] = (uint8_t)(acc[c] / wt + 0.5f);
    }
  }
  data = o; w = nw; h = nh;
}
template <class T> static void half(const T* s, int sw, int sh, T* d, int dw, int dh, int n) {
  for (int y = 0; y < dh; y++) { const int y0 = std::min(sh - 1, y * 2), y1 = std::min(sh - 1, y * 2 + 1); for (int x = 0; x < dw; x++) { const int x0 = std::min(sw - 1, x * 2), x1 = std::min(sw - 1, x * 2 + 1);
    for (int c = 0; c < n; c++) { const float a = (float)s[((int64_t)y0 * sw + x0) * n + c] + s[((int64_t)y0 * sw + x1) * n + c] + s[((int64_t)y1 * sw + x0) * n + c] + s[((int64_t)y1 * sw + x1) * n + c]; d[((int64_t)y * dw + x) * n + c] = (T)(sizeof(T) == 1 ? a * 0.25f + 0.5f : a * 0.25f); } } }
}
Error Image::generate_mipmaps(bool) {
  if (mips) return OK; const int n = px(fmt); if (!n) return ERR_UNAVAILABLE; const int L = levels(w, h); data.resize(total(fmt, w, h, true)); uint8_t* d = data.ptrw(); int64_t at = 0; int cw = w, ch = h;
  for (int l = 1; l < L; l++) { const int nw = std::max(1, cw >> 1), nh = std::max(1, ch >> 1); const int64_t nx = at + levelBytes(fmt, cw, ch); if (fmt == FORMAT_RF || fmt == FORMAT_RGBAF) half((const float*)(d + at), cw, ch, (float*)(d + nx), nw, nh, n / 4); else half(d + at, cw, ch, d + nx, nw, nh, n); at = nx; cw = nw; ch = nh; }
  mips = true; return OK;
}
/** ASTC where asked and the GPU has it; else S3TC where the GPU has it; else refused (the caller keeps RGBA8) */
Error Image::compress(CompressMode m, CompressSource, ASTCFormat af) {
  if (is_compressed()) return OK;
  const bool astc = m == COMPRESS_ASTC && eng::astcOk(), bc = !astc && eng::bcOk(); if (!astc && !bc) return ERR_UNAVAILABLE;
  if (fmt == FORMAT_RF || fmt == FORMAT_RGBAF) return ERR_UNAVAILABLE;
  bool alpha = false; const bool hadMips = mips;
  if (fmt != FORMAT_RGBA8) { clear_mipmaps(); convert(FORMAT_RGBA8); if (hadMips) generate_mipmaps(); }
  if (bc) { if ((w & 3) || (h & 3)) return ERR_UNAVAILABLE; for (int64_t i = 3, n = (int64_t)w * h * 4; i < n && !alpha; i += 4) alpha = data.ptr()[i] != 255; }
  const Format out = astc ? (af == ASTC_FORMAT_8x8 ? FORMAT_ASTC_8x8 : FORMAT_ASTC_4x4) : alpha ? FORMAT_DXT5 : FORMAT_DXT1;
  PackedByteArray o; o.resize(total(out, w, h, mips)); uint8_t* d = o.ptrw(); const uint8_t* s = data.ptr(); const int L = mips ? levels(w, h) : 1;
  astcenc_context* ctx = nullptr;
  if (astc) { astcenc_config cfg; const unsigned b = af == ASTC_FORMAT_8x8 ? 8 : 4; if (astcenc_config_init(ASTCENC_PRF_LDR, b, b, 1, ASTCENC_PRE_FASTEST, 0, &cfg) != ASTCENC_SUCCESS || astcenc_context_alloc(&cfg, 1, &ctx) != ASTCENC_SUCCESS) return FAILED; }
  for (int l = 0; l < L; l++) {
    const int lw = std::max(1, w >> l), lh = std::max(1, h >> l); const int64_t nb = levelBytes(out, lw, lh);
    if (astc) { void* sl = (void*)s; astcenc_image im; im.dim_x = (unsigned)lw; im.dim_y = (unsigned)lh; im.dim_z = 1; im.data_type = ASTCENC_TYPE_U8; im.data = &sl; const astcenc_swizzle sw{ASTCENC_SWZ_R, ASTCENC_SWZ_G, ASTCENC_SWZ_B, ASTCENC_SWZ_A}; astcenc_compress_image(ctx, &im, &sw, d, (size_t)nb, 0); astcenc_compress_reset(ctx); }
    else { uint8_t* q = d; for (int y = 0; y < lh; y += 4) for (int x = 0; x < lw; x += 4) { uint8_t blk[64]; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) std::memcpy(blk + (j * 4 + i) * 4, s + ((int64_t)std::min(lh - 1, y + j) * lw + std::min(lw - 1, x + i)) * 4, 4); stb_compress_dxt_block(q, blk, alpha, STB_DXT_NORMAL); q += alpha ? 16 : 8; } }
    s += (int64_t)lw * lh * 4; d += nb;
  }
  if (ctx) astcenc_context_free(ctx);
  data = o; fmt = out; return OK;
}
Error Image::save_png(const String& p) const { const int n = px(fmt); return n && n <= 4 && fmt != FORMAT_RF && stbi_write_png(p.s.c_str(), w, h, n, data.ptr(), w * n) ? OK : FAILED; }
}  // namespace godot
