// avatarkit/mhbody.hpp — avatarkit/src/body/rig.ts, vec.ts, orient.ts, mhbody.ts (buildMakeHuman) and build.ts (buildAvatarGeometry): the MakeHuman body, its eyes,
// hair, brows, lashes, clothes and shoes as skinned buffers, at every quality ('low' = the crowd's, 'medium'/'high' = the rider's).
// Not ported (nothing the baked crowd or the rider's rest geometry reads): the facial-expression and hand-pose morph targets (buildMakeHuman's `morphs`
// = false; their only effect on the required buffers is nil), the hand shapes other than `relaxed`.
// Float32Array stores round to float at every write (vector<float>); Float64Array / plain arrays stay double. -ffp-contract=off.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

#include "../js_atrig.hpp"
#include "../js_trig.hpp"
#include "../jsnum.hpp"
#include "assets.hpp"
#include "jsmath.hpp"
#include "spec.hpp"

namespace geo {
namespace avatarkit {

using V3 = std::array<double, 3>;  // vec.ts:2
using F32 = std::vector<float>;
using U32 = std::vector<uint32_t>;

// vec.ts
inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline double dot(const V3& a, const V3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline double len(const V3& a) { return jsHypot({a[0], a[1], a[2]}); }
inline V3 norm(const V3& a) { double l = jsOr1(len(a)); return {a[0] / l, a[1] / l, a[2] / l}; }
inline V3 mirror(const V3& a) { return {-a[0], a[1], a[2]}; }
inline V3 rotate(const V3& v, const V3& axis, double angle) {  // vec.ts:33
  double c = jsCos(angle), s = jsSin(angle);
  double k = dot(axis, v) * (1 - c);
  V3 x = cross(axis, v);
  return {v[0] * c + x[0] * s + axis[0] * k, v[1] * c + x[1] * s + axis[1] * k, v[2] * c + x[2] * s + axis[2] * k};
}

// rig.ts:8  BONES
constexpr int N_BONES = 21;
inline const char* const BONES[N_BONES] = {"hips", "spine", "chest", "neck", "head", "shoulder.L", "upperArm.L", "forearm.L", "hand.L", "shoulder.R", "upperArm.R", "forearm.R", "hand.R",
                                           "thigh.L", "shin.L", "foot.L", "toes.L", "thigh.R", "shin.R", "foot.R", "toes.R"};
enum BoneIx { HIPS, SPINE, CHEST, NECK, HEAD, SHOULDER_L, UPPERARM_L, FOREARM_L, HAND_L, SHOULDER_R, UPPERARM_R, FOREARM_R, HAND_R, THIGH_L, SHIN_L, FOOT_L, TOES_L, THIGH_R, SHIN_R, FOOT_R, TOES_R };
// rig.ts:20  PARENT (indices into BONES; -1 = none)
constexpr int PARENT[N_BONES] = {-1, 0, 1, 2, 3, 2, 5, 6, 7, 2, 9, 10, 11, 0, 13, 14, 15, 0, 17, 18, 19};
inline int boneIndex(const std::string& n) { for (int i = 0; i < N_BONES; i++) if (n == BONES[i]) return i; return -1; }

struct Rig {  // rig.ts:38
  double height = 0, s = 0, muscle = 0, build = 0;
  std::array<V3, N_BONES> joints{};
  V3 armDir{}, legDir{};
  double upperArmLen = 0, forearmLen = 0, handLen = 0, thighLen = 0, shinLen = 0, footLen = 0, ankleH = 0, armAngle = 0, legAngle = 0, headH = 0;
  V3 headCenter{}, headR{};
  double chinY = 0, eyeY = 0, shoulderHalf = 0, hipHalf = 0, hipOuter = 0, crotchY = 0, chestDepth = 0;
  struct Torso { double y0 = 0, step = 0; std::vector<double> w; } torso;
};
// rig.ts:73  torsoHalfWidth
inline double torsoHalfWidth(const Rig& rig, double y) {
  const auto& t = rig.torso;
  double f = (y - t.y0) / t.step;
  double i = jsMax(0, jsMin((double)t.w.size() - 2, std::floor(f)));
  double u = jsMax(0, jsMin(1, f - i));
  size_t ii = (size_t)i;
  return t.w[ii] + (t.w[ii + 1] - t.w[ii]) * u;
}

// mhbody.ts:62  MeshPart (+ build.ts SkinnedMeshData.parts)
struct MeshPart {
  F32 positions, normals;
  U32 indices;
  F32 boneIndices, boneWeights;
  F32 parts;  // build.ts:99 partsOf: arm, leg, hand, foot membership per vertex
};
struct BodyMesh : MeshPart { F32 uvs; U32 src; F32 ao, tone; };
struct EyeMesh : MeshPart { F32 uvs; U32 cornea; };
struct ProxyMesh : MeshPart { std::string kind, id; F32 uvs; Json material; double zDepth = 0; std::optional<std::string> tint; };
struct AvatarGeometry { Rig rig; BodyMesh body; EyeMesh eyes; MeshPart cornea; F32 corneaUvs; std::vector<ProxyMesh> proxies; };

enum class Quality { Low, Medium, High };  // build.ts:20

// mhbody.ts:87  Worn
struct WornProxy { std::string kind, id; std::optional<std::string> tint; };

// mhbody.ts:93  lowBodyFor
inline std::string lowBodyFor(const AvatarSpec& spec) { return spec.macros[Gender] < 0.5 ? "female1605" : "male1591"; }
constexpr const char* MODESTY_BOTTOMS = "punkduck_sport_briefs";  // mhbody.ts:101
constexpr const char* MODESTY_TOP = "punkduck_sport_bra";
constexpr double COVER_CHEST = 0.1;  // mhbody.ts:104
// mhbody.ts:107  modestyFor
inline std::vector<WornProxy> modestyFor(const AvatarSpec& spec) {
  std::vector<std::string> slots;
  for (auto& c : spec.clothes) { const std::string* s = garmentSlot(c.id); slots.push_back(s ? *s : std::string("\x01")); }
  auto any = [&](const char* a, const char* b) { for (auto& s : slots) if (s == a || s == b) return true; return false; };
  std::vector<WornProxy> add;
  if (!any("bottoms", "outfits")) add.push_back({"clothes", MODESTY_BOTTOMS, std::nullopt});
  bool chest = spec.macros[Gender] < 0.5 || spec.macros[BreastSize] > COVER_CHEST;
  if (chest && !any("tops", "outfits")) add.push_back({"clothes", MODESTY_TOP, std::nullopt});
  return add;
}
// mhbody.ts:119  wornFor
inline std::vector<WornProxy> wornFor(const AvatarSpec& spec) {
  std::vector<WornProxy> w;
  if (spec.hair.id) w.push_back({"hair", *spec.hair.id, spec.hair.color});
  if (spec.eyebrows) w.push_back({"eyebrows", *spec.eyebrows, spec.hair.color});
  if (spec.eyelashes) w.push_back({"eyelashes", *spec.eyelashes, std::nullopt});
  w.push_back({"teeth", "teeth_base", std::nullopt});
  w.push_back({"tongue", "tongue01", std::nullopt});
  for (auto& m : modestyFor(spec)) w.push_back(m);
  for (auto& c : spec.clothes) w.push_back({"clothes", c.id, c.color});
  return w;
}

// mhbody.ts:141  fitProxy: Σ wᵢ·Pᵢ over three base vertices, plus an offset scaled by the body's own size
inline F32 fitProxy(const std::vector<double>& P, const std::vector<FitRow>& fit, const ScaleSpec& scale) {
  double sc[3];
  for (int k = 0; k < 3; k++) { int a = (int)scale.v[k][0], b = (int)scale.v[k][1]; double d = scale.v[k][2]; sc[k] = std::fabs(P[3 * a + k] - P[3 * b + k]) / d; }
  F32 out(fit.size() * 3);
  for (size_t i = 0; i < fit.size(); i++) {
    const double* r = fit[i].v;
    size_t a = (size_t)r[0], b = (size_t)r[1], c = (size_t)r[2];
    double wa = r[3], wb = r[4], wc = r[5];
    out[3 * i] = (float)(wa * P[3 * a] + wb * P[3 * b] + wc * P[3 * c] + r[6] * sc[0]);
    out[3 * i + 1] = (float)(wa * P[3 * a + 1] + wb * P[3 * b + 1] + wc * P[3 * c + 1] + r[7] * sc[1]);
    out[3 * i + 2] = (float)(wa * P[3 * a + 2] + wb * P[3 * b + 2] + wc * P[3 * c + 2] + r[8] * sc[2]);
  }
  return out;
}

// mhbody.ts:159  clothingLayer
inline double clothingLayer(const MhProxy& pr) {
  const std::string slot = pr.hasSlot ? pr.slot : "";
  if (slot == "socks") return 0;
  if (slot == "shoes") return pr.id.find("boot") != std::string::npos ? 3.5 : 1;
  if (slot == "bottoms") return 2;
  if (slot == "tops" || slot == "outfits") return 3;
  if (slot == "other") return 5;
  return 3;
}

// mhbody.ts:178  layerClothes: garments worn inside out, each pushed out along the body's normal until it clears what lies beneath
inline void layerClothes(const std::vector<double>& P, const F32& normals, const std::vector<const MhProxy*>& wear, std::vector<F32>& fitted) {
  const double GAP = 0.004;
  F32 clearance(P.size() / 3, 0.0f);
  std::vector<size_t> order;
  for (size_t k = 0; k < wear.size(); k++) if (wear[k]->kind == "clothes") order.push_back(k);
  std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
    double d = clothingLayer(*wear[a]) - clothingLayer(*wear[b]);
    if (d != 0) return d < 0;
    return a < b;
  });
  double prevLayer = -1;
  std::vector<std::pair<size_t, double>> pending;
  for (size_t k : order) {
    double layer = clothingLayer(*wear[k]);
    if (layer != prevLayer) { for (auto& p : pending) if (p.second > clearance[p.first]) clearance[p.first] = (float)p.second; pending.clear(); prevLayer = layer; }
    F32& pos = fitted[k];
    const auto& fit = wear[k]->fit;
    for (size_t i = 0; i < fit.size(); i++) {
      size_t a = (size_t)fit[i].v[0], b = (size_t)fit[i].v[1], c = (size_t)fit[i].v[2];
      double wa = fit[i].v[3], wb = fit[i].v[4], wc = fit[i].v[5];
      double nx = wa * normals[3 * a] + wb * normals[3 * b] + wc * normals[3 * c];
      double ny = wa * normals[3 * a + 1] + wb * normals[3 * b + 1] + wc * normals[3 * c + 1];
      double nz = wa * normals[3 * a + 2] + wb * normals[3 * b + 2] + wc * normals[3 * c + 2];
      double nl = jsOr1(jsHypot({nx, ny, nz}));
      nx /= nl; ny /= nl; nz /= nl;
      double bx = wa * P[3 * a] + wb * P[3 * b] + wc * P[3 * c];
      double by = wa * P[3 * a + 1] + wb * P[3 * b + 1] + wc * P[3 * c + 1];
      double bz = wa * P[3 * a + 2] + wb * P[3 * b + 2] + wc * P[3 * c + 2];
      double d = (pos[3 * i] - bx) * nx + (pos[3 * i + 1] - by) * ny + (pos[3 * i + 2] - bz) * nz;
      double under = jsMax(jsMax(wa > 0.05 ? clearance[a] : 0.0, wb > 0.05 ? clearance[b] : 0.0), wc > 0.05 ? clearance[c] : 0.0);
      if (under > 0 && d < under + GAP) {
        double push = under + GAP - d;
        pos[3 * i] = (float)(pos[3 * i] + nx * push);
        pos[3 * i + 1] = (float)(pos[3 * i + 1] + ny * push);
        pos[3 * i + 2] = (float)(pos[3 * i + 2] + nz * push);
        d = under + GAP;
      }
      if (d > 0) {
        if (wa > 0.2) pending.emplace_back(a, d);
        if (wb > 0.2) pending.emplace_back(b, d);
        if (wc > 0.2) pending.emplace_back(c, d);
      }
    }
  }
}

// mhbody.ts:221  isHat: /hat|cap|helmet|fedora|trilby|visor/i
inline bool isHat(const std::string& id) {
  std::string s = id;
  for (auto& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
  for (const char* k : {"hat", "cap", "helmet", "fedora", "trilby", "visor"}) if (s.find(k) != std::string::npos) return true;
  return false;
}
// mhbody.ts:296  fillCells
inline void fillCells(F32& cells, int S) {
  F32 src = cells;
  const float INF = INFINITY;
  for (int f = 0; f < 6; f++) for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) {
    if (std::isfinite(src[(f * S + j) * S + i])) continue;
    double m = INF;
    int n = 0;
    for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) {
      int jj = j + dj, ii = i + di;
      if ((dj || di) && jj >= 0 && jj < S && ii >= 0 && ii < S && std::isfinite(src[(f * S + jj) * S + ii])) { m = jsMin(m, src[(f * S + jj) * S + ii]); n++; }
    }
    if (n >= 5) cells[(f * S + j) * S + i] = (float)m;
  }
}
// mhbody.ts:233  hairUnderHats: per hair proxy index -> which vertices a hat covers (a hat = a clothes proxy whose id isHat)
inline std::map<size_t, std::vector<uint8_t>> hairUnderHats(const std::vector<const MhProxy*>& wear, const std::vector<F32>& fitted, const V3& center) {
  std::map<size_t, std::vector<uint8_t>> covered;
  const int S = 16;
  std::vector<size_t> hats;
  for (size_t k = 0; k < wear.size(); k++) if (wear[k]->kind == "clothes" && isHat(wear[k]->id)) hats.push_back(k);
  if (hats.empty()) return covered;
  auto cell = [&](double x, double y, double z, double* rOut) -> int {
    double dx = x - center[0], dy = y - center[1], dz = z - center[2];
    double r = jsOr1(jsHypot({dx, dy, dz}));  // (`|| 1e-9` in the TS)
    { double r0 = jsHypot({dx, dy, dz}); r = (r0 == 0 || std::isnan(r0)) ? 1e-9 : r0; }
    double ax = std::fabs(dx), ay = std::fabs(dy), az = std::fabs(dz);
    int f; double u, v;
    if (ax >= ay && ax >= az) { f = dx > 0 ? 0 : 1; u = dz / ax; v = dy / ax; }
    else if (ay >= az) { f = dy > 0 ? 2 : 3; u = dx / ay; v = dz / ay; }
    else { f = dz > 0 ? 4 : 5; u = dx / az; v = dy / az; }
    int i = (int)jsMin(S - 1, std::floor(((u + 1) / 2) * S)), j = (int)jsMin(S - 1, std::floor(((v + 1) / 2) * S));
    if (rOut) *rOut = r;
    return (f * S + j) * S + i;
  };
  F32 inner(6 * S * S, INFINITY);
  for (size_t k : hats) {
    const F32& pos = fitted[k];
    const auto& tri = wear[k]->tris;
    auto mark = [&](double x, double y, double z) { double r; int c = cell(x, y, z, &r); if (r < inner[c]) inner[c] = (float)r; };
    for (size_t t = 0; t < tri.size(); t += 3) {
      size_t a = 3 * (size_t)tri[t], b = 3 * (size_t)tri[t + 1], c = 3 * (size_t)tri[t + 2];
      double edge = jsMax(jsMax(jsHypot({(double)pos[a] - pos[b], (double)pos[a + 1] - pos[b + 1], (double)pos[a + 2] - pos[b + 2]}),
                                jsHypot({(double)pos[b] - pos[c], (double)pos[b + 1] - pos[c + 1], (double)pos[b + 2] - pos[c + 2]})),
                          jsHypot({(double)pos[c] - pos[a], (double)pos[c + 1] - pos[a + 1], (double)pos[c + 2] - pos[a + 2]}));
      int n = (int)jsMax(1, jsMin(40, std::ceil(edge / 0.004)));
      for (int i = 0; i <= n; i++) for (int j = 0; j <= n - i; j++) {
        double u = (double)i / n, v = (double)j / n, w = 1 - u - v;
        mark(u * pos[a] + v * pos[b] + w * pos[c], u * pos[a + 1] + v * pos[b + 1] + w * pos[c + 1], u * pos[a + 2] + v * pos[b + 2] + w * pos[c + 2]);
      }
    }
  }
  for (int pass = 0; pass < 2; pass++) fillCells(inner, S);
  for (size_t k = 0; k < wear.size(); k++) {
    if (wear[k]->kind != "hair") continue;
    const F32& pos = fitted[k];
    std::vector<uint8_t> under(pos.size() / 3);
    for (size_t i = 0; i < pos.size(); i += 3) under[i / 3] = std::isfinite(inner[cell(pos[i], pos[i + 1], pos[i + 2], nullptr)]) ? 1 : 0;
    covered[k] = std::move(under);
  }
  return covered;
}
inline U32 dropCovered(const U32& tri, const std::vector<uint8_t>& under) {  // mhbody.ts:305
  U32 kept;
  for (size_t t = 0; t < tri.size(); t += 3) if (!(under[tri[t]] && under[tri[t + 1]] && under[tri[t + 2]])) { kept.push_back(tri[t]); kept.push_back(tri[t + 1]); kept.push_back(tri[t + 2]); }
  return kept;
}

