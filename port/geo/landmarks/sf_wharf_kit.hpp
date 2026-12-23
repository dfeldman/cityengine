// landmarks/sf/wharf-carnival.ts helpers (add/sub/cross/norm/tube/ellipse/lozenge/crab/horse) and wharf-loud.ts (the loud kit).
// Line-by-line; `// file.ts:N` tags. sign() is a documented no-op (signage.hpp): signAt() and every sign() call are kept as
// no-op stubs / left as comments. Namespace sf_wharf_kit keeps the TS names clear of geo::tube, geo::slab, geo::norm etc.;
// consumers pull names in with using-declarations.
#pragma once
#include "sf_philharmonik_picture.hpp"
#include <cstdio>
#include <cstdlib>
#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <vector>
#include "models.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_wharf_kit {

using Edge = EdgeAt;

// wharf-carnival.ts:24-30
inline V3 add(const V3& a, const V3& b, double k = 1) { return {a[0] + b[0] * k, a[1] + b[1] * k, a[2] + b[2] * k}; }
inline V3 sub(const V3& a, const V3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline V3 cross(const V3& a, const V3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
inline V3 norm(const V3& a) { const double l = jsOr1(jsHypot({a[0], a[1], a[2]})); return {a[0] / l, a[1] / l, a[2] / l}; }
inline V3 neg(const V3& a) { return {-a[0], -a[1], -a[2]}; }
inline V3 mix(const V3& u, const V3& v, double a, double b) { return {u[0] * a + v[0] * b, u[1] * a + v[1] * b, u[2] * a + v[2] * b}; }

// wharf-carnival.ts:32 a round bar from p0 to p1, radius r (r1 at the far end), `sides` sided, capped
inline void tube(MeshBuilder& out, const V3& p0, const V3& p1, double r, int sides, const Rgb& c, double tag, std::optional<double> r1o = std::nullopt) {
  const double r1 = r1o ? *r1o : r;
  const V3 d = norm(sub(p1, p0));  // :33
  const V3 s = norm(cross(d, std::fabs(d[1]) > 0.9 ? V3{1, 0, 0} : V3{0, 1, 0}));  // :34
  const V3 t = cross(d, s);  // :35
  auto at = [&](const V3& p, double rr, double a) -> V3 { return add(add(p, s, jsCos(a) * rr), t, jsSin(a) * rr); };  // :36
  for (int i = 0; i < sides; i++) {  // :37
    const double a0 = ((double)i / sides) * M_PI * 2, a1 = (((double)i + 1) / sides) * M_PI * 2, am = (a0 + a1) / 2;
    out.quad({{at(p0, r, a0), at(p0, r, a1), at(p1, r1, a1), at(p1, r1, a0)}}, mix(s, t, jsCos(am), jsSin(am)), UVQ, c, tag);
  }
  const std::array<std::array<double, 3>, 2> ends = {{{0, r, -1}, {1, r1, 1}}};  // :41
  for (const auto& e : ends) {
    const V3& p = e[0] == 0 ? p0 : p1;
    const double rr = e[1], sg = e[2];
    if (rr < 0.005) continue;  // :42
    for (int i = 1; i + 1 < sides; i++) {  // :43
      out.quad({{at(p, rr, 0), at(p, rr, ((double)i / sides) * M_PI * 2), at(p, rr, (((double)i + 1) / sides) * M_PI * 2), at(p, rr, (((double)i + 1) / sides) * M_PI * 2)}},
               {d[0] * sg, d[1] * sg, d[2] * sg}, UVQ, c, tag);
    }
  }
}

// wharf-carnival.ts:51 a flat ellipse in the plane (u, v) about `centre`, facing n, radii ru along u and rv along v
inline void ellipse(MeshBuilder& out, const V3& centre, const V3& u, const V3& v, const V3& n, double ru, double rv, int sides, const Rgb& c, double tag) {
  auto P = [&](int k) -> V3 { const double a = ((double)k / sides) * M_PI * 2; return add(add(centre, u, jsCos(a) * ru), v, jsSin(a) * rv); };  // :52
  for (int i = 1; i + 1 < sides; i++) out.quad({{P(0), P(i), P(i + 1), P(i + 1)}}, n, UVQ, c, tag);  // :53
}

// wharf-carnival.ts:57 an ellipse with thickness: the crab's body, a hub
inline void lozenge(MeshBuilder& out, const V3& centre, const V3& u, const V3& v, const V3& n, double ru, double rv, double th, const Rgb& c, double tag, int sides = 20) {
  ellipse(out, add(centre, n, th / 2), u, v, n, ru, rv, sides, c, tag);  // :58
  ellipse(out, add(centre, n, -th / 2), u, v, neg(n), ru, rv, sides, c, tag);  // :59
  for (int i = 0; i < sides; i++) {  // :60
    const double a0 = ((double)i / sides) * M_PI * 2, a1 = (((double)i + 1) / sides) * M_PI * 2, am = (a0 + a1) / 2;
    auto P = [&](double a, double s) -> V3 { return add(add(add(centre, u, jsCos(a) * ru), v, jsSin(a) * rv), n, (s * th) / 2); };  // :62
    out.quad({{P(a0, -1), P(a1, -1), P(a1, 1), P(a0, 1)}}, mix(u, v, jsCos(am), jsSin(am)), UVQ, c, tag);  // :63
  }
}

// wharf-carnival.ts:72 A DUNGENESS CRAB, flat-on in the plane (u right, v up, n out of it), `s` across
inline void crab(MeshBuilder& out, const V3& centre, const V3& u, const V3& v, const V3& n, double s, const Rgb& shell, const Rgb& dark, double tag) {
  auto at = [&](double a, double b, double d = 0) -> V3 { return add(add(add(centre, u, a * s), v, b * s), n, d * s); };  // :73
  const double leg = s * 0.06;  // :74
  for (double side : {-1.0, 1.0}) {  // :75
    for (int k = 0; k < 4; k++) {  // :76
      const double y = 0.04 - k * 0.1;  // :77
      const V3 hip = at(side * 0.34, y, 0.04), knee = at(side * (0.6 + k * 0.03), y + 0.07 - k * 0.025, 0.04), foot = at(side * (0.76 + k * 0.02), y - 0.16 - k * 0.04, 0.04);  // :78
      tube(out, hip, knee, leg, 5, shell, tag, leg * 0.85);  // :79
      tube(out, knee, foot, leg * 0.85, 5, shell, tag, leg * 0.25);  // :80
    }
    const V3 shoulder = at(side * 0.28, 0.18, 0.05), elbow = at(side * 0.5, 0.38, 0.05), wrist = at(side * 0.38, 0.56, 0.05);  // :82
    tube(out, shoulder, elbow, s * 0.075, 6, shell, tag);  // :83
    tube(out, elbow, wrist, s * 0.075, 6, shell, tag);  // :84
    lozenge(out, at(side * 0.3, 0.66, 0.05), u, v, n, s * 0.13, s * 0.17, s * 0.08, shell, tag, 14);  // :85
    tube(out, at(side * 0.25, 0.75, 0.07), at(side * 0.15, 0.86, 0.07), s * 0.032, 5, dark, tag, s * 0.01);  // :86
    tube(out, at(side * 0.36, 0.77, 0.07), at(side * 0.23, 0.92, 0.07), s * 0.038, 5, shell, tag, s * 0.01);  // :87
  }
  lozenge(out, at(0, -0.02, 0.06), u, v, n, s * 0.46, s * 0.31, s * 0.12, shell, tag, 24);  // :89
  lozenge(out, at(0, 0.03, 0.12), u, v, n, s * 0.28, s * 0.14, s * 0.02, dark, tag, 18);  // :90
  for (double side : {-1.0, 1.0}) tube(out, at(side * 0.07, 0.22, 0.09), at(side * 0.09, 0.3, 0.11), s * 0.016, 5, dark, tag, s * 0.026);  // :91
}

// ---- wharf-loud.ts ----
inline const Rgb LWARM{1.0, 0.86, 0.55}, LWHITE{0.96, 0.96, 0.94}, LSTEEL{0.32, 0.33, 0.35}, LIRON{0.1, 0.1, 0.11};  // wharf-loud.ts:19

// wharf-loud.ts:22
inline const std::array<Rgb, 10>& HOODIE() {
  static const std::array<Rgb, 10> H = {{
    {0.75, 0.1, 0.12}, {0.1, 0.1, 0.12}, {0.12, 0.22, 0.5}, {0.55, 0.57, 0.6}, {0.95, 0.45, 0.1}, {0.1, 0.45, 0.3},
    {0.95, 0.55, 0.7}, {0.45, 0.2, 0.55}, {0.96, 0.96, 0.94}, {0.95, 0.78, 0.15},
  }};
  return H;
}

// wharf-loud.ts:28 a point `u` along edge `e`, `y` up, `o` out from the wall (negative: inside)
inline V3 on(const Edge& e, double u, double y, double o = 0) { return {e.a.x + e.tx * u + e.nx * o, y, e.a.z + e.tz * u + e.nz * o}; }

// wharf-loud.ts:31 a box squared to edge `e`
inline void slab(MeshBuilder& out, const Edge& e, double u, double o, double y0, double w, double h, double d, const Rgb& c, double tag) {
  const V3 p = on(e, u, y0 + h / 2, o);
  boxAlong(out, p[0], p[1], p[2], w / 2, h / 2, d / 2, e.heading, c, tag);
}

// wharf-loud.ts:37 one quad facing out of edge `e`
inline void panel(MeshBuilder& out, const Edge& e, double u, double o, double y0, double w, double h, const Rgb& c, double tag) {
  out.quad({{on(e, u - w / 2, y0, o), on(e, u + w / 2, y0, o), on(e, u + w / 2, y0 + h, o), on(e, u - w / 2, y0 + h, o)}}, {e.nx, 0, e.nz}, UVQ, c, tag);
}

// compact builder for the TS `{ type: 'flat', text, h, w, face, weight, colour, lit }` literals (empty string / nullopt = absent)
inline SignSpec sgF(const std::string& text, double h, std::optional<double> w, const char* face, const char* weight, const Rgb& colour, const char* lit) {
  SignSpec s; s.type = "flat"; s.text = text; s.h = h; s.w = w; s.face = face; s.weight = weight; s.colour = colour; s.lit = lit;
  return s;
}

// wharf-loud.ts:44 signAt: a flat sign on edge `e`, its centre `u` along it, `y` up, `o` out
inline void signAt(MeshBuilder& out, const Edge& e, double u, double y, double o, const SignSpec& spec);

// wharf-loud.ts:49 a row of lit bulbs from p0 to p1, each two crossed quads
inline void bulbLine(MeshBuilder& out, const V3& p0, const V3& p1, double step, double s = 0.06, const Rgb& c = LWARM) {
  const double L = jsHypot({p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]});  // :50
  const double n = jsMax(1, jsRound(L / step));  // :51
  for (int k = 0; k <= (int)n; k++) {  // :52
    const double t = k / n;
    const double x = p0[0] + (p1[0] - p0[0]) * t, y = p0[1] + (p1[1] - p0[1]) * t, z = p0[2] + (p1[2] - p0[2]) * t;  // :54
    out.quad({{{x - s, y - s, z}, {x + s, y - s, z}, {x + s, y + s, z}, {x - s, y + s, z}}}, {0, 0, 1}, UVQ, c, EMIT);  // :55
    out.quad({{{x, y - s, z - s}, {x, y - s, z + s}, {x, y + s, z + s}, {x, y + s, z - s}}}, {1, 0, 0}, UVQ, c, EMIT);  // :56
  }
}

struct Billboard {  // wharf-loud.ts:61
  Rgb bg{0, 0, 0};
  std::string text;
  Rgb ink{0, 0, 0};
  std::optional<std::string> face;
  std::optional<std::string> sub;
  std::optional<Rgb> subInk;
  std::optional<Rgb> block;
  bool portrait = false;
  const char* picture = nullptr; int pictureN = 0;   // (port) n x n colours in hex, on the board's right end instead of the block
};

// wharf-loud.ts:90 A ROOFTOP BILLBOARD on a steel frame
inline void billboard(MeshBuilder& out, const Edge& e, double u, double o, double y, double w, double h, double lift, const Billboard& b) {
  const double MT = surfaceTag("metal");  // :16 (module const)
  const double y0 = y + lift;  // :91
  for (double s : {-0.32, 0.32}) {  // :93
    slab(out, e, u + s * w, o - 0.25, y, 0.25, lift + h * 0.9, 0.25, LSTEEL, MT);  // :94
    tube(out, on(e, u + s * w, y0 + h * 0.6, o - 0.3), on(e, u + s * w, y + 0.05, o - 0.3 - lift - 1.2), 0.06, 4, LSTEEL, MT);  // :95
    slab(out, e, u + s * w, o - 0.3 - (lift + 1.2) / 2, y, 0.4, 0.15, lift + 1.4, LSTEEL, MT);  // :96
  }
  for (int k = 0; k < 3; k++) slab(out, e, u, o - 0.3, y0 + 0.4 + k * (h - 0.8) / 2, w * 0.9, 0.12, 0.12, LSTEEL, MT);  // :98
  slab(out, e, u, o, y0, w + 0.3, h + 0.3, 0.3, {0.07, 0.07, 0.08}, MT);  // :100
  panel(out, e, u, o + 0.22, y0 + 0.15, w, h, b.bg, MT);  // :101
  if (b.picture) {   // (port) one sheet, a colour a corner
    const bool turned = e.tx * e.nz - e.tz * e.nx > 0;   // (the front as MeshBuilder::quad takes it: where the cross product looks away)
    const int n = b.pictureN; const uint32_t base = (uint32_t)(out.positions.size() / 3); const auto hex = [](char c) { return (c <= '9' ? c - '0' : c - 'a' + 10) / 15.0; };
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
      const V3 q = on(e, u + w / 2 - h + h * i / (n - 1), y0 + 0.15 + h - h * j / (n - 1), o + 0.26); const char* c = b.picture + (j * n + i) * 3;
      out.positions.insert(out.positions.end(), {q[0], q[1], q[2]}); out.normals.insert(out.normals.end(), {e.nx, 0, e.nz}); out.uvs.insert(out.uvs.end(), {(double)i / n, (double)j / n});
      for (int k = 0; k < 3; k++) out.colors.push_back(hex(c[k])); out.colors.push_back(MT);
      if (i && j) { const uint32_t v = base + (uint32_t)(j * n + i), a = v - 1, d = v - (uint32_t)n, f = d - 1; if (turned) out.indices.insert(out.indices.end(), {v, a, d, d, a, f}); else out.indices.insert(out.indices.end(), {v, d, a, d, f, a}); }
    }
    if (std::getenv("GP_AFFICHELOG")) { const V3 q = on(e, u, y0 + h / 2, o); std::fprintf(stderr, "AFFICHE picture %.2f,%.2f,%.2f n=%.2f,%.2f\n", q[0], q[1], q[2], e.nx, e.nz); }
  }
  if (b.block) {  // :102
    const double bw = b.portrait ? jsMin(w * 0.32, h * 0.9) : w * 0.12;  // :103
    panel(out, e, u + w / 2 - bw / 2, o + 0.26, y0 + 0.15, bw, h, *b.block, MT);  // :104
    if (b.portrait) {  // :105
      const V3 c = on(e, u + w / 2 - bw / 2, y0 + 0.15 + h * 0.5, o + 0.29);  // :107
      const V3 T{e.tx, 0, e.tz}, Y{0, 1, 0}, N{e.nx, 0, e.nz};  // :108
      ellipse(out, {c[0], c[1] + h * 0.12, c[2]}, T, Y, N, bw * 0.34, h * 0.36, 12, {0.15, 0.1, 0.08}, MT);  // :109
      ellipse(out, {c[0] + e.nx * 0.03, c[1] - h * 0.02, c[2] + e.nz * 0.03}, T, Y, N, bw * 0.27, h * 0.32, 12, {0.93, 0.72, 0.58}, MT);  // :110
      for (double s : {-1.0, 1.0}) ellipse(out, {c[0] + e.tx * s * bw * 0.11 + e.nx * 0.06, c[1] + h * 0.04, c[2] + e.tz * s * bw * 0.11 + e.nz * 0.06}, T, Y, N, bw * 0.045, h * 0.035, 6, {0.08, 0.08, 0.1}, MT);  // :111
      ellipse(out, {c[0] + e.nx * 0.06, c[1] - h * 0.17, c[2] + e.nz * 0.06}, T, Y, N, bw * 0.09, h * 0.035, 6, {0.75, 0.2, 0.25}, MT);  // :112
    }
  }
  const double tw = b.picture ? w - h - 0.5 : b.portrait ? w * 0.62 : w - 0.8, tu = b.picture ? u - h / 2 : b.portrait ? u - w * 0.17 : u;   // (port: beside the square picture, not under it)  // :107
  {
    SignSpec ss; ss.type = "flat"; ss.text = b.text; ss.h = h * (b.sub ? 0.32 : 0.45); ss.w = tw; ss.face = b.face ? *b.face : "block"; ss.weight = "bold"; ss.colour = b.ink; ss.lit = "front";  // :109
    signAt(out, e, tu, y0 + 0.15 + h * (b.sub ? 0.62 : 0.5), o + 0.3, ss);
  }
  if (b.sub) {  // :110
    SignSpec ss; ss.type = "flat"; ss.text = *b.sub; ss.h = h * 0.11; ss.w = tw; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = b.subInk ? *b.subInk : b.ink; ss.lit = "front";
    signAt(out, e, tu, y0 + 0.15 + h * 0.22, o + 0.3, ss);
  }
  slab(out, e, u, o + 0.55, y0 - 0.1, w + 0.2, 0.08, 0.9, {0.25, 0.26, 0.28}, MT);  // :119
  slab(out, e, u, o + 0.95, y0 + 0.75, w + 0.2, 0.05, 0.05, LSTEEL, MT);  // :120
  for (int k = 0; k < 4; k++) {  // :121
    const double lu = u - w / 2 + (k + 0.5) * (w / 4);
    tube(out, on(e, lu, y0 - 0.05, o + 0.9), on(e, lu, y0 + 0.5, o + 1.8), 0.03, 3, LIRON, MT);  // :123
    const V3 p = on(e, lu, y0 + 0.55, o + 1.85);  // :124
    boxAlong(out, p[0], p[1], p[2], 0.22, 0.08, 0.14, e.heading, LIRON, MT);  // :125
    panel(out, e, lu, o + 1.95, y0 + 0.5, 0.36, 0.08, LWARM, EMIT);  // :126
  }
}

