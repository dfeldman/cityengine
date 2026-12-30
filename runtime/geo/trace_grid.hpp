// trace_grid.hpp — the height grid the light is traced through (docs/archive/runtime/TRACED.md): two square windows that follow the rider, 1024 x 1024 cells each:
// FINE 0.5 m (512 m across) and COARSE 4 m (4096 m across). Headless: no engine types. Frame: the meshes' own (x east, z north, y up, metres).
//
//   workers:  TileRaster r(...); r.add(mesh...); r.crown(...); grid.put(id, r.finish())      grid.drop(id)
//   main:     grid.update(x, z, budgetMs)  ->  grid.fine.dirty / grid.coarse.dirty, .valid, .H .V .C .mip   (geo/trace_grid.hpp GridWindow)
//   riding:   grid.ground(x, z, nearY)  grid.solid(x, z, y0, y1)  grid.normal(x, z, nearY)            (main thread)
//
// ADDRESSING. Texel of a world cell = (floor(x / cell) & 1023, floor(z / cell) & 1023): nothing moves when the rider does, only the blocks (32 x 32 cells) that
// come into the window are written over the ones that left. `valid` is the part of the world the arrays hold right now (cells, block aligned): outside it, ask
// the coarse window, and outside that, the sky.
//
// GPU LAYOUT, per window (all integer formats, read with texelFetch: a half float has 6 cm steps at 100 m):
//   H  RGBA16UI 1024²  ground | solid top | deck top | deck underside.   metres = v / 64 - 256;  0 = none (ground is never 0 inside `valid`)
//   V  RGBA8UI  1024²  crown bottom | crown top (above the cell's ground, v / 4 m; top 0 = no crown) | density << 4 | kind | solid cover << 4 | deck cover (0..15)
//   C  RG16UI   1024²  colour of the ground (of the deck where there is one) | colour of the solid (of the crown where there is no solid; green's lowest bit: whose()), RGB 5-6-5, display values
//   M  R16UI     512²  10 levels: the highest of solid, deck, crown and ground of the block, same units as H (0 = nothing known)
// A "deck" is anything one can pass under: bridges, overpasses, arches, canopies, the Eiffel Tower between its feet. Cover: of a solid, how much of the cell it fills seen from above; of a deck,
// how much of the height between underside and top is filled (1 = open ironwork .. 15 = full): a density for a ray that crosses it, not an opacity.
// Kind 15 inside `valid` = no tile built there yet: rough ground, no solids; ask the coarse window for what stands there. Dirty rectangles hold until the next
// update() and never cross the wrap.
#pragma once
#include <zlib.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace geo::trace {

// ---- tunables --------------------------------------------------------------------------------------------------------------------------------------
constexpr int N = 1024, B = 32, NB = N / B, BB = B * B;      // cells a side, cells a block side, blocks a side
constexpr double FINE = 0.5, COARSE = 4.0;                   // cell sizes (m); COARSE / FINE cells go into one
constexpr int DOWN = (int)(COARSE / FINE);
constexpr double Y0 = -256, YK = 64;                         // H: v = (y - Y0) * YK
constexpr double STAND = 1.2;                                // a span whose underside is lower than this over the ground stands on it (nobody passes under)
constexpr double STAND_LM = 3.0;                             // ... for a landmark outside its tile, whose ground is only known roughly
constexpr double FOLD = 0.35;                                // a solid no higher than this is paving: it becomes the ground
constexpr double GAP = 0.4;                                  // floating spans nearer than this are one
constexpr double SPANDREL = 8;                             // a deck and what carries it, this far apart, are one body
constexpr double TWO_LEVELS = 2.5;                          // this much of anything above a road deck is another level
constexpr double DECK_THICK = 0.8;                           // a bridge deck drawn without an underside
constexpr double HANG = 6, HANG_STEP = 4;                    // float_(): a landmark's body whose walls end this far over the ground; the step between cells of one body
constexpr double PAINT = 0.6;                                // layers of ground this near one another: the one painted last shows, else the highest
constexpr double UNDERPASS = 2.2;                            // a carriageway this far under the ground above it: the ground above is a deck
constexpr int THIN_COVER = 5;                                // posts, rails, trunks, fences (of 15)
constexpr double WALL_NY = 0.3;                              // |normal y| under this is a wall: it has no area from above, its foot line is walked instead
constexpr double STEP_UP = 0.6;                              // ground(): what the rider can stand on is at most this far over nearY
constexpr int RIDE_COVER = 8;                                // ground(): the least cover one can stand on
constexpr double CROWN_R_MAX = 9;

enum Kind : uint8_t { PAVED = 0, ROAD, PAVEMENT, GRASS, SAND, WATER, DIRT, OVER = 8, UNBUILT = 15 };  // V.b & 15. UNBUILT: no tile here yet, the coarse ground stands in. OVER + kind: only while composing, a way
// that reaches into a neighbour's square (a tile draws the whole length of the ways that begin in it)
enum Cls : uint8_t { SKIP, GROUND, SOLID, THIN, DECK };
struct Info { Cls cls = SKIP; Kind kind = PAVED; uint8_t pri = 0; float r = 1, g = 1, b = 1; bool plain = false; };  // r g b: what a vertex colour is multiplied by (plain: the vertex colour is no colour but a code)

inline uint16_t encY(double y) { const double v = (y - Y0) * YK + 0.5; return v < 1 ? 1 : v > 65535 ? 65535 : (uint16_t)v; }
inline double decY(uint16_t v) { return v / YK + Y0; }
inline uint16_t rgb565(float r, float g, float b) {
  const auto q = [](float v, float m) { return (int)(std::min(1.f, std::max(0.f, v)) * m + 0.5f); };
  return (uint16_t)((q(r, 31) << 11 | q(g, 63) << 5 | q(b, 31)) & ~0x20);
}
/** green's lowest bit says whose colour a solid's is: 1 a landmark's, with no row of windows guessed on it in a reflection (shaders/traced.gdshaderinc tr_hitLight) */
inline uint16_t whose(uint16_t c, bool landmark) { return (uint16_t)(landmark ? c | 0x20 : c & ~0x20); }
inline bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
inline int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
inline int64_t bkey(int bx, int bz) { return ((int64_t)bx << 32) ^ (uint32_t)bz; }

// ---- what a mesh is, from its name and material (ground_port.h Part / tile.hpp TileMesh) -----------------------------------------------------------------
// page means: public/roads/*.png (their vertex colours carry codes), public/facades/walls/*.png
constexpr uint8_t PRI_WAY = 7, LANDMARK = 1;   // (LANDMARK: the pri of a solid that may hang in the air without an underside: float_())
inline Info roadInfo(const std::string& mat) {
  Info i; i.cls = GROUND; const size_t a = 5, e = mat.find(':', a); const std::string s = mat.substr(a, e == std::string::npos ? e : e - a);
  struct R { const char* n; Kind k; float r, g, b; };
  static const R t[] = {{"asphalt", ROAD, 66, 66, 67}, {"brick", PAVED, 138, 74, 60}, {"cobblestone", ROAD, 102, 99, 96}, {"concrete", PAVED, 146, 144, 140}, {"dirt", DIRT, 105, 90, 74},
                        {"grass", GRASS, 75, 97, 52}, {"gravel", DIRT, 140, 137, 133}, {"sand", SAND, 193, 173, 138}, {"sheet", PAVED, 112, 104, 95}, {"wood", PAVED, 117, 91, 63}};
  i.kind = PAVED; float r = 120, g = 118, b = 112;
  for (const R& q : t) if (s == q.n) { i.kind = q.k; r = q.r; g = q.g; b = q.b; }
  i.plain = true; i.r = r / 255; i.g = g / 255; i.b = b / 255;
  const auto layer = [&](const char* l) { return mat.find(std::string(":layer:") + l) != std::string::npos; };   // (ground_port.h PRI_*: the later is painted over the earlier, whatever their heights)
  if (layer("carriage")) { i.pri = PRI_WAY; i.kind = ROAD; } else i.pri = layer("trail") ? 5 : layer("corridor") ? 4 : layer("square-") ? 3 : layer("beach") ? 2 : layer("") ? 1 : 0;
  return i;
}
/** a tile's building mesh, by wall style ("" = the plain ground of --simple) */
inline Info wallInfo(const std::string& style) {
  Info i; if (style.empty()) { i.cls = GROUND; i.kind = GRASS; return i; }
  i.cls = SOLID; i.r = 0.94f; i.g = 0.92f; i.b = 0.89f;   // (every page is a near-white relief; the paint is in the vertex colour)
  if (starts(style, "tenement")) { i.r = 0.81f; i.g = 0.73f; i.b = 0.69f; }
  return i;
}
inline Info partInfo(const std::string& name, const std::string& mat) {
  Info i;
  if (starts(name, "ground:distant") || starts(name, "ground:far") || starts(name, "markings:") || starts(name, "overhead:") || starts(name, "wires:") || starts(name, "rotor:") || starts(name, "clockhands") || starts(name, "tunnel:") || starts(name, "wake:") || starts(name, "arcades:fine:")) return i;
  if (starts(name, "landmark_") && name.find('~') != std::string::npos) return i;   // a landmark's coarser models (geo/lm_level.hpp)
  if (starts(mat, "road:")) {
    i = roadInfo(mat);
    if (starts(name, "lidroad:") || mat.find(":lidtop") != std::string::npos) i.cls = DECK; else if (starts(name, "flatroad:")) i.pri = PRI_WAY;
    return i;
  }
  if (mat == "facade:brutalist:pavement" || mat == "facade:brutalist:ground") { i.cls = GROUND; i.kind = PAVEMENT; i.pri = mat == "facade:brutalist:pavement" ? 9 : 1; i.r = 0.89f; i.g = 0.89f; i.b = 0.87f; return i; }
  if (mat == "water") { i.cls = GROUND; i.kind = WATER; i.pri = 10; i.plain = true; i.r = 0.16f; i.g = 0.22f; i.b = 0.22f; return i; }
  if (mat == "cartoonStatic") { if (starts(name, "courts:")) { i.cls = GROUND; i.kind = PAVED; i.pri = 6; } else i.cls = starts(name, "lmextruded:") || starts(name, "ivy:") ? SKIP : starts(name, "skyline:") ? SOLID : THIN; return i; }
  if (mat == "goods") { i.cls = THIN; i.plain = true; i.r = 0.34f; i.g = 0.24f; i.b = 0.13f; return i; }   // goods_port.h (codes as well)
  if (mat == "furniture") { i.cls = THIN; i.plain = true; i.r = 0.24f; i.g = 0.28f; i.b = 0.22f; return i; }   // furniture_port.h (its vertex colours are a code)
  if (mat == "cartoonDeck" || mat == "cartoonBridge") { i.cls = DECK; return i; }
  if (mat == "cartoonLandmark" || mat == "cartoonLandmarkPlain") { i.cls = SOLID; i.pri = LANDMARK; return i; }
  if (mat == "cartoonQuay" || mat == "rockFace" || mat == "cartoonBoat") { i.cls = SOLID; if (mat == "rockFace") { i.r = 0.45f; i.g = 0.43f; i.b = 0.4f; } return i; }
  if (mat == "cartoonInst" || mat == "courtGlass" || starts(mat, "roadSign:") || mat == "metroSign") { i.cls = THIN; return i; }
  return i;   // shadows, glow, flags, posters, lettering, fountains, grass masks
}

