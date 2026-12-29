#include <godot_cpp/classes/texture2d_array.hpp>
#include <godot_cpp/classes/dir_access.hpp>
#include "city_bench.h"
#include "traffic.h"
#include "rider.h"
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/classes/directional_light3d.hpp>
#include <godot_cpp/classes/world_environment.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/performance.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/color_rect.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/canvas_layer.hpp>
#include <godot_cpp/classes/input.hpp>
#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/classes/input_event_mouse_motion.hpp>
#include <godot_cpp/classes/input_event_key.hpp>
#include <godot_cpp/classes/label_settings.hpp>
#include <godot_cpp/classes/viewport_texture.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <fstream>
#include <algorithm>
#include <unordered_map>
#include <cstring>
#include <time.h>
#include <sys/resource.h>
static double proc_cpu_ms() { rusage r; getrusage(RUSAGE_SELF, &r); return (r.ru_utime.tv_sec + r.ru_stime.tv_sec) * 1e3 + (r.ru_utime.tv_usec + r.ru_stime.tv_usec) / 1e3; }
static double thread_ms() { return clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID) / 1e6; }

using namespace godot;

// Babylon is left-handed (+z forward), Godot right-handed: mirror z. A Babylon world matrix m (row vectors, translation in
// m[12..14]) becomes a Godot Transform3D with basis columns (m0,m1,m2),(m4,m5,m6),(m8,m9,m10), conjugated by diag(1,1,-1).
static Transform3D xf(const float *m) {
  Basis b(Vector3(m[0], m[4], -m[8]), Vector3(m[1], m[5], -m[9]), Vector3(-m[2], -m[6], m[10]));
  return Transform3D(b, Vector3(m[12], m[13], -m[14]));
}
static Transform3D xf(const Array &a) { float m[16]; for (int i = 0; i < 16; i++) m[i] = (float)(double)a[i]; return xf(m); }

// spacing of the samples taken inside ground triangles for the height grid (its cell is 4 m)
static const float GROUND_SAMPLE_M = 2.0f;
// the leaf map (render/leaf-map.ts LM): texels a side, metres covered, rebuild distance, splat reach/core, wind, fall stored as white
static const int LEAF_CELLS = 128; static const float LEAF_SIZE = 112, LEAF_MOVE_M = 14, LEAF_REACH = 1.35f, LEAF_CORE = 0.45f,
  LEAF_WIND_X = 0.22f, LEAF_WIND_Z = 0.12f, LEAF_FULL = 2;
// trees are replanted (tiers re-picked) when the eye has moved this far, as the game does (vegetation.ts update)
static const float TREE_REPLANT_M = 30.0f;
static const int TREE_UPLOADS_PER_FRAME = 6;

static std::string arg(const std::string &name, const std::string &def) {
  PackedStringArray a = OS::get_singleton()->get_cmdline_user_args();
  std::string key = "--" + name;
  for (int i = 0; i < a.size(); i++) {
    std::string s = a[i].utf8().get_data();
    if (s == key) return "1";
    if (s.rfind(key + "=", 0) == 0) return s.substr(key.size() + 1);
  }
  return def;
}

Ref<Material> CityBench::material_for(const MatSet &ms, int id) { return id >= 0 && id < (int)ms.mats.size() ? ms.mats[id] : ms.mats.back(); }

// --realshaders: a variant for a mesh family wins over the shader's own port, e.g. road-road-grass.tres, road-corridor.tres
Ref<Material> CityBench::material_for(const MatSet &ms, int id, const std::string &mesh) {
  if (!real_ || id < 0 || id >= (int)ms.shader.size() || ms.shader[id].is_empty()) return material_for(ms, id);
  size_t c1 = mesh.find(':'), c2 = c1 == std::string::npos ? c1 : mesh.find(':', c1 + 1);
  std::string fam = mesh.substr(0, c2 == std::string::npos ? c1 : c2);
  // a tile key as the 2nd part (corridor:-3,6) is not a family: keep the first part only
  if (c1 != std::string::npos && c1 + 1 < mesh.size() && (isdigit((unsigned char)mesh[c1 + 1]) || mesh[c1 + 1] == '-')) fam = mesh.substr(0, c1);
  for (auto &ch : fam) if (ch == ':') ch = '-';
  String key = ms.shader[id] + String("-") + String(fam.c_str());
  auto it = variantCache_.find(key.utf8().get_data());
  if (it != variantCache_.end()) return it->second.is_valid() ? it->second : material_for(ms, id);
  Ref<Material> m; String path = "res://shaders/" + key + ".tres";
  if (FileAccess::file_exists(path)) m = ResourceLoader::get_singleton()->load(path);
  variantCache_[key.utf8().get_data()] = m;
  return m.is_valid() ? m : material_for(ms, id);
}

// the Babylon rendering group of a ground mesh (0..2: depth cleared between them) for the ported shaders' groundLayer
void CityBench::set_layer(GeometryInstance3D *gi, int g) {
  if (real_ && g < 3) gi->set_instance_shader_parameter("groundLayer", g);
}

// ---- prepare: everything that needs no Godot scene state, so it can run on a worker thread -----------------------------------------
// one surface's arrays cut into pieces of at most maxTris triangles, grouped by a grid over the triangles' centres (mesh x, z), so each
// piece is a compact patch (one upload step on the main thread each, and culled on its own)
static uint64_t usec() { return Time::get_singleton()->get_ticks_usec(); }

static std::vector<Array> split_arrays(const Array &arr, int maxTris, float cell) {
  std::vector<Array> out;
  PackedInt32Array idx = arr[Mesh::ARRAY_INDEX]; PackedVector3Array P = arr[Mesh::ARRAY_VERTEX];
  int nt = idx.size() / 3, nv = P.size();
  if (nt <= maxTris || nv == 0) { out.push_back(arr); return out; }
  struct K { int gx, gz, t; };
  std::vector<K> ks(nt);
  for (int t = 0; t < nt; t++) {
    Vector3 c = (P[idx[t * 3]] + P[idx[t * 3 + 1]] + P[idx[t * 3 + 2]]) / 3.0f;
    ks[t] = {(int)Math::floor(c.x / cell), (int)Math::floor(c.z / cell), t};
  }
  std::sort(ks.begin(), ks.end(), [](const K &a, const K &b) { return a.gx != b.gx ? a.gx < b.gx : a.gz != b.gz ? a.gz < b.gz : a.t < b.t; });
  std::vector<int> remap(nv, -1), used;
  for (int c0 = 0; c0 < nt; c0 += maxTris) {
    int c1 = std::min(nt, c0 + maxTris);
    used.clear(); PackedInt32Array ni; ni.resize((c1 - c0) * 3);
    for (int j = c0; j < c1; j++) for (int e = 0; e < 3; e++) {
      int v = idx[ks[j].t * 3 + e];
      if (remap[v] < 0) { remap[v] = (int)used.size(); used.push_back(v); }
      ni.set((j - c0) * 3 + e, remap[v]);
    }
    int m = (int)used.size(); Array a; a.resize(Mesh::ARRAY_MAX);
    for (int k = 0; k < Mesh::ARRAY_MAX; k++) {
      Variant v = arr[k]; if (k == Mesh::ARRAY_INDEX) { a[k] = ni; continue; }
      switch (v.get_type()) {
        case Variant::PACKED_VECTOR3_ARRAY: { PackedVector3Array s = v, d; d.resize(m); for (int i = 0; i < m; i++) d.set(i, s[used[i]]); a[k] = d; break; }
        case Variant::PACKED_VECTOR2_ARRAY: { PackedVector2Array s = v, d; d.resize(m); for (int i = 0; i < m; i++) d.set(i, s[used[i]]); a[k] = d; break; }
        case Variant::PACKED_COLOR_ARRAY: { PackedColorArray s = v, d; d.resize(m); for (int i = 0; i < m; i++) d.set(i, s[used[i]]); a[k] = d; break; }
        case Variant::PACKED_FLOAT32_ARRAY: { PackedFloat32Array s = v, d; int st = s.size() / nv; d.resize(m * st); for (int i = 0; i < m; i++) for (int q = 0; q < st; q++) d.set(i * st + q, s[used[i] * st + q]); a[k] = d; break; }
        case Variant::PACKED_BYTE_ARRAY: { PackedByteArray s = v, d; int st = s.size() / nv; d.resize(m * st); for (int i = 0; i < m; i++) for (int q = 0; q < st; q++) d.set(i * st + q, s[used[i] * st + q]); a[k] = d; break; }
        case Variant::PACKED_INT32_ARRAY: { PackedInt32Array s = v, d; int st = s.size() / nv; d.resize(m * st); for (int i = 0; i < m; i++) for (int q = 0; q < st; q++) d.set(i * st + q, s[used[i] * st + q]); a[k] = d; break; }
        default: break;
      }
    }
    for (int v : used) remap[v] = -1;
    out.push_back(a);
  }
  return out;
}

