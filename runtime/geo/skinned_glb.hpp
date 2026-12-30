// skinned_glb.hpp — a rigged .glb with animation clips (one skin; LINEAR and STEP channels), its clips baked to bone matrices a frame, as Babylon's glTF loader and skeleton would pose it: in the TS's
// left-handed frame (the loader's __root__: a half turn about y and z mirrored, so x is mirrored). For zoo.ts's animals (godot/src/zoo_port.cpp). Test: runtime/tests/skinned_glb_test.cpp.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
#include "json.hpp"

namespace geo {
struct SkinnedGlb {
  using M4 = std::array<double, 16>;   // column major, as glTF
  struct Clip { std::string name; double secs = 0; int at = 0, frames = 0; };
  std::vector<float> positions, normals, uvs, joints, weights; std::vector<uint32_t> indices;   // positions and normals already in the TS's frame
  std::vector<float> bones; int nJoints = 0, nFrames = 0;   // nFrames rows of nJoints x 3 texels (the matrix's rows, xyz + translation), RGBA32F
  std::vector<Clip> clips; std::string image; bool webp = false; double baseColour[3] = {1, 1, 1};   // linear factor

  static M4 mul(const M4& a, const M4& b) { M4 o{}; for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++) for (int k = 0; k < 4; k++) o[(size_t)(c * 4 + r)] += a[(size_t)(k * 4 + r)] * b[(size_t)(c * 4 + k)]; return o; }
  static M4 trs(const double* t, const double* q, const double* s) {
    const double x = q[0], y = q[1], z = q[2], w = q[3]; return {(1 - 2 * (y * y + z * z)) * s[0], 2 * (x * y + z * w) * s[0], 2 * (x * z - y * w) * s[0], 0, 2 * (x * y - z * w) * s[1], (1 - 2 * (x * x + z * z)) * s[1], 2 * (y * z + x * w) * s[1], 0, 2 * (x * z + y * w) * s[2], 2 * (y * z - x * w) * s[2], (1 - 2 * (x * x + y * y)) * s[2], 0, t[0], t[1], t[2], 1};
  }
  /** `want`: the clips to bake, in this order (a missing one is left out); every clip's name and length is in `all` */
  static SkinnedGlb load(const std::string& file, const std::vector<std::string>& want, double fps, std::vector<Clip>* all = nullptr) {
    auto u32 = [&](size_t o) { uint32_t v; if (o + 4 > file.size()) throw std::runtime_error("glb: short"); std::memcpy(&v, file.data() + o, 4); return v; };
    if (file.size() < 28 || u32(0) != 0x46546c67) throw std::runtime_error("glb: not one"); const size_t jl = u32(12); if (20 + jl + 8 > file.size()) throw std::runtime_error("glb: short"); const Json J = Json::parse(file.substr(20, jl)); const char* bin = file.data() + 20 + jl + 8; const size_t binLen = file.size() - (20 + jl + 8);
    auto num = [](const Json& j, const char* k, double d) { return j.has(k) ? j[k].n : d; };
    auto read = [&](int acc) { const Json& a = J["accessors"].a.at((size_t)acc); if (a.has("sparse")) throw std::runtime_error("glb: sparse"); const Json& v = J["bufferViews"].a.at((size_t)a["bufferView"].n); const int ct = (int)a["componentType"].n; const std::string& ty = a["type"].s; const int n = ty == "SCALAR" ? 1 : ty == "VEC2" ? 2 : ty == "VEC3" ? 3 : ty == "VEC4" ? 4 : 16, sz = ct == 5126 || ct == 5125 ? 4 : ct == 5123 || ct == 5122 ? 2 : 1; const bool norm = a.has("normalized") && a["normalized"].b;
      const size_t count = (size_t)a["count"].n, stride = (size_t)num(v, "byteStride", n * sz), base = (size_t)(num(v, "byteOffset", 0) + num(a, "byteOffset", 0)); if (count && base + stride * (count - 1) + (size_t)(n * sz) > binLen) throw std::runtime_error("glb: accessor past the end"); std::vector<double> o(count * (size_t)n);
      for (size_t i = 0; i < count; i++) for (int k = 0; k < n; k++) { const char* p = bin + base + i * stride + (size_t)(k * sz); double d = 0; if (ct == 5126) { float f; std::memcpy(&f, p, 4); d = f; } else if (ct == 5125) { uint32_t u; std::memcpy(&u, p, 4); d = u; } else if (ct == 5123) { uint16_t u; std::memcpy(&u, p, 2); d = norm ? u / 65535.0 : u; } else if (ct == 5122) { int16_t u; std::memcpy(&u, p, 2); d = norm ? std::max(u / 32767.0, -1.0) : u; } else if (ct == 5121) { d = norm ? (uint8_t)*p / 255.0 : (uint8_t)*p; } else d = norm ? std::max((int8_t)*p / 127.0, -1.0) : (int8_t)*p; o[i * (size_t)n + (size_t)k] = d; }
      return o; };
    SkinnedGlb g; const Json& prim = J["meshes"].a.at(0)["primitives"].a.at(0); const Json& at = prim["attributes"]; auto flt = [&](const char* k) { const auto d = read((int)at[k].n); return std::vector<float>(d.begin(), d.end()); };
    g.positions = flt("POSITION"); g.normals = flt("NORMAL"); g.uvs = flt("TEXCOORD_0"); g.joints = flt("JOINTS_0"); g.weights = flt("WEIGHTS_0"); for (double d : read((int)prim["indices"].n)) g.indices.push_back((uint32_t)d);
    for (size_t i = 0; i + 3 < g.weights.size(); i += 4) { const float s = g.weights[i] + g.weights[i + 1] + g.weights[i + 2] + g.weights[i + 3]; if (s > 0) for (size_t k = 0; k < 4; k++) g.weights[i + k] /= s; }
    for (size_t i = 0; i < g.positions.size(); i += 3) { g.positions[i] = -g.positions[i]; g.normals[i] = -g.normals[i]; }   // the root's mirror, moved to the vertices (the bones are mirrored on both sides below)
    const Json& mat = J["materials"].a.at((size_t)num(prim, "material", 0))["pbrMetallicRoughness"]; if (mat.has("baseColorFactor")) for (size_t k = 0; k < 3; k++) g.baseColour[k] = mat["baseColorFactor"].a[k].n;
    if (mat.has("baseColorTexture")) { const Json& t = J["textures"].a.at((size_t)mat["baseColorTexture"]["index"].n); const int im = t.has("extensions") && t["extensions"].has("EXT_texture_webp") ? (int)t["extensions"]["EXT_texture_webp"]["source"].n : (int)t["source"].n; const Json& i = J["images"].a.at((size_t)im); const Json& v = J["bufferViews"].a.at((size_t)i["bufferView"].n); const size_t o = (size_t)num(v, "byteOffset", 0), l = (size_t)v["byteLength"].n; if (o + l > binLen) throw std::runtime_error("glb: image past the end"); g.image.assign(bin + o, l); g.webp = i["mimeType"].s == "image/webp"; }

    const auto& nodes = J["nodes"].a; const size_t N = nodes.size(); std::vector<int> parent(N, -1); struct Pose { double t[3] = {0, 0, 0}, r[4] = {0, 0, 0, 1}, s[3] = {1, 1, 1}; }; std::vector<Pose> rest(N); std::vector<M4> fixed(N); std::vector<char> hasM(N, 0);
    for (size_t i = 0; i < N; i++) { const Json& n = nodes[i]; if (n.has("children")) for (const Json& c : n["children"].a) parent.at((size_t)c.n) = (int)i; if (n.has("matrix")) { hasM[i] = 1; for (size_t k = 0; k < 16; k++) fixed[i][k] = n["matrix"].a[k].n; } auto cp = [&](const char* k, double* d, size_t c) { if (n.has(k)) for (size_t q = 0; q < c; q++) d[q] = n[k].a[q].n; }; cp("translation", rest[i].t, 3); cp("rotation", rest[i].r, 4); cp("scale", rest[i].s, 3); }
    std::vector<size_t> order; { std::vector<char> seen(N, 0); while (order.size() < N) { const size_t was = order.size(); for (size_t i = 0; i < N; i++) if (!seen[i] && (parent[i] < 0 || seen[(size_t)parent[i]])) { seen[i] = 1; order.push_back(i); } if (order.size() == was) throw std::runtime_error("glb: a node loop"); } }
    const Json& skin = J["skins"].a.at(0); g.nJoints = (int)skin["joints"].a.size(); const auto ibm = read((int)skin["inverseBindMatrices"].n);
    struct Chan { size_t node; int path; bool step; std::vector<double> in, out; }; struct Anim { Clip c; std::vector<Chan> ch; }; std::vector<Anim> anims;
    for (const Json& a : J["animations"].a) { Anim A; A.c.name = a["name"].s; for (const Json& c : a["channels"].a) { const Json& sm = a["samplers"].a.at((size_t)c["sampler"].n); const std::string& p = c["target"]["path"].s; const std::string ip = sm.has("interpolation") ? sm["interpolation"].s : "LINEAR"; if (ip == "CUBICSPLINE") throw std::runtime_error("glb: a cubic channel"); Chan h{(size_t)c["target"]["node"].n, p == "translation" ? 0 : p == "rotation" ? 1 : 2, ip == "STEP", read((int)sm["input"].n), read((int)sm["output"].n)}; if (!h.in.empty()) { A.c.secs = std::max(A.c.secs, h.in.back()); A.ch.push_back(std::move(h)); } } if (all) all->push_back(A.c); anims.push_back(std::move(A)); }
    for (const std::string& w : want) for (Anim& A : anims) if (A.c.name == w) {
      A.c.at = g.nFrames; A.c.frames = std::max(1, (int)std::lround(A.c.secs * fps)); g.bones.resize((size_t)(g.nFrames + A.c.frames) * (size_t)g.nJoints * 12);
      for (int f = 0; f < A.c.frames; f++) {
        const double t = A.c.secs * f / A.c.frames; std::vector<Pose> p = rest; std::vector<M4> glob(N);
        for (const Chan& h : A.ch) { const size_t c = h.path == 1 ? 4 : 3; size_t k = 0; while (k + 1 < h.in.size() && h.in[k + 1] <= t) k++; const size_t k2 = std::min(k + 1, h.in.size() - 1); const double span = h.in[k2] - h.in[k], u = h.step || span <= 0 ? 0 : std::min(1.0, std::max(0.0, (t - h.in[k]) / span)); const double *a = &h.out[k * c], *b = &h.out[k2 * c]; double* d = h.path == 0 ? p[h.node].t : h.path == 1 ? p[h.node].r : p[h.node].s;
          if (h.path != 1) { for (size_t q = 0; q < c; q++) d[q] = a[q] + (b[q] - a[q]) * u; continue; }
          double dot = 0; for (size_t q = 0; q < 4; q++) dot += a[q] * b[q]; const double sg = dot < 0 ? -1 : 1; dot = std::fabs(dot); double ka = 1 - u, kb = u; if (dot < 0.9995) { const double th = std::acos(dot), s = std::sin(th); ka = std::sin((1 - u) * th) / s; kb = std::sin(u * th) / s; } double l = 0; for (size_t q = 0; q < 4; q++) { d[q] = a[q] * ka + b[q] * kb * sg; l += d[q] * d[q]; } l = std::sqrt(l); for (size_t q = 0; q < 4; q++) d[q] /= l; }
        for (size_t i : order) { const M4 l = hasM[i] ? fixed[i] : trs(p[i].t, p[i].r, p[i].s); glob[i] = parent[i] < 0 ? l : mul(glob[(size_t)parent[i]], l); }
        for (int j = 0; j < g.nJoints; j++) { M4 b; for (size_t k = 0; k < 16; k++) b[k] = ibm[(size_t)j * 16 + k]; const M4 m = mul(glob[(size_t)skin["joints"].a[(size_t)j].n], b); float* o = &g.bones[((size_t)(g.nFrames + f) * (size_t)g.nJoints + (size_t)j) * 12];
          for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) o[r * 4 + c] = (float)(m[(size_t)(c * 4 + r)] * ((r == 0) != (c == 0) ? -1 : 1)); }   // X M X, X = diag(-1, 1, 1)
      }
      g.nFrames += A.c.frames; g.clips.push_back(A.c); break;
    }
    return g;
  }
  void skin(size_t v, int frame, double* o) const { o[0] = o[1] = o[2] = 0; for (size_t k = 0; k < 4; k++) { const float w = weights[v * 4 + k]; if (w == 0) continue; const float* m = &bones[((size_t)frame * (size_t)nJoints + (size_t)joints[v * 4 + k]) * 12]; for (int r = 0; r < 3; r++) o[r] += w * (m[r * 4] * positions[v * 3] + m[r * 4 + 1] * positions[v * 3 + 1] + m[r * 4 + 2] * positions[v * 3 + 2] + m[r * 4 + 3]); } }
};
}  // namespace geo