// mhbody.ts:313  proxyWeights: each vertex takes its three base vertices' weights, blended by its fitting weights
inline void proxyWeights(const std::vector<FitRow>& fit, const F32& bi, const F32& bw, F32& indices, F32& weights) {
  size_t n = fit.size();
  indices.assign(n * 4, 0.0f);
  weights.assign(n * 4, 0.0f);
  std::vector<std::pair<int, double>> acc;  // insertion-ordered Map<bone, weight>
  for (size_t i = 0; i < n; i++) {
    acc.clear();
    for (int q = 0; q < 3; q++) {
      size_t v = (size_t)fit[i].v[q];
      double w = fit[i].v[3 + q];
      if (w <= 0) continue;
      for (int s = 0; s < 4; s++) {
        double x = bw[4 * v + s];
        if (x > 0) {
          int bone = (int)bi[4 * v + s];
          bool found = false;
          for (auto& e : acc) if (e.first == bone) { e.second = e.second + w * x; found = true; break; }
          if (!found) acc.emplace_back(bone, 0.0 + w * x);
        }
      }
    }
    std::stable_sort(acc.begin(), acc.end(), [](const auto& p, const auto& q) { return p.second > q.second; });
    if (acc.size() > 4) acc.resize(4);
    double sum = 0;
    for (auto& e : acc) sum += e.second;
    if (sum == 0) sum = 1;
    for (size_t s = 0; s < acc.size(); s++) { indices[4 * i + s] = (float)acc[s].first; weights[4 * i + s] = (float)(acc[s].second / sum); }
    if (acc.empty()) { indices[4 * i] = (float)HEAD; weights[4 * i] = 1; }
  }
}

