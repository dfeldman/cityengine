#pragma once
// square_smooth.hpp — PORT-ONLY (24 December): the paving of a square lies smooth. The streets are levelled (grade.hpp: up to .5 m over the bare ground), the square between them lay on the bare ground: a lip all along
// every street's edge, humps where two of them meet. Here the streets' own offset runs out into the paving over FADE metres, and the small noise of the fine height grids is taken off. Everything that asks the ground's
// height (terrain.hpp heightAt, grassHeightAt) gets it: paving, people, benches, lamps, houses. A function of the place alone, never of a tile's cut piece: no seams. High steps (walls, terraces, decks) stay as they are.
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "tune.hpp"
#define SQUARE_SMOOTH 1
namespace geo {
namespace squares {
TUNE(bool, ON, true);
TUNE(double, FADE, 8);          // m from a street's edge in which its offset runs out
TUNE(double, MOST, 0.7);        // m: an offset up to this is met in full,
TUNE(double, NEVER, 1.3);       // from this one on not at all: a wall's or a deck's
TUNE(double, RIM, 3);           // m beyond the paving's edge in which it ends
TUNE(double, SIGMA, 2.5);       // m, the noise filter (grids finer than GRID_MOST only: the coarse ones are smooth)
TUNE(double, GRID_LEAST, 3); TUNE(double, GRID_MOST, 6);
TUNE(double, NOISE_MOST, 0.4);  // m: what the filter would move by more is a real step
inline double soft(double u) { u = std::clamp(u, 0., 1.); return u * u * (3 - 2 * u); }
/** One a terrain, on the terrain's own thread. The heights are kept by cells of 8 x 8 m and forgotten by place: a tile that comes in while
 *  a crowd stands in a square elsewhere costs that crowd nothing. */
class Field {
 public:
  std::function<bool(double, double)> paved;                            // is there paving at a place
  std::function<bool(double, double, double, double)> pavedIn;          // may there be any in a box (x0, z0, x1, z1)
  std::function<bool(double, double, double&, double&)> look;           // -> on a levelled street; its height less the bare one; the bare one
  std::function<double(double, double)> step;                           // the height grid's spacing there

  /** what the ground at (x, z), not on a street, lies over the bare ground */
  double at(double x, double z) {
    if (!ON || !(std::fabs(x) < 1e8 && std::fabs(z) < 1e8)) return 0;
    if (!dirty.empty()) sweep();
    if (full > MOST_CELLS) clear();
    const double fx = std::floor(x), fz = std::floor(z), u = x - fx, v = z - fz; const int i = (int)fx, j = (int)fz;
    Slot& s = slot(i >> N3, j >> N3); if (s.quiet < 0) s.quiet = quietAt(i >> N3, j >> N3); if (s.quiet) return 0;
    const int a = i & (N - 1), b = j & (N - 1), k = b * N + a;
    if (const Cell* c = s.cell.get(); c && a < N - 1 && b < N - 1 && c->done[k] && c->done[k + 1] && c->done[k + N] && c->done[k + N + 1]) {
      if (c->by[k] <= 0 && c->by[k + 1] <= 0 && c->by[k + N] <= 0 && c->by[k + N + 1] <= 0) return 0;
      return (c->out[k] * (1 - u) + c->out[k + 1] * u) * (1 - v) + (c->out[k + N] * (1 - u) + c->out[k + N + 1] * u) * v;
    }
    const bool n = near(i, j), e = near(i + 1, j), w = near(i, j + 1), q = near(i + 1, j + 1);
    if (!(n || e || w || q)) return 0;
    return (corner(i, j) * (1 - u) + corner(i + 1, j) * u) * (1 - v) + (corner(i, j + 1) * (1 - u) + corner(i + 1, j + 1) * u) * v;
  }
  void clear() { slots.clear(); dirty.clear(); full = 0; last = nullptr; }
  /** the levels, the bare ground or the paving changed inside this box */
  void forget(double x0, double z0, double x1, double z1) {
    if (slots.empty()) return; const double R = std::max(FADE, SIGMA * 2) + 2;
    const auto b = [](double v) { return (int)std::floor(v / BLOCK); };
    if (!((x1 - x0) < 4000 && (z1 - z0) < 4000)) { clear(); return; }
    for (int i = b(x0 - R); i <= b(x1 + R); i++) for (int j = b(z0 - R); j <= b(z1 + R); j++) dirty.insert(key(i, j));
  }

