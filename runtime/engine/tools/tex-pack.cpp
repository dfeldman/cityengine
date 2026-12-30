// tex-pack.cpp — every picture the web game reads through godot/src/tex_compress.h, encoded beforehand with the game's own encoder (src/image.cpp): tex-pack ROOT OUT < LIST, one a line: KEY FILE f|n astc4|astc8|person|car|astc HALVINGS. Writes OUT/astc/KEY.tex and OUT/bc/KEY.tex; what is there already stays. List and run: tools/tex-pack.py
#include <atomic>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <thread>
#include "engine/gd.hpp"
#include "astcenc.h"
using namespace godot; namespace fs = std::filesystem;
static thread_local bool wantBc = false;
namespace godot { Object::Object() : oid(0) {} Object::~Object() {} Ref<Resource> Resource::duplicate(bool) const { return Ref<Resource>(); } }   // (scene.cpp without the scene)
namespace eng { bool astcOk() { return !wantBc; } bool bcOk() { return wantBc; } }
struct Hdr { uint32_t magic, w, h, fmt, mips, bytes; };   // as tex_compress.h
static std::string slurp(const std::string& f) { std::ifstream i(f, std::ios::binary); std::ostringstream o; o << i.rdbuf(); return o.str(); }
static Ref<Image> decode(const std::string& f) {
  const std::string b = slurp(f); PackedByteArray a; a.resize((int64_t)b.size()); if (b.empty()) return Ref<Image>(); std::memcpy(a.ptrw(), b.data(), b.size()); Ref<Image> im; im.instantiate(); const std::string e = f.substr(f.rfind('.') + 1);
  return (e == "png" ? im->load_png_from_buffer(a) : e == "webp" ? im->load_webp_from_buffer(a) : im->load_jpg_from_buffer(a)) == OK ? im : Ref<Image>();
}
static Ref<Image> person(const std::string& c, const std::string& a) {   // cast_port.cpp layer()
  Ref<Image> C = decode(c), A; if (fs::exists(a)) A = decode(a); if (C.is_null()) return C; C->convert(Image::FORMAT_RGBA8); PackedByteArray px = C->get_data(); uint8_t* o = px.ptrw(); for (int64_t i = 3; i < px.size(); i += 4) o[i] = 255;
  if (A.is_valid()) { A->convert(Image::FORMAT_RGBA8); const PackedByteArray ad = A->get_data(); for (int64_t i = 0; i < 1024 * 1024; i++) o[i * 4 + 3] = ad[i * 4]; } o[3] = 200; return Image::create_from_data(1024, 1024, false, Image::FORMAT_RGBA8, px);
}
static Ref<Image> unpacked(const std::string& f) {   // one the game made itself (the rooms behind shop windows are cut from a sheet): its ASTC blocks opened again, the top level
  const std::string b = slurp(f); Hdr h{}; if (b.size() < sizeof h) return Ref<Image>(); std::memcpy(&h, b.data(), sizeof h); const unsigned n = h.fmt == (uint32_t)Image::FORMAT_ASTC_8x8 ? 8 : 4; astcenc_config cfg; astcenc_context* x = nullptr;
  if (astcenc_config_init(ASTCENC_PRF_LDR, n, n, 1, ASTCENC_PRE_FASTEST, ASTCENC_FLG_DECOMPRESS_ONLY, &cfg) != ASTCENC_SUCCESS || astcenc_context_alloc(&cfg, 1, &x) != ASTCENC_SUCCESS) return Ref<Image>();
  PackedByteArray o; o.resize((int64_t)h.w * h.h * 4); void* sl = o.ptrw(); astcenc_image im; im.dim_x = h.w; im.dim_y = h.h; im.dim_z = 1; im.data_type = ASTCENC_TYPE_U8; im.data = &sl; const astcenc_swizzle sw{ASTCENC_SWZ_R, ASTCENC_SWZ_G, ASTCENC_SWZ_B, ASTCENC_SWZ_A};
  const bool ok = astcenc_decompress_image(x, (const uint8_t*)b.data() + sizeof h, (size_t)((h.w + n - 1) / n) * ((h.h + n - 1) / n) * 16, &im, &sw, 0) == ASTCENC_SUCCESS; astcenc_context_free(x); return ok ? Image::create_from_data((int32_t)h.w, (int32_t)h.h, false, Image::FORMAT_RGBA8, o) : Ref<Image>();
}
int main(int argc, char** argv) {
  if (argc < 3) return 2; const std::string root = argv[1], out = argv[2]; std::vector<std::string> jobs; for (std::string l; std::getline(std::cin, l);) if (!l.empty()) jobs.push_back(l);
  fs::create_directories(out + "/astc"); fs::create_directories(out + "/bc"); std::atomic<size_t> next{0}; std::atomic<long> made{0}, bad{0}, resized{0};
  auto work = [&] { for (size_t i; (i = next++) < jobs.size();) { std::istringstream s(jobs[i]); std::string key, file, flip, fmt; int skip0 = 0; s >> key >> file >> flip >> fmt >> skip0;
    for (const bool bc : {false, true}) { const std::string to = out + (bc ? "/bc/" : "/astc/") + key + ".tex"; if (fs::exists(to)) continue; wantBc = bc; int skip = skip0;
      if (fmt == "astc" && !bc) continue; const std::string at = root + "/" + file; Ref<Image> im = fmt == "person" ? person(at, at.substr(0, at.size() - 5) + "a.jpg") : fmt == "astc" ? unpacked(at) : decode(at); if (im.is_null() || im->is_empty()) { std::printf("BAD %s\n", file.c_str()); bad++; break; } if (flip == "f") im->flip_y();
      if (fmt == "person" || fmt == "car") { im->convert(Image::FORMAT_RGBA8); if (skip != im->get_width()) im->resize(skip, skip); skip = 0; }   // (their HALVINGS: the size)
      for (int k = skip; k > 0 && std::min(im->get_width(), im->get_height()) / 2 >= 256; k--) im->resize(im->get_width() / 2, im->get_height() / 2, Image::INTERPOLATE_LANCZOS);
      if (bc && ((im->get_width() | im->get_height()) & 3)) { im->resize((im->get_width() + 3) & ~3, (im->get_height() + 3) & ~3, Image::INTERPOLATE_LANCZOS); resized++; }   // (S3TC wants whole blocks; the game would leave it unpacked)
      im->generate_mipmaps(); if (im->compress(Image::COMPRESS_ASTC, Image::COMPRESS_SOURCE_GENERIC, fmt == "astc8" ? Image::ASTC_FORMAT_8x8 : Image::ASTC_FORMAT_4x4) != OK) { std::printf("REFUSED %s\n", file.c_str()); bad++; continue; }
      const PackedByteArray d = im->get_data(); const Hdr h{0x31584554, (uint32_t)im->get_width(), (uint32_t)im->get_height(), (uint32_t)im->get_format(), im->has_mipmaps() ? 1u : 0u, (uint32_t)d.size()}; std::ofstream f(to, std::ios::binary); f.write((const char*)&h, sizeof h); f.write((const char*)d.ptr(), d.size()); made++; } } };
  std::vector<std::thread> t; for (unsigned i = 1; i < std::max(2u, std::thread::hardware_concurrency()); i++) t.emplace_back(work); work(); for (auto& x : t) x.join();
  std::printf("%zu pictures, %ld files made, %ld resized to whole blocks, %ld bad\n", jobs.size(), made.load(), resized.load(), bad.load()); return bad ? 1 : 0;
}
