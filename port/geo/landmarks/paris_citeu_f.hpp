// landmarks/paris/citeu/maison-{cambodge,coree}.ts. `// file.ts:N` tags. block() is batch2_tag::block, qualified at every call.
// Names live in geo::citeu_f_ts.
#pragma once
#include <array>
#include <cmath>
#include <vector>

#include "../jsnum.hpp"
#include "../js_trig.hpp"
#include "fit.hpp"
#include "kit.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_common.hpp"
#include "paris_batch2_fronts.hpp"

namespace geo {
namespace citeu_f_ts {

using palaces::rectOn;
using Box = std::array<double, 4>;

namespace cambodge {
// maison-cambodge.ts:9-22
inline const Rgb STONE = hex("#e6e1d2"), TRIM = hex("#c8c1ae"), DEEP = hex("#a9a391"), GLASS = hex("#36424a");
inline const Rgb DOOR = hex("#2c3437"), LOUVRE = hex("#5d6664"), GILT = hex("#a59a6e"), ROOF = hex("#9b978a");
inline const double ash = surfaceTag("stucco");
inline const Box WING_W = {-25.3, -10.8, -30.8, 24}, WING_E = {11, 25.1, -30.6, 25.2};
inline const Box FRONT = {-10.8, 11, -20, -1.2}, BACK = {-12.3, 12.5, 23.7, 27.9}, BACK_BAY = {-3.8, 3, 27.9, 31};
constexpr double H = 19.5, GF = 4.2, FL = 3.05, LEVELS = 5, EAVE = 0.45, EAVE_OUT = 0.35, ATTIC_H = 3.0, ATTIC_IN = 2.2;
constexpr double BACK_H = 4.5, WIN_W = 2.1, WIN_H = 1.15, BAY = 3.2, SLOT_W = 1.6;
constexpr double TERR = 1.6, TERR_Z = -29.5, STAIR_W = 5, STEPS = 9, LION_H = 1.8;
constexpr double SPIRE[4][2] = {{2.6, 1.3}, {2.0, 1.1}, {1.45, 1.0}, {0.95, 0.9}}, SPIRE_TIP = 3.2;

struct Span { double plane, a, c; };
// maison-cambodge.ts:27
inline Span span(Face f, const Box& b) {
  return f == Face::mz ? Span{b[2], b[0], b[1]} : f == Face::pz ? Span{b[3], b[0], b[1]} : f == Face::mx ? Span{b[0], b[2], b[3]} : Span{b[1], b[2], b[3]};
}
// maison-cambodge.ts:30 a stone range: wide low windows in rows over a taller ground floor, a thin eave
inline void range(MeshBuilder& out, const Box& b, double g, const std::vector<Face>& faces, double top = H) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], z1 = b[3];
  batch2_tag::block(out, x0, x1, z0, z1, g - 0.3, top, STONE, ash);
  batch2_tag::block(out, x0 - EAVE_OUT, x1 + EAVE_OUT, z0 - EAVE_OUT, z1 + EAVE_OUT, top, top + EAVE, TRIM);
  batch2_tag::block(out, x0 + 0.2, x1 - 0.2, z0 + 0.2, z1 - 0.2, top + EAVE, top + EAVE + 0.02, ROOF);
  for (Face f : faces) {
    const Span sp = span(f, b);
    const double n = jsMax(1, std::floor((sp.c - sp.a) / BAY));
    for (int s = 0; s < LEVELS; s++) {
      const double y = g + GF + s * FL + 1.0;
      if (y + WIN_H > top - 0.4) break;
      for (int k = 0; k < n; k++) {
        const double t = sp.a + (sp.c - sp.a) * (k + 0.5) / n;
        rectOn(out, f, sp.plane, t - WIN_W / 2, t + WIN_W / 2, y, y + WIN_H, GLASS, 0.06);
      }
    }
    for (int k = 0; k < n; k++) { const double t = sp.a + (sp.c - sp.a) * (k + 0.5) / n; rectOn(out, f, sp.plane, t - 0.9, t + 0.9, g + 1.0, g + 3.2, GLASS, 0.06); }
  }
}
// maison-cambodge.ts:49 a wing's end toward the court
inline void wingEnd(MeshBuilder& out, const Box& b, double g) {
  const double x0 = b[0], x1 = b[1], z0 = b[2], m = (x0 + x1) / 2;
  rectOn(out, Face::mz, z0, m - SLOT_W / 2, m + SLOT_W / 2, g + GF, H - 1.2, LOUVRE, 0.08);
  for (double y = g + GF + 0.4; y < H - 1.4; y += 0.7) rectOn(out, Face::mz, z0, m - SLOT_W / 2, m + SLOT_W / 2, y, y + 0.12, TRIM, 0.12);
  for (int s = 0; s < LEVELS; s++) {
    const double y = g + GF + s * FL + 1.0;
    for (double t : {x0 + 2.2, x1 - 2.2}) rectOn(out, Face::mz, z0, t - 1.3, t + 1.3, y, y + WIN_H, GLASS, 0.06);
  }
  rectOn(out, Face::mz, z0, m - 2, m + 2, g + 0.8, g + 3.4, GLASS, 0.06);
}
// maison-cambodge.ts:60 the front range's court face
inline void frontFace(MeshBuilder& out, double g) {
  const double x0 = FRONT[0], x1 = FRONT[1], z0 = FRONT[2], y0 = g + TERR;
  rectOn(out, Face::mz, z0, x0 + 0.6, x1 - 0.6, y0, y0 + 3.4, DOOR, 0.04);
  for (int i = 0; i <= 10; i++) { const double x = x0 + 0.6 + (x1 - x0 - 1.2) * i / 10; batch2_tag::block(out, x - 0.3, x + 0.3, z0 - 0.45, z0, y0, y0 + 3.4, STONE, ash); }
  batch2_tag::block(out, x0, x1, z0 - 0.6, z0, y0 + 3.4, y0 + 3.8, TRIM);
  rectOn(out, Face::mz, z0, -5.2, 5.2, y0 + 3.95, y0 + 4.45, DEEP, 0.07);
  rectOn(out, Face::mz, z0, -2.4, 2.4, y0 + 4.7, y0 + 7.3, TRIM, 0.12);
}
// maison-cambodge.ts:70 the raised court, its stair, the lions
inline void court(MeshBuilder& out, double g) {
  const double x0 = WING_W[1], x1 = WING_E[0], z1 = FRONT[2];
  batch2_tag::block(out, x0, x1, TERR_Z + 3, z1, g - 0.3, g + TERR, DEEP, ash);
  batch2_tag::block(out, x0, -STAIR_W / 2 - 2, TERR_Z, TERR_Z + 3, g - 0.3, g + TERR + 0.8, STONE, ash);
  batch2_tag::block(out, STAIR_W / 2 + 2, x1, TERR_Z, TERR_Z + 3, g - 0.3, g + TERR + 0.8, STONE, ash);
  for (int i = 0; i < STEPS; i++) {
    const double z = TERR_Z - 2 + i * 0.5;
    batch2_tag::block(out, -STAIR_W / 2, STAIR_W / 2, z, TERR_Z + 3.1, g - 0.3, g + (i + 1) * TERR / STEPS, i % 2 ? TRIM : STONE);
  }
  for (double x : {-STAIR_W / 2 - 1, STAIR_W / 2 + 1}) {
    batch2_tag::block(out, x - 1, x + 1, TERR_Z - 2, TERR_Z + 1.5, g - 0.3, g + TERR + 0.9, STONE, ash);
    prism(out, x, TERR_Z - 0.3, g + TERR + 0.9, g + TERR + 0.9 + LION_H, 0.55, 6, TRIM, 0, 0.35);
  }
}
// maison-cambodge.ts:85 the attic and the stepped spire
inline void attic(MeshBuilder& out, double g) {
  const double x0 = FRONT[0], x1 = FRONT[1], z0 = FRONT[2], z1 = FRONT[3], i = ATTIC_IN, y = g + H + EAVE;
  batch2_tag::block(out, x0 + i, x1 - i, z0 + i, z1 - i, y, y + ATTIC_H, STONE, ash);
  rectOn(out, Face::mz, z0 + i, x0 + i + 1, x1 - i - 1, y + 0.8, y + ATTIC_H - 0.6, GLASS, 0.05);
  batch2_tag::block(out, x0 + i - 0.25, x1 - i + 0.25, z0 + i - 0.25, z1 - i + 0.25, y + ATTIC_H, y + ATTIC_H + 0.3, TRIM);
  const double zs = (z0 + z1) / 2;
  double h = y + ATTIC_H + 0.3;
  for (const auto& rd : SPIRE) { const double r = rd[0], d = rd[1]; batch2_tag::block(out, -r, r, zs - r, zs + r, h, h + d, STONE, ash); h += d; }
  prism(out, 0, zs, h, h + SPIRE_TIP, 0.75, 8, STONE, 0, 0.12);
  prism(out, 0, zs, h + SPIRE_TIP, h + SPIRE_TIP + 0.9, 0.12, 6, GILT, 0, 0.02);
}
}  // namespace cambodge

