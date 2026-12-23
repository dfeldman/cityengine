// sports.hpp — src/render/sports.ts (the sports-pitch kit: court, padel, football, field) and src/render/playground.ts (playStructure, swingSet, climbingNet,
// playground), line by line. Same names; the court is built in its own frame and mapped out through `Frame`. CourtFit = geo::PackedCourt (tile.hpp).
#pragma once
#include "furniture_marks.hpp"
#include "tune.hpp"
#include <array>
#include <functional>
#include "landmarks/models.hpp"
#include "tile.hpp"

namespace geo {
namespace sports {

TUNE(double, LINE_W, 0.10); TUNE(double, SURFACE_Y, 0.05); TUNE(double, LINE_Y, 0.075); TUNE(double, DRAPE_CELL, 3);  // sports.ts:46-49, :67
inline const Rgb LINE{0.88, 0.88, 0.85}, CLAY{0.56, 0.26, 0.19};
inline Rgb SURFACE(const std::string& s) {  // sports.ts:30
  static const std::map<std::string, Rgb> T = {{"tennis", {0.16, 0.33, 0.26}}, {"pickleball", {0.17, 0.30, 0.42}}, {"padel", {0.20, 0.45, 0.27}}, {"american_football", {0.16, 0.35, 0.17}},
    {"basketball", {0.26, 0.28, 0.31}}, {"four_square", {0.30, 0.31, 0.33}}, {"volleyball", {0.44, 0.38, 0.30}}, {"playground", {0.6, 0.3, 0.24}}, {"soccer", {0.15, 0.36, 0.17}},
    {"rugby", {0.17, 0.38, 0.18}}, {"handball", {0.20, 0.33, 0.45}}};
  return T.at(s);
}

// sports.ts:55 frame(fit)
struct Frame {
  double x, z, c, s;
  explicit Frame(const PackedCourt& fit) : x(fit.x), z(fit.z), c(std::cos(fit.heading)), s(std::sin(fit.heading)) {}
  V3 operator()(double lx, double ly, double lz) const { return {x + lx * c - lz * s, ly, z + lx * s + lz * c}; }
};

inline void quadLocal(MeshBuilder& out, const Frame& to, double x0, double z0, double x1, double z1, double y, const Rgb& colour) {  // sports.ts:69
  const double nu = jsMax(1, std::ceil(std::fabs(x1 - x0) / DRAPE_CELL)), nv = jsMax(1, std::ceil(std::fabs(z1 - z0) / DRAPE_CELL));
  for (double i = 0; i < nu; i++) {
    const double a = x0 + ((x1 - x0) * i) / nu, b = x0 + ((x1 - x0) * (i + 1)) / nu;
    for (double j = 0; j < nv; j++) {
      const double c = z0 + ((z1 - z0) * j) / nv, d = z0 + ((z1 - z0) * (j + 1)) / nv;
      out.quad({{to(a, y, c), to(b, y, c), to(b, y, d), to(a, y, d)}}, {0, 1, 0},
               {{{i / nu, j / nv}, {(i + 1) / nu, j / nv}, {(i + 1) / nu, (j + 1) / nv}, {i / nu, (j + 1) / nv}}}, colour, FIXED);
    }
  }
}
inline void stripe(MeshBuilder& out, const Frame& to, double x0, double z0, double x1, double z1, double w = LINE_W) {  // sports.ts:86
  const double dx = x1 - x0, dz = z1 - z0, len = jsHypot({dx, dz});
  if (len < 1e-3) return;
  const double hx = (-dz / len) * (w / 2), hz = (dx / len) * (w / 2);
  const double n = jsMax(1, std::ceil(len / DRAPE_CELL));
  for (double i = 0; i < n; i++) {
    const double t0 = i / n, t1 = (i + 1) / n;
    const double ax = x0 + dx * t0, az = z0 + dz * t0, bx = x0 + dx * t1, bz = z0 + dz * t1;
    out.quad({{to(ax + hx, LINE_Y, az + hz), to(ax - hx, LINE_Y, az - hz), to(bx - hx, LINE_Y, bz - hz), to(bx + hx, LINE_Y, bz + hz)}}, {0, 1, 0},
             {{{0, t0}, {1, t0}, {1, t1}, {0, t1}}}, LINE, FIXED);
  }
}
inline void outline(MeshBuilder& out, const Frame& to, double hl, double hw) {  // sports.ts:106
  stripe(out, to, -hl, -hw, hl, -hw); stripe(out, to, -hl, hw, hl, hw); stripe(out, to, -hl, -hw, -hl, hw); stripe(out, to, hl, -hw, hl, hw);
}
inline void arc(MeshBuilder& out, const Frame& to, double cx, double cz, double r, double a0, double a1, int segs) {  // sports.ts:115
  for (int i = 0; i < segs; i++) {
    const double t0 = a0 + ((a1 - a0) * i) / segs, t1 = a0 + ((a1 - a0) * (i + 1)) / segs;
    stripe(out, to, cx + r * std::cos(t0), cz + r * std::sin(t0), cx + r * std::cos(t1), cz + r * std::sin(t1));
  }
}
/** PORT-ONLY (set by godot/src/ground_port.h): the nets are nets (the landmark surface "net"), and the hoops have one */
inline bool SEE_NETS = false;
inline double netTag() { return SEE_NETS ? surfaceTag("net") : FIXED; }
inline void net(MeshBuilder& out, const Frame& to, double atX, double half, double hCentre, double hPost) {  // sports.ts:128
  const Rgb mesh{0.13, 0.14, 0.15}, tape{0.85, 0.85, 0.83};
  const int steps = 6;
  for (int i = 0; i < steps; i++) {
    const double z0 = -half + (2 * half * i) / steps, z1 = -half + (2 * half * (i + 1)) / steps;
    const double t0 = std::fabs(z0) / half, t1 = std::fabs(z1) / half;
    const double y0 = hCentre + (hPost - hCentre) * t0 * t0, y1 = hCentre + (hPost - hCentre) * t1 * t1;
    for (const V3& n : {V3{0, 0, 1}, V3{0, 0, -1}}) {
      out.quad({{to(atX, 0.02, z0), to(atX, 0.02, z1), to(atX, y1, z1), to(atX, y0, z0)}}, n, UVQ, mesh, netTag());
      out.quad({{to(atX, y0 - 0.06, z0), to(atX, y1 - 0.06, z1), to(atX, y1, z1), to(atX, y0, z0)}}, n, UVQ, tape, FIXED);
    }
  }
  for (double side : {-1.0, 1.0}) { const V3 p = to(atX, 0, side * half); if (fine::mark(out, fine::NET_POST, p[0], 0, p[2], 0, {1, 1, 1}, {1, 1, 1}, hPost)) continue; box(out, p[0], hPost / 2, p[2], 0.06, hPost / 2, 0.06, {0.20, 0.22, 0.24}, FIXED); }
}
inline void hoop(MeshBuilder& out, const Frame& to, double atX, double dir) {  // sports.ts:160
  const Rgb grey{0.34, 0.36, 0.38}, white{0.90, 0.90, 0.88}, orange{0.82, 0.36, 0.14};
  const V3 o = to(0, 0, 0), f = to(1, 0, 0);
  const double fx = (f[0] - o[0]) * dir, fz = (f[2] - o[2]) * dir;
  { const V3 p = to(atX, 0, 0); if (fine::mark(out, fine::BASKET, p[0], 0, p[2], std::atan2(-fx, -fz))) return; }   // (port)
  const V3 pole = to(atX + dir * 1.2, 0, 0);
  box(out, pole[0], 1.7, pole[2], 0.09, 1.7, 0.09, grey, FIXED);
  for (const V3& n : {V3{0, 1, 0}, V3{0, -1, 0}})
    out.quad({{to(atX, 3.35, -0.07), to(atX + dir * 1.2, 3.35, -0.07), to(atX + dir * 1.2, 3.35, 0.07), to(atX, 3.35, 0.07)}}, n, UVQ, grey, FIXED);
  for (double s : {1.0, -1.0})
    out.quad({{to(atX, 2.9, -0.9), to(atX, 2.9, 0.9), to(atX, 3.95, 0.9), to(atX, 3.95, -0.9)}}, {fx * s, 0, fz * s}, UVQ, white, FIXED);
  const double cxr = atX - dir * 0.30;
  for (int i = 0; i < 8; i++) {
    const double t0 = ((double)i / 8) * M_PI * 2, t1 = ((double)(i + 1) / 8) * M_PI * 2, r = 0.225;
    const V3 a = to(cxr + r * std::cos(t0), 3.05, r * std::sin(t0)), b = to(cxr + r * std::cos(t1), 3.05, r * std::sin(t1));
    out.quad({{V3{a[0], 3.05, a[2]}, V3{b[0], 3.05, b[2]}, V3{b[0], 3.0, b[2]}, V3{a[0], 3.0, a[2]}}}, {0, 1, 0}, UVQ, orange, FIXED);
    if (SEE_NETS) { const double q = 0.13; const V3 e = to(cxr + q * std::cos(t0), 2.6, q * std::sin(t0)), g = to(cxr + q * std::cos(t1), 2.6, q * std::sin(t1)), m = to(cxr, 0, 0); const double nx = (a[0] + b[0]) / 2 - m[0], nz = (a[2] + b[2]) / 2 - m[2], l = std::sqrt(nx * nx + nz * nz); out.quad({{V3{a[0], 3.0, a[2]}, V3{b[0], 3.0, b[2]}, V3{g[0], 2.6, g[2]}, V3{e[0], 2.6, e[2]}}}, {nx / l, 0, nz / l}, UVQ, {0.92, 0.92, 0.90}, netTag()); }
  }
}

inline void padel(MeshBuilder& out, MeshBuilder& glass, const PackedCourt& fit, const Frame& to, double hl, double hw) {  // sports.ts:306
  const double k = fit.len / 20;
  quadLocal(out, to, -hl, -hw, hl, hw, SURFACE_Y, SURFACE("padel"));
  const double svc = 6.95 * k;
  stripe(out, to, -svc, -hw, -svc, hw); stripe(out, to, svc, -hw, svc, hw); stripe(out, to, -svc, 0, svc, 0);
  net(out, to, 0, hw, 0.88, 0.92);
  const Rgb STEEL{0.07, 0.07, 0.08}, GLASS{0.62, 0.78, 0.8}, MESH{0.1, 0.1, 0.11};
  auto pane = [&](double ax, double az, double bx, double bz, double y0, double y1, const Rgb& c) {
    const double nx = -(bz - az), nz = bx - ax, Lr = jsHypot({nx, nz}), L = Lr != 0 ? Lr : 1;
    const V3 p0 = to(ax, y0, az), p1 = to(bx, y0, bz), p2 = to(bx, y1, bz), p3 = to(ax, y1, az);
    const V3 c0 = to(0, 0, 0), cn = to(nx / L, 0, nz / L);
    glass.quad({{p0, p1, p2, p3}}, {cn[0] - c0[0], 0, cn[2] - c0[2]}, UVQ, c, FIXED);
  };
  auto post = [&](double lx, double lz, double h) { const V3 p = to(lx, 0, lz); box(out, p[0], h / 2, p[2], 0.05, h / 2, 0.05, STEEL, FIXED); };
  auto beam = [&](double ax, double az, double bx, double bz, double y) {
    const V3 a = to(ax, y, az), b = to(bx, y, bz);
    const double dx = b[0] - a[0], dz = b[2] - a[2], len = jsHypot({dx, dz});
    const double ang = std::atan2(dz, dx), c = std::cos(ang), sn = std::sin(ang), w = 0.04, hgt = 0.04;
    const double uv[4][2] = {{-len / 2, -w}, {len / 2, -w}, {len / 2, w}, {-len / 2, w}};
    double corners[4][2];
    for (int i = 0; i < 4; i++) { corners[i][0] = (a[0] + b[0]) / 2 + uv[i][0] * c - uv[i][1] * sn; corners[i][1] = (a[2] + b[2]) / 2 + uv[i][0] * sn + uv[i][1] * c; }
    out.quad({{V3{corners[0][0], y + hgt, corners[0][1]}, V3{corners[1][0], y + hgt, corners[1][1]}, V3{corners[2][0], y + hgt, corners[2][1]}, V3{corners[3][0], y + hgt, corners[3][1]}}}, {0, 1, 0}, UVQ, STEEL, FIXED);
    for (double sd : {-1.0, 1.0}) {
      const double* q0 = sd < 0 ? corners[0] : corners[2]; const double* q1 = sd < 0 ? corners[1] : corners[3];
      out.quad({{V3{q0[0], y - hgt, q0[1]}, V3{q1[0], y - hgt, q1[1]}, V3{q1[0], y + hgt, q1[1]}, V3{q0[0], y + hgt, q0[1]}}}, {-sn * sd, 0, c * sd}, UVQ, STEEL, FIXED);
    }
  };
  for (double e : {-1.0, 1.0}) {
    const double x = e * hl;
    pane(x, -hw, x, hw, 0.04, 3, GLASS);
    pane(x, -hw, x, hw, 3, 4, MESH);
    for (double z = -hw; z <= hw + 1e-6; z += 2 * k) post(x, z, 4);
    beam(x, -hw, x, hw, 3);
    beam(x, -hw, x, hw, 4);
  }
  static const double bays[5][2] = {{3, 4}, {2, 3}, {0, 3}, {0, 3}, {0, 3}};
  for (double sz : {-1.0, 1.0}) {
    const double z = sz * hw;
    for (double e : {-1.0, 1.0}) {
      for (int i = 0; i < 5; i++) {
        const double xa = e * (hl - i * 2 * k), xb = e * (hl - (i + 1) * 2 * k);
        const double gTop = bays[i][0], mTop = bays[i][1];
        if (i == 4 && e > 0) { post(xb, z, mTop); continue; }
        if (gTop > 0) pane(xa, z, xb, z, 0.04, gTop, GLASS);
        pane(xa, z, xb, z, gTop != 0 ? gTop : 0.04, mTop, MESH);
        post(xa, z, i == 0 ? 4 : bays[i - 1][1]);
        beam(xa, z, xb, z, mTop);
        if (gTop > 0) beam(xa, z, xb, z, gTop);
      }
    }
  }
  for (double ex : {-1.0, 1.0}) for (double ez : {-1.0, 1.0}) {
    const double bx = ex * (hl - 3.5 * k), bz = ez * (hw + 0.6), H = 7, R = 1.2;
    post(bx, bz, H - R);
    V3 prev = to(bx, H - R, bz);
    for (int i = 1; i <= 5; i++) {
      const double a = ((double)i / 5) * M_PI / 2;
      const V3 cur = to(bx, H - R + R * std::sin(a), bz - ez * R * (1 - std::cos(a)));
      box(out, (prev[0] + cur[0]) / 2, (prev[1] + cur[1]) / 2, (prev[2] + cur[2]) / 2,
          0.05 + std::fabs(cur[0] - prev[0]) / 2, 0.05 + std::fabs(cur[1] - prev[1]) / 2, 0.05 + std::fabs(cur[2] - prev[2]) / 2, STEEL, FIXED);
      prev = cur;
    }
    box(out, prev[0], prev[1] - 0.06, prev[2], 0.35, 0.06, 0.2, {0.15, 0.15, 0.16}, FIXED);
    box(out, prev[0], prev[1] - 0.13, prev[2], 0.3, 0.01, 0.16, {0.95, 0.95, 0.88}, FIXED);
  }
}

inline void football(MeshBuilder& out, const PackedCourt& fit, const Frame& to, double hl, double hw) {  // sports.ts:392
  const double yd = fit.len / 120;
  auto grid = [&](double x0, double z0, double x1, double z1, double y, const Rgb& c) {
    const double nx = jsMax(1, std::ceil((x1 - x0) / 6)), nz = jsMax(1, std::ceil((z1 - z0) / 6));
    for (double i = 0; i < nx; i++) for (double j = 0; j < nz; j++)
      quadLocal(out, to, x0 + ((x1 - x0) * i) / nx, z0 + ((z1 - z0) * j) / nz, x0 + ((x1 - x0) * (i + 1)) / nx, z0 + ((z1 - z0) * (j + 1)) / nz, y, c);
  };
  auto line = [&](double x0, double z0, double x1, double z1, double w = LINE_W) {
    const double n = jsMax(1, std::ceil(jsHypot({x1 - x0, z1 - z0}) / 5));
    for (double i = 0; i < n; i++) stripe(out, to, x0 + ((x1 - x0) * i) / n, z0 + ((z1 - z0) * i) / n, x0 + ((x1 - x0) * (i + 1)) / n, z0 + ((z1 - z0) * (i + 1)) / n, w);
  };
  const double m4[4][4] = {{-hl - 3, -hw - 3, hl + 3, -hw}, {-hl - 3, hw, hl + 3, hw + 3}, {-hl - 3, -hw, -hl, hw}, {hl, -hw, hl + 3, hw}};
  for (const auto& m : m4) grid(m[0], m[1], m[2], m[3], SURFACE_Y, {0.15, 0.31, 0.16});
  const Rgb END{0.14, 0.2, 0.42};
  grid(-hl + 10 * yd, -hw, hl - 10 * yd, hw, SURFACE_Y, SURFACE("american_football"));
  grid(-hl, -hw, -hl + 10 * yd, hw, SURFACE_Y, END);
  grid(hl - 10 * yd, -hw, hl, hw, SURFACE_Y, END);
  line(-hl, -hw, hl, -hw, 0.2); line(-hl, hw, hl, hw, 0.2);
  for (int k = -50; k <= 50; k += 5) { const double x = k * yd; line(x, -hw, x, hw, k == 0 || std::abs(k) == 50 ? 0.2 : 0.14); }
  const double hash = hw - 16.26;
  for (int k = -49; k <= 49; k++) {
    if (k % 5 == 0) continue;
    const double x = k * yd;
    for (double zs : {-1.0, 1.0}) { stripe(out, to, x, zs * hash - 0.3, x, zs * hash + 0.3); stripe(out, to, x, zs * (hw - 0.3), x, zs * (hw - 0.9)); }
  }
  const Rgb Y{0.95, 0.8, 0.15};
  for (double s : {-1.0, 1.0}) {
    const double x = s * (hl + 0.6);
    const V3 base = to(x, 0, 0), in = to(x - s, 0, 0);
    if (fine::mark(out, fine::GRIDIRON, base[0], 0, base[2], std::atan2(in[0] - base[0], in[2] - base[2]))) continue;   // (port)
    box(out, base[0], 1.52, base[2], 0.1, 1.52, 0.1, Y, FIXED);
    const V3 a = to(x, 3.05, -2.82), b = to(x, 3.05, 2.82);
    const int steps = 8;
    for (int i = 0; i < steps; i++) {
      const V3 p = to(x, 3.05, -2.82 + (5.64 * (i + 0.5)) / steps);
      box(out, p[0], 3.05, p[2], 0.07 + std::fabs(b[0] - a[0]) / (2 * steps), 0.07, 0.07 + std::fabs(b[2] - a[2]) / (2 * steps), Y, FIXED);
    }
    for (double zs : {-1.0, 1.0}) { const V3 u = to(x, 0, zs * 2.82); box(out, u[0], 3.05 + 3, u[2], 0.06, 3, 0.06, Y, FIXED); }
  }
}

inline void field(MeshBuilder& out, const PackedCourt& fit, const Frame& to, double hl, double hw) {  // sports.ts:454
  constexpr double FMARGIN = 2, FCELL = 6, rugbyPostH = 8, rugbyBar = 3, rugbyGap = 5.6;
  const Rgb post{0.95, 0.95, 0.93};
  auto grid = [&](double x0, double z0, double x1, double z1, const Rgb& c) {
    const double nx = jsMax(1, std::ceil((x1 - x0) / FCELL)), nz = jsMax(1, std::ceil((z1 - z0) / FCELL));
    for (double i = 0; i < nx; i++) for (double j = 0; j < nz; j++)
      quadLocal(out, to, x0 + ((x1 - x0) * i) / nx, z0 + ((z1 - z0) * j) / nz, x0 + ((x1 - x0) * (i + 1)) / nx, z0 + ((z1 - z0) * (j + 1)) / nz, SURFACE_Y, c);
  };
  auto line = [&](double x0, double z0, double x1, double z1, double w = 0.12) {
    const double n = jsMax(1, std::ceil(jsHypot({x1 - x0, z1 - z0}) / 5));
    for (double i = 0; i < n; i++) stripe(out, to, x0 + ((x1 - x0) * i) / n, z0 + ((z1 - z0) * i) / n, x0 + ((x1 - x0) * (i + 1)) / n, z0 + ((z1 - z0) * (i + 1)) / n, w);
  };
  const double m = FMARGIN;
  grid(-hl - m, -hw - m, hl + m, hw + m, SURFACE(fit.sport));
  line(-hl, -hw, hl, -hw); line(-hl, hw, hl, hw); line(-hl, -hw, -hl, hw); line(hl, -hw, hl, hw);
  line(0, -hw, 0, hw);
  auto goal = [&](double x, double halfW, double h) {
    { const V3 o = to(x, 0, 0), in = to(x - (x > 0 ? 1 : -1), 0, 0); const bool big = fit.sport == "soccer", rugby = fit.sport == "rugby"; if (fine::mark(out, rugby ? fine::RUGBY : big ? fine::GOAL : fine::HANDBALL, o[0], 0, o[2], std::atan2(in[0] - o[0], in[2] - o[2]), {1, 1, 1}, {1, 1, 1}, rugby ? 1 : h / (big ? 2.44 : 2), rugby ? 1 : halfW / (big ? 3.66 : 1.5))) return; }   // (port)
    for (double zs : {-1.0, 1.0}) { const V3 u = to(x, 0, zs * halfW); box(out, u[0], h / 2, u[2], 0.06, h / 2, 0.06, post, FIXED); }
    const double steps = jsMax(2, jsRound(halfW));
    for (double i = 0; i < steps; i++) {
      const V3 p = to(x, h, -halfW + (2 * halfW * (i + 0.5)) / steps);
      box(out, p[0], h, p[2], 0.06 + std::fabs(std::sin(fit.heading)) * halfW / steps, 0.06, 0.06 + std::fabs(std::cos(fit.heading)) * halfW / steps, post, FIXED);
    }
  };
  if (fit.sport == "soccer") {
    const double k = fit.wid / 68;
    arc(out, to, 0, 0, 9.15 * k, 0, 2 * M_PI, 24);
    for (double s : {-1.0, 1.0}) {
      const double x = s * hl, pb = 20.16 * k, pd = 16.5 * k, gb = 9.16 * k, gd = 5.5 * k;
      line(x, -pb, x - s * pd, -pb); line(x, pb, x - s * pd, pb); line(x - s * pd, -pb, x - s * pd, pb);
      line(x, -gb, x - s * gd, -gb); line(x, gb, x - s * gd, gb); line(x - s * gd, -gb, x - s * gd, gb);
      arc(out, to, x - s * 11 * k, 0, 9.15 * k, s > 0 ? M_PI - 0.93 : -0.93, s > 0 ? M_PI + 0.93 : 0.93, 8);
      goal(x + s * 0.3, 3.66 * jsMin(1, k * 1.3), 2.44 * jsMin(1, k * 1.3));
    }
  } else if (fit.sport == "rugby") {
    const double k = fit.len / 100;
    for (double s : {-1.0, 1.0}) {
      line(s * 22 * k, -hw, s * 22 * k, hw);
      for (double z = -hw; z < hw; z += 5) line(s * 10 * k, z, s * 10 * k, jsMin(hw, z + 2.5));
      const double x = s * hl, g = rugbyGap / 2;
      if (!fine::collecting) for (double zs : {-1.0, 1.0}) { const V3 u = to(x, 0, zs * g); box(out, u[0], rugbyPostH / 2, u[2], 0.08, rugbyPostH / 2, 0.08, post, FIXED); }
      goal(x, g, rugbyBar);
    }
  } else {
    const double k = fit.len / 40;
    for (double s : {-1.0, 1.0}) {
      const double x = s * hl, a0 = s > 0 ? M_PI / 2 : -M_PI / 2, a1 = s > 0 ? 1.5 * M_PI : M_PI / 2;
      arc(out, to, x, 0, 6 * k, a0, a1, 12);
      for (int i = 0; i < 12; i += 2) arc(out, to, x, 0, 9 * k, a0 + ((a1 - a0) * i) / 12, a0 + ((a1 - a0) * (i + 1)) / 12, 1);
      goal(x + s * 0.3, 1.5, 2);
    }
  }
}

// ---- playground.ts ----
inline void playStructure(MeshBuilder& out, double cx, double cz, const Rgb& paint, const Rgb& roof) {
  if (fine::mark(out, fine::PLAY_TOWER, cx, 0.12, cz, 0, paint, roof)) return;   // (port)
  const Rgb STEEL{0.6, 0.62, 0.64}, WOOD{0.5, 0.36, 0.24};
  const double D = 1.5, H = 1.6;
  for (double sx : {-1.0, 1.0}) for (double sz : {-1.0, 1.0}) prism(out, cx + sx * D / 2, cz + sz * D / 2, 0, H + 1.6, 0.07, 6, paint, FIXED);
  box(out, cx, H, cz, D / 2 + 0.05, 0.06, D / 2 + 0.05, WOOD, FIXED);
  const double y0 = H + 1.6, y1 = H + 2.3, r = D / 2 + 0.25;
  auto P = [&](double x, double y, double z) -> V3 { return {cx + x, y, cz + z}; };
  const double ed[4][4] = {{-r, -r, r, -r}, {r, -r, r, r}, {r, r, -r, r}, {-r, r, -r, -r}};
  for (const auto& e : ed) {
    const double a0 = e[0], a1 = e[1], b0 = e[2], b1 = e[3];
    const V3 n{(a0 + b0) / 2, r, (a1 + b1) / 2};
    out.quad({{P(a0, y0, a1), P(b0, y0, b1), P(0, y1, 0), P(0, y1, 0)}}, n, UVQ, roof, FIXED);
    out.quad({{P(0, y1, 0), P(0, y1, 0), P(b0, y0, b1), P(a0, y0, a1)}}, {-n[0], -n[1], -n[2]}, UVQ, roof, FIXED);
  }
  for (double sz : {-1.0, 1.0}) strut(out, P(-D / 2, H + 0.9, sz * D / 2), P(D / 2, H + 0.9, sz * D / 2), 0.05, 0.05, paint);
  for (double sz : {-0.3, 0.3}) strut(out, P(-D / 2 - 0.9, 0, sz), P(-D / 2, H, sz), 0.05, 0.05, STEEL);
  for (int k = 1; k <= 4; k++) { const double t = k / 5.0; strut(out, P(-D / 2 - 0.9 * (1 - t), H * t, -0.3), P(-D / 2 - 0.9 * (1 - t), H * t, 0.3), 0.03, 0.03, STEEL); }
  const V3 s0 = P(D / 2, H, 0), s1 = P(D / 2 + 2.6, 0.3, 0);
  const double w = 0.32;
  out.quad({{V3{s0[0], s0[1], s0[2] - w}, V3{s1[0], s1[1], s1[2] - w}, V3{s1[0], s1[1], s1[2] + w}, V3{s0[0], s0[1], s0[2] + w}}}, {0, 1, 0}, UVQ, paint, FIXED);
  out.quad({{V3{s0[0], s0[1], s0[2] + w}, V3{s1[0], s1[1], s1[2] + w}, V3{s1[0], s1[1], s1[2] - w}, V3{s0[0], s0[1], s0[2] - w}}}, {0, -1, 0}, UVQ, paint, FIXED);
  for (double sz : {-w, w}) strut(out, {s0[0], s0[1] + 0.12, s0[2] + sz}, {s1[0], s1[1] + 0.12, s1[2] + sz}, 0.04, 0.12, paint);
  box(out, s1[0] + 0.25, 0.3, s1[2], 0.25, 0.04, w, paint, FIXED);
}
inline void swingSet(MeshBuilder& out, double cx, double cz, double seats, const Rgb& paint) {
  if (fine::mark(out, fine::SWINGS + (int)jsMax(2, jsMin(4, seats)) - 2, cx, 0.12, cz, 0, paint)) return;   // (port)
  const Rgb STEEL{0.6, 0.62, 0.64}, DARK{0.15, 0.15, 0.16};
  const double half = 0.9 * seats + 0.4, H = 2.4, splay = 0.9;
  for (double sz : {-half, half}) for (double sx : {-splay, splay}) strut(out, {cx + sx, 0, cz + sz}, {cx, H, cz + sz}, 0.06, 0.06, paint);
  strut(out, {cx, H, cz - half}, {cx, H, cz + half}, 0.07, 0.07, paint);
  for (int i = 0; i < seats; i++) {
    const double z = cz - half + 0.4 + 0.9 + i * 1.8;
    for (double dz : {-0.22, 0.22}) strut(out, {cx, H, z + dz}, {cx, 0.5, z + dz}, 0.015, 0.015, STEEL);
    box(out, cx, 0.48, z, 0.12, 0.03, 0.25, DARK, FIXED);
  }
}
inline void climbingNet(MeshBuilder& out, double cx, double cz, double r) {
  const Rgb STEEL{0.6, 0.62, 0.64}, ROPE{0.75, 0.62, 0.35};
  const double H = jsMin(4.5, r * 1.3);
  if (fine::mark(out, fine::CLIMB_NET, cx, 0.12, cz, 0, {1, 1, 1}, {1, 1, 1}, H / 3.9, r / 3)) return;   // (port)
  prism(out, cx, cz, 0, H + 0.3, 0.09, 8, STEEL, FIXED);
  const int n = 8;
  auto ring = [&](double t) { std::vector<V3> v; for (int k = 0; k < n; k++) { const double a = ((double)k / n) * M_PI * 2; v.push_back({cx + std::cos(a) * r * (1 - t), H * t, cz + std::sin(a) * r * (1 - t)}); } return v; };
  for (const V3& p : ring(0)) { strut(out, p, {cx, H, cz}, 0.025, 0.025, ROPE); box(out, p[0], 0.1, p[2], 0.12, 0.1, 0.12, STEEL, FIXED); }
  for (double t : {0.35, 0.65}) { const auto rr = ring(t); for (int k = 0; k < n; k++) strut(out, rr[k], rr[(k + 1) % n], 0.025, 0.025, ROPE); }
}
inline void playground(MeshBuilder& out, const PackedCourt& fit) {
  static const Rgb SURFACES[4] = {{0.62, 0.3, 0.24}, {0.24, 0.4, 0.58}, {0.3, 0.5, 0.32}, {0.55, 0.47, 0.34}};
  static const Rgb PAINTS[5] = {{0.85, 0.2, 0.15}, {0.95, 0.72, 0.12}, {0.15, 0.45, 0.8}, {0.2, 0.62, 0.35}, {0.55, 0.3, 0.7}};
  const Rgb SAND_CHIPS{0.66, 0.58, 0.44}, STEEL{0.6, 0.62, 0.64}, WOOD{0.5, 0.36, 0.24}, DARK{0.15, 0.15, 0.16};
  const double seed = jsRound(fit.x * 7 + fit.z * 13);
  auto r = [&](double k) {  // playground.ts:30 hash(seed, k)
    uint32_t h = ((uint32_t)toInt32(seed) ^ 0x9e3779b9u) * 0x85ebca6bu ^ ((uint32_t)toInt32(k) * 0xc2b2ae35u);
    h = (h ^ (h >> 15)) * 0x2c1b3c6du;
    return (double)(h ^ (h >> 13)) / 4294967296.0;
  };
  const double hl = fit.len / 2, hw = fit.wid / 2;
  MeshBuilder local; fine::fresh(local);
  const bool nature = fit.len > 60 || fit.wid > 36;
  const Rgb surface = nature ? SAND_CHIPS : SURFACES[(size_t)std::floor(r(1) * 4)];
  const Rgb paint = PAINTS[(size_t)std::floor(r(2) * 5)];
  const Rgb roof = PAINTS[((size_t)std::floor(r(2) * 5) + 1 + (size_t)std::floor(r(3) * 4)) % 5];
  const double sl = jsMin(hl, 16), sw = jsMin(hw, 9);
  local.quad({{V3{-sl, 0.12, -sw}, V3{sl, 0.12, -sw}, V3{sl, 0.12, sw}, V3{-sl, 0.12, sw}}}, {0, 1, 0}, UVQ, surface, FIXED);
  struct Piece { double w; std::function<void(double)> draw; };
  std::vector<Piece> pieces;
  const double W = sw * 2;
  if (W >= 3.5) pieces.push_back({6, [&](double x) { playStructure(local, x - 0.8, 0, paint, roof); }});
  if (W >= 5) pieces.push_back({4, [&](double x) { swingSet(local, x, 0, jsMax(2, jsMin(4, std::floor((W - 1.5) / 1.8))), paint); }});
  if (W >= 7 && r(4) < 0.6) pieces.push_back({7, [&](double x) { climbingNet(local, x, 0, jsMin(3, sw - 0.8)); }});
  pieces.push_back({2.2, [&](double x) {
    auto springRider = [&](double cx, double cz, const Rgb& p) {
      if (fine::mark(local, fine::SPRING_RIDER, cx, 0.12, cz, 0, p)) return;   // (port)
      prism(local, cx, cz, 0, 0.45, 0.1, 6, STEEL, FIXED);
      box(local, cx, 0.62, cz, 0.35, 0.17, 0.14, p, FIXED);
      box(local, cx + 0.3, 0.85, cz, 0.1, 0.12, 0.1, p, FIXED);
    };
    springRider(x, -sw * 0.4, paint); springRider(x, sw * 0.4, roof);
  }});
  double used = 0;
  std::vector<const Piece*> fitting;
  for (const Piece& p : pieces) if (used + p.w <= sl * 2 - 1) { fitting.push_back(&p); used += p.w; }
  const double gap = (sl * 2 - used) / ((double)fitting.size() + 1);
  double x = -sl + gap;
  for (const Piece* p : fitting) { p->draw(x + p->w / 2); x += p->w + gap; }
  if (fit.len > 10) for (double s : {-1.0, 1.0}) {
    const double bx = s * (sl - 2.5), bz = sw + 0.6;  // bench(local, bx, bz, alongX = true)
    if (fine::mark(local, fine::PLANK_BENCH, bx, 0, bz, M_PI)) continue;   // (port)
    box(local, bx, 0.45, bz, 0.9, 0.04, 0.22, WOOD, FIXED);
    for (double q : {-0.7, 0.7}) box(local, bx + q, 0.22, bz, 0.05, 0.22, 0.05, DARK, FIXED);
  }
  const double c = std::cos(fit.heading), s = std::sin(fit.heading);
  const uint32_t base = (uint32_t)(out.positions.size() / 3);
  for (size_t i = 0; i < local.positions.size(); i += 3) {
    const double lx = local.positions[i], ly = local.positions[i + 1], lz = local.positions[i + 2];
    out.positions.insert(out.positions.end(), {fit.x + lx * c - lz * s, ly, fit.z + lx * s + lz * c});
    const double nx = local.normals[i], nz = local.normals[i + 2];
    out.normals.insert(out.normals.end(), {nx * c - nz * s, local.normals[i + 1], nx * s + nz * c});
  }
  out.uvs.insert(out.uvs.end(), local.uvs.begin(), local.uvs.end());
  out.colors.insert(out.colors.end(), local.colors.begin(), local.colors.end());
  for (uint32_t idx : local.indices) out.indices.push_back(base + idx);
  fine::along(local, out, fit.x, 0, fit.z, -fit.heading); fine::fresh(local);   // (port)
}

// sports.ts:204 court
inline bool (*EXTRA)(MeshBuilder&, const PackedCourt&) = nullptr;   // PORT-ONLY: the courts the TS lacks (extra_courts.hpp)
inline void court(MeshBuilder& out, const PackedCourt& fit, MeshBuilder* glass = nullptr) {
  if (EXTRA && EXTRA(out, fit)) return;
  if (fit.sport == "playground") { playground(out, fit); return; }
  const Frame to(fit);
  const double hl = fit.len / 2, hw = fit.wid / 2;
  if (fit.sport == "padel") { padel(out, glass ? *glass : out, fit, to, hl, hw); return; }
  if (fit.sport == "american_football") { football(out, fit, to, hl, hw); return; }
  if (fit.sport == "soccer" || fit.sport == "rugby" || fit.sport == "handball") { field(out, fit, to, hl, hw); return; }
  quadLocal(out, to, -hl - 0.25, -hw - 0.25, hl + 0.25, hw + 0.25, SURFACE_Y, fit.clay ? CLAY : SURFACE(fit.sport));
  if (fit.sport == "tennis" || fit.sport == "pickleball") {
    const double full = fit.sport == "tennis" ? 23.77 : 13.41, k = fit.len / full;
    outline(out, to, hl, hw);
    if (fit.sport == "tennis") {
      const double singles = 4.115 * k, svc = 6.40 * k;
      stripe(out, to, -hl, -singles, hl, -singles); stripe(out, to, -hl, singles, hl, singles);
      stripe(out, to, -svc, -singles, -svc, singles); stripe(out, to, svc, -singles, svc, singles);
      stripe(out, to, -svc, 0, svc, 0);
      for (double s : {-1.0, 1.0}) stripe(out, to, s * hl, 0, s * (hl - 0.1 * k), 0);
      net(out, to, 0, hw + 0.914 * k, 0.914 * k, 1.07 * k);
    } else {
      const double nvz = 2.13 * k;
      stripe(out, to, -nvz, -hw, -nvz, hw); stripe(out, to, nvz, -hw, nvz, hw);
      stripe(out, to, -hl, 0, -nvz, 0); stripe(out, to, hl, 0, nvz, 0);
      net(out, to, 0, hw, 0.864 * k, 0.914 * k);
    }
    return;
  }
  if (fit.sport == "volleyball") {
    outline(out, to, hl, hw);
    const double k = fit.len / 18;
    stripe(out, to, -3 * k, -hw, -3 * k, hw); stripe(out, to, 3 * k, -hw, 3 * k, hw);
    net(out, to, 0, hw + 0.4, 2.35 * k, 2.43 * k);
    return;
  }
  if (fit.sport == "four_square") {
    outline(out, to, hl, hw);
    stripe(out, to, 0, -hw, 0, hw); stripe(out, to, -hl, 0, hl, 0);
    return;
  }
  const double k = fit.wid / 15;  // basketball
  outline(out, to, hl, hw);
  const double keyHalf = 2.45 * k, keyLen = 5.8 * k, ftR = 1.8 * k, arcR = 6.75 * k, arcO = 1.575 * k, corner = 0.9 * k;
  const std::vector<double> ends = fit.half ? std::vector<double>{1} : std::vector<double>{-1, 1};
  for (double s : ends) {
    const double base = s * hl;
    stripe(out, to, base, -keyHalf, base - s * keyLen, -keyHalf);
    stripe(out, to, base, keyHalf, base - s * keyLen, keyHalf);
    stripe(out, to, base - s * keyLen, -keyHalf, base - s * keyLen, keyHalf);
    arc(out, to, base - s * keyLen, 0, ftR, -M_PI / 2, M_PI / 2, 8);
    arc(out, to, base - s * keyLen, 0, ftR, M_PI / 2, (3 * M_PI) / 2, 8);
    const double cx = base - s * arcO;
    const double zEnd = jsMin(hw - corner, arcR * 0.999);
    const double aEnd = std::asin(zEnd / arcR);
    const double xArc = cx - s * arcR * std::cos(aEnd);
    for (double zs : {-1.0, 1.0}) stripe(out, to, base, zs * zEnd, xArc, zs * zEnd);
    const double a0 = s > 0 ? M_PI - aEnd : aEnd, a1 = s > 0 ? M_PI + aEnd : -aEnd;
    arc(out, to, cx, 0, arcR, a0, a1, 14);
    hoop(out, to, base, s);
  }
  if (!fit.half) { stripe(out, to, 0, -hw, 0, hw); arc(out, to, 0, 0, 1.8 * k, 0, M_PI * 2, 16); }
}

}  // namespace sports
}  // namespace geo
