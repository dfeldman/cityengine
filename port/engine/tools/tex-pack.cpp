// tex-pack.cpp — every picture the web game reads through godot/src/tex_compress.h, encoded beforehand with the game's own encoder (src/image.cpp): tex-pack ROOT OUT < LIST, one a line: KEY FILE f|n astc4|astc8 HALVINGS. Writes OUT/astc/KEY.tex and OUT/bc/KEY.tex; what is there already stays. List and run: tools/tex-pack.py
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
int main(int argc, char** argv) {
  if (argc < 3) return 2; const std::string root = argv[1], out = argv[2]; std::vector<std::string> jobs; for (std::string l; std::getline(std::cin, l);) if (!l.empty()) jobs.push_back(l);
  fs::create_directories(out + "/astc"); fs::create_directories(out + "/bc"); std::atomic<size_t> next{0}; std::atomic<long> made{0}, bad{0}, resized{0};
  auto work = [&] { for (size_t i; (i = next++) < jobs.size();) { std::istringstream s(jobs[i]); std::string key, file, flip, fmt; int skip = 0; s >> key >> file >> flip >> fmt >> skip;
    for (const bool bc : {false, true}) { const std::string to = out + (bc ? "/bc/" : "/astc/") + key + ".tex"; if (fs::exists(to)) continue; wantBc = bc;
      Ref<Image> im = decode(root + "/" + file); if (im.is_null() || im->is_empty()) { std::printf("BAD %s\n", file.c_str()); bad++; break; } if (flip == "f") im->flip_y();
      for (int k = skip; k > 0 && std::min(im->get_width(), im->get_height()) / 2 >= 256; k--) im->resize(im->get_width() / 2, im->get_height() / 2, Image::INTERPOLATE_LANCZOS);
      if (bc && ((im->get_width() | im->get_height()) & 3)) { im->resize((im->get_width() + 3) & ~3, (im->get_height() + 3) & ~3, Image::INTERPOLATE_LANCZOS); resized++; }   // (S3TC wants whole blocks; the game would leave it unpacked)
      im->generate_mipmaps(); if (im->compress(Image::COMPRESS_ASTC, Image::COMPRESS_SOURCE_GENERIC, fmt == "astc8" ? Image::ASTC_FORMAT_8x8 : Image::ASTC_FORMAT_4x4) != OK) { std::printf("REFUSED %s\n", file.c_str()); bad++; continue; }
      const PackedByteArray d = im->get_data(); const Hdr h{0x31584554, (uint32_t)im->get_width(), (uint32_t)im->get_height(), (uint32_t)im->get_format(), im->has_mipmaps() ? 1u : 0u, (uint32_t)d.size()}; std::ofstream f(to, std::ios::binary); f.write((const char*)&h, sizeof h); f.write((const char*)d.ptr(), d.size()); made++; } } };
  std::vector<std::thread> t; for (unsigned i = 1; i < std::max(2u, std::thread::hardware_concurrency()); i++) t.emplace_back(work); work(); for (auto& x : t) x.join();
  std::printf("%zu pictures, %ld files made, %ld resized to whole blocks, %ld bad\n", jobs.size(), made.load(), resized.load(), bad.load()); return bad ? 1 : 0;
}
