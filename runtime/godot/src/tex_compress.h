// Mobile texture loading: one place that turns a PNG/JPG on disk into a mipmapped, VRAM-compressed godot::Image.
//
//   Ref<Image> im = tc::load(path, flipY);     // replaces Image::load_from_file + flip_y + generate_mipmaps
//
// The first load of a file encodes it (ASTC 4x4 by default, or ETC2) and writes the result to a local cache
// (<repo>/runtime/build/texcache/<fmt>/<hash>.tex, or $GP_TEXCACHE); later loads read the packed blocks straight back, no
// decode and no encode. The cache key is path + mtime + size + flip + format, so edited sources re-encode. This is a
// DOWNLOAD cache, not a computed-stage cache: the encode is a pure function of the source file (one-time offline
// conversion for the shipped game; the exported build would carry the .tex files instead of the PNGs).
//
//   GP_NOTEXCOMPRESS=1  raw RGBA8 + mipmaps, exactly the pre-compression behaviour (for before/after comparisons)
//   GP_TEXFMT=astc4|astc8|etc2   default astc4 (8 bit/px, near-lossless for albedo); astc8 is 2 bit/px; etc2 is the Android fallback
//   GP_TEXCACHE=<dir>   cache directory
//
// Textures that must stay uncompressed (not routed through here): grass mask R8, grass height RF (float data, rewritten every
// frame), the generated grass blade (tiny, soft alpha ramp), crowd bone/animation textures (float matrices).
// Thread safe: called from the tile worker and from the main thread.
#pragma once
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include "datafs_godot.h"
#include <godot_cpp/classes/os.hpp>
#include "quality.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <unistd.h>
#include <sys/stat.h>

namespace eng { bool astcOk(); bool bcOk(); }   // engine/src/render.hpp: what this card can sample

namespace tc {
using namespace godot;

struct Stats {
  std::atomic<long> files{0}, hits{0}, encoded{0}, rawBytes{0}, packedBytes{0}, encodeMs{0}, loadMs{0};
};
inline Stats& stats() { static Stats s; return s; }

enum Fmt { RAW = 0, ASTC4 = 1, ASTC8 = 2, ETC2 = 3 };

inline Fmt format() {
  static const Fmt f = [] {
    const char* off = std::getenv("GP_NOTEXCOMPRESS");
    if (off && off[0] && off[0] != '0') return RAW;
    const char* t = std::getenv("GP_TEXFMT");
    if (t) { const std::string s(t); if (s == "astc8") return ASTC8; if (s == "etc2") return ETC2; if (s == "raw") return RAW; }
    return ASTC4;
  }();
  return f;
}
inline const char* name(Fmt f) { return f == RAW ? "raw" : f == ASTC4 ? "astc4" : f == ASTC8 ? "astc8" : "etc2"; }

inline std::string cacheDir() {
  static std::string dir; static std::once_flag once;
  std::call_once(once, [] {
    if (const char* e = std::getenv("GP_TEXCACHE")) { dir = e; return; }
    // res:// is runtime/godot, so the repo root is two levels up
    std::string res = ProjectSettings::get_singleton()->globalize_path("res://").utf8().get_data();
    while (res.size() > 1 && res.back() == '/') res.pop_back();
    dir = res + "/../build/texcache";
    // an exported app: res:// is read-only (and inside the bundle), so the cache goes to the app's user folder
    if (OS::get_singleton()->has_feature("mobile"))
      dir = std::string(ProjectSettings::get_singleton()->globalize_path("user://texcache").utf8().get_data());
  });
  return dir;
}

inline uint64_t fnv(const std::string& s) { uint64_t h = 1469598103934665603ull; for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; } return h; }