// ---- one block of 32 x 32 cells ----------------------------------------------------------------------------------------------------------------------
struct Block {
  uint16_t h[4][BB]; uint16_t c[2][BB]; uint8_t v[5][BB];   // planes in the GPU channels' order; row = z, column = x (v[4]: the ground's paint order, for composing)
  void clear() { std::memset(this, 0, sizeof *this); std::memset(v[2], UNBUILT, BB); }
};
constexpr size_t RAW = sizeof(Block);
using Packed = std::vector<uint8_t>;
/** heights as differences along the row, low and high bytes apart, then deflate (level 1): about a tenth */
inline std::shared_ptr<const Packed> pack(const Block& b) {
  static thread_local std::vector<uint8_t> t; t.resize(RAW); uint8_t* o = t.data();
  for (int p = 0; p < 6; p++) { const uint16_t* s = p < 4 ? b.h[p] : b.c[p - 4]; uint16_t last = 0; for (int i = 0; i < BB; i++) { const uint16_t d = (uint16_t)(s[i] - last); last = s[i]; o[i] = (uint8_t)d; o[i + BB] = (uint8_t)(d >> 8); } o += 2 * BB; }
  std::memcpy(o, b.v, sizeof b.v);
  uLongf n = compressBound(RAW); auto r = std::make_shared<Packed>(n); compress2(r->data(), &n, t.data(), RAW, 1); r->resize(n); r->shrink_to_fit(); return r;
}
inline void unpack(const Packed& p, Block& b) {
  static thread_local std::vector<uint8_t> t; t.resize(RAW); uLongf n = RAW; uncompress(t.data(), &n, p.data(), p.size()); const uint8_t* s = t.data();
  for (int q = 0; q < 6; q++) { uint16_t* d = q < 4 ? b.h[q] : b.c[q - 4]; uint16_t last = 0; for (int i = 0; i < BB; i++) { last = (uint16_t)(last + (s[i] | s[i + BB] << 8)); d[i] = last; } s += 2 * BB; }
  std::memcpy(b.v, s, sizeof b.v);
}
/** what one source (a tile, a ring landmark) lays on the grid */
struct Patch { std::map<int64_t, std::shared_ptr<const Packed>> fine, coarse; double rasterMs = 0; size_t bytes = 0, tris = 0; };

/** puts one more source's block on another. The base ground of a cell only ever comes from one of them, the tile whose square it is in; ways lie over it. */
inline void overlay(Block& d, const Block& s) {
  for (int i = 0; i < BB; i++) {
    const int sk = s.v[2][i] & 15, dk = d.v[2][i] & 15;
    if (sk != UNBUILT) {
      if (dk == UNBUILT) { d.h[0][i] = s.h[0][i]; if (!d.h[2][i]) d.c[0][i] = s.c[0][i]; d.v[4][i] = s.v[4][i]; d.v[2][i] = (uint8_t)((d.v[2][i] & 0xf0) | sk); }
      else {
        const int sh = s.h[0][i], dh = d.h[0][i]; const bool own = sk < OVER || dk < OVER, take = std::abs(sh - dh) <= (int)(PAINT * YK) && s.v[4][i] != d.v[4][i] ? s.v[4][i] > d.v[4][i] : sh != dh ? sh > dh : s.c[0][i] > d.c[0][i];
        const int low = std::min(sh, dh), high = std::max(sh, dh), lowKind = (sh < dh ? sk : dk) & 7, lowIsWay = (sh < dh ? s : d).v[4][i] == PRI_WAY;
        if (lowIsWay && lowKind == ROAD && high - low > (int)(UNDERPASS * YK)) {   // a way under the neighbour's ground: that ground is a deck
          const uint16_t hc = sh > dh ? s.c[0][i] : d.c[0][i], lc = sh > dh ? d.c[0][i] : s.c[0][i]; d.h[0][i] = (uint16_t)low; if (!d.h[2][i]) { d.h[2][i] = (uint16_t)high; d.h[3][i] = (uint16_t)(high - (int)(DECK_THICK * YK)); d.c[0][i] = hc; d.v[3][i] |= 15; } else if (d.c[0][i] == 0) d.c[0][i] = lc;
          d.v[4][i] = PRI_WAY; d.v[2][i] = (uint8_t)((d.v[2][i] & 0xf0) | lowKind | (own ? 0 : OVER));
        } else { if (take) { if (!d.h[2][i]) d.c[0][i] = s.c[0][i]; d.h[0][i] = s.h[0][i]; d.v[4][i] = s.v[4][i]; } d.v[2][i] = (uint8_t)((d.v[2][i] & 0xf0) | ((take ? sk : dk) & 7) | (own ? 0 : OVER)); }
      }
    }
    uint16_t top = d.h[1][i]; const uint16_t st = s.h[1][i]; int cov = d.v[3][i] >> 4;
    if (st > top || (st == top && st && s.c[1][i] > d.c[1][i])) { if (st > top) { top = st; cov = s.v[3][i] >> 4; } d.c[1][i] = s.c[1][i]; } else if (!top && !st && s.v[1][i] && (!d.v[1][i] || s.c[1][i] > d.c[1][i])) d.c[1][i] = s.c[1][i];
    d.h[1][i] = top;
    int dc = d.v[3][i] & 15;
    if (s.h[2][i]) {
      const uint16_t u = s.h[3][i], t = s.h[2][i]; const int sc = s.v[3][i] & 15;
      if (!d.h[2][i]) { d.h[2][i] = t; d.h[3][i] = u; dc = sc; d.c[0][i] = s.c[0][i]; }
      else {   // two floating things: one from the lower underside to the higher top, as dense as they fill it
        const int a0 = d.h[3][i], a1 = d.h[2][i], lo = std::min<int>(a0, u), hi = std::max<int>(a1, t), both = std::max(0, std::min<int>(a1, t) - std::max<int>(a0, u));
        const int fill = (a1 - a0) * dc + (t - u) * sc - both * std::min(dc, sc);
        if (t > a1) d.c[0][i] = s.c[0][i];
        d.h[2][i] = (uint16_t)hi; d.h[3][i] = (uint16_t)lo; dc = std::max(1, std::min(15, fill / std::max(1, hi - lo)));
      }
    }
    d.v[3][i] = (uint8_t)(cov << 4 | dc);
    if (s.v[1][i]) { d.v[0][i] = d.v[1][i] ? std::min(d.v[0][i], s.v[0][i]) : s.v[0][i]; d.v[1][i] = std::max(d.v[1][i], s.v[1][i]); d.v[2][i] = (uint8_t)(std::max(d.v[2][i] & 0xf0, s.v[2][i] & 0xf0) | (d.v[2][i] & 15)); }
  }
}
/** after the last overlay: a deck inside or on a solid is part of it */
inline void settle(Block& d) {
  const int gap = (int)(GAP * YK), fold = (int)(FOLD * YK);
  for (int i = 0; i < BB; i++) {
    const bool built = (d.v[2][i] & 15) != UNBUILT; int cov = d.v[3][i] >> 4, dc = d.v[3][i] & 15;
    if (built && d.h[1][i] && d.h[1][i] <= d.h[0][i] + (cov >= RIDE_COVER ? fold : 1)) { if (d.h[1][i] > d.h[0][i]) { d.h[0][i] = d.h[1][i]; if (!d.h[2][i]) d.c[0][i] = d.c[1][i]; } d.h[1][i] = 0; cov = 0; if (!d.v[1][i]) d.c[1][i] = 0; }
    if (d.h[2][i] && built && d.h[2][i] <= d.h[0][i] + 2) { d.h[2][i] = d.h[3][i] = 0; dc = 0; }
    if (d.h[2][i] && d.h[1][i] && cov >= RIDE_COVER && d.h[3][i] <= d.h[1][i] + gap) { if (dc >= RIDE_COVER || d.h[2][i] <= d.h[1][i]) { d.h[1][i] = std::max(d.h[1][i], d.h[2][i]); d.h[2][i] = d.h[3][i] = 0; dc = 0; } else d.h[3][i] = d.h[1][i]; }
    d.v[3][i] = (uint8_t)(cov << 4 | dc);
  }
}

