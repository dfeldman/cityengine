// shop_interiors_port.h — render/shop-interiors.ts: the runtime around the facade shader's SHOP_IM block (shaders/shop-interiors.gdshaderinc).
//   - the room sheet public/shop-interiors/<region>.webp cut into one 512 px layer per cell (layout: geo/shop_interiors.hpp cellOf), mipmapped and VRAM compressed
//     per layer through the texture cache (tex_compress.h: <repo>/port/build/texcache, a download cache keyed on the sheet's path/mtime/size), on a background thread;
//     until it is in, a 1x1 warm room per layer (shop-interiors.ts placeholder);
//   - the per-material uniforms (bindShopInteriors): the region's cumulative trade odds and its first home / office / hall trade;
//   - the per-frame list of the nearest 24 signed shopfronts (updateShopFronts), fed by signs_port.cpp's registerShopFront (geo::shop_interiors::Registry), sent to every
//     building material when the eye has moved 2 m or a tile came or went. Cost: a hypot per registered front (~1.5 k) and 24 vec4 per material: well under 0.2 ms.
// The building materials of ride_port.cpp use shader() (the facade shader with SHOP_IM 1) in place of the plain one.
// Tunables: quality.h shopInteriors (--q.shopInteriors=0/1; mobile off); env GP_NOINTERIORS=1 kills it. The facade-detail gate of the TS (FACADE_DETAIL 2, WebGL2) has no
// counterpart: the shader's SHOP_IM block needs only FACADE_DETAIL > 0. Near walls only (a "-far" style never draws interiors, facade-material.ts litterWalls).
// Refs live in this object (a RidePort member), never in a function-level or global static.
#pragma once
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_vector4_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <thread>
#include <vector>
#include "datafs_godot.h"
#include "quality.h"
#include "tex_compress.h"
#include "../../geo/shop_interiors.hpp"

namespace gp {
using namespace godot;
namespace si = geo::shop_interiors;

struct ShopInteriorsPort {
  si::Registry reg;
  bool on = false;
  std::string root;
  Ref<Shader> sh;
  Ref<Texture2DArray> placeholderTex, roomTex;
  std::thread th;
  std::atomic<bool> done{false};
  std::vector<Ref<Image>> layers;  // the worker's result, read by the main thread once `done`
  bool applied = false;
  bool dbg = envOn("GP_SHOPDEBUG"), magenta = envOn("GP_SHOPMAGENTA");  // (a test: the placeholder rooms magenta and the real sheet never applied: where the interiors draw)
  long loadMs = 0; int cached = 0, encoded = 0;
  std::array<double, si::SHOP_N * 4> arr{};

  ~ShopInteriorsPort() { if (th.joinable()) th.join(); }
  static bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }

  /** setup (any thread): the region, and the sheet loading in the background */
  void init(bool paris, const std::string& root_) {
    if (!gq::cfg().shopInteriors || envOn("GP_NOINTERIORS")) return;
    root = root_;
    reg.region = paris ? si::Region::Paris : si::Region::Sf;
    on = true;
    if (!magenta) th = std::thread([this] { load(); }); else done = true;
  }
  si::Registry* registry() { return on ? &reg : nullptr; }

  /** the facade shader with the interiors on: the default wrapper (shaders/facade-material.gdshader) plus SHOP_IM */
  Ref<Shader> shader(const std::string& defs = "") {
    if (sh.is_null()) {
      sh.instantiate();
      sh->set_code(String(("shader_type spatial;\nrender_mode unshaded, cull_back, depth_draw_opaque, fog_disabled;\n#define SHOP_IM 1\n" + defs + "#include \"res://shaders/port/facade-material.gdshaderinc\"\n").c_str()));
    }
    return sh;
  }
  /** does a style's wall draw interiors? (facade-material.ts litterWalls: not a far stand-in's) */
  bool wants(const std::string& style) const {
    return on && !(style.size() >= 4 && style.compare(style.size() - 4, 4, "-far") == 0);
  }