std::unique_ptr<CityBench::PreFile> CityBench::prepare_file(const std::string &path) {
  auto pf = std::make_unique<PreFile>(); pf->path = path;
  uint64_t t0 = Time::get_singleton()->get_ticks_usec();
  std::ifstream jf(path + ".json"); std::ifstream bf(path + ".bin", std::ios::binary | std::ios::ate);
  if (!jf || !bf) return pf;
  std::string js((std::istreambuf_iterator<char>(jf)), {});
  Dictionary d = JSON::parse_string(String::utf8(js.c_str()));
  std::vector<uint8_t> bin((size_t)bf.tellg()); bf.seekg(0); bf.read((char *)bin.data(), bin.size());
  if (d.is_empty() || bin.empty()) return pf;
  pf->d = d; pf->ok = true;

  Array meshes = d["meshes"];
  pf->meshes.reserve(meshes.size());
  for (int k = 0; k < meshes.size(); k++) {
    Dictionary r = meshes[k];
    PreMesh pm; pm.name = String(r["name"]).utf8().get_data(); const std::string &name = pm.name;
    pm.uid = (int64_t)r.get("uid", -1);
    pm.isGround = name.rfind("ground:", 0) == 0; pm.isTree = name.rfind("LOD", 0) == 0;
    bool skip = skipExact_.count(name) > 0; for (auto &s : skip_) if (!s.empty() && name.find(s) != std::string::npos) skip = true;
    if (skip) continue;
    int nv = r["v"], ni = r["i"];
    if (nv == 0 || ni == 0) continue;
    const float *pos = (const float *)(bin.data() + (int64_t)r["pos"]);
    const float *nrm = r.has("nrm") ? (const float *)(bin.data() + (int64_t)r["nrm"]) : nullptr;
    const uint8_t *col = r.has("col") ? bin.data() + (int64_t)r["col"] : nullptr;
    const float *colf = r.has("colf") ? (const float *)(bin.data() + (int64_t)r["colf"]) : nullptr;  // float vertex colour (road alpha = signed half-width, outside 0..1)
    const float *uv = r.has("uv") ? (const float *)(bin.data() + (int64_t)r["uv"]) : nullptr;
    const uint32_t *idx = (const uint32_t *)(bin.data() + (int64_t)r["idx"]);
    // a crowd body dumped with its skinning data: bone indices/weights ride in CUSTOM0/1, the part id in UV2.x, crowdUV in UV
    pm.isCrowd = crowd_ && name.rfind("crowd", 0) == 0 && (name.size() == 5 || !isalpha((unsigned char)name[5]));
    pm.realCrowd = pm.isCrowd && r.has("bi") && r.has("bw") && r.has("anim") && r.has("part");
    bool realCrowd = pm.realCrowd;
    const float *cbi = realCrowd ? (const float *)(bin.data() + (int64_t)r["bi"]) : nullptr, *cbw = realCrowd ? (const float *)(bin.data() + (int64_t)r["bw"]) : nullptr;
    const float *cpart = realCrowd ? (const float *)(bin.data() + (int64_t)r["part"]) : nullptr, *ccuv = realCrowd && r.has("cuv") ? (const float *)(bin.data() + (int64_t)r["cuv"]) : nullptr;
    Array subs = r["sub"];
    if (subs.is_empty()) { Dictionary s; s["start"] = 0; s["count"] = ni; s["mat"] = -1; subs.push_back(s); }
    pm.thin = r["thin"]; Array inst = r["inst"];
    std::vector<int> remap(nv, -1);
    for (int si = 0; si < subs.size(); si++) {
      Dictionary sm = subs[si];
      int st = sm["start"], cnt = sm["count"];
      if (cnt <= 0 || st + cnt > ni) continue;
      // overlays the game rebuilds round the rider (the soft route path): every export stop captured a copy of the same ribbons, and
      // their 16 % alphas stacked to near-opaque: keep each triangle once, by its quantised corners
      std::vector<uint32_t> dd;
      if (dedupe_.count(name)) {
        std::lock_guard<std::mutex> g(dedupMu_);
        for (int i = 0; i + 2 < cnt; i += 3) {
          uint64_t h[3];
          for (int q = 0; q < 3; q++) { uint32_t v = idx[st + i + q]; if (v >= (uint32_t)nv) v = 0;
            h[q] = ((uint64_t)(int64_t)std::lround(pos[v * 3] * 20) * 73856093ull) ^ ((uint64_t)(int64_t)std::lround(pos[v * 3 + 1] * 20) * 19349663ull) ^ ((uint64_t)(int64_t)std::lround(pos[v * 3 + 2] * 20) * 83492791ull); }
          std::sort(h, h + 3); uint64_t k = h[0] * 1000003ull ^ h[1] * 999983ull ^ h[2];
          if (dedupTris_.insert(k).second) for (int q = 0; q < 3; q++) dd.push_back(idx[st + i + q]);
        }
        if (dd.empty()) continue;
        cnt = dd.size();
      }
      // compact the vertices this sub-mesh uses (sub-meshes share one Babylon vertex buffer)
      std::vector<int> used; used.reserve(cnt);
      PackedInt32Array I; I.resize(cnt); int32_t *Ip = I.ptrw();
      for (int i = 0; i < cnt; i++) {
        uint32_t v = dd.empty() ? (uint32_t)idx[st + i] : dd[i]; if (v >= (uint32_t)nv) v = 0;
        if (remap[v] < 0 || remap[v] >= (int)used.size() || used[remap[v]] != (int)v) { remap[v] = used.size(); used.push_back(v); }
        Ip[i] = remap[v];
      }
      // a sub-mesh that uses every vertex keeps the dump's vertex order (per-vertex sidecars, e.g. carkit.roles.bin, index it)
      if ((int)used.size() == nv) {
        for (int i = 0; i < cnt; i++) Ip[i] = used[Ip[i]];
        for (int j = 0; j < nv; j++) { used[j] = j; remap[j] = j; }
      }
      for (int i = 0; i + 2 < cnt; i += 3) std::swap(Ip[i + 1], Ip[i + 2]);  // mirror flips winding
      int n = used.size();
      PackedVector3Array P, N; PackedColorArray C; PackedVector2Array U, U2f;
      P.resize(n); N.resize(n); if (col) C.resize(n); if (uv) U.resize(n); if (colf) U2f.resize(n);
      Vector3 *Pp = P.ptrw(), *Np = N.ptrw(); Color *Cp = col ? C.ptrw() : nullptr; Vector2 *Up = uv ? U.ptrw() : nullptr, *U2p = colf ? U2f.ptrw() : nullptr;
      for (int j = 0; j < n; j++) {
        int v = used[j];
        Pp[j] = Vector3(pos[v * 3], pos[v * 3 + 1], -pos[v * 3 + 2]);
        Np[j] = nrm ? Vector3(nrm[v * 3], nrm[v * 3 + 1], -nrm[v * 3 + 2]) : Vector3(0, 1, 0);
        if (col) Cp[j] = Color(col[v * 4] / 255.f, col[v * 4 + 1] / 255.f, col[v * 4 + 2] / 255.f, col[v * 4 + 3] / 255.f);
        if (uv) Up[j] = Vector2(uv[v * 2], uv[v * 2 + 1]);
        if (colf) U2p[j] = Vector2(colf[v * 4 + 3], 1.0f);
      }
      Array arr; arr.resize(Mesh::ARRAY_MAX);
      arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_INDEX] = I;
      if (col) arr[Mesh::ARRAY_COLOR] = C;
      if (uv) arr[Mesh::ARRAY_TEX_UV] = U;
      if (colf && !realCrowd) arr[Mesh::ARRAY_TEX_UV2] = U2f;  // road shaders read the true vertex alpha from UV2.x when UV2.y is 1
      PreSurf ps; ps.mat = sm["mat"];
      // a material the game's own shader can draw (--bjs): its vertex inputs packed into the slots the translation reads
      if (!bjsDir_.empty() && !realCrowd && ps.mat >= 0) {
        Array dm = d["materials"]; String mn = ps.mat < dm.size() ? String(((Dictionary)dm[ps.mat]).get("name", "")) : String();
        bool instd = pm.thin > 0 || inst.size() > 0; std::string mname = mn.utf8().get_data();
        std::string key;
        { auto a = bjsByName_[instd].find(mname); if (a != bjsByName_[instd].end()) key = a->second;
          else { auto b = bjsByName_[!instd].find(mname); if (b != bjsByName_[!instd].end()) key = b->second; } }
        for (auto &x : nobjs_) if (!x.empty() && mname.find(x) != std::string::npos) key.clear();
        // copies whose translated shader lost per-copy inputs (crowd animation, car paint): the hand-made path keeps their colours
        if (!key.empty() && instd && bjsLossy_.count(key)) key.clear();
        if (!key.empty()) {
          ps.bjs = key;
          { Dictionary tx = ((Dictionary)bjsMats_[String(key.c_str())]).get("tex", Dictionary()); Array tk = tx.keys();
            for (int i = 0; i < tk.size(); i++) { Dictionary t = bjsTex_.get(tx[tk[i]], Dictionary()); String f = t.get("file", "");
              if (f.ends_with(".png") && (int)t.get("layers", 0) <= 1) cached_image(String::utf8((bjsDir_ + "/tex/").c_str()) + f); } }
          Dictionary sh = bjsShaders_[((Dictionary)bjsMats_[String(ps.bjs.c_str())])["shader"]]; Array at = sh.get("attrs", Array());
          for (int a = 0; a < at.size(); a++) {
            Dictionary ad = at[a]; String slot = ad.get("slot", ""), an = ad["name"];
            if (an == "uv2") { PackedVector2Array z; z.resize(n); arr[Mesh::ARRAY_TEX_UV2] = z; continue; }
            if (!slot.begins_with("CUSTOM")) continue;
            int k = slot.substr(6).to_int();
            PackedFloat32Array cf; cf.resize(n * 4); float *c = cf.ptrw();
            for (int j = 0; j < n; j++) { int v = used[j];
              for (int q = 0; q < 4; q++) {
                float x = 0;
                if (an == "color") x = colf ? colf[v * 4 + q] : col ? col[v * 4 + q] / 255.f : 1.f;
                c[j * 4 + q] = x; } }
            arr[Mesh::ARRAY_CUSTOM0 + k] = cf;
            ps.flags |= (uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << (Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT + k * Mesh::ARRAY_FORMAT_CUSTOM_BITS);
          }
        }
      }
      if (realCrowd) {
        PackedFloat32Array C0, C1; PackedVector2Array U1, U2; C0.resize(n * 4); C1.resize(n * 4); U1.resize(n); U2.resize(n);
        float *c0 = C0.ptrw(), *c1 = C1.ptrw(); Vector2 *u1 = U1.ptrw(), *u2 = U2.ptrw();
        for (int j = 0; j < n; j++) { int v = used[j];
          for (int k2 = 0; k2 < 4; k2++) { c0[j * 4 + k2] = cbi[v * 4 + k2]; c1[j * 4 + k2] = cbw[v * 4 + k2]; }
          u1[j] = ccuv ? Vector2(ccuv[v * 2], ccuv[v * 2 + 1]) : Vector2(); u2[j] = Vector2(cpart[v], 0); }
        arr[Mesh::ARRAY_TEX_UV] = U1; arr[Mesh::ARRAY_TEX_UV2] = U2; arr[Mesh::ARRAY_CUSTOM0] = C0; arr[Mesh::ARRAY_CUSTOM1] = C1;
        ps.flags = ((uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT) | ((uint64_t)Mesh::ARRAY_CUSTOM_RGBA_FLOAT << Mesh::ARRAY_FORMAT_CUSTOM1_SHIFT);
      }
      ps.arr = arr; pm.surfs.push_back(std::move(ps));
      pm.tris += cnt / 3.0 * std::max(1, pm.thin) * (1 + inst.size());
    }
    if (pm.surfs.empty()) continue;
    pm.world = xf((Array)r["world"]); pm.group = r.get("group", 3);
    if (pm.isGround && name.find("distant") == std::string::npos && name.rfind("ground:sea", 0) != 0) {   // the sea plane (-33 m, city-wide) is no ground to stand on
      pm.gpts.reserve((size_t)nv * 3);
      for (int v = 0; v < nv; v++) { Vector3 p = pm.world.xform(Vector3(pos[v * 3], pos[v * 3 + 1], -pos[v * 3 + 2])); pm.gpts.push_back(p.x); pm.gpts.push_back(-p.z); pm.gpts.push_back(p.y); }
      // and the inside of every triangle at the grid's spacing: a street's triangles run tens of metres between corners, and a cell
      // no corner fell in read 0 (the eye, the traffic and the crowd sat 2 m under a raised road)
      const float G = GROUND_SAMPLE_M;
      auto W = [&](uint32_t v) { Vector3 p = pm.world.xform(Vector3(pos[v * 3], pos[v * 3 + 1], -pos[v * 3 + 2])); return Vector3(p.x, p.y, -p.z); };
      for (int t = 0; t + 2 < ni; t += 3) {
        uint32_t a = idx[t], b = idx[t + 1], c = idx[t + 2]; if (a >= (uint32_t)nv || b >= (uint32_t)nv || c >= (uint32_t)nv) continue;
        Vector3 A = W(a), B = W(b), C = W(c);
        float x0 = std::min({A.x, B.x, C.x}), x1 = std::max({A.x, B.x, C.x}), z0 = std::min({A.z, B.z, C.z}), z1 = std::max({A.z, B.z, C.z});
        if (x1 - x0 < G && z1 - z0 < G) continue;   // small: its corners already cover it
        float den = (B.z - C.z) * (A.x - C.x) + (C.x - B.x) * (A.z - C.z); if (std::fabs(den) < 1e-6f) continue;   // vertical (a skirt)
        for (float z = std::ceil(z0 / G) * G; z <= z1; z += G) for (float x = std::ceil(x0 / G) * G; x <= x1; x += G) {
          float l1 = ((B.z - C.z) * (x - C.x) + (C.x - B.x) * (z - C.z)) / den, l2 = ((C.z - A.z) * (x - C.x) + (A.x - C.x) * (z - C.z)) / den, l3 = 1 - l1 - l2;
          if (l1 < -1e-4f || l2 < -1e-4f || l3 < -1e-4f) continue;
          pm.gpts.push_back(x); pm.gpts.push_back(z); pm.gpts.push_back(l1 * A.y + l2 * B.y + l3 * C.y);
        }
      }
    }
    if (pm.thin > 0 && r.has("tinst")) { const float *tc = (const float *)(bin.data() + (int64_t)r["tinst"]); for (int i = 0; i < pm.thin; i++) pm.tinst.push_back(Color(tc[i * 4], tc[i * 4 + 1], tc[i * 4 + 2], tc[i * 4 + 3])); }
    if (pm.isCrowd) {
      if (realCrowd) {
        pm.aw = r["animW"]; pm.ah = r["animH"];
        pm.anim.resize((int64_t)pm.aw * pm.ah * 16); memcpy(pm.anim.ptrw(), bin.data() + (int64_t)r["anim"], pm.anim.size()); pm.frames = pm.ah;
        if (r.has("hair")) { pm.hw = r["hairW"]; pm.hh = r["hairH"]; pm.hair.resize((int64_t)pm.hw * pm.hh * 4); memcpy(pm.hair.ptrw(), bin.data() + (int64_t)r["hair"], pm.hair.size()); }
        if (r.has("tset")) {  // settings per instance: start, end, offset, fps*speed/pace: stride cycles per second = w / frames
          const float *ts = (const float *)(bin.data() + (int64_t)r["tset"]); int tn = pm.thin; double sum = 0;
          for (int i = 0; i < tn; i++) sum += ts[i * 4 + 3];
          if (tn > 0) { pm.hz = (float)(sum / tn / std::max(1, pm.ah)); pm.frames = std::max(1, (int)ts[1]); }
        }
        if (r.has("tcol") && name.size() > 5 && isdigit((unsigned char)name[5])) { const float *tc = (const float *)(bin.data() + (int64_t)r["tcol"]); pm.looks.assign(tc, tc + (size_t)pm.thin * 4); }
      }
    } else if (pm.thin > 0 && r.has("thinM")) {
      const float *tm = (const float *)(bin.data() + (int64_t)r["thinM"]);
      pm.thinX.reserve(pm.thin); for (int i = 0; i < pm.thin; i++) pm.thinX.push_back(xf(tm + i * 16));
    }
    for (int i = 0; i < inst.size(); i++) pm.inst.push_back(xf((Array)inst[i]));
    // big static meshes (a facade block of 150 k triangles) in patches of splitTris_: see split_arrays
    if (splitTris_ > 0 && pm.tris > splitTris_ && pm.thin == 0 && pm.inst.empty() && !pm.isCrowd && name != "sky" && name.rfind("skyline", 0) != 0) {
      bool first = true;
      for (auto &ps : pm.surfs) for (Array &a : split_arrays(ps.arr, splitTris_, 30.0f)) {
        PreMesh c; c.name = pm.name; c.isGround = pm.isGround; c.isTree = pm.isTree; c.group = pm.group; c.world = pm.world;
        PreSurf cs = ps; cs.arr = a; c.surfs.push_back(cs); c.tris = ((PackedInt32Array)a[Mesh::ARRAY_INDEX]).size() / 3;
        if (first) { c.gpts = pm.gpts; first = false; }
        pf->meshes.push_back(std::move(c));
      }
      continue;
    }
    pf->meshes.push_back(std::move(pm));
  }
  // --workermesh=1: pack the surfaces here (ArrayMesh::add_surface_from_arrays converts the arrays to Godot's vertex format on the calling
  // thread and queues only the buffer upload to the render thread), so the main thread just sets materials
  if (workerMesh_) for (auto &m : pf->meshes) {
    if (m.isCrowd || m.realCrowd) continue;
    Ref<ArrayMesh> am; am.instantiate();
    for (auto &ps : m.surfs) am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, ps.arr, Array(), Dictionary(), ps.flags);
    m.built = am;
  }
  // decode the tile's colour textures here so the main thread only uploads them
  if (!tileTexDir_.empty()) { Array ms = pf->d.get("materials", Array());
    for (int i = 0; i < ms.size(); i++) { String n = ((Dictionary)ms[i]).get("name", ""); if (tileTexIx_.has(n)) cached_image(String::utf8(tileTexDir_.c_str()) + String(((Dictionary)tileTexIx_[n])["file"])); } }
  pf->threadMs = (Time::get_singleton()->get_ticks_usec() - t0) / 1000.0;
  return pf;
}


// ---- --bjs: the game's own shaders (tools/fx-dump.mjs + tools/bjs2godot.mjs) -------------------------------------------------------------
void CityBench::load_bjs(const std::string &dir) {
  std::ifstream f(dir + "/godot.json"); if (!f) { UtilityFunctions::print("bjs: no ", dir.c_str(), "/godot.json"); return; }
  std::string js((std::istreambuf_iterator<char>(f)), {});
  Dictionary d = JSON::parse_string(String::utf8(js.c_str()));
  bjsMats_ = d.get("mats", Dictionary()); bjsShaders_ = d.get("shaders", Dictionary());
  { Array mk = bjsMats_.keys(); for (int i = 0; i < mk.size(); i++) { Dictionary sh = bjsShaders_.get(((Dictionary)bjsMats_[mk[i]]).get("shader", ""), Dictionary());
      Array er = sh.get("errors", Array()); for (int j = 0; j < er.size(); j++) if (String(er[j]).contains("attribute")) { bjsLossy_.insert(String(mk[i]).utf8().get_data()); break; } } } bjsTex_ = d.get("textures", Dictionary()); bjsDir_ = dir;
  Array keys = bjsMats_.keys();
  for (int i = 0; i < keys.size(); i++) {
    Dictionary m = bjsMats_[keys[i]]; Dictionary sh = bjsShaders_[m["shader"]];
    std::string n = String(m.get("name", "")).utf8().get_data(); int w = (bool)sh.get("hasW", false) ? 1 : 0;
    if (!bjsByName_[w].count(n)) bjsByName_[w][n] = String(keys[i]).utf8().get_data();
  }
  UtilityFunctions::print("bjs: ", keys.size(), " bindings, ", bjsShaders_.size(), " shaders from ", dir.c_str());
  // prewarm (--prewarm=0 to skip): make every binding's material and its two ground variants now, so a tile that appears later does not
  // build shaders and decode textures on the main thread
  if (arg("prewarm", "1") == "1") {
    uint64_t a = usec();
    for (int i = 0; i < keys.size(); i++) { std::string k = String(keys[i]).utf8().get_data(); bjs_material(k); bjs_ground_material(k, -3); bjs_ground_material(k, -9); }
    UtilityFunctions::print("bjs: prewarmed in ", (usec() - a) / 1000.0, " ms");
  }
}

