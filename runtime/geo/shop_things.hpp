// shop_things.hpp -- which things stand right behind a shop's glass, by its trade (shop_display.hpp places them, shopfront.hpp clears the room's own display for them). Pure, header-only.
#pragma once
#include <initializer_list>
#include <string>
#include <vector>
#include "shop_rooms.hpp"
#include "shop_wish.hpp"

namespace geo {
namespace shop_display {
using shop_wish::Span;
inline bool isOneOf(const std::string& t, std::initializer_list<const char*> l) { for (const char* k : l) if (t == k) return true; return false; }
inline bool eats(const Span& s) { return isOneOf(s.trade, {"restaurant", "bistrot", "diner", "asian", "chinese", "pizza", "cafe", "cafe-zinc", "taqueria"}); }
// ---- the near things: order and sizes (m, wide and high) as in near.py NAMES (assets/signs/near.json)
struct Thing { const char* name; double size; bool hangs; };
inline const std::vector<Thing>& THINGS() { static const std::vector<Thing> t{{"cloth_table", 1.8, false}, {"bistro_table", 1.8, false}, {"check_table", 1.8, false}, {"tea_table", 1.8, false}, {"cakes", 1.1, false}, {"loaves", 1.2, false}, {"pastries", 1.1, false}, {"remedies", 1.2, false},
  {"form_red", 1.75, false}, {"form_pair", 1.75, false}, {"bag_shoes", 1.2, false}, {"book_table", 1.2, false}, {"book_stand", 1.3, false}, {"buckets", 1.4, false}, {"tall_flowers", 1.5, false}, {"hair_chair", 1.5, false}, {"hair_products", 1.2, false}, {"fruit", 1.4, false},
  {"vegetables", 1.4, false}, {"barrel", 1.4, false}, {"wine_cases", 1.3, false}, {"lamp_black", 0.8, true}, {"lamp_globe", 0.8, true}, {"lamp_basket", 0.8, true}, {"palm", 1.4, false}, {"pot_small", 0.6, false}, {"ducks", 1.2, true}, {"sausages", 1.2, true}, {"garland", 1.5, true},
  {"spectacles", 0.9, false}, {"jewels", 0.8, false}, {"toys", 1.0, false}}; return t; }
enum Of { CLOTH_TABLE, BISTRO_TABLE, CHECK_TABLE, TEA_TABLE, CAKES, LOAVES, PASTRIES, REMEDIES, FORM_RED, FORM_PAIR, BAG_SHOES, BOOK_TABLE, BOOK_STAND, BUCKETS, TALL_FLOWERS, HAIR_CHAIR, HAIR_PRODUCTS, FRUIT, VEGETABLES, BARREL, WINE_CASES, LAMP_BLACK, LAMP_GLOBE, LAMP_BASKET, PALM, POT_SMALL,
  DUCKS, SAUSAGES, GARLAND, SPECTACLES, JEWELS, TOYS };

TUNE(double, NEAR_SHARE, 0.85); TUNE(double, LAMP_SHARE, 0.6); TUNE(double, HANG_SHARE, 0.35); TUNE(double, GARLAND_SHARE, 0.12);

struct Display { std::vector<int> stand; int lamp = -1, hang = -1; };
/** the kind of the room behind (shop_rooms.hpp): it says more than the trade, a pizzeria's from a brasserie's */
inline std::string roomKind(const Span& s, const Profile& place) { for (const auto& r : shop_interiors::roomRuns((int)shop_interiors::setNamed(place.shops.rooms))) if (s.room >= r.first && s.room < r.first + r.count) return r.kind; return {}; }
/** the things that belong to a trade (place: which rooms and customs) */
inline Display of(const Span& s, const Profile& place) {
  const auto dice = [&](uint32_t k) { return shop_wish::chance(s.seed, k * 7919u + 13u); }; Display d; if (s.kind == "theatre" || s.shut) return d; const std::string room = roomKind(s, place);
  if (isOneOf(room, {"fastfood", "sandwich"})) return d;   // (stools at the glass are in the room itself: no laid table, no lamp over it)
  const auto is = [&](std::initializer_list<const char*> l) { return isOneOf(s.kind, l) || (s.kind.empty() && isOneOf(room, l)) || isOneOf(s.trade, l); }; const auto pick = [&](std::initializer_list<int> l, uint32_t k) { return *(l.begin() + (size_t)(dice(k) * (double)l.size()) % l.size()); };
  if (is({"hair", "beauty"})) { d.stand = {HAIR_CHAIR, HAIR_PRODUCTS}; }
  else if (isOneOf(s.kind, {"butcher"}) || room == "butcher") { d.hang = SAUSAGES; }
  else if (isOneOf(s.kind, {"fish", "cheese"})) { }
  else if (is({"jewels"})) d.stand = {JEWELS};
  else if (is({"toys"})) d.stand = {TOYS};
  else if (isOneOf(s.kind, {"shoes", "bags"})) d.stand = {BAG_SHOES};
  else if (is({"fleuriste", "florist"})) d.stand = {BUCKETS, TALL_FLOWERS, PALM};
  else if (is({"patisserie", "sweets"})) { d.stand = {CAKES, PASTRIES}; d.lamp = LAMP_GLOBE; }
  else if (is({"boulangerie", "bakery"})) { d.stand = {LOAVES, PASTRIES, CAKES}; d.lamp = pick({LAMP_BLACK, LAMP_BASKET}, 90); }
  else if (is({"pharmacie", "pharmacy"})) d.stand = {REMEDIES};
  else if (is({"opticien", "optician"})) d.stand = {SPECTACLES};
  else if (is({"librairie", "books"})) d.stand = {BOOK_TABLE, BOOK_STAND};
  else if (is({"epicerie", "corner", "supermarket", "grocer"})) { d.stand = {FRUIT, VEGETABLES}; if (dice(91) < HANG_SHARE * place.shops.window.sausages) d.hang = SAUSAGES; }
  else if (is({"caviste", "liquor", "wine"})) { d.stand = {BARREL, WINE_CASES}; d.lamp = LAMP_BLACK; }
  else if (is({"bar"})) { d.stand = {BARREL}; d.lamp = LAMP_BLACK; }
  else if (is({"pizza", "italian"})) { d.stand = {CHECK_TABLE}; d.lamp = LAMP_BLACK; if (dice(91) < HANG_SHARE) d.hang = SAUSAGES; }
  else if (is({"asian", "chinese"})) { d.stand = {TEA_TABLE}; d.lamp = pick({LAMP_BASKET, LAMP_GLOBE}, 90); if (dice(91) < HANG_SHARE * place.shops.window.ducks) d.hang = DUCKS; }
  else if (is({"diner", "taqueria"})) { d.stand = {BISTRO_TABLE, PALM}; d.lamp = LAMP_BLACK; }
  else if (is({"restaurant", "bistrot"})) { d.stand = {dice(92) < 0.5 ? CLOTH_TABLE : dice(92) < 0.75 ? CHECK_TABLE : BISTRO_TABLE}; d.lamp = pick({LAMP_GLOBE, LAMP_BLACK, LAMP_BASKET}, 90); }
  else if (is({"cafe", "cafe-zinc", "salon-the", "coffee", "coffee-shop", "coffee-mod", "tabac"})) { d.stand = {BISTRO_TABLE, PALM}; d.lamp = pick({LAMP_GLOBE, LAMP_BLACK, LAMP_BASKET}, 90); }
  else if (is({"mode", "clothes"})) d.stand = {dice(92) < 0.5 ? FORM_RED : FORM_PAIR, BAG_SHOES};
  else if (is({"boutique"})) d.stand = {pick({BAG_SHOES, TOYS, POT_SMALL, FORM_PAIR}, 92), PALM};
  else if (is({"galerie", "gallery"})) d.stand = {TALL_FLOWERS};
  else if (is({"office"})) d.stand = {PALM};
  if (dice(93) > LAMP_SHARE) d.lamp = -1; if (d.hang < 0 && !d.stand.empty() && eats(s) && dice(94) < GARLAND_SHARE) d.hang = GARLAND; if (dice(95) > NEAR_SHARE) d.stand.clear(); return d;
}

}  // namespace shop_display
}  // namespace geo
