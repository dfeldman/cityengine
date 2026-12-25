// paris_foch.hpp — the stone under Marshal Foch on horseback, place du Trocadéro (Robert Wlérick and Raymond Martin, 1951). The bronze is a photo model attached on top (public/landmarks/paris-statues.json foch-equestre).
// Sizes: IGN's height model (12.4 m from the pavement to the top of the head, the shaft 5.0 m long, the platform level with the terrace behind, 0.85 m) and photographs (front, side) scaled to it; +-5 %, the benches' places +-1 m.
// Local frame: the horse looks to -z, y = 0 is the pavement in front.
#pragma once
#include <vector>
#include "kit.hpp"
#include "models.hpp"
#include "fit.hpp"
#include "signage.hpp"
#include "../letters3d_hook.hpp"
#include "../tune.hpp"
namespace geo {
namespace foch {
TUNE(double, PLAT_W, 2.3); TUNE(double, PLAT_F, 3.45); TUNE(double, PLAT_B, 3.6); TUNE(double, PLAT_H, 0.86);            // half width, reach to the front and back, height
TUNE(double, STEP_W, 1.58); TUNE(double, STEP_F, 3.05); TUNE(double, STEP_B, 2.95); TUNE(double, STEP_H, 1.26);
TUNE(double, CORE_W, 0.71); TUNE(double, CORE_F, 2.45); TUNE(double, CORE_B, 2.15); TUNE(double, TOP, 7.9);              // the shaft that carries the horse
TUNE(double, SIDE_W, 1.0); TUNE(double, SIDE_B, 2.55); TUNE(double, SIDE_TOP, 6.9); TUNE(double, GROOVE, 0.085); TUNE(double, GROOVE_IN, 0.14); TUNE(double, EDGE_R, 0.09);  // the panels along the sides
TUNE(int, HORSE_STANDIN, 0);  // 1: the old horseman of beams instead of a missing model
TUNE(double, FOUND, 1.4); TUNE(double, JOINT, 0.012); TUNE(double, COURSE, 1.13);
TUNE(int, STAIRS, 0);  // the game's ground has no terrace here: with 1 they lead to nothing
TUNE(double, STAIR_TO, 7.0); TUNE(double, STAIR_Z, -0.9); TUNE(double, STAIR_GO, 0.34); TUNE(int, STAIR_N, 5); TUNE(double, READ, 1.0);
/** the front's bronze letters: `u` to a reader's right of the middle, `y` the middle of the line */
inline void word(MeshBuilder& out, const std::u32string& t, const std::string& plain, double u, double y, double h, double wide, const Rgb& c, double zf) {
  double w = 0; w = h * wide * double(t.size()) * 1.12;
  letters3d::Line L{h, w, wide, h / 5, 0.035, FIXED, false, c};
  if (letters3d::layHook && letters3d::layHook(out, t, L, [&](double a, double v, double d) { return V3{(u + a) * READ, y - h / 2 + v, zf - d}; }, [](double) { return V3{0, 0, -1}; })) return;
  signText(out, plain, u * READ, y, zf - 0.03, h, c, 3.141592653589793);
}
inline void star(MeshBuilder& out, double u, double y, double r, const Rgb& c, double zf) {   // five points, a little ridge in the middle
  const double tag = surfaceTag("copper"); auto at = [&](int i) { const double a = i * 0.6283185307, q = i & 1 ? r * 0.42 : r; return V3{(u + std::sin(a) * q) * READ, y + std::cos(a) * q, zf - 0.012}; }; const V3 m{u * READ, y, zf - 0.04};
  for (int i = 0; i < 10; i++) { const V3 a = at(i), b = at(i + 1), a0{a[0], a[1], zf}, b0{b[0], b[1], zf}; out.quad({{a, b, m, m}}, {0, 0, -1}, UVQ, c, tag); out.quad({{a0, b0, b, a}}, {a[0] + b[0] - 2 * m[0], a[1] + b[1] - 2 * m[1], 0}, UVQ, shade(c, 0.8), tag); }
}
/** both sides' panels: a rounded front edge, a groove before the next */
inline void side(MeshBuilder& out, double s, double y0, const Rgb& stone, double tag) {
  const double z[5] = {-CORE_F + 1.05, -CORE_F + 2.08, -CORE_F + 3.12, -CORE_F + 4.16, SIDE_B}; std::vector<P2> p{{CORE_W, z[0]}};
  for (int i = 0; i < 4; i++) {
    const double a = z[i], b = z[i + 1] - (i < 3 ? GROOVE : 0), in = i ? SIDE_W - GROOVE_IN : CORE_W, r = EDGE_R; if (i) p.push_back({in, a});
    p.push_back({SIDE_W - r, a}); p.push_back({SIDE_W - r * 0.5, a + r * 0.134}); p.push_back({SIDE_W - r * 0.134, a + r * 0.5}); p.push_back({SIDE_W, a + r}); p.push_back({SIDE_W, b}); if (i < 3) p.push_back({SIDE_W - GROOVE_IN, b});
  }
  for (size_t i = 0; i + 1 < p.size(); i++) {
    const P2 a = p[i], b = p[i + 1]; const double dx = b.x - a.x, dz = b.z - a.z, l = std::hypot(dx, dz); if (l < 1e-6) continue;
    const bool deep = a.x < SIDE_W - EDGE_R - 0.001 && b.x < SIDE_W - EDGE_R - 0.001;
    out.quad({{{s * a.x, y0, a.z}, {s * b.x, y0, b.z}, {s * b.x, SIDE_TOP, b.z}, {s * a.x, SIDE_TOP, a.z}}}, {s * dz / l, 0, -dx / l}, UVQ, shade(stone, deep ? 0.62 : 0.97), tag);
    if (dz > 1e-6) out.quad({{{s * a.x, SIDE_TOP, a.z}, {s * b.x, SIDE_TOP, b.z}, {s * CORE_W * 0.5, SIDE_TOP, b.z}, {s * CORE_W * 0.5, SIDE_TOP, a.z}}}, {0, 1, 0}, UVQ, shade(stone, 0.86), tag);
  }
}
}  // namespace foch
inline void fochStone(MeshBuilder& out) {
  using namespace foch; const Rgb stone = hex("#cbc1ab"), low = hex("#bdb4a0"), dark = hex("#8d8473"), brz{0.36, 0.40, 0.37}, red{0.40, 0.18, 0.12}; const double tag = surfaceTag("concrete");
  auto slab = [&](double w, double f, double b, double y0, double y1, const Rgb& c) { box(out, 0, (y0 + y1) / 2, (b - f) / 2, w, (y1 - y0) / 2, (b + f) / 2, c, tag); };
  auto joint = [&](double w, double f, double b, double y) { box(out, 0, y, (b - f) / 2, w + 0.003, JOINT / 2, (b + f) / 2 + 0.003, dark, tag); };
  slab(PLAT_W, PLAT_F, PLAT_B, -FOUND, PLAT_H, low); slab(STEP_W, STEP_F, STEP_B, PLAT_H, STEP_H, low); slab(CORE_W, CORE_F, CORE_B, STEP_H, TOP, stone);
  for (double s : {-1.0, 1.0}) side(out, s, STEP_H, stone, tag);
  box(out, 0, (STEP_H + SIDE_TOP) / 2, (CORE_B + SIDE_B) / 2, SIDE_W - 0.002, (SIDE_TOP - STEP_H) / 2, (SIDE_B - CORE_B) / 2, shade(stone, 0.96), tag);   // the back
  for (double y = SIDE_TOP; y > STEP_H + 0.3; y -= COURSE) { joint(CORE_W, CORE_F, 0, y); if (y < SIDE_TOP) for (int i = 0; i < 4; i++) { const double a = -CORE_F + 1.05 + i * 1.035 + EDGE_R, b = i < 3 ? a + 1.035 - EDGE_R - GROOVE : SIDE_B; box(out, 0, y, (a + b) / 2, SIDE_W + 0.003, JOINT / 2, (b - a) / 2, dark, tag); } }
  for (double x : {-1.45, 0.0, 1.45}) box(out, x, PLAT_H / 2, -PLAT_F, JOINT / 2, PLAT_H / 2, 0.003, dark, tag);
  for (double z : {-2.0, -0.4, 1.2}) box(out, 0, PLAT_H / 2, z, PLAT_W + 0.003, PLAT_H / 2, JOINT / 2, dark, tag);
  // the letters: FOCH (its O and C have gone rust red), the years, one narrow column, seven stars
  const double zf = -CORE_F, t = TOP - 1.10;
  word(out, U"F", "F", -0.285, t - 0.165, 0.33, 0.55, brz, zf); word(out, U"O", "O", -0.10, t - 0.165, 0.33, 0.6, red, zf); word(out, U"C", "C", 0.09, t - 0.165, 0.33, 0.6, red, zf); word(out, U"H", "H", 0.28, t - 0.165, 0.33, 0.6, brz, zf);
  struct Row { const char32_t* t; const char* p; double y, h; };
  for (const Row& r : {Row{U"1851-1929", "1851-1929", 0.46, 0.09}, Row{U"MARECHAL", "MARECHAL", 0.68, 0.135}, Row{U"DE", "DE", 0.875, 0.135}, Row{U"FRANCE", "FRANCE", 1.065, 0.135}, Row{U"DE", "DE", 1.245, 0.135}, Row{U"GRANDE", "GRANDE", 1.43, 0.135}, Row{U"BRETAGNE", "BRETAGNE", 1.61, 0.135}, Row{U"ET DE", "ET DE", 1.805, 0.135}, Row{U"POLOGNE", "POLOGNE", 1.995, 0.135}}) word(out, r.t, r.p, 0, t - r.y, r.h, 0.6, brz, zf);
  for (auto& q : {P2{0, 0}, P2{0, 0.26}, P2{0, -0.25}, P2{-0.185, 0.13}, P2{0.17, 0.125}, P2{-0.195, -0.125}, P2{0.185, -0.125}}) star(out, q.x, t - 2.53 + q.z, 0.066, brz, zf);
  // left and right of the platform the stairs up to the terrace, and its two stone benches
  if (STAIRS) for (double s : {-1.0, 1.0}) {
    for (int i = 0; i < STAIR_N; i++) { const double z0 = STAIR_Z + i * STAIR_GO, y1 = PLAT_H * (i + 1) / STAIR_N, zb = PLAT_B; box(out, s * (PLAT_W + STAIR_TO) / 2, (y1 - FOUND) / 2, (z0 + zb) / 2, (STAIR_TO - PLAT_W) / 2, (y1 + FOUND) / 2, (zb - z0) / 2, shade(low, 0.9 + 0.02 * i), tag); }
    box(out, s * 4.0, PLAT_H + 0.40, 4.4, 0.95, 0.07, 0.24, low, tag); for (double d : {-0.6, 0.6}) box(out, s * 4.0 + d, PLAT_H - 0.1, 4.4, 0.12, 0.43, 0.18, shade(low, 0.9), tag);
  }
}
}  // namespace geo