// mhbody.ts:1008  vertexNormals (Float32Array accumulation: every add rounds to float)
inline F32 vertexNormals(const F32& P, const U32& I) {
  F32 Nn(P.size(), 0.0f);
  for (size_t t = 0; t < I.size(); t += 3) {
    size_t a = 3 * (size_t)I[t], b = 3 * (size_t)I[t + 1], c = 3 * (size_t)I[t + 2];
    double ux = (double)P[b] - P[a], uy = (double)P[b + 1] - P[a + 1], uz = (double)P[b + 2] - P[a + 2];
    double vx = (double)P[c] - P[a], vy = (double)P[c + 1] - P[a + 1], vz = (double)P[c + 2] - P[a + 2];
    double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    for (size_t i : {a, b, c}) { Nn[i] = (float)(Nn[i] + nx); Nn[i + 1] = (float)(Nn[i + 1] + ny); Nn[i + 2] = (float)(Nn[i + 2] + nz); }
  }
  for (size_t i = 0; i < Nn.size(); i += 3) {
    double l = jsOr1(jsHypot({(double)Nn[i], (double)Nn[i + 1], (double)Nn[i + 2]}));
    Nn[i] = (float)(Nn[i] / l); Nn[i + 1] = (float)(Nn[i + 1] / l); Nn[i + 2] = (float)(Nn[i + 2] / l);
  }
  return Nn;
}

