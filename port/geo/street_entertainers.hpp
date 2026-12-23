// street_entertainers.hpp — src/render/street-entertainers.ts + src/render/entertainer-spots.ts: where the acts are (hotspots, generic squares), which act each spot takes, and the
// per-spot layout of everything drawn (performer, props, hat, onlookers) as a function of the clock; and the prop meshes (propMeshes, frameMesh).
// The bake (Babylon BakedVertexAnimation of the avatarkit body per act), the thin-instance pools and the CPU clear-ground rays (clear/TriGrid: scene meshes) belong to the caller:
// godot/src/entertainers_port.cpp. Line-by-line port, `// street-entertainers.ts:N` tags, TS names kept. Compile with -ffp-contract=off.
#pragma once
#include "tune.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "cafe_diners.hpp"
#include "jsnum.hpp"
#include "js_trig.hpp"
#include "js_atrig.hpp"
#include "layers.hpp"
#include "models.hpp"
#include "package.hpp"
#include "projection.hpp"

namespace geo {
namespace street_entertainers {

using Rgb = std::array<double, 3>;
using V3 = std::array<double, 3>;

// street-entertainers.ts:48 type Act; :49 ACTS
enum Act { mime = 0, juggler, painter, statue, slackline, unicycle };
constexpr int NACTS = 6;
inline const char* actName(Act a) { static const char* n[NACTS] = {"mime", "juggler", "painter", "statue", "slackline", "unicycle"}; return n[a]; }
inline Act actOf(const std::string& s) { for (int i = 0; i < NACTS; i++) if (s == actName((Act)i)) return (Act)i; return statue; }
// :50 type Kind = Act | 'crowd'
enum Kind { K_MIME = 0, K_JUGGLER, K_PAINTER, K_STATUE, K_SLACKLINE, K_UNICYCLE, K_CROWD };
constexpr int NKINDS = 7;

// ---- tunables: placement (:53..)
TUNE(double, MIN_AREA, 1500);       // :55
TUNE(double, ACT_ODDS, 0.15);       // :56
TUNE(double, EXTRA_PER_M2, 8000);   // :57
constexpr double MAX_PER_PIECE = 2;     // :58
TUNE(double, INSET, 4);             // :60
TUNE(double, SPACING, 18);          // :61
TUNE(double, HOT_SPACING, 10);      // :62
TUNE(double, HOT_STEP, 1.5);        // :64
TUNE(double, ROAD_CLEAR, 2.5);      // :66
// :68 WEIGHTS by region, in ACTS order
inline const double* weightsOf(const std::string& region) {
  static const double paris[NACTS] = {3, 2, 1, 3, 0, 1};
  static const double sf[NACTS] = {1, 3, 0.5, 3, 0, 1.5};
  return region == "san-francisco" ? sf : paris;   // WEIGHTS[region] ?? WEIGHTS.paris
}
// :73 CROWD (min, max) per act; :74 the arc
inline const double CROWD[NACTS][2] = {{2, 5}, {3, 7}, {0, 2}, {1, 4}, {1, 4}, {3, 7}};
TUNE(double, CROWD_R0, 3.2); TUNE(double, CROWD_R1, 4.6); TUNE(double, CROWD_ARC, 1.1);
constexpr double CLEAR_H = 0.35;        // :76
TUNE(double, FLOOR_TOL, 1.2);       // :80 the ground near an act is the terrain within this of the act's floor, else that floor (floorAt)
constexpr double STAND_RISE = CLEAR_H, STAND_DROP = 0.6;   // :87 an onlooker's footing: its top surface at most this over / under the act's floor
TUNE(double, RANGE, 140);           // :78
constexpr double REPICK = 15;           // :79

// ---- tunables: look (:112..)
inline const int FRAMES[NKINDS] = {24, 64, 48, 2, 16, 48, 16};   // :113, in Kind order (mime, juggler, painter, statue, slackline, unicycle, crowd)
TUNE(int, CAP, 96);                                          // :114
constexpr double PLINTH[3] = {0.34, 0.27, 0.34};                 // :116
TUNE(double, EASEL_AT, 0.7);                                 // :117
TUNE(double, GALLERY_AT, 1.5);                               // :118
TUNE(double, SLACK_LEN, 6); TUNE(double, SLACK_H, 0.45); TUNE(double, SLACK_PACE, 0.45); TUNE(double, WALK_PACE, 1.3);   // :120
TUNE(double, UNI_WHEEL, 0.25); TUNE(double, UNI_TURNS, 2); TUNE(double, UNI_R, 3.2); TUNE(double, UNI_LEAN, 0.09);      // :122
TUNE(double, UNI_HUB, 0.78); TUNE(double, UNI_CRANK, 0.17);               // :124
TUNE(double, JUGGLE_RATE, 0.85); TUNE(double, JUGGLE_H, 0.6);             // :126
TUNE(double, BERET_UP, 0.2); TUNE(double, BERET_R, 0.12);                 // :128

// :130 palettes
inline const Rgb SKINS[6] = {{0.96, 0.8, 0.69}, {0.92, 0.72, 0.58}, {0.82, 0.6, 0.45}, {0.66, 0.45, 0.32}, {0.48, 0.32, 0.22}, {0.36, 0.23, 0.16}};
inline const Rgb HAIRS[6] = {{0.1, 0.08, 0.07}, {0.24, 0.16, 0.1}, {0.45, 0.32, 0.2}, {0.75, 0.6, 0.38}, {0.55, 0.25, 0.12}, {0.6, 0.6, 0.6}};
inline const Rgb TOPS[9] = {{0.12, 0.14, 0.22}, {0.1, 0.1, 0.11}, {0.62, 0.48, 0.32}, {0.45, 0.45, 0.47}, {0.92, 0.91, 0.88}, {0.55, 0.14, 0.14},
                            {0.2, 0.32, 0.5}, {0.3, 0.36, 0.26}, {0.78, 0.6, 0.5}};
inline const Rgb BOTTOMS[5] = {{0.16, 0.2, 0.32}, {0.1, 0.1, 0.12}, {0.5, 0.45, 0.38}, {0.28, 0.28, 0.3}, {0.2, 0.26, 0.42}};
inline const Rgb BRIGHT[6] = {{0.85, 0.15, 0.15}, {0.95, 0.75, 0.1}, {0.15, 0.45, 0.85}, {0.2, 0.65, 0.3}, {0.9, 0.45, 0.1}, {0.6, 0.2, 0.7}};
inline const Rgb METALS[5] = {{0.82, 0.66, 0.27}, {0.76, 0.78, 0.8}, {0.47, 0.34, 0.2}, {0.36, 0.56, 0.49}, {0.92, 0.91, 0.88}};   // gold, silver, bronze, verdigris, marble white
inline const Rgb SMOCKS[4] = {{0.85, 0.82, 0.74}, {0.25, 0.32, 0.5}, {0.5, 0.42, 0.32}, {0.12, 0.12, 0.13}};
inline const Rgb BERETS[3] = {{0.08, 0.08, 0.09}, {0.55, 0.1, 0.12}, {0.14, 0.18, 0.32}};
inline const Rgb CANVAS[5] = {{0.55, 0.7, 0.85}, {0.85, 0.7, 0.45}, {0.4, 0.6, 0.4}, {0.8, 0.5, 0.45}, {0.95, 0.92, 0.85}};
inline const Rgb BALLS[4] = {{0.95, 0.2, 0.15}, {0.95, 0.85, 0.15}, {0.15, 0.5, 0.95}, {0.95, 0.95, 0.95}};

constexpr double TAU = 3.141592653589793 * 2;   // :144
// :145 hash (Math.sin past the fast range: cafe_diners.hpp dinerSin)
inline double hash(double a, double b, double k) { return cafe_diners::hash(a, b, k); }
template <size_t N> inline const Rgb& pick(const Rgb (&list)[N], double h) { return list[cafe_diners::pickIndex(N, h)]; }   // :146

// :149 One act: where, the way it faces, and what it is.
struct Spot {
  double x = 0, y = 0, z = 0, yaw = 0; Act act = statue; std::string at; bool hasAt = false;
  double y0 = 0; bool hasY0 = false;   // the height it was placed at (standY); set when first cleared
  uint32_t drop = 0;                   // :131 bit i set: onlooker i has no footing (the stand test at clear())
  double reach = 0;                    // :132 how far its ground was probed (m), act and onlookers; 0 = not yet
};

// ---- the derived clips (:155..220): the avatarkit clip derivation of the acts' poses lives with the bake (avatarkit anim), not here.
// :222 CLIP per kind
inline const char* CLIP[NKINDS] = {"Act_Mime", "Act_Juggle", "Act_Paint", "Idle_Torch_Loop", "Act_Balance", "Act_Unicycle", "Idle_Loop"};

// :272 reachOf: the act's reach round its centre (m), its probe circle
inline double reachOf(Act act) { return act == unicycle ? UNI_R + 0.6 : act == slackline ? SLACK_LEN / 2 + 1 : 1.4; }
// :499 roomOf
inline double roomOf(Act act) { return act == unicycle ? UNI_R + 1.5 : act == slackline ? SLACK_LEN / 2 + 1.2 : 2.5; }

// ---- entertainer-spots.ts: the pitches
struct Hotspot { const char* name; double lat, lon; std::vector<Act> acts; double r; const char* way; };   // r 0 = unset (30); way null = none
inline const std::vector<Hotspot>& hotspotsOf(const std::string& region) {
  static const std::vector<Hotspot> paris = {
    {"Place du Tertre", 48.88650, 2.34075, {painter, painter, painter, painter, painter, mime}, 22, "Place du Tertre"},                                   // entertainer-spots.ts:15
    {"Sacré-Cœur parvis", 48.88630, 2.34300, {statue, juggler}, 25, "Parvis du Sacré-Cœur"},                                  // :16
    {"Piazza Beaubourg", 48.86060, 2.35170, {juggler, mime, statue, unicycle, painter}, 40, "Place Georges Pompidou"},                                    // :18
    {"Parvis du Trocadéro", 48.86210, 2.28810, {statue, juggler, mime, statue}, 40, "Parvis des Droits de l'Homme"},                               // :20
    {"Pont Saint-Louis", 48.85270, 2.35220, {juggler, unicycle}, 20, "Pont Saint-Louis"},                                                                 // :22
    {"Parvis Notre-Dame", 48.85320, 2.34840, {statue, mime, juggler}, 45, "Parvis Notre-Dame - Place Jean-Paul II"},                                      // :23
    {"Place Saint-Michel", 48.85330, 2.34390, {juggler, statue}, 25, "Place Saint-Michel"},                                                               // :24
    {"Cour Napoléon", 48.86100, 2.33560, {statue, mime, statue}, 50, nullptr},                                                                     // :25
    {"Pont des Arts", 48.85830, 2.33750, {painter, painter, juggler}, 25, "Pont des Arts"},                                                               // :26
    {"Champ de Mars", 48.85560, 2.29850, {slackline, slackline, unicycle, juggler}, 70, nullptr},                                                         // :27
    {"Place des Vosges", 48.85560, 2.36550, {painter, slackline}, 50, "Place des Vosges"},                                                                // :28
    {"Canal Saint-Martin", 48.87130, 2.36500, {slackline, juggler}, 40, nullptr},                                                                         // :29
    {"Parvis de la Défense", 48.89200, 2.23800, {statue, juggler, unicycle}, 60, nullptr},                                                         // :30
    {"Place de la Concorde", 48.86560, 2.32120, {statue, juggler}, 60, nullptr},                                                                          // :31
    {"Les Halles", 48.86200, 2.34550, {mime, juggler}, 40, nullptr},                                                                                      // :32
  };
  static const std::vector<Hotspot> sf = {
    {"Pier 39 entrance", 37.80850, -122.40980, {statue, juggler, statue, unicycle}, 35, nullptr},                                                         // :35
    {"Jefferson at Taylor", 37.80800, -122.41660, {statue, mime, painter}, 30, nullptr},                                                                  // :36
    {"Ghirardelli Square", 37.80590, -122.42270, {statue, painter}, 30, nullptr},                                                                         // :37
    {"Union Square", 37.78800, -122.40750, {statue, juggler, painter, mime}, 45, nullptr},                                                                // :38
    {"Powell turnaround", 37.78470, -122.40780, {mime, juggler, statue}, 30, "Hallidie Plaza"},                                                           // :39
    {"Ferry Building plaza", 37.79540, -122.39380, {juggler, unicycle, statue}, 45, nullptr},                                                             // :40
    {"Embarcadero Plaza", 37.79500, -122.39620, {unicycle, juggler, slackline}, 50, nullptr},                                                             // :41
    {"Dolores Park", 37.75960, -122.42690, {slackline, slackline, juggler, slackline}, 80, nullptr},                                                      // :42
    {"Washington Square", 37.80080, -122.41020, {slackline, painter}, 50, nullptr},                                                                       // :43
    {"Music Concourse", 37.77080, -122.46860, {juggler, unicycle, statue}, 50, nullptr},                                                                  // :44
    {"Palace of Fine Arts", 37.80290, -122.44840, {painter, painter}, 50, nullptr},                                                                       // :45
    {"Alamo Square", 37.77610, -122.43460, {painter, slackline}, 60, nullptr},                                                                            // :46
    {"Crissy Field", 37.80390, -122.46360, {slackline, unicycle}, 70, nullptr},                                                                           // :47
  };
  static const std::vector<Hotspot> none;
  return region == "paris" ? paris : region == "san-francisco" ? sf : none;
}
// :376 this.hot: the hotspots in local metres
struct Hot { std::string name; double x, z; std::vector<Act> acts; double r; std::string way; bool hasWay; };
inline std::vector<Hot> hotsFor(const std::string& region, const Projection& proj) {
  std::vector<Hot> out;
  for (const Hotspot& h : hotspotsOf(region)) {
    const Point p = proj.toLocal({h.lat, h.lon});
    out.push_back({h.name, p.x, p.z, h.acts, h.r != 0 ? h.r : 30, h.way ? h.way : "", h.way != nullptr});
  }
  return out;
}

// ---- placement (:493..)
struct Road { std::vector<double> pts; double half = 0; std::vector<double> heights; bool hasHeights = false; };
using Ring = std::vector<XZ>;
struct Poly { Ring ring; std::vector<Ring> holes; };

// :498 the distance from (x, z) to a road's carriageway edge (negative inside it)
inline double roadGap(const std::vector<Road>& roads, double x, double z) {
  double best = INFINITY;
  for (const Road& r : roads) {
    const std::vector<double>& p = r.pts;
    for (size_t i = 0; i + 3 < p.size(); i += 2) {
      const double ax = p[i], az = p[i + 1], ex = p[i + 2] - ax, ez = p[i + 3] - az, L = jsOr1(ex * ex + ez * ez);
      const double t = jsMax(0, jsMin(1, ((x - ax) * ex + (z - az) * ez) / L));
      best = jsMin(best, jsHypot({x - ax - ex * t, z - az - ez * t}) - r.half);
    }
  }
  return best;
}
// :510
inline double ringGap(const Ring& ring, double x, double z) {
  double d = INFINITY;
  for (size_t i = 0; i < ring.size(); i++) {
    const XZ& a = ring[i]; const XZ& b = ring[(i + 1) % ring.size()];
    const double ex = b.x - a.x, ez = b.z - a.z, L = jsOr1(ex * ex + ez * ez);
    const double t = jsMax(0, jsMin(1, ((x - a.x) * ex + (z - a.z) * ez) / L));
    d = jsMin(d, jsHypot({x - a.x - ex * t, z - a.z - ez * t}));
  }
  return d;
}
// park-planting.ts:330 inside
inline bool inside(const Ring& ring, double x, double z) {
  bool hit = false;
  for (size_t i = 0, j = ring.size() - 1; i < ring.size(); j = i++) {
    const XZ& a = ring[i]; const XZ& b = ring[j];
    if ((a.z > z) != (b.z > z) && x < ((b.x - a.x) * (z - a.z)) / (b.z - a.z) + a.x) hit = !hit;
  }
  return hit;
}
// :525 inPoly
inline bool inPoly(const Poly& p, double x, double z) {
  if (!inside(p.ring, x, z)) return false;
  for (const Ring& h : p.holes) if (inside(h, x, z)) return false;
  return true;
}

// :528 What a tile knows about its ground, for placing acts
struct Ground {
  std::vector<Road> roads, foot; std::vector<Poly> paved, green, water, other; std::vector<Ring> blds;
  std::vector<Road> decks;   // foot ways on bridges, with their deck heights
};
// :540 standY: a bridge foot way's deck height inside its width, else the terrain
using HeightFn = std::function<double(double, double)>;
inline double standY(const Ground& g, const HeightFn& heightAt, double x, double z) {
  for (const Road& r : g.decks) {
    const std::vector<double>& p = r.pts; const std::vector<double>& h = r.heights;
    for (size_t i = 0; i + 3 < p.size(); i += 2) {
      const double ax = p[i], az = p[i + 1], ex = p[i + 2] - ax, ez = p[i + 3] - az, L = jsOr1(ex * ex + ez * ez);
      const double t = jsMax(0, jsMin(1, ((x - ax) * ex + (z - az) * ez) / L));
      if (jsHypot({ax + ex * t - x, az + ez * t - z}) <= r.half) return h[i / 2] + (h[i / 2 + 1] - h[i / 2]) * t;
    }
  }
  return heightAt(x, z);
}
// :551 groundOf: the tile's `around` (the 3x3 block's edges, areas and buildings)
inline Ground groundOf(const std::vector<const PackedEdge*>& edges, const std::vector<const TileArea*>& areas, const std::vector<const PackedBuilding*>& buildings) {
  Ground g;
  for (const PackedEdge* e : edges) {
    if (e->tunnel) continue;
    Road r; r.pts = e->points; r.half = e->width / 2 + (e->foot ? e->walk : 0);
    (e->foot ? g.foot : g.roads).push_back(r);
    if (e->foot && e->bridge && e->heights && e->heights->size() * 2 == e->points.size()) { Road d = r; d.heights = *e->heights; d.hasHeights = true; g.decks.push_back(d); }
  }
  for (const TileArea* a : areas) {
    Poly r; r.ring = unpackPoints(a->ring);
    for (const Flat& h : a->holes) r.holes.push_back(unpackPoints(h));
    if (a->kind == "paved" && !a->parking) g.paved.push_back(r);
    else if (a->kind == "park" || a->kind == "grass") g.green.push_back(r);
    else if (a->kind == "water") g.water.push_back(r);
    else g.other.push_back(r);
  }
  for (const PackedBuilding* b : buildings) if ((b->minHeight ? *b->minHeight : 0) < 2) g.blds.push_back(unpackPoints(b->ring));
  return g;
}
// :572 why candidates failed (for `__entertainers().why`)
inline std::map<std::string, long>& WHY() { static std::map<std::string, long> w; return w; }
inline bool no(const char* k) { WHY()[k]++; return false; }
// :574 fits: can `act` stand at (x, z)?
inline bool fits(const Ground& g, Act act, double x, double z, bool loose = false) {
  const double room = roomOf(act);
  if (roadGap(g.roads, x, z) < ROAD_CLEAR + jsMax(room, act == painter ? 2 : CROWD_R1 - 1)) return no("road");
  const bool onFoot = roadGap(g.foot, x, z) < 0;
  if (!onFoot) for (const Poly& w : g.water) if (inPoly(w, x, z)) return no("water");
  bool onGreen = false; for (const Poly& r : g.green) if (inPoly(r, x, z)) { onGreen = true; break; }
  bool onPaved = onFoot; if (!onPaved) for (const Poly& r : g.paved) if (inPoly(r, x, z)) { onPaved = true; break; }
  if (onGreen && act != slackline && act != painter) return no("garden");
  bool bad;
  if (act == slackline) bad = !onGreen;
  else {
    bool otherIn = false; if (!onPaved && !(onGreen && act == painter) && loose && !onGreen) for (const Poly& r : g.other) if (inPoly(r, x, z)) { otherIn = true; break; }
    bad = !onPaved && !(onGreen && act == painter) && !(loose && !onGreen && !otherIn);
  }
  if (bad) return no(act == slackline ? "notgreen" : "notpaved");
  for (const Ring& b : g.blds) if (inside(b, x, z) || ringGap(b, x, z) < room + 0.5) return no("building");
  return true;
}
// :587 openYaw: the yaw facing the most open side
inline double openYaw(const Ground& g, double x, double z, double seed) {
  double best = seed * TAU, score = -INFINITY;
  for (int i = 0; i < 8; i++) {
    const double a = seed * TAU + (i / 8.0) * TAU, px = x + jsSin(a) * 6, pz = z + jsCos(a) * 6;
    double s = jsMin(12, roadGap(g.roads, px, pz));
    for (const Ring& b : g.blds) { if (inside(b, px, pz)) { s = -10; break; } s = jsMin(s, ringGap(b, px, pz)); }
    if (s > score + 0.5) { score = s; best = a; }
  }
  return best;
}

// :600 A paved piece's generic act spots (hashed on the spots themselves)
inline std::vector<Spot> squareSpots(const Ring& ring, const Ground& g, const std::string& region, const HeightFn& heightAt, const std::vector<Spot>& taken) {
  double area = 0, cx = 0, cz = 0;
  for (size_t i = 0; i < ring.size(); i++) {
    const XZ& a = ring[i]; const XZ& b = ring[(i + 1) % ring.size()];
    const double c = a.x * b.z - b.x * a.z;
    area += c; cx += (a.x + b.x) * c; cz += (a.z + b.z) * c;
  }
  area /= 2;
  if (std::fabs(area) < MIN_AREA) return {};
  cx /= 6 * area; cz /= 6 * area;
  area = std::fabs(area);
  for (const Poly& p : g.green) if (inPoly(p, cx, cz)) return {};
  const double want = jsMin(MAX_PER_PIECE, (hash(jsRound(cx), jsRound(cz), 11) < ACT_ODDS ? 1 : 0) + std::floor((area - MIN_AREA) / EXTRA_PER_M2));
  if (!want) return {};
  double x0 = INFINITY, z0 = INFINITY, x1 = -INFINITY, z1 = -INFINITY;
  for (const XZ& p : ring) { x0 = jsMin(x0, p.x); z0 = jsMin(z0, p.z); x1 = jsMax(x1, p.x); z1 = jsMax(z1, p.z); }
  const double* weights = weightsOf(region);
  double total = 0; for (int a = 0; a < NACTS; a++) total += weights[a];
  std::vector<Spot> out;
  struct Cand { double x, z, h; };
  std::vector<Cand> cands;
  for (double x = std::ceil(x0 / 2) * 2; x <= x1; x += 2) for (double z = std::ceil(z0 / 2) * 2; z <= z1; z += 2) cands.push_back({x, z, hash(x, z, 13)});
  std::stable_sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) { return a.h - b.h < 0; });
  for (const Cand& c : cands) {
    if ((double)out.size() >= want) break;
    if (!inside(ring, c.x, c.z) || ringGap(ring, c.x, c.z) < INSET) continue;
    bool near = false;
    for (const Spot& o : out) if (jsHypot({o.x - c.x, o.z - c.z}) < SPACING) { near = true; break; }
    if (!near) for (const Spot& o : taken) if (jsHypot({o.x - c.x, o.z - c.z}) < SPACING) { near = true; break; }
    if (near) continue;
    double r = hash(c.x, c.z, 17) * total; Act act = statue;
    for (int a = 0; a < NACTS; a++) { r -= weights[a]; if (r <= 0) { act = (Act)a; break; } }
    if (!fits(g, act, c.x, c.z)) { if (act == statue || !fits(g, statue, c.x, c.z)) continue; act = statue; }
    Spot s; s.x = c.x; s.y = standY(g, heightAt, c.x, c.z); s.z = c.z; s.yaw = openYaw(g, c.x, c.z, hash(c.x, c.z, 19)); s.act = act;
    out.push_back(s);
  }
  return out;
}