Ref<Image> CityBench::cached_image(const String &path) {
  std::string k = path.utf8().get_data();
  { std::lock_guard<std::mutex> g(imgMu_); auto it = imgCache_.find(k); if (it != imgCache_.end()) return it->second; }
  Ref<Image> img = Image::load_from_file(path);
  if (img.is_valid() && !img->is_empty()) img->generate_mipmaps(); else img = Ref<Image>();
  std::lock_guard<std::mutex> g(imgMu_); imgCache_[k] = img; return img;
}
Ref<Texture2D> CityBench::cached_texture(const String &path) {
  std::string k = path.utf8().get_data();
  auto it = texCache_.find(k); if (it != texCache_.end()) return it->second;
  Ref<Image> img = cached_image(path); Ref<Texture2D> t;
  if (img.is_valid()) t = ImageTexture::create_from_image(img);
  texCache_[k] = t; return t;
}
Ref<Texture> CityBench::bjs_texture(const String &id, bool nearest) {
  std::string k = std::string(id.utf8().get_data()) + (nearest ? "n" : "");
  auto it = bjsTexCache_.find(k); if (it != bjsTexCache_.end()) return it->second;
  Ref<Texture> out;
  Dictionary t = bjsTex_.get(id, Dictionary());
  if (!t.is_empty()) {
    String file = t["file"]; String path = String::utf8((bjsDir_ + "/tex/").c_str()) + file;
    int layers = t.get("layers", 0);
    if (file.ends_with(".png") && layers > 1) {
      // a 2D array (facade pages, shop interiors): the layers stacked top to bottom in one PNG
      Ref<Image> all = Image::load_from_file(path);
      if (all.is_valid() && !all->is_empty()) {
        int w = all->get_width(), h = all->get_height() / layers; TypedArray<Image> ims;
        for (int l = 0; l < layers; l++) { Ref<Image> im = all->get_region(Rect2i(0, l * h, w, h)); if (!nearest) im->generate_mipmaps(); ims.push_back(im); }
        Ref<Texture2DArray> ta; ta.instantiate(); if (ta->create_from_images(ims) == OK) out = ta;
      }
    } else if (file.ends_with(".png")) {
      out = cached_texture(path);
    } else {
      int w = t["w"], h = t["h"], ch = t.get("ch", 4);
      PackedByteArray b = FileAccess::get_file_as_bytes(path);
      Image::Format fm = ch == 1 ? Image::FORMAT_RF : ch == 2 ? Image::FORMAT_RGF : ch == 3 ? Image::FORMAT_RGBF : Image::FORMAT_RGBAF;
      if (b.size() == (int64_t)w * h * ch * 4) out = ImageTexture::create_from_image(Image::create_from_data(w, h, false, fm, b));
    }
  }
  bjsTexCache_[k] = out; return out;
}

static Variant bjs_value(const String &type, const Array &v) {
  auto f = [&](int i) { return i < v.size() ? (double)v[i] : 0.0; };
  String base = type.replace("[]", "");
  int n = base == "float" || base == "int" ? 1 : base == "vec2" ? 2 : base == "vec3" ? 3 : base == "vec4" ? 4 : base == "mat3" ? 9 : base == "mat4" ? 16 : 1;
  auto one = [&](int o) -> Variant {
    if (base == "float") return f(o); if (base == "int") return (int)f(o);
    if (base == "vec2") return Vector2(f(o), f(o + 1)); if (base == "vec3") return Vector3(f(o), f(o + 1), f(o + 2));
    if (base == "vec4") return Vector4(f(o), f(o + 1), f(o + 2), f(o + 3));
    if (base == "mat3") return Basis(Vector3(f(o), f(o + 1), f(o + 2)), Vector3(f(o + 3), f(o + 4), f(o + 5)), Vector3(f(o + 6), f(o + 7), f(o + 8))).transposed();
    if (base == "mat4") return Projection(Vector4(f(o), f(o + 1), f(o + 2), f(o + 3)), Vector4(f(o + 4), f(o + 5), f(o + 6), f(o + 7)), Vector4(f(o + 8), f(o + 9), f(o + 10), f(o + 11)), Vector4(f(o + 12), f(o + 13), f(o + 14), f(o + 15)));
    return f(o);
  };
  if (!type.ends_with("[]")) return one(0);
  int cnt = v.size() / n;
  if (base == "float") { PackedFloat32Array a; a.resize(cnt); for (int i = 0; i < cnt; i++) a.set(i, f(i)); return a; }
  if (base == "vec2") { PackedVector2Array a; for (int i = 0; i < cnt; i++) a.push_back(one(i * 2)); return a; }
  if (base == "vec3") { PackedVector3Array a; for (int i = 0; i < cnt; i++) a.push_back(one(i * 3)); return a; }
  if (base == "vec4") { PackedVector4Array a; for (int i = 0; i < cnt; i++) a.push_back(one(i * 4)); return a; }
  Array a; for (int i = 0; i < cnt; i++) a.push_back(one(i * n)); return a;
}

// a binding drawn in Babylon rendering group 0..2: the shader's BJS_GROUND variant, in the transparent pass ordered by group
Ref<Material> CityBench::bjs_ground_material(const std::string &key, int group) {
  std::string k = key + "#g" + std::to_string(group);
  auto it = bjsMatCache_.find(k); if (it != bjsMatCache_.end()) return it->second;
  Ref<ShaderMaterial> base = bjs_material(key), sm;
  if (base.is_valid() && base->get_shader().is_valid()) {
    String sid = ((Dictionary)bjsMats_.get(String(key.c_str()), Dictionary())).get("shader", "");
    // the last ground group (2) keeps depth among its own surfaces (paint over asphalt); 0 and 1, drawn before it, never write it
    bool dw = group > -6 || arg("grounddepth", "") == "all";
    Ref<Shader> &gs = bjsGroundShaders_[std::string(sid.utf8().get_data()) + (dw ? "d" : "")];
    if (gs.is_null()) { gs.instantiate(); String c = base->get_shader()->get_code(); gs->set_code(c.replace("shader_type spatial;", dw ? "shader_type spatial;\n#define BJS_GROUND\n#define BJS_GROUND_DEPTH" : "shader_type spatial;\n#define BJS_GROUND")); }
    sm = base->duplicate(); sm->set_shader(gs); sm->set_render_priority(group); sm->set_shader_parameter("layerPush", 0.0);   // group: the priority (negative: before other transparents)
  }
  bjsMatCache_[k] = sm; return sm;
}

Ref<Material> CityBench::bjs_material(const std::string &key) {
  auto it = bjsMatCache_.find(key); if (it != bjsMatCache_.end()) return it->second;
  Ref<ShaderMaterial> sm;
  Dictionary m = bjsMats_.get(String(key.c_str()), Dictionary());
  String path = "res://bjs/" + String(m.get("shader", "")) + ".gdshader";
  if (!m.is_empty() && FileAccess::file_exists(path)) {
    Ref<Shader> sh = ResourceLoader::get_singleton()->load(path);
    if (sh.is_valid()) {
      sm.instantiate(); sm->set_shader(sh);
      Dictionary ps = m.get("params", Dictionary()); Array pk = ps.keys();
      for (int i = 0; i < pk.size(); i++) { Dictionary p = ps[pk[i]]; sm->set_shader_parameter(pk[i], bjs_value(p["type"], p["v"])); }
      Dictionary tx = m.get("tex", Dictionary()); Array tk = tx.keys();
      for (int i = 0; i < tk.size(); i++) { String id = tx[tk[i]]; Dictionary t = bjsTex_.get(id, Dictionary());
        Ref<Texture> tex = bjs_texture(id, String(t.get("file", "")).ends_with(".f32")); if (leafTex_.is_valid() && String(tk[i]) == "leafTex") tex = leafTex_; if (tex.is_valid()) sm->set_shader_parameter(tk[i], tex); }   // the leaf map is Godot's own (build_leaf_map), not the stop's capture
      bjsUsed_++;
    }
  }
  bjsMatCache_[key] = sm; return sm;
}

// ---- materials: one per Babylon material of a file, shared across files by name + shader + look ------------------------------------------
// texIx/texDir: the colour textures read back from the game (trees, plants, people), when the dump has them
CityBench::MatSet CityBench::resolve_materials(const Array &ms, const Dictionary &texIx, const std::string &texDir) {
  MatSet out; resolve_materials_step(ms, texIx, texDir, out, 0, 1e9); return out;
}
// from material `from` on, until budgetMs is spent; returns the next index (ms.size() when done)
int CityBench::resolve_materials_step(const Array &ms, const Dictionary &texIx, const std::string &texDir, MatSet &out, int from, double budgetMs) {
  uint64_t a0 = usec();
  for (int i = from; i < ms.size(); i++) {
    if (i > from && (usec() - a0) / 1000.0 > budgetMs) return i;
    Dictionary m = ms[i];
    String shader = m.get("shader", ""), mname = m.get("name", "");
    out.shader.push_back(shader);
    std::string key = std::string(mname.utf8().get_data()) + "|" + shader.utf8().get_data() + "|" + String(m.get("color", Variant())).utf8().get_data() + "|" + String(m.get("alpha", 1.0)).utf8().get_data()
      + "|" + ((bool)m.get("transp", false) ? "t" : "") + ((bool)m.get("test", false) ? "k" : "") + ((bool)m.get("back", true) ? "b" : "");
    auto hit = matCache_.find(key);
    if (hit != matCache_.end()) { out.mats.push_back(hit->second); continue; }
    Ref<Material> made; uint64_t tm = usec();
    Ref<StandardMaterial3D> s; s.instantiate();
    s->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
    s->set_roughness(0.9);
    Variant c = m["color"];
    if (c.get_type() == Variant::ARRAY) { Array a = c; s->set_albedo(Color(a[0], a[1], a[2], (double)m.get("alpha", 1.0))); }
    if ((bool)m.get("transp", false)) s->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
    else if ((bool)m.get("test", false)) s->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA_SCISSOR);
    if (!(bool)m.get("back", true)) s->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
    // --realshaders=1: a ported Babylon shader as res://shaders/<babylon shader name>.tres (cartoonStatic falls back to cartoon)
    if (real_) {
      String nm = shader == "cartoonStatic" && !FileAccess::file_exists("res://shaders/cartoonStatic.tres") ? String("cartoon") : shader;
      String path = "res://shaders/" + nm + ".tres";
      if (!nm.is_empty() && FileAccess::file_exists(path)) {
        Ref<Material> rm = ResourceLoader::get_singleton()->load(path);
        if (rm.is_valid()) { made = rm; realCount_++; }
      }
    }
    if (made.is_null() && real_ && shader.is_empty() && texIx.has(mname)) {
      Dictionary t = texIx[mname];
      Ref<Texture2D> tex = cached_texture(String::utf8(texDir.c_str()) + String(t["file"]));
      if (tex.is_valid()) {
        s->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, tex);
        s->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, false);
        if ((bool)t.get("test", false) && !(bool)t.get("blend", false)) { s->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA_SCISSOR); s->set_alpha_scissor_threshold((double)t.get("cut", 0.4)); }
        else if ((bool)t.get("blend", false)) s->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA_DEPTH_PRE_PASS);
        else s->set_transparency(BaseMaterial3D::TRANSPARENCY_DISABLED);
        texCount_++; made = s;
      }
    }
    if (made.is_null()) {
      // no texture for it: tint by the Babylon shader family so the city reads
      if (shader == "road") s->set_albedo(Color(0.42, 0.42, 0.42));
      else if (shader == "facade") s->set_albedo(Color(0.86, 0.80, 0.70));
      else if (shader == "water" || shader == "fountainWater") { s->set_albedo(Color(0.25, 0.38, 0.45, 0.85)); s->set_roughness(0.1); }
      else if (shader.begins_with("shadow")) s->set_albedo(Color(0, 0, 0, 0.25));
      else if (shader.begins_with("gnear") || shader == "pathsoft") s->set_albedo(Color(0.45, 0.55, 0.32));
      if (shader == "skyDome") { s->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED); s->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
        // first of the transparent pass, no depth: the ground layers (drawn there without depth) and everything else paint over it
        s->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA); s->set_depth_draw_mode(BaseMaterial3D::DEPTH_DRAW_DISABLED); s->set_render_priority(-128); }
      made = s;
    }
    matCache_[key] = made; out.mats.push_back(made);
    if (usec() - tm > 8000) UtilityFunctions::print("SLOWMAT ", (usec() - tm) / 1000.0, " ms ", mname, " shader ", shader);
  }
  if (fallbackMat_.is_null()) { Ref<StandardMaterial3D> s; s.instantiate(); s->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true); fallbackMat_ = s; }
  out.mats.push_back(fallbackMat_);
  if (!groundMat_.is_valid()) {
    { Ref<StandardMaterial3D> s; s.instantiate(); s->set_albedo(Color(0.50, 0.50, 0.46)); s->set_roughness(1); groundMat_ = s; }
    { Ref<StandardMaterial3D> s; s.instantiate(); s->set_albedo(Color(0.30, 0.42, 0.22)); s->set_roughness(1); s->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, false); treeMat_ = s; }
  }
  apply_ground_uniforms(out);
  return ms.size();
}

// near grass: the ground heights (R32F over the height grid) and the game's grass mask go to every gnear material
void CityBench::apply_ground_uniforms(const MatSet &ms) {
  if (!real_) return;
  for (size_t i = 0; i < ms.shader.size() && i < ms.mats.size(); i++) {
    Ref<ShaderMaterial> sm = ms.mats[i];
    if (!ms.shader[i].begins_with("gnear") || sm.is_null()) continue;
    if (std::find(gnearMats_.begin(), gnearMats_.end(), sm) == gnearMats_.end()) gnearMats_.push_back(sm);
    if (htex_.is_valid()) { sm->set_shader_parameter("uHeight", htex_); sm->set_shader_parameter("uHeightO", ho_); }
    if (mtex_.is_valid()) { sm->set_shader_parameter("uMask", mtex_); sm->set_shader_parameter("uMaskO", mo_); }
  }
}

