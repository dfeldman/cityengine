// hedge_clear.hpp — keeps the planting of gardenSection (garden_plant.hpp) off paths, cycleways, roads and paved walks (owner 24 Dec: hedges across the paths
// of the Bois). Hedges are cut where a way crosses them, pushed to the way's edge where they run along inside it; bushes, hoops and bed plants on a way are
// left out. NOHEDGECUT=1 switches the cure off (before/after). `seen` collects what is drawn (tests/hedge_census.cpp).
#pragma once
#include <cmath>
#include <cstdlib>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace geo::hz {
TUNE(double, CLEAR, 0.4); TUNE(double, ALONG_COS, 0.8); TUNE(double, LEFTOVER, 1.0); TUNE(double, FORMAL_HALF, 2.0); TUNE(double, FORMAL_CLEAR, 0.1); TUNE(double, END_ROUND, 0.35);

struct Way { double ax, az, bx, bz, half; int kind; };                      // kind 0 path, 1 cycleway, 2 road (with its pavements), 3 paved area
struct XZp { double x, z; };
struct Ring { std::vector<std::vector<XZp>> r; };                           // outline, then holes
struct Seen { double x, z, ux, uz, len, w; int what; const char* src; };    // what 0 hedge piece, 1 bush, 2 bed cell
struct Ctx { bool on = false, cure = true; std::vector<Way> ways; std::vector<Ring> paved; std::vector<std::vector<XZp>> formal; const char* src = "mapped"; std::vector<Seen>* seen = nullptr;
             std::unordered_map<long long, std::vector<Way>> grid;          // 8 m cells: the ways within reach of each (index() after filling `ways`)
             static long long key(double x, double z) { return (long long)std::floor(x / 8) * 1000003LL + (long long)std::floor(z / 8); }
             void index() {
               grid.clear();
               for (const Way& w : ways) { const double m = w.half + 3;   // the widest reach asked for
                 for (double i = std::floor((std::fmin(w.ax, w.bx) - m) / 8); i <= std::floor((std::fmax(w.ax, w.bx) + m) / 8); i++)
                   for (double j = std::floor((std::fmin(w.az, w.bz) - m) / 8); j <= std::floor((std::fmax(w.az, w.bz) + m) / 8); j++) grid[(long long)i * 1000003LL + (long long)j].push_back(w);
               }
             }
             const std::vector<Way>& at(double x, double z) const { static const std::vector<Way> none; const auto it = grid.find(key(x, z)); return it == grid.end() ? none : it->second; }
};
inline Ctx& ctx() { static thread_local Ctx c; return c; }

inline bool inRing(const std::vector<XZp>& r, double x, double z) {
  bool c = false;
  for (size_t i = 0, j = r.size() - 1; i < r.size(); j = i++) if ((r[i].z > z) != (r[j].z > z) && x < (r[j].x - r[i].x) * (z - r[i].z) / (r[j].z - r[i].z) + r[i].x) c = !c;
  return c;
}
inline bool inFormal(double x, double z) { for (const auto& f : ctx().formal) if (f.size() > 2 && inRing(f, x, z)) return true; return false; }
inline bool inPaved(double x, double z) {
  for (const Ring& p : ctx().paved) { bool c = false; for (const auto& r : p.r) if (r.size() > 2 && inRing(r, x, z)) c = !c; if (c) return true; }
  return false;
}
/** distance to the way's centre line; cx, cz the nearest point */
inline double wayDist(const Way& w, double x, double z, double& cx, double& cz) {
  const double dx = w.bx - w.ax, dz = w.bz - w.az, L = dx * dx + dz * dz;
  const double t = L < 1e-9 ? 0 : std::fmin(1.0, std::fmax(0.0, ((x - w.ax) * dx + (z - w.az) * dz) / L));
  cx = w.ax + dx * t; cz = w.az + dz * t;
  return std::hypot(x - cx, z - cz);
}
/** a way within `reach` of its own edge (formal gardens: capped width, no paved areas - parterres stand on their gravel) */
inline bool near(double x, double z, double reach, bool formal) {
  double cx, cz;
  for (const Way& w : ctx().at(x, z)) {
    const double half = formal ? std::fmin(w.half, (double)FORMAL_HALF) : w.half;
    if (wayDist(w, x, z, cx, cz) < half + reach) return true;
  }
  return !formal && inPaved(x, z);
}
/** may a bush of radius r stand here? records it if so */
inline bool bush(double x, double z, double r) {
  Ctx& c = ctx();
  if (!c.on) return true;
  if (c.cure) { const bool f = inFormal(x, z); if (near(x, z, f ? (double)FORMAL_CLEAR : std::fmax((double)CLEAR, r), f)) return false; }
  if (c.seen) c.seen->push_back({x, z, 1, 0, 0, 2 * r, 1, c.src});
  return true;
}
inline bool bedCell(double x, double z) {
  Ctx& c = ctx();
  if (!c.on) return true;
  if (c.cure && near(x, z, 0, inFormal(x, z))) return false;
  if (c.seen) c.seen->push_back({x, z, 1, 0, 0, 0.4, 2, c.src});
  return true;
}