// :632 A hotspot's acts: each the nearest lattice point to the spot's centre that fits it and keeps its distance from the others
inline std::vector<Spot> hotspotSpots(const std::string& name, double cx, double cz, const std::vector<Act>& acts, double r, const Ground& g, const HeightFn& heightAt) {
  struct Cand { double x, z, d; };
  std::vector<Cand> cands;
  for (double dx = -r; dx <= r; dx += HOT_STEP) for (double dz = -r; dz <= r; dz += HOT_STEP) {
    const double d = jsHypot({dx, dz});
    if (d <= r) cands.push_back({jsRound((cx + dx) * 2) / 2, jsRound((cz + dz) * 2) / 2, d + hash(cx + dx, cz + dz, 23) * 3});
  }
  std::stable_sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) { return a.d - b.d < 0; });
  std::vector<Spot> out;
  for (Act act : acts) {
    const double gap = act == painter ? 4.5 : HOT_SPACING;
    auto ok = [&](const Cand& c, bool loose) -> bool {
      for (const Spot& o : out) if (!(jsHypot({o.x - c.x, o.z - c.z}) >= (o.act == painter && act == painter ? gap : jsMax(gap, roomOf(o.act) + roomOf(act))))) return false;
      return fits(g, act, c.x, c.z, loose);
    };
    const Cand* found = nullptr;
    for (const Cand& c : cands) if (ok(c, false)) { found = &c; break; }
    if (!found) for (const Cand& c : cands) if (ok(c, true)) { found = &c; break; }
    if (!found) continue;
    Spot s; s.x = found->x; s.y = standY(g, heightAt, found->x, found->z); s.z = found->z; s.yaw = openYaw(g, found->x, found->z, hash(found->x, found->z, 29));
    s.act = act; s.at = name; s.hasAt = true;
    out.push_back(s);
  }
  return out;
}

