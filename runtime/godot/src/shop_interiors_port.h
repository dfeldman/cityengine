// shop_interiors_port.h — the runtime around the facade shader's shop rooms (shaders/shop-interiors.gdshaderinc).
//   - the sheets of photographed rooms public/shop-interiors/<region>.webp (three layers a room) and <region>-depth.webp (how deep each layer lies), made by tools/shop-interiors,
//     cut into one layer a cell (geo/shop_rooms.hpp); the colour is mipmapped and VRAM compressed per layer through the texture cache (tex_compress.h: <repo>/runtime/build/texcache,
//     a download cache keyed on the sheet's path/mtime/size), on a background thread; a phone takes the half-size -m sheets. Until they are in, a plain warm room;
//   - the per-material uniforms: the draw for nameless shops, where the flats, offices and halls are;
//   - the per-frame list of the nearest 24 signed shopfronts and their rooms, fed by signs_port.cpp's registerShopFront (geo::shop_interiors::Registry), sent to every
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
#include "../../geo/shop_theme.hpp"
#include "datafs_godot.h"
#include "quality.h"
#include "tex_compress.h"
#include "tune.hpp"
#include "../../geo/shop_interiors.hpp"
#include "../../geo/room_slots.hpp"

#ifdef __EMSCRIPTEN__
namespace eng { void roomPictures(const godot::Ref<godot::Texture2D>& t); }   // engine/src/render.cpp
#endif
namespace gp {
using namespace godot;
namespace si = geo::shop_interiors;

TUNE(bool, SHOP_SHARP, false);   // 1: ASTC 4x4 on a computer (115 MB for the 78 Paris rooms); 0: 8x8, a little softer (50 MB); a phone: always 8x8, from the half-size sheets

struct ShopInteriorsPort {
  si::Registry reg;
  bool on = false;
  std::string root;
  Ref<Shader> sh;
  Ref<Texture2DArray> placeholderTex, farTex, roomTex, auxTex;
  std::thread th;
  std::atomic<bool> done{false};
  std::vector<Ref<Image>> layers, depths;  // the worker's result, read by the main thread once `done`
  int nRooms = 0;
  bool applied = false;
  bool dbg = envOn("GP_SHOPDEBUG"), magenta = envOn("GP_SHOPMAGENTA");  // (a test: the placeholder rooms magenta and the real sheet never applied: where the interiors draw)
  long loadMs = 0; int cached = 0, encoded = 0;
  std::array<double, si::SHOP_N * 4> arr{}; std::array<int, si::SHOP_N> rooms{};

  ~ShopInteriorsPort() { if (th.joinable()) th.join(); }
  static bool envOn(const char* n) { const char* v = std::getenv(n); return v && *v && std::string(v) != "0"; }