// ---- the whole city, roughly: terrain posts and the far massing's roofs (public/cities/<city>/v3/farmass.bin, optional) -----------------------------------------
struct FarField {
  double x0 = 0, z0 = 0, step = 0; long cols = 0, rows = 0; const float* y = nullptr; std::shared_ptr<const void> keep;   // the terrain's own posts, not copied: `keep` holds them
  void posts(const float* p, std::shared_ptr<const void> owner) { y = p; keep = std::move(owner); }
  struct Roof { float x0, z0, x1, z1, y; uint16_t col; };
  static constexpr double CELL = COARSE * B;
  struct Wet { float x[3], z[3], y; };
  std::unordered_map<int64_t, std::vector<Roof>> roofs; std::unordered_map<int64_t, std::vector<Wet>> water; size_t nRoofs = 0, nWater = 0;
  uint16_t waterCol = rgb565(0.16f, 0.22f, 0.22f), groundCol = rgb565(0.42f, 0.42f, 0.36f);
  double ground(double x, double z) const {
    if (!y) return 0;
    const double u = std::min(std::max((x - x0) / step, 0.0), cols - 1.001), v = std::min(std::max((z - z0) / step, 0.0), rows - 1.001); const long i = (long)u, j = (long)v; const double a = u - i, b = v - j;
    const float* p = &y[(size_t)(j * cols + i)]; return (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[cols] * (1 - a) + p[cols + 1] * a) * b;
  }
  /** FMS3 (farmass_port.h): the near level's roofs, and the water */
  void massing(const std::string& s) {
    if (s.size() < 12 || std::memcmp(s.data(), "FMS3", 4) != 0) return;
    const auto rd = [&](size_t o, auto v) { if (o + sizeof v <= s.size()) std::memcpy(&v, s.data() + o, sizeof v); return v; };
    size_t o = 8; const uint32_t n = rd(4, uint32_t());
    for (uint32_t c = 0; c < n && o + 20 <= s.size(); c++) {
      const double ox = rd(o, int32_t()) * 1000.0, oz = rd(o + 4, int32_t()) * 1000.0, yMin = rd(o + 8, float()); const uint32_t q = rd(o + 12, uint32_t()), level = rd(o + 16, uint32_t()); o += 20;
      for (uint32_t k = 0; k < q && o + 16 <= s.size(); k++, o += 16) {
        if (level != 0 || s[o] != 0) continue;
        Roof r; r.x0 = (float)(ox + rd(o + 4, int16_t()) * 0.1); r.z0 = (float)(oz + rd(o + 6, int16_t()) * 0.1); r.x1 = (float)(ox + rd(o + 8, int16_t()) * 0.1); r.z1 = (float)(oz + rd(o + 10, int16_t()) * 0.1);
        if (r.x0 > r.x1) std::swap(r.x0, r.x1); if (r.z0 > r.z1) std::swap(r.z0, r.z1);
        r.y = (float)(yMin + rd(o + 14, uint16_t()) * 0.05); r.col = rgb565((uint8_t)s[o + 1] / 255.f, (uint8_t)s[o + 2] / 255.f, (uint8_t)s[o + 3] / 255.f); nRoofs++;
        for (int z = (int)std::floor(r.z0 / CELL); z <= (int)std::floor(r.z1 / CELL); z++) for (int x = (int)std::floor(r.x0 / CELL); x <= (int)std::floor(r.x1 / CELL); x++) roofs[bkey(x, z)].push_back(r);
      }
    }
    const uint32_t nw = rd(o, uint32_t()); o += 4;
    for (uint32_t c = 0; c < nw && o + 16 <= s.size(); c++) {
      const double ox = rd(o, int32_t()) * 1000.0, oz = rd(o + 4, int32_t()) * 1000.0, yMin = rd(o + 8, float()); const uint32_t t = rd(o + 12, uint32_t()); o += 16;
      for (uint32_t k = 0; k < t && o + 18 <= s.size(); k++, o += 18) {
        Wet w; w.y = (float)(yMin + rd(o + 4, uint16_t()) * 0.05); for (int q = 0; q < 3; q++) { w.x[q] = (float)(ox + rd(o + (size_t)q * 6, int16_t()) * 0.1); w.z[q] = (float)(oz + rd(o + (size_t)q * 6 + 2, int16_t()) * 0.1); } nWater++;
        const auto lo = [](const float* v) { return (int)std::floor(std::min({v[0], v[1], v[2]}) / CELL); }; const auto hi = [](const float* v) { return (int)std::floor(std::max({v[0], v[1], v[2]}) / CELL); };
        for (int z = lo(w.z); z <= hi(w.z); z++) for (int x = lo(w.x); x <= hi(w.x); x++) water[bkey(x, z)].push_back(w);
      }
    }
  }
  /** what stands in for a block's UNBUILT cells. Roofs of the massing only where no tile is (coarse window). */
  void fill(Block& b, int bx, int bz, double cell) const {
    bool any = false; for (int i = 0; i < BB; i++) { const int k = b.v[2][i] & 15; if (k == UNBUILT) any = true; else if (k >= OVER) b.v[2][i] = (uint8_t)((b.v[2][i] & 0xf0) | (k - OVER)); } if (!any) return;
    const double wx = bx * (double)B * cell, wz = bz * (double)B * cell;
    for (int j = 0; j < B; j++) for (int i = 0; i < B; i++) { const int k = j * B + i; if ((b.v[2][k] & 15) != UNBUILT) continue; b.h[0][k] = encY(ground(wx + (i + 0.5) * cell, wz + (j + 0.5) * cell)); if (!b.h[2][k]) b.c[0][k] = groundCol; }
    if (cell < COARSE) return;
    if (const auto wt = water.find(bkey(bx, bz)); wt != water.end()) for (const Wet& w : wt->second) for (int j = 0; j < B; j++) {
      const double zc = wz + (j + 0.5) * cell; double lo = 1e30, hi = -1e30; for (int e = 0; e < 3; e++) { const int f = (e + 1) % 3; if ((w.z[e] <= zc) != (w.z[f] <= zc)) { const double x = w.x[e] + (w.x[f] - w.x[e]) * (zc - w.z[e]) / (w.z[f] - w.z[e]); lo = std::min(lo, x); hi = std::max(hi, x); } } if (hi < lo) continue;
      for (int i = std::max(0, (int)std::ceil((lo - wx) / cell - 0.5)); i <= std::min(B - 1, (int)std::ceil((hi - wx) / cell - 0.5) - 1); i++) { const int k = j * B + i; if ((b.v[2][k] & 15) == UNBUILT) { b.h[0][k] = encY(w.y); if (!b.h[2][k]) b.c[0][k] = waterCol; } }
    }
    const auto it = roofs.find(bkey(bx, bz)); if (it == roofs.end()) return;
    for (const Roof& r : it->second) {
      const int i0 = std::max(0, (int)std::ceil((r.x0 - wx) / cell - 0.5)), i1 = std::min(B - 1, (int)std::ceil((r.x1 - wx) / cell - 0.5) - 1), j0 = std::max(0, (int)std::ceil((r.z0 - wz) / cell - 0.5)), j1 = std::min(B - 1, (int)std::ceil((r.z1 - wz) / cell - 0.5) - 1);
      const uint16_t t = encY(r.y);
      for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { const int k = j * B + i; if ((b.v[2][k] & 15) == UNBUILT && t > b.h[1][k] && t > b.h[0][k] + 64) { b.h[1][k] = t; b.c[1][k] = r.col; b.v[3][k] = (uint8_t)(0xf0 | (b.v[3][k] & 15)); } }
    }
  }
};

// ---- meshes -> a patch (worker) ----------------------------------------------------------------------------------------------------------------------------
class TileRaster {
 public:
  /** own square in cells of 0.5 m, [x0, x1) x [z0, z1): the ground is taken there alone. Empty for a ring landmark. `ground`: the terrain (called on this thread, in finish()) */
  TileRaster(double x0, double z0, double x1, double z1, std::function<double(double, double)> ground)
      : ox0((int)std::lround(x0 / FINE)), oz0((int)std::lround(z0 / FINE)), ox1((int)std::lround(x1 / FINE)), oz1((int)std::lround(z1 / FINE)), terrain(std::move(ground)) {}
  size_t tris = 0;