// :779 the layer's build: a tile's hotspots and big paved squares give its acts (the 3x3 block the TS `near.around` holds)
struct Around { std::vector<const PackedEdge*> edges; std::vector<const TileArea*> areas; std::vector<const PackedBuilding*> buildings; };
inline Around aroundOf(const TileMap& tiles, const Near& near) {
  Around a; a.edges = near.edges; a.buildings = near.buildings;
  const auto [txd, tzd] = keyTile(near.key);
  for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) {
    auto t = tiles.find(tileKeyStr(txd + dx, tzd + dz));
    if (t == tiles.end()) continue;
    for (const TileArea& ar : t->second.areas) a.areas.push_back(&ar);
  }
  return a;
}
struct Rect { double x0, z0, x1, z1; };
inline std::vector<Spot> layerBuild(const Near& near, const Around& around, const Rect& rect, const std::vector<Hot>& hot, const std::string& region, const HeightFn& heightAt) {
  const Ground g = groundOf(around.edges, around.areas, around.buildings);
  std::vector<Spot> spots;
  for (const Hot& h : hot) {
    if (h.x < rect.x0 || h.x >= rect.x1 || h.z < rect.z0 || h.z >= rect.z1) continue;
    double cx = h.x, cz = h.z;
    std::vector<const PackedEdge*> ways;
    if (h.hasWay) for (const PackedEdge* e : around.edges) if (e->name && *e->name == h.way) ways.push_back(e);
    if (!ways.empty()) {
      double sx = 0, sz = 0, n = 0;
      for (const PackedEdge* e : ways) for (size_t i = 0; i + 1 < e->points.size(); i += 2) { sx += e->points[i]; sz += e->points[i + 1]; n++; }
      if (n != 0 && jsHypot({sx / n - h.x, sz / n - h.z}) < 300) { cx = sx / n; cz = sz / n; }
    }
    const std::vector<Spot> hs = hotspotSpots(h.name, cx, cz, h.acts, h.r, g, heightAt);
    spots.insert(spots.end(), hs.begin(), hs.end());
  }
  for (const TileArea& a : near.tile->areas) {
    if (a.kind != "paved" || a.parking) continue;
    const std::vector<Spot> ss = squareSpots(unpackPoints(a.ring), g, region, heightAt, spots);
    spots.insert(spots.end(), ss.begin(), ss.end());
  }
  return spots;
}


