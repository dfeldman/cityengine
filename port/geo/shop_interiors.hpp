// shop_interiors.hpp — render/shop-interiors.ts (the logic around the facade shader's SHOP_IM block) and render/shop-interiors-layout.ts (the sheet's contract).
// Pure logic, header-only: the trades of each region, the trade of a shop from its name (tradeOf), the registry of signed shopfronts (registerShopFront /
// dropShopFronts), the nearest-SHOP_N list that goes to the shader (updateShopFronts) and the shader's cumulative trade mix (bindShopInteriors).
// The shader itself is shaders/shop-interiors.gdshaderinc; the sheet loader and the uniform feed are godot/src/shop_interiors_port.h.
// Region: which set of rooms (setNamed).
#pragma once
#include <map>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <list>
#include <mutex>
#include <regex>
#include <string>
#include <utility>
#include <vector>
#include "shop_rooms.hpp"

namespace geo {
namespace shop_interiors {

// ---------------------------------------------------------------------------------------------------------------- the layout (shop-interiors-layout.ts)
constexpr double ROOM_W = 5.0, ROOM_H = 3.4, ROOM_D = 6.0, ROOM_K = 1.4, MID_D = 1.1, MID_H = ROOM_H;  // shop-interiors-layout.ts:19-27
constexpr int LAYER_PX = 512, SHEET_COLS = 8;  // :29
constexpr double HALL_W = 12, HALL_H = 8.5, HALL_D = 15;  // :54

enum class Region { French = 0, American = 1 };
/** the set of photographed rooms a profile names (shops.rooms.set) */
inline Region setNamed(const std::string& set) { return set == "french" ? Region::French : Region::American; }
inline const char* regionName(Region r) { return r == Region::French ? "french" : "american"; }

/** each region's trades, in layer order (shop-interiors-layout.ts:33) */
inline const std::vector<std::string>& TRADES(Region r) {
  static const std::vector<std::string> frenchSet{"boutique", "boulangerie", "patisserie", "cafe", "bistrot", "restaurant", "asian", "tabac", "pharmacie", "opticien",
    "epicerie", "fleuriste", "librairie", "mode", "galerie", "cafe-zinc", "salon-the", "coffee-shop", "caviste", "office", "hall-lobby", "hall-mall", "home-cuisine", "home-salon", "home-chambre"};
  static const std::vector<std::string> americanSet{"boutique", "coffee", "diner", "taqueria", "chinese", "pizza", "corner", "pharmacy", "laundromat", "bakery", "bar", "books",
    "gallery", "coffee-mod", "smoke", "optician", "liquor", "office", "hall-lobby", "hall-mall", "home-kitchen", "home-living", "home-bedroom"};
  return r == Region::French ? frenchSet : americanSet;
}
inline int indexOf(Region r, const std::string& t) {
  const auto& v = TRADES(r);
  const auto at = [&](const std::string& name) { for (size_t i = 0; i < v.size(); i++) if (v[i] == name) return (int)i; return -1; };
  if (const int i = at(t); i >= 0) return i;
  // the same trade by the other set's name: a city that speaks one language may have the other's rooms (Montreal)
  static const std::vector<std::pair<const char*, const char*>> same{
    {"boulangerie", "bakery"}, {"patisserie", "bakery"}, {"cafe", "coffee"}, {"coffee-shop", "coffee-mod"}, {"salon-the", "coffee-mod"}, {"bistrot", "diner"},
    {"restaurant", "diner"}, {"asian", "chinese"}, {"tabac", "smoke"}, {"pharmacie", "pharmacy"}, {"opticien", "optician"}, {"epicerie", "corner"},
    {"librairie", "books"}, {"mode", "boutique"}, {"fleuriste", "boutique"}, {"galerie", "gallery"}, {"cafe-zinc", "bar"}, {"caviste", "liquor"},
    {"home-cuisine", "home-kitchen"}, {"home-salon", "home-living"}, {"home-chambre", "home-bedroom"}};
  for (const auto& p : same) {
    if (t == p.first) if (const int i = at(p.second); i >= 0) return i;
    if (t == p.second) if (const int i = at(p.first); i >= 0) return i;
  }
  return -1;
}
inline int OFFICE(Region r) { return indexOf(r, "office"); }  // :43
inline int HALL(Region r) { return indexOf(r, "hall-lobby"); }  // :45
inline int HOME0(Region r) { return indexOf(r, r == Region::French ? "home-cuisine" : "home-kitchen"); }  // :48

/** how often each trade turns up behind a shopfront nobody named (:56) */
inline const std::vector<double>& TRADE_MIX(Region r) {
  static const std::vector<double> frenchSet{10, 6, 3, 4, 7, 6, 4, 3, 3, 2, 4, 2, 2, 8, 3, 4, 2, 3, 3, 3, 0, 0, 3, 4, 2};
  static const std::vector<double> americanSet{10, 5, 3, 4, 4, 3, 5, 2, 2, 2, 3, 2, 2, 4, 2, 1, 4, 3, 0, 0, 26, 32, 14};
  return r == Region::French ? frenchSet : americanSet;
}

/** the sheet cell of trade t's room (front = +1) (:151) */
inline std::pair<int, int> cellOf(int t, bool front) {
  const int i = 2 * t + (front ? 1 : 0);
  return {i % SHEET_COLS, i / SHEET_COLS};  // col, row
}

// ---------------------------------------------------------------------------------------------------------------- tradeOf (:74-:144)
namespace detail {
/** UTF-8 -> UTF-32 */
inline std::wstring decode(const std::string& s) {
  std::wstring o;
  for (size_t i = 0; i < s.size();) {
    const unsigned char c = (unsigned char)s[i];
    uint32_t cp; int n;
    if (c < 0x80) { cp = c; n = 1; } else if ((c >> 5) == 6) { cp = c & 0x1f; n = 2; } else if ((c >> 4) == 14) { cp = c & 0x0f; n = 3; } else if ((c >> 3) == 30) { cp = c & 7; n = 4; } else { cp = c; n = 1; }
    for (int k = 1; k < n && i + k < s.size(); k++) cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3f);
    i += n;
    o.push_back((wchar_t)cp);
  }
  return o;
}
/** lower-cased the way a JS /i regex canonicalises the letters these patterns hold (ASCII and Latin-1) */
inline std::wstring foldLower(const std::string& s) {
  std::wstring o = decode(s);
  for (wchar_t& c : o) {
    if (c >= L'A' && c <= L'Z') c += 32;
    else if (c >= 0xC0 && c <= 0xDE && c != 0xD7) c += 32;
  }
  return o;
}
struct Word { std::wregex re; std::string trade; };
inline Word W(const wchar_t* pat, const char* trade) { return {std::wregex(pat, std::regex::ECMAScript), trade}; }
inline const std::vector<Word>& words(Region r) {
  static const std::vector<Word> frenchSet = {
    W(LR"(boulang|bakery|\bpain\b|fournil|baguette|^paul$)", "boulangerie"), W(LR"(p[âa]tiss|chocolat|macaron|confis|pastry|confectionery)", "patisserie"),
    W(LR"(bar[- ]tabac|\bzinc\b)", "cafe-zinc"), W(LR"(\btabac\b|tobacco|newsagent|\bpmu\b|\bpresse\b|maison de la presse)", "tabac"),
    W(LR"(pharma|chemist)", "pharmacie"), W(LR"(opti(que|cien|cian)|lunet|krys|afflelou)", "opticien"),
    W(LR"(coffee|espresso|torr[ée]fact|roaster|\bbarista)", "coffee-shop"), W(LR"(cavist|\bcaves?\b|\bvins?\b|\bwine\b|nicolas|alcohol|spirits|whisk|champagne)", "caviste"),
    W(LR"(fleuris|\bfleurs?\b|florist)", "fleuriste"), W(LR"(salon de th|\btea\b|\bth[ée]\b)", "salon-the"), W(LR"(galer|galler|antiq)", "galerie"),
    W(LR"(librair|\blivres?\b|\bbooks?\b|bouquin|papeter|stationery)", "librairie"),
    W(LR"(sushi|japon|ramen|\bpho\b|chinois|chinese|\bthai\b|vi[eê]t|\bwok\b|asia|cor[ée]e|korea|noodle|japanese|vietnamese)", "asian"),
    W(LR"([ée]picer|fromag|primeur|boucher|traiteur|\bdeli\b|cheese|butcher|greengrocer|supermarket|convenience|franprix|monop|carrefour)", "epicerie"),
    W(LR"(caf[ée]|\bbar\b|\bpub\b)", "cafe"), W(LR"(bistr|brasser|cr[êe]per|bouillon)", "bistrot"),
    W(LR"(restaurant|pizz|trattoria|cuisine|\btable\b|gastro|grill|fast_food|burger)", "restaurant"),
    W(LR"(agence|immobili|\bbanque\b|assurance|cabinet|notaire|avocat|bureau|estate_agent|\bbank\b|insurance|office)", "office"),
    W(LR"(\bmode\b|chaussure|boutique|clothes|shoes|fashion|bijou|jewel|maroquin|\bbags?\b|horlog|watch)", "mode"),
  };
  static const std::vector<Word> americanSet = {
    W(LR"(coffee|caf[ée]|espresso|roast|\btea\b|boba)", "coffee"), W(LR"(diner|breakfast|pancake|grill|burger|fast_food)", "diner"),
    W(LR"(taco|taquer|burrito|mexic|cantina)", "taqueria"), W(LR"(dim sum|chinese|\bwok\b|noodle|dumpling|asian|sushi|\bthai\b|\bpho\b|ramen|japanese|vietnamese|korean)", "chinese"),
    W(LR"(pizz)", "pizza"), W(LR"(pharm|\bdrugs?\b|chemist|\brx\b)", "pharmacy"),
    W(LR"(liquor|\bwine\b|spirits|alcohol|bottle shop|beverage)", "liquor"), W(LR"(market|grocery|\bdeli\b|convenience|corner|\bmart\b|supermarket)", "corner"), W(LR"(laund|washeteria|\bwash\b|cleaners|dry_cleaning)", "laundromat"),
    W(LR"(baker|bagel|donut|pastry|patisserie|confectionery)", "bakery"), W(LR"(\bbar\b|\bpub\b|tavern|saloon|brew|lounge)", "bar"),
    W(LR"(\bbooks?\b|comic|records|stationery)", "books"), W(LR"(galler|art space|\bart\b|antiq)", "gallery"),
    W(LR"(smoke|tobacco|\bvape\b|cigar|head shop)", "smoke"), W(LR"(optic|eyewear|vision|optometr|spectacle)", "optician"),
    W(LR"(realty|real estate|\bbank\b|insurance|\blaw\b|attorney|accountant|\btax\b|estate_agent|office|credit union)", "office"),
    W(LR"(restaurant|kitchen|bistro|cuisine)", "diner"), W(LR"(outfitter|shoes|jewel|clothes|boutique|fashion)", "boutique"),
  };
  return r == Region::French ? frenchSet : americanSet;
}
}  // namespace detail

/** the variants of a trade that comes in several rooms: a named shop picks one by its name (:68) */
inline const std::vector<std::string>* variantsOf(Region r, const std::string& t) {
  static const std::vector<std::string> pc{"cafe", "cafe-zinc", "salon-the"}, sc{"coffee", "coffee-mod"};
  if (r == Region::French && t == "cafe") return &pc;
  if (r == Region::American && t == "coffee") return &sc;
  return nullptr;
}

/** the room of a trade known by name (a real place, pois.hpp); a trade with several rooms picks one by the shop's name; -1 unknown */
inline int tradeNamed(Region r, const std::string& trade, const std::string& name) {
  const std::vector<std::string>* v = variantsOf(r, trade);
  if (!v) return indexOf(r, trade);
  uint32_t h = 0;
  for (const unsigned char c : name) h = h * 31u + c;
  return indexOf(r, (*v)[(size_t)(h % (uint32_t)v->size())]);
}

/** A shop's trade from its name or its OSM tag; -1 when nothing says (:130). Word stems, first match wins. */
inline int tradeOf(Region r, const std::string& name, const std::string& tag = "") {
  for (const std::string* s : {&tag, &name}) {
    if (s->empty()) continue;
    const std::wstring w = detail::foldLower(*s);
    for (const detail::Word& wd : detail::words(r)) {
      if (!std::regex_search(w, wd.re)) continue;
      const std::vector<std::string>* v = variantsOf(r, wd.trade);
      if (!v) return indexOf(r, wd.trade);
      int32_t h = 0;  // for (const ch of name) h = (h * 31 + ch.charCodeAt(0)) | 0  (a code point's first UTF-16 unit)
      for (wchar_t cp : detail::decode(name)) {
        uint32_t u = (uint32_t)cp;
        if (u > 0xFFFF) u = 0xD800 + ((u - 0x10000) >> 10);
        h = (int32_t)((uint32_t)h * 31u + u);
      }
      const int64_t a = h < 0 ? -(int64_t)h : (int64_t)h;
      return indexOf(r, (*v)[(size_t)(a % (int64_t)v->size())]);
    }
  }
  return -1;
}

// ---------------------------------------------------------------------------------------------------------------- the photographed rooms (tools/shop-interiors, shop_rooms.hpp)
// A trade (above) is coarse: "mode" is clothes, shoes and jewels, "boutique" anything. A room has a kind, finer: a shop's name may say it; else the trade's odds do.
struct KindOdds { const char* kind; double w; };
/** what may stand behind a trade's window, and how often */
inline const std::vector<KindOdds>& kindsOf(Region r, const std::string& t) {
  using K = std::vector<KindOdds>;
  static const std::vector<std::pair<std::string, K>> frenchSet{
    {"boutique", {{"hair", 24}, {"gifts", 26}, {"clothes", 18}, {"phone", 7}, {"hardware", 6}, {"laundry", 6}, {"toys", 4}, {"shoes", 4}, {"agency", 3}, {"jewels", 2}}},
    {"boulangerie", {{"boulangerie", 1}}}, {"patisserie", {{"patisserie", 1}}}, {"cafe", {{"cafe", 7}, {"bar", 3}}}, {"cafe-zinc", {{"cafe", 6}, {"bar", 2}}}, {"salon-the", {{"coffee", 1}, {"patisserie", 1}, {"cafe", 1}}}, {"coffee-shop", {{"coffee", 3}, {"cafe", 1}}},
    {"bistrot", {{"restaurant", 3}, {"cafe", 1}}}, {"restaurant", {{"restaurant", 6}, {"italian", 1}}}, {"asian", {{"asian", 1}}}, {"tabac", {{"tabac", 1}}}, {"pharmacie", {{"pharmacy", 1}}}, {"opticien", {{"optician", 1}}},
    {"epicerie", {{"grocer", 50}, {"supermarket", 20}, {"butcher", 12}, {"cheese", 12}, {"fish", 6}}}, {"fleuriste", {{"florist", 1}}}, {"librairie", {{"books", 1}}}, {"mode", {{"clothes", 66}, {"shoes", 14}, {"jewels", 14}, {"gifts", 6}}},
    {"galerie", {{"gallery", 1}}}, {"caviste", {{"wine", 1}}}, {"office", {{"agency", 1}}}, {"hall-lobby", {{"lobby", 1}}}, {"hall-mall", {{"mall", 1}}}, {"home-cuisine", {{"kitchen", 1}}}, {"home-salon", {{"living", 1}}}, {"home-chambre", {{"bedroom", 1}}}};
  static const std::vector<std::pair<std::string, K>> americanSet{
    {"boutique", {{"clothes", 26}, {"hair", 24}, {"gifts", 20}, {"thrift", 8}, {"hardware", 6}, {"phone", 6}, {"shoes", 5}, {"jewels", 3}, {"florist", 2}}},
    {"coffee", {{"coffee", 5}, {"boba", 1}}}, {"coffee-mod", {{"coffee", 1}}}, {"diner", {{"diner", 5}, {"restaurant", 4}, {"italian", 2}}}, {"taqueria", {{"taqueria", 1}}}, {"chinese", {{"asian", 1}}}, {"pizza", {{"pizza", 2}, {"italian", 1}}}, {"corner", {{"corner", 6}, {"grocer", 3}, {"supermarket", 1}}},
    {"pharmacy", {{"pharmacy", 1}}}, {"laundromat", {{"laundry", 1}}}, {"bakery", {{"bakery", 3}, {"sweets", 1}}}, {"bar", {{"bar", 1}}}, {"books", {{"books", 3}, {"records", 1}}}, {"gallery", {{"gallery", 1}}}, {"smoke", {{"corner", 1}}}, {"optician", {{"optician", 1}}},
    {"liquor", {{"wine", 1}, {"corner", 1}}}, {"office", {{"agency", 1}}}, {"hall-lobby", {{"lobby", 1}}}, {"hall-mall", {{"mall", 1}}}, {"home-kitchen", {{"kitchen", 1}}}, {"home-living", {{"living", 1}}}, {"home-bedroom", {{"bedroom", 1}}}};
  static const K none;
  for (const auto& kv : r == Region::French ? frenchSet : americanSet) if (kv.first == t) return kv.second;
  return none;
}
/** a kind a shop's name gives away within a coarse trade; "" when it says nothing */
inline std::string kindNamed(Region r, const std::string& trade, const std::string& name) {
  static const std::vector<std::pair<std::string, detail::Word>> all{
    {"boutique", detail::W(LR"(coiff|barb(er|ier)|\bhair|\bsalon\b|\bnails?\b|onglerie|beaut|esth[ée]ti|\bspa\b|skin ?care|\b(eye)?brows?\b|\blash|wellness|tatou|tattoo|massage)", "hair")}, {"boutique", detail::W(LR"(pressing|laverie|laund|blanchisserie|cleaners)", "laundry")},
    {"boutique", detail::W(LR"(quincaill|droguerie|bricol|serrur|cordonn|hardware|outils?\b|\btools?\b)", "hardware")}, {"boutique", detail::W(LR"(phone|mobile|t[ée]l[ée]com|\bsfr\b|informatique|computer|electron|wireless)", "phone")},
    {"boutique", detail::W(LR"(jouet|\btoys?\b|\bjeux\b|\bgames?\b)", "toys")}, {"boutique", detail::W(LR"(fleur|florist|flower|floral)", "florist")}, {"boutique", detail::W(LR"(thrift|vintage|friperie|goodwill|second ?hand)", "thrift")},
    {"boutique", detail::W(LR"(record|vinyl|disque)", "records")}, {"boutique", detail::W(LR"(d[ée]co\b|maison|\bhome\b|\bgifts?\b|cadeau|souvenir|concept|parfum|cosm[ée]ti|bougie)", "gifts")},
    {"mode", detail::W(LR"(chauss|\bshoes?\b|bott(e|ier)|sneaker|soulier|footwear|birkenstock|foot ?locker|minelli|\baldo\b|salamander|\bandr[ée]$|courir$)", "shoes")}, {"mode", detail::W(LR"(bijou|joaill|jewel|diamant|diamond|\bor\b|\bgold\b|horlog|montre|\bwatch)", "jewels")},
    {"restaurant", detail::W(LR"(pizz|trattor|ristor|\bitali|osteria|\bpasta)", "italian")}, {"bistrot", detail::W(LR"(pizz|trattor|ristor|\bitali|osteria|\bpasta)", "italian")}, {"diner", detail::W(LR"(trattor|ristor|\bitali|osteria|\bpasta)", "italian")},
    {"epicerie", detail::W(LR"(boucher|charcut|butcher|triperie|volaill|\bviandes?\b|\bmeat)", "butcher")}, {"epicerie", detail::W(LR"(fromag|cr[èe]merie|cheese)", "cheese")}, {"epicerie", detail::W(LR"(poisson|mar[ée]e|seafood|\bfish)", "fish")},
    {"epicerie", detail::W(LR"(primeur|fruit|l[ée]gume|\bbio\b|produce|[ée]picerie)", "grocer")}, {"epicerie", detail::W(LR"(supermarch|march[ée]\b|\bcity\b|express|supermarket|\bfoods\b)", "supermarket")},
    {"cafe", detail::W(LR"(\bbar\b|\bpub\b|cocktail|\bclub\b)", "bar")}, {"coffee", detail::W(LR"(boba|\btea\b|bubble|\bmilk)", "boba")}, {"bakery", detail::W(LR"(sweet|candy|chocolat|ice cream|cream(ery)?\b|dessert|cake)", "sweets")}, {"books", detail::W(LR"(record|vinyl|music)", "records")},
  };
  const std::string group = trade == "boutique" || trade == "mode" ? "boutique" : trade == "corner" ? "epicerie" : trade == "cafe-zinc" ? "cafe" : trade == "coffee-mod" ? "coffee" : trade;
  const std::wstring w = detail::foldLower(name);
  const bool wear = trade == "mode";   // (a clothes shop called "Maison ..." sells clothes)
  for (const auto& kv : all) if ((!wear || kv.first == "mode" || kv.second.trade == "thrift") && (kv.first == group || (group == "boutique" && kv.first == "mode")) && std::regex_search(w, kv.second.re) && roomsOf((int)r, kv.second.trade).second > 0) return kv.second.trade;
  return "";
}
/** the room behind a hand-made landmark's shop window, by what its sign says ("Camera House CAMERAS · LUGGAGE"); `other` when it says nothing */
inline std::string kindSaid(Region r, const std::string& said, const std::string& other) {
  static const std::vector<detail::Word> first{   // what tourists' streets sell and the city's own trades do not list; first match wins
    detail::W(LR"(camera|photo|electronic|phone|watches)", "phone"), detail::W(LR"(cand(y|ies)|sugar|chocolat|fudge|sweets?\b|taffy|ice cream|gelato|cotton candy)", "sweets"),
    detail::W(LR"(hood(ie|y)|t-?shirts?|\btees?\b|apparel|\bwear\b|sweatshirt|jacket|\bsocks?\b|\bhats?\b|clothing|denim|leather)", "clothes"), detail::W(LR"(sunglass|\bshades\b)", "optician"), detail::W(LR"(jewel|pearl|\bgold\b|silver|diamond)", "jewels"),
    detail::W(LR"(\btoys?\b|\bpuppets?\b|\bgames?\b)", "toys"), detail::W(LR"(crepe|coffee|espresso)", "coffee"), detail::W(LR"(boba|\btea\b)", "boba"), detail::W(LR"(pizza)", "pizza"), detail::W(LR"(crab|chowder|seafood|grill|grotto|restaurant|bistro|oyster)", "restaurant"),
    detail::W(LR"(liquor|\bbeer\b|\bwine)", "wine"), detail::W(LR"(souvenir|gifts?\b|magnet|\bcards?\b|curio|ornament|christmas|music box)", "gifts")};
  if (said.empty()) return other;
  const std::wstring w = detail::foldLower(said); for (const detail::Word& q : first) if (std::regex_search(w, q.re) && roomsOf((int)r, q.trade).second > 0) return q.trade;
  const int t = tradeOf(r, said); if (t < 0) return other;
  for (const auto& kv : detail::words(r)) if (std::regex_search(w, kv.re)) { const std::string k = kindNamed(r, kv.trade, said); if (!k.empty()) return k; const auto& o = kindsOf(r, kv.trade); for (const KindOdds& q : o) if (roomsOf((int)r, q.kind).second > 0) return q.kind; break; }
  return other;
}
inline uint32_t mix32(uint32_t h) { h ^= h >> 16; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; return h ^ (h >> 16); }
/** one of a kind's rooms by a hash; -1 when the city has none */
inline int roomOfKind(Region r, const std::string& kind, uint32_t h) { const auto k = roomsOf((int)r, kind); return k.second ? k.first + (int)(h % (uint32_t)k.second) : -1; }
/** a trade's room for a hash: its kind by the odds, then one of that kind's rooms */
inline int roomOfTrade(Region r, const std::string& trade, uint32_t h) {
  const auto& k = kindsOf(r, trade); double sum = 0; for (const KindOdds& o : k) if (roomsOf((int)r, o.kind).second) sum += o.w;
  double at = (double)(mix32(h ^ 0x9e3779b9u) & 0xffffff) / 16777216.0 * sum;
  for (const KindOdds& o : k) if (roomsOf((int)r, o.kind).second && (at -= o.w) < 0) return roomOfKind(r, o.kind, mix32(h));
  return 0;
}
/** what a shop's room may be when nobody said which of its trade it is: only what is not wrong for any of them (no hairdresser, no fishmonger) */
inline const std::vector<KindOdds>& neutralOf(Region r, const std::string& t) {
  static const std::vector<std::pair<std::string, std::vector<KindOdds>>> all{{"boutique", {{"gifts", 1}}}, {"mode", {{"clothes", 1}}}, {"epicerie", {{"grocer", 2}, {"supermarket", 1}}}, {"corner", {{"corner", 3}, {"grocer", 1}}}, {"cafe", {{"cafe", 1}, {"coffee", 1}}},
    {"cafe-zinc", {{"cafe", 1}}}, {"coffee-shop", {{"coffee", 1}}}, {"coffee", {{"coffee", 1}}}, {"bakery", {{"bakery", 1}}}, {"books", {{"books", 1}}}, {"liquor", {{"wine", 1}}}, {"bistrot", {{"restaurant", 1}}}};
  for (const auto& kv : all) if (kv.first == t) return kv.second;
  return kindsOf(r, t);
}
/** San Francisco: the finer kind a name gives away, over what the map says ("bar" is a tag on 466 rows): bars by sort, tables by kitchen, a hotel's own lobby, art. Only kinds the sheet has (a phone has none of them: the coarse kind stays). */
inline std::string refined(Region r, const std::string& trade, const std::string& kind, const std::string& name, uint32_t h) {
  if (r != Region::American) return kind;
  struct Fine { const char* group; detail::Word w; };
  static const std::vector<Fine> all{
    {"bar", detail::W(LR"(\bhotel\b|\binn\b)", "hotelbar")}, {"bar", detail::W(LR"(sport|\bgames?\b|stadium|arena|dugout|bleacher|champion|\bales?\b|\btaps?\b|brew|beer|\bpub\b|irish)", "sportsbar")}, {"bar", detail::W(LR"(\bwines?\b|\bvino|\bvin\b|enotec|cellar|cork|barrel|somm)", "winebar")},
    {"bar", detail::W(LR"(cocktail|lounge|speakeasy|\bclub\b|spirits|\brum\b|\bgin\b|whisk|martini|parlou?r|social|\bden\b)", "cocktail")}, {"bar", detail::W(LR"(tavern|saloon|\bdive\b|\bbar\b|\binn\b|\broom\b|'s$|\bold\b)", "dive")},
    {"chinese", detail::W(LR"(sushi|japan|izakaya|omakase|sashimi|\broll\b|nigiri|\bmaki)", "sushi")}, {"chinese", detail::W(LR"(dim ?sum|dumpling|\bbao\b|\bbun\b|tea ?house|seafood|palace|garden)", "dimsum")},
    {"diner", detail::W(LR"(sushi|izakaya|omakase|sashimi)", "sushi")}, {"diner", detail::W(LR"(dim ?sum|dumpling)", "dimsum")}, {"diner", detail::W(LR"(\bwine)", "winebar")},
    {"diner", detail::W(LR"(frenchSet|steak|\bchop|oyster|brasserie|bistro|\bchez\b|\ble\b|\bla table|\bmaison\b|prime|\bclub\b|\bfine\b|\btable\b|\bhouse\b)", "whitecloth")},
  };
  const std::string g = kind == "bar" || trade == "bar" ? "bar" : kind == "asian" || trade == "chinese" ? "chinese" : (trade == "diner" && (kind.empty() || kind == "restaurant")) ? "diner" : trade == "hall-lobby" ? "hall" : "";
  if (g.empty() || !(kind.empty() || kind == "bar" || kind == "asian" || kind == "restaurant" || kind == "lobby" || kind == "hotel")) return kind;
  const auto have = [&](const char* k) { return roomsOf((int)r, k).second > 0; };
  if (g == "hall") { static const detail::Word stage = detail::W(LR"(theat|cinema|playhouse|\bopera|ballroom)", "theatre"); return have("inn") && !std::regex_search(detail::foldLower(name), stage.re) ? "inn" : kind; }
  const std::wstring w = detail::foldLower(name);
  for (const Fine& f : all) if (g == f.group && have(f.w.trade.c_str()) && std::regex_search(w, f.w.re)) return f.w.trade;
  if (g == "bar" && have("dive")) { const char* const some[] = {"", "", "cocktail", "dive", "sportsbar", "winebar"}; const std::string k = some[mix32(h ^ 0x5bd1u) % 6]; return k.empty() ? kind : k; }   // (a bar whose name says nothing may be any of them)
  return kind;
}
/** a counter where one orders and carries a tray: by the name, whatever trade the map or the survey gave it (a burger chain is a "restaurant" there, and got white tablecloths); "" when it is none, or the trade sells no food */
inline std::string trayKind(Region r, const std::string& trade, const std::string& name) {
  static const std::vector<std::string> food{"restaurant", "bistrot", "cafe", "cafe-zinc", "salon-the", "coffee-shop", "boulangerie", "epicerie", "diner", "coffee", "coffee-mod", "corner", "bakery", "bar", "taqueria", "boutique"};
  static const detail::Word sandwich = detail::W(LR"((^|\W)subway($|\W)|sandwich|\bsubs\b|submarine|panini|class.?croute|pomme de pain|jersey mike|quizno|jimmy john|togo.?s\b|cheesesteak|\bbagels?\b)", "sandwich");
  static const detail::Word tray = detail::W(LR"(mc ?donald|\bmcdo\b|burger|\bkfc\b|kentucky fried|^quick$|five guys|popeye|taco bell|\bwendy.?s\b|jack in the box|carl.?s jr|in-n-out|\barby.?s\b|chick-?fil|shake shack|\bsuper duper\b|smash|o.?tacos|kebab|k[ée]bap|d[öo]ner|fast.?food|restauration rapide|fried chicken|\bwings\b|poulet frit|\bhot ?dogs?\b)", "fastfood");
  static const detail::Word sure = detail::W(LR"(mc ?donald|burger king|\bkfc\b|subway|restauration rapide|fast.?food)", "");
  if (name.empty() || std::find(food.begin(), food.end(), trade) == food.end()) return "";
  const std::wstring w = detail::foldLower(name); if (trade == "boutique" && !std::regex_search(w, sure.re)) return "";   // (of a plain shop only what can be nothing else)
  for (const detail::Word* q : {&sandwich, &tray}) if (roomsOf((int)r, q->trade).second > 0 && std::regex_search(w, q->re)) return q->trade;
  return "";
}
/** the room of a named shop at a place (cm): the same one every time it loads; kind: what the survey or the map says it is */
/** a neighbour has all the rooms of this kind already: a kind that a passer-by takes for the same trade (San Francisco has one or two rooms of many) */
inline std::vector<std::string> nearKinds(const std::string& kind) {
  static const std::map<std::string, std::vector<std::string>> all{{"gifts", {"thrift", "clothes"}}, {"coffee", {"bakery"}}, {"bar", {"dive", "cocktail"}}, {"dive", {"bar"}}, {"cocktail", {"bar"}}, {"sportsbar", {"dive", "bar"}}, {"winebar", {"cocktail"}}, {"restaurant", {"diner", "italian"}}, {"diner", {"restaurant"}}, {"italian", {"restaurant"}},
    {"asian", {"dimsum"}}, {"dimsum", {"asian"}}, {"whitecloth", {"restaurant"}}, {"fastfood", {"sandwich"}}, {"sandwich", {"fastfood"}}, {"corner", {"grocer"}}, {"grocer", {"corner"}}, {"agency", {"desks"}}, {"clothes", {"thrift"}}, {"thrift", {"clothes"}}};
  const auto it = all.find(kind); return it == all.end() ? std::vector<std::string>{} : it->second;
}
inline std::string kindOfRoom(Region r, int room) { for (const auto& k : roomRuns((int)r)) if (room >= k.first && room < k.first + k.count) return k.kind; return ""; }
inline int roomFor(Region r, int trade, const std::string& name, double x, double z, const std::string& said, int turn);
/** the room by a place's whole number (poi_fronts.hpp Decider): turn % 12 which of the kind, turn / 12 % 8 which near kind, if not its own */
inline int roomByTurn(Region r, int trade, const std::string& name, double x, double z, const std::string& said, int turn) {
  if (turn < 0) return roomFor(r, trade, name, x, z, said, -1); const int q = roomFor(r, trade, name, x, z, said, turn % 12), a = turn / 12 % 8; if (!a) return q;
  const auto alt = nearKinds(kindOfRoom(r, q)); const int o = a <= (int)alt.size() ? roomOfKind(r, alt[(size_t)a - 1], (uint32_t)(turn % 12)) : -1; return o >= 0 ? o : q;
}
/** turn: 0..11 where the neighbours are known (poi_fronts.hpp): two of a kind side by side get two rooms */
inline int roomFor(Region r, int trade, const std::string& name, double x, double z, const std::string& said = "", int turn = -1) {
  const auto& T = TRADES(r); const std::string t = trade >= 0 && trade < (int)T.size() ? T[(size_t)trade] : "boutique";
  uint32_t h = 2166136261u; for (const unsigned char c : name) h = (h ^ c) * 16777619u; h = mix32(h ^ (uint32_t)(int32_t)std::floor(x) * 73856093u ^ (uint32_t)(int32_t)std::floor(z) * 19349663u);
  const uint32_t one = turn < 0 ? h : (uint32_t)turn; if (const std::string k = trayKind(r, t, name); !k.empty()) return roomOfKind(r, k, one);
  const std::string kind = refined(r, t, said, name, h);
  if (kind != "mall" && kind != "store" && !kind.empty()) if (const int q = roomOfKind(r, kind, one); q >= 0) return q;   // (a theatre's lobby is a theatre's alone; a mall or a department store is never behind one shop's front: room_slots.hpp has those)
  if (t == "hall-mall") return roomOfTrade(r, "boutique", h);
  if (const std::string k = kindNamed(r, t, name); !k.empty()) return roomOfKind(r, k, one);
  double sum = 0; for (const KindOdds& o : neutralOf(r, t)) if (roomsOf((int)r, o.kind).second) sum += o.w;
  double at = (double)(mix32(h ^ 0x9e3779b9u) & 0xffffff) / 16777216.0 * sum;
  for (const KindOdds& o : neutralOf(r, t)) if (roomsOf((int)r, o.kind).second && (at -= o.w) < 0) return roomOfKind(r, o.kind, turn < 0 ? mix32(h) : one);
  return roomOfTrade(r, t, h);
}
constexpr int PICK_N = 128;
/** the shader's draw for a nameless shop: PICK_N rooms, each trade as often as TRADE_MIX has it (never a hall or a flat), its kinds by their odds, its rooms in turn */
inline std::array<int, PICK_N> pickTable(Region r) {
  std::array<int, PICK_N> out{}; std::vector<double> w((size_t)std::max(roomCount((int)r), 1), 0.0); const auto& T = TRADES(r); const auto& M = TRADE_MIX(r); double sum = 0;
  for (size_t t = 0; t < T.size(); t++) {
    if (T[t].compare(0, 5, "home-") == 0 || T[t].compare(0, 5, "hall-") == 0) continue;
    const auto& k = kindsOf(r, T[t]); double s = 0; for (const KindOdds& o : k) if (roomsOf((int)r, o.kind).second) s += o.w;
    for (const KindOdds& o : k) { const auto q = roomsOf((int)r, o.kind); for (int i = 0; i < q.second; i++) w[(size_t)(q.first + i)] += M[t] * o.w / s / q.second; }
  }
  for (double v : w) sum += v;
  double acc = 0; size_t at = 0;   // evenly through the sum, so every room with a fair share is in
  for (int i = 0; i < PICK_N; i++) { const double want = (i + 0.5) / PICK_N * sum; while (at + 1 < w.size() && acc + w[at] <= want) acc += w[at++]; out[(size_t)i] = (int)at; }
  return out;
}
/** first room and count of the flats, the open offices, the halls */
struct Groups { int home0 = 0, homes = 0, desk0 = 0, desks = 0, hall0 = 0, halls = 0; };
inline Groups groupsOf(Region r) {
  Groups g; const auto k = roomsOf((int)r, "kitchen"), d = roomsOf((int)r, "desks"), o = roomsOf((int)r, "lobby");
  g.home0 = k.first; g.homes = k.second; g.desk0 = d.first; g.desks = d.second; g.hall0 = o.first; g.halls = o.second; return g;   // (a landmark's glass only; every other window: room_slots.hpp)
}

// ---------------------------------------------------------------------------------------------------------------- the registry (:130-:181)
/** fronts sent to the shader (:21) */
constexpr int SHOP_N = 24;
/** a front further than this from the eye is not worth a list slot (:25) */
constexpr double SHOP_LIST_R = 90;
constexpr double SHOP_IM_FAR = 70;  // :23

struct Front { double x = 0, z = 0; int trade = 0; double hw = 0, nx = 0, nz = 0; int room = 0; };

/** the shader's cumulative trade odds and the region's first-of-kind trade indices (bindShopInteriors :293) */
struct Mix {
  std::array<double, 24> cum{};
  double tradeN = 0, home0 = 0, office = 0, hall0 = 0;
};
inline Mix mixOf(Region r) {
  const std::vector<double>& mix = TRADE_MIX(r);
  double sum = 0;
  for (double v : mix) sum += v;
  Mix m; double acc = 0;
  for (size_t i = 0; i < 24; i++) m.cum[i] = i < mix.size() ? (acc += mix[i]) / sum : 1;
  m.tradeN = (double)mix.size();
  m.home0 = HOME0(r) < 0 ? 99 : HOME0(r);
  m.office = OFFICE(r); m.hall0 = HALL(r);
  return m;
}

/**
 * The signed shopfronts by tile, in the order the tiles registered (a JS Map: re-registering a dropped tile puts it last), and the per-frame nearest-SHOP_N
 * list. Thread safe: the tile worker registers, the main thread reads.
 */
struct Registry {
  Region region = Region::French;
  std::mutex mu;
  std::list<std::pair<std::string, std::vector<Front>>> fronts;
  double lastX = INFINITY, lastZ = INFINITY;  // :318
  long version = 0;  // bumped by every register / drop