  /** a mesh: positions xyz, colours rgba (display values; may be null), triangle indices; `m16`: column-major transform of an instance, or null */
  template <class P, class C, class I> void add(const Info& in, const P* pos, size_t nv, const C* col, const I* idx, size_t ni, const float* m16 = nullptr) {
    if (in.cls == SKIP) return;
    const auto t0 = std::chrono::steady_clock::now();
    const auto at = [&](size_t v, double* q) {
      const double x = pos[v * 3], y = pos[v * 3 + 1], z = pos[v * 3 + 2];
      if (!m16) { q[0] = x; q[1] = y; q[2] = z; } else for (int k = 0; k < 3; k++) q[k] = m16[k] * x + m16[4 + k] * y + m16[8 + k] * z + m16[12 + k];
    };
    const double inv = 1 / FINE;
    for (size_t t = 0; t + 2 < ni; t += 3) {
      const size_t a = (size_t)idx[t], b = (size_t)idx[t + 1], c = (size_t)idx[t + 2]; if (a >= nv || b >= nv || c >= nv) continue;
      double A[3], Bq[3], Cq[3]; at(a, A); at(b, Bq); at(c, Cq);
      const double ux = Bq[0] - A[0], uy = Bq[1] - A[1], uz = Bq[2] - A[2], vx = Cq[0] - A[0], vy = Cq[1] - A[1], vz = Cq[2] - A[2];
      const double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx, nl = std::sqrt(nx * nx + ny * ny + nz * nz); if (!(nl > 1e-9)) continue;
      tris++;
      const auto mean = [&](int k) { return in.plain ? 1.f : col ? (float)((col[a * 4 + k] + col[b * 4 + k] + col[c * 4 + k]) / 3) : 0.6f; };
      const uint16_t cc = whose(rgb565(mean(0) * in.r, mean(1) * in.g, mean(2) * in.b), in.pri == LANDMARK && in.cls == SOLID);
      if (std::abs(ny) < WALL_NY * nl) { if (in.cls != GROUND) wall(in, A, Bq, Cq, cc); if (std::abs(ny) < 1e-3 * nl) continue; }
      // cell centres inside (top-left rule by half-open edges is not needed: hits are merged by height)
      const double px[3] = {A[0] * inv, Bq[0] * inv, Cq[0] * inv}, pz[3] = {A[2] * inv, Bq[2] * inv, Cq[2] * inv};
      int zi0 = (int)std::ceil(std::min({pz[0], pz[1], pz[2]}) - 0.5), zi1 = (int)std::floor(std::max({pz[0], pz[1], pz[2]}) - 0.5);
      int xi0 = -INT32_MAX, xi1 = INT32_MAX; if (in.cls == GROUND && in.pri == 0) { zi0 = std::max(zi0, oz0); zi1 = std::min(zi1, oz1 - 1); xi0 = ox0; xi1 = ox1 - 1; }
      const double gx = -nx / ny, gz = -nz / ny;   // dy/dx, dy/dz
      Hit h; h.col = cc; h.cls = in.cls; h.kind = in.kind; h.pri = in.pri; h.up = up(ny) ? 1 : 0;
      for (int zi = zi0; zi <= zi1; zi++) {
        const double zc = zi + 0.5; double lo = 1e30, hi = -1e30;
        for (int e = 0; e < 3; e++) { const int f = (e + 1) % 3; if ((pz[e] <= zc) != (pz[f] <= zc)) { const double x = px[e] + (px[f] - px[e]) * (zc - pz[e]) / (pz[f] - pz[e]); lo = std::min(lo, x); hi = std::max(hi, x); } }
        if (hi < lo) continue;
        const int a0 = std::max(xi0, (int)std::ceil(lo - 0.5)), a1 = std::min(xi1, (int)std::ceil(hi - 0.5) - 1);
        double y = A[1] + ((a0 + 0.5) * FINE - A[0]) * gx + (zc * FINE - A[2]) * gz;
        for (int xi = a0; xi <= a1; xi++, y += gx * FINE) { h.y = (float)y; hit(xi, zi, h); }
      }
    }
    ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  }
  /** the city's meshes are wound for Babylon's left-handed view: the cross product of an upward face points down (every mesh family: trace_grid_test WIND=1) */
  static bool up(double ny) { return ny < 0; }

  /** a tree: its crown from y0 to y1 (ellipsoid of radius r), and its trunk */
  void crown(double x, double z, double y0, double y1, double r, int density, uint16_t col, bool trunk = true) {
    crowns.push_back({(float)x, (float)z, (float)y0, (float)y1, (float)std::min(r, CROWN_R_MAX), (uint8_t)density, trunk, col});
  }

  Patch finish() {
    const auto t0 = std::chrono::steady_clock::now();
    Patch out; out.tris = tris;
    for (int bz = fdiv(oz0, B); bz * B < oz1; bz++) for (int bx = fdiv(ox0, B); bx * B < ox1; bx++) bucket(bx, bz);
    for (const Crown& c : crowns) for (int bz = cellb(c.z - c.r); bz <= cellb(c.z + c.r); bz++) for (int bx = cellb(c.x - c.r); bx <= cellb(c.x + c.r); bx++) bucket(bx, bz);
    std::map<int64_t, std::unique_ptr<Block>> bl;
    std::map<int64_t, std::vector<uint16_t>> tops;   // highest cover per cell, for the free-standing walls
    for (auto& kv : buckets) { auto b = std::make_unique<Block>(); b->clear(); resolve(*kv.second, *b); bl[kv.first] = std::move(b); }
    float_(bl);
    for (auto& kv : buckets) if (!kv.second->walls.empty()) walls(*kv.second, bl);
    for (const Crown& c : crowns) plant(c, bl);
    std::map<int64_t, std::unique_ptr<Block>> co;
    for (auto& kv : bl) { settle(*kv.second); down(*kv.second, buckets.at(kv.first)->bx, buckets.at(kv.first)->bz, co); auto p = pack(*kv.second); out.bytes += p->size(); out.fine[kv.first] = std::move(p); }
    for (auto& kv : co) { auto p = pack(*kv.second); out.bytes += p->size(); out.coarse[kv.first] = std::move(p); }
    buckets.clear(); last = nullptr;
    out.rasterMs = ms + std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    return out;
  }

 private:
  struct Hit { float y; uint16_t cell, col; uint8_t cls, kind, pri, up; };
  struct Wall { float lo, hi; uint16_t cell, col; uint8_t cls; };
  struct Bucket { int bx, bz; std::vector<Hit> hits; std::vector<Wall> walls; };
  struct Crown { float x, z, y0, y1, r; uint8_t density; bool trunk; uint16_t col; };
  int ox0, oz0, ox1, oz1; std::function<double(double, double)> terrain; double ms = 0;
  std::unordered_map<int64_t, std::unique_ptr<Bucket>> buckets; Bucket* last = nullptr; std::vector<Crown> crowns;
  static int cellb(double v) { return fdiv((int)std::floor(v / FINE), B); }
  bool own(int x, int z) const { return x >= ox0 && x < ox1 && z >= oz0 && z < oz1; }

