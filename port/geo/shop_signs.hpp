// shop_signs.hpp — the signs of the decided fronts (shopfront.hpp worked out shape, place and colours of each, always inside its own fascia): board, bevelled frame,
// screws, lamps, blade signs and the lettering, as one mesh for the "shopSign:" look. The words are fitted: whole on one line, on two, shortened at a word; a name that
// would still be too small to read gives no sign. Vertex colour: the quad's own colour; alpha: -(1 + mode * 2^18 + an 18 bit colour); uv2 fraction: the sign's number.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>
#include "shop_interiors.hpp"
#include "shop_wish.hpp"
#include "sign_letters.hpp"

namespace geo {
namespace shop_signs {

TUNE(double, EM_MIN, 0.17);     // m: smaller letters are no use from the street
TUNE(double, EM_MAX, 0.46);
TUNE(double, EM_OF, 0.68);      // of the board's height
TUNE(double, LIFT, 0.007);
enum Mode { PAINT = 0, LETTER = 1, LIT_LETTER = 2, SPOT_FACE = 3, BOX_FACE = 4, TUBE = 5, HALO_FACE = 6, LAMP = 7, WALL_PAINT = 8, PICTURE = 9, PAPER = 10, OPEN_FRAME = 11, OPEN_WORD = 12 };
inline double code(Mode m, const V3& c = V3{0, 0, 0}) {
  const auto q = [](double v) { return std::floor(std::min(1.0, std::max(0.0, v)) * 63 + 0.5); };
  return -(1 + (double)m * 262144 + q(c[0]) * 4096 + q(c[1]) * 64 + q(c[2]));
}

// the letterings (assets/signs/glyphs-shop.json, tools/sign-fonts.py; free fonts, assets/signs/licences): 0 Lobster 1 Pacifico 2 Yellowtail 3 Kaushan 4 Great Vibes (scripts) 5 Playfair 6 Abril Fatface 7 Cinzel 8 Limelight
// 9 Alfa Slab 10 Bebas (narrow) 11 Oswald (narrow) 12 Josefin 13 Poppins 14 Caveat Brush 15 Permanent Marker 16 Amatic (by hand) 17 Poiret 18 Righteous 19 Tilt Neon 20 Rye 21 Cormorant. All capitals are equally high at one size
enum Face { NARROW = 11, SMALL = 13, SLAB = 9, NEON_FACE = 19 };
inline bool upperOf(int style) { return style == 7 || (style >= 10 && style <= 12) || style == 15 || style == 16; }
inline double trackOf(int style) { return style == 7 || style == 12 ? 0.09 : style == 10 || style == 11 || style == 16 ? 0.04 : style == 17 || style == 13 ? 0.03 : 0; }   // of the letters' size

struct Text { std::vector<std::string> lines; double em = 0, track = 0, width = 0; };
/** the name in at most two lines of a w x h m field; empty: it cannot be read there */
inline Text fit(const letters::Glyphs& G, int style, std::string name, double w, double h) {
  std::vector<letters::GQuad> none; letters::Pen P{G, none}; Text t;
  if (upperOf(style)) name = signs::toUpper(name);
  const auto widthOf = [&](const std::string& s, double em) { return P.width(style, s, em, trackOf(style) * em); };
  for (const char* cut : {"", " (", " - ", " – ", " / ", ", "}) {   // whole; then without what is only added
    if (*cut) { const size_t p = name.find(cut); if (p == std::string::npos || p < 4) continue; name.resize(p); }
    const double one = std::min({(double)EM_MAX, h * EM_OF, w / std::max(1e-6, widthOf(name, 1))});
    const std::vector<std::string> words = letters::splitSpace(name);
    if (one >= std::max((double)EM_MIN, h * 0.38) || words.size() < 2) { if (one >= EM_MIN) { t.lines = {name}; t.em = one; break; } continue; }
    const size_t k = letters::evenSplit(words); const std::string a = letters::joinRange(words, 0, k), b = letters::joinRange(words, k, words.size());
    const double two = std::min({h * 0.42, w / std::max(widthOf(a, 1), widthOf(b, 1))});
    if (std::max(one, two) < EM_MIN) continue;
    if (two > one * 1.08) { t.lines = {a, b}; t.em = two; } else { t.lines = {name}; t.em = one; }
    break;
  }
  if (t.lines.empty()) {   // the first words that fit
    const std::vector<std::string> words = letters::splitSpace(name); std::string s;
    for (size_t k = words.size() - 1; k >= 1; k--) {
      std::string last = signs::toUpper(words[k - 1]); if (last == "DE" || last == "DU" || last == "LA" || last == "LE" || last == "LES" || last == "DES" || last == "&" || last == "ET" || last == "AND" || last == "THE" || last == "OF" || last == "AU" || last == "AUX") continue;
      s = letters::joinRange(words, 0, k); if (signs::jsLength(s) < 4) break;
      const double em = std::min({(double)EM_MAX, h * EM_OF, w / widthOf(s, 1)}); if (em >= EM_MIN) { t.lines = {s}; t.em = em; break; }
    }
  }
  t.track = trackOf(style) * t.em;
  for (const std::string& s : t.lines) t.width = std::max(t.width, widthOf(s, t.em));
  return t;
}

/** the small line under some names: the trade; on a shop nobody knows, now and then a year (never on a real one) */
inline std::string secondOf(const shop_wish::Span& s, const std::string& name, bool paris) {
  static const std::vector<std::array<const char*, 2>> fr{{"boulangerie", "Boulangerie · Pâtisserie"}, {"patisserie", "Pâtisserie · Chocolats"}, {"cafe", "Café"}, {"cafe-zinc", "Café Tabac"}, {"bistrot", "Brasserie"}, {"restaurant", "Restaurant"}, {"asian", "Cuisine d'Asie"},
    {"pharmacie", "Pharmacie"}, {"opticien", "Opticien"}, {"fleuriste", "Fleurs et plantes"}, {"librairie", "Librairie"}, {"caviste", "Vins et spiritueux"}, {"coffee-shop", "Café torréfié"}, {"salon-the", "Salon de thé"}, {"galerie", "Galerie d'art"}};
  static const std::vector<std::array<const char*, 2>> us{{"coffee", "Coffee"}, {"diner", "Restaurant"}, {"bakery", "Bakery"}, {"bar", "Cocktails"}, {"books", "Books"}, {"laundromat", "Laundry"}, {"liquor", "Wine & Spirits"}, {"pizza", "Pizza"}, {"optician", "Optometry"}, {"pharmacy", "Pharmacy"}, {"gallery", "Gallery"}};
  static const std::vector<std::array<const char*, 2>> kinds{{"butcher", "Boucherie"}, {"cheese", "Fromagerie"}, {"fish", "Poissonnerie"}, {"hair", "Coiffure"}, {"shoes", "Chaussures"}, {"jewels", "Bijouterie"}, {"florist", "Fleuriste"}, {"supermarket", "Alimentation"}, {"grocer", "Épicerie fine"}, {"toys", "Jouets"}};
  if (!s.who && shop_wish::chance(s.seed, 62) < 0.4) return (paris ? "Depuis " : "Since ") + std::to_string(1899 + (int)(shop_wish::chance(s.seed, 63) * 85));
  if (!s.who) {   // (nobody to be wrong about)
    static const std::vector<std::array<const char*, 2>> more{{"restaurant", "Pizza au feu de bois"}, {"restaurant", "Cuisine maison"}, {"restaurant", "Grillades · Salades"}, {"boulangerie", "Pain au levain · Tartes"}, {"fleuriste", "Bouquets · Mariages"}, {"epicerie", "Fruits · Légumes · Vins"}, {"caviste", "Vins de propriété"}, {"cafe", "Petit déjeuner · Plats du jour"},
      {"pizza", "Brick oven pies"}, {"diner", "Breakfast all day"}, {"coffee", "Roasted on site"}, {"bakery", "Bread · Cakes · Pies"}, {"corner", "Cold drinks · Produce"}, {"laundromat", "Wash & fold"}, {"boutique", paris ? "Cadeaux · Décoration" : "Gifts · Cards"}, {"mode", "Prêt-à-porter"}};
    std::vector<const char*> own; for (const auto& k : more) if (s.trade == k[0]) own.push_back(k[1]); if (!own.empty() && s.kind.empty()) return own[(size_t)(shop_wish::chance(s.seed, 64) * (double)own.size()) % own.size()];
  }
  std::string t; for (const auto& k : paris ? fr : us) if (s.trade == k[0]) t = k[1]; if (paris) for (const auto& k : kinds) if (s.kind == k[0]) t = k[1];
  return t.empty() || shop_interiors::detail::foldLower(name).find(shop_interiors::detail::foldLower(t).substr(0, 4)) != std::wstring::npos ? "" : t;
}

inline bool isOneOf(const std::string& t, std::initializer_list<const char*> l) { for (const char* k : l) if (t == k) return true; return false; }
struct Place { double ax = 0, az = 0, ux = 0, uz = 0, nx = 0, nz = 0, base = 0, floor = 0; };   // the wall: its start, along, outward; y 0; the pavement over it
struct Rect { double t0, t1, y0, y1; };
/** the sign of span s with this name; returns whether there is one, and in `at` the rectangle it takes of the wall */
inline bool build(MeshBuilder& out, const letters::Glyphs& G, const Place& W, const shop_wish::Span& s, const std::string& name, bool paris, Rect& at) {
  using S = shop_wish::Sign; const S& g = s.sign; if (g.shape == S::None || name.empty()) return false;
  const bool alone = g.shape == S::Painted || g.shape == S::Raised || g.shape == S::Wall || g.shape == S::Cloth, cloth = g.shape == S::Cloth, oval = g.shape == S::Oval, neon = g.shape == S::Neon, lit = g.glow;
  double hw = g.hw, hh = g.hh; const double inX = oval ? 0.72 : alone ? 0.94 : 0.88, inY = oval ? 0.8 : g.shape == S::Arch ? 0.8 : 0.88;
  Text T = fit(G, g.face, name, 2 * hw * inX, 2 * hh * inY); if (T.lines.empty()) return false;
  std::string second; const double room = 2 * hh * inY; double small = 0; const int plain = shop_wish::chance(s.seed, 65) < 0.5 ? SMALL : NARROW; bool aside = false;
  if (T.lines.size() == 1 && room > 0.4 && g.shape != S::Oval && !neon && shop_wish::chance(s.seed, 61) < (cloth ? 0.8 : 0.5)) {
    second = secondOf(s, name, paris); if (upperOf(plain)) second = signs::toUpper(second); small = std::max(0.1, room * 0.24); std::vector<letters::GQuad> none; letters::Pen p{G, none};
    // (on a long front: the name to the left, what is sold to the right of it, both on one line)
    if (cloth && !second.empty() && T.width + p.width(plain, second, room * 0.36, trackOf(plain) * room * 0.36) + 0.9 < 2 * hw) { aside = true; small = room * 0.36; }
    else if (!second.empty() && p.width(plain, second, small, trackOf(plain) * small) < 2 * hw * inX) { const double k = std::min(1.0, room * 0.62 / T.em); T.em *= k; T.track *= k; T.width = std::max(T.width * k, p.width(plain, second, small, trackOf(plain) * small)); } else second.clear();
  }
  if (!alone) hw = std::min(hw, std::max(hh * (oval ? 1.7 : 1.3), T.width / 2 / inX + 0.06)); else if (!aside) hw = std::min(hw, T.width / 2 + 0.05);
  at = {g.t - hw, g.t + hw, g.y - hh, g.y + hh};
  const size_t v0 = out.vertexCount();
  const auto P = [&](double x, double y, double d) -> V3 { const double t = g.t + x, o = (cloth ? g.hood : s.out) + d; return {W.ax + W.ux * t + W.nx * o, W.base + g.y + y, W.az + W.uz * t + W.nz * o}; };
  const V3 nf{W.nx, 0, W.nz}, black{0.02, 0.02, 0.02}; const std::array<V2, 4> UV0{};
  const auto box = [&](double x0, double x1, double y0, double y1, double d0, double d1, const V3& c, double k) {
    out.quad({P(x0, y0, d1), P(x1, y0, d1), P(x1, y1, d1), P(x0, y1, d1)}, nf, {V2{-1, -1}, V2{1, -1}, V2{1, 1}, V2{-1, 1}}, c, k);
    out.quad({P(x0, y1, d1), P(x1, y1, d1), P(x1, y1, d0), P(x0, y1, d0)}, {0, 1, 0}, UV0, c, k); out.quad({P(x0, y0, d0), P(x1, y0, d0), P(x1, y0, d1), P(x0, y0, d1)}, {0, -1, 0}, UV0, c, k);
    out.quad({P(x0, y0, d0), P(x0, y0, d1), P(x0, y1, d1), P(x0, y1, d0)}, {-W.ux, 0, -W.uz}, UV0, c, k); out.quad({P(x1, y0, d1), P(x1, y0, d0), P(x1, y1, d0), P(x1, y1, d1)}, {W.ux, 0, W.uz}, UV0, c, k);
  };
  const auto flat = [&](double x0, double x1, double y0, double y1, double d, const V3& c, double k) { out.quad({P(x0, y0, d), P(x1, y0, d), P(x1, y1, d), P(x0, y1, d)}, nf, {V2{-1, -1}, V2{1, -1}, V2{1, 1}, V2{-1, 1}}, c, k); };   // (small things: only their fronts)
  const Mode face = neon ? HALO_FACE : g.shape == S::Lit ? BOX_FACE : lit ? SPOT_FACE : PAINT; double front = 0.004;
  if (!alone) {
    // the outline, counter-clockwise from the lower left
    std::vector<std::array<double, 2>> o; const double r = std::min(hh, hw) * 0.42; const auto arc = [&](double cx, double cy, double rr, double a0, double a1, int n) { for (int k = 0; k <= n; k++) { const double a = (a0 + (a1 - a0) * k / n) * M_PI / 180; o.push_back({cx + rr * std::cos(a), cy + rr * std::sin(a)}); } };
    switch (g.shape) {
      case S::Oval: for (int k = 0; k < 22; k++) { const double a = 2 * M_PI * k / 22; o.push_back({hw * std::cos(a), hh * std::sin(a)}); } break;
      case S::Round: arc(-hw + r, -hh + r, r, 180, 270, 4); arc(hw - r, -hh + r, r, 270, 360, 4); arc(hw - r, hh - r, r, 0, 90, 4); arc(-hw + r, hh - r, r, 90, 180, 4); break;
      case S::Notch: arc(-hw, -hh, r * 0.7, 90, 0, 3); arc(hw, -hh, r * 0.7, 180, 90, 3); arc(hw, hh, r * 0.7, 270, 180, 3); arc(-hw, hh, r * 0.7, 360, 270, 3); break;
      case S::Arch: o = {{-hw, -hh}, {hw, -hh}}; for (int k = 0; k <= 14; k++) { const double x = hw - 2 * hw * k / 14, q = x / hw; o.push_back({x, hh * 0.45 + hh * 0.55 * (1 - q * q)}); } break;
      default: o = {{-hw, -hh}, {hw, -hh}, {hw, hh}, {-hw, hh}};
    }
    const double rim = g.shape == S::Glass ? 0.016 : g.shape == S::Brass ? 0.012 : g.shape == S::Lit ? 0.02 : 0.035, d = g.d, fx = 1 - rim / hw, fy = 1 - rim / hh, k0 = code(PAINT), kf = code(face, neon ? g.ink : V3{1.0, 0.9, 0.72});
    const V3 dark{g.back[0] * 0.6, g.back[1] * 0.6, g.back[2] * 0.6};
    for (size_t i = 0; i < o.size(); i++) {
      const auto& a = o[i]; const auto& b = o[(i + 1) % o.size()]; const double ex = b[0] - a[0], ey = b[1] - a[1], l = std::hypot(ex, ey); if (l < 1e-6) continue;
      const double mx = ey / l, my = -ex / l; const V3 side{W.ux * mx, my, W.uz * mx}, bev{(W.nx + W.ux * mx * 0.6) * 0.857, my * 0.514, (W.nz + W.uz * mx * 0.6) * 0.857};
      out.quad({P(a[0], a[1], 0), P(b[0], b[1], 0), P(b[0], b[1], d), P(a[0], a[1], d)}, side, UV0, dark, k0);
      out.quad({P(a[0], a[1], d), P(b[0], b[1], d), P(b[0] * fx, b[1] * fy, d + 0.012), P(a[0] * fx, a[1] * fy, d + 0.012)}, bev, UV0, g.rim, neon && lit ? code(TUBE, g.rim) : k0);
    }
    for (size_t i = 0; i < o.size(); i += 2) {   // (the face, two sides of the outline to a quad)
      const auto& a = o[i]; const auto& b = o[(i + 1) % o.size()]; const auto& c = i + 1 < o.size() ? o[(i + 2) % o.size()] : o[0]; const double q = d + 0.002;
      out.quad({P(0, 0, q), P(a[0] * fx, a[1] * fy, q), P(b[0] * fx, b[1] * fy, q), P(c[0] * fx, c[1] * fy, q)}, nf, {V2{0, 0}, V2{a[0] / hw, a[1] / hh}, V2{b[0] / hw, b[1] / hh}, V2{c[0] / hw, c[1] / hh}}, g.back, kf);
    }
    if (g.shape == S::Brass || g.shape == S::Enamel) for (const int q : {0, 1, 2, 3}) { const double x = (q & 1 ? 1 : -1) * (hw - 0.055), y = (q & 2 ? 1 : -1) * (hh - 0.05); flat(x - 0.009, x + 0.009, y - 0.009, y + 0.009, d + 0.009, V3{0.35, 0.34, 0.32}, k0); }
    front = d + 0.002;
  } else if (g.shape == S::Painted) {   // a moulded frame on the fascia
    const double fw = g.hw, fh = hh * 0.94, k0 = code(PAINT), kf = code(face, V3{1.0, 0.9, 0.72});
    if (lit) out.quad({P(-fw, -fh, 0.003), P(fw, -fh, 0.003), P(fw, fh, 0.003), P(-fw, fh, 0.003)}, nf, {V2{-1, -1}, V2{1, -1}, V2{1, 1}, V2{-1, 1}}, g.back, kf);
    flat(-fw, fw, fh - 0.018, fh, 0.018, g.rim, k0); flat(-fw, fw, -fh, -fh + 0.018, 0.018, g.rim, k0); flat(-fw, -fw + 0.018, -fh + 0.018, fh - 0.018, 0.018, g.rim, k0); flat(fw - 0.018, fw, -fh + 0.018, fh - 0.018, 0.018, g.rim, k0);
    at.t0 = g.t - fw; at.t1 = g.t + fw;
  }
  if (lit && face == SPOT_FACE) {   // the lamps over it
    const double sw = g.shape == S::Painted ? g.hw : hw; const int n = std::max(1, (int)std::lround(sw * 2 / 1.3));
    for (int k = 0; k < n; k++) { const double x = -sw + sw * 2 * (k + 0.5) / n; out.quad({P(x - 0.01, hh, 0.2), P(x + 0.01, hh, 0.2), P(x + 0.01, hh, 0), P(x - 0.01, hh, 0)}, {0, 1, 0}, UV0, V3{0.08, 0.08, 0.08}, code(PAINT)); out.quad({P(x + 0.004, hh - 0.014, 0.2), P(x + 0.004, hh - 0.014, 0), P(x + 0.004, hh, 0), P(x + 0.004, hh, 0.2)}, {W.ux, 0, W.uz}, UV0, V3{0.08, 0.08, 0.08}, code(PAINT)); box(x - 0.045, x + 0.045, hh - 0.055, hh - 0.005, 0.18, 0.26, V3{0.9, 0.82, 0.65}, code(LAMP)); }
  }
  // the words: raised ones over their own shadow
  std::vector<letters::GQuad> q; letters::Pen pen{G, q};
  const double base = T.lines.size() > 1 ? T.em * 0.52 : 0, down = g.shape == S::Arch ? hh * 0.14 : 0;
  for (size_t i = 0; i < T.lines.size(); i++) pen.fill(g.face, T.lines[i], 0, down + (T.lines.size() > 1 ? (i ? base : -base) : 0) + T.em * 0.03, T.em, T.track);
  if (aside) { const double sw = pen.width(plain, second, small, trackOf(plain) * small), gap = (2 * hw - T.width - sw) / 3; for (auto& e : q) for (auto& p : e.p) p[0] += -hw + gap + T.width / 2; pen.fill(plain, second, hw - gap - sw / 2, T.em * 0.03, small, trackOf(plain) * small); }
  else if (!second.empty()) { for (auto& e : q) for (auto& p : e.p) p[1] -= room * 0.13; pen.fill(plain, second, 0, down + room * 0.31, small, trackOf(plain) * small); }
  const bool raised = g.shape == S::Raised || (g.shape == S::Painted && !paris); const double lift = raised ? 0.032 : LIFT;
  const auto lay = [&](double d, double sx, double sy, const V3& c, double k) { for (const auto& e : q) out.quad({P(e.p[0][0] + sx, -e.p[0][1] + sy, d), P(e.p[1][0] + sx, -e.p[1][1] + sy, d), P(e.p[2][0] + sx, -e.p[2][1] + sy, d), P(e.p[3][0] + sx, -e.p[3][1] + sy, d)}, nf, {V2{e.uv[0][0], e.uv[0][1]}, V2{e.uv[1][0], e.uv[1][1]}, V2{e.uv[2][0], e.uv[2][1]}, V2{e.uv[3][0], e.uv[3][1]}}, c, k); };
  if (raised) lay(front + 0.004, 0.014, -0.02, lit ? V3{1.0, 0.85, 0.6} : V3{g.back[0] * 0.35, g.back[1] * 0.35, g.back[2] * 0.35}, code(lit ? LIT_LETTER : LETTER));   // (its shadow; lit: the light behind it)
  if (neon) lay(front + 0.004, 0.012, -0.016, black, code(LETTER));
  const V3 on = g.shape == S::Wall || (alone && s.out < 0.05) ? V3{0, 0, 0} : V3{std::max(0.02, g.back[0]), std::max(0.02, g.back[1]), std::max(0.02, g.back[2])};   // (what is behind the letters; none said on bare stone: cut out hard)
  lay(front + lift, 0, 0, g.ink, code(neon ? (lit ? TUBE : LETTER) : lit && !raised ? LIT_LETTER : g.shape == S::Wall && s.out < 0.05 ? WALL_PAINT : LETTER, on));
  out.uvs2.resize(out.vertexCount() * 2, 0); const double num = 0.02 + 0.96 * shop_wish::chance(s.seed, 991);
  for (size_t v = v0; v < out.vertexCount(); v++) out.uvs2[v * 2] = num;   // (the tile is added by the caller)
  return true;
}

/** a sign at right angles to the wall on an iron bracket, before the shop's post: round, shield, board or, late places, neon; the chemist's cross and the tobacconist's red diamond */
TUNE(double, BLADE_FOOT, 2.35); TUNE(double, BLADE_H, 0.62);
inline bool blade(MeshBuilder& out, const letters::Glyphs& G, const Place& W, const shop_wish::Span& s, const std::string& name, bool paris, double floor, Rect& at) {
  const bool cross = s.trade == "pharmacie", carotte = paris && s.trade == "tabac"; if (!s.sign.blade) return false;
  const double t = s.t1 - 0.17, lo = std::max(floor + BLADE_FOOT, s.head - 0.1), hi = std::min(s.band - 0.05, lo + (cross || carotte ? 0.85 : (double)BLADE_H)); if (hi - lo < 0.42) return false;
  const size_t v0 = out.vertexCount(); const double hh = (hi - lo) / 2, yc = (lo + hi) / 2, r = hh, o0 = s.out + 0.2, xc = o0 + r;
  const auto P = [&](double o, double y, double a) -> V3 { return {W.ax + W.ux * (t + a) + W.nx * o, W.base + y, W.az + W.uz * (t + a) + W.nz * o}; };
  const V3 u{W.ux, 0, W.uz}, mu{-W.ux, 0, -W.uz}; const std::array<V2, 4> UV0{};
  const V3 iron{0.07, 0.07, 0.075}; const uint32_t h = s.seed; const auto dice = [&](uint32_t k) { return shop_wish::chance(h, k * 7919u + 13u); };
  // a plate: its outline in (out, up) about the middle, two faces and a rim
  const auto plate = [&](const std::vector<std::array<double, 2>>& o, const V3& c, const V3& rim, double k, double th) {
    for (size_t i = 0; i < o.size(); i++) { const auto& a = o[i]; const auto& b = o[(i + 1) % o.size()];
      if (i % 2 == 0) { const auto& e = i + 1 < o.size() ? o[(i + 2) % o.size()] : o[0]; const std::array<V2, 4> U{V2{0, 0}, V2{a[0] / r, a[1] / r}, V2{b[0] / r, b[1] / r}, V2{e[0] / r, e[1] / r}};
        for (const double sd : {th, -th}) out.quad({P(xc, yc, sd), P(xc + a[0], yc + a[1], sd), P(xc + b[0], yc + b[1], sd), P(xc + e[0], yc + e[1], sd)}, sd > 0 ? u : mu, U, c, k); }
      const double ex = b[0] - a[0], ey = b[1] - a[1], l = std::hypot(ex, ey); if (l < 1e-6) continue; out.quad({P(xc + a[0], yc + a[1], -th), P(xc + b[0], yc + b[1], -th), P(xc + b[0], yc + b[1], th), P(xc + a[0], yc + a[1], th)}, {W.nx * ey / l, -ex / l, W.nz * ey / l}, UV0, rim, code(PAINT)); }
  };
  V3 behind{0.75, 0.05, 0.05};   // (the plate's colour, for the letters' edges)
  const auto word = [&](const std::string& w, double wide, double high, const V3& ink, Mode m, double th, int face) {
    std::vector<letters::GQuad> q; letters::Pen pen{G, q}; const double em = std::min(high, wide / std::max(1e-6, pen.width(face, w, 1))); if (em < 0.075) return false; pen.fill(face, w, 0, em * 0.03, em);
    for (const int side : {1, -1}) for (const auto& e : q) { const auto X = [&](int i) { return P(xc - side * e.p[(size_t)i][0], yc - e.p[(size_t)i][1], side * (th + 0.006)); }; out.quad({X(0), X(1), X(2), X(3)}, side > 0 ? u : mu, {V2{e.uv[0][0], e.uv[0][1]}, V2{e.uv[1][0], e.uv[1][1]}, V2{e.uv[2][0], e.uv[2][1]}, V2{e.uv[3][0], e.uv[3][1]}}, ink, code(m, behind)); }
    return true;
  };
  if (cross) { const double a = r * 0.36; const auto one = [&](double f, const V3& c, double k, double th) { const double R = r * f, A = a * f; plate({{-A, -R}, {A, -R}, {A, R}, {-A, R}}, c, iron, k, th); plate({{-R, -A}, {-A, -A}, {-A, A}, {-R, A}}, c, iron, k, th); plate({{A, -A}, {R, -A}, {R, A}, {A, A}}, c, iron, k, th); };
    one(1, V3{0.03, 0.10, 0.06}, code(HALO_FACE, V3{0.1, 1, 0.35}), 0.05); one(0.86, V3{0.10, 0.85, 0.32}, code(TUBE), 0.058); one(0.66, V3{0.03, 0.16, 0.08}, code(PAINT), 0.063); }
  else if (carotte) { const double w = r * 0.5; plate({{0, -r}, {w, 0}, {0, r}, {-w, 0}}, V3{0.75, 0.05, 0.05}, iron, code(BOX_FACE), 0.06); plate({{0, -r * 0.86}, {w * 0.82, 0}, {0, r * 0.86}, {-w * 0.82, 0}}, V3{0.80, 0.07, 0.06}, iron, code(BOX_FACE), 0.064); word("TABAC", w * 1.35, 0.16, V3{0.97, 0.95, 0.9}, LIT_LETTER, 0.066, NARROW); }
  else {
    std::vector<std::array<double, 2>> o; const double pick = dice(33); const bool neon = s.sign.shape == shop_wish::Sign::Neon;
    if (pick < 0.4) for (int k = 0; k < 20; k++) { const double a = 2 * M_PI * k / 20; o.push_back({r * std::cos(a), r * std::sin(a)}); }
    else if (pick < 0.65) o = {{-r * 0.8, r * 0.85}, {-r * 0.8, -r * 0.1}, {-r * 0.5, -r * 0.65}, {0, -r}, {r * 0.5, -r * 0.65}, {r * 0.8, -r * 0.1}, {r * 0.8, r * 0.85}, {0, r}};
    else o = {{-r, -r * 0.72}, {r, -r * 0.72}, {r, r * 0.72}, {-r, r * 0.72}};
    const V3 back = neon ? V3{0.05, 0.05, 0.06} : s.sign.shape == shop_wish::Sign::Raised ? V3{0.10, 0.10, 0.11} : s.sign.back, ink = s.sign.shape == shop_wish::Sign::Raised ? V3{0.95, 0.93, 0.88} : s.sign.ink;
    behind = {std::max(0.02, back[0]), std::max(0.02, back[1]), std::max(0.02, back[2])}; std::vector<std::array<double, 2>> in; for (const auto& p : o) in.push_back({p[0] * 0.9, p[1] * 0.9});
    const std::string w = signs::firstWord(name); const size_t mark = out.vertexCount(), im = out.indices.size();
    plate(o, s.sign.rim, iron, neon ? code(TUBE) : code(PAINT), 0.018); plate(in, back, iron, code(neon ? HALO_FACE : s.sign.glow ? SPOT_FACE : PAINT, neon ? s.sign.ink : V3{1, 0.9, 0.72}), 0.022);
    if (!word(w, r * 1.62, r * 0.75, ink, neon ? TUBE : s.sign.glow ? LIT_LETTER : LETTER, 0.022, s.sign.face)) { out.positions.resize(mark * 3); out.normals.resize(mark * 3); out.uvs.resize(mark * 2); out.colors.resize(mark * 4); out.indices.resize(im); return false; }
  }
  // the bracket: an arm over it and a brace
  const auto bar = [&](double o1, double y1, double o2, double y2) { for (const double a : {0.012, -0.012}) { const V3& n = a > 0 ? u : mu; out.quad({P(o1, y1 - 0.012, a), P(o2, y2 - 0.012, a), P(o2, y2 + 0.012, a), P(o1, y1 + 0.012, a)}, n, UV0, iron, code(PAINT)); } };
  const double top = yc + r; bar(s.out, top + 0.03, xc + r * 0.8, top + 0.03); bar(s.out, top - 0.2, o0 + 0.02, top + 0.02);
  out.uvs2.resize(out.vertexCount() * 2, 0); const double num = 0.02 + 0.96 * shop_wish::chance(s.seed, 991); for (size_t v = v0; v < out.vertexCount(); v++) out.uvs2[v * 2] = num;
  at = {t - 0.03, t + 0.03, lo, top + 0.042};
  return true;
}

/** what stands out further, San Francisco mostly: the name on an awning's hanging edge, a tall blade up the wall, a theatre's lit canopy over the pavement. `at`: the blade's or the canopy's place on the wall */
inline bool extras(MeshBuilder& out, const letters::Glyphs& G, const Place& W, const shop_wish::Span& s, const std::string& name, bool paris, Rect& at) {
  const auto& g = s.sign; if (name.empty() || s.shut) return false; const size_t v0 = out.vertexCount(); bool did = false;
  const V3 nf{W.nx, 0, W.nz}, nb{-W.nx, 0, -W.nz}, u{W.ux, 0, W.uz}, mu{-W.ux, 0, -W.uz}, white{0.95, 0.93, 0.88}, iron{0.07, 0.07, 0.075}; const std::array<V2, 4> UV0{}, FULL{V2{-1, -1}, V2{1, -1}, V2{1, 1}, V2{-1, 1}};
  const auto P = [&](double t, double y, double o) -> V3 { return {W.ax + W.ux * t + W.nx * o, W.base + y, W.az + W.uz * t + W.nz * o}; };
  // letters about (c, y): facing out at depth o, or along the wall (side +1 / -1) at place t with c the depth
  const auto lay = [&](const std::vector<letters::GQuad>& q, const std::function<V3(double, double)>& X, const V3& n, const V3& ink, double k) { for (const auto& e : q) out.quad({X(e.p[0][0], -e.p[0][1]), X(e.p[1][0], -e.p[1][1]), X(e.p[2][0], -e.p[2][1]), X(e.p[3][0], -e.p[3][1])}, n, {V2{e.uv[0][0], e.uv[0][1]}, V2{e.uv[1][0], e.uv[1][1]}, V2{e.uv[2][0], e.uv[2][1]}, V2{e.uv[3][0], e.uv[3][1]}}, ink, k); };
  std::vector<letters::GQuad> q; letters::Pen pen{G, q};
  if (g.valance > 0 && s.awning[1] > 0) {   // on the awning
    const double h = g.valance, wide = s.t1 - s.t0 - 0.5; const int st = g.face; const Text T = [&] { Text t = fit(G, st, name, wide * 2, h * 2); if (t.lines.size() > 1) t.lines = {t.lines[0] + " " + t.lines[1]}; return t; }();
    if (!T.lines.empty()) { const double em = std::min(h * 0.62, wide / std::max(1e-6, pen.width(st, T.lines[0], 1, trackOf(st)))); if (em > 0.1) { pen.fill(st, T.lines[0], 0, 0, em, trackOf(st) * em); const double t = (s.t0 + s.t1) / 2, y = s.awning[0] + h / 2; lay(q, [&](double x, double v) { return P(t + x, y + v, s.awning[1] + 0.006); }, nf, white, code(LETTER)); did = true; } }
  }
  static const std::array<V3, 4> TUBES{V3{1.0, 0.16, 0.20}, V3{0.20, 0.75, 1.0}, V3{1.0, 0.50, 0.10}, V3{0.25, 1.0, 0.40}};
  static const std::array<V3, 4> PLATE{V3{0.32, 0.04, 0.05}, V3{0.05, 0.10, 0.22}, V3{0.05, 0.20, 0.15}, V3{0.09, 0.08, 0.09}};
  const V3 tube = TUBES[(size_t)(shop_wish::chance(s.seed, 81) * 4) % 4], back = PLATE[(size_t)(shop_wish::chance(s.seed, 82) * 4) % 4];
  if (g.tall > 1) {   // the letters one under the other between two tubes
    std::string w = s.trade == "hall-lobby" && s.kind != "theatre" && signs::toUpper(name).find("HOTEL") != std::string::npos ? "HOTEL" : signs::toUpper(name); if (w.rfind("THE ", 0) == 0) w = w.substr(4);
    std::vector<uint32_t> cs; for (const uint32_t c : signs::codepoints(w)) { if (cs.size() >= 4 && c == ' ') break; cs.push_back(c); }
    const double t = s.t1 - 0.17, lo = std::max(s.band - 0.3, W.floor + BLADE_FOOT), hi = g.tall, o0 = s.out + 0.16, o1 = o0 + 0.62, oc = (o0 + o1) / 2, em = std::min(0.46, (hi - lo - 0.3) / (double)std::max<size_t>(1, cs.size()) / 0.98), th = 0.07;
    if (cs.size() >= 3 && cs.size() <= 11 && em > 0.2) {
      const double H = std::min(hi - lo, em * 0.98 * (double)cs.size() + 0.3), y1 = lo + H, step = (H - 0.3) / (double)cs.size();
      for (const int sd : {1, -1}) { const V3& n = sd > 0 ? u : mu; const double a = t + sd * th;
        out.quad({P(a, lo, o0), P(a, lo, o1), P(a, y1, o1), P(a, y1, o0)}, n, FULL, back, code(HALO_FACE, tube));
        for (const double o : {o0 + 0.035, o1 - 0.055}) out.quad({P(a + sd * 0.012, lo + 0.05, o), P(a + sd * 0.012, lo + 0.05, o + 0.02), P(a + sd * 0.012, y1 - 0.05, o + 0.02), P(a + sd * 0.012, y1 - 0.05, o)}, n, UV0, tube, code(TUBE));
        for (size_t i = 0; i < cs.size(); i++) { std::vector<letters::GQuad> one; letters::Pen p{G, one}; const letters::Glyph* gl = G.get(NARROW, cs[i]); if (!gl || !gl->box) continue; const double e = std::min(em, 0.44 / std::max(0.3, gl->w / G.base)), k = e / G.base; const double x0 = -gl->w * k / 2, yy = gl->oy * k;
          const double U0 = gl->x / G.W, V0 = gl->y / G.H, U1 = (gl->x + gl->w) / G.W, V1 = (gl->y + gl->h) / G.H; one.push_back({{std::array<double, 2>{x0, yy + gl->h * k}, {x0 + gl->w * k, yy + gl->h * k}, {x0 + gl->w * k, yy}, {x0, yy}}, {{{U0, V1}, {U1, V1}, {U1, V0}, {U0, V0}}}});
          const double cy = y1 - 0.15 - step * ((double)i + 0.5); lay(one, [&](double x, double v) { return P(a + sd * 0.012, cy + v, oc - sd * x); }, n, white, code(LIT_LETTER, back)); } }
      out.quad({P(t + th, lo, o1), P(t - th, lo, o1), P(t - th, y1, o1), P(t + th, y1, o1)}, nf, UV0, iron, code(PAINT)); out.quad({P(t - th, y1, o0), P(t + th, y1, o0), P(t + th, y1, o1), P(t - th, y1, o1)}, {0, 1, 0}, UV0, iron, code(PAINT)); out.quad({P(t - th, lo, o0), P(t + th, lo, o0), P(t + th, lo, o1), P(t - th, lo, o1)}, {0, -1, 0}, UV0, iron, code(PAINT));
      for (const double y : {lo + 0.3, y1 - 0.3}) for (const int sd : {1, -1}) out.quad({P(t + sd * 0.02, y - 0.025, 0), P(t + sd * 0.02, y - 0.025, o0), P(t + sd * 0.02, y + 0.025, o0), P(t + sd * 0.02, y + 0.025, 0)}, sd > 0 ? u : mu, UV0, iron, code(PAINT));
      at = {t - th, t + th, lo, y1}; did = true;
    }
  }
  if (g.marquee > 0) {   // a lit box with the name on three sides, tubes along its edges, bulbs under it
    const double x0 = std::max(s.t0 + 0.1, (s.t0 + s.t1) / 2 - 4.5), x1 = std::min(s.t1 - 0.45, (s.t0 + s.t1) / 2 + 4.5), y0 = s.head + 0.05, y1 = std::min(s.band - 0.04, y0 + 0.95), R = g.marquee, m = (x0 + x1) / 2, h = y1 - y0; const V3 pale{0.93, 0.90, 0.80}, ink{0.10, 0.05, 0.05};
    if (h > 0.35 && x1 - x0 > 1.5) {
      const double kb = code(BOX_FACE), kt = code(TUBE);
      out.quad({P(x0, y0, R), P(x1, y0, R), P(x1, y1, R), P(x0, y1, R)}, nf, FULL, pale, kb);
      for (const int sd : {1, -1}) { const double x = sd > 0 ? x1 : x0; out.quad({P(x, y0, 0), P(x, y0, R), P(x, y1, R), P(x, y1, 0)}, sd > 0 ? u : mu, FULL, pale, kb); }
      out.quad({P(x0, y1, 0), P(x1, y1, 0), P(x1, y1, R), P(x0, y1, R)}, {0, 1, 0}, UV0, back, code(PAINT)); out.quad({P(x0, y0, 0), P(x1, y0, 0), P(x1, y0, R), P(x0, y0, R)}, {0, -1, 0}, UV0, V3{0.75, 0.62, 0.42}, code(BOX_FACE));
      for (const double y : {y0, y1 - 0.07}) { out.quad({P(x0 - 0.02, y, R + 0.02), P(x1 + 0.02, y, R + 0.02), P(x1 + 0.02, y + 0.07, R + 0.02), P(x0 - 0.02, y + 0.07, R + 0.02)}, nf, UV0, tube, kt); for (const int sd : {1, -1}) { const double x = sd > 0 ? x1 + 0.02 : x0 - 0.02; out.quad({P(x, y, 0), P(x, y, R + 0.02), P(x, y + 0.07, R + 0.02), P(x, y + 0.07, 0)}, sd > 0 ? u : mu, UV0, tube, kt); } }
      for (int i = 0; i < (int)((x1 - x0) / 0.5); i++) { const double x = x0 + 0.25 + i * 0.5, o = R - 0.18; out.quad({P(x - 0.04, y0 - 0.012, o - 0.04), P(x + 0.04, y0 - 0.012, o - 0.04), P(x + 0.04, y0 - 0.012, o + 0.04), P(x - 0.04, y0 - 0.012, o + 0.04)}, {0, -1, 0}, UV0, V3{1.0, 0.86, 0.6}, code(LAMP)); }
      const Text T = fit(G, NARROW, name, (x1 - x0) * 0.92, h * 0.95); q.clear(); for (size_t i = 0; i < T.lines.size(); i++) pen.fill(NARROW, T.lines[i], 0, T.lines.size() > 1 ? (i ? 0.52 : -0.52) * T.em : 0, T.em, T.track);
      lay(q, [&](double x, double v) { return P(m + x, (y0 + y1) / 2 + v, R + 0.008); }, nf, ink, code(LETTER, pale));
      const Text T2 = fit(G, NARROW, name, R * 0.9, h * 0.95); q.clear(); for (size_t i = 0; i < T2.lines.size(); i++) pen.fill(NARROW, T2.lines[i], 0, T2.lines.size() > 1 ? (i ? 0.52 : -0.52) * T2.em : 0, T2.em, T2.track);
      for (const int sd : {1, -1}) lay(q, [&](double x, double v) { return P(sd > 0 ? x1 + 0.008 : x0 - 0.008, (y0 + y1) / 2 + v, R / 2 - sd * x); }, sd > 0 ? u : mu, ink, code(LETTER, pale));
      if (!(g.tall > 1)) at = {x0, x1, y0, y1}; did = true;
    }
  }
  out.uvs2.resize(out.vertexCount() * 2, 0); const double num = 0.02 + 0.96 * shop_wish::chance(s.seed, 991); for (size_t v = v0; v < out.vertexCount(); v++) out.uvs2[v * 2] = num; (void)nb; (void)paris;
  return did;
}

/** big letters painted long ago on a wall with no windows (San Francisco): the name of a shop of the building */
inline bool painted(MeshBuilder& out, const letters::Glyphs& G, const Place& W, double len, double top, const std::string& name, uint32_t seed) {
  const double hh = std::min(1.3, (top - 4.5) / 2), y = top - 1.0 - hh; if (hh < 0.6 || len < 6) return false; const int st = shop_wish::chance(seed, 91) < 0.5 ? (int)SLAB : (int)NARROW; const size_t v0 = out.vertexCount();
  std::vector<letters::GQuad> q; letters::Pen pen{G, q}; const std::string w = signs::toUpper(name); const std::vector<std::string> words = letters::splitSpace(w); const size_t k = words.size() > 1 ? letters::evenSplit(words) : words.size();
  std::vector<std::string> L{letters::joinRange(words, 0, k)}; if (k < words.size()) L.push_back(letters::joinRange(words, k, words.size())); double em = 1.5 * hh / (double)L.size();
  for (const auto& l : L) em = std::min(em, std::min(len * 0.8, 9.0) / std::max(1e-6, pen.width(st, l, 1, 0.03))); if (em < 0.35) return false;
  static const std::array<V3, 3> INK{V3{0.88, 0.85, 0.77}, V3{0.16, 0.20, 0.30}, V3{0.45, 0.13, 0.09}}; const V3 ink = INK[(size_t)(shop_wish::chance(seed, 92) * 3) % 3];
  for (size_t i = 0; i < L.size(); i++) pen.fill(st, L[i], 0, ((double)i - ((double)L.size() - 1) / 2) * em * 1.15, em, 0.03 * em);
  for (const auto& e : q) { const auto X = [&](size_t i) -> V3 { const double t = len / 2 + e.p[i][0]; return {W.ax + W.ux * t + W.nx * 0.02, W.base + y - e.p[i][1], W.az + W.uz * t + W.nz * 0.02}; }; out.quad({X(0), X(1), X(2), X(3)}, {W.nx, 0, W.nz}, {V2{e.uv[0][0], e.uv[0][1]}, V2{e.uv[1][0], e.uv[1][1]}, V2{e.uv[2][0], e.uv[2][1]}, V2{e.uv[3][0], e.uv[3][1]}}, ink, code(WALL_PAINT)); }
  out.uvs2.resize(out.vertexCount() * 2, 0); for (size_t v = v0; v < out.vertexCount(); v++) out.uvs2[v * 2] = 0.02 + 0.96 * shop_wish::chance(seed, 991);
  return true;
}

/** what hangs on the glass and in it: a glowing OUVERT / OPEN, a picture of the trade, a painted name, menus and posters, the opening hours, card stickers. Each only on some; one quad each (signs-port.gdshaderinc draws them) */
TUNE(double, OPEN_SF, 0.45); TUNE(double, OPEN_PARIS, 0.22); TUNE(double, PICTURE_SHARE, 0.35); TUNE(double, GLASS_NAME, 0.3); TUNE(double, MENU_SHARE, 0.75); TUNE(double, POSTER_SHARE, 0.4);
inline int pictureOf(const shop_wish::Span& s) {   // (signs-port.gdshaderinc shopPicture)
  static const std::vector<std::pair<const char*, int>> k{{"pizza", 0}, {"coffee", 1}, {"coffee-shop", 1}, {"cafe", 1}, {"cafe-zinc", 1}, {"salon-the", 1}, {"boulangerie", 2}, {"patisserie", 2}, {"bakery", 2}, {"fleuriste", 3}, {"florist", 3}, {"hair", 4}, {"caviste", 5}, {"liquor", 5}, {"bar", 5}, {"wine", 5}, {"fish", 6}, {"librairie", 7}, {"books", 7}, {"opticien", 8}, {"optician", 8}, {"asian", 9}, {"chinese", 9}, {"clothes", 10}, {"mode", 10}, {"jewels", 11}};
  for (const auto& q : k) if (s.kind == q.first) return q.second; for (const auto& q : k) if (s.trade == q.first) return q.second; return -1;
}
inline void glass(MeshBuilder& out, const letters::Glyphs& G, const Place& W, const shop_wish::Span& s, const std::string& name, bool paris) {
  if (s.shut || s.room < 0 || s.g1 - s.g0 < 1.2) return; const size_t v0 = out.vertexCount(); const V3 nf{W.nx, 0, W.nz}; const auto dice = [&](uint32_t k) { return shop_wish::chance(s.seed, k * 7919u + 13u); };
  const auto P = [&](double t, double y, double d) -> V3 { return {W.ax + W.ux * t + W.nx * d, W.base + y, W.az + W.uz * t + W.nz * d}; };
  const auto put = [&](double t, double y, double hw, double hh, double d, const V3& c, Mode m, int id) { const double q = -(1 + (double)m * 262144 + id); out.quad({P(t - hw, y - hh, d), P(t + hw, y - hh, d), P(t + hw, y + hh, d), P(t - hw, y + hh, d)}, nf, {V2{-1, -1}, V2{1, -1}, V2{1, 1}, V2{-1, 1}}, c, q); };
  size_t open0 = 0, open1 = 0; std::vector<letters::GQuad> q; letters::Pen pen{G, q};
  const auto lay = [&](double t, double y, double d, const V3& ink, double k) { for (const auto& e : q) { const auto X = [&](size_t i) { return P(t + e.p[i][0], y - e.p[i][1], d); }; out.quad({X(0), X(1), X(2), X(3)}, nf, {V2{e.uv[0][0], e.uv[0][1]}, V2{e.uv[1][0], e.uv[1][1]}, V2{e.uv[2][0], e.uv[2][1]}, V2{e.uv[3][0], e.uv[3][1]}}, ink, k); } q.clear(); };
  const bool door = s.d1 > s.d0; double a = s.g0, b = s.g1; if (door) { if (s.d0 - s.g0 > s.g1 - s.d1) b = s.d0; else a = s.d1; } a += 0.1; b -= 0.1;   // the widest pane, a..b
  const double top = s.lintel - 0.08, wide = b - a, floor = s.sill - 0.4; const bool eat = isOneOf(s.trade, {"restaurant", "bistrot", "diner", "asian", "chinese", "pizza", "cafe", "cafe-zinc", "taqueria"}); double l = a + 0.12, rr = b - 0.12;
  if (dice(70) < (paris ? (double)OPEN_PARIS : (double)OPEN_SF) && wide > 1) {   // it glows by day too
    const double hw = paris ? 0.34 : 0.27, hh = 0.13, t = rr - hw, y = top - hh; const bool blue = dice(71) < 0.6; const V3 red{1.0, 0.14, 0.10}, ring = blue ? V3{0.15, 0.45, 1.0} : red, word = blue ? red : V3{0.2, 1.0, 0.45};
    put(t, y, hw, hh, 0.012, ring, OPEN_FRAME, (int)std::lround(hw / hh * 8)); const size_t v1 = out.vertexCount() - 4; const std::string w = paris ? "OUVERT" : "OPEN"; const double em = std::min(0.17, 2 * hw * 0.74 / pen.width(NEON_FACE, w, 1)); pen.fill(NEON_FACE, w, 0, 0, em); lay(t, y, 0.018, word, -(1 + (double)OPEN_WORD * 262144)); rr -= 2 * hw + 0.12; open0 = v1; open1 = out.vertexCount();
  }
  // shelves of goods low behind the panes
  if (isOneOf(s.trade, {"pharmacie", "pharmacy", "epicerie", "corner", "liquor"}) && dice(87) < 0.65) for (const auto& w : {std::array<double, 2>{s.g0, door ? s.d0 : s.g1}, std::array<double, 2>{door ? s.d1 : s.g1, s.g1}}) if (w[1] - w[0] > 0.5) { const double hh = 0.26; put((w[0] + w[1]) / 2, s.sill + hh, (w[1] - w[0]) / 2 - 0.05, hh, 0.004, V3{dice(88), dice(89), s.trade[0] == 'p' ? 1.0 : 0.0}, PAPER, 5 + 8 * (int)std::lround((w[1] - w[0]) * 10)); }
  const V3 pale = dice(72) < 0.6 ? V3{0.88, 0.86, 0.80} : V3{0.80, 0.62, 0.26}; const int pic = pictureOf(s);
  if (pic >= 0 && dice(73) < PICTURE_SHARE && rr - l > 0.6) { static const std::array<V3, 4> C{V3{0.70, 0.07, 0.07}, V3{0.05, 0.32, 0.18}, V3{0.86, 0.84, 0.78}, V3{0.80, 0.62, 0.26}}; put(l + 0.23, top - 0.24, 0.23, 0.23, 0.01, C[(size_t)(dice(74) * 4) % 4], PICTURE, pic); l += 0.6; }
  if (!name.empty() && dice(75) < GLASS_NAME && wide > 1.3) {   // painted on the pane, where the eye is
    const Text T = fit(G, s.sign.face, name, wide * 0.72, 0.42); if (!T.lines.empty()) { const double em = std::min(T.em, 0.2), y = std::min(top - 0.62, s.sill + (s.lintel - s.sill) * 0.56); for (size_t i = 0; i < T.lines.size(); i++) pen.fill(s.sign.face, T.lines[i], 0, T.lines.size() > 1 ? (i ? 0.62 : -0.62) * em : 0, em, trackOf(s.sign.face) * em); lay((a + b) / 2, y, 0.008, pale, code(LETTER)); }
  }
  const double side = door && b <= s.d0 ? b - 0.02 : a + 0.02, in = door && b <= s.d0 ? -1 : 1;   // by the door
  if (eat && dice(76) < MENU_SHARE) { const int n = dice(77) < 0.4 ? 2 : 1; for (int k = 0; k < n; k++) put(side + in * (0.14 + 0.32 * k), floor + 1.38, 0.115, 0.165, 0.009, dice(78) < 0.5 ? V3{0.55, 0.06, 0.06} : V3{0.06, 0.25, 0.15}, PAPER, 0); }
  else if (dice(76) < POSTER_SHARE) { const double hh = 0.26 + 0.09 * dice(79); put(side + in * (0.08 + hh * 0.7), floor + 1.22, hh * 0.7, hh, 0.009, V3{dice(80), dice(81), dice(82)}, PAPER, 1); if (dice(83) < 0.4) put(side + in * (0.28 + hh * 1.4), floor + 1.42, 0.105, 0.148, 0.009, V3{0.6, 0.08, 0.06}, PAPER, 4); }
  if (door && !s.leaf) { const double m = (s.d0 + s.d1) / 2; if (dice(84) < 0.75) put(m, floor + 1.5, 0.12, 0.17, 0.009, dice(85) < 0.7 ? V3{0.9, 0.89, 0.85} : V3{0.8, 0.62, 0.26}, PAPER, 2); if (dice(86) < 0.6) put(m, floor + 1.08, 0.13, 0.026, 0.009, V3{1, 1, 1}, PAPER, 3); }
  out.uvs2.resize(out.vertexCount() * 2, 0); const double num = 0.02 + 0.96 * shop_wish::chance(s.seed, 991); for (size_t v = v0; v < out.vertexCount(); v++) out.uvs2[v * 2] = v >= open0 && v < open1 ? 0.001 + 0.998 * dice(44) : num;   // (44: the number that says whether the shop is open after dark, shopLevel)
}

/** the light a lit shop throws on the pavement before it: warm from the window, or its neon's colour. For shaders/lamp-glow.gdshaderinc (alpha -1); by night only, nothing for a shut one or one whose lamps are out */
TUNE(double, GLEAM_OUT, 3.6); TUNE(double, GLEAM_LIFT, 0.2);
template <class HeightAt> inline void gleam(MeshBuilder& m, const Place& W, const shop_wish::Span& s, HeightAt&& heightAt) {
  const auto& g = s.sign; const bool neon = g.glow && g.shape == shop_wish::Sign::Neon, tube = g.tall > 1 || g.marquee > 0; if (s.shut || (!neon && !tube && shop_wish::chance(s.seed, 95) < 0.35)) return;
  static const std::array<V3, 4> TUBES{V3{1.0, 0.16, 0.20}, V3{0.20, 0.75, 1.0}, V3{1.0, 0.50, 0.10}, V3{0.25, 1.0, 0.40}}; const V3 warm{0.62, 0.44, 0.24}; V3 c = warm;
  if (neon || tube) { const V3 t = neon ? V3{g.ink[0], g.ink[1], g.ink[2]} : TUBES[(size_t)(shop_wish::chance(s.seed, 81) * 4) % 4]; for (int k = 0; k < 3; k++) c[k] = 0.35 * warm[k] + 0.75 * t[k]; }
  const double t0 = s.t0 - 0.8, t1 = s.t1 + 0.8, out = GLEAM_OUT + (tube ? 1.2 : 0); const int nt = 4, no = 3; const uint32_t b = (uint32_t)(m.positions.size() / 3);
  for (int j = 0; j <= no; j++) for (int i = 0; i <= nt; i++) { const double t = t0 + (t1 - t0) * i / nt, o = 0.05 + out * j / no, x = W.ax + W.ux * t + W.nx * o, z = W.az + W.uz * t + W.nz * o; m.positions.insert(m.positions.end(), {x, heightAt(x, z) + GLEAM_LIFT, z}); m.colors.insert(m.colors.end(), {c[0], c[1], c[2], -1.0}); m.uvs.insert(m.uvs.end(), {2.0 * i / nt - 1, (double)j / no}); }
  for (int j = 0; j < no; j++) for (int i = 0; i < nt; i++) { const uint32_t a = b + (uint32_t)(j * (nt + 1) + i), d = a + nt + 1; m.indices.insert(m.indices.end(), {a, a + 1, d + 1, a, d + 1, d}); }
}
}  // namespace shop_signs
}  // namespace geo