  /** setup (any thread): the region, and the sheet loading in the background */
  void init(const std::string& rooms, const std::string& root_) {
    root = root_;   // (uses() reads by it too, with the interiors off)
    geo::room_slots::ROOMS_ON = true;
    if (!gq::cfg().shopInteriors || envOn("GP_NOINTERIORS")) {
#ifndef __EMSCRIPTEN__   // (the browser's light text dresses those windows itself: tools/lite_shaders.py homes())
      geo::room_slots::ROOMS_ON = !gq::cfg().mobile;   // a phone has no pictures of rooms: no window waits for one, a home's is dressed instead
#else
      reg.region = si::setNamed(rooms); si::phoneSheet = true; nRooms = si::roomCount((int)reg.region); webRooms();   // (the panes' numbers are the small sheet's)
#endif
      return;
    }
    reg.region = si::setNamed(rooms);
    si::phoneSheet = gq::cfg().mobile;   // (its sheets have fewer rooms: before any tile is built)
    nRooms = si::roomCount((int)reg.region);
    on = true;
    if (!magenta) th = std::thread([this] { load(); }); else done = true;
  }
#ifdef __EMSCRIPTEN__
  // ---- the browser's rooms: one flat picture each (tools/shop-interiors/flat.py), looked at once by tools/lite_shaders.py toldRoom_; HIGH 320 x 216, MIDDLE 160 x 108 a room; LOW and the Phone preset none: drawn by trade
  static constexpr int WEB_COLS = 9;
  /** what a room without a picture is drawn as (lite_shaders.py roomDrawn_): 0 shelves of goods, 1 tables and a counter, 2 clothes, 3 bottles, 4 fridges, 5 bread, 6 books, 7 mirrors and chairs, 8 pharmacy, 9 pictures and cases, 10 desks, 11 machines, 12 flowers */
  static int kindOf(const std::string& k) {
    static const std::map<std::string, int> K{{"boulangerie", 5}, {"patisserie", 5}, {"bakery", 5}, {"sweets", 5}, {"cafe", 1}, {"coffee", 1}, {"boba", 1}, {"diner", 1}, {"restaurant", 1}, {"asian", 1}, {"italian", 1}, {"taqueria", 1}, {"pizza", 1}, {"fastfood", 1}, {"burger", 1}, {"dining", 1}, {"bar", 3}, {"wine", 3},
      {"supermarket", 4}, {"corner", 4}, {"butcher", 4}, {"fish", 4}, {"cheese", 4}, {"books", 6}, {"library", 6}, {"study", 6}, {"records", 6}, {"clothes", 2}, {"thrift", 2}, {"shoes", 2}, {"mall", 2}, {"hair", 7}, {"pharmacy", 8}, {"optician", 9}, {"jewels", 9}, {"gallery", 9}, {"museum", 9},
      {"agency", 10}, {"desks", 10}, {"phone", 10}, {"classroom", 10}, {"laundry", 11}, {"florist", 12}};
    const auto it = K.find(k); return it == K.end() ? 0 : it->second;
  }
  std::string webTail;
  void webRooms() {
    TypedArray<Ref<Image>> a; int n = 0; for (const si::RoomRun& r : si::roomRuns((int)reg.region)) for (int i = 0; i < r.count; i++, n++) { Ref<Image> im = Image::create(1, 1, false, Image::FORMAT_RGBA8); im->fill(Color(kindOf(r.kind) / 15.f, 0, 0, 1)); a.push_back(im); }
    Ref<Texture2DArray> t; t.instantiate(); if (t->create_from_images(a) == OK) eng::roomPictures(t);
    const char* g = std::getenv("GP_WEBROOMS"); const std::string s = g ? g : gq::cfg().webRooms > 1.5 ? "2" : gq::cfg().webRooms > 0.5 ? "1" : "0"; webTail = s == "2" ? "-web" : s == "1" ? "-web-s" : ""; if (webTail.empty()) return;
    th = std::thread([this] { const long t0 = tc::nowMs(); const std::string path = root + "/public/shop-interiors/" + si::regionName(reg.region) + webTail + ".webp"; const int rows = (nRooms + WEB_COLS - 1) / WEB_COLS; int cw = 0, ch = 0;
      Ref<Image> s = sheetOf(path, WEB_COLS, rows, cw, ch); if (s.is_valid()) { const PackedByteArray src = s->get_data(); for (int i = 0; i < nRooms; i++) layers.push_back(cellOf(src, s->get_width(), WEB_COLS, cw, ch, i)); }
      loadMs = tc::nowMs() - t0; done = true; });
  }
  /** once the pictures are in: one texture of them all */
  void webFrame(const Vector3& ts) {
    if (static int no = 0; dbg && ++no % 240 == 0) { std::lock_guard<std::mutex> g(reg.mu); for (auto& kv : reg.fronts) for (const si::Front& f : kv.second) if (std::hypot(f.x - ts.x, f.z - ts.z) < 130) std::fprintf(stderr, "SHOP %.1f %.1f %.2f %.2f %d %.1f\n", f.x, f.z, f.nx, f.nz, f.room, f.hw); }
    if (applied || !done.load() || on) return; applied = true; if (th.joinable()) th.join(); if (layers.empty()) { std::fprintf(stderr, "shop rooms: no %s; drawn by trade\n", webTail.c_str()); return; }
    TypedArray<Ref<Image>> a; size_t mem = 0; for (const Ref<Image>& im : layers) { a.push_back(im); mem += (size_t)im->get_data().size(); } layers.clear(); layers.shrink_to_fit();
    Ref<Texture2DArray> t; t.instantiate(); if (t->create_from_images(a) == OK) eng::roomPictures(t); std::fprintf(stderr, "shop rooms: %d pictures, %.1f MB on the card, read in %ld ms\n", nRooms, (double)mem / 1e6, loadMs);
  }
#endif
  /** what the city's buildings are for (tools/building-use.py), for the rooms upstairs; null with the interiors off */
  std::shared_ptr<const geo::building_use::Table> uses(const std::string& city) const {
#ifdef __EMSCRIPTEN__   // the browser has no pictures of rooms below HIGH, but its homes have curtains (geo/home_windows.hpp) all the same; tools/lite_shaders.py homes() dresses the windows that wait for a room
    if (envOn("GP_NOROOMS")) return nullptr;
#else
    if ((!on && !gq::cfg().mobile) || envOn("GP_NOROOMS")) return nullptr;   // (a phone, too, has curtains without pictures of rooms; the Mac's look stays)
#endif
    auto t = std::make_shared<geo::building_use::Table>(); try { t->parse(geo::cityReadFile(root + "/runtime/assets/poi/" + city + "-use.bin")); } catch (const std::exception&) {}
    if (dbg) std::fprintf(stderr, "[rooms] %zu buildings with a use\n", t->of.size()); return t;   // (none known: by each building's style)
  }
  si::Registry* registry() {
#ifdef __EMSCRIPTEN__
    if (dbg) return &reg;   // (GP_SHOPDEBUG=1: webFrame lists the shops round the rider)
#endif
    return on ? &reg : nullptr; }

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