  Registry() {}
  explicit Registry(Region r) : region(r) {}

  /** a signed shop (signs.ts), by its tile; the trade read from its name; halfWidth metres along its wall (:130) */
  void registerShopFront(const std::string& tile, double x, double z, const std::string& name, double halfWidth, double nx = 0, double nz = 0, const std::string& tag = "") {
    const int known = tag.size() > 1 && tag[0] == '=' ? tradeNamed(region, tag.substr(1), name) : -1;  // "=trade": a real place's (signs.hpp Hung::trade)
    const int trade = std::max(0, known >= 0 ? known : tradeOf(region, name, tag));
    const int room = roomFor(region, trade, name, x, z);
    std::lock_guard<std::mutex> g(mu);
    std::vector<Front>* l = nullptr;
    for (auto& kv : fronts) if (kv.first == tile) { l = &kv.second; break; }
    if (!l) { fronts.emplace_back(tile, std::vector<Front>()); l = &fronts.back().second; }
    l->push_back({x, z, trade, halfWidth, nx, nz, room});
    version++;
  }
  void dropShopFronts(const std::string& tile) {
    std::lock_guard<std::mutex> g(mu);
    for (auto it = fronts.begin(); it != fronts.end(); ++it) if (it->first == tile) { fronts.erase(it); break; }
    version++;
  }
  /** force the next update (a tile came or went) (:331) */
  void shopFrontsChanged() { std::lock_guard<std::mutex> g(mu); lastX = INFINITY; }

