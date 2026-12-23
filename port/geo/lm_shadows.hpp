// lm_shadows.hpp — a procedural landmark's baked ground shadow: src/render/landmarks.ts:42-270 (modelShadowHullsSteps, bisectLong, unionArea) and the decision at
// landmarks.ts:1880-1901, on the model's WORLD vertices (landmarks_port.cpp build() already turned and placed them; the TS reads its local ones and turns
// them; the corner joins use the model's own coordinates when `local` is given, as the TS does). `// landmarks.ts:N` marks each piece.
// Drawn by shadows_port.* with the building shadows' materials.
#pragma once
#include "tune.hpp"
#include <cmath>
#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>
#include "shadows.hpp"

namespace geo {
namespace lmshadow {
using shadows::XZv;
using shadows::XZw;

// landmarks.ts:42 a landmark's shadow from its own vertices over this height (m), from at most this many of them
TUNE(double, LM_SHADOW_MIN_H, 1.5); TUNE(double, LM_SHADOW_GROUND_CELL, 2);
constexpr size_t LM_SHADOW_PTS = 6000;
// landmarks.ts:51 chunks of a part, a model of more than LM_SHADOW_MAX_PARTS chunks casts one hull; :51 the shadow's triangles are split to LM_SHADOW_EDGE m
TUNE(double, LM_SHADOW_CHUNK, 8); TUNE(double, LM_SHADOW_EDGE, 3);
TUNE(int, LM_SHADOW_MAX_PARTS, 500);  // (quality.h lmShadowMaxParts overrides)
// landmarks.ts:54 about this many triangles at most; a model of more than LM_SHADOW_MAX_VERTS vertices casts the one hull of a sample of them
TUNE(int, LM_SHADOW_MAX_TRIS, 300);
constexpr size_t LM_SHADOW_MAX_VERTS = 150000;
// landmarks.ts:96 the union area is counted on a grid of about this many cells; the hulls kept at most; the spread past which the footprint wins
TUNE(double, LM_SHADOW_AREA_CELLS, 40000); TUNE(double, LM_SHADOW_SPREAD, 3);
constexpr size_t LM_SHADOW_STACK_MAX = 100;
TUNE(double, LM_SHADOW_GRID_MAX, 4194304);  // landmarks.ts:138 1 << 22

// landmarks.ts:55 a shadow's triangles are split (longest edge first) to minEdge m, or coarser so that it has about LM_SHADOW_MAX_TRIS or fewer
inline void bisectLong(MeshBuilder& mb, double minEdge) {
  std::vector<double>& P = mb.positions; std::vector<double>& N = mb.normals; std::vector<double>& U = mb.uvs; std::vector<double>& C = mb.colors;
  const std::vector<uint32_t> I = std::move(mb.indices); mb.indices.clear();
  struct V { double a, b; };
  const double cap = std::max<double>(LM_SHADOW_MAX_TRIS, std::ceil((double)(I.size() / 3) * 1.5));
  std::function<void(V, V, V, double, int, int&)> count = [&](V a, V b, V c, double e, int depth, int& budget) {
    if (budget > cap) return;
    const double ab = std::hypot(a.a - b.a, a.b - b.b), bc = std::hypot(b.a - c.a, b.b - c.b), ca = std::hypot(c.a - a.a, c.b - a.b), m = std::max({ab, bc, ca});
    if (m <= e || depth > 14) { budget++; return; }
    const auto h = [](V p, V q) { return V{(p.a + q.a) / 2, (p.b + q.b) / 2}; };
    if (m == ab) { const V q = h(a, b); count(a, q, c, e, depth + 1, budget); count(q, b, c, e, depth + 1, budget); }
    else if (m == bc) { const V q = h(b, c); count(b, q, a, e, depth + 1, budget); count(q, c, a, e, depth + 1, budget); }
    else { const V q = h(c, a); count(c, q, b, e, depth + 1, budget); count(q, a, b, e, depth + 1, budget); }
  };
  const auto at = [&](uint32_t i) { return V{P[i * 3], P[i * 3 + 2]}; };
  double mx = minEdge;
  for (int tries = 0; tries < 12; tries++, mx *= 1.5) {
    int budget = 0;
    for (size_t t = 0; t < I.size() && budget <= cap; t += 3) count(at(I[t]), at(I[t + 1]), at(I[t + 2]), mx, 0, budget);
    if (budget <= cap) break;
  }
  const size_t cw = C.size() / (P.size() / 3);
  const auto mid = [&](uint32_t a, uint32_t b) -> uint32_t {
    const uint32_t k = (uint32_t)(P.size() / 3);
    for (int d = 0; d < 3; d++) { P.push_back((P[a * 3 + d] + P[b * 3 + d]) / 2); N.push_back((N[a * 3 + d] + N[b * 3 + d]) / 2); }
    for (int d = 0; d < 2; d++) U.push_back((U[a * 2 + d] + U[b * 2 + d]) / 2);
    for (size_t d = 0; d < cw; d++) C.push_back((C[a * cw + d] + C[b * cw + d]) / 2);
    return k;
  };
  const auto len = [&](uint32_t a, uint32_t b) { return std::hypot(P[a * 3] - P[b * 3], P[a * 3 + 2] - P[b * 3 + 2]); };
  std::function<void(uint32_t, uint32_t, uint32_t, int)> split = [&](uint32_t a, uint32_t b, uint32_t c, int depth) {
    const double ab = len(a, b), bc = len(b, c), ca = len(c, a), m = std::max({ab, bc, ca});
    if (m <= mx || depth > 14) { mb.indices.insert(mb.indices.end(), {a, b, c}); return; }
    if (m == ab) { const uint32_t q = mid(a, b); split(a, q, c, depth + 1); split(q, b, c, depth + 1); }
    else if (m == bc) { const uint32_t q = mid(b, c); split(b, q, a, depth + 1); split(q, c, a, depth + 1); }
    else { const uint32_t q = mid(c, a); split(c, q, b, depth + 1); split(q, a, b, depth + 1); }
  };
  for (size_t t = 0; t < I.size(); t += 3) split(I[t], I[t + 1], I[t + 2], 0);
}

// landmarks.ts:97 the area a set of rings covers together (m2), counted on a grid of about LM_SHADOW_AREA_CELLS cells over their boxes
inline double unionArea(const std::vector<std::vector<XZv>>& rings) {
  double box = 0;
  struct B { double x0, x1, z0, z1; };
  std::vector<B> boxes;
  for (const auto& r : rings) {
    double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
    for (const XZv& p : r) { x0 = std::min(x0, p.x); x1 = std::max(x1, p.x); z0 = std::min(z0, p.z); z1 = std::max(z1, p.z); }
    box += (x1 - x0) * (z1 - z0);
    boxes.push_back({x0, x1, z0, z1});
  }
  const double c = std::max(0.5, std::sqrt(box / LM_SHADOW_AREA_CELLS));
  const auto inside = [](const std::vector<XZv>& r, double x, double z) {
    bool ins = false;
    for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > z) != (r[j].z > z) && x < ((r[j].x - r[i].x) * (z - r[i].z)) / (r[j].z - r[i].z) + r[i].x) ins = !ins;
    return ins;
  };
  double gx0 = INFINITY, gx1 = -INFINITY, gz0 = INFINITY, gz1 = -INFINITY;
  for (const B& b : boxes) { gx0 = std::min(gx0, std::floor(b.x0 / c)); gx1 = std::max(gx1, std::floor(b.x1 / c)); gz0 = std::min(gz0, std::floor(b.z0 / c)); gz1 = std::max(gz1, std::floor(b.z1 / c)); }
  const double gw = gx1 - gx0 + 1, cells = gw * (gz1 - gz0 + 1);
  std::vector<uint8_t> dense;
  if (cells > 0 && cells <= LM_SHADOW_GRID_MAX) dense.assign((size_t)cells, 0);
  std::unordered_map<int64_t, bool> hit;
  double hits = 0;
  for (size_t k = 0; k < rings.size(); k++) {
    const B& b = boxes[k];
    for (double gx = std::floor(b.x0 / c); gx <= std::floor(b.x1 / c); gx++) for (double gz = std::floor(b.z0 / c); gz <= std::floor(b.z1 / c); gz++) {
      if (!dense.empty()) {
        const size_t i = (size_t)((gz - gz0) * gw + (gx - gx0));
        if (!dense[i] && inside(rings[k], (gx + 0.5) * c, (gz + 0.5) * c)) { dense[i] = 1; hits++; }
        continue;
      }
      const int64_t key = (int64_t)gx * 4294967296LL + (int64_t)gz;
      if (!hit.count(key) && inside(rings[k], (gx + 0.5) * c, (gz + 0.5) * c)) { hit[key] = true; hits++; }
    }
  }
  return hits * c * c;
}