  // ---- the sheets (worker thread) ----
  /** cell i of a sheet `cols` across, as its own mipmapped picture */
  static Ref<Image> cellOf(const PackedByteArray& src, int W, int cols, int cw, int ch, int i) {
    PackedByteArray dst; dst.resize((int64_t)cw * ch * 4); const uint8_t* s = src.ptr(); uint8_t* d = dst.ptrw(); const int x0 = i % cols * cw, y0 = i / cols * ch;
    for (int y = 0; y < ch; y++) std::memcpy(d + (size_t)y * cw * 4, s + ((size_t)(y0 + y) * W + x0) * 4, (size_t)cw * 4);
    Ref<Image> im = Image::create_from_data(cw, ch, false, Image::FORMAT_RGBA8, dst); im->generate_mipmaps(); return im;
  }
  static Ref<Image> sheetOf(const std::string& path, int cols, int rows, int& cw, int& ch) {
    Ref<Image> s = gp::dfImage(path); if (s.is_null() || s->is_empty()) return Ref<Image>();   // (pack or loose file)
    if (s->get_format() != Image::FORMAT_RGBA8) s->convert(Image::FORMAT_RGBA8);
    cw = s->get_width() / cols; ch = s->get_height() / rows;
    if (std::abs((double)cw / ch - (double)si::ROOM_PX_W / si::ROOM_PX_H) > 0.02) { UtilityFunctions::printerr(String("shop interiors: the sheet and geo/shop_rooms.hpp are not of the same making (tools/shop-interiors/pack.py)")); return Ref<Image>(); }
    return s;
  }
  void load() {
    const long t0 = tc::nowMs();
    const int n = nRooms * si::ROOM_LAYERS, rows = (n + si::ROOM_COLS - 1) / si::ROOM_COLS, arows = (nRooms + si::AUX_COLS - 1) / si::AUX_COLS;
    const std::string base = root + "/public/shop-interiors/" + si::regionName(reg.region); geo::datafs::Info sb;
    std::string kind = gq::cfg().mobile ? "-m" : ""; if (!geo::datafs::stat(base + kind + ".webp", sb)) { UtilityFunctions::printerr(String("shop interiors: no sheet ") + base.c_str() + ".webp; plain rooms"); done = true; return; }
    const std::string path = base + kind + ".webp"; int cw = 0, ch = 0;
    Ref<Image> dsheet = sheetOf(base + kind + "-depth.webp", si::AUX_COLS, arows, cw, ch); if (dsheet.is_null()) { UtilityFunctions::printerr(String("shop interiors: no depth sheet; plain rooms")); done = true; return; }
    std::vector<Ref<Image>> out, aux; { const PackedByteArray src = dsheet->get_data(); for (int i = 0; i < nRooms; i++) aux.push_back(cellOf(src, dsheet->get_width(), si::AUX_COLS, cw, ch, i)); } dsheet.unref();   // (plain RGBA8: four unlike channels)
    tc::Fmt fmt = tc::format();
    if (fmt == tc::ASTC4 && (gq::cfg().mobile || !SHOP_SHARP)) fmt = tc::ASTC8;
    Ref<Image> sheet; PackedByteArray src;
    for (int i = 0; i < n; i++) {
      std::string file;
      if (fmt != tc::RAW) {
        if (Ref<Image> c = tc::packed(path, "room" + std::to_string(i) + "|" + tc::name(fmt)); c.is_valid() && !c->is_empty()) { out.push_back(c); cached++; continue; }
        const std::string key = path + "|" + std::to_string((long long)sb.mtime) + "|" + std::to_string((long long)sb.size) + "|room" + std::to_string(i) + "of" + std::to_string(n) + "|" + tc::name(fmt);
        char hx[24]; std::snprintf(hx, sizeof hx, "%016llx", (unsigned long long)tc::fnv(key));
        file = tc::cacheDir() + "/" + tc::name(fmt) + "/" + hx + ".tex";
        Ref<Image> c = tc::readCache(file);
        if (c.is_valid() && !c->is_empty()) { out.push_back(c); cached++; continue; }
      }
      if (sheet.is_null()) { sheet = sheetOf(path, si::ROOM_COLS, rows, cw, ch); if (sheet.is_null()) { UtilityFunctions::printerr(String("shop interiors: sheet failed to load; plain rooms")); done = true; return; } src = sheet->get_data(); }
      Ref<Image> im = cellOf(src, sheet->get_width(), si::ROOM_COLS, cw, ch, i);
      if (fmt != tc::RAW) {
        const Error er = fmt == tc::ETC2 ? im->compress(Image::COMPRESS_ETC2, Image::COMPRESS_SOURCE_GENERIC)
                                         : im->compress(Image::COMPRESS_ASTC, Image::COMPRESS_SOURCE_GENERIC, fmt == tc::ASTC8 ? Image::ASTC_FORMAT_8x8 : Image::ASTC_FORMAT_4x4);
        if (er == OK && im->is_compressed()) { tc::writeCache(file, im); encoded++; }
        else im = cellOf(src, sheet->get_width(), si::ROOM_COLS, cw, ch, i);
      }
      out.push_back(im);
    }
    // one format for the whole array (an encoder refusal on a layer would leave a mixed set): any mismatch stays plain
    for (const Ref<Image>& im : out) if (im->get_format() != out[0]->get_format() || im->get_width() != out[0]->get_width() || im->get_height() != out[0]->get_height()) { UtilityFunctions::printerr(String("shop interiors: mixed layer formats; plain rooms")); done = true; return; }
    layers = std::move(out); depths = std::move(aux);
    loadMs = tc::nowMs() - t0;
    done = true;
  }

