// cars_real.h — real-looking bodies for the traffic's and the parked cars (Comrade1280's two packs, CC BY 4.0, baked by tools/cars into assets/cars): carkit (geo/carkit) still says what each
// vehicle is, its colour, pose and lights; this draws most of them. Every private car is one of these; carkit's generator does the working vehicles the packs lack (vans, box trucks, France's police and ambulances). Included by cars_port.cpp only.
#pragma once
#include <zlib.h>
#include <cstring>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/texture2d_array.hpp>
#include "helping.hpp"
#include "datafs_godot.h"
#include "tex_compress.h"
#include "far_form.hpp"
#include "far_view.h"
#include "tune.hpp"
#include "work_vans.hpp"
namespace cityport { namespace {
TUNE(double, REAL_LOD0, 16); TUNE(double, REAL_LOD1, 48);   // metres: the full body, then the simpler ones (7,000 / 3,000 / 1,100 triangles); the phones have a fourth of THIN_CAR from gq carThin on
TUNE(double, REAL_FAR, 1.6);                                // x carFar: a simple body costs little more than the box stand-in, so they reach farther
TUNE(double, ROOF_BACK, 1.35); TUNE(double, HEAD_BACK, 1.22); TUNE(double, CAB_BACK, 0.85); TUNE(double, HEAD_UNDER, 0.17);   // m from the windscreen's foot back to a driver's head, in a car and in a cab; from the glass's top down to it
TUNE(int, THIN_CAR, 380);
enum RealCar { COMPACT, COUPE, HATCH, MINIVAN, OFFROAD, PICKUP, SEDAN, SPORT, SUV, WAGON, AMBULANCE, CITYBUS, FIRETRUCK, GARBAGE, POLICE, SERVICE, SCHOOLBUS, YELLOWCAB, TOWTRUCK, POSTVAN, NREAL, NBODY = NREAL + geo::vans::KINDS };   // after the packs': the port's own working vehicles (geo/work_vans.hpp)
struct RealFleet {
  static constexpr int LODS = 3, LEVELS = 4, LAYERS = 24, SIZE = 768;
  struct Lod { Ref<MultiMesh> mm; MultiMeshInstance3D* node = nullptr; PackedFloat32Array buf; int n = 0, last = 0, cap = 0; };
  struct Body { ck::CarLayout L; double length = 0, width = 0, height = 0, headY = 1.18, headZ = 0.29, roofY = 1.45;   // headY, headZ: a driver's head, from where the glass is
    Lod lod[LEVELS]; };
  Body body[NBODY]; std::vector<std::string> names8; std::vector<const char*> trades; std::vector<Array> arrays; std::vector<Ref<Image>> pages; std::thread th; std::atomic<int> stage{0}; std::atomic<bool> stop{false}; bool up = false; int made = 0; Ref<ShaderMaterial> mat, vanMat; std::string sidesFile; Ref<Image> sidesIm; Ref<ImageTexture> sidesTex; Ref<Texture2DArray> skins; FarView view;
  geo::sim::Size size[NBODY];   // what the traffic is told of each, from the start and whatever `th` does (assets/cars/sizes.json; load() compares)
  bool on() const { return stage.load() >= 0; }

