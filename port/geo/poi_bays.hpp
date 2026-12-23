// poi_bays.hpp — what the shop bays show that no real place (pois.hpp) claimed: signs.hpp hangs the real names first, then asks fill() for the rest of each
// building. A bay left over is (in this order) an empty shop filed as vacant, the next window of the shop beside it, a plain closed front (a roller shutter,
// now and then "à louer"), or a shop with its trade over the door and no made-up brand. Only with a city file (assets/poi/<city>.bin, tools/poi/build.py);
// without one, or with GP_NOPOI=1, the signs are as before. Pure logic and one mesh; no state: the same bays give the same answer.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include "mesh_builder.hpp"
#include "pois.hpp"
#include "tune.hpp"

namespace geo {
namespace poi_bays {

TUNE(double, JOIN_GAP, 1.3);        // m between two bays of one shop
TUNE(double, SHOP_W, 8.5);          // m: a named shop grows over free bays beside it up to this
TUNE(double, JOIN, 0.75);           // ... this often
TUNE(double, PLAIN_W, 6.5);         // m: a nameless shop takes bays up to this
TUNE(double, CLOSED_PARIS, 0.10);   // share of the nameless fronts that are shut for good (the survey's published file leaves empty shops out: an estimate)
TUNE(double, CLOSED_SF, 0.12);      // (of the commercial spaces filed for 2024 5 % say vacant, before those that did not file: an estimate)
TUNE(double, CLOSED_EMPTY, 0.6);     // share of the fronts the survey found nobody at and that stayed shops all the same (shop_wish.hpp VACANT_*) that are shut
TUNE(double, SIGNED_PARIS, 0.3);    // share of the open ones with their trade over the door: few, for the Paris survey walked every street and found no shop there
TUNE(double, SIGNED_SF, 0.5);
TUNE(double, LET, 0.35);            // share of the shut ones with a letting board
TUNE(double, SLAT, 0.1); TUNE(double, SLAT_DEEP, 0.018); TUNE(double, SHUT_OUT, 0.09); TUNE(double, SHUT_TOP, 1.08);  // the shutter: slat pitch, depth, distance off the wall, end below the storey's top

/** how sure a place is, for who gets a bay first: OSM; the walked survey and the chains' lists; several sources; the registers' plain trades; one source */
inline int rankOf(int source) { return source == 0 ? 0 : source == 5 || source == 1 ? 1 : source == 2 || source == 6 ? 2 : source == 8 ? 3 : 4; }
inline bool isClosed(const pois::Poi& p) { return p.trade == "closed"; }
inline bool isNamed(const pois::Poi& p) { return p.source != 8 && !isClosed(p); }

struct Bay { int wall = 0; double t0 = 0, t1 = 0, x = 0, z = 0, nx = 0, nz = 0; int shop = -1;
  bool decided = false; int span = -1; const pois::Poi* who = nullptr; };  // decided: the building was built by the places (poi_fronts.hpp), span/who: which of its wall's shops, and whose (none: an empty one). shop: which claimed place has it, -1 none
struct Fill {
  enum What { Joined, Trade, Closed, Unsigned } what = Trade;
  size_t bay0 = 0, bay1 = 0;  // of the sorted list, inclusive
  int shop = -1;              // Joined: whose
  std::string trade, label;   // Trade: label empty = no sign; Closed: the letting board, or empty
};

struct Kind { const char* trade; double share; std::vector<const char*> labels; };
/** the trades of the fronts nobody knows. No chemist, tobacconist, bank, hotel or post office: the lists have every one, so one more would be false */
inline const std::vector<Kind>& kinds(bool paris) {
  static const std::vector<Kind> fr{
    {"boutique", 32, {"Coiffure", "Retouches", "Pressing", "Cordonnerie", "Onglerie", "Institut de beauté", "Laverie", "Encadrement", "Décoration", "Téléphonie", "Luminaires"}},
    {"mode", 14, {"Prêt-à-porter", "Chaussures", "Maroquinerie", "Bijoux", "Friperie"}}, {"restaurant", 17, {"Restaurant", "Restauration rapide", "Crêperie", "Sandwicherie"}},
    {"epicerie", 9, {"Alimentation générale", "Primeurs", "Épicerie fine"}}, {"galerie", 6, {"Galerie d'art", "Antiquités"}}, {"asian", 5, {"Traiteur asiatique", "Restaurant asiatique"}},
    {"cafe", 6, {"Café", "Café Bar"}}, {"office", 7, {"Agence", "Assurances", "Voyages"}}, {"librairie", 2, {"Librairie", "Papeterie"}}, {"caviste", 2, {"Vins et spiritueux"}}};
  static const std::vector<Kind> us{
    {"boutique", 34, {"Hair Salon", "Nails", "Barber Shop", "Alterations", "Shoe Repair", "Gifts", "Hardware", "Flowers", "Frames"}}, {"diner", 20, {"Restaurant", "Sandwiches", "Burgers"}},
    {"corner", 12, {"Market", "Groceries", "Produce"}}, {"laundromat", 8, {"Cleaners", "Laundry", "Coin Laundry"}}, {"coffee", 7, {"Coffee", "Cafe"}}, {"bar", 5, {"Cocktails"}},
    {"office", 6, {"Insurance", "Tax Service", "Realty"}}, {"liquor", 4, {"Liquors", "Wine & Spirits"}}, {"gallery", 2, {"Gallery"}}, {"books", 2, {"Books"}}};
  return paris ? fr : us;
}
/** 0..1 for a place on the ground (to 10 cm) and a use: the same whatever tile asks */
inline double chance(double x, double z, uint32_t use) {
  uint32_t h = (uint32_t)(int32_t)std::lround(x * 10) * 73856093u ^ (uint32_t)(int32_t)std::lround(z * 10) * 19349663u ^ use * 83492791u;
  h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
  return (double)(h & 0xffffff) / 16777216.0;
}

/** one building's bays: `bays` is sorted by wall and place along it; shut: the vacancy filings that front this building */
inline std::vector<Fill> fill(std::vector<Bay>& bays, bool paris, const std::vector<const pois::Poi*>& shut, double reach) {
  std::sort(bays.begin(), bays.end(), [](const Bay& a, const Bay& b) { return a.wall != b.wall ? a.wall < b.wall : a.t0 < b.t0; });
  std::vector<Fill> out;
  std::vector<char> used(bays.size(), 0);
  for (size_t i = 0; i < bays.size(); i++) used[i] = bays[i].shop >= 0;
  const auto letting = [&](const Bay& b) { return std::string(chance(b.x, b.z, 5) < LET ? (paris ? "À louer" : "For Lease") : ""); };
  for (const pois::Poi* p : shut) {
    int at = -1; double best = reach;
    for (size_t i = 0; i < bays.size(); i++) if (!used[i] && !(bays[i].who && bays[i].who != p)) {
      if (p->facing != 255 && bays[i].nx * std::cos(p->facing / 255.0 * 6.283185307179586) + bays[i].nz * std::sin(p->facing / 255.0 * 6.283185307179586) < 0.3) continue;
      const double d = std::hypot(p->x - bays[i].x, p->z - bays[i].z); if (d < best) { best = d; at = (int)i; }
    }
    if (at < 0) continue;
    used[(size_t)at] = 1; Fill f; f.what = Fill::Closed; f.bay0 = f.bay1 = (size_t)at; f.label = letting(bays[(size_t)at]); out.push_back(f);
  }
  const auto next = [&](size_t a, size_t b) { return bays[a].wall == bays[b].wall && bays[b].t0 - bays[a].t1 < JOIN_GAP; };  // a before b
  // built by the places: every window of the shop is the shop's, whatever the board hangs over; one with no room for its board has none, and no made-up trade
  for (size_t i = 0; i < bays.size(); i++) if (bays[i].who && !used[i]) {
    size_t a = i, b = i; int shop = -1;
    const auto same = [&](size_t j) { return bays[j].wall == bays[i].wall && bays[j].span == bays[i].span; };
    while (a > 0 && same(a - 1)) a--; while (b + 1 < bays.size() && same(b + 1)) b++;
    for (size_t j = a; j <= b; j++) if (bays[j].shop >= 0) shop = bays[j].shop;
    for (size_t j = a; j <= b; j++) if (!used[j]) {
      used[j] = 1; Fill f; f.bay0 = f.bay1 = j; f.shop = shop; f.trade = bays[i].who->trade;
      f.what = isClosed(*bays[i].who) ? Fill::Closed : shop >= 0 ? Fill::Joined : Fill::Unsigned;
      if (f.what == Fill::Closed && j == a) f.label = letting(bays[j]);
      out.push_back(f);
    }
  }
  // the shops grow, one bay at a time each, right then left
  std::vector<double> width(bays.size(), 0);
  std::vector<std::array<size_t, 2>> span;  // of each named bay
  for (size_t i = 0; i < bays.size(); i++) if (bays[i].shop >= 0) span.push_back({i, i});
  for (bool grew = true; grew;) {
    grew = false;
    for (auto& s : span) for (int side : {1, -1}) {
      if (side < 0 && s[0] == 0) continue;
      const size_t from = side > 0 ? s[1] : s[0], to = side > 0 ? from + 1 : from - 1;
      if (to >= bays.size() || used[to] || bays[to].decided || !(side > 0 ? next(from, to) : next(to, from))) continue;
      const double w = std::max(bays[to].t1, bays[s[1]].t1) - std::min(bays[to].t0, bays[s[0]].t0);
      if (w > SHOP_W || chance(bays[to].x, bays[to].z, 1) >= JOIN) continue;
      used[to] = 1; (side > 0 ? s[1] : s[0]) = to; grew = true;
      Fill f; f.what = Fill::Joined; f.bay0 = f.bay1 = to; f.shop = bays[from].shop >= 0 ? bays[from].shop : -1;
      for (size_t i = s[0]; i <= s[1]; i++) if (bays[i].shop >= 0) f.shop = bays[i].shop;
      out.push_back(f);
    }
  }
  std::string last;
  for (size_t i = 0; i < bays.size(); i++) {
    if (used[i]) continue;
    size_t j = i; used[i] = 1;
    while (j + 1 < bays.size() && !used[j + 1] && bays[j + 1].span == bays[i].span && next(j, j + 1) && bays[j + 1].t1 - bays[i].t0 <= PLAIN_W) used[++j] = 1;
    const Bay& b = bays[i];
    Fill f; f.bay0 = i; f.bay1 = j;
    if (chance(b.x, b.z, 2) < (b.span >= 0 ? (double)CLOSED_EMPTY : paris ? (double)CLOSED_PARIS : (double)CLOSED_SF)) { f.what = Fill::Closed; f.label = letting(b); out.push_back(f); continue; }
    const auto& ks = kinds(paris); double sum = 0; for (const Kind& k : ks) sum += k.share;
    for (int tries = 0; tries < 4; tries++) {  // (not the trade of the last one again)
      double at = chance(b.x, b.z, 10 + (uint32_t)tries) * sum; size_t k = 0;
      while (k + 1 < ks.size() && (at -= ks[k].share) >= 0) k++;
      const auto& l = ks[k].labels; f.trade = ks[k].trade; f.label = l[(size_t)(chance(b.x, b.z, 20 + (uint32_t)tries) * (double)l.size()) % l.size()];
      if (f.label != last) break;
    }
    last = f.label;
    if (chance(b.x, b.z, 3) >= (paris ? (double)SIGNED_PARIS : (double)SIGNED_SF)) f.label.clear();
    out.push_back(f);
  }
  return out;
}

/** a roller shutter from a to b along a wall (ground frame, outward normal n), y0..y1: slats, each two faces, so the light makes the ribs. uv: a spot with no letters.
 *  The signs' shader lets three boards in four glow after dark by a number it makes of the tint (signs-port.gdshaderinc); a shutter's tint is one that does not. */
inline void shutter(MeshBuilder& out, double ax, double az, double bx, double bz, double nx, double nz, double y0, double y1, const V2& uv, double pick) {
  static const std::array<V3, 5> paint{V3{0.42, 0.43, 0.44}, V3{0.55, 0.55, 0.53}, V3{0.30, 0.32, 0.34}, V3{0.24, 0.30, 0.27}, V3{0.50, 0.46, 0.40}};
  V3 c = paint[(size_t)(pick * 5) % 5];
  for (int i = 0; i < 60; i++) { const double k = c[0] * 17.3 + c[1] * 31.7 + c[2] * 57.1, f = k - std::floor(k); if (f > 0.05 && f < 0.2) break; c[2] += 0.0015; }
  if (y1 - y0 < 0.5) return;
  const int n = std::max(4, (int)std::lround((y1 - y0) / SLAT)); const double h = (y1 - y0) / n;
  const auto P = [&](double x, double z, double out_, double y) { return V3{x + nx * out_, y, z + nz * out_}; };
  for (int i = 0; i < n; i++) {
    const double a = y0 + i * h, m = a + h * 0.62, t = a + h, d0 = SHUT_OUT, d1 = SHUT_OUT + SLAT_DEEP;
    out.quad({P(ax, az, d0, a), P(bx, bz, d0, a), P(bx, bz, d1, m), P(ax, az, d1, m)}, V3{nx, 0, nz}, {uv, uv, uv, uv}, c, 0.9);
    out.quad({P(ax, az, d1, m), P(bx, bz, d1, m), P(bx, bz, d0, t), P(ax, az, d0, t)}, V3{nx, 0, nz}, {uv, uv, uv, uv}, c, 0.9);
  }
}

}  // namespace poi_bays
}  // namespace geo
