// street_extras.hpp — the small modules the street furniture's J6/J7 sections draw with, complete:
//   sf/furniture.ts (bartEntrance, sfTrashCan, chainBollard, streetBanners), street-clock.ts (streetClockPost), clockFace (landmarks/parts.ts:1597),
//   station-panels.ts (entrance panels, tram shelters), market-stalls.ts, paris/street.ts, wild-posting.ts.
// Line-by-line, tagged `// file.ts:N`. Models handed to placeModel bare are `inline const Model <name>M`; the ones the TS builds as a fresh
// closure per call (marketStall(seed), glassBell(seed), ...) are `std::function`s the caller places with placeClosure (the memo never hits).
#pragma once
#include "furniture_marks.hpp"
#include "tune.hpp"
#include <functional>
#include <set>
#include "models.hpp"
#include "paris_furniture.hpp"
#include "us_furniture.hpp"
#include "stand_in_statue.hpp"
#include "js_trig.hpp"

namespace geo {

// ---------------------------------------------------------------- sf/furniture.ts
inline void bartEntrance(MeshBuilder& out) {  // sf/furniture.ts:23
  const Rgb GRANITE{0.46, 0.45, 0.44}, STEEL{0.3, 0.32, 0.34}, GLASS{0.42, 0.5, 0.54}, VOID{0.05, 0.05, 0.06}, BART_BLUE{0.1, 0.32, 0.62}, MUNI_RED{0.84, 0.2, 0.14};
  const double granite = surfaceTag("granite"), glass = surfaceTag("glass"), metal = surfaceTag("metal");
  const double L = 6.5, W = 1.8;
  box(out, 0, 0.16, 0, W, 0.005, L, VOID, FIXED);
  for (int k = 0; k < 14; k++) {
    const double z = L - 0.5 - k * 0.8;
    const double y = 0.14 - k * 0.2;
    if (y < -1.8) break;
    box(out, 0, y, z, W - 0.05, 0.02, 0.2, {0.3, 0.3, 0.31}, FIXED);
  }
  box(out, 0, -0.2, 0, 0.12, 0.5, L - 0.4, STEEL, metal);
  for (double s : {-1.0, 1.0}) box(out, s * (W + 0.2), 0.55, 0, 0.2, 0.55, L + 0.2, GRANITE, granite);
  box(out, 0, 0.55, -L - 0.2, W + 0.4, 0.55, 0.2, GRANITE, granite);
  auto yAt = [&](double z) { return 3 + ((z + L) / (2 * L)) * 1.2; };
  for (double s : {-1.0, 1.0}) {
    for (int k = 0; k <= 4; k++) {
      const double z = -L + (k * 2 * L) / 4;
      box(out, s * (W + 0.2), 1.1 + (yAt(z) - 1.1) / 2, z, 0.07, (yAt(z) - 1.1) / 2, 0.07, STEEL, metal);
    }
    const double x = s * (W + 0.2);
    out.quad({{{x, 1.12, -L}, {x, 1.12, L}, {x, yAt(L) - 0.1, L}, {x, yAt(-L) - 0.1, -L}}}, {s, 0, 0}, {{{0, 0}, {4, 0}, {4, 1}, {0, 1}}}, GLASS, glass);
    strut(out, {x, yAt(-L), -L}, {x, yAt(L), L}, 0.09, 0.09, STEEL, metal);
  }
  auto roof = [&](double z0, double z1) {
    out.quad({{{-W - 0.4, yAt(z0), z0}, {W + 0.4, yAt(z0), z0}, {W + 0.4, yAt(z1), z1}, {-W - 0.4, yAt(z1), z1}}}, {0, 0.99, -0.09}, UVQ, GLASS, glass);
    out.quad({{{-W - 0.4, yAt(z1) - 0.02, z1}, {W + 0.4, yAt(z1) - 0.02, z1}, {W + 0.4, yAt(z0) - 0.02, z0}, {-W - 0.4, yAt(z0) - 0.02, z0}}}, {0, -0.99, 0.09}, UVQ, GLASS, glass);
  };
  for (int k = 0; k < 4; k++) {
    const double z0 = -L + (k * 2 * L) / 4;
    const double z1 = -L + ((k + 1) * 2 * L) / 4;
    roof(z0, z1);
    box(out, 0, yAt(z1) + 0.04, z1, W + 0.4, 0.05, 0.06, STEEL, metal);
  }
  const double pz = L + 0.9, px = W - 0.2;
  box(out, px, 2.1, pz, 0.28, 2.1, 0.28, {0.16, 0.17, 0.19}, metal);
  box(out, px, 3.55, pz, 0.3, 0.45, 0.3, BART_BLUE, EMIT);
  box(out, px, 2.95, pz, 0.3, 0.12, 0.3, MUNI_RED, EMIT);
  box(out, px, 3.55, pz + 0.31, 0.18, 0.1, 0.005, {0.96, 0.96, 0.96}, EMIT);
}
inline void sfTrashCan(MeshBuilder& out) {  // sf/furniture.ts:79
  if (fine::mark(out, fine::SF_BIN)) return;   // (port) furniture_fine.hpp
  const Rgb green{0.1, 0.27, 0.17};
  box(out, 0, 0.5, 0, 0.3, 0.5, 0.3, green, surfaceTag("metal"));
  box(out, 0, 1.04, 0, 0.32, 0.05, 0.32, green, FIXED);
  box(out, 0, 1.14, 0, 0.24, 0.07, 0.24, green, FIXED);
  box(out, 0, 0.85, 0.31, 0.18, 0.06, 0.02, {0.03, 0.05, 0.04}, FIXED);
}
inline void chainBollard(MeshBuilder& out) {  // sf/furniture.ts:88
  if (fine::mark(out, fine::POTELET, 0, 0, 0, 0, {0.12, 0.16, 0.15}, {0.12, 0.16, 0.15}, 0.91)) return;   // (port)
  const Rgb iron{0.12, 0.16, 0.15};
  box(out, 0, 0.42, 0, 0.07, 0.42, 0.07, iron, FIXED);
  box(out, 0, 0.87, 0, 0.09, 0.04, 0.09, iron, FIXED);
}
inline void streetBanners(MeshBuilder& out, double seed = 0) {  // sf/furniture.ts:95
  static const std::array<std::array<Rgb, 2>, 4> palettes = {{{{{0.86, 0.3, 0.24}, {0.12, 0.22, 0.45}}}, {{{0.96, 0.7, 0.16}, {0.1, 0.4, 0.5}}},
                                                              {{{0.16, 0.5, 0.36}, {0.94, 0.9, 0.84}}}, {{{0.55, 0.2, 0.5}, {0.95, 0.6, 0.3}}}}};
  const auto& pal = palettes[(size_t)std::fmod(seed, 4.0)];  // seed % palettes.length (seed >= 0 here)
  box(out, 0, 3.4, 0, 0.09, 3.4, 0.09, {0.12, 0.2, 0.16}, FIXED);
  box(out, 0, 0.35, 0, 0.16, 0.35, 0.16, {0.12, 0.2, 0.16}, FIXED);
  for (int q = 0; q < 2; q++) {
    const double s = q == 0 ? -1 : 1;
    box(out, s * 0.35, 6.1, 0, 0.35, 0.02, 0.02, {0.2, 0.2, 0.2}, FIXED);
    box(out, s * 0.4, 5.2, 0, 0.28, 0.8, 0.012, pal[q], FIXED);
  }
}
inline const Model bartEntranceM{"bartEntrance", [](MeshBuilder& o) { bartEntrance(o); }, false, {}};
inline const Model sfTrashCanM{"sfTrashCan", [](MeshBuilder& o) { sfTrashCan(o); }, false, {}};
inline const Model chainBollardM{"chainBollard", [](MeshBuilder& o) { chainBollard(o); }, false, {}};

// ---------------------------------------------------------------- street-clock.ts, landmarks/parts.ts clockFace
inline void streetClockPost(MeshBuilder& out) {  // street-clock.ts:13
  const Rgb IRON{0.11, 0.15, 0.12}, GOLD{0.62, 0.5, 0.22};
  prism(out, 0, 0, 0, 0.5, 0.32, 10, IRON, 0, 0.26);
  prism(out, 0, 0, 0.5, 3.4, 0.11, 10, IRON, 0, 0.09);
  prism(out, 0, 0, 3.4, 3.62, 0.2, 10, GOLD, 0, 0.2);
  box(out, 0, 4.1, 0, 0.41, 0.48, 0.41, IRON, 0);
  prism(out, 0, 0, 4.58, 4.8, 0.48, 12, IRON, 0, 0.18);
  prism(out, 0, 0, 4.8, 5.05, 0.06, 6, GOLD, 0, 0.01);
}
inline const Model streetClockPostM{"streetClockPost", [](MeshBuilder& o) { streetClockPost(o); }, false, {}};
struct StreetClockOpts { std::optional<Rgb> dial, rim, marks, hands; double out = 0.03; };
// (its own names: landmarks/parts.hpp has a geo::clockFace with other options, and the linker keeps only one of two that are called alike)
// parts.ts:1597 (its hands request, `out.clocks.push`, is recorded in MeshBuilder::clocks for clocks.hpp)
inline void streetClockFace(MeshBuilder& out, double x, double y, double z, double nx, double nz, double r, const StreetClockOpts& o = {}) {
  const double L = jsOr1(jsHypot({nx, nz}));
  nx /= L; nz /= L;
  const double tx = -nz, tz = nx;
  const double off = o.out;
  auto P = [&](double a, double rr, double d) -> V3 { return {x + nx * d + tx * jsSin(a) * rr, y + jsCos(a) * rr, z + nz * d + tz * jsSin(a) * rr}; };
  auto disc_ = [&](double rr, const Rgb& c, double d) {
    const int n = 24;
    for (int i = 0; i < n; i++) {
      const double a0 = ((double)i / n) * M_PI * 2, a1 = ((double)(i + 1) / n) * M_PI * 2;
      out.quad({{P(a1, rr, d), P(a0, rr, d), P(0, 0, d), P(0, 0, d)}}, {nx, 0, nz}, UVQ, c, 0);
    }
  };
  disc_(r * 1.1, o.rim ? *o.rim : Rgb{0.12, 0.12, 0.12}, off);
  disc_(r, o.dial ? *o.dial : Rgb{0.93, 0.92, 0.86}, off + 0.02);
  const Rgb mark = o.marks ? *o.marks : Rgb{0.1, 0.1, 0.1};
  for (int h = 0; h < 12; h++) {
    const double a = ((double)h / 12) * M_PI * 2;
    const double l = h % 3 == 0 ? 0.18 : 0.1, w = h % 3 == 0 ? 0.05 : 0.03;
    const double c0 = jsSin(a), c1 = jsCos(a), s0 = jsCos(a), s1 = -jsSin(a);
    auto q = [&](double u, double v) -> V3 {
      const double px = c0 * u * r + s0 * v * r;
      const double py = c1 * u * r + s1 * v * r;
      return {x + nx * (off + 0.04) + tx * px, y + py, z + nz * (off + 0.04) + tz * px};
    };
    out.quad({{q(0.92 - l, -w), q(0.92, -w), q(0.92, w), q(0.92 - l, w)}}, {nx, 0, nz}, UVQ, mark, 0);
  }
  { ClockReq cr; cr.x = x + nx * (off + 0.06); cr.y = y; cr.z = z + nz * (off + 0.06); cr.nx = nx; cr.nz = nz; cr.r = r;  // parts.ts:1626
    if (o.hands) { cr.hasHands = true; cr.hands = {(*o.hands)[0], (*o.hands)[1], (*o.hands)[2]}; }
    out.clocks.push_back(cr); }
}

// ---------------------------------------------------------------- station-panels.ts
namespace sp {
TUNE(double, EVERY, 2);                                   // :20
TUNE(double, HW, 0.6); TUNE(double, HH, 0.88); TUNE(double, Y, 1.5); TUNE(double, BORDER, 0.06); TUNE(double, DEPTH, 0.07); TUNE(double, PARIS_Z, -2.45); TUNE(double, BART_Z, -7.0);  // :22
TUNE(bool, TRAM_ON, true);                                                    // TRAM_SHELTER (:66)
TUNE(double, REACH, 9); TUNE(double, PARALLEL, 0.9); TUNE(double, CLEAR, 2.4); TUNE(double, FAR, 9); TUNE(double, STEP, 0.5); TUNE(double, HALF, 1.9); TUNE(double, KERB, 0.3); TUNE(double, TRACK, 2.0); TUNE(double, APART, 10);
inline void stationPanel(MeshBuilder& out, double x, double z, const Rgb& frame, bool mapBack, double seed) {  // :32
  const double hw = HW, hh = HH, y = Y, b = BORDER, d = DEPTH;
  box(out, x, y, z, hw + b, hh + b, d, frame, FIXED);
  for (double s : {-1.0, 1.0}) box(out, x + s * (hw - 0.1), (y - hh - b) / 2, z, 0.04, (y - hh - b) / 2, 0.04, frame, FIXED);
  afficheFace(out, "portrait", x, y, z - d - US_AFFICHE_LIFT, 0, -1, hw, hh, seed);
  if (!mapBack) { afficheFace(out, "portrait", x, y, z + d + US_AFFICHE_LIFT, 0, 1, hw, hh, seed + 3); return; }
  const Rgb MAP{0.9, 0.9, 0.86};
  box(out, x, y, z + d + 0.004, hw, hh, 0.004, MAP, FIXED);
  for (int i = 0; i < 4; i++) box(out, x, y - hh * 0.6 + i * hh * 0.4, z + d + 0.01, hw * 0.92, 0.012, 0.002, {0.78, 0.76, 0.7}, FIXED);
  box(out, x - hw * 0.3, y + hh * 0.2, z + d + 0.01, 0.018, hh * 0.8, 0.002, {0.4, 0.6, 0.8}, FIXED);
  box(out, x + hw * 0.15, y, z + d + 0.013, 0.03, 0.03, 0.002, {0.85, 0.15, 0.1}, FIXED);
}
}  // namespace sp
inline void parisEntrancePanel(MeshBuilder& out) { parisEntrance(out); sp::stationPanel(out, 0, sp::PARIS_Z, {0.22, 0.27, 0.26}, true, 11); }  // :46
inline void bartEntrancePanel(MeshBuilder& out) { bartEntrance(out); sp::stationPanel(out, 0, sp::BART_Z, {0.3, 0.31, 0.33}, false, 23); }    // :52
inline const Model parisEntrancePanelM{"parisEntrancePanel", [](MeshBuilder& o) { parisEntrancePanel(o); }, false, {}};
inline const Model bartEntrancePanelM{"bartEntrancePanel", [](MeshBuilder& o) { bartEntrancePanel(o); }, false, {}};
inline const Model sfTramShelterM{"sfTramShelter", [](MeshBuilder& o) { busShelter(o, 0); }, false, {}};  // :80
// :58
inline bool hasStationPanel(double x, double z, double every) {
  return std::fmod((double)((uint32_t)(imul((double)toInt32(jsRound(x * 10)), 73856093) ^ imul((double)toInt32(jsRound(z * 10)), 19349663))), every) == 0;
}
struct TramSegS { double ax, az, bx, bz; bool cable; };
// :88 [x, z, heading] per shelter
inline std::vector<std::array<double, 3>> tramShelterSpots(double x, double z, const std::vector<TramSegS>& segs, const std::function<bool(double, double)>& free) {
  struct Near { const TramSegS* s; double cx, cz, d; };
  std::vector<Near> near;
  for (const TramSegS& s : segs) {
    const double sx = s.bx - s.ax, sz = s.bz - s.az, L2 = jsOr1(sx * sx + sz * sz);
    const double t = jsMax(0, jsMin(1, ((x - s.ax) * sx + (z - s.az) * sz) / L2));
    const double cx = s.ax + sx * t, cz = s.az + sz * t;
    const double d = jsHypot({x - cx, z - cz});
    if (d < sp::REACH) near.push_back({&s, cx, cz, d});
  }
  std::stable_sort(near.begin(), near.end(), [](const Near& a, const Near& b) { return a.d < b.d; });
  if (near.empty()) return {};
  for (const Near& q : near) if (q.s->cable) return {};
  const TramSegS& s0 = *near[0].s;
  const double L = jsOr1(jsHypot({s0.bx - s0.ax, s0.bz - s0.az}));
  const double ux = (s0.bx - s0.ax) / L, uz = (s0.bz - s0.az) / L, nx = uz, nz = -ux;
  double lo = 0, hi = 0;
  for (const Near& q : near) {
    const double qx = q.s->bx - q.s->ax, qz = q.s->bz - q.s->az, ql = jsOr1(jsHypot({qx, qz}));
    if (std::fabs((qx * ux + qz * uz) / ql) < sp::PARALLEL) continue;
    const double o = (q.cx - x) * nx + (q.cz - z) * nz;
    lo = jsMin(lo, o); hi = jsMax(hi, o);
  }
  auto offTrack = [&](double px, double pz) {
    for (const Near& q : near) {
      const double sx = q.s->bx - q.s->ax, sz = q.s->bz - q.s->az, L2 = jsOr1(sx * sx + sz * sz);
      const double t = jsMax(0, jsMin(1, ((px - q.s->ax) * sx + (pz - q.s->az) * sz) / L2));
      if (!(jsHypot({px - q.s->ax - sx * t, pz - q.s->az - sz * t}) >= sp::TRACK)) return false;
    }
    return true;
  };
  std::vector<std::array<double, 3>> out;
  for (double side : {-1.0, 1.0}) {
    const double edge = side < 0 ? lo : hi;
    for (double d = sp::CLEAR; d <= sp::FAR; d += sp::STEP) {
      const double o = edge + side * d;
      const double cx = x + nx * o, cz = z + nz * o;
      const double pts[4][2] = {{cx, cz}, {cx + ux * sp::HALF, cz + uz * sp::HALF}, {cx - ux * sp::HALF, cz - uz * sp::HALF}, {cx + nx * side, cz + nz * side}};
      bool all = true;
      for (const auto& p : pts) if (!(free(p[0], p[1]) && offTrack(p[0], p[1]))) { all = false; break; }
      if (!all) continue;
      out.push_back({cx, cz, std::atan2(-side * nx, -side * nz)});
      break;
    }
  }
  return out;
}

// ---------------------------------------------------------------- market-stalls.ts
namespace ms {
enum class Style { Paris, Sf };
TUNE(double, TABLE_X, 0.55); TUNE(double, TABLE_HX, 0.5); TUNE(double, TABLE_HZ, 1.4); TUNE(double, TABLE_Y, 0.8);  // :19
constexpr int CRATES_Z = 6, CRATES_X = 2, BUCKETS = 6, STEPS = 3;
TUNE(double, CRATE_TILT, 0.07);
TUNE(double, SELLER_X, -0.45); TUNE(double, SELLER_Z, 0);
inline const std::array<std::array<double, 2>, 3> CUSTOMERS = {{{1.75, -0.85}, {1.8, 0.4}, {2.3, 1.2}}};
constexpr double ROW_GAP = 5.0, ROW_PITCH = 3.4, CUSTOMER_CHANCE = 0.45, SELLER_YAW = 0;
struct Picker { uint32_t h; double operator()() { h = (uint32_t)imul((double)(h ^ (h >> 15)), 0x2c1b3c6d) + 0x9e3779b9u; return (double)h / 4294967296.0; } };
inline Picker picker(double seed) { return Picker{toUint32(seed * 2654435761.0)}; }
template <class T> inline const T& pickOf(Picker& r, const std::vector<T>& l) { return l[(size_t)std::fmod(std::floor(r() * (double)l.size()), (double)l.size())]; }
inline const std::vector<Rgb> PRODUCE = {{0.78, 0.14, 0.08}, {0.92, 0.5, 0.08}, {0.93, 0.83, 0.2}, {0.52, 0.7, 0.2}, {0.3, 0.55, 0.18}, {0.3, 0.1, 0.24}, {0.66, 0.5, 0.3},
                                         {0.82, 0.2, 0.1}, {0.42, 0.18, 0.36}, {0.9, 0.42, 0.1}, {0.7, 0.06, 0.1}, {0.84, 0.66, 0.4}};
inline const std::vector<Rgb> BLOOMS = {{0.9, 0.2, 0.3}, {0.96, 0.85, 0.2}, {0.96, 0.95, 0.92}, {0.85, 0.45, 0.7}, {0.55, 0.3, 0.75}, {0.95, 0.5, 0.15}, {0.98, 0.7, 0.75}, {0.75, 0.08, 0.12}};
inline const std::vector<std::array<Rgb, 2>> AWNINGS = {{{{0.14, 0.42, 0.24}, {0.9, 0.9, 0.86}}}, {{{0.72, 0.14, 0.12}, {0.92, 0.9, 0.85}}}, {{{0.14, 0.26, 0.5}, {0.9, 0.9, 0.86}}},
                                                         {{{0.86, 0.66, 0.14}, {0.92, 0.9, 0.84}}}, {{{0.82, 0.82, 0.8}, {0.62, 0.64, 0.66}}}};
inline const std::vector<Rgb> TENTS = {{0.95, 0.95, 0.93}, {0.95, 0.95, 0.93}, {0.95, 0.95, 0.93}, {0.2, 0.38, 0.62}, {0.24, 0.5, 0.3}, {0.8, 0.22, 0.18}};
inline const std::vector<Rgb> CLOTHS = {{0.9, 0.88, 0.82}, {0.24, 0.46, 0.3}, {0.7, 0.2, 0.18}, {0.22, 0.32, 0.55}, {0.85, 0.8, 0.62}};
inline const Rgb CRATE{0.7, 0.55, 0.36}, POLE{0.3, 0.32, 0.33};
inline void mound(MeshBuilder& out, double x, double y, double z, double r, double h, const Rgb& c, int sides = 6) {  // :52
  LatheOpts o; o.capTop = false;
  lathe(out, x, z, {{r, y}, {r * 0.92, y + h * 0.45}, {r * 0.6, y + h * 0.85}, {0, y + h}}, sides, c, FIXED, o);
}
inline void produce(MeshBuilder& out, Picker& r) {  // :65
  const double w = (TABLE_HZ * 2) / CRATES_Z, d = (TABLE_HX * 2) / CRATES_X;
  for (int i = 0; i < CRATES_Z; i++) for (int j = 0; j < CRATES_X; j++) {
    const double z = -TABLE_HZ + (i + 0.5) * w, x = TABLE_X - TABLE_HX + (j + 0.5) * d;
    const double y = TABLE_Y + (CRATES_X - 1 - j) * CRATE_TILT;
    box(out, x, y + 0.05, z, d / 2 - 0.02, 0.05, w / 2 - 0.02, CRATE, FIXED);
    const Rgb c = pickOf(r, PRODUCE);
    const double hh = 0.09 + r() * 0.05;
    mound(out, x, y + 0.08, z, jsMin(d, w) / 2 - 0.03, hh, c);
    if (r() < 0.35) box(out, x + d / 2 - 0.04, y + 0.2, z, 0.005, 0.04, 0.06, {0.97, 0.97, 0.95}, FIXED);
  }
  for (int k = 0; k < 2; k++) box(out, -0.2, 0.12 + k * 0.24, 1.25, 0.22, 0.11, 0.16, CRATE, FIXED);
  mound(out, -0.2, 0.48, 1.25, 0.18, 0.1, pickOf(r, PRODUCE));
}
inline void flowers(MeshBuilder& out, Picker& r) {  // :82
  const Rgb zinc{0.55, 0.58, 0.6}, green{0.22, 0.42, 0.16};
  for (int s = 0; s < STEPS; s++) {
    const double x = TABLE_X + TABLE_HX - 0.17 - s * 0.32, y = 0.3 + s * 0.28;
    box(out, x, y - 0.02, 0, 0.16, 0.02, TABLE_HZ, {0.4, 0.3, 0.2}, FIXED);
    if (s > 0) box(out, x, (y - 0.04) / 2, 0, 0.14, (y - 0.04) / 2, TABLE_HZ - 0.05, {0.34, 0.26, 0.18}, FIXED);
    for (int b = 0; b < BUCKETS; b++) {
      const double z = -TABLE_HZ + (b + 0.5) * ((TABLE_HZ * 2) / BUCKETS);
      prism(out, x, z, y, y + 0.26, 0.11, 7, zinc, FIXED, 0.13, false);
      box(out, x, y + 0.34, z, 0.08, 0.08, 0.08, green, FIXED);
      const Rgb c = pickOf(r, BLOOMS);
      mound(out, x, y + 0.4, z, 0.15, 0.14, c, 7);
      for (int k = 0; k < 2; k++) {
        const double a = r() * M_PI * 2;
        const double ty = y + 0.62 + r() * 0.12;
        const V3 tip{x + jsSin(a) * 0.12, ty, z + jsCos(a) * 0.12};
        strut(out, {x, y + 0.36, z}, tip, 0.012, 0.012, green, FIXED, false);
        Rgb pc = c;
        if (!(r() < 0.5)) pc = pickOf(r, BLOOMS);
        prism(out, tip[0], tip[2], tip[1] - 0.03, tip[1] + 0.03, 0.05, 5, pc);
      }
    }
  }
  for (double z : {-1.0, 0.0, 1.0}) {
    prism(out, TABLE_X + TABLE_HX + 0.3, z, 0, 0.3, 0.13, 7, zinc, FIXED, 0.15, false);
    mound(out, TABLE_X + TABLE_HX + 0.3, 0.32, z, 0.18, 0.18, pickOf(r, BLOOMS), 7);
  }
}
inline void cheese(MeshBuilder& out, Picker& r) {  // :116
  static const std::vector<Rgb> rinds = {{0.9, 0.78, 0.4}, {0.94, 0.9, 0.78}, {0.72, 0.5, 0.25}, {0.95, 0.94, 0.88}, {0.55, 0.42, 0.25}};
  for (int i = 0; i < 6; i++) {
    const double z = -1.15 + i * 0.46;
    for (int q = 0; q < 2; q++) {
      const double x = q == 0 ? TABLE_X - 0.22 : TABLE_X + 0.2;
      const int stack = q == 0 ? 2 : 1;
      const Rgb c = pickOf(r, rinds);
      const double rr = 0.13 + r() * 0.06;
      for (int k = 0; k < stack; k++) prism(out, x, z, TABLE_Y + 0.02 + k * 0.1, TABLE_Y + 0.11 + k * 0.1, rr, 10, c);
    }
  }
  for (int i = 0; i < 5; i++) box(out, TABLE_X + TABLE_HX - 0.08, TABLE_Y + 0.04, -1.1 + i * 0.55, 0.05, 0.03, 0.08, {0.96, 0.88, 0.5}, FIXED);
}
inline void bread(MeshBuilder& out, Picker& r) {  // :130
  const Rgb crust{0.72, 0.48, 0.22}, wicker{0.6, 0.46, 0.28};
  for (double z : {-1.0, 0.0, 1.0}) {
    prism(out, TABLE_X - 0.25, z, TABLE_Y, TABLE_Y + 0.25, 0.17, 8, wicker, FIXED, 0.19, false);
    for (int k = 0; k < 6; k++) {
      const double a = ((double)k / 6) * M_PI * 2, ox = jsSin(a) * 0.09, oz = jsCos(a) * 0.09;
      strut(out, {TABLE_X - 0.25 + ox, TABLE_Y + 0.05, z + oz}, {TABLE_X - 0.25 + ox * 2.2, TABLE_Y + 0.7, z + oz * 2.2}, 0.05, 0.05, crust, FIXED);
    }
  }
  for (int i = 0; i < 5; i++) {
    const double z = -1.1 + i * 0.55;
    box(out, TABLE_X + 0.25, TABLE_Y + 0.03, z, 0.2, 0.03, 0.22, wicker, FIXED);
    for (int k = 0; k < 2; k++) mound(out, TABLE_X + 0.25 + (k - 0.5) * 0.18, TABLE_Y + 0.06, z, 0.09, 0.08, r() < 0.5 ? crust : Rgb{0.55, 0.34, 0.16}, 6);
  }
}
inline void fish(MeshBuilder& out, Picker& r) {  // :147
  const Rgb ice{0.92, 0.95, 0.97};
  strut(out, {TABLE_X - TABLE_HX + 0.05, TABLE_Y + 0.25, 0}, {TABLE_X + TABLE_HX - 0.05, TABLE_Y + 0.06, 0}, TABLE_HZ * 2 - 0.05, 0.08, ice, FIXED);
  static const std::vector<Rgb> scales = {{0.62, 0.66, 0.7}, {0.5, 0.55, 0.6}, {0.85, 0.55, 0.5}, {0.4, 0.42, 0.45}};
  for (int i = 0; i < 9; i++) for (int j = 0; j < 3; j++) {
    const double z = -1.2 + i * 0.3, x = TABLE_X - 0.3 + j * 0.3;
    const double y = TABLE_Y + 0.25 - (x - (TABLE_X - TABLE_HX + 0.05)) * 0.19 + 0.05;
    box(out, x, y, z, 0.12, 0.02, 0.04, pickOf(r, scales), FIXED);
  }
  for (int i = 0; i < 4; i++) prism(out, TABLE_X + TABLE_HX - 0.1, -1.2 + i * 0.8, TABLE_Y + 0.08, TABLE_Y + 0.14, 0.04, 6, {0.95, 0.85, 0.2});
}
inline void awning(MeshBuilder& out, const std::array<Rgb, 2>& pair, double y) {  // :158
  for (double x : {-1.05, 1.25}) for (double z : {-1.45, 1.45}) box(out, x, x < 0 ? 1.3 : 1.1, z, 0.025, x < 0 ? 1.3 : 1.1, 0.025, POLE, FIXED);
  const int n = 8; const double w = 3.1 / n;
  for (int i = 0; i < n; i++) {
    const double z = -1.55 + (i + 0.5) * w;
    strut(out, {-1.1, y + 0.45, z}, {1.3, y, z}, w, 0.03, pair[i % 2]);
    box(out, 1.31, y - 0.12, z, 0.01, 0.12, w / 2, pair[i % 2], FIXED);
  }
}
inline void tent(MeshBuilder& out, const Rgb& c, const Rgb& banner) {  // :169
  const Rgb leg{0.85, 0.85, 0.85};
  const double H = 2.25, S = 1.5, cx = 0.55;
  for (double x : {cx - S, cx + S}) for (double z : {-S, S}) box(out, x, H / 2, z, 0.02, H / 2, 0.02, leg, FIXED);
  const double sides[4][4] = {{cx, -S, S, 0.01}, {cx, S, S, 0.01}, {cx - S, 0, 0.01, S}, {cx + S, 0, 0.01, S}};
  for (const auto& s : sides) box(out, s[0], H + 0.1, s[1], s[2], 0.1, s[3], c, FIXED);
  prism(out, cx, 0, H + 0.2, H + 0.75, S * M_SQRT2, 4, c, FIXED, 0.05, true, M_PI / 4);
  box(out, cx + S + 0.012, H + 0.1, 0, 0.004, 0.08, 0.9, banner, FIXED);
}
// :175 the stall's builder for (seed, style): a fresh closure per call
TUNE(double, STALL_WAY, 2.45);   // metres from the middle of every street and path: nobody rides or walks through a stall
template <class Edges> bool stallClear(const Edges& edges, double x, double z) {
  for (const auto& e : edges) for (size_t i = 2; i + 1 < e.points.size(); i += 2) { const double ax = e.points[i - 2], az = e.points[i - 1], dx = e.points[i] - ax, dz = e.points[i + 1] - az, u = std::max(0.0, std::min(1.0, ((x - ax) * dx + (z - az) * dz) / std::max(1e-9, dx * dx + dz * dz))); if (std::hypot(x - ax - dx * u, z - az - dz * u) < STALL_WAY) return false; }
  return true;
}
inline std::function<void(MeshBuilder&)> marketStall(double seed, Style style) {
  return [seed, style](MeshBuilder& out) {
    Picker r = picker(seed);
    // pickTrade
    static const std::vector<std::pair<int, double>> mixP = {{0, 5}, {1, 2}, {2, 2}, {3, 1}, {4, 1}}, mixS = {{0, 6}, {1, 3}, {3, 1}, {2, 1}};
    const auto& mix = style == Style::Paris ? mixP : mixS;
    double tot = 0; for (auto& m : mix) tot += m.second;
    double t = r() * tot;
    int trade = mix[0].first;
    for (auto& m : mix) { t -= m.second; if (t < 0) { trade = m.first; break; } }
    const Rgb cloth = style == Style::Sf ? pickOf(r, CLOTHS) : Rgb{0.32, 0.26, 0.2};
    for (double z : {-TABLE_HZ + 0.15, TABLE_HZ - 0.15}) box(out, TABLE_X, TABLE_Y / 2, z, TABLE_HX - 0.1, TABLE_Y / 2, 0.03, {0.35, 0.3, 0.25}, FIXED);
    box(out, TABLE_X, TABLE_Y - 0.01, 0, TABLE_HX + 0.03, 0.02, TABLE_HZ + 0.05, cloth, FIXED);
    if (style == Style::Sf) box(out, TABLE_X + TABLE_HX + 0.03, TABLE_Y - 0.22, 0, 0.005, 0.22, TABLE_HZ + 0.05, cloth, FIXED);
    else box(out, TABLE_X, 0.4, 0, TABLE_HX - 0.05, 0.38, TABLE_HZ - 0.05, {0.82, 0.8, 0.74}, FIXED);
    if (trade == 0) produce(out, r); else if (trade == 1) flowers(out, r); else if (trade == 2) cheese(out, r); else if (trade == 3) bread(out, r); else fish(out, r);
    box(out, -0.75, 0.2, -1.0, 0.2, 0.2, 0.18, CRATE, FIXED);
    if (style == Style::Sf) { const Rgb tc = pickOf(r, TENTS); const Rgb bc = pickOf(r, CLOTHS); tent(out, tc, bc); }
    else awning(out, pickOf(r, AWNINGS), 2.15);
  };
}
struct HandMarket { double lat, lon; std::optional<double> bearing; double n; Style style; };
inline const std::vector<HandMarket>& handMarketsOf(const std::string& regionId) {  // :190
  static const double FERRY = (324 * M_PI) / 180;
  static const std::vector<HandMarket> sf = {{37.795666, -122.394076, FERRY, 10, Style::Sf}, {37.795012, -122.393476, FERRY, 10, Style::Sf}, {37.77995, -122.41395, (300 * M_PI) / 180, 8, Style::Sf}};
  static const std::vector<HandMarket> none;
  return regionId == "san-francisco" ? sf : none;
}
}  // namespace ms

// ---------------------------------------------------------------- paris/street.ts
namespace ps {
inline const std::set<std::string> PARIS_STREET = {"litter", "recycling", "sanisette", "statue", "bust", "sculpture", "market", "crepes", "glaces", "souvenirs", "painter"};
inline const Rgb STONE{0.8, 0.77, 0.7}, DARK_STONE{0.62, 0.6, 0.55}, BRONZE{0.24, 0.28, 0.23}, VERDIGRIS{0.34, 0.47, 0.41}, MARBLE{0.88, 0.87, 0.83};
struct Picker { uint32_t h; double operator()() { h = (uint32_t)imul((double)(h ^ (h >> 15)), 0x2c1b3c6d) + 0x9e3779b9u; return (double)h / 4294967296.0; } };
inline Picker picker(double seed) { return Picker{toUint32(seed)}; }
inline void litterHoop(MeshBuilder& out) {  // :20
  if (fine::mark(out, fine::HOOP_BIN)) return;   // (port)
  const Rgb steel{0.2, 0.28, 0.24};
  box(out, 0, 0.5, -0.24, 0.022, 0.5, 0.022, steel, FIXED);
  prism(out, 0, 0, 0.92, 0.95, 0.225, 10, steel);
  prism(out, 0, 0, 0.3, 0.92, 0.13, 10, {0.62, 0.74, 0.55}, FIXED, 0.21);
}
inline void cageBin(MeshBuilder& out) {  // :35
  if (fine::mark(out, fine::CAGE_BIN)) return;   // (port)
  const Rgb steel{0.72, 0.73, 0.72}, sack{0.9, 0.91, 0.91};
  const int N = 10;
  auto at = [&](int k, double r, double y) -> V3 { const double a = ((double)k / N) * M_PI * 2; return {jsSin(a) * r, y, jsCos(a) * r}; };
  for (int k = 0; k < N; k++) {
    strut(out, at(k, 0.17, 0.02), at(k, 0.27, 0.42), 0.016, 0.016, steel, FIXED, false);
    strut(out, at(k, 0.27, 0.42), at(k, 0.24, 0.9), 0.016, 0.016, steel, FIXED, false);
  }
  prism(out, 0, 0, 0.0, 0.03, 0.18, N, steel, FIXED, 0.18, false);
  prism(out, 0, 0, 0.88, 0.94, 0.26, N, steel, FIXED, 0.26, false);
  prism(out, 0, 0, 0.06, 0.4, 0.1, 7, sack, FIXED, 0.19, false);
  prism(out, 0, 0, 0.4, 0.86, 0.19, 7, sack, FIXED, 0.16, false);
  prism(out, 0, 0, 0.86, 0.9, 0.16, 7, sack, FIXED, 0.25, false);
  prism(out, 0, 0, 0.9, 0.97, 0.275, 8, sack, FIXED, 0.27, false);
}
inline std::function<void(MeshBuilder&)> glassBell(double seed) {  // :56
  return [seed](MeshBuilder& out) {
    const Rgb green{0.13, 0.27, 0.19};
    const int n = std::fmod(seed, 4.0) == 0 ? 2 : 1;
    for (int i = 0; i < n; i++) {
      const double z = (i - (n - 1) / 2.0) * 1.7;
      if (fine::mark(out, fine::GLASS_BELL, 0, 0, z)) continue;   // (port)
      prism(out, 0, z, 0, 0.12, 0.76, 12, {0.28, 0.28, 0.27});
      prism(out, 0, z, 0.12, 1.45, 0.72, 12, green, FIXED, 0.66);
      prism(out, 0, z, 1.45, 1.75, 0.66, 12, green, FIXED, 0.28);
      for (double a : {M_PI / 2, -M_PI / 2}) box(out, jsSin(a) * 0.7, 1.2, z + jsCos(a) * 0.7, 0.02, 0.09, 0.09, {0.03, 0.03, 0.03}, FIXED);
      box(out, 0.69, 0.72, z, 0.012, 0.22, 0.2, {0.86, 0.87, 0.82}, FIXED);
    }
  };
}
inline void sanisette(MeshBuilder& out) {  // :78
  if (fine::mark(out, fine::SANISETTE)) return;   // (port)
  const Rgb body{0.68, 0.69, 0.66}, rib{0.6, 0.61, 0.58}, band{0.2, 0.22, 0.23}, steel{0.74, 0.76, 0.77};
  const double HX = 0.85, HZ = 1.0;
  box(out, 0, 0.06, 0, HX + 0.03, 0.06, HZ, band, FIXED);
  for (double z : {-HZ, HZ}) prism(out, 0, z, 0, 0.12, HX + 0.03, 12, band, FIXED, HX + 0.03, false);
  box(out, 0, 1.17, 0, HX, 1.05, HZ, body, FIXED);
  for (double z : {-HZ, HZ}) prism(out, 0, z, 0.12, 2.22, HX, 12, body, FIXED, HX, false);
  box(out, 0, 2.38, 0, HX + 0.01, 0.16, HZ, band, FIXED);
  for (double z : {-HZ, HZ}) prism(out, 0, z, 2.22, 2.54, HX + 0.01, 12, band, FIXED, HX + 0.01, false);
  box(out, 0, 2.57, 0, HX + 0.06, 0.03, HZ, {0.5, 0.51, 0.5}, FIXED);
  for (double z : {-HZ, HZ}) prism(out, 0, z, 2.54, 2.6, HX + 0.06, 12, {0.5, 0.51, 0.5}, FIXED, HX + 0.06);
  for (double sx : {-1.0, 1.0}) for (int i = 0; i < 7; i++) {
    const double z = -0.9 + i * 0.3;
    if (sx > 0 && std::fabs(z - 0.25) < 0.55) continue;
    box(out, sx * (HX + 0.005), 1.17, z, 0.006, 1.0, 0.02, rib, FIXED);
  }
  box(out, HX + 0.012, 1.08, 0.25, 0.01, 1.0, 0.46, steel, FIXED);
  box(out, HX + 0.018, 1.08, -0.13, 0.006, 0.98, 0.012, {0.5, 0.52, 0.53}, FIXED);
  box(out, HX + 0.02, 1.85, 0.86, 0.008, 0.05, 0.05, {0.2, 0.75, 0.35}, EMIT);
  box(out, HX + 0.015, 1.4, 0.86, 0.006, 0.22, 0.1, {0.9, 0.9, 0.88}, FIXED);
  for (double sx : {-1.0, 1.0}) {
    const double x = sx * (HX + 0.02);
    box(out, x, 2.38, -0.35, 0.006, 0.09, 0.32, {0.92, 0.92, 0.9}, FIXED);
    const std::pair<double, Rgb> ic[3] = {{0.2, {0.25, 0.5, 0.8}}, {0.42, {0.85, 0.3, 0.45}}, {0.64, {0.25, 0.5, 0.8}}};
    for (const auto& p : ic) box(out, x, 2.38, p.first, 0.006, 0.09, 0.08, p.second, FIXED);
  }
  const double zEnd = -HZ - HX;
  box(out, 0, 1.0, zEnd + 0.03, 0.22, 0.42, 0.03, {0.15, 0.16, 0.17}, FIXED);
  box(out, 0, 0.78, zEnd - 0.04, 0.16, 0.03, 0.07, steel, FIXED);
  box(out, 0, 1.12, zEnd - 0.03, 0.025, 0.06, 0.05, steel, FIXED);
  box(out, 0, 1.55, zEnd + 0.01, 0.06, 0.08, 0.008, {0.15, 0.45, 0.85}, FIXED);
}
inline void figure(MeshBuilder& out, double y, double h, const Rgb& c, double seed) {  // :130
  Picker r = picker(seed);
  const double stride = 0.07 * h;
  for (double s : {-1.0, 1.0}) prism(out, 0, s * stride, y, y + h * 0.48, h * 0.055, 6, c, FIXED, h * 0.07);
  prism(out, 0, 0, y + h * 0.2, y + h * 0.56, h * 0.15, 8, c, FIXED, h * 0.115);
  prism(out, 0, 0, y + h * 0.56, y + h * 0.82, h * 0.115, 8, c, FIXED, h * 0.125);
  prism(out, 0, 0, y + h * 0.82, y + h * 0.87, h * 0.05, 6, c);
  prism(out, 0, 0, y + h * 0.87, y + h * 0.99, h * 0.065, 8, c, FIXED, h * 0.05);
  const double sh = y + h * 0.79;
  strut(out, {0, sh, -h * 0.13}, {0.02 * h, y + h * 0.52, -h * 0.17}, h * 0.05, h * 0.05, c);
  const double pose = r();
  if (pose < 0.4) strut(out, {0, sh, h * 0.13}, {h * 0.2, y + h * 0.98, h * 0.2}, h * 0.05, h * 0.05, c);
  else if (pose < 0.7) strut(out, {0, sh, h * 0.13}, {h * 0.28, sh, h * 0.15}, h * 0.05, h * 0.05, c);
  else strut(out, {0, sh, h * 0.13}, {h * 0.02, y + h * 0.52, h * 0.17}, h * 0.05, h * 0.05, c);
}
inline void plinth(MeshBuilder& out, double w, double h, const Rgb& c = STONE) {  // :153
  prism(out, 0, 0, 0, 0.25, w * 1.35, 4, DARK_STONE);
  prism(out, 0, 0, 0.25, h - 0.15, w, 4, c);
  prism(out, 0, 0, h - 0.15, h, w * 1.15, 4, DARK_STONE);
}
inline std::function<void(MeshBuilder&)> statue(double seed) {  // :159
  return [seed](MeshBuilder& out) {
    if (fine::collecting) { stand_in::statue(out, seed); return; }   // (port)
    Picker r = picker(seed);
    const bool white = r() < 0.3;
    const double h = 2.1 + r() * 0.9;
    const double py = 1.6 + r() * 1.8;
    plinth(out, 0.9 + r() * 0.3, py);
    Rgb c = white ? MARBLE : (r() < 0.35 ? VERDIGRIS : BRONZE);
    figure(out, py, h, c, seed);
  };
}
inline std::function<void(MeshBuilder&)> bust(double seed) {  // :171
  return [seed](MeshBuilder& out) {
    if (fine::collecting) { stand_in::bust(out, seed); return; }   // (port)
    const Rgb c = std::fmod(seed, 3.0) == 0 ? MARBLE : BRONZE;
    prism(out, 0, 0, 0, 0.2, 0.55, 4, DARK_STONE);
    prism(out, 0, 0, 0.2, 1.45, 0.3, 4, STONE, FIXED, 0.36);
    prism(out, 0, 0, 1.45, 1.55, 0.42, 4, DARK_STONE);
    prism(out, 0, 0, 1.55, 1.95, 0.27, 8, c, FIXED, 0.17);
    prism(out, 0, 0, 1.95, 2.05, 0.08, 6, c);
    prism(out, 0, 0, 2.05, 2.32, 0.13, 8, c, FIXED, 0.1);
  };
}
inline std::function<void(MeshBuilder&)> sculpture(double seed) {  // :183
  return [seed](MeshBuilder& out) {
    Picker r = picker(seed);
    static const Rgb cs[5] = {BRONZE, {0.56, 0.57, 0.58}, MARBLE, {0.42, 0.26, 0.18}, {0.72, 0.16, 0.12}};
    const int hue = (int)std::floor(r() * 5); const Rgb c = fine::collecting && hue == 2 ? stand_in::GREY_STONE : cs[hue];   // (port: no white blocks)
    prism(out, 0, 0, 0, 0.5, 1.0, 4, fine::collecting ? stand_in::BASE : STONE);
    const int kind = (int)std::floor(r() * 3);
    if (kind == 0) {
      double y = 0.5;
      for (int i = 0; i < 3; i++) {
        const double h = 0.6 + r() * 0.5;
        const double R = 0.3 + r() * 0.4;
        const double a = (r() - 0.5) * 0.2, b = (r() - 0.5) * 0.2;
        const double r1 = R * (0.6 + r() * 0.6);
        prism(out, a, b, y, y + h, R, 8, c, FIXED, r1);
        y += h;
      }
    } else if (kind == 1) {
      const double R = 1.1; const int n = 12;
      for (int i = 0; i < n; i++) {
        const double a = ((double)i / n) * M_PI * 2, b = ((double)(i + 1) / n) * M_PI * 2;
        strut(out, {0, 0.5 + R + jsCos(a) * R, jsSin(a) * R}, {0, 0.5 + R + jsCos(b) * R, jsSin(b) * R}, 0.2, 0.2, c);
      }
    } else {
      strut(out, {0, 0.5, -0.35}, {0.5, 3.4, 0.35}, 0.5, 0.14, c);
      strut(out, {0, 0.5, 0.45}, {-0.3, 2.3, 0.2}, 0.3, 0.14, c);
    }
  };
}
inline const std::vector<Rgb> GOODS = {{0.82, 0.22, 0.12}, {0.9, 0.56, 0.12}, {0.86, 0.76, 0.2}, {0.36, 0.56, 0.18}, {0.2, 0.42, 0.14}, {0.56, 0.16, 0.3}, {0.62, 0.42, 0.22}, {0.88, 0.84, 0.7}};
inline void canopy(MeshBuilder& out, const std::array<Rgb, 2>& pair, double y) {  // :228
  const int n = 8; const double w = 3.1 / n;
  for (int i = 0; i < n; i++) {
    const double z = -1.55 + (i + 0.5) * w;
    strut(out, {-1.1, y + 0.45, z}, {1.3, y, z}, w, 0.03, pair[i % 2]);
    box(out, 1.31, y - 0.12, z, 0.01, 0.12, w / 2, pair[i % 2], FIXED);
  }
}
inline std::function<void(MeshBuilder&)> stand(const std::string& kind, double seed) {  // :241
  return [kind, seed](MeshBuilder& out) {
    Picker r = picker(seed);
    Rgb body, trim;
    if (kind == "crepes") { body = {0.42, 0.14, 0.13}; trim = {0.86, 0.8, 0.62}; }
    else if (kind == "glaces") { body = {0.94, 0.86, 0.8}; trim = {0.84, 0.42, 0.52}; }
    else { body = {0.14, 0.25, 0.42}; trim = {0.86, 0.84, 0.76}; }
    box(out, -0.1, 1.15, 0, 1.0, 1.15, 1.45, body, FIXED);
    box(out, -0.1, 2.38, 0, 1.1, 0.08, 1.55, trim, FIXED);
    box(out, 0.95, 1.55, 0, 0.02, 0.5, 1.2, {0.16, 0.14, 0.12}, FIXED);
    box(out, 1.05, 1.02, 0, 0.12, 0.03, 1.3, trim, FIXED);
    box(out, -0.1, 2.68, 0, 0.9, 0.24, 0.02, trim, FIXED);
    canopy(out, kind == "crepes" ? std::array<Rgb, 2>{{{0.72, 0.14, 0.12}, {0.92, 0.9, 0.85}}} : kind == "glaces" ? std::array<Rgb, 2>{{{0.84, 0.42, 0.52}, {0.94, 0.9, 0.85}}} : std::array<Rgb, 2>{{{0.14, 0.26, 0.5}, {0.9, 0.9, 0.86}}}, 2.1);
    if (kind == "souvenirs") {
      for (double z : {-1.0, 0.0, 1.0}) {
        box(out, 1.6, 0.7, z, 0.02, 0.7, 0.3, {0.2, 0.2, 0.2}, FIXED);
        for (int k = 0; k < 4; k++) box(out, 1.63, 0.35 + k * 0.28, z, 0.015, 0.11, 0.26, GOODS[(size_t)std::floor(r() * (double)GOODS.size())], FIXED);
      }
    }
  };
}
inline std::function<void(MeshBuilder&)> painter(double seed) {  // :267
  return [seed](MeshBuilder& out) {
    Picker r = picker(seed);
    const Rgb wood{0.46, 0.34, 0.22};
    const auto& pair = ms::AWNINGS[(size_t)std::floor(r() * (double)ms::AWNINGS.size())];
    box(out, -0.5, 1.05, -0.5, 0.018, 1.05, 0.018, {0.75, 0.75, 0.74}, FIXED);
    for (int i = 0; i < 8; i++) {
      const double a = ((double)i / 8) * M_PI * 2;
      strut(out, {-0.5, 2.3, -0.5}, {-0.5 + jsSin(a) * 1.15, 1.95, -0.5 + jsCos(a) * 1.15}, 0.7, 0.02, pair[i % 2]);
    }
    for (double z : {-0.25, 0.25}) strut(out, {0.4, 0, z}, {0.3, 1.6, 0}, 0.03, 0.03, wood);
    strut(out, {0.05, 0, 0}, {0.3, 1.6, 0}, 0.03, 0.03, wood);
    box(out, 0.36, 1.15, 0, 0.012, 0.36, 0.3, {0.92, 0.9, 0.84}, FIXED);
    for (int k = 0; k < 5; k++) {
      const double a = 0.95 + r() * 0.42, b = -0.22 + r() * 0.44, c = 0.03 + r() * 0.06, d = 0.03 + r() * 0.07;
      box(out, 0.375, a, b, 0.005, c, d, GOODS[(size_t)std::floor(r() * (double)GOODS.size())], FIXED);
    }
    box(out, -0.15, 0.27, 0.1, 0.14, 0.02, 0.14, wood, FIXED);
    box(out, -0.15, 0.13, 0.1, 0.02, 0.13, 0.02, wood, FIXED);
    for (int k = 0; k < 3; k++) {
      const Rgb c = GOODS[(size_t)std::floor(r() * (double)GOODS.size())];
      box(out, -0.85, 0.3, 0.1 + k * 0.5, 0.012, 0.3, 0.2, {0.3, 0.22, 0.14}, FIXED);
      box(out, -0.837, 0.3, 0.1 + k * 0.5, 0.004, 0.25, 0.16, c, FIXED);
    }
  };
}
inline const Model litterHoopM{"litterHoop", [](MeshBuilder& o) { litterHoop(o); }, false, {}};
inline const Model cageBinM{"cageBin", [](MeshBuilder& o) { cageBin(o); }, false, {}};
inline const Model sanisetteM{"sanisette", [](MeshBuilder& o) { sanisette(o); }, false, {}};
/** parisStreetModel (:263): a stable Model (memo hits) or a fresh closure (`fn`); false when the kind has none */
struct StreetModel { const Model* stable = nullptr; std::function<void(MeshBuilder&)> fn; explicit operator bool() const { return stable || fn; } };
inline StreetModel parisStreetModel(const std::string& kind, double seed) {
  StreetModel m;
  if (kind == "litter") { m.stable = std::fmod(seed, 10.0) < 6 ? &cageBinM : &litterHoopM; }
  else if (kind == "recycling") m.fn = glassBell(seed);
  else if (kind == "sanisette") m.stable = &sanisetteM;
  else if (kind == "statue") m.fn = statue(seed);
  else if (kind == "bust") m.fn = bust(seed);
  else if (kind == "sculpture") m.fn = sculpture(seed);
  else if (kind == "crepes" || kind == "glaces" || kind == "souvenirs") m.fn = stand(kind, seed);
  else if (kind == "painter") m.fn = painter(seed);
  return m;
}
}  // namespace ps

// ---------------------------------------------------------------- wild-posting.ts
namespace wp {
TUNE(double, RATE, 0.035); TUNE(double, RATE_BLANK, 0.12); TUNE(double, MIN_WALL, 6); TUNE(double, MARGIN, 0.22);
TUNE(double, BILL_HW, 0.3); TUNE(double, BILL_HH, 0.44); TUNE(double, BILL_Y, 1.45); TUNE(double, FLYER_HW, 0.108); TUNE(double, FLYER_HH, 0.14); TUNE(double, FLYER_Y0, 1.05); TUNE(double, FLYER_Y1, 1.7); TUNE(double, FLYER_SPREAD, 1.4);
TUNE(double, LIFT, 0.03); TUNE(double, LAYER, 0.005); TUNE(double, TILT, 0.16); TUNE(double, ROW_TILT, 0.025); TUNE(double, JITTER, 0.025); TUNE(double, OVERLAP, 0.04);
TUNE(int, VARIANTS, 12);
inline const std::set<std::string> WILD_STYLES = {"haussmann", "marais", "brick", "tenement", "bauhaus", "brutalist", "towerblock", "stucco", "sfapartment", "victorian", "edwardian", "chinatown"};
inline double h01(double v, double i) { return (double)((uint32_t)imul((double)(toInt32(v * 2654435761.0) ^ imul(i + 1, 0x9e3779b1)), 0x85ebca6b) % 1000) / 1000; }
inline void wildPosting(MeshBuilder& out, int v) {  // :36 (affiche faces only: no geometry)
  const int habit = v % 4;
  if (habit <= 1) {
    const int n = 2 + (v * 3) % 4;
    const int odd = v % 5 == 0 ? (v >> 1) % n : -1;
    for (int i = 0; i < n; i++) {
      AfficheFace& f = afficheFace(out, "portrait", (i - (n - 1) / 2.0) * BILL_HW * 2 * (1 - OVERLAP), BILL_Y + (h01(v, i + 30) - 0.5) * 2 * JITTER, LIFT + (i == odd ? LAYER : 0), 0, 1, BILL_HW, BILL_HH, v, false, std::string("event"));
      f.k = i == odd ? 2 : 0;
      f.tilt = (h01(v, i + 50) - 0.5) * 2 * ROW_TILT;
    }
    if (habit == 1) {
      const int m = std::max(1, n - 1);
      for (int i = 0; i < m; i++) afficheFace(out, "portrait", (i - (m - 1) / 2.0) * BILL_HW * 2 + BILL_HW * 0.4, BILL_Y + BILL_HH * 2, LIFT + LAYER, 0, 1, BILL_HW, BILL_HH, v, false, std::string("event")).k = 1;
    }
    for (int i = 0; i < v % 3; i++) {
      AfficheFace& f = afficheFace(out, "flyer", (h01(v, i) - 0.5) * n * BILL_HW * 1.6, BILL_Y - BILL_HH * 0.5 + h01(v, i + 5) * 0.4, LIFT + LAYER * 2, 0, 1, FLYER_HW, FLYER_HH, v * 7 + i, false);
      f.tilt = (h01(v, i + 11) - 0.5) * 2 * TILT;
    }
    return;
  }
  const int n = 3 + v % 4;
  if (habit == 3) afficheFace(out, "portrait", (h01(v, 40) - 0.5) * 0.6, BILL_Y, LIFT, 0, 1, BILL_HW, BILL_HH, v, false, std::string("event"));
  for (int i = 0; i < n; i++) {
    AfficheFace& f = afficheFace(out, "flyer", (h01(v, i) - 0.5) * FLYER_SPREAD, FLYER_Y0 + h01(v, i + 9) * (FLYER_Y1 - FLYER_Y0), LIFT + LAYER * (i + 1), 0, 1, FLYER_HW, FLYER_HH, v * 7 + i, false);
    f.tilt = (h01(v, i + 17) - 0.5) * 2 * TILT;
  }
}
inline const std::vector<Model>& WILD_MODELS() {  // :75
  static const std::vector<Model> m = [] {
    std::vector<Model> v;
    v.reserve(VARIANTS);
    for (int i = 0; i < VARIANTS; i++) v.push_back(Model{"wildPosting", [i](MeshBuilder& o) { wildPosting(o, i); }, false, {}});
    return v;
  }();
  return m;
}
}  // namespace wp

}  // namespace geo
