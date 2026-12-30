// landmark_signs.hpp — landmarks/signage.ts + render/sign-plates.ts, realised for the native port: a PlacedSign (MeshBuilder.signs, the model's frame) becomes
// quads. The TS paints each sign into its own canvas with the browser's font engine and draws ONE textured quad; here the same layout (sign-plates.ts layout():
// padding, tracking, vertical, ring) is laid out from the glyph page baked by runtime/tools/sign-glyphs-lm.mjs (the same fonts, advances only, no kerning) and
// emitted as a panel quad plus one quad per glyph, sizes and corners as signage.ts signCorners / sign-plates.ts plateSize. Colours: a quad's rgb is its tint,
// its a an ink code: 0 = a plain panel, 2 + (r6 << 12 | g6 << 6 | b6) = lettering of that colour (the signs-port shader cuts it out of its panel-less board).
// `lit` (sign-plates.ts paint 'glow' + the plate shader's night mix) rides the ink code's mode digit (LIT_STEP below): self = the letters, back = the panel (letters stay dark), front = panel and letters.
// `extruded` signs (GLBs from tools/signgen; 2 uses) are drawn by landmark_extruded.hpp (runtime/tools/sign-extruded.mjs bakes them). signCut's distance gate (landmarks.ts:2015) is ported in the shader: signs_port.cpp groups a landmark's signs by cut metres (mat "lmSign:<c|n>:<cut>"), UV2 carries each sign's anchor, signs-port.gdshaderinc drops it past `cut` (stateless: no 5 % hysteresis band).
#pragma once
#include "tune.hpp"
#include <cmath>
#include <string>
#include <vector>
#include "mesh_builder.hpp"
#include "sign_letters.hpp"
#include "js_trig.hpp"

