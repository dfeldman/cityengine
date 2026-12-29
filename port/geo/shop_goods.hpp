// shop_goods.hpp — which goods stand before a shop and where (the pieces: shop_goods_mesh.hpp). Read from the walls as drawn (DrawnWall::spans: the trade, the glass, the door): fruit and vegetables before
// a grocer, pails and steps before a florist, book boxes, postcards, a rail of clothes, bread, wine. Always against the wall, never before the door, with WALK_FREE of pavement left to the kerb and to the
// line people and bicycles take where a street has none. Pure logic; godot/src/goods_port.cpp calls it once a tile.
#pragma once
#include <functional>
#include "buildings.hpp"
#include "frontage.hpp"
#include "greens.hpp"
#include "shop_goods_mesh.hpp"

namespace geo {
namespace goods {
TUNE(double, WALK_FREE, 1.6);     // m of pavement left between the goods and the kerb where there is plenty
TUNE(double, WALK_LEAST, 1.2);    // ... and on a narrow pavement (the least a town asks for)
TUNE(double, NARROW_DEEP, 0.85);  // up to a pavement of this and WALK_FREE the goods take what WALK_LEAST leaves
TUNE(double, BESIDE, 6.5);        // a foot way this near to a carriageway's edge and along it is its pavement
TUNE(double, LANE_WIDE, 4.6);     // a foot way this wide is a street of its own
TUNE(double, SEES, 12);           // how far a shop's wall looks for a kerb
TUNE(double, LANE_FREE, 1.9);     // ... between the goods and the middle of a street without a pavement of its own (a foot street, a yard)
TUNE(double, OFF_WALL, 0.05);     // the goods' back from the wall, over what the front itself sticks out
TUNE(double, DOOR_FREE, 0.22);    // beside the door
TUNE(double, MOST_LEAN, 0.09);    // a street steeper than this along the wall has no stands
TUNE(double, P_FRUIT, 0.92); TUNE(double, P_CORNER, 0.55); TUNE(double, P_SUPER, 0.30); TUNE(double, P_FLOWERS, 0.96); TUNE(double, P_BOOKS, 0.72); TUNE(double, P_CARDS, 0.42); TUNE(double, P_PAPERS, 0.35);   // which share of the shops of a trade puts something out
TUNE(double, P_RAIL, 0.26); TUNE(double, P_THRIFT, 0.80); TUNE(double, P_BREAD, 0.22); TUNE(double, P_WINE, 0.45);
constexpr int MOST_STANDS = 7;    // stands in a row before one shop

enum class Trade { None, Fruit, Flowers, Books, Cards, Clothes, Bread, Wine };
using fine::Mark; using fine::Tint;
struct Spot { double x = 0, z = 0, r = 0; };          // what people walk round
struct Laid { std::vector<Mark> marks; std::vector<Spot> posts; int fruit = 0, flowers = 0, books = 0, cards = 0, clothes = 0, bread = 0, wine = 0, narrow = 0, wanted = 0, boards = 0, doorside = 0; std::vector<double> tight; };   // tight: how much room there was where it was too little

inline Trade tradeOf(const shop_wish::Span& s, Rnd& r, bool& strong) {
  const std::string &t = s.trade, &k = s.kind; const double q = r(); const auto is = [&](const char* a) { return k == a || t == a; }; strong = true;
  if (s.shut) return Trade::None;
  if (is("florist") || is("fleuriste")) return q < P_FLOWERS ? Trade::Flowers : Trade::None;
  if (k == "butcher" || k == "fish" || k == "cheese") return Trade::None;
  if (k == "supermarket") { strong = false; return q < P_SUPER ? Trade::Fruit : Trade::None; }
  if (k == "grocer" || (t == "epicerie" && k.empty())) return q < P_FRUIT ? Trade::Fruit : Trade::None;
  if (is("corner")) { strong = false; return q < P_CORNER ? Trade::Fruit : Trade::None; }
  if (is("books") || is("librairie")) return q < P_BOOKS ? Trade::Books : Trade::None;
  if (k == "gifts") return q < P_CARDS ? Trade::Cards : Trade::None;
  if (is("tabac")) return q < P_PAPERS ? Trade::Cards : Trade::None;
  if (k == "thrift") return q < P_THRIFT ? Trade::Clothes : Trade::None;
  if (k == "clothes") return q < P_RAIL ? Trade::Clothes : Trade::None;
  if (is("boulangerie") || is("bakery")) return q < P_BREAD ? Trade::Bread : Trade::None;
  if (is("wine") || is("caviste")) return q < P_WINE ? Trade::Wine : Trade::None;
  return Trade::None;
}

// ---- by the door: the folding board of who serves food, and what a late shop keeps outside. SF: ice, a drinks machine, propane, firewood, water; Paris: a drinks fridge, crates, a gas cage
TUNE(double, P_SECOND, 0.5); TUNE(double, BOARD_ACROSS, 0.70); TUNE(double, BOARD_FLAT, 0.47);
enum class Town { Both, Paris, SanFrancisco };
inline Town townOf(int k) { return k >= ICE_CHEST && k <= WATER ? Town::SanFrancisco : k >= FRIDGE && k <= DRINK_CRATES ? Town::Paris : Town::Both; }
struct Bulk { double half, deep; };
inline Bulk bulkOf(int k) { switch (k) { case ICE_CHEST: return {.51, .65}; case DRINKS: return {.47, .77}; case PROPANE: return {.57, .50}; case FIREWOOD: return {.43, .41}; case WATER: return {.43, .37}; case FRIDGE: return {.33, .64}; case GAS_CAGE: return {.52, .46}; default: return {.36, .36}; } }
inline bool hasBoard(const shop_wish::Span& s) { for (const char* t : {"restaurant", "bistrot", "diner", "asian", "pizza", "cafe", "cafe-zinc", "taqueria", "salon-the", "caviste", "coffee", "coffee-shop", "bakery", "boulangerie", "patisserie", "bar", "wine"}) if (s.trade == t) return true; return false; }
/** a thing by its name in the profile (shops.outside.small, big); -1 unknown */
inline int goodsNamed(const std::string& n) {
  static const std::unordered_map<std::string, int> all{{"iceChest", ICE_CHEST}, {"drinks", DRINKS}, {"water", WATER}, {"firewood", FIREWOOD}, {"propane", PROPANE},
                                                        {"fridge", FRIDGE}, {"drinkCrates", DRINK_CRATES}, {"gasCage", GAS_CAGE}};
  const auto it = all.find(n); return it == all.end() ? -1 : it->second;
}
inline std::vector<int> doorsideOf(const shop_wish::Span& s, const Profile& place, Rnd& r) {
  const bool small = s.trade == "corner" || s.trade == "liquor" || (s.trade == "epicerie" && s.kind.empty()) || s.kind == "grocer", big = s.kind == "supermarket"; if ((!small && !big) || r() > place.shops.outside.doorside) return {};
  std::vector<int> v; for (const std::string& n : big ? place.shops.outside.big : place.shops.outside.small) if (const int k = goodsNamed(n); k >= 0) v.push_back(k);
  for (size_t i = v.size(); i-- > 1;) std::swap(v[i], v[(size_t)(r() * (double)(i + 1))]); return v;
}

struct Ware { int kind; Tint a, b; bool green; };
/** what lies in the crates: the skin and its blush or stalk end, as seen (sRGB) */
inline const std::vector<Ware>& wares() {
  static const std::vector<Ware> v{
    {CRATE_ROUND, {.72, .08, .07}, {.86, .55, .16}, false}, {CRATE_ROUND, {.55, .70, .16}, {.76, .80, .34}, true}, {CRATE_ROUND, {.90, .43, .04}, {.94, .55, .10}, false}, {CRATE_ROUND, {.92, .74, .08}, {.95, .84, .30}, false}, {CRATE_ROUND, {.80, .10, .05}, {.86, .24, .08}, false},
    {CRATE_ROUND, {.88, .50, .24}, {.80, .20, .14}, false}, {CRATE_ROUND, {.24, .08, .22}, {.38, .16, .34}, false}, {CRATE_ROUND, {.34, .56, .12}, {.55, .70, .22}, true}, {CRATE_ROUND, {.62, .47, .27}, {.50, .36, .20}, false}, {CRATE_ROUND, {.76, .50, .22}, {.84, .66, .38}, false}, {CRATE_ROUND, {.16, .20, .08}, {.26, .30, .12}, true},
    {CRATE_BIG, {.94, .62, .14}, {.93, .48, .18}, false}, {CRATE_BIG, {.76, .68, .40}, {.56, .60, .30}, false}, {CRATE_BIG, {.80, .30, .10}, {.46, .56, .16}, true}, {CRATE_BIG, {.42, .10, .28}, {.60, .30, .48}, false}, {CRATE_BIG, {.60, .74, .38}, {.80, .86, .60}, true},
    {CRATE_SMALL, {.78, .05, .06}, {.88, .30, .12}, false}, {CRATE_SMALL, {.34, .02, .06}, {.52, .05, .10}, false}, {CRATE_SMALL, {.13, .14, .30}, {.30, .30, .46}, false}, {CRATE_SMALL, {.62, .70, .26}, {.76, .78, .44}, true}, {CRATE_SMALL, {.84, .14, .05}, {.90, .40, .08}, false},
    {CRATE_LONG, {.16, .36, .09}, {.48, .60, .26}, true}, {CRATE_LONG, {.10, .26, .08}, {.26, .42, .16}, true}, {CRATE_LONG, {.90, .42, .06}, {.80, .52, .20}, false}, {CRATE_LONG, {.76, .72, .56}, {.40, .56, .22}, true},
    {CRATE_FAT, {.16, .05, .17}, {.22, .40, .12}, false}, {CRATE_FAT, {.80, .10, .05}, {.24, .42, .10}, false}, {CRATE_FAT, {.93, .70, .06}, {.26, .44, .12}, false}, {CRATE_BANANA, {.90, .74, .10}, {.52, .58, .16}, false}, {CRATE_BANANA, {.86, .76, .14}, {.36, .26, .08}, false},
    {CRATE_LEAF, {.60, .74, .30}, {.32, .54, .14}, true}, {CRATE_LEAF, {.66, .76, .40}, {.42, .16, .18}, true}, {CRATE_LEAF, {.86, .90, .80}, {.16, .42, .14}, true}, {CRATE_LEAF, {.46, .62, .34}, {.20, .38, .20}, true}};
  return v;
}

struct Way { double ax, az, bx, bz, half; };          // a line people ride or walk along whose edge is no kerb
/** the streets round a tile as the goods see them. Most Paris pavements are mapped twice: as the street's own width and as a foot way of its own along it; the second is no street but the pavement
    itself, and goods may stand on it. */
struct Streets {
  StreetIndex roads, lanes; std::vector<Way> ways; int pavements = 0;
  template <class Edges> explicit Streets(const Edges& edges) {
    std::vector<typename Edges::value_type> r; for (const auto& e : edges) if (!e.foot && !e.tunnel && !e.bridge) r.push_back(e); roads = streetIndex(r); r.clear();
    for (const auto& e : edges) if (e.foot && !e.tunnel && !e.bridge && e.width >= LANE_WIDE) { r.push_back(e); r.back().foot = false; } lanes = streetIndex(r);   // foot streets have pavements mapped beside them too
    for (const auto& e : edges) { if (e.tunnel || e.bridge || !e.foot || e.crossing) continue; const std::vector<XZ> p = unpackPoints(e.points);
      for (size_t i = 1; i < p.size(); i++) { const double l = std::hypot(p[i].x - p[i - 1].x, p[i].z - p[i - 1].z); if (l < .05) continue; if (beside((p[i - 1].x + p[i].x) / 2, (p[i - 1].z + p[i].z) / 2, (p[i].x - p[i - 1].x) / l, (p[i].z - p[i - 1].z) / l, e.width / 2)) { pavements++; continue; } ways.push_back({p[i - 1].x, p[i - 1].z, p[i].x, p[i].z, e.width / 2}); } } }
  template <class F> static void near(const StreetIndex& roads, double x, double z, const F& f) { const double gx = std::floor(x / FRONTAGE_CELL), gz = std::floor(z / FRONTAGE_CELL); for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto* v = roads.get(frontageKey(gx + dx, gz + dz))) for (const StreetSeg& g : *v) { const double sx = g.bx - g.ax, sz = g.bz - g.az, l2 = std::max(1e-6, sx * sx + sz * sz), t = std::clamp(((x - g.ax) * sx + (z - g.az) * sz) / l2, 0., 1.); f(g, g.ax + sx * t - x, g.az + sz * t - z, sx / std::sqrt(l2), sz / std::sqrt(l2)); } }
  /** does a line at (x, z) along (ux, uz) run beside a carriageway: a pavement */
  bool beside(double x, double z, double ux, double uz, double half) const { bool yes = false; const auto f = [&](double more) { return [&yes, more, ux, uz, half](const StreetSeg& g, double qx, double qz, double sx, double sz) { yes = yes || (g.half >= half + more && std::hypot(qx, qz) < g.half + BESIDE && std::fabs(ux * sx + uz * sz) > .88); }; }; near(roads, x, z, f(-99)); near(lanes, x, z, f(.8)); return yes; }
  /** from the wall out to the kerb of the carriageway before it; below 0: none */
  double kerb(double x, double z, double nx, double nz) const { double best = 1e9; near(roads, x, z, [&](const StreetSeg& g, double qx, double qz, double, double) { const double d = std::hypot(qx, qz); if (d < g.half + SEES && qx * nx + qz * nz > .7 * d) best = std::min(best, std::max(0., d - g.half)); }); return best < 1e8 ? best : -1; }
  /** from the wall out to the nearest lane, a carriageway's edge or `ridden` from the middle of a foot way that is no pavement; below 0: the wall stands in it (lane_before.hpp) */
  double lane(double x, double z, double nx, double nz, double ridden) const { double best = 1e9; const auto see = [&](double qx, double qz, double half) { const double d = std::hypot(qx, qz); if (d < half || qx * nx + qz * nz > .2 * d) best = std::min(best, d - half); };
    near(roads, x, z, [&](const StreetSeg& g, double qx, double qz, double, double) { see(qx, qz, g.half); });
    for (const Way& w : ways) { if (std::min(w.ax, w.bx) > x + 6 || std::max(w.ax, w.bx) < x - 6 || std::min(w.az, w.bz) > z + 6 || std::max(w.az, w.bz) < z - 6) continue; const double sx = w.bx - w.ax, sz = w.bz - w.az, t = std::clamp(((x - w.ax) * sx + (z - w.az) * sz) / std::max(1e-6, sx * sx + sz * sz), 0., 1.); see(w.ax + sx * t - x, w.az + sz * t - z, std::min(w.half, ridden)); }
    return best; }
  /** how far from the wall at (x, z) goods may reach, at most `want`: 0 none */
  double room(double x, double z, double nx, double nz, double want) const {
    double got = want; const double k = kerb(x, z, nx, nz); bool street = k >= 0; if (street) got = std::min(got, k - std::clamp(k - NARROW_DEEP, (double)WALK_LEAST, (double)WALK_FREE));
    for (const Way& w : ways) { const double sx = w.bx - w.ax, sz = w.bz - w.az, l2 = std::max(1e-6, sx * sx + sz * sz), t = std::clamp(((x - w.ax) * sx + (z - w.az) * sz) / l2, 0., 1.), qx = w.ax + sx * t - x, qz = w.az + sz * t - z, d = std::hypot(qx, qz); if (d > 14) continue; street = true; if ((qx * nx + qz * nz) < -.2) continue; got = std::min(got, d - (double)LANE_FREE); }
    return street ? std::max(0., got) : 0; }
  /** (for the tests) every line within 14 m of a wall: how far, half its width */
  std::string why(double x, double z, double nx, double nz) const { char b[80]; std::snprintf(b, sizeof b, "kerb %.1f |", kerb(x, z, nx, nz)); std::string o = b; for (const Way& w : ways) { const double sx = w.bx - w.ax, sz = w.bz - w.az, l2 = std::max(1e-6, sx * sx + sz * sz), t = std::clamp(((x - w.ax) * sx + (z - w.az) * sz) / l2, 0., 1.), qx = w.ax + sx * t - x, qz = w.az + sz * t - z, d = std::hypot(qx, qz); if (d > 14) continue; std::snprintf(b, sizeof b, " %.1f%s/%.1f", d, qx * nx + qz * nz < -.2 ? "behind" : "", w.half); o += b; } return o; }
};

struct Site { double x, z, ux, uz, nx, nz; };         // the wall's beginning, along it (left to right as t runs), out of it

/** the goods of one shop. taken: is there something at (x, z) within r already */
inline void before(const shop_wish::Span& s, const Site& w, const Streets& st, const Profile& town, const std::function<double(double, double)>& ground, const std::function<bool(double, double, double)>& taken, Laid& out) {
  const bool market = town.shops.outside.market, euro = town.locale.currency == "€";
  Rnd r{s.seed * 2654435761u ^ 0x5bd1e995u ^ (uint32_t)(int32_t)std::lround(w.x * 3 + w.z * 5 + s.t0 * 11)}; r(); bool strong = true; const Trade tr = tradeOf(s, r, strong); const bool folds = !s.shut && hasBoard(s); Rnd e{s.seed * 2246822519u ^ 0x9e3779b9u}; e(); const std::vector<int> side = s.shut ? std::vector<int>{} : doorsideOf(s, town, e); if (tr == Trade::None && !folds && side.empty()) return; if (tr != Trade::None) out.wanted++;
  const double a = s.g1 > s.g0 ? s.g0 - .1 : s.t0 + .35, b = s.g1 > s.g0 ? s.g1 + .1 : s.t1 - .35, off = std::max(0., s.out) + OFF_WALL, yaw = std::atan2(w.nx, w.nz);
  std::vector<std::array<double, 2>> free; if (s.d1 > s.d0) { free.push_back({a, s.d0 - DOOR_FREE}); free.push_back({s.d1 + DOOR_FREE, b}); } else free.push_back({a, b});
  // (a piece's own x runs along (cos yaw, -sin yaw): the wall's way or against it)
  const double cs = std::cos(yaw), sn = std::sin(yaw); const auto at = [&](double t, double o) { return std::array<double, 2>{w.x + w.ux * t + w.nx * o, w.z + w.uz * t + w.nz * o}; };
  struct Place { double x, y, z, room; bool ok; };
  const auto place = [&](double t, double half, double want) { Place p{}; p.ok = false; double room = want, lo = 1e9, hi = -1e9, rise0 = 0, rise1 = 0; for (int k = -1; k <= 1; k++) { const auto q = at(t + k * half, 0); room = std::min(room, st.room(q[0], q[1], w.nx, w.nz, want + off) - off); const auto g = at(t + k * half, off + .3); const double h = ground(g[0], g[1]); lo = std::min(lo, h); hi = std::max(hi, h); (k < 0 ? rise0 : rise1) = h; }
    p.room = room; const auto q = at(t, off); p.x = q[0]; p.z = q[1]; p.y = (lo + hi) / 2 - (hi - lo) * .25; p.ok = room > .3 && std::fabs(rise1 - rise0) < MOST_LEAN * std::max(.5, 2 * half) && !(taken && taken(p.x + w.nx * .3, p.z + w.nz * .3, half + .12)); return p; };
  const auto put = [&](const Place& p, int kind, double x, double y, double z, double turn = 0, Tint c = {1, 1, 1}, Tint d = {1, 1, 1}, double tall = 1, double wide = 1) { Mark m; m.kind = kind; m.x = p.x + x * cs + z * sn; m.y = p.y + y; m.z = p.z - x * sn + z * cs; m.yaw = yaw + turn; m.a = c; m.b = d; m.tall = tall; m.wide = wide; out.marks.push_back(m); };
  const auto post = [&](const Place& p, double reach, double rad) { out.posts.push_back({p.x + w.nx * reach / 2, p.z + w.nz * reach / 2, rad}); };
  const auto row = [&](double pitch, double want, double least, int most, const std::function<void(const Place&, int)>& f) { int n = 0; for (const auto& g : free) { const double len = g[1] - g[0]; const int k = std::min(most - n, (int)std::floor((len + .06) / pitch)); if (k < 1) continue; const double lead = r() < .5 ? 0 : (len - k * pitch) * (r() < .5 ? 1 : .5); for (int i = 0; i < k; i++) { const Place p = place(g[0] + lead + pitch * (i + .5), pitch / 2 - .04, want); if (!p.ok || p.room < least) { if (p.room < least) { out.narrow++; out.tight.push_back(p.room); } continue; } f(p, i); n++; } } return n; };

  const auto cut = [&](double c0, double c1) { std::vector<std::array<double, 2>> q; for (const auto& g : free) { if (c1 <= g[0] || c0 >= g[1]) { q.push_back(g); continue; } if (c0 - g[0] > .3) q.push_back({g[0], c0}); if (g[1] - c1 > .3) q.push_back({c1, g[1]}); } free = q; };
  static const bool plain = [] { const char* v = std::getenv("GP_NODOORSIDE"); return v && *v && *v != '0'; }();
  if (folds && !plain && e() < town.shops.outside.boards) {   // beside the door, across the way where there is room for it, else along the wall
    const bool door = s.d1 > s.d0, left = !door || s.d0 - a > b - s.d1; for (int side_ = 0; side_ < 2; side_++) { const bool l = side_ ? !left : left; const double hw = .36, t = !door ? a + hw : l ? s.d0 - DOOR_FREE - hw : s.d1 + DOOR_FREE + hw; if (t - hw < s.t0 + .05 || t + hw > s.t1 - .05) continue;
      const Place p = place(t, hw, BOARD_ACROSS); const bool across = p.room >= BOARD_ACROSS - 1e-6; if (!p.ok || p.room < BOARD_FLAT) continue; const int cell = (int)(e() * 15.99); const double turn = across ? (e() < .5 ? 1 : -1) * (.75 + .5 * e()) : (e() - .5) * .12; static const Tint PAINT[4] = {{.12, .12, .12}, {.55, .12, .09}, {.12, .30, .24}, {.80, .77, .68}};
      put(p, e() < .6 ? BOARD : BOARD_PAINTED, 0, 0, across ? .36 : .235, turn, PAINT[(int)(e() * 3.99)], {(cell % 4) / 3., (cell / 4) / 3., 0}); post(p, across ? .72 : .46, .4); out.boards++; cut(t - hw - .1, t + hw + .1); break; } }
  if (!plain) { int n = 0; const int most = e() < P_SECOND ? 2 : 1; for (int k : side) { if (n >= most) break; const Bulk u = bulkOf(k); if (!out.marks.empty() && out.marks.back().kind == k) continue; for (size_t i = free.size(); i-- > 0;) { const auto g = free[i]; if (g[1] - g[0] < 2 * u.half + .04) continue; const bool end = s.d1 > s.d0 ? g[0] >= s.d1 : false; const double t = end ? g[1] - u.half - .02 : g[0] + u.half + .02;   // (at the end away from the door)
        const Place p = place(t, u.half, u.deep); if (!p.ok || p.room < u.deep - 1e-6) continue; put(p, k, 0, 0, 0); post(p, u.deep, std::max(u.half, u.deep / 2)); out.doorside++; n++; cut(t - u.half - .06, t + u.half + .06); break; } } }
  if (tr == Trade::None) return;

  switch (tr) {
    case Trade::Fruit: {
      static const Tint SFB[4] = {{.10, .34, .18}, {.10, .34, .18}, {.58, .10, .08}, {.13, .27, .42}}; const Tint paint = market ? Tint{.16, .27, .20} : SFB[(int)(r() * 3.99)]; const bool woods = market ? r() < .8 : r() < .15, slate = market ? r() < .75 : r() < .1, both = strong || r() < .5; const auto& W = wares(); std::vector<int> pile; bool green = r() < .5;
      const auto next = [&]() -> const Ware& { if (pile.empty()) { for (int i = 0; i < (int)W.size(); i++) pile.push_back(i); for (size_t i = pile.size() - 1; i > 0; i--) std::swap(pile[i], pile[(size_t)(r() * (i + 1))]); } green = !green && r() < .75; for (size_t i = pile.size(); i-- > 0;) if (W[(size_t)pile[i]].green == green) { const int q = pile[i]; pile.erase(pile.begin() + (long)i); return W[(size_t)q]; } const int q = pile.back(); pile.pop_back(); return W[(size_t)q]; };
      const Tint yellow{.95, .84, .22}, white{.94, .93, .88}, card = r() < .5 ? yellow : white;
      const int n = row(PITCH, both ? DEEP : SHELF_DEEP, SHELF_DEEP - .03, strong ? MOST_STANDS : 3, [&](const Place& p, int) { const bool two = both && p.room >= DEEP; put(p, two ? (woods ? STAND_WOOD : STAND) : woods ? SHELF_WOOD : SHELF, 0, 0, 0, 0, paint); post(p, two ? DEEP : SHELF_DEEP, two ? .62 : .5);
        for (int rw = 0; rw < (two ? 2 : 1); rw++) for (double q : {-1., 1.}) { const double y = rw ? LOW_Y : HIGH_Y, z = rw ? LOW_Z : HIGH_Z; const Ware& g = next(); put(p, g.kind, q * PITCH / 4, y, z, 0, g.a, g.b, .94 + .12 * r()); if (r() < .9) put(p, slate ? SLATE : CARD, q * PITCH / 4 + (r() - .5) * .26, y + .045, z - CR_Z * .72, (r() - .5) * .3, card, {r(), r(), euro ? 1. : 0.}); } });
      if (n > 0) out.fruit++;
      break; }
    case Trade::Flowers: {
      static const Tint PET[11] = {{.84, .10, .16}, {.93, .60, .66}, {.95, .93, .88}, {.94, .76, .12}, {.92, .44, .10}, {.62, .30, .62}, {.88, .28, .48}, {.96, .82, .70}, {.40, .34, .70}, {.72, .06, .12}, {.95, .88, .50}}; static const Tint ZINC{.56, .58, .59}, BLACK{.07, .07, .08}; const Tint can = r() < .55 ? ZINC : BLACK;
      const auto pail = [&](const Place& p, double x, double y, double z) { const double q = r(); const int k = q < .46 ? PAIL_ROUND : q < .72 ? PAIL_TULIP : q < .86 ? PAIL_SPRAY : PAIL_SUN; Tint c = k == PAIL_SUN ? (r() < .7 ? Tint{.95, .70, .06} : Tint{.92, .90, .84}) : k == PAIL_SPRAY ? (r() < .5 ? Tint{.93, .92, .86} : Tint{.62, .50, .74}) : PET[(int)(r() * 10.99)]; put(p, k, x, y, z, r() * 6.283, c, can, .9 + .25 * r(), .95 + .1 * r()); };
      const int n = row(PITCH, .82, .34, 6, [&](const Place& p, int i) { const bool deep = p.room >= .8; post(p, deep ? .8 : .35, .5);
        if (deep && (i % 3 != 2 || r() < .3)) { put(p, STEPS, 0, 0, 0); for (int t = 0; t < 3; t++) for (int k = 0; k < 4; k++) if (r() < .94) pail(p, (k - 1.5) * .245 + (r() - .5) * .03, .16 + .24 * (2 - t), .15 + t * .26); }
        else if (greens::lib().ok) { const int g[4] = {greens::BUSH_POT, greens::PALM_POT, greens::SUCCULENT_POT, greens::BUSH_POT}; for (int k = 0; k < 2; k++) put(p, fine::GREEN + g[(int)(r() * 3.99)], (k - .5) * .5, 0, .2, r() * 6.283, {1, 1, 1}, {1, 1, 1}, .8 + .5 * r(), .8 + .2 * r()); if (deep) for (int k = 0; k < 4; k++) pail(p, (k - 1.5) * .25, 0, .6); }
        else for (int k = 0; k < 4; k++) pail(p, (k - 1.5) * .25, 0, .17); });
      if (n) out.flowers++; break; }
    case Trade::Books: { const int n = row(1.02, .50, .42, 3, [&](const Place& p, int) { put(p, BOOKS, 0, 0, 0, r() < .5 ? 0 : (r() - .5) * .04); post(p, .5, .52); }); if (n) out.books++; break; }
    case Trade::Cards: { const int n = row(.62, .56, .52, 2, [&](const Place& p, int) { put(p, SPINNER, 0, 0, 0, 0); post(p, .56, .3); }); if (n) out.cards++; break; }
    case Trade::Clothes: { const int n = row(1.36, .58, .55, 1, [&](const Place& p, int) { put(p, RAIL, 0, 0, 0, (r() - .5) * .06, {r(), r(), r()}); post(p, .58, .66); }); if (n) out.clothes++; break; }
    case Trade::Bread: { const int n = row(market ? .56 : PITCH, .46, .44, 1, [&](const Place& p, int) { if (market) put(p, BAGUETTES, 0, 0, 0); else { put(p, SHELF_WOOD, 0, 0, 0); for (double q : {-1., 1.}) put(p, CRATE_LOAF, q * PITCH / 4, HIGH_Y, HIGH_Z); } post(p, .46, market ? .3 : .5); }); if (n) out.bread++; break; }
    case Trade::Wine: { const int n = row(.56, .40, .38, 2, [&](const Place& p, int) { put(p, CRATE_WINE, 0, 0, 0, (r() - .5) * .1, {.42, .05, .10}, {.7, .55, .2}); post(p, .4, .3); }); if (n) out.wine++; break; }
    default: break;
  }
}
}  // namespace goods
}  // namespace geo