// ---- build: Godot resources and nodes, main thread only --------------------------------------------------------------------------
void CityBench::instantiate_mesh(PreMesh &pm, const MatSet &ms, Node3D *parent, bool late, Counts &cnt) {
  const std::string &name = pm.name;
  Ref<ArrayMesh> am = pm.built; if (am.is_null()) am.instantiate();
  bool prebuilt = pm.built.is_valid(); int si = 0;
  for (auto &ps : pm.surfs) {
    if (!prebuilt) am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, ps.arr, Array(), Dictionary(), ps.flags);
    int surf = prebuilt ? si++ : am->get_surface_count() - 1;
    // ground of rendering groups 0..2 (not the sky, the skyline stand-ins or birds, which only share group 0): transparent pass, by group,
    // paint (markings) after the surfaces of its group
    bool groundish = pm.group < 3 && name.rfind("skyline", 0) != 0 && name.rfind("birds", 0) != 0 && name.rfind("aircraft", 0) != 0;
    int prio = name == "sky" ? -120 : (pm.group - 3) * 3 + (name.rfind("markings", 0) == 0 ? 1 : 0);   // the sky dome before all   // Godot draws higher render_priority later: group 0 first, other transparents (0) after
    Ref<Material> bm = ps.bjs.empty() ? Ref<Material>() : groundish && groundPass_ ? bjs_ground_material(ps.bjs, prio) : bjs_material(ps.bjs);
    am->surface_set_material(surf, bm.is_valid() ? bm : pm.isGround && !real_ ? groundMat_ : pm.isTree && !real_ ? treeMat_ : material_for(ms, ps.mat, name));
  }
  // a tree kit mesh: kept for plant_trees, never drawn where it was recorded
  if (pm.uid >= 0 && treeUids_.count(pm.uid)) { TreeKit &k = treeKit_[pm.uid]; k.mesh = am; k.world = pm.world; cnt.meshes++; return; }
  cnt.tris += pm.tris;
  // distance cut-off by family (--visrange=prefix=metres,...): Babylon only builds detail layers within 1-4 tiles, a tile here holds them all
  float visEnd = 0; for (auto &vr : visRange_) if (name.rfind(vr.first, 0) == 0) { visEnd = vr.second; break; }
  bool isBus = name == "buses", isCarkit = traffic_ && name.rfind("carkit.", 0) == 0;
  if (isBus || isCarkit || pm.isCrowd) {
    // singletons of the traffic and crowd kits: they only make sense in a file that is loaded before those are built
    if (late) { lateSkipped_++; return; }
    if (isBus) { if (traffic_ && !pm.tinst.empty()) traffic_->set_bus(am, pm.tinst); cnt.meshes++; return; }
    if (isCarkit) { if (name == "carkit.wheels") traffic_->set_wheels(am); else traffic_->add_body(am); cnt.meshes++; return; }
    if (pm.realCrowd) {
      Crowd::Real cr; cr.frames = pm.ah;
      cr.anim = ImageTexture::create_from_image(Image::create_from_data(pm.aw, pm.ah, false, Image::FORMAT_RGBAF, pm.anim));
      if (pm.hair.size()) { Ref<Image> hi = Image::create_from_data(pm.hw, pm.hh, false, Image::FORMAT_RGBA8, pm.hair); hi->generate_mipmaps(); cr.hair = ImageTexture::create_from_image(hi); }
      cr.hz = pm.hz; cr.frames = pm.frames;
      if (!pm.looks.empty()) crowd_->add_looks(pm.looks.data(), pm.thin);
      crowd_->add_variant(am, name, &cr);
    } else crowd_->add_variant(am, name);
    cnt.meshes++; return;
  }
  if (pm.thin > 0 && !pm.thinX.empty()) {
    Ref<MultiMesh> mm; mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_mesh(am);
    bool tc = !pm.tinst.empty();
    if (tc) mm->set_use_custom_data(true);   // instColor → INSTANCE_CUSTOM (the cartoon shader's per-copy paint)
    mm->set_instance_count(pm.thin);
    for (int i = 0; i < pm.thin; i++) { mm->set_instance_transform(i, pm.thinX[i]); if (tc) mm->set_instance_custom_data(i, pm.tinst[i]); }
    MultiMeshInstance3D *mi = memnew(MultiMeshInstance3D); mi->set_multimesh(mm); mi->set_transform(pm.world); parent->add_child(mi); set_layer(mi, pm.group);
    if (visEnd > 0 && name.rfind("grass", 0) != 0) { mi->set_visibility_range_end(visEnd); mi->set_visibility_range_end_margin(visEnd * 0.1f); }
    // near grass: the instances are cell indices at the origin and the shader moves them to the camera, so never cull them
    if (name.rfind("grass", 0) == 0) mm->set_custom_aabb(AABB(Vector3(-1e5, -1e3, -1e5), Vector3(2e5, 2e3, 2e5)));
    cnt.instances += pm.thin;
  } else {
    MeshInstance3D *mi = memnew(MeshInstance3D); mi->set_mesh(am); mi->set_transform(pm.world); parent->add_child(mi); set_layer(mi, pm.group);
    if (visEnd > 0) { mi->set_visibility_range_end(visEnd); mi->set_visibility_range_end_margin(visEnd * 0.1f); }
    if (name == "sky" || name.rfind("skyline:", 0) == 0) {
      followers_.push_back({mi, pm.world.origin});
      if (name == "sky") { skyRef_ = pm.world.origin; haveSkyRef_ = true; }
      mi->set_extra_cull_margin(1e5);
    }
    // Babylon's 'occluder' ground copies are colour-less depth fills (disableColorWrite); layering is done by groundLayer here, so never draw them
    if (real_ && name.find("occluder") != std::string::npos) mi->set_visible(false);
  }
  if (!pm.inst.empty()) {
    Ref<MultiMesh> mm; mm.instantiate(); mm->set_transform_format(MultiMesh::TRANSFORM_3D); mm->set_mesh(am);
    mm->set_instance_count(pm.inst.size());
    for (size_t i = 0; i < pm.inst.size(); i++) mm->set_instance_transform(i, pm.inst[i]);
    MultiMeshInstance3D *mi = memnew(MultiMeshInstance3D); mi->set_multimesh(mm); parent->add_child(mi); set_layer(mi, pm.group);
    cnt.instances += pm.inst.size();
  }
  cnt.meshes++;
}

// grass mask (<dump>.grass.png, one byte per cell, 0 none .. 4 meadow; .grass.json {x0, z0, w, h, cell}), Babylon x, z
void CityBench::setup_ground_textures(const std::string &grassJson, const std::string &grassPng) {
  if (!real_) return;
  if (!ground_.h.empty() && htex_.is_null() && !tilesMode_) {
    PackedByteArray hb; hb.resize(ground_.h.size() * 4); memcpy(hb.ptrw(), ground_.h.data(), hb.size());
    htex_ = ImageTexture::create_from_image(Image::create_from_data(ground_.nx, ground_.nz, false, Image::FORMAT_RF, hb));
    ho_ = Vector4(ground_.x0, ground_.z0, ground_.nx * ground_.cell, ground_.nz * ground_.cell);
  }
  std::ifstream gj(grassJson);
  if (gj) {
    std::string gs((std::istreambuf_iterator<char>(gj)), {}); Dictionary g = JSON::parse_string(String::utf8(gs.c_str()));
    Ref<Image> mi = Image::load_from_file(String::utf8(grassPng.c_str()));
    if (mi.is_valid() && !mi->is_empty()) {
      mi->convert(Image::FORMAT_R8); mtex_ = ImageTexture::create_from_image(mi);
      double c = g.get("cell", 1.0); mo_ = Vector4(g["x0"], g["z0"], (double)g["w"] * c, (double)g["h"] * c);
      UtilityFunctions::print("grass mask ", mi->get_width(), "x", mi->get_height());
    }
  }
}

void CityBench::load_dump(const std::string &path) {
  uint64_t t0 = Time::get_singleton()->get_ticks_msec();
  auto pf = prepare_file(path);
  if (!pf->ok) { UtilityFunctions::printerr("no dump at ", String(path.c_str())); return; }
  Dictionary texIx;
  { std::ifstream tf(path + ".tex.json"); if (tf) { std::string ts((std::istreambuf_iterator<char>(tf)), {}); texIx = JSON::parse_string(String::utf8(ts.c_str())); } }
  MatSet ms = resolve_materials(pf->d["materials"], texIx, path + ".tex/");
  Counts c;
  for (auto &pm : pf->meshes) { instantiate_mesh(pm, ms, this, false, c); gpts_.insert(gpts_.end(), pm.gpts.begin(), pm.gpts.end()); }
  meshes_ += c.meshes; instances_ += c.instances; tris_ += c.tris;
  if (!gpts_.empty()) {
    float x0 = 1e9, z0 = 1e9, x1 = -1e9, z1 = -1e9;
    for (size_t i = 0; i < gpts_.size(); i += 3) { x0 = std::min(x0, gpts_[i]); x1 = std::max(x1, gpts_[i]); z0 = std::min(z0, gpts_[i + 1]); z1 = std::max(z1, gpts_[i + 1]); }
    ground_.x0 = x0; ground_.z0 = z0; ground_.nx = (int)((x1 - x0) / ground_.cell) + 1; ground_.nz = (int)((z1 - z0) / ground_.cell) + 1;
    ground_.h.assign((size_t)ground_.nx * ground_.nz, -1e9f);
    for (size_t i = 0; i < gpts_.size(); i += 3) { float &h = ground_.h[(int)((gpts_[i + 1] - z0) / ground_.cell) * ground_.nx + (int)((gpts_[i] - x0) / ground_.cell)]; h = std::max(h, gpts_[i + 2]); }
    float last = 0; for (auto &h : ground_.h) { if (h < -1e8f) h = last; else last = h; }
    gpts_.clear(); gpts_.shrink_to_fit();
  }
  setup_ground_textures(path + ".grass.json", path + ".grass.png");
  apply_ground_uniforms(ms);
  Array cam = pf->d["cam"];
  for (int i = 0; i < cam.size(); i++) { Array c2 = cam[i]; std::vector<float> v; for (int j = 0; j < c2.size(); j++) v.push_back((double)c2[j]); cam_.push_back(v); }
  if (traffic_) traffic_->build(pf->d, this, &ground_);
  if (crowd_) crowd_->build(pf->d, this);
  load_s_ = (Time::get_singleton()->get_ticks_msec() - t0) / 1000.0;
}

// ---- tile streaming ------------------------------------------------------------------------------------------------------------------
static int64_t tile_key(int tx, int tz) { return ((int64_t)(uint32_t)tx << 32) | (uint32_t)tz; }
static int64_t far_key(int tx, int tz) { return tile_key(tx, tz) ^ ((int64_t)1 << 30); }   // the far variant's slot (tile indices never reach 2^30)

void CityBench::_bind_methods() { ClassDB::bind_method(D_METHOD("tile_job", "key"), &CityBench::tile_job); }

void CityBench::tile_job(int64_t key) {
  auto it = tiles_.find(key); if (it == tiles_.end()) return;
  auto pf = prepare_file(tileDir_ + "/" + it->second->file);
  std::lock_guard<std::mutex> lk(mu_); done_.emplace_back(key, std::move(pf));
}

void CityBench::_exit_tree() {
  // workers hold this; let them finish before the tree goes
  for (auto &kv : tiles_) if (kv.second->task >= 0) { WorkerThreadPool::get_singleton()->wait_for_task_completion(kv.second->task); kv.second->task = -1; }
}

void CityBench::load_tiles(const std::string &dir) {
  uint64_t t0 = usec(); tileDir_ = dir;
  { std::ifstream f(dir + "/index.json"); std::string s((std::istreambuf_iterator<char>(f)), {}); Dictionary ix = JSON::parse_string(String::utf8(s.c_str()));
    if (ix.is_empty()) { UtilityFunctions::printerr("no tile index at ", String(dir.c_str())); return; }
    tilesMode_ = true; tileSize_ = ix.get("tile", 200.0);
    { std::ifstream tf(dir + "/tex.json"); if (tf) { std::string ts((std::istreambuf_iterator<char>(tf)), {}); tileTexIx_ = JSON::parse_string(String::utf8(ts.c_str())); } }
    tileTexDir_ = dir + "/tex/";
    Array ts = ix["tiles"]; int mnx = 1 << 30, mnz = 1 << 30, mxx = -(1 << 30), mxz = -(1 << 30);
    for (int i = 0; i < ts.size(); i++) {
      Dictionary t = ts[i]; PackedStringArray kk = String(t["k"]).split(",");
      auto tl = std::make_unique<Tile>(); tl->tx = kk[0].to_int(); tl->tz = kk[1].to_int(); tl->file = String(t["file"]).utf8().get_data(); tl->bytes = (double)t.get("bytes", 0.0);
      mnx = std::min(mnx, tl->tx); mxx = std::max(mxx, tl->tx); mnz = std::min(mnz, tl->tz); mxz = std::max(mxz, tl->tz);
      tileList_.push_back(tl.get()); tiles_[tile_key(tl->tx, tl->tz)] = std::move(tl);
    }
    // far variants (dump-tiles --far): the tile as Babylon draws it a few rings out, shown from --far-from rings on in place of the full one
    Array fs = ix.get("far", Array()); int nf = 0;
    for (int i = 0; farFrom_ > 0 && i < fs.size(); i++) {
      Dictionary t = fs[i]; PackedStringArray kk = String(t["k"]).split(",");
      auto near = tiles_.find(tile_key(kk[0].to_int(), kk[1].to_int())); if (near == tiles_.end()) continue;
      auto tl = std::make_unique<Tile>(); tl->tx = near->second->tx; tl->tz = near->second->tz; tl->file = String(t["file"]).utf8().get_data(); tl->bytes = (double)t.get("bytes", 0.0);
      tl->far = true; tl->twin = near->second.get(); near->second->twin = tl.get();
      tileList_.push_back(tl.get()); tiles_[far_key(tl->tx, tl->tz)] = std::move(tl); nf++;
    }
    if (nf) UtilityFunctions::print("tiles: ", nf, " far variants, shown from ring ", farFrom_);
    // ground heights: one grid over the whole index extent, filled as tiles arrive (cells nobody has set read 0)
    if (!tileList_.empty()) {
      ground_.cell = 4; double w = (mxx - mnx + 1) * tileSize_, h = (mxz - mnz + 1) * tileSize_;
      while ((w / ground_.cell) * (h / ground_.cell) > 24e6) ground_.cell *= 2;
      ground_.x0 = mnx * tileSize_; ground_.z0 = mnz * tileSize_; ground_.nx = (int)(w / ground_.cell); ground_.nz = (int)(h / ground_.cell);
      ground_.h.assign((size_t)ground_.nx * ground_.nz, 0.f); ground_.filled.assign((size_t)ground_.nx * ground_.nz, 0);
    }
    setup_ground_textures(dir + "/grass.json", dir + "/grass.png");
    load_tree_meta(ix);
    // the global file (sky, distant ground, crowd and car kits, ...): loaded once, synchronously
    globalRoot_ = memnew(Node3D); add_child(globalRoot_);
    auto pf = prepare_file(dir + "/" + String(ix.get("global", "global")).utf8().get_data());
    if (pf->ok) {
      MatSet ms = resolve_materials(pf->d["materials"], tileTexIx_, tileTexDir_);
      Counts c; for (auto &pm : pf->meshes) { instantiate_mesh(pm, ms, globalRoot_, false, c); merge_ground(pm.gpts); }
      meshes_ += c.meshes; instances_ += c.instances; tris_ += c.tris;
      finish_tree_kit();
    } else UtilityFunctions::printerr("no global file in ", String(dir.c_str()));
    if (traffic_) traffic_->build(ix, this, &ground_);
    if (crowd_) crowd_->build(ix, this);
    if (!bjsDir_.empty()) setup_blobs();
  }
  load_s_ = (usec() - t0) / 1e6;
}