// wharf-loud.ts:136 A VERTICAL BLADE SIGN square off the wall at `u`
inline void blade(MeshBuilder& out, const Edge& e, double u, double y, double bh, const Rgb& c, const std::string& text, const Rgb& ink, bool bulbs = false, double bw = 0.95, const std::string& face = "block") {
  const double MT = surfaceTag("metal");
  const double o = 0.35 + bw / 2;  // :137
  const V3 p = on(e, u, y + bh / 2, o);
  const double hd = e.heading + M_PI / 2;  // :138
  boxAlong(out, p[0], p[1], p[2], bw / 2, bh / 2, 0.14, hd, c, MT);  // :139
  for (double k : {0.15, 0.85}) tube(out, on(e, u, y + bh * k, 0.02), on(e, u, y + bh * k, 0.4), 0.035, 4, LIRON, MT);  // :140
  for (const double sd : {1.0, -1.0}) {  // :141
    const double h2 = hd + (sd > 0 ? 0 : SIGN_PI);
    SignSpec ss; ss.type = "flat"; ss.text = text; ss.h = jsMin(bw * 0.62, (bh * 0.85) / jsMax(1, (double)text.size()) * 0.78); ss.w = bw * 0.8; ss.face = face; ss.weight = "bold"; ss.colour = ink; ss.lit = "self"; ss.vertical = true;  // :143
    sign(out, ss, signPoint(p[0] + jsSin(h2) * 0.15, p[1], p[2] + jsCos(h2) * 0.15, h2));
  }
  if (bulbs) bulbLine(out, on(e, u, y + 0.1, o + bw / 2 + 0.03), on(e, u, y + bh - 0.1, o + bw / 2 + 0.03), 0.3, 0.05);  // :146
}

