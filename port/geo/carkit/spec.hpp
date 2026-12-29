// carkit/spec.hpp — assetkit/carkit/src/spec.ts: what a vehicle IS (archetype ranges, palette, randomSpec, applyLivery, sanitize, shapeKey).
// Same names as the TS. Strings stay strings (archetype, tail, sideGlass, livery) so every comparison reads like the original.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../jsnum.hpp"
#include "../words/thing_words.hpp"

namespace geo {
namespace carkit {

using Rgb = std::array<double, 3>;  // spec.ts:15

// spec.ts:16  ARCHETYPES (the order matters: randomSpec seeds with the index)
inline const std::vector<std::string>& ARCHETYPES() {
  static const std::vector<std::string> a = {"hatchback", "sedan", "coupe", "suv", "pickup", "minivan", "van", "boxtruck", "bus", "schoolbus",
                                             "firetruck", "boxambulance", "postvan", "truckus", "trucheu", "stepvan", "convertible", "smart"};
  return a;
}
inline int archetypeIndex(const std::string& a) {  // ARCHETYPES.indexOf
  const auto& v = ARCHETYPES();
  for (size_t i = 0; i < v.size(); i++) if (v[i] == a) return (int)i;
  return -1;
}
// spec.ts:38
inline const std::vector<std::string>& LIVERIES() {
  static const std::vector<std::string> a = {"none", "taxi", "taxi-dark", "police", "police-fr", "ambulance", "ambulance-fr", "fire",
                                             "mail", "mail-fr", "delivery", "transit", "ratp"};
  return a;
}

// spec.ts:47  (Tail: notch hatch fast box bed cargo; SideGlass: full front none; Livery: LIVERIES)
struct CarSpec {
  std::string archetype;
  double length = 0, width = 0, height = 0, wheelbase = 0, frontOverhang = 0, wheelRadius = 0, wheelWidth = 0, clearance = 0;
  double noseHeight = 0, beltHeight = 0, hoodLength = 0, windscreenRake = 0, cabinLength = 0, rearRake = 0;
  std::string tail;
  double deckHeight = 0, tumblehome = 0, sideWindows = 0;
  std::string sideGlass;
  Rgb paint{}, paint2{};
  std::string livery = "none";
  std::optional<std::string> text;  // `text?: string`
  double seed = 0;
};

struct Range { double a, b; };  // spec.ts:98 type Range
struct ArchetypeDef {  // spec.ts:99
  const char* tail;
  const char* sideGlass;
  Range length, width, height;
  Range wheelbaseF, frontOverhangF, hoodF, cabinF;
  Range wheelRadius, wheelWidth, clearance;
  Range noseF, beltF, deckF;
  Range windscreenRake, rearRake, tumblehome;
  Range sideWindows;
  double twoTone;
};

// spec.ts:110  ARCHETYPE_DEFS (keyed by archetype name; look up with archetypeDef)
inline const ArchetypeDef& archetypeDef(const std::string& name) {
  static const std::vector<std::pair<std::string, ArchetypeDef>> defs = {
      {"convertible", {"notch", "full", {4.0, 4.55}, {1.74, 1.86}, {1.2, 1.3}, {0.58, 0.62}, {0.17, 0.19}, {0.3, 0.34}, {0.2, 0.25},
                       {0.32, 0.35}, {0.22, 0.25}, {0.11, 0.13}, {0.48, 0.52}, {0.62, 0.66}, {0.63, 0.67}, {0.42, 0.5}, {0.18, 0.26},
                       {0.04, 0.06}, {1, 1}, 0}},
      {"smart", {"hatch", "full", {2.6, 2.72}, {1.56, 1.64}, {1.52, 1.58}, {0.7, 0.71}, {0.16, 0.17}, {0.08, 0.1}, {0.49, 0.51},
                 {0.29, 0.31}, {0.17, 0.19}, {0.14, 0.16}, {0.5, 0.54}, {0.55, 0.58}, {0.44, 0.48}, {0.8, 0.88}, {0.12, 0.16},
                 {0.08, 0.1}, {1, 1}, 1}},
      {"hatchback", {"hatch", "full", {3.7, 4.3}, {1.68, 1.8}, {1.42, 1.52}, {0.63, 0.67}, {0.16, 0.18}, {0.23, 0.26}, {0.42, 0.47},
                     {0.32, 0.35}, {0.19, 0.22}, {0.14, 0.17}, {0.48, 0.53}, {0.63, 0.67}, {0.68, 0.72}, {0.6, 0.72}, {0.22, 0.32},
                     {0.1, 0.14}, {2, 2}, 0.6}},
      {"sedan", {"notch", "full", {4.5, 4.95}, {1.78, 1.86}, {1.4, 1.48}, {0.6, 0.63}, {0.18, 0.2}, {0.25, 0.29}, {0.24, 0.28},
                 {0.34, 0.36}, {0.21, 0.24}, {0.13, 0.16}, {0.53, 0.57}, {0.62, 0.66}, {0.66, 0.7}, {0.8, 0.95}, {0.5, 0.7},
                 {0.12, 0.16}, {2, 2}, 0.4}},
      {"coupe", {"fast", "full", {4.3, 4.7}, {1.88, 1.98}, {1.12, 1.25}, {0.6, 0.63}, {0.19, 0.21}, {0.3, 0.34}, {0.1, 0.14},
                 {0.35, 0.37}, {0.26, 0.3}, {0.1, 0.12}, {0.42, 0.48}, {0.62, 0.66}, {0.68, 0.74}, {0.8, 0.95}, {0.9, 1.15},
                 {0.16, 0.2}, {1, 1}, 0.7}},
      {"suv", {"box", "full", {4.4, 4.95}, {1.86, 1.98}, {1.68, 1.85}, {0.6, 0.63}, {0.17, 0.19}, {0.24, 0.27}, {0.42, 0.48},
               {0.39, 0.43}, {0.24, 0.27}, {0.2, 0.24}, {0.55, 0.6}, {0.6, 0.64}, {0.6, 0.64}, {0.55, 0.7}, {0.08, 0.14},
               {0.08, 0.12}, {2, 2}, 0.6}},
      {"pickup", {"bed", "full", {5.2, 5.8}, {1.95, 2.05}, {1.8, 1.95}, {0.6, 0.63}, {0.16, 0.18}, {0.27, 0.3}, {0.2, 0.26},
                  {0.39, 0.43}, {0.26, 0.29}, {0.25, 0.3}, {0.57, 0.62}, {0.58, 0.62}, {0.56, 0.6}, {0.5, 0.6}, {0.02, 0.04},
                  {0.08, 0.1}, {1, 2}, 0.2}},
      {"minivan", {"box", "full", {4.8, 5.15}, {1.9, 2.0}, {1.72, 1.82}, {0.58, 0.6}, {0.18, 0.2}, {0.14, 0.17}, {0.55, 0.6},
                   {0.35, 0.37}, {0.22, 0.24}, {0.15, 0.18}, {0.48, 0.52}, {0.54, 0.58}, {0.54, 0.58}, {0.85, 1.0}, {0.15, 0.22},
                   {0.1, 0.13}, {3, 3}, 0.2}},
      {"van", {"box", "front", {5.0, 6.0}, {1.95, 2.05}, {2.25, 2.6}, {0.56, 0.6}, {0.16, 0.18}, {0.1, 0.13}, {0.62, 0.7},
               {0.35, 0.38}, {0.22, 0.24}, {0.18, 0.21}, {0.38, 0.42}, {0.45, 0.48}, {0.45, 0.48}, {0.55, 0.7}, {0.04, 0.06},
               {0.04, 0.07}, {3, 4}, 0}},
      {"boxtruck", {"cargo", "front", {6.5, 8.2}, {2.25, 2.45}, {3.1, 3.5}, {0.55, 0.58}, {0.15, 0.17}, {0.1, 0.13}, {0.08, 0.1},
                    {0.44, 0.48}, {0.26, 0.28}, {0.28, 0.32}, {0.33, 0.36}, {0.47, 0.5}, {0.3, 0.32}, {0.25, 0.35}, {0.03, 0.04},
                    {0.05, 0.07}, {1, 1}, 1}},
      {"bus", {"box", "full", {10.5, 12.2}, {2.5, 2.55}, {3.0, 3.2}, {0.5, 0.54}, {0.23, 0.25}, {0.005, 0.01}, {0.9, 0.93},
               {0.49, 0.51}, {0.28, 0.3}, {0.28, 0.32}, {0.26, 0.29}, {0.34, 0.37}, {0.34, 0.37}, {0.18, 0.28}, {0.08, 0.12},
               {0.04, 0.06}, {5, 7}, 0}},
      {"schoolbus", {"box", "full", {9.8, 11.5}, {2.38, 2.44}, {3.0, 3.2}, {0.52, 0.56}, {0.1, 0.12}, {0.15, 0.17}, {0.78, 0.8},
                     {0.48, 0.5}, {0.27, 0.29}, {0.3, 0.34}, {0.4, 0.43}, {0.5, 0.53}, {0.5, 0.53}, {0.25, 0.35}, {0.12, 0.16},
                     {0.08, 0.1}, {9, 11}, 0}},
      {"firetruck", {"cargo", "front", {9.0, 10.2}, {2.45, 2.5}, {3.1, 3.3}, {0.5, 0.53}, {0.15, 0.17}, {0.05, 0.07}, {0.14, 0.16},
                     {0.5, 0.52}, {0.3, 0.32}, {0.32, 0.36}, {0.36, 0.4}, {0.45, 0.48}, {0.3, 0.32}, {0.15, 0.22}, {0.03, 0.04},
                     {0.04, 0.05}, {2, 2}, 0}},
      {"boxambulance", {"cargo", "front", {6.3, 6.9}, {2.2, 2.3}, {2.8, 3.0}, {0.56, 0.58}, {0.15, 0.17}, {0.12, 0.14}, {0.08, 0.1},
                        {0.4, 0.42}, {0.24, 0.26}, {0.24, 0.27}, {0.36, 0.4}, {0.4, 0.43}, {0.3, 0.33}, {0.45, 0.55}, {0.03, 0.04},
                        {0.05, 0.06}, {1, 1}, 1}},
      {"truckus", {"cargo", "front", {9.5, 11}, {2.45, 2.5}, {3.6, 3.8}, {0.55, 0.58}, {0.1, 0.12}, {0.17, 0.2}, {0.1, 0.12},
                   {0.5, 0.52}, {0.28, 0.3}, {0.33, 0.37}, {0.38, 0.42}, {0.5, 0.53}, {0.32, 0.35}, {0.25, 0.35}, {0.03, 0.04},
                   {0.05, 0.06}, {1, 1}, 1}},
      {"trucheu", {"cargo", "front", {9.0, 11}, {2.5, 2.55}, {3.6, 3.8}, {0.52, 0.56}, {0.14, 0.16}, {0.01, 0.02}, {0.17, 0.2},
                   {0.5, 0.52}, {0.3, 0.32}, {0.33, 0.37}, {0.3, 0.33}, {0.42, 0.45}, {0.32, 0.35}, {0.12, 0.18}, {0.03, 0.04},
                   {0.04, 0.05}, {1, 1}, 1}},
      {"stepvan", {"box", "front", {6.4, 7.4}, {2.3, 2.4}, {2.95, 3.1}, {0.56, 0.6}, {0.13, 0.15}, {0.07, 0.09}, {0.7, 0.75},
                   {0.42, 0.44}, {0.24, 0.26}, {0.25, 0.28}, {0.36, 0.4}, {0.4, 0.43}, {0.4, 0.43}, {0.15, 0.25}, {0.04, 0.05},
                   {0.03, 0.04}, {2, 2}, 0}},
      {"postvan", {"box", "front", {4.2, 4.6}, {1.8, 1.88}, {1.95, 2.15}, {0.6, 0.63}, {0.17, 0.19}, {0.14, 0.17}, {0.6, 0.66},
                   {0.31, 0.33}, {0.19, 0.21}, {0.16, 0.19}, {0.42, 0.46}, {0.47, 0.5}, {0.47, 0.5}, {0.35, 0.5}, {0.04, 0.06},
                   {0.04, 0.06}, {2, 2}, 0}},
  };
  for (auto& kv : defs) if (kv.first == name) return kv.second;
  static const ArchetypeDef none{};
  return none;
}

// (port) The same kinds measured off real cars: the TS set had bonnets at knee height, beltlines at the hip and roofs too tall over them. Bonnet edges stand .73-.8 m up on a car
// (1.0 on a pickup), its beltline .95-1.0, roofs 1.42-1.47. Fractions are of the height (nose, belt, deck) or the length (wheelbase, overhang, bonnet, roof); rakes in metres.
// `realShapes` off gives the TS's, which the golden tests compare with.
inline bool realShapes = false;
inline const ArchetypeDef& realDef(const std::string& name) {
  static const std::map<std::string, ArchetypeDef> defs = [] {
    std::map<std::string, ArchetypeDef> m;
    for (const auto& n : ARCHETYPES()) m[n] = archetypeDef(n);
    const auto shape = [&](const char* n, Range len, Range wid, Range hgt, Range nose, Range belt, Range deck, Range hood, Range roof, Range wind, Range rear) {
      ArchetypeDef& d = m[n]; d.length = len; d.width = wid; d.height = hgt; d.noseF = nose; d.beltF = belt; d.deckF = deck; d.hoodF = hood; d.cabinF = roof; d.windscreenRake = wind; d.rearRake = rear; };
    //                     length         width         height        nose          belt          deck          bonnet          roof          windscreen    rear glass
    shape("convertible", {4.0, 4.4},   {1.76, 1.84}, {1.28, 1.34}, {0.55, 0.58}, {0.69, 0.72}, {0.70, 0.73}, {0.27, 0.30}, {0.20, 0.24}, {0.60, 0.72}, {0.20, 0.28});
    shape("smart",       {2.6, 2.7},   {1.60, 1.66}, {1.52, 1.56}, {0.53, 0.56}, {0.62, 0.65}, {0.56, 0.60}, {0.12, 0.14}, {0.44, 0.47}, {0.72, 0.80}, {0.16, 0.22});
    shape("hatchback",   {3.75, 4.2},  {1.72, 1.80}, {1.42, 1.48}, {0.52, 0.55}, {0.67, 0.70}, {0.70, 0.73}, {0.22, 0.24}, {0.38, 0.42}, {0.80, 0.92}, {0.32, 0.44});
    shape("sedan",       {4.4, 4.75},  {1.79, 1.86}, {1.41, 1.46}, {0.53, 0.56}, {0.68, 0.70}, {0.72, 0.75}, {0.24, 0.26}, {0.28, 0.31}, {0.85, 0.98}, {0.60, 0.75});
    shape("coupe",       {4.2, 4.5},   {1.80, 1.88}, {1.27, 1.35}, {0.52, 0.55}, {0.68, 0.71}, {0.72, 0.76}, {0.27, 0.30}, {0.20, 0.24}, {0.80, 0.92}, {0.85, 1.05});
    shape("suv",         {4.25, 4.7},  {1.82, 1.92}, {1.58, 1.70}, {0.57, 0.61}, {0.66, 0.69}, {0.66, 0.69}, {0.22, 0.24}, {0.42, 0.46}, {0.70, 0.82}, {0.22, 0.34});
    shape("pickup",      {5.1, 5.6},   {1.92, 2.02}, {1.78, 1.88}, {0.60, 0.64}, {0.66, 0.69}, {0.62, 0.66}, {0.24, 0.27}, {0.22, 0.27}, {0.62, 0.74}, {0.06, 0.10});
    shape("minivan",     {4.5, 4.9},   {1.84, 1.94}, {1.66, 1.75}, {0.52, 0.56}, {0.62, 0.65}, {0.62, 0.65}, {0.17, 0.19}, {0.50, 0.54}, {0.85, 1.00}, {0.20, 0.30});
    shape("van",         {4.9, 5.5},   {1.92, 2.02}, {1.97, 2.35}, {0.46, 0.50}, {0.55, 0.58}, {0.55, 0.58}, {0.14, 0.17}, {0.60, 0.66}, {0.65, 0.80}, {0.05, 0.08});
    shape("postvan",     {4.2, 4.5},   {1.80, 1.86}, {1.80, 1.92}, {0.47, 0.51}, {0.57, 0.60}, {0.57, 0.60}, {0.18, 0.20}, {0.55, 0.60}, {0.65, 0.80}, {0.05, 0.08});
    return m;
  }();
  if (!realShapes) return archetypeDef(name);
  const auto it = defs.find(name);
  return it == defs.end() ? archetypeDef(name) : it->second;
}

// spec.ts:251
constexpr Rgb TAXI_YELLOW{1.0, 0.72, 0.02};
constexpr Rgb SCHOOL_YELLOW{0.98, 0.66, 0.06};

struct PaletteEntry { Rgb colour; double weight; const char* name; };
// spec.ts:257  PALETTE
inline const std::vector<PaletteEntry>& PALETTE() {
  static const std::vector<PaletteEntry> p = {
      {{0.9, 0.9, 0.88}, 18, "white"}, {{0.1, 0.1, 0.11}, 14, "black"}, {{0.7, 0.72, 0.74}, 14, "silver"}, {{0.42, 0.44, 0.46}, 12, "grey"},
      {{0.8, 0.1, 0.09}, 8, "red"}, {{0.12, 0.35, 0.85}, 8, "blue"}, {{0.1, 0.15, 0.35}, 4, "navy"}, {{0.45, 0.8, 0.12}, 3, "green"},
      {{0.12, 0.33, 0.2}, 2, "forest"}, {{0.95, 0.78, 0.14}, 3, "yellow"}, {{0.95, 0.5, 0.1}, 3, "orange"}, {{0.78, 0.7, 0.55}, 3, "beige"},
      {{0.38, 0.24, 0.16}, 2, "brown"}, {{0.1, 0.55, 0.6}, 2, "teal"}, {{0.4, 0.2, 0.55}, 1, "purple"}};
  return p;
}
constexpr Rgb ROOF_BLACK{0.09, 0.09, 0.1};  // spec.ts:275
// spec.ts:277
inline const std::vector<Rgb>& FUN() {
  static const std::vector<Rgb> f = {{0.75, 0.06, 0.06}, {0.95, 0.75, 0.1}, {0.06, 0.28, 0.16}, {0.35, 0.62, 0.85},
                                     {0.9, 0.86, 0.74}, {0.08, 0.08, 0.09}, {0.95, 0.42, 0.08}, {0.1, 0.55, 0.55}};
  return f;
}

// spec.ts:281  rng — mulberry32. JS: a = (a + 0x6d2b79f5) >>> 0; t = imul(t ^ t>>>15, t | 1); t ^= t + imul(t ^ t>>>7, t | 61); (t ^ t>>>14) >>> 0.
struct Rng {
  uint32_t a;
  explicit Rng(double seed) : a(toUint32(seed)) {}
  double operator()() {
    a = a + 0x6d2b79f5u;
    int32_t t = (int32_t)a;
    t = (int32_t)((uint32_t)(t ^ (int32_t)((uint32_t)t >> 15)) * (uint32_t)(t | 1));
    int32_t m = (int32_t)((uint32_t)(t ^ (int32_t)((uint32_t)t >> 7)) * (uint32_t)(t | 61));
    t = (int32_t)((uint32_t)t ^ ((uint32_t)t + (uint32_t)m));  // t ^= t + imul(...): the sum wraps through ToInt32
    return (double)((uint32_t)(t ^ (int32_t)((uint32_t)t >> 14))) / 4294967296.0;
  }
};
inline Rng rng(double seed) { return Rng(seed); }

// spec.ts:292
inline Rgb pickPaint(Rng& r) {
  const auto& P = PALETTE();
  double total = 0;
  for (auto& p : P) total += p.weight;
  double x = r() * total;
  for (auto& p : P) {
    x -= p.weight;
    if (x <= 0) return p.colour;
  }
  return P[0].colour;
}

inline CarSpec applyLivery(const CarSpec& spec, const std::string& livery);

// spec.ts:306
inline CarSpec randomSpec(const std::string& archetype, double seed = 1, const std::string& livery = "none") {
  const ArchetypeDef& d = realDef(archetype);
  Rng r = rng(seed * 7919 + archetypeIndex(archetype) * 104729 + 17);
  auto pick = [&](Range g) { return g.a + (g.b - g.a) * r(); };
  double length = pick(d.length);
  double height = pick(d.height);
  Rgb paint = pickPaint(r);
  bool twoTone = r() < d.twoTone;
  CarSpec spec;
  spec.archetype = archetype;
  spec.length = length;
  spec.width = pick(d.width);
  spec.height = height;
  spec.wheelbase = length * pick(d.wheelbaseF);
  spec.frontOverhang = length * pick(d.frontOverhangF);
  spec.wheelRadius = pick(d.wheelRadius);
  spec.wheelWidth = pick(d.wheelWidth);
  spec.clearance = pick(d.clearance);
  spec.noseHeight = height * pick(d.noseF);
  spec.beltHeight = height * pick(d.beltF);
  spec.hoodLength = length * pick(d.hoodF);
  spec.windscreenRake = pick(d.windscreenRake);
  spec.cabinLength = length * pick(d.cabinF);
  spec.rearRake = pick(d.rearRake);
  spec.tail = d.tail;
  spec.deckHeight = height * pick(d.deckF);
  spec.tumblehome = pick(d.tumblehome);
  spec.sideWindows = jsRound(pick({d.sideWindows.a - 0.49, d.sideWindows.b + 0.49}));
  spec.sideGlass = d.sideGlass;
  spec.paint = paint;
  spec.paint2 = twoTone ? ROOF_BLACK : paint;
  spec.livery = "none";
  spec.seed = seed;
  if (archetype == "truckus" || archetype == "trucheu") spec.paint2 = r() < 0.6 ? Rgb{0.93, 0.93, 0.92} : pickPaint(r);
  if (archetype == "stepvan" && r() < 0.6) { spec.paint = {0.94, 0.94, 0.92}; spec.paint2 = {0.94, 0.94, 0.92}; }
  if (archetype == "smart") spec.paint2 = r() < 0.55 ? ROOF_BLACK : Rgb{0.7, 0.71, 0.73};
  // convertibles come in the loud colours
  if (archetype == "convertible") { spec.paint = FUN()[(size_t)std::floor(r() * FUN().size())]; spec.paint2 = spec.paint; }
  if (archetype == "boxtruck") spec.paint2 = r() < 0.7 ? Rgb{0.93, 0.93, 0.92} : pickPaint(r);
  if (archetype == "bus") spec.paint = r() < 0.5 ? Rgb{0.88, 0.2, 0.15} : pickPaint(r);
  if (archetype == "schoolbus") { spec.paint = SCHOOL_YELLOW; spec.paint2 = SCHOOL_YELLOW; }
  return applyLivery(spec, livery);
}

// spec.ts:352
inline CarSpec applyLivery(const CarSpec& spec, const std::string& livery) {
  CarSpec s = spec;
  s.livery = livery;
  auto textOr = [&](const char* t) { if (!s.text) s.text = t; };  // s.text ??= 'X'
  if (livery == "taxi") { s.paint = TAXI_YELLOW; s.paint2 = TAXI_YELLOW; }
  else if (livery == "taxi-dark") { s.paint = {0.08, 0.08, 0.09}; s.paint2 = {0.08, 0.08, 0.09}; }
  else if (livery == "ratp") {
    // the body pale, paint2 the jade of the skirt and front mask; the glazing band is the material's
    s.paint = {0.9, 0.92, 0.91};
    s.paint2 = {0.0, 0.6, 0.5};
    s.beltHeight = jsMin(s.beltHeight, s.height * 0.29);
    s.noseHeight = jsMin(s.noseHeight, s.beltHeight);
  } else if (livery == "police") { s.paint = {0.08, 0.08, 0.1}; s.paint2 = {0.92, 0.92, 0.92}; textOr(geo::words::thing("van.police")); }
  else if (livery == "police-fr") { s.paint = {0.95, 0.95, 0.96}; s.paint2 = {0.95, 0.95, 0.96}; textOr(geo::words::thing("van.police")); }
  else if (livery == "ambulance") { s.paint = {0.95, 0.95, 0.93}; s.paint2 = {0.95, 0.95, 0.93}; textOr(geo::words::thing("van.ambulance")); }
  else if (livery == "ambulance-fr") { s.paint = {0.96, 0.96, 0.95}; s.paint2 = {0.96, 0.96, 0.95}; textOr(geo::words::thing("van.rescue")); }
  else if (livery == "fire") { s.paint = {0.78, 0.05, 0.04}; s.paint2 = {0.78, 0.05, 0.04}; textOr(geo::words::thing("van.fire")); }
  else if (livery == "mail") { s.paint = {0.95, 0.95, 0.94}; s.paint2 = {0.95, 0.95, 0.94}; textOr(geo::words::thing("van.mail")); }
  else if (livery == "mail-fr") { s.paint = {1.0, 0.8, 0.0}; s.paint2 = {1.0, 0.8, 0.0}; textOr(geo::words::thing("van.mail")); }
  else if (livery == "delivery") { s.paint2 = {0.95, 0.6, 0.1}; }
  else if (livery == "transit") { s.paint = {0.7, 0.71, 0.72}; s.paint2 = {0.7, 0.71, 0.72}; }
  return s;
}

// spec.ts:422  painted — a spec in a named palette colour (and, optionally, a second colour for the roof)
inline CarSpec painted(const CarSpec& spec, const std::string& paint, const std::optional<std::string>& roof = std::nullopt) {
  auto find = [&](const std::string& n) -> Rgb {
    for (auto& p : PALETTE()) if (n == p.name) return p.colour;
    return spec.paint;
  };
  CarSpec s = spec;
  s.paint = find(paint);
  s.paint2 = (roof && *roof == "black") ? ROOF_BLACK : roof ? find(*roof) : find(paint);
  return s;
}

// JS Number.prototype.toFixed(f), f <= 3 here: exact decimal of the double, ties (exactly representable) pick the larger n.
inline std::string jsToFixed(double x, int f) {
  if (x < 0) return "-" + jsToFixed(-x, f);
  char b[512];
  std::snprintf(b, sizeof b, "%.60f", x);
  std::string s = b;
  size_t dot = s.find('.');
  std::string digs = s.substr(dot + 1);
  bool tie = digs.size() > (size_t)f && digs[f] == '5';
  for (size_t i = (size_t)f + 1; tie && i < digs.size(); i++) if (digs[i] != '0') tie = false;
  if (!tie) { std::snprintf(b, sizeof b, "%.*f", f, x); return b; }
  // exact tie: %.*f rounded to even; JS rounds up
  std::string trunc = s.substr(0, dot + 1 + f);
  if (f == 0) trunc = s.substr(0, dot);
  // add one unit in the last place of trunc
  int i = (int)trunc.size() - 1;
  while (i >= 0) {
    if (trunc[i] == '.') { i--; continue; }
    if (trunc[i] == '9') { trunc[i] = '0'; i--; } else { trunc[i]++; return trunc; }
  }
  return "1" + trunc;
}

// spec.ts:468  shapeKey
inline std::string shapeKey(const CarSpec& s) {
  auto n = [](double x) { return jsToFixed(x, 3); };
  std::string live = (s.livery == "none" || (s.livery == "delivery" && !(s.text && !s.text->empty())) || s.livery == "transit") ? "plain" : s.livery;
  std::string k = s.archetype + "|" + s.tail + "|" + s.sideGlass + "|" + live + "|" + (s.text ? *s.text : "");
  for (double v : {s.length, s.width, s.height, s.wheelbase, s.frontOverhang, s.wheelRadius, s.wheelWidth, s.clearance, s.noseHeight, s.beltHeight,
                   s.hoodLength, s.windscreenRake, s.cabinLength, s.rearRake, s.deckHeight, s.tumblehome})
    k += "|" + n(v);
  k += "|" + jsNumberToString(s.sideWindows);
  return k;
}

// spec.ts:477  sanitize
inline CarSpec sanitize(const CarSpec& spec) {
  CarSpec s = spec;
  auto clamp = [](double x, double a, double b) { return jsMin(b, jsMax(a, x)); };
  s.length = clamp(s.length, 2.5, 14);
  s.width = clamp(s.width, 1.3, 2.6);
  s.height = clamp(s.height, 1.0, 3.8);
  s.wheelRadius = clamp(s.wheelRadius, 0.22, 0.6);
  s.wheelWidth = clamp(s.wheelWidth, 0.12, 0.4);
  s.wheelbase = clamp(s.wheelbase, s.wheelRadius * 4.2, s.length - s.wheelRadius * 2.6);
  s.frontOverhang = clamp(s.frontOverhang, s.wheelRadius * 1.25, s.length - s.wheelbase - s.wheelRadius * 1.25);
  s.clearance = clamp(s.clearance, 0.08, s.wheelRadius * 0.95);
  s.beltHeight = clamp(s.beltHeight, s.clearance + 0.35, s.height - 0.3);
  s.noseHeight = clamp(s.noseHeight, s.clearance + 0.25, s.beltHeight);
  s.deckHeight = clamp(s.deckHeight, s.clearance + 0.25, s.height - 0.2);
  s.hoodLength = clamp(s.hoodLength, 0.02, s.length * 0.5);
  s.windscreenRake = clamp(s.windscreenRake, 0.05, s.length * 0.3);
  s.cabinLength = clamp(s.cabinLength, 0.1, s.length - s.hoodLength - s.windscreenRake - 0.1);
  s.rearRake = clamp(s.rearRake, 0.02, jsMax(0.03, s.length - s.hoodLength - s.windscreenRake - s.cabinLength - 0.05));
  s.tumblehome = clamp(s.tumblehome, 0, s.width * 0.15);
  s.sideWindows = jsRound(clamp(s.sideWindows, 1, 12));
  return s;
}

}  // namespace carkit
}  // namespace geo