  // ---- main thread ----
  /** one pixel a layer: rooms: a warm shell with nothing in front; else: everything at the back wall */
  Ref<Texture2DArray> flat(bool rooms_) {
    TypedArray<Ref<Image>> a; const int per = rooms_ ? si::ROOM_LAYERS : 1;
    for (int i = 0; i < nRooms * per; i++) { Ref<Image> im = Image::create(1, 1, false, Image::FORMAT_RGBA8); im->set_pixel(0, 0, !rooms_ ? Color(1, 1, 1, 0) : i % per ? Color(0, 0, 0, 0) : magenta ? Color(1, 0, 1, 0) : Color(150 / 255.f, 128 / 255.f, 100 / 255.f, 0.3f)); a.push_back(im); }
    Ref<Texture2DArray> t; t.instantiate(); t->create_from_images(a); return t;
  }
  Ref<Texture2DArray> placeholder() { if (placeholderTex.is_null()) { placeholderTex = flat(true); farTex = flat(false); } return placeholderTex; }
  /** a facade material that draws interiors: its sampler, odds and an empty list (shop-interiors.ts bindShopInteriors) */
  void bind(const Ref<ShaderMaterial>& m) {
    const auto pick = si::pickTable(reg.region); PackedVector4Array pk; pk.resize(si::PICK_N / 4);
    for (int i = 0; i < si::PICK_N / 4; i++) pk.set(i, Vector4((float)pick[(size_t)i * 4], (float)pick[(size_t)i * 4 + 1], (float)pick[(size_t)i * 4 + 2], (float)pick[(size_t)i * 4 + 3]));
    m->set_shader_parameter("shopPick", pk);
    const si::Groups g = si::groupsOf(reg.region);
    m->set_shader_parameter("shopHomes", Vector4((float)g.home0, (float)g.homes, (float)g.desk0, (float)g.desks));
    m->set_shader_parameter("shopHalls", Vector4((float)g.hall0, (float)g.halls, 0, 0));
    PackedVector4Array sl; sl.resize(geo::room_slots::MOST / 4); const auto& slots = geo::room_slots::setOf((int)reg.region).slots; const auto sc = [&](int i) { return i < (int)slots.size() ? slots[(size_t)i].code() : -1.0f; };
    for (int i = 0; i < geo::room_slots::MOST / 4; i++) sl.set(i, Vector4(sc(i * 4), sc(i * 4 + 1), sc(i * 4 + 2), sc(i * 4 + 3)));
    m->set_shader_parameter("shopSlots", sl);
    PackedVector4Array lk; lk.resize(320); const int city = (int)reg.region, nr = si::roomCount(city);   // what the rooms are made of: a shop's own colours go on that (shop_theme.hpp)
    for (int i = 0; i < 160; i++) {
      const bool ok = i < nr; const si::RoomLook& q = si::roomLook(city, ok ? i : 0); const auto c = [&](int v) { return ok ? (float)(v + 1) : 0.0f; };
      lk.set(i * 2, Vector4(c(q.wall), c(q.floor), c(q.base), c(q.seat))); lk.set(i * 2 + 1, Vector4(c(q.light), 0, 0, 0));
    }
    m->set_shader_parameter("shopLooks", lk);
    PackedVector4Array e; e.resize(si::SHOP_N);
    const auto em = si::Registry::empty();
    for (int i = 0; i < si::SHOP_N; i++) e.set(i, Vector4((float)em[i * 4], (float)em[i * 4 + 1], (float)em[i * 4 + 2], (float)em[i * 4 + 3]));
    m->set_shader_parameter("shopFronts", e);
    // (the array as itself: a Ref<Texture2D> of a Texture2DArray casts to null, and a null sampler2DArray samples white — every shop read 1.0, clipped at night)
    m->set_shader_parameter("shopTex", roomTex.is_valid() ? roomTex : placeholder()); m->set_shader_parameter("shopAux", auxTex.is_valid() ? auxTex : farTex);
    reg.shopFrontsChanged();  // a new material has the empty list: the next frame sends the real one
  }
  /** each frame (the eye in the TS frame): the sheet once it is in, and the nearest signed shops to every material that draws interiors */
  void frame(const Vector3& ts, const std::map<std::string, Ref<ShaderMaterial>>& mats) {
#ifdef __EMSCRIPTEN__
    webFrame(ts);
#endif
    if (!on) return;
    if (!applied && done.load()) {
      applied = true;
      if (th.joinable()) th.join();
      if (!layers.empty()) {
        const auto stack = [](const std::vector<Ref<Image>>& v) { TypedArray<Ref<Image>> a; for (const Ref<Image>& im : v) a.push_back(im); Ref<Texture2DArray> t; t.instantiate(); if (t->create_from_images(a) != OK) t.unref(); return t; };
        roomTex = stack(layers); auxTex = stack(depths);
        if (roomTex.is_valid() && auxTex.is_valid()) {
          for (const auto& kv : mats) if (wants(kv.first)) { kv.second->set_shader_parameter("shopTex", roomTex); kv.second->set_shader_parameter("shopAux", auxTex); }
          size_t mem = 0; for (const auto* v : {&layers, &depths}) for (const Ref<Image>& im : *v) mem += (size_t)im->get_data().size();
          std::fprintf(stderr, "shop interiors: %d rooms, %d x %d, %.1f MB on the GPU (%d layers cached, %d encoded) in %ld ms\n", nRooms, layers[0]->get_width(), layers[0]->get_height(), (double)mem / 1e6, cached, encoded, loadMs);
        } else { roomTex.unref(); auxTex.unref(); }
      }
      depths.clear();
      layers.clear(); layers.shrink_to_fit();
    }
    if (!reg.update((double)ts.x, (double)ts.z, arr, &rooms)) return;
    if (dbg) { int used = 0; for (int i = 0; i < si::SHOP_N; i++) if (arr[i * 4 + 2] >= 0) used++; size_t nf = 0; { std::lock_guard<std::mutex> g(reg.mu); for (auto& kv : reg.fronts) nf += kv.second.size(); }
      std::fprintf(stderr, "shop interiors: eye %.0f,%.0f: %d of %zu fronts listed, %zu materials, sheet %s\n", ts.x, ts.z, used, nf, mats.size(), roomTex.is_valid() ? "in" : "pending"); }
    PackedVector4Array v; v.resize(si::SHOP_N);
    for (int i = 0; i < si::SHOP_N; i++) v.set(i, Vector4((float)arr[i * 4], (float)arr[i * 4 + 1], arr[i * 4 + 2] < 0 ? -1.f : (float)rooms[(size_t)i], (float)arr[i * 4 + 3]));
    for (const auto& kv : mats) if (wants(kv.first)) kv.second->set_shader_parameter("shopFronts", v);
  }
};
}  // namespace gp
