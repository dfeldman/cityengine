// paris/audit/champs-pavilions.ts — the Champs-Élysées pavilions (pavillonGabriel, theatreConcorde, pavillonLedoyen,
// pavillonLaurent, pavillonLenotre), line by line. `// champs-pavilions.ts:N` tags on every block. Uses models.hpp (box, prism, surfaceTag),
// kit.hpp (dome, hex, roof, shade), parts.hpp (boxAlong, edgeAt), mesh_builder.hpp (capPolygonWithHoles), paris_palaces_showfront.hpp
// (lettersOn), js_trig.hpp / js_atrig.hpp / jsnum.hpp for Math.*. File-local names live in geo::champs_pavilions_ts; exports in
// geo::audit_champs_pavilions. The TS `?.`/`??` operators become std::function/optional tests.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <vector>
#include "fit.hpp"
#include "js_atrig.hpp"
#include "js_trig.hpp"
#include "jsnum.hpp"
#include "kit.hpp"
#include "mesh_builder.hpp"
#include "models.hpp"
#include "parts.hpp"
#include "paris_palaces_showfront.hpp"

namespace geo {

namespace champs_pavilions_ts {  // champs-pavilions.ts's file-local names

// champs-pavilions.ts:31 the surfaces and colours
inline const double STUCCO = surfaceTag("stucco"), METAL = surfaceTag("metal"), GLASSY = surfaceTag("glass");
inline const Rgb GLASS{0.2, 0.24, 0.27}, DARK{0.14, 0.14, 0.15}, ZINC{0.4, 0.43, 0.45}, SLATE = hex("#555c62");
inline const Rgb IRON{0.16, 0.2, 0.18}, GOLD_LETTER{0.62, 0.48, 0.2};

// champs-pavilions.ts:34 Spec: the ground storey on the outline, the upper core, the roof and the rails
struct Spec {
  Rgb wall;
  Rgb trim;
  // the ground storey on the outline: its height, window bay/width/height, and which edges are glass veranda
  double G;
  double bay;
  double win;
  double winH;
  bool arched;
  std::function<bool(P2, P2)> glassEdge;
  // the upper core: x0..x1 × z0..z1 (metres in the fitted frame), its eaves, window bay and the first-floor windows
  std::array<double, 4> core;
  double E;
  double cbay;
  double cwin;
  double cwinH;
  bool carched;
  // pilasters between the core's bays
  bool pilasters;
  bool hip;  // roof: 'hip' (true) or 'flat' (false)
  double roofH;
  // a balustrade on the core's roof line, and a parapet on the ground storey's terraces
  bool balustrade;
  bool terraceRail;
};

/* ------------------------------------------------------------------------------------------------ the helpers */

// champs-pavilions.ts:54 area / ccw: the signed area of a ring, and the ring anticlockwise
inline double area(const Ring& r) {
  double s = 0;
  for (size_t i = 0; i < r.size(); i++) {
    const P2 p = r[i], q = r[(i + 1) % r.size()];
    s += p.x * q.z - q.x * p.z;
  }
  return s / 2;
}
inline Ring ccw(const Ring& r) {
  if (area(r) > 0) return r;
  Ring rev(r.rbegin(), r.rend());
  return rev;
}

// champs-pavilions.ts:59 blk: an axis-aligned block between two x and two z values, from y0 to y1
inline void blk(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& c, double tag = STUCCO) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, c, tag);
}

// champs-pavilions.ts:63 panel: a flat panel on an edge: u0..u1 along it, y0..y1, d proud
inline void panel(MeshBuilder& out, const EdgeAt& e, double u0, double u1, double y0, double y1, double d, const Rgb& c, double tag = 0) {
  auto P = [&](double u, double y) -> V3 { return V3{e.a.x + e.tx * u + e.nx * d, y, e.a.z + e.tz * u + e.nz * d}; };
  out.quad({P(u0, y0), P(u1, y0), P(u1, y1), P(u0, y1)}, V3{e.nx, 0, e.nz}, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, c, tag);
}

