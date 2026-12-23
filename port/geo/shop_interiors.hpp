// shop_interiors.hpp — render/shop-interiors.ts (the logic around the facade shader's SHOP_IM block) and render/shop-interiors-layout.ts (the sheet's contract).
// Pure logic, header-only: the trades of each region, the trade of a shop from its name (tradeOf), the registry of signed shopfronts (registerShopFront /
// dropShopFronts), the nearest-SHOP_N list that goes to the shader (updateShopFronts) and the shader's cumulative trade mix (bindShopInteriors).
// The shader itself is shaders/shop-interiors.gdshaderinc; the sheet loader and the uniform feed are godot/src/shop_interiors_port.h.
// Region 'paris' or 'sf' (shopRegionOf(roadPaint)).
#pragma once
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

namespace geo {
namespace shop_interiors {

// ---------------------------------------------------------------------------------------------------------------- the layout (shop-interiors-layout.ts)
constexpr double ROOM_W = 5.0, ROOM_H = 3.4, ROOM_D = 6.0, ROOM_K = 1.4, MID_D = 1.1, MID_H = ROOM_H;  // shop-interiors-layout.ts:19-27
constexpr int LAYER_PX = 512, SHEET_COLS = 8;  // :29
constexpr double HALL_W = 12, HALL_H = 8.5, HALL_D = 15;  // :54

enum class Region { Paris = 0, Sf = 1 };
inline Region shopRegionOf(const std::string& roadPaint) { return roadPaint == "paris" ? Region::Paris : Region::Sf; }  // shop-interiors.ts:127
inline const char* regionName(Region r) { return r == Region::Paris ? "paris" : "sf"; }

/** each region's trades, in layer order (shop-interiors-layout.ts:33) */
inline const std::vector<std::string>& TRADES(Region r) {
  static const std::vector<std::string> paris{"boutique", "boulangerie", "patisserie", "cafe", "bistrot", "restaurant", "asian", "tabac", "pharmacie", "opticien",
    "epicerie", "fleuriste", "librairie", "mode", "galerie", "cafe-zinc", "salon-the", "coffee-shop", "caviste", "office", "hall-lobby", "hall-mall", "home-cuisine", "home-salon", "home-chambre"};
  static const std::vector<std::string> sf{"boutique", "coffee", "diner", "taqueria", "chinese", "pizza", "corner", "pharmacy", "laundromat", "bakery", "bar", "books",
    "gallery", "coffee-mod", "smoke", "optician", "liquor", "office", "hall-lobby", "hall-mall", "home-kitchen", "home-living", "home-bedroom"};
  return r == Region::Paris ? paris : sf;
}
inline int indexOf(Region r, const std::string& t) {
  const auto& v = TRADES(r);
  for (size_t i = 0; i < v.size(); i++) if (v[i] == t) return (int)i;
  return -1;
}
inline int OFFICE(Region r) { return indexOf(r, "office"); }  // :43
inline int HALL(Region r) { return indexOf(r, "hall-lobby"); }  // :45
inline int HOME0(Region r) { return indexOf(r, r == Region::Paris ? "home-cuisine" : "home-kitchen"); }  // :48

/** how often each trade turns up behind a shopfront nobody named (:56) */
inline const std::vector<double>& TRADE_MIX(Region r) {
  static const std::vector<double> paris{10, 6, 3, 4, 7, 6, 4, 3, 3, 2, 4, 2, 2, 8, 3, 4, 2, 3, 3, 3, 0, 0, 3, 4, 2};
  static const std::vector<double> sf{10, 5, 3, 4, 4, 3, 5, 2, 2, 2, 3, 2, 2, 4, 2, 1, 4, 3, 0, 0, 26, 32, 14};
  return r == Region::Paris ? paris : sf;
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
  static const std::vector<Word> paris = {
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
  static const std::vector<Word> sf = {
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
  return r == Region::Paris ? paris : sf;
}
}  // namespace detail

/** the variants of a trade that comes in several rooms: a named shop picks one by its name (:68) */
inline const std::vector<std::string>* variantsOf(Region r, const std::string& t) {
  static const std::vector<std::string> pc{"cafe", "cafe-zinc", "salon-the"}, sc{"coffee", "coffee-mod"};
  if (r == Region::Paris && t == "cafe") return &pc;
  if (r == Region::Sf && t == "coffee") return &sc;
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

// ---------------------------------------------------------------------------------------------------------------- the registry (:130-:181)
/** fronts sent to the shader (:21) */
constexpr int SHOP_N = 24;
/** a front further than this from the eye is not worth a list slot (:25) */
constexpr double SHOP_LIST_R = 90;
constexpr double SHOP_IM_FAR = 70;  // :23

struct Front { double x = 0, z = 0; int trade = 0; double hw = 0, nx = 0, nz = 0; };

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
  Region region = Region::Paris;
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
    std::lock_guard<std::mutex> g(mu);
    std::vector<Front>* l = nullptr;
    for (auto& kv : fronts) if (kv.first == tile) { l = &kv.second; break; }
    if (!l) { fronts.emplace_back(tile, std::vector<Front>()); l = &fronts.back().second; }
    l->push_back({x, z, trade, halfWidth, nx, nz});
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
  /** each frame (:316 updateShopFronts): false while the eye has moved under 2 m since the last list and nothing changed; else `out` is the nearest signed shops */
  bool update(double ex, double ez, std::array<double, SHOP_N * 4>& out) {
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
      out[i * 4] = f.x; out[i * 4 + 1] = f.z; out[i * 4 + 2] = f.trade; out[i * 4 + 3] = f.hw;
    }
    return true;
  }
};

}  // namespace shop_interiors
}  // namespace geo