// wharf-loud.ts:150 a SALE PLACARD flat on a pier or window
inline void placard(MeshBuilder& out, const Edge& e, double u, double y, double o, double w, double h, const Rgb& c, const std::string& text, const Rgb& ink, const std::string& sub = "") {
  const double MT = surfaceTag("metal");
  panel(out, e, u, o, y, w, h, c, MT);  // :151
  {  // :152
    SignSpec ss; ss.type = "flat"; ss.text = text; ss.h = h * (!sub.empty() ? 0.34 : 0.48); ss.w = w * 0.88; ss.face = "block"; ss.colour = ink; ss.lit = "none";
    signAt(out, e, u, y + h * (!sub.empty() ? 0.6 : 0.5), o + 0.02, ss);
  }
  if (!sub.empty()) {  // :153
    SignSpec ss; ss.type = "flat"; ss.text = sub; ss.h = h * 0.15; ss.w = w * 0.85; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = ink; ss.lit = "none";
    signAt(out, e, u, y + h * 0.2, o + 0.02, ss);
  }
}

// wharf-loud.ts:157 an A-FRAME pavement board `o` out from the wall
inline void aFrame(MeshBuilder& out, const Edge& e, double u, double o, double y, const Rgb& c, const std::string& text, const Rgb& ink) {
  const double WT = surfaceTag("clapboard");
  const V3 top = on(e, u, y + 1.05, o), N{e.nx, 0, e.nz};  // :158
  for (double s : {1.0, -1.0}) {  // :159
    const V3 a = on(e, u - 0.32, y, o + s * 0.28), b = on(e, u + 0.32, y, o + s * 0.28);  // :160
    const V3 c2{top[0] + e.tx * 0.32, top[1], top[2] + e.tz * 0.32}, d2{top[0] - e.tx * 0.32, top[1], top[2] - e.tz * 0.32};  // :161
    out.quad(s > 0 ? std::array<V3, 4>{a, b, c2, d2} : std::array<V3, 4>{b, a, d2, c2}, {N[0] * s, 0.25, N[2] * s}, UVQ, c, WT);  // :162
  }
  {  // :164
    const V3 m = on(e, u, y + 0.58, o + 0.15);
    SignSpec ss; ss.type = "flat"; ss.text = text; ss.h = 0.13; ss.w = 0.52; ss.face = "block"; ss.colour = ink; ss.lit = "none";  // :165
    sign(out, ss, signPoint(m[0], m[1], m[2], e.heading));
  }
}