  // ---- the sheet (worker thread) ----
  void load() {
    const long t0 = tc::nowMs();
    const si::Region r = reg.region;
    const int n = (int)si::TRADES(r).size() * 2, px = si::LAYER_PX;
    const std::string path = root + "/public/shop-interiors/" + si::regionName(r) + ".webp";
    geo::datafs::Info sb;
    if (!geo::datafs::stat(path, sb)) { UtilityFunctions::printerr(String("shop interiors: no sheet ") + path.c_str() + "; plain rooms"); done = true; return; }
    tc::Fmt fmt = tc::format();
    if (gq::cfg().mobile && fmt == tc::ASTC4) fmt = tc::ASTC8;  // a phone: 2 bit/px (50 layers of 512 px: 4 MB)
    Ref<Image> sheet;
    std::vector<Ref<Image>> out;
    for (int i = 0; i < n; i++) {
      std::string file;
      if (fmt != tc::RAW) {
        const std::string key = path + "|" + std::to_string((long long)sb.mtime) + "|" + std::to_string((long long)sb.size) + "|shop" + std::to_string(i) + "|" + tc::name(fmt) + "|" + std::to_string(px);
        char hx[24]; std::snprintf(hx, sizeof hx, "%016llx", (unsigned long long)tc::fnv(key));
        file = tc::cacheDir() + "/" + tc::name(fmt) + "/" + hx + ".tex";
        Ref<Image> c = tc::readCache(file);
        if (c.is_valid() && !c->is_empty()) { out.push_back(c); cached++; continue; }
      }
      if (sheet.is_null()) {
        sheet = gp::dfImage(path);  // (pack or loose file)
        if (sheet.is_null() || sheet->is_empty()) { UtilityFunctions::printerr(String("shop interiors: sheet failed to load; plain rooms")); done = true; return; }
        if (sheet->get_format() != Image::FORMAT_RGBA8) sheet->convert(Image::FORMAT_RGBA8);
      }
      // shop-interiors.ts:253 the cell's pixels, nearest sampled into px x px
      const int W = sheet->get_width(), cell = W / si::SHEET_COLS;
      const auto cr = si::cellOf(i >> 1, (i & 1) == 1);
      const PackedByteArray src = sheet->get_data();
      PackedByteArray dst; dst.resize((int64_t)px * px * 4);
      const uint8_t* s = src.ptr(); uint8_t* d = dst.ptrw();
      for (int y = 0; y < px; y++) {
        const int sy = (int)((long long)y * cell / px) + cr.second * cell;
        for (int x = 0; x < px; x++) {
          const int sx = (int)((long long)x * cell / px) + cr.first * cell;
          std::memcpy(d + ((size_t)y * px + x) * 4, s + ((size_t)sy * W + sx) * 4, 4);
        }
      }
      Ref<Image> im = Image::create_from_data(px, px, false, Image::FORMAT_RGBA8, dst);
      im->generate_mipmaps();
      if (fmt != tc::RAW) {
        const Error er = fmt == tc::ETC2 ? im->compress(Image::COMPRESS_ETC2, Image::COMPRESS_SOURCE_GENERIC)
                                         : im->compress(Image::COMPRESS_ASTC, Image::COMPRESS_SOURCE_GENERIC, fmt == tc::ASTC8 ? Image::ASTC_FORMAT_8x8 : Image::ASTC_FORMAT_4x4);
        if (er == OK && im->is_compressed()) { tc::writeCache(file, im); encoded++; }
        else { im = Image::create_from_data(px, px, false, Image::FORMAT_RGBA8, dst); im->generate_mipmaps(); }
      }
      out.push_back(im);
    }
    // one format for the whole array (an encoder refusal on a layer would leave a mixed set): any mismatch stays plain
    for (const Ref<Image>& im : out) if (im->get_format() != out[0]->get_format() || im->get_width() != px || im->get_height() != px) { UtilityFunctions::printerr(String("shop interiors: mixed layer formats; plain rooms")); done = true; return; }
    layers = std::move(out);
    loadMs = tc::nowMs() - t0;
    done = true;
  }

