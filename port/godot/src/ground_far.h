// ground_far.h — city.ts:1358 distantGround over the whole content box, past the drawn tiles (the posts: ground_distant.h farGrid, built on the worker).
// Chunks of FAR_CHUNK tiles (quality.h farGroundChunk; 4 = city.ts:1381 CHUNK 800 m), one MeshInstance3D each, in the base ground's material (road:grass,
// city.ts:1379 roadMaterial(pkg.ground), PRI_DISTANT). A drawn tile's cells are left out of its chunk (its own ground + distantTile cover it; one depth
// buffer here, where the TS clears depth between its groups): tileIn / tileOut mark the chunk dirty and frame() rebuilds dirty chunks within a budget.
// Owned by the ride (not a tile). GP_FARGROUND=0 turns it off; GP_DEBUG prints its size.
#pragma once
#include "tune.hpp"
#include <chrono>
#include <map>
#include <set>
#include <utility>
#include <vector>
#include "ground_port.h"

namespace gp {

TUNE(int, FAR_COARSEST, 8); TUNE(float, FAR_LEAST_ERR, 0.4f);   // posts a side of the coarsest cell; metres of error a coarse cell counts as at least, a post it leaves out
TUNE(double, FAR_BUILD_MS, 2.0);  // main-thread budget a frame for (re)building far chunks (at least one is built when any is dirty)

inline bool farWanted() { const char* e = std::getenv("GP_FARGROUND"); return !(e && *e && std::string(e) == "0"); }

struct FarGround {
  struct Chunk { long c0 = 0, c1 = 0, r0 = 0, r1 = 0; int tx0 = 0, tz0 = 0; MeshInstance3D* mi = nullptr; bool dirty = true; int64_t nv = 0, nt = 0; };
  FarGrid g;
  double TILE = 200;
  int K = 4;  // chunk side in tiles
  std::map<std::pair<int, int>, Chunk> chunks;
  std::set<std::pair<int, int>> drawn;  // tiles whose own ground is in
  size_t ndirty = 0;
  Node3D* root = nullptr;
  MeshInstance3D* skirtMi = nullptr;
  Ref<ShaderMaterial> mat;
  double buildMs = 0, maxFrameMs = 0;

  FarGround(FarGrid grid, double tile, int chunkTiles) : g(std::move(grid)), TILE(tile), K(std::max(1, chunkTiles)) {
    if (g.nc <= 0 || g.nr <= 0) return;
    // the chunks by tile: chunk (cx, cz) holds tiles [cx*K, cx*K+K) x [cz*K, cz*K+K), i.e. the cells whose centre is in them
    auto cellLo = [&](double a, double o) { return (long)std::ceil((a - o) / g.step - 0.5); };
    const double xa = g.x0 + (g.ca + 0.5) * g.step, xb = g.x0 + (g.ca + g.nc - 0.5) * g.step;
    const double za = g.z0 + (g.ra + 0.5) * g.step, zb = g.z0 + (g.ra + g.nr - 0.5) * g.step;
    const int cxa = (int)std::floor(std::floor(xa / TILE) / K), cxb = (int)std::floor(std::floor(xb / TILE) / K);
    const int cza = (int)std::floor(std::floor(za / TILE) / K), czb = (int)std::floor(std::floor(zb / TILE) / K);
    for (int cz = cza; cz <= czb; cz++) for (int cx = cxa; cx <= cxb; cx++) {
      Chunk ch; ch.tx0 = cx * K; ch.tz0 = cz * K;
      ch.c0 = std::max(g.ca, cellLo(ch.tx0 * TILE, g.x0)); ch.c1 = std::min(g.ca + g.nc, cellLo((ch.tx0 + K) * TILE, g.x0));  // [c0, c1)
      ch.r0 = std::max(g.ra, cellLo(ch.tz0 * TILE, g.z0)); ch.r1 = std::min(g.ra + g.nr, cellLo((ch.tz0 + K) * TILE, g.z0));
      if (ch.c1 <= ch.c0 || ch.r1 <= ch.r0) continue;
      chunks[{cx, cz}] = ch; ndirty++;
    }
  }
  bool empty() const { return chunks.empty() && g.skirt.indices.empty(); }
  static int fdiv(int a, int b) { return (int)std::floor((double)a / b); }
  void mark(int tx, int tz) {
    auto it = chunks.find({fdiv(tx, K), fdiv(tz, K)});
    if (it != chunks.end() && !it->second.dirty) { it->second.dirty = true; ndirty++; }
  }
  void tileIn(int tx, int tz) { if (drawn.insert({tx, tz}).second) mark(tx, tz); }
  void tileOut(int tx, int tz) { if (drawn.erase({tx, tz})) mark(tx, tz); }