// wharf-loud.ts:173 A ROLLING RACK OF HOODIES on the pavement
inline void hoodieRack(MeshBuilder& out, const Edge& e, double u, double o, double y, double seed, const std::string& price = "$10", int n = 8) {
  const double MT = surfaceTag("metal"), WT = surfaceTag("clapboard");
  const double L = n * 0.2 + 0.3;  // :174
  const Rgb chrome{0.72, 0.73, 0.75};  // :175
  for (double k : {-0.5, 0.5}) slab(out, e, u + k * L, o, y, 0.05, 1.65, 0.05, chrome, MT);  // :176
  slab(out, e, u, o, y + 1.62, L + 0.05, 0.04, 0.04, chrome, MT);  // :177
  for (double k : {-0.5, 0.5}) slab(out, e, u + k * L, o, y, 0.06, 0.04, 0.55, chrome, MT);  // :178
  for (int k = 0; k < n; k++) {  // :179
    const Rgb c = HOODIE()[(size_t)(std::fmod(seed * 3 + k, 10.0))];
    const double uu = u - L / 2 + 0.25 + k * 0.2;  // :180
    slab(out, e, uu, o, y + 0.85, 0.16, 0.72, 0.62, c, WT);  // :181
    slab(out, e, uu, o + 0.18, y + 1.45, 0.14, 0.18, 0.24, c, WT);  // :182
  }
  slab(out, e, u, o, y + 1.66, 0.7, 0.32, 0.03, {0.98, 0.85, 0.15}, MT);  // :184
  {  // :185
    SignSpec ss; ss.type = "flat"; ss.text = price; ss.h = 0.18; ss.w = 0.6; ss.face = "block"; ss.colour = Rgb{0.8, 0.08, 0.1}; ss.lit = "none";
    signAt(out, e, u, y + 1.82, o + 0.02, ss);
  }
}