// ---- the prop meshes (:306 propMeshes, :367 frameMesh)
inline const Rgb WOOD = {0.42, 0.28, 0.16}, DARK = {0.12, 0.11, 0.1}, STEEL = {0.6, 0.61, 0.63}, FLAME = {1, 0.72, 0.25};   // :304
enum Prop { P_PLINTH = 0, P_EASEL, P_GALLERY, P_HAT, P_BALL, P_SLACK, P_WHEEL, P_BERET, P_TORCH, NPROPS };
inline const char* propName(int p) { static const char* n[NPROPS] = {"plinth", "easel", "gallery", "hat", "ball", "slack", "wheel", "beret", "torch"}; return n[p]; }
struct Props { MeshBuilder m[NPROPS]; };
inline Props propMeshes() {
  Props P;
  const Rgb W1 = {1, 1, 1};
  // :308 a plinth draped in cloth to the ground (recoloured), a darker top board
  MeshBuilder& plinth = P.m[P_PLINTH];
  box(plinth, 0, PLINTH[1], 0, PLINTH[0], PLINTH[1], PLINTH[2], W1, BODY);
  box(plinth, 0, 0.03, 0, PLINTH[0] + 0.04, 0.03, PLINTH[2] + 0.04, W1, BODY);
  // :312 the easel in its own frame, the painter at -z
  MeshBuilder& easel = P.m[P_EASEL];
  strut(easel, {-0.28, 0, 0.1}, {0, 1.65, 0}, 0.03, 0.03, WOOD);
  strut(easel, {0.28, 0, 0.1}, {0, 1.65, 0}, 0.03, 0.03, WOOD);
  strut(easel, {0, 0, 0.5}, {0, 1.5, 0.03}, 0.03, 0.03, WOOD);
  box(easel, 0, 0.8, -0.03, 0.32, 0.02, 0.05, WOOD, FIXED);
  box(easel, 0, 1.14, -0.04, 0.3, 0.33, 0.015, W1, BODY);
  box(easel, 0, 1.14, -0.025, 0.31, 0.34, 0.008, {0.95, 0.94, 0.9}, FIXED);
  box(easel, 0.35, 0.08, -0.25, 0.18, 0.08, 0.12, WOOD, FIXED);
  // :321 canvases for sale: three on a folding stand facing +z
  MeshBuilder& gallery = P.m[P_GALLERY];
  strut(gallery, {-0.55, 0, -0.3}, {-0.55, 1.4, 0}, 0.03, 0.03, WOOD);
  strut(gallery, {0.55, 0, -0.3}, {0.55, 1.4, 0}, 0.03, 0.03, WOOD);
  box(gallery, 0, 0.55, 0.0, 0.58, 0.02, 0.06, WOOD, FIXED);
  struct Art { double x, y, hx, hy; Rgb c1, c2; };
  const Art art[3] = {{-0.28, 0.85, 0.24, 0.3, {0.25, 0.45, 0.7}, {0.95, 0.85, 0.5}}, {0.27, 0.82, 0.27, 0.27, {0.85, 0.55, 0.3}, {0.3, 0.5, 0.3}},
                      {0, 1.3, 0.34, 0.2, {0.55, 0.75, 0.85}, {0.9, 0.9, 0.85}}};
  for (const Art& a : art) {
    box(gallery, a.x, a.y, 0.02, a.hx + 0.025, a.hy + 0.025, 0.012, {0.55, 0.42, 0.2}, FIXED);
    box(gallery, a.x, a.y + a.hy * 0.35, 0.035, a.hx, a.hy * 0.65, 0.006, a.c1, FIXED);
    box(gallery, a.x, a.y - a.hy * 0.65, 0.035, a.hx, a.hy * 0.35, 0.006, a.c2, FIXED);
    box(gallery, a.x + a.hx * 0.3, a.y + a.hy * 0.4, 0.04, a.hx * 0.18, a.hy * 0.18, 0.004, {0.97, 0.9, 0.55}, FIXED);
  }
  // :333 a hat upturned on the ground with a few coins in it
  MeshBuilder& hat = P.m[P_HAT];
  wheel(hat, 0, 0, 0, 0.13, 0.05, DARK, 12);
  wheel(hat, 0.051, 0, 0, 0.1, 0.002, {0.3, 0.09, 0.1}, 10);
  box(hat, 0.055, 0.02, 0.03, 0.004, 0.012, 0.012, {0.9, 0.78, 0.35}, FIXED);
  box(hat, 0.055, -0.03, -0.01, 0.004, 0.012, 0.012, {0.8, 0.8, 0.82}, FIXED);
  wheel(hat, -0.04, 0, 0, 0.2, 0.012, DARK, 14);
  // :339
  MeshBuilder& ball = P.m[P_BALL];
  box(ball, 0, 0, 0, 0.05, 0.05, 0.05, W1, BODY); box(ball, 0, 0, 0, 0.065, 0.035, 0.035, W1, BODY); box(ball, 0, 0, 0, 0.035, 0.065, 0.035, W1, BODY); box(ball, 0, 0, 0, 0.035, 0.035, 0.065, W1, BODY);
  // :340
  MeshBuilder& slack = P.m[P_SLACK];
  for (double s : {-1.0, 1.0}) {
    strut(slack, {0, 0, s * SLACK_LEN / 2}, {0, SLACK_H + 0.2, s * SLACK_LEN / 2}, 0.08, 0.08, DARK);
    strut(slack, {0, SLACK_H + 0.15, s * SLACK_LEN / 2}, {0, 0, s * (SLACK_LEN / 2 + 1)}, 0.02, 0.02, STEEL);
  }
  strut(slack, {0, SLACK_H, -SLACK_LEN / 2}, {0, SLACK_H, SLACK_LEN / 2}, 0.05, 0.015, {0.95, 0.5, 0.1});
  // :346 the wheel, unit radius about x: tyre, rim and spokes (scaled to UNI_WHEEL)
  MeshBuilder& w = P.m[P_WHEEL];
  wheel(w, 0, 0, 0, 1, 0.1, DARK, 20);
  wheel(w, 0, 0, 0, 0.86, 0.11, STEEL, 20);
  for (int i = 0; i < 6; i++) { const double a = (i / 6.0) * 3.141592653589793; box(w, 0, 0, 0, 0.02, jsCos(a) * 0.85 + 0.02, jsSin(a) * 0.85 + 0.02, STEEL, FIXED); }
  wheel(w, 0, 0, 0, 0.16, 0.16, STEEL, 10);
  // :353 a beret, axis along x (laid flat by its instance), recoloured
  MeshBuilder& beret = P.m[P_BERET];
  wheel(beret, 0, 0, 0, BERET_R, 0.03, W1, 12); box(beret, 0.035, 0, 0, 0.01, 0.015, 0.015, W1, BODY);
  // :354 a torch held up: a handle from the hand, a cup and a flame
  MeshBuilder& torch = P.m[P_TORCH];
  strut(torch, {0, -0.12, 0}, {0, 0.22, 0}, 0.035, 0.035, W1, BODY);
  box(torch, 0, 0.27, 0, 0.06, 0.05, 0.06, W1, BODY);
  box(torch, 0, 0.38, 0, 0.04, 0.07, 0.04, FLAME, FIXED);
  return P;
}
// :367 The unicycle's fork, seat post and saddle for one body: hub at the origin, the saddle under its hips
inline MeshBuilder frameMesh(double saddleY, double saddleZ) {
  MeshBuilder o;
  const Rgb W1 = {1, 1, 1};
  const double crown = UNI_WHEEL + 0.06;
  for (double s : {-1.0, 1.0}) strut(o, {s * 0.07, 0, 0}, {s * 0.06, crown, 0}, 0.025, 0.025, W1, BODY);
  box(o, 0, crown, 0, 0.08, 0.02, 0.025, W1, BODY);
  strut(o, {0, crown, 0}, {0, saddleY - 0.04, saddleZ}, 0.03, 0.03, STEEL);
  box(o, 0, saddleY - 0.02, saddleZ, 0.06, 0.025, 0.13, DARK, FIXED);
  for (double s : {-1.0, 1.0}) { strut(o, {s * 0.09, 0, 0}, {s * 0.09, -0.15 * s, 0}, 0.02, 0.02, STEEL); box(o, s * 0.13, -0.15 * s, 0, 0.04, 0.012, 0.05, DARK, FIXED); }
  return o;
}