bool CityBench::merge_ground(const std::vector<float> &p) {
  if (!ground_.nx) return false;
  bool any = false;
  for (size_t i = 0; i + 2 < p.size(); i += 3) {
    int ci = (int)std::floor((p[i] - ground_.x0) / ground_.cell), cj = (int)std::floor((p[i + 1] - ground_.z0) / ground_.cell);
    if (ci < 0 || cj < 0 || ci >= ground_.nx || cj >= ground_.nz) continue;
    size_t k = (size_t)cj * ground_.nx + ci;
    if (!ground_.filled[k]) { ground_.filled[k] = 1; ground_.h[k] = p[i + 2]; } else ground_.h[k] = std::max(ground_.h[k], p[i + 2]);
    any = true;
  }
  if (any) gridDirty_ = true;
  return any;
}

// the height grid as the near-grass shader's R32F texture. Small maps upload the whole grid; a big map (--height-window cells square
// is the texture) uploads a window around (fx, fz), re-centred in 64-cell steps, so the cost stays ~constant instead of growing with the map
void CityBench::update_height_tex(float fx, float fz) {
  if (!real_ || !tilesMode_ || ground_.h.empty()) { gridDirty_ = false; return; }
  const int W = heightWindow_, SNAP = 64;
  bool win = (int64_t)ground_.nx * ground_.nz > (int64_t)W * W * 2;
  int wx = win ? W : ground_.nx, wz = win ? W : ground_.nz, ox = 0, oz = 0;
  if (win) {
    auto fdiv = [](int a, int b) { return (a >= 0 ? a : a - b + 1) / b; };
    ox = fdiv((int)std::floor((fx - ground_.x0) / ground_.cell) - W / 2, SNAP) * SNAP; oz = fdiv((int)std::floor((fz - ground_.z0) / ground_.cell) - W / 2, SNAP) * SNAP;
  }
  bool moved = win && (ox != winOx_ || oz != winOz_);
  if (htex_.is_valid() && !moved && !gridDirty_) return;
  gridDirty_ = false; lastHeightUpd_ = t_; winOx_ = ox; winOz_ = oz;
  uint64_t a = usec();
  PackedByteArray hb; hb.resize((int64_t)wx * wz * 4); float *dst = (float *)hb.ptrw();
  if (!win) memcpy(dst, ground_.h.data(), hb.size());
  else for (int j = 0; j < wz; j++) {
    float *row = dst + (size_t)j * wx; int gz = oz + j;
    int x0 = std::max(ox, 0), x1 = std::min(ox + wx, ground_.nx);
    if (gz < 0 || gz >= ground_.nz || x1 <= x0) { memset(row, 0, wx * 4); continue; }
    memset(row, 0, wx * 4); memcpy(row + (x0 - ox), ground_.h.data() + (size_t)gz * ground_.nx + x0, (size_t)(x1 - x0) * 4);
  }
  Ref<Image> img = Image::create_from_data(wx, wz, false, Image::FORMAT_RF, hb);
  bool first = htex_.is_null();
  if (first) htex_ = ImageTexture::create_from_image(img); else htex_->update(img);
  ho_ = Vector4(ground_.x0 + ox * ground_.cell, ground_.z0 + oz * ground_.cell, wx * ground_.cell, wz * ground_.cell);
  for (auto &m : gnearMats_) { if (first) m->set_shader_parameter("uHeight", htex_); m->set_shader_parameter("uHeightO", ho_); }
  double hm = (usec() - a) / 1000.0; heightUpdMax_ = std::max(heightUpdMax_, hm);
  if (hm > 8) UtilityFunctions::print("HEIGHTTEX t=", t_, " ", hm, " ms ", wx, "x", wz, first ? " first" : "");
}

// one tile built synchronously on the calling thread (the first tiles around the start, before streaming begins)
void CityBench::sync_tile(Tile &t) {
  uint64_t a = usec(); double keepStep = stepMax_;
  t.pre = prepare_file(tileDir_ + "/" + t.file); t.threadMs = t.pre->threadMs;
  t.state = 2; while (!finalize_step(t)) {}
  t.mainMs = (usec() - a) / 1000.0 - t.threadMs; stepMax_ = keepStep;
  UtilityFunctions::print("TILE ", t.tx, ",", t.tz, " sync prepare ", t.threadMs, " ms, build ", t.mainMs, " ms, ", t.c.meshes, " meshes, ", t.c.tris / 1e3, " k tris");
}

// one budgeted slice of main-thread work for a tile; true when the tile is complete
bool CityBench::finalize_step(Tile &t) {
  uint64_t a = usec(); bool done = false;
  if (t.state == 2) {
    // the tile's materials, a budget's worth per step (state stays 2 until all are made)
    if (!t.root) { t.root = memnew(Node3D); add_child(t.root); t.ms = MatSet(); t.matCursor = 0; }
    Array ms = t.pre->d["materials"];
    t.matCursor = resolve_materials_step(ms, tileTexIx_, tileTexDir_, t.ms, t.matCursor, budgetMs_);
    if (t.matCursor >= ms.size()) { t.state = 3; t.cursor = 0; }
    if (usec() - a > 12000) UtilityFunctions::print("SLOWSTEP materials ", (usec() - a) / 1000.0, " ms tile ", t.file.c_str());
  } else if (t.cursor < t.pre->meshes.size()) {
    PreMesh &pm = t.pre->meshes[t.cursor++];
    instantiate_mesh(pm, t.ms, t.root, true, t.c);
    if (usec() - a > 12000) UtilityFunctions::print("SLOWSTEP mesh ", (usec() - a) / 1000.0, " ms ", pm.name.c_str(), " tris ", pm.tris, " thin ", pm.thin);
    merge_ground(pm.gpts);
    PreMesh().gpts.swap(pm.gpts); pm.surfs.clear(); pm.thinX.clear(); pm.inst.clear();
  }
  if (t.state == 3 && t.cursor >= t.pre->meshes.size()) {
    if (!treeModels_.empty() && !t.far) { Array tr = t.pre->d.get("trees", Array()); t.trees.resize(tr.size()); for (int i = 0; i < tr.size(); i++) t.trees[i] = (float)(double)tr[i]; if (!t.trees.empty()) treesDirty_ = true; }
    done = true; t.state = 4; t.pre.reset(); t.ms = MatSet();
    meshes_ += t.c.meshes; instances_ += t.c.instances; tris_ += t.c.tris;
  }
  double ms = (usec() - a) / 1000.0; t.mainMs += ms; t.maxStep = std::max(t.maxStep, ms); stepMax_ = std::max(stepMax_, ms);
  return done;
}

void CityBench::start_unload(Tile &t) {
  if (t.state == 4) { meshes_ -= t.c.meshes; instances_ -= t.c.instances; tris_ -= t.c.tris; }
  if (t.root) { dying_.push_back(t.root); t.root = nullptr; }
  if (!t.trees.empty()) { t.trees.clear(); treesDirty_ = true; }
  t.pre.reset(); t.ms = MatSet(); t.state = 0; t.c = Counts(); t.cursor = 0; tilesFreed_++;
}

void CityBench::stream_update(double dt) {
  uint64_t a0 = usec();
  Vector3 cp = camera_->get_position(); float bx = cp.x, bz = -cp.z;
  int ctx = (int)std::floor(bx / tileSize_), ctz = (int)std::floor(bz / tileSize_);
  auto cheb = [&](const Tile &t) { return std::max(std::abs(t.tx - ctx), std::abs(t.tz - ctz)); };
  auto d2 = [&](const Tile &t) { double dx = (t.tx + 0.5) * tileSize_ - bx, dz = (t.tz + 0.5) * tileSize_ - bz; return dx * dx + dz * dz; };
  // which rings a tile is wanted in: the full tile to farFrom_ when it has a far twin, the far one from farFrom_ - 1 (a ring of overlap to swap in)
  auto nearMax = [&](const Tile &t) { return t.twin ? std::min(viewTiles_, farFrom_) : viewTiles_; };
  auto wantR = [&](const Tile &t) { int c = cheb(t); return t.far ? c >= farFrom_ - 1 && c <= viewTiles_ : c <= nearMax(t); };
  auto dropR = [&](const Tile &t) { int c = cheb(t); return t.far ? c > viewTiles_ + unloadExtra_ || c < farFrom_ - 1 - unloadExtra_ : c > nearMax(t) + unloadExtra_; };
  // 1. parsed tiles back from the workers
  std::vector<std::pair<int64_t, std::unique_ptr<PreFile>>> got;
  { std::lock_guard<std::mutex> lk(mu_); got.swap(done_); }
  for (auto &g : got) {
    Tile &t = *tiles_[g.first]; WorkerThreadPool::get_singleton()->wait_for_task_completion(t.task); t.task = -1; inflight_--;
    if (!g.second->ok) { t.state = 5; t.cancel = false; UtilityFunctions::printerr("tile file failed: ", String(t.file.c_str())); continue; }  // 5: never retried
    if (t.cancel || dropR(t)) { t.state = 0; t.cancel = false; discarded_++; continue; }
    t.threadMs = g.second->threadMs; t.pre = std::move(g.second); t.state = 2;
  }
  // 2. what fell out of range: cancel, discard or free
  for (Tile *t : tileList_) {
    if (t->state == 0 || t->state == 5) continue;
    bool far = dropR(*t);
    if (t->state == 1) t->cancel = far;
    else if (far) start_unload(*t);
  }
  // 3. workers: the nearest tiles inside the view first
  while (inflight_ < workers_) {
    Tile *best = nullptr; double bd = 1e30;
    for (int dz = -viewTiles_; dz <= viewTiles_; dz++) for (int dx = -viewTiles_; dx <= viewTiles_; dx++) {
      for (int64_t key : {tile_key(ctx + dx, ctz + dz), far_key(ctx + dx, ctz + dz)}) {
        auto it = tiles_.find(key); if (it == tiles_.end() || it->second->state != 0 || !wantR(*it->second)) continue;
        double d = d2(*it->second) * (it->second->far ? 0.5 : 1.0); if (d < bd) { bd = d; best = it->second.get(); }   // far ones are light: a little ahead
      }
    }
    if (!best) break;
    best->state = 1; best->cancel = false; inflight_++;
    best->task = WorkerThreadPool::get_singleton()->add_task(Callable(this, "tile_job").bind((int64_t)(best->far ? far_key(best->tx, best->tz) : tile_key(best->tx, best->tz))), false, "tile");
  }
  // 4. main-thread work within the budget: retire dying nodes, then build the nearest parsed tile
  while ((usec() - a0) / 1000.0 < budgetMs_) {
    if (!dying_.empty()) {
      Node3D *r = dying_.back();
      for (int n = 0; n < 40 && r->get_child_count() > 0; n++) { Node *c = r->get_child(r->get_child_count() - 1); r->remove_child(c); memdelete(c); }
      if (r->get_child_count() == 0) { remove_child(r); memdelete(r); dying_.pop_back(); }
      continue;
    }
    Tile *best = nullptr; double bd = 1e30;
    for (Tile *t : tileList_) if (t->state == 2 || t->state == 3) { double d = d2(*t) - (t->state == 3 ? 1e12 : 0); if (d < bd) { bd = d; best = t; } }
    if (!best) break;
    if (finalize_step(*best)) {
      tileMs_.push_back({ best->threadMs, best->mainMs }); tileMainMax_ = std::max(tileMainMax_, best->mainMs);
      UtilityFunctions::print("TILE ", best->tx, ",", best->tz, " thread ", best->threadMs, " ms, main ", best->mainMs, " ms (worst step ", best->maxStep, "), ", best->c.meshes, " meshes, ", best->c.tris / 1e3, " k tris");
    }
  }
  // full or far: the full tile once built and inside farFrom_, else the far one when built
  for (Tile *f : tileList_) if (f->far) {
    Tile *n = f->twin; bool nearOk = n->root && n->state == 4 && cheb(*n) < farFrom_, farOk = f->root && f->state == 4;
    if (n->root) n->root->set_visible(nearOk || !farOk);
    if (f->root) f->root->set_visible(farOk && !nearOk);
  }
  if (t_ - lastHeightUpd_ > heightIntervalS_ && inflight_ == 0) update_height_tex(bx, bz);
  else if (!gridDirty_) update_height_tex(bx, bz);  // window re-centre only
  double ms = (usec() - a0) / 1000.0; streamMax_ = std::max(streamMax_, ms);
  if (t_ > streamFrom_) { streamFrames_++; worstFrame_ = std::max(worstFrame_, dt * 1000); if (dt > 0.0334) hitch33_++; if (dt > 0.05) { hitch50_++; UtilityFunctions::print("HITCH t=", t_, " frame ", dt * 1000, " ms, previous stream_update ", lastStreamMs_, " ms, tiles loading ", inflight_); } }
  lastStreamMs_ = ms;
}

// route position at distance s along the polyline (ping-pong or wrapped), and the unit heading
void CityBench::route_pose(double s, float &x, float &z, float &fx, float &fz) const {
  double L = routeLen_, u = routePing_ ? std::fmod(s, 2 * L) : std::fmod(s, L); int dir = 1;
  if (routePing_ && u > L) { u = 2 * L - u; dir = -1; }
  double acc = 0; x = route_.back().x; z = route_.back().y; fx = 0; fz = 1;
  for (size_t i = 0; i + 1 < route_.size(); i++) {
    Vector2 a = route_[i], b = route_[i + 1]; double sl = (b - a).length();
    if (u <= acc + sl || i + 2 == route_.size()) { double f = sl > 0 ? std::clamp((u - acc) / sl, 0.0, 1.0) : 0; x = a.x + (b.x - a.x) * f; z = a.y + (b.y - a.y) * f; if (sl > 0) { fx = (b.x - a.x) / sl * dir; fz = (b.y - a.y) / sl * dir; } return; }
    acc += sl;
  }
}


