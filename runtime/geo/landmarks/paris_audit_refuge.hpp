// paris/audit/refuge.ts — citeRefugeArmeeDuSalut (13e, Le Corbusier and Pierre Jeanneret, 1933), line by line.
// `// refuge.ts:N` tags on every block. Uses parts.hpp boxAlong, models.hpp box and prism, fit.toLocal (the frame fit),
// js_atrig.hpp jsAtan2, jsnum.hpp (jsHypot, jsRound, jsMin). File-local names live in geo::audit_refuge_ts.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "fit.hpp"
#include "js_atrig.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "parts.hpp"

namespace geo {

namespace audit_refuge_ts {  // refuge.ts's file-local names
// refuge.ts:18 — T: the building's numbers
inline const double RF_FLOORS = 8, RF_FLOOR_H = 3.1, RF_GROUND_H = 4.0;  // eight storeys, a taller ground floor
inline const double RF_SLAB_DEPTH = 17, RF_FIN_PITCH = 3.0, RF_FIN_PROJ = 1.0, RF_SLAB_PROJ = 1.1;
inline const double RF_BAND_FROM = 3, RF_BAND_TO = 5;  // floors carrying the coloured panels (0 = ground)
inline const double RF_BAND_U0 = 0.04, RF_BAND_U1 = 0.62;  // along the slab, fraction
inline const double RF_ROOF_ROOMS = 3.2, RF_ROOF_ROOMS_FROM = 0.45;
inline const double RF_WING_H = 11, RF_CUBE_H = 12.5, RF_DRUM_H = 8.0, RF_DRUM_R = 5.6;
inline const double RF_BRIDGE_Y = 5.2;

// refuge.ts:31 — colours and surface tags
inline const Rgb RF_WHITE{0.88, 0.87, 0.83}, RF_GLASS{0.2, 0.27, 0.32}, RF_DARK{0.3, 0.3, 0.3};
inline const Rgb RF_RED{0.78, 0.17, 0.13}, RF_YELLOW{0.93, 0.74, 0.14}, RF_BLUE{0.17, 0.35, 0.62};
inline const double RF_CONC = surfaceTag("concrete"), RF_GLASSY = surfaceTag("glass"), RF_PAINT = surfaceTag("stucco");
// refuge.ts:35 — world corners (metres; x = (lon-2.332)*73343, z = (lat-48.8605)*111200)
inline const P2 RF_A_W{3265.0, -3744.6}, RF_B_W{3326.2, -3722.3};  // the slab's north face
inline const P2 RF_DRUM_W{3289.2, -3755.6};
inline const std::vector<P2> RF_WING_SW = {{3259.3, -3762.0}, {3277.8, -3767.8}, {3282.8, -3769.4}, {3276.7, -3751.5}, {3268.0, -3748.0}};
inline const std::vector<P2> RF_CUBE_E = {{3296.9, -3761.6}, {3322.3, -3752.1}, {3316.9, -3738.3}, {3300.0, -3746.0}};

// refuge.ts:45 — the unit quad's UVs, and the wall's UVs as the TS gives them
inline const std::array<V2, 4> RF_UV{{{0, 0}, {1, 0}, {1, 1}, {0, 1}}};

// refuge.ts:47 — oBox(out, c, cy, hx, hy, hz, t, col, tag): a box whose long side runs along t
inline void oBox(MeshBuilder& out, P2 c, double cy, double hx, double hy, double hz, P2 t, const Rgb& col, double tag) {
  boxAlong(out, c.x, cy, c.z, hx, hy, hz, jsAtan2(-t.z, t.x), col, tag);
}

// refuge.ts:51 — extrude(out, poly, y0, y1, col, roof, tag): a convex polygon's walls, and a flat top
inline void extrude(MeshBuilder& out, const std::vector<P2>& poly, double y0, double y1, const Rgb& col, const Rgb& roof, double tag) {
  double area = 0;
  for (size_t i = 0; i < poly.size(); i++) {
    const size_t j = (i + 1) % poly.size();
    area += poly[i].x * poly[j].z - poly[j].x * poly[i].z;
  }
  const double s = area > 0 ? 1 : -1;
  for (size_t i = 0; i < poly.size(); i++) {
    const P2 a = poly[i], b = poly[(i + 1) % poly.size()];
    double L = jsHypot({b.x - a.x, b.z - a.z});
    if (L == 0 || std::isnan(L)) L = 1;  // TS: `|| 1`
    out.quad({V3{a.x, y0, a.z}, V3{b.x, y0, b.z}, V3{b.x, y1, b.z}, V3{a.x, y1, a.z}}, V3{(b.z - a.z) / L * s, 0, -(b.x - a.x) / L * s},
             std::array<V2, 4>{{{0, 0}, {L / 3, 0}, {L / 3, 1}, {0, 1}}}, col, tag);
  }
  // (the TS repeats the last vertex in each fan triangle; kept as written)
  for (size_t i = 1; i + 1 < poly.size(); i++) {
    out.quad({V3{poly[0].x, y1, poly[0].z}, V3{poly[i].x, y1, poly[i].z}, V3{poly[i + 1].x, y1, poly[i + 1].z},
              V3{poly[i + 1].x, y1, poly[i + 1].z}}, V3{0, 1, 0}, RF_UV, roof, tag);
  }
}

}  // namespace audit_refuge_ts

namespace audit_refuge {
using namespace audit_refuge_ts;

// refuge.ts:70 — citeRefugeArmeeDuSalut(out, fit): the slab with its brise-soleil grid, the drum, the footbridge and the wings
inline void citeRefugeArmeeDuSalut(MeshBuilder& out, const Fit& fit) {
  auto W = [&](P2 p) -> P2 { return fit.toLocal ? fit.toLocal(p.x, p.z) : P2{p.x, p.z}; };
  const P2 A = W(RF_A_W), B = W(RF_B_W);
  double L = jsHypot({B.x - A.x, B.z - A.z});
  const P2 t{(B.x - A.x) / L, (B.z - A.z) / L};
  // inward normal: towards the south (the ring's centre side), the face of the grid
  const P2 front{0, -1};  // local -z is the south face by construction (front 160)
  P2 n{-t.z, t.x};
  if (n.x * front.x + n.z * front.z < 0) n = P2{-n.x, -n.z};  // n now points to -z (the south face side)
  auto S = [&](double u, double v) -> P2 { return P2{A.x + t.x * u + n.x * v, A.z + t.z * u + n.z * v}; };
  const double D = RF_SLAB_DEPTH;
  const double H = RF_GROUND_H + (RF_FLOORS - 1) * RF_FLOOR_H;
  auto floorY = [&](double k) -> double { return k == 0 ? 0 : RF_GROUND_H + (k - 1) * RF_FLOOR_H; };

  // the slab body: pale concrete, north face with ribbon windows
  oBox(out, S(L / 2, D / 2), H / 2, L / 2, H / 2, D / 2, t, RF_WHITE, RF_CONC);
  for (int k = 1; k < (int)RF_FLOORS; k++) {
    const double y = floorY(k) + RF_FLOOR_H * 0.55;
    const P2 c = S(L / 2, -0.05);
    oBox(out, c, y, L / 2 - 1.0, 0.7, 0.06, t, RF_GLASS, RF_GLASSY);
  }
  // the south face: dark glass wall set behind the grid
  const P2 gl = S(L / 2, D + 0.05);
  oBox(out, gl, H / 2 + 0.3, L / 2 - 0.3, H / 2 - 0.3, 0.08, t, RF_GLASS, RF_GLASSY);
  // floor slabs and fins of the brise-soleil
  for (int k = 0; k <= (int)RF_FLOORS; k++) {
    const double y = k == (int)RF_FLOORS ? H : floorY(k) + (k == 0 ? 0.3 : 0);
    const P2 c = S(L / 2, D + RF_SLAB_PROJ / 2);
    oBox(out, c, y, L / 2, 0.14, RF_SLAB_PROJ / 2, t, RF_WHITE, RF_CONC);
  }
  const double nf = jsRound(L / RF_FIN_PITCH);
  for (int i = 0; i <= (int)nf; i++) {
    const double u = (L * i) / nf;
    oBox(out, S(u, D + RF_FIN_PROJ / 2), H / 2, 0.11, H / 2, RF_FIN_PROJ / 2, t, RF_WHITE, RF_CONC);
  }
  // coloured panel bands: red above, yellow in the middle, blue below (the photo reads red/yellow/blue from the top)
  const std::vector<Rgb> cols = {RF_BLUE, RF_YELLOW, RF_RED};
  const double u0 = L * RF_BAND_U0, u1 = L * RF_BAND_U1;
  for (int k = (int)RF_BAND_FROM; k <= (int)RF_BAND_TO; k++) {
    const Rgb col = cols[std::min<int>((int)cols.size() - 1, k - (int)RF_BAND_FROM)];
    const double y0 = floorY(k) + 0.25, y1 = y0 + 1.0;
    oBox(out, S((u0 + u1) / 2, D + RF_SLAB_PROJ - 0.05), (y0 + y1) / 2, (u1 - u0) / 2, 0.5, 0.05, t, col, RF_PAINT);
  }
  // east end: the plain stair tower rises a floor above
  oBox(out, S(L - 3.5, D / 2), H + 1.6, 3.5, 1.6, D / 2 - 1, t, RF_WHITE, RF_CONC);
  // roof rooms: a ladder of cubes on the east half
  const double ru0 = L * RF_ROOF_ROOMS_FROM;
  for (int i = 0; i < 4; i++) {
    const double u = ru0 + (L - ru0 - 8) * (i / 3.0);
    oBox(out, S(u + 2.5, D * (0.35 + 0.1 * (i % 2))), H + RF_ROOF_ROOMS / 2, 2.6, RF_ROOF_ROOMS / 2, D * 0.25, t, RF_WHITE, RF_CONC);
  }
  oBox(out, S(L / 2, D / 2), H + 0.35, L / 2 + 0.2, 0.35, D / 2 + 0.2, t, RF_WHITE, RF_CONC);  // the roof parapet slab

  // low wings and the cube pavilion, from the world corners
  std::vector<P2> wing, cube;
  for (const P2& q : RF_WING_SW) wing.push_back(W(q));
  for (const P2& q : RF_CUBE_E) cube.push_back(W(q));
  extrude(out, wing, 0, RF_WING_H, Rgb{0.84, 0.82, 0.78}, RF_DARK, RF_CONC);
  extrude(out, cube, 0, RF_CUBE_H, RF_WHITE, RF_DARK, RF_CONC);
  // the drum with ribbon windows
  const P2 dc = W(RF_DRUM_W);
  prism(out, dc.x, dc.z, 0, RF_DRUM_H, RF_DRUM_R, 20, RF_WHITE, RF_CONC);
  for (double y : {2.0, 5.0}) prism(out, dc.x, dc.z, y, y + 1.3, RF_DRUM_R + 0.05, 20, RF_GLASS, RF_GLASSY, RF_DRUM_R + 0.05, false);
  prism(out, dc.x, dc.z, RF_DRUM_H, RF_DRUM_H + 0.25, RF_DRUM_R + 0.2, 20, RF_WHITE, RF_CONC);
  // the footbridge: a glazed box from the drum's roof edge across to the slab's south grid
  const P2 f0 = W(P2{RF_DRUM_W.x - 1, RF_DRUM_W.z + 4}), f1 = S(L * 0.28, D);
  const double bl = jsHypot({f1.x - f0.x, f1.z - f0.z});
  const P2 bt{(f1.x - f0.x) / bl, (f1.z - f0.z) / bl};
  const P2 bmid{(f0.x + f1.x) / 2, (f0.z + f1.z) / 2};
  oBox(out, bmid, RF_BRIDGE_Y + 1.2, bl / 2, 1.2, 1.2, bt, RF_WHITE, RF_CONC);
  oBox(out, bmid, RF_BRIDGE_Y + 1.2, bl / 2 - 0.2, 0.55, 1.25, bt, RF_GLASS, RF_GLASSY);
  box(out, 0.0, -0.5, 0.0, 0.01, 0.01, 0.01, RF_WHITE, RF_CONC);
}

}  // namespace audit_refuge

}  // namespace geo