namespace detail {
inline V3 mean(const std::vector<double>& P, const std::vector<uint32_t>& ids) {  // mhbody.ts:785
  V3 c{0, 0, 0};
  for (uint32_t i : ids) { c[0] += P[3 * i]; c[1] += P[3 * i + 1]; c[2] += P[3 * i + 2]; }
  double n = (double)ids.size();
  return {c[0] / n, c[1] / n, c[2] / n};
}
struct AxisAngle { V3 axis; double angle; };
inline AxisAngle rotationOnto(const V3& a, const V3& b) {  // mhbody.ts:792
  V3 c = cross(a, b);
  double s = len(c);
  return {s > 1e-9 ? V3{c[0] / s, c[1] / s, c[2] / s} : V3{1, 0, 0}, jsAtan2(s, dot(a, b))};
}
inline V3 spin(const V3& p, const V3& pivot, const AxisAngle& r) {  // mhbody.ts:797
  V3 q = rotate(sub(p, pivot), r.axis, r.angle);
  return {q[0] + pivot[0], q[1] + pivot[1], q[2] + pivot[2]};
}
inline V3 blend(const V3& a, const V3& b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; }
inline V3 side(const V3& p, double sg) { return sg > 0 ? p : mirror(p); }
inline AxisAngle sideRot(const AxisAngle& r, double sg) { return sg > 0 ? r : AxisAngle{{r.axis[0], -r.axis[1], -r.axis[2]}, r.angle}; }

// mhbody.ts:523  relaxHands with HAND_SHAPES.relaxed (or 'hand-fist'): curl each finger into the shape, re-posing the mesh with the fingers' own weights
inline void relaxHands(std::vector<double>& P, bool fist = false) {
  const MhBase& A = mhBase();
  static const double RELAXED[5][3] = {{0.1, 0.2, 0.2}, {0.2, 0.3, 0.15}, {0.25, 0.35, 0.2}, {0.3, 0.4, 0.2}, {0.35, 0.45, 0.25}};
  static const double FIST[5][3] = {{0.45, 0.6, 0.55}, {1.45, 1.6, 0.9}, {1.5, 1.6, 0.9}, {1.5, 1.6, 0.9}, {1.5, 1.6, 0.9}};
  const auto& curl = fist ? FIST : RELAXED;
  static const double close_[5] = {0, 1, 0, 1, 1.5};  // TOGETHER
  const double thumbAmount = fist ? 1 : 0.7;
  const std::string thumbTo = fist ? "finger3-2" : "finger2-3";
  std::vector<double> P0 = P;
  for (double sg : {1.0, -1.0}) {
    auto J = [&](const std::string& name) -> V3 { return side(mean(P0, A.fingerJoints.at(name)), sg); };
    std::vector<V3> heads;
    for (auto& b : A.fingerBones) heads.push_back(J(b));
    auto tip = [&](int f) { return J(A.fingerBones[3 * f + 2] + ":tail"); };
    V3 along = norm(sub(tip(2), heads[3 * 2]));
    V3 across = norm(sub(heads[3 * 1], heads[3 * 4]));
    V3 palm = norm(sg > 0 ? cross(along, across) : cross(across, along));
    struct Turn { V3 pivot; AxisAngle r; };
    std::vector<std::vector<Turn>> turns;
    for (size_t b = 0; b < A.fingerBones.size(); b++) {
      int f = (int)(b / 3), k = (int)(b % 3);
      V3 toward = f == 0 ? norm(sub(palm, across)) : palm;
      V3 axis = norm(cross(f == 0 ? norm(sub(tip(f), heads[3 * f])) : along, toward));
      std::vector<Turn> chain;
      for (int i = k; i >= 0; i--) chain.push_back({heads[3 * f + i], {axis, curl[f][i]}});
      if (f > 0 && f != 2) {
        V3 fd = sub(tip(f), heads[3 * f]);
        double spread = jsAtan2(dot(cross(along, norm(fd)), palm), dot(along, norm(fd)));
        double offset = dot(sub(heads[3 * f], heads[3 * 2]), cross(palm, along));
        chain.push_back({heads[3 * f], {palm, -spread - jsAtan((close_[f] * offset) / len(fd))}});
      }
      turns.push_back(std::move(chain));
    }
    if (thumbAmount > 0) {
      auto move = [&](V3 p, int b) { for (auto& t : turns[b]) p = spin(p, t.pivot, t.r); return p; };
      int jb = -1;
      for (size_t i = 0; i < A.fingerBones.size(); i++) if (A.fingerBones[i] == thumbTo) jb = (int)i;
      V3 target = move(J(thumbTo), jb - 1);
      V3 bent = move(tip(0), 2);
      AxisAngle r = rotationOnto(norm(sub(bent, heads[0])), norm(sub(target, heads[0])));
      for (int b : {0, 1, 2}) turns[b].push_back({heads[0], {r.axis, r.angle * thumbAmount}});
    }
    for (auto& fw : A.fingerWeights) {
      size_t v = fw.first;
      if (P[3 * v] * sg <= 0) continue;
      V3 p{P[3 * v], P[3 * v + 1], P[3 * v + 2]};
      V3 d{0, 0, 0};
      const auto& list = fw.second;
      for (size_t i = 0; i < list.size(); i += 2) {
        V3 q = p;
        for (auto& t : turns[(size_t)list[i]]) q = spin(q, t.pivot, t.r);
        double w = list[i + 1];
        d[0] += (q[0] - p[0]) * w; d[1] += (q[1] - p[1]) * w; d[2] += (q[2] - p[2]) * w;
      }
      P[3 * v] += d[0]; P[3 * v + 1] += d[1]; P[3 * v + 2] += d[2];
    }
  }
}

// mhbody.ts:600  neighbours: each body vertex's neighbours (first-seen order)
inline const std::vector<std::vector<int>>& neighbours() {
  static const std::vector<std::vector<int>> nb = [] {
    const MhBase& A = mhBase();
    size_t n = A.positions.size() / 3;
    std::vector<std::vector<int>> lists(n);
    auto has = [](const std::vector<int>& l, int x) { return std::find(l.begin(), l.end(), x) != l.end(); };
    for (size_t t = 0; t < A.tris.size(); t += 3) for (int k = 0; k < 3; k++) {
      int a = (int)A.tris[t + k], b = (int)A.tris[t + ((k + 1) % 3)];
      if (!has(lists[a], b)) lists[a].push_back(b);
      if (!has(lists[b], a)) lists[b].push_back(a);
    }
    return lists;
  }();
  return nb;
}

// mhbody.ts:627  clothingBody: the body garments are fitted to — this body with the chest's curve eased
constexpr int CHEST_BRIDGE = 8, CHEST_SMOOTHING = 20;
constexpr double CAGE_REACH = 0.04;
inline std::vector<double> clothingBody(const std::vector<double>& P, const AvatarSpec& spec) {
  const MhBase& A = mhBase();
  size_t n = A.positions.size() / 3;
  std::vector<double> withChest(3 * n, 0.0), without(3 * n, 0.0);
  applyTargets(withChest, spec.macros, spec.modifiers);
  Macros noBreast = spec.macros;
  noBreast[BreastSize] = 0;
  applyTargets(without, noBreast, spec.modifiers);
  const auto& nb = neighbours();
  std::vector<double> normal(3 * n, 0.0);
  for (size_t t = 0; t < A.tris.size(); t += 3) {
    size_t a = 3 * (size_t)A.tris[t], b = 3 * (size_t)A.tris[t + 1], c = 3 * (size_t)A.tris[t + 2];
    double ux = P[b] - P[a], uy = P[b + 1] - P[a + 1], uz = P[b + 2] - P[a + 2];
    double vx = P[c] - P[a], vy = P[c + 1] - P[a + 1], vz = P[c + 2] - P[a + 2];
    double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    for (size_t at : {a, b, c}) { normal[at] += nx; normal[at + 1] += ny; normal[at + 2] += nz; }
  }
  for (size_t v = 0; v < n; v++) {
    size_t i = 3 * v;
    double l = jsHypot({normal[i], normal[i + 1], normal[i + 2]});
    if (l != 0 && !std::isnan(l)) for (int k = 0; k < 3; k++) normal[i + k] /= l;
  }
  std::vector<double> mag(n, 0.0);
  double most = 0;
  for (size_t v = 0; v < n; v++) {
    size_t i = 3 * v;
    double h = (withChest[i] - without[i]) * normal[i] + (withChest[i + 1] - without[i + 1]) * normal[i + 1] + (withChest[i + 2] - without[i + 2]) * normal[i + 2];
    mag[v] = jsMax(0, h);
    most = jsMax(most, mag[v]);
  }
  if (most < 0.005) return P;
  std::vector<int> active;
  {
    std::vector<uint8_t> seen(n, 0);
    std::vector<int> front;
    for (size_t v = 0; v < n; v++) if (mag[v] > 0 && !nb[v].empty()) { seen[v] = 1; front.push_back((int)v); active.push_back((int)v); }
    for (int ring = 0; ring < CHEST_BRIDGE + CHEST_SMOOTHING && !front.empty(); ring++) {
      std::vector<int> nextRing;
      for (int v : front) for (int u : nb[v]) if (!seen[u]) { seen[u] = 1; nextRing.push_back(u); active.push_back(u); }
      front = nextRing;
    }
  }
  if (active.empty()) return P;
  std::vector<double> cur = mag, next = mag;
  for (int pass = 0; pass < CHEST_BRIDGE; pass++) {
    for (int v : active) { double best = cur[v]; for (int u : nb[v]) if (cur[u] > best) best = cur[u]; next[v] = best; }
    cur = next;  // cur.set(next)
  }
  for (int pass = 0; pass < CHEST_BRIDGE; pass++) {
    for (int v : active) { double least = cur[v]; for (int u : nb[v]) if (cur[u] < least) least = cur[u]; next[v] = least; }
    cur = next;
  }
  for (int pass = 0; pass < CHEST_SMOOTHING; pass++) {
    for (int v : active) {
      const auto& list = nb[v];
      double sum = cur[v];
      for (int u : list) sum += cur[u];
      next[v] = sum / (double)(list.size() + 1);
    }
    std::swap(cur, next);
  }
  const double cell = CAGE_REACH;
  std::map<std::tuple<long long, long long, long long>, std::vector<int>> grid;
  auto keyOf = [&](size_t v) { return std::make_tuple((long long)std::floor(P[3 * v] / cell), (long long)std::floor(P[3 * v + 1] / cell), (long long)std::floor(P[3 * v + 2] / cell)); };
  double lo[3] = {INFINITY, INFINITY, INFINITY}, hi[3] = {-INFINITY, -INFINITY, -INFINITY};
  for (int v : active) {
    grid[keyOf((size_t)v)].push_back(v);
    for (int k2 = 0; k2 < 3; k2++) { lo[k2] = jsMin(lo[k2], P[3 * v + k2]); hi[k2] = jsMax(hi[k2], P[3 * v + k2]); }
  }
  std::vector<int> cage;
  for (size_t v = 0; v < n; v++) {
    if (!nb[v].empty()) continue;
    size_t i = 3 * v;
    if (P[i] < lo[0] - cell || P[i] > hi[0] + cell) continue;
    if (P[i + 1] < lo[1] - cell || P[i + 1] > hi[1] + cell) continue;
    if (P[i + 2] < lo[2] - cell || P[i + 2] > hi[2] + cell) continue;
    long long cx = (long long)std::floor(P[i] / cell), cy = (long long)std::floor(P[i + 1] / cell), cz = (long long)std::floor(P[i + 2] / cell);
    double sum = 0, weight = 0;
    double nrm[3] = {0, 0, 0};
    for (long long x = cx - 1; x <= cx + 1; x++) for (long long y = cy - 1; y <= cy + 1; y++) for (long long z = cz - 1; z <= cz + 1; z++) {
      auto it = grid.find(std::make_tuple(x, y, z));
      if (it == grid.end()) continue;
      for (int u : it->second) {
        double d = jsHypot({P[3 * u] - P[i], P[3 * u + 1] - P[i + 1], P[3 * u + 2] - P[i + 2]});
        if (d > CAGE_REACH) continue;
        double w = 1 - d / CAGE_REACH;
        sum += cur[u] * w;
        weight += w;
        for (int k = 0; k < 3; k++) nrm[k] += normal[3 * u + k] * w;
      }
    }
    if (weight == 0) continue;
    cur[v] = sum / weight;
    double l = jsHypot({nrm[0], nrm[1], nrm[2]});
    if (l == 0) continue;
    for (int k = 0; k < 3; k++) normal[i + k] = nrm[k] / l;
    mag[v] = jsMax(0, (withChest[i] - without[i]) * normal[i] + (withChest[i + 1] - without[i + 1]) * normal[i + 1] + (withChest[i + 2] - without[i + 2]) * normal[i + 2]);
    cage.push_back((int)v);
  }
  std::vector<double> out = P;
  std::vector<int> all = active;
  all.insert(all.end(), cage.begin(), cage.end());
  for (int v : all) {
    double extra = cur[v] - mag[v];
    if (extra <= 0) continue;
    for (int k = 0; k < 3; k++) out[3 * v + k] += normal[3 * v + k] * extra;
  }
  return out;
}

// mhbody.ts:448  complexion: per base vertex (redness, under-eye shade, beard area, blotch pattern)
inline F32 complexion(const std::vector<double>& P, const F32& eyes, const Rig& rig, const AvatarSpec& spec) {
  const MhBase& A = mhBase();
  size_t N = P.size() / 3;
  F32 out(N * 4, 0.0f);
  double h = rig.headH;
  double ex = 0, ey = 0, ez = 0, nEye = 0;
  for (size_t i = 0; i < eyes.size(); i += 3) if (eyes[i] > 0) { ex += eyes[i]; ey += eyes[i + 1]; ez += eyes[i + 2]; nEye++; }
  ex /= nEye; ey /= nEye; ez /= nEye;
  double mouthY = rig.chinY + 0.2135 * h;
  V3 nose{0, 0, -INFINITY}, chin{0, rig.chinY, 0}, ear{0, 0, 0};
  for (uint32_t v : A.used) {
    double x = P[3 * v], y = P[3 * v + 1], z = P[3 * v + 2];
    if (std::fabs(x) < 0.01 && y < ey && y > mouthY && z > nose[2]) nose = {0, y, z};
    if (std::fabs(x) < 0.01 && std::fabs(y - (rig.chinY + 0.03 * h)) < 0.02 * h && z > chin[2]) chin = {0, y, z};
    if (std::fabs(y - (ey - 0.02 * h)) < 0.05 * h && x > ear[0]) ear = {x, y, z};
  }
  V3 cheek{ex + 0.01 * h, ey - 0.13 * h, ez - 0.01 * h};
  V3 under{ex, ey - 0.055 * h, ez + 0.005 * h};
  V3 lid{ex, ey + 0.035 * h, ez + 0.01 * h};
  double seed = 0;
  for (int k = 0; k < N_MACROS; k++) seed = (double)toUint32(seed * 31 + jsRound(spec.macros[k] * 997));
  auto blotch = [&](double x, double y, double z) {
    double f = 38;
    return (jsSin(x * f * 1.3 + seed) * jsSin(y * f + seed * 0.7) * jsSin(z * f * 0.9 + seed * 1.3) + 0.5 * jsSin(x * f * 2.7 - seed) * jsSin(y * f * 2.1 + seed * 0.3)) * 0.66;
  };
  auto g = [](double d2, double r) { return jsExp(-d2 / (r * r)); };
  auto d2 = [](double x, double y, double z, const V3& c, double sx) {
    double a = std::fabs(x) - c[0] * sx, b = y - c[1], d = z - c[2];
    return a * a + b * b + d * d;
  };
  for (size_t v = 0; v < N; v++) {
    double x = P[3 * v], y = P[3 * v + 1], z = P[3 * v + 2];
    if (y < rig.chinY - 0.12 * h) continue;
    double onFace = y > rig.chinY - 0.05 * h ? 1 : 0.5;
    double red = 0.9 * g(d2(x, y, z, nose, 0), 0.03 * h) + 0.7 * g(d2(x, y, z, cheek, 1), 0.07 * h) + 0.6 * g(d2(x, y, z, ear, 1), 0.05 * h) +
                 0.4 * g(d2(x, y, z, chin, 0), 0.05 * h) + 0.35 * g(d2(x, y, z, lid, 1), 0.03 * h);
    double shade = g(d2(x, y, z, under, 1), 0.028 * h);
    double beard = jsMax(0, jsMin(1, (ey - 0.16 * h - y) / (0.08 * h))) * (z > ez - 0.12 * h ? 1 : 0) * (y > rig.chinY - 0.04 * h ? 1 : 0) *
                   jsMax(0, 1 - g(d2(x, y, z, V3{0, mouthY, nose[2] - 0.02 * h}, 0), 0.02 * h) * 1.5);
    out[4 * v] = (float)(jsMin(1, red) * onFace);
    out[4 * v + 1] = (float)shade;
    out[4 * v + 2] = (float)beard;
    out[4 * v + 3] = (float)(jsMax(-1, jsMin(1, blotch(x, y, z))) * onFace);
  }
  return out;
}
}  // namespace detail