  Bucket& bucket(int bx, int bz) {
    if (last && last->bx == bx && last->bz == bz) return *last;
    auto& p = buckets[bkey(bx, bz)]; if (!p) { p = std::make_unique<Bucket>(); p->bx = bx; p->bz = bz; } last = p.get(); return *p;
  }
  void hit(int x, int z, Hit& h) { Bucket& b = bucket(fdiv(x, B), fdiv(z, B)); h.cell = (uint16_t)((z - b.bz * B) * B + (x - b.bx * B)); b.hits.push_back(h); }
  // a steep triangle's footprint: walked along its longer side from above, with the span of heights over each cell
  void wall(const Info& in, const double* A, const double* Bq, const double* C, uint16_t col) {
    const double* p[3] = {A, Bq, C}; int s = 0; double best = -1;
    for (int e = 0; e < 3; e++) { const double d = std::hypot(p[(e + 1) % 3][0] - p[e][0], p[(e + 1) % 3][2] - p[e][2]); if (d > best) { best = d; s = e; } }
    const double *a = p[s], *b = p[(s + 1) % 3], *c = p[(s + 2) % 3]; const double dx = b[0] - a[0], dz = b[2] - a[2], L2 = dx * dx + dz * dz;
    const int n = std::max(1, (int)std::ceil(best / (FINE * 0.5)));
    const double tc = L2 > 1e-12 ? std::min(1.0, std::max(0.0, ((c[0] - a[0]) * dx + (c[2] - a[2]) * dz) / L2)) : 0;
    int lx = INT32_MAX, lz = 0;
    for (int k = 0; k < n; k++) {
      const double t = (k + 0.5) / n, x = a[0] + dx * t, z = a[2] + dz * t, ya = a[1] + (b[1] - a[1]) * t, yc = t < tc ? a[1] + (c[1] - a[1]) * t / tc : tc < 1 ? c[1] + (b[1] - c[1]) * (t - tc) / (1 - tc) : c[1];
      const int xi = (int)std::floor(x / FINE), zi = (int)std::floor(z / FINE); double lo = std::min(ya, yc), hi = std::max(ya, yc); if (n == 1) { lo = std::min({a[1], b[1], c[1]}); hi = std::max({a[1], b[1], c[1]}); }
      if (hi - lo < 0.02) continue;
      Bucket& q = bucket(fdiv(xi, B), fdiv(zi, B)); const uint16_t cell = (uint16_t)((zi - q.bz * B) * B + (xi - q.bx * B));
      if (xi == lx && zi == lz && !q.walls.empty() && q.walls.back().cell == cell) { Wall& w = q.walls.back(); w.lo = std::min(w.lo, (float)lo); w.hi = std::max(w.hi, (float)hi); }
      else q.walls.push_back({(float)lo, (float)hi, cell, col, in.cls});
      lx = xi; lz = zi;
    }
  }
  /** of the ground's layers over one cell, highest first: the one that is seen */
  static const Hit* shown(const Hit* a, const Hit* e) { const Hit* t = a; for (const Hit* h = a; h < e && a->y - h->y < PAINT; h++) if (h->pri > t->pri) t = h; return t; }
  struct Span { float lo, hi; uint16_t col; uint8_t cov; };
  void resolve(Bucket& q, Block& b) {
    std::vector<uint32_t> first(BB + 1, 0); std::vector<Hit> s(q.hits.size());
    for (const Hit& h : q.hits) first[(size_t)h.cell + 1]++;
    for (int i = 0; i < BB; i++) first[(size_t)i + 1] += first[(size_t)i];
    { std::vector<uint32_t> at(first.begin(), first.end() - 1); for (const Hit& h : q.hits) s[at[h.cell]++] = h; }
    std::vector<Hit>().swap(q.hits);
    std::vector<Span> sp; std::vector<Hit> g;
    for (int k = 0; k < BB; k++) {
      const int cx = q.bx * B + k % B, cz = q.bz * B + k / B; const bool mine = own(cx, cz);
      Hit *h0 = s.data() + first[(size_t)k], *h1 = s.data() + first[(size_t)k + 1];
      if (h0 == h1 && !mine) continue;
      std::sort(h0, h1, [](const Hit& a, const Hit& b) { return a.y != b.y ? a.y > b.y : a.up != b.up ? a.up > b.up : a.col > b.col; });
      sp.clear(); g.clear();
      double gy; 
      for (Hit* h = h0; h < h1; h++) if (h->cls == GROUND) g.push_back(*h);
      if (!g.empty()) {
        const Hit* top = shown(g.data(), g.data() + g.size()); const Hit* low = nullptr;
        for (const Hit& h : g) if (h.pri == PRI_WAY && h.kind == ROAD && g[0].y - h.y > UNDERPASS) { low = &h; break; }
        if (low) { sp.push_back({g[0].y - (float)DECK_THICK, g[0].y, top->col, 15}); top = low; }
        gy = top->y; b.h[0][k] = encY(gy); b.v[2][k] = (uint8_t)(top->kind + (mine ? 0 : OVER)); b.v[4][k] = top->pri; b.c[0][k] = top->col;
      } else { gy = terrain((cx + 0.5) * FINE, (cz + 0.5) * FINE); if (mine) { b.h[0][k] = encY(gy); b.v[2][k] = PAVED; b.c[0][k] = rgb565(0.45f, 0.44f, 0.41f); } }
      const double stand = gy + (mine ? STAND : STAND_LM), floor = gy - 6;
      // closed bodies (buildings, landmarks): tops and undersides counted from above; one with no underside goes down to the ground
      for (const Cls cls : {SOLID, THIN}) {
        int depth = 0; bool lm = false; float topY = 0; uint16_t col = 0; const uint8_t cov = cls == THIN ? THIN_COVER : 15;
        for (Hit* h = h0; h < h1; h++) {
          if (h->cls != cls) continue;
          if (h->up) { if (depth++ == 0) { topY = h->y; col = h->col; lm = h->pri == LANDMARK; } }
          else if (depth > 0 && --depth == 0) sp.push_back({h->y, topY, col, cov});
        }
        if (depth > 0) {   // (what stands on a bridge, a lamp or a viaduct's column, ends at its deck: down to the river it was a black pillar in every reflection)
          float deckY = -1e9f, low = topY; for (Hit* h = h0; h < h1; h++) { if (h->cls == DECK && h->up && h->y < topY + 0.3f && h->y > stand) deckY = std::max(deckY, h->y); if (h->cls == cls && h->up) low = std::min(low, h->y); }
          const bool onDeck = deckY > -1e8f && low > deckY - 0.4f; if (onDeck) sp.push_back({std::min(deckY, topY - 0.1f), topY, col, cov}); else sp.push_back({(float)floor, topY, col, cov});
          if (!onDeck) if (cls == SOLID && lm && (topY > gy + HANG || ((b.v[2][k] & 7) == WATER && topY > gy + 1))) opens.push_back({cx, cz, topY, (float)gy, (b.v[2][k] & 7) == WATER}); }
      }
      // decks: any underside closes; without one they are DECK_THICK thick
      const size_t firstDeck = sp.size();
      { bool open = false; float topY = 0; uint16_t col = 0;
        for (Hit* h = h0; h < h1; h++) {
          if (h->cls != DECK) continue;
          if (h->up) { if (open && topY - h->y > 2.5f) { sp.push_back({topY - (float)DECK_THICK, topY, col, 15}); open = false; } if (!open) { open = true; topY = h->y; col = h->col; } }
          else if (open) { sp.push_back({std::min(h->y, topY - 0.15f), topY, col, 15}); open = false; }
        }
        if (open) sp.push_back({topY - (float)DECK_THICK, topY, col, 15}); }
      float roadLo = 1e9f, roadHi = 0; for (size_t q = firstDeck; q < sp.size(); q++) if (sp[q].lo >= stand && sp[q].lo < roadLo) { roadLo = sp[q].lo; roadHi = sp[q].hi; }
      if (sp.empty()) continue;
      std::sort(sp.begin(), sp.end(), [](const Span& a, const Span& b) { return a.hi != b.hi ? a.hi > b.hi : a.lo < b.lo; });
      float top = -1e9f; uint16_t tcol = 0; int tcov = 0; float du = 1e9f, dt = -1e9f, fill = 0; uint16_t dcol = 0;
      float last = 1e9f;
      for (const Span& a : sp) {
        if (a.hi <= gy + 0.03) continue;
        if (a.lo < stand) { if (a.hi > top || (a.cov > tcov && a.hi > top - 0.5f)) { if (a.hi > top) top = a.hi; tcol = a.col; tcov = a.cov; } }
        else { if (a.hi > dt) { dt = a.hi; dcol = a.col; } const float hi = std::min(a.hi, last); if (hi > a.lo) { fill += (hi - a.lo) * a.cov; last = a.lo; } du = std::min(du, a.lo); }
      }
      // a bridge on two levels (Bir-Hakeim's metro over its road): the lower one, solid; both as one were a mist one saw through, with the posts between them as pillars in the river
      if (roadLo < 1e8f && dt - roadHi > TWO_LEVELS && fill < 0.5f * 15.f * (dt - du)) { dt = roadHi; du = std::min(roadLo, dt - 0.15f); fill = 15.f * (dt - du); }
      if (roadLo < 1e8f && dt > du && dt - du <= SPANDREL) fill = 15.f * (dt - du);   // the ribs and arches under a deck, and the deck: one body (averaged with the air between them, rays went through)
      if (top > gy + 0.03f) { b.h[1][k] = encY(top); b.c[1][k] = tcol; }
      int dc = 0;
      if (dt > -1e8f) { b.h[2][k] = encY(dt); b.h[3][k] = encY(du); dc = std::max(1, std::min(15, (int)std::lround(fill / std::max(0.05f, dt - du)))); b.c[0][k] = dcol; }
      b.v[3][k] = (uint8_t)((b.h[1][k] ? tcov : 0) << 4 | dc);
    }
  }
  // A landmark's top drawn without an underside (the cap of the Eiffel Tower) would stand on the ground as a pillar. Its cells are gathered into bodies; one whose own walls end
  // high up, with nothing standing round it to carry it (a dome's drum on a nave has that), hangs: it becomes a deck from the foot of its walls.
  struct Open { int x, z; float top, gy; bool wet; };   // wet: over water, where a bridge's ribs and struts each end with their own sides (a pier's sides go down)
  std::vector<Open> opens;
  void float_(std::map<int64_t, std::unique_ptr<Block>>& bl) {
    if (opens.empty()) return;
    const auto cell = [&](int x, int z, int& k) -> Block* { const int bx = fdiv(x, B), bz = fdiv(z, B); const auto it = bl.find(bkey(bx, bz)); k = (z - bz * B) * B + (x - bx * B); return it == bl.end() ? nullptr : it->second.get(); };
    std::unordered_map<int64_t, int> at; for (size_t i = 0; i < opens.size(); i++) at[bkey(opens[i].x, opens[i].z)] = (int)i;
    std::unordered_map<int64_t, float> foot; for (auto& kv : buckets) for (const Wall& w : kv.second->walls) if (w.cls == SOLID) { const int64_t k = bkey(kv.second->bx * B + w.cell % B, kv.second->bz * B + w.cell / B); auto it = foot.find(k); if (it == foot.end()) foot[k] = w.lo; else it->second = std::min(it->second, w.lo); }
    const auto hang = [&](const Open& o, float lo) { int k; Block* b = cell(o.x, o.z, k); if (!b || b->h[1][k] != encY(o.top)) return;
        const float a = std::min(lo, o.top - 0.3f); float du = a, dt = o.top, fill = (dt - a) * 15; if (b->h[2][k]) { const float u = (float)decY(b->h[3][k]), t = (float)decY(b->h[2][k]); fill += std::max(0.f, std::min(t, a) - u) * (b->v[3][k] & 15); du = std::min(du, u); dt = std::max(dt, t); }
        b->h[1][k] = 0; b->h[2][k] = encY(dt); b->h[3][k] = encY(du); b->c[0][k] = b->c[1][k]; b->c[1][k] = 0; b->v[3][k] = (uint8_t)std::max(1, std::min(15, (int)std::lround(fill / (dt - du)))); };
    std::vector<uint8_t> seen(opens.size(), 0); std::vector<int> body;
    for (size_t i = 0; i < opens.size(); i++) {
      if (seen[i]) continue; seen[i] = 1;
      if (opens[i].wet) { const Open& o = opens[i]; float lo = 1e9f; for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) if (const auto f = foot.find(bkey(o.x + dx, o.z + dz)); f != foot.end() && f->second < o.top) lo = std::min(lo, f->second);
        if (lo > 1e8f) lo = o.top - (float)DECK_THICK; if (lo > o.gy + 1) hang(o, lo); continue; }
      body.assign(1, (int)i); float lo = 1e9f, top = -1e9f, gy = 1e9f; std::vector<std::pair<int, int>> ring;
      for (size_t q = 0; q < body.size(); q++) { const Open o = opens[(size_t)body[q]]; top = std::max(top, o.top); gy = std::min(gy, o.gy);
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { const int64_t k = bkey(o.x + dx, o.z + dz); if (const auto f = foot.find(k); f != foot.end() && f->second < o.top) lo = std::min(lo, f->second); const auto it = at.find(k); if (it != at.end() && std::abs(opens[(size_t)it->second].top - o.top) < HANG_STEP) { if (!seen[(size_t)it->second]) { seen[(size_t)it->second] = 1; body.push_back(it->second); } } else ring.push_back({o.x + dx, o.z + dz}); } }
      if (lo > 1e8f) lo = top - (float)DECK_THICK * 2; if (lo < gy + HANG) continue;
      size_t carried = 0; for (auto& c : ring) { int k; const Block* b = cell(c.first, c.second, k); carried += b && (b->v[3][k] >> 4) >= RIDE_COVER && b->h[1][k] + (int)(2 * YK) >= encY(lo); }
      if (carried * 2 > ring.size()) continue;
      for (int q : body) hang(opens[(size_t)q], lo);
    }
  }
  // walls colour the edge of what they carry; those that carry nothing (parapets, fences, posts, statues' sides) are thin solids of their own
  void walls(Bucket& q, std::map<int64_t, std::unique_ptr<Block>>& bl) {
    Block& b = *bl.at(bkey(q.bx, q.bz));
    std::sort(q.walls.begin(), q.walls.end(), [](const Wall& a, const Wall& c) { return a.cell != c.cell ? a.cell < c.cell : a.hi != c.hi ? a.hi > c.hi : a.lo != c.lo ? a.lo < c.lo : a.col < c.col; });
    const auto cover = [&](int x, int z) { const int bx = fdiv(x, B), bz = fdiv(z, B); const Block* p = &b; if (bx != q.bx || bz != q.bz) { const auto it = bl.find(bkey(bx, bz)); if (it == bl.end()) return 0; p = it->second.get(); } const int k = (z - bz * B) * B + (x - bx * B); return (int)std::max((p->v[3][k] >> 4) >= RIDE_COVER ? p->h[1][k] : 0, (p->v[3][k] & 15) ? p->h[2][k] : 0); };
    struct Add { int k; float lo, hi; uint16_t col; }; std::vector<Add> adds;
    for (size_t i = 0; i < q.walls.size();) {
      size_t j = i; const int k = q.walls[i].cell; float R = 0, G = 0, Bl = 0, W = 0, Lm = 0; float lo = q.walls[i].lo, hi = q.walls[i].hi; bool solid = false;
      for (; j < q.walls.size() && q.walls[j].cell == k; j++) { const Wall& w = q.walls[j]; const float a = w.hi - w.lo; R += (w.col >> 11) * a; G += ((w.col >> 5) & 63) * a; Bl += (w.col & 31) * a; W += a; Lm += (w.col & 32) ? a : 0; if (w.lo <= hi) hi = std::max(hi, w.hi); lo = std::min(lo, w.lo); solid |= w.cls == SOLID; }
      const uint16_t col = whose((uint16_t)((int)(R / W + 0.5f) << 11 | (int)(G / W + 0.5f) << 5 | (int)(Bl / W + 0.5f)), Lm > W / 2);
      const int cx = q.bx * B + k % B, cz = q.bz * B + k / B; int near = 0; for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) near = std::max(near, cover(cx + dx, cz + dz));
      if (near >= encY(hi - 0.7)) { if (solid && b.h[1][k]) b.c[1][k] = col; }
      else adds.push_back({k, lo, hi, col});
      i = j;
    }
    for (const Add& a : adds) {
      const int cx = q.bx * B + a.k % B, cz = q.bz * B + a.k / B; const double gy = b.h[0][a.k] ? decY(b.h[0][a.k]) : terrain((cx + 0.5) * FINE, (cz + 0.5) * FINE);
      if (a.hi < gy + 0.05) continue;
      const uint16_t t = encY(a.hi);
      if (a.lo < gy + (own(cx, cz) ? STAND : STAND_LM) || (b.h[1][a.k] && encY(a.lo) <= b.h[1][a.k] + 32)) { if (t > b.h[1][a.k]) { const int cov = b.v[3][a.k] >> 4; if (cov < RIDE_COVER || t - b.h[1][a.k] > 64) { b.h[1][a.k] = t; b.c[1][a.k] = a.col; if (cov < RIDE_COVER) b.v[3][a.k] = (uint8_t)(THIN_COVER << 4 | (b.v[3][a.k] & 15)); } } }
      else if (!b.h[2][a.k]) { b.h[2][a.k] = t; b.h[3][a.k] = encY(a.lo); b.c[0][a.k] = a.col; b.v[3][a.k] = (uint8_t)((b.v[3][a.k] & 0xf0) | THIN_COVER); }
    }
  }
  void plant(const Crown& c, std::map<int64_t, std::unique_ptr<Block>>& bl) {
    const double mid = (c.y0 + c.y1) / 2, half = (c.y1 - c.y0) / 2;
    const int x0 = (int)std::floor((c.x - c.r) / FINE), x1 = (int)std::floor((c.x + c.r) / FINE), z0 = (int)std::floor((c.z - c.r) / FINE), z1 = (int)std::floor((c.z + c.r) / FINE), tx = (int)std::floor(c.x / FINE), tz = (int)std::floor(c.z / FINE);
    const double base = terrain(c.x, c.z);
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) {
      const double dx = (x + 0.5) * FINE - c.x, dz = (z + 0.5) * FINE - c.z, d2 = (dx * dx + dz * dz) / (c.r * c.r); const bool stem = x == tx && z == tz; if (d2 >= 1 && !stem) continue;
      const int bx = fdiv(x, B), bz = fdiv(z, B); const auto it = bl.find(bkey(bx, bz)); if (it == bl.end()) continue; Block& b = *it->second; const int k = (z - bz * B) * B + (x - bx * B);
      const double g = b.h[0][k] ? decY(b.h[0][k]) : base, s = std::sqrt(std::max(0.0, 1 - d2)), lo = std::max(0.0, mid - half * s - g), hi = mid + half * s - g; if (hi <= 0.3) continue;
      const uint8_t l = (uint8_t)std::min(254.0, lo * 4), t = (uint8_t)std::min(255.0, hi * 4 + 1);
      b.v[0][k] = b.v[1][k] ? std::min(b.v[0][k], l) : l; b.v[1][k] = std::max(b.v[1][k], t); b.v[2][k] = (uint8_t)(std::max<int>(b.v[2][k] & 0xf0, c.density << 4) | (b.v[2][k] & 15));
      if (stem && c.trunk && !b.h[1][k]) { b.h[1][k] = encY(std::max(c.y0 + 1.0, g + 1)); b.v[3][k] = (uint8_t)(THIN_COVER << 4 | (b.v[3][k] & 15)); b.c[1][k] = rgb565(0.3f, 0.25f, 0.2f); }
      else if (!b.h[1][k]) b.c[1][k] = std::max(b.c[1][k], c.col);
    }
  }
  // 8 x 8 fine cells -> one coarse cell. Tile squares are whole coarse cells (200 m = 50); a landmark's part cell keeps UNBUILT.
  void down(const Block& f, int bx, int bz, std::map<int64_t, std::unique_ptr<Block>>& co) {
    for (int cj = 0; cj < B / DOWN; cj++) for (int ci = 0; ci < B / DOWN; ci++) {
      double g = 0, st = 0, sw = 0, smax = 0, dt = 0, du = 0, dw = 0, cb = 0, ct = 0, cw = 0; int ng = 0, nd = 0, over = 0; double cg[3] = {0, 0, 0}, cs[3] = {0, 0, 0}, csw = 0, gcw = 0, clm = 0; int kinds[16] = {0};
      const auto addc = [](double* c, uint16_t v, double w) { c[0] += (v >> 11) * w; c[1] += ((v >> 5) & 63) * w; c[2] += (v & 31) * w; };
      for (int j = 0; j < DOWN; j++) for (int i = 0; i < DOWN; i++) {
        const int k = (cj * DOWN + j) * B + ci * DOWN + i; const int kind = f.v[2][k] & 15; const double sc = (f.v[3][k] >> 4) / 15.0, dc = (f.v[3][k] & 15) / 15.0;
        if (kind != UNBUILT) { g += f.h[0][k]; ng++; over += kind >= OVER; kinds[kind & 7]++; } if (f.c[0][k]) { addc(cg, f.c[0][k], 1); gcw++; }
        if (f.h[1][k]) { st += f.h[1][k] * sc; sw += sc; smax = std::max(smax, (double)f.h[1][k]); addc(cs, f.c[1][k], sc); csw += sc; if (f.c[1][k] & 32) clm += sc; }
        if (f.h[2][k]) { dt += f.h[2][k] * dc; du += f.h[3][k] * dc; dw += dc; nd++; }
        if (f.v[1][k]) { cb += f.v[0][k]; ct += f.v[1][k]; cw++; if (!f.h[1][k]) { addc(cs, f.c[1][k], 0.2); csw += 0.2; } }
      }
      if (over == ng && ng < DOWN * DOWN / 2) ng = 0;
      if (!ng && sw < 1 && dw < 1 && cw < 8) continue;
      const int fx = bx * B + ci * DOWN, fz = bz * B + cj * DOWN, X = fdiv(fx, DOWN), Z = fdiv(fz, DOWN), CX = fdiv(X, B), CZ = fdiv(Z, B); auto& p = co[bkey(CX, CZ)]; if (!p) { p = std::make_unique<Block>(); p->clear(); }
      Block& b = *p; const int k = (Z - CZ * B) * B + (X - CX * B); const double nn = DOWN * DOWN;
      const auto col = [](const double* c, double w) { return (uint16_t)((int)(c[0] / w + 0.5) << 11 | (int)(c[1] / w + 0.5) << 5 | (int)(c[2] / w + 0.5)); };
      int kind = UNBUILT; if (ng) { b.h[0][k] = (uint16_t)std::lround(g / ng); kind = (int)(std::max_element(kinds, kinds + 8) - kinds) + (over == ng ? OVER : 0); } if (gcw > 0) b.c[0][k] = col(cg, gcw);
      int sc = 0, dc = 0;
      if (sw >= 2) { b.h[1][k] = (uint16_t)std::lround((st / sw + smax) / 2); sc = std::max(1, (int)std::lround(15 * sw / nn)); } if (csw > 0) b.c[1][k] = whose(col(cs, csw), clm > csw / 2);
      if (dw >= 2) { b.h[2][k] = (uint16_t)std::lround(dt / dw); b.h[3][k] = (uint16_t)std::lround(du / dw); dc = std::max(1, (int)std::lround(15 * dw / nn)); }
      int den = 0; if (cw >= 8) { b.v[0][k] = (uint8_t)std::lround(cb / cw); b.v[1][k] = (uint8_t)std::max(1L, std::lround(ct / cw)); int d = 0; for (int j = 0; j < DOWN; j++) for (int i = 0; i < DOWN; i++) d += f.v[2][(cj * DOWN + j) * B + ci * DOWN + i] >> 4; den = std::max(1, (int)std::lround(d / nn)); }
      if (ng) b.v[4][k] = over == ng ? 1 : 0; b.v[2][k] = (uint8_t)(den << 4 | kind); b.v[3][k] = (uint8_t)(sc << 4 | dc);
    }
  }
};

