// lmT25: paris/commercial1/{porteOrleansKit,orleansCurvedSlab,orleansJourdanSlab,orleansSlabHead,piscineBrule}.ts. Line-by-line; `// file.ts:N` tags.
// Names in geo::lmt25::orleans_ts.
#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "paris_museums_enframe.hpp"
#include "../jsnum.hpp"

namespace geo {
namespace lmt25 {
namespace orleans_ts {
using enframe::EN; using enframe::Frame; using enframe::Tools; using enframe::tools; using enframe::registerRing; using enframe::ccwEN;
using P2e = EN;
using V3 = geo::V3;

// porteOrleansKit.ts:16
inline std::vector<P2e> rawRing(const P2e& origin, const std::vector<double>& xz) {
  std::vector<P2e> o;
  for (size_t i = 0; i < xz.size(); i += 2) o.push_back({xz[i] - origin[0], xz[i + 1] - origin[1]});
  return o;
}
inline std::vector<P2e> cat2(const std::vector<P2e>& a, const std::vector<P2e>& b) { std::vector<P2e> r = a; r.insert(r.end(), b.begin(), b.end()); return r; }
inline std::vector<P2e> cat3(const std::vector<P2e>& a, const std::vector<P2e>& b, const std::vector<P2e>& c) { return cat2(cat2(a, b), c); }

// porteOrleansKit.ts:24 the frame: city metres straight through toLocal, else registerRing on `all`
inline Frame cityFrame(const Fit& fit, const P2e& origin, const std::vector<P2e>& all) {
  const Frame base = registerRing(all, fit);
  const auto tl = fit.toLocal;
  if (!tl) return base;
  const P2 o = tl(0, 0), ex = tl(1, 0), nz = tl(0, 1);
  const double a = ex.x - o.x, d = ex.z - o.z, b = nz.x - o.x, f = nz.z - o.z;
  const P2 c0 = tl(origin[0], origin[1]);
  const double y0 = base.y0;
  Frame F;
  F.p = [=](double e, double n, double h) -> V3 { return {a * e + b * n + c0.x, y0 + h, d * e + f * n + c0.z}; };
  F.n = [=](const V3& v) -> V3 { return {a * v[0] + b * v[1], v[2], d * v[0] + f * v[1]}; };
  F.xz = [=](double e, double n) -> P2 { return {a * e + b * n + c0.x, d * e + f * n + c0.z}; };
  F.y0 = y0;
  return F;
}

struct Facade {  // porteOrleansKit.ts:42
  Rgb body, glass, frame, shop, balcony, rail;
  double ground = 0, floor = 0, floors = 0, parapet = 0, bay = 0, win = 0, winH = 0, sill = 0;
  bool hasBalconyDir = false; P2e balconyDir{0, 0};
  bool hasBalconyDot = false; double balconyDot = 0;
  bool hasBalconyDepth = false; double balconyDepth = 0;
  bool hasRailH = false; double railH = 0;
  bool hasMinEdge = false; double minEdge = 0;
};

// porteOrleansKit.ts:60 A slab's walls over an anticlockwise ring; returns the height of the parapet's top.
inline double slabWalls(Tools& T, const std::vector<P2e>& r, const Facade& K, double base = 0) {
  const double top = base + K.ground + K.floors * K.floor;
  const double out = 0.04;
  for (size_t i = 0; i < r.size(); i++) {
    const P2e p = r[i], q = r[(i + 1) % r.size()];
    const double l = jsHypot({q[0] - p[0], q[1] - p[1]});
    if (l < 0.05) continue;
    const double te = (q[0] - p[0]) / l, tn = (q[1] - p[1]) / l, ne = tn, nn = -te;
    T.wall(p, q, base, base + K.ground, K.shop, 2.2, 0.06);
    T.wall(p, q, top, top + K.parapet, K.frame);
    if (l < (K.hasMinEdge ? K.minEdge : 2.5)) { T.wall(p, q, base + K.ground, top, K.body, 3); continue; }
    const bool bal = K.hasBalconyDir && ne * K.balconyDir[0] + nn * K.balconyDir[1] > (K.hasBalconyDot ? K.balconyDot : 0.7);
    if (bal) {
      const double D = K.hasBalconyDepth ? K.balconyDepth : 1.3, rh = K.hasRailH ? K.railH : 1.0;
      const P2e pd = {p[0] + ne * D, p[1] + nn * D}, qd = {q[0] + ne * D, q[1] + nn * D};
      for (int f = 0; f < (int)K.floors; f++) {
        const double y = base + K.ground + f * K.floor;
        T.wall(p, q, y, y + K.sill, K.body);
        T.wall(p, q, y + K.sill, y + K.floor, K.glass, 1.8, 0.07);
        if (f == 0) continue;
        T.prism({p, q, qd, pd}, y - 0.2, y, K.balcony, std::optional<Rgb>(K.balcony));
        T.wall(pd, qd, y, y + rh, K.rail);
      }
      continue;
    }
    T.wall(p, q, base + K.ground, top, K.body, 3.5, 0.03);
    const double nb = jsMax(1, jsRound(l / K.bay)), bw = l / nb, w = std::min(K.win, bw - 0.4);
    for (int f = 0; f < (int)K.floors; f++) {
      const double y = base + K.ground + f * K.floor + K.sill;
      for (int b = 0; b < (int)nb; b++) {
        const double s0 = (b + 0.5) * bw - w / 2, s1 = s0 + w;
        const V3 a = {p[0] + te * s0 + ne * out, p[1] + tn * s0 + nn * out, y};
        const V3 c = {p[0] + te * s1 + ne * out, p[1] + tn * s1 + nn * out, y};
        T.poly({a, c, V3{c[0], c[1], y + K.winH}, V3{a[0], a[1], y + K.winH}}, K.glass, {ne, nn, 0});
      }
    }
  }
  return top + K.parapet;
}

// porteOrleansKit.ts:90 a roof box of half-sizes he x hn at E/N centre c, turned to bearing `along`
inline void roofBox(Tools& T, const P2e& c, const P2e& along, double he, double hn, double lo, double hi, const Rgb& side, const Rgb& top) {
  const double ue = along[0], un = along[1], ve = -un, vn = ue;
  auto pt = [&](double s, double t) -> P2e { return {c[0] + ue * s + ve * t, c[1] + un * s + vn * t}; };
  T.prism({pt(-he, -hn), pt(he, -hn), pt(he, hn), pt(-he, hn)}, lo, hi, side, std::optional<Rgb>(top));
}

// orleansCurvedSlab.ts:12
struct Skin { Rgb body, glass, frame, shop, balcony, rail, roof, plant; };
inline const Skin& ORLEANS_SKIN() {
  static const Skin s = {hex("#dcd2bf"), hex("#5a6878"), hex("#d2cbbd"), hex("#2b3138"), hex("#ecebe5"), hex("#e8e6de"), hex("#8f8d88"), hex("#b4b1aa")};
  return s;
}
constexpr double CS_GROUND = 3.6, CS_FLOOR = 2.9, CS_FLOORS = 10, CS_PARAPET = 0.6, CS_BAY = 2.7, CS_WIN = 1.5, CS_WIN_H = 1.55, CS_SILL = 0.9;
constexpr double CS_BALCONY_DEPTH = 1.4, CS_RAIL_H = 1.3, CS_ATTIC_H = 2.8, CS_ATTIC_SET = 2.2, CS_LIFT_H = 2.4;

inline Facade curvedSkin() {
  const Skin& C = ORLEANS_SKIN();
  Facade s; s.body = C.body; s.glass = C.glass; s.frame = C.frame; s.shop = C.shop; s.balcony = C.balcony; s.rail = C.rail;
  s.ground = CS_GROUND; s.floor = CS_FLOOR; s.floors = CS_FLOORS; s.parapet = CS_PARAPET; s.bay = CS_BAY; s.win = CS_WIN; s.winH = CS_WIN_H; s.sill = CS_SILL;
  s.hasBalconyDir = true; s.balconyDir = {-1, 0}; s.hasBalconyDot = true; s.balconyDot = 0.7; s.hasBalconyDepth = true; s.balconyDepth = CS_BALCONY_DEPTH; s.hasRailH = true; s.railH = CS_RAIL_H;
  return s;
}
inline Facade atticSkin(const Facade& skin, double floor, double parapet) {  // { ...skin, ground: 0, floors: 1, floor, parapet, balconyDir: undefined }
  Facade s = skin; s.ground = 0; s.floors = 1; s.floor = floor; s.parapet = parapet; s.hasBalconyDir = false; return s;
}

// orleansCurvedSlab.ts:29
inline void orleansCurvedSlab(MeshBuilder& out, const Fit& fit) {
  const P2e ORIGIN = {-436, -4090};
  const std::vector<double> AVENUE = {-444.7, -4111.0, -443.9, -4106.8, -441.9, -4095.9, -440.2, -4086.9, -439.8, -4084.8, -439.0, -4079.5, -438.7, -4078.3, -437.7, -4072.7, -436.2, -4065.0};
  std::vector<double> rr = AVENUE;
  for (double v : {-423.8, -4070.0, -426.3, -4084.0, -431.2, -4111.1, -430.2, -4111.2, -430.5, -4113.4, -431.6, -4113.3, -432.0, -4115.3}) rr.push_back(v);
  const std::vector<P2e> RING = rawRing(ORIGIN, rr);
  const Skin& C = ORLEANS_SKIN();
  const Frame F = cityFrame(fit, ORIGIN, RING);
  Tools T = tools(out, F);
  const Facade skin = curvedSkin();
  const std::vector<P2e> r = ccwEN(RING);
  const double h = slabWalls(T, r, skin);
  T.cap(r, h, C.roof);
  const size_t nAv = AVENUE.size() / 2;
  std::vector<P2e> ap = RING;
  for (size_t i = 0; i < ap.size(); i++) if (i < nAv) ap[i] = {ap[i][0] + CS_ATTIC_SET, ap[i][1]};
  const std::vector<P2e> attic = ccwEN(ap);
  const double h2 = slabWalls(T, attic, atticSkin(skin, CS_ATTIC_H - 0.5, 0.5), h);
  T.cap(attic, h2, C.roof);
  const P2e ax = RING[0], bx = RING[nAv - 1];
  const double al = jsHypot({bx[0] - ax[0], bx[1] - ax[1]});
  const double LIFT[4] = {-430, -4090, 3, 2.2};
  roofBox(T, {LIFT[0] - ORIGIN[0], LIFT[1] - ORIGIN[1]}, {(bx[0] - ax[0]) / al, (bx[1] - ax[1]) / al}, LIFT[2], LIFT[3], h2, h2 + CS_LIFT_H, C.plant, C.roof);
}

// orleansJourdanSlab.ts:25
inline void orleansJourdanSlab(MeshBuilder& out, const Fit& fit) {
  const P2e ORIGIN = {-317, -4170};
  const std::vector<P2e> SLAB = rawRing(ORIGIN, {-349.8, -4170.0, -347.1, -4170.9, -341.4, -4172.8, -323.3, -4178.9, -300.2, -4186.6, -296.8, -4187.8, -293.5, -4178.3, -345.4, -4160.9});
  const std::vector<P2e> PODIUM = rawRing(ORIGIN, {-345.4, -4160.9, -342.9, -4157.1, -341.2, -4154.6, -331.5, -4139.6, -285.1, -4153.4, -287.7, -4161.4, -293.5, -4178.3});
  const double GROUND = 3.8, FLOOR = 2.85, FLOORS = 11, PARAPET = 0.6, ATTIC_H = 2.6, ATTIC_SET = 1.4, BAY = 2.9, WIN = 1.4, WIN_H = 2.0, SILL = 0.45, PODIUM_H = 4.6, PODIUM_GLASS = 3.0, LIFT_H = 2.6;
  const double LIFTS[2][2] = {{-330, -4171}, {-308, -4178.5}};
  const Skin& C = ORLEANS_SKIN();
  const Frame F = cityFrame(fit, ORIGIN, cat2(SLAB, PODIUM));
  Tools T = tools(out, F);
  Facade skin; skin.body = hex("#d6c7a8"); skin.glass = hex("#414f5e"); skin.frame = hex("#cbbd9f"); skin.shop = C.shop; skin.balcony = hex("#e4ded0"); skin.rail = hex("#e2dccd");
  skin.ground = GROUND; skin.floor = FLOOR; skin.floors = FLOORS; skin.parapet = PARAPET; skin.bay = BAY; skin.win = WIN; skin.winH = WIN_H; skin.sill = SILL;
  const std::vector<P2e> slab = ccwEN(SLAB);
  const double h = slabWalls(T, slab, skin);
  T.cap(slab, h, C.roof);
  const P2e ax = SLAB[0], bx = SLAB[5];
  const double al = jsHypot({bx[0] - ax[0], bx[1] - ax[1]});
  const P2e u = {(bx[0] - ax[0]) / al, (bx[1] - ax[1]) / al}, nIn = {-u[1], u[0]};
  const size_t nS = 6;
  std::vector<P2e> ap;
  for (size_t i = 0; i < SLAB.size(); i++) { const double s = i < nS ? ATTIC_SET : -ATTIC_SET; ap.push_back({SLAB[i][0] + nIn[0] * s, SLAB[i][1] + nIn[1] * s}); }
  const std::vector<P2e> attic = ccwEN(ap);
  Facade as = skin; as.ground = 0; as.floors = 1; as.floor = ATTIC_H - 0.5; as.parapet = 0.5;
  const double h2 = slabWalls(T, attic, as, h);
  T.cap(attic, h2, C.roof);
  for (const auto& l : LIFTS) roofBox(T, {l[0] - ORIGIN[0], l[1] - ORIGIN[1]}, u, 2.6, 1.8, h2, h2 + LIFT_H, C.plant, C.roof);
  const std::vector<P2e> pod = ccwEN(PODIUM);
  for (size_t i = 0; i < pod.size(); i++) {
    const P2e p = pod[i], q = pod[(i + 1) % pod.size()];
    T.wall(p, q, 0, PODIUM_GLASS, C.shop, 2.2, 0.06);
    T.wall(p, q, PODIUM_GLASS, PODIUM_H, skin.frame);
  }
  T.cap(pod, PODIUM_H, hex("#9a9890"));
}

// orleansSlabHead.ts:21
inline void orleansSlabHead(MeshBuilder& out, const Fit& fit) {
  const P2e ORIGIN = {-395, -4075};
  const std::vector<P2e> HEAD = rawRing(ORIGIN, {-436.2, -4065.0, -435.3, -4060.0, -433.0, -4048.7, -417.0, -4054.9, -423.8, -4070.0});
  const std::vector<P2e> PODIUM = rawRing(ORIGIN, {-417.0, -4054.9, -405.2, -4059.5, -397.0, -4062.6, -370.8, -4072.7, -370.9, -4091.7, -384.7, -4086.1, -381.4, -4078.3, -408.3, -4067.4, -411.5, -4075.1, -423.8, -4070.0});
  const std::vector<P2e> EAST = rawRing(ORIGIN, {-370.8, -4072.7, -355.4, -4078.6, -344.2, -4082.9, -353.1, -4096.3, -354.5, -4098.4, -355.6, -4098.0, -357.9, -4097.0, -370.9, -4091.7});
  const double PODIUM_H = 4.6, PODIUM_GLASS = 3.0, LIFT_H = 3.0, EAST_GROUND = 3.6, EAST_FLOOR = 3.0, EAST_FLOORS = 7;
  const double LIFT[4] = {-428, -4062, 2.2, 3.2};
  const P2e EAST_BALCONY = {0.83, -0.55};
  const Skin& C = ORLEANS_SKIN();
  const Frame F = cityFrame(fit, ORIGIN, cat3(HEAD, PODIUM, EAST));
  Tools T = tools(out, F);
  const Facade skin = curvedSkin();
  const std::vector<P2e> head = ccwEN(HEAD);
  const double h = slabWalls(T, head, skin);
  T.cap(head, h, C.roof);
  std::vector<P2e> ap = HEAD;
  for (size_t i = 0; i < ap.size(); i++) if (i < 3) ap[i] = {ap[i][0] + CS_ATTIC_SET, ap[i][1]};
  const std::vector<P2e> attic = ccwEN(ap);
  const double h2 = slabWalls(T, attic, atticSkin(skin, CS_ATTIC_H - 0.5, 0.5), h);
  T.cap(attic, h2, C.roof);
  roofBox(T, {LIFT[0] - ORIGIN[0], LIFT[1] - ORIGIN[1]}, {0.37, 0.93}, LIFT[2], LIFT[3], h2, h2 + LIFT_H, C.plant, C.roof);
  const std::vector<P2e> pod = ccwEN(PODIUM);
  for (size_t i = 0; i < pod.size(); i++) {
    const P2e p = pod[i], q = pod[(i + 1) % pod.size()];
    T.wall(p, q, 0, PODIUM_GLASS, C.shop, 2.2, 0.06);
    T.wall(p, q, PODIUM_GLASS, PODIUM_H, C.frame);
  }
  T.cap(pod, PODIUM_H, hex("#6e8456"));
  const std::vector<P2e> east = ccwEN(EAST);
  Facade ef = skin; ef.body = hex("#d3c4a6"); ef.frame = hex("#c9bb9f"); ef.ground = EAST_GROUND; ef.floor = EAST_FLOOR; ef.floors = EAST_FLOORS;
  ef.hasBalconyDir = true; ef.balconyDir = EAST_BALCONY; ef.hasBalconyDot = true; ef.balconyDot = 0.8; ef.hasBalconyDepth = true; ef.balconyDepth = 1.0; ef.rail = hex("#3c4148");
  const double he = slabWalls(T, east, ef);
  T.cap(east, he, C.roof);
}

// piscineBrule.ts:19
inline void piscineBrule(MeshBuilder& out, const Fit& fit) {
  const P2e ORIGIN = {-432, -4353};
  const std::vector<P2e> HALL = rawRing(ORIGIN, {-414.7, -4338.7, -439.0, -4330.9, -449.2, -4335.8, -448.6, -4336.9, -450.1, -4337.8, -456.4, -4356.2, -455.6, -4363.2, -453.4, -4382.3, -434.2, -4388.3, -418.2, -4381.9, -405.2, -4342.0, -408.7, -4340.8});
  const std::vector<P2e> WING = rawRing(ORIGIN, {-414.7, -4338.7, -410.5, -4326.1, -434.7, -4318.1, -439.0, -4330.9});
  const double BASE = 3.4, H = 7.6, COPING = 0.4, WING_H = 4.2, GLASS_CELL = 1.5, PANEL_CELL = 1.25;
  const double RIDGE[4] = {-437, -4344, 4, 4}, RIDGE_H = 2.8;
  const double PV_ROWS = 4, PV_W = 1.7, PV_GAP = 3.2, PV_LEN = 30;
  const double PV_AT[2] = {-420, -4362};
  const P2e AXIS = {0.31, 0.95};
  const Frame F = cityFrame(fit, ORIGIN, cat2(HALL, WING));
  Tools T = tools(out, F);
  const Rgb white = hex("#eef0ee"), glass = hex("#9fb2b8"), panel = hex("#a8c4b4"), roof = hex("#66704f"), pv = hex("#2e3a52");
  const std::vector<P2e> hall = ccwEN(HALL);
  for (size_t i = 0; i < hall.size(); i++) {
    const P2e p = hall[i], q = hall[(i + 1) % hall.size()];
    T.wall(p, q, 0, 0.35, white);
    T.wall(p, q, 0.35, BASE, glass, GLASS_CELL, 0.05);
    T.wall(p, q, BASE, BASE + 0.3, white);
    T.wall(p, q, BASE + 0.3, H, panel, PANEL_CELL, 0.09);
    T.wall(p, q, H, H + COPING, white);
  }
  T.cap(hall, H + COPING, roof);
  const std::vector<P2e> wing = ccwEN(WING);
  for (size_t i = 0; i < wing.size(); i++) {
    const P2e p = wing[i], q = wing[(i + 1) % wing.size()];
    T.wall(p, q, 0, WING_H - 0.5, glass, GLASS_CELL, 0.05);
    T.wall(p, q, WING_H - 0.5, WING_H, white);
  }
  T.cap(wing, WING_H, white);
  const double top = H + COPING;
  roofBox(T, {RIDGE[0] - ORIGIN[0], RIDGE[1] - ORIGIN[1]}, AXIS, RIDGE[2], RIDGE[3], top, top + RIDGE_H, glass, white);
  const double ux = AXIS[0], uz = AXIS[1];
  const P2e across = {uz, -ux};
  for (int r = 0; r < (int)PV_ROWS; r++) {
    const P2e c = {PV_AT[0] - ORIGIN[0] - across[0] * r * PV_GAP, PV_AT[1] - ORIGIN[1] - across[1] * r * PV_GAP};
    roofBox(T, c, AXIS, PV_LEN / 2, PV_W / 2, top, top + 0.35, hex("#5a6170"), pv);
  }
}

}  // namespace orleans_ts
}  // namespace lmt25
}  // namespace geo