// mhbody.ts:381  lowPolyBody: MakeHuman's low-poly body in place of the full one, fitted to the base body like any proxy
inline BodyMesh lowPolyBody(const MhProxy& pr, const std::vector<double>& P, const F32& welded, const F32& bi, const F32& bw, const std::vector<uint8_t>& hidden, const F32& tone,
                            const std::vector<double>& ao) {
  BodyMesh b;
  b.positions = fitProxy(P, pr.fit, pr.scale);
  proxyWeights(pr.fit, bi, bw, b.boneIndices, b.boneWeights);
  size_t n = pr.fit.size();
  b.normals.assign(n * 3, 0.0f);
  b.ao.assign(n, 0.0f);
  b.tone.assign(n * 4, 0.0f);
  b.src.assign(n, 0);
  std::vector<uint8_t> gone(n, 0);
  for (size_t i = 0; i < n; i++) {
    size_t refs[3] = {(size_t)pr.fit[i].v[0], (size_t)pr.fit[i].v[1], (size_t)pr.fit[i].v[2]};
    double wts[3] = {pr.fit[i].v[3], pr.fit[i].v[4], pr.fit[i].v[5]};
    double nx = 0, ny = 0, nz = 0, o = 0, sw = 0, best = -INFINITY;
    for (int q = 0; q < 3; q++) {
      size_t v = refs[q];
      double wt = wts[q];
      nx += wt * welded[3 * v]; ny += wt * welded[3 * v + 1]; nz += wt * welded[3 * v + 2];
      o += wt * (v < ao.size() ? ao[v] : 1.0);
      for (int k = 0; k < 4; k++) b.tone[4 * i + k] = (float)(b.tone[4 * i + k] + wt * tone[4 * v + k]);
      sw += wt;
      if (wt > best) { best = wt; b.src[i] = (uint32_t)v; }
    }
    double l = jsOr1(jsHypot({nx, ny, nz}));
    b.normals[3 * i] = (float)(nx / l); b.normals[3 * i + 1] = (float)(ny / l); b.normals[3 * i + 2] = (float)(nz / l);
    b.ao[i] = (float)jsMin(1, jsMax(0, o / (sw == 0 ? 1.0 : sw)));
    bool all = true;
    for (int q = 0; q < 3; q++) if (!(std::fabs(wts[q]) < 0.05 || hidden[refs[q]])) all = false;
    gone[i] = all ? 1 : 0;
  }
  for (size_t t = 0; t < pr.tris.size(); t += 3) {
    uint32_t x = pr.tris[t], y = pr.tris[t + 1], z = pr.tris[t + 2];
    if (gone[x] && gone[y] && gone[z]) continue;
    b.indices.push_back(x); b.indices.push_back(y); b.indices.push_back(z);
  }
  b.uvs.assign(pr.uv.begin(), pr.uv.end());
  return b;
}