  /** the list for the shader, 4 numbers a slot (x, z, trade, half-width), trade -1 = unused (:296 EMPTY) */
  static std::array<double, SHOP_N * 4> empty() {
    std::array<double, SHOP_N * 4> a{};
    for (int i = 0; i < SHOP_N * 4; i++) a[i] = i % 4 == 2 ? -1 : 0;
    return a;
  }
  /** each frame (:316 updateShopFronts; rooms: the room of each listed front): false while the eye has moved under 2 m since the last list and nothing changed; else `out` is the nearest signed shops */
  bool update(double ex, double ez, std::array<double, SHOP_N * 4>& out, std::array<int, SHOP_N>* rooms = nullptr) {
    std::lock_guard<std::mutex> g(mu);
    if (std::hypot(ex - lastX, ez - lastZ) < 2) return false;
    lastX = ex; lastZ = ez;
    struct Near { const Front* f; double d; };
    std::vector<Near> near;
    for (const auto& kv : fronts) for (const Front& f : kv.second) {
      const double d = std::hypot(f.x - ex, f.z - ez);
      if (d < SHOP_LIST_R) near.push_back({&f, d});
    }
    std::stable_sort(near.begin(), near.end(), [](const Near& a, const Near& b) { return a.d < b.d; });  // JS sort is stable; (a.d - b.d) < 0
    out = empty();
    for (size_t i = 0; i < near.size() && i < (size_t)SHOP_N; i++) {
      const Front& f = *near[i].f;
      out[i * 4] = f.x; out[i * 4 + 1] = f.z; out[i * 4 + 2] = f.trade; out[i * 4 + 3] = f.hw; if (rooms) (*rooms)[i] = f.room;
    }
    return true;
  }
};

}  // namespace shop_interiors
}  // namespace geo
