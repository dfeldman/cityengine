// landmarks/kit.ts — the landmark kit, complete: hex, shade, block, roof, windows, pane, archedPane, pointedPane, column,
// pediment, dome, pinnacle, turret, rotated, fourSides, beam, placed, courtFacade, courtWalls. Line-by-line; `// kit.ts:N`.
// (re-exports box/disc/prism from models.hpp and classicalColumn/lathe/tierFor from column.hpp, as kit.ts does)
#pragma once
#include <cmath>
#include <functional>
#include <string>
#include "column.hpp"
#include "fit.hpp"

namespace geo {

enum class Face { mz, pz, mx, px };  // '-z' | '+z' | '-x' | '+x'
enum class CourtWall { far, near, side };

// kit.ts:22 hex('#rrggbb') — parseInt(slice, 16) / 255
inline Rgb hex(const std::string& h) {
  std::string s;
  for (char ch : h) if (ch != '#') s += ch;  // replace('#','') removes the first '#'; same for a well-formed colour
  // kit.ts hex: parseInt(slice, 16) / 255 per channel, so a short colour ('#444') gives NaN for the missing channel, as in JS
  auto parse = [](const std::string& t) {
    double v = 0; bool any = false;
    for (char c : t) {
      int d;
      if (c >= '0' && c <= '9') d = c - '0'; else if (c >= 'a' && c <= 'f') d = c - 'a' + 10; else if (c >= 'A' && c <= 'F') d = c - 'A' + 10; else break;
      v = v * 16 + d; any = true;
    }
    return any ? v : NAN;
  };
  auto byte = [&](size_t at) { return parse(at < s.size() ? s.substr(at, 2) : std::string()) / 255; };
  return {byte(0), byte(2), byte(4)};
}
// kit.ts:27
inline Rgb shade(const Rgb& c, double f) { return {c[0] * f, c[1] * f, c[2] * f}; }

// kit.ts:30 — A solid block from its footprint box and its heights.
inline void block(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double y1, const Rgb& colour) {
  box(out, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2, colour, FIXED);
}

// kit.ts:46 — A roof over a rectangle rising h to a top rectangle inset by (ix, iz).
inline void roof(MeshBuilder& out, double x0, double x1, double z0, double z1, double y0, double h, double ix, double iz, const Rgb& colour) {
  const double y1 = y0 + h;
  const double tx0 = x0 + ix, tx1 = x1 - ix, tz0 = z0 + iz, tz1 = z1 - iz;
  struct F { std::array<V3, 4> p; V3 n; };
  const F faces[4] = {
    {{{{x0, y0, z0}, {x1, y0, z0}, {tx1, y1, tz0}, {tx0, y1, tz0}}}, {0, ix == 0 ? 0 : 0.7, -1}},
    {{{{x1, y0, z1}, {x0, y0, z1}, {tx0, y1, tz1}, {tx1, y1, tz1}}}, {0, 0.7, 1}},
    {{{{x0, y0, z1}, {x0, y0, z0}, {tx0, y1, tz0}, {tx0, y1, tz1}}}, {-1, 0.7, 0}},
    {{{{x1, y0, z0}, {x1, y0, z1}, {tx1, y1, tz1}, {tx1, y1, tz0}}}, {1, 0.7, 0}},
  };
  for (const F& f : faces) out.quad(f.p, f.n, UVQ, colour, FIXED);
  if (tx1 - tx0 > 0.01 && tz1 - tz0 > 0.01) {
    // (the TS builds the four corners and .reverse()s them)
    out.quad({{{tx0, y1, tz1}, {tx1, y1, tz1}, {tx1, y1, tz0}, {tx0, y1, tz0}}}, {0, 1, 0}, UVQ, colour, FIXED);
  }
}

// kit.ts:97 — One flat rectangle on a face, `proud` off it.
inline void pane(MeshBuilder& out, Face face, double plane, double t, double y0, double w, double h, const Rgb& colour, double proud = 0.05) {
  const double y1 = y0 + h;
  const double a = t - w / 2;
  const double b = t + w / 2;
  std::array<V3, 4> q;
  V3 n;
  switch (face) {
    case Face::mz: q = {{{b, y0, plane - proud}, {a, y0, plane - proud}, {a, y1, plane - proud}, {b, y1, plane - proud}}}; n = {0, 0, -1}; break;
    case Face::pz: q = {{{a, y0, plane + proud}, {b, y0, plane + proud}, {b, y1, plane + proud}, {a, y1, plane + proud}}}; n = {0, 0, 1}; break;
    case Face::mx: q = {{{plane - proud, y0, a}, {plane - proud, y0, b}, {plane - proud, y1, b}, {plane - proud, y1, a}}}; n = {-1, 0, 0}; break;
    default: q = {{{plane + proud, y0, b}, {plane + proud, y0, a}, {plane + proud, y1, a}, {plane + proud, y1, b}}}; n = {1, 0, 0};
  }
  out.quad(q, n, UVQ, colour, FIXED);
}

// kit.ts:79 — A row of windows on a face of a block, one per bay (frame: optional sill).
inline void windows(MeshBuilder& out, Face face, double plane, double t0, double t1, double y0, double w, double h, double bay,
                    const Rgb& colour, const Rgb* frame = nullptr) {
  const double n = std::max(1.0, std::floor((t1 - t0) / bay));
  const double step = (t1 - t0) / n;
  for (int i = 0; i < n; i++) {
    const double t = t0 + step * (i + 0.5);
    pane(out, face, plane, t, y0, w, h, colour);
    if (frame) pane(out, face, plane, t, y0 - 0.12, w + 0.3, 0.12, *frame, 0.07);
  }
}

// kit.ts:116 — A round-headed opening: a rectangle with a half-disc on top, on a −z face.
inline void archedPane(MeshBuilder& out, double plane, double t, double y0, double w, double h, const Rgb& colour) {
  pane(out, Face::mz, plane, t, y0, w, h - w / 2, colour);
  const int n = 8;
  for (int i = 0; i < n; i++) {
    const double a0 = ((double)i / n) * M_PI;
    const double a1 = ((double)(i + 1) / n) * M_PI;
    const double cy = y0 + h - w / 2;
    // (the TS lists [centre, a0, a1, centre] and .reverse()s it)
    out.quad({{{t, cy, plane - 0.05}, {t + std::cos(a1) * w / 2, cy + std::sin(a1) * w / 2, plane - 0.05},
               {t + std::cos(a0) * w / 2, cy + std::sin(a0) * w / 2, plane - 0.05}, {t, cy, plane - 0.05}}}, {0, 0, -1}, UVQ, colour, FIXED);
  }
}

// kit.ts:133 — A pointed (Gothic) opening on a −z face: a rectangle under a triangle.
inline void pointedPane(MeshBuilder& out, double plane, double t, double y0, double w, double h, const Rgb& colour) {
  const double spring = h - w * 0.8;
  pane(out, Face::mz, plane, t, y0, w, spring, colour);
  out.quad({{{t + w / 2, y0 + spring, plane - 0.05}, {t - w / 2, y0 + spring, plane - 0.05}, {t, y0 + h, plane - 0.05}, {t, y0 + h, plane - 0.05}}},
           {0, 0, -1}, UVQ, colour, FIXED);
}

// kit.ts:147 — A column: the shared classical primitive (column.hpp).
inline void column(MeshBuilder& out, double x, double z, double y0, double y1, double r, const Rgb& colour, const ColumnOpts& opts = {}) {
  classicalColumn(out, x, z, y0, y1, r, colour, opts);
}

// kit.ts:153 — A triangular pediment standing on y0 across [x0,x1], its face at z (facing −z), `depth` deep.
inline void pediment(MeshBuilder& out, double x0, double x1, double z, double y0, double h, double depth, const Rgb& colour) {
  const double xm = (x0 + x1) / 2;
  out.quad({{{x1, y0, z}, {x0, y0, z}, {xm, y0 + h, z}, {xm, y0 + h, z}}}, {0, 0, -1}, UVQ, colour, FIXED);
  out.quad({{{x0, y0, z}, {x0, y0, z + depth}, {xm, y0 + h, z + depth}, {xm, y0 + h, z}}}, {-0.6, 0.8, 0}, UVQ, colour, FIXED);
  out.quad({{{xm, y0 + h, z}, {xm, y0 + h, z + depth}, {x1, y0, z + depth}, {x1, y0, z}}}, {0.6, 0.8, 0}, UVQ, colour, FIXED);
}

// kit.ts:162 — A dome: stacked rings from y0, radius r, height h, with ribs if asked.
inline void dome(MeshBuilder& out, double cx, double cz, double y0, double r, double h, const Rgb& colour, int sides = 16, const Rgb* ribs = nullptr) {
  const int rings = 6;
  for (int k = 0; k < rings; k++) {
    const double a0 = ((double)k / rings) * (M_PI / 2);
    const double a1 = ((double)(k + 1) / rings) * (M_PI / 2);
    prism(out, cx, cz, y0 + std::sin(a0) * h, y0 + std::sin(a1) * h, std::cos(a0) * r, sides, colour, FIXED,
          std::max(0.01, std::cos(a1) * r), k == rings - 1);
  }
  if (ribs) {
    for (int i = 0; i < 8; i++) {
      const double a = ((double)i / 8) * M_PI * 2;
      for (int k = 0; k < rings; k++) {
        const double p0 = ((double)k / rings) * (M_PI / 2);
        const double p1 = ((double)(k + 1) / rings) * (M_PI / 2);
        const double rr = r * 1.01;
        out.quad({{{cx + std::sin(a - 0.03) * std::cos(p0) * rr, y0 + std::sin(p0) * h, cz + std::cos(a - 0.03) * std::cos(p0) * rr},
                   {cx + std::sin(a + 0.03) * std::cos(p0) * rr, y0 + std::sin(p0) * h, cz + std::cos(a + 0.03) * std::cos(p0) * rr},
                   {cx + std::sin(a + 0.03) * std::cos(p1) * rr, y0 + std::sin(p1) * h, cz + std::cos(a + 0.03) * std::cos(p1) * rr},
                   {cx + std::sin(a - 0.03) * std::cos(p1) * rr, y0 + std::sin(p1) * h, cz + std::cos(a - 0.03) * std::cos(p1) * rr}}},
                 {std::sin(a), 0.5, std::cos(a)}, UVQ, *ribs, FIXED);
      }
    }
  }
}

// kit.ts:189 — A Gothic pinnacle: a slim square shaft and a tall pointed cap.
inline void pinnacle(MeshBuilder& out, double x, double z, double y0, double h, double w, const Rgb& colour) {
  box(out, x, y0 + h * 0.2, z, w / 2, h * 0.2, w / 2, colour, FIXED);
  prism(out, x, z, y0 + h * 0.4, y0 + h, w * 0.62, 4, colour, FIXED, 0.02);
}

// kit.ts:195 — A round turret carried out from a wall on a corbel.
inline void turret(MeshBuilder& out, double x, double z, double yCorbel, double yEaves, double r, double roofH, const Rgb& wall, const Rgb& slate) {
  prism(out, x, z, yCorbel - 1.4, yCorbel, 0.2, 12, wall, FIXED, r);
  prism(out, x, z, yCorbel, yEaves, r, 12, wall, FIXED);
  prism(out, x, z, yEaves, yEaves + roofH, r * 1.12, 12, slate, FIXED, 0.02);
}

// kit.ts:207 — Append `part` to `out` turned `angle` radians about y (Babylon's sense: +z goes to (sin a, cos a)).
inline void rotated(MeshBuilder& out, const MeshBuilder& part, double angle) {
  const double c = std::cos(angle), s = std::sin(angle);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < part.positions.size(); i += 3) {
    const double px = part.positions[i], pz = part.positions[i + 2];
    out.positions.insert(out.positions.end(), {px * c + pz * s, part.positions[i + 1], -px * s + pz * c});
    const double nx = part.normals[i], nz = part.normals[i + 2];
    out.normals.insert(out.normals.end(), {nx * c + nz * s, part.normals[i + 1], -nx * s + nz * c});
  }
  for (double v : part.uvs) out.uvs.push_back(v);
  for (double v : part.colors) out.colors.push_back(v);
  for (uint32_t idx : part.indices) out.indices.push_back(base + idx);
}

