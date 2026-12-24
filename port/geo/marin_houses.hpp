// marin_houses.hpp — PORT-ONLY: Sausalito's, Tiburon's and Belvedere's houses by rule (OWNER-LIST C2): from a house's size, the fall of its ground and its place one of seven kinds
// (brown shingle, painted boards, Craftsman bungalow, modern on a slope, Victorian, stucco, Bridgeway's shop fronts), each with muted paints, a roof with eaves, and on a slope a deck on posts.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "door_side.hpp"
#include "facade.hpp"
#include "greens.hpp"
#include "hand_looks.hpp"
#include "pots_fine.hpp"
#include "sf_houses.hpp"
#include "stilts.hpp"

namespace geo {
namespace marin {
TUNE(double, MARIN, 1);                    // 0: as before
TUNE(double, MARIN_STEEP, 1.8);            // m: a house whose ground falls more stands on a slope
TUNE(double, MARIN_STRIP, 48);             // m from the middle of Bridgeway's shopping street
TUNE(double, MARIN_SMALL, 42); TUNE(double, MARIN_LARGE, 430);   // m2: a shed, a block of flats
TUNE(double, MARIN_EAVE, 0.55); TUNE(double, MARIN_EAVE_CRAFT, 0.85);   // m
TUNE(double, MARIN_DECK, 0.8); TUNE(double, MARIN_DECK_DEEP, 2.6); TUNE(double, MARIN_DECK_WIDE, 9.5);   // share of the houses with room, m, m
enum Kind { NONE, SHINGLE, BOARDS, CRAFTSMAN, MODERN, VICTORIAN, STUCCO, SHOPS, SHED };
struct Pick { Kind kind = NONE; std::string style; Palette paint; std::string roof; double rise = 0, eave = 0; };   // roof: "" as the map has it; rise: metres to a metre of half the breadth
/** is it across the Golden Gate (Angel Island not)? */
inline bool here(double x, double z) { if (MARIN < .5 || !handProj) return false; const LatLon p = handProj->toLatLon({x, z}); return p.lat > 37.8440 && p.lon < -122.4440; }
inline double toStrip(double x, double z) {   // downtown Bridgeway, south to north
  static const double L[6][2] = {{37.8536, -122.4796}, {37.8549, -122.4794}, {37.8557, -122.4788}, {37.8566, -122.4787}, {37.8577, -122.4803}, {37.8590, -122.4822}};
  through::Way w; for (const auto& q : L) { const Point p = handProj->toLocal({q[0], q[1]}); w.p.push_back({p.x, p.z}); } return through::toWay(w, x, z);
}
TUNE(double, MARIN_LIGHT, 1.32);           // the paints below, lighter by this (the scan of a boarded wall takes it away again)
TUNE(double, MARIN_LOW, 6.0); TUNE(double, MARIN_LOW_MORE, 2.7);   // m: a house of up to 260 m2 is this high over the top of its ground, some that much higher (the map says 12 m of most)
inline std::string lighter(const std::string& hex, double k) { const long v = std::strtol(hex.c_str() + 1, nullptr, 16); char b[8]; std::snprintf(b, 8, "#%02x%02x%02x", (int)std::min(235., (v >> 16 & 255) * k), (int)std::min(235., (v >> 8 & 255) * k), (int)std::min(235., (v & 255) * k)); return b; }
inline double heightOf(double area, double height, double fall, double seed) { return area > 260 ? height : std::min(height, MARIN_LOW + MARIN_LOW_MORE * sf_houses::hash01(seed, 0xc209) + .8 * fall); }
inline Palette paint(const char* wall, const char* trim, const char* roof, const char* accent) { Palette p; p.wall = wall; p.trim = trim; p.roof = roof; p.accent = accent; return p; }
inline const std::vector<Palette>& paintsOf(Kind k) {
  static const char *W = "#dedbd2", *O = "#e6e2d6", *D = "#4c4038", *G = "#625a4d", *B = "#5e4c3c", *C = "#4f473d";   // white and off-white trim, dark trim; grey, brown, charcoal roofs
  static const std::vector<Palette> shingle{paint("#6f5540", W, G, "#2f3d34"), paint("#7d6650", W, B, "#3a2f28"), paint("#5e4a3b", D, G, "#6a3024"), paint("#8a8273", W, G, "#2f3e4a"), paint("#77736a", O, C, "#3a4a3a"), paint("#6b5b49", O, B, "#24384a"), paint("#94897a", W, C, "#5a2f26")},
    boards{paint("#8b8f88", W, G, "#2f3e46"), paint("#6f7663", W, B, "#3b2f26"), paint("#a7a294", O, G, "#3e4a3a"), paint("#5f6a6c", W, C, "#6a3a2e"), paint("#c4beb0", O, G, "#2f3e4a"), paint("#7c6a56", O, B, "#2f3a30"), paint("#59614f", O, C, "#4a2a20"), paint("#b7b9b2", W, C, "#34485a")},
    craft{paint("#65604c", O, B, "#5a2f22"), paint("#6b523c", O, B, "#2f3a2c"), paint("#7a7d6a", O, G, "#4a2e22"), paint("#84755f", W, B, "#3a4a3e"), paint("#5b5f5c", W, C, "#6a4a2a")},
    modern{paint("#8c7a66", D, C, "#2c2c2c"), paint("#77756e", D, G, "#2c2c2c"), paint("#a39a8a", D, G, "#33302c"), paint("#66594c", D, C, "#2c2c2c"), paint("#b9b3a5", G, G, "#2f3436"), paint("#6d7366", D, C, "#2c2c2c")},
    vict{paint("#cbc6b8", W, G, "#3f4a52"), paint("#a5ada3", W, G, "#34443a"), paint("#b5a88f", O, B, "#4a3228"), paint("#8f9aa0", W, C, "#5a2a24")},
    stucco{paint("#cfc6b3", O, "#7a4a34", "#4a3a2a"), paint("#c3b8a4", W, "#74462f", "#3a4a3a"), paint("#bdb7ab", W, G, "#3a3a38"), paint("#c9b59a", O, "#7a4a34", "#3a2a22")},
    shops{paint("#c9c4b6", W, G, "#2f4a42"), paint("#a89a84", O, B, "#5a2a22"), paint("#8f988f", W, G, "#2f3e4a"), paint("#7a6552", O, B, "#24402f"), paint("#b9ad97", O, G, "#3a2a22"), paint("#a3aeb0", W, C, "#6a2f26")};
  return k == SHINGLE || k == SHED ? shingle : k == CRAFTSMAN ? craft : k == MODERN ? modern : k == VICTORIAN ? vict : k == STUCCO ? stucco : k == SHOPS ? shops : boards;
}
/** which kind a building is. fall: of the ground under its outline, m; style: what the map gave it */
inline Pick pick(double x, double z, const std::string& style, double area, double height, double fall, double seed) {
  Pick P; if (!here(x, z)) return P; static const std::vector<std::string> HOUSES{"capecod", "bauhaus", "stucco"}; if (std::find(HOUSES.begin(), HOUSES.end(), style) == HOUSES.end()) return P;
  const auto h = [&](uint32_t s) { return sf_houses::hash01(seed, 0xc200 + s); }; const double a = h(1); const bool steep = fall > MARIN_STEEP;
  if (area > 70 && height > 4 && toStrip(x, z) < MARIN_STRIP) P.kind = SHOPS;
  else if (area < MARIN_SMALL || height < 3) P.kind = SHED;
  else if (area > MARIN_LARGE || height > 14) P.kind = a < .4 ? MODERN : a < .75 ? BOARDS : STUCCO;
  else if (steep) P.kind = a < .36 ? SHINGLE : a < .64 ? BOARDS : a < .82 ? MODERN : a < .92 ? CRAFTSMAN : STUCCO;
  else P.kind = a < .26 ? SHINGLE : a < .50 ? BOARDS : height < 8.5 && a < .74 ? CRAFTSMAN : a < .74 ? SHINGLE : a < .83 ? VICTORIAN : a < .92 ? STUCCO : MODERN;
  static const char* STYLE[] = {"", "capecod", "presidio", "presidio", "bauhaus", "victorian", "stucco", "shopflats", "capecod"}; P.style = STYLE[P.kind];
  const auto& v = paintsOf(P.kind); P.paint = v[std::min(v.size() - 1, (size_t)(h(2) * (double)v.size()))]; if (P.kind != VICTORIAN && P.kind != STUCCO) P.paint.wall = lighter(P.paint.wall, P.kind == SHINGLE ? 1 + (MARIN_LIGHT - 1) * .6 : (double)MARIN_LIGHT); const double r = h(3); P.eave = MARIN_EAVE;
  switch (P.kind) {
    case SHINGLE: P.roof = r < .84 ? "gabled" : "hipped"; P.rise = .38 + .16 * h(4); break;
    case BOARDS: P.roof = r < .82 ? "gabled" : "hipped"; P.rise = .32 + .16 * h(4); break;
    case CRAFTSMAN: P.roof = r < .75 ? "gabled" : "hipped"; P.rise = .30 + .10 * h(4); P.eave = MARIN_EAVE_CRAFT; break;
    case MODERN: P.roof = r < .28 ? "flat" : "gabled"; P.rise = .20 + .10 * h(4); P.eave = MARIN_EAVE_CRAFT; break;
    case VICTORIAN: P.roof = r < .85 ? "gabled" : "flat"; P.rise = .55; P.eave = .3; break;
    case STUCCO: P.roof = r < .75 ? "hipped" : "gabled"; P.rise = .34; break;
    case SHED: P.roof = r < .7 ? "gabled" : "flat"; P.rise = .4; P.eave = .2; break;
    default: P.roof = "flat"; }
  if (area > MARIN_LARGE) { P.rise = std::min(P.rise, .3); if (r > .7) P.roof = "flat"; }
  return P;
}
TUNE(double, MARIN_GREEN, 0.62); TUNE(double, MARIN_GREEN_EVERY, 1.6); TUNE(int, MARIN_GREEN_MOST, 22); TUNE(double, MARIN_MAIL, 0.55);   // planting at the walls: how full, m apart, most a house; houses with a letter box on a post
/** the breadth across the longest wall: what a roof's height goes by */
inline double breadth(const Ring& ring, double* ux = nullptr, double* uz = nullptr) {
  double best = 0, x = 1, z = 0; for (size_t i = 0; i < ring.size(); i++) { const P2 &a = ring[i], &b = ring[(i + 1) % ring.size()]; const double l = std::hypot(b.x - a.x, b.z - a.z); if (l > best) { best = l; x = (b.x - a.x) / l; z = (b.z - a.z) / l; } }
  double lo = 1e18, hi = -1e18; for (const P2& p : ring) { const double v = -p.x * z + p.z * x; lo = std::min(lo, v); hi = std::max(hi, v); } if (ux) *ux = x, *uz = z; return hi - lo;
}
inline V3 dark(const V3& c, double k) { return {c[0] * k, c[1] * k, c[2] * k}; }
/** a board or a beam between two points: four sides (its ends do not show); w across, h high */
inline void beam(const through::Tool& q, const V3& a, const V3& b, double w, double h, const V3& c) {
  const double dx = b[0] - a[0], dz = b[2] - a[2], l = std::hypot(dx, dz); if (l < .01) return; const double nx = dz / l, nz = -dx / l, k = w / 2; const auto at = [&](const V3& p, double s, double y) { return V3{p[0] + nx * k * s, p[1] + y, p[2] + nz * k * s}; };
  for (double s : {-1.0, 1.0}) q.q({at(a, s, 0), at(b, s, 0), at(b, s, h), at(a, s, h)}, V3{nx * s, 0, nz * s}, c); q.q({at(a, -1, h), at(b, -1, h), at(b, 1, h), at(a, 1, h)}, V3{0, 1, 0}, c); q.q({at(a, -1, 0), at(b, -1, 0), at(b, 1, 0), at(a, 1, 0)}, V3{0, -1, 0}, dark(c, .8));
}
/** a thin bar of a rail: its two sides only */
inline void bar(const through::Tool& q, const V3& a, const V3& b, double h, const V3& c) { const double dx = b[0] - a[0], dz = b[2] - a[2], l = std::hypot(dx, dz); if (l < .01) return; const V3 n{dz / l, 0, -dx / l}, m{-n[0], 0, -n[2]}; for (const V3& k : {n, m}) q.q({a, b, V3{b[0], b[1] + h, b[2]}, V3{a[0], a[1] + h, a[2]}}, k, c); }
inline void post(const through::Tool& q, double x, double z, double y0, double y1, double w, const V3& c) {
  for (int i = 0; i < 4; i++) { const double a = i * M_PI / 2, nx = std::cos(a), nz = std::sin(a), k = w / 2; const auto at = [&](double s, double y) { return V3{x + nx * k - nz * k * s, y, z + nz * k + nx * k * s}; }; q.q({at(-1, y0), at(1, y0), at(1, y1), at(-1, y1)}, V3{nx, 0, nz}, c); }
}
/** the eaves: along the walls the roof falls to, a sloping board of roof with a white edge; y: the walls' top */
inline void eaves(MeshBuilder& out, const Ring& ring, const Pick& P, double y) {
  if (P.eave < .05 || P.roof.empty()) return; double ux, uz; breadth(ring, &ux, &uz); const double s = area2(ring) > 0 ? 1 : -1; const V3 trim = rgb(P.paint.trim), roof = rgb(P.paint.roof); const bool flat = P.roof == "flat"; const double drop = flat ? 0 : P.rise * P.eave, T = .2; const through::Tool q{out, trim, trim, y - 3};
  for (size_t i = 0; i < ring.size(); i++) { const P2 &a = ring[i], &b = ring[(i + 1) % ring.size()]; const double l = std::hypot(b.x - a.x, b.z - a.z); if (l < .4) continue; const double dx = (b.x - a.x) / l, dz = (b.z - a.z) / l, nx = dz * s, nz = -dx * s, E = P.eave; if (P.roof == "gabled" && std::fabs(dx * ux + dz * uz) < .7) continue;
    const auto at = [&](const P2& p, double o, double e, double h) { return V3{p.x + nx * o + dx * e, y + h, p.z + nz * o + dz * e}; }; const double e = std::min(E, .4);   // (e: past the corner, so two eaves meet)
    q.q({at(a, 0, -e, .06), at(b, 0, e, .06), at(b, E, e, .06 - drop), at(a, E, -e, .06 - drop)}, V3{0, 1, 0}, roof); q.q({at(a, E, -e, .06 - drop - T), at(b, E, e, .06 - drop - T), at(b, E, e, .06 - drop), at(a, E, -e, .06 - drop)}, V3{nx, 0, nz}, trim);
    q.q({at(a, 0, -e, -T), at(b, 0, e, -T), at(b, E, e, .06 - drop - T), at(a, E, -e, .06 - drop - T)}, V3{0, -1, 0}, dark(trim, .7)); }
}
/** the overhang of a low gable at its two ends: two strips of roof up to the ridge with a white board; only a house of four corners */
inline void rakes(MeshBuilder& out, const Ring& ring, const Pick& P, double y) {
  if (P.roof != "gabled" || P.eave < .05 || ring.size() != 4) return; double ux, uz; const double H = std::min(3.4, breadth(ring, &ux, &uz) / 2 * P.rise), s = area2(ring) > 0 ? 1 : -1, T = .2, E = P.eave, drop = P.rise * E; const V3 trim = rgb(P.paint.trim), roof = rgb(P.paint.roof); const through::Tool q{out, trim, trim, y - 3};
  for (size_t i = 0; i < 4; i++) { const P2 &a = ring[i], &b = ring[(i + 1) % 4]; const double l = std::hypot(b.x - a.x, b.z - a.z); if (l < 1) continue; const double dx = (b.x - a.x) / l, dz = (b.z - a.z) / l, nx = dz * s, nz = -dx * s; if (std::fabs(dx * ux + dz * uz) >= .7) continue;
    const auto at = [&](double t, double o, double h) { return V3{a.x + dx * t + nx * o, y + .07 + h, a.z + dz * t + nz * o}; };
    for (int k = 0; k < 2; k++) { const double t0 = k ? l + E : -E, t1 = l / 2; const V3 up{dx * (k ? 1. : -1.) * .35, .93, dz * (k ? 1. : -1.) * .35};
      q.q({at(t0, 0, -drop), at(t1, 0, H), at(t1, E, H), at(t0, E, -drop)}, up, roof); q.q({at(t0, E, -drop - T), at(t1, E, H - T), at(t1, E, H), at(t0, E, -drop)}, V3{nx, 0, nz}, trim); q.q({at(t0, 0, -drop - T), at(t1, 0, H - T), at(t1, E, H - T), at(t0, E, -drop - T)}, V3{0, -1, 0}, dark(trim, .7)); } }
}
TUNE(double, MARIN_AWNING, .75); TUNE(double, MARIN_BALCONY, .5); TUNE(double, MARIN_AWNING_UNDER, .55);   // Bridgeway: share of the shop bays with an awning, of the fronts with a balcony; m under the ground storey's top
/** Bridgeway: canvas awnings over the shop windows, a timber balcony on brackets along the floor above */
template <class St> inline void shopfront(MeshBuilder& out, const Ring& ring, const FacadePlan& plan, const Pick& P, double baseY, double seed, St&& street) {
  if (P.kind != SHOPS || plan.storeys.empty()) return; const double s = area2(ring) > 0 ? 1 : -1; const auto h = [&](uint32_t k) { return sf_houses::hash01(seed, 0xc400 + k); };
  static const V3 CANVAS[] = {{.05, .16, .11}, {.30, .05, .05}, {.06, .10, .22}, {.42, .38, .29}, {.34, .17, .06}, {.10, .10, .10}}; const V3 cloth = CANVAS[(int)(h(1) * 5.99)], trim = rgb(P.paint.trim), wood = h(2) < .5 ? trim : V3{.22, .16, .11};
  for (size_t i = 0; i < ring.size(); i++) { const P2 &a = ring[i], &b = ring[(i + 1) % ring.size()]; const double l = std::hypot(b.x - a.x, b.z - a.z); if (l < 3.5 || !street((int)i)) continue; const double dx = (b.x - a.x) / l, dz = (b.z - a.z) / l, nx = dz * s, nz = -dx * s; const Storey& g = plan.storeys[0];
    const double top = baseY + g.y1 - MARIN_AWNING_UNDER; const through::Tool q{out, cloth, cloth, baseY}; const auto at = [&](double t, double o, double y) { return V3{a.x + dx * t + nx * o, y, a.z + dz * t + nz * o}; };
    const int n = std::max(1, (int)std::floor((l - .6) / 3.4)); const double w = (l - .6) / n; if (g.y1 > 2.9) for (int k = 0; k < n; k++) { if (h(10 + k + 20 * (uint32_t)i) >= MARIN_AWNING) continue; const double t0 = .3 + k * w + .18, t1 = .3 + (k + 1) * w - .18, D = 1.15, F = .62, V = .2;
      q.q({at(t0, .04, top), at(t1, .04, top), at(t1, D, top - F), at(t0, D, top - F)}, V3{nx * .47, .88, nz * .47}, cloth); q.q({at(t0, .04, top - .03), at(t1, .04, top - .03), at(t1, D, top - F - .03), at(t0, D, top - F - .03)}, V3{-nx * .47, -.88, -nz * .47}, dark(cloth, .6));
      for (double e : {1.0, -1.0}) q.q({at(t0, D, top - F - V), at(t1, D, top - F - V), at(t1, D, top - F), at(t0, D, top - F)}, V3{nx * e, 0, nz * e}, dark(cloth, e > 0 ? 1. : .7)); for (double t : {t0, t1}) for (double e : {1.0, -1.0}) q.q({at(t, .04, top - F), at(t, D, top - F), at(t, D, top - F), at(t, .04, top)}, V3{dx * e, 0, dz * e}, dark(cloth, .85)); }
    if (plan.storeys.size() < 2 || l < 5 || h(3) >= MARIN_BALCONY) continue; const double y = baseY + plan.storeys[1].y0 + .02, D = 1.35, t0 = .35, t1 = l - .35; const V3 board = dark(wood, .8);
    q.q({at(t0, 0, y), at(t1, 0, y), at(t1, D, y), at(t0, D, y)}, V3{0, 1, 0}, board); q.q({at(t0, 0, y - .06), at(t1, 0, y - .06), at(t1, D, y - .06), at(t0, D, y - .06)}, V3{0, -1, 0}, dark(board, .7)); beam(q, at(t0, D, y - .2), at(t1, D, y - .2), .07, .2, wood);
    const int m = std::max(2, (int)std::ceil((t1 - t0) / 2.6)); for (int k = 0; k <= m; k++) { const double t = t0 + .06 + (t1 - t0 - .12) * k / m; beam(q, at(t, 0, y - .95), at(t, D - .1, y - .16), .08, .1, wood); const V3 p = at(t, D - .05, y); post(q, p[0], p[2], y, y + 1.02, .08, wood); }
    const V3 c[4] = {at(t0, 0, y), at(t0, D - .05, y), at(t1, D - .05, y), at(t1, 0, y)}; for (int e = 0; e < 3; e++) { const auto up = [](V3 p, double d) { p[1] += d; return p; }; beam(q, up(c[e], 1.0), up(c[e + 1], 1.0), .09, .05, wood); for (double d : {.2, .4, .6, .8}) bar(q, up(c[e], d), up(c[e + 1], d), .03, wood); } }
}
TUNE(double, MARIN_CARPORT, .6);           // share of the houses with room before them
/** a carport at the street's level on posts, and stairs down or up to the house */
template <class St, class H> inline bool carport(MeshBuilder& out, const Ring& ring, const Pick& P, double seed, St&& street, const std::vector<stilts::Under>& others, const std::vector<through::Way>& ways, H&& ground) {
  if (P.kind < SHINGLE || P.kind > STUCCO || sf_houses::hash01(seed, 0xc221) >= MARIN_CARPORT) return false; const double s = area2(ring) > 0 ? 1 : -1, W = 1.6, L = 5.2;
  for (size_t i = 0; i < ring.size(); i++) { const P2 &a = ring[i], &b = ring[(i + 1) % ring.size()]; const double l = std::hypot(b.x - a.x, b.z - a.z); if (l < 4.5 || !street((int)i)) continue; const double dx = (b.x - a.x) / l, dz = (b.z - a.z) / l, nx = dz * s, nz = -dx * s;
    for (int side = 0; side < 2; side++) { const double t = side ^ (int)(sf_houses::hash01(seed, 0xc222) < .5) ? 1.7 : l - 1.7; const auto X = [&](double u, double o) { return P2{a.x + dx * (t + u) + nx * o, a.z + dz * (t + u) + nz * o}; };
      const auto clear = [&](double u, double o, double r) { const P2 p = X(u, o); if (through::in(ring, p.x, p.z)) return false; for (const auto& w : ways) if (through::toWay(w, p.x, p.z) < w.half + r) return false; for (const auto& q : others) if (stilts::toRing(q.ring, p.x, p.z) < .5) return false; return true; };
      double o = 1; while (o < 16 && clear(-W, o, 1.7) && clear(W, o, 1.7)) o += .25; o -= .25; if (o < L + .5 || o > 15) continue; bool ok = true; for (double u : {-W, 0., W}) for (double e = .8; e < o; e += .8) ok = ok && clear(u, e, 1.7); if (!ok) continue;
      const P2 e0 = X(0, o); const double y = ground(e0.x, e0.z) + .05, in = o - L; const V3 wood = sf_houses::hash01(seed, 0xc223) < .5 ? V3{.25, .19, .135} : rgb(P.paint.trim), roof = rgb(P.paint.roof), slab{.36, .35, .33}; const through::Tool q{out, wood, wood, y - 3}; const auto at = [&](double u, double v, double h) { const P2 p = X(u, v); return V3{p.x, y + h, p.z}; };
      double least = 1e9; for (double u : {-W, W}) { const P2 p = X(u, in); least = std::min(least, ground(p.x, p.z) - y); } if (least < -5) continue;
      q.q({at(-W, in, 0), at(W, in, 0), at(W, o, 0), at(-W, o, 0)}, V3{0, 1, 0}, slab); if (least < -.2) { q.q({at(-W, in, -.24), at(W, in, -.24), at(W, o, -.24), at(-W, o, -.24)}, V3{0, -1, 0}, dark(slab, .6)); beam(q, at(-W, in, -.24), at(W, in, -.24), .1, .24, wood); for (double u : {-W, W}) beam(q, at(u, in, -.24), at(u, o, -.24), .1, .24, wood); }
      for (double u : {-W + .1, W - .1}) for (double v : {in + .15, o - .3}) { const P2 p = X(u, v); post(q, p.x, p.z, std::min(y - .2, (double)ground(p.x, p.z) - .3), y + 2.4, .13, wood); }
      const double R0 = 2.5, R1 = 2.32, k = .3; q.q({at(-W - k, in - k, R1), at(W + k, in - k, R1), at(W + k, o + .1, R0), at(-W - k, o + .1, R0)}, V3{0, 1, 0}, roof); q.q({at(-W - k, in - k, R1 - .16), at(W + k, in - k, R1 - .16), at(W + k, o + .1, R0 - .16), at(-W - k, o + .1, R0 - .16)}, V3{0, -1, 0}, dark(wood, .7));
      const V3 r[4] = {at(-W - k, in - k, R1 - .16), at(W + k, in - k, R1 - .16), at(W + k, o + .1, R0 - .16), at(-W - k, o + .1, R0 - .16)}; for (int e = 0; e < 4; e++) beam(q, r[e], r[(e + 1) % 4], .06, .17, wood);
      if (least < -.6) for (double h : {.5, 1.0}) beam(q, at(-W, in + .03, h), at(W - 1.0, in + .03, h), .06, .06, wood);
      const P2 f = X(W - .5, .5); const double dh = ground(f.x, f.z) - y, run = in - .4; const int n = (int)std::ceil(std::fabs(dh) / .18); if (n >= 2 && run / n > .2) { const double g = std::min(.3, run / n); for (int j = 1; j <= n; j++) { const double v1 = in - g * (j - 1), v0 = in - g * j, h = dh * j / n; q.q({at(W - 1, v0, h), at(W, v0, h), at(W, v1, h), at(W - 1, v1, h)}, V3{0, 1, 0}, slab); const double lo = std::min(h, dh * (j - 1) / n), hi = std::max(h, dh * (j - 1) / n), v = dh < 0 ? v1 : v1; for (double e : {1.0, -1.0}) q.q({at(W - 1, v, lo), at(W, v, lo), at(W, v, hi), at(W - 1, v, hi)}, V3{nx * e, 0, nz * e}, dark(slab, .85)); }
        for (double u : {W - 1, W}) { beam(q, at(u, in, -.2), at(u, in - g * n, dh - .2), .07, .24, wood); beam(q, at(u, in, .95), at(u, in - g * n, dh + .95), .06, .06, wood); for (int j = 0; j <= 2; j++) { const P2 p = X(u, in - g * n * j / 2); post(q, p.x, p.z, y + dh * j / 2 - .3, y + dh * j / 2 + .97, .07, wood); } } }
      return true; } }
  return false;
}
/** the deck on the side the ground falls to: boards on beams and posts, a rail with bars. Never on a street front, a way or another house */
template <class St, class H> inline bool deck(MeshBuilder& out, const Ring& ring, const FacadePlan& plan, const Pick& P, double baseY, double seed, St&& street, const std::vector<stilts::Under>& others, const std::vector<through::Way>& ways, H&& ground) {
  if (P.kind < SHINGLE || P.kind > STUCCO || plan.storeys.empty() || sf_houses::hash01(seed, 0xc211) >= MARIN_DECK) return false;
  const double s = area2(ring) > 0 ? 1 : -1, D = MARIN_DECK_DEEP; long best = -1; double by = 0, low = 1e9;
  for (size_t i = 0; i < ring.size(); i++) { const P2 &a = ring[i], &b = ring[(i + 1) % ring.size()]; const double l = std::hypot(b.x - a.x, b.z - a.z); if (l < 4 || street((int)i)) continue; const double nx = (b.z - a.z) / l * s, nz = -(b.x - a.x) / l * s, mx = (a.x + b.x) / 2 + nx * D, mz = (a.z + b.z) / 2 + nz * D, g = ground(mx, mz); if (g > low) continue;
    double y = 0; for (const Storey& t : plan.storeys) { const double up = baseY + t.y0 - g; if (up > 1.0 && up < 6.5) { y = baseY + t.y0; if (up > 2.2) break; } } if (y == 0) continue;   // (the lowest floor one can stand under)
    bool ok = true; for (double u : {-.5, 0.0, .5}) for (double o : {.6, D}) { const double w = std::min(l, (double)MARIN_DECK_WIDE), x = (a.x + b.x) / 2 + (b.x - a.x) / l * w * u + nx * o, z = (a.z + b.z) / 2 + (b.z - a.z) / l * w * u + nz * o; if (through::in(ring, x, z)) ok = false; for (const auto& q : others) if (stilts::toRing(q.ring, x, z) < .8) ok = false; for (const auto& w2 : ways) if (through::toWay(w2, x, z) < w2.half + 1.2) ok = false; }
    if (ok) best = (long)i, low = g, by = y; }
  if (best < 0) return false; const P2 &a = ring[(size_t)best], &b = ring[((size_t)best + 1) % ring.size()]; const double l = std::hypot(b.x - a.x, b.z - a.z), dx = (b.x - a.x) / l, dz = (b.z - a.z) / l, nx = dz * s, nz = -dx * s, W = std::min(l, (double)MARIN_DECK_WIDE) / 2 - .1, y = by - .03;
  const V3 wood = sf_houses::hash01(seed, 0xc212) < .5 ? V3{.27, .205, .145} : V3{.33, .305, .27}, rail = P.kind == MODERN || sf_houses::hash01(seed, 0xc213) < .4 ? dark(wood, .8) : rgb(P.paint.trim); const through::Tool q{out, wood, wood, y - 3}; const double mx = (a.x + b.x) / 2, mz = (a.z + b.z) / 2; const auto at = [&](double u, double o, double h) { return V3{mx + dx * u + nx * o, y + h, mz + dz * u + nz * o}; };
  q.q({at(-W, 0, 0), at(W, 0, 0), at(W, D, 0), at(-W, D, 0)}, V3{0, 1, 0}, wood); q.q({at(-W, 0, -.05), at(W, 0, -.05), at(W, D, -.05), at(-W, D, -.05)}, V3{0, -1, 0}, dark(wood, .6));
  beam(q, at(-W, D, -.28), at(W, D, -.28), .07, .28, wood); for (double u : {-W, W}) beam(q, at(u, 0, -.28), at(u, D, -.28), .07, .28, wood);
  const int n = std::max(1, (int)std::ceil(2 * W / 3.2)); for (int i = 0; i <= n; i++) { const V3 p = at(-W + .1 + (2 * W - .2) * i / n, D - .25, 0); post(q, p[0], p[2], ground(p[0], p[2]) - .4, y - .05, .16, wood); }
  const V3 c[4] = {at(-W, 0, 0), at(-W, D - .05, 0), at(W, D - .05, 0), at(W, 0, 0)}; for (int e = 0; e < 3; e++) { const V3 &u = c[e], &v = c[e + 1]; const auto up = [](V3 p, double h) { p[1] += h; return p; }; beam(q, up(u, 1.0), up(v, 1.0), .10, .05, rail); for (double h : {.25, .5, .75}) bar(q, up(u, h), up(v, h), .035, rail);
    const double L = std::hypot(v[0] - u[0], v[2] - u[2]); const int m = std::max(1, (int)std::ceil(L / 1.8)); for (int i = 0; i <= m; i++) post(q, u[0] + (v[0] - u[0]) * i / m, u[2] + (v[2] - u[2]) * i / m, y, y + 1.0, .07, rail); }
  return true;
}
/** shrubs right up to the walls, none before a door, a garage or on a way; and by the road a letter box on its post */
template <class St, class H> inline void planting(MeshBuilder& out, const Ring& ring, const Pick& P, double seed, St&& street, const std::vector<stilts::Under>& others, const std::vector<through::Way>& ways, H&& ground, size_t marks0) {
  if (!door_side::SIDE || P.kind == NONE || P.kind == SHOPS) return; auto& M = door_side::SIDE->marks; const size_t marks1 = M.size(); uint32_t salt = 0xc300; const auto rnd = [&] { return sf_houses::hash01(seed, salt++); }; const double s = area2(ring) > 0 ? 1 : -1; int n = 0; bool mail = rnd() >= MARIN_MAIL || P.kind == SHED;
  const auto free = [&](double x, double z, double r) { if (through::in(ring, x, z)) return false; for (const auto& w : ways) if (through::toWay(w, x, z) < w.half + r) return false; for (const auto& q : others) if (stilts::toRing(q.ring, x, z) < .4) return false; return true; };
  for (size_t i = 0; i < ring.size(); i++) { const P2 &a = ring[i], &b = ring[(i + 1) % ring.size()]; const double l = std::hypot(b.x - a.x, b.z - a.z); if (l < 1.5) continue; const double dx = (b.x - a.x) / l, dz = (b.z - a.z) / l, nx = dz * s, nz = -dx * s; const bool st = street((int)i);
    for (double t = .4; t < l - .3; t += MARIN_GREEN_EVERY * (.7 + .6 * rnd())) { const double o = .7 + (rnd() < .3 ? 1.5 * rnd() : .25 * rnd()), k = rnd(), big = rnd(), turn = rnd(), tone = .72 + .4 * rnd(), warm = rnd(); if (k > MARIN_GREEN || n >= MARIN_GREEN_MOST) continue; const double x = a.x + dx * t + nx * o, z = a.z + dz * t + nz * o; bool door = false;
      if (st) for (size_t j = marks0; j < marks1 && !door; j++) { const int q = M[j].kind; const double d = std::hypot(M[j].x - x, M[j].z - z); door = d < (q >= fine::GARAGE_DOOR && q < fine::GARAGE_DOOR + 8 ? 2.2 : (q >= fine::FRONT_DOOR && q <= fine::STOOP_WOOD) || q >= fine::DOOR_STEPS ? (q >= fine::FENCE && q < fine::FENCE + 17 ? .25 : 1.3) : 0); }
      if (door || !free(x, z, .7)) continue; static const struct { int kind; double tall, wide; } BUSH[] = {{fine::pot::HYDRANGEA, 2.0, 2.6}, {fine::pot::BALL, 2.3, 2.7}, {fine::pot::ROSEMARY, 2.0, 3.4}, {fine::pot::FERN, 1.9, 2.3}, {fine::pot::GRASS, 1.5, 2.4}, {fine::pot::HYDRANGEA, 2.9, 3.2}};   // (the scanned shrub is a stem with a dozen leaves: placed, and seen by nobody)
      const auto& B = BUSH[(int)(warm * 5.99)]; M.push_back({fine::PLANT + B.kind, x, ground(x, z) - .05, z, turn * 6.283, {tone, tone, tone * .92}, {1, 1, 1}, B.tall * (.75 + .5 * big), B.wide * (.75 + .5 * big)}); n++; }
    if (!mail && st && l > 4) { mail = true; const double t = l * (rnd() < .5 ? .12 : .88), x0 = a.x + dx * t, z0 = a.z + dz * t; double o = 1; for (; o < 14 && free(x0 + nx * o, z0 + nz * o, .55); o += .25) {} o -= .25; if (o < 1.6 || o > 13) continue;
      const double x = x0 + nx * o, z = z0 + nz * o, y = ground(x, z); const V3 wood{.30, .25, .19}, box = rnd() < .5 ? V3{.09, .09, .10} : rnd() < .5 ? V3{.42, .43, .43} : V3{.13, .22, .18}; const through::Tool q{out, wood, wood, y - 3}; post(q, x, z, y - .3, y + 1.02, .09, wood);
      const auto at = [&](double u, double v, double h) { return V3{x + nx * u + dx * v, y + 1.02 + h, z + nz * u + dz * v}; }; beam(q, at(-.26, 0, 0), at(.24, 0, 0), .19, .20, box); beam(q, at(-.25, 0, .2), at(.23, 0, .2), .11, .04, box); for (double e : {-.26, .24}) q.q({at(e, -.095, 0), at(e, .095, 0), at(e, .095, .2), at(e, -.095, .2)}, V3{nx * (e > 0 ? 1. : -1.), 0, nz * (e > 0 ? 1. : -1.)}, box); } }
}
}  // namespace marin
}  // namespace geo
