// eyes.hpp — assetkit/dogkit/src/eyes.ts: eye placement (marched onto the head surface), the lid/opening primitives, openingDist, and the eyeball mesh.
#pragma once
#include "shape.hpp"
namespace geo { namespace dogs {
struct Eye { int side; V3 c; double R; V3 axis, right, up; double w, u, l; };
constexpr double OPEN_W = 0.9, OPEN_U = 0.64, OPEN_L = 0.42;   // eyes.ts:37
inline double eyeRadius(const Rig& rig) { return 0.088 * rig.skullLen * jsPow(rig.spec.headSize, -0.2); }
struct PlacedEyes { std::vector<Eye> eyes; std::vector<PrimSpec> prims; };
inline PlacedEyes placeEyes(const Rig& rig, const std::function<double(const V3&)>& field) {   // eyes.ts:47
  const double sk = rig.skullLen, sw = rig.spec.skullWidth; const Frame& hf = rig.headFrame;
  const double R = eyeRadius(rig);
  PlacedEyes res;
  for (int sx : {-1, 1}) {
    const V3 target = fpt(hf, {sx * 0.25 * sk * std::sqrt(sw), 0.165 * sk, 0.76 * sk});
    const V3 out = norm(fdir(hf, {sx * 0.55, 0.15, 0.82}));
    V3 p = madd(target, out, 0.5 * sk);
    for (int it = 0; it < 100; it++) {
      const double d = field(p);
      if (d < 0.0005 * sk) break;
      p = madd(p, out, -jsMax(0.002 * sk, jsMin(d * 0.7, 0.04 * sk)));
    }
    const V3 axis = norm(fdir(hf, {sx * 0.42, 0.06, 0.9}));
    const V3 c = madd(p, out, -R * 0.93);
    const double tilt = 0.16;
    const V3 hUp = fdir(hf, {0, 1, 0});
    const V3 up0 = norm(sub(hUp, scale(axis, dot(hUp, axis))));
    const V3 right0 = norm(cross(up0, axis));
    const V3 lateral = sx == 1 ? right0 : scale(right0, -1);
    const V3 right = norm(add(scale(lateral, jsCos(tilt)), scale(up0, jsSin(tilt))));
    const V3 up = norm(cross(axis, right));
    const V3 upFixed = dot(up, up0) < 0 ? scale(up, -1) : up;
    const Eye e{sx, c, R, axis, right, upFixed, OPEN_W * R, OPEN_U * R, OPEN_L * R};
    res.eyes.push_back(e);
    res.prims.push_back(PB(c, madd(c, axis, 1e-6), R * 1.0, R * 1.0, R * 0.12, "head", R_brow).fur(0.15));
    PB lens(madd(c, axis, R * 0.3), madd(c, axis, R * 1.6), 0, 0, R * 0.07, "head", R_lid);
    lens.p.kind = Kind::lens; lens.p.lw = e.w; lens.p.lu = e.u; lens.p.ll = e.l; lens.up(e.up).sub();
    res.prims.push_back(lens.p);
  }
  return res;
}
struct OpenDist { double d, z; };
inline OpenDist openingDist(const Eye& e, const V3& p) {   // eyes.ts:96
  const V3 q = sub(p, e.c);
  const double x = dot(q, e.right), y = dot(q, e.up), z = dot(q, e.axis);
  const double w = e.w, u = e.u, l = e.l;
  const double cu = (u * u - w * w) / (2 * u), Ru = u - cu;
  const double cl = (w * w - l * l) / (2 * l), Rl = l + cl;
  const double d = jsMax(jsHypot({x, y - cu}) - Ru, jsHypot({x, y - cl}) - Rl);
  return {d, z};
}
struct EyeballMesh { std::vector<double> positions, normals, colors; std::vector<int> indices; };
inline EyeballMesh buildEyeballs(const std::vector<Eye>& eyes, const V3& iris, double seed) {   // eyes.ts:115
  const int SEG = 48, RING = 30;
  std::vector<double> P, N, C; std::vector<int> I;
  const double PUPIL = 0.3, IRIS = 0.74;
  auto hash = [&](double a) { const double s = jsSin(a * 127.1 + seed * 311.7) * 43758.5453; return s - std::floor(s); };
  for (const Eye& e : eyes) {
    const int base = (int)(P.size() / 3);
    const V3 d = e.axis, u = e.right, v = e.up;
    const V3 cl = norm(add(add(d, scale(v, 0.5)), scale(u, 0.2 * e.side)));
    for (int i = 0; i <= RING; i++) {
      const double t = (double)i / RING;
      const double th = M_PI * jsPow(t, 1.6);
      for (int j = 0; j <= SEG; j++) {
        const double ph = ((double)j / SEG) * M_PI * 2;
        const V3 n = norm(add(scale(d, jsCos(th)), add(scale(u, jsSin(th) * jsCos(ph)), scale(v, jsSin(th) * jsSin(ph)))));
        double bulge = 0;
        if (th < IRIS) { const double cc = jsCos((th / IRIS) * M_PI / 2); bulge = 0.07 * (cc * cc); }
        const V3 p = madd(e.c, n, e.R * (1 + bulge));
        V3 nn = n;
        if (th < IRIS && th > 0.01) nn = norm(add(n, scale(sub(d, scale(n, dot(n, d))), 0.07 * jsSin((th / IRIS) * M_PI) * (M_PI / 2) / IRIS / jsMax(0.2, jsSin(th)))));
        P.insert(P.end(), p.begin(), p.end()); N.insert(N.end(), nn.begin(), nn.end());
        V3 col;
        if (th < PUPIL) col = {0.015, 0.012, 0.012};
        else if (th < IRIS) {
          const double r = (th - PUPIL) / (IRIS - PUPIL);
          const double fib = 0.82 + 0.3 * hash(std::floor(ph * 40 / (2 * M_PI)) + 0.37 * std::floor(r * 3));
          const double coll = 1 + 0.25 * jsExp(-((r - 0.18) * (r - 0.18)) / 0.006);
          const double limb = r > 0.8 ? 1 - 0.75 * ((r - 0.8) / 0.2) : 1 - 0.15 * r;
          const double m = fib * coll * limb * (r < 0.05 ? r / 0.05 * 0.6 + 0.4 : 1);
          const double glow = 1.35 + 0.35 * (1 - r);
          col = {jsMin(1, iris[0] * m * glow + 0.02), jsMin(1, iris[1] * m * glow + 0.01), jsMin(1, iris[2] * m * glow)};
        } else col = {0.16, 0.11, 0.09};
        const OpenDist od = openingDist(e, p);
        const double vy = dot(n, v);
        const double shade = vy > 0 ? 1 - 0.55 * smoothstep(-0.35 * e.R, 0, od.d) : 1 - 0.25 * smoothstep(-0.2 * e.R, 0, od.d);
        col = {col[0] * shade, col[1] * shade, col[2] * shade};
        if (dot(n, cl) > 0.988) col = {0.97, 0.97, 0.97};
        C.push_back(col[0]); C.push_back(col[1]); C.push_back(col[2]); C.push_back(1);
      }
    }
    for (int i = 0; i < RING; i++) for (int j = 0; j < SEG; j++) {
      const int a = base + i * (SEG + 1) + j, b = a + SEG + 1;
      for (int q : {a, a + 1, b, b, a + 1, b + 1}) I.push_back(q);
    }
  }
  return {P, N, C, I};
}
}}