// kit.ts:228 — `part` copied onto all four faces of a building centred on the origin.
inline void fourSides(MeshBuilder& out, const MeshBuilder& part) {
  for (int k = 0; k < 4; k++) rotated(out, part, ((double)k * M_PI) / 2);
}

// kit.ts:238 — A square tube from a to b, r its half-thickness (rv the other: default r). Four sides and two ends.
inline void beam(MeshBuilder& out, const V3& a, const V3& b, double r, const Rgb& colour, double rv = NAN) {
  if (std::isnan(rv)) rv = r;
  const double d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
  const double len = jsHypot({d[0], d[1], d[2]});
  if (len < 1e-4) return;
  const double dn[3] = {d[0] / len, d[1] / len, d[2] / len};
  double u[3] = {dn[2], 0, -dn[0]};
  double ul = jsHypot({u[0], u[2]});
  if (ul < 1e-3) { u[0] = 1; u[1] = 0; u[2] = 0; ul = 1; }
  u[0] = u[0] / ul; u[1] = 0; u[2] = u[2] / ul;
  const double v[3] = {dn[1] * u[2] - dn[2] * u[1], dn[2] * u[0] - dn[0] * u[2], dn[0] * u[1] - dn[1] * u[0]};
  auto c = [&](const V3& p, double su, double sv) -> V3 {
    return {p[0] + u[0] * r * su + v[0] * rv * sv, p[1] + u[1] * r * su + v[1] * rv * sv, p[2] + u[2] * r * su + v[2] * rv * sv};
  };
  const double sides[4][4] = {{1, -1, 1, 1}, {1, 1, -1, 1}, {-1, 1, -1, -1}, {-1, -1, 1, -1}};
  for (const auto& s : sides) {
    const double su0 = s[0], sv0 = s[1], su1 = s[2], sv1 = s[3];
    const V3 n = {u[0] * (su0 + su1) / 2 + v[0] * (sv0 + sv1) / 2, u[1] * (su0 + su1) / 2 + v[1] * (sv0 + sv1) / 2,
                  u[2] * (su0 + su1) / 2 + v[2] * (sv0 + sv1) / 2};
    out.quad({{c(a, su0, sv0), c(b, su0, sv0), c(b, su1, sv1), c(a, su1, sv1)}}, n, UVQ, colour, FIXED);
  }
  for (int e = 0; e < 2; e++) {
    const V3& p = e == 0 ? a : b;
    const double s = e == 0 ? -1 : 1;
    out.quad({{c(p, -1, -1), c(p, 1, -1), c(p, 1, 1), c(p, -1, 1)}}, {dn[0] * s, dn[1] * s, dn[2] * s}, UVQ, colour, FIXED);
  }
}