struct MakeHumanMesh { Rig rig; BodyMesh body; EyeMesh eyes; std::vector<ProxyMesh> proxies; };

// mhbody.ts:314  buildMakeHuman(spec, worn, quality, morphs = false). `grip` 0..1: the 'hand-fist' morph blended into the rest pose for good (avatar.ts:195: 0.7 on a bike)
inline MakeHumanMesh buildMakeHuman(const AvatarSpec& spec, const std::vector<WornProxy>& worn, Quality quality, double grip = 0) {
  using namespace detail;
  const MhBase& A = mhBase();
  std::vector<const MhProxy*> wear; std::vector<std::shared_ptr<const MhProxy>> held;  // held: the cache may let them go meanwhile
  std::vector<std::optional<std::string>> tints;
  for (auto& w : worn) { held.push_back(loadProxy(w.kind, w.id)); wear.push_back(held.back().get()); tints.push_back(w.tint); }
  std::vector<double> P = A.positions;
  size_t N = P.size() / 3;
  applyTargets(P, spec.macros, spec.modifiers);
  // skin weights for every vertex
  F32 bi(N * 4, 0.0f), bw(N * 4, 0.0f);
  for (size_t v = 0; v < N; v++) {
    const auto& list = A.weights[v];
    double sum = 0;
    for (size_t s = 0; s < 4 && 2 * s < list.size(); s++) { bi[4 * v + s] = (float)list[2 * s]; bw[4 * v + s] = (float)list[2 * s + 1]; sum += list[2 * s + 1]; }
    for (size_t s = 0; s < 4; s++) bw[4 * v + s] = (float)(bw[4 * v + s] / sum);
  }
  auto wOf = [&](size_t v, const std::vector<int>& bones) {
    double w = 0;
    for (int s = 0; s < 4; s++) for (int b : bones) if (bi[4 * v + s] == (float)b) { w += bw[4 * v + s]; break; }
    return w;
  };
  auto j = [&](const char* name) { return mean(P, A.joints.at(name)); };
  // rest pose: straighten the elbows and knees
  {
    V3 S = j("upperarm01.L"), E = j("lowerarm01.L"), W = j("wrist.L");
    V3 H = j("upperleg01.L"), K = j("lowerleg01.L"), An = j("foot.L");
    AxisAngle armR = rotationOnto(norm(sub(W, E)), norm(sub(E, S)));
    AxisAngle legR = rotationOnto(norm(sub(An, K)), norm(sub(K, H)));
    V3 footShift = sub(spin(An, K, legR), An);
    for (double sg : {1.0, -1.0}) {
      const char* sd = sg > 0 ? "R" : "L";
      std::vector<int> arm = {boneIndex(std::string("forearm.") + sd), boneIndex(std::string("hand.") + sd)};
      std::vector<int> shin = {boneIndex(std::string("shin.") + sd)}, foot = {boneIndex(std::string("foot.") + sd), boneIndex(std::string("toes.") + sd)};
      V3 e = side(E, sg), kn = side(K, sg), fs = side(footShift, sg);
      AxisAngle aR = sideRot(armR, sg), lR = sideRot(legR, sg);
      for (size_t v = 0; v < N; v++) {
        V3 p{P[3 * v], P[3 * v + 1], P[3 * v + 2]};
        if (p[0] * sg <= 0) continue;
        V3 q = p;
        double wa = wOf(v, arm);
        if (wa > 0) q = blend(q, spin(p, e, aR), wa);
        double ws = wOf(v, shin);
        if (ws > 0) q = blend(q, spin(p, kn, lR), ws);
        double wf = wOf(v, foot);
        if (wf > 0) q = {q[0] + fs[0] * wf, q[1] + fs[1] * wf, q[2] + fs[2] * wf};
        P[3 * v] = q[0]; P[3 * v + 1] = q[1]; P[3 * v + 2] = q[2];
      }
    }
  }
  if (grip > 0) {
    std::vector<double> Q = P;
    relaxHands(P); relaxHands(Q, true);
    for (size_t i = 0; i < P.size(); i++) P[i] += (Q[i] - P[i]) * grip;
  } else relaxHands(P);
  // what the clothes hide, and the ground
  std::vector<uint8_t> hidden(N, 0);
  for (auto* pr : wear) for (uint32_t v : pr->deleteVerts) hidden[v] = 1;
  double floor_ = INFINITY;
  for (uint32_t v : A.used) if (!hidden[v]) floor_ = jsMin(floor_, P[3 * v + 1]);
  for (auto* pr : wear) {
    if (pr->kind != "clothes") continue;
    F32 q = fitProxy(P, pr->fit, pr->scale);
    for (size_t i = 1; i < q.size(); i += 3) floor_ = jsMin(floor_, q[i]);
  }
  double ankleZ = j("foot.L")[2];
  for (size_t v = 0; v < N; v++) { P[3 * v + 1] -= floor_; P[3 * v + 2] -= ankleZ; }

  // the rig
  V3 S = j("upperarm01.L"), E = j("lowerarm01.L"), W = j("wrist.L"), tip = j("finger3-3.L:tail");
  V3 H = j("upperleg01.L"), K = j("lowerleg01.L"), An = j("foot.L"), ball = j("toe3-1.L"), toeTip = j("toe3-3.L:tail");
  auto mid = [](const V3& p) { return V3{0, p[1], p[2]}; };
  Rig rig;
  rig.joints[HIPS] = mid(j("spine05"));
  rig.joints[SPINE] = mid(j("spine04"));
  rig.joints[CHEST] = mid(j("spine02"));
  rig.joints[NECK] = mid(j("neck01"));
  rig.joints[HEAD] = mid(j("head"));
  for (double sg : {1.0, -1.0}) {
    const char* sd = sg > 0 ? "R" : "L";
    auto set = [&](const char* nm, const V3& v) { rig.joints[boneIndex(std::string(nm) + "." + sd)] = v; };
    set("shoulder", side(j("clavicle.L"), sg));
    set("upperArm", side(S, sg));
    set("forearm", side(E, sg));
    set("hand", side(W, sg));
    set("thigh", side(H, sg));
    set("shin", side(K, sg));
    set("foot", side(An, sg));
    set("toes", side(ball, sg));
  }
  auto dominant = [&](size_t v) {
    float b = bi[4 * v], w = bw[4 * v];
    for (int s = 1; s < 4; s++) if (bw[4 * v + s] > w) { w = bw[4 * v + s]; b = bi[4 * v + s]; }
    return (int)b;
  };
  static const bool isArm[N_BONES] = {0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0};
  static const bool isLeg[N_BONES] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1};
  double crown = -INFINITY, hipOuter = 0, crotchY = H[1];
  for (uint32_t v : A.used) {
    double x = P[3 * v], y = P[3 * v + 1];
    int d = dominant(v);
    crown = jsMax(crown, y);
    if (std::fabs(y - H[1]) < 0.06 && !isArm[d]) hipOuter = jsMax(hipOuter, std::fabs(x));
    if (std::fabs(x) < 0.012 && y > K[1] && y < H[1] && !isArm[d]) crotchY = jsMin(crotchY, y);
  }
  double step = 0.01, y0 = jsMax(0, crotchY - 0.05);
  int rows = (int)(std::ceil((S[1] + 0.05 - y0) / step) + 1);
  std::vector<double> torsoW(rows, 0.0);
  for (uint32_t v : A.used) {
    int d = dominant(v);
    if (isArm[d] || isLeg[d]) continue;
    double kk = jsRound((P[3 * v + 1] - y0) / step);
    if (kk >= 0 && kk < rows) torsoW[(size_t)kk] = jsMax(torsoW[(size_t)kk], std::fabs(P[3 * v]));
  }
  for (int k = 1; k < rows; k++) if (torsoW[k] == 0) torsoW[k] = torsoW[k - 1];
  double chestFront = -INFINITY;
  for (uint32_t v : A.used) {
    double y = P[3 * v + 1];
    int d = dominant(v);
    if (isArm[d] || isLeg[d] || y > S[1] - 0.04 || y < S[1] - 0.3) continue;
    chestFront = jsMax(chestFront, P[3 * v + 2]);
  }
  // eyes: MakeHuman's proxy fitting against the posed base mesh
  F32 eyeP = fitProxy(P, A.eyes.fit, A.eyes.scale);
  F32 eyeBi, eyeBw;
  proxyWeights(A.eyes.fit, bi, bw, eyeBi, eyeBw);
  double eyeY = 0;
  for (size_t i = 1; i < eyeP.size(); i += 3) eyeY += eyeP[i] / ((double)eyeP.size() / 3);
  constexpr double EYE_V = 0.4825;  // mhbody.ts:46
  double headH = (crown - eyeY) / (1 - EYE_V);
  double z0 = INFINITY, z1 = -INFINITY, xr = 0;
  for (uint32_t v : A.used) {
    if (P[3 * v + 1] < eyeY) continue;
    z0 = jsMin(z0, P[3 * v + 2]); z1 = jsMax(z1, P[3 * v + 2]); xr = jsMax(xr, std::fabs(P[3 * v]));
  }
  V3 armDir = norm(sub(E, S)), legDir = norm(sub(K, H));
  rig.height = crown; rig.s = crown / 1.72; rig.muscle = spec.macros[Muscle]; rig.build = spec.macros[Weight];
  rig.armDir = armDir; rig.legDir = legDir;
  rig.upperArmLen = len(sub(E, S)); rig.forearmLen = len(sub(W, E)); rig.handLen = len(sub(tip, W));
  rig.thighLen = len(sub(K, H)); rig.shinLen = len(sub(An, K));
  rig.footLen = jsHypot({toeTip[0] - An[0], toeTip[2] - An[2]});
  rig.ankleH = An[1];
  rig.armAngle = jsAcos(jsMin(1, -armDir[1])); rig.legAngle = jsAcos(jsMin(1, -legDir[1]));
  rig.headH = headH; rig.chinY = crown - headH; rig.eyeY = eyeY;
  rig.headCenter = {0, crown - 0.45 * headH, (z0 + z1) / 2}; rig.headR = {xr, 0.45 * headH, (z1 - z0) / 2};
  rig.shoulderHalf = S[0]; rig.hipHalf = H[0]; rig.hipOuter = hipOuter; rig.crotchY = crotchY; rig.chestDepth = chestFront - S[2];
  rig.torso.y0 = y0; rig.torso.step = step; rig.torso.w = torsoW;

  // the body as rendered (split at uv seams), less what the clothes hide
  size_t n = A.renderSrc.size();
  BodyMesh body;
  body.src = A.renderSrc;
  body.positions.resize(n * 3);
  body.boneIndices.resize(n * 4);
  body.boneWeights.resize(n * 4);
  for (size_t i = 0; i < n; i++) {
    size_t v = body.src[i];
    body.positions[3 * i] = (float)P[3 * v]; body.positions[3 * i + 1] = (float)P[3 * v + 1]; body.positions[3 * i + 2] = (float)P[3 * v + 2];
    for (int s = 0; s < 4; s++) { body.boneIndices[4 * i + s] = bi[4 * v + s]; body.boneWeights[4 * i + s] = bw[4 * v + s]; }
  }
  for (size_t t = 0; t < A.renderTris.size(); t += 3) {
    uint32_t a = A.renderTris[t], b = A.renderTris[t + 1], c = A.renderTris[t + 2];
    if (hidden[body.src[a]] && hidden[body.src[b]] && hidden[body.src[c]]) continue;
    body.indices.push_back(a); body.indices.push_back(b); body.indices.push_back(c);
  }
  F32 welded;
  {
    F32 Pf(P.size());
    for (size_t i = 0; i < P.size(); i++) Pf[i] = (float)P[i];
    welded = vertexNormals(Pf, A.tris);
  }
  body.normals.resize(n * 3);
  for (size_t i = 0; i < n; i++) { size_t v = body.src[i]; body.normals[3 * i] = welded[3 * v]; body.normals[3 * i + 1] = welded[3 * v + 1]; body.normals[3 * i + 2] = welded[3 * v + 2]; }
  F32 tone = complexion(P, eyeP, rig, spec);
  body.uvs.assign(A.renderUv.begin(), A.renderUv.end());
  body.ao.resize(n);
  for (size_t i = 0; i < n; i++) { size_t v = body.src[i]; body.ao[i] = (float)(v < A.ao.size() ? A.ao[v] : 1.0); }
  body.tone.resize(n * 4);
  for (size_t i = 0; i < n; i++) for (int k = 0; k < 4; k++) body.tone[4 * i + k] = tone[4 * body.src[i] + k];
  if (quality == Quality::Low) body = lowPolyBody(*loadProxy("body", lowBodyFor(spec)), P, welded, bi, bw, hidden, tone, A.ao);

  // clothes are fitted to a body whose chest curve is eased; everything else follows the skin
  bool anyClothes = false;
  for (auto* pr : wear) if (pr->kind == "clothes") anyClothes = true;
  std::vector<double> dressBody = anyClothes ? clothingBody(P, spec) : P;
  std::vector<F32> fitted;
  for (auto* pr : wear) fitted.push_back(fitProxy(pr->kind == "clothes" ? dressBody : P, pr->fit, pr->scale));
  layerClothes(P, welded, wear, fitted);
  auto underHats = hairUnderHats(wear, fitted, rig.headCenter);
  std::vector<ProxyMesh> proxies;
  for (size_t k = 0; k < wear.size(); k++) {
    const MhProxy& pr = *wear[k];
    ProxyMesh pm;
    pm.positions = fitted[k];
    const U32* tri = &pr.tris;
    if (quality == Quality::Low) tri = pr.hasLow ? &pr.lodLow : pr.hasMedium ? &pr.lodMedium : &pr.tris;
    else if (quality == Quality::Medium) tri = pr.hasMedium ? &pr.lodMedium : &pr.tris;
    pm.indices = *tri;
    auto under = underHats.find(k);
    if (under != underHats.end()) pm.indices = dropCovered(pm.indices, under->second);
    proxyWeights(pr.fit, bi, bw, pm.boneIndices, pm.boneWeights);
    pm.normals = vertexNormals(pm.positions, pm.indices);
    pm.kind = pr.kind; pm.id = pr.id; pm.tint = tints[k];
    pm.uvs.assign(pr.uv.begin(), pr.uv.end());
    pm.material = pr.material; pm.zDepth = pr.zDepth;
    proxies.push_back(std::move(pm));
  }
  MakeHumanMesh out;
  out.rig = rig;
  out.body = std::move(body);
  out.eyes.positions = eyeP;
  out.eyes.indices = A.eyes.tris;
  out.eyes.normals = vertexNormals(eyeP, out.eyes.indices);
  out.eyes.cornea = A.eyesCornea;
  out.eyes.uvs.assign(A.eyesUv.begin(), A.eyesUv.end());
  out.eyes.boneIndices = eyeBi; out.eyes.boneWeights = eyeBw;
  out.proxies = std::move(proxies);
  return out;
}