  void start(const std::string& root, const std::vector<std::string>& names) {
    names8.clear(); trades.clear(); for (size_t i = 0; i < 8 && !names.empty(); i++) names8.push_back(names[i % names.size()]);   // (work_vans.hpp wants eight)
    for (const std::string& n : names8) trades.push_back(n.c_str());
    { std::string z; int got = 0; for (int c = 0; c < NREAL; c++) size[c] = {4.6, 1.85};
      if (geo::datafs::read(root + "/runtime/assets/cars/sizes.json", z)) try { const geo::Json j = geo::Json::parse(z); for (const auto& r : j["sizes"].a) if (got < NREAL) size[got++] = {r[0].n, r[1].n}; } catch (...) {}
      if (got != NREAL) UtilityFunctions::printerr("cars: assets/cars/sizes.json lacks sizes (tools/cars/sizes.py)"); }
    for (int c = NREAL; c < NREAL + geo::vans::KIT_TAXI; c++) { const auto s = geo::vans::specOf(c - NREAL); size[c] = {s.length, s.width}; }
    helping::start(); th = std::thread([this, root] { const helping::End end; load(root); }); }
  ~RealFleet() { stop = true; if (th.joinable()) th.join(); }
  Ref<Image> page(const std::string& f) {
    if (gq::cfg().mobile) if (Ref<Image> im = tc::packed(f, std::to_string(SIZE / 2) + "|car"); im.is_valid()) return im;
    std::string b; if (!geo::datafs::read(f, b)) return {}; const int size = gq::cfg().mobile ? SIZE / 2 : SIZE; const tc::Fmt fmt = tc::format(); const std::string key = tc::cacheDir() + "/cars/" + std::to_string(tc::fnv(b + std::to_string(size) + tc::name(fmt))) + ".tex";
    if (Ref<Image> im = tc::readCache(key); im.is_valid()) return im;
    Ref<Image> im = gp::dfImage(f); if (im.is_null()) return im; im->convert(Image::FORMAT_RGBA8); if (size != im->get_width()) im->resize(size, size); im->generate_mipmaps();
    if (fmt == tc::ETC2) im->compress(Image::COMPRESS_ETC2, Image::COMPRESS_SOURCE_GENERIC); else if (fmt != tc::RAW) im->compress(Image::COMPRESS_ASTC, Image::COMPRESS_SOURCE_GENERIC, fmt == tc::ASTC8 ? Image::ASTC_FORMAT_8x8 : Image::ASTC_FORMAT_4x4);
    tc::writeCache(key, im); return im;
  }
  void work(int c) {   // one of the port's own, three levels (its corners: van.gdshaderinc)
    for (int l = 0; l < LODS; l++) { const geo::vans::Van q = geo::vans::build(c - NREAL, LODS - 1 - l, trades.empty() ? nullptr : trades.data(), kerb); if (!l) { Body& B = body[c]; B.L = q.L; B.length = q.length; B.width = q.width; B.height = q.height; B.headY = q.headY; B.headZ = q.headZ; }
      const int64_t n = (int64_t)q.v.size(); PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U, U2; PackedInt32Array I; P.resize(n); N.resize(n); C.resize(n); U.resize(n); U2.resize(n); I.resize((int64_t)q.i.size());
      for (int64_t i = 0; i < n; i++) { const auto& a = q.v[(size_t)i]; const auto k = geo::vans::look(a.mat); P.set(i, Vector3(a.p[0], a.p[1], a.p[2])); N.set(i, Vector3(a.n[0], a.n[1], a.n[2])); C.set(i, Color((float)k.mat / 255.f, (float)k.c[0], (float)k.c[1], (float)k.c[2])); U.set(i, Vector2(a.axle[0], a.axle[1])); U2.set(i, Vector2((float)q.hub, 0)); }
      for (const auto& r : q.runs) for (uint32_t i = r.from; i < r.to; i++) { if (r.trade == geo::vans::SIDE_RUN) { const auto& p = q.v[i].p; const double u = std::clamp((p[2] - r.z0) / (r.z1 - r.z0), 0.0, 1.0), h = std::clamp((r.y1 - p[1]) / (r.y1 - r.y0), 0.0, 1.0); U2.set(i, Vector2((float)(r.s > 0 ? u : 1 - u), (float)(10 + h))); } else U2.set(i, Vector2((float)q.hub, (float)(1 + r.trade))); }   /* (a painted side: its picture's u, and 10 + v from the top) */ for (size_t i = 0; i < q.i.size(); i++) I.set((int64_t)i, (int32_t)q.i[i]);
      Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_TEX_UV2] = U2; a[Mesh::ARRAY_INDEX] = I; arrays.push_back(a); if (l == LODS - 1) arrays.push_back(a); }   // (their farthest is thin enough)
  }
  /** the painted sides of a city's delivery trucks, 4 x 8 (tools/truck-sides.py); without the file they keep their one word */
  Ref<Image> sides(const std::string& f) {
    if (gq::cfg().mobile && !f.empty()) if (Ref<Image> im = tc::packed(f, "half|sides"); im.is_valid()) return im;
    std::string b; if (f.empty() || !geo::datafs::read(f, b)) return {}; const tc::Fmt fmt = tc::format(); const std::string key = tc::cacheDir() + "/cars/" + std::to_string(tc::fnv(b + "sides" + (gq::cfg().mobile ? "m" : "") + tc::name(fmt))) + ".tex"; if (Ref<Image> im = tc::readCache(key); im.is_valid()) return im;
    Ref<Image> im = gp::dfImage(f); if (im.is_null()) return im; im->convert(Image::FORMAT_RGBA8); if (gq::cfg().mobile) im->resize(im->get_width() / 2, im->get_height() / 2); im->generate_mipmaps();
    if (fmt == tc::ETC2) im->compress(Image::COMPRESS_ETC2, Image::COMPRESS_SOURCE_GENERIC); else if (fmt != tc::RAW) im->compress(Image::COMPRESS_ASTC, Image::COMPRESS_SOURCE_GENERIC, Image::ASTC_FORMAT_4x4); tc::writeCache(key, im); return im;
  }
  double kerb = 1; bool driverRight = false;   // the profile's traffic: a van's sliding door, the wheel
  void load(const std::string& root) {
    sidesIm = sides(sidesFile.empty() ? "" : root + "/runtime/assets/cars/" + sidesFile);
    const std::string dir = root + "/runtime/assets/cars/"; std::string z; uint32_t raw = 0; if (!geo::datafs::read(dir + "cars.bin", z) || z.size() < 8) { stage = -1; return; }
    std::memcpy(&raw, z.data(), 4); std::string b(raw, 0); uLongf n = raw; if (raw > 200u << 20 || uncompress((Bytef*)&b[0], &n, (const Bytef*)z.data() + 4, z.size() - 4) != Z_OK || n != raw) { stage = -1; return; }
    size_t at = 0; bool ok = true; auto get = [&](void* o, size_t k) { if (at + k > b.size()) { ok = false; std::memset(o, 0, k); return; } std::memcpy(o, b.data() + at, k); at += k; };
    struct In { float p[3], uv[2]; int8_t n[4]; uint8_t c[4]; float ax[2]; }; static_assert(sizeof(In) == 36, "cars.bin's corner"); uint32_t cars = 0; get(&cars, 4); if (cars != NREAL) { stage = -1; return; }
    for (int c = 0; c < NREAL && ok && !stop; c++) { float e[5], ax[3] = {1.3f, -1.3f, 0.32f}; get(e, 20); Body& B = body[c]; float mx[3] = {0, 0, 0}, glass[3] = {-9, 0, 9}; std::map<std::pair<int, int>, std::array<float, 5>> wheels;   // axle z, side -> y, radius, inner and outer x, z
      for (int l = 0; l < LODS && ok; l++) { uint32_t h[2]; get(h, 8); if (!ok || h[0] > 200000 || h[1] > 600000) { ok = false; break; } std::vector<In> v(h[0]); std::vector<uint32_t> ix(h[1]); get(v.data(), h[0] * sizeof(In)); get(ix.data(), h[1] * 4);
        if (!l) { float hi = 0; for (auto& q : v) hi = std::max(hi, q.p[1]); hi *= 0.52f;   // (glass lower down is a lamp's)
          for (auto& q : v) if (q.c[0] < 20 && q.p[1] > hi) { glass[0] = std::max(glass[0], q.p[2]); glass[1] = std::max(glass[1], q.p[1]); } B.roofY = 0; for (auto& q : v) if (std::fabs(q.p[0]) < 0.4f && std::fabs(q.p[2] - glass[0] + ROOF_BACK) < 0.6) B.roofY = std::max(B.roofY, (double)q.p[1]); for (auto& q : v) if (q.c[0] < 20 && q.p[1] > hi && q.p[2] > glass[0] - 0.3f) glass[2] = std::min(glass[2], q.p[1]); }   // the windscreen's foot, the glass's top
        PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U, U2; PackedInt32Array I; std::vector<uint32_t> loose; P.resize(h[0]); N.resize(h[0]); C.resize(h[0]); U.resize(h[0]); U2.resize(h[0]); I.resize(h[1]);
        for (uint32_t i = 0; i < h[0]; i++) { const In& q = v[i]; P.set(i, Vector3(q.p[0], q.p[1], q.p[2])); N.set(i, Vector3(q.n[0], q.n[1], q.n[2]).normalized()); C.set(i, Color(q.c[0] / 255.f, q.c[1] / 255.f, q.c[2] / 255.f, q.c[3] / 255.f)); U.set(i, Vector2(q.uv[0], q.uv[1])); U2.set(i, Vector2(q.ax[0], q.ax[1])); if (!q.c[2]) loose.push_back(i);
          if (!l) { for (int j = 0; j < 3; j++) mx[j] = std::max(mx[j], j == 1 ? q.p[1] : std::fabs(q.p[j])); if (q.c[2]) { auto& w = wheels.try_emplace({(int)std::lround(q.ax[1] * 10), q.p[0] < 0 ? -1 : 1}, std::array<float, 5>{q.ax[0], 0, 9, 0, q.ax[1]}).first->second; w[1] = std::max(w[1], std::fabs(q.p[1] - q.ax[0])); w[2] = std::min(w[2], std::fabs(q.p[0])); w[3] = std::max(w[3], std::fabs(q.p[0])); } } }
        if (!l) { ax[0] = -9; ax[1] = 9; ax[2] = 0.3f; for (auto& [k, w] : wheels) { ax[0] = std::max(ax[0], w[4]); ax[1] = std::min(ax[1], w[4]); ax[2] = std::max(ax[2], w[1]); } }
        // a corner of the body (not of a wheel) carries what the shader's dirt must know: UV2 = the front end in cm + the front axle / 10, the same behind with a minus; COLOR.a a wheel's radius (car-wear.gdshaderinc)
        const Vector2 span((float)(std::floor(std::max(0.f, e[1]) * 100) + std::clamp(ax[0], 0.f, 9.9f) / 10), -(float)(std::floor(std::max(0.f, -e[0]) * 100) + std::clamp(-ax[1], 0.f, 9.9f) / 10)); for (uint32_t i : loose) { U2.set(i, span); Color k = C[i]; k.a = std::min(ax[2], 0.99f); C.set(i, k); }
        for (uint32_t i = 0; i < h[1]; i++) { if (ix[i] >= h[0]) { ok = false; break; } I.set(i, (int32_t)ix[i / 3 * 3 + (i % 3 ? 3 - i % 3 : 0)]); }   // (the mirrored root turns every triangle over: wound the other way here)
        Array a; a.resize(Mesh::ARRAY_MAX); a[Mesh::ARRAY_VERTEX] = P; a[Mesh::ARRAY_NORMAL] = N; a[Mesh::ARRAY_COLOR] = C; a[Mesh::ARRAY_TEX_UV] = U; a[Mesh::ARRAY_TEX_UV2] = U2; a[Mesh::ARRAY_INDEX] = I; arrays.push_back(a);
        if (l == LODS - 1) {   // the thin one, out of this one
          std::vector<char> gl(h[0]), wh(h[0]); std::vector<float> p(h[0] * 3), n(h[0] * 3), ax2(h[0] * 2); for (uint32_t i = 0; i < h[0]; i++) { const In& q = v[i]; gl[i] = q.c[0] < 20; wh[i] = q.c[2] > 0; for (int j = 0; j < 3; j++) p[i * 3 + j] = q.p[j], n[i * 3 + j] = N[i][j]; ax2[i * 2] = q.ax[0]; ax2[i * 2 + 1] = q.ax[1]; }
          std::vector<uint32_t> jx(h[1]); for (uint32_t i = 0; i < h[1]; i++) jx[i] = (uint32_t)I[i]; const auto t = geo::farform::car(p.data(), n.data(), gl, wh, ax2.data(), h[0], jx, (size_t)THIN_CAR); const int64_t m = (int64_t)t.keep.size(); PackedVector3Array P2, N2; PackedColorArray C2; PackedVector2Array V, V2; PackedInt32Array J; P2.resize(m); N2.resize(m); C2.resize(m); V.resize(m); V2.resize(m); J.resize((int64_t)t.index.size());
          for (int64_t i = 0; i < m; i++) { const int64_t o = t.keep[(size_t)i]; const float *a3 = &t.p[(size_t)i * 3], *b3 = &t.n[(size_t)i * 3]; P2.set(i, Vector3(a3[0], a3[1], a3[2])); N2.set(i, Vector3(b3[0], b3[1], b3[2])); C2.set(i, C[o]); V.set(i, U[o]); V2.set(i, U2[o]); } for (size_t i = 0; i < t.index.size(); i++) J.set((int64_t)i, (int32_t)t.index[i]);
          Array f; f.resize(Mesh::ARRAY_MAX); f[Mesh::ARRAY_VERTEX] = P2; f[Mesh::ARRAY_NORMAL] = N2; f[Mesh::ARRAY_COLOR] = C2; f[Mesh::ARRAY_TEX_UV] = V; f[Mesh::ARRAY_TEX_UV2] = V2; f[Mesh::ARRAY_INDEX] = J; arrays.push_back(f); } }
      if (glass[0] > -9) { const bool tall = mx[1] > 2.3; B.headZ = glass[0] - (tall ? CAB_BACK : HEAD_BACK); B.headY = std::min(glass[1] - HEAD_UNDER, std::max(1.12, glass[2] + (tall ? 0.45 : 0.27))); static const bool log = std::getenv("GP_CARLOG") != nullptr; if (log) std::fprintf(stderr, "CARHEAD %d z %.2f y %.2f glass front %.2f top %.2f sill %.2f high %.2f\n", c, B.headZ, B.headY, glass[0], glass[1], glass[2], mx[1]); }
      B.length = e[1] - e[0]; B.width = 2 * mx[0] - 0.12; B.height = mx[1];
      if (std::fabs(B.length - size[c].len) > 0.002 || std::fabs(B.width - size[c].wid) > 0.002) UtilityFunctions::printerr("cars: sizes.json is older than cars.bin (cars/sizes.py)");
      double f = -9, r = 9, tr = 0;
      for (auto& [k, w] : wheels) { ck::WheelSlot s; s.side = k.second; s.x = k.second * (w[2] < 0.3 ? w[3] - 0.13 : (w[2] + w[3]) / 2); s.y = w[0]; s.z = w[4]; s.radius = std::max(0.2f, w[1]); s.width = 0.24; s.steers = s.z > 0; B.L.wheels.push_back(s); f = std::max(f, s.z); r = std::min(r, s.z); tr = std::max(tr, 2 * std::fabs(s.x)); }
      if (B.L.wheels.size() < 4) { ok = false; break; } B.L.wheelbase = f - r; B.L.track = tr; B.L.frontAxleZ = f; B.L.rearAxleZ = r; B.L.maxSteer = 0.62; B.L.min = {-mx[0], 0, e[0]}; B.L.max = {mx[0], mx[1], e[1]}; }
    for (int c = NREAL; c < NBODY && ok && !stop; c++) work(c);
    for (int l = 0; l < LAYERS && ok && !stop; l++) { char f[24]; std::snprintf(f, sizeof f, "skin_%02d.webp", l); pages.push_back(page(dir + f)); ok = pages.back().is_valid(); }
    if (!ok && !stop) UtilityFunctions::printerr("cars: assets/cars is damaged; carkit draws them all"); stage = ok && !stop ? 1 : -1;
  }
  bool ready(Node* parent) {   // main thread, once a frame: a few meshes at a time
    if (up || stage.load() != 1) return up;
    if (!made) { th.join(); Ref<Shader> sh = ResourceLoader::get_singleton()->load("res://shaders/port/car-real.gdshader"); Ref<Shader> vs = ResourceLoader::get_singleton()->load("res://shaders/port/van.gdshader"); if (sh.is_null() || vs.is_null()) { stage = -1; return false; } vanMat.instantiate(); vanMat->set_shader(vs); mat.instantiate(); mat->set_shader(sh); Array ims; for (auto& p : pages) ims.push_back(p); skins.instantiate(); skins->create_from_images(ims); mat->set_shader_parameter("skins", skins); pages.clear(); if (sidesIm.is_valid()) { sidesTex = ImageTexture::create_from_image(sidesIm); vanMat->set_shader_parameter("sideTex", sidesTex); sidesIm.unref(); } vanMat->set_shader_parameter("sides_on", sidesTex.is_valid() ? 1.0f : 0.0f); }
    for (int k = 0; k < 6 && made < NBODY * LEVELS; k++, made++) { Lod& d = body[made / LEVELS].lod[made % LEVELS]; Ref<ArrayMesh> m; m.instantiate(); m->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays[(size_t)made]); m->park(); m->surface_set_material(0, made / LEVELS < NREAL ? mat : vanMat); arrays[(size_t)made] = Array();
      d.mm.instantiate(); d.mm->set_transform_format(MultiMesh::TRANSFORM_3D); d.mm->set_use_custom_data(true); d.mm->set_mesh(m); d.mm->set_custom_aabb(AABB(Vector3(-20000, -500, -20000), Vector3(40000, 2000, 40000))); room(d, 8); d.mm->set_visible_instance_count(0);
      d.node = memnew(MultiMeshInstance3D); { const int c = made / LEVELS; d.node->set_name(((c < NREAL ? "real_car_" + std::to_string(c) : "work_van_" + std::to_string(c - NREAL)) + "_" + std::to_string(made % LEVELS)).c_str()); } d.node->set_multimesh(d.mm); if (made % LEVELS >= 2) d.node->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF); d.node->set_visible(false); parent->add_child(d.node); }
    if (made == NBODY * LEVELS) { up = true; arrays.clear(); } return up;
  }
  void room(Lod& d, int cap) { PackedFloat32Array was = d.buf; d.cap = cap; d.mm->set_instance_count(cap); d.buf.resize((int64_t)cap * 16); std::memset(d.buf.ptrw(), 0, (size_t)d.buf.size() * 4); if (!was.is_empty()) std::memcpy(d.buf.ptrw(), was.ptr(), (size_t)std::min(was.size(), d.buf.size()) * 4); }
  void begin() { if (up) for (auto& b : body) for (auto& d : b.lod) d.n = 0; }
  void end() { if (up) for (auto& b : body) for (auto& d : b.lod) { if (d.n || d.last) { d.mm->set_buffer(d.buf); d.mm->set_visible_instance_count(d.n); d.node->set_visible(d.n > 0); } d.last = d.n; } }
  /** steer in rad, spin in rad */
  void put(int c, double dist, const Transform3D& x, float paint, double steer, double spin, int bits, int tint, double phase, int trade = -1, int wear = 0) {   // bits: + 128, 256, 512 who is in it; trade: the name on a working vehicle's side; wear: 1 Paris + 2 x wear (0 to 63) + 128 looked after (car-wear.gdshaderinc)
    const auto& q = gq::cfg(); if (q.carThin > 0 && view.behind(x.origin.x, x.origin.z)) return;
    if (c >= NREAL) bits = (bits & ~64) + (trade >= 0 ? 64 : 0);
    bits += 1024 * std::clamp((int)std::lround((body[c].headZ + 1) / 0.05), 0, 127) + 131072 * std::clamp((int)std::lround((body[c].headY - 0.9) / 0.05), 0, 63) + (driverRight ? 8388608 : 0);
    Lod& d = body[c].lod[q.carThin > 0 && dist >= q.carThin ? 3 : dist < REAL_LOD0 * q.carNear ? 0 : dist < REAL_LOD1 * q.carNear ? 1 : 2]; if (d.n >= d.cap) room(d, d.cap * 2);
    double s = std::fmod(spin / (2 * PI), 1.0); if (s < 0) s += 1; const float turn = (float)(std::floor((std::clamp(steer, -0.9, 0.9) + 1) * 1000) * 1024 + std::min(1023.0, std::floor(s * 1024)) + (c >= NREAL && trade > 0 ? 2097152 * (trade & 7) : 0));
    float* o = d.buf.ptrw() + (int64_t)d.n * 16; for (int r = 0; r < 3; r++) { for (int k = 0; k < 3; k++) o[r * 4 + k] = (float)x.basis.rows[r][k]; o[r * 4 + 3] = (float)x.origin[r]; } o[12] = paint; o[13] = turn; o[14] = (float)bits; o[15] = (float)(tint + (c < NREAL ? 4 * wear : 0) + std::clamp(phase, 0.0, 0.99)); d.n++;
  }
  /** what goes on its roof: a taxi's sign (the yellow cab has its own), the French police's bar; or -1 */
  static int kit(int c, const std::string& livery) { return livery == "taxi" && (c == MINIVAN || c == WAGON || c == SEDAN) ? NREAL + geo::vans::KIT_TAXI : livery == "police-fr" && c == HATCH ? NREAL + geo::vans::KIT_POLICE : -1; }
  Transform3D onRoof(int c, const Transform3D& x) const { Transform3D o = x; o.origin = x.xform(Vector3(0, (float)body[c].roofY, (float)(body[c].headZ + HEAD_BACK - ROOF_BACK))); return o; }
  /** which body carkit's archetype and livery become, or -1 (carkit draws it) */
  static int pick(const std::string& arch, const std::string& livery, const geo::profile::Traffic& t, uint32_t h) {
    const uint32_t k = (h >> 9) % 12;
    if (const int w = geo::vans::kindOf(arch, livery, h); w >= 0 && (w < geo::vans::LORRY_US || livery != "none" || k >= (uint32_t)t.refuseTrucks)) return NREAL + w;   // (the other lorries: refuse and breakdown trucks, below)
    if (arch == "bus") return CITYBUS; if (arch == "firetruck") return FIRETRUCK; if (arch == "boxambulance") return AMBULANCE;
    if (livery == "police") return POLICE; if (livery == "mail") return POSTVAN; if (livery == "taxi") return arch == "minivan" ? MINIVAN : t.taxi.ownModel ? YELLOWCAB : k < 5 ? WAGON : SEDAN;
    if (livery == "police-fr" && arch == "hatchback") return HATCH;
    if (livery != "none") return -1;
    if (arch == "sedan") return k < (uint32_t)t.wagons ? WAGON : SEDAN; if (arch == "hatchback") return k < 5 ? COMPACT : HATCH; if (arch == "coupe") return k < 4 ? SPORT : COUPE; if (arch == "suv") return k < 3 ? OFFROAD : SUV;
    if (arch == "convertible") return SPORT; if (arch == "smart") return COMPACT;   // (every private car is a model; carkit does the working vehicles: vans, trucks, France's police and ambulances)
    if (arch == "minivan") return MINIVAN; if (arch == "pickup") return PICKUP; if (arch == "truckus" || arch == "trucheu") return k < 6 ? GARBAGE : k < 9 && t.towTrucks ? TOWTRUCK : -1; return -1;
  }
};
}}  // namespace cityport
