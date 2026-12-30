// paris/commercial1/stMicroMontrouge.ts — STMicroelectronics Montrouge (three blocks), whole file. Line-by-line; `// stMicroMontrouge.ts:N` tags.
// The sign (signText) is a side channel the C++ MeshBuilder lacks: a documented no-op, as in paris_monuments_common.hpp.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
#include "fit.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "signage.hpp"

namespace geo {

namespace stm_ts {  // stMicroMontrouge.ts's file-local names
using P2e = enframe::EN;
// stMicroMontrouge.ts:7
inline const P2e ORIGIN = {-570, -4530};
// stMicroMontrouge.ts:8
inline std::vector<P2e> raw(const std::vector<double>& xz) {
  std::vector<P2e> o;
  for (size_t i = 0; i < xz.size(); i += 2) o.push_back(P2e{xz[i] - ORIGIN[0], xz[i + 1] - ORIGIN[1]});
  return o;
}
// stMicroMontrouge.ts:10
inline const std::vector<P2e> WEST = raw({-605, -4494, -607, -4493, -612, -4491, -615, -4491, -615, -4493, -627, -4489, -639, -4485, -646, -4504, -633, -4508, -630, -4501, -624, -4503, -630, -4520, -637, -4517, -641, -4529, -629, -4533, -633, -4541, -622, -4545, -621, -4542, -612, -4524, -602, -4502, -604, -4497});
// stMicroMontrouge.ts:11
inline const std::vector<P2e> MIDDLE = raw({-569, -4538, -566, -4539, -561, -4520, -551, -4524, -547, -4514, -551, -4512, -570, -4505, -576, -4504, -579, -4506, -581, -4507, -584, -4512, -585, -4514, -591, -4526, -602, -4549, -590, -4552, -589, -4550, -576, -4554, -573, -4555, -570, -4544});
// stMicroMontrouge.ts:12
inline const std::vector<P2e> EAST = raw({-500, -4548, -500, -4535, -502, -4535, -501, -4532, -502, -4530, -505, -4528, -509, -4526, -512, -4527, -512, -4533, -533, -4532, -532, -4519, -547, -4514, -550, -4522, -551, -4524, -551, -4565, -538, -4569, -538, -4567, -533, -4567, -533, -4551, -513, -4551, -513, -4576, -511, -4579, -506, -4579, -506, -4577, -501, -4577, -500, -4569});
// stMicroMontrouge.ts:14
struct StmConst {
  std::array<double, 3> H;  // west, middle, east
  double FLOOR, GROUND, SPANDREL, MULLION, PARAPET, MIN_EDGE, PLANT_H, PLANT_INSET, SIGN_H, SIGN_DROP, SIGN_OUT;
};
inline const StmConst STM = {{27.6, 30.8, 31.6}, 3.3, 4.2, 0.9, 0.12, 0.9, 2.5, 2.4, 6, 2.6, 1.9, 0.15};
// stMicroMontrouge.ts:21
inline std::vector<P2e> shrink(const std::vector<P2e>& r, double d) {
  P2e c{0, 0};
  for (const P2e& p : r) c = P2e{c[0] + p[0] / r.size(), c[1] + p[1] / r.size()};
  std::vector<P2e> o;
  for (const P2e& p : r) {
    const double dx = p[0] - c[0], dy = p[1] - c[1], l0 = jsHypot({dx, dy}), l = l0 == 0 ? 1 : l0;
    const double k = jsMax(0.2, 1 - d / l);
    o.push_back(P2e{c[0] + dx * k, c[1] + dy * k});
  }
  return o;
}
// stMicroMontrouge.ts:36 The rings are city metres already, so where the loader gives toLocal they map straight through it; registerRing otherwise.
inline enframe::Frame frame(const Fit& fit) {
  std::vector<P2e> all = WEST;
  all.insert(all.end(), MIDDLE.begin(), MIDDLE.end());
  all.insert(all.end(), EAST.begin(), EAST.end());
  const enframe::Frame base = enframe::registerRing(all, fit);  // stMicroMontrouge.ts:41
  if (!fit.toLocal) return base;  // stMicroMontrouge.ts:43
  const P2 o = fit.toLocal(0, 0), ex = fit.toLocal(1, 0), nz = fit.toLocal(0, 1);  // stMicroMontrouge.ts:44
  const double a = ex.x - o.x, d = ex.z - o.z, b = nz.x - o.x, f = nz.z - o.z;  // stMicroMontrouge.ts:45
  const P2 c0 = fit.toLocal(ORIGIN[0], ORIGIN[1]);
  const double y0 = base.y0;  // stMicroMontrouge.ts:46
  enframe::Frame F;
  F.p = [=](double e, double n, double h) -> V3 { return {a * e + b * n + c0.x, y0 + h, d * e + f * n + c0.z}; };  // stMicroMontrouge.ts:48
  F.n = [=](const V3& v) -> V3 { return {a * v[0] + b * v[1], v[2], d * v[0] + f * v[1]}; };  // stMicroMontrouge.ts:49
  F.xz = [=](double e, double n) -> P2 { return {a * e + b * n + c0.x, d * e + f * n + c0.z}; };  // stMicroMontrouge.ts:50
  F.y0 = y0;  // stMicroMontrouge.ts:51
  return F;
}
}  // namespace stm_ts

// stMicroMontrouge.ts:56 — stMicroMontrouge: three glazed blocks with floor mullions, spandrels, plant boxes and the company sign (no-op)
inline void stMicroMontrouge(MeshBuilder& out, const Fit& fit) {
  using stm_ts::P2e;
  const stm_ts::StmConst& K = stm_ts::STM;  // stMicroMontrouge.ts:57
  const enframe::Frame F = stm_ts::frame(fit);  // stMicroMontrouge.ts:57
  enframe::Tools T = enframe::tools(out, F);  // stMicroMontrouge.ts:57
  const Rgb glassBlue = hex("#3d5f86"), glassGreen = hex("#5d8288"), spandrel = hex("#24364c"), spandrelG = hex("#33494f");  // stMicroMontrouge.ts:58
  const Rgb mull = hex("#b9c3cb"), alu = hex("#c9ced2"), ground = hex("#1f2a33"), roof = hex("#8e908f"), plant = hex("#a9adb0");  // stMicroMontrouge.ts:59
  struct Blk { std::vector<P2e> r; Rgb g, s; };
  const Blk blocks[3] = {{enframe::ccwEN(stm_ts::WEST), glassBlue, spandrel}, {enframe::ccwEN(stm_ts::MIDDLE), glassBlue, spandrel}, {enframe::ccwEN(stm_ts::EAST), glassGreen, spandrelG}};  // stMicroMontrouge.ts:60
  for (int bi = 0; bi < 3; bi++) {  // stMicroMontrouge.ts:61
    const Blk& b = blocks[bi];
    const std::vector<P2e>& r = b.r;
    const double H = K.H[bi], top = H - 0.2;
    for (size_t i = 0; i < r.size(); i++) {  // stMicroMontrouge.ts:63
      const P2e p = r[i], q = r[(i + 1) % r.size()];
      const double l = jsHypot({q[0] - p[0], q[1] - p[1]});
      if (l < 0.05) continue;
      T.wall(p, q, 0, K.GROUND, ground);  // stMicroMontrouge.ts:66
      if (l < K.MIN_EDGE) { T.wall(p, q, K.GROUND, H + K.PARAPET, b.s); continue; }  // stMicroMontrouge.ts:67
      for (double y = K.GROUND; y < top - 0.3; y += K.FLOOR) {  // stMicroMontrouge.ts:68
        const double y1 = jsMin(y + K.FLOOR, top);
        T.wall(p, q, y, y + K.MULLION, mull);  // stMicroMontrouge.ts:70
        T.wall(p, q, y + K.MULLION, y1 - K.SPANDREL, b.g, 1.6, 0.06);  // stMicroMontrouge.ts:71
        T.wall(p, q, y1 - K.SPANDREL, y1, b.s);  // stMicroMontrouge.ts:72
      }
      T.wall(p, q, top, H + K.PARAPET, alu);  // stMicroMontrouge.ts:74
    }
    T.cap(r, H + K.PARAPET, roof);  // stMicroMontrouge.ts:76
    T.prism(stm_ts::shrink(r, K.PLANT_INSET), H + K.PARAPET, H + K.PARAPET + K.PLANT_H, plant, alu);  // stMicroMontrouge.ts:77
  }
  // stMicroMontrouge.ts:79 the sign: on the middle block's longest north-facing edge
  {
    const std::vector<P2e> m = enframe::ccwEN(stm_ts::MIDDLE);
    double best = -1; size_t bi = 0;
    for (size_t i = 0; i < m.size(); i++) {
      const P2e p = m[i], q = m[(i + 1) % m.size()];
      const double l = jsHypot({q[0] - p[0], q[1] - p[1]});
      const double nn = -(q[0] - p[0]) / l;  // north component of the outward normal (tn, -te)
      if (nn > 0.7 && l > best) { best = l; bi = i; }
    }
    const P2e p = m[bi], q = m[(bi + 1) % m.size()];
    const double l = jsHypot({q[0] - p[0], q[1] - p[1]});
    const P2e ne{(q[1] - p[1]) / l, -(q[0] - p[0]) / l}, mid{(p[0] + q[0]) / 2 + ne[0] * K.SIGN_OUT, (p[1] + q[1]) / 2 + ne[1] * K.SIGN_OUT};
    const V3 at = F.p(mid[0], mid[1], K.H[1] - K.SIGN_DROP), nv = F.n({ne[0], ne[1], 0});
    signText(out, "STMicroelectronics", at[0], at[1], at[2], K.SIGN_H, hex("#f4f6f8"), jsAtan2(nv[0], nv[2]));
  }
}

}  // namespace geo
