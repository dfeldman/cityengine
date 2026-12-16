// landmarks/paris/defense-famous/grandeArche.ts — La Grande Arche de la Defense. Line-by-line; `// grandeArche.ts:N`.
#pragma once
#include "paris_palaces_common.hpp"

namespace geo {
namespace grande_arche {

constexpr double AX = 53.4;      // grandeArche.ts:19
constexpr double AZ = 56.1;      // :20
inline const Rgb IN_GLASS{0.66, 0.74, 0.8};  // :21

// :27
inline void arche(MeshBuilder& out) {
  const Rgb marble{0.93, 0.93, 0.92};
  const double xi = 34.7;
  const double top = 110;
  // the steps on both faces, and the platform between the legs
  for (int k = 0; k < 13; k++) {                                                     // :32
    const double t = (double)k / 12;
    const double hz = AZ - t * (AZ - 36.5);
    block(out, -xi, xi, -hz, hz, 0, 0.63 * (k + 1), k % 2 ? Rgb{0.82, 0.8, 0.77} : Rgb{0.86, 0.84, 0.8});
  }
  // the legs, from the ground to the roof's soffit, and the roof slab with its soffit stepping in (OSM: 100 -> 108)
  for (double s : {-1.0, 1.0}) block(out, s > 0 ? xi : -AX, s > 0 ? AX : -xi, -AZ, AZ, 0, 100, marble);   // :38
  block(out, -AX, AX, -36.6, 36.6, 100, top, marble);
  for (int k = 0; k < 9; k++) {
    const double z0 = 36.6 + k * 2.17;
    const double z1 = z0 + 2.17;
    for (double s : {-1.0, 1.0}) block(out, -AX, AX, s > 0 ? z0 : -z1, s > 0 ? z1 : -z0, 100 + k, top, marble);
  }
  // every face plain: a smooth marble skin just proud of the blocks, tagged stucco
  const double skin = surfaceTag("stucco");                                         // :47
  auto face = [&](char f, double plane, double s, double t0, double t1, double y0, double y1, const Rgb& c, double tag) {   // :48
    auto P = [&](double t, double y) -> V3 { return f == 'z' ? V3{t, y, plane + s * 0.06} : V3{plane + s * 0.06, y, t}; };
    out.quad({{P(t0, y0), P(t1, y0), P(t1, y1), P(t0, y1)}}, f == 'z' ? V3{0, 0, s} : V3{s, 0, 0}, UVQ, c, tag);
  };
  for (double s : {-1.0, 1.0}) {                                                    // :52
    face('x', s * AX, s, -AZ, AZ, 0, top, marble, skin);
    for (double f : {-1.0, 1.0}) face('z', f * AZ, f, s > 0 ? xi : -AX, s > 0 ? AX : -xi, 0, top, marble, skin);
    face('x', s * xi, -s, -AZ, AZ, 0, 100, IN_GLASS, surfaceTag("glass"));
  }
  for (double f : {-1.0, 1.0}) face('z', f * AZ, f, -xi, xi, 100, top, marble, skin);   // :57
  {
    const double y = 99.98;
    out.quad({{{-xi, y, -36.6}, {xi, y, -36.6}, {xi, y, 36.6}, {-xi, y, 36.6}}}, {0, -1, 0}, UVQ, shade(marble, 0.94), skin);
  }
  // the parapet round the roof
  for (const auto& q : {std::array<double, 4>{-AX, AX, -AZ, -AZ + 0.6}, std::array<double, 4>{-AX, AX, AZ - 0.6, AZ},
                        std::array<double, 4>{-AX, -AX + 0.6, -AZ, AZ}, std::array<double, 4>{AX - 0.6, AX, -AZ, AZ}})   // :63
    block(out, q[0], q[1], q[2], q[3], top, top + 1.2, marble);
  block(out, -20, 20, -14, 14, top, top + 3.5, shade(marble, 0.92));                  // the rooftop pavilion

  // the cloud: a white membrane in ridges and valleys, hung on cables from the legs, over the platform
  const double cw = 31;                                                              // :67
  const double cz0 = -24;
  const double cz1 = 22;
  const int ridges = 6;
  const double yc = 26;
  const Rgb sail{0.97, 0.97, 0.96};
  for (int i = 0; i < ridges; i++) {
    const double za = cz0 + ((cz1 - cz0) * i) / ridges;
    const double zb = cz0 + ((cz1 - cz0) * (i + 0.5)) / ridges;
    const double zc = cz0 + ((cz1 - cz0) * (i + 1)) / ridges;
    for (int j = 0; j < 4; j++) {
      const double xa = -cw + (2 * cw * j) / 4;
      const double xb = -cw + (2 * cw * (j + 1)) / 4;
      const double lift = (j % 2) * 1.2;
      out.quad({{{xa, yc + lift, za}, {xb, yc + 1.2 - lift, za}, {xb, yc + 2.6 - lift, zb}, {xa, yc + 1.4 + lift, zb}}}, {0, 0.8, -0.5}, UVQ, sail, FIXED);
      out.quad({{{xa, yc + 1.4 + lift, zb}, {xb, yc + 2.6 - lift, zb}, {xb, yc + 1.2 - lift, zc}, {xa, yc + lift, zc}}}, {0, 0.8, 0.5}, UVQ, sail, FIXED);
    }
  }
  for (double s : {-1.0, 1.0}) for (double z : {cz0, (cz0 + cz1) / 2, cz1}) {         // :85
    beam(out, {s * cw, yc + 1, z}, {s * xi, yc + 9, z}, 0.06, {0.3, 0.3, 0.32});
    beam(out, {s * cw, yc + 1, z}, {s * (cw - 4), 8.3, z}, 0.05, {0.3, 0.3, 0.32});
  }
  // the panoramic lifts: a steel mast from the cloud to the roof, two glass cabins on it
  const Rgb steel{0.55, 0.57, 0.6};                                                  // :90
  for (double x : {-3.2, 3.2}) {
    prism(out, x, 6, yc + 2, 100, 0.25, 6, steel, FIXED);
    prism(out, x, 8.4, yc + 2, 100, 0.25, 6, steel, FIXED);
  }
  for (double y = yc + 6; y < 99; y += 7) beam(out, {-3.2, y, 6}, {3.2, y + 3.5, 8.4}, 0.08, steel);
  for (const auto& xy : {std::array<double, 2>{-3.2, 48}, std::array<double, 2>{3.2, 71}}) box(out, xy[0], xy[1], 9.4, 1.3, 1.5, 1.0, {0.62, 0.72, 0.78}, FIXED);
}

}  // namespace grande_arche

// grandeArche.ts:23
inline void grandeArche(MeshBuilder& out, const Fit& fit) {
  palaces::fitted(out, fit, grande_arche::AX, grande_arche::AZ, [](MeshBuilder& q) { grande_arche::arche(q); });
}

}  // namespace geo