// champs-pavilions.ts:68 head: a round head over a window on an edge: a half disc of `w` at `y`
inline void head(MeshBuilder& out, const EdgeAt& e, double u, double y, double w, double d, const Rgb& c) {
  const double r = w / 2;
  const int n = 6;
  for (int k = 0; k < n; k++) {
    const double a0 = (double(k) / n) * M_PI, a1 = (double(k + 1) / n) * M_PI;
    auto P = [&](double uu, double yy) -> V3 { return V3{e.a.x + e.tx * uu + e.nx * d, yy, e.a.z + e.tz * uu + e.nz * d}; };
    out.quad({P(u, y), P(u + jsCos(a0) * r, y + jsSin(a0) * r), P(u + jsCos(a1) * r, y + jsSin(a1) * r), P(u, y)}, V3{e.nx, 0, e.nz},
             {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, c, 0);
  }
}

// champs-pavilions.ts:79 StoreyOpts
struct StoreyOpts {
  std::optional<double> winY;
  std::optional<double> capY;
};

// champs-pavilions.ts:81 ringStorey: walls round a ring y0..y1, with windows (or veranda glass) on each edge, and its roof cap
inline void ringStorey(MeshBuilder& out, const Ring& ring, double y0, double y1, const Spec& s, const StoreyOpts& o = StoreyOpts{}) {
  const Ring r = ccw(ring);
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    const bool glass = s.glassEdge ? s.glassEdge(e.mid, P2{e.nx, e.nz}) : false;
    if (glass) {
      // the veranda: glass from a low plinth to a fascia, iron mullions every 1.5 m
      panel(out, e, 0, e.L, y0, y1, 0, s.trim, STUCCO);
      panel(out, e, 0, e.L, y0 + 0.45, y1 - 0.55, 0.04, GLASS, GLASSY);
      const double n = jsMax(1, jsRound(e.L / 1.5));
      for (int k = 0; k <= n; k++)
        boxAlong(out, e.a.x + e.tx * (e.L * k) / n + e.nx * 0.06, (y0 + y1) / 2, e.a.z + e.tz * (e.L * k) / n + e.nz * 0.06, 0.05,
                 (y1 - y0) / 2 - 0.3, 0.05, e.heading, IRON, METAL);
      boxAlong(out, e.mid.x + e.nx * 0.1, y0 + (y1 - y0) * 0.62, e.mid.z + e.nz * 0.1, e.L / 2, 0.04, 0.06, e.heading, IRON, METAL);
      continue;
    }
    panel(out, e, 0, e.L, y0, y1, 0, s.wall, STUCCO);
    if (e.L < 2.4) continue;
    const double nb = jsMax(1, jsRound((e.L - 0.8) / s.bay)), step = (e.L - 0.8) / nb;
    const double sill = y0 + o.winY.value_or(0.5);
    for (int j = 0; j < nb; j++) {
      const double u = 0.4 + step * (j + 0.5), w = jsMin(s.win, step - 0.5);
      if (w < 0.6) continue;
      const double top = jsMin(sill + s.winH, y1 - 0.6 - (s.arched ? w / 2 : 0));
      panel(out, e, u - w / 2 - 0.16, u + w / 2 + 0.16, sill - 0.12, top + 0.14, 0.04, s.trim, STUCCO);
      panel(out, e, u - w / 2, u + w / 2, sill, top, 0.07, GLASS, GLASSY);
      if (s.arched) {
        head(out, e, u, top, w + 0.32, 0.04, s.trim);
        head(out, e, u, top, w, 0.07, GLASS);
      }
    }
  }
  // the fascia and the terrace or roof over it
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    boxAlong(out, e.mid.x + e.nx * 0.12, y1 - 0.22, e.mid.z + e.nz * 0.12, e.L / 2 + 0.12, 0.22, 0.2, e.heading, s.trim, STUCCO);
  }
  capPolygonWithHoles(out, {r}, o.capY.value_or(y1), ZINC, METAL);
}

// champs-pavilions.ts:99 ringRail: a solid parapet with a coping round a ring at y (the terraces' rail, read from a distance)
inline void ringRail(MeshBuilder& out, const Ring& ring, double y, double h, const Rgb& c) {
  const Ring r = ccw(ring);
  for (size_t i = 0; i < r.size(); i++) {
    const EdgeAt e = edgeAt(r, (int)i);
    boxAlong(out, e.mid.x - e.nx * 0.1, y + h / 2, e.mid.z - e.nz * 0.1, e.L / 2, h / 2, 0.1, e.heading, c, STUCCO);
    boxAlong(out, e.mid.x - e.nx * 0.1, y + h + 0.06, e.mid.z - e.nz * 0.1, e.L / 2 + 0.1, 0.06, 0.18, e.heading, shade(c, 1.04), STUCCO);
  }
}

