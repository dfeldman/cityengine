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
class Field {
 public:
  std::function<bool(double, double)> paved;                            // is there paving at a place
  std::function<bool(double, double, double&, double&)> look;           // -> on a levelled street; its height less the bare one; the bare one
  std::function<double(double, double)> step;                           // the height grid's spacing there
  /** what the ground at (x, z), not on a street, lies over the bare ground */
  double at(double x, double z, int32_t gen) {
    if (!ON) return 0; if (gen != was || cells.size() > 6000) { cells.clear(); was = gen; } const double fx = std::floor(x), fz = std::floor(z), u = x - fx, v = z - fz; const int i = (int)fx, j = (int)fz;
    if (!(near(i, j) || near(i + 1, j) || near(i, j + 1) || near(i + 1, j + 1))) return 0;
    return (corner(i, j) * (1 - u) + corner(i + 1, j) * u) * (1 - v) + (corner(i, j + 1) * (1 - u) + corner(i + 1, j + 1) * u) * v;
  }
 private:
  static constexpr int N = 8;
  struct Cell { std::array<float, N * N> off, raw, out; std::array<signed char, N * N> pave, street, done, by; Cell() { pave.fill(-1); street.fill(-1); done.fill(0); by.fill(-1); } };
  std::unordered_map<int64_t, std::unique_ptr<Cell>> cells; int32_t was = -1; int64_t lastKey = INT64_MIN; Cell* last = nullptr;
  Cell& cell(int i, int j, int& k) { const int ci = i >> 3, cj = j >> 3; k = (j & 7) * N + (i & 7); const int64_t key = ((int64_t)ci << 32) ^ (uint32_t)cj; auto& p = cells[key]; if (!p) p = std::make_unique<Cell>(); return *p; }
  bool isPaved(int i, int j) { int k; Cell& c = cell(i, j, k); if (c.pave[k] < 0) c.pave[k] = paved(i, j); return c.pave[k]; }
  bool isStreet(int i, int j, double& off, double& raw) { int k; Cell& c = cell(i, j, k); if (c.street[k] < 0) { double o = 0, r = 0; c.street[k] = look(i, j, o, r); c.off[k] = (float)o; c.raw[k] = (float)r; } off = c.off[k]; raw = c.raw[k]; return c.street[k]; }
  double rim(int i, int j) { if (isPaved(i, j)) return 1; const int R = (int)std::ceil(RIM); double d = 1e9; for (int b = -R; b <= R; b++) for (int a = -R; a <= R; a++) if (const double q = std::hypot(a, b); q < d && q < RIM && isPaved(i + a, j + b)) d = q; return d < RIM ? 1 - d / RIM : 0; }
  bool near(int i, int j) { int k; Cell& c = cell(i, j, k); if (c.by[k] < 0) c.by[k] = rim(i, j) > 0; return c.by[k]; }
  static double kept(double o) { return o * (1 - soft((std::fabs(o) - MOST) / (NEVER - MOST))); }
  double corner(int i, int j) {
    int k; Cell& c = cell(i, j, k); if (c.done[k]) return c.out[k]; double o, r0, v = 0;
    if (isStreet(i, j, o, r0)) v = kept(o);
    else if (const double m = rim(i, j); m > 0) {
      const int R = (int)std::ceil(FADE); double sw = 0, sv = 0, d0 = FADE; for (int b = -R; b <= R; b++) for (int a = -R; a <= R; a++) { const double d2 = a * a + b * b; if (d2 >= FADE * FADE) continue; double q, r; if (!isStreet(i + a, j + b, q, r)) continue; const double w = 1 / (d2 * d2); sw += w; sv += w * kept(q); d0 = std::min(d0, std::sqrt(d2)); }
      if (sw > 0) v = sv / sw * (1 - soft((d0 - 1) / (FADE - 1)));
      if (const double s = step(i, j); s >= GRID_LEAST && s <= GRID_MOST) { const int S = (int)std::ceil(SIGMA * 2); double gw = 0, gv = 0; for (int b = -S; b <= S; b++) for (int a = -S; a <= S; a++) { double q, r; isStreet(i + a, j + b, q, r); const double w = std::exp(-(a * a + b * b) / (2 * SIGMA * SIGMA)); gw += w; gv += w * r; }
        const double e = gv / gw - r0; v += e * (1 - soft((std::fabs(e) - NOISE_MOST) / NOISE_MOST)) * soft((d0 - 1) / 3); }
      v *= m; }
    c.out[k] = (float)v; c.done[k] = 1; return v; }
};
}  // namespace squares
}  // namespace geo