// --view: placed again once the tiles under the eye and the target have loaded (until then the height grid reads 0 there)
void CityBench::apply_view() {
  String v = viewArg_.c_str(); if (v.is_empty()) return;
  PackedFloat64Array a = v.split_floats(","); if (a.size() != 5) return;
  Vector3 eye(a[0], ground_.at(a[0], a[1]) + a[2], -a[1]), at(a[3], ground_.at(a[3], a[4]), -a[4]);
  // --viewy=eyeY,targetY: absolute heights (compare-view passes the game's camera, which stands on terrain.heightAt)
  std::string vy = arg("viewy", ""); size_t c = vy.find(',');
  if (c != std::string::npos) { eye.y = std::stod(vy.substr(0, c)); at.y = std::stod(vy.substr(c + 1)); }
  viewPending_ = c == std::string::npos && !(ground_.has(a[0], a[1]) && ground_.has(a[3], a[4]));
  camera_->set_position(eye); camera_->look_at(at, Vector3(0, 1, 0)); if (!cam_.empty()) camera_->set_fov(cam_[0][10] * 180.0 / Math_PI);
  camMode_ = 1; Vector3 f = (at - eye).normalized(); yaw_ = std::atan2(-f.x, -f.z); pitch_ = std::asin(std::clamp(f.y, -1.0f, 1.0f));
}

void CityBench::_ready() {
  if (Engine::get_singleton()->is_editor_hint()) return;
  secs_ = std::stod(arg("secs", "30")); warm_ = std::stod(arg("warm", "5")); orbit_ = arg("orbit", "") == "1";
  label_ = arg("label", "godot");
  if (arg("vsync", "0") == "0") DisplayServer::get_singleton()->window_set_vsync_mode(DisplayServer::VSYNC_DISABLED);
  Engine::get_singleton()->set_max_fps(0);
  std::string sk = arg("skip", ""); size_t p = 0;
  while (p <= sk.size()) { size_t q = sk.find(',', p); if (q == std::string::npos) q = sk.size(); skip_.push_back(sk.substr(p, q - p)); p = q + 1; }
  // tile mode: the game's moving pools frozen at their capture positions (shadow blobs under cars and people, buses) — Godot runs its own traffic
  if (!arg("tiles", "").empty() && arg("tilepools", "0") != "1") {
    skip_.push_back("blobs");   // buses: only global holds them (the bus kit), tiles load them late and skip them
    // Godot's own traffic and crowd replace the game's moving pools, which a tile holds frozen at the export
    if (std::stod(arg("traffic", "0")) > 0) for (const char *p : {"cars", "bikes"}) skipExact_.insert(p);
    if (std::stod(arg("crowd", "0")) > 0) { for (const char *p : {"people", "heads", "hairs", "arms", "legs"}) skipExact_.insert(p); skip_.push_back("twoWheelRider"); }
  }
  double dens = std::stod(arg("traffic", "0"));
  double cd = std::stod(arg("crowd", "0"));
  if (cd > 0) crowd_ = std::make_unique<Crowd>(cd, std::stod(arg("crowdrange", "150")));
  if (dens > 0) traffic_ = std::make_unique<Traffic>(dens, std::stod(arg("range", "230")));

  bool real_arg = arg("realshaders", "0") == "1";
  WorldEnvironment *we = memnew(WorldEnvironment); Ref<Environment> env; env.instantiate();
  env->set_background(Environment::BG_COLOR); env->set_bg_color(Color(0.62, 0.75, 0.9));
  env->set_ambient_source(Environment::AMBIENT_SOURCE_COLOR); env->set_ambient_light_color(Color(0.55, 0.58, 0.62));
  // fog: the ported shaders draw the game's own, so Godot's would be a second layer (it covers unshaded materials too)
  env->set_fog_enabled(arg("fog", real_arg ? "0" : "1") == "1"); env->set_fog_density(0.0015);
  // --post=1: the JS build's finishing passes (render/post.ts, grade.ts): bloom of the bright parts only (threshold 0.72
  // display = ~0.49 linear, strength 0.32), FXAA, and the colour grade as a full-screen canvas pass
  if (arg("post", "0") == "1") {
    env->set_glow_enabled(true); env->set_glow_blend_mode(Environment::GLOW_BLEND_MODE_ADDITIVE);
    env->set_glow_intensity(std::stod(arg("bloom", "0.32"))); env->set_glow_bloom(0.0); env->set_glow_hdr_bleed_threshold(0.49);
    get_viewport()->set_screen_space_aa(Viewport::SCREEN_SPACE_AA_FXAA);
    Ref<Shader> gs = ResourceLoader::get_singleton()->load("res://shaders/grade.gdshader");
    if (gs.is_valid() && arg("grade", "1") == "1") {
      CanvasLayer *gl = memnew(CanvasLayer); gl->set_layer(-1); add_child(gl);
      ColorRect *r = memnew(ColorRect); r->set_anchors_preset(Control::PRESET_FULL_RECT); r->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
      Ref<ShaderMaterial> gm; gm.instantiate(); gm->set_shader(gs); r->set_material(gm); gl->add_child(r);
    }
  }
  we->set_environment(env); add_child(we);
  DirectionalLight3D *sun = memnew(DirectionalLight3D);
  sun->set_rotation_degrees(Vector3(-50, 35, 0)); sun->set_shadow(arg("shadows", "0") == "1");
  sun->set_param(Light3D::PARAM_SHADOW_MAX_DISTANCE, 150);
  add_child(sun);
  camera_ = memnew(Camera3D); camera_->set_near(0.3); camera_->set_far(6000); camera_->set_keep_aspect_mode(Camera3D::KEEP_HEIGHT);
  add_child(camera_); camera_->make_current();

  demo_ = arg("demo", "") == "1";
  { std::string ks = arg("keys", ""); size_t p0 = 0;
    while (p0 < ks.size()) { size_t q = ks.find(',', p0); if (q == std::string::npos) q = ks.size(); std::string it = ks.substr(p0, q - p0); p0 = q + 1;
      size_t at = it.find('@'); if (at == std::string::npos) continue; char c = toupper(it[0]); double a = std::stod(it.substr(at + 1)), b = a + 0.15; size_t dash = it.find('-', at); if (dash != std::string::npos) b = std::stod(it.substr(dash + 1));
      keys_.push_back({ (int)c, a, b, false }); } }
  camMode_ = std::stoi(arg("cam", "0")); chase_ = std::stoi(arg("car", "0"));
  if (demo_) {
    CanvasLayer *cl = memnew(CanvasLayer); add_child(cl);
    hud_ = memnew(Label); hud_->set_position(Vector2(12, 8));
    Ref<LabelSettings> ls; ls.instantiate(); ls->set_font_size(18); ls->set_outline_size(4); ls->set_outline_color(Color(0, 0, 0)); hud_->set_label_settings(ls);
    cl->add_child(hud_);
  }
  real_ = arg("realshaders", "0") == "1";
  groundPass_ = arg("groundpass", "1") == "1";
  splitTris_ = std::stoi(arg("split", "30000"));
  workerMesh_ = arg("workermesh", "1") == "1";
  { std::string vr = arg("visrange", "street=320,cafeDiner=220,terraces=260,LOD0=160,LOD1=420,markings=450,signs=260,words=200,plaques=160,affiches=220,roadsigns=260,critter=150,shadow:trees=320,lamp=420,retaining=500");
    size_t p = 0; while (!vr.empty() && p <= vr.size()) { size_t q = vr.find(',', p); if (q == std::string::npos) q = vr.size(); std::string e = vr.substr(p, q - p); size_t eq = e.find('=');
      if (eq != std::string::npos) visRange_.push_back({e.substr(0, eq), std::stof(e.substr(eq + 1))}); p = q + 1; } }   // --split=0: keep meshes whole
  // the hand-made shaders (res://shaders/*.tres) loaded once up front, not on the first tile that uses one
  if (arg("prewarm", "1") == "1" && arg("realshaders", "0") == "1") {
    uint64_t a = usec(); PackedStringArray fs = DirAccess::get_files_at("res://shaders"); int n = 0;
    for (int i = 0; i < fs.size(); i++) if (fs[i].ends_with(".tres")) { prewarmed_.push_back(ResourceLoader::get_singleton()->load("res://shaders/" + fs[i])); n++; }
    UtilityFunctions::print("prewarm: ", n, " hand shaders in ", (usec() - a) / 1000.0, " ms");
  }
  { std::string bj = arg("bjs", ""); if (!bj.empty()) load_bjs(bj);
    std::string nb = arg("nobjs", ""); size_t p = 0; while (!nb.empty() && p <= nb.size()) { size_t q = nb.find(',', p); if (q == std::string::npos) q = nb.size(); nobjs_.push_back(nb.substr(p, q - p)); p = q + 1; } }
  std::string tdir = arg("tiles", "");
  if (!tdir.empty()) {
    if (tdir[0] == '~') tdir = std::string(getenv("HOME") ? getenv("HOME") : "") + tdir.substr(1);
    viewTiles_ = std::stoi(arg("view-tiles", "3")); unloadExtra_ = std::stoi(arg("unload-extra", "1")); workers_ = std::stoi(arg("tile-workers", "2"));
    farFrom_ = std::stoi(arg("far-from", "3"));   // 0: never use far variants
    budgetMs_ = std::stod(arg("tile-budget-ms", "4")); preloadR_ = std::stoi(arg("preload", "1")); heightIntervalS_ = std::stod(arg("height-interval", "1")); heightWindow_ = std::stoi(arg("height-window", "1024"));
    routeSpeed_ = std::stod(arg("route-speed", "8")); routeEye_ = std::stod(arg("route-eye", "2.5")); routePing_ = arg("route-mode", "pingpong") != "loop";
    streamFrom_ = std::stod(arg("stream-from", "1"));
    { String rs = arg("route", "").c_str(); PackedStringArray pts = rs.split(";");
      for (int i = 0; i < pts.size(); i++) { PackedFloat64Array xy = pts[i].split_floats(","); if (xy.size() == 2) route_.push_back(Vector2(xy[0], xy[1])); }
      for (size_t i = 0; i + 1 < route_.size(); i++) routeLen_ += (route_[i + 1] - route_[i]).length();
      if (route_.size() < 2 || routeLen_ <= 0) route_.clear(); }
    load_tiles(tdir);
    camera_->set_fov(1.02 * 180.0 / Math_PI);
    // start at the route's first point (or --view, else the index centre) and build the tiles around it before the first frame
    Vector2 st = route_.empty() ? Vector2(0, 0) : route_[0];
    if (route_.empty()) { std::ifstream f(tdir + "/index.json"); std::string s((std::istreambuf_iterator<char>(f)), {}); Dictionary ix = JSON::parse_string(String::utf8(s.c_str())); Array c = ix.get("center", Array()); if (c.size() >= 2) st = Vector2((double)c[0], (double)c[1]); }
    int stx = (int)std::floor(st.x / tileSize_), stz = (int)std::floor(st.y / tileSize_);
    for (int dz = -preloadR_; dz <= preloadR_; dz++) for (int dx = -preloadR_; dx <= preloadR_; dx++) { auto it = tiles_.find(tile_key(stx + dx, stz + dz)); if (it != tiles_.end() && it->second->state == 0) sync_tile(*it->second); }
    update_height_tex(st.x, st.y);
    camMode_ = route_.empty() ? 1 : 3;
    Vector3 pos(st.x, ground_.at(st.x, st.y) + routeEye_, -st.y); camera_->set_position(pos);
    if (!route_.empty()) { float x, z, fx, fz; route_pose(0, x, z, fx, fz); routeFwd_ = Vector3(fx, 0, -fz); camera_->look_at(pos + routeFwd_, Vector3(0, 1, 0)); }
    else { yaw_ = 0; pitch_ = 0; }
  } else load_dump(arg("dump", "../../godot-tools/dump/louvre"));
  // start at the recorded camera's first point, so traffic and crowd populate around it in every camera mode
  if (!cam_.empty()) { auto &c = cam_[0]; Vector3 pos(c[1], c[2], -c[3]); camera_->set_position(pos); camera_->look_at(pos + Vector3(c[4], c[5], -c[6]), Vector3(0, 1, 0)); }
  // --view=fx,fz,h,tx,tz (Babylon x, z, like tools/look-at.ts --from/--at): eye h metres above the ground at (fx, fz),
  // looking at the ground at (tx, tz); free-fly from there
  viewArg_ = arg("view", ""); apply_view();
  { std::string rp = arg("rider", std::string(getenv("HOME") ? getenv("HOME") : "") + "/godot-tools/dump/rider"); if (rp != "0") { rider_ = std::make_unique<RiderView>(); if (!rider_->load(rp, this)) rider_.reset(); } }
  if (hud_ && arg("hud", "1") == "0") hud_->set_visible(false);
  if (real_) UtilityFunctions::print("real shaders on ", realCount_, " materials, textures on ", texCount_);
  if (!bjsDir_.empty()) UtilityFunctions::print("bjs: game shaders on ", bjsUsed_, " materials");
  if (tilesMode_) UtilityFunctions::print("tiles: ", (int64_t)tileList_.size(), " in index, view ", viewTiles_, ", budget ", budgetMs_, " ms, workers ", workers_);
  RenderingServer::get_singleton()->viewport_set_measure_render_time(get_viewport()->get_viewport_rid(), true);
  UtilityFunctions::print("loaded ", meshes_, " meshes, ", instances_, " instances, ", tris_ / 1e6, " M tris in ", load_s_, " s");
}