// orient.ts:7  orientByNormals: every triangle faces the way the surface does at its corners
inline int orientByNormals(const F32& P, const F32& N, U32& indices) {
  int fixed = 0;
  for (size_t t = 0; t < indices.size(); t += 3) {
    size_t a = 3 * (size_t)indices[t], b = 3 * (size_t)indices[t + 1], c = 3 * (size_t)indices[t + 2];
    double ux = (double)P[b] - P[a], uy = (double)P[b + 1] - P[a + 1], uz = (double)P[b + 2] - P[a + 2];
    double vx = (double)P[c] - P[a], vy = (double)P[c + 1] - P[a + 1], vz = (double)P[c + 2] - P[a + 2];
    double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    double sx = (double)N[a] + N[b] + N[c], sy = (double)N[a + 1] + N[b + 1] + N[c + 1], sz = (double)N[a + 2] + N[b + 2] + N[c + 2];
    if (nx * sx + ny * sy + nz * sz > 0) { std::swap(indices[t + 1], indices[t + 2]); fixed++; }
  }
  return fixed;
}

// build.ts:99  partsOf: each vertex's arm, leg, hand and foot membership, from its skin weights
inline F32 partsOf(const F32& indices, const F32& weights) {
  size_t n = indices.size() / 4;
  F32 parts(n * 4, 0.0f);
  for (size_t v = 0; v < n; v++) for (int k = 0; k < 4; k++) {
    float w = weights[v * 4 + k];
    if (w == 0) continue;
    std::string name = BONES[(int)indices[v * 4 + k]];
    if (name.size() > 2 && name[name.size() - 2] == '.' && (name.back() == 'L' || name.back() == 'R')) name = name.substr(0, name.size() - 2);
    if (name == "shoulder" || name == "upperArm" || name == "forearm") parts[v * 4] = (float)(parts[v * 4] + w);
    if (name == "thigh" || name == "shin") parts[v * 4 + 1] = (float)(parts[v * 4 + 1] + w);
    if (name == "hand") parts[v * 4 + 2] = (float)(parts[v * 4 + 2] + w);
    if (name == "foot" || name == "toes") parts[v * 4 + 3] = (float)(parts[v * 4 + 3] + w);
  }
  return parts;
}
inline void skinned(MeshPart& m) { orientByNormals(m.positions, m.normals, m.indices); m.parts = partsOf(m.boneIndices, m.boneWeights); }  // build.ts:105