// ---- Babylon's Matrix as the TS draws with it: a Float32Array of 16 (row-vector convention), results of double arithmetic stored as float
using Mat = std::array<float, 16>;
struct Quat { double x, y, z, w; };
// math.vector.pure.js Quaternion.RotationYawPitchRollToRef
inline Quat quatYPR(double yaw, double pitch, double roll) {
  const double halfRoll = roll * 0.5, halfPitch = pitch * 0.5, halfYaw = yaw * 0.5;
  const double sinRoll = jsSin(halfRoll), cosRoll = jsCos(halfRoll), sinPitch = jsSin(halfPitch), cosPitch = jsCos(halfPitch), sinYaw = jsSin(halfYaw), cosYaw = jsCos(halfYaw);
  return {cosYaw * sinPitch * cosRoll + sinYaw * cosPitch * sinRoll, sinYaw * cosPitch * cosRoll - cosYaw * sinPitch * sinRoll,
          cosYaw * cosPitch * sinRoll - sinYaw * sinPitch * cosRoll, cosYaw * cosPitch * cosRoll + sinYaw * sinPitch * sinRoll};
}
// Matrix.ComposeToRef with unit scale
inline Mat composeToRef(const Quat& q, double tx, double ty, double tz) {
  const double x = q.x, y = q.y, z = q.z, w = q.w;
  const double x2 = x + x, y2 = y + y, z2 = z + z;
  const double xx = x * x2, xy = x * y2, xz = x * z2, yy = y * y2, yz = y * z2, zz = z * z2, wx = w * x2, wy = w * y2, wz = w * z2;
  const double sx = 1, sy = 1, sz = 1;
  return {(float)((1 - (yy + zz)) * sx), (float)((xy + wz) * sx), (float)((xz - wy) * sx), 0, (float)((xy - wz) * sy), (float)((1 - (xx + zz)) * sy), (float)((yz + wx) * sy), 0,
          (float)((xz + wy) * sz), (float)((yz - wx) * sz), (float)((1 - (xx + yy)) * sz), 0, (float)tx, (float)ty, (float)tz, 1};
}
inline Mat scalingM(double x, double y, double z) { return {(float)x, 0, 0, 0, 0, (float)y, 0, 0, 0, 0, (float)z, 0, 0, 0, 0, 1}; }
inline Mat rotationXM(double angle) { const double s = jsSin(angle), c = jsCos(angle); return {1, 0, 0, 0, 0, (float)c, (float)s, 0, 0, (float)-s, (float)c, 0, 0, 0, 0, 1}; }
inline Mat translationM(double x, double y, double z) { return {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, (float)x, (float)y, (float)z, 1}; }
// MultiplyMatricesToArray: a * b
inline Mat mulM(const Mat& a, const Mat& b) {
  Mat r;
  for (int row = 0; row < 4; row++) for (int col = 0; col < 4; col++)
    r[row * 4 + col] = (float)((double)a[row * 4] * (double)b[col] + (double)a[row * 4 + 1] * (double)b[4 + col] + (double)a[row * 4 + 2] * (double)b[8 + col] + (double)a[row * 4 + 3] * (double)b[12 + col]);
  return r;
}

