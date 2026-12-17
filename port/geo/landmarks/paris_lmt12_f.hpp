// lmT12 f: paris/monuments/minor/ sculpture-zadkine-groups (sculptureNaissanceFormes, sculptureFilsProdigue), monument-debussy, monument-leclerc-orleans.
#pragma once
#include "paris_lmt4_kit.hpp"
#include "paris_monuments_plaza_common.hpp"
#include "paris_minor_sculpt.hpp"

namespace geo {

// ---- sculpture-zadkine-groups.ts
namespace sculpture_zadkine_groups_ts {
using namespace mk_ts;
using palaces::fitted;
using plaza_common_ts::blob;
constexpr double HX = 1.6, HZ = 1.2;
inline double rnd(double i) { const double s = jsSin(i * 127.1 + 311.7) * 43758.5453; return s - std::floor(s); }  // :16
inline void battered(MeshBuilder& q, const std::array<double, 2>& b, const std::array<double, 2>& t, double h) {  // :18
  const Rgb STONE = hex("#c8c2b5");
  const int n = 4;
  for (int i = 0; i < n; i++) {
    const double f0 = double(i) / n, f1 = double(i + 1) / n;
    const double hx = b[0] + (t[0] - b[0]) * (f0 + f1) / 2, hz = b[1] + (t[1] - b[1]) * (f0 + f1) / 2;
    box(q, 0, G + h * (f0 + f1) / 2, 0, hx, h / n / 2, hz, i == n - 1 ? shade(STONE, 1.05) : STONE, FIXED);
  }
}
constexpr double NF_PED_H = 1.05, NF_W = 1.0, NF_H = 2.3, NF_D = 0.5;
constexpr int NF_PLANES = 46, NF_TUBES = 14;
inline void naissance(MeshBuilder& q) {  // :36
  const Rgb BRONZE = hex("#34302a");
  battered(q, {0.95, 0.6}, {0.78, 0.48}, NF_PED_H);
  const double y0 = G + NF_PED_H;
  blob(q, 0, y0 + NF_H * 0.42, 0, NF_W * 0.55, NF_H * 0.38, NF_D * 0.6, shade(BRONZE, 0.85), 10, 7);
  auto inside = [&](double u, double v) -> V3 {
    const double y = v * NF_H, w = NF_W * (1 - 0.35 * v);
    return {(u * 2 - 1) * w, y0 + y, 0};
  };
  for (int i = 0; i < NF_PLANES; i++) {
    V3 c = inside(rnd(i), 0.08 + 0.88 * rnd(i + 99));
    c[2] = (rnd(i + 7) * 2 - 1) * NF_D;
    const double a = rnd(i + 3) * PI * 2, l = 0.25 + 0.45 * rnd(i + 5), tilt = (rnd(i + 11) - 0.5) * 2.2;
    const V3 d{jsCos(a) * jsCos(tilt) * l, jsSin(tilt) * l, jsSin(a) * jsCos(tilt) * l * 0.5};
    const double w = 0.07 + 0.12 * rnd(i + 13);
    beam(q, {c[0] - d[0], c[1] - d[1], c[2] - d[2]}, {c[0] + d[0], c[1] + d[1], c[2] + d[2]}, w, i % 4 ? BRONZE : shade(BRONZE, 1.25), 0.025);
  }
  for (int i = 0; i < NF_TUBES; i++) {
    V3 c = inside(rnd(i + 200), 0.1 + 0.85 * rnd(i + 300));
    c[2] = (rnd(i + 207) * 2 - 1) * NF_D * 0.8;
    blob(q, c[0], c[1], c[2], 0.09, 0.12 + 0.12 * rnd(i + 400), 0.09, shade(BRONZE, 1.1), 7, 4);
  }
}
constexpr double FP_PED_H = 0.55, FP_H = 2.7, FP_W = 0.45;
constexpr int FP_FACETS = 26;
inline void prodigue(MeshBuilder& q) {  // :63
  const Rgb BRONZE = hex("#34302a"), STONE = hex("#c8c2b5");
  box(q, 0, G + FP_PED_H / 2, 0, 0.55, FP_PED_H / 2, 0.42, STONE, FIXED);
  const double y0 = G + FP_PED_H, H = FP_H;
  const double bodies[3][3] = {{-0.26, 0.05, 0.86}, {0.02, -0.08, 1.0}, {0.27, 0.06, 0.8}};
  for (const auto& bd : bodies) {
    const double x = bd[0], z = bd[1], s = bd[2];
    const double top = y0 + H * 0.78 * s;
    beam(q, {x - 0.06, y0, z}, {x - 0.05, y0 + H * 0.38 * s, z}, 0.08, BRONZE, 0.1);
    beam(q, {x + 0.06, y0, z}, {x + 0.06, y0 + H * 0.38 * s, z}, 0.08, shade(BRONZE, 1.15), 0.1);
    beam(q, {x, y0 + H * 0.36 * s, z}, {x, top - 0.18, z}, 0.15, BRONZE, 0.11);
    blob(q, x, top - 0.08, z - 0.02, 0.09, 0.12, 0.1, BRONZE, 8, 5);
  }
  for (double s : {-1.0, 1.0}) {
    const V3 sh{0.02 + s * 0.14, y0 + H * 0.68, -0.08};
    beam(q, sh, {0.02 + s * 0.24, y0 + H * 0.86, -0.1}, 0.045, BRONZE, 0.04);
    beam(q, {0.02 + s * 0.24, y0 + H * 0.86, -0.1}, {0.02 + s * 0.28, y0 + H, -0.08}, 0.05, shade(BRONZE, 1.2), 0.025);
  }
  beam(q, {-0.36, y0 + H * 0.5, -0.12}, {0.3, y0 + H * 0.46, -0.14}, 0.05, shade(BRONZE, 1.1), 0.04);
  for (int i = 0; i < FP_FACETS; i++) {
    const double x = (rnd(i + 500) * 2 - 1) * FP_W, y = y0 + H * (0.08 + 0.7 * rnd(i + 600)), z = (rnd(i + 700) * 2 - 1) * 0.18;
    const double a = (rnd(i + 800) - 0.5) * 1.6, l = 0.12 + 0.18 * rnd(i + 900);
    beam(q, {x - jsSin(a) * l, y - jsCos(a) * l, z}, {x + jsSin(a) * l, y + jsCos(a) * l, z - 0.04}, 0.06 + 0.05 * rnd(i + 1000), i % 3 ? BRONZE : shade(BRONZE, 1.25), 0.03);
  }
}
}  // namespace
inline void sculptureNaissanceFormes(MeshBuilder& out, const Fit& fit) { using namespace sculpture_zadkine_groups_ts; fitted(out, fit, HX, HZ, naissance); }
inline void sculptureFilsProdigue(MeshBuilder& out, const Fit& fit) { using namespace sculpture_zadkine_groups_ts; fitted(out, fit, HX, HZ, prodigue); }

// ---- monument-debussy.ts
namespace monument_debussy_ts {
using namespace mk_ts;
using palaces::fitted;
using minor_sculpt::Relief;
using minor_sculpt::Pose;
using minor_sculpt::LoftRing;
using minor_sculpt::smallFigure;
constexpr double HX = 4.96, HZ = 0.86;
constexpr double X_PANEL = 1.45, X_INNER = 2.15, X_BAY = 4.1, PIER_Z = HZ, PANEL_Z = 0.6, H = 7.1, SLAB = 0.4, SLAB_OUT = 0.06, BLOCK_H = 2.5, CORNICE_H = 0.25, CORNICE_OUT = 0.06, FOOT_H = 0.35;
inline void slab(MeshBuilder& q, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c) {  // monument-debussy.ts:42
  box(q, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, surfaceTag("stucco"));
}
inline void lines(MeshBuilder& q, double cx, double w, double z, double y0, double y1, const std::vector<double>& rows) {  // :45
  const Rgb LETTER = hex("#77756c");
  const double step = (y1 - y0) / rows.size();
  for (size_t i = 0; i < rows.size(); i++) {
    const double f = rows[i];
    if (f <= 0) continue;
    const double yc = y1 - step * (i + 0.5), lw = w * f;
    slab(q, cx - w / 2, cx - w / 2 + lw, z - 0.012, z, yc - step * 0.22, yc + step * 0.22, LETTER);
  }
}
inline void core(MeshBuilder& q) {  // :54
  const Rgb STONE = hex("#c9c4b7"), FOOT = hex("#a9a594");
  auto y = [](double v) { return G + v; };
  for (double s : {-1.0, 1.0}) {
    const double AB[2][2] = {{X_BAY, HX}, {X_PANEL, X_INNER}};
    for (const auto& ab : AB) {
      const double a = ab[0], b = ab[1];
      const double x0 = s < 0 ? -b : a, x1 = s < 0 ? -a : b;
      slab(q, x0, x1, -PIER_Z, PIER_Z, y(FOOT_H), y(H - SLAB), STONE);
      slab(q, x0 - 0.01, x1 + 0.01, -PIER_Z - 0.01, PIER_Z + 0.01, y(0), y(FOOT_H), FOOT);
    }
    const double bx0 = s < 0 ? -X_BAY : X_INNER, bx1 = s < 0 ? -X_INNER : X_BAY;
    slab(q, bx0, bx1, -PANEL_Z, PANEL_Z, y(0), y(BLOCK_H), STONE);
    slab(q, bx0, bx1, -PANEL_Z - CORNICE_OUT, PANEL_Z + CORNICE_OUT, y(BLOCK_H), y(BLOCK_H + CORNICE_H), shade(STONE, 1.03));
  }
  slab(q, -X_PANEL, X_PANEL, -PANEL_Z, PANEL_Z, y(0), y(H - SLAB), STONE);
  slab(q, -HX - SLAB_OUT, HX + SLAB_OUT, -PIER_Z - SLAB_OUT, PIER_Z + SLAB_OUT, y(H - SLAB), y(H), shade(STONE, 0.97));
}
inline void poolSide(MeshBuilder& q) {  // :73
  const Rgb STONE = hex("#c9c4b7"), STAIN = hex("#8a8569");
  const double z = -PANEL_Z;
  for (double s : {-1.0, 1.0}) {
    const double cx = s * (X_INNER + X_BAY) / 2, w = X_BAY - X_INNER - 0.24;
    slab(q, cx - w / 2, cx + w / 2, z - 0.015, z, G + 0.25, G + BLOCK_H - 0.12, STAIN);
  }
  Relief r(q, 0, G, z, STONE, 0.35);
  { Pose p; p.hip = {-0.15, 3.1, 0.14}; p.chest = {-0.1, 4.45, 0.16}; p.head = {-0.05, 5.4, 0.15}; p.k = 0.46;
    p.armL = std::array<V3, 2>{V3{-0.75, 4.0, 0.16}, V3{-0.55, 3.35, 0.2}}; p.armR = std::array<V3, 2>{V3{0.55, 4.95, 0.16}, V3{0.75, 5.7, 0.18}};
    minor_sculpt::figure(r, p); }
  r.loft({{{-0.15, 3.05, 0.12}, 0.5, 0.14}, {{-0.17, 2.0, 0.12}, 0.52, 0.13}, {{-0.2, 0.9, 0.1}, 0.6, 0.11}, {{-0.2, 0.45, 0.08}, 0.66, 0.09}}, 8);
  r.disc({0.85, 5.95, 0.08}, 0.38, 0.08, 12);
  r.tube({0.62, 5.62, 0.14}, {0.62, 6.25, 0.14}, 0.035, 0.035, 4);
  r.tube({1.08, 5.62, 0.14}, {1.08, 6.25, 0.14}, 0.035, 0.035, 4);
  r.disc({-0.85, 1.25, 0.06}, 0.42, 0.07, 14);
  for (int i = 0; i < 4; i++) {
    const double v = 0.35 + i * 0.32;
    r.tube({0.35, v, 0.06}, {1.3, v + 0.18, 0.06}, 0.07, 0.05, 4, 0.6, true);
  }
  r.fan({-1.2, 6.5, 0.05}, -1.2, -0.2, 0.7, 6, 0.1);
  r.wing({0.95, 2.6, 0.08}, 1.1, 2.2, 1.1, 7);
}
inline void gardenSide(MeshBuilder& q) {  // :105
  const Rgb STONE = hex("#c9c4b7"), LETTER = hex("#77756c");
  const double z = -PANEL_Z;
  const double RZ = 2.7;
  Relief r(q, 0, G, z, STONE, 0.3);
  r.wing({-1.0, 5.9, 0.06}, 0.3, 1.5, 0.9, 8);
  r.disc({0.72, 5.55, 0.06}, 0.55, 0.1, 16);
  r.lump({0.9, 5.65, 0.16}, 0.32, 0.4, 0.08, 6, true, 2);
  for (int i = 0; i < 6; i++) {
    const double u = -0.55 + i * 0.14, top = 5.15 - std::fabs(i - 2.5) * 0.12;
    r.tube({u, 4.1, 0.05}, {u, top, 0.05}, 0.045, 0.045, 4, 0.6, true);
  }
  for (int row = 0; row < 2; row++) {
    for (int i = 0; i < 9; i++) {
      const double u = -1.25 + i * 0.3 + (row ? 0.15 : 0);
      r.lump({u, 4.0 - row * 0.3, 0.08}, 0.1, 0.12, 0.08, 5, true, 2);
    }
  }
  for (int i = 0; i < 4; i++) smallFigure(r, -1.15 + i * 0.3, RZ + 0.05, 1.0, i, 0.06);
  r.face({0.2, RZ + 0.15, 0.04}, {1.38, RZ + 0.15, 0.04}, {1.38, RZ + 1.35, 0.14}, {0.2, RZ + 0.45, 0.14}, {0, -0.2, 1});
  smallFigure(r, 0.05, RZ + 0.05, 0.9, 1, 0.12);
  lines(q, 0, 2.6, z, G + 0.4, G + RZ - 0.1, {0.95, 0.9, 0.7, 0.25, 0, 0, 0.85, 0.9, 0.9, 0.6, 0.4});
  for (int i = 0; i < 5; i++) slab(q, -0.9, 0.9, z - 0.01, z, G + 1.95 + i * 0.04, G + 1.965 + i * 0.04, LETTER);
  for (double s : {-1.0, 1.0}) {
    const double cx = s * (X_INNER + X_BAY) / 2;
    lines(q, cx, X_BAY - X_INNER - 0.2, z, G + 0.15, G + BLOCK_H - 0.08, {0.95, 0.9, 0.95, 0.85, 0.95, 0.9, 0.95, 0.9, 0.85, 0.95, 0.9, 0.95, 0.8, 0.9, 0.95, 0.6});
  }
  signText(q, "CLAUDE DEBUSSY", (X_INNER + X_BAY) / 2, G + BLOCK_H + CORNICE_H / 2, PANEL_Z + CORNICE_OUT + 0.005, 0.13, LETTER);
  signText(q, "MUSICIEN FRAN\xC3\x87" "AIS", -(X_INNER + X_BAY) / 2, G + BLOCK_H + CORNICE_H / 2, PANEL_Z + CORNICE_OUT + 0.005, 0.13, LETTER);
}
inline void turned(MeshBuilder& out, const MeshBuilder& b) {  // :141
  const size_t base = out.positions.size() / 3;
  for (size_t i = 0; i < b.positions.size(); i += 3) {
    out.positions.push_back(-b.positions[i]); out.positions.push_back(b.positions[i + 1]); out.positions.push_back(-b.positions[i + 2]);
    out.normals.push_back(-b.normals[i]); out.normals.push_back(b.normals[i + 1]); out.normals.push_back(-b.normals[i + 2]);
  }
  for (double u : b.uvs) out.uvs.push_back(u);
  for (double c : b.colors) out.colors.push_back(c);
  for (uint32_t i : b.indices) out.indices.push_back(uint32_t(base + i));
}
inline void draw(MeshBuilder& q) {  // :153
  core(q);
  poolSide(q);
  MeshBuilder back;
  gardenSide(back);
  turned(q, back);
}
}  // namespace
inline void monumentDebussy(MeshBuilder& out, const Fit& fit) { using namespace monument_debussy_ts; fitted(out, fit, HX, HZ, draw); }

// ---- monument-leclerc-orleans.ts
namespace monument_leclerc_orleans_ts {
using namespace mk_ts;
using palaces::fitted;
constexpr double G0 = 0;   // draped entry: the builder's y = 0 is the ground under each vertex
constexpr double HX = 12.5, HZ = 24;
constexpr double STATUE_Z = -17, TER_H = 0.9, ESP_HW = 9.5, ESP_Z1 = 19.5;
constexpr int STAIR_N = 6;
constexpr double STAIR_RUN = 4.5, LAWN_HW = 12.5, LAWN_Z0 = -24, LAWN_Z1 = -9.5, PLAT_HW = 7.5, PLAT_H = 0.9;
constexpr int PLAT_N = 6;
constexpr double PLAT_RUN = 3.0, SLAB_HW = 0.8, SLAB_Z0 = 10, SLAB_PROUD = 0.12, PED_HW = 1.0, PED_HD = 1.85, PED_H = 4.7, COURSE = 0.5;
constexpr double NICHE_HW = 0.45, NICHE_Y0 = 2.5, NICHE_Y1 = 4.1, NICHE_D = 0.35, POLE_H = 20, POLE_R0 = 0.16, POLE_R1 = 0.06, POLE_X = 6, FLAG_W = 4.2, FLAG_H = 2.8;
constexpr double HEAD_H = 0.09, HEAD_GAP = 0.12, INS_H = 0.06, INS_GAP = 0.095;
constexpr bool STAND_IN = false;
constexpr double PLAT_TOP = G0 + TER_H + PLAT_H;
inline void flight(MeshBuilder& q, double hw, double zLow, double run, double y0, double h, int n, const Rgb& c) {  // monument-leclerc-orleans.ts:50
  for (int i = 0; i < n; i++) {
    const double z1 = zLow - (run * i) / n;
    block(q, -hw, hw, z1 - (run * (n - i)) / n, z1, y0, y0 + (h * (i + 1)) / n, shade(c, i % 2 ? 0.96 : 1));
  }
}
inline void figure(MeshBuilder& q, double x, double y, double z) {  // :57
  const Rgb B = hex("#3d4a40");
  prism(q, x, z, y, y + 0.5, 0.2, 8, B, FIXED, 0.22, false);
  prism(q, x, z, y + 0.5, y + 1.7, 0.34, 10, B, FIXED, 0.27, false);
  prism(q, x, z, y + 1.7, y + 2.2, 0.29, 10, B, FIXED, 0.3, true);
  prism(q, x, z, y + 2.2, y + 2.8, 0.13, 10, B, FIXED, 0.12, true);
}
inline void draw(MeshBuilder& q) {  // :64
  const Rgb STONE = hex("#a9a69e"), PAVE = hex("#8a5444"), LAWN = hex("#4f6f3a"), GRANITE = hex("#232526"), STEEL = hex("#c9ccce"), GILT = hex("#c8a24a");
  const Rgb POLE = hex("#e2e2df"), BLUE = hex("#24408e"), WHITE = hex("#f2f2f2"), RED = hex("#d0283a");
  const std::vector<std::string> INSCRIPTION = {"Jurez de ne d\xC3\xA9poser les armes", "que le jour o\xC3\xB9 nos couleurs,", "nos belles couleurs, flotteront", "sur la cath\xC3\xA9" "drale de Strasbourg"};
  const std::vector<std::string> HEADING = {"GENERAL LECLERC", "DE HAVTECLOCQVE", "MARECHAL DE FRANCE", "1902   1947"};
  const double t = G0 + TER_H;
  block(q, -ESP_HW, ESP_HW, LAWN_Z1, ESP_Z1, 0, t, PAVE);
  for (double f : {-1.0, 1.0}) block(q, f * ESP_HW - 0.3, f * ESP_HW + 0.3, LAWN_Z1, ESP_Z1, 0, t + 0.08, STONE);
  flight(q, ESP_HW, ESP_Z1 + STAIR_RUN, STAIR_RUN, G0, TER_H, STAIR_N, STONE);
  const double z1 = ESP_Z1 + STAIR_RUN, top = t + SLAB_PROUD;
  block(q, -SLAB_HW, SLAB_HW, SLAB_Z0, z1, 0, top, shade(GRANITE, 1.2));
  for (double f : {-1.0, 1.0}) block(q, f * SLAB_HW - (f > 0 ? 0.06 : 0), f * SLAB_HW + (f < 0 ? 0.06 : 0), SLAB_Z0, z1, 0, top + 0.06, STEEL);
  for (double z = SLAB_Z0 + 0.3; z < z1 - 2.2; z += 0.22) {
    const double off = jsSin(z * 2.1) * 0.12;
    block(q, -SLAB_HW + 0.12 + off, SLAB_HW - 0.12 + off, z, z + 0.05, top, top + 0.02, shade(STEEL, 0.55));
  }
  block(q, -0.62, 0.62, z1 - 2.0, z1 - 0.25, top, top + 0.025, GILT);
  block(q, -0.05, 0.05, z1 - 2.6, z1 - 2.1, top, top + 0.03, GILT);
  block(q, -0.2, 0.2, z1 - 2.4, z1 - 2.36, top, top + 0.03, GILT);
  block(q, -0.14, 0.14, z1 - 2.28, z1 - 2.24, top, top + 0.03, GILT);
  for (size_t i = 0; i < HEADING.size(); i++) signText(q, HEADING[i], 0, top - 0.1 - i * HEAD_GAP, z1 + 0.01, HEAD_H, GILT);
  const double qy = top - 0.12 - HEADING.size() * HEAD_GAP;
  for (size_t i = 0; i < INSCRIPTION.size(); i++) signText(q, INSCRIPTION[i], 0, qy - i * INS_GAP, z1 + 0.01, INS_H, GILT);
  block(q, -LAWN_HW, LAWN_HW, LAWN_Z0, LAWN_Z1, 0, t, STONE);
  block(q, -LAWN_HW + 0.3, LAWN_HW - 0.3, LAWN_Z0 + 0.3, LAWN_Z1 - 0.3, t, t + 0.04, LAWN);
  block(q, -PLAT_HW, PLAT_HW, LAWN_Z0 + 0.6, LAWN_Z1 - 0.6 - PLAT_RUN, t, PLAT_TOP, STONE);
  flight(q, PLAT_HW, LAWN_Z1 - 0.6, PLAT_RUN, t, PLAT_H, PLAT_N, STONE);
  const double p0 = PLAT_TOP, zc = STATUE_Z;
  block(q, -PED_HW, PED_HW, zc - PED_HD, zc + PED_HD, p0, p0 + NICHE_Y0, GRANITE);
  block(q, -PED_HW + NICHE_D, PED_HW - NICHE_D, zc - PED_HD, zc + PED_HD, p0 + NICHE_Y0, p0 + NICHE_Y1, GRANITE);
  for (double s : {-1.0, 1.0}) {
    block(q, -PED_HW, PED_HW, s < 0 ? zc - PED_HD : zc + NICHE_HW, s < 0 ? zc - NICHE_HW : zc + PED_HD, p0 + NICHE_Y0, p0 + NICHE_Y1, GRANITE);
    for (int k = 0; k < 5; k++) {
      const double a = ((k + 1) / 6.0) * (PI / 2), w = NICHE_HW * jsCos(a);
      for (double f : {-1.0, 1.0}) block(q, f > 0 ? PED_HW - NICHE_D : -PED_HW, f > 0 ? PED_HW : -PED_HW + NICHE_D, zc - NICHE_HW, zc - w, p0 + NICHE_Y1 - NICHE_HW + NICHE_HW * jsSin(a) - 0.001, p0 + NICHE_Y1, GRANITE);
      for (double f : {-1.0, 1.0}) block(q, f > 0 ? PED_HW - NICHE_D : -PED_HW, f > 0 ? PED_HW : -PED_HW + NICHE_D, zc + w, zc + NICHE_HW, p0 + NICHE_Y1 - NICHE_HW + NICHE_HW * jsSin(a) - 0.001, p0 + NICHE_Y1, GRANITE);
    }
    block(q, s * (PED_HW - NICHE_D) - 0.001 * s, s * (PED_HW - NICHE_D), zc - NICHE_HW, zc + NICHE_HW, p0 + NICHE_Y0, p0 + NICHE_Y1, hex("#0c0d0d"));
  }
  block(q, -PED_HW, PED_HW, zc - PED_HD, zc + PED_HD, p0 + NICHE_Y1, p0 + PED_H, GRANITE);
  for (double y = COURSE; y < PED_H - 0.1; y += COURSE) block(q, -PED_HW - 0.01, PED_HW + 0.01, zc - PED_HD - 0.01, zc + PED_HD + 0.01, p0 + y - 0.015, p0 + y + 0.015, shade(GRANITE, 0.6));
  const double zf = zc + PED_HD + 0.002;
  block(q, -0.32, 0.32, zf, zf + 0.02, p0 + 3.2, p0 + 3.95, shade(GRANITE, 1.5));
  block(q, -0.03, 0.03, zf + 0.02, zf + 0.03, p0 + 3.3, p0 + 3.85, GILT);
  block(q, -0.14, 0.14, zf + 0.02, zf + 0.03, p0 + 3.62, p0 + 3.66, GILT);
  block(q, -0.1, 0.1, zf + 0.02, zf + 0.03, p0 + 3.72, p0 + 3.75, GILT);
  { const double WS[3] = {0.95, 0.6, 0.35}; for (int i = 0; i < 3; i++) block(q, -0.8 * WS[i], 0.8 * WS[i], zf, zf + 0.012, p0 + 2.85 - i * 0.22, p0 + 2.95 - i * 0.22, shade(STONE, 1.15)); }
  for (double f : {-1.0, 1.0}) {
    const double x = f * POLE_X;
    prism(q, x, zc, t, t + POLE_H, POLE_R0, 10, POLE, FIXED, POLE_R1, true);
    const double fy1 = t + POLE_H - 0.4, fy0 = fy1 - FLAG_H, fx = x + f * 0.1, d = FLAG_W / 3;
    const Rgb CS[3] = {BLUE, WHITE, RED};
    for (int i = 0; i < 3; i++) block(q, jsMin(fx + f * i * d, fx + f * (i + 1) * d), jsMax(fx + f * i * d, fx + f * (i + 1) * d), zc - 0.02, zc + 0.02, fy0, fy1, CS[i]);
  }
  if (STAND_IN) figure(q, 0, PLAT_TOP + PED_H, STATUE_Z);
}
}  // namespace
inline void monumentLeclercOrleans(MeshBuilder& out, const Fit& fit) { using namespace monument_leclerc_orleans_ts; fitted(out, fit, HX, HZ, draw); }

}  // namespace geo