// kit.ts:277 — `part` turned `angle` about y and moved to (tx, tz).
inline void placed(MeshBuilder& out, const MeshBuilder& part, double angle, double tx, double tz) {
  MeshBuilder moved;
  rotated(moved, part, angle);
  for (size_t i = 0; i < moved.positions.size(); i += 3) { moved.positions[i] += tx; moved.positions[i + 2] += tz; }
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (double v : moved.positions) out.positions.push_back(v);
  for (double v : moved.normals) out.normals.push_back(v);
  for (double v : moved.uvs) out.uvs.push_back(v);
  for (double v : moved.colors) out.colors.push_back(v);
  for (uint32_t idx : moved.indices) out.indices.push_back(base + idx);
}

// kit.ts:296 — an ornate classical court facade at z = 0 facing −z, `len` long, eaves at `eaves`.
struct CourtFacadeOpts { Rgb stone, trim, dark; bool reliefs = false, lucarnes = false, passage = false; std::optional<double> ground; };
inline void courtFacade(MeshBuilder& out, double len, double eaves, const CourtFacadeOpts& o) {
  const double g = o.ground ? *o.ground : 0.5;
  const double half = len / 2;
  block(out, -half, half, -0.18, 0, g, eaves, o.stone);
  const int n = (int)std::max(2.0, jsRound(len / 3.8));
  const double bay = len / n;
  for (int i = 0; i <= n; i++) {
    const double x = -half + i * bay;
    block(out, x - 0.28, x + 0.28, -0.32, -0.18, g, eaves - 0.6, o.trim);
  }
  for (int i = 0; i < n; i++) {
    const double x = -half + (i + 0.5) * bay;
    const bool mid = i == (int)std::floor(n / 2.0);
    if (o.passage && mid) {
      archedPane(out, -0.33, x, g, std::min(3.4, bay * 0.85), 5.2, o.dark);
      block(out, x - bay * 0.45, x + bay * 0.45, -0.4, -0.18, g + 5.4, g + 6.1, o.trim);
    } else {
      pane(out, Face::mz, -0.19, x, g + 0.9, std::min(1.6, bay * 0.45) + 0.4, 4.1, o.trim, 0.02);
      pane(out, Face::mz, -0.2, x, g + 1.1, std::min(1.6, bay * 0.45), 3.7, o.dark);
    }
    const double wy = g + 6.6;
    pane(out, Face::mz, -0.19, x, wy - 0.2, std::min(1.5, bay * 0.42) + 0.4, 3.6, o.trim, 0.02);
    pane(out, Face::mz, -0.2, x, wy, std::min(1.5, bay * 0.42), 3.2, o.dark);
    if (i % 2 == 0) pediment(out, x - 1.05, x + 1.05, -0.36, wy + 3.45, 0.7, 0.3, o.trim);
    else archedPane(out, -0.34, x, wy + 3.4, 2.0, 1.0, o.trim);
    if (o.reliefs && i < n - 1) {
      const double px = x + bay / 2;
      pane(out, Face::mz, -0.33, px, wy + 0.3, 0.46, 2.7, shade(o.trim, 1.06), 0.02);
      pane(out, Face::mz, -0.35, px, wy + 0.9, 0.22, 1.4, shade(o.trim, 0.86), 0.02);
      pane(out, Face::mz, -0.35, px, wy + 2.35, 0.18, 0.25, shade(o.trim, 0.86), 0.02);
    }
  }
  block(out, -half - 0.2, half + 0.2, -0.6, -0.18, eaves - 0.7, eaves, o.trim);
  if (o.lucarnes) {
    for (int i = 0; i < n; i += 2) {
      const double x = -half + (i + 0.5) * bay;
      block(out, x - 1.2, x + 1.2, -0.5, 1.2, eaves, eaves + 3.4, o.stone);
      pane(out, Face::mz, -0.5, x, eaves + 0.5, 1.1, 2.3, o.dark);
      archedPane(out, -0.52, x, eaves + 3.2, 2.6, 1.3, o.trim);
      for (double s : {-1.0, 1.0}) prism(out, x + s * 1.25, -0.3, eaves + 3.4, eaves + 4.0, 0.14, 8, o.trim, 0, 0.14);
    }
  }
}