// wharf-loud.ts:189 a POSTCARD SPINNER: a tall rack of four faces of bright cards on a post
inline void postcardSpinner(MeshBuilder& out, const Edge& e, double u, double o, double y, double seed) {
  const double MT = surfaceTag("metal");
  const V3 p = on(e, u, y, o);  // :190
  prism(out, p[0], p[2], y, y + 0.3, 0.25, 6, {0.2, 0.2, 0.22}, MT);  // :191
  for (int r = 0; r < 4; r++) prism(out, p[0], p[2], y + 0.35 + r * 0.33, y + 0.64 + r * 0.33, 0.22, 4, HOODIE()[(size_t)std::fmod(seed + r * 3, 10.0)], MT);  // :192
  prism(out, p[0], p[2], y + 1.7, y + 1.78, 0.25, 6, {0.2, 0.2, 0.22}, MT);  // :193
}

// wharf-loud.ts:197 a CHEVRON ARROW painted flat on a wall
inline void chevron(MeshBuilder& out, const Edge& e, double u, double y, double o, double s, const Rgb& c, double dir) {
  const double MT = surfaceTag("metal");
  const V3 N{e.nx, 0, e.nz};  // :198
  auto P = [&](double du, double dy) -> V3 { return on(e, u + du, y + dy, o); };  // :199
  std::array<std::array<std::array<double, 2>, 4>, 2> pts;
  if (dir == -1) pts = {{{{{-s, s}, {0, 0}, {0, -s * 0.6}, {-s, s * 0.4}}}, {{{0, 0}, {s, s}, {s, s * 0.4}, {0, -s * 0.6}}}}};  // :201
  else {
    const double g = dir > 0 ? 1 : -1;  // :203
    pts = {{{{{-s * g, s}, {0, 0}, {s * 0.6 * g, 0}, {-s * 0.4 * g, s}}}, {{{0, 0}, {-s * g, -s}, {-s * 0.4 * g, -s}, {s * 0.6 * g, 0}}}}};  // :204
  }
  for (const auto& q : pts) {  // :206
    std::array<V3, 4> v;
    for (int i = 0; i < 4; i++) v[i] = P(q[i][0], q[i][1]);  // :207
    const double ax = v[1][0] - v[0][0], az = v[1][2] - v[0][2], ay = v[1][1] - v[0][1], bx = v[2][0] - v[0][0], bz = v[2][2] - v[0][2], by = v[2][1] - v[0][1];  // :209
    const double nx = ay * bz - az * by, nz = ax * by - ay * bx;  // :210
    out.quad(nx * N[0] + nz * N[2] >= 0 ? std::array<V3, 4>{v[0], v[1], v[2], v[3]} : std::array<V3, 4>{v[3], v[2], v[1], v[0]}, N, UVQ, c, MT);  // :211
  }
}