void CityBench::_process(double dt) {
  if (Engine::get_singleton()->is_editor_hint() || !camera_) return;
  t_ += dt;
  if (viewPending_ && camMode_ == 1) apply_view();
  if (!treeQueue_.empty()) upload_trees();
  if (leafTex_.is_valid()) { Vector3 c = camera_->get_global_position(); Vector2 e(c.x, -c.z); if (leafDirty_ || e.distance_to(leafAt_) > LEAF_MOVE_M) build_leaf_map(e.x, e.y); }
  if (!treeKit_.empty()) { Vector3 c = camera_->get_global_position(); Vector2 e(c.x, -c.z);
    if (treesDirty_ || e.distance_to(treesAt_) > TREE_REPLANT_M) { uint64_t a = usec(); double tc0 = thread_ms(); plant_trees(e.x, e.y); double tm = (usec() - a) / 1000.0; treesMs_ = std::max(treesMs_, tm); if (tm > 4) UtilityFunctions::print("SLOWTREES ", tm, " ms ", treesShown_, " trees, upload ", treesUpMs_, " ms for ", treesUps_, " meshes, thread cpu ", thread_ms() - tc0); } }
  double tc = thread_ms(), thr = tc - last_cpu_; last_cpu_ = tc;
  double pc = proc_cpu_ms(), pall = pc - last_proc_; last_proc_ = pc;
  if (haveSkyRef_ && camera_) { Vector3 c = camera_->get_global_position(); for (auto &f : followers_) if (f.n) f.n->set_position(c + (f.at - skyRef_)); }
  if (!bjsDir_.empty()) {  // the translated shaders' camera and clock (Babylon frame; the camera as left by the previous frame)
    Vector3 c = camera_->get_global_position(); RenderingServer *rs = RenderingServer::get_singleton();
    rs->global_shader_parameter_set("bjs_eye", Vector3(c.x, c.y, -c.z)); rs->global_shader_parameter_set("bjs_time", t_);
  }
  // camera: replay the Babylon path (looped), or orbit at its first point
  if (camMode_ == 1) {  // free fly: WASD QE, right-drag to look, shift fast
    Input *in = Input::get_singleton(); float sp = (in->is_key_pressed(KEY_SHIFT) ? 60 : 15) * dt;
    Basis b = Basis(Vector3(0, 1, 0), yaw_) * Basis(Vector3(1, 0, 0), pitch_);
    Vector3 mv = b.xform(Vector3((in->is_key_pressed(KEY_D) ? 1 : 0) - (in->is_key_pressed(KEY_A) ? 1 : 0), (in->is_key_pressed(KEY_E) ? 1 : 0) - (in->is_key_pressed(KEY_Q) ? 1 : 0), (in->is_key_pressed(KEY_S) ? 1 : 0) - (in->is_key_pressed(KEY_W) ? 1 : 0)));
    camera_->set_position(camera_->get_position() + mv * sp); camera_->set_basis(b);
  } else if (camMode_ == 3 && !route_.empty()) {  // tile streaming: fly the --route at eye height, looking ahead
    routeS_ += routeSpeed_ * dt;
    float x, z, fx, fz; route_pose(routeS_, x, z, fx, fz);
    // the heading is the segment direction, filtered so a ping-pong turn-around swings round instead of snapping
    Vector3 want(fx, 0, -fz);
    routeFwd_ = routeFwd_.lerp(want, std::min(1.0, dt * 3)).normalized();
    float gy = ground_.has(x, z) ? ground_.at(x, z) : routeY_ - routeEye_;
    if (!routeYInit_) { routeY_ = gy + routeEye_; routeYInit_ = true; } else routeY_ += (gy + routeEye_ - routeY_) * std::min(1.0, dt * 6);
    Vector3 p(x, routeY_, -z); camera_->set_position(p); camera_->look_at(p + routeFwd_, Vector3(0, 1, 0));
  } else if (camMode_ == 2 && traffic_) {  // chase a car
    float x, y, z, h;
    if (traffic_->car(chase_, x, y, z, h)) { Vector3 c(x, y, -z), fwd(std::sin(h), 0, -std::cos(h)); Vector3 want = c - fwd * 9 + Vector3(0, 3.5, 0);
      camera_->set_position(camera_->get_position().lerp(want, std::min(1.0, dt * 4))); camera_->look_at(c + Vector3(0, 1.2, 0) + fwd * 4, Vector3(0, 1, 0)); }
  } else if (!cam_.empty()) {
    double T = cam_.back()[0] / 1000.0, tt = std::fmod(t_, std::max(T, 0.001)) * 1000.0;
    size_t i = 0; while (i + 1 < cam_.size() && cam_[i + 1][0] < tt) i++;
    auto &c = cam_[orbit_ ? 0 : i];
    Vector3 pos(c[1], c[2], -c[3]), fwd(c[4], c[5], -c[6]), up(c[7], c[8], -c[9]);
    if (orbit_) fwd = fwd.rotated(Vector3(0, 1, 0), t_ * 0.6);
    camera_->set_position(pos);
    camera_->look_at(pos + fwd, up);
    camera_->set_fov(c[10] * 180.0 / Math_PI);
  }
  if (tilesMode_) stream_update(dt);
  if (rider_) { rider_->set_visible(camMode_ != 2 && !orbit_); if (camMode_ != 2 && !orbit_) rider_->follow(dt, camera_->get_position(), -camera_->get_global_transform().basis.get_column(2), ground_); }
  double sim = 0;
  if (traffic_) { uint64_t a = Time::get_singleton()->get_ticks_usec(); Vector3 cp = camera_->get_position(); traffic_->update(dt, cp.x, -cp.z); sim = (Time::get_singleton()->get_ticks_usec() - a) / 1000.0; }
  double csim = 0;
  if (crowd_) { Vector3 cp = camera_->get_position(); uint64_t a = Time::get_singleton()->get_ticks_usec(); crowd_->update(dt, cp.x, -cp.z); csim = (Time::get_singleton()->get_ticks_usec() - a) / 1000.0; }
  if (blobMM_.is_valid()) { Vector3 cp = camera_->get_position(); update_blobs(cp.x, -cp.z); }
  if (demo_ && !keys_.empty()) {
    for (auto &k : keys_) {
      bool down = t_ >= k.at && t_ < k.until, was = k.down;
      if (down != was) { Ref<InputEventKey> ev; ev.instantiate(); ev->set_keycode((Key)k.code); ev->set_physical_keycode((Key)k.code); ev->set_pressed(down); Input::get_singleton()->parse_input_event(ev); k.down = down; }
    }
  }
  if (demo_) {
    RenderingServer *rs = RenderingServer::get_singleton();
    win_dt_.push_back(dt * 1000); win_gpu_.push_back(rs->viewport_get_measured_render_time_gpu(get_viewport()->get_viewport_rid())); win_cpu_.push_back(thr);
    hudT_ += dt;
    if (hudT_ > 0.5 && hud_) {
      auto avg = [](std::vector<double> &v) { double a = 0; for (double x : v) a += x; return v.empty() ? 0 : a / v.size(); };
      char b[512]; double c = avg(win_cpu_), g = avg(win_gpu_);
      snprintf(b, sizeof b, "Godot 4.8 C++ spike  |  %.0f fps (vsync)  |  main-thread CPU %.1f ms  GPU %.1f ms (%s)\n%d draws  %.2f M prims  |  %d cars, sim %.2f ms  |  %d walkers, sim %.2f ms\n[1] replay Babylon camera  [2] free fly (WASD QE, right-drag, shift)  [3] chase a car  [N] next car",
        1000.0 / std::max(0.1, avg(win_dt_)), c, g, real_ ? "ported game shaders" : "stand-in materials", (int)rs->get_rendering_info(RenderingServer::RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME),
        rs->get_rendering_info(RenderingServer::RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME) / 1e6, traffic_ ? traffic_->count() : 0, sim, crowd_ ? crowd_->count() : 0, csim);
      hud_->set_text(String::utf8(b)); hudT_ = 0;
      // --demoshot=<png> --shotat=<s> [--shotcam=0|1|2]: one screenshot with the HUD, for the report
      std::string ds = arg("demoshot", "");
      if (!ds.empty() && t_ > std::stod(arg("shotat", "10")) && !shotDone_) { shotDone_ = true; get_viewport()->get_texture()->get_image()->save_png(String(ds.c_str())); if (arg("shotquit", "1") == "1") get_tree()->quit(); } win_dt_.clear(); win_gpu_.clear(); win_cpu_.clear();
    }
    return;
  }
  if (t_ < warm_) return;
  RenderingServer *rs = RenderingServer::get_singleton();
  RID vp = get_viewport()->get_viewport_rid();
  frame_ms_.push_back(dt * 1000);
  double rcpu = rs->viewport_get_measured_render_time_cpu(vp) + rs->get_frame_setup_time_cpu();
  cpu_ms_.push_back(rcpu);
  proc_ms_.push_back(thr); all_ms_.push_back(pall);
  gpu_ms_.push_back(rs->viewport_get_measured_render_time_gpu(vp));
  draws_.push_back(rs->get_rendering_info(RenderingServer::RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME));
  prims_.push_back(rs->get_rendering_info(RenderingServer::RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME));
  objs_.push_back(rs->get_rendering_info(RenderingServer::RENDERING_INFO_TOTAL_OBJECTS_IN_FRAME));
  sim_ms_.push_back(sim); crowd_ms_.push_back(csim);
  if (t_ >= warm_ + secs_) {
    auto med = [](std::vector<double> v) { if (v.empty()) return 0.0; std::sort(v.begin(), v.end()); return v[v.size() / 2]; };
    auto pct = [](std::vector<double> v, double p) { if (v.empty()) return 0.0; std::sort(v.begin(), v.end()); return v[std::min(v.size() - 1, (size_t)(v.size() * p))]; };
    double fps = frame_ms_.size() / secs_;
    Vector2i sz = get_viewport()->get_visible_rect().size;
    char buf[1024];
    snprintf(buf, sizeof buf, "GODOT_RESULT {\"label\":\"%s\",\"fps\":%.1f,\"p50\":%.2f,\"p95\":%.2f,\"p99\":%.2f,\"renderCpu\":%.2f,\"mainThreadCpu\":%.2f,\"allThreadsCpu\":%.2f,\"potentialFps\":%.0f,\"gpu\":%.2f,\"sim\":%.3f,\"draws\":%.0f,\"objects\":%.0f,\"prims\":%.0f,\"meshes\":%d,\"instances\":%d,\"tris\":%.0f,\"load\":%.1f,\"vp\":\"%dx%d\",\"cars\":%d,\"walkers\":%d,\"crowdSim\":%.3f}",
      label_.c_str(), fps, med(frame_ms_), pct(frame_ms_, .95), pct(frame_ms_, .99), med(cpu_ms_), med(proc_ms_), med(all_ms_), 1000.0 / std::max({med(proc_ms_), med(gpu_ms_), 0.1}), med(gpu_ms_), med(sim_ms_), med(draws_), med(objs_), med(prims_), meshes_, instances_, tris_, load_s_, sz.x, sz.y, traffic_ ? traffic_->count() : 0, crowd_ ? crowd_->count() : 0, med(crowd_ms_));
    UtilityFunctions::print(buf);
    if (tilesMode_) {
      double ta = 0, tm = 0, tam = 0, tmm = 0; for (auto &p : tileMs_) { ta += p.first; tm += p.second; tam = std::max(tam, p.first); tmm = std::max(tmm, p.second); }
      int n = tileMs_.size(), loaded = 0; for (Tile *tl : tileList_) if (tl->state == 4) loaded++;
      snprintf(buf, sizeof buf, "GODOT_TILES {\"view\":%d,\"budgetMs\":%.1f,\"workers\":%d,\"streamed\":%d,\"loaded\":%d,\"freed\":%d,\"discarded\":%d,\"threadAvg\":%.1f,\"threadMax\":%.1f,\"mainAvg\":%.1f,\"mainMax\":%.1f,\"worstStep\":%.2f,\"streamUpdMax\":%.2f,\"heightTexMax\":%.2f,\"worstFrame\":%.1f,\"hitch33\":%d,\"hitch50\":%d,\"frames\":%d,\"lateKitSkipped\":%d}",
        viewTiles_, budgetMs_, workers_, n, loaded, tilesFreed_, discarded_, n ? ta / n : 0, tam, n ? tm / n : 0, tmm, stepMax_, streamMax_, heightUpdMax_, worstFrame_, hitch33_, hitch50_, streamFrames_, lateSkipped_);
      UtilityFunctions::print(buf);
    }
    std::string shot = arg("shot", "");
    if (!shot.empty()) {
      get_viewport()->get_texture()->get_image()->save_png(String(shot.c_str()));
      // the pose as a --view (Babylon x,z,eye height,target x,z) for tools/babylon-shot.mjs
      Vector3 c = camera_->get_global_position(), f = -camera_->get_global_transform().basis.get_column(2);
      UtilityFunctions::print("SHOTVIEW ", c.x, ",", -c.z, ",", c.y - ground_.at(c.x, -c.z), ",", c.x + f.x * 25, ",", -(c.z + f.z * 25));
    }
    get_tree()->quit();
  }
}

void CityBench::_unhandled_input(const Ref<InputEvent> &e) {
  if (!demo_) return;
  Ref<InputEventKey> k = e;
  if (k.is_valid() && k->is_pressed() && !k->is_echo()) {
    Key c = k->get_keycode();
    if (c == KEY_1) camMode_ = tilesMode_ ? (route_.empty() ? 1 : 3) : 0;
    if (c == KEY_2) { camMode_ = 1; Vector3 f = -camera_->get_global_transform().basis.get_column(2); yaw_ = std::atan2(-f.x, -f.z); pitch_ = std::asin(std::clamp(f.y, -1.0f, 1.0f)); }
    if (c == KEY_3 && traffic_) camMode_ = 2;
    if (c == KEY_N) chase_++;
    if (c == KEY_ESCAPE) get_tree()->quit();
  }
  Ref<InputEventMouseMotion> m = e;
  if (m.is_valid() && camMode_ == 1 && (m->get_button_mask() & MOUSE_BUTTON_MASK_RIGHT)) {
    yaw_ -= m->get_relative().x * 0.004f; pitch_ = std::clamp(pitch_ - m->get_relative().y * 0.004f, -1.5f, 1.5f);
  }
}


// ---- trees (dump-tiles: the kit in global, plantings per tile), tiered as src/render/vegetation.ts plant() ----------------------------------
// the game's constants (vegetation.ts): full model within NEAR_LOD, its LOD1 to 2.5x that, LOD2 beyond; in a grove the radii close in
// so only the nearest MAX_FULL keep the full model and MAX_LIGHT the middle one; past FAR_CROWN (cities with farCrowns) a 36-triangle crown
static const float TREE_NEAR_LOD = 90, TREE_MID_MUL = 2.5f, TREE_FAR_CROWN = 350; static const int TREE_MAX_FULL = 50, TREE_MAX_LIGHT = 300;

