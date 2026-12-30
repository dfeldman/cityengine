// sign_scripts.hpp — the second line on a shop's sign in Chinese, Japanese, Korean, Thai, Arabic, Hebrew, Hindi, Tamil or Vietnamese: what the place is called on the map in that script, else a plain trade
// word from a short checked list (tools/sign-scripts.py makes assets/signs/scripts.json and scripts.png; shaping is done there, so no font is needed here). Keyed by the place's own point in assets/poi.
//   wants(span)     has this shop such a line? The board's maker (shop_signs.hpp) then leaves SHARE of the board free for it
//   lay(out, …)     its quads on the board: uv the page, uv2 (how it is lit, 0), colour the ink
#pragma once
#include <cmath>
#include <map>
#include <mutex>
#include <string>
#include <vector>
#include "city_data.hpp"
#include "json.hpp"
#include "mesh_builder.hpp"
#include "pois.hpp"
#include "shop_upright.hpp"
#include "shop_wish.hpp"

namespace geo {
namespace sign_scripts {
TUNE(double, SHARE, 0.55);      // of the board's width, from its beginning along the wall
TUNE(double, TALL, 0.66);       // a character's height of the board's
TUNE(double, LIFT, 0.012);      // m before the board's face
struct Quad { double x, y, w, h, left, up; };
struct Line { std::string lang, text; double wide = 1; std::vector<Quad> q; };
struct Lib { bool ok = false; double pw = 1, ph = 1, em = 1; std::vector<Line> lines; std::map<std::string, std::map<std::pair<long, long>, int>> at; };
struct Where { std::string root, city; bool upright = false; };
inline Where& where() { static Where w; return w; }     // set before the first tile is built
inline const Lib& lib() {
  static Lib L; static std::once_flag f; std::call_once(f, [] { try {
    const Json j = Json::parse(cityReadFile(where().root + "/runtime/assets/signs/scripts.json")); L.pw = j["page"].a[0].n; L.ph = j["page"].a[1].n; L.em = j["em"].n;
    for (const Json& l : j["lines"].a) { Line q; q.lang = l.a[0].s; q.text = l.a[1].s; q.wide = l.a[2].n; const auto& v = l.a[3].a; for (size_t i = 0; i + 5 < v.size(); i += 6) q.q.push_back({v[i].n, v[i + 1].n, v[i + 2].n, v[i + 3].n, v[i + 4].n, v[i + 5].n}); L.lines.push_back(std::move(q)); }
    for (const auto& [c, places] : j["cities"].o) for (const Json& e : places.a) L.at[c][{(long)e.a[0].n, (long)e.a[1].n}] = (int)e.a[2].n;
    L.ok = true; } catch (const std::exception&) {} }); return L;
}
/** characters put together from those on the page (a made-up Chinatown name); empty if one is not there */
inline const Line* made(const std::string& t) {
  static std::mutex m; static std::map<std::string, Line> all; const std::lock_guard<std::mutex> g(m); if (const auto i = all.find(t); i != all.end()) return i->second.q.empty() ? nullptr : &i->second;
  static const std::map<std::string, std::pair<Quad, double>> chars = [] { std::map<std::string, std::pair<Quad, double>> c; for (const char* lang : {"zh", "ja"}) for (const Line& l : lib().lines) if (l.lang == lang && l.text.size() == 3 * l.q.size()) for (size_t i = 0; i < l.q.size(); i++) { Quad q = l.q[i]; const double adv = l.wide / (double)l.q.size(); q.left -= adv * (double)i; c.insert({l.text.substr(3 * i, 3), {q, adv}}); } return c; }();
  Line l; l.lang = "zh"; l.text = t; l.wide = 0; for (size_t i = 0; i + 3 <= t.size(); i += 3) { const auto c = chars.find(t.substr(i, 3)); if (c == chars.end()) { l.q.clear(); break; } Quad q = c->second.first; q.left += l.wide; l.wide += c->second.second; l.q.push_back(q); }
  const Line& r = all[t] = l; return r.q.empty() ? nullptr : &r;
}
inline const Line* of(const shop_wish::Span& s) {
  if (!s.han.empty() && !s.shut && s.sign.shape != shop_wish::Sign::None && s.sign.hw >= .5 && lib().ok) if (const Line* l = made(s.han)) return l;
  if (!s.who || s.shut || s.sign.shape == shop_wish::Sign::None || s.sign.hw < .5) return nullptr; const Lib& L = lib(); if (!L.ok) return nullptr; const auto c = L.at.find(where().city); if (c == L.at.end()) return nullptr;
  const auto& p = *(const pois::Poi*)s.who; const auto it = c->second.find({std::lround(p.x * 100), std::lround(p.z * 100)}); if (it == c->second.end() || it->second < 0 || it->second >= (int)L.lines.size()) return nullptr; const Line& l = L.lines[(size_t)it->second]; return l.q.empty() ? nullptr : &l;
}
inline bool wants(const shop_wish::Span& s) { return of(s) != nullptr; }
/** a name in characters, one below the other, on both sides of the board that stands out from the wall (shop_upright.hpp) */
inline void stack(MeshBuilder& o, const shop_wish::Span& s, double ax, double az, double ux, double uz, double nx, double nz, double base) {
  const Line* l = s.sign.blade && !s.han.empty() ? of(s) : nullptr; if (!l) return;
  const Lib& L = lib(); const auto b = shop_upright::hang(s); if (b.hh < 0.21) return;
  const size_t n = std::min(l->q.size(), shop_upright::UP_MOST); const auto row = shop_upright::rows(n, b.hh);
  const double adv = l->wide / (double)l->q.size(), h = row.size, ry = -(nx * uz - nz * ux);   // ry: which way the wall runs, seen from the street
  for (const int side : {1, -1}) for (size_t i = 0; i < n; i++) {
    const Quad& q = l->q[i]; const double w = q.w / L.em * h, t = q.h / L.em * h, a = (q.left - adv * (double)i - adv / 2) * h, y = base + b.y + row.first - row.step * (double)i - h * .38 + q.up * h;
    const double way = side * (ry > 0 ? 1 : -1), off = side * 0.032;   // to the reader's right, out of the wall or into it
    const auto P = [&](double r, double yy) { const double k = b.t + off, out = b.out - way * r; return V3{ax + ux * k + nx * out, yy, az + uz * k + nz * out}; };
    const double u0 = q.x / L.pw, u1 = (q.x + q.w) / L.pw, v0 = q.y / L.ph, v1 = (q.y + q.h) / L.ph;
    o.quad({P(a, y), P(a + w, y), P(a + w, y + t), P(a, y + t)}, {ux * side, 0, uz * side}, {V2{u0, v1}, V2{u1, v1}, V2{u1, v0}, V2{u0, v0}}, V3{s.sign.ink[0], s.sign.ink[1], s.sign.ink[2]}, s.sign.glow ? 1 : 0);
  }
}
/** base: the building's foot; the wall runs from (ax, az) along (ux, uz), out of it (nx, nz) */
inline bool lay(MeshBuilder& o, const shop_wish::Span& s, double ax, double az, double ux, double uz, double nx, double nz, double base) {
  const Line* l = of(s); if (!l) return false;
  if (where().upright) stack(o, s, ax, az, ux, uz, nx, nz, base); const auto& g = s.sign; const Lib& L = lib();
  const double room = 2 * g.hw * SHARE, out = LIFT + (g.shape == shop_wish::Sign::Cloth ? std::max(g.hood, g.d) : g.d + std::max(0., s.out)), rx = -nz, rz = nx, along = rx * ux + rz * uz > 0 ? 1 : -1;   // r: to the reader's right
  double h = 2 * g.hh * TALL; if (l->wide * h > room * .88) h = room * .88 / l->wide; const double mid = g.t - g.hw + room / 2, x0 = -l->wide * h / 2, y0 = base + g.y - h * .38;   // (a character stands from .12 under the line to .88 over it)
  for (const Quad& q : l->q) { const double w = q.w / L.em * h, t = q.h / L.em * h, a = x0 + q.left * h, y = y0 + q.up * h; const auto P = [&](double r, double yy) { const double k = mid + along * r; return V3{ax + ux * k + nx * out, yy, az + uz * k + nz * out}; };
    const double u0 = q.x / L.pw, u1 = (q.x + q.w) / L.pw, v0 = q.y / L.ph, v1 = (q.y + q.h) / L.ph; o.quad({P(a, y), P(a + w, y), P(a + w, y + t), P(a, y + t)}, {nx, 0, nz}, {V2{u0, v1}, V2{u1, v1}, V2{u1, v0}, V2{u0, v0}}, V3{g.ink[0], g.ink[1], g.ink[2]}, g.glow ? 1 : 0); }
  return true;
}
}  // namespace sign_scripts
}  // namespace geo