/** the hulls a model's own vertices cast. `W` = world xyz, `I` its triangles; `whole` set when it fell back to the one hull of everything. maxParts 0 = always one hull */
inline std::vector<std::vector<XZv>> modelShadowHulls(const std::vector<double>& W, const std::vector<uint32_t>& I, const XZv& off,
                                                      const std::function<double(double, double)>& groundAt, int maxParts, bool* wholeOut = nullptr, const std::vector<double>* local = nullptr) {
  const size_t n = W.size() / 3;
  std::vector<double> WX(n), WZ(n);
  double x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
  for (size_t i = 0; i < n; i++) {
    WX[i] = W[i * 3]; WZ[i] = W[i * 3 + 2];
    x0 = std::min(x0, WX[i]); x1 = std::max(x1, WX[i]); z0 = std::min(z0, WZ[i]); z1 = std::max(z1, WZ[i]);
  }
  if (wholeOut) *wholeOut = false;
  // landmarks.ts:152 each vertex's height over the ground under it (read once per LM_SHADOW_GROUND_CELL), not over the model's base
  std::vector<float> hs(n);
  const double G = LM_SHADOW_GROUND_CELL;
  const double gx0 = std::round(x0 / G), gz0 = std::round(z0 / G), gw = std::round(x1 / G) - gx0 + 1, gh = std::round(z1 / G) - gz0 + 1;
  const bool useGrid = n > 0 && gw * gh <= LM_SHADOW_GRID_MAX;
  std::vector<double> grid; if (useGrid) grid.assign((size_t)(gw * gh), NAN);
  std::unordered_map<int64_t, double> gc;
  for (size_t i = 0; i < n; i++) {
    const double rx = std::round(WX[i] / G), rz = std::round(WZ[i] / G);
    double g;
    if (useGrid) {
      const size_t k = (size_t)((rz - gz0) * gw + (rx - gx0));
      g = grid[k];
      if (g != g) { g = groundAt(rx * G, rz * G); grid[k] = g; }
    } else {
      const int64_t k = (int64_t)(rx * 65536 + rz);
      const auto c = gc.find(k);
      if (c == gc.end()) { g = groundAt(rx * G, rz * G); gc[k] = g; } else g = c->second;
    }
    hs[i] = (float)std::max(0.0, W[i * 3 + 1] - g);  // (baseY + P.y * scale is the world y)
  }
  const auto high = [&](size_t i) { return (double)hs[i] >= LM_SHADOW_MIN_H; };
  std::vector<double> SX(n), SZ(n);
  for (size_t i = 0; i < n; i++) { const double h = (double)hs[i] * 0.85; SX[i] = WX[i] + off.x * h; SZ[i] = WZ[i] + off.z * h; }
  // landmarks.ts:177 whole(): the one hull of a sample of the high vertices
  const auto whole = [&]() -> std::vector<std::vector<XZv>> {
    if (wholeOut) *wholeOut = true;
    std::vector<XZv> pts;
    const size_t stride = std::max<size_t>(1, n / LM_SHADOW_PTS);
    for (size_t i = 0; i < n; i += stride) if (high(i)) { pts.push_back({WX[i], WZ[i]}); pts.push_back({SX[i], SZ[i]}); }
    if (pts.size() >= 6) {
      std::vector<XZv> hp = shadows::hull(pts);  // shadowHull(pts, 0, off): the points slid by 0 m, the same hull
      return {hp};
    }
    return {};
  };
  if (maxParts <= 0 || n > LM_SHADOW_MAX_VERTS) return whole();
  std::vector<int32_t> up(n);
  for (size_t i = 0; i < n; i++) up[i] = (int32_t)i;
  const auto find = [&](int32_t i) { while (up[(size_t)i] != i) { up[(size_t)i] = up[(size_t)up[(size_t)i]]; i = up[(size_t)i]; } return i; };
  const auto join = [&](int32_t a, int32_t b) { const int32_t ra = find(a), rb = find(b); if (ra != rb) up[(size_t)ra] = rb; };
  for (size_t t = 0; t + 2 < I.size(); t += 3) {
    int32_t first = -1;
    for (int k = 0; k < 3; k++) { const int32_t v = (int32_t)I[t + (size_t)k]; if (!high((size_t)v)) continue; if (first < 0) first = v; else join(first, v); }
  }
  // landmarks.ts:197 vertices at the same corner whatever triangle they belong to: a builder's boxes share no indices (by the corner's centimetres)
  size_t nh = 0;
  for (size_t i = 0; i < n; i++) if (high(i)) nh++;
  size_t cap = 16;
  while (cap < nh * 2) cap *= 2;
  std::vector<int32_t> KX(cap), KY(cap), KZ(cap), KV(cap, -1);
  for (size_t i = 0; i < n; i++) {
    if (!high(i)) continue;
    // (the corner's centimetres in the model's own coordinates when given: landmarks.ts:205 rounds P, not the world position)
    const std::vector<double>& K3 = local && local->size() == W.size() ? *local : W;
    const int32_t xi = (int32_t)std::lround(K3[i * 3] * 100), yi = (int32_t)std::lround(K3[i * 3 + 1] * 100), zi = (int32_t)std::lround(K3[i * 3 + 2] * 100);
    const uint32_t hh = (uint32_t)xi * 73856093u ^ (uint32_t)yi * 19349663u ^ (uint32_t)zi * 83492791u;
    size_t s = (size_t)((hh ^ (hh >> 15)) & (cap - 1));
    for (;;) {
      const int32_t o = KV[s];
      if (o < 0) { KX[s] = xi; KY[s] = yi; KZ[s] = zi; KV[s] = (int32_t)i; break; }
      if (KX[s] == xi && KY[s] == yi && KZ[s] == zi) { join(o, (int32_t)i); break; }
      s = (s + 1) & (cap - 1);
    }
  }
  // landmarks.ts:216 each part cut into LM_SHADOW_CHUNK m chunks by where its triangles stand; past maxParts every part in a chunk together; past it again, one hull
  std::vector<int32_t> lastIn(n);
  const auto chunkSteps = [&](bool byPart, std::vector<std::vector<XZv>>& parts) -> bool {
    parts.clear();
    std::unordered_map<uint64_t, int> ids;
    std::fill(lastIn.begin(), lastIn.end(), -1);
    double lastKey = NAN; int id = -1;
    for (size_t t = 0; t + 2 < I.size(); t += 3) {
      const uint32_t v0 = I[t], v1 = I[t + 1], v2 = I[t + 2];
      const int64_t h = high(v0) ? (int64_t)v0 : high(v1) ? (int64_t)v1 : high(v2) ? (int64_t)v2 : -1;
      if (h < 0) continue;
      const double gx = std::floor((WX[v0] + WX[v1] + WX[v2]) / 3 / LM_SHADOW_CHUNK), gz = std::floor((WZ[v0] + WZ[v1] + WZ[v2]) / 3 / LM_SHADOW_CHUNK);
      const uint64_t key = (byPart ? (uint64_t)find((int32_t)h) * 4294967296ULL : 0ULL) + (uint64_t)(((int64_t)gx + 32768) & 0xffff) * 65536ULL + (uint64_t)(((int64_t)gz + 32768) & 0xffff);
      if ((double)key != lastKey) {
        const auto got = ids.find(key);
        if (got != ids.end()) id = got->second;
        else { if ((int)parts.size() >= maxParts) return false; parts.emplace_back(); id = (int)parts.size() - 1; ids[key] = id; }
        lastKey = (double)key;
      }
      for (const uint32_t q : {v0, v1, v2}) {
        if (lastIn[q] == id) continue;
        lastIn[q] = id;
        parts[(size_t)id].push_back({WX[q], WZ[q]}); parts[(size_t)id].push_back({SX[q], SZ[q]});
      }
    }
    return true;
  };
  std::vector<std::vector<XZv>> parts;
  if (!chunkSteps(true, parts) && !chunkSteps(false, parts)) return whole();
  std::vector<std::vector<XZv>> out;
  for (const auto& pts : parts) {
    std::vector<XZv> h = shadows::hull(pts);
    if (h.size() >= 3) out.push_back(std::move(h));
  }
  return out;
}

