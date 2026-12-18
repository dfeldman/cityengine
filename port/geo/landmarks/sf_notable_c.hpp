// landmarks/sf/districts/notable.ts — Alcatraz and school builders (lmT13). Line-by-line; `// notable.ts:N` tags. sign() is a documented no-op: omitted.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "sf_notable_b.hpp"

namespace geo {
namespace sf_notable_c_ts {

using sf_notable_b_ts::ringOf;
using sf_notable_b_ts::UVN;
using sf_notable_b_ts::ecInset;
using sf_ec4_ts::walls;
using std::array;

// notable.ts:9062 rod — a square-section bar p→q of half-width r
inline void rod(MeshBuilder& out, const V3& p, const V3& q, double r, const Rgb& c, double tag) {
  const double dx = q[0] - p[0], dy = q[1] - p[1], dz = q[2] - p[2], L = jsHypot({dx, dy, dz});
  if (L < 1e-6) return;
  const V3 ax{dx / L, dy / L, dz / L};
  V3 s1 = std::fabs(ax[1]) > 0.99 ? V3{1, 0, 0} : V3{ax[2], 0, -ax[0]};
  const double n1 = jsHypot({s1[0], s1[1], s1[2]}); s1 = {s1[0] / n1, s1[1] / n1, s1[2] / n1};
  const V3 s2{ax[1] * s1[2] - ax[2] * s1[1], ax[2] * s1[0] - ax[0] * s1[2], ax[0] * s1[1] - ax[1] * s1[0]};
  auto off = [&](const V3& v, double a, double b) -> V3 { return {v[0] + s1[0] * a + s2[0] * b, v[1] + s1[1] * a + s2[1] * b, v[2] + s1[2] * a + s2[2] * b}; };
  const double cs[4][2] = {{-r, -r}, {r, -r}, {r, r}, {-r, r}};
  for (int k = 0; k < 4; k++) {
    const double a0 = cs[k][0], b0 = cs[k][1], a1 = cs[(k + 1) % 4][0], b1 = cs[(k + 1) % 4][1];
    const V3 nm{s1[0] * (a0 + a1) + s2[0] * (b0 + b1), s1[1] * (a0 + a1) + s2[1] * (b0 + b1), s1[2] * (a0 + a1) + s2[2] * (b0 + b1)};
    out.quad({{off(p, a0, b0), off(p, a1, b1), off(q, a1, b1), off(q, a0, b0)}}, nm, UVN, c, tag);
  }
}

// notable.ts:9085
inline void hillsBrosRoofSign(MeshBuilder& out, const Fit&) {
  const Rgb STEEL{0.2, 0.2, 0.21};
  const double MT = surfaceTag("metal");
  const double ROOF = 24, L = 15, H = 2.6, Y0 = ROOF + 2.0;
  box(out, 0, ROOF + 0.45, 0, L, 0.06, 0.06, STEEL, MT);
  box(out, 0, Y0 + H + 0.15, -0.25, L, 0.05, 0.05, STEEL, MT);
  for (double x = -L; x <= L + 0.01; x += 3) {
    box(out, x, (ROOF + Y0 + H + 0.2) / 2, -0.25, 0.07, (Y0 + H + 0.2 - ROOF) / 2, 0.07, STEEL, MT);
    rod(out, {x, ROOF, -1.6}, {x, Y0 + H * 0.6, -0.3}, 0.05, STEEL, MT);
  }
  { SignSpec ss; ss.type = "flat"; ss.text = "HILLS BROS COFFEE"; ss.h = H; ss.w = 2 * L - 1; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.12, 0.12, 0.13}; ss.twoSided = true; ss.lit = "none"; sign(out, ss, signPoint(0, Y0 + H / 2, -0.18, 0)); }  // notable.ts:9094
}

// notable.ts:9104
inline void alcatrazDockTower(MeshBuilder& out, const Fit&) {
  const Rgb STEEL{0.17, 0.17, 0.18}, CAB{0.36, 0.22, 0.17}, ROOF{0.42, 0.2, 0.14}, DARK{0.12, 0.13, 0.15};
  const double MT = surfaceTag("metal"), GL = surfaceTag("glass"), TL = surfaceTag("tile");
  const double B = 1.7, T = 1.05, P = 11.6;
  auto leg = [&](double sx, double sz, double y) -> V3 { const double w = B + (T - B) * (y / P); return {sx * w, y, sz * w}; };
  const double corners[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (const auto& c : corners) rod(out, leg(c[0], c[1], 0), leg(c[0], c[1], P), 0.1, STEEL, MT);
  const double levels[6] = {0.3, 2.6, 4.9, 7.2, 9.4, P};
  for (int k = 0; k < 4; k++) {
    const double ax = corners[k][0], az = corners[k][1], bx = corners[(k + 1) % 4][0], bz = corners[(k + 1) % 4][1];
    for (int j = 0; j + 1 < 6; j++) {
      const double y0 = levels[j], y1 = levels[j + 1];
      rod(out, leg(ax, az, y0), leg(bx, bz, y1), 0.04, STEEL, MT);
      rod(out, leg(bx, bz, y0), leg(ax, az, y1), 0.04, STEEL, MT);
      rod(out, leg(ax, az, y1), leg(bx, bz, y1), 0.05, STEEL, MT);
    }
  }
  for (int j = 0; j + 1 < 6; j++) rod(out, {(j % 2) ? 0.5 : -0.5, levels[j], 0}, {(j % 2) ? -0.5 : 0.5, levels[j + 1], 0}, 0.12, STEEL, MT);
  box(out, 0, P + 0.1, 0, 2.1, 0.12, 2.1, STEEL, MT);
  for (double s : {-1.0, 1.0}) {
    box(out, 0, P + 1.15, s * 2.08, 2.1, 0.04, 0.04, STEEL, MT); box(out, s * 2.08, P + 1.15, 0, 0.04, 0.04, 2.1, STEEL, MT);
    box(out, 0, P + 0.7, s * 2.08, 2.1, 0.02, 0.02, STEEL, MT); box(out, s * 2.08, P + 0.7, 0, 0.02, 0.02, 2.1, STEEL, MT);
  }
  for (const auto& c : corners) box(out, c[0] * 2.08, P + 0.65, c[1] * 2.08, 0.04, 0.55, 0.04, STEEL, MT);
  const double C0 = P + 0.2, C1 = P + 2.6;
  box(out, 0, C0 + 0.45, 0, 1.4, 0.45, 1.4, CAB, MT);
  box(out, 0, (C0 + 0.9 + C1) / 2, 0, 1.36, (C1 - C0 - 0.9) / 2, 1.36, DARK, GL);
  for (const auto& c : corners) box(out, c[0] * 1.38, (C0 + 0.9 + C1) / 2, c[1] * 1.38, 0.06, (C1 - C0 - 0.9) / 2, 0.06, CAB, MT);
  box(out, 0, C1 + 0.06, 0, 1.75, 0.08, 1.75, ROOF, TL);
  prism(out, 0, 0, C1 + 0.12, C1 + 1.25, 2.4, 4, ROOF, TL, 0.06);
  box(out, 0, C1 + 1.55, 0, 0.04, 0.35, 0.04, STEEL, MT);
  box(out, 0, C1 + 1.95, 0, 0.12, 0.06, 0.12, STEEL, MT);
}

// notable.ts:9206
inline void alcatrazBuilding64(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM{0.73, 0.72, 0.67}, STAIN{0.6, 0.59, 0.54}, DARK{0.14, 0.15, 0.16};
  const Rgb RAIL{0.66, 0.56, 0.3}, GREEN{0.24, 0.33, 0.25}, ROOF{0.42, 0.41, 0.39}, IRON{0.2, 0.2, 0.21};
  const double CN = surfaceTag("concrete"), GL = surfaceTag("glass"), MT = surfaceTag("metal"), TL = surfaceTag("tile");
  const Ring ring = ringOf(fit);
  const double G = 5.2, D2 = 8.8, EAVE = 15.6;
  walls(out, ring, 0, G, STAIN, CN);
  walls(out, ring, G, EAVE, CREAM, CN);
  walls(out, ecInset(ring, -0.6), EAVE - 0.05, EAVE + 0.3, ROOF, CN);
  capPolygonWithHoles(out, {ecInset(ring, -0.6)}, EAVE + 0.3, ROOF, MT);
  capPolygonWithHoles(out, {ecInset(ring, 3)}, EAVE + 1.3, ROOF, MT);
  walls(out, ecInset(ring, 3), EAVE + 0.3, EAVE + 1.3, ROOF, MT);
  int fi = 0; double best = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z); const double nz = -(b.x - a.x) / jsOr1(L);
    if (L > 20 && nz * L < best) { best = nz * L; fi = (int)i; }
  }
  auto beam = [&](const V3& p, const V3& q, double r, const Rgb& c) { rod(out, p, q, r, c, CN); };
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 4) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = std::atan2(nx, nz);
    auto at = [&](double u, double y, double o) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    const bool front = (int)i == fi;
    const double uPier = tx >= 0 ? L * 0.55 : L * 0.45;
    const double n = std::floor(L / 3.3);
    for (int k = 0; k < n; k++) {
      const double u = (k + 0.5) * (L / n);
      if (front && std::fabs(u - uPier) < 3.6) continue;
      for (double y : {6.9, 10.5, 13.9}) { const V3 c = at(u, y, 0.04); boxAlong(out, c[0], c[1], c[2], 0.5, 0.85, 0.04, h, DARK, GL); }
      if (k % 3 == 1) { const V3 c = at(u, 2.4, 0.04); boxAlong(out, c[0], c[1], c[2], 0.55, 0.8, 0.04, h, DARK, GL); }
    }
    if (!front) continue;
    const double DEP = 2.6, u0 = 1.2, u1 = L - 1.2;
    const double spans[2][2] = {{u0, uPier - 3.4}, {uPier + 3.4, u1}};
    for (const auto& sp : spans) {
      const double s0 = sp[0], s1 = sp[1];
      if (s1 - s0 < 2) continue;
      const double m = (s0 + s1) / 2, hw = (s1 - s0) / 2;
      for (double y : {G, D2}) {
        const V3 c = at(m, y + 0.15, DEP / 2); boxAlong(out, c[0], c[1], c[2], hw, 0.18, DEP / 2, h, CREAM, CN);
        const V3 r = at(m, y + 1.25, DEP - 0.05); boxAlong(out, r[0], r[1], r[2], hw, 0.05, 0.05, h, RAIL, MT);
        const V3 r2 = at(m, y + 0.75, DEP - 0.05); boxAlong(out, r2[0], r2[1], r2[2], hw, 0.03, 0.03, h, RAIL, MT);
      }
      const double np = jsMax(1, jsRound((s1 - s0) / 3.1));
      for (int k = 0; k <= np; k++) {
        const double u = s0 + k * ((s1 - s0) / np);
        const V3 c = at(u, (G + D2) / 2 + 0.15, DEP - 0.2); boxAlong(out, c[0], c[1], c[2], 0.16, (D2 - G) / 2, 0.16, h, CREAM, CN);
        beam(at(u, 2.6, 0.05), at(u, G, DEP - 0.25), 0.11, CREAM);
      }
    }
    const V3 pc = at(uPier, 4.0, 0.9); boxAlong(out, pc[0], pc[1], pc[2], 3.1, 4.0, 0.9, h, CREAM, CN);
    const V3 bc = at(uPier, 4.3, 1.82); boxAlong(out, bc[0], bc[1], bc[2], 1.5, 1.35, 0.04, h, Rgb{0.88, 0.87, 0.83}, 0);
    const double ph = jsAtan2(nx, nz);  // :9261
    struct PL { const char* t; double y; Rgb c; };
    const PL lines[5] = {{"UNITED STATES", 5.25, Rgb{0.6, 0.12, 0.1}}, {"PENITENTIARY", 4.8, Rgb{0.6, 0.12, 0.1}}, {"ALCATRAZ ISLAND", 4.25, DARK}, {"ONLY GOVERNMENT BOATS PERMITTED", 3.85, DARK}, {"NO ONE ALLOWED ASHORE", 3.5, DARK}};  // :9262
    for (const PL& l : lines) {  // :9264
      const std::string t = l.t;
      const V3 sp = at(uPier, l.y, 1.88);  // :9265
      SignSpec ss; ss.type = "flat"; ss.text = t; ss.h = t.size() > 16 ? 0.14 : 0.3; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = l.c; ss.lit = "none"; if (t.size() > 16) ss.w = 2.6;
      sign(out, ss, signPoint(sp[0], sp[1], sp[2], ph));  // :9269
    }
    for (int wi = 0; wi < 2; wi++) {  // :9272
      const std::string t = wi == 0 ? "INDIANS" : "WELCOME"; const double y = wi == 0 ? 7.2 : 6.35;
      const V3 sp = at(uPier, y, 1.82);  // :9273
      SignSpec ss; ss.type = "flat"; ss.text = t; ss.h = 0.6; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.66, 0.16, 0.12}; ss.lit = "none";
      sign(out, ss, signPoint(sp[0], sp[1], sp[2], ph));  // :9274
    }
    for (double f : {0.3, 0.78}) {
      const double u = L * f;
      for (double y : {D2 + 3.4, D2 + 6.7}) {
        const V3 c = at(u, y, 0.6); boxAlong(out, c[0], c[1], c[2], 1.6, 0.05, 0.6, h, IRON, MT);
        const V3 r = at(u, y + 0.9, 1.18); boxAlong(out, r[0], r[1], r[2], 1.6, 0.03, 0.03, h, IRON, MT);
      }
      beam(at(u - 1.2, D2 + 1.25, 0.9), at(u + 1.2, D2 + 3.4, 0.9), 0.06, IRON);
      beam(at(u + 1.2, D2 + 3.4, 0.9), at(u - 1.2, D2 + 6.7, 0.9), 0.06, IRON);
    }
    const double pav[2][2] = {{uPier - 13, uPier - 3.2}, {uPier + 3.2, uPier + 12}};
    for (const auto& pp : pav) {
      const double q0 = jsMax(1, pp[0]), q1 = jsMin(L - 1, pp[1]);
      if (q1 - q0 < 3) continue;
      const double m = (q0 + q1) / 2, hw = (q1 - q0) / 2;
      const V3 c = at(m, 1.7, 2.7);
      boxAlong(out, c[0], c[1], c[2], hw, 1.7, 2.7, h, Rgb{0.82, 0.8, 0.74}, CN);
      out.quad({{at(q0 - 0.3, 3.4, 5.7), at(q1 + 0.3, 3.4, 5.7), at(q1 - 1.2, 4.9, 2.9), at(q0 + 1.2, 4.9, 2.9)}}, V3{nx, 1.5, nz}, UVN, GREEN, TL);
      out.quad({{at(q0 + 1.2, 4.9, 2.9), at(q1 - 1.2, 4.9, 2.9), at(q1 + 0.3, 3.4, -0.1), at(q0 - 0.3, 3.4, -0.1)}}, V3{-nx, 1.5, -nz}, UVN, GREEN, TL);
      const double EO[2][2] = {{q0, -1}, {q1, 1}};
      for (const auto& eo : EO) {
        const double e = eo[0], o = eo[1];
        out.quad({{at(e + o * 0.3, 3.4, o > 0 ? 5.7 : -0.1), at(e + o * 0.3, 3.4, o > 0 ? -0.1 : 5.7), at(e - o * 1.2, 4.9, 2.9), at(e - o * 1.2, 4.9, 2.9)}}, V3{tx * o, 1.5, tz * o}, UVN, GREEN, TL);
      }
      for (double u = q0 + 1.2; u < q1 - 0.8; u += 1.6) { const V3 w = at(u, 1.9, 5.42); boxAlong(out, w[0], w[1], w[2], 0.6, 1.1, 0.03, h, DARK, GL); }
    }
  }
}