// ---- a window (main thread) ---------------------------------------------------------------------------------------------------------------------------------
struct Rect { int x0 = 0, z0 = 0, x1 = 0, z1 = 0; bool empty() const { return x1 <= x0 || z1 <= z0; } bool has(int x, int z) const { return x >= x0 && x < x1 && z >= z0 && z < z1; } };
struct GridWindow {
  double cell; bool isFine;
  std::vector<uint16_t> H, C; std::vector<uint8_t> V; std::array<std::vector<uint16_t>, 10> mip;   // mip[0] 512², ... mip[9] 1²: laid out as they go to the GPU
  Rect valid;                                   // world cells (not texels) the arrays hold
  std::vector<Rect> dirty;                      // texel rectangles of H V C written by the last update(), whole blocks (mip level l: the same, >> (l + 1))
  bool mipDirty = false;                        // levels 5.. (16² and smaller) changed: upload them whole
  std::unordered_map<int64_t, std::shared_ptr<const Packed>> store;   // every block some source laid something on
  Rect want; std::vector<int64_t> slot; std::deque<int> strip, fresh; std::vector<uint8_t> queued;   // queued: 1 strip, 2 fresh
  Block tmp;
  explicit GridWindow(double c) : cell(c), isFine(c < COARSE) {
    H.assign((size_t)N * N * 4, 0); C.assign((size_t)N * N * 2, 0); V.assign((size_t)N * N * 4, 0); for (int l = 0; l < 10; l++) mip[(size_t)l].assign((size_t)(512 >> l) * (512 >> l), 0);
    slot.assign(NB * NB, INT64_MIN); queued.assign(NB * NB, 0);
  }
  static int slotOf(int bx, int bz) { return (bz & (NB - 1)) * NB + (bx & (NB - 1)); }
  bool ready() const { return strip.empty() && valid.x1 - valid.x0 == N; }
  void move(double x, double z) {
    const int bx = (int)std::floor(x / (cell * B) + 0.5) - NB / 2, bz = (int)std::floor(z / (cell * B) + 0.5) - NB / 2; const Rect w{bx * B, bz * B, (bx + NB) * B, (bz + NB) * B};
    if (w.x0 == want.x0 && w.z0 == want.z0 && !want.empty()) return;
    // (half a block of slack either way: a rider going to and fro over a border does not thrash)
    if (!want.empty() && std::abs(x / cell - (want.x0 + N / 2)) < B * 0.75 && std::abs(z / cell - (want.z0 + N / 2)) < B * 0.75) return;
    want = w; valid = {std::max(valid.x0, w.x0), std::max(valid.z0, w.z0), std::min(valid.x1, w.x1), std::min(valid.z1, w.z1)}; if (valid.empty()) valid = {};
    std::vector<std::pair<int, int>> q;
    for (int j = 0; j < NB; j++) for (int i = 0; i < NB; i++) { const int s = slotOf(bx + i, bz + j); const int64_t k = bkey(bx + i, bz + j); if (slot[(size_t)s] == k) continue; slot[(size_t)s] = k; if (queued[(size_t)s] != 1) { queued[(size_t)s] = 1; q.push_back({std::max(std::abs(2 * i - NB + 1), std::abs(2 * j - NB + 1)), s}); } }
    std::sort(q.begin(), q.end()); for (auto& p : q) strip.push_back(p.second);
  }
  void changed(int64_t k) { const int s = slotOf((int)(k >> 32), (int)(int32_t)k); if (slot[(size_t)s] == k && !queued[(size_t)s]) { queued[(size_t)s] = 2; fresh.push_back(s); } }
  /** one block into the arrays; false: nothing waits */
  bool one(const FarField& far) {
    int s; if (!strip.empty()) { s = strip.front(); strip.pop_front(); } else for (;;) { if (fresh.empty()) return false; s = fresh.front(); fresh.pop_front(); if (queued[(size_t)s] == 2) break; }
    queued[(size_t)s] = 0; const int64_t k = slot[(size_t)s]; const int bx = (int)(k >> 32), bz = (int)(int32_t)k;
    make(k, far, tmp); write(tmp, bx, bz); if (strip.empty()) valid = want;
    const int px = (bx & (NB - 1)) * B, pz = (bz & (NB - 1)) * B;
    if (!dirty.empty() && dirty.back().z0 == pz && dirty.back().z1 == pz + B && dirty.back().x1 == px) dirty.back().x1 = px + B; else if (!dirty.empty() && dirty.back().x0 == px && dirty.back().x1 == px + B && dirty.back().z1 == pz) dirty.back().z1 = pz + B; else dirty.push_back({px, pz, px + B, pz + B});
    mipDirty = true; return true;
  }
  void make(int64_t k, const FarField& far, Block& b) const { const auto it = store.find(k); if (it == store.end()) b.clear(); else unpack(*it->second, b); far.fill(b, (int)(k >> 32), (int)(int32_t)k, cell); }
  static uint16_t highest(const Block& b, int k) { const int cr = b.v[1][k] ? b.h[0][k] + b.v[1][k] * (int)(YK / 4) : 0; return (uint16_t)std::min(65535, std::max({(int)b.h[0][k], (int)b.h[1][k], (int)b.h[2][k], cr})); }
  void write(const Block& b, int bx, int bz) {
    const int px = (bx & (NB - 1)) * B, pz = (bz & (NB - 1)) * B; uint16_t top[BB];
    for (int j = 0; j < B; j++) {
      const size_t o = (size_t)(pz + j) * N + (size_t)px; uint16_t *h = &H[o * 4], *c = &C[o * 2]; uint8_t* v = &V[o * 4]; const int r = j * B;
      for (int i = 0; i < B; i++) { const int k = r + i; for (int p = 0; p < 4; p++) { h[i * 4 + p] = b.h[p][k]; v[i * 4 + p] = b.v[p][k]; } c[i * 2] = b.c[0][k]; c[i * 2 + 1] = b.c[1][k]; top[k] = highest(b, k); }
    }
    int w = B; for (int l = 0; l < 5; l++) { const int n = w / 2, W = 512 >> l; uint16_t* m = mip[(size_t)l].data() + (size_t)(pz >> (l + 1)) * (size_t)W + (size_t)(px >> (l + 1)); for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { const uint16_t* t = top + 2 * j * w + 2 * i; const uint16_t x = std::max(std::max(t[0], t[1]), std::max(t[w], t[w + 1])); m[(size_t)j * (size_t)W + (size_t)i] = x; top[j * n + i] = x; } w = n; }
  }
  void upperMips() { for (int l = 5; l < 10; l++) { const int n = 512 >> l, w = n * 2; const auto& s = mip[(size_t)l - 1]; for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) mip[(size_t)l][(size_t)(j * n + i)] = std::max(std::max(s[(size_t)(2 * j * w + 2 * i)], s[(size_t)(2 * j * w + 2 * i + 1)]), std::max(s[(size_t)((2 * j + 1) * w + 2 * i)], s[(size_t)((2 * j + 1) * w + 2 * i + 1)])); } }
};