// build.ts:111  buildAvatarGeometry(spec, quality)
inline AvatarGeometry buildAvatarGeometry(const AvatarSpec& spec, Quality quality = Quality::Medium, double grip = 0) {
  MakeHumanMesh m = buildMakeHuman(spec, wornFor(spec), quality, grip);
  AvatarGeometry g;
  g.rig = m.rig;
  g.body = std::move(m.body);
  skinned(g.body);
  g.eyes = std::move(m.eyes);
  // (the corneas share the eyes' vertices, with their own triangles and buffers; copied before the eyes are oriented? no: after, as in the TS where
  //  `skinned(m.eyes)` has already run — the cornea slice copies positions/normals, which orientByNormals never changes)
  skinned(g.eyes);
  g.cornea.positions = g.eyes.positions;
  g.cornea.normals = g.eyes.normals;
  g.cornea.indices = g.eyes.cornea;
  g.cornea.boneIndices = g.eyes.boneIndices;
  g.cornea.boneWeights = g.eyes.boneWeights;
  skinned(g.cornea);
  g.corneaUvs = g.eyes.uvs;
  g.proxies = std::move(m.proxies);
  for (auto& p : g.proxies) skinned(p);
  return g;
}

// render/avatar.ts:386  skinTone(): the body's vertex colour (occlusion times the complexion, mixed by the spec's skin settings), 4 per vertex
inline F32 skinTone(const BodyMesh& body, const SkinSpec& skin) {
  size_t n = body.ao.size();
  F32 c(n * 4, 0.0f);
  const F32& t = body.tone;
  for (size_t i = 0; i < n; i++) {
    double o = 0.3 + 0.7 * body.ao[i];
    double red = t[4 * i] * skin.redness * 2, shade = t[4 * i + 1], bd = t[4 * i + 2] * skin.beard, bl = t[4 * i + 3] * skin.blotchiness * 0.07;
    double r = (1 + 0.05 * red - 0.05 * shade - 0.14 * bd) * (1 + bl);
    double g = (1 - 0.1 * red - 0.08 * shade - 0.1 * bd) * (1 + bl * 0.8);
    double b = (1 - 0.08 * red - 0.03 * shade - 0.02 * bd) * (1 + bl * 0.6);
    c[4 * i] = (float)(o * r); c[4 * i + 1] = (float)(o * g); c[4 * i + 2] = (float)(o * b); c[4 * i + 3] = 1;
  }
  return c;
}

}  // namespace avatarkit
}  // namespace geo