/** is the hedge (axis ux,uz, width w) not allowed to stand at this point of its centre line? */
inline bool blocked(double x, double z, double ux, double uz, double w, bool formal) {
  double cx, cz;
  for (const Way& s : ctx().at(x, z)) {
    const double d = wayDist(s, x, z, cx, cz), L = std::hypot(s.bx - s.ax, s.bz - s.az);
    const bool along = L > 1e-6 && std::fabs(((s.bx - s.ax) * ux + (s.bz - s.az) * uz) / L) > ALONG_COS;
    const double half = formal ? std::fmin(s.half, (double)FORMAL_HALF) : s.half;
    if (d < half + (along ? w / 2 - 0.02 : formal ? (double)FORMAL_CLEAR : (double)CLEAR)) return true;
  }
  return !formal && inPaved(x, z);
}
/** a point of a hedge running along inside a way goes to the way's edge (depends on the point and the direction only, so pieces stay joined) */
inline void toEdge(double& x, double& z, double ux, double uz, double w, bool formal) {
  double cx, cz;
  for (const Way& s : ctx().at(x, z)) {
    const double L = std::hypot(s.bx - s.ax, s.bz - s.az);
    if (L < 1e-6 || std::fabs(((s.bx - s.ax) * ux + (s.bz - s.az) * uz) / L) <= ALONG_COS) continue;
    const double half = formal ? std::fmin(s.half, (double)FORMAL_HALF) : s.half, d = wayDist(s, x, z, cx, cz), want = half + w / 2 + 0.05;
    if (d >= half + w / 2 - 0.02) continue;
    const double nx = d > 1e-3 ? (x - cx) / d : -(s.bz - s.az) / L, nz = d > 1e-3 ? (z - cz) / d : (s.bx - s.ax) / L;
    x = cx + nx * want; z = cz + nz * want;
  }
}
struct Run { double ax, az, bx, bz; bool joinA, joinB, cutA, cutB; };
/** the parts of the hedge a-b that may stand. pu / nu: the directions of the pieces joined at a and b (null: a free end) */
inline std::vector<Run> clip(double ax, double az, double bx, double bz, double w, const XZp* pu, const XZp* nu) {
  Ctx& c = ctx();
  const Run whole{ax, az, bx, bz, pu != nullptr, nu != nullptr, false, false};
  if (!c.on || !c.cure) return {whole};
  double L = std::hypot(bx - ax, bz - az);
  if (L < 0.05) return {whole};
  double ux = (bx - ax) / L, uz = (bz - az) / L;
  const bool f = inFormal((ax + bx) / 2, (az + bz) / 2);
  toEdge(ax, az, ux, uz, w, f); toEdge(bx, bz, ux, uz, w, f);
  L = std::hypot(bx - ax, bz - az);
  if (L < 0.05) return {};
  ux = (bx - ax) / L; uz = (bz - az) / L;
  const int n = (int)std::ceil(L / 0.1);
  auto bad = [&](int i) { const double t = (double)i / n; return blocked(ax + (bx - ax) * t, az + (bz - az) * t, ux, uz, w, f); };
  // clear length of the neighbour beyond a joined end, up to LEFTOVER
  auto beyond = [&](double x, double z, const XZp* d, double sign) {
    double m = 0;
    if (d) while (m < LEFTOVER && !blocked(x + d->x * sign * (m + 0.1), z + d->z * sign * (m + 0.1), d->x, d->z, w, f)) m += 0.1;
    return m;
  };
  std::vector<Run> out;
  for (int i = 0; i <= n;) {
    if (bad(i)) { i++; continue; }
    int j = i;
    while (j < n && !bad(j + 1)) j++;
    const double s0 = L * i / n, s1 = L * j / n;
    const double before = i == 0 ? beyond(ax, az, pu, -1) : 0, after = j == n ? beyond(bx, bz, nu, 1) : 0;
    const bool all = i == 0 && j == n;
    if (s1 - s0 > 0.05 && ((all && (!pu || before > 0) && (!nu || after > 0)) || s1 - s0 + before + after >= LEFTOVER))
      out.push_back({ax + ux * s0, az + uz * s0, ax + ux * s1, az + uz * s1, i == 0 && pu && before > 0, j == n && nu && after > 0,
                     i > 0 || (pu && before == 0), j < n || (nu && after == 0)});
    i = j + 1;
  }
  return out;
}
inline void sawHedge(double ax, double az, double bx, double bz, double w) {
  Ctx& c = ctx();
  if (!c.on || !c.seen) return;
  const double L = std::hypot(bx - ax, bz - az);
  if (L >= 0.05) c.seen->push_back({ax, az, (bx - ax) / L, (bz - az) / L, L, w, 0, c.src});
}
}  // namespace geo::hz