 private:
  static constexpr int N3 = 3, N = 1 << N3, BLOCK = 40, MOST_CELLS = 6000;
  struct Cell { std::array<float, N * N> off, raw, out; std::array<signed char, N * N> pave, street, done, by; Cell() { pave.fill(-1); street.fill(-1); done.fill(0); by.fill(-1); } };
  struct Slot { std::unique_ptr<Cell> cell; signed char quiet = -1; };   // quiet: no paving comes near it
  std::unordered_map<int64_t, Slot> slots; int64_t lastKey = 0; Slot* last = nullptr; int full = 0;
  std::unordered_set<int64_t> dirty;                                     // the blocks of BLOCK m where something changed, until the next question

  static int64_t key(int a, int b) { return ((int64_t)a << 32) ^ (uint32_t)b; }
  void sweep() {
    for (auto i = slots.begin(); i != slots.end();) {
      const int a = (int)(i->first >> 32), b = (int)(uint32_t)i->first; const auto k = [](int c) { return (int)std::floor(c * (double)N / BLOCK); };
      if (dirty.count(key(k(a), k(b)))) { full -= i->second.cell != nullptr; i = slots.erase(i); } else ++i;
    }
    dirty.clear(); last = nullptr;
  }
  Slot& slot(int ci, int cj) { const int64_t k = key(ci, cj); if (last && k == lastKey) return *last; lastKey = k; return *(last = &slots[k]); }   // (a map's values do not move)
  bool quietAt(int ci, int cj) const { const double m = RIM + 1.5; return pavedIn && !pavedIn(ci * N - m, cj * N - m, (ci + 1) * N + m, (cj + 1) * N + m); }
  Cell& cell(int i, int j, int& k) { k = (j & (N - 1)) * N + (i & (N - 1)); Slot& s = slot(i >> N3, j >> N3); if (!s.cell) { s.cell = std::make_unique<Cell>(); full++; } return *s.cell; }
  bool isPaved(int i, int j) { int k; Cell& c = cell(i, j, k); if (c.pave[k] < 0) c.pave[k] = paved(i, j); return c.pave[k]; }
  bool isStreet(int i, int j, double& off, double& raw) { int k; Cell& c = cell(i, j, k); if (c.street[k] < 0) { double o = 0, r = 0; c.street[k] = look(i, j, o, r); c.off[k] = (float)o; c.raw[k] = (float)r; } off = c.off[k]; raw = c.raw[k]; return c.street[k]; }
  double rim(int i, int j) {
    if (isPaved(i, j)) return 1;
    const int R = (int)std::ceil(RIM); double d = 1e9;
    for (int b = -R; b <= R; b++) for (int a = -R; a <= R; a++) if (const double q = std::hypot(a, b); q < d && q < RIM && isPaved(i + a, j + b)) d = q;
    return d < RIM ? 1 - d / RIM : 0;
  }
  bool near(int i, int j) { int k; Cell& c = cell(i, j, k); if (c.by[k] < 0) c.by[k] = rim(i, j) > 0; return c.by[k]; }
  static double kept(double o) { return o * (1 - soft((std::fabs(o) - MOST) / (NEVER - MOST))); }
  double corner(int i, int j) {
    int k; Cell& c = cell(i, j, k); if (c.done[k]) return c.out[k];
    double o, r0, v = 0;
    if (isStreet(i, j, o, r0)) v = kept(o);
    else if (const double m = rim(i, j); m > 0) {
      const int R = (int)std::ceil(FADE); double sw = 0, sv = 0, d0 = FADE;
      for (int b = -R; b <= R; b++) for (int a = -R; a <= R; a++) {
        const double d2 = a * a + b * b; if (d2 >= FADE * FADE) continue;
        double q, r; if (!isStreet(i + a, j + b, q, r)) continue;
        const double w = 1 / (d2 * d2); sw += w; sv += w * kept(q); d0 = std::min(d0, std::sqrt(d2));
      }
      if (sw > 0) v = sv / sw * (1 - soft((d0 - 1) / (FADE - 1)));
      if (const double s = step(i, j); s >= GRID_LEAST && s <= GRID_MOST) {
        const int S = (int)std::ceil(SIGMA * 2); double gw = 0, gv = 0;
        for (int b = -S; b <= S; b++) for (int a = -S; a <= S; a++) { double q, r; isStreet(i + a, j + b, q, r); const double w = std::exp(-(a * a + b * b) / (2 * SIGMA * SIGMA)); gw += w; gv += w * r; }
        const double e = gv / gw - r0; v += e * (1 - soft((std::fabs(e) - NOISE_MOST) / NOISE_MOST)) * soft((d0 - 1) / 3);
      }
      v *= m;
    }
    c.out[k] = (float)v; c.done[k] = 1; return v;
  }
};
}  // namespace squares
}  // namespace geo