// maison-cambodge.ts:97
inline void maisonCambodge(MeshBuilder& out, const Fit& fit) {
  using namespace cambodge;
  const double g = fit.grade.value_or(0);
  range(out, WING_W, g, {Face::mx, Face::pz, Face::px});
  range(out, WING_E, g, {Face::px, Face::pz, Face::mx});
  wingEnd(out, WING_W, g);
  wingEnd(out, WING_E, g);
  range(out, FRONT, g, {Face::pz}, H - 0.5);
  frontFace(out, g);
  court(out, g);
  attic(out, g);
  // the back range: low, a glazed gallery to the courtyard, a bay on the peripherique side
  batch2_tag::block(out, BACK[0], BACK[1], BACK[2], BACK[3], g - 0.3, g + BACK_H, STONE, ash);
  batch2_tag::block(out, BACK[0], BACK[1], BACK[2] - 0.2, BACK[3] + 0.2, g + BACK_H, g + BACK_H + 0.3, TRIM);
  rectOn(out, Face::mz, BACK[2], BACK[0] + 0.5, BACK[1] - 0.5, g + 0.6, g + 3.6, GLASS, 0.05);
  batch2_tag::block(out, BACK_BAY[0], BACK_BAY[1], BACK_BAY[2], BACK_BAY[3], g - 0.3, g + BACK_H + 1.2, STONE, ash);
  rectOn(out, Face::pz, BACK_BAY[3], BACK_BAY[0] + 1, BACK_BAY[1] - 1, g + 1, g + BACK_H, DOOR, 0.05);
}