// notable.ts:9324
inline void franklinSchool_1430_Scott(MeshBuilder& out, const Fit& fit) {
  const Rgb BRICK{0.56, 0.46, 0.33}, BASE{0.74, 0.71, 0.64}, TC{0.66, 0.57, 0.42};
  const Rgb FRAME{0.2, 0.31, 0.48}, GLASS{0.15, 0.17, 0.2}, ROOF{0.42, 0.41, 0.4};
  const double BK = surfaceTag("brick"), CN = surfaceTag("concrete"), GL = surfaceTag("glass"), TT = surfaceTag("terracotta");
  const Ring ring = ringOf(fit);
  const double H = 14.8, G = 4.2;
  walls(out, ring, 0, 1.8, BASE, CN);
  walls(out, ring, 1.8, H, BRICK, BK);
  walls(out, ecInset(ring, -0.12), 12.7, 13.5, TC, TT);
  walls(out, ecInset(ring, -0.18), H - 0.5, H - 0.2, TC, TT);
  capPolygonWithHoles(out, {ring}, H, ROOF, CN);
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 5) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = std::atan2(nx, nz);
    auto at = [&](double u, double y, double o, double hw, double hh, double hd, const Rgb& c, double tag) {
      boxAlong(out, a.x + tx * u + nx * o, y, a.z + tz * u + nz * o, hw, hh, hd, h, c, tag);
    };
    auto flat = [&](double u, double y, double o, double hw, double hh, const Rgb& c, double tag) {
      auto P = [&](double du, double dy) -> V3 { return {a.x + tx * (u + du) + nx * o, y + dy, a.z + tz * (u + du) + nz * o}; };
      out.quad({{P(-hw, -hh), P(hw, -hh), P(hw, hh), P(-hw, hh)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    for (double u = 0.6; u < L - 0.4; u += 0.9) {
      flat(u, 13.1, 0.14, 0.18, 0.18, Rgb{0.58, 0.49, 0.35}, TT);
      flat(u, H - 0.6, 0.2, 0.12, 0.1, Rgb{0.52, 0.44, 0.32}, TT);
    }
    const double pitch = 2.1, n = jsMax(1, std::floor((L - 1.6) / pitch)), u0 = (L - n * pitch) / 2;
    for (int k = 0; k < n; k++) {
      const double u = u0 + (k + 0.5) * pitch;
      flat(u, 2.9, 0.03, 0.55, 0.7, GLASS, GL);
      const double YY[2][2] = {{G + 0.7, 8.2}, {8.9, 12.3}};
      for (const auto& yy : YY) {
        const double y0 = yy[0], y1 = yy[1];
        flat(u, (y0 + y1) / 2, 0.03, 0.82, (y1 - y0) / 2 + 0.08, FRAME, 0);
        flat(u, (y0 + y1) / 2, 0.05, 0.7, (y1 - y0) / 2, GLASS, GL);
        flat(u, (y0 + y1) / 2, 0.07, 0.035, (y1 - y0) / 2, FRAME, 0);
        flat(u, y0 + (y1 - y0) * 0.62, 0.07, 0.7, 0.035, FRAME, 0);
      }
      if (k % 2 == 1 && k < n - 1) {
        const double up = u + pitch / 2;
        for (double s : {-0.32, 0.32}) {
          at(up + s, (G + 12.7) / 2, 0.15, 0.22, (12.7 - G) / 2, 0.15, TC, TT);
          for (double f : {-0.08, 0.08}) flat(up + s + f, (G + 12.7) / 2, 0.31, 0.025, (12.7 - G) / 2 - 0.2, Rgb{0.5, 0.42, 0.3}, TT);
          at(up + s, 12.95, 0.22, 0.3, 0.4, 0.2, TC, TT);
        }
      }
    }
    if (L > 20) for (double u : {2.2, L - 2.2}) at(u, H + 0.35, -0.2, 2.2, 0.35, 0.2, BRICK, BK);
  }
}

// notable.ts:9390
inline void gguLaw_536_Mission(MeshBuilder& out, const Fit& fit) {
  const Rgb CONC{0.7, 0.69, 0.66}, WHITE{0.8, 0.79, 0.76}, BRICK{0.31, 0.14, 0.12};
  const Rgb GLASS{0.16, 0.19, 0.22}, PALE{0.42, 0.48, 0.52}, ROOF{0.45, 0.44, 0.42};
  const double CN = surfaceTag("concrete"), BK = surfaceTag("brick"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  const double G = 5.4, S = 3.85, NF = 5, H = G + NF * S;
  struct E { P2 a, b; double L, tx, tz, nx, nz, mx, mz; };
  std::vector<E> edges;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = jsOr1(std::hypot(b.x - a.x, b.z - a.z));
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L;
    edges.push_back({a, b, L, tx, tz, tz, -tx, (a.x + b.x) / 2, (a.z + b.z) / 2});
  }
  std::vector<const E*> front;
  for (const E& e : edges) if (e.nz < -0.85 && e.L > 3) front.push_back(&e);
  double zFront = INFINITY;
  for (const E* e : front) zFront = std::min(zFront, e->mz);
  std::vector<const E*> outer;
  for (const E* e : front) if (e->mz < zFront + 2) outer.push_back(e);
  std::stable_sort(outer.begin(), outer.end(), [](const E* p, const E* q) { return p->mx < q->mx; });
  std::vector<const E*> backs;
  for (const E* e : front) if (e->mz > zFront + 5) backs.push_back(e);
  std::stable_sort(backs.begin(), backs.end(), [](const E* p, const E* q) { return p->L > q->L; });
  const E* back = backs.empty() ? nullptr : backs[0];
  const E* west = outer.empty() ? nullptr : outer[0];
  const P2 corner = west ? (west->a.x < west->b.x ? west->a : west->b) : ring[0];
  auto kindOf = [&](const E* e) -> int {  // 0 frame, 1 bands, 2 entrance, 3 grid
    if (e == back) return 2;
    if (e == west) return 0;
    if (back && e->nx > 0.85 && e->mz > zFront && e->mz < back->mz && e->mx < back->mx) return 1;
    return 3;
  };
  const Ring inner = ecInset(ring, 1.0);
  walls(out, inner, 0, H, GLASS, GL);
  capPolygonWithHoles(out, {ring}, H, ROOF, CN);
  walls(out, ring, H - 0.6, H + 0.5, CONC, CN);
  P2 c{0, 0};
  if (fit.ring) { double sx = 0, sz = 0; for (const P2& q : ring) { sx += q.x; sz += q.z; } c = {sx / ring.size(), sz / ring.size()}; }
  box(out, c.x, H + 1.4, c.z, 6, 1.4, 4, CONC, CN);
  for (const E& e : edges) {
    if (e.L < 2.5) continue;
    const int kind = kindOf(&e);
    const double h = std::atan2(e.nx, e.nz);
    auto P = [&](double u, double y, double o) -> V3 { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; };
    auto flat = [&](double u0, double u1, double y0, double y1, double o, const Rgb& col, double tag) {
      out.quad({{P(u0, y0, o), P(u1, y0, o), P(u1, y1, o), P(u0, y1, o)}}, V3{e.nx, 0, e.nz}, UVN, col, tag);
    };
    auto slab = [&](double u0, double u1, double y0, double y1, double o0, double o1, const Rgb& col, double tag) {
      const double u = (u0 + u1) / 2, o = (o0 + o1) / 2; const V3 p = P(u, (y0 + y1) / 2, o);
      boxAlong(out, p[0], p[1], p[2], (u1 - u0) / 2, (y1 - y0) / 2, (o1 - o0) / 2, h, col, tag);
    };
    if (kind == 0) {
      for (int k = 0; k <= NF; k++) {
        const double y = G + k * S, o = -0.2 + 0.45 * k; const bool top = k == NF;
        slab(0, e.L, y - (top ? 1.0 : 0.5), y + 0.05, -1, o + (top ? 1.2 : 0), WHITE, CN);
        if (top) for (double u = 1.6; u < e.L - 1; u += 3.2) flat(u - 1.3, u + 1.3, y - 1.02, y - 1.0, -0.4, Rgb{0.58, 0.57, 0.54}, CN);
        if (k < NF) {
          const double y1 = y + S - 0.5, ob = o + 0.45;
          slab(0.3, e.L - 0.3, y + 0.05, y + 1.25, ob - 0.25, ob, BRICK, BK);
          flat(0.3, e.L - 0.3, y + 1.25, y1, ob - 0.9, GLASS, GL);
          slab(0, 0.45, y + 0.05, y1, -1, ob, WHITE, CN);
          slab(e.L - 0.45, e.L, y + 0.05, y1, -1, ob, WHITE, CN);
        }
      }
      flat(0.2, e.L - 0.2, 0.2, G - 0.5, -0.95, BRICK, BK);
      continue;
    }
    if (kind == 1) {
      for (int k = 0; k < NF; k++) {
        const double y = G + k * S, o = 0.1 + 0.3 * k;
        slab(0, e.L, y, y + 1.55, -1, o, BRICK, BK);
        slab(0, e.L, y + 1.55, y + 1.85, -1, o + 0.08, CONC, CN);
        flat(0, e.L, y + 1.85, y + S, -0.98, GLASS, GL);
      }
      slab(0, e.L, G - 1.6, G, -1, 0.1, BRICK, BK);
      flat(0, e.L, 0, G - 1.6, -0.98, GLASS, GL);
      for (double u = 3; u < e.L - 1; u += 6) slab(u - 0.3, u + 0.3, 0, G - 1.6, -0.9, -0.3, CONC, CN);
      continue;
    }
    for (int k = 0; k <= NF; k++) slab(0, e.L, G + k * S - 0.35, G + k * S + 0.25, -1, 0.05, CONC, CN);
    for (int k = 0; k < NF; k++) {
      flat(0, e.L, G + k * S + 0.25, G + (k + 1) * S - 0.35, -0.95, (k % 2) ? GLASS : PALE, GL);
      for (double u = 1.6; u < e.L - 0.4; u += 1.6) flat(u - 0.04, u + 0.04, G + k * S + 0.25, G + (k + 1) * S - 0.35, -0.9, CONC, CN);
    }
    if (kind == 2) {
      flat(0, e.L, 0, G - 1.2, -3.5, GLASS, GL);
      slab(0, e.L, G - 1.2, G - 0.35, -3.6, 0.05, CONC, CN);
      out.quad({{P(0, G - 0.35, 0.4), P(e.L, G - 0.35, 0.4), P(e.L, G + 1.0, -0.95), P(0, G + 1.0, -0.95)}}, V3{e.nx, 1, e.nz}, UVN, PALE, GL);
      for (double f : {0.3, 0.7}) { const V3 p = P(e.L * f, 0, -1.4); prism(out, p[0], p[2], 0, G - 1.2, 0.75, 12, CONC, CN); }
      const V3 gp = P(e.L / 2, G - 0.78, 0.1);  // :9474
      { SignSpec ss; ss.type = "flat"; ss.text = "GOLDEN GATE UNIVERSITY"; ss.h = 0.42; ss.w = jsMin(e.L - 1.5, 12); ss.face = "roman"; ss.colour = Rgb{0.33, 0.29, 0.24}; ss.tracking = 0.2; ss.lit = "none"; sign(out, ss, signPoint(gp[0], gp[1], gp[2], h)); }  // notable.ts:9476
    } else {
      flat(0, e.L, 0, G - 0.35, -0.95, GLASS, GL);
    }
  }
  const P2 turn = west ? (west->a.x < west->b.x ? west->b : west->a) : corner;
  prism(out, turn.x + 0.6, turn.z + 1.8, 0, H + 1.6, 3.1, 20, CONC, CN);
  for (int k = 1; k < 7; k++) prism(out, turn.x + 0.6, turn.z + 1.8, k * 3.6 - 0.03, k * 3.6 + 0.03, 3.13, 20, Rgb{0.6, 0.59, 0.56}, CN, 3.13, false);
  if (west && back) {
    const P2 in2 = back->a.x < back->b.x ? back->a : back->b; const double r = 3.2;
    const double cx = in2.x + r * 0.3, cz = in2.z - r * 0.3;
    for (int k = 0; k < NF; k++) {
      const double y = G + k * S, o = 0.1 + 0.3 * k;
      prism(out, cx, cz, y, y + 1.55, r + o, 16, BRICK, BK);
      prism(out, cx, cz, y + 1.55, y + 1.85, r + o + 0.08, 16, CONC, CN);
      prism(out, cx, cz, y + 1.85, y + S, r - 0.2, 16, GLASS, GL);
    }
  }
}

// notable.ts:9506
inline void irvingScottSchool_1060_Tennessee(MeshBuilder& out, const Fit& fit) {
  const Rgb CREAM{0.8, 0.74, 0.55}, TRIM{0.9, 0.88, 0.8}, GLASS{0.18, 0.2, 0.22}, ROOF{0.4, 0.39, 0.37};
  const double CB = surfaceTag("clapboard"), CN = surfaceTag("concrete"), GL = surfaceTag("glass");
  const Ring ring = ringOf(fit);
  const double B = 1.0, S1 = 4.6, E = B + 2 * S1;
  walls(out, ring, 0, B, Rgb{0.66, 0.62, 0.52}, CN);
  walls(out, ring, B, E, CREAM, CB);
  walls(out, ecInset(ring, -0.08), E - 0.9, E, TRIM, CB);
  walls(out, ecInset(ring, -0.75), E, E + 0.45, TRIM, CB);
  capPolygonWithHoles(out, {ecInset(ring, -0.75)}, E + 0.45, ROOF, CN);
  walls(out, ecInset(ring, -0.02), B + S1 - 0.1, B + S1 + 0.12, TRIM, CB);
  int fi = 0; double best = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z), nz = -(b.x - a.x) / jsOr1(L);
    if (L > 6 && nz * L < best) { best = nz * L; fi = (int)i; }
  }
  int side = -1; double sideL = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z), nz = -(b.x - a.x) / jsOr1(L);
    if ((int)i != fi && std::fabs(nz) < 0.4 && L > sideL) { sideL = L; side = (int)i; }
  }
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i], b = ring[(i + 1) % ring.size()];
    const double L = std::hypot(b.x - a.x, b.z - a.z);
    if (L < 3) continue;
    const double tx = (b.x - a.x) / L, tz = (b.z - a.z) / L, nx = tz, nz = -tx, h = std::atan2(nx, nz);
    auto P = [&](double u, double y, double o) -> V3 { return {a.x + tx * u + nx * o, y, a.z + tz * u + nz * o}; };
    auto flat = [&](double u0, double u1, double y0, double y1, double o, const Rgb& c, double tag) {
      out.quad({{P(u0, y0, o), P(u1, y0, o), P(u1, y1, o), P(u0, y1, o)}}, V3{nx, 0, nz}, UVN, c, tag);
    };
    auto blk = [&](double u, double y, double o, double hw, double hh, double hd, const Rgb& c, double tag) {
      const V3 p = P(u, y, o); boxAlong(out, p[0], p[1], p[2], hw, hh, hd, h, c, tag);
    };
    for (double u = 0.8; u < L - 0.5; u += 2.2) for (double d : {-0.18, 0.18}) blk(u + d, E - 0.2, 0.35, 0.06, 0.2, 0.35, TRIM, CB);
    if (L > 6) for (double u : {0.35, L - 0.35}) {
      blk(u, (B + E - 0.9) / 2, 0.08, 0.32, (E - 0.9 - B) / 2, 0.08, TRIM, CB);
      for (double d : {-0.14, 0.0, 0.14}) flat(u + d - 0.025, u + d + 0.025, B + 0.3, E - 1.1, 0.17, Rgb{0.72, 0.7, 0.63}, CB);
    }
    auto win = [&](double u, double y0, double w, double hgt) {
      flat(u - w / 2 - 0.1, u + w / 2 + 0.1, y0 - 0.12, y0 + hgt + 0.1, 0.03, TRIM, CB);
      flat(u - w / 2, u + w / 2, y0, y0 + hgt, 0.05, GLASS, GL);
      flat(u - w / 2 - 0.02, u + w / 2 + 0.02, y0 + hgt * 0.5 - 0.03, y0 + hgt * 0.5 + 0.03, 0.06, TRIM, CB);
      blk(u, y0 + hgt + 0.22, 0.12, w / 2 + 0.2, 0.08, 0.12, TRIM, CB);
    };
    if ((int)i == side) {
      for (double y0 : {B + 0.8, B + S1 + 0.6}) {
        for (int k = 0; k < 5; k++) win(L * 0.18 + k * 1.0, y0, 0.8, 3.0);
        for (double u = L * 0.18 + 6.5; u < L - 1.5; u += 2.6) win(u, y0 + 0.4, 0.9, 2.4);
      }
      const double s0 = L * 0.62, s1 = jsMin(L - 1, s0 + 6);
      out.quad({{P(s0, 0.2, 1.4), P(s1, B + S1, 1.4), P(s1, B + S1, 0.2), P(s0, 0.2, 0.2)}}, V3{0, 1, 0}, UVN, Rgb{0.72, 0.68, 0.55}, CB);
      for (double o : {0.2, 1.4}) for (double yy : {0.9}) {
        out.quad({{P(s0, 0.2 + yy, o), P(s1, B + S1 + yy, o), P(s1, B + S1 + yy + 0.06, o), P(s0, 0.2 + yy + 0.06, o)}}, V3{nx, 0, nz}, UVN, TRIM, CB);
      }
      blk(s1 + 0.6, B + S1, 0.7, 0.8, 0.08, 0.7, Rgb{0.72, 0.68, 0.55}, CB);
      for (double u : {s0 + 2, s0 + 4, s1}) blk(u, (B + S1) * (u - s0) / (s1 - s0) / 2, 1.4, 0.06, (B + S1) * (u - s0) / (s1 - s0) / 2, 0.06, TRIM, CB);
      continue;
    }
    const double n = jsMax(1, std::floor(L / 2.6)), du = L / n;
    for (int k = 0; k < n; k++) {
      const double u = (k + 0.5) * du;
      if (u < 1 || u > L - 1) continue;
      if ((int)i == fi && std::fabs(u - L / 2) < 1.3) continue;
      for (double y0 : {B + 0.9, B + S1 + 0.7}) win(u, y0, 0.9, 2.6);
    }
    if ((int)i == fi) {
      flat(L / 2 - 0.8, L / 2 + 0.8, B, B + 2.6, 0.05, Rgb{0.35, 0.3, 0.24}, 0);
      blk(L / 2, B + 3.1, 1.6, 2.4, 0.15, 1.6, TRIM, CB);
      for (double u : {L / 2 - 2.2, L / 2 + 2.2}) for (double o : {0.4, 3.0}) blk(u, (B + 3) / 2, o, 0.1, (B + 3) / 2, 0.1, TRIM, CB);
    }
  }
}

inline bool has(const std::string& key) {
  static const char* const K[] = {"hillsBrosRoofSign", "alcatrazDockTower", "alcatrazBuilding64", "franklinSchool_1430_Scott", "gguLaw_536_Mission", "irvingScottSchool_1060_Tennessee"};
  for (const char* k : K) if (key == k) return true;
  return false;
}
inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "hillsBrosRoofSign") hillsBrosRoofSign(out, fit);
  else if (key == "alcatrazDockTower") alcatrazDockTower(out, fit);
  else if (key == "alcatrazBuilding64") alcatrazBuilding64(out, fit);
  else if (key == "franklinSchool_1430_Scott") franklinSchool_1430_Scott(out, fit);
  else if (key == "gguLaw_536_Mission") gguLaw_536_Mission(out, fit);
  else if (key == "irvingScottSchool_1060_Tennessee") irvingScottSchool_1060_Tennessee(out, fit);
  else return false;
  return true;
}

}  // namespace sf_notable_c_ts
}  // namespace geo