namespace geo {
namespace landmark_signs {

// tunables
TUNE(double, STANDOFF, 0.06);     // signage.ts SignSpec.standoff default (m)
TUNE(double, LIFT_RING, 0.003);   // the disc's line and a halo sit this far over the panel, the lettering LIFT_TEXT, in model metres (scaled with the model)
TUNE(double, LIFT_TEXT, 0.006);
TUNE(int, DISC_SEGS, 48);
TUNE(double, LIT_STEP, 1048576.0);  // sign-plates.ts spec.lit as a code offset: floor(a / LIT_STEP) = 0 none, 1 self, 2 back, 3 front (signs-port.gdshaderinc); 4 * 2^20 stays exact in a float32

/** the ink code of a colour: 2 + (r6 << 12 | g6 << 6 | b6): 18 bits, exact in a float32 vertex channel (the shop signs' codes are all under 1) */
inline double inkCode(const V3& c) {
  auto b = [](double v) { return (double)(long)std::lround(std::max(0.0, std::min(1.0, v)) * 63.0); };
  return 2.0 + b(c[0]) * 4096.0 + b(c[1]) * 64.0 + b(c[2]);
}

/** the style of a spec on the landmark page: face|weight|italic, else the upright one, else plain grotesque */
inline int styleOf(const letters::Glyphs& G, const SignSpec& s) {
  const std::string face = s.face.empty() ? "grotesque" : s.face, wt = s.weight.empty() ? "normal" : s.weight;
  for (const std::string& k : {face + "|" + wt + "|" + (s.italic && *s.italic ? "1" : "0"), face + "|" + wt + "|0", std::string("grotesque|normal|0")}) {
    auto it = G.lm.find(k); if (it != G.lm.end()) return it->second;
  }
  return -1;
}

struct PGlyph { uint32_t cp; double x, y, rot; bool rotated; double adv; };  // x, y: the pen origin (left of the advance; centre if rotated) and the baseline, px; rot about it

/**
 * Builds one sign's quads into `cull` (one face) or `both` (twoSided), in the frame `p` is given in (heading = the way it faces, 0 = +z); `scale` multiplies every metre
 * (the placement's scale). Returns the quad count, or -1 for a sign it does not draw (extruded, no glyph page, nothing to say).
 */
inline int build(const letters::Glyphs& G, const PlacedSign& p, double scale, MeshBuilder& cull, MeshBuilder& both) {
  const SignSpec& sp = p.spec;
  if (sp.type != "flat" || G.lm.empty() || sp.text.empty()) return -1;
  const int st = styleOf(G, sp);
  if (st < 0 || G.cap[(size_t)st] <= 0) return -1;
  const double cap = G.cap[(size_t)st], drop = G.drop[(size_t)st];
  MeshBuilder& o = sp.twoSided && *sp.twoSided ? both : cull;
  auto adv = [&](uint32_t cp) { auto it = G.styles[(size_t)st].find(cp); return it != G.styles[(size_t)st].end() ? it->second.a : G.base * 0.5; };
  const std::vector<uint32_t> text = signs::codepoints(sp.text);
  const double track = (sp.tracking ? *sp.tracking : 0) * cap;
  const bool padded = sp.panel.has_value();
  const double padX = padded ? cap * 0.55 : cap * 0.18, padY = padded ? cap * 0.45 : cap * 0.3;
  std::vector<PGlyph> gl; double width = 0, height = 0, discR = 0, discLine = 0;
  const bool ring = sp.hasRing, vertical = sp.vertical && *sp.vertical;
  if (ring) {  // sign-plates.ts layout(): the words round a disc
    std::vector<uint32_t> low = sp.ringBelow ? signs::codepoints(*sp.ringBelow) : std::vector<uint32_t>();
    auto run = [&](const std::vector<uint32_t>& cs) { double a = 0; for (uint32_t c : cs) a += adv(c); return a + track * std::max(0.0, (double)cs.size() - 1); };
    const double span = M_PI * 0.85;
    const double rb = std::max(run(text), run(low)) / span + cap * 0.2, R = rb + cap * 1.45;
    width = height = std::ceil(R * 2);
    const double c0 = R;
    auto lay = [&](const std::vector<uint32_t>& cs, double r, bool over) {
      double a = -run(cs) / r / 2;
      for (uint32_t ch : cs) {
        const double w = adv(ch), m = a + w / 2 / r;
        if (over) gl.push_back({ch, c0 + jsSin(m) * r, c0 - jsCos(m) * r, m, true, w});
        else gl.push_back({ch, c0 + jsSin(m) * r, c0 + jsCos(m) * r, -m, true, w});
        a += (w + track) / r;
      }
    };
    lay(text, rb, true); lay(low, rb + cap, false);
    discR = R; discLine = rb - cap * 0.35;
  } else if (vertical) {
    const double line = cap * 1.34; double wide = 1; for (uint32_t c : text) wide = std::max(wide, adv(c));
    width = wide + padX * 2; height = (double)text.size() * line + padY * 2;
    for (size_t i = 0; i < text.size(); i++) gl.push_back({text[i], width / 2 - adv(text[i]) / 2, padY + (double)i * line + cap, 0, false, adv(text[i])});
  } else {
    double w = 0; for (uint32_t c : text) w += adv(c);
    w += track * std::max(0.0, (double)text.size() - 1);
    width = w + padX * 2; height = cap * 1.42 + padY * 2;
    double x = padX;
    for (uint32_t c : text) { gl.push_back({c, x, padY + cap, 0, false, adv(c)}); x += adv(c) + track; }
  }
  // sign-plates.ts plateSize: `w` is the most it may take (a long name shrinks, never stretches)
  const double wOverCap = width / cap, hOverCap = height / cap;
  const double natural = sp.h * wOverCap;
  const double k = sp.w ? std::min(1.0, *sp.w / natural) : 1.0;
  const double Wm = natural * k, Hm = sp.h * hOverCap * k;
  const double mpp = Wm / width * scale;  // metres a canvas pixel spans (model metres x scale)
  const double standoff = (sp.standoff ? *sp.standoff : STANDOFF) * scale;
  const double s = jsSin(p.heading), c = jsCos(p.heading);
  const V3 n{s, 0, c};
  // signage.ts signCorners: text runs toward local -x (u = 0 at the +x end), v = 0 at the bottom: canvas (X, Y) -> the plane's (dx, dy)
  auto at = [&](double X, double Y, double lift) -> V3 {
    const double dx = Wm * scale / 2 - X * mpp, dy = Hm * scale / 2 - Y * mpp, off = standoff + lift * scale;
    return {p.x + dx * c + off * s, p.y + dy, p.z - dx * s + off * c};
  };
  const V2 blank{G.blank[0] / G.W, G.blank[1] / G.H}, solid{G.solid[0] / G.W, G.solid[1] / G.H};
  int quads = 0;
  const int litMode = sp.lit == "self" ? 1 : sp.lit == "back" ? 2 : sp.lit == "front" ? 3 : 0;
  const double litPanel = litMode >= 2 ? litMode * LIT_STEP : 0, litText = (litMode == 1 || litMode == 3) ? litMode * LIT_STEP : 0;  // back: the panel glows, the letters stay dark; self: the letters; front: both
  auto flat = [&](const std::array<V2, 4>& px, const std::array<V2, 4>& uv, const V3& tint, double code, double lift) {  // px: bl, br, tr, tl in canvas px
    o.quad({at(px[0][0], px[0][1], lift), at(px[1][0], px[1][1], lift), at(px[2][0], px[2][1], lift), at(px[3][0], px[3][1], lift)}, n, uv, tint, code);
    quads++;
  };
  auto solidRect = [&](double x0, double y0, double x1, double y1, const V3& tint, double code, double lift) {
    flat({V2{x0, y1}, V2{x1, y1}, V2{x1, y0}, V2{x0, y0}}, {solid, solid, solid, solid}, tint, code, lift);
  };
  // the ground: a panel (a disc on a ring sign) in the panel colour; a panel quad samples the page's black block, so the tint shows
  if (padded) {
    const V3 pc = *sp.panel;
    if (ring) {
      for (int i = 0; i < DISC_SEGS; i++) {
        const double a0 = 2 * M_PI * i / DISC_SEGS, a1 = 2 * M_PI * (i + 1) / DISC_SEGS;
        const V2 ctr{width / 2, height / 2}, p0{ctr[0] + jsSin(a0) * discR, ctr[1] - jsCos(a0) * discR}, p1{ctr[0] + jsSin(a1) * discR, ctr[1] - jsCos(a1) * discR};
        flat({ctr, p1, p0, ctr}, {blank, blank, blank, blank}, pc, litPanel, 0);
      }
    } else flat({V2{0, height}, V2{width, height}, V2{width, 0}, V2{0, 0}}, {blank, blank, blank, blank}, pc, 0, 0);
  }
  const V3 ink = sp.colour ? *sp.colour : V3{0xf2 / 255.0, 0xf0 / 255.0, 0xea / 255.0};
  if (ring) {  // a thin line inside the words
    const double lw = std::max(2.0 * G.base / 160.0, cap * 0.06), r0 = discLine - lw / 2, r1 = discLine + lw / 2, code = inkCode(ink);
    for (int i = 0; i < DISC_SEGS; i++) {
      const double a0 = 2 * M_PI * i / DISC_SEGS, a1 = 2 * M_PI * (i + 1) / DISC_SEGS; const V2 ctr{width / 2, height / 2};
      auto pt = [&](double a, double r) { return V2{ctr[0] + jsSin(a) * r, ctr[1] - jsCos(a) * r}; };
      flat({pt(a0, r0), pt(a1, r0), pt(a1, r1), pt(a0, r1)}, {solid, solid, solid, solid}, ink, code + litText, LIFT_RING);
    }
  }
  const double dropPx = drop;
  auto glyphQuads = [&](const V3& tint, double code, double lift, double ox, double oy) {
    for (const PGlyph& g : gl) {
      auto it = G.styles[(size_t)st].find(g.cp);
      if (it == G.styles[(size_t)st].end() || !it->second.box) continue;
      const letters::Glyph& q = it->second;
      // box corners relative to the pen: left edge at (ring: -adv/2) + ox, the middle line `drop` above the baseline
      const double lx0 = (g.rotated ? -g.adv / 2 : 0) + q.ox, lx1 = lx0 + q.w, ly0 = -dropPx + q.oy, ly1 = ly0 + q.h;
      auto P = [&](double lx, double ly) -> V2 {
        if (!g.rotated) return {g.x + lx + ox, g.y + ly + oy};
        const double cr = jsCos(g.rot), sr = jsSin(g.rot);
        return {g.x + lx * cr - ly * sr + ox, g.y + lx * sr + ly * cr + oy};
      };
      const double u0 = q.x / G.W, v0 = q.y / G.H, u1 = (q.x + q.w) / G.W, v1 = (q.y + q.h) / G.H;
      flat({P(lx0, ly1), P(lx1, ly1), P(lx1, ly0), P(lx0, ly0)}, {V2{u0, v1}, V2{u1, v1}, V2{u1, v0}, V2{u0, v0}}, tint, code, lift);
    }
  };
  if (sp.halo) {  // the outline that makes pale letters read against a pale wall: the glyphs again in the halo colour, round the letters
    const double lw = std::max(2.0 * G.base / 160.0, cap * 0.07) / 2;
    for (int i = 0; i < 8; i++) glyphQuads(*sp.halo, inkCode(*sp.halo), LIFT_RING, lw * jsCos(M_PI / 4 * i), lw * jsSin(M_PI / 4 * i));
  }
  glyphQuads(ink, inkCode(ink) + litText, LIFT_TEXT, 0, 0);
  return quads;
}

}  // namespace landmark_signs
}  // namespace geo
