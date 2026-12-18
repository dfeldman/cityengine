// landmarks/paris/batch2/fronts.ts — hospital gates (tenon, trousseau, rothschild, debre, foch) and carmesChurch. `// fronts.ts:N` tags.
// batch2/tag.ts's `block` (kit block + a surface tag) is batch2_tag::block, qualified at every call because ADL would also find geo::block.
// The sign() over the lintel is a real signs call (SignSpec, signage.hpp).
#pragma once
#include <string>
#include "kit.hpp"
#include "fit.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "models.hpp"
#include "paris_palaces_common.hpp"
#include "signage.hpp"

namespace geo {
namespace batch2_tag {
// tag.ts:5
inline void block(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour, double tag = 0) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, tag);
}
}  // namespace batch2_tag

namespace fronts_ts {
using palaces::rectOn; using palaces::archOn; using palaces::pedimentOn; using palaces::slabOn; using palaces::clockOn; using palaces::palette;
inline const Rgb IRON = hex("#23272a");  // fronts.ts:13
struct GateOpts { bool clock = false, modern = false; };

// fronts.ts:19 — a hospital's gate: two piers and a lodge either side, a lintel, the railings running off
inline void gate(MeshBuilder& out, const Fit& fit, const std::string& name, const char* wall, const char* stone, const GateOpts& o) {
  const double y = fit.grade.value_or(0);
  const Rgb W = hex(wall), S = hex(stone);
  const palaces::Pal p = palette(stone);
  const double tag = surfaceTag(o.modern ? "concrete" : "brick"), st = surfaceTag(o.modern ? "concrete" : "ashlar");
  const double HW = 4.2, LODGE = 4.4, H = o.modern ? 4.2 : 5.6;
  for (double s : {-1.0, 1.0}) {
    const double x0 = s * HW, x1 = s * (HW + LODGE), xa = jsMin(x0, x1), xb = jsMax(x0, x1);
    batch2_tag::block(out, xa, xb, -2, 2, y, y + H, W, tag);
    batch2_tag::block(out, xa - 0.15, xb + 0.15, -2.15, 2.15, y + H, y + H + 0.3, S, st);
    if (!o.modern) {
      roof(out, xa - 0.1, xb + 0.1, -2.1, 2.1, y + H + 0.3, 2, 2.1, 2.1, hex("#4b5359"));
      rectOn(out, Face::mz, -2, xa + 1.2, xb - 1.2, y + 1.4, y + 4, p.glass, 0.05);
      rectOn(out, Face::mz, -2, xa + 0.9, xb - 0.9, y + 1.2, y + 1.35, S, 0.06);
      for (double x : {xa, xb}) batch2_tag::block(out, x - 0.2, x + 0.2, -2.2, -1.8, y, y + H, S, st);
    } else rectOn(out, Face::mz, -2, xa + 0.7, xb - 0.7, y + 0.5, y + H - 0.8, hex("#8fa9b3"), 0.05);
    // fronts.ts:34 — the railing out from the lodge
    const double a = s * (HW + LODGE), b = s * (HW + LODGE + 4), lo = jsMin(a, b), hi = jsMax(a, b);
    batch2_tag::block(out, lo, hi, -0.25, 0.25, y, y + 0.7, S, st);
    for (int i = 0; i <= 9; i++) { const double x = lo + (i * (hi - lo)) / 9; batch2_tag::block(out, x - 0.025, x + 0.025, -0.025, 0.025, y + 0.7, y + 2.7, IRON); }
    batch2_tag::block(out, lo, hi, -0.04, 0.04, y + 2.45, y + 2.55, IRON);
  }
  // fronts.ts:40 — the lintel over the way in, its name
  const double top = y + H + 1;
  batch2_tag::block(out, -HW, HW, -1.2, 1.2, y + H - 0.5, top, o.modern ? W : S, st);
  if (o.clock) {
    batch2_tag::block(out, -1.8, 1.8, -1, 1, top, top + 2.2, S, st);
    pedimentOn(out, Face::mz, -1, -2.1, 2.1, top + 2.2, 1.1, 0.25, shade(S, 1.05));
    clockOn(out, Face::mz, -1, 0, top + 1.1, 0.75, p);
  }
  // fronts.ts:46 the lintel's name
  SignSpec sp; sp.type = "flat"; sp.text = name; sp.h = 0.62; sp.face = "grotesque"; sp.colour = o.modern ? Rgb{0.15, 0.3, 0.55} : Rgb{0.13, 0.14, 0.17}; sp.tracking = 0.12; sp.lit = "none"; sp.w = 2 * HW - 0.8;
  sign(out, sp, signPoint(0, y + H + 0.1, -1.26, SIGN_PI));
}
}  // namespace fronts_ts