// champs-pavilions.ts:110 rectRing
inline Ring rectRing(double x0, double x1, double z0, double z1) {
  return Ring{P2{x0, z0}, P2{x1, z0}, P2{x1, z1}, P2{x0, z1}};
}

// champs-pavilions.ts:112 core: the upper core: a rectangle from the ground to its eaves, the first floor's windows over the ground
// storey, pilasters, cornice, roof
inline void core(MeshBuilder& out, const Spec& s) {
  const double x0 = s.core[0], x1 = s.core[1], z0 = s.core[2], z1 = s.core[3];
  const Ring r = rectRing(x0, x1, z0, z1);
  blk(out, x0, x1, z0, z1, 0, s.E, s.wall);
  for (int i = 0; i < 4; i++) {
    const EdgeAt e = edgeAt(ccw(r), i);
    const double nb = jsMax(1, jsRound((e.L - 1) / s.cbay)), step = (e.L - 1) / nb;
    // the first floor's windows over the ground storey's string course
    panel(out, e, -0.15, e.L + 0.15, s.G - 0.2, s.G + 0.15, 0.12, s.trim, STUCCO);
    for (int j = 0; j < nb; j++) {
      const double u = 0.5 + step * (j + 0.5), w = jsMin(s.cwin, step - 0.6), sill = s.G + 0.75;
      const double top = jsMin(sill + s.cwinH, s.E - 1.2 - (s.carched ? w / 2 : 0));
      panel(out, e, u - w / 2 - 0.18, u + w / 2 + 0.18, sill - 0.14, top + 0.16, 0.05, s.trim, STUCCO);
      panel(out, e, u - w / 2, u + w / 2, sill, top, 0.08, GLASS, GLASSY);
      if (s.carched) {
        head(out, e, u, top, w + 0.36, 0.05, s.trim);
        head(out, e, u, top, w, 0.08, GLASS);
      }
      // the ground floor's openings in the core's own walls (where no ring storey stands before them)
      const double gw = jsMin(s.win, step - 0.6), gt = s.G - 0.7 - (s.arched ? gw / 2 : 0);
      panel(out, e, u - gw / 2, u + gw / 2, 0.4, gt, 0.06, GLASS, GLASSY);
      if (s.arched) head(out, e, u, gt, gw, 0.06, GLASS);
      if (s.pilasters && j > 0)
        panel(out, e, 0.5 + step * j - 0.28, 0.5 + step * j + 0.28, s.G + 0.15, s.E - 0.8, 0.14, s.trim, STUCCO);
    }
    if (s.pilasters) {
      for (const double u : {0.3, e.L - 0.3}) panel(out, e, u - 0.3, u + 0.3, 0.2, s.E - 0.8, 0.16, s.trim, STUCCO);
    }
  }
  // the cornice
  blk(out, x0 - 0.45, x1 + 0.45, z0 - 0.45, z1 + 0.45, s.E - 0.7, s.E, s.trim);
  if (s.hip) {
    const double h = s.roofH, w = x1 - x0 + 0.6, d = z1 - z0 + 0.6, i = jsMin(w, d) / 2;
    roof(out, x0 - 0.3, x1 + 0.3, z0 - 0.3, z1 + 0.3, s.E, h, w >= d ? i : i - 0.001, w >= d ? i - 0.001 : i, SLATE);
  } else {
    blk(out, x0 + 0.1, x1 - 0.1, z0 + 0.1, z1 - 0.1, s.E, s.E + 0.05, ZINC, METAL);
  }
  if (s.balustrade) {
    for (int i = 0; i < 4; i++) {
      const EdgeAt e = edgeAt(ccw(r), i);
      auto P = [&](double u, double y, double hy, double d, double hx) {
        boxAlong(out, e.a.x + e.tx * u - e.nx * 0.2, y, e.a.z + e.tz * u - e.nz * 0.2, hx, hy, d, e.heading, s.trim, STUCCO);
      };
      P(e.L / 2, s.E + 0.1, 0.1, 0.25, e.L / 2);
      P(e.L / 2, s.E + 0.95, 0.08, 0.26, e.L / 2);
      const double n = jsRound(e.L / 0.6);
      for (int k = 1; k < n; k++) P((e.L * k) / n, s.E + 0.52, 0.34, k % 6 == 0 ? 0.24 : 0.07, k % 6 == 0 ? 0.24 : 0.07);
    }
  }
}