  // city.ts:1430 one chunk: one vertex per post, uvs = world metres from the grid's corner, colour 0.5 grey with kind 0, MeshBuilder.quad's winding
  Ref<ArrayMesh> buildChunk(Chunk& ch) {
    const long W = ch.c1 - ch.c0 + 1, H = ch.r1 - ch.r0 + 1;
    std::vector<int32_t> id((size_t)(W * H), -1);
    PackedMesh d;
    std::vector<int32_t> idx;
    std::vector<float> pos;
    auto v = [&](long c, long r) -> int32_t {
      int32_t& k = id[(size_t)((r - ch.r0) * W + (c - ch.c0))];
      if (k < 0) { k = (int32_t)(pos.size() / 3); pos.insert(pos.end(), {(float)(g.x0 + c * g.step), g.at(c, r), (float)(g.z0 + r * g.step)}); }
      return k;
    };
    for (long r = ch.r0; r < ch.r1; r++) {
      const int tz = (int)std::floor((g.z0 + (r + 0.5) * g.step) / TILE);
      for (long c = ch.c0; c < ch.c1; c++) {
        const int tx = (int)std::floor((g.x0 + (c + 0.5) * g.step) / TILE);
        if (!drawn.empty() && drawn.count({tx, tz})) continue;
        const int32_t a = v(c, r), b = v(c + 1, r), cc = v(c + 1, r + 1), dd = v(c, r + 1);
        idx.insert(idx.end(), {a, b, cc, a, cc, dd});
      }
    }
    ch.nv = (int64_t)pos.size() / 3; ch.nt = (int64_t)idx.size() / 3;
    if (idx.empty()) return Ref<ArrayMesh>();
    const int64_t n = ch.nv;
    d.P.resize(n); d.N.resize(n); d.U.resize(n); d.C.resize(n * 4); d.I.resize((int64_t)idx.size());
    Vector3* p = d.P.ptrw(); Vector3* nn = d.N.ptrw(); Vector2* u = d.U.ptrw(); float* col = d.C.ptrw();
    for (int64_t i = 0; i < n; i++) {
      p[i] = Vector3(pos[i * 3], pos[i * 3 + 1], pos[i * 3 + 2]); nn[i] = Vector3(0, 1, 0);
      u[i] = Vector2((float)(pos[i * 3] - g.ux0), (float)(pos[i * 3 + 2] - g.uz0));
      col[i * 4] = col[i * 4 + 1] = col[i * 4 + 2] = 0.5f; col[i * 4 + 3] = 0;
    }
    std::memcpy(d.I.ptrw(), idx.data(), idx.size() * sizeof(int32_t));
    // coarser cells for afar (2, 4, 8 posts a side) over the same posts, each list with the most its straight lines leave the ground by; a block a drawn tile bites into keeps its small cells
    Array arr; arr.resize(Mesh::ARRAY_MAX); arr[Mesh::ARRAY_VERTEX] = d.P; arr[Mesh::ARRAY_NORMAL] = d.N; arr[Mesh::ARRAY_TEX_UV] = d.U; arr[Mesh::ARRAY_CUSTOM0] = d.C; arr[Mesh::ARRAY_INDEX] = d.I;
    std::vector<std::pair<float, PackedInt32Array>> lods;
    auto has = [&](long c, long r) { return drawn.empty() || !drawn.count({(int)std::floor((g.x0 + (c + 0.5) * g.step) / TILE), (int)std::floor((g.z0 + (r + 0.5) * g.step) / TILE)}); }; auto at = [&](long c, long r) { return id[(size_t)((r - ch.r0) * W + (c - ch.c0))]; };
    for (int s = 2; s <= FAR_COARSEST; s *= 2) {
      PackedInt32Array q; float err = 0; auto quad = [&](long c, long r, long k) { for (int32_t i : {at(c, r), at(c + k, r), at(c + k, r + k), at(c, r), at(c + k, r + k), at(c, r + k)}) q.push_back(i); };
      for (long r = ch.r0; r < ch.r1; r += s) for (long c = ch.c0; c < ch.c1; c += s) {
        const long c1 = std::min(c + s, ch.c1), r1 = std::min(r + s, ch.r1); bool whole = c1 == c + s && r1 == r + s; for (long j = r; j < r1 && whole; j++) for (long i = c; i < c1 && whole; i++) whole = has(i, j);
        if (!whole) { for (long j = r; j < r1; j++) for (long i = c; i < c1; i++) if (has(i, j)) quad(i, j, 1); continue; }
        quad(c, r, s); const float h00 = g.at(c, r), h10 = g.at(c1, r), h11 = g.at(c1, r1), h01 = g.at(c, r1);
        for (long j = 0; j <= s; j++) for (long i = 0; i <= s; i++) { const float u = (float)i / s, w = (float)j / s, h = u > w ? h00 + (h10 - h00) * u + (h11 - h10) * w : h00 + (h11 - h01) * u + (h01 - h00) * w; err = std::max(err, std::fabs(g.at(c + i, r + j) - h)); }
      }
      if (q.size() < d.I.size()) lods.push_back({std::max(err, FAR_LEAST_ERR * s), q});
    }
    Ref<ArrayMesh> m; m.instantiate(); m->addSurface(arr, &lods); return m;
  }