// fronts.ts:49-53
inline void tenonGate(MeshBuilder& out, const Fit& fit) { fronts_ts::gate(out, fit, "H\u00d4PITAL TENON", "#a5694a", "#ddd3bd", {true, false}); }
inline void trousseauGate(MeshBuilder& out, const Fit& fit) { fronts_ts::gate(out, fit, "H\u00d4PITAL TROUSSEAU", "#a5694a", "#d8cdb8", {true, false}); }
inline void rothschildGate(MeshBuilder& out, const Fit& fit) { fronts_ts::gate(out, fit, "H\u00d4PITAL ROTHSCHILD", "#c9b89a", "#ddd3bd", {false, false}); }
inline void debreGate(MeshBuilder& out, const Fit& fit) { fronts_ts::gate(out, fit, "H\u00d4PITAL ROBERT-DEBR\u00c9", "#e8e5de", "#f0eee8", {false, true}); }
inline void fochGate(MeshBuilder& out, const Fit& fit) { fronts_ts::gate(out, fit, "H\u00d4PITAL FOCH", "#d8cfbc", "#e5decd", {false, true}); }

// fronts.ts:60 — SAINT-JOSEPH-DES-CARMES: the Italian front in two orders, a nave with chapels, the dome at the crossing
inline void carmesChurch(MeshBuilder& out, const Fit& fit) {
  using namespace fronts_ts;
  const double y = fit.grade.value_or(0);
  const palaces::Pal p = palette("#d4c8ae", "#50575c");
  const Rgb S = p.stone, T = p.trim;
  const double tag = surfaceTag("ashlar");
  const double HZ = jsMin(25, fit.hz), NW = 7, CH = jsMin(13, fit.hx), Y1 = y + 11, Y2 = y + 20;
  // fronts.ts:63 — the chapels, the nave, its roof
  batch2_tag::block(out, -CH, CH, -HZ + 3, HZ, y, Y1, S, tag);
  batch2_tag::block(out, -NW, NW, -HZ + 1, HZ, y, Y2, S, tag);
  roof(out, -NW - 0.3, NW + 0.3, -HZ + 1, HZ + 0.2, Y2, 5, 0, 7.3, p.slate);
  roof(out, -CH - 0.2, CH + 0.2, -HZ + 3, HZ + 0.2, Y1, 2.2, 0, 3, shade(p.slate, 0.94));
  for (double s : {-1.0, 1.0}) for (double z = -HZ + 8; z < HZ - 5; z += 7) {
    archOn(out, s < 0 ? Face::mx : Face::px, s * CH, z, y + 3.4, 2, 5, p.glass);
    archOn(out, s < 0 ? Face::mx : Face::px, s * NW, z, Y1 + 2.4, 1.6, 4, p.glass);
  }
  // fronts.ts:68 — the front: lower order, four pilasters and a door; entablature; upper order with its volutes and pediment
  const double Z = -HZ, H = Y1 + 1.5;
  batch2_tag::block(out, -CH, CH, Z, Z + 3, y, H, S, tag);
  for (double x : {-11.5, -6.0, 6.0, 11.5}) {
    slabOn(out, Face::mz, Z, x - 0.55, x + 0.55, y + 1.2, H - 1.2, 0.35, T);
    slabOn(out, Face::mz, Z, x - 0.75, x + 0.75, y, y + 1.2, 0.5, T);
    slabOn(out, Face::mz, Z, x - 0.75, x + 0.75, H - 1.2, H - 0.8, 0.5, T);
  }
  slabOn(out, Face::mz, Z, -CH - 0.3, CH + 0.3, H - 0.8, H, 0.6, T);
  archOn(out, Face::mz, Z, 0, y, 3.2, 5.6, hex("#2b2622"), 0.1);
  rectOn(out, Face::mz, Z, -2.2, 2.2, y, y + 0.06, T, 0.1);
  pedimentOn(out, Face::mz, Z, -2.8, 2.8, y + 6.3, 1.5, 0.4, T);
  for (double x : {-8.7, 8.7}) { archOn(out, Face::mz, Z, x, y + 2.2, 2, 4.2, p.glass); rectOn(out, Face::mz, Z, x - 1.3, x + 1.3, y + 7.4, y + 7.55, T, 0.06); }
  const double Z2 = Z + 1.5, H2 = H + 7.4;
  batch2_tag::block(out, -NW, NW, Z2, Z2 + 3, H, H2, S, tag);
  for (double x : {-6.3, -3.0, 3.0, 6.3}) slabOn(out, Face::mz, Z2, x - 0.4, x + 0.4, H + 0.3, H2 - 0.7, 0.3, T);
  slabOn(out, Face::mz, Z2, -NW - 0.2, NW + 0.2, H2 - 0.7, H2, 0.5, T);
  archOn(out, Face::mz, Z2, 0, H + 1.6, 2.6, 4.2, p.glass);
  pedimentOn(out, Face::mz, Z2, -NW - 0.4, NW + 0.4, H2, 2.5, 0.6, T);
  // fronts.ts:85 — volutes, each a stepped wedge
  for (double s : {-1.0, 1.0}) for (int k = 0; k < 5; k++) {
    const double a = s * (NW + (k * 4.8) / 5), b = s * (NW + ((k + 1) * 4.8) / 5), h = H + 5 * std::pow(1 - (double)k / 5, 1.6);
    batch2_tag::block(out, jsMin(a, b), jsMax(a, b), Z2 + 0.2, Z2 + 1, H, h, T, tag);
  }
  // fronts.ts:90 — the dome at the crossing
  const double cz = HZ * 0.3, RD = 6.3, yd = Y2 + 1.2;
  batch2_tag::block(out, -NW - 1, NW + 1, cz - NW - 1, cz + NW + 1, Y2, yd, S, tag);
  prism(out, 0, cz, yd, yd + 6, RD + 0.4, 16, S, tag);
  for (int k = 0; k < 8; k++) {
    const double a = (((double)k + 0.5) / 8) * M_PI * 2, x = jsCos(a) * (RD + 0.45), z = cz + jsSin(a) * (RD + 0.45);
    batch2_tag::block(out, x - 0.45, x + 0.45, z - 0.45, z + 0.45, yd + 1.2, yd + 4.2, p.glass);
  }
  prism(out, 0, cz, yd + 6, yd + 6.5, RD + 0.8, 16, T, tag);
  const Rgb ribs = hex("#474e52");
  dome(out, 0, cz, yd + 6.5, RD, 7.5, hex("#5a6266"), 12, &ribs);
  prism(out, 0, cz, yd + 13.8, yd + 16.2, 1.25, 10, S, tag);
  prism(out, 0, cz, yd + 16.2, yd + 18.2, 1.35, 10, hex("#5a6266"), surfaceTag("metal"), 0.12);
  prism(out, 0, cz, yd + 18.2, yd + 19.5, 0.1, 5, p.gold, surfaceTag("metal"), 0.03);
}

}  // namespace geo