// champs-pavilions.ts:156 pavilion
inline void pavilion(MeshBuilder& out, const Fit& fit, const Spec& s) {
  const Ring ring = fit.ring && fit.ring->size() >= 3 ? *fit.ring : rectRing(-fit.hx, fit.hx, -fit.hz, fit.hz);
  ringStorey(out, ring, 0, s.G, s);
  if (s.terraceRail) ringRail(out, ring, s.G, 0.9, s.trim);
  core(out, s);
}

// champs-pavilions.ts:164 pediment: a pediment over a face of the core: f = -1 the front (-z), +1 the back; t0..t1 along x, from y, h high
inline void pediment(MeshBuilder& out, double z, int f, double t0, double t1, double y, double h, const Rgb& c, const Rgb& tym) {
  const double zz = z + f * 0.5, m = (t0 + t1) / 2;
  const V3 nf{0, 0, double(f)};
  out.quad({V3{t0, y, zz}, V3{t1, y, zz}, V3{m, y + h, zz}, V3{m, y + h, zz}}, nf, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, c, STUCCO);
  out.quad({V3{t0 + 0.6, y + 0.3, zz + f * 0.02}, V3{t1 - 0.6, y + 0.3, zz + f * 0.02}, V3{m, y + h - 0.35, zz + f * 0.02},
            V3{m, y + h - 0.35, zz + f * 0.02}},
           nf, {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, tym, STUCCO);
  // the raking cornices and the slope behind back to the roof
  const double L = jsHypot({(t1 - t0) / 2, h}), a = jsAtan2(h, (t1 - t0) / 2);
  for (int sgn : {-1, 1}) {
    const double cx = m + (sgn * (t1 - t0)) / 4, cy = y + h / 2;
    MeshBuilder q;
    box(q, 0, 0, 0, L / 2 + 0.2, 0.16, 0.35, c, STUCCO);
    const double ang = sgn < 0 ? a : -a;
    for (size_t i = 0; i < q.positions.size(); i += 3) {
      const double X = q.positions[i], Y = q.positions[i + 1];
      q.positions[i] = cx + X * jsCos(ang) - Y * jsSin(ang);
      q.positions[i + 1] = cy + X * jsSin(ang) + Y * jsCos(ang);
      q.positions[i + 2] += zz - f * 0.3;
    }
    const uint32_t base = (uint32_t)out.vertexCount();
    out.positions.insert(out.positions.end(), q.positions.begin(), q.positions.end());
    out.normals.insert(out.normals.end(), q.normals.begin(), q.normals.end());
    out.uvs.insert(out.uvs.end(), q.uvs.begin(), q.uvs.end());
    out.colors.insert(out.colors.end(), q.colors.begin(), q.colors.end());
    for (uint32_t k : q.indices) out.indices.push_back(base + k);
  }
  out.quad({V3{t0, y, zz}, V3{m, y + h, zz}, V3{m, y + h, z - f * 3}, V3{t0, y, z - f * 3}}, V3{-0.5, 0.8, 0},
           {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, SLATE, 0);
  out.quad({V3{t1, y, zz}, V3{m, y + h, zz}, V3{m, y + h, z - f * 3}, V3{t1, y, z - f * 3}}, V3{0.5, 0.8, 0},
           {V2{0, 0}, V2{1, 0}, V2{1, 1}, V2{0, 1}}, SLATE, 0);
}

// champs-pavilions.ts:192 column: a round column from y0 to y1 with a base and a capital
inline void column(MeshBuilder& out, double x, double z, double y0, double y1, double r, const Rgb& c) {
  prism(out, x, z, y0 + 0.3, y1 - 0.3, r, 10, c, STUCCO);
  blk(out, x - r - 0.12, x + r + 0.12, z - r - 0.12, z + r + 0.12, y0, y0 + 0.3, c);
  blk(out, x - r - 0.15, x + r + 0.15, z - r - 0.15, z + r + 0.15, y1 - 0.3, y1, c);
}

// champs-pavilions.ts:199 urn: an urn on a parapet
inline void urn(MeshBuilder& out, double x, double z, double y, const Rgb& c) {
  prism(out, x, z, y, y + 0.25, 0.22, 8, c, STUCCO);
  prism(out, x, z, y + 0.25, y + 0.7, 0.3, 8, c, STUCCO, 0.16);
  prism(out, x, z, y + 0.7, y + 0.95, 0.12, 6, c, STUCCO, 0.02);
}

// champs-pavilions.ts:206 LetterOpts shorthand for the names drawn on the faces (h, c, th, d)
inline palaces::LetterOpts letters(double h, const Rgb& c, double th, double d) {
  return palaces::LetterOpts{h, c, std::nullopt, th, std::nullopt, std::nullopt, d, false};
}

}  // namespace champs_pavilions_ts

namespace audit_champs_pavilions {
// the file-local names the builders below use, brought in by declaration (no using-directive)
using champs_pavilions_ts::Spec;
using champs_pavilions_ts::pavilion;
using champs_pavilions_ts::pediment;

using champs_pavilions_ts::urn;
using champs_pavilions_ts::blk;
using champs_pavilions_ts::letters;
using champs_pavilions_ts::STUCCO;
using champs_pavilions_ts::METAL;
using champs_pavilions_ts::GLASSY;
using champs_pavilions_ts::GLASS;
using champs_pavilions_ts::DARK;
using champs_pavilions_ts::ZINC;
using champs_pavilions_ts::SLATE;
using champs_pavilions_ts::IRON;
using champs_pavilions_ts::GOLD_LETTER;

// champs-pavilions.ts:211 PAVILLON GABRIEL (Hittorff 1841, rebuilt; now a television and events venue): white, two storeys 8.8 m (lidar 8–9), the centre 10.8 m with its pediment over a four-column porch, the west half of the front a glass veranda (IGN ortho: blue glass roof), annexes behind lower.
struct GabrielK {
  double G, E, CE, CW, glassFrom, glassTo;
  Rgb wall, trim;
};
inline const GabrielK GABRIEL{4.6, 8.8, 10.8, 8, -30, -9, hex("#ebe7dc"), hex("#f4f1e8")};
inline void pavillonGabriel(MeshBuilder& out, const Fit& fit) {
  const GabrielK g = GABRIEL;
  const double z0 = -fit.hz + 0.4;
  Spec s{g.wall, g.trim, g.G, 3.2, 1.7, 3.0, true,
         [g](P2 m, P2 n) { return n.z < -0.8 && m.x > g.glassFrom && m.x < g.glassTo; },
         {-fit.hx + 1.4, fit.hx - 1.4, z0 + 2.4, jsMin(z0 + 13.5, fit.hz - 1)}, g.E, 3.2, 1.4, 2.3, false,
         true, false, 2.6, true, true};
  pavilion(out, fit, s);
  // the centre: a taller block with the pediment, the porch's four columns before it
  const double cz0 = s.core[2], cz1 = s.core[3];
  blk(out, -g.CW, g.CW, cz0 - 0.3, cz1 - 2, g.E, g.CE, g.wall);
  blk(out, -g.CW - 0.4, g.CW + 0.4, cz0 - 0.7, cz1 - 1.6, g.CE - 0.6, g.CE, g.trim);
  pediment(out, cz0 - 0.3, -1, -g.CW + 0.5, g.CW - 0.5, g.CE, 2.2, g.trim, shade(g.wall, 0.96));
  for (const double x : {-5.2, -1.75, 1.75, 5.2}) champs_pavilions_ts::column(out, x, z0 - 0.6, 0, g.G + 0.1, 0.32, g.trim);
  blk(out, -6.4, 6.4, z0 - 1.4, cz0, g.G, g.G + 0.6, g.trim);
  palaces::lettersOn(out, Face::mz, z0 - 1.42, 0, g.G + 0.12, "PAVILLON GABRIEL", letters(0.36, GOLD_LETTER, 0.06, 0.03));
}

// champs-pavilions.ts:238 THÉÂTRE DE LA CONCORDE (ex Théâtre des Ambassadeurs, rebuilt 1931; Espace Pierre Cardin 1970–2016; reopened 2024): cream, the Avenue Gabriel front (+z) a portico of square piers with glass between, the upper storey over; the garden front (−z) lower (lidar 6–7 m) before the 10 m hall; flat roofs.
struct ConcordeK {
  double G, E, back, pier;
  int piers;
  Rgb wall, trim;
};
inline const ConcordeK CONCORDE{6.4, 10, 8.5, 0.45, 12, hex("#e4dcc4"), hex("#efe9d8")};
inline void theatreConcorde(MeshBuilder& out, const Fit& fit) {
  const ConcordeK c = CONCORDE;
  const double hx = fit.hx, hz = fit.hz;
  Spec s{c.wall, c.trim, c.G, 3.6, 2.2, 4.2, false,
         [hx](P2 m, P2 n) { return n.z > 0.8 && std::fabs(m.x) < hx - 4; },
         {-hx + 0.6, hx - 0.6, -hz + c.back, hz - 1.6}, c.E, 3.4, 1.5, 1.8, false,
         false, false, 2.6, false, true};
  pavilion(out, fit, s);
  // the portico of square piers before the glass, its entablature, the name over the door
  const double z = hz + 0.15, x0 = -hx + 4, x1 = hx - 4;
  for (int i = 0; i <= c.piers; i++) {
    const double x = x0 + ((x1 - x0) * i) / c.piers;
    blk(out, x - c.pier, x + c.pier, z, z + 2 * c.pier, 0, c.G - 0.8, c.trim);
  }
  blk(out, x0 - 0.8, x1 + 0.8, z - 0.1, z + 2 * c.pier + 0.2, c.G - 0.8, c.G, c.trim);
  // the upper storey's parapet over the hall
  blk(out, -hx + 0.6, hx - 0.6, hz - 1.9, hz - 1.6, c.E, c.E + 0.7, c.trim);
  palaces::lettersOn(out, Face::pz, z + 2 * c.pier + 0.22, 0, c.G - 0.66, "THEATRE DE LA CONCORDE", letters(0.48, DARK, 0.07, 0.03));
  // the entrance canopy
  blk(out, -3.5, 3.5, z + 1, z + 3.2, 3.4, 3.6, IRON, METAL);
}

// champs-pavilions.ts:267 PAVILLON LEDOYEN (Hittorff 1848; three-star restaurant): pale yellow with white trim, the two-storey core (lidar 10 m) with pilasters and tall windows, a low slate roof behind its balustrade, in a U of one-storey verandas (4 m) glazed to the avenue. Front −z is the avenue (front 26).
struct LedoyenK {
  double G, E;
  std::array<double, 4> core;
  Rgb wall, trim;
};
inline const LedoyenK LEDOYEN{4.3, 10.2, {-6, 12, -10, 8}, hex("#e3cf93"), hex("#f2ecdc")};
inline void pavillonLedoyen(MeshBuilder& out, const Fit& fit) {
  const LedoyenK l = LEDOYEN;
  Spec s{l.wall, l.trim, l.G, 2.8, 1.7, 2.6, true,
         [](P2 m, P2 n) { return n.z < -0.8 || (n.x < -0.8 && m.x < -8); },
         l.core, l.E, 2.9, 1.5, 3.0, false,
         true, true, 2.2, true, true};
  pavilion(out, fit, s);
  // the canopy of glass and iron over the door, on the front
  const double x0 = l.core[0], x1 = l.core[1], z0 = l.core[2], m = (x0 + x1) / 2;
  blk(out, m - 3, m + 3, z0 - 2.2, z0, l.G - 0.6, l.G - 0.45, IRON, METAL);
}

// champs-pavilions.ts:286 RESTAURANT LAURENT (Hittorff 1842): pale yellow, a two-storey core (lidar 9–11 m) with a pediment each side under a low hip roof, LAURENT in the frieze to the Avenue Gabriel (+z), the round ends glazed verandas (4 m).
struct LaurentK {
  double G, E, coreX;
  Rgb wall, trim;
};
inline const LaurentK LAURENT{4.3, 9.6, 11, hex("#e7d6a3"), hex("#f4efe0")};
inline void pavillonLaurent(MeshBuilder& out, const Fit& fit) {
  const LaurentK l = LAURENT;
  const double hz = fit.hz;
  Spec s{l.wall, l.trim, l.G, 2.6, 1.4, 2.7, false,
         [l](P2 m, P2) { return std::fabs(m.x) > l.coreX + 1; },
         {-l.coreX, l.coreX, -hz + 1.8, hz - 1.8}, l.E, 2.7, 1.2, 2.4, false,
         true, true, 2.4, false, true};
  pavilion(out, fit, s);
  for (const int f : {-1, 1}) pediment(out, f * (hz - 1.8), f, -4.2, 4.2, l.E, 1.9, l.trim, shade(l.wall, 0.97));
  palaces::lettersOn(out, Face::pz, hz - 1.8 + 0.14, 0, l.G + 0.0, "LAURENT", letters(0.42, GOLD_LETTER, 0.07, 0.03));
}

// champs-pavilions.ts:312 PAVILLON ÉLYSÉE (LENÔTRE) (1898, for the 1900 Exposition): cream Belle Époque stone, arched first-floor windows, the core to 11 m (lidar), a glass veranda round the round west end and along the front (4 m), urns on the parapet, a little domed turret at the front's east corner.
struct LenotreK {
  double G, E;
  std::array<double, 2> coreX;
  struct Turret {
    double x, z, r, h, dome;
  } turret;
  Rgb wall, trim;
};
inline const LenotreK LENOTRE{4.4, 11, {-8, 10.5}, {10.4, -7.6, 1.9, 13.4, 2.4}, hex("#ddd2b8"), hex("#ece5d2")};
inline void pavillonLenotre(MeshBuilder& out, const Fit& fit) {
  const LenotreK l = LENOTRE;
  const double hz = fit.hz;
  Spec s{l.wall, l.trim, l.G, 3.0, 1.6, 2.6, true,
         [l](P2 m, P2 n) { return m.x < l.coreX[0] - 0.5 || n.z < -0.8; },
         {l.coreX[0], l.coreX[1], -hz + 2.2, hz - 1.2}, l.E, 2.9, 1.6, 2.8, true,
         true, false, 2.6, true, false};
  pavilion(out, fit, s);
  const double x0 = s.core[0], x1 = s.core[1], z0 = s.core[2], z1 = s.core[3];
  const std::array<std::array<double, 2>, 6> spots{{{x0, z0}, {x1, z0}, {x0, z1}, {x1, z1}, {(x0 + x1) / 2, z0}, {(x0 + x1) / 2, z1}}};
  for (const auto& p : spots) urn(out, p[0], p[1], l.E + 1.05, l.trim);
  // the green awnings over the veranda's front
  blk(out, x0 - 4, x1 - 2, -hz - 0.9, -hz + 0.2, l.G - 1.0, l.G - 0.85, hex("#2f5a3c"), 0);
  // the turret
  const LenotreK::Turret t = l.turret;
  prism(out, t.x, t.z, 0, t.h, t.r, 12, l.wall, STUCCO);
  prism(out, t.x, t.z, t.h - 0.6, t.h, t.r + 0.25, 12, l.trim, STUCCO);
  dome(out, t.x, t.z, t.h, t.r, t.dome, ZINC, 12);
  prism(out, t.x, t.z, t.h + t.dome - 0.1, t.h + t.dome + 1.1, 0.35, 8, ZINC, METAL, 0.05);
  for (int k = 0; k < 4; k++) {
    const double a = (double(k) / 4) * M_PI * 2 + M_PI / 4;
    blk(out, t.x + jsSin(a) * (t.r + 0.02) - 0.35, t.x + jsSin(a) * (t.r + 0.02) + 0.35, t.z + jsCos(a) * (t.r + 0.02) - 0.35,
        t.z + jsCos(a) * (t.r + 0.02) + 0.35, l.G + 1, l.E - 1.5, GLASS, GLASSY);
  }
}

}  // namespace audit_champs_pavilions

}  // namespace geo
