// landmarks/paris/worship.ts — templeAmitie (Temple de l'Amitie, 20 rue Jacob: tetrastyle Doric garden temple). Line-by-line; `// worship.ts:N`.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "kit.hpp"
#include "jsnum.hpp"

namespace geo {
namespace templeAmitie_ts {

// worship.ts:3575-3592 — constants
constexpr double AMI_FRONT[2] = {0, -1};
constexpr double AMI_PLINTH = 0.55;       // stone podium height
constexpr int AMI_STEPS = 3;              // risers of the front flight
constexpr double AMI_STEP_D = 0.32;       // tread depth
constexpr double AMI_STEP_HW = 1.1;       // half-width of the flight
constexpr double AMI_COL_H = 3.0;         // column shaft height (to the echinus)
constexpr double AMI_COL_R = 0.23;        // shaft radius at the base
constexpr double AMI_COL_TAPER = 0.85;    // top radius / base radius
constexpr double AMI_COL_IN = 0.28;       // outer column centre inset from the side
constexpr double AMI_COL_D = 0.7;         // column axis, back from the front edge
constexpr double AMI_PORT = 1.75;         // portico depth (front edge to cella door wall)
constexpr double AMI_ENTAB = 0.55;        // architrave + frieze height
constexpr double AMI_CORNICE = 0.14;
constexpr double AMI_PED_H = 0.95;        // pediment rise
constexpr double AMI_WALL_IN = 0.12;      // cella wall inset from the podium edge
constexpr double AMI_DOOR_W = 1.1;
constexpr double AMI_DOOR_H = 2.5;

}  // namespace templeAmitie_ts

// worship.ts:3594 templeAmitie
inline void templeAmitie(MeshBuilder& out, const Fit& fit) {
  using namespace templeAmitie_ts;
  const Rgb stone = hex("#c4b79a"), cream = hex("#d9cdb0"), col = hex("#d7ccb3"), slate = hex("#555a62"), wood = hex("#5b3a26"),
            dark = hex("#2c2a28"), shadow = hex("#a89c80"), bust = hex("#ece6d6");
  const double STU = surfaceTag("stucco"), MET = surfaceTag("metal");
  using V = V3;
  const Ring r0 = fit.ring ? *fit.ring : Ring{{-fit.hx, -fit.hz}, {fit.hx, -fit.hz}, {fit.hx, fit.hz}, {-fit.hx, fit.hz}};  // worship.ts:3598
  double area = 0;
  for (size_t i = 0; i < r0.size(); i++) { const P2& p = r0[i]; const P2& q = r0[(i + 1) % r0.size()]; area += p.x * q.z - q.x * p.z; }
  const Ring ring = area < 0 ? Ring(r0.rbegin(), r0.rend()) : r0;
  const int n = (int)ring.size();
  // worship.ts:3603
  auto quad = [&](const std::array<V, 4>& p, const V& o, const Rgb& c, double tag) {
    const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
    const double vx = p[2][0] - p[0][0], vy = p[2][1] - p[0][1], vz = p[2][2] - p[0][2];
    const V cr = {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
    const std::array<V, 4> pts = cr[0] * o[0] + cr[1] * o[1] + cr[2] * o[2] > 0 ? std::array<V, 4>{p[3], p[2], p[1], p[0]} : p;
    out.quad(pts, o, {{{0, 0}, {1, 0}, {1, 1}, {0, 1}}}, c, tag);
  };
  // worship.ts:3611 the front edge: the ring edge whose outward normal best matches AMI_FRONT
  const double fl = jsHypot({AMI_FRONT[0], AMI_FRONT[1]});
  int fi = 0;
  double fb = -INFINITY;
  for (int i = 0; i < n; i++) {
    const P2& p = ring[i]; const P2& q = ring[(i + 1) % n];
    const double L = jsOr1(jsHypot({q.x - p.x, q.z - p.z}));
    const double dot = ((q.z - p.z) * AMI_FRONT[0] - (q.x - p.x) * AMI_FRONT[1]) / (L * fl);
    const double s = dot > 0.3 ? L * dot : -1;
    if (s > fb) { fb = s; fi = i; }
  }
  const P2& pF = ring[fi]; const P2& qF = ring[(fi + 1) % n];
  const double L = jsHypot({qF.x - pF.x, qF.z - pF.z});
  const double ex = (qF.x - pF.x) / L, ez = (qF.z - pF.z) / L, nx = ez, nz = -ex;
  double dmin = INFINITY;
  for (const P2& p : ring) dmin = jsMin(dmin, (p.x - pF.x) * nx + (p.z - pF.z) * nz);
  const double DEP = -dmin, HW = L / 2;
  const double mx = (pF.x + qF.x) / 2, mz = (pF.z + qF.z) / 2;
  auto W = [&](double u, double y, double d) -> V { return {mx + ex * u + nx * d, y, mz + ez * u + nz * d}; };  // worship.ts:3629
  auto FF = [&](double u0, double u1, double y0, double y1, double d, const V& c, double tag) {  // worship.ts:3630
    quad({{W(u0, y0, d), W(u1, y0, d), W(u1, y1, d), W(u0, y1, d)}}, {nx, 0, nz}, c, tag);
  };
  auto boxF = [&](double u0, double u1, double d0, double d1, double y0, double y1, const V& c, double tag) {  // worship.ts:3632
    FF(u0, u1, y0, y1, d1, c, tag);
    quad({{W(u0, y1, d1), W(u1, y1, d1), W(u1, y1, d0), W(u0, y1, d0)}}, {0, 1, 0}, c, tag);
    quad({{W(u0, y0, d0), W(u0, y0, d1), W(u0, y1, d1), W(u0, y1, d0)}}, {-ex, 0, -ez}, c, tag);
    quad({{W(u1, y0, d0), W(u1, y0, d1), W(u1, y1, d1), W(u1, y1, d0)}}, {ex, 0, ez}, c, tag);
    quad({{W(u0, y0, d0), W(u1, y0, d0), W(u1, y1, d0), W(u0, y1, d0)}}, {-nx, 0, -nz}, c, tag);
  };
  // worship.ts:3640 podium and steps
  boxF(-HW, HW, -DEP, 0, 0, AMI_PLINTH, stone, STU);
  for (int s = 0; s < AMI_STEPS; s++) boxF(-AMI_STEP_HW, AMI_STEP_HW, 0, AMI_STEP_D * (AMI_STEPS - s), 0, AMI_PLINTH * (s + 0.5) / AMI_STEPS, stone, STU);
  // worship.ts:3643 cella: a cream box behind the portico
  const double cu = HW - AMI_WALL_IN, yw = AMI_PLINTH + AMI_COL_H + AMI_ENTAB;
  boxF(-cu, cu, -DEP + AMI_WALL_IN, -AMI_PORT, AMI_PLINTH, yw, cream, STU);
  // worship.ts:3646 door wall: double door in a dark reveal, bust niches either side, two small side doors
  const double dF = -AMI_PORT + 0.03;
  FF(-AMI_DOOR_W / 2 - 0.08, AMI_DOOR_W / 2 + 0.08, AMI_PLINTH, AMI_PLINTH + AMI_DOOR_H + 0.08, dF, shadow, STU);
  FF(-AMI_DOOR_W / 2, AMI_DOOR_W / 2, AMI_PLINTH, AMI_PLINTH + AMI_DOOR_H, dF + 0.02, wood, STU);
  FF(-0.02, 0.02, AMI_PLINTH, AMI_PLINTH + AMI_DOOR_H, dF + 0.03, dark, STU);
  for (double sg : {-1.0, 1.0}) {
    FF(sg * 1.05 - 0.2, sg * 1.05 + 0.2, AMI_PLINTH + 1.55, AMI_PLINTH + 2.25, dF + 0.01, shadow, STU);
    FF(sg * 1.05 - 0.1, sg * 1.05 + 0.1, AMI_PLINTH + 1.7, AMI_PLINTH + 2.1, dF + 0.02, bust, STU);
    FF(sg * 1.6 - 0.28, sg * 1.6 + 0.28, AMI_PLINTH, AMI_PLINTH + 1.65, dF + 0.01, wood, STU);
  }
  // worship.ts:3656 columns: four Doric shafts with echinus and abacus, on square plinths
  const double cuo = HW - AMI_COL_IN;
  for (double u : {-cuo, -cuo / 3, cuo / 3, cuo}) {
    const V cw = W(u, 0, -AMI_COL_D);
    const double cx = cw[0], cz = cw[2];
    prism(out, cx, cz, AMI_PLINTH, AMI_PLINTH + AMI_COL_H, AMI_COL_R, 14, col, STU, AMI_COL_R * AMI_COL_TAPER);
    prism(out, cx, cz, AMI_PLINTH + AMI_COL_H, AMI_PLINTH + AMI_COL_H + 0.1, AMI_COL_R * 1.2, 14, col, STU, AMI_COL_R * 1.2);
    boxF(u - AMI_COL_R * 1.3, u + AMI_COL_R * 1.3, -AMI_COL_D - AMI_COL_R * 1.3, -AMI_COL_D + AMI_COL_R * 1.3, AMI_PLINTH + AMI_COL_H + 0.1, AMI_PLINTH + AMI_COL_H + 0.18, col, STU);
  }
  // worship.ts:3663 entablature all round, with the inscription band on the front, and the cornice
  const double yE = yw;
  boxF(-HW + 0.04, HW - 0.04, -DEP + 0.04, -0.04, yE - AMI_ENTAB, yE, cream, STU);
  boxF(-HW - 0.05, HW + 0.05, -DEP - 0.05, 0.05, yE, yE + AMI_CORNICE, cream, STU);
  FF(-1.3, 1.3, yE - AMI_ENTAB * 0.8, yE - AMI_ENTAB * 0.25, 0.0, shadow, STU);
  // worship.ts:3667 pediment, front and back, and the slate roof
  const double run = HW + 0.05, ridge = yE + AMI_CORNICE + AMI_PED_H, ln = jsHypot({run, AMI_PED_H});
  for (double d : {0.05, -DEP - 0.05}) {
    const double sgn = d > 0 ? 1 : -1;
    quad({{W(-run, yE + AMI_CORNICE, d), W(run, yE + AMI_CORNICE, d), W(0, ridge, d), W(0, ridge, d)}}, {nx * sgn, 0, nz * sgn}, cream, STU);
  }
  FF(-0.5, 0.5, yE + AMI_CORNICE + 0.12, yE + AMI_CORNICE + 0.5, 0.06, shadow, STU);  // the medallion
  FF(-0.25, 0.25, yE + AMI_CORNICE + 0.22, yE + AMI_CORNICE + 0.42, 0.07, bust, STU);
  for (double sg : {-1.0, 1.0}) {
    const V o = {ex * sg * AMI_PED_H / ln, run / ln, ez * sg * AMI_PED_H / ln};
    quad({{W(sg * run, yE + AMI_CORNICE - 0.05, 0.2), W(sg * run, yE + AMI_CORNICE - 0.05, -DEP - 0.2), W(0, ridge + 0.03, -DEP - 0.2), W(0, ridge + 0.03, 0.2)}}, o, slate, MET);
  }
}

}  // namespace geo