// wharf-loud.ts:216 an AMERICAN FLAG on a pole standing on a roof at `p`
inline void flagPole(MeshBuilder& out, const Edge& e, const V3& p, double H) {
  const double MT = surfaceTag("metal"), WT = surfaceTag("clapboard");
  tube(out, p, {p[0], p[1] + H, p[2]}, 0.05, 5, {0.85, 0.85, 0.86}, MT);  // :217
  const double top = p[1] + H - 0.15, fw = 2.4, fh = 1.3;  // :218
  auto Q = [&](double du, double dy, double dn) -> V3 { return {p[0] + e.tx * du + e.nx * dn, top - dy, p[2] + e.tz * du + e.nz * dn}; };  // :219
  const V3 N{e.nx, 0, e.nz};
  const Rgb RED{0.75, 0.1, 0.14}, BLUE{0.12, 0.17, 0.42};  // :220
  auto ripple = [&](double du) -> double { return 0.12 * jsSin(du * 2.4); };  // :221
  for (int s = 0; s < 7; s++) {  // :222
    for (int k = 0; k < 3; k++) {  // :223
      const double a = 0.05 + (fw * k) / 3, b = 0.05 + (fw * (k + 1)) / 3;  // :224
      const Rgb c = s == 0 || s % 2 == 0 ? RED : LWHITE;  // :225
      const double y0 = (s * fh) / 7, y1 = ((s + 1) * fh) / 7;  // :226
      const std::array<V3, 4> quad = {{Q(a, y1, ripple(a)), Q(b, y1, ripple(b)), Q(b, y0, ripple(b)), Q(a, y0, ripple(a))}};  // :227
      out.quad(quad, N, UVQ, k == 0 && s < 4 ? BLUE : c, WT);  // :228
      out.quad({{quad[1], quad[0], quad[3], quad[2]}}, {-N[0], 0, -N[2]}, UVQ, k == 0 && s < 4 ? BLUE : c, WT);  // :229
    }
  }
}