  /** (re)build dirty chunks within FAR_BUILD_MS (at least one); waits for the grass page (the shared road:grass material is created with it) */
  void frame(Node3D* parent, GroundMats& gm) {
    if (!gm.texOf("roads/grass").is_valid()) return;
    const auto t0 = std::chrono::steady_clock::now();
    auto ms = [&]() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };
    if (!root) {
      root = memnew(Node3D); root->set_name("ground_far"); parent->add_child(root);
      Part p; p.name = "ground:far"; p.mat = "road:grass"; p.pri = PRI_DISTANT;
      mat = gm.get(p);
      if (!g.skirt.indices.empty()) {
        Ref<ArrayMesh> sm = toMesh(pack(g.skirt, false), false);
        sm->surface_set_material(0, mat);
        skirtMi = memnew(MeshInstance3D); skirtMi->set_name("ground:far:skirt"); skirtMi->set_mesh(sm); root->add_child(skirtMi);
      }
    }
    if (!ndirty) return;
    for (auto& kv : chunks) {
      Chunk& ch = kv.second;
      if (!ch.dirty) continue;
      Ref<ArrayMesh> m = buildChunk(ch);
      ch.dirty = false; ndirty--;
      if (m.is_valid()) {
        if (gq::cfg().mobile) m->park();   // (most of them lie behind the rider and are not drawn for long)
        m->surface_set_material(0, mat);
        if (!ch.mi) { ch.mi = memnew(MeshInstance3D); ch.mi->set_name(String(("ground:far:" + std::to_string(kv.first.first) + "," + std::to_string(kv.first.second)).c_str())); root->add_child(ch.mi); }
        ch.mi->set_mesh(m); ch.mi->show();
      } else if (ch.mi) { ch.mi->hide(); ch.mi->set_mesh(Ref<Mesh>()); }
      if (ms() > FAR_BUILD_MS) break;
    }
    const double f = ms(); buildMs += f; maxFrameMs = std::max(maxFrameMs, f);
    if (!ndirty && std::getenv("GP_DEBUG") && !reported) { reported = true; UtilityFunctions::print(String("GP far ground: ") + stats().c_str()); }
  }
  bool reported = false;
  std::string stats() const {
    int64_t nv = 0, nt = 0, nc = 0;
    for (const auto& kv : chunks) if (kv.second.mi && kv.second.mi->is_visible()) { nv += kv.second.nv; nt += kv.second.nt; nc++; }
    const int64_t sv = (int64_t)g.skirt.vertexCount(), st = (int64_t)g.skirt.indices.size() / 3;
    char b[256];
    std::snprintf(b, sizeof b, "step %.0f m, %lld chunks drawn of %zu, %lld verts %lld tris (+skirt %lld / %lld), ~%.1f MB GPU, grid %.0f ms, build %.0f ms (max %.1f ms a frame)",
                  g.step, (long long)nc, chunks.size(), (long long)nv, (long long)nt, (long long)sv, (long long)st, ((nv + sv) * 48.0 + (nt + st) * 12.0) / 1048576.0, g.ms, buildMs, maxFrameMs);
    return b;
  }
};

}  // namespace gp
