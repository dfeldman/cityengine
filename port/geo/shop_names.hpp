// shop_names.hpp — a name for the shop front nobody knows, dealt out so that no two within 500 m are alike and the order the tiles load in does
// not matter. The words come from words::Words (geo/words/shop_names.hpp): this file knows no language and no city.
#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "pois.hpp"
#include "words/words.hpp"

namespace geo {
namespace shop_names {
using words::List;
using words::Pool;
using words::Quarter;
using words::ShopNames;
using words::Trade;
using words::Words;
constexpr double APART = 500, CELL = 14, WIT_CELL = 20, ZH_CELL = 20; constexpr int K = 37, WIT_K = 26, ZH_K = 26;   // (K - 1) * CELL > APART, for each
struct Name { std::string text, han; };                  // han: the same in the quarter's own script

/** the patterns of the word the sign would have shown; none where the language has no patterns */
inline const Trade* tradeOf(const ShopNames& N, const std::string& trade, const std::string& label) {
  const auto key = N.tradeKeys.find(trade);
  const auto same = N.sameTrade.find(label);
  const auto i = N.trades.find(key != N.tradeKeys.end() ? key->second : same != N.sameTrade.end() ? same->second : label);
  return i == N.trades.end() || i->second.patterns.empty() ? nullptr : &i->second;
}
/** the i-th of a short list that may be missing */
inline const std::string& pick(const List& l, size_t i) { static const std::string none; return i < l.size() ? l[i] : none; }
inline std::string filled(std::string pattern, char mark, const std::string& by) { if (const size_t a = pattern.find(mark); a != std::string::npos) pattern.replace(a, 1, by); return pattern; }
inline std::string put(std::string p, const std::string& who, const std::string& other) {
  const bool person = p.find('%') != std::string::npos; size_t a = p.find(person ? '%' : '@'); p.replace(a, 1, who);
  if (person) if (const size_t b = p.find('%', a + who.size()); b != std::string::npos) p.replace(b, 1, other);
  if (p.compare(0, 8, "The The ") == 0) p.erase(0, 4); if (const size_t d = p.find("'s's"); d != std::string::npos) p.erase(d, 2); if (p.compare(0, 4, "The ") == 0 && p.find("'s ") != std::string::npos && p.compare(4, who.size(), who) == 0) p.erase(0, 4);
  return p;
}
inline std::string nth(const ShopNames& N, const List& ps, const List& who, const List& at, size_t n, int spot = 0, const std::string& kin = "", const std::string& lane = "") {
  if (who.empty() && at.empty()) return ""; size_t longest = std::max(who.size(), at.size());
  std::vector<const std::string*> use; for (const auto& p : ps) if (!(p.find('%') != std::string::npos ? who : at).empty()) use.push_back(&p); if (use.empty()) return "";
  const size_t p = n % use.size(), k = n / use.size(); if (k >= longest) return ""; const List& l = use[p]->find('%') != std::string::npos ? who : at; if (k >= l.size()) return "";
  const size_t i = (k + p * 7) % l.size(); return put(*use[p], pick(&l == &who ? N.first : N.adjectives, (size_t)spot) + l[i] + (&l == &who ? kin : lane), l[(i + 31) % l.size()] == l[i] ? l[(i + 1) % l.size()] : l[(i + 31) % l.size()]);
}
inline int cellOf(double x, double z, double cell, int k, int step, const std::string& trade) {   // (each trade counts from another number: neighbours of different trades are not all of one family)
  uint32_t h = 2166136261u; for (unsigned char c : trade) h = (h ^ c) * 16777619u;
    // the number of the cell, neighbours far from one another
  const auto m = [k](long v) { return (int)(((v % k) + k) % k); }; return (int)(((long)(m((long)std::floor(x / cell)) + k * m((long)std::floor(z / cell))) * step + (long)(h % 9973)) % (k * k)); }
/** which of the n x n squares of its cell a place is in */
inline int spotOf(double x, double z, double cell, int n) { const auto f = [&](double v) { return std::min(n - 1, (int)((v / cell - std::floor(v / cell)) * n)); }; return f(x) + n * f(z); }
/** a narrow front (under 5 m) may have a neighbour in its own 3.5 m square: which quarter of the square, 1 to 4; 0 for a wide one */
inline int quarterOf(double x, double z, double wide) { return wide >= 5 ? 0 : 1 + spotOf(x, z, CELL / 4, 2); }
/** the whole city on one plane, whatever the tile's own origin */
inline double metresX(const Words& W, double lon) { return (lon - W.grid.lon) * 111320 * W.grid.lonScale; }
inline double metresZ(const Words& W, double lat) { return -(lat - W.grid.lat) * W.grid.metresPerLat; }
/** the quarter with names of its own that a place is in; null: none */
inline const Quarter* quarterAt(const Words& W, double lat, double lon) {
  for (const words::Circle& c : W.shopNames.circles) {
    if (std::hypot(metresX(W, lon) - metresX(W, c.lon), metresZ(W, lat) - metresZ(W, c.lat)) >= c.radius) continue;
    const auto q = W.shopNames.quarters.find(c.quarter);
    return q == W.shopNames.quarters.end() ? nullptr : &q->second;
  }
  return nullptr;
}
inline std::string wordFor(const Quarter& q, const Trade& T) { const auto i = q.tradeWords.find(T.key); return i == q.tradeWords.end() ? T.key : i->second; }

/** the names the city really has (christen fills it, before any tile is built): a made-up one that meets one of them is changed */
inline std::set<std::string>& real() { static std::set<std::string> s; return s; }
inline std::string own(const std::string& s) { return real().count(s) ? s + " & Co." : s; }

/** a Chinese house: two or three characters, the same in Latin letters, and the trade */
inline Name twoCharacters(const Words& W, const Quarter& Q, const Trade& T, double x, double z) {
  static const std::string none;
  words::Pairs two;
  for (const auto& a : Q.first) for (const auto& b : Q.second) if (a[0] != b[0]) two.push_back({a[0] + b[0], a[1] + " " + b[1]});
  if (two.empty() || Q.patterns.empty()) return {T.key, ""};
  const size_t n = (size_t)cellOf(x, z, ZH_CELL, ZH_K, 131, T.patterns[0]), h = n % Q.patterns.size();
  const auto& q = two[(n / Q.patterns.size() + h * 23) % two.size()];
  const std::string trade = wordFor(Q, T);
  std::string s = Q.patterns[h]; s.replace(s.find('%'), 1, q[1]); s.replace(s.find('#'), 1, T.noun);
  // the third character of the house, by the spot in the cell (only characters the sign sheet has)
  const size_t k = (size_t)spotOf(x, z, ZH_CELL, 5);
  if (k >= Q.third.size()) return {own(s + " No. " + std::to_string(k - Q.third.size() + 2)), q[0] + trade};
  if (k) s.insert(s.find(q[1]) + q[1].size(), " " + Q.third[k][1]);
  return {own(s), q[0] + Q.third[k][0] + trade};
}

/** a name from the quarter's own people and words; empty past the end of its lists */
inline std::string ofQuarter(const ShopNames& N, const Quarter& Q, const Trade& T, size_t n, int spot, int narrow) {
  if (Q.tradeWords.empty()) return nth(N, T.patterns, spot == 0 ? Q.people : List{}, Q.localWords, n, spot, pick(N.kin, (size_t)narrow), pick(N.lanes, (size_t)narrow));
  const std::string word = wordFor(Q, T);
  List patterns;
  for (size_t i = 0; i < Q.patterns.size(); i++) patterns.push_back(filled(word == Q.insteadWord && i == Q.insteadAt ? Q.insteadBy : Q.patterns[i], '#', word));
  std::string s = nth(N, patterns, Q.people, Q.localWords, n);
  if (s.empty()) return s;
  s += pick(Q.spots, (size_t)spot) + (narrow ? std::string(" ") + "ABCD"[narrow - 1] : "");
  if (!Q.tradeAfter.empty() && s.compare(0, Q.tradeAfter.size(), Q.tradeAfter) == 0) s += " · " + word;
  return s;
}

inline Name nameAt(const Words& W, double lat, double lon, const std::string& trade, const std::string& label, bool wit = true, double wide = 9) {
  const ShopNames& N = W.shopNames; const Trade* T = tradeOf(N, trade, label); if (!T) return {label, ""};
  const Quarter* Q = quarterAt(W, lat, lon); const double x = metresX(W, lon), z = metresZ(W, lat); const std::string& key = T->patterns[0];
  if (Q && Q->twoCharacters) return twoCharacters(W, *Q, *T, x, z);
  const int spot = spotOf(x, z, CELL, 4), narrow = quarterOf(x, z, wide);
  if (wit && spotOf(x, z, WIT_CELL, 5) == 12) { const size_t n = (size_t)cellOf(x, z, WIT_CELL, WIT_K, 119, key) * 2 + 1; if (n < T->wits.size()) return {T->wits[n], ""}; }   // (the odd ones; christen has the even)
  const size_t n = (size_t)cellOf(x, z, CELL, K, 211, key);
  if (Q) if (const std::string s = ofQuarter(N, *Q, *T, n, spot, narrow); !s.empty()) return {own(s), ""};
  const std::string& kin = pick(N.kin, (size_t)narrow); const List& w = N.people;
  const std::string s = nth(N, T->patterns, w, N.localWords, n, spot, kin, pick(N.lanes, (size_t)narrow)); if (!s.empty()) return {own(s), ""};
  if (w.empty()) return {label, ""};
  return {own(pick(N.first, (size_t)spot) + w[n % w.size()] + " & " + w[(n * 7 + 3) % w.size()] + kin + " " + T->noun), ""};   // (past the end of the list)
}
/** a language without patterns by trade: the trade's word with a family's name, by the same grid */
inline std::string familyAt(const Words& W, double lat, double lon, const std::string& label, double wide = 9) {
  const ShopNames& N = W.shopNames; const List &ps = N.patterns, &who = N.people; if (ps.empty() || who.empty()) return label;
  const double x = metresX(W, lon), z = metresZ(W, lat); const size_t n = (size_t)cellOf(x, z, CELL, K, 211, label);
  const std::string family = pick(N.first, (size_t)spotOf(x, z, CELL, 4)) + who[(n / ps.size() + n % ps.size() * 37) % who.size()] + pick(N.kin, (size_t)quarterOf(x, z, wide));
  std::string s = ps[n % ps.size()];   // (K * K = 1369 numbers, 10 x 146 names)
  if (const size_t a = s.find('L'); a != std::string::npos) s.replace(a, 1, label);
  s.replace(s.find('%'), 1, family); return s;
}
/** made-up names already hung on listed places (christen), in the index's own metres: a tile's names keep away from them */
inline std::map<std::string, std::vector<std::array<double, 2>>>& hung() { static std::map<std::string, std::vector<std::array<double, 2>>> m; return m; }
/** the real names: before any tile is built */
inline void know(const pois::Index& ix) { for (const auto& t : ix.tiles) for (const auto& p : t.second) if (p.source != 8 && !p.name.empty()) real().insert(p.name); }
inline const Pool& poolOf(const ShopNames& N, const std::string& key) { static const Pool none; const auto i = N.pools.find(key); return i == N.pools.end() ? none : i->second; }
/** the patterns with something of the city in them, or the quarter's own */
inline List localPatterns(const Trade& T, const Quarter* Q) {
  List v;
  if (Q && !Q->localPatterns.empty()) { const std::string w = wordFor(*Q, T); for (const auto& p : Q->localPatterns) v.push_back(filled(p, '#', w)); return v; }
  for (const auto& p : T.patterns) if (p.find('@') != std::string::npos) v.push_back(p);
  return v;
}
/** The names of one tile's fronts: a witty one first, then a thing with a tail ("Le Peigne de Minuit") or something of the quarter, and only when these run out a family's name (nameAt, familyAt).
 *  Every list is dealt out to 4 x 4 tiles, over and over: the same share is 600 m away at the least, so a tile needs to know only its own fronts, and the order the tiles load in does not matter. */
struct Namer {
  static constexpr int M = 4; size_t share = 0; uint32_t salt = 0; const Words& W; std::set<std::string> here;
  Namer(const Words& w, long tx, long tz) : W(w) { const auto m = [](long v) { return (size_t)(((v % M) + M) % M); }; share = m(tx) + M * m(tz); salt = (uint32_t)(tx * 73856093) ^ (uint32_t)(tz * 19349663); salt ^= salt >> 13; }
  static uint32_t hash(const std::string& s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h; }
  static size_t letters(const std::string& s) { size_t n = 0; for (unsigned char c : s) n += (c & 0xc0) != 0x80; return n; }
  bool free(const std::string& s, double x, double z) const { if (here.count(s) || real().count(s)) return false; const auto i = hung().find(s); if (i != hung().end()) for (const auto& q : i->second) if (std::hypot(q[0] - x, q[1] - z) < APART * 1.04) return false; return true; }
  /** this tile's share of N names, the short ones only at first */
  template <class F> std::string deal(size_t N, uint32_t h, double x, double z, size_t fit, const F& name) const {
    const size_t off = (share + h) % (M * M); if (N <= off) return ""; const size_t n = (N - 1 - off) / (M * M) + 1; std::string longer;
    for (size_t i = 0; i < n; i++) { const std::string s = name(off + M * M * ((i + salt) % n)); if (!free(s, x, z)) continue; if (letters(s) <= fit) return s; if (longer.empty() || letters(s) < letters(longer)) longer = s; }
    return longer;
  }
  static std::string pair(const List& a, const List& b, size_t j) { const size_t N = a.size() * b.size(), k = j * (N % 7919 ? 7919 : 7907) % N, p = k % a.size(); return a[p] + '\n' + b[(k / a.size() + p * 7) % b.size()]; }   // (each pair once)
  Name at(double lat, double lon, double x, double z, const std::string& trade, const std::string& label, double wide) {
    const ShopNames& N = W.shopNames; const Trade* T = N.byPattern ? tradeOf(N, trade, label) : nullptr; if (N.byPattern && !T) return {label, ""};
    const Quarter* Q = T ? quarterAt(W, lat, lon) : nullptr; if (Q && Q->twoCharacters) return nameAt(W, lat, lon, trade, label, false, wide);
    const std::string key = T ? T->key : label; const Pool& P = poolOf(N, key); const uint32_t h = hash(key); const size_t fit = (size_t)std::min(30.0, std::max(14.0, wide * 3.6)); std::string s;
    const auto pun = [&] { return deal(P.puns.size(), h, x, z, fit, [&](size_t j) { return P.puns[j]; }); };
    const auto thing = [&]() -> std::string { const List own1{label}; const List &a = P.things.empty() ? own1 : P.things, &b = N.tails; if ((T && P.things.empty()) || b.empty()) return "";
      return deal(a.size() * b.size(), h, x, z, fit, [&](size_t j) { std::string q = pair(a, b, j); q[q.find('\n')] = ' '; return q; }); };
    const auto quarter = [&](const Quarter* q0) -> std::string { if (!T) return ""; const List ps = localPatterns(*T, q0); const List& w = q0 ? q0->localWords : N.localWords; if (w.empty() || ps.empty()) return "";
      return deal(ps.size() * w.size(), h, x, z, fit, [&](size_t j) { const std::string q = pair(ps, w, j); const size_t c = q.find('\n'); return put(q.substr(0, c), q.substr(c + 1), ""); }); };
    const uint32_t c = hash(std::to_string(std::lround(x * 2)) + "," + std::to_string(std::lround(z * 2))) >> 7;
    if (Q && c % 2) s = quarter(Q); else if (!Q && T && c % 5 == 0) s = quarter(nullptr);
    if (s.empty()) s = pun(); if (s.empty() && Q) s = quarter(Q); if (s.empty()) s = thing(); if (s.empty()) s = quarter(nullptr);
    if (!s.empty()) { here.insert(s); return {s, ""}; }
    return !T ? Name{familyAt(W, lat, lon, label, wide), ""} : nameAt(W, lat, lon, trade, label, false, wide);
  }
};
/** for the count: 'w' as written, 't' a thing with a tail, 'l' of the quarter or the city, 'f' a family's */
inline std::map<std::string, char> kindsOfNames(const ShopNames& N) {
  std::map<std::string, char> m;
  for (const auto& [k, P] : N.pools) { for (const auto& a : P.puns) m.emplace(a, 'w'); for (const auto& a : P.things) for (const auto& b : N.tails) m.emplace(a + " " + b, 't'); }
  std::vector<const Quarter*> qs{nullptr}; for (const auto& q : N.quarters) qs.push_back(&q.second);
  for (const auto& [k, t] : N.trades) for (const Quarter* q : qs) for (const auto& p : localPatterns(t, q)) for (const auto& w : q ? q->localWords : N.localWords) m.emplace(put(p, w, ""), 'l');
  return m;
}
/** has this name nothing but the trade in it? */
inline bool bare(const ShopNames& N, const std::string& name) {
  const auto lower = [](const std::string& s) { std::string l; for (char c : s) l += (char)std::tolower((unsigned char)c); return l; };
  const std::string l = lower(name); if (N.bare.count(l)) return true;
  for (const auto& t : N.trades) if (lower(t.first) == l) return true;
  return false;
}
/** the places on the list that have only their trade for a name get one; returns how many. Real names within reach are never repeated. */
inline int christen(const Words& W, pois::Index& ix) {
  const ShopNames& N = W.shopNames; if (!N.byPattern) { know(ix); return 0; }   // (its real names must be known all the same)
  std::vector<pois::Poi*> v; std::map<std::string, std::vector<const pois::Poi*>> on; int did = 0;
  for (auto& t : ix.tiles) for (pois::Poi& p : t.second) { if (p.trade != "closed" && (p.source == 8 || bare(N, p.name)) && tradeOf(N, p.trade, p.name)) v.push_back(&p); else { on[p.name].push_back(&p); real().insert(p.name); } }
  const auto free = [&](const std::string& s, const pois::Poi* p) { const auto i = on.find(s); if (i != on.end()) for (const auto* q : i->second) if (std::hypot(q->x - p->x, q->z - p->z) < APART * 1.04) return false; return true; };
  for (pois::Poi* p : v) {
    const double lat = ix.originLat + p->z / 110990, lon = ix.originLon + p->x / (111320 * std::cos(ix.originLat * 0.017453292519943295)); const Trade* T = tradeOf(N, p->trade, p->name); Name n; const Quarter* Q = quarterAt(W, lat, lon);
    if (!Q || Q->tradeWords.empty()) for (size_t k = 0, from = (size_t)std::abs(std::lround(p->x * 3 + p->z * 7)), many = T->wits.size(); k < many && n.text.empty(); k++) if (const std::string& s = T->wits[(from + k) % many]; free(s, p)) n.text = s;
    if (n.text.empty()) n = nameAt(W, lat, lon, p->trade, p->name, false);
    if (const std::string first = n.text; !free(first, p)) for (int k = 2; k < 9 && !free(n.text = first + " No. " + std::to_string(k), p); k++) {}
    p->sign = n.text; p->han = n.han; on[n.text].push_back(p); hung()[n.text].push_back({p->x, p->z}); did++;
  }
  for (auto& t : ix.tiles) std::stable_sort(t.second.begin(), t.second.end(), pois::Index::less);   // (two of one name on one spot now differ)
  return did;
}
}  // namespace shop_names
}  // namespace geo