// ---- the onlookers (:137 crowdCount, :142 crowdAt, :168 standsOn)
inline int crowdCount(const Spot& s) {
  const double c0 = CROWD[s.act][0], c1 = CROWD[s.act][1];
  return (int)(c0 + std::floor(hash(s.x, s.z, 20) * (c1 - c0 + 1)));
}
struct CrowdPt { double px, pz, tx, tz; };
inline CrowdPt crowdAt(const Spot& s, int i, double n) {
  auto h = [&](double k) { return hash(s.x, s.z, k); };
  const double fx = jsSin(s.yaw), fz = jsCos(s.yaw);
  auto world = [&](double lx, double lz) { const double c = jsCos(s.yaw), sn = jsSin(s.yaw); return std::array<double, 2>{s.x + lx * c + lz * sn, s.z - lx * sn + lz * c}; };
  double px, pz, tx = s.x, tz = s.z;
  if (s.act == unicycle) {
    const double a = s.yaw + (i / n) * TAU + h(40 + i) * 0.6, rr = UNI_R + 1.4 + h(30 + i) * 0.8;
    px = s.x + jsSin(a) * rr; pz = s.z + jsCos(a) * rr;
  } else if (s.act == slackline) {
    const double along = (h(60 + i) - 0.5) * SLACK_LEN * 0.8, side = i % 2 ? 1 : -1, off = 2 + h(30 + i);
    tx = s.x + fx * along; tz = s.z + fz * along;
    px = tx + fz * side * off; pz = tz - fx * side * off;
  } else if (s.act == painter) {
    const double side = i % 2 ? 1 : -1;
    const auto p = world(side * (0.9 + h(30 + i) * 0.5), -1.2 - h(50 + i) * 0.6); px = p[0]; pz = p[1];
    const auto q = world(0, EASEL_AT); tx = q[0]; tz = q[1];
  } else {
    const double da = (h(50 + i) * 2 - 1) * CROWD_ARC, rr = CROWD_R0 + h(30 + i) * (CROWD_R1 - CROWD_R0);
    px = s.x + jsSin(s.yaw + da) * rr; pz = s.z + jsCos(s.yaw + da) * rr;
  }
  return {px, pz, tx, tz};
}
/** can an onlooker stand where the top surface is `top` (NaN: none met) over terrain `ground`, on an act floored at `floor`? */
inline bool standsOn(double floor, double top, double ground) {
  return std::isnan(top) ? std::fabs(ground - floor) < FLOOR_TOL : (top < floor + STAND_RISE && top > floor - STAND_DROP);
}