  // ---- main thread ----
  Ref<Texture2DArray> placeholder() {
    if (placeholderTex.is_null()) {
      TypedArray<Ref<Image>> a;
      const int n = (int)si::TRADES(reg.region).size() * 2;
      for (int i = 0; i < n; i++) {
        Ref<Image> im = Image::create(1, 1, false, Image::FORMAT_RGBA8);
        im->set_pixel(0, 0, i % 2 ? Color(0, 0, 0, 0) : (magenta ? Color(1, 0, 1, 1) : Color(150 / 255.f, 128 / 255.f, 100 / 255.f, 1)));  // shop-interiors.ts:295 a warm room, a clear front
        a.push_back(im);
      }
      placeholderTex.instantiate();
      placeholderTex->create_from_images(a);
    }
    return placeholderTex;
  }
  /** a facade material that draws interiors: its sampler, odds and an empty list (shop-interiors.ts bindShopInteriors) */
  void bind(const Ref<ShaderMaterial>& m) {
    const si::Mix mx = si::mixOf(reg.region);
    PackedFloat32Array cum; cum.resize(24);
    for (int i = 0; i < 24; i++) cum.set(i, (float)mx.cum[i]);
    m->set_shader_parameter("shopMix", cum);
    m->set_shader_parameter("shopTradeN", (float)mx.tradeN);
    m->set_shader_parameter("shopHome0", (float)mx.home0);
    m->set_shader_parameter("shopOffice", (float)mx.office);
    m->set_shader_parameter("shopHall0", (float)mx.hall0);
    PackedVector4Array e; e.resize(si::SHOP_N);
    const auto em = si::Registry::empty();
    for (int i = 0; i < si::SHOP_N; i++) e.set(i, Vector4((float)em[i * 4], (float)em[i * 4 + 1], (float)em[i * 4 + 2], (float)em[i * 4 + 3]));
    m->set_shader_parameter("shopFronts", e);
    // (the array as itself: a Ref<Texture2D> of a Texture2DArray casts to null, and a null sampler2DArray samples white — every shop read 1.0, clipped at night)
    m->set_shader_parameter("shopTex", roomTex.is_valid() ? roomTex : placeholder());
    reg.shopFrontsChanged();  // a new material has the empty list: the next frame sends the real one
  }
  /** each frame (the eye in the TS frame): the sheet once it is in, and the nearest signed shops to every material that draws interiors */
  void frame(const Vector3& ts, const std::map<std::string, Ref<ShaderMaterial>>& mats) {
    if (!on) return;
    if (!applied && done.load()) {
      applied = true;
      if (th.joinable()) th.join();
      if (!layers.empty()) {
        TypedArray<Ref<Image>> a;
        for (const Ref<Image>& im : layers) a.push_back(im);
        roomTex.instantiate();
        if (roomTex->create_from_images(a) == OK) {
          for (const auto& kv : mats) if (wants(kv.first)) kv.second->set_shader_parameter("shopTex", roomTex);
          std::fprintf(stderr, "shop interiors: %zu layers (%d cached, %d encoded) in %ld ms\n", layers.size(), cached, encoded, loadMs);
        } else roomTex.unref();
      }
      layers.clear(); layers.shrink_to_fit();
    }
    if (!reg.update((double)ts.x, (double)ts.z, arr)) return;
    if (dbg) { int used = 0; for (int i = 0; i < si::SHOP_N; i++) if (arr[i * 4 + 2] >= 0) used++; size_t nf = 0; { std::lock_guard<std::mutex> g(reg.mu); for (auto& kv : reg.fronts) nf += kv.second.size(); }
      std::fprintf(stderr, "shop interiors: eye %.0f,%.0f: %d of %zu fronts listed, %zu materials, sheet %s\n", ts.x, ts.z, used, nf, mats.size(), roomTex.is_valid() ? "in" : "pending"); }
    PackedVector4Array v; v.resize(si::SHOP_N);
    for (int i = 0; i < si::SHOP_N; i++) v.set(i, Vector4((float)arr[i * 4], (float)arr[i * 4 + 1], (float)arr[i * 4 + 2], (float)arr[i * 4 + 3]));
    for (const auto& kv : mats) if (wants(kv.first)) kv.second->set_shader_parameter("shopFronts", v);
  }
};
}  // namespace gp