void CityBench::load_tree_meta(const Dictionary &ix) {
  Variant tv = ix.get("trees", Variant()); if (tv.get_type() != Variant::DICTIONARY || arg("trees", "1") == "0") return;
  Dictionary tm = tv; Array ms = tm.get("models", Array());
  for (int i = 0; i < ms.size(); i++) {
    Dictionary m = ms[i]; TreeModel md; md.top = (double)m.get("top", 1.0); Variant ft = m.get("farTop", Variant());
    md.farTop = ft.get_type() == Variant::NIL ? md.top : (float)(double)ft; md.palm = m.get("palm", false);
    const char *tn[3] = {"parts", "far", "farther"};
    for (int k = 0; k < 3; k++) { Array a = m.get(tn[k], Array()); for (int j = 0; j < a.size(); j++) { int64_t u = (int64_t)a[j]; md.tier[k].push_back(u); treeUids_.insert(u); } }
    treeModels_.push_back(md);
  }
  Variant cu = tm.get("crown", Variant()); if (cu.get_type() != Variant::NIL) { crownUid_ = (int64_t)cu; treeUids_.insert(crownUid_); }
  farCrowns_ = tm.get("farCrowns", false);
  treeStride_ = (int)tm.get("stride", 17);
  { Dictionary fs = tm.get("forms", Dictionary()); Array fk = fs.keys();
    for (int i = 0; i < fk.size(); i++) { Dictionary f = fs[fk[i]]; int code = String(fk[i]).to_int(); std::string nm = String(f.get("name", "")).utf8().get_data();
      auto fl = LEAF_FALL.find(nm); treeForms_[code] = {(float)(double)f.get("crown", 0.3), fl == LEAF_FALL.end() ? 0.6f : fl->second}; } }
  if (treeStride_ >= 20) {   // the leaf map (render/leaf-map.ts) from the plantings: one wrapping 128 x 128 texture of fallen leaves round the eye
    leafImg_ = Image::create_empty(LEAF_CELLS, LEAF_CELLS, true, Image::FORMAT_L8); leafTex_ = ImageTexture::create_from_image(leafImg_); }
  UtilityFunctions::print("trees: ", (int)treeModels_.size(), " models, ", (int)treeUids_.size(), " kit meshes");
}

void CityBench::finish_tree_kit() {
  for (auto &[u, k] : treeKit_) {
    k.mm.instantiate(); k.mm->set_transform_format(MultiMesh::TRANSFORM_3D); k.mm->set_mesh(k.mesh); k.mm->set_instance_count(0);
    k.mm->set_custom_aabb(AABB(Vector3(-1e5, -1e3, -1e5), Vector3(2e5, 2e3, 2e5)));   // no AABB pass over the instances at each replant (they span the loaded area anyway)
    k.mi = memnew(MultiMeshInstance3D); k.mi->set_multimesh(k.mm); k.mi->set_transform(k.world); globalRoot_->add_child(k.mi); set_layer(k.mi, 3);
  }
  if (treeKit_.empty()) treeModels_.clear();
}

void CityBench::plant_trees(float ex, float ez) {
  if (treesDirty_) leafDirty_ = true;
  treesDirty_ = false; treesAt_ = Vector2(ex, ez);
  // the tiles whose trees Babylon would have planted: the loaded full tiles (a far stand-in has none)
  std::vector<const std::vector<float> *> src;
  for (Tile *t : tileList_) if (!t->far && t->state == 4 && !t->trees.empty()) src.push_back(&t->trees);
  float nearR = TREE_NEAR_LOD, midR = TREE_MID_MUL * TREE_NEAR_LOD;
  { std::vector<float> near;
    for (auto *v : src) for (size_t i = 0; i + 16 < v->size(); i += treeStride_) { float d = std::hypot((*v)[i + 13] - ex, (*v)[i + 15] - ez); if (d < midR) near.push_back(d); }
    if ((int)near.size() > TREE_MAX_FULL) { std::sort(near.begin(), near.end()); nearR = std::min(nearR, near[TREE_MAX_FULL]); if ((int)near.size() > TREE_MAX_LIGHT) midR = std::min(midR, near[TREE_MAX_LIGHT]); } }
  std::unordered_map<int64_t, std::vector<Transform3D>> b;
  bool crowns = farCrowns_ && crownUid_ >= 0 && treeKit_.count(crownUid_);
  int shown = 0;
  for (auto *v : src) for (size_t i = 0; i + 16 < v->size(); i += treeStride_) {
    int mi = (int)(*v)[i]; if (mi < 0 || mi >= (int)treeModels_.size()) continue;
    const TreeModel &md = treeModels_[mi]; float m[16]; for (int k = 0; k < 16; k++) m[k] = (*v)[i + 1 + k];
    float d = std::hypot(m[12] - ex, m[14] - ez); shown++;
    if (crowns && d > TREE_FAR_CROWN && !md.palm) {
      // the crown: a mound of height 1 scaled to the planting's height (vegetation.ts: the matrix's scale times the model's top)
      float h = std::sqrt(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]) * md.top, c[16] = {h, 0, 0, 0, 0, h, 0, 0, 0, 0, h, 0, m[12], m[13], m[14], 1};
      b[crownUid_].push_back(xf(c)); continue;
    }
    int tier = d < nearR ? 0 : d < midR ? 1 : 2;
    // a far tier borrowed from the pool's representative is drawn at THIS tree's height
    if (tier == 2 && md.farTop != md.top) { float k = md.top / md.farTop; for (int j = 0; j < 12; j++) if (j % 4 != 3) m[j] *= k; }
    Transform3D x = xf(m);
    for (int64_t u : md.tier[tier]) b[u].push_back(x);
  }
  uint64_t tUp = usec(); int ups = 0;
  for (auto &[u, k] : treeKit_) {
    auto it = b.find(u); int n = it == b.end() ? 0 : (int)it->second.size();
    std::vector<float> cur((size_t)n * 12);
    for (int i = 0; i < n; i++) { const Transform3D &x = it->second[i]; const Basis &bs = x.basis;
      float r[12] = {bs.rows[0].x, bs.rows[0].y, bs.rows[0].z, x.origin.x, bs.rows[1].x, bs.rows[1].y, bs.rows[1].z, x.origin.y, bs.rows[2].x, bs.rows[2].y, bs.rows[2].z, x.origin.z};
      std::copy(r, r + 12, cur.data() + (size_t)i * 12); }
    // most kit meshes keep the same trees from one replant to the next: only the changed ones are uploaded
    if (cur == k.last) continue;
    k.last.swap(cur);
    if (std::find(treeQueue_.begin(), treeQueue_.end(), u) == treeQueue_.end()) treeQueue_.push_back(u);
    ups++;
  }
  treesShown_ = shown; treesUpMs_ = (usec() - tUp) / 1000.0; treesUps_ = ups;
}


// ---- shadow blobs under Godot's own cars and walkers, laid as src/render/life.ts blob() does (the game's frozen blob pool is skipped) ----
// the game's sun (facade-material.ts DAYLIGHT.sun) slides each blob half the object's height along the light and stretches it
static const float BLOB_SUN_X = -0.42f, BLOB_SUN_Y = -0.72f, BLOB_SUN_Z = 0.55f, BLOB_RANGE_M = 120.0f, BLOB_LIFT = 0.185f;

void CityBench::setup_blobs() {
  if (!traffic_ && !crowd_) return;
  std::string key; for (int w = 1; w >= 0 && key.empty(); w--) { auto it = bjsByName_[w].find("shadowBlob"); if (it != bjsByName_[w].end()) key = it->second; }
  Ref<Material> mat = key.empty() ? Ref<Material>() : bjs_material(key);
  if (mat.is_null()) { UtilityFunctions::print("blobs: no shadowBlob binding in --bjs, none drawn"); return; }
  PackedVector3Array P, N; PackedVector2Array U; PackedInt32Array I;
  const float q[4][2] = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {0.5f, 0.5f}, {-0.5f, 0.5f}};
  for (auto &c : q) { P.push_back(Vector3(c[0], 0, c[1])); N.push_back(Vector3(0, 1, 0)); U.push_back(Vector2(c[0] + 0.5f, c[1] + 0.5f)); }
  for (int i : {0, 2, 1, 0, 3, 2}) I.push_back(i);
  Array arr; arr.resize(Mesh::ARRAY_MAX); arr[Mesh::ARRAY_VERTEX] = P; arr[Mesh::ARRAY_NORMAL] = N; arr[Mesh::ARRAY_TEX_UV] = U; arr[Mesh::ARRAY_INDEX] = I;
  Ref<ArrayMesh> am; am.instantiate(); am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arr); am->surface_set_material(0, mat);
  blobMM_.instantiate(); blobMM_->set_transform_format(MultiMesh::TRANSFORM_3D); blobMM_->set_mesh(am); blobMM_->set_instance_count(0);
  blobMI_ = memnew(MultiMeshInstance3D); blobMI_->set_multimesh(blobMM_); add_child(blobMI_); set_layer(blobMI_, 3);
}

void CityBench::update_blobs(float ex, float ez) {
  float down = std::max(0.15f, -BLOB_SUN_Y), sx = BLOB_SUN_X / down, sz = BLOB_SUN_Z / down, stretch = 1 + std::hypot(sx, sz) * 0.55f;
  std::vector<float> buf; buf.reserve(4096);
  auto blob = [&](float x, float y, float z, float head, float lng, float wide, float h) {
    if (std::fabs(x - ex) > BLOB_RANGE_M || std::fabs(z - ez) > BLOB_RANGE_M) return;
    float cx = x + sx * h * 0.5f, cz = z + sz * h * 0.5f, gy = (ground_.has(cx, cz) ? ground_.at(cx, cz) : y) + BLOB_LIFT;
    float c = std::cos(head), s = std::sin(head), L = lng * stretch;
    float m[16] = {wide * c, 0, -wide * s, 0, 0, 1, 0, 0, L * s, 0, L * c, 0, cx, gy, cz, 1};   // Babylon S * R(yaw) * T
    Transform3D t = xf(m); const Basis &b = t.basis;
    float r[12] = {b.rows[0].x, b.rows[0].y, b.rows[0].z, t.origin.x, b.rows[1].x, b.rows[1].y, b.rows[1].z, t.origin.y, b.rows[2].x, b.rows[2].y, b.rows[2].z, t.origin.z};
    buf.insert(buf.end(), r, r + 12);
  };
  if (traffic_) traffic_->each_vehicle([&](float x, float y, float z, float h, bool bus) { blob(x, y, z, h, bus ? 12 : 4.6f, bus ? 3 : 2.1f, bus ? 3.2f : 1.4f); });
  if (crowd_) crowd_->each_walker([&](float x, float y, float z, float h, float sc) { blob(x, y, z, h, 1.0f, 0.8f, 1.7f * sc); });
  int n = (int)buf.size() / 12; blobMM_->set_instance_count(n);
  if (n) { PackedFloat32Array pb; pb.resize(buf.size()); std::copy(buf.begin(), buf.end(), pb.ptrw()); blobMM_->set_buffer(pb); }
}

// the changed tree meshes, TREE_UPLOADS_PER_FRAME a frame: a MultiMesh buffer upload can block the main thread for milliseconds on the
// render side (measured: 20-30 ms wall for 2-3 ms of CPU when ~80 went at once)
void CityBench::upload_trees() {
  for (int i = 0; i < TREE_UPLOADS_PER_FRAME && !treeQueue_.empty(); i++) {
    auto it = treeKit_.find(treeQueue_.front()); treeQueue_.pop_front(); if (it == treeKit_.end()) continue;
    TreeKit &k = it->second; int n = (int)k.last.size() / 12;
    k.mm->set_instance_count(n); if (!n) { k.mi->set_visible(false); continue; }
    PackedFloat32Array buf; buf.resize(n * 12); std::copy(k.last.begin(), k.last.end(), buf.ptrw());
    k.mm->set_buffer(buf); k.mi->set_visible(true);
  }
}

// ---- the leaf map, as src/render/leaf-map.ts updateLeafMap(): every tree's fall splatted round its crown, carried downwind, into a texture
// that wraps (texel i is every world square i + k * cells), only the window round the eye written. LM and FALL are the game's values.
const std::unordered_map<std::string, float> CityBench::LEAF_FALL = {
  {"plane", 1.1f}, {"deciduous", 1}, {"oak", 0.9f}, {"flowering", 0.8f}, {"plum", 0.7f}, {"blossom", 0.7f}, {"pear", 0.7f}, {"columnar", 0.6f},
  {"weeping", 0.6f}, {"eucalyptus", 0.5f}, {"", 0.6f}, {"evergreen", 0.35f}, {"laurel", 0.3f}, {"ficus", 0.25f}, {"ficusGiant", 0.35f},
  {"myrtle", 0.3f}, {"olive", 0.25f}, {"bottlebrush", 0.2f}, {"pine", 0.3f}, {"cypress", 0.2f}, {"canary", 0.06f}, {"fan", 0.04f},
  {"queen", 0.05f}, {"spiky", 0.02f}, {"windmill", 0.03f}, {"treefern", 0.05f}};

void CityBench::build_leaf_map(float ex, float ez) {
  leafDirty_ = false; leafAt_ = Vector2(ex, ez);
  const int n = LEAF_CELLS; const float s = LEAF_SIZE / n, half = LEAF_SIZE / 2;
  std::vector<float> acc((size_t)n * n, 0.f);
  for (Tile *t : tileList_) {
    if (t->far || t->state != 4) continue;
    const std::vector<float> &v = t->trees;
    for (size_t i = 0; i + 19 < v.size(); i += treeStride_) {
      if (v[i + 19] > 0.5f) continue;   // a deck's trees drop on the deck
      auto f = treeForms_.find((int)v[i + 17]); float crown = f == treeForms_.end() ? 0.3f : f->second.first, fall = f == treeForms_.end() ? 0.6f : f->second.second;
      if (fall <= 0) continue;
      float r = crown * v[i + 18] * LEAF_REACH, cx = v[i + 13] + LEAF_WIND_X * r, cz = v[i + 15] + LEAF_WIND_Z * r;
      if (std::fabs(cx - ex) > half + r || std::fabs(cz - ez) > half + r) continue;
      for (int gz = (int)std::floor((cz - r) / s); gz <= (int)std::floor((cz + r) / s); gz++) {
        float wz = (gz + 0.5f) * s; if (std::fabs(wz - ez) >= half) continue;
        for (int gx = (int)std::floor((cx - r) / s); gx <= (int)std::floor((cx + r) / s); gx++) {
          float wx = (gx + 0.5f) * s; if (std::fabs(wx - ex) >= half) continue;
          float d = std::hypot(wx - cx, wz - cz) / r; if (d >= 1) continue;
          float k = d <= LEAF_CORE ? 1 : 1 - (d - LEAF_CORE) / (1 - LEAF_CORE);
          acc[(size_t)(((gz % n) + n) % n) * n + (((gx % n) + n) % n)] += fall * k * k * (3 - 2 * k);
        }
      }
    }
  }
  PackedByteArray b; b.resize(n * n); uint8_t *p = b.ptrw();
  for (int i = 0; i < n * n; i++) p[i] = (uint8_t)std::min(255.0f, std::round(acc[i] / LEAF_FULL * 255));
  leafImg_->set_data(n, n, false, Image::FORMAT_L8, b); leafImg_->generate_mipmaps(); leafTex_->update(leafImg_);
}
