// mouth.hpp — assetkit/dogkit/src/mouth.ts: the inside of the mouth (palate, floor, cheek walls, throat, tongue, teeth), skinned to head/jaw/tongue bones. Rewrites rig.joints tongue1/tongue2.
#pragma once
#include "ears.hpp"
namespace geo { namespace dogs {
inline double mouthY(const MouthLine& m, double z) {   // rig.ts:196
  if (z <= m.zC) return m.yC;
  if (z <= m.zMid) return m.yC + (m.yMid - m.yC) * (z - m.zC) / (m.zMid - m.zC);
  if (z <= m.zF) return m.yMid + (m.yF - m.yMid) * (z - m.zMid) / (m.zF - m.zMid);
  return m.yF;
}
struct MeshData { std::vector<float> positions, normals, colors; std::vector<uint32_t> indices; std::vector<float> matricesIndices, matricesWeights; };
struct MouthMesh : MeshData { double slide = 0, lift = 0; };
struct BoneW { int n = 0; int b[4] = {}; double w[4] = {}; };
inline BoneW bw1(const char* a, double wa) { BoneW r; r.n = 1; r.b[0] = boneIndexOf(a); r.w[0] = wa; return r; }
inline BoneW bw2(const char* a, double wa, const char* b, double wb) { BoneW r; r.n = 2; r.b[0] = boneIndexOf(a); r.w[0] = wa; r.b[1] = boneIndexOf(b); r.w[1] = wb; return r; }

inline MouthMesh buildMouth(Rig& rig, const Clearance& clear) {   // mouth.ts:34
  const DogSpec& sp = rig.spec; const Frame& hf = rig.headFrame; const double sk = rig.skullLen;
  const double T = 0.9 + rig.muzzleLen / sk;
  const MouthLine m = mouthLine(sp.jowls, T);
  auto H = [&](double x, double y, double z) { return fpt(hf, {x * sk, y * sk, z * sk}); };
  auto D = [&](double x, double y, double z) { return norm(fdir(hf, {x, y, z})); };
  std::vector<double> P, N, C, MI, MW;
  std::vector<std::vector<uint32_t>> parts; std::vector<uint32_t> cur;
  auto vert = [&](const V3& p, const V3& n, const V3& c, const BoneW& w) {
    const int i = (int)(P.size() / 3);
    P.insert(P.end(), p.begin(), p.end()); N.insert(N.end(), n.begin(), n.end());
    C.push_back(c[0]); C.push_back(c[1]); C.push_back(c[2]); C.push_back(1);
    for (int k = 0; k < 4; k++) { MI.push_back(k < w.n ? w.b[k] : 0); MW.push_back(k < w.n ? w.w[k] : 0); }
    return i;
  };
  auto quad = [&](int a, int b, int c, int d) { for (int q : {a, b, c, a, c, d}) cur.push_back((uint32_t)q); };
  auto endPart = [&]() { parts.push_back(cur); cur.clear(); };
  const double gap = 0.006;
  const double zBack = m.zC - 0.12;
  double zFront = T - 0.3;
  for (int it = 0; it < 80 && clear(H(0, mouthY(m, zFront), zFront)) < 0; it++) zFront += 0.01;
  zFront -= 0.025;
  auto halfWidth = [&](double z, double dy) {
    const double y = mouthY(m, z) + dy;
    double x = 0;
    for (int it = 0; it < 120 && clear(H(x, y, z)) < 0; it++) x += 0.006;
    return jsMax(0.03, x - 0.012);
  };
  const int NZ = 18, NX = 9;
  std::vector<double> zs, xeR, xeF, ys;
  for (int i = 0; i < NZ; i++) {
    const double t = (double)i / (NZ - 1);
    const double z = lerpd(zBack, zFront, t);
    zs.push_back(z); ys.push_back(mouthY(m, z));
    const double round = std::sqrt(jsMax(0.05, 1 - jsPow(t, 6)));
    const double r = halfWidth(z, 0.02), f = jsMin(r, halfWidth(z, -0.025));
    xeR.push_back(r * round); xeF.push_back(f * round);
  }
  const std::vector<double>& xe = xeF;
  const V3 palateC = {0.42, 0.17, 0.19}, floorC = {0.46, 0.2, 0.22}, wallC = {0.3, 0.11, 0.12}, throatC = {0.1, 0.035, 0.04};
  auto grid = [&](bool upper) {
    std::vector<std::vector<int>> rows;
    for (int i = 0; i < NZ; i++) {
      std::vector<int> row;
      for (int j = 0; j < NX; j++) {
        const double u = ((double)j / (NX - 1)) * 2 - 1;
        const double vault = upper ? gap + 0.07 * (1 - u * u) : -gap - 0.05 * (1 - u * u);
        const V3 p = H(u * (upper ? xeR[i] : xeF[i]), ys[i] + vault, zs[i]);
        const double ridge = upper ? 0.85 + 0.15 * jsSin(zs[i] * 70) : 1;
        const V3& c = upper ? palateC : floorC;
        row.push_back(vert(p, D(0, upper ? -1 : 1, 0), {c[0] * ridge, c[1] * ridge, c[2] * ridge}, bw1(upper ? "head" : "jaw", 1)));
      }
      rows.push_back(row);
    }
    for (int i = 0; i < NZ - 1; i++) for (int j = 0; j < NX - 1; j++) quad(rows[i][j], rows[i + 1][j], rows[i + 1][j + 1], rows[i][j + 1]);
    endPart();
    return rows;
  };
  const auto roof = grid(true);
  const auto floor = grid(false);
  const int WR = 4;
  auto wall = [&](const std::vector<int>& top, const std::vector<int>& bot, const V3& inward, const V3& color) {
    std::vector<std::vector<int>> cols;
    for (size_t k = 0; k < top.size(); k++) {
      const int a = top[k], b = bot[k];
      const V3 pa = {P[a * 3], P[a * 3 + 1], P[a * 3 + 2]}, pb = {P[b * 3], P[b * 3 + 1], P[b * 3 + 2]};
      std::vector<int> col;
      for (int r = 0; r <= WR; r++) {
        const double t = (double)r / WR;
        const V3 p = {pa[0] + (pb[0] - pa[0]) * t, pa[1] + (pb[1] - pa[1]) * t, pa[2] + (pb[2] - pa[2]) * t};
        col.push_back(vert(p, inward, color, bw2("head", 1 - t, "jaw", t)));
      }
      cols.push_back(col);
    }
    for (size_t k = 0; k + 1 < cols.size(); k++) for (int r = 0; r < WR; r++) quad(cols[k][r], cols[k + 1][r], cols[k + 1][r + 1], cols[k][r + 1]);
    endPart();
  };
  {
    std::vector<int> a, b, c, d;
    for (const auto& r : roof) { a.push_back(r[0]); c.push_back(r[NX - 1]); }
    for (const auto& r : floor) { b.push_back(r[0]); d.push_back(r[NX - 1]); }
    wall(a, b, D(1, 0, 0), wallC);
    wall(c, d, D(-1, 0, 0), wallC);
    wall(roof[0], floor[0], D(0, 0, 1), throatC);
  }
  double zJaw = T - 0.6;
  for (int it = 0; it < 120 && clear(H(0, mouthY(m, zJaw) - 0.06, zJaw)) < 0; it++) zJaw += 0.008;
  const double slide = 0.26, lift = 0.075;
  const double z0 = zBack + 0.05, z1 = zFront - 0.06;
  const double hingeRest = jsMax(z0 + 0.12, zJaw + 0.015 - slide);
  auto yT = [&](double z) { return mouthY(m, z) - gap - 0.05 + 0.02; };
  rig.joints["tongue1"] = H(0, yT(z0 + 0.04), z0 + 0.04);
  rig.joints["tongue2"] = H(0, yT(hingeRest), hingeRest);
  MouthMesh out; out.slide = slide * sk; out.lift = lift * sk;
  {
    const int NT = 18, NR = 12;
    std::vector<std::vector<int>> rings;
    for (int i = 0; i < NT; i++) {
      const double t = (double)i / (NT - 1);
      const double z = lerpd(z0, z1, t);
      const double y = yT(z);
      const int xi = (int)jsMin(NZ - 1, jsMax(0, jsRound(((z - zBack) / (zFront - zBack)) * (NZ - 1))));
      const double tip = std::sqrt(jsMax(0, 1 - jsPow(t, 4)));
      const double w = xe[xi] * 0.9 * std::sqrt(tip) + 0.004;
      const double th = 0.026 * (0.6 + 0.4 * tip);
      const double w2 = smoothstep(hingeRest - 0.025, hingeRest + 0.025, z);
      std::vector<int> ring;
      for (int k = 0; k < NR; k++) {
        const double a = ((double)k / NR) * M_PI * 2;
        const double cx = jsCos(a), cy = jsSin(a);
        const double groove = cy > 0 ? -0.006 * jsExp(-cx * cx * 30) : 0;
        const V3 p = H(cx * w, y + cy * th + groove, z);
        const V3 n = D(cx / jsMax(w, 1e-3), cy / th, 0);
        const V3 c = groove < -0.003 ? V3{0.62, 0.3, 0.35} : V3{0.78, 0.4, 0.46};
        ring.push_back(vert(p, n, c, bw2("tongue1", 1 - w2, "tongue2", w2)));
      }
      rings.push_back(ring);
    }
    for (int i = 0; i < NT - 1; i++) for (int k = 0; k < NR; k++) quad(rings[i][k], rings[i + 1][k], rings[i + 1][(k + 1) % NR], rings[i][(k + 1) % NR]);
    const auto& last = rings[NT - 1];
    V3 sum = {0, 0, 0};
    for (int v : last) sum = add(sum, V3{P[v * 3], P[v * 3 + 1], P[v * 3 + 2]});
    const int c = vert(scale(sum, 1.0 / NR), D(0, 0, 1), {0.78, 0.4, 0.46}, bw1("tongue2", 1));
    for (int k = 0; k < NR; k++) for (int q : {last[k], last[(k + 1) % NR], c}) cur.push_back((uint32_t)q);
    endPart();
  }
  const V3 ivory = {0.93, 0.9, 0.82};
  auto tooth = [&](const V3& base, const V3& dir, double len_, double r, const char* bone) {
    const int S = 7;
    const V3 tip = add(base, scale(dir, len_));
    const V3 u = norm(std::fabs(dir[1]) < 0.9 ? V3{dir[2], 0, -dir[0]} : V3{1, 0, 0});
    const V3 v = norm({dir[1] * u[2] - dir[2] * u[1], dir[2] * u[0] - dir[0] * u[2], dir[0] * u[1] - dir[1] * u[0]});
    std::vector<int> ring;
    for (int k = 0; k < S; k++) {
      const double a = ((double)k / S) * M_PI * 2;
      const V3 off = add(scale(u, jsCos(a) * r), scale(v, jsSin(a) * r));
      ring.push_back(vert(add(base, off), norm(off), ivory, bw1(bone, 1)));
    }
    const int t = vert(tip, dir, ivory, bw1(bone, 1));
    for (int k = 0; k < S; k++) for (int q : {ring[k], ring[(k + 1) % S], t}) cur.push_back((uint32_t)q);
  };
  const V3 up = D(0, 1, 0), down = D(0, -1, 0);
  const double zCan = zFront - 0.13;
  const double xiCan = jsRound(((zCan - zBack) / (zFront - zBack)) * (NZ - 1));
  const double xCan = xe[(int)jsMax(0, jsMin(NZ - 1, xiCan))] * 0.82;
  for (double sx : {-1.0, 1.0}) {
    tooth(H(sx * xCan, mouthY(m, zCan) + gap + 0.02, zCan), norm(add(down, D(0, 0, -0.15))), 0.065 * sk, 0.018 * sk, "head");
    tooth(H(sx * xCan * 0.9, mouthY(m, zCan + 0.04) - gap - 0.02, zCan + 0.04), norm(add(up, D(sx * 0.1, 0, 0.1))), 0.05 * sk, 0.016 * sk, "jaw");
    for (int k = 0; k < 3; k++) {
      const double zi = zFront - 0.035 - k * 0.012;
      const double xi = sx * (0.02 + k * 0.035);
      tooth(H(xi, mouthY(m, zi) + gap + 0.012, zi), down, 0.03 * sk, 0.011 * sk, "head");
      tooth(H(xi * 0.9, mouthY(m, zi - 0.01) - gap - 0.012, zi - 0.01), up, 0.026 * sk, 0.01 * sk, "jaw");
    }
  }
  endPart();
  out.positions.assign(P.begin(), P.end()); out.normals.assign(N.begin(), N.end()); out.colors.assign(C.begin(), C.end());
  out.matricesIndices.assign(MI.begin(), MI.end()); out.matricesWeights.assign(MW.begin(), MW.end());
  for (auto& part : parts) {
    orientLike(out.positions.data(), out.normals.data(), part.data(), part.size());
    out.indices.insert(out.indices.end(), part.begin(), part.end());
  }
  return out;
}
}}
