// shopfront.hpp — the shopfronts of the buildings the real places decided (poi_fronts.hpp): a few simple solids a shop in place of the painted bay. Glass from knee to
// head, a glazed door with its handle and hours, a base, posts, a fascia; an awning now and then; and the place, size and make of the sign, which always lies inside
// the shop's own fascia, between the glass and the first floor's sills (signs.hpp draws it with its letters: hangFascia). A pane's colour is not a colour: it says
// which room is behind it and where in it this corner is (shaders/facade-material.gdshaderinc shopTold). All of a shop follows from its seed and trade.
#pragma once
#include <cmath>
#include <functional>
#include <initializer_list>
#include <string>
#include <vector>
#include "mesh_builder.hpp"
#include "poi_bays.hpp"
#include "shop_interiors.hpp"
#include "shop_wish.hpp"
#include "lane_before.hpp"
#include "shop_door.hpp"
#include "shop_steps.hpp"
#include "shop_theme.hpp"
#include "shop_things.hpp"
#include "tune.hpp"

namespace geo {
namespace shopfront {

TUNE(double, SILL, 0.45);        // m: the glass begins; a terrace's (brasserie) lower
TUNE(double, SILL_LOW, 0.32);
TUNE(double, HEAD, 2.72);        // ... and ends, where the storey is tall enough for a fascia over it
TUNE(double, BAND_MIN, 0.5);     // the fascia is at least this high
TUNE(double, BAND_MAX, 0.78);
TUNE(double, POST_W, 0.2); TUNE(double, OUT, 0.12); TUNE(double, CORNICE_OUT, 0.24); TUNE(double, MULLION, 0.028); TUNE(double, PANE_W, 1.7);
TUNE(double, DOOR, 1.0);
TUNE(double, STONE_SHARE, 0.70); // Paris: fronts of the house's own cream stone, an awning and letters (the owner: most of them)
TUNE(double, STONE_EAT, 0.45); TUNE(double, STONE_BAKE, 0.40);   // ... of the eating places, of the bakers
TUNE(double, STONE_COLOUR, 0.45);   // of the stone fronts: frames and door in a colour, not black or brown
TUNE(double, SIGN_IN, 0.1);      // a sign keeps this far inside its fascia's ends
TUNE(double, SHUT_SHARE, 0.4);   // of the empty shops: behind a roller shutter; the rest behind whitened or papered glass, or boards while it is fitted out (facade-material.gdshaderinc)
TUNE(double, SIGN_LIT, 0.55);    // of the painted, raised and board signs: lit after dark (a third of all are not)
TUNE(double, NEON_SF, 0.55); TUNE(double, NEON_PARIS, 0.12);   // of the bars, diners, noodle places ...
TUNE(double, PAINT_UP, 1.55);    // the dark paints, this much lighter: a street's shade made them all black
TUNE(double, MONO_PARIS, 0.35); TUNE(double, MONO_SF, 0.5);   // fronts all in one colour: posts, frames, door, plinth, awning, board and blade
TUNE(double, HOOD_PARIS, 0.16); TUNE(double, HOOD_SF, 0.34);   // of the fronts without an awning: a deep one with a high front that carries the name
TUNE(double, VALANCE_NAME, 0.32); TUNE(double, VALANCE_H, 0.27);   // of the deep awnings: the name on their hanging edge, so high
TUNE(double, TALL_SF, 0.22); TUNE(double, TALL_HOTEL, 0.5);       // San Francisco: of the bars, diners, noodle houses / the hotels: a tall blade up the wall
TUNE(double, PANE_CODE, 10);     // a pane's red: this + the room; one less: whitened glass (facade-material SHOP_TOLD)

using V3d = std::array<double, 3>;
inline double dice(uint32_t seed, uint32_t use) { return shop_wish::chance(seed, use * 7919u + 13u); }
inline V3d mul(const V3d& c, double k) { return {std::min(1.0, c[0] * k), std::min(1.0, c[1] * k), std::min(1.0, c[2] * k)}; }

enum class Style { Wood, Stone, Brasserie, Bakery, Tile, Metal };
struct Design { Style style = Style::Wood; V3d paint{}, dark{}, base{}, cloth{}, frame{}; double hood = 0; bool mono = false, stripes = false, transom = false, open = false; int door = 0; double sill = 0.45, awn = 0; };

inline bool isOf(const std::string& t, std::initializer_list<const char*> l) { for (const char* k : l) if (t == k) return true; return false; }
/** a theatre or a cinema (tools/poi/build.py: the map says so): a lit canopy over the pavement */
inline bool isTheatre(const shop_wish::Span& s) { return s.kind == "theatre"; }
inline double openNumber(const shop_wish::Span& s);
inline Design design(const shop_wish::Span& s, bool paris) {
  static const std::array<V3d, 12> PARIS{V3d{0.07, 0.17, 0.13}, V3d{0.33, 0.06, 0.07}, V3d{0.08, 0.13, 0.26}, V3d{0.055, 0.055, 0.06}, V3d{0.21, 0.33, 0.37}, V3d{0.40, 0.26, 0.11}, V3d{0.27, 0.13, 0.21},
    V3d{0.47, 0.55, 0.47}, V3d{0.80, 0.76, 0.66}, V3d{0.62, 0.36, 0.10}, V3d{0.55, 0.62, 0.68}, V3d{0.16, 0.10, 0.07}};
  static const std::array<V3d, 9> SF{V3d{0.07, 0.07, 0.075}, V3d{0.13, 0.20, 0.30}, V3d{0.62, 0.60, 0.55}, V3d{0.30, 0.09, 0.07}, V3d{0.10, 0.24, 0.21}, V3d{0.72, 0.70, 0.66}, V3d{0.24, 0.17, 0.11}, V3d{0.55, 0.33, 0.10}, V3d{0.33, 0.35, 0.37}};
  static const std::array<V3d, 7> TILES{V3d{0.10, 0.27, 0.25}, V3d{0.42, 0.10, 0.09}, V3d{0.70, 0.68, 0.62}, V3d{0.09, 0.14, 0.28}, V3d{0.12, 0.12, 0.13}, V3d{0.62, 0.42, 0.18}, V3d{0.35, 0.50, 0.48}};
  static const std::array<V3d, 8> CLOTH{V3d{0.45, 0.05, 0.06}, V3d{0.07, 0.20, 0.13}, V3d{0.09, 0.13, 0.27}, V3d{0.62, 0.57, 0.46}, V3d{0.10, 0.10, 0.11}, V3d{0.55, 0.28, 0.08}, V3d{0.30, 0.07, 0.12}, V3d{0.34, 0.44, 0.42}};
  Design d; const uint32_t h = s.seed; const double a = dice(h, 1);
  const auto of = [&](const auto& v, uint32_t use) { return v[(size_t)(dice(h, use) * (double)v.size()) % v.size()]; };
  const bool eat = isOf(s.trade, {"cafe", "cafe-zinc", "bistrot", "restaurant", "tabac"}), bake = isOf(s.trade, {"boulangerie", "patisserie", "bakery", "salon-the"});
  if (paris) d.style = bake ? (a < STONE_BAKE ? Style::Stone : a < 0.88 ? Style::Bakery : Style::Wood) : eat ? (a < STONE_EAT ? Style::Stone : a < 0.8 ? Style::Brasserie : Style::Wood) : a < STONE_SHARE ? Style::Stone : Style::Wood;
  else d.style = a < 0.6 ? Style::Tile : Style::Metal;
  d.paint = paris ? of(PARIS, 2) : of(SF, 2); d.cloth = of(CLOTH, 3);
  if (d.style == Style::Brasserie) { const size_t k = (size_t)(dice(h, 3) * 5) % 5; d.cloth = dice(h, 4) < 0.5 ? CLOTH[0] : CLOTH[k == 3 ? 6 : k]; d.paint = dice(h, 5) < 0.5 ? PARIS[11] : mul(d.cloth, 0.8); }
  if (d.style == Style::Bakery) { static const std::array<V3d, 4> B{V3d{0.06, 0.12, 0.09}, V3d{0.80, 0.75, 0.62}, V3d{0.17, 0.08, 0.04}, V3d{0.36, 0.52, 0.55}}; d.paint = of(B, 2); }
  if (s.trade == "pharmacie") d.paint = dice(h, 2) < 0.6 ? V3d{0.06, 0.30, 0.16} : V3d{0.80, 0.80, 0.77};
  if (d.style == Style::Stone && s.trade != "pharmacie") { static const std::array<V3d, 7> K{V3d{0.07, 0.20, 0.15}, V3d{0.38, 0.07, 0.08}, V3d{0.08, 0.15, 0.30}, V3d{0.24, 0.37, 0.41}, V3d{0.44, 0.52, 0.44}, V3d{0.42, 0.27, 0.11}, V3d{0.30, 0.13, 0.22}};
    d.paint = dice(h, 15) < STONE_COLOUR ? of(K, 16) : dice(h, 2) < 0.5 ? V3d{0.10, 0.10, 0.11} : V3d{0.24, 0.17, 0.11}; }
  { const double l = 0.2126 * d.paint[0] + 0.7152 * d.paint[1] + 0.0722 * d.paint[2]; if (l < 0.3) d.paint = mul(d.paint, PAINT_UP); }
  d.dark = mul(d.paint, 0.7); d.base = d.style == Style::Tile ? of(TILES, 6) : d.paint;
  d.sill = d.style == Style::Brasserie ? (double)SILL_LOW : d.style == Style::Stone ? 0.38 : (double)SILL;
  d.transom = !paris || dice(h, 7) < 0.3; d.door = (int)(dice(h, 8) * 3) % 3; d.open = dice(h, 9) < 0.14 && !s.shut;
  if (shop_door::PARTS) d.open = !s.shut && s.room >= 0 && dice(h, 9) < shop_door::odds(s.trade, s.kind) * shop_door::OPEN_K && openNumber(s) < 0.69;   // (by trade; and none that shuts at nightfall: SHOP_OPEN_NIGHT)
  const double want = d.style == Style::Brasserie ? 0.95 : d.style == Style::Stone ? 0.7 : d.style == Style::Bakery ? 0.45 : paris ? 0.2 : 0.42;
  d.awn = dice(h, 10) < want && !s.shut && !isTheatre(s) ? (dice(h, 11) < 0.18 ? 0.45 : 0.95 + 0.45 * dice(h, 12)) : 0; d.stripes = dice(h, 13) < 0.35 && d.style != Style::Brasserie;   // (a few half rolled up)
  if (s.trade == "pharmacie" || (paris && s.trade == "tabac")) d.awn = 0;   // (nothing before the green cross, the red diamond)
  if (!s.shut && isOf(s.trade, {"epicerie", "corner"}) && s.kind != "butcher" && dice(h, 59) < (paris ? 0.8 : 0.6)) {   // (over the fruit stands: wide and striped)
    static const std::array<V3d, 4> F{V3d{0.05, 0.30, 0.13}, V3d{0.55, 0.05, 0.05}, V3d{0.72, 0.28, 0.03}, V3d{0.05, 0.30, 0.13}}; d.awn = 1.1 + 0.4 * dice(h, 12); d.stripes = true; d.cloth = of(F, 60); }
  if (d.awn == 0 && !s.shut && !isTheatre(s) && s.trade != "pharmacie" && dice(h, 50) < (paris ? (double)HOOD_PARIS : (double)HOOD_SF)) {
    static const std::array<V3d, 4> PALE{V3d{0.80, 0.78, 0.72}, V3d{0.78, 0.71, 0.57}, V3d{0.70, 0.74, 0.70}, V3d{0.74, 0.74, 0.75}};
    d.hood = 0.5 + 0.25 * dice(h, 51); if (dice(h, 52) < 0.5) d.cloth = of(PALE, 53);
  }
  static const std::array<V3d, 4> METAL{V3d{0.52, 0.53, 0.54}, V3d{0.10, 0.10, 0.105}, V3d{0.24, 0.19, 0.14}, V3d{0.66, 0.65, 0.62}};
  d.frame = d.style == Style::Metal || (d.style == Style::Tile && dice(h, 54) < 0.6) || (d.style == Style::Stone && dice(h, 54) < 0.35) ? of(METAL, 55) : d.paint;   // (aluminium, bronze, or painted like the rest)
  if (d.style != Style::Stone && dice(h, 57) < (paris ? (double)MONO_PARIS : (double)MONO_SF)) {   // (one colour, and by day one sees it: no blacks)
    static const std::array<V3d, 8> C{V3d{0.42, 0.06, 0.07}, V3d{0.05, 0.27, 0.17}, V3d{0.06, 0.17, 0.40}, V3d{0.70, 0.46, 0.10}, V3d{0.12, 0.36, 0.40}, V3d{0.50, 0.22, 0.08}, V3d{0.34, 0.12, 0.28}, V3d{0.30, 0.40, 0.24}};
    if (s.trade != "pharmacie") d.paint = of(C, 58); d.dark = mul(d.paint, 0.7); d.base = d.frame = d.paint; if (!d.stripes) d.cloth = mul(d.paint, 1.1); d.mono = true;
  }
  return d;
}

/** 0..1, over 0.7 (SHOP_OPEN_NIGHT) shut after dark. Who has goods on the pavement is open late: nobody leaves fruit before a closed shutter */
inline double openNumber(const shop_wish::Span& s) {
  const double q = dice(s.seed, 44), v = isOf(s.trade, {"epicerie", "corner", "fleuriste", "librairie", "books"}) || s.kind == "florist" || s.kind == "grocer" ? q * 0.69 : q; if (!s.look) return v;
  const auto turned = [](double r) { const double f = r * 29.7; return f - std::floor(f) < 0.5; };   // (shop-interiors.gdshaderinc: these are drawn mirrored)
  if (turned(v) == ((s.look & 1) != 0)) return v; const double o = 0.5 / 29.7, up = v + o; return up < 1 && (v < 0.69) == (up < 0.69) ? up : v - o >= 0 ? v - o : up;   // (open or shut at night as before)
}
/** the lettering a trade goes for (numbers: shop_signs.hpp FACE) */
inline int faceOf(const shop_wish::Span& s, bool paris) {
  using F = std::vector<int>; static const F SWEET{0, 1, 3, 4, 17, 21, 14, 0}, CAFE{8, 6, 2, 0, 5, 18, 3}, EAT{5, 0, 3, 11, 14, 6, 21}, CHIC{12, 17, 7, 13, 21, 12}, BOOK{5, 7, 21, 6}, PLAIN{13, 12, 11}, FOOD{15, 14, 9, 0, 11, 3}, ASIA{16, 15, 18, 13},
    BAR{10, 20, 8, 9, 2, 18}, BAKE{1, 0, 14, 13, 12, 3}, US{10, 0, 9, 11, 15, 18, 13, 14, 5, 16, 2}, HAIR{12, 17, 3, 10, 4};
  const std::string& t = s.trade; const F& f = s.kind == "hair" ? HAIR : isOf(t, {"boulangerie", "patisserie", "fleuriste", "salon-the"}) || s.kind == "florist" || s.kind == "sweets" ? SWEET : isOf(t, {"bakery", "coffee", "coffee-shop"}) ? BAKE : isOf(t, {"cafe", "cafe-zinc", "bistrot", "tabac"}) ? CAFE
    : isOf(t, {"asian", "chinese"}) ? ASIA : t == "restaurant" ? EAT : isOf(t, {"bar", "liquor", "smoke"}) ? BAR : isOf(t, {"mode", "galerie", "gallery"}) ? CHIC : isOf(t, {"librairie", "caviste", "books"}) ? BOOK : isOf(t, {"pharmacie", "opticien", "office", "pharmacy", "optician", "laundromat"}) ? PLAIN : isOf(t, {"epicerie", "corner"}) ? FOOD : paris ? CHIC : US;
  return f[(size_t)(dice(s.seed, 29) * (double)f.size()) % f.size()];
}
/** ... and its colour on something pale */
inline V3d brandInk(uint32_t h) { static const std::array<V3d, 8> INK{V3d{0.62, 0.05, 0.06}, V3d{0.62, 0.05, 0.06}, V3d{0.04, 0.27, 0.15}, V3d{0.05, 0.11, 0.34}, V3d{0.07, 0.07, 0.075}, V3d{0.33, 0.16, 0.06}, V3d{0.72, 0.27, 0.03}, V3d{0.36, 0.06, 0.26}}; return INK[(size_t)(dice(h, 56) * 8) % 8]; }
/** the straight front of a deep awning, over the foot: from below the head up to where the cloth bends back to the wall at `top` */
inline std::array<double, 2> hoodFront(double head, double top) { const double lo = head - 0.09; return {lo, lo + std::min(0.68, (top - lo) * 0.68)}; }

/** the sign's make: by trade, city and the shop's own number. lo..hi the free band over the foot, a..b along the wall */
inline shop_wish::Sign signOf(const shop_wish::Span& s, const Design& d, bool paris, double a, double b, double lo, double hi) {
  using S = shop_wish::Sign; S g; const uint32_t h = s.seed; const double r = dice(h, 20), band = hi - lo;
  g.blade = !s.shut && (s.trade == "pharmacie" || (paris && s.trade == "tabac") || (d.awn == 0 && dice(h, 31) < 0.33)); if (d.awn > 0.6) g.blade = false;
  if (d.awn > 0.6 && b - a > 1.8 && dice(h, 34) < VALANCE_NAME) g.valance = VALANCE_H;
  if (!s.shut && !paris && b - a > 2.4 && dice(h, 35) < (isTheatre(s) ? 1.0 : s.trade == "hall-lobby" ? (double)TALL_HOTEL : isOf(s.trade, {"bar", "diner", "chinese", "pizza", "liquor"}) ? (double)TALL_SF : 0.0)) { g.tall = 1; g.blade = false; }
  if (d.hood > 0) { const auto f = hoodFront(lo - 0.07, hi + 0.12); const bool pale = d.cloth[1] > 0.5; g = S(); g.shape = S::Cloth; g.hood = d.hood; g.t = (a + b) / 2; g.y = (lo - 0.05 + f[1] - 0.03) / 2; g.hh = (f[1] - 0.03 - (lo - 0.05)) / 2; g.hw = (b - a) / 2 - 0.12; g.back = d.cloth; g.face = faceOf(s, paris);
    g.ink = pale ? mul(brandInk(h), 0.5) : dice(h, 21) < 0.35 ? V3d{0.83, 0.68, 0.34} : V3d{0.95, 0.93, 0.88}; g.glow = false; return g; }
  if (isTheatre(s) && !s.shut && b - a > 2.3 && band > 0.45) { g.marquee = 1; g.blade = false; return g; }   // (it carries the name: no other sign under it)
  a += SIGN_IN; b -= SIGN_IN + (g.blade || g.tall > 0 ? 0.2 : 0); if (b - a < 0.8 || band < 0.26) return g;
  static const V3d gold{0.83, 0.68, 0.34}, white{0.95, 0.93, 0.88}, black{0.06, 0.06, 0.065};
  const double lum = 0.2126 * d.paint[0] + 0.7152 * d.paint[1] + 0.0722 * d.paint[2];
  g.back = d.paint; g.rim = lum > 0.45 ? mul(d.paint, 0.6) : gold; g.ink = lum > 0.45 ? brandInk(h) : dice(h, 21) < 0.45 ? gold : white; g.t = (a + b) / 2; g.y = (lo + hi) / 2;
  const bool late = isOf(s.trade, {"bar", "diner", "taqueria", "pizza", "liquor", "chinese", "corner", "smoke", "cafe-zinc", "tabac", "asian", "laundromat"});
  if (paris) {
    if (d.style == Style::Stone) g.shape = r < 0.42 ? S::Raised : r < 0.68 ? S::Wall : r < 0.79 ? S::Enamel : r < 0.92 ? S::Board : S::Brass;
    else if (d.style == Style::Bakery) g.shape = r < 0.6 ? S::Glass : S::Painted;
    else if (d.style == Style::Brasserie) g.shape = r < 0.5 ? S::Painted : r < 0.75 ? S::Lit : S::Raised;
    else g.shape = r < 0.42 ? S::Painted : r < 0.52 ? S::Round : r < 0.6 ? S::Arch : r < 0.7 ? S::Notch : r < 0.76 ? S::Oval : r < 0.86 ? S::Glass : r < 0.93 ? S::Enamel : S::Board;
    if (s.trade == "pharmacie") g.shape = S::Lit;
  } else g.shape = r < 0.2 ? S::Lit : r < 0.38 ? S::Board : r < 0.52 ? S::Raised : r < 0.62 ? S::Round : r < 0.72 ? S::Notch : r < 0.8 ? S::Arch : r < 0.88 ? S::Oval : S::Painted;
  if (late && dice(h, 32) < (paris ? (double)NEON_PARIS : (double)NEON_SF)) g.shape = S::Neon;
  double w = b - a, hh = band / 2 - 0.02;
  static const std::array<V3d, 6> ENAMEL{V3d{0.05, 0.14, 0.36}, V3d{0.88, 0.86, 0.78}, V3d{0.05, 0.25, 0.16}, V3d{0.45, 0.05, 0.06}, V3d{0.80, 0.62, 0.16}, V3d{0.08, 0.08, 0.09}};
  static const std::array<V3d, 5> TUBES{V3d{1.0, 0.16, 0.20}, V3d{0.20, 0.75, 1.0}, V3d{1.0, 0.50, 0.10}, V3d{0.25, 1.0, 0.40}, V3d{1.0, 0.30, 0.75}};
  const V3d e = ENAMEL[(size_t)(dice(h, 22) * 6) % 6]; const bool pale = e[1] > 0.55;
  switch (g.shape) {
    case S::Painted: break;
    case S::Wall: g.ink = brandInk(h); break;
    case S::Raised: if (d.style == Style::Stone) g.ink = dice(h, 23) < 0.6 ? black : V3d{0.36, 0.25, 0.10}; break;
    case S::Glass: g.d = 0.02; g.back = V3d{0.03, 0.035, 0.035}; g.ink = g.rim = gold; break;
    case S::Lit: g.d = 0.08; g.back = s.trade == "pharmacie" ? V3d{0.04, 0.42, 0.2} : pale ? V3d{0.92, 0.88, 0.76} : e; g.ink = pale && s.trade != "pharmacie" ? V3d{0.5, 0.05, 0.05} : white; g.rim = V3d{0.35, 0.35, 0.36}; w = std::min(w, 4.2); break;
    case S::Neon: g.d = 0.04; g.back = V3d{0.05, 0.05, 0.06}; g.ink = TUBES[(size_t)(dice(h, 24) * 5) % 5]; g.rim = TUBES[(size_t)(dice(h, 25) * 5) % 5]; w = std::min(w, 3.4); break;
    case S::Brass: g.d = 0.02; g.back = V3d{0.62, 0.47, 0.20}; g.rim = V3d{0.40, 0.29, 0.10}; g.ink = V3d{0.12, 0.08, 0.04}; w = std::min(w, 1.7); hh = std::min(hh, 0.22); break;
    case S::Enamel: g.d = 0.025; g.back = e; g.ink = pale ? V3d{0.05, 0.12, 0.3} : white; g.rim = g.ink; w = std::min(w, 3.0); break;
    case S::Oval: g.d = 0.045; g.back = e; g.ink = pale ? black : dice(h, 26) < 0.5 ? gold : white; g.rim = pale ? V3d{0.3, 0.2, 0.08} : gold; w = std::min(w, 8.4 * hh); break;
    default: { g.d = 0.05; g.back = dice(h, 27) < 0.5 ? mul(d.dark, 0.9) : e; const bool p = g.back[1] > 0.4; g.ink = p ? brandInk(h) : dice(h, 26) < 0.4 ? gold : white; g.rim = p ? V3d{0.35, 0.24, 0.10} : gold; w = std::min(w, 3.0 + 1.6 * dice(h, 28)); break; }
  }
  if (d.mono && s.trade != "pharmacie" && g.shape != S::Glass && g.shape != S::Neon && g.shape != S::Brass) { g.back = mul(d.paint, g.shape == S::Lit ? 1.0 : 0.75); g.ink = V3d{0.95, 0.93, 0.88}; if (g.shape == S::Lit || g.shape == S::Enamel) g.rim = g.ink; }
  g.face = faceOf(s, paris); if (g.shape == S::Neon) { static const std::array<int, 4> N{19, 0, 2, 19}; g.face = N[(size_t)(dice(h, 29) * 4) % 4]; }
  g.glow = !s.shut && (g.shape == S::Neon || g.shape == S::Lit || (g.shape != S::Wall && dice(h, 30) < SIGN_LIT)); g.hw = w / 2; g.hh = hh;
  return g;
}

/** what a wall's shops are, before anything is drawn: the ground storey is y0..y1 over the foot; `low`: the first thing in the way over the glass (a string course) */
inline void plan(std::vector<shop_wish::Span>& spans, const words::Words& W, bool paris, bool only, double y1, double low) {
  namespace si = shop_interiors; const si::Region R = paris ? si::Region::Paris : si::Region::Sf;
  for (shop_wish::Span& s : spans) {
    std::string label;   // (what its sign will say, signs.hpp hangSpans: the room is that trade's)
    if (!s.who) {  // nobody known: empty, or a shop with its trade alone
      s.shut = dice(s.seed, 40) < (only ? (double)poi_bays::CLOSED_EMPTY : paris ? (double)poi_bays::CLOSED_PARIS : (double)poi_bays::CLOSED_SF);
      const auto& ks = W.shopLabels.unknown; double sum = 0; for (const auto& k : ks) sum += k.share;
      double at = dice(s.seed, 41) * sum; size_t k = 0; while (k + 1 < ks.size() && (at -= ks[k].share) >= 0) k++;
      s.trade = ks[k].trade; label = ks[k].labels[(size_t)(shop_wish::chance(s.seed, 52) * (double)ks[k].labels.size()) % ks[k].labels.size()];
    }
    if (s.shut) s.room = -1; else if (s.room < 0) s.room = si::roomFor(R, si::tradeNamed(R, s.trade, label), label, s.t0 * 100 + s.seed % 1000, s.t1 * 100);
    const double top = std::min(y1 - 0.06, low); s.top = y1; s.band = top - 0.05;
    const double y0 = s.floor;   // (its own door's pavement: buildings.hpp)
    s.head = std::min(y0 + std::max((double)HEAD, std::min(3.3, (y1 - y0) * 0.68)), top - BAND_MIN); if (s.head < y0 + 2.15) s.head = std::min(y0 + 2.15, top - 0.1);
    const Design d = design(s, paris); s.out = d.style == Style::Stone ? 0.02 : (double)OUT;
    s.sign = signOf(s, d, paris, s.t0 + 0.06, s.t1 - 0.06, s.head + 0.07, std::min(top - 0.1, s.head + 0.07 + BAND_MAX - 0.12));
  }
}

using At = std::function<V3(double, double)>;   // a point of the wall: along it, over the foot
/** the room in the shop's own colours: its walls, floor and seats go with the front (shop_theme.hpp) */
TUNE(double, ROOM_OWN, 0.65);   // of the shops: walls in a colour of their own; the rest as photographed
inline shop_interiors::RoomTheme roomTheme(const shop_wish::Span& s, const Design& d, bool paris) {
  namespace si = shop_interiors; si::RoomTheme t; const uint32_t h = s.seed; if (isTheatre(s) || s.trade == "office") return t; const auto D = shop_display::of(s, paris); t.clear = !D.stand.empty();
  const bool eat = shop_display::eats(s) || isOf(s.trade, {"bar", "coffee", "coffee-shop", "coffee-mod", "tabac", "salon-the"}), snug = eat || isOf(s.trade, {"caviste", "librairie", "books"}); if (isOf(s.trade, {"pharmacie", "pharmacy", "laundromat"})) return t;
  if (s.look & 2 || (!s.look && dice(h, 120) < ROOM_OWN)) { const int near = si::nearest(si::WALLS, d.paint[0], d.paint[1], d.paint[2]); const bool deep = near == 4 || near == 5 || near == 8 || near == 11 || near == 12 || near == 14;
    static const std::array<int, 6> WARM{2, 1, 3, 2, 4, 6}, SOFT{6, 7, 9, 10, 1, 13}; t.wall = (snug || !deep) && dice(h, 121) < (d.mono ? 0.7 : 0.35) ? near : (eat ? WARM : SOFT)[(size_t)(dice(h, 122) * 6) % 6]; }
  if (eat) { const double r = dice(h, 123); t.floor = r < 0.2 ? 3 : r < 0.35 ? 2 : r < 0.45 ? 5 : 0; if (dice(h, 124) < 0.6) t.seat = si::nearest(si::SEATS, d.paint[0], d.paint[1], d.paint[2]); t.base = t.seat && dice(h, 125) < 0.5; } else if (dice(h, 123) < 0.3) t.floor = 1 + (int)(dice(h, 126) * 5);
  return t;
}

/** where its door is, along the wall (none: both far beyond the glass) */
inline std::array<double, 2> doorAt(const shop_wish::Span& s, const Design& D) {
  const double post = D.style == Style::Stone ? 0.34 : (double)POST_W, g0 = s.t0 + 0.06 + post, g1 = s.t1 - 0.06 - post, dw = std::min((double)DOOR, (g1 - g0) * 0.45); if (!(g1 - g0 > 1.5)) return {g1 + 9, g1 + 9};
  const double dx = D.door == 0 ? g0 : D.door == 1 || g1 - g0 < 4 ? g1 - dw : (g0 + g1 - dw) / 2; return {dx, dx + dw}; }
/** one shop. wallTint: the wall's own colour, for the strip over the fascia; pavement: how far an awning may reach */
inline void build(MeshBuilder& out, shop_wish::Span& s, bool paris, const At& at, double ux, double uz, double nx, double nz, double y0, double low, const V3& wallTint, const V3& trim, double pavement, bool corner = false, const shop_steps::Pave& pave = {}) {   // corner: too near the house's corner for an entrance behind the wall
  Design D = design(s, paris); const std::array<V2, 4> FLAT{{{0.02, 0.02}, {0.03, 0.02}, {0.03, 0.03}, {0.02, 0.03}}};
  const auto P = [&](double t, double y, double d) -> V3 { const V3 p = at(t, y); return {p[0] + nx * d, p[1], p[2] + nz * d}; };
  const auto box = [&](double a, double b, double lo, double hi, double d, const V3& c, bool under = false, bool over = true) {   // (over: false where something stands on it)
    out.quad({P(a, lo, d), P(b, lo, d), P(b, hi, d), P(a, hi, d)}, {nx, 0, nz}, FLAT, c, 0); if (over) out.quad({P(a, hi, d), P(b, hi, d), P(b, hi, 0), P(a, hi, 0)}, {0, 1, 0}, FLAT, c, 0);
    out.quad({P(a, lo, 0), P(a, lo, d), P(a, hi, d), P(a, hi, 0)}, {-ux, 0, -uz}, FLAT, c, 0); out.quad({P(b, lo, d), P(b, lo, 0), P(b, hi, 0), P(b, hi, d)}, {ux, 0, uz}, FLAT, c, 0);
    if (under) out.quad({P(a, lo, 0), P(b, lo, 0), P(b, lo, d), P(a, lo, d)}, {0, -1, 0}, FLAT, c, 0);
  };
  const auto face = [&](double a, double b, double lo, double hi, double d, const V3& c) { out.quad({P(a, lo, d), P(b, lo, d), P(b, hi, d), P(a, hi, d)}, {nx, 0, nz}, FLAT, c, 0); };   // (a panel so thin that its edges are not seen)
  const double a = s.t0, b = s.t1, i0 = a + 0.06, i1 = b - 0.06, head = s.head, W = WALL_PAGE_METRES;
  const auto stone = [&](double p, double q, double lo, double hi) { if (q - p > 0.01 && hi - lo > 0.01) out.quad({P(p, lo, 0), P(q, lo, 0), P(q, hi, 0), P(p, hi, 0)}, {nx, 0, nz}, {{{p / W, hi / W}, {q / W, hi / W}, {q / W, lo / W}, {p / W, lo / W}}}, wallTint, 0); };
  const bool plainStone = D.style == Style::Stone;
  const double post = plainStone ? 0.34 : (double)POST_W, g0 = i0 + post, g1 = i1 - post;   // the glass lies between the posts
  double wall0 = std::min(0.0, y0); if (pave && shop_steps::STEPS > .5) { double lo = 0; for (int k = 0; k < 5; k++) lo = std::min(lo, pave(a + (b - a) * k / 4)); if (lo < wall0 - shop_steps::tol(paris)) wall0 = std::max(lo, -(double)shop_steps::STEP_DOWN) - 0.15; }   // (down to the pavement)
   stone(a, g0, wall0, s.top); stone(g1, b, wall0, s.top); stone(g0, g1, head, s.top);
  // the fascia, its cornice, the posts
  const double bandTop = std::min(std::min(s.top - 0.06, low) - 0.01, head + 0.07 + BAND_MAX);
  if (!plainStone) {
    for (const double x : {i0, i1 - post}) { box(x, x + post, y0, head + 0.02, OUT, D.paint, false, false); box(x - 0.02, x + post + 0.02, y0, y0 + 0.18, OUT + 0.03, D.dark); if (paris) face(x + 0.05, x + post - 0.05, y0 + 0.4, head - 0.25, OUT + 0.015, D.style == Style::Bakery ? V3{0.70, 0.55, 0.25} : D.dark); }
    box(i0, i1, head, bandTop - 0.06, OUT, D.paint, true); box(i0 - 0.04, i1 + 0.04, bandTop - 0.06, bandTop, CORNICE_OUT, D.paint, true); box(i0, i1, head, head + 0.05, OUT + 0.03, D.dark, true);
  } else { face(g0 - 0.03, g1 + 0.03, head - 0.03, head + 0.03, 0.04, D.paint); for (const double x : {g0 - 0.03, g1 - 0.03}) face(x, x + 0.06, y0, head, 0.04, D.paint); box(g0 - 0.12, g1 + 0.12, head + 0.03, head + 0.07, 0.06, trim, true); }
  if (s.shut && dice(s.seed, 42) < SHUT_SHARE) {   // a roller shutter
    const size_t v = out.vertexCount(); const double rid = 1 + dice(s.seed, 43);   // (facade-material.gdshaderinc shopShutter draws the slats: a pane of whitened glass whose number is over 1)
    out.quad({P(g0, y0, 0.03), P(g1, y0, 0.03), P(g1, head, 0.03), P(g0, head, 0.03)}, {nx, 0, nz}, {V2{g1 - g0, rid}, V2{g1 - g0, rid}, V2{g1 - g0, rid}, V2{g1 - g0, rid}}, V3{0, 0, 0}, 1);
    for (size_t k = 0; k < 4; k++) { out.colors[(v + k) * 4] = PANE_CODE - 1; out.colors[(v + k) * 4 + 1] = (k == 0 || k == 3 ? g0 : g1) - (g0 + g1) / 2; out.colors[(v + k) * 4 + 2] = k < 2 ? 0 : head - y0; }
    const V3 c{0.36, 0.36, 0.36};
    box(g0, g1, y0, y0 + 0.09, 0.06, mul(c, 0.7)); return;
  }
  // ---- the glass: one pane from post to post beside the door, and the door's own; each corner says which room, and how far from the shop's middle it is
  const double wide = shop_interiors::themedWide(g1 - g0, roomTheme(s, D, paris)), rid = openNumber(s);   // (a pane's uv: how wide the room is and its number, the same all over)
  const double mid = (g0 + g1) / 2, dw = std::min((double)DOOR, (g1 - g0) * 0.45); 
  auto ef = doorAt(s, D); if (pave && shop_steps::STEPS > .5 && ef[0] < g1 && shop_steps::highest(pave, ef[0], ef[1]) - y0 > shop_steps::STEP_TOL_FLAT) ef = {g1 + 9, g1 + 9};   // (no door under the pavement)
  const double e = ef[0], f = ef[1]; const bool door = e < g1;
  const auto pane = [&](double p, double q, double lo, double hi) {
    const size_t v = out.vertexCount(); if (q - p < 0.05) return;
    out.quad({P(p, lo, 0), P(q, lo, 0), P(q, hi, 0), P(p, hi, 0)}, {nx, 0, nz}, {V2{wide, rid}, V2{wide, rid}, V2{wide, rid}, V2{wide, rid}}, V3{0, 0, 0}, 1);
    const double t[4] = {p, q, q, p};
    for (size_t k = 0; k < 4; k++) { out.colors[(v + k) * 4] = PANE_CODE + s.room; out.colors[(v + k) * 4 + 1] = t[k] - mid; out.colors[(v + k) * 4 + 2] = (k < 2 ? lo : hi) - y0; }
    const auto grid = [&](double step) { const int n = std::max(1, (int)std::lround((q - p) / step)); for (int k = 1; k < n; k++) { const double x = p + (q - p) * k / n; box(x - MULLION, x + MULLION, lo, hi, 0.06, D.frame, false, false); } };
    grid(D.style == Style::Brasserie ? 1.1 : (double)PANE_W);
    if (D.transom && hi - lo > 1.2) { face(p, q, hi - 0.46, hi - 0.41, 0.055, D.frame); if (!paris) { const int n = std::max(2, (int)std::lround((q - p) / 0.55)); for (int k = 1; k < n; k++) { const double x = p + (q - p) * k / n; face(x - 0.015, x + 0.015, hi - 0.41, hi, 0.03, D.frame); } } }
  };
  const auto base = [&](double p, double q, double si, double foot) {   // panelled wood, or tiles
    if (q - p < 0.1) return;
    box(p, q, foot, si, 0.07, D.base); box(p - 0.01, q + 0.01, si - 0.04, si, 0.11, plainStone ? D.paint : D.style == Style::Tile ? mul(D.base, 0.6) : D.dark);
    if (D.style == Style::Tile) { for (const double k : {0.36, 0.68}) face(p, q, y0 + D.sill * k - 0.008, y0 + D.sill * k + 0.008, 0.074, mul(D.base, 0.55)); }
    else if (!plainStone && D.sill > 0.3) { const int n = std::max(1, (int)std::lround((q - p) / 1.3)); for (int k = 0; k < n; k++) face(p + (q - p) * k / n + 0.1, p + (q - p) * (k + 1) / n - 0.1, y0 + 0.12, si - 0.11, 0.085, D.dark); }
  };
  if (shop_door::PARTS && (corner || !door || dw < 0.95 || s.room < 0)) D.open = false;
  if (D.open && door) { const V3 q = P((e + f) / 2, y0, 0); D.open = lane_before::opens(q[0], q[2], nx, nz); }   // (never into a lane)
  const double sill = y0 + D.sill; s.g0 = g0; s.g1 = g1; s.sill = sill; s.floor = y0; s.pave = pavement; s.lintel = D.transom && head - sill > 1.2 ? head - 0.46 : head; if (door) { s.d0 = e; s.d1 = f; } s.leaf = door && D.open;
  // on a hill the windows follow the pavement bay by bay (shop_steps.hpp); a bay with too little glass left is wall: a plinth, and a vent or a framed bill
  const auto blind = [&](double p, double q, double g) {
    box(p, q, wall0, head, 0.07, D.base); box(p, q, wall0, g + 0.3, 0.1, mul(D.base, 0.6)); const double m = (p + q) / 2, hw = std::min(0.55, (q - p) / 2 - 0.2), lo = g + 0.5, hi = std::min(head - 0.15, lo + 1.25); if (hw < 0.25 || hi - lo < 0.35) return;
    if (dice(s.seed + (uint32_t)std::lround(std::fabs(p) * 10), 130) < 0.5 || hi - lo < 0.7) { const double top_ = std::min(hi, lo + 0.6); face(m - hw, m + hw, lo, top_, 0.078, V3{0.05, 0.05, 0.05}); for (double y = lo + 0.03; y + 0.05 < top_; y += 0.1) face(m - hw, m + hw, y, y + 0.05, 0.09, mul(D.base, 0.8)); }
    else { box(m - hw, m + hw, lo, hi, 0.1, D.frame); face(m - hw + 0.05, m + hw - 0.05, lo + 0.05, hi - 0.05, 0.106, V3{0.74, 0.70, 0.60}); face(m - hw + 0.1, m + hw - 0.1, hi - 0.38, hi - 0.12, 0.11, D.paint); face(m - hw + 0.1, m + hw - 0.1, lo + 0.14, lo + 0.2, 0.11, D.dark); }
  };
  s.panes.clear(); double w0 = 1e9, w1 = -1e9, most = -1e9;
  const auto front = [&](double p, double q) { if (q - p < 0.05) return; double last = NAN;
    for (const shop_steps::Run& r : shop_steps::runs(p, q, y0, head, D.sill, PANE_W, pave, paris)) { s.panes.push_back({r.p, r.q, r.sill, r.plain ? 1.0 : 0.0});
      if (!std::isnan(last)) box(r.p - 0.05, r.p + 0.05, std::min(last, r.sill), head, 0.08, D.frame, false, false); last = r.sill;
      if (r.plain) { blind(r.p, r.q, r.ground); continue; } pane(r.p, r.q, r.sill, head); base(r.p, r.q, r.sill, r.ground == y0 ? y0 : wall0); w0 = std::min(w0, r.p); w1 = std::max(w1, r.q); most = std::max(most, r.sill); } };
  if (!door) front(g0, g1); else { front(g0, e); front(f, g1); }
  if (door) { w0 = std::min(w0, e); w1 = std::max(w1, f); } if (w1 > w0) { s.g0 = w0; s.g1 = w1; } if (most > s.sill) { s.sill = most; s.lintel = D.transom && head - most > 1.2 ? head - 0.46 : head; }   // (what stands in the window and sticks to the glass: only where there is glass)
  if (door && pave) { const double under = y0 - pave((e + f) / 2); if (under > shop_steps::tol(paris)) { const int n = std::max(1, (int)std::ceil(under / shop_steps::STEP_RISER) - 1); for (int k = 0; k < n; k++) box(e - 0.05, f + 0.05, y0 - under - 0.1, y0 - under * (k + 1) / (n + 1), 0.16 + 0.28 * (k + 1), V3{0.42, 0.41, 0.39}); } }   // the pavement falls away under the door: steps
  if (door && shop_door::PARTS) {
    const double dt = std::min(y0 + 2.28, head - 0.25), J = 0.06, l0 = e + J, l1 = f - J; const bool metal = std::fabs(D.frame[0] - D.frame[1]) + std::fabs(D.frame[1] - D.frame[2]) < 0.09 && (!paris || D.style == Style::Stone), right = D.door == 1; const V3 brass{0.66, 0.53, 0.28}, steel{0.60, 0.60, 0.58};
    const bool half = !metal && dice(s.seed, 70) < (paris ? 0.55 : 0.4);
    for (const double x : {e, f - J}) box(x, x + J, y0, head, 0.075, D.frame, false, false);
    box(l0, l1, dt, dt + 0.07, 0.07, D.frame, true); if (head - dt > 0.2) pane(l0, l1, dt + 0.07, head);   // the head, a light over it
    if (D.open) {
      const size_t v = out.vertexCount(); shop_door::Entry E{l0, l1, y0, dt, right, half ? shop_door::Kind::Half : metal && isOf(s.trade, {"epicerie", "corner"}) && dice(s.seed, 71) < 0.6 ? shop_door::Kind::Slide : shop_door::Kind::Glazed, metal, D.frame, D.paint, brass, {}, {}, rid, paris && !metal && dice(s.seed, 72) < 0.6};
      static const std::array<V3d, 6> FLOOR{V3d{0.62, 0.58, 0.50}, V3d{0.47, 0.33, 0.21}, V3d{0.36, 0.35, 0.34}, V3d{0.55, 0.30, 0.20}, V3d{0.70, 0.67, 0.60}, V3d{0.40, 0.27, 0.17}}; E.floor = FLOOR[(size_t)(dice(s.seed, 73) * 6) % 6];
      const double l = 0.2126 * D.paint[0] + 0.7152 * D.paint[1] + 0.0722 * D.paint[2]; E.wall = l < 0.16 ? V3d{0.62, 0.57, 0.48} : mul(D.paint, 1.1);
      const shop_door::At Q = [&](double t, double y, double o) { return P(t, y, o); };
      shop_door::entrance(out, Q, V3{nx, 0, nz}, E, [&](double p, double q, double lo, double hi, double i0_, double i1_) {   // (the room beyond: rays start this far in)
        const size_t w = out.vertexCount(); const V2 uv{wide, rid}; out.quad({P(p, lo, -i0_), P(q, lo, -i1_), P(q, hi, -i1_), P(p, hi, -i0_)}, p == q ? (i1_ > i0_ ? V3{ux, 0, uz} : V3{-ux, 0, -uz}) : V3{nx, 0, nz}, {uv, uv, uv, uv}, V3{0, 0, 0}, 1); shop_door::asWall(out, w, V3{nx, 0, nz});
        for (size_t k = 0; k < 4; k++) { const bool one = k == 1 || k == 2; out.colors[(w + k) * 4] = PANE_CODE + s.room + (one ? i1_ : i0_) / 4; out.colors[(w + k) * 4 + 1] = (one ? q : p) - mid; out.colors[(w + k) * 4 + 2] = (k < 2 ? lo : hi) - y0; } });
      shop_door::MADE++; shop_door::VERTS += (long)(out.vertexCount() - v);
    } else {   // shut: the leaf in its frame, the room behind its glass
      const double st = metal ? 0.06 : 0.09, kick = y0 + (half ? 0.85 : 0.28), o = 0.045; pane(l0, l1, kick, dt); box(e, f, y0, y0 + 0.05, 0.14, V3{0.5, 0.49, 0.46});
      box(l0, l1, y0 + 0.05, kick, o, half ? D.frame : metal ? steel : D.dark); if (half) face(l0 + 0.14, l1 - 0.14, y0 + 0.2, kick - 0.12, o + 0.006, D.dark);
      for (const double x : {l0 + 0.006, l1 - st - 0.006}) box(x, x + st, kick, dt - 0.006, o, D.frame, false, false); box(l0 + st, l1 - st, dt - (metal ? 0.07 : 0.11), dt - 0.006, o, D.frame, true, false);
      const double hx = right ? l0 + st * 0.5 : l1 - st * 0.5; if (metal) box(hx - 0.013, hx + 0.013, y0 + 0.9, y0 + 1.35, 0.10, steel, true); else { box(hx - 0.02, hx + 0.02, y0 + 0.95, y0 + 1.17, o + 0.008, brass, true); const double g = right ? 0.10 : -0.10; box(std::min(hx, hx + g), std::max(hx, hx + g), y0 + 1.05, y0 + 1.072, o + 0.05, brass, true); }
    }
  } else if (door) {
    const double kick = y0 + 0.22, dt = std::min(y0 + 2.2, head - 0.25); pane(e + 0.07, f - 0.07, kick, head);
    for (const double x : {e, f - 0.07}) box(x, x + 0.07, y0, head, 0.075, D.frame, false, false);
    face(e, f, dt, dt + 0.07, 0.07, D.frame); box(e, f, y0, y0 + 0.05, 0.14, V3{0.5, 0.49, 0.46});
    if (D.open) {   // the leaf stands out over the step, against its post
      const double hx = D.door == 1 ? f : e, sgn = D.door == 1 ? 1 : -1; const auto Q = [&](double o, double y) { return P(hx + sgn * 0.16 * o, y, 0.06 + o * dw * 0.9); }; const V3 n{ux * 0.98, 0, uz * 0.98}, m{-n[0], 0, -n[2]};
      const auto bar = [&](double p, double q, double lo, double hi) { out.quad({Q(p, lo), Q(q, lo), Q(q, hi), Q(p, hi)}, m, FLAT, D.frame, 0); out.quad({Q(q, lo), Q(p, lo), Q(p, hi), Q(q, hi)}, n, FLAT, D.frame, 0); };
      bar(0, 1, y0 + 0.03, y0 + 0.3); bar(0, 1, dt - 0.1, dt); bar(0, 0.1, y0 + 0.3, dt - 0.1); bar(0.9, 1, y0 + 0.3, dt - 0.1);
    } else {
      face(e + 0.07, f - 0.07, y0 + 0.05, kick, 0.05, D.dark); for (const double x : {e + 0.07, f - 0.15}) face(x, x + 0.08, kick, dt, 0.045, D.frame);
      const double hx = D.door == 1 ? e + 0.1 : f - 0.13; face(hx, hx + 0.03, y0 + 0.85, y0 + 1.35, 0.1, V3{0.62, 0.52, 0.30});                         // the handle
    }
  }
  if (s.sign.marquee > 0) s.sign.marquee = std::max(0.9, std::min(2.4, pavement - 0.5));
  // ---- the awning: cloth with a rounded edge every half metre
  // (how a cloth hangs between its ribs: the sides of the last quad lean away from each other)
  const auto sag = [&](double k) { const size_t v = (out.vertexCount() - 4) * 3; for (size_t i = 0; i < 4; i++) { const double q = i == 0 || i == 3 ? -k : k; out.normals[v + i * 3] += ux * q; out.normals[v + i * 3 + 2] += uz * q; } };
  if (D.hood > 0) {   // the deep one: a high straight front, bent back to the wall over it, closed at the sides
    const double R = std::max(0.3, std::min(D.hood, pavement - 0.35)), off = OUT, x0 = i0 - 0.03, x1 = i1 + 0.03; const auto f = hoodFront(head, bandTop); const double ym = f[1] + (bandTop - f[1]) * 0.72, rm = R - (R - off) * 0.38; s.sign.hood = R; s.awning = {f[0], R};
    const V3 nf{nx, 0, nz}, nm{nx * 0.86, 0.5, nz * 0.86}, nt{nx * 0.35, 0.94, nz * 0.35}, dk = mul(D.cloth, 0.5); const int n = std::max(2, (int)std::lround((x1 - x0) / 0.9));
    for (int k = 0; k < n; k++) { const double p = x0 + (x1 - x0) * k / n, q = x0 + (x1 - x0) * (k + 1) / n;
      out.quad({P(p, f[0], R), P(q, f[0], R), P(q, f[1], R), P(p, f[1], R)}, nf, FLAT, D.cloth, 0); sag(0.07); out.quad({P(p, f[1], R), P(q, f[1], R), P(q, ym, rm), P(p, ym, rm)}, nm, FLAT, D.cloth, 0); sag(0.11); out.quad({P(p, ym, rm), P(q, ym, rm), P(q, bandTop, off), P(p, bandTop, off)}, nt, FLAT, D.cloth, 0); sag(0.11); }
    out.quad({P(x0, f[0], 0), P(x1, f[0], 0), P(x1, f[0], R), P(x0, f[0], R)}, {0, -1, 0}, FLAT, dk, 0);
    face(x0, x1, f[0], f[0] + 0.03, R + 0.004, mul(D.cloth, 0.62));   // (its hem)
    for (const int side : {0, 1}) { const double x = side ? x1 : x0, sg = side ? 1 : -1; const V3 nn{ux * sg, 0, uz * sg}; const V3 A = P(x, f[0], 0), B = P(x, f[0], R), C = P(x, f[1], R), M = P(x, ym, rm), T = P(x, bandTop, off), Z = P(x, f[1], 0); if (side) { out.quad({B, A, Z, C}, nn, FLAT, D.cloth, 0); out.quad({C, Z, T, M}, nn, FLAT, D.cloth, 0); } else { out.quad({A, B, C, Z}, nn, FLAT, D.cloth, 0); out.quad({Z, C, M, T}, nn, FLAT, D.cloth, 0); } }
    return;
  }
  const double reach = std::min(D.awn, std::max(0.0, pavement - 0.35)); if (reach < 0.4) return;
  const bool named = s.sign.valance > 0;
  const double top = head + 0.05, drop = reach * 0.4, off = OUT + 0.02, x0 = i0 + 0.04, x1 = i1 - 0.04, val = named ? s.sign.valance : 0.15, solid = named ? val : val * 0.55; const int n = std::max(3, (int)std::lround((x1 - x0) / 0.48)); const V3 cream{0.80, 0.76, 0.66};
  s.awning = {top - drop - val, reach};
  const V3 up{nx * 0.37, 0.93, nz * 0.37}, down{-up[0], -0.93, -up[2]}, nf{nx, 0, nz}, nb{-nx, 0, -nz}, u = mul(D.cloth, 0.55); const double y = top - drop;
  const auto cloth = [&](double p, double q, const V3& c) {   // the slope and the straight part of its hanging edge
    out.quad({P(p, y, reach), P(q, y, reach), P(q, top, off), P(p, top, off)}, up, FLAT, c, 0); sag(0.1); out.quad({P(p, y - solid, reach), P(q, y - solid, reach), P(q, y, reach), P(p, y, reach)}, nf, FLAT, named ? D.cloth : c, 0); sag(0.06); };
  { const int m = D.stripes ? n : std::max(2, (n + 1) / 2); for (int k = 0; k < m; k++) cloth(x0 + (x1 - x0) * k / m, x0 + (x1 - x0) * (k + 1) / m, D.stripes && k % 2 ? cream : D.cloth); }
  out.quad({P(x0, top, off), P(x1, top, off), P(x1, y, reach), P(x0, y, reach)}, down, FLAT, u, 0); out.quad({P(x1, y - solid, reach), P(x0, y - solid, reach), P(x0, y, reach), P(x1, y, reach)}, nb, FLAT, u, 0);   // (from below, one sheet)
  if (!named) for (int k = 0; k < n; k++) { const double p = x0 + (x1 - x0) * k / n, q = x0 + (x1 - x0) * (k + 1) / n, m = (p + q) / 2, w = (q - p) * 0.28; out.quad({P(m - w, y - val, reach), P(m + w, y - val, reach), P(q, y - solid, reach), P(p, y - solid, reach)}, nf, FLAT, D.stripes && k % 2 ? cream : D.cloth, 0); }
  for (const int side : {0, 1}) { const double x = side ? x1 : x0, sg = side ? 1 : -1; const V3 nn{ux * sg, 0, uz * sg}, no{-nn[0], 0, -nn[2]}, A = P(x, top, off), B = P(x, top - drop, reach), C = P(x, top - drop - solid, reach), E = P(x, top - solid, off);
    out.quad({E, C, B, A}, side ? no : nn, FLAT, side ? u : D.cloth, 0); out.quad({C, E, A, B}, side ? nn : no, FLAT, side ? D.cloth : u, 0); }   // (its flaps)
}
}  // namespace shopfront
}  // namespace geo