// wharf-loud.ts:236 a vertical BANNER hung flat on a wall
inline void wallBanner(MeshBuilder& out, const Edge& e, double u, double y, double o, double w, double h, const Rgb& c, const std::string& text, const Rgb& ink, const std::string& face = "block") {
  const double MT = surfaceTag("metal"), WT = surfaceTag("clapboard");
  panel(out, e, u, o, y, w, h, c, WT);  // :237
  slab(out, e, u, o + 0.03, y + h - 0.04, w + 0.2, 0.06, 0.06, LIRON, MT);  // :238
  SignSpec ss; ss.type = "flat"; ss.text = text; ss.h = jsMin(w * 0.6, (h * 0.85) / jsMax(1, (double)text.size()) * 0.8); ss.w = w * 0.85; ss.face = face; ss.weight = "bold"; ss.colour = ink; ss.lit = "none"; ss.vertical = true;  // :239
  signAt(out, e, u, y + h / 2, o + 0.02, ss);
}

// wharf-loud.ts:44 signAt (defined after the kit so blade()/placard() above can call it)
inline void signAt(MeshBuilder& out, const Edge& e, double u, double y, double o, const SignSpec& spec) {
  const V3 p = on(e, u, y, o);  // :45
  sign(out, spec, signPoint(p[0], y, p[2], e.heading));  // :46
}

