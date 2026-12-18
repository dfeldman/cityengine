// landmarks/sf/pier39.ts — Pier 39's shops, the Mirror Maze sign's panels, the street bridge and the Fish Alley sheds.
// Line-by-line; `// pier39.ts:N` tags. sign() is a documented no-op (signage.hpp): every sign() call here is left as a comment.
// parts.ts railing :1267 is ported locally below (railing is not in parts.hpp).
#pragma once
#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <vector>
#include "kit.hpp"
#include "tower.hpp"
#include "parts.hpp"
#include "signage.hpp"
#include "../jsnum.hpp"
#include "../js_trig.hpp"

namespace geo {
namespace sf_pier39_ts {

// pier39.ts:16 hash
// pier39.ts:18 SHOPS (UTF-8: the curly apostrophes are U+2019)
inline const std::vector<std::string>& SHOPS() {
  static const std::vector<std::string> S = {"Alcatraz Gift Shop", "Alpaca Fashion", "Biscoff Coffee Corner", "Bubba Gump Shrimp Co.", "Build-A-Bear Workshop", "Candy Baron", "Carmel Honey Company", "Charms By The Bay", "Chowders", "Christmas In San Francisco", "Crepe Cafe", "Eagle Cafe", "Fog Harbor Fish House", "Fun Food Factory", "Gelato", "Hot Licks", "Houdini’s Magic Shop", "Krazy Kaps", "Lappert’s Ice Cream", "Lefty’s", "Lids", "Lorenzo’s Pizzeria", "Magnetron", "Mrs. Fields", "Na Hoku", "Old Tyme Treats", "Only in San Francisco", "Pearl Factory", "Pier Market", "Rock Shop", "SF City Wear", "San Francisco Sock Market", "Scentchips", "Shirtique", "Solve-It", "Swiss Louis", "Taco Cantina", "The Cable Car Store", "The Dog House", "The Hook", "The Shell Cellar", "The Spice & Tea Exchange", "Trish’s Mini Donuts", "Under The Golden Gate", "We Be Knives", "Wilder West", "Wipeout Bar & Grill", "Player’s Sports Grill & Arcade"};
  return S;
}
inline double hash(double a, double b) { const double h = jsSin(a * 127.1 + b * 311.7) * 43758.5453; return h - std::floor(h); }

struct Siding { Rgb wall, upper, trim; };
inline const std::array<Siding, 4>& SIDINGS() {  // pier39.ts:36
  static const std::array<Siding, 4> S = {{
    {{0.46, 0.41, 0.34}, {0.56, 0.51, 0.43}, {0.86, 0.84, 0.78}},
    {{0.40, 0.36, 0.31}, {0.50, 0.46, 0.40}, {0.82, 0.80, 0.74}},
    {{0.52, 0.47, 0.39}, {0.62, 0.57, 0.48}, {0.90, 0.88, 0.82}},
    {{0.80, 0.74, 0.55}, {0.86, 0.80, 0.60}, {0.96, 0.95, 0.90}},
  }};
  return S;
}
inline const std::array<std::array<Rgb, 2>, 5>& AWNINGS() {  // pier39.ts:44
  static const std::array<std::array<Rgb, 2>, 5> A = {{
    {{{0.16, 0.34, 0.62}, {0.95, 0.95, 0.93}}}, {{{0.74, 0.14, 0.14}, {0.95, 0.95, 0.93}}}, {{{0.12, 0.42, 0.30}, {0.93, 0.88, 0.70}}},
    {{{0.88, 0.62, 0.14}, {0.36, 0.20, 0.10}}}, {{{0.16, 0.50, 0.66}, {0.95, 0.95, 0.93}}},
  }};
  return A;
}

// parts.ts:1267 railing — posts | solid | glass
struct RailOpts { std::string kind = "posts"; std::optional<double> height; std::optional<double> spacing; std::optional<Rgb> colour; std::optional<Rgb> glass; std::string material; std::optional<double> thickness; };
inline void railing(MeshBuilder& out, const std::vector<P2>& polyline, double y, const RailOpts& opts) {
  if (polyline.size() < 2) return;  // :1271
  const std::string kind = opts.kind;  // :1272
  const double h = jsMax(0.3, opts.height ? *opts.height : 1.05);  // :1273
  const Rgb DARKRAIL{0.17, 0.18, 0.21};  // :1274
  const double mtag = surfaceTag("metal");  // :1275
  const double cap = 0.05;  // :1276
  for (size_t i = 0; i + 1 < polyline.size(); i++) {  // :1277
    const P2 a = polyline[i];
    const P2 b = polyline[i + 1];
    const double L = jsHypot({b.x - a.x, b.z - a.z});  // :1280
    if (L < 0.05) continue;  // :1281
    const double tx = (b.x - a.x) / L;
    const double tz = (b.z - a.z) / L;
    const double heading = std::atan2(tz, -tx);  // :1284
    const P2 mid{(a.x + b.x) / 2, (a.z + b.z) / 2};  // :1285
    if (kind == "solid") {  // :1286
      const double t = opts.thickness ? *opts.thickness : 0.22;
      boxAlong(out, mid.x, y + h / 2, mid.z, L / 2, h / 2, t / 2, heading, opts.colour ? *opts.colour : Rgb{0.74, 0.73, 0.7}, surfaceTag(opts.material.empty() ? "concrete" : opts.material));  // :1288
      continue;
    }
    // the top rail, the whole length
    boxAlong(out, mid.x, y + h - cap / 2, mid.z, L / 2, cap / 2, 0.045, heading, opts.colour ? *opts.colour : DARKRAIL, mtag);  // :1293
    if (kind == "glass") {  // :1294
      const double t = opts.thickness ? *opts.thickness : 0.03;
      boxAlong(out, mid.x, y + (h - cap) / 2 + 0.04, mid.z, L / 2 - 0.02, (h - cap) / 2 - 0.04, t / 2, heading, opts.glass ? *opts.glass : Rgb{0.56, 0.66, 0.7}, surfaceTag("glass"));  // :1296
    }
    // the posts: spacing derived from the run, a post on each end, IN the plane and DARK
    const int n = (int)jsMax(1, jsRound(L / (opts.spacing ? *opts.spacing : 1.5)));  // :1300
    for (int k = 0; k <= n; k++) {  // :1301
      const double u = ((double)k / n) * L;  // :1302
      boxAlong(out, a.x + tx * u, y + (h - cap) / 2, a.z + tz * u, 0.035, (h - cap) / 2, 0.035, heading, DARKRAIL, mtag);  // :1303
    }
  }
}

// pier39.ts:48 pier39Shop
inline void pier39Shop(MeshBuilder& out, const Fit& fit) {
  const Ring ring = towerRing(fit);  // :49
  const double seed = hash(fit.hx, fit.hz);  // :50
  const Siding& sd = SIDINGS()[(size_t)(int)std::floor(seed * 4) % 4];  // :51
  const double hgt = (fit.height == 0 || std::isnan(fit.height)) ? 9 : fit.height;
  const bool two = hgt >= 7 && jsMin(fit.hx, fit.hz) > 3;  // :52
  const double G = 4.2, U = two ? 3.4 : 0, H = G + U;  // :53
  const double WT = surfaceTag("clapboard");  // :54
  auto covered = [&](const EdgeAt& e) -> bool {  // :55
    if (!fit.bare) return false;
    for (const P2& v : *fit.bare) if (e.nx * v.x + e.nz * v.z > 0.85) return true;
    return false;
  };
  TowerSpec spec; spec.height = H;  // :56
  if (two) {  // :58
    TowerFace bf; bf.kind = FaceKind::curtain; bf.wall = sd.trim; bf.glass = Rgb{0.66, 0.58, 0.44}; bf.pitch = 3.0; bf.floor = G; bf.material = "glass";
    BaseSpec base; base.height = G; base.face = bf; spec.base = base;
  }
  Tier t0; t0.to = 1;  // :59
  if (two) { t0.face.kind = FaceKind::punched; t0.face.wall = sd.upper; t0.face.glass = Rgb{0.22, 0.24, 0.25}; t0.face.pitch = 2.4; t0.face.floor = U; t0.face.solid = 0.62; t0.face.material = "clapboard"; }  // :60
  else { t0.face.kind = FaceKind::curtain; t0.face.wall = sd.trim; t0.face.glass = Rgb{0.66, 0.58, 0.44}; t0.face.pitch = 3.0; t0.face.floor = H; t0.face.material = "glass"; }  // :61
  spec.tiers = {t0};
  Crown cr; cr.kind = "hip"; cr.height = two ? 2.4 : 1.6; cr.inset = -0.7; cr.colour = Rgb{0.42, 0.39, 0.35}; cr.material = "tile"; cr.dormers = two ? 2 : 0;  // :62
  spec.crown = cr;
  Fit f = fit; f.height = H;  // :56
  tower(out, f, spec);  // :56
  // the timber between the shopfronts: a sill board and a fascia band round the whole ground floor
  for (size_t i = 0; i < ring.size(); i++) {  // :65
    const EdgeAt e = edgeAt(ring, (int)i);  // :66
    if (e.L < 1) continue;  // :67
    const double ux = e.tx, uz = e.tz, nx = e.nx, nz = e.nz;  // :68
    auto at = [&](double u, double y, double o) -> V3 { return V3{e.a.x + ux * u + nx * o, y, e.a.z + uz * u + nz * o}; };  // :69
    const double rows[2][2] = {{0, 0.5}, {G - 0.55, G}};  // :70
    for (const auto& r : rows) {
      out.quad({at(0, r[0], 0.06), at(e.L, r[0], 0.06), at(e.L, r[1], 0.06), at(0, r[1], 0.06)}, V3{nx, 0, nz}, UVQ, sd.wall, WT);  // :71
    }
    // AWNINGS over the shopfronts, a bay at a time, on every wall long enough for a shop — not on a face another
    // model covers (Fit.bare: the Wipeout and Players fronts, pier39-fronts.ts)
    if (e.L >= 4 && !covered(e)) {  // :76
      const auto& aw = AWNINGS()[(size_t)(int)std::floor(hash(e.mid.x, e.mid.z) * 5)];  // :77
      const Rgb solid = aw[0], second = aw[1];
      const bool striped = hash(e.mid.z, e.mid.x) > 0.45;  // :78
      const int n = (int)jsMax(1, jsRound(e.L / 3.2));  // :79
      const double bw = e.L / n;
      for (int k = 0; k < n; k++) {  // :80
        if (hash(e.mid.x + k, e.mid.z - k) < 0.25) continue;  // :81
        const double u0 = k * bw + 0.2, u1 = (k + 1) * bw - 0.2;  // :82
        const double top = G - 1.15, low = G - 1.85, outw = 1.2;  // :83
        const int stripes = striped ? 6 : 1;  // :84
        for (int s2 = 0; s2 < stripes; s2++) {  // :85
          const double a0 = u0 + ((u1 - u0) * s2) / stripes, a1 = u0 + ((u1 - u0) * (s2 + 1)) / stripes;  // :86
          const Rgb c = striped && s2 % 2 ? second : solid;  // :87
          out.quad({at(a0, top, 0.05), at(a1, top, 0.05), at(a1, low, outw), at(a0, low, outw)}, V3{nx * 0.6, 0.8, nz * 0.6}, UVQ, c, WT);  // :88
          // the scalloped valance
          out.quad({at(a0, low, outw), at(a1, low, outw), at(a1, low - 0.28, outw), at(a0, low - 0.28, outw)}, V3{nx, 0, nz}, UVQ, c, WT);  // :90
        }
        // its two side cheeks
        for (const double u : {u0, u1}) out.quad({at(u, top, 0.05), at(u, low, outw), at(u, low - 0.28, outw), at(u, low - 0.28, 0.05)}, V3{ux, 0, uz}, UVQ, solid, WT);  // :93
        if (k % 2 == 0) {  // :94
          const std::string& name = SHOPS()[(size_t)std::floor(hash(e.mid.x * 3 + k, e.mid.z * 3 - k) * (double)SHOPS().size())];
          const V3 c = at((u0 + u1) / 2 + (k + 1 < n ? bw / 2 : 0), G - 0.68, 0.1);
          double nameLen = 0;
          for (const unsigned char ch : name) if ((ch & 0xC0) != 0x80) nameLen++;
          SignSpec ss; ss.type = "flat"; ss.text = name; ss.h = 0.34; ss.w = jsMin(bw * (k + 1 < n ? 1.8 : 0.9), nameLen * 0.27); ss.face = "slab"; ss.weight = "bold"; ss.colour = Rgb{0.97, 0.95, 0.88}; ss.panel = solid; ss.lit = "front";  // :97
          sign(out, ss, signPoint(c[0], c[1], c[2], e.heading));
        }
      }
    }
  }
  // the GALLERY on the long sides of a two-storey building: plank deck, posts to the boardwalk, wooden railing
  if (!two) return;  // :103
  std::vector<int> order;  // :104
  for (int i = 0; i < (int)ring.size(); i++) if (edgeAt(ring, i).L >= 10 && !covered(edgeAt(ring, i))) order.push_back(i);
  std::stable_sort(order.begin(), order.end(), [&](int p, int q) { return edgeAt(ring, q).L - edgeAt(ring, p).L < 0; });
  if (order.size() > 2) order.resize(2);
  for (const int i : order) {  // :105
    const EdgeAt e = edgeAt(ring, i);  // :106
    const double D = 1.7;  // :107
    const double nx = e.nx, nz = e.nz, ux = e.tx, uz = e.tz;  // :108
    auto P = [&](double u, double o) -> P2 { return P2{e.a.x + ux * u + nx * o, e.a.z + uz * u + nz * o}; };  // :109
    auto q = [&](double u, double o, double y) -> V3 { const P2 p = P(u, o); return V3{p.x, y, p.z}; };  // :110
    out.quad({q(0.3, 0, G), q(e.L - 0.3, 0, G), q(e.L - 0.3, D, G), q(0.3, D, G)}, V3{0, 1, 0}, UVQ, Rgb{0.48, 0.42, 0.34}, WT);  // :111
    out.quad({q(0.3, D, G - 0.25), q(e.L - 0.3, D, G - 0.25), q(e.L - 0.3, D, G), q(0.3, D, G)}, V3{nx, 0, nz}, UVQ, sd.wall, WT);  // :112
    out.quad({q(0.3, 0, G - 0.25), q(e.L - 0.3, 0, G - 0.25), q(e.L - 0.3, D, G - 0.25), q(0.3, D, G - 0.25)}, V3{0, -1, 0}, UVQ, Rgb{0.3, 0.27, 0.23}, WT);  // :113
    RailOpts ro; ro.kind = "posts"; ro.colour = Rgb{0.4, 0.34, 0.27}; ro.material = "clapboard";
    railing(out, {P(0.3, D - 0.08), P(e.L - 0.3, D - 0.08)}, G, ro);  // :114
    const int posts = (int)jsMax(2, jsRound(e.L / 3.5));  // :115
    for (int k = 0; k <= posts; k++) {  // :116
      const P2 p = P(0.4 + ((e.L - 0.8) * k) / posts, D - 0.15);  // :117
      box(out, p.x, (G - 0.25) / 2, p.z, 0.11, (G - 0.25) / 2, 0.11, Rgb{0.38, 0.33, 0.27}, WT);  // :118
    }
  }
}

// pier39.ts:130 mirrorMazeSign — the panels; the lettering is sign() no-ops
inline void mirrorMazeSign(MeshBuilder& out, const Fit& /*fit*/) {
  const double H = (-115 * M_PI) / 180;  // :131
  const V3 n{jsSin(H), 0, jsCos(H)}, u{jsCos(H), 0, -jsSin(H)};  // :132
  const double CT = surfaceTag("concrete");  // :133
  // (above the gallery's rail, a little proud of the wall; +u runs to the reader's LEFT, so the letters step along -u)
  auto P = [&](double a, double b, double d) -> V3 { return V3{-u[0] * a + n[0] * (d + 0.25), 6.15 + b, -u[2] * a + n[2] * (d + 0.25)}; };  // :135
  auto panel = [&](const std::array<std::array<double, 2>, 4>& pts, double d, const Rgb& c) {  // :136
    V3 q[4];
    for (int i = 0; i < 4; i++) q[i] = P(pts[i][0], pts[i][1], d);  // :137
    out.quad({q[0], q[1], q[2], q[3]}, n, UVQ, c, CT);  // :138
    out.quad({q[1], q[0], q[3], q[2]}, V3{-n[0], 0, -n[2]}, UVQ, Rgb{0.3, 0.3, 0.32}, CT);  // :139
  };
  panel({{{-2.0, -1.3}, {1.4, -1.6}, {1.6, 1.2}, {-1.8, 1.0}}}, 0.05, Rgb{0.86, 0.72, 0.12});  // :141 yellow
  panel({{{-0.6, 0.6}, {1.5, 0.6}, {1.6, 1.55}, {0.4, 1.3}}}, 0.08, Rgb{0.45, 0.72, 0.22});  // :142 green
  panel({{{-1.9, -1.6}, {-0.2, -1.6}, {-0.4, -0.6}, {-1.8, -0.7}}}, 0.08, Rgb{0.3, 0.6, 0.86});  // :143 sky
  panel({{{-1.6, -1.3}, {0.4, -1.3}, {0.2, 1.0}, {-1.6, 0.95}}}, 0.11, Rgb{0.74, 0.16, 0.36});  // :144 raspberry
  panel({{{0.0, -1.35}, {1.3, -1.25}, {1.2, 1.0}, {0.0, 0.95}}}, 0.12, Rgb{0.12, 0.16, 0.36});  // :145 navy
  // the bow-tie banner, white, across the middle
  panel({{{-2.3, -0.35}, {2.3, -0.5}, {2.4, 0.55}, {-2.4, 0.4}}}, 0.16, Rgb{0.97, 0.97, 0.95});  // :147
  const auto at = [&](double b, double d) { return P(0, b, d); };  // :150
  const auto word = [&](const std::string& text, double h, double b, const Rgb& c, const char* face) {  // :151
    const V3 p = at(b, 0.2);
    SignSpec ss; ss.type = "flat"; ss.text = text; ss.h = h; ss.face = face; ss.weight = "bold"; ss.colour = c; ss.lit = "front";
    sign(out, ss, signPoint(p[0], p[1], p[2], H));
  };
  word("MAGOWAN'S INFINITE", 0.22, 0.75, Rgb{0.97, 0.97, 0.95}, "grotesque");  // :154
  const Rgb cols[6] = {{0.86, 0.22, 0.14}, {0.92, 0.48, 0.12}, {0.86, 0.66, 0.1}, {0.48, 0.68, 0.18}, {0.16, 0.56, 0.3}, {0.1, 0.46, 0.3}};  // :156
  const char* mirror = "MIRROR";
  for (int i = 0; i < 6; i++) {  // :157
    const V3 p = P(-1.75 + i * 0.7, 0.03, 0.21);
    SignSpec ss; ss.type = "flat"; ss.text = std::string(1, mirror[i]); ss.h = 0.62; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = cols[i]; ss.lit = "front";  // :158
    sign(out, ss, signPoint(p[0], p[1], p[2], H));
  }
  word("MAZE", 0.52, -0.95, Rgb{0.97, 0.97, 0.95}, "grotesque");  // :160
}

// pier39.ts:168 pier39StreetBridge
inline void pier39StreetBridge(MeshBuilder& out, const Fit& /*fit*/) {
  const double L = 8.6, W = 1.4, Y = 4.2;  // :169
  const Rgb T{0.42, 0.34, 0.26}, DT{0.3, 0.24, 0.18}, BLUE{0.16, 0.36, 0.7};  // :170
  const double WT = surfaceTag("clapboard");  // :171
  box(out, 0, Y - 0.06, 0, L, 0.06, W, Rgb{0.5, 0.42, 0.33}, WT);  // :172 the planks
  for (const double z : {-W + 0.1, W - 0.1}) box(out, 0, Y - 0.4, z, L, 0.3, 0.12, DT, WT);  // :173 the beams
  for (const double sd : {-1.0, 1.0}) {  // :174
    const double z = sd * (W - 0.05);  // :175
    box(out, 0, Y + 1.05, z, L, 0.06, 0.07, T, WT);  // :176 the top rail
    for (double x = -L; x <= L + 0.01; x += 2.15) box(out, x, Y + 0.52, z, 0.09, 0.52, 0.09, T, WT);  // :177
    for (double x = -L; x < L - 0.01; x += 2.15) {  // :178
      // the X between each pair of posts
      out.quad({V3{x, Y, z}, V3{x + 0.12, Y, z}, V3{x + 2.15, Y + 1.0, z}, V3{x + 2.03, Y + 1.0, z}}, V3{0, 0, sd}, UVQ, T, WT);  // :180
      out.quad({V3{x + 2.03, Y, z}, V3{x + 2.15, Y, z}, V3{x + 0.12, Y + 1.0, z}, V3{x, Y + 1.0, z}}, V3{0, 0, sd}, UVQ, T, WT);  // :181
    }
    // the round "39" sign, hung at the middle of each face under the deck
    const double zz = sd * (W + 0.2);  // :185
    for (int k = 0; k < 16; k += 2) {  // :186
      const double a0 = (k / 16.0) * M_PI * 2, a1 = ((k + 1) / 16.0) * M_PI * 2, a2 = ((k + 2) / 16.0) * M_PI * 2;  // :187
      out.quad({V3{0, Y - 0.95, zz}, V3{jsCos(a0) * 0.55, Y - 0.95 + jsSin(a0) * 0.55, zz}, V3{jsCos(a1) * 0.55, Y - 0.95 + jsSin(a1) * 0.55, zz}, V3{jsCos(a2) * 0.55, Y - 0.95 + jsSin(a2) * 0.55, zz}}, V3{0, 0, sd}, UVQ, BLUE, WT);  // :188
    }
    {  // :189
      SignSpec ss; ss.type = "flat"; ss.text = "39"; ss.h = 0.45; ss.face = "grotesque"; ss.weight = "bold"; ss.colour = Rgb{0.97, 0.97, 0.95}; ss.lit = "front";
      sign(out, ss, signPoint(0, Y - 0.95, zz + sd * 0.02, sd > 0 ? 0.0 : SIGN_PI));
    }
  }
}

// pier39.ts:196 fishAlleyShed
inline void fishAlleyShed(MeshBuilder& out, const Fit& fit) {
  const double H = jsMax(3.5, jsMin((fit.height == 0 || std::isnan(fit.height)) ? 4 : fit.height, 6));  // :197
  const bool rust = ((int)jsRound(fit.hx * 7 + fit.hz * 13) % 3) == 0;  // :198
  const Rgb wall = rust ? Rgb{0.5, 0.32, 0.24} : Rgb{0.46, 0.5, 0.46};  // :199
  TowerFace f0; f0.kind = FaceKind::fins; f0.wall = wall; f0.glass = Rgb{0.3, 0.32, 0.32}; f0.pitch = 4.5; f0.solid = 0.45; f0.depth = 0.08; f0.floor = H; f0.material = "metal";  // :202
  Tier t0; t0.to = 1; t0.face = f0;
  Crown cr; cr.kind = "hip"; cr.height = 1.0; cr.inset = -0.4; cr.colour = Rgb{0.52, 0.52, 0.5}; cr.material = "metal";  // :203
  TowerSpec spec; spec.height = H; spec.tiers = {t0}; spec.crown = cr;
  Fit f = fit; f.height = H;  // :200
  tower(out, f, spec);  // :200
}

inline bool build(const std::string& key, MeshBuilder& out, const Fit& fit) {
  if (key == "pier39Shop") { pier39Shop(out, fit); return true; }  // pier39.ts:207
  if (key == "fishAlleyShed") { fishAlleyShed(out, fit); return true; }
  if (key == "mirrorMazeSign") { mirrorMazeSign(out, fit); return true; }
  if (key == "pier39StreetBridge") { pier39StreetBridge(out, fit); return true; }
  return false;
}

inline bool has(const std::string& key) {
  for (const char* k : {"pier39Shop", "fishAlleyShed", "mirrorMazeSign", "pier39StreetBridge"}) if (key == k) return true;
  return false;
}

}  // namespace sf_pier39_ts
}  // namespace geo
