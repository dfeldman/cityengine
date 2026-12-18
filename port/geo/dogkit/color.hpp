// color.hpp — assetkit/dogkit/src/color.ts: per-vertex coat colour (patterns in anatomical coordinates, white markings, mask, nose/lip/pad/lid details).
#pragma once
#include "eyes.hpp"
#include "mouth.hpp"
namespace geo { namespace dogs {
inline V3 hexToRgb(const std::string& hex) {   // color.ts:16
  const long n = std::strtol(hex.c_str() + 1, nullptr, 16);
  return {(double)((n >> 16) & 255) / 255, (double)((n >> 8) & 255) / 255, (double)(n & 255) / 255};
}
inline V3 mixc(const V3& a, const V3& b, double t) { return {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; }
inline V3 mulc(const V3& a, double s) { return {a[0] * s, a[1] * s, a[2] * s}; }
struct ColorSample { V3 p, n; const float* rw; double earInner, earAlong; };
struct Colorizer {   // makeColorizer(rig, eyes): the closure's captured constants
  const Rig& rig; const std::vector<Eye>& eyes; const DogSpec& sp;
  double H, D, hE, zFront, zRear, cw, sk, mz, tailLen, seed, ps, zW, tipZ;
  Frame hf; V3 base, mark, white, nose, pad, skinPink, maskCol, tail1; V3 EH[2];
  Colorizer(const Rig& r, const std::vector<Eye>& e) : rig(r), eyes(e), sp(r.spec) {
    H = rig.H; D = rig.D; hE = rig.hE; zFront = rig.zFront; zRear = rig.zRear; cw = rig.chestHalfW; hf = rig.headFrame; sk = rig.skullLen; mz = rig.muzzleLen; tailLen = rig.tailLen;
    base = hexToRgb(sp.baseColor); mark = hexToRgb(sp.markColor); white = hexToRgb(sp.whiteColor); nose = hexToRgb(sp.noseColor);
    pad = mixc(nose, {0.12, 0.1, 0.09}, 0.5); skinPink = {0.82, 0.6, 0.58}; maskCol = mixc(nose, base, 0.15);
    seed = sp.seed; ps = sp.patternScale; zW = rig.joints.at("spine3")[2]; tail1 = rig.joints.at("tail1");
    tipZ = 0.9 + mz / sk;
    for (int s = -1; s <= 1; s += 2) EH[s < 0 ? 0 : 1] = eyeH(s);
  }
  V3 toHead(const V3& p) const { const V3 d = sub(p, hf.o); return {dot(d, hf.x) / sk, dot(d, hf.y) / sk, dot(d, hf.z) / sk}; }
  V3 eyeH(int sx) const { const Eye* f = nullptr; for (const Eye& q : eyes) if (q.side == sx) { f = &q; break; } if (!f) f = &eyes[0]; return toHead(f->c); }
  double distEye(const V3& h, int sx, double dx = 0, double dy = 0, double dz = 0) const { const V3& e = EH[sx < 0 ? 0 : 1]; return jsHypot({h[0] - e[0] - sx * dx, h[1] - e[1] - dy, h[2] - e[2] - dz}); }
  double whiteField(const ColorSample& c) const {   // color.ts:73
    const V3& p = c.p; double rw[NREG]; for (int q_ = 0; q_ < NREG; q_++) rw[q_] = c.rw[q_];   // JS adds doubles, not floats
    const double legW = rw[R_frontleg] + rw[R_hindleg] + rw[R_paw];
    const double hb = (p[1] - hE) / D;
    double w = 1.2;
    if (legW > 0.3) w = jsMin(w, 0.03 + 0.55 * clampd(p[1] / jsMax(hE, 0.3 * H)));
    if (p[2] > zW - 0.5 * D && hb < 0.75) w = jsMin(w, 0.1 + 2.2 * std::fabs(p[0]) / cw + 0.8 * clampd(hb - 0.1) + 1.2 * clampd((zW - p[2]) / D));
    if (rw[R_tail] + rw[R_feather] > 0.4 && tailLen > 0) {
      const double t = hyp3(sub(p, tail1)) / tailLen;
      w = jsMin(w, 0.12 + 1.6 * clampd(1 - t));
    }
    const V3 h = toHead(p);
    const double headW = rw[R_head] + rw[R_muzzle] + rw[R_jaw] + rw[R_lip] + rw[R_brow] + rw[R_cheek] + rw[R_nose];
    if (headW > 0.4) {
      double eyeGuard = 0;
      for (int sx : {-1, 1}) eyeGuard = jsMax(eyeGuard, 1 - smoothstep(0.12, 0.24, distEye(h, sx)));
      w = jsMin(w, 0.2 + 0.9 * clampd((0.95 - h[2]) / 0.45) + 1.4 * clampd(h[1] - 0.0) + 0.7 * eyeGuard);
      w = jsMin(w, 0.28 + 4.5 * std::fabs(h[0]) + 0.15 * clampd(0.6 - h[2]) + 0.5 * eyeGuard);
    }
    if (hb < 0.35 && legW < 0.5 && headW < 0.3) w = jsMin(w, 0.36 + 1.2 * hb + 0.5 * std::fabs(p[0]) / cw);
    if (rw[R_neck] > 0.4) w = jsMin(w, 0.5 + 0.1 * (1 - dot(c.n, {0, -1, 0})));
    w = jsMin(w, 0.72 + 0.3 * fbm(p[0] * 3 / (D * ps), p[1] * 3 / (D * ps), p[2] * 3 / (D * ps), seed + 5));
    return w + 0.05 * fbm(p[0] * 9 / D, p[1] * 9 / D, p[2] * 9 / D, seed + 3);
  }
  V3 operator()(const ColorSample& c) const {   // color.ts:107
    const V3& p = c.p; const V3& n = c.n; double rw[NREG]; for (int q_ = 0; q_ < NREG; q_++) rw[q_] = c.rw[q_];
    const double hb = (p[1] - hE) / D;
    const double headW = rw[R_head] + rw[R_muzzle] + rw[R_jaw] + rw[R_lip] + rw[R_brow] + rw[R_cheek] + rw[R_nose];
    const double legW = rw[R_frontleg] + rw[R_hindleg] + rw[R_paw];
    const V3 h = toHead(p);
    const bool isEar = c.earInner >= 0;
    V3 col = base;
    const std::string& pat = sp.coatPattern;
    if (pat == "tanPoints") {
      double t = 0;
      if (headW > 0.3) {
        t = jsMax(t, smoothstep(0.78, 0.95, h[2]) * (1 - smoothstep(0.05, 0.2, h[1] - (-0.1))) * 1.0);
        t = jsMax(t, (rw[R_muzzle] + rw[R_lip] + rw[R_jaw]) > 0.5 ? 1 : 0);
        t = jsMax(t, rw[R_cheek] * smoothstep(0.0, -0.15, h[1]) * 2);
        for (int sx : {-1, 1}) { const double d = distEye(h, sx, -0.04, 0.15, -0.06); t = jsMax(t, 1 - smoothstep(0.06, 0.1, d)); }
      }
      if (p[2] > zW - 0.1 * D && hb < 0.8 && hb > 0.1 && headW < 0.3) {
        const double d = jsHypot({(std::fabs(p[0]) - 0.35 * cw) / cw, (hb - 0.55) * 1.2, (p[2] - (zFront - 0.05 * D)) / D * 0.8});
        t = jsMax(t, 1 - smoothstep(0.28, 0.38, d));
      }
      if (legW > 0.3) t = jsMax(t, 1 - smoothstep(0.55, 0.8, p[1] / jsMax(hE, 0.2 * H)));
      if (legW > 0.3 && hb < 0.3) t = jsMax(t, smoothstep(0.3, 0.7, -n[0] * jsSign(p[0])));
      const double dv = jsHypot({p[0], p[1] - (tail1[1] - 0.15 * D), p[2] - tail1[2]}) / D;
      t = jsMax(t, 1 - smoothstep(0.12, 0.2, dv));
      if (rw[R_tail] > 0.4) t = jsMax(t, smoothstep(0.2, 0.6, -n[1]) * 0.9);
      col = mixc(base, mark, clampd(t));
    } else if (pat == "saddle") {
      const double along = (p[2] - zRear) / (zFront - zRear);
      const double edge = 0.42 + 0.12 * fbm(p[0] * 4 / D, p[1] * 4 / D, p[2] * 4 / D, seed + 9);
      double t = smoothstep(edge - 0.05, edge + 0.05, hb) * smoothstep(0.02, 0.12, along) * (1 - smoothstep(0.7, 0.82, along));
      if (rw[R_tail] > 0.4) t = jsMax(t, smoothstep(-0.2, 0.3, n[1]));
      t *= 1 - clampd(headW * 2) * 0.8;
      if (rw[R_neck] > 0.3) t = jsMax(t, smoothstep(0.2, 0.7, n[1] + 0.1) * 0.85);
      if (isEar) t = jsMax(t, 0.85);
      if (legW > 0.3) t *= 1 - smoothstep(0.5, 0.8, 1 - p[1] / jsMax(hE, 0.25 * H));
      col = mixc(base, mark, clampd(t));
    } else if (pat == "sable") {
      const double up = smoothstep(-0.1, 0.8, n[1]);
      const double noise = 0.5 + 0.5 * fbm(p[0] * 6 / D, p[1] * 6 / D, p[2] * 6 / D, seed + 11);
      double t = up * clampd(0.3 + 0.9 * clampd(hb - 0.3)) * noise;
      if (isEar) t = jsMax(t, 0.6 + 0.4 * c.earAlong);
      if (rw[R_tail] > 0.4) t = jsMax(t, 0.5 * up);
      if (headW > 0.4 && h[2] > 0.75) t *= 0.4;
      col = mixc(base, mark, clampd(t));
    } else if (pat == "countershade") {
      const double edge = 0.5 + 0.1 * fbm(p[0] * 3 / D, p[1] * 3 / D, p[2] * 3 / D, seed + 13);
      double t = 1 - smoothstep(edge - 0.08, edge + 0.08, hb + 0.25 * n[1]);
      if (legW > 0.3) t = jsMax(t, 1 - smoothstep(0.6, 1.0, p[1] / hE) + smoothstep(0.2, 0.6, -n[0] * jsSign(p[0])));
      if (rw[R_tail] > 0.4) t = smoothstep(0.1, -0.4, n[1]);
      if (headW > 0.4) {
        const double cap = smoothstep(0.05, 0.25, h[1] - 0.25 * jsMax(0, h[2] - 0.45)) * (1 - smoothstep(0.08, 0.04, std::fabs(h[0]) - 0.05) * 0);
        const double peak = 1 - smoothstep(0.05, 0.1, std::fabs(h[0])) * smoothstep(0.5, 0.9, h[2]);
        t = 1 - cap * peak * (h[2] < 0.95 ? 1 : 0);
        for (int sx : {-1, 1}) { const double d = distEye(h, sx); if (d < 0.11) t = jsMin(t, smoothstep(0.08, 0.11, d)); }
      }
      if (isEar) t = c.earInner > 0.5 ? 0.7 : 0;
      col = mixc(base, mark, clampd(t));
    } else if (pat == "brindle") {
      const double warp = fbm(p[0] * 3 / D, p[1] * 3 / D, p[2] * 3 / D, seed + 21) * 2.2;
      const double s = jsSin((p[2] * 0.4 + p[1] * 1.0) / (0.045 * D * ps) * M_PI + warp * 3);
      const double t = smoothstep(0.25, 0.55, s) * (1 - clampd(headW * 1.5) * 0.6);
      col = mixc(base, mark, t);
    } else if (pat == "merle") {
      const V3 dil = mixc(base, white, 0.5);
      const double sc = 0.22 * D * ps;
      const double big = fbm(p[0] / sc, p[1] / sc, p[2] / sc, seed + 31, 3);
      const double small = fbm(p[0] / (sc * 0.35), p[1] / (sc * 0.35), p[2] / (sc * 0.35), seed + 37, 2);
      const double t = smoothstep(0.12, 0.2, big) + smoothstep(0.38, 0.45, small);
      col = mixc(dil, base, clampd(t));
    } else if (pat == "spotted") {
      const double cell = 0.11 * D * ps;
      const double q[3] = {p[0] / cell, p[1] / cell, p[2] / cell};
      double best = 9;
      const double fx = std::floor(q[0]), fy = std::floor(q[1]), fz = std::floor(q[2]);
      double rad = 0.3;
      for (int dz = -1; dz <= 1; dz++) for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        const double X = fx + dx, Y = fy + dy, Z = fz + dz;
        const double cx = X + 0.5 + 0.4 * hash3(X, Y, Z, seed + 41), cy = Y + 0.5 + 0.4 * hash3(X, Y, Z, seed + 42), cz = Z + 0.5 + 0.4 * hash3(X, Y, Z, seed + 43);
        const double d = jsHypot({q[0] - cx, q[1] - cy, q[2] - cz});
        if (d < best) { best = d; rad = 0.22 + 0.14 * hash3(X, Y, Z, seed + 44); }
      }
      const double r = rad * (headW > 0.4 || legW > 0.4 ? 0.75 : 1);
      const double t = 1 - smoothstep(r - 0.03, r + 0.03, best);
      col = mixc(base, mark, isEar ? jsMax(t, 0.6) : t);
    } else if (pat == "patched") {
      const double sc = 0.45 * D * ps;
      const double f = fbm(p[0] / sc, p[1] / sc, p[2] / sc, seed + 51, 3);
      double t = smoothstep(0.02, 0.08, f);
      if (isEar) t = 1;
      if (headW > 0.4 && std::fabs(h[0]) > 0.12 && h[2] < 0.9) t = jsMax(t, 0.9);
      col = mixc(base, mark, t);
    }
    if (sp.mask > 0 && headW > 0.3) {
      const double muz = rw[R_muzzle] + rw[R_lip] + rw[R_jaw] + rw[R_nose];
      const double reach = lerpd(1.1, 0.5, sp.mask);
      const double n1 = 0.06 * fbm(p[0] * 30 / sk, p[1] * 30 / sk, p[2] * 30 / sk, seed + 91);
      double t = smoothstep(0.25, 0.75, muz + n1) * smoothstep(reach - 0.2, reach + 0.1, h[2] + n1);
      if (sp.mask > 0.5) for (int sx : {-1, 1}) t = jsMax(t, (1 - smoothstep(0.1, 0.2, distEye(h, sx))) * (sp.mask - 0.5) * 2);
      col = mixc(col, maskCol, clampd(t) * 0.92);
    }
    if (isEar && sp.mask > 0.6) col = mixc(col, maskCol, 0.6);
    if (sp.whiteAmount > 0.001 && !isEar) {
      const double w = whiteField(c);
      const double t = 1 - smoothstep(sp.whiteAmount - 0.012, sp.whiteAmount + 0.012, w);
      col = mixc(col, white, t);
    }
    if (isEar && c.earInner > 0.5) {
      const double hairy = clampd(sp.furLength * 25 + sp.feathering * 0.7);
      col = mixc(skinPink, col, sp.earLift < 0.5 ? 0.92 : lerpd(0.35, 0.85, hairy));
    }
    const double noseT = smoothstep(0.35, 0.6, rw[R_nose]);
    if (noseT > 0) {
      const double peb = 1 + 0.25 * fbm(p[0] / (0.012 * sk), p[1] / (0.012 * sk), p[2] / (0.012 * sk), seed + 81);
      col = mixc(col, mulc(nose, peb), noseT);
    }
    if (rw[R_mouth] > 0.5) { const bool floor_ = dot(n, hf.y) > 0; return floor_ ? V3{0.16, 0.08, 0.08} : V3{0.1, 0.05, 0.05}; }
    if (rw[R_nostril] > 0.5) return mulc(nose, 0.25);
    if (rw[R_lid] > 0.5) return mixc(pad, col, 0.25);
    {
      const double lipEdge = rw[R_lip] + rw[R_jaw] + rw[R_muzzle];
      if (lipEdge > 0.5 && h[2] > 0.6) {
        const MouthLine m = mouthLine(sp.jowls, tipZ);
        if (h[2] > m.zC - 0.02) {
          const double yLine = h[2] < m.zMid ? lerpd(m.yC, m.yMid, clampd((h[2] - m.zC) / (m.zMid - m.zC))) : lerpd(m.yMid, m.yF, clampd((h[2] - m.zMid) / (m.zF - m.zMid)));
          const double d = h[1] - yLine;
          const double band = 1 - smoothstep(0.012, 0.04, d > 0 ? d : -d * 1.6);
          col = mixc(col, pad, band * 0.92 * smoothstep(m.zC - 0.02, m.zC + 0.04, h[2]));
        }
      }
    }
    if (rw[R_paw] > 0.5 && n[1] < -0.45 && p[1] < 0.12 * rig.pawLen) col = mixc(col, pad, 0.9);
    for (const Eye& e : eyes) {
      const OpenDist od = openingDist(e, p);
      if (od.z < 0 || od.d > 0.3 * e.R) continue;
      const double rim = 1 - smoothstep(0.07 * e.R, 0.2 * e.R, od.d);
      col = mixc(col, pad, 0.92 * rim);
    }
    const double v = 1 + 0.05 * fbm(p[0] * 20 / D, p[1] * 20 / D, p[2] * 20 / D, seed + 61);
    return mulc(col, v);
  }
};
}}