// ---- the clear-ground check (:861 clear): nothing standing on the act's ground
// The TS rays the scene's own meshes (pickWithRay-equivalent vertical rays, nine per act: the centre and eight round the act's reach). The caller owns the meshes;
// here is the verdict. `topAt(x, z, lo, hi)`: the highest surface of any drawn mesh at (x, z) with lo < y <= hi (the ray starts at hi, 60 m long), NaN when none.
// `prepare(x, z, reach)` is called once before the probes (a place to cull the meshes to the act's disc; may be empty).
struct ClearResult { bool ok = true; double floor = 0; std::array<double, 9> tops{}; uint32_t drop = 0; };
using TopFn = std::function<double(double x, double z, double lo, double hi)>;
using PrepareFn = std::function<void(double x, double z, double reach)>;
TUNE(double, CLEAR_RAY_UP, 30); TUNE(double, CLEAR_RAY_LEN, 60); TUNE(double, CLEAR_CUT, 3); TUNE(double, CLEAR_RISE, 12);   // :866 ground + 30; Ray(..., 60); :896 ground - 3; :920 floor - y0 < 12
inline ClearResult clear(Spot& s, const HeightFn& heightAt, const PrepareFn& prepare, const TopFn& topAt) {
  const double reach = reachOf(s.act);
  std::array<std::array<double, 2>, 9> pts; pts[0] = {0, 0};   // :862
  for (int i = 0; i < 8; i++) pts[i + 1] = {jsSin((i / 8.0) * TAU) * reach, jsCos((i / 8.0) * TAU) * reach};
  // :903 the onlookers' own spots, probed like the act's (after the nine; they only decide who is drawn, never the act's verdict)
  const int nc = crowdCount(s);
  std::vector<CrowdPt> cp; double far = reach;
  for (int i = 0; i < nc; i++) { cp.push_back(crowdAt(s, i, nc)); far = jsMax(far, std::hypot(cp.back().px - s.x, cp.back().pz - s.z)); }
  s.reach = far;
  if (prepare) prepare(s.x, s.z, far);
  ClearResult r;
  // :898 the top of whatever the ray meets (none met, or under the cut: unknown, NaN: under a bridge deck or a model's plate the terrain is not what is drawn there)
  for (int k = 0; k < 9; k++) {
    const double x = s.x + pts[k][0], z = s.z + pts[k][1], ground = heightAt(x, z), oy = ground + CLEAR_RAY_UP;
    const double y = topAt(x, z, oy - CLEAR_RAY_LEN, oy);
    r.tops[k] = y > ground - CLEAR_CUT ? y : NAN;
  }
  // :917 the act stands on what is at its centre; nothing round it may stick up over that (a step down is fine); no mesh met: the height it was placed at
  if (!s.hasY0) { s.y0 = s.y; s.hasY0 = true; }
  r.floor = std::isnan(r.tops[0]) ? s.y0 : r.tops[0];
  r.ok = r.floor - s.y0 < CLEAR_RISE;
  for (double y : r.tops) if (!std::isnan(y) && !(y < r.floor + CLEAR_H)) r.ok = false;
  if (r.ok) {   // :921
    s.y = r.floor;
    uint32_t drop = 0;
    for (int i = 0; i < nc; i++) {
      const double x = cp[i].px, z = cp[i].pz, ground = heightAt(x, z), oy = ground + CLEAR_RAY_UP;
      const double y = topAt(x, z, oy - CLEAR_RAY_LEN, oy), top = y > ground - CLEAR_CUT ? y : NAN;
      if (!standsOn(r.floor, top, ground)) drop |= 1u << i;
    }
    s.drop = r.drop = drop;
  }
  return r;
}