namespace coree {
// maison-coree.ts:10-26
inline const Rgb CONCRETE = hex("#b3b5b0"), STEEL = hex("#dfe2e0"), GLASS = hex("#2f3a42"), SLAB = hex("#9ea19d");
inline const Rgb BALUSTRADE = hex("#9fb8bd"), ROOF = hex("#8d8f8b"), SIGN = hex("#3b3e40");
inline const double conc = surfaceTag("concrete"), glass = surfaceTag("glass"), metal = surfaceTag("metal");
constexpr double BEARING = 18;
constexpr double H = 29.5, GF = 4.4, FLOOR = 2.8, GF_IN = 1.6, COL_R = 0.3, COL_PITCH = 6.5;
constexpr double LOUVRE_OUT = 0.7, LOUVRE_PITCH = 0.55, LOUVRE_H = 0.22, POST_PITCH = 3.6, PARAPET = 1.1;
constexpr double ANNEX_H = 14, ANNEX_CANOPY = 2.2, BAL_H = 1.1;
using EN = std::array<double, 2>;
inline const std::vector<EN> MAIN_EN = {{-28.9, 21.4}, {-8.2, -28.8}, {4.0, -23.9}, {3.6, -11.3}, {-1.8, -10.9}, {-3.0, -10.4},
  {-4.0, -9.8}, {-4.7, -9.0}, {-5.3, -8.0}, {-8.2, 5.2}, {-8.8, 7.7}, {-9.5, 9.8}, {-11.2, 12.8}, {-13.5, 15.3}, {-17.2, 17.6}};
inline const std::vector<EN> ANNEX_EN = {{4.0, -23.9}, {15.0, -19.4}, {15.8, -9.4}, {14.9, -9.4}, {16.2, -4.6}, {16.3, -2.6},
  {15.4, -2.5}, {16.7, 2.2}, {17.0, 6.1}, {8.7, 6.8}, {8.6, 4.7}, {4.9, 5.0}, {3.6, -11.3}};
constexpr double CENTRE[2] = {-9.5, -6.6};

// maison-coree.ts:36
inline Ring local(const std::vector<EN>& en) {
  const double b = BEARING * M_PI / 180, F0 = jsSin(b), F1 = jsCos(b), R0 = jsCos(b), R1 = -jsSin(b);
  Ring r;
  for (const EN& p : en) r.push_back({p[0] * R0 + p[1] * R1, -(p[0] * F0 + p[1] * F1)});
  const double cx = CENTRE[0] * R0 + CENTRE[1] * R1, cz = -(CENTRE[0] * F0 + CENTRE[1] * F1);
  Ring out;
  for (const P2& p : r) out.push_back({p.x - cx, p.z - cz});
  double a = 0;
  for (size_t i = 0; i < out.size(); i++) { const P2 p = out[i], q = out[(i + 1) % out.size()]; a += p.x * q.z - q.x * p.z; }
  if (a < 0) std::reverse(out.begin(), out.end());  // wound so (tz, -tx) is outward
  return out;
}
// maison-coree.ts:46 a vertical band round the ring (or along `edges`), its normal outward
inline void band(MeshBuilder& out, const Ring& ring, double y0, double y1, const Rgb& c, double tag, const std::vector<int>* edges = nullptr) {
  std::vector<int> all;
  if (!edges) for (size_t k = 0; k < ring.size(); k++) all.push_back((int)k);
  for (int i : edges ? *edges : all) {
    const P2 a = ring[i], q = ring[(i + 1) % ring.size()];
    const double L = jsHypot({q.x - a.x, q.z - a.z});
    if (L < 0.05) continue;
    const double tx = (q.x - a.x) / L, tz = (q.z - a.z) / L;
    out.quad({V3{a.x, y0, a.z}, V3{q.x, y0, q.z}, V3{q.x, y1, q.z}, V3{a.x, y1, a.z}}, V3{tz, 0, -tx},
             {V2{0, 0}, V2{L / 3, 0}, V2{L / 3, (y1 - y0) / 3}, V2{0, (y1 - y0) / 3}}, c, tag);
  }
}
// maison-coree.ts:57 points every `pitch` metres round the ring
inline std::vector<P2> along(const Ring& ring, double pitch, const std::vector<int>& edges) {
  std::vector<P2> pts;
  for (int i : edges) {
    const P2 a = ring[i], q = ring[(i + 1) % ring.size()];
    const double L = jsHypot({q.x - a.x, q.z - a.z}), n = jsMax(1, jsRound(L / pitch));
    for (int k = 0; k < n; k++) pts.push_back({a.x + (q.x - a.x) * k / n, a.z + (q.z - a.z) * k / n});
  }
  return pts;
}
// maison-coree.ts:66
inline void post(MeshBuilder& out, const P2& p, double y0, double y1, double r, const Rgb& c, double tag) {
  const Ring sq = {{p.x - r, p.z - r}, {p.x + r, p.z - r}, {p.x + r, p.z + r}, {p.x - r, p.z + r}};
  band(out, sq, y0, y1, c, tag);
}
}  // namespace coree