// ---- the grid ------------------------------------------------------------------------------------------------------------------------------------------------
class TraceGrid {
 public:
  GridWindow fine{FINE}, coarse{COARSE};
  std::shared_ptr<const FarField> far = std::make_shared<FarField>();
  struct Stats { double lastMs = 0, maxMs = 0, sumMs = 0; long frames = 0, blocks = 0, over2 = 0; std::atomic<long> patches{0}; std::atomic<double> rasterMs{0}, composeMs{0}, maxRasterMs{0}; std::atomic<size_t> storeBytes{0}; } stats;

  /** the city's rough ground and roofs: before the first update (worker; handed over under the lock) */
  void setFar(std::shared_ptr<const FarField> f) { std::lock_guard<std::mutex> l(inMu); farIn = std::move(f); farW = farIn; }
  std::shared_ptr<const FarField> farForWorker() { std::lock_guard<std::mutex> l(inMu); return farW; }

  /** worker: a source's patch, in place of what it laid before. Sources share blocks at their borders: those are composed again here. */
  void put(const std::string& id, Patch p) {
    const auto t0 = std::chrono::steady_clock::now(); std::lock_guard<std::mutex> l(mu);
    stats.patches++; stats.rasterMs = stats.rasterMs + p.rasterMs; stats.maxRasterMs = std::max<double>(stats.maxRasterMs, p.rasterMs);
    lay(id, &p); stats.composeMs = stats.composeMs + std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  }
  /** any thread but best a worker (~2 ms): the source goes */
  void drop(const std::string& id) { std::lock_guard<std::mutex> l(mu); lay(id, nullptr); }
  /** worker: drops the tiles ("tx,tz") further than `keep` tiles from (tx, tz), so whoever builds tiles need not say when they go */
  void forgetTiles(int tx, int tz, int keep) {
    std::lock_guard<std::mutex> l(mu); std::vector<std::string> go;
    for (auto& kv : have) { int x, z; if (std::sscanf(kv.first.c_str(), "%d,%d", &x, &z) == 2 && std::max(std::abs(x - tx), std::abs(z - tz)) > keep) go.push_back(kv.first); }
    for (auto& g : go) lay(g, nullptr);
  }