// ---- update()'s per-act layout (:1003..1135)
/** one baked body's measured points (Variant: lift, head, hands, hub, hips; fps, frames), in its own frame after `lift` */
struct Measure { double lift = 0; V3 head{}, handR{}, handL{}, hub{}, hips{}; double fps = 1, frames = 1; };
struct LookC { Rgb skin, top, bottom, hair; };
struct Event {
  std::string what;          // 'body:<kind>', or the prop's name ('uniframe' for the unicycle's fork)
  Mat m{};
  double offset = 0, speed = 0; LookC look{};   // bodies
  Rgb colour{};                                  // props
};
/** the clock-dependent draw of every act in `near`; `meas` indexed by Kind (K_CROWD last) */
/** :1203 does onlooker i (standing at px, pz) have footing? the runtime reads Spot::drop (the tile build's probe), the golden drives a fake probe */
using StandFn = std::function<bool(const Spot& s, int i, double px, double pz)>;
inline bool standsFromDrop(const Spot& s, int i, double, double) { return !((s.drop >> i) & 1u); }
inline void layout(const std::vector<Spot>& near, double t, const Measure* meas, const HeightFn& heightAt, const StandFn& stands, std::vector<Event>& out) {
  constexpr double PI = 3.141592653589793;
  auto place = [](double x, double y, double z, double yaw, double pitch = 0, double roll = 0) -> Mat { return composeToRef(quatYPR(yaw, pitch, roll), x, y, z); };   // :1049
  for (const Spot& s : near) {
    auto h = [&](double k) { return hash(s.x, s.z, k); };
    // :1054 a point in an act's own frame (x right, z forward) to the world
    auto world = [&](double lx, double ly, double lz, double base) -> V3 {
      const double c = jsCos(s.yaw), sn = jsSin(s.yaw);
      return {s.x + lx * c + lz * sn, base + ly, s.z - lx * sn + lz * c};
    };
    auto floorAt = [&](double x, double z) { const double g = heightAt(x, z); return std::fabs(g - s.y) < FLOOR_TOL ? g : s.y; };   // :903
    auto body = [&](const char* kind, const Mat& m, double offset, double speed, const LookC& look) { Event e; e.what = std::string("body:") + kind; e.m = m; e.offset = offset; e.speed = speed; e.look = look; out.push_back(e); };
    auto prop = [&](const char* name, const Mat& m, const Rgb& c) { Event e; e.what = name; e.m = m; e.colour = c; out.push_back(e); };
    const Measure& v = meas[s.act];
    const double fx = jsSin(s.yaw), fz = jsCos(s.yaw);
    const double lift = v.lift;
    LookC look = {pick(SKINS, h(3)), pick(BRIGHT, h(4)), pick(BOTTOMS, h(5)), pick(HAIRS, h(6))};
    bool hasHat = true; double hatA = 0, hatB = 1.15;
    auto beret = [&](const Rgb& c, double base) { const V3 b = world(v.head[0], v.head[1] + BERET_UP, v.head[2], base); prop("beret", place(b[0], b[1], b[2], s.yaw, 0.25, PI / 2), c); };
    if (s.act == mime) {
      const bool striped = h(4) < 0.5;
      look = {{0.97, 0.96, 0.95}, striped ? Rgb{0.93, 0.93, 0.9} : Rgb{0.07, 0.07, 0.08}, {0.06, 0.06, 0.07}, {0.06, 0.06, 0.06}};
      body("mime", place(s.x, s.y + lift, s.z, s.yaw), h(7), 1, look);
      beret({0.06, 0.06, 0.07}, s.y);
    } else if (s.act == statue) {
      const Rgb c = pick(METALS, h(4));
      look = {c, c, c, c};
      prop("plinth", place(s.x, s.y, s.z, s.yaw), {c[0] * 0.8, c[1] * 0.8, c[2] * 0.8});
      const double base = s.y + PLINTH[1] * 2;
      body("statue", place(s.x, base + lift, s.z, s.yaw), 0, 1, look);
      const V3& hand = v.handR[1] > v.handL[1] ? v.handR : v.handL;
      const V3 tp = world(hand[0], hand[1], hand[2], base);
      prop("torch", place(tp[0], tp[1], tp[2], s.yaw), c);
      hatB = 1.25;
    } else if (s.act == painter) {
      look.top = pick(SMOCKS, h(4));
      body("painter", place(s.x, s.y + lift, s.z, s.yaw), h(7), 1, look);
      beret(pick(BERETS, h(13)), s.y);
      prop("easel", place(s.x + fx * EASEL_AT, s.y, s.z + fz * EASEL_AT, s.yaw), pick(CANVAS, h(8)));
      const double side = h(14) < 0.5 ? 1 : -1;
      const V3 g = world(side * GALLERY_AT, 0, 0.3, s.y);
      prop("gallery", place(g[0], floorAt(g[0], g[2]), g[2], s.yaw - side * 0.45), DARK);
      hasHat = false;
    } else if (s.act == juggler) {
      body("juggler", place(s.x, s.y + lift, s.z, s.yaw), h(7), 1, look);
      const double hy = (v.handR[1] + v.handL[1]) / 2 + 0.06, hz = (v.handR[2] + v.handL[2]) / 2 + 0.08;
      const double xr = v.handR[0], xl = v.handL[0];
      for (int b = 0; b < 3; b++) {
        const double ph = t * JUGGLE_RATE * 3 + b * (2.0 / 3) + h(9) * 3;
        const double k = std::floor(ph), u = ph - k; const bool fromR = std::fmod(k, 2.0) == 0;
        const double air = jsMin(1, u / 0.78);
        const double lat = fromR ? xr + (xl - xr) * air : xl + (xr - xl) * air;
        const V3 bp = world(lat * 0.9, hy + 4 * JUGGLE_H * air * (1 - air), hz, s.y);
        prop("ball", place(bp[0], bp[1], bp[2], t * 3 + b), BALLS[((int)(b + std::floor(h(10) * 4))) % 4]);
      }
    } else if (s.act == slackline) {
      prop("slack", place(s.x, s.y, s.z, s.yaw), DARK);
      const double run = SLACK_LEN - 1.2, per = run / SLACK_PACE;
      const double ph = std::fmod(t + h(7) * 2 * per, 2 * per); const bool outward = ph < per;
      const double along = (outward ? ph / per : 2 - ph / per) * run - run / 2;
      const double yaw = outward ? s.yaw : s.yaw + PI;
      body("slackline", place(s.x + fx * along, s.y + SLACK_H + lift, s.z + fz * along, yaw, 0, jsSin(t * 2.3 + h(8) * 6) * 0.05), h(8), SLACK_PACE / WALK_PACE, look);
      hatA = 1.6; hatB = 0;
    } else {   // unicycle
      const double dir = h(9) < 0.5 ? 1 : -1;
      const double speed = (TAU * UNI_WHEEL * UNI_TURNS * v.fps) / v.frames;
      const double a = s.yaw + dir * (t * speed) / UNI_R;
      const double cx = s.x + jsSin(a) * UNI_R, cz = s.z + jsCos(a) * UNI_R;
      const double heading = a + dir * PI / 2;
      const double y = floorAt(cx, cz);
      const Mat hub = place(cx, y + UNI_WHEEL, cz, heading, 0, -dir * UNI_LEAN);
      Mat tmp = translationM(0, -(v.hub[1] - v.lift), -v.hub[2]);
      Mat m = mulM(tmp, hub);
      body("unicycle", m, 0, 1, look);
      prop("uniframe", hub, pick(BRIGHT, h(15)));
      const double spin = ((t * v.fps) / v.frames) * TAU * UNI_TURNS;
      m = scalingM(UNI_WHEEL, UNI_WHEEL, UNI_WHEEL);
      const Mat r = rotationXM(spin);
      tmp = mulM(m, r);
      m = mulM(tmp, hub);
      prop("wheel", m, DARK);
      hatA = UNI_R + 0.8; hatB = 0;
    }
    if (hasHat) {
      const V3 hp = world(hatA, 0, hatB, s.y);
      prop("hat", place(hp[0], floorAt(hp[0], hp[2]) + 0.05, hp[2], s.yaw, 0, PI / 2), DARK);
    }
    // :1119 the onlookers
    const double n = crowdCount(s);
    const double lift0 = meas[K_CROWD].lift;
    for (int i = 0; i < (int)n; i++) {
      const CrowdPt c = crowdAt(s, i, n);
      const double px = c.px, pz = c.pz, tx = c.tx, tz = c.tz;
      if (!stands(s, i, px, pz)) continue;
      const double face = jsAtan2(tx - px, tz - pz) + (h(70 + i) - 0.5) * 0.4;
      const LookC who = {pick(SKINS, h(80 + i)), pick(TOPS, h(90 + i)), pick(BOTTOMS, h(100 + i)), pick(HAIRS, h(110 + i))};
      body("crowd", place(px, floorAt(px, pz) + lift0, pz, face), h(120 + i), 1, who);
    }
  }
}

}  // namespace street_entertainers
}  // namespace geo