// maison-coree.ts:70
inline void maisonCoree(MeshBuilder& out, const Fit& fit) {
  using namespace coree;
  const double g = fit.grade.value_or(0);
  const Ring main = local(MAIN_EN), annex = local(ANNEX_EN);
  const int n = (int)main.size();
  std::vector<int> all;
  for (int i = 0; i < n; i++) all.push_back(i);
  // the edge shared with the annex carries no facade
  const P2 s = local({{4.0, -23.9}})[0], t = local({{3.6, -11.3}})[0];
  int shared = -1;
  for (int i = 0; i < n; i++) {
    const P2 p = main[i], q = main[(i + 1) % n];
    if ((jsHypot({p.x - s.x, p.z - s.z}) < 0.1 && jsHypot({q.x - t.x, q.z - t.z}) < 0.1)
        || (jsHypot({p.x - t.x, p.z - t.z}) < 0.1 && jsHypot({q.x - s.x, q.z - s.z}) < 0.1)) { shared = i; break; }
  }
  std::vector<int> faces;
  for (int i : all) if (i != shared) faces.push_back(i);
  // the glazed ground floor, set back behind its columns, and the soffit over it
  const Ring gf = offsetRing(main, -GF_IN);
  band(out, gf, g - 0.3, g + GF, GLASS, glass);
  for (const P2& p : along(main, COL_PITCH, faces)) post(out, p, g, g + GF, COL_R, CONCRETE, conc);
  capPolygon(out, gf, g + GF - 0.01, SLAB, conc);
  // the rooms: dark glazing behind thin floor-edge slabs, then the roof and its parapet
  band(out, main, g + GF, g + H, GLASS, glass, &faces);
  const std::vector<int> sh1 = {shared};
  band(out, main, g + GF, g + H, CONCRETE, conc, &sh1);
  for (double y = g + GF; y < g + H; y += FLOOR) band(out, main, y, y + 0.25, SLAB, conc, &faces);
  capPolygon(out, main, g + GF - 0.02, SLAB, FIXED);
  capPolygon(out, main, g + H, ROOF, conc);
  // the steel tube screen
  const Ring screen = offsetRing(main, LOUVRE_OUT);
  for (double y = g + GF + 0.3; y < g + H + PARAPET; y += LOUVRE_PITCH) band(out, screen, y, y + LOUVRE_H, STEEL, metal, &faces);
  for (const P2& p : along(screen, POST_PITCH, faces)) post(out, p, g + GF, g + H + PARAPET, 0.05, STEEL, metal);
  band(out, screen, g + GF - 0.4, g + GF, STEEL, metal, &faces);
  // the east block
  band(out, annex, g - 0.3, g + ANNEX_H, CONCRETE, conc);
  capPolygon(out, annex, g + ANNEX_H, ROOF, conc);
  band(out, offsetRing(annex, -0.1), g + ANNEX_H, g + ANNEX_H + BAL_H, BALUSTRADE, glass);
  // its front toward the road: the doors and the name
  int fi = 0; double best = 0;
  for (int i = 0; i < (int)annex.size(); i++) {
    const P2 a2 = annex[i], q2 = annex[(i + 1) % annex.size()];
    const double sx = q2.x - a2.x;
    if (sx > best) { best = sx; fi = i; }
  }
  const P2 a = annex[fi], q = annex[(fi + 1) % annex.size()];
  const double L = jsHypot({q.x - a.x, q.z - a.z}), tx = (q.x - a.x) / L, tz = (q.z - a.z) / L;
  auto at = [&](double tt, double d) -> P2 { return {a.x + tx * tt + tz * d, a.z + tz * tt - tx * d}; };
  band(out, {at(0.8, 0.05), at(L - 0.8, 0.05)}, g, g + 3.6, GLASS, glass);
  band(out, {at(L * 0.2, 0.06), at(L * 0.8, 0.06)}, g + 7.2, g + 7.8, SIGN, FIXED);
  const P2 c0 = at(-0.5, ANNEX_CANOPY), c1 = at(L + 0.5, ANNEX_CANOPY), c2 = at(L + 0.5, 0), c3 = at(-0.5, 0);
  capPolygon(out, {c0, c1, c2, c3}, g + 4.4, SLAB, conc);
  band(out, {c0, c1, c2, c3}, g + 4.0, g + 4.4, CONCRETE, conc);
}

}  // namespace citeu_f_ts

inline void maisonCambodge(MeshBuilder& out, const Fit& fit) { citeu_f_ts::maisonCambodge(out, fit); }
inline void maisonCoree(MeshBuilder& out, const Fit& fit) { citeu_f_ts::maisonCoree(out, fit); }

}  // namespace geo
