// shop_display.hpp -- what stands right behind a shop's glass, hangs in it and is stuck on it, all by the shop's trade: near things (cards with depth: tools/shop-interiors/near.py), neon, pictures,
// the painted name, menus, posters, hours, card stickers; and the chalk board before a Paris eating place. shaders/signs-port.gdshaderinc draws them. Pure logic, header-only (tests/poi_bays_test.cpp).
#pragma once
#include <array>
#include <string>
#include <vector>
#include "shop_signs.hpp"
#include "shop_things.hpp"

namespace geo {
namespace shop_display {
using Mode = shop_signs::Mode;

TUNE(double, OPEN_SF, 0.45); TUNE(double, OPEN_PARIS, 0.5);   // (Paris: only a kebab, a late grocery, a phone shop: the owner)
TUNE(double, NEON_PIC_SF, 0.28); TUNE(double, NEON_PIC_PARIS, 0.07); TUNE(double, PICTURE_SHARE, 0.3); TUNE(double, GLASS_NAME, 0.42); TUNE(double, MENU_SHARE, 0.75); TUNE(double, POSTER_SHARE, 0.4); TUNE(double, CARD_SHARE, 0.5);
TUNE(double, CLUTTER_SF, 0.85); TUNE(double, CLUTTER_PARIS, 0.7); TUNE(double, NOTICES, 0.6); TUNE(double, PLANT_SHARE, 0.3); TUNE(double, CAT_SHARE, 0.09); TUNE(double, PRICES, 0.6);
TUNE(double, CHALK_SHARE, 0.55); TUNE(double, CHALK_PAVE, 2.3);

/** the pictures, as a decal and as a neon tube (signs-port.gdshaderinc shopPicture, neonPicture); -1 none */
inline int pictureOf(const Span& s) {
  static const std::vector<std::pair<const char*, int>> k{{"pizza", 0}, {"coffee", 1}, {"coffee-shop", 1}, {"cafe", 1}, {"cafe-zinc", 1}, {"salon-the", 1}, {"boulangerie", 2}, {"patisserie", 2}, {"bakery", 2}, {"fleuriste", 3}, {"florist", 3}, {"hair", 4}, {"caviste", 5}, {"liquor", 5}, {"bar", 5}, {"wine", 5},
    {"fish", 6}, {"librairie", 7}, {"books", 7}, {"opticien", 8}, {"optician", 8}, {"asian", 9}, {"chinese", 9}, {"clothes", 10}, {"mode", 10}, {"jewels", 11}, {"shoes", 12}};
  for (const auto& q : k) if (s.kind == q.first) return q.second; for (const auto& q : k) if (s.trade == q.first) return q.second; return -1;
}

struct Zone { double t0, t1, y0, y1; };   // what is stuck on the glass, one thing a zone: none may touch another
inline bool touch(const Zone& a, const Zone& b, double gap = 0.02) { return a.t0 < b.t1 + gap && b.t0 < a.t1 + gap && a.y0 < b.y1 + gap && b.y0 < a.y1 + gap; }

/** all of it for one shop. zones (for the test): what sits on the glass */
inline void glass(MeshBuilder& out, const letters::Glyphs& G, const shop_signs::Place& W, const Span& s, const std::string& name, bool paris, std::vector<Zone>* zones = nullptr) {
  using namespace shop_signs;
  if (s.shut || s.room < 0 || s.g1 - s.g0 < 0.9) return; const size_t v0 = out.vertexCount(); const V3 nf{W.nx, 0, W.nz}; const auto dice = [&](uint32_t k) { return shop_wish::chance(s.seed, k * 7919u + 13u); };
  const auto P = [&](double t, double y, double d) -> V3 { return {W.ax + W.ux * t + W.nx * d, W.base + y, W.az + W.uz * t + W.nz * d}; };
  const auto quad = [&](double a, double b, double y0, double y1, double d, const V3& c, double k, double u0, double u1, double v0_, double v1) { out.quad({P(a, y0, d), P(b, y0, d), P(b, y1, d), P(a, y1, d)}, nf, {V2{u0, v0_}, V2{u1, v0_}, V2{u1, v1}, V2{u0, v1}}, c, k); };
  const auto put = [&](double t, double y, double hw, double hh, double d, const V3& c, Mode m, int id) { quad(t - hw, t + hw, y - hh, y + hh, d, c, -(1 + (double)m * 262144 + id), -1, 1, -1, 1); };
  std::vector<letters::GQuad> q; letters::Pen pen{G, q};
  const auto lay = [&](double t, double y, double d, const V3& ink, double k) { for (const auto& e : q) { const auto X = [&](size_t i) { return P(t + e.p[i][0], y - e.p[i][1], d); }; out.quad({X(0), X(1), X(2), X(3)}, nf, {V2{e.uv[0][0], e.uv[0][1]}, V2{e.uv[1][0], e.uv[1][1]}, V2{e.uv[2][0], e.uv[2][1]}, V2{e.uv[3][0], e.uv[3][1]}}, ink, k); } q.clear(); };
  std::vector<Zone> own; std::vector<Zone>& Z = zones ? *zones : own; const size_t z0 = Z.size();
  const auto take = [&](double t, double y, double hw, double hh) { const Zone z{t - hw, t + hw, y - hh, y + hh}; if (z.y0 < s.sill - 1e-9 || z.y1 > s.head || z.t0 < s.g0 || z.t1 > s.g1) return false; for (size_t i = z0; i < Z.size(); i++) if (touch(z, Z[i])) return false; Z.push_back(z); return true; };
  const bool door = s.d1 > s.d0; const std::array<std::array<double, 2>, 2> part{{{s.g0, door ? s.d0 : s.g1}, {door ? s.d1 : s.g1, s.g1}}}; const int big = part[0][1] - part[0][0] >= part[1][1] - part[1][0] ? 0 : 1;
  const double a = part[(size_t)big][0] + 0.1, b = part[(size_t)big][1] - 0.1, wide = b - a, top = s.lintel - 0.08, F = s.floor; const Display D = of(s, paris); std::vector<std::array<size_t, 2>> open;   // (open: what goes by whether the shop is open)

  // ---- behind the glass, the farthest first: a card's quad is the part of the pane it can be seen through
  { const size_t m0 = out.vertexCount();
    int cards = 0;   // (each card a hair before the last: in one plane they flickered through each other)
    const auto near = [&](const std::array<double, 2>& w, double t, double foot, int id, double depth) {
      const Thing& T = THINGS()[(size_t)id]; const double r = T.size / 2 + depth * 1.3, x0 = std::max(w[0], t - r), x1 = std::min(w[1], t + r), y0 = std::max(s.sill, foot - depth * 0.7), y1 = T.hangs ? s.head : std::min(s.head, foot + T.size + depth * 0.7); if (x1 - x0 < 0.15 || y1 - y0 < 0.1) return;
      quad(x0, x1, y0, y1, 0.0026 + 0.0004 * (cards++ % 8), V3{1, 1, 1}, -(1 + (double)NEAR * 262144 + id + 32 * std::lround(T.size * 20) + 2048 * std::lround(depth * 20) + (T.hangs ? 65536 : 0)), x0 - t, x1 - t, y0 - foot, y1 - foot); };
    size_t nth = (size_t)(dice(96) * 7);
    for (const auto& w : part) { const double L = w[1] - w[0]; if (L < 0.7) continue; const double mid = (w[0] + w[1]) / 2;
      if (D.lamp >= 0) { const int n = L > 3.4 ? 2 : 1; for (int i = 0; i < n; i++) near(w, w[0] + L * (i + 0.5) / n, F + 1.9, D.lamp, 0.7); }
      if (!D.stand.empty()) { const double size = THINGS()[(size_t)D.stand[0]].size, room = size * (size > 1.7 ? 0.9 : 1.05); const int n = std::max(1, std::min(3, (int)(L / room))); const double slip = n == 1 ? (dice(97) - 0.5) * std::max(0.0, L - size) * 0.7 : 0;
        for (int i = 0; i < n; i++) { const int id = D.stand[(nth + (size_t)i) % D.stand.size()]; near(w, w[0] + L * (i + 0.5) / n + slip, F + (THINGS()[(size_t)id].size < 0.7 ? s.sill - F : THINGS()[(size_t)id].size < 1.15 ? std::max(0.0, s.sill - F - 0.15) : 0.0), id, size > 1.7 ? 0.65 : 0.4); } nth += (size_t)n; }
      if (D.hang >= 0) { const Thing& T = THINGS()[(size_t)D.hang]; const int n = std::max(1, (int)(L / T.size)); for (int i = 0; i < n; i++) near(w, mid + (i - (n - 1) / 2.0) * T.size * 0.97, std::max(F + 1.0, s.lintel - (D.hang == GARLAND ? 1.36 : 1.17)), D.hang, 0.2); } }
    if (out.vertexCount() > m0) open.push_back({m0, out.vertexCount()}); }

  // ---- on it, the most telling first; each takes its zone or stays away
  const double by = door ? (big == 0 ? b - 0.0 : a + 0.0) : a, in = door && big == 0 ? -1 : 1, off = door ? (big == 0 ? a : b) : b;   // by: the pane's end at the door; off: its other end
  const std::string low = [&] { std::string t = name; for (char& c : t) c = (char)std::tolower((unsigned char)c); return t; }(); const auto says = [&](std::initializer_list<const char*> l) { for (const char* k : l) if (low.find(k) != std::string::npos) return true; return false; };
  const bool late = !paris ? dice(70) < OPEN_SF : dice(70) < OPEN_PARIS && says({"kebab", "phone", "alimentation", "tacos", "cyber", "grill"}); const int pic = pictureOf(s); bool glows = false;
  if (late && wide > 0.9) { const double hw = paris ? 0.34 : 0.27, hh = 0.13, t = off - in * (hw + 0.1), y = top - hh - 0.03; if (take(t, y, hw, hh)) {   // it glows by day too
    glows = true; const size_t m0 = out.vertexCount(); const bool blue = dice(71) < 0.6; const V3 red{1.0, 0.14, 0.10}, ring = blue ? V3{0.15, 0.45, 1.0} : red, word = blue ? red : V3{0.2, 1.0, 0.45};
    put(t, y, hw, hh, 0.012, ring, OPEN_FRAME, (int)std::lround(hw / hh * 8)); const std::string w = paris ? "OUVERT" : "OPEN"; const double em = std::min(0.17, 2 * hw * 0.74 / pen.width(NEON_FACE, w, 1)); pen.fill(NEON_FACE, w, 0, 0, em); lay(t, y, 0.018, word, -(1 + (double)OPEN_WORD * 262144)); open.push_back({m0, out.vertexCount()}); } }
  if (pic >= 0 && dice(98) < (paris ? (double)NEON_PIC_PARIS : (double)NEON_PIC_SF) && wide > 1.2) { const double h = 0.24, t = glows ? by + in * (h + 0.08) : off - in * (h + 0.1), y = top - h - 0.02; if (take(t, y, h, h)) { glows = true; const size_t m0 = out.vertexCount(); put(t, y, h, h, 0.014, V3{1, 1, 1}, NEON_PIC, pic); open.push_back({m0, out.vertexCount()}); } }
  const auto paper = [&](double t, double y, double hw, double hh, const V3& c, int id) { if (y + hh > s.lintel - 0.02 || y - hh < s.sill + 0.02 || !take(t, y, hw, hh)) return false; put(t, y, hw, hh, 0.009, c, PAPER, id); return true; };
  if (eats(s) && dice(76) < MENU_SHARE) { const int n = dice(77) < 0.4 ? 2 : 1; const V3 c = dice(78) < 0.5 ? V3{0.55, 0.06, 0.06} : V3{0.06, 0.25, 0.15}; for (int k = 0; k < n; k++) paper(by + in * (0.14 + 0.28 * k), F + 1.42, 0.115, 0.165, c, 0); }
  else if (dice(76) < POSTER_SHARE) { const double hh = 0.24 + 0.09 * dice(79), hw = hh * 0.7; const int n = dice(99) < 0.25 && wide > 6 * hw ? 3 : 1; for (int k = 0; k < n; k++) paper(by + in * (0.06 + hw + (2 * hw + 0.05) * k), F + 1.38, hw, hh, V3{dice(80), dice(81), dice(82)}, 1); }   // (now and then the same one three times)
  if (!name.empty() && s.sign.valance <= 0 && s.trade != "epicerie" && s.trade != "corner" && dice(75) < GLASS_NAME && wide > 1.2) {   // painted on the pane, where the eye is: between the papers and the far end
    double x0 = a, x1 = b; for (size_t i = z0; i < Z.size(); i++) if (Z[i].y0 < F + 1.7) { if (in > 0) x0 = std::max(x0, Z[i].t1 + 0.1); else x1 = std::min(x1, Z[i].t0 - 0.1); }
    const Text T = x1 - x0 > 0.8 ? fit(G, s.sign.face, name, (x1 - x0) * 0.85, 0.42) : Text{}; if (!T.lines.empty()) { const bool two = T.lines.size() > 1; const double em = std::min(T.em, 0.2), y = std::min(top - 0.72, F + 1.45), hw = T.width * em / T.em / 2; const V3 pale = dice(72) < 0.6 ? V3{0.88, 0.86, 0.80} : V3{0.80, 0.62, 0.26};
      if (em > 0.07 && take((x0 + x1) / 2, y, hw, em * (two ? 1.1 : 0.5))) { for (size_t i = 0; i < T.lines.size(); i++) pen.fill(s.sign.face, T.lines[i], 0, two ? (i ? 0.62 : -0.62) * em : 0, em, trackOf(s.sign.face) * em); lay((x0 + x1) / 2, y, 0.008, pale, code(GLASS_WORD)); } } }
  if (pic >= 0 && !glows && dice(73) < PICTURE_SHARE && wide > 0.8) { static const std::array<V3, 4> C{V3{0.70, 0.07, 0.07}, V3{0.05, 0.32, 0.18}, V3{0.86, 0.84, 0.78}, V3{0.80, 0.62, 0.26}}; const double t = off - in * 0.33, y = top - 0.26; if (take(t, y, 0.23, 0.23)) put(t, y, 0.23, 0.23, 0.01, C[(size_t)(dice(74) * 4) % 4], PICTURE, pic); }
  static const bool tidyAll = [] { const char* v = std::getenv("GP_NODOORSIDE"); return v && *v && *v != '0'; }(); const bool drug = isOneOf(s.trade, {"pharmacie", "pharmacy"}), tidy = tidyAll || drug || isOneOf(s.trade, {"mode", "clothes", "jewels", "shoes", "opticien", "optician", "bank"}) || (s.trade == "boutique" && s.kind.empty()) || isOneOf(s.kind, {"clothes", "jewels", "shoes", "optician", "bank", "gallery"});
  if (!tidy) {   // CLUTTER: what they push against the pane, a cat, a plant, prices and notices. One quad a thing: signs-port.gdshaderinc shopClutter draws it a hand's breadth behind the glass
    const auto thing = [&](double t, double y, double hw, double hh, int type, double k) { if (hw < 0.12 || !take(t, y, hw, hh)) return false; put(t, y, hw, hh, 0.0035, V3{dice(130 + (uint32_t)k), dice(140 + (uint32_t)k), dice(150 + (uint32_t)k)}, CLUTTER, type + 8 * std::min(127, (int)std::lround(hw * 20)) + 1024 * std::min(63, (int)std::lround(hh * 40))); return true; };
    const bool late = isOneOf(s.trade, {"corner", "liquor", "epicerie", "tabac"}) || isOneOf(s.kind, {"grocer", "supermarket"}), wine = isOneOf(s.trade, {"caviste", "wine", "bar", "liquor"}), food = eats(s) || isOneOf(s.trade, {"bakery", "boulangerie", "salon-the", "coffee", "coffee-shop"}), books = isOneOf(s.trade, {"books", "librairie"}); double share = (paris ? (double)CLUTTER_PARIS : (double)CLUTTER_SF) * (isOneOf(roomKind(s, paris), {"fastfood", "sandwich"}) ? 0 : food ? 0.35 : 1); uint32_t nth = 0;
    if (dice(120) < CAT_SHARE && (books || food || late || dice(121) < 0.5)) thing(a + 0.35 + (wide - 0.7) * dice(122), s.sill + 0.175, 0.35, 0.175, 4, 0);
    for (const auto& w : part) { nth++; const double L = w[1] - w[0]; if (L < 0.5 || dice(123 + nth) > share) continue; const double q = dice(126 + nth); const int type = wine ? (q < 0.8 ? 1 : 2) : books ? 3 : food ? 1 : late ? (q < 0.55 ? 0 : q < 0.8 ? 1 : 2) : q < 0.6 ? 2 : 0; const double hh = type == 0 ? (late ? 0.29 : 0.18) : type == 1 ? 0.17 : type == 3 ? 0.14 : 0.33, hw = (L / 2 - 0.05) * (late || wine || books ? 1 : 0.35 + 0.35 * dice(128 + nth));
      if (!thing((w[0] + w[1]) / 2 + (L / 2 - 0.05 - hw) * (dice(160 + nth) < 0.5 ? -1 : 1), s.sill + hh, hw, hh, type, nth)) thing(w[0] + 0.4, s.sill + hh, 0.3, hh, type, nth); }
    if (dice(129) < PLANT_SHARE) thing(off - in * 0.35, s.lintel - 0.45, 0.25, 0.42, 5, 5);
    const auto card = [&](double t, double y, double hw, double hh, const V3& rim, const V3& ink, int face, std::initializer_list<std::string> say) { if (y + hh > s.lintel - 0.02 || y - hh < s.sill + 0.02 || !take(t, y, hw, hh)) return false; put(t, y, hw, hh, 0.009, rim, PAPER, 6); double em = 2 * hh * 0.62 / (double)say.size(); for (const auto& l : say) em = std::min(em, 2 * hw * 0.82 / pen.width(face, l, 1)); double at = y + em * 0.55 * ((double)say.size() - 1); for (const auto& l : say) { pen.fill(face, l, 0, 0, em); lay(t, at, 0.013, ink, code(LETTER)); at -= em * 1.1; } return true; };
    if ((late || wine) && dice(170) < PRICES) for (uint32_t k = 0; k < 3; k++) { static const std::array<const char*, 6> F{"2,50 €", "3,90 €", "1,20 €", "5 €", "0,99 €", "7,50 €"}, D{"$2.99", "2 for $5", "$1.49", "$7.99", "99¢", "$4.50"}; const size_t i = (size_t)(dice(171 + k) * 6) % 6; card(a + wide * (0.18 + 0.30 * k + 0.08 * dice(174 + k)), s.sill + 0.78 + 0.16 * dice(177 + k), 0.13, 0.075, dice(180 + k) < 0.5 ? V3{0.90, 0.70, 0.08} : V3{0.75, 0.08, 0.06}, V3{0.10, 0.08, 0.08}, 14, {paris ? F[i] : D[i]}); }
    if (dice(183) < NOTICES * (food ? 0.7 : 1)) { const int n = 1 + (int)(dice(184) * 3.5); static const std::array<std::array<const char*, 2>, 8> FRN{{{"Chat perdu", "(il s'en fiche)"}, {"Cours de", "piano"}, {"Vide-grenier", "dimanche"}, {"On", "recrute !"}, {"Chorale", "cherche basse"}, {"Fermé le", "mardi"}, {"Pas de", "monnaie"}, {"Tirez", "la porte"}}}, SFN{{{"LOST CAT", "(he is fine)"}, {"Help", "wanted"}, {"Band needs", "drummer"}, {"Cash", "only"}, {"Room for rent", "sit down first"}, {"Back in", "5 min"}, {"No bikes", "inside"}, {"Yard sale", "Sunday"}}};
      const size_t i0 = (size_t)(dice(185) * 8); for (int k = 0; k < n; k++) for (int go = 0; go < 4; go++) { const uint32_t u = (uint32_t)(k * 4 + go); const double t = by + in * (0.18 + (wide - 0.4) * std::min(1.0, 0.16 * (k + go) + 0.1 * dice(190 + u))), y = F + 1.22 + 0.42 * dice(210 + u); if (k % 2) { if (paper(t, y, 0.105, 0.148, V3{0.2 + 0.7 * dice(230 + u), 0.25, 0.3 + 0.5 * dice(240 + u)}, 4)) break; } else { const auto& q2 = paris ? FRN[(i0 + (size_t)k) % 8] : SFN[(i0 + (size_t)k) % 8]; if (card(t, y, 0.148, 0.105, V3{0.86, 0.84, 0.76}, V3{0.10, 0.10, 0.16}, 15, {q2[0], q2[1]})) break; } } }
  }
  else if ((drug || (tidyAll && isOneOf(s.trade, {"corner", "liquor"}))) && dice(87) < 0.65) for (const auto& w : part) if (w[1] - w[0] > 0.5) { const double hh = 0.26, t = (w[0] + w[1]) / 2, hw = (w[1] - w[0]) / 2 - 0.05; if (take(t, s.sill + hh, hw, hh)) put(t, s.sill + hh, hw, hh, 0.004, V3{dice(88), dice(89), s.trade[0] == 'p' ? 1.0 : 0.0}, PAPER, 5 + 8 * (int)std::lround((w[1] - w[0]) * 10)); }   // shelves of goods
  if (door && !s.leaf) { const double m = (s.d0 + s.d1) / 2; if (dice(84) < 0.7) paper(m, F + 1.56, 0.12, 0.17, dice(85) < 0.7 ? V3{0.9, 0.89, 0.85} : V3{0.8, 0.62, 0.26}, 2); if (dice(86) < 0.6) paper(m, F + 1.08, 0.13, 0.026, V3{1, 1, 1}, 3);
    if (dice(100) < CARD_SHARE && !(late && glows)) { const bool red = dice(101) < 0.5; const double y = F + 1.27; if (paper(m, y, 0.11, 0.055, red ? V3{0.6, 0.06, 0.05} : V3{0.06, 0.2, 0.4}, 6)) { pen.fill(NARROW, paris ? "OUVERT" : "OPEN", 0, 0, 0.055); lay(m, y, 0.013, red ? V3{0.6, 0.06, 0.05} : V3{0.06, 0.2, 0.4}, code(LETTER)); } } }

  out.uvs2.resize(out.vertexCount() * 2, 0); const double num = 0.02 + 0.96 * shop_wish::chance(s.seed, 991), when = 0.001 + 0.998 * shopfront::openNumber(s);   // (44: the number that says whether the shop is open after dark, shopLevel)
  for (size_t v = v0; v < out.vertexCount(); v++) out.uvs2[v * 2] = num; for (const auto& o : open) for (size_t v = o[0]; v < o[1]; v++) out.uvs2[v * 2] = when;
}

/** the ardoise on the pavement: two boards leaning on each other, across the way so that who comes along reads it. Returns whether there is one, and where (along the wall) */
inline bool chalk(MeshBuilder& out, const letters::Glyphs& G, const shop_signs::Place& W, const Span& s, bool paris, double* where = nullptr) {
  using namespace shop_signs;
  const auto dice = [&](uint32_t k) { return shop_wish::chance(s.seed, k * 7919u + 13u); }; if (!paris || s.shut || !(eats(s) || isOneOf(s.trade, {"salon-the", "caviste"})) || s.pave < CHALK_PAVE || dice(110) > CHALK_SHARE) return false;
  const bool door = s.d1 > s.d0; const double tc = door ? (s.d0 - s.g0 > s.g1 - s.d1 ? s.d0 - 0.55 : s.d1 + 0.55) : s.t0 + 0.6, dc = std::min(1.0, s.pave - 1.5); if (tc < s.t0 + 0.3 || tc > s.t1 - 0.3) return false; if (where) *where = tc;
  const size_t v0 = out.vertexCount(); const double turn = (dice(111) - 0.5) * 0.7 + (dice(112) < 0.5 ? 0.9 : -0.9), hw = 0.29, H = 0.98, lean = 0.2; const V3 wood = dice(113) < 0.6 ? V3{0.36, 0.20, 0.10} : V3{0.07, 0.07, 0.075}, slate{0.035, 0.04, 0.042}, white{0.86, 0.86, 0.82}; static const std::array<V3, 4> INK{V3{0.95, 0.80, 0.30}, V3{0.90, 0.55, 0.60}, V3{0.55, 0.80, 0.65}, V3{0.60, 0.78, 0.92}}; const V3 gay = INK[(size_t)(dice(114) * 4) % 4];
  static const std::vector<std::array<const char*, 2>> DISH{{"Blanquette de veau", "14,50 €"}, {"Bavette, frites maison", "16 €"}, {"Risotto aux cèpes", "15 €"}, {"Confit de canard", "17 €"}, {"Dos de cabillaud", "16,50 €"}, {"Parmentier de boeuf", "13,50 €"}, {"Gigot, flageolets", "15,50 €"}}, ASIA{{"Bo bun boeuf", "11,50 €"}, {"Ramen du chef", "13 €"}, {"Soupe pho", "11 €"}, {"Porc au caramel", "12 €"}}, CAFE{{"Quiche, salade", "9,50 €"}, {"Croque-monsieur", "8,50 €"}, {"Tarte du jour", "6 €"}, {"Soupe et tartine", "9 €"}}, WINE{{"Vins au verre", "dès 5 €"}, {"Arrivage du mois", "9,90 €"}, {"Caisse de six", "54 €"}};
  const auto& L = isOneOf(s.trade, {"asian"}) ? ASIA : isOneOf(s.trade, {"cafe", "cafe-zinc", "salon-the"}) ? CAFE : s.trade == "caviste" ? WINE : DISH; const size_t at = (size_t)(dice(115) * (double)L.size()) % L.size(); std::vector<letters::GQuad> q; letters::Pen pen{G, q};
  for (int f = 0; f < 2; f++) {   // its two faces
    const double an = turn + f * 3.14159265358979, ca = std::cos(an), sa = std::sin(an); const V3 nf{W.nx * ca + W.ux * sa, 0.2, W.nz * ca + W.uz * sa};   // the face looks along (sin, cos) of (along the wall, out)
    const auto P = [&](double x, double y, double d) -> V3 { const double o = lean * (1 - y / H) + d, t = tc + sa * o + ca * x, e = dc + ca * o - sa * x; return {W.ax + W.ux * t + W.nx * e, W.base + s.floor + y, W.az + W.uz * t + W.nz * e}; };
    const auto flat = [&](double x0, double x1, double y0, double y1, double d, const V3& c) { out.quad({P(x0, y0, d), P(x1, y0, d), P(x1, y1, d), P(x0, y1, d)}, nf, {V2{-1, -1}, V2{1, -1}, V2{1, 1}, V2{-1, 1}}, c, code(PAINT)); };
    flat(-hw, hw, 0.0, H, 0, wood); flat(-hw + 0.035, hw - 0.035, 0.14, H - 0.035, 0.004, slate);
    const auto line = [&](int face, const std::string& t, double y, double em, const V3& c) { const double w = pen.width(face, t, 1); em = std::min(em, (2 * hw - 0.12) / w); pen.fill(face, t, 0, 0, em); for (const auto& e : q) { const auto X = [&](size_t i) { return P(e.p[i][0], y - e.p[i][1], 0.007); }; out.quad({X(0), X(1), X(2), X(3)}, nf, {V2{e.uv[0][0], e.uv[0][1]}, V2{e.uv[1][0], e.uv[1][1]}, V2{e.uv[2][0], e.uv[2][1]}, V2{e.uv[3][0], e.uv[3][1]}}, c, code(LETTER)); } q.clear(); };
    const size_t k = (at + (size_t)f) % L.size(); line(14, s.trade == "caviste" ? "La cave" : f ? "Formule midi" : "Plat du jour", 0.83, 0.12, gay); line(14, L[k][0], 0.65, 0.085, white); line(14, L[k][1], 0.50, 0.13, gay); const size_t k2 = (k + 1) % L.size(); if (!f || L.size() > 3) { line(14, L[k2][0], 0.35, 0.07, white); line(14, L[k2][1], 0.24, 0.085, white); } }
  out.uvs2.resize(out.vertexCount() * 2, 0); for (size_t v = v0; v < out.vertexCount(); v++) out.uvs2[v * 2] = 0.3; return true;
}
}  // namespace shop_display
}  // namespace geo
