// ears.hpp — assetkit/dogkit/src/ears.ts: the ear chain layout (rewrites the rig's ear joints and tips), the leaf geometry, and the root primitives.
#pragma once
#include "shape.hpp"
namespace geo { namespace dogs {
struct EarMesh {   // ears.ts:19
  std::vector<double> positions, normals; std::vector<int> indices; std::vector<double> w; std::vector<int> side; std::vector<double> inner, along;
};
constexpr int EAR_NU = 26, EAR_NX = 9;   // ears.ts:34
struct EarLayout { std::vector<V3> pts, dirs; V3 inner, innerTop; double E, W; bool folded; double foldAt; };
using EarLayouts = EarLayout[2];   // L, R
struct EarLayoutPair { EarLayout s[2]; };
using Clearance = std::function<double(const V3&)>;

inline EarLayoutPair layoutEars(Rig& rig) {   // ears.ts:38
  const DogSpec& sp = rig.spec;
  const Frame& f = rig.headFrame;
  const double sk = rig.skullLen;
  const double E = lerpd(1.2, 0.95, sp.earLift) * sk * sp.earLength + sp.feathering * sp.furLength * 0.9;
  const double W = sk * jsPow(sp.earLength, 0.75) * sp.earWidth * lerpd(1.12, 0.9, sp.earLift) + sp.feathering * sp.furLength * 0.6;
  EarLayoutPair res;
  for (int si = 0; si < 2; si++) {
    const char* side = si == 0 ? "L" : "R";
    const double sx = si == 0 ? -1 : 1;
    auto H = [&](double x, double y, double z) { return norm(fdir(f, {sx * x, y, z})); };
    const double lift = sp.earLift;
    const V3 pend[3] = {H(1, 0.2, -0.05), H(0.22, -0.97, 0.1), H(0.03, -0.99, 0.12)};
    const V3 prick[3] = {H(0.32, 0.93, -0.12), H(0.3, 0.94, -0.1), H(0.28, 0.95, -0.06)};
    V3 dirs[3];
    for (int i = 0; i < 3; i++) dirs[i] = norm(lerp3(pend[i], prick[i], smoothstep(0, 1, lift)));
    const double fold = sp.earFold * smoothstep(0.25, 0.5, lift);
    const bool folded = fold > 0.05;
    const V3 fwd = fdir(f, {0, 0, 1});
    double foldAt = 1;
    if (folded) {
      const V3 base = norm(lerp3(H(0.5, 0.82, -0.02), prick[0], smoothstep(0.3, 1, lift)));
      const V3 axis = norm(cross(base, fwd));
      const V3 flap = norm(rotateV(base, axis, (95 + 65 * fold) * DEG));
      dirs[0] = base; dirs[1] = base; dirs[2] = flap;
      foldAt = lerpd(0.72, 0.32, fold);
    }
    if (sp.earBack > 0) {
      const V3 ax = fdir(f, {1, 0, 0});
      for (int i = 0; i < 3; i++) dirs[i] = norm(rotateV(dirs[i], ax, sp.earBack * (50 + 25 * i) * DEG * (1 - 0.3 * lift)));
    }
    double segs[3];
    if (folded) { segs[0] = foldAt * 0.55 * E; segs[1] = foldAt * 0.45 * E; segs[2] = (1 - foldAt) * E; }
    else { segs[0] = lerpd(0.1, 0.3, lift) * E; segs[1] = lerpd(0.45, 0.35, lift) * E; segs[2] = lerpd(0.45, 0.35, lift) * E; }
    const double sink = lerpd(0.2, 0.12, lift) * E;
    std::vector<V3> pts = {madd(rig.earBase[si], dirs[0], -sink)};
    for (int i = 0; i < 3; i++) pts.push_back(madd(pts[i], dirs[i], segs[i] + (i == 0 ? sink : 0)));
    const V3 inner = norm(lerp3(H(-1, 0, -0.42), H(0.35, 0.1, 0.93), smoothstep(0, 1, lift)));
    const V3 innerTop = norm(lerp3(H(-1, 0, 0.05), H(0.35, 0.1, 0.93), smoothstep(0, 1, lift)));
    res.s[si] = EarLayout{pts, {dirs[0], dirs[1], dirs[2]}, inner, innerTop, E, W, folded, foldAt};
    rig.joints[std::string("ear1_") + side] = pts[0];
    rig.joints[std::string("ear2_") + side] = pts[1];
    rig.joints[std::string("ear3_") + side] = pts[2];
    rig.tips[std::string("ear3_") + side] = pts[3];
  }
  return res;
}

// ears.ts:213 — the ear's outline: half-width (fraction of the widest) at u along the leaf
inline void earOutline(double u, double round, double lift, double out[2]) {
  const double tip = jsPow(jsMax(0, 1 - jsPow(u, 3)), 0.6);
  const double tri = (1 - 0.92 * u) * tip * (0.88 + 0.12 * smoothstep(0, 0.15, u));
  const double lobeT = (u - 0.48) / 0.52;
  const double lobe = std::sqrt(jsMax(0, 1 - lobeT * lobeT)) * 0.98 + 0.02 * (1 - u);
  const double sym = lerpd(tri, lobe, round * round);
  if (lift > 0.5) { out[0] = sym; out[1] = sym; return; }
  const double front = jsMin(1, (0.75 + 0.25 * (1 - u)) * tip * 1.0) * lerpd(0.8, 1, round);
  const double back = jsPow(jsMax(0, 1 - u), 0.8) * tip * 1.15;
  const double asym = 1 - round * round;
  out[0] = lerpd(sym, front, asym) * (0.7 + 0.3 * smoothstep(0, 0.18, u));
  out[1] = lerpd(sym, back, asym) * (0.3 + 0.7 * smoothstep(0.02, 0.32, u));
}

inline std::vector<PrimSpec> earRoots(const Rig& rig, const EarLayoutPair& layout) {   // ears.ts:243
  const DogSpec& sp = rig.spec;
  std::vector<PrimSpec> out;
  const double lift = sp.earLift;
  for (int si = 0; si < 2; si++) {
    const char* side = si == 0 ? "L" : "R";
    const EarLayout& L = layout.s[si];
    const double thick = lerpd(0.085, 0.06, lift) * L.E + sp.furLength * 0.3;
    const V3 end = lerp3(L.pts[0], L.pts[1], lerpd(1.0, 0.55, lift));
    const V3 a = lerp3(L.pts[0], end, 0.15);
    PB q(a, end, 0, 0, 0.035 * rig.skullLen, std::string("ear1_") + side, R_ear);
    q.p.kind = Kind::box; q.p.bx0 = L.W * lerpd(0.24, 0.34, lift); q.p.by0 = thick * 0.85; q.p.bx1 = L.W * lerpd(0.26, 0.36, lift); q.p.by1 = thick * 0.6; q.p.round = thick * 0.6;
    q.up(L.inner).fur(0.6);
    out.push_back(q.p);
  }
  return out;
}

inline V3 drape(const Clearance& clear, const V3& p, double margin, double amount, double hug = 0) {   // ears.ts:264
  V3 q = p;
  for (int it = 0; it < 8; it++) {
    const double f = clear(q);
    if (f >= margin && (hug <= 0 || f < margin * 1.15)) break;
    if (f >= margin) {
      const double e = margin * 0.5 + 1e-4;
      const V3 g = {clear({q[0] + e, q[1], q[2]}) - clear({q[0] - e, q[1], q[2]}), clear({q[0], q[1] + e, q[2]}) - clear({q[0], q[1] - e, q[2]}), clear({q[0], q[1], q[2] + e}) - clear({q[0], q[1], q[2] - e})};
      const double gl = hyp3(g);
      if (gl < 1e-9) break;
      q = madd(q, {-g[0] / gl, 0, -g[2] / gl * 0.5}, (f - margin) * hug * 0.85);
      continue;
    }
    const double e = margin * 0.5 + 1e-4;
    const V3 g = {clear({q[0] + e, q[1], q[2]}) - clear({q[0] - e, q[1], q[2]}), clear({q[0], q[1] + e, q[2]}) - clear({q[0], q[1] - e, q[2]}), clear({q[0], q[1], q[2] + e}) - clear({q[0], q[1], q[2] - e})};
    const double gl = hyp3(g);
    if (gl < 1e-9) break;
    q = madd(q, {g[0] / gl, g[1] / gl, g[2] / gl}, (margin - f) * amount);
  }
  return q;
}

inline EarMesh buildEars(const Rig& rig, const EarLayoutPair& layout, const Clearance& clear) {   // ears.ts:103
  const DogSpec& sp = rig.spec;
  EarMesh out;
  const double lift = sp.earLift;
  constexpr int NU = EAR_NU, NX = EAR_NX;
  for (int si = 0; si < 2; si++) {
    const EarLayout& L = layout.s[si];
    const std::vector<V3>& pts = L.pts; const V3 innerBottom = L.inner, innerTop = L.innerTop; const double E = L.E, W = L.W; const bool folded = L.folded; const double foldAt = L.foldAt;
    std::vector<V3> path = pts;
    for (int it = 0; it < (folded ? 1 : 3); it++) {
      std::vector<V3> np = {path[0]};
      for (size_t i = 0; i + 1 < path.size(); i++) { np.push_back(lerp3(path[i], path[i + 1], 0.25)); np.push_back(lerp3(path[i], path[i + 1], 0.75)); }
      np.push_back(path.back());
      path = np;
    }
    std::vector<double> cum = {0};
    for (size_t i = 1; i < path.size(); i++) cum.push_back(cum[i - 1] + hyp3(sub(path[i], path[i - 1])));
    const double total = cum.back();
    auto at = [&](double u) {
      const double d = u * total;
      size_t i = 1;
      while (i < cum.size() - 1 && cum[i] < d) i++;
      const double t = (d - cum[i - 1]) / jsOr1(cum[i] - cum[i - 1]);
      return lerp3(path[i - 1], path[i], t);
    };
    const double s1 = hyp3(sub(pts[1], pts[0])), s2 = hyp3(sub(pts[2], pts[1])), s3 = hyp3(sub(pts[3], pts[2]));
    const double jointU[3] = {0, s1 / (s1 + s2 + s3), (s1 + s2) / (s1 + s2 + s3)};
    const double thick = lerpd(0.085, 0.06, lift) * E + sp.furLength * 0.3;
    const double cup = lerpd(0.1, 0.35, lift);
    const double round = sp.earRound;
    const double startU = lift > 0.5 ? 0 : 0.07;
    std::vector<std::vector<V3>> mid; struct Fr { V3 n, w; double hw, tz; }; std::vector<Fr> frames;
    V3 nPrev{}; bool hasPrev = false;
    for (int iu = 0; iu < NU; iu++) {
      const double u = startU + (1 - startU) * ((double)iu / (NU - 1));
      const V3 p = at(u);
      const V3 tan = norm(sub(at(jsMin(1, u + 0.02)), at(jsMax(0, u - 0.02))));
      const V3 innerDir = norm(lerp3(innerTop, innerBottom, smoothstep(0.1, 0.65, u)));
      const V3 nD = norm(sub(innerDir, scale(tan, dot(innerDir, tan))));
      V3 n = nD;
      if (hasPrev) {
        const V3 nT = norm(sub(nPrev, scale(tan, dot(nPrev, tan))));
        n = dot(nT, nD) > 0.2 ? norm(lerp3(nT, nD, folded ? 0.05 : 0.5)) : nT;
      }
      nPrev = n; hasPrev = true;
      const V3 wdir = norm(cross(tan, n));
      double of_ob[2]; earOutline(u, round, lift, of_ob);
      const double of = of_ob[0], ob = of_ob[1];
      const double rag = (sp.feathering * sp.furLength * 0.25 * fbm(u * 6, si == 0 ? 1 : 7, 0, sp.seed + 17)) * smoothstep(0.2, 0.6, u);
      const double frontSign = jsOr1(jsSign(dot(cross(tan, n), rig.headFrame.z)));
      const double hwF = (W / 2) * of + rag * 0.5, hwB = (W / 2) * ob + rag;
      const double hw = (hwF + hwB) / 2;
      const double shift = (hwF - hwB) / 2 * frontSign;
      const double tz = thick * (0.45 + 0.55 * (1 - u)) * jsMin(1, 0.25 + 1.5 * jsMax(of, ob));
      frames.push_back({n, wdir, jsMax(0, hw), tz});
      const double curl = (1 - lift) * sp.earRound * 0.35;
      std::vector<V3> row;
      for (int j = 0; j < NX; j++) {
        const double x = jsCos(M_PI * j / (NX - 1));
        const double c = cup * hw * (1 - x * x);
        const double xf = x * frontSign;
        const double roll = curl * hw * jsMax(0, xf - 0.4) / 0.6 * smoothstep(0.25, 0.6, u) * (1 - smoothstep(0.75, 0.95, u));
        V3 q = add(madd(p, wdir, x * hw + shift), scale(n, -c + roll));
        if (u > 0.1) q = drape(clear, q, tz * 0.55 + 0.003 * E, smoothstep(0.1, 0.3, u), (1 - lift) * 0.3 * smoothstep(0.15, 0.3, u) * (1 - smoothstep(0.35, 0.55, u)));
        row.push_back(q);
      }
      mid.push_back(row);
    }
    const V3 outward = norm(fdir(rig.headFrame, {si == 0 ? -1.0 : 1.0, 0, 0}));
    auto hang = [&]() {
      if (lift > 0.5) return;
      for (int iu = 1; iu < NU; iu++) {
        const double u = startU + (1 - startU) * ((double)iu / (NU - 1));
        if (u < 0.2) continue;
        for (int j = 0; j < NX; j++) {
          const double deficit = dot(sub(mid[iu - 1][j], mid[iu][j]), outward) - 0.002 * E * 0;
          if (deficit > 0) mid[iu][j] = madd(mid[iu][j], outward, deficit * (1 - lift * 2));
        }
      }
    };
    hang();
    for (int pass = 0; pass < 3; pass++)
      for (int iu = 1; iu < NU - 1; iu++) for (int j = 1; j < NX - 1; j++) {
        const V3 a = mid[iu][j], avg = scale(add(add(mid[iu - 1][j], mid[iu + 1][j]), add(mid[iu][j - 1], mid[iu][j + 1])), 0.25);
        mid[iu][j] = lerp3(a, avg, 0.5);
      }
    hang();
    std::vector<std::vector<int>> rings;
    for (int iu = 0; iu < NU; iu++) {
      const double u = startU + (1 - startU) * ((double)iu / (NU - 1));
      const Fr& fr = frames[iu];
      std::vector<int> ring;
      const double t1 = smoothstep(jointU[1] - 0.1, jointU[1] + 0.1, u), t2 = smoothstep(jointU[2] - 0.1, jointU[2] + 0.1, u);   // weightsAlong
      const double wts[3] = {1 - t1, t1 - t2, t2};
      std::vector<std::pair<int, int>> order;
      for (int j = 0; j < NX; j++) order.push_back({j, 1});
      for (int j = NX - 2; j >= 1; j--) order.push_back({j, -1});
      for (const auto& jo : order) {
        const int j = jo.first; const double sgn = jo.second;
        const double th = M_PI * j / (NX - 1);
        const double x = jsCos(th), sy = jsSin(th) * sgn;
        const double half = fr.tz * 0.5 * jsPow(std::fabs(sy), 0.6) * jsSign(sy);
        const V3 pnt = madd(mid[iu][j], fr.n, half);
        const double edge = 1 - std::fabs(sy);
        const V3 nn = norm(add(scale(fr.n, sy == 0 ? 0 : jsSign(sy) * (1 - edge * 0.85)), scale(fr.w, x * (0.25 + edge * 1.2) * (fr.hw > 1e-5 ? 1 : 0))));
        const int vi = (int)(out.positions.size() / 3);
        out.positions.insert(out.positions.end(), pnt.begin(), pnt.end());
        out.normals.insert(out.normals.end(), nn.begin(), nn.end());
        out.w.push_back(wts[0]); out.w.push_back(wts[1]); out.w.push_back(wts[2]);
        out.side.push_back(si);
        out.inner.push_back(sy > 0.15 && !(folded && u > foldAt * 0.9) ? 1 : 0);
        out.along.push_back(u);
        ring.push_back(vi);
      }
      rings.push_back(ring);
    }
    const int R = (int)rings[0].size();
    for (int iu = 0; iu < NU - 1; iu++) for (int k = 0; k < R; k++) {
      const int a = rings[iu][k], b = rings[iu + 1][k], c = rings[iu + 1][(k + 1) % R], d = rings[iu][(k + 1) % R];
      for (int q : {a, b, c, a, c, d}) out.indices.push_back(q);
    }
  }
  return out;
}
}}