// parts.ts:580 edgeFacing: the edge whose outward normal looks most nearly along `bearing` (degrees), long edges preferred
inline int edgeFacing(const Ring& ring, double bearing = 180) {
  const double bx = jsSin((bearing * M_PI) / 180);
  const double bz = jsCos((bearing * M_PI) / 180);
  int best = 0;
  double score = -INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const P2 a = ring[i];
    const P2 b = ring[(i + 1) % ring.size()];
    const double L = jsOr1(jsHypot({b.x - a.x, b.z - a.z}));
    const double s = ((b.z - a.z) / L) * bx + (-(b.x - a.x) / L) * bz + L * 0.02;
    if (s > score) { score = s; best = (int)i; }
  }
  return best;
}

// wharf-carnival.ts:280 a carousel horse, prancing, its nose along +x from (x, y, z), turned `a` about the vertical
inline void horse(MeshBuilder& mb, double x, double y, double z, double a, const Rgb& coat, const Rgb& saddle, double tag) {
  const double c = jsCos(a), s = jsSin(a);  // :281
  auto P = [&](double u, double v, double w) -> V3 { return {x + u * c - w * s, y + v, z + u * s + w * c}; };  // :282
  const Rgb GOLD{0.85, 0.68, 0.25};  // :283
  tube(mb, P(-0.42, 0.95, 0), P(0.38, 1.0, 0), 0.2, 8, coat, tag, 0.19);  // :284
  tube(mb, P(0.34, 1.02, 0), P(0.55, 1.4, 0), 0.12, 6, coat, tag, 0.09);  // :285
  tube(mb, P(0.5, 1.42, 0), P(0.82, 1.3, 0), 0.1, 6, coat, tag, 0.06);  // :286
  tube(mb, P(0.36, 1.25, 0), P(0.46, 1.55, 0), 0.05, 4, GOLD, tag, 0.03);  // :287
  for (double w : {-0.11, 0.11}) {  // :288
    tube(mb, P(0.28, 0.85, w), P(0.5, 0.62, w), 0.05, 5, coat, tag, 0.04);  // :289
    tube(mb, P(0.5, 0.62, w), P(0.42, 0.42, w), 0.04, 5, coat, tag, 0.03);  // :290
    tube(mb, P(-0.36, 0.85, w), P(-0.45, 0.45, w), 0.05, 5, coat, tag, 0.04);  // :291
    tube(mb, P(-0.45, 0.45, w), P(-0.4, 0.08, w), 0.04, 5, coat, tag, 0.035);  // :292
  }
  tube(mb, P(-0.42, 1.0, 0), P(-0.68, 0.7, 0), 0.06, 5, GOLD, tag, 0.02);  // :294
  tube(mb, P(-0.12, 1.16, 0), P(0.12, 1.17, 0), 0.17, 8, saddle, tag, 0.17);  // :295
}

}  // namespace sf_wharf_kit
}  // namespace geo
