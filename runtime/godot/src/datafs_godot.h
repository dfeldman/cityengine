#pragma once
// Godot-side reads through geo::datafs (runtime/ASSETS.md): images and raw bytes from a mounted pack, or the loose file.
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>

#include <algorithm>
#include <cstring>
#include <string>

#include "datafs.hpp"

namespace gp {
using namespace godot;

inline PackedByteArray dfBytes(const std::string& path, bool* ok = nullptr) {
  std::string b; const bool got = geo::datafs::read(path, b);
  if (ok) *ok = got;
  PackedByteArray a;
  if (got) { a.resize((int64_t)b.size()); if (!b.empty()) std::memcpy(a.ptrw(), b.data(), b.size()); }
  return a;
}

/** Image::load_from_file, but from a pack entry or the loose file. Null when missing or undecodable. */
inline Ref<Image> dfImage(const std::string& path) {
  bool ok = false; const PackedByteArray a = dfBytes(path, &ok);
  if (!ok || a.is_empty()) return Ref<Image>();
  std::string ext = path.substr(path.find_last_of('.') + 1);
  std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return (char)std::tolower(c); });
  Ref<Image> im; im.instantiate();
  Error e = ERR_FILE_UNRECOGNIZED;
  if (ext == "png") e = im->load_png_from_buffer(a);
  else if (ext == "jpg" || ext == "jpeg") e = im->load_jpg_from_buffer(a);
  else if (ext == "webp") e = im->load_webp_from_buffer(a);
  else if (ext == "tga") e = im->load_tga_from_buffer(a);
  else if (ext == "bmp") e = im->load_bmp_from_buffer(a);
  else if (ext == "ktx" || ext == "ktx2") e = im->load_ktx_from_buffer(a);
  return e == OK ? im : Ref<Image>();
}

}  // namespace gp