// kit.ts:339 — a court's four facades, set on the court's walls facing in.
inline void courtWalls(MeshBuilder& out, const Fit& fit, const std::function<void(MeshBuilder&, double, CourtWall)>& facade) {
  const double hx = fit.hx, hz = fit.hz;
  if (fit.ring && fit.ring->size() >= 3) {
    const Ring& src = *fit.ring;
    Ring r;
    const int N = (int)src.size();
    for (int i = 0; i < N; i++) {
      const P2 p = src[(i - 1 + N) % N], c = src[i], n = src[(i + 1) % N];
      const double a1 = std::atan2(c.x - p.x, c.z - p.z);
      const double a2 = std::atan2(n.x - c.x, n.z - c.z);
      double d = std::fabs(a2 - a1);
      if (d > M_PI) d = 2 * M_PI - d;
      if (d > 0.35) r.push_back(c);
    }
    for (size_t i = 0; i < r.size(); i++) {
      const P2 a = r[i], b = r[(i + 1) % r.size()];
      const double len = jsHypot({b.x - a.x, b.z - a.z});
      if (len < 4) continue;
      const double ex = (b.x - a.x) / len, ez = (b.z - a.z) / len;
      const double nx = -ez, nz = ex;
      const double angle = std::atan2(-nx, -nz);
      const double mz = (a.z + b.z) / 2;
      const CourtWall which = nz < -0.7 && mz < 0 ? CourtWall::near : nz > 0.7 && mz > 0 ? CourtWall::far : CourtWall::side;
      MeshBuilder q;
      facade(q, len, which);
      placed(out, q, angle, (a.x + b.x) / 2, (a.z + b.z) / 2);
    }
    return;
  }
  struct W { double len, a, tx, tz; CourtWall which; };
  const W walls[4] = {{2 * hx, 0, 0, hz, CourtWall::far}, {2 * hx, M_PI, 0, -hz, CourtWall::near},
                      {2 * hz, -M_PI / 2, -hx, 0, CourtWall::side}, {2 * hz, M_PI / 2, hx, 0, CourtWall::side}};
  for (const W& w : walls) {
    MeshBuilder q;
    facade(q, w.len, w.which);
    placed(out, q, w.a, w.tx, w.tz);
  }
}

}  // namespace geo