inline long nowMs() { return (long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

inline void mkdirs(const std::string& d) {
  for (size_t i = 1; i <= d.size(); i++) if (i == d.size() || d[i] == '/') mkdir(d.substr(0, i).c_str(), 0755);
}

struct Hdr { uint32_t magic, w, h, fmt, mips, bytes; };
static const uint32_t MAGIC = 0x31584554;  // "TEX1"

#ifdef __EMSCRIPTEN__
// engine/platform_web.cpp: textures encoded beforehand, beside the game: by the name a run gave them, or by the picture and the way it is read
bool webTexRead(const std::string& key, std::string& out); void webTexWrite(const std::string& key, const std::string& bytes); bool webTexPacked(const std::string& path, const std::string& way, std::string& out);
#endif
inline Ref<Image> readTexture(std::istream& f) {
  if (!f) return Ref<Image>();
  Hdr h{};
  f.read((char*)&h, sizeof h);
  if (!f || h.magic != MAGIC || h.bytes == 0 || h.bytes > (1u << 30)) return Ref<Image>();
  PackedByteArray b; b.resize(h.bytes);
  f.read((char*)b.ptrw(), h.bytes);
  if (!f) return Ref<Image>();
  // a cache can be shared by runs that differ: the headless game says it reads everything and wrote ASTC here, a PC's card then drew it white
  if ((h.fmt == Image::FORMAT_ASTC_4x4 || h.fmt == Image::FORMAT_ASTC_8x8) && !eng::astcOk()) return Ref<Image>();
  if ((h.fmt == Image::FORMAT_DXT1 || h.fmt == Image::FORMAT_DXT5) && !eng::bcOk()) return Ref<Image>();
  return Image::create_from_data((int32_t)h.w, (int32_t)h.h, h.mips != 0, (Image::Format)h.fmt, b);
}
inline Ref<Image> readCache(const std::string& file) {
#ifdef __EMSCRIPTEN__
  std::string blob; if (!webTexRead(file.substr(file.rfind('/') + 1), blob)) return Ref<Image>();
  std::istringstream f(std::move(blob), std::ios::binary);
#else
  std::ifstream f(file, std::ios::binary);
#endif
  return readTexture(f);
}
/** The picture `path` packed ahead by the bake for this way of reading it (texweb/index.txt; ways: bakery/steps/web-textures), without a look at the picture itself. Only the browser has them. */
inline Ref<Image> packed([[maybe_unused]] const std::string& path, [[maybe_unused]] const std::string& way) {
#ifdef __EMSCRIPTEN__
  std::string blob; if (webTexPacked(path, way, blob)) { std::istringstream f(std::move(blob), std::ios::binary); return readTexture(f); }
#endif
  return Ref<Image>();
}
inline void writeCache(const std::string& file, const Ref<Image>& im) {
#ifdef __EMSCRIPTEN__
  { const PackedByteArray d = im->get_data(); const Hdr h{MAGIC, (uint32_t)im->get_width(), (uint32_t)im->get_height(), (uint32_t)im->get_format(), im->has_mipmaps() ? 1u : 0u, (uint32_t)d.size()};
    std::string b((const char*)&h, sizeof h); b.append((const char*)d.ptr(), (size_t)d.size()); webTexWrite(file.substr(file.rfind('/') + 1), b); return; }
#endif
  mkdirs(file.substr(0, file.rfind('/')));
  const std::string tmp = file + ".tmp" + std::to_string((long)(uintptr_t)&im) + "_" + std::to_string((long)getpid());   // (games may share a cache)
  { std::ofstream f(tmp, std::ios::binary);
    PackedByteArray d = im->get_data();
    Hdr h{MAGIC, (uint32_t)im->get_width(), (uint32_t)im->get_height(), (uint32_t)im->get_format(), im->has_mipmaps() ? 1u : 0u, (uint32_t)d.size()};
    f.write((const char*)&h, sizeof h); f.write((const char*)d.ptr(), d.size()); }
  std::rename(tmp.c_str(), file.c_str());
}

enum Cls { C_OTHER, C_ATLAS, C_WALLS, C_ROADS, C_FOLIAGE };
inline Cls classify(const std::string& p) {
  if (p.find("/facades/atlas") != std::string::npos) return C_ATLAS;
  if (p.find("/facades/walls/") != std::string::npos) return C_WALLS;
  if (p.find("/roads/") != std::string::npos || p.find("/rocks/") != std::string::npos) return C_ROADS;
  if (p.find("/palms/") != std::string::npos || p.find("/textures/") != std::string::npos) return C_FOLIAGE;
  return C_OTHER;
}

/** PNG/JPG -> mipmapped Image, VRAM compressed unless GP_NOTEXCOMPRESS. Empty Ref when the file is missing.
 *  The quality profile (quality.h) may drop the top mip (resize to w>>skip, never below 256 on the short side) and use ASTC 8x8 for walls/roads. */
inline Ref<Image> load(const std::string& path, bool flipY = false) {
  Stats& st = stats();
  const long t0 = nowMs();
  Fmt fmt = format();
  const gq::Cfg& q = gq::cfg();
  const Cls cls = classify(path);
  int skip = 0;
  if (q.mobile) {
    skip = cls == C_ATLAS ? q.texSkipAtlas : cls == C_WALLS ? q.texSkipWalls : cls == C_ROADS ? q.texSkipRoads : cls == C_FOLIAGE ? q.texSkipFoliage : 0;
    if (fmt == ASTC4 && ((cls == C_WALLS && q.texWallsAstc8) || (cls == C_ROADS && q.texRoadsAstc8))) fmt = ASTC8;
  }
  geo::datafs::Info sb;
  if (!geo::datafs::stat(path, sb)) return Ref<Image>();
  st.files++;
  std::string file;
  if (fmt != RAW) {
    if (Ref<Image> c = packed(path, std::string(flipY ? "f" : "n") + "|" + name(fmt) + "|s" + std::to_string(skip)); c.is_valid() && !c->is_empty()) { st.hits++; st.packedBytes += (long)c->get_data_size(); st.loadMs += nowMs() - t0; return c; }
    static const std::string base = std::getenv("GP_TEXROOT") ? std::getenv("GP_TEXROOT") : "";   // (tools/ml1-live.py: one cache for the copies of the game in several folders, so not by the folder's own name)
    const std::string key = (!base.empty() && path.compare(0, base.size(), base) == 0 ? path.substr(base.size()) : path) + "|" + std::to_string((long long)sb.mtime) + "|" + std::to_string((long long)sb.size) + "|" + (flipY ? "f" : "n") + "|" + name(fmt) + "|" + q.name + "|s" + std::to_string(skip);
    char hx[24]; std::snprintf(hx, sizeof hx, "%016llx", (unsigned long long)fnv(key));
    file = cacheDir() + "/" + name(fmt) + "/" + hx + ".tex";
    Ref<Image> c = readCache(file);
    if (c.is_valid() && !c->is_empty()) { st.hits++; st.packedBytes += (long)c->get_data_size(); st.loadMs += nowMs() - t0; return c; }
  }
  Ref<Image> im = gp::dfImage(path);  // (pack or loose file)
  if (im.is_null() || im->is_empty()) return Ref<Image>();
  if (flipY) im->flip_y();
  while (skip > 0 && std::min(im->get_width(), im->get_height()) / 2 >= 256) { im->resize(im->get_width() / 2, im->get_height() / 2, Image::INTERPOLATE_LANCZOS); skip--; }
  im->generate_mipmaps();
  st.rawBytes += (long)im->get_data_size();
  if (fmt != RAW) {
    const long e0 = nowMs();
    // GENERIC, not SRGB: the port's shaders read these as plain unorm and do their own tone handling
    const Error er = fmt == ETC2 ? im->compress(Image::COMPRESS_ETC2, Image::COMPRESS_SOURCE_GENERIC)
                                 : im->compress(Image::COMPRESS_ASTC, Image::COMPRESS_SOURCE_GENERIC, fmt == ASTC8 ? Image::ASTC_FORMAT_8x8 : Image::ASTC_FORMAT_4x4);
    if (er == OK && im->is_compressed()) { st.encoded++; st.encodeMs += nowMs() - e0; writeCache(file, im); }
    else { im = gp::dfImage(path); if (flipY) im->flip_y(); im->generate_mipmaps(); }  // encoder refused: stay raw
    st.packedBytes += (long)im->get_data_size();
  } else st.packedBytes += (long)im->get_data_size();
  st.loadMs += nowMs() - t0;
  return im;
}
}  // namespace tc
