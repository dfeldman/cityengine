// landmarks/paris/protestant.ts — Temple de l'Oratoire du Louvre (way/30622528). Line-by-line; `// protestant.ts:N`.
#pragma once
#include "kit.hpp"

namespace geo {
namespace oratoire_ts {

constexpr const char* OR_STONE = "#cdbd98";   // protestant.ts:17 warm limestone
constexpr const char* OR_SLATE = "#5d6068";   // protestant.ts:18
constexpr double OR_LOW_H = 9.0;              // protestant.ts:19 lower (Tuscan) tier of the portal
constexpr double OR_UP_H = 17.0;              // protestant.ts:20 top of the upper (Corinthian) tier
constexpr double OR_PED_H = 3.6;              // protestant.ts:21 pediment rise
constexpr double OR_NAVE_H = 16.0;            // protestant.ts:22 nave eaves
constexpr double OR_RIDGE = 7.5;              // protestant.ts:23 slate roof rise above eaves
constexpr double OR_FACADE_D = 1.6;           // protestant.ts:24 depth of the portal wall
constexpr double OR_PORTICO = 1.9;            // protestant.ts:25 projection of the lower columns
constexpr double OR_COL_R = 0.45;             // protestant.ts:26 lower column radius
constexpr double OR_UP_FRAC = 0.62;           // protestant.ts:27 width of the upper tier / facade width
constexpr int OR_BAYS = 5;                    // protestant.ts:28 buttressed bays along the nave
constexpr double OR_BUTT_W = 1.1;             // protestant.ts:29 buttress width
constexpr double OR_BUTT_OUT = 0.9;           // protestant.ts:30 buttress projection
constexpr double OR_APSE_L = 11.0;            // protestant.ts:31 length of the apse end (hexagon + arcade)
constexpr double OR_ARC_D = 5.2;              // protestant.ts:32 depth of the Rivoli arcade
constexpr double OR_ARC_H = 5.4;              // protestant.ts:33 arcade height to the balustrade
constexpr int OR_ARC_N = 6;                   // protestant.ts:34 arches across
constexpr double OR_INSET = 0.3;              // protestant.ts:35

}  // namespace oratoire_ts

// protestant.ts:37 oratoireDuLouvre
inline void oratoireDuLouvre(MeshBuilder& out, const Fit& fit) {
  using namespace oratoire_ts;
  const Rgb stone = hex(OR_STONE), slate = hex(OR_SLATE), dark = hex("#2a2d36"), glass = hex("#3b4660");
  const double ash = surfaceTag("ashlar"), plain = surfaceTag("stucco");
  const double x0 = -fit.hx + OR_INSET, x1 = fit.hx - OR_INSET, z0 = -fit.hz + OR_INSET, z1 = fit.hz - OR_INSET;
  const double W = x1 - x0, xc = (x0 + x1) / 2;
  const double zNave1 = z1 - OR_APSE_L;
  // protestant.ts:43 slab
  auto slab = [&](double a, double b, double c, double d, double y0, double y1, const Rgb& col) {
    block(out, a, b, c, d, y0, y1, col);
  };

  // protestant.ts:47 nave: walls, slate gabled roof, buttressed bays with tall windows and pinnacles
  slab(x0, x1, z0 + OR_FACADE_D, zNave1, 0, OR_NAVE_H, stone);
  roof(out, x0 - 0.3, x1 + 0.3, z0 + OR_FACADE_D, zNave1, OR_NAVE_H, OR_RIDGE, (x1 - x0 + 0.6) / 2, 0, slate);
  const double bayLen = (zNave1 - (z0 + OR_FACADE_D + 2)) / OR_BAYS;
  for (int i = 0; i <= OR_BAYS; i++) {
    const double zb = z0 + OR_FACADE_D + 2 + i * bayLen;
    for (double sx : {-1.0, 1.0}) {
      const double xe = sx < 0 ? x0 : x1;
      slab(std::min(xe, xe + sx * OR_BUTT_OUT), std::max(xe, xe + sx * OR_BUTT_OUT), zb - OR_BUTT_W / 2, zb + OR_BUTT_W / 2, 0, OR_NAVE_H + 1.2, shade(stone, 0.96));
      pinnacle(out, xe + sx * OR_BUTT_OUT * 0.5, zb, OR_NAVE_H + 1.2, 3.4, OR_BUTT_W * 0.8, stone);
    }
  }
  for (int i = 0; i < OR_BAYS; i++) {
    const double zm = z0 + OR_FACADE_D + 2 + (i + 0.5) * bayLen;
    for (double sx : {-1.0, 1.0}) {
      const double xe = sx < 0 ? x0 : x1;
      const Face f = sx < 0 ? Face::mx : Face::px;
      pane(out, f, xe, zm, 7.0, bayLen * 0.42, 6.5, glass, 0.05);   // tall window
      pane(out, f, xe, zm, 4.2, bayLen * 0.3, 1.8, dark, 0.05);     // lower opening
    }
  }
  // protestant.ts:67 clerestory cornice
  slab(x0 - 0.15, x1 + 0.15, z0 + OR_FACADE_D, zNave1, OR_NAVE_H - 0.5, OR_NAVE_H, shade(stone, 1.04));

  // protestant.ts:70 polygonal apse and its slate cone
  const double ar = W / 2 - 0.3, acz = z1 - OR_ARC_D + 0.5 - ar * 0.87;   // its far flat just inside the arcade
  prism(out, xc, acz, 0, OR_NAVE_H, ar, 6, stone, ash);
  prism(out, xc, acz, OR_NAVE_H, OR_NAVE_H + OR_RIDGE * 0.9, ar * 1.05, 6, slate, 0, 0.1);
  for (int k = -1; k <= 1; k++) pane(out, Face::pz, acz + ar * 0.86, xc + k * ar * 0.55, 7, 1.6, 6.5, glass, 0.05);
  // protestant.ts:75 corner turrets at the junction
  for (double sx : {-1.0, 1.0}) {
    const double tx = xc + sx * (W / 2 - 0.4), tz = zNave1 - 1;
    prism(out, tx, tz, OR_NAVE_H - 3, OR_NAVE_H + 3.5, 0.9, 8, stone, ash);
    prism(out, tx, tz, OR_NAVE_H + 3.5, OR_NAVE_H + 8, 1.0, 8, slate, 0, 0.05);
  }

  // protestant.ts:82 Rivoli arcade: balustraded gallery of round arches in front of the apse
  const double az0 = z1 - OR_ARC_D;
  slab(x0, x1, z1 - OR_ARC_D, z1 - OR_ARC_D + 1.0, 0, OR_ARC_H, stone);                // back wall against the apse
  slab(x0, x1, az0, z1, OR_ARC_H - 0.7, OR_ARC_H, shade(stone, 1.05));                  // terrace slab
  const double pw = 1.0, span = (W - pw) / OR_ARC_N;
  for (int i = 0; i <= OR_ARC_N; i++) {
    const double px = x0 + pw / 2 + i * span;
    slab(px - pw / 2, px + pw / 2, z1 - pw, z1, 0, OR_ARC_H - 0.7, stone);
  }
  for (int i = 0; i < OR_ARC_N; i++) {
    const double px = x0 + pw / 2 + (i + 0.5) * span;
    const double w = span - pw, h = OR_ARC_H - 1.6, pl = az0 + 1.0;   // the open arch: dark recess on the back wall, stepped round head
    pane(out, Face::pz, pl, px, 0, w, h - w / 2, dark, 0.04);
    const std::pair<double, double> arcs[] = {{0.9, 0.12}, {0.7, 0.3}, {0.4, 0.42}};
    for (const auto& fk : arcs) pane(out, Face::pz, pl, px, h - w / 2 + w * (fk.second - 0.12), w * fk.first, w * 0.14 + 0.02, dark, 0.04);
  }
  slab(x0, x1, z1 - 0.3, z1, OR_ARC_H + 0.7, OR_ARC_H + 1.0, shade(stone, 1.02));       // balustrade rail on the street edge
  for (int k = 0; k <= 24; k++) box(out, x0 + 0.3 + k * (W - 0.6) / 24, OR_ARC_H + 0.35, z1 - 0.15, 0.1, 0.35, 0.1, shade(stone, 0.9), plain);
  // protestant.ts:99 the Coligny monument: a pale statue in the central arch
  box(out, xc, 1.0, z1 - 2.6, 0.7, 1.0, 0.5, hex("#e6e0d4"), plain);
  box(out, xc, 2.8, z1 - 2.6, 0.45, 1.0, 0.3, hex("#efe9dd"), plain);

  // protestant.ts:103 portal facade (rue Saint-Honore)
  slab(x0, x1, z0, z0 + OR_FACADE_D, 0, OR_LOW_H, stone);
  slab(x0 - 0.2, x1 + 0.2, z0 - OR_PORTICO * 0.3, z0 + OR_FACADE_D, OR_LOW_H - 1.1, OR_LOW_H, shade(stone, 1.05));  // entablature
  const std::vector<double> cols = {-0.46 * W + xc, -0.3 * W + xc, 0.3 * W + xc, 0.46 * W + xc};
  for (double cx : cols) column(out, cx, z0 - OR_PORTICO + 0.2, 0, OR_LOW_H - 1.1, OR_COL_R, stone, ColumnOpts{ColumnOrder::tuscan, std::nullopt, ash});
  const double doorW = 2.4;
  archedPane(out, z0, xc, 0, doorW, 6.2, hex("#4a3524"));
  for (double sx : {-1.0, 1.0}) {
    pane(out, Face::mz, z0, xc + sx * W * 0.38, 0, 1.6, 4.6, hex("#4a3524"), 0.05);
    pane(out, Face::mz, z0, xc + sx * W * 0.38, 5.2, 1.5, 1.6, shade(stone, 0.6), 0.05);
  }
  // protestant.ts:114 upper tier: set back, narrower, with pairs of columns, a round-headed window, and the pediment
  const double ux0 = xc - W * OR_UP_FRAC / 2, ux1 = xc + W * OR_UP_FRAC / 2;
  slab(ux0, ux1, z0 + 0.2, z0 + OR_FACADE_D + 0.6, OR_LOW_H, OR_UP_H, stone);
  for (double f : {-0.28, -0.17, 0.17, 0.28}) column(out, xc + f * W, z0 + 0.1, OR_LOW_H, OR_UP_H - 0.9, OR_COL_R * 0.9, stone, ColumnOpts{ColumnOrder::corinthian, std::nullopt, ash});
  slab(ux0 - 0.25, ux1 + 0.25, z0 - 0.3, z0 + OR_FACADE_D + 0.6, OR_UP_H - 0.9, OR_UP_H, shade(stone, 1.05));
  archedPane(out, z0 + 0.2, xc, OR_LOW_H + 1.6, 2.8, 6.0, glass);
  pediment(out, ux0 - 0.25, ux1 + 0.25, z0 - 0.3, OR_UP_H, OR_PED_H, OR_FACADE_D + 1, stone);
  box(out, xc, OR_UP_H + OR_PED_H + 0.7, z0 + 0.8, 0.12, 0.7, 0.12, hex("#3c3c3c"), 0);    // cross
  box(out, xc, OR_UP_H + OR_PED_H + 0.9, z0 + 0.8, 0.4, 0.12, 0.12, hex("#3c3c3c"), 0);
  // protestant.ts:123 stepped scroll wings between the upper tier and the sides
  for (double sx : {-1.0, 1.0}) {
    const double a = sx < 0 ? x0 : ux1 + 0.25, b = sx < 0 ? ux0 - 0.25 : x1;
    slab(a, b, z0 + 0.4, z0 + OR_FACADE_D + 0.3, OR_LOW_H, OR_LOW_H + 3.2, stone);
  }
}

}  // namespace geo