  /** main thread, once a frame: at most ~budgetMs of work (at least one block when any waits). The dirty lists are this frame's. */
  void update(double x, double z, double budgetMs = 0.4) {
    const auto t0 = std::chrono::steady_clock::now(); const auto el = [&] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };
    fine.dirty.clear(); coarse.dirty.clear(); fine.mipDirty = coarse.mipDirty = false;
    { std::lock_guard<std::mutex> l(inMu);
      if (farIn) { far = farIn; farIn = nullptr; for (GridWindow* w : {&fine, &coarse}) for (int64_t k : w->slot) if (k != INT64_MIN) w->changed(k); }
      for (int n = 0; n < INBOX_A_FRAME && !inbox.empty(); n++) { Msg& m = inbox.front(); GridWindow& w = m.fine ? fine : coarse; if (m.p) w.store[m.key] = std::move(m.p); else w.store.erase(m.key); w.changed(m.key); inbox.pop_front(); } }
    fine.move(x, z); coarse.move(x, z);
    for (;;) {   // the strips first, the fine one before the coarse; then what changed in place
      const bool f = !fine.strip.empty() || (coarse.strip.empty() && !fine.fresh.empty()); if (!(f ? fine : coarse).one(*far)) break;
      stats.blocks++; if (el() > budgetMs) break;
    }
    for (GridWindow* w : {&fine, &coarse}) if (w->mipDirty) w->upperMips();
    const double ms = el(); stats.lastMs = ms; stats.maxMs = std::max(stats.maxMs, ms); stats.sumMs += ms; stats.frames++; if (ms > 2) stats.over2++;
  }
  bool idle() { std::lock_guard<std::mutex> l(inMu); return inbox.empty() && fine.strip.empty() && fine.fresh.empty() && coarse.strip.empty() && coarse.fresh.empty(); }

  // ---- riding (main thread; the frame of the meshes) ----
  struct Cell { double ground, solid, deckTop, deckUnder; int solidCover, deckCover; Kind kind; bool fine; };   // solid / deck: -1e9 = none
  Cell at(double x, double z) const {
    const GridWindow* w = &fine; int i = (int)std::floor(x / FINE), j = (int)std::floor(z / FINE); if (!fine.valid.has(i, j)) { w = &coarse; i = (int)std::floor(x / COARSE); j = (int)std::floor(z / COARSE); if (!coarse.valid.has(i, j)) return {far->ground(x, z), -1e9, -1e9, -1e9, 0, 0, UNBUILT, false}; }
    const size_t k = ((size_t)(j & (N - 1)) * N + (size_t)(i & (N - 1))) * 4; const uint16_t* h = &w->H[k]; const uint8_t* v = &w->V[k]; const auto y = [](uint16_t q) { return q ? decY(q) : -1e9; };
    return {y(h[0]), y(h[1]), y(h[2]), y(h[3]), v[3] >> 4, v[3] & 15, (Kind)(v[2] & 15), w == &fine};
  }
  /** the highest thing to stand on that is no more than STEP_UP over nearY in this one cell (else the ground) */
  double level(double x, double z, double nearY) const { const Cell c = at(x, z); double b = c.ground; const double m = nearY + STEP_UP; if (c.solidCover >= RIDE_COVER && c.solid <= m) b = std::max(b, c.solid); if (c.deckCover >= RIDE_COVER && c.deckTop <= m) b = std::max(b, c.deckTop); return b; }
  /** the height under (x, z) for someone at about nearY: on a bridge the deck, under it the road. Smooth between cells, but not over a drop of more than STEP_UP. */
  double ground(double x, double z, double nearY) const {
    const double u = x / FINE - 0.5, v = z / FINE - 0.5, fu = std::floor(u), fv = std::floor(v), a = u - fu, b = v - fv, own = level(x, z, nearY); double s = 0;
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { double y = level((fu + i + 0.5) * FINE, (fv + j + 0.5) * FINE, nearY); if (std::abs(y - own) > STEP_UP) y = own; s += y * (i ? a : 1 - a) * (j ? b : 1 - b); }
    return s;
  }
  /** what fills the air between y0 and y1 here: 0 free .. 15 solid (THIN_COVER: a post, a rail, a trunk). Give y0 a step's height over the feet. */
  int solid(double x, double z, double y0, double y1) const {
    const Cell c = at(x, z); int r = 0; if (c.solid > y0) r = c.solidCover; if (c.deckTop > y0 && c.deckUnder < y1) r = std::max(r, c.deckCover); if (c.ground > y0) r = 15; return r;
  }
  /** the slope of what one stands on, over a metre each way (up = +y) */
  std::array<double, 3> normal(double x, double z, double nearY, double r = 1.0) const {
    const double dx = (ground(x + r, z, nearY) - ground(x - r, z, nearY)) / (2 * r), dz = (ground(x, z + r, nearY) - ground(x, z - r, nearY)) / (2 * r), l = std::sqrt(1 + dx * dx + dz * dz); return {-dx / l, 1 / l, -dz / l};
  }
  size_t memory() const { size_t n = 0; for (const GridWindow* w : {&fine, &coarse}) { n += w->H.size() * 2 + w->C.size() * 2 + w->V.size(); for (auto& m : w->mip) n += m.size() * 2; } return n; }

 private:
  static constexpr int INBOX_A_FRAME = 64;
  struct Msg { bool fine; int64_t key; std::shared_ptr<const Packed> p; };
  std::mutex mu, inMu; std::deque<Msg> inbox; std::shared_ptr<const FarField> farIn, farW = std::make_shared<FarField>();
  struct Lay { std::map<std::string, std::shared_ptr<const Packed>> by; };                                           // under mu: per block, what each source laid
  std::unordered_map<int64_t, Lay> fineBy, coarseBy; std::map<std::string, std::pair<std::vector<int64_t>, std::vector<int64_t>>> have; size_t bytes = 0;
  void lay(const std::string& id, Patch* p) {
    std::vector<Msg> out;
    for (const bool f : {true, false}) {
      auto& by = f ? fineBy : coarseBy; std::map<int64_t, bool> touched;
      if (auto it = have.find(id); it != have.end()) for (int64_t k : f ? it->second.first : it->second.second) { Lay& l = by[k]; if (auto q = l.by.find(id); q != l.by.end()) { bytes -= q->second->size(); l.by.erase(q); } touched[k] = true; }
      std::vector<int64_t> keys; if (p) for (auto& kv : f ? p->fine : p->coarse) { bytes += kv.second->size(); by[kv.first].by[id] = kv.second; touched[kv.first] = true; keys.push_back(kv.first); }
      if (p) (f ? have[id].first : have[id].second) = std::move(keys);
      for (auto& t : touched) {
        Lay& l = by[t.first]; Msg m{f, t.first, nullptr};
        if (l.by.empty()) by.erase(t.first); else if (l.by.size() == 1) m.p = l.by.begin()->second; else { auto a = std::make_unique<Block>(), b = std::make_unique<Block>(); a->clear(); for (auto& kv : l.by) { unpack(*kv.second, *b); overlay(*a, *b); } settle(*a); m.p = pack(*a); }
        out.push_back(std::move(m));
      }
    }
    if (!p) have.erase(id); stats.storeBytes = bytes;
    std::lock_guard<std::mutex> l(inMu); for (Msg& m : out) inbox.push_back(std::move(m));
  }
};

}  // namespace geo::trace
