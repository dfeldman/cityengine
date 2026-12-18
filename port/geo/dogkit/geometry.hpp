// geometry.hpp — assetkit/dogkit/src/geometry.ts (buildDogGeometry): rig -> primitives -> blended field grids (body, head, eye patches) -> surface nets -> projection -> merge -> mouth cut -> skin weights / regions -> shag ->
// ears -> assemble -> colour, AO, fur data -> mouth interior -> eyeballs. Float32Array writes are float here (every store rounds); the intermediate JS numbers are double. The game builds the 'low' quality
// (src/render/dog-walks.ts QUALITY), which has no eye patches (EYE_CELLS 0); medium/high are ported too.
#pragma once
#include <algorithm>
#include "color.hpp"
#include "surfacenets.hpp"
namespace geo { namespace dogs {
enum class Quality { low, medium, high };
inline int gridCells(Quality q) { return q == Quality::low ? 56 : q == Quality::medium ? 96 : 150; }
inline int headCells(Quality q) { return q == Quality::low ? 16 : q == Quality::medium ? 32 : 48; }
inline int eyeCells(Quality q) { return q == Quality::low ? 0 : q == Quality::medium ? 90 : 130; }

struct BodyMeshData : MeshData { std::vector<float> furData; };
struct DogGeometry {
  DogSpec spec; Quality quality = Quality::low; std::vector<BoneInfo> bones; BodyMeshData body; MeshData eyes, mouth;
  struct { double height, length; V3 nose, tail; std::vector<V3> eyes; V3 bmin, bmax; double tongueSlide, tongueLift; } measures;
  size_t vertices = 0, triangles = 0;
};

struct PolyMesh { std::vector<float> pos, nrm; std::vector<int> idx; };
struct OnlyBall { V3 c; double r; };
inline void growBox(V3& lo, V3& hi, const Prim& q, double kPad) {   // geometry.ts:322
  for (int a = 0; a < 3; a++) { lo[a] = std::min(lo[a], q.box[a] + kPad * q.k); hi[a] = std::max(hi[a], q.box[a + 3] - kPad * q.k); }
}
inline PolyMesh polygonize(const std::vector<Prim>& prims, const std::vector<Prim>& subs, const V3& lo, const V3& hi, double h, double kRef, const OnlyBall* only = nullptr) {   // geometry.ts:331
  const int nx = (int)std::ceil((hi[0] - lo[0]) / h) + 3, ny = (int)std::ceil((hi[1] - lo[1]) / h) + 3, nz = (int)std::ceil((hi[2] - lo[2]) / h) + 3;
  const double ox = lo[0] - h, oy = lo[1] - h, oz = lo[2] - h;
  std::vector<double> F((size_t)nx * ny * nz, 0.0);
  auto range = [&](const Prim& q, int r[6]) {
    r[0] = (int)std::max(0.0, std::floor((q.box[0] - ox) / h)); r[1] = (int)std::min((double)(nx - 1), std::ceil((q.box[3] - ox) / h));
    r[2] = (int)std::max(0.0, std::floor((q.box[1] - oy) / h)); r[3] = (int)std::min((double)(ny - 1), std::ceil((q.box[4] - oy) / h));
    r[4] = (int)std::max(0.0, std::floor((q.box[2] - oz) / h)); r[5] = (int)std::min((double)(nz - 1), std::ceil((q.box[5] - oz) / h));
  };
  for (const Prim& q : prims) {
    int r[6]; range(q, r);
    const double ik = 1 / q.k;
    for (int z = r[4]; z <= r[5]; z++) {
      const double pz = oz + z * h;
      for (int y = r[2]; y <= r[3]; y++) {
        const double py = oy + y * h;
        size_t idx = r[0] + (size_t)nx * (y + (size_t)ny * z);
        for (int x = r[0]; x <= r[1]; x++, idx++) {
          const double d = primDist(q, ox + x * h, py, pz);
          if (d * ik < 12) F[idx] += jsExp(-d * ik);
        }
      }
    }
  }
  std::vector<double> g(F.size());
  for (size_t i = 0; i < F.size(); i++) g[i] = F[i] > 0 ? -kRef * jsLog(F[i]) : 10 * kRef;
  for (const Prim& q : subs) {
    int r[6]; range(q, r);
    for (int z = r[4]; z <= r[5]; z++) for (int y = r[2]; y <= r[3]; y++) {
      size_t idx = r[0] + (size_t)nx * (y + (size_t)ny * z);
      for (int x = r[0]; x <= r[1]; x++, idx++) g[idx] = smax(g[idx], -primDist(q, ox + x * h, oy + y * h, oz + z * h), q.k);
    }
  }
  const RawMesh raw = surfaceNets({nx, ny, nz, ox, oy, oz, h, g.data()});
  const PrimIndex index(prims);
  auto field = [&](double x, double y, double z) { return fieldAt(index, kRef, x, y, z, &subs); };
  const size_t nv = raw.positions.size() / 3;
  PolyMesh m; m.pos.assign(raw.positions.begin(), raw.positions.end()); m.nrm.assign(nv * 3, 0.0f); m.idx = raw.indices;
  const double e = h * 0.35;
  for (size_t i = 0; i < nv; i++) {
    double x = m.pos[i * 3], y = m.pos[i * 3 + 1], z = m.pos[i * 3 + 2];
    if (only && jsHypot({x - only->c[0], y - only->c[1], z - only->c[2]}) > only->r) continue;
    double gx = 0, gy = 1, gz = 0;
    for (int it = 0; it < 3; it++) {
      const double f0 = field(x, y, z);
      gx = (field(x + e, y, z) - field(x - e, y, z)) / (2 * e);
      gy = (field(x, y + e, z) - field(x, y - e, z)) / (2 * e);
      gz = (field(x, y, z + e) - field(x, y, z - e)) / (2 * e);
      const double g2 = gx * gx + gy * gy + gz * gz;
      if (g2 < 1e-12 || it == 2) break;
      double step = f0 / g2;
      const double sl = std::fabs(step) * std::sqrt(g2);
      if (sl > h * 0.7) step *= (h * 0.7) / sl;
      x -= gx * step; y -= gy * step; z -= gz * step;
    }
    m.pos[i * 3] = (float)x; m.pos[i * 3 + 1] = (float)y; m.pos[i * 3 + 2] = (float)z;
    const double gl = jsOr1(jsHypot({gx, gy, gz}));
    m.nrm[i * 3] = (float)(gx / gl); m.nrm[i * 3 + 1] = (float)(gy / gl); m.nrm[i * 3 + 2] = (float)(gz / gl);
  }
  return m;
}
struct MergePart { const PolyMesh* m; std::function<bool(int, int, int)> keep; };
inline PolyMesh mergeMeshes(const std::vector<MergePart>& parts) {   // geometry.ts:416
  PolyMesh out;
  for (const MergePart& pt : parts) {
    const PolyMesh& m = *pt.m;
    std::vector<int> map(m.pos.size() / 3, -1);
    auto use = [&](int v) {
      if (map[v] < 0) {
        map[v] = (int)(out.pos.size() / 3);
        for (int k = 0; k < 3; k++) { out.pos.push_back(m.pos[v * 3 + k]); out.nrm.push_back(m.nrm[v * 3 + k]); }
      }
      return map[v];
    };
    for (size_t t = 0; t < m.idx.size(); t += 3) {
      const int a = m.idx[t], b = m.idx[t + 1], c = m.idx[t + 2];
      if (!pt.keep(a, b, c)) continue;
      const int ua = use(a), ub = use(b), uc = use(c);
      out.idx.push_back(ua); out.idx.push_back(ub); out.idx.push_back(uc);
    }
  }
  return out;
}
struct MouthCut { std::vector<int> indices; std::vector<float> zone, jaw; };
inline MouthCut cutMouth(const Rig& rig, std::vector<float>& pos, const std::vector<int>& idx) {   // geometry.ts:260
  const DogSpec& sp = rig.spec; const Frame& hf = rig.headFrame; const double sk = rig.skullLen;
  const double T = 0.9 + rig.muzzleLen / sk;
  const MouthLine m = mouthLine(sp.jowls, T);
  const size_t nv = pos.size() / 3;
  std::vector<float> hx(nv), hy(nv), hz(nv);
  for (size_t i = 0; i < nv; i++) {
    const double d0 = pos[i * 3] - hf.o[0], d1 = pos[i * 3 + 1] - hf.o[1], d2 = pos[i * 3 + 2] - hf.o[2];
    hx[i] = (float)((d0 * hf.x[0] + d1 * hf.x[1] + d2 * hf.x[2]) / sk);
    hy[i] = (float)((d0 * hf.y[0] + d1 * hf.y[1] + d2 * hf.y[2]) / sk);
    hz[i] = (float)((d0 * hf.z[0] + d1 * hf.z[1] + d2 * hf.z[2]) / sk);
  }
  MouthCut out; out.zone.assign(nv, 0.0f); out.jaw.assign(nv, 0.0f);
  std::vector<uint8_t> below(nv, 0), inCut(nv, 0);
  for (size_t i = 0; i < nv; i++) {
    if (hz[i] < m.zC - 0.14 || hy[i] > 0.12) continue;
    const double dy = hy[i] - mouthY(m, hz[i]);
    if (std::fabs(dy) > 0.3) continue;
    out.zone[i] = (float)(smoothstep(m.zC - 0.14, m.zC + 0.03, hz[i]) * (1 - smoothstep(0.18, 0.3, std::fabs(dy))));
    const bool hard = hz[i] > m.zC + 0.02;
    out.jaw[i] = (float)(hard ? (dy < 0 ? 1 : 0) : smoothstep(0.06, -0.06, dy));
    below[i] = dy < 0 ? 1 : 0;
    inCut[i] = hard && std::fabs(dy) < 0.15 ? 1 : 0;
  }
  std::vector<uint8_t> edge(nv, 0);
  for (size_t t = 0; t < idx.size(); t += 3) {
    const int a = idx[t], b = idx[t + 1], c = idx[t + 2];
    if (inCut[a] && inCut[b] && inCut[c] && !(below[a] == below[b] && below[b] == below[c])) { edge[a] = edge[b] = edge[c] = 1; continue; }
    out.indices.push_back(a); out.indices.push_back(b); out.indices.push_back(c);
  }
  const double gap = 0.006;
  for (size_t i = 0; i < nv; i++) {
    if (!edge[i]) continue;
    const double target = mouthY(m, hz[i]) + (below[i] ? -gap : gap);
    const double dy = (target - hy[i]) * sk;
    pos[i * 3] = (float)(pos[i * 3] + hf.y[0] * dy); pos[i * 3 + 1] = (float)(pos[i * 3 + 1] + hf.y[1] * dy); pos[i * 3 + 2] = (float)(pos[i * 3 + 2] + hf.y[2] * dy);
  }
  return out;
}
inline void top4(const std::vector<float>& bw, float* idx, float* val, int i) {   // geometry.ts:474
  std::vector<std::pair<int, double>> best;
  auto byW = [](const std::pair<int, double>& a, const std::pair<int, double>& c) { return a.second > c.second; };
  for (size_t b = 0; b < bw.size(); b++) {
    if (bw[b] <= 0) continue;
    if (best.size() < 4) { best.push_back({(int)b, bw[b]}); std::stable_sort(best.begin(), best.end(), byW); }
    else if (bw[b] > best[3].second) { best[3] = {(int)b, bw[b]}; std::stable_sort(best.begin(), best.end(), byW); }
  }
  double s = 0;
  for (auto& x : best) { if (x.second < best[0].second * 0.04) x.second = 0; s += x.second; }
  if (s <= 0) { idx[i * 4] = 0; val[i * 4] = 1; return; }
  for (int k = 0; k < 4; k++) {
    idx[i * 4 + k] = (float)(k < (int)best.size() ? best[k].first : 0);
    val[i * 4 + k] = (float)((k < (int)best.size() ? best[k].second : 0) / s);
  }
}
inline V3 boneDir(const Rig& rig, const std::string& name) {   // rig.ts:206
  const std::string* child = nullptr;
  for (const std::string& b : BONES()) {
    if (parentOf(b) == name && b.compare(0, 3, "ear") != 0 && b.compare(0, 5, "tail1") != 0 && b.compare(0, 7, "scapula") != 0 && b.compare(0, 5, "thigh") != 0) { child = &b; break; }
  }
  V3 tip;
  if (child) tip = rig.joints.at(*child);
  else { auto it = rig.tips.find(name); tip = it != rig.tips.end() ? it->second : rig.tips.at("nose"); }
  return norm(sub(tip, rig.joints.at(name)));
}
inline V3 combDir(const Rig& rig, const std::string& bone) {   // geometry.ts:489
  auto starts = [&](const char* s) { return bone.compare(0, std::strlen(s), s) == 0; };
  if (starts("tail") || starts("ear")) return boneDir(rig, bone);
  if (bone == "head" || bone == "jaw") return norm(add(scale(rig.headFrame.z, -1), V3{0, -0.2, 0}));
  if (starts("neck")) return norm({0, -0.6, -0.8});
  for (const char* s : {"scapula_", "upperarm_", "forearm_", "pastern_", "frontpaw_", "thigh_", "shin_", "hock_", "hindpaw_"}) if (starts(s)) return norm({0, -1, -0.15});
  return norm({0, -0.35, -1});
}
inline void smoothNormalsFromMesh(const std::vector<float>& pos, std::vector<float>& nrm, const std::vector<int>& idx, double keep) {   // geometry.ts:499
  std::vector<float> acc(nrm.size(), 0.0f);
  for (size_t t = 0; t < idx.size(); t += 3) {
    const int a = idx[t], b = idx[t + 1], c = idx[t + 2];
    const V3 ab = {pos[b * 3] - (double)pos[a * 3], pos[b * 3 + 1] - (double)pos[a * 3 + 1], pos[b * 3 + 2] - (double)pos[a * 3 + 2]};
    const V3 ac = {pos[c * 3] - (double)pos[a * 3], pos[c * 3 + 1] - (double)pos[a * 3 + 1], pos[c * 3 + 2] - (double)pos[a * 3 + 2]};
    const V3 fn = cross(ab, ac);
    for (int v : {a, b, c}) { acc[v * 3] = (float)(acc[v * 3] + fn[0]); acc[v * 3 + 1] = (float)(acc[v * 3 + 1] + fn[1]); acc[v * 3 + 2] = (float)(acc[v * 3 + 2] + fn[2]); }
  }
  for (size_t i = 0; i < nrm.size(); i += 3) {
    V3 m = norm({(double)acc[i], (double)acc[i + 1], (double)acc[i + 2]});
    if (m[0] * nrm[i] + m[1] * nrm[i + 1] + m[2] * nrm[i + 2] < 0) m = scale(m, -1);
    const V3 r = norm({nrm[i] * keep + m[0] * (1 - keep), nrm[i + 1] * keep + m[1] * (1 - keep), nrm[i + 2] * keep + m[2] * (1 - keep)});
    nrm[i] = (float)r[0]; nrm[i + 1] = (float)r[1]; nrm[i + 2] = (float)r[2];
  }
}

inline DogGeometry buildDogGeometry(const DogSpec& input, Quality quality = Quality::medium, int cellsOverride = 0) {   // geometry.ts:80
  DogGeometry G;
  const DogSpec spec = normalizeSpec(input);
  Rig rig = buildRig(spec);
  const EarLayoutPair earLayout = layoutEars(rig);
  std::vector<Prim> prims, subs;
  {
    std::vector<PrimSpec> all = bodyPrims(rig);
    const std::vector<PrimSpec> er = earRoots(rig, earLayout);
    all.insert(all.end(), er.begin(), er.end());
    for (const PrimSpec& s : all) { Prim q = makePrim(s); (q.sub ? subs : prims).push_back(q); }
  }
  const int B_head = boneIndexOf("head"), B_jaw = boneIndexOf("jaw");
  PrimIndex pidx(prims);
  const double sk = rig.skullLen;
  const double kBody = 0.032 * rig.D, kHead = 0.06 * sk;
  // eyes first
  const PlacedEyes placed = placeEyes(rig, [&](const V3& p) { return fieldAt(pidx, kHead, p[0], p[1], p[2], &subs); });
  const std::vector<Eye>& eyes = placed.eyes;
  const double eyeR = eyes[0].R;
  for (const PrimSpec& ps : placed.prims) { Prim q = makePrim(ps); (q.sub ? subs : prims).push_back(q); }
  pidx = PrimIndex(prims);
  const int cells = cellsOverride > 0 ? cellsOverride : gridCells(quality);
  V3 lo = {INFINITY, INFINITY, INFINITY}, hi = {-INFINITY, -INFINITY, -INFINITY};
  for (const Prim& q : prims) growBox(lo, hi, q, 3.5);
  const double hBody = jsMax(jsMax(hi[0] - lo[0], hi[1] - lo[1]), hi[2] - lo[2]) / cells;
  const PolyMesh body = polygonize(prims, subs, lo, hi, hBody, kBody);
  const double hHead = sk / headCells(quality);
  const V3 cut = rig.joints.at("head");
  const V3 cutN = norm(sub(rig.joints.at("head"), rig.joints.at("neck2")));
  const double ov = 2 * hBody;
  V3 hlo = {INFINITY, INFINITY, INFINITY}, hhi = {-INFINITY, -INFINITY, -INFINITY};
  for (const Prim& q : prims) if (q.bone == B_head || q.bone == B_jaw) growBox(hlo, hhi, q, 3.5);
  {
    const double r = 0.8 * sk + spec.furLength;
    for (int a2 = 0; a2 < 3; a2++) { hlo[a2] = std::min(hlo[a2], cut[a2] - r); hhi[a2] = std::max(hhi[a2], cut[a2] + r); }
  }
  const PolyMesh headM = polygonize(prims, subs, hlo, hhi, hHead, kHead);
  auto side = [&](const std::vector<float>& P, int i) { return (P[i * 3] - cut[0]) * cutN[0] + (P[i * 3 + 1] - cut[1]) * cutN[1] + (P[i * 3 + 2] - cut[2]) * cutN[2]; };
  const bool patches = eyeCells(quality) > 0;
  const double hEye = patches ? sk / eyeCells(quality) : 0;
  const double eyeOv = 2 * hHead;
  const double inner = jsMax(1.5 * eyeR - eyeOv / 2, 1.35 * eyeR), outer = inner + eyeOv;
  auto boxNear = [](const Prim& q, const V3& c, double r) { return !(c[0] + r < q.box[0] || c[1] + r < q.box[1] || c[2] + r < q.box[2] || c[0] - r > q.box[3] || c[1] - r > q.box[4] || c[2] - r > q.box[5]); };
  std::vector<PolyMesh> eyePatches;
  if (patches) for (const Eye& e : eyes) {
    const double r = outer + 3 * hEye;
    const V3 elo = {e.c[0] - r, e.c[1] - r, e.c[2] - r}, ehi = {e.c[0] + r, e.c[1] + r, e.c[2] + r};
    std::vector<Prim> pp, ss;
    for (const Prim& q : prims) if (boxNear(q, e.c, r)) pp.push_back(q);
    for (const Prim& q : subs) if (boxNear(q, e.c, r)) ss.push_back(q);
    const OnlyBall ob = {e.c, outer + 2 * hEye};
    eyePatches.push_back(polygonize(pp, ss, elo, ehi, hEye, kHead, &ob));
  }
  auto nearEye = [&](const std::vector<float>& P, int i) {
    double best = INFINITY;
    for (const Eye& e : eyes) best = jsMin(best, jsHypot({P[i * 3] - e.c[0], P[i * 3 + 1] - e.c[1], P[i * 3 + 2] - e.c[2]}));
    return best;
  };
  std::vector<MergePart> parts;
  parts.push_back({&body, [&](int a1, int b1, int c1) { return !(side(body.pos, a1) > ov / 2 && side(body.pos, b1) > ov / 2 && side(body.pos, c1) > ov / 2); }});
  parts.push_back({&headM, [&](int a1, int b1, int c1) {
    return !(side(headM.pos, a1) < -ov / 2 && side(headM.pos, b1) < -ov / 2 && side(headM.pos, c1) < -ov / 2)
        && !(!eyePatches.empty() && nearEye(headM.pos, a1) < inner && nearEye(headM.pos, b1) < inner && nearEye(headM.pos, c1) < inner);
  }});
  for (size_t k = 0; k < eyePatches.size(); k++) {
    const PolyMesh* m = &eyePatches[k]; const Eye* e = &eyes[k];
    parts.push_back({m, [m, e, outer](int a1, int b1, int c1) {
      auto dist = [&](int i) { return jsHypot({m->pos[i * 3] - e->c[0], m->pos[i * 3 + 1] - e->c[1], m->pos[i * 3 + 2] - e->c[2]}); };
      return !(dist(a1) > outer && dist(b1) > outer && dist(c1) > outer);
    }});
  }
  PolyMesh merged = mergeMeshes(parts);
  std::vector<float>& pos = merged.pos; std::vector<float>& nrm = merged.nrm;
  MouthCut mouth = cutMouth(rig, pos, merged.idx);
  const std::vector<int>& rawIdx = mouth.indices;
  const int nv = (int)(pos.size() / 3);
  const V3 hUp = fdir(rig.headFrame, {0, 1, 0});
  // skin weights, regions, fur
  const int NB = (int)BONES().size();
  std::vector<float> bw(NB), rwAll((size_t)nv * NREG, 0.0f), furMul(nv, 0.0f), wIdx((size_t)nv * 4, 0.0f), wVal((size_t)nv * 4, 0.0f);
  for (int i = 0; i < nv; i++) {
    const double x = pos[i * 3], y = pos[i * 3 + 1], z = pos[i * 3 + 2];
    std::fill(bw.begin(), bw.end(), 0.0f);
    const Prim* cs = onSub(subs, x, y, z, hHead * 0.6);
    if (cs) {
      rwAll[(size_t)i * NREG + cs->region] = 1;
      furMul[i] = 0;
      const bool floor_ = cs->region == R_mouth && nrm[i * 3] * hUp[0] + nrm[i * 3 + 1] * hUp[1] + nrm[i * 3 + 2] * hUp[2] > 0;
      bw[floor_ ? B_jaw : B_head] = 1;
      top4(bw, wIdx.data(), wVal.data(), i);
      continue;
    }
    double tot = 0, fur = 0;
    for (int qi : pidx.at(x, y, z)) {
      const Prim& q = pidx.prims[qi]; const double* b = q.box;
      if (x < b[0] || y < b[1] || z < b[2] || x > b[3] || y > b[4] || z > b[5]) continue;
      const double d = primDist(q, x, y, z);
      const double c = jsExp(-jsMax(-8 * q.k, d) / (q.k * 0.75));
      if (c < 1e-6) continue;
      if (q.bone2 >= 0) {
        const double t = smoothstep(0.35, 1, primT(q, x, y, z));
        bw[q.bone] = (float)(bw[q.bone] + c * (1 - t));
        bw[q.bone2] = (float)(bw[q.bone2] + c * t);
      } else bw[q.bone] = (float)(bw[q.bone] + c);
      float& rr = rwAll[(size_t)i * NREG + q.region]; rr = (float)(rr + c);
      fur += c * q.fur.value_or(1);
      tot += c;
    }
    if (tot > 0) { for (int r = 0; r < NREG; r++) { float& rr = rwAll[(size_t)i * NREG + r]; rr = (float)(rr / tot); } furMul[i] = (float)(fur / tot); }
    const double mz = mouth.zone[i];
    if (mz > 0) {
      double sum = 0;
      for (int b = 0; b < NB; b++) sum += bw[b];
      if (sum > 0) for (int b = 0; b < NB; b++) bw[b] = (float)(bw[b] * ((1 - mz) / sum));
      const double j = mouth.jaw[i];
      bw[B_jaw] = (float)(bw[B_jaw] + mz * j);
      bw[B_head] = (float)(bw[B_head] + mz * (1 - j));
    }
    top4(bw, wIdx.data(), wVal.data(), i);
  }
  // shagginess
  if (spec.furShag > 0.01 && spec.furLength > 0.004) {
    const double amp = spec.furShag * spec.furLength * 0.45;
    const double fq = 1 / (0.12 * rig.D + spec.furLength * 1.5);
    for (int i = 0; i < nv; i++) {
      const double x = pos[i * 3], y = pos[i * 3 + 1], z = pos[i * 3 + 2];
      const double f = fbm(x * fq, y * fq, z * fq, spec.seed + 71, 3);
      const double m = clampd(furMul[i] - 0.3) * amp * f;
      pos[i * 3] = (float)(pos[i * 3] + nrm[i * 3] * m);
      pos[i * 3 + 1] = (float)(pos[i * 3 + 1] + (nrm[i * 3 + 1] * m - std::fabs(m) * 0.3));
      pos[i * 3 + 2] = (float)(pos[i * 3 + 2] + nrm[i * 3 + 2] * m);
    }
    smoothNormalsFromMesh(pos, nrm, rawIdx, 0.5);
  }
  // ears
  std::vector<Prim> noEar; for (const Prim& q : prims) if (q.region != R_ear) noEar.push_back(q);
  const PrimIndex pidxNoEar(noEar);
  const Clearance headClear = [&](const V3& p) { return fieldAt(pidxNoEar, kHead, p[0], p[1], p[2]); };
  const EarMesh ears = buildEars(rig, earLayout, headClear);
  const int ne = (int)(ears.positions.size() / 3);
  const int total = nv + ne;
  std::vector<float> positions((size_t)total * 3), normals((size_t)total * 3), colors((size_t)total * 4, 0.0f), mIdx((size_t)total * 4, 0.0f), mW((size_t)total * 4, 0.0f), furData((size_t)total * 4, 0.0f);
  std::copy(pos.begin(), pos.end(), positions.begin()); std::copy(nrm.begin(), nrm.end(), normals.begin());
  std::copy(wIdx.begin(), wIdx.end(), mIdx.begin()); std::copy(wVal.begin(), wVal.end(), mW.begin());
  const int earBone[2][3] = {{boneIndexOf("ear1_L"), boneIndexOf("ear2_L"), boneIndexOf("ear3_L")}, {boneIndexOf("ear1_R"), boneIndexOf("ear2_R"), boneIndexOf("ear3_R")}};
  for (int i = 0; i < ne; i++) {
    const int o = nv + i;
    for (int k = 0; k < 3; k++) { positions[o * 3 + k] = (float)ears.positions[i * 3 + k]; normals[o * 3 + k] = (float)ears.normals[i * 3 + k]; }
    const int sd = ears.side[i];
    for (int k = 0; k < 3; k++) { mIdx[o * 4 + k] = (float)earBone[sd][k]; mW[o * 4 + k] = (float)ears.w[i * 3 + k]; }
    mIdx[o * 4 + 3] = (float)B_head; mW[o * 4 + 3] = 0;
  }
  std::vector<uint32_t> indices(rawIdx.size() + ears.indices.size());
  for (size_t i = 0; i < rawIdx.size(); i++) indices[i] = (uint32_t)rawIdx[i];
  for (size_t i = 0; i < ears.indices.size(); i++) indices[rawIdx.size() + i] = (uint32_t)(ears.indices[i] + nv);
  orientLike(positions.data(), normals.data(), indices.data(), rawIdx.size());
  orientLike(positions.data(), normals.data(), indices.data() + rawIdx.size(), ears.indices.size());
  // contact shadow
  std::vector<float> earShadow(nv, 0.0f);
  {
    std::vector<V3> casters;
    for (int i = 0; i < ne; i++) if (ears.inner[i] > 0.5 && i % 2 == 0) casters.push_back({ears.positions[i * 3], ears.positions[i * 3 + 1], ears.positions[i * 3 + 2]});
    const double reach = 0.22 * sk;
    V3 lo2 = {INFINITY, INFINITY, INFINITY}, hi2 = {-INFINITY, -INFINITY, -INFINITY};
    for (const V3& c : casters) for (int a = 0; a < 3; a++) { lo2[a] = std::min(lo2[a], c[a] - reach); hi2[a] = std::max(hi2[a], c[a] + reach); }
    for (int i = 0; i < nv; i++) {
      const double x = pos[i * 3], y = pos[i * 3 + 1], z = pos[i * 3 + 2];
      if (x < lo2[0] || y < lo2[1] || z < lo2[2] || x > hi2[0] || y > hi2[1] || z > hi2[2]) continue;
      double occ = 0;
      for (const V3& c : casters) {
        const double dx = c[0] - x, dy = c[1] - y, dz = c[2] - z;
        const double d = jsHypot({dx, dy, dz});
        if (d > reach) continue;
        const double facing = (dx * nrm[i * 3] + dy * nrm[i * 3 + 1] + dz * nrm[i * 3 + 2]) / jsOr1(d);
        if (facing <= 0) continue;
        occ = jsMax(occ, facing * (1 - d / reach));
      }
      earShadow[i] = (float)occ;
    }
  }
  // colour, AO, fur
  const Colorizer colorize(rig, eyes);
  float earRw[NREG] = {}; earRw[R_ear] = 1;
  const double aoDist[2] = {0.06 * rig.D, 0.16 * rig.D};
  const double kAo = 0.045 * rig.D;
  std::vector<V3> combCache(NB); std::vector<char> combSet(NB, 0);
  auto comb = [&](int b) -> const V3& { if (!combSet[b]) { combCache[b] = combDir(rig, BONES()[b]); combSet[b] = 1; } return combCache[b]; };
  const double furBase = spec.furLength;
  for (int i = 0; i < total; i++) {
    const V3 p = {positions[i * 3], positions[i * 3 + 1], positions[i * 3 + 2]};
    const V3 n = {normals[i * 3], normals[i * 3 + 1], normals[i * 3 + 2]};
    const bool isEar = i >= nv;
    const float* rw = isEar ? earRw : &rwAll[(size_t)i * NREG];
    const bool rootEar = !isEar && rw[R_ear] > 0.5;
    const V3 col = colorize(ColorSample{p, n, rw, isEar ? ears.inner[i - nv] : rootEar ? 0 : -1, isEar ? ears.along[i - nv] : 0});
    double ao = 1;
    if (!isEar) {
      double occ = 0;
      for (double d : aoDist) {
        const double f = fieldAt(pidx, kAo, p[0] + n[0] * d, p[1] + n[1] * d, p[2] + n[2] * d, &subs);
        occ += clampd(1 - f / d);
      }
      ao = 1 - 0.45 * clampd(occ / 2);
      ao *= 0.82 + 0.18 * clampd(0.5 + 0.5 * n[1]);
      ao *= 1 - 0.5 * earShadow[i];
    } else {
      const bool innerF = ears.inner[i - nv] > 0.5;
      ao = innerF ? 0.55 + 0.4 * smoothstep(0, 0.14 * sk, headClear(p)) : 0.97;
      ao *= 1 - 0.12 * ears.along[i - nv] * (innerF ? 1 : 0);
    }
    colors[i * 4] = (float)(col[0] * ao); colors[i * 4 + 1] = (float)(col[1] * ao); colors[i * 4 + 2] = (float)(col[2] * ao); colors[i * 4 + 3] = 1;
    double fl;
    V3 cd = {0, 0, 0};
    for (int k = 0; k < 4; k++) cd = madd(cd, comb((int)mIdx[i * 4 + k]), mW[i * 4 + k]);
    if (isEar) fl = furBase * (ears.inner[i - nv] > 0.5 ? 0.3 : 0.7) * (1 + spec.feathering);
    else {
      fl = furBase * furMul[i];
      const double fe = rwAll[(size_t)i * NREG + R_feather];
      fl = jsMax(fl, furBase * (1 + spec.feathering) * fe);
      if (rwAll[(size_t)i * NREG + R_nose] > 0.4) fl = 0;
      const size_t o = (size_t)i * NREG;
      const double face = (double)rwAll[o + R_muzzle] + rwAll[o + R_lip] + rwAll[o + R_jaw] + rwAll[o + R_brow] + rwAll[o + R_cheek] + rwAll[o + R_head] * 0.7;
      fl *= 1 - 0.9 * clampd(face);
      const double paw_ = rwAll[o + R_paw];
      fl *= 1 - 0.6 * clampd(paw_);
    }
    fl = fl > 1e-4 ? jsMin(jsMin(fl * 0.3 + 0.002, 0.012 + 0.012 * spec.furShag), 0.02 * rig.H + 0.006) : 0;
    if (isEar && spec.feathering > 0.2) fl = jsMax(fl, spec.furLength * spec.feathering * 0.45 * smoothstep(0.35, 0.9, ears.along[i - nv]));
    if (!isEar) { const size_t o = (size_t)i * NREG; if ((double)rwAll[o + R_lid] + rwAll[o + R_nostril] + rwAll[o + R_nose] > 0.3) fl = 0; }
    if (!isEar && fl > 0) for (const Eye& e : eyes) {
      const OpenDist od = openingDist(e, p);
      if (od.z > 0) fl *= smoothstep(0.1 * e.R, 0.45 * e.R, od.d);
    }
    cd = norm(cd);
    furData[i * 4] = (float)cd[0]; furData[i * 4 + 1] = (float)cd[1]; furData[i * 4 + 2] = (float)cd[2]; furData[i * 4 + 3] = (float)fl;
  }
  MouthMesh mouthMesh = buildMouth(rig, headClear);
  // eyeballs
  EyeballMesh balls = buildEyeballs(eyes, hexToRgb(spec.eyeColor), spec.seed);
  MeshData eyeMesh;
  eyeMesh.positions.assign(balls.positions.begin(), balls.positions.end()); eyeMesh.normals.assign(balls.normals.begin(), balls.normals.end()); eyeMesh.colors.assign(balls.colors.begin(), balls.colors.end());
  eyeMesh.indices.assign(balls.indices.begin(), balls.indices.end());
  const size_t ballN = eyeMesh.positions.size() / 3, half = eyeMesh.indices.size() / 2;
  orientLike(eyeMesh.positions.data(), eyeMesh.normals.data(), eyeMesh.indices.data(), half);
  orientLike(eyeMesh.positions.data(), eyeMesh.normals.data(), eyeMesh.indices.data() + half, eyeMesh.indices.size() - half);
  eyeMesh.matricesIndices.assign(ballN * 4, 0.0f); eyeMesh.matricesWeights.assign(ballN * 4, 0.0f);
  for (size_t i = 0; i < ballN; i++) { eyeMesh.matricesIndices[i * 4] = (float)B_head; eyeMesh.matricesWeights[i * 4] = 1; }
  for (const std::string& name : BONES()) { const std::string par = parentOf(name); G.bones.push_back({name, par.empty() ? -1 : boneIndexOf(par), rig.joints.at(name)}); }
  V3 bmin = {INFINITY, INFINITY, INFINITY}, bmax = {-INFINITY, -INFINITY, -INFINITY};
  for (int i = 0; i < total; i++) for (int a = 0; a < 3; a++) { const double v = positions[i * 3 + a]; if (v < bmin[a]) bmin[a] = v; if (v > bmax[a]) bmax[a] = v; }
  G.spec = spec; G.quality = quality;
  G.body.positions = std::move(positions); G.body.normals = std::move(normals); G.body.colors = std::move(colors); G.body.indices = std::move(indices);
  G.body.matricesIndices = std::move(mIdx); G.body.matricesWeights = std::move(mW); G.body.furData = std::move(furData);
  const double tSlide = mouthMesh.slide, tLift = mouthMesh.lift;
  G.eyes = std::move(eyeMesh);
  static_cast<MeshData&>(G.mouth) = std::move(static_cast<MeshData&>(mouthMesh));
  G.measures = {rig.H, rig.L, rig.tips.at("nose"), rig.tips.at("tail"), {}, bmin, bmax, tSlide, tLift};
  for (const Eye& e : eyes) G.measures.eyes.push_back(e.c);
  G.vertices = (size_t)total + (G.eyes.positions.size() + G.mouth.positions.size()) / 3;
  G.triangles = (G.body.indices.size() + G.eyes.indices.size() + G.mouth.indices.size()) / 3;
  return G;
}
}}