inline double ringArea(const std::vector<XZv>& r) {
  double a = 0;
  for (size_t i = 0; i < r.size(); i++) { const XZv& p = r[i]; const XZv& q = r[(i + 1) % r.size()]; a += p.x * q.z - q.x * p.z; }
  return std::fabs(a / 2);
}

/**
 * landmarks.ts:1880-1901: the shadow (hard core into `core`, penumbra skirt into `skirts`) of a model that stands on the terrain: `under` = the footprint
 * it stands on, `mh` = the model's height (its highest local vertex), W / I its world vertices. Whichever of the footprint's hull and the model's own
 * hulls is smaller in area is drawn. Not called for a model with its own datum (baseY), standing on piles (deckAbove), a low one (< 6 m) or one that says
 * `shadow: false` (the caller's test, landmarks.ts:1879).
 */
struct Info { size_t hulls = 0; bool whole = false, usedModel = false; };
inline void landmarkShadow(MeshBuilder& core, MeshBuilder& skirts, const std::vector<shadows::XZv>& under, double mh, const std::vector<double>& W, const std::vector<uint32_t>& I,
                           const XZv& off, const std::function<double(double, double)>& groundAt, int maxParts, Info* info = nullptr, const std::vector<double>* local = nullptr) {
  Ring ur; for (const XZv& p : under) ur.push_back({p.x, p.z});
  const std::vector<XZv> fromFoot = shadows::shadowHull(ur, mh * 0.85, off);
  bool whole = false;
  const std::vector<std::vector<XZv>> fromModel = modelShadowHulls(W, I, off, groundAt, maxParts, &whole, local);
  const double fa = ringArea(fromFoot);
  const double pw = shadows::penumbra(mh * jsHypot({off.x, off.z}) * 0.6);  // soft-edged, one penumbra for the whole model
  const auto softHull = [&](const std::vector<XZv>& ring) {  // shadows.ts:581 softHull: a convex hull with one penumbra width for every vertex
    std::vector<XZw> pts; for (const XZv& p : ring) pts.push_back({p.x, p.z, pw});
    shadows::softPolygon(core, skirts, shadows::hull(pts), shadows::SHADOW_Y);
  };
  bool useModel = false;
  if (!fromModel.empty() && fromModel.size() <= LM_SHADOW_STACK_MAX) {
    if (unionArea(fromModel) < fa) useModel = true;
    else {
      std::vector<XZv> flat; for (const auto& r : fromModel) flat.insert(flat.end(), r.begin(), r.end());
      Ring fr; for (const XZv& p : flat) fr.push_back({p.x, p.z});
      useModel = ringArea(shadows::shadowHull(fr, 0, off)) > LM_SHADOW_SPREAD * fa;
    }
  }
  if (info) { info->hulls = fromModel.size(); info->whole = whole; info->usedModel = useModel; }
  if (useModel) for (const auto& r : fromModel) softHull(r);
  else softHull(fromFoot);
}

}  // namespace lmshadow
}  // namespace geo
