// profile/shops.hpp — what the shops of a place look like: how wide, how many stand empty, their fronts, windows, what stands
// before them, and quarters whose shops are of their own (Chinatown). The words on them are the language's (geo/words/).
#pragma once
#include <algorithm>
#include "read.hpp"

namespace geo {
namespace profile {

struct ShopDistrict {
  std::string name, language;              // the signs' second language
  std::vector<LatLon> ring;
};

/** a ground floor is a home's unless `count` open shops stand within `within` metres; count 0: the rule is off */
struct HomeGround { double count = 2, within = 38; };

struct ShopFronts {
  bool joinery = false;                    // style "joinery": wooden, stone, brasserie and bakery fronts; "tile": tile and metal
  std::vector<std::array<double, 3>> paints{{0.07, 0.07, 0.075}, {0.13, 0.20, 0.30}, {0.62, 0.60, 0.55}, {0.30, 0.09, 0.07}, {0.10, 0.24, 0.21},
                                            {0.72, 0.70, 0.66}, {0.24, 0.17, 0.11}, {0.55, 0.33, 0.10}, {0.33, 0.35, 0.37}};
  double stone = 0.42, stoneEat = 0.45, stoneBake = 0.40;   // joinery: of all, the eating places, the bakers: the house's own stone, an awning and letters
  double neon = 0.55;                      // of the bars, diners, noodle places
  double mono = 0.5;                       // all in one colour: posts, frames, door, plinth, awning, board and blade
  double hoods = 0.34;                     // of the fronts without an awning: a deep one with a high front that carries the name
  double awnings = 0.42, foodAwnings = 0.6;   // of the plain fronts; the wide striped ones over a grocer's stands
  double tall = 0.22;                      // of the bars, diners, noodle houses: a tall blade up the wall; 0: no shop has one
  bool blindWalls = true;                  // a name painted big on a wall without windows
};

struct ShopWindow {
  double open = 0.45, neon = 0.28, clutter = 0.85;   // shares: a glowing OPEN, a neon picture, things stuck to the glass
  std::vector<std::string> openOnly;       // the glowing word only where the shop's name has one of these; empty: any shop
  double sausages = 0, ducks = 1.2;        // hanging in the window: how often, times HANG_SHARE
};

struct ShopOutside {
  double boards = 0.55, doorside = 0.85;   // shares: a folding board, what a late shop keeps by its door
  bool market = false;                     // wooden stands, slates and baguettes; else painted crates and shelves
  bool chalk = false;                      // a chalk board before an eating place
  std::vector<std::string> small{"iceChest", "drinks", "water", "firewood", "propane"}, big{"propane", "firewood", "water"};   // by the door (shop_goods.hpp)
};

/** how far off the pavement a front may stand; flat: only what is plainly wrong is touched */
struct ShopSteps { double tolerance = 0.12; bool flat = false; };

struct Shops {
  std::vector<ShopDistrict> districts;
  double lotWidth = 7.0;                   // m: the front of a shop
  double closed = 0.12, signed_ = 0.5;     // of the nameless fronts: shut for good; of the open ones: their trade over the door
  HomeGround homeGround;
  std::vector<double> sources;             // the lists of places (pois.hpp source) that are right whatever the building; empty: each is weighed
  double surveySource = 0;                 // where this list has been, a bay without a shop is none; 0: no such list
  ShopFronts fronts;
  ShopWindow window;
  ShopOutside outside;
  ShopSteps steps;
  std::string rooms = "american";          // the set of photographed rooms: "american", "french" (shop_interiors.hpp setNamed)
  bool roomsByTrade = false;               // neighbours of one trade get different rooms; else neighbours of any trade

  bool trusts(int source) const { return std::find(sources.begin(), sources.end(), (double)source) != sources.end(); }
};

inline void take(const Json& j, const char* k, std::vector<double>& out) {
  if (const Json* v = j.find(k); v && v->type == Json::Arr) { out.clear(); for (const Json& e : v->a) out.push_back(e.n); }
}

inline void parse(Shops& s, const Json& all) {
  for (const Json& d : all["shopDistricts"].a) {
    ShopDistrict q;
    take(d, "name", q.name); take(d, "lang", q.language); take(d, "ring", q.ring);
    s.districts.push_back(std::move(q));
  }
  const Json& j = all["shops"];
  take(j, "lotWidth", s.lotWidth); take(j, "closed", s.closed); take(j, "signed", s.signed_);
  take(j["homeGround"], "count", s.homeGround.count); take(j["homeGround"], "within", s.homeGround.within);
  take(j, "sources", s.sources); take(j, "surveySource", s.surveySource);

  const Json& f = j["fronts"];
  std::string style;
  take(f, "style", style);
  if (!style.empty()) s.fronts.joinery = style == "joinery";
  if (const Json* v = f.find("paints"); v && v->type == Json::Arr && !v->a.empty()) {
    s.fronts.paints.clear();
    for (const Json& c : v->a) if (c.a.size() == 3) s.fronts.paints.push_back({c.a[0].n, c.a[1].n, c.a[2].n});
  }
  take(f, "stone", s.fronts.stone); take(f, "stoneEat", s.fronts.stoneEat); take(f, "stoneBake", s.fronts.stoneBake);
  take(f, "neon", s.fronts.neon); take(f, "mono", s.fronts.mono); take(f, "hoods", s.fronts.hoods); take(f, "tall", s.fronts.tall);
  take(f, "awnings", s.fronts.awnings); take(f, "foodAwnings", s.fronts.foodAwnings); take(f, "blindWalls", s.fronts.blindWalls);

  const Json& w = j["window"];
  take(w, "open", s.window.open); take(w, "neon", s.window.neon); take(w, "clutter", s.window.clutter);
  take(w, "openOnly", s.window.openOnly); take(w, "sausages", s.window.sausages); take(w, "ducks", s.window.ducks);

  const Json& o = j["outside"];
  take(o, "boards", s.outside.boards); take(o, "doorside", s.outside.doorside); take(o, "market", s.outside.market);
  take(o, "chalk", s.outside.chalk); take(o, "small", s.outside.small); take(o, "big", s.outside.big);

  take(j["steps"], "tolerance", s.steps.tolerance); take(j["steps"], "flat", s.steps.flat);
  take(j["rooms"], "set", s.rooms); take(j["rooms"], "byTrade", s.roomsByTrade);
}

}  // namespace profile
}  // namespace geo
